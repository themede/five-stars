// See TowerFolk.h.
#include "TowerFolk.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace pm {
using namespace towercore;
namespace {
uint32_t mix(uint32_t a) { a ^= a >> 15; a *= 0x85EBCA77u; a ^= a >> 13; return a; }
float part(uint32_t a) { return (float)(mix(a) >> 8) / 16777216.0f; }

bool theirs(TowerUse u) { return u == TowerUse::Work || u == TowerUse::Home || u == TowerUse::Bed || u == TowerUse::Post; }
// How likely a place for everybody is taken at this hour.
float crowd(TowerUse u, float h) {
    switch (u) {
    case TowerUse::Wait:   return towerHours(h, 9.5f, 17.0f) ? .45f : 0.0f;
    case TowerUse::Lunch:  return towerHours(h, 12.0f, 14.0f) ? .75f : towerHours(h, 7.5f, 20.5f) ? .22f : 0.0f;
    case TowerUse::Coffee: case TowerUse::Copy: return towerHours(h, 9.0f, 17.5f) ? .20f : 0.0f;
    case TowerUse::Chat:   return towerHours(h, 9.0f, 19.0f) ? .25f : .04f;
    case TowerUse::Gaze:   return towerHours(h, 9.0f, 22.0f) ? .25f : .03f;
    case TowerUse::Smoke:  return towerHours(h, 9.0f, 19.0f) ? .35f : .05f;
    default: return 0;
    }
}
// In the middle of the lift lobby, before a car.
Vec3 before(const TowerAt& t, float y, uint32_t seed) {
    const Vec3 c = towerCore(t);
    return t.plan.at(c.x + lerpf(kLobby0 + .7f, kLobby1 - .7f, part(seed)), y, c.z + lerpf(-2.9f, 2.9f, part(seed + 77)));
}
Vec3 stairDoor(const TowerAt& t, float y, int which, float in) {
    const Vec3 c = towerCore(t);
    return which ? t.plan.at(c.x + .5f * (kStairB0 + kStairB1), y, c.z + kInV - in) : t.plan.at(c.x + .5f * (kStairA0 + kStairA1), y, c.z - kInV + in);
}
Vec3 street(const TowerAt& t, uint32_t seed, float out) {
    std::vector<TowerFront> doors;
    for (const TowerFront& f : towerFront(t)) if (f.door) doors.push_back(f);
    if (doors.empty()) return t.plan.at(.5f * t.plan.w, .15f, -out);
    const TowerFront& d = doors[mix(seed) % doors.size()];
    return t.plan.at(.5f * (d.a + d.b), .15f, -out);
}
const char* line(const char* const* all, int n, float f) { return all[std::min(n - 1, (int)(f * (float)n))]; }
}

const char* towerDress(const char* what, uint32_t seed) {
    struct Word { const char* in; const char* who[4]; };
    static const Word words[] = {
        { "guard", { "the guard", "the other guard" } }, { "watchman", { "the other guard" } }, { "police", { "the guard" } },
        { "nurse", { "the nurse" } }, { "doctor", { "the doctor" } }, { "surgeon", { "the doctor" } }, { "physician", { "the doctor" } }, { "dentist", { "the doctor" } }, { "chemist", { "the doctor" } },
        { "pastry", { "the pastry cook" } }, { "cook", { "the cook" } }, { "chef", { "the cook" } }, { "kitchen", { "the cook", "the pastry cook" } }, { "waitress", { "the waitress" } }, { "waiter", { "the waiter" } },
        { "barman", { "the waiter" } }, { "barber", { "the barber" } }, { "cleaner", { "with a mop", "with a broom" } }, { "maid", { "with a mop" } }, { "janitor", { "with a broom" } },
        { "porter", { "the doorman" } }, { "doorman", { "the doorman" } }, { "bell", { "the doorman" } }, { "messenger", { "the courier" } }, { "courier", { "the courier" } },
        { "builder", { "the builder" } }, { "mason", { "the builder" } }, { "steel", { "the builder" } }, { "carpenter", { "the builder", "in dungarees" } }, { "foreman", { "the site engineer" } }, { "engineer", { "the mechanic", "the site engineer" } },
        { "mechanic", { "the mechanic" } }, { "printer", { "in dungarees", "the mechanic" } }, { "press", { "in dungarees" } }, { "stage", { "in dungarees", "all in black" } }, { "camera", { "all in black", "in denim" } },
        { "drum", { "the drummer" } }, { "sing", { "the singer" } }, { "danc", { "the dancer" } }, { "bass", { "the bass player" } }, { "paint", { "the painter" } }, { "cutter", { "the designer", "in dungarees" } },
        { "seam", { "with a scarf too long", "in printed cloth" } }, { "design", { "the designer" } }, { "till", { "at the till" } }, { "counter", { "behind the counter" } }, { "sell", { "behind the counter" } },
        { "librarian", { "the librarian" } }, { "lawyer", { "the lawyer", "the partner" } }, { "partner", { "the partner", "the lawyer" } }, { "judge", { "the professor" } }, { "dealer", { "the broker", "the analyst" } }, { "broker", { "the broker" } },
        { "analyst", { "the analyst" } }, { "banker", { "the banker" } }, { "director", { "the director", "the banker" } }, { "manager", { "the director", "the partner" } }, { "boss", { "the director" } }, { "program", { "the programmer" } },
        { "clerk", { "the junior", "the analyst", "the librarian", "the programmer" } }, { "secretary", { "the junior", "the librarian" } }, { "reception", { "the junior", "the gallerist" } }, { "supervisor", { "the partner" } },
        { "reporter", { "the student", "the junior", "in denim" } }, { "editor", { "the professor", "the partner" } }, { "at the meeting", { "the analyst", "the junior", "the banker", "the partner" } },
        { "client", { "in linen", "the professor", "going to church" } }, { "copying", { "the junior" } },
    };
    for (const Word& w : words) {
        if (!std::strstr(what, w.in)) continue;
        int n = 0;
        while (n < 4 && w.who[n]) ++n;
        return w.who[mix(seed) % (uint32_t)n];
    }
    return nullptr;
}

