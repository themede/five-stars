// =============================================================================
//  Query.cpp - the tree over the moving bodies, and the three questions.
// =============================================================================
#include "Query.h"
#include "Hull.h"
#include <algorithm>
#include <cmath>

namespace pm {

// ------------------------------------------------------------- the tree ----
void PhysQuery::refresh(const StaticWorld& world, const RigidSet& rigids) {
    m_static = &world;
    m_rigid = &rigids;
    m_items.clear();
    m_nodes.clear();
    const int n = rigids.bodyCount();
    if (m_items.capacity() < (size_t)n) { m_items.reserve((size_t)n * 2); m_nodes.reserve((size_t)n * 2); }
    for (int i = 0; i < n; ++i) {
        const RigidBody& b = rigids.body(i);
        if (!b.alive) continue;
        Item it;
        rigidBounds(b, it.lo, it.hi);
        // As far as float rounding of a pose and a ray between them may be out.
        const float hair = 1.0e-4f + 2.0e-7f * (std::fabs(b.x.x) + std::fabs(b.x.y) + std::fabs(b.x.z));
        it.lo -= Vec3(hair);
        it.hi += Vec3(hair);
        it.body = i;
        m_items.push_back(it);
    }
    if (!m_items.empty()) build(0, (int)m_items.size());
}

int PhysQuery::build(int first, int count) {
    const int me = (int)m_nodes.size();
    m_nodes.emplace_back();
    Vec3 lo(1e30f), hi(-1e30f), clo(1e30f), chi(-1e30f);
    for (int i = first; i < first + count; ++i) {
        const Item& it = m_items[(size_t)i];
        const Vec3 c = it.lo + it.hi;
        lo = minV(lo, it.lo); hi = maxV(hi, it.hi);
        clo = minV(clo, c); chi = maxV(chi, c);
    }
    int left = -1, right = -1;
    if (count > 4) {
        const Vec3 e = chi - clo;
        const int ax = e.x >= e.y && e.x >= e.z ? 0 : (e.y >= e.z ? 1 : 2);
        auto key = [ax](const Item& it) { return ax == 0 ? it.lo.x + it.hi.x : (ax == 1 ? it.lo.y + it.hi.y : it.lo.z + it.hi.z); };
        const int half = count / 2;
        std::nth_element(m_items.begin() + first, m_items.begin() + first + half, m_items.begin() + first + count,
                         [&](const Item& p, const Item& q) { return key(p) < key(q); });
        left = build(first, half);
        right = build(first + half, count - half);
    }
    Node& n = m_nodes[(size_t)me];
    n.lo = lo; n.hi = hi;
    n.left = left; n.right = right;
    n.first = first; n.count = count;
    return me;
}

// Every body whose bounds, grown by `half`, the way meets before `upto`.
template <class F> void PhysQuery::bodiesAlong(const Vec3& from, const Vec3& way, const Vec3& half, float& upto, F f) const {
    if (m_nodes.empty()) return;
    const Vec3 inv(way.x != 0.0f ? 1.0f / way.x : 1.0e30f, way.y != 0.0f ? 1.0f / way.y : 1.0e30f, way.z != 0.0f ? 1.0f / way.z : 1.0e30f);
    const Vec3 a = from - half, b = from + half;
    auto enter = [&](const Vec3& lo, const Vec3& hi) {
        const float x0 = (lo.x - b.x) * inv.x, x1 = (hi.x - a.x) * inv.x;
        const float y0 = (lo.y - b.y) * inv.y, y1 = (hi.y - a.y) * inv.y;
        const float z0 = (lo.z - b.z) * inv.z, z1 = (hi.z - a.z) * inv.z;
        const float in = std::max(std::max(std::min(x0, x1), std::min(y0, y1)), std::min(z0, z1));
        const float out = std::min(std::min(std::max(x0, x1), std::max(y0, y1)), std::max(z0, z1));
        return in <= out && out >= 0.0f ? std::max(in, 0.0f) : 2.0f;
    };
    struct Wait { int node; float at; } stack[64];  // halved every time: 2^30 bodies go in 30
    int sp = 0;
    stack[sp++] = { 0, enter(m_nodes[0].lo, m_nodes[0].hi) };
    while (sp > 0) {
        const Wait w = stack[--sp];
        if (w.at > upto) continue;
        const Node& n = m_nodes[(size_t)w.node];
        if (n.left < 0) {
            for (int i = n.first; i < n.first + n.count; ++i) {
                const Item& it = m_items[(size_t)i];
                if (enter(it.lo, it.hi) <= upto) f(it.body);
            }
            continue;
        }
        Wait l = { n.left, enter(m_nodes[(size_t)n.left].lo, m_nodes[(size_t)n.left].hi) };
        Wait r = { n.right, enter(m_nodes[(size_t)n.right].lo, m_nodes[(size_t)n.right].hi) };
        if (l.at < r.at) std::swap(l, r);           // the nearer on top
        if (l.at <= upto) stack[sp++] = l;
        if (r.at <= upto) stack[sp++] = r;
    }
}

static bool wanted(const RigidBody& b, int i, const QueryFilter& f) {
    return b.alive && (b.layer & f.layers) && i != f.ignoreBody && (f.ignoreGroup < 0 || b.group != f.ignoreGroup);
}

// ------------------------------------------------------- lines and sweeps ----
// Everything about `from`, so a kilometre out costs no precision.
struct PhysQuery::Ask {
    const ConvexShape* s;                           // null: a line
    Vec3 from, way, mid, half;                      // the shape's bounds about `from`
    const QueryFilter* f;
    QueryHit* hits;
    int   max, n = 0;
    float upto = 1.0f;
    const StaticWorld* w;

