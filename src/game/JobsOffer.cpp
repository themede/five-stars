// JobsOffer.cpp - writes out pieces of work: where from, where to, how long, how much.
#include "Jobs.h"
#include "../world/NewYork.h"
#include "../world/Roads.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace pm {
using namespace jobtune;

const char* jobName(JobKind k) {
    static const char* const n[] = { "Cab driver", "Courier", "Parcel round", "Bus driver", "Newspaper round", "Tow truck", "City guide",
                                     "Photographer", "Street race", "Time trial", "Harbour errands", "Lost tiles", "Street games" };
    static_assert(sizeof n / sizeof n[0] == (size_t)kJobKinds, "a name for each kind");
    return (int)k >= 0 && k < JobKind::Count ? n[(int)k] : "";
}
const char* jobAbout(JobKind k) {
    static const char* const n[] = {
        "Pick people up, bring them where they say. A quick, smooth ride is tipped.",
        "Letters and small things, on foot or by bicycle, against the clock.",
        "A van full of parcels and a list of doors. The order is up to you.",
        "One of the city's lines, stop by stop, to the timetable.",
        "The morning paper, thrown to the stoop from the pavement.",
        "Hook up a dead car and take it to the yard without shaking it off.",
        "Walk a group from sight to sight and know the answers.",
        "Be at the right spot, at the right hour, and hold the camera still.",
        "Through the gates on open streets, against people who know them.",
        "The highways, a clock, and your own best time.",
        "Messages and crates between the piers, along the river walk.",
        "Forty painted tiles of an old tile works, hidden about the district.",
        "High or low with cards, or two dice against a wall. The odds are fair." };
    static_assert(sizeof n / sizeof n[0] == (size_t)kJobKinds, "a line for each kind");
    return (int)k >= 0 && k < JobKind::Count ? n[(int)k] : "";
}
const char* jobFailText(JobFail f) {
    static const char* const n[] = { "", "Out of time", "You walked away from it", "You did not live to finish it", "The police took you in",
                                     "The customers gave up on you", "It arrived in pieces", "Not in that, the customer said", "You left the route",
                                     "Too many stops missed", "The others were faster", "Dropped once too often", "The light is gone",
                                     "Not enough papers delivered", "The group went home", "Out of film", "The table took it" };
    static_assert(sizeof n / sizeof n[0] == (size_t)JobFail::Count, "a line for each end");
    return (int)f >= 0 && f < JobFail::Count ? n[(int)f] : "";
}
const char* jobRouteName(int route) {
    static const char* const race[8] = { "The Butcher's Loop", "Six Corners", "Ladder Run", "The Long Lunch", "Pigeon Circuit", "Tailor's Mile", "The Night Shift", "Broken Bottle" };
    static const char* const trial[4] = { "There and back over the bridge", "River Drive, northbound", "River Drive, southbound", "The bridge run" };
    return route >= 0 && route < 8 ? race[route] : route >= 100 && route < 104 ? trial[route - 100] : "";
}
const char* jobRefusalText(JobRefusal r) {
    static const char* const n[] = { "", "Finish what you are doing first", "Your name is not good enough yet", "Already done today",
                                     "Not at this hour", "The light would be gone before you got there", "You cannot cover the stake", "Nothing to be had" };
    return n[(int)r];
}

int jobPay(JobKind k, int level, float metres, float seconds) {
    const Rate& r = kRate[(int)k];
    const float pay = r.base + r.perKm * metres * 0.001f + r.perMinute * seconds / 60.0f;
    return (int)std::lround(pay * (1.0f + kLevelPay * (float)(level - 1)));
}
float jobLimit(JobKind k, int level, float expect) {
    const Slack& s = kSlack[(int)k];
    return s.times <= 0.0f ? 0.0f : std::ceil(expect * std::max(kLeastSlack, s.times - kLevelHaste * (float)(level - 1)) + s.spare);
}

