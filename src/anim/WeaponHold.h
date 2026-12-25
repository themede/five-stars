// =============================================================================
//  WeaponHold.h - two hands on a gun, whatever the body underneath is doing.
//
//  The aim layer in Locomotion puts the WRIST on the grip and lets the hand
//  hang from it, which is right for a box and wrong for anything with a pistol
//  grip and a handguard. And with the aim off there was no hold at all: the gun
//  hung off a swinging arm.
//
//  So this runs last, over a finished pose. It decides where the weapon is -
//  low ready, port arms at a run, shouldered on the aim line - and then closes
//  both hands round it: the hand meshes are modelled gripping a bar that runs
//  along the hand bone's local Z, so a grip is a point and an axis, nothing
//  else. The weapon leads and the arms follow, which is why the muzzle stays
//  steady while the feet do not.
//
//  Nothing here knows which weapon it is. WeaponGrip is the whole contract.
// =============================================================================
#pragma once
#include "Skeleton.h"

namespace pm {

// In weapon space: origin where the right hand holds it, +Z along the bore,
// +Y up, +X to the right. Metres.
struct WeaponGrip {
    Vec3 right     = Vec3(0.0f, -0.048f, -0.030f);
    Vec3 rightAxis = Vec3(0.0f,  1.0f,    0.28f);   // up the pistol grip
    Vec3 left      = Vec3(0.0f,  0.036f,  0.225f);
    Vec3 leftAxis  = Vec3(0.0f,  0.0f,    1.0f);    // along the handguard
    Vec3 leftPalm  = Vec3(0.5f,  0.85f,   0.0f);    // which way that palm faces
    // A short gun is held out in front of the sternum, a long one is carried
    // across it.
    bool longGun = true;
    // Not a weapon at all: a box, a ball, a stack of plates. Both hands on its
    // sides, level before the belly, however the body is built. `half` is half
    // of its size; `aim` is ignored.
    bool carry = false;
    Vec3 half  = Vec3(0.0f, 0.0f, 0.0f);
    // How far it reaches behind the right hand and how thick it is: that much is
    // kept out of the chest it is held against.
    float back  = 0.16f;
    float thick = 0.050f;
    static WeaponGrip thing(const Vec3& halfSize) {
        WeaponGrip g;
        g.carry = true; g.longGun = false; g.half = halfSize;
        g.right = Vec3( halfSize.x, 0.0f, 0.0f); g.left = Vec3(-halfSize.x, 0.0f, 0.0f);
        g.rightAxis = g.leftAxis = Vec3(0.0f, 1.0f, 0.28f);
        g.leftPalm = Vec3(1.0f, 0.0f, 0.0f);
        return g;
    }
};

struct WeaponHoldInput {
    bool  armed  = false;     // there is a weapon at all
    bool  hands  = false;     // both hands are free to hold it
    bool  slung  = false;     // it is on the back: swimming, climbing
    float aim    = 0.0f;      // 1 = on the aim line
    Vec3  aimDir = Vec3(0, 0, 1);
    float sprint = 0.0f;      // 1 = flat out, weapon comes up across the chest
};

class WeaponHold {
public:
    void init(const HumanRig* rig);
    void reset();

    // `pose` must be complete. Arms are rewritten by `weight()`, world
    // transforms are left valid.
    void update(float dt, const WeaponHoldInput& in, const WeaponGrip& grip, Pose& pose);

    const Vec3& gripPos() const { return m_pos; }   // weapon origin, world
    const Quat& gripRot() const { return m_rot; }   // +Z along the bore
    float weight() const { return m_weight; }
    float aim()    const { return m_aim; }
    // How far back along the handguard the support hand had to come, metres.
    float leftSlide() const { return m_slide; }

private:
    void changeGrip(const WeaponGrip& to, bool fresh, float dt);
    void turnToAim(const WeaponHoldInput& in, float s, float dt, Pose& pose);
    void solveArm(Pose& p, int side, const Vec3& gripWorld,
                  const Vec3& hx, const Vec3& hy, const Vec3& hz,
                  const Vec3& pole) const;

    const HumanRig* m_rig = nullptr;
    float m_weight = 0.0f;         // eased, and the straight ramps under them
    float m_aim    = 0.0f;
    float m_weightT = 0.0f, m_aimT = 0.0f;
    float m_sprint = 0.0f;
    float m_sling  = 0.0f;
    float m_slide  = 0.0f;
    bool  m_fresh  = true;
    // Another gun is not another pair of hands: they travel from the old grip.
    WeaponGrip m_grip, m_gripTo, m_gripFrom;
    float m_change = 1.0f;         // 0 = just changed, 1 = settled
    float m_long   = 1.0f;         // 1 = held as a long gun
    float m_longFrom = 1.0f;
    float m_can = 1.0f;            // 0 = the target is behind the back: wait for the body
    Vec3  m_pos;
    Quat  m_rot;
};

} // namespace pm
