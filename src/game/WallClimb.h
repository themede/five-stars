// =============================================================================
//  WallClimb.h - src/body/Climb in the player's hands.
//
//  Climb knows what a body does on a wall. This is what is round it in the game:
//  which box, which key, how strong he is today, and who has him afterwards.
//
//    on the ground   Space at a lip .80 to 1.35 of his height   jump, catch it
//    on the wall     Space, or the way to the wall              up onto it
//                    the way along the wall                     hand after hand
//                    crouch, or the way back held               let go
//    on the top      crouch at the edge                         down into a hang
//
//  The player only lets go himself (Climb cfg.steady); a hard blow knocks him off.
//  Hands that give out are not a choice: end() is Slipped, and what comes after
//  is a fall and not a landing. slipped() stays true until landed() is told.
//
//  Whoever decides what Space does calls look() and begin() himself; up() is the
//  small check of our own until then.
// =============================================================================
#pragma once
#include <vector>
#include "../anim/Hands.h"
#include "../body/Climb.h"
#include "Character.h"
#include "Crowd.h"

namespace pm {

class WallClimb {
public:
    void init(const HumanRig* rig, const Physique& phys);
    void reset();

    // The world and how he is, before anything below. `tired` and `arms`: 0..1.
    void setWorld(const std::vector<Obstacle>* boxes) { m_boxes = boxes; }
    void setShape(float tired, float arms, float legs);

    // What is there for this body, from the ground and from the top.
    LedgeOffer look(const Character& me);
    LedgeOffer lookDown(const Character& me);
    bool begin(const LedgeOffer& o, const Character& me, const Pose& pose);
    bool up(const Character& me, const Pose& pose)   { return begin(look(me), me, pose); }
    bool down(const Character& me, const Pose& pose) { return begin(lookDown(me), me, pose); }

    // `way`: where the stick points, in the world. `space`, `letGo`: pressed now, held now.
    void update(float dt, const Vec3& way, bool space, bool letGo, Character& me, Pose& pose);

    bool active() const { return m_climb.active(); }
    // Once, on the frame it ended; end() says how.
    bool consumeFinished() { const bool f = m_done; m_done = false; return f; }
    ClimbEnd end() const { return m_end; }
    int  lead() const { return m_climb.lastFoot(); }
    bool slipped() const { return m_slipped; }
    void landed() { m_slipped = false; }
    // Somebody hit him while he hung there.
    void jolt(const Vec3& vel) { m_climb.jolt(vel); }          // hit, but he holds on
    void knockedOff() { m_climb.cancel(); m_done = false; m_slipped = true; }

    // The fingers: hooked over the edge while he hangs, flat once he presses.
    void fingers(HandGoal goal[2]) const;
    Climb& climb() { return m_climb; }

private:
    void gather();
    const std::vector<Obstacle>* m_boxes = nullptr;
    std::vector<VaultBox> m_near;    // the boxes as Climb wants them; same numbers
    HumanRig const* m_rig = nullptr;
    Physique m_phys;
    ClimbFitness m_fit;
    Climb m_climb;
    int   m_box = -1;
    Vec3  m_boxAt;
    ClimbEnd m_end = ClimbEnd::None;
    bool  m_done = false, m_slipped = false, m_wasDown = false, m_fresh = false;
    float m_back = 0.0f;
};

} // namespace pm
