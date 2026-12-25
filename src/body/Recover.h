// =============================================================================
//  Recover.h - a trip or a slip that is caught, in the game: Stumble's steps
//  without the sixteen parts.
//
//  As with Rise: StepRace knows where each foot stands and when, so drawn as it
//  is a foot that carries does not move. Knockdown asks through StepHook whether
//  the stumble can be caught at all; a race that is lost goes back to it as a fall
//  with the speed it has by then. docs/body/getup.md, Wiring.
// =============================================================================
#pragma once
#include "Rise.h"
#include "Stumble.h"

namespace pm {

class Recover final : public StepHook {
public:
    void init(const HumanRig& rig, const Physique& phys, uint32_t seed, const RiseWorld* world = nullptr);
    // He wants to go on: no waiting until both feet stand side by side.
    void setHurry(const Vec3& move) { m_hurry = move; }
    // The player: always ends on his feet, steers all through it, and with the stick
    // held has it back, with his speed, after kHeld. Off, he can lose the race.
    void setSteady(bool on) { m_steady = on; m_step.core().setSteady(on); }
    static constexpr float kHeld = 0.35f;    // s
    void setLimp(float left, float right) { m_limp[0] = left; m_limp[1] = right; }

    bool wants(const Character& body, float strength, float way) override;
    // At a run the player's is a broken stride: steps from a stand do not cover that ground.
    bool shrugs(const Character& body, float way) override;
    bool begin(const Character& body, const Pose& pose, const Vec3& vel, float strength, float way) override;
    End  update(float dt, Character& body, Pose& pose) override;
    void reset() override { m_on = false; }
    Vec3 falling() const override { return m_vel; }

    bool on() const { return m_on; }
    const StepRace& core() const { return m_step.core(); }

private:
    void ease(Pose& p) const;
    void sense(const Character& body, const Pose& now, const Pose& before, float dt);

    const HumanRig*  m_rig = nullptr;
    Physique         m_phys;
    const RiseWorld* m_world = nullptr;
    Stumble          m_step;
    RiseGround       m_ground;
    float            m_limp[2] = { 0, 0 };
    BodySense        m_sense;
    BodyGoal         m_goal;
    Pose             m_prev;
    std::vector<Quat> m_offRot;              // what the gait had and the first frame of the steps did not
    std::vector<Vec3> m_offPos;
    Pose             m_first;
    Vec3             m_vel, m_hurry;
    float            m_came = 0.0f;          // m/s he had
    float            m_time = 0.0f;
    bool             m_on = false, m_steady = false;
};

inline std::shared_ptr<Recover> makeRecover(const HumanRig& rig, const Physique& phys, uint32_t seed, const RiseWorld* world) {
    auto r = std::make_shared<Recover>();
    r->init(rig, phys, seed, world);
    return r;
}

} // namespace pm
