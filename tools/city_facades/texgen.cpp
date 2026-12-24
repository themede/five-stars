// texgen.cpp - paints the PBR sets the facades wear.
//   texgen.exe <out folder> [set name]
#include "tex.h"
#include <cstring>

static Vec3 hueShift(const Vec3& c, float warm) { return Vec3(c.x * (1 + warm), c.y, c.z * (1 - warm)); }

// =============================================================================
//  Brick. Two of them: a pressed face brick with a thin tooled joint, and a
//  common brick laid in lime with a header course every sixth row.
// =============================================================================
struct BrickCfg {
    int rows = 48, cols = 16, headerEvery = 0;
    float joint = .0085f, depth = .0060f, bevel = .0045f, corner = .0035f;
    float wob = .0012f, chip = .010f, grain = .00022f, warp = .0007f, jitter = .0010f, pit = .0010f;
    float mortarRough = .0007f, erosion = .004f, wavy = 0.0f; int seed = 100;
};
struct BrickAt { float e, dx, dy; int row, col; bool header; float bx, by; };
static BrickAt brickAt(const BrickCfg& B, float M, float u, float v) {
    if (B.wavy > 0) { float q = v + B.wavy * pf(u, v, 3, 2, B.seed + 900); v = q; }
    BrickAt r; float y = v * B.rows; r.row = wrap((int)std::floor(y), B.rows);
    float fy = fr(y); r.header = B.headerEvery && (r.row % B.headerEvery == B.headerEvery - 1);
    int n = r.header ? B.cols * 2 : B.cols; float off = r.header ? .25f : (r.row & 1) ? .5f : 0.f;
    float x = u * n + off; r.col = wrap((int)std::floor(x), n); float fx = fr(x);
    float cw = M / n, ch = M / B.rows; int s = B.seed + (r.header ? 7 : 0);
    float jx = hs(r.col, r.row, s + 1) * B.jitter, jy = hs(r.col, r.row, s + 2) * B.jitter * .7f, ro = hs(r.col, r.row, s + 3) * .010f * (B.jitter / .001f);
    float dx = (fx - .5f) * cw - jx, dy = (fy - .5f) * ch - jy;
    r.dx = dx - dy * ro; r.dy = dy + dx * ro;
    r.bx = cw * .5f - B.joint * .5f + hs(r.col, r.row, s + 4) * B.jitter * .7f;
    r.by = ch * .5f - B.joint * .5f + hs(r.col, r.row, s + 5) * B.jitter * .4f;
    float rr = B.corner, qx = std::fabs(r.dx) - (r.bx - rr), qy = std::fabs(r.dy) - (r.by - rr);
    float sd = std::sqrt(sq(std::max(qx, 0.f)) + sq(std::max(qy, 0.f))) + std::min(std::max(qx, qy), 0.f) - rr;
    r.e = -sd; return r;
}
static float brickEdge(const BrickCfg& B, float u, float v, const BrickAt& a) {
    float e = a.e + B.wob * pf(u, v, 150, 3, B.seed + 20) + B.wob * .8f * pf(u, v, 52, 2, B.seed + 25);
    float bad = hf(a.col, a.row, B.seed + 30); bad = bad * bad * bad;
    float c = pf(u, v, 84, 3, B.seed + 40); e -= sst(.18f, .62f, c) * B.chip * (.25f + 1.6f * bad);
    return e;
}
static Set brick(const char* name, const BrickCfg& B, int N, float M, bool common) {
    Set S(name, N, M);
    auto top = [&](float u, float v, const BrickAt& a) { return sst(-.0006f, B.bevel, brickEdge(B, u, v, a)); };
    S.heights([&](float u, float v) {
        BrickAt a = brickAt(B, M, u, v); float k = top(u, v, a); int s = B.seed;
        // mortar: sand, a concave tooled joint on the face brick, crumbled lime on the common one
        float hm = -B.depth + B.mortarRough * pf(u, v, 256, 3, s + 50) + B.mortarRough * 1.4f * pf(u, v, 60, 2, s + 53);
        hm -= B.erosion * sst(.10f, .60f, pf(u, v, 11, 4, s + 55));
        if (!common) hm -= .0016f * sst(0.f, -.004f, a.e);          // the jointer's groove
        // brick face
        float hb = hs(a.col, a.row, s + 60) * B.jitter * .9f + a.dx * hs(a.col, a.row, s + 61) * .008f + a.dy * hs(a.col, a.row, s + 62) * .016f;
        hb += B.warp * pf(u, v, 40, 3, s + 63) + B.grain * pf(u, v, 380, 2, s + 65) + B.grain * 1.4f * pf(u, v, 150, 3, s + 68);
        if (common) {                                                // folds from a hand-thrown clot
            float fo = ridge(u, v, 34, 110, 3, s + 70); hb -= .0016f * sst(.80f, .95f, fo) * sst(.3f, .8f, hf(a.col, a.row, s + 71));
        } else {                                                     // wire drag
            hb += .00018f * pn(u, v, 90, 900, s + 72);
        }
        Cell p = worley(u, v, 210, 210, s + 80); hb -= B.pit * sst(.34f, .10f, p.d1) * (p.rnd > .80f ? 1.f : 0.f);
        // a crack here and there, across the face
        if (hf(a.col, a.row, s + 85) > (common ? .90f : .97f)) { float x = a.dx - .03f * hs(a.col, a.row, s + 86) + .006f * pf(u, v, 70, 3, s + 87); hb -= .0022f * gauss(x, .0011f); }
        return mix(hm, hb, k);
    });
    S.relief(.030f, .006f, .0030f);
    S.paint([&](float u, float v, float ao, float cav, T& q) {
        BrickAt a = brickAt(B, M, u, v); float k = top(u, v, a); int s = B.seed;
        float tone = hf(a.col, a.row, s + 100), tone2 = hf(a.col, a.row, s + 101);
        tone = .55f * tone + .45f * hf(a.col / 2, a.row / 3, s + 99);                   // laid by the hod: neighbours agree
        // ---- the brick, as a multiplier on the building's own colour
        Vec3 b(1, 1, 1); float g = 1;
        g *= 1 + .10f * pf(u, v, 60, 4, s + 110) + .07f * pf(u, v, 260, 2, s + 113);
        Cell sp = worley(u, v, 300, 300, s + 115); g *= 1 - .45f * sst(.30f, .12f, sp.d1) * (sp.rnd > .86f);        // iron spots
        g *= 1 + .30f * sst(.26f, .10f, sp.d1) * (sp.rnd < .07f);                                                   // quartz
        if (tone2 > (common ? .86f : .93f)) { float f = sst(.2f, .9f, .5f + a.dx / (2 * a.bx) * hs(a.col, a.row, s + 120) * 1.6f + .35f * pf(u, v, 30, 3, s + 121)); g *= mix(1, .50f, f); b = hueShift(b, -.10f * f); q.r -= .18f * f; }
        else if (tone2 < .10f) { g *= 1.16f; b = hueShift(b, .03f); }
        b = hueShift(b, .05f * hs(a.col, a.row, s + 130) + .04f * pf(u, v, 14, 3, s + 131));
        float rim = sst(.010f, .0f, a.e); g *= 1 + .06f * rim * (common ? .5f : 1);       // fired lighter at the arris
        g *= 1 + .30f * sst(.15f, .85f, cav);                                             // worn high spots
        g *= 1 - .30f * sst(-.10f, -.85f, cav);                                           // dirt in the pits
        Vec3 bc = b * (kNeutral * g); float ba = .30f + .70f * tone;
        // a broken corner shows the raw body: paler, matt
        float brk = sst(.0015f, .006f, a.e) * (1 - sst(.0f, .35f, brickEdge(B, u, v, a) / std::max(.0005f, a.e))); bc = lerp(bc, b * (kNeutral * 1.22f), .5f * brk);
        // lime smeared over the face by the trowel
        float sm = sst(.010f, .0f, a.e) * sst(.12f, .50f, pf(u, v, 26, 4, s + 140)) * (common ? .75f : .25f);
        Vec3 mc = common ? srgb(.600f, .575f, .530f) : srgb(.545f, .520f, .480f);
        float mg = 1 + .16f * pf(u, v, 220, 3, s + 150) + .14f * pf(u, v, 18, 4, s + 153); mg *= 1 - .38f * sst(.0f, -.9f, cav); mg *= mix(.62f, 1.f, sst(.25f, .95f, ao));
        float soot = sst(-.05f, .55f, pf(u, v, 6, 5, s + 160)); mg *= 1 - (common ? .36f : .26f) * soot;
        mc = mc * mg;
        // efflorescence creeping out of the joints
        float ef = sst(.30f, .62f, pf(u, v, 7, 5, s + 170)) * sst(.016f, .0f, a.e) * (.4f + .6f * sst(-.2f, .5f, pf(u, v, 120, 2, s + 171)));
        bc = lerp(bc, Vec3(.50f, .49f, .47f), ef * .26f);
        q.c = lerp(mc, bc, k); q.a = mix(0.f, ba, sst(.25f, .75f, k)) * (1 - sm * .8f); q.c = lerp(q.c, mc * 1.08f, sm * k);
        q.a *= 1 - .5f * ef;
        q.c = q.c * mix(.80f, 1.f, sst(.2f, 1.f, ao));
        q.r = clampf(mix(.96f, q.r + .03f, k) + .05f * pf(u, v, 90, 3, s + 180) - .05f * sst(.3f, .9f, cav), .4f, 1); q.ao = mix(1, ao, .85f);
    });
    return S;
}

