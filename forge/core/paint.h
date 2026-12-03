// paint.h - the paint library: fabrics, plastics, metals, rubber, leather, glass, wood, cast iron.
// Colours are sRGB 0..1, heights are metres, every pattern is sized in metres,
// so a paint looks the same on a buckle and on a coat.
//
// A paint is a function (S in, M out) evaluated once per texel at bake time.
// Factories here return ready paints; the small helpers (stitch, seam, molle,
// dust) are building blocks for a recipe's own paints and stay inline, because
// they run inside the bake loop.
#pragma once
#include "shape.h"

static const Vec3 kDust(.63f,.55f,.43f);
inline Vec3 rgb(float r, float g, float b) { return Vec3(r, g, b); }
inline float dirtAt(const Vec3& P) {          // dust climbs from the ground and sits on knees
    float n = fbm(P*14.f, 4);
    return saturate(sst(.42f,.02f,P.y + n*.16f)*.75f);
}
// A thread run: `d` distance from the line, `s` position along it.
inline void stitch(float d, float s, M& m, const Vec3& thread) {
    float w = 1 - sst(.0006f,.0011f,std::fabs(d));
    float dash = sst(.0f,.12f,fr(s/.0048f)) * (1 - sst(.62f,.74f,fr(s/.0048f)));
    m.h += w*(dash*.0007f - .0004f); m.c = lerp(m.c, thread, w*dash*.75f); m.c = m.c*(1 - .35f*w*(1-dash));
}
// A sewn seam: a groove with the cloth puffed up either side.
inline void seam(float d, M& m, float depth = .0012f) {
    float w = std::exp(-sq(d/.0011f)); m.h -= depth*w; m.c = m.c*(1 - .45f*w); m.ao *= 1 - .5f*w;
    m.h += .0006f*std::exp(-sq((std::fabs(d)-.004f)/.0024f));
}
inline void ripstop(const S& s, M& m, float amt = 1) {
    float ga = std::fabs(fr(s.a/.0062f)-.5f), gb = std::fabs(fr(s.b/.0062f)-.5f);
    float g = std::max(1-sst(.04f,.13f,ga), 1-sst(.04f,.13f,gb));
    m.h += (g*.00012f + noise(Vec3(s.a*900,s.b*900,1))*.00005f)*amt;
    m.c = m.c*(1 + (.05f*g + .035f*noise(Vec3(s.a*1100,s.b*500,3)))*amt);
}
// Webbing ladder, 25 mm on 25 mm, bar-tacked every 38 mm; rows start b0 up the piece.
inline void molle(const S& s, M& m, const Vec3& col, float b0, float rows, float margin = .012f) {
    if (s.a < margin || s.a > s.W-margin) return;
    float y = (s.b-b0)/.046f; if (y < 0 || y > rows) return; float fy = fr(y)*.046f; if (fy > .026f) return;
    float e = sst(0,.0012f,fy)*sst(0,.0012f,.026f-fy), x = fr(s.a/.038f), bulge = 1-sq(2*x-1);
    m.h += e*(.0016f + .0016f*bulge + .00010f*std::sin(fy*2*kPi/.0017f));
    m.c = lerp(m.c, col*(1 + .05f*std::sin(fy*2*kPi/.0017f) + .05f*noise(Vec3(s.a*600,s.b*200,5))), e);
    float tack = 1-sst(.0022f,.0030f,std::min(x,1-x)*.038f); m.c = lerp(m.c, col*.62f, tack*e*.8f); m.h -= .0008f*tack*e;
    if (fy < .0035f) m.ao *= .75f;
}
// Cloth folds: a ridged wave along `dir` with wavelength wl, its phase bent by
// noise so the ridges wander. About -0.4..0.6; scale it to millimetres.
inline float foldWave(const Vec3& P, const Vec3& dir, float wl, float seed, float warp = 1.5f) {
    float ph = dot(P,dir)*2*kPi/wl + warp*2.2f*fbm(P*8.5f + Vec3(seed,seed*.7f,-seed),3);
    float s = .5f+.5f*std::sin(ph); return std::pow(s,1.7f)-.38f;
}
// Dust on top faces and in a band from the ground up, amount k.
inline void dustOn(const S& s, M& m, float k) {
    float up = saturate(s.N.y); float n = fbm(s.P*22.f,4);
    float d = k*saturate(.35f*sst(-.05f,.35f,n) + .35f*up*sst(-.2f,.3f,n) + .9f*dirtAt(s.P)); m.c = lerp(m.c, kDust, d); m.r = lerp(m.r,.92f,d*.8f);
}

// Own camouflage palette, "dry steppe": large soft shapes cut by crisp twig marks and flecks.
Vec3 camoCol(Vec3 P, int seed);
Paint camo(int seed, float foldAmp = .006f, float dirt = 1);          // ripstop cloth in the camouflage
Paint edged(Paint in, Vec3 thread, float inset = .006f);             // doubled, top-stitched edge
Paint nylon(Vec3 col, float tape = 1);                               // pack cloth; tape > 0 binds the edges
Paint withMolle(Paint in, Vec3 col, float b0, float rows);
Paint strap(Vec3 col);                                               // webbing, ribs across the run
Paint polymer(Vec3 col, float rough = .58f, float dust = .35f);      // moulded plastic, worn edges
Paint gunmetal(Vec3 col, float rough = .40f, float wearAmt = 1);     // coated metal, bright where worn
Paint steel(Vec3 col, float rough = .3f);
Paint rubber(Vec3 col);
Paint suede(Vec3 col);
Paint knit(Vec3 col, float pitch = .0030f);
Paint scarfP(float su, float sv);                                    // red and charcoal lattice weave
Paint glass(Vec3 a, Vec3 b);
Paint flat(Vec3 c, float r, float mt = 0);
// Outdoor materials.
// Wood with its grain along `grain` (model space): growth rings of a log whose
// axis runs with the grain, fibres, pores, drying checks; weather 0 is fresh oiled
// wood, 1 a grey park bench. Boards with different seeds are cut from different logs.
Paint wood(Vec3 col, Vec3 grain, float weather = .5f, int seed = 0);
// Cast iron under enamel: sand-cast skin and orange peel, chipped to dark iron
// on edges with rust round the chips and run down by rain.
Paint castIron(Vec3 paint, float chips = 1);
Paint galvanized(float rough = .42f);                                // hot-dip zinc: spangle, dull grey
