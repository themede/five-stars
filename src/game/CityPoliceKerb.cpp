// At the kerb: wardens, tow crews, drivers with an excuse, a white glove at the corner. See CityPoliceStage.h.
#include "CityPoliceStage.h"
#include <algorithm>

namespace pm {
namespace {
typedef PoliceSay S;

const ParkedAt* car(const PoliceWorks& w, const Vec3& near_, float within, uint32_t seed) {
    const ParkedAt* best = nullptr;
    float least = within;
    for (const ParkedAt& p : w.parked) {
        const float d = lengthXZ(p.at - near_);
        if (d > within || !p.here) continue;
        const float k = d * (.5f + folk::unit(seed, (uint32_t)(&p - w.parked.data())));
        if (k < least) { least = k; best = &p; }
    }
    return best;
}
// On the pavement beside a parked car, and which way the car is from there.
bool beside(const PoliceWorks& w, const ParkedAt& c, float along, Vec3& out) {
    const Vec3 right(c.fwd.z, 0, -c.fwd.x);
    out = c.at + c.fwd * along + right * 1.75f;
    out.y = 0.0f;
    return w.ground.settle(out, .32f, 1.5f) && !w.ground.onRoad(out);
}

// From car to car with the pad. Now and then somebody comes running, always a minute late.
class Warden : public PoliceScene {
    int a = -1, driver = -1, left = 0;
    const ParkedAt* at_ = nullptr;
    std::vector<const ParkedAt*> had;
    std::vector<std::pair<Vec3, float>> notes;             // tucked under a wiper
    bool next() {
        const ParkedAt* best = nullptr;
        float least = 45.0f;
        for (const ParkedAt& p : W->parked) if (p.here && std::find(had.begin(), had.end(), &p) == had.end()) if (const float d = lengthXZ(p.at - m(a).pos); d < least) { least = d; best = &p; }
        at_ = best;
        if (best) had.push_back(best);
        return best != nullptr;
    }
    bool set() override {
        const ParkedAt* c = car(*W, m_at.at, 60.0f, seed);
        Vec3 p;
        if (!c || !beside(*W, *c, 3.5f, p)) return false;
        m_at.at = p;
        a = add(PoliceRole::Warden, p, m_at.yaw());
        left = 3 + W->dice(4);
        return true;
    }
    void run() override {
        if (!mine(a)) { done(); return; }
        switch (stage()) {
        case 0: {
            Vec3 p;
            if (left-- <= 0 || !next()) { done(); return; }
            if (!beside(*W, *at_, .6f, p)) return;
            walk(a, p, 1.15f, .3f);
            go(1);
            break;
        }
        case 1:
            if (!there(a)) { if (after(40.0f)) go(0); break; }
            // Two in three are in order; she has a look and goes on.
            stand(a, FolkAct::Gaze); look(a, at_->at);
            go(rnd() < .4f || had.size() == 1 ? 2 : 0);
            break;
        case 2:
            if (first()) { does(a, PoliceDo::Pad); say(a, S::TicketWrite, .8f); }
            if (clock() > 3.0f && clock() < 3.04f && driver < 0 && rnd() < .55f) {
                Vec3 p;
                if (W->place(m(a).pos, 14.0f, 40.0f, m_at) && (p = m_at.at, true)) { driver = add(PoliceRole::Civilian, p, 0.0f, "The driver"); walk(driver, m(a).pos, 4.2f, 1.5f); }
            }
            if (!after(8.0f)) break;
            does(a, PoliceDo::Nothing);
            notes.push_back({ at_->at + at_->fwd * .75f + Vec3(at_->fwd.z, 0, -at_->fwd.x) * .35f + Vec3(0, 1.12f, 0), std::atan2(at_->fwd.x, at_->fwd.z) });
            go(mine(driver) && !m(driver).leaving ? 3 : 0);
            break;
        case 3:                                            // here he is
            if (first()) look(a, driver);
            if (!there(driver) && !after(14.0f)) break;
            stand(driver, FolkAct::Talk); look(driver, a);
            m(a).temper == PoliceTemper::Strict ? say(driver, S::DriverAngry) : say(driver, rnd() < .5f ? S::DriverLate : S::DriverSorry);
            go(4);
            break;
        case 4:
            if (clock() > 3.4f && clock() < 3.44f) { say(a, S::TicketSorry); does(a, PoliceDo::Halt, 1.6f); }
            if (clock() > 7.2f && clock() < 7.24f) say(driver, S::DriverAngry, .8f);
            if (after(10.5f) && quiet()) { leave(driver); driver = -1; go(0); }
            break;
        }
    }
    void dress(EventScene&, float) const override { for (const auto& n : notes) lay(PoliceThing::Notice, n.first, n.second); }
};

// A car that stands where none may: two men, a hook, a lorry if one comes.
class Tow : public PoliceScene {
    int a = -1, b = -1;
    const ParkedAt* c = nullptr;
    Vec3 p, q;
    bool set() override {
        c = car(*W, m_at.at, 60.0f, seed);
        if (!c || !beside(*W, *c, c->half - .3f, p) || !beside(*W, *c, -c->half + .3f, q)) return false;
        m_at.at = p;
        a = add(PoliceRole::TowHand, p, m_at.yaw()); b = add(PoliceRole::TowHand, q, m_at.yaw());
        W->callCar(WagonKind::Tow, c->at);
        return true;
    }
    void taken(int) override { hush(); }
    void run() override {
        if (!mine(a) || !mine(b)) { done(); return; }
        switch (stage()) {
        case 0:
            if (first()) { stand(a, FolkAct::OnHips); look(a, c->at); stand(b, FolkAct::Stand); look(b, c->at); say(a, S::TowSay); }
            if (after(5.0f)) go(1);
            break;
        case 1:                                            // one on his knees at the axle, one with the bar
            if (first()) { does(a, PoliceDo::Kneel); m(a).aim = c->at + c->fwd * c->half + Vec3(0, .3f, 0); m(a).aims = true; m(b).held = PoliceThing::Hook; }
            if (every(12.0f) && !first()) say(rnd() < .5f ? a : b, S::TowSay, .7f);
            if (after(26.0f)) go(2);
            break;
        case 2:
            if (first()) { does(a, PoliceDo::Nothing); stand(a, FolkAct::OnHips); m(b).held = PoliceThing::Count; stand(b, FolkAct::Wait); look(a, b); look(b, a); say(b, S::TowSay); }
            if (after(9.0f) && quiet()) done();
            break;
        }
    }
    void dress(EventScene& s, float) const override {
        if (over() || !c) return;
        const Vec3 right(c->fwd.z, 0, -c->fwd.x);
        thing(s, EventThing::Cone, c->at + c->fwd * (c->half + 1.1f) - right * .4f, 0); thing(s, EventThing::Cone, c->at - c->fwd * (c->half + 1.1f) - right * .4f, 0);
        thing(s, EventThing::ToolChest, p + right * .5f, std::atan2(c->fwd.x, c->fwd.z));
    }
};

// Papers, please. He stands by his car with his hands in the air of a man who has done nothing.
class Stopped : public PoliceScene {
    int a = -1, driver = -1;
    const ParkedAt* c = nullptr;
    bool lets = false;
    bool set() override {
        c = car(*W, m_at.at, 60.0f, seed);
        Vec3 p, q;
        if (!c || !beside(*W, *c, .4f, p) || !beside(*W, *c, 1.9f, q)) return false;
        m_at.at = p;
        driver = add(PoliceRole::Civilian, p, m_at.yaw(), "The driver"); a = add(PoliceRole::Beat, q, m_at.yaw());
        look(a, driver); look(driver, a);
        m(driver).act = FolkAct::Talk;
        lets = rnd() < (m(a).temper == PoliceTemper::Strict ? .2f : .6f);
        return true;
    }
    void taken(int) override { hush(); if (mine(driver)) say(driver, S::DriverLate); }
    void run() override {
        if (!mine(a) || !mine(driver)) { done(); return; }
        switch (stage()) {
        case 0: if (first()) { say(a, S::StopDriver); does(a, PoliceDo::Belt); } if (after(4.0f)) go(1); break;
        case 1: if (first()) say(driver, m(driver).temper == PoliceTemper::Strict ? S::DriverAngry : S::DriverSorry); if (after(4.2f)) go(2); break;
        case 2: if (first()) { say(a, S::StopLicence); does(a, PoliceDo::Pad); } if (clock() > 6.0f && clock() < 6.04f) say(driver, S::DriverLate, .8f); if (after(10.0f)) go(3); break;
        case 3: if (first()) { does(a, PoliceDo::Nothing); say(a, lets ? S::StopLet : S::StopFine); } if (clock() > 3.6f && clock() < 3.64f) say(driver, lets ? S::TouristThanks : S::DriverAngry); if (after(6.5f) && quiet()) done(); break;
        }
    }
};

// The corner where the lights are not enough: a whistle, two arms.
class Corner : public PoliceScene {
    int a = -1;
    float most = 60.0f;
    bool set() override {
        const Vec3* best = nullptr;
        float least = 70.0f;
        for (const Vec3& c : W->corners) if (const float d = lengthXZ(c - m_at.at); d < least && lengthXZ(c - W->you) > 26.0f) { least = d; best = &c; }
        if (!best) return false;
        m_at.at = *best;
        const int l = W->roads->nearestLink(*best, 9.0f);
        if (l < 0) return false;
        const Vec3 in = W->roads->node(lengthSq(W->roads->node(W->roads->link(l).a).pos - *best) < lengthSq(W->roads->node(W->roads->link(l).b).pos - *best) ? W->roads->link(l).a : W->roads->link(l).b).pos;
        a = add(PoliceRole::Beat, *best, policeYaw(*best, in));
        m(a).vest = true; m(a).pose = EventPose::Signal;
        most = rnd(50.0f, 110.0f);
        return true;
    }
    void run() override {
        if (!mine(a) || age > most) { done(); return; }
        if (every(14.0f) && !first()) say(a, S::BeatMorning, .3f);
    }
    void dress(EventScene& s, float) const override {
        if (over() || !mine(a)) return;
        thing(s, EventThing::Cone, m_at.at + W->man(a).fwd() * .9f, 0);
    }
};
}

void policeScenesKerb(PoliceSceneList& all) {
    all.push_back({ "warden", 7.0f, 20.0f, 5.0f, 2, false, false, policeMake<Warden> });
    all.push_back({ "tow", 8.0f, 19.0f, 2.0f, 1, false, false, policeMake<Tow> });
    all.push_back({ "stopped", 6.0f, 24.0f, 2.5f, 1, false, false, policeMake<Stopped> });
    all.push_back({ "corner", 7.0f, 20.0f, 2.0f, 1, false, false, policeMake<Corner> });
}

} // namespace pm
