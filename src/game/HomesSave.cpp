// What is kept: a line to a fact, the name of the fact first. Any line may be missing
// or spoiled; the rest is still good. Money and days are held inside what play can reach.
#include <algorithm>
#include <cmath>
#include <sstream>
#include "Homes.h"

namespace pm {
namespace {
constexpr int kVersion = 1, kMostItems = 400, kMostDay = 1000000;
int held(long long v, long long lo, long long hi) { return (int)std::min(std::max(v, lo), hi); }
}

std::string Homes::save() const {
    std::ostringstream o;
    o << "homes " << kVersion << '\n';
    o << "day " << m_day << ' ' << (int)std::lround(m_hour * 100) << '\n';
    o << "had " << m_awards << ' ' << m_clothes << '\n';
    o << "rest " << (int)std::lround(m_fresh * 1000) << ' ' << (int)std::lround(m_freshFor * 100) << ' ' << (int)std::lround(m_full * 100) << '\n';
    o << "door " << m_luck << ' ' << (int)std::lround(m_knock * 100) << ' ' << m_last << ' ' << (m_owedPie ? 1 : 0) << ' ' << (m_quiet ? 1 : 0) << '\n';
    for (int k = 0; k < kHomes; ++k) {
        const HomeState& h = m_home[k];
        if (h.hold == HomeHold::None) continue;
        o << "home " << k << ' ' << (int)h.hold << ' ' << h.due << ' ' << h.owed << ' ' << h.late << ' ' << h.deposit << ' ' << h.stash << ' ' << (h.standing ? 1 : 0) << '\n';
    }
    for (const HomeItem& i : m_items) o << "thing " << i.thing << ' ' << i.look << ' ' << (int)i.home << ' ' << i.slot << '\n';
    return o.str();
}

bool Homes::load(const std::string& text) {
    std::istringstream all(text);
    std::string line, word;
    int version = 0;
    if (!std::getline(all, line)) return false;
    { std::istringstream in(line); if (!(in >> word >> version) || word != "homes" || version < 1 || version > kVersion) return false; }

    Homes n;
    struct Wanted { int thing, look, home, slot; };
    std::vector<Wanted> things;
    while (std::getline(all, line)) {
        std::istringstream in(line);
        if (!(in >> word)) continue;
        long long v[8] = {};
        int count = 0;
        while (count < 8 && in >> v[count]) ++count;
        if (word == "day" && count >= 2) { n.m_day = held(v[0], 0, kMostDay); n.m_hour = v[1] < 0 ? -1.0f : (float)held(v[1], 0, 2399) * .01f; }
        else if (word == "had" && count >= 2) { n.m_awards = (unsigned)v[0] & ((1u << (int)HomeAward::Count) - 1u); n.m_clothes = (unsigned)v[1] & 0xfffu; }
        else if (word == "rest" && count >= 3) {
            n.m_fresh = (float)held(v[0], 0, 1000) * .001f;
            n.m_freshFor = (float)held(v[1], 0, 4000) * .01f;
            n.m_full = (float)held(v[2], 0, 1000) * .01f;
        } else if (word == "door" && count >= 5) {
            n.m_luck = (uint32_t)v[0];
            n.m_knock = (float)held(v[1], 0, 2400) * .01f;
            n.m_last = held(v[2], -1, 99);
            n.m_owedPie = v[3] == 1; n.m_quiet = v[4] == 1;
        } else if (word == "home" && count >= 8 && v[0] >= 0 && v[0] < kHomes && (v[1] == 1 || v[1] == 2)) {
            const HomeTerms& t = homeTerms((HomeKind)v[0]);
            HomeState& h = n.m_home[v[0]];
            h.hold = (HomeHold)v[1];
            h.due = held(v[2], 0, kMostDay + kHomeWeek);
            h.owed = held(v[3], 0, t.price / 2);
            h.late = held(v[4], 0, h.hold == HomeHold::Rented ? 1 : 1000);
            h.deposit = h.hold == HomeHold::Rented ? held(v[5], 0, t.rent) : 0;
            h.stash = held(v[6], 0, 20000);
            h.standing = v[7] != 0;
        } else if (word == "thing" && count >= 4 && things.size() < (size_t)kMostItems)
            things.push_back({ held(v[0], -1, 1 << 20), held(v[1], 0, 99), held(v[2], 0, kHomes - 1), held(v[3], -1, 1 << 20) });
    }
    // A day no bill is waiting for, or one a year off, is a bill for next week.
    for (HomeState& h : n.m_home) if (h.hold != HomeHold::None && (h.due <= n.m_day - 1 || h.due > n.m_day + kHomeWeek)) h.due = n.m_day + kHomeWeek;
    // Every piece is asked whether it may stand there; if not it is in a box.
    HomesFeed nowhere;
    nowhere.feet = Vec3(0, -1000, 0);
    for (const Wanted& w : things) {
        if (!homeThingValid(w.thing)) continue;
        const HomeThing& t = homeThing(w.thing);
        HomeItem it;
        it.thing = w.thing;
        it.look = std::min(w.look, t.looks() - 1);
        it.home = (HomeKind)w.home;
        if (t.award != HomeAward::None) {                    // there is one of each
            bool twice = false;
            for (const HomeItem& q : n.m_items) twice = twice || q.thing == w.thing;
            if (twice) continue;
            n.m_awards |= 1u << (int)t.award;
        }
        if (w.slot >= 0 && n.at(it.home, w.slot) < 0 && n.fits(w.thing, it.home, w.slot, nowhere) == HomeWhy::Fine) {
            it.slot = w.slot;
            for (const HomeItem& q : n.m_items) if (q.slot >= 0 && homeClash({ it.home, it.slot, it.thing, 0 }, { q.home, q.slot, q.thing, 0 })) { it.slot = -1; break; }
        }
        if (it.slot < 0 && n.boxed() >= kHomeBoxes + 60) continue;
        n.m_items.push_back(it);
    }
    // A trophy whose line was lost is given again.
    for (int i = 0; i < homeThings(); ++i) {
        const HomeAward a = homeThing(i).award;
        if (a == HomeAward::None) continue;
        bool have = false;
        for (const HomeItem& q : n.m_items) have = have || q.thing == i;
        if (!have) n.m_awards &= ~(1u << (int)a);
    }
    *this = n;
    return true;
}

} // namespace pm
