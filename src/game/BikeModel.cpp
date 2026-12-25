// =============================================================================
//  BikeModel.cpp - see BikeModel.h.
//
//  Everything is one of four shapes: a skin swept through sections (tanks,
//  pipes, beams, bars), a profile turned about an axis (wheels, covers, cans), a
//  sheet bent over a wheel or a flank, and a flat plate cut to an outline.
// =============================================================================
#include "BikeModel.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include "../render/Renderer.h"

namespace pm {
namespace {

// The finishes PSVehicle knows (shaders/ground.hlsl).
enum Finish {
    Rubber = 0, Paint = 1, Satin = 2, Turned = 3, Lens = 5, Polished = 6, Optic = 7, Disc = 8,
    Rough = 10, Ruby = 11, Chrome = 12, Recess = 15, Hide = 17, Metal = 22
};
const Vec3 kBlack(0.018f, 0.019f, 0.021f), kDark(0.045f, 0.047f, 0.052f), kGrey(0.20f, 0.21f, 0.22f), kAlloy(0.56f, 0.57f, 0.58f),
           kSteel(0.62f, 0.62f, 0.60f), kWhite(1, 1, 1), kGold(0.62f, 0.42f, 0.13f), kAmber(0.85f, 0.30f, 0.02f), kRed(0.55f, 0.015f, 0.012f);

struct Vec2 {
    float x = 0.0f, y = 0.0f;
    Vec2() = default;
    Vec2(float x_, float y_) : x(x_), y(y_) {}
};
struct Station {
    Vec3  at;
    float a = 0.02f, b = 0.02f;          // half across, half up
    float down = -1.0f;                  // half down, if it is not the same
    float n = 2.0f;                      // 2 round, 5 a box with soft edges
};

inline float powSign(float v, float p) { return v < 0.0f ? -std::pow(-v, p) : std::pow(v, p); }
inline float spline(float a, float b, float c, float d, float t) {
    return 0.5f * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t * t * t);
}
inline Vec3 mix4(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, float t) {
    return Vec3(spline(a.x, b.x, c.x, d.x, t), spline(a.y, b.y, c.y, d.y, t), spline(a.z, b.z, c.z, d.z, t));
}

struct Brush {
    SimpleMeshData* mesh = nullptr;
    int  finish = Satin;
    Vec3 col = kDark;

    Brush& ink(int f, const Vec3& c) { finish = f; col = c; return *this; }
    uint32_t vert(const Vec3& p, const Vec3& n) {
        SimpleVertex v;
        v.pos = p;
        v.nrm = n;
        v.col = col;
        v.uv[0] = -(float)finish;
        v.uv[1] = p.y;
        mesh->verts.push_back(v);
        return (uint32_t)mesh->verts.size() - 1;
    }
    void tri(uint32_t a, uint32_t b, uint32_t c) { mesh->idx.insert(mesh->idx.end(), { a, b, c }); }
    void quads(uint32_t first, int nu, int nv, bool wrap) {
        const int row = nv + (wrap ? 0 : 1);
        for (int i = 0; i < nu; ++i)
            for (int j = 0; j < nv; ++j) {
                const uint32_t a = first + (uint32_t)(i * row + j), b = first + (uint32_t)(i * row + (j + 1) % row);
                const uint32_t c = a + (uint32_t)row, d = b + (uint32_t)row;
                tri(a, b, d);
                tri(a, d, c);
            }
    }

    // A skin through the sections. Upright: the sections stand across z, as a
    // tank's do; if not, they turn with the way it runs, as a pipe's.
    void sweep(std::vector<Station> s, bool upright = false, int segs = 14, int fine = 4, bool capped = true, const Vec3& high = Vec3(0, 1, 0)) {
        if (s.size() < 2) return;
        std::vector<Station> all;
        const int n = (int)s.size();
        for (Station& k : s) if (k.down < 0.0f) k.down = k.b;
        for (int i = 0; i + 1 < n; ++i) {
            const Station &p = s[(size_t)std::max(i - 1, 0)], &q = s[(size_t)i], &r = s[(size_t)i + 1], &t = s[(size_t)std::min(i + 2, n - 1)];
            const int cut = n == 2 ? 1 : fine;
            for (int k = 0; k < cut; ++k) {
                const float f = (float)k / (float)cut;
                Station m;
                m.at = mix4(p.at, q.at, r.at, t.at, f);
                m.a = std::max(spline(p.a, q.a, r.a, t.a, f), 0.0005f);
                m.b = std::max(spline(p.b, q.b, r.b, t.b, f), 0.0005f);
                m.down = std::max(spline(p.down, q.down, r.down, t.down, f), 0.0005f);
                m.n = lerpf(q.n, r.n, f);
                all.push_back(m);
            }
        }
        all.push_back(s.back());
        const int rows = (int)all.size();
        std::vector<Vec3> pos((size_t)(rows * segs));
        std::vector<Vec3> along((size_t)rows);
        Vec3 up = high;
        for (int i = 0; i < rows; ++i) {
            const Vec3 t = normalizeSafe(all[(size_t)std::min(i + 1, rows - 1)].at - all[(size_t)std::max(i - 1, 0)].at, Vec3(0, 0, 1));
            along[(size_t)i] = t;
            Vec3 side(1, 0, 0), u(0, 1, 0);
            if (!upright) {
                side = normalizeSafe(cross(up, t), std::fabs(t.y) > 0.9f ? Vec3(1, 0, 0) : Vec3(0, 1, 0));
                u = normalizeSafe(cross(t, side), up);
                up = u;                                  // carried along: no twist where it turns over
            }
            const Station& k = all[(size_t)i];
            for (int j = 0; j < segs; ++j) {
                const float w = TWO_PI * (float)j / (float)segs, c = std::cos(w), d = std::sin(w), e = 2.0f / k.n;
                pos[(size_t)(i * segs + j)] = k.at + side * (k.a * powSign(c, e)) + u * ((d > 0.0f ? k.b : k.down) * powSign(d, e));
            }
        }
        const uint32_t first = (uint32_t)mesh->verts.size();
        for (int i = 0; i < rows; ++i)
            for (int j = 0; j < segs; ++j) {
                const Vec3 p = pos[(size_t)(i * segs + j)];
                const Vec3 du = pos[(size_t)(std::min(i + 1, rows - 1) * segs + j)] - pos[(size_t)(std::max(i - 1, 0) * segs + j)];
                const Vec3 dv = pos[(size_t)(i * segs + (j + 1) % segs)] - pos[(size_t)(i * segs + (j + segs - 1) % segs)];
                const Vec3 out = p - all[(size_t)i].at;
                Vec3 nn = normalizeSafe(cross(du, dv), normalizeSafe(out, Vec3(0, 1, 0)));
                if (dot(nn, out) < 0.0f) nn = -nn;
                vert(p, nn);
            }
        quads(first, rows - 1, segs, true);
        if (!capped) return;
        for (int end = 0; end < 2; ++end) {
            const int i = end ? rows - 1 : 0;
            const Vec3 nn = along[(size_t)i] * (end ? 1.0f : -1.0f);
            const uint32_t mid = vert(all[(size_t)i].at, nn);
            for (int j = 0; j < segs; ++j) vert(pos[(size_t)(i * segs + j)], nn);
            for (int j = 0; j < segs; ++j) tri(mid, mid + 1 + (uint32_t)j, mid + 1 + (uint32_t)((j + 1) % segs));
        }
    }
    void pipe(const std::vector<Vec3>& p, float r, int segs = 10, int fine = 5) {
        std::vector<Station> s;
        for (const Vec3& v : p) { Station k; k.at = v; k.a = k.b = r; s.push_back(k); }
        sweep(s, false, segs, fine);
    }
    void rod(const Vec3& a, const Vec3& b, float r, int segs = 10) { pipe({ a, b }, r, segs, 1); }
    // A block with its edges taken off, along a to b.
    void beam(const Vec3& a, const Vec3& b, float half, float high, float n = 5.0f, const Vec3& up = Vec3(0, 1, 0)) {
        Station p, q, r, s;
        p.at = a; s.at = b;
        q.at = lerp(a, b, 0.06f); r.at = lerp(a, b, 0.94f);
        q.a = r.a = half; q.b = r.b = high;
        p.a = s.a = half * 0.86f; p.b = s.b = high * 0.86f;
        p.n = q.n = r.n = s.n = n;
        sweep({ p, q, r, s }, false, 20, 1, true, up);
    }
    void block(const Vec3& c, const Vec3& h, float n = 5.0f) { beam(c - Vec3(0, 0, h.z), c + Vec3(0, 0, h.z), h.x, h.y, n); }
    // An egg: a lamp's shell, a mirror's back.
    void egg(const Vec3& c, const Vec3& h, float n = 2.4f, float blunt = 0.55f) {
        std::vector<Station> s;
        for (int i = 0; i <= 8; ++i) {
            const float t = -1.0f + 0.25f * (float)i, k = std::pow(std::max(1.0f - t * t, 0.0f), blunt);
            Station m;
            m.at = c + Vec3(0, 0, h.z * t);
            m.a = std::max(h.x * k, 0.0008f);
            m.b = std::max(h.y * k, 0.0008f);
            m.n = n;
            s.push_back(m);
        }
        sweep(s, true, 16, 2);
    }

    // A profile (how far along, how far out) turned about an axis.
    void turn(const Vec3& at, const Vec3& axis, const std::vector<Vec2>& p, int segs = 28, bool tread = false) {
        const Vec3 w = normalizeSafe(axis, Vec3(1, 0, 0));
        const Vec3 u = normalizeSafe(cross(std::fabs(w.y) > 0.8f ? Vec3(0, 0, 1) : Vec3(0, 1, 0), w), Vec3(0, 0, 1)), v = cross(w, u);
        const int n = (int)p.size();
        for (int i = 0; i + 1 < n; ++i) {
            const Vec2 d(p[(size_t)i + 1].x - p[(size_t)i].x, p[(size_t)i + 1].y - p[(size_t)i].y);
            const float l = std::sqrt(d.x * d.x + d.y * d.y);
            if (l < 1.0e-6f) continue;
            const Vec2 flat(-d.y / l, d.x / l);
            // Softened towards the neighbour where the bend is a bend and not an edge.
            auto at2 = [&](int a, int b) {
                if (a < 0 || b >= n) return flat;
                const Vec2 e(p[(size_t)b].x - p[(size_t)a].x, p[(size_t)b].y - p[(size_t)a].y);
                const float m = std::sqrt(e.x * e.x + e.y * e.y);
                if (m < 1.0e-6f) return flat;
                const Vec2 f(-e.y / m, e.x / m);
                if (f.x * flat.x + f.y * flat.y < 0.80f) return flat;
                const Vec2 g(f.x + flat.x, f.y + flat.y);
                const float k = std::sqrt(g.x * g.x + g.y * g.y);
                return Vec2(g.x / k, g.y / k);
            };
            const Vec2 n0 = at2(i - 1, i), n1 = at2(i + 1, i + 2);
            const uint32_t first = (uint32_t)mesh->verts.size();
            for (int j = 0; j <= segs; ++j) {
                const float t = TWO_PI * (float)j / (float)segs;
                const Vec3 out = u * std::cos(t) + v * std::sin(t);
                for (int e = 0; e < 2; ++e) {
                    const Vec2& q = p[(size_t)(i + e)];
                    const Vec2& m = e ? n1 : n0;
                    const uint32_t id = vert(at + w * q.x + out * q.y, normalizeSafe(w * m.x + out * m.y, out));
                    if (tread) { mesh->verts[id].uv[0] = t * 0.3f; mesh->verts[id].uv[1] = q.x; }
                }
            }
            quads(first, segs, 1, false);
        }
    }
    // A solid drum: what a cover, a can or a lamp's rim is.
    void drum(const Vec3& a, const Vec3& b, float r, float edge = 0.004f, int segs = 24) {
        const float l = length(b - a);
        turn(a, b - a, { Vec2(0, 0), Vec2(0, r - edge), Vec2(edge, r), Vec2(l - edge, r), Vec2(l, r - edge), Vec2(l, 0) }, segs);
    }

