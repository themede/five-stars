// Who is what to whom. A tie has two ends and they need not agree: he thinks they are
// friends, she thinks he talks too much. What happens between them moves each end by itself.
#include "FolkBody.h"
#include "Soul.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace pm {
using folk::mix;
using folk::unit;

const char* soulKinName(SoulKin k) {
    static const char* const n[] = { "nobody", "spouse", "sweetheart", "parent", "child", "brother or sister", "grandparent", "grandchild", "flatmate", "friend", "neighbour", "colleague", "boss", "staff", "acquaintance", "rival", "former" };
    static_assert(sizeof n / sizeof *n == (size_t)SoulKin::Count, "a name for each tie");
    return k < SoulKin::Count ? n[(int)k] : "?";
}

const SoulTie* Souls::tie(int a, int b) const {
    if (!is(a)) return nullptr;
    for (const SoulTie& t : at(a).ties) if (t.who == b) return &t;
    return nullptr;
}

SoulTie& Souls::bond(Soul& a, int b, SoulKin k, float like, float trust, float close) {
    if (SoulTie* t = tieOf(a, b)) return *t;
    constexpr size_t kMost = 26;
    if (a.ties.size() >= kMost) {
        // Room for one more: the one who is hardly there any longer goes.
        size_t worst = kMost; float least = 0.5f;
        for (size_t i = 0; i < a.ties.size(); ++i) {
            const SoulTie& t = a.ties[i];
            if (soulFamily(t.kin) || t.kin == SoulKin::Sweetheart || t.owes != 0.0f || t.who == kSoulPlayer) continue;
            const float w = t.close + 0.6f * std::fabs(t.like);
            if (w < least || worst == kMost) { least = w; worst = i; }
        }
        if (worst < kMost) { a.ties[worst] = a.ties.back(); a.ties.pop_back(); }
    }
    SoulTie t;
    t.who = b; t.kin = k; t.like = clampf(like, -1.0f, 1.0f); t.trust = trust; t.close = close; t.day = (int16_t)(day() - 3 - (int)(mix(a.seed, (uint32_t)b) % 6u));
    a.ties.push_back(t);
    return a.ties.back();
}

void Souls::bondBoth(int a, int b, SoulKin ab, SoulKin ba, float like, float close) {
    if (a == b || !is(a) || !is(b)) return;
    Soul &p = m_all[(size_t)a], &q = m_all[(size_t)b];
    const float s = 0.25f * suits(p, q), own = 0.12f * folk::both(mix(p.seed, q.seed), 1);
    SoulTie& t = bond(p, b, ab, like + s + own, 0.30f + 0.5f * close, close);
    SoulTie& u = bond(q, a, ba, like + s - own, 0.30f + 0.5f * close, close);
    // Who was a neighbour and is now the boss, is the boss.
    if (t.kin >= SoulKin::Neighbour && ab < SoulKin::Regular) t.kin = ab;
    if (u.kin >= SoulKin::Neighbour && ba < SoulKin::Regular) u.kin = ba;
}

// Alike in most things, but two hot heads are one too many and two talkers find no listener.
float Souls::suits(const Soul& a, const Soul& b) const {
    float same = 0.0f;
    for (int i = 0; i < kPsyTraits; ++i) same += std::fabs(a.is[i] - b.is[i]);
    float v = 0.55f - 0.28f * same * 12.0f / (float)kPsyTraits / 3.0f;
    v -= 0.5f * std::max(0.0f, a.trait(PsyTrait::Hot) + b.trait(PsyTrait::Hot) - 1.2f);
    v += 0.25f * std::min(a.trait(PsyTrait::Kind), b.trait(PsyTrait::Kind)) - 0.012f * std::max(0, std::abs((int)a.age - (int)b.age) - 8);
    return clampf(v + 0.35f * folk::both(mix(a.seed, b.seed) ^ mix(b.seed, a.seed), 3), -1.0f, 1.0f);
}

int Souls::somebody(const Vec3& p, float radius, uint32_t n) const {
    int best = -1;
    uint32_t most = 0;
    m_ground.around(MindPlace::House, p, radius, [&](int i) {
        if (lengthXZ(m_ground.at(i).at - p) > radius) return;
        for (int o : m_here[(size_t)i]) { const uint32_t w = mix(n, (uint32_t)o); if (w > most) { most = w; best = o; } }
    });
    return best;
}

