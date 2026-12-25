// =============================================================================
//  ActiveBody.h - a person as sixteen rigid parts with muscles.
//
//  Built from this person's own rig and weight: sizes from the rig's bones and
//  flesh, masses from the shares in BodyTypes and how much of each part there is, joints with anatomical limits, and on each
//  joint a motor as strong as the muscle there (docs/physics/PLAN.md, 5.2).
//  It takes the body over from the animation with the speeds the last two
//  poses had, lets the solver carry it, and hands a pose back.
//
//      takeOver(now, before, dt)      pose -> parts
//      each frame:  setGoal(goal);  world.step(dt);  sense();  writePose(p);
//      release()                      parts out of the world
//
//  This is the only class that touches the physics; what the muscles are for
//  is decided elsewhere (BodyBehaviour) and arrives as a BodyGoal.
//
//  How a goal is obeyed:
//    pose, strength, stiffness   motor targets, torque caps and springs
//    reach                       two bone IK from where the shoulder or the
//                                hip really is, worked out again every step
//    grip                        a point joint from the palm to the world that
//                                lets go above its force
//    aid                         a force and a torque on the pelvis, never more
//                                than that share of body weight
//    path                        the parts are drawn to the pose's places
//
//  Threads: everything here runs on the thread that steps the world.
//  Lifetime: the parts stay in the RigidSet for good once made (parked far
//  below the map while released), so taking over again allocates nothing. An
//  ActiveBody must be destroyed, or detach()ed, before its PhysWorld is.
// =============================================================================
#pragma once
#include "BodyTypes.h"
#include "../phys/World.h"

namespace pm {

class ActiveBody final : public PhysStepHook {
public:
    ActiveBody() = default;
    ~ActiveBody() override;
    ActiveBody(const ActiveBody&) = delete;
    ActiveBody& operator=(const ActiveBody&) = delete;

    // ---- the agreed interface (docs/body/PLAN.md, 3) ------------------------
    void init(const HumanRig& rig, const Physique& phys, PhysWorld& world);
    void takeOver(const Pose& now, const Pose& before, float dt);
    void release();
    bool active() const { return m_active; }
    // A blow at world point `at`. More than a light part can carry goes on up
    // the limb, the way it would through a real arm.
    void impulse(Part p, const Vec3& J, const Vec3& at);
    void setGoal(const BodyGoal& g);        // once a frame, before PhysWorld::step
    const BodySense& sense();               // after PhysWorld::step
    void writePose(Pose& out) const;        // bones keep their lengths
    float worstJointError(Part* which = nullptr) const;      // rad past a limit
    float deepest(Part* which = nullptr) const;              // m below the surface it is on

    // ---- additions ----------------------------------------------------------
    // The person half of the sense, which the physics cannot know.
    void setPerson(float health, float strain, const float limp[2], bool conscious, bool alive);
    // Everything at once, m/s: a car's speed for someone who falls out of it.
    void addVelocity(const Vec3& dv);
    bool asleep() const;
    void slick(float seconds);         // the soles find nothing to hold on to
    void sleep();                      // now, whatever still moves by a hair
    void wake();
    bool gripping(Limb l) const;            // tied to the world right now
    float gripForce(Limb l) const;          // N on that tie, over the last tenth of a second
    float worstJointGap() const;            // m the two ends of a joint are apart
    // Rad by which a pose asks more of a joint than this person has, and which
    // part's joint it is: for whoever writes a goal. The motors are only ever
    // sent to the nearest place inside the limits.
    float poseExcess(const Pose& p, Part* worst = nullptr) const;
    float kinetic() const;                  // J
    Vec3 palm(int side) const;              // world, middle of the palm
    Vec3 sole(int side) const;              // world, under the ankle and the ball
    // Takes the parts out of the world for good. After this init() is needed.
    void detach();
    int  rigidOf(Part p) const { return m_made ? m_body[(int)p] : -1; }
    int  group() const { return m_group; }
    PhysWorld* world() const { return m_world; }
    const HumanRig* rig() const { return m_rig; }
    const Physique& physique() const { return m_phys; }
    float takeoverAge() const { return m_age; }
    // RigidBody::user of the parts says which part of a person it is, for
    // whoever finds one in a contact.
    static constexpr int kPartUser = -7700;
    static bool isPart(int user) { return user <= kPartUser && user > kPartUser - kPartCount; }
    static Part partOfUser(int user) { return (Part)(kPartUser - user); }

    // PhysStepHook
    void beforeStep(float stepDt) override;
    void afterStep(float stepDt) override;

