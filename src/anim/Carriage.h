// =============================================================================
//  Carriage.h - how a body of this weight, muscle and age carries itself.
//
//  Three places, because a gait has three:
//
//    1. gait()    numbers for Locomotion::cfg: where the feet are planted, how
//                 long a step is, how far the arms swing. The gait puts the feet
//                 there itself, so a wide stance is a wide PLANT and not a foot
//                 pulled aside under a finished pose: nothing slides.
//    2. update()  a layer over the finished pose: sway, stoop, the shoulders of a
//                 big back, arms held clear of a thick trunk. It takes the soles
//                 as they come and never moves one.
//    3. tune()    how willingly the body sets off, coasts and turns. Speed, force
//                 and stamina are NOT here: Physique has them from the mass.
//
//  Manner is all of it as numbers, every one 0 for today's gait. An ordinary
//  figure of thirty gives exactly zeros: gait() returns its argument and update()
//  leaves the pose alone, to the last bit.
//
//  Time: the manner goes over to a new body on a slow spring and every spring is
//  the exact solution over the frame, so 15 and 144 frames a second agree.
//  Sources, measurements, wiring: docs/anatomy/carriage.md
// =============================================================================
#pragma once
#include "BodyShape.h"
#include "Locomotion.h"
#include "Skeleton.h"

namespace pm {

struct Manner {
    // --- for the gait ---
    float step = 0;        // share the step is longer (+) or shorter (-)
    float width = 0;       // share the feet land further apart at a walk
    float stand = 0;       // metres more from the middle to each foot, standing and running
    float legRoom = 0;     // metres more between the ankles as one leg passes the other
    float toeOut = 0;      // rad
    float lift = 0;        // share the foot is carried higher
    float swing = 0;       // share the arms swing further
    // --- for the pose ---
    float sway = 0;        // rad the trunk goes over the foot that stands
    float shift = 0;       // metres the hips go there with it
    float stoop = 0;       // rad the upper back is bent forward
    float leanBack = 0;    // rad the trunk leans back against a belly
    float bend = 0;        // metres the hips are carried lower: knees never quite straight
    float spring = 0;      // metres the hips sink between two steps and rise over the foot
    float armOut = 0;      // rad the upper arm is held off the trunk
    float girdle = 0;      // share the shoulders turn further with the chest
    float kneesOut = 0;    // how much the knees look outwards, 0..1
    float hipDrop = 0;     // rad the hip of the leg in the air hangs lower
    float hipTurn = 0;     // share the pelvis turns further with the step
    float shuffle = 0;     // 0..1: runs flat, short and quick, with next to no flight
    float squat = 0;       // share they crouch less deep: belly and thighs are in the way
    // --- for the controller ---
    float heavy = 0;       // 0..1: slow to set off, to stop and to turn
    float care = 0;        // 0..1: careful in turns and on stairs
    // --- the flesh the arms have to go round, over the ordinary body's ---
    float hipsX = 0, hipsZ = 0, bellyX = 0, bellyZ = 0, chestX = 0, chestZ = 0;
    float upperArm = 0, forearm = 0, thigh = 0, shin = 0, neck = 0;

    static constexpr int kCount = 33;
    float*       data()       { return &step; }
    const float* data() const { return &step; }
    bool ordinary() const { for (int i = 0; i < kCount; ++i) if (data()[i] != 0.0f) return false; return true; }
};
static_assert(sizeof(Manner) == sizeof(float) * Manner::kCount, "Manner is a row of floats");

// Age and sex come from the physique; its mass is not read (see tune above).
// `seed`: who it is among people of one build; 0 is nobody in particular, without habits.
Manner mannerOf(const FigureShape& shape, const Physique& who, uint32_t seed = 0);

// The flesh of a plan taken to a shape: how the present body mesh can wear a
// figure through BodyFit until the new one is there. Ordinary changes nothing.
void wearShape(BodyPlan& plan, const FigureShape& shape, float female);

struct CarriageInput {
    float allow = 1.0f;     // 0: something else owns the body (a fall, a seat, water, an aim). Leaves in 0.15 s
    float arms = 1.0f;      // 0: the hands hold something, leave them alone
};

class Carriage {
public:
    void init(const HumanRig* rig) { m_rig = rig; m_known = false; reset(); }
    void reset();                                            // forgets the motion, keeps the body
    // Say it every frame, also while something else has the body (a fall, a car): frames said
    // without an update() are how the manner knows to come back softly. The first body is
    // there at once, the next ones are grown into.
    void setBody(const FigureShape& shape, const Physique& who, uint32_t seed = 0) { setManner(mannerOf(shape, who, seed)); }
    void setManner(const Manner& m);

    // `base` = the person's own cfg, kept by the caller, never the last answer.
    LocoConfig gait(const LocoConfig& base) const;
    // Likewise: from the numbers Character::applyPhysique left.
    MoveConfig tune(const MoveConfig& base) const;
    // For the speed a walker is asked for: under 1 on stairs, for the old and the stout.
    float stairPace() const;

    // After Locomotion::update and Alive::update of the same frame, before anything
    // puts the hands on a thing. Wants the world transforms and leaves them computed.
    void update(const CarriageInput& in, const CharacterState& cs, const Locomotion& loco, float dt, Pose& pose);

    // The same heights the gait plants its feet on. With them the old and the heavy see a stair
    // before they stand on it, and a slope is no stair. Without: known from the feet, a step late.
    void setHeightQuery(Locomotion::HeightFn fn, void* user) { m_height = fn; m_heightUser = user; }

    // For a body on a chair or on the way to one (SitDown, SeatedPose), after its update.
    void seat(float dt, Pose& pose);

    const Manner& manner() const { return m_now; }
    float load() const { return m_load.x; }                  // -1 over the left foot .. +1 the right
    float stairs() const { return m_stairs.x; }
    float armOpen(int i) const { return m_open[i].x; }         // rad the trunk asked for

private:
    // Critically damped, exact for a target held over the frame.
    struct Soft {
        float x = 0, v = 0;
        void step(float to, float hz, float dt);
    };
    float oneTread() const;                                 // 1: a stair is climbed tread by tread
    void  dropArms();
    void  grow(float dt);
    void  arms(float w, float low, float dt, Pose& pose);
    void  reach(int i, const Vec3& at, const Vec3& towards, Pose& pose) const;
    float inside(const Pose& pose, const Vec3& p, float skin) const;

    const HumanRig* m_rig = nullptr;
    Manner m_now, m_to;
    Soft   m_way[Manner::kCount];
    bool   m_known = false, m_grounded = false;
    int    m_missed = 0;                                    // frames without update() or seat()
    float  m_run = 0.0f;
    Soft   m_load, m_stairs;
    float  m_allow = 1.0f, m_arms = 1.0f, m_low = 1.0f;
    Soft   m_open[2], m_fore[2], m_met;
    float  m_most[2] = { 0, 0 }, m_mostFore[2] = { 0, 0 };
    float  m_planted[2] = { 0, 0 };
    Locomotion::HeightFn m_height = nullptr;
    void*  m_heightUser = nullptr;
};

} // namespace pm
