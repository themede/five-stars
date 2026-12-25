// =============================================================================
//  SoftContact.cpp - see SoftContact.h.
// =============================================================================
#include "SoftContact.h"
#include <algorithm>
#include <cmath>
#include "Collide.h"
#include "Hull.h"
#include "PhysMaterial.h"

namespace pm {

namespace {

// Half the thickness of the skin where no node says: what two edges keep
// apart, twice over. The car's nodes are 3 cm.
const float kSkin = 0.03f;
// Kept as a candidate this much further off than it can get this step, m. Not
// more: one found a step late is still in the skin's own thickness, and every
// centimetre here is a hundred things looked at in vain each sub step.
const float kPad = 0.01f;
// How near a sleeper something has to come to wake it, m, beyond its way in two steps.
const float kNear = 0.03f;
// Deeper than this behind a triangle is not a contact that slipped, it is a
// thing on the other side: shoving it back through would tear the skin.
// m/s and 1/s: a panel pressed against its own car and moving slower than this
// in it loses that at this rate.
const float kSwing = 3.0f, kSwingRub = 4.0f;
// A car's own parts are pushed off each other this much of the way in a sub step.
// In full, a crumpled bumper and the springs that hold it into the grille threw
// each other to and fro by a millimetre a step, and the wreck never slept.
const float kOwnEase = 0.25f;
const float kLost = 0.20f;
// The nodes of a crushing nose change speed by several m/s inside an outer
// step: how far a thing gets is what it moves at now, and a quarter more.
const float kReach = 1.25f;
// Slower than this into a sleeper is not arriving, it is lying there and
// settling: a car goes to sleep with its nodes at up to this (CarHybrid).
const float kWake = 0.10f;
// Old depth comes out by this share a sub step, down to this much, m. All of
// it at once sets a thing wedged between two plates against itself: each
// pushes it into the other, the metal pulls it back, and standing perfectly
// still it had 0.7 m/s for ever and never slept.
const float kEase = 0.1f, kSlop = 0.001f;
// In each other deeper than this when they first meet: one was cut out of the
// other a moment ago (a wheel out of its arch), and that is no collision.
const float kBorn = 0.015f;
const float kThin = 0.0002f;       // m, a unit of Near::thin
const int8_t kPassing = 2;         // for a side: overlapped from birth, not clear yet
const int   kDisc = 127;           // a hull has 90 edges at most
const float kTyreRound = 0.05f;    // the shoulder

// ------------------------------------------------------------- the solver --
// One soft body as the solver sees it, for a sub step.
struct View {
    Vec3* xp = nullptr;
    Vec3* dx = nullptr;
    const Vec3*  v = nullptr;
    const float* w = nullptr;
    float out = 2.0f;                 // maxDepenetration
    std::vector<SoftRub>* rubs = nullptr;
    const Vec3* face = nullptr;       // SoftBody::m_face
    Vec3 at(int i) const { return xp[i] + dx[i]; }
};

// A point of whatever takes part in a contact, and what carries it.
struct Grip {
    const View* s = nullptr;          // a soft body: up to three nodes, their shares
    RigidBody*  rb = nullptr;         // or a rigid one
    int   n = 0;
    int   id[3] = {};
    float b[3] = {};
    // Of a tyre: fixed to the line of its hub nodes (id 0 inner, 1 outer).
    // The two nodes turn it with the line and not about it - a wheel rolls.
    bool  tyre = false;
    bool  stands = false;             // ... on the road, and pressed onto it: nothing moves it down
    Vec3  axL;                        // the hub line's direction over its length
    Vec3  r;                          // from the outer hub node, or a rigid body's centre, to the point
};

inline Vec3 mul(const Vec3* rows, const Vec3& a) { return Vec3(dot(rows[0], a), dot(rows[1], a), dot(rows[2], a)); }

// What a push along n moves of it: inverse mass at the point.
inline float along(const Grip& g, const Vec3& n) {
    if (g.stands) return 0.0f;
    if (g.s) {
        if (g.tyre) {
            // dp = do + (ax x (do - di)) x r / L, and its transpose on n
            const float ar = dot(g.axL, g.r), an = dot(g.axL, n);
            const Vec3 o = n * (1.0f + ar) - g.r * an, i = n * -ar + g.r * an;
            return g.s->w[g.id[1]] * lengthSq(o) + g.s->w[g.id[0]] * lengthSq(i);
        }
        float W = 0.0f;
        for (int k = 0; k < g.n; ++k) W += g.b[k] * g.b[k] * g.s->w[g.id[k]];
        return W;
    }
    if (g.rb && g.rb->invMass > 0.0f) {
        const Vec3 rn = cross(g.r, n);
        return g.rb->invMass + dot(rn, mul(g.rb->iiw, rn));
    }
    return 0.0f;
}

template <class Get> inline Vec3 carried(const Grip& g, Get get) {
    if (g.tyre) {
        const Vec3 o = get(g.id[1]), d = o - get(g.id[0]);
        return o + d * dot(g.axL, g.r) - g.axL * dot(d, g.r);
    }
    Vec3 t;
    for (int k = 0; k < g.n; ++k) t += get(g.id[k]) * g.b[k];
    return t;
}
// How far the point has gone this sub step, and its speed as predicted.
inline Vec3 travel(const Grip& g, float h) {
    if (g.s) {
        const Vec3 t = carried(g, [&](int i) { return g.s->dx[i]; });
        return g.stands ? Vec3(t.x, 0.0f, t.z) : t;
    }
    if (g.rb) return (g.rb->v + cross(g.rb->w, g.r)) * h;
    return Vec3();
}
inline Vec3 speed(const Grip& g) {
    if (g.s) {
        const Vec3 v = carried(g, [&](int i) { return g.s->v[i]; });
        return g.stands ? Vec3(v.x, 0.0f, v.z) : v;
    }
    if (g.rb) return g.rb->v + cross(g.rb->w, g.r);
    return Vec3();
}

// A positional impulse p (kg m) at the point. `keep`: it moves the place
// without giving speed (old depth coming out). A rigid body takes its share of
// that too: a car lying on a wheel that did not was moved off it a little
// every sub step and crept along the road at 4 cm/s.
inline void push(const Grip& g, const Vec3& p, float h, bool keep = false) {
    if (g.stands) return;
    if (g.s) {
        auto put = [&](int i, const Vec3& d) { if (keep) g.s->xp[i] += d; else g.s->dx[i] += d; };
        if (g.tyre) {
            const float ar = dot(g.axL, g.r), ap = dot(g.axL, p);
            put(g.id[1], (p * (1.0f + ar) - g.r * ap) * g.s->w[g.id[1]]);
            put(g.id[0], (p * -ar + g.r * ap) * g.s->w[g.id[0]]);
            return;
        }
        for (int k = 0; k < g.n; ++k) put(g.id[k], p * (g.b[k] * g.s->w[g.id[k]]));
    } else if (g.rb && keep && g.rb->invMass > 0.0f) {
        g.rb->x += p * g.rb->invMass;
        const Vec3 t = mul(g.rb->iiw, cross(g.r, p));
        const Quat d = Quat(t.x, t.y, t.z, 0.0f) * g.rb->q;
        g.rb->q = normalize(Quat(g.rb->q.x + 0.5f * d.x, g.rb->q.y + 0.5f * d.y, g.rb->q.z + 0.5f * d.z, g.rb->q.w + 0.5f * d.w));
    } else if (g.rb && g.rb->invMass > 0.0f) {
        const Vec3 J = p * (1.0f / h);
        g.rb->v += J * g.rb->invMass;
        g.rb->w += mul(g.rb->iiw, cross(g.r, J));
    }
}

struct Pressed { Vec3 j; float loss = 0.0f; float by = 0.0f; float cut = 0.0f; };   // impulse on A (N s), J taken, m moved apart

// Notes on A that it was pressed by N (N s, along n) and slid by `slid`.
void note(const Grip& A, const Vec3& n, float N, const Vec3& slid, float work) {
    if (!A.s || !A.s->rubs || A.tyre) return;
    int near = 0;
    SoftRub r;
    for (int k = 0; k < A.n; ++k) {
        r.at += A.s->at(A.id[k]) * A.b[k];
        if (A.b[k] > A.b[near]) near = k;
    }
    r.node = A.id[near];
    r.n = n * N; r.slid = slid; r.work = work;
    for (SoftRub& q : *A.s->rubs)
        if (q.node == r.node) {
            r.n += q.n; r.slid += q.slid; r.work += q.work;
            q = r;
            return;
        }
    A.s->rubs->push_back(r);
}

// Which way a push goes that a shut panel is on either side of.
Vec3 flush(const Grip& A, const Grip& B, Vec3 n) {
    for (const Grip* g : { &A, &B }) {
        if (!g->s || !g->s->face || g->tyre) continue;
        Vec3 f;
        for (int k = 0; k < g->n; ++k) f += g->s->face[g->id[k]] * g->b[k];
        n = g == &A ? flushNormal(n, f) : flushNormal(n * -1.0f, f) * -1.0f;
    }
    return n;
}

// Pushes A off B along n (from B into A) by up to `depth`: this sub step's
// travel together in full, older depth easily and no faster than maxDepenetration, and
// friction against the slide, of what presses now: old depth coming out is no
// load, and counted as one it held a wheel jammed at five times its weight. `slide`: the only direction friction acts in
// (a tyre's tread turns under it the other way).
Pressed press(const Grip& A, const Grip& B, const Vec3& met, float depth, float mu, float h, const Vec3* slide = nullptr) {
    Pressed r;
    const Vec3 n = flush(A, B, met);
    const float W = along(A, n) + along(B, n);
    if (W <= 0.0f || depth <= 0.0f) return r;
    const float invH = 1.0f / h;
    const Vec3 rel = travel(A, h) - travel(B, h);
    const float in = std::max(0.0f, -dot(rel, n));
    const float outward = (A.s ? A.s->out : B.s->out) * h;
    const float fresh = std::min(depth, in);
    const float old = std::min(kEase * std::max(0.0f, depth - fresh - kSlop), outward);
    const Vec3 vr = speed(A) - speed(B);
    if (fresh > 0.0f) {
        push(A, n * (fresh / W), h);
        push(B, n * (-fresh / W), h);
    }
    if (old > 0.0f) {
        push(A, n * (old / W), h, true);
        push(B, n * (-old / W), h, true);
    }
    r.by = fresh + old;
    r.j = n * (fresh / W * invH);
    // The speed the two brought into each other, as solveWorld counts it.
    const float vn = std::max(0.0f, -dot(vr, n)), an = std::min(vn, fresh * invH);
    r.loss = 0.5f * (vn * vn - (vn - an) * (vn - an)) / W;

    Vec3 t = travel(A, h) - travel(B, h);
    if (slide) t = *slide * dot(t, *slide);
    else t -= n * dot(t, n);
    const float tl = length(t);
    if (mu > 0.0f && tl > 1.0e-9f) {
        const Vec3 d = t * (1.0f / tl);
        const float Wt = along(A, d) + along(B, d);
        const float cut = Wt > 0.0f ? std::min(tl, mu * fresh * Wt / W) : 0.0f;
        if (cut > 0.0f) {
            push(A, d * (-cut / Wt), h);
            push(B, d * (cut / Wt), h);
            r.j -= d * (cut / Wt * invH);
            r.cut = cut;
            const float vt = std::max(0.0f, dot(vr, d)), at = std::min(vt, cut * invH);
            r.loss += 0.5f * (vt * vt - (vt - at) * (vt - at)) / Wt;
        }
    }
    if (fresh > 0.0f) {
        const Vec3 slid = tl > 1.0e-9f ? t * (std::max(0.0f, tl - r.cut) / tl) : Vec3();
        const float N = fresh / W * invH, work = mu * N * length(slid) * invH;
        note(A, n, N, slid, work);
        note(B, -n, N, -slid, work);
    }
    return r;
}

// --------------------------------------------------------- convex shapes ----
// What a tyre meets, as a core and a rounding: two cores' nearest points are
// found by going to and fro between them, which closes in on the pair for any
// two convex shapes that are apart. The rounding keeps them apart.
struct Core {
    enum Kind { Cylinder, Segment, Block, Triangle, Poly } kind = Segment;
    Vec3  c, d;                       // cylinder: middle, axis; segment: its ends
    float R = 0.0f, hw = 0.0f;
    BoxPose box;
    Vec3  t[3];
    const Hull* hull = nullptr;       // poly: its corners about c, turned by q
    Quat  q;
    float round = 0.0f;
};

// p, about the hull's centre in its axes: the nearest point of it, and the way
// out and how far (negative: p is inside).
void nearestOnHull(const Hull& h, const Vec3& p, Vec3& on, Vec3& n, float& dist) {
    int most = 0;
    float out = -1.0e9f;
    for (size_t f = 0; f < h.faces.size(); ++f) {
        const float s = dot(p, h.faces[f].n) - h.faces[f].d;
        if (s > out) { out = s; most = (int)f; }
    }
    n = h.faces[(size_t)most].n;
    dist = out;
    on = p - n * out;
    if (out <= 0.0f) return;
    float best = 1.0e30f;
    for (const Hull::Face& f : h.faces) {
        if (dot(p, f.n) - f.d <= 0.0f) continue;
        for (int k = 1; k + 1 < f.count; ++k) {
            const Vec3 q = closestOnTriangle(p, h.verts[h.loop[f.first]], h.verts[h.loop[(size_t)f.first + k]], h.verts[h.loop[(size_t)f.first + k + 1]]);
            const float d = lengthSq(p - q);
            if (d < best) { best = d; on = q; }
        }
    }
    dist = std::sqrt(best);
    if (dist > 1.0e-6f) n = (p - on) * (1.0f / dist);
}

Vec3 nearestOn(const Core& k, const Vec3& p) {
    switch (k.kind) {
    case Core::Cylinder: {
        const Vec3 q = p - k.c;
        const float a = dot(q, k.d);
        Vec3 rad = q - k.d * a;
        const float l = length(rad);
        if (l > k.R) rad = rad * (k.R / l);
        return k.c + k.d * clampf(a, -k.hw, k.hw) + rad;
    }
    case Core::Segment: return lerp(k.c, k.d, segmentParam(k.c, k.d, p));
    case Core::Block: {
        const Vec3 q = p - k.box.c;
        Vec3 o = k.box.c;
        for (int i = 0; i < 3; ++i) o += k.box.ax[i] * clampf(dot(q, k.box.ax[i]), -k.box.h[i], k.box.h[i]);
        return o;
    }
    case Core::Triangle: return closestOnTriangle(p, k.t[0], k.t[1], k.t[2]);
    case Core::Poly: {
        const Vec3 l = rotate(conjugate(k.q), p - k.c);
        Vec3 on, n;
        float dist = 0.0f;
        nearestOnHull(*k.hull, l, on, n, dist);
        return dist <= 0.0f ? p : k.c + rotate(k.q, on);
    }
    }
    return p;
}

// Where A (from its middle) and B come nearest; the distance between surfaces
// (negative: overlapping), n from B into A. False if the cores overlap.
bool between(const Core& A, const Vec3& middle, const Core& B, Vec3& pa, Vec3& pb, Vec3& n, float& dist) {
    pa = middle;
    for (int i = 0; i < 8; ++i) {
        pb = nearestOn(B, pa);
        const Vec3 p = nearestOn(A, pb);
        const bool there = lengthSq(p - pa) < 1.0e-8f;
        pa = p;
        if (there && i > 0) break;
    }
    const Vec3 d = pa - pb;
    const float l = length(d);
    if (l < 1.0e-5f) return false;
    n = d * (1.0f / l);
    dist = l - A.round - B.round;
    return true;
}

Core discCore(const Vec3& c, const Vec3& axis, float radius, float halfWidth) {
    Core k;
    k.kind = Core::Cylinder;
    k.c = c;
    k.d = axis;
    k.round = std::min(kTyreRound, 0.8f * halfWidth);
    k.R = radius - k.round;
    k.hw = halfWidth - k.round;
    return k;
}

// A ball at p in a disc: how deep, and the way the disc has to go.
bool ballInDisc(const Core& W, const Vec3& p, float r, Vec3& n, float& depth) {
    const Vec3 d = nearestOn(W, p) - p;
    const float l = length(d);
    depth = W.round + r - l;
    if (depth <= 0.0f) return false;
    if (l > 1.0e-5f) { n = d * (1.0f / l); return true; }
    // Inside the wheel: out by the tread.
    const Vec3 e = W.c - p, rad = e - W.d * dot(e, W.d);
    const float rl = length(rad);
    n = rl > 1.0e-5f ? rad * (1.0f / rl) : Vec3(0.0f, 1.0f, 0.0f);
    depth += W.R - rl;
    return true;
}

// A static or rigid shape as a core, `o` taken off.
Core coreOf(const StaticShape& s, const Vec3& o) {
    Core k;
    switch (s.kind) {
    case StaticKind::Box:
    case StaticKind::OBox:
        k.kind = Core::Block;
        k.box = boxPose(s.c - o, s.kind == StaticKind::OBox ? s.q : Quat::identity(), s.h);
        break;
    case StaticKind::Capsule: k.c = s.c - o; k.d = s.h - o; k.round = s.r; break;
    case StaticKind::Tri: k.kind = Core::Triangle; k.t[0] = s.c - o; k.t[1] = s.h - o; k.t[2] = s.t - o; k.round = s.r; break;
    }
    return k;
}
Core coreOf(const RigidBody& b, const Vec3& o) {
    Core k;
    if (b.shape == RigidShapeKind::Box) {
        k.kind = Core::Block;
        k.box = boxPose(b.x - o, b.q, b.half);
    } else if (b.shape == RigidShapeKind::Wheel) {
        k = discCore(b.x - o, rotate(b.q, Vec3(1.0f, 0.0f, 0.0f)), b.radius, b.half.x);
    } else {
        const Vec3 e = b.shape == RigidShapeKind::Capsule ? rotate(b.q, Vec3(0.0f, b.half.y, 0.0f)) : Vec3();
        k.c = b.x - o - e;
        k.d = b.x - o + e;
        k.round = b.radius;
    }
    return k;
}

// The lines a shape can press into a triangle between its nodes: a post's
// axis, a box's twelve edges, a triangle's three.
int lineCount(StaticKind k) { return k == StaticKind::Capsule ? 1 : (k == StaticKind::Tri ? 3 : 12); }

// A rigid body is one of these, or a list of them (Hull.h).
struct Solid {
    Core  core;
    Vec3  c;                          // its middle
    float size = 0.0f;                // nothing of it is farther from there
    int   lines = 0;
    uint8_t material = 0;
};
int solidCount(const RigidBody& b) { return b.shape == RigidShapeKind::Compound && b.shapes ? std::min((int)b.shapes->list.size(), 511) : 1; }
Solid solidOf(const RigidBody& b, int part, const Vec3& o) {
    Solid s;
    s.material = b.material;
    s.c = b.x - o;
    if (b.shape != RigidShapeKind::Compound || !b.shapes) {
        s.core = coreOf(b, o);
        s.size = length(b.half) + b.radius;
        s.lines = b.shape == RigidShapeKind::Box ? 12 : (b.shape == RigidShapeKind::Wheel ? 0 : 1);
        return s;
    }
    const RigidShape& p = b.shapes->list[(size_t)part];
    if (p.material) s.material = p.material;
    s.c += rotate(b.q, p.c);
    s.size = p.reach > 0.0f ? p.reach : length(p.half) + p.radius;
    const Quat q = b.q * p.q;
    if (p.kind == RigidShapeKind::Hull && p.hull) {
        s.core.kind = Core::Poly;
        s.core.c = s.c;
        s.core.q = q;
        s.core.hull = p.hull.get();
        s.lines = (int)p.hull->edges.size();
        return s;
    }
    RigidBody one;                    // a plain piece is what a plain body is
    one.shape = p.kind;
    one.x = o + s.c;
    one.q = q;
    one.half = p.half;
    one.radius = p.radius;
    s.core = coreOf(one, o);
    s.lines = p.kind == RigidShapeKind::Box ? 12 : 1;
    return s;
}
// What a car's skin has on a thing: painted sheet on what it is made of, where
// that is known.
float gripOn(const SoftBody& a, const RigidBody& rb, uint8_t material, PhysMat skin) {
    return material ? physFriction(skin, (PhysMat)material) : std::sqrt(a.friction * rb.friction);
}

void boxLine(const BoxPose& b, int k, Vec3& p, Vec3& d) {
    const int a = k >> 2, u = (a + 1) % 3, w = (a + 2) % 3;     // along axis a, at a corner of the other two
    p = b.c - b.ax[a] * b.h[a] + b.ax[u] * ((k & 1) ? b.h[u] : -b.h[u]) + b.ax[w] * ((k & 2) ? b.h[w] : -b.h[w]);
    d = b.ax[a] * (2.0f * b.h[a]);
}
void lineOf(const Core& k, int i, Vec3& p, Vec3& d) {
    if (k.kind == Core::Block) boxLine(k.box, i, p, d);
    else if (k.kind == Core::Poly) {
        const Hull::Edge& e = k.hull->edges[(size_t)i];
        p = k.c + rotate(k.q, k.hull->verts[e.a]);
        d = rotate(k.q, k.hull->verts[e.b] - k.hull->verts[e.a]);
    }
    else if (k.kind == Core::Triangle) { p = k.t[i]; d = k.t[(i + 1) % 3] - k.t[i]; }
    else { p = k.c; d = k.d - k.c; }
}

// ------------------------------------------------- a thing and a triangle ----
// Shares of the triangle's corners in the point of it nearest p, and which
// part that is: 0 the face, else bits of the sides it is on (1 ab, 2 bc, 4 ca).
int nearestShares(const Vec3& p, const Vec3& a, const Vec3& b, const Vec3& c, float* s) {
    const Vec3 ab = b - a, ac = c - a, ap = p - a;
    const float d1 = dot(ab, ap), d2 = dot(ac, ap);
    s[0] = s[1] = s[2] = 0.0f;
    if (d1 <= 0.0f && d2 <= 0.0f) { s[0] = 1.0f; return 1 | 4; }
    const Vec3 bp = p - b;
    const float d3 = dot(ab, bp), d4 = dot(ac, bp);
    if (d3 >= 0.0f && d4 <= d3) { s[1] = 1.0f; return 1 | 2; }
    const float vc = d1 * d4 - d3 * d2;
    if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f) { s[1] = d1 / (d1 - d3); s[0] = 1.0f - s[1]; return 1; }
    const Vec3 cp = p - c;
    const float d5 = dot(ab, cp), d6 = dot(ac, cp);
    if (d6 >= 0.0f && d5 <= d6) { s[2] = 1.0f; return 2 | 4; }
    const float vb = d5 * d2 - d1 * d6;
    if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f) { s[2] = d2 / (d2 - d6); s[0] = 1.0f - s[2]; return 4; }
    const float va = d3 * d6 - d5 * d4;
    if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f) {
        s[2] = (d4 - d3) / ((d4 - d3) + (d5 - d6));
        s[1] = 1.0f - s[2];
        return 2;
    }
    const float den = 1.0f / (va + vb + vc);
    s[1] = vb * den;
    s[2] = vc * den;
    s[0] = 1.0f - s[1] - s[2];
    return 0;
}

