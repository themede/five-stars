// Asphalt: crushed stone set in bitumen, rolled flush and rubbed bare by tyres.
#pragma once
#include "ground_tools.h"

namespace materials { namespace under {

struct RoadMix {
    float coarse = .40f, mid = .30f;             // share of the surface each stone size covers
    float bare = .80f;                           // how much of the bitumen film the tyres took off
    float depth = .0011f;                        // how deep the binder sits between the stones
    float pits = .020f;                          // share of coarse stones torn out
    Vec3 binder = Vec3(.258f, .262f, .272f);   // bitumen greys as it ages
};

inline Vec3 roadStone(Rng& rng) {
    float g = rng.in(.34f, .50f), k = rng();
    Vec3 c = k < .60f ? Vec3(g*.985f, g, g*1.025f)                       // trap rock
           : k < .80f ? Vec3(g*1.06f, g*1.0f, g*.93f)*1.06f              // tan granite
           : k < .92f ? Vec3(g*1.0f, g*1.0f, g*.985f)*1.24f              // pale quartz
                      : Vec3(g*1.10f, g*.95f, g*.90f)*.96f;              // reddish
    return c;
}

inline void roadMix(Swatch& sw, int seed, const RoadMix& m) {
    const float L = sw.Lx, area = L*L;
    const int fine = (int)(L/.0042f), sand = (int)(L/.0033f), wear = (int)(L/.16f);
    sw.field([&](float x, float y, Swatch::Px& p) {
        float u = x/L, v = y/L;
        float g = fbmTile(u, v, fine, 2, seed + 3.f), s = noiseTile(Vec3(u*sand, v*sand, seed + 5.f), sand);
        float grain = sst(.20f, .55f, s + .4f*g);
        p.c = lerp(m.binder*(1 + .30f*g), Vec3(.40f, .395f, .385f), grain*(.25f + .45f*m.bare));
        p.h = -m.depth + .00045f*g + .00035f*grain;
        p.r = .90f - .06f*grain;
        float dust = fbmTile(u, v, wear, 3, seed + 8.f);          // grit packed between the stones where few wheels pass
        p.c = p.c*(1 + .22f*dust);
    });
    struct Stone : Rock { Vec3 c; float top, bare; bool pit; };
    std::vector<Stone> all;
    Rng rng(seed, 11);
    auto add = [&](float share, float r0, float r1, float skew) {
        float rm = (r0 + r1)*.5f; int n = (int)(share*area/(.62f*kPi*rm*rm));
        for (const Place& p : pack(L, sizes(n, r0, r1, skew, rng), .84f, 10, rng)) {
            Stone k; (Rock&)k = rock(p, .60f, 1.5f, .16f, rng);
            k.c = roadStone(rng); k.top = -m.depth*.75f*sq(rng()); k.bare = std::pow(rng(), lerpf(1.6f, .35f, m.bare));
            k.pit = p.r > .0035f && rng.chance(m.pits);
            all.push_back(k);
        }
    };
    add(m.coarse, .0042f, .0078f, 1.1f);
    add(m.mid, .0021f, .0040f, 1.f);
    lay(sw, all, [&](const Stone& k, float dx, float dy, Texel& q) {
        float a = k.at(dx, dy);
        if (a <= 0) return;
        if (k.pit) {                             // the socket a stone left behind
            float in = sst(0.f, k.H*.7f, a);
            q.h = std::min(q.h, -m.depth - .0016f*in); q.c = lerp(q.c, m.binder*.72f, in); q.r = .93f;
            return;
        }
        float h = k.top - k.H + a;
        if (h <= q.h) return;
        float u = wrapm(k.x + dx, L)/L, v = wrapm(k.y + dy, L)/L;
        float rub = sst(k.H*.45f, k.H*.95f, a)*saturate(k.bare + .95f*fbmTile(u, v, wear, 3, seed + 8.f));
        float g = noiseTile(Vec3(u*sand, v*sand, seed + 6.f), sand);
        q.h = h + .00012f*g;
        q.c = lerp(m.binder*1.16f, k.c*(1 + .10f*g), rub);
        q.r = lerpf(.86f, .70f, rub);            // polished crowns shine a little at a low angle
    });
}

// Hairline cracks: they wander from stone to stone and fork.
inline void roadCracks(Swatch& sw, int seed, int count, float length, float width, float depth, float dark) {
    std::vector<Bit> b;
    Rng rng(seed, 23);
    for (int i = 0; i < count; ++i) {
        float len = length*rng.in(.5f, 1.2f), dir = rng()*2*kPi;
        Path w = wander(rng()*sw.Lx, rng()*sw.Ly, dir, len, .011f, .42f, .16f, rng);
        auto wide = [&](float t) { return width*(.35f + .65f*std::sin(kPi*saturate(t*.94f + .03f))); };
        auto deep = [&](float t) { return depth*sst(0.f, .12f, t)*sst(1.f, .75f, t); };
        bits(b, w, i, wide, deep);
        for (int f = 0; f < 2; ++f) {
            if (rng.chance(.35f)) continue;
            const Vec3 at = w.p[(size_t)(w.p.size()*rng.in(.2f, .8f))];
            Path fork = wander(at.x, at.y, dir + (rng.chance(.5f) ? 1.f : -1.f)*rng.in(.5f, 1.2f), len*rng.in(.15f, .45f), .010f, .45f, .16f, rng);
            bits(b, fork, i, [&](float t) { return width*.8f*(1 - .7f*t); }, [&](float t) { return depth*(1 - t); });
        }
    }
    lay(sw, b, [&](const Bit& k, float dx, float dy, Texel& q) {
        float t, a, w;
        if (!onBit(k, dx, dy, t, a, w)) return;
        float cut = (1 - sq(a))*saturate(lerpf(k.za, k.zb, t)/depth);
        q.h = std::min(q.h, -depth*cut); q.c = q.c*(1 - dark*cut*.5f); q.r = lerpf(q.r, .95f, cut);
    });
}

inline void asphaltTile(Swatch& sw, int seed) {
    roadMix(sw, seed, RoadMix());
    roadCracks(sw, seed, 7, .34f, .0024f, .0022f, .55f);
    even(sw, .8f, .9f, .9f, .9f);
}

} } // namespace materials::under
