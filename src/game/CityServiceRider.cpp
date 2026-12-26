#include "CityServiceRider.h"
#include "CityMap.h"
#include "../world/Highway.h"
#include "../world/NewYork.h"
#include "../world/Roads.h"
#include <algorithm>
#include <cmath>
#include <queue>

namespace pm {

namespace {
Vec3 flat(const Vec3& v) { return normalizeSafe(Vec3(v.x, 0, v.z), Vec3(0, 0, 1)); }
Vec3 rightOf(const Vec3& f) { return Vec3(f.z, 0, -f.x); }
int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
LaneRef kerbLane(const RoadNet& net, int way) { return { way / 2, way & 1, net.link(way / 2).lanes[way & 1] - 1 }; }
}

// ================================ the net ====================================
void ServiceRoads::build(const RoadNet& net, const Decks* decks) {
    m_net = &net;
    const size_t n = (size_t)net.linkCount();
    m_leaving.assign((size_t)net.nodeCount(), {});
    m_bus.assign(2 * n, 0);
    m_shut.assign(2 * n, 0);
    m_high.assign(n, 1e9f);
    for (int w = 0; w < (int)(2 * n); ++w) {
        const RoadLink& L = net.link(w / 2);
        // The other side of the river has its own.
        if (L.lanes[w & 1] <= 0 || std::max(net.node(L.a).pos.x, net.node(L.b).pos.x) > ny::kDriveX + 60.0f) { m_shut[(size_t)w] = 1; continue; }
        m_leaving[(size_t)((w & 1) ? L.b : L.a)].push_back(w);
        if (!decks) continue;
        for (float s = 0; s < length(w); s += 2.0f) {
            const Vec3 p = spot(w, s);
            m_high[(size_t)w / 2] = std::min(m_high[(size_t)w / 2], decks->ceiling(p.x, p.z, p.y + 1.5f) - p.y);
        }
    }
    ServiceManners m;
    m.fast = false;
    m.high = 3.9f;                       // the highest of them
    findStubs(m, m_stub[1]);
    m.narrow = false;
    findStubs(m, m_stub[0]);
}

float ServiceRoads::length(int way) const { return m_net->laneLength(kerbLane(*m_net, way)); }
Vec3 ServiceRoads::spot(int way, float s) const { return m_net->lanePoint(kerbLane(*m_net, way), s); }
Vec3 ServiceRoads::dir(int way, float s) const { return m_net->laneDirAt(kerbLane(*m_net, way), s); }

void ServiceRoads::banBus(const Vec3& at, const Vec3& way) {
    const int w = wayAt(at, way);
    if (w >= 0) m_bus[(size_t)w] = 1;
}

int ServiceRoads::wayAt(const Vec3& p, const Vec3& f) const {
    const int l = m_net->nearestLink(p, 6.0f);
    if (l < 0) return -1;
    for (int d = 0; d < 2; ++d) {
        if (m_net->link(l).lanes[d] <= 0) continue;
        float s, side;
        m_net->project(l, p, s, side);
        const Vec3 way = m_net->laneDirAt({ l, d, 0 }, std::max((d ? m_net->link(l).length - s : s) - m_net->link(l).trim[d], 0.0f));
        if (dot(way, f) > 0.3f) return l * 2 + d;
    }
    return -1;
}

bool ServiceRoads::open(int way, const ServiceManners& m) const {
    const RoadLink& L = m_net->link(way / 2);
    if (m_shut[(size_t)way] || m_net->shut(way / 2)) return false;
    if (L.fast() && !m.fast) return false;
    if (!m.narrow && !L.fast() && L.lanes[way & 1] < 2) return false;
    return m_high[(size_t)way / 2] > m.high + 0.35f;
}

// Can one get from here to most of the city without a highway? Some streets end at a
// ramp, and somebody who is not let up there would stand at it for good.
void ServiceRoads::findStubs(const ServiceManners& m, std::vector<uint8_t>& stub) const {
    stub.assign(m_shut.size(), 1);
    std::vector<int> todo, seen(m_shut.size(), -1);
    for (int w = 0; w < (int)m_shut.size(); ++w) {
        if (!open(w, m)) continue;
        todo.assign(1, w);
        seen[(size_t)w] = w;
        for (size_t i = 0; i < todo.size() && todo.size() < 80; ++i) {
            const int at = todo[i];
            const RoadLink& L = m_net->link(at / 2);
            const Vec3 in = dir(at, length(at));
            for (int x : m_leaving[(size_t)((at & 1) ? L.a : L.b)])
                if (x / 2 != at / 2 && seen[(size_t)x] != w && open(x, m) && dot(in, dir(x, 0)) > -0.6f) { seen[(size_t)x] = w; todo.push_back(x); }
        }
        stub[(size_t)w] = todo.size() < 80;
    }
}

float ServiceRoads::sideOf(const RoadNet& net, int way, const ServiceManners& m) {
    const RoadLink& L = net.link(way / 2);
    if (m.inner && L.lanes[way & 1] > 1) return -L.laneWidth;
    return std::min(m.side, L.toSide() - m.wide - 0.07f);
}

bool ServiceRoads::find(const ServiceManners& m, int from, float s0, int to, float s1, std::vector<int>& ways) {
    ways.clear();
    if (from < 0 || to < 0 || !open(to, m)) return false;
    if (from == to && s1 > s0 + 8.0f) { ways.push_back(from); return true; }
    const size_t n = m_shut.size();
    m_best.assign(n, 1e18f);
    m_back.assign(n, -1);
    using Item = std::pair<float, int>;
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> todo;
    todo.push({ 0.0f, from });
    bool first = true;
    int last = -1;
    while (!todo.empty()) {
        const Item it = todo.top();
        todo.pop();
        const int w = it.second;
        if (!first && it.first > m_best[(size_t)w]) continue;
        const RoadLink& L = m_net->link(w / 2);
        const RoadNode& N = m_net->node((w & 1) ? L.a : L.b);
        if (!first && w == to) { last = w; break; }
        first = false;
        const Vec3 in = dir(w, length(w));
        for (int x : m_leaving[(size_t)((w & 1) ? L.a : L.b)]) {
            if (x / 2 == w / 2 || !open(x, m)) continue;
            const RoadLink& X = m_net->link(x / 2);
            const Vec3 out = dir(x, 0);
            const float ahead = dot(in, out), side = dot(rightOf(in), out);
            if (N.freeFlow && ahead < 0.5f) continue;
            if (ahead < -0.6f) continue;
            float c = X.length / std::min(X.speed * m.hurry, m.top) + (m_bus[(size_t)x] ? m.bus : 0.0f);
            if (!N.freeFlow) c += N.signalled ? 7.0f : 3.0f;
            if (!N.freeFlow && ahead < 0.7f) c += side > 0 ? m.right : m.left;
            if (it.first + c < m_best[(size_t)x]) { m_best[(size_t)x] = it.first + c; m_back[(size_t)x] = w; todo.push({ it.first + c, x }); }
        }
    }
    if (last < 0) return false;
    // `from` may be come by again when the goal is behind on the same way.
    for (int w = last; w >= 0 && ways.size() < 200; w = m_back[(size_t)w]) { ways.push_back(w); if (w == from && ways.size() > 1) break; }
    std::reverse(ways.begin(), ways.end());
    return ways.front() == from;
}

// ================================ the rider ==================================
bool ServiceRider::place(const RoadNet& net, const Vec3& p, const ServiceManners& m) {
    m_base.clear(); m_right.clear(); m_p.clear(); m_f.clear(); m_off.clear(); m_cross.clear(); changes.clear();
    next = 0;
    ride.cfg.half = m_half = m.half;
    ride.cfg.width = 2.0f * m.wide;
    ride.cfg.accel = m.accel;
    ride.cfg.brake = m.brake;
    ride.cfg.corner = m.corner;
    ride.cfg.hurry = m.hurry;
    ride.cfg.gap = m.gap;
    m_axle = 0.6f * m.half;
    m_most = 99.0f;
    m_from = m_end = m_bend = m_pitch = m_speed = 0.0f;
    m_slip = Vec3();
    if (!ride.place(net, p)) return false;
    m_pos = ride.pos();
    m_yaw = ride.yaw();
    m_pitch = ride.pitch();
    return true;
}

Vec3 ServiceRider::at(float s) const {
    if (empty()) return m_pos;
    // A curve through the samples: a bicycle is shorter than the step between them.
    const float u = s / kStep + (float)m_behind;
    const int n = (int)m_p.size(), i = clampi((int)std::floor(u), 0, n - 2);
    const float t = clampf(u - (float)i, 0.0f, 1.0f);
    const Vec3 &b = m_p[(size_t)i], &c = m_p[(size_t)i + 1], &a = m_p[(size_t)std::max(i - 1, 0)], &d = m_p[(size_t)std::min(i + 2, n - 1)];
    const Vec3 v = (c - a) * 0.5f, w = (d - b) * 0.5f;
    const float t2 = t * t, t3 = t2 * t;
    return b * (2 * t3 - 3 * t2 + 1) + v * (t3 - 2 * t2 + t) + c * (3 * t2 - 2 * t3) + w * (t3 - t2);
}
Vec3 ServiceRider::dirAt(float s) const { return empty() ? forward() : m_f[(size_t)clampi(index(s), 0, (int)m_f.size() - 1)]; }
float ServiceRider::offAt(float s) const {
    if (m_off.empty()) return 0.0f;
    const float u = s / kStep + (float)m_behind;
    const int n = (int)m_off.size(), i = clampi((int)std::floor(u), 0, std::max(n - 2, 0));
    return lerpf(m_off[(size_t)i], m_off[(size_t)std::min(i + 1, n - 1)], clampf(u - (float)i, 0.0f, 1.0f));
}
Vec3 ServiceRider::baseAt(float s) const { return empty() ? m_pos : m_base[(size_t)clampi(index(s), 0, (int)m_base.size() - 1)]; }

int ServiceRider::wayNow() const {
    if (m_cross.empty()) return -1;
    const float here = s();
    int w = m_cross.front().wayIn;
    for (const ServiceCross& c : m_cross) if (here > 0.5f * (c.in + c.out)) w = c.wayOut;
    return w;
}

bool ServiceRider::settled() const {
    if (empty()) return true;
    const float here = s();
    for (const ServiceCross& c : m_cross)
        if (here + m_half + 12.0f > c.in && here - m_half - 7.0f < c.out) return false;
    for (float d = -m_axle - kStep; d < m_half + 6.0f; d += kStep)
        if (std::fabs(offAt(here + d) - offAt(here)) > 0.02f) return false;
    return std::fabs(m_bend) < 0.01f && std::fabs(std::remainder(m_yaw - ride.yaw(), TWO_PI)) < 0.03f;
}

void ServiceRider::lay(size_t from) {
    const size_t n = m_base.size();
    for (size_t i = from; i < n; ++i) m_p[i] = m_base[i] + m_right[i] * m_off[i];
    for (size_t i = from > 0 ? from - 1 : 0; i < n; ++i) {
        const Vec3 d = m_p[std::min(i + 1, n - 1)] - m_p[i > 0 ? i - 1 : 0];
        m_f[i] = lengthXZ(d) > 0.01f ? flat(d) : i > 0 ? m_f[i - 1] : forward();
    }
}

// The line may have moved under the body as well: the body stays, and drives over to it.
void ServiceRider::relay(size_t from) {
    lay(from);
    m_slip = m_pos - (at(s() + m_axle) + at(s() - m_axle)) * 0.5f;
}

bool ServiceRider::drive(const CityMap& map, const ServiceRoads& roads, const std::vector<int>& ways, float s1,
                         const ServiceManners& m, bool between, float kerb) {
    if (ways.empty()) return false;
    // LaneRider asks the map for the way; with a place on every link of ours there is
    // only one it can find.
    std::vector<Vec3> via;
    for (size_t i = 1; i + 1 < ways.size(); ++i) via.push_back(roads.spot(ways[i], 0.5f * roads.length(ways[i])));
    via.push_back(roads.spot(ways.back(), s1));
    const float off0 = offAt(s());
    if (!ride.goVia(map, via)) return false;
    m_from = ride.gone();
    m_end = ride.left();
    m_behind = (int)(1.3f * m_half / kStep) + 2;
    const size_t n = (size_t)(m_behind + (int)((m_end + 0.95f * m_half) / kStep) + 3);
    m_base.resize(n); m_right.resize(n); m_p.resize(n); m_f.resize(n); m_off.assign(n, 0.0f);
    // LaneRider keeps a short straight tail behind itself; ours goes on as straight.
    const float tail = 1.25f * m_half;
    const Vec3 end = ride.aheadAt(-tail), back = normalizeSafe(end - ride.aheadAt(-0.5f * tail), forward() * -1.0f);
    const float nose = m_end + 0.9f * m_half;
    const Vec3 tip = ride.aheadAt(nose), on = normalizeSafe(tip - ride.aheadAt(m_end), forward());
    for (size_t i = 0; i < n; ++i) {
        const float d = ((float)i - (float)m_behind) * kStep;
        m_base[i] = d < -tail ? end + back * (-tail - d) : d > nose ? tip + on * (d - nose) : ride.aheadAt(d);
    }
    for (size_t i = 0; i < n; ++i) m_right[i] = rightOf(flat(m_base[std::min(i + 1, n - 1)] - m_base[i > 0 ? i - 1 : 0]));

    // ---- where the junctions are along it --------------------------------------
    const RoadNet& net = roads.net();
    m_cross.clear();
    changes.clear();
    next = 0;
    auto nearest = [&](const Vec3& p, float a, float reach) {
        float best = 1e18f, where = a;
        for (int i = std::max(index(a), 0); i < (int)n && (float)(i - m_behind) * kStep < a + reach; ++i) {
            const float d = lengthSq(m_base[(size_t)i] - p);
            if (d < best) { best = d; where = (float)(i - m_behind) * kStep; }
        }
        // Between two samples: LaneRider stops with half a metre to spare, and so exactly.
        const int i = clampi(index(where + 0.01f), 0, (int)n - 1);
        const Vec3 f = flat(m_base[(size_t)std::min(i + 1, (int)n - 1)] - m_base[(size_t)std::max(i - 1, 0)]);
        return where + clampf(dot(p - m_base[(size_t)i], f), -kStep, kStep);
    };
    float along = 0.0f;
    for (size_t i = 0; i + 1 < ways.size(); ++i) {
        const RoadLink& L = net.link(ways[i] / 2);
        ServiceCross c;
        c.node = (ways[i] & 1) ? L.a : L.b;
        c.wayIn = ways[i]; c.wayOut = ways[i + 1];
        const Vec3 in = roads.dir(c.wayIn, roads.length(c.wayIn)), out = roads.dir(c.wayOut, 0.0f);
        c.in = nearest(roads.spot(c.wayIn, roads.length(c.wayIn)), along, roads.length(c.wayIn) + 25.0f);
        c.out = std::max(nearest(roads.spot(c.wayOut, 0.0f), c.in, 50.0f), c.in + 1.0f);
        const float side = dot(rightOf(in), out);
        c.turn = net.node(c.node).freeFlow || dot(in, out) > 0.7f ? 0 : side > 0 ? 1 : -1;
        c.merge = net.node(c.node).freeFlow && L.cls == RoadClass::Ramp && net.link(c.wayOut / 2).cls == RoadClass::Highway;
        along = c.out;
        m_cross.push_back(c);
    }

    // ---- which side of the lane, and which lane --------------------------------
    // Every way has a side it is driven on and one it is left on; whatever lies between
    // is a change, and one across a lane line has to be clear before it is made.
    auto set = [&](float a, float b, float x0, float x1) {
        for (int i = std::max(index(a), 0); i < (int)n && (float)(i - m_behind) * kStep <= b + kStep; ++i)
            m_off[(size_t)i] = lerpf(x0, x1, smoothstep01(((float)(i - m_behind) * kStep - a) / std::max(b - a, 0.1f)));
    };
    auto change = [&](float a, float b, float x0, float x1) {
        set(a, b, x0, x1);
        if (std::fabs(x1 - x0) > 1.5f) changes.push_back({ a, b, x0, x1, false });
    };
    float now = off0, from = 0.0f;
    set(-1.4f * m_half - kStep, m_end + m_half, now, now);
    for (size_t i = 0; i < ways.size(); ++i) {
        const RoadLink& L = net.link(ways[i] / 2);
        const int lanes = L.lanes[ways[i] & 1];
        const bool last = i + 1 == ways.size();
        const float till = last ? m_end : m_cross[i].in;
        float main = ServiceRoads::sideOf(net, ways[i], m), leave = main;
        if (between) main = leave = L.fast() ? 0.0f : lanes > 1 ? -0.63f * L.laneWidth : -1.3f - 0.4f * L.parking;
        if (last) leave = kerb == 0.0f ? main : std::min(kerb, L.toSide() - m.wide - 0.05f);
        else if (!L.fast() && !between && lanes > 1 && m.top > 5.5f) {
            if (m_cross[i].turn < 0) leave = -L.laneWidth;                               // to the left from the left
        } else if (m.inner && L.fast() && net.link(ways[i + 1] / 2).cls == RoadClass::Ramp) leave = 0.0f;
        const float pace = clampf(1.9f * std::min(L.speed * m.hurry, m.top), 9.0f, 34.0f);
        auto ramp = [&](float x0, float x1) { return std::max(pace * clampf(std::fabs(x1 - x0) / 3.5f, 0.35f, 1.0f), 6.0f); };
        const float a = from + (i == 0 ? m_half + 1.0f : 5.0f);
        const float out = last ? till - m_half - 1.0f : till - (L.fast() ? 70.0f : 34.0f);
        // Straight to the side it will leave on, when there is no room for both.
        const float r0 = ramp(now, main), r1 = ramp(main, leave);
        const bool both = std::fabs(main - leave) > 0.05f && a + r0 + r1 + 4.0f < out;
        const float first = both ? main : leave;
        if (std::fabs(first - now) > 0.05f) {
            float r = ramp(now, first);
            const float room = (last ? till - 0.6f * m_half : till - m_half - 2.0f) - a;
            r = std::min(r, std::max(room, 5.0f));
            change(a, a + r, now, first);
            set(a + r, m_end + m_half, first, first);
        }
        if (both) {
            change(out - r1, out, main, leave);
            set(out, m_end + m_half, leave, leave);
        }
        now = leave;
        if (last) break;
        // Across the junction from this side to one that the next road has.
        const RoadLink& X = net.link(ways[i + 1] / 2);
        float enter = now;
        const bool wasInner = now < -0.6f * L.laneWidth;
        if (between) enter = X.fast() ? 0.0f : X.lanes[ways[i + 1] & 1] > 1 ? -0.63f * X.laneWidth : -1.3f - 0.4f * X.parking;
        else if (X.fast() != L.fast()) enter = 0.0f;
        else if (X.lanes[ways[i + 1] & 1] < 2 || !wasInner) enter = std::min(std::max(now, 0.0f), X.toSide() - m.wide - 0.07f);
        else enter = -X.laneWidth;
        if (std::fabs(enter - now) > 0.02f) set(m_cross[i].in, m_cross[i].out, now, enter);
        if (m_cross[i].turn < 0 && wasInner && m.half > 2.4f) {
            // A long one goes in deep before it turns left, or its flank takes the nose off
            // whoever waits at the line there.
            const float q0 = m_cross[i].in, l = m_cross[i].out - q0, deep = clampf(0.45f * (m.half - 2.0f), 0.3f, 1.3f);
            for (int k = std::max(index(q0) + 1, 0); k < (int)n && (float)(k - m_behind) * kStep < q0 + l; ++k)
                m_off[(size_t)k] += deep * sq(std::sin(PI * ((float)(k - m_behind) * kStep - q0) / l));
        }
        set(m_cross[i].out, m_end + m_half, enter, enter);
        now = enter;
        from = m_cross[i].out;
    }
    lay(0);
    // Two lines never meet to the centimetre; the body goes from one to the other as it drives.
    m_back = m_rev = 0.0f;
    m_slip = m_pos - (at(m_axle) + at(-m_axle)) * 0.5f;
    return true;
}

void ServiceRider::detour(float a, float b, float off, float ramp, bool comeBack) {
    if (empty()) return;
    a = std::max(a, s() + m_axle + 2.0f * kStep);
    b = std::max(b, a + ramp);
    const float x0 = offAt(a);
    const int from = std::max(index(a), 0);
    for (int i = from; i < (int)m_off.size(); ++i) {
        const float q = (float)(i - m_behind) * kStep;
        const float in = smoothstep01((q - a) / ramp), back = comeBack ? smoothstep01((q - b) / ramp) : 0.0f;
        if (comeBack && q > b + ramp) break;
        m_off[(size_t)i] = lerpf(lerpf(x0, off, in), m_off[(size_t)i], back);
    }
    changes.erase(std::remove_if(changes.begin(), changes.end(), [&](const Change& c) { return c.b > a && c.a < (comeBack ? b + ramp : 1e9f); }), changes.end());
    if (comeBack && b + ramp < m_end) {
        const float x1 = offAt(b + ramp);
        if (std::fabs(x1 - off) > 1.5f) changes.push_back({ b, b + ramp, off, x1, false });
    }
    relay((size_t)from);
}

bool ServiceRider::postpone(Change& c, float by) {
    float room = m_end - m_half - 1.0f;
    for (const ServiceCross& x : m_cross) if (x.in > c.a) { room = x.in - m_half - 2.0f; break; }
    if (c.b + by > room) return false;
    for (const Change& o : changes) if (&o != &c && o.a >= c.a && o.a < c.b + by) return false;
    const int from = std::max(index(c.a), 0);
    c.a += by; c.b += by;
    for (int i = from; i < (int)m_off.size(); ++i) {
        const float q = (float)(i - m_behind) * kStep;
        if (q > c.b) break;
        m_off[(size_t)i] = lerpf(c.from, c.to, smoothstep01((q - c.a) / (c.b - c.a)));
    }
    relay((size_t)from);
    return true;
}

// It will not come off before the junction: through that in the lane one has, and over
// on the far side, or straight into whatever change comes next.
bool ServiceRider::defer(Change& c) {
    size_t x = 0;
    while (x < m_cross.size() && m_cross[x].in <= c.a) ++x;
    if (x == m_cross.size()) return false;
    const float room = (x + 1 < m_cross.size() ? m_cross[x + 1].in - 2.0f : m_end - 1.0f) - m_half;
    const int from = std::max(index(c.a), 0);
    Change* then = nullptr;
    for (Change& o : changes) if (&o != &c && o.a >= c.a) { then = &o; break; }
    float a = m_cross[x].out + m_half + 2.0f, b = a + c.b - c.a;
    if (then && then->a < b + 1.0f) { a = then->a; b = then->b; }
    else { then = nullptr; if (b > room) return false; }
    const float to = then ? then->to : c.to;
    for (int i = from; i < (int)m_off.size(); ++i) {
        const float q = (float)(i - m_behind) * kStep;
        if (q > b) break;
        m_off[(size_t)i] = lerpf(c.from, to, smoothstep01((q - a) / (b - a)));
    }
    if (then) { then->from = c.from; then->clear = false; c.to = c.from; c.clear = true; }
    else { c.a = a; c.b = b; }
    relay((size_t)from);
    return true;
}

float ServiceRider::behind() const { return (float)m_behind * kStep; }
float ServiceRider::steer(float base) const { return std::atan(base * m_bend); }

float ServiceRider::meets(const Vec3& p, const Vec3& fwd, float half, float halfWide, float a, float b, float wide) const {
    const int n = (int)m_p.size();
    int i = std::max(index(a), 0);
    const int last = std::min(index(b) + 1, n - 1);
    const float bound = wide + half + halfWide + kStep;
    while (i <= last) {
        const Vec3 rel = p - m_p[(size_t)i];
        const float far_ = std::sqrt(rel.x * rel.x + rel.z * rel.z);
        if (far_ > bound) { i += std::max(1, (int)((far_ - bound) / kStep)); continue; }     // it cannot be nearer than that
        const Vec3& f = m_f[(size_t)i];
        const float fa = std::fabs(fwd.x * f.x + fwd.z * f.z), fs = std::fabs(fwd.x * f.z - fwd.z * f.x);
        const float along = rel.x * f.x + rel.z * f.z, side = std::fabs(rel.x * f.z - rel.z * f.x);
        const float ra = half * fa + halfWide * fs, rs = half * fs + halfWide * fa;
        if (std::fabs(rel.y) < 2.5f && std::fabs(along) <= ra + 0.5f * kStep && side <= wide + rs)
            return (float)(i - m_behind) * kStep + along - ra;
        ++i;
    }
    return 1e9f;
}

void ServiceRider::update(float dt) {
    if (empty() || dt <= 0.0f) { ride.update(dt); m_most = 99.0f; m_speed = ride.speed(); return; }
    // LaneRider slows for the bends of its own line. Ours goes round things as well, and
    // on the outside of a bend it is longer: slow for what there really is.
    if (ride.speed() > 3.0f) {
        const float v = ride.speed(), far_ = v * v / (1.6f * ride.cfg.brake) + 6.0f, h = 2.0f * kStep;
        for (float d = 0.0f; d < far_; d += h) {
            const Vec3 a = dirAt(s() + d - 0.5f * h), b = dirAt(s() + d + 0.5f * h);
            const float k = std::fabs(a.x * b.z - a.z * b.x) / h;
            const float longer = lengthXZ(at(s() + d + 0.5f * h) - at(s() + d - 0.5f * h)) / h;
            if (k < 0.004f && longer < 1.02f) continue;
            const float top = std::max(std::sqrt(sideways / std::max(k, 1e-4f)), 3.0f) / std::max(longer, 1.0f);
            if (top < 40.0f) limit(std::sqrt(top * top + 1.6f * ride.cfg.brake * d));
        }
    }
    // Only when it matters: on a bend what is put in front is a little nearer than meant,
    // and that much is enough to keep it standing.
    if (m_most < ride.speed() + ride.cfg.accel * dt + 0.2f) {
        // LaneRider listens to one thing in front of it: something as fast as we are to
        // be, exactly as far off as it likes to keep.
        const float v = ride.speed(), ease = 1.6f * ride.cfg.brake, room = m_most < 0.02f ? -0.3f : clampf(m_most * m_most / ease, 0.08f, 0.25f);
        float d = m_half + ride.cfg.gap + 0.4f * v + room;
        if (m_most < 0.02f) d = std::min(d, std::max(0.6f, ride.left() + 0.8f));      // it does not look past its end
        // Past the end there is nowhere to put it; the end itself is slow enough by then.
        const bool past = d > ride.left() + 0.9f * m_half;
        if (past && m_most >= 0.02f && m_most < 0.6f) d = std::max(0.6f, ride.left() + 0.8f), m_most = 0.0f;
        const Vec3 a = ride.aheadAt(d), way = a - ride.aheadAt(d - 1.5f), f = lengthXZ(way) > 0.1f ? flat(way) : forward();
        if (!past || m_most < 0.02f) ride.watch(a, f * std::sqrt(std::max(m_most * m_most - ease * room, 0.0f)), 0.0f, 0.0f);
    }
    m_most = 99.0f;
    const float was = s(), stood = ride.gone();
    ride.update(dt);
    m_back = std::max(m_back - 0.35f * (ride.gone() - stood), 0.0f);
    m_rev = clampf(m_away ? 0.9f : 0.0f, m_rev - 0.8f * dt, m_rev + 0.5f * dt);
    m_away = false;
    m_back += m_rev * dt;
    const float here = s(), step = here - was;
    while (next < (int)m_cross.size() && here + m_half > m_cross[(size_t)next].in) ++next;
    const Vec3 f = at(here + m_axle), r = at(here - m_axle), d = f - r;
    const Vec3 before = m_pos;
    m_slip = m_slip * std::max(0.0f, 1.0f - std::fabs(step) / 4.0f);
    m_pos = (f + r) * 0.5f + m_slip;
    m_speed = length(m_pos - before) / dt;
    if (lengthXZ(d) > 0.2f && step > 0.0f) {
        const float turn = std::remainder(std::atan2(d.x, d.z) - m_yaw, TWO_PI), most = std::max(step / (1.4f * m_axle), 0.02f * dt);
        const float by = clampf(turn, -most, most);
        m_yaw = std::remainder(m_yaw + by, TWO_PI);
        m_bend += (by / std::max(step, 1e-4f) - m_bend) * std::min(1.0f, step / 1.5f);
        m_pitch = std::atan2(d.y, lengthXZ(d));
    }
}

} // namespace pm
