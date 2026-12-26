#include "CityMap.h"
#include "../world/LandHeight.h"
#include "../world/Roads.h"
#include <algorithm>
#include <cmath>
#include <queue>

namespace pm {

void CityMap::clear() {
    m_areas.clear(); m_names.clear(); m_places.clear();
    dropMarker();
}

void CityMap::setRoads(const RoadNet* net) {
    m_roads = net;
    m_leaving.clear();
    if (!net) return;
    m_leaving.resize((size_t)net->nodeCount());
    for (int li = 0; li < net->linkCount(); ++li) {
        m_leaving[(size_t)net->link(li).a].push_back(li * 2);
        m_leaving[(size_t)net->link(li).b].push_back(li * 2 + 1);
    }
}

void CityMap::setBounds(float x0, float z0, float x1, float z1) {
    m_x0 = x0; m_z0 = z0; m_x1 = x1; m_z1 = z1;
}

void CityMap::open(const Vec3& at) {
    m_open = true;
    m_drag = false;
    m_anchored = false;
    m_centre = Vec3(at.x, 0, at.z);
    clampView();
}

void CityMap::toScreen(const Vec3& w, float& x, float& y) const {
    x = 0.5f * m_w + (w.x - m_centre.x) * m_zoom;
    y = 0.5f * m_h - (w.z - m_centre.z) * m_zoom;
}
Vec3 CityMap::toWorld(float x, float y) const {
    return Vec3(m_centre.x + (x - 0.5f * m_w) / m_zoom, 0, m_centre.z - (y - 0.5f * m_h) / m_zoom);
}

void CityMap::clampView() {
    // The whole district at one end, a couple of blocks at the other.
    const float fit = std::min(m_w / std::max(m_x1 - m_x0, 1.0f), m_h / std::max(m_z1 - m_z0, 1.0f));
    m_zoomTo = clampf(m_zoomTo, fit * 0.92f, std::max(6.0f, fit));
    m_zoom = clampf(m_zoom, fit * 0.92f, std::max(6.0f, fit));
    const float hx = std::min(0.5f * m_w / m_zoom, 0.5f * (m_x1 - m_x0));
    const float hz = std::min(0.5f * m_h / m_zoom, 0.5f * (m_z1 - m_z0));
    m_centre.x = clampf(m_centre.x, m_x0 + hx, m_x1 - hx);
    m_centre.z = clampf(m_centre.z, m_z0 + hz, m_z1 - hz);
}

bool CityMap::update(const MapInput& in, const Vec3& player) {
    if (!m_open) return false;
    m_w = std::max(in.screenW, 1.0f);
    m_h = std::max(in.screenH, 1.0f);
    bool changed = false;

    if (in.wheel != 0.0f || in.zoomKeys != 0.0f) {
        m_zoomTo *= std::pow(1.28f, in.wheel) * std::exp(1.6f * in.zoomKeys * in.dt);
        m_anchorX = in.wheel != 0.0f && in.mouseX >= 0 ? in.mouseX : 0.5f * m_w;
        m_anchorY = in.wheel != 0.0f && in.mouseX >= 0 ? in.mouseY : 0.5f * m_h;
        m_anchor = toWorld(m_anchorX, m_anchorY);
        m_anchored = true;
    }
    clampView();
    m_zoom += (m_zoomTo - m_zoom) * (1.0f - std::exp(-14.0f * in.dt));
    if (std::fabs(m_zoomTo - m_zoom) < 0.0005f * m_zoomTo) { m_zoom = m_zoomTo; }
    if (m_anchored) {
        // Whatever was under the cursor stays under it.
        m_centre.x = m_anchor.x - (m_anchorX - 0.5f * m_w) / m_zoom;
        m_centre.z = m_anchor.z + (m_anchorY - 0.5f * m_h) / m_zoom;
        if (m_zoom == m_zoomTo) m_anchored = false;
    }

    if (in.mouseClicked) { m_drag = true; m_dragged = 0; m_lastX = in.mouseX; m_lastY = in.mouseY; }
    if (m_drag) {
        const float dx = in.mouseX - m_lastX, dy = in.mouseY - m_lastY;
        m_dragged += std::fabs(dx) + std::fabs(dy);
        if (m_dragged > 5.0f) {
            m_centre.x -= dx / m_zoom;
            m_centre.z += dy / m_zoom;
            m_anchored = false;
        }
        m_lastX = in.mouseX; m_lastY = in.mouseY;
        if (!in.mouseDown) {
            m_drag = false;
            if (m_dragged <= 5.0f) {
                float mx, my;
                toScreen(m_marker, mx, my);
                // A click on the marker takes it away.
                if (m_marked && std::fabs(mx - in.mouseX) + std::fabs(my - in.mouseY) < 14.0f) dropMarker();
                else setMarker(toWorld(in.mouseX, in.mouseY));
                changed = true;
            }
        }
    }
    if (in.panX != 0.0f || in.panY != 0.0f) {
        m_centre.x += in.panX * in.dt * 0.9f * m_h / m_zoom;
        m_centre.z += in.panY * in.dt * 0.9f * m_h / m_zoom;
        m_anchored = false;
    }
    if (in.centre) { m_centre = Vec3(player.x, 0, player.z); m_anchored = false; }
    if (in.clearMarker && m_marked) { dropMarker(); changed = true; }
    clampView();
    return changed;
}

void CityMap::setMarker(const Vec3& p) {
    m_marker = Vec3(clampf(p.x, m_x0, m_x1), 0, clampf(p.z, m_z0, m_z1));
    m_marked = true;
    m_stale = true;
}
void CityMap::dropMarker() {
    m_marked = false;
    m_route.clear(); m_full.clear(); m_bends.clear();
    m_routeLen = m_fullLen = 0;
    m_turn = Turn{};
}

// ================================= the way ===================================
namespace {
// The nearest link a traveller may use, with height: a car on a bridge is not on
// the street under it. Height is counted from the land: a marker has none, a car on a hill has.
int standOn(const RoadNet& net, const Vec3& p, bool driving, float& s) {
    int best = -1;
    float bestD = 1e18f;
    for (int li = 0; li < net.linkCount(); ++li) {
        const RoadLink& L = net.link(li);
        if (!driving && L.fast()) continue;
        float at, side;
        net.project(li, p, at, side);
        at = clampf(at, 0.0f, L.length);
        Vec3 q;
        if (L.shape >= 0) q = net.shape(L.shape).at(at, 0);
        else q = net.node(L.a).pos + L.dir * at;
        const float high = L.shape >= 0 ? Land::over(q) : q.y;       // a straight road is of the flat plan
        const float d = sq(q.x - p.x) + sq(q.z - p.z) + 9.0f * sq(high - Land::over(p));
        if (d < bestD) { bestD = d; best = li; s = at; }
    }
    return best;
}
Vec3 wayPoint(const RoadNet& net, int way, float s) {
    const RoadLink& L = net.link(way / 2);
    const float at = (way & 1) ? L.length - s : s;
    if (L.shape >= 0) return net.shape(L.shape).at(at, 0);
    Vec3 p = net.node(L.a).pos + L.dir * at;
    p.y += Land::streetAt(p.x, p.z);
    return p;
}
// Does this road go up or down with the land?
bool hilly(const RoadNet& net, int way) {
    const RoadLink& L = net.link(way / 2);
    if (!Land::street || L.shape >= 0) return false;
    for (float t : { 0.0f, 0.5f, 1.0f }) { const Vec3 p = net.node(L.a).pos + L.dir * (t * L.length); if (Land::streetAt(p.x, p.z) != 0.0f) return true; }
    return false;
}
Vec3 wayDir(const RoadNet& net, int way, float s) {
    const RoadLink& L = net.link(way / 2);
    const float at = (way & 1) ? L.length - s : s;
    const Vec3 d = L.shape >= 0 ? net.shape(L.shape).tangent(at) : L.dir;
    return (way & 1) ? -d : d;
}
}

bool CityMap::findPath(const Vec3& from, float heading, bool driving, const Vec3& to,
                       std::vector<int>& ways, float& startS, float& endS, float turnBack, int endDir) const {
    ways.clear();
    if (!m_roads || m_roads->linkCount() == 0) return false;
    const RoadNet& net = *m_roads;
    float sa = 0, sb = 0;
    const int la = standOn(net, from, driving, sa), lb = standOn(net, to, driving, sb);
    if (la < 0 || lb < 0) return false;
    auto open = [&](int way) { return !driving || net.link(way / 2).lanes[way & 1] > 0; };
    auto cost = [&](int way, float len) {
        return driving ? len / std::max(net.link(way / 2).speed, 1.0f) : len;
    };
    const size_t n = (size_t)net.linkCount() * 2;
    std::vector<float> best(n, 1e18f);
    std::vector<int> back(n, -1);
    using Item = std::pair<float, int>;
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> open_;
    const Vec3 face(std::sin(heading), 0, std::cos(heading));
    for (int d = 0; d < 2; ++d) {
        const int w = la * 2 + d;
        if (!open(w)) continue;
        const float len = net.link(la).length, s = d ? len - sa : sa;
        // Turning round in the road costs something, but it can be done.
        float c = cost(w, len - s);
        if (driving && dot(wayDir(net, w, s), face) < -0.2f) c += net.link(la).fast() ? 1e6f : turnBack;
        best[(size_t)w] = c;
        open_.push({ c, w });
    }
    // Straight there along the one link, if it lies ahead.
    int direct = -1;
    float goal = 1e18f;
    if (la == lb)
        for (int d = 0; d < 2; ++d)
            if ((endDir < 0 || d == endDir) && open(la * 2 + d) && (d ? sb <= sa : sb >= sa)) {
                float c = cost(la * 2 + d, std::fabs(sb - sa));
                if (driving && dot(wayDir(net, la * 2 + d, d ? net.link(la).length - sa : sa), face) < -0.2f) c += turnBack;
                if (c < goal) { goal = c; direct = la * 2 + d; }
            }
    int last = -1;                         // the way before the goal's own link
    int lastDir = 0;
    while (!open_.empty()) {
        const Item it = open_.top();
        open_.pop();
        const int w = it.second;
        if (it.first > best[(size_t)w]) continue;
        if (it.first >= goal) break;
        const RoadLink& L = net.link(w / 2);
        const int node = (w & 1) ? L.a : L.b;
        const bool flow = net.node(node).freeFlow;
        const Vec3 in = wayDir(net, w, L.length);
        for (int x : m_leaving[(size_t)node]) {
            if (x / 2 == w / 2 || !open(x)) continue;
            if (!driving && net.link(x / 2).fast()) continue;
            const Vec3 out = wayDir(net, x, 0);
            if (flow && dot(in, out) < 0.5f) continue;         // no turning back on a highway
            // Lights and corners cost time that length does not show.
            const float turn = driving && !flow ? (net.node(node).signalled ? 7.0f : 2.0f) + (dot(in, out) > 0.7f ? 0.0f : 4.0f) : 0.0f;
            const float len = net.link(x / 2).length;
            if (x / 2 == lb && (endDir < 0 || (x & 1) == endDir)) {
                const float c = it.first + turn + cost(x, (x & 1) ? len - sb : sb);
                if (c < goal) { goal = c; last = w; lastDir = x & 1; direct = -1; }
            }
            const float c = it.first + turn + cost(x, len);
            if (c < best[(size_t)x]) { best[(size_t)x] = c; back[(size_t)x] = w; open_.push({ c, x }); }
        }
    }
    if (goal > 1e17f) return false;
    if (direct >= 0) ways.push_back(direct);
    else {
        ways.push_back(lb * 2 + lastDir);
        for (int w = last; w >= 0; w = back[(size_t)w]) ways.push_back(w);
        std::reverse(ways.begin(), ways.end());
    }
    startS = (ways.front() & 1) ? net.link(la).length - sa : sa;
    endS = (ways.back() & 1) ? net.link(lb).length - sb : sb;
    return true;
}

std::vector<RoutePoint> CityMap::driveLine(const std::vector<int>& ways, float s0, float s1) const {
    std::vector<RoutePoint> out;
    for (size_t i = 0; i < ways.size(); ++i) {
        const RoadLink& L = m_roads->link(ways[i] / 2);
        const int d = ways[i] & 1;
        const float len = L.length;
        const float in = L.trim[d], cut = L.trim[1 - d];
        const float a = i == 0 ? std::max(s0, in) : in, b = i + 1 == ways.size() ? std::min(s1, len - cut) : len - cut;
        if (b - a < 0.5f) continue;
        const float side = L.laneOffset(d, std::max(L.lanes[d] - 1, 0));
        const int n = std::max(1, (int)((b - a) / (hilly(*m_roads, ways[i]) ? 3.0f : 6.0f)));       // a longer chord would cut the crest
        for (int k = 0; k <= n; ++k) {
            const float s = lerpf(a, b, (float)k / (float)n);
            const Vec3 t = wayDir(*m_roads, ways[i], s);
            const Vec3 right = normalizeSafe(Vec3(t.z, 0, -t.x), Vec3(1, 0, 0));
            const Vec3 p = wayPoint(*m_roads, ways[i], s) + right * side;
            if (!out.empty() && length(p - out.back().p) < 1.0f) continue;
            out.push_back({ p, L.speed });
        }
    }
    return out;
}

void CityMap::build(const Vec3& from, float heading, bool driving) {
    m_full.clear(); m_bends.clear();
    m_fullLen = 0;
    m_builtDriving = driving;
    m_stale = false;
    std::vector<int> ways;
    float s0, s1;
    if (!findPath(from, heading, driving, m_marker, ways, s0, s1)) return;
    const RoadNet& net = *m_roads;
    auto add = [&](const Vec3& p) {
        if (!m_full.empty()) {
            const float d = length(p - m_full.back());
            if (d < 0.5f) return;
            m_fullLen += d;
        }
        m_full.push_back(p);
    };
    add(from);
    for (size_t i = 0; i < ways.size(); ++i) {
        const float len = net.link(ways[i] / 2).length;
        const float a = i == 0 ? s0 : 0.0f, b = i + 1 == ways.size() ? s1 : len;
        const bool bent = net.link(ways[i] / 2).shape >= 0;
        const int n = bent ? std::max(1, (int)((b - a) / 10.0f)) : 1;
        for (int k = 0; k <= n; ++k) add(wayPoint(net, ways[i], lerpf(a, b, (float)k / (float)n)));
        if (i + 1 < ways.size()) {
            const Vec3 in = wayDir(net, ways[i], len), out = wayDir(net, ways[i + 1], 0);
            const float side = in.z * out.x - in.x * out.z;
            const bool ramp = net.link(ways[i + 1] / 2).cls == RoadClass::Ramp &&
                              net.link(ways[i] / 2).cls != RoadClass::Ramp;
            if (std::fabs(side) > 0.5f || ramp)
                m_bends.push_back({ m_fullLen, std::fabs(side) > 0.5f ? (side > 0 ? 1 : -1) : 1, ways[i + 1] / 2 });
        }
    }
    add(m_marker + Vec3(0, Land::streetAt(m_marker.x, m_marker.z), 0));
}

void CityMap::updateRoute(const Vec3& from, float heading, bool driving) {
    if (!m_marked) return;
    if (lengthXZ(from - m_marker) < 12.0f) { dropMarker(); return; }      // there
    // Where on the route the traveller is, and how far off it.
    size_t seg = 0;
    float at = 0, off = 1e9f, run = 0, t = 0;
    for (size_t i = 0; i + 1 < m_full.size(); ++i) {
        const Vec3 d = m_full[i + 1] - m_full[i];
        const float len = std::max(length(d), 1e-3f);
        const float u = clampf(dot(from - m_full[i], d) / (len * len), 0.0f, 1.0f);
        const float o = length(m_full[i] + d * u - from);
        if (o < off) { off = o; seg = i; t = u; at = run + u * len; }
        run += len;
    }
    if (m_cooldown > 0) m_cooldown -= 1.0f;
    if (m_stale || driving != m_builtDriving || (off > 26.0f && m_cooldown <= 0)) {
        build(from, heading, driving);
        m_cooldown = 60.0f;                // calls, about a second
        seg = 0; t = 0; at = 0;
    }
    m_route.clear();
    m_turn = Turn{};
    if (m_full.size() < 2) { m_routeLen = lengthXZ(from - m_marker); return; }
    m_route.push_back(lerp(m_full[seg], m_full[seg + 1], t));
    m_route.insert(m_route.end(), m_full.begin() + (std::ptrdiff_t)seg + 1, m_full.end());
    m_routeLen = m_fullLen - at;
    for (const Bend& b : m_bends) {
        if (b.at < at + 4.0f) continue;
        m_turn = { b.at - at, b.side, m_roads->streetName(b.link), true };
        break;
    }
}

} // namespace pm
