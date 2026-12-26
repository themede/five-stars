// Who there is on the first morning: households in houses, people in households, a character
// for each, a trade for those who have one, and the habits of a week.
#include "FolkBody.h"
#include "Soul.h"
#include "SoulNames.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace pm {
using folk::mix;
using folk::unit;

const char* soulTradeName(SoulTrade t) {
    static const char* const k[] = { "small child", "pupil", "student", "clerk", "manager", "shopkeeper", "shop hand", "cook", "waiter", "barkeeper", "builder", "docker", "mechanic", "cleaner", "porter", "courier",
        "nurse", "teacher", "librarian", "preacher", "artist", "broker", "watchman", "pensioner", "at home", "out of work" };
    static_assert(sizeof k / sizeof *k == (size_t)kSoulTrades, "a name for each trade");
    return t < SoulTrade::Count ? k[(int)t] : "?";
}
const char* soulNeedName(SoulNeed n) {
    static const char* const k[] = { "sleep", "food", "company", "fun", "quiet", "order", "exercise", "faith" };
    static_assert(sizeof k / sizeof *k == (size_t)kSoulNeeds, "a name for each need");
    return n < SoulNeed::Count ? k[(int)n] : "?";
}

// ---- one of them -----------------------------------------------------------------------------
// The same forty characters as Psyche's, chosen by age and sex, with a little of everybody's own.
void Souls::character(Soul& s) {
    float w[kPsyKinds], sum = 0.0f;
    for (int k = 0; k < kPsyKinds; ++k) {
        const PsyCharacter& c = psyCharacter((PsyKind)k);
        w[k] = c.often;
        if (s.age < c.from || s.age > c.to) w[k] = 0.0f;
        if (c.sex >= 0 && c.sex != (s.woman ? 1 : 0)) w[k] = 0.0f;
        sum += w[k];
    }
    s.kind = s.age < 14 ? PsyKind::TimidChild : PsyKind::Dreamer;
    float u = unit(s.seed, 101) * sum;
    for (int k = 0; k < kPsyKinds && sum > 0.0f; ++k) { u -= w[k]; if (u <= 0.0f && w[k] > 0.0f) { s.kind = (PsyKind)k; break; } }
    const PsyCharacter& c = psyCharacter(s.kind);
    for (int i = 0; i < kPsyTraits; ++i) s.is[i] = clampf(c.is[i] + 0.16f * (folk::both(s.seed, 110u + (uint32_t)i) + folk::both(s.seed, 130u + (uint32_t)i)), 0.02f, 0.98f);
}

int Souls::born(uint32_t n, bool woman, int age, const char* last) {
    Soul s;
    s.id = (int)m_all.size();
    s.seed = mix(n, 77u); s.rng = s.seed | 1u;
    s.woman = woman; s.age = (uint8_t)std::max(0, std::min(age, 97));
    s.born = (uint16_t)(mix(s.seed, 78) % 365u);
    s.last = last;
    s.looks = clampf(0.5f + 0.28f * (folk::both(s.seed, 79) + folk::both(s.seed, 80)), 0.0f, 1.0f);
    s.coat = 0.35f + 0.6f * unit(s.seed, 81);
    character(s);
    for (int i = 0; i < kSoulNeeds; ++i) s.need[i] = 0.45f * unit(s.seed, 90u + (uint32_t)i);
    s.of(SoulNeed::Sleep) = 0.1f;
    s.joy = 0.35f + 0.3f * unit(s.seed, 82);
    s.trade = age < 5 ? SoulTrade::Infant : age < 18 ? SoulTrade::Pupil : age >= 66 ? SoulTrade::Retired : SoulTrade::Jobless;
    s.money = age < 14 ? 2.0f + 6.0f * unit(s.seed, 83) : age < 18 ? 10.0f + 30.0f * unit(s.seed, 83) : 60.0f + 900.0f * unit(s.seed, 83) * unit(s.seed, 84);
    m_all.push_back(std::move(s));
    return (int)m_all.size() - 1;
}