inline int8_t signOf(float a) { return a >= 0.0f ? (int8_t)1 : (int8_t)-1; }

// A line [p, p + d] of radius R against a triangle: at most two places, each
// with the corners' shares, how deep, and the way the TRIANGLE has to go.
struct Bite { float s[3]; float depth; Vec3 n; Vec3 at; };

int bite(const Vec3& p, const Vec3& d, float R, const Vec3* t, int8_t& side, Bite* out) {
    const Vec3 ab = t[1] - t[0], ac = t[2] - t[0];
    Vec3 n = cross(ab, ac);
    const float nl = length(n);
    if (nl < 1.0e-8f) return 0;
    n = n * (1.0f / nl);
    const float h0 = dot(p - t[0], n), hd = dot(d, n);
    if (side && std::min(side * h0, side * (h0 + hd)) > R) return 0;
    // The stretch of the line over the face.
    float t0 = 0.0f, t1 = 1.0f;
    for (int i = 0; i < 3 && t0 <= t1; ++i) {
        const Vec3 e = cross(n, t[(i + 1) % 3] - t[i]);
        const float f = dot(p - t[i], e), g = dot(d, e);
        if (std::fabs(g) < 1.0e-9f) { if (f < 0.0f) t1 = -1.0f; }
        else if (g > 0.0f) t0 = std::max(t0, -f / g);
        else t1 = std::min(t1, -f / g);
    }
    const bool over = t0 <= t1;
    bool through = false;
    if (over) {
        const float a0 = h0 + hd * t0, a1 = h0 + hd * t1;
        // Across the face at a slant: it has gone in past an edge, and the
        // way out is back over the edge, not along the face's normal.
        through = a0 * a1 < 0.0f && std::fabs(a0 - a1) > R;
        if (!through) {
            if (!side) side = signOf(a0 + a1);
            if (std::max(side * a0, side * a1) < -kLost) { side = (int8_t)-side; return 0; }
            const float L = length(d) * (t1 - t0);
            const int m = L > 0.02f ? 2 : 1;
            int k = 0;
            for (int i = 0; i < m; ++i) {
                const float u = m == 1 ? 0.5f * (t0 + t1) : (i ? t1 : t0);
                const float dist = side * (h0 + hd * u);
                if (dist >= R) continue;
                Bite& b = out[k++];
                b.at = p + d * u;
                nearestShares(b.at, t[0], t[1], t[2], b.s);
                b.depth = R - dist;
                b.n = n * (float)-side;
            }
            return k;
        }
    }
    // Beside the face: the nearest of its sides.
    float best = 1.0e30f;
    Vec3 on, at;
    int e = 0;
    for (int i = 0; i < 3; ++i) {
        Vec3 c1, c2;
        segSeg(p, p + d, t[i], t[(i + 1) % 3], c1, c2);
        const float l = length(c2 - c1);
        if (l < best) { best = l; on = c2; at = c1; e = i; }
    }
    if (!through && best >= R) { side = 0; return 0; }
    if (best < 1.0e-6f || (through && best > kLost)) return 0;
    Bite& b = out[0];
    const float u = segmentParam(t[e], t[(e + 1) % 3], on);
    b.s[0] = b.s[1] = b.s[2] = 0.0f;
    b.s[e] = 1.0f - u;
    b.s[(e + 1) % 3] = u;
    b.at = at;
    b.n = (on - at) * ((through ? -1.0f : 1.0f) / best);
    b.depth = through ? R + best : R - best;
    return 1;
}

