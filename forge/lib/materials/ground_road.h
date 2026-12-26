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
        float dust = fbmTile(u, v, wear, 4, seed + 8.f);          // packed closer in one place than in another
        p.c = p.c*(1 + .03f*dust);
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
        float rub = sst(k.H*.45f, k.H*.95f, a)*saturate(k.bare + .40f*fbmTile(u, v, wear, 4, seed + 8.f));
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
        Path w = split(rng()*sw.Lx, rng()*sw.Ly, dir, len, .009f, rng);
        auto wide = [&](float t) { return width*(.35f + .65f*std::sin(kPi*saturate(t*.94f + .03f))); };
        auto deep = [&](float t) { return depth*sst(0.f, .12f, t)*sst(1.f, .75f, t); };
        bits(b, w, i, wide, deep);
        for (int f = 0; f < 2; ++f) {
            if (rng.chance(.35f)) continue;
            const Vec3 at = w.p[(size_t)(w.p.size()*rng.in(.2f, .8f))];
            Path fork = split(at.x, at.y, dir + (rng.chance(.5f) ? 1.f : -1.f)*rng.in(.5f, 1.2f), len*rng.in(.15f, .45f), .008f, rng);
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
    RoadMix mix; mix.binder = mix.binder*.88f;   // blacker than the stones of a yard
    roadMix(sw, seed, mix);
    roadCracks(sw, seed, 7, .34f, .0024f, .0022f, .55f);
    even(sw, .8f, .9f, .9f, .9f);
}

// ------------------------------------------------------- opened and closed ---
// A street that was dug up: a trench across the tile filled with newer, blacker
// mix, its cuts sealed with tar, old cracks poured over, one corner breaking up.
inline void tar(Swatch& sw, const std::vector<Bit>& b, int seed) {
    const float L = sw.Lx; const int n = (int)(L/.026f), f = (int)(L/.006f);
    lay(sw, b, [&](const Bit& k, float dx, float dy, Texel& q) {
        float t, a, w;
        if (!onBit(k, dx, dy, t, a, w)) return;
        float u = wrapm(k.x + dx, L)/L, v = wrapm(k.y + dy, L)/L;
        float g = noise2(u*n, v*n, n, n, seed + 31), e = 1 - std::fabs(a) - .22f*saturate(.5f + g);
        if (e <= 0) return;
        float m = sst(0.f, .16f, e), s = noise2(u*f, v*f, f, f, seed + 32);
        q.c = lerp(q.c, Vec3(.172f, .172f, .178f)*(1 + .10f*g + .06f*s), m);
        q.h = lerpf(q.h, q.h*.25f + .0016f*std::sqrt(saturate(e*1.6f)) + .0002f*g, m);
        q.r = lerpf(q.r, .58f + .06f*g + .04f*s, m);
    });
}
inline void patchedTile(Swatch& sw, int seed) {
    const float L = sw.Lx;
    RoadMix old, fresh; old.pits = .035f;
    fresh.binder = Vec3(.168f, .170f, .178f); fresh.bare = .34f; fresh.coarse = .30f; fresh.mid = .40f; fresh.depth = .0008f; fresh.pits = .004f;
    roadMix(sw, seed, old);
    // The breaking corner: a net of cracks, the pieces a little loose.
    const int net = (int)(L/.105f), zone = (int)(L/.9f), wob = (int)(L/.05f), rag = (int)(L/.012f);
    sw.field([&](float x, float y, Swatch::Px& p) {
        float u = x/L, v = y/L, where = noise2(u*zone, v*zone, zone, zone, seed + 41);
        float amount = sst(.46f, .74f, where + .10f*sst(.9f, .4f, std::fabs(y - L*.5f))); if (amount <= 0) return;
        float wx = .30f*noise2(u*wob, v*wob, wob, wob, seed + 42) + .10f*noise2(u*rag, v*rag, rag, rag, seed + 44), wy = .30f*noise2(u*wob, v*wob, wob, wob, seed + 43) + .10f*noise2(u*rag, v*rag, rag, rag, seed + 45), b;
        float id = cell2(u*net + wx, v*net + wy, net, net, seed + 46, b);
        float c = sst(.055f*amount + .012f, .010f, b)*sst(0.f, .3f, amount);
        p.h += -.0045f*c + .0011f*(id - .5f)*amount*(1 - c); p.c = p.c*(1 - .52f*c)*(1 + .06f*(id - .5f)*amount); p.r = lerpf(p.r, .95f, c);
    });
    roadCracks(sw, seed, 9, .5f, .0030f, .0030f, .6f);
    Rng rng(seed, 27);
    std::vector<Bit> poured; auto flat = [](float) { return 0.f; };
    for (int i = 0; i < 3; ++i) {                // poured along old cracks, before the trench was cut
        float y = wrapm(L*.5f + (rng.chance(.5f) ? 1.f : -1.f)*rng.in(.85f, 2.1f), L);
        Path w = split(rng()*L, y, rng.chance(.6f) ? rng.in(-.25f, .25f) : rng.in(1.2f, 1.9f), rng.in(1.4f, 2.8f), .075f, rng);
        bits(poured, w, i, [&](float s) { return .019f*sst(-.02f, .05f, s)*sst(1.02f, .95f, s) + .0030f*std::sin(s*37) + .002f*std::sin(s*83 + 1); }, flat);
    }
    tar(sw, poured, seed);
    // Half the side, laid twice along the trench: the strip is narrow and stones this small never show it.
    Swatch now; now.begin(L*.5f, L*.5f, sw.texel()); roadMix(now, seed + 101, fresh);
    // Two saw cuts, straight but never quite parallel to the street.
    const float mid = L*rng.in(.45f, .55f), half = .47f, slow = .011f;
    const int s1 = 2, dip = (int)(L/.55f);
    auto edge = [&](float x, float side) { return mid + side*half + slow*noise2(x/L*s1, side*3.3f + .5f, s1, 64, seed + 47); };
    Swatch::Level& A = sw.lv[0]; const Swatch::Level& B = now.lv[0]; const int N = sw.Nx; const float t = sw.texel();
    forge::parallelFor(sw.Ny, [&](int j) { for (int i = 0; i < N; ++i) {
        float x = (i + .5f)*t, y = (j + .5f)*t, d = std::min(y - edge(x, -1), edge(x, 1) - y);
        if (d < -.004f) continue;
        size_t o = (size_t)j*N + i, k = (size_t)(j % now.Ny)*now.Nx + i % now.Nx; float in = sst(-.002f, .002f, d);
        float sag = -.0030f + .0022f*noise2(x/L*dip, y/L*dip, dip, dip, seed + 48);       // it settled after the roller left
        A.c[o] = lerp(A.c[o], B.c[k], in); A.h[o] = lerpf(A.h[o], B.h[k] + sag, in); A.r[o] = lerpf(A.r[o], B.r[k], in);
    } });
    std::vector<Bit> b; int id = 0;
    auto wave = [&](int k) { return [&rng, k](float s) { return .024f + .007f*std::sin(2*kPi*(s*(3 + k) + k*.3f)); }; };
    for (float side : { -1.f, 1.f }) {
        Path w; const int n = 60; for (int i = 0; i <= n; ++i) { float x = L*i/n; w.p.push_back(Vec3(x, edge(x, side), (float)i/n)); }
        bits(b, w, id, wave(id), flat); ++id;
    }
    tar(sw, b, seed);
    even(sw, 1.6f, .25f, .5f);
}

} } // namespace materials::under