namespace {

struct Maker {
    const JobWorld& w;
    JobOffer& o;
    JobRand r;
    uint64_t found;

    template <class T> const T& any(const std::vector<T>& v) { return v[(size_t)r.dice((int)v.size())]; }
    template <class... A> static std::string text(const char* fmt, A... a) {
        char b[240];
        std::snprintf(b, sizeof b, fmt, a...);
        return b;
    }
    void add(JobSpot s, const JobWorld::Trip& t, int tag = 0) {
        s.due = t.seconds; s.metres = t.metres; s.tag = tag;
        o.metres += t.metres;
        o.expect += t.seconds;
        o.stops.push_back(std::move(s));
    }
    void begin(JobSpot s, int tag = 0) { s.due = s.metres = 0.0f; s.tag = tag; o.stops.push_back(std::move(s)); }
    // A place of `from` between lo and hi metres of road from the last stop.
    bool legTo(const std::vector<JobSpot>& from, float lo, float hi, bool driving, float pace, int tag = 0) {
        const JobSpot last = o.stops.back();
        for (int i = 0; i < 60; ++i) {
            const JobSpot& s = any(from);
            const float air = lengthXZ(s.walk - last.walk);
            if (air > hi || air < 0.35f * lo) continue;
            bool again = false;
            for (const JobSpot& b : o.stops) again = again || lengthXZ(b.walk - s.walk) < 25.0f;
            if (again) continue;
            const JobWorld::Trip t = driving ? w.drive(last, s) : w.walk(last.walk, s.walk, pace);
            if (!t.ok || t.metres < lo || t.metres > hi) continue;
            add(s, t, tag);
            return true;
        }
        return false;
    }
    void close() {
        if (o.limit == 0.0f && o.kind != JobKind::Cab) o.limit = jobLimit(o.kind, o.level, o.expect);
        if (o.pay == 0) o.pay = jobPay(o.kind, o.level, o.metres, o.expect);
        if (o.payMost == 0) o.payMost = (int)std::lround((float)o.pay * (1.0f + kRate[(int)o.kind].bonus));
    }

    // ---- at the wheel ---------------------------------------------------------
    bool cab() {
        const int fares = std::min(kFares + o.level / 3, kFaresMost);
        const float far_ = 900.0f + 110.0f * (float)o.level;
        begin(any(w.spots()));
        for (int i = 0; i < fares; ++i) {
            if (i && !legTo(w.spots(), 90.0f, 520.0f, true, 0)) return false;
            // Who it is: 0 easy, 1 in a hurry, 2 nervous, 3 wants to see a sight.
            const int who = r.dice(3 + (o.level >= 2 ? 1 : 0));
            JobSpot& up = o.stops.back();
            up.tag = who;
            const JobSpot from = up;
            if (who == 3) {
                // Past a landmark that is not on the way, and on from there.
                bool ok = false;
                for (int k = 0; k < 30 && !ok; ++k) {
                    const JobSpot& via = any(w.named());
                    const JobSpot& to = any(w.spots());
                    const JobWorld::Trip a = w.drive(from, via), b = w.drive(via, to);
                    if (!a.ok || !b.ok || a.metres < 200.0f || b.metres < 150.0f || a.metres + b.metres > far_ + 500.0f) continue;
                    if (lengthXZ(to.at - from.at) < 150.0f) continue;
                    JobSpot drop = to;
                    drop.look = via.at;
                    JobWorld::Trip t;
                    t.metres = a.metres + b.metres;
                    t.seconds = a.seconds + b.seconds;
                    drop.extra = via.name;
                    add(drop, t, who);
                    ok = true;
                }
                if (ok) continue;
                o.stops.back().tag = 0;
            }
            const int tag = o.stops.back().tag;
            if (!((r.unit() < 0.55f && legTo(w.named(), 350.0f, far_, true, 0, tag)) || legTo(w.spots(), 350.0f, far_, true, 0, tag))) return false;
        }
        o.title = text("%d fares from %s", fares, w.whereabouts(o.stops[0].at).c_str());
        o.brief = "Take each passenger where they ask. They pay at the door, and tip if they liked the ride. Two lost fares and the shift is over.";
        float pay = 0;
        for (size_t i = 1; i < o.stops.size(); i += 2) pay += (float)jobPay(JobKind::Cab, o.level, o.stops[i].metres, o.stops[i].due + kBoarding);
        o.pay = (int)pay;
        o.expect += (float)fares * (kBoarding + 2.0f);
        return true;
    }