// =============================================================================
//  Stone. No joints: the shader cuts the ashlar so courses meet the storeys.
// =============================================================================
static Set brownstone(int N) {
    Set S("brownstone", N, 1.6f);
    auto flake = [](float u, float v) { float n = pfbm(u + .02f * pf(u, v, 9, 3, 10), v, 4, 5, 5, 11); return n; };
    S.heights([&](float u, float v) {
        float w = .012f * pf(u, v, 3, 3, 1);
        float h = .00035f * pfbm(u, v + w, 5, 210, 3, 2) + .00022f * pf(u, v, 300, 2, 5) + .0006f * pf(u, v, 46, 3, 8) + .0011f * pf(u, v, 7, 3, 9);
        float f = flake(u, v); h -= .0022f * sst(.27f, .285f, f) + .0014f * sst(.40f, .412f, f);          // spalling, a skin at a time
        Cell p = worley(u, v, 120, 120, 20); h -= .0011f * sst(.36f, .08f, p.d1) * (p.rnd > .87f);
        h -= .0012f * gauss(pf(u, v, 5, 4, 30), .018f) * sst(.05f, .3f, pf(u, v, 3, 2, 34));              // hairlines
        return h;
    });
    S.relief(.02f, .006f, .0016f);
    S.paint([&](float u, float v, float ao, float cav, T& q) {
        float w = .012f * pf(u, v, 3, 3, 1); float f = flake(u, v), fl = sst(.27f, .29f, f);
        float g = 1 + .085f * pfbm(u, v + w, 4, 70, 4, 40) + .05f * pfbm(u, v + w, 7, 260, 2, 42) + .07f * pf(u, v, 8, 4, 44) + .06f * pf(u, v, 400, 2, 46);
        Cell m = worley(u, v, 420, 420, 48); g *= 1 + .40f * sst(.28f, .1f, m.d1) * (m.rnd > .93f) - .22f * sst(.28f, .1f, m.d1) * (m.rnd < .08f);
        g *= 1 + .20f * fl * (1 + .4f * pf(u, v, 40, 3, 50)); g *= 1 + .28f * sst(.2f, .9f, cav) - .30f * sst(-.1f, -.9f, cav);
        float crust = sst(.18f, .52f, pf(u, v, 6, 5, 52)) * (1 - fl); g *= 1 - .22f * crust;
        q.c = hueShift(Vec3(1, 1, 1), .05f * fl + .04f * pf(u, v, 10, 3, 54) - .05f * crust) * (kNeutral * g * mix(.82f, 1.f, sst(.2f, 1.f, ao)));
        q.a = .65f + .35f * saturate(.5f + .6f * pf(u, v, 5, 3, 56)); q.r = .90f + .05f * pf(u, v, 120, 2, 58) - .08f * crust; q.ao = ao;
    });
    return S;
}
static Set limestone(int N) {
    Set S("limestone", N, 1.6f);
    S.heights([&](float u, float v) {
        float h = .00022f * pf(u, v, 330, 2, 201) + .00045f * pf(u, v, 60, 3, 203) + .0008f * pf(u, v, 6, 3, 205);
        h += .00016f * std::sin((u + .006f * pf(u, v, 8, 2, 206)) * 6.2831853f * 260) * sst(-.2f, .4f, pf(u, v, 5, 2, 207));       // the drag
        Cell p = worley(u, v, 150, 150, 210); h -= .0010f * sst(.34f, .05f, p.d1) * (p.rnd > .90f);
        Cell f = worley(u, v, 64, 64, 214); h += .0007f * sst(.22f, .12f, std::fabs(f.d1 - .16f)) * (f.rnd > .955f);              // a shell
        h -= .004f * sst(.46f, .60f, pf(u, v, 13, 4, 216));                                                                       // knocks
        return h;
    });
    S.relief(.02f, .006f, .0014f);
    S.paint([&](float u, float v, float ao, float cav, T& q) {
        float g = 1 + .055f * pf(u, v, 5, 4, 220) + .045f * pf(u, v, 60, 3, 222) + .05f * pf(u, v, 420, 2, 224);
        g *= 1 + .16f * sst(.2f, .9f, cav) - .34f * sst(-.05f, -.9f, cav);
        float cr = sst(.12f, .55f, pf(u, v, 5, 5, 226)); g *= 1 - .20f * cr;
        float ye = sst(.1f, .5f, pf(u, v, 4, 4, 230));
        q.c = Vec3(1 + .03f * ye, 1, 1 - .07f * ye) * (kNeutral * g * mix(.80f, 1.f, sst(.2f, 1.f, ao)));
        q.a = .6f + .4f * saturate(.5f + .7f * pf(u, v, 4, 3, 232)); q.r = .84f + .06f * pf(u, v, 90, 3, 234) + .05f * cr; q.ao = ao;
    });
    return S;
}
static Set granite(int N) {          // bluestone and granite: steps, kerbs, water tables
    Set S("granite", N, 1.6f);
    S.heights([&](float u, float v) {
        float h = .00045f * pf(u, v, 240, 3, 301) + .0007f * pf(u, v, 50, 3, 303) + .0006f * pf(u, v, 8, 3, 305);
        Cell p = worley(u, v, 170, 170, 310); h -= .0008f * sst(.40f, .10f, p.d1) * (p.rnd > .6f); h -= .0025f * sst(.46f, .62f, pf(u, v, 16, 4, 312)); return h;
    });
    S.relief(.02f, .006f, .0018f);
    S.paint([&](float u, float v, float ao, float cav, T& q) {
        Cell m = worley(u, v, 330, 330, 320); float g = 1 + .30f * (m.rnd - .5f) * sst(.02f, .18f, m.d2 - m.d1);
        Cell k = worley(u, v, 200, 200, 324); g *= 1 - .42f * sst(.45f, .30f, k.d1) * (k.rnd > .78f) + .35f * sst(.4f, .25f, k.d1) * (k.rnd < .12f);
        g *= 1 + .10f * pf(u, v, 6, 4, 328); g *= 1 + .18f * sst(.2f, .9f, cav) - .35f * sst(-.1f, -.9f, cav);
        float st = sst(.1f, .5f, pf(u, v, 5, 5, 330)); g *= 1 - .18f * st;
        q.c = Vec3(1, 1, 1) * (kNeutral * g * mix(.8f, 1.f, ao)); q.a = .7f + .3f * m.rnd2; q.r = .80f + .08f * pf(u, v, 60, 3, 332) - .10f * sst(.3f, .9f, cav); q.ao = ao;
    });
    return S;
}

