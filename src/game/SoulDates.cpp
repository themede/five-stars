// What is agreed with somebody else. Asked for by telephone or across a table, kept or not:
// whoever is there first looks at the door for a while, and whoever has been left standing
// remembers who left him.
#include "FolkBody.h"
#include "Soul.h"
#include <algorithm>
#include <cmath>

namespace pm {
using folk::mix;
using folk::unit;

const char* soulDateName(SoulDateKind k) {
    static const char* const n[] = { "a coffee", "a meal", "drinks", "a walk", "a visit", "an evening out", "a party", "a game", "a talk", "church" };
    static_assert(sizeof n / sizeof *n == (size_t)SoulDateKind::Count, "a name for each kind of date");
    return k < SoulDateKind::Count ? n[(int)k] : "?";
}

bool Souls::freeAt(const Soul& s, double from, double to) const {
    for (int d = (int)soulDayOf(from) - 1; d <= (int)soulDayOf(to); ++d) {
        float a, b;
        if (shiftOn(s, d, a, b) && 24.0 * d + a - 0.4 < to && 24.0 * d + b + 0.2 > from) return false;
        const int w = ((d % 7) + 7) % 7;
        if (s.school >= 0 && w < 5 && 24.0 * d + 7.8 < to && 24.0 * d + 15.6 > from) return false;
    }
    for (int i : s.dates) { const SoulDate& t = m_dates[(size_t)i]; if (t.live && t.at - 0.6 < to && t.at + t.hours + 0.4 > from) return false; }
    const float h = soulHourOf(from);
    return h > (s.kind == PsyKind::NightBird ? 11.0f : 8.0f) && soulHourOf(to) > 7.0f;
}

int Souls::agree(SoulDateKind k, int host, const int* others, int n, int place, double at_, float hours) {
    int i;
    if (m_dateFree.empty()) { i = (int)m_dates.size(); m_dates.emplace_back(); }
    else { i = m_dateFree.back(); m_dateFree.pop_back(); }
    SoulDate& d = m_dates[(size_t)i];
    d = SoulDate();
    d.kind = k; d.place = place; d.at = at_; d.hours = hours; d.live = true; d.serial = ++m_serial;
    d.who[d.n++] = host;
    for (int o = 0; o < n && d.n < SoulDate::kMost; ++o) d.who[d.n++] = others[o];
    for (int o = 0; o < d.n; ++o) {
        Soul& s = m_all[(size_t)d.who[o]];
        s.dates.push_back(i);
        // Whoever sits at home or is asleep has to know that he will be leaving earlier.
        if (!s.going && s.with < 0 && !s.legs && s.wake > at_ - 0.8 && s.wake < 1e17 && !s.atWork) schedule(s, std::max(m_now + 0.01, at_ - 0.8));
    }
    ++counts.dates;
    return i;
}

bool Souls::invite(Soul& a, Soul& b, SoulDateKind k) {
    if (a.id == b.id || b.dates.size() > 3) return false;
    const SoulTie* back = tie(b.id, a.id);
    const float like = back ? back->like : 0.0f;
    // Does he want to?
    const float yes = 0.35f + 0.6f * like + 0.35f * b.of(SoulNeed::Company) + 0.2f * b.trait(PsyTrait::Sociable) - 0.4f * b.anger - (b.ill > 5.0f ? 0.6f : 0.0f) - (back ? 0.8f * back->sore : 0.0f);
    if (yes < 0.35f + 0.5f * b.roll()) { if (SoulTie* t = tieOf(a, b.id)) t->like = std::max(-1.0f, t->like - 0.015f); return false; }
    // When would suit both? The next few days, the hours that go with it.
    struct When { float from, to, hours; MindPlace place; };
    static const When kWhen[(int)SoulDateKind::Count] = {
        { 9.5f, 17.5f, 0.8f, MindPlace::Eatery }, { 12.0f, 20.0f, 1.2f, MindPlace::Eatery }, { 18.5f, 21.5f, 2.0f, MindPlace::Bar }, { 10.0f, 18.5f, 0.9f, MindPlace::Bench }, { 11.0f, 19.5f, 1.8f, MindPlace::House },
        { 18.5f, 20.5f, 2.4f, MindPlace::Eatery }, { 19.0f, 21.0f, 3.5f, MindPlace::House }, { 10.0f, 17.0f, 1.8f, MindPlace::Bench }, { 10.0f, 19.0f, 0.5f, MindPlace::Bench }, { 9.8f, 10.4f, 1.3f, MindPlace::Church } };
    When w = kWhen[(int)k];
    if (k == SoulDateKind::Drinks && (a.age < 21 || b.age < 21)) { k = SoulDateKind::Coffee; w = kWhen[0]; }
    double when = -1.0;
    for (int t = 0; t < 14 && when < 0.0; ++t) {
        const double d = 24.0 * (day() + (int)(3.6f * a.roll())) + lerpf(w.from, w.to, a.roll());
        const double q = std::floor(d * 4.0) * 0.25;             // people say "at a quarter to"
        if (q < m_now + 1.0 || !freeAt(a, q - 0.2, q + w.hours) || !freeAt(b, q - 0.2, q + w.hours)) continue;
        when = q;
    }
    if (when < 0.0) return false;
    // Half way between the two of them.
    const Vec3 pa = m_ground.at(m_homes[(size_t)a.home].place).at, pb = m_ground.at(m_homes[(size_t)b.home].place).at;
    int place = -1;
    if (w.place == MindPlace::House) place = m_homes[(size_t)a.home].place;
    else {
        SoulGround::Ask q;
        q.kind = w.place; q.from = lerp(pa, pb, 0.5f); q.most = 900.0f; q.hour = soulHourOf(when); q.stays = w.hours * 0.7f; q.n = mix(mix(a.seed, b.seed), (uint32_t)day() / 9u);
        place = m_ground.pick(q);
        if (place < 0) { q.most = 3000.0f; place = m_ground.pick(q); }
    }
    if (place < 0) return false;
    const int other = b.id;
    agree(k, a.id, &other, 1, place, when, w.hours);
    return true;
}

// He is not coming. Said in time it is a pity; not said it is something else, and waitFor sees to that.
void Souls::callOff(int date, int who, bool say) {
    SoulDate& d = m_dates[(size_t)date];
    const int me = d.find(who);
    if (!d.live || me < 0 || d.state[me] >= 3) return;
    d.state[me] = say ? 4 : 3;
    Soul& s = m_all[(size_t)who];
    s.dates.erase(std::remove(s.dates.begin(), s.dates.end(), date), s.dates.end());
    if (say)
        for (int i = 0; i < d.n; ++i) if (i != me && d.state[i] < 3) if (SoulTie* t = tieOf(m_all[(size_t)d.who[i]], who)) t->like = std::max(-1.0f, t->like - 0.03f);
    int left = 0;
    for (int i = 0; i < d.n; ++i) left += d.state[i] < 3;
    if (left == 1 && !d.begun)
        for (int i = 0; i < d.n; ++i)
            if (d.state[i] == 0 && say) { const int o = d.who[i]; d.state[i] = 4; Soul& q = m_all[(size_t)o]; q.dates.erase(std::remove(q.dates.begin(), q.dates.end(), date), q.dates.end()); left = 0; }
    if (left == 0) dateOver(date);
}

void Souls::dateOver(int date) {
    SoulDate& d = m_dates[(size_t)date];
    if (!d.live) return;
    for (int i = 0; i < d.n; ++i) { Soul& s = m_all[(size_t)d.who[i]]; s.dates.erase(std::remove(s.dates.begin(), s.dates.end(), date), s.dates.end()); }
    d.live = false;
    m_dateFree.push_back(date);
}

// At the place, or woken there: are the others here?
void Souls::waitFor(Soul& s) {
    const int date = s.plan.date;
    // Called off by the others while he was on his way: there is nobody to wait for.
    if (date < 0 || date >= (int)m_dates.size()) { ++s.plan.at; return; }
    SoulDate& d = m_dates[(size_t)date];
    const int me = d.live ? d.find(s.id) : -1;
    if (me < 0) { ++s.plan.at; return; }
    auto enjoy = [&](Soul& q) {
        // What it is does something too: they eat, drink, walk.
        if (d.kind == SoulDateKind::Meal || d.kind == SoulDateKind::Date) q.of(SoulNeed::Food) = std::max(0.0f, q.of(SoulNeed::Food) - 0.7f);
        effect(q, SoulAim::Meet, d.hours);
        if (d.kind == SoulDateKind::Walk) q.of(SoulNeed::Body) = std::max(0.0f, q.of(SoulNeed::Body) - 0.4f);
    };
    if (d.state[me] == 2 && d.begun) {
        // It has been held, and is over.
        enjoy(s);
        d.state[me] = 3;
        ++s.plan.at;
        s.dates.erase(std::remove(s.dates.begin(), s.dates.end(), date), s.dates.end());
        bool all = true;
        for (int i = 0; i < d.n; ++i) all &= d.state[i] >= 3 || d.state[i] == 0;
        if (all) dateOver(date);
        return;
    }
    const bool first = d.state[me] != 2;
    if (first && s.plan.now()) s.plan.now()->hours = (float)std::max(m_now, d.at);      // since when he has been looking at the door
    d.state[me] = 2;
    int to = 0, there = 0;
    // Whoever was here and has since had to do something else is not here any more.
    for (int i = 0; i < d.n; ++i) if (i != me && d.state[i] == 2 && m_all[(size_t)d.who[i]].plan.date != date) {
        Soul& q = m_all[(size_t)d.who[i]];
        d.state[i] = 3;
        q.dates.erase(std::remove(q.dates.begin(), q.dates.end(), date), q.dates.end());
    }
    for (int i = 0; i < d.n; ++i) { to += d.state[i] < 2; there += d.state[i] == 2; }
    const double patience = (s.plan.now() ? (double)s.plan.now()->hours : m_now) + 0.35 + 0.45 * s.trait(PsyTrait::Patient);
    if (there >= 2 && (to == 0 || !first || d.begun)) {
        // There you are.
        const double end = m_now + d.hours;
        const bool shut = mindDoor(m_ground.at(d.place).kind) && m_ground.at(d.place).kind != MindPlace::House && !open(d.place, m_now);
        const bool wet = m_f.rain > 0.3f && m_ground.at(d.place).kind == MindPlace::Bench;
        if ((shut || wet) && !d.begun) {
            // Together before a locked door: they find another one.
            SoulGround::Ask q;
            q.kind = wet ? MindPlace::Eatery : m_ground.at(d.place).kind; q.from = m_ground.at(d.place).at; q.most = 1200.0f; q.hour = hour(); q.stays = 0.5f; q.n = (uint32_t)date; q.not_ = &d.place; q.nots = 1;
            const int other = m_ground.pick(q);
            ++counts.failed[(int)(wet ? SoulWhy::Rain : SoulWhy::Shut)];
            if (other >= 0) {
                d.place = other; d.at = m_now + m_ground.way(s.place, other) + 0.1;
                for (int i = 0; i < d.n; ++i) if (d.state[i] == 2) {
                    d.state[i] = 0;
                    Soul& q2 = m_all[(size_t)d.who[i]];
                    q2.plan.n = q2.plan.at = 0;
                    q2.plan.add(SoulDo::Go, other, 0.0f); q2.plan.add(SoulDo::Wait, other, 0.0f, kSoulNobody, date);
                    if (q2.id != s.id) schedule(q2, m_now + 0.02);
                }
                return;
            }
        }
        const bool begins = !d.begun;
        d.begun = true;
        if (begins) ++counts.met;
        for (int i = 0; i < d.n; ++i) {
            if (d.state[i] != 2) continue;
            Soul& q = m_all[(size_t)d.who[i]];
            if (begins || q.id == s.id) schedule(q, end + 0.01 * i);
            // What it costs, each their own; a date is on whoever asked.
            const int f = m_firmAt[(size_t)d.place];
            if (f >= 0 && (begins || q.id == s.id)) { const float p = price(m_firms[(size_t)f], d.kind == SoulDateKind::Meal || d.kind == SoulDateKind::Date ? SoulGood::Meal : d.kind == SoulDateKind::Drinks ? SoulGood::Drink : SoulGood::Coffee); const float pays = std::min(p, q.money); q.money -= pays; m_firms[(size_t)f].taken += pays; }
        }
        // Everybody with everybody.
        for (int i = 0; i < d.n; ++i) for (int k = i + 1; k < d.n; ++k)
            if (d.state[i] == 2 && d.state[k] == 2 && (begins || d.who[i] == s.id || d.who[k] == s.id)) {
                const Chat c = speak(d.who[i], d.who[k], d.hours);
                if (d.kind == SoulDateKind::Date && !c.quarrel) pairUp(m_all[(size_t)d.who[i]], m_all[(size_t)d.who[k]]);
                if (!c.quarrel) { remember(m_all[(size_t)d.who[i]], d.kind == SoulDateKind::Party ? SoulWhat::Party : SoulWhat::Met, 0.35f, 0.4f, d.who[k], d.place); remember(m_all[(size_t)d.who[k]], d.kind == SoulDateKind::Party ? SoulWhat::Party : SoulWhat::Met, 0.35f, 0.4f, d.who[i], d.place); }
            }
        return;
    }
    if (m_now < patience - 0.01) { schedule(s, patience); return; }
    // Enough.
    d.state[me] = 3;
    s.dates.erase(std::remove(s.dates.begin(), s.dates.end(), date), s.dates.end());
    ++counts.stoodUp;
    for (int i = 0; i < d.n; ++i) {
        if (i == me || d.state[i] == 2 || d.state[i] == 4) continue;
        const int o = d.who[i];
        remember(s, SoulWhat::StoodUp, -0.6f, 0.65f, o, d.place);
        SoulTie& t = bond(s, o, SoulKin::Friend, 0.2f, 0.3f, 0.2f);
        t.like = std::max(-1.0f, t.like - 0.10f); t.trust = std::max(0.0f, t.trust - 0.12f);
        t.sore = std::min(1.0f, t.sore + 0.18f + 0.25f * s.trait(PsyTrait::Hot));
        // The other one knows it, if he has any manners.
        if (at(o).trait(PsyTrait::Honest) > 0.4f) remember(m_all[(size_t)o], SoulWhat::Missed, -0.4f, 0.45f, s.id, d.place);
    }
    bool all = true;
    for (int i = 0; i < d.n; ++i) all &= d.state[i] >= 3 || (d.state[i] == 0 && d.at + 1.2 < m_now);
    if (all) dateOver(date);
    fail(s, SoulWhy::NotThere);
}

// Parties, and what nobody came to.
void Souls::datesDay() {
    for (size_t i = 0; i < m_dates.size(); ++i) if (m_dates[i].live && m_dates[i].at + m_dates[i].hours + 8.0 < m_now) dateOver((int)i);
    const int w = weekday();
    if (w != 4 && w != 5) return;
    // One household in two hundred has people in on a Friday or a Saturday.
    for (size_t h = (size_t)(roll() * 200.0f); h < m_homes.size(); h += 120 + (size_t)(160.0f * roll())) {
        int host = -1;
        for (int o : m_homes[h].who) if (at(o).age > 19 && at(o).age < 60 && at(o).ill <= 0.0f && at(o).money > 80.0f) { host = o; break; }
        if (host < 0) continue;
        const Soul& a = at(host);
        const double t = 24.0 * day() + 19.5 + (double)(int)(5.0f * roll()) * 0.25;
        int who[SoulDate::kMost], n = 0;
        if (!freeAt(a, t - 0.5, t + 3.0)) continue;
        for (const SoulTie& k : a.ties) {
            if (n >= SoulDate::kMost - 1) break;
            if (!is(k.who) || k.like < 0.2f || k.sore > 0.2f || at(k.who).home == a.home || at(k.who).age < 18 || !freeAt(at(k.who), t - 0.2, t + 2.5) || at(k.who).dates.size() > 2) continue;
            who[n++] = k.who;
        }
        if (n >= 2) { m_all[(size_t)host].money -= 40.0f; agree(SoulDateKind::Party, host, who, n, m_homes[h].place, t, 3.0f); }
    }
}

} // namespace pm