// ---- how it is on the first morning. Everybody is at home then: m_here says where. -----------------------
void Souls::ties(uint32_t seed) {
    for (size_t h = 0; h < m_homes.size(); ++h) {
        const SoulHome& home = m_homes[h];
        const Vec3 p = m_ground.at(home.place).at;
        for (int id : home.who) {
            Soul& s = m_all[(size_t)id];
            const uint32_t n = mix(seed, (uint32_t)id);
            if (s.age >= 16) {
                const int doors = 1 + (int)(2.4f * s.trait(PsyTrait::Sociable));
                for (int i = 0; i < doors; ++i) {
                    const int o = somebody(p, 45.0f, mix(n, 10u + (uint32_t)i));
                    if (o >= 0 && at(o).home != s.home && at(o).age >= 16) bondBoth(id, o, SoulKin::Neighbour, SoulKin::Neighbour, 0.15f, 0.25f);
                }
            }
            const int many = s.age < 6 ? 0 : 1 + (int)(4.2f * s.trait(PsyTrait::Sociable));
            for (int i = 0, t = 0; i < many && t < 14; ++t) {
                const int o = somebody(p, t < 7 ? 350.0f : 900.0f, mix(n, 40u + (uint32_t)t));
                if (o < 0 || o == id || at(o).home == s.home || std::abs((int)at(o).age - (int)s.age) > (s.age < 18 ? 2 : 14) || suits(s, at(o)) < 0.05f) continue;
                bondBoth(id, o, SoulKin::Friend, SoulKin::Friend, 0.35f + 0.3f * unit(n, 60u + (uint32_t)i), 0.35f + 0.4f * unit(n, 70u + (uint32_t)i));
                ++i;
            }
            // Old scores.
            if (s.age > 20 && unit(n, 80) < 0.05f) { const int o = somebody(p, 600.0f, mix(n, 81)); if (o >= 0 && at(o).age > 20 && at(o).home != s.home && !tie(id, o)) bondBoth(id, o, SoulKin::Rival, SoulKin::Rival, -0.55f, 0.4f); }
            // The one across the park.
            if (s.age >= 18 && s.age < 60 && mate(s) < 0 && unit(n, 82) < 0.30f)
                for (uint32_t t = 0; t < 12; ++t) {
                    const int o = somebody(p, 1200.0f, mix(n, 83u + t));
                    if (o < 0 || at(o).home == s.home || mate(at(o)) >= 0 || !couldLove(s, at(o)) || tie(id, o)) continue;
                    bondBoth(id, o, SoulKin::Sweetheart, SoulKin::Sweetheart, 0.5f, 0.55f);
                    break;
                }
            // Grown children who have moved out: the name is still the same.
            if (s.age > 48 && unit(n, 95) < 0.7f) {
                int kids = 1 + (int)(1.99f * unit(n, 96));
                for (uint32_t t = 0; t < 30 && kids > 0; ++t) {
                    const int o = somebody(p, 2600.0f, mix(n, 100u + t));
                    if (o < 0 || at(o).home == s.home || at(o).last != s.last || (int)s.age - (int)at(o).age < 20 || (int)s.age - (int)at(o).age > 42) continue;
                    bool has = false;
                    for (const SoulTie& k : at(o).ties) has |= k.kin == SoulKin::Parent && at(k.who).woman == s.woman;
                    if (has || tie(id, o)) continue;
                    bondBoth(id, o, SoulKin::Child, SoulKin::Parent, 0.55f, 0.75f);
                    --kids;
                }
            }
        }
    }
    for (const SoulFirm& f : m_firms)
        for (size_t i = 0; i < f.staff.size(); ++i) {
            if (f.boss >= 0 && f.staff[i] != f.boss) bondBoth(f.staff[i], f.boss, SoulKin::Boss, SoulKin::Staff, 0.05f, 0.3f);
            for (size_t k = 1; k <= 3 && i + k < f.staff.size(); ++k) bondBoth(f.staff[i], f.staff[i + k], SoulKin::Colleague, SoulKin::Colleague, 0.10f, 0.35f);
        }
    // Those who sit in the same class.
    std::unordered_map<int, std::vector<int>> classes;
    for (const Soul& s : m_all) if (s.school >= 0) classes[s.school * 32 + (int)s.age % 32].push_back(s.id);
    for (auto& c : classes)
        for (size_t i = 0; i < c.second.size(); ++i)
            for (int k = 0; k < 2; ++k) { const int o = c.second[mix(seed, (uint32_t)(c.second[i] * 4 + k)) % c.second.size()]; if (o != c.second[i]) bondBoth(c.second[i], o, SoulKin::Friend, SoulKin::Friend, 0.35f, 0.45f); }
}