// =============================================================================
//  Plaster: floated stucco, hairline crazing, patches, a paint skin that lifts.
// =============================================================================
static Set plaster(int N) {
    Set S("plaster", N, 3.2f);
    auto crack = [](float u, float v) {
        float a = u + .020f * pf(u, v, 7, 4, 401), b = v + .020f * pf(u, v, 7, 4, 405);
        Cell c = worley(a, b, 5, 4, 410, .95f), d = worley(a + .006f * pf(u, v, 40, 2, 411), b, 17, 15, 414, .95f);
        float e = (c.d2 - c.d1) * .5f * .62f, f = (d.d2 - d.d1) * .5f * .20f;        // metres, roughly
        float k1 = gauss(e, .0015f) * sst(-.02f, .30f, pf(u, v, 4, 3, 418)), k2 = gauss(f, .0008f) * sst(.14f, .40f, pf(u, v, 5, 3, 420));
        return std::max(k1, .55f * k2);
    };
    auto lift = [](float u, float v) { return pfbm(u, v, 6, 6, 6, 430); };
    S.heights([&](float u, float v) {
        float tr = 0; for (int i = 0; i < 3; ++i) {           // float sweeps: arcs of a hand
            Cell c = worley(u, v, 9, 9, 440 + i * 5, 1.f); float an = c.rnd * 6.28f; tr += pnoise((u * std::cos(an) + v * std::sin(an)) * 120 + c.rnd2 * 40, c.rnd * 60, 4096, 4096, 445 + i) * sst(.0f, .25f, c.d2 - c.d1);
        }
        float h = .00040f * tr + .00030f * pf(u, v, 420, 2, 450) + .0007f * pf(u, v, 90, 3, 452) + .0026f * pf(u, v, 5, 3, 455);
        h -= .0030f * crack(u, v);
        float l = lift(u, v); h -= .0012f * sst(.335f, .345f, l); h += .0006f * gauss(l - .325f, .012f);              // paint skin, curling at its edge
        Cell p = worley(u, v, 160, 160, 460); h -= .0016f * sst(.30f, .05f, p.d1) * (p.rnd > .955f);
        return h;
    });
    S.relief(.03f, .008f, .0020f);
    S.paint([&](float u, float v, float ao, float cav, T& q) {
        float l = lift(u, v), bare = sst(.335f, .345f, l), ck = crack(u, v);
        float g = 1 + .045f * pf(u, v, 5, 4, 470) + .035f * pf(u, v, 40, 3, 472) + .03f * pf(u, v, 420, 2, 474);
        g *= 1 + .12f * sst(.2f, .9f, cav) - .26f * sst(-.1f, -.9f, cav); g *= 1 - .45f * ck;
        float gr = sst(.05f, .55f, pf(u, v, 4, 6, 476)); g *= 1 - .12f * gr;
        Vec3 paint = Vec3(1 + .01f * gr, 1, 1 - .05f * gr) * (kNeutral * g), raw = srgb(.60f, .575f, .53f) * (1 + .14f * pf(u, v, 60, 4, 480) - .25f * sst(-.1f, -.9f, cav));
        q.c = lerp(paint, raw, bare) * mix(.8f, 1.f, sst(.2f, 1.f, ao)); q.a = (1 - bare) * (.75f + .25f * saturate(.5f + pf(u, v, 4, 3, 482))); q.r = mix(.84f, .95f, bare) + .05f * pf(u, v, 70, 3, 484); q.ao = ao;
    });
    return S;
}
static Set cement(int N) {
    Set S("cement", N, 2.0f);
    S.heights([&](float u, float v) {
        float h = .0005f * pf(u, v, 300, 3, 501) + .0012f * pf(u, v, 30, 4, 503) + .002f * pf(u, v, 5, 3, 505); Cell p = worley(u, v, 110, 110, 510); h -= .0024f * sst(.32f, .05f, p.d1) * (p.rnd > .88f);
        float a = u + .02f * pf(u, v, 6, 4, 512), b = v + .02f * pf(u, v, 6, 4, 514); Cell c = worley(a, b, 3, 3, 516); h -= .004f * gauss((c.d2 - c.d1) * .33f, .0018f) * sst(-.1f, .2f, pf(u, v, 3, 2, 518)); return h;
    });
    S.relief(.03f, .008f, .0025f);
    S.paint([&](float u, float v, float ao, float cav, T& q) {
        float g = 1 + .09f * pf(u, v, 6, 5, 520) + .07f * pf(u, v, 60, 3, 522) + .08f * pf(u, v, 380, 2, 524); g *= 1 + .18f * sst(.2f, .9f, cav) - .38f * sst(-.1f, -.9f, cav); g *= 1 - .20f * sst(.05f, .5f, pf(u, v, 4, 5, 526));
        q.c = Vec3(1, 1, 1) * (kNeutral * g * mix(.78f, 1.f, ao)); q.a = 1; q.r = .92f + .05f * pf(u, v, 80, 2, 528); q.ao = ao;
    });
    return S;
}

