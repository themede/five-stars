// How one gets what one wants. Every aim has a few ways, the best first: a loaf from the
// baker one always goes to, from another one, from the corner shop, and in the end a slice
// of toast at a friend's. A way is a short list of steps; when one of them comes to
// nothing the next way is tried, and when there are no more, that is that for today.
#include "FolkBody.h"
#include "Soul.h"
#include <algorithm>
#include <cmath>

namespace pm {
using folk::mix;
using folk::unit;

const char* soulDoName(SoulDo d) {
    static const char* const k[] = { "nothing", "goes", "stays", "sleeps", "eats", "buys", "works", "learns", "waits", "talks", "collects", "leaves", "pays", "asks", "is seen to", "goes round", "prays" };
    static_assert(sizeof k / sizeof *k == (size_t)SoulDo::Count, "a name for each thing done");
    return d < SoulDo::Count ? k[(int)d] : "?";
}

// The same person from the same door on the same errand finds the same place, unless it is one
// of those that were no good just now.
int Souls::seek(const Soul& s, MindPlace k, int from, float most, int shop) const {
    SoulGround::Ask a;
    a.kind = k; a.shop = shop; a.from = m_ground.at(from).at; a.most = most;
    a.hour = hour(); a.stays = 0.1f;
    a.n = mix(s.seed, 0x3000u + (uint32_t)((int)k * 32 + shop + 1));
    a.not_ = s.tried; a.nots = 4;
    a.piece = m_ground.at(from).piece;
    int best = m_ground.pick(a);
    if (!lore || best < 0) return best;
    // Not where they say one gets poisoned; rather where a friend has eaten well.
    float bad = lore->shuns(s.id, best);
    for (int t = 0; t < 2 && bad > 0.25f; ++t) {
        a.n = mix(a.n, 0x77u + (uint32_t)t);
        const int o = m_ground.pick(a);
        const float b = o < 0 ? 9.0f : lore->shuns(s.id, o);
        if (b < bad) { bad = b; best = o; }
    }
    return bad > 0.9f ? -1 : best;
}

bool Souls::plan(Soul& s, float free) {
    SoulPlan& p = s.plan;
    p.n = p.at = 0;
    const int home = m_homes[(size_t)s.home].place, here = s.place >= 0 ? s.place : home;
    const int firm = s.firm >= 0 ? m_firms[(size_t)s.firm].place : -1;
    const float h = hour();
    const bool wet = m_f.rain > 0.25f, dark = h < 6.0f || h > 20.5f;
    auto go = [&](int place) { if (place < 0) return false; if (place != here || p.n > 0) p.add(SoulDo::Go, place, 0.0f); return true; };
    // Long enough for the way there and back to be worth it?
    auto far_ = [&](int place, float stay_) { return m_ground.way(here, place) + stay_ > free; };
    // An errand to a shop of one sort or another.
    auto errand = [&](SoulGood g, const int* shops, int many, float hours) {
        if (p.way >= many + 1) return false;
        const int k = std::min(p.way, many - 1);
        const int place = p.way == 0 && p.place >= 0 ? p.place : seek(s, MindPlace::Shop, here, p.way < many ? 900.0f : 2600.0f, shops[k]);
        if (place < 0 || far_(place, hours)) return false;
        // One knows roughly what is in the purse and what it will cost.
        const int f = m_firmAt[(size_t)place];
        if (f >= 0 && s.money < 0.95f * price(m_firms[(size_t)f], g)) return false;
        go(place);
        p.add(SoulDo::Buy, place, hours, kSoulNobody, (int)g);
        return true;
    };
    switch (p.aim) {
    case SoulAim::Sleep:
        if (p.way > 0) return false;
        go(home);
        p.add(SoulDo::Sleep, home, 0.0f);
        return true;
    case SoulAim::Rest:
        if (p.way > 0) return false;
        go(home);
        p.add(SoulDo::Stay, home, clampf(0.6f + 1.8f * s.roll(), 0.2f, std::max(0.2f, free)));
        return true;
    case SoulAim::Hide:
        if (p.way > 0) return false;
        go(home);
        p.add(SoulDo::Stay, home, clampf(2.0f + 6.0f * s.fear, 0.5f, std::max(0.5f, free)));
        return true;
    case SoulAim::Eat: {
        const SoulHome& m = m_homes[(size_t)s.home];
        const bool athome = here == home;
        // A child eats at home, and so does everybody in the middle of the night: there is always bread.
        if (p.way == 0 && p.place < 0 && (s.child() || (athome && (hour() > 22.5f || hour() < 5.5f)))) {
            if (!athome) go(home);
            p.add(SoulDo::Eat, home, 0.35f + 0.3f * s.roll());
            return true;
        }
        // Whoever has time and money likes to be cooked for; whoever has not looks into the larder.
        const bool out = !athome || p.place >= 0 || (s.money > 45.0f && s.roll() < 0.10f + 0.25f * s.of(SoulNeed::Fun));
        int w = p.way;
        if (!out) {
            if (w == 0) { if (m.larder < 1.0f) { p.way = 1; w = 1; } else { p.add(SoulDo::Eat, home, 0.35f + 0.3f * s.roll()); return true; } }
            --w;
        }
        if (w == 0 || w == 1) {
            const int place = w == 0 && p.place >= 0 ? p.place : seek(s, MindPlace::Eatery, here, w == 0 ? 600.0f : 1200.0f);
            const int f = place >= 0 ? m_firmAt[(size_t)place] : -1;
            if (f >= 0 && s.money > 1.3f * price(m_firms[(size_t)f], SoulGood::Meal) && !far_(place, 0.5f)) { go(place); p.add(SoulDo::Eat, place, std::min(0.5f + 0.5f * s.roll(), std::max(0.3f, free * 0.6f))); return true; }
            w = 2; p.way = std::max(p.way, 2);
        }
        if (w == 2) {
            const int place = seek(s, MindPlace::Stall, here, 700.0f);
            if (place >= 0 && s.money > 6.5f && !far_(place, 0.2f)) { go(place); p.add(SoulDo::Eat, place, 0.2f); return true; }
            ++w; ++p.way;
        }
        if (w == 3 && !athome && m.larder >= 1.0f && !far_(home, 0.4f)) { go(home); p.add(SoulDo::Eat, home, 0.4f); return true; }
        if (w <= 4 && p.way < 5) {
            // At somebody's who would not mind.
            p.way = 5;
            for (const SoulTie& t : s.ties)
                if (is(t.who) && t.like > 0.35f && t.sore < 0.2f && at(t.who).home != s.home) {
                    // Is anybody in, and is there a pot on?
                    const SoulHome& theirs = m_homes[(size_t)at(t.who).home];
                    const int place = theirs.place;
                    if (at(t.who).place == place && theirs.larder >= 3.0f && !far_(place, 0.5f)) { go(place); p.add(SoulDo::Eat, place, 0.5f, t.who); return true; }
                }
        }
        return false;
    }
    case SoulAim::Work: {
        if (p.way > 0 || firm < 0) return false;
        float a = 0.0f, b = 0.0f;
        int d = day();
        double from, to;
        // The shift that is on, or the next one; after midnight that may be yesterday's.
        for (int k = -1;; ++k) { if (k > 1) return false; if (!shiftOn(s, d + k, a, b)) continue; from = 24.0 * (d + k) + a; to = 24.0 * (d + k) + b; if (to > m_now + 0.4) break; }
        if (from > m_now + 3.0) return false;
        go(firm);
        const float left = (float)(to - std::max(from, m_now));
        const SoulFirm& f = m_firms[(size_t)s.firm];
        const bool lunch = left > 6.5f && f.staff.size() > 1;
        if (!lunch) { p.add(SoulDo::Work, firm, (float)(to - from)); return true; }
        const float first = left * (0.42f + 0.12f * s.roll());
        p.add(SoulDo::Work, firm, first);
        const float u = s.roll();
        int place = -1;
        if (u < 0.42f && s.money > 25.0f) place = seek(s, MindPlace::Eatery, firm, 450.0f);
        if (place < 0 && u < 0.72f) place = seek(s, MindPlace::Stall, firm, 450.0f);
        if (place < 0 && !wet) place = seek(s, MindPlace::Bench, firm, 450.0f);
        if (place >= 0) {
            p.add(SoulDo::Go, place, 0.0f); p.add(SoulDo::Eat, place, m_ground.at(place).kind == MindPlace::Eatery ? 0.55f : 0.25f);
            const int seat = m_ground.at(place).kind == MindPlace::Stall && !wet && s.roll() < 0.5f ? seek(s, MindPlace::Bench, place, 250.0f) : -1;
            if (seat >= 0) { p.add(SoulDo::Go, seat, 0.0f); p.add(SoulDo::Stay, seat, 0.35f); }
            p.add(SoulDo::Go, firm, 0.0f);
        } else p.add(SoulDo::Eat, firm, 0.4f);
        p.add(SoulDo::Work, firm, 0.0f);                      // until it is over
        return true;
    }
    case SoulAim::School:
        if (p.way > 0 || s.school < 0) return false;
        go(s.school);
        p.add(SoulDo::Learn, s.school, 0.0f);
        return true;
    case SoulAim::Study: {
        const int place = p.way == 0 ? (p.place >= 0 ? p.place : s.school) : p.way == 1 ? seek(s, MindPlace::Eatery, here, 700.0f) : -1;
        if (place < 0) return false;
        const float left = m_ground.at(place).left(h);
        if (left < 0.6f || far_(place, 0.8f)) { if (p.way == 0) { p.way = 1; return plan(s, free); } return false; }
        go(place);
        if (p.way == 1) p.add(SoulDo::Buy, place, 0.1f, kSoulNobody, (int)SoulGood::Coffee);
        p.add(SoulDo::Stay, place, std::min({ 1.0f + 1.8f * s.roll(), left, free }));
        return true;
    }
    case SoulAim::Groceries: { static const int k[] = { (int)ShopKind::Deli, (int)ShopKind::Bakery, (int)ShopKind::Deli }; return errand(SoulGood::Food, k, 3, 0.35f); }
    case SoulAim::Clothes:   { static const int k[] = { (int)ShopKind::Clothes, (int)ShopKind::Shoes, (int)ShopKind::Surplus }; return s.money > 70.0f && errand(SoulGood::Clothes, k, 3, 0.6f); }
    case SoulAim::Errand:    { static const int k[] = { (int)ShopKind::Hardware, (int)ShopKind::Electronics, (int)ShopKind::Books }; return errand(SoulGood::Household, k, 3, 0.35f); }
    case SoulAim::Medicine:  { static const int k[] = { (int)ShopKind::Pharmacy, (int)ShopKind::Pharmacy }; return errand(SoulGood::Medicine, k, 2, 0.25f); }
    case SoulAim::Trim:      { static const int k[] = { (int)ShopKind::Barber }; return errand(SoulGood::Trim, k, 1, 0.6f); }
    case SoulAim::Wash:
        // Every other flat has a machine of its own.
        if (p.way == 0 && unit((uint32_t)home, 97) < 0.5f) { go(home); p.add(SoulDo::Stay, home, 0.7f); return true; }
        { static const int k[] = { (int)ShopKind::Laundry }; return errand(SoulGood::Wash, k, 1, 0.8f); }
    case SoulAim::Coffee: {
        const int place = p.way == 0 && p.place >= 0 ? p.place : seek(s, p.way % 2 ? MindPlace::Eatery : MindPlace::Stall, here, p.way < 2 ? 450.0f : 900.0f);
        if (p.way > 2 || place < 0 || s.money < 5.0f || far_(place, 0.12f)) return false;
        go(place);
        p.add(SoulDo::Buy, place, 0.12f, kSoulNobody, (int)SoulGood::Coffee);
        return true;
    }
    case SoulAim::Paper: {
        const int place = p.way == 0 && p.place >= 0 ? p.place : seek(s, MindPlace::Stall, here, 600.0f, 1);
        if (p.way > 1 || place < 0 || far_(place, 0.08f)) return false;
        go(place);
        p.add(SoulDo::Buy, place, 0.08f, kSoulNobody, (int)SoulGood::Paper);
        return true;
    }
    case SoulAim::Drink: {
        const int place = p.way == 0 && p.place >= 0 ? p.place : seek(s, MindPlace::Bar, here, p.way < 2 ? 800.0f : 1800.0f);
        if (p.way > 2 || place < 0 || s.money < 14.0f || far_(place, 0.7f)) return false;
        go(place);
        p.add(SoulDo::Buy, place, 0.1f, kSoulNobody, (int)SoulGood::Drink);
        const float stay_ = std::min({ 0.6f + 1.8f * s.roll(), free, m_ground.at(place).left(h) });
        p.add(SoulDo::Stay, place, stay_ * 0.5f);
        if (stay_ > 1.2f && s.money > 30.0f) p.add(SoulDo::Buy, place, 0.1f, kSoulNobody, (int)SoulGood::Drink);
        p.add(SoulDo::Stay, place, stay_ * 0.5f);
        return true;
    }
    case SoulAim::Walk:
        if (p.way > 0 || wet || free < 0.4f) return false;
        p.add(SoulDo::Round, here, std::min(0.4f + 0.8f * s.roll(), free));
        return true;
    case SoulAim::Dog:
        if (p.way > 0) return false;
        go(home);
        p.add(SoulDo::Round, home, std::min(wet ? 0.18f : 0.3f + 0.35f * s.roll(), std::max(free, 0.15f)));
        return true;
    case SoulAim::Bench: case SoulAim::Play: {
        const int place = p.way == 0 && p.place >= 0 ? p.place : seek(s, MindPlace::Bench, here, p.way < 2 ? 700.0f : 1500.0f);
        if (p.way > 2 || place < 0 || wet || far_(place, 0.4f)) return false;
        go(place);
        p.add(SoulDo::Stay, place, std::min(p.aim == SoulAim::Play ? 1.5f + 1.5f * s.roll() : 0.4f + 0.9f * s.roll(), free));
        return true;
    }
    case SoulAim::Windows: {
        if (p.way > 0 || dark) return false;
        int at_ = here;
        const int many = 1 + (int)(2.9f * s.roll());
        for (int i = 0; i < many; ++i) {
            const int place = seek(s, i % 2 ? MindPlace::Shop : MindPlace::Window, at_, 420.0f);
            if (place < 0) break;
            go(place); p.add(SoulDo::Stay, place, 0.08f + 0.12f * s.roll());
            s.tried[s.triedAt++ & 3] = place;                 // not the same one twice
            at_ = place;
        }
        return p.n > 0;
    }
    case SoulAim::See: {
        const int place = seek(s, (p.way + s.id + day()) % 2 ? MindPlace::Hall : MindPlace::Sight, here, 2500.0f);
        if (p.way > 1 || place < 0 || far_(place, 0.6f)) return false;
        if (wet && m_ground.at(place).kind == MindPlace::Sight) { if (p.way == 0) { p.way = 1; return plan(s, free); } return false; }
        go(place);
        p.add(SoulDo::Stay, place, std::min({ 0.4f + 1.4f * s.roll(), free, m_ground.at(place).left(h) }));
        return true;
    }
    case SoulAim::Church: {
        const int place = p.place >= 0 ? p.place : seek(s, MindPlace::Church, home, 2500.0f);
        if (p.way > 0 || place < 0 || far_(place, 0.4f)) return false;
        go(place);
        p.add(SoulDo::Pray, place, std::min(p.place >= 0 ? 1.2f : 0.4f, std::max(free, 0.3f)));
        return true;
    }
    case SoulAim::Sport: {
        const int place = p.way == 0 && p.place >= 0 ? p.place : p.way <= 1 ? seek(s, MindPlace::Shop, here, 1200.0f, (int)ShopKind::Gym) : -1;
        if (place >= 0 && !far_(place, 0.8f) && m_ground.at(place).left(h) > 0.8f) { go(place); p.add(SoulDo::Stay, place, std::min(0.8f + 0.6f * s.roll(), free)); return true; }
        if (wet || p.way > 2) return false;
        p.way = 3;                                            // then a run
        p.add(SoulDo::Round, here, std::min(0.5f + 0.5f * s.roll(), std::max(free, 0.3f)));
        return true;
    }
    case SoulAim::Smoke: {
        const int place = seek(s, MindPlace::Nook, here, 60.0f);
        if (p.way > 0 || place < 0) return false;
        go(place);
        p.add(SoulDo::Stay, place, 0.12f);
        return true;
    }
    case SoulAim::Visit: case SoulAim::MakeUp: {
        if (p.way > 0 || !is(p.who)) return false;
        const Soul& o = at(p.who);
        const int place = o.with == s.id ? -1 : m_homes[(size_t)o.home].place;
        if (place < 0 || far_(place, 0.6f)) return false;
        // Not with empty hands, if there is something to be made good.
        if (p.aim == SoulAim::MakeUp && s.money > 40.0f && s.roll() < 0.4f) {
            const int shop = seek(s, MindPlace::Shop, here, 700.0f, (int)ShopKind::Flowers);
            if (shop >= 0) { go(shop); p.add(SoulDo::Buy, shop, 0.15f, kSoulNobody, (int)SoulGood::Flowers); }
        }
        go(place);
        p.add(SoulDo::Talk, place, 0.0f, p.who);
        p.add(SoulDo::Stay, place, std::min(0.6f + 1.3f * s.roll(), std::max(free * 0.7f, 0.3f)));
        return true;
    }
    case SoulAim::Meet: {
        // A date there is already.
        if (p.date < 0 || p.way > 0) return false;
        const SoulDate& d = m_dates[(size_t)p.date];
        go(d.place);
        p.add(SoulDo::Wait, d.place, 0.0f, kSoulNobody, p.date);
        return true;
    }
    case SoulAim::Present: {
        static const int k[] = { (int)ShopKind::Books, (int)ShopKind::Records, (int)ShopKind::Flowers, (int)ShopKind::Clothes };
        if (!is(p.who) || !errand(SoulGood::Present, k, 4, 0.35f)) return false;
        const int place = m_homes[(size_t)at(p.who).home].place;
        go(place);
        p.add(SoulDo::Talk, place, 0.0f, p.who, 1);
        p.add(SoulDo::Stay, place, 0.8f);
        return true;
    }
    case SoulAim::Bring: case SoulAim::Fetch: {
        if (p.way > 0 || !is(p.who) || at(p.who).school < 0) return false;
        const int place = at(p.who).school;
        if (p.aim == SoulAim::Fetch) { go(place); p.add(SoulDo::Collect, place, 0.0f, p.who); if (!wet && s.roll() < 0.35f) { const int b = seek(s, MindPlace::Bench, place, 500.0f); if (b >= 0) { p.add(SoulDo::Go, b, 0.0f); p.add(SoulDo::Stay, b, 0.6f); } } p.add(SoulDo::Go, home, 0.0f); return true; }
        go(place);
        p.add(SoulDo::Leave, place, 0.0f, p.who);
        return true;
    }
    case SoulAim::Doctor: {
        const int place = seek(s, p.way == 0 ? MindPlace::Hall : MindPlace::Shop, here, 3000.0f, p.way == 0 ? -1 : (int)ShopKind::Pharmacy);
        if (p.way > 1 || place < 0) return false;
        go(place);
        p.add(SoulDo::Heal, place, 0.8f);
        return true;
    }
    case SoulAim::SeekWork: {
        // From door to door, three of them, where there is a sign in the window.
        if (p.way > 0) return false;
        static const MindPlace k[] = { MindPlace::Shop, MindPlace::Eatery, MindPlace::Office, MindPlace::Works, MindPlace::Bar };
        int at_ = here;
        for (int i = 0; i < 3; ++i) {
            int found = -1;
            for (int t = 0; t < 5 && found < 0; ++t) {
                const int place = seek(s, k[(int)(4.99f * s.roll())], at_, 1500.0f);
                if (place < 0) continue;
                const int f = m_firmAt[(size_t)place];
                if (f >= 0 && (int)m_firms[(size_t)f].staff.size() < m_firms[(size_t)f].seats) found = place; else s.tried[s.triedAt++ & 3] = place;
            }
            if (found < 0) continue;
            go(found); p.add(SoulDo::Ask, found, 0.2f, kSoulNobody, 1);
            s.tried[s.triedAt++ & 3] = found;
            at_ = found;
        }
        return p.n > 0;
    }
    case SoulAim::Borrow: case SoulAim::Repay: {
        if (p.way > 1 || !is(p.who)) return false;
        const Soul& o = at(p.who);
        // One rings first: at home, or where they work.
        const int place = o.place < 0 ? -1 : o.place == m_homes[(size_t)o.home].place || o.atWork ? o.place : -1;
        if (place < 0 || far_(place, 0.2f)) return false;
        go(place);
        p.add(p.aim == SoulAim::Borrow ? SoulDo::Ask : SoulDo::Pay, place, 0.2f, p.who, 2);
        return true;
    }
    case SoulAim::Rent:
        if (p.way > 0) return false;
        go(home);
        p.add(SoulDo::Pay, home, 0.05f);
        return true;
    case SoulAim::Tell: {
        // To somebody who ought to know, wherever they are likely to be.
        if (p.way > 1 || !is(p.who)) return false;
        const Soul& o = at(p.who);
        const int place = p.way == 0 && o.place >= 0 ? o.place : m_homes[(size_t)o.home].place;
        if (place < 0 || far_(place, 0.2f)) return false;
        go(place);
        p.add(SoulDo::Talk, place, 0.0f, p.who);
        return true;
    }
    case SoulAim::Gather: {
        if (p.way > 0 || p.place < 0 || far_(p.place, 0.4f)) return false;
        go(p.place);
        p.add(SoulDo::Stay, p.place, std::min(0.5f + 0.8f * s.roll(), free));
        return true;
    }
    default: return false;
    }
}

} // namespace pm
