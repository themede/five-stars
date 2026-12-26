// CurbCarsHands.cpp - what happens to a parked car when somebody lays hands on it:
// the player at a door, a round, a bumper, a blast, a warden with a pad.
#include "CurbCars.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
// Into the space of the car and back, its lean left out. Its floor goes with the hill.
struct Local {
    Vec3 pos; float c, s, k;
    explicit Local(const CurbPose& p) : pos(p.pos), c(std::cos(p.yaw)), s(std::sin(p.yaw)), k(p.slope) {}
    Vec3 turn(const Vec3& d) const { const float z = d.x * s + d.z * c; return Vec3(d.x * c - d.z * s, d.y - k * z, z); }
    Vec3 in(const Vec3& p) const { return turn(p - pos); }
    Vec3 way(const Vec3& d) const { return Vec3(d.x * c + d.z * s, d.y + k * d.z, -d.x * s + d.z * c); }
    Vec3 out(const Vec3& p) const { return way(p) + pos; }
};
// Where a ray goes into a box; false when it does not, or starts inside.
bool into(const Vec3& o, const Vec3& d, const Vec3& lo, const Vec3& hi, float& t, Vec3& n) {
    float in = 0, out = 1e9f;
    const float O[3] = { o.x, o.y, o.z }, D[3] = { d.x, d.y, d.z }, L[3] = { lo.x, lo.y, lo.z }, H[3] = { hi.x, hi.y, hi.z };
    int axis = -1;
    for (int k = 0; k < 3; ++k) {
        if (std::fabs(D[k]) < 1e-7f) { if (O[k] < L[k] || O[k] > H[k]) return false; continue; }
        float a = (L[k] - O[k]) / D[k], b = (H[k] - O[k]) / D[k];
        if (a > b) std::swap(a, b);
        if (a > in) { in = a; axis = k; }
        out = std::min(out, b);
    }
    if (axis < 0 || in > out) return false;
    t = in;
    n = Vec3();
    (axis == 0 ? n.x : axis == 1 ? n.y : n.z) = D[axis] > 0 ? -1.0f : 1.0f;
    return true;
}
// Metres from a point to the side of a car, over the ground.
float beside(const NyCarInfo& f, const Vec3& q) {
    return std::hypot(std::max(std::fabs(q.x) - .5f * f.wide, 0.0f), std::max(std::fabs(q.z) - .5f * f.len, 0.0f));
}
template <class F> void each(const std::vector<CurbCars::Cell>& cells, const std::vector<int>& awake, const std::vector<CurbCars::Group>& groups, const Vec3& p, float r, F&& f) {
    for (int c : awake) {
        const CurbCars::Cell& cell = cells[(size_t)c];
        if (p.x < cell.lo.x - r || p.x > cell.hi.x + r || p.z < cell.lo.z - r || p.z > cell.hi.z + r) continue;
        for (int gi : cell.groups) {
            const CurbCars::Group& g = groups[(size_t)gi];
            if (p.x < g.lo.x - r || p.x > g.hi.x + r || p.z < g.lo.z - r || p.z > g.hi.z + r) continue;
            for (int i = g.first; i < g.first + g.count; ++i) f(i);
        }
    }
}
} // namespace