    JobSpot depot() {
        // The warehouses on the west side.
        for (int i = 0; i < 200; ++i) {
            const JobSpot& s = any(w.spots());
            if (s.walk.x < -585.0f && s.walk.z < -160.0f) return s;
        }
        return w.nearest(Vec3(-600, 0, -500));
    }
    bool parcels() {
        const int drops = std::min(4 + o.level / 2, 9);
        JobSpot home = depot();
        const Vec3 middle(r.in(-450.0f, 480.0f), 0, r.in(-700.0f, 700.0f));
        std::vector<JobSpot> list{ home };
        for (int tries = 0; tries < 400 && (int)list.size() < drops + 1; ++tries) {
            const JobSpot& s = any(w.spots());
            if (lengthXZ(s.at - middle) > 330.0f + (float)tries) continue;
            bool near_ = false;
            for (const JobSpot& b : list) near_ = near_ || lengthXZ(b.at - s.at) < 70.0f;
            if (!near_) list.push_back(s);
        }
        float seconds, metres;
        const std::vector<int> order = w.bestOrder(list, seconds, metres);
        if ((int)order.size() != drops + 1) return false;
        begin(list[0]);
        for (size_t i = 1; i < order.size(); ++i) {
            JobWorld::Trip t = w.drive(o.stops.back(), list[(size_t)order[i]]);
            t.seconds += kHandover;
            add(list[(size_t)order[i]], t);
        }
        if (o.level >= 3) o.stops[(size_t)(2 + r.dice(drops - 1))].tag = 1;          // one of them is express
        o.expect += 4.0f;
        o.title = text("%d parcels around %s", drops, w.whereabouts(middle).c_str());
        o.brief = "Load at the depot, then stop at each address and carry the parcel to the door. The list is in a good order, but any order will do.";
        return true;
    }

    bool bus() {
        if (w.lines().empty()) return false;
        const JobWorld::Line& l = any(w.lines());
        const int all = (int)l.stops.size(), n = std::min(5 + o.level / 2, all);
        const int first = r.dice(all);
        o.variant = (int)(&l - w.lines().data());
        float due = 0.0f;
        for (int i = 0; i < n; ++i) {
            const int k = (first + i) % all;
            JobSpot s = l.stops[(size_t)k];
            if (i) {
                const int before = (k + all - 1) % all;
                due += kDoors + 6.0f + l.run[(size_t)before] + kBusSpare;
                o.metres += w.drive(l.stops[(size_t)before], s).metres;
            }
            s.due = due;
            o.stops.push_back(s);
        }
        o.expect = due + 8.0f;
        o.title = text("Line %s, %d stops", l.name.c_str(), n);
        o.brief = "Pull up at each stop, wait until everybody is on, and leave to the timetable: not early, and not late.";
        return true;
    }

