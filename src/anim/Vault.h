// =============================================================================
//  Vault.h - climbing over a low obstacle.
//
//  A body that walks into a waist-high box currently just stops. The interesting
//  part is the half-second in between: a hand on the lip, the trailing foot
//  pushes, the lead foot clears, and you land on the other side. Same idea as
//  VehicleEntry and Knockdown's get-up - a scripted PATH of pelvis and feet,
//  not a scripted pose, so a short body and a tall one both clear the same
//  fence for different reasons (reach, time) rather than because somebody
//  authored two clips.
//
//  Nothing here knows what a fence is. It is handed axis-aligned boxes (the
//  same Obstacle the crowd already walks around) and a body height. It
//  answers two questions:
//
//      1. is there a vault in this facing, and of what kind?
//      2. if you commit, where are the feet / pelvis this frame?
//
//  Three kinds, decided by geometry rather than a tag on the box:
//
//      Step    - a kerb or low crate: one foot up and over
//      Vault   - a thin rail or fence: both hands, the body swings
//      Mantle  - a thicker crate: a knee on the lip, then a drop
//
//  A wall that is too tall, a building that is too thick, a landing that is
//  already occupied - those are not vaults. The probe says no, and the
//  controller keeps walking.
//
//  Units: metres, seconds, left-handed like the rest of the engine.
// =============================================================================
#pragma once
#include "Skeleton.h"
#include "../game/Physique.h"

namespace pm {

struct VaultBox {
    Vec3 center, half;
};

enum class VaultKind : uint8_t { None = 0, Step, Vault, Mantle };

enum class VaultStage : uint8_t { None = 0, Plant, Hang, Swing, Land };

struct VaultConfig {
    float reach         = 0.95f;   // how far ahead the probe looks
    float minAlign      = 0.52f;   // facing must point into the face
    float minHeight     = 0.18f;   // under this you just walk
    float maxHeightFrac = 0.78f;   // of body height - a 1.9 m wall is a wall
    float maxThickness  = 1.20f;   // thicker than this is a building
    float standGap      = 0.42f;   // feet from the face, both sides
    float maxSideSlip   = 0.55f;   // how far past the face edge is still "in front"
    float stepHeight    = 0.40f;   // at or under: a step, not a vault
    float vaultThick    = 0.50f;   // at or under, and not a step: a vault
    float stepTime      = 0.48f;
    float vaultTime     = 0.82f;
    float mantleTime    = 1.22f;
};

struct VaultOffer {
    bool      ok = false;
    VaultKind kind = VaultKind::None;
    Vec3      approach;            // ground, this side
    Vec3      lip;                 // top of the face, at the contact
    Vec3      land;                // ground, far side
    Vec3      normal;              // outward from the box, toward the body
    float     height = 0.0f;       // lip y - ground y
    float     thickness = 0.0f;
    float     align = 0.0f;        // facing · -normal
    float     dist = 99.0f;        // feet to the face, metres
    int       box = -1;
};

const char* vaultKindName(VaultKind k);
const char* vaultStageName(VaultStage s);

// Pure geometry. `bodyHeight` is soles-to-crown. The nearest legal face wins.
// `heightFn` is the far side (and the approach) as their own ground: a fence
// on a drop lands lower, not at the height you started from. Optional - a
// test without one is a single plane, which is what the yard fence is.
VaultOffer findVault(const Vec3& feet, float yaw, float groundY,
                     float bodyHeight, const VaultBox* boxes, int count,
                     const VaultConfig& cfg = VaultConfig(),
                     float (*heightFn)(void*, float, float) = nullptr,
                     void* heightUser = nullptr);

class Vault {
public:
    void init(HumanRig* rig);
    void reset();

    // The body doing the climbing. Reach and how long a move takes both scale
    // with stature: a short person cannot clear a lip a tall one hangs on,
    // and a long body takes a little longer to fold over the same rail.
    void setBody(const Physique& p);
    void setBody(float height, float mass = kRefMass);
    float bodyHeight() const { return m_height; }

