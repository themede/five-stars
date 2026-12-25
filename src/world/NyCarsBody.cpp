// NyCarsBody.cpp - sheet metal: the wall round the lower body with its wheel arches,
// bonnet and boot, the cabin with holes for its glass, a pickup's bed.
#include "NyCarsKit.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nycars {

static Fine fineOf(int lod) {
    static const Fine f[3] = { { 3, 3, 8, 12, true }, { 1, 2, 4, 7, false }, { 1, 1, 0, 8, false } };
    return f[lod];
}

Build::Build(const Shape& shape, NyCarModel& model) : s(shape), m(model), n(fineOf(model.lod)), lod(model.lod) {
    base.host = &s.tub;
    base.in = s.lean + s.round + s.shoulder;
    base.front = s.z0; base.rear = s.z3; base.bowF = s.bow0; base.bowR = s.bow3;
    roof.half = s.roofHalf; roof.front = s.z1; roof.rear = s.z2; roof.bowF = s.bow1; roof.bowR = s.bow2;
    roof.taperF = roof.taperR = s.taperT;
    base.cfx = roof.cfx = s.pillarF; base.crx = roof.crx = s.pillarR;
    base.cfz = roof.cfz = s.pillarF * .9f; base.crz = roof.crz = s.pillarR * .9f;
    roofY = s.cabHigh > 0 ? s.cabHigh : s.info.high;
}

// ============================== surfaces =====================================
float Build::topY(float x, float z) const {
    const float zc = clampf(z, s.tub.zR(), s.tub.zF()), q = std::min(std::fabs(x) / s.tub.side(zc), 1.0f);
    const float ahead = smoothstep01((z - s.z3) / std::max(s.z0 - s.z3, .1f));
    float y = along(s.top, z) + lerpf(s.crownR, s.crownF, ahead) * (1 - q * q);
    if (z > s.z0 - .4f && (s.bulge != 0 || s.valley != 0)) {
        const float fade = smoothstep01((s.tub.front - z) / .55f), d = (q - .66f) / .16f;
        y += s.bulge * fade * (1 - smoothstep01((q - .30f) / .24f)) - s.valley * std::exp(-d * d);
    }
    return y;
}
float Build::edgeY(float u) const { const Vec3 p = s.tub.at(u); return topY(p.x, p.z); }

float Build::inset(const Vec3& nrm, float f) const {
    const float rh = s.round / .68f, z2 = nrm.z * nrm.z;
    float side = f < s.crease ? s.tuck * std::pow((s.crease - f) / s.crease, 1.8f) : s.lean * std::pow((f - s.crease) / (1 - s.crease), 1.5f);
    side += s.bone * std::min(std::fabs(f - s.crease) / .05f, 1.0f);
    const float lean = nrm.z > 0 ? s.nose : s.tail, under = nrm.z > 0 ? s.under : s.tailUnder;
    const float end = f < .18f ? under * std::pow((.18f - f) / .18f, 1.6f) : f > .4f ? lean * std::pow((f - .4f) / .6f, 1.4f) : 0.0f;
    float in = lerpf(side, end, z2);
    if (f > 1 - rh) { const float a = std::min((f - 1 + rh) / rh, 1.0f); in += s.round * (1 - std::sqrt(std::max(1 - a * a, 0.0f))); }
    return in;
}

Vec3 Build::skin(float u, float y, float lift) const {
    const Vec3 p = s.tub.at(u), nrm = s.tub.normal(u);
    const float t = edgeY(u), b = along(s.low, p.z);
    float out = lift - inset(nrm, clampf((y - b) / std::max(t - b, .05f), 0, 1));
    if (nrm.x > .4f && s.flare > 0)
        for (float axle : { s.info.axleF, s.info.axleR }) {
            const float d = std::sqrt(sq(p.z - axle) + sq(y - s.info.wheel)) - (s.info.wheel + s.gapR);
            if (d < .09f) out += s.flare * nrm.x * sq(1 - std::max(d, 0.0f) / .09f);
        }
    return Vec3(std::max(p.x + nrm.x * out, 0.0f), y, p.z + nrm.z * out);
}

Vec3 Build::hull(float z, float y) const {
    const Loop& L = s.tub;
    const bool ahead = z > L.zF();
    if (!ahead && z >= L.zR()) return skin(L.uz(z), y);
    for (int i = 0; i < n.corner; ++i) {
        const float u0 = ahead ? 2 - (float)i / (float)n.corner : 3 + (float)i / (float)n.corner, u1 = u0 + (ahead ? -1.0f : 1.0f) / (float)n.corner;
        const float z0 = L.at(u0).z, z1 = L.at(u1).z;
        if (i + 1 < n.corner && (ahead ? z > z1 : z < z1)) continue;
        return lerp(skin(u0, y), skin(u1, y), clampf((z - z0) / (z1 - z0), 0, 1));
    }
    return skin(ahead ? 2.0f : 3.0f, y);
}