    bool tow() {
        o.variant = r.dice(3);
        begin(any(w.spots()));
        const JobSpot from = o.stops[0];
        JobSpot yard;
        JobWorld::Trip t;
        for (int i = 0; i < 40; ++i) {
            yard = r.unit() < 0.5f ? depot() : any(w.spots());
            if (yard.walk.x > -585.0f && yard.walk.x < 600.0f) continue;
            t = w.drive(from, yard);
            if (t.ok && t.metres > 600.0f && t.metres < 1500.0f + 120.0f * (float)o.level) break;
            t.ok = false;
        }
        if (!t.ok) return false;
        yard.name = std::string(yard.walk.x < 0.0f ? "the west yard" : "the river yard") + ", " + yard.name;
        t.seconds += kHookTime + 2.0f;
        add(yard, t);
        static const char* const kWhat[3] = { "Broken down at %s", "Parked across a gate at %s", "Bent in a crash at %s" };
        o.title = text(kWhat[o.variant], w.whereabouts(from.at).c_str());
        static const char* const kBrief[3] = {
            "It will not start and the owner has gone home. Hook it up and bring it in. Gently round the corners, or the strap slips.",
            "The owner is running after you. Lose it on the way twice and he drives it home himself. The strap minds sharp corners.",
            "The road has to be clear. What is left of the car is worth something, and it is weak already: do not run into anything with it." };
        o.brief = kBrief[o.variant];
        return true;
    }

    // ---- on foot ----------------------------------------------------------------
    bool courier() {
        o.variant = r.dice(o.level >= 3 ? 4 : 3);       // 0 one letter, 1 several, 2 wait and bring back, 3 fragile
        const float hi = 420.0f + 45.0f * (float)o.level;
        begin(r.unit() < 0.5f ? any(w.named()) : any(w.spots()));
        const int legs = o.variant == 1 ? 3 + o.level / 4 : o.variant == 0 ? 2 : 1;
        for (int i = 0; i < legs; ++i)
            if (!legTo(w.spots(), o.variant == 1 ? 120.0f : 260.0f, o.variant == 1 ? 0.7f * hi : hi, false, kFootPace)) return false;
        if (o.variant == 2) {
            const JobSpot home = o.stops[0];
            add(home, w.walk(o.stops.back().walk, home.walk));
        }
        o.expect += (float)(o.stops.size()) * (kHandOver + 1.0f);
        static const char* const kTitle[4] = { "A letter for %s", "The post for %s and around", "Papers to sign at %s", "Something fragile for %s" };
        o.title = text(kTitle[o.variant], o.stops[1].name.c_str());
        static const char* const kBrief[4] = {
            "Collect it, then hand it over at each address. The sooner, the more it is worth.",
            "A bag of small post for one neighbourhood, in the order on the list.",
            "Wait at the door while it is signed, and bring it straight back.",
            "It is glass. Fall down with it, or run into something, and you will hear it." };
        o.brief = kBrief[o.variant];
        return true;
    }

    bool papers() {
        if (w.homeRows() == 0) return false;
        const int row = r.dice(w.homeRows());
        std::vector<JobWorld::Home> street, across;
        for (const JobWorld::Home& h : w.homes()) if (h.row == row) street.push_back(h);
        const int want = 18 + 2 * o.level;
        // Longer rounds come back down the other side of the same street.
        for (const JobWorld::Home& h : w.homes())
            if (h.row != row && std::fabs(h.walk.z - street[0].walk.z) < 24.0f && std::fabs(h.walk.x - street[0].walk.x) < 280.0f &&
                h.walk.x > street.front().walk.x - 8.0f && h.walk.x < street.back().walk.x + 8.0f) across.push_back(h);
        o.variant = r.dice(2);
        if (o.variant) std::reverse(street.begin(), street.end());
        else std::reverse(across.begin(), across.end());
        const int one = across.empty() || want <= (int)street.size() ? want : (int)street.size();
        std::vector<JobWorld::Home> all(street.begin(), street.begin() + std::min(one, (int)street.size()));
        for (const JobWorld::Home& h : across) if ((int)all.size() < want && one < want) all.push_back(h);
        for (size_t i = 0; i < all.size(); ++i) {
            JobSpot s;
            s.at = s.walk = all[i].walk;
            s.look = all[i].door;
            s.name = all[i].name;
            if (i) s.metres = lengthXZ(all[i].walk - all[i - 1].walk);
            s.due = s.metres / kFootPace + 0.8f;
            o.metres += s.metres;
            o.expect += s.due;
            o.stops.push_back(s);
        }
        o.hour0 = 21.0f; o.hour1 = 7.0f + 24.0f;
        o.title = text("%d papers from %s", (int)all.size(), all[0].name.c_str());
        o.brief = "Throw a paper to every stoop on the list, from the pavement. There are a few to spare. It has to be done while the street sleeps.";
        return all.size() >= 8;
    }