Core triCore(const Vec3& a, const Vec3& b, const Vec3& c) {
    Core k;
    k.kind = Core::Triangle;
    k.t[0] = a; k.t[1] = b; k.t[2] = c;
    k.round = kSkin;
    return k;
}

// A disc on a triangle: where on the triangle, n from it into the disc, dist < 0.
// `side` is the one the disc's middle was on when it was last clear.
bool discOnTri(const Core& W, const Core& T, int8_t& side, Vec3& on, Vec3& n, float& dist) {
    const Vec3 fn = cross(T.t[1] - T.t[0], T.t[2] - T.t[0]);
    if (!side) side = signOf(dot(W.c - T.t[0], fn));
    Vec3 pa;
    if (between(W, W.c, T, pa, on, n, dist)) {
        if (dist < 0.0f) return true;
        side = signOf(dot(W.c - T.t[0], fn));
        return false;
    }
    n = normalizeSafe(fn, Vec3(0.0f, 1.0f, 0.0f)) * (float)side;
    dist = -(W.round + T.round);
    return true;
}

// Two lines a + da s and b + db t where they pass each other: d from the
// second to the first there, l its length, `now` which side that is. False if
// they do so beyond an end of either (whatever touches there is a node's),
// or lie side by side (their nodes', too: now 0). The side is told by which way
// the angle between them opens, so it means nothing once they have turned
// through parallel: whoever remembers one forgets it at 0.
inline bool cross2(const Vec3& a, const Vec3& da, const Vec3& b, const Vec3& db, float& s, float& t, Vec3& d, float& l, int8_t& now) {
    const Vec3 r = a - b;
    const float A = lengthSq(da), E = lengthSq(db), F = dot(db, r), C = dot(da, r), G = dot(da, db);
    const float den = A * E - G * G;
    if (den < 0.01f * A * E) return false;
    s = (G * F - C * E) / den;
    t = (A * F - C * G) / den;
    d = (a + da * s) - (b + db * t);
    now = signOf(dot(cross(da, db), d));
    if (s <= 0.0f || s >= 1.0f || t <= 0.0f || t >= 1.0f) return false;
    l = length(d);
    return l > 1.0e-6f;
}

inline bool apart(const Vec3& alo, const Vec3& ahi, const Vec3& blo, const Vec3& bhi) {
    return alo.x > bhi.x || ahi.x < blo.x || alo.y > bhi.y || ahi.y < blo.y || alo.z > bhi.z || ahi.z < blo.z;
}

// Last step's sides onto this step's candidates; both sorted by key.
template <class T> void remember(std::vector<T>& now, const std::vector<T>& was) {
    size_t j = 0;
    for (T& c : now) {
        while (j < was.size() && was[j].key < c.key) ++j;
        if (j < was.size() && was[j].key == c.key && was[j].side) c = was[j];
    }
}
inline uint8_t thinFor(float overlap) { return (uint8_t)clampf(std::ceil(overlap / kThin), 0.0f, 255.0f); }

} // namespace

// ------------------------------------------------------------- the tyres ----
static bool tyreLive(const SoftBody& b, const SoftTyre& t) {
    const uint32_t f = b.flags[(size_t)t.out];
    return (f & NodeNoWorld) && !(f & NodeGone);
}

// A hub that a tyre stands on is not a ball the size of the wheel as well.
static bool hasTyre(const SoftBody& b, int node) {
    for (const SoftTyre& t : b.tyres) if (t.out == node) return true;
    return false;
}

// A seam inside a flat stretch of the skin, a panel's diagonal say, bent by less
// than ten degrees. Two of these cannot be hard against each other without a node
// of one being first against a face of the other, and half the seams of a car are
// these. A crease or a free rim can: the lower edge of a truck's box went through
// a windscreen across its diagonal.
static inline bool flat(const SoftBody& b, const SoftEdge& e) {
    if (e.l == e.r) return false;
    const Vec3 &p = b.x[e.a], d = b.x[e.b] - p;
    const Vec3 n = cross(d, b.x[e.l] - p), m = cross(b.x[e.r] - p, d);
    const float c = dot(n, m);
    return c > 0.0f && c * c > 0.97f * lengthSq(n) * lengthSq(m);
}

static inline bool touchable(const SoftBody& b, int i) {
    const uint32_t f = b.flags[(size_t)i];
    if (!(f & NodeSurface) || (f & NodeGone)) return false;
    return !(f & NodeHub) || !hasTyre(b, i);
}

// A body moving and turning as a whole: against that its own parts go nowhere.
struct Drift {
    Vec3 c, v, w;
    explicit Drift(const SoftBody& b) {
        float m = 0.0f;
        for (size_t i = 0; i < b.x.size(); ++i) { c += b.x[i] * b.nmass[i]; v += b.v[i] * b.nmass[i]; m += b.nmass[i]; }
        if (m <= 0.0f) return;
        c = c / m; v = v / m;
        // Turning about each axis as if it were alone: near enough for a margin.
        Vec3 L, I;
        for (size_t i = 0; i < b.x.size(); ++i) {
            const Vec3 r = b.x[i] - c;
            L += cross(r, b.v[i] - v) * b.nmass[i];
            I += Vec3(r.y * r.y + r.z * r.z, r.x * r.x + r.z * r.z, r.x * r.x + r.y * r.y) * b.nmass[i];
        }
        w = Vec3(L.x / std::max(I.x, 1.0e-6f), L.y / std::max(I.y, 1.0e-6f), L.z / std::max(I.z, 1.0e-6f));
    }
    Vec3 at(const Vec3& p) const { return v + cross(w, p - c); }
};

static Core tyreCore(const SoftTyre& t, const Vec3& in, const Vec3& out) {
    const Vec3 axis = lengthSq(t.axis) > 0.25f ? t.axis : normalizeSafe(out - in, Vec3(1.0f, 0.0f, 0.0f));
    return discCore(out + t.offset, axis, t.radius, t.halfWidth);
}

// The surface point of the tyre at pa on its core, as a grip.
// `n`: the way it is pushed. Its hub is the car's, and pushed down it only
// took the car with it: the tyre stayed where the road has it, the load never
// got off it, and a tipper's bed fallen on its wheels rocked for ever.
static Grip tyreGrip(const View& s, const SoftTyre& t, const Vec3& in, const Vec3& out, const Vec3& at, const Vec3& n) {
    Grip g;
    g.stands = t.stands && n.y < -0.7f;
    g.s = &s;
    g.tyre = true;
    g.id[0] = t.in;
    g.id[1] = t.out;
    const Vec3 l = out - in;
    g.axL = l * (1.0f / std::max(lengthSq(l), 1.0e-6f));
    g.r = at - out;
    return g;
}

// ------------------------------------------------------- before the islands --
void SoftContacts::clear() { m_pairs.clear(); }

void SoftContacts::begin() {
    for (auto& p : m_pairs) p->asked = false;
}

void SoftContacts::end() {
    // Emptied and kept: two cars that part and meet again allocate nothing.
    for (auto& p : m_pairs) {
        if (p->asked || !p->a) continue;
        p->a = p->b = nullptr;
        p->group = -1;
        for (int k = 0; k < 2; ++k) { p->onTri[k].clear(); p->tyreNode[k].clear(); p->tyreTri[k].clear(); }
        p->edge.clear();
        p->through.clear();
        p->bodyTri.clear();
    }
}

SoftContacts::Pair* SoftContacts::find(SoftBody* a, SoftBody* b, int group, int& index) {
    int free = -1;
    for (size_t i = 0; i < m_pairs.size(); ++i) {
        Pair& p = *m_pairs[i];
        if (p.a == a && p.b == b && p.group == group) { index = (int)i; return &p; }
        if (!p.a && free < 0) free = (int)i;
    }
    if (free < 0) {
        m_pairs.push_back(std::make_unique<Pair>());
        free = (int)m_pairs.size() - 1;
        Pair& p = *m_pairs.back();
        for (int k = 0; k < 2; ++k) {
            p.onTri[k].reserve(2048);
            p.tyreNode[k].reserve(512);
            p.tyreTri[k].reserve(2048);         // trades places with onTriWas
            p.box[k].reserve(512);
            p.triBox[k].reserve(1024);
        }
        p.onTriWas.reserve(2048);
        p.through.reserve(64);
        p.edge.reserve(4096);
        p.edgeWas.reserve(4096);
        p.tyreNodeWas.reserve(512);
        p.tyreTyre.reserve(64);
        p.onBody.reserve(512);
        p.bodyTri.reserve(1024);
        p.bodyTriWas.reserve(1024);
        p.bodyTyre.reserve(64);
        p.nodes.reserve(512);
        p.edgesB.reserve(1024);
        p.edgeBoxB.reserve(1024);
        p.flatB.reserve(1024);
    }
    Pair& p = *m_pairs[(size_t)free];
    p.a = a;
    p.b = b;
    p.group = group;
    p.born = true;
    p.inside.clear();
    p.through.clear();
    index = free;
    return &p;
}

int SoftContacts::pairOf(SoftBody* a, SoftBody* b) {
    int i = 0;
    find(a, b, -1, i)->asked = true;
    return i;
}

int SoftContacts::pairOf(SoftBody* a, int group) {
    int i = 0;
    find(a, nullptr, group, i)->asked = true;
    return i;
}