    // A bent sheet with two faces: `f(u, v)`, both 0..1; `in` is where its back
    // looks. The back is drawn in black.
    void sheet(int nu, int nv, const std::function<Vec3(float, float)>& f, const std::function<Vec3(const Vec3&)>& outward, float thick = 0.004f, bool back = true) {
        const Vec3 was = col;
        const int ink0 = finish;
        for (int face = 0; face < (back ? 2 : 1); ++face) {
            if (face) ink(Rough, kBlack);
            const uint32_t first = (uint32_t)mesh->verts.size();
            for (int i = 0; i <= nu; ++i)
                for (int j = 0; j <= nv; ++j) {
                    const float u = (float)i / (float)nu, v = (float)j / (float)nv, e = 0.004f;
                    const Vec3 p = f(u, v);
                    const Vec3 du = f(std::min(u + e, 1.0f), v) - f(std::max(u - e, 0.0f), v), dv = f(u, std::min(v + e, 1.0f)) - f(u, std::max(v - e, 0.0f));
                    Vec3 n = normalizeSafe(cross(du, dv), outward(p));
                    if (dot(n, outward(p)) < 0.0f) n = -n;
                    if (face) vert(p - n * thick, -n); else vert(p, n);
                }
            quads(first, nu, nv, false);
        }
        ink(ink0, was);
    }

    // A flat plate cut to an outline (looking along +x: z to the right, y up),
    // round `mid`, which must see every corner of it.
    void plate(float x, float half, const std::vector<Vec2>& zy, const Vec2& mid) {
        const int n = (int)zy.size();
        for (int s = 0; s < 2; ++s) {
            const float px = x + (s ? half : -half);
            const Vec3 nn((float)(s ? 1 : -1), 0, 0);
            const uint32_t c = vert(Vec3(px, mid.y, mid.x), nn);
            for (const Vec2& p : zy) vert(Vec3(px, p.y, p.x), nn);
            for (int i = 0; i < n; ++i) tri(c, c + 1 + (uint32_t)i, c + 1 + (uint32_t)((i + 1) % n));
        }
        for (int i = 0; i < n; ++i) {
            const Vec2 p = zy[(size_t)i], q = zy[(size_t)((i + 1) % n)];
            Vec3 nn = normalizeSafe(Vec3(0, q.x - p.x, -(q.y - p.y)), Vec3(0, 1, 0));
            if (nn.y * (0.5f * (p.y + q.y) - mid.y) + nn.z * (0.5f * (p.x + q.x) - mid.x) < 0.0f) nn = -nn;
            const uint32_t a = vert(Vec3(x - half, p.y, p.x), nn);
            vert(Vec3(x + half, p.y, p.x), nn);
            vert(Vec3(x - half, q.y, q.x), nn);
            vert(Vec3(x + half, q.y, q.x), nn);
            tri(a, a + 1, a + 3);
            tri(a, a + 3, a + 2);
        }
    }
    // A coil spring round a line.
    void coil(const Vec3& a, const Vec3& b, float r, float wire, float turns) {
        const Vec3 w = normalizeSafe(b - a, Vec3(0, 1, 0)), u = normalizeSafe(cross(w, Vec3(1, 0, 0)), Vec3(0, 0, 1)), v = cross(w, u);
        std::vector<Vec3> p;
        const int n = (int)(turns * 10.0f);
        for (int i = 0; i <= n; ++i) {
            const float t = (float)i / (float)n, k = t * turns * TWO_PI;
            p.push_back(lerp(a, b, t) + (u * std::cos(k) + v * std::sin(k)) * r);
        }
        pipe(p, wire, 6, 1);
    }
};

// One machine being made.
struct Maker {
    std::vector<BikeModel::Piece>& out;
    const VehicleDef& d;
    Brush b;
    float zf, zr, rf, rr, wf, wr;
    Vec3 hubF, hubR, axis, ahead;        // the steering axis, and across it forward

    Maker(std::vector<BikeModel::Piece>& o, const VehicleDef& def) : out(o), d(def) {
        zf = d.axles[0].z; zr = d.axles[1].z;
        rf = d.axles[0].tyreRadius; rr = d.axles[1].tyreRadius;
        wf = d.axles[0].tyreWidth; wr = d.axles[1].tyreWidth;
        hubF = Vec3(0, rf, zf);
        hubR = Vec3(0, rr, zr);
        axis = Vec3(0, std::cos(d.ride.rake), -std::sin(d.ride.rake));
        ahead = Vec3(0, std::sin(d.ride.rake), std::cos(d.ride.rake));
        out.reserve(80);
    }
    int slot(const char* name) const {
        for (size_t i = 0; i < d.parts.size(); ++i) if (d.parts[i].name == name) return (int)i;
        return -1;
    }
    Brush& part(const char* name, BikeModel::On on = BikeModel::On::Body, BikeModel::Light light = BikeModel::Light::None) {
        BikeModel::Piece p;
        p.on = on;
        p.light = light;
        p.part = slot(name);
        out.push_back(std::move(p));
        b.mesh = &out.back().mesh;
        return b;
    }
    // Beside the front wheel: so far out, up the leg, and ahead of it.
    Vec3 leg(float x, float up, float fwd = 0.0f) const { return hubF + Vec3(x, 0, 0) + axis * up + ahead * fwd; }
    static Station st(float x, float y, float z, float a, float up, float down = -1.0f, float n = 2.4f) {
        Station s;
        s.at = Vec3(x, y, z);
        s.a = a; s.b = up; s.down = down; s.n = n;
        return s;
    }

    // ---- wheels ----
    void tyre(float r, float w, float rim) {
        std::vector<Vec2> p;
        const float half = 0.5f * w, crown = std::min(half * 0.92f, 0.45f * r);
        p.push_back(Vec2(-0.38f * w, rim));
        p.push_back(Vec2(-0.44f * w, rim + 0.25f * (r - crown - rim)));
        p.push_back(Vec2(-0.49f * w, rim + 0.70f * (r - crown - rim)));
        for (int i = 0; i <= 14; ++i) {
            const float t = PI * (float)i / 14.0f;
            p.push_back(Vec2(-half * std::cos(t), r - crown + crown * std::sin(t)));
        }
        p.push_back(Vec2(0.49f * w, rim + 0.70f * (r - crown - rim)));
        p.push_back(Vec2(0.44f * w, rim + 0.25f * (r - crown - rim)));
        p.push_back(Vec2(0.38f * w, rim));
        b.ink(Rubber, Vec3(0.024f, 0.024f, 0.025f)).turn(Vec3(), Vec3(1, 0, 0), p, 56, true);
    }
    void rim(float r, float w, int f, const Vec3& c) {
        b.ink(f, c).turn(Vec3(), Vec3(1, 0, 0), {                    // outside, facing the tyre and out
            Vec2(-0.36f * w, r - 0.016f), Vec2(-0.40f * w, r + 0.002f), Vec2(-0.37f * w, r + 0.006f), Vec2(-0.33f * w, r), Vec2(0.33f * w, r),
            Vec2(0.37f * w, r + 0.006f), Vec2(0.40f * w, r + 0.002f), Vec2(0.36f * w, r - 0.016f) }, 56);
        b.turn(Vec3(), Vec3(1, 0, 0), {                              // inside, facing the hub
            Vec2(0.36f * w, r - 0.016f), Vec2(0.30f * w, r - 0.022f), Vec2(0.12f * w, r - 0.034f), Vec2(-0.12f * w, r - 0.034f), Vec2(-0.30f * w, r - 0.022f), Vec2(-0.36f * w, r - 0.016f) }, 56);
    }
    void brakeDisc(float x, float r0, float r1, const Vec3& hat, float hubR0) {
        b.ink(Disc, kSteel);
        b.turn(Vec3(x, 0, 0), Vec3(1, 0, 0), { Vec2(-0.0024f, r0), Vec2(-0.0024f, r1), Vec2(0.0024f, r1), Vec2(0.0024f, r0) }, 56);
        b.turn(Vec3(x, 0, 0), Vec3(1, 0, 0), { Vec2(0.0024f, r0), Vec2(-0.0024f, r0) }, 56);
        b.ink(Satin, hat);
        for (int i = 0; i < 6; ++i) {
            const float t = TWO_PI * (float)i / 6.0f;
            const Vec3 out2(0, std::sin(t), std::cos(t));
            b.beam(Vec3(x, 0, 0) + out2 * hubR0, Vec3(x, 0, 0) + out2 * (r0 + 0.008f), 0.013f, 0.0035f, 4.0f, Vec3(1, 0, 0));
        }
        b.drum(Vec3(x - 0.004f, 0, 0), Vec3(x + 0.004f, 0, 0), hubR0 + 0.012f, 0.002f);
    }
    void spokes(int n, float r0, float r1, float wide, float deep, bool forked, int f, const Vec3& c, float w) {
        b.ink(f, c);
        for (int i = 0; i < n; ++i)
            for (int s = forked ? -1 : 0; s <= (forked ? 1 : 0); s += 2) {
                const float t = TWO_PI * (float)i / (float)n, e = t + (float)s * 0.21f;
                const Vec3 from = Vec3(0, std::sin(t + 0.10f * (float)s), std::cos(t + 0.10f * (float)s)) * r0, to = Vec3(0, std::sin(e), std::cos(e)) * r1;
                Station p, q, m;
                p.at = from; m.at = lerp(from, to, 0.55f); q.at = to;
                p.a = wide * 1.25f; m.a = wide * 0.85f; q.a = wide * 1.15f;
                p.b = deep; m.b = deep * 0.75f; q.b = std::min(deep * 1.1f, 0.30f * w);
                p.n = q.n = m.n = 3.5f;
                b.sweep({ p, m, q }, false, 12, 3, false, Vec3(1, 0, 0));
                if (!forked) break;
            }
    }

