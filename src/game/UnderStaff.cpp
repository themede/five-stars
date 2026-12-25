// UnderStaff.cpp - those who are down here for something other than a train: they
// sweep, watch, play, preach, sell, dance, call the doors. Part of UnderRiders,
// because they walk its floors and stand in its cars; each of them does what the
// timetable leaves time for.
#include <algorithm>
#include <cmath>
#include "UnderRiders.h"
#include "../world/NySubwayKit.h"

namespace pm {
using namespace nysub;
using P = UnderPerson;

namespace {
Vec3 ahead(float yaw) { return Vec3(std::sin(yaw), 0, std::cos(yaw)); }
float yawOf(const Vec3& d) { return std::atan2(d.x, d.z); }
template <int N> const char* pick(const char* const (&all)[N], uint32_t h) { return all[h % (uint32_t)N]; }

const char* const kSermon[] = {
    "Next stop, brothers and sisters, is not on the map!",
    "You are all waiting. But do you know what for?",
    "I was an accountant. An accountant! And look at me now.",
    "The last train leaves for everybody. Everybody!",
    "Do not look at your shoes. I can see you looking at your shoes.",
    "Somebody on this platform called his mother today. Bless you.",
    "The third rail is a parable. Also, do not touch it." };
const char* const kDoors[] = { "Let 'em off first! Let 'em off!", "Step in, step all the way in!", "There's another one right behind it.", "Use all the doors, folks!", "Watch the gap. Watch your bag." };
const char* const kClosing[] = { "Watch the doors!", "Stand clear. Clear, I said.", "In or out, sir. In or out." };
const char* const kSells[] = { "Batteries, batteries! Two packs a dollar!", "Umbrellas! It's raining up there, I just came down!", "Peanuts, chocolate, peanuts!", "Reading glasses. Try them on, everybody tries them on." };
const char* const kBegs[] = { "Sorry to bother you, folks. I had a bakery once.", "Anything helps. A sandwich helps.", "God bless. God bless. Have a good one." };
const char* const kShow[] = { "What time is it? SHOW time!", "Watch your heads, watch your knees!", "Ladies and gentlemen, no hands!" };
const char* const kCaught[] = { "You. The turnstile. Come here.", "I saw that. Everybody saw that." };
const char* const kExcuse[] = { "It was open!", "My card's at home, officer.", "I was only testing it." };
constexpr float kAisle = 0.0f;
}

// ================================== who comes to work =============================
void UnderRiders::hire(const UnderRidersFeed& f) {
    m_hired = true;
    if (m_ways->edges.empty()) return;
    const double now = f.seconds;
    const float full = crowd(f.hour, f.weekend);
    const uint32_t today = mix((uint32_t)f.day * 31u + (uint32_t)m_ways->station, (uint32_t)(f.hour / 3.0f));       // a shift is three hours
    auto chance = [&](uint32_t n, float p) { return unitOf(mix(today, n)) < p; };
    auto along = [&](uint32_t n, float side) {               // a free place by the wall of some platform
        for (uint32_t k = 0; k < 14; ++k) {
            const UnderEdge& e = m_ways->edges[mix(today, n + k) % m_ways->edges.size()];
            const Station& t = stationAt(e.station);
            const Vec3 at = wayOf(t.line).p(e.a + (float)e.side * side, t.platformY(), lerpf(e.s0 + 6, e.s1 - 6, unitOf(mix(today, n + k + 50))));
            if (m_ways->open(at)) return at;
        }
        return Vec3(0, 1e6f, 0);
    };
    auto put = [&](UnderRole r, uint32_t n, float side, const char* member) -> UnderPerson* {
        const Vec3 at = along(n, side);
        if (at.y > 1e5f) return nullptr;
        UnderPerson& p = add(r, at, P::Working, now);
        p.member = member; p.paid = true; p.carry = FolkCarry::Free; p.pace = 1.05f; p.next = now + 4.0 + 10.0 * unit();
        // What stands on a platform faces the track.
        for (const UnderEdge& e : m_ways->edges) {
            const Way w = wayOf(stationAt(e.station).line);
            if (std::fabs(dot(at - w.o, w.across()) - e.a) < side + 0.3f && std::fabs(at.y - stationAt(e.station).platformY()) < 0.5f) p.yaw = yawOf(w.across() * (float)-e.side);
        }
        return &p;
    };
    if (chance(1, full < 0.12f ? 0.9f : 0.4f)) put(UnderRole::Cleaner, 100, 1.9f, chance(2, 0.5f) ? "with a broom" : "with a mop");
    if (chance(3, 0.45f)) if (UnderPerson* a = put(UnderRole::Police, 200, 2.0f, "the guard")) {
        const uint32_t id = a->id;
        const Vec3 by = a->pos;
        UnderPerson& b = add(UnderRole::Police, by, P::Working, now);
        b.member = "the other guard"; b.paid = true; b.carry = FolkCarry::Free; b.partner = (int)id; b.pace = 1.05f; b.part = 1;
        for (auto& p : m_all) if (p->id == id) p->partner = (int)b.id;
    }
    if (f.hour > 7.5f && chance(5, 0.62f)) if (UnderPerson* a = put(UnderRole::Busker, 300, 2.3f, nullptr)) {
        a->part = (int)(mix(today, 6) % 4u);
        a->act = a->part == 0 ? FolkAct::Sax : a->part == 1 ? FolkAct::Violin : a->part == 2 ? FolkAct::Buckets : FolkAct::Guitar;
        a->member = a->part == 1 ? "with a violin lesson" : a->part == 2 ? "the drummer" : a->part == 0 ? "the bass player" : nullptr;
        if (a->part == 2) a->fit.seat = 0.40f;
    }
    if (full > 0.35f && chance(7, 0.30f)) if (UnderPerson* a = put(UnderRole::Preacher, 400, 2.1f, "the deacon")) a->pose = EventPose::Shout;
    // Somebody small on the one platform, somebody out of his mind on another floor.
    if (f.hour > 9.0f && f.hour < 20.0f && chance(9, 0.16f)) if (UnderPerson* a = put(UnderRole::Child, 600, 2.0f, nullptr)) {
        a->member = mix(today, 10) & 1u ? "a girl of six" : "a boy of seven"; a->scale = 0.66f; a->pace = 1.2f;
        const uint32_t id = a->id;
        const Vec3 child = a->pos;
        UnderPerson* p = nullptr;
        for (uint32_t k = 0; k < 6 && !p; ++k) { p = put(UnderRole::Parent, 700 + 31 * k, 1.8f, mix(today, 10) & 1u ? "a mother" : "a father"); if (p && length(p->pos - child) < 25.0f) { p->state = P::Gone; p = nullptr; } }
        if (p) { p->partner = (int)id; for (auto& o : m_all) if (o->id == id) o->partner = (int)p->id; }
        else for (auto& o : m_all) if (o->id == id) o->state = P::Gone;
    }
    if (full > 0.60f && !f.weekend) if (UnderPerson* a = put(UnderRole::Platform, 500, 1.7f, "the doorman")) a->act = FolkAct::OnHips;
}

// What each of them does, once a frame.
void UnderRiders::work(UnderPerson& p, const UnderRidersFeed& f) {
    const double now = f.seconds;
    p.speed = 0;
    auto edgeBy = [&](const Vec3& at) {
        int best = -1; float d = 5.0f;
        for (int e = 0; e < (int)m_ways->edges.size(); ++e) {
            const UnderEdge& q = m_ways->edges[(size_t)e];
            const Station& t = stationAt(q.station);
            const float a = std::fabs(dot(at - wayOf(t.line).o, wayOf(t.line).across()) - q.a);
            if (std::fabs(at.y - t.platformY()) < 1.0f && a < d) { d = a; best = e; }
        }
        return best;
    };
    // The train at this edge with its doors open.
    auto open = [&](int e, double& leaves) {
        if (e < 0) return false;
        const UnderEdge& q = m_ways->edges[(size_t)e];
        for (const Arrival& a : standing()) if (a.side == q.side && std::fabs(a.a - q.a) < 3.0f && services()[(size_t)serviceOf(a.train)].line == stationAt(q.station).line && now > a.at) { leaves = a.leaves; return true; }
        return false;
    };
    auto rove = [&](double rest) {
        p.edge = (int)(unit() * (float)m_ways->edges.size()) % (int)m_ways->edges.size();
        const UnderEdge& e = m_ways->edges[(size_t)p.edge];
        walkTo(p, m_ways->goalOfEdge(p.edge, lerpf(e.s0 + 2, e.s1 - 2, unit())), now);
        p.next = now + rest;
    };
    switch (p.role) {
    case UnderRole::Cleaner:
        p.act = FolkAct::Sweep;
        if (now > p.next) rove(45.0 + 30.0 * unit());
        break;
    case UnderRole::Police: {
        UnderPerson* mate = p.partner >= 0 ? find((uint32_t)p.partner) : nullptr;
        p.act = p.part ? FolkAct::OnHips : FolkAct::ArmsFolded;
        // Somebody came over the turnstile instead of through it.
        if (!p.part) for (auto& o : m_all)
            if (o->role == UnderRole::Rider && o->jumps && o->paid && !o->aboard() && o->part == 0 && o->link < 0 && o->state != P::Gone && lengthSq(o->pos - p.pos) < sq(9.0f)) {
                o->part = 1; o->next = now + 7.0; o->speed = 0; go(*o, P::Working, now);
                o->yaw = yawOf(p.pos - o->pos); p.yaw = yawOf(o->pos - p.pos);
                say(p, pick(kCaught, p.seed ^ o->seed), now); p.next = now + 9.0;
                break;
            }
        if (p.part && mate) {                            // half a step behind, all day
            const Vec3 side = mate->pos - ahead(mate->yaw) * 0.5f + Vec3(ahead(mate->yaw).z, 0, -ahead(mate->yaw).x) * 0.75f;
            const Vec3 behind = mate->pos - ahead(mate->yaw) * 0.7f;
            if (mate->link >= 0 || std::fabs(mate->pos.y - p.pos.y) > 0.02f || (p.link >= 0 && !m_ways->open(p.pos))) {               // down a stair after him, on the slope and not on a floor of its own
                if (mate->link >= 0) p.link = mate->link;
                p.along = 1e3f;
                const Vec3 d = (mate->link >= 0 ? behind : mate->pos) - p.pos;
                const float l = length(d), step = std::min(l, (l > 1.5f ? 2.6f : 1.5f) * f.dt);
                if (l > 1e-3f) p.pos += d * (step / l);
                if (l < 0.05f) p.pos.y = mate->pos.y;
                p.yaw = mate->yaw; p.speed = f.dt > 0 ? step / f.dt : 0; p.travel += step;
                break;
            }
            p.link = -1;
            if (lengthXZ(side - p.pos) > 0.35f) {
                const Vec3 was = p.pos;
                stroll(p, side, f, std::min(1.9f, 0.6f + 1.6f * lengthXZ(side - p.pos)));
                if (!m_ways->open(p.pos)) {
                    p.pos = was;
                    if (!m_ways->open(was)) stroll(p, mate->pos, f, 1.5f);                   // off the rail he was squeezed against
                }
            } else if (mate->speed < 0.1f) p.yaw = mate->yaw + 0.4f;
        } else if (!p.part && now > p.next) rove(20.0 + 25.0 * unit());
        break;
    }
    case UnderRole::Busker: {
        double leaves = 0;
        const bool deaf = open(edgeBy(p.pos), leaves);   // nobody plays against a train
        const FolkAct plays = p.part == 0 ? FolkAct::Sax : p.part == 1 ? FolkAct::Violin : p.part == 2 ? FolkAct::Buckets : FolkAct::Guitar;
        const bool rest = std::fmod(now + p.seed % 97u, 95.0) > 78.0;
        p.act = plays;
        if (!rest && !deaf) sounds.push_back({ p.part == 0 ? CityVoiceKind::Sax : p.part == 2 ? CityVoiceKind::Buckets : CityVoiceKind::Violin, p.pos + Vec3(0, 1.2f, 0), 0.8f, 0x5B100000u + p.id });
        else if (p.part != 2) p.act = FolkAct::Stand;
        if (rest && now > p.next) {
            say(p, crowd(f.hour, f.weekend) < 0.15f ? "Thank you. Both of you." : "Thank you, you've been a wonderful platform.", now);
            p.next = now + 60.0;
        }
        break;
    }
    case UnderRole::Preacher:
        p.pose = EventPose::Shout;
        if (now > p.next) { say(p, pick(kSermon, mix(p.seed, (uint32_t)p.part++)), now, 4.2); p.next = now + 7.0 + 5.0 * unit(); }
        break;
    case UnderRole::Platform: {
        double leaves = 0;
        const bool there = open(edgeBy(p.pos), leaves);
        p.pose = there ? EventPose::Signal : EventPose::Folk;
        if (there && now > p.next) { say(p, leaves - now < 5.0 ? pick(kClosing, m_dice) : pick(kDoors, mix(p.seed, (uint32_t)p.part++)), now, 2.6); p.next = now + 4.5; }
        break;
    }
    case UnderRole::Child: {                             // part: 0 alone, 1 by the hand of the player, 2 found
        UnderPerson* parent = find((uint32_t)p.partner);
        if (!parent) { p.state = P::Gone; break; }
        p.act = FolkAct::Stand;
        if (p.part == 0) {
            if (now > p.next) { static const char* const w[] = { "Mama?", "I was only looking at the rat.", "The doors closed.", "I am not crying." }; say(p, pick(w, mix(p.seed, (uint32_t)(now / 9.0))), now); p.next = now + 9.0; }
        } else {
            const Vec3 d = f.player - p.pos;
            // On a stair he keeps to the player's step; on the flat he walks by himself.
            if (std::fabs(d.y) > 0.05f) p.pos.y += clampf(d.y, -2.0f * f.dt, 2.0f * f.dt);
            const float away = lengthXZ(d);
            if (away > 30.0f || std::fabs(d.y) > 6.0f) { p.part = 0; say(p, "Wait!", now); const int c = m_ways->cellAt(p.pos, 3.0f); if (c >= 0) p.pos = m_ways->middleOf(c); break; }
            if (away > 0.85f) stroll(p, f.player - Vec3(d.x, 0, d.z) * (0.75f / away), f, std::min(3.4f, 0.6f + 1.5f * away));
            if (length(parent->pos - p.pos) < 5.0f) {
                p.part = 2; say(*parent, "There you are! There you are.", now, 5.0); say(p, "I found him, mama. He was lost.", now + 0.1, 5.0);
                ++reunited;
                leaveBy(*parent, now); leaveBy(p, now);
                parent->pace = 0.9f; p.pace = 0.9f;
            }
        }
        break;
    }
    case UnderRole::Parent:
        p.act = FolkAct::Stand;
        if (now > p.next) { static const char* const w[] = { "Has anybody seen a child? This tall!", "I let go for one second.", "Please. Red shoes. So high." }; say(p, pick(w, mix(p.seed, (uint32_t)p.part++)), now, 3.6); p.next = now + 8.0; if (p.part % 4 == 3) rove(8.0); }
        break;
    case UnderRole::Rider:                               // stopped by the police
        p.act = FolkAct::OnHips;
        if (p.part == 1 && now - p.since > 2.2) { p.part = 2; say(p, pick(kExcuse, p.seed), now); }
        if (now > p.next) leaveBy(p, now);
        break;
    default: break;
    }
}

// ================================ in the cars ======================================
void UnderRiders::perform(const UnderRidersFeed& f) {
    const double now = f.seconds;
    // The conductor has the middle car, and his head out of it.
    if (f.train >= 0) {
        const int mid = carsOf(f.train) / 2;
        bool has = false;
        for (const auto& p : m_all) has = has || (p->role == UnderRole::Conductor && p->train == f.train);
        if (!has && std::find(m_filled.begin(), m_filled.end(), f.train * 8 + mid) != m_filled.end()) {
            UnderPerson& p = add(UnderRole::Conductor, Vec3(), P::Working, now);
            p.member = "the doorman"; p.carry = FolkCarry::Free; p.train = f.train; p.car = mid; p.in = Vec3(0.50f, 0, -6.95f); p.act = FolkAct::Stand;
        }
    }
    // Every two minutes or so somebody comes through the player's car who wants something.
    if (f.train >= 0 && now > m_nextShow && carNow(f.train, f.car, now).station < 0) {
        const bool first = m_nextShow == 0;
        m_nextShow = now + (first ? 25.0 : 70.0 + 70.0 * unit());
        bool busy = false;
        int in = 0;
        for (const auto& p : m_all) if (p->train == f.train && p->car == f.car) { ++in; busy = busy || p->role == UnderRole::Dancer || p->role == UnderRole::Seller || p->role == UnderRole::Beggar; }
        if (!first && !busy && in > 2) {
            const float u = unit();
            const UnderRole r = u < 0.34f && in < 26 && f.hour > 11.0f ? UnderRole::Dancer : u < 0.70f ? UnderRole::Seller : UnderRole::Beggar;
            const int from = f.fwd.z * std::cos(carNow(f.train, f.car, now).yaw) + f.fwd.x * std::sin(carNow(f.train, f.car, now).yaw) > 0 ? -1 : 1;      // from behind him
            for (int i = 0; i < (r == UnderRole::Dancer ? 2 : 1); ++i) {
                UnderPerson& p = add(r, Vec3(), P::Working, now);
                p.member = r == UnderRole::Dancer ? (i ? "the student" : "the dancer") : r == UnderRole::Beggar ? "the night owl" : nullptr;
                p.carry = r == UnderRole::Seller ? FolkCarry::Bag : r == UnderRole::Beggar ? FolkCarry::Cup : FolkCarry::Free;
                p.train = f.train; p.car = f.car; p.in = Vec3(kAisle, 0, (float)from * (7.0f - 0.8f * (float)i)); p.inYaw = from > 0 ? PI : 0.0f;
                p.part = i; p.door = (float)from; p.next = now + 1.5;
                p.ways = 1; p.way[0] = Vec3(kAisle, 0, r == UnderRole::Dancer ? (i ? 1.3f : -0.9f) : (float)-from * 6.9f);
            }
        }
    }
    for (auto& q : m_all) {
        UnderPerson& p = *q;
        if (!p.aboard() || p.state != P::Working) continue;
        const Car& c = carNow(p.train, p.car, now);
        p.fit.sway = c.station < 0 ? 0.6f : 0.0f;
        if (p.role == UnderRole::Conductor) {
            const Vec3 r = inside(c, 1, 0, 0) - inside(c, 0, 0, 0);
            const float e = c.side ? (dot(c.out, r) > 0 ? 1.0f : -1.0f) : 1.0f;
            const float k = std::min(1.0f, 3.0f * f.dt);
            p.in.x = lerpf(p.in.x, e * 0.50f, k); p.inYaw = std::remainder(p.inYaw + std::remainder(e * HALF_PI - p.inYaw, TWO_PI) * k, TWO_PI);
            if (c.station >= 0 && c.door > 0.95f && now > p.next) {
                double left = 99;
                for (const Arrival& a : standing()) if (a.train == p.train) left = a.leaves - now;
                if (left < 5.0) { say(p, pick(kClosing, mix(p.seed, (uint32_t)(now / 30.0))), now, 2.4); p.next = now + 12.0; }
            }
        } else if (p.role == UnderRole::Dancer) {
            if (p.ways) strollIn(p, f.dt, 1.2f);
            else if (!p.level) { p.level = 1; p.next = now + 22.0; p.speed = 0; if (!p.part) say(p, pick(kShow, p.seed), now); }
            else if (p.level == 1) {
                p.act = FolkAct::Dance; p.speed = 0; p.inYaw += 0.4f * f.dt;
                sounds.push_back({ CityVoiceKind::Buckets, p.pos + Vec3(0, 1, 0), p.part ? 0.0f : 0.5f, 0x5B200000u + p.id });
                if (now > p.next) { p.level = 2; p.act = FolkAct::Stand; if (p.part) say(p, "Every little bit, folks. Even a smile. No, money.", now); p.ways = 1; p.way[0] = Vec3(kAisle, 0, -p.door * 6.9f); }
            } else p.level = 3;
        } else {
            strollIn(p, f.dt, c.station < 0 ? 0.42f : 0.0f);
            if (now > p.next) { say(p, p.role == UnderRole::Seller ? pick(kSells, f.rain > 0.2f ? 1u : mix(p.seed, (uint32_t)(p.seed & 7u))) : pick(kBegs, mix(p.seed, (uint32_t)p.part++)), now, 3.6); p.next = now + 6.5; }
        }
        // Through the end door into the next car, and out of sight.
        if (p.role != UnderRole::Conductor && !p.ways && (p.role != UnderRole::Dancer || p.level == 3)) p.state = P::Gone;
        p.pos = inside(c, p.in.x, 0, p.in.z);
        p.yaw = c.yaw + p.inYaw;
    }
}

void UnderRiders::staff(const UnderRidersFeed& f) {
    if (!m_hired) hire(f);
    for (size_t i = 0; i < m_all.size(); ++i) {
        UnderPerson& p = *m_all[i];
        if (p.state == P::Working && !p.aboard()) work(p, f);
        // Down here to walk about: once there, back to work.
    }
    perform(f);
}

} // namespace pm