void SoftContacts::save(const SoftBody* a, const SoftBody* b, std::vector<float>& out) const {
    const Pair* p = nullptr;
    for (const auto& q : m_pairs) if (q->a == a && q->b == b && a && b) p = q.get();
    out.push_back(p && !p->born ? 1.0f : 0.0f);
    if (!p || p->born) return;
    for (const std::vector<Near>* l : { &p->onTri[0], &p->onTri[1], &p->edge, &p->tyreNode[0], &p->tyreNode[1], &p->tyreTri[0], &p->tyreTri[1], &p->through }) {
        const size_t at = out.size();
        out.push_back(0.0f);
        for (const Near& c : *l) {
            if (!c.side) continue;
            for (float f : { (float)(c.key >> 16), (float)(c.key & 0xFFFFu), (float)c.side, (float)c.thin }) out.push_back(f);
            out[at] += 1.0f;
        }
    }
}

const float* SoftContacts::load(SoftBody* a, SoftBody* b, const float* in, const float* end) {
    if (in >= end) return nullptr;
    if (*in++ == 0.0f) return in;
    int i = 0;
    Pair& p = *find(a, b, -1, i);
    p.born = false;
    for (std::vector<Near>* l : { &p.onTri[0], &p.onTri[1], &p.edge, &p.tyreNode[0], &p.tyreNode[1], &p.tyreTri[0], &p.tyreTri[1], &p.through }) {
        l->clear();
        if (in >= end) return nullptr;
        const int n = (int)*in++;
        if (n < 0 || end - in < (ptrdiff_t)n * 4) return nullptr;
        for (int k = 0; k < n; ++k, in += 4)
            l->push_back({ ((uint32_t)in[0] << 16) | (uint32_t)in[1], (int8_t)in[2], (uint8_t)in[3] });
    }
    return in;
}

int SoftContacts::candidates(int pair) const {
    const Pair& p = *m_pairs[(size_t)pair];
    return (int)(p.onTri[0].size() + p.onTri[1].size() + p.edge.size() + p.onBody.size() + p.bodyTri.size());
}

static bool near2(float dist, const Vec3& vrel, const Vec3& towards, float dt) {
    const float in = dot(vrel, towards);
    return in > kWake && dist < kNear + in * dt * 2.0f;
}

bool SoftContacts::closing(const SoftBody& a, const SoftBody& b, float dt) {
    const Vec3 off = b.origin - a.origin;
    // Only what is in both bodies' bounds, grown by the way both can go.
    const float r = kNear + (a.maxSpeed() + b.maxSpeed()) * dt * 2.0f;
    Vec3 alo, ahi, blo, bhi;
    a.bounds(alo, ahi);
    b.bounds(blo, bhi);
    const Vec3 lo = maxV(alo, blo) - a.origin - Vec3(r), hi = minV(ahi, bhi) - a.origin + Vec3(r);
    if (lo.x > hi.x || lo.y > hi.y || lo.z > hi.z) return false;
    const SoftBody* B[2] = { &a, &b };
    const Vec3 O[2] = { Vec3(), off };
    for (int k = 0; k < 2; ++k) {
        const SoftBody& N = *B[k];
        const SoftBody& T = *B[1 - k];
        const Vec3 on = O[k], ot = O[1 - k];
        for (const SoftTri& t : T.tris) {
            if (t.bits & TriGone) continue;
            const Vec3 c[3] = { T.x[t.a] + ot, T.x[t.b] + ot, T.x[t.c] + ot };
            const Vec3 tlo = minV(c[0], minV(c[1], c[2])), thi = maxV(c[0], maxV(c[1], c[2]));
            if (apart(tlo, thi, lo, hi)) continue;
            const Vec3 vt = (T.v[t.a] + T.v[t.b] + T.v[t.c]) * (1.0f / 3.0f);
            const Vec3 tl = tlo - Vec3(r), th = thi + Vec3(r);
            for (int i = 0; i < N.nodeCount(); ++i) {
                const Vec3 p = N.x[(size_t)i] + on;
                if (p.x < tl.x || p.x > th.x || p.y < tl.y || p.y > th.y || p.z < tl.z || p.z > th.z) continue;
                if (!touchable(N, i)) continue;
                const Vec3 d = closestOnTriangle(p, c[0], c[1], c[2]) - p;
                const float l = length(d);
                if (near2(l - N.radius[(size_t)i], N.v[(size_t)i] - vt, d * (1.0f / std::max(l, 1.0e-6f)), dt)) return true;
            }
            for (const SoftTyre& ty : N.tyres) {
                if (!tyreLive(N, ty)) continue;
                const Vec3 out = N.x[(size_t)ty.out] + on;
                if (apart(out - Vec3(ty.radius * 1.5f), out + Vec3(ty.radius * 1.5f), tl, th)) continue;
                const Core W = tyreCore(ty, N.x[(size_t)ty.in] + on, out);
                Core K;
                K.kind = Core::Triangle;
                for (int j = 0; j < 3; ++j) K.t[j] = c[j];
                K.round = kSkin;
                Vec3 pa, pb, n;
                float dist = 0.0f;
                if (!between(W, W.c, K, pa, pb, n, dist)) {
                    if (lengthSq(N.v[(size_t)ty.out] - vt) > sq(kWake)) return true;
                    continue;
                }
                if (near2(dist, N.v[(size_t)ty.out] - vt, -n, dt)) return true;
            }
        }
    }
    return false;
}

bool SoftContacts::closing(const SoftBody& a, const RigidSet& rs, int group, float dt) {
    const Vec3 o = a.origin;
    const float va = a.maxSpeed();
    for (int bi : rs.groupBodies(group)) {
        const RigidBody& rb = rs.body(bi);
        if (!rb.alive || !(rb.collideMask & a.layer) || !(a.collideMask & rb.layer)) continue;
        for (int part = 0; part < solidCount(rb); ++part) {
        const Solid sd = solidOf(rb, part, o);
        const Core& K = sd.core;
        const Vec3 c = sd.c;
        const float r = sd.size + kNear + (va + length(rb.v) + length(rb.w) * rigidReach(rb)) * dt * 2.0f;
        const Vec3 lo = c - Vec3(r), hi = c + Vec3(r);
        for (const SoftTri& t : a.tris) {
            if (t.bits & TriGone) continue;
            const Vec3 p[3] = { a.x[t.a], a.x[t.b], a.x[t.c] };
            if (apart(minV(p[0], minV(p[1], p[2])), maxV(p[0], maxV(p[1], p[2])), lo, hi)) continue;
            Core T;
            T.kind = Core::Triangle;
            for (int j = 0; j < 3; ++j) T.t[j] = p[j];
            T.round = kSkin;
            Vec3 pa, pb, n;
            float dist = 0.0f;
            const Vec3 vt = (a.v[t.a] + a.v[t.b] + a.v[t.c]) * (1.0f / 3.0f);
            if (!between(T, (p[0] + p[1] + p[2]) * (1.0f / 3.0f), K, pa, pb, n, dist)) {
                if (lengthSq(vt - rb.v) > sq(kWake)) return true;
                continue;
            }
            if (near2(dist, vt - rb.pointVel(pb + o), -n, dt)) return true;
        }
        for (const SoftTyre& ty : a.tyres) {
            if (!tyreLive(a, ty)) continue;
            const Core W = tyreCore(ty, a.x[(size_t)ty.in], a.x[(size_t)ty.out]);
            Vec3 pa, pb, n;
            float dist = 0.0f;
            if (!between(W, W.c, K, pa, pb, n, dist)) {
                if (lengthSq(a.v[(size_t)ty.out] - rb.v) > sq(kWake)) return true;
                continue;
            }
            if (n.y < 1.0f - kClimb && near2(dist, a.v[(size_t)ty.out] - rb.pointVel(pb + o), -n, dt)) return true;
        }
        // Nodes with no skin on them (an engine block, a bare cube).
        for (int i = 0; i < a.nodeCount(); ++i) {
            const Vec3& p = a.x[(size_t)i];
            if (p.x < lo.x || p.x > hi.x || p.y < lo.y || p.y > hi.y || p.z < lo.z || p.z > hi.z || !touchable(a, i)) continue;
            const Vec3 d = nearestOn(K, p) - p;
            const float l = length(d);
            if (near2(l - K.round - a.radius[(size_t)i], a.v[(size_t)i] - rb.pointVel(p + d + o),
                      d * (1.0f / std::max(l, 1.0e-6f)), dt)) return true;
        }
        }
    }
    return false;
}

bool SoftContacts::tyreClosing(const SoftBody& b, const StaticWorld& world, const std::vector<int>& cand, float dt) {
    for (const SoftTyre& t : b.tyres) {
        if (!tyreLive(b, t)) continue;
        const Vec3& v = b.v[(size_t)t.out];
        const Core W = tyreCore(t, b.x[(size_t)t.in], b.x[(size_t)t.out]);
        const Vec3 r(t.radius + t.halfWidth + kNear + length(v) * dt * 2.0f);
        const Vec3 lo = b.origin + W.c - r, hi = b.origin + W.c + r;
        for (int s : cand) {
            const StaticShape& sh = world.shape(s);
            if (apart(lo, hi, sh.lo, sh.hi)) continue;
            Vec3 pa, pb, n;
            float dist = 0.0f;
            if (!between(W, W.c, coreOf(sh, b.origin), pa, pb, n, dist)) return true;
            if (n.y < 1.0f - kClimb && near2(dist, v, -n, dt)) return true;
        }
    }
    return false;
}

// How deep a rigid body is in the skin or a node of a soft one.
static float deepIn(const SoftBody& a, const Core& K, float r) {
    const Vec3 c = K.kind == Core::Block ? K.box.c : (K.kind == Core::Cylinder || K.kind == Core::Poly ? K.c : 0.5f * (K.c + K.d));
    float deep = 0.0f;
    for (const SoftTri& t : a.tris) {
        if (t.bits & TriGone) continue;
        Core T;
        T.kind = Core::Triangle;
        T.t[0] = a.x[t.a]; T.t[1] = a.x[t.b]; T.t[2] = a.x[t.c];
        T.round = kSkin;
        if (lengthSq(closestOnTriangle(c, T.t[0], T.t[1], T.t[2]) - c) > sq(r + kSkin)) continue;
        Vec3 pa, pb, n;
        float dist = 0.0f;
        if (!between(T, (T.t[0] + T.t[1] + T.t[2]) * (1.0f / 3.0f), K, pa, pb, n, dist)) return r;
        deep = std::max(deep, -dist);
    }
    for (int i = 0; i < a.nodeCount(); ++i)
        if (touchable(a, i)) deep = std::max(deep, a.radius[(size_t)i] + K.round - length(nearestOn(K, a.x[(size_t)i]) - a.x[(size_t)i]));
    return deep;
}

bool SoftContacts::stillInside(Pair& P, const SoftBody& a, const RigidBody& rb, int bi) {
    const auto it = std::find(P.inside.begin(), P.inside.end(), bi);
    if (it == P.inside.end() && !P.born) return false;
    float deep = 0.0f;
    for (int part = 0; part < solidCount(rb); ++part) {
        const Solid sd = solidOf(rb, part, a.origin);
        deep = std::max(deep, deepIn(a, sd.core, sd.size));
    }
    if (it == P.inside.end()) {
        if (deep <= kBorn) return false;
        P.inside.push_back(bi);
        return true;
    }
    if (deep > 0.0f) return true;
    P.inside.erase(it);
    return false;
}

// Is p in the hull of T's nodes? Walks to the hull's nearest point (Gilbert);
// a plane between the two ends it at once.
static bool inHull(const SoftBody& T, const Vec3& p) {
    Vec3 v = T.x[0] - p;
    for (int k = 0; k < 40 && lengthSq(v) > sq(0.005f); ++k) {
        Vec3 s;
        float least = 1.0e30f;
        for (int i = 0; i < T.nodeCount(); ++i) {
            if (T.gone(i)) continue;
            const Vec3 q = T.x[(size_t)i] - p;
            const float d = dot(v, q);
            if (d < least) { least = d; s = q; }
        }
        if (least > 0.0f) return false;
        const Vec3 e = s - v;
        v += e * clampf(-dot(v, e) / std::max(lengthSq(e), 1.0e-9f), 0.0f, 1.0f);
    }
    return true;
}