bool Souls::couldLove(const Soul& a, const Soul& b) const {
    if (a.age < 18 || b.age < 18 || std::abs((int)a.age - (int)b.age) > 6 + (int)std::min(a.age, b.age) / 6) return false;
    auto likes = [](const Soul& s, bool woman) { return unit(s.seed, 91) < 0.07f ? woman == s.woman : woman != s.woman; };
    if (!likes(a, b.woman) || !likes(b, a.woman)) return false;
    for (const SoulTie& t : a.ties) if (t.who == b.id && soulFamily(t.kin)) return false;
    return true;
}

// ---- two who stand together -----------------------------------------------------------------------------------
Souls::Chat Souls::speak(int ia, int ib, float hours, bool seen) {
    Chat c;
    c.a = ia; c.b = ib;
    if (!is(ia) || !is(ib) || ia == ib) return c;
    Soul &a = m_all[(size_t)ia], &b = m_all[(size_t)ib];
    pass(a); pass(b);
    ++counts.talks;
    const float fit = suits(a, b);
    c.fresh = !tie(ia, ib);
    // `bond` may let somebody else go to make room, so both are asked for again when both exist.
    bond(a, ib, SoulKin::Regular, 0.08f + 0.35f * fit, 0.25f, 0.05f);
    bond(b, ia, SoulKin::Regular, 0.08f + 0.35f * fit, 0.25f, 0.05f);
    SoulTie &ta = *tieOf(a, ib), &tb = *tieOf(b, ia);
    const int16_t today = (int16_t)day();
    if (ta.day != today) { ++ta.days; ta.day = today; }
    if (tb.day != today) { ++tb.days; tb.day = today; }
    const float mood = 0.5f * (a.mood() + b.mood()) - 0.35f, sore = std::max(ta.sore, tb.sore);
    c.warmth = clampf(0.45f * fit + 0.45f * 0.5f * (ta.like + tb.like) + 0.35f * mood - 0.7f * sore + 0.35f * (a.roll() + b.roll() - 1.0f), -1.0f, 1.0f);
    // It takes a temper, a reason, or both.
    auto edge = [&](const Soul& s, const SoulTie& t) { return 0.10f * s.trait(PsyTrait::Hot) + 0.55f * s.anger * (0.3f + s.trait(PsyTrait::Hot)) + 0.25f * t.sore - 0.10f * t.like - 0.08f * s.trait(PsyTrait::Patient) + (t.owes > 40.0f && day() - t.day > 5 ? 0.08f : 0.0f) + (t.kin == SoulKin::Rival ? 0.12f : 0.0f); };
    const float hot = 0.5f * (edge(a, ta) + edge(b, tb)) - 0.16f * c.warmth;
    Talked& note = m_talked[m_talkedN++ % kTalked];
    note = { ia, ib, a.place == b.place ? a.place : -1, m_now, hours, c.warmth, false, seen };
    if (a.roll() < 0.45f * clampf(hot, 0.0f, 0.6f) * (0.35f + 0.65f * std::min(1.0f, hours))) { quarrel(a, b, clampf(0.25f + hot + 0.3f * a.roll(), 0.1f, 1.0f)); c.quarrel = note.quarrel = true; return c; }
    const float grow = std::sqrt(clampf(hours, 0.05f, 4.0f));
    auto warm = [&](Soul& s, SoulTie& t, const Soul& o) {
        t.like = clampf(t.like + 0.045f * grow * c.warmth * (1.0f - std::fabs(t.like)), -1.0f, 1.0f);
        t.close = std::min(1.0f, t.close + 0.030f * grow * (1.0f - t.close));
        t.trust = clampf(t.trust + 0.012f * grow * (c.warmth + 0.4f * o.trait(PsyTrait::Honest) - 0.1f), 0.0f, 1.0f);
        s.of(SoulNeed::Company) = std::max(0.0f, s.of(SoulNeed::Company) - 0.26f * grow * (0.6f + 0.4f * std::max(0.0f, c.warmth)));
        s.joy = clampf(s.joy + 0.05f * grow * c.warmth, 0.0f, 1.0f);
        if (o.trait(PsyTrait::Kind) > 0.55f && s.sorrow > 0.2f && t.like > 0.1f) s.sorrow *= 1.0f - 0.2f * grow;
        // From one of those one nods to, to a friend.
        if (t.kin >= SoulKin::Neighbour && t.kin <= SoulKin::Regular && t.kin != SoulKin::Boss && t.kin != SoulKin::Staff && t.like > 0.42f && t.close > 0.34f) {
            t.kin = SoulKin::Friend; ++counts.friends;
            remember(s, SoulWhat::NewFriend, 0.6f, 0.6f, o.id, s.place);
        }
    };
    warm(a, ta, b); warm(b, tb, a);
    if (sore > 0.05f && c.warmth > 0.15f) { ta.sore *= 0.4f; tb.sore *= 0.4f; if (sore > 0.25f) { c.madeUp = true; ++counts.madeUp; remember(a, SoulWhat::MadeUp, 0.5f, 0.5f, ib, a.place); remember(b, SoulWhat::MadeUp, 0.5f, 0.5f, ia, b.place); } }
    // Well, we ought to do this again.
    if (hours > 0.08f && a.age > 13 && b.age > 13 && a.home != b.home && a.dates.size() < 3) {
        const bool love = mate(a) < 0 && mate(b) < 0 && couldLove(a, b) && 0.5f * (a.looks + b.looks) + 0.6f * fit + 0.4f * ta.like > 0.72f;
        if (a.roll() < (love ? 0.32f : 0.05f + 0.10f * std::max(0.0f, ta.like)) * (0.5f + a.trait(PsyTrait::Sociable))) {
            const size_t had = a.dates.size();
            static const SoulDateKind kAny[] = { SoulDateKind::Coffee, SoulDateKind::Drinks, SoulDateKind::Meal, SoulDateKind::Game };
            c.invited = invite(a, b, love ? SoulDateKind::Date : kAny[(int)(3.99f * a.roll())]);
            if (c.invited && a.dates.size() > had) c.date = a.dates.back();
        }
    }
    return c;
}

