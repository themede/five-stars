// =============================================================================
//  Static.cpp - shapes, the bounding box tree over them, and the sphere test.
// =============================================================================
#include "Static.h"
#include <algorithm>
#include <cmath>

namespace pm {

void StaticWorld::clear() {
    m_shapes.clear();
    m_edges.clear();
    m_nodes.clear();
    m_order.clear();
    m_dirty = true;
}

static int pushShape(std::vector<StaticShape>& v, const StaticShape& s) {
    v.push_back(s);
    return (int)v.size() - 1;
}

int StaticWorld::addBox(const Vec3& c, const Vec3& h, uint8_t mat, int user) {
    StaticShape s;
    s.kind = StaticKind::Box; s.c = c; s.h = h; s.material = mat; s.user = user;
    bounds(s);
    m_dirty = true;
    return pushShape(m_shapes, s);
}

int StaticWorld::addOBox(const Vec3& c, const Vec3& h, const Quat& q, uint8_t mat, int user) {
    StaticShape s;
    s.kind = StaticKind::OBox; s.c = c; s.h = h; s.q = normalize(q); s.material = mat; s.user = user;
    bounds(s);
    m_dirty = true;
    return pushShape(m_shapes, s);
}

int StaticWorld::addCapsule(const Vec3& a, const Vec3& b, float r, uint8_t mat, int user) {
    StaticShape s;
    s.kind = StaticKind::Capsule; s.c = a; s.h = b; s.r = r; s.material = mat; s.user = user;
    bounds(s);
    m_dirty = true;
    return pushShape(m_shapes, s);
}

int StaticWorld::addTri(const Vec3& a, const Vec3& b, const Vec3& c, float thickness,
                        uint8_t mat, int user) {
    StaticShape s;
    s.kind = StaticKind::Tri; s.c = a; s.h = b; s.t = c; s.r = thickness;
    s.material = mat; s.user = user;
    bounds(s);
    m_dirty = true;
    return pushShape(m_shapes, s);
}

void StaticWorld::disable(int shape) { m_shapes[(size_t)shape].flags |= 1u; }
void StaticWorld::enable(int shape)  { m_shapes[(size_t)shape].flags = (uint16_t)(m_shapes[(size_t)shape].flags & 0xFFFEu); }

void StaticWorld::moveBox(int shape, const Vec3& c, const Vec3& h) {
    StaticShape& s = m_shapes[(size_t)shape];
    s.c = c; s.h = h;
    bounds(s);
    m_dirty = true;
}

void StaticWorld::bounds(StaticShape& s) const {
    switch (s.kind) {
    case StaticKind::Box:
        s.lo = s.c - s.h; s.hi = s.c + s.h;
        break;
    case StaticKind::OBox: {
        const Vec3 ax = rotate(s.q, Vec3(1, 0, 0)), ay = rotate(s.q, Vec3(0, 1, 0)),
                   az = rotate(s.q, Vec3(0, 0, 1));
        const Vec3 e(std::fabs(ax.x) * s.h.x + std::fabs(ay.x) * s.h.y + std::fabs(az.x) * s.h.z,
                     std::fabs(ax.y) * s.h.x + std::fabs(ay.y) * s.h.y + std::fabs(az.y) * s.h.z,
                     std::fabs(ax.z) * s.h.x + std::fabs(ay.z) * s.h.y + std::fabs(az.z) * s.h.z);
        s.lo = s.c - e; s.hi = s.c + e;
        break;
    }
    case StaticKind::Capsule:
        s.lo = minV(s.c, s.h) - Vec3(s.r); s.hi = maxV(s.c, s.h) + Vec3(s.r);
        break;
    case StaticKind::Tri:
        s.lo = minV(minV(s.c, s.h), s.t) - Vec3(s.r + 0.001f);
        s.hi = maxV(maxV(s.c, s.h), s.t) + Vec3(s.r + 0.001f);
        break;
    }
}

// ------------------------------------------------------------------ tree ----
int StaticWorld::buildNode(int first, int count, int depth) {
    Node n;
    n.lo = Vec3(1e30f); n.hi = Vec3(-1e30f);
    Vec3 clo(1e30f), chi(-1e30f);
    for (int i = 0; i < count; ++i) {
        const StaticShape& s = m_shapes[(size_t)m_order[(size_t)(first + i)]];
        n.lo = minV(n.lo, s.lo); n.hi = maxV(n.hi, s.hi);
        const Vec3 c = (s.lo + s.hi) * 0.5f;
        clo = minV(clo, c); chi = maxV(chi, c);
    }
    const int idx = (int)m_nodes.size();
    m_nodes.push_back(n);
    if (count <= 4 || depth > 40) {
        m_nodes[(size_t)idx].first = first;
        m_nodes[(size_t)idx].count = count;
        return idx;
    }
    // Split at the middle of the longest axis of the centres; median if that
    // leaves one side empty (a row of identical bollards).
    const Vec3 ext = chi - clo;
    const int axis = (ext.x > ext.y && ext.x > ext.z) ? 0 : (ext.y > ext.z ? 1 : 2);
    auto key = [&](int si) {
        const StaticShape& s = m_shapes[(size_t)si];
        const Vec3 c = (s.lo + s.hi) * 0.5f;
        return axis == 0 ? c.x : (axis == 1 ? c.y : c.z);
    };
    const float mid = axis == 0 ? (clo.x + chi.x) * 0.5f
                    : (axis == 1 ? (clo.y + chi.y) * 0.5f : (clo.z + chi.z) * 0.5f);
    int* b = m_order.data() + first;
    int* e = b + count;
    int* m = std::partition(b, e, [&](int si) { return key(si) < mid; });
    int left = (int)(m - b);
    if (left == 0 || left == count) {
        left = count / 2;
        std::nth_element(b, b + left, e, [&](int x, int y) { return key(x) < key(y); });
    }
    const int l = buildNode(first, left, depth + 1);
    const int r = buildNode(first + left, count - left, depth + 1);
    m_nodes[(size_t)idx].left = l;
    m_nodes[(size_t)idx].right = r;
    return idx;
}

void StaticWorld::build() {
    m_nodes.clear();
    m_order.resize(m_shapes.size());
    for (size_t i = 0; i < m_shapes.size(); ++i) {
        bounds(m_shapes[i]);
        m_order[i] = (int)i;
    }
    if (!m_shapes.empty()) buildNode(0, (int)m_shapes.size(), 0);
    m_dirty = false;
}

static inline bool overlap(const Vec3& alo, const Vec3& ahi, const Vec3& blo, const Vec3& bhi) {
    return alo.x <= bhi.x && ahi.x >= blo.x && alo.y <= bhi.y && ahi.y >= blo.y &&
           alo.z <= bhi.z && ahi.z >= blo.z;
}

void StaticWorld::query(const Vec3& lo, const Vec3& hi, std::vector<int>& out) const {
    if (m_nodes.empty()) {
        // Not built yet: a linear pass is still correct, just slow.
        for (size_t i = 0; i < m_shapes.size(); ++i)
            if ((m_shapes[i].flags & 1u) == 0 && overlap(lo, hi, m_shapes[i].lo, m_shapes[i].hi))
                out.push_back((int)i);
        return;
    }
    int stack[96];
    int sp = 0;
    stack[sp++] = 0;
    while (sp > 0) {
        const Node& n = m_nodes[(size_t)stack[--sp]];
        if (!overlap(lo, hi, n.lo, n.hi)) continue;
        if (n.left < 0) {
            for (int i = 0; i < n.count; ++i) {
                const int si = m_order[(size_t)(n.first + i)];
                const StaticShape& s = m_shapes[(size_t)si];
                if ((s.flags & 1u) == 0 && overlap(lo, hi, s.lo, s.hi)) out.push_back(si);
            }
        } else if (sp + 2 <= 96) {
            stack[sp++] = n.left;
            stack[sp++] = n.right;
        }
    }
}

// ----------------------------------------------------------- the tests -----
Vec3 closestOnTriangle(const Vec3& p, const Vec3& a, const Vec3& b, const Vec3& c) {
    const Vec3 ab = b - a, ac = c - a, ap = p - a;
    const float d1 = dot(ab, ap), d2 = dot(ac, ap);
    if (d1 <= 0.0f && d2 <= 0.0f) return a;
    const Vec3 bp = p - b;
    const float d3 = dot(ab, bp), d4 = dot(ac, bp);
    if (d3 >= 0.0f && d4 <= d3) return b;
    const float vc = d1 * d4 - d3 * d2;
    if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f) return a + ab * (d1 / (d1 - d3));
    const Vec3 cp = p - c;
    const float d5 = dot(ab, cp), d6 = dot(ac, cp);
    if (d6 >= 0.0f && d5 <= d6) return c;
    const float vb = d5 * d2 - d1 * d6;
    if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f) return a + ac * (d2 / (d2 - d6));
    const float va = d3 * d6 - d5 * d4;
    if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f)
        return b + (c - b) * ((d4 - d3) / ((d4 - d3) + (d5 - d6)));
    const float den = 1.0f / (va + vb + vc);
    return a + ab * (vb * den) + ac * (vc * den);
}

