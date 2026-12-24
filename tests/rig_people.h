// =============================================================================
//  rig_people.h - the row of people the rig tests walk along (header only, no
//  window and no renderer: skeleton_stage.h has the same row for pictures).
//  docs/skeleton/PLAN.md, section 4, rule 6.
// =============================================================================
#pragma once
#include <vector>
#include "../src/anim/Skeleton.h"
#include "../src/anim/BodyPlan.h"

namespace pm {

struct RigPerson { BodySpec spec; const char* name; };

inline const std::vector<RigPerson>& rigPeople() {
    static const std::vector<RigPerson> row = [] {
        std::vector<RigPerson> r;
        const auto who = [&](float age, float height, float female, const char* name) {
            BodySpec s; s.age = age; s.height = height; s.female = female;
            r.push_back({ s, name });
        };
        who(2, 0, 0, "boy 2");    who(4, 0, 1, "girl 4");   who(6, 0, 0, "boy 6");    who(8, 0, 1, "girl 8");
        who(10, 0, 0, "boy 10");  who(12, 0, 1, "girl 12"); who(14, 0, 0, "boy 14");  who(16, 0, 1, "girl 16");
        who(30, 1.50f, 1, "woman 1.50"); who(30, 1.50f, 0, "man 1.50");
        who(30, 1.63f, 1, "woman 1.63"); who(30, 1.63f, 0, "man 1.63");
        who(30, 1.76f, 1, "woman 1.76"); who(30, 1.76f, 0, "man 1.76");
        who(30, 1.90f, 1, "woman 1.90"); who(30, 1.90f, 0, "man 1.90");
        who(30, 2.05f, 1, "woman 2.05"); who(30, 2.05f, 0, "man 2.05");
        who(75, 0, 1, "woman 75"); who(75, 0, 0, "man 75");
        return r;
    }();
    return row;
}

inline float rand01(uint32_t& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s & 0xFFFFFFu) / 16777216.0f; }

// Anybody at all, inside the sane range of BodySpec.
inline BodySpec anyBody(uint32_t& rng) {
    const auto sd = [&] { return (rand01(rng) + rand01(rng) + rand01(rng) - 1.5f) * (5.0f / 3.0f); };   // -2.5 .. 2.5
    BodySpec s;
    s.age = 2.0f + 88.0f * rand01(rng) * rand01(rng);
    s.female = rand01(rng) < 0.5f ? 0.0f : 1.0f;
    s.height = typicalHeight(s.age, s.female) * (1.0f + 0.05f * sd());
    s.build = 1.2f * (2.0f * rand01(rng) - 1.0f);
    s.legs = sd(); s.arms = sd(); s.shoulders = sd(); s.hips = sd(); s.head = sd(); s.hands = sd(); s.feet = sd();
    return s;
}

} // namespace pm
