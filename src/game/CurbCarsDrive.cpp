// CurbCarsDrive.cpp - pulling out, coming home, and the van that stands in the way.
//
// Each drive is a line for the middle of the rear axle, because that is the point of a
// car that goes where the car points: the nose swings out by itself, and a car backs
// into a gap along exactly the line it will leave by.
#include "CurbCars.h"
#include "../world/LandHeight.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
constexpr float kSwing = 8.2f;                           // metres it takes to get from the kerb into the lane
constexpr uint8_t bit(NyCarLamp l) { return (uint8_t)(1 << (int)l); }
LaneRef laneOf(const RoadNet& net, int link, int side) {
    LaneRef l;
    l.link = link; l.dir = side > 0 ? 0 : 1;
    l.index = net.lanesOn(link, l.dir) - 1;
    return l;
}
float wrap(float a) { while (a > PI) a -= TWO_PI; while (a < -PI) a += TWO_PI; return a; }
// Metres along a lane are counted on the level; the line of a car on a hill climbs.
Vec3 level(const Vec3& dir, const Vec3& at) { return Land::streetAt(at.x, at.z) == 0.0f ? dir : normalizeSafe(Vec3(dir.x, 0, dir.z), dir); }
}

// ================================= lines =====================================
void CurbCars::lay(Path& to, const Vec3& p) const {
    const float s = to.p.empty() ? 0 : to.s.back() + length(p - to.p.back());
    if (!to.p.empty() && s - to.s.back() < .02f) return;
    to.p.push_back(p);
    to.s.push_back(s);
}
Vec3 CurbCars::on(const Path& p, float s, Vec3* dir) const {
    s = clampf(s, 0, p.len());
    const size_t i = std::min(std::max((size_t)(std::upper_bound(p.s.begin(), p.s.end(), s) - p.s.begin()), (size_t)1), p.p.size() - 1);
    const float t = (s - p.s[i - 1]) / (p.s[i] - p.s[i - 1]);
    if (dir) {
        // Turned from one stretch to the next over the length of both, or the nose would tick round the bend.
        const Vec3 here = normalizeSafe(p.p[i] - p.p[i - 1], Vec3(0, 0, 1));
        const size_t j = t < .5f ? (i > 1 ? i - 1 : i) : (i + 1 < p.p.size() ? i + 1 : i);
        const Vec3 next = normalizeSafe(p.p[j] - p.p[j - 1], here);
        *dir = normalizeSafe(lerp(here, next, std::fabs(t - .5f)), here);
    }
    return lerp(p.p[i - 1], p.p[i], t);
}
// The way out of a gap, and the way into it.
bool CurbCars::swing(int place, const CurbCar& c, const Vec3& to, Path& path) const {
    const CurbPlace& p = m_places[(size_t)place];
    const NyCarInfo& f = nyCarInfo(c.model);
    const Vec3 dir(std::sin(p.yaw), 0, std::cos(p.yaw)), right(dir.z, 0, -dir.x), start = pose(place, c).pos + (dir + Vec3(0, p.slope, 0)) * f.axleR;
    const float run = dot(to - start, dir), over = dot(start - to, right);
    for (int i = 0; i <= 20; ++i) {
        const float t = (float)i / 20.0f;
        Vec3 q = start + dir * (run * t) - right * (over * t * t * (3 - 2 * t));
        q.y = lerpf(start.y, to.y, t) + (Land::streetAt(q.x, q.z) - lerpf(Land::streetAt(start.x, start.z), Land::streetAt(to.x, to.z), t));
        lay(path, q);
    }
    // Along it, the four sides of both: no way of looking from which they are not apart by a hand.
    for (int n : { place - 1, place + 1 }) {
        if (n < 0 || n >= (int)m_places.size() || m_places[(size_t)n].link != p.link || m_places[(size_t)n].side != p.side) continue;
        const CurbCar o = carAt(n);
        if (!o.here) continue;
        const NyCarInfo& g = nyCarInfo(o.model);
        const CurbPose at = pose(n, o);
        const Vec3 od(std::sin(at.yaw), 0, std::cos(at.yaw)), os(od.z, 0, -od.x);
        for (float s = 0; s < path.len(); s += .4f) {
            Vec3 d;
            const Vec3 mid = on(path, s, &d) - d * f.axleR - at.pos, side(d.z, 0, -d.x);
            float apart = -9;
            for (const Vec3& a : { d, side, od, os })
                apart = std::max(apart, std::fabs(dot(mid, a)) - .5f * (f.len * std::fabs(dot(d, a)) + f.wide * std::fabs(dot(side, a)) + g.len * std::fabs(dot(od, a)) + g.wide * std::fabs(dot(os, a))));
            if (apart < .10f) return false;
        }
    }
    return true;
}
// One more junction and the street after it.
void CurbCars::lengthen(Drive& d) const {
    const LaneRef out = m_net->chooseExit(d.lane, d.dice);
    if (!out.valid()) return;
    d.lines.push_back({ d.path.len(), m_net->nodeAhead(d.lane), d.lane.link });
    const PathSpan turn = m_net->connector(d.lane, out);
    const int k = std::max(2, (int)(turn.length / .8f));
    for (int i = 1; i <= k; ++i) lay(d.path, turn.at(turn.length * (float)i / (float)k));
    const float len = m_net->laneLength(out);
    for (float s = 2; s < len; s += 4) lay(d.path, m_net->lanePoint(out, s));
    lay(d.path, m_net->lanePoint(out, len));
    d.lane = out;
}