// Two boxes along the axes: the body up to the windows, and the cabin.
void CurbCars::box(const CurbPose& p, Vec3& centre, Vec3& half, Vec3& topCentre, Vec3& topHalf) const {
    const NyCarInfo& f = nyCarInfo(p.model);
    const float c = std::fabs(std::cos(p.yaw)), s = std::fabs(std::sin(p.yaw));
    const Vec3 dir(std::sin(p.yaw), 0, std::cos(p.yaw));
    // A car crooked in its place is no wider for it; one turning out is, by half of what it sweeps.
    const float k = std::max(c, s) > .99f ? 0.0f : .5f;
    auto along = [&](float hw, float hl, float h) { return c > s ? Vec3(hw + k * s * hl, h, hl) : Vec3(hl, h, hw + k * c * hl); };
    centre = p.pos + Vec3(0, .5f * f.belt, 0);
    half = along(.5f * f.wide, .5f * f.len, .5f * f.belt);
    topCentre = p.pos + dir * (.5f * (f.cabF + f.cabR)) + Vec3(0, .5f * (f.belt + f.high) + p.slope * (.5f * (f.cabF + f.cabR)), 0);
    topHalf = along(.5f * f.wide - (f.sort == NyCarSort::Van || f.sort == NyCarSort::Lorry ? .08f : .20f), .5f * (f.cabF - f.cabR), .5f * (f.high - f.belt));
}
void CurbCars::solidsNear(const Vec3& p, float radius, std::vector<NewYork::Solid>& out) const {
    out.clear();                               // as the city's own does: left in, the boxes of cars long gone would crowd out the walls
    auto add = [&](const CurbPose& q) {
        Vec3 c, h, tc, th;
        box(q, c, h, tc, th);
        out.push_back({ c, h, Surface::Metal, false, false });
        out.push_back({ tc, th, Surface::Metal, false, false });
    };
    each(m_cells, m_awake, m_groups, p, radius, [&](int i) {
        if (m_now[(size_t)i].here && lengthXZ(m_places[(size_t)i].at - p) < radius + 3) add(pose(i, m_now[(size_t)i]));
    });
    for (const Drive& d : m_drives) { const CurbPose q = poseOf(d); if (lengthXZ(q.pos - p) < radius + 3) add(q); }
}

// =============================== the player ==================================
bool CurbCars::find(const Vec3& from, float reach, CurbFound& out) const {
    float best = reach;
    bool got = false;
    each(m_cells, m_awake, m_groups, from, reach + 3, [&](int i) {
        const CurbCar& c = m_now[(size_t)i];
        if (!c.here) return;
        const CurbPose p = pose(i, c);
        const Local l(p);
        const NyCarInfo& f = nyCarInfo(c.model);
        const Vec3 q = l.in(from);
        const float away = beside(f, q);
        if (away >= best || std::fabs(q.y) > 1.6f) return;
        best = away;
        got = true;
        const auto k = m_state.find(i);
        out = CurbFound();
        out.place = i; out.model = c.model; out.look = c.look; out.paint = c.paint; out.pos = p.pos; out.yaw = p.yaw; out.away = away;
        // The driver's door, or the other one when he is on the pavement and it is nearer.
        out.door = l.out(Vec3((q.x < 0 ? -1 : 1) * (.5f * f.wide + .55f), 0, lerpf(f.cabF, 0, .55f)));
        if (k != m_state.end()) { out.alarmed = k->second.alarm > 0; out.clamped = k->second.clamp >= 0; out.broken = k->second.broken; out.flat = k->second.flat; }
    });
    return got;
}
bool CurbCars::take(int place) {
    if (place < 0 || place >= (int)m_places.size() || m_held[(size_t)place] || !m_now[(size_t)place].here) return false;
    const auto k = m_state.find(place);
    if (k != m_state.end() && k->second.alarm > 0) say(CurbEventKind::AlarmOff, place, m_now[(size_t)place].model, m_places[(size_t)place].at);
    CurbCar none;
    m_hand[place] = { m_feed.day, none };
    put(place, none);
    return true;
}
void CurbCars::inTheWay(const Vec3& at, float yaw, float hw, float hl, const Vec3& vel, float seconds, std::vector<int>& places) const {
    const float speed = lengthXZ(vel);
    const Vec3 f(std::sin(yaw), 0, std::cos(yaw)), r(f.z, 0, -f.x);
    each(m_cells, m_awake, m_groups, at, hl + 3 + speed * seconds, [&](int i) {
        const CurbCar& c = m_now[(size_t)i];
        if (!c.here || m_held[(size_t)i]) return;
        const CurbPose p = pose(i, c);
        if (std::fabs(p.pos.y - at.y) > 2) return;
        const NyCarInfo& n = nyCarInfo(c.model);
        const Vec3 pf(std::sin(p.yaw), 0, std::cos(p.yaw)), pr(pf.z, 0, -pf.x);
        for (int k = 0; k < 4; ++k) {
            const Vec3 d = p.pos - (at + vel * (seconds * (float)k / 3.0f));
            bool apart = false;
            for (const Vec3& a : { f, r, pf, pr })
                apart |= std::fabs(d.x * a.x + d.z * a.z) > hw * std::fabs(dot(r, a)) + hl * std::fabs(dot(f, a)) + .5f * n.wide * std::fabs(dot(pr, a)) + .5f * n.len * std::fabs(dot(pf, a)) + .06f;
            if (!apart) { places.push_back(i); return; }
        }
    });
}
bool CurbCars::knock(int place, float speed, CurbPose& out) {
    if (place < 0 || place >= (int)m_places.size() || m_held[(size_t)place] || !m_now[(size_t)place].here) return false;
    const CurbCar c = m_now[(size_t)place];
    out = pose(place, c);
    const Vec3 at = out.pos + Vec3(0, .6f, 0);
    if (!take(place)) return false;
    if (speed > 2.4f) {
        say(CurbEventKind::Metal, place, c.model, at);
        if (nyCarInfo(c.model).year >= 1986 && c.seed % 11 >= 2) say(CurbEventKind::AlarmOn, place, c.model, at);
    }
    return true;
}
void CurbCars::give(int place, NyCarId model, int look, const Vec3& paint) {
    if (place < 0 || place >= (int)m_places.size() || m_held[(size_t)place]) return;
    CurbCar c;
    c.model = model; c.look = look; c.paint = paint; c.here = true; c.seed = 0x61u + (uint32_t)place * 2; c.off = .12f;
    m_hand[place] = { m_feed.day, c };
    put(place, c);
    m_state.erase(place);                                // no warden is that quick
}

