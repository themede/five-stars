// grow.h - grows a hairstyle on a finished person: hair line, parting, guides that
// lie over one another, locks, hairs between the guides, and the rest directions
// with which the style holds itself against its own weight. docs/anatomy/HAIR.md.
//
//   hair::Style s = hair::bob(body);  HairAsset a = hair::grow(skin, scalp, s);
//
// No fixed coordinates: the hair line comes from the skin maps (the faint shade under
// the hair and the roots are the same line), everything else from marks of the head.
#pragma once
#include "../../../src/hair/HairAsset.h"
#include "../../../src/hair/HairKernel.h"
#include "../../core/base.h"
#include "../../core/noise.h"
#include <functional>
#include <random>

namespace hair {
using namespace pm;

struct Style {
    int   guides = 2000, hairs = 65536;
    float partX = .020f;                    // where the parting runs, metres from the middle
    float partBack = -.035f;                // how far back it goes (z, from the ear hole)
    float lift = .021f;                     // how high the hair from the crown lies over the lowest layer
    float rise = .007f;                     // how high the lowest layer stands off the skin
    float cutY = 1.52f;                     // height of the ends, world, bind pose
    float cutSpread = .016f;                // uneven ends
    float frontLonger = .010f;              // towards the face the ends hang lower
    float curlIn = .9f;                     // the ends turn in to the neck
    float wave = .0035f, wavesPerM = 13;    // soft wave of a lock
    float lockSize = .016f, lock = .42f;    // guides gather into locks this wide, this much at the ends
    float most = .42f;                      // no hair longer than this
};
// Marks of the head the growth asks for, world coordinates of the bind pose.
struct Marks { Vec3 ear, brow, chin, vertex; float side = .072f; };      // side: half width of the face at the temple
struct Scalp { std::vector<uint32_t> tri; std::function<float(const HairRoot&)> at; };     // triangles hair may grow on; metres above the hair line

// How deep the hair under a point lies, by its height over the skin.
inline float under(float h) { return h > .030f ? .0015f : std::max(.0015f, h*.96f); }
inline Vec3 v3(const HairF4& a) { return Vec3(a.x, a.y, a.z); }
inline Vec3 unit(const Vec3& v, const Vec3& or_ = Vec3(0,-1,0)) { return normalizeSafe(v, or_); }
struct Dice { std::mt19937 g; explicit Dice(uint32_t s) : g(s) {} float operator()() { return (float)(g() >> 8)*(1.f/16777216.f); } float in(float a, float b) { return a + (b - a)*(*this)(); } };

// Points spread over the scalp by area, optionally no two closer than `gap`.
inline std::vector<HairRoot> scatter(const HairSkin& s, const Scalp& sc, int want, float gap, Dice& dice, float soft) {
    std::vector<double> sum; double a = 0; for (uint32_t t : sc.tri) { const uint32_t* i = &s.tri[t*3]; a += .5*length(cross(s.p[i[1]] - s.p[i[0]], s.p[i[2]] - s.p[i[0]])); sum.push_back(a); }
    std::vector<HairRoot> out; std::vector<Vec3> at; std::unordered_map<uint64_t, std::vector<int>> grid; const float g = std::max(gap, .001f);
    auto key = [&](const Vec3& p, int x, int y, int z) { return ((uint64_t)(int(std::floor(p.x/g)) + x + 4096) << 42) | ((uint64_t)(int(std::floor(p.y/g)) + y + 4096) << 21) | (uint64_t)(int(std::floor(p.z/g)) + z + 4096); };
    for (int tries = 0; (int)out.size() < want && tries < want*(gap > 0 ? 60 : 4); ++tries) {
        HairRoot r; const double k = dice()*a; r.tri = sc.tri[std::min(sum.size() - 1, (size_t)(std::lower_bound(sum.begin(), sum.end(), k) - sum.begin()))];
        r.u = dice(); r.v = dice(); if (r.u + r.v > 1) { r.u = 1 - r.u; r.v = 1 - r.v; }
        const Vec3 p = s.at(r); const float in = sc.at(r); if (in < 0 || (soft > 0 && dice() > .12f + .88f*saturate(in/soft))) continue;      // the first hairs of the line stand apart
        if (gap > 0) { bool free = true; for (int x = -1; x <= 1 && free; ++x) for (int y = -1; y <= 1 && free; ++y) for (int z = -1; z <= 1 && free; ++z) { auto f = grid.find(key(p,x,y,z)); if (f != grid.end()) for (int q : f->second) if (lengthSq(at[q] - p) < gap*gap) { free = false; break; } } if (!free) continue; grid[key(p,0,0,0)].push_back((int)at.size()); }
        out.push_back(r); at.push_back(p);
    }
    return out;
}

// Which way the hair at p wants to go, before its weight and the head have their say.
inline Vec3 comb(const Vec3& p, const Marks& m, const Style& s, float rootSide, bool front) {
    const float z = p.z - m.ear.z, side = rootSide; const Vec3 top(s.partX*.5f, m.vertex.y, m.ear.z + s.partBack);
    const Vec3 across = unit(Vec3(side, -.10f, front ? -.18f : -.42f)), round = unit(Vec3(p.x - top.x, -.25f, p.z - top.z), Vec3(0,0,-1));
    const float ahead = smoothstep01((z - s.partBack + .015f)/.045f);
    Vec3 d = unit(lerp(round, across, ahead));
    // At the parting and at the crown it leaves slantwise, along the parting and round the
    // crown: hair that goes straight away from there leaves the skin bare.
    const float off = p.x - s.partX, line = saturate(1 - std::fabs(off)/.020f)*ahead, cx = p.x - s.partX*.8f, cz = p.z - (m.ear.z + s.partBack), r = std::sqrt(cx*cx + cz*cz), swirl = saturate(1 - r/.040f)*(1 - ahead);
    if (p.y > m.vertex.y - .05f) { d = unit(d*(1 - .55f*line) + Vec3(0,0,-1)*(.95f*line)); d = unit(d*(1 - .75f*swirl) + unit(Vec3(cz, 0, -cx), Vec3(1,0,0))*(1.3f*swirl)); }
    // Past the temple it falls beside the face, not over it.
    const float ax = std::fabs(p.x);
    if (z > .0f) { const float open = saturate((m.side - ax)/.018f)*saturate((m.brow.y + .030f - p.y)/.030f); d = unit(d + Vec3(side*1.6f*open, 0, -1.0f*open)); }
    return d;
}

inline HairAsset grow(const HairSkin& skin, const Scalp& scalp, const Marks& m, const Style& st, uint32_t seed) {
    HairAsset a; Dice dice(seed); const Vec3 H = skin.head; const int N = kHairPoints;
    const float area = [&] { double s = 0; for (uint32_t t : scalp.tri) { const uint32_t* i = &skin.tri[t*3]; HairRoot mid; mid.tri = t; mid.u = mid.v = 1/3.f; if (scalp.at(mid) > 0) s += .5*length(cross(skin.p[i[1]] - skin.p[i[0]], skin.p[i[2]] - skin.p[i[0]])); } return (float)s; }();
    a.guideRoot = scatter(skin, scalp, st.guides, .82f*std::sqrt(area/st.guides), dice, 0);
    const int G = (int)a.guideRoot.size(); a.rest.resize((size_t)G*N); a.aim.resize((size_t)G*N); a.seg.resize(G); a.phase.resize(G);
    a.layOn(skin);                                                          // the solids
    const HairSolid &head = a.head, &trunk = a.trunk; const Vec3 toTrunk = H - skin.chest;

    // ---- 1. one curve for every guide ----
    std::vector<std::vector<Vec3>> way(G); std::vector<float> high(G), rootSide(G);
    std::vector<Vec3> root(G); for (int g = 0; g < G; ++g) root[g] = skin.at(a.guideRoot[g]);
    // Locks: every guide belongs to the nearest of some guides picked apart from each other.
    std::vector<int> chief, lockOf(G, 0); for (int g = 0; g < G; ++g) { bool free = true; for (int c : chief) if (lengthSq(root[c] - root[g]) < st.lockSize*st.lockSize || false) { free = false; break; } if (free) chief.push_back(g); }
    for (int g = 0; g < G; ++g) { rootSide[g] = root[g].x >= st.partX + .0015f*std::sin(root[g].z*310.f) ? 1.f : -1.f; a.phase[g] = dice()*6.2831853f; }
    for (int g = 0; g < G; ++g) { float best = 9; for (size_t c = 0; c < chief.size(); ++c) { const float d = length(root[chief[c]] - root[g]) + (rootSide[chief[c]] != rootSide[g] && root[g].z > m.ear.z + st.partBack ? .5f : 0.f); if (d < best) { best = d; lockOf[g] = (int)c; } } }
    for (int g = 0; g < G; ++g) a.phase[g] = a.phase[chief[lockOf[g]]] + .5f*(a.phase[g]/6.2831853f - .5f);      // a lock flutters as one
    struct Lock { float cut, wave, phase, lift; Vec3 lean; }; std::vector<Lock> lk(chief.size()); for (Lock& l : lk) l = { dice.in(-1,1)*st.cutSpread, dice.in(.4f,1.4f)*st.wave, dice()*6.28f, dice.in(-.0012f,.0030f), Vec3(dice.in(-1,1), 0, dice.in(-1,1))*.10f };
    forge::parallelFor(G, [&](int g) {
        const Lock& l = lk[lockOf[g]]; const float step = .004f, side = rootSide[g]; Vec3 p = root[g] - H; const Vec3 up = head.out(p);
        const bool front = root[g].z > m.ear.z + .045f; const float top = saturate((root[g].y - (m.ear.y - .02f))/(m.vertex.y - m.ear.y + .02f)); high[g] = top;
        // At the crown and the parting it leaves flat and rises later: locks that part ways there would stand up.
        const float rx = root[g].x - st.partX*.8f, rz = root[g].z - (m.ear.z + st.partBack), flat = std::max(saturate(1.3f - std::sqrt(rx*rx + rz*rz)/.045f), rz > 0 ? .7f*saturate(1.2f - std::fabs(root[g].x - st.partX)/.022f) : 0.f);
        Vec3 dir = unit(comb(p + H, m, st, side, front) + up*((front ? .85f : .42f)*(1 - .75f*flat))); auto& w = way[g]; w.push_back(p); float gone = 0;
        const float cut = st.cutY - H.y + l.cut - st.frontLonger*saturate((root[g].z - m.ear.z)/.07f);
        while (gone < st.most) {
            const Vec3 q = p + H; const float d = head.at(p); const Vec3 n = head.out(p);
            // Layers: what came from higher up, and has come a longer way, lies further out.
            const float want = st.rise + l.lift*(1 - flat)*saturate(gone/.03f) + st.lift*top*smoothstep01(gone/(.09f + .07f*flat))*(1 - .25f*smoothstep01((gone - .16f)/.12f))
                             + .017f*std::exp(-(sq(q.y - m.ear.y) + sq(q.z - m.ear.z + .012f))/sq(.034f))*smoothstep01((std::fabs(q.x) - .045f)/.02f);      // over the ear
            const float fall = smoothstep01((m.ear.y + .060f - q.y)/.055f);
            Vec3 to = lerp(comb(q, m, st, side, front), Vec3(0,-1,0) + l.lean, fall);
            if (d < .05f) { const Vec3 along = to - n*dot(to, n); const float err = clampf((want - d)/.006f, -1.f, 1.6f); const bool under = n.y < -.15f; to = unit(along) + n*(err*(err > 0 ? .9f : under ? .10f : .55f)); }
            const float t = trunk.at(p + toTrunk); if (t < .010f) { const Vec3 o = trunk.out(p + toTrunk); to = to + o*((.010f - t)/.010f*1.5f); }
            // The last centimetres turn in.
            const float end = saturate((cut + .045f - p.y)/.045f); to = to + unit(Vec3(-p.x, 0, -(p.z + .01f)))*(st.curlIn*end*end);
            dir = unit(lerp(dir, unit(to), .30f)); p = p + dir*step; gone += step; w.push_back(p);
            if (p.y < cut && gone > .02f) break;
        }
        // The soft wave of its lock, across the way it goes.
        for (size_t i = 1; i + 1 < w.size(); ++i) { const float s = i*step; const Vec3 al = unit(w[i+1] - w[i-1]), o = head.out(w[i]), ac = unit(cross(al, o), Vec3(1,0,0)); w[i] = w[i] + ac*(l.wave*smoothstep01(s/.08f)*std::sin(s*st.wavesPerM*6.28f + l.phase)); }
    });
    auto along = [&](const std::vector<Vec3>& w, float t) { const float x = saturate(t)*(w.size() - 1); const int i = std::min((int)x, (int)w.size() - 2); return lerp(w[i], w[i+1], x - i); };
    // ---- 2. evenly spaced points, gathered into locks ----
    auto resample = [&](std::vector<Vec3> c, HairF4* r, float& seg) {
        for (int turn = 0; turn < 3; ++turn) { std::vector<float> s(1, 0.f); for (size_t i = 1; i < c.size(); ++i) s.push_back(s.back() + length(c[i] - c[i-1])); std::vector<Vec3> o(N); size_t k = 0;
            for (int i = 0; i < N; ++i) { const float t = s.back()*i/(N-1); while (k + 2 < c.size() && s[k+1] < t) ++k; o[i] = lerp(c[k], c[k+1], saturate((t - s[k])/std::max(1e-9f, s[k+1] - s[k]))); } c = o; }
        seg = 0; for (int i = 1; i < N; ++i) seg += length(c[i] - c[i-1])/(N-1);
        for (int i = 1; i < N; ++i) c[i] = c[i-1] + unit(c[i] - c[i-1])*seg;      // exactly even: the motion keeps this length
        for (int i = 0; i < N; ++i) { r[i].x = c[i].x; r[i].y = c[i].y; r[i].z = c[i].z; } };
    forge::parallelFor(G, [&](int g) {
        const auto &w = way[g], &c = way[chief[lockOf[g]]]; std::vector<Vec3> o; const int M = 48;
        for (int i = 0; i <= M; ++i) { const float t = (float)i/M; Vec3 p = along(w, t); const Vec3 q = along(c, t); const float k = st.lock*smoothstep01((t - .12f)/.8f); if (lengthSq(q - p) < sq(.035f)) p = lerp(p, q, k); if (i > 1) { const float d = head.at(p); if (d < .002f) p = p + head.out(p)*(.002f - d); } o.push_back(p); }
        resample(o, &a.rest[(size_t)g*N], a.seg[g]); });
    for (int g = 0; g < G; ++g) for (int i = 0; i < N; ++i) {
        HairF4 &r = a.rest[(size_t)g*N + i], &d = a.aim[(size_t)g*N + i]; const float h = head.at(v3(r)); r.w = under(h);
        const Vec3 u = i + 1 < N ? unit(v3(a.rest[(size_t)g*N + i + 1]) - v3(r)) : Vec3(0,-1,0); d.x = u.x; d.y = u.y; d.z = u.z;
        d.w = saturate(.12f + .88f*high[g]*high[g] + .35f*(float)i/(N-1)); }

    // ---- 3. the hairs ----
    a.strandRoot = scatter(skin, scalp, st.hairs, 0, dice, .007f); a.strand.resize(a.strandRoot.size());
    std::vector<uint32_t> rnd(a.strand.size()*4); for (uint32_t& r : rnd) r = dice.g();
    forge::parallelFor((int)a.strand.size(), [&](int h) {
        HairStrand& s = a.strand[h]; const Vec3 p = skin.at(a.strandRoot[h]) - H; const uint32_t* r = &rnd[(size_t)h*4]; auto f = [&](int k) { return (r[k] >> 8)*(1.f/16777216.f); };
        const float in = scalp.at(a.strandRoot[h]), side = p.x >= st.partX + .0015f*std::sin((p.z + H.z)*310.f) ? 1.f : -1.f; const bool ahead = p.z + H.z > m.ear.z + st.partBack;
        int best[3] = {-1,-1,-1}; float bd[3] = {9,9,9};
        for (int g = 0; g < G; ++g) { const float d = lengthSq(root[g] - H - p); if (d > bd[2]) continue; if (ahead && rootSide[g] != side && d > 0) continue;
            if (best[0] >= 0 && lengthSq(v3(a.rest[(size_t)g*N + N/2]) - v3(a.rest[(size_t)best[0]*N + N/2])) > sq(.030f) && d > bd[0]) continue;      // two ways of falling are not averaged
            int k = d < bd[0] ? 0 : d < bd[1] ? 1 : 2; for (int j = 2; j > k; --j) { best[j] = best[j-1]; bd[j] = bd[j-1]; } best[k] = g; bd[k] = d; }
        for (int k = 1; k < 3; ++k) if (best[k] < 0 || lengthSq(v3(a.rest[(size_t)best[k]*N + N/2]) - v3(a.rest[(size_t)best[0]*N + N/2])) > sq(.030f)) { best[k] = best[0]; bd[k] = bd[0]; }
        float w[3], t = 0; for (int k = 0; k < 3; ++k) { w[k] = 1/(std::sqrt(bd[k]) + .0008f); t += w[k]; }
        for (int k = 0; k < 3; ++k) s.guide[k] = (uint16_t)std::max(0, best[k]); s.share[0] = (uint16_t)(w[0]/t*65535.f); s.share[1] = (uint16_t)(w[1]/t*65535.f);
        s.seed = (uint16_t)(r[0] & 0xffff); const bool wild = f(1) < .035f; const float baby = in < .010f && f(3) < .45f ? lerpf(.25f, .75f, f(2)) : 1.f;
        s.length = (uint8_t)(255*saturate(baby*(1 - .16f*f(2)*f(2)*f(2) - (f(1) > .90f ? .25f*f(3) : 0.f)))); s.keep = (uint8_t)(255*(wild ? .05f + .2f*f(2) : .35f + .50f*f(3)));
        s.tint = (uint8_t)clampf(128 + 46*(f(2) + f(3) - 1) + 34*(noise((p + H)*95.f)), 0, 255); s.stray = (uint8_t)(255*(wild ? .55f + .45f*f(3) : .10f + .22f*f(2)*f(2)));
        s.root[0] = p.x; s.root[1] = p.y; s.root[2] = p.z; });
    return a;
}

// The motion of a head that stands still.
inline hairk::HairMove still(const HairAsset& a, const HairSkin& s, float dt) {
    using namespace hairk; HairMove m; m.headRot0 = m.headRot1 = m.trunkRot0 = m.trunkRot1 = float4(0,0,0,1); m.travel = float4(0,0,0,dt); const Vec3 t = s.chest - s.head; m.trunkPos0 = m.trunkPos1 = float4(t.x,t.y,t.z,0);
    m.air = float4(0,0,0,0); m.gravity = float4(0,-9.81f,0,0); m.bend = hairBendDefault(); m.loss = hairLossDefault(); m.count.x = (uint32_t)a.guides(); m.count.y = (uint32_t)std::ceil(dt*120 - .01f); m.count.z = 0; m.count.w = 0;
    auto box = [](const HairSolid& g, uint32_t first) { HairSolidBox b; b.lo = float4(g.lo.x,g.lo.y,g.lo.z,g.cell); b.size.x = (uint32_t)g.n[0]; b.size.y = (uint32_t)g.n[1]; b.size.z = (uint32_t)g.n[2]; b.size.w = first; return b; };
    m.head = box(a.head, 0); m.trunk = box(a.trunk, (uint32_t)a.head.d.size()); return m;
}
// Lets the style hang, sees where it sags and turns the rest directions against it. Returns the mean and the worst sag, metres.
inline std::pair<float,float> hold(HairAsset& a, const HairSkin& s, int rounds) {
    using namespace hairk; const int G = a.guides(), N = kHairPoints; std::vector<float> d = a.head.d; d.insert(d.end(), a.trunk.d.begin(), a.trunk.d.end()); HairMove m = still(a, s, 1/60.f); m.loss.x = 14;
    std::vector<float> sag(G), worst(G); std::vector<float3> P((size_t)G*N), V((size_t)G*N); for (size_t i = 0; i < P.size(); ++i) P[i] = float3(a.rest[i].x, a.rest[i].y, a.rest[i].z);
    forge::parallelFor(G, [&](int g) { solids() = d.data(); float3 p[HAIR_N], v[HAIR_N]; float4 r[HAIR_N], w[HAIR_N]; HairF4 *R = &a.rest[(size_t)g*N], *A = &a.aim[(size_t)g*N];
        for (int i = 0; i < N; ++i) { p[i] = P[(size_t)g*N + i]; r[i] = float4(R[i].x,R[i].y,R[i].z,R[i].w); }
        for (int k = 0; k <= rounds; ++k) { for (int i = 0; i < N; ++i) w[i] = float4(A[i].x,A[i].y,A[i].z,A[i].w); for (int f = 0; f < (k == rounds ? 60 : 20); ++f) hairGuide(m, p, v, r, w, a.seg[g], a.phase[g]); if (k == rounds) break;
            for (int i = 1; i + 1 < N; ++i) { const Vec3 is = unit(Vec3(p[i+1].x - p[i].x, p[i+1].y - p[i].y, p[i+1].z - p[i].z)), should = unit(v3(R[i+1]) - v3(R[i])); const Vec3 now(A[i].x,A[i].y,A[i].z); const Vec3 n = unit(now + (should - is)*.35f, now); A[i].x = n.x; A[i].y = n.y; A[i].z = n.z; } }
        // What it still cannot hold, it may keep: the way it hangs becomes the style.
        if (rounds) for (int k = 0; k < 8; ++k) { for (int i = 2; i < N; ++i) { R[i].x = r[i].x = p[i].x; R[i].y = r[i].y = p[i].y; R[i].z = r[i].z = p[i].z; const float h = a.head.at(v3(R[i])); R[i].w = r[i].w = under(h); } for (int f = 0; f < 45; ++f) hairGuide(m, p, v, r, w, a.seg[g], a.phase[g]); }
        float s = 0, b = 0; for (int i = 2; i < N; ++i) { const float e = length(Vec3(p[i].x,p[i].y,p[i].z) - v3(R[i])); s += e/(N-2); b = std::max(b, e); } sag[g] = s; worst[g] = b; });
    double t = 0; float b = 0; for (int g = 0; g < G; ++g) { t += sag[g]; b = std::max(b, worst[g]); } return { (float)(t/std::max(1,G)), b };
}
// Where a style sags: by the height of the root and along the hair, millimetres; and how much of that is outwards from the head.
inline void sagTable(const HairAsset& a, const HairSkin& s) {
    using namespace hairk; const int G = a.guides(), N = kHairPoints; std::vector<float> d = a.head.d; d.insert(d.end(), a.trunk.d.begin(), a.trunk.d.end()); const HairMove m = still(a, s, 1/60.f); solids() = d.data(); double e[6][16] = {}, o[6][16] = {}, y[6][16] = {}; int c[6] = {};
    for (int g = 0; g < G; g += 3) { float3 p[HAIR_N], v[HAIR_N]; float4 r[HAIR_N], w[HAIR_N]; for (int i = 0; i < N; ++i) { const HairF4 &R = a.rest[(size_t)g*N + i], &A = a.aim[(size_t)g*N + i]; p[i] = float3(R.x,R.y,R.z); r[i] = float4(R.x,R.y,R.z,R.w); w[i] = float4(A.x,A.y,A.z,A.w); } for (int f = 0; f < 120; ++f) hairGuide(m, p, v, r, w, a.seg[g], a.phase[g]);
        const int k = std::min(5, std::max(0, (int)((r[0].y + .01f)/.18f*6))); ++c[k]; for (int i = 0; i < N; ++i) { const Vec3 q(p[i].x-r[i].x, p[i].y-r[i].y, p[i].z-r[i].z); e[k][i] += length(q); y[k][i] += q.y; o[k][i] += a.head.at(Vec3(p[i].x,p[i].y,p[i].z)) - a.head.at(v3(a.rest[(size_t)g*N + i])); } }
    for (int k = 0; k < 6; ++k) { printf("roots %d (%d):", k, c[k]); for (int i = 2; i < N; ++i) printf(" %.0f/%.0f/%.0f", 1000*e[k][i]/std::max(1,c[k]), 1000*y[k][i]/std::max(1,c[k]), 1000*o[k][i]/std::max(1,c[k])); printf("\n"); }
}
} // namespace hair
