// =============================================================================
//  Rigid.h - bodies that do not bend, and the joints between them.
//
//  A piece of a smashed fence, a door that has come off, a crate, and each of
//  the sixteen parts of a falling person are all the same thing here: a rigid
//  body with one simple shape. What makes a person a person is the joints:
//  ball, hinge and cone-with-twist, each with its anatomical limits, and a
//  MOTOR on each that pulls the joint towards the pose the animation wants
//  with the strength of a muscle - not infinitely, so a hit can still win.
//
//  The same small sub steps as the soft bodies, but solved at the velocity
//  level: contacts and joints are rows of one sequential-impulse loop, each
//  starting from the impulse it ended the last sub step with (warm start),
//  with drift and overlap corrected by stiff soft springs and a relax pass
//  after the move that takes the correction speed back. Every impulse is
//  applied at a point, and the body's mass and inertia there decide how much
//  is a shove and how much a turn: a plank hit at one end spins, one hit in
//  the middle does not, without a line of code that says so. (The first
//  version projected positions, XPBD style, like the soft bodies; resting
//  boxes rocked and a hand on the ground crawled - see STATUS.md, stage F2.)
//
//  Most bodies are one simple shape: a sphere, a capsule (along the body's
//  local Y) or a box, and those stay as cheap as they were. Anything else - a
//  shard, a table, a bracket - is a Compound: a shared list of convex pieces,
//  hulls among them, made by makeBody() (Hull.h).
//  A wheel that came off a car is the fifth: a disc with rounded shoulders, its
//  axle along local X as the chassis turns its wheels. It rolls, leans, falls
//  over and lies flat; to other bodies it is a sphere.
// =============================================================================
#pragma once
#include <cstdint>
#include <memory>
#include <vector>
#include "../core/Math.h"
#include "Static.h"

namespace pm {

class SoftBody;
struct Hull;
struct ConvexShape;

// Compound is a body's only: its shapes are in RigidBody::shapes. Hull is a
// piece's only: a body that is one hull is a Compound of one.
enum class RigidShapeKind : uint8_t { Sphere, Capsule, Box, Wheel, Hull, Compound };

// One convex piece of a body, placed in the body's axes.
struct RigidShape {
    RigidShapeKind kind = RigidShapeKind::Box;
    uint8_t material = 0;                   // PhysMaterial.h; 0 = the body's
    int16_t piece = -1;                     // whose it is: comes back in contacts and queries
    Vec3  c;                                // centre
    Quat  q = Quat::identity();
    Vec3  half = Vec3(0.1f, 0.1f, 0.1f);    // box; capsule: half.y = half length
    float radius = 0.0f;                    // sphere, capsule
    std::shared_ptr<const Hull> hull;       // hull: corners about c, turned by q
    float reach = 0.0f;                     // the farthest point from c
};

// The pieces of a body, shared by every body like it. Never changed once made.
struct RigidShapes {
    std::vector<RigidShape> list;
    Vec3  lo, hi;                           // bounds in the body's axes
    float reach = 0.0f;                     // the farthest point from the centre of mass
    float thin = 0.0f;                      // half the smallest width of the thinnest piece
    float volume = 0.0f;                    // m^3
    Vec3  inertia = Vec3(1, 1, 1);          // principal moments per kilogram, m^2
};

struct RigidBody {
    // ---- state ----
    Vec3 x, xp, v, w;                       // position, previous, velocity, spin (world)
    Quat q = Quat::identity(), qp = Quat::identity();
    // ---- mass ----
    float invMass = 1.0f;
    Vec3  invI = Vec3(1, 1, 1);             // inverse principal inertia, local axes
    // ---- shape ----
    RigidShapeKind shape = RigidShapeKind::Box;
    // Box half extents; capsule: half.y = half length; wheel: half.x =
    // half width; Compound: half the size
    // of a box round the centre of mass that holds all of it.
    Vec3  half = Vec3(0.1f, 0.1f, 0.1f);
    float radius = 0.05f;                   // sphere / capsule / wheel radius
    // ---- surface ----
    float friction = 0.6f;
    float restitution = 0.1f;
    // Rolling and spinning resistance, as a lever in metres: a real contact
    // is a patch, not a point, and a ball, a capsule limb or a head on the
    // ground stops rolling and spinning in place because of it.
    float rolling = 0.005f;
    // PhysMaterial.h. 0: the three numbers above are the surface. Anything
    // else: the table's are, and these are not looked at.
    uint8_t material = 0;
    // How much of the table's bounce it keeps. That is a ball's; a box of the
    // same stuff lands on one corner after another and rattles it away.
    float bounce = 1.0f;
    int16_t piece = -1;                     // of a body that is one simple shape: see RigidShape::piece
    // ---- several pieces, or a hull (shape == Compound) ----
    std::shared_ptr<const RigidShapes> shapes;
    // Where the axes the thing was modelled in are, in the body's own (which
    // are its principal axes about its centre of mass).
    Vec3  modelAt;
    Quat  modelQ = Quat::identity();
    // ---- bookkeeping ----
    int   group = -1;                       // jointed set; bodies in one group do not collide
    int   user = -1;
    uint32_t collideMask = 0xFFFFFFFFu;     // which layers this one hits
    uint32_t layer = 1u;                    // which layer it is on
    bool  awake = true;
    bool  kinematic = false;                // moved by the game, infinite mass: by v and w, or put at x with v set to match (without v it pushes nothing)
    bool  alive = true;
    bool  noScenery = false;                // goes through StaticWorld::scenery() shapes: somebody else keeps it out of them
    bool  ropePiece = false;                // Rope.h made it, chained or cut loose
    bool  whirls = false;                   // turning fast enough to be carried by its angular momentum this sub step
    float still = 0.0f;
    Vec3  owed;                             // m travelled that x is too coarse to show yet
    Vec3  force, torque;                    // outside loads for this outer step
    Vec3  hitJ;                             // impulse taken from contacts last outer step
    float hitPeak = 0.0f;                   // largest single contact impulse last outer step
    Vec3  iiw[3];                           // world inverse inertia (rows), kept by the solver
    Vec3  foundX, foundV;                   // where it was, and how fast, when its contacts were found
    float farStep = 0.0f, farFound = 0.0f;  // m it can still go before the shapes looked up for this step, and the
                                            // contacts found among them, no longer cover it