// ================================ who is there ===============================
// Nobody comes up the lane behind `at`, and there is room before it.
bool CurbCars::gap(const Vec3& at, const Vec3& dir) const {
    auto blocks = [&](const Vec3& p, const Vec3& vel, float half) {
        const Vec3 q = p - at;
        const float ahead = dot(q, dir), beside = std::fabs(q.x * dir.z - q.z * dir.x), v = dot(vel, dir);
        return beside < 2.1f && ahead - half < 9 && ahead + half > (v > 1 ? -6 - 3.0f * v : -7.0f);
    };
    if (m_feed.road) for (const CurbSight& c : *m_feed.road) if (blocks(c.pos, c.vel, c.half)) return false;
    for (const CurbBlock& b : m_blocks) if (blocks(b.pos, b.vel, b.halfLength)) return false;
    return !blocks(m_feed.player, Vec3(), .5f);
}
float CurbCars::room(const Drive& d, float& speed) const {
    const NyCarInfo& f = nyCarInfo(d.car.model);
    const float nose = d.at - f.axleR + .5f * f.len;
    float best = 1e9f;
    speed = 0;
    Vec3 at[16], dir[16];
    const int n = 16;
    for (int k = 0; k < n; ++k) at[k] = on(d.path, nose + 2.0f * (float)k, &dir[k]);
    auto meet = [&](const Vec3& p, const Vec3& vel, float half, float wide) {
        if (lengthSq(p - at[0]) > 40 * 40) return;
        for (int k = 0; k < n && 2.0f * (float)k - half < best; ++k) {
            const Vec3 q = p - at[k];
            const float ahead = dot(q, dir[k]), beside = std::fabs(q.x * dir[k].z - q.z * dir[k].x);
            if (std::fabs(ahead) > 1.01f || beside > .5f * f.wide + wide + .25f) continue;
            best = std::max(2.0f * (float)k + ahead - half, 0.0f);
            speed = std::max(dot(vel, dir[k]), 0.0f);
            return;
        }
    };
    if (m_feed.road) for (const CurbSight& c : *m_feed.road) meet(c.pos, c.vel, c.half, .85f);
    for (const CurbBlock& b : m_blocks) if (b.car != d.id) meet(b.pos, b.vel, b.halfLength, b.halfWidth);
    meet(m_feed.player, Vec3(), .4f, .3f);
    return best;
}

