#include "DoorWalk.h"
#include <algorithm>
#include <cmath>

namespace pm {

namespace {
constexpr float kBody = 0.24f;        // a person sideways on, not their elbows

bool boxHits(const SolidBox& b, const Vec3& p, float r, float lo, float hi) {
    if (b.half.x <= 0.0f || b.center.y + b.half.y < lo || b.center.y - b.half.y > hi) return false;
    const float x = std::max(std::fabs(p.x - b.center.x) - b.half.x, 0.0f);
    const float z = std::max(std::fabs(p.z - b.center.z) - b.half.z, 0.0f);
    return x * x + z * z < r * r;
}
bool hullHits(const MovingHull& m, const Vec3& p, float r, float lo, float hi) {
    if (m.center.y + m.half.y + 0.5f < lo || m.center.y - m.half.y > hi) return false;
    const Vec3 q = rotate(conjugate(m.rot), p - m.center);
    const float x = std::max(std::fabs(q.x) - m.half.x, 0.0f), z = std::max(std::fabs(q.z) - m.half.z, 0.0f);
    return x * x + z * z < r * r;
}
bool clearAt(const NearSolids& s, const Vec3& p, float r, float lo, float hi) {
    if (s.blocks) for (const SolidBox& b : *s.blocks) if (boxHits(b, p, r, lo, hi)) return false;
    if (s.cars) for (const MovingHull& m : *s.cars) if (hullHits(m, p, r, lo, hi)) return false;
    return true;
}
bool wayClear(const NearSolids& s, const Vec3& a, const Vec3& b) {
    const int n = std::max(1, (int)std::ceil(lengthXZ(b - a) / 0.25f));
    for (int i = 1; i <= n; ++i) if (!s.free(lerp(a, b, (float)i / n), kBody)) return false;
    return true;
}
// Does a-b pass through a box about the origin? Flat, slab by slab.
bool crosses(const Vec3& a, const Vec3& b, float hx, float hz) {
    float t0 = 0.0f, t1 = 1.0f;
    const float p[2] = { a.x, a.z }, d[2] = { b.x - a.x, b.z - a.z }, h[2] = { hx, hz };
    for (int i = 0; i < 2; ++i) {
        if (std::fabs(d[i]) < 1.0e-6f) { if (std::fabs(p[i]) >= h[i]) return false; continue; }
        float u = (-h[i] - p[i]) / d[i], v = (h[i] - p[i]) / d[i];
        if (u > v) std::swap(u, v);
        t0 = std::max(t0, u);
        t1 = std::min(t1, v);
    }
    return t0 < t1 - 1.0e-4f;
}
} // namespace

bool NearSolids::free(const Vec3& p, float radius) const {
    return clearAt(*this, p, radius, p.y + 0.30f, p.y + 1.70f);
}

float NearSolids::doorRoom(const Doorway& d) const {
    const float len = d.doorLen > 0.05f ? d.doorLen : lengthXZ(d.handleOuter - d.hinge) + 0.22f;
    const Vec3 along = normalizeSafe(Vec3(d.handleOuter.x - d.hinge.x, 0, d.handleOuter.z - d.hinge.z), Vec3(0, 0, -1));
    const float lo = d.sill.y + 0.02f, hi = d.handleOuter.y + 0.15f;
    float room = 0.0f;
    for (float a = 0.10f; a <= d.openAngle + 0.049f; a += 0.05f) {
        const Vec3 way = rotate(Quat::axisAngle(normalizeSafe(d.hingeAxis, Vec3(0, 1, 0)), std::min(a, d.openAngle)), along);
        for (float r = 0.35f * len; r <= len + 0.01f; r += 0.13f * len)
            if (!clearAt(*this, d.hinge + way * r, 0.05f, lo, hi)) return room;
        room = std::min(a, d.openAngle);
    }
    return room;
}

bool DoorWalk::plan(const Vec3& from, const Vec3& goal, const Vec3& centre, float yaw, const Vec3& half, const NearSolids& around) {
    m_path.clear();
    m_next = 0;
    m_there = m_lost = false;
    m_since = m_time = 0.0f;
    m_best = 1.0e9f;
    m_on = true;
    const Quat q = Quat::rotY(yaw), qi = conjugate(q);
    auto local = [&](const Vec3& p) { Vec3 r = rotate(qi, p - centre); r.y = 0; return r; };
    auto world = [&](const Vec3& p) { Vec3 r = centre + rotate(q, p); r.y = goal.y; return r; };

    const Vec3 a = local(from), g = local(goal);
    const float cx = half.x + 0.52f, cz = half.z + 0.48f;
    // Shoulder width off the paint for a start or an end beside it. Whoever already leans on the car, or stands a
    // hand inside its box because the bumper is rounder than that, sets out from where he is.
    const bool box = half.x > 0.0f;
    const float off = std::max(std::fabs(a.x) - half.x, std::fabs(a.z) - half.z);
    const float from0 = clampf(off - 0.02f, -0.30f, 0.20f);
    if (!box || !crosses(a, g, half.x + from0, half.z + from0)) {
        if (wayClear(around, world(a), world(g))) { m_path.push_back(goal); return true; }
        if (!box) { m_on = false; return false; }
    }
    // Start, the four corners, the end: the shortest way that is open.
    const Vec3 node[6] = { a, Vec3(-cx, 0, cz), Vec3(cx, 0, cz), Vec3(cx, 0, -cz), Vec3(-cx, 0, -cz), g };
    float best[6] = { 0, 1e9f, 1e9f, 1e9f, 1e9f, 1e9f };
    int   via[6] = { -1, -1, -1, -1, -1, -1 };
    bool  done[6] = {};
    for (int pass = 0; pass < 6; ++pass) {
        int at = -1;
        for (int i = 0; i < 6; ++i) if (!done[i] && best[i] < 1e8f && (at < 0 || best[i] < best[at])) at = i;
        if (at < 0 || at == 5) break;
        done[at] = true;
        for (int i = 1; i < 6; ++i) {
            if (done[i]) continue;
            const float wide = at == 0 ? from0 : i == 5 ? 0.20f : 0.44f;
            if (crosses(node[at], node[i], half.x + wide, half.z + wide)) continue;
            const float d = best[at] + lengthXZ(node[i] - node[at]);
            if (d >= best[i] || !wayClear(around, world(node[at]), world(node[i]))) continue;
            best[i] = d;
            via[i] = at;
        }
    }
    if (best[5] > 1e8f) { m_on = false; return false; }
    for (int i = 5; i > 0; i = via[i]) m_path.insert(m_path.begin(), i == 5 ? goal : world(node[i]));
    return true;
}

Vec3 DoorWalk::steer(float dt, const Vec3& at, int& gait) {
    if (!m_on || m_path.empty()) return Vec3();
    while (m_next + 1 < m_path.size()) {
        // A corner is passed, not visited.
        if (lengthXZ(m_path[m_next] - at) > 0.26f) break;
        ++m_next;
    }
    Vec3 to = m_path[m_next] - at;
    to.y = 0.0f;
    float left = length(to);
    for (size_t i = m_next; i + 1 < m_path.size(); ++i) left += lengthXZ(m_path[i + 1] - m_path[i]);
    gait = left > 2.6f ? 1 : 0;
    m_there = left < 0.30f;
    m_time += dt;
    m_since += dt;
    if (left < m_best - 0.15f) { m_best = left; m_since = 0.0f; }
    m_lost = !m_there && (m_since > 1.3f || m_time > 14.0f);
    return normalizeSafe(to, Vec3());
}

} // namespace pm
