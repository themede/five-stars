// CityServiceDrive.cpp - how one of them drives: what is in its way, who goes first at
// a junction, when a lane is free, and where its trailer is after that.
#include "CityService.h"
#include "Traffic.h"
#include "../world/LandHeight.h"
#include "../world/NewYork.h"
#include <algorithm>
#include <cmath>

namespace pm {

namespace {
Vec3 rightOf(const Vec3& f) { return Vec3(f.z, 0, -f.x); }
// How much higher one is than the other, the hill they both stand on left out.
float levels(const Vec3& a, const Vec3& b) { return std::fabs(Land::over(a) - Land::over(b)); }
// How fast one may be going now to stand after `room` metres.
float stopIn(float room, float brake) { return room <= 0.0f ? 0.0f : std::sqrt(1.6f * brake * room); }
}

// ================================ who is where ================================
void CityService::seePerson(const Vec3& at, const Vec3& vel) {
    ServiceSeen s;
    s.pos = at; s.vel = vel;
    m_seen.push_back(s);
}
void CityService::seeCar(const Vec3& at, const Vec3& vel, const Vec3& fwd, float half, float wide) {
    ServiceSeen s;
    s.pos = at; s.vel = vel; s.fwd = normalizeSafe(Vec3(fwd.x, 0, fwd.z), Vec3(0, 0, 1)); s.half = half; s.wide = wide;
    s.what = ServiceSeen::Other;
    s.parked = lengthXZ(vel) < 0.2f;
    m_seen.push_back(s);
}
void CityService::seeTraffic(const Traffic& t) {
    m_traffic = &t;
    for (int i = 0; i < t.count(); ++i) {
        const TrafficCar& c = t.car(i);
        ServiceSeen s;
        s.pos = c.pos - Vec3(0, c.cgHeight, 0); s.fwd = c.forward(); s.vel = c.wrecked() ? c.vel : s.fwd * c.speed;
        s.half = c.halfLength; s.wide = c.halfWidth; s.what = ServiceSeen::Car; s.index = i; s.parked = c.wrecked();
        m_seen.push_back(s);
    }
}
void CityService::seeFleet(const CityFleet& f) {
    m_fleet = &f;
    for (size_t i = 0; i < f.poses().size(); ++i) {
        const FleetPose& p = f.poses()[i];
        if (p.pos.y < -100.0f) continue;
        ServiceSeen s;
        s.pos = p.pos; s.fwd = p.forward(); s.vel = s.fwd * p.speed; s.half = p.halfLength; s.wide = p.halfWidth;
        s.what = ServiceSeen::Bus; s.index = (int)i;
        s.parked = i == 0 ? f.cab().arrived() : f.buses()[i - 1].atStop && f.buses()[i - 1].wait > 2.0f;
        m_seen.push_back(s);
    }
}

// Who that is, in one number. Somebody without a number of their own counts as nought of
// their kind: less one it would read as the last of the kind before.
static int numberOf(const ServiceSeen& o) { return (int)o.what * 1000 + std::max(o.index, 0); }

void CityService::box(const ServiceUnit& u, int i) {
    const WagonSize& z = wagonSize(u.kind);
    Box b;
    b.unit = i; b.trailer = false;
    FleetPose& p = b.pose;
    p.pos = u.state.pos; p.yaw = u.state.yaw; p.pitch = u.state.pitch; p.speed = u.ride.speed(); p.spin = u.state.spin;
    p.halfLength = z.half; p.halfWidth = z.wide; p.height = z.high; p.mass = z.mass;
    p.kind = FleetKind::Bus; p.braking = u.state.brake; p.doors = u.working;
    p.blinker = u.state.left == u.state.right ? 0 : u.state.left ? -1 : 1;
    if (u.doing == ServiceDoing::Down) { p.height = 0.7f; p.halfWidth = 0.55f; }
    m_boxes.push_back(b);
    if (!u.towing()) return;
    const wagon::Hitch h = wagon::hitch(u.kind);
    b.trailer = true;
    p.yaw = u.state.tyaw; p.pitch = u.state.tpitch;
    p.halfLength = 0.5f * (h.fore + h.aft); p.halfWidth = h.wide; p.height = h.high;
    p.pos = u.state.tpos - p.forward() * (0.5f * (h.aft - h.fore));
    m_boxes.push_back(b);
}

void CityService::look() {
    m_boxes.clear();
    for (size_t i = 0; i < m_units.size(); ++i)
        if (m_units[i].out()) box(m_units[i], (int)i);
    for (const Box& b : m_boxes) {
        const ServiceUnit& u = m_units[(size_t)b.unit];
        ServiceSeen s;
        s.pos = b.pose.pos; s.fwd = b.pose.forward(); s.vel = s.fwd * b.pose.speed; s.half = b.pose.halfLength; s.wide = b.pose.halfWidth;
        s.what = ServiceSeen::Service; s.index = b.unit; s.behind = b.trailer;
        s.parked = u.standing() && u.stood > 1.0f;
        s.siren = u.siren;
        m_seen.push_back(s);
    }
}

// Where it will be in `t` seconds if it goes on as it does. Only its own module knows
// the way a car will turn, so each is asked.
Vec3 CityService::later(const ServiceSeen& o, float t) const {
    const float v = lengthXZ(o.vel);
    if (o.what == ServiceSeen::Car && m_traffic) return m_traffic->predict(o.index, t) - Vec3(0, m_traffic->car(o.index).cgHeight, 0);
    if (o.what == ServiceSeen::Bus && o.index > 0 && m_fleet) return m_fleet->buses()[(size_t)o.index - 1].ride.aheadAt(v * t);
    if (o.what == ServiceSeen::Service) {
        const ServiceUnit& u = m_units[(size_t)o.index];
        if (!u.ride.empty()) {
            const float back = o.behind ? lengthXZ(u.state.pos - o.pos) : 0.0f, s = u.ride.s() + v * t - back;
            if (s > 0.0f || !o.behind) return u.ride.at(s);
        }
    }
    return o.pos + o.vel * t;
}

// ================================ junctions ===================================
// Lights keep the two roads apart; what is left is whoever turns across the others, and
// whoever is still in there. Nobody goes in who would meet somebody, or who could not
// get out again on the far side.
bool CityService::mayEnter(ServiceUnit& u, const ServiceCross& c) {
    const RoadNode& N = m_net->node(c.node);
    const Vec3 mid = N.pos + Vec3(0, Land::streetAt(N.pos.x, N.pos.z), 0);
    const float v = u.ride.speed(), here = u.ride.s(), tail = u.how.tail;
    const bool light = wagon::light(u.kind), patient = u.held < 9.0f;
    if (!N.freeFlow && !u.siren && u.blocked > c.in - 1.0f && u.blocked < c.out + u.how.half + tail + 1.0f && u.held < 40.0f) { u.gateBy = u.blockedBy; return false; }
    if (u.held > 30.0f) return true;                     // the one in the way is not going to go: creep, and look
    if (c.turn && u.towing() && !sweeps(u, c)) return false;
    const Light mine = m_net->light(c.node, c.wayIn / 2);
    const bool lit = N.signalled;
    if (N.freeFlow && !c.merge) return true;

    const int rank = u.siren ? 9 : c.turn == 0 ? 3 : c.turn > 0 ? 2 : 1;
    const Vec3 in = m_roads.dir(c.wayIn, m_roads.length(c.wayIn));
    // How soon it is how far: up to the speed the corner allows.
    const float pace = std::max(std::min(c.turn == 0 ? 9.0f : c.turn < 0 ? 5.5f : 4.2f, u.how.top), 1.0f), acc = 0.8f * u.how.accel;
    auto gone = [&](float t) {
        if (v >= pace) return v * t;
        const float up = (pace - v) / acc;
        return t < up ? v * t + 0.5f * acc * t * t : v * up + 0.5f * acc * up * up + pace * (t - up);
    };
    const float reach = c.out + tail - here;
    const int parts = u.towing() ? 2 : 1;
    const Vec3 fwd = u.ride.forward();
    for (int k : m_near) {
        const ServiceSeen& o = m_seen[(size_t)k];
        if (o.what == ServiceSeen::Person || o.parked) continue;
        const float vo = lengthXZ(o.vel), off = lengthXZ(o.pos - N.pos);
        if (off > 14.0f + 5.0f * std::max(vo, 4.0f)) continue;
        const Vec3 rel = o.pos - u.ride.pos();
        const float ahead = dot(rel, fwd), side = dot(rel, rightOf(fwd));
        if (ahead < -u.how.half && std::fabs(side) < 1.6f) continue;            // behind: it will wait
        bool in_ = off < N.radius + o.half - 1.0f;
        float its_ = o.what == ServiceSeen::Service ? m_units[(size_t)o.index].insideTill : 0.0f;      // where it is out again
        if (o.what == ServiceSeen::Car && m_traffic) {
            const TrafficCar& t = m_traffic->car(o.index);
            in_ = t.inJunction && t.node == c.node;
            const bool same = t.lane.link == c.wayIn / 2 && t.lane.dir == (c.wayIn & 1);
            if (same) continue;                                                 // in front, or beside and going its own way
            if (!in_) {
                if (t.inJunction || m_net->nodeAhead(t.lane) != c.node) continue;
                if (lit && m_net->light(c.node, t.lane.link) == Light::Red) continue;
                if (lit && !u.siren && rank > 1 && !light) continue;       // they give way to us
            }
        } else if (o.what == ServiceSeen::Service) {
            const ServiceUnit& w = m_units[(size_t)o.index];
            if (&w == &u) continue;
            in_ = w.inside == c.node;
            if (!in_) {
                if (w.standing() || w.ride.next >= (int)w.ride.crosses().size()) continue;
                const ServiceCross& d = w.ride.crosses()[(size_t)w.ride.next];
                if (d.node != c.node || d.in - w.ride.s() > 45.0f) continue;
                if (!w.siren && lit && m_net->light(c.node, d.wayIn / 2) == Light::Red) continue;
                if (w.gate && vo < 0.5f) continue;                              // it is waiting itself
                const int its = w.siren ? 9 : d.turn == 0 ? 3 : d.turn > 0 ? 2 : 1;
                if (its < rank || (its == rank && o.index > indexOf(u))) continue;
                // At the line already and rolling, or too fast to stop there: as good as inside.
                if (!w.gate && vo > 0.5f && d.in - w.ride.s() - w.how.half < std::max(9.0f, 2.3f * vo)) { in_ = true; its_ = d.out; }
            }
        } else if (!in_) {
            // A bus, or the player: they go where they go.
            const bool across = std::fabs(dot(o.fwd, in)) < 0.5f;
            if (vo < 0.5f || (lit && across && mine == Light::Green && o.what == ServiceSeen::Bus)) continue;
            if (dot(N.pos - o.pos, o.fwd) < 0.0f) continue;
            if (lit && rank > 1 && !light && !u.siren) continue;
        }
        if (in_ && o.what != ServiceSeen::Other) {
            // It has all of its way through to itself, however slow it is about it.
            bool meets = false;
            const float wide = o.wide + u.how.wide + 0.35f + (o.half > 3.2f ? 0.35f : 0.0f) + (u.how.half > 3.2f ? 0.35f : 0.0f);       // long ones swing out
            for (float d = 0.0f; d < 40.0f && !meets; d += 1.5f) {
                Vec3 p;
                if (o.what == ServiceSeen::Car) {
                    const TrafficCar& t = m_traffic->car(o.index);
                    if (t.s + d > t.conn.length + t.halfLength) break;
                    p = t.s + d < t.conn.length ? t.conn.at(t.s + d) : t.conn.at(t.conn.length) + t.conn.tangent(t.conn.length) * (t.s + d - t.conn.length);
                } else if (o.what == ServiceSeen::Service) {
                    const ServiceUnit& w = m_units[(size_t)o.index];
                    if (w.ride.s() - w.how.tail + d > its_ + w.how.half) break;
                    p = w.ride.at(w.ride.s() - (o.behind ? w.how.tail : w.how.half) + d);
                } else p = o.index > 0 ? m_fleet->buses()[(size_t)o.index - 1].ride.aheadAt(d - o.half) : o.pos + o.fwd * (d - o.half);
                if (lengthSq(p - mid) > sq(N.radius + 14.0f)) continue;
                for (float s = c.in; s < c.out + u.how.half && !meets; s += 1.5f) meets = lengthSq(u.ride.at(s) - p) < wide * wide;
            }
            if (meets) { u.gateBy = numberOf(o); return false; }
            continue;
        }
        if (!in_ && !patient && !u.siren) continue;
        Vec3 was = o.pos;
        const float late = in_ ? 0.0f : 0.5f;                       // nobody keeps time to the second
        for (float t = 0.0f; t < 14.0f; t += 0.4f) {
            const float x = gone(t);
            if (x > reach) break;
            const Vec3 p = later(o, t), step = p - was;
            const Vec3 f = lengthXZ(step) > 0.15f ? normalizeSafe(Vec3(step.x, 0, step.z), o.fwd) : o.fwd;
            was = p;
            if (levels(p, u.ride.pos()) > 2.5f) continue;
            for (int part = 0; part < parts; ++part) {
                const float at = here + x - (part ? 0.5f * (tail + u.how.half) : 0.0f);
                BoxTouch touch;
                if (boxesTouch(u.ride.at(at), u.ride.dirAt(at), u.how.half + 0.5f, u.how.wide + 0.2f, p, f, o.half + 0.4f + late * vo, o.wide + 0.2f, touch)) { u.gateBy = numberOf(o); return false; }
            }
        }
    }
    return true;
}

// Is there room for what a trailer cuts off a corner, and for where a long nose swings
// out, as things stand there now?
bool CityService::sweeps(ServiceUnit& u, const ServiceCross& c) const {
    const bool tows = u.towing();
    const wagon::Hitch h = tows ? wagon::hitch(u.kind) : wagon::Hitch();
    const float half = 0.5f * (h.fore + h.aft), end = std::min(c.out + u.how.tail + 2.0f, u.ride.end());
    for (int k : m_near) {
        const ServiceSeen& o = m_seen[(size_t)k];
        if (o.what == ServiceSeen::Person || lengthXZ(o.vel) > 1.0f || levels(o.pos, u.ride.pos()) > 2.5f) continue;
        for (float s = c.in + 2.0f; s < end; s += 2.0f) {
            BoxTouch n;
            if (boxesTouch(u.ride.at(s), u.ride.dirAt(s), u.how.half, u.how.wide + 0.05f, o.pos, o.fwd, o.half, o.wide, n)) { u.gateBy = numberOf(o); return false; }
            if (!tows) continue;
            const float in = clampf((s - c.in) / 6.0f, 0.0f, 1.0f) * clampf((c.out + u.how.tail - s) / 10.0f, 0.0f, 1.0f);
            const Vec3 f = u.ride.dirAt(s), p = u.ride.at(s) + rightOf(f) * (2.0f * in * (float)c.turn);
            BoxTouch t;
            if (boxesTouch(p, f, half, h.wide + 0.25f, o.pos, o.fwd, o.half, o.wide, t)) { u.gateBy = numberOf(o); return false; }
        }
    }
    return true;
}

// ================================ lanes =======================================
// Is there room beside for a body like this one, `off` from the line?
bool CityService::laneFree(const ServiceUnit& u, float off, float patience) const {
    const float here = u.ride.s(), v = u.ride.speed(), over = off - u.ride.offAt(here);
    const Vec3 p = u.ride.pos(), f = u.ride.forward(), r = rightOf(f);
    const float look = patience > 14.0f ? 0.6f : patience > 6.0f ? 1.2f : 2.2f;
    for (int k : m_near) {
        const ServiceSeen& o = m_seen[(size_t)k];
        if (o.what == ServiceSeen::Service && o.index == indexOf(u)) continue;
        const Vec3 rel = o.pos - p;
        if (levels(o.pos, p) > 2.5f) continue;
        const float along = dot(rel, f), side = dot(rel, r) - over;
        const float fa = std::fabs(dot(o.fwd, f)), fs = std::fabs(dot(o.fwd, r)), ra = o.half * fa + o.wide * fs, rs = o.half * fs + o.wide * fa;
        if (std::fabs(side) > u.how.wide + rs + 0.25f) continue;
        const float vo = dot(o.vel, f);
        const float front = u.how.half + ra + 2.5f + std::max(v - vo, 0.0f) * (vo < -1.0f ? 5.0f : 1.6f);
        const float back = u.how.tail + ra + 1.2f + std::max(vo - v, 0.0f) * look;
        if (along < front && along > -back) return false;
    }
    return true;
}

// Room for a step backwards. Of those in m_near, like laneFree().
bool CityService::clearBehind(const ServiceUnit& u) const {
    const Vec3 fwd = u.ride.forward(), tail = u.ride.pos() - fwd * (u.how.half + 1.4f);
    for (int k : m_near) {
        const ServiceSeen& o = m_seen[(size_t)k];
        if (o.what == ServiceSeen::Service && o.index == indexOf(u)) continue;
        BoxTouch t;
        if (boxesTouch(tail, fwd, 1.4f, u.how.wide + 0.2f, o.pos, o.fwd, o.half + 0.5f * lengthXZ(o.vel), o.wide, t)) return false;
    }
    return true;
}

// Something that will stand there for a while. Round it, if the road has room.
void CityService::goRound(ServiceUnit& u, const ServiceSeen& o, float gap) {
    const float here = u.ride.s(), front = here + u.how.half;
    const int way = u.ride.wayNow() >= 0 ? u.ride.wayNow() : m_roads.wayAt(u.ride.pos(), u.ride.forward());
    if (way < 0) return;
    const RoadLink& L = m_net->link(way / 2);
    const float limit = u.ride.next < (int)u.ride.crosses().size() ? u.ride.crosses()[(size_t)u.ride.next].in : u.ride.end();
    const Vec3 base = u.ride.baseAt(u.blocked + o.half), f = u.ride.dirAt(u.blocked), r = rightOf(f);
    const float mid = dot(o.pos - base, r), rs = o.half * std::fabs(dot(o.fwd, r)) + o.wide * std::fabs(dot(o.fwd, f));
    const float now = u.ride.offAt(front);
    float off = 0.0f;
    const bool two = L.lanes[way & 1] > 1;
    const float edge = L.toSide() - u.how.wide;
    const float beside = mid - rs - u.how.wide - 0.38f;             // just past its left side
    if (beside > (two ? -L.laneWidth - edge : -edge - (u.siren ? 2.0f : 0.15f)) && (wagon::twoWheeler(u.kind) || u.siren)) off = beside;
    else if (two && now > -0.5f * L.laneWidth) off = -L.laneWidth;
    else if (two) off = 0.0f;
    else return;
    if (std::fabs(off - now) < 0.3f) return;
    const float ramp = clampf(gap - 0.8f, 0.0f, u.how.half > 3.5f ? 13.0f : 9.0f);
    if (ramp < std::min(1.1f * std::fabs(off - now) + 0.4f * u.how.half, 9.0f)) { u.tight = true; return; }
    const float past = u.blocked + 2.0f * o.half + u.how.tail + u.how.half + 2.0f;
    if (u.blocked > limit - 2.0f) return;
    if (!laneFree(u, off, u.blockedFor)) return;
    if (past + ramp > u.ride.end() - u.how.half) return;
    u.ride.detour(front + 0.3f, past, off, ramp);
    u.blockedFor = 0.0f;
}

// ================================ one of them =================================
void CityService::drive(ServiceUnit& u, float dt) {
    ServiceRider& r = u.ride;
    const float v = r.speed(), here = r.s(), front = here + u.how.half, brake = u.how.brake;
    const int self = indexOf(u);
    const float stop = v * v / (1.6f * brake);
    const float reach = 14.0f + 1.2f * v + stop;

    // Whoever is near enough to matter.
    m_near.clear();
    const Vec3 p = r.pos();
    const float wide_ = std::max(reach + u.how.half, 62.0f);
    for (size_t i = 0; i < m_seen.size(); ++i) {
        const ServiceSeen& o = m_seen[i];
        const float dx = o.pos.x - p.x, dz = o.pos.z - p.z, far_ = o.what == ServiceSeen::Person ? reach : wide_;
        if (dx > far_ || dx < -far_ || dz > far_ || dz < -far_ || levels(o.pos, p) > 4.0f) continue;
        if (o.what == ServiceSeen::Service && (o.index == self || (u.pastFor > dt && o.index == u.past))) continue;
        m_near.push_back((int)i);
    }

    // ---- the nearest thing in the way ----------------------------------------
    float most = u.how.top;
    // Round a corner the ends of a long one are not on the line that its middle follows.
    const bool turning = u.inside >= 0 && r.next > 0 && r.crosses()[(size_t)r.next - 1].turn != 0 && !wagon::twoWheeler(u.kind);
    float margin = (wagon::twoWheeler(u.kind) ? 0.10f : u.siren ? 0.18f : 0.28f) + (turning ? 0.30f : 0.0f);
    // Two that stand nose to flank would do so for ever: after a while it squeezes by.
    if (u.blockedFor > 6.0f && u.blocked - front < 4.0f) u.squeeze = 5.0f;
    u.squeeze = std::max(u.squeeze - dt, 0.0f);
    if (u.blockedFor > 25.0f && u.blocked - front < (u.inside >= 0 ? 3.0f : 1.2f)) u.squeeze = 14.0f;
    if (u.squeeze > 5.0f) margin = -0.4f;                              // rather a scratch than a junction shut for good
    else if (u.squeeze > 0.0f) margin = turning ? 0.18f : 0.04f;
    // And if they have got their corners into each other after all, one has to give in.
    if (u.blockedFor > 14.0f && u.blocked - front < 1.5f) u.apart = 6.0f;
    u.apart = std::max(u.apart - dt, 0.0f);
    // Two of ours, each in the other's way, and neither can back out: one goes, scratch or not.
    if (u.stuck > 20.0f && u.blockedBy / 1000 == (int)ServiceSeen::Service) {
        const int k = u.blockedBy % 1000;
        const ServiceUnit& w = m_units[(size_t)k];
        if (self < k && w.stuck > 20.0f && w.blockedBy == (int)ServiceSeen::Service * 1000 + self) { u.past = k; u.pastFor = 9.0f; }
    }
    u.pastFor = std::max(u.pastFor - dt, 0.0f);
    const ServiceSeen* block = nullptr;
    const ServiceSeen* chased = nullptr;                              // by a siren
    u.blocked = 1e9f;
    float till = front + reach;
    if (r.next < (int)r.crosses().size()) till = std::max(till, std::min(r.crosses()[(size_t)r.next].out + 2.0f * u.how.tail + 4.0f, front + 60.0f));
    const Vec3 fwd = r.forward();
    const bool keeps = std::fabs(r.offAt(front + 3.0f) - r.offAt(here)) < 0.3f && dot(r.dirAt(front), fwd) > 0.97f;      // its place in the lane
    for (int k : m_near) {
        const ServiceSeen& o = m_seen[(size_t)k];
        const float vo = lengthXZ(o.vel), same = dot(o.fwd, fwd);
        const Vec3 rel = o.pos - p;
        const float ahead = dot(rel, fwd), beside = std::fabs(dot(rel, rightOf(fwd)));
        if (o.siren && !u.siren && same > 0.7f && ahead < 0.0f && ahead > -65.0f && beside < 9.0f) chased = &o;
        if (ahead < -(u.how.half + o.half) && vo < 0.5f) continue;
        BoxTouch caught;
        if (u.apart > 0.0f && boxesTouch(p, fwd, u.how.half, u.how.wide, o.pos, o.fwd, o.half, o.wide, caught)) continue;
        // Whoever leans on us from the side is not in front, whatever the boxes say.
        if (o.what != ServiceSeen::Person && keeps && ahead < 0.6f * u.how.half && beside > 0.5f * u.how.wide + 0.4f && same > 0.6f) continue;
        // Two riders abreast, and the lines come together: the one that is behind lets the other go.
        if (o.what == ServiceSeen::Service && wagon::twoWheeler(u.kind) && wagon::twoWheeler(m_units[(size_t)o.index].kind) && same > 0.6f && beside < o.wide + u.how.wide + 0.35f && std::fabs(ahead) < o.half + u.how.half && (ahead > 0.05f || (ahead > -0.05f && o.index < self)))
            most = std::min(most, 0.6f * vo);
        Vec3 at = o.pos;
        float half = o.half, wide = o.wide, room = margin;
        if (o.what == ServiceSeen::Service && !o.behind && same > 0.9f) {
            // Whoever is on the way over has both lanes until it is there.
            const ServiceRider& w = m_units[(size_t)o.index].ride;
            for (const ServiceRider::Change& c : w.changes)
                if (c.clear && c.b > w.s() && c.a < w.s() + o.half) {
                    const float over = c.to - w.offAt(w.s());
                    at += rightOf(o.fwd) * (0.5f * over);
                    wide += 0.5f * std::fabs(over);
                    break;
                }
        }
        if (o.what == ServiceSeen::Service && same > 0.9f && m_units[(size_t)o.index].towing()) {
            // A long one that is about to turn right from the inner lane needs the outer one too.
            const ServiceUnit& w = m_units[(size_t)o.index];
            if (w.ride.next < (int)w.ride.crosses().size() && w.ride.crosses()[(size_t)w.ride.next].turn > 0 && w.ride.crosses()[(size_t)w.ride.next].in - w.ride.s() < 30.0f) wide += 2.2f;
        }
        if (o.what == ServiceSeen::Person) {
            // Whoever walks is where they will be in a second, too.
            if (vo > 0.3f) { at += o.vel * 0.6f; half += 0.6f * vo; }
            room = 0.25f;
        } else if (vo > 1.0f && std::fabs(same) < 0.8f) { at += o.vel * 0.45f; half += 0.45f * vo; }        // coming across
        Vec3 of = o.fwd;
        if (o.what == ServiceSeen::Person && vo > 0.3f) of = o.vel / std::max(length(o.vel), 0.01f);
        float s = r.meets(at, of, half, wide, front - 0.4f, std::min(till, u.blocked), u.how.wide + room);
        // It begins behind our middle: beside, not in front, unless the way goes on into it.
        if (s < here && s > -1e8f) s = r.meets(at, of, half, wide, front + 1.0f, std::min(till, u.blocked), u.how.wide + std::min(room, 0.12f));
        if (s < u.blocked) { u.blocked = s; block = &o; u.blockedBy = numberOf(o); }
    }
    if (block) {
        const float gap = u.blocked - front, vb = std::max(dot(block->vel, r.dirAt(u.blocked)), 0.0f);
        const bool stands = lengthXZ(block->vel) < 0.3f;
        const bool round = block->parked || (stands && ((u.siren && u.blockedFor > 0.8f) || u.blockedFor > 28.0f));
        u.blockedFor = stands && gap < 26.0f ? u.blockedFor + dt : 0.0f;
        // For somebody who has to be gone round, stop with room to pull out.
        const float keep = block->parked && block->what != ServiceSeen::Person ? (u.how.half > 3.5f ? 9.0f : wagon::twoWheeler(u.kind) ? 5.0f : 6.5f) : u.how.gap;
        const float room = gap - std::min(keep, std::max(u.how.gap, gap - 0.5f)) - 0.35f * v;
        most = std::min(most, room > 0.0f ? std::sqrt(vb * vb + 1.6f * brake * room) : std::max(vb + 0.8f * room, 0.0f));
        if (gap < 1.0f && vb < 0.5f) most = 0.0f;
        // Two sirens head on in the middle of the road: each back to its own side.
        if (u.siren && block->siren && gap < 30.0f && dot(block->fwd, fwd) < -0.8f && r.offAt(front + 2.0f) < -0.4f) r.detour(front + 0.3f, u.blocked + 25.0f, 0.2f, clampf(0.5f * gap, 5.0f, 12.0f));
        u.tight = false;
        if (round && gap < 26.0f) goRound(u, *block, gap);
        // Nose to nose with a car that cannot back out of its turn: we can.
        if (block->what == ServiceSeen::Car && !block->parked && u.stuck > 8.0f && gap < 6.0f && v < 0.1f && dot(block->fwd, fwd) < 0.75f &&
            !u.towing() && r.backed() < 6.5f && here > r.axle() - r.behind() + 0.3f && clearBehind(u)) r.back();
        // No way round whoever stands there: after enough hooting it moves on.
        if (block->what == ServiceSeen::Service && u.stuck > 20.0f && gap < 8.0f) {
            ServiceUnit& w = m_units[(size_t)block->index];
            if (w.doing == ServiceDoing::Standing) w.wait = std::min(w.wait, 1.0f);
        }
        // Too close behind it to pull out: a little back first, if nobody is there.
        if (u.tight && u.blockedFor > 2.0f && v < 0.1f && u.inside < 0 && !u.towing() && r.backed() < 6.5f && here > r.axle() - r.behind() + 0.3f) {
            if (clearBehind(u)) r.back();
        }
    } else u.blockedFor = 0.0f;

    // ---- the junction ahead --------------------------------------------------
    bool waits = false;
    if (u.inside >= 0 && here - u.how.tail > u.insideTill) u.inside = -1;
    if (r.next < (int)r.crosses().size()) {
        const ServiceCross& c = r.crosses()[(size_t)r.next];
        const float to = c.in - front;
        const RoadNode& N = m_net->node(c.node);
        const Light l = m_net->light(c.node, c.wayIn / 2);
        if (to < stop + 9.0f) {
            u.gateAsk -= dt;
            const bool stand_ = N.signalled && l == Light::Red && !u.siren;       // LaneRider has seen that
            if (stand_) { u.gate = true; u.gateAsk = 0.0f; }
            else if (u.gateAsk <= 0.0f || to < v * 0.12f) { u.gate = !mayEnter(u, c); u.gateAsk = 0.1f; }
            if (u.gate && !stand_) {
                waits = true;
                most = std::min(most, stopIn(to - 0.7f, brake));
            }
            // A long one that would still be in there when the others get their green waits.
            if (N.signalled && l == Light::Yellow && !u.siren && to > 0.8f + v * v / (2.4f * brake)) most = std::min(most, stopIn(to - 0.7f, brake));
        } else u.gate = false;
        // Red while it was still rolling up to the line.
        // Red while it was still rolling up to the line.
        const float back = m_net->lineBack(c.wayIn / 2, c.node), line = to > back ? to - back : to;
        if (N.signalled && l == Light::Red && !u.siren && line > v * v / 11.0f) most = std::min(most, stopIn(line - 0.4f, brake));
        if (u.siren && N.signalled && l != Light::Green && to < 22.0f) most = std::min(most, 4.5f + 0.45f * std::max(to, 0.0f));
    } else u.gate = false;

    // Somebody is stuck in there because of us, and we wait for them: back from the line.
    if (u.gate && v < 0.1f && u.held > 5.0f && u.gateBy / 1000 == (int)ServiceSeen::Service && !u.towing() && r.backed() < 6.0f) {
        const ServiceUnit& w = m_units[(size_t)(u.gateBy % 1000)];
        if (w.blockedFor > 4.0f && w.blockedBy == (int)ServiceSeen::Service * 1000 + self && here > r.axle() - r.behind() + 0.3f && clearBehind(u)) r.back();
    }

    // ---- the lane line ahead -------------------------------------------------
    for (ServiceRider::Change& c : r.changes) {
        if (c.clear || c.b < here) continue;
        const float to = c.a - front;
        if (to > stop + 4.0f) break;
        const float over = c.to - c.from;
        // Until the wheel is turned it may still think better of it.
        if (laneFree(u, r.offAt(here) + over, u.siren ? 20.0f : u.held)) { if (to < -1.0f) c.clear = true; }
        else if (u.siren && u.held > 5.0f) { if (!r.postpone(c, 8.0f)) c.clear = true; }
        else if (r.postpone(c, 12.0f)) { }                      // a little later, then
        else if (u.held > 16.0f && r.defer(c)) u.held = 0.0f;
        else { waits = true; most = std::min(most, stopIn(to + 0.7f, brake)); }
        break;
    }
    // Greens that went by without a way through add up; the reds between them do not.
    if (v > 1.2f) u.held = 0.0f;
    else if (waits) u.held += dt;

    // ---- a siren behind ------------------------------------------------------
    if (chased && !u.standing() && !wagon::twoWheeler(u.kind)) {
        const int way = r.wayNow();
        const bool junction = u.inside >= 0 || (r.next < (int)r.crosses().size() && r.crosses()[(size_t)r.next].in - front < 26.0f);
        if (u.aside <= 0.0f && front + 11.0f < r.end() && !junction && way >= 0 && !m_net->link(way / 2).fast()) {
            const RoadLink& L = m_net->link(way / 2);
            const float now = r.offAt(front), lane = now < -0.5f * L.laneWidth ? -L.laneWidth : 0.0f, most_ = L.toSide() - u.how.wide - 0.08f;
            r.detour(front + 0.5f, front + 30.0f, lane + (lane < 0.0f ? -most_ : most_), 9.0f, front + 40.0f < r.end());
            u.aside = 6.0f;
        }
        if (!junction) most = std::min(most, 2.6f);
    }
    u.aside = std::max(u.aside - dt, 0.0f);

    // Harder than usual when it has to be: a light that changes at the wrong moment, a door.
    float need = brake;
    auto stopFor = [&](float room, float v1) { need = std::max(need, 0.65f * (v * v - v1 * v1) / std::max(room, 0.4f)); };
    if (r.next < (int)r.crosses().size() && !u.siren) {
        const ServiceCross& c = r.crosses()[(size_t)r.next];
        const Light l = m_net->node(c.node).signalled ? m_net->light(c.node, c.wayIn / 2) : Light::Green;
        const float back = m_net->lineBack(c.wayIn / 2, c.node), end = c.in - front, to = end > back ? end - back : end;
        if (l != Light::Green && to > 0.3f && (l == Light::Red || v * (m_net->lightRemaining(c.node, c.wayIn / 2) - 0.2f) < to)) stopFor(to - 0.4f, 0.0f);
    }
    if (block && block->what != ServiceSeen::Service) stopFor(u.blocked - front - 1.0f, std::max(dot(block->vel, r.dirAt(u.blocked)), 0.0f));
    r.ride.cfg.brake = std::min(need, 2.2f * brake);
    r.limit(most);
    const int was = r.next;
    r.update(dt);
    if (r.next > was) {
        const ServiceCross& c = r.crosses()[(size_t)r.next - 1];
        u.inside = c.node;
        u.insideTill = c.out;
        u.gate = false;
        u.gateAsk = 0.0f;
    }
}

// ================================ the body ====================================
void CityService::pose(ServiceUnit& u, float dt) {
    const WagonSize& z = wagonSize(u.kind);
    WagonState& s = u.state;
    const float v = u.ride.speed(), step = lengthXZ(u.ride.pos() - s.pos);
    const Vec3 pin0 = s.tpos;
    if (u.doing == ServiceDoing::Down) {
        // On its side and sliding; later up again, where it lies.
        const float fast = length(u.slide);
        const float was = Land::streetAt(s.pos.x, s.pos.z);
        s.pos += u.slide * dt;
        s.pos.y += Land::streetAt(s.pos.x, s.pos.z) - was;
        u.slide = u.slide * std::max(0.0f, 1.0f - 5.5f * dt / std::max(fast, 0.01f));
        const float want = u.wait > -6.0f ? 1.38f * u.fall : 0.0f;
        s.lean += clampf(want - s.lean, (u.wait > -6.0f ? -4.5f : -1.0f) * dt, (u.wait > -6.0f ? 4.5f : 1.0f) * dt);
        s.clock += dt;
        s.brake = s.left = s.right = false;
        return;
    }
    s.pos = u.ride.pos();
    s.yaw = u.ride.yaw();
    s.pitch = u.ride.pitch();
    s.clock += dt;
    s.spin = std::fmod(s.spin + v * dt / z.wheel, TWO_PI);
    s.steer += (clampf(u.ride.steer(z.front - z.rear), -0.7f, 0.7f) - s.steer) * std::min(1.0f, 7.0f * dt);
    if (wagon::twoWheeler(u.kind)) {
        // Into the bend; at a stand, a little onto one foot.
        const float want = clampf(std::atan(v * v * u.ride.bend() / 9.81f), -0.6f, 0.6f) + (v < 0.2f ? -0.05f : 0.0f);
        s.lean += (want - s.lean) * std::min(1.0f, 5.0f * dt);
    }
    // What turns: a drum all day, brushes at work, pedals and hooves with the road.
    float turn = 0.0f;
    switch (u.kind) {
    case WagonKind::Mixer:    turn = 0.55f; break;
    case WagonKind::Sweeper:  turn = 6.5f; break;
    case WagonKind::Courier:  turn = v / 0.95f; break;
    case WagonKind::Pedicab:  turn = v / 0.62f; break;
    case WagonKind::Carriage: turn = v / 0.30f; break;
    default: break;
    }
    s.turn = std::fmod(s.turn + turn * dt, TWO_PI * 60.0f);
    const float pace = u.kind == WagonKind::FireEngine ? 0.09f : u.kind == WagonKind::Refuse ? 0.45f : 0.7f;
    if (u.kind != WagonKind::Tow) s.work += clampf((u.working ? 1.0f : 0.0f) - s.work, -pace * dt, pace * dt);
    const int blink = u.hazards ? 2 : u.ride.empty() ? 0 : u.ride.ride.blinker();
    int side = blink;
    if (!u.hazards)
        for (const ServiceRider::Change& c : u.ride.changes) {
            const float to = c.a - u.ride.s() - u.how.half;
            if (to < 16.0f && c.b > u.ride.s()) { side = c.to < c.from ? -1 : 1; break; }
        }
    s.left = side == 2 || side == -1;
    s.right = side == 2 || side == 1;
    s.brake = u.ride.ride.braking();
    s.lamps = m_hour < 6.8f || m_hour > 17.6f;
    s.flash = u.siren || u.beacon;

    if (!wagon::trailer(u.kind)) return;
    // The trailer's wheels only follow: they go towards where the pin has gone.
    const wagon::Hitch h = wagon::hitch(u.kind);
    s.tpos = s.pos + Vec3(std::sin(s.yaw) * h.pin, std::sin(s.pitch) * h.pin, std::cos(s.yaw) * h.pin);
    const float grade = s.tpitch;
    if (dt <= 0.0f || step > 6.0f) { s.tyaw = s.yaw; s.tpitch = s.pitch; return; }
    const Vec3 axle = pin0 - Vec3(std::sin(s.tyaw), 0, std::cos(s.tyaw)) * h.drag;
    const Vec3 d = s.tpos - axle;
    s.tyaw = std::atan2(d.x, d.z);
    s.tpitch = grade + (s.pitch - grade) * std::min(1.0f, step / h.drag);
}

} // namespace pm