    struct Config {
        float blendIn = 0.25f;        // s for the pose's own quirks to fade into the parts' own
        float motorTurn = 0.25f;      // rad of error at which a muscle gives all it has
        float motorLag = 0.05f;       // s, least damping over stiffness of a motor
        float slackTone = 0.02f;      // share of the torque a slack joint still resists with
        float restDead = 0.07f;       // rad a goal may wander about somebody lying still before they mind
        float reachAssist = 0.25f;    // share of the arm's own strength that corrects the last cm
        float pathSpeed = 4.5f;       // m/s at most, closing on a pose that owns the body (goal.path)
        float pathTip = 0.05f;        // share of that pull left to a hand that is touching something
        float maxPartSpeed = 14.0f;   // m/s one blow may give a part before the next one takes over
        float graspReach = 0.09f;     // m from the middle of the palm to what the fingers can close on
        float gripGive = 0.10f;       // s a load is averaged over before the fingers open: the arm stretching
        float slimInertia = 0.4f;     // least share of its largest inertia a limb part has about any axis
    } cfg;

private:
    static constexpr int kJoints = kPartCount - 1;      // joint i hangs part i + 1
    struct JointSpec {
        JointKind kind = JointKind::Cone;
        Vec3 pa, pb;                  // anchors in the child's and the parent's frames
        Quat fa, fb;
        float swingY = 0, swingZ = 0, twistMin = 0, twistMax = 0;
        // The turn about the limb comes before the bend, not after: a forearm
        // turns the wrist over, and the wrist then bends about its own axes.
        bool  twistFirst = false;
        float torque = 0;             // N m, this person's
        float k = 0, c = 0;           // N m / rad, N m s / rad at full strength
    };
    struct PartState { Vec3 x; Quat q; };
    struct Frames { Quat fa, fb; };

    void buildSpecs();
    void makeSlots();
    void placeJoints(float blend);
    void park();
    void parkGrips();
    void flattenFoot(int side, PartState& foot) const;
    void fitPath(PartState want[kPartCount]) const;
    void setMotors();
    void applyReach(float stepDt);
    void applyAid(float stepDt);
    void applyPath(float stepDt);
    void updateGrips(float stepDt);
    Quat clampToLimits(int j, const Quat& R, float share) const;
    Quat jointRel(int j) const;       // the child's frame in the parent's, now
    // "rel" below is the child bone's rotation in the parent bone's axes.
    Frames framesFor(int j, const Quat& rel) const;     // joint axes, for a joint bent like that
    Quat clampRel(int j, const Quat& rel, float share) const;
    float excessRel(int j, const Quat& rel) const;
    bool  armTurned(int side, const Quat& chest, const Quat& upper, const Quat& lower) const;
    void turnFrames(int j);           // the solver's axes after the joint as it is now
    void goalWorld(PartState out[kPartCount]) const;
    float limitExcess(int j, const Quat& R) const;
    Vec3 limbTip(int limb) const;
    float tipSticks(int limb, const Vec3& N) const;

    const HumanRig* m_rig = nullptr;
    Physique  m_phys;
    PhysWorld* m_world = nullptr;
    uint64_t  m_seen = 0;                 // the rig's version the parts were measured from
    float     m_share[kPartCount] = {};   // of this person's mass
    bool      m_made = false, m_active = false;
    int       m_group = -1;
    int       m_body[kPartCount] = {};
    int       m_joint[kJoints] = {};
    int       m_grip[kLimbCount] = {};
    RigidBody m_proto[kPartCount];
    Vec3      m_centre[kPartCount];       // part centre in its bone's frame
    JointSpec m_spec[kJoints];

    // The hand-over: what the animation's pose had that the parts' own shape
    // does not (a shrug, an elbow a few degrees off its hinge), fading out.
    float m_age = 0.0f, m_slick = 0.0f;
    Vec3  m_pa0[kJoints], m_pb0[kJoints];
    Quat  m_fix0[kJoints];                // the child's axes, turned to where no limit was passed
    Quat  m_twist0[kPartCount];           // bone = part * this, at the hand-over
    Quat  m_spine0, m_neck0;              // the in-between bones against their rule
    std::vector<Quat> m_local0;           // every bone's local rotation then

    BodyGoal m_goal;
    Quat  m_want[kJoints];                // the pose's bend of each joint, inside the limits (rel)
    Frames m_frames[kJoints];
    Quat  m_asked[kJoints];               // ... as asked for this frame
    Quat  m_sleptWith[kJoints];           // ... and when it dropped off
    Quat  m_hold[kJoints];                // the bend a slack joint drags at
    float m_calm = 0.0f;                  // 1 = lying and hardly moving
    PartState m_pathFrom[kPartCount], m_pathTo[kPartCount];
    int   m_stepsSinceGoal = 0, m_stepsPerGoal = 4;
    bool  m_havePath = false;
    float m_swivel[kLimbCount] = {};      // of the elbow about the line shoulder - hand, rad
    float m_swivelTry[kLimbCount] = { 0.05f, 0.05f, 0.05f, 0.05f };     // ... and where it looks next
    struct Grip { bool on = false, lost = false; Vec3 at, from; float t = 0, load = 0; } m_gripState[kLimbCount];

    BodySense m_sense;
    struct Touch { bool now = false, before = false; Vec3 n, p; float hit = 0, speed = 0; } m_touch[kPartCount];
    Vec3  m_velBefore[kPartCount], m_spinBefore[kPartCount];
    bool  m_senseFresh = false;
    float m_air = 0.0f;
};

} // namespace pm