// =============================================================================
//  Joinery. Grain runs along u. Paint cracks along the grain, then lets go.
// =============================================================================
static float grain(float u, float v, int seed) {
    float w = .010f * pfbm(u, v, 2, 6, 3, seed) + .003f * pfbm(u, v, 5, 24, 2, seed + 5);
    return pfbm(u, v + w, 3, 64, 4, seed + 9);
}
static Set woodPaint(int N) {
    Set S("wood_paint", N, 1.2f);
    auto chip = [](float u, float v) { return pfbm(u, v, 7, 26, 5, 600) + .30f * pfbm(u, v, 30, 160, 2, 606); };
    auto split = [](float u, float v) { float w = .006f * pfbm(u, v, 4, 12, 3, 610); float n = pfbm(u, v + w, 3, 70, 3, 612); return gauss(n, .05f) * sst(.02f, .28f, pfbm(u, v, 5, 10, 3, 615)); };
    S.heights([&](float u, float v) {
        float g = grain(u, v, 620); float c = chip(u, v), off = sst(.34f, .36f, c);
        float brush = .00008f * pfbm(u, v, 8, 420, 2, 625);
        float paint = .00012f * g + brush + .0002f * pf(u, v, 40, 2, 628) - .0007f * split(u, v), raw = -.00055f + .00030f * g + .00018f * pfbm(u, v, 6, 380, 2, 630);
        return mix(paint, raw, off) + .00025f * gauss(c - .33f, .016f);
    });
    S.relief(.010f, .004f, .0006f);
    S.paint([&](float u, float v, float ao, float cav, T& q) {
        float g = grain(u, v, 620), off = sst(.34f, .36f, chip(u, v)), sp = split(u, v);
        float k = 1 + .03f * pf(u, v, 5, 4, 640) + .03f * g + .02f * pf(u, v, 300, 2, 642); k *= 1 - .42f * sp; k *= 1 + .08f * sst(.2f, .9f, cav) - .20f * sst(-.1f, -.9f, cav);
        Vec3 raw = srgb(.50f, .46f, .41f) * (1 + .40f * g + .12f * pfbm(u, v, 5, 300, 2, 645));
        q.c = lerp(Vec3(1, 1, 1) * (kNeutral * k), raw, off) * mix(.85f, 1.f, ao); q.a = (1 - off) * (1 - .6f * sp); q.r = mix(.48f, .88f, off) + .08f * pf(u, v, 26, 3, 648) + .2f * sp; q.ao = ao;
    });
    return S;
}
static Set woodVarnish(int N) {
    Set S("wood_varnish", N, 1.2f);
    S.heights([&](float u, float v) { return .00016f * grain(u, v, 660) + .00022f * -sst(.45f, .75f, pfbm(u, v, 12, 520, 2, 664)); });
    S.relief(.008f, .004f, .0004f);
    S.paint([&](float u, float v, float ao, float cav, T& q) {
        float g = grain(u, v, 660), pore = sst(.42f, .72f, pfbm(u, v, 12, 520, 2, 664)), worn = sst(.22f, .55f, pfbm(u, v, 4, 9, 5, 668));
        float k = 1 + .32f * g + .05f * pf(u, v, 4, 3, 670); k *= 1 - .45f * pore; q.c = hueShift(Vec3(1, 1, 1), .07f * g) * (kNeutral * k); q.c = lerp(q.c, srgb(.46f, .40f, .33f) * (1 + .3f * g), .45f * worn);
        q.a = 1 - .55f * worn; q.r = mix(.34f, .72f, worn) + .15f * pore + .05f * pf(u, v, 40, 3, 672); q.ao = mix(1, ao, .6f);
    });
    return S;
}