    bool harbour() {
        if (w.quays().size() < 8) return false;
        o.variant = r.dice(3);                           // 0 messages, 1 crates, 2 the ferry
        begin(any(w.quays()));
        const float hi = 330.0f + 30.0f * (float)o.level;
        if (o.variant == 2) {
            const JobSpot* ferry = &w.quays()[w.quays().size() / 2];
            for (const JobSpot& q : w.quays()) if (q.name == "Kings Ferry") ferry = &q;
            for (int i = 0; i < 40; ++i) {
                o.stops[0] = any(w.quays());
                const float d = lengthXZ(o.stops[0].walk - ferry->walk);
                if (d > 240.0f && d < 420.0f + 40.0f * (float)o.level) break;
            }
            if (lengthXZ(o.stops[0].walk - ferry->walk) < 60.0f) return false;
            add(*ferry, w.walk(o.stops[0].walk, ferry->walk));
        } else {
            const int legs = o.variant == 1 ? 2 + o.level / 5 : 3 + o.level / 3;
            for (int i = 0; i < legs; ++i) {
                // A crate goes out and the hands come back empty; messages go on.
                if (o.variant == 1) {
                    if (i && !legTo(w.quays(), 50.0f, 220.0f, false, kFootPace, 0)) return false;
                    if (!legTo(w.quays(), 90.0f, 0.6f * hi, false, kFootPace, 1)) return false;
                } else if (!legTo(w.quays(), 80.0f, hi, false, kFootPace)) return false;
            }
        }
        o.expect += (float)o.stops.size() * (kHandOver + 1.0f);
        static const char* const kBrief[3] = {
            "The harbour office still sends its messages by hand. Take them down the quay, one berth after another.",
            "Carry each crate to the ship it belongs to. With one in your arms you can walk quickly, but you cannot run.",
            "Somebody's luggage was left behind and the ferry will not wait. Run." };
        o.title = o.variant == 2 ? text("Luggage for the ferry, from %s", o.stops[0].name.c_str())
                : o.variant == 1 ? text("Crates for %s", o.stops[1].name.c_str()) : text("Harbour post from %s", o.stops[0].name.c_str());
        o.brief = kBrief[o.variant];
        return true;
    }

    bool finds() {
        std::vector<int> left;
        for (int i = 0; i < (int)w.finds().size(); ++i) if (!(found >> i & 1u)) left.push_back(i);
        if (left.empty()) return false;
        o.variant = any(left);
        JobSpot s = w.finds()[(size_t)o.variant];
        const float a = r.in(0.0f, TWO_PI), d = kFindLead * r.in(0.25f, 0.8f);
        s.look = s.walk + Vec3(std::sin(a) * d, 0, std::cos(a) * d);              // the middle of where to search
        begin(s, o.variant);
        o.expect = 90.0f;
        o.pay = o.payMost = (int)kRate[(int)JobKind::Finds].base;
        o.title = s.name;
        o.brief = "Somebody remembers seeing one hereabouts. Search the circle on the map on foot; you are told when you get warmer.";
        return true;
    }

    bool cards() {
        o.variant = r.dice(2);
        begin(r.unit() < 0.5f && !w.named().empty() ? any(w.named()) : any(w.spots()));
        o.stake = kStakes[std::min(r.dice(1 + (o.level + 2) / 3), 3)];
        o.expect = 60.0f;
        o.pay = 0;
        o.payMost = o.stake * (o.variant ? 6 : 10);
        o.title = text(o.variant ? "Dice by %s, $%d" : "High or low at %s, $%d", o.stops[0].name.c_str(), o.stake);
        o.brief = o.variant ? "Two dice: under seven, seven, or over. Each answer pays exactly what its chance is worth. Leave when you like."
                            : "Is the next card higher or lower? The pot grows by what the chance is worth. A pair changes nothing. Stop when you like.";
        return true;
    }

