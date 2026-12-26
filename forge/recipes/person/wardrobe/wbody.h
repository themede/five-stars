// wbody.h - the body a garment is cut and draped on.
//
// The same shapes as resident_body.h, but a tailor's stand: the arms are held
// 35 degrees out (and for trousers the legs a little apart), so a sleeve is a
// tube of its own and not a flap glued to the ribs. A garment is built and
// draped in that stand and then lowered into the rig's bind pose by the same
// kind of blend the game skins with, so layers that nest here nest there.
#pragma once
#include "../../../core/forge.h"
#include "../../../core/swatch.h"
#include "../../../core/field.h"
#include "../../../core/noise.h"
#include <array>
#include "../../../lib/parts/body.h"
#include <unordered_map>
#define HANDS_SHAPE_ONLY
#include "../hands.h"

static bool FEMALE = false;

namespace wear {

static float kArmUp = 35.f*kPi/180.f;
static float LEGUP = 0.f;                                   // set per garment, before anything is built
static float kShX = .174f, kShY = 1.435f, kHipX = .092f, kHipY = .930f;      // wstand.h puts in those of the anatomical body

// Turns p outward (away from the midline) by `a` round (cx, cy). p.x >= 0 side.
inline Vec3 turnOut(const Vec3& p, float cx, float cy, float a) {
    float x = p.x - cx, y = p.y - cy, s = std::sin(a), c = std::cos(a); return Vec3(cx + c*x - s*y, cy + s*x + c*y, p.z);
}
inline Vec3 armUp(const Vec3& p)   { return turnOut(p, kShX, kShY, kArmUp); }      // bind -> stand, x >= 0
inline Vec3 armDown(const Vec3& p) { return turnOut(p, kShX, kShY, -kArmUp); }
inline Vec3 legOut(const Vec3& p)  { return turnOut(p, kHipX, kHipY, LEGUP); }
inline Vec3 legIn(const Vec3& p)   { return turnOut(p, kHipX, kHipY, -LEGUP); }

// The same measure resident_body.h blends with: its blends depend on it, and a
// garment cut on a body a few millimetres off lets the collarbones through.
inline float oval(const Vec3& p, const Vec3& c, float rx, float ry, float rz) {
    Vec3 d = p - c; return (std::sqrt(sq(d.x/rx) + sq(d.y/ry) + sq(d.z/rz)) - 1)*std::min(rx, std::min(ry, rz));
}
// That measure grows slower than the distance does: near the skin it is made metric again.
template <class F> inline float metric(const F& f, const Vec3& p) {
    float d = f(p); if (std::fabs(d) > .20f) return d; const float e = .0015f; Vec3 g(f(p + Vec3(e,0,0)) - d, f(p + Vec3(0,e,0)) - d, f(p + Vec3(0,0,e)) - d); float l = clampf(length(g)/e, .45f, 1.6f); return d/lerpf(l, 1.f, sst(.10f, .20f, std::fabs(d)));
}
inline float taper(const Vec3& p, const Vec3& a, const Vec3& b, float ra, float rb) {
    Vec3 ax = b - a; float u = saturate(dot(p - a, ax)/dot(ax, ax)); return length(p - a - ax*u) - lerpf(ra, rb, u);
}
#include "wstand.h"
// x >= 0 in all of these; legs and arms in the bind frame.
inline float torsoFieldRaw(const Vec3& p) {
    float d = oval(p,{0,.944f,-.011f},FEMALE?.167f:.153f,.110f,FEMALE?.116f:.106f);
    d = smin(d,oval(p,{0,1.085f,.001f},FEMALE?.109f:.133f,.192f,FEMALE?.084f:.098f),.078f);
    d = smin(d,oval(p,{0,1.306f,.002f},FEMALE?.132f:.150f,.191f,.104f),.069f);
    d = smin(d,oval(p,{0,1.417f,-.013f},FEMALE?.151f:.174f,.083f,.091f),.055f);
    d = smin(d,oval(p,{.052f,1.355f,.063f},FEMALE?.078f:.086f,.084f,FEMALE?.064f:.051f),.045f);
    d = smin(d,taper(p,{0,1.502f,-.017f},{.163f,1.443f,-.004f},.046f,.043f),.052f);
    d = smin(d,taper(p,{0,1.464f,-.016f},{0,1.515f,-.02f},.070f,FEMALE?.042f:.048f),.040f);
    d = smin(d,taper(p,{0,1.500f,-.018f},{0,1.62f,-.010f},FEMALE?.046f:.054f,FEMALE?.050f:.059f),.012f);      // the neck of the head's mesh
    if (p.z > 0) { float x = p.x, y = p.y, collar = p.z-.065f-.024f*sst(.13f,.028f,x); d -= .003f*std::exp(-sq((y-1.454f-.12f*x)/.009f)-sq(collar/.036f))*sst(.145f,.115f,x); }
    return d;
}
inline float torsoField(const Vec3& p) { if (STAND.on) return STAND.trunk(p, 0); return metric([](const Vec3& q) { return torsoFieldRaw(q); }, p); }
inline float legFieldRaw(const Vec3& p) {
    Vec3 q = p; q.z *= 1-.12f*sst(.45f,.80f,p.y);
    float leg = taper(q,{.092f,.910f,0},{.095f,.515f,.003f},FEMALE?.089f:.086f,FEMALE?.049f:.055f);
    leg = smin(leg,oval(p,{.100f,.735f,.006f},.073f,.175f,.087f),.038f);
    leg = smin(leg,oval(p,{.095f,.505f,.023f},.047f,.063f,.044f),.025f);
    leg = smin(leg,taper(p,{.095f,.493f,-.006f},{.095f,.086f,-.012f},.049f,.031f),.032f);
    leg = smin(leg,oval(p,{.091f,.365f,-.025f},FEMALE?.050f:.056f,.118f,.055f),.039f);
    leg = smin(leg,oval(p,{.095f,.096f,-.008f},.037f,.040f,.036f),.019f);
    leg = smin(leg,oval(p,{.095f,.053f,-.018f},.035f,.062f,.046f),.025f*sst(.26f,.20f,p.y)+.0001f);
    leg = smin(leg,oval(p,{.095f,.041f,.051f},.040f,.044f,.107f),.032f);
    leg = smin(leg,oval(p,{.093f,.026f,.133f},.049f,.028f,.063f),.021f);
    leg = smax(leg,.002f-p.y,.009f);
    return leg;
}
inline float legField(const Vec3& p) { if (STAND.on) return STAND.leg(p); return metric([](const Vec3& q) { return legFieldRaw(q); }, p); }
inline float armFieldRaw(const Vec3& q) {
    float r = FEMALE ? .89f : 1;
    float arm = taper(q,{.174f,1.435f,.001f},{.181f,1.172f,-.002f},.051f*r,.034f*r);
    arm = smin(arm,oval(q,{.167f,1.417f,-.002f},.059f*r,.072f,.066f*r),.033f);
    arm = smin(arm,oval(q,{.182f,1.306f,.011f},.045f*r,.105f,.045f*r),.026f);
    arm = smin(arm,taper(q,{.18f,1.169f,0},{.187f,.925f,.003f},.037f*r,.024f*r),.023f);
    arm = smin(arm,oval(q,{.188f,1.092f,.002f},.039f*r,.088f,.042f*r),.019f);
    if (q.y < 1.030f) { const float hand = hands::field((q - RIG.skel.bindWorldPos[RIG.hand[1]])*1000.f)*.001f; arm = lerpf(arm, hand, sst(1.030f, .990f, q.y)); }      // as in resident_body.h
    return arm;
}
inline float armField(const Vec3& p) { if (STAND.on) return STAND.arm(p); return metric([](const Vec3& q) { return armFieldRaw(q); }, p); }
inline float trunkField(const Vec3& p0) {                    // no arms: torso and both legs in the stand
    Vec3 p(std::fabs(p0.x), p0.y, p0.z); if (STAND.on) return STAND.trunk(p, LEGUP); float d = torsoField(p);
    return p.y < 1.05f ? smin(d, legField(legIn(p)), .061f*sst(.804f,.904f,p.y)) : d;
}
// Trunk and thighs with the legs as they hang: what the hip of trousers and the skirt of a coat are laid over.
// The real seat has a cleft; cloth goes straight across from one side to the other. Near the middle the body is asked at the fullest place.
inline float bridged(const Vec3& a) { const float k = sst(.800f, .850f, a.y)*sst(1.040f, .985f, a.y); return lerpf(a.x, std::max(a.x, .058f - .058f*.5f*sq(1 - saturate(1 - a.x/.058f))), k); }
inline float hipField(const Vec3& p0, float from = .804f) {
    Vec3 a(std::fabs(p0.x), p0.y, p0.z); if (STAND.on) { a.x = bridged(a); return STAND.trunk(a, 0); } return smin(torsoField(a), legField(a), .061f*sst(from,.904f,p0.y));
}
inline float bodyField(const Vec3& p0) {
    Vec3 p(std::fabs(p0.x), p0.y, p0.z); if (STAND.on) { p.x = bridged(p); return STAND.body(p, LEGUP); }
    return smin(trunkField(p), armField(armDown(p)), .042f*sst(1.327f,1.413f,p.y));
}

// ------------------------------------------------- how a point is carried ---
// arm: 0 on the trunk, 1 on an arm; leg likewise. Both read in the stand.
struct Carry { float arm = 0, leg = 0; };
inline Carry carryOf(const Vec3& s) {
    Vec3 p(std::fabs(s.x), s.y, s.z); Carry c; if (STAND.on) { STAND.shares(STAND.toOpen(p, LEGUP), c.arm, c.leg); return c; }
    if (p.y > .80f || p.x > .30f) c.arm = sst(-.026f, .026f, torsoField(p) - armField(armDown(p)))*(p.x > .10f ? 1.f : 0.f);
    if (LEGUP > 0) c.leg = sst(.965f, .845f, p.y)*(1 - c.arm);
    return c;
}
// The stand lowered into the rig's bind pose. dir: a direction, no translation.
inline Vec3 lower(const Vec3& s, const Carry& c, float sideX, bool dir = false) {
    float sg = sideX < 0 ? -1.f : 1.f; Vec3 p(s.x*sg, s.y, s.z), o = p;
    if (STAND.on) { o = STAND.lower(dir ? p : STAND.toOpen(p, LEGUP), c.arm, c.leg, dir, LEGUP); o.x *= sg; return o; }
    if (c.leg > 0) { Vec3 q = dir ? turnOut(p, 0, 0, -LEGUP) : legIn(p); o = lerp(o, q, c.leg); }
    if (c.arm > 0) { Vec3 q = dir ? turnOut(p, 0, 0, -kArmUp) : armDown(p); o = lerp(o, q, c.arm); }
    o.x *= sg; return o;
}
// The other way, for placing things that are measured on the body as it hangs.
inline Vec3 raise(const Vec3& b, int part) {               // part 0 trunk, 1/2 left/right arm, 3/4 left/right leg
    float sg = b.x < 0 ? -1.f : 1.f; Vec3 p(b.x*sg, b.y, b.z);
    if (part == 1 || part == 2) p = armUp(p); else if (part >= 3) p = legOut(p);
    p.x *= sg; return p;
}

inline BW mixBW(const BW& a, const BW& b, float t) {
    int bone[8]; float w[8]; int n = 0;
    auto put = [&](int bn, float wt) { if (wt <= 0) return; for (int i = 0; i < n; ++i) if (bone[i] == bn) { w[i] += wt; return; } bone[n] = bn; w[n++] = wt; };
    for (int i = 0; i < 4; ++i) { put(a.b[i], a.w[i]*(1 - t)); put(b.b[i], b.w[i]*t); }
    for (int i = 0; i < n; ++i) for (int j = i + 1; j < n; ++j) if (w[j] > w[i]) { std::swap(w[i], w[j]); std::swap(bone[i], bone[j]); }
    BW r; float s = 0; for (int i = 0; i < 4; ++i) { r.b[i] = i < n ? bone[i] : 0; r.w[i] = i < n ? w[i] : 0; s += r.w[i]; }
    if (s > 0) for (float& x : r.w) x /= s; else { r.b[0] = RIG.pelvis; r.w[0] = 1; }
    return r;
}
// Weights at a point given in the stand. `skirt`: how wide the two legs share
// the cloth between them (0.012 trousers, 0.12 a skirt or the tails of a coat).
static Wfn gTorsoW, gArmW[2], gLegW[2], gBootW[2];
inline void initWeights() { gTorsoW = wTorso(); for (int i = 0; i < 2; ++i) { gArmW[i] = wArm(i); gLegW[i] = wLeg(i); gBootW[i] = wBoot(i); } }
inline BW weightAt(const Vec3& s, float skirt, bool boot = false) {
    Carry c = carryOf(s); Vec3 b = lower(s, c, s.x); int side = s.x > 0;
    BW w = STAND.on ? STAND.weights(STAND.toOpen(Vec3(std::fabs(s.x), s.y, s.z), LEGUP), side != 0) : gTorsoW(b);
    if (STAND.on && b.y >= .995f) return w;
    if (b.y < .995f && c.arm < 1) {
        // Over the fork every layer passes from leg to leg over the same width, the skin too (resident_body.h): with one
        // leg set back, trousers tied each side to its own leg came out through the coat at the seat.
        const float over = std::max(skirt, .070f*sst(.785f, .835f, b.y));
        BW l = STAND.on ? w : mixBW(gLegW[0](b), gLegW[1](b), sst(-over, over, s.x));
        if (STAND.on) { const Vec3 o = STAND.toOpen(Vec3(std::fabs(s.x), s.y, s.z), LEGUP); l = mixBW(STAND.weights(o, false), STAND.weights(o, true), sst(-over, over, s.x)); }
        if (boot) l = mixBW(gBootW[side](b), gLegW[side](b), sst(.125f, .21f, b.y));
        // cloth that spans both legs hangs from the hips as much as it lies on the thighs
        // and below the knee it swings with the thigh; only behind does a calf push it. Never more than
        // four bones: a fifth would be dropped, here one and there another, and the hem would come out ragged.
        if (skirt > .05f) {
            const float low = sst(.62f, .45f, b.y), calf = .5f*low*sst(.03f, -.06f, s.z); BW t; float leg[2] = {0, 0}; for (int i = 0; i < 4; ++i) if (l.b[i] >= 18 && l.b[i] < 26) leg[l.b[i] >= 22] += l.w[i];
            const float all = std::max(leg[0] + leg[1], 1e-6f); for (int i = 0; i < 2; ++i) { t.b[i] = 18 + i*4; t.w[i] = leg[i]/all*(1 - calf); t.b[2+i] = 19 + i*4; t.w[2+i] = leg[i]/all*calf; }
            BW p; p.b[0] = RIG.pelvis; p.w[0] = 1; for (int i = 1; i < 4; ++i) { p.b[i] = 0; p.w[i] = 0; } l = mixBW(t, p, .22f*sst(.05f, .16f, skirt)*(1 - low));
        }
        w = mixBW(l, w, sst(.91f, .992f, b.y));
    }
    if (STAND.on && c.arm > .5f) return STAND.weights(STAND.toOpen(Vec3(std::fabs(s.x), s.y, s.z), LEGUP), side != 0);
    return c.arm > 0 && !STAND.on ? mixBW(w, gArmW[side](b), c.arm) : w;
}

// ------------------------------------------------------- the stand's grid ---
// The body field baked once per stand: draping asks it millions of times.
struct Grid {
    Vec3 lo; float h = .006f; int nx = 0, ny = 0, nz = 0; std::vector<float> d;
    void bake(const Field& f, Vec3 a, Vec3 b, float step) {
        lo = a; h = step; nx = (int)((b.x-a.x)/h) + 2; ny = (int)((b.y-a.y)/h) + 2; nz = (int)((b.z-a.z)/h) + 2; d.resize((size_t)nx*ny*nz);
        forge::parallelFor(nz, [&](int z) { for (int y = 0; y < ny; ++y) for (int x = 0; x < nx; ++x) d[((size_t)z*ny + y)*nx + x] = f(Vec3(lo.x + x*h, lo.y + y*h, lo.z + z*h)); });
    }
    float at(const Vec3& p) const {
        float x = clampf((p.x-lo.x)/h, 0, nx - 1.001f), y = clampf((p.y-lo.y)/h, 0, ny - 1.001f), z = clampf((p.z-lo.z)/h, 0, nz - 1.001f);
        int i = (int)x, j = (int)y, k = (int)z; float u = x-i, v = y-j, w = z-k; const float* q = &d[((size_t)k*ny + j)*nx + i]; const size_t Y = nx, Z = (size_t)nx*ny;
        auto L = [&](const float* a) { return (a[0]*(1-u) + a[1]*u)*(1-v) + (a[Y]*(1-u) + a[Y+1]*u)*v; };
        return L(q)*(1-w) + L(q + Z)*w;
    }
    Vec3 grad(const Vec3& p) const { const float e = h*.7f; return Vec3(at(p+Vec3(e,0,0)) - at(p-Vec3(e,0,0)), at(p+Vec3(0,e,0)) - at(p-Vec3(0,e,0)), at(p+Vec3(0,0,e)) - at(p-Vec3(0,0,e)))*(.5f/e); }
};
static Grid BODY; static float BODY_LEG = -1;
inline void useStand(float legUp) {
    LEGUP = legUp; if (BODY_LEG == legUp) return; BODY_LEG = legUp;
    BODY.bake([](const Vec3& p) { return bodyField(p); }, Vec3(-.72f,-.03f,-.26f), Vec3(.72f,1.66f,.30f), .0065f);
}

// ------------------------------------------------------------------ cells ---
// Some six thousand points spread over the skin. A garment records, per cell,
// whether it covers it, how deep under the cloth that is (metres to the nearest
// open edge) and between which heights the cloth lies. The game hides skin and
// lower layers by it, and presses a lower layer under an upper one.
struct Cells {
    std::vector<Vec3> bind, nrm, spread, spreadN; std::vector<uint8_t> part; std::vector<Vec3> stand, standN;    // `stand` for the current LEGUP
    std::unordered_map<uint64_t, std::vector<int>> grid; float g = .03f; float forLeg = -1;
    static uint64_t key(int x, int y, int z) { return ((uint64_t)(uint32_t)(x+4096) << 42) ^ ((uint64_t)(uint32_t)(y+4096) << 21) ^ (uint64_t)(uint32_t)(z+4096); }
    void make() {
        const float keep = LEGUP; LEGUP = 9.f*kPi/180.f;
        TriMesh m; surfaceNets([](const Vec3& p) { return bodyField(p); }, Vec3(-.72f,-.02f,-.2f), Vec3(.72f,1.56f,.24f), .0075f, m);
        // thin out to one point per 17 mm, in a fixed order
        std::unordered_map<uint64_t, std::vector<Vec3>> seen; const float s = .0168f;
        std::vector<uint32_t> order(m.v.size()); for (uint32_t i = 0; i < order.size(); ++i) order[i] = i;
        std::sort(order.begin(), order.end(), [&](uint32_t a, uint32_t b) { return hsh((int)a, 7, 3) < hsh((int)b, 7, 3); });
        for (uint32_t i : order) { Vec3 p = m.v[i].p; if (p.y < .004f || p.y > 1.555f) continue; int x = (int)std::floor(p.x/s), y = (int)std::floor(p.y/s), z = (int)std::floor(p.z/s); bool ok = true;
            for (int a = -1; a <= 1 && ok; ++a) for (int b = -1; b <= 1 && ok; ++b) for (int c = -1; c <= 1 && ok; ++c) { auto it = seen.find(key(x+a,y+b,z+c)); if (it != seen.end()) for (const Vec3& q : it->second) if (lengthSq(q - p) < s*s) { ok = false; break; } }
            if (!ok) continue; seen[key(x,y,z)].push_back(p); spread.push_back(p);
            // Between the buttocks the skin faces the other leg. The cloth over it lies behind (or in front), so that is
            // where the cell has to look, or a coat neither hides nor covers what is there and it comes out at the seat.
            const float fold = sst(.085f, .045f, std::fabs(p.x))*sst(.775f, .815f, p.y)*sst(.955f, .915f, p.y)*sst(.012f, .035f, std::fabs(p.z)); spreadN.push_back(normalizeSafe(lerp(m.v[i].n, Vec3(0, 0, p.z < 0 ? -1.f : 1.f), fold), m.v[i].n)); }
        for (size_t i = 0; i < spread.size(); ++i) { Carry c = carryOf(spread[i]); bind.push_back(lower(spread[i], c, spread[i].x)); nrm.push_back(normalizeSafe(lower(spreadN[i], c, spread[i].x, true), Vec3(0,1,0)));
            part.push_back((uint8_t)(c.arm > .5f ? (spread[i].x > 0 ? 2 : 1) : bind.back().y < .86f ? (spread[i].x > 0 ? 4 : 3) : 0)); }
        LEGUP = keep;
    }
    void pose() {                                            // the cells where the current stand has them
        if (forLeg == LEGUP) return; forLeg = LEGUP; stand = spread; standN = spreadN; const float want = LEGUP;
        for (size_t i = 0; i < stand.size(); ++i) { LEGUP = 9.f*kPi/180.f; Carry c = carryOf(spread[i]); if (c.leg <= 0 || want == LEGUP) continue;
            float sg = spread[i].x < 0 ? -1.f : 1.f; Vec3 p(spread[i].x*sg, spread[i].y, spread[i].z), n(spreadN[i].x*sg, spreadN[i].y, spreadN[i].z);
            p = lerp(p, turnOut(p, kHipX, kHipY, want - LEGUP), c.leg); n = lerp(n, turnOut(n, 0, 0, want - LEGUP), c.leg); p.x *= sg; n.x *= sg; stand[i] = p; standN[i] = normalizeSafe(n, Vec3(0,1,0)); }
        LEGUP = want; grid.clear();
        for (size_t i = 0; i < stand.size(); ++i) grid[key((int)std::floor(stand[i].x/g), (int)std::floor(stand[i].y/g), (int)std::floor(stand[i].z/g))].push_back((int)i);
    }
    int nearest(const Vec3& p) const {
        int x = (int)std::floor(p.x/g), y = (int)std::floor(p.y/g), z = (int)std::floor(p.z/g), best = -1; float bd = 1e9f;
        for (int r = 1; r <= 7; ++r) {
            for (int a = -r; a <= r; ++a) for (int b = -r; b <= r; ++b) for (int c = -r; c <= r; ++c) { if (r > 1 && std::max(std::abs(a), std::max(std::abs(b), std::abs(c))) != r) continue;
                auto it = grid.find(key(x+a,y+b,z+c)); if (it != grid.end()) for (int i : it->second) { float d = lengthSq(stand[i] - p); if (d < bd) { bd = d; best = i; } } }
            if (best >= 0 && bd < sq(r*g)) break;
        }
        return best;
    }
};
static Cells CELLS;

} // namespace wear