// =============================================================================
//  Metal. Iron is what a fire escape is made of: five coats of black and rust
//  blowing them off from underneath. Sheet is enamelled, dented, streaked.
// =============================================================================
static Set iron(int N) {
    Set S("iron", N, .8f);
    auto rust = [](float u, float v) { return pf(u, v, 9, 6, 700) + .25f * pf(u, v, 60, 3, 706); };
    S.heights([&](float u, float v) {
        float r = rust(u, v), k = sst(.20f, .26f, r); float paint = .00012f * pf(u, v, 60, 3, 710) + .00025f * pf(u, v, 12, 2, 712) + .0006f * gauss(r - .17f, .05f);
        float ru = -.0003f + .0006f * pf(u, v, 120, 4, 714) + .0005f * pf(u, v, 40, 3, 716); return mix(paint, ru, k);
    });
    S.relief(.010f, .004f, .0009f);
    S.paint([&](float u, float v, float ao, float cav, T& q) {
        float r = rust(u, v), k = sst(.20f, .26f, r), halo = sst(.02f, .20f, r) * (1 - k);
        Vec3 paint = Vec3(1, 1, 1) * (kNeutral * (1 + .10f * pf(u, v, 30, 3, 720) + .10f * sst(.2f, .9f, cav)));
        float n = .5f + .5f * pf(u, v, 36, 4, 724); Vec3 ru = lerp(srgb(.235f, .120f, .075f), srgb(.50f, .275f, .135f), saturate(n * 1.2f - .1f)) * (1 + .25f * pf(u, v, 200, 2, 727));
        q.c = lerp(paint, ru, k); q.c = lerp(q.c, srgb(.36f, .22f, .13f), .30f * halo) * mix(.78f, 1.f, ao); q.a = (1 - k) * (1 - .30f * halo); q.m = 0; q.r = mix(.46f + .10f * pf(u, v, 40, 3, 730), .92f, k); q.ao = ao;
    });
    return S;
}
static Set sheet(int N) {
    Set S("metal", N, 1.0f);
    auto chip = [](float u, float v) { return pf(u, v, 16, 5, 760) + .2f * pf(u, v, 110, 2, 766); };
    S.heights([&](float u, float v) { float c = chip(u, v); return .0005f * pf(u, v, 6, 2, 768) + .00006f * pf(u, v, 260, 2, 770) - .00025f * sst(.36f, .38f, c); });
    S.relief(.010f, .004f, .0004f);
    S.paint([&](float u, float v, float, float, T& q) {
        float c = chip(u, v), k = sst(.36f, .38f, c), sc = sst(.70f, .85f, std::fabs(pfbm(u + .04f * pf(u, v, 3, 2, 772), v, 5, 260, 1, 774))) * sst(.1f, .4f, pf(u, v, 8, 3, 776));
        float g = 1 + .04f * pf(u, v, 5, 4, 780) + .02f * pf(u, v, 200, 2, 782); Vec3 ru = srgb(.40f, .25f, .16f) * (1 + .4f * pf(u, v, 60, 3, 784));
        q.c = lerp(Vec3(1, 1, 1) * (kNeutral * g), ru, k); q.c = lerp(q.c, Vec3(.40f, .40f, .40f), .5f * sc * (1 - k)); q.a = (1 - k) * (1 - .6f * sc); q.m = .7f * sc * (1 - k); q.r = mix(.42f + .07f * pf(u, v, 14, 3, 786), .88f, k); q.ao = 1;
    });
    return S;
}

// =============================================================================
//  Roof felt, canvas.
// =============================================================================
static Set roof(int N) {
    Set S("roof_felt", N, 3.0f);
    auto seam = [](float u, float v) { float y = v * 3 + .012f * pf(u, v, 5, 3, 800); float f = fr(y); return std::min(f, 1 - f); };
    S.heights([&](float u, float v) {
        float s = seam(u, v); float h = .0011f * pf(u, v, 500, 2, 802) + .0030f * pf(u, v, 9, 4, 804); h += .0035f * sst(.055f, .045f, fr(v * 3 + .012f * pf(u, v, 5, 3, 800))); h += .0040f * sst(.03f, .0f, s) * (.4f + .6f * pf(u, v, 24, 3, 806));
        float bl = pf(u, v, 7, 3, 810); h += .010f * sst(.42f, .70f, bl); return h;
    });
    S.relief(.04f, .012f, .0030f);
    S.paint([&](float u, float v, float ao, float cav, T& q) {
        float s = seam(u, v); Cell c = worley(u, v, 500, 500, 820); float g = 1 + .50f * (c.rnd - .5f) + .18f * pf(u, v, 6, 5, 822); float tar = sst(.05f, .02f, s + .02f * pf(u, v, 30, 3, 824));
        float pond = sst(.15f, .45f, pf(u, v, 4, 4, 826)); g *= 1 - .25f * pond; q.c = lerp(Vec3(1, 1, 1) * (kNeutral * g), Vec3(.030f, .029f, .028f), tar) * mix(.8f, 1.f, ao);
        q.c = lerp(q.c, srgb(.50f, .47f, .42f), .20f * sst(.1f, .6f, cav) + .18f * pond); q.a = 1 - tar; q.r = mix(.95f, .55f, tar); q.ao = ao;
    });
    return S;
}
static Set canvas(int N) {
    Set S("canvas", N, .6f);
    S.heights([&](float u, float v) { float a = std::sin(u * 6.2831853f * 128), b = std::sin(v * 6.2831853f * 128); return .00010f * a * b + .0007f * pf(u, v, 5, 3, 840); });
    S.relief(.006f, .004f, .0004f);
    S.paint([&](float u, float v, float ao, float cav, T& q) {
        float a = std::sin(u * 6.2831853f * 128), b = std::sin(v * 6.2831853f * 128); float g = 1 + .06f * a * b + .07f * pf(u, v, 4, 4, 845) + .04f * pf(u, v, 120, 2, 847); g *= 1 - .20f * sst(.1f, .5f, pf(u, v, 3, 5, 849)) + .05f * cav;
        q.c = Vec3(1, 1, 1) * (kNeutral * g); q.a = .9f + .1f * pf(u, v, 6, 3, 851); q.r = .88f; q.ao = ao;
    });
    return S;
}