TowerFolk::Floor* TowerFolk::floor(int tower, int number) {
    for (Floor& f : m_floors) if (f.tower == tower && f.number == number) return &f;
    return nullptr;
}
TowerOne* TowerFolk::find(uint32_t id) {
    for (TowerOne& o : m_all) if (o.id == id) return &o;
    return nullptr;
}
int TowerFolk::count(int tower, int storey) const {
    int n = 0;
    for (const TowerOne& o : m_all) n += o.tower == tower && o.storey == storey && o.car < 0;
    return n;
}
void TowerFolk::free(TowerOne& o) {
    if (o.spot < 0) return;
    if (Floor* f = floor(o.tower, o.storey)) if (o.spot < (int)f->taken.size()) f->taken[(size_t)o.spot] = 0;
    o.spot = -1;
}
void TowerFolk::claim(const TowerOne& o) {
    for (TowerOne& q : m_all) if (q.id != o.id && q.tower == o.tower && q.storey == o.storey && q.spot == o.own && o.own >= 0) { q.last = q.spot; q.spot = -1; q.left = 0; }
}

TowerOne& TowerFolk::make(const TowerFloor& s, int spot, TowerUse kind) {
    TowerOne o;
    o.id = m_next++;
    o.tower = s.tower; o.storey = s.number; o.kind = kind;
    if (spot >= 0) {
        const TowerSpot& p = s.s->spots[(size_t)spot];
        o.seed = mix(p.seed ^ (uint32_t)(s.tower * 977 + s.number * 131)) | 1u;
        o.what = p.what;
        if (theirs(kind)) o.own = spot;
    } else o.seed = mix(m_next * 7919u) | 1u;
    o.member = towerDress(o.what, o.seed);
    o.pace = 1.12f + .32f * part(o.seed + 5);
    o.travel = part(o.seed + 9) * 3;
    o.sayNext = 4 + 30 * rnd();
    m_all.push_back(std::move(o));
    return m_all.back();
}

// Everybody where the hour has them.
void TowerFolk::fill(Floor& f, const TowerFloor& s, float hour, int day) {
    const std::vector<TowerSpot>& all = s.s->spots;
    f.taken.assign(all.size(), 0);
    f.here.assign(all.size(), 0);
    int cleaners = towerHours(hour, 19.0f, 23.5f) ? 1 : 0, guards = towerHours(hour, 21.5f, 6.0f) && part((uint32_t)(s.number * 31 + day)) < .4f ? 1 : 0;
    for (size_t i = 0; i < all.size(); ++i) {
        const TowerSpot& p = all[i];
        const uint32_t dice = p.seed * 31u + (uint32_t)day * 977u;
        bool in = false;
        if (theirs(p.use)) {
            f.here[i] = 0;
            in = towerHours(hour, p.from, p.to) && (p.use == TowerUse::Post || part(dice) < .88f);
        } else if (p.use == TowerUse::Clean) in = cleaners-- > 0;
        else if (p.use == TowerUse::Patrol) in = guards-- > 0;
        else in = part(dice + (uint32_t)(hour * 2.0f)) < crowd(p.use, hour);
        if (!in) continue;
        TowerOne& o = make(s, (int)i, p.use);
        o.spot = (int)i;
        f.taken[i] = 1;
        if (theirs(p.use)) f.here[i] = 1;
        o.pos = p.pos; o.yaw = p.yaw;
        o.left = p.use == TowerUse::Bed || p.use == TowerUse::Post ? 1e9f : 6 + 150 * rnd();
    }
}