    // ---- sights -------------------------------------------------------------------
    static bool quay(const Vec3& p) { return p.x > 735.0f; }
    bool guide() {
        const int sights = 2 + (o.level >= 5);
        for (int i = 0; i < 20 && o.stops.empty(); ++i) { const JobSpot& s = any(w.named()); if (!quay(s.walk)) begin(s); }
        if (o.stops.empty()) return false;
        std::vector<int> seen;
        for (int i = 0; i < sights; ++i) {
            const JobSpot last = o.stops.back();
            bool ok = false;
            for (int k = 0; k < 150 && !ok; ++k) {
                const int which = r.dice((int)w.sights().size());
                const JobWorld::Sight& s = w.sights()[(size_t)which];
                const JobSpot& v = any(s.views);
                if (std::find(seen.begin(), seen.end(), which) != seen.end() || quay(v.walk)) continue;
                const JobWorld::Trip t = w.walk(last.walk, v.walk, kWalkPace);
                if (!t.ok || t.metres < 60.0f || t.metres > (k < 110 ? 270.0f : 480.0f)) continue;
                JobSpot stop = v;
                stop.name = s.name;
                add(stop, t, which);
                seen.push_back(which);
                ok = true;
            }
            if (!ok) return i > 0 && finishGuide();
        }
        return finishGuide();
    }
    bool finishGuide() {
        o.expect += (float)(o.stops.size() - 1) * (kShowTime + 7.0f) + 4.0f;
        o.variant = 4 + o.level / 2;                      // how many come along
        o.title = text("A walk to %s", o.stops.back().name.c_str());
        o.brief = "Meet the group, keep to their pace, show them each sight and answer what they ask. They have come a long way to hear it.";
        return true;
    }

    bool photo() {
        const bool river = r.unit() < 0.35f;
        o.variant = river ? 1 : 0;
        const std::vector<JobSpot>& start = river ? w.quays() : w.spots();
        const int shots = 1 + (o.level >= 4) + (o.level >= 8);
        begin(any(start));
        std::vector<int> seen;
        for (int i = 0; i < shots; ++i) {
            bool ok = false;
            const JobSpot last = o.stops.back();
            for (int k = 0; k < 150 && !ok; ++k) {
                const int which = r.dice((int)w.sights().size());
                const JobWorld::Sight& s = w.sights()[(size_t)which];
                const JobSpot& v = any(s.views);
                if (std::find(seen.begin(), seen.end(), which) != seen.end() || quay(v.walk) != river) continue;
                const JobWorld::Trip t = river ? w.walk(last.walk, v.walk) : w.drive(last, v);
                if (!t.ok || t.metres < (river ? 120.0f : 400.0f) || t.metres > (river ? 600.0f : 1700.0f)) continue;
                JobSpot stop = v;
                stop.name = s.name;
                add(stop, t, which);
                seen.push_back(which);
                ok = true;
            }
            if (!ok && i == 0) return false;
        }
        o.expect += (float)(o.stops.size() - 1) * 8.0f + 2.0f;
        // One in two wants a certain light.
        struct Light { const char* what; float from, to; };
        static const Light kLight[] = { { "in the morning light", 5.5f, 11.0f }, { "at midday", 10.0f, 17.0f }, { "at dusk", 16.5f, 21.5f }, { "by night", 20.5f, 28.5f } };
        const char* what = "";
        if (r.unit() < 0.5f) {
            const Light& l = kLight[r.dice(4)];
            o.hour0 = l.from; o.hour1 = l.to;
            what = l.what;
        }
        o.title = text("%s%s%s", o.stops[1].name.c_str(), *what ? ", " : "", what);
        if (o.title[0] >= 'a' && o.title[0] <= 'z') o.title[0] = (char)(o.title[0] - 'a' + 'A');
        o.brief = "Fetch the film, get to the spot, point the camera and hold still. Three frames to each picture. Rain and a poor light spoil it.";
        return true;
    }

