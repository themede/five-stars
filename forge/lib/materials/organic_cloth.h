// Cloth from its own yarns. A weave is two sets of threads and a rule that says
// which one is on top at each crossing; the pattern, the relief and the way it
// wears all follow from that.
#pragma once
#include "organic_tools.h"

namespace materials {
namespace grown {

// Loose fibre over a cloth: `n` hairs from `lo` to `hi` metres long.
inline void fuzz(Swatch& sw, float L, int seed, int n, float lo, float hi, float thin, float strength, const Vec3& pale, const Vec3& dark) {
    Tracer t;
    for (int i = 0; i < n; ++i) {
        const float a = 2*kPi*rnd(i, 1, seed), len = rndIn(i, 2, seed, lo, hi), bend = rndIn(i, 3, seed, -2.6f, 2.6f);
        float x = spreadU(i, seed + 1)*L, y = spreadV(i, seed + 1)*L; std::vector<Vec3> path;
        for (int k = 0; k <= 14; ++k) {
            path.push_back(Vec3(x, y, 0));
            const float b = a + bend*k/14.f + .5f*gn(k*.4f, (float)i, 0, 0, seed + 2);
            x += std::cos(b)*len/14; y += std::sin(b)*len/14;
        }
        const float strong = strength*rndIn(i, 4, seed, .4f, 1.f); const Vec3 c = rnd(i, 5, seed) < .75f ? pale : dark;
        t.line(sw, path, thin, [&](float s, float across, Pixel& q) {
            const float k = strong*(1 - across*across)*sst(0.f, .15f, s/len)*sst(1.f, .75f, s/len);
            q.c = mix(q.c, c, k); q.h += thin*k; });
    }
}

struct Weave {
    int ends = 96, picks = 96;      // threads along x and along y in a tile
    std::function<bool(int, int)> warpOver;     // at end i, pick j
    float warpWide = 1.06f, weftWide = 1.06f;   // thread width over its pitch
    float height = .00016f;         // how high a thread rises, metres
    float slub = .5f;               // unevenness of the yarn, 0..1
    float hairy = .5f;              // fibre standing off the threads
    Vec3 warp = Vec3(.62f,.61f,.60f), weft = Vec3(.66f,.65f,.63f);
    float vary = .06f;              // tone from thread to thread
    float dive = 0;                 // how dark a thread gets where it goes under
    float weftLow = 0;              // the weft pulled in behind the warp, in thread radii
    float worn = 0;                 // crowns rubbed down to the yarn's core
    Vec3 core = Vec3(.80f,.79f,.77f);
    float rough = .84f;
};

inline void weave(Swatch& sw, float L, int seed, const Weave& w) {
    // One thread's own numbers: thick and thin places, paler and darker ones.
    // They run the whole tile and close at the seam.
    struct Thread { float tone; int id; };
    auto threads = [&](int n, int key) {
        std::vector<Thread> t((size_t)n);
        for (int i = 0; i < n; ++i) t[i] = { w.vary*2*(rnd(i, key, seed) - .5f), key*4096 + i };
        // Threads differ from their neighbours, but several pale ones side by
        // side would make a stripe, and stripes both ways a check.
        std::vector<Thread> out = t;
        const int near5 = 5;
        for (int i = 0; i < n; ++i) { float sum = 0; for (int k = -near5; k <= near5; ++k) sum += t[(size_t)wrapi(i + k, n)].tone; out[(size_t)i].tone -= .85f*sum/(2*near5 + 1); }
        return out;
    };
    const std::vector<Thread> warp = threads(w.ends, 1), weft = threads(w.picks, 2);
    std::vector<uint8_t> up((size_t)w.ends*w.picks);
    for (int j = 0; j < w.picks; ++j) for (int i = 0; i < w.ends; ++i) up[(size_t)j*w.ends + i] = w.warpOver(i, j);
    auto over = [&](int i, int j) { return up[(size_t)wrapi(j, w.picks)*w.ends + wrapi(i, w.ends)] != 0; };

    sw.field([&](float px, float py, Pixel& p) {
        const float x = px/L*w.ends, y = py/L*w.picks;
        float best = -9, core = 0; Vec3 c = w.weft*.62f; float r = w.rough, k = 0;
        auto lay = [&](bool isWarp) {
            const int n = isWarp ? w.ends : w.picks, m = isWarp ? w.picks : w.ends;
            const float a = isWarp ? x : y, s = isWarp ? y : x;                       // across, along, in pitches
            const int near0 = (int)std::floor(a);
            for (int q = near0 - 1; q <= near0 + 1; ++q) {
                const int i = wrapi(q, n);
                const Thread& t = (isWarp ? warp : weft)[(size_t)i];
                const float swell = gn(s/m*7, .5f, 7, 0, seed + t.id) + .5f*gn(s/m*23, .5f, 23, 0, seed + t.id + 9);
                const float wide = .5f*(isWarp ? w.warpWide : w.weftWide)*(1 + .17f*w.slub*swell);
                const float off = q + .5f + .10f*w.slub*gn(s/m*11, 1.5f, 11, 0, seed + t.id);
                const float d = (a - off)/wide;
                if (std::fabs(d) >= 1) continue;
                // Up over one crossing, down under the next, straight along a float.
                const float at = s - .5f; const int j = (int)std::floor(at); const float f = at - j;
                auto level = [&](int jj) { return (isWarp ? over(i, jj) : !over(jj, i)) ? 1.f : -1.f; };
                const float z = lerpf(level(j), level(j + 1), sst(.12f, .88f, f));
                const float round = std::sqrt(1 - d*d), h = .50f*z + round*(1 + .10f*w.slub*swell) - (isWarp ? 0.f : w.weftLow);
                if (h <= best) continue;
                best = h;
                // Fibres wind round the thread.
                const float twist = gn(s*1.1f + d*1.5f, d*3.2f + i*5.1f, 0, 0, seed + t.id + 3), strand = gn(s*2.6f + d*3.4f, d*5.5f + i*3.3f, 0, 0, seed + t.id + 4);
                const float tone = 1 + t.tone + w.dive*std::min(0.f, z - .55f) + .08f*w.slub*swell + .085f*twist + .055f*strand - (.16f + (isWarp ? 0.f : .55f*w.weftLow))*(1 - round);
                c = (isWarp ? w.warp : w.weft)*tone; k = isWarp ? 1.f : 0.f;
                core = w.worn*sst(1.02f, 1.60f, h + .22f*twist + .20f*swell)*(isWarp ? 1.f : .4f);
                r = w.rough + .05f*twist + .04f*(1 - round);
                best += .045f*twist + .030f*strand;
            }
        };
        // `twist` may lift a thread a little, so take the higher set last.
        lay(false); lay(true);
        const float u = px/L, v = py/L;
        const float rub = saturate(.65f + .45f*fbUV(u, v, 9, 9, 3, seed + 31));
        p.c = mix(c, w.core, core*rub);
        p.h = w.height*std::max(best, -1.2f); p.r = r - .05f*core; p.k = k;
    });
    // Fibre ends that worked loose: short, fine, every way.
    fuzz(sw, L, seed + 90, (int)(900*w.hairy), .0008f, .0034f, .000022f, .50f, mix(w.weft, w.core, .5f)*1.08f, w.warp*.8f);
}

inline Weave twill(int ends, int picks, int up, int down) {
    Weave w; w.ends = ends; w.picks = picks;
    w.warpOver = [=](int i, int j) { return wrapi(j - i, up + down) < up; };
    return w;
}

// Jeans: blue warp over white weft. Only the skin of the warp takes the dye, so
// rubbed crowns show the white heart, the thick places of a thread first.
inline void drawDenim(Swatch& sw, float L, int seed) {
    Weave w = twill(184, 128, 3, 1);          // 23 by 16 threads to a centimetre: the lines climb steeply
    w.warp = Vec3(.492f,.492f,.494f); w.weft = Vec3(.880f,.877f,.866f); w.core = Vec3(.735f,.735f,.731f);
    w.warpWide = 1.14f; w.weftWide = 1.30f; w.weftLow = .05f; w.dive = .13f; w.slub = .6f; w.vary = .060f; w.worn = knob(pm::tiles::denim, "worn", .34f, 0, 1, "how far the crowns are rubbed white"); w.height = .00017f; w.hairy = .55f; w.rough = .80f;
    weave(sw, L, seed, w);
}
// Duck: heavy plain weave of uneven yarn. Bags, awnings, shoes.
inline void drawCanvas(Swatch& sw, float L, int seed) {
    Weave w; w.ends = 104; w.picks = 92; w.warpOver = [](int i, int j) { return ((i + j) & 1) == 0; };
    w.warp = Vec3(.625f,.612f,.585f); w.weft = Vec3(.660f,.645f,.615f); w.core = Vec3(.74f,.73f,.70f);
    w.slub = 1.25f; w.vary = .075f; w.worn = .30f; w.height = .00020f; w.hairy = .35f; w.rough = .86f;
    weave(sw, L, seed, w);
}
// Herringbone tweed: a twill that turns back every eight ends, dark and light yarn.
inline void drawTweed(Swatch& sw, float L, int seed) {
    Weave w; w.ends = 128; w.picks = 128;
    w.warpOver = [](int i, int j) { const int b = wrapi(i, 32); return wrapi(b < 16 ? j - i : j + i + 1, 4) < 2; };
    w.warp = Vec3(.715f,.705f,.685f); w.weft = Vec3(.435f,.428f,.420f); w.core = Vec3(.70f,.69f,.67f);
    w.warpWide = 1.16f; w.weftWide = 1.16f; w.slub = 1.1f; w.vary = .12f; w.height = .00019f; w.hairy = 2.6f; w.rough = .90f;
    weave(sw, L, seed, w);
    // Coloured flecks are spun into the yarn; here they stay grey for the palette.
    sw.field([&](float x, float y, Pixel& p) {
        const float n = fbUV(x/L, y/L, 150, 190, 2, seed + 55);
        p.c = p.c*(1 + .10f*fbUV(x/L, y/L, 60, 60, 2, seed + 56) + .30f*sst(.45f, .75f, n) - .24f*sst(-.45f, -.75f, n));
    });
}

// Corduroy: pile standing in cords over a plain ground. Each tuft leans its own
// way, the cords bald along the top where they are rubbed.
inline void drawCorduroy(Swatch& sw, float L, int seed) {
    const int cords = 30, tufts = 128;
    sw.field([&](float px, float py, Pixel& p) {
        const float u = px/L, v = py/L;
        const float bow = .10f*fbUV(u, v, 6, 5, 2, seed + 1);
        const float x = u*cords + bow; const int i = wrapi((int)std::floor(x), cords); const float a = (fr(x) - .5f)*2;
        const float wide = .84f + .05f*gn(v*19, i*3.1f, 19, 0, seed + 2), t = a/wide;
        const float dome = std::fabs(t) < 1 ? std::pow(1 - t*t, .38f) : 0;
        // Tufts sit in rows a pick apart and splay a little.
        const float row = v*tufts + .35f*gn(u*cords*2, v*tufts*.5f, cords*2, tufts/2, seed + 3) + .22f*t*t*(rnd(i, 4, seed) < .5f ? 1 : -1);
        const float lean = gn(v*tufts*.5f, i*2.7f + .5f*t, tufts/2, 0, seed + 4), gapRow = sst(.18f, .5f, std::fabs(fr(row) - .5f));
        const float fibre = gn(u*620, v*330, 620, 330, seed + 5) + .6f*gn(u*300, v*512, 300, 512, seed + 6);
        const float brushed = fbUV(u, v, 8, 14, 3, seed + 7);
        const float bald = dome*sst(.55f, .95f, 1 - t*t)*sst(.02f, .55f, fbUV(u, v, 9, 9, 3, seed + 8));
        const float ground = sst(.06f, .0f, dome);
        float tone = lerpf(.60f, 1.04f, sst(0.f, .75f, dome)) + .085f*lean*dome + .075f*brushed*dome + .075f*fibre - .13f*gapRow*dome + .10f*bald;
        tone -= .10f*ground*sst(.2f, .5f, std::fabs(fr(v*200) - .5f));
        p.c = Vec3(.560f,.545f,.525f)*tone;
        p.h = .00062f*dome + .00003f*fibre - .00006f*gapRow*dome + .00005f*lean*dome - .00006f*bald;
        p.r = .87f - .05f*bald + .03f*fibre;
    });
}

// The face of a knit: every loop shows two legs that lean apart into a V, its
// foot tucked behind the loop below, its head behind the one above. Fibres wind
// along the yarn and stay smooth however close the eye comes.
struct Knit {
    int wales = 24, rows = 30;
    float height = .00085f;                 // metres, about two thirds of the yarn's radius
    float thick = .275f;                    // half width of the yarn, in wales
    int plies = 2; float twist = .55f;      // turns of the yarn per row
    Vec3 fibre[3] = { Vec3(.71f,.70f,.688f), Vec3(.87f,.86f,.83f), Vec3(.50f,.497f,.50f) };
    float mixed = 1;                        // how far the fibre colours stand apart, 0..1
    float uneven = .085f;                   // tone from loop to loop
    float rough = .87f;
};
inline void knit(Swatch& sw, float L, int seed, const Knit& k) {
    const float row = L/k.rows, wale = L/k.wales;
    sw.field([&](float px, float py, Pixel& p) {
        const float u = px/L, v = py/L;
        const float x = u*k.wales + .07f*fbUV(u, v, 13, 9, 2, seed + 1), y = v*k.rows + .09f*fbUV(u, v, 9, 13, 2, seed + 2);
        const int i0 = (int)std::floor(x), j0 = (int)std::floor(y);
        float best = -.75f, dh = 0, r = k.rough + .05f; Vec3 c = k.fibre[0]*.50f;
        for (int ii = i0 - 1; ii <= i0 + 1; ++ii) for (int jj = j0 - 1; jj <= j0 + 1; ++jj) {
            const int i = wrapi(ii, k.wales), j = wrapi(jj, k.rows), id = j*k.wales + i;
            const float t = y - jj;                                     // 0 at the foot, 1 at the head
            if (t < -.32f || t > 1.36f) continue;
            const float a = x - ii - .5f - .05f*(rnd(i, j, seed + 3) - .5f), s = std::fabs(a);
            const float axis = .080f + .270f*(t + .10f) - .040f*sq(t - .5f), slope = .27f*wale/row;
            const float wide = k.thick*(1 + .16f*gn(t*.8f, id*1.7f + (a > 0), 0, 0, seed + 4))*std::sqrt(1 + slope*slope);
            const float d = (s - axis)/wide;
            if (std::fabs(d) >= 1) continue;
            const float round = std::sqrt(1 - d*d), rise = 1 - sq((t - .52f)/.62f);
            const float h = .80f*round + .60f*rise;
            if (h <= best) continue;
            best = h;
            const int leg = id*2 + (a > 0); const float hand = a > 0 ? 1.f : -1.f;
            const float ang = 1.15f*std::asin(clampf(d, -1, 1))/kPi;          // round the yarn, half a turn across
            const float turn = t*k.twist + hand*ang + rnd(leg, 1, seed + 5);
            const float ply = std::fabs(fr(turn*k.plies) - .5f)*2;      // 1 in the groove between plies
            const float groove = k.plies > 1 ? sst(.62f, 1.f, ply) : 0;
            const float lay = turn*k.plies*2.8f, run = t*1.1f;
            const float n = gn(run, lay, 0, 0, seed + leg*3 + 6), fine = gn(run*2.3f, lay*2.7f, 0, 0, seed + leg*3 + 7);
            const float light = sst(.10f, .50f, n)*k.mixed, dark = sst(-.16f, -.52f, n)*k.mixed;
            c = mix(mix(k.fibre[0], k.fibre[1], light*.80f), k.fibre[2], dark*.72f);
            c = c*(1 + 2*k.uneven*(rnd(leg, 2, seed + 8) - .5f) + .085f*fine - .15f*groove - .30f*d*d*d*d - .10f*d*d + .05f*std::max(rise, -1.f));
            dh = .030f*fine + .020f*n - .11f*groove; r = k.rough + .04f*fine + .04f*groove;
        }
        p.c = c; p.h = k.height*(best + dh); p.r = r;
    });
}
// The cloth of a T-shirt: fine cotton, one ply, a little lint.
inline void drawJersey(Swatch& sw, float L, int seed) {
    Knit k; k.wales = 56; k.rows = 70; k.height = .00011f; k.plies = 1; k.twist = .8f; k.thick = .280f;
    k.fibre[0] = Vec3(.735f,.728f,.716f); k.fibre[1] = Vec3(.800f,.795f,.785f); k.fibre[2] = Vec3(.640f,.632f,.620f);
    k.mixed = .7f; k.uneven = .035f; k.rough = .87f;
    knit(sw, L, seed, k);
    fuzz(sw, L, seed + 90, 240, .0006f, .0024f, .000018f, .42f, Vec3(.81f,.80f,.79f), Vec3(.60f,.59f,.58f));
}

// A jumper that has been worn: pills where it rubs, long hairs over the loops.
inline void drawWool(Swatch& sw, float L, int seed) {
    Knit k; knit(sw, L, seed, k);
    // Pills: balls of tangled fibre, small, a few of them.
    struct Pill { float x, y, reach, r; int id; };
    std::vector<Pill> pills;
    for (int i = 0; i < 26; ++i) {
        const float r = rndIn(i, 1, seed + 40, .00045f, .00115f);
        pills.push_back({ spreadU(i, seed + 41)*L, spreadV(i, seed + 41)*L, r*1.4f, r, i });
    }
    under::lay(sw, pills, [&](const Pill& b, float dx, float dy, under::Texel& q) {
        const float rag = 1 + .30f*gn(dx*2600 + b.id*7, dy*2600, 0, 0, seed + 42), d = std::sqrt(dx*dx + dy*dy)/(b.r*rag);
        if (d >= 1) return;
        const float n = gn(dx*9000 + b.id*3, dy*9000, 0, 0, seed + 43), t = sst(1.f, .55f, d);
        q.c = mix(q.c, Vec3(.69f,.68f,.665f)*(1 + .22f*n - .20f*d*d), t);
        q.h += b.r*.45f*std::sqrt(1 - d*d) + .00004f*n*t; q.r = lerpf(q.r, .95f, t);
    });
    fuzz(sw, L, seed + 50, 620, .003f, .011f, .000050f, .55f, Vec3(.82f,.81f,.79f), Vec3(.46f,.455f,.45f));
}

// Suede: a felt of cut fibre that keeps the mark of whatever brushed it.
inline void drawSuede(Swatch& sw, float L, int seed) {
    sw.field([&](float px, float py, Pixel& p) {
        const float u = px/L, v = py/L;
        // Which way the nap lies: it turns slowly, and light shows it as tone.
        const float a = fbUV(u, v, 7, 7, 3, seed + 1), b = fbUV(u, v, 7, 7, 3, seed + 2);
        const float brushed = fbUV(u + .02f*a, v + .02f*b, 8, 23, 3, seed + 3);
        const float su = u + .0030f*a, sv = v + .0045f*brushed;
        const float tuft = gn(su*210, sv*120, 210, 120, seed + 4) + .7f*gn(su*430, sv*260, 430, 260, seed + 5);
        const float clump = fbUV(su, sv, 74, 46, 3, seed + 6);
        const float bare = sst(.42f, .80f, fbUV(u, v, 31, 31, 3, seed + 7));       // rubbed smooth and a little darker
        p.c = Vec3(.535f,.515f,.492f)*(1 + .045f*brushed + .080f*tuft + .085f*clump - .075f*bare);
        p.h = .000045f*tuft + .000060f*clump - .000030f*bare;
        p.r = .94f + .03f*tuft - .07f*bare;
    });
    fuzz(sw, L, seed + 90, 700, .0006f, .0020f, .000030f, .38f, Vec3(.63f,.61f,.585f), Vec3(.42f,.40f,.38f));
    under::even(sw, .030f, .8f, 0);
}

} // namespace grown
} // namespace materials