    // ---- small things all of them have ----
    void indicator(const char* name, float x, float y, float z, BikeModel::On on, bool round, const Vec3& from) {
        part(name, on).ink(Satin, kBlack).rod(from, Vec3(x, y, z), 0.006f, 8);
        if (round) b.ink(Chrome, kSteel).egg(Vec3(x, y, z - 0.006f), Vec3(0.030f, 0.030f, 0.032f)); else b.egg(Vec3(x, y, z), Vec3(0.036f, 0.013f, 0.018f));
        const float s = z > 0.0f ? 1.0f : -1.0f;
        part(name, on, BikeModel::Light::Indicator).ink(Lens, kAmber);
        if (round) b.egg(Vec3(x, y, z + s * 0.012f), Vec3(0.025f, 0.025f, 0.026f)); else b.egg(Vec3(x, y, z + s * 0.007f), Vec3(0.031f, 0.0095f, 0.016f));
    }
    void mirror(const char* name, const Vec3& from, const Vec3& elbow, const Vec3& at, const Vec3& half, BikeModel::On on, int f, const Vec3& c) {
        part(name, on).ink(f, c).pipe({ from, elbow, at + Vec3(0, -0.3f * half.y, 0.01f) }, 0.006f, 8);
        b.egg(at + Vec3(0, 0, 0.008f), Vec3(half.x, half.y, 0.022f), 2.8f, 0.42f);
        Station p, q;
        p.at = at + Vec3(0, 0, -0.0145f); q.at = at + Vec3(0, 0, -0.010f);
        p.a = q.a = half.x * 0.80f; p.b = q.b = half.y * 0.78f; p.n = q.n = 2.8f;
        b.ink(Chrome, Vec3(0.75f, 0.78f, 0.80f)).sweep({ p, q }, true, 20);
    }
    void grips(float x, float y, float z, const Vec3& inwards, float len) {
        for (int s = -1; s <= 1; s += 2) {
            const Vec3 tip((float)s * x, y, z), in = Vec3((float)s * inwards.x, inwards.y, inwards.z);
            const Vec3 root = tip + normalizeSafe(in, Vec3(1, 0, 0)) * len;
            b.ink(Rough, kBlack).rod(tip, root, 0.0165f, 12);
            b.ink(Satin, kDark).rod(tip - normalizeSafe(in, Vec3(1, 0, 0)) * 0.018f, tip, 0.017f, 12);
            // The switches, and a lever ahead of the fingers.
            const Vec3 sw = root + normalizeSafe(in, Vec3(1, 0, 0)) * 0.022f;
            b.ink(Satin, kBlack).block(sw, Vec3(0.022f, 0.022f, 0.024f), 3.0f);
            b.ink(Metal, kGrey).pipe({ sw + Vec3(0, 0, 0.03f), lerp(sw, tip, 0.35f) + Vec3(0, -0.004f, 0.062f), tip + Vec3(0, -0.006f, 0.050f) }, 0.0055f, 8);
        }
    }
    void legs(float x, float outer, float inner, float split, float top, const Vec3& high, int hf, const Vec3& low, int lf) {
        part("fork", BikeModel::On::Fork);
        for (int s = -1; s <= 1; s += 2) {
            b.ink(hf, high).rod(leg((float)s * x, split), leg((float)s * x, top), outer, 16);
            b.ink(Satin, kBlack).rod(leg((float)s * x, top), leg((float)s * x, top + 0.012f), outer * 0.8f, 12);
        }
        part("fork", BikeModel::On::Slider);
        for (int s = -1; s <= 1; s += 2) {
            b.ink(lf, low).rod(leg((float)s * x, 0.02f), leg((float)s * x, split + 0.10f), inner, 16);
            b.ink(Satin, kDark).beam(leg((float)s * x, -0.03f), leg((float)s * x, 0.06f), inner * 1.15f, inner * 1.35f, 3.0f, Vec3(0, 0, 1));
        }
        b.ink(Metal, kGrey).rod(hubF - Vec3(x + 0.028f, 0, 0), hubF + Vec3(x + 0.028f, 0, 0), 0.011f, 12);
    }
    void caliper(float x, float r, float lag) {      // on the slider, behind the leg
        const Vec3 out2 = normalizeSafe(axis * 0.55f - ahead * lag, Vec3(0, 0, -1));
        const Vec3 c = hubF + Vec3(x, 0, 0) + out2 * r;
        const Vec3 t = normalizeSafe(cross(out2, Vec3(1, 0, 0)), Vec3(0, 1, 0));
        b.beam(c - t * 0.052f, c + t * 0.052f, 0.027f, 0.030f, 4.0f, out2);
    }
    void fender(const char* name, BikeModel::On on, const Vec3& hub, float r, float half, float from, float to, float skirt, int f, const Vec3& c) {
        part(name, on).ink(f, c).sheet(26, 12, [=](float u, float v) {
            const float a = lerpf(from, to, u), w = 2.0f * v - 1.0f;
            const float ends = std::sqrt(std::max(1.0f - std::pow(std::fabs(2.0f * u - 1.0f), 6.0f), 0.0f));
            const float k = half * lerpf(0.72f, 1.0f, ends), down = skirt * std::pow(std::fabs(w), 2.6f) * lerpf(0.5f, 1.0f, ends);
            return hub + Vec3(k * std::sin(1.35f * w) / std::sin(1.35f), 0, 0) + Vec3(0, std::sin(a), std::cos(a)) * (r - down);
        }, [=](const Vec3& p) { return normalizeSafe(Vec3((p.x - hub.x) * 1.4f, p.y - hub.y, p.z - hub.z), Vec3(0, 1, 0)); });
    }
    // The side stand on the left: folded back, and out to where the road is
    // when it leans on it.
    void sideStand(const Vec3& root, float len) {
        const float lean = 11.0f * DEG2RAD;
        for (int way = 1; way <= 2; ++way) {
            part("frame");
            out.back().stand = way;
            const float x = root.x - 0.30f * len;
            const Vec3 foot = way == 1 ? root + Vec3(-0.04f, -0.05f, -len) : Vec3(x - 0.10f, -(x - 0.10f) * std::tan(lean) + 0.004f, root.z + 0.06f);
            b.ink(Satin, kBlack).pipe({ root, lerp(root, foot, 0.5f) + Vec3(-0.008f, 0, 0), foot }, 0.0095f, 10);
            b.beam(foot + Vec3(-0.012f, 0, -0.03f), foot + Vec3(-0.012f, 0, 0.03f), 0.022f, 0.004f, 4.0f);
        }
    }
    void plateHolder(const char* name, float y, float z, float tilt, const Vec3& root) {
        part(name).ink(Rough, kBlack).beam(root, Vec3(0, y + 0.02f, z + 0.016f), 0.040f, 0.006f, 4.0f, Vec3(0, 0, 1));
        b.ink(Rough, Vec3(0.55f, 0.56f, 0.55f)).beam(Vec3(0, y + 0.065f, z + 0.004f + tilt), Vec3(0, y - 0.065f, z - 0.004f - tilt), 0.088f, 0.0018f, 6.0f, Vec3(0, 0, 1));
    }
    void chainRun(float x, const Vec3& front, float rFront, const Vec3& rear, float rRear, float half) {
        // Both runs, straight between the sprockets, and round them.
        std::vector<Station> s;
        auto add = [&](const Vec3& c, float r, float a0, float a1, int n) {
            for (int i = 0; i <= n; ++i) {
                const float a = lerpf(a0, a1, (float)i / (float)n);
                Station k;
                k.at = Vec3(x, c.y + r * std::sin(a), c.z + r * std::cos(a));
                k.a = half; k.b = 0.0075f; k.n = 4.0f;
                s.push_back(k);
            }
        };
        add(front, rFront, HALF_PI, -HALF_PI, 8);
        add(rear, rRear, 1.5f * PI, HALF_PI, 14);
        s.push_back(s.front());
        b.sweep(s, false, 8, 1, false, Vec3(0, 1, 0));
    }
};

// ------------------------------------------------------------ the sport one --
void sport(Maker& m) {
    Brush& b = m.b;
    using On = BikeModel::On;
    using Light = BikeModel::Light;
    const auto st = [](float x, float y, float z, float a, float up, float down = -1.0f, float n = 2.4f) { return Maker::st(x, y, z, a, up, down, n); };

    // ---- wheels: five forked spokes, two discs in front ----
    m.part("", On::WheelFront);
    m.tyre(m.rf, m.wf, 0.218f);
    m.rim(0.218f, m.wf, Satin, kBlack);
    m.spokes(5, 0.034f, 0.196f, 0.010f, 0.016f, true, Satin, kBlack, m.wf);
    b.ink(Satin, kBlack).drum(Vec3(-0.052f, 0, 0), Vec3(0.052f, 0, 0), 0.036f);
    for (float x : { -0.062f, 0.062f }) m.brakeDisc(x, 0.122f, 0.158f, kGold, 0.045f);
    m.part("", On::WheelRear);
    m.tyre(m.rr, m.wr, 0.218f);
    m.rim(0.218f, m.wr, Satin, kBlack);
    m.spokes(5, 0.040f, 0.196f, 0.011f, 0.020f, true, Satin, kBlack, m.wr);
    b.ink(Satin, kBlack).drum(Vec3(-0.085f, 0, 0), Vec3(0.075f, 0, 0), 0.042f);
    m.brakeDisc(0.082f, 0.075f, 0.110f, kDark, 0.040f);
    b.ink(Metal, kAlloy).turn(Vec3(-0.115f, 0, 0), Vec3(1, 0, 0), { Vec2(-0.003f, 0.045f), Vec2(-0.003f, 0.101f), Vec2(0.003f, 0.101f), Vec2(0.003f, 0.045f) }, 44);

    // ---- frame: two spars from the head to the pivot ----
    m.part("frame").ink(Metal, Vec3(0.30f, 0.31f, 0.33f));
    for (int s = -1; s <= 1; s += 2) {
        const float x = (float)s;
        b.sweep({ st(x * 0.045f, 0.83f, 0.37f, 0.020f, 0.050f, -1, 4), st(x * 0.125f, 0.775f, 0.25f, 0.018f, 0.055f, -1, 4), st(x * 0.150f, 0.70f, 0.04f, 0.018f, 0.055f, -1, 4),
                  st(x * 0.142f, 0.60f, -0.13f, 0.020f, 0.050f, -1, 4), st(x * 0.128f, 0.44f, -0.185f, 0.022f, 0.045f, -1, 4), st(x * 0.120f, 0.33f, -0.17f, 0.020f, 0.035f, -1, 4) }, false, 16, 5);
        b.ink(Satin, kBlack).pipe({ Vec3(x * 0.125f, 0.64f, -0.16f), Vec3(x * 0.10f, 0.74f, -0.35f), Vec3(x * 0.055f, 0.83f, -0.66f) }, 0.013f);
        b.ink(Metal, Vec3(0.30f, 0.31f, 0.33f));
    }
    b.ink(Metal, Vec3(0.30f, 0.31f, 0.33f)).rod(m.leg(0, 0.50f, -0.036f), m.leg(0, 0.66f, -0.036f), 0.040f, 18);
    b.ink(Satin, kDark).rod(Vec3(-0.13f, 0.345f, -0.18f), Vec3(0.13f, 0.345f, -0.18f), 0.016f);

    // ---- engine: four in line, leaning forward ----
    m.part("engine").ink(Metal, Vec3(0.13f, 0.135f, 0.14f)).block(Vec3(0, 0.375f, 0.05f), Vec3(0.165f, 0.085f, 0.215f), 5.0f);
    b.beam(Vec3(0, 0.43f, 0.12f), Vec3(0, 0.585f, 0.21f), 0.185f, 0.085f, 6.0f, Vec3(0, 0, 1));
    b.ink(Metal, kGrey);
    for (int i = 0; i < 5; ++i) b.beam(Vec3(0, 0.455f + 0.020f * (float)i, 0.135f + 0.0116f * (float)i), Vec3(0, 0.462f + 0.020f * (float)i, 0.139f + 0.0116f * (float)i), 0.190f, 0.090f, 6.0f, Vec3(0, 0, 1));
    b.ink(Satin, kBlack).beam(Vec3(0, 0.585f, 0.21f), Vec3(0, 0.625f, 0.233f), 0.178f, 0.070f, 5.0f, Vec3(0, 0, 1));
    b.ink(Metal, Vec3(0.24f, 0.22f, 0.18f)).drum(Vec3(0.16f, 0.37f, -0.02f), Vec3(0.205f, 0.37f, -0.02f), 0.083f, 0.012f);
    b.drum(Vec3(-0.20f, 0.375f, 0.135f), Vec3(-0.16f, 0.375f, 0.135f), 0.070f, 0.012f);
    b.ink(Satin, kDark).drum(Vec3(0.205f, 0.37f, -0.02f), Vec3(0.210f, 0.37f, -0.02f), 0.050f, 0.003f);
    b.block(Vec3(-0.165f, 0.355f, -0.13f), Vec3(0.022f, 0.055f, 0.070f), 3.5f);

    m.part("exhaust").ink(Metal, Vec3(0.44f, 0.36f, 0.28f));
    for (int i = 0; i < 4; ++i) {
        const float x = -0.126f + 0.084f * (float)i;
        b.pipe({ Vec3(x, 0.535f, 0.255f), Vec3(x, 0.52f, 0.325f), Vec3(x * 0.92f, 0.40f, 0.365f), Vec3(x * 0.62f, 0.255f, 0.29f), Vec3(x * 0.32f, 0.205f, 0.12f) }, 0.0185f, 12);
    }
    b.pipe({ Vec3(0.0f, 0.205f, 0.13f), Vec3(0.02f, 0.200f, -0.06f), Vec3(0.09f, 0.225f, -0.20f), Vec3(0.165f, 0.31f, -0.30f), Vec3(0.170f, 0.37f, -0.36f) }, 0.028f, 14);
    b.ink(Metal, Vec3(0.17f, 0.175f, 0.18f)).sweep({ st(0.170f, 0.365f, -0.345f, 0.030f, 0.032f), st(0.172f, 0.382f, -0.39f, 0.050f, 0.062f), st(0.175f, 0.425f, -0.55f, 0.054f, 0.070f), st(0.178f, 0.462f, -0.69f, 0.050f, 0.064f) }, false, 22, 4);
    b.ink(Satin, kBlack).sweep({ st(0.178f, 0.462f, -0.688f, 0.052f, 0.066f), st(0.179f, 0.472f, -0.725f, 0.040f, 0.050f) }, false, 22);
    b.ink(Recess, kBlack).sweep({ st(0.179f, 0.4715f, -0.724f, 0.026f, 0.034f), st(0.179f, 0.4722f, -0.7265f, 0.026f, 0.034f) }, false, 18);

    // ---- what turns ----
    m.legs(0.103f, 0.0285f, 0.0205f, 0.235f, 0.60f, kGold, Metal, kSteel, Chrome);
    b.ink(Satin, kDark);
    for (float x : { -0.066f, 0.066f }) m.caliper(x, 0.142f, 0.85f);
    m.part("fork", On::Fork).ink(Metal, kDark);
    b.beam(m.leg(-0.135f, 0.455f), m.leg(0.135f, 0.455f), 0.034f, 0.016f, 4.0f, m.axis);
    b.beam(m.leg(-0.132f, 0.585f), m.leg(0.132f, 0.585f), 0.034f, 0.009f, 4.0f, m.axis);
    b.drum(m.leg(0, 0.585f, -0.036f), m.leg(0, 0.606f, -0.036f), 0.017f);
    m.part("handlebar", On::Fork).ink(Satin, kBlack);
    const Vec3 grip = m.d.ride.grip;
    for (int s = -1; s <= 1; s += 2) b.rod(m.leg((float)s * 0.103f, 0.565f), Vec3((float)s * (grip.x - 0.07f), grip.y + 0.004f, grip.z + 0.018f), 0.011f);
    m.grips(grip.x + 0.045f, grip.y - 0.008f, grip.z - 0.012f, Vec3(-1.0f, 0.10f, 0.22f), 0.125f);
    m.fender("fender_front", On::Slider, m.hubF, m.rf + 0.022f, 0.069f, 0.62f, 2.45f, 0.085f, Paint, kWhite);
    b.ink(Satin, kBlack);
    for (int s = -1; s <= 1; s += 2) b.beam(m.leg((float)s * 0.078f, 0.17f), m.leg((float)s * 0.074f, 0.27f, 0.02f), 0.024f, 0.004f, 3.0f, Vec3(1, 0, 0));

    // ---- the rear ----
    m.part("swing_arm", On::Arm).ink(Metal, Vec3(0.30f, 0.31f, 0.33f));
    for (int s = -1; s <= 1; s += 2) {
        const float x = (float)s;
        b.sweep({ st(x * 0.085f, 0.350f, -0.165f, 0.022f, 0.032f, -1, 4), st(x * 0.105f, 0.365f, -0.33f, 0.020f, 0.042f, 0.030f, 4), st(x * 0.128f, 0.340f, -0.53f, 0.016f, 0.034f, 0.026f, 4), st(x * 0.130f, 0.318f, -0.735f, 0.015f, 0.026f, -1, 4) }, false, 16, 4);
    }
    b.beam(Vec3(-0.10f, 0.365f, -0.29f), Vec3(0.10f, 0.365f, -0.29f), 0.055f, 0.026f, 4.0f);
    b.ink(Metal, kGrey).rod(m.hubR - Vec3(0.15f, 0, 0), m.hubR + Vec3(0.15f, 0, 0), 0.013f);
    b.ink(Satin, kDark).block(Vec3(0.090f, 0.275f, -0.60f), Vec3(0.022f, 0.022f, 0.040f), 3.5f);
    b.ink(Satin, kRed).coil(Vec3(0, 0.37f, -0.235f), Vec3(0, 0.585f, -0.19f), 0.031f, 0.0055f, 6.0f);
    b.ink(Metal, kGrey).rod(Vec3(0, 0.36f, -0.237f), Vec3(0, 0.60f, -0.187f), 0.018f);
    m.part("chain", On::Arm).ink(Metal, Vec3(0.26f, 0.24f, 0.20f));
    m.chainRun(-0.115f, Vec3(0, 0.355f, -0.13f), 0.040f, m.hubR, 0.101f, 0.0085f);

    // ---- what it wears ----
    m.part("tank").ink(Paint, kWhite).sweep({ st(0, 0.80f, -0.135f, 0.050f, 0.012f, 0.030f), st(0, 0.805f, -0.105f, 0.085f, 0.045f, 0.055f), st(0, 0.82f, -0.02f, 0.115f, 0.085f, 0.075f, 2.6f),
        st(0, 0.83f, 0.09f, 0.152f, 0.108f, 0.080f, 2.7f), st(0, 0.832f, 0.20f, 0.163f, 0.103f, 0.080f, 2.8f), st(0, 0.830f, 0.30f, 0.135f, 0.070f, 0.070f, 2.6f), st(0, 0.825f, 0.365f, 0.075f, 0.030f, 0.040f) }, true, 32, 6);
    b.ink(Satin, kBlack).drum(Vec3(0, 0.926f, 0.17f), Vec3(0, 0.944f, 0.166f), 0.038f, 0.005f);
    b.ink(Metal, kGrey).drum(Vec3(0, 0.943f, 0.166f), Vec3(0, 0.9465f, 0.1655f), 0.022f, 0.002f);
    m.part("seat").ink(Hide, kBlack).sweep({ st(0, 0.795f, -0.475f, 0.120f, 0.030f, 0.020f, 3), st(0, 0.790f, -0.42f, 0.135f, 0.034f, 0.035f, 3), st(0, 0.785f, -0.28f, 0.120f, 0.030f, 0.040f, 3), st(0, 0.795f, -0.16f, 0.080f, 0.030f, 0.040f, 2.6f), st(0, 0.805f, -0.10f, 0.060f, 0.020f, 0.03f) }, true, 26, 5);
    m.part("tail").ink(Paint, kWhite).sweep({ st(0, 0.77f, -0.42f, 0.125f, 0.020f, 0.045f, 3), st(0, 0.80f, -0.50f, 0.128f, 0.050f, 0.055f, 3), st(0, 0.845f, -0.66f, 0.100f, 0.050f, 0.045f, 2.8f), st(0, 0.880f, -0.82f, 0.066f, 0.030f, 0.026f, 2.6f), st(0, 0.900f, -0.905f, 0.036f, 0.012f, 0.012f) }, true, 28, 6);
    b.ink(Hide, kBlack).sweep({ st(0, 0.855f, -0.53f, 0.085f, 0.018f, 0.02f, 3), st(0, 0.872f, -0.60f, 0.090f, 0.035f, 0.02f, 3), st(0, 0.895f, -0.74f, 0.062f, 0.026f, 0.02f, 3), st(0, 0.905f, -0.80f, 0.030f, 0.012f, 0.02f, 3) }, true, 22, 4);
    m.plateHolder("tail", 0.70f, -0.88f, 0.02f, Vec3(0, 0.865f, -0.79f));
    m.sideStand(Vec3(-0.13f, 0.27f, -0.13f), 0.26f);

    m.part("nose").ink(Paint, kWhite).sweep({ st(0, 0.87f, 0.50f, 0.205f, 0.075f, 0.105f, 2.7f), st(0, 0.875f, 0.62f, 0.198f, 0.072f, 0.120f, 2.7f), st(0, 0.868f, 0.76f, 0.160f, 0.056f, 0.110f, 2.6f), st(0, 0.848f, 0.87f, 0.105f, 0.038f, 0.080f, 2.5f), st(0, 0.825f, 0.94f, 0.045f, 0.018f, 0.040f) }, true, 32, 6, false);
    b.ink(Recess, kBlack).sweep({ st(0, 0.87f, 0.500f, 0.200f, 0.072f, 0.102f, 2.7f), st(0, 0.87f, 0.503f, 0.200f, 0.072f, 0.102f, 2.7f) }, true, 32);
    b.ink(Recess, kBlack).egg(Vec3(0, 0.775f, 0.875f), Vec3(0.050f, 0.022f, 0.045f), 3.0f);
    m.part("nose").ink(Satin, kBlack).beam(Vec3(0, 0.945f, 0.515f), Vec3(0, 0.965f, 0.535f), 0.088f, 0.040f, 4.0f, Vec3(0, 1, 0.8f));       // the dash
    b.ink(Lens, Vec3(0.02f, 0.05f, 0.07f)).beam(Vec3(0, 0.966f, 0.508f), Vec3(0, 0.970f, 0.512f), 0.072f, 0.030f, 5.0f, Vec3(0, 1, 0.8f));
    for (int s = -1; s <= 1; s += 2) {
        const char* lamp = s < 0 ? "head_lamp_l" : "head_lamp_r";
        const float x = (float)s;
        m.part(lamp).ink(Recess, kBlack).sweep({ st(x * 0.040f, 0.842f, 0.915f, 0.012f, 0.012f), st(x * 0.080f, 0.853f, 0.878f, 0.022f, 0.022f), st(x * 0.130f, 0.866f, 0.818f, 0.022f, 0.018f), st(x * 0.166f, 0.880f, 0.745f, 0.014f, 0.010f) }, false, 14, 4);
        m.part(lamp, On::Body, Light::Head).ink(Optic, Vec3(0.95f, 0.97f, 1.0f)).sweep({ st(x * 0.046f, 0.842f, 0.923f, 0.008f, 0.006f), st(x * 0.083f, 0.853f, 0.888f, 0.016f, 0.012f), st(x * 0.126f, 0.864f, 0.836f, 0.016f, 0.010f), st(x * 0.158f, 0.878f, 0.772f, 0.008f, 0.005f) }, false, 14, 4);
        m.mirror(s < 0 ? "mirror_l" : "mirror_r", Vec3(x * 0.175f, 0.925f, 0.66f), Vec3(x * 0.235f, 0.985f, 0.655f), Vec3(x * 0.290f, 1.020f, 0.62f), Vec3(0.066f, 0.034f, 0.03f), On::Body, Satin, kBlack);
        m.indicator(s < 0 ? "indicator_f_l" : "indicator_f_r", x * 0.262f, 0.795f, 0.66f, On::Body, false, Vec3(x * 0.19f, 0.80f, 0.655f));
        m.indicator(s < 0 ? "indicator_r_l" : "indicator_r_r", x * 0.120f, 0.772f, -0.835f, On::Body, false, Vec3(x * 0.03f, 0.775f, -0.835f));

        // The flank: from the nose down over the engine, open behind it.
        auto flank = [x](float u, float v) {
            const float z = lerpf(0.660f, lerpf(-0.115f, -0.300f, v * v), u);
            const float top = lerpf(0.835f, 0.690f, u), low = lerpf(0.700f, 0.245f, smoothstep01(clampf(u * 2.1f, 0.0f, 1.0f)));
            const float y = lerpf(top, low, v);
            const float round = std::sin(PI * clampf(0.10f + 0.86f * v, 0.0f, 1.0f));
            const float out2 = lerpf(0.175f, 0.190f, u) + 0.055f * round * std::sin(PI * (0.25f + 0.6f * u)) - 0.105f * std::pow(v, 3.0f) * smoothstep01(u * 1.6f);
            return Vec3(x * out2, y, z);
        };
        m.part(s < 0 ? "fairing_l" : "fairing_r").ink(Paint, kWhite).sheet(26, 16, flank, [x](const Vec3&) { return Vec3(x, 0, 0); });
        // Two slots the hot air leaves by, and a dark blade across the paint.
        for (int k = 0; k < 2; ++k) {
            const float u0 = 0.50f + 0.17f * (float)k;
            b.ink(Recess, kBlack).sheet(6, 8, [=](float u, float v) { return flank(u0 + 0.075f * u + 0.09f * v, 0.22f + 0.40f * v) + Vec3(x * 0.0022f, 0, 0); }, [x](const Vec3&) { return Vec3(x, 0, 0); }, 0.0f, false);
        }
        b.ink(Satin, kBlack).sheet(20, 3, [=](float u, float v) { return flank(0.06f + 0.86f * u, lerpf(0.72f, 0.97f, v) - 0.10f * (1.0f - u) * (1.0f - v)) + Vec3(x * 0.0022f, 0, 0); }, [x](const Vec3&) { return Vec3(x, 0, 0); }, 0.0f, false);

        m.part(s < 0 ? "peg_l" : "peg_r").ink(Metal, kGrey).rod(Vec3(x * 0.155f, 0.40f, -0.33f), Vec3(x * 0.262f, 0.40f, -0.335f), 0.0115f, 12);
        b.ink(Metal, kDark).plate(x * 0.148f, 0.005f, { Vec2(-0.20f, 0.47f), Vec2(-0.20f, 0.38f), Vec2(-0.29f, 0.36f), Vec2(-0.355f, 0.38f), Vec2(-0.355f, 0.42f), Vec2(-0.27f, 0.49f) }, Vec2(-0.27f, 0.42f));
        b.ink(Metal, kGrey).pipe({ Vec3(x * 0.165f, 0.395f, -0.31f), Vec3(x * 0.170f, 0.375f, -0.22f), Vec3(x * 0.185f, 0.375f, -0.165f), Vec3(x * 0.225f, 0.375f, -0.16f) }, 0.0055f, 8);
    }
    m.part("windscreen");
    m.out.back().glass = true;
    b.ink(Lens, Vec3(0.05f, 0.055f, 0.06f)).sheet(14, 14, [](float u, float v) {
        const float w = 2.0f * u - 1.0f, wide = lerpf(0.150f, 0.095f, v * v);
        return Vec3(wide * std::sin(1.25f * w) / std::sin(1.25f), lerpf(0.925f, 1.105f, v) - 0.040f * w * w * (0.4f + v), lerpf(0.770f, 0.535f, v) - 0.085f * w * w + 0.035f * std::sin(PI * v));
    }, [](const Vec3&) { return Vec3(0, 0.7f, 0.7f); }, 0.0f, false);
    m.part("belly").ink(Paint, kWhite).sheet(22, 18, [](float u, float v) {
        const float z = lerpf(0.36f, -0.27f, u), a = lerpf(-1.62f, 1.62f, v), k = lerpf(0.72f, 1.0f, smoothstep01(u * 3.0f)) * lerpf(1.0f, 0.86f, smoothstep01(u * 2.0f - 1.0f));
        return Vec3(0.158f * k * std::sin(a), 0.262f - 0.112f * k * std::max(std::cos(a), -0.06f) + 0.035f * (1.0f - smoothstep01(u * 3.5f)), z);
    }, [](const Vec3& p) { return normalizeSafe(Vec3(p.x, p.y - 0.27f, 0), Vec3(0, -1, 0)); });
    m.part("radiator").ink(Rough, kBlack).beam(Vec3(0, 0.44f, 0.395f), Vec3(0, 0.68f, 0.445f), 0.170f, 0.018f, 8.0f, Vec3(0, 0, 1));
    b.ink(Metal, kGrey);
    for (int i = 0; i < 15; ++i) b.beam(Vec3(-0.150f, 0.462f + 0.0142f * (float)i, 0.418f + 0.0030f * (float)i), Vec3(0.150f, 0.462f + 0.0142f * (float)i, 0.418f + 0.0030f * (float)i), 0.003f, 0.0020f, 4.0f);
    m.part("tail_lamp", On::Body, Light::Tail).ink(Ruby, kRed).sweep({ st(-0.052f, 0.892f, -0.885f, 0.014f, 0.007f), st(0, 0.890f, -0.915f, 0.014f, 0.010f), st(0.052f, 0.892f, -0.885f, 0.014f, 0.007f) }, false, 12, 5);
}

// ---------------------------------------------------------- the heavy twin ---
void cruiser(Maker& m) {
    Brush& b = m.b;
    using On = BikeModel::On;
    using Light = BikeModel::Light;
    const auto st = [](float x, float y, float z, float a, float up, float down = -1.0f, float n = 2.4f) { return Maker::st(x, y, z, a, up, down, n); };

    for (int w = 0; w < 2; ++w) {
        const float r = w ? m.rr : m.rf, wide = w ? m.wr : m.wf, rim = 0.226f;
        m.part("", w ? On::WheelRear : On::WheelFront);
        m.tyre(r, wide, rim);
        m.rim(rim, wide, Chrome, kSteel);
        b.ink(Chrome, kSteel).drum(Vec3(-0.060f, 0, 0), Vec3(0.060f, 0, 0), 0.030f, 0.006f);
        for (float x : { -0.050f, 0.050f }) b.drum(Vec3(x - 0.004f, 0, 0), Vec3(x + 0.004f, 0, 0), 0.044f, 0.002f);
        // Forty wires, crossed over one another, every other one from the other flange.
        for (int i = 0; i < 40; ++i) {
            const float a = TWO_PI * (float)i / 40.0f, lean = (i / 2) % 2 ? 0.42f : -0.42f, x = i % 2 ? 0.047f : -0.047f;
            b.rod(Vec3(x, 0.041f * std::sin(a + lean), 0.041f * std::cos(a + lean)), Vec3(0.18f * x, (rim - 0.028f) * std::sin(a), (rim - 0.028f) * std::cos(a)), 0.0019f, 5);
        }
        m.brakeDisc(w ? 0.090f : -0.072f, 0.098f, 0.146f, kSteel, 0.040f);
        if (w) b.ink(Satin, kBlack).turn(Vec3(-0.13f, 0, 0), Vec3(1, 0, 0), { Vec2(-0.014f, 0.05f), Vec2(-0.014f, 0.112f), Vec2(0.014f, 0.112f), Vec2(0.014f, 0.05f) }, 44);
    }

    // ---- frame: a cradle of tubes ----
    m.part("frame").ink(Satin, kBlack);
    for (int s = -1; s <= 1; s += 2) {
        const float x = (float)s;
        b.pipe({ Vec3(x * 0.030f, 0.76f, 0.46f), Vec3(x * 0.075f, 0.58f, 0.475f), Vec3(x * 0.125f, 0.27f, 0.445f), Vec3(x * 0.135f, 0.16f, 0.34f), Vec3(x * 0.135f, 0.145f, 0.05f), Vec3(x * 0.135f, 0.155f, -0.28f), Vec3(x * 0.130f, 0.27f, -0.42f), Vec3(x * 0.125f, 0.50f, -0.46f), Vec3(x * 0.105f, 0.60f, -0.40f), Vec3(x * 0.050f, 0.68f, -0.05f), Vec3(x * 0.030f, 0.81f, 0.42f) }, 0.0165f, 12, 6);
        b.pipe({ Vec3(x * 0.125f, 0.50f, -0.46f), Vec3(x * 0.145f, 0.60f, -0.68f), Vec3(x * 0.145f, 0.585f, -0.98f) }, 0.014f, 10);
    }
    b.rod(m.leg(0, 0.46f, -0.045f), m.leg(0, 0.66f, -0.045f), 0.034f, 18);

    // ---- engine: two finned cylinders in a V over a round case ----
    m.part("engine").ink(Metal, Vec3(0.46f, 0.46f, 0.45f));
    b.drum(Vec3(-0.095f, 0.335f, 0.10f), Vec3(0.105f, 0.335f, 0.10f), 0.142f, 0.018f, 40);
    b.block(Vec3(0, 0.27f, 0.09f), Vec3(0.090f, 0.095f, 0.185f), 4.0f);
    for (int c = 0; c < 2; ++c) {
        const float a = c ? 0.40f : -0.40f;
        const Vec3 up(0, std::cos(a), std::sin(a)), foot(c ? 0.012f : -0.012f, 0.335f, 0.10f);
        b.ink(Satin, kDark).rod(foot + up * 0.11f, foot + up * 0.315f, 0.055f, 24);
        for (int i = 0; i < 11; ++i) {
            const Vec3 at = foot + up * (0.145f + 0.0150f * (float)i);
            const float r = i < 8 ? 0.079f : 0.088f - 0.003f * (float)(i - 8);
            b.ink(Metal, Vec3(0.40f, 0.40f, 0.40f)).drum(at - up * 0.0026f, at + up * 0.0026f, r, 0.0012f, 32);
        }
        b.ink(Chrome, kSteel).beam(foot + up * 0.315f, foot + up * 0.372f, 0.076f, 0.062f, 3.4f, Vec3(0, -std::sin(a), std::cos(a)));
        b.ink(Chrome, kSteel).beam(foot + up * 0.372f, foot + up * 0.388f, 0.060f, 0.046f, 3.4f, Vec3(0, -std::sin(a), std::cos(a)));
        for (int s = 0; s < 2; ++s) {        // the pushrods' tubes, on the right
            const Vec3 q(0.098f, 0.33f + 0.05f, 0.10f + (c ? 0.045f : -0.045f) + (s ? 0.018f : -0.018f));
            b.rod(q, foot + up * 0.325f + Vec3(0.066f, 0, s ? 0.018f : -0.018f), 0.0075f, 10);
        }
    }
    b.ink(Chrome, kSteel).drum(Vec3(0.10f, 0.335f, 0.10f), Vec3(0.138f, 0.335f, 0.10f), 0.102f, 0.014f, 40);
    b.ink(Satin, kBlack).drum(Vec3(0.138f, 0.335f, 0.10f), Vec3(0.141f, 0.335f, 0.10f), 0.060f, 0.002f, 32);
    // The primary's long cover on the left, from the crank to the clutch.
    b.ink(Chrome, kSteel).sweep({ st(-0.138f, 0.33f, 0.235f, 0.020f, 0.040f), st(-0.142f, 0.33f, 0.205f, 0.036f, 0.092f, -1, 2.8f), st(-0.144f, 0.332f, 0.10f, 0.042f, 0.112f, -1, 3.0f), st(-0.144f, 0.33f, -0.06f, 0.042f, 0.108f, -1, 3.0f), st(-0.144f, 0.33f, -0.20f, 0.042f, 0.118f, -1, 2.8f), st(-0.140f, 0.33f, -0.300f, 0.032f, 0.080f, -1, 2.6f), st(-0.138f, 0.33f, -0.325f, 0.018f, 0.030f) }, true, 28, 5);
    b.ink(Metal, kGrey).drum(Vec3(-0.190f, 0.33f, -0.17f), Vec3(-0.184f, 0.33f, -0.17f), 0.070f, 0.003f, 36);
    m.part("gearbox").ink(Metal, Vec3(0.42f, 0.42f, 0.41f)).block(Vec3(0.012f, 0.335f, -0.235f), Vec3(0.105f, 0.105f, 0.120f), 4.0f);
    b.ink(Chrome, kSteel).drum(Vec3(0.112f, 0.335f, -0.225f), Vec3(0.135f, 0.335f, -0.225f), 0.075f, 0.010f, 32);
    m.part("air_box").ink(Chrome, kSteel).drum(Vec3(0.12f, 0.575f, 0.10f), Vec3(0.215f, 0.575f, 0.10f), 0.092f, 0.024f, 40);
    b.ink(Satin, kBlack).drum(Vec3(0.215f, 0.575f, 0.10f), Vec3(0.219f, 0.575f, 0.10f), 0.048f, 0.002f, 32);

    m.part("exhaust").ink(Chrome, Vec3(0.62f, 0.60f, 0.56f));
    b.pipe({ Vec3(0.055f, 0.565f, 0.270f), Vec3(0.110f, 0.56f, 0.345f), Vec3(0.175f, 0.45f, 0.395f), Vec3(0.200f, 0.25f, 0.320f), Vec3(0.205f, 0.195f, 0.12f), Vec3(0.205f, 0.190f, -0.20f), Vec3(0.205f, 0.195f, -0.36f) }, 0.0235f, 16, 6);
    b.pipe({ Vec3(0.060f, 0.575f, -0.090f), Vec3(0.135f, 0.560f, -0.125f), Vec3(0.185f, 0.44f, -0.135f), Vec3(0.205f, 0.325f, -0.22f), Vec3(0.208f, 0.300f, -0.40f) }, 0.0235f, 16, 6);
    for (int k = 0; k < 2; ++k) {
        const float y = k ? 0.300f : 0.195f, z0 = k ? -0.38f : -0.34f, x = k ? 0.208f : 0.205f, z1 = k ? -1.06f : -1.02f;
        b.ink(Chrome, kSteel).sweep({ st(x, y, z0, 0.024f, 0.024f), st(x, y, z0 - 0.07f, 0.043f, 0.043f), st(x, y + 0.004f, z1 + 0.10f, 0.046f, 0.046f), st(x, y + 0.006f, z1, 0.040f, 0.040f) }, false, 22, 4);
        b.ink(Recess, kBlack).drum(Vec3(x, y + 0.006f, z1 - 0.0015f), Vec3(x, y + 0.006f, z1 + 0.001f), 0.030f, 0.0004f);
    }
    b.ink(Satin, kBlack).beam(Vec3(0.165f, 0.25f, -0.62f), Vec3(0.165f, 0.40f, -0.60f), 0.004f, 0.020f, 4.0f, Vec3(0, 0, 1));

    // ---- what turns ----
    m.legs(0.108f, 0.0225f, 0.0320f, 0.330f, 0.690f, kSteel, Chrome, Vec3(0.50f, 0.50f, 0.49f), Metal);
    b.ink(Satin, kBlack);
    m.caliper(-0.074f, 0.128f, 0.95f);
    m.part("fork", On::Fork).ink(Chrome, kSteel);
    for (int s = -1; s <= 1; s += 2) b.rod(m.leg((float)s * 0.108f, 0.335f), m.leg((float)s * 0.108f, 0.625f), 0.0335f, 20);     // the covers over the stanchions
    b.ink(Satin, kBlack).beam(m.leg(-0.145f, 0.465f), m.leg(0.145f, 0.465f), 0.042f, 0.018f, 4.0f, m.axis);
    b.ink(Chrome, kSteel).beam(m.leg(-0.142f, 0.665f), m.leg(0.142f, 0.665f), 0.044f, 0.012f, 4.0f, m.axis);
    m.part("handlebar", On::Fork).ink(Chrome, kSteel);
    const Vec3 grip = m.d.ride.grip;
    b.pipe({ Vec3(-grip.x - 0.055f, grip.y - 0.012f, grip.z - 0.035f), Vec3(-grip.x + 0.10f, grip.y + 0.006f, grip.z + 0.06f), Vec3(-0.19f, grip.y + 0.012f, grip.z + 0.155f), Vec3(-0.085f, grip.y - 0.055f, grip.z + 0.205f), Vec3(0, grip.y - 0.065f, grip.z + 0.205f),
             Vec3(0.085f, grip.y - 0.055f, grip.z + 0.205f), Vec3(0.19f, grip.y + 0.012f, grip.z + 0.155f), Vec3(grip.x - 0.10f, grip.y + 0.006f, grip.z + 0.06f), Vec3(grip.x + 0.055f, grip.y - 0.012f, grip.z - 0.035f) }, 0.0125f, 12, 5);
    for (float x : { -0.050f, 0.050f }) b.beam(Vec3(x, 0.895f, 0.405f), Vec3(x, 0.975f, 0.425f), 0.014f, 0.018f, 3.0f, Vec3(0, 0, 1));
    m.grips(grip.x + 0.055f, grip.y - 0.012f, grip.z - 0.035f, Vec3(-1.0f, 0.10f, 0.55f), 0.130f);
    b.ink(Chrome, kSteel).drum(Vec3(0, 0.945f, 0.455f), Vec3(0, 0.985f, 0.425f), 0.048f, 0.006f, 32);                               // one round clock
    b.ink(Lens, Vec3(0.02f, 0.025f, 0.03f)).drum(Vec3(0, 0.985f, 0.425f), Vec3(0, 0.9865f, 0.4238f), 0.041f, 0.0005f, 32);

    m.part("head_lamp", On::Fork).ink(Chrome, kSteel).turn(Vec3(0, 0.86f, 0.555f), Vec3(0, 0, 1), { Vec2(-0.075f, 0.0f), Vec2(-0.070f, 0.030f), Vec2(-0.045f, 0.066f), Vec2(0.0f, 0.090f), Vec2(0.055f, 0.097f), Vec2(0.080f, 0.098f), Vec2(0.086f, 0.092f), Vec2(0.086f, 0.084f) }, 40);
    b.rod(Vec3(-0.115f, 0.86f, 0.555f), Vec3(0.115f, 0.86f, 0.555f), 0.012f);
    m.part("head_lamp", On::Fork, Light::Head).ink(Optic, Vec3(0.98f, 0.97f, 0.92f)).turn(Vec3(0, 0.86f, 0.555f), Vec3(0, 0, 1), { Vec2(0.082f, 0.086f), Vec2(0.092f, 0.060f), Vec2(0.098f, 0.030f), Vec2(0.100f, 0.0f) }, 40);
    m.fender("fender_front", On::Slider, m.hubF, m.rf + 0.028f, 0.080f, 0.48f, 2.75f, 0.090f, Paint, kWhite);
    b.ink(Chrome, kSteel);
    for (int s = -1; s <= 1; s += 2) b.rod(m.leg((float)s * 0.085f, 0.03f), m.hubF + Vec3((float)s * 0.080f, 0.17f, -0.235f), 0.006f, 8);

    // ---- the rear ----
    m.part("swing_arm", On::Arm).ink(Satin, kBlack);
    for (int s = -1; s <= 1; s += 2) b.pipe({ Vec3((float)s * 0.085f, 0.33f, -0.36f), Vec3((float)s * 0.130f, 0.335f, -0.50f), Vec3((float)s * 0.150f, 0.325f, -0.86f) }, 0.022f, 12);
    b.rod(Vec3(-0.10f, 0.33f, -0.37f), Vec3(0.10f, 0.33f, -0.37f), 0.026f);
    b.ink(Chrome, kSteel).rod(m.hubR - Vec3(0.175f, 0, 0), m.hubR + Vec3(0.175f, 0, 0), 0.014f);
    m.part("chain", On::Arm).ink(Rough, kBlack);
    m.chainRun(-0.13f, Vec3(0, 0.33f, -0.24f), 0.052f, m.hubR, 0.116f, 0.013f);
    m.fender("fender_rear", On::Body, m.hubR + Vec3(0, 0.055f, 0), m.rr + 0.032f, 0.112f, 0.42f, 3.05f, 0.125f, Paint, kWhite);
    b.ink(Chrome, kSteel);
    for (int s = -1; s <= 1; s += 2) {
        b.sweep({ st((float)s * 0.128f, 0.60f, -0.62f, 0.006f, 0.018f, -1, 4), st((float)s * 0.130f, 0.615f, -0.82f, 0.006f, 0.022f, -1, 4), st((float)s * 0.122f, 0.585f, -1.02f, 0.006f, 0.014f, -1, 4) }, false, 12, 5);
        b.rod(Vec3((float)s * 0.140f, 0.355f, -0.78f), Vec3((float)s * 0.140f, 0.60f, -0.70f), 0.016f, 14);
        b.coil(Vec3((float)s * 0.140f, 0.375f, -0.774f), Vec3((float)s * 0.140f, 0.565f, -0.712f), 0.026f, 0.0045f, 7.0f);
    }
    m.plateHolder("fender_rear", 0.47f, -1.200f, 0.012f, Vec3(0, 0.60f, -1.150f));
    m.sideStand(Vec3(-0.15f, 0.16f, 0.10f), 0.24f);

    // ---- what it wears ----
    m.part("tank").ink(Paint, kWhite).sweep({ st(0, 0.745f, -0.155f, 0.030f, 0.010f, 0.020f), st(0, 0.750f, -0.12f, 0.070f, 0.032f, 0.045f), st(0, 0.765f, -0.02f, 0.115f, 0.062f, 0.075f, 2.3f), st(0, 0.785f, 0.12f, 0.158f, 0.092f, 0.092f, 2.3f), st(0, 0.795f, 0.25f, 0.168f, 0.100f, 0.095f, 2.3f), st(0, 0.800f, 0.36f, 0.142f, 0.080f, 0.082f, 2.2f), st(0, 0.805f, 0.425f, 0.085f, 0.046f, 0.052f), st(0, 0.808f, 0.447f, 0.030f, 0.015f, 0.018f) }, true, 36, 6);
    b.ink(Chrome, kSteel).sweep({ st(0, 0.835f, 0.02f, 0.028f, 0.010f), st(0, 0.874f, 0.12f, 0.050f, 0.013f, -1, 3), st(0, 0.893f, 0.24f, 0.054f, 0.013f, -1, 3), st(0, 0.878f, 0.35f, 0.032f, 0.012f) }, true, 20, 5);        // the console along its back
    b.drum(Vec3(0, 0.895f, 0.16f), Vec3(0, 0.914f, 0.157f), 0.030f, 0.004f);
    for (int s = -1; s <= 1; s += 2)         // a pale line along the flank
        b.ink(Polished, kSteel).sweep({ st((float)s * 0.117f, 0.765f, 0.00f, 0.003f, 0.004f), st((float)s * 0.159f, 0.785f, 0.13f, 0.004f, 0.006f), st((float)s * 0.168f, 0.795f, 0.25f, 0.004f, 0.006f), st((float)s * 0.140f, 0.802f, 0.365f, 0.003f, 0.004f) }, false, 10, 5);
    m.part("seat").ink(Hide, Vec3(0.040f, 0.026f, 0.018f)).sweep({ st(0, 0.735f, -0.575f, 0.115f, 0.030f, 0.030f, 2.6f), st(0, 0.725f, -0.53f, 0.165f, 0.058f, 0.050f, 2.8f), st(0, 0.695f, -0.42f, 0.178f, 0.042f, 0.055f, 2.8f), st(0, 0.685f, -0.28f, 0.150f, 0.038f, 0.055f, 2.7f), st(0, 0.705f, -0.15f, 0.090f, 0.038f, 0.045f), st(0, 0.725f, -0.08f, 0.050f, 0.020f, 0.030f) }, true, 30, 6);
    b.sweep({ st(0, 0.755f, -0.58f, 0.080f, 0.020f, 0.03f, 3), st(0, 0.765f, -0.66f, 0.092f, 0.032f, 0.03f, 3), st(0, 0.745f, -0.80f, 0.078f, 0.024f, 0.04f, 3), st(0, 0.725f, -0.86f, 0.040f, 0.010f, 0.03f) }, true, 24, 5);
    m.part("battery").ink(Satin, kBlack).block(Vec3(0, 0.545f, -0.335f), Vec3(0.105f, 0.075f, 0.075f), 4.0f);
    for (int s = -1; s <= 1; s += 2) {
        const float x = (float)s;
        m.part(s < 0 ? "peg_l" : "peg_r").ink(Chrome, kSteel).beam(Vec3(x * 0.255f, 0.292f, 0.30f), Vec3(x * 0.255f, 0.318f, 0.54f), 0.052f, 0.007f, 5.0f);
        b.ink(Rough, kBlack).beam(Vec3(x * 0.255f, 0.301f, 0.315f), Vec3(x * 0.255f, 0.325f, 0.525f), 0.044f, 0.006f, 5.0f);
        b.ink(Satin, kBlack).pipe({ Vec3(x * 0.125f, 0.25f, 0.42f), Vec3(x * 0.19f, 0.26f, 0.42f), Vec3(x * 0.24f, 0.295f, 0.42f) }, 0.011f);
        b.ink(Chrome, kSteel).pipe({ Vec3(x * 0.215f, 0.33f, 0.44f), Vec3(x * 0.215f, 0.40f, 0.52f), Vec3(x * 0.265f, 0.405f, 0.56f) }, 0.006f, 8);
        m.mirror(s < 0 ? "mirror_l" : "mirror_r", Vec3(x * 0.330f, grip.y + 0.008f, grip.z + 0.075f), Vec3(x * 0.355f, grip.y + 0.07f, grip.z + 0.10f), Vec3(x * 0.400f, 1.115f, 0.325f), Vec3(0.058f, 0.040f, 0.03f), On::Fork, Chrome, kSteel);
        m.indicator(s < 0 ? "indicator_f_l" : "indicator_f_r", x * 0.200f, 0.80f, 0.53f, On::Fork, true, Vec3(x * 0.125f, 0.80f, 0.525f));
        m.indicator(s < 0 ? "indicator_r_l" : "indicator_r_r", x * 0.175f, 0.605f, -1.08f, On::Body, true, Vec3(x * 0.10f, 0.61f, -1.06f));
    }
    m.part("tail_lamp").ink(Chrome, kSteel).egg(Vec3(0, 0.622f, -1.150f), Vec3(0.050f, 0.036f, 0.045f));
    m.part("tail_lamp", On::Body, Light::Tail).ink(Ruby, kRed).egg(Vec3(0, 0.622f, -1.172f), Vec3(0.042f, 0.029f, 0.030f));
}

// ------------------------------------------------------------ the scooter ----
void scooter(Maker& m) {
    Brush& b = m.b;
    using On = BikeModel::On;
    using Light = BikeModel::Light;
    const auto st = [](float x, float y, float z, float a, float up, float down = -1.0f, float n = 2.4f) { return Maker::st(x, y, z, a, up, down, n); };

    for (int w = 0; w < 2; ++w) {
        const float r = w ? m.rr : m.rf, wide = w ? m.wr : m.wf, rim = 0.168f;
        m.part("", w ? On::WheelRear : On::WheelFront);
        m.tyre(r, wide, rim);
        m.rim(rim, wide, Satin, kGrey);
        m.spokes(6, 0.032f, rim - 0.024f, 0.012f, 0.015f, false, Satin, kGrey, wide);
        b.ink(Satin, kGrey).drum(Vec3(-0.045f, 0, 0), Vec3(0.045f, 0, 0), 0.034f, 0.006f);
        m.brakeDisc(w ? 0.058f : 0.054f, 0.078f, 0.110f, kDark, 0.034f);
    }
    m.part("frame").ink(Satin, kBlack);
    b.pipe({ Vec3(0, 0.80f, 0.40f), Vec3(0, 0.52f, 0.43f), Vec3(0, 0.30f, 0.36f), Vec3(0, 0.215f, 0.20f), Vec3(0, 0.215f, -0.08f), Vec3(0, 0.36f, -0.20f), Vec3(0, 0.55f, -0.30f), Vec3(0, 0.62f, -0.75f) }, 0.026f, 14, 6);
    b.rod(m.leg(0, 0.44f, -0.035f), m.leg(0, 0.66f, -0.035f), 0.028f, 16);

    // ---- engine: lying forward, and the belt case that is the rear arm ----
    m.part("engine").ink(Metal, kGrey).block(Vec3(0.005f, 0.335f, -0.30f), Vec3(0.090f, 0.100f, 0.130f), 3.6f);
    b.beam(Vec3(0, 0.345f, -0.19f), Vec3(0, 0.355f, -0.05f), 0.062f, 0.058f, 5.0f);
    for (int i = 0; i < 6; ++i) b.beam(Vec3(0, 0.347f, -0.175f + 0.018f * (float)i), Vec3(0, 0.347f, -0.169f + 0.018f * (float)i), 0.070f, 0.066f, 5.0f);
    b.ink(Satin, kBlack).drum(Vec3(0.085f, 0.335f, -0.32f), Vec3(0.140f, 0.335f, -0.32f), 0.092f, 0.014f, 32);
    b.ink(Recess, kBlack).drum(Vec3(0.140f, 0.335f, -0.32f), Vec3(0.142f, 0.335f, -0.32f), 0.055f, 0.0005f, 28);
    m.part("swing_arm", On::Arm).ink(Metal, kGrey).sweep({ st(-0.120f, 0.330f, -0.235f, 0.018f, 0.040f), st(-0.122f, 0.330f, -0.265f, 0.032f, 0.088f, -1, 2.8f), st(-0.124f, 0.322f, -0.36f, 0.036f, 0.098f, -1, 2.9f), st(-0.126f, 0.300f, -0.52f, 0.034f, 0.074f, -1, 3.0f), st(-0.126f, 0.272f, -0.66f, 0.034f, 0.080f, -1, 2.7f), st(-0.124f, 0.262f, -0.745f, 0.020f, 0.036f) }, true, 26, 5);
    b.ink(Satin, kBlack).sweep({ st(-0.159f, 0.327f, -0.30f, 0.004f, 0.050f, -1, 3), st(-0.161f, 0.315f, -0.42f, 0.004f, 0.056f, -1, 3), st(-0.160f, 0.285f, -0.62f, 0.004f, 0.040f, -1, 3) }, true, 18, 4);
    b.ink(Metal, kGrey).rod(m.hubR - Vec3(0.12f, 0, 0), m.hubR + Vec3(0.095f, 0, 0), 0.013f);
    b.ink(Satin, kDark).block(Vec3(0.060f, 0.365f, -0.665f), Vec3(0.024f, 0.028f, 0.035f), 3.4f);
    b.ink(Satin, kRed).coil(Vec3(-0.130f, 0.345f, -0.735f), Vec3(-0.115f, 0.575f, -0.700f), 0.026f, 0.0045f, 7.5f);
    b.ink(Metal, kGrey).rod(Vec3(-0.130f, 0.325f, -0.738f), Vec3(-0.115f, 0.60f, -0.696f), 0.014f);
    m.part("exhaust", On::Arm).ink(Metal, Vec3(0.30f, 0.27f, 0.23f)).pipe({ Vec3(0.01f, 0.30f, -0.12f), Vec3(0.04f, 0.215f, -0.14f), Vec3(0.085f, 0.205f, -0.28f), Vec3(0.150f, 0.275f, -0.40f) }, 0.015f, 12);
    b.ink(Satin, kDark).sweep({ st(0.152f, 0.285f, -0.375f, 0.020f, 0.024f), st(0.158f, 0.298f, -0.415f, 0.046f, 0.058f), st(0.162f, 0.330f, -0.58f, 0.050f, 0.064f), st(0.165f, 0.360f, -0.745f, 0.044f, 0.056f), st(0.166f, 0.368f, -0.785f, 0.028f, 0.036f) }, false, 22, 4);
    b.ink(Polished, kSteel).sweep({ st(0.205f, 0.312f, -0.46f, 0.005f, 0.026f, -1, 3), st(0.214f, 0.336f, -0.59f, 0.005f, 0.030f, -1, 3), st(0.209f, 0.358f, -0.70f, 0.005f, 0.022f, -1, 3) }, true, 16, 4);

    // ---- what turns ----
    m.legs(0.078f, 0.0160f, 0.0235f, 0.215f, 0.43f, kSteel, Chrome, kDark, Satin);
    b.ink(Satin, kRed);
    m.caliper(0.056f, 0.096f, 0.95f);
    m.part("fork", On::Fork).ink(Satin, kBlack).beam(m.leg(-0.100f, 0.415f), m.leg(0.100f, 0.415f), 0.028f, 0.018f, 4.0f, m.axis);
    const Vec3 grip = m.d.ride.grip;
    m.part("handlebar", On::Fork).ink(Paint, kWhite).sweep({ st(-0.185f, grip.y + 0.006f, grip.z + 0.020f, 0.030f, 0.022f, -1, 2.6f), st(-0.10f, grip.y + 0.016f, grip.z + 0.045f, 0.055f, 0.036f, -1, 2.6f), st(0, grip.y + 0.020f, grip.z + 0.055f, 0.066f, 0.044f, -1, 2.6f), st(0.10f, grip.y + 0.016f, grip.z + 0.045f, 0.055f, 0.036f, -1, 2.6f), st(0.185f, grip.y + 0.006f, grip.z + 0.020f, 0.030f, 0.022f, -1, 2.6f) }, false, 20, 5);
    b.ink(Lens, Vec3(0.02f, 0.05f, 0.06f)).beam(Vec3(0, grip.y + 0.058f, grip.z + 0.018f), Vec3(0, grip.y + 0.066f, grip.z + 0.022f), 0.075f, 0.030f, 5.0f, Vec3(0, 0.3f, 1));
    b.ink(Satin, kBlack).rod(Vec3(0, grip.y, grip.z + 0.05f), m.leg(0, 0.62f, -0.035f), 0.026f, 14);
    m.grips(grip.x + 0.050f, grip.y - 0.006f, grip.z - 0.010f, Vec3(-1.0f, 0.08f, 0.18f), 0.120f);
    m.part("windscreen", On::Fork);
    m.out.back().glass = true;
    b.ink(Lens, Vec3(0.10f, 0.11f, 0.12f)).sheet(12, 10, [grip](float u, float v) {
        const float w = 2.0f * u - 1.0f, wide = lerpf(0.145f, 0.110f, v * v);
        return Vec3(wide * w, lerpf(1.030f, 1.165f, v) - 0.030f * w * w * (0.4f + v), lerpf(grip.z + 0.118f, grip.z + 0.070f, v) - 0.045f * w * w);
    }, [](const Vec3&) { return Vec3(0, 0.3f, 0.9f); }, 0.0f, false);
    m.fender("fender_front", On::Slider, m.hubF, m.rf + 0.022f, 0.068f, 0.46f, 2.50f, 0.070f, Paint, kWhite);

    // ---- what it wears ----
    // The shield: a prow in front, a flat wall behind it for the knees.
    m.part("shield").ink(Paint, kWhite).sweep({ st(0, 0.62f, 0.415f, 0.195f, 0.235f, 0.285f, 3.2f), st(0, 0.63f, 0.450f, 0.215f, 0.245f, 0.290f, 3.0f), st(0, 0.65f, 0.505f, 0.195f, 0.215f, 0.240f, 2.7f), st(0, 0.68f, 0.560f, 0.145f, 0.165f, 0.150f, 2.5f), st(0, 0.71f, 0.600f, 0.085f, 0.100f, 0.080f, 2.4f), st(0, 0.72f, 0.618f, 0.030f, 0.030f, 0.030f) }, true, 36, 6, false);
    b.ink(Satin, kDark).sweep({ st(0, 0.62f, 0.408f, 0.190f, 0.230f, 0.280f, 3.2f), st(0, 0.62f, 0.418f, 0.193f, 0.233f, 0.283f, 3.2f) }, true, 36);
    b.ink(Recess, kBlack).beam(Vec3(-0.10f, 0.70f, 0.408f), Vec3(-0.10f, 0.76f, 0.408f), 0.060f, 0.006f, 4.0f, Vec3(0, 0, 1));
    b.ink(Satin, kBlack).sweep({ st(0, 0.555f, 0.553f, 0.065f, 0.030f, 0.030f), st(0, 0.560f, 0.592f, 0.045f, 0.022f, 0.022f), st(0, 0.565f, 0.605f, 0.02f, 0.01f, 0.01f) }, true, 18, 4);
    m.part("floor").ink(Satin, kDark).sweep({ st(0, 0.285f, 0.430f, 0.165f, 0.020f, 0.040f, 5), st(0, 0.270f, 0.360f, 0.195f, 0.030f, 0.070f, 5), st(0, 0.265f, 0.10f, 0.200f, 0.028f, 0.075f, 5), st(0, 0.270f, -0.12f, 0.185f, 0.030f, 0.070f, 5) }, true, 28, 4);
    b.ink(Rough, kBlack);
    for (int s = -1; s <= 1; s += 2)
        for (int i = 0; i < 4; ++i) b.beam(Vec3((float)s * (0.070f + 0.030f * (float)i), 0.294f, -0.05f), Vec3((float)s * (0.070f + 0.030f * (float)i), 0.296f, 0.32f), 0.008f, 0.0045f, 3.0f);
    m.part("tank").ink(Paint, kWhite).sweep({ st(0, 0.295f, 0.40f, 0.045f, 0.040f, 0.02f, 3), st(0, 0.300f, 0.30f, 0.058f, 0.075f, 0.03f, 3), st(0, 0.300f, 0.10f, 0.060f, 0.090f, 0.03f, 3), st(0, 0.310f, -0.08f, 0.075f, 0.150f, 0.03f, 3), st(0, 0.330f, -0.16f, 0.090f, 0.210f, 0.03f, 3) }, true, 24, 5);      // the tunnel it is under
    m.part("body").ink(Paint, kWhite).sweep({ st(0, 0.560f, -0.090f, 0.105f, 0.090f, 0.175f, 3.0f), st(0, 0.585f, -0.17f, 0.148f, 0.110f, 0.165f, 3.0f), st(0, 0.600f, -0.34f, 0.172f, 0.115f, 0.125f, 3.0f), st(0, 0.625f, -0.56f, 0.168f, 0.100f, 0.095f, 2.9f), st(0, 0.655f, -0.75f, 0.130f, 0.075f, 0.065f, 2.8f), st(0, 0.680f, -0.865f, 0.075f, 0.045f, 0.035f, 2.6f), st(0, 0.690f, -0.895f, 0.030f, 0.015f, 0.015f) }, true, 34, 6);
    for (int s = -1; s <= 1; s += 2)         // a dark blade along the side
        b.ink(Satin, kDark).sweep({ st((float)s * 0.148f, 0.550f, -0.18f, 0.006f, 0.030f, -1, 3), st((float)s * 0.172f, 0.570f, -0.36f, 0.006f, 0.034f, -1, 3), st((float)s * 0.167f, 0.605f, -0.56f, 0.006f, 0.026f, -1, 3), st((float)s * 0.130f, 0.645f, -0.75f, 0.006f, 0.010f, -1, 3) }, true, 14, 5);
    m.part("seat").ink(Hide, kBlack).sweep({ st(0, 0.725f, -0.065f, 0.060f, 0.020f, 0.030f), st(0, 0.735f, -0.11f, 0.100f, 0.040f, 0.040f, 2.8f), st(0, 0.745f, -0.26f, 0.140f, 0.046f, 0.045f, 3.0f), st(0, 0.755f, -0.42f, 0.150f, 0.048f, 0.050f, 3.0f), st(0, 0.780f, -0.50f, 0.142f, 0.058f, 0.060f, 3.0f), st(0, 0.785f, -0.66f, 0.115f, 0.050f, 0.060f, 2.9f), st(0, 0.780f, -0.735f, 0.060f, 0.022f, 0.045f) }, true, 30, 6);
    b.ink(Satin, kBlack).pipe({ Vec3(-0.115f, 0.735f, -0.64f), Vec3(-0.125f, 0.790f, -0.77f), Vec3(-0.075f, 0.805f, -0.865f), Vec3(0.075f, 0.805f, -0.865f), Vec3(0.125f, 0.790f, -0.77f), Vec3(0.115f, 0.735f, -0.64f) }, 0.012f, 12, 5);
    m.fender("body", On::Arm, m.hubR, m.rr + 0.026f, 0.070f, 1.05f, 2.95f, 0.045f, Rough, kBlack);
    m.plateHolder("body", 0.50f, -0.945f, 0.015f, Vec3(0, 0.655f, -0.85f));
    m.sideStand(Vec3(-0.12f, 0.215f, -0.06f), 0.22f);
    for (int s = -1; s <= 1; s += 2) {
        const float x = (float)s;
        const char* lamp = s < 0 ? "head_lamp_l" : "head_lamp_r";
        m.part(lamp).ink(Recess, kBlack).sweep({ st(x * 0.046f, 0.738f, 0.606f, 0.006f, 0.005f), st(x * 0.080f, 0.755f, 0.583f, 0.022f, 0.030f), st(x * 0.130f, 0.785f, 0.537f, 0.020f, 0.024f), st(x * 0.165f, 0.810f, 0.495f, 0.010f, 0.010f) }, false, 14, 4);
        m.part(lamp, On::Body, Light::Head).ink(Optic, Vec3(0.95f, 0.97f, 1.0f)).sweep({ st(x * 0.052f, 0.740f, 0.612f, 0.005f, 0.004f), st(x * 0.083f, 0.755f, 0.595f, 0.018f, 0.020f), st(x * 0.127f, 0.782f, 0.552f, 0.016f, 0.015f), st(x * 0.154f, 0.802f, 0.518f, 0.007f, 0.006f) }, false, 14, 4);
        m.mirror(s < 0 ? "mirror_l" : "mirror_r", Vec3(x * 0.175f, grip.y + 0.018f, grip.z + 0.03f), Vec3(x * 0.235f, grip.y + 0.075f, grip.z + 0.05f), Vec3(x * 0.300f, 1.135f, 0.365f), Vec3(0.060f, 0.038f, 0.03f), On::Fork, Satin, kBlack);
        m.part(s < 0 ? "indicator_f_l" : "indicator_f_r", On::Body, Light::Indicator).ink(Lens, kAmber).sweep({ st(x * 0.105f, 0.645f, 0.580f, 0.006f, 0.006f), st(x * 0.150f, 0.665f, 0.549f, 0.012f, 0.012f), st(x * 0.186f, 0.690f, 0.505f, 0.007f, 0.006f) }, false, 12, 4);
        m.part(s < 0 ? "indicator_r_l" : "indicator_r_r", On::Body, Light::Indicator).ink(Lens, kAmber).sweep({ st(x * 0.080f, 0.668f, -0.872f, 0.007f, 0.007f), st(x * 0.122f, 0.662f, -0.800f, 0.010f, 0.011f), st(x * 0.148f, 0.655f, -0.72f, 0.006f, 0.006f) }, false, 12, 4);
    }
    m.part("tail_lamp", On::Body, Light::Tail).ink(Ruby, kRed).sweep({ st(-0.078f, 0.696f, -0.862f, 0.010f, 0.010f), st(0, 0.692f, -0.898f, 0.014f, 0.017f), st(0.078f, 0.696f, -0.862f, 0.010f, 0.010f) }, false, 14, 6);
}

} // namespace