// ================================ rough hands ================================
bool CurbCars::trace(const Vec3& from, const Vec3& dir, float reach, CurbTrace& hit) const {
    hit.t = reach;
    hit.place = hit.mover = -1;
    auto meet = [&](const CurbPose& p, int place, int mover) {
        const Local l(p);
        const NyCarInfo& f = nyCarInfo(p.model);
        const Vec3 o = l.in(from), d = l.turn(dir), to = p.pos + Vec3(0, .7f, 0) - from;
        if (lengthSq(to - dir * clampf(dot(to, dir), 0, reach)) > sq(.5f * f.len + 1.2f)) return;
        const float x = .5f * f.wide, z = .5f * f.len, xt = x - (f.sort == NyCarSort::Van || f.sort == NyCarSort::Lorry ? .10f : .24f);
        float t;
        Vec3 n;
        for (int k = 0; k < 2; ++k)
            if (into(o, d, k ? Vec3(-xt, f.belt, f.cabR) : Vec3(-x, .04f, -z), k ? Vec3(xt, f.high, f.cabF) : Vec3(x, f.belt, z), t, n) && t < hit.t) {
                hit.t = t; hit.place = place; hit.mover = mover;
                hit.pos = from + dir * t;
                hit.nrm = l.way(n);
            }
    };
    for (int c : m_awake) {
        const Cell& cell = m_cells[(size_t)c];
        float t;
        Vec3 n;
        const Vec3 lo = cell.lo - Vec3(0, .1f, 0), hi = cell.hi + Vec3(0, .1f, 0);
        const bool inside = from.x > lo.x && from.x < hi.x && from.z > lo.z && from.z < hi.z && from.y < hi.y;
        if (!inside && (!into(from, dir, lo, hi, t, n) || t > hit.t)) continue;
        for (int gi : cell.groups) {
            const Group& g = m_groups[(size_t)gi];
            const Vec3 gl = g.lo - Vec3(0, .1f, 0), gh = g.hi + Vec3(0, .1f, 0);
            const bool in = from.x > gl.x && from.x < gh.x && from.z > gl.z && from.z < gh.z && from.y < gh.y;
            if (!in && (!into(from, dir, gl, gh, t, n) || t > hit.t)) continue;
            for (int i = g.first; i < g.first + g.count; ++i) if (m_now[(size_t)i].here) meet(pose(i, m_now[(size_t)i]), i, -1);
        }
    }
    for (size_t k = 0; k < m_drives.size(); ++k) meet(poseOf(m_drives[k]), -1, (int)k);
    return hit.place >= 0 || hit.mover >= 0;
}