void SoftContacts::unhook(const SoftBody* a, const SoftBody* b) {
    for (auto& q : m_pairs) {
        Pair& P = *q;
        if (!P.b || !((P.a == a && P.b == b) || (P.a == b && P.b == a))) continue;
        const bool aBig = P.a->mass() >= P.b->mass();
        const SoftBody &C = aBig ? *P.a : *P.b, &T = aBig ? *P.b : *P.a;
        Vec3 lo, hi;
        T.bounds(lo, hi);
        lo = lo - C.origin;
        hi = hi - C.origin;
        for (const SoftTri& t : C.tris) {
            const Vec3 &x = C.x[t.a], &y = C.x[t.b], &z = C.x[t.c];
            if ((t.bits & TriGone) || apart(minV(x, minV(y, z)), maxV(x, maxV(y, z)), lo, hi)) continue;
            for (int g : { (int)t.group, (int)C.ngroup[t.a], (int)C.ngroup[t.b], (int)C.ngroup[t.c] }) {
                bool has = P.through.size() == P.through.capacity();
                for (const Near& n : P.through) has |= (int)n.key == g;
                if (!has) P.through.push_back({ (uint32_t)g, 1 });
            }
        }
    }
}

// Which groups the piece is still round, or still touches.
void SoftContacts::letOut(Pair& P) {
    if (!P.born && P.through.empty()) return;
    const bool aBig = P.a->mass() >= P.b->mass();
    const SoftBody &C = aBig ? *P.a : *P.b, &T = aBig ? *P.b : *P.a;
    const Vec3 off = C.origin - T.origin;
    Vec3 lo, hi;
    T.bounds(lo, hi);
    lo = lo - T.origin;
    hi = hi - T.origin;
    auto has = [&](int g) { for (const Near& n : P.through) if ((int)n.key == g) return true; return false; };
    if (P.born) {
        for (int i = 0; i < C.nodeCount(); ++i) {
            const Vec3 p = C.x[(size_t)i] + off;
            if (C.gone(i) || apart(p, p, lo, hi) || has((int)C.ngroup[(size_t)i]) || P.through.size() == P.through.capacity()) continue;
            if (inHull(T, p)) P.through.push_back({ (uint32_t)C.ngroup[(size_t)i], 1 });
        }
        return;
    }
    size_t kept = 0;
    for (const Near& n : P.through) {
        bool in = false;
        for (int i = 0; i < C.nodeCount() && !in; ++i) {
            if (C.gone(i) || (uint32_t)C.ngroup[(size_t)i] != n.key) continue;
            const Vec3 p = C.x[(size_t)i] + off, r(C.radius[(size_t)i] + kSkin);
            if (apart(p - r, p + r, lo, hi)) continue;
            in = inHull(T, p);
            for (size_t k = 0; k < T.tris.size() && !in; ++k) {
                const SoftTri& t = T.tris[k];
                in = !(t.bits & TriGone) && lengthSq(closestOnTriangle(p, T.x[t.a], T.x[t.b], T.x[t.c]) - p) < r.x * r.x;
            }
        }
        for (const SoftTri& t : C.tris) {
            if (in) break;
            if ((t.bits & TriGone) || (uint32_t)t.group != n.key) continue;
            const Vec3 a = C.x[t.a] + off, b = C.x[t.b] + off, c = C.x[t.c] + off;
            for (int i = 0; i < T.nodeCount() && !in; ++i)
                in = !T.gone(i) && lengthSq(closestOnTriangle(T.x[(size_t)i], a, b, c) - T.x[(size_t)i]) < sq(T.radius[(size_t)i] + kSkin);
        }
        if (in) P.through[kept++] = n;
    }
    P.through.resize(kept);
}

// ----------------------------------------------------------- candidates ------
void SoftContacts::beginPair(int index, RigidSet& rs, float dt) {
    Pair& P = *m_pairs[(size_t)index];
    SoftBody& a = *P.a;
    const Vec3 o = a.origin;

    if (!P.b) {
        // ---- a soft body and a rigid group ----
        P.onBody.clear();
        P.bodyTyre.clear();
        P.bodyTri.swap(P.bodyTriWas);
        P.bodyTri.clear();
        for (int bi : rs.groupBodies(P.group)) {
            const RigidBody& rb = rs.body(bi);
            if (!rb.alive || !(rb.collideMask & a.layer) || !(a.collideMask & rb.layer)) continue;
            if (stillInside(P, a, rb, bi)) continue;
            const float turn = length(rb.w) * rigidReach(rb) * dt * kReach;
            for (int part = 0; part < solidCount(rb); ++part) {
            const Solid sd = solidOf(rb, part, o);
            const Core& K = sd.core;
            const float size = sd.size;
            const uint64_t mine = ((uint64_t)(uint32_t)bi << 32) | ((uint64_t)part << 23);
            // Everything as seen from the body, which stands still.
            auto reachOf = [&](const Vec3& v) { return kPad + length(v - rb.v) * dt * kReach + turn; };
            const Vec3 c = sd.c;
            for (int i = 0; i < a.nodeCount(); ++i) {
                if (!touchable(a, i)) continue;
                const float r = a.radius[(size_t)i] + reachOf(a.v[(size_t)i]);
                if (lengthSq(a.x[(size_t)i] - c) > sq(r + size)) continue;
                if (length(nearestOn(K, a.x[(size_t)i]) - a.x[(size_t)i]) - K.round < r) P.onBody.push_back({ bi, (uint16_t)part, (uint16_t)i });
            }
            for (int l = 0; l < sd.lines; ++l) {
                Vec3 p, d;
                lineOf(K, l, p, d);
                const Vec3 llo = minV(p, p + d), lhi = maxV(p, p + d);
                for (size_t ti = 0; ti < a.tris.size(); ++ti) {
                    const SoftTri& t = a.tris[ti];
                    if (t.bits & TriGone) continue;
                    const Vec3 &x0 = a.x[t.a], &x1 = a.x[t.b], &x2 = a.x[t.c];
                    const float r = K.round + kSkin + std::max(reachOf(a.v[t.a]), std::max(reachOf(a.v[t.b]), reachOf(a.v[t.c])));
                    if (apart(minV(x0, minV(x1, x2)) - Vec3(r), maxV(x0, maxV(x1, x2)) + Vec3(r), llo, lhi)) continue;
                    P.bodyTri.push_back({ mine | ((uint64_t)l << 16) | (uint64_t)ti, 0 });
                }
            }
            if (K.kind == Core::Cylinder)
                for (size_t ti = 0; ti < a.tris.size(); ++ti) {
                    const SoftTri& t = a.tris[ti];
                    if (t.bits & TriGone) continue;
                    const Vec3 &x0 = a.x[t.a], &x1 = a.x[t.b], &x2 = a.x[t.c];
                    const Vec3 r(rb.radius + kSkin + std::max(reachOf(a.v[t.a]), std::max(reachOf(a.v[t.b]), reachOf(a.v[t.c]))));
                    if (apart(minV(x0, minV(x1, x2)) - r, maxV(x0, maxV(x1, x2)) + r, c, c)) continue;
                    P.bodyTri.push_back({ mine | ((uint64_t)kDisc << 16) | (uint64_t)ti, 0 });
                }
            for (size_t k = 0; k < a.tyres.size(); ++k) {
                const SoftTyre& ty = a.tyres[k];
                if (!tyreLive(a, ty)) continue;
                const float r = ty.radius + ty.halfWidth + reachOf(a.v[(size_t)ty.out]) + size;
                if (lengthSq(a.x[(size_t)ty.out] + ty.offset - c) < r * r)
                    P.bodyTyre.push_back({ mine | (uint64_t)k, 0 });
            }
            }
        }
        P.born = false;
        std::sort(P.bodyTri.begin(), P.bodyTri.end(), [](const NearB& x, const NearB& y) { return x.key < y.key; });
        remember(P.bodyTri, P.bodyTriWas);
        return;
    }

    // ---- two soft bodies ----
    SoftBody* B[2] = { P.a, P.b };
    const Vec3 off[2] = { Vec3(), P.b->origin - o };
    Vec3 p0;
    float m0 = 0.0f;
    for (SoftBody* s : B) { p0 += s->momentum(); m0 += s->mass(); }
    const Vec3 mean = m0 > 0.0f ? p0 / m0 : Vec3();     // seen moving along with both, things go least far
    Vec3 lo[2], hi[2];
    for (int k = 0; k < 2; ++k) {
        const SoftBody& s = *B[k];
        P.box[k].resize(s.x.size());
        P.triBox[k].resize(s.tris.size());
        lo[k] = Vec3(1e30f);
        hi[k] = Vec3(-1e30f);
        for (size_t i = 0; i < s.x.size(); ++i) {
            const Vec3 p = s.x[i] + off[k], q = p + (s.v[i] - mean) * (dt * kReach);
            Box& bx = P.box[k][i];
            bx.lo = minV(p, q);
            bx.hi = maxV(p, q);
            if (s.flags[i] & NodeGone) continue;
            const Vec3 r((s.flags[i] & NodeSurface) ? s.radius[i] : 0.0f);
            lo[k] = minV(lo[k], bx.lo - r);
            hi[k] = maxV(hi[k], bx.hi + r);
        }
        for (size_t i = 0; i < s.tris.size(); ++i) {
            const SoftTri& t = s.tris[i];
            const Box &x = P.box[k][t.a], &y = P.box[k][t.b], &z = P.box[k][t.c];
            P.triBox[k][i].lo = minV(x.lo, minV(y.lo, z.lo));
            P.triBox[k][i].hi = maxV(x.hi, maxV(y.hi, z.hi));
        }
    }
    letOut(P);
    const int big = B[0]->mass() >= B[1]->mass() ? 0 : 1;
    auto lets = [&](int k, int g) {
        if (k == big) for (const Near& n : P.through) if ((int)n.key == g) return true;
        return false;
    };
    const Vec3 pad(kPad + kSkin);
    const Vec3 rlo = maxV(lo[0], lo[1]) - pad, rhi = minV(hi[0], hi[1]) + pad;    // where both can be
    for (int k = 0; k < 2; ++k) {
        P.onTri[k].swap(P.onTriWas);
        P.onTri[k].clear();
        P.tyreNode[k].swap(P.tyreNodeWas);
        P.tyreNode[k].clear();
        const SoftBody& N = *B[k];
        const SoftBody& T = *B[1 - k];
        const std::vector<Box>& nb = P.box[k];
        P.nodes.clear();
        for (size_t i = 0; i < N.x.size(); ++i) {
            const Vec3 r(N.radius[i]);
            if (!apart(nb[i].lo - r, nb[i].hi + r, rlo, rhi) && touchable(N, (int)i) && !lets(k, (int)N.ngroup[i])) P.nodes.push_back((uint16_t)i);
        }
        for (size_t ti = 0; ti < T.tris.size(); ++ti) {
            const SoftTri& t = T.tris[ti];
            const Box& tb = P.triBox[1 - k][ti];
            if ((t.bits & TriGone) || apart(tb.lo, tb.hi, rlo, rhi) || lets(1 - k, (int)t.group)) continue;
            const Vec3 tlo = tb.lo - Vec3(kPad), thi = tb.hi + Vec3(kPad);
            const Vec3 q0 = T.x[t.a] + off[1 - k], q1 = T.x[t.b] + off[1 - k], q2 = T.x[t.c] + off[1 - k];
            const Vec3 tv = (T.v[t.a] + T.v[t.b] + T.v[t.c]) * (1.0f / 3.0f);
            for (uint16_t i : P.nodes) {
                const Vec3 r(N.radius[i]);
                if (apart(nb[i].lo - r, nb[i].hi + r, tlo, thi)) continue;
                const Vec3 p = N.x[i] + off[k];
                float s[3];
                nearestShares(p, q0, q1, q2, s);
                const Vec3 d = p - (q0 * s[0] + q1 * s[1] + q2 * s[2]);
                // By how fast they move against each other: two crushed noses
                // travel together, and what lies in them stays where it is.
                if (lengthSq(d) > sq(N.radius[i] + kPad + length(N.v[i] - tv) * dt * kReach)) continue;
                const bool within = P.born && lengthSq(d) < sq(std::max(0.0f, N.radius[i] - kBorn));
                P.onTri[k].push_back({ ((uint32_t)ti << 16) | i, within ? kPassing : signOf(dot(d, cross(q1 - q0, q2 - q0))),
                                       P.born ? thinFor(N.radius[i] - length(d)) : (uint8_t)0 });
            }
        }
        remember(P.onTri[k], P.onTriWas);

        // This body's tyres on the other's nodes and triangles.
        P.tyreTri[k].swap(P.onTriWas);
        P.tyreTri[k].clear();
        for (size_t w = 0; w < N.tyres.size(); ++w) {
            const SoftTyre& ty = N.tyres[w];
            if (!tyreLive(N, ty)) continue;
            const Box& hb = nb[(size_t)ty.out];
            const Vec3 r(ty.radius + ty.halfWidth + length(ty.offset) + kPad + kSkin);
            const Vec3 wlo = hb.lo - r, whi = hb.hi + r;
            const Core W = tyreCore(ty, N.x[(size_t)ty.in] + off[k], N.x[(size_t)ty.out] + off[k]);
            Vec3 on, dn;
            float dist = 0.0f;
            if (apart(wlo, whi, lo[1 - k], hi[1 - k])) continue;
            for (size_t i = 0; i < T.x.size(); ++i)
                if (!apart(P.box[1 - k][i].lo, P.box[1 - k][i].hi, wlo, whi) && touchable(T, (int)i)) {
                    // A bed torn off has its wheels in their arches still.
                    Vec3 n;
                    float deep = 0.0f;
                    const bool within = P.born && ballInDisc(W, T.x[i] + off[1 - k], T.radius[i], n, deep) && deep > kBorn;
                    P.tyreNode[k].push_back({ ((uint32_t)w << 16) | (uint32_t)i, within ? kPassing : (int8_t)0 });
                }
            for (size_t i = 0; i < T.tris.size(); ++i)
                if (!(T.tris[i].bits & TriGone) && !apart(P.triBox[1 - k][i].lo, P.triBox[1 - k][i].hi, wlo, whi)) {
                    const SoftTri& t = T.tris[i];
                    int8_t side = 0;
                    if (P.born && discOnTri(W, triCore(T.x[t.a] + off[1 - k], T.x[t.b] + off[1 - k], T.x[t.c] + off[1 - k]), side, on, dn, dist) && dist < -kBorn) side = kPassing;
                    P.tyreTri[k].push_back({ ((uint32_t)w << 16) | (uint32_t)i, side });
                }
        }
        remember(P.tyreNode[k], P.tyreNodeWas);
        remember(P.tyreTri[k], P.onTriWas);
    }
    P.tyreTyre.clear();
    for (size_t i = 0; i < a.tyres.size(); ++i)
        for (size_t j = 0; j < P.b->tyres.size(); ++j) {
            const SoftTyre &ta = a.tyres[i], &tb = P.b->tyres[j];
            if (!tyreLive(a, ta) || !tyreLive(*P.b, tb)) continue;
            const float r = ta.radius + tb.radius + ta.halfWidth + tb.halfWidth + kPad +
                            length(a.v[(size_t)ta.out] - P.b->v[(size_t)tb.out]) * dt * kReach;
            if (lengthSq(a.x[(size_t)ta.out] + ta.offset - (P.b->x[(size_t)tb.out] + off[1] + tb.offset)) < r * r)
                P.tyreTyre.push_back({ ((uint32_t)i << 16) | (uint32_t)j, 0 });
        }

    // Edges across edges.
    P.edge.swap(P.edgeWas);
    P.edge.clear();
    P.edgesB.clear();
    P.edgeBoxB.clear();
    P.flatB.clear();
    auto edgeBox = [&](int k, const SoftEdge& e) {
        const Box &x = P.box[k][e.a], &y = P.box[k][e.b];
        return Box{ minV(x.lo, y.lo), maxV(x.hi, y.hi) };
    };
    for (size_t j = 0; j < P.b->edges.size(); ++j) {
        const Box e = edgeBox(1, P.b->edges[j]);
        if (P.b->edges[j].beam >= 0 && P.b->beams[(size_t)P.b->edges[j].beam].broken) continue;
        if (apart(e.lo, e.hi, rlo, rhi) || lets(1, (int)P.b->ngroup[P.b->edges[j].a])) continue;
        P.edgesB.push_back((uint16_t)j);
        P.edgeBoxB.push_back(e);
        P.flatB.push_back(flat(*P.b, P.b->edges[j]));
    }
    for (size_t i = 0; i < a.edges.size(); ++i) {
        const SoftEdge& ea = a.edges[i];
        if (ea.beam >= 0 && a.beams[(size_t)ea.beam].broken) continue;
        Box e = edgeBox(0, ea);
        if (apart(e.lo, e.hi, rlo, rhi) || lets(0, (int)a.ngroup[ea.a])) continue;
        const bool even = flat(a, ea);
        e.lo -= pad;
        e.hi += pad;
        const Vec3 a0 = a.x[ea.a], a1 = a.x[ea.b];
        const Vec3 av = 0.5f * (a.v[ea.a] + a.v[ea.b]);
        for (size_t n = 0; n < P.edgesB.size(); ++n) {
            if (apart(e.lo, e.hi, P.edgeBoxB[n].lo, P.edgeBoxB[n].hi)) continue;
            const uint16_t j = P.edgesB[n];
            const SoftEdge& eb = P.b->edges[j];
            if (even && P.flatB[n]) continue;
            const Vec3 b0 = P.b->x[eb.a] + off[1], b1 = P.b->x[eb.b] + off[1];
            Vec3 c1, c2;
            segSeg(a0, a1, b0, b1, c1, c2);
            if (lengthSq(c1 - c2) > sq(kSkin + kPad + length(av - 0.5f * (P.b->v[eb.a] + P.b->v[eb.b])) * dt * kReach)) continue;
            const bool within = P.born && lengthSq(c1 - c2) < sq(kSkin - kBorn);
            P.edge.push_back({ ((uint32_t)i << 16) | j, within ? kPassing : signOf(dot(cross(a1 - a0, b1 - b0), c1 - c2)),
                               P.born ? thinFor(kSkin - length(c1 - c2)) : (uint8_t)0 });
        }
    }
    remember(P.edge, P.edgeWas);
    P.born = false;
}

