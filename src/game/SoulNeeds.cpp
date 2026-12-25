// What time does to somebody: hunger, tiredness, a temper that cools, a cold that passes.
#include "FolkBody.h"
#include "Soul.h"
#include <algorithm>
#include <cmath>

namespace pm {
using folk::mix;
using folk::unit;
namespace {
float towards(float v, float to, float hours, float half) { return to + (v - to) * std::exp2(-hours / half); }
} // namespace

void Souls::pass(Soul& s) {
    const float h = (float)(m_now - s.lived);
    s.lived = m_now;
    if (h <= 0.0f) return;
    const SoulStep* now = s.plan.now();
    const bool asleep = !s.going && now && now->what == SoulDo::Sleep, home = !s.going && s.place == m_homes[(size_t)s.home].place;
    auto rise = [&](SoulNeed n, float hours) { s.of(n) = clampf(s.of(n) + h / hours, 0.0f, 1.0f); };
    if (asleep) rise(SoulNeed::Sleep, -7.2f); else rise(SoulNeed::Sleep, s.child() ? 14.5f : s.old() ? 15.5f : 17.5f);
    rise(SoulNeed::Food, asleep ? 18.0f : s.child() ? 6.0f : 7.0f);
    if (!asleep) {
        rise(SoulNeed::Company, 62.0f - 44.0f * s.trait(PsyTrait::Sociable));
        rise(SoulNeed::Fun, 44.0f - 22.0f * s.trait(PsyTrait::Playful));
        rise(SoulNeed::Body, s.age < 45 ? 60.0f : 110.0f);
    }
    // One who has had people round him all day would like the door shut.
    if (home) rise(SoulNeed::Quiet, asleep ? -10.0f : -5.0f);
    else rise(SoulNeed::Quiet, 9.0f + 22.0f * s.trait(PsyTrait::Sociable));
    rise(SoulNeed::Order, 130.0f);
    if (s.kind == PsyKind::Preacher || unit(s.seed, 90) < 0.30f) rise(SoulNeed::Faith, 200.0f);

    s.anger = towards(s.anger, 0.0f, h, 1.0f + 5.0f * s.trait(PsyTrait::Stubborn) + 2.0f * s.trait(PsyTrait::Hot));
    s.fear = towards(s.fear, 0.0f, h, 2.0f + 9.0f * s.trait(PsyTrait::Nervy));
    s.sorrow = towards(s.sorrow, 0.0f, h, 34.0f);
    // Hunger, a cold and no sleep pull it down; nobody is cheerful with all three.
    const float drag = 0.35f * saturate(2.0f * s.of(SoulNeed::Food) - 1.0f) + 0.35f * saturate(2.0f * s.of(SoulNeed::Sleep) - 1.0f) + (s.ill > 0.0f ? 0.25f : 0.0f) + 0.25f * saturate(2.0f * s.of(SoulNeed::Company) - 1.2f);
    const float ease = 0.48f + 0.16f * s.trait(PsyTrait::Playful) + 0.12f * s.trait(PsyTrait::Kind) - 0.18f * s.trait(PsyTrait::Nervy) - 0.10f * s.trait(PsyTrait::Hot);
    s.joy = clampf(towards(s.joy, clampf(ease - drag, 0.05f, 0.95f), h, 9.0f), 0.0f, 1.0f);
    if (s.ill > 0.0f) { s.ill -= h * (asleep || home ? 1.3f : 0.8f); if (s.ill <= 0.0f) { s.ill = 0.0f; remember(s, SoulWhat::Well, 0.4f, 0.3f); } }
}

// Once a day, in the small hours, for everybody.
void Souls::soulsDay(Soul& s) {
    pass(s);
    s.coat = std::max(0.0f, s.coat - 0.004f - 0.004f * unit(s.seed, 87));
    for (int& t : s.tried) t = -1;
    // Colds go round in the wet months, and in the household of whoever has one.
    const int year = (m_f.year + day()) % 365;
    const float winter = 0.5f + 0.5f * std::cos(TWO_PI * (float)(year - 20) / 365.0f);
    float risk = m_set.illness * (1.0f + 2.6f * winter) * (s.old() || s.child() ? 1.6f : 1.0f) * (0.7f + 0.6f * s.of(SoulNeed::Sleep));
    for (int o : m_homes[(size_t)s.home].who) if (o != s.id && at(o).ill > 12.0f) risk += 0.10f;
    if (s.ill <= 0.0f && s.roll() < risk) {
        s.ill = 20.0f + 90.0f * s.roll() * s.roll();
        ++counts.ill;
        remember(s, SoulWhat::Ill, -0.4f, 0.5f, kSoulNobody, -1, s.ill);
    }
    // Birthdays.
    if (s.born == (uint16_t)year) {
        if (s.age < 97) ++s.age;
        remember(s, SoulWhat::Birthday, 0.5f, 0.6f, kSoulNobody, -1, (float)s.age);
        if (s.age == 5 && s.trade == SoulTrade::Infant) s.trade = SoulTrade::Pupil;
        if (s.age == 18 && s.trade == SoulTrade::Pupil) { s.trade = s.trait(PsyTrait::Curious) > 0.45f ? SoulTrade::Student : SoulTrade::Jobless; s.school = -1; }
        if (s.age == 5 || s.age == 18) schools();
    }
    // How the day was, as one tells oneself in bed.
    float sum = 0.0f;
    for (const SoulMemory& m : s.memories) if (m_now - m.at < 24.0) sum += m.feel * m.weight;
    if (sum > 0.9f) remember(s, SoulWhat::GoodDay, 0.5f, 0.35f);
    else if (sum < -0.9f) remember(s, SoulWhat::BadDay, -0.5f, 0.4f);
    if (s.of(SoulNeed::Company) > 0.96f && s.roll() < 0.25f) { remember(s, SoulWhat::Lonely, -0.5f, 0.45f); s.sorrow = std::min(1.0f, s.sorrow + 0.12f); }
}

} // namespace pm
