// tiles.h - the repeating materials: asphalt of three ages, concrete, stone, soil.
#pragma once
#include "tex.h"

struct Rng { uint32_t s; Rng(uint32_t k) : s(k * 2654435761u + 12345u) { if (!s) s = 1; } uint32_t u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } float f() { return (u() >> 8) * (1.f / 16777216.f); } float r(float a, float b) { return a + (b - a) * f(); } };

// ---------------------------------------------------------------- stones ---
struct Stone { float x, y, r, ang, el; int n; float nx[9], ny[9], o[9]; float top, tx, ty; Vec3 col; float rough; bool lost; };
struct StoneField { int N; float S; std::vector<Stone> st; std::vector<int> id; std::vector<float> edge; };

inline void rasterStone(StoneField& f, int k) {
    const Stone& s = f.st[k]; float tex = f.S / f.N; int R = (int)std::ceil(s.r * 1.6f / tex); int cx = (int)std::floor(s.x / tex), cy = (int)std::floor(s.y / tex);
    for (int j = -R; j <= R; ++j) for (int i = -R; i <= R; ++i) {
        float px = (cx + i + .5f) * tex - s.x, py = (cy + j + .5f) * tex - s.y, d = -1e9f;
        for (int q = 0; q < s.n; ++q) d = std::max(d, px * s.nx[q] + py * s.ny[q] - s.o[q]);
        if (d > 0) continue; size_t o = (size_t)wrapi(cy + j, f.N) * f.N + wrapi(cx + i, f.N); if (f.id[o] >= 0 && f.id[o] != k) continue; f.id[o] = k; f.edge[o] = -d;
    }
}
struct Band { float dmin, dmax, cover; };
template <class ColFn> inline void scatterStones(StoneField& f, int N, float S, const std::vector<Band>& bands, int seed, ColFn col, float flat = .55f) {
    f.N = N; f.S = S; f.st.clear(); f.id.assign((size_t)N * N, -1); f.edge.assign((size_t)N * N, 0.f); Rng g(seed); float tex = S / N;
    for (const Band& b : bands) {
        float area = 0, want = b.cover * S * S; int fails = 0;
        while (area < want && fails < 60000) {
            float d = lerpf(b.dmax, b.dmin, std::sqrt(g.f())), r = d * .5f, x = g.f() * S, y = g.f() * S; bool ok = true;
            auto occ = [&](float X, float Y) { return f.id[(size_t)wrapi((int)std::floor(Y / tex), N) * N + wrapi((int)std::floor(X / tex), N)] >= 0; };
            if (occ(x, y)) { ++fails; continue; }
            for (int q = 0; q < 10 && ok; ++q) { float a = q * .62832f; if (occ(x + std::cos(a) * r * .96f, y + std::sin(a) * r * .96f)) ok = false; if (ok && (q & 1) && occ(x + std::cos(a) * r * .5f, y + std::sin(a) * r * .5f)) ok = false; }
            if (!ok) { ++fails; continue; } fails = 0;
            Stone s; s.x = x; s.y = y; s.r = r; s.n = 5 + (int)(g.f() * 3.99f); float a0 = g.f() * 6.283f; s.el = g.r(.72f, 1.f); s.ang = g.f() * 6.283f;
            for (int q = 0; q < s.n; ++q) { float a = a0 + 6.2832f * (q + g.r(-.28f, .28f)) / s.n; float nx = std::cos(a), ny = std::sin(a);
                float lx = nx * std::cos(s.ang) + ny * std::sin(s.ang), ly = -nx * std::sin(s.ang) + ny * std::cos(s.ang); s.nx[q] = nx; s.ny[q] = ny; s.o[q] = r * g.r(.80f, 1.02f) * std::sqrt(lx * lx + ly * ly * s.el * s.el); }
            s.top = g.r(-1.f, 1.f); s.tx = g.r(-1.f, 1.f) * (1 - flat) * .35f; s.ty = g.r(-1.f, 1.f) * (1 - flat) * .35f; s.lost = false; s.rough = g.r(.55f, .85f); col(s, g);
            f.st.push_back(s); rasterStone(f, (int)f.st.size() - 1); area += 2.6f * r * r * s.el;
        }
    }
}
inline Vec3 aggregateColour(Rng& g) {
    float k = g.f(); Vec3 c;
    if (k < .48f) c = Vec3(.43f, .425f, .42f) * g.r(.78f, 1.20f);            // trap rock / limestone greys
    else if (k < .66f) c = Vec3(.52f, .485f, .43f) * g.r(.82f, 1.15f);       // tan
    else if (k < .80f) c = Vec3(.29f, .295f, .31f) * g.r(.8f, 1.2f);         // basalt
    else if (k < .90f) c = Vec3(.66f, .65f, .62f) * g.r(.88f, 1.1f);         // quartz
    else c = Vec3(.50f, .42f, .38f) * g.r(.82f, 1.15f);                      // red granite
    return c;
}