// ================================ setting off ================================
bool CurbCars::leave(int place, const CurbCar& c, const Kept& k) {
    const CurbPlace& p = m_places[(size_t)place];
    if (m_held[(size_t)place] || p.ahead < kFree || c.turned || k.clamp >= 0 || k.flat) return false;
    const NyCarInfo& f = nyCarInfo(c.model);
    const LaneRef lane = laneOf(*m_net, p.link, p.side);
    const Vec3 dir(std::sin(p.yaw), 0, std::cos(p.yaw)), right(dir.z, 0, -dir.x), start = pose(place, c).pos + dir * f.axleR;
    const Vec3 zero = m_net->lanePoint(lane, 0);
    const float s0 = dot(start - zero, dir), len = m_net->laneLength(lane);
    if (s0 + kSwing > len - 1) return false;
    Drive d;
    d.id = ++m_number; d.place = place; d.car = c; d.kept = k; d.lane = lane; d.dice = m_dice | 1;
    if (!swing(place, c, m_net->lanePoint(lane, s0 + kSwing), d.path)) return false;
    for (float s = s0 + kSwing + 3; s < len; s += 4) lay(d.path, m_net->lanePoint(lane, s));
    lay(d.path, m_net->lanePoint(lane, len));
    m_held[(size_t)place] = 1;
    // From here on it is drawn by itself; the calendar gets the place back when it is empty.
    CurbCar none;
    none.seed = c.seed;
    put(place, none);
    m_hand[place] = { m_feed.day, none };
    const Vec3 door = pose(place, c).pos - right * (.5f * f.wide + .55f) + dir * lerpf(f.cabF, 0, .55f);
    d.clock = 0;
    say(CurbEventKind::Chirp, d.id, c.model, start);
    say(CurbEventKind::GetIn, d.id, c.model, door, std::atan2(right.x, right.z), 3.2f);
    m_drives.push_back(std::move(d));
    return true;
}

// Down the street from where nobody looks, past the gap, and back into it.
bool CurbCars::come(int place, const CurbCar& c, bool delivery) {
    const CurbPlace& p = m_places[(size_t)place];
    if (!delivery && (m_held[(size_t)place] || p.ahead < kFree)) return false;
    const NyCarInfo& f = nyCarInfo(c.model);
    const LaneRef lane = laneOf(*m_net, p.link, p.side);
    const Vec3 dir(std::sin(p.yaw), 0, std::cos(p.yaw)), zero = m_net->lanePoint(lane, 0);
    const float to = dot(p.at + dir * f.axleR - zero, dir) + (delivery ? 0 : kSwing);
    if (to > m_net->laneLength(lane) + 1 || to < 4) return false;
    if (Path way; !delivery && !swing(place, c, m_net->lanePoint(lane, to), way)) return false;
    float from = to - 30;
    while (from > 1 && to - from < 110 && (seen(m_net->lanePoint(lane, from)) || !gap(m_net->lanePoint(lane, from), dir))) from -= 6;
    from = std::max(from, 1.0f);
    if (to - from < 25 || (seen(m_net->lanePoint(lane, from)) && lengthXZ(m_net->lanePoint(lane, from) - m_feed.eye) < 95) || !gap(m_net->lanePoint(lane, from), dir)) return false;
    Drive d;
    d.id = ++m_number; d.place = delivery ? -1 : place; d.car = c; d.car.turned = false; d.car.here = true;
    d.lane = lane; d.dice = m_dice | 1; d.delivery = delivery;
    d.step = Step::Coming;
    d.v = 7;
    for (float s = from; s < to; s += 4) lay(d.path, m_net->lanePoint(lane, s));
    lay(d.path, m_net->lanePoint(lane, to));
    if (!delivery) m_held[(size_t)place] = 1;
    m_drives.push_back(std::move(d));
    return true;
}

