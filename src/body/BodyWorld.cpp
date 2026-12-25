// =============================================================================
//  BodyWorld.cpp - see the header.
// =============================================================================
#include "BodyWorld.h"
#include <chrono>

namespace pm {

namespace {
bool there(const Vec3& c, const Vec3& h) { return c.y > -100.0f && h.x > 0.0f && h.y > 0.0f && h.z > 0.0f; }
bool post(const Vec3& h) {
    const float wide = std::max(h.x, h.z), thin = std::min(h.x, h.z);
    return wide <= 0.25f && thin > 0.6f * wide && h.y > 3.0f * wide;
}
} // namespace

void BodyWorld::init() {
    m_static.build();
    m_phys.init(&m_static, 0);
    m_phys.maxStepsPerFrame = 18;               // 15 frames a second, whole
}

void BodyWorld::put(size_t i, const Vec3& c, const Vec3& half) {
    const bool in = there(c, half);
    if (i == m_seen.size()) {
        m_seen.push_back({ c, half });
        m_shape.push_back(in && post(half)
            ? m_static.addCapsule(c - Vec3(0, half.y, 0), c + Vec3(0, half.y, 0), std::max(half.x, half.z))
            : m_static.addBox(c, in ? half : Vec3(0.01f)));
        if (!in) m_static.disable(m_shape.back());
        m_dirty = true;
        return;
    }
    BodyBox& was = m_seen[i];
    if (was.center.x == c.x && was.center.y == c.y && was.center.z == c.z &&
        was.half.x == half.x && was.half.y == half.y && was.half.z == half.z) return;
    was = { c, half };
    m_dirty = true;
    const int s = m_shape[i];
    if (!in) { m_static.disable(s); return; }
    if (m_static.shape(s).kind == StaticKind::Box) m_static.moveBox(s, c, half);
    m_static.enable(s);
}

void BodyWorld::finish() {
    if (m_dirty) m_static.build();
    m_dirty = false;
}

void BodyWorld::movers(const BodyBox* box, const Quat* turn, const Vec3* vel, int count) {
    RigidSet& R = m_phys.rigids();
    while ((int)m_mover.size() < count) {
        RigidBody b;
        b.shape = RigidShapeKind::Box;
        b.kinematic = true;
        b.half = Vec3(0.9f, 0.7f, 2.1f);
        b.x = b.xp = Vec3(0.0f, -1000.0f, 0.0f);
        m_mover.push_back(R.addBody(b));
    }
    for (int i = 0; i < (int)m_mover.size(); ++i) {
        RigidBody& b = R.body(m_mover[(size_t)i]);
        if (i >= count) {
            if (b.x.y > -900.0f) { b.x = b.xp = Vec3(0.0f, -1000.0f, 0.0f); b.v = b.w = Vec3(); }
            continue;
        }
        b.half = box[i].half;
        b.x = box[i].center;
        b.q = turn[i];
        b.v = vel[i];
        b.w = Vec3();
    }
}

void BodyWorld::step(float dt, const Vec3& eye) {
    m_company.eye = eye;
    m_ms = 0.0f;
    const auto t = std::chrono::high_resolution_clock::now();
    m_phys.step(dt);                            // with everybody parked: the clock, and next to nothing
    m_ms = std::chrono::duration<float, std::milli>(std::chrono::high_resolution_clock::now() - t).count();
}

} // namespace pm