// The hour has moved on: whose day begins, whose is over.
void TowerFolk::clock(Floor& f, const TowerFloor& s, const TowerFolkFeed& in) {
    const std::vector<TowerSpot>& all = s.s->spots;
    for (size_t i = 0; i < all.size(); ++i) {
        const TowerSpot& p = all[i];
        if (!theirs(p.use)) continue;
        // Nobody is on the minute.
        const float late = p.use == TowerUse::Post ? 0.0f : .7f * (part(p.seed + 3) - .5f);
        const bool due = towerHours(in.hour, std::fmod(p.from + late + 24, 24.0f), std::fmod(p.to + late + 24, 24.0f));
        const uint32_t dice = p.seed * 31u + (uint32_t)in.day * 977u;
        if (due && !f.here[i] && (p.use == TowerUse::Post || part(dice) < .88f) && !in.alarm) {
            f.here[i] = 1;
            arrive(f, s, (int)i, *m_lifts, in);
        } else if (!due && f.here[i]) {
            f.here[i] = 0;
            for (TowerOne& o : m_all) if (o.tower == s.tower && o.storey == s.number && o.own == (int)i && !o.kept) leave(o, s, in);
        }
    }
    // The round of the night, and visitors by day.
    int cleaners = 0, guards = 0, guests = 0;
    for (const TowerOne& o : m_all) if (o.tower == s.tower && o.storey == s.number) { cleaners += o.kind == TowerUse::Clean; guards += o.kind == TowerUse::Patrol; guests += o.kind == TowerUse::Wait || o.kind == TowerUse::Lunch; }
    if (in.alarm) return;
    int clean = -1, round = -1, seat = -1, seen = 0;
    for (size_t i = 0; i < all.size(); ++i) {
        if (f.taken[i]) continue;
        if (all[i].use == TowerUse::Clean) clean = (int)i;
        if (all[i].use == TowerUse::Patrol) round = (int)i;
        if (crowd(all[i].use, in.hour) > 0 && (all[i].use == TowerUse::Wait || all[i].use == TowerUse::Lunch) && rnd() < 1.0f / (float)++seen) seat = (int)i;
    }
    if (clean >= 0 && !cleaners && towerHours(in.hour, 19.0f, 23.5f)) arrive(f, s, clean, *m_lifts, in);
    if (round >= 0 && !guards && towerHours(in.hour, 21.5f, 6.0f) && rnd() < .06f) arrive(f, s, round, *m_lifts, in);
    if (seat >= 0 && guests < 14 && rnd() < .6f * crowd(all[(size_t)seat].use, in.hour)) arrive(f, s, seat, *m_lifts, in);
}

void TowerFolk::arrive(Floor& f, const TowerFloor& s, int spot, TowerLifts& lifts, const TowerFolkFeed& in) {
    const TowerAt& t = towers()[(size_t)s.tower];
    const TowerSpot& p = s.s->spots[(size_t)spot];
    TowerOne& o = make(s, spot, p.use);
    if (theirs(p.use)) claim(o);
    o.spot = spot; f.taken[(size_t)spot] = 1;
    if (s.number == 0) {
        o.pos = street(t, o.seed, 1.6f);
        go(o, p.pos);
        return;
    }
    // In a car that nobody can look into just now; else up the stairs.
    if (!in.shut && lifts.tower() == s.tower && s.number < lifts.storeys() && part(o.seed + 21) < .8f)
        for (int i = 0; i < kCars; ++i) {
            const int c = (i + (int)(o.seed % kCars)) % kCars;
            LiftCar& k = lifts.car(c);
            if (c == in.car || k.door > 0 || k.aboard >= 5 || (k.state != LiftState::Idle && k.state != LiftState::Moving) || (k.at == s.number && k.state == LiftState::Idle)) continue;
            o.car = c; o.slot = k.aboard++; o.to = s.number;
            o.doing = TowerDoing::Riding;
            lifts.go(c, s.number);
            return;
        }
    const int which = (int)(o.seed >> 4 & 1);
    o.pos = stairDoor(t, s.s->y, which, .7f);
    go(o, p.pos);
}

