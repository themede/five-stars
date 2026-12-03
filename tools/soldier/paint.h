// paint.h - the materials. Colours are sRGB, heights are metres.
#pragma once
#include "core.h"

inline Vec3 rgb(float r, float g, float b) { return Vec3(r, g, b); }
inline float dirtAt(const Vec3& P) {          // dust climbs from the ground and sits on knees
    float n = fbm(P*14.f, 4);
    return saturate(sst(.42f,.02f,P.y + n*.16f)*.75f);
}
static const Vec3 kDust(.63f,.55f,.43f);

// A thread run: `d` distance from the line, `s` position along it.
inline void stitch(float d, float s, M& m, const Vec3& thread) {
    float w = 1 - sst(.0006f,.0011f,std::fabs(d));
    float dash = sst(.0f,.12f,fr(s/.0048f)) * (1 - sst(.62f,.74f,fr(s/.0048f)));
    m.h += w*(dash*.0007f - .0004f); m.c = lerp(m.c, thread, w*dash*.75f); m.c = m.c*(1 - .35f*w*(1-dash));
}
inline void seam(float d, M& m, float depth = .0012f) {
    float w = std::exp(-sq(d/.0011f)); m.h -= depth*w; m.c = m.c*(1 - .45f*w); m.ao *= 1 - .5f*w;
    m.h += .0006f*std::exp(-sq((std::fabs(d)-.004f)/.0024f));
}