void Souls::quarrel(Soul& a, Soul& b, float hard) {
    ++counts.quarrels;
    auto one = [&](Soul& s, Soul& o) {
        SoulTie& t = bond(s, o.id, SoulKin::Regular, -0.1f, 0.2f, 0.1f);
        t.like = std::max(-1.0f, t.like - 0.16f * hard);
        t.trust = std::max(0.0f, t.trust - 0.10f * hard);
        t.sore = std::min(1.0f, t.sore + 0.65f * hard);
        s.anger = std::min(1.0f, s.anger + 0.45f * hard); s.joy = std::max(0.0f, s.joy - 0.2f * hard);
        if (s.trait(PsyTrait::Hot) < 0.5f) s.sorrow = std::min(1.0f, s.sorrow + 0.12f * hard);
        remember(s, SoulWhat::Quarrel, -0.3f - 0.5f * hard, 0.35f + 0.5f * hard, o.id, s.place);
        if (t.kin == SoulKin::Friend && t.like < -0.15f) t.kin = SoulKin::Former;
        if (t.like < -0.5f && (t.kin == SoulKin::Regular || t.kin == SoulKin::Neighbour || t.kin == SoulKin::Former)) t.kin = SoulKin::Rival;
    };
    one(a, b); one(b, a);
}

