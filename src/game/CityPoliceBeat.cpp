// Pairs, posts, riders. See CityPoliceStage.h.
#include "CityPoliceStage.h"
#include <algorithm>

namespace pm {
namespace {
typedef PoliceSay S;

// Two who walk their streets, side by side, with something to say to each other.
class Pair : public PoliceScene {
    int a = -1, b = -1, legs = 0;
    float apart = 0.0f;
    bool set() override {
        a = add(PoliceRole::Beat, m_at.at, m_at.yaw());
        Vec3 p;
        if (!spot(-.9f, .3f, p)) return false;
        b = add(PoliceRole::Beat, p, m_at.yaw());
        m(a).mate = b; m(b).mate = a;
        if (rnd() < .3f) m(b).carry = FolkCarry::Cup;
        legs = 3 + W->dice(3);
        return true;
    }
    void taken(int i) override { if (i == a) std::swap(a, b); hush(); }
    // Beside him, a hand's breadth behind.
    void keep(float pace) {
        if (!mine(b) || !mine(a)) return;
        const PoliceMan& h = m(a);
        Vec3 p = h.pos + Vec3(h.fwd().z, 0, -h.fwd().x) * .75f - h.fwd() * .25f;
        if (W->ground.fits(p) && W->ground.line(m(b).pos, p, .2f)) W->follow(m(b), p, pace + clampf((to(a, b) - .9f) * .8f, -.4f, 1.2f), .2f);
        else W->follow(m(b), h.pos - h.fwd() * .9f, pace + .3f, .8f);
    }
    void run() override {
        if (!mine(a)) { std::swap(a, b); if (!mine(a)) { done(); return; } }
        switch (stage()) {
        case 0:                                            // off to the next corner
            if (first()) {
                Vec3 p;
                if (!W->walk->randomSpot(m(a).pos, 25.0f, 75.0f, W->rng, p) || !W->ground.settle(p, .34f, 1.2f)) { done(); return; }
                walk(a, p, 1.25f, .6f);
                apart = rnd(3.0f, 14.0f);
            }
            keep(1.25f);
            if (after(apart) && quiet()) { apart = clock() + rnd(16.0f, 35.0f); if (!chat(a, b)) say(a, W->night() ? S::BeatNight : S::BeatMorning, .7f); }
            if (there(a)) go(1);
            break;
        case 1:                                            // a look round
            if (first()) {
                stand(a, rnd() < .5f ? FolkAct::OnHips : FolkAct::ArmsFolded); stand(b, FolkAct::Stand);
                if (rnd() < .4f) does(a, PoliceDo::Belt);
                if (rnd() < .25f) { does(b, PoliceDo::Radio, 4.0f); }
                look(a, m(a).pos - m_at.in * 5.0f); look(b, a);
                apart = rnd(5.0f, 12.0f);
            }
            if (clock() > 1.5f && clock() < 1.54f && quiet() && !chat(b, a)) say(a, S::BeatShop, .6f);
            if (after(apart) && quiet()) { does(a, PoliceDo::Nothing); if (--legs > 0) go(0); else done(); }
            break;
        }
    }
};

// Where somebody always stands: a stair, a great door. He changes his foot, yawns, is asked the way.
class Post : public PoliceScene {
    int a = -1, b = -1;
    PolicePost where;
    float next = 4.0f, most = 90.0f;
    bool set() override {
        const PolicePost* best = nullptr;
        float least = 90.0f;
        for (const PolicePost& p : W->posts) {
            bool used = false;
            for (const PoliceMan& o : W->men) used |= o.here && o.role == PoliceRole::Post && lengthSq(o.pos - p.at) < 36.0f;
            const float d = lengthXZ(p.at - m_at.at) * (.6f + .8f * folk::unit(seed, (uint32_t)(&p - W->posts.data())));
            if (!used && d < least && lengthXZ(p.at - W->you) > 24.0f) { least = d; best = &p; }
        }
        if (!best) return false;
        where = *best;
        m_at.at = where.at;
        a = add(PoliceRole::Post, where.at, where.yaw);
        if (where.two > 1) {
            Vec3 p = where.at + Vec3(std::cos(where.yaw), 0, -std::sin(where.yaw)) * 1.5f;
            if (W->ground.settle(p, .32f, 1.2f)) b = add(PoliceRole::Post, p, where.yaw - .5f);
        }
        most = rnd(90.0f, 200.0f);
        return true;
    }
    void taken(int i) override { if (i == a) std::swap(a, b); hush(); }
    void run() override {
        if (!mine(a)) std::swap(a, b);
        if (!mine(a)) { done(); return; }
        if (age > next && quiet()) {
            next = age + rnd(9.0f, 22.0f);
            const float r = rnd();
            stand(a, r < .3f ? FolkAct::OnHips : r < .5f ? FolkAct::ArmsFolded : r < .6f ? FolkAct::Stretch : FolkAct::Stand);
            m(a).turnTo = where.yaw + rnd(-.7f, .7f);
            does(a, r > .6f && r < .85f ? PoliceDo::Belt : r >= .85f ? PoliceDo::Radio : PoliceDo::Nothing, r >= .85f ? 4.0f : 9.0f);
            if (!mine(b) || !chat(a, b)) say(a, S::PostBored, .7f);
            else { look(a, b); look(b, a); }
        }
        // He takes a few steps, and comes back to his place.
        if (every(31.0f) && !first() && there(a) && quiet()) { Vec3 p = where.at + Vec3(rnd(-3, 3), 0, rnd(-3, 3)); if (W->ground.settle(p, .32f, 1.0f) && W->ground.line(m(a).pos, p)) walk(a, p, .9f, .2f); }
        if (age > most && youAway() > 25.0f) done();
    }
};

// Two horses round the park at a walk, a trot where the way is long.
class Riders : public PoliceScene {
    int a = -1, b = -1;
    size_t at = 0;
    int left = 0, way = 1;
    bool set() override {
        if (W->ride.size() < 12) return false;
        size_t best = 0;
        float least = 1e9f;
        for (size_t i = 0; i < W->ride.size(); ++i) { const float d = lengthXZ(W->ride[i] - m_at.at); if (d < least && W->mayCome(W->ride[i])) { least = d; best = i; } }
        if (least > 150.0f) return false;
        at = best; way = rnd() < .5f ? 1 : (int)W->ride.size() - 1;
        const Vec3 p = W->ride[at], q = W->ride[(at + (size_t)way) % W->ride.size()];
        m_at.at = p;
        a = add(PoliceRole::Rider, p, policeYaw(p, q));
        Vec3 s = p - normalizeSafe(q - p, Vec3(0, 0, 1)) * 2.8f;
        if (W->ground.settle(s, .6f, 2.0f)) b = add(PoliceRole::Rider, s, policeYaw(p, q));
        left = 16 + W->dice(14);
        return true;
    }
    void taken(int i) override { if (i == a) std::swap(a, b); hush(); }
    void run() override {
        if (!mine(a)) std::swap(a, b);
        if (!mine(a)) { done(); return; }
        const float pace = (left / 9) % 3 == 1 ? 3.3f : 1.6f;
        if (stage() == 0) {
            if (there(a)) {
                if (--left < 0) { done(); return; }
                at = (at + (size_t)way) % W->ride.size();
                walk(a, W->ride[at], pace, 1.6f);
                if (left % 13 == 0) { go(1); return; }
            }
            if (mine(b) && (steps_++ % 9) == 0) {
                const float d = to(a, b);
                // A length behind, or beside where the way is wide.
                const Vec3 f = m(a).fwd();
                Vec3 p = m(a).pos - f * 1.0f + Vec3(f.z, 0, -f.x) * 1.5f;
                if (!W->ground.fits(p, .62f) || !W->ground.line(m(b).pos, p, .5f)) p = m(a).pos - f * 2.9f;
                W->follow(m(b), p, pace + clampf((d - 2.6f) * .5f, -.8f, 1.6f), .5f);
            }
            if (every(26.0f) && !first() && quiet() && !(mine(b) && chat(a, b, policewhen::riders))) say(a, S::RideHorse);
            if (every(2.0f) && quiet() && lengthXZ(W->you - m(a).pos) < 7.0f && W->youStill > .5f) { say(a, S::RideHello, .3f); does(a, PoliceDo::Salute, 1.8f); }
        } else {                                           // they stand, and the horses look at the pond
            if (first()) { stand(a); if (mine(b)) stand(b); if (!mine(b) || !chat(a, b, policewhen::riders)) say(a, S::RideHorse); }
            if (after(12.0f) && quiet()) go(0);
        }
    }
    int steps_ = 0;
};

// By night along the shops: a hand on every door, a torch into the dark behind it.
class Doors : public PoliceScene {
    int a = -1, b = -1, left = 5;
    std::vector<Vec3> had;
    Vec3 door;
    bool set() override {
        a = add(PoliceRole::Beat, m_at.at, m_at.yaw());
        Vec3 p;
        if (spot(-1.1f, 0, p)) b = add(PoliceRole::Beat, p, m_at.yaw());
        return true;
    }
    void taken(int i) override { if (i == a) std::swap(a, b); hush(); }
    void run() override {
        if (!mine(a)) std::swap(a, b);
        if (!mine(a)) { done(); return; }
        if (mine(b)) { const Vec3 p = m(a).pos - m(a).fwd() * 1.3f; W->follow(m(b), p, 1.3f, .9f); }
        switch (stage()) {
        case 0: {
            const Vec3* best = nullptr;
            float least = 60.0f;
            for (const Vec3& d : W->doorways) {
                bool was = false;
                for (const Vec3& h : had) was |= lengthSq(h - d) < 4.0f;
                if (const float x = lengthXZ(d - m(a).pos); !was && x < least) { least = x; best = &d; }
            }
            if (!best || left-- <= 0) { done(); return; }
            door = *best; had.push_back(door);
            walk(a, door, 1.2f, .5f); go(1);
            break;
        }
        case 1:
            if (first() && !chat(a, b)) say(b, S::BeatNight, .5f);
            if (every(1.0f) && W->night()) { does(a, PoliceDo::Torch, 1.2f); m(a).aim = m(a).pos + m(a).fwd() * 7.0f; m(a).aims = true; }
            if (there(a)) go(2);
            break;
        case 2:
            if (first()) {
                stand(a);
                // Towards the inside: from the step outside to the step inside of the same door.
                Vec3 in = door + m_at.in;
                for (const PoliceDoor& d : W->ground.doors()) if (lengthSq(d.out - door) < .1f) in = d.in;
                look(a, in); m(a).aim = in + Vec3(0, 1.3f, 0); m(a).aims = true; m(a).act = FolkAct::Gaze;
                does(a, PoliceDo::Knock, 2.2f);
            }
            if (clock() > 2.3f && clock() < 2.34f) { if (W->night()) does(a, PoliceDo::Torch, 3.5f); say(a, S::BeatDoor, .7f); }
            if (after(6.2f) && quiet()) { m(a).aims = false; go(0); }
            break;
        }
    }
};

// Ten minutes that are not in the report: two cups, a wall, the feet out of the shoes nearly.
class Coffee : public PoliceScene {
    int a = -1, b = -1, talks_ = 0;
    bool set() override {
        Vec3 p, q;
        if (!spot(0, 1.1f, p) || !spot(1.15f, .9f, q)) return false;
        a = add(PoliceRole::Beat, p, m_at.yawIn() + PI - .5f); b = add(PoliceRole::Beat, q, m_at.yawIn() + PI + .5f);
        m(a).act = m(b).act = FolkAct::Cup;
        look(a, b); look(b, a);
        return true;
    }
    void taken(int) override { hush(); }
    void run() override {
        if (!mine(a) || !mine(b)) { done(); return; }
        if (every(11.0f) && quiet()) { if (talks_++ >= 4 || !chat(talks_ & 1 ? a : b, talks_ & 1 ? b : a)) done(); }
        if (age > 100.0f && quiet()) done();
    }
};
}

void policeScenesBeat(PoliceSceneList& all) {
    all.push_back({ "pair", 6.0f, 2.0f, 5.0f, 2, false, false, policeMake<Pair> });
    all.push_back({ "post", 0.0f, 24.0f, 5.0f, 3, false, false, policeMake<Post> });
    all.push_back({ "riders", 7.5f, 21.5f, 9.0f, 1, true, false, policeMake<Riders> });
    all.push_back({ "doors", 21.0f, 5.5f, 4.0f, 1, false, false, policeMake<Doors> });
    all.push_back({ "coffee", 6.0f, 23.0f, 1.2f, 1, true, false, policeMake<Coffee> });
}

} // namespace pm