// ---- a household --------------------------------------------------------------------------------
namespace {
enum class House { Alone, Pair, Family, OneParent, OldPair, OldAlone, Mates, Three, Count };
struct HouseInfo { float often; };
const HouseInfo kHouse[(int)House::Count] = { { 0.27f }, { 0.20f }, { 0.22f }, { 0.08f }, { 0.06f }, { 0.06f }, { 0.07f }, { 0.04f } };
} // namespace

void Souls::household(int place, uint32_t n) {
    SoulHome h;
    h.place = place;
    h.rent = 150.0f + 170.0f * unit(n, 1);
    h.larder = 2.0f + 6.0f * unit(n, 2);
    h.order = 0.4f + 0.5f * unit(n, 3);
    const int me = (int)m_homes.size();
    House what = House::Alone;
    float u = unit(n, 4);
    for (int i = 0; i < (int)House::Count; ++i) { u -= kHouse[i].often; if (u <= 0.0f) { what = (House)i; break; } }
    const int folk = soulFolkOf(mix(n, 5));
    const char* last = soulLast(folk, mix(n, 6));
    std::vector<const char*> taken;
    auto one = [&](bool woman, int age, const char* name, int from, uint32_t k) {
        const int i = born(mix(n, 20u + k), woman, age, name);
        // Two in one flat are not called the same; a son is now and then, but that only confuses.
        for (uint32_t t = 0; t < 9; ++t) {
            m_all[(size_t)i].first = soulFirst(from, woman, age, mix(n, 40u + k + 61u * t));
            bool same = false;
            for (const char* o : taken) same |= !std::strcmp(o, m_all[(size_t)i].first);
            if (!same) break;
        }
        taken.push_back(m_all[(size_t)i].first);
        m_all[(size_t)i].home = me; m_all[(size_t)i].place = place;
        h.who.push_back(i);
        return i;
    };
    // A wife has kept her name one time in three, and one in four has come from elsewhere.
    const int folk2 = unit(n, 7) < 0.30f ? soulFolkOf(mix(n, 8)) : folk;
    const char* last2 = unit(n, 9) < 0.35f || folk2 != folk ? soulLast(folk2, mix(n, 10)) : last;
    auto wed = [&](int a, int b, bool ring) { const float l = 0.35f + 0.6f * unit(n, 11); bondBoth(a, b, ring ? SoulKin::Spouse : SoulKin::Sweetheart, ring ? SoulKin::Spouse : SoulKin::Sweetheart, l, 0.9f); };
    auto child = [&](int parent, int kid) { bondBoth(parent, kid, SoulKin::Child, SoulKin::Parent, 0.75f, 0.9f); };
    auto kids = [&](int many, int mother, int father, int eldest) {
        std::vector<int> l;
        int age = eldest;
        for (int i = 0; i < many && age >= 0; ++i) {
            const int k = one(unit(n, 60u + (uint32_t)i) < 0.5f, age, last, folk, 10u + (uint32_t)i);
            if (mother >= 0) child(mother, k);
            if (father >= 0) child(father, k);
            for (int o : l) bondBoth(o, k, SoulKin::Sibling, SoulKin::Sibling, 0.35f + 0.5f * folk::both(n, 70u + (uint32_t)i), 0.9f);
            l.push_back(k);
            age -= 2 + (int)(3.0f * unit(n, 80u + (uint32_t)i));
        }
        return l;
    };
    switch (what) {
    case House::Alone: one(unit(n, 12) < 0.5f, 20 + (int)(44.0f * unit(n, 13)), last, folk, 0); break;
    case House::Pair: {
        const int age = 22 + (int)(40.0f * unit(n, 13)), other = std::max(20, age + (int)(6.0f * folk::both(n, 14)));
        const bool same = unit(n, 15) < 0.07f, w = unit(n, 16) < 0.5f;
        const int a = one(w, age, last, folk, 0), b = one(same ? w : !w, other, last2, folk2, 1);
        wed(a, b, age > 30 || unit(n, 17) < 0.4f);
        break;
    }
    case House::Family: {
        const int age = 27 + (int)(24.0f * unit(n, 13));
        const int a = one(true, age, last2 == last || unit(n, 18) < 0.5f ? last : last2, folk2, 0), b = one(false, age + (int)(7.0f * unit(n, 14)) - 1, last, folk, 1);
        wed(a, b, true);
        kids(1 + (int)(2.99f * unit(n, 19)), a, b, std::min(17, age - 21 - (int)(4.0f * unit(n, 20))));
        break;
    }
    case House::OneParent: {
        const bool w = unit(n, 12) < 0.8f;
        const int age = 25 + (int)(24.0f * unit(n, 13)), a = one(w, age, last, folk, 0);
        kids(1 + (int)(1.99f * unit(n, 19)), w ? a : -1, w ? -1 : a, std::min(17, age - 20 - (int)(3.0f * unit(n, 20))));
        break;
    }
    case House::OldPair: { const int age = 66 + (int)(18.0f * unit(n, 13)); const int a = one(true, age, last, folk, 0), b = one(false, age + (int)(5.0f * unit(n, 14)), last, folk, 1); wed(a, b, true); break; }
    case House::OldAlone: one(unit(n, 12) < 0.7f, 67 + (int)(22.0f * unit(n, 13)), last, folk, 0); break;
    case House::Mates: {
        const int many = 2 + (int)(1.99f * unit(n, 13));
        std::vector<int> l;
        for (int i = 0; i < many; ++i) {
            const uint32_t k = (uint32_t)i;
            const int f = soulFolkOf(mix(n, 90u + k));
            const int m = one(unit(n, 14) < 0.8f ? unit(n, 15) < 0.5f : unit(n, 100u + k) < 0.5f, 19 + (int)(14.0f * unit(n, 110u + k)), soulLast(f, mix(n, 120u + k)), f, k);
            for (int o : l) bondBoth(o, m, SoulKin::Flatmate, SoulKin::Flatmate, 0.15f + 0.5f * folk::both(n, 130u + k), 0.6f);
            l.push_back(m);
        }
        break;
    }
    case House::Three: {
        const int age = 29 + (int)(18.0f * unit(n, 13));
        const int a = one(true, age, last, folk, 0), b = one(false, age + (int)(6.0f * unit(n, 14)), last, folk, 1);
        wed(a, b, true);
        const std::vector<int> l = kids(1 + (int)(2.5f * unit(n, 19)), a, b, std::min(16, age - 22));
        const bool hers = unit(n, 21) < 0.5f;
        const int g = one(unit(n, 22) < 0.75f, age + 24 + (int)(9.0f * unit(n, 23)), hers ? last2 : last, hers ? folk2 : folk, 9);
        child(g, hers ? a : b);
        for (int k : l) bondBoth(g, k, SoulKin::Grandchild, SoulKin::Grandparent, 0.8f, 0.8f);
        break;
    }
    default: break;
    }
    // A dog, now and then: somebody has to go down with it three times a day.
    if (unit(n, 24) < 0.13f)
        for (int i : h.who) if (m_all[(size_t)i].age >= 12 && !m_all[(size_t)i].dog) { m_all[(size_t)i].dog = true; break; }
    m_homes.push_back(std::move(h));
}