// =============================================================================
//  Single textures: grunge (four tiling masks), rooms, signs.
// =============================================================================
static void rawOut(const std::string& path, int w, int h, int ch, const std::vector<uint8_t>& p) { pngOut(path, w, h, ch, p); }
static void grunge(const std::string& root) {
    const int N = 1024; std::vector<uint8_t> p((size_t)N * N * 4);
    par(N, [&](int y) { for (int x = 0; x < N; ++x) {
        float u = (x + .5f) / N, v = (y + .5f) / N; uint8_t* o = &p[((size_t)y * N + x) * 4];
        float blot = .5f + .75f * pf(u + .03f * pf(u, v, 4, 3, 1), v + .03f * pf(u, v, 4, 3, 5), 3, 7, 10);
        // runs: thin, long, wandering a little, each with its own beginning
        float run = 0; for (int i = 0; i < 3; ++i) { int f = 34 << i; float w = u + .0035f * pfbm(u, v, 6, 5, 3, 20 + i); float n = pfbm(w, v, f, 1 + i, 2, 30 + i * 7); run = std::max(run, sst(.10f, .62f, n) * (1 - .22f * i)); }
        float fine = .5f + .8f * pf(u, v, 24, 6, 50);
        Cell c = worley(u, v, 40, 40, 60), d = worley(u, v, 110, 110, 64); float spl = std::max(sst(.34f, .12f, c.d1) * (c.rnd > .72f), .7f * sst(.36f, .14f, d.d1) * (d.rnd > .70f));
        o[0] = u8(saturate(blot)); o[1] = u8(saturate(run)); o[2] = u8(saturate(fine)); o[3] = u8(spl);
    } });
    CreateDirectoryA((root + "\\_shared").c_str(), nullptr); rawOut(root + "\\_shared\\grunge.png", N, N, 4, p); printf("grunge\n");
}

// Rooms seen through a window: eight back walls, 256 x 256 each, 4 x 2. Painted
// soft on purpose - glass, dirt and a curtain are always between you and them.
struct Canvas {
    int w, h; std::vector<Vec3> c;
    Canvas(int W, int H) : w(W), h(H), c((size_t)W * H) {}
    void rect(float x0, float y0, float x1, float y1, Vec3 k, float soft = .006f, float a = 1) {
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
            float u = (x + .5f) / w, v = (y + .5f) / h; float m = sst(-soft, soft, u - x0) * sst(-soft, soft, x1 - u) * sst(-soft, soft, v - y0) * sst(-soft, soft, y1 - v);
            Vec3& q = c[(size_t)y * w + x]; q = lerp(q, k, m * a);
        }
    }
    void disc(float cx, float cy, float rx, float ry, Vec3 k, float soft = .06f, float a = 1) {
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) { float u = (x + .5f) / w, v = (y + .5f) / h; float d = std::sqrt(sq((u - cx) / rx) + sq((v - cy) / ry)); float m = sst(1 + soft, 1 - soft, d); Vec3& q = c[(size_t)y * w + x]; q = lerp(q, k, m * a); }
    }
    void glow(float cx, float cy, float r, Vec3 k) { for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) { float u = (x + .5f) / w, v = (y + .5f) / h; float d2 = sq(u - cx) + sq(v - cy); Vec3& q = c[(size_t)y * w + x]; float m = r * r / (r * r + d2); q = Vec3(q.x * (1 + k.x * m), q.y * (1 + k.y * m), q.z * (1 + k.z * m)); } }
};
static Vec3 rc(int i, int s) { return Vec3(hf(i, s, 1), hf(i, s, 2), hf(i, s, 3)); }
static void shelf(Canvas& C, float x0, float y0, float x1, float y1, int rows, int seed, Vec3 wood) {
    C.rect(x0, y0, x1, y1, wood * .55f); float rh = (y1 - y0) / rows;
    for (int r = 0; r < rows; ++r) { float by = y0 + rh * (r + 1) - .008f, x = x0 + .012f; int k = 0;
        while (x < x1 - .02f) { float bw = .010f + .016f * hf(r, k, seed), bh = rh * (.45f + .40f * hf(r, k, seed + 1)); if (hf(r, k, seed + 2) > .12f) { Vec3 b = lerp(Vec3(.22f, .16f, .12f), rc(r * 37 + k, seed + 4) * .7f, .65f); C.rect(x, by - bh, x + bw, by, b, .003f); } else x += .03f * hf(r, k, seed + 3); x += bw + .002f; ++k; }
        C.rect(x0, by, x1, by + .012f, wood, .003f); }
}
static void rooms(const std::string& root) {
    const int R = 256; Canvas A(R * 4, R * 2); std::vector<uint8_t> out((size_t)A.w * A.h * 3);
    Vec3 wall[8] = { srgb(.82f,.76f,.66f), srgb(.70f,.74f,.70f), srgb(.86f,.84f,.80f), srgb(.60f,.48f,.42f), srgb(.76f,.70f,.74f), srgb(.80f,.78f,.60f), srgb(.55f,.60f,.66f), srgb(.88f,.82f,.74f) };
    for (int i = 0; i < 8; ++i) {
        Canvas C(R, R); for (Vec3& q : C.c) q = wall[i];
        Vec3 wood = srgb(.42f + .12f * hf(i, 1, 9), .28f, .18f), white = srgb(.90f, .88f, .84f);
        C.rect(0, .93f, 1, 1.02f, white * .8f);                                  // skirting
        C.rect(-.1f, -.1f, 1.1f, .04f, white * .95f);                            // cornice
        switch (i) {
        case 0: shelf(C, .06f, .16f, .42f, .93f, 5, 11, wood); C.rect(.52f, .22f, .86f, .50f, wood * .5f); C.rect(.545f, .245f, .835f, .475f, srgb(.35f,.45f,.50f)); C.rect(.50f, .68f, .96f, .93f, srgb(.45f,.22f,.20f), .02f); C.rect(.50f, .60f, .96f, .74f, srgb(.50f,.26f,.23f), .03f); break;
        case 1: C.rect(.08f, .10f, .92f, .40f, white * .85f); for (int k = 0; k < 4; ++k) { C.rect(.10f + .205f * k, .12f, .285f + .205f * k, .385f, white * .95f, .003f); } C.rect(.06f, .62f, .94f, .93f, white * .75f); C.rect(.05f, .60f, .95f, .635f, srgb(.25f,.25f,.26f)); C.rect(.06f, .42f, .94f, .60f, srgb(.72f,.78f,.76f)); C.rect(.40f, .50f, .46f, .60f, srgb(.75f,.2f,.15f)); C.rect(.60f, .47f, .70f, .60f, srgb(.5f,.5f,.5f)); break;
        case 2: C.rect(.60f, .20f, .90f, .95f, white * .80f); C.rect(.63f, .24f, .87f, .52f, white * .70f); C.rect(.63f, .58f, .87f, .88f, white * .70f); C.disc(.65f, .60f, .012f, .012f, srgb(.6f,.5f,.2f)); C.rect(.10f, .28f, .26f, .50f, srgb(.15f,.14f,.13f)); C.rect(.115f, .295f, .245f, .485f, srgb(.80f,.75f,.66f)); C.rect(.30f, .32f, .44f, .46f, srgb(.2f,.15f,.1f)); C.rect(.31f, .33f, .43f, .45f, srgb(.4f,.5f,.35f)); break;
        case 3: C.rect(.18f, .55f, .82f, .95f, wood * .7f); C.rect(.20f, .48f, .80f, .56f, wood); C.disc(.50f, .30f, .13f, .13f, srgb(.75f,.65f,.35f)); C.disc(.50f, .30f, .11f, .11f, srgb(.62f,.66f,.70f)); C.rect(.28f, .60f, .72f, .93f, srgb(.06f,.05f,.05f), .02f); break;                 // fireplace
        case 4: C.rect(.05f, .60f, .95f, .78f, srgb(.85f,.83f,.80f), .03f); C.rect(.03f, .44f, .97f, .62f, wood * .8f, .02f); C.rect(.12f, .55f, .42f, .64f, white, .02f); C.rect(.55f, .55f, .85f, .64f, white, .02f); C.rect(.03f, .72f, .97f, .95f, srgb(.40f,.45f,.58f), .02f); break;                       // bed
        case 5: for (int k = 0; k < 3; ++k) { float x = .08f + .30f * k; C.rect(x, .18f + .05f * hf(k, 2, 5), x + .22f, .46f, srgb(.12f,.11f,.10f)); C.rect(x + .015f, .20f + .05f * hf(k, 2, 5), x + .205f, .445f, rc(k, 77) * .6f + Vec3(.1f, .1f, .1f)); } C.rect(.10f, .72f, .90f, .78f, wood); C.rect(.14f, .78f, .18f, .95f, wood * .7f); C.rect(.82f, .78f, .86f, .95f, wood * .7f); C.rect(.40f, .58f, .58f, .72f, srgb(.08f,.08f,.09f)); break;   // desk
        case 6: shelf(C, .04f, .10f, .96f, .95f, 6, 41, wood * .8f); break;
        default: C.rect(.30f, .15f, .70f, .95f, srgb(.30f,.25f,.2f), .01f); C.rect(.33f, .18f, .67f, .95f, wall[i] * .45f, .01f); C.rect(.38f, .40f, .62f, .95f, wall[i] * .30f, .02f); C.disc(.14f, .72f, .10f, .14f, srgb(.16f,.28f,.14f), .3f); C.disc(.12f, .62f, .07f, .12f, srgb(.18f,.32f,.15f), .3f); C.rect(.10f, .84f, .18f, .95f, srgb(.55f,.30f,.20f)); break;
        }
        if (i != 1 && i != 6) { float lx = i == 0 ? .46f : i == 2 ? .50f : .92f - .84f * hf(i, 3, 8); C.rect(lx - .006f, .48f, lx + .006f, .92f, srgb(.15f,.13f,.12f)); C.disc(lx, .44f, .055f, .05f, srgb(.98f,.92f,.75f), .15f); C.glow(lx, .44f, .12f, Vec3(1.1f, .9f, .55f)); }
        for (int y = 0; y < R; ++y) for (int x = 0; x < R; ++x) { float v = (y + .5f) / R, u = (x + .5f) / R; float ao = sst(0, .10f, u) * .35f + .65f; ao *= sst(0, .10f, 1 - u) * .35f + .65f; ao *= .55f + .45f * sst(1.02f, .85f, v); Vec3 q = C.c[(size_t)y * R + x] * (ao * (1 + .06f * pf(u, v, 8, 4, 900 + i))); A.c[(size_t)((i / 4) * R + y) * A.w + (i % 4) * R + x] = q; }
    }
    for (size_t i = 0; i < A.c.size(); ++i) { out[i * 3] = u8(toSrgb(A.c[i].x)); out[i * 3 + 1] = u8(toSrgb(A.c[i].y)); out[i * 3 + 2] = u8(toSrgb(A.c[i].z)); }
    CreateDirectoryA((root + "\\_shared").c_str(), nullptr); rawOut(root + "\\_shared\\rooms.png", A.w, A.h, 3, out); printf("rooms\n");
}

