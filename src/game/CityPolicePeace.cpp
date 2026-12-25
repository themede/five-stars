// What fills an officer's day and no report: the drunk, the lost, the loud. See CityPoliceStage.h.
#include "CityPoliceStage.h"
#include <algorithm>

namespace pm {
namespace {
typedef PoliceSay S;

// Most of these are one officer who comes along to one or two who are there already.
class Visit : public PoliceScene {
protected:
    int a = -1;
    float comes = 24.0f;
    bool officer() {
        Vec3 p;
        const float s = rnd() < .5f ? comes : -comes;
        if (!spot(s, 0, p, 4.0f) && !spot(-s, 0, p, 4.0f)) return false;
        a = add(PoliceRole::Beat, p, policeYaw(p, m_at.at));
        return true;
    }
    void taken(int) override { hush(); }
};

// He sings. He has one song.
class Drunk : public Visit {
    int d = -1;
    bool set() override {
        Vec3 p;
        if (!spot(0, 1.0f, p)) return false;
        d = add(PoliceRole::Civilian, p, m_at.yawIn() + PI, "A merry man");
        m(d).does = PoliceDo::SitGround;
        return officer();
    }
    void run() override {
        if (!mine(d) || !mine(a)) { done(); return; }
        switch (stage()) {
        case 0: if (every(8.0f)) say(d, S::DrunkSay); if (clock() > 6.0f && clock() < 6.04f) walk(a, m(d).pos, 1.3f, 1.3f); if (clock() > 7.0f && there(a)) go(1); break;
        case 1:
            if (first()) { stand(a, FolkAct::OnHips); look(a, d); say(a, S::DrunkTalk); }
            if (clock() > 4.0f && clock() < 4.04f) say(d, S::DrunkSay);
            if (clock() > 8.0f && clock() < 8.04f) { say(a, S::DrunkTalk); does(a, PoliceDo::Comfort, 3.0f); }
            if (after(11.0f)) go(2);
            break;
        case 2: {                                          // up he gets, and home, more or less straight
            if (first()) { does(d, PoliceDo::Nothing); Vec3 p; if (W->walk->randomSpot(m(d).pos, 30.0f, 60.0f, W->rng, p)) walk(d, p, .75f); does(a, PoliceDo::Lead); }
            const Vec3 f = m(d).fwd();
            W->follow(m(a), m(d).pos - f * .4f + Vec3(-f.z, 0, f.x) * .45f, 1.0f, .15f);
            if (every(9.0f) && !first()) say(rnd() < .6f ? d : a, rnd() < .6f ? S::DrunkSay : S::DrunkTalk);
            if (after(40.0f) || there(d)) done();
            break;
        }
        }
    }
};

// A small person and a large street.
class Lost : public Visit {
    int c = -1, p_ = -1;
    bool set() override {
        c = add(PoliceRole::Civilian, m_at.at, m_at.yaw(), "A small voice");
        m(c).scale = .66f; m(c).temper = PoliceTemper::Kind;
        comes = 12.0f;
        return officer();
    }
    void run() override {
        if (!mine(c) || !mine(a)) { done(); return; }
        switch (stage()) {
        case 0: if (first()) { look(c, a); walk(a, m(c).pos, 1.6f, .95f); say(c, S::ChildSay); } if (there(a) && after(1.0f)) go(1); break;
        case 1:                                            // down to where the eyes are
            if (first()) { stand(a); look(a, c); look(c, a); does(a, PoliceDo::Kneel); say(a, S::LostTalk); }
            if (every(5.0f) && !first()) say((int)(clock() / 5.0f) & 1 ? c : a, (int)(clock() / 5.0f) & 1 ? S::ChildSay : S::LostTalk);
            if (clock() > 14.0f && p_ < 0) {
                PolicePlace q;
                if (W->place(m_at.at, 26.0f, 60.0f, q)) { p_ = add(PoliceRole::Civilian, q.at, 0, "A parent"); walk(p_, m(c).pos, 4.0f, 1.0f); }
                else if (after(40.0f)) done();
            }
            if (p_ >= 0 && (!mine(p_) || to(p_, c) < 1.6f)) go(2);
            else if (p_ >= 0 && after(70.0f)) done();
            break;
        case 2:
            if (first()) { stand(p_); look(p_, c); look(c, p_); say(p_, S::ParentSay); does(a, PoliceDo::Nothing); stand(a, FolkAct::OnHips); look(a, p_); does(p_, PoliceDo::Comfort, 4.0f); }
            if (clock() > 4.4f && clock() < 4.44f) say(a, S::LostTalk);
            if (after(9.0f) && quiet()) { Vec3 q; if (mine(p_) && W->walk->randomSpot(m(c).pos, 40.0f, 80.0f, W->rng, q)) { walk(p_, q, 1.05f); walk(c, q, 1.0f); } go(3); }
            break;
        case 3: if (mine(p_)) W->follow(m(c), m(p_).pos + Vec3(m(p_).fwd().z, 0, -m(p_).fwd().x) * .55f, 1.2f, .2f); if (after(1.0f)) done(); break;
        }
    }
};

// A map, held the wrong way up.
class Tourists : public Visit {
    int x = -1, y = -1;
    bool set() override {
        Vec3 p;
        x = add(PoliceRole::Civilian, m_at.at, m_at.yaw(), "A visitor");
        if (!spot(.8f, .5f, p, .5f)) return false;
        y = add(PoliceRole::Civilian, p, m_at.yaw(), "The other visitor");
        m(x).act = FolkAct::Paper; m(y).act = FolkAct::Photo;
        comes = 14.0f;
        return officer();
    }
    void run() override {
        if (!mine(x) || !mine(a)) { done(); return; }
        switch (stage()) {
        case 0: if (first()) { look(y, m_at.at + m_at.in * 4.0f + m_at.along * 9.0f); walk(a, m(x).pos, 1.2f, 1.5f); } if (there(a) && after(1.0f)) go(1); break;
        case 1:
            if (first()) { stand(a); look(a, x); look(x, a); say(x, S::TouristAsk); }
            if (clock() > 4.4f && clock() < 4.44f) { say(a, S::BeatTourist); does(a, PoliceDo::Point, 3.2f); m(a).aim = m(a).pos + m_at.along * 12.0f + Vec3(0, 1.8f, 0); m(a).aims = true; look(y, m(a).aim); }
            if (clock() > 8.6f && clock() < 8.64f) { m(a).aims = false; say(x, rnd() < .5f ? S::TouristAsk : S::TouristThanks); }
            if (clock() > 12.5f && clock() < 12.54f) { does(a, PoliceDo::Salute, 1.8f); say(y, S::TouristThanks); }
            if (after(15.5f) && quiet()) done();
            break;
        }
    }
};

// A doorway in the small hours.
class Sleeper : public Visit {
    int s = -1;
    bool set() override {
        Vec3 p;
        float in = 0.0f;
        while (in < 4.0f && W->ground.line(m_at.at, m_at.p(0, in + .2f), .3f)) in += .2f;
        p = m_at.p(0, std::max(0.0f, in - .15f)); p.y = m_at.at.y;
        if (!W->ground.settle(p, .3f, 1.0f)) return false;
        s = add(PoliceRole::Civilian, p, m_at.yaw(), "A man under a blanket");
        m(s).does = PoliceDo::LieSide;
        if (!officer()) return false;
        m(a).carry = FolkCarry::Cup;
        return true;
    }
    void run() override {
        if (!mine(s) || !mine(a)) { done(); return; }
        const bool soft = policetemper::soft & policetemper::bit(m(a).temper);
        switch (stage()) {
        case 0: if (first()) walk(a, m(s).pos, 1.1f, 1.1f); if (there(a) && after(1.0f)) go(1); break;
        case 1:
            if (first()) { stand(a, FolkAct::Cup); look(a, s); say(a, S::SleepTalk); }
            if (clock() > 4.2f && clock() < 4.24f) { does(s, PoliceDo::SitGround); say(s, S::SleepSay); }
            if (after(8.5f)) go(2);
            break;
        case 2:                                            // the coffee changes hands
            if (first()) { does(a, PoliceDo::Kneel); m(a).carry = FolkCarry::Free; say(a, S::SleepTalk); }
            if (clock() > 4.0f && clock() < 4.04f) { does(a, PoliceDo::Nothing); stand(a, FolkAct::Stand); say(s, S::SleepSay); }
            if (after(9.0f) && quiet()) { if (soft) { does(s, PoliceDo::LieSide); leave(a); go(3); } else { does(s, PoliceDo::Nothing); done(); } }
            break;
        case 3: if (after(30.0f)) done(); break;           // he may stay; nobody saw him
        }
    }
    void dress(EventScene&, float) const override { if (mine(s) && (W->man(s).does == PoliceDo::LieSide || W->man(s).does == PoliceDo::SitGround)) lay(PoliceThing::Blanket, W->man(s).pos, W->man(s).yaw); }
};

// Somebody plays, somebody above cannot bear it, and the law likes the tune.
class Noise : public Visit {
    int p_ = -1, n = -1;
    bool set() override {
        Vec3 p, q;
        if (!spot(0, 1.0f, p) || !spot(2.2f, .2f, q)) return false;
        p_ = add(PoliceRole::Civilian, p, m_at.yawIn() + PI, "The musician"); n = add(PoliceRole::Civilian, q, 0, "A neighbour");
        const float r = folk::unit(seed, 3);
        m(p_).act = r < .4f ? FolkAct::Sax : r < .7f ? FolkAct::Violin : FolkAct::Guitar;
        m(n).act = FolkAct::ArmsFolded; look(n, p_);
        return officer();
    }
    void run() override {
        if (!mine(p_) || !mine(a)) { done(); return; }
        switch (stage()) {
        case 0: if (every(9.0f)) say(n, S::NoiseSay); if (clock() > 5.0f && clock() < 5.04f) walk(a, (m(p_).pos + m(n).pos) * .5f - m_at.in * 1.1f, 1.25f, .5f); if (clock() > 6.0f && there(a)) go(1); break;
        case 1:
            if (first()) { stand(a, FolkAct::ArmsFolded); look(a, p_); look(n, a); say(n, S::NoiseSay); }
            if (clock() > 5.0f && clock() < 5.04f) say(a, S::NoiseTalk);
            if (clock() > 9.5f && clock() < 9.54f) { look(a, n); say(a, S::NoiseTalk); }
            if (after(13.0f)) { leave(n); go(2); }
            break;
        case 2: if (first()) look(a, p_); if (every(10.0f) && !first()) say(a, S::NoiseTalk, .5f); if (after(22.0f) && quiet()) { leave(a); go(3); } break;
        case 3: if (after(25.0f)) done(); break;
        }
    }
    void dress(EventScene& s, float) const override {
        if (!mine(p_) || W->man(p_).leaving) return;
        const FolkAct f = W->man(p_).act;
        if (f == FolkAct::Sax || f == FolkAct::Violin) s.noise.push_back({ f == FolkAct::Sax ? CityVoiceKind::Sax : CityVoiceKind::Violin, 0, W->man(p_).pos + Vec3(0, 1.4f, 0), .8f, 0xC0A00u + (uint32_t)number });
    }
};

// Pretzels, and the paper that says he may.
class Vendor : public Visit {
    int v = -1;
    Vec3 stall;
    bool set() override {
        Vec3 p;
        stall = m_at.p(0, .4f);
        if (!spot(0, 1.35f, p, .4f)) return false;
        for (float s = -1.6f; s < 1.7f; s += .4f) if (!W->ground.fits(m_at.p(s, .4f), .3f)) return false;
        v = add(PoliceRole::Civilian, p, m_at.yawIn() + PI, "The vendor");
        m(v).act = FolkAct::Counter;
        return officer();
    }
    void run() override {
        if (!mine(v)) { done(); return; }
        switch (stage()) {
        case 0: if (every(9.0f)) say(v, S::VendorSay); if (mine(a) && clock() > 9.0f && clock() < 9.04f) walk(a, m_at.p(.5f, -.95f), 1.2f, .5f); if (mine(a) && clock() > 10.0f && there(a)) go(1); if (after(80.0f)) done(); break;
        case 1:
            if (!mine(a)) { go(0); break; }
            if (first()) { stand(a); look(a, v); say(a, S::VendorTalk); }
            if (clock() > 4.5f && clock() < 4.54f) say(v, S::VendorSay);
            if (clock() > 6.0f && clock() < 6.04f) does(a, PoliceDo::Pad, 5.0f);
            if (clock() > 11.5f && clock() < 11.54f) { say(a, S::VendorTalk); stand(a, FolkAct::Cup); }
            if (after(18.0f) && quiet()) { leave(a); go(2); }
            break;
        case 2: if (every(12.0f)) say(v, S::VendorSay, .6f); if (after(40.0f)) done(); break;
        }
    }
    void dress(EventScene& s, float) const override {
        // The stall goes when he goes: folded, one supposes, by whoever looks away.
        if (mine(v) && !W->man(v).leaving) { thing(s, EventThing::StallBread, stall, m_at.yawIn() + PI); s.solids.push_back({ stall + Vec3(0, .5f, 0), Vec3(std::fabs(m_at.along.x) * 1.4f + .3f, .5f, std::fabs(m_at.along.z) * 1.4f + .3f) }); }
    }
};
}

void policeScenesPeace(PoliceSceneList& all) {
    all.push_back({ "drunk", 20.0f, 5.0f, 2.2f, 1, false, false, policeMake<Drunk> });
    all.push_back({ "lost", 9.0f, 20.0f, 1.6f, 1, false, false, policeMake<Lost> });
    all.push_back({ "tourists", 9.0f, 21.0f, 2.4f, 1, false, false, policeMake<Tourists> });
    all.push_back({ "sleeper", 23.0f, 6.5f, 2.0f, 1, false, false, policeMake<Sleeper> });
    all.push_back({ "noise", 11.0f, 23.0f, 1.8f, 1, true, false, policeMake<Noise> });
    all.push_back({ "vendor", 9.0f, 19.0f, 1.6f, 1, true, false, policeMake<Vendor> });
}

} // namespace pm
