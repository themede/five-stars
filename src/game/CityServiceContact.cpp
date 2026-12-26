// CityServiceContact.cpp - what the rest of the game has of them: bodies to run into,
// something to brake for, lamps, engines. Apart from the driving, so that a test of
// that need not link the player's car.
#include "CityService.h"
#include "Pedestrian.h"
#include "Traffic.h"
#include "../audio/CitySound.h"
#include "../render/Renderer.h"
#include "../world/LandHeight.h"
#include "../vehicle/Chassis.h"
#include <algorithm>
#include <cmath>

namespace pm {

// ================================ solid =======================================
bool CityService::holdOff(Vehicle& v) {
    bool touched = false;
    const Vec3 c = v.position();
    for (const Box& b : m_boxes) {
        const FleetPose& p = b.pose;
        if (std::fabs(p.pos.x - c.x) > 16.0f || std::fabs(p.pos.z - c.z) > 16.0f) continue;
        ServiceUnit& u = m_units[(size_t)b.unit];
        if (!wagon::twoWheeler(u.kind)) { touched |= holdOffFleet(v, p); continue; }
        // Two wheels do not hold a car off: over it goes, and the car hardly feels it.
        if (std::fabs(c.y - v.spec.cgHeight - p.pos.y) > 1.2f) continue;
        const Vec3 f = rotate(v.rotation(), Vec3(0, 0, 1)), flat = normalizeSafe(Vec3(f.x, 0, f.z), Vec3(0, 0, 1));
        BoxTouch t;
        if (!boxesTouch(c, flat, 0.5f * v.spec.bodyLength, 0.5f * v.spec.bodyWidth, p.pos, p.forward(), p.halfLength, p.halfWidth, t)) continue;
        touched = true;
        const Vec3 rel = v.velocity() - p.forward() * p.speed;
        const float into = -dot(rel, t.normal);
        if (u.doing == ServiceDoing::Down) continue;            // lying: the wheels go over it slowly enough as it is
        if (into < 1.5f) { v.nudge(t.normal * std::min(t.depth, 0.2f)); continue; }
        const float share = p.mass / (p.mass + v.spec.mass);
        const Vec3 at(t.point.x, c.y, t.point.z);
        v.addImpulse(t.normal * (into * share * v.spec.mass), lerp(c, at, 0.2f));
        v.noteContact(at, t.normal, rel, 0.5f * p.mass * into * into, into, 0.4f);
        knock(b.unit, t.normal * (-into * (1.0f - share)));
    }
    return touched;
}

void CityService::knock(int unit, const Vec3& push) {
    if (unit < 0 || unit >= (int)m_units.size()) return;
    ServiceUnit& u = m_units[(size_t)unit];
    if (!wagon::twoWheeler(u.kind) || !u.out() || u.doing == ServiceDoing::Down) return;
    // It falls the way it is pushed, and slides on its side from where it was.
    const FleetPose p = [&] { FleetPose q; q.yaw = u.state.yaw; return q; }();
    const float side = dot(push, p.right());
    u.doing = ServiceDoing::Down;
    u.wait = 9.0f + 4.0f * rnd();
    u.fall = side >= 0.0f ? 1.0f : -1.0f;
    u.slide = push + p.forward() * u.ride.speed();
    u.hazards = u.siren = u.working = false;
    u.ride.ride.halt();
    m_stats.fallen++;
}

bool CityService::push(Vec3& feet, float radius) const {
    bool moved = false;
    for (const Box& b : m_boxes) {
        const FleetPose& p = b.pose;
        if (std::fabs(p.pos.x - feet.x) > 12.0f || std::fabs(p.pos.z - feet.z) > 12.0f) continue;
        if (feet.y > p.pos.y + p.height - 0.05f || feet.y + 1.7f < p.pos.y) continue;
        const Vec3 d = feet - p.pos, f = p.forward(), r = p.right();
        const float x = dot(d, r), z = dot(d, f), ox = p.halfWidth + radius - std::fabs(x), oz = p.halfLength + radius - std::fabs(z);
        if (ox <= 0.0f || oz <= 0.0f) continue;
        feet += ox < oz ? r * (x < 0 ? -ox : ox) : f * (z < 0 ? -oz : oz);
        moved = true;
    }
    return moved;
}

bool CityService::ray(const Vec3& from, const Vec3& dir, float most, ServiceHit& hit) const {
    hit = ServiceHit();
    hit.t = most;
    for (const Box& b : m_boxes) {
        const FleetPose& p = b.pose;
        // Clear of the road: a lorry's box begins at its axles.
        const float under = p.height > 1.5f ? 0.35f : 0.0f, hy = 0.5f * (p.height - under);
        const Quat q = Quat::rotY(p.yaw) * Quat::rotX(-p.pitch);
        const Vec3 axis[3] = { rotate(q, Vec3(1, 0, 0)), rotate(q, Vec3(0, 1, 0)), rotate(q, Vec3(0, 0, 1)) };
        const Vec3 o = from - (p.pos + axis[1] * (under + hy));
        const float half[3] = { p.halfWidth, hy, p.halfLength };
        float in = 0.0f, out = hit.t;
        Vec3 n;
        bool miss = false;
        for (int i = 0; i < 3 && !miss; ++i) {
            const float a = dot(o, axis[i]), v = dot(dir, axis[i]);
            if (std::fabs(v) < 1e-6f) { miss = std::fabs(a) > half[i]; continue; }
            float t0 = (-half[i] - a) / v, t1 = (half[i] - a) / v;
            const float sign = t0 < t1 ? -1.0f : 1.0f;
            if (t0 > t1) std::swap(t0, t1);
            if (t0 > in) { in = t0; n = axis[i] * sign; }
            out = std::min(out, t1);
            miss = in > out;
        }
        if (miss || in <= 0.0f) continue;                       // not from inside
        hit.unit = b.unit;
        hit.t = in;
        hit.point = from + dir * in;
        hit.normal = n;
        hit.rider = wagon::light(m_units[(size_t)b.unit].kind) && hit.point.y - p.pos.y > 0.85f;
    }
    return hit.unit >= 0;
}

// ================================ seen ========================================
// Traffic looks ahead with circles, and one round a bus reaches into the next lane. A
// long thing is a row of circles as wide as it is, each with its slice of the box.
void CityService::obstacles(std::vector<TrafficObstacle>& out) const {
    for (const Box& b : m_boxes) {
        const FleetPose& p = b.pose;
        const int n = std::max(1, (int)std::ceil(p.halfLength / std::max(p.halfWidth, 0.6f) - 0.2f));
        for (int i = 0; i < n; ++i) {
            TrafficObstacle o;
            const float half = p.halfLength / (float)n;
            o.fwd = p.forward();
            o.pos = p.pos + o.fwd * (-p.halfLength + half * (float)(2 * i + 1));
            o.vel = o.fwd * p.speed;
            o.radius = p.halfWidth;
            o.halfLength = half;
            o.halfWidth = p.halfWidth;
            o.vehicle = true;
            o.mass = p.mass;
            o.stays = m_units[(size_t)b.unit].doing == ServiceDoing::Standing && m_units[(size_t)b.unit].wait > 4.0f;
            out.push_back(o);
        }
    }
}

void CityService::senses(std::vector<VehicleSense>& out) const {
    for (const Box& b : m_boxes) {
        const FleetPose& p = b.pose;
        const ServiceUnit& u = m_units[(size_t)b.unit];
        VehicleSense s;
        s.pos = p.pos;
        s.fwd = p.forward();
        s.vel = s.bodyVel = s.fwd * p.speed;
        const float back = b.trailer ? lengthXZ(u.state.pos - p.pos) : 0.0f, at = u.ride.s() - back;
        const bool known = !u.ride.empty() && at > 0.0f && !u.standing();
        s.pred1 = known ? u.ride.at(at + p.speed) : p.pos + s.vel;
        s.pred2 = known ? u.ride.at(at + 2.0f * p.speed) : p.pos + s.vel * 2.0f;
        s.halfLength = p.halfLength;
        s.halfWidth = p.halfWidth;
        s.bumper = p.height > 2.2f ? 0.6f : 0.45f;
        s.blinker = (float)p.blinker;
        s.horn = u.siren;
        s.yawRate = u.ride.bend() * p.speed;
        out.push_back(s);
    }
}

// ================================ heard =======================================
void CityService::sounds(std::vector<CityCar>& cars, std::vector<CitySiren>& sirens) const {
    for (size_t i = 0; i < m_units.size(); ++i) {
        const ServiceUnit& u = m_units[i];
        if (!u.out()) continue;
        const Vec3 vel = u.ride.forward() * u.ride.speed();
        if (u.siren) sirens.push_back({ kSoundId + (int)i, u.state.pos + Vec3(0, 2.0f, 0), vel, u.kind == WagonKind::FireEngine ? 0 : u.kind == WagonKind::Ambulance ? 1 : 2 });
        CityEngine e;
        switch (u.kind) {
        case WagonKind::Courier: case WagonKind::Pedicab: case WagonKind::Carriage: continue;      // no engine
        case WagonKind::Motorcycle: case WagonKind::Scooter: e = CityEngine::Small; break;
        case WagonKind::PoliceCar: e = CityEngine::Eight; break;
        case WagonKind::PoliceVan: case WagonKind::Ambulance: case WagonKind::FoodTruck: e = CityEngine::Van; break;
        case WagonKind::SchoolBus: case WagonKind::Coach: e = CityEngine::Bus; break;
        default: e = CityEngine::Lorry; break;
        }
        CityCar c;
        c.id = kSoundId + (int)i;
        c.pos = u.state.pos + Vec3(0, 0.8f, 0);
        c.vel = vel;
        c.engine = e;
        // A hopper or a pump works the engine at a stand; so does pulling away.
        const bool pump = u.standing() && (u.kind == WagonKind::Refuse || u.kind == WagonKind::FireEngine);
        c.effort = pump && u.working ? 0.55f : u.state.brake ? 0.08f : 0.22f + 0.5f * saturate(1.0f - u.ride.speed() / 9.0f) * (u.ride.speed() > 0.3f ? 1.0f : 0.0f);
        c.honking = u.blockedFor > 5.0f && u.blockedFor < 5.7f && !u.siren;
        c.doors = u.standing() && u.working && (u.kind == WagonKind::SchoolBus || u.kind == WagonKind::Coach);
        cars.push_back(c);
    }
}

// ================================ lit =========================================
void CityService::lights(const Vec3& eye, float dim, int most, std::vector<PunctualLight>& out) const {
    // The nearest few, each with one beam for its two headlamps, and whoever flashes.
    struct Near { float d; const ServiceUnit* u; };
    Near near_[16];
    int n = 0;
    for (const ServiceUnit& u : m_units) {
        if (!u.out() || !(u.state.flash || (dim > 0.25f && u.doing != ServiceDoing::Down))) continue;
        const float d = lengthXZ(u.state.pos - eye) * (u.state.flash ? 0.6f : 1.0f);
        if (d > 95.0f) continue;
        int at = std::min(n, 15);
        if (n == 16 && near_[15].d <= d) continue;
        while (at > 0 && near_[at - 1].d > d) { near_[at] = near_[at - 1]; --at; }
        near_[at] = { d, &u };
        n = std::min(n + 1, 16);
    }
    for (int i = 0; i < n && most > 0; ++i) {
        const ServiceUnit& u = *near_[i].u;
        const WagonSize& z = wagonSize(u.kind);
        const Vec3 f = u.ride.forward();
        const float fade = saturate((95.0f - near_[i].d) / 30.0f);
        const int flash = u.state.flash ? wagonFlash(u.state.clock) : 0;
        if (flash) {
            const bool amber = !wagon::siren(u.kind) && u.kind != WagonKind::SchoolBus;
            PunctualLight l;
            l.position = u.state.pos + Vec3(0, u.kind == WagonKind::SchoolBus ? 2.9f : z.high + 0.35f, 0) + f * (z.half * 0.5f);
            l.range = 17.0f;
            l.color = amber ? Vec3(1.0f, 0.55f, 0.10f) : flash == 1 || u.kind == WagonKind::SchoolBus || u.kind == WagonKind::FireEngine ? Vec3(1.0f, 0.06f, 0.04f) : Vec3(0.10f, 0.22f, 1.0f);
            l.intensity = (wagon::siren(u.kind) ? 34.0f : 15.0f) * fade * (0.35f + 0.65f * dim);
            out.push_back(l);
            if (--most <= 0) return;
        }
        if (dim > 0.25f && u.doing != ServiceDoing::Down && u.kind != WagonKind::Carriage && u.kind != WagonKind::Pedicab) {
            const bool small = wagon::light(u.kind);
            PunctualLight l;
            const float grade = Land::gradeAt(u.state.pos.x, u.state.pos.z, f);
            l.position = u.state.pos + f * (z.half + 0.15f) + Vec3(0, (small ? 0.9f : 0.85f) + grade * (z.half + 0.15f), 0);
            l.direction = normalize(f + Vec3(0, -0.11f + grade, 0));
            l.range = u.kind == WagonKind::Courier ? 9.0f : 30.0f;
            l.innerDeg = 12.0f;
            l.outerDeg = small ? 27.0f : 38.0f;
            l.color = Vec3(1.0f, 0.90f, 0.74f);
            l.intensity = (u.kind == WagonKind::Courier ? 7.0f : small ? 45.0f : 85.0f) * dim * fade;
            l.sourceRadius = 0.08f;
            out.push_back(l);
            --most;
        }
    }
}

// ================================ making way ==================================
// Traffic puts its new cars where no other car of its own is, and does not look for ours.
// Whoever finds itself inside one of them, far enough off, is moved along its lane.
void CityService::unpick(Traffic& traffic, float dt) const {
    for (int i = 0; i < traffic.count(); ++i) {
        TrafficCar& c = traffic.car(i);
        if (c.wrecked()) continue;
        auto inside = [&](const Vec3& p, const Vec3& f, float more) {
            BoxTouch t;
            for (const Box& b : m_boxes)
                if (std::fabs(b.pose.pos.x - p.x) < 20.0f && std::fabs(b.pose.pos.z - p.z) < 20.0f && std::fabs(b.pose.pos.y - p.y) < 3.0f &&
                    boxesTouch(p, f, c.halfLength + more, c.halfWidth, b.pose.pos, b.pose.forward(), b.pose.halfLength, b.pose.halfWidth, t) && t.depth > 0.25f) return true;
            return false;
        };
        if (c.inJunction) {
            // Half way round a corner it points at whoever waits on the next road, and stands
            // there for ever: it looks straight ahead, not along its curve. Look for it.
            if (c.speed > 2.5f || c.holds) continue;
            bool open = true;
            for (float d = 0.0f; d < 5.0f && open; d += 1.6f) {
                const float s = c.s + d;
                const bool curve = s < c.conn.length || !c.nextLane.valid();
                const Vec3 p = curve ? c.conn.at(s) : m_net->lanePoint(c.nextLane, s - c.conn.length), f = curve ? c.conn.tangent(s) : m_net->laneDirAt(c.nextLane, s - c.conn.length);
                open = lengthXZ(p - m_viewer) > c.halfLength + 1.5f;
                for (const ServiceSeen& o : m_last) {
                    if (o.what == ServiceSeen::Car && o.index == i) continue;
                    BoxTouch t;
                    if (open && lengthSq(o.pos - p) < 160.0f && boxesTouch(p, f, c.halfLength + 0.3f, c.halfWidth, o.pos, o.fwd, o.half, o.wide, t)) open = false;
                }
            }
            if (open) c.speed = std::min(c.speed + 11.5f * dt, 2.6f);
            continue;
        }
        const float over = c.s + c.halfLength - m_net->laneLength(c.lane);
        // One of ours in there that finds this very car in its way.
        bool ours = false;
        if (over > -4.0f && c.speed < 0.3f)
            for (const ServiceUnit& u : m_units) ours = ours || (u.inside >= 0 && u.blockedBy == (int)ServiceSeen::Car * 1000 + i && u.blockedFor > 3.0f);
        if ((over > -0.2f || ours) && c.speed < 0.3f && c.state == DriveState::Cruise) {
            // Its nose is over the line, somebody half way across cannot pass for it, and it
            // will not go before that one has: each waits for the other. Back a little.
            bool held = ours, room = true;
            const Vec3 f = c.forward();
            for (const ServiceSeen& o : m_last) {
                if (o.what == ServiceSeen::Person || (o.what == ServiceSeen::Car && o.index == i)) continue;
                const Vec3 rel = o.pos - c.pos;
                if (lengthSq(rel) > 200.0f || std::fabs(rel.y) > 3.0f) continue;
                const float ahead = dot(rel, f), same = std::fabs(dot(o.fwd, f));
                if (ahead > 0.0f && same < 0.9f && lengthXZ(o.vel) < 0.3f && (o.what != ServiceSeen::Car || traffic.car(o.index).inJunction)) held = true;
                BoxTouch t;
                if (ahead < 0.0f && boxesTouch(c.pos - f * 0.1f, f, c.halfLength + 0.1f, c.halfWidth, o.pos, o.fwd, o.half, o.wide, t)) room = false;
            }
            if (held && room) { c.s -= 0.9f * dt; c.speed = 0.0f; }
        }
        if (c.clock < 4.5f && lengthXZ(c.pos - m_viewer) > 80.0f) {
            // Just put on the road, and at full speed: no faster than whoever is in front allows.
            const Vec3 f = c.forward(), r = c.right();
            for (const Box& b : m_boxes) {
                const Vec3 rel = b.pose.pos - c.pos;
                const float ahead = dot(rel, f), gap = ahead - c.halfLength - b.pose.halfLength;
                if (ahead < 0.0f || gap > 45.0f || std::fabs(Land::over(b.pose.pos) - Land::over(c.pos)) > 3.0f || std::fabs(dot(rel, r)) > c.halfWidth + b.pose.halfWidth + 0.3f) continue;
                const float vb = std::max(dot(b.pose.forward(), f), 0.0f) * b.pose.speed;
                c.speed = std::min(c.speed, std::sqrt(vb * vb + 7.0f * std::max(gap - 1.5f, 0.0f)));
            }
        }
        if (c.state == DriveState::Changing) {
            // Nor does it look beside itself for ours when it moves over: it thinks better of it.
            const Vec3 to = c.pos + m_net->laneRightAt(c.lane, c.s) * (c.changeTo - c.lateral);
            if (inside(to, c.forward(), 0.8f)) { c.state = DriveState::Cruise; c.targetIndex = c.lane.index; c.cooldown = 2.5f; c.blinker = 0.0f; c.nextLane = LaneRef(); }
            continue;
        }
        if (lengthXZ(c.pos - m_viewer) < 80.0f || !inside(c.pos, c.forward(), c.clock < 4.5f ? 2.0f : 0.0f)) continue;
        const float len = m_net->laneLength(c.lane);
        float best = 1e9f, to = -1.0f;
        for (float s = 5.0f; s < len - 9.0f; s += 5.0f) {
            if (std::fabs(s - c.s) > best) continue;
            const Vec3 p = m_net->lanePoint(c.lane, s);
            bool taken = lengthXZ(p - m_viewer) < 80.0f || inside(p, m_net->laneDirAt(c.lane, s), 7.0f);
            for (int k = 0; k < traffic.count() && !taken; ++k) taken = k != i && lengthSq(traffic.car(k).pos - p) < 100.0f;
            if (!taken) { best = std::fabs(s - c.s); to = s; }
        }
        if (to >= 0.0f) c.s = to;
    }
}

// Cars of the traffic look into a junction before they go, but only for each other. Those
// whose curve would meet one of ours in there are kept at the line until it is through.
void CityService::keepOut(Traffic& traffic, float dt) const {
    struct In { const ServiceUnit* u; const ServiceCross* c; float a, b; };
    std::vector<In> in;
    for (const ServiceUnit& u : m_units) {
        if (!u.out() || u.ride.empty() || u.doing == ServiceDoing::Down) continue;
        const std::vector<ServiceCross>& x = u.ride.crosses();
        const float here = u.ride.s();
        if (u.inside >= 0 && u.ride.next > 0 && x[(size_t)u.ride.next - 1].node == u.inside) {
            const ServiceCross& c = x[(size_t)u.ride.next - 1];
            in.push_back({ &u, &c, here - u.how.tail, std::max(c.out, here + u.how.half) + 1.0f });
        } else if (u.ride.next < (int)x.size()) {
            const ServiceCross& c = x[(size_t)u.ride.next];
            const float to = c.in - here - u.how.half;
            if (!u.gate && u.ride.speed() > 0.4f && to < 0.6f * u.ride.speed() + 0.5f) in.push_back({ &u, &c, here, c.out + 1.0f });
        }
    }
    if (in.empty()) return;
    for (int i = 0; i < traffic.count(); ++i) {
        TrafficCar& c = traffic.car(i);
        if (c.wrecked() || c.inJunction || !c.nextLane.valid()) continue;
        const float left = m_net->laneLength(c.lane) - c.s - c.halfLength;
        if (left > 26.0f || left < -1.2f) continue;
        const int node = m_net->nodeAhead(c.lane);
        for (const In& q : in) {
            if (q.c->node != node || (c.lane.link == q.c->wayIn / 2 && c.lane.dir == (q.c->wayIn & 1))) continue;
            bool meets = false;
            const float wide = c.halfWidth + q.u->how.wide + 0.5f;
            for (float s = q.a; s < q.b && !meets; s += 1.5f) {
                const Vec3 p = q.u->ride.at(s);
                for (float d = 0.0f; d < c.conn.length && !meets; d += 1.5f) meets = lengthSq(c.conn.at(d) - p) < wide * wide;
            }
            if (!meets) continue;
            const float room = left - 0.6f;
            if (room < c.speed * c.speed / 13.0f - 1.0f) break;          // too late for it to stop
            c.speed = std::max(0.0f, std::min(c.speed, std::sqrt(9.0f * std::max(room, 0.0f))) - (room < 0.4f ? 6.0f * dt : 0.0f));
            break;
        }
    }
}

// What a driver does who hears one coming: over to the side of the lane if it is behind,
// and not into the junction that it is about to cross.
void CityService::yield(Traffic& traffic, float dt) const {
    unpick(traffic, dt);
    keepOut(traffic, dt);
    const ServiceUnit* sirens[8];
    int n = 0;
    for (const ServiceUnit& u : m_units) if (u.siren && u.doing == ServiceDoing::Call && n < 8) sirens[n++] = &u;
    for (int i = 0; i < traffic.count(); ++i) {
        TrafficCar& c = traffic.car(i);
        if (c.state != DriveState::Cruise || c.inJunction) continue;
        float want = 0.0f;
        const float left = m_net->laneLength(c.lane) - c.s;
        const RoadLink& L = m_net->link(c.lane.link);
        for (int k = 0; k < n; ++k) {
            const ServiceUnit& u = *sirens[k];
            const Vec3 rel = c.pos - u.ride.pos(), f = u.ride.forward();
            if (lengthXZ(rel) > 90.0f || std::fabs(Land::over(c.pos) - Land::over(u.ride.pos())) > 3.0f) continue;
            const float ahead = dot(rel, f), side = std::fabs(rel.x * f.z - rel.z * f.x), same = dot(c.forward(), f);
            const bool meets = std::fabs(same) > 0.8f && side < 9.0f && ahead > -8.0f && ahead < 75.0f;
            if (meets && !L.fast()) {
                const float room = L.toSide() - c.halfWidth;
                const bool kerb = c.lane.index == L.lanes[c.lane.dir] - 1;
                if (same > 0.0f) {
                    want = L.lanes[c.lane.dir] < 2 ? room - 0.1f : kerb ? room - 0.2f : -(room - 0.05f);
                    if (left > 12.0f) c.speed = std::max(c.speed - 3.0f * dt, std::min(c.speed, 3.5f));
                } else if (L.lanes[c.lane.dir] < 2) want = room - 0.1f;
            }
            if (u.ride.next < (int)u.ride.crosses().size()) {
                const ServiceCross& x = u.ride.crosses()[(size_t)u.ride.next];
                const bool own = c.lane.link == x.wayIn / 2 && c.lane.dir == (x.wayIn & 1);
                if (!own && x.in - u.ride.s() < 48.0f && m_net->nodeAhead(c.lane) == x.node) {
                    const float room = left - c.halfLength - 0.8f;
                    if (room > c.speed * c.speed / 13.0f) c.speed = std::max(0.0f, std::min(c.speed, std::sqrt(9.0f * room)) - (room < 0.4f ? 6.0f * dt : 0.0f));
                }
            }
        }
        // Back in the middle by the time the junction's curve begins.
        const float most = clampf((left - 2.0f) * 0.09f, 0.0f, 2.0f);
        want = clampf(want, -most, most);
        const float rate = 0.35f + 0.10f * c.speed, was = c.lateral;
        c.lateral = clampf(was + clampf(want - was, -rate * dt, rate * dt), -most, most);
        c.lateralRate = dt > 0.0f ? (c.lateral - was) / dt : 0.0f;
    }
}

} // namespace pm
