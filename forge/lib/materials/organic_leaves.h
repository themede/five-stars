// Foliage laid leaf by leaf: twigs carry their leaves on alternate sides, and
// the bank is several twigs deep, dark inside and lit outside.
#pragma once
#include "organic_tools.h"

namespace materials {
namespace grown {

struct Leaf {
    float x, y, reach;              // the middle, metres
    float ax, ay;                   // unit vector from stalk to tip
    float len, wide, bend;          // half length, half width, sideways bend
    float z, slopeA, slopeB, fold, droop;
    Vec3 tone; float veins; float matte; int id;
    bool twig;
};

struct Bush {
    float leaf = .050f;             // length of an ordinary leaf, metres
    float slim = .50f;              // width over length
    int twigs = 760;
    float deep = .034f;             // metres from the front of the bank to its back
};

// Half width of a leaf at `t` from stalk to tip: full near the stalk, a point at the end.
inline float outline(float t, float tip) {
    if (t <= 0 || t >= 1) return 0;
    const float peak = .55f/(.55f + tip);
    return std::pow(t/peak, .55f)*std::pow((1 - t)/(1 - peak), tip);
}

inline void drawLeaves(Swatch& sw, float L, int seed, const Bush& b) {
    under::Rng rng(seed, 71);
    std::vector<Leaf> all;
    for (int i = 0; i < b.twigs; ++i) {
        // Twigs come in order from the back of the bank to its front.
        const float front = (i + .5f)/b.twigs, z = -b.deep*(1 - front);
        float x = spreadU(i, seed + 72)*L, y = spreadV(i, seed + 72)*L, dir = rng.in(0, 2*kPi);
        const float curl = rng.in(-.22f, .22f), size = rng.in(.78f, 1.18f)*b.leaf;
        const float vigour = rng();                       // a young twig is paler and yellower
        const int count = 5 + (int)(rng()*5);
        const float step = size*rng.in(.42f, .58f), tx = rng.in(-.35f, .35f), ty = rng.in(-.35f, .35f);
        float side = rng.chance(.5f) ? 1.f : -1.f;
        for (int k = 0; k < count; ++k) {
            const float cx = std::cos(dir), cy = std::sin(dir), out = (float)k/(count - 1);
            Leaf s{}; s.twig = true; s.x = x + cx*step*.5f; s.y = y + cy*step*.5f; s.ax = cx; s.ay = cy;
            s.len = step*.56f; s.wide = lerpf(.0016f, .0008f, out); s.reach = s.len + s.wide;
            s.z = z - .004f; s.id = (int)all.size(); s.tone = Vec3(.42f,.36f,.27f);
            all.push_back(s);
            const float turn = k == count - 1 ? rng.in(-.2f, .2f) : side*rng.in(.65f, 1.15f);
            const float a = dir + turn, grow = lerpf(.82f, 1.08f, std::sin(kPi*(.2f + .7f*out)))*rng.in(.86f, 1.12f);
            Leaf l{}; l.ax = std::cos(a); l.ay = std::sin(a);
            l.len = size*grow*.5f; l.wide = l.len*b.slim*rng.in(.84f, 1.16f); l.bend = rng.in(-.16f, .16f);
            l.x = x + l.ax*l.len*1.12f; l.y = y + l.ay*l.len*1.12f; l.reach = l.len*1.15f;
            l.z = z + rng.in(-.003f, .005f);
            l.slopeA = tx*cx + ty*cy + rng.in(-.34f, .20f); l.slopeB = rng.in(-.42f, .42f);
            l.fold = rng.in(.10f, .42f); l.droop = rng.in(.05f, .34f);
            const float young = saturate(.55f*vigour + .30f*out + rng.in(-.12f, .12f));
            const bool under = rng.chance(.09f);
            Vec3 c = mix(Vec3(.455f,.515f,.415f), Vec3(.600f,.640f,.470f), young);
            if (under) c = mix(c, Vec3(.60f,.63f,.55f), .6f);
            if (rng.chance(.035f)) c = mix(c, Vec3(.62f,.56f,.36f), rng.in(.3f, .8f));
            l.tone = c*rng.in(.91f, 1.09f); l.matte = under ? .86f : rng.in(.62f, .76f);
            l.veins = under ? 1.6f : 1.f; l.id = (int)all.size();
            all.push_back(l);
            x += cx*step; y += cy*step; dir += curl + rng.in(-.12f, .12f); side = -side;
        }
    }
    std::stable_sort(all.begin(), all.end(), [](const Leaf& p, const Leaf& q) { return p.z < q.z; });
    Swatch::Level& l0 = sw.lv[0];
    std::fill(l0.h.begin(), l0.h.end(), -b.deep - .010f);
    std::fill(l0.c.begin(), l0.c.end(), Vec3(.27f,.285f,.225f));
    std::fill(l0.r.begin(), l0.r.end(), .92f);

    under::lay(sw, all, [&](const Leaf& l, float dx, float dy, under::Texel& q) {
        float X = (dx*l.ax + dy*l.ay)/l.len, Y = (dy*l.ax - dx*l.ay)/l.wide;
        // Everything further back is in the shade of what is in front of it.
        const float light = lerpf(.66f, 1.03f, sst(-b.deep, 0.f, l.z));
        if (l.twig) {
            if (std::fabs(X) >= 1 || std::fabs(Y) >= 1) return;
            const float h = l.z + l.wide*std::sqrt(1 - Y*Y);
            if (h <= q.h) return;
            q.h = h; q.c = l.tone*light; q.r = .85f; return;
        }
        Y -= l.bend*(X*X - .4f)*l.len/l.wide;
        const float t = X*.5f + .5f;
        if (t < 0 && t > -.10f && std::fabs(Y)*l.wide < .0007f) {       // the stalk
            const float h = l.z - .002f; if (h > q.h) { q.h = h; q.c = Vec3(.50f,.52f,.36f)*light; q.r = .7f; } return;
        }
        const float w = outline(t, 1.05f)*(1 + .035f*std::sin(t*46.f + l.id));
        const float a = std::fabs(Y);
        if (a >= w || w <= 0) return;
        // Side veins leave the midrib forward, alternating a little from half to half.
        const float n = t*9.5f - a*l.wide/l.len*4.6f + (Y > 0 ? .33f : 0.f) + l.id*.37f;
        const float vein = sst(.17f, .02f, std::fabs(fr(n) - .5f))*sst(1.f, .55f, a/w)*sst(.02f, .12f, a);
        const float rib = sst(.085f, .02f, a*lerpf(1.f, 1.7f, t));
        const float h = l.z + X*l.len*l.slopeA + Y*l.wide*l.slopeB + a*l.wide*l.fold - l.droop*l.len*X*X*.6f
                      + .00036f*std::sin((fr(n) - .5f)*2*kPi)*sst(.05f, .3f, a)*sst(1.f, .7f, a/w) - .0006f*rib;
        if (h <= q.h) return;
        const float blade = hf(l.id, (int)std::floor(X*18), (int)std::floor(Y*7));
        Vec3 c = l.tone*light*(1 + (Y > 0 ? .035f : -.035f) - .07f*sst(.80f, 1.f, a/w) + .03f*(blade - .5f));
        c = mix(c, l.tone*light*1.24f, saturate((.62f*rib + .30f*vein)*l.veins));
        q.h = h; q.c = c; q.r = l.matte + .06f*vein + (1 - light)*.25f;
    });
    // Leaves hang in the air, a map only has slopes: at true height every leaf
    // would wear a black rim. Half of it keeps the overlap and loses the rim.
    for (float& h : l0.h) h *= .5f;
    under::even(sw, .22f, .75f, 0);
}

// Ivy on a house wall. Every leaf hangs from its stalk with the tip down and
// away from the wall, over the root of the next one below, like a shingle.
struct IvyLeaf { float x, y, reach, ax, ay, len, z, tilt, roll, cup; Vec3 tone; float matte; int id; bool stem; };

inline void drawIvy(Swatch& sw, float L, int seed) {
    under::Rng rng(seed, 77);
    std::vector<IvyLeaf> all;
    const int leaves = (int)knob(pm::tiles::ivy, "leaves", 1150, 100, 2400, "leaves on a tile"), stems = 60;
    const float red = knob(pm::tiles::ivy, "red", .025f, 0, 1, "share of leaves that have turned");
    for (int i = 0; i < stems; ++i) {                       // they climb the wall behind the leaves
        IvyLeaf l{}; l.stem = true; l.x = spreadU(i, seed + 78)*L; l.y = spreadV(i, seed + 78)*L;
        const float a = kPi*.5f + rng.in(-.5f, .5f); l.ax = std::cos(a); l.ay = std::sin(a);
        l.len = rng.in(.10f, .22f); l.roll = rng.in(.0018f, .0040f); l.reach = l.len; l.z = -.040f; l.id = i;
        l.tone = Vec3(.40f,.34f,.27f)*rng.in(.85f, 1.15f); all.push_back(l);
    }
    for (int i = 0; i < leaves; ++i) {
        IvyLeaf l{}; const float front = (i + .5f)/leaves;
        l.x = spreadU(i, seed + 79)*L; l.y = spreadV(i, seed + 79)*L; l.id = i + 1000;
        const float a = -kPi*.5f + rng.in(-.55f, .55f); l.ax = std::cos(a); l.ay = std::sin(a);
        l.len = lerpf(.052f, .112f, std::pow(rng(), .8f)); l.reach = l.len*1.04f;
        l.z = -.030f*(1 - front) + rng.in(-.003f, .003f);
        l.tilt = rng.in(.14f, .42f); l.roll = rng.in(-.22f, .22f); l.cup = rng.in(.05f, .26f);
        const float young = saturate(sq(rng())*1.1f - .8f*(l.len - .08f)/.06f*.2f);
        Vec3 c = mix(Vec3(.395f,.478f,.345f), Vec3(.520f,.580f,.385f), young);
        if (fr(i*.6180340f) < red) c = mix(c, Vec3(.54f,.42f,.31f), rng.in(.30f, .65f));             // the first to turn, never two together
        l.tone = c*rng.in(.90f, 1.10f); l.matte = rng.in(.58f, .72f);
        all.push_back(l);
    }
    std::stable_sort(all.begin(), all.end(), [](const IvyLeaf& p, const IvyLeaf& q) { return p.z < q.z; });
    Swatch::Level& l0 = sw.lv[0];
    std::fill(l0.h.begin(), l0.h.end(), -.046f);
    std::fill(l0.c.begin(), l0.c.end(), Vec3(.235f,.235f,.205f));
    std::fill(l0.r.begin(), l0.r.end(), .92f);

    under::lay(sw, all, [&](const IvyLeaf& l, float dx, float dy, under::Texel& q) {
        const float X = (dx*l.ax + dy*l.ay)/l.len, Y = (dy*l.ax - dx*l.ay)/l.len;      // along and across, in lengths
        if (l.stem) {
            const float d = (Y - .05f*std::sin(X*7 + l.id))*l.len/l.roll;
            if (std::fabs(d) >= 1 || std::fabs(X) >= 1) return;
            const float h = l.z + l.roll*std::sqrt(1 - d*d);
            if (h > q.h) { q.h = h; q.c = l.tone*.62f; q.r = .9f; }
            return;
        }
        // Three lobes forward, two small ones back: the point belongs to the one it lies deepest in.
        static const float dir[5] = { 0, .86f, -.86f, 1.95f, -1.95f }, size[5] = { 1.f, .80f, .80f, .42f, .42f }, wide[5] = { .30f, .25f, .25f, .20f, .20f };
        float in = -1, T = 0, A = 0, W = 1; int lobe = 0;
        for (int k = 0; k < 5; ++k) {
            const float turn = dir[k] + .12f*(rnd(l.id, k + 1, seed) - .5f), grow = size[k]*(1 + .16f*(rnd(l.id, k + 7, seed) - .5f));
            const float cs = std::cos(turn), sn = std::sin(turn), t = (X*cs + Y*sn)/grow, a = (Y*cs - X*sn)/grow;
            if (t <= 0 || t >= 1) continue;
            const float w = wide[k]/size[k]*outline(t, .95f)*(1 + .045f*std::sin(t*31 + l.id + k));
            const float deep = (w - std::fabs(a))*grow;
            if (deep > in) { in = deep; T = t; A = a; W = w; lobe = k; }
        }
        if (in <= 0) return;
        const float a = std::fabs(A), n = T*6.2f - a*5.f + (A > 0 ? .4f : 0.f) + l.id*.31f;
        const float rib = sst(.030f, .006f, a*lerpf(1.f, 1.8f, T))*(lobe > 2 ? .6f : 1.f);
        const float vein = sst(.13f, .02f, std::fabs(fr(n) - .5f))*sst(1.f, .5f, a/W)*sst(.02f, .08f, a);
        const float pillow = std::sin((fr(n) - .5f)*2*kPi)*sst(.02f, .10f, a)*sst(1.f, .7f, a/W);
        const float h = l.z + l.len*(X*l.tilt + Y*l.roll + a*l.cup*.8f - .16f*X*X) + .00055f*pillow - .0009f*rib - .0012f*sst(.02f, 0.f, in);
        if (h <= q.h) return;
        const float light = lerpf(.58f, 1.04f, sst(-.030f, 0.f, l.z))*lerpf(.80f, 1.f, sst(0.f, .55f, X + .25f));
        const float mottle = gn((l.x + dx)*95 + l.id, (l.y + dy)*95, 0, 0, seed + 5);
        Vec3 c = l.tone*light*(1 + .05f*mottle + .05f*pillow - .10f*sst(.025f, 0.f, in));
        c = mix(c, mix(l.tone, Vec3(.68f,.70f,.52f), .55f)*light, saturate(.62f*rib + .30f*vein));
        q.h = h; q.c = c; q.r = l.matte + .05f*mottle + .06f*vein + (1 - light)*.30f;
    });
    under::even(sw, .30f, .75f, 0);
}

} // namespace grown
} // namespace materials
