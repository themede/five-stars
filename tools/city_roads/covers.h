// covers.h - iron and stone let into the street: covers, grates, hatches, tactile
// tiles, and the stencil sheet the paint is cut from. y is up in every local frame.
#pragma once
#include "tiles.h"

struct Iron { float n1, n2, n3; };
inline Iron ironNoise(float u, float v, int seed) { float wx = u + .02f * pfbm(u, v, 9, 4, seed + 5), wy = v + .02f * pfbm(u, v, 9, 4, seed + 6); return { pfbm(u, v, 220, 2, seed, .6f), pfbm(wx, wy, 14, 6, seed + 1, .66f), pfbm(wx, wy, 5, 5, seed + 2, .58f) }; }
// Cast iron under traffic: raised work is polished, recesses hold rust and dirt.
inline void castIron(Px& p, const Iron& k, float raised, float wearAmt) {
    Vec3 base(.205f, .195f, .185f), rust(.315f, .215f, .145f), polish(.46f, .45f, .435f), dirt(.225f, .200f, .170f);
    p.c = base * (1 + .16f * k.n2 + .10f * k.n1); p.m = .80f; p.r = .66f + .10f * k.n2 + .05f * k.n1;
    float rs = smooth(.02f, .42f, k.n2 * .7f + k.n3 * .5f - .10f * raised); p.c = lerp(p.c, rust * (1 + .2f * k.n1), rs * .62f); p.m = lerpf(p.m, .30f, rs * .8f); p.r = lerpf(p.r, .88f, rs * .7f);
    float w = wearAmt * raised * smooth(-.45f, .25f, k.n2 + .4f * k.n3); p.c = lerp(p.c, polish * (1 + .08f * k.n1), w * .70f); p.m = lerpf(p.m, 1.f, w * .8f); p.r = lerpf(p.r, .34f, w * .75f);
    float d = (1 - raised) * smooth(-.35f, .30f, k.n3 + .5f * k.n2); p.c = lerp(p.c, dirt * (1 + .22f * k.n1), d * .72f); p.m = lerpf(p.m, .04f, d * .8f); p.r = lerpf(p.r, .95f, d * .8f);
    p.z += .00010f * k.n1 + .00012f * k.n2;
}
inline float sdBox(float x, float y, float hx, float hy) { float dx = std::fabs(x) - hx, dy = std::fabs(y) - hy; return std::sqrt(sq(std::max(dx, 0.f)) + sq(std::max(dy, 0.f))) + std::min(std::max(dx, dy), 0.f); }
inline float sdRound(float x, float y, float hx, float hy, float r) { return sdBox(x, y, hx - r, hy - r) - r; }
inline float emboss(float d, float bevel) { return 1 - smooth(-bevel, bevel * .4f, d); }