// Signs: sixteen boards, 1024 x 128 each, stacked in two columns. RGB is the
// painted board, alpha is 1 where the sign is lettering (it lights at night).
static void signs(const std::string& root) {
    const int W = 2048, H = 1024, BW = 1024, BH = 128;
    struct Def { const wchar_t* text; const wchar_t* font; int weight; bool ital; Vec3 bg, fg, line; int px; };
    const Def D[16] = {
        { L"CORNER BOOKS",        L"Georgia",        700, false, srgb(.10f,.17f,.14f), srgb(.86f,.74f,.45f), srgb(.80f,.68f,.38f), 84 },
        { L"Caffè Lume",          L"Georgia",        400, true,  srgb(.34f,.09f,.08f), srgb(.94f,.88f,.74f), srgb(.85f,.70f,.40f), 92 },
        { L"HARDWARE & KEYS",     L"Arial",          900, false, srgb(.80f,.62f,.12f), srgb(.08f,.08f,.09f), srgb(.08f,.08f,.09f), 80 },
        { L"VILLAGE CLEANERS",    L"Arial",          700, false, srgb(.82f,.84f,.84f), srgb(.10f,.22f,.46f), srgb(.10f,.22f,.46f), 78 },
        { L"Wine & Spirits",      L"Georgia",        700, true,  srgb(.13f,.06f,.09f), srgb(.83f,.72f,.52f), srgb(.62f,.50f,.30f), 88 },
        { L"RECORDS",             L"Arial",          900, false, srgb(.07f,.07f,.08f), srgb(.88f,.30f,.16f), srgb(.88f,.82f,.70f), 98 },
        { L"NOODLE ROOM",         L"Arial",          700, false, srgb(.70f,.16f,.10f), srgb(.95f,.90f,.78f), srgb(.95f,.80f,.30f), 88 },
        { L"Flowers by Ada",      L"Georgia",        400, true,  srgb(.78f,.82f,.72f), srgb(.18f,.30f,.18f), srgb(.30f,.42f,.28f), 86 },
        { L"SHOE REPAIR",         L"Arial",          900, false, srgb(.12f,.20f,.36f), srgb(.92f,.90f,.84f), srgb(.80f,.64f,.24f), 92 },
        { L"BAKERY",              L"Georgia",        700, false, srgb(.88f,.82f,.68f), srgb(.38f,.18f,.10f), srgb(.52f,.28f,.16f), 100 },
        { L"PHARMACY",            L"Arial",          700, false, srgb(.88f,.90f,.88f), srgb(.08f,.40f,.24f), srgb(.08f,.40f,.24f), 96 },
        { L"GUITARS · REPAIRS",   L"Georgia",        700, false, srgb(.22f,.13f,.08f), srgb(.90f,.76f,.46f), srgb(.70f,.54f,.28f), 82 },
        { L"LAUNDROMAT 24",       L"Arial",          900, false, srgb(.16f,.46f,.54f), srgb(.95f,.95f,.92f), srgb(.95f,.95f,.92f), 86 },
        { L"TAILOR",              L"Georgia",        700, false, srgb(.08f,.08f,.10f), srgb(.82f,.80f,.74f), srgb(.50f,.48f,.42f), 104 },
        { L"Green Door Tavern",   L"Georgia",        700, true,  srgb(.07f,.16f,.10f), srgb(.88f,.78f,.52f), srgb(.60f,.50f,.26f), 86 },
        { L"FRAMES & PRINTS",     L"Arial",          700, false, srgb(.46f,.44f,.40f), srgb(.96f,.94f,.90f), srgb(.16f,.15f,.14f), 82 },
    };
    BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof(bi.bmiHeader); bi.bmiHeader.biWidth = BW; bi.bmiHeader.biHeight = -BH; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
    std::vector<uint8_t> out((size_t)W * H * 4, 255);
    for (int i = 0; i < 16; ++i) {
        const Def& d = D[i]; void* bits = nullptr; HDC dc = CreateCompatibleDC(nullptr); HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0); HGDIOBJ ob = SelectObject(dc, bm); memset(bits, 0, (size_t)BW * BH * 4);
        HFONT f = CreateFontW(-d.px, 0, 0, 0, d.weight, d.ital, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, d.font); HGDIOBJ of = SelectObject(dc, f);
        SetBkMode(dc, TRANSPARENT); SetTextColor(dc, RGB(255, 255, 255)); SetTextCharacterExtra(dc, d.ital ? 1 : 5); RECT r = { 0, 0, BW, BH - 4 }; DrawTextW(dc, d.text, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE); GdiFlush();
        const uint8_t* s = (const uint8_t*)bits; int ox = (i / 8) * BW, oy = (i % 8) * BH;
        for (int y = 0; y < BH; ++y) for (int x = 0; x < BW; ++x) {
            float u = (x + .5f) / BW, v = (y + .5f) / BH, t = s[((size_t)y * BW + x) * 4] / 255.f; float e = std::min(std::min((float)x, (float)(BW - 1 - x)), std::min((float)y, (float)(BH - 1 - y)));
            float ln = sst(6, 8, e) * sst(13, 11, e); Vec3 c = d.bg * (1 + .05f * pf(u, v, 8, 4, 950 + i) + .05f * pfbm(u, v, 6, 60, 2, 960 + i)); c = lerp(c, d.line, ln * .9f);
            float wear = sst(.30f, .55f, pfbm(u, v, 40, 6, 5, 970 + i)); c = lerp(c, d.fg * (1 - .10f * wear), t * (1 - .5f * wear)); c = lerp(c, srgb(.46f, .42f, .37f), .35f * sst(.50f, .75f, pfbm(u, v, 24, 4, 5, 980 + i)));
            uint8_t* o = &out[((size_t)(oy + y) * W + ox + x) * 4]; o[0] = u8(toSrgb(c.x)); o[1] = u8(toSrgb(c.y)); o[2] = u8(toSrgb(c.z)); o[3] = u8(t);
        }
        SelectObject(dc, of); DeleteObject(f); SelectObject(dc, ob); DeleteObject(bm); DeleteDC(dc);
    }
    CreateDirectoryA((root + "\\_shared").c_str(), nullptr); rawOut(root + "\\_shared\\signs.png", W, H, 4, out); printf("signs\n");
}