void Souls::makeUp(Soul& a, Soul& b) {
    SoulTie* tb = tieOf(b, a.id);
    SoulTie* ta = tieOf(a, b.id);
    if (!ta || !tb) return;
    // Taken or not taken.
    const float yes = 0.45f + 0.5f * tb->like + 0.3f * b.trait(PsyTrait::Kind) - 0.45f * b.trait(PsyTrait::Stubborn) - 0.5f * b.anger + 0.2f * tb->close;
    if (yes > 0.5f * b.roll()) {
        ta->sore = 0.0f; tb->sore *= 0.15f; tb->like = std::min(1.0f, tb->like + 0.08f); ta->like = std::min(1.0f, ta->like + 0.08f);
        a.sorrow *= 0.6f; b.anger *= 0.4f;
        ++counts.madeUp;
        remember(a, SoulWhat::MadeUp, 0.6f, 0.6f, b.id, a.place); remember(b, SoulWhat::MadeUp, 0.5f, 0.5f, a.id, b.place);
    } else { ta->like = std::max(-1.0f, ta->like - 0.1f); a.sorrow = std::min(1.0f, a.sorrow + 0.15f); remember(a, SoulWhat::Insulted, -0.5f, 0.5f, b.id, a.place); }
}

// ---- for two ------------------------------------------------------------------------------------------------------
void Souls::pairUp(Soul& a, Soul& b) {
    SoulTie* ta = tieOf(a, b.id);
    SoulTie* tb = tieOf(b, a.id);
    if (!ta || !tb) return;
    if (ta->kin == SoulKin::Sweetheart) {
        ta->like = std::min(1.0f, ta->like + 0.04f); tb->like = std::min(1.0f, tb->like + 0.04f);
        ta->close = std::min(1.0f, ta->close + 0.05f); tb->close = std::min(1.0f, tb->close + 0.05f);
        // One roof, and later a ring.
        if (a.home != b.home && ta->like > 0.68f && tb->like > 0.68f && std::min(ta->days, tb->days) > 8 && a.roll() < 0.22f) {
            const bool his = m_homes[(size_t)a.home].who.size() <= m_homes[(size_t)b.home].who.size();
            moveIn(his ? b : a, his ? a.home : b.home);
        } else if (a.home == b.home && ta->like > 0.7f && tb->like > 0.7f && a.roll() < 0.12f) {
            ta->kin = tb->kin = SoulKin::Spouse;
            a.changed = b.changed = true;
            remember(a, SoulWhat::Wed, 1.0f, 1.0f, b.id); remember(b, SoulWhat::Wed, 1.0f, 1.0f, a.id);
        }
        return;
    }
    if (soulFamily(ta->kin) || mate(a) >= 0 || mate(b) >= 0 || !couldLove(a, b)) return;
    const float spark = 0.4f * (a.looks + b.looks) + 0.6f * suits(a, b) + 0.4f * std::min(ta->like, tb->like) + 0.3f * (a.roll() + b.roll() - 1.0f);
    if (spark < 0.62f) return;
    ta->kin = tb->kin = SoulKin::Sweetheart;
    ta->like = std::max(ta->like, 0.45f); tb->like = std::max(tb->like, 0.45f);
    a.changed = b.changed = true;
    a.sorrow *= 0.3f; b.sorrow *= 0.3f;
    ++counts.pairs;
    remember(a, SoulWhat::Kissed, 0.9f, 0.85f, b.id, a.place); remember(b, SoulWhat::Kissed, 0.9f, 0.85f, a.id, b.place);
}

void Souls::part(Soul& a, Soul& b) {
    SoulTie* ta = tieOf(a, b.id);
    SoulTie* tb = tieOf(b, a.id);
    if (!ta || !tb) return;
    ta->kin = tb->kin = SoulKin::Former;
    ta->sore = std::max(ta->sore, 0.5f); tb->sore = std::max(tb->sore, 0.5f);
    a.changed = b.changed = true;
    ++counts.parted;
    remember(a, SoulWhat::Parted, -0.9f, 0.9f, b.id); remember(b, SoulWhat::Parted, -0.9f, 0.9f, a.id);
    a.sorrow = std::min(1.0f, a.sorrow + 0.3f + 0.3f * tb->like); b.sorrow = std::min(1.0f, b.sorrow + 0.6f);
    if (a.home != b.home) return;
    // Whoever has no children there packs a bag.
    auto kids = [&](const Soul& s) { int n = 0; for (const SoulTie& t : s.ties) n += t.kin == SoulKin::Child && is(t.who) && at(t.who).home == s.home && at(t.who).age < 18; return n; };
    Soul& goes = kids(a) > kids(b) || (kids(a) == kids(b) && a.woman && !b.woman) ? b : a;
    SoulGround::Ask q;
    q.kind = MindPlace::House; q.from = m_ground.at(m_homes[(size_t)goes.home].place).at; q.least = 60.0f; q.most = 1500.0f; q.n = mix(goes.seed, (uint32_t)day()); q.pull = 0.5f;
    const int place = m_ground.pick(q);
    if (place < 0) return;
    SoulHome h;
    h.place = place; h.rent = 150.0f + 90.0f * unit(goes.seed, 85); h.larder = 2.0f; h.order = 0.4f;
    m_homes.push_back(h);
    moveIn(goes, (int)m_homes.size() - 1);
}