void TowerFolk::leave(TowerOne& o, const TowerFloor& s, const TowerFolkFeed& in) {
    if (o.leaving || o.car >= 0) return;
    free(o);
    o.own = -1; o.leaving = true;
    const TowerAt& t = towers()[(size_t)s.tower];
    if (s.number == 0) { go(o, street(t, o.seed + (uint32_t)in.day, 1.2f)); return; }
    const bool walkDown = in.alarm || in.shut || in.dark || s.number >= (int)towerPlans(s.tower).size() - 1 || part(o.seed + 31) < .15f;
    if (walkDown) {
        const Vec3 a = stairDoor(t, s.s->y, 0, .8f), b = stairDoor(t, s.s->y, 1, .8f);
        go(o, lengthXZ(a - o.pos) < lengthXZ(b - o.pos) && s.number < (int)towerPlans(s.tower).size() - 1 ? a : b);
    } else { o.to = 0; go(o, before(t, s.s->y, o.seed)); }
}

// What somebody does when they have been where they were long enough.
void TowerFolk::next(TowerOne& o, Floor& f, const TowerFloor& s, const TowerFolkFeed& in) {
    if (in.alarm) { leave(o, s, in); return; }                   // no coffee now
    const std::vector<TowerSpot>& all = s.s->spots;
    auto choose = [&](auto&& good) {
        int best = -1, seen = 0;
        for (size_t i = 0; i < all.size(); ++i) if (!f.taken[i] && (int)i != o.last && good(all[i]) && rnd() < 1.0f / (float)++seen) best = (int)i;
        return best;
    };
    auto to = [&](int i, float stay) {
        o.last = o.spot;
        free(o);
        o.spot = i; f.taken[(size_t)i] = 1; o.left = stay;
        go(o, all[(size_t)i].pos);
    };
    if (o.kind == TowerUse::Clean || o.kind == TowerUse::Patrol) {
        const TowerUse u = o.kind;
        const int i = choose([&](const TowerSpot& p) { return p.use == u; });
        const bool over = u == TowerUse::Clean ? !towerHours(in.hour, 19.0f, 23.5f) : !towerHours(in.hour, 21.5f, 6.0f) || rnd() < .12f;
        if (i < 0 || over) leave(o, s, in); else to(i, u == TowerUse::Clean ? 14 + 16 * rnd() : 5 + 6 * rnd());
        return;
    }
    if (o.own < 0) { leave(o, s, in); return; }                  // a guest has had their coffee
    if (o.spot != o.own) {
        // Back to work: their own place is theirs whatever the list says.
        o.last = o.spot;
        free(o);
        claim(o);
        o.spot = o.own; f.taken[(size_t)o.own] = 1; o.left = 50 + 170 * rnd();
        go(o, all[(size_t)o.own].pos);
        return;
    }
    const bool lunch = towerHours(in.hour, 12.0f, 13.75f), home = o.kind == TowerUse::Home;
    const float what = rnd();
    int i = -1;
    float stay = 14 + 22 * rnd();
    if (lunch && what < .6f) { i = choose([](const TowerSpot& p) { return p.use == TowerUse::Lunch; }); stay = 35 + 30 * rnd(); }
    if (i < 0) {
        const int room = all[(size_t)o.own].room;
        i = choose([&](const TowerSpot& p) {
            // At home one stays in one's own flat; at work the whole floor is open.
            if (home) return (p.use == TowerUse::Home || p.use == TowerUse::Wash || p.use == TowerUse::Gaze || p.use == TowerUse::Coffee || p.use == TowerUse::Lunch) && lengthXZ(p.pos - all[(size_t)o.own].pos) < 9.0f;
            return p.use == TowerUse::Coffee || p.use == TowerUse::Copy || p.use == TowerUse::Wash || p.use == TowerUse::Chat || p.use == TowerUse::Gaze || (p.use == TowerUse::Smoke && p.room != room);
        });
    }
    if (i < 0) o.left = 40 + 60 * rnd(); else to(i, stay);
}