// ================================= driving ===================================
bool CurbCars::step(Drive& d, float dt) {
    const NyCarInfo& f = nyCarInfo(d.car.model);
    const float was = d.clock;
    d.clock += dt;
    auto passes = [&](float t) { return was < t && d.clock >= t; };
    Vec3 dir;
    const Vec3 axle = on(d.path, d.at, &dir), right(dir.z, 0, -dir.x), pos = axle - dir * f.axleR;
    const Vec3 door = pos - right * (.5f * f.wide + .55f) + dir * lerpf(f.cabF, 0, .55f);
    d.braking = false;
    switch (d.step) {
    case Step::Boarding:
        if (passes(3.3f)) say(CurbEventKind::Door, d.id, d.car.model, door);
        if (passes(4.4f)) say(CurbEventKind::Engine, d.id, d.car.model, pos + dir * (.4f * f.len));
        if (d.clock > 6) { d.step = Step::Waiting; d.clock = 0; }
        return true;
    case Step::Waiting:
        if (d.clock > 1.2f && gap(axle + dir * 4, dir)) {
            say(CurbEventKind::PullOut, d.id, d.car.model, pos);
            d.step = Step::Out;
            d.clock = 0;
        } else if (d.clock > 70) {                       // gives up, for the street stands still: it was never gone
            m_held[(size_t)d.place] = 0;
            m_hand[d.place] = { m_feed.day, d.car };
            const Kept k = d.kept;
            put(d.place, d.car);
            if (!k.plain()) m_state[d.place] = k;
            return false;
        }
        return true;
    case Step::Unloading: {
        d.wait -= dt;
        const Vec3 tail = pos - dir * (.5f * f.len + .5f);
        if (passes(1.5f)) say(CurbEventKind::GetOut, d.id, d.car.model, door, std::atan2(-right.x, -right.z), 2.0f);
        if (passes(4)) say(CurbEventKind::Unload, d.id, d.car.model, tail, std::atan2(right.x, right.z), std::max(d.wait - 8, 5.0f), tail + right * 4.6f);
        if (d.wait < 5 && d.wait + dt >= 5) say(CurbEventKind::GetIn, d.id, d.car.model, door, std::atan2(right.x, right.z), 2.4f);
        if (d.wait > 0 || !gap(axle + dir * 6, dir)) { if (d.wait > -40) return true; }
        for (float s = dot(axle - m_net->lanePoint(d.lane, 0), level(dir, axle)) + 4; s < m_net->laneLength(d.lane); s += 4) lay(d.path, m_net->lanePoint(d.lane, s));
        lay(d.path, m_net->lanePoint(d.lane, m_net->laneLength(d.lane)));
        d.step = Step::Away;
        d.clock = 0;
        say(CurbEventKind::PullOut, d.id, d.car.model, pos);
        return true;
    }
    case Step::Backing: {
        // The same line the other way: slowly, slower at the end.
        const float want = std::min(1.35f, .25f + .7f * d.at);
        float in = 1e9f;                                 // somebody behind it
        const Vec3 tail = pos - dir * (.5f * f.len);
        auto behind = [&](const Vec3& p, float half) { const Vec3 q = p - tail; const float b = -dot(q, dir); if (b > -1 && b - half < in && std::fabs(q.x * dir.z - q.z * dir.x) < .5f * f.wide + .4f) in = b - half; };
        if (m_feed.road) for (const CurbSight& c : *m_feed.road) if (lengthSq(c.pos - pos) < 81) behind(c.pos, c.half);
        behind(m_feed.player, .4f);
        d.v = in < 1.0f ? 0.0f : d.v + clampf(want - d.v, -3 * dt, 1.2f * dt);
        d.braking = d.v < .3f;
        d.at = std::max(d.at - d.v * dt, 0.0f);
        d.spin -= d.v * dt / f.wheel;
        if (d.at > .01f) break;
        say(CurbEventKind::Arrive, d.id, d.car.model, pos);
        say(CurbEventKind::GetOut, d.id, d.car.model, door, std::atan2(-right.x, -right.z), 3.0f);
        m_held[(size_t)d.place] = 0;
        m_hand[d.place] = { m_feed.day, d.car };
        put(d.place, d.car);
        m_state[d.place] = Kept();
        m_state[d.place].blink = 5.2f;                   // hazards till the driver has gone, then the lock chirps
        return false;
    }
    default: break;
    }
    if (d.step == Step::Backing) return true;

    // Along the lanes: no faster than the street, the bend, the light and whoever is in front allow.
    if (d.step != Step::Coming && d.path.len() - d.at < 45) lengthen(d);
    const float nose = d.at - f.axleR + .5f * f.len;
    float want = d.step == Step::Out ? 2.8f : 8.6f;
    if (d.step == Step::Out && d.at > kSwing) { d.step = Step::Away; d.clock = 0; }
    Vec3 close, away;
    on(d.path, d.at + 1.5f, &close); on(d.path, d.at + 6.5f, &away);
    const float bend = std::acos(clampf(dot(close, away), -1, 1)) / 5;
    if (bend > .01f) want = std::min(want, std::sqrt(2.2f / bend));
    auto stopIn = [&](float m) { want = std::min(want, m <= .1f ? 0.0f : std::sqrt(2 * 2.3f * m)); };
    for (const Drive::Line& l : d.lines) {
        const float left = l.s - nose;
        if (left < -1 || left > 45) continue;
        const Light light = m_net->light(l.node, l.link);
        if (light == Light::Red || (light == Light::Yellow && left > d.v * d.v / 7)) stopIn(left - .8f);
        else if (!m_net->node(l.node).signalled && left > 0) want = std::min(want, 3.0f + .4f * left);
    }
    if (d.step == Step::Coming) stopIn(d.path.len() - d.at);
    float speed = 0;
    const float ahead = room(d, speed);
    if (ahead < 60) {
        const float m = std::max(ahead - 2.2f, 0.0f);
        want = std::min(want, std::sqrt(speed * speed + 2 * 2.3f * m) * (m < .3f ? 0.0f : 1.0f));
        d.patience = d.v < .3f && ahead < 5 ? d.patience + dt : std::min(d.patience + dt, 0.0f);
        if (d.patience > 9) { d.patience = -14; say(CurbEventKind::Horn, d.id, d.car.model, pos); }
    }
    const float change = want - d.v;
    d.v = std::max(d.v + clampf(change, -6.5f * dt, 1.8f * dt), 0.0f);
    d.braking = change < -.15f || d.v < .05f;
    d.at = std::min(d.at + d.v * dt, d.path.len());
    d.spin += d.v * dt / f.wheel;

    if (d.step == Step::Coming && d.path.len() - d.at < .12f && d.v < .5f) {
        d.v = 0;
        d.clock = 0;
        if (d.delivery) { d.step = Step::Unloading; d.wait = 95 + 90 * roll(); return true; }
        // From the lane back to the kerb: laid from the kerb outwards, driven from its end.
        Path back;
        swing(d.place, d.car, on(d.path, d.at), back);
        d.path = std::move(back);
        d.at = d.path.len();
        d.step = Step::Backing;
    }
    if (d.step == Step::Away) {
        const float off = lengthXZ(pos - m_feed.eye);
        const bool lost = off > 205 || (off > 55 && !seen(pos)) || (d.clock > 90 && !seen(pos));
        if (lost) { if (d.place >= 0) m_held[(size_t)d.place] = 0; return false; }
        // Straight in its lane it is one of the traffic.
        if (handOver && !d.delivery && d.at > kSwing + 1.0f && std::fabs(wrap(std::atan2(dir.x, dir.z) - std::atan2(m_net->laneDirAt(d.lane, 0).x, m_net->laneDirAt(d.lane, 0).z))) < .02f) {
            const float s = dot(pos - m_net->lanePoint(d.lane, 0), level(dir, pos));
            if (s > 1 && s < m_net->laneLength(d.lane) - 9 && handOver(d.lane, s, d.v, d.car)) { if (d.place >= 0) m_held[(size_t)d.place] = 0; return false; }
        }
        if (d.place >= 0 && d.clock > 6) { m_held[(size_t)d.place] = 0; d.place = -1; }      // the gap is anybody's now
    }
    return true;
}

