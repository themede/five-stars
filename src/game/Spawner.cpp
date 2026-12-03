#include "Spawner.h"
#include <algorithm>
#include <cmath>

namespace pm {

void SpawnWorld::init(uint32_t seed) {
    clear();
    m_rng = seed ? seed : 1u;
}

void SpawnWorld::clear() {
    m_n = 0;
    m_qn = 0;
    for (int i = 0; i < kMaxPoints; ++i) m_pt[i] = Point();
}

int SpawnWorld::add(const SpawnSpec& s) {
    if (m_n >= kMaxPoints) return -1;
    const int i = m_n++;
    m_pt[i] = Point();
    m_pt[i].spec = s;
    m_pt[i].cool = std::max(0.0f, s.delay);
    return i;
}

void SpawnWorld::setEnabled(int i, bool on) {
    if (i < 0 || i >= m_n) return;
    m_pt[i].spec.enabled = on;
}

void SpawnWorld::setLive(int i, int n) {
    if (i < 0 || i >= m_n) return;
    m_pt[i].live = n < 0 ? 0 : n;
}

int SpawnWorld::live(int i) const {
    if (i < 0 || i >= m_n) return 0;
    return m_pt[i].live;
}

int SpawnWorld::emitted(int i) const {
    if (i < 0 || i >= m_n) return 0;
    return m_pt[i].emitted;
}

bool SpawnWorld::exhausted(int i) const {
    if (i < 0 || i >= m_n) return true;
    const int q = m_pt[i].spec.quota;
    return q > 0 && m_pt[i].emitted >= q;
}

float SpawnWorld::coolLeft(int i) const {
    if (i < 0 || i >= m_n) return 0.0f;
    return m_pt[i].cool;
}

void SpawnWorld::release(int i, int n) {
    if (i < 0 || i >= m_n || n <= 0) return;
    m_pt[i].live = std::max(0, m_pt[i].live - n);
}

float SpawnWorld::rnd01() {
    m_rng = m_rng * 1664525u + 1013904223u;
    return (float)((m_rng >> 8) & 0xFFFFFF) / 16777215.0f;
}

Vec3 SpawnWorld::scatter(const SpawnSpec& s) {
    const float ang = rnd01() * TWO_PI;
    const float r = s.radius * std::sqrt(rnd01());
    return Vec3(s.pos.x + std::cos(ang) * r, s.pos.y,
                s.pos.z + std::sin(ang) * r);
}

bool SpawnWorld::viewerBlocks(const Point& p, const Vec3& viewPos,
                              const Vec3& viewFwd) const {
    const Vec3 d = p.spec.pos - viewPos;
    const float dist = lengthXZ(d);
    if (dist < p.spec.minView) return true;
    if (dist > p.spec.maxView) return true;
    if (p.spec.behind <= 0.0f) return false;
    const Vec3 fwd = normalizeSafe(Vec3(viewFwd.x, 0, viewFwd.z), Vec3(0, 0, 1));
    const float along = dist > 1e-4f ? (d.x * fwd.x + d.z * fwd.z) / dist : 1.0f;
    // Looking straight at a close nest: wait. A far one, or one behind the
    // shoulder, may restock - that is how a square fills in again.
    const float near = p.spec.maxView * p.spec.behind;
    return along > 0.35f && dist < near;
}

void SpawnWorld::push(const SpawnEvent& e) {
    if (m_qn >= kMaxQueue) return;
    m_q[m_qn++] = e;
}

void SpawnWorld::update(float dt, const Vec3& viewPos, const Vec3& viewFwd) {
    if (dt <= 0.0f) return;
    dt = clampf(dt, 1.0f / 480.0f, 0.25f);

    for (int i = 0; i < m_n; ++i) {
        Point& p = m_pt[i];
        if (p.cool > 0.0f) p.cool = std::max(0.0f, p.cool - dt);
        if (!p.spec.enabled) continue;
        if (exhausted(i)) continue;
        if (p.live >= p.spec.maxLive) continue;
        if (p.cool > 0.0f) continue;
        if (viewerBlocks(p, viewPos, viewFwd)) continue;

        const int room = p.spec.maxLive - p.live;
        int n = p.spec.burst < 1 ? 1 : p.spec.burst;
        if (n > room) n = room;
        if (p.spec.quota > 0) {
            const int left = p.spec.quota - p.emitted;
            if (n > left) n = left;
        }
        if (n <= 0) continue;

        for (int k = 0; k < n; ++k) {
            SpawnEvent e;
            e.point = i;
            e.kind = p.spec.kind;
            e.pos = scatter(p.spec);
            e.yaw = p.spec.yaw + (rnd01() - 0.5f) * 1.2f;
            push(e);
            p.live += 1;
            p.emitted += 1;
        }
        p.cool = std::max(0.05f, p.spec.cooldown);
        p.started = true;
    }
}

bool SpawnWorld::consume(SpawnEvent& out) {
    if (m_qn <= 0) return false;
    out = m_q[0];
    for (int i = 1; i < m_qn; ++i) m_q[i - 1] = m_q[i];
    --m_qn;
    return true;
}

} // namespace pm