// A point against an axis aligned box of half size h centred at the origin.
// Inside: the nearest face. Outside: the nearest point.
static void pointVsLocalBox(const Vec3& p, const Vec3& h, Vec3& surf, Vec3& n, float& dist) {
    const Vec3 a(std::fabs(p.x), std::fabs(p.y), std::fabs(p.z));
    if (a.x <= h.x && a.y <= h.y && a.z <= h.z) {
        const float dx = h.x - a.x, dy = h.y - a.y, dz = h.z - a.z;
        surf = p;
        if (dx <= dy && dx <= dz) { n = Vec3(signf(p.x), 0, 0); surf.x = signf(p.x) * h.x; dist = -dx; }
        else if (dy <= dz)        { n = Vec3(0, signf(p.y), 0); surf.y = signf(p.y) * h.y; dist = -dy; }
        else                      { n = Vec3(0, 0, signf(p.z)); surf.z = signf(p.z) * h.z; dist = -dz; }
        return;
    }
    surf = Vec3(clampf(p.x, -h.x, h.x), clampf(p.y, -h.y, h.y), clampf(p.z, -h.z, h.z));
    const Vec3 d = p - surf;
    dist = length(d);
    n = dist > 1.0e-9f ? d / dist : Vec3(0, 1, 0);
}

