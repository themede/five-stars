// =============================================================================
//  Rigid.h - bodies that do not bend, and the joints between them.
//
//  A piece of a smashed fence, a door that has come off, a crate, and each of
//  the fifteen parts of a falling person are all the same thing here: a rigid
//  body with one simple shape. What makes a person a person is the joints:
//  ball, hinge and cone-with-twist, each with its anatomical limits, and a
//  MOTOR on each that pulls the joint towards the pose the animation wants
//  with the strength of a muscle - not infinitely, so a hit can still win.
//
//  Same solver as the soft bodies (XPBD, small sub steps), extended to
//  rotations the usual way: every correction is applied at a point, and the
//  body's mass and its inertia at that point decide how much of it is a shove
//  and how much a turn. That is why a plank hit at one end spins and one hit
//  in the middle does not, without a line of code that says so.
//
//  Shapes are kept to three, because three is what bodies and debris need: a
//  sphere, a capsule (along the body's local Y), and a box. Collision against
//  the static world samples them as spheres - corners for a box, ends and
//  middle for a capsule - the same idea as Debris' per corner solver, which
//  is what makes a box land flat and rock instead of rolling like a ball.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "../core/Math.h"
#include "Static.h"

namespace pm {

class SoftBody;

enum class RigidShapeKind : uint8_t { Sphere, Capsule, Box };

struct RigidBody {
    // ---- state ----
    Vec3 x, xp, v, w;                       // position, previous, velocity, spin (world)
    Quat q = Quat::identity(), qp = Quat::identity();
    // ---- mass ----
    float invMass = 1.0f;
    Vec3  invI = Vec3(1, 1, 1);             // inverse principal inertia, local axes
    // ---- shape ----
    RigidShapeKind shape = RigidShapeKind::Box;
    Vec3  half = Vec3(0.1f, 0.1f, 0.1f);   // box half extents; capsule: half.y = half length
    float radius = 0.05f;                   // sphere / capsule radius
    // ---- surface ----
    float friction = 0.6f;
    float restitution = 0.1f;
    uint8_t material = 0;
    // ---- bookkeeping ----
    int   group = -1;                       // jointed set; bodies in one group do not collide
    int   user = -1;
    uint32_t collideMask = 0xFFFFFFFFu;     // which layers this one hits
    uint32_t layer = 1u;                    // which layer it is on
    bool  awake = true;
    bool  kinematic = false;                // moved by the game, infinite mass
    bool  alive = true;
    float still = 0.0f;
    Vec3  force, torque;                    // outside loads for this outer step
    Vec3  hitJ;                             // impulse taken from contacts last outer step
    float hitPeak = 0.0f;                   // largest single contact impulse last outer step