// --------------------------------------------------------------- asphalt ---
struct AsphaltSpec { float level; Vec3 binder; float film; float loss; float dust; float sand; float stoneGain; int seed; };
inline TexSet asphalt(const AsphaltSpec& A, int N, float S, bool crazed = false) {
    int M = N * 2; StoneField f; float film = A.film;
    scatterStones(f, M, S, { {.0085f,.0118f,.115f},{.0055f,.0085f,.17f},{.0034f,.0055f,.17f},{.0021f,.0034f,.13f},{.0014f,.0021f,.06f} }, A.seed,
        [&](Stone& s, Rng& g) { s.col = aggregateColour(g) * A.stoneGain; s.lost = g.f() < A.loss * (s.r > .0022f ? 1.f : .4f); }, .62f);
    printf("  asphalt %d stones\n", (int)f.st.size());
    TexSet t; t.init(M, M, S, S, true);
    paintSet(t, [&](float u, float v, Px& p) {
        int x = (int)(u * M), y = (int)(v * M); size_t o = (size_t)y * M + x;
        float grit = pfbm(u, v, (int)(S / .0016f), 2, A.seed + 3, .6f), lump = pfbm(u, v, (int)(S / .011f), 3, A.seed + 5), broad = pfbm(u, v, 9, 3, A.seed + 9);
        float zb = A.level + .00022f * grit + .00035f * lump + .00025f * broad;
        Vec3 bc = A.binder * (1 + .16f * grit + .10f * lump + .06f * broad);
        // sand in the binder: pale and dark grains the size of the grit
        float sp = h01(x / 2, y / 2, A.seed + 77); if (sp > 1 - A.sand) bc = lerp(bc, Vec3(.60f, .58f, .54f), .55f * h01(x / 2, y / 2, 5)); else if (sp < A.sand * .5f) bc = bc * .62f;
        p.c = bc; p.r = .90f; p.z = zb;
        int k = f.id[o]; float exposed = 0;
        if (k >= 0) {
            const Stone& s = f.st[k]; float tex = S / M; float px = (x + .5f) * tex - s.x, py = (y + .5f) * tex - s.y; if (px > S / 2) px -= S; if (px < -S / 2) px += S; if (py > S / 2) py -= S; if (py < -S / 2) py += S;
            float e = f.edge[o], bev = smooth(0, s.r * .34f, e);
            if (s.lost) { float bowl = smooth(0, s.r * .6f, e); p.z = zb - bowl * s.r * .55f; p.c = bc * lerpf(1.f, .68f, bowl); p.r = .95f; }
            else {
                float top = s.top * .00032f + (s.r > .003f ? .00012f : -.00015f) + s.tx * px + s.ty * py + .00007f * grit + .00009f * pfbm(u, v, (int)(S / .004f), 2, A.seed + 41);
                float zs = top - (1 - bev) * (.0006f + s.r * .22f);
                exposed = smooth(zb - .00012f, zb + .00030f, zs) * smooth(0, .0004f, e);
                Vec3 sc = s.col * (1 + .10f * grit + .10f * lump); float keep = film * (.65f + .35f * smooth(-.3f, .4f, lump));
                // traffic takes the film off the crowns first
                keep *= 1 - .55f * smooth(.0f, .0004f, top) * (1 - film * .6f); sc = lerp(sc, bc * 1.18f, saturate(keep));
                p.c = lerp(p.c, sc, exposed); p.r = lerpf(p.r, s.rough, exposed * (1 - .5f * keep)); p.z = std::max(zb, lerpf(zb, zs, exposed));
                // a dark rim where the binder grips the stone
                p.c = p.c * (1 - .22f * (1 - smooth(0, .0009f, e)) * exposed);
            }
        }
        float low = saturate((zb + .00025f - p.z) / .0010f); (void)low;
        float deep = smooth(A.level + .0004f, A.level - .0008f, p.z);
        p.c = lerp(p.c, Vec3(.50f, .455f, .39f) * (.85f + .3f * grit), A.dust * deep * smooth(-.25f, .35f, broad) * (1 - .6f * exposed));
        if (crazed) {
            // Fatigue cracking: blocks the size of a hand, each settled on its own.
            float wx = u + .016f * pfbm(u, v, 16, 3, 91) + .0080f * pfbm(u, v, 56, 4, 92, .6f), wy = v + .016f * pfbm(u, v, 16, 3, 93) + .0080f * pfbm(u, v, 56, 4, 94, .6f);
            int id = 0; float F = 9; float d = pworleyEdge(wx, wy, (int)F, 4111, &id) * S / F; int id2 = 0; float d2 = pworleyEdge(wx, wy, 19, 4211, &id2) * S / 19;
            float tilt = h01(id, 3, 8) - .5f; p.z += tilt * .0016f; p.c = p.c * (1 + .10f * (h01(id, 9, 4) - .5f));
            float w1 = .0011f + .0019f * smooth(-.1f, .6f, pfbm(u, v, 11, 3, 17)), w2 = .0009f * smooth(.05f, .4f, pfbm(u, v, 7, 2, 19));
            float cr = 1 - smooth(w1 * .55f, w1 * 1.25f, d), fine = w2 > 1e-5f ? 1 - smooth(w2 * .5f, w2 * 1.6f, d2) : 0; float chip = 1 - smooth(w1, w1 * 4.2f, d + .0012f * pfbm(u, v, 130, 2, 23));
            p.z -= .0075f * cr + .0035f * fine + .0011f * chip; p.c = lerp(p.c, Vec3(.115f, .11f, .105f), saturate(cr * .92f + fine * .7f)); p.c = p.c * (1 - .16f * chip); p.r = lerpf(p.r, .97f, cr); p.ao *= 1 - .55f * cr - .3f * fine;
        }
    });
    heightAO(t, .62f);
    return halve(t);
}

