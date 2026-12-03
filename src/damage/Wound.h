// =============================================================================
//  Wound.h - what a hit does to a body after the frame it landed.
//
//  The weapon already knows the joules and the HitZone. Melee knows a
//  punch. main.cpp keeps a float called health and adds 4 a second. None
//  of that is blood. A neck and a hand are the same 10-point scratch, a
//  bandage does not exist, and closing the window is the only tourniquet.
//
//  This is that missing clock. Capacity is 70 ml per kilogram, the same
//  number a transfusion uses. Each wound has a bleed in litres per
//  minute that the zone and the kind decide - a femoral cut is not a
//  scraped knuckle. Packing multiplies what is left; clotting is slow
//  and only really happens on a packed wound. Shock and pain are
//  derived, so a test can check "unconscious" without a screenshot.
//
//  Units: litres, minutes, joules, seconds. Same HitZone the ballistics
//  already report. Same Physique the rest of the body uses.
// =============================================================================
#pragma once
#include "../game/Physique.h"
#include "../weapon/WeaponTypes.h"

namespace pm {

enum class WoundKind : uint8_t {
    Cut = 0,
    Stab,
    Bullet,
    Blunt,
    Burn,
    Count
};

const char* woundKindName(WoundKind k);
const char* hitZoneName(HitZone z);

struct Wound {
    HitZone   zone = HitZone::Body;
    WoundKind kind = WoundKind::Cut;
    float     severity = 0.0f;   // 0..1 how open
    float     packed   = 0.0f;   // 0..1 bandage / pressure
    float     age      = 0.0f;   // seconds since it landed
    int8_t    side     = 0;      // -1 left, +1 right, 0 unknown
};

class BodyWounds {
public:
    void init(const Physique& body);
    void setBody(const Physique& body);
    const Physique& body() const { return m_body; }

    // Full blood, no wounds, no shock. Does not touch the physique.
    void reset();

    // Capacity from mass: 70 ml/kg. A 73.7 kg body holds ~5.16 L.
    float capacityL() const;
    float bloodL() const { return m_blood; }
    float blood01() const;
    float bleedLpm() const;          // litres per minute, all wounds
    float shock() const { return m_shock; }
    float pain() const;

    // A hit. Returns the litres lost in the cavity this instant; the
    // wound then keeps bleeding on update(). energyJ is what arrived,
    // not the muzzle number.
    float hit(HitZone zone, WoundKind kind, float energyJ, int side = 0);

    float hitBullet(HitZone zone, float energyJ) { return hit(zone, WoundKind::Bullet, energyJ); }
    float hitBlunt (HitZone zone, float energyJ) { return hit(zone, WoundKind::Blunt,  energyJ); }

    // Pressure / a bandage. pack(i) is one wound; packZone is every
    // wound on that part; packAll is a medkit.
    bool pack(int index);
    int  packZone(HitZone z);
    int  packAll();

    void update(float dt);

    bool conscious() const;
    bool alive() const;

    // 1 = fresh. Legs read blood, shock, and anything on a leg or a foot.
    float speedMul() const;
    // Hands. Arm and hand wounds cost this first.
    float fineMul() const;

    // How much the gait should protect a leg, 0 = even. A femoral is not
    // a symmetric shuffle: limpSide says which plant is the short one
    // (-1 = both, the blood-loss case).
    float limp() const;
    int   limpSide() const;

    int count() const { return m_n; }
    const Wound& at(int i) const { return m_w[i]; }

    static constexpr int kMax = 12;
    static constexpr float kMlPerKg = 70.0f;

private:
    float woundBleedLpm(const Wound& w) const;
    float zoneBleedMul(HitZone z) const;
    float kindBleedMul(WoundKind k) const;
    float zonePainMul(HitZone z) const;

    Physique m_body;
    Wound  m_w[kMax];
    int    m_n = 0;
    float  m_blood = 5.0f;
    float  m_shock = 0.0f;
};

} // namespace pm
