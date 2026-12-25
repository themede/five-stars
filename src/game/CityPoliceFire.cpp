// Firemen on a day without a fire. See CityPoliceStage.h.
#include "CityPoliceStage.h"
#include <algorithm>

namespace pm {
namespace {
typedef PoliceSay S;

// Every hydrant once a year: open it, look at the water, close it, write it down.
class Hydrant : public PoliceScene {
    int a = -1, b = -1;
    Vec3 at_, out;
    float flow = 0.0f, wrench = 0.0f;
    bool set() override {
        const Vec3* best = nullptr;
        float least = 80.0f;
        for (const Vec3& h : W->hydrants) if (const float d = lengthXZ(h - m_at.at); d < least && W->mayCome(h)) { least = d; best = &h; }
        if (!best) return false;
        at_ = *best;
        const int l = W->roads->nearestLink(at_, 8.0f);
        if (l < 0) return false;
        float s = 0.0f, side = 0.0f;
        W->roads->project(l, at_, s, side);
        out = W->roads->link(l).right * (side > 0 ? -1.0f : 1.0f);
        Vec3 p = at_ - out * .75f, q = p + Vec3(out.z, 0, -out.x) * 1.5f;
        if (!W->ground.settle(p, .28f, .8f) || !W->ground.settle(q, .3f, 1.5f)) return false;
        a = add(PoliceRole::Fireman, p, policeYaw(p, at_)); b = add(PoliceRole::Fireman, q, policeYaw(q, at_));
        m_at.at = p;
        return true;
    }
    void run() override {
        if (!mine(a) || !mine(b)) { done(); return; }
        const bool runs = stage() == 2;
        flow = moveTowards(flow, runs ? 1.0f : 0.0f, PoliceWorks::kDt * .7f);
        switch (stage()) {
        case 0: if (first()) { look(a, at_); look(b, at_); m(b).act = FolkAct::OnHips; say(a, S::FireHydrant); } if (after(4.5f)) go(1); break;
        case 1: if (first()) { does(a, PoliceDo::Wrench); m(a).aim = at_ + Vec3(0, .85f, 0); m(a).aims = true; } m(a).level = saturate(clock() / 5.0f); if (after(5.0f)) go(2); break;
        case 2:
            if (first()) { does(a, PoliceDo::Nothing); m(a).aims = false; stand(a, FolkAct::OnHips); look(a, at_ + out * 3.0f); }
            if (every(10.0f)) say((int)(clock() / 10.0f) & 1 ? b : a, S::FireHydrant);
            if (clock() > 6.0f && clock() < 6.04f) does(b, PoliceDo::Pad, 8.0f);
            if (clock() > 15.0f && clock() < 15.04f) chat(a, b, policewhen::firemen);
            if (after(24.0f) && quiet()) go(3);
            break;
        case 3: if (first()) { does(a, PoliceDo::Wrench); look(a, at_); m(a).aim = at_ + Vec3(0, .85f, 0); m(a).aims = true; } m(a).level = 1.0f - saturate(clock() / 5.0f); if (after(5.2f)) go(4); break;
        case 4: if (first()) { does(a, PoliceDo::Nothing); m(a).aims = false; stand(a); say(b, S::FireDone); does(b, PoliceDo::Pad, 4.0f); } if (after(6.0f) && quiet()) done(); break;
        }
    }
    void dress(EventScene& s, float) const override {
        if (flow <= .02f) return;
        // A bow of water into the gutter, white where it lands.
        const Vec3 from = at_ + Vec3(0, .55f, 0) + out * .15f, land = at_ + out * (.5f + 2.4f * flow) - Vec3(0, .06f, 0);
        Vec3 was = from;
        for (int k = 1; k <= 4; ++k) {
            const float u = (float)k / 4.0f;
            const Vec3 p = lerp(from, land, u) + Vec3(0, .32f * u * (1.0f - u) * 4.0f * flow, 0);
            s.things.push_back({ EventThing::Jet, eventSpan(was, p, .16f + .22f * u) });
            was = p;
        }
        thing(s, EventThing::SplashRing, Vec3(land.x, .02f, land.z), (float)std::fmod(W->t, 6.28), .8f + .25f * (float)std::fmod(W->t * 2.3, 1.0));
        for (int k = 0; k < 3; ++k) { const float r = (float)std::fmod(W->t * 1.6 + .33 * k, 1.0); s.puffs.push_back({ land + Vec3(0, .15f + .5f * r, 0), Vec3(0, .7f, 0), .35f + .6f * r, .22f * (1.0f - r) * flow, true, (float)k * .31f }); }
        s.noise.push_back({ CityVoiceKind::Steam, 0, land, .55f * flow, 0xF1000u + (uint32_t)number });
    }
};

// Smoke out of a door. It is toast, it is always toast, and they come every time as if it were not.
class Alarm : public PoliceScene {
    int a = -1, b = -1, c = -1, who = -1;
    Vec3 door, in;
    float smoke = 1.0f;
    bool set() override {
        const PoliceDoor* best = nullptr;
        float least = 80.0f;
        for (const PoliceDoor& d : W->ground.doors()) if (const float x = lengthXZ(d.out - m_at.at); x < least && std::fabs(d.out.y) < .5f && W->mayCome(d.out)) { least = x; best = &d; }
        if (!best) return false;
        door = best->out; in = best->in;
        const Vec3 o = normalizeSafe(Vec3(door.x - in.x, 0, door.z - in.z), Vec3(0, 0, 1));
        Vec3 p = door + o * 1.6f + Vec3(o.z, 0, -o.x) * 1.4f;
        if (!W->ground.settle(p, .32f, 1.5f)) return false;
        m_at.at = p;
        who = add(PoliceRole::Civilian, p, policeYaw(p, door), "The cook");
        m(who).act = FolkAct::Wait;
        for (int k = 0; k < 16 && c < 0; ++k) {
            Vec3 q;
            if (!W->walk->randomSpot(p, 28.0f, 70.0f, W->rng, q) || !W->ground.settle(q, .34f, 1.2f) || !W->mayCome(q)) continue;
            Vec3 r = q + Vec3(1, 0, 0), u = q + Vec3(0, 0, 1);
            a = add(PoliceRole::Fireman, q, 0); m(a).wear = PoliceWear::FireChief; m(a).name = "Captain " + m(a).name.substr(12);
            if (W->ground.settle(r, .32f, 1.0f)) b = add(PoliceRole::Fireman, r, 0); else b = add(PoliceRole::Fireman, q, 0);
            if (W->ground.settle(u, .32f, 1.0f)) c = add(PoliceRole::Fireman, u, 0); else c = add(PoliceRole::Fireman, q, 0);
            m(c).held = PoliceThing::Hook;
        }
        if (a < 0) return false;
        W->callCar(WagonKind::FireEngine, p);
        W->onAir(S::AirFire, -1, p, Vec3());
        return true;
    }
    void run() override {
        if (!mine(a) || !mine(b) || !mine(c)) { done(); return; }
        if (stage() >= 3) smoke = std::max(0.0f, smoke - PoliceWorks::kDt / 14.0f);
        switch (stage()) {
        case 0: if (first()) { walk(a, m_at.at, 3.2f, 1.5f); walk(b, door, 3.3f, 1.6f); walk(c, m_at.at, 3.0f, 3.0f); } if (after(2.0f) && there(a)) go(1); else if (after(60.0f)) done(); break;
        case 1:
            if (first()) { say(a, S::FireArrive); look(a, who); look(who, a); }
            if (clock() > 4.0f && clock() < 4.04f) say(b, S::FireAlarm);
            if (clock() > 5.5f && clock() < 5.54f) { walk(b, in, 1.6f, .5f); walk(c, door, 1.8f, .6f); }
            if (after(9.0f) && there(b)) go(2);
            else if (after(25.0f)) go(2);
            break;
        case 2:
            if (first()) { stand(b, FolkAct::Gaze); say(b, S::FireCheck); }
            if (clock() > 6.0f && clock() < 6.04f) say(a, S::FireAlarm);
            if (after(12.0f)) go(3);
            break;
        case 3:
            if (first()) { walk(b, m_at.at, 1.5f, 1.4f); say(b, S::FireFalse); }
            if (clock() > 5.0f && clock() < 5.04f) { say(a, S::FireDone); look(b, who); }
            if (clock() > 9.0f && clock() < 9.04f) { does(a, PoliceDo::Comfort, 2.0f); chat(a, b, policewhen::firemen); }
            if (after(15.0f) && quiet()) done();
            break;
        }
    }
    void dress(EventScene& s, float) const override {
        if (smoke <= .02f) return;
        const Vec3 o = normalizeSafe(Vec3(door.x - in.x, 0, door.z - in.z), Vec3(0, 0, 1));
        for (int k = 0; k < 6; ++k) {
            const float r = (float)std::fmod(W->t * .28 + (double)k / 6.0, 1.0);
            s.puffs.push_back({ lerp(in, door, .7f) + o * (.8f * r) + Vec3(.2f * std::sin((float)k * 2.1f), 1.9f + 2.8f * r, 0) + W->feed.wind * (r * .5f), Vec3(0, 1.0f, 0) + W->feed.wind * .3f, .45f + 1.3f * r, .42f * smoke * (1.0f - r), false, (float)k * .17f });
        }
        if (stage() >= 1) { thing(s, EventThing::HoseCoil, m_at.at + o * 1.3f, .4f); thing(s, EventThing::Cone, m_at.at + o * 2.0f + Vec3(o.z, 0, -o.x), 0); }
    }
};
}

void policeScenesFire(PoliceSceneList& all) {
    all.push_back({ "hydrant", 7.5f, 19.0f, 2.2f, 1, false, false, policeMake<Hydrant> });
    all.push_back({ "alarm", 7.0f, 23.5f, 1.6f, 1, false, false, policeMake<Alarm> });
}

} // namespace pm