// -------------------------------------------------------------- concrete ---
inline TexSet concrete(int N, float S, int seed, float wear, Vec3 base, float broom) {
    int M = N * 2; StoneField f;
    scatterStones(f, M, S, { {.006f,.011f,.05f + .06f * wear},{.003f,.006f,.10f},{.0016f,.003f,.10f} }, seed, [&](Stone& s, Rng& g) { s.col = lerp(aggregateColour(g), base * 1.02f, .30f); }, .7f);
    TexSet t; t.init(M, M, S, S, true);
    paintSet(t, [&](float u, float v, Px& p) {
        int x = (int)(u * M), y = (int)(v * M); size_t o = (size_t)y * M + x;
        float fine = pfbm(u, v, (int)(S / .0022f), 2, seed + 1, .6f), mid = pfbm(u, v, (int)(S / .020f), 4, seed + 2), broad = pfbm(u, v, 5, 4, seed + 3), blot = pfbm(u, v, 3, 5, seed + 4, .6f);
        // brushed finish, strokes run along v, broken up where feet have polished it
        float br = pfbm2(u + .004f * pfbm(u, v, 6, 2, seed + 8), v, (int)(S / .0034f), 5, 2, seed + 6, .6f), keep = smooth(-.35f, .35f, broad + .3f * mid) * (1 - .55f * wear);
        p.z = .00010f * fine + .00022f * mid + .00035f * broad + broom * .00034f * br * keep;
        p.c = base * (1 + .055f * fine + .06f * mid + .05f * broad + .05f * blot + .035f * br * keep * broom); p.r = .86f + .05f * fine;
        float sp = h01(x / 2, y / 2, seed + 70); if (sp > .965f) p.c = p.c * .80f; else if (sp < .035f) p.c = p.c * 1.12f;
        int k = f.id[o];
        if (k >= 0) {          // paste worn off the aggregate
            const Stone& s = f.st[k]; float e = f.edge[o]; float w = smooth(.10f, .55f, broad * .8f + mid * .5f + wear * .85f - .32f + .25f * s.top) * smooth(0, .0006f, e);
            p.c = lerp(p.c, s.col * (1 + .08f * fine), w * .72f); p.r = lerpf(p.r, .74f, w); p.z += w * (.00012f * smooth(0, s.r * .5f, e)); p.c = p.c * (1 - .10f * w * (1 - smooth(0, .001f, e)));
        }
        // bug holes and popped grains
        Wor b = pworley(u, v, (int)(S / .026f), seed + 11); float rh = .0007f + .0016f * h01(b.id, 1, seed); float on = h01(b.id, 2, seed) < .16f + .30f * wear ? 1.f : 0.f; float d = b.f1 * .026f; float hole = on * (1 - smooth(rh * .6f, rh, d));
        p.z -= hole * rh * .85f; p.c = p.c * (1 - .45f * hole); p.ao *= 1 - .4f * hole;
        // shrinkage hairlines
        float wx = u + .012f * pfbm(u, v, 9, 3, seed + 21), wy = v + .012f * pfbm(u, v, 9, 3, seed + 22); wx += .004f * pfbm(u, v, 50, 3, seed + 25); wy += .004f * pfbm(u, v, 50, 3, seed + 26); float cd = pworleyEdge(wx, wy, 5, seed + 23) * S / 5; float cw = .00030f * smooth(.10f, .45f, pfbm(u, v, 4, 3, seed + 24) + .25f * (wear - .5f));
        if (cw > 2e-5f) { float cr = 1 - smooth(cw * .5f, cw * 1.8f, cd); p.z -= .0009f * cr; p.c = p.c * (1 - .42f * cr); p.ao *= 1 - .25f * cr; }
        // ground-in city grime in the low places
        float gx = u + .02f * pfbm(u, v, 8, 4, seed + 51, .6f), gy = v + .02f * pfbm(u, v, 8, 4, seed + 52, .6f); float gn = pfbm(gx, gy, 4, 7, seed + 53, .62f);
        float gr = smooth(.35f, -.55f, gn) * (.30f + .55f * wear); p.c = lerp(p.c, base * Vec3(.70f, .68f, .64f), gr * .60f);
        float rust = smooth(.42f, .62f, pfbm(u, v, 13, 3, seed + 33)) * wear; p.c = lerp(p.c, Vec3(.46f, .36f, .27f), rust * .22f);
    });
    heightAO(t, .7f); return halve(t);
}