// f 0 the belt .. 1 the head of the glass .. 2 where the roof lies flat.
Vec3 Build::house(float ub, float ur, float f, float lift) const {
    const Vec3 b = base.at(ub), r = roof.at(ur), nrm = normalizeSafe(base.normal(ub) + roof.normal(ur), Vec3(1, 0, 0));
    const float mid = .5f * (s.z1 + s.z2), t = r.z > mid ? (r.z - mid) / (s.z1 - mid) : (r.z - mid) / (mid - s.z2);
    const float q = std::min(r.x / roof.side(clampf(r.z, roof.zR(), roof.zF())), 1.0f);
    const float head = roofY - s.roofRound - s.roofCrown * q * q - (t > 0 ? s.dropF : s.dropR) * t * t, foot = topY(b.x, b.z) - .012f;
    // Over the head of the glass the metal goes on at the slope the glass had and bends until it lies flat:
    // a raked windscreen runs into the roof, an upright side turns over a round edge.
    const float g = std::min(f, 1.0f), run = std::max(dot(b - r, nrm), 0.0f), sn = std::min(run / std::sqrt(run * run + sq(std::max(head - foot, .05f))), .86f);
    const float a = lerpf(std::asin(sn), HALF_PI, std::max(f - 1, 0.0f)), cs = std::sqrt(1 - sn * sn), bend = f > 1 ? s.roofRound / (1 - sn) : 0.0f;
    const float room = .40f * (s.z1 - s.z2), full = std::max(bend * cs, 1e-4f);
    const float out = lift + s.belly * 4 * g * (1 - g) - bend * (cs - std::cos(a)) * std::min(room / full, 1.0f);
    Vec3 p = Vec3(lerpf(b.x, r.x, g), lerpf(foot, head, g) + bend * (std::sin(a) - sn), lerpf(b.z, r.z, g)) + nrm * out;
    p.x = ub <= 0 || ub >= 5 ? 0.0f : std::max(p.x, 0.0f);
    return p;
}