    Vec3 toWorld(const Vec3& local) const { return x + rotate(q, local); }
    Vec3 pointVel(const Vec3& world) const { return v + cross(w, world - x); }
    Mat4 matrix() const { return matFromQuatPos(q, x); }
    Vec3 modelPos() const { return x + rotate(q, modelAt); }
    Quat modelRot() const { return q * modelQ; }
    void placeModel(const Vec3& pos, const Quat& rot) {
        q = normalize(rot * conjugate(modelQ));
        x = pos - rotate(q, modelAt);
    }
    float mass() const { return invMass > 0.0f ? 1.0f / invMass : 0.0f; }
};

// Mass properties from shape and density (kg/m^3).
void rigidSetMass(RigidBody& b, float mass);
float rigidVolume(const RigidBody& b);

// The convex shapes a body is made of, one at a time, about the point
// `origin` (world): what queries and drawing go through.
int  rigidShapeCount(const RigidBody& b);
void rigidShapeAt(const RigidBody& b, int i, const Vec3& origin, ConvexShape& out, const Vec3& more = Vec3());    // more: added to where it is, for what x is too coarse to hold (owed)
uint8_t rigidShapeMaterial(const RigidBody& b, int i);
int  rigidShapePiece(const RigidBody& b, int i);
// The farthest point from the centre of mass, and half the smallest width.
float rigidReach(const RigidBody& b);
float rigidThin(const RigidBody& b);
void  rigidBounds(const RigidBody& b, Vec3& lo, Vec3& hi);

enum class JointKind : uint8_t {
    Ball,       // a point, free in rotation (then limited by the cone below)
    Hinge,      // a point and an axis (local X of both frames)
    Cone,       // ball + swing cone about local X + twist about local X
    Fixed,      // welded: point and orientation
    Universal,  // a point; swing about local Y and Z limited separately, no twist
    // One coordinate q each, and everything they do is done along it: see
    // JointAxis below, Constraint.h for makers, Constraint.cpp for the solver.
    Distance,   // q = the distance between the anchors: a rope, a rod, a spring, a winch
    Slider,     // q = the travel along the parent's X; nothing else is free
    Pulley,     // q = |a - ga| + ratio |b - gb|: one rope over two fixed points
    Gear        // q = qa + ratio qb of two other joints, hinges or sliders
};

// What acts along a joint's one free coordinate q: metres and newtons, or for
// a hinge (q = its angle, counted on past a full turn) radians and N m.
// Everything is off by default. A hinge's ordinary limits are twistMin/Max.
struct JointAxis {
    static constexpr float kFree = 1.0e9f;
    float lo = -kFree, hi = kFree;          // hard limits; equal: q is held (a rod, meshed gears)
    float k = 0.0f, c = 0.0f;               // a spring to `rest` and its damper: N/m and N s/m,
    float hertz = 0.0f, zeta = 0.0f;        // or, instead, how fast it swings what it holds
    float rest = 0.0f;
    float springMax = kFree;                // N it gives at most: with k, a servo that can be overpowered
    bool  pullOnly = false;                 // the spring is a bungee: slack below rest
    // Motor: drives q at `speed` with motorMax at most. On a Distance or a
    // Pulley it is a winch: it winds `hi` in (speed < 0) or pays it out, and
    // what it is too weak to lift, its brake holds.
    float speed = 0.0f, motorMax = 0.0f;
    float friction = 0.0f;                  // dry: N or N m that has to be overcome to move at all
    float q = 0.0f;                         // where it is, kept by the solver
    float accLo = 0.0f, accHi = 0.0f, accSpring = 0.0f, accMotor = 0.0f, accFriction = 0.0f;
    void idle() { accLo = accHi = accSpring = accMotor = accFriction = 0.0f; }     // all switched off
    bool any() const {
        return k > 0.0f || c > 0.0f || hertz > 0.0f || motorMax > 0.0f || friction > 0.0f || lo > -kFree || hi < kFree;
    }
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
    // Strength. It never pulls harder than this - a truck does not stop dead
    // against a fence for the one sub step before the nails let go - and once
    // it has been overloaded for a whole outer step it breaks.
    float breakForce = 0.0f;                // N, 0 = never
    float breakTorque = 0.0f;               // N m, 0 = never
    bool  broken = false;
    float lastForce = 0.0f;                 // N, last sub step
    int   user = -1;
    // Solver state: impulses per sub step, kept for the warm start.
    Vec3  accP, accLock, accMotor;
    float accSwing = 0.0f, accSwing2 = 0.0f, accTwistLo = 0.0f, accTwistHi = 0.0f;
    float lastTorque = 0.0f;                // N m, last sub step
    bool  yielding = false;                 // it was asked for more than its strength
    float overloaded = 0.0f;                // s, so far
    // The sides stay groups of their own: solved together, but two crates on
    // one rope still hit each other. Off, they are one group and do not.
    bool  apart = false;
    bool  used = true;                      // false: the slot is free (removeJoint)
    JointAxis axis;
    Vec3  ga, gb;                           // Pulley: the fixed points, world
    float ratio = 1.0f;                     // Pulley, Gear
    int   ja = -1, jb = -1;                 // Gear: the two joints it meshes
    // A rope's links (Rope.h) point at each other and are solved as one, end
    // to end, however heavy what hangs on them.
    bool  chain = false;
    int   prev = -1, next = -1;
    float stretchK = 0.0f, stretchC = 0.0f; // N/m and N s/m of the rope this link stands for
    float crushK = 0.0f;                    // N/m when pushed together instead
    int   place = -1;                       // Rope.h: which of its rope's joints it is
    float pieceI = 0.0f, pieceL = 0.0f;     // the piece between this link and the next: inertia and length
    float bendC = 0.0f;                     // N m s: motorDamping while slack
};

// What is left of impulse `add` on top of `acc` for a joint that can take
// `cap` in all.
inline Vec3 heldTo(const Vec3& acc, const Vec3& add, float cap, bool& yielding) {
    const Vec3 sum = acc + add;
    const float l = length(sum);
    if (l <= cap) return add;
    yielding = true;
    return sum * (cap / l) - acc;
}

// A joint that gave way; see RigidSet::jointEvents.
struct JointEvent {
    int   joint = -1, a = -1, b = -1, user = -1;
    Vec3  at;                               // where, world
    float force = 0.0f, torque = 0.0f;      // what it was carrying
};

// Where a joint stands, from the bodies' poses: worked out once per sub step
// (positions do not move inside a velocity pass) and used by every row.
struct JointPose {
    Vec3 ra, rb;                            // anchor offsets (world)
    Vec3 C;                                 // anchor on a minus anchor on b (world)
    Vec3 X, Y, Z;                           // the parent's joint frame (world)
    Vec3 Xa;                                // the child's X (world)
    Vec3 T;                                 // twist rate = relative spin . T (not unit length)
    Quat R;                                 // the child's frame in the parent's
    float sy = 0.0f, sz = 0.0f;             // swing, radians, about the parent's Y and Z
    float twist = 0.0f;                     // radians, about X
    Vec3 motorOff, motorK;                  // the motor: how far off (rad), and what 1 N m s turns about X, Y, Z
    Vec3 k0, k1, k2;                        // the point's inverse mass matrix (rows)
    bool  kOk = false;
    bool  hasAxis = false;                  // AxisPose is filled in
};

// How a joint's q moves with its bodies: rate = sum of l.v + r.w over them,
// and what an impulse of one along it does to each (il, ir).
struct AxisPose {
    int   n = 0;
    int   body[4] = {};
    Vec3  l[4], r[4], il[4], ir[4];
    float invM = 0.0f;                      // 1 / the mass seen along q
    float invE = 0.0f;                      // the same with the joint's other rows holding: what a spring in Hz swings
    float cyy = 0.0f, cyz = 0.0f, czz = 0.0f;   // Slider: the inverse 2 x 2 across its axis
};

// A rope's link in the direct solve: its share of the factored system.
struct ChainPose {
    double d[6] = {};                       // inverse of the pivot, symmetric: xx xy xz yy yz zz
    double e[9] = {};                       // coupling to the next link
    double gamma = 0.0, bias = 0.0;         // softness, and speed per metre of stretch
    double rhs[3] = {};
    int    grip = -1;                       // the place in m_grips of the piece between this link and the next
    Vec3   was;                             // that piece, when it last went anywhere
    float  rest = 0.0f;                     // s since
};

// A piece of a tight rope and the contacts solved together with the rope.
struct ChainGrip {
    struct Row { Vec3 d, arm, turn; int contact = 0, way = 0; };    // way: 0 normal, 1 and 2 the tangents
    int    body = -1;
    int    ways = 0;                        // where to all that touches it pushes it
    Vec3   way[3];
    float  room[3] = {};                    // m, to that
    bool   pinched = false;                 // from two sides, or about to be
    bool   clamped = false;                 // and they are closer than half its thickness
    int    contacts = 0;
    int    contact[3] = {};
    float  give = 0.0f, back = 0.0f;        // softness of what holds it, and speed per metre it is in
    bool   on[3] = {};                      // holding, as far as is known yet
    float  soft[3] = {};                    // slide speed per friction impulse: 0 held, < 0 no friction
    float  lead[3][2] = {};                 // and the slide it would still pull at zero for: see brake()
    bool   stale = false;                   // changed since it was prepared
    int    rows = 0;
    Row    row[9];
    double s[81] = {};                      // inverse of how the rows push on each other
};

// One point of contact, found at the start of an outer step and solved every
// sub step of it (sequential impulses; see Rigid.cpp).
struct RigidContact {
    int   a = -1, b = -1;                   // bodies; b < 0: static (shape index in `shape`)
    int   shape = -2;                       // static shape, -1 ground, -2 = body b
    Vec3  la, lb;                           // anchors: on a (a's local), on b (b's local, or world if static)
    Vec3  ra, rb;                           // the anchors' offsets from the centres when found (world)
    Vec3  ga, gb;                           // the points the gap is followed by: la and lb, or on the axis of
                                            // something round that rolls
    float gap0 = 0.0f;                      // separation when found, less what those have in it
    Vec3  n;                                // from b into a
    Vec3  t1, t2;                           // tangents
    float massN = 0.0f, massT1 = 0.0f, massT2 = 0.0f;   // effective masses
    float lambdaN = 0.0f;                   // normal impulse per sub step (>= 0)
    float maxLambdaN = 0.0f;
    float jt1 = 0.0f, jt2 = 0.0f;           // friction impulse per sub step
    Vec3  jr;                               // rolling / spinning impulse per sub step (angular)
    float rolling = 0.0f;                   // m
    float vn0 = 0.0f;                       // normal speed when found (< 0 closing)
    float friction = 0.5f, restitution = 0.0f;
    float sumN = 0.0f;                      // normal impulse over the whole outer step
    Vec3  sumT;                             // friction impulse over it, on a (world)
    int16_t pieceA = -1, pieceB = -1;       // RigidShape::piece of the two
    uint8_t matA = 0, matB = 0;
    // Found again half way through the step (see spinsFast): this one has done
    // what it did, and stays only to be read.
    bool    spent = false;
    // Of something that goes farther in a step than it is thick: what it does
    // is a hit, over at once, and no guess at what the next sub step needs.
    bool    hit = false;
    bool  held = false;                     // a tight rope lies on it: lambdaN is solved with the rope
};

// A contact's separation as its bodies stand now, negative when they overlap.
// The one way to ask: the solver and the ropes must see the same gap.
inline float gapNow(const RigidBody& a, const RigidBody* b, const RigidContact& c) {
    float s = c.gap0 + dot(c.n, (a.x - a.foundX) + a.owed + rotate(a.q, c.ga));
    if (b) s -= dot(c.n, (b->x - b->foundX) + b->owed + rotate(b->q, c.gb));
    return s;
}

class RigidSet {
public:
    void clear();
    int  addBody(const RigidBody& b);       // its own group unless b.group is set
    int  newGroup();
    int  addJoint(const Joint& j);
    void removeBody(int i);                 // marks dead; the slot is reused; sleepers that touched it wake
    // Wakes what sleeps in or against this box. Call it when static shapes go
    // (StaticWorld::disable, removeCell): nothing there knows who lay on them.
    void wakeIn(const Vec3& lo, const Vec3& hi);
    // Loads put on sleepers are not kept for the day they wake (PhysWorld, every step).
    void dropLoads();
    // Takes a joint out between steps (its slot is reused: the number is dead
    // from then on). Whatever it alone held together becomes two groups that
    // hit each other and sleep by themselves, as when a joint breaks.
    void removeJoint(int i);
    void wakeJoint(int i);                  // after changing a motor, a winch, a limit
    float jointTravel(int i);               // a hinge's angle or a slider's travel, as its bodies stand now
    // Joints end to end in a row, each sharing a body with the next, solved as
    // one from here on (Rope.cpp).
    void chainJoints(const std::vector<int>& joints);
    // Joints that broke since the last clearJointEvents, oldest first, 256 at
    // most. A broken one keeps its slot until removeJoint.
    const std::vector<JointEvent>& jointEvents() const { return m_jointEvents; }
    void clearJointEvents() { m_jointEvents.clear(); }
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
    bool groupAwake(int g) const;           // or carried along by a kinematic body in it
    // A blow from outside (a bullet, a bumper, a kick): wakes the body's
    // group and changes its speed and spin at once.
    void applyImpulse(int body, const Vec3& impulse, const Vec3& worldPoint);
    void groupBounds(int g, float reach, Vec3& lo, Vec3& hi) const;
    float groupCost(int g) const;
    // For PhysWorld: groups held together by a joint that keeps them apart,
    // and the main thread's part of breaking, once every island is done.
    int   tieCount() const { return (int)m_ties.size(); }
    bool  tie(int k, int& ga, int& gb) const;
    void  settleJoints();