void SoftContacts::beginSkin(SoftBody& b, const StaticWorld& world, float dt) {
    b.m_triSegs.swap(b.m_triSegsWas);
    b.m_triSegs.clear();
    b.m_tyreShapes.clear();
    if (!b.awake() || !b.collideWorld || b.m_cand.empty()) return;
    const float reach = b.maxSpeed() * dt * kReach + kPad + kSkin;
    const Vec3 blo = b.m_lo - Vec3(reach), bhi = b.m_hi + Vec3(reach);
    for (int si : b.m_cand) {
        const Core K = coreOf(world.shape(si), b.origin);
        const int nl = b.tris.empty() ? 0 : lineCount(world.shape(si).kind);
        for (int l = 0; l < nl; ++l) {
            Vec3 p, d;
            lineOf(K, l, p, d);
            const Vec3 r(K.round);
            const Vec3 llo = minV(p, p + d) - r, lhi = maxV(p, p + d) + r;
            if (apart(blo, bhi, llo, lhi)) continue;
            for (size_t ti = 0; ti < b.tris.size(); ++ti) {
                const SoftTri& t = b.tris[ti];
                if (t.bits & TriGone) continue;
                if ((b.flags[t.a] & b.flags[t.b] & b.flags[t.c]) & NodeNoWorld) continue;
                const Vec3 &x0 = b.x[t.a], &x1 = b.x[t.b], &x2 = b.x[t.c];
                const float vm = std::max(lengthSq(b.v[t.a]), std::max(lengthSq(b.v[t.b]), lengthSq(b.v[t.c])));
                const Vec3 g(std::sqrt(vm) * dt * kReach + kPad + kSkin);
                if (apart(minV(x0, minV(x1, x2)) - g, maxV(x0, maxV(x1, x2)) + g, llo, lhi)) continue;
                SoftBody::TriSeg c;
                c.key = ((uint64_t)(uint32_t)si << 20) | ((uint64_t)l << 16) | (uint64_t)ti;
                c.p = p;
                c.d = d;
                c.r = K.round;
                b.m_triSegs.push_back(c);
            }
            // Bars come last in the list of edges.
            for (size_t ei = b.edges.size(); ei-- > 0 && b.edges[ei].beam >= 0;) {
                const SoftEdge& e = b.edges[ei];
                if (b.beams[(size_t)e.beam].broken) continue;
                const Vec3 &x0 = b.x[e.a], &x1 = b.x[e.b];
                const Vec3 g(std::sqrt(std::max(lengthSq(b.v[e.a]), lengthSq(b.v[e.b]))) * dt * kReach + kPad + kSkin);
                if (apart(minV(x0, x1) - g, maxV(x0, x1) + g, llo, lhi)) continue;
                SoftBody::TriSeg c;
                c.key = (1ull << 60) | ((uint64_t)(uint32_t)si << 20) | ((uint64_t)l << 16) | (uint64_t)ei;
                c.side = signOf(dot(cross(x1 - x0, d), x0 - p));
                c.p = p;
                c.d = d;
                c.r = K.round;
                b.m_triSegs.push_back(c);
            }
        }
        for (size_t k = 0; k < b.tyres.size(); ++k) {
            const SoftTyre& t = b.tyres[k];
            if (!tyreLive(b, t)) continue;
            const StaticShape& s = world.shape(si);
            const Vec3 c = b.x[(size_t)t.out] + t.offset + b.origin;
            const Vec3 r(t.radius + kPad + length(b.v[(size_t)t.out]) * dt * kReach);
            if (!apart(c - r, c + r, s.lo, s.hi)) b.m_tyreShapes.push_back({ (int)k, si });
        }
    }
    std::sort(b.m_triSegs.begin(), b.m_triSegs.end(),
              [](const SoftBody::TriSeg& x, const SoftBody::TriSeg& y) { return x.key < y.key; });
    remember(b.m_triSegs, b.m_triSegsWas);
}

// ------------------------------------------------------------ the sub step ---
static View viewOf(std::vector<Vec3>& xp, std::vector<Vec3>& dx, const SoftBody& b) {
    View v;
    v.xp = xp.data();
    v.dx = dx.data();
    v.v = b.v.data();
    v.w = b.w.data();
    v.out = b.maxDepenetration;
    v.face = b.sheetFaces();
    return v;
}

static inline Grip nodeGrip(const View& s, int i) {
    Grip g;
    g.s = &s;
    g.n = 1;
    g.id[0] = i;
    g.b[0] = 1.0f;
    return g;
}
static inline Grip triGrip(const View& s, const SoftTri& t, const float* b) {
    Grip g;
    g.s = &s;
    g.n = 3;
    g.id[0] = t.a; g.id[1] = t.b; g.id[2] = t.c;
    g.b[0] = b[0]; g.b[1] = b[1]; g.b[2] = b[2];
    return g;
}

