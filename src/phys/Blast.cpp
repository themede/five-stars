// =============================================================================
//  Blast.cpp - patches, what hides them, and the shove.
// =============================================================================
#include "Blast.h"
#include <algorithm>
#include <cmath>

namespace pm {

// Nothing the solver moves is asked to go faster than this: a carton beside a
// charge would be in shreds, not on its way at the speed of a bullet.
static const float kFastest = 35.0f, kSpin = 40.0f;     // m/s, rad/s
static const float kLeast = 0.05f;                      // m/s: further off it is not worth a look

// Sadovsky's textbook fits for a charge in the open. The impulse is that of
// the passing wave, 200 W^(2/3) / R, half as much again and a little on a
// small thing that faces it (the wave piles up on the front and is let off
// round the edges), and close in the fumes themselves, W at some 3 km/s
// spread over a sphere.
BlastAt blastAt(float tnt, float r) {
    BlastAt a;
    if (tnt <= 0.0f) return a;
    const float c = std::cbrt(tnt);
    r = std::max(r, 0.25f * c);
    const float z = r / c;
    a.pressure = 1.0e6f * (0.084f / z + 0.27f / (z * z) + 0.7f / (z * z * z));
    a.impulse = 1.6f * 200.0f * c * c / r + 240.0f * tnt / (r * r);
    return a;
}

namespace {

struct Patch { Vec3 p, n; float area; };

// The outside of a body in patches that face `from`. At most 64.
int patches(const RigidBody& b, const Vec3& from, Patch* out) {
    int n = 0;
    auto add = [&](const Vec3& local, const Vec3& normal, float area) {
        const Vec3 p = b.x + rotate(b.q, local), nn = rotate(b.q, normal);
        if (n < 64 && dot(from - p, nn) > 0.0f) out[n++] = { p, nn, area };
    };
    if (b.shape == RigidShapeKind::Box) {
        const Vec3 h = b.half;
        for (int s = -1; s <= 1; s += 2)
            for (int i = -1; i <= 1; ++i)
                for (int j = -1; j <= 1; ++j) {
                    const float u = (float)i * 2.0f / 3.0f, v = (float)j * 2.0f / 3.0f, d = (float)s;
                    add(Vec3(d * h.x, u * h.y, v * h.z), Vec3(d, 0, 0), 4.0f * h.y * h.z / 9.0f);
                    add(Vec3(u * h.x, d * h.y, v * h.z), Vec3(0, d, 0), 4.0f * h.x * h.z / 9.0f);
                    add(Vec3(u * h.x, v * h.y, d * h.z), Vec3(0, 0, d), 4.0f * h.x * h.y / 9.0f);
                }
        return n;
    }
    // Round: rings of eight, of equal area on the ball.
    const float r = b.radius, h = b.shape == RigidShapeKind::Capsule ? b.half.y : 0.0f;
    for (int k = 0; k < 4; ++k) {
        const float y = -0.75f + 0.5f * (float)k, w = std::sqrt(1.0f - y * y);
        for (int i = 0; i < 8; ++i) {
            const float a = 2.0f * PI * ((float)i + 0.5f * (float)(k & 1)) / 8.0f;
            const Vec3 d(w * std::cos(a), y, w * std::sin(a));
            add(Vec3(d.x * r, d.y * r + (y > 0.0f ? h : -h), d.z * r), d, 4.0f * PI * r * r / 32.0f);
        }
    }
    if (h > 0.0f)
        for (int k = 0; k < 4; ++k)
            for (int i = 0; i < 8; ++i) {
                const float a = 2.0f * PI * (float)i / 8.0f;
                const Vec3 d(std::cos(a), 0, std::sin(a));
                add(Vec3(d.x * r, h * (-0.75f + 0.5f * (float)k), d.z * r), d, 2.0f * PI * r * 2.0f * h / 32.0f);
            }
    return n;
}

// The tongues: a slow wave over the directions, another for every place.
float tongues(const Blast& b, float tnt, const Vec3& d, float r) {
    const float z = r / std::cbrt(tnt), k = b.rough * saturate(1.5f - z / 3.0f);
    if (k <= 0.0f) return 1.0f;
    const float s = b.at.x * 12.9f + b.at.y * 37.7f + b.at.z * 78.2f;
    return 1.0f + k * (std::sin(6.3f * d.x + s) * std::cos(5.7f * d.z + 1.7f * s) + 0.6f * std::sin(7.9f * d.y + 5.1f * d.x + 2.3f * s));
}

float sizeOf(const RigidBody& b) { return length(b.half) + b.radius; }

// How much of the wave is left behind something `wide` across, `far` behind
// it: a sixth at its back, half some three widths off, and nearly all by ten.
float behind(float far, float wide) {
    const float x = far / std::max(wide, 0.05f);
    return 0.15f + 0.85f * x * x / (x * x + 10.0f);
}

struct Screen {
    std::vector<int> shapes;        // of the scenery, near the line
    std::vector<int> bodies;
};

void findScreen(const PhysWorld& world, const Vec3& from, const RigidBody& b, int self, Screen& s) {
    const float r = sizeOf(b);
    s.shapes.clear();
    s.bodies.clear();
    world.statics().query(minV(from, b.x - Vec3(r)), maxV(from, b.x + Vec3(r)), s.shapes);
    const RigidSet& rs = world.rigids();
    const Vec3 d = b.x - from;
    const float L2 = std::max(lengthSq(d), 1e-6f);
    for (int i = 0; i < rs.bodyCount(); ++i) {
        const RigidBody& o = rs.body(i);
        if (!o.alive || i == self || (b.group >= 0 && o.group == b.group)) continue;
        // Within the cone from the charge to the thing.
        const float t = clampf(dot(o.x - from, d) / L2, 0.0f, 1.0f), reach = sizeOf(o) + r * t;
        if (lengthSq(o.x - from - d * t) < reach * reach) s.bodies.push_back(i);
    }
}

// What is left of the wave at a point, 1 = in the open.
float left(const PhysWorld& world, const Screen& s, const Vec3& from, const Vec3& to) {
    const Vec3 d = to - from;
    const float L = length(d);
    // Stop short of the patch: what it lies on is not in its way.
    const Vec3 end = from + d * (std::max(L - 0.02f, 0.0f) / std::max(L, 1e-6f));
    float k = 1.0f;
    PhysRayHit h;
    if (physRayShapes(world.statics(), s.shapes, from, end, h)) {
        float wide = 100.0f;                        // the ground: no way round
        if (h.shape >= 0) {
            const StaticShape& w = world.statics().shape(h.shape);
            const Vec3 e = w.hi - w.lo;
            wide = std::min(w.hi.y - std::max(to.y, w.lo.y), std::max(e.x, e.z));
        }
        k = behind(L * (1.0f - h.t), std::max(wide, 0.2f));
    }
    for (int i : s.bodies) {
        const RigidBody& o = world.rigids().body(i);
        float t = 1.0f;
        Vec3 n;
        if (physRayBody(o, from, end, t, n)) k = std::min(k, behind(L * (1.0f - t), sizeOf(o)));
    }
    return k;
}

// Is it inside the body, and if so: straight out by the nearest way, just past
// the skin.
bool inside(const RigidBody& b, const Vec3& at, Vec3& out) {
    Vec3 p = rotate(conjugate(b.q), at - b.x);
    if (b.shape == RigidShapeKind::Box) {
        const float gx = b.half.x - std::fabs(p.x), gy = b.half.y - std::fabs(p.y), gz = b.half.z - std::fabs(p.z);
        if (gx < 0.0f || gy < 0.0f || gz < 0.0f) return false;
        if (gx <= gy && gx <= gz) p.x = std::copysign(b.half.x + 0.01f, p.x);
        else if (gy <= gz) p.y = std::copysign(b.half.y + 0.01f, p.y);
        else p.z = std::copysign(b.half.z + 0.01f, p.z);
    } else {
        const Vec3 on(0, b.shape == RigidShapeKind::Capsule ? clampf(p.y, -b.half.y, b.half.y) : 0.0f, 0);
        if (length(p - on) > b.radius) return false;
        p = on + normalizeSafe(p - on, Vec3(1, 0, 0)) * (b.radius + 0.01f);
    }
    out = b.x + rotate(b.q, p);
    return true;
}

void addLoad(const PhysWorld& world, const Blast& blast, float tnt, const RigidBody& b, const Vec3& about, const Screen& s, BlastLoad& L, float& all, float& seen) {
    Patch p[64];
    const int n = patches(b, blast.at, p);
    for (int i = 0; i < n; ++i) {
        const Vec3 d = blast.at - p[i].p;
        const float r = std::max(length(d), 1e-3f), facing = dot(d, p[i].n) / r;
        const float hidden = left(world, s, blast.at, p[i].p), k = hidden * tongues(blast, tnt, d / r, r);
        const BlastAt a = blastAt(tnt, r);
        const Vec3 J = p[i].n * (-a.impulse * k * facing * p[i].area);
        L.impulse += J;
        L.turn += cross(p[i].p - about, J);
        L.pressure = std::max(L.pressure, a.pressure * k);
        L.perArea = std::max(L.perArea, a.impulse * k * facing);
        all += p[i].area * facing;
        seen += hidden > 0.999f ? p[i].area * facing : 0.0f;
    }
}

BlastLoad loadOf(const PhysWorld& world, const Blast& blast, float tnt, const RigidBody& b, int self, Screen& s,
                 const PropWorld* props = nullptr, PropHandle h = PropHandle()) {
    BlastLoad L;
    findScreen(world, blast.at, b, self, s);
    float all = 0.0f, seen = 0.0f;
    Blast from = blast;
    if (!inside(b, blast.at, from.at)) {
        addLoad(world, blast, tnt, b, b.x, s, L, all, seen);
    } else {
        // Under a table, in a crate: its boards one by one, those that are not
        // where the charge is.
        size_t parts = 0;
        if (props) for (const PropPiece& p : props->def(props->type(h)).pieces) parts += p.shapes.size();
        if (parts > 1) {
            const Vec3 x = props->pos(h);
            const Quat q = props->rot(h);
            for (const PropPiece& p : props->def(props->type(h)).pieces)
                for (const PropShape& k : p.shapes) {
                    RigidBody part;
                    part.shape = k.kind == PropShapeKind::Sphere ? RigidShapeKind::Sphere : k.kind == PropShapeKind::Capsule ? RigidShapeKind::Capsule : RigidShapeKind::Box;
                    part.half = k.kind == PropShapeKind::Sphere ? Vec3() : k.half;
                    part.radius = k.kind == PropShapeKind::Box ? 0.0f : k.radius;
                    part.x = x + rotate(q, k.c);
                    part.q = normalize(q * k.q);
                    Vec3 out;
                    if (!inside(part, blast.at, out)) addLoad(world, blast, tnt, part, b.x, s, L, all, seen);
                }
        } else {
            addLoad(world, from, tnt, b, b.x, s, L, all, seen);
        }
    }
    L.open = all > 0.0f ? seen / all : 0.0f;
    return L;
}

// On the ground the wave has half a sphere to go into: as if there were
// nearly twice the charge. Off it, that is lost within its own fireball.
float withGround(const PhysWorld& world, const Blast& blast) {
    const float reach = 1.0f * std::cbrt(std::max(blast.tnt, 0.0f));
    PhysRayHit h;
    if (reach <= 0.0f || !physRayStatic(world.statics(), blast.at + Vec3(0, 0.02f, 0), blast.at - Vec3(0, reach, 0), h)) return blast.tnt;
    return blast.tnt * (1.0f + 0.8f * (1.0f - h.t));
}

} // namespace

BlastLoad blastLoad(const PhysWorld& world, const Blast& blast, const RigidBody& b, int self) {
    Screen s;
    return loadOf(world, blast, withGround(world, blast), b, self, s);
}

int blastProps(PropWorld& props, const Blast& blast, std::vector<BlastHit>* out) {
    RigidSet& rs = props.phys().rigids();
    const float tnt = withGround(props.phys(), blast);
    if (tnt <= 0.0f) return 0;
    // All that was there when it went off, before any of it moves: one thing
    // hides another whichever comes first in the list.
    std::vector<BlastHit> hits;
    Screen s;
    for (int i = 0; i < props.slots(); ++i) {
        const PropHandle h = props.at(i);
        if (h.index < 0) continue;
        const RigidBody& b = rs.body(props.body(h));
        if (b.invMass <= 0.0f || b.kinematic) continue;
        const float r = sizeOf(b);
        const float most = blastAt(tnt, std::max(length(b.x - blast.at) - r, 0.0f)).impulse * 4.0f * r * r * b.invMass;
        if (most < kLeast) continue;
        const BlastLoad L = loadOf(props.phys(), blast, tnt, b, props.body(h), s, &props, h);
        if (length(L.impulse) * b.invMass < kLeast && L.perArea < 1.0f) continue;
        hits.push_back({ h, L });
    }
    for (const BlastHit& k : hits) {
        RigidBody& b = rs.body(props.body(k.prop));
        rs.wakeGroup(b.group);
        const Vec3 l = rotate(conjugate(b.q), k.load.turn);
        b.v += clampLength(k.load.impulse * b.invMass, kFastest);
        b.w += clampLength(rotate(b.q, Vec3(l.x * b.invI.x, l.y * b.invI.y, l.z * b.invI.z)), kSpin);
    }
    const int n = (int)hits.size();
    if (out) out->insert(out->end(), hits.begin(), hits.end());
    return n;
}

} // namespace pm