void TowerFolk::update(const TowerFolkFeed& in, TowerStore& store, TowerLifts& lifts) {
    m_lifts = &lifts; m_spotsOf = &store;
    for (Floor& f : m_floors) f.alive = false;
    for (const auto& s : store.all()) {
        Floor* f = floor(s->tower, s->number);
        if (!f) {
            m_floors.emplace_back();
            f = &m_floors.back();
            f->id = s->id; f->tower = s->tower; f->number = s->number;
            f->look = 1 + rnd();
            if (!in.alarm) fill(*f, *s, in.hour, in.day); else { f->taken.assign(s->s->spots.size(), 0); f->here.assign(s->s->spots.size(), 1); }
        }
        f->alive = true;
    }
    // A storey that has gone takes its people with it, but for those in a lift.
    m_all.erase(std::remove_if(m_all.begin(), m_all.end(), [&](const TowerOne& o) {
        if (o.gone) return true;
        if (o.car >= 0) return o.tower != lifts.tower();
        for (const Floor& f : m_floors) if (f.tower == o.tower && f.number == o.storey) return !f.alive;
        return true;
    }), m_all.end());
    m_floors.erase(std::remove_if(m_floors.begin(), m_floors.end(), [](const Floor& f) { return !f.alive; }), m_floors.end());

    for (int i = 0; i < kCars; ++i) lifts.car(i).aboard = i == in.car && in.tower == lifts.tower();
    for (TowerOne& o : m_all) if (o.car >= 0 && o.car < kCars) ++lifts.car(o.car).aboard;

    for (Floor& f : m_floors) {
        const TowerFloor* s = store.get(f.tower, f.number);
        if (!s) continue;
        if ((f.look -= in.dt) <= 0) { f.look = 1.6f + .8f * rnd(); clock(f, *s, in); }
        // Now and then everybody who can is called to a table.
        if ((f.meet -= in.dt) <= 0 && !in.alarm) {
            f.meet = 70 + 60 * rnd();
            if (towerHours(in.hour, 9.25f, 17.0f)) {
                std::vector<int> seats;
                int group = 0, seen = 0;
                for (const TowerSpot& p : s->s->spots) if (p.use == TowerUse::Meet && rnd() < 1.0f / (float)++seen) group = p.group;
                for (size_t i = 0; i < s->s->spots.size(); ++i) if (s->s->spots[i].use == TowerUse::Meet && s->s->spots[i].group == group && !f.taken[i]) seats.push_back((int)i);
                const float stay = 60 + 50 * rnd();
                size_t k = 0;
                const size_t most = seats.size() < 2 ? 0 : 2 + (size_t)(rnd() * (float)(seats.size() - 1));
                for (TowerOne& o : m_all) {
                    if (k >= std::min(most, seats.size())) break;
                    if (o.tower != f.tower || o.storey != f.number || o.kind != TowerUse::Work || o.own < 0 || o.doing != TowerDoing::There || o.spot != o.own || o.kept || rnd() < .4f) continue;
                    if (std::strstr(o.what, "cook") || std::strstr(o.what, "counter") || std::strstr(o.what, "reception")) continue;
                    free(o);
                    o.spot = seats[k++]; f.taken[(size_t)o.spot] = 1; o.left = stay;
                    go(o, s->s->spots[(size_t)o.spot].pos);
                }
            }
        }
    }

    int ways = 2;                                               // found in one frame
    for (size_t k = 0; k < m_all.size(); ++k) {
        TowerOne& o = m_all[k];
        if (o.sayLeft > 0) o.sayLeft -= in.dt;
        if (o.car >= 0 || o.doing == TowerDoing::Calling || o.doing == TowerDoing::Boarding) { lift(o, store.get(o.tower, o.storey), lifts, in); continue; }
        TowerFloor* s = store.get(o.tower, o.storey);
        Floor* f = floor(o.tower, o.storey);
        if (!s || !f) continue;
        if (in.alarm && !o.leaving && !o.kept) { o.hurry = true; o.left = std::min(o.left, 4.0f * part(o.seed + 13)); if (o.doing == TowerDoing::There && o.left <= 0) { leave(o, *s, in); say(o, part(o.seed) < .5f ? "Everybody out!" : "Is it a drill?", 2.5f); } else if (o.doing != TowerDoing::There) leave(o, *s, in); }
        switch (o.doing) {
        case TowerDoing::There:
            o.settle = std::min(1.0f, o.settle + in.dt / .7f);
            o.speed = 0;
            if (!o.kept && (o.left -= in.dt) <= 0) next(o, *f, *s, in);
            break;
        case TowerDoing::Thinking:
            o.speed = 0;
            if (ways-- <= 0) break;
            if (!s->nav.path(o.pos, o.goal, o.way) || o.way.size() < 2) {
                // There is no way: whoever is on the way out is gone, the others stay.
                if (o.leaving) { if (lengthXZ(o.pos - in.player) > 6) o.gone = true; else o.doing = TowerDoing::There; }
                else { o.doing = o.kept ? TowerDoing::Sent : TowerDoing::There; o.left = 30; free(o); }
                break;
            }
            o.leg = 1; o.stuck = 0;
            o.doing = TowerDoing::Walking;
            break;
        case TowerDoing::Walking: walk(o, *s, in); break;
        default: o.speed = 0; break;
        }
    }
}

