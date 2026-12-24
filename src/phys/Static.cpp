// =============================================================================
//  Static.cpp - shapes, the cells and their trees, and the sphere test.
// =============================================================================
#include "Static.h"
#include "Collide.h"
#include <algorithm>
#include <climits>
#include <cmath>

namespace pm {

void StaticWorld::clear() {
    m_shapes.clear();
    m_cellOfShape.clear();
    m_free.clear();
    m_edges.clear();
    m_cellOfEdge.clear();
    m_cells.clear();
    m_cellIndex.clear();
    m_reach = 0.0f;
}

// ------------------------------------------------------------- cells ----
void StaticWorld::cellOf(const Vec3& p, int& ix, int& iz) const {
    ix = (int)std::floor(p.x / cellSize);
    iz = (int)std::floor(p.z / cellSize);
}

static inline int64_t cellKey(int ix, int iz) {
    return ((int64_t)ix << 32) ^ (int64_t)(uint32_t)iz;
}

int StaticWorld::cellAt(int ix, int iz, bool make) {
    if (m_cells.empty()) { m_cells.push_back(Cell()); m_cells[0].ix = m_cells[0].iz = INT32_MIN; }
    const auto it = m_cellIndex.find(cellKey(ix, iz));
    if (it != m_cellIndex.end()) return it->second;
    if (!make) return -1;
    Cell c;
    c.ix = ix;
    c.iz = iz;
    m_cells.push_back(c);
    const int idx = (int)m_cells.size() - 1;
    m_cellIndex[cellKey(ix, iz)] = idx;
    return idx;
}

// A shape goes in the cell of its centre, or in the big cell if it is wider
// than a cell (a sea wall, a long fence): the query then never has to look
// further than one cell's width around itself.
int StaticWorld::cellFor(const Vec3& lo, const Vec3& hi) {
    if (m_cells.empty()) cellAt(0, 0, false);
    if (hi.x - lo.x > cellSize || hi.z - lo.z > cellSize) return 0;
    int ix, iz;
    cellOf((lo + hi) * 0.5f, ix, iz);
    return cellAt(ix, iz, true);
}

int StaticWorld::push(const StaticShape& s0) {
    StaticShape s = s0;
    bounds(s);
    int idx;
    if (!m_free.empty()) {
        idx = m_free.back();
        m_free.pop_back();
        m_shapes[(size_t)idx] = s;
    } else {
        idx = (int)m_shapes.size();
        m_shapes.push_back(s);
        m_cellOfShape.push_back(-1);
    }
    const int ci = cellFor(s.lo, s.hi);
    m_cellOfShape[(size_t)idx] = ci;
    m_cells[(size_t)ci].shapes.push_back(idx);
    m_cells[(size_t)ci].dirty = true;
    return idx;
}

int StaticWorld::addBox(const Vec3& c, const Vec3& h, uint8_t mat, int user) {
    StaticShape s;
    s.kind = StaticKind::Box; s.c = c; s.h = h; s.material = mat; s.user = user;
    return push(s);
}

int StaticWorld::addOBox(const Vec3& c, const Vec3& h, const Quat& q, uint8_t mat, int user) {
    StaticShape s;
    s.kind = StaticKind::OBox; s.c = c; s.h = h; s.q = normalize(q); s.material = mat; s.user = user;
    return push(s);
}

int StaticWorld::addCapsule(const Vec3& a, const Vec3& b, float r, uint8_t mat, int user) {
    StaticShape s;
    s.kind = StaticKind::Capsule; s.c = a; s.h = b; s.r = r; s.material = mat; s.user = user;
    return push(s);
}

int StaticWorld::addTri(const Vec3& a, const Vec3& b, const Vec3& c, float thickness,
                        uint8_t mat, int user) {
    StaticShape s;
    s.kind = StaticKind::Tri; s.c = a; s.h = b; s.t = c; s.r = thickness;
    s.material = mat; s.user = user;
    return push(s);
}

int StaticWorld::addEdge(const StaticEdge& e) {
    const int idx = (int)m_edges.size();
    m_edges.push_back(e);
    const int ci = cellFor(minV(e.a, e.b), maxV(e.a, e.b));
    m_cellOfEdge.push_back(ci);
    m_cells[(size_t)ci].edges.push_back(idx);
    m_cells[(size_t)ci].dirty = true;
    return idx;
}

void StaticWorld::disable(int shape) { m_shapes[(size_t)shape].flags |= 1u; }
void StaticWorld::enable(int shape)  { m_shapes[(size_t)shape].flags = (uint16_t)(m_shapes[(size_t)shape].flags & 0xFFFEu); }

void StaticWorld::moveBox(int shape, const Vec3& c, const Vec3& h) {
    StaticShape& s = m_shapes[(size_t)shape];
    s.c = c; s.h = h;
    bounds(s);
    const int from = m_cellOfShape[(size_t)shape];
    const int to = cellFor(s.lo, s.hi);
    m_cells[(size_t)from].dirty = true;
    if (to != from) {
        std::vector<int>& v = m_cells[(size_t)from].shapes;
        v.erase(std::remove(v.begin(), v.end(), shape), v.end());
        m_cells[(size_t)to].shapes.push_back(shape);
        m_cells[(size_t)to].dirty = true;
        m_cellOfShape[(size_t)shape] = to;
    }
}

void StaticWorld::removeCell(int ix, int iz) {
    const int ci = cellAt(ix, iz, false);
    if (ci <= 0) return;
    Cell& c = m_cells[(size_t)ci];
    for (int si : c.shapes) {
        m_shapes[(size_t)si].flags |= 1u;
        m_cellOfShape[(size_t)si] = -1;
        m_free.push_back(si);
    }
    for (int ei : c.edges) m_edges[(size_t)ei].alive = false;
    c.shapes.clear();
    c.edges.clear();
    c.dirty = true;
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
static inline bool overlap(const Vec3& alo, const Vec3& ahi, const Vec3& blo, const Vec3& bhi) {
    return alo.x <= bhi.x && ahi.x >= blo.x && alo.y <= bhi.y && ahi.y >= blo.y &&
           alo.z <= bhi.z && ahi.z >= blo.z;
}

int StaticWorld::buildNode(Cell& cell, int first, int count, int depth) {
    Node n;
    n.lo = Vec3(1e30f); n.hi = Vec3(-1e30f);
    Vec3 clo(1e30f), chi(-1e30f);
    for (int i = 0; i < count; ++i) {
        const StaticShape& s = m_shapes[(size_t)cell.order[(size_t)(first + i)]];
        n.lo = minV(n.lo, s.lo); n.hi = maxV(n.hi, s.hi);
        const Vec3 c = (s.lo + s.hi) * 0.5f;
        clo = minV(clo, c); chi = maxV(chi, c);
    }
    const int idx = (int)cell.nodes.size();
    cell.nodes.push_back(n);
    if (count <= 4 || depth > 40) {
        cell.nodes[(size_t)idx].first = first;
        cell.nodes[(size_t)idx].count = count;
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
    int* b = cell.order.data() + first;
    int* e = b + count;
    int* m = std::partition(b, e, [&](int si) { return key(si) < mid; });
    int left = (int)(m - b);
    if (left == 0 || left == count) {
        left = count / 2;
        std::nth_element(b, b + left, e, [&](int x, int y) { return key(x) < key(y); });
    }
    const int l = buildNode(cell, first, left, depth + 1);
    const int r = buildNode(cell, first + left, count - left, depth + 1);
    cell.nodes[(size_t)idx].left = l;
    cell.nodes[(size_t)idx].right = r;
    return idx;
}

void StaticWorld::buildCell(Cell& c) {
    c.nodes.clear();
    c.order = c.shapes;
    c.lo = Vec3(1e30f);
    c.hi = Vec3(-1e30f);
    for (int si : c.shapes) {
        bounds(m_shapes[(size_t)si]);
        c.lo = minV(c.lo, m_shapes[(size_t)si].lo);
        c.hi = maxV(c.hi, m_shapes[(size_t)si].hi);
    }
    for (int ei : c.edges) {
        c.lo = minV(c.lo, minV(m_edges[(size_t)ei].a, m_edges[(size_t)ei].b));
        c.hi = maxV(c.hi, maxV(m_edges[(size_t)ei].a, m_edges[(size_t)ei].b));
    }
    if (!c.order.empty()) buildNode(c, 0, (int)c.order.size(), 0);
    c.dirty = false;
}

// Which sides of the triangles in these freshly built cells are seams: another
// triangle has the same side and the surface goes on over it, flat, rising, or
// bending away by less than a slab's worth (25 degrees). Nothing can bump into
// such a side, and without knowing it a crate slid over a floor of triangles
// trips on every one. A corner as sharp as a stair's stays a corner. Sides are
// matched by their ends being the same floats, which is what a mesh gives; a
// long side against two short ones is not found.
void StaticWorld::findSeams(const std::vector<size_t>& fresh) {
    struct Side { Vec3 a, b; int tri; int k; bool isNew; };
    auto less = [](const Vec3& p, const Vec3& q) {
        return p.x != q.x ? p.x < q.x : (p.y != q.y ? p.y < q.y : p.z < q.z);
    };
    std::vector<Side> sides;
    auto take = [&](const Cell& c, bool isNew) {
        for (int si : c.shapes) {
            StaticShape& s = m_shapes[(size_t)si];
            if (s.kind != StaticKind::Tri) continue;
            if (isNew) s.flags &= 0xFFF1u;
            const Vec3 v[3] = { s.c, s.h, s.t };
            for (int k = 0; k < 3; ++k) {
                const Vec3 &p = v[k], &q = v[(k + 1) % 3];
                sides.push_back(less(p, q) ? Side{ p, q, si, k, isNew } : Side{ q, p, si, k, isNew });
            }
        }
    };
    for (size_t i : fresh) take(m_cells[i], true);
    if (sides.empty()) return;
    // A mesh does not end at the edge of a cell: the ones that reach in.
    for (size_t i = 0; i < m_cells.size(); ++i) {
        if (std::find(fresh.begin(), fresh.end(), i) != fresh.end()) continue;
        for (size_t j : fresh)
            if (overlap(m_cells[i].lo, m_cells[i].hi, m_cells[j].lo, m_cells[j].hi)) { take(m_cells[i], false); break; }
    }
    std::sort(sides.begin(), sides.end(), [&](const Side& p, const Side& q) {
        if (less(p.a, q.a) || less(q.a, p.a)) return less(p.a, q.a);
        return less(p.b, q.b);
    });
    for (size_t i = 0; i < sides.size();) {
        size_t e = i + 1;
        while (e < sides.size() && !less(sides[i].a, sides[e].a) && !less(sides[i].b, sides[e].b)) ++e;
        for (size_t p = i; p < e; ++p)
            for (size_t q = i; q < e; ++q) {
                if (sides[p].tri == sides[q].tri) continue;
                StaticShape& s = m_shapes[(size_t)sides[p].tri];
                const StaticShape& o = m_shapes[(size_t)sides[q].tri];
                const Vec3 v[3] = { s.c, s.h, s.t }, w[3] = { o.c, o.h, o.t };
                const Vec3 n = normalizeSafe(cross(v[1] - v[0], v[2] - v[0]), Vec3());
                const Vec3 m = normalizeSafe(cross(w[1] - w[0], w[2] - w[0]), Vec3());
                const float rise = dot(n, w[(sides[q].k + 2) % 3] - v[sides[p].k]);     // of its third corner
                const float same = dot(n, m);
                bool seam;
                if (s.r > 0.0f) seam = std::fabs(same) > 0.9f;
                else {
                    const Vec3 d = v[sides[p].k] - w[(sides[q].k + 1) % 3];     // wound the same way: they run opposite ways
                    seam = dot(d, d) == 0.0f && (same > 0.9f || rise > 0.0f);
                }
                if (seam) s.flags |= (uint16_t)(2u << sides[p].k);
            }
        i = e;
    }
}

void StaticWorld::build() {
    if (m_cells.empty()) cellAt(0, 0, false);
    m_lastBuilt = 0;
    std::vector<size_t> fresh;
    for (size_t i = 0; i < m_cells.size(); ++i)
        if (m_cells[i].dirty) { buildCell(m_cells[i]); fresh.push_back(i); ++m_lastBuilt; }
    findSeams(fresh);
    // How far anything sticks out of its cell's square, over all cells: a
    // query looks that much further round itself.
    m_reach = 0.0f;
    for (size_t i = 1; i < m_cells.size(); ++i) {
        const Cell& c = m_cells[i];
        if (c.shapes.empty() && c.edges.empty()) continue;
        const float x0 = (float)c.ix * cellSize, z0 = (float)c.iz * cellSize;
        m_reach = std::max(m_reach, std::max(std::max(x0 - c.lo.x, c.hi.x - (x0 + cellSize)),
                                             std::max(z0 - c.lo.z, c.hi.z - (z0 + cellSize))));
    }
}

// The big cell, then every cell whose square (grown by m_reach) the box
// touches; a box spanning more cells than exist walks them all instead.
template <class F> void StaticWorld::forCells(const Vec3& lo, const Vec3& hi, F f) const {
    if (m_cells.empty()) return;
    if (overlap(lo, hi, m_cells[0].lo, m_cells[0].hi)) f(m_cells[0]);
    const int x0 = (int)std::floor((lo.x - m_reach) / cellSize), x1 = (int)std::floor((hi.x + m_reach) / cellSize);
    const int z0 = (int)std::floor((lo.z - m_reach) / cellSize), z1 = (int)std::floor((hi.z + m_reach) / cellSize);
    if ((int64_t)(x1 - x0 + 1) * (int64_t)(z1 - z0 + 1) >= (int64_t)m_cells.size()) {
        for (size_t i = 1; i < m_cells.size(); ++i)
            if (overlap(lo, hi, m_cells[i].lo, m_cells[i].hi)) f(m_cells[i]);
        return;
    }
    for (int ix = x0; ix <= x1; ++ix)
        for (int iz = z0; iz <= z1; ++iz) {
            const auto it = m_cellIndex.find(cellKey(ix, iz));
            if (it == m_cellIndex.end()) continue;
            const Cell& c = m_cells[(size_t)it->second];
            if (overlap(lo, hi, c.lo, c.hi)) f(c);
        }
}

void StaticWorld::query(const Vec3& lo, const Vec3& hi, std::vector<int>& out) const {
    forCells(lo, hi, [&](const Cell& c) {
        if (c.dirty) {
            // Not built yet: a linear pass is still correct, just slow.
            for (int si : c.shapes) {
                const StaticShape& s = m_shapes[(size_t)si];
                if ((s.flags & 1u) == 0 && overlap(lo, hi, s.lo, s.hi)) out.push_back(si);
            }
            return;
        }
        if (c.nodes.empty()) return;
        int stack[96];
        int sp = 0;
        stack[sp++] = 0;
        while (sp > 0) {
            const Node& n = c.nodes[(size_t)stack[--sp]];
            if (!overlap(lo, hi, n.lo, n.hi)) continue;
            if (n.left < 0) {
                for (int i = 0; i < n.count; ++i) {
                    const int si = c.order[(size_t)(n.first + i)];
                    const StaticShape& s = m_shapes[(size_t)si];
                    if ((s.flags & 1u) == 0 && overlap(lo, hi, s.lo, s.hi)) out.push_back(si);
                }
            } else if (sp + 2 <= 96) {
                stack[sp++] = n.left;
                stack[sp++] = n.right;
            }
        }
    });
}

void StaticWorld::queryEdges(const Vec3& lo, const Vec3& hi, std::vector<int>& out) const {
    forCells(lo, hi, [&](const Cell& c) {
        for (int ei : c.edges) {
            const StaticEdge& e = m_edges[(size_t)ei];
            if (e.alive && overlap(lo, hi, minV(e.a, e.b), maxV(e.a, e.b))) out.push_back(ei);
        }
    });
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
    return sphereVsAt(Vec3(), shape, p, r, margin, out);
}

bool StaticWorld::sphereVsAt(const Vec3& origin, int shape, const Vec3& p, float r, float margin, SurfaceHit& out) const {
    // Moved to the origin: corners and ends are points, half extents are not.
    StaticShape s = m_shapes[(size_t)shape];
    if (origin.x != 0.0f || origin.y != 0.0f || origin.z != 0.0f) {
        s.c = s.c - origin;
        if (s.kind == StaticKind::Capsule || s.kind == StaticKind::Tri) s.h = s.h - origin;
        if (s.kind == StaticKind::Tri) s.t = s.t - origin;
    }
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

void StaticWorld::shapeAt(int i, const Vec3& o, ConvexShape& out) const {
    const StaticShape& s = m_shapes[(size_t)i];
    switch (s.kind) {
    case StaticKind::Box:
        out.kind = ConvexShape::Box;
        out.box.c = s.c - o;
        out.box.ax[0] = Vec3(1, 0, 0); out.box.ax[1] = Vec3(0, 1, 0); out.box.ax[2] = Vec3(0, 0, 1);
        out.box.h[0] = s.h.x; out.box.h[1] = s.h.y; out.box.h[2] = s.h.z;
        break;
    case StaticKind::OBox:
        out.kind = ConvexShape::Box;
        out.box = boxPose(s.c - o, s.q, s.h);
        break;
    case StaticKind::Capsule:
        out.kind = ConvexShape::Round;
        out.a0 = s.c - o; out.a1 = s.h - o; out.r = s.r;
        break;
    case StaticKind::Tri:
        out.kind = ConvexShape::Tri;
        out.t[0] = s.c - o; out.t[1] = s.h - o; out.t[2] = s.t - o; out.r = s.r;
        out.inner = (unsigned)(s.flags >> 1) & 7u;
        break;
    }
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
    return sphereVsGroundAt(Vec3(), p, r, margin, out);
}

bool StaticWorld::sphereVsGroundAt(const Vec3& origin, const Vec3& p, float r, float margin, SurfaceHit& out) const {
    if (!m_hasGround) return false;
    // Where on the map is looked up at the sum (the height field does not
    // care about a tenth of a millimetre); the height is taken off the
    // origin first and the small part added after.
    const float wx = origin.x + p.x, wz = origin.z + p.z;
    const float g = groundAt(wx, wz) - origin.y;
    if (p.y - r - g > margin) return false;
    const Vec3 n = groundNormal(wx, wz);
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

void StaticWorld::along(const Vec3& from, const Vec3& way, const Vec3& half, float& upto, Seen seen, void* user) const {
    const Vec3 inv(way.x != 0.0f ? 1.0f / way.x : 1.0e30f, way.y != 0.0f ? 1.0f / way.y : 1.0e30f, way.z != 0.0f ? 1.0f / way.z : 1.0e30f);
    // Where on the way it comes into a box, or more than 1. (Grown by a hair,
    // for the rounding of the bounds.)
    const float hair = 1.0e-4f + 2.0e-7f * (std::fabs(from.x) + std::fabs(from.y) + std::fabs(from.z));
    const Vec3 a = from - half - Vec3(hair), b = from + half + Vec3(hair);
    auto enter = [&](const Vec3& lo, const Vec3& hi) {
        const float x0 = (lo.x - b.x) * inv.x, x1 = (hi.x - a.x) * inv.x;
        const float y0 = (lo.y - b.y) * inv.y, y1 = (hi.y - a.y) * inv.y;
        const float z0 = (lo.z - b.z) * inv.z, z1 = (hi.z - a.z) * inv.z;
        const float in = std::max(std::max(std::min(x0, x1), std::min(y0, y1)), std::min(z0, z1));
        const float out = std::min(std::min(std::max(x0, x1), std::max(y0, y1)), std::max(z0, z1));
        return in <= out && out >= 0.0f ? std::max(in, 0.0f) : 2.0f;
    };
    auto look = [&](const Cell& c) {
        if (c.dirty || c.nodes.empty()) {           // not built yet: all of them
            for (int si : c.shapes) {
                const StaticShape& s = m_shapes[(size_t)si];
                if ((s.flags & 1u) == 0 && enter(s.lo, s.hi) <= upto) seen(user, si, upto);
            }
            return;
        }
        struct Wait { int node; float at; } stack[96];
        int sp = 0;
        stack[sp++] = { 0, enter(c.nodes[0].lo, c.nodes[0].hi) };
        while (sp > 0) {
            const Wait w = stack[--sp];
            if (w.at > upto) continue;
            const Node& n = c.nodes[(size_t)w.node];
            if (n.left < 0) {
                for (int i = 0; i < n.count; ++i) {
                    const int si = c.order[(size_t)(n.first + i)];
                    const StaticShape& s = m_shapes[(size_t)si];
                    if ((s.flags & 1u) == 0 && enter(s.lo, s.hi) <= upto) seen(user, si, upto);
                }
            } else if (sp + 2 <= 96) {
                Wait l = { n.left, enter(c.nodes[(size_t)n.left].lo, c.nodes[(size_t)n.left].hi) };
                Wait r = { n.right, enter(c.nodes[(size_t)n.right].lo, c.nodes[(size_t)n.right].hi) };
                if (l.at < r.at) std::swap(l, r);   // the nearer on top
                if (l.at <= upto) stack[sp++] = l;
                if (r.at <= upto) stack[sp++] = r;
            }
        }
    };
    if (m_cells.empty()) return;
    if (enter(m_cells[0].lo, m_cells[0].hi) <= upto) look(m_cells[0]);
    const Vec3 to = from + way * upto;
    const float rx = m_reach + half.x + hair, rz = m_reach + half.z + hair;
    const int x0 = (int)std::floor((std::min(from.x, to.x) - rx) / cellSize), x1 = (int)std::floor((std::max(from.x, to.x) + rx) / cellSize);
    const int z0 = (int)std::floor((std::min(from.z, to.z) - rz) / cellSize), z1 = (int)std::floor((std::max(from.z, to.z) + rz) / cellSize);
    if ((int64_t)(x1 - x0 + 1) * (int64_t)(z1 - z0 + 1) >= (int64_t)m_cells.size()) {
        for (size_t i = 1; i < m_cells.size(); ++i)
            if (enter(m_cells[i].lo, m_cells[i].hi) <= upto) look(m_cells[i]);
        return;
    }
    // Strip by strip of the map, nearest first, and of a strip only the cells
    // the way is over while it crosses it.
    const int step = way.x < 0.0f ? -1 : 1;
    for (int ix = step > 0 ? x0 : x1; ix >= x0 && ix <= x1; ix += step) {
        float s0 = ((float)ix * cellSize - rx - from.x) * inv.x, s1 = ((float)(ix + 1) * cellSize + rx - from.x) * inv.x;
        if (s0 > s1) std::swap(s0, s1);
        s0 = std::max(s0, 0.0f); s1 = std::min(s1, upto);
        if (s0 > s1) continue;
        const float za = from.z + way.z * s0, zb = from.z + way.z * s1;
        const int k0 = (int)std::floor((std::min(za, zb) - rz) / cellSize), k1 = (int)std::floor((std::max(za, zb) + rz) / cellSize);
        for (int iz = k0; iz <= k1; ++iz) {
            const auto it = m_cellIndex.find(cellKey(ix, iz));
            if (it == m_cellIndex.end()) continue;
            const Cell& c = m_cells[(size_t)it->second];
            if (enter(c.lo, c.hi) <= upto) look(c);
        }
    }
}

bool StaticWorld::castGround(const Vec3& from, const Vec3& way, const Vec3* pts, const float* rad, int n, float& t, SurfaceHit& out) const {
    if (!m_hasGround || n <= 0) return false;
    // How far the nearest of them is from the ground at the share s, or less.
    int who = 0;
    auto clear = [&](float s) {
        float least = 1.0e30f;
        for (int i = 0; i < n; ++i) {
            const Vec3 p = pts[i] + way * s;
            const float x = from.x + p.x, z = from.z + p.z, h = p.y - (groundAt(x, z) - from.y);
            float c = h - rad[i];
            if (rad[i] > 0.0f && m_heightFn) c = h < rad[i] * 1.5f + 0.1f ? h * groundNormal(x, z).y - rad[i] : h - rad[i] * 1.42f;
            if (c < least) { least = c; who = i; }
        }
        return least;
    };
    auto found = [&](float s, bool in) {
        const Vec3 p = pts[who] + way * s;
        out.normal = groundNormal(from.x + p.x, from.z + p.z);
        out.point = p - out.normal * rad[who];
        out.shape = -1;
        out.material = m_groundMat;
        out.depth = in ? 1.0f : 0.0f;
        t = s;
        return true;
    };
    float c = clear(0.0f);
    if (c < -0.001f) return found(0.0f, true);
    const bool on = c < 1.0e-4f;
    if (on) {                                       // free to go along or away
        const Vec3 p = pts[who];
        if (dot(groundNormal(from.x + p.x, from.z + p.z), way) < -0.001f * length(way)) return found(0.0f, false);
    }
    if (!m_heightFn) {
        if (way.y >= 0.0f) return false;
        const float s = std::max(c, 0.0f) / -way.y;
        return s <= t ? found(s, false) : false;
    }
    // Strides as long as ground no steeper than one in one allows, and no
    // shorter than five centimetres; once under it, back to where it went in.
    const float len = length(way), rate = std::fabs(way.y) + std::sqrt(way.x * way.x + way.z * way.z);
    if (len < 1.0e-6f) return false;
    const float least = std::max(0.05f / len, t / 2048.0f);
    float s = 0.0f;
    while (s < t) {
        const float was = s;
        s = std::min(t, s + std::max(least, c / rate));
        c = clear(s);
        if (c > (on ? -0.001f : 0.0f)) continue;
        float a = was, b = s;
        for (int i = 0; i < 16; ++i) {
            const float m = 0.5f * (a + b);
            if (clear(m) > 0.0f) a = m; else b = m;
        }
        clear(b);
        return found(b, false);
    }
    return false;
}

bool StaticWorld::raycast(const Vec3& from, const Vec3& to, SurfaceHit& out) const {
    const Vec3 way = to - from, zero;
    const float none = 0.0f;
    float t = 1.0f;
    bool hit = castGround(from, way, &zero, &none, 1, t, out);
    struct Look { const StaticWorld* w; Vec3 from, way; SurfaceHit* out; bool hit; } look = { this, from, way, &out, false };
    along(from, way, Vec3(), t, [](void* user, int shape, float& upto) {
        Look& l = *(Look*)user;
        ConvexShape s;
        l.w->shapeAt(shape, l.from, s);
        float at;
        Vec3 n;
        bool in;
        if (!castRay(s, Vec3(), l.way, at, n, in) || at > upto) return;
        upto = at;
        l.hit = true;
        l.out->normal = n;
        l.out->point = l.way * at;
        l.out->shape = shape;
        l.out->material = l.w->shape(shape).material;
        l.out->depth = in ? 1.0f : 0.0f;
    }, &look);
    hit |= look.hit;
    if (hit) out.point += from;
    return hit;
}

} // namespace pm