    // ---- on the road ----------------------------------------------------------------
    // The lane of a highway nearest p that runs along `way`.
    bool onHighway(const char* name, const Vec3& p, const Vec3& way, JobSpot& out) const {
        const RoadNet& net = w.roads();
        float best = 60.0f;
        for (int i = 0; i < net.linkCount(); ++i) {
            const RoadLink& L = net.link(i);
            if (!L.fast() || std::strcmp(net.streetName(i), name) != 0) continue;
            float s, side;
            net.project(i, p, s, side);
            s = clampf(s, 30.0f, L.length - 30.0f);
            const Vec3 c = net.shape(L.shape).at(s, 0.0f);
            const float d = lengthXZ(c - p);
            if (d >= best) continue;
            best = d;
            const int dir = L.lanes[1] == 0 || dot(net.shape(L.shape).tangent(s), way) > 0.0f ? 0 : 1;
            const LaneRef lane{ i, dir, L.lanes[dir] - 1 };
            const float along = (dir ? L.length - s : s) - L.trim[dir];
            out = JobSpot();
            out.at = out.walk = net.lanePoint(lane, along);
            const Vec3 f = net.laneDirAt(lane, along);
            out.yaw = std::atan2(f.x, f.z);
            out.name = name;
        }
        return best < 60.0f;
    }
    bool legsFrom(const std::vector<JobSpot>& all) {
        for (size_t i = 0; i < all.size(); ++i) {
            if (i == 0) { begin(all[0]); continue; }
            const JobWorld::Trip t = w.drive(o.stops.back(), all[i]);
            if (!t.ok) return false;
            add(all[i], t);
        }
        return true;
    }
    bool race() {
        // Eight courses, the same ones every day, so that a record means something.
        o.route = r.dice(8);
        JobRand course(0xC0125Eu + (uint32_t)o.route * 101u);
        const int gates = 3 + o.route % 3;
        std::vector<JobSpot> stops;
        for (int tries = 0; tries < 400 && (int)stops.size() < gates + 2; ++tries) {
            const JobSpot& s = w.spots()[(size_t)course.dice((int)w.spots().size())];
            if (stops.empty()) { stops.push_back(s); continue; }
            if (lengthXZ(s.at - stops.back().at) > 420.0f) continue;
            const JobWorld::Trip t = w.drive(stops.back(), s);
            if (t.ok && t.metres > 220.0f && t.metres < 700.0f) stops.push_back(s);
        }
        if ((int)stops.size() < gates + 2 || !legsFrom(stops)) return false;
        const JobPace pace = jobRoute(w, o.stops, kRaceHurry, kRaceCorner);
        if (pace.length() < 400.0f) return false;
        o.metres = pace.length();
        o.expect = pace.time() + 4.0f;
        o.variant = 3 + (o.level >= 4) + (o.level >= 7);   // rivals
        o.stake = kEntry + kEntryLevel * (o.level - 1);
        o.payMost = jobPay(o.kind, o.level, o.metres, o.expect) + 2 * o.stake;
        o.pay = (int)std::lround((float)o.payMost * kPurse[2]);
        o.title = text("%s, %.1f km", jobRouteName(o.route), o.metres * 0.001f);
        o.brief = "Through every gate, in order. The first three are paid. The streets are not closed: nobody else knows there is a race.";
        return true;
    }
    bool trial() {
        o.route = r.dice(4);
        const char* const kCross = "Crosstown Expressway", * const kBridge = "Kings Bridge", * const kDrive = "River Drive", * const kLoop = "Rock Island Loop";
        const Vec3 east(1, 0, 0), west(-1, 0, 0), north(0, 0, 1), south(0, 0, -1);
        std::vector<JobSpot> s;
        bool ok = true;
        auto gate = [&](const char* road, const Vec3& p, const Vec3& way) { JobSpot g; ok = ok && onHighway(road, p, way, g); s.push_back(g); };
        auto kerb = [&](const Vec3& p, float yaw) {
            const JobSpot* best = nullptr;
            for (const JobSpot& k : w.spots())
                if (std::cos(k.yaw - yaw) > 0.9f && (!best || lengthXZ(k.at - p) < lengthXZ(best->at - p))) best = &k;
            if (best) s.push_back(*best); else ok = false;
        };
        const float cz = ny::kCrossZ, dx = ny::kDriveX;
        if (o.route == 0 || o.route == 3) {
            kerb(Vec3(-600, 0, 120), 0.0f);
            gate(kCross, Vec3(-250, 7, cz), east);
            gate(kCross, Vec3(200, 7, cz), east);
            gate(kBridge, Vec3(1000, 20, cz), east);
            gate(kLoop, Vec3(ny::kIslandX, ny::kIslandY, cz - 40.0f), east);
            gate(kBridge, Vec3(1200, 20, cz), west);
            if (o.route == 0) {
                gate(kCross, Vec3(100, 7, cz), west);
                kerb(Vec3(-600, 0, 120), PI);
            }
        } else {
            const bool up = o.route == 1;
            kerb(Vec3(630, 0, up ? -880.0f : 880.0f), up ? PI : 0.0f);
            for (float z : { -600.0f, -160.0f, 160.0f, 500.0f }) gate(kDrive, Vec3(dx, 7, up ? z : -z), up ? north : south);
            kerb(Vec3(630, 0, up ? 880.0f : -880.0f), up ? PI : 0.0f);
        }
        if (!ok || !legsFrom(s)) return false;
        const JobPace pace = jobRoute(w, o.stops, 1.0f);
        if (pace.length() < 800.0f) return false;
        o.metres = pace.length();
        o.limit = std::ceil(o.expect * kBronze);
        o.pay = jobPay(o.kind, o.level, o.metres, o.expect);
        o.payMost = (int)std::lround((float)o.pay * kMedalPay[0]);
        o.title = jobRouteName(100 + o.route);
        o.brief = "From the kerb, up the ramp and through the gates. Gold, silver or bronze by the clock, and your own best to beat.";
        o.route += 100;
        return true;
    }