CurbPose CurbCars::poseOf(const Drive& d) const {
    const NyCarInfo& f = nyCarInfo(d.car.model);
    Vec3 dir, ahead;
    const Vec3 axle = on(d.path, d.at, &dir);
    on(d.path, d.at + .9f, &ahead);
    CurbPose q;
    q.model = d.car.model; q.look = d.car.look; q.paint = d.car.paint;
    q.pos = axle - dir * f.axleR;
    q.yaw = std::atan2(dir.x, dir.z);
    q.pitch = std::asin(clampf(dir.y, -.5f, .5f));
    q.slope = Land::gradeAt(q.pos.x, q.pos.z, dir);
    const float curl = wrap(std::atan2(ahead.x, ahead.z) - q.yaw) / .9f;
    const bool rolling = d.step != Step::Boarding && d.step != Step::Waiting;
    q.steer = clampf(std::atan(curl * (f.axleF - f.axleR)), -.62f, .62f);
    if (d.step == Step::Boarding) q.steer = 0;
    q.spin = d.spin;
    q.moving = rolling;
    q.broken = d.kept.broken;
    const float beat = std::fmod(d.clock + .1f * (float)(d.id % 7), .72f);
    const bool on = beat < .38f, kerb = d.step == Step::Backing || (d.step == Step::Coming && d.path.len() - d.at < 30);
    if (d.step == Step::Boarding && d.clock < 1.1f && on) q.lit |= bit(NyCarLamp::TurnLeft) | bit(NyCarLamp::TurnRight);
    if ((d.step == Step::Waiting || d.step == Step::Out) && on) q.lit |= bit(NyCarLamp::TurnLeft);
    if (kerb && on) q.lit |= bit(NyCarLamp::TurnRight) | (d.delivery ? bit(NyCarLamp::TurnLeft) : 0);
    if (d.step == Step::Unloading && on) q.lit |= bit(NyCarLamp::TurnLeft) | bit(NyCarLamp::TurnRight);
    if ((rolling || d.clock > 4.4f) && m_feed.night > .25f) q.lit |= bit(NyCarLamp::Head) | bit(NyCarLamp::Tail);
    if (d.braking && rolling && d.step != Step::Unloading) q.lit |= bit(NyCarLamp::Stop);
    return q;
}