void TowerFolk::walk(TowerOne& o, TowerFloor& s, const TowerFolkFeed& in) {
    const Vec3 to = o.way[o.leg] - o.pos;
    const float left = lengthXZ(to);
    const Vec3 dir = left > 1e-4f ? Vec3(to.x / left, 0, to.z / left) : Vec3(std::sin(o.yaw), 0, std::cos(o.yaw));
    // Whoever is in front is gone round on the right, the player is waited for.
    float want = o.pace * (o.hurry ? 1.75f : 1.0f);
    Vec3 aside(0, 0, 0);
    auto meet = [&](const Vec3& p, bool player) {
        const Vec3 d = p - o.pos;
        const float ahead = d.x * dir.x + d.z * dir.z, side = d.x * dir.z - d.z * dir.x;
        if (std::fabs(d.y) > 1.2f || ahead < -.1f || ahead > 1.15f || std::fabs(side) > .55f) return;
        want = std::min(want, std::max(player ? 0.0f : .35f, (ahead - .45f) * 1.6f));
        aside += Vec3(-dir.z, 0, dir.x) * (side > 0 ? .5f : -.5f);
        if (player) o.stuck += in.dt;
    };
    if (o.tower == in.tower && o.storey == in.storey && in.car < 0) meet(in.player, true);
    for (const TowerOne& q : m_all) if (&q != &o && q.tower == o.tower && q.storey == o.storey && q.doing != TowerDoing::There && lengthSq(q.pos - o.pos) < 1.6f) meet(q.pos, false);
    if (o.stuck > 1.1f && o.sayLeft <= 0) {
        static const char* const pardon[] = { "Excuse me.", "Coming through.", "After you. No? Then after me.", "Do you mind?" };
        say(o, line(pardon, 4, part(o.seed + (uint32_t)(o.travel * 10))), 2.2f);
        o.stuck = -4;
    }
    o.speed += clampf(want - o.speed, -3.5f * in.dt, 2.4f * in.dt);
    const float step = std::min(left, o.speed * in.dt);
    Vec3 next = o.pos + dir * step + aside * (in.dt * .7f);
    if (!s.nav.open(next) && s.nav.open(o.pos)) next = o.pos + dir * step;
    next.y = o.leg + 1 < o.way.size() || s.number > 0 ? s.s->y : lerpf(o.pos.y, s.s->y, .5f);
    o.travel += lengthXZ(next - o.pos);
    o.pos = next;
    const float yaw = std::atan2(dir.x, dir.z);
    float turn = std::fmod(yaw - o.yaw + 3 * PI, 2 * PI) - PI;
    if (turn < -PI) turn += 2 * PI;
    o.yaw += clampf(turn, -7 * in.dt, 7 * in.dt);
    for (size_t i = 0; i < s.s->doors.size(); ++i) {
        const TowerDoor& d = s.s->doors[i];
        const Vec3 q = d.middle() - o.pos;
        if (std::fabs(q.x) + std::fabs(q.z) < 1.9f && lengthXZ(q) < 1.25f) s.held[i] = 1;
    }
    const bool lastLeg = o.leg + 1 >= o.way.size();
    if (lengthXZ(o.way[o.leg] - o.pos) > (lastLeg ? .06f : .22f)) return;
    if (!lastLeg) { ++o.leg; return; }
    // There.
    o.speed = 0;
    if (o.kept) { o.doing = TowerDoing::Sent; return; }
    if (o.leaving) {
        if (o.to >= 0) { o.doing = TowerDoing::Calling; o.left = 25; } else o.gone = true;
        return;
    }
    o.doing = TowerDoing::There;
    o.settle = 0;
    if (o.spot >= 0) { const TowerSpot& p = s.s->spots[(size_t)o.spot]; o.pos = p.pos; o.yaw = p.yaw; if (o.kind == TowerUse::Bed || o.kind == TowerUse::Post) o.left = 1e9f; else if (o.left <= 0) o.left = 40 + 120 * rnd(); }
}