// Own palette: dry steppe. Large soft shapes, cut by crisp twig marks and flecks.
inline Vec3 camoCol(Vec3 P, int seed) {
    Vec3 q = P + Vec3(seed*7.31f, seed*3.17f, seed*11.7f);
    Vec3 w(fbm(q*9.f,3), fbm(q*9.f+Vec3(31,7,2),3), fbm(q*9.f+Vec3(4,53,17),3));
    Vec3 p = q + w*.055f; p.y *= 1.25f;
    Vec3 sand(.725f,.625f,.465f), pale(.815f,.735f,.585f), khaki(.585f,.470f,.315f), olive(.475f,.425f,.290f), bark(.325f,.250f,.165f);
    Vec3 c = lerp(sand, pale, sst(-.10f,.22f,fbm(p*6.f,3)));
    float k = fbm(p*7.5f + Vec3(5,1,9),4);
    c = lerp(c, lerp(khaki, sand, sst(.22f,.05f,k)*.45f), sst(.075f,.10f,k));
    float o = fbm(p*8.5f + Vec3(19,23,3),4);
    c = lerp(c, lerp(olive, khaki, sst(.26f,.12f,o)*.55f), sst(.125f,.145f,o));
    Vec3 tw = p; tw.y *= 2.1f; tw.x *= .8f;
    float b = fbm(tw*19.f + Vec3(2,71,8),3) - .10f*sst(.0f,.25f,fbm(p*4.f,2)+.1f);
    float nearEdge = std::exp(-sq((k-.09f)/.09f)) + std::exp(-sq((o-.13f)/.08f));
    c = lerp(c, bark, sst(.20f,.222f,b + .08f*nearEdge)*.92f);
    float f = fbm(tw*31.f + Vec3(91,2,44),2);
    c = lerp(c, pale, sst(.235f,.26f,f)*.8f*(1-sst(.18f,.25f,b)));
    return c;
}
inline void ripstop(const S& s, M& m, float amt = 1) {
    float ga = std::fabs(fr(s.a/.0062f)-.5f), gb = std::fabs(fr(s.b/.0062f)-.5f);
    float g = std::max(1-sst(.04f,.13f,ga), 1-sst(.04f,.13f,gb));
    m.h += (g*.00012f + noise(Vec3(s.a*900,s.b*900,1))*.00005f)*amt;
    m.c = m.c*(1 + (.05f*g + .035f*noise(Vec3(s.a*1100,s.b*500,3)))*amt);
}
inline Paint camo(int seed, float foldAmp = .006f, float dirt = 1) {
    return [=](const S& s, M& m) {
        m.c = camoCol(s.P, seed); m.r = .88f; ripstop(s, m);
        float f = clampf(s.d/std::max(1e-4f,foldAmp),-1,1);
        m.c = m.c*(1 + .10f*f); m.c = lerp(m.c, Vec3(.80f,.73f,.61f), .10f*saturate(f));      // sun-faded ridges
        m.h += .00045f*noise(s.P*120.f) + .0009f*noise(s.P*55.f);                               // small crumple
        float wear = fbm(s.P*5.f,4); m.c = m.c*(1 + .10f*wear);
        float dt = dirt*dirtAt(s.P); m.c = lerp(m.c, kDust, dt*.55f); m.r = lerp(m.r,.95f,dt);
        float st = sst(.16f,.34f,fbm(s.P*11.f+Vec3(3,3,3),4)); m.c = lerp(m.c, Vec3(.36f,.29f,.21f), st*.22f*dirt);
    };
}
// Cloth panel with a doubled, top-stitched edge (pockets, flaps, patches).
inline Paint edged(Paint in, Vec3 thread, float inset = .006f) {
    return [=](const S& s, M& m) {
        in(s, m);
        float da = std::min(s.a, s.W-s.a), db = std::min(s.b, s.H-s.b), d = std::min(da,db), al = da < db ? s.b : s.a;
        if (s.W > .03f && s.H > .03f) { stitch(d-inset, al, m, thread); m.h += .0007f*sst(.003f,.0015f,std::fabs(d-inset*.5f)); }
    };
}
inline Paint nylon(Vec3 col, float tape = 1) {
    return [=](const S& s, M& m) {
        float wa = std::sin(s.a*2*kPi/.0026f), wb = std::sin(s.b*2*kPi/.0026f);
        m.c = col*(1 + .07f*wa*wb + .06f*noise(Vec3(s.a*700,s.b*700,2))); m.r = .84f; m.h = .00010f*wa*wb + .0012f*fbm(s.P*28.f,3);
        m.c = m.c*(1 + .14f*fbm(s.P*9.f,4));
        float da = std::min(s.a, s.W-s.a), db = std::min(s.b, s.H-s.b), d = std::min(da,db), al = da < db ? s.b : s.a;
        if (tape > 0 && s.W > .035f && s.H > .035f) {
            float t = 1 - sst(.0075f,.0082f,d);
            m.c = lerp(m.c, m.c*.80f, t); m.h += t*(.0007f + .00012f*std::sin(al*2*kPi/.0022f)); stitch(d-.0062f, al, m, col*1.25f);
        }
        float w = saturate(s.edge)*sst(-.15f,.35f,fbm(s.P*60.f,3)); m.c = lerp(m.c, col*1.45f + Vec3(.04f,.035f,.03f), w*.35f);
        float dt = sst(.05f,.30f,fbm(s.P*13.f+Vec3(8,8,8),4)); m.c = lerp(m.c, kDust, dt*.20f + .35f*dirtAt(s.P));
    };
}
// Webbing ladder, 25 mm on 25 mm, bar-tacked every 38 mm.
inline void molle(const S& s, M& m, const Vec3& col, float b0, float rows, float margin = .012f) {
    if (s.a < margin || s.a > s.W-margin) return;
    float y = (s.b-b0)/.046f; if (y < 0 || y > rows) return; float fy = fr(y)*.046f; if (fy > .026f) return;
    float e = sst(0,.0012f,fy)*sst(0,.0012f,.026f-fy), x = fr(s.a/.038f), bulge = 1-sq(2*x-1);
    m.h += e*(.0016f + .0016f*bulge + .00010f*std::sin(fy*2*kPi/.0017f));
    m.c = lerp(m.c, col*(1 + .05f*std::sin(fy*2*kPi/.0017f) + .05f*noise(Vec3(s.a*600,s.b*200,5))), e);
    float tack = 1-sst(.0022f,.0030f,std::min(x,1-x)*.038f); m.c = lerp(m.c, col*.62f, tack*e*.8f); m.h -= .0008f*tack*e;
    if (fy < .0035f) m.ao *= .75f;
}
inline Paint withMolle(Paint in, Vec3 col, float b0, float rows) { return [=](const S& s, M& m) { in(s,m); molle(s,m,col,b0,rows); }; }
inline Paint strap(Vec3 col) {
    return [=](const S& s, M& m) {
        float rib = std::sin(s.b*2*kPi/.0022f), edge = std::min(s.a, std::fabs(s.W*.5f-s.a));
        m.c = col*(1 + .09f*rib + .08f*noise(Vec3(s.a*900,s.b*250,7))); m.h = .00014f*rib; m.r = .80f;
        m.c = m.c*(1 + .12f*fbm(s.P*16.f,3)); (void)edge;
        m.c = lerp(m.c, col*1.5f + Vec3(.03f,.03f,.03f), .35f*s.edge*sst(-.1f,.3f,noise(s.P*90.f)));
        m.c = lerp(m.c, kDust, .30f*dirtAt(s.P) + .12f*sst(.1f,.3f,fbm(s.P*20.f,3)));
    };
}
inline void dustOn(const S& s, M& m, float k) {
    float up = saturate(s.N.y); float n = fbm(s.P*22.f,4);
    float d = k*saturate(.35f*sst(-.05f,.35f,n) + .35f*up*sst(-.2f,.3f,n) + .9f*dirtAt(s.P)); m.c = lerp(m.c, kDust, d); m.r = lerp(m.r,.92f,d*.8f);
}
inline Paint polymer(Vec3 col, float rough = .58f, float dust = .35f) {
    return [=](const S& s, M& m) {
        float n = noise(s.P*1400.f), n2 = fbm(s.P*70.f,3);
        m.c = col*(1 + .06f*n + .18f*n2); m.r = rough + .10f*n2 + .05f*n; m.h = .00006f*n;
        float w = s.edge*sst(-.08f,.32f,fbm(s.P*85.f,3)); m.c = lerp(m.c, col*2.2f + Vec3(.07f,.07f,.07f), w*.55f); m.r -= .10f*w;
        float sc = noise(Vec3(s.a*60+fbm(s.P*30.f,2)*3, s.b*900, 4)); float scm = sst(.52f,.62f,sc)*sst(.05f,.3f,fbm(s.P*18.f,2));
        m.c = lerp(m.c, col*1.9f+Vec3(.05f,.05f,.05f), scm*.5f); dustOn(s,m,dust);
    };
}
inline Paint gunmetal(Vec3 col, float rough = .40f, float wearAmt = 1) {
    return [=](const S& s, M& m) {
        float n = noise(s.P*1700.f), n2 = fbm(s.P*60.f,3);
        m.c = col*(1 + .05f*n + .16f*n2); m.m = .72f; m.r = rough + .08f*n2 + .03f*n; m.h = .00003f*n;
        float w = wearAmt*s.edge*sst(-.05f,.30f,fbm(s.P*110.f,3)); m.c = lerp(m.c, Vec3(.62f,.61f,.59f), w*.75f); m.m = lerp(m.m,1,w); m.r = lerp(m.r,.28f,w*.7f);
        float sc = noise(Vec3(s.a*40+fbm(s.P*25.f,2)*4, s.b*1100, 9)); float scm = sst(.56f,.64f,sc)*sst(.08f,.3f,fbm(s.P*16.f,2));
        m.c = lerp(m.c, Vec3(.50f,.49f,.47f), scm*.45f*wearAmt); dustOn(s,m,.12f);
    };
}
inline Paint steel(Vec3 col, float rough = .3f) { return [=](const S& s, M& m) { float n = fbm(s.P*120.f,3); m.c = col*(1+.1f*n); m.m = 1; m.r = rough+.08f*n; }; }
inline Paint rubber(Vec3 col) {
    return [=](const S& s, M& m) {
        m.c = col*(1 + .15f*fbm(s.P*50.f,3)); m.r = .86f; m.h = .00008f*noise(s.P*900.f);
        dustOn(s,m,.55f);
    };
}
inline Paint suede(Vec3 col) {
    return [=](const S& s, M& m) {
        float g = worley(s.P*420.f), n = fbm(s.P*26.f,5);
        m.c = col*(1 + .20f*n + .08f*noise(s.P*700.f)); m.c = m.c*(1 - .12f*(1-sst(0,.25f,g))); m.r = .90f;
        m.h = .00010f*sst(0,.3f,g) + .00025f*noise(s.P*160.f);
        float sc = sst(.18f,.36f,fbm(s.P*17.f+Vec3(4,9,1),4)); m.c = lerp(m.c, col*.62f, sc*.45f);
        m.c = lerp(m.c, kDust*1.05f, .45f*dirtAt(s.P)*sst(-.2f,.25f,n));
        m.c = lerp(m.c, Vec3(.30f,.24f,.17f), .55f*sst(.055f,.02f,s.P.y + .02f*n));
    };
}
inline Paint knit(Vec3 col, float pitch = .0030f) {
    return [=](const S& s, M& m) {
        float x = fr(s.a/pitch), y = fr(s.b/(pitch*.8f) + std::fabs(x-.5f)); float k = std::sin(x*2*kPi)*.5f+.5f;
        m.h = .00022f*k*(.6f+.4f*std::sin(y*2*kPi)); m.c = col*(.86f + .22f*k + .10f*noise(s.P*300.f)); m.r = .95f;
        m.c = m.c*(1 + .16f*fbm(s.P*18.f,3)); dustOn(s,m,.22f);
    };
}
// Tactical headscarf: red ground, charcoal lattice, pale cross yarns.
inline Paint scarfP(float su, float sv) {
    return [=](const S& s, M& m) {
        float x = s.u*su + .12f*noise(s.P*14.f), y = s.v*sv + .12f*noise(s.P*14.f+Vec3(9,9,9));
        Vec3 red(.500f,.190f,.145f), dark(.125f,.100f,.095f), pale(.68f,.57f,.49f);
        float fx = fr(x), fy = fr(y); m.c = red;
        float gx = (1-sst(.13f,.17f,std::fabs(fx-.5f))), gy = (1-sst(.13f,.17f,std::fabs(fy-.5f)));
        float zig = fr(x*4+y*4) < .5f ? 1.f : 0.f;
        m.c = lerp(m.c, dark, std::max(gx,gy)*(.55f+.45f*zig)); m.c = lerp(m.c, dark*.6f, gx*gy);
        float hx = 1-sst(.012f,.03f,std::fabs(fx-.06f)), hy = 1-sst(.012f,.03f,std::fabs(fy-.06f)); m.c = lerp(m.c, pale, std::max(hx,hy)*.55f);
        m.c = m.c*(1 + .12f*std::sin(s.a*2*kPi/.0024f)*std::sin(s.b*2*kPi/.0024f) + .10f*noise(s.P*260.f)); m.r = .93f;
        m.h = .00016f*std::sin(s.a*2*kPi/.0024f)*std::sin(s.b*2*kPi/.0024f) + .0010f*noise(s.P*70.f);
        float f = clampf(s.d/.006f,-1,1); m.c = m.c*(1 + .18f*f); m.c = lerp(m.c, kDust, .16f*sst(0,.35f,fbm(s.P*15.f,4)));
    };
}
inline Paint glass(Vec3 a, Vec3 b) {
    return [=](const S& s, M& m) { m.c = lerp(a,b,sst(.15f,.95f,s.v)); m.m = .92f; m.r = .07f + .04f*saturate(fbm(s.P*40.f,3)+.2f); };
}
inline Paint flat(Vec3 c, float r, float mt = 0) { return [=](const S& s, M& m) { m.c = c*(1+.08f*fbm(s.P*90.f,3)); m.r = r; m.m = mt; m.h = .00004f*noise(s.P*900.f); }; }

