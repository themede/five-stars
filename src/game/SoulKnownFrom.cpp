#include "SoulKnownFrom.h"
#include <algorithm>
#include "MindsRegulars.h"

namespace pm {
namespace {
SoulTrade tradeOf(MindLife l) {
    switch (l) {
    case MindLife::Desk: case MindLife::Late: return SoulTrade::Clerk;
    case MindLife::Shop:    return SoulTrade::Shopkeeper;
    case MindLife::Yard:    return SoulTrade::Docker;
    case MindLife::Cook:    return SoulTrade::Cook;
    case MindLife::Nurse:   return SoulTrade::Nurse;
    case MindLife::Porter:  return SoulTrade::Porter;
    case MindLife::Barkeep: return SoulTrade::Barkeep;
    case MindLife::Runner:  return SoulTrade::Courier;
    case MindLife::Pensioner: case MindLife::Player: case MindLife::Widow: return SoulTrade::Retired;
    case MindLife::Mother:  return SoulTrade::Homemaker;
    case MindLife::Student: return SoulTrade::Student;
    case MindLife::Artist:  return SoulTrade::Artist;
    case MindLife::Broker:  return SoulTrade::Broker;
    case MindLife::Preacher: return SoulTrade::Preacher;
    case MindLife::Night:   return SoulTrade::Watchman;
    default: return SoulTrade::Jobless;
    }
}
SoulAim aimAt(MindPlace k, float metres, bool dog) {
    if (metres > 0.0f) return dog ? SoulAim::Dog : SoulAim::Sport;
    switch (k) {
    case MindPlace::Eatery: return SoulAim::Eat;
    case MindPlace::Bar:    return SoulAim::Drink;
    case MindPlace::Bench:  return SoulAim::Bench;
    case MindPlace::Stall:  return SoulAim::Coffee;
    case MindPlace::Church: return SoulAim::Church;
    case MindPlace::Hall:   return SoulAim::Study;
    case MindPlace::Shop:   return SoulAim::Groceries;
    default: return SoulAim::None;
    }
}
} // namespace

std::vector<SoulKnown> soulsKnownFrom(const MindsRegulars& r, const MindsPlaces& places) {
    std::vector<SoulKnown> out;
    std::vector<MindStint> stints;
    for (int i = 0; i < (int)r.all().size(); ++i) {
        const MindRegular& m = r.at(i);
        SoulKnown k;
        k.name = m.name; k.woman = m.woman; k.age = m.age; k.dog = m.life == MindLife::Dog;
        k.home = m.home; k.work = m.work; k.trade = tradeOf(m.life); k.friends = m.friends;
        if (k.age >= 66 && soulWorks(k.trade) && k.trade != SoulTrade::Preacher) k.trade = SoulTrade::Retired;
        if (k.trade == SoulTrade::Preacher) k.work = places.nearest(MindPlace::Church, places.at(m.home).at, 3000.0f);
        // What is in the timetable of every day is a habit of all those days. Work, home and the
        // errands that change from day to day they see to by themselves.
        for (int d = 0; d < 7; ++d) {
            r.day(i, d, stints);
            for (const MindStint& s : stints) {
                const SoulAim a = aimAt(places.at(s.place).kind, s.metres, k.dog);
                if (a == SoulAim::None || a == SoulAim::Groceries) continue;
                const int place = s.metres > 0.0f ? -1 : s.place;
                SoulHabit* had = nullptr;
                for (SoulHabit& h : k.habits) if (h.aim == a && h.place == place && h.from > s.from - 0.5f && h.from < s.from + 0.5f) had = &h;
                if (had) { had->days = (uint8_t)(had->days | (1u << d)); continue; }
                if (k.habits.size() >= 7) continue;
                SoulHabit h;
                h.days = (uint8_t)(1u << d); h.from = s.from; h.hours = std::max(0.2f, s.to - s.from); h.place = place; h.aim = a; h.keen = 0.92f;
                k.habits.push_back(h);
            }
        }
        out.push_back(std::move(k));
    }
    return out;
}

} // namespace pm