void CurbCars::shoot(const CurbTrace& hit) {
    Drive* d = hit.mover >= 0 && hit.mover < (int)m_drives.size() ? &m_drives[(size_t)hit.mover] : nullptr;
    if (!d && hit.place < 0) return;
    const CurbCar c = d ? d->car : m_now[(size_t)hit.place];
    if (!c.here) return;
    const CurbPose p = d ? poseOf(*d) : pose(hit.place, c);
    const Local l(p);
    const NyCarInfo& f = nyCarInfo(c.model);
    const Vec3 at = l.in(hit.pos), n = l.turn(hit.nrm);
    const int number = d ? d->id : hit.place;
    Kept& k = d ? d->kept : keep(hit.place);
    CurbEventKind what = CurbEventKind::Metal;
    if (at.y > f.belt - .02f && std::fabs(n.y) < .5f) {
        const int pane = n.z > .5f ? (int)NyCarPane::Screen : n.z < -.5f ? (int)NyCarPane::Rear : n.x > 0 ? (int)NyCarPane::Right : (int)NyCarPane::Left;
        // A van has walls behind its driver; and a hole in a hole makes no sound.
        const bool blind = (f.sort == NyCarSort::Van || f.sort == NyCarSort::Lorry) && pane != (int)NyCarPane::Screen && at.z < f.cabF - 1.5f;
        if (!blind && !(k.broken >> pane & 1)) { k.broken |= (uint8_t)(1 << pane); what = CurbEventKind::Glass; }
    } else if (std::fabs(n.x) > .5f) {
        for (int i = 0; i < 4; ++i)
            if ((i & 1 ? n.x > 0 : n.x < 0) && std::hypot(at.z - (i < 2 ? f.axleF : f.axleR), at.y - f.wheel) < f.wheel && !(k.flat >> i & 1)) { k.flat |= (uint8_t)(1 << i); what = CurbEventKind::Tyre; }
    }
    say(what, number, c.model, hit.pos);
    k.rockV += n.x > 0 ? .10f : -.10f;
    if (!d) alarm(hit.place, c, 24);
}
void CurbCars::bump(const Vec3& at, float radius, float speed) {
    if (speed < .8f) return;
    each(m_cells, m_awake, m_groups, at, radius + 3, [&](int i) {
        const CurbCar c = m_now[(size_t)i];
        if (!c.here) return;
        const CurbPose p = pose(i, c);
        const Local l(p);
        const Vec3 q = l.in(at);
        if (q.y > nyCarInfo(c.model).high || beside(nyCarInfo(c.model), q) > radius) return;
        Kept& k = keep(i);
        k.rockV += clampf(speed * .07f, 0, .5f) * (q.x > 0 ? 1.0f : -1.0f);
        if (speed < 2.4f) return;
        say(CurbEventKind::Metal, i, c.model, at);
        if (speed > 7) {
            const int pane = std::fabs(q.x) * nyCarInfo(c.model).len > std::fabs(q.z) * nyCarInfo(c.model).wide ? (q.x > 0 ? (int)NyCarPane::Right : (int)NyCarPane::Left) : q.z > 0 ? (int)NyCarPane::Screen : (int)NyCarPane::Rear;
            if (!(k.broken >> pane & 1)) { k.broken |= (uint8_t)(1 << pane); say(CurbEventKind::Glass, i, c.model, at); }
        }
        alarm(i, c, 26);
    });
}
void CurbCars::blast(const Vec3& at, float radius) {
    each(m_cells, m_awake, m_groups, at, 2.5f * radius, [&](int i) {
        const CurbCar c = m_now[(size_t)i];
        if (!c.here) return;
        const CurbPose p = pose(i, c);
        const Local l(p);
        const Vec3 q = l.in(at);
        const float away = beside(nyCarInfo(c.model), q);
        if (away > 2.5f * radius) return;
        Kept& k = keep(i);
        k.rockV += (q.x > 0 ? 1.0f : -1.0f) * .6f * saturate(1.2f - away / (2.5f * radius));
        if (away < radius) {
            // The windows that look at it, all of them when it is near; the tyres on that side.
            uint8_t panes = away < .4f * radius ? 15 : (uint8_t)((q.x > 0 ? 1 << (int)NyCarPane::Right : 1 << (int)NyCarPane::Left) | (q.z > 0 ? 1 << (int)NyCarPane::Screen : 1 << (int)NyCarPane::Rear));
            if (panes & ~k.broken) say(CurbEventKind::Glass, i, c.model, p.pos + Vec3(0, 1, 0));
            k.broken |= panes;
            if (away < .4f * radius) k.flat |= q.x > 0 ? 0xA : 0x5;
        }
        alarm(i, c, 20 + 8 * roll());
    });
}

