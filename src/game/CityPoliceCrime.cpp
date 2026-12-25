// Other people's crimes, and how they end. Nobody waits for the player. See CityPoliceStage.h.
#include "CityPoliceStage.h"
#include <algorithm>

namespace pm {
namespace {
typedef PoliceSay S;

// A bag, a shout, a run. He gets as far as his breath, or round a corner too many.
class Snatch : public PoliceScene {
    int thief = -1, victim = -1, a = -1, b = -1;
    float wind = 9.0f;
    bool got = false;
    bool set() override {
        Vec3 p;
        victim = add(PoliceRole::Civilian, m_at.at, m_at.yaw(), "The victim");
        if (!spot(-7.0f, .4f, p)) return false;
        thief = add(PoliceRole::Civilian, p, m_at.yaw(), "The thief");
        wind = rnd(7.0f, 12.0f);
        for (int k = 0; k < 12 && a < 0; ++k) {
            Vec3 q;
            if (!W->walk->randomSpot(m_at.at, 18.0f, 42.0f, W->rng, q) || !W->ground.settle(q, .34f, 1.2f) || !W->mayCome(q)) continue;
            a = add(PoliceRole::Beat, q, policeYaw(q, m_at.at));
            if (Vec3 r = q + Vec3(1.0f, 0, .3f); W->ground.settle(r, .34f, 1.0f)) b = add(PoliceRole::Beat, r, policeYaw(q, m_at.at));
        }
        return a >= 0;
    }
    void taken(int i) override { if (i == a) std::swap(a, b); }
    void run() override {
        if (!mine(thief)) { done(); return; }
        if (!mine(a)) std::swap(a, b);
        const bool law = mine(a);
        switch (stage()) {
        case 0:                                            // he comes along behind her, and she walks
            if (first()) { Vec3 p; if (spot(30.0f, 0, p, 3.0f) || spot(16.0f, 0, p, 3.0f)) walk(victim, p, 1.1f); }
            W->follow(m(thief), m(victim).pos, 1.9f, .7f);
            if (to(thief, victim) < 1.1f) go(1);
            else if (after(25.0f)) { done(); }
            break;
        case 1: {
            stand(victim); look(victim, thief); does(thief, PoliceDo::Pull, .5f);
            m(thief).held = PoliceThing::Loot;
            say(victim, S::VictimSay); say(thief, S::ThiefRun, .6f);
            flee();
            m(victim).pose = EventPose::Shout;
            go(2);
            break;
        }
        case 2: {
            if (there(thief)) flee();
            m(thief).want = clock() < wind ? 5.4f : 3.7f;
            if (after(3.0f)) pose(victim, EventPose::Folk);
            if (law && clock() > 1.6f) {
                if (clock() < 1.64f) { say(a, S::Stop); if (mine(b)) look(b, victim); }
                W->follow(m(a), m(thief).pos + m(thief).fwd() * .5f, clock() < 14.0f ? 5.3f : 4.5f, .5f);
                if (mine(b)) W->follow(m(b), m(thief).pos + m(thief).fwd() * std::min(8.0f, to(b, thief) * .5f), 5.1f, .6f);
                for (int i : { a, b }) if (mine(i) && to(i, thief) < 1.05f) { if (i == b) std::swap(a, b); got = true; }
                if (every(7.0f)) say(a, clock() > 12.0f ? S::Puff : S::ChaseOn, .6f);
            }
            if (got) { go(3); break; }
            if (after(48.0f)) { say(a, S::GiveOut); go(6); }
            break;
        }
        case 3:
            if (first()) { stand(a); stand(thief); does(a, PoliceDo::Pull, 2.2f); look(a, thief); look(thief, m(thief).pos + m(a).fwd() * 3.0f); say(a, S::ThiefCatch); m(thief).held = PoliceThing::Count; }
            if (clock() > 2.4f && clock() < 2.44f) { does(thief, PoliceDo::Cuffed); say(thief, S::ThiefSay); m(a).held = PoliceThing::Loot; }
            if (mine(b)) W->follow(m(b), m(thief).pos, 2.4f, 1.3f);
            if (after(5.6f)) { say(a, S::ThiefCuff); walk(victim, m(a).pos, 2.4f, 1.6f); go(4); }
            break;
        case 4:                                            // she gets it back
            if (!mine(victim) || (there(victim) && after(1.5f)) || after(18.0f)) {
                if (first() || !mine(victim)) {}
                m(a).held = PoliceThing::Count;
                if (mine(victim) && to(victim, a) < 4.0f) { m(victim).held = PoliceThing::Loot; look(victim, a); say(victim, S::TouristThanks); }
                go(5);
            }
            break;
        case 5: {
            // Off with him: one at his arm, a little behind.
            if (clock() < 3.0f) break;
            if (there(thief) && clock() < 3.1f) { Vec3 p; if (W->walk->randomSpot(m(thief).pos, 40.0f, 90.0f, W->rng, p)) walk(thief, p, 1.15f); does(a, PoliceDo::Lead); if (mine(victim)) leave(victim); }
            const Vec3 f = m(thief).fwd();
            W->follow(m(a), m(thief).pos - f * .55f + Vec3(-f.z, 0, f.x) * .3f, 1.3f, .15f);
            if (mine(b)) W->follow(m(b), m(thief).pos + Vec3(f.z, 0, -f.x) * .9f, 1.35f, .3f);
            const float away = lengthXZ(m(thief).pos - W->you);
            if ((away > 28.0f && !W->looked(m(thief).pos)) || after(75.0f)) { for (int i : { thief, a, b }) if (mine(i) && !W->looked(m(i).pos) && lengthXZ(m(i).pos - W->you) > 24.0f) W->dismiss(i); done(); }
            break;
        }
        case 6:                                            // that one was younger
            if (first()) { stand(a, FolkAct::OnHips); if (mine(b)) stand(b, FolkAct::Stand); leave(thief, 3.5f); }
            if (after(6.0f)) { say(a, S::AirLost, 0); done(); }
            break;
        }
    }
    void flee() {
        // Away from whoever is after him, over whatever is there.
        const Vec3 from = mine(a) ? m(a).pos : m(victim).pos;
        for (int k = 0; k < 8; ++k) {
            Vec3 p;
            if (!W->walk->randomSpot(m(thief).pos, 25.0f, 80.0f, W->rng, p) || !W->ground.settle(p, .34f, 1.2f)) continue;
            const Vec3 d = p - m(thief).pos;
            if (k < 7 && dot(d, from - m(thief).pos) > .2f * lengthXZ(d) * lengthXZ(from - m(thief).pos)) continue;
            walk(thief, p, 5.4f, .8f);
            return;
        }
    }
};

// Two who will not remember what it was about.
class Brawl : public PoliceScene {
    int x = -1, y = -1, a = -1, b = -1;
    bool set() override {
        Vec3 p, q;
        if (!spot(0, .3f, p) || !spot(1.0f, .3f, q, .5f)) return false;
        x = add(PoliceRole::Civilian, p, 0, "One of them"); y = add(PoliceRole::Civilian, q, 0, "The other");
        look(x, y); look(y, x);
        m(x).act = m(y).act = FolkAct::Box;
        for (int k = 0; k < 14 && a < 0; ++k) {
            Vec3 r;
            if (!W->walk->randomSpot(m_at.at, 22.0f, 60.0f, W->rng, r) || !W->ground.settle(r, .34f, 1.2f) || !W->mayCome(r)) continue;
            a = add(PoliceRole::Beat, r, 0);
            if (Vec3 s = r + Vec3(.4f, 0, 1.0f); W->ground.settle(s, .34f, 1.0f)) b = add(PoliceRole::Beat, s, 0);
        }
        return a >= 0;
    }
    void taken(int i) override { if (i == a) std::swap(a, b); }
    void run() override {
        if (!mine(x) || !mine(y)) { done(); return; }
        if (!mine(a)) std::swap(a, b);
        if (!mine(a)) { if (after(12.0f)) done(); return; }
        switch (stage()) {
        case 0:
            if (every(4.5f)) say(rnd() < .5f ? x : y, S::BrawlSay);
            if (clock() > 5.0f && clock() < 5.04f) { walk(a, (m(x).pos + m(y).pos) * .5f, 3.7f, 1.4f); if (mine(b)) walk(b, m(y).pos, 3.6f, 1.3f); }
            if (clock() > 6.0f && there(a)) go(1);
            break;
        case 1:                                            // apart
            if (first()) {
                say(a, S::BrawlStop); does(a, PoliceDo::Halt); look(a, x); if (mine(b)) { does(b, PoliceDo::Pull, 1.6f); look(b, y); }
                stand(x, FolkAct::Stand); stand(y, FolkAct::Stand);
                Vec3 d = m(y).pos - m(x).pos;
                d = normalizeSafe(Vec3(d.x, 0, d.z), Vec3(1, 0, 0));
                Vec3 p = m(x).pos - d * 1.6f, q = m(y).pos + d * 1.6f;
                if (W->ground.settle(p, .32f, 1.0f)) walk(x, p, 1.4f, .15f);
                if (W->ground.settle(q, .32f, 1.0f)) walk(y, q, 1.4f, .15f);
            }
            if (clock() > 2.2f) { look(x, y); look(y, x); }
            if (clock() > 3.4f && clock() < 3.44f) say(x, S::BrawlSay);
            if (clock() > 7.0f && clock() < 7.04f) { say(a, S::BrawlStop); does(a, PoliceDo::Point, 2.0f); m(a).aim = m(y).pos + Vec3(0, 1.3f, 0); m(a).aims = true; }
            if (clock() > 10.4f && clock() < 10.44f) say(y, S::BrawlSay);
            if (after(13.5f) && quiet()) go(2);
            break;
        case 2:
            // Each his own way home. The officers watch until the corner.
            if (first()) { m(a).aims = false; does(a, PoliceDo::Belt); leave(x); }
            if (clock() > 4.0f && clock() < 4.04f) { leave(y); if (mine(b)) chat(a, b); }
            if (after(9.0f) && quiet()) done();
            break;
        }
    }
};

// A wall, a can, a work of art that lacks only the last letter.
class Paint : public PoliceScene {
    int kid = -1, a = -1;
    bool caught = false;
    Vec3 wall;
    bool set() override {
        // Hard by the house.
        Vec3 p = m_at.at;
        float in = 0.0f;
        while (in < 5.0f && W->ground.line(m_at.at, m_at.p(0, in + .2f), .3f)) in += .2f;
        if (in > 4.6f) return false;
        p = m_at.p(0, in); p.y = m_at.at.y;
        if (!W->ground.settle(p, .3f, .5f)) return false;
        wall = p + m_at.in * .6f + Vec3(0, 1.35f, 0);
        kid = add(PoliceRole::Civilian, p, m_at.yawIn(), "The artist");
        m(kid).scale *= .94f; m(kid).act = FolkAct::Wipe; m(kid).fit.table = 1.35f; m(kid).fit.tableAt = .45f;
        Vec3 q;
        if (!spot(rnd() < .5f ? 26.0f : -26.0f, 0, q, 4.0f)) return false;
        a = add(PoliceRole::Beat, q, policeYaw(q, p));
        return true;
    }
    void taken(int) override { if (mine(kid)) leave(kid, 4.0f); }
    void run() override {
        if (!mine(a) || !mine(kid)) { done(); return; }
        switch (stage()) {
        case 0:
            if (first()) say(kid, S::PaintSay);
            if (clock() > 7.0f && clock() < 7.04f) walk(a, m(kid).pos, 1.3f, 1.8f);
            if (clock() > 8.0f && to(a, kid) < 9.0f) {
                caught = rnd() < .75f;
                if (caught) { if (there(a)) go(1); }
                else { say(kid, S::ThiefRun); say(a, S::Stop); leave(kid, 5.6f); go(4); }
            } else if (after(45.0f)) done();
            if (caught) go(1);
            break;
        case 1:
            if (!there(a) && !after(12.0f)) break;
            stand(a, FolkAct::OnHips); look(a, kid); stand(kid, FolkAct::Stand); look(kid, a); say(a, S::PaintTalk); go(2);
            break;
        case 2:
            if (clock() > 4.0f && clock() < 4.04f) say(kid, S::PaintSay);
            if (clock() > 7.5f && clock() < 7.54f) { say(a, S::PaintTalk); does(a, PoliceDo::Point, 2.0f); m(a).aim = wall; m(a).aims = true; }
            if (after(11.0f)) go(3);
            break;
        case 3:                                            // and now all of it off again
            if (first()) { stand(kid, FolkAct::Wipe); look(kid, wall); m(a).aims = false; stand(a, FolkAct::ArmsFolded); look(a, kid); }
            if (every(13.0f) && !first()) say(rnd() < .5f ? a : kid, rnd() < .5f ? S::PaintTalk : S::PaintSay, .7f);
            if (after(38.0f) && quiet()) done();
            break;
        case 4: if (first()) walk(a, m(kid).pos, 4.6f, 1.0f); if (after(3.5f)) { stand(a, FolkAct::OnHips); say(a, S::GiveOut); go(5); } break;
        case 5: if (after(5.0f)) done(); break;
        }
    }
};

// Three cards on a box. The lady is never where she was.
class Hustle : public PoliceScene {
    int man_ = -1, mark = -1, a = -1;
    Vec3 box;
    bool folded = false;
    bool set() override {
        Vec3 p, q, r;
        if (!spot(0, 1.0f, p) || !spot(0, -.55f, q, .4f)) return false;
        box = m_at.p(0, .25f);
        man_ = add(PoliceRole::Civilian, p, m_at.yawIn() + PI, "The card man"); mark = add(PoliceRole::Civilian, q, m_at.yawIn(), "The gentleman");
        m(man_).act = FolkAct::Counter; m(man_).fit.table = .86f; m(mark).act = FolkAct::Gaze;
        if (!spot(rnd() < .5f ? 30.0f : -30.0f, 0, r, 4.0f)) return false;
        a = add(PoliceRole::Beat, r, 0);
        return true;
    }
    void taken(int) override {}
    void run() override {
        if (!mine(man_)) { done(); return; }
        switch (stage()) {
        case 0:
            if (every(6.0f)) say(man_, S::HustleSay);
            if (clock() > 14.0f && clock() < 14.04f && mine(a)) walk(a, box, 1.4f, 2.2f);
            if (mine(a) && clock() > 14.5f && to(a, man_) < 11.0f) go(1);
            if (after(60.0f)) done();
            break;
        case 1:                                            // the box is a box again, and he is a man with a box
            if (first()) { folded = true; say(man_, S::ThiefRun); leave(man_, 3.4f); if (mine(mark)) look(mark, man_); }
            if (mine(a) && (there(a) || after(7.0f))) { stand(a, FolkAct::OnHips); look(a, mark); say(a, S::HustleOff); go(2); }
            break;
        case 2: if (clock() > 4.0f && clock() < 4.04f) say(mark, S::VictimSay); if (after(8.0f) && quiet()) done(); break;
        }
        if (stage() > 0 && !mine(a) && after(8.0f)) done();
    }
    void dress(EventScene& s, float) const override { if (!folded) { thing(s, EventThing::Crate, box, m_at.yaw()); thing(s, EventThing::Crate, box + Vec3(0, .42f, 0), m_at.yaw() + .1f); } }
};
}

void policeScenesCrime(PoliceSceneList& all) {
    all.push_back({ "snatch", 8.0f, 2.0f, 2.2f, 1, false, true, policeMake<Snatch> });
    all.push_back({ "brawl", 17.0f, 4.0f, 2.0f, 1, false, true, policeMake<Brawl> });
    all.push_back({ "paint", 18.0f, 6.0f, 2.0f, 1, true, true, policeMake<Paint> });
    all.push_back({ "hustle", 10.0f, 20.0f, 1.8f, 1, true, true, policeMake<Hustle> });
}

} // namespace pm