    Vec3 toWorld(const Vec3& local) const { return x + rotate(q, local); }
    Vec3 pointVel(const Vec3& world) const { return v + cross(w, world - x); }
    Mat4 matrix() const { return matFromQuatPos(q, x); }
    float mass() const { return invMass > 0.0f ? 1.0f / invMass : 0.0f; }
};

// Mass properties from shape and density (kg/m^3).
void rigidSetMass(RigidBody& b, float mass);
float rigidVolume(const RigidBody& b);

enum class JointKind : uint8_t {
    Ball,       // a point, free in rotation (then limited by the cone below)
    Hinge,      // a point and an axis (local X of both frames)
    Cone,       // ball + swing cone about local X + twist about local X
    Fixed,      // welded: point and orientation
    Universal   // a point; swing about local Y and Z limited separately, no twist
};

struct Joint {
    int  a = -1, b = -1;                    // bodies; b = -1 pins a to the world
    JointKind kind = JointKind::Ball;
    Vec3 pa, pb;                            // anchor in each body's local space (pb world if b<0)
    Quat fa = Quat::identity(), fb = Quat::identity();   // joint frames, local
    // Limits, radians. Swing is measured as the angle the child's X axis
    // makes with the parent's, split into the parent's Y and Z directions.
    float swingY = PI, swingZ = PI;         // half angles of the cone (Cone, Universal)
    float twistMin = -PI, twistMax = PI;    // about X (Cone, Hinge)
    // Motor: drive the child's frame to `target` relative to the parent's.
    bool  motor = false;
    Quat  target = Quat::identity();
    float motorCompliance = 1.0e-4f;        // rad per N m: 1 / stiffness
    float motorDamping = 0.0f;              // N m s per rad: angular velocity damping
    float maxTorque = 1.0e9f;               // N m: a muscle gives way
    // Break when the positional correction asks for more than this force.
    float breakForce = 0.0f;                // N, 0 = never
    bool  broken = false;
    float lastForce = 0.0f;                 // N, last sub step
    int   user = -1;
};

// One point of contact found this sub step.
struct RigidContact {
    int   a = -1, b = -1;                   // bodies; b < 0: static (shape index in `shape`)
    int   shape = -2;                       // static shape, -1 ground, -2 = body b
    Vec3  ra, rb;                           // contact point offsets from the centres (world)
    Vec3  n;                                // from b into a
    float lambdaN = 0.0f;
    float vnBefore = 0.0f;
    float friction = 0.5f, restitution = 0.0f;
};

class RigidSet {
public:
    void clear();
    int  addBody(const RigidBody& b);       // its own group unless b.group is set
    int  newGroup();
    int  addJoint(const Joint& j);
    void removeBody(int i);                 // marks dead; the slot is reused
    int  bodyCount() const { return (int)m_bodies.size(); }
    int  jointCount() const { return (int)m_joints.size(); }
    int  groupCount() const { return (int)m_groupBodies.size(); }
    RigidBody& body(int i) { return m_bodies[(size_t)i]; }
    const RigidBody& body(int i) const { return m_bodies[(size_t)i]; }
    Joint& joint(int i) { return m_joints[(size_t)i]; }
    const Joint& joint(int i) const { return m_joints[(size_t)i]; }
    const std::vector<int>& groupBodies(int g) const { return m_groupBodies[(size_t)g]; }
    const std::vector<int>& groupJoints(int g) const { return m_groupJoints[(size_t)g]; }

    void wakeGroup(int g);
    bool groupAwake(int g) const;
    void groupBounds(int g, float reach, Vec3& lo, Vec3& hi) const;
    float groupCost(int g) const;

    // ---- stepping, per island (called by PhysWorld) ------------------------
    // Contact candidates against the static world for every body of a group.
    void beginGroup(int g, const StaticWorld& world, float stepDt);
    // Integrate every body of the listed groups.
    void integrate(const int* groups, int n, float h, const Vec3& gravity);
    // Joints of the listed groups.
    void solveJoints(const int* groups, int n, float h);
    // Contacts of the listed groups with the static world; found and solved.
    void solveStatic(const int* groups, int n, const StaticWorld& world, float h,
                     std::vector<RigidContact>& scratch);
    // Contacts between two groups in the same island.
    void solvePair(int ga, int gb, float h, std::vector<RigidContact>& scratch);
    void updateVelocities(const int* groups, int n, float h);
    void velocityPass(std::vector<RigidContact>& contacts, float h, const Vec3& gravity);
    void endGroup(int g, float stepDt);

    float sleepSpeed = 0.05f;
    float sleepSpin = 0.08f;
    float sleepTime = 0.5f;

private:
    struct Cand { int body; int shape; };   // shape -1 = ground
    std::vector<RigidBody> m_bodies;
    std::vector<Joint>     m_joints;
    std::vector<std::vector<int>> m_groupBodies;
    std::vector<std::vector<int>> m_groupJoints;
    std::vector<std::vector<Cand>> m_groupCand;
    std::vector<int> m_free;
};

// ---- the XPBD rigid primitives, exposed for the car and the tests --------
// Generalised inverse mass of a body for a correction along n at offset r.
float rigidInvMassAt(const RigidBody& b, const Vec3& r, const Vec3& n);
// Apply a positional correction impulse p (kg m) at offset r (sign +).
void  rigidApplyPositional(RigidBody& b, const Vec3& p, const Vec3& r);
// Apply an angular correction impulse (kg m^2 rad), world axis.
void  rigidApplyAngular(RigidBody& b, const Vec3& p);
float rigidInvInertiaAbout(const RigidBody& b, const Vec3& axisWorld);

} // namespace pm