// Nodes of N on triangles of T; o: N's frame in T's. own: both are one body.
template <class List, class Took>
static void solveNodes(List& list, const SoftBody& N, const SoftBody& T, const View& vn, const View& vt, const Vec3& o, float mu, float h, bool own, Took took) {
    for (auto& c : list) {
        const int i = (int)(c.key & 0xFFFFu);
        const SoftTri& t = T.tris[c.key >> 16];
        const Vec3 p = vn.at(i) + o, q0 = vt.at(t.a), q1 = vt.at(t.b), q2 = vt.at(t.c);
        const Vec3 n = cross(q1 - q0, q2 - q0);
        const float nn = lengthSq(n), full = N.radius[(size_t)i], R = full - kThin * (float)c.thin;
        const float up = dot(p - q0, n);
        if (nn < 1.0e-14f) continue;
        if (c.side == kPassing) {
            float s[3];
            nearestShares(p, q0, q1, q2, s);
            if (lengthSq(p - (q0 * s[0] + q1 * s[1] + q2 * s[2])) > full * full) { c.side = signOf(up); c.thin = 0; }
            continue;
        }
        if (c.side * up > 0.0f && up * up > R * R * nn && !c.thin) continue;       // clear of it, on its own side
        const float inv = 1.0f / std::sqrt(nn), sd = up * inv;
        if (c.thin && c.side * sd > R) { c.thin = std::min(c.thin, thinFor(full - c.side * sd)); continue; }
        float s[3];
        const int part = nearestShares(p, q0, q1, q2, s);
        Vec3 dir;
        float depth = 0.0f;
        if (part == 0) {
            const float dist = c.side * sd;
            if (dist < -kLost) { c.side = (int8_t)-c.side; continue; }
            dir = n * (inv * c.side);
            depth = R - dist;
        } else {
            const Vec3 d = p - (q0 * s[0] + q1 * s[1] + q2 * s[2]);
            const float l = length(d);
            const bool open = (part & t.bits) != 0;
            if (l > R || open) c.side = signOf(sd);
            if (l > R) c.thin = std::min(c.thin, thinFor(full - l));
            if (l >= R || l < 1.0e-6f) continue;
            // Behind the plane beside a seam: past the ridge in front of
            // the neighbour, or slipped under it. The neighbour knows.
            if (c.side * sd < 0.0f) continue;
            dir = d * (1.0f / l);
            depth = R - l;
        }
        took(press(nodeGrip(vn, i), triGrip(vt, t, s), dir, own ? kOwnEase * depth : depth, mu, h), (int)N.ngroup[(size_t)i], (int)t.group);
    }
}

void SoftContacts::solvePair(int index, RigidSet& rs, float h) {
    Pair& P = *m_pairs[(size_t)index];
    SoftBody& a = *P.a;
    View va = viewOf(a.xp, a.m_dx, a);
    if (a.keepRubs) va.rubs = &a.rubs;

    if (!P.b) {
        // ---- a soft body and a rigid group ----
        const Vec3 o = a.origin;
        int have = -1, havePart = 0;
        Solid sd;
        const Core& K = sd.core;
        auto coreFor = [&](int bi, int part) {
            if (have != bi || havePart != part) { sd = solidOf(rs.body(bi), part, o); have = bi; havePart = part; }
        };
        auto took = [&](RigidBody& rb, const Pressed& p) {
            if (p.by <= 0.0f) return;
            rb.hitJ -= p.j;
            rb.hitPeak = std::max(rb.hitPeak, length(p.j) / h);
            a.m_contactJ += p.j;
            a.m_contactLoss += p.loss;
            ++a.m_contactCount;
            ++a.m_touching;
            have = -1;      // old depth coming out has moved it: the next contact must not push that far again
        };
        auto bodyGrip = [&](RigidBody& rb, const Vec3& at) {
            Grip g;
            g.rb = &rb;
            g.r = at - (rb.x - o);
            return g;
        };
        for (const NodeBody& c : P.onBody) {
            RigidBody& rb = rs.body(c.body);
            coreFor(c.body, c.part);
            const Vec3 p = va.at(c.node);
            Vec3 on, n;
            float dist = 0.0f;
            if (K.kind == Core::Block) {
                const Vec3 q = p - K.box.c;
                float most = -1.0e9f;
                bool in = true;
                on = K.box.c;
                for (int i = 0; i < 3; ++i) {
                    const float u = dot(q, K.box.ax[i]), s = std::fabs(u) - K.box.h[i];
                    if (s > most) { most = s; n = K.box.ax[i] * (u < 0.0f ? -1.0f : 1.0f); }
                    in &= s <= 0.0f;
                    on += K.box.ax[i] * clampf(u, -K.box.h[i], K.box.h[i]);
                }
                if (in) { dist = most; on = p - n * most; }
                else { const Vec3 d = p - on; dist = length(d); if (dist > 1.0e-6f) n = d * (1.0f / dist); }
            } else if (K.kind == Core::Poly) {
                nearestOnHull(*K.hull, rotate(conjugate(K.q), p - K.c), on, n, dist);
                on = K.c + rotate(K.q, on);
                n = rotate(K.q, n);
            }
            else if (K.kind == Core::Cylinder) {
                Vec3 out;
                float deep = 0.0f;
                if (!ballInDisc(K, p, a.radius[c.node], out, deep)) continue;
                n = -out;
                dist = a.radius[c.node] - deep;
                on = p;
            } else {
                const Vec3 q = nearestOn(K, p), d = p - q;
                const float l = length(d);
                n = l > 1.0e-6f ? d * (1.0f / l) : Vec3(0.0f, 1.0f, 0.0f);
                dist = l - K.round;
                on = q + n * K.round;
            }
            const float depth = a.radius[c.node] - dist;
            if (depth <= 0.0f) continue;
            took(rb, press(nodeGrip(va, c.node), bodyGrip(rb, on), n, depth, gripOn(a, rb, sd.material, PhysMat::SheetSteel), h));
        }
        for (NearB& c : P.bodyTri) {
            const int bi = (int)(c.key >> 32), part = (int)((c.key >> 23) & 511u), l = (int)((c.key >> 16) & 127u);
            const SoftTri& t = a.tris[(size_t)(c.key & 0xFFFFu)];
            RigidBody& rb = rs.body(bi);
            coreFor(bi, part);
            if (l == kDisc) {
                Core T;
                T.kind = Core::Triangle;
                T.t[0] = va.at(t.a); T.t[1] = va.at(t.b); T.t[2] = va.at(t.c);
                T.round = kSkin;
                Vec3 pb, n;
                float dist = 0.0f, s[3];
                if (!discOnTri(K, T, c.side, pb, n, dist)) continue;
                nearestShares(pb, T.t[0], T.t[1], T.t[2], s);
                took(rb, press(triGrip(va, t, s), bodyGrip(rb, pb), -n, -dist, gripOn(a, rb, sd.material, PhysMat::SheetSteel), h));
                continue;
            }
            Vec3 p, d;
            lineOf(K, l, p, d);
            Bite bt[2];
            for (int k = 0; k < 2; ++k) {
                // looked at again for the second end: the first has moved it
                const Vec3 x[3] = { va.at(t.a), va.at(t.b), va.at(t.c) };
                if (k >= bite(p, d, K.round + kSkin, x, c.side, bt)) break;
                took(rb, press(triGrip(va, t, bt[k].s), bodyGrip(rb, bt[k].at + bt[k].n * K.round), bt[k].n, bt[k].depth,
                               gripOn(a, rb, sd.material, PhysMat::SheetSteel), h));
            }
        }
        for (const NearB& c : P.bodyTyre) {
            RigidBody& rb = rs.body((int)(c.key >> 32));
            coreFor((int)(c.key >> 32), (int)((c.key >> 23) & 511u));
            const SoftTyre& ty = a.tyres[(size_t)(c.key & 0xFFFFu)];
            const Vec3 in = va.at(ty.in), out = va.at(ty.out);
            const Core W = tyreCore(ty, in, out);
            Vec3 pa, pb, n;
            float dist = 0.0f;
            if (!between(W, W.c, K, pa, pb, n, dist) || dist >= 0.0f || n.y > 1.0f - kClimb) continue;
            const Vec3 at = pb + n * K.round;
            const bool tread = std::fabs(dot(n, W.d)) < 0.7f;
            took(rb, press(tyreGrip(va, ty, in, out, at, n), bodyGrip(rb, at), n, -dist, gripOn(a, rb, sd.material, PhysMat::Rubber), h,
                           tread ? &W.d : nullptr));
        }
        return;
    }

    // ---- two soft bodies ----
    SoftBody& b = *P.b;
    View vb = viewOf(b.xp, b.m_dx, b);
    if (b.keepRubs) vb.rubs = &b.rubs;
    const View* V[2] = { &va, &vb };
    SoftBody* B[2] = { &a, &b };
    const Vec3 off = b.origin - a.origin;          // b's frame in a's
    const float mu = std::sqrt(a.friction * b.friction);
    // `j` on body k, its reaction on the other; the loss halved between them.
    auto took = [&](int k, const Pressed& p) {
        if (p.by <= 0.0f) return;
        SoftBody &x = *B[k], &y = *B[1 - k];
        x.m_contactJ += p.j;
        y.m_contactJ -= p.j;
        x.m_contactLoss += 0.5f * p.loss;
        y.m_contactLoss += 0.5f * p.loss;
        ++x.m_contactCount;
        ++y.m_contactCount;
        ++x.m_touching;
        ++y.m_touching;
    };

    for (int k = 0; k < 2; ++k) {
        const SoftBody &N = *B[k], &T = *B[1 - k];
        const View &vn = *V[k], &vt = *V[1 - k];
        const Vec3 o = k == 0 ? -off : off;        // the node's frame in the triangle's
        solveNodes(P.onTri[k], N, T, vn, vt, o, mu, h, false, [&](const Pressed& p, int, int) { took(k, p); });
    }

    for (Near& c : P.edge) {
        const SoftEdge &ea = a.edges[c.key >> 16], &eb = b.edges[c.key & 0xFFFFu];
        const Vec3 a0 = va.at(ea.a), a1 = va.at(ea.b), b0 = vb.at(eb.a) + off, b1 = vb.at(eb.b) + off;
        float s = 0.0f, t = 0.0f, l = 0.0f;
        Vec3 d;
        int8_t now = 0;
        if (!cross2(a0, a1 - a0, b0, b1 - b0, s, t, d, l, now)) { if (now || c.side != kPassing) c.side = now; continue; }
        if (c.side == 0) c.side = now;
        if (c.side == kPassing) { if (l >= kSkin) { c.side = now; c.thin = 0; } continue; }
        const float dist = now == c.side ? l : -l, R = kSkin - kThin * (float)c.thin;
        if (dist >= R) { c.thin = std::min(c.thin, thinFor(kSkin - dist)); continue; }
        if (dist < -kLost) { c.side = now; continue; }
        Grip ga, gb;
        ga.s = &va; ga.n = 2; ga.id[0] = ea.a; ga.id[1] = ea.b; ga.b[0] = 1.0f - s; ga.b[1] = s;
        gb.s = &vb; gb.n = 2; gb.id[0] = eb.a; gb.id[1] = eb.b; gb.b[0] = 1.0f - t; gb.b[1] = t;
        took(0, press(ga, gb, d * ((now == c.side ? 1.0f : -1.0f) / l), R - dist, mu, h));
    }

    for (int k = 0; k < 2; ++k) {
        const SoftBody &N = *B[k], &T = *B[1 - k];
        const View &vn = *V[k], &vt = *V[1 - k];
        const Vec3 o = k == 0 ? off : -off;        // the other's frame in the tyre's
        // A wheel that stands, with a car on it, does not turn for a door that
        // leans on it: without this the door slid round the tread and back for ever.
        const bool light = T.mass() < 0.25f * N.mass();
        auto rolls = [&](const SoftTyre& ty, const Vec3& n, const Vec3& axis) {
            return std::fabs(dot(n, axis)) < 0.7f && !(light && std::fabs(ty.tread) < 0.2f);
        };
        for (Near& c : P.tyreNode[k]) {
            const SoftTyre& ty = N.tyres[c.key >> 16];
            const int i = (int)(c.key & 0xFFFFu);
            const Vec3 in = vn.at(ty.in), out = vn.at(ty.out), p = vt.at(i) + o;
            const Core W = tyreCore(ty, in, out);
            Vec3 n;
            float depth = 0.0f;
            if (!ballInDisc(W, p, T.radius[(size_t)i], n, depth)) { c.side = 0; continue; }
            if (c.side == kPassing) continue;
            const bool tread = rolls(ty, n, W.d);
            took(k, press(tyreGrip(vn, ty, in, out, p, n), nodeGrip(vt, i), n, depth, mu, h, tread ? &W.d : nullptr));
        }
        for (Near& c : P.tyreTri[k]) {
            const SoftTyre& ty = N.tyres[c.key >> 16];
            const SoftTri& t = T.tris[c.key & 0xFFFFu];
            const Vec3 in = vn.at(ty.in), out = vn.at(ty.out);
            const Core W = tyreCore(ty, in, out);
            const Core K = triCore(vt.at(t.a) + o, vt.at(t.b) + o, vt.at(t.c) + o);
            Vec3 pb, n;
            float dist = 0.0f, s[3];
            const bool passing = c.side == kPassing;
            int8_t side = passing ? (int8_t)0 : c.side;
            const bool into = discOnTri(W, K, side, pb, n, dist);
            if (passing && into) continue;
            c.side = side;
            if (!into) continue;
            nearestShares(pb, K.t[0], K.t[1], K.t[2], s);
            const bool tread = rolls(ty, n, W.d);
            took(k, press(tyreGrip(vn, ty, in, out, pb, n), triGrip(vt, t, s), n, -dist, mu, h, tread ? &W.d : nullptr));
        }
    }
    for (const Near& c : P.tyreTyre) {
        const SoftTyre &ta = a.tyres[c.key >> 16], &tb = b.tyres[c.key & 0xFFFFu];
        const Vec3 ai = va.at(ta.in), ao = va.at(ta.out), bi = vb.at(tb.in), bo = vb.at(tb.out);
        const Core A = tyreCore(ta, ai, ao);
        Core K = tyreCore(tb, bi, bo);
        K.c += off;
        Vec3 pa, pb, n;
        float dist = 0.0f;
        if (!between(A, A.c, K, pa, pb, n, dist) || dist >= 0.0f) continue;
        took(0, press(tyreGrip(va, ta, ai, ao, pa, n), tyreGrip(vb, tb, bi, bo, pa - off, -n), n, -dist, 0.0f, h));
    }
}