    VaultOffer probe(const Vec3& feet, float yaw, float groundY,
                     const VaultBox* boxes, int count,
                     float (*heightFn)(void*, float, float) = nullptr,
                     void* heightUser = nullptr, float speed = 0.0f) const;

    // Starts the move. False if the offer is empty or a climb is already on.
    // `speed` is how fast the body arrives, m/s: a run makes it short and most
    // of it is left on the far side.
    bool begin(const VaultOffer& o, const Vec3& feet, float yaw, float speed = 0.0f);

    // The box moved. The path is the same climb, on the new mark, so a
    // crate you are halfway over does not leave you hanging in the air.
    void carry(const Vec3& d);

    bool       active() const { return m_stage != VaultStage::None; }
    VaultStage stage() const { return m_stage; }
    VaultKind  kind()  const { return m_offer.kind; }
    const VaultOffer& offer() const { return m_offer; }

    Vec3  feet() const { return m_feet; }
    float yaw()  const { return m_yaw; }
    int   lead() const { return m_lead; }       // the foot that lands last, 0 left
    float u()    const { return m_u; }          // 0..1 through the whole move
    float lipClearance() const { return m_clear; } // how far the pelvis is above the lip
    // Average XZ speed of the path. The gait takes over with this rather
    // than from a dead stop, which is what teleporting onto the far side
    // used to do to a running vault.
    Vec3  leftoverVel() const { return m_leftover; }

    // What the legs have to catch on the far side. The path is not a
    // free fall from the lip - hands take a vault, a step is meant to
    // be planted - but a drop off the far bank is still a drop, and
    // leftover speed is still a leftover.
    struct Landing {
        VaultKind kind = VaultKind::None;
        float drop = 0.0f;         // lip.y - land.y, metres
        float bank = 0.0f;         // approach.y - land.y, metres
        float speed = 0.0f;        // leftover XZ, m/s
        float effective = 0.0f;    // metres the legs actually catch
        float landVy = 0.0f;       // -sqrt(2 g effective)
    };
    const Landing& landing() const { return m_landing; }

    // Shin-height on dry shoes, then wet / limp / leftover shrink it.
    float absorbDrop(float grip, float limp) const;
    bool  shouldTrip(float grip, float limp) const;
    float tripStrength(float grip, float limp) const;

    // True on the single frame the move finished. Clears itself.
    bool consumeFinished() { const bool f = m_finished; m_finished = false; return f; }

    // Advances the path and writes the pose. The caller teleports the
    // controller onto feet() afterwards, the same way VehicleEntry does.
    void update(float dt, Pose& out);

    VaultConfig cfg;

private:
    struct Targets {
        Vec3  pelvis;
        Quat  bodyRot = Quat::identity();
        Vec3  foot[2];
        Vec3  hand[2];
        float pitch[2] = {};       // toes down, rad
        float lean = 0.0f, roll = 0.0f;
        float poleOut = 0.0f;      // knees out to this side
        float handW[2] = {};
    };

    float stageEnd() const;
    float moveTime() const;
    void  advance();
    void  evaluate(Targets& t) const;
    void  buildPose(const Targets& t, Pose& pose) const;
    Vec3  stanceFoot(const Vec3& at, float yaw, int side) const;
    Vec3  footArc(const Vec3& a, const Vec3& b, float e, float clear) const;
    void  writeLanding();

    HumanRig*  m_rig = nullptr;
    Physique   m_phys;
    float      m_height = kRefHeight;
    VaultOffer m_offer;
    VaultStage m_stage = VaultStage::None;
    Vec3       m_startFeet;
    Vec3       m_startStance[2];
    Vec3       m_landStance[2];
    Vec3       m_feet;
    float      m_yaw = 0.0f, m_yaw0 = 0.0f, m_yaw1 = 0.0f;
    float      m_speed = 0.0f;      // as it arrived
    float      m_t = 0.0f;
    float      m_u = 0.0f;
    float      m_clear = 0.0f;
    Vec3       m_leftover;
    int        m_lead = 1;          // 0 left, 1 right - the first foot over
    bool       m_finished = false;
    Landing    m_landing;
};

} // namespace pm
