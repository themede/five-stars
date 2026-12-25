// =============================================================================
//  CarTyres.cpp - see CarTyres.h.
// =============================================================================
#include "CarTyres.h"
#include <algorithm>
#include <cmath>
#include "Collide.h"
#include "SoftContact.h"

namespace pm {

// A push back this many times what the corner stands on is a wheel run into a
// kerb: the lattice wakes for it, and the hub's mounts may bend.
static const float kHardKerb = 4.0f;

void CarTyres::fit(Vehicle& car, SoftBody& body, const CarLattice& lat, const StaticWorld& world) {
    m_world = &world;
    m_car = &car;
    m_n = lat.wheels;
    body.tyres.clear();
    for (int k = 0; k < m_n; ++k) {
        m_near[k].clear();
        m_near[k].reserve(32);
        m_tyre[k] = -1;
        if (lat.hubIn[k] < 0 || lat.hubOut[k] < 0) continue;
        SoftTyre t;
        t.in = lat.hubIn[k];
        t.out = lat.hubOut[k];
        t.radius = car.axleOf(k).tyre.radius;
        t.halfWidth = 0.5f * car.axleOf(k).tyre.width;
        m_tyre[k] = (int)body.tyres.size();
        body.addTyre(t);
    }
    m_any = false;
    car.setGroundHeightFn(&CarTyres::heightFn, this);
}

void CarTyres::placed(const Vehicle& car, const SoftBody& body) {
    for (int k = 0; k < m_n; ++k) {
        if (m_tyre[k] < 0) continue;
        const WheelState& w = car.wheel(k);
        m_at[k] = rotate(conjugate(car.rotation()), w.pos - body.pos(body.tyres[(size_t)m_tyre[k]].out));
        m_stood[k] = w.compression;
    }
    m_any = false;
}

void CarTyres::look(const Vehicle& car, float dt) {
    m_any = false;
    for (int k = 0; k < m_n; ++k) {
        m_near[k].clear();
        const WheelState& w = car.wheel(k);
        if (w.lost) continue;
        // The chassis feels the slope 32 cm either side of the wheel.
        const float r = car.tyreRadius(k), reach = r + 0.34f + length(car.velocity()) * dt * 1.5f;
        m_world->query(w.pos - Vec3(reach), w.pos + Vec3(reach, reach + car.axleOf(k).restLength, reach), m_near[k]);
        m_any |= !m_near[k].empty();
    }
}

namespace {

// Highest place of a wheel over a flat face: along the line through o in
// direction f, the stretch over the face, then y + sqrt(r^2 - u^2) - r at its
// best. Faces are convex, seen from above.
struct Over { float y = -1.0e30f, u = 0.0f; };

void overFace(const Vec3* p, int n, const Vec3& o, const Vec3& f, float r, float highest, Over& best) {
    const Vec3 nrm = cross(p[1] - p[0], p[2] - p[0]);
    if (std::fabs(nrm.y) < 1.0e-6f) return;
    float a = -r, b = r;
    for (int i = 0; i < n; ++i) {
        const Vec3 e = p[(i + 1) % n] - p[i];
        const float s = nrm.y > 0.0f ? 1.0f : -1.0f;
        // inside is where s ((q - p) x e).y <= 0, looking down
        const float c0 = s * ((o.z - p[i].z) * e.x - (o.x - p[i].x) * e.z), c1 = s * (f.z * e.x - f.x * e.z);
        if (std::fabs(c1) < 1.0e-9f) { if (c0 > 0.0f) return; continue; }
        if (c1 > 0.0f) b = std::min(b, -c0 / c1);
        else a = std::max(a, -c0 / c1);
    }
    if (a > b) return;
    const float y0 = p[0].y - (nrm.x * (o.x - p[0].x) + nrm.z * (o.z - p[0].z)) / nrm.y;
    const float s = -(nrm.x * f.x + nrm.z * f.z) / nrm.y;
    const float u = clampf(r * s / std::sqrt(1.0f + s * s), a, b);
    if (y0 + s * u > highest) return;
    const float y = y0 + s * u + std::sqrt(std::max(0.0f, r * r - u * u)) - r;
    if (y > best.y) { best.y = y; best.u = u; }
}

} // namespace

float CarTyres::rise(float x, float z, const Vec3& f, float r, float hw, float bottom, float ground,
                     const std::vector<int>& near, float* back) const {
    const float highest = std::max(bottom, ground) + SoftContacts::kClimb * r;
    const Vec3 side(f.z, 0.0f, -f.x);
    Over best;
    for (int s : near) {
        const StaticShape& sh = m_world->shape(s);
        if (sh.lo.y > highest || sh.hi.y < ground) continue;
        // Three lines round the tyre: its middle and near its shoulders.
        for (int l = -1; l <= 1; ++l) {
            const Vec3 o = Vec3(x, 0.0f, z) + side * (0.8f * hw * (float)l);
            switch (sh.kind) {
            case StaticKind::Box: {
                const float y = sh.c.y + sh.h.y;
                const Vec3 p[4] = { Vec3(sh.lo.x, y, sh.lo.z), Vec3(sh.lo.x, y, sh.hi.z), Vec3(sh.hi.x, y, sh.hi.z), Vec3(sh.hi.x, y, sh.lo.z) };
                overFace(p, 4, o, f, r, highest, best);
                break;
            }
            case StaticKind::OBox: {
                const BoxPose b = boxPose(sh.c, sh.q, sh.h);
                for (int a = 0; a < 3; ++a) {
                    if (std::fabs(b.ax[a].y) < 0.05f) continue;
                    const Vec3 c = b.c + b.ax[a] * (b.ax[a].y > 0.0f ? b.h[a] : -b.h[a]);
                    const Vec3 u = b.ax[(a + 1) % 3] * b.h[(a + 1) % 3], v = b.ax[(a + 2) % 3] * b.h[(a + 2) % 3];
                    const Vec3 p[4] = { c - u - v, c + u - v, c + u + v, c - u + v };
                    overFace(p, 4, o, f, r, highest, best);
                }
                break;
            }
            case StaticKind::Tri: {
                const Vec3 p[3] = { sh.c, sh.h, sh.t };
                overFace(p, 3, o, f, r, highest, best);
                break;
            }
            case StaticKind::Capsule: {
                // A pipe across the road: where it passes under this line.
                const Vec3 d = sh.h - sh.c;
                const float da = dot(d, side);
                const float t = std::fabs(da) > 1.0e-4f ? clampf(dot(o - sh.c, side) / da, 0.0f, 1.0f) : 0.5f;
                const Vec3 q = sh.c + d * t;
                if (std::fabs(dot(q - o, side)) > sh.r) break;
                const float u = dot(q - o, f), R = r + sh.r;
                if (std::fabs(u) >= R || q.y + sh.r > highest) break;
                const float y = q.y + std::sqrt(R * R - u * u) - r;
                if (y > best.y) { best.y = y; best.u = u * r / R; }
                break;
            }
            }
        }
    }
    if (best.y <= ground) return ground;
    if (back) *back = -best.u / std::sqrt(std::max(r * r - best.u * best.u, 0.04f * r * r));
    return best.y;
}

static Vec3 rollsAlong(const WheelState& w) {
    const Vec3 a = rotate(w.rot, Vec3(1.0f, 0.0f, 0.0f));
    return normalizeSafe(Vec3(-a.z, 0.0f, a.x), Vec3(0.0f, 0.0f, 1.0f));
}

float CarTyres::heightFn(void* user, float x, float z) {
    const CarTyres& T = *static_cast<const CarTyres*>(user);
    const float g = T.m_world->groundAt(x, z);
    if (!T.m_any) return g;
    int k = -1;
    float d = 1.0f;                              // further off it is no wheel of this car's asking
    for (int i = 0; i < T.m_n; ++i) {
        const Vec3& p = T.m_car->wheel(i).pos;
        const float e = sq(p.x - x) + sq(p.z - z);
        if (e < d) { d = e; k = i; }
    }
    if (k < 0 || T.m_near[k].empty()) return g;
    const WheelState& w = T.m_car->wheel(k);
    const float r = T.m_car->tyreRadius(k);
    return T.rise(x, z, rollsAlong(w), r, 0.5f * T.m_car->axleOf(k).tyre.width, w.pos.y - r, g, T.m_near[k]);
}

bool CarTyres::step(Vehicle& car, SoftBody& body, bool awake, float dt) {
    bool hard = false;
    for (int k = 0; k < m_n; ++k) {
        const WheelState& w = car.wheel(k);
        if (m_tyre[k] >= 0) {
            SoftTyre& t = body.tyres[(size_t)m_tyre[k]];
            t.radius = car.tyreRadius(k);
            t.axis = rotate(w.rot, Vec3(1.0f, 0.0f, 0.0f));
            t.tread = w.omega * t.radius;
            t.stands = w.contact;
            t.offset = rotate(car.rotation(), m_at[k] + Vec3(0.0f, w.compression - m_stood[k], 0.0f));
        }
        if (w.lost || !w.contact || m_near[k].empty()) continue;
        const Vec3 f = rollsAlong(w);
        const float r = car.tyreRadius(k);
        float back = 0.0f;
        rise(w.pos.x, w.pos.z, f, r, 0.5f * car.axleOf(k).tyre.width, w.pos.y - r, m_world->groundAt(w.pos.x, w.pos.z), m_near[k], &back);
        if (back == 0.0f) continue;
        // The chassis has pushed along its own slope already.
        const float push = w.load * w.contactNormal.y * back - w.load * dot(w.contactNormal, f);
        if (awake && m_tyre[k] >= 0) {
            const SoftTyre& t = body.tyres[(size_t)m_tyre[k]];
            body.addForce(t.in, f * (0.5f * push));
            body.addForce(t.out, f * (0.5f * push));
        } else {
            car.addImpulse(f * (push * dt), w.pos);
        }
        hard |= std::fabs(push) > kHardKerb * car.axleOf(k).load;
    }
    return hard;
}

} // namespace pm