// Round sewer cover, 0.80 m square. style 0: ring of letters and a waffle; 1: radial studs.
inline TexSet manhole(int N, int style) {
    int M = N * 2; float S = .80f; TexSet t; t.init(M, M, S, S, false);
    paintSet(t, [&](float u, float v, Px& p) {
        float x = (u - .5f) * S, y = (.5f - v) * S, r = std::sqrt(x * x + y * y), a = std::atan2(x, y); Iron k = ironNoise(u, v, 900 + style * 50);
        float rim = .384f, seat = .338f, lid = .331f; float z = 0, raised = 1, dark = 0;
        if (r > rim) { z = 0; raised = .6f; }
        else if (r > seat) { z = .0006f; raised = .55f + .45f * smooth(.36f, .37f, r); z -= .0014f * (smooth(.352f, .354f, r) - smooth(.362f, .364f, r)); }
        else if (r > lid) { z = -.016f; dark = 1; raised = 0; }
        else {
            float pat = 0;
            if (style == 0) {
                float ring = emboss(std::fabs(r - .322f) - .007f, .0018f), ring2 = emboss(std::fabs(r - .252f) - .005f, .0018f), ring3 = emboss(std::fabs(r - .075f) - .005f, .0018f); pat = std::max(ring, std::max(ring2, ring3));
                if (r < .245f && r > .084f) { float g = .036f, cx = (frac1((x + y) / 1.41421f / g) - .5f) * g, cy = (frac1((x - y) / 1.41421f / g) - .5f) * g; float inner = smooth(.245f, .238f, r) * smooth(.084f, .091f, r); pat = std::max(pat, emboss(sdRound(cx, cy, .0115f, .0115f, .002f), .0020f) * inner); }
                float td = std::min(textRing("CITY SEWER", x, y, .270f, .036f, 0), textRing("N.V. 1974", x, y, .270f, .036f, kPiT)); pat = std::max(pat, emboss(td - .0038f, .0014f));
                for (int s : { -1, 1 }) pat = std::max(pat, emboss(std::sqrt(sq(x - s * .287f * 1.f) + sq(y)) - .012f, .002f) * 0.f);
                float bolt = emboss(r - .030f, .003f); pat = std::max(pat, bolt);
            } else {
                float ring = emboss(std::fabs(r - .321f) - .008f, .0018f); pat = ring;
                for (int q = 0; q < 6; ++q) { float R = .058f + q * .042f; int n = 8 + q * 7; float da = 2 * kPiT / n, fa = (frac1((a + (q & 1) * da * .5f) / da + 100.f) - .5f) * da * R; pat = std::max(pat, emboss(std::sqrt(fa * fa + sq(r - R)) - .0098f, .0026f)); }
                float td = textDist("E", x + .012f, y + .020f, .040f); pat = std::max(pat * smooth(.030f, .040f, r), emboss(td - .0045f, .0016f));
            }
            z = -.0030f + .0048f * pat; raised = pat;
            float e = smooth(lid - .0005f, lid - .0035f, r); z -= .002f * (1 - e);
            for (int s : { -1, 1 }) { float d = sdRound(x, y - s * (style ? .290f : .205f), .016f, .0085f, .008f); float h = 1 - smooth(-.0015f, .0005f, d); z = lerpf(z, -.014f, h); dark = std::max(dark, h); raised *= 1 - h; }
        }
        p.z = z; castIron(p, k, raised, r > lid ? .7f : 1.f);
        if (dark > 0) { p.c = lerp(p.c, Vec3(.085f, .078f, .070f), dark * .95f); p.m = lerpf(p.m, 0.f, dark); p.r = lerpf(p.r, .97f, dark); p.ao *= 1 - .55f * dark; }
        if (r > rim) { float f = smooth(rim, rim + .004f, r); p.c = lerp(p.c, Vec3(.17f, .165f, .16f), f); p.m = lerpf(p.m, 0.f, f); }
    });
    heightAO(t, .8f); return halve(t);
}
// Four small service boxes in quadrants of a 0.64 m sheet: water, gas, plain, survey.
inline TexSet valves(int N) {
    int M = N * 2; float S = .64f; TexSet t; t.init(M, M, S, S, false);
    paintSet(t, [&](float u, float v, Px& p) {
        int qx = u < .5f ? 0 : 1, qy = v < .5f ? 0 : 1, q = qy * 2 + qx; float x = (frac1(u * 2) - .5f) * S * .5f, y = (.5f - frac1(v * 2)) * S * .5f, r = std::sqrt(x * x + y * y); Iron k = ironNoise(u, v, 960);
        float z = 0, raised = .7f, dark = 0;
        if (q == 0 || q == 1) {
            float R = .125f, lid = .104f; if (r > lid + .006f) { z = r < R ? .0004f : 0; raised = .75f; } else if (r > lid) { z = -.012f; dark = 1; raised = 0; }
            else { float td = q == 0 ? textDist("WATER", x + textWidth("WATER", .030f) * .5f, y + .015f, .030f) : textDist("GAS", x + textWidth("GAS", .040f) * .5f, y + .020f, .040f); float pat = std::max(emboss(td - .0034f, .0012f), emboss(std::fabs(r - .090f) - .004f, .0014f)); z = -.0024f + .0040f * pat; raised = pat; }
        } else if (q == 2) {
            float d = sdRound(x, y, .118f, .088f, .012f), dl = sdRound(x, y, .100f, .070f, .006f); if (dl > .005f) { z = d < 0 ? .0004f : 0; raised = .75f; } else if (dl > 0) { z = -.012f; dark = 1; raised = 0; }
            else { float g = .018f, cx = (frac1(x / g) - .5f) * g, cy = (frac1(y / g) - .5f) * g; float pat = emboss(sdRound(cx, cy, .0058f, .0058f, .001f), .0012f); float hole = 1 - smooth(.006f, .008f, std::sqrt(x * x + y * y)); z = -.0024f + .0038f * pat; raised = pat; z = lerpf(z, -.012f, hole); dark = hole; raised *= 1 - hole; }
        } else {
            if (r < .052f) { float pat = std::max(emboss(std::fabs(r - .045f) - .0035f, .001f), emboss(std::min(std::fabs(x), std::fabs(y)) - .0016f, .0008f) * (r < .02f ? 1.f : 0.f)); z = -.0008f + .0022f * pat; raised = .5f + .5f * pat; } else { z = 0; raised = .7f; }
        }
        p.z = z; castIron(p, k, raised, 1.f); if (dark > 0) { p.c = lerp(p.c, Vec3(.085f, .078f, .070f), dark * .95f); p.m = lerpf(p.m, 0.f, dark); p.r = lerpf(p.r, .97f, dark); p.ao *= 1 - .5f * dark; }
        if (q == 3) { p.c = lerp(p.c, Vec3(.40f, .34f, .22f), .35f * raised); }
    });
    heightAO(t, .8f); return halve(t);
}
// Street drain, 0.96 x 0.64 m: two panes of bars over a black pit.
inline TexSet drain(int W, int H) {
    int MW = W * 2, MH = H * 2; float SX = .96f, SY = .64f; TexSet t; t.init(MW, MH, SX, SY, false);
    paintSet(t, [&](float u, float v, Px& p) {
        float x = (u - .5f) * SX, y = (.5f - v) * SY; Iron k = ironNoise(u, v, 980); float frame = sdRound(x, y, .470f, .310f, .012f), open = sdRound(x, y, .430f, .270f, .006f);
        float z = 0, raised = .8f, dark = 0;
        if (open < 0) {
            float px = std::fabs(x) - .2175f; float pane = sdRound(px, y, .2025f, .262f, .006f); float lp = x > 0 ? x - .2175f : x + .2175f; float g = .0405f, bx = (frac1(lp / g + .5f) - .5f) * g;
            float slot = sdRound(bx, std::fabs(std::fabs(y) - .131f), .0115f, .114f, .011f); if (std::fabs(lp) > .186f) slot = .02f;
            if (pane > 0) { dark = 1; z = -.050f; raised = 0; } else { float s = 1 - smooth(-.0012f, .0010f, slot); z = lerpf(.0010f - .0012f * smooth(.004f, .0f, slot), -.060f, s); dark = s; raised = (1 - s) * (.55f + .45f * smooth(.001f, .005f, slot)); }
        } else z = frame < 0 ? .0006f : 0;
        p.z = z; castIron(p, k, raised, 1.f);
        float mud = smooth(.05f, .45f, k.n3 * .8f + k.n2 * .5f + .3f * (y < -.15f ? 1.f : 0.f));
        if (dark > 0) { p.c = lerp(p.c, lerp(Vec3(.045f, .042f, .040f), Vec3(.115f, .098f, .080f), mud * .6f), dark * .97f); p.m = lerpf(p.m, 0.f, dark); p.r = lerpf(p.r, .97f, dark); p.ao *= 1 - .7f * dark; }
        // leaves and silt caught on the bars
        Wor lf = pworley(u, v, 17, 985); float ls = h01(lf.id, 1, 2); if (ls > .90f && lf.f1 < .34f && dark < .5f) { p.c = lerp(p.c, Vec3(.36f, .27f, .15f) * (.7f + .6f * h01(lf.id, 4, 4)), .8f); p.m = 0; p.r = .85f; p.z += .0012f; }
    });
    heightAO(t, .9f); return halve(t);
}
// Two-leaf cellar hatch in tread plate, 1.60 x 1.40 m.
inline TexSet hatch(int N) {
    int M = N * 2; float SX = 1.60f, SY = 1.40f; TexSet t; t.init(M, M, SX, SY, false);
    paintSet(t, [&](float u, float v, Px& p) {
        float x = (u - .5f) * SX, y = (.5f - v) * SY; Iron k = ironNoise(u, v, 1010); float fr = sdBox(x, y, .785f, .685f), in = sdBox(x, y, .735f, .635f);
        float z = .0010f, raised = .55f, dark = 0;
        if (in < 0) {
            float lx = std::fabs(x); float gap = 1 - smooth(.0022f, .0034f, lx); float gap2 = smooth(-.0045f, -.0025f, in);
            // raised lozenges, alternating direction
            float g = .038f; float gx = x / g, gy = y / g; int ci = (int)std::floor(gx), cj = (int)std::floor(gy); float cx = (gx - ci - .5f) * g, cy = (gy - cj - .5f) * g; float s = ((ci + cj) & 1) ? 1.f : -1.f; float a = (cx + s * cy) * .7071f, b = (-s * cx + cy) * .7071f;
            float l = sq(a / .0165f) + sq(b / .0050f); float pat = 1 - smooth(.55f, 1.0f, l); z = .0000f + .0016f * pat; raised = .25f + .75f * pat;
            for (int sx : { -1, 1 }) { // lifting ring in a cup
                float hx = x - sx * .12f, hy = y + .02f, r = std::sqrt(hx * hx + hy * hy); float cup = 1 - smooth(.044f, .048f, r); z = lerpf(z, -.010f, cup); raised *= 1 - cup; float ring = emboss(std::fabs(r - .030f) - .006f, .003f) * cup; z = std::max(z, lerpf(z, -.002f, ring)); raised = std::max(raised, ring); dark = std::max(dark, cup * (1 - ring) * .6f); p.ao *= 1 - .35f * cup * (1 - ring);
                for (float hyy : { -.42f, .42f }) { float d = sdRound(x - sx * .690f, y - hyy, .042f, .070f, .006f); float hin = emboss(d, .003f); z = lerpf(z, .0035f, hin); raised = std::max(raised, hin * .8f); float bolt = emboss(std::sqrt(sq(x - sx * .690f) + sq(std::fabs(y - hyy) - .045f)) - .009f, .003f); z += .003f * bolt; float kn = emboss(std::fabs(x - sx * .728f) - .008f, .004f) * (std::fabs(y - hyy) < .07f ? 1.f : 0.f); z += .004f * kn; }
            }
            float gg = std::max(gap, gap2); z = lerpf(z, -.018f, gg); dark = std::max(dark, gg); raised *= 1 - gg;
        }
        p.z = z; castIron(p, k, raised, .8f);
        p.c = lerp(p.c, p.c * Vec3(1.05f, 1.06f, 1.08f) + Vec3(.03f, .03f, .032f), .6f);       // galvanised once
        float streak = smooth(.1f, .6f, pfbm2(u, v, 30, 3, 3, 1020)); p.c = lerp(p.c, Vec3(.34f, .225f, .14f), .30f * streak * (in < 0 ? 1.f : .4f)); p.m = lerpf(p.m, .35f, .35f * streak);
        if (dark > 0) { p.c = lerp(p.c, Vec3(.075f, .070f, .065f), dark * .95f); p.m = lerpf(p.m, 0.f, dark); p.r = lerpf(p.r, .95f, dark); }
        if (fr > -.004f) { p.c = p.c * .55f; }
    });
    heightAO(t, .8f); return halve(t);
}
// Truncated domes, 0.61 m tile.
inline TexSet tactile(int N) {
    int M = N * 2; float S = .61f; TexSet t; t.init(M, M, S, S, true);
    paintSet(t, [&](float u, float v, Px& p) {
        int n = 10; float g = S / n, cx = (frac1(u * n) - .5f) * g, cy = (frac1(v * n) - .5f) * g, r = std::sqrt(cx * cx + cy * cy); int id = (int)(v * n) * n + (int)(u * n);
        float fine = pfbm(u, v, 260, 2, 1101, .6f), mid = pfbm(u, v, 26, 4, 1102), broad = pfbm(u, v, 4, 4, 1103);
        float wear = saturate(.35f + .5f * broad + .3f * (h01(id, 1, 7) - .5f)); float ht = lerpf(.0050f, .0032f, wear); float dome = 1 - smooth(.0068f, .0122f, r); float gone = h01(id, 2, 9) > .965f ? 1.f : 0.f; dome *= 1 - gone * .8f;
        p.z = ht * dome + .00012f * fine + .0002f * mid; Vec3 col(.455f, .205f, .150f); p.c = col * (1 + .07f * fine + .10f * mid + .06f * broad); p.r = .72f + .06f * fine;
        float top = smooth(.6f, .95f, dome); p.c = lerp(p.c, Vec3(.50f, .37f, .32f), top * wear * .55f);
        float ring = smooth(.0100f, .0125f, r) * (1 - smooth(.0135f, .0215f, r)); float dirt = saturate(.30f + .5f * smooth(-.2f, .5f, mid + broad)); p.c = lerp(p.c, Vec3(.25f, .205f, .175f), dirt * (.35f * (1 - dome) + .40f * ring)); p.r = lerpf(p.r, .93f, dirt * (1 - dome) * .6f);
        float b = std::min(std::min(u, 1 - u), std::min(v, 1 - v)) * S; float j = 1 - smooth(.0012f, .0026f, b); p.z -= .0024f * j; p.c = lerp(p.c, Vec3(.14f, .125f, .115f), j * .85f);
        float bolt = 1e9f; for (int sx : { 0, 1 }) for (int sy : { 0, 1 }) bolt = std::min(bolt, std::sqrt(sq((u - (sx ? .95f : .05f)) * S) + sq((v - (sy ? .95f : .05f)) * S))); (void)bolt;
    });
    heightAO(t, .9f); return halve(t);
}
// Tree pit 1.2 x 1.6 m: a border of granite setts round open soil.
inline TexSet treepit(int N, const TexSet& soilT, const TexSet& gran) {
    float SX = 1.2f, SY = 1.6f; TexSet t; t.init(N, N, SX, SY, false);
    auto samp = [](const TexSet& s, float x, float y) { return s.at(wrapi((int)(x / s.mx * s.w), s.w), wrapi((int)(y / s.my * s.h), s.h)); };
    paintSet(t, [&](float u, float v, Px& p) {
        float x = (u - .5f) * SX, y = (.5f - v) * SY; float b = std::max(std::fabs(x) - SX * .5f, std::fabs(y) - SY * .5f) * -1.f; float wob = .006f * pfbm(u, v, 14, 3, 1201);
        size_t o = samp(soilT, x + 3, y + 3); float mound = 1 - sq(std::max(std::fabs(x) / .6f, std::fabs(y) / .8f)); p.c = soilT.c[o]; p.r = soilT.r[o]; p.ao = soilT.ao[o]; p.z = soilT.z[o] - .030f + .018f * mound;
        float w = .108f; if (b < w + wob) {
            bool vert = (SX * .5f - std::fabs(x)) < (SY * .5f - std::fabs(y)); float al = vert ? y : x; float L = .205f; float off = vert ? .05f : 0; int ci = (int)std::floor((al + off) / L); float ca = (frac1((al + off) / L) - .5f) * L; float cb = b - w * .5f; float rx = .010f * (h01(ci, vert, 3) - .5f);
            float d = sdRound(ca, cb, L * .5f - .005f, w * .5f - .004f + rx, .016f) + .004f * pfbm(u, v, 46, 3, 1211); float st = 1 - smooth(-.004f, .001f, d); size_t g = samp(gran, x * 1.0f + ci * .37f + 4, y + vert * .31f + 4); float dome = smooth(0.f, -.03f, d);
            float zs = .004f + .006f * dome + gran.z[g] * 1.4f + .006f * (h01(ci, vert, 5) - .5f); p.c = lerp(p.c * .72f, gran.c[g] * (.80f + .22f * h01(ci, vert, 9)), st); p.r = lerpf(p.r, .80f, st); p.z = lerpf(p.z + .006f, zs, st); p.ao *= lerpf(.8f, 1.f, st);
        }
    });
    heightAO(t, .7f); return t;
}
// Sidewalk ventilation grating, 1 m tile of 25 mm bars.
inline TexSet vent(int N) {
    int M = N * 2; float S = 1.f; TexSet t; t.init(M, M, S, S, true);
    paintSet(t, [&](float u, float v, Px& p) {
        float x = u * S, y = v * S; Iron k = ironNoise(u, v, 1310); float g = 1.f / 36.f, bx = (frac1(x / g) - .5f) * g, bar = std::fabs(bx) - .0026f; float cg = 1.f / 9.f, by = (frac1(y / cg) - .5f) * cg, rod = std::fabs(by) - .0034f;
        float B = 1 - smooth(-.0006f, .0010f, bar), R = 1 - smooth(-.0006f, .0012f, rod); float s = std::max(B, R); p.z = lerpf(-.070f, std::max(B * .0005f, R * -.0015f), s); castIron(p, k, s, .9f);
        float lit = smooth(.2f, .6f, k.n3); p.c = lerp(lerp(Vec3(.030f, .030f, .030f), Vec3(.065f, .060f, .055f), lit), p.c, s); p.m *= s; p.r = lerpf(.98f, p.r, s); p.ao *= lerpf(.25f, 1.f, s);
    });
    return halve(t);
}