int main(int argc, char** argv) {
    std::string root = argc > 1 ? argv[1] : "facades_raw", only = argc > 2 ? argv[2] : ""; CreateDirectoryA(root.c_str(), nullptr);
    auto want = [&](const char* n) { return only.empty() || only == n; };
    if (want("brick_face")) { BrickCfg b; b.seed = 1000; brick("brick_face", b, 2048, 3.25f, false).write(root); }
    if (want("brick_common")) { BrickCfg b; b.seed = 2000; b.headerEvery = 6; b.joint = .0120f; b.depth = .0075f; b.bevel = .0065f; b.corner = .0065f; b.wob = .0024f; b.chip = .020f; b.grain = .00034f; b.warp = .0013f; b.jitter = .0022f; b.pit = .0018f; b.mortarRough = .0011f; b.erosion = .0075f; b.wavy = .0014f; brick("brick_common", b, 2048, 3.25f, true).write(root); }
    if (want("plaster"))      plaster(2048).write(root);
    if (want("brownstone"))   brownstone(1024).write(root);
    if (want("limestone"))    limestone(1024).write(root);
    if (want("granite"))      granite(1024).write(root);
    if (want("wood_paint"))   woodPaint(1024).write(root);
    if (want("wood_varnish")) woodVarnish(1024).write(root);
    if (want("iron"))         iron(1024).write(root);
    if (want("metal"))        sheet(1024).write(root);
    if (want("roof_felt"))    roof(1024).write(root);
    if (want("canvas"))       canvas(1024).write(root);
    if (want("cement"))       cement(1024).write(root);
    if (want("grunge")) grunge(root);
    if (want("rooms"))  rooms(root);
    if (want("signs"))  signs(root);
    return 0;
}
