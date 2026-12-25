// Medics: for the town's own mishaps, and for whoever lies there because of the player. See CityPoliceStage.h.
#include "CityPoliceStage.h"
#include <algorithm>

namespace pm {
namespace {
typedef PoliceSay S;

class Crew : public PoliceScene {
protected:
    int a = -1, b = -1;
    Vec3 hurtAt, caseAt;
    bool down = false;                                     // the case is on the ground
    bool crew(const Vec3& to_, float least, float most) {
        // Out of an ambulance that stands near, or on foot from where nobody looked.
        Vec3 p, q;
        bool ok = false;
        if (const PolicePatrol* c = W->patrolNear(to_, 40.0f, WagonKind::Ambulance)) { p = c->pos - Vec3(std::sin(c->yaw), 0, std::cos(c->yaw)) * 4.2f; p.y = 0; ok = W->ground.settle(p, .32f, 2.0f); }
        for (int k = 0; k < 16 && !ok; ++k) ok = W->walk->randomSpot(to_, least, most, W->rng, p) && W->ground.settle(p, .34f, 1.2f) && W->mayCome(p);
        if (!ok) return false;
        q = p + Vec3(.8f, 0, .5f);
        if (!W->ground.settle(q, .32f, 1.4f)) q = p;
        a = add(PoliceRole::Medic, p, policeYaw(p, to_)); b = add(PoliceRole::Medic, q, policeYaw(q, to_));
        does(a, PoliceDo::Carry); m(a).held = PoliceThing::Case;
        return true;
    }
    // Each to his side of whoever lies there.
    void kneelBy(float yaw) {
        const Vec3 f(std::sin(yaw), 0, std::cos(yaw)), r(f.z, 0, -f.x);
        Vec3 p = hurtAt + r * .72f + f * .25f, q = hurtAt - r * .72f + f * .1f;
        if (!W->ground.settle(p, .28f, .8f)) p = hurtAt + r * .7f;
        if (!W->ground.settle(q, .28f, .8f)) q = hurtAt - r * .7f;
        walk(a, p, 1.4f, .15f); walk(b, q, 1.4f, .15f);
        caseAt = p + f * .85f;
    }
    void down_(int i) { does(i, PoliceDo::Kneel); look(i, hurtAt); m(i).aim = hurtAt + Vec3(0, .25f, 0); m(i).aims = true; }
    void up_(int i) { does(i, PoliceDo::Nothing); m(i).aims = false; }
    void dress(EventScene&, float) const override { if (down) lay(PoliceThing::Case, caseAt, m_at.yaw()); }
};

// Came off a bicycle, or a kerb, or a night. Sits up in the end.
class Fallen : public Crew {
    int h = -1;
    bool set() override {
        Vec3 p;
        if (!spot(0, .2f, p)) return false;
        hurtAt = p;
        h = add(PoliceRole::Civilian, p, m_at.yaw(), "Somebody on the ground");
        m(h).does = PoliceDo::SitGround;
        return crew(p, 24.0f, 60.0f);
    }
    void run() override {
        if (!mine(h) || !mine(a) || !mine(b)) { done(); return; }
        switch (stage()) {
        case 0:
            if (first()) { say(h, S::HurtSay); walk(a, hurtAt, 3.0f, 2.2f); walk(b, hurtAt, 2.9f, 2.4f); }
            if (every(9.0f) && !first()) say(h, S::HurtSay, .6f);
            if (there(a) && after(1.0f)) go(1);
            break;
        case 1: if (first()) { say(a, S::MedicHere); kneelBy(m(h).yaw); } if (there(a) && there(b) && after(.8f)) go(2); break;
        case 2:
            if (first()) { down_(a); down_(b); m(a).held = PoliceThing::Count; down = true; say(a, S::MedicAsk); }
            if (clock() > 4.5f && clock() < 4.54f) say(h, S::HurtSay);
            if (clock() > 9.0f && clock() < 9.04f) say(b, S::MedicWork);
            if (clock() > 14.0f && clock() < 14.04f) say(a, rnd() < .5f ? S::MedicJoke : S::MedicWork);
            if (clock() > 19.0f && clock() < 19.04f) say(h, S::HurtSay, .5f);
            if (after(24.0f) && quiet()) go(3);
            break;
        case 3:
            if (first()) { up_(a); up_(b); down = false; does(a, PoliceDo::Carry); m(a).held = PoliceThing::Case; does(h, PoliceDo::Nothing); look(h, a); say(a, S::MedicGood); }
            if (clock() > 3.8f && clock() < 3.84f) { say(h, S::HurtThanks); does(b, PoliceDo::Comfort, 2.0f); look(b, h); }
            if (after(7.5f) && quiet()) { leave(h, .95f); go(4); }
            break;
        case 4: if (first() && !chat(a, b, policewhen::medics)) say(b, S::MedicJoke); if (after(3.0f) && quiet()) done(); break;
        }
    }
};

// This one does not sit up. Two hands on the chest, a count, a stretcher.
class Collapse : public Crew {
    int h = -1;
    float yaw = 0.0f;
    bool lifted = false;
    Vec3 to_;
    bool set() override {
        Vec3 p;
        if (!spot(0, .2f, p)) return false;
        hurtAt = p; yaw = m_at.yaw();
        h = add(PoliceRole::Civilian, p, yaw, "A man who does not answer");
        m(h).does = PoliceDo::Lie;
        W->callCar(WagonKind::Ambulance, p);
        return crew(p, 24.0f, 55.0f);
    }
    void run() override {
        if (!mine(h) || !mine(a) || !mine(b)) { done(); return; }
        const Vec3 f(std::sin(yaw), 0, std::cos(yaw));
        switch (stage()) {
        case 0: if (first()) { walk(a, hurtAt, 4.4f, 2.0f); walk(b, hurtAt, 4.2f, 2.3f); } if (there(a) && after(1.0f)) go(1); break;
        case 1: if (first()) { say(a, S::MedicHere); kneelBy(yaw); } if (there(a) && there(b) && after(.6f)) go(2); break;
        case 2:
            if (first()) { does(a, PoliceDo::Press); look(a, hurtAt); down_(b); m(a).held = PoliceThing::Count; down = true; }
            if (every(8.0f)) say((int)(clock() / 8.0f) & 1 ? b : a, S::MedicWork);
            if (after(27.0f)) go(3);
            break;
        case 3: if (first()) { down_(a); say(b, S::MedicGood); } if (clock() > 3.5f && clock() < 3.54f) say(h, S::HurtSay); if (after(6.0f)) go(4); break;
        case 4: {                                          // one at his head, one at his feet
            if (first()) { up_(a); up_(b); down = false; Vec3 p = hurtAt + f * 1.55f, q = hurtAt - f * 1.55f; W->ground.settle(p, .28f, .6f); W->ground.settle(q, .28f, .6f); walk(a, p, 1.2f, .12f); walk(b, q, 1.2f, .12f); }
            if ((there(a) && there(b)) || after(6.0f)) go(5);
            break;
        }
        case 5:
            if (first()) { say(a, S::MedicLift); lifted = true; does(a, PoliceDo::Litter); does(b, PoliceDo::Litter); m(a).turnTo = m(b).turnTo = yaw; }
            if (after(2.5f)) {
                Vec3 p;
                const PolicePatrol* c = W->patrolNear(hurtAt, 60.0f, WagonKind::Ambulance);
                if (c) { p = c->pos - Vec3(std::sin(c->yaw), 0, std::cos(c->yaw)) * 5.0f; p.y = 0; }
                if (!(c && W->ground.settle(p, .32f, 2.0f)) && !W->walk->randomSpot(hurtAt, 45.0f, 90.0f, W->rng, p)) p = hurtAt + f * 20.0f;
                walk(a, p, 1.35f, .8f);
                go(6);
            }
            break;
        case 6: {
            // The one behind walks where the first has walked, a stretcher's length after.
            const Vec3 d = normalizeSafe(Vec3(m(a).pos.x - m(b).pos.x, 0, m(a).pos.z - m(b).pos.z), f);
            W->follow(m(b), m(a).pos - d * 2.6f, clampf(1.35f + (to(a, b) - 2.6f) * 1.5f, .3f, 2.2f), .08f);
            if (there(a) || (after(8.0f) && !W->looked(m(a).pos) && youAway() > 25.0f) || after(70.0f)) {
                // Through the doors of the ambulance, or round a corner.
                const bool in = W->patrolNear(m(a).pos, 8.0f, WagonKind::Ambulance) != nullptr;
                for (int i : { h, a, b }) if (in || !W->looked(m(i).pos)) W->dismiss(i); else if (i == h) { does(h, PoliceDo::Nothing); lifted = false; }
                done();
            }
            break;
        }
        }
        if (lifted && mine(h) && mine(a) && mine(b)) {
            PoliceMan& p = m(h);
            p.was = p.pos; p.yawWas = p.yaw;
            p.pos = (m(a).pos + m(b).pos) * .5f + Vec3(0, .80f * smoothstep01(stage() == 5 ? clock() / 1.2f : 1.0f), 0);
            p.yaw = policeYaw(m(b).pos, m(a).pos);
        }
    }
    void dress(EventScene& s, float k) const override {
        Crew::dress(s, k);
        if (lifted && mine(h)) lay(PoliceThing::Litter, W->man(h).pos, W->man(h).yaw);
    }
};

// Somebody of the crowd, really hurt. The director begins this one by himself, wherever one lies.
class Called : public Crew {
    bool set() override {
        hurtAt = m_at.at;
        return crew(hurtAt, 28.0f, 70.0f);
    }
    void run() override {
        if (!mine(a) || !mine(b)) { done(); return; }
        switch (stage()) {
        case 0: if (first()) { walk(a, hurtAt, 4.4f, 2.0f); walk(b, hurtAt, 4.2f, 2.3f); } if (there(a) && after(1.0f)) go(1); else if (after(50.0f)) done(); break;
        case 1: if (first()) { say(a, S::MedicHere); kneelBy(m_at.yaw()); } if (there(a) && there(b) && after(.6f)) go(2); break;
        case 2:
            if (first()) { down_(a); down_(b); m(a).held = PoliceThing::Count; down = true; say(a, S::MedicAsk); }
            if (every(7.0f) && !first()) say((int)(clock() / 7.0f) & 1 ? b : a, S::MedicWork);
            if (after(16.0f) && quiet()) go(3);
            break;
        case 3:
            if (first()) { W->helped.push_back(hurtAt); up_(a); up_(b); down = false; does(a, PoliceDo::Carry); m(a).held = PoliceThing::Case; say(a, S::MedicGood); }
            if (after(4.5f) && quiet()) done();
            break;
        }
    }
};
}

void policeScenesCare(PoliceSceneList& all) {
    all.push_back({ "fallen", 7.0f, 1.0f, 2.0f, 1, false, false, policeMake<Fallen> });
    all.push_back({ "collapse", 7.0f, 24.0f, 1.0f, 1, false, false, policeMake<Collapse> });
    all.push_back({ "called", 0.0f, 24.0f, 0.0f, 3, false, false, policeMake<Called> });
}

} // namespace pm
