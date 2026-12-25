// What they could want now, and how much. First what has to be: a shift, a date, a child at
// the school gate. Then what there is time for before that, weighed by who they are.
#include "FolkBody.h"
#include "Soul.h"
#include <algorithm>
#include <cmath>

namespace pm {
using folk::mix;
using folk::unit;

const SoulAimInfo& soulAimInfo(SoulAim a) {
    static const SoulAimInfo k[] = {
        { "nothing", "nowhere in particular", 0.0f }, { "sleep", "to bed", 4.0f }, { "rest", "home, to put my feet up", 1.0f }, { "eat", "to get something to eat", 1.5f },
        { "work", "to work", 0.0f }, { "school", "to school", 0.0f }, { "groceries", "for groceries", 20.0f }, { "clothes", "to buy something to wear", 90.0f },
        { "errand", "for a few things for the house", 60.0f }, { "coffee", "for a coffee", 4.0f }, { "drink", "for a drink", 20.0f }, { "walk", "for a walk", 9.0f },
        { "dog", "out with the dog", 6.0f }, { "bench", "to sit for a while", 6.0f }, { "windows", "to look at the windows", 24.0f }, { "church", "to church", 40.0f },
        { "study", "to the library", 9.0f }, { "sport", "to get some exercise", 30.0f }, { "see", "to look at something", 40.0f }, { "visit", "to see a friend", 20.0f },
        { "meet", "to meet somebody", 14.0f }, { "fetch", "to fetch the little one", 0.0f }, { "bring", "to bring the little one to school", 0.0f }, { "doctor", "to the doctor", 40.0f },
        { "medicine", "to the pharmacy", 24.0f }, { "seek work", "to ask about a job", 7.0f }, { "rent", "to pay the rent", 20.0f }, { "borrow", "to ask somebody a favour", 40.0f },
        { "repay", "to pay somebody back", 24.0f }, { "make up", "to put something right", 24.0f }, { "present", "to find a present", 30.0f }, { "smoke", "for a smoke", 2.5f },
        { "paper", "to get the paper", 20.0f }, { "play", "for a game", 14.0f }, { "hide", "home, and I am locking the door", 3.0f }, { "tell", "to tell somebody something", 3.0f },
        { "gather", "to see what is going on", 6.0f }, { "trim", "to get my hair cut", 300.0f }, { "wash", "to do the washing", 100.0f },
    };
    static_assert(sizeof k / sizeof *k == (size_t)kSoulAims, "a line for each aim");
    return k[a < SoulAim::Count ? (int)a : 0];
}

namespace {
// 1 between a and b, sloping over an hour at each end; b may be past midnight.
float within(float h, float a, float b) {
    if (b > 24.0f && h < b - 24.0f) h += 24.0f;
    return saturate(h - a + 0.5f) * saturate(b - h + 0.5f);
}
} // namespace

// ---- what has to be -------------------------------------------------------------------------------
Souls::Duty Souls::nextDuty(const Soul& s) const {
    Duty d;
    const int here = s.place >= 0 ? s.place : m_homes[(size_t)s.home].place;
    auto take = [&](double due, SoulAim a, int place, float early) {
        const double leave = due - m_ground.way(here, place, nullptr, s.old() ? 0.75f : 1.0f) - early;
        if (leave >= d.leave) return false;
        d = Duty(); d.leave = leave; d.due = due; d.aim = a; d.place = place;
        return true;
    };
    // Some are always early and some never are; and no two mornings are the same.
    const float early = 0.10f + 0.14f * (s.trait(PsyTrait::Nervy) + s.trait(PsyTrait::Honest) - s.trait(PsyTrait::Playful)) + 0.10f * folk::both(s.seed, 0x600u + (uint32_t)day());
    const int today = day();
    const bool sick = s.ill > 8.0f && !(s.trait(PsyTrait::Stubborn) > 0.75f && s.ill < 40.0f);
    if (s.firm >= 0 && !sick)
        for (int k = -1; k < 3; ++k) {
            float a, b;
            if (s.workDay >= today + k || !shiftOn(s, today + k, a, b)) continue;
            if (24.0 * (today + k) + b < m_now + 1.0) continue;                  // that one he has missed
            if (take(24.0 * (today + k) + a, SoulAim::Work, m_firms[(size_t)s.firm].place, early)) d.day = today + k;
            break;
        }
    if (s.school >= 0 && !sick)
        for (int k = 0; k < 3; ++k) {
            const int w = (((today + k) % 7) + 7) % 7, year = (m_f.year + today + k) % 365;
            const bool pupil = s.trade == SoulTrade::Pupil;
            if (w > 4 || s.workDay >= today + k || (year > 178 && year < 246) || (!pupil && w == 4)) continue;
            const double due = 24.0 * (today + k) + (pupil ? s.age < 11 ? 8.4 : 8.0 : 9.5);
            if (due + 2.0 < m_now) continue;
            if (take(due, SoulAim::School, s.school, 0.6f * early)) d.day = today + k;
            break;
        }
    for (int i : s.dates) {
        const SoulDate& t = m_dates[(size_t)i];
        const int me = t.find(s.id);
        if (!t.live || me < 0 || t.state[me] != 0 || t.at + 0.7 < m_now) continue;
        if (take(t.at, SoulAim::Meet, t.place, 0.7f * early)) d.date = i;
    }
    // Whoever is at home by day fetches the little ones.
    if (!sick && (s.trade == SoulTrade::Homemaker || s.trade == SoulTrade::Retired || s.trade == SoulTrade::Jobless))
        for (int o : m_homes[(size_t)s.home].who) {
            const Soul& c = at(o);
            if (c.trade != SoulTrade::Pupil || c.age > 9 || c.school < 0 || c.workDay != today || c.with >= 0 || c.place != c.school) continue;
            if (hour() < 15.4f && take(24.0 * today + 15.1, SoulAim::Fetch, c.school, 0.05f)) d.who = o;
            break;
        }
    // What one always does on that day. Not when a date or a shift is in the way.
    for (size_t i = 0; i < s.habits.size(); ++i) {
        const SoulHabit& b = s.habits[i];
        for (int k = 0; k < 2; ++k) {
            if (!((b.days >> ((((today + k) % 7) + 7) % 7)) & 1u) || b.last >= today + k) continue;
            if (sick || unit(mix(s.seed, 0x610u + (uint32_t)i), (uint32_t)(today + k)) > b.keen) continue;
            const double due = 24.0 * (today + k) + b.from;
            if (due + std::max(0.4, 0.5 * (double)b.hours) < m_now) continue;
            if (d.aim == SoulAim::Work && d.leave < due + b.hours * 0.6) continue;
            if (take(due, b.aim, b.place, 0.0f)) { d.habit = (int)i; d.who = b.who; d.day = today + k; }
            break;
        }
    }
    return d;
}

bool Souls::takeUp(Soul& s, const Duty& d) {
    if (d.habit >= 0) s.habits[(size_t)d.habit].last = (int16_t)d.day;
    if (d.date >= 0) {
        // In bed with a cold; or not in the mood, or it has gone clean out of his head.
        const SoulDate& t = m_dates[(size_t)d.date];
        const SoulTie* k = tie(s.id, t.who[t.who[0] == s.id ? 1 : 0]);
        const float no = 0.05f + 0.10f * (1.0f - s.trait(PsyTrait::Honest)) + 0.08f * s.anger + 0.10f * s.sorrow - 0.10f * (k ? k->like : 0.0f);
        if (s.ill > 8.0f || s.roll() < no) {
            ++counts.failed[(int)(s.ill > 8.0f ? SoulWhy::Ill : SoulWhy::ChangedMind)];
            callOff(d.date, s.id, s.roll() < 0.25f + 0.6f * s.trait(PsyTrait::Honest));
            return false;
        }
    }
    if (begin(s, d.aim, d.who, d.aim == SoulAim::Work || d.aim == SoulAim::School ? -1 : d.place, d.date)) {
        // What one does every day one takes one's time over.
        if (d.habit >= 0) for (int i = s.plan.n - 1; i >= 0; --i) { SoulStep& t = s.plan.step[i]; if (t.what == SoulDo::Stay || t.what == SoulDo::Pray || (t.what == SoulDo::Eat && i > 0)) { t.hours = std::max(t.hours, std::min(0.85f * s.habits[(size_t)d.habit].hours, 4.0f)); break; } }
        return true;
    }
    // It cannot be done; then it is not asked for again.
    if (d.date >= 0) callOff(d.date, s.id, false);
    if (d.aim == SoulAim::Work || d.aim == SoulAim::School) s.workDay = (int16_t)std::max<int>(s.workDay, d.day);
    if (d.aim == SoulAim::Fetch && is(d.who)) think(d.who);
    return false;
}

// ---- what one would like -------------------------------------------------------------------------------
int Souls::confidant(const Soul& s, float like) const {
    int best = kSoulNobody;
    float most = 0.0f;
    for (const SoulTie& t : s.ties) {
        if (!is(t.who) || t.like < like || t.sore > 0.4f || at(t.who).child()) continue;
        const float w = t.like + 0.8f * t.trust + 0.5f * t.close - (at(t.who).home == s.home ? 0.2f : 0.0f);
        if (w > most) { most = w; best = t.who; }
    }
    return best;
}

float Souls::want(const Soul& s, SoulAim a, float free, int& who, int& place) const {
    const float h = hour(), ago = (float)(m_now - s.aimAt[(int)a]);
    const SoulHome& home = m_homes[(size_t)s.home];
    const bool grown = s.age >= 16, athome = s.place == home.place;
    const float rain = m_f.rain, dry = saturate(1.0f - 1.8f * rain), warm = saturate((m_f.degrees + 4.0f) / 16.0f), day_ = within(h, 7.5f, 20.0f), week = weekday() > 4 ? 1.0f : 0.0f;
    auto need = [&](SoulNeed n) { return s.of(n); };
    auto need2 = [&](SoulNeed n) { return s.of(n) * s.of(n); };
    // Nobody wants a thing again before its time.
    const float fresh = saturate(ago / std::max(soulAimInfo(a).again, 0.01f) - 0.5f);
    if (fresh <= 0.0f && a != SoulAim::Sleep && a != SoulAim::Rest) return 0.0f;
    // The dark is not for everybody.
    const float late = within(h, 22.0f, 29.5f), brave = 1.0f - late * (0.35f + 0.5f * s.trait(PsyTrait::Nervy)) * (s.kind == PsyKind::NightBird ? 0.1f : 1.0f);
    switch (a) {
    case SoulAim::Sleep: {
        // By the clock as much as by the eyes.
        float bed = s.child() ? 20.3f : s.old() ? 21.8f : s.age < 20 ? 22.3f : 22.7f;
        if (s.kind == PsyKind::NightBird) bed += 2.5f;
        bed += 0.7f * folk::both(s.seed, 88) + 0.6f * week * (float)(s.age < 45);
        const float night = within(h, bed + 0.5f, 30.0f);
        return need2(SoulNeed::Sleep) * (0.5f + 1.7f * night) + (need(SoulNeed::Sleep) > 0.93f ? 1.0f : 0.0f) + (s.ill > 20.0f ? 0.35f : 0.0f);
    }
    case SoulAim::Rest: return 0.17f + 0.5f * need2(SoulNeed::Quiet) + 0.30f * need2(SoulNeed::Sleep) + (s.ill > 0.0f ? 0.5f : 0.0f) + 0.2f * s.sorrow + (athome ? 0.05f : 0.0f) + 0.15f * rain;
    case SoulAim::Eat: {
        const float meal = std::max({ within(h, 7.0f, 9.0f), within(h, 11.8f, 14.0f), within(h, 18.0f, 20.5f) });
        return 1.5f * need2(SoulNeed::Food) * (0.55f + 0.6f * meal) + (need(SoulNeed::Food) > 0.9f ? 0.6f : 0.0f);
    }
    case SoulAim::Groceries: {
        if (!grown || h < 7.5f || h > 21.5f || s.money < 20.0f) return 0.0f;
        const float full = home.larder / (2.2f * (float)home.who.size());
        return fresh * saturate(1.0f - full) * (0.45f + 0.35f * saturate(1.5f - 3.0f * full));
    }
    case SoulAim::Clothes: return grown && s.money > 150.0f ? fresh * day_ * (1.0f - s.coat) * (0.30f + 0.5f * s.trait(PsyTrait::Vain)) * (0.7f + 0.5f * week) : 0.0f;
    case SoulAim::Errand:  return grown && s.money > 60.0f ? fresh * day_ * 0.42f * saturate(1.1f - home.order) * (0.6f + 0.6f * s.trait(PsyTrait::Patient)) : 0.0f;
    case SoulAim::Coffee:  return grown && s.money > 12.0f ? fresh * within(h, 6.5f, 17.0f) * (0.20f + 0.25f * need(SoulNeed::Sleep)) : 0.0f;
    case SoulAim::Drink:   return s.age >= 21 && s.money > 25.0f ? fresh * within(h, 17.5f, 25.0f) * brave * (0.12f + 0.40f * need(SoulNeed::Fun) + 0.30f * need(SoulNeed::Company) + 0.3f * s.sorrow) * (0.4f + 0.8f * s.trait(PsyTrait::Sociable) + 0.4f * (weekday() == 4 || weekday() == 5)) : 0.0f;
    case SoulAim::Walk:    return s.age >= 10 ? fresh * dry * (0.4f + 0.6f * warm) * within(h, 7.0f, 21.5f) * brave * (0.12f + 0.42f * need(SoulNeed::Body) + 0.22f * need(SoulNeed::Fun)) : 0.0f;
    case SoulAim::Dog:     return s.dog ? saturate((ago - 5.0f) / 4.0f) * within(h, 6.0f, 23.4f) * 1.1f : 0.0f;
    case SoulAim::Bench:   return fresh * dry * warm * within(h, 8.5f, 19.0f) * (0.08f + 0.28f * need(SoulNeed::Fun) + 0.25f * (float)s.old() + 0.15f * s.trait(PsyTrait::Patient));
    case SoulAim::Play:    return s.old() || s.age < 17 ? fresh * dry * warm * within(h, 9.5f, 18.5f) * (0.10f + 0.50f * need(SoulNeed::Fun)) : 0.0f;
    case SoulAim::Windows: return grown ? fresh * dry * within(h, 10.0f, 19.0f) * (0.05f + 0.30f * need(SoulNeed::Fun)) * (0.4f + s.trait(PsyTrait::Vain) + 0.4f * week) : 0.0f;
    case SoulAim::Church:  return s.age >= 16 ? fresh * within(h, 8.0f, 19.0f) * (0.5f * need2(SoulNeed::Faith) * (0.2f + (float)(s.kind == PsyKind::Preacher) + 0.5f * (float)s.old()) + 0.25f * s.sorrow) : 0.0f;
    case SoulAim::Study:   return s.trade == SoulTrade::Student ? fresh * within(h, 9.0f, 20.0f) * 0.42f : s.age > 25 ? fresh * day_ * 0.16f * s.trait(PsyTrait::Curious) : 0.0f;
    case SoulAim::Sport:   return s.age >= 15 && s.age < 70 ? fresh * within(h, 6.3f, 20.5f) * need2(SoulNeed::Body) * (0.75f - 0.006f * (float)s.age) : 0.0f;
    case SoulAim::See:     return grown ? fresh * within(h, 10.0f, 18.0f) * (0.10f + 0.40f * need(SoulNeed::Fun)) * (0.25f + 0.65f * week) * (0.4f + s.trait(PsyTrait::Curious)) : 0.0f;
    case SoulAim::Visit: {
        if (s.age < 10 || h < 10.0f || h > 20.5f || free < 1.0f) return 0.0f;
        float most = 0.0f;
        for (const SoulTie& t : s.ties) {
            if (!is(t.who) || t.like < 0.25f || t.sore > 0.3f || at(t.who).home == s.home) continue;
            // It is longer ago than it should be.
            const float w = (t.like + 0.4f * t.close) * saturate((float)(day() - t.day) / 6.0f + 0.15f) * (0.6f + 0.6f * unit(mix(s.seed, (uint32_t)t.who), (uint32_t)day())) * (soulFamily(t.kin) ? 1.25f : 1.0f);
            if (w > most) { most = w; who = t.who; }
        }
        return fresh * most * (0.14f + 0.65f * need(SoulNeed::Company));
    }
    case SoulAim::Meet: {
        // The telephone: when, where?
        if (s.age < 13 || h < 8.0f || h > 21.5f || s.dates.size() > 2) return 0.0f;
        float most = 0.0f;
        for (const SoulTie& t : s.ties) {
            if (!is(t.who) || t.like < 0.15f || t.sore > 0.3f || at(t.who).home == s.home || at(t.who).age < 13) continue;
            const float love = t.kin == SoulKin::Sweetheart ? 1.6f : 1.0f;
            const float w = love * (t.like + 0.2f) * (0.4f + 0.8f * unit(mix(s.seed, (uint32_t)t.who), 7u + (uint32_t)day())) * saturate((float)(day() - t.day) / (love > 1.0f ? 1.5f : 4.0f) + 0.1f);
            if (w > most) { most = w; who = t.who; }
        }
        return fresh * most * (0.20f + 0.75f * need(SoulNeed::Company)) * (0.5f + 0.7f * s.trait(PsyTrait::Sociable));
    }
    case SoulAim::Doctor:   return grown && s.ill > 34.0f && h > 8.0f && h < 17.0f && weekday() < 6 ? 0.75f : 0.0f;
    case SoulAim::Medicine: return grown && s.ill > 6.0f && h > 8.0f && h < 20.0f && s.money > 18.0f ? 0.55f * saturate(ago / 24.0f) : 0.0f;
    case SoulAim::SeekWork: return s.trade == SoulTrade::Jobless && s.age >= 18 && h > 8.5f && h < 17.0f && weekday() < 6 ? fresh * (0.55f + (s.money < 100.0f ? 0.3f : 0.0f)) * (1.0f - 0.4f * s.sorrow) : 0.0f;
    case SoulAim::Rent:     return grown && home.owed > 0.0f && s.money > home.owed + 40.0f ? 0.7f : 0.0f;
    case SoulAim::Borrow: {
        const bool short_ = s.money < 22.0f || (home.owed > 0.0f && s.money < home.owed);
        if (!grown || !short_ || h < 9.0f || h > 21.0f) return 0.0f;
        float most = 0.0f;
        for (const SoulTie& t : s.ties) if (is(t.who) && at(t.who).home != s.home && t.owes > -60.0f && t.like > 0.25f && at(t.who).age > 20) { const float w = t.like + t.trust; if (w > most) { most = w; who = t.who; } }
        return fresh * saturate(most) * (0.75f - 0.35f * s.trait(PsyTrait::Stubborn));
    }
    case SoulAim::Repay: {
        for (const SoulTie& t : s.ties) if (is(t.who) && t.owes < -1.0f && s.money > 60.0f - 1.3f * t.owes) { who = t.who; return fresh * day_ * (0.25f + 0.5f * s.trait(PsyTrait::Honest)); }
        return 0.0f;
    }
    case SoulAim::MakeUp: {
        float most = 0.0f;
        for (const SoulTie& t : s.ties) if (is(t.who) && t.sore > 0.12f && (t.like > 0.0f || soulFamily(t.kin)) && at(t.who).home != s.home) { const float w = (t.like + 0.4f * t.close) * (0.5f + t.sore); if (w > most) { most = w; who = t.who; } }
        return fresh * within(h, 9.0f, 20.5f) * most * (0.75f - 0.55f * s.trait(PsyTrait::Stubborn)) * (1.0f - s.anger);
    }
    case SoulAim::Present: {
        if (!grown || s.money < 60.0f || h < 9.0f || h > 19.0f) return 0.0f;
        const int year = (m_f.year + day()) % 365;
        for (const SoulTie& t : s.ties) if (is(t.who) && t.like > 0.45f && t.close > 0.5f && (int)at(t.who).born == year) { who = t.who; return fresh * 0.8f * (0.4f + s.trait(PsyTrait::Kind)); }
        return 0.0f;
    }
    case SoulAim::Smoke:  return s.age >= 19 && unit(s.seed, 89) < 0.17f ? fresh * 0.36f * dry : 0.0f;
    case SoulAim::Paper:  return s.age >= 40 ? fresh * within(h, 6.0f, 11.0f) * 0.22f : 0.0f;
    case SoulAim::Hide:   return s.fear > 0.45f && !athome ? 1.8f * s.fear : s.fear > 0.6f ? 0.9f * s.fear : 0.0f;
    case SoulAim::Trim:   return grown ? fresh * day_ * 0.25f * (0.4f + s.trait(PsyTrait::Vain)) : 0.0f;
    case SoulAim::Wash:   return grown ? fresh * within(h, 8.0f, 20.0f) * 0.55f * need2(SoulNeed::Order) : 0.0f;
    default: return 0.0f;
    }
    (void)place;
}

// ---- making up one's mind --------------------------------------------------------------------------------
bool Souls::begin(Soul& s, SoulAim a, int who, int place, int date) {
    s.plan = SoulPlan();
    s.plan.aim = a; s.plan.who = who; s.plan.place = place; s.plan.date = date;
    ++counts.aims[(int)a];
    const float free = a == SoulAim::Work || a == SoulAim::School || a == SoulAim::Meet || a == SoulAim::Sleep ? 12.0f : (float)std::min(12.0, std::max(0.0, nextDuty(s).leave - m_now));
    // A habit has its hour set aside for it.
    if (plan(s, place >= 0 ? std::max(free, 1.5f) : free)) return true;
    s.plan = SoulPlan();
    s.aimAt[(int)a] = std::max(s.aimAt[(int)a], (float)m_now - 0.25f * soulAimInfo(a).again);
    return false;
}

void Souls::decide(Soul& s) {
    for (int again = 0; again < 3; ++again) {
        const Duty d = nextDuty(s);
        const float free = (float)std::min(12.0, d.leave - m_now);
        if (free <= 0.04f) { if (takeUp(s, d)) return; continue; }
        struct Pick { SoulAim aim; float w; int who, place; };
        Pick best[5];
        int n = 0;
        if (s.wish.aim != SoulAim::None) {
            const Soul::Wish w = s.wish;
            // What is on one's mind waits for the morning, but not for ever.
            if (w.till < m_now) s.wish = Soul::Wish();
            else if (s.of(SoulNeed::Sleep) < 0.9f && (free > 0.5f || w.keen > 1.5f) && (w.aim == SoulAim::Hide || (hour() > 7.5f && hour() < 22.5f))) { s.wish = Soul::Wish(); if (begin(s, w.aim, w.who, w.place)) return; }
        }
        for (int i = 1; i < kSoulAims; ++i) {
            int who = kSoulNobody, place = -1;
            float w = want(s, (SoulAim)i, free, who, place);
            if (w <= 0.02f) continue;
            w *= 0.78f + 0.44f * s.roll();
            if (n == 5 && w <= best[4].w) continue;
            int at_ = n < 5 ? n++ : 4;
            for (; at_ > 0 && best[at_ - 1].w < w; --at_) best[at_] = best[at_ - 1];
            best[at_] = { (SoulAim)i, w, who, place };
        }
        bool rang = false;
        for (int i = 0; i < n; ++i) {
            if (best[i].aim == SoulAim::Meet) {
                // It costs a call, and leaves the hour free.
                s.aimAt[(int)SoulAim::Meet] = (float)m_now;
                const SoulTie* t = tie(s.id, best[i].who);
                Soul& o = m_all[(size_t)best[i].who];
                static const SoulDateKind kAny[] = { SoulDateKind::Coffee, SoulDateKind::Meal, SoulDateKind::Drinks, SoulDateKind::Walk, SoulDateKind::Coffee, SoulDateKind::Game };
                const SoulDateKind k = t && t->kin == SoulKin::Sweetheart ? SoulDateKind::Date : s.age < 21 || o.age < 21 ? SoulDateKind::Walk : kAny[(int)(5.99f * s.roll())];
                invite(s, o, k);
                rang = true;
                break;
            }
            if (begin(s, best[i].aim, best[i].who, best[i].place)) return;
        }
        if (!rang) break;
    }
    // Nothing comes to mind.
    s.plan = SoulPlan();
    s.plan.aim = SoulAim::Rest;
    s.plan.add(SoulDo::Stay, s.place, std::max(0.1f, std::min(0.8f, (float)(nextDuty(s).leave - m_now))));
}

} // namespace pm
