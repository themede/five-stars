// psyche_stage.h - a straight pavement, 5 m wide, along z, with people who do as they are bid. For
// the tests that only want to know what goes on in the heads.
#pragma once
#include "../src/game/PsycheWords.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>

struct PsyStage {
    pm::Psyche mind;
    pm::PsyFeed f;
    struct Actor { pm::PsyPerson p; pm::Vec3 vel; float home = 0.0f; uint32_t number = 0; pm::Vec3 aim; bool was = false; };
    std::vector<Actor> all;
    std::vector<pm::PsyPerson> list;
    uint32_t rng = 9;
    float roll() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (float)(rng >> 8) / 16777216.0f; }

    void open(uint32_t seed, float hour = 13.0f) {
        mind.init(seed); all.clear(); rng = seed * 7919u + 11u; for (int i = 0; i < 5; ++i) roll();
        f = pm::PsyFeed(); f.seconds = 1000.0; f.hour = hour; f.player = pm::Vec3(0, 0, -200); f.eye = f.player; f.look = pm::Vec3(0, 0, 1);
    }
    uint32_t add(const pm::Vec3& at, float yaw, bool walks, int age = 0, int woman = -1) {
        static const float kPace[] = { 1.1f, 1.3f, 1.45f };
        Actor a;
        a.p.key = (uint32_t)all.size() + 1; a.p.life = 1; a.p.face = (uint32_t)(roll() * 1e6f) + 1;
        a.p.woman = woman < 0 ? roll() < 0.5f : woman > 0; a.p.age = age ? age : 18 + (int)(60.0f * roll()); a.p.child = a.p.age < 14;
        a.p.pos = at; a.p.yaw = yaw; a.p.walks = walks; a.p.high = a.p.child ? 1.2f : 1.75f;
        a.home = walks ? kPace[(int)(roll() * 2.99f)] : 0.0f; a.p.speed = a.home; a.was = walks;
        all.push_back(a);
        return a.p.key;
    }
    void crowd(int n, float length) { for (int i = 0; i < n; ++i) { const bool walks = roll() < 0.7f; add(pm::Vec3(-2.2f + 4.4f * roll(), 0, length * (roll() - 0.5f)), roll() < 0.5f ? 0.0f : pm::PI, walks, roll() < 0.08f ? 6 + (int)(7.0f * roll()) : 0); } }
    void step(float dt) {
        using namespace pm;
        f.seconds += dt;
        list.clear(); for (const Actor& a : all) list.push_back(a.p);
        f.people = &list;
        mind.update(f, dt);
        for (Actor& a : all) {
            const PsyBid* b = mind.bid(a.p.key);
            const Vec3 ahead(std::sin(a.p.yaw), 0, std::cos(a.p.yaw));
            Vec3 v = a.was ? ahead * a.home : Vec3();
            a.p.walks = a.was;
            if (b) {
                Vec3 to = b->target - a.p.pos; to.y = 0.0f; const float d = std::max(length(to), 0.01f);
                if (b->number != a.number) { a.number = b->number; a.aim = a.p.pos - to * (0.7f / d); }
                switch (b->what) {
                case PsyDo::Flee: v = Vec3(0, 0, to.z > 0.0f ? -b->pace : b->pace); a.p.walks = false; break;
                case PsyDo::Gather: case PsyDo::HelpUp: v = d > std::max(b->room, 0.6f) ? to * (b->pace / d) : Vec3(); a.p.walks = false; if (length(v) < 0.1f) a.p.yaw = std::atan2(to.x, to.z); break;
                case PsyDo::StepAside: v = a.aim - a.p.pos; if (length(v) > 1.2f) v = normalize(v) * 1.2f; a.p.walks = false; break;
                case PsyDo::Hurry: v = v * b->pace; break;
                case PsyDo::Look: case PsyDo::None: break;
                default: v = Vec3(); a.p.walks = false; a.p.yaw = std::atan2(to.x, to.z); break;
                }
            }
            a.p.pos = a.p.pos + v * dt; a.p.speed = length(v);
            if (a.p.speed > 0.2f) a.p.yaw = std::atan2(v.x, v.z);
            // At the end of the street they turn round.
            if (a.was && std::fabs(a.p.pos.z) > 45.0f && a.p.pos.z * std::cos(a.p.yaw) > 0.0f) a.p.yaw = wrapPi(a.p.yaw + PI);
            a.p.pos.x = clampf(a.p.pos.x, -2.4f, 2.4f);
        }
    }
    void run(double seconds, float dt = 1.0f / 30.0f) { for (double t = 0.0; t < seconds; t += dt) step(dt); }
};