void TowerFolk::lift(TowerOne& o, const TowerFloor* s, TowerLifts& lifts, const TowerFolkFeed& in) {
    const TowerAt& t = towers()[(size_t)o.tower];
    auto place = [&](int slot) {                                // six stand in a car, the first at the back
        static const float at[6][2] = { { -.55f, -.55f }, { -.55f, .55f }, { -.55f, 0 }, { .10f, -.55f }, { .10f, .55f }, { .15f, 0 } };
        float looks;
        const Vec3 m = towerCar(t, o.car, lifts.car(o.car).y, &looks);
        return m + t.plan.dir(looks * at[slot % 6][0], 0, 0) + t.plan.dir(0, 0, at[slot % 6][1]);
    };
    float looks = 1;
    if (o.doing == TowerDoing::Calling) {
        o.speed = 0;
        if (in.shut || in.alarm || in.dark || (o.left -= in.dt) < 0) { if (s) { o.leaving = false; o.to = -1; TowerFolkFeed q = in; q.shut = true; leave(o, *s, q); } return; }
        if (lifts.tower() != o.tower) return;
        const int open = lifts.openAt(o.storey);
        if (open >= 0 && lifts.car(open).aboard < 5 && lifts.car(open).wait < 2.4f) {
            o.car = open; o.slot = lifts.car(open).aboard++;
            o.doing = TowerDoing::Boarding;
            lifts.hold(open);
        } else if (open < 0 && !lifts.called(o.storey)) lifts.call(o.storey, -1);
        return;
    }
    if (o.car < 0) return;
    LiftCar& c = lifts.car(o.car);
    if (o.doing == TowerDoing::Boarding) {
        Vec3 goal = place(o.slot);
        towerCar(t, o.car, c.y, &looks);
        // First before the doors, then in.
        const Vec3 door = towerCar(t, o.car, c.y) + t.plan.dir(looks * 1.75f, 0, 0);
        const Vec3 dirIn = t.plan.dir(-looks, 0, 0);
        const Vec3 off = o.pos - door;
        const float side = std::fabs(dot(off, t.plan.dir(0, 0, 1))), deep = dot(off, dirIn);
        if (side > .30f && deep < .2f) goal = door;
        const Vec3 d = goal - o.pos;
        const float left = lengthXZ(d), step = std::min(left, 1.15f * in.dt);
        if (c.door < .5f && deep < .4f) { o.car = -1; o.doing = TowerDoing::Calling; return; }       // it did not wait
        if (left > .05f) { o.pos += Vec3(d.x, 0, d.z) * (step / left); o.travel += step; o.speed = 1.15f; o.yaw = std::atan2(d.x, d.z); lifts.hold(o.car); }
        else { o.doing = TowerDoing::Riding; o.speed = 0; if (o.to >= 0) lifts.go(o.car, o.to); }
        o.pos.y = c.y;
        return;
    }
    // Riding.
    towerCar(t, o.car, c.y, &looks);
    const bool here = c.at == o.to && c.door > .7f && c.state != LiftState::Closing;
    if (!here) {
        o.speed = 0;
        o.pos = place(o.slot);
        const Vec3 n = t.plan.dir(looks, 0, 0);
        o.yaw = std::atan2(n.x, n.z);
        if (c.state == LiftState::Idle && c.at != o.to) lifts.go(o.car, o.to);
        // Nobody sees them down there: out of the count once the doors are shut on them.
        if (o.leaving && o.car != in.car && c.door <= 0 && c.state != LiftState::Stuck) { bool seen = in.tower == o.tower && std::fabs(in.player.y - c.y) < 2; if (!seen || c.state == LiftState::Moving) o.gone = true; }
        return;
    }
    if (!s || s->number != o.to) {                              // the storey they get out on
        if (o.storey != o.to) { o.storey = o.to; o.spot = o.leaving ? -1 : o.spot; }
        return;                                                 // found again next frame, or gone with a storey that is not there
    }
    const Vec3 out = towerCar(t, o.car, c.y) + t.plan.dir(looks * 1.95f, 0, 0) + t.plan.dir(0, 0, .25f * (float)(o.slot % 3 - 1));
    const Vec3 d = out - o.pos;
    const float left = lengthXZ(d), step = std::min(left, 1.2f * in.dt);
    lifts.hold(o.car);
    if (left > .08f) { o.pos += Vec3(d.x, 0, d.z) * (step / left); o.pos.y = c.y; o.travel += step; o.speed = 1.2f; o.yaw = std::atan2(d.x, d.z); return; }
    o.car = -1; o.to = -1;
    if (o.leaving) { o.leaving = false; leave(o, *s, in); }
    else if (o.kept) o.doing = TowerDoing::Sent;
    else if (o.spot >= 0 && o.spot < (int)s->s->spots.size()) go(o, s->s->spots[(size_t)o.spot].pos);
    else o.gone = true;
}