// ------------------------------------------------------------- bluestone ---
inline TexSet bluestone(int N, float S) {
    int M = N * 2; TexSet t; t.init(M, M, S, S, true);
    paintSet(t, [&](float u, float v, Px& p) {
        float wx = u + .03f * pfbm(u, v, 4, 3, 301), wy = v + .03f * pfbm(u, v, 4, 3, 302);
        // cleft face: thin plates of sediment broken off at different depths
        wx += .010f * pfbm(u, v, 30, 4, 333, .6f); wy += .010f * pfbm(u, v, 30, 4, 334, .6f); float n = pfbm(wx, wy, 3, 6, 303, .58f), q = n * 3.4f, st = std::floor(q), fq = q - st; float ledge = smooth(.90f, 1.f, fq); float zt = (st + ledge + fq * .35f) / 3.4f;
        float fine = pfbm(u, v, (int)(S / .0024f), 2, 305), mid = pfbm(u, v, 45, 3, 306), grain = pfbm2(u, v, 24, 160, 3, 307);
        p.z = .0026f * zt + .00016f * fine + .00030f * mid + .00016f * grain;
        float tone = pfbm(u, v, 3, 4, 311, .55f); p.c = Vec3(.385f, .410f, .435f) * (1 + .10f * tone + .05f * fine + .06f * mid + .03f * grain);
        p.c = lerp(p.c, Vec3(.46f, .415f, .365f), .40f * smooth(.10f, .55f, pfbm(u, v, 4, 4, 313))); p.c = lerp(p.c, Vec3(.40f, .385f, .43f), .35f * smooth(.1f, .5f, pfbm(u, v, 3, 4, 317)));
        p.c = p.c * (1 - .10f * (smooth(.86f, .94f, fq) - smooth(.97f, 1.f, fq))); p.r = .76f + .08f * mid + .05f * fine;
        float sp = h01((int)(u * M) / 2, (int)(v * M) / 2, 318); if (sp > .985f) p.c = p.c * 1.22f;
    });
    heightAO(t, .6f); return halve(t);
}