// ============================ laid on the metal ==============================
void Build::metal(std::vector<Facet>& on, const Vec3& out, const Vec3 (&p)[4], const Q (&q)[4]) {
    // Split like quad() does.
    const bool ac = lengthSq(p[2] - p[0]) <= lengthSq(p[3] - p[1]);
    quad(m.paint, out, p[0], p[1], p[2], p[3], ink::body);
    const float whole = (q[1].u - q[0].u) * (q[2].y - q[0].y) - (q[2].u - q[0].u) * (q[1].y - q[0].y);
    if (std::fabs(whole) > 1e-6f) {
        const float s1 = ((q[3].u - q[0].u) * (q[2].y - q[0].y) - (q[2].u - q[0].u) * (q[3].y - q[0].y)) / whole, s2 = ((q[1].u - q[0].u) * (q[3].y - q[0].y) - (q[3].u - q[0].u) * (q[1].y - q[0].y)) / whole;
        if (length(p[0] + (p[1] - p[0]) * s1 + (p[2] - p[0]) * s2 - p[3]) < .0012f) { on.push_back({ { q[0], q[1], q[2], q[3] }, { p[0], p[1], p[2] }, 4 }); return; }
    }
    for (int t = 0; t < 2; ++t) {
        const int i[3] = { ac || t == 0 ? 0 : 1, ac ? 1 + t : t == 0 ? 1 : 2, ac ? 2 + t : 3 };
        const Facet f{ { q[i[0]], q[i[1]], q[i[2]], q[i[2]] }, { p[i[0]], p[i[1]], p[i[2]] }, 3 };
        if (std::fabs((f.q[1].u - f.q[0].u) * (f.q[2].y - f.q[0].y) - (f.q[2].u - f.q[0].u) * (f.q[1].y - f.q[0].y)) > 1e-8f) on.push_back(f);
    }
}
size_t Build::cell(float u) const {                      // the stretch between two stations with u in it
    size_t lo = 0, hi = m_ring.size() - 1;
    while (hi - lo > 1) { const size_t k = (lo + hi) / 2; (m_ring[k].u <= u ? lo : hi) = k; }
    return lo;
}
// Inside a quad: on the same side of all its edges.
bool Build::within(const Facet& f, const Q& c) const {
    float lo = 0, hi = 0;
    for (int e = 0; e < f.n; ++e) {
        const Q &a = f.q[e], &b = f.q[(e + 1) % f.n];
        const float k = (b.u - a.u) * (c.y - a.y) - (c.u - a.u) * (b.y - a.y);
        lo = std::min(lo, k); hi = std::max(hi, k);
    }
    return lo > -1e-5f || hi < 1e-5f;
}
Vec3 Build::wall(float u, float y, float lift) const {
    const size_t c = cell(clampf(u, 0, 4.9999f));
    for (size_t i = m_from[c]; i < m_from[c + 1]; ++i) {
        const Facet& f = m_wall[i];
        const Q &a = f.q[0], &b = f.q[1], &d = f.q[2];
        const float det = (b.u - a.u) * (d.y - a.y) - (d.u - a.u) * (b.y - a.y);
        const float s1 = ((u - a.u) * (d.y - a.y) - (d.u - a.u) * (y - a.y)) / det, s2 = ((b.u - a.u) * (y - a.y) - (u - a.u) * (b.y - a.y)) / det;
        if (f.n == 3 ? s1 < -1e-3f || s2 < -1e-3f || s1 + s2 > 1.001f : !within(f, { u, y })) continue;
        return f.p[0] + (f.p[1] - f.p[0]) * s1 + (f.p[2] - f.p[0]) * s2 + s.tub.normal(u) * lift;
    }
    return skin(u, y, lift);                             // over the shoulder or under the sill
}
void Build::lay(const std::vector<Facet>& on, size_t from, size_t to, SimpleMeshData& mesh, const Q (&q)[4], float lift, const Vec3& col, bool top) {
    float u0 = 9, u1 = -9, y0 = 9, y1 = -9;
    for (const Q& c : q) { u0 = std::min(u0, c.u); u1 = std::max(u1, c.u); y0 = std::min(y0, c.y); y1 = std::max(y1, c.y); }
    for (size_t i = from; i < to; ++i) {
        const Facet& f = on[i];
        const Q *t = f.q;
        if (std::max({ t[0].u, t[1].u, t[2].u, t[3].u }) <= u0 || std::min({ t[0].u, t[1].u, t[2].u, t[3].u }) >= u1 || std::max({ t[0].y, t[1].y, t[2].y, t[3].y }) <= y0 || std::min({ t[0].y, t[1].y, t[2].y, t[3].y }) >= y1) continue;
        const float det = (t[1].u - t[0].u) * (t[2].y - t[0].y) - (t[2].u - t[0].u) * (t[1].y - t[0].y);
        // The piece of the shape that lies on this facet: cut by its three edges.
        Q poly[12], next[12];
        int n0 = 4;
        for (int k = 0; k < 4; ++k) poly[k] = q[k];
        for (int e = 0; e < f.n && n0; ++e) {
            const Q &a = t[e], &b = t[(e + 1) % f.n];
            auto side = [&](const Q& c) { return ((b.u - a.u) * (c.y - a.y) - (c.u - a.u) * (b.y - a.y)) * (det > 0 ? 1.0f : -1.0f); };
            int n1 = 0;
            for (int k = 0; k < n0; ++k) {
                const Q &c = poly[k], &d = poly[(k + 1) % n0];
                const float sc = side(c), sd = side(d);
                if (sc >= 0) next[n1++] = c;
                if ((sc >= 0) != (sd >= 0)) { const float w = sc / (sc - sd); next[n1++] = { c.u + (d.u - c.u) * w, c.y + (d.y - c.y) * w }; }
            }
            n0 = n1;
            for (int k = 0; k < n0; ++k) poly[k] = next[k];
        }
        Vec3 p[12];
        for (int k = 0; k < n0; ++k) {
            const Q& c = poly[k];
            const float s1 = ((c.u - t[0].u) * (t[2].y - t[0].y) - (t[2].u - t[0].u) * (c.y - t[0].y)) / det, s2 = ((t[1].u - t[0].u) * (c.y - t[0].y) - (c.u - t[0].u) * (t[1].y - t[0].y)) / det;
            p[k] = f.p[0] + (f.p[1] - f.p[0]) * s1 + (f.p[2] - f.p[0]) * s2 + (top ? Vec3(0, 1, 0) : s.tub.normal(c.u)) * lift;
        }
        const Vec3 out = top ? Vec3(0, 1, 0) : s.tub.normal((t[0].u + t[1].u + t[2].u) / 3);
        for (int k = 1; k + 1 < n0; ++k) if (lengthSq(cross(p[k] - p[0], p[k + 1] - p[0])) > 1e-12f) tri(mesh, out, p[0], p[k], p[k + 1], col);
    }
}
void Build::patch(SimpleMeshData& to, Q a, Q b, Q c, Q d, float lift, const Vec3& col) {
    if (lod == 2) {                                      // the wall has five facets round it: one piece on each will do
        const float um = std::min(a.u, d.u), uM = std::max(b.u, c.u);
        auto at = [&](const Q& p, const Q& q, float u) { const float t = saturate((u - p.u) / (std::fabs(q.u - p.u) < 1e-5f ? 1 : q.u - p.u)); return wall(lerpf(p.u, q.u, t), lerpf(p.y, q.y, t), lift + .014f); };
        for (float u = std::floor(std::min(um, uM)); u < std::max(um, uM); u += 1) {
            const float u0 = std::max(u, std::min(um, uM)), u1 = std::min(u + 1, std::max(um, uM));
            if (u1 - u0 > .01f) quad(to, s.tub.normal(.5f * (u0 + u1)), at(a, b, u0), at(a, b, u1), at(d, c, u1), at(d, c, u0), col);
        }
        return;
    }
    const float u0 = std::min({ a.u, b.u, c.u, d.u }), u1 = std::max({ a.u, b.u, c.u, d.u });
    lay(m_wall, m_from[cell(clampf(u0, 0, 4.9999f))], m_from[cell(clampf(u1, 0, 4.9999f)) + 1], to, { a, b, c, d }, lift, col, false);
}
// A line has a width: across it, in metres, however fast u runs there.
void Build::seam(const std::vector<Q>& line, float wide, const Vec3& col) {
    if (lod) return;
    for (size_t i = 0; i + 1 < line.size(); ++i) {
        const Q a = line[i], b = line[i + 1];
        const float um = clampf(.5f * (a.u + b.u), .05f, 4.95f), scale = length(s.tub.at(um + .02f) - s.tub.at(um - .02f)) / .04f;
        const float dx = (b.u - a.u) * scale, dy = b.y - a.y, size = std::sqrt(dx * dx + dy * dy), k = .5f * wide / std::max(size, 1e-4f), eu = -dy * k / scale, ey = dx * k;
        patch(m.trim, { a.u - eu, a.y - ey }, { b.u - eu, b.y - ey }, { b.u + eu, b.y + ey }, { a.u + eu, a.y + ey }, .0025f, col);
    }
}
void Build::lidSeam(const std::vector<Q>& line, float wide) {
    for (size_t i = 0; i + 1 < line.size() && !lod; ++i) {
        const Q a = line[i], b = line[i + 1];
        const float dx = b.u - a.u, dz = b.y - a.y, k = .5f * wide / std::max(std::sqrt(dx * dx + dz * dz), 1e-4f), ex = -dz * k, ez = dx * k;
        lay(m_lids, 0, m_lids.size(), m.trim, { { a.u - ex, a.y - ez }, { b.u - ex, b.y - ez }, { b.u + ex, b.y + ez }, { a.u + ex, a.y + ez } }, .0025f, ink::gap, true);
    }
}
void Build::band(SimpleMeshData& to, float u0, float u1, float y, float half, float out, const Vec3& col, int steps, float rise) {
    if (lod) steps = std::max(2, steps / 2);
    // Five points across: the back edges on the body, a face with its corners taken off.
    auto cut = [&](float u, int k) {
        static const float up[4] = { 1, .62f, -.62f, -1 }, off[4] = { -.02f, 1, 1, -.02f };
        const float yy = y + rise * (u - u0) / (u1 - u0);
        const Vec3 p = wall(u, yy), nrm = s.tub.normal(u);
        Vec3 q = p + nrm * (off[k] < 0 ? -.03f : out) + Vec3(0, up[k] * half, 0);
        if (u <= 0 || u >= 5) q.x = 0;
        return q;
    };
    for (int i = 0; i < steps; ++i) {
        const float a = lerpf(u0, u1, (float)i / (float)steps), b = lerpf(u0, u1, (float)(i + 1) / (float)steps);
        for (int k = 0; k < 3; ++k) {
            if (lod && k != 1) { if (k == 2) continue; }
            quad(to, s.tub.normal(.5f * (a + b)) + Vec3(0, k == 0 ? 1.0f : k == 2 ? -1.0f : 0.0f, 0), cut(a, k), cut(b, k), cut(b, k + 1), cut(a, k + 1), col);
        }
    }
    for (float u : { u0, u1 })                           // the ends, unless they are on the centre line
        if (u > .01f && u < 4.99f) {
            const Vec3 d = s.tub.at(u + (u == u0 ? -.05f : .05f)) - s.tub.at(u);
            quad(to, d, cut(u, 0), cut(u, 1), cut(u, 2), cut(u, 3), col);
        }
}