TowerOne* TowerFolk::nearest(int tower, int storey, const Vec3& p, float reach, int kind) {
    TowerOne* best = nullptr;
    for (TowerOne& o : m_all) {
        if (o.tower != tower || o.storey != storey || o.car >= 0 || o.gone || o.kind == TowerUse::Bed || (kind >= 0 && (int)o.kind != kind)) continue;
        const float d = lengthXZ(o.pos - p);
        if (d < reach) { reach = d; best = &o; }
    }
    return best;
}
void TowerFolk::say(TowerOne& o, const std::string& text, float seconds) { o.says = text; o.sayLeft = seconds; }
void TowerFolk::hold(TowerOne& o, bool on) {
    if (on == o.kept) return;
    o.kept = on;
    if (on) { if (o.car < 0) { free(o); o.doing = TowerDoing::Sent; } }
    else { o.doing = TowerDoing::There; o.left = 0; o.spot = -1; o.hurry = false; o.leaving = false; }
}
void TowerFolk::send(TowerOne& o, const Vec3& to, float pace) {
    if (o.car >= 0) return;
    o.pace = pace;
    go(o, to);
}
TowerOne* TowerFolk::summon(TowerStore& store, int tower, int storey, const char* what, const char* member, TowerUse kind) {
    const TowerFloor* s = store.get(tower, storey);
    if (!s) return nullptr;
    TowerOne& o = make(*s, -1, kind);
    o.what = what; o.member = member; o.kept = true;
    const TowerAt& t = towers()[(size_t)tower];
    o.pos = storey == 0 ? street(t, o.seed, 1.2f) : stairDoor(t, s->s->y, storey >= (int)towerPlans(tower).size() - 1 ? 1 : (int)(o.seed & 1), .7f);
    o.doing = TowerDoing::Sent;
    return &o;
}

void TowerFolk::show(const Vec3& eye, std::vector<EventPerson>& out) const {
    static thread_local std::vector<std::pair<float, const TowerOne*>> order;
    order.clear();
    for (const TowerOne& o : m_all) {
        const float d = lengthSq(o.pos - eye);
        if (d < sq(46.0f) && std::fabs(o.pos.y + 1.2f - eye.y) < 3.4f && !(o.car >= 0 && o.doing == TowerDoing::Riding && m_lifts && std::fabs(m_lifts->car(o.car).y - eye.y) > 3)) order.push_back({ d, &o });
    }
    std::sort(order.begin(), order.end());
    if (order.size() > 56) order.resize(56);
    for (const auto& q : order) {
        const TowerOne& o = *q.second;
        EventPerson p;
        p.pos = o.pos; p.yaw = o.yaw; p.seed = o.seed; p.member = o.member;
        p.speed = o.speed; p.travel = o.travel; p.settle = o.settle;
        p.scale = .95f + .09f * part(o.seed + 40);
        if (o.speed > .12f) {
            p.pose = o.speed > 2.0f ? EventPose::Run : EventPose::Walk;
            p.carry = o.kind == TowerUse::Work && (o.seed >> 6 & 3) == 0 ? FolkCarry::Paper : o.leaving && (o.seed >> 6 & 1) ? FolkCarry::Case : FolkCarry::Free;
        } else {
            p.act = FolkAct::Stand;
            if (o.car >= 0) p.act = (o.seed >> 5 & 3) == 0 ? FolkAct::Phone : FolkAct::Wait;
            else if (o.doing == TowerDoing::Calling) p.act = FolkAct::Wait;
            else if (o.sayLeft > 0 && o.doing == TowerDoing::Sent) p.act = FolkAct::Talk;
            else if (o.doing == TowerDoing::There && o.spot >= 0) {
                if (const TowerFloor* s = m_spotsOf ? m_spotsOf->get(o.tower, o.storey) : nullptr) {
                    const TowerSpot& w = s->s->spots[(size_t)o.spot];
                    p.act = w.act; p.fit.seat = w.seat; p.fit.table = w.table; p.fit.tableAt = w.tableAt;
                }
            }
        }
        out.push_back(p);
    }
}
void TowerFolk::words(const Vec3& ear, std::vector<TowerWord>& out) const {
    for (const TowerOne& o : m_all) if (o.sayLeft > 0 && lengthSq(o.pos - ear) < sq(16.0f)) out.push_back({ o.says, o.pos + Vec3(0, 1.72f, 0), o.sayLeft, o.id });
}

} // namespace pm