// ---------------------------------------------------------- its own parts ----
void SoftContacts::selfOf(SoftBody& b) {
    b.m_selfPair = -1;
    if (b.panels.empty() || !b.awake() || !(b.m_selfWatch || b.m_plasticWork > 500.0f)) return;
    b.m_selfPair = pairOf(&b, &b);
}

void SoftContacts::beginSelf(SoftBody& b, float dt) {
    if (b.m_selfPair < 0) return;
    Pair& P = *m_pairs[(size_t)b.m_selfPair];
    if (b.m_joined.empty()) b.prepare(b.m_preparedH);
    std::vector<Near>& list = P.onTri[0];
    list.swap(P.onTriWas);
    list.clear();
    const Drift whole(b);
    auto panel = [&](int g) { return b.panels[(size_t)g] != 0; };
    // A door jammed against the wing beside it, on a hinge that springs, is a
    // thing rocking on two points as in SoftBody::endStep: it rubs there. What it
    // loses the rest of the car takes.
    P.rubs.resize(b.panels.size(), 0);
    Vec3 lost;
    float mass = 0.0f;
    const float before = b.kineticEnergy();
    for (size_t i = 0; i < b.x.size(); ++i) {
        mass += b.nmass[i];
        if (!P.rubs[(size_t)b.ngroup[i]]) continue;
        const Vec3 rel = b.v[i] - whole.at(b.x[i]);
        if (lengthSq(rel) > sq(kSwing)) continue;
        b.v[i] -= rel * (kSwingRub * dt);
        lost += rel * (kSwingRub * dt * b.nmass[i]);
    }
    if (lengthSq(lost) > 0.0f) {
        for (Vec3& v : b.v) v += lost / mass;
        b.m_contactLoss += before - b.kineticEnergy();
    }
    std::fill(P.rubs.begin(), P.rubs.end(), (uint8_t)0);
    // Each panel's bounds: a car has a dozen, and little of it is near any.
    std::vector<Box>& near = P.triBox[1];
    near.assign(b.panels.size(), Box{ Vec3(1.0e30f), Vec3(-1.0e30f) });
    std::vector<Box>& at = P.box[0];
    at.resize(b.x.size());
    for (size_t i = 0; i < b.x.size(); ++i) {
        const Vec3 r(b.radius[i] + kPad + length(b.v[i] - whole.at(b.x[i])) * dt * kReach);
        at[i].lo = b.x[i] - r;
        at[i].hi = b.x[i] + r;
        const size_t g = (size_t)b.ngroup[i];
        if (!b.panels[g] || (b.flags[i] & NodeGone)) continue;
        near[g].lo = minV(near[g].lo, at[i].lo);
        near[g].hi = maxV(near[g].hi, at[i].hi);
    }
    auto look = [&](size_t ti, const Vec3& tlo, const Vec3& thi, uint16_t i) {
        if (apart(at[i].lo, at[i].hi, tlo, thi)) return;
        const SoftTri& t = b.tris[ti];
        // What a beam holds against it is that beam's to keep off it.
        if (b.joined(i, t.a) || b.joined(i, t.b) || b.joined(i, t.c)) return;
        const Vec3 &q0 = b.x[t.a], &q1 = b.x[t.b], &q2 = b.x[t.c], &p = b.x[i];
        const Vec3 tv = (b.v[t.a] + b.v[t.b] + b.v[t.c]) * (1.0f / 3.0f);
        float s[3];
        nearestShares(p, q0, q1, q2, s);
        const Vec3 d = p - (q0 * s[0] + q1 * s[1] + q2 * s[2]);
        const float R = b.radius[i];
        if (lengthSq(d) > sq(R + kPad + length(b.v[i] - tv) * dt * kReach)) return;
        Near c{ ((uint32_t)ti << 16) | i, signOf(dot(d, cross(q1 - q0, q2 - q0))) };
        // Built nearer than the skin is thick, it is what the one is bolted to
        // the other by, not two things that met: a bumper off its left bolts hung
        // level, hooked on the end of the rail it is built around.
        const Vec3 &o0 = b.built[t.a], &o1 = b.built[t.b], &o2 = b.built[t.c];
        nearestShares(b.built[i], o0, o1, o2, s);
        const Vec3 e = b.built[i] - (o0 * s[0] + o1 * s[1] + o2 * s[2]);
        if (lengthSq(e) < R * R) {
            if (b.bolted(b.ngroup[i], t.group)) c.side = kPassing;
            else {
                // Neighbours only, a bonnet and the wing beside it: they keep
                // their sides, as near as they were built.
                c.side = signOf(dot(e, cross(o1 - o0, o2 - o0)));
                c.thin = thinFor(R - length(e));
            }
        }
        if (P.born) c.thin = std::max(c.thin, thinFor(R - length(d)));
        list.push_back(c);
    };
    // Once for everything near a panel; then its triangles against the others'
    // nodes, and its nodes against the triangles that are no panel's.
    P.nodes.clear();
    P.edgesB.clear();
    for (size_t i = 0; i < b.x.size(); ++i) {
        if ((b.flags[i] & (NodeHub | NodeNoWorld)) || !touchable(b, (int)i)) continue;
        if (panel(b.ngroup[i])) { P.edgesB.push_back((uint16_t)i); continue; }
        bool close = false;
        for (size_t g = 0; g < near.size() && !close; ++g) close = b.panels[g] && !apart(near[g].lo, near[g].hi, at[i].lo, at[i].hi);
        if (close) P.nodes.push_back((uint16_t)i);
    }
    for (size_t ti = 0; ti < b.tris.size(); ++ti) {
        const SoftTri& t = b.tris[ti];
        if ((t.bits & TriGone) || ((b.flags[t.a] | b.flags[t.b] | b.flags[t.c]) & NodeGone)) continue;
        const Vec3 tlo = minV(b.x[t.a], minV(b.x[t.b], b.x[t.c])), thi = maxV(b.x[t.a], maxV(b.x[t.b], b.x[t.c]));
        const bool mine = panel(t.group);
        if (mine) for (uint16_t i : P.nodes) look(ti, tlo, thi, i);
        bool close = mine;
        for (size_t g = 0; g < near.size() && !close; ++g) close = b.panels[g] && !apart(near[g].lo, near[g].hi, tlo, thi);
        if (close) for (uint16_t i : P.edgesB) if (b.ngroup[i] != t.group) look(ti, tlo, thi, i);
    }
    remember(list, P.onTriWas);
    P.born = false;
}

void SoftContacts::solveSelf(SoftBody& b, float h) {
    if (b.m_selfPair < 0) return;
    Pair& P = *m_pairs[(size_t)b.m_selfPair];
    View v = viewOf(b.xp, b.m_dx, b);
    v.face = nullptr;                 // among themselves a rim is a rim
    solveNodes(P.onTri[0], b, b, v, v, Vec3(), b.friction, h, true, [&](const Pressed& p, int ga, int gt) {
        if (p.by <= 0.0f) return;
        b.m_contactLoss += p.loss;
        ++b.m_selfTouching;
        for (int g : { ga, gt }) if (b.panels[(size_t)g]) P.rubs[(size_t)g] = 1;
    });
}

void SoftContacts::solveSkin(SoftBody& b, const StaticWorld& world, float h) {
    if (!b.awake() || (b.m_triSegs.empty() && b.m_tyreShapes.empty())) return;
    View v = viewOf(b.xp, b.m_dx, b);
    if (b.keepRubs) v.rubs = &b.rubs;
    auto took = [&](const Pressed& p) {
        if (p.by <= 0.0f) return;
        b.m_contactJ += p.j;
        b.m_contactLoss += p.loss;
        ++b.m_contactCount;
    };
    for (SoftBody::TriSeg& c : b.m_triSegs) {
        if (c.key >> 60) {
            // A bar against a post's axis or a box's edge.
            const SoftEdge& e = b.edges[(size_t)(c.key & 0xFFFFu)];
            const Vec3 x0 = v.at(e.a), dx = v.at(e.b) - x0;
            float s = 0.0f, n1 = 0.0f, l = 0.0f;
            Vec3 d;
            int8_t now = 0;
            if (!cross2(x0, dx, c.p, c.d, s, n1, d, l, now)) { c.side = now; continue; }
            if (c.side == 0) c.side = now;
            const float R = c.r + kSkin, dist = now == c.side ? l : -l;
            if (dist >= R) continue;
            if (dist < -kLost - c.r) { c.side = now; continue; }
            Grip g;
            g.s = &v; g.n = 2; g.id[0] = e.a; g.id[1] = e.b; g.b[0] = 1.0f - s; g.b[1] = s;
            took(press(g, Grip(), d * ((now == c.side ? 1.0f : -1.0f) / l), R - dist, b.friction, h));
            continue;
        }
        const SoftTri& t = b.tris[(size_t)(c.key & 0xFFFFu)];
        Bite bt[2];
        for (int k = 0; k < 2; ++k) {
            const Vec3 x[3] = { v.at(t.a), v.at(t.b), v.at(t.c) };
            if (k >= bite(c.p, c.d, c.r + kSkin, x, c.side, bt)) break;
            took(press(triGrip(v, t, bt[k].s), Grip(), bt[k].n, bt[k].depth, b.friction, h));
        }
    }
    for (const SoftBody::TyreShape& c : b.m_tyreShapes) {
        const SoftTyre& ty = b.tyres[(size_t)c.tyre];
        const Vec3 in = v.at(ty.in), out = v.at(ty.out);
        const Core W = tyreCore(ty, in, out);
        const StaticShape& sh = world.shape(c.shape);
        Vec3 pa, pb, n;
        float dist = 0.0f;
        if (!between(W, W.c, coreOf(sh, b.origin), pa, pb, n, dist)) {
            if (sh.kind != StaticKind::Box && sh.kind != StaticKind::OBox) continue;
            // The wheel's middle is in the wall: out by the nearest face.
            Vec3 on;
            pointVsBox(W.c, sh.c - b.origin, sh.h, sh.kind == StaticKind::OBox ? sh.q : Quat::identity(), on, n, dist);
            const float ax = dot(n, W.d);
            dist -= ty.radius * std::sqrt(std::max(0.0f, 1.0f - ax * ax)) + ty.halfWidth * std::fabs(ax);
            pa = on;
        }
        if (dist >= 0.0f || n.y > 1.0f - kClimb) continue;     // clear, or low enough for the springs
        const bool tread = std::fabs(dot(n, W.d)) < 0.7f;
        took(press(tyreGrip(v, ty, in, out, pa, n), Grip(), n, -dist, b.friction, h, tread ? &W.d : nullptr));
    }
}

} // namespace pm
