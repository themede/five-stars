// =============================================================================
//  FacadesMesh.h - the little solid modeller the facade modules are built with.
//  Private to Facades*.cpp.
//
//  A coordinate is an anchor and an offset: `a * half + o`. L(0.05) is five
//  centimetres in from the left of whatever the instance turns out to be. Local
//  axes: +X along the wall (to the LEFT of somebody looking at it), +Y up, +Z
//  out of the wall. Triangles are turned the right way round by the builder,
//  measured at the module's nominal size, so nothing below cares about winding.
//
//  Level 0 carries chamfers whose vertices keep the FACE normals, so a flat box
//  shades as a solid with soft arrises for 44 triangles. Level 1 drops the
//  chamfers, level 2 whatever is under two pixels at sixty metres.
// =============================================================================
#pragma once
#include "Facades.h"
#include <cmath>
#include <utility>

namespace pm {
namespace facademesh {

struct A { float a, o; };
inline A L(float o = 0) { return { -1, o }; }
inline A R(float o = 0) { return { 1, o }; }
inline A C(float o = 0) { return { 0, o }; }
inline A F(float a, float o = 0) { return { a, o }; }
inline A operator+(A q, float d) { q.o += d; return q; }
inline A operator-(A q, float d) { q.o -= d; return q; }
struct P3 { A x, y, z; };
struct PP { float z, y; };            // a moulding profile, going out and down

enum { PX = 1, NX = 2, PY = 4, NY = 8, PZ = 16, NZ = 32, ALL = 63, NOBACK = 31 };

inline int8_t s8(float v) { return (int8_t)clampf(v * 127.0f + (v < 0 ? -0.5f : 0.5f), -127.0f, 127.0f); }
inline int16_t s16(float v) { return (int16_t)clampf(v * 32767.0f + (v < 0 ? -0.5f : 0.5f), -32767.0f, 32767.0f); }
inline float rnd(int i, int s) {
    uint32_t h = (uint32_t)i * 374761393u + (uint32_t)s * 668265263u + 97u;
    h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; h *= 2246822519u; h ^= h >> 13;
    return (float)(h & 0xffffff) / (float)0xffffff;
}

const Vec3 gx(1, 0, 0), gy(0, 1, 0), gz(0, 0, 1);

struct B {
    FacadeMesh& m;
    int   lod;
    Vec3  nom = Vec3(1, 1, 1);
    FMat  mat = FMat::WoodPaint;
    FTint tint = FTint::Frame;
    uint8_t flags = 0;
    float ao = 1.0f, extra = 0.0f;
    Vec3  grain = Vec3(0, 0, 0);      // which way texture u runs; zero = along the wall
    float wx0 = -1.0f, wx1 = 0.0f;

    B(FacadeMesh& mesh, int l) : m(mesh), lod(l) {}
    void use(FMat mm, FTint tt, uint8_t f = 0) { mat = mm; tint = tt; flags = f; }

