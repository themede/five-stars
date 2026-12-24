// =============================================================================
//  Collapse.h - a person whose strength is going.
//
//  Muscles do not switch off, they run out, and not all at once: the knees go
//  first because they carry everything, the back follows, the arms and the
//  neck keep a little longer. Somewhere in the middle the person notices and
//  tries, once, to stay up. With a wall behind them they slide down it. What is
//  left at the end is weight: a body that lies the way the ground is, over a
//  kerb or down three steps, stops moving and goes to sleep.
//
//  Three ways in:
//    Sudden   the head, or too much at once: nothing holds from the first
//             instant, the body drops where it stands, with the speed it had;
//    Fading   everything else that kills: a second or two;
//    Faint    blood, shock: softer still, no hands to the wound, and if the
//             game says they are conscious again the strength comes back and
//             the body is handed to whoever gets people up (BodyMode::Lie).
//
//      Collapse c;  c.init(rig, phys, seed);  c.setHits(&react);
//      c.begin(sense, event);
//      each frame: goal.reset(skel); mode = c.update(sense, dt, goal);
//
//  Mode Limp. Decides nothing about health: `alive` and `conscious` come in
//  with the sense.
// =============================================================================
#pragma once
#include "BodyTypes.h"

namespace pm {

class HitReact;

struct CollapseConfig {
    float fadeMin = 0.75f, fadeMax = 1.60f;    // s from the first weakness to nothing
    float suddenEnergy = 1400.0f;              // J into the chest that ends it at once
    float wallReach = 0.55f;                   // m behind the back a wall is still leant on
    float layTime = 1.00f;                     // s after going down when a body has found its shape
    float setStrength = 0.13f;                 // what flesh and clothes hold it with from then on
    float wakeTime = 1.10f;                    // s for the strength to come back
    float wakeStrength = 0.45f;                // of it, when the body is handed on
    float stillTime = 0.30f;                   // s over which a body has to have stayed where it was
    float stillMove = 0.008f, stillTurn = 0.10f;  // m and rad of it that nobody can see
    float aid = 0.42f;                         // of body weight, while the legs still have something
};

enum class CollapseKind : uint8_t { Sudden, Fading, Faint };

class Collapse final : public BodyBehaviour {
public:
    // `rig` must outlive this. The seed is the person and the moment: which way
    // they sink, how long it takes, whether they get a hand down.
    void init(const HumanRig& rig, const Physique& phys, uint32_t seed);
    void setHits(const HitReact* h) { m_hits = h; }

    BodyMode mode() const override { return BodyMode::Limp; }
    void begin(const BodySense& s, const BodyEvent& why) override;
    BodyMode update(const BodySense& s, float dt, BodyGoal& goal) override;

    // For the game and the tests.
    CollapseKind kind() const { return m_kind; }
    float age() const { return m_t; }
    float strength(Part p) const { return m_str[(int)p]; }
    bool  onWall() const { return m_wall; }        // sliding down one, or sat against it
    bool  down() const { return m_down; }          // the trunk is on something
    // Nothing is being asked of the muscles any more: from here the body only
    // has to come to rest.
    bool  spent() const { return m_spent; }
    // Spent, and nothing has really moved for half a second. The solver's own
    // speeds never quite reach zero in a heap of sixteen parts, so this looks
    // at places: whoever owns the body can put it to sleep on this word
    // (rigids().sleepGroup(body.group())).
    bool  settled() const { return m_settled; }

    CollapseConfig cfg;

private:
    float rnd01();
    void  probeWall(const BodySense& s);
    void  poseOf(const Quat rot[kPartCount], Pose& out) const;
    void  layPose(const BodySense& s, Pose& out) const;
    void  standingPose(Pose& p, float sink) const;
    void  lyingPose(Pose& p) const;
    void  sittingPose(Pose& p, float sink) const;

    const HumanRig* m_rig = nullptr;
    const HitReact* m_hits = nullptr;
    Physique m_phys;
    uint32_t m_rng = 1u;
    float m_k = 1.0f;

    CollapseKind m_kind = CollapseKind::Fading;
    float m_t = 0.0f;
    float m_fade = 1.0f;              // s
    float m_try = 0.45f;              // when, as a share of the fade, they try to stay up
    float m_tryBy = 0.5f;             // how much comes back for it
    float m_downT = 0.0f, m_wakeT = 0.0f, m_freeT = 0.0f, m_hangT = 0.0f;
    bool  m_down = false, m_spent = false, m_standing = false;
    Vec3  m_way;                      // which way they go, flat, unit
    float m_yaw = 0.0f;
    float m_side = 1.0f;              // the knee that goes first, the side they end on
    float m_curl = 0.5f;              // how folded they end up
    float m_sink = 0.0f;
    bool  m_wall = false;
    Vec3  m_wallAt, m_wallN;
    float m_str[kPartCount] = {};
    Vec3  m_markX[kPartCount];
    Quat  m_markQ[kPartCount];
    float m_markT = 0.0f;
    bool  m_settled = false;
    float m_hold = 0.0f;              // strength it stays so with
    bool  m_set = false;              // lies as it fell, and stays so
    Pose  m_from, m_want;
};

} // namespace pm