// ============================= lower body ====================================
void Build::body() {
    const Loop& L = s.tub;
    m_ring.clear();
    for (int i = 0; i < n.nose; ++i) m_ring.push_back({ (float)i / (float)n.nose, -1, -1, L.at((float)i / (float)n.nose).z, false });
    std::vector<Station> side;
    const float R = s.info.wheel + s.gapR, hub = s.info.wheel;
    auto cutAt = [&](float z) {
        for (float axle : { s.info.axleF, s.info.axleR })
            if (std::fabs(z - axle) < R - .003f) return hub + std::sqrt(R * R - sq(z - axle));
        return -1.0f;
    };
    // Where a wheel is close to the end of the car its arch runs on into the corner, along the facets.
    auto place = [&](float z, float a, float b) {
        Station q{ L.uz(z), a, b, z, false };
        const bool ahead = z > L.zF();
        if (ahead || z < L.zR()) {
            const float t = std::asin(clampf(ahead ? (z - L.zF()) / L.cfz : (L.zR() - z) / L.crz, 0, 1)) / HALF_PI;
            q.u = ahead ? 2 - t : 3 + t;
            q.chord = true;
        }
        return q;
    };
    if (n.arch)
        for (float axle : { s.info.axleF, s.info.axleR }) {
            if (axle + R > L.front || axle - R < L.rear) continue;       // the wheel is not under this part
            for (int i = 0; i <= n.arch; ++i) {
                const float z = axle + R * std::cos(PI * (float)i / (float)n.arch), y = hub + R * std::sin(PI * (float)i / (float)n.arch);
                side.push_back(place(z, i == 0 ? -1 : y, i == n.arch ? -1 : y));
            }
        }
    for (int i = 0; i <= n.corner; ++i)
        for (float u : { 1 + (float)i / (float)n.corner, 4 - (float)i / (float)n.corner }) {
            const float c = n.arch ? cutAt(L.at(u).z) : -1;
            side.push_back({ u, c, c, L.at(u).z, false });
        }
    auto plain = [&](float z) {                          // a station of its own, unless one is there already
        if (z >= L.zF() || z <= L.zR()) return;
        for (const Station& q : side) if (std::fabs(q.z - z) < .02f) return;
        const float c = n.arch ? cutAt(z) : -1;
        side.push_back({ L.uz(z), c, c, z, false });
    };
    plain(base.zF()); plain(base.zR());
    if (s.bed0 != s.bed1) { plain(s.bed0); plain(s.bed1); }
    if (!lod) for (const P2& p : s.top) plain(p.z);      // where the shoulder bends
    std::sort(side.begin(), side.end(), [](const Station& a, const Station& b) { return a.u < b.u - 1e-6f || (std::fabs(a.u - b.u) <= 1e-6f && a.cutA < b.cutA); });
    const float gapMax = (lod == 0 ? .42f : lod == 1 ? 1.4f : 9.0f) / (L.zF() - L.zR());
    for (size_t i = 0; i < side.size(); ++i) {
        m_ring.push_back(side[i]);
        if (i + 1 == side.size()) break;
        const float g = side[i + 1].u - side[i].u;
        const int more = side[i].u < 2 || side[i + 1].u > 3 ? 0 : (int)(g / gapMax);
        for (int k = 1; k <= more; ++k) {
            const float u = side[i].u + g * (float)k / (float)(more + 1), c = n.arch ? cutAt(lerpf(L.zF(), L.zR(), u - 2)) : -1;
            m_ring.push_back({ u, c, c, lerpf(L.zF(), L.zR(), u - 2), false });
        }
    }
    for (int i = 1; i <= n.nose; ++i) m_ring.push_back({ 4 + (float)i / (float)n.nose, -1, -1, L.at(4 + (float)i / (float)n.nose).z, false });

    const float rh = s.round / .68f, cr = s.crease;
    const std::vector<float> rows = lod == 0 ? std::vector<float>{ 0, .12f, .5f * cr, cr - .05f, cr + .01f, 1 - rh, 1 - .36f * rh, 1 }
                                  : lod == 1 ? std::vector<float>{ 0, cr, 1 - rh, 1 } : std::vector<float>{ 0, cr, 1 };
    // The shoulder of a station on a facet is on the line between the facet's corners too.
    auto head = [&](const Station& q) {
        if (!q.chord) return edgeY(q.u);
        const float k = q.u * (float)n.corner, u0 = std::floor(k) / (float)n.corner, u1 = u0 + 1 / (float)n.corner, z0 = L.at(u0).z, z1 = L.at(u1).z;
        return lerpf(edgeY(u0), edgeY(u1), clampf((q.z - z0) / (z1 - z0), 0, 1));
    };
    m_wall.clear(); m_lids.clear(); m_from.clear();
    for (size_t i = 0; i + 1 < m_ring.size(); ++i) {
        const Station &a = m_ring[i], &b = m_ring[i + 1];
        m_from.push_back(m_wall.size());
        if (b.u - a.u < 1e-5f) continue;
        const Vec3 out = L.normal(.5f * (a.u + b.u));
        const float ta = head(a), tb = head(b), la = along(s.low, a.z), lb = along(s.low, b.z);
        for (size_t k = 0; k + 1 < rows.size(); ++k) {
            const float a0 = std::max(lerpf(la, ta, rows[k]), a.cutB), a1 = std::max(lerpf(la, ta, rows[k + 1]), a.cutB);
            const float b0 = std::max(lerpf(lb, tb, rows[k]), b.cutA), b1 = std::max(lerpf(lb, tb, rows[k + 1]), b.cutA);
            metal(m_wall, out, { at(a, a0), at(b, b0), at(b, b1), at(a, a1) }, { { a.u, a0 }, { b.u, b0 }, { b.u, b1 }, { a.u, a1 } });
        }
        // Turned under at the sill.
        if (a.cutB < 0 && b.cutA < 0 && lod < 2) {
            const Vec3 p = at(a, la), q = at(b, lb), pi = p - L.normal(a.u) * .10f, qi = q - L.normal(b.u) * .10f;
            quad(m.trim, Vec3(0, -1, 0), p, q, Vec3(std::max(qi.x, 0.0f), q.y + .01f, qi.z), Vec3(std::max(pi.x, 0.0f), p.y + .01f, pi.z), ink::dark);
        }
    }
    m_from.push_back(m_wall.size());
    if (lod < 2) arches();
    lids();
    if (s.bed0 != s.bed1) bed();
    const float y = along(s.low, 0) + .03f, x = L.half - .22f;               // what is under the floor, so the street does not show through
    quad(m.trim, Vec3(0, -1, 0), Vec3(0, y, L.front - .3f), Vec3(x, y, L.front - .3f), Vec3(x, y, L.rear + .3f), Vec3(0, y, L.rear + .3f), ink::dark);
}

