// grow.h - grows a piece of hair on a finished head: guides that lie over one another in
// locks, hairs between them, and for a hairstyle the rest directions with which it holds
// itself against its own weight. What a style is stands in styles.h. docs/anatomy/HAIR.md.
#pragma once
#include "head.h"
#include "../../../src/hair/HairKernel.h"
#include <random>

namespace hair {

inline Vec3 v3(const HairF4& a) { return Vec3(a.x, a.y, a.z); }
struct Dice { std::mt19937 g; explicit Dice(uint32_t s) : g(s) {} float operator()() { return (float)(g() >> 8)*(1.f/16777216.f); } float in(float a, float b) { return a + (b - a)*(*this)(); } };
// How deep the hair under a point lies, by its height over the skin.
inline float under(float h) { return h > .030f ? .0015f : std::max(.0015f, h*.96f); }

struct Root { uint32_t tri = 0; float u = 0, v = 0; Vec3 p; float line = 0; };       // p in the world of the bind pose; line: metres above the hair line

// A style answers questions about one root or one point. All points are in the world of the bind pose.
struct Style {
    std::string name; HairKind kind = HairKind::Scalp;
    int guides = 1600, hairs = 48000, points = 25; float width = 1;
    std::function<float(const Root&)> grows;                              // 0..1: how thickly hair stands here
    std::function<float(const Root&)> length;                             // metres
    std::function<Vec3(const Vec3& q, const Root& r, float s)> flow;      // the way it wants to go at q, s metres from its root
    std::function<float(const Root& r, float s, float len)> height;       // how high over the skin it lies there
    std::function<int(const Root&)> side = [](const Root&) { return 0; }; // hairs of different sides are never averaged
    std::function<float(const Root&)> firm = [](const Root&) { return 0.f; };  // metres from the root that are held in place
    std::function<bool(const Vec3& q, const Root& r, float s)> cut = [](const Vec3&, const Root&, float) { return false; };   // the shears
    // Instead of all of the above from the root on: the whole curve, relative to the head bone (what is tied up).
    // Gives back how far of it is held in place, metres.
    std::function<float(const Root& r, const HairSolid& head, const Vec3& bone, float cut, std::vector<Vec3>& out)> path;
    float apart = 1;                                                      // 0: the waves of neighbouring locks run side by side, 1: each its own
    float stand = .5f;                                                    // how steeply it leaves the skin
    float turn = .30f;                                                    // how quickly it takes the way it wants, a step of 4 mm
    float lockSize = .016f, lock = .45f;                                  // guides gather into locks this wide, this much at the ends
    float uneven = .10f;                                                  // locks differ in length by this share
    float wave = .003f, waveLong = .075f;                                 // of whole locks, across the way they go
    float curl = 0, curlLong = .03f;                                      // of the single hairs of a lock together: height and length of a turn
    float keep0 = .35f, keep1 = .85f;                                     // how gone hairs close up to the middle of their lock
    float wild = .030f;                                                   // share of hairs that go their own way
    float soft = .007f;                                                   // depth of the thin edge of the hair line
    float tintSpread = 1;
    float feather = .10f;                                                 // how much shorter than its lock a hair may be
};

inline HairAsset grow(const Head& h, const Style& st, const HairSolid& head, const HairSolid& trunk, uint32_t seed) {
    HairAsset a; a.name = st.name; a.kind = st.kind; a.points = st.points; a.width = st.width; a.curl = st.curl; a.curlLong = st.curlLong;
    Dice dice(seed); const HairSkin& skin = h.skin; const Vec3 H = skin.head; const int N = kHairPoints; const bool scalp = st.kind == HairKind::Scalp;
    if (scalp) { a.head = head; a.trunk = trunk; } const Vec3 toTrunk = H - skin.chest;

    // ---- roots: spread by area, guides no two too close ----
    std::vector<uint32_t> field; std::vector<double> sum; double area = 0, worth = 0;
    auto rootAt = [&](uint32_t t, float u, float v) { Root r; r.tri = t; r.u = u; r.v = v; const uint32_t* i = &skin.tri[t*3]; r.p = skin.p[i[0]]*(1 - u - v) + skin.p[i[1]]*u + skin.p[i[2]]*v; r.line = h.line[i[0]]*(1 - u - v) + h.line[i[1]]*u + h.line[i[2]]*v; return r; };
    for (uint32_t t = 0; t*3 + 2 < skin.tri.size(); ++t) { const Root r = rootAt(t, 1/3.f, 1/3.f); const float g = st.grows(r); if (g <= 0) continue; const uint32_t* i = &skin.tri[t*3]; const double k = .5*length(cross(skin.p[i[1]] - skin.p[i[0]], skin.p[i[2]] - skin.p[i[0]])); area += k; worth += k*g; field.push_back(t); sum.push_back(area); }
    if (field.empty()) return a;
    auto scatter = [&](int want, float gap) {
        std::vector<Root> out; std::unordered_map<uint64_t, std::vector<int>> grid; const float c = std::max(gap, .001f);
        auto key = [&](const Vec3& p, int x, int y, int z) { return ((uint64_t)((int)std::floor(p.x/c) + x + 8192) << 42) | ((uint64_t)((int)std::floor(p.y/c) + y + 8192) << 21) | (uint64_t)((int)std::floor(p.z/c) + z + 8192); };
        for (int tries = 0; (int)out.size() < want && tries < want*60; ++tries) {
            const double k = dice()*area; const uint32_t t = field[std::min(field.size() - 1, (size_t)(std::lower_bound(sum.begin(), sum.end(), k) - sum.begin()))];
            float u = dice(), v = dice(); if (u + v > 1) { u = 1 - u; v = 1 - v; } const Root r = rootAt(t, u, v); const float g = st.grows(r);
            if (g <= 0 || (gap <= 0 && dice() > g)) continue;
            if (gap > 0) { bool free = true; for (int x = -1; x <= 1 && free; ++x) for (int y = -1; y <= 1 && free; ++y) for (int z = -1; z <= 1 && free; ++z) { auto f = grid.find(key(r.p,x,y,z)); if (f != grid.end()) for (int q : f->second) if (lengthSq(out[q].p - r.p) < gap*gap) { free = false; break; } } if (!free) continue; grid[key(r.p,0,0,0)].push_back((int)out.size()); }
            out.push_back(r); } return out; };
    const std::vector<Root> root = scatter(st.guides, .80f*(float)std::sqrt(area/st.guides)); const int G = (int)root.size();
    a.rest.resize((size_t)G*N); a.aim.resize((size_t)G*N); a.seg.resize(G); a.phase.resize(G); a.hold.resize(G);

    // ---- locks: every guide belongs to the nearest of some guides picked apart from each other ----
    std::vector<int> chief, lockOf(G, 0), side(G); for (int g = 0; g < G; ++g) side[g] = st.side(root[g]);
    for (int g = 0; g < G; ++g) { const float r = st.lockSize*(.75f + .5f*hf(g, 3, 41)); bool free = true; for (int c : chief) if (lengthSq(root[c].p - root[g].p) < r*r) { free = false; break; } if (free) chief.push_back(g); }
    for (int g = 0; g < G; ++g) { float best = 9; for (size_t c = 0; c < chief.size(); ++c) { const float d = length(root[chief[c]].p - root[g].p) + (side[chief[c]] != side[g] ? .5f : 0.f); if (d < best) { best = d; lockOf[g] = (int)c; } } }
    struct Lock { float cut, wave, turn, lift, tint; Vec3 lean; }; std::vector<Lock> lk(chief.size()); for (Lock& l : lk) l = { 1 + dice.in(-1, .6f)*st.uneven, dice.in(.5f, 1.4f)*st.wave, dice()*6.28f, dice.in(-1, 1), dice.in(-1, 1), Vec3(dice.in(-1,1), dice.in(-.4f,.4f), dice.in(-1,1)) };
    for (int g = 0; g < G; ++g) a.phase[g] = lk[lockOf[g]].turn*st.apart + (1 - st.apart)*5.f*noise(root[chief[lockOf[g]]].p*14.f) + .15f*dice();                 // a lock flutters as one

    // ---- one curve for every guide ----
    std::vector<std::vector<Vec3>> way(G); std::vector<float> held(G, -1.f);
    forge::parallelFor(G, [&](int g) {
        const Root& r = root[g]; const Lock& l = lk[lockOf[g]]; if (st.path) { held[g] = st.path(r, head, H, l.cut, way[g]); return; }
        const float len = std::max(.0015f, st.length(r)*l.cut), step = std::min(.004f, len/20); Vec3 p = r.p - H;
        Vec3 up; { const uint32_t* i = &skin.tri[r.tri*3]; up = unit(skin.n[i[0]]*(1 - r.u - r.v) + skin.n[i[1]]*r.u + skin.n[i[2]]*r.v, Vec3(0,0,1)); }
        Vec3 dir = unit(st.flow(r.p, r, 0) + up*st.stand, up); auto& w = way[g]; w.push_back(p); float s = 0; const float bend = 1 - std::pow(1 - st.turn, step/.004f);
        while (s < len) {
            const Vec3 q = p + H; Vec3 to = unit(unit(st.flow(q, r, s)) + l.lean*.10f);
            if (scalp) {
                const float d = head.at(p); const Vec3 n = head.out(p);
                if (d < .06f) { const float want = std::max(.0012f, st.height(r, s, len)*(1 + .18f*l.lift)), err = clampf((want - d)/.006f, -1.f, 1.6f); const Vec3 along = to - n*dot(to, n);
                    to = unit(along, to) + n*(err*(err > 0 ? .9f : n.y < -.15f ? .10f : .55f)); }
                const float t = trunk.at(p + toTrunk); if (t < .012f) { const Vec3 o = trunk.out(p + toTrunk); to = to + o*((.012f - t)/.012f*1.6f); }
            } else { const float want = st.height(r, s, len), d = dot(p - (r.p - H), up); to = to - up*dot(to, up) + up*clampf((want - d)/.002f, -.9f, 1.f); }
            dir = unit(lerp(dir, unit(to), bend)); p = p + dir*step; s += step; w.push_back(p);
            if (st.cut(p + H, r, s)) break;
        }
        if (w.size() < 3) w.push_back(p + dir*step*.5f);
        if (scalp && l.wave > 0) for (size_t i = 1; i + 1 < w.size(); ++i) { const float x = i*step; const Vec3 al = unit(w[i+1] - w[i-1]), o = head.out(w[i]), ac = unit(cross(al, o), Vec3(1,0,0)); w[i] = w[i] + ac*(l.wave*smoothstep01(x/.06f)*std::sin(x/st.waveLong*6.28f + l.turn)); }
    });

    // ---- sixteen even points, gathered into locks ----
    auto along = [&](const std::vector<Vec3>& w, float t) { const float x = saturate(t)*(w.size() - 1); const int i = std::min((int)x, (int)w.size() - 2); return lerp(w[i], w[i+1], x - i); };
    auto resample = [&](std::vector<Vec3> c, HairF4* r, float& seg) {
        for (int turn = 0; turn < 3; ++turn) { std::vector<float> s(1, 0.f); for (size_t i = 1; i < c.size(); ++i) s.push_back(s.back() + length(c[i] - c[i-1])); std::vector<Vec3> o(N); size_t k = 0;
            for (int i = 0; i < N; ++i) { const float t = s.back()*i/(N-1); while (k + 2 < c.size() && s[k+1] < t) ++k; o[i] = lerp(c[k], c[k+1], saturate((t - s[k])/std::max(1e-9f, s[k+1] - s[k]))); } c = o; }
        seg = 0; for (int i = 1; i < N; ++i) seg += length(c[i] - c[i-1])/(N-1);
        for (int i = 1; i < N; ++i) c[i] = c[i-1] + unit(c[i] - c[i-1])*seg;      // exactly even: the motion keeps this length
        for (int i = 0; i < N; ++i) { r[i].x = c[i].x; r[i].y = c[i].y; r[i].z = c[i].z; } };
    forge::parallelFor(G, [&](int g) {
        const auto &w = way[g], &c = way[chief[lockOf[g]]]; std::vector<Vec3> o; const int M = 48;
        for (int i = 0; i <= M; ++i) { const float t = (float)i/M; Vec3 p = along(w, t); const Vec3 q = along(c, t); const float k = st.lock*smoothstep01((t - .12f)/.8f), gone = length(q - p); p = lerp(p, q, k*saturate(1.8f - gone/.022f)); if (i > 1 && scalp) { const float d = head.at(p); if (d < .0015f) p = p + head.out(p)*(.0015f - d); } o.push_back(p); }
        resample(o, &a.rest[(size_t)g*N], a.seg[g]); a.hold[g] = clampf((held[g] >= 0 ? held[g] : st.firm(root[g]))/std::max(1e-5f, a.seg[g]), 0.f, 17.f); });
    float topY = 0, lowY = 9; for (const Root& r : root) { topY = std::max(topY, r.p.y); lowY = std::min(lowY, r.p.y); }
    for (int g = 0; g < G; ++g) for (int i = 0; i < N; ++i) {
        HairF4 &r = a.rest[(size_t)g*N + i], &d = a.aim[(size_t)g*N + i]; r.w = scalp ? under(head.at(v3(r))) : .0015f;
        const Vec3 u = i + 1 < N ? unit(v3(a.rest[(size_t)g*N + i + 1]) - v3(r)) : Vec3(0,-1,0); d.x = u.x; d.y = u.y; d.z = u.z;
        const float high = (root[g].p.y - lowY)/std::max(1e-4f, topY - lowY); d.w = saturate(.12f + .88f*high*high + .35f*(float)i/(N-1)); }

    // ---- the hairs between them ----
    const std::vector<Root> hair_ = scatter(st.hairs, 0); a.strand.resize(hair_.size());
    std::vector<uint32_t> rnd(a.strand.size()*4); for (uint32_t& r : rnd) r = dice.g();
    std::unordered_map<uint64_t, std::vector<int>> near_; const float cell = 1.6f*(float)std::sqrt(area/std::max(1, G)); auto keyOf = [&](const Vec3& p, int x, int y, int z) { return ((uint64_t)((int)std::floor(p.x/cell) + x + 8192) << 42) | ((uint64_t)((int)std::floor(p.y/cell) + y + 8192) << 21) | (uint64_t)((int)std::floor(p.z/cell) + z + 8192); };
    for (int g = 0; g < G; ++g) near_[keyOf(root[g].p, 0, 0, 0)].push_back(g);
    forge::parallelFor((int)a.strand.size(), [&](int k_) {
        HairStrand& s = a.strand[k_]; const Root& me = hair_[k_]; const Vec3 p = me.p - H; const uint32_t* r = &rnd[(size_t)k_*4]; auto f = [&](int k) { return (r[k] >> 8)*(1.f/16777216.f); }; const int sd = st.side(me);
        int best[3] = {-1,-1,-1}; float bd[3] = {9,9,9}; auto mid = [&](int g) { return v3(a.rest[(size_t)g*N + N/2]); };
        for (int ring = 1; ring < 6 && best[2] < 0; ++ring) { best[0] = best[1] = best[2] = -1; bd[0] = bd[1] = bd[2] = 9;
            for (int x = -ring; x <= ring; ++x) for (int y = -ring; y <= ring; ++y) for (int z = -ring; z <= ring; ++z) { auto it = near_.find(keyOf(me.p, x, y, z)); if (it == near_.end()) continue;
                for (int g : it->second) { const float d = lengthSq(root[g].p - me.p); if (d >= bd[2] || side[g] != sd) continue; int k = d < bd[0] ? 0 : d < bd[1] ? 1 : 2; for (int j = 2; j > k; --j) { best[j] = best[j-1]; bd[j] = bd[j-1]; } best[k] = g; bd[k] = d; } } }
        if (best[0] < 0) best[0] = 0;
        const float apart = std::max(.004f, a.seg[best[0]]*N*.12f + .006f);                       // two ways of falling are not averaged
        for (int k = 1; k < 3; ++k) if (best[k] < 0 || length(mid(best[k]) - mid(best[0])) > apart) { best[k] = best[0]; bd[k] = bd[0]; }
        float w[3], t = 0; for (int k = 0; k < 3; ++k) { w[k] = 1/(std::sqrt(bd[k]) + .0008f); t += w[k]; }
        for (int k = 0; k < 3; ++k) s.guide[k] = (uint16_t)best[k]; s.share[0] = (uint16_t)(w[0]/t*65535.f); s.share[1] = (uint16_t)(w[1]/t*65535.f);
        s.seed = (uint16_t)(r[0] & 0xffff); const bool wild = f(1) < st.wild; const float baby = scalp && me.line < st.soft*1.5f && f(3) < .40f ? lerpf(.25f, .75f, f(2)) : 1.f;
        // Most ends of a lock lie close together; some hairs are younger.
        s.length = (uint8_t)(255*saturate(baby*(1 - st.feather*f(2)*f(2) - (f(1) > .88f ? .30f*f(3) : 0.f)))); s.keep = (uint8_t)(255*(wild ? .05f + .2f*f(2) : lerpf(st.keep0, st.keep1, f(3))));
        s.tint = (uint8_t)clampf(128 + st.tintSpread*(40*(f(2) + f(3) - 1) + 26*lk[lockOf[best[0]]].tint + 22*noise(me.p*60.f)), 0, 255); s.stray = (uint8_t)(255*(wild ? .55f + .45f*f(3) : .10f + .22f*f(2)*f(2)));
        s.root[0] = p.x; s.root[1] = p.y; s.root[2] = p.z; });

    // ---- which locks lie beside which: what hairPush() keeps in order ----
    if (scalp) {
        a.by.assign((size_t)G*N*2, ~0u); const float c = .012f; std::unordered_map<uint64_t, std::vector<uint32_t>> cellOf; auto key = [&](const Vec3& p, int x, int y, int z) { return ((uint64_t)((int)std::floor(p.x/c) + x + 8192) << 42) | ((uint64_t)((int)std::floor(p.y/c) + y + 8192) << 21) | (uint64_t)((int)std::floor(p.z/c) + z + 8192); };
        for (size_t i = 0; i < a.rest.size(); ++i) if (i % N > 2) cellOf[key(v3(a.rest[i]), 0, 0, 0)].push_back((uint32_t)i);
        forge::parallelFor(G, [&](int g) { for (int i = 3; i < N; ++i) { const size_t at = (size_t)g*N + i; const Vec3 p = v3(a.rest[at]); float b0 = 9, b1 = 9; uint32_t n0 = ~0u, n1 = ~0u; std::vector<std::pair<float,uint32_t>> all;
            for (int x = -1; x <= 1; ++x) for (int y = -1; y <= 1; ++y) for (int z = -1; z <= 1; ++z) { auto it = cellOf.find(key(p, x, y, z)); if (it == cellOf.end()) continue; for (uint32_t o : it->second) { if (lockOf[o/N] == lockOf[g]) continue; const float d = length(v3(a.rest[o]) - p); if (d > .0025f && d < .012f) all.push_back({ d, o }); } }
            for (auto& q : all) if (q.first < b0) { b0 = q.first; n0 = q.second; }
            if (n0 != ~0u) { const Vec3 w = unit(v3(a.rest[n0]) - p); for (auto& q : all) if (q.first < b1 && dot(unit(v3(a.rest[q.second]) - p), w) < -.1f) { b1 = q.first; n1 = q.second; } }
            a.by[at*2] = n0; a.by[at*2 + 1] = n1; } });
    }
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
    std::vector<float> sag(G), worst(G);
    forge::parallelFor(G, [&](int g) { solids() = d.data(); float3 p[HAIR_N], v[HAIR_N]; float4 r[HAIR_N], w[HAIR_N]; HairF4 *R = &a.rest[(size_t)g*N], *A = &a.aim[(size_t)g*N];
        for (int i = 0; i < N; ++i) { p[i] = float3(R[i].x, R[i].y, R[i].z); r[i] = float4(R[i].x,R[i].y,R[i].z,R[i].w); }
        auto run = [&](int frames) { for (int i = 0; i < N; ++i) w[i] = float4(A[i].x,A[i].y,A[i].z,A[i].w); for (int f = 0; f < frames; ++f) hairGuide(m, p, v, r, w, a.seg[g], a.phase[g], a.hold[g]); };
        for (int k = 0; k < rounds; ++k) { run(20);
            for (int i = 1; i + 1 < N; ++i) { const Vec3 is = unit(Vec3(p[i+1].x - p[i].x, p[i+1].y - p[i].y, p[i+1].z - p[i].z)), should = unit(v3(R[i+1]) - v3(R[i])); const Vec3 now(A[i].x,A[i].y,A[i].z); const Vec3 n = unit(now + (should - is)*.35f, now); A[i].x = n.x; A[i].y = n.y; A[i].z = n.z; } }
        run(60);
        // What it still cannot hold, it may keep: the way it hangs becomes the style.
        if (rounds) for (int k = 0; k < 3; ++k) { for (int i = 2; i < N; ++i) { R[i].x = r[i].x = p[i].x; R[i].y = r[i].y = p[i].y; R[i].z = r[i].z = p[i].z; const float h = a.head.at(v3(R[i])); R[i].w = r[i].w = under(h); } run(45); }
        float s_ = 0, b = 0; for (int i = 2; i < N; ++i) { const float e = length(Vec3(p[i].x,p[i].y,p[i].z) - v3(R[i])); s_ += e/(N-2); b = std::max(b, e); } sag[g] = s_; worst[g] = b; });
    double t = 0; float b = 0; for (int g = 0; g < G; ++g) { t += sag[g]; b = std::max(b, worst[g]); } return { (float)(t/std::max(1,G)), b };
}
} // namespace hair