    Vec3 at(const P3& p) const {
        return Vec3(p.x.a * nom.x + p.x.o, p.y.a * nom.y + p.y.o, p.z.a * nom.z + p.z.o);
    }
    Vec3 tangentFor(const Vec3& n) const {
        if (lengthSq(grain) > 0.01f) {
            const Vec3 t = grain - n * dot(grain, n);
            if (lengthSq(t) > 0.05f) return normalize(t);
        }
        if (std::fabs(n.y) < 0.75f) return normalize(cross(n, Vec3(0, 1, 0)));
        return normalize(Vec3(-1, 0, 0) + n * n.x);
    }
    uint32_t vert(const P3& p, const Vec3& n, float aoMul = 1.0f) {
        return vertT(p, n, tangentFor(n), aoMul);
    }
    uint32_t vertT(const P3& p, const Vec3& n, const Vec3& t, float aoMul = 1.0f,
                   const float* uv = nullptr) {
        FacadeVertex v;
        v.pos = Vec3(p.x.o, p.y.o, p.z.o);
        v.anchor[0] = s16(p.x.a * 0.25f); v.anchor[1] = s16(p.y.a * 0.25f);
        v.anchor[2] = s16(p.z.a * 0.25f); v.anchor[3] = s16(extra);
        v.nrm[0] = s8(n.x); v.nrm[1] = s8(n.y); v.nrm[2] = s8(n.z);
        v.tan[0] = s8(t.x); v.tan[1] = s8(t.y); v.tan[2] = s8(t.z); v.tan[3] = 127;
        const Vec3 b = cross(n, t);
        v.uv[0] = uv ? uv[0] : dot(v.pos, t);
        v.uv[1] = uv ? uv[1] : dot(v.pos, b);
        v.mat[0] = (uint8_t)mat; v.mat[1] = (uint8_t)tint;
        v.mat[2] = (uint8_t)(saturate(ao * aoMul) * 255.0f + 0.5f); v.mat[3] = flags;
        v.wx[0] = wx0 < 0 ? (int16_t)-32767 : s16(wx0 / 32.0f);
        v.wx[1] = s16(wx1 * 0.25f);
        m.verts.push_back(v);
        return (uint32_t)m.verts.size() - 1;
    }
    Vec3 posOf(uint32_t i) const {
        const FacadeVertex& v = m.verts[i];
        const float k = 4.0f / 32767.0f;
        return v.pos + Vec3(v.anchor[0] * k * nom.x, v.anchor[1] * k * nom.y, v.anchor[2] * k * nom.z);
    }
    Vec3 nrmOf(uint32_t i) const {
        const FacadeVertex& v = m.verts[i];
        return Vec3(v.nrm[0] / 127.0f, v.nrm[1] / 127.0f, v.nrm[2] / 127.0f);
    }
    void tri(uint32_t a, uint32_t b, uint32_t c) {
        const Vec3 g = cross(posOf(b) - posOf(a), posOf(c) - posOf(a));
        if (lengthSq(g) < 1e-16f) return;
        if (dot(g, nrmOf(a) + nrmOf(b) + nrmOf(c)) < 0) std::swap(b, c);
        m.idx.push_back(a); m.idx.push_back(b); m.idx.push_back(c);
    }
    void quad(uint32_t a, uint32_t b, uint32_t c, uint32_t d) { tri(a, b, c); tri(a, c, d); }
    void face(const P3& p0, const P3& p1, const P3& p2, const P3& p3, const Vec3& n,
              float a0 = 1, float a1 = 1, float a2 = 1, float a3 = 1) {
        const uint32_t i = vert(p0, n, a0), j = vert(p1, n, a1), k = vert(p2, n, a2), l = vert(p3, n, a3);
        quad(i, j, k, l);
    }
    // A flat face with its normal worked out at the nominal size; `toward` picks the side.
    void poly(const P3& p0, const P3& p1, const P3& p2, const P3& p3, const Vec3& toward) {
        Vec3 n = cross(at(p1) - at(p0), at(p3) - at(p0));
        if (lengthSq(n) < 1e-12f) n = cross(at(p2) - at(p1), at(p0) - at(p1));
        n = normalizeSafe(n, toward);
        if (dot(n, toward) < 0) n = -n;
        face(p0, p1, p2, p3, n);
    }

    // ---- box with chamfered arrises ----
    void box(A x0, A x1, A y0, A y1, A z0, A z1, float bevel = 0.0f, int mask = ALL) {
        if (lod > 0) bevel = 0;
        const A lo[3] = { x0, y0, z0 }, hi[3] = { x1, y1, z1 };
        const bool on[3][2] = { { (mask & NX) != 0, (mask & PX) != 0 },
                                { (mask & NY) != 0, (mask & PY) != 0 },
                                { (mask & NZ) != 0, (mask & PZ) != 0 } };
        uint32_t id[3][8] = {};
        bool has[3][8] = {};
        for (int k = 0; k < 3; ++k) for (int s = 0; s < 2; ++s) {
            if (!on[k][s]) continue;
            Vec3 n(0, 0, 0);
            (k == 0 ? n.x : k == 1 ? n.y : n.z) = s ? 1.0f : -1.0f;
            uint32_t q[4] = {}; int nq = 0;
            for (int c = 0; c < 8; ++c) {
                if (((c >> k) & 1) != s) continue;
                A co[3];
                for (int j = 0; j < 3; ++j) {
                    const int sj = (c >> j) & 1;
                    co[j] = sj ? hi[j] : lo[j];
                    if (j != k && on[j][sj]) co[j].o += sj ? -bevel : bevel;
                }
                id[k][c] = vert(P3{ co[0], co[1], co[2] }, n);
                has[k][c] = true;
                q[nq++] = id[k][c];
            }
            tri(q[0], q[1], q[2]); tri(q[1], q[3], q[2]);
        }
        if (bevel <= 0) return;
        for (int k1 = 0; k1 < 3; ++k1) for (int k2 = k1 + 1; k2 < 3; ++k2) {
            const int k3 = 3 - k1 - k2;
            for (int c = 0; c < 8; ++c) {
                if ((c >> k3) & 1) continue;
                const int d = c | (1 << k3);
                if (!has[k1][c] || !has[k2][c]) continue;
                quad(id[k1][c], id[k1][d], id[k2][d], id[k2][c]);
            }
        }
        for (int c = 0; c < 8; ++c)
            if (has[0][c] && has[1][c] && has[2][c]) tri(id[0][c], id[1][c], id[2][c]);
    }