void Build::arches() {
    const Loop& L = s.tub;
    const float R = s.info.wheel + s.gapR, hub = s.info.wheel;
    for (float axle : { s.info.axleF, s.info.axleR }) {
        if (axle + R > L.front || axle - R < L.rear) continue;
        const float inner = s.info.track - s.tread;
        for (int i = 0; i < n.arch; ++i) {
            auto on = [&](int k) { const float a = PI * (float)k / (float)n.arch; return Vec3(0, hub + R * std::sin(a), axle + R * std::cos(a)); };
            const Vec3 a = on(i), b = on(i + 1), in = Vec3(0, hub, axle) - (a + b) * .5f;
            const float xa = hull(a.z, a.y).x, xb = hull(b.z, b.y).x;
            const Vec3 ea(xa, a.y, a.z), eb(xb, b.y, b.z), la(xa - .035f, a.y, a.z), lb(xb - .035f, b.y, b.z), wa(inner, a.y, a.z), wb(inner, b.y, b.z);
            if (!lod) quad(m.paint, in, ea, eb, lb, la, ink::body);
            quad(m.trim, in, lod ? ea : la, lod ? eb : lb, wb, wa, ink::dark);
            tri(m.trim, Vec3(1, 0, 0), wa, wb, Vec3(inner, hub, axle), ink::dark);
        }
        const float y = along(s.low, axle);                 // and down to the sill
        for (float e : { -1.0f, 1.0f }) {
            const float z = axle + e * R, x = hull(z, hub).x;
            quad(m.trim, Vec3(0, 0, -e), Vec3(x, hub, z), Vec3(inner, hub, z), Vec3(inner, y, z), Vec3(hull(z, y).x, y, z), ink::dark);
        }
        quad(m.trim, Vec3(1, 0, 0), Vec3(inner, hub, axle - R), Vec3(inner, hub, axle + R), Vec3(inner, y - .04f, axle + R), Vec3(inner, y - .04f, axle - R), ink::dark);
    }
}