    // ---- stepping, per island (called by PhysWorld) ------------------------
    // Contact candidates against the static world for every body of a group.
    void beginGroup(int g, const StaticWorld& world, float stepDt);
    // Every contact of the listed groups (static world and each other), once
    // per outer step, with last step's impulses as the first guess.
    // `pairs`: the island's groups whose bounds overlap, two ints a pair,
    // from PhysWorld's grid - only those are tested body against body.
    void findContacts(const int* groups, int n, const int* pairs, int npairs, const StaticWorld& world,
                      float stepDt, std::vector<RigidContact>& out);
    // A sub step: velocities; warm start; solve joints and contacts; move;
    // relax joints and contacts.
    void integrateVelocities(const int* groups, int n, float h, const Vec3& gravity);
    void warmStart(std::vector<RigidContact>& contacts);
    void warmJoints(const int* groups, int n);
    void solveJoints(const int* groups, int n, float h, bool useBias, std::vector<RigidContact>* contacts = nullptr);
    void solveContacts(std::vector<RigidContact>& contacts, float h, bool useBias);
    void integratePositions(const int* groups, int n, float h);
    // After the sub steps: bounces, and the impulses kept for next step.
    void restitution(std::vector<RigidContact>& contacts);
    void storeContacts(const int* groups, int n, const std::vector<RigidContact>& contacts);
    // Does anything in these groups turn more than refreshTurn in a sub step
    // of h? Then the contacts found at the start of the step no longer cover
    // it: a 5 cm box glancing off a post at 100 km/h spins at several hundred
    // rad/s and turns right round in one step, and the corners that were at
    // the back go into the post. PhysWorld then finds them again. The same
    // for a small thing going fast that has been turned aside: what was found
    // was what lay in its old way.
    bool spinsFast(const int* groups, int n, float h) const;
    // How long the group has been still (0 while anything in it moves).
    float endGroup(int g, float stepDt);
    // Bodies resting on each other sleep together or not at all: a box that
    // slept alone would be woken again by its awake neighbour every step.
    // PhysWorld puts a whole island to sleep once all of it is still.
    void sleepGroup(int g);