void BikeModel::build(const VehicleDef& def) {
    m_pieces.clear();
    if (def.axles.size() != 2) return;
    Maker m(m_pieces, def);
    if (def.motor.gears < 2) scooter(m);
    else if (def.motor.layout == EngineLayout::VTwin) cruiser(m);
    else sport(m);
    m_pieces.erase(std::remove_if(m_pieces.begin(), m_pieces.end(), [](const Piece& p) { return p.mesh.idx.empty(); }), m_pieces.end());
}

void BikeModel::upload(Renderer& gfx) {
    for (Piece& p : m_pieces)
        if (!p.gpu.vb) p.gpu = gfx.createSimpleMesh(p.mesh.verts, p.mesh.idx);
}

Mat4 BikeModel::matrixOf(const Bike& bike, On on) {
    switch (on) {
    case On::Fork:       return bike.forkMatrix();
    case On::Slider:     return bike.sliderMatrix();
    case On::Arm:        return bike.armMatrix();
    case On::WheelFront: return bike.wheelMatrix(BikeFront);
    case On::WheelRear:  return bike.wheelMatrix(BikeRear);
    default:             return bike.bodyMatrix();
    }
}

Vec3 BikeModel::usualPaint(const VehicleDef& def) {
    if (def.motor.gears < 2) return Vec3(0.62f, 0.70f, 0.66f);
    if (def.motor.layout == EngineLayout::VTwin) return Vec3(0.16f, 0.014f, 0.020f);
    return Vec3(0.035f, 0.13f, 0.50f);
}