    bool make() {
        switch (o.kind) {
        case JobKind::Cab:       return cab();
        case JobKind::Courier:   return courier();
        case JobKind::Parcels:   return parcels();
        case JobKind::Bus:       return bus();
        case JobKind::Papers:    return papers();
        case JobKind::Tow:       return tow();
        case JobKind::Guide:     return !w.sights().empty() && !w.named().empty() && guide();
        case JobKind::Photo:     return !w.sights().empty() && photo();
        case JobKind::Race:      return race();
        case JobKind::TimeTrial: return trial();
        case JobKind::Harbour:   return harbour();
        case JobKind::Finds:     return finds();
        case JobKind::Cards:     return cards();
        default:                 return false;
        }
    }
};

} // namespace

bool makeJobOffer(const JobWorld& w, JobKind k, int level, uint32_t seed, uint64_t found, JobOffer& out) {
    if (!w.ready()) return false;
    // A place can turn out to have nothing the right distance away: ask again elsewhere.
    for (uint32_t t = 0; t < 12; ++t) {
        out = JobOffer();
        out.kind = k;
        out.level = std::min(std::max(level, 1), kLevels);
        out.seed = seed + t * 7919u;
        Maker m{ w, out, JobRand(out.seed), found };
        if (!m.make()) continue;
        m.close();
        return true;
    }
    return false;
}

} // namespace pm
