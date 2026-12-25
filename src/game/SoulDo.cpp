// A step begun, a step done, a step come to nothing. This is the engine: whoever is due is
// taken as far as his next pause, and put back into the queue.
#include "FolkBody.h"
#include "Soul.h"
#include <algorithm>
#include <cmath>

namespace pm {
using folk::mix;
using folk::unit;

const char* soulWhyName(SoulWhy w) {
    static const char* const k[] = { "nothing", "it was shut", "nobody was there to serve", "it was sold out", "it was too dear", "it was full", "nobody came", "there was no way there", "it rained", "it was too late", "the answer was no", "of being ill", "of fear", "there was no such place", "of a change of mind" };
    static_assert(sizeof k / sizeof *k == (size_t)SoulWhy::Count, "a name for each reason");
    return w < SoulWhy::Count ? k[(int)w] : "?";
}

// ---- where they are ----------------------------------------------------------------------------
void Souls::schedule(Soul& s, double at_) {
    ++s.stamp;
    s.wake = at_;
    // Whoever has legs is waited for; Minds says when he is there.
    if (!s.legs && s.with < 0 && at_ < 1e17) m_due.push({ at_, s.id, s.stamp });
}

void Souls::leavePlace(Soul& s) {
    if (s.place < 0) return;
    std::vector<int>& l = m_here[(size_t)s.place];
    for (size_t i = 0; i < l.size(); ++i) if (l[i] == s.id) { l[i] = l.back(); l.pop_back(); break; }
    if (s.atWork) clockOut(s, 0.0f);
    s.place = -1;
}

void Souls::putAt(Soul& s, int place) {
    leavePlace(s);
    s.place = place;
    if (place >= 0) m_here[(size_t)place].push_back(s.id);
}

void Souls::go(Soul& s, int place) {
    const int from = s.place;
    leavePlace(s);
    s.from = from; s.to = place; s.going = true;
    s.t0 = m_now;
    const SoulStep* now = s.plan.now();
    if (now && now->what == SoulDo::Round) { s.by = SoulBy::Foot; s.t1 = m_now + std::max(0.1f, now->hours); }
    else {
        const float pace = s.old() ? 0.75f : s.child() ? 0.85f : 0.9f + 0.25f * s.trait(PsyTrait::Hurried);
        const float way = m_ground.way(from, place, &s.by, pace);
        // A train that stands in the tunnel, a street that is up.
        const float slip = s.by == SoulBy::Foot ? 0.06f * s.roll() : 0.12f * s.roll() + (s.roll() < 0.05f ? 0.35f * s.roll() : 0.0f);
        s.t1 = m_now + way * (1.0f + slip) + (s.by == SoulBy::Foot ? 0.0f : 0.1f * slip);
    }
    if (m_wayAt[(size_t)s.id] < 0) { m_wayAt[(size_t)s.id] = (int)m_onWay.size(); m_onWay.push_back(s.id); }
    ++counts.trips;
    m_trip[m_tripN++ % kTrips] = { s.id, from, place, m_now };
    bring(s, place);
}

void Souls::arrive(Soul& s) {
    s.going = false;
    const int k = m_wayAt[(size_t)s.id];
    if (k >= 0) { m_onWay[(size_t)k] = m_onWay.back(); m_wayAt[(size_t)m_onWay.back()] = k; m_onWay.pop_back(); m_wayAt[(size_t)s.id] = -1; }
    s.was = s.from; s.came = m_now;
    putAt(s, s.to);
    s.from = s.to = -1;
    if (m_f.rain > 0.35f && s.by == SoulBy::Foot && s.t1 - s.t0 > 0.12 && s.roll() < 0.25f) remember(s, SoulWhat::Wet, -0.3f, 0.2f);
    // Those who came along are there too; at home everybody goes their own way again.
    const bool home = s.place == m_homes[(size_t)s.home].place;
    for (int o : m_homes[(size_t)s.home].who) {
        Soul& c = m_all[(size_t)o];
        if (c.with != s.id) continue;
        c.going = false; c.from = c.to = -1;
        putAt(c, s.place);
        if (home) { c.with = kSoulNobody; c.legs = false; c.plan = SoulPlan(); schedule(c, m_now + 0.05); }
    }
}

// Small children do not stay behind by themselves; and whoever is being taken somewhere comes.
void Souls::bring(Soul& s, int place) {
    const SoulHome& h = m_homes[(size_t)s.home];
    if (h.who.size() < 2) return;
    const bool from = s.from == h.place;
    for (int o : h.who) {
        if (o == s.id) continue;
        Soul& c = m_all[(size_t)o];
        if (c.with == s.id) { leavePlace(c); c.from = s.from; c.to = place; c.going = true; c.t0 = s.t0; c.t1 = s.t1; continue; }
        if (!from || c.place != h.place || c.with >= 0 || c.legs || c.age >= 14) continue;
        const bool asked = s.plan.aim == SoulAim::Bring && s.plan.who == o;
        bool take = asked;
        if (!asked && c.age < 7 && s.age >= 18 && s.plan.aim != SoulAim::Work) {
            bool other = false;                               // is there anybody else to look after it?
            for (int g : h.who) if (g != s.id && g != o && at(g).age >= 14 && at(g).place == h.place) other = true;
            const bool nice = s.plan.aim == SoulAim::Walk || s.plan.aim == SoulAim::Bench || s.plan.aim == SoulAim::Visit || s.plan.aim == SoulAim::See || s.plan.aim == SoulAim::Dog;
            const SoulStep* cs = c.plan.now();
            take = !(cs && cs->what == SoulDo::Sleep) && (!other || (nice && s.roll() < 0.6f));
        }
        if (!take) continue;
        c.with = s.id; c.plan = SoulPlan();
        schedule(c, 1e18);
        leavePlace(c);
        c.from = s.from; c.to = place; c.going = true; c.t0 = s.t0; c.t1 = s.t1;
    }
}

void Souls::letGo(Soul& s) {
    for (int o : m_homes[(size_t)s.home].who) {
        Soul& c = m_all[(size_t)o];
        if (c.with != s.id) continue;
        c.with = kSoulNobody; c.legs = false; c.plan = SoulPlan();
        if (c.going) { c.going = false; c.from = c.to = -1; }
        if (c.place < 0) putAt(c, s.place >= 0 ? s.place : m_homes[(size_t)c.home].place);
        schedule(c, m_now + 0.02);
    }
}

void Souls::setPlace(int soul, int place) { if (is(soul) && place >= 0 && place < m_ground.size()) { Soul& s = m_all[(size_t)soul]; if (s.going) { s.to = place; arrive(s); } else putAt(s, place); } }

bool Souls::open(int place, double at_) const {
    if (place < 0) return false;
    if (!m_ground.at(place).open(soulHourOf(at_))) return false;
    const int f = m_firmAt[(size_t)place];
    if (f < 0) return true;
    const SoulFirm& w = m_firms[(size_t)f];
    if (w.own || at_ > m_now + 1.0 || (w.kind != SoulTradeOf::Shop && w.kind != SoulTradeOf::Eatery && w.kind != SoulTradeOf::Bar)) return true;
    if (w.in > 0) return true;
    // Nobody is in who has a name. If one of them ought to be, the shutter is down; if it is the
    // hour of a stand-in, or he has just gone for his sandwich, somebody is there all the same.
    for (int o : w.staff) {
        float a, b;
        if (at(o).plan.aim == SoulAim::Work && !at(o).plan.done() && w.staff.size() > 1) continue;
        for (int k = -1; k < 1; ++k) { const double d = 24.0 * (soulDayOf(at_) + k); if (shiftOn(at(o), (int)(d / 24.0), a, b) && at_ > d + a + 0.4 && at_ < d + b) return false; }
    }
    return true;
}

// ---- the counter -----------------------------------------------------------------------------------
SoulWhy Souls::buy(Soul& s, SoulGood g, int place) {
    const int k = m_firmAt[(size_t)place];
    const bool stall = m_ground.at(place).kind == MindPlace::Stall;
    if (!stall) {
        if (!m_ground.at(place).open(hour())) return SoulWhy::Shut;
        if (!open(place, m_now)) return SoulWhy::NoStaff;
    }
    float costs = stall ? (g == SoulGood::Meal ? 6.0f : g == SoulGood::Coffee ? 2.5f : 2.0f) : 10.0f;
    SoulFirm* f = k >= 0 ? &m_firms[(size_t)k] : nullptr;
    if (f) {
        costs = price(*f, g);
        // A full house is no use to somebody who is hungry now.
        if (g == SoulGood::Meal && (int)m_here[(size_t)place].size() > 26) return SoulWhy::Full;
        const bool hands = g != SoulGood::Trim && g != SoulGood::Wash && g != SoulGood::Drink && g != SoulGood::Coffee;
        if (hands && f->stock < 0.03f + 0.04f * s.roll()) return SoulWhy::Sold;
    }
    if (s.money < costs || (costs > 25.0f && s.money < costs * 1.4f && s.kind == PsyKind::Miser)) return SoulWhy::Dear;
    s.money -= costs;
    if (f) { f->taken += costs; if (g != SoulGood::Trim && g != SoulGood::Wash) f->stock = std::max(0.0f, f->stock - (g == SoulGood::Food ? 0.007f : 0.010f)); }
    ++counts.sold;
    SoulHome& h = m_homes[(size_t)s.home];
    switch (g) {
    case SoulGood::Food:      h.larder = std::min(h.larder + 9.0f, 4.0f * (float)h.who.size() + 8.0f); break;
    case SoulGood::Meal:      break;
    case SoulGood::Coffee:    s.of(SoulNeed::Sleep) = std::max(0.0f, s.of(SoulNeed::Sleep) - 0.07f); s.of(SoulNeed::Food) = std::max(0.0f, s.of(SoulNeed::Food) - 0.05f); s.joy = std::min(1.0f, s.joy + 0.03f); break;
    case SoulGood::Drink:     s.of(SoulNeed::Fun) = std::max(0.0f, s.of(SoulNeed::Fun) - 0.12f); s.sorrow *= 0.9f; break;
    case SoulGood::Clothes:   s.coat = std::min(1.0f, s.coat + 0.45f); s.joy = std::min(1.0f, s.joy + 0.08f); break;
    case SoulGood::Medicine:  s.ill = std::max(0.0f, s.ill * 0.7f - 4.0f); break;
    case SoulGood::Household: h.order = std::min(1.0f, h.order + 0.3f); break;
    case SoulGood::Wash:      s.of(SoulNeed::Order) = 0.0f; break;
    case SoulGood::Trim:      s.joy = std::min(1.0f, s.joy + 0.05f); break;
    default: break;
    }
    return SoulWhy::None;
}

// ---- what an hour of it does ----------------------------------------------------------------------------
void Souls::effect(Soul& s, SoulAim a, float hours) {
    auto ease = [&](SoulNeed n, float each) { s.of(n) = clampf(s.of(n) - each * hours, 0.0f, 1.0f); };
    switch (a) {
    case SoulAim::Rest:    ease(SoulNeed::Fun, 0.10f); ease(SoulNeed::Sleep, 0.02f); break;
    case SoulAim::Hide:    s.fear = std::max(0.0f, s.fear - 0.12f * hours); break;
    case SoulAim::Drink:   ease(SoulNeed::Fun, 0.30f); ease(SoulNeed::Company, 0.12f); break;
    case SoulAim::Walk: case SoulAim::Dog: ease(SoulNeed::Body, 0.55f); ease(SoulNeed::Fun, 0.22f); s.anger *= 0.7f; break;
    case SoulAim::Sport:   ease(SoulNeed::Body, 0.95f); ease(SoulNeed::Fun, 0.20f); s.anger *= 0.6f; break;
    case SoulAim::Bench:   ease(SoulNeed::Fun, 0.25f); ease(SoulNeed::Quiet, 0.10f); break;
    case SoulAim::Play:    ease(SoulNeed::Fun, 0.40f); ease(SoulNeed::Company, 0.15f); break;
    case SoulAim::Windows: ease(SoulNeed::Fun, 0.80f); break;
    case SoulAim::See: case SoulAim::Gather: ease(SoulNeed::Fun, 0.50f); break;
    case SoulAim::Wash:    s.of(SoulNeed::Order) = 0.0f; break;
    case SoulAim::Church:  ease(SoulNeed::Faith, 1.2f); s.sorrow *= 0.8f; s.fear *= 0.8f; break;
    case SoulAim::Visit: case SoulAim::MakeUp: case SoulAim::Meet: ease(SoulNeed::Company, 0.45f); ease(SoulNeed::Fun, 0.30f); break;
    default: break;
    }
}

// Who else is here? One known, sooner than a stranger; a stranger, sometimes, all the same.
void Souls::mingle(Soul& s, float hours) {
    if (s.place < 0 || hours < 0.05f || s.age < 6) return;
    const std::vector<int>& l = m_here[(size_t)s.place];
    if (l.size() < 2) return;
    const int many = std::min((int)l.size(), 10), from = (int)(s.roll() * 0.999f * (float)l.size());
    int best = -1;
    float most = 0.12f;
    for (int i = 0; i < many; ++i) {
        const int o = l[(size_t)((from + i) % (int)l.size())];
        if (o == s.id || at(o).with == s.id || at(o).age < 6) continue;
        const SoulStep* now = at(o).plan.now();
        if (now && now->what == SoulDo::Sleep) continue;
        const SoulTie* t = tie(s.id, o);
        const float w = (t ? 0.35f + 0.5f * t->like + 0.2f * t->close : 0.30f * s.trait(PsyTrait::Sociable)) * (0.6f + 0.8f * s.roll());
        if (w > most) { most = w; best = o; }
    }
    if (best >= 0) speak(s.id, best, std::min(hours, 2.0f));
}

void Souls::stay(Soul& s, float hours) { schedule(s, m_now + std::max(0.02f, hours)); }

// ---- the engine ----------------------------------------------------------------------------------------------
// Begins plan.now(). Either it takes time, and then he is in the queue; or it is over at once,
// and plan.at has moved on; or it has come to nothing, and there is another plan.
void Souls::start(Soul& s) {
    SoulStep& t = *s.plan.now();
    s.since = m_now;
    ++counts.steps;
    auto next = [&] { ++s.plan.at; };
    switch (t.what) {
    case SoulDo::Go:
        if (t.place == s.place) { next(); return; }
        go(s, t.place);
        schedule(s, s.t1);
        return;
    case SoulDo::Round:
        go(s, s.place);
        schedule(s, s.t1);
        return;
    case SoulDo::Sleep: {
        const Duty d = nextDuty(s);
        // A bath and a slice of bread before one leaves; and now and then the clock is not heard.
        const double up = d.leave - (0.35 + 0.35 * s.trait(PsyTrait::Patient));
        double until = m_now + std::max(1.0, 7.3 * s.of(SoulNeed::Sleep) + 0.8 * s.roll());
        if (until > up) until = s.roll() < 0.015f + 0.07f * s.of(SoulNeed::Sleep) * (1.2f - s.trait(PsyTrait::Nervy)) ? up + 0.5 + 1.2 * s.roll() : up;
        schedule(s, std::max(until, m_now + 0.4));
        return;
    }
    case SoulDo::Eat: {
        SoulHome& h = m_homes[(size_t)s.home];
        const MindPlace k = m_ground.at(s.place).kind;
        if (s.place == h.place) { if (h.larder < 1.0f && !s.child() && hour() > 5.5f && hour() < 22.5f) { fail(s, SoulWhy::Sold); return; } h.larder = std::max(0.0f, h.larder - 1.0f); }
        else if (k == MindPlace::Eatery || k == MindPlace::Stall) { const SoulWhy w = buy(s, SoulGood::Meal, s.place); if (w != SoulWhy::None) { fail(s, w); return; } }
        else if (t.who >= 0) {
            const Soul& o = at(t.who);
            if (o.place != s.place) { fail(s, SoulWhy::NotThere); return; }
            SoulHome& theirs = m_homes[(size_t)o.home];
            if (theirs.larder < 1.0f) { fail(s, SoulWhy::Sold); return; }
            theirs.larder -= 1.0f;
        }
        stay(s, t.hours);
        return;
    }
    case SoulDo::Buy: {
        const SoulWhy w = buy(s, (SoulGood)t.arg, s.place);
        if (w != SoulWhy::None) { fail(s, w); return; }
        stay(s, t.hours);
        return;
    }
    case SoulDo::Work: {
        float a = 0.0f, b = 0.0f;
        double from = m_now, to = m_now + 1.0;
        bool on = false;
        for (int k = -1; k < 2 && !on; ++k) if (shiftOn(s, day() + k, a, b)) { from = 24.0 * (day() + k) + a; to = 24.0 * (day() + k) + b; on = to > m_now + 0.02 && from < m_now + 3.0; }
        if (!on) { s.workDay = std::max<int16_t>(s.workDay, (int16_t)day()); next(); return; }
        // Back from lunch is not late.
        const bool again = s.plan.at > 0 && s.workDay >= (int16_t)soulDayOf(from);
        clockIn(s, again ? m_now : from);
        if (s.firm < 0) { s.plan = SoulPlan(); return; }          // that was one morning too many
        schedule(s, t.hours > 0.0f ? std::min(to, std::max(m_now, from) + t.hours) : to);
        return;
    }
    case SoulDo::Learn: {
        const bool pupil = s.trade == SoulTrade::Pupil;
        s.workDay = (int16_t)day();
        letGo(s);
        const double to = 24.0 * day() + (pupil ? 15.2 : 14.0);
        if (to < m_now + 0.1) { next(); return; }
        schedule(s, to);
        return;
    }
    case SoulDo::Wait: waitFor(s); return;
    case SoulDo::Talk: {
        if (!is(t.who) || at(t.who).place != s.place) { fail(s, SoulWhy::NotThere); return; }
        const SoulStep* o = at(t.who).plan.now();
        if (o && o->what == SoulDo::Sleep && s.plan.aim != SoulAim::Tell) { fail(s, SoulWhy::NotThere); return; }
        Soul& other = m_all[(size_t)t.who];
        if (t.arg == 1) {                                     // a parcel
            remember(s, SoulWhat::Gift, 0.4f, 0.4f, t.who);
            remember(other, SoulWhat::GotGift, 0.8f, 0.7f, s.id);
            if (SoulTie* k = tieOf(other, s.id)) k->like = std::min(1.0f, k->like + 0.12f);
        }
        if (s.plan.aim == SoulAim::MakeUp) makeUp(s, other); else speak(s.id, t.who, 0.4f);
        stay(s, 0.12f);
        return;
    }
    case SoulDo::Collect: {
        Soul& c = m_all[(size_t)t.who];
        if (c.place != s.place || c.with >= 0) { fail(s, SoulWhy::NotThere); return; }
        const SoulStep* o = c.plan.now();
        // Too early: at the gate with the others. The child finds him there; see step().
        if (o && o->what == SoulDo::Learn && c.wake > m_now) { schedule(s, c.wake + 0.01); return; }
        c.with = s.id; c.plan = SoulPlan();
        schedule(c, 1e18);
        next();
        return;
    }
    case SoulDo::Leave: {
        // At the gate.
        for (int o : m_homes[(size_t)s.home].who) {
            Soul& c = m_all[(size_t)o];
            if (c.with != s.id || c.school != s.place) continue;
            c.with = kSoulNobody; c.legs = false;
            c.plan = SoulPlan(); c.plan.aim = SoulAim::School; c.plan.add(SoulDo::Learn, s.place, 0.0f);
            schedule(c, m_now + 0.01);
        }
        next();
        return;
    }
    case SoulDo::Pay: {
        SoulHome& h = m_homes[(size_t)s.home];
        if (s.plan.aim == SoulAim::Rent) { const float p = std::min(h.owed, std::max(0.0f, s.money - 20.0f)); s.money -= p; h.owed -= p; next(); return; }
        if (!is(t.who) || at(t.who).place != s.place) { fail(s, SoulWhy::NotThere); return; }
        SoulTie* mine = tieOf(s, t.who);
        SoulTie* his = tieOf(m_all[(size_t)t.who], s.id);
        if (mine && mine->owes < 0.0f) {
            const float p = std::min(-mine->owes, s.money);
            s.money -= p; m_all[(size_t)t.who].money += p; mine->owes += p;
            if (his) { his->owes -= p; his->trust = std::min(1.0f, his->trust + 0.12f); his->like = std::min(1.0f, his->like + 0.05f); }
            remember(m_all[(size_t)t.who], SoulWhat::Repaid, 0.5f, 0.5f, s.id, -1, p);
        }
        stay(s, t.hours);
        return;
    }
    case SoulDo::Ask: {
        if (t.arg == 1) {                                     // is there any work?
            const int k = m_firmAt[(size_t)s.place];
            if (k < 0 || !open(s.place, m_now)) { fail(s, SoulWhy::Shut); return; }
            SoulFirm& f = m_firms[(size_t)k];
            const float good = 0.30f + 0.25f * s.trait(PsyTrait::Honest) + 0.2f * s.trait(PsyTrait::Patient) + 0.2f * s.coat - 0.15f * s.sorrow;
            if ((int)f.staff.size() < f.seats && s.roll() < good) {
                const SoulTrade was = s.trade;
                hire(s, k, f.kind == SoulTradeOf::Office ? SoulTrade::Clerk : f.kind == SoulTradeOf::Works ? SoulTrade::Docker : f.kind == SoulTradeOf::Shop ? SoulTrade::ShopHand : f.kind == SoulTradeOf::Eatery ? SoulTrade::Waiter : SoulTrade::Barkeep);
                (void)was;
                remember(s, SoulWhat::Hired, 0.9f, 0.9f, f.boss, s.place);
                s.sorrow *= 0.3f;
                if (f.boss >= 0 && f.boss != s.id) bondBoth(s.id, f.boss, SoulKin::Boss, SoulKin::Staff, 0.2f, 0.2f);
                s.plan = SoulPlan(); s.plan.aim = SoulAim::SeekWork;     // that will do for today
                s.plan.add(SoulDo::Stay, s.place, 0.3f);
                stay(s, 0.3f);
                return;
            }
            s.sorrow = std::min(1.0f, s.sorrow + 0.03f);
            fail(s, SoulWhy::Refused);
            return;
        }
        if (!is(t.who) || at(t.who).place != s.place) { fail(s, SoulWhy::NotThere); return; }
        // Could you help me out until Friday?
        Soul& o = m_all[(size_t)t.who];
        SoulTie* his = tieOf(o, s.id);
        const float wish = 60.0f + (float)(int)(90.0f * s.roll());
        const float yes = his ? 0.6f * his->like + 0.6f * his->trust + 0.3f * o.trait(PsyTrait::Kind) - 0.01f * std::max(0.0f, his->owes) - (o.kind == PsyKind::Miser ? 0.5f : 0.0f) : -1.0f;
        if (!his || o.money < wish * 2.2f || yes < 0.45f + 0.3f * o.roll()) { if (his) his->like = std::max(-1.0f, his->like - 0.02f); if (SoulTie* k = tieOf(s, o.id)) k->like = std::max(-1.0f, k->like - 0.06f); fail(s, SoulWhy::Refused); return; }
        o.money -= wish; s.money += wish;
        his->owes += wish;
        bond(s, o.id, SoulKin::Friend, 0.3f, 0.4f, 0.4f).owes -= wish;
        remember(o, SoulWhat::Lent, -0.05f, 0.5f, s.id, -1, wish);
        remember(s, SoulWhat::Borrowed, 0.3f, 0.6f, o.id, -1, wish);
        stay(s, t.hours);
        return;
    }
    case SoulDo::Heal:
        if (s.money < 25.0f || !open(s.place, m_now)) { fail(s, s.money < 25.0f ? SoulWhy::Dear : SoulWhy::Shut); return; }
        s.money -= 25.0f; s.ill *= 0.4f;
        stay(s, t.hours);
        return;
    case SoulDo::Stay: case SoulDo::Pray: {
        const MindPlace k = m_ground.at(s.place).kind;
        if (mindDoor(k) && k != MindPlace::House && !open(s.place, m_now)) { fail(s, m_ground.at(s.place).open(hour()) ? SoulWhy::NoStaff : SoulWhy::Shut); return; }
        if (m_f.rain > 0.3f && (k == MindPlace::Bench || k == MindPlace::Sight) && s.plan.aim != SoulAim::Work) { fail(s, SoulWhy::Rain); return; }
        stay(s, t.hours);
        return;
    }
    default: next(); return;
    }
}

// The time is up.
void Souls::finish(Soul& s) {
    SoulStep& t = *s.plan.now();
    const float hours = (float)(m_now - s.since);
    switch (t.what) {
    case SoulDo::Eat: {
        s.of(SoulNeed::Food) = std::max(0.0f, s.of(SoulNeed::Food) - (m_ground.at(s.place).kind == MindPlace::Stall ? 0.7f : 0.92f));
        const int f = m_firmAt[(size_t)s.place];
        if (f >= 0 && m_firms[(size_t)f].kind == SoulTradeOf::Eatery) {
            const float good = m_firms[(size_t)f].name + 0.35f * (s.roll() - 0.5f);
            if (good > 0.75f) remember(s, SoulWhat::GoodMeal, 0.4f, 0.3f, kSoulNobody, s.place);
            else if (good < 0.28f) remember(s, SoulWhat::BadMeal, -0.4f, 0.35f, kSoulNobody, s.place);
            // What people say of a kitchen is what they have had there.
            m_firms[(size_t)f].name = clampf(m_firms[(size_t)f].name + 0.004f * (good - 0.5f), 0.05f, 0.95f);
        }
        mingle(s, hours);
        break;
    }
    case SoulDo::Work:
        clockOut(s, hours);
        s.of(SoulNeed::Company) = std::max(0.0f, s.of(SoulNeed::Company) - 0.03f * hours);
        mingle(s, 1.0f);
        if (t.hours <= 0.0f || s.plan.at + 1 >= s.plan.n) s.workDay = std::max<int16_t>(s.workDay, (int16_t)day());
        break;
    case SoulDo::Learn: s.of(SoulNeed::Company) = std::max(0.0f, s.of(SoulNeed::Company) - 0.05f * hours); s.of(SoulNeed::Food) = std::min(s.of(SoulNeed::Food), 0.4f); mingle(s, 1.0f); break;
    case SoulDo::Stay: case SoulDo::Pray: case SoulDo::Round: effect(s, s.plan.aim, hours); if (t.what != SoulDo::Round) mingle(s, hours); break;
    case SoulDo::Wait: waitFor(s); return;                    // moves on by itself
    case SoulDo::Collect: if (at(t.who).with != s.id) { fail(s, SoulWhy::NotThere); return; } break;
    default: break;
    }
    ++s.plan.at;
}

void Souls::fail(Soul& s, SoulWhy w) {
    SoulPlan& p = s.plan;
    s.why = w; s.lost = p.aim;
    ++counts.failed[(int)w]; ++counts.lost[(int)p.aim][(int)w];
    const int place = s.place;
    if (w == SoulWhy::Shut || w == SoulWhy::NoStaff || w == SoulWhy::Sold || w == SoulWhy::Dear || w == SoulWhy::Full) { s.tried[s.triedAt++ & 3] = place; }
    // It rankles, more the hotter one is.
    s.anger = std::min(1.0f, s.anger + 0.04f + 0.10f * s.trait(PsyTrait::Hot) * (1.0f - s.trait(PsyTrait::Patient)));
    if (w == SoulWhy::Shut || w == SoulWhy::NoStaff) remember(s, SoulWhat::Shut, -0.25f, 0.3f, kSoulNobody, place);
    if (w == SoulWhy::Sold) remember(s, SoulWhat::Sold, -0.2f, 0.25f, kSoulNobody, place);
    if (w == SoulWhy::Dear) remember(s, SoulWhat::Broke, -0.4f, 0.4f);
    if (w == SoulWhy::NotThere && is(p.who)) remember(s, SoulWhat::Missed, -0.3f, 0.35f, p.who, place);
    // Lunch is not worth losing the job for: back to the bench without it.
    if (p.aim == SoulAim::Work) {
        for (int i = p.at + 1; i < p.n; ++i) if (p.step[i].what == SoulDo::Go && m_ground.at(p.step[i].place).kind != MindPlace::Bench) { p.at = i; return; } else if (p.step[i].what == SoulDo::Work) { p.at = i; return; }
        p.at = p.n;
        return;
    }
    if (p.aim == SoulAim::SeekWork && p.at + 1 < p.n) { ++p.at; return; }          // the next door
    if (p.aim == SoulAim::Bring || p.aim == SoulAim::Fetch) letGo(s);
    ++p.way;
    ++counts.again;
    const float free = (float)std::min(12.0, nextDuty(s).leave - m_now);
    if (free > 0.1f && plan(s, free)) return;
    ++counts.dropped;
    const SoulAim a = p.aim;
    s.aimAt[(int)a] = std::max(s.aimAt[(int)a], (float)m_now - 0.25f * soulAimInfo(a).again);
    if (a == SoulAim::Borrow) s.aimAt[(int)a] = (float)m_now;             // one does not ask twice on the same day
    s.joy = std::max(0.0f, s.joy - 0.04f);
    s.plan = SoulPlan();
}

void Souls::step(Soul& s) {
    pass(s);
    if (s.with >= 0) return;
    if (s.going) {
        const SoulStep* now = s.plan.now();
        const bool round = now && now->what == SoulDo::Round;
        arrive(s);
        if (now) { if (round) finish(s); else ++s.plan.at; }
    } else if (s.plan.now()) {
        const bool learnt = s.plan.now()->what == SoulDo::Learn;
        finish(s);
        if (learnt && s.age < 12)
            for (int o : m_homes[(size_t)s.home].who) {
                const SoulStep* w = at(o).plan.now();
                if (o == s.id || at(o).going || at(o).place != s.place || !w || w->what != SoulDo::Collect || w->who != s.id) continue;
                s.with = o; s.plan = SoulPlan();
                schedule(s, 1e18);
                return;
            }
    }
    ++s.stamp;
    s.wake = -1e9;                                            // until somebody says when
    for (int i = 0; i < 24; ++i) {
        if (s.with >= 0 || s.wake > m_now) return;
        if (s.plan.done()) {
            if (s.plan.aim != SoulAim::None) { ++counts.kept[(int)s.plan.aim]; s.aimAt[(int)s.plan.aim] = (float)m_now; }
            // A small child does not go to school by itself, if there is somebody.
            decide(s);
            if (s.plan.aim == SoulAim::School && s.age < 10) {
                for (int o : m_homes[(size_t)s.home].who) {
                    Soul& g = m_all[(size_t)o];
                    if (g.age < 16 || g.place != s.place || g.with >= 0 || g.legs || g.ill > 8.0f) continue;
                    pass(g);
                    const float way = m_ground.way(s.place, s.school);
                    if (nextDuty(g).leave - m_now < 1.6 * way && g.trade != SoulTrade::Homemaker) continue;
                    begin(g, SoulAim::Bring, s.id);
                    if (g.plan.aim != SoulAim::Bring) continue;
                    ++g.stamp;
                    g.wake = -1e9;
                    start(g);                                 // which takes this one along
                    if (g.wake < m_now && g.with < 0) schedule(g, m_now + 0.01);
                    break;
                }
                if (s.with >= 0) return;
            }
            continue;
        }
        start(s);
    }
    schedule(s, m_now + 0.25);
}

float Souls::late(int soul) const {
    const Soul& s = at(soul);
    float a, b;
    if (s.firm < 0 || s.workDay >= day() || !shiftOn(s, day(), a, b)) return 0.0f;
    const float h = (float)((s.going ? s.t1 : m_now) - 24.0 * day());
    return h > a && h < b ? h - a : 0.0f;
}

void Souls::think(int soul) {
    if (!is(soul)) return;
    Soul& s = m_all[(size_t)soul];
    if (s.with >= 0 || s.going) return;
    // Up from whatever it is.
    if (s.atWork) clockOut(s, (float)(m_now - s.since));
    s.plan = SoulPlan();
    schedule(s, m_now + 0.01);
}

} // namespace pm