// ============================== and afterwards ===============================
void CurbCars::alarm(int place, const CurbCar& c, float seconds) {
    if (nyCarInfo(c.model).year < 1986 || c.seed % 11 < 2) return;       // it has none, or its battery is flat
    Kept& k = keep(place);
    if (k.alarm <= 0 && k.hushed > 100) return;                          // it has cried enough today
    if (k.alarm <= 0) say(CurbEventKind::AlarmOn, place, c.model, m_places[(size_t)place].at + Vec3(0, .8f, 0));
    k.alarm = std::max(k.alarm, seconds);
}
void CurbCars::nurse(float dt) {
    for (auto it = m_state.begin(); it != m_state.end();) {
        Kept& k = it->second;
        const int place = it->first;
        const CurbCar& c = m_now[(size_t)place];
        const bool was = k.apart();
        if (was) {
            k.clock += dt;
            if (k.alarm > 0) {
                k.hushed += dt;
                if ((k.alarm -= dt) <= 0) { k.alarm = 0; k.blink = .7f; k.clock = 0; say(CurbEventKind::AlarmOff, place, c.model, m_places[(size_t)place].at); }
            }
            if (k.blink > 0) {
                const float left = k.blink;
                k.blink = std::max(k.blink - dt, 0.0f);
                if (left > 3.5f && k.blink <= 3.5f) say(CurbEventKind::Door, place, c.model, m_places[(size_t)place].at);
                if (left > .7f && k.blink <= .7f) say(CurbEventKind::Chirp, place, c.model, m_places[(size_t)place].at);
            }
            // On its springs: two swings a second, gone in one. In small steps, whatever the frame.
            for (float left = dt; left > 0 && (k.rock != 0 || k.rockV != 0);) {
                const float h = std::min(left, .01f);
                left -= h;
                k.rockV += (-150 * k.rock - 5 * k.rockV) * h;
                k.rock = clampf(k.rock + k.rockV * h, -.07f, .07f);
            }
            if (std::fabs(k.rock) < 2e-4f && std::fabs(k.rockV) < 3e-3f) k.rock = k.rockV = 0;
        }
        if (was != k.apart()) touched(place);
        it = k.plain() ? m_state.erase(it) : std::next(it);
    }
    // The warden comes past in office hours.
    if ((m_nextWarden -= dt) > 0) return;
    m_nextWarden = 55 + 70 * roll();
    if (m_feed.hour < 8 || m_feed.hour > 20) return;
    int pick = -1, met = 0;
    each(m_cells, m_awake, m_groups, m_feed.eye, 55, [&](int i) {
        const float away = lengthXZ(m_places[(size_t)i].at - m_feed.eye);
        const auto k = m_state.find(i);
        if (!m_now[(size_t)i].here || m_held[(size_t)i] || away < 8 || away > 55 || !seen(m_places[(size_t)i].at) || (k != m_state.end() && (k->second.ticket || k->second.apart()))) return;
        if (roll() * (float)++met < 1) pick = i;
    });
    if (pick < 0) return;
    const CurbCar& c = m_now[(size_t)pick];
    const CurbPose p = pose(pick, c);
    const NyCarInfo& f = nyCarInfo(c.model);
    const float kerb = c.turned ? -1.0f : 1.0f;
    const Vec3 stand = Local(p).out(Vec3(kerb * (.5f * f.wide + .55f), 0, f.cabF));
    say(CurbEventKind::Ticket, pick, c.model, stand, std::atan2(p.pos.x - stand.x, p.pos.z - stand.z), 14);
    m_state[pick].ticket = true;
    if (roll() < .12f) { m_state[pick].clamp = c.turned ? 0 : 1; say(CurbEventKind::Clamp, pick, c.model, Local(p).out(Vec3(kerb * (.5f * f.wide + .5f), 0, f.axleF)), 0, 30); }
}

} // namespace pm