    float sleepSpeed = 0.05f;
    float sleepSpin = 0.08f;
    float sleepTime = 0.5f;
    // Overlap is pushed out by a spring-damper this stiff and this damped,
    // never faster than maxDepenetration; the relax pass takes the push-out
    // speed back, so a body spawned inside something comes out without
    // flying off.
    float contactHertz = 120.0f;    // capped at a quarter of the sub step rate
    float contactDamping = 10.0f;    // damping ratio
    float maxDepenetration = 2.0f;   // m/s
    int   contactIterations = 1;     // solve passes per sub step
    int   jointPasses = 2;           // 1 forward, 2 forward and back, ...
    // Joint drift is corrected by a spring this stiff (capped at a quarter of
    // the sub step rate) and this damped.
    float jointHertz = 240.0f;
    float jointDamping = 2.0f;       // damping ratio
    float restitutionSpeed = 0.5f;   // m/s: slower impacts do not bounce
    // Points this close (plus what the bodies can travel in a step) are
    // contacts from the start of the step: they push only once they touch.
    float contactMargin = 0.01f;     // m
    float refreshTurn = 0.08f;       // rad per sub step, see spinsFast()
    // No body turns more than this in one sub step, whatever hit it: a
    // safety net under the contacts, not a speed anything reaches in play.
    float maxTurn = 0.25f * PI;      // rad per sub step
    // Turning faster than this, a body keeps its angular momentum and its
    // spin follows from where it has turned to. The plain step of the
    // gyroscopic term feeds a long thin thing energy: a stick thrown with a
    // spin of 10 rad/s had seven times its energy after four seconds of flight.
    float whirlSpin = 2.0f;          // rad/s

private:
    struct Cand { int body; int shape; };   // shape -1 = ground
    // A point on its way to being a contact: about body a's centre.
    struct Touch { Vec3 n, pa, pb; int16_t pieceA = -1, pieceB = -1; uint8_t matA = 0, matB = 0; };
    static const int kTouch = 96;
    struct Touches {                        // room for them, not cleared: most bodies need four
        alignas(Touch) unsigned char raw[sizeof(Touch) * kTouch];
        Touch* data() { return reinterpret_cast<Touch*>(raw); }
    };
    int  thinOut(Touch* t, int n, int body, int other) const;
    // The contact points a body ended last step with, for the warm start.
    struct ContactMemo {
        static const int kMax = 24;
        struct Point { int other; uint32_t life; Vec3 la; float lambdaN; Vec3 jt; Vec3 jr; };
        int n = 0;
        uint32_t used = 0;                   // matched this step
        uint32_t life = 0;                   // how many bodies this slot has had before
        Point pt[kMax];
    };
    void staticContacts(int body, int shape, const StaticWorld& world, float stepDt,
                        std::vector<RigidContact>& out);
    int  sweptContacts(const ConvexShape& A, const ConvexShape& B, const Vec3& go,
                       const Vec3& turnA, const Vec3& turnB, const Vec3& atB, float margin, float whole, Touch* t, int room) const;
    bool strayed(const RigidBody& b, float h) const;
    bool swings(const RigidBody& b, float h) const;
    // A piece of a rope goes where the rope lets it, not on by itself: what is
    // done for a thin thing in flight (swept contacts, a blow over at once,
    // looking again half way) lets go of it on the edge it lies on.
    bool onRope(int body) const { return m_bodies[(size_t)body].ropePiece; }
    void addContact(int a, int b, int shape, const Touch& t, bool hit, std::vector<RigidContact>& out);
    void warmFrom(int body, int other, const Vec3& at, RigidContact& c);
    void solveJoint(Joint& j, const JointPose& p, RigidBody& a, RigidBody* b, float h, bool useBias);
    void prepareJoints(const int* groups, int n);
    // Constraint.cpp
    void prepareAxis(int ji);
    void warmAxis(int ji);
    void solveAxis(int ji, float h, bool useBias, bool first);
    void layChains(const int* groups, int n, float h, std::vector<RigidContact>& contacts);
    void pressGrip(ChainGrip& g, float h, std::vector<RigidContact>& contacts);
    bool sortGrip(ChainGrip& g, float h, std::vector<RigidContact>& contacts, int round);
    // Between this link and the next there is a piece of rope, not something
    // tied into it.
    bool ropeAfter(int ji) const { return m_joints[(size_t)ji].next >= 0 && m_joints[(size_t)ji].pieceI > 0.0f; }
    ChainGrip* gripOf(int ji) {             // of a link of a rope: its piece's contacts, if there are any
        const int at = ropeAfter(ji) ? m_cpose[(size_t)ji].grip : -1;
        return at >= 0 && m_grips[(size_t)at].contacts ? &m_grips[(size_t)at] : nullptr;
    }
    void prepareGrip(ChainGrip& g, const std::vector<RigidContact>& contacts);
    void prepareChain(int head, float h, const std::vector<RigidContact>* contacts);
    void poseLink(int ji);
    void bendLink(int ji, float h);
    void steadyChain(int head, float h);
    void setPiece(int ji, float inertia);
    void solveChain(int head, float h, bool first, std::vector<RigidContact>* contacts);
    void sweepChain(int head);
    bool holds(int head) const;
    void solveWeld(Joint& j, const JointPose& p, RigidBody& a, RigidBody* b, float h, bool useBias);
    int  chainHead(int ji) const;
    void poseJoint(int ji);
    bool tiedInto(int body, int ji) const;
    void unchain(int ji);
    void strain(int ji, float h);
    void jointGave(int ji);
    void dropJoint(int ji);
    void bodyGone(int body);
    void splitAt(int a, int b);
    bool jointsBusy(int g) const;
    bool pieceRests(int ji, const RigidBody& b, float stepDt);
    std::vector<JointPose> m_jpose;                  // by joint
    std::vector<AxisPose>  m_apose;                  // by joint
    std::vector<ChainPose> m_cpose;                  // by joint
    std::vector<int>       m_ties;                   // joints with `apart`
    std::vector<int>       m_freeJoints;
    std::vector<int>       m_freeGroups;
    std::vector<ChainGrip> m_grips;                  // by ChainPose::grip
    std::vector<float>     m_leaners;                // by body, scratch: how many of a rope's equations it is in
    std::vector<int>       m_chainAt;                // by body: the link before it, if it is a piece of a rope
    std::vector<uint8_t>   m_tiedIn;                 // by body: something is, or was, tied into the middle of a rope
    std::vector<uint8_t>   m_groupGave;              // by group: a joint of it broke this step
    std::vector<JointEvent> m_jointEvents;
    std::vector<int>       m_walk, m_side;           // splitAt's scratch
    std::vector<ContactMemo> m_memo;                 // by body
    std::vector<RigidBody> m_bodies;
    std::vector<Joint>     m_joints;
    std::vector<std::vector<int>> m_groupBodies;
    std::vector<std::vector<int>> m_groupJoints;
    std::vector<std::vector<Cand>> m_groupCand;
    std::vector<std::vector<int>>  m_groupShapes;   // query scratch, one per group
    std::vector<int> m_free;
};

// ---- rigid primitives, exposed for the car and the tests ----------------
// Generalised inverse mass of a body for a correction along n at offset r.
float rigidInvMassAt(const RigidBody& b, const Vec3& r, const Vec3& n);
// Apply a positional correction impulse p (kg m) at offset r (sign +).
void  rigidApplyPositional(RigidBody& b, const Vec3& p, const Vec3& r);
// Apply an angular correction impulse (kg m^2 rad), world axis.
void  rigidApplyAngular(RigidBody& b, const Vec3& p);
float rigidInvInertiaAbout(const RigidBody& b, const Vec3& axisWorld);

} // namespace pm