// ============================== when it happens ==============================
// The calendar alone would let whole hours pass without a car moving. Every half
// minute or so somebody near the player finds that he has to go, or has arrived.
void CurbCars::schedule(float dt) {
    const bool day = m_feed.hour > 7 && m_feed.hour < 22;
    if ((m_next -= dt) <= 0 && m_drives.size() < 2) {
        m_next = (24 + 34 * roll()) * (day ? 1.0f : 3.0f);
        // One of the free ones near, whichever the dice fall on.
        int pick = -1, seenSoFar = 0;
        for (int c : m_awake) {
            const Cell& cell = m_cells[(size_t)c];
            if (cell.lo.x > m_feed.eye.x + 95 || cell.hi.x < m_feed.eye.x - 95 || cell.lo.z > m_feed.eye.z + 95 || cell.hi.z < m_feed.eye.z - 95) continue;
            for (int gi : cell.groups) for (int i = m_groups[(size_t)gi].first; i < m_groups[(size_t)gi].first + m_groups[(size_t)gi].count; ++i) {
                const CurbPlace& p = m_places[(size_t)i];
                const float away = lengthXZ(p.at - m_feed.eye);
                if (m_held[(size_t)i] || p.ahead < kFree || away < 9 || away > 90 || !seen(p.at) || m_net->shut(p.link)) continue;
                if (roll() * (float)++seenSoFar < 1) pick = i;
            }
        }
        if (pick >= 0) {
            const CurbCar now = m_now[(size_t)pick];
            const auto k = m_state.find(pick);
            const uint32_t seed = (m_dice ^ (uint32_t)pick * 7919u) | 1u;
            if (now.here ? !leave(pick, now, k == m_state.end() ? Kept() : k->second) : !come(pick, draw(seed, m_places[(size_t)pick].len, m_feed.hour), false)) m_next = 6;
        } else m_next = 10;
    }
    if ((m_nextVan -= dt) <= 0) {
        m_nextVan = 25;
        if (m_feed.hour < 7.5f || m_feed.hour > 19 || m_drives.size() >= 3) return;
        for (const Drive& d : m_drives) if (d.delivery) return;
        for (int tries = 0; tries < 12 && !m_awake.empty(); ++tries) {
            const Cell& c = m_cells[(size_t)m_awake[(size_t)(roll() * (float)m_awake.size()) % m_awake.size()]];
            const Group& g = m_groups[(size_t)c.groups[(size_t)(roll() * (float)c.groups.size()) % c.groups.size()]];
            const CurbPlace& p = m_places[(size_t)g.first];
            const float away = lengthXZ(p.at - m_feed.eye);
            if (away < 16 || away > 85 || m_net->shut(p.link)) continue;
            if (unloadNow(p.link, p.s, p.side)) { m_nextVan = 130 + 160 * roll(); return; }
        }
    }
}