// Bonnet, boot and the ledge beside the cabin. Across, the columns stand where the
// corners of the wall do, so a lid ends in exactly the wall's own edge.
void Build::lids() {
    const Loop& L = s.tub;
    const int cols = n.nose + n.corner;
    auto edge = [&](float u) { return skin(u, edgeY(u)); };
    auto column = [&](int j) { return j <= n.nose ? (float)j / (float)n.nose : 1 + (float)(j - n.nose) / (float)n.corner; };
    std::vector<float> qF, qR;
    for (int j = 0; j <= cols; ++j) { qF.push_back(edge(column(j)).x / edge(2).x); qR.push_back(edge(5 - column(j)).x / edge(3).x); }
    auto zAt = [&](float u) { return lerpf(L.zF(), L.zR(), u - 2); };
    auto point = [&](float u, int j) {
        const Vec3 e = edge(u);
        const float q = lerpf(qF[(size_t)j], qR[(size_t)j], saturate(u - 2));
        return j == cols ? e : Vec3(e.x * q, topY(L.side(zAt(u)) * q, zAt(u)), e.z);
    };
    std::vector<float> rows;
    for (const Station& q : m_ring) if (q.u >= 2 && q.u <= 3 && (rows.empty() || q.u - rows.back() > 1e-5f)) rows.push_back(q.u);
    const float zf = base.zF() - .001f, zr = base.zR() + .001f;
    const Vec3 up(0, 1, 0);
    auto lidCell = [&](const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d) { metal(m_lids, up, { a, b, c, d }, { { a.x, a.z }, { b.x, b.z }, { c.x, c.z }, { d.x, d.z } }); };
    for (size_t i = 0; i + 1 < rows.size(); ++i) {
        const float a = rows[i], b = rows[i + 1];
        const bool lidHere = zAt(b) >= zf || zAt(a) <= zr;
        const bool bedHere = s.bed0 != s.bed1 && zAt(a) <= s.bed0 + .001f && zAt(b) >= s.bed1 - .001f;
        if (!lidHere) {
            const Vec3 ea = edge(a), eb = edge(b);
            const float xa = base.side(zAt(a)) - .015f, xb = base.side(zAt(b)) - .015f;
            quad(m.paint, up, ea, eb, Vec3(xb, topY(xb, eb.z), eb.z), Vec3(xa, topY(xa, ea.z), ea.z), ink::body);
            continue;
        }
        for (int j = 0; j < cols; ++j)
            if (!bedHere || j >= n.nose) lidCell(point(a, j), point(a, j + 1), point(b, j + 1), point(b, j));
        if (bedHere) {
            const Vec3 a1 = point(a, n.nose), b1 = point(b, n.nose), a0(a1.x, s.bedY, a1.z), b0(b1.x, s.bedY, b1.z);
            quad(m.paint, Vec3(-1, 0, 0), a1, b1, b0, a0, ink::body);
            quad(m.trim, up, a0, b0, Vec3(0, s.bedY, b1.z), Vec3(0, s.bedY, a1.z), ink::plastic);
            for (float z : { s.bed0, s.bed1 }) {
                const Vec3 &t = z == s.bed0 ? a1 : b1, &f = z == s.bed0 ? a0 : b0;
                if (std::fabs(t.z - z) > .01f) continue;
                const float ym = topY(0, t.z);
                quad(m.paint, Vec3(0, 0, z == s.bed0 ? -1.0f : 1.0f), t, f, Vec3(0, s.bedY, t.z), Vec3(0, ym, t.z), ink::body);
            }
        }
    }
    // The two ends, rounded like the outline.
    for (int end = 0; end < 2; ++end)
        for (int j = 0; j < cols; ++j) {
            const float u = end ? 3.0f : 2.0f, k0 = column(j), k1 = column(j + 1);
            const Vec3 a = point(u, j), b = point(u, j + 1), c = edge(end ? 5 - k1 : k1), d = edge(end ? 5 - k0 : k0);
            if (lod) { lidCell(a, b, c, d); continue; }
            auto mid = [&](const Vec3& p, const Vec3& q, float k) { Vec3 h = (p + q) * .5f; if (k < 2) h.y = topY(h.x, h.z); return h; };
            const Vec3 e = mid(b, c, k1), f = mid(a, d, k0);
            lidCell(a, b, e, f);
            lidCell(f, e, c, d);
        }
}

void Build::bed() {
    // The wheels come up through the floor.
    const float R = s.info.wheel + s.gapR;
    if (s.info.axleR - R > s.tub.rear && lod < 2 && s.info.wheel + R > s.bedY)
        box(m.paint, Vec3(s.info.track - .02f, .5f * (s.bedY + s.info.wheel + R), s.info.axleR), Vec3(.13f, .5f * (s.info.wheel + R - s.bedY) + .03f, R * .85f), ink::body);
    if (lod) return;
    for (float x = .10f; x < .62f; x += .13f) {          // ribs of the liner
        const float z = .5f * (s.bed0 + s.bed1), h = .5f * (s.bed0 - s.bed1) - .02f;
        box(m.trim, Vec3(x, s.bedY + .006f, z), Vec3(.022f, .008f, h), ink::plastic * 1.4f);
    }
}