// ------------------------------------------------------------------- text ---
inline bool glyph(char ch, int x, int y) {
    static const struct { char c; const char* g; } F[] = {
        {'0',"01110100011001110101110011000101110"},{'1',"00100011000010000100001000010001110"},{'2',"01110100010000100110010001000011111"},
        {'3',"11111000100010000010000011000101110"},{'4',"00010001100101010010111110001000010"},{'5',"11111100001111000001000011000101110"},
        {'6',"00110010001000011110100011000101110"},{'7',"11111000010001000100010000100001000"},{'8',"01110100011000101110100011000101110"},
        {'9',"01110100011000101111000010001001100"},{'A',"01110100011000111111100011000110001"},{'B',"11110100011000111110100011000111110"},
        {'D',"11110100011000110001100011000111110"},{'E',"11111100001000011110100001000011111"},{'F',"11111100001000011110100001000010000"},
        {'G',"01110100011000010111100011000101110"},{'L',"10000100001000010000100001000011111"},{'I',"01110001000010000100001000010001110"},{'K',"10001100101010011000101001001010001"},{'M',"10001110111010110101100011000110001"},
        {'N',"10001100011100110101100111000110001"},{'O',"01110100011000110001100011000101110"},{'P',"11110100011000111110100001000010000"},
        {'R',"11110100011000111110101001001010001"},{'S',"01111100001000001110000010000111110"},{'T',"11111001000010000100001000010000100"},
        {'V',"10001100011000110001100010101000100"},{'X',"10001100010101000100010101000110001"},{'-',"00000000000000011111000000000000000"},{'.',"00000000000000000000000000110001100"} };
    if (x < 0 || x > 4 || y < 0 || y > 6) return false;
    for (auto& f : F) if (f.c == ch) return f.g[y*5+x] == '1';
    return false;
}
inline float text(const char* t, float x, float y, float size) {    // x right, y up, origin at the left baseline
    float px = size/7; int gx = (int)std::floor(x/px), gy = 6-(int)std::floor(y/px); if (gy < 0 || gy > 6 || gx < 0) return 0;
    int i = gx/6; if (i >= (int)strlen(t)) return 0; return glyph(t[i], gx%6, gy) ? 1.f : 0.f;
}
inline float textW(const char* t, float size) { return (float)strlen(t)*6*size/7 - size/7; }