// --------------------------------------------------------------- granite ---
inline TexSet granite(int N, float S) {
    int M = N * 2; TexSet t; t.init(M, M, S, S, true);
    paintSet(t, [&](float u, float v, Px& p) {
        float wx = u + .004f * pfbm(u, v, 70, 2, 401), wy = v + .004f * pfbm(u, v, 70, 2, 402);
        int id = 0; float e = pworleyEdge(wx, wy, (int)(S / .0034f), 403, &id); float k = h01(id, 1, 404), tn = h01(id, 2, 405);
        Vec3 c; float r = .62f, dz = 0;
        if (k < .36f) { c = Vec3(.66f, .645f, .625f) * (.86f + .26f * tn); r = .50f; }            // quartz
        else if (k < .66f) c = Vec3(.60f, .575f, .555f) * (.86f + .22f * tn);                     // white feldspar
        else if (k < .80f) { c = Vec3(.60f, .515f, .475f) * (.88f + .2f * tn); }                  // pink feldspar
        else { c = Vec3(.270f, .268f, .270f) * (.75f + .6f * tn); r = .45f; dz = -.0002f; }       // biotite
        float sm = smooth(0, .30f, e); p.c = lerp(lerp(c, Vec3(.53f, .515f, .50f), .55f), lerp(c, Vec3(.53f, .515f, .50f), .18f), sm); p.r = r + .14f;
        float mid = pfbm(u, v, 40, 4, 411), fine = pfbm(u, v, (int)(S / .002f), 2, 412), broad = pfbm(u, v, 5, 4, 413);
        Wor b = pworley(u, v, (int)(S / .013f), 414); float pit = (1 - smooth(.10f, .46f, b.f1)) * (h01(b.id, 3, 4) < .7f ? 1.f : .2f);   // bush-hammered
        p.z = .0005f * mid + .00016f * fine + .0011f * broad - .0010f * pit + dz; p.c = p.c * (1 + .05f * fine + .06f * mid - .10f * pit);
        p.c = lerp(p.c, Vec3(.40f, .38f, .355f), .30f * smooth(.0f, -.4f, mid + broad));
    });
    heightAO(t, .6f); return halve(t);
}

// ------------------------------------------------------------------ soil ---
inline TexSet soil(int N, float S) {
    int M = N * 2; StoneField f;
    scatterStones(f, M, S, { {.012f,.026f,.10f},{.006f,.012f,.16f},{.003f,.006f,.16f} }, 515, [&](Stone& s, Rng& g) {
        float k = g.f(); s.col = k < .5f ? Vec3(.33f, .255f, .185f) * g.r(.6f, 1.15f) : k < .75f ? Vec3(.42f, .35f, .27f) * g.r(.8f, 1.1f) : Vec3(.40f, .385f, .365f) * g.r(.7f, 1.1f); s.top = g.r(0.f, 1.f); s.el = g.r(.35f, 1.f); }, .2f);
    TexSet t; t.init(M, M, S, S, true);
    paintSet(t, [&](float u, float v, Px& p) {
        int x = (int)(u * M), y = (int)(v * M); size_t o = (size_t)y * M + x; float fine = pfbm(u, v, (int)(S / .003f), 3, 501, .6f), mid = pfbm(u, v, 30, 4, 502), broad = pfbm(u, v, 5, 4, 503);
        p.z = .0016f * mid + .0006f * fine + .005f * broad; p.c = Vec3(.265f, .210f, .155f) * (1 + .22f * fine + .16f * mid + .12f * broad); p.r = .95f;
        int k = f.id[o]; if (k >= 0) { const Stone& s = f.st[k]; float e = f.edge[o], b = smooth(0, s.r * .5f, e); float emb = smooth(-.3f, .3f, s.top - .35f + .4f * mid); p.z += b * s.r * (.15f + .55f * s.top) * emb; p.c = lerp(p.c, s.col * (1 + .15f * fine), emb * smooth(0, .0008f, e)); p.c = p.c * (1 - .25f * emb * (1 - b)); }
    });
    heightAO(t, .9f); return halve(t);
}
