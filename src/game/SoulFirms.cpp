// Whoever gives work, and those who have it: shifts, who turns up, what a thing costs, what
// is in the pay packet on Friday, and who is told not to come on Monday.
#include "FolkBody.h"
#include "Soul.h"
#include <algorithm>
#include <cmath>

namespace pm {
using folk::mix;
using folk::unit;

const char* soulGoodName(SoulGood g) {
    static const char* const k[] = { "groceries", "a meal", "a coffee", "a drink", "clothes", "medicine", "a present", "the paper", "things for the house", "flowers", "a haircut", "the washing", "a bet" };
    static_assert(sizeof k / sizeof *k == (size_t)kSoulGoods, "a name for each good");
    return g < SoulGood::Count ? k[(int)g] : "?";
}

namespace {
SoulTradeOf kindOf(MindPlace p) {
    switch (p) {
    case MindPlace::Works:  return SoulTradeOf::Works;
    case MindPlace::Shop:   return SoulTradeOf::Shop;
    case MindPlace::Eatery: return SoulTradeOf::Eatery;
    case MindPlace::Bar:    return SoulTradeOf::Bar;
    case MindPlace::School: return SoulTradeOf::School;
    case MindPlace::Hall:   return SoulTradeOf::Hall;
    case MindPlace::Church: return SoulTradeOf::Church;
    default:                return SoulTradeOf::Office;
    }
}
constexpr bool serves(SoulTradeOf k) { return k == SoulTradeOf::Shop || k == SoulTradeOf::Eatery || k == SoulTradeOf::Bar; }
struct Pay { float low, high; };
Pay payOf(SoulTrade t) {
    switch (t) {
    case SoulTrade::Manager:    return { 38.0f, 70.0f };
    case SoulTrade::Broker:     return { 36.0f, 80.0f };
    case SoulTrade::Clerk:      return { 20.0f, 34.0f };
    case SoulTrade::Nurse:      return { 30.0f, 44.0f };
    case SoulTrade::Teacher:    return { 28.0f, 42.0f };
    case SoulTrade::Librarian:  return { 22.0f, 32.0f };
    case SoulTrade::Shopkeeper: return { 21.0f, 34.0f };
    case SoulTrade::Barkeep:    return { 18.0f, 30.0f };
    case SoulTrade::Cook:       return { 17.0f, 27.0f };
    case SoulTrade::Builder: case SoulTrade::Docker: case SoulTrade::Mechanic: return { 23.0f, 38.0f };
    case SoulTrade::Preacher:   return { 17.0f, 24.0f };
    default:                    return { 15.5f, 22.0f };
    }
}
SoulTrade tradeIn(SoulTradeOf k, int already, uint32_t n) {
    const float u = unit(n, 1);
    switch (k) {
    case SoulTradeOf::Office: return already == 0 ? SoulTrade::Manager : u < 0.08f ? SoulTrade::Manager : u < 0.20f ? SoulTrade::Broker : u < 0.27f ? SoulTrade::Cleaner : u < 0.33f ? SoulTrade::Porter : u < 0.40f ? SoulTrade::Courier : SoulTrade::Clerk;
    case SoulTradeOf::Works:  return already == 0 ? SoulTrade::Manager : u < 0.36f ? SoulTrade::Docker : u < 0.62f ? SoulTrade::Builder : u < 0.84f ? SoulTrade::Mechanic : u < 0.92f ? SoulTrade::Watchman : SoulTrade::Artist;
    case SoulTradeOf::Shop:   return already == 0 ? SoulTrade::Shopkeeper : u < 0.88f ? SoulTrade::ShopHand : SoulTrade::Courier;
    case SoulTradeOf::Eatery: return already == 0 ? SoulTrade::Shopkeeper : already == 1 || u < 0.35f ? SoulTrade::Cook : SoulTrade::Waiter;
    case SoulTradeOf::Bar:    return already == 0 ? SoulTrade::Barkeep : u < 0.6f ? SoulTrade::Barkeep : SoulTrade::Waiter;
    case SoulTradeOf::School: return already > 0 && u < 0.12f ? SoulTrade::Cleaner : SoulTrade::Teacher;
    case SoulTradeOf::Hall:   return u < 0.40f ? SoulTrade::Librarian : u < 0.70f ? SoulTrade::Nurse : u < 0.85f ? SoulTrade::Porter : SoulTrade::Cleaner;
    default:                  return SoulTrade::Preacher;
    }
}
} // namespace

// ---- who there is to work for -----------------------------------------------------------------
void Souls::firms(uint32_t seed) {
    m_firms.clear();
    m_firmAt.assign((size_t)m_ground.size(), -1);
    for (MindPlace k : { MindPlace::Shop, MindPlace::Eatery, MindPlace::Bar, MindPlace::School, MindPlace::Church, MindPlace::Hall, MindPlace::Office, MindPlace::Works })
        for (int i : m_ground.kind(k)) {
            const uint32_t n = mix(seed, (uint32_t)i);
            SoulFirm f;
            f.place = i; f.kind = kindOf(k); f.shop = m_ground.at(i).shop;
            f.name = clampf(0.55f + 0.25f * (folk::both(n, 2) + folk::both(n, 3)), 0.05f, 0.95f);
            f.stock = 0.6f + 0.4f * unit(n, 4);
            const float u = unit(n, 5);
            switch (f.kind) {
            case SoulTradeOf::Office: f.seats = 4 + (int)(12.0f * u * u); break;
            case SoulTradeOf::Works:  f.seats = 3 + (int)(8.0f * u); break;
            case SoulTradeOf::Shop:   f.seats = 1 + (int)(2.99f * u); break;
            case SoulTradeOf::Eatery: f.seats = 3 + (int)(3.99f * u); break;
            case SoulTradeOf::Bar:    f.seats = 2 + (int)(2.99f * u); break;
            case SoulTradeOf::School: f.seats = 10 + (int)(9.0f * u); break;
            case SoulTradeOf::Hall:   f.seats = 4 + (int)(5.0f * u); break;
            default:                  f.seats = 1 + (int)(1.8f * u); break;
            }
            f.cash = 400.0f * (float)f.seats;
            m_firmAt[(size_t)i] = (int)m_firms.size();
            m_firms.push_back(std::move(f));
        }
}

void Souls::hire(Soul& s, int firm, SoulTrade t) {
    SoulFirm& f = m_firms[(size_t)firm];
    const Pay p = payOf(t);
    s.firm = firm; s.trade = t; s.wage = lerpf(p.low, p.high, 0.7f * unit(s.seed, 86) + 0.3f * clampf(((float)s.age - 20.0f) / 40.0f, 0.0f, 1.0f));
    s.lateDays = 0; s.workDay = -1; s.worked = 0.0f;
    s.shift = (uint8_t)(f.boss == kSoulNobody ? 0 : f.staff.size() % 3u);
    if (t == SoulTrade::Watchman) s.shift = 3;
    if (f.boss == kSoulNobody) f.boss = s.id;
    f.staff.push_back(s.id);
    f.own = false;
    ++counts.hired;
}

void Souls::fire(Soul& s, SoulWhat how) {
    if (s.firm < 0) return;
    if (s.atWork) clockOut(s, 0.0f);
    SoulFirm& f = m_firms[(size_t)s.firm];
    f.staff.erase(std::remove(f.staff.begin(), f.staff.end(), s.id), f.staff.end());
    const int boss = f.boss;
    if (f.boss == s.id) f.boss = f.staff.empty() ? kSoulNobody : f.staff.front();
    if (f.staff.empty()) f.own = true;                        // somebody from elsewhere takes it over
    s.firm = -1; s.trade = s.age >= 64 ? SoulTrade::Retired : SoulTrade::Jobless; s.wage = 0.0f;
    remember(s, how, -0.8f, 0.95f, boss != s.id ? boss : kSoulNobody, f.place);
    if (boss >= 0 && boss != s.id) if (SoulTie* t = tieOf(s, boss)) { t->like = std::max(-1.0f, t->like - 0.5f); t->kin = SoulKin::Former; }
    // The habits that hung on the job go with it.
    for (size_t i = 0; i < s.habits.size();) if (s.habits[i].aim == SoulAim::Coffee) s.habits.erase(s.habits.begin() + (long long)i); else ++i;
    ++counts.fired;
}

// Who does what. The shops come first: they are what everybody else wants to find open.
void Souls::trades(uint32_t seed) {
    for (const Soul& s : m_all) {
        if (!s.regular || s.id >= (int)m_known.size()) continue;
        const int p = m_known[(size_t)s.id].work, f = p >= 0 ? m_firmAt[(size_t)p] : -1;
        if (f >= 0 && soulWorks(m_known[(size_t)s.id].trade)) hire(m_all[(size_t)s.id], f, m_known[(size_t)s.id].trade);
    }
    std::vector<int> hands;
    for (Soul& s : m_all) {
        if (s.age < 18 || s.age >= 66 || s.regular) continue;
        const uint32_t n = mix(seed, (uint32_t)s.id);
        bool small = false;
        for (const SoulTie& t : s.ties) small |= t.kin == SoulKin::Child && at(t.who).age < 7;
        if (s.age < 25 && unit(n, 1) < 0.45f) { s.trade = SoulTrade::Student; continue; }
        if (small && s.woman && unit(n, 2) < 0.38f) { s.trade = SoulTrade::Homemaker; continue; }
        if (small && !s.woman && unit(n, 2) < 0.05f) { s.trade = SoulTrade::Homemaker; continue; }
        if (unit(n, 3) < 0.055f) continue;                    // out of work, and looking
        hands.push_back(s.id);
    }
    for (size_t i = hands.size(); i > 1; --i) std::swap(hands[i - 1], hands[mix(seed, 0x700u + (uint32_t)i) % i]);
    struct Share { MindPlace k; float part; };
    // Out of a hundred; whoever finds no room in the one tries the next.
    static const Share kShare[] = { { MindPlace::Shop, 0.24f }, { MindPlace::Eatery, 0.17f }, { MindPlace::Bar, 0.04f }, { MindPlace::School, 0.06f }, { MindPlace::Hall, 0.06f }, { MindPlace::Church, 0.01f }, { MindPlace::Works, 0.13f }, { MindPlace::Office, 0.29f } };
    for (int id : hands) {
        Soul& s = m_all[(size_t)id];
        const uint32_t n = mix(seed, 0x90000u + (uint32_t)id);
        const SoulSpot& h = m_ground.at(m_homes[(size_t)s.home].place);
        float u = unit(n, 1);
        int k = 0;
        for (; k < 7; ++k) { u -= kShare[k].part; if (u <= 0.0f) break; }
        int found = -1;
        for (int t = 0; t < 24 && found < 0; ++t) {
            SoulGround::Ask a;
            a.kind = kShare[(k + t / 3) % 8].k; a.from = h.at; a.n = mix(n, 10u + (uint32_t)t); a.pull = 1.2f;
            a.most = t % 3 == 0 ? 700.0f : t % 3 == 1 ? 1800.0f : 5000.0f;
            const int p = m_ground.pick(a), f = p >= 0 ? m_firmAt[(size_t)p] : -1;
            if (f >= 0 && (int)m_firms[(size_t)f].staff.size() < m_firms[(size_t)f].seats) found = f;
        }
        if (found >= 0) hire(s, found, tradeIn(m_firms[(size_t)found].kind, (int)m_firms[(size_t)found].staff.size(), mix(n, 40)));
    }
    for (SoulFirm& f : m_firms) if (f.staff.empty()) f.own = true;
    counts.hired = 0;
}

// ---- the hours ----------------------------------------------------------------------------------
// `to` past midnight is more than 24. The day is the one the shift begins on.
bool Souls::shiftOn(const Soul& s, int day_, float& from, float& to) const {
    if (s.firm < 0) return false;
    const SoulFirm& f = m_firms[(size_t)s.firm];
    const int w = ((day_ % 7) + 7) % 7;
    const SoulSpot& p = m_ground.at(f.place);
    if (s.shift == 3) { from = 21.5f; to = 30.0f; return (day_ + (int)(s.seed % 7u) + 7) % 7 < 5; }
    switch (f.kind) {
    case SoulTradeOf::Office:
        from = s.trade == SoulTrade::Cleaner ? 18.0f : s.shift == 0 ? 9.0f : s.shift == 1 ? 8.5f : 10.0f;
        to = s.trade == SoulTrade::Cleaner ? 24.5f : from + 8.3f + (s.trade == SoulTrade::Manager || s.trade == SoulTrade::Broker ? 0.8f : 0.0f);
        return w < 5;
    case SoulTradeOf::Works:
        from = s.shift == 2 ? 14.0f : s.shift == 1 ? 7.0f : 6.5f; to = from + 8.5f;
        return w < 5 || (w == 5 && s.seed % 4u == 0);
    case SoulTradeOf::School: from = s.trade == SoulTrade::Cleaner ? 14.5f : 7.7f; to = s.trade == SoulTrade::Cleaner ? 20.0f : 15.6f; return w < 5;
    case SoulTradeOf::Hall:   from = s.shift == 1 ? 12.0f : 8.6f; to = from + 8.0f; return (day_ + (int)(s.seed % 7u) + 7) % 7 < 5;
    case SoulTradeOf::Church: from = w == 6 ? 8.0f : 9.0f; to = w == 6 ? 13.5f : 12.0f; return w != 0;
    default: break;
    }
    // A shop, a kitchen, a bar: as long as it is open, and half an hour before. One alone shuts one day a week.
    const bool all = p.always();
    const float a = all ? 7.0f : p.from, len = all ? 24.0f : p.to > p.from ? p.to - p.from : p.to + 24.0f - p.from;
    const int many = (int)f.staff.size();
    if (many == 1) { from = a - 0.4f; to = a + (all ? 13.0f : std::min(len, 12.0f)); return w != (int)(mix(s.seed, 7) % 7u) || all; }
    const float part = std::min(len, std::max(len * 0.5f + 0.4f, 5.0f));
    if (all && many > 2) { from = a + 8.0f * (float)s.shift; to = from + 8.2f; }
    else if (s.shift % 2 == 0) { from = a - 0.4f; to = a + part; }
    else { from = a + len - part; to = a + len; }
    // Two days off, not the same for all; never both of those who open.
    return ((day_ + (int)s.shift * 2 + (int)(mix((uint32_t)s.firm, 9) % 7u) + 2 * (int)(s.seed % 2u) + 7) % 7) < (many == 2 ? 6 : 5);
}

double Souls::shiftNext(const Soul& s, double from) const {
    const int d0 = (int)soulDayOf(from);
    for (int d = d0; d < d0 + 5; ++d) {
        float a, b;
        if (!shiftOn(s, d, a, b)) continue;
        const double t = 24.0 * d + a;
        if (t >= from) return t;
    }
    return 1e18;
}

void Souls::clockIn(Soul& s, double due) {
    SoulFirm& f = m_firms[(size_t)s.firm];
    if (!s.atWork) { ++f.in; s.atWork = true; }
    const float late = (float)(m_now - due);
    if (f.shutDay == day() && serves(f.kind) && s.id == f.boss) f.shutDay = -1;
    s.workDay = (int16_t)soulDayOf(due);
    if (late < 0.30f || f.boss == s.id) { if (s.lateDays > 0 && s.roll() < 0.3f) --s.lateDays; return; }
    ++s.lateDays; ++counts.late;
    remember(s, SoulWhat::Late, -0.3f - 0.05f * (float)std::min<int>(s.lateDays, 6), 0.4f, f.boss, f.place, late);
    // The boss has seen it too, and what he makes of it depends on him.
    if (f.boss >= 0) {
        Soul& b = m_all[(size_t)f.boss];
        SoulTie& t = bond(b, s.id, SoulKin::Staff, 0.1f, 0.4f, 0.3f);
        t.like = std::max(-1.0f, t.like - 0.05f * (1.3f - b.trait(PsyTrait::Patient)));
        if (s.lateDays >= 2 && b.roll() < 0.35f + 0.5f * b.trait(PsyTrait::Hot)) { remember(s, SoulWhat::Scolded, -0.5f, 0.6f, b.id, f.place); s.anger = std::min(1.0f, s.anger + 0.2f); if (SoulTie* o = tieOf(s, b.id)) o->like = std::max(-1.0f, o->like - 0.08f); }
        if (s.lateDays >= 2 + (int)(4.0f * b.trait(PsyTrait::Patient)) && t.like < 0.25f) fire(s, SoulWhat::Fired);
    }
}

void Souls::clockOut(Soul& s, float hours) {
    if (!s.atWork) return;
    s.atWork = false;
    s.worked += hours;
    if (s.firm >= 0) m_firms[(size_t)s.firm].in = std::max(0, m_firms[(size_t)s.firm].in - 1);
}

// ---- what a thing costs ---------------------------------------------------------------------------
float Souls::price(const SoulFirm& f, SoulGood g) const {
    static const float kBase[kSoulGoods] = { 31.0f, 14.0f, 3.5f, 8.0f, 64.0f, 17.0f, 38.0f, 2.0f, 34.0f, 19.0f, 24.0f, 9.0f, 10.0f };
    return kBase[(int)g] * (0.72f + 0.56f * unit(mix((uint32_t)f.place, 3), 1)) * (0.85f + 0.3f * f.name);
}

// ---- midnight, and Friday ----------------------------------------------------------------------------
void Souls::firmsDay() {
    for (SoulFirm& f : m_firms) {
        f.cash += f.taken * 0.45f;                            // what is left when the goods are paid for
        f.taken = 0.0f;
        // The van comes in the night; not to those who have not paid the last one.
        if (serves(f.kind)) f.stock = std::min(1.0f, f.stock + (f.cash > -500.0f ? 0.55f + 0.4f * roll() : 0.15f));
        if (f.shutDay == day() - 1) ++counts.shutDays;
    }
}

void Souls::firmsWeek() {
    for (size_t i = 0; i < m_firms.size(); ++i) {
        SoulFirm& f = m_firms[i];
        if (f.own) continue;
        float bill = 0.0f;
        for (int id : f.staff) {
            Soul& s = m_all[(size_t)id];
            const float gross = s.worked * s.wage, net = gross * 0.76f;
            bill += gross;
            if (net > 1.0f) { s.money += net; remember(s, SoulWhat::Paid, 0.25f, 0.2f, kSoulNobody, f.place, net); }
            s.worked = 0.0f;
        }
        // Most of a shop's customers are people nobody here knows by name; an office lives on something else altogether.
        const float luck = 0.86f + 0.34f * roll();
        f.cash += bill * luck * (serves(f.kind) ? 0.80f + 0.40f * f.name : 1.0f) - bill;
        f.cash = clampf(f.cash, -4000.0f, 60000.0f);
        f.brokeWeeks = f.cash < 0.0f ? f.brokeWeeks + 1 : 0;
        // The last to come is the first to go; and one who does well gets more.
        if (f.brokeWeeks >= 3 && f.staff.size() > 1) { fire(m_all[(size_t)f.staff.back()], SoulWhat::Fired); f.brokeWeeks = 0; f.cash += 600.0f; }
        else if (f.boss >= 0 && f.cash > 900.0f * (float)f.seats && !f.staff.empty() && roll() < 0.08f) {
            Soul& s = m_all[(size_t)f.staff[(size_t)(roll() * 0.999f * (float)f.staff.size())]];
            if (s.id != f.boss && s.lateDays < 2) { s.wage *= 1.06f; remember(s, SoulWhat::Raise, 0.7f, 0.8f, f.boss, f.place, s.wage); if (SoulTie* t = tieOf(s, f.boss)) t->like = std::min(1.0f, t->like + 0.2f); }
        }
    }
}

} // namespace pm
