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
            l.tone = c*rng.in(.91f, 1.09f); l.matte = under ? .84f : rng.in(.54f, .68f);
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

} // namespace grown
} // namespace materials
