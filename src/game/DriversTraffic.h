// =============================================================================
//  DriversTraffic.h - between Drivers and Traffic, once a frame. Include Traffic.h (with
//  the hooks) before it. Templates, so that Drivers itself does not have to know how a
//  TrafficCar is laid out.
//
//      drivers.obstacles(in);
//      driversSee(traffic, roads, feed.cars);  drivers.update(feed, dt);
//      driversTell(drivers, traffic);          driversFeet(drivers, traffic, in);
//      traffic.update(...);                    driversAfter(drivers, traffic, in);
// =============================================================================
#pragma once
#include "Drivers.h"
#include "CityEvents.h"
#include "../world/NyCars.h"
#include "../world/Roads.h"
#include <algorithm>
#include <cmath>

namespace pm {

constexpr int kDriverFeet = 0x2D0000;                        // TrafficObstacle::id of whoever got out: + number among figures()

inline DriverCarSort driverCarSort(int model) {
    if (model < 0) return DriverCarSort::Plain;
    const NyCarInfo& m = nyCarInfo((NyCarId)model);
    switch (m.sort) {
    case NyCarSort::Cab:    return DriverCarSort::Cab;
    case NyCarSort::Van:    return DriverCarSort::Van;
    case NyCarSort::Lorry:  return DriverCarSort::Lorry;
    case NyCarSort::Pickup: return DriverCarSort::Pickup;
    case NyCarSort::Sports: case NyCarSort::Open: return DriverCarSort::Sporty;
    case NyCarSort::Tall: case NyCarSort::Estate: return DriverCarSort::Family;
    case NyCarSort::Small:  return m.year < 2005 ? DriverCarSort::Old : DriverCarSort::Small;
    case NyCarSort::Large:  return m.len > 5.6f ? DriverCarSort::Limousine : m.year < 2000 ? DriverCarSort::Old : DriverCarSort::Smart;
    default:                return m.year < 2000 ? DriverCarSort::Old : DriverCarSort::Plain;
    }
}

template <class T> void driversSee(const T& t, const RoadNet& net, std::vector<DriverCar>& out) {
    const int n = t.count();
    out.resize((size_t)n);
    size_t k = 0;
    for (int i = 0; i < n; ++i) {
        const auto& c = t.car(i);
        if (c.stray) continue;                               // nobody is in it
        DriverCar& o = out[k++];
        if (o.id != c.id) { o = DriverCar(); o.id = c.id; o.sort = driverCarSort(c.model); }
        o.pos = c.pos; o.fwd = c.forward(); o.speed = c.speed; o.accel = c.accel; o.lateral = c.lateral;
        o.halfLength = c.halfLength; o.halfWidth = c.halfWidth; o.high = c.cgHeight;
        o.wrecked = c.wrecked(); o.inJunction = c.inJunction; o.changing = !o.wrecked && c.state != decltype(c.state)::Cruise;
        o.link = c.lane.link; o.dir = c.lane.dir; o.lane = c.lane.index; o.s = c.s;
        o.lanes = 1; o.left = 1e9f; o.limit = 13.0f; o.fast = o.narrow = false; o.room = 0.8f; o.node = c.node;
        if (c.lane.valid()) {
            const RoadLink& l = net.link(c.lane.link);
            o.lanes = l.lanes[c.lane.dir]; o.limit = l.speed; o.fast = l.fast(); o.room = l.toSide() - c.halfWidth; o.narrow = !o.fast && l.lanes[0] == 1 && l.lanes[1] == 1 && l.toSide() < 1.4f;
            if (!c.inJunction) { o.left = net.laneLength(c.lane) - c.s; o.node = net.nodeAhead(c.lane); }
        }
        o.turn = c.intentTurn; o.damage = c.damage; o.blockWait = c.blockWait; o.sees = c.sees;
    }
    out.resize(k);
}

template <class T> void driversTell(const Drivers& all, T& t) {
    for (int i = 0; i < t.count(); ++i) {
        auto& c = t.car(i);
        const Driver* d = all.driver(c.id);
        if (!d) continue;
        // Who they are, as Traffic counts it. Straight on what it was: a number that does not change costs nothing.
        const float was = c.temper;
        if (was != d->pace) { c.desiredSpeed *= was > 0.01f ? d->pace / was : 1.0f; c.temper = d->pace; }
        c.aggression = d->pushy; c.reckless = d->reckless && d->fright < 0.5f && c.speed > 7.0f;          // a late yellow is run at speed or not at all
        c.reaction = d->reaction;
        c.will = d->will;
    }
}

// Whoever stands beside a car is in the road for all the others.
// Not whoever stands at the side of a wreck: a wreck is a loose body, and would be knocked about by the one looking at its dent.
template <class T, class V> void driversFeet(const Drivers& all, const T& t, V& in) {
    int n = 0;
    for (const DriverFigure& f : all.figures()) {
        bool leans = false;
        for (int i = 0; i < t.count() && !leans; ++i) {
            const auto& c = t.car(i);
            if (!c.wrecked()) continue;
            const Vec3 rel = f.pos - c.pos, fw = c.forward();
            leans = std::fabs(rel.y) < 3.0f && std::fabs(dot(rel, fw)) < c.halfLength + 0.9f && std::fabs(rel.x * fw.z - rel.z * fw.x) < c.halfWidth + 0.9f;
        }
        if (leans) { ++n; continue; }
        typename V::value_type o;
        o.pos = f.pos; o.vel = Vec3(std::sin(f.yaw), 0, std::cos(f.yaw)) * f.speed; o.radius = 0.32f; o.id = kDriverFeet + n++;
        in.push_back(o);
    }
}

// `playerCar`: TrafficObstacle::id of the car he drives, `player`: of himself.
template <class T, class V> void driversAfter(Drivers& all, T& t, const V&, int playerCar = -2, int player = -2, float hisSpeed = 0.0f) {
    for (int i = 0; i < t.count(); ++i) {
        auto& c = t.car(i);
        const Driver* d = all.driver(c.id);
        if (!d) continue;
        // Traffic honks at anybody in the way. Whether this one would is theirs to say.
        if (c.horn > 0.0f && driverWays(d->kind).horn < 0.10f) c.horn = 0.0f;
        c.horn = std::max(c.horn, d->honk);
        if (c.wrecked()) continue;
        if (d->hazard > 0.0f) c.blinker = 2.0f;
        else if (d->blink > -8.0f && !c.inJunction && c.state == decltype(c.state)::Cruise) c.blinker = d->blink;
    }
    for (const auto& m : t.impacts()) {
        if (m.car < 0 || m.car >= t.count()) continue;
        const auto& c = t.car(m.car);
        if (m.other >= 0 && m.other < t.count()) { if (m.speed > 1.0f) all.crash(c.id, t.car(m.other).id, m.point, m.speed); }
        else if (m.obstacleId == playerCar && m.speed > 0.6f) all.bump(c.id, m.point, m.speed, c.wrecked(), hisSpeed < 0.35f * c.speed);
        else if (m.obstacleId == player && m.speed > 1.0f) all.bump(c.id, m.point, m.speed, false, true);
        else if (m.obstacleId < 0) all.crash(c.id, 0, m.point, m.speed);
    }
}

// Whoever got out, for EventsDraw: one of the townsfolk who would drive such a car.
inline EventPerson driverPerson(const DriverFigure& f) {
    static const char* const cast[kDriverKinds][2] = {
        { "in a cap", "from the islands" }, { "the courier", "the docker" }, { "a grandfather", "going to church" }, { "the student", "with headphones" }, { "the junior", "the analyst" }, { "in denim", "off to a party" },
        { "the tourist", "the tourist's wife" }, { "the night owl", "the bass player" }, { "a mother", "a father" }, { "the partner", "in a dinner jacket" }, { "the broker", "the designer" }, { "the librarian", "in a yellow mac" },
        { "the regular", "with a cane once" }, { "the nurse", "on the night shift" }, { "the mechanic", "the builder" }, { "the banker", "the broker" }, { "the programmer", "the student of art" }, { "the singer", "the drummer" },
        { "the professor", "the deacon" }, { "a grandmother", "the florist" }, { "in a turban", "in a kurta" }, { "with groceries", "the barber" }, { "the night owl", "with a mop" }, { "the big man", "all in black" } };
    EventPerson p;
    p.pos = f.pos; p.yaw = f.yaw; p.seed = f.seed; p.travel = f.travel; p.speed = f.speed;
    p.member = cast[(int)f.kind][(f.seed >> 7) & 1u];
    p.settle = saturate(f.since / 0.35f);
    switch (f.stance) {
    case DriverStance::Walk:      p.pose = f.speed > 2.4f ? EventPose::Run : EventPose::Walk; break;
    case DriverStance::Shout:     p.pose = EventPose::Shout; break;
    case DriverStance::Hips:      p.act = FolkAct::OnHips; break;
    case DriverStance::Folded: case DriverStance::HeadShake: p.act = FolkAct::ArmsFolded; break;
    case DriverStance::Call:      p.act = FolkAct::Call; break;
    case DriverStance::Photo:     p.act = FolkAct::Photo; break;
    case DriverStance::Papers:    p.act = FolkAct::Paper; break;
    case DriverStance::Kneel:     p.act = FolkAct::Kneel; break;
    case DriverStance::Wave:      p.pose = EventPose::Signal; break;
    case DriverStance::Talk:      p.act = FolkAct::Talk; break;
    }
    return p;
}

} // namespace pm
