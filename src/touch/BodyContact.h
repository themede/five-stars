// =============================================================================
//  BodyContact.h - parting people by their bodies.
//
//  The crowd used to part them as upright cylinders: 25 to 33 cm of air
//  between two chests that are "touching", and an arm free to go through one.
//  Here the cylinders only say who is near. Whoever is gets a BodyShape from
//  the last finished pose, carried to where the controller has moved the
//  person since, and the pair is parted by what really meets.
//
//      contact.begin();
//      int me = contact.add(heroRig, heroPose, hero, heroFall.active());
//      ... everybody ...
//      contact.solve(dt);
//      contact.apply(me, hero);            // root moved, inward speed gone
//      for (const BodyTouch& t : contact.touches()) ...   // who met whom, with what
//      ... everybody is animated: gait, fists, falls ...
//      contact.settle(dt);                 // feet drawn back out of each other
//
//  Rules of it:
//    * Only roots move, only along the ground, shared by mass.
//    * The torso, the head and the shoulders are hard. An arm is soft: it is
//      allowed in as far as the arm could still be pressed towards its own
//      trunk (BodyTouch::yield says how far; Brush moves it), and only what
//      is left after that pushes the person.
//    * Legs that walk into each other are drawn back by the knee in settle();
//      the roots part only for what a knee cannot give.
//    * Whoever comes close is slowed before the skin, so nobody bounces.
//    * The path of the frame is walked, not only its end, so nobody runs
//      through anybody at any frame rate.
//    * Somebody on the floor is touched where the body lies, not where its
//      feet used to be.
//    * Whoever has no pose yet is a cylinder, as before.
//
//  The class is BodyParting: pm::BodyContact is a dent in a car (Chassis.h).
//
//  No allocation once the arrays have grown to the size of the crowd.
// =============================================================================
#pragma once
#include <utility>
#include <vector>
#include "BodyShape.h"
#include "../game/Character.h"

namespace pm {

// One place where two people met this frame. `at.normal` points from b into a
// and `at.depth` is what it was before they were parted.
struct BodyTouch {
    int   a = -1, b = -1;               // what add() returned
    TouchContact at;
    float closing = 0.0f;               // m/s they came together with, along the ground
    float yield = 0.0f;                 // metres of the depth left to an arm to give way
};

class BodyParting {
public:
    void begin() { m_men.clear(); m_touch.clear(); }
    // `off` = the body belongs to somebody else than the controller: staggering,
    // falling, lying, getting up (Knockdown::active()). Returns the person's number.
    // The pose is read by solve() and written by settle(); it must live until then.
    // settle() remembers how far feet are drawn back: by `id` (the entity), or
    // by the order of adding when there is none.
    int  add(const HumanRig& rig, Pose& pose, const Character& ctrl, bool off, int id = -1);
    // Somebody who weighs something else than their controller says; the radius
    // is the cylinder of whoever has no pose.
    void weigh(int who, float kg, float radius) { m_men[(size_t)who].mass = kg > 1.0f ? kg : 1.0f; m_men[(size_t)who].radius = radius; }
    // Cannot be moved: seated, on a ladder, getting up (Knockdown pulls them
    // back to where they rise). Others go round.
    void pin(int who) { m_men[(size_t)who].share = 0.0f; }
    // Runs into people instead of being slowed to a stand in front of them: what
    // the two do about the speed is somebody else's (Crowd::pushes). One of the
    // pair is enough. A contact is reported from `kNear` off the skin then.
    void ram(int who) { m_men[(size_t)who].rams = true; }
    // Runs on through whoever he has just pushed: they are no wall to him, the two
    // bodies part mostly by the other one, and he keeps up to `pace` m/s into them.
    void barge(int who, float pace) { Man& m = m_men[(size_t)who]; m.barge = pace; m.share *= 0.35f; }
    // Has just been run into: for a moment nobody rams this one again, whoever
    // did is held up by the body in front of him.
    void spare(int who) { m_men[(size_t)who].spared = true; }
    // Catching their balance from now on: those feet are nobody's to move, and
    // what settle() added to them last frame is in the pose they start from.
    void loose(int who) { m_men[(size_t)who].off = true; }
    // Somebody else parts this one from everybody: FloorPeople, whoever is low.
    void leave(int who) { m_men[(size_t)who].out = true; }
    void solve(float dt);
    void apply(int who, Character& ctrl) const;
    // After animation, on finished poses with valid world transforms.
    void settle(float dt);

    int  count() const { return (int)m_men.size(); }
    Vec3 push(int who) const { return m_men[(size_t)who].push; }
    const std::vector<BodyTouch>& touches() const { return m_touch; }
    // Pairs that had to be parted this frame.
    int  contacts() const { return (int)m_pairs.size(); }
    // Where the body is after the push. Only for those who had somebody near.
    bool shaped(int who) const { return m_men[(size_t)who].shaped; }

private:
    struct Stop { Vec3 n; float v; };   // speed along n may not be under v
    struct Man {
        const HumanRig* rig; Pose* pose;
        Vec3  pos, vel, shift, push;    // shift: travelled since the pose was made
        float turn, mass, share, radius, height, barge;
        bool  off, low, posed, shaped, out, rams, spared;  // low: not upright
        int   stops, id;
        Stop  stop[6];
        BodyShape body;                 // where the pose was made, turned to the yaw of now
    };
    struct Row { int a, b; Vec3 n; float depth, moved, slop; };
    struct Pair { int a, b; size_t from, to; };         // its rows

    void shape(Man& m);
    void tuck(Man& m, const Vec3* off) const;
    void meet(int ia, int ib, float dt);
    void slow(Man& a, Man& b, const Vec3& n, float gap);
    static void addStop(Man& m, const Vec3& n, float v);

    std::vector<Man> m_men;
    std::vector<Row> m_rows;
    std::vector<Pair> m_pairs;
    struct Feet { Vec3 off[2]; int id = -1; };                      // how far each foot is drawn back
    std::vector<Feet> m_feet, m_feetWas;
    std::vector<std::pair<int, int>> m_near;            // close enough for legs to meet
    std::vector<BodyTouch> m_touch;
};

} // namespace pm