// ---- the lot -----------------------------------------------------------------------------------
void Souls::settle(uint32_t seed) {
    m_all.clear(); m_homes.clear();
    m_all.reserve((size_t)m_set.souls + 8);
    const std::vector<int>& houses = m_ground.kind(MindPlace::House);
    if (houses.empty()) return;
    // Those who are known already.
    for (size_t i = 0; i < m_known.size(); ++i) {
        const SoulKnown& k = m_known[i];
        const std::string full = k.name;
        const size_t gap = full.find(' ');
        m_words.push_back(full.substr(0, gap));
        const char* first = m_words.back().c_str();
        m_words.push_back(gap == std::string::npos ? "" : full.substr(gap + 1));
        const int me = born(mix(seed, 0x4B00u + (uint32_t)i), k.woman, k.age, m_words.back().c_str());
        Soul& s = m_all[(size_t)me];
        s.first = first; s.regular = true; s.dog = k.dog; s.trade = k.trade;
        SoulHome h;
        h.place = k.home >= 0 ? k.home : houses[mix(seed, (uint32_t)i) % houses.size()];
        h.rent = 140.0f + 90.0f * unit(s.seed, 85);
        h.who.push_back(me);
        s.home = (int)m_homes.size(); s.place = h.place;
        m_homes.push_back(std::move(h));
    }
    for (size_t i = 0; i < m_known.size(); ++i)
        for (int o : m_known[i].friends) if (o > (int)i && o < (int)m_known.size()) bondBoth((int)i, o, SoulKin::Friend, SoulKin::Friend, 0.55f, 0.7f);
    // Every so many doors, so that nobody's street is empty, and then a second time round.
    const uint32_t many = (uint32_t)houses.size();
    uint32_t stride = (uint32_t)(0.618f * (float)many) | 1u;
    auto common = [](uint32_t a, uint32_t b) { while (b) { const uint32_t t = a % b; a = b; b = t; } return a; };
    while (common(stride, many) != 1u) stride += 2;
    uint32_t at = mix(seed, 1) % many;
    for (uint32_t i = 0; (int)m_all.size() < m_set.souls && i < 40u * many; ++i) {
        household(houses[at], mix(seed, 100u + i));
        at = (at + stride) % many;
    }
    for (Soul& s : m_all) { s.lived = m_now; s.of(SoulNeed::Food) = 0.2f; }
}