// ================================= cabin =====================================
void Build::cabin() {
    struct Post { float b, r; int pane; };               // pane: what lies between this one and the next
    std::vector<Post> posts;
    const bool open = s.hat == Hat::Folded, cloth = s.hat == Hat::Cloth;
    const int cols = n.nose + n.corner;
    for (int i = 0; i < n.nose; ++i) { const float u = (float)i / (float)n.nose; posts.push_back({ u, u, (int)NyCarPane::Screen }); }
    for (int i = 0; i < n.corner; ++i) { const float u = 1 + (float)i / (float)n.corner; posts.push_back({ u, u, -1 }); }
    posts.push_back({ 2, 2, -1 });
    const size_t sideFrom = posts.size() - 1;
    auto side = [&](float zb, float zr, int pane) { posts.push_back({ base.uz(zb), roof.uz(zr), pane }); };
    for (size_t i = 0; i < s.win.size(); ++i) {
        const Edge& e = s.win[i];
        const bool first = i == 0, last = i + 1 == s.win.size();
        if (!first) side(e.base + (last ? 0 : .5f * s.post), e.roof + (last ? 0 : .5f * s.post), -1);
        if (!last) side(e.base - (first ? 0 : .5f * s.post), e.roof - (first ? 0 : .5f * s.post), (int)NyCarPane::Right);
    }
    if (s.win.empty() && lod < 2) side(.5f * (s.z0 + s.z3), .5f * (s.z1 + s.z2), -1);
    posts.push_back({ 3, 3, -1 });
    const size_t sideTo = posts.size() - 1;
    for (int i = 1; i <= n.corner; ++i) { const float u = 3 + (float)i / (float)n.corner; posts.push_back({ u, u, i == n.corner && s.rearGlass ? (int)NyCarPane::Rear : -1 }); }
    for (int i = 1; i <= n.nose; ++i) { const float u = 4 + (float)i / (float)n.nose; posts.push_back({ u, u, s.rearGlass ? (int)NyCarPane::Rear : -1 }); }

    const float g0 = s.glass0, g1 = s.glass1, low = std::max(s.rearLow, g0);
    const std::vector<float> rows = lod == 0 ? (low > g0 + .02f ? std::vector<float>{ 0, g0, low, .5f * (low + g1), g1, 1, 1.45f, 2 } : std::vector<float>{ 0, g0, .5f * (g0 + g1), g1, 1, 1.45f, 2 })
                                  : lod == 1 ? (low > g0 + .02f ? std::vector<float>{ 0, g0, low, g1, 1, 2 } : std::vector<float>{ 0, g0, g1, 1, 2 }) : std::vector<float>{ 0, .97f, 2 };
    const size_t last = open ? sideFrom : posts.size() - 1;
    for (size_t i = 0; i < last; ++i) {
        const Post &a = posts[i], &b = posts[i + 1];
        const Vec3 out = normalizeSafe(base.normal(.5f * (a.b + b.b)) + Vec3(0, .1f, 0), Vec3(0, 0, 1));
        for (size_t k = 0; k + 1 < rows.size(); ++k) {
            const float f0 = rows[k], f1 = rows[k + 1];
            if (open && f0 >= 1) break;
            const float from = lod == 2 ? 0 : a.pane == (int)NyCarPane::Rear ? low : g0;
            const bool glass = a.pane >= 0 && f0 >= from - 1e-4f && f1 <= (lod == 2 ? .98f : g1 + 1e-4f);
            auto cell = [&](SimpleMeshData& to, float lift, const Vec3& look, const Vec3& col) {
                quad(to, look, house(a.b, a.r, f0, lift), house(b.b, b.r, f0, lift), house(b.b, b.r, f1, lift), house(a.b, a.r, f1, lift), col);
            };
            if (glass) {
                if (lod) { cell(m.gloss, 0, out, ink::window); if (open) cell(m.gloss, -.004f, -out, ink::window * .7f); continue; }
                if (a.pane != (int)NyCarPane::Right) { cell(m.pane[a.pane], -.006f, out, ink::body); continue; }
                both = false;
                cell(m.pane[(int)NyCarPane::Right], -.006f, out, ink::body);
                both = true;
                continue;
            }
            const bool top = f0 >= 1;
            const Vec3 look = top ? out + Vec3(0, 1.2f, 0) : out;
            if (cloth && i >= sideFrom) cell(m.trim, 0, look, ink::canvas);
            else if (top && s.roofCol.x >= 0) cell(m.trim, 0, look, s.roofCol);
            else cell(m.paint, 0, look, ink::body);
            if ((n.inside || open) && f1 <= 1) cell(m.trim, -.03f, -out, open ? ink::plastic : Vec3(.12f, .118f, .11f));
        }
    }
    if (!lod) {
        // The left windows are the right ones seen in a mirror.
        SimpleMeshData& l = m.pane[(int)NyCarPane::Left] = m.pane[(int)NyCarPane::Right];
        for (SimpleVertex& v : l.verts) { v.pos.x = -v.pos.x; v.nrm.x = -v.nrm.x; }
        for (size_t i = 0; i + 2 < l.idx.size(); i += 3) std::swap(l.idx[i + 1], l.idx[i + 2]);
        // Every pane sits in a gasket, and leaves teeth in it when it goes.
        for (size_t i = 0; i < last;) {
            size_t j = i;
            while (j < last && posts[j].pane == posts[i].pane && (j == i || posts[i].pane != (int)NyCarPane::Right)) ++j;
            const int pane = posts[i].pane;
            if (pane >= 0) {
                const float f0 = pane == (int)NyCarPane::Rear ? low : g0;
                const bool toMiddle0 = i == 0, toMiddle1 = j + 1 == posts.size();
                const float wide = length(house(posts[j].b, posts[j].r, f0) - house(posts[i].b, posts[i].r, f0)), high = length(house(posts[i].b, posts[i].r, g1) - house(posts[i].b, posts[i].r, f0));
                const float dt = .022f / std::max(wide, .1f), df = .022f / std::max(high, .1f) * (g1 - f0);
                auto at = [&](float t, float f, float lift) {
                    const float k = t * (float)(j - i);
                    const size_t c = std::min(i + (size_t)k, j - 1);
                    const float w = k - (float)(c - i);
                    return house(lerpf(posts[c].b, posts[c + 1].b, w), lerpf(posts[c].r, posts[c + 1].r, w), f, lift);
                };
                SimpleMeshData& frame = s.chromed && !(cloth && i >= sideFrom) ? m.gloss : m.trim;
                const Vec3 col = s.chromed ? ink::chrome : ink::rubber, out = base.normal(.5f * (posts[i].b + posts[j].b));
                const float t0 = toMiddle0 ? 0 : dt, t1 = toMiddle1 ? 1 : 1 - dt;
                for (size_t c = 0; c < j - i; ++c) {
                    const float a = std::max((float)c / (float)(j - i), t0 * (c ? 0 : 1)), b = std::min((float)(c + 1) / (float)(j - i), c + 1 == j - i ? t1 : 1.0f);
                    const float ao = c ? a : 0, bo = c + 1 == j - i ? 1 : b;
                    quad(frame, out, at(ao, f0, .004f), at(bo, f0, .004f), at(b, f0 + df, .002f), at(a, f0 + df, .002f), col);
                    quad(frame, out, at(ao, g1, .004f), at(bo, g1, .004f), at(b, g1 - df, .002f), at(a, g1 - df, .002f), col);
                }
                if (!toMiddle0) quad(frame, out, at(0, f0, .004f), at(dt, f0 + df, .002f), at(dt, g1 - df, .002f), at(0, g1, .004f), col);
                if (!toMiddle1) quad(frame, out, at(1, f0, .004f), at(1 - dt, f0 + df, .002f), at(1 - dt, g1 - df, .002f), at(1, g1, .004f), col);
                const int teeth = (int)(wide / .11f) + 2;
                uint32_t dice = 2166136261u ^ (uint32_t)(pane * 977 + (int)i * 131 + (int)m.id * 7919);
                auto roll = [&] { dice = dice * 1664525u + 1013904223u; return (float)(dice >> 16) / 65536.0f; };
                const bool right = pane == (int)NyCarPane::Right;
                both = !right;
                for (int k = 0; k < teeth; ++k) {
                    const float a = (float)k / (float)teeth, b = (float)(k + 1) / (float)teeth;
                    const float up = roll(), down = roll();
                    if (up > .25f) tri(m.shard[pane], out, at(a, f0, -.006f), at(b, f0, -.006f), at(lerpf(a, b, roll()), f0 + (g1 - f0) * (.08f + .22f * up), -.006f), ink::body);
                    if (down > .45f) tri(m.shard[pane], out, at(a, g1, -.006f), at(b, g1, -.006f), at(lerpf(a, b, roll()), g1 - (g1 - f0) * (.05f + .2f * down), -.006f), ink::body);
                }
                both = true;
            }
            i = std::max(j, i + 1);
        }
        SimpleMeshData& ls = m.shard[(int)NyCarPane::Left] = m.shard[(int)NyCarPane::Right];
        for (SimpleVertex& v : ls.verts) { v.pos.x = -v.pos.x; v.nrm.x = -v.nrm.x; }
        for (size_t i = 0; i + 2 < ls.idx.size(); i += 3) std::swap(ls.idx[i + 1], ls.idx[i + 2]);
        if (s.splitScreen) {
            for (int k = 0; k < 4; ++k) {
                const float f0 = lerpf(g0, g1, .25f * (float)k), f1 = lerpf(g0, g1, .25f * (float)(k + 1)), w = .018f;
                const Vec3 a = house(0, 0, f0, .012f), b = house(0, 0, f1, .012f), x(w, 0, 0), in(0, 0, -.022f);
                quad(m.trim, Vec3(0, .3f, 1), a, a + x, b + x, b, ink::rubber);
                quad(m.trim, Vec3(1, 0, 0), a + x, a + x + in, b + x + in, b + x, ink::rubber);
            }
        }
    }
    if (open) {
        for (int i = 0; i < cols && lod < 2; ++i) {              // the head of the windscreen has a top
            const Post &a = posts[(size_t)i], &b = posts[(size_t)i + 1];
            quad(m.paint, Vec3(0, 1, 0), house(a.b, a.r, 1), house(b.b, b.r, 1), house(b.b, b.r, 1, -.03f), house(a.b, a.r, 1, -.03f), ink::body);
        }
        return;
    }
    // The roof, in the manner of the lids.
    auto edge = [&](float u) { return house(u, u, 2); };
    auto column = [&](int j) { return j <= n.nose ? (float)j / (float)n.nose : 1 + (float)(j - n.nose) / (float)n.corner; };
    std::vector<Vec3> sides;
    for (size_t i = sideFrom; i <= sideTo; ++i) sides.push_back(house(posts[i].b, posts[i].r, 2));
    const float xf = sides.front().x, xr = sides.back().x;
    // Between the bend over the windscreen and the one over the rear window, column by column.
    auto point = [&](size_t i, int j) {
        const Vec3 f = edge(column(j)), e = edge(5 - column(j));
        const float t = saturate((sides[i].z - sides.front().z) / std::min(sides.back().z - sides.front().z, -.01f)), qf = f.x / xf, qe = e.x / xr, q = lerpf(qf, qe, t);
        auto over = [&](const Vec3& p, float at) { return p.y + s.roofCrown * (1 - at * at); };
        return Vec3(sides[i].x * q, over(sides[i], q) + lerpf(f.y - over(sides.front(), qf), e.y - over(sides.back(), qe), t), lerpf(f.z, e.z, t));
    };
    SimpleMeshData& to = cloth || s.roofCol.x >= 0 ? m.trim : m.paint;
    const Vec3 col = cloth ? ink::canvas : s.roofCol.x >= 0 ? s.roofCol : ink::body, up(0, 1, 0);
    for (int j = 0; j < cols; ++j) {
        for (size_t i = 0; i + 1 < sides.size(); ++i) quad(to, up, point(i, j), point(i, j + 1), point(i + 1, j + 1), point(i + 1, j), col);
    }
    if (n.inside)
        for (size_t i = 0; i + 1 < sides.size(); ++i) {
            const Vec3 a = sides[i] - Vec3(.03f, .035f, 0), b = sides[i + 1] - Vec3(.03f, .035f, 0);
            quad(m.trim, Vec3(0, -1, 0), a, b, Vec3(0, b.y + .02f, b.z), Vec3(0, a.y + .02f, a.z), Vec3(.26f, .25f, .23f));
        }
}

} // namespace nycars
} // namespace pm
