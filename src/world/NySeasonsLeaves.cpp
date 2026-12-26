// See NySeasonsLeaves.h.
#include "NySeasonsLeaves.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyseason {
namespace {
int8_t signedByte(float v) { return (int8_t)std::lround(clampf(v, -1.0f, 1.0f) * 127.0f); }
uint8_t byteOf(float v) { return (uint8_t)std::lround(saturate(v) * 255.0f); }
// The square root keeps the dark browns apart in eight bits; tree.hlsl squares it.
uint8_t dye(float linear) { return std::max<uint8_t>(byteOf(std::sqrt(std::max(linear, 0.0f))), 1); }

FallenVert corner(const Vec3& p, const Vec3& n, const Vec3& t, const Vec3& down, float u, float v, float sky, int slice, const Vec3& col, float own) {
    FallenVert q;
    q.pos[0] = p.x; q.pos[1] = p.y; q.pos[2] = p.z;
    q.nrm[0] = signedByte(n.x); q.nrm[1] = signedByte(n.y); q.nrm[2] = signedByte(n.z); q.nrm[3] = signedByte(sky);
    q.tan[0] = signedByte(t.x); q.tan[1] = signedByte(t.y); q.tan[2] = signedByte(t.z); q.tan[3] = dot(cross(n, t), down) < 0 ? -127 : 127;
    q.uv[0] = u; q.uv[1] = v;
    q.slice = (uint8_t)slice; q.r = dye(col.x); q.g = dye(col.y); q.b = dye(col.z);
    q.rnd = byteOf(own); q.hue = 128; q.still = 255; q.out = 0;
    return q;
}
float lattice(int x, int z) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)z * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (float)((h ^ (h >> 16)) & 0xFFFFFFu) / 16777216.0f;
}
float smooth(float x, float z) {
    const int ix = (int)std::floor(x), iz = (int)std::floor(z);
    const float fx = x - (float)ix, fz = z - (float)iz, u = fx * fx * (3 - 2 * fx), v = fz * fz * (3 - 2 * fz);
    return lerpf(lerpf(lattice(ix, iz), lattice(ix + 1, iz), u), lerpf(lattice(ix, iz + 1), lattice(ix + 1, iz + 1), u), v) * 2.0f - 1.0f;
}
// The bank is painted as a mixed street, this bright on the average; its own kind tints it.
const Vec3 kBedMean(.120f, .068f, .026f);
constexpr float kBedGain = 2.5f;                                          // tree.hlsl multiplies by it
} // namespace

float drifting(float x, float z) { return .65f * smooth(x, z) + .35f * smooth(x * 2.7f + 31.0f, z * 2.7f - 17.0f); }

float moundAt(float high, float r) {
    const float s = clampf(high / 12.0f, .4f, 1.2f), t = r / (.70f * s);
    return t < 1.0f ? .075f * s * (1.0f - t * t) : 0.0f;
}

TreeKind fallenKind(int kind, uint32_t& rng) {
    // The wind brings some from the next tree.
    if (kind >= 0 && kind < (int)TreeKind::Count && rnd(rng) < .86f) return (TreeKind)kind;
    static const TreeKind street[8] = { TreeKind::Plane, TreeKind::Plane, TreeKind::Elm, TreeKind::Elm, TreeKind::Oak, TreeKind::Oak, TreeKind::Pear, TreeKind::Locust };
    return street[dice(rng, 8)];
}

Vec3 fallenColour(TreeKind k, uint32_t& rng) {
    const TreeFall& f = treeFall(k);
    const float t = rnd(rng);
    // Most went brown on the ground or just before; some are as they were on the bough.
    const Vec3 c = t < .16f ? lerp(f.early, f.main, rnd(rng)) : t < .58f ? lerp(f.main, f.late, .5f * rnd(rng)) : lerp(f.main, f.late, .6f + .4f * rnd(rng));
    return c * pick(rng, .72f, 1.12f);
}

