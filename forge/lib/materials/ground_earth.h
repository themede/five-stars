// Earth and what grows on it or falls on it.
#pragma once
#include "ground_tools.h"

namespace materials { namespace under {

struct Earth {
    Vec3 dark = Vec3(.40f, .345f, .28f), pale = Vec3(.625f, .565f, .475f);
    float clods = 1, stones = 1, twigs = 1;      // how much of each, 1 is a tree pit in a street
    float relief = 1;
};

inline void earth(Swatch& sw, int seed, const Earth& e) {
    const float L = sw.Lx, area = L*L, t = sw.texel();
    const int crumb = (int)(L/.009f), fine = (int)(L/std::max(.0045f, 2*t)), dune = (int)(L/.14f);
    sw.field([&](float x, float y, Swatch::Px& p) {
        float u = x/L, v = y/L;
        float d = fbmTile(u, v, dune, 4, seed + 1.f), c = fbmTile(u, v, crumb, 2, seed + 2.f), f = fbmTile(u, v, fine, 1, seed + 3.f);
        p.h = e.relief*(.010f*d + .0022f*c + .0010f*f);
        p.c = lerp(e.dark, e.pale, saturate(.36f + .5f*c + .5f*f + .45f*d))*.94f;
        p.r = .93f;
    });
    // Clods and crumbs: broken lumps, rounded by rain, trodden into the ground.
    struct Lump : Rock { Vec3 c; float sink; float rough; };
    std::vector<Lump> all;
    Rng rng(seed, 31);
    auto add = [&](float share, float r0, float r1, float skew, int kind) {
        float rm = lerpf(r0, r1, 1/(skew + 1)); int n = (int)(share*area/(.62f*kPi*rm*rm));
        for (const Place& p : pack(L, sizes(n, r0, r1, skew, rng), kind ? 1.f : .74f, 6, rng)) {
            Lump k; (Rock&)k = rock(p, kind ? .75f : .62f, kind ? 1.3f : .95f, .30f, rng);
            if (kind) {
                float g = rng.in(.46f, .66f), w = rng();
                k.c = w < .6f ? Vec3(g*1.02f, g, g*.95f) : w < .85f ? Vec3(g*1.08f, g*.98f, g*.86f) : Vec3(g*.96f, g*.97f, g*.97f)*.86f;
                k.rough = .78f;
            } else { k.c = lerp(e.dark, e.pale, rng.in(.12f, .92f)); k.rough = .92f; }
            k.sink = k.H*rng.in(.30f, .80f);
            all.push_back(k);
        }
    };
    add(.34f*e.clods, .0030f, .0240f, 3.6f, 0);
    add(.36f*e.clods, .0022f, .0060f, 1.4f, 0);
    add(.030f*e.stones, .0030f, .0130f, 2.6f, 1);
    lay(sw, all, [&](const Lump& k, float dx, float dy, Texel& q) {
        float u = wrapm(k.x + dx, L)/L, v = wrapm(k.y + dy, L)/L;
        bool stone = k.rough < .9f;
        float c = fbmTile(u, v, crumb, 2, seed + 12.f);
        float a = k.at(dx, dy) + (stone ? 0.f : k.R*.34f*c);
        if (a <= 0) return;
        a = k.H*(1 - std::exp(-1.5f*a/k.H));    // rain rounds the edges off
        float base = e.relief*.010f*fbmTile(u, v, dune, 4, seed + 1.f), h = base + a - k.sink;
        if (h <= q.h) return;
        q.h = h; q.r = k.rough;
        q.c = k.c*(1 + (stone ? .10f : .34f)*c)*(stone ? 1.f : .80f + .24f*saturate(a/k.H));
    });
    // Roots and twigs, thin and half buried; grass stems, pale and flat.
    std::vector<Bit> b; std::vector<Vec3> tone;
    int n = (int)(46*area*e.twigs);
    for (int i = 0; i < n; ++i) {
        bool straw = rng.chance(.55f);
        float len = straw ? rng.in(.02f, .06f) : rng.in(.03f, .13f), w = straw ? rng.in(.0008f, .0014f) : rng.in(.0010f, .0026f);
        w = std::max(w, t*.62f);
        Path p = wander(rng()*L, rng()*L, rng()*2*kPi, len, .006f, straw ? .10f : .20f, straw ? .05f : .16f, rng);
        float lift = rng.in(.0015f, .0045f), dip = rng()*6.f;
        bits(b, p, i, [&](float s) { return w*(straw ? 1.f : 1 - .55f*s); }, [&](float s) { return lift + .0022f*std::sin(dip + s*7); });
        tone.push_back(straw ? Vec3(.66f, .59f, .43f)*rng.in(.75f, 1.f) : Vec3(.33f, .255f, .19f)*rng.in(.8f, 1.35f));
    }
    lay(sw, b, [&](const Bit& k, float dx, float dy, Texel& q) {
        float s, a, w;
        if (!onBit(k, dx, dy, s, a, w)) return;
        float u = wrapm(k.x + dx, L)/L, v = wrapm(k.y + dy, L)/L;
        float h = e.relief*.010f*fbmTile(u, v, dune, 4, seed + 1.f) + lerpf(k.za, k.zb, s) + w*std::sqrt(1 - a*a)*.9f;
        if (h <= q.h) return;
        q.h = h; q.c = tone[(size_t)k.id]*(1.05f - .30f*a*a); q.r = .82f;
    });
}

inline void soilTile(Swatch& sw, int seed) {
    Earth e;                                     // trodden and dry, a shade paler than under leaves or grass
    e.dark = Vec3(.436f, .386f, .325f); e.pale = Vec3(.668f, .610f, .525f);
    earth(sw, seed, e);
    even(sw, .26f, .9f, .9f);
}

// ---------------------------------------------------------------- lawn ---
// Tufts of blades over earth. Every blade starts upright in its tuft, leans
// out and droops. k keeps the true height while drawing, h only a share of it:
// blades overlap like a thatch and their real cliffs would be noise in a map.
struct Turf {
    float spacing = .0125f;                      // between tufts
    float length = .050f, spread = .5f;          // blade, metres; share of random lengths
    float dry = .10f, lean = .35f;               // share of straw; pull of the mower, one way
    float cover = 1;
};
inline void turf(Swatch& sw, int seed, const Turf& g) {
    const float L = sw.Lx, t = sw.texel();
    Swatch::Level& V = sw.lv[0];
    for (float& k : V.k) k = 0;
    struct Blade { Vec3 c; float len, r; bool dry; };
    std::vector<Blade> blades; std::vector<Bit> b;
    Rng rng(seed, 41);
    const float way = .9f;                       // the mower's direction, never along an axis
    int tufts = (int)(sq(L/g.spacing)*.80f*g.cover);
    for (const Place& p : pack(L, std::vector<float>((size_t)tufts, g.spacing*.5f), .80f, 12, rng)) {
        float c = fbmTile(p.x/L, p.y/L, (int)(L/.09f), 2, seed + 21.f);          // clumps a hand wide
        float age = saturate(.5f + 1.1f*c + rng.in(-.35f, .35f)), hue = rng(), tall = rng.in(.72f, 1.18f)*(1 + .35f*c);
        int n = 4 + (int)(rng()*5);
        for (int i = 0; i < n; ++i) {
            Blade d; d.dry = rng.chance(g.dry); d.len = g.length*tall*rng.in(1 - g.spread, 1.f);
            float az = rng()*2*kPi, up = rng.in(.55f, 1.35f), droop = rng.in(.4f, 2.0f);
            if (d.dry) { up = rng.in(.05f, .5f); droop = .6f; }
            Vec3 fresh = lerp(Vec3(.385f, .465f, .245f), Vec3(.545f, .610f, .350f), rng()*.45f + .55f*age);
            fresh = lerp(fresh, Vec3(.355f, .450f, .285f), hue*.55f);
            d.c = d.dry ? lerp(Vec3(.62f, .55f, .36f), Vec3(.46f, .385f, .255f), rng()) : fresh;
            d.r = d.dry ? .95f : rng.in(.84f, .94f);     // a single blade is glossier, a lawn from standing height is not
            // Walk along the blade: it turns from upright to lying down.
            float x = p.x + rng.in(-.35f, .35f)*g.spacing, y = p.y + rng.in(-.35f, .35f)*g.spacing, z = 0, sweep = rng.in(-.5f, .5f);
            float w0 = std::max(rng.in(.0011f, .0019f), t*.80f);
            const int seg = 6; float ds = d.len/seg;
            Path w; std::vector<float> zs;
            for (int s = 0; s <= seg; ++s) {
                w.p.push_back(Vec3(x, y, (float)s/seg)); zs.push_back(z);
                float el = up - droop*s/seg, a = az + sweep*s/seg, flat = std::cos(el);
                x += (std::cos(a)*flat + std::cos(way)*g.lean*(float)s/seg)*ds; y += (std::sin(a)*flat + std::sin(way)*g.lean*(float)s/seg)*ds;
                z = std::max(z + std::sin(el)*ds, d.dry ? .002f : .004f);
            }
            int id = (int)blades.size(); blades.push_back(d);
            bits(b, w, id, [&](float s) { return w0*(s < .55f ? .8f + .36f*s : 1 - 1.55f*(s - .55f)); },
                 [&](float s) { float f = s*seg; int i0 = std::min(seg - 1, (int)f); return lerpf(zs[(size_t)i0], zs[(size_t)i0 + 1], f - i0); });
        }
    }
    const float top = g.length*.72f;
    lay(sw, b, [&](const Bit& k, float dx, float dy, Texel& q) {
        float s, a, w;
        if (!onBit(k, dx, dy, s, a, w)) return;
        const Blade& d = blades[(size_t)k.id];
        float z = lerpf(k.za, k.zb, s) + w*.3f*(1 - std::fabs(a));
        if (z <= q.k) return;
        float along = lerpf(k.sa, k.sb, s)/d.len;
        q.k = z;
        float light = lerpf(.52f, 1.f, sst(-.004f, top, z));                 // little sky reaches the foot of a tuft
        Vec3 c = d.c*(.90f + .16f*along)*(1 - .16f*sst(.30f, .0f, std::fabs(a)));   // the fold down the middle is darker
        if (!d.dry && along > .93f) c = lerp(c, Vec3(.56f, .52f, .34f), .55f);      // the cut end dries out
        q.c = c*light;
        q.h = .072f*z + w*.25f*std::fabs(a);                                  // folded blade: a shallow V
        q.r = d.r;
    });
}
inline void lawnTile(Swatch& sw, int seed) {
    Earth e; e.dark = Vec3(.23f, .195f, .145f); e.pale = Vec3(.38f, .325f, .24f); e.twigs = 3; e.stones = .3f; e.relief = .5f;
    earth(sw, seed, e);
    turf(sw, seed, Turf());
    even(sw, .24f, .92f, .9f, .8f);
}

} } // namespace materials::under