// ---- school -------------------------------------------------------------------------------------
void Souls::schools() {
    for (Soul& s : m_all) {
        if (s.trade != SoulTrade::Pupil && s.trade != SoulTrade::Student) continue;
        const SoulSpot& h = m_ground.at(m_homes[(size_t)s.home].place);
        SoulGround::Ask a;
        a.kind = s.trade == SoulTrade::Pupil ? MindPlace::School : MindPlace::Hall;
        a.from = h.at; a.most = 5000.0f; a.n = mix(m_seed, 0x5C0u + (uint32_t)(s.age / 6)); a.pull = 4.0f;
        a.piece = h.piece;                                    // no child goes over a bridge by itself if there is one on this side
        s.school = m_ground.pick(a);
        if (s.school < 0) { a.piece = -1; s.school = m_ground.pick(a); }
    }
}

// ---- what is done every week --------------------------------------------------------------------
namespace {
constexpr uint8_t kAll = 0x7F, kWorkdays = 0x1F, kSun = 0x40, kSat = 0x20;
uint8_t someDays(uint32_t n, int many) { uint8_t d = 0; for (uint32_t i = 0; many > 0 && i < 40; ++i) { const uint8_t b = (uint8_t)(1u << (mix(n, i) % 7u)); if (!(d & b)) { d |= b; --many; } } return d; }
} // namespace