    bool meets(const ConvexShape& B, QueryHit& h) const {
        if (!s) {
            if (!castRay(B, Vec3(), way, h.t, h.normal, h.inside) || h.t > upto) return false;
            h.point = way * h.t;
            return true;
        }
        // (no farther than what is known already: most of them end at once)
        if (!pm::sweep(*s, B, way * upto, h.t, h.normal, h.point)) return false;
        h.t *= upto;
        if (h.t <= 0.0f) {
            Vec3 pa, pb, dir;
            h.inside = distanceBetween(*s, B, pa, pb, dir) <= 0.0f;
        }
        return true;
    }
    // Kept in order, the farthest dropped when there is no room.
    void keep(QueryHit h) {
        h.point += from;
        if (n == max && h.t >= hits[n - 1].t) return;
        int i = n < max ? n++ : n - 1;
        for (; i > 0 && hits[i - 1].t > h.t; --i) hits[i] = hits[i - 1];
        hits[i] = h;
        if (n == max) upto = hits[n - 1].t;
    }
};

int PhysQuery::cast(Ask& a) const {
    if (!m_static || a.max <= 0) return 0;
    a.w = m_static;
    if (a.f->ground) {
        Vec3 pts[Hull::kMaxVerts];
        float rad[Hull::kMaxVerts] = {};
        int n = 1;
        if (a.s && a.s->kind == ConvexShape::Round) {
            // (its middle too: the ends of a long one may both be off a hump)
            pts[0] = a.s->a0; pts[1] = a.s->a1; pts[2] = (a.s->a0 + a.s->a1) * 0.5f;
            rad[0] = rad[1] = rad[2] = a.s->r;
            n = dot(a.s->a1 - a.s->a0, a.s->a1 - a.s->a0) > 0.0f ? 3 : 1;
        } else if (a.s && a.s->kind == ConvexShape::Box) {
            const BoxPose& b = a.s->box;
            for (n = 0; n < 8; ++n)
                pts[n] = b.c + b.ax[0] * ((n & 1) ? b.h[0] : -b.h[0]) + b.ax[1] * ((n & 2) ? b.h[1] : -b.h[1]) + b.ax[2] * ((n & 4) ? b.h[2] : -b.h[2]);
        } else if (a.s && a.s->kind == ConvexShape::Hull) {
            const HullPose& p = a.s->hull;
            n = (int)p.h->verts.size();
            for (int i = 0; i < n; ++i) { const Vec3& v = p.h->verts[(size_t)i]; pts[i] = p.c + p.ax[0] * v.x + p.ax[1] * v.y + p.ax[2] * v.z; }
        }
        SurfaceHit g;
        float t = a.upto;
        if (m_static->castGround(a.from, a.way, pts, rad, n, t, g)) {
            QueryHit h;
            h.t = t;
            h.point = g.point;
            h.inside = g.depth > 0.0f;
            h.normal = h.inside && !a.s ? normalizeSafe(-a.way, Vec3(0, 1, 0)) : g.normal;
            h.shape = -1;
            h.material = g.material;
            a.keep(h);
        }
    }
    if (a.f->statics)
        m_static->along(a.from + a.mid, a.way, a.half, a.upto, [](void* user, int shape, float& upto) {
            Ask& q = *(Ask*)user;
            ConvexShape B;
            q.w->shapeAt(shape, q.from, B);
            QueryHit h;
            if (q.meets(B, h)) {
                h.shape = shape;
                h.material = q.w->shape(shape).material;
                q.keep(h);
            }
            upto = q.upto;
        }, &a);
    if (a.f->bodies)
        bodiesAlong(a.from + a.mid, a.way, a.half, a.upto, [&](int i) {
            const RigidBody& b = m_rigid->body(i);
            if (!wanted(b, i, *a.f)) return;
            QueryHit best;
            best.t = 2.0f;
            ConvexShape B;
            for (int k = 0; k < rigidShapeCount(b); ++k) {
                rigidShapeAt(b, k, a.from, B);
                QueryHit h;
                if (!a.meets(B, h) || h.t >= best.t) continue;
                best = h;
                best.body = i;
                best.piece = rigidShapePiece(b, k);
                best.material = rigidShapeMaterial(b, k);
            }
            if (best.body >= 0) a.keep(best);
        });
    return a.n;
}

int PhysQuery::rayAll(const Vec3& from, const Vec3& to, const QueryFilter& f, QueryHit* hits, int max) const {
    Ask a;
    a.s = nullptr;
    a.from = from; a.way = to - from;
    a.f = &f;
    a.hits = hits; a.max = max;
    return cast(a);
}

bool PhysQuery::ray(const Vec3& from, const Vec3& to, const QueryFilter& f, QueryHit& hit) const {
    return rayAll(from, to, f, &hit, 1) > 0;
}

bool PhysQuery::sweep(const ConvexShape& s, const Vec3& at, const Vec3& way, const QueryFilter& f, QueryHit& hit) const {
    Ask a;
    a.s = &s;
    a.from = at; a.way = way;
    Vec3 lo, hi;
    s.bounds(lo, hi);
    a.mid = (lo + hi) * 0.5f; a.half = (hi - lo) * 0.5f;
    a.f = &f;
    a.hits = &hit; a.max = 1;
    return cast(a) > 0;
}

// --------------------------------------------------------------- volumes ----
// Do they overlap, and by how much at the deepest.
static bool into(const ConvexShape& A, const ConvexShape& B, QueryHit& h) {
    Vec3 n[4], pa[4], pb[4];
    // What has come through a one-sided triangle is pushed out of it from up
    // to a hand behind; that is not to be in it.
    if (B.kind == ConvexShape::Tri && distanceBetween(A, B, pa[0], pb[0], n[0]) > 0.0f) return false;
    const int k = collide(A, B, 0.0f, n, pa, pb);
    h.depth = -1.0f;
    for (int i = 0; i < k; ++i) {
        const float d = dot(n[i], pb[i] - pa[i]);
        if (d > h.depth) { h.depth = d; h.normal = n[i]; h.point = pb[i]; }
    }
    if (h.depth >= 0.0f) return true;
    // The middle of a big volume may be behind a one-sided triangle that is in
    // it all the same.
    if (B.kind != ConvexShape::Tri) return false;
    h.depth = 0.0f;
    h.normal = normalizeSafe(cross(B.t[1] - B.t[0], B.t[2] - B.t[0]), Vec3(0, 1, 0));
    h.point = closestOnTriangle(A.centre(), B.t[0], B.t[1], B.t[2]);
    return true;
}

int PhysQuery::overlap(const ConvexShape& s, const Vec3& at, const QueryFilter& f, QueryHit* hits, int max) const {
    if (!m_static || max <= 0) return 0;
    Vec3 lo, hi;
    s.bounds(lo, hi);
    const Vec3 mid = at + (lo + hi) * 0.5f, half = (hi - lo) * 0.5f;
    struct Look { const StaticWorld* w; const ConvexShape* s; Vec3 at; QueryHit* hits; int n, max; } l = { m_static, &s, at, hits, 0, max };
    float upto = 1.0f;
    if (f.bodies)
        bodiesAlong(mid, Vec3(), half, upto, [&](int i) {
            const RigidBody& b = m_rigid->body(i);
            if (l.n == max || !wanted(b, i, f)) return;
            QueryHit best;
            best.depth = -1.0f;
            ConvexShape B;
            for (int k = 0; k < rigidShapeCount(b); ++k) {
                rigidShapeAt(b, k, at, B);
                QueryHit h;
                if (!into(s, B, h) || h.depth <= best.depth) continue;
                best = h;
                best.body = i;
                best.piece = rigidShapePiece(b, k);
                best.material = rigidShapeMaterial(b, k);
            }
            if (best.body < 0) return;
            best.t = 0.0f;
            best.point += at;
            hits[l.n++] = best;
        });
    if (f.ground && l.n < max) {
        QueryFilter only;
        only.bodies = only.statics = false;
        // Straight down by nothing: a sweep that begins in the ground says so.
        if (sweep(s, at, Vec3(0, -1.0e-3f, 0), only, hits[l.n]) && hits[l.n].inside) {
            hits[l.n].t = 0.0f;
            hits[l.n].depth = std::max(0.0f, m_static->groundAt(hits[l.n].point.x, hits[l.n].point.z) - hits[l.n].point.y);
            ++l.n;
        }
    }
    if (f.statics)
        m_static->along(mid, Vec3(), half, upto, [](void* user, int shape, float& near) {
            Look& q = *(Look*)user;
            if (q.n == q.max) { near = -1.0f; return; }
            ConvexShape B;
            q.w->shapeAt(shape, q.at, B);
            QueryHit h;
            if (!into(*q.s, B, h)) return;
            h.t = 0.0f;
            h.point += q.at;
            h.shape = shape;
            h.material = q.w->shape(shape).material;
            q.hits[q.n++] = h;
        }, &l);
    return l.n;
}

ConvexShape PhysQuery::ball(float r) {
    ConvexShape s;
    s.r = r;
    return s;
}
ConvexShape PhysQuery::capsule(const Vec3& a, const Vec3& b, float r) {
    ConvexShape s;
    s.a0 = a; s.a1 = b; s.r = r;
    return s;
}
ConvexShape PhysQuery::box(const Vec3& half, const Quat& q) {
    ConvexShape s;
    s.kind = ConvexShape::Box;
    s.box = boxPose(Vec3(), q, half);
    return s;
}

} // namespace pm