    // ---- a moulding run along X ----
    // mitre: 0 square end with a cap, 1 mitred and returned to the wall, 2 mitred only.
    void profX(const std::vector<PP>& p, A x0, A x1, A y, A z, int mitreL = 0, int mitreR = 0,
               float smooth = 0.55f) {
        const size_t n = p.size();
        std::vector<Vec3> sn(n);
        std::vector<float> arc(n, 0.0f);
        for (size_t i = 0; i + 1 < n; ++i) {
            const float dz = p[i + 1].z - p[i].z, dy = p[i + 1].y - p[i].y;
            sn[i] = normalizeSafe(Vec3(0, dz, -dy), Vec3(0, 0, 1));
            arc[i + 1] = arc[i] + std::sqrt(dz * dz + dy * dy);
        }
        const Vec3 t(-1, 0, 0);
        auto pt = [&](size_t i, int side) {
            A x = side ? x1 : x0;
            const int mt = side ? mitreR : mitreL;
            if (mt) x.o += side ? p[i].z : -p[i].z;
            return P3{ x, A{ y.a, y.o + p[i].y }, A{ z.a, z.o + p[i].z } };
        };
        for (size_t i = 0; i + 1 < n; ++i) {
            Vec3 n0 = sn[i], n1 = sn[i];
            if (i > 0 && dot(sn[i - 1], sn[i]) > smooth) n0 = normalize(sn[i - 1] + sn[i]);
            if (i + 2 < n && dot(sn[i + 1], sn[i]) > smooth) n1 = normalize(sn[i + 1] + sn[i]);
            uint32_t q[4] = {};
            for (int s = 0; s < 2; ++s) for (int e = 0; e < 2; ++e) {
                const P3 c = pt(i + e, s);
                const float uv[2] = { -c.x.o, arc[i + e] };
                q[s * 2 + e] = vertT(c, e ? n1 : n0, t, 1.0f, uv);
            }
            quad(q[0], q[2], q[3], q[1]);
            for (int s = 0; s < 2; ++s) {           // the return, back to the wall
                if ((s ? mitreR : mitreL) != 1) continue;
                const float sx = s ? 1.0f : -1.0f;
                const Vec3 m0(sx * n0.z, n0.y, 0), m1(sx * n1.z, n1.y, 0);
                const P3 a = pt(i, s), b = pt(i + 1, s);
                P3 a0 = a, b0 = b; a0.z.o = z.o; b0.z.o = z.o;
                const Vec3 tt(0, 0, sx);
                auto rv = [&](const P3& q2, const Vec3& nn, float v2) {
                    const float uv[2] = { sx * q2.z.o, v2 };
                    return vertT(q2, nn, tt, 1.0f, uv);
                };
                const uint32_t i0 = rv(a, m0, arc[i]), i1 = rv(b, m1, arc[i + 1]),
                               i2 = rv(b0, m1, arc[i + 1]), i3 = rv(a0, m0, arc[i]);
                quad(i0, i1, i2, i3);
            }
        }
        for (int s = 0; s < 2; ++s)
            if ((s ? mitreR : mitreL) == 0) capX(p, s ? x1 : x0, y, z, s ? 1.0f : -1.0f);
    }
    // The end of a profile, as trapezoids back to the innermost z. Good for
    // anything whose outline is a function of height, which mouldings are.
    void capX(const std::vector<PP>& p, A x, A y, A z, float sx) {
        float zb = 1e9f;
        for (const PP& q : p) zb = std::min(zb, q.z);
        for (size_t i = 0; i + 1 < p.size(); ++i) {
            if (std::fabs(p[i].y - p[i + 1].y) < 1e-5f) continue;
            const P3 a{ x, A{ y.a, y.o + p[i].y }, A{ z.a, z.o + p[i].z } };
            const P3 b{ x, A{ y.a, y.o + p[i + 1].y }, A{ z.a, z.o + p[i + 1].z } };
            P3 a0 = a, b0 = b; a0.z.o = z.o + zb; b0.z.o = z.o + zb;
            face(a, b, b0, a0, Vec3(sx, 0, 0));
        }
    }