bool CurbCars::freePlace(int place) const {
    if (place < 0 || place >= (int)m_places.size() || m_held[(size_t)place] || m_places[(size_t)place].ahead < kFree) return false;
    for (int c : m_awake) for (int gi : m_cells[(size_t)c].groups) {
        const Group& g = m_groups[(size_t)gi];
        if (place >= g.first && place < g.first + g.count) return !m_now[(size_t)place].here;
    }
    return false;                                        // nobody knows
}

bool CurbCars::adopt(int place, const CurbCar& c, float s) {
    if (!freePlace(place)) return false;
    const CurbPlace& p = m_places[(size_t)place];
    const NyCarInfo& f = nyCarInfo(c.model);
    Drive d;
    d.lane = laneOf(*m_net, p.link, p.side);
    if (!swing(place, c, m_net->lanePoint(d.lane, s + f.axleR), d.path)) return false;
    d.id = ++m_number; d.place = place; d.car = c; d.car.turned = false; d.car.here = true; d.dice = m_dice | 1;
    d.at = d.path.len();
    d.step = Step::Backing;
    m_held[(size_t)place] = 1;
    m_drives.push_back(std::move(d));
    return true;
}

bool CurbCars::leaveNow(int place) {
    const auto k = m_state.find(place);
    const CurbCar c = m_now[(size_t)place];
    return c.here && leave(place, c, k == m_state.end() ? Kept() : k->second);
}
bool CurbCars::comeNow(int place, const CurbCar& c) { return !m_now[(size_t)place].here && come(place, c, false); }

// A van beside the parked cars. It comes down the street when that can be seen, or has
// been standing there all the time when it cannot.
bool CurbCars::unloadNow(int link, float s, int side) {
    int close = -1;
    for (int c : m_awake) for (int gi : m_cells[(size_t)c].groups) for (int i = m_groups[(size_t)gi].first; i < m_groups[(size_t)gi].first + m_groups[(size_t)gi].count; ++i)
        if (m_places[(size_t)i].link == link && m_places[(size_t)i].side == side && (close < 0 || std::fabs(m_places[(size_t)i].s - s) < std::fabs(m_places[(size_t)close].s - s))) close = i;
    if (close < 0) return false;
    static const NyCarId vans[5] = { NyCarId::Longshore, NyCarId::Packhorse, NyCarId::Breadbox, NyCarId::Longshore, NyCarId::Tallboy };
    CurbCar c;
    c.here = true;
    c.model = vans[(size_t)(roll() * 5) % 5];
    if (!nyCarsTheirOwn() && c.model != NyCarId::Tallboy) c.model = NyCarId::Packhorse;      // the game's own van stands there
    c.look = roll() < .5f ? 1 : 0;
    c.paint = nyCarInfo(c.model).paint[c.look];
    c.seed = m_dice;
    const CurbPlace& p = m_places[(size_t)close];
    if (come(close, c, true)) return true;
    const LaneRef lane = laneOf(*m_net, link, side);
    const NyCarInfo& f = nyCarInfo(c.model);
    const Vec3 dir(std::sin(p.yaw), 0, std::cos(p.yaw)), zero = m_net->lanePoint(lane, 0);
    const float at = dot(p.at + dir * f.axleR - zero, dir);
    if (seen(p.at, 5) || at < 5 || at > m_net->laneLength(lane) - 9 || !gap(m_net->lanePoint(lane, at), dir)) return false;
    Drive d;
    d.id = ++m_number; d.car = c; d.lane = lane; d.dice = m_dice | 1; d.delivery = true;
    d.step = Step::Unloading;
    d.wait = 60 + 90 * roll();
    lay(d.path, m_net->lanePoint(lane, at - 3));
    lay(d.path, m_net->lanePoint(lane, at));
    d.at = 3;
    m_drives.push_back(std::move(d));
    return true;
}

} // namespace pm
