// Loose things on the ground: gravel, and leaves under street trees.
#pragma once
#include "ground_earth.h"

namespace materials { namespace under {

inline void gravelTile(Swatch& sw, int seed) {
    const float L = sw.Lx, area = L*L;
    const int dust = (int)(L/.0050f), lump = (int)(L/.020f);
    sw.field([&](float x, float y, Swatch::Px& p) {
        float u = x/L, v = y/L, g = noise2(u*dust, v*dust, dust, dust, seed + 1), d = noise2(u*lump, v*lump, lump, lump, seed + 2);
        p.c = Vec3(.375f, .35f, .315f)*(1 + .28f*g + .15f*d); p.h = -.010f + .0014f*d + .0009f*g; p.r = .94f;
    });
    struct Stone : Rock { Vec3 c; float z, r; };
    std::vector<Stone> all;
    Rng rng(seed, 71);
    // Three layers settle one into the gaps of the other, the last ones lie loose.
    for (int layer = 0; layer < 4; ++layer) {
        float share = layer == 0 ? .9f : layer == 1 ? .8f : layer == 2 ? .55f : .30f, r0 = .0032f, r1 = layer < 3 ? .0130f : .0085f, rm = r0 + (r1 - r0)*.36f;
        for (const Place& p : pack(L, sizes((int)(share*area/(.62f*kPi*rm*rm)), r0, r1, 1.8f, rng), .80f, 8, rng)) {
            Stone k; (Rock&)k = rock(p, .95f, 1.25f, .45f, rng);
            float g = rng.in(.42f, .68f), t = rng();
            k.c = t < .50f ? Vec3(g*1.01f, g, g*.975f) : t < .72f ? Vec3(g*1.07f, g*.985f, g*.87f) : t < .84f ? Vec3(g*.97f, g*.98f, g*.985f)*.86f : t < .93f ? Vec3(g*1.04f, g*.90f, g*.83f)*.92f : Vec3(.70f, .685f, .65f);
            k.r = rng.in(.78f, .92f); k.z = -.0095f + .0030f*layer + rng.in(-.0015f, .0015f);
            all.push_back(k);
        }
    }
    const int skin = (int)(L/.0042f);
    lay(sw, all, [&](const Stone& k, float dx, float dy, Texel& q) {
        float a = k.at(dx, dy); if (a <= 0) return;
        a = k.H*(1 - std::exp(-1.9f*a/k.H));                 // tumbled: corners gone, facets still felt
        float h = k.z + a - k.H*.25f; if (h <= q.h) return;
        float u = wrapm(k.x + dx, L)/L, v = wrapm(k.y + dy, L)/L, g = noise2(u*skin, v*skin, skin, skin, seed + 5);
        float dusty = sst(.75f, .15f, a/k.H);                // dust lies on the shoulders, rain washes the top
        q.h = h + .00010f*g; q.r = k.r + .08f*dusty; q.c = lerp(k.c*(1 + .09f*g), Vec3(.44f, .415f, .375f), .42f*dusty)*(.80f + .20f*sst(0.f, .5f, a/k.H));
    });
    for (float& h : sw.lv[0].h) h *= .55f;                   // full height is all cliffs at this texel; shade keeps the depth
    even(sw, .30f, .9f, .9f);
}

// ---------------------------------------------------------------- leaves ---
// A leaf is a few pointed lobes on one stalk, each with its own midrib. It
// dries, curls up at the rim and lies over whatever is below it.
struct Leaf {
    float x, y, reach; int id;
    float cs, sn, R; int kind;                               // 0 plane tree, 1 oak, 2 small oval, 3 ginkgo fan
    Vec3 c, rim; float curl, fold, lift, spots; int n;
    float ax[5], ay[5], len[5], wid[5];
    // Inside: how far the rim is (share of R, above 0), and the nearest vein.
    float in(float px, float py, float& vein, float jag) const {
        float X = (px*cs + py*sn)/R, Y = (-px*sn + py*cs)/R, best = -1; vein = 9;
        if (kind == 3) {                                     // a fan with a notch, veins like rays
            float a = std::atan2(X, Y + .55f), r = std::sqrt(X*X + sq(Y + .55f));
            float edge = 1.30f + .035f*std::sin(a*23 + id) + jag*.5f - .34f*sst(.09f, 0.f, std::fabs(a));
            best = std::min(edge - r, (.98f - std::fabs(a))*r*.8f + .03f); vein = std::fabs(fr(a*9.f) - .5f)*r*.22f + .010f; return best;
        }
        for (int i = 0; i < n; ++i) {
            float al = X*ax[i] + (Y + .55f)*ay[i], ac = X*ay[i] - (Y + .55f)*ax[i], t = al/len[i];
            if (t < -.05f || t > 1.02f) continue;
            float s = saturate(t), body = wid[i]*std::pow(std::sin(kPi*std::pow(s, kind == 0 ? .74f : .85f)), kind == 2 ? .85f : 1.05f);
            float tooth = kind == 2 ? 0.f : (kind == 0 ? .055f : .15f)*std::fabs(std::sin(s*kPi*(kind == 0 ? 3.5f : 3.f)))*sst(.0f, .3f, s)*sst(1.f, .8f, s);
            float d = body + tooth + jag - std::fabs(ac);
            if (d > best) best = d;
            float side = std::fabs(fr(s*5.5f - std::fabs(ac)*2.2f) - .5f)*.17f + .012f;  // side veins leave the midrib slantwise
            vein = std::min(vein, std::min(std::fabs(ac)*(1 + s), d > 0 ? side : 9.f));
        }
        return best;
    }
};
// `t` 0..1 picks how far the leaf has turned.
inline Leaf leaf(float x, float y, int kind, float size, float t, Rng& rng) {
    Leaf f; f.x = x; f.y = y; f.kind = kind; f.R = size*.62f; f.reach = f.R*1.55f; f.id = 0;
    float a = rng()*2*kPi; f.cs = std::cos(a); f.sn = std::sin(a);
    auto lobe = [&](int i, float ang, float len, float wid) { ang += rng.in(-.09f, .09f); f.ax[i] = std::sin(ang); f.ay[i] = std::cos(ang); f.len[i] = len*rng.in(.92f, 1.06f); f.wid[i] = wid*rng.in(.9f, 1.1f); };
    if (kind == 0) { f.n = 5; lobe(0, 0, 1.62f, .40f); lobe(1, .78f, 1.32f, .33f); lobe(2, -.78f, 1.32f, .33f); lobe(3, 1.52f, .82f, .23f); lobe(4, -1.52f, .82f, .23f); }
    else if (kind == 1) { f.n = 1; lobe(0, 0, 1.70f, .30f); }
    else { f.n = 1; lobe(0, 0, 1.60f, kind == 2 ? .36f : .3f); }
    Vec3 brown = lerp(Vec3(.415f, .315f, .222f), Vec3(.590f, .475f, .345f), rng());
    Vec3 yellow = lerp(Vec3(.640f, .540f, .325f), Vec3(.590f, .535f, .345f), rng());
    f.c = t < .72f ? brown : t < .87f ? lerp(yellow, brown, rng.in(.30f, .75f)) : t < .95f ? Vec3(.470f, .335f, .240f)*rng.in(.85f, 1.15f) : lerp(yellow, Vec3(.445f, .445f, .300f), rng.in(.3f, .8f));
    if (kind == 2 || kind == 3) f.c = lerp(yellow, f.c, kind == 3 ? .30f : .35f);
    if (size > .10f) f.c = lerp(f.c, brown, .45f);           // a big bright leaf is what the eye counts repeats by
    f.rim = lerp(f.c, Vec3(.37f, .270f, .185f), .62f);
    f.curl = rng.in(.004f, .022f)*(kind == 2 ? .35f : 1.f); f.fold = rng.in(-.010f, .012f); f.lift = rng.in(.0012f, .0050f); f.spots = rng.in(0.f, 1.f);
    return f;
}
inline void leavesTile(Swatch& sw, int seed) {
    const float L = sw.Lx;
    Earth e; e.dark = Vec3(.315f, .265f, .205f); e.pale = Vec3(.500f, .435f, .350f); e.twigs = 1.6f; e.stones = .7f; earth(sw, seed, e);
    std::vector<Leaf> all; Rng rng(seed, 81);
    auto drop = [&](int n, int kind, float s0, float s1) {
        std::vector<float> r = sizes(n, s0*.5f, s1*.5f, 1.f, rng);
        std::vector<Place> at = spaced(L, n, rng); std::vector<Seat> seats;
        for (size_t i = 0; i < at.size(); ++i) at[i].r = r[(i*37 + 11) % r.size()];
        for (const Place& p : at) seats.push_back({ p.x, p.y, p.r*p.r });
        std::vector<float> t = deal(seats, L, .7f, rng);
        for (size_t i = 0; i < at.size(); ++i) all.push_back(leaf(at[i].x, at[i].y, kind, at[i].r*2, t[i], rng));
    };
    // Old crumbs first, then the big leaves of plane trees, small ones on top.
    drop(420, 2, .020f, .036f); drop(105, 0, .070f, .150f); drop(60, 1, .075f, .125f);
    drop(75, 0, .065f, .175f); drop(18, 3, .055f, .080f); drop(260, 2, .018f, .034f);
    for (size_t i = 0; i < all.size(); ++i) all[i].id = (int)i;
    const int torn = (int)(L/.016f), cr = (int)(L/.026f), fine = (int)(L/.0035f);
    lay(sw, all, [&](const Leaf& f, float dx, float dy, Texel& q) {
        if (dx*dx + dy*dy > sq(f.reach)) return;
        float u = wrapm(f.x + dx, L)/L, v = wrapm(f.y + dy, L)/L, n = noise2(u*torn, v*torn, torn, torn, seed + f.id%17), vein;
        float d = f.in(dx, dy, vein, .035f*n);
        if (d <= 0) return;
        float r2 = (dx*dx + dy*dy)/sq(f.R), cx = dx*f.cs + dy*f.sn;
        float c = noise2(u*cr, v*cr, cr, cr, seed + 20 + f.id%13), g = noise2(u*fine, v*fine, fine, fine, seed + 3);
        float bulk = f.R/.045f, rib = sst(.035f, .004f, vein);
        float h = f.lift + f.curl*r2*(.5f + .5f*c)*.45f + f.fold*std::fabs(cx)/f.R*.45f + .0017f*bulk*c*sst(0.f, .3f, d) - .0004f*rib*bulk;
        h = lerpf(std::min(h, q.h + .0011f), h, sst(0.f, .16f, d));        // the rim comes down to what it lies on
        q.h = std::max(q.h + .0003f, h);
        float dry = sst(.22f, .0f, d + .07f*n), spot = sst(.40f, .75f, n + .5f*g)*f.spots;
        Vec3 col = lerp(f.c*(1 + .14f*c + .07f*g), f.rim, saturate(.60f*dry + .60f*spot));
        col = lerp(col, col*1.0f + Vec3(.060f, .052f, .034f), rib*.7f);
        q.c = col; q.r = .72f + .10f*dry + .05f*g;
    });
    // Stalks, a few still showing.
    std::vector<Bit> b;
    for (const Leaf& f : all) if (f.kind == 0 || f.kind == 1) {
        float px = f.x + f.sn*f.R*.55f, py = f.y - f.cs*f.R*.55f, dir = std::atan2(-f.cs, f.sn);
        Path w = wander(px, py, dir, f.R*rng.in(.5f, .9f), .006f, .10f, .1f, rng);
        bits(b, w, f.id, [&](float) { return .0012f; }, [&](float) { return .004f; });
    }
    lay(sw, b, [&](const Bit& k, float dx, float dy, Texel& q) {
        float t, a, w; if (!onBit(k, dx, dy, t, a, w)) return;
        float h = .0042f + w*std::sqrt(1 - a*a); if (h <= q.h) return;
        q.h = h; q.c = all[(size_t)k.id].rim*1.35f; q.r = .75f;
    });
    for (float& h : sw.lv[0].h) h *= .75f;
    even(sw, .60f, .85f, .8f);
}

} } // namespace materials::under