void cutLeaf(Kit& k, const Vec3& c, const Vec3& n0, float s, const Vec3& col, uint32_t& rng) {
    static const float reach[11] = { .10f, .62f, .34f, .86f, .42f, 1.0f, .42f, .86f, .34f, .62f, .10f };      // half a turn either way of the tip
    const Vec3 n = normalizeSafe(n0, Vec3(0, 1, 0)), a0 = normalizeSafe(cross(std::fabs(n.y) > .9f ? Vec3(1, 0, 0) : Vec3(0, 1, 0), n), Vec3(1, 0, 0)), b0 = cross(n, a0);
    const float hollow = pick(rng, .1f, .35f), spin = rnd(rng) * TWO_PI;
    const Vec3 a = a0 * std::cos(spin) + b0 * std::sin(spin), b = cross(n, a);
    auto point = [&](int j) { const float t = -2.5f + .5f * (float)j; return c + (a * std::sin(t) + b * std::cos(t)) * (s * reach[j]) + n * (s * hollow * reach[j]); };
    for (int j = 0; j < 10; ++j) {
        k.tri(k[NySkin::Plaster], n, c, point(j), point(j + 1), col * (j & 1 ? 1.0f : .88f));
        k.tri(k[NySkin::Plaster], n * -1.0f, c, point(j), point(j + 1), col * .80f);
    }
    k.pipe(k[NySkin::Plaster], c, c - b * (s * .7f) + n * (s * .1f), .002f, col * .6f, 3);
}

void pressDown(Kit& k) {
    const float y = k.at(Vec3(0, 0, 0)).y;
    for (FallenVert& v : k.leaves().verts)
        if (v.slice == kLeafCells) v.pos[1] = std::max(v.pos[1], y + .003f + .002f * std::fabs(drifting(v.pos[0] * 31, v.pos[2] * 31)));
}

void layLeaf(Kit& k, const Vec3& c, const Vec3& up_, int kind, uint32_t& rng, float size, float deep) { layLeaf(k, c, up_, fallenKind(kind, rng), rng, size, deep); }

void layLeaf(Kit& k, const Vec3& c, const Vec3& up_, TreeKind kind, uint32_t& rng, float size, float deep) {
    NyLeaves& m = k.leaves();
    const LeafCells& pic = leafCells(kind);
    const int cell = pic.cell[dice(rng, 3)];
    const float s = pic.size * size * pick(rng, .74f, 1.22f), spin = rnd(rng) * TWO_PI;
    const Vec3 up = normalizeSafe(up_, Vec3(0, 1, 0)), n = k.f.dir(up.x, up.y, up.z);
    Vec3 d = normalizeSafe(Vec3(std::sin(spin), 0, std::cos(spin)) - n * dot(n, Vec3(std::sin(spin), 0, std::cos(spin))), k.f.z);
    const Vec3 w = cross(d, n), at = k.at(c);
    // Paper dries hollow or humped: along its rib by one amount, across it by another.
    const float along = pick(rng, -.16f, .34f), across = pick(rng, -.10f, .30f), lift = pick(rng, 0.0f, .16f);
    const int nl = !k.rough && pic.size > .1f ? 2 : 1, nw = k.rough ? 1 : 2;
    const Vec3 col = fallenColour(kind, rng);
    const float own = rnd(rng), sky = lerpf(1.0f, .38f, saturate(deep)), u0 = (float)(cell % 4) * .25f + .004f, u1 = u0 + .242f, v0 = (float)(cell / 4) * .25f + .004f, v1 = v0 + .242f;
    auto high = [&](float a, float b) {                                   // a along the rib, b across, both -1..1
        const float h = along * a * a + across * std::fabs(b) + lift * a * .5f, low = std::min(along, 0.0f) + std::min(across, 0.0f) - lift * .5f;
        return (h - low) * s * .5f;
    };
    const uint32_t from = (uint32_t)m.verts.size();
    for (int j = 0; j <= nl; ++j) for (int i = 0; i <= nw; ++i) {
        const float a = (float)j / (float)nl * 2 - 1, b = (float)i / (float)nw * 2 - 1;
        const float da = along * 2 * a + lift * .5f, db = b == 0 ? 0.0f : (b > 0 ? across : -across);
        const Vec3 p = at + d * (a * s * .5f) + w * (b * s * .5f) + n * high(a, b);
        m.verts.push_back(corner(p, normalizeSafe(n - d * da * .8f - w * db * .8f, n), w, d * -1.0f, lerpf(u0, u1, (float)i / (float)nw), lerpf(v1, v0, (float)j / (float)nl), sky, kLeafCells, col, own));
    }
    for (int j = 0; j < nl; ++j) for (int i = 0; i < nw; ++i) {
        const uint32_t q = from + (uint32_t)(j * (nw + 1) + i), e = q + (uint32_t)nw + 1;
        for (uint32_t z : { q, q + 1, e + 1, q, e + 1, e }) m.idx.push_back(z);
    }
}

