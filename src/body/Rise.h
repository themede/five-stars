// =============================================================================
//  Rise.h - getting up in the game: GetUp without the sixteen parts.
//
//  Whoever threw the body down (the pendulum of Knockdown, the physical body)
//  hands over the pose it lies in, any pose, and from there GetUp's plan is
//  drawn as it is: what carries is an input of that plan, so a planted palm or
//  sole does not move, which a body pulled along by its muscles cannot promise.
//  What the hands and feet stand on comes from the height the game walks on and
//  the solids round the body, copied once when it begins.
//
//  Knockdown calls it through RiseHook (anim/Knockdown.h) and stays the owner of
//  the phases; docs/body/getup.md, Wiring.
// =============================================================================
#pragma once
#include <memory>
#include "GetUp.h"
#include "../anim/Knockdown.h"
#include "../phys/Static.h"

namespace pm {

// The ground and the solids of the game, shared by everybody in it.
struct RiseWorld {
    using HeightFn = float (*)(void* user, float x, float z);
    HeightFn height = nullptr;  void* heightUser = nullptr;
    HeightFn lid = nullptr;     void* lidUser = nullptr;     // very low = none here
    // Puts what stands within `r` of `at` into `into`.
    void (*solids)(void* user, const Vec3& at, float r, StaticWorld& into) = nullptr;
    void* solidsUser = nullptr;
};

// What one body has under and round it, copied from the RiseWorld when it begins.
class RiseGround {
public:
    // `floor`: where it is now, a lid is only the floor from above.
    void take(const RiseWorld* w, const Vec3& at, float r, float floor);
    const StaticWorld& world() const { return m_solid; }
    float at(const Vec3& p) const { return m_solid.groundAt(p.x, p.z); }

private:
    static float floorCb(void* user, float x, float z);
    const RiseWorld* m_world = nullptr;
    StaticWorld      m_solid;
    float            m_floor = 0.0f;
};

class Rise final : public RiseHook {
public:
    void init(const HumanRig& rig, const Physique& phys, uint32_t seed, const RiseWorld* world = nullptr);
    // 0 sound .. 1 carries nothing. Health and breath come from the Character.
    void setLimp(float left, float right) override { m_limp[0] = left; m_limp[1] = right; }

    // The player: about kQuick seconds from lying still, age and wounds cost him little.
    void setQuick(bool on) { m_quick = on; }
    static constexpr float kQuick = 1.5f;

    bool begin(const Character& body, const Pose& lying, float landing) override;
    bool update(float dt, float seconds, Character& body, Pose& pose) override;
    float frac() const override;
    void reset() override { m_on = false; }

    bool on() const { return m_on; }
    const GetUp& plan() const { return m_up; }

private:
    void sense(const Character& body, const Pose& now, const Pose& before, float dt);

    const HumanRig*  m_rig = nullptr;
    Physique         m_phys;
    const RiseWorld* m_world = nullptr;
    GetUp            m_up;
    RiseGround       m_ground;
    float            m_limp[2] = { 0, 0 };
    BodySense        m_sense;
    BodyGoal         m_goal;
    Pose             m_prev;
    Vec3             m_at;                   // the point reported to the controller
    float            m_pace = 1.0f;          // how long he takes, of what a sound adult who fell softly does
    bool             m_on = false, m_quick = false;
};

inline std::shared_ptr<Rise> makeRise(const HumanRig& rig, const Physique& phys, uint32_t seed, const RiseWorld* world) {
    auto r = std::make_shared<Rise>();
    r->init(rig, phys, seed, world);
    return r;
}

} // namespace pm