void BikeModel::draw(Renderer& gfx, const Bike& bike, const Look& look, bool shadowPass, const std::vector<char>* gone) const {
    Mat4 at[6];
    for (int i = 0; i < 6; ++i) at[i] = matrixOf(bike, (On)i);
    const int stand = bike.state() == BikeState::Stand ? 2 : 1;
    auto shown = [&](const Piece& p) { return (!p.stand || p.stand == stand) && !(gone && p.part >= 0 && (size_t)p.part < gone->size() && (*gone)[(size_t)p.part]); };
    if (!shadowPass) {
        Material paint;                  // each vertex says what it is made of
        paint.roughness = 0.20f;
        paint.metallic = 0.19f;
        paint.vehicleFinish = true;
        paint.clearCoat = true;
        paint.reflectance = 0.52f;
        gfx.setMaterial(paint);
        gfx.setSurface(nullptr);
    }
    for (const Piece& p : m_pieces) {
        if (p.light != Light::None || !shown(p)) continue;
        if (!p.glass) gfx.drawStatic(p.gpu, at[(int)p.on], look.paint, shadowPass);
        else if (!shadowPass) gfx.queueGlass(p.gpu, at[(int)p.on]);
    }
    for (const Piece& p : m_pieces) {
        if (p.light == Light::None || !shown(p)) continue;
        if (!shadowPass) {
            const bool side = p.part >= 0 && bike.def().parts[(size_t)p.part].center.x * (float)look.indicator > 0.0f;
            Material m;
            m.roughness = 0.14f;
            m.reflectance = 0.6f;
            m.vehicleFinish = true;
            m.emissive = p.light == Light::Head ? 0.6f + 14.0f * look.head : p.light == Light::Tail ? 0.2f + 4.0f * look.head + 9.0f * look.brake : look.indicator && side ? 9.0f : 0.12f;
            gfx.setMaterial(m);
        }
        gfx.drawStatic(p.gpu, at[(int)p.on], Vec3(1, 1, 1), shadowPass);
    }
}

