#include "NyDetail.h"
#include <algorithm>
#include <cmath>

namespace pm {

bool NyPart::empty() const { return tris() == 0; }
size_t NyPart::tris() const {
    size_t n = glass.idx.size() + paint.idx.size() + glow.idx.size() + leaves.idx.size();
    for (const SimpleMeshData& m : skin) n += m.idx.size();
    return n / 3;
}
void NyPart::bounds(Vec3& lo, Vec3& hi) const {
    auto grow = [&](const SimpleMeshData& m) {
        for (const SimpleVertex& v : m.verts) {
            lo = Vec3(std::min(lo.x, v.pos.x), std::min(lo.y, v.pos.y), std::min(lo.z, v.pos.z));
            hi = Vec3(std::max(hi.x, v.pos.x), std::max(hi.y, v.pos.y), std::max(hi.z, v.pos.z));
        }
    };
    for (const SimpleMeshData& m : skin) grow(m);
    grow(glass); grow(paint); grow(glow);
    for (const FallenVert& v : leaves.verts) {
        const Vec3 p(v.pos[0], v.pos[1], v.pos[2]);
        lo = minV(lo, p); hi = maxV(hi, p);
    }
}

NyPart& NyPatches::at(const Vec3& p) {
    const int x = (int)std::floor(p.x / m_size), z = (int)std::floor(p.z / m_size);
    if (m_last < m_cells.size() && m_cells[m_last].x == x && m_cells[m_last].z == z) return m_cells[m_last].part;
    for (size_t i = 0; i < m_cells.size(); ++i)
        if (m_cells[i].x == x && m_cells[i].z == z) { m_last = i; return m_cells[i].part; }
    m_cells.push_back({ x, z, NyPart{} });
    m_cells.back().part.range = m_range;
    m_last = m_cells.size() - 1;
    return m_cells.back().part;
}
void NyPatches::into(NyDetail& d) {
    for (Cell& c : m_cells)
        if (!c.part.empty()) d.parts.push_back(std::move(c.part));
    m_cells.clear();
    m_last = 0;
}

std::vector<NyRect> nyWithout(const NyRect& r, const std::vector<NyRect>& holes) {
    std::vector<NyRect> left{ r }, next;
    for (const NyRect& h : holes) {
        next.clear();
        for (const NyRect& a : left) {
            const float x0 = std::max(a.x0, h.x0), x1 = std::min(a.x1, h.x1), z0 = std::max(a.z0, h.z0), z1 = std::min(a.z1, h.z1);
            if (x1 <= x0 || z1 <= z0) { next.push_back(a); continue; }
            const NyRect bits[4] = { { a.x0, a.z0, a.x1, z0 }, { a.x0, z1, a.x1, a.z1 }, { a.x0, z0, x0, z1 }, { x1, z0, a.x1, z1 } };
            for (const NyRect& b : bits) if (b.x1 - b.x0 > 0.005f && b.z1 - b.z0 > 0.005f) next.push_back(b);
        }
        left.swap(next);
    }
    return left;
}

namespace nymesh {

void quad(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col) {
    const uint32_t at = (uint32_t)m.verts.size();
    const Vec3 t = normalizeSafe(b - a, Vec3(1, 0, 0));
    const Vec3 n = normalizeSafe(cross(t, d - a), Vec3(0, 1, 0));
    const Vec3 bt = cross(n, t);
    SimpleVertex v;
    v.nrm = n;
    v.col = col;
    v.tan[0] = (int8_t)std::lround(t.x * 127); v.tan[1] = (int8_t)std::lround(t.y * 127);
    v.tan[2] = (int8_t)std::lround(t.z * 127); v.tan[3] = 127;
    for (const Vec3* p : { &a, &b, &c, &d }) {
        v.pos = *p;
        v.uv[0] = dot(*p, t);
        v.uv[1] = dot(*p, bt);
        m.verts.push_back(v);
    }
    m.idx.insert(m.idx.end(), { at, at + 1, at + 2, at, at + 2, at + 3 });
}

void facing(SimpleMeshData& m, const Vec3& out, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col) {
    if (dot(cross(b - a, d - a) + cross(d - c, b - c), out) >= 0.0f) quad(m, a, b, c, d, col);
    else quad(m, d, c, b, a, col);
}

void boards(SimpleMeshData& m, const Vec3& out, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col, int count) {
    constexpr float kBoard = .14f;
    const bool same = dot(cross(d - a, b - a), out) >= 0.0f;                // a, d, c, b or b, c, d, a: along the boards first
    if (same) quad(m, a, d, c, b, col); else quad(m, b, c, d, a, col);
    SimpleVertex* v = &m.verts[m.verts.size() - 4];
    const int first = std::abs((int)std::lround((a.x + b.x) * 3.1f + (a.z + b.z) * 5.3f)) % 15;
    v[0].uv[1] = v[1].uv[1] = kBoard * (float)first;
    v[2].uv[1] = v[3].uv[1] = kBoard * (float)(first + count);
}

void tri(SimpleMeshData& m, const Vec3& out, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& col) {
    const bool ok = dot(cross(b - a, c - a), out) >= 0.0f;
    const Vec3& p = ok ? b : c;
    const Vec3& q = ok ? c : b;
    quad(m, a, p, q, q, col);
    m.idx.resize(m.idx.size() - 3);
}

void block(SimpleMeshData& m, const Vec3& c, const Vec3& x, const Vec3& y, const Vec3& z, const Vec3& col) {
    auto side = [&](const Vec3& o, const Vec3& u, const Vec3& v) { facing(m, o, c + o - u - v, c + o + u - v, c + o + u + v, c + o - u + v, col); };
    side(x, z, y); side(-x, z, y);
    side(z, x, y); side(-z, x, y);
    side(y, x, z); side(-y, x, z);
}

// Round things. Neighbouring sheets share their corners, so for what a facet used to weigh
// there is room for more sides: a pot of eight is made with twelve and takes less of the card.
static SimpleVertex corner(const Vec3& p, const Vec3& n, const Vec3& along, float u, float v, const Vec3& col) {
    SimpleVertex s;
    s.pos = p; s.nrm = n; s.col = col;
    s.tan[0] = (int8_t)std::lround(along.x * 127); s.tan[1] = (int8_t)std::lround(along.y * 127); s.tan[2] = (int8_t)std::lround(along.z * 127); s.tan[3] = 127;
    s.uv[0] = u; s.uv[1] = v;
    return s;
}
// How many sides a thing asked for with `sides` gets. By its size: a rail or a table's leg has
// enough of them once the light goes round it, and the halls are full of legs. Nor does
// anybody count the sides of a pinnacle: `y` is where its foot is.
static int fine(int sides, float radius, float y) {
    const int want = radius < .30f || y > 12.0f ? 0 : radius < .6f ? 8 : radius < 1.2f ? 10 : 14;
    return std::max(sides, std::min(want, sides + sides / 2));
}
// Two rows of n + 1 corners each, the lower one first, that run round to the right.
static void band(SimpleMeshData& m, uint32_t low, uint32_t high, int n, bool lowPoint, bool highPoint) {
    for (uint32_t i = 0; i < (uint32_t)n; ++i) {
        if (!lowPoint) m.idx.insert(m.idx.end(), { low + i, low + i + 1, highPoint ? high + i : high + i + 1 });
        if (!highPoint) m.idx.insert(m.idx.end(), { low + i, high + i + 1, high + i });
    }
}

void rod(SimpleMeshData& m, const Vec3& a, const Vec3& b, float ra, float rb, const Vec3& col, int sides) {
    const float len = length(b - a);
    const Vec3 d = normalizeSafe(b - a, Vec3(0, 1, 0));
    const Vec3 x = normalizeSafe(cross(std::fabs(d.y) > 0.9f ? Vec3(1, 0, 0) : Vec3(0, 1, 0), d), Vec3(1, 0, 0));
    const Vec3 y = cross(d, x);
    if (sides >= 5 && len > 1e-4f) {
        const int n = fine(sides, std::max(ra, rb), std::min(a.y, b.y));
        const float girth = PI * (ra + rb);
        uint32_t row[2];
        for (int e = 0; e < 2; ++e) {
            row[e] = (uint32_t)m.verts.size();
            for (int i = 0; i <= n; ++i) {
                const float t = TWO_PI * (float)i / (float)n;
                const Vec3 o = x * std::cos(t) + y * std::sin(t), along = y * std::cos(t) - x * std::sin(t);
                m.verts.push_back(corner((e ? b : a) + o * (e ? rb : ra), o, along, girth * (float)i / (float)n, e ? len : 0.0f, col));
            }
        }
        band(m, row[0], row[1], n, ra <= 0.0f, rb <= 0.0f);
        for (int e = 0; e < 2; ++e) {
            const float r = e ? rb : ra;
            if (r < .0015f) continue;                                      // a point, or as good as one
            const Vec3 look = e ? d : -d, &c = e ? b : a;
            const uint32_t first = (uint32_t)m.verts.size();
            for (int i = 0; i < n; ++i) {
                const float t = TWO_PI * (float)i / (float)n;
                m.verts.push_back(corner(c + (x * std::cos(t) + y * std::sin(t)) * r, look, e ? x : -x, r * std::cos(t) * (e ? 1.0f : -1.0f), r * std::sin(t), col));
            }
            if (n > 11) {                                                  // from one corner of so many the pieces would be needles
                m.verts.push_back(corner(c, look, e ? x : -x, 0, 0, col));
                for (uint32_t i = 0; i < (uint32_t)n; ++i) {
                    const uint32_t next = (i + 1) % (uint32_t)n;
                    if (e) m.idx.insert(m.idx.end(), { first + (uint32_t)n, first + i, first + next });
                    else   m.idx.insert(m.idx.end(), { first + (uint32_t)n, first + next, first + i });
                }
            } else for (uint32_t i = 1; i + 1 < (uint32_t)n; ++i)
                if (e) m.idx.insert(m.idx.end(), { first, first + i, first + i + 1 });
                else   m.idx.insert(m.idx.end(), { first, first + i + 1, first + i });
        }
        return;
    }
    for (int i = 0; i < sides; ++i) {
        const float s = TWO_PI * (float)i / (float)sides, e = TWO_PI * (float)(i + 1) / (float)sides;
        const Vec3 p = x * std::cos(s) + y * std::sin(s), q = x * std::cos(e) + y * std::sin(e);
        facing(m, p + q, a + p * ra, a + q * ra, b + q * rb, b + p * rb, col);
        if (ra > 0.0f) tri(m, -d, a, a + p * ra, a + q * ra, col);
        if (rb > 0.0f) tri(m, d, b, b + p * rb, b + q * rb, col);
    }
}

void lathe(SimpleMeshData& m, const Vec3& c, const std::vector<Ring>& profile, const Vec3& col, int sides) {
    const size_t bands = profile.size() < 2 ? 0 : profile.size() - 1;
    float widest = 0.0f;
    for (const Ring& r : profile) widest = std::max(widest, r.r);
    // Turned things are round to the light. Few sides mean a square or six-sided post, and a
    // wide thing of eight is an octagon on purpose: a bandstand, a turret.
    const bool round = sides >= 7 && (widest < 1.3f || sides != 8);
    // Which way each band looks (outwards, up), and the same shared over an edge of the
    // profile that is a curve rather than a corner: bends of less than 40 degrees.
    std::vector<Ring> way(bands);
    for (size_t k = 0; k < bands; ++k) {
        // Out of the profile: to the right of the way it is walked, bottom to top.
        const float ox = profile[k + 1].y - profile[k].y, oy = profile[k].r - profile[k + 1].r, l = std::sqrt(ox * ox + oy * oy);
        way[k] = l > 1e-6f ? Ring{ ox / l, oy / l } : Ring{ 0, 0 };
    }
    auto shared = [&](size_t k, size_t other) {
        const Ring w = way[k], o = way[other];
        if (w.r * o.r + w.y * o.y < 0.766f) return w;
        const float x = w.r + o.r, y = w.y + o.y, l = std::sqrt(x * x + y * y);
        return Ring{ x / l, y / l };
    };
    const int n = round ? fine(sides, widest, c.y) : sides;
    float climbed = 0.0f;
    for (size_t k = 0; k < bands; ++k) {
        const float r0 = profile[k].r, y0 = profile[k].y, r1 = profile[k + 1].r, y1 = profile[k + 1].y;
        const float from = climbed;
        climbed += std::sqrt((r1 - r0) * (r1 - r0) + (y1 - y0) * (y1 - y0));
        if (r0 < 1e-4f && r1 < 1e-4f) continue;
        const float ox = y1 - y0, oy = r0 - r1;
        const Ring low = k ? shared(k, k - 1) : way[k], high = k + 1 < bands ? shared(k, k + 1) : way[k];
        // A lid is flat, and the tile lies straight on it. All else has the tile going round it.
        if (round && std::fabs(way[k].r) >= 0.25f) {
            const float girth = PI * (r0 + r1);
            uint32_t row[2];
            for (int e = 0; e < 2; ++e) {
                row[e] = (uint32_t)m.verts.size();
                const Ring w = e ? high : low;
                const float r = e ? r1 : r0, y = e ? y1 : y0;
                for (int i = 0; i <= n; ++i) {
                    const float t = TWO_PI * (float)i / (float)n;
                    const Vec3 side(std::sin(t), 0, std::cos(t)), along(std::cos(t), 0, -std::sin(t));
                    m.verts.push_back(corner(c + side * r + Vec3(0, y, 0), side * w.r + Vec3(0, w.y, 0), along, girth * (float)i / (float)n, from + (e ? climbed - from : 0.0f), col));
                }
            }
            band(m, row[0], row[1], n, r0 < 1e-4f, r1 < 1e-4f);
            continue;
        }
        const float middle = 0.5f * (y0 + y1);
        for (int i = 0; i < n; ++i) {
            const float s = TWO_PI * (float)i / (float)n, e = TWO_PI * (float)(i + 1) / (float)n;
            const Vec3 p(std::sin(s), 0, std::cos(s)), q(std::sin(e), 0, std::cos(e)), up(0, 1, 0);
            const Vec3 out = (p + q) * (0.5f * ox) + up * oy;
            const size_t first = m.verts.size();
            if (r1 < 1e-4f) tri(m, out, c + p * r0 + up * y0, c + q * r0 + up * y0, c + up * y1, col);
            else if (r0 < 1e-4f) tri(m, out, c + up * y0, c + q * r1 + up * y1, c + p * r1 + up * y1, col);
            else facing(m, out, c + p * r0 + up * y0, c + q * r0 + up * y0, c + q * r1 + up * y1, c + p * r1 + up * y1, col);
            if (!round || std::fabs(way[k].r) < 0.05f) continue;                    // a flat lid is flat
            for (size_t v = first; v < m.verts.size(); ++v) {
                const Vec3 d = m.verts[v].pos - c;
                const float r = std::sqrt(d.x * d.x + d.z * d.z);
                const Vec3 side = r > 1e-3f ? Vec3(d.x / r, 0, d.z / r) : normalizeSafe(p + q, p);
                const Ring w = y1 == y0 ? way[k] : (d.y < middle) == (y0 < y1) ? low : high;
                m.verts[v].nrm = normalizeSafe(side * w.r + up * w.y, m.verts[v].nrm);
            }
        }
    }
}

void ball(SimpleMeshData& m, const Vec3& c, const Vec3& h, const Vec3& col, int rings, int sides) {
    const float size = std::max(h.x, std::max(h.y, h.z));
    if (size > .30f && c.y < 12.0f) { rings = std::max(rings, std::min(4, rings + 1)); sides = std::max(sides, std::min(size > .35f ? 8 : 7, sides + 2)); }
    const uint32_t first = (uint32_t)m.verts.size(), row = (uint32_t)sides + 1;
    const float girth = TWO_PI * .5f * (h.x + h.z);
    for (int i = 0; i <= rings; ++i)
        for (int k = 0; k <= sides; ++k) {
            const float a = PI * (float)i / (float)rings, b = TWO_PI * (float)k / (float)sides;
            const Vec3 d(std::sin(a) * std::sin(b), -std::cos(a), std::sin(a) * std::cos(b));
            // Round to the light, not only in outline.
            const Vec3 n = normalizeSafe(Vec3(d.x / h.x, d.y / h.y, d.z / h.z), d);
            const Vec3 t = normalizeSafe(Vec3(std::cos(b) * h.x, 0, -std::sin(b) * h.z), Vec3(1, 0, 0));
            m.verts.push_back(corner(c + Vec3(d.x * h.x, d.y * h.y, d.z * h.z), n, t, girth * (float)k / (float)sides, h.y * a, col));
        }
    for (int i = 0; i < rings; ++i) band(m, first + (uint32_t)i * row, first + (uint32_t)(i + 1) * row, sides, i == 0, i == rings - 1);
}

void prism(SimpleMeshData& m, const std::vector<Vec3>& o, float y0, float y1, const Vec3& col, const Vec3* roof) {
    if (o.size() < 3) return;
    Vec3 mid;
    for (const Vec3& p : o) mid += p;
    mid = mid * (1.0f / (float)o.size());
    mid.y = 0;
    for (size_t i = 0; i < o.size(); ++i) {
        const Vec3 a(o[i].x, 0, o[i].z), b(o[(i + 1) % o.size()].x, 0, o[(i + 1) % o.size()].z), up(0, 1, 0);
        const Vec3 along = b - a;
        Vec3 out(along.z, 0, -along.x);
        if (dot(out, (a + b) * 0.5f - mid) < 0) out = -out;
        facing(m, out, a + up * y0, b + up * y0, b + up * y1, a + up * y1, col);
        tri(m, up, mid + up * y1, a + up * y1, b + up * y1, roof ? *roof : col);
    }
}

static void face(SimpleMeshData& m, const Vec3& p, const Vec3& x, const Vec3& y, const Vec3& col) {
    quad(m, p - x - y, p + x - y, p + x + y, p - x + y, col);
}

void box(SimpleMeshData& m, const Vec3& c, const Vec3& h, const Vec3& col, const Vec3* roof, SimpleMeshData* lid) {
    const Vec3 x(h.x, 0, 0), y(0, h.y, 0), z(0, 0, h.z);
    face(m, c + z, x, y, col);
    face(m, c - z, -x, y, col);
    face(m, c + x, -z, y, col);
    face(m, c - x, z, y, col);
    face(lid ? *lid : m, c + y, x, -z, roof ? *roof : col);
    if (c.y - h.y > 0.05f) face(m, c - y, x, z, col);
}

void beam(SimpleMeshData& m, const Vec3& a, const Vec3& b, float half, const Vec3& col) {
    const Vec3 d = normalizeSafe(b - a, Vec3(0, 1, 0));
    const Vec3 x = normalizeSafe(cross(std::fabs(d.y) > 0.9f ? Vec3(1, 0, 0) : Vec3(0, 1, 0), d), Vec3(1, 0, 0)) * half;
    const Vec3 y = cross(d, x), c = (a + b) * 0.5f, z = (b - a) * 0.5f;
    face(m, c + x, -z, y, col);
    face(m, c - x, z, y, col);
    face(m, c + y, x, -z, col);
    face(m, c - y, x, z, col);
}

void drum(SimpleMeshData& m, const Vec3& c, float radius, float halfHigh, float cone, const Vec3& col, int sides) {
    auto rim = [&](int i, float r) {
        const float a = TWO_PI * (float)(i % sides) / (float)sides;
        return Vec3(std::sin(a) * r, 0, std::cos(a) * r);
    };
    const Vec3 up(0, halfHigh, 0);
    for (int i = 0; i < sides; ++i) {
        const Vec3 a = rim(i, radius), b = rim(i + 1, radius);
        const size_t first = m.verts.size();
        quad(m, c + a - up, c + b - up, c + b + up, c + a + up, col * ((i & 1) ? 0.92f : 1.0f));
        for (size_t v = first; v < m.verts.size(); ++v)
            m.verts[v].nrm = normalizeSafe(Vec3(m.verts[v].pos.x - c.x, 0, m.verts[v].pos.z - c.z), m.verts[v].nrm);
        const Vec3 e = a * 1.12f, f = b * 1.12f;
        const Vec3 tip = c + up + Vec3(0, cone, 0);
        quad(m, c + up + e, c + up + f, tip + b * 0.02f, tip + a * 0.02f, col * 0.55f);
    }
}
} // namespace nymesh
} // namespace pm