void pointVsBox(const Vec3& p, const Vec3& c, const Vec3& h, const Quat& q,
                Vec3& surf, Vec3& n, float& dist) {
    pointVsLocalBox(rotate(conjugate(q), p - c), h, surf, n, dist);
    surf = c + rotate(q, surf);
    n = rotate(q, n);
}

bool StaticWorld::sphereVs(int shape, const Vec3& p, float r, float margin, SurfaceHit& out) const {
    const StaticShape& s = m_shapes[(size_t)shape];
    Vec3 surf, n;
    float dist = 0.0f;
    switch (s.kind) {
    case StaticKind::Box:
        pointVsLocalBox(p - s.c, s.h, surf, n, dist);
        surf += s.c;
        break;
    case StaticKind::OBox: {
        const Quat qi = conjugate(s.q);
        pointVsLocalBox(rotate(qi, p - s.c), s.h, surf, n, dist);
        surf = s.c + rotate(s.q, surf);
        n = rotate(s.q, n);
        break;
    }
    case StaticKind::Capsule: {
        const Vec3 on = lerp(s.c, s.h, segmentParam(s.c, s.h, p));
        const Vec3 d = p - on;
        const float l = length(d);
        n = l > 1.0e-9f ? d / l : Vec3(0, 1, 0);
        surf = on + n * s.r;
        dist = l - s.r;
        break;
    }
    case StaticKind::Tri: {
        const Vec3 c = closestOnTriangle(p, s.c, s.h, s.t);
        const Vec3 fn = normalizeSafe(cross(s.h - s.c, s.t - s.c), Vec3(0, 1, 0));
        const Vec3 d = p - c;
        const float side = dot(d, fn);
        if (s.r <= 0.0f) {
            // One sided: behind the face is inside, up to a hand's depth, so
            // a node pushed through a wall panel by one sub step comes back
            // out the way it went in.
            if (side < -0.25f) return false;
            const float l = length(d);
            if (side >= 0.0f) {
                n = l > 1.0e-9f ? d / l : fn;
                dist = l;
            } else {
                n = fn;
                dist = side;
            }
            surf = c;
        } else {
            const float l = length(d);
            n = l > 1.0e-9f ? d / l : fn;
            if (std::fabs(side) < 1.0e-6f) n = fn;
            surf = c + n * s.r;
            dist = l - s.r;
        }
        break;
    }
    }
    const float depth = r - dist;
    if (depth < -margin) return false;
    out.point = surf;
    out.normal = n;
    out.depth = depth;
    out.shape = shape;
    out.material = s.material;
    return true;
}

float StaticWorld::groundAt(float x, float z) const {
    return m_heightFn ? m_heightFn(m_heightUser, x, z) : m_groundY;
}

Vec3 StaticWorld::groundNormal(float x, float z) const {
    if (!m_heightFn) return Vec3(0, 1, 0);
    const float e = 0.25f;
    return heightFieldNormal(groundAt(x - e, z), groundAt(x + e, z),
                             groundAt(x, z - e), groundAt(x, z + e), e);
}

bool StaticWorld::sphereVsGround(const Vec3& p, float r, float margin, SurfaceHit& out) const {
    if (!m_hasGround) return false;
    const float g = groundAt(p.x, p.z);
    if (p.y - r - g > margin) return false;
    const Vec3 n = groundNormal(p.x, p.z);
    // Height difference along the normal: exact on a plane, close enough on
    // anything a car or a person can stand on.
    const float dist = (p.y - g) * n.y;
    out.normal = n;
    out.depth = r - dist;
    out.point = p - n * dist;
    out.shape = -1;
    out.material = m_groundMat;
    return out.depth >= -margin;
}

bool StaticWorld::raycast(const Vec3& from, const Vec3& to, SurfaceHit& out) const {
    // Marched with the sphere test: rays are rare (a foot probe, a round) and
    // this keeps the shape code in one place. Step = 2 cm.
    const Vec3 d = to - from;
    const float len = length(d);
    if (len < 1.0e-6f) return false;
    std::vector<int> cand;
    query(minV(from, to) - Vec3(0.05f), maxV(from, to) + Vec3(0.05f), cand);
    const int steps = std::max(1, (int)std::ceil(len / 0.02f));
    for (int i = 0; i <= steps; ++i) {
        const Vec3 p = from + d * ((float)i / (float)steps);
        SurfaceHit h;
        if (sphereVsGround(p, 0.0f, 0.0f, h) && h.depth >= 0.0f) { out = h; out.point = p; return true; }
        for (int si : cand)
            if (sphereVs(si, p, 0.0f, 0.0f, h) && h.depth >= 0.0f) { out = h; out.point = p; return true; }
    }
    return false;
}

} // namespace pm