    // ---- round things ----
    struct YR { A y; float r; };
    void lathe(A cx, A cz, const std::vector<YR>& p, int segs) {
        segs = lod == 0 ? segs : lod == 1 ? std::max(6, segs * 2 / 3) : std::max(5, segs / 3);
        for (size_t i = 0; i + 1 < p.size(); ++i) {
            const float y0 = p[i].y.a * nom.y + p[i].y.o, y1 = p[i + 1].y.a * nom.y + p[i + 1].y.o;
            const float dy = y1 - y0, dr = p[i + 1].r - p[i].r, l = std::sqrt(dy * dy + dr * dr);
            if (l < 1e-6f) continue;
            // The profile climbs the outside: the normal is to its right.
            const float nr = dy / l, ny = -dr / l;
            const uint32_t base = (uint32_t)m.verts.size();
            for (int s = 0; s <= segs; ++s) {
                const float an = TWO_PI * (float)s / (float)segs, c = std::cos(an), sn = std::sin(an);
                const Vec3 n = normalize(Vec3(c * nr, ny, sn * nr)), t(-sn, 0, c);
                for (int e = 0; e < 2; ++e) {
                    const float rr = p[i + e].r;
                    const float uv[2] = { an * std::max(p[i].r, p[i + 1].r), -p[i + e].y.o };
                    vertT(P3{ cx + c * rr, p[i + e].y, cz + sn * rr }, n, t, 1.0f, uv);
                }
            }
            for (int s = 0; s < segs; ++s) {
                const uint32_t a = base + (uint32_t)s * 2;
                quad(a, a + 1, a + 3, a + 2);
            }
        }
    }
    // A straight bar of round section between two anchored points.
    void bar(const P3& p0, const P3& p1, float r, int segs) {
        segs = lod == 0 ? segs : lod == 1 ? std::max(4, segs / 2) : 4;
        const Vec3 d = normalizeSafe(at(p1) - at(p0), Vec3(0, 1, 0));
        const Vec3 u = normalize(std::fabs(d.y) < 0.9f ? cross(d, Vec3(0, 1, 0)) : cross(d, Vec3(1, 0, 0)));
        const Vec3 v = cross(d, u);
        const float len = length(at(p1) - at(p0));
        const uint32_t base = (uint32_t)m.verts.size();
        for (int s = 0; s <= segs; ++s) {
            const float an = TWO_PI * ((float)s + 0.5f) / (float)segs;
            const Vec3 n = u * std::cos(an) + v * std::sin(an);
            for (int e = 0; e < 2; ++e) {
                P3 q = e ? p1 : p0;
                q.x.o += n.x * r; q.y.o += n.y * r; q.z.o += n.z * r;
                const float uv[2] = { (float)e * len, an * r };
                vertT(q, n, d, 1.0f, uv);
            }
        }
        for (int s = 0; s < segs; ++s) {
            const uint32_t a = base + (uint32_t)s * 2;
            quad(a, a + 1, a + 3, a + 2);
        }
    }

    // ---- joinery ----
    // A raised panel: a moulded slope down from the frame, a flat, a field proud of it.
    void panel(A x0, A x1, A y0, A y1, A z, float deep = 0.016f, float slope = 0.020f, float field = 0.045f) {
        const Vec3 n(0, 0, 1);
        if (lod >= 2) { face(P3{ x0, y0, z }, P3{ x1, y0, z }, P3{ x1, y1, z }, P3{ x0, y1, z }, n); return; }
        struct Ring { float in, dz; };
        const Ring rg[4] = { { 0, 0 }, { slope, -deep }, { field, -deep }, { field + slope * 0.8f, -deep * 0.25f } };
        const int nr = lod == 0 ? 4 : 2;
        auto c = [&](int k, int i) {
            const float in = rg[k].in;
            const A x = (i == 0 || i == 3) ? x0 + in : x1 - in, y = (i < 2) ? y0 + in : y1 - in;
            return P3{ x, y, z + rg[k].dz };
        };
        for (int k = 0; k + 1 < nr; ++k) for (int i = 0; i < 4; ++i) {
            const int j = (i + 1) & 3;
            const float dz = rg[k + 1].dz - rg[k].dz, din = rg[k + 1].in - rg[k].in;
            const Vec3 side = i == 0 ? Vec3(0, 1, 0) : i == 1 ? Vec3(-1, 0, 0) : i == 2 ? Vec3(0, -1, 0) : Vec3(1, 0, 0);
            const Vec3 nn = normalize(side * -dz + n * din);
            face(c(k, i), c(k, j), c(k + 1, j), c(k + 1, i), nn, k ? 0.8f : 1.0f, k ? 0.8f : 1.0f, 0.82f, 0.82f);
        }
        const int k = nr - 1;
        face(c(k, 0), c(k, 1), c(k, 2), c(k, 3), n);
    }
    void glass(A x0, A x1, A y0, A y1, A z, uint8_t f, float ex) {
        const B o = *this;
        use(FMat::Glass, FTint::White, f); extra = ex; grain = Vec3(0, 0, 0); ao = 1;
        face(P3{ x0, y0, z }, P3{ x1, y0, z }, P3{ x1, y1, z }, P3{ x0, y1, z }, Vec3(0, 0, 1));
        use(o.mat, o.tint, o.flags); extra = o.extra; grain = o.grain; ao = o.ao;
    }
};

} // namespace facademesh
} // namespace pm