// --------------------------------------------------------------- symbols ---
// Signed distance sheet for road paint: 8 cells of 1.28 x 2.56 m across, 2048 x 512.
// Value .5 is the edge, 1 unit = 0.16 m. Arrows point up.
inline float sdPoly(const std::vector<std::pair<float, float>>& P, float x, float y) {
    float d = 1e9f; bool in = false; size_t n = P.size();
    for (size_t i = 0, j = n - 1; i < n; j = i++) { float ex = P[j].first - P[i].first, ey = P[j].second - P[i].second, wx = x - P[i].first, wy = y - P[i].second; float t = saturate((wx * ex + wy * ey) / std::max(1e-9f, ex * ex + ey * ey)); d = std::min(d, sq(wx - ex * t) + sq(wy - ey * t));
        if (((P[i].second > y) != (P[j].second > y)) && x < (P[j].first - P[i].first) * (y - P[i].second) / (P[j].second - P[i].second) + P[i].first) in = !in; }
    d = std::sqrt(d); return in ? -d : d;
}
inline void writeSymbols(const std::string& root) {
    const int W = 2048, H = 512, C = 8; std::vector<uint8_t> px((size_t)W * H); float cw = 1.28f, chh = 2.56f;
    typedef std::vector<std::pair<float, float>> Poly; std::vector<std::vector<Poly>> cell(C);
    Poly shaft = { {-.075f,-1.15f},{.075f,-1.15f},{.075f,.45f},{-.075f,.45f} }; Poly head = { {-.36f,.40f},{0,1.15f},{.36f,.40f},{.075f,.50f},{-.075f,.50f} };
    cell[0] = { shaft, head };
    Poly turnBody = { {-.17f,-1.15f},{-.02f,-1.15f},{-.02f,.28f},{.06f,.40f},{.20f,.44f},{.20f,.64f},{.02f,.60f},{-.12f,.48f},{-.17f,.30f} }, turnHead = { {.16f,.14f},{.60f,.54f},{.16f,.94f} };
    cell[1] = { turnBody, turnHead };                                  // right turn (mirrored for left)
    Poly sh2 = { {-.30f,-1.15f},{-.17f,-1.15f},{-.17f,.45f},{-.30f,.45f} }, hd2 = { {-.52f,.42f},{-.235f,1.15f},{.05f,.42f},{-.17f,.50f},{-.30f,.50f} }, br = { {-.19f,-.52f},{.02f,-.30f},{.22f,-.24f},{.22f,-.07f},{-.02f,-.14f},{-.19f,-.28f} }, bh = { {.18f,-.50f},{.60f,-.155f},{.18f,.19f} };
    cell[2] = { sh2, hd2, br, bh };                                    // straight + right
    const char* words[3] = { "ONLY", "STOP", "SLOW" };
    parFor(H, [&](int y) { for (int x = 0; x < W; ++x) {
        int c = x * C / W; float lx = ((x + .5f) / (W / C) - c - .5f) * cw, ly = (.5f - (y + .5f) / H) * chh; float d = 1e9f;
        if (c < 3) { for (Poly& p : cell[c]) d = std::min(d, sdPoly(p, lx, ly)); }
        else if (c < 6) { const char* w = words[c - 3]; float sx = .225f, n = (float)strlen(w); for (int i = 0; w[i]; ++i) { float gx = lx - (i - (n - 1) * .5f) * .31f; float bx = 1e9f; for (const Seg& g : glyphSegs(w[i])) { float ax = (g.x0 / 4 - .5f) * sx, ay = (g.y0 / 6 - .5f) * 2.10f, ex = (g.x1 / 4 - .5f) * sx - ax, ey = (g.y1 / 6 - .5f) * 2.10f - ay; float wx = gx - ax, wy = ly - ay; float t = saturate((wx * ex + wy * ey) / std::max(1e-9f, ex * ex + ey * ey)); bx = std::min(bx, std::sqrt(sq(wx - ex * t) + sq(wy - ey * t))); } d = std::min(d, bx - .036f); } }
        else if (c == 6) { // cyclist: two wheels, a frame, a rider
            float r1 = std::fabs(std::sqrt(sq(lx + .34f) + sq(ly + .45f)) - .24f) - .035f, r2 = std::fabs(std::sqrt(sq(lx - .34f) + sq(ly + .45f)) - .24f) - .035f; d = std::min(r1, r2);
            auto seg = [&](float ax, float ay, float bx, float by, float w) { float ex = bx - ax, ey = by - ay, wx = lx - ax, wy = ly - ay; float t = saturate((wx * ex + wy * ey) / (ex * ex + ey * ey)); d = std::min(d, std::sqrt(sq(wx - ex * t) + sq(wy - ey * t)) - w); };
            seg(-.34f,-.45f,-.10f,-.05f,.032f); seg(-.10f,-.05f,.22f,-.05f,.032f); seg(.22f,-.05f,.34f,-.45f,.032f); seg(-.10f,-.05f,.04f,-.45f,.032f); seg(.04f,-.45f,.22f,-.05f,.032f); seg(-.16f,.10f,.02f,-.30f,.045f); seg(-.16f,.10f,.02f,.42f,.055f); seg(.02f,.42f,.24f,.16f,.04f); d = std::min(d, std::sqrt(sq(lx - .12f) + sq(ly - .60f)) - .11f);
        } else { // utility locate marks: an arrow, a circle, two letters
            auto seg = [&](float ax, float ay, float bx, float by, float w) { float ex = bx - ax, ey = by - ay, wx = lx - ax, wy = ly - ay; float t = saturate((wx * ex + wy * ey) / (ex * ex + ey * ey)); d = std::min(d, std::sqrt(sq(wx - ex * t) + sq(wy - ey * t)) - w); };
            seg(0,-1.f,.02f,.2f,.028f); seg(-.16f,-.06f,.02f,.2f,.028f); seg(.18f,-.04f,.02f,.2f,.028f); d = std::min(d, std::fabs(std::sqrt(sq(lx) + sq(ly - .75f)) - .28f) - .026f); d = std::min(d, textDist("G", lx + .10f, ly - .62f, .26f) - .024f);
        }
        px[(size_t)y * W + x] = (uint8_t)clampf((.5f - d / .16f) * 255 + .5f, 0, 255);
    } });
    std::string dir = root + "\\symbols"; CreateDirectoryA(dir.c_str(), nullptr); pngWrite(dir + "\\symbols_Mask.png", W, H, 1, px); printf("symbols          %dx%d\n", W, H);
}