void leafBank(Kit& k, int kind, int nu, int nv, const std::function<Vec3(float, float)>& at, bool round, bool held) {
    NyLeaves& m = k.leaves();
    Vec3 tint(1, 1, 1);
    if (kind >= 0 && kind < (int)TreeKind::Count) {
        const TreeFall& f = treeFall((TreeKind)kind);
        const Vec3 want = lerp(f.main, f.late, .60f) * .55f;
        tint = lerp(tint, Vec3(want.x / kBedMean.x, want.y / kBedMean.y, want.z / kBedMean.z), .60f);
    }
    tint = tint * (1.0f / kBedGain);
    const uint32_t from = (uint32_t)m.verts.size();
    const float hu = .35f / (float)nu, hv = .35f / (float)nv;
    auto point = [&](float u, float v) { return at(round ? u - std::floor(u) : saturate(u), saturate(v)); };
    float top = .02f;
    for (int j = 0; j <= nv; ++j) for (int i = 0; i <= nu; ++i) top = std::max(top, point((float)i / (float)nu, (float)j / (float)nv).y);
    for (int j = 0; j <= nv; ++j) for (int i = 0; i <= nu; ++i) {
        const float u = (float)i / (float)nu, v = (float)j / (float)nv;
        const Vec3 p = point(u, v);
        Vec3 n = cross(point(u + hu, v) - point(u - hu, v), point(u, v + hv) - point(u, v - hv));
        n = normalizeSafe(n.y < 0 ? n * -1.0f : n, Vec3(0, 1, 0));
        const Vec3 wn = k.f.dir(n.x, n.y, n.z), t = normalizeSafe(k.f.x - wn * dot(wn, k.f.x), k.f.x), wp = k.at(p);
        // Seen from above, and drawn out where it is steep, so the picture is not stretched there.
        FallenVert q = corner(wp, wn, t, k.f.z, p.x * 1.05f + p.y * .5f * n.x, p.z * 1.05f + p.y * .5f * n.z, lerpf(.80f, 1.0f, saturate(p.y / top)), kLeafBed, tint, .5f);
        const float out = saturate((v - .52f) / .48f), end = round ? 0.0f : saturate((std::fabs(u * 2 - 1) - .74f) / .26f);
        q.hue = held ? 0 : byteOf(std::max(out, end));                     // how near the rim: tree.hlsl leaves out as many leaves
        m.verts.push_back(q);
    }
    for (int j = 0; j < nv; ++j) for (int i = 0; i < nu; ++i) {
        const uint32_t q = from + (uint32_t)(j * (nu + 1) + i), e = q + (uint32_t)nu + 1;
        for (uint32_t z : { q, q + 1, e + 1, q, e + 1, e }) m.idx.push_back(z);
    }
}

} // namespace nyseason
} // namespace pm