void Souls::moveIn(Soul& s, int home) {
    std::vector<int>& old = m_homes[(size_t)s.home].who;
    old.erase(std::remove(old.begin(), old.end(), s.id), old.end());
    for (int o : old) if (at(o).with == s.id) letGo(s);
    s.home = home;
    m_homes[(size_t)home].who.push_back(s.id);
    s.changed = true;
    // The bench and the baker by the old door are no longer on the way.
    for (size_t i = 0; i < s.habits.size();) if (s.habits[i].aim == SoulAim::Bench || s.habits[i].aim == SoulAim::Groceries || s.habits[i].aim == SoulAim::Paper || s.habits[i].aim == SoulAim::Wash) s.habits.erase(s.habits.begin() + (long long)i); else ++i;
    remember(s, SoulWhat::Moved, 0.2f, 0.8f, kSoulNobody, m_homes[(size_t)home].place);
}

// ---- in the small hours ---------------------------------------------------------------------------------------------
void Souls::tiesDay(Soul& s) {
    const int today = day();
    int gone = kSoulNobody;
    for (SoulTie& t : s.ties) {
        if (!is(t.who)) continue;
        const Soul& o = at(t.who);
        const bool here = o.home == s.home;
        t.sore *= 0.93f - 0.16f * (1.0f - s.trait(PsyTrait::Stubborn));
        if (t.sore < 0.02f) t.sore = 0.0f;
        if (here) {
            // A day under one roof: mostly nothing, now and then the dishes.
            t.day = (int16_t)today; ++t.days;
            t.close = std::min(1.0f, t.close + 0.01f);
            const float base = soulFamily(t.kin) ? 0.62f : 0.40f;
            t.like += 0.03f * (base + 0.3f * suits(s, o) - t.like);
        } else if (today - t.day > 9) {
            t.close = std::max(soulFamily(t.kin) ? 0.35f : 0.0f, t.close - 0.012f);
            if (!soulFamily(t.kin)) t.like *= 0.995f;
        }
        if (t.owes > 25.0f && today - t.day > 7 && s.roll() < 0.12f) { t.trust = std::max(0.0f, t.trust - 0.06f); t.sore = std::min(1.0f, t.sore + 0.10f); remember(s, SoulWhat::NotRepaid, -0.4f, 0.5f, t.who, -1, t.owes); }
        if ((t.kin == SoulKin::Sweetheart || t.kin == SoulKin::Spouse) && s.id < t.who) {
            const SoulTie* back = tie(t.who, s.id);
            const float worst = std::min(t.like, back ? back->like : t.like), hold = t.kin == SoulKin::Spouse ? -0.32f : 0.02f;
            if (worst < hold && s.roll() < 0.22f) gone = t.who;
        }
    }
    // Under one roof there is always a reason.
    const SoulHome& h = m_homes[(size_t)s.home];
    if (h.who.size() > 1 && s.age > 13 && s.roll() < 0.010f + 0.03f * (1.0f - h.order) + 0.05f * s.anger) {
        const int o = h.who[(size_t)(s.roll() * 0.999f * (float)h.who.size())];
        if (o != s.id && at(o).age > 13) quarrel(s, m_all[(size_t)o], 0.2f + 0.5f * s.roll());
    }
    if (gone >= 0) part(s, m_all[(size_t)gone]);
    // Those one has all but forgotten.
    for (size_t i = 0; i < s.ties.size();) {
        const SoulTie& t = s.ties[i];
        if (t.kin == SoulKin::Regular && t.close < 0.03f && std::fabs(t.like) < 0.2f && t.owes == 0.0f && t.sore == 0.0f) { s.ties[i] = s.ties.back(); s.ties.pop_back(); } else ++i;
    }
}

} // namespace pm