void BikeModel::lights(Renderer& gfx, const Bike& bike, const Look& look, float dark) const {
    if (look.head * dark < 0.01f) return;
    const VehicleDef& d = bike.def();
    Vec3 lamp, tail;
    int n = 0;
    bool withBars = false;
    for (const PartDef& p : d.parts) {
        if (p.kind == PartKind::HeadLamp) { lamp += p.center; ++n; withBars = d.parts[(size_t)std::max(p.parent, 0)].kind == PartKind::Fork; }
        if (p.kind == PartKind::TailLamp) tail = p.center;
    }
    if (!n) return;
    const Mat4 m = withBars ? bike.forkMatrix() : bike.bodyMatrix();
    const Vec3 at = lamp * (1.0f / (float)n) + Vec3(0, 0, 0.14f);
    PunctualLight l;
    l.position = transformPoint(m, at);
    l.direction = normalizeSafe(transformPoint(m, at + Vec3(0, -0.16f, 1.0f)) - l.position, bike.forward());
    l.color = Vec3(1.0f, 0.95f, 0.86f);
    l.intensity = 150.0f * look.head * dark;
    l.range = 34.0f;
    l.innerDeg = 13.0f;
    l.outerDeg = 38.0f;
    gfx.addLight(l);
    PunctualLight r;
    r.position = bike.toWorld(tail + Vec3(0, 0, -0.12f));
    r.color = Vec3(1.0f, 0.05f, 0.03f);
    r.intensity = (0.14f + 1.1f * look.brake) * dark;
    r.range = 4.0f;
    gfx.addLight(r);
}

} // namespace pm