void Souls::habits(uint32_t seed) {
    for (Soul& s : m_all) {
        if (s.age < 14) continue;
        if (s.regular && s.id < (int)m_known.size() && !m_known[(size_t)s.id].habits.empty()) { s.habits = m_known[(size_t)s.id].habits; continue; }
        const uint32_t n = mix(seed, (uint32_t)s.id);
        const int home = m_homes[(size_t)s.home].place;
        const Vec3 h = m_ground.at(home).at;
        const Vec3 w = s.firm >= 0 ? m_ground.at(m_firms[(size_t)s.firm].place).at : h;
        const int piece = m_ground.at(home).piece;
        auto find = [&](MindPlace k, const Vec3& from, float most, float hour, uint32_t m, int shop = -1) {
            SoulGround::Ask a;
            a.kind = k; a.shop = shop; a.from = from; a.most = most; a.hour = hour; a.n = mix(n, m); a.piece = piece;
            return m_ground.pick(a);
        };
        auto add = [&](SoulAim aim, uint8_t days, float from, float hours, int place, float keen) {
            if (place < 0 || !days) return;
            SoulHabit b;
            b.aim = aim; b.days = days; b.from = from; b.hours = hours; b.place = place; b.keen = keen;
            s.habits.push_back(b);
        };
        float on = 0.0f, off = 0.0f;
        const bool works = shiftOn(s, 1, on, off);
        // The coffee from the same cart on the way to work.
        if (works && unit(n, 1) < 0.45f) add(SoulAim::Coffee, kWorkdays, std::max(on - 0.5f, 4.5f), 0.15f, find(unit(n, 2) < 0.6f ? MindPlace::Stall : MindPlace::Eatery, w, 320.0f, std::max(on - 0.4f, 5.0f), 3), 0.8f);
        if (unit(n, 4) < 0.20f + 0.5f * (float)s.old()) add(SoulAim::Church, kSun, 9.6f + 0.8f * unit(n, 5), 1.4f, find(MindPlace::Church, h, 1800.0f, 10.5f, 6), 0.9f);
        else if (unit(n, 4) < 0.27f) add(SoulAim::Church, (uint8_t)(1u << 4), 12.8f, 0.9f, find(MindPlace::Church, h, 2500.0f, 13.0f, 6), 0.75f);
        // One evening is for the usual table at the usual bar.
        if (s.age >= 21 && unit(n, 7) < 0.15f + 0.45f * s.trait(PsyTrait::Sociable)) add(SoulAim::Drink, someDays(mix(n, 8), 1 + (int)(2.2f * unit(n, 9))), 19.5f + 1.6f * unit(n, 10), 2.2f, find(MindPlace::Bar, lerp(h, w, 0.5f), 1100.0f, 20.5f, 11), 0.75f);
        if (unit(n, 12) < 0.18f + 0.30f * (float)(s.age < 40)) add(SoulAim::Sport, someDays(mix(n, 13), 2), works && on < 10.0f ? 18.2f : 9.5f, 1.2f, find(MindPlace::Hall, h, 1500.0f, 18.0f, 14), 0.65f);
        if (s.old() && unit(n, 15) < 0.6f) add(SoulAim::Bench, kAll, 10.0f + 0.7f * unit(n, 16), 1.8f, find(MindPlace::Bench, h, 900.0f, -1.0f, 17), 0.85f);
        if (unit(n, 18) < 0.4f) add(SoulAim::Groceries, (uint8_t)(unit(n, 19) < 0.6f ? kSat : someDays(mix(n, 20), 1)), 10.5f + 5.0f * unit(n, 21), 0.6f, find(MindPlace::Shop, h, 700.0f, 13.0f, 22, (int)ShopKind::Deli), 0.8f);
        if (unit(n, 23) < 0.22f) add(SoulAim::Paper, kAll, works ? std::max(on - 0.8f, 5.0f) : 8.4f, 0.1f, find(MindPlace::Stall, h, 500.0f, -1.0f, 24), 0.7f);
        if (s.trade == SoulTrade::Student && unit(n, 25) < 0.7f) add(SoulAim::Study, someDays(mix(n, 26), 3), 15.0f, 2.5f, s.school, 0.7f);
        if (unit(n, 27) < 0.16f && s.age > 18) add(SoulAim::Trim, (uint8_t)(1u << (mix(n, 28) % 6u)), 16.0f + 1.5f * unit(n, 29), 0.6f, find(MindPlace::Shop, h, 900.0f, 16.5f, 30, (int)ShopKind::Barber), 0.35f);
        if (unit(n, 31) < 0.35f) add(SoulAim::Wash, (uint8_t)(1u << (mix(n, 32) % 7u)), 18.4f + unit(n, 33), 0.8f, find(MindPlace::Shop, h, 700.0f, 18.6f, 34, (int)ShopKind::Laundry), 0.6f);
        // Sunday dinner at the parents', if they live elsewhere: SoulTies has found them by now.
        for (const SoulTie& t : s.ties)
            if (t.kin == SoulKin::Parent && at(t.who).home != s.home && t.like > 0.1f && unit(n, 35) < 0.6f) { add(SoulAim::Visit, kSun, 12.6f + unit(n, 36), 2.6f, m_homes[(size_t)at(t.who).home].place, 0.85f); if (!s.habits.empty()) s.habits.back().who = t.who; break; }
    }
}

} // namespace pm
