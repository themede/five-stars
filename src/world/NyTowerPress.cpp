// NyTowerPress.cpp - The Ledgerman, the floors where it is made: the press hall over the
// street, hot metal on the floor above, darkrooms, drawing boards, ninety years of clippings.
#include "NyTowerPaper.h"
#include <cstdio>

namespace pm { namespace nytower {
using namespace nymesh;

namespace {
const Vec3 kPressGreen(.12f, .23f, .20f), kPressDark(.06f, .10f, .09f), kSignal(.66f, .47f, .05f), kSafeRed(1.0f, .07f, .03f);
const char* const kHeads[] = { "BRIDGE TO OPEN AGAIN", "MAYOR DENIES THE GOOSE", "RAIN UNTIL FRIDAY", "TUGS IDLE ON THIRD DAY", "WHO OWNS THE PARK CLOCK", "RENTS UP  TEMPERS TOO", "FERRY FOUND", "A NIGHT ON THE L",
    "ORCHESTRA WALKS OUT", "HOT DOG TAX FAILS", "THE LIFT THAT STAYED", "LARCH PLACE LATE AGAIN", "SNOW BY SUNDAY", "THE MAN WHO SOLD TIME" };
constexpr int kHeadCount = (int)(sizeof kHeads / sizeof kHeads[0]);
}

// ------------------------------------------------------------------ things ---
void frontPage(Mesh& m, const Face& f, float cx, float y, float wide, float d, const char* head, uint32_t seed) {
    Dice g(seed);
    const float a = .5f * wide, high = 1.42f * wide;
    panel(m, f, cx - a, cx + a, y, y + high, d, kNewsprint * g.in(.95f, 1.12f));
    const float x0 = cx - .9f * a, x1 = cx + .9f * a, e = d + .003f;
    float top = y + .96f * high;
    if (g.chance(.4f)) { written(m, f, cx, top - .075f * wide, .075f * wide, 1.5f * a, "THE LEDGERMAN", e, kInk); top -= .11f * wide; }
    written(m, f, cx, top - .105f * wide, .10f * wide, 1.76f * a, head, e, kInk);
    top -= .15f * wide;
    const float col = (x1 - x0) / 4.0f, line = .035f * wide;
    const int at = g.n(3);                                      // the picture lies over two of the four columns
    const float ph = g.in(.28f, .5f) * wide;
    panel(m, f, x0 + col * (float)at, x0 + col * (float)(at + 2) - .02f * wide, top - ph, top, e, Vec3(.24f, .235f, .22f) * g.in(.6f, 1.5f));
    panel(m, f, x0 + col * ((float)at + .3f), x0 + col * ((float)at + g.in(.8f, 1.6f)), top - ph, top - .35f * ph, e + .002f, Vec3(.11f, .11f, .11f));
    for (int c = 0; c < 4; ++c) {
        float yy = top - (c == at || c == at + 1 ? ph + line : 0.0f);
        while (yy > y + .06f * high) {                          // a paragraph is one grey block at this size
            const float h = std::min(g.in(2, 6) * line, yy - y - .05f * high);
            if (h < .4f * line) break;
            panel(m, f, x0 + col * (float)c, x0 + col * (float)(c + 1) - .03f * wide, yy - h, yy, e, kNewsprint * .66f);
            yy -= h + .6f * line;
        }
    }
}
void proofs(Storey& k, const Face& f, float x0, float x1, float y, uint32_t seed) {
    const int n = std::max(1, (int)((x1 - x0) / .56f));
    Dice g(seed + 11u);
    bar(k.part(shifted(f, .5f * (x0 + x1))).of(K::Wood), f, x0, x1, y - .06f, y + .74f, 0, .018f, Vec3(.34f, .24f, .14f), 0);
    for (int i = 0; i < n; ++i) {
        const float c = lerpf(x0, x1, ((float)i + .5f) / (float)n);
        if (g.chance(.12f)) continue;                           // the page that is always late
        Mesh& m = k.part(shifted(f, c)).of(K::Plaster);
        frontPage(m, f, c, y, .47f, .022f, kHeads[g.n(kHeadCount)], seed * 31u + (uint32_t)i);
        ball(m, f.at(c, y + .65f, .03f), Vec3(.012f, .012f, .012f), kRed, 2, 5);
        if (g.chance(.3f)) block(m, f.at(c + g.in(-.1f, .1f), y + g.in(.2f, .45f), .028f), (f.r + kUp * .3f) * .13f, kUp * .006f, f.n * .001f, kRed * 1.3f);     // what the editor thinks of it
    }
}
void typewriter(Storey& k, const Face& f, float x, float y, float d) {
    NyPart& q = k.part(f);
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    crate(m, f, x - .16f, x + .16f, y, y + .10f, d - .20f, d, kInkGreen * .8f, 0);
    block(m, f.at(x, y + .045f, d + .07f), f.r * .15f, normalize(kUp + f.n * .45f) * .012f, normalize(f.n - kUp * .45f) * .075f, kInk * 1.5f);
    for (int i = 0; i < 3; ++i) block(p, f.at(x, y + .082f - .024f * (float)i, d + .02f + .045f * (float)i), f.r * (.13f - .008f * (float)i), kUp * .006f, f.n * .012f, kPaper * .9f);
    rod(m, f.at(x - .20f, y + .125f, d - .12f), f.at(x + .20f, y + .125f, d - .12f), .022f, .022f, kInk * 2, 7);
    for (float s : { 1.0f, -1.0f }) facing(p, f.n * s, f.at(x - .105f, y + .13f, d - .13f + .002f * s), f.at(x + .105f, y + .13f, d - .13f + .002f * s), f.at(x + .105f, y + .33f, d - .19f + .002f * s), f.at(x - .105f, y + .33f, d - .19f + .002f * s), kPaper);
}
void teleprinter(Storey& k, const Face& f, float x) {
    NyPart& q = k.part(shifted(f, x));
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    bar(m, f, x - .32f, x + .32f, .06f, .80f, .10f, .62f, kSage * .9f, kNoFoot);
    bar(m, f, x - .30f, x + .30f, .80f, 1.08f, .10f, .46f, kSage * 1.2f, 0);
    bar(m, f, x - .24f, x + .24f, .80f, .85f, .46f, .60f, kInk * 2, 0);
    for (int i = 0; i < 3; ++i) bar(p, f, x - .20f, x + .20f, .85f, .862f, .475f + .04f * (float)i, .50f + .04f * (float)i, kPaper * .8f, 0);
    // The paper comes up out of the lid, over the back and down into a heap nobody has read.
    const float way[5][2] = { { 1.08f, .32f }, { 1.28f, .27f }, { 1.30f, .17f }, { 1.10f, .06f }, { .10f, .05f } };
    for (int i = 0; i < 4; ++i) for (float s : { 1.0f, -1.0f }) {
        const Vec3 a = f.at(x - .11f, way[i][0], way[i][1]), b = f.at(x + .11f, way[i][0], way[i][1]), c = f.at(x + .11f, way[i + 1][0], way[i + 1][1]), e = f.at(x - .11f, way[i + 1][0], way[i + 1][1]);
        const Vec3 n = normalize(cross(b - a, c - a)) * s;
        facing(p, n, a + n * .001f, b + n * .001f, c + n * .001f, e + n * .001f, kPaper);
    }
    for (int i = 0; i < 6; ++i) bar(p, f, x - .07f, x + .02f + .01f * (float)((i * 5) % 7), 1.11f + .027f * (float)i, 1.118f + .027f * (float)i, .30f, .325f, kInk * 3, 0);
    bar(q.glow, f, x + .24f, x + .27f, 1.02f, 1.05f, .46f, .47f, kNeonGreen * .7f, 0);
    k.solid(f, x - .32f, x + .32f, 0, 1.1f, .05f, .62f, Surface::Metal);
}
void proofPile(Storey& k, const Face& f, float x, float d, int thick) {
    Mesh& m = k.part(shifted(f, x, d)).of(K::Plaster);
    const float h = .12f * (float)thick;
    for (int i = 0; i < thick; ++i) {
        const float e = .012f * (float)((i * 7) % 3), y = .12f * (float)i;
        crate(m, f, x - .20f + e, x + .20f + e, y, y + .112f, d - .15f, d + .15f, kNewsprint * (i & 1 ? .92f : 1.04f), 0);
        crate(m, f, x - .012f + e, x + .012f + e, y - .001f, y + .116f, d - .155f, d + .155f, kInk * 3, 0);
    }
    panel(m, f, x - .15f, x + .15f, h - .055f, h - .03f, d + .152f, kInk * 2);
    k.solid(f, x - .20f, x + .22f, 0, h, d - .15f, d + .15f);
}
void drawingBoard(Storey& k, const Face& f, const char* what, int sheet_) {
    // The board leans away from who draws; the face looks at them.
    NyPart& q = k.part(f);
    Mesh &w = q.of(K::Wood), &p = q.of(K::Plaster), &m = q.of(K::Metal);
    const Vec3 up = normalize(kUp * .62f - f.n * .78f), out = normalize(kUp * .78f + f.n * .62f), c = f.at(0, .98f, -.10f);
    block(w, c, f.r * .56f, up * .40f, out * .014f, kOak * 1.2f);
    block(p, c + out * .017f, f.r * .44f, up * .31f, out * .002f, kPaper * 1.05f);
    for (float e : { -.48f, .48f }) { beam(w, f.at(e, 0, .18f), f.at(e, 1.02f, -.14f), .022f, kOak * .8f); beam(w, f.at(e, 0, -.40f), f.at(e, 1.05f, -.18f), .022f, kOak * .8f); }
    beam(w, f.at(-.48f, .28f, .10f), f.at(.48f, .28f, .10f), .018f, kOak * .8f);
    Dice g((uint32_t)sheet_ * 97u + 5u);
    auto stroke = [&](float x0, float y0, float x1, float y1, const Vec3& col, float t) {
        const Vec3 a = c + f.r * x0 + up * y0 + out * .021f, b = c + f.r * x1 + up * y1 + out * .021f, s = normalizeSafe(cross(b - a, out), up) * t;
        facing(p, out, a - s, b - s, b + s, a + s, col);
    };
    if (sheet_ % 3 == 0) {                                      // four frames of a strip
        for (int i = 0; i < 4; ++i) {
            const float x = -.40f + .20f * (float)i;
            stroke(x, -.10f, x + .18f, -.10f, kInk, .003f); stroke(x, .12f, x + .18f, .12f, kInk, .003f); stroke(x, -.10f, x, .12f, kInk, .003f); stroke(x + .18f, -.10f, x + .18f, .12f, kInk, .003f);
            const float h = g.in(.05f, .12f);
            stroke(x + h, -.08f, x + h, .01f, i & 1 ? kRed : kNavy * 2, .018f); stroke(x + h - .012f, .03f, x + h + .012f, .03f, kSkinTone, .016f);
            stroke(x + .03f, .09f, x + .15f, .09f, kInk * 5, .010f);
        }
    } else if (sheet_ % 3 == 1) {                               // a map
        for (int i = 0; i < 7; ++i) { stroke(-.40f, -.26f + .085f * (float)i, .40f, -.24f + .085f * (float)i + g.in(-.02f, .02f), Vec3(.45f, .42f, .34f), .004f); stroke(-.38f + .125f * (float)i, -.28f, -.38f + .125f * (float)i, .28f, Vec3(.45f, .42f, .34f), .004f); }
        stroke(-.42f, -.05f, .02f, .08f, Vec3(.12f, .30f, .42f), .030f); stroke(.0f, .07f, .42f, .20f, Vec3(.12f, .30f, .42f), .035f); stroke(.10f, -.14f, .16f, -.12f, kRed, .02f);
    } else {                                                    // a page in blue pencil
        stroke(-.30f, .24f, .30f, .24f, kInk, .022f);
        for (int i = 0; i < 3; ++i) stroke(-.22f + .22f * (float)i, -.26f, -.22f + .22f * (float)i, .16f, Vec3(.34f, .50f, .62f), .075f);
        stroke(-.05f, -.02f, .29f, -.02f, Vec3(.20f, .20f, .20f), .10f);
    }
    deskLamp(q, f.at(.46f, 1.22f, -.34f), f.r, kInkGreen * 1.6f);
    rod(m, f.at(.46f, 1.02f, -.34f), f.at(.46f, 1.24f, -.34f), .012f, .012f, kBrass, 5);
    k.solid(f, -.56f, .56f, 0, 1.2f, -.42f, .20f);
    const Face s = shifted(f, 0, .52f);
    chair(k.part(s), turnedBack(s), Seat::Stool, kLeather);
    TowerSpot& t = k.spot(s, 0, 0, FolkAct::SitStool, TowerUse::Work, what, true);
    t.seat = .74f; t.table = 1.0f; t.tableAt = .35f;
}
void lightTable(Storey& k, const Face& f, float wide) {
    NyPart& q = k.part(f);
    const float a = .5f * wide;
    crate(q.of(K::Metal), f, -a, a, .74f, .90f, -.72f, 0, kSlate * 1.6f, 0);
    for (float x : { -a + .06f, a - .06f }) for (float d : { -.66f, -.06f }) beam(q.of(K::Metal), f.at(x, 0, d), f.at(x, .74f, d), .022f, kSteelDark * 1.4f);
    crate(q.glow, f, -a + .05f, a - .05f, .90f, .904f, -.67f, -.05f, kDay * .85f, 0);
    Dice g((uint32_t)(std::fabs(f.o.x) * 19 + std::fabs(f.o.z) * 7) + 3u);
    for (int i = 0; i < (int)(wide * 6); ++i) {                 // strips of film, slides in their mounts
        const float x = g.in(-a + .2f, a - .2f), d = g.in(-.60f, -.12f);
        if (g.chance(.5f)) {
            crate(q.of(K::Plaster), f, x - .14f, x + .14f, .905f, .908f, d - .018f, d + .018f, Vec3(.16f, .07f, .03f), 0);
            for (int n = 0; n < 5; ++n) crate(q.glow, f, x - .13f + .054f * (float)n, x - .085f + .054f * (float)n, .908f, .910f, d - .012f, d + .012f, Vec3(.5f, .25f, .10f) * g.in(.5f, 1.4f), 0);
        } else { crate(q.of(K::Paper), f, x - .03f, x + .03f, .905f, .909f, d - .03f, d + .03f, kPaper, 0); crate(q.glow, f, x - .02f, x + .02f, .909f, .911f, d - .014f, d + .014f, Vec3(g.in(.1f, .6f), g.in(.1f, .5f), g.in(.1f, .6f)), 0); }
    }
    lathe(q.of(K::Metal), f.at(.5f * a, .905f, -.3f), { { .035f, 0 }, { .035f, .05f }, { .028f, .055f }, { 0, .055f } }, kInk * 2, 10);       // the glass one bends over
    k.solid(f, -a, a, 0, .9f, -.72f, 0, Surface::Metal);
}

namespace {
// ---------------------------------------------------------------- the presses ---
// A line of printing units along x, the paper going over from one to the next. Everything
// is under three metres, so the cylinders lie in pairs beside each other, not in a tower.
constexpr float kUnit = 2.0f, kBetween = 1.25f, kCheek = .82f;
void unit(const Den& e, float x, float z, int no) {
    const Face f = e.at(x, z, ToDoor);
    NyPart& q = e.k.part(f);
    Mesh& m = q.of(K::Metal);
    for (float s : { 1.0f, -1.0f }) {
        const Face c = s > 0 ? shifted(f, 0, kCheek) : turnedBack(shifted(f, 0, -kCheek));
        crate(m, c, -.5f * kUnit, .5f * kUnit, 0, .30f, -.04f, .30f, kPressDark, kNoFoot);
        crate(m, c, -.46f * kUnit, .46f * kUnit, .30f, 2.20f, 0, .22f, kPressGreen, 0);
        crate(m, c, -.30f * kUnit, .30f * kUnit, 2.20f, 2.46f, 0, .20f, kPressGreen * 1.15f, 0);
        for (int i = 0; i < 4; ++i) {                            // the bearings, bolts round each
            const Vec3 o = c.at(i & 1 ? .42f : -.42f, i < 2 ? .84f : 1.64f, .22f);
            rod(m, o, o + c.n * .06f, .27f, .25f, kPressDark * 1.7f, 14);
            rod(m, o + c.n * .06f, o + c.n * .11f, .11f, .09f, kChrome, 9);
            for (int b = 0; b < 6; ++b) { const float a = 1.047f * (float)b; ball(m, o + c.n * .065f + (c.r * std::cos(a) + kUp * std::sin(a)) * .19f, Vec3(.02f, .02f, .02f), kSteel, 2, 5); }
        }
        if (s > 0) {
            bar(m, c, -.36f, .36f, 2.24f, 2.42f, .20f, .215f, kSignal, 0);
            char t[12]; std::snprintf(t, sizeof t, "UNIT %d", no);
            written(q.of(K::Plaster), c, 0, 2.27f, .11f, .66f, t, .218f, kInk);
            crate(m, c, .62f, .90f, .95f, 1.42f, .22f, .38f, kZinc, 0);
            for (int b = 0; b < 6; ++b) rod(q.glow, c.at(.69f + .14f * (float)(b % 2), 1.06f + .13f * (float)(b / 2), .38f), c.at(.69f + .14f * (float)(b % 2), 1.06f + .13f * (float)(b / 2), .395f), .026f, .022f, b == 0 ? kNeonRed : b & 1 ? kNeonGreen * .7f : kNeonGold * .8f, 7);
        }
    }
    for (int i = 0; i < 4; ++i) {                                // the cylinders themselves, seen from the ends
        const Vec3 o = f.at(i & 1 ? .42f : -.42f, i < 2 ? .84f : 1.64f, 0);
        rod(m, o - f.n * kCheek, o + f.n * kCheek, .36f, .36f, i == 0 || i == 3 ? kZinc : kInk * 2.4f, 18);
    }
    for (float y : { 1.24f, 2.12f }) rod(m, f.at(0, y, -kCheek), f.at(0, y, kCheek), .10f, .10f, kChrome, 9);
    for (float s : { -.84f, .84f }) block(m, f.at(s, 1.24f, 0), f.r * .11f, kUp * .10f, f.n * kCheek, kPressDark * 1.6f);        // ink
    e.k.solid(f, -.5f * kUnit, .5f * kUnit, 0, 2.45f, -kCheek - .3f, kCheek + .3f, Surface::Metal);
}
void web(const Den& e, float z, const std::vector<std::pair<float, float>>& way) {       // x, y of the paper, from the side
    for (size_t i = 0; i + 1 < way.size(); ++i) {
        const Vec3 a = e.p(way[i].first, way[i].second, z), b = e.p(way[i + 1].first, way[i + 1].second, z), s = e.f.n * .66f;
        const Vec3 n = normalize(cross(b - a, s));
        Mesh& m = e.k.part(Face{ (a + b) * .5f, e.f.r, e.f.n, 0 }).of(K::Plaster);
        for (float o : { 1.0f, -1.0f }) facing(m, n * o, a - s + n * (.002f * o), a + s + n * (.002f * o), b + s + n * (.002f * o), b - s + n * (.002f * o), kNewsprint * (o > 0 ? 1.05f : .92f));
        if (std::fabs(b.y - a.y) < .1f)                          // print shows on what has been through a unit
            for (float c : { -.42f, -.14f, .14f, .42f }) facing(m, n, a + e.f.n * (c - .11f) + n * .004f, a + e.f.n * (c + .11f) + n * .004f, b + e.f.n * (c + .11f) + n * .004f, b + e.f.n * (c - .11f) + n * .004f, kNewsprint * .72f);
    }
}
void reel(Mesh& m, Mesh& core, const Vec3& c, const Vec3& axis, float r) {
    rod(m, c - axis * .66f, c + axis * .66f, r, r, kNewsprint, 20);
    rod(core, c - axis * .67f, c + axis * .67f, .07f, .07f, kCard * .7f, 9);
}
// Reels, `n` units and a folder: from x to x + pressLong(n).
float pressLong(int n) { return 2.2f + (float)n * (kUnit + kBetween) + 1.9f; }
void pressLine(const Den& e, float x, float z, int n, int first) {
    const Face f = e.at(x + 1.0f, z, ToDoor);
    NyPart& q = e.k.part(f);
    Mesh& m = q.of(K::Metal);
    for (float s : { -1.0f, 1.0f }) {                            // the stand the paper unrolls from, a full reel waiting above
        const Face c = shifted(f, 0, s * .80f);
        for (float o : { -.62f, .62f }) beam(m, c.at(o, 0, 0), c.at(0, 1.5f, 0), .05f, kPressGreen * 1.3f);
        crate(m, c, -.70f, .70f, 0, .10f, -.09f, .09f, kPressDark, kNoFoot);
        crate(m, c, -.10f, .10f, .5f, 2.3f, -.05f, .05f, kPressGreen * 1.2f, 0);
    }
    reel(q.of(K::Plaster), q.of(K::Wood), f.at(0, .68f, 0), f.n, .55f);
    reel(q.of(K::Plaster), q.of(K::Wood), f.at(0, 1.86f, 0), f.n, .50f);
    e.k.solid(f, -.72f, .72f, 0, 2.3f, -.90f, .90f, Surface::Default);
    std::vector<std::pair<float, float>> way{ { x + 1.5f, .70f } };
    float u = x + 2.2f + .5f * kUnit;
    for (int i = 0; i < n; ++i) {
        unit(e, u, z, first + i);
        way.push_back({ u - .5f * kUnit, i ? 2.52f : 1.24f }); way.push_back({ u, i ? 2.52f : 1.24f }); way.push_back({ u, 2.62f });
        u += kUnit + kBetween;
    }
    const float fx = u - .5f * kUnit + .75f;
    way.push_back({ fx, 2.62f });
    web(e, z, way);
    // The folder: the paper goes down over a cone of steel and comes out as newspapers.
    const Face o = e.at(fx, z, ToDoor);
    NyPart& t = e.k.part(o);
    Mesh& s = t.of(K::Metal);
    for (float c : { -.78f, .78f }) { crate(s, o, -.72f, .72f, 0, 1.62f, c - .12f, c + .12f, kPressGreen, kNoFoot); crate(s, o, -.10f, .10f, 1.62f, 2.72f, c - .06f, c + .06f, kPressGreen * 1.2f, 0); }
    for (float c : { 1.0f, -1.0f }) tri(s, o.r * c, o.at(.01f * c, 2.6f, .66f), o.at(.01f * c, 2.6f, -.66f), o.at(.01f * c, 1.45f, 0), kChrome);
    for (float y : { .55f, 1.10f }) rod(s, o.at(0, y, -.72f), o.at(0, y, .72f), .30f, .30f, kZinc * .8f, 16);
    crate(s, o, .72f, 1.55f, .72f, .78f, -.42f, .42f, kSteel, 0);
    crate(s, o, 1.40f, 1.50f, 0, .72f, -.36f, .36f, kPressDark, kNoFoot);
    for (int i = 0; i < 8; ++i) crate(t.of(K::Plaster), o, .74f + .09f * (float)i, .98f + .09f * (float)i, .785f + .012f * (float)i, .80f + .012f * (float)i, -.18f, .18f, i & 1 ? kNewsprint : kNewsprint * .88f, 0);
    e.k.solid(o, -.72f, 1.55f, 0, 1.62f, -.90f, .90f, Surface::Metal);
}
// Papers hanging from a chain under the ceiling, from one point of the hall to another.
void chain(const Den& e, const std::vector<Vec3>& way) {        // x, height, z
    float left = .1f;
    for (size_t i = 0; i + 1 < way.size(); ++i) {
        const Vec3 a = e.p(way[i].x, way[i].y, way[i].z), b = e.p(way[i + 1].x, way[i + 1].y, way[i + 1].z), v = b - a, d = normalize(v);
        const Vec3 s = normalizeSafe(cross(kUp, d), e.f.n);
        const float len = length(v);
        for (float o : { -.17f, .17f }) for (float t = 0; t < len - .01f; t += 6.0f) beam(e.k.part(Face{ a + d * t, s, d, 0 }).of(K::Brushed), a + d * t + s * o, a + d * std::min(len, t + 6.0f) + s * o, .018f, kSteel);
        for (; left < len; left += .30f) {
            const Vec3 c = a + d * left - kUp * .02f, h = s * .15f, low = kUp * -.24f - d * .10f, n = normalize(cross(h, low));
            Mesh& m = e.k.part(Face{ c, s, d, 0 }).of(K::Plaster);
            for (float o : { 1.0f, -1.0f }) facing(m, n * o, c - h + n * (.004f * o), c + h + n * (.004f * o), c + h + low + n * (.004f * o), c - h + low + n * (.004f * o), kNewsprint * (o > 0 ? 1.0f : .86f));
        }
        left -= len;
    }
}
void console(const Den& e, float x, float z) {
    const Face f = e.at(x, z, ToDoor);                            // who runs it stands on the door's side and sees the presses
    NyPart& q = e.k.part(f);
    crate(q.of(K::Metal), f, -1.1f, 1.1f, 0, .84f, -.30f, .30f, kPressGreen * 1.4f, kNoFoot);
    const Vec3 up = normalize(kUp * .4f - f.n), n = normalize(kUp + f.n * .4f), o = f.at(0, .87f, .28f);
    block(q.of(K::ZincSheet), o + up * .30f, f.r * 1.1f, up * .30f, n * .016f, kZinc);
    Dice g(9);
    for (int i = 0; i < 18; ++i) {
        const Vec3 c = o + f.r * (-1.0f + .10f * (float)i) + n * .016f;
        rod(q.glow, c + up * .50f, c + up * .50f + n * .012f, .020f, .016f, g.chance(.7f) ? kNeonGreen * .7f : kNeonGold * .8f, 6);
        block(q.of(K::Moulded), c + up * g.in(.12f, .34f) + n * .014f, f.r * .018f, up * .026f, n * .014f, i % 6 == 0 ? kRed : kInk * 2.5f);
    }
    rod(q.of(K::Moulded), o + f.r * .92f + up * .2f + n * .016f, o + f.r * .92f + up * .2f + n * .07f, .065f, .06f, kRed * 1.3f, 12);
    e.k.solid(f, -1.1f, 1.1f, 0, 1.05f, -.34f, .32f, Surface::Metal);
    e.k.act(f, .75f, .75f, TowerAct::Press, "Start the presses", 0, .9f);
    at(e.k.spot(f, -.5f, .72f, FolkAct::Counter, TowerUse::Work, "pressman", true), 21, 5, .95f);
}

void presses(const Den& e) {
    const int n = (int)((e.w - 5.0f - pressLong(0)) / (kUnit + kBetween));
    const float x = 3.0f, back = e.d - 2.7f, fore = back - 5.4f;
    pressLine(e, x, back, n, 1);
    pressLine(e, x, fore, n, n + 1);
    // Between the two lines a gangway one step above the oil, stairs at both ends.
    const float z = .5f * (back + fore), high = .72f, x0 = x + 2.4f, x1 = x + pressLong(n) - 2.6f;
    const Face g = e.at(.5f * (x0 + x1), z, ToDoor);
    const float half = .5f * (x1 - x0);
    for (float a = -half; a < half - .1f; a += 4.0f) {
        const float b = std::min(half, a + 4.0f);
        NyPart& q = e.k.part(shifted(g, .5f * (a + b)));
        crate(q.of(K::Metal), g, a, b, high - .05f, high, -.68f, .68f, kSteelDark * 1.7f, 0);
        for (float i = a + .2f; i < b; i += .25f) crate(q.of(K::Metal), g, i, i + .03f, high, high + .006f, -.66f, .66f, kSteelDark * 2.6f, 0);
        for (float d : { -.60f, .60f }) crate(q.of(K::Metal), g, a + .02f, a + .10f, 0, high - .05f, d - .04f, d + .04f, kPressDark * 1.6f, kNoFoot);
        for (float d : { -.65f, .65f }) railing(e.k.w.h, g.at(a, high, d), g.at(b, high, d), .95f, nya::Rail::Cable);
    }
    e.k.solid(g, -half, half, 0, high, -.68f, .68f, Surface::Metal);
    steps(e.k.w, e.at(x0 - .28f * 4, z, ToRight), 1.2f, high, .28f, kSteelDark * 1.7f, kSteelDark, 0, nya::Rail::Cable);
    steps(e.k.w, e.at(x1 + .28f * 4, z, ToLeft), 1.2f, high, .28f, kSteelDark * 1.7f, kSteelDark, 0, nya::Rail::Cable);
    for (float a : { -.45f, .2f, .6f }) at(e.k.spot(shifted(g, a * half, 0, high), 0, .1f, a < 0 ? FolkAct::Lean : FolkAct::OnHips, TowerUse::Work, "pressman"), 21, 5);
    e.k.act(shifted(g, 0, 0, high), 0, .25f, TowerAct::Read, "Read a page as it goes by", 20, 1.0f);
    // The chains: up from both folders, along the back, through the wall to the bundlers.
    const float fx = x + pressLong(n) - .3f;
    chain(e, { { fx, .95f, fore }, { fx + .25f, 2.72f, fore }, { fx + .25f, 2.78f, back - 1.0f }, { fx + .25f, 2.78f, back + .6f }, { e.w + .1f, 2.78f, back + .6f } });
    chain(e, { { fx, .95f, back }, { fx - .1f, 2.78f, back }, { fx - .1f, 2.78f, back + .95f }, { e.w + .1f, 2.78f, back + .95f } });
    const float cz = 2.7f;
    console(e, .5f * e.w, cz);
    // Behind this line one keeps one's hat.
    Mesh& p = e.k.part(e.at(.5f * e.w, 4.0f, ToDoor)).of(K::Plaster);
    for (float a = x; a < x + pressLong(n); a += .8f) facing(p, kUp, e.p(a, .006f, fore - 1.65f), e.p(a + .45f, .006f, fore - 1.65f), e.p(a + .45f, .006f, fore - 1.55f), e.p(a, .006f, fore - 1.55f), kSignal);
    // Plates on their pegs beside the doors: tomorrow, the wrong way round, in zinc.
    const Face w = e.front();
    for (int i = 0; i < 9; ++i) {
        const float a = .5f * w.len - 2.7f + .66f * (float)i;
        NyPart& q = e.k.part(shifted(w, a));
        crate(q.of(K::Chrome), w, a - .27f, a + .27f, 1.05f, 1.86f, .04f, .055f, kChrome, 0);
        for (int l = 0; l < 6; ++l) panel(q.of(K::Plaster), w, a - .02f - .035f * (float)((l * 3 + i) % 6), a + .22f, 1.13f + .1f * (float)l, 1.17f + .1f * (float)l, .058f, kZinc * .5f);
    }
    e.k.act(w, .5f * w.len - 1.4f, .8f, TowerAct::Read, "Read a plate backwards", 21, .8f);
    named(e.k.part(shifted(w, .5f * w.len)).of(K::Plaster), w, .5f * w.len, 2.25f, .24f, 7, "SIXTY THOUSAND AN HOUR", .02f, kPressGreen * 1.8f);
    clockOn(e.k.w, w, .5f * w.len + 4.6f, 2.3f, .24f);
    for (float a : { .08f, .9f }) extinguisher(e.k.w, w, a * w.len);
    at(e.k.spot(e.at(x + pressLong(n) + .3f, fore - 1.3f, ToFar), 0, 0, FolkAct::Paper, TowerUse::Work, "foreman"), 20, 4);
    at(e.k.spot(e.at(x + 1.0f, fore - 1.4f, ToFar), 0, 0, FolkAct::Bags, TowerUse::Work, "reel hand"), 21, 5);
    e.troughs(3.4f, 95);
}
void bundling(const Den& e) {                                   // the chains come in over the door's wall and end over the rollers
    const float z = .56f * e.d;
    const Face t = e.at(.5f * e.w, z, ToDoor);
    NyPart& q = e.k.part(t);
    Mesh& m = q.of(K::Metal);
    const float a = std::min(4.4f, .5f * e.w - 1.4f);
    for (float d : { -.42f, .42f }) crate(m, t, -a, a, .78f, .90f, d - .03f, d + .03f, kSteel, 0);
    for (float x = -a + .1f; x < a; x += .18f) rod(m, t.at(x, .86f, -.40f), t.at(x, .86f, .40f), .035f, .035f, kChrome, 7);
    for (float x = -a + .1f; x < a; x += 1.5f) for (float d : { -.40f, .40f }) crate(m, t, x - .03f, x + .03f, 0, .78f, d - .03f, d + .03f, kSteelDark, kNoFoot);
    // The machine that ties: an arch over the rollers.
    for (float d : { -.52f, .52f }) crate(m, t, -.22f, .22f, 0, 1.55f, d - .07f, d + .07f, kSignal, kNoFoot);
    crate(m, t, -.22f, .22f, 1.40f, 1.62f, -.59f, .59f, kSignal, 0);
    for (int i = 0; i < 7; ++i) {
        const float x = -a + .5f + (2 * a - 1) * (float)i / 6.0f;
        if (std::fabs(x) < .45f) continue;
        for (int h = 0; h < 2 + i % 2; ++h) crate(q.of(K::Plaster), t, x - .20f, x + .20f, .90f + .12f * (float)h, 1.01f + .12f * (float)h, -.15f, .15f, kNewsprint * (h & 1 ? .92f : 1.03f), 0);
    }
    e.k.solid(t, -a, a, 0, 1.0f, -.6f, .6f, Surface::Metal);
    for (float x : { -.7f, -.2f, .55f }) at(e.k.spot(t, x * a, .92f, x < 0 ? FolkAct::Counter : FolkAct::Shelf, TowerUse::Work, "bundler", true), 22, 5, .9f);
    e.k.act(t, .35f * a, .95f, TowerAct::Sort, "Tie the bundles", 3, 1.0f);
    const Face w = e.farWall();
    for (float x = .8f; x < w.len - .8f; x += .62f) if (e.k.g.chance(.7f)) proofPile(e.k, w, x, .35f, 3 + e.k.g.n(6));
    for (float x : { .26f, .74f }) {
        const Face c = e.at(x * e.w, .5f * (z + e.d) - .2f, ToDoor);
        trolley(e.k.w, c, kSignal, 2);
        at(e.k.spot(c, .9f, 0, FolkAct::Bags, TowerUse::Work, "porter"), 22, 6);
    }
    signOver(e.k.w, w, .5f * w.len, 2.35f, .16f, "NORTH    HARBOUR    ISLANDS", kPressDark, kPaper);
    e.troughs(3.0f, 90);
}
void reelStore(const Den& e) {
    const Face f = e.farWall();
    // Reels on their sides, two high, chocked; one waits on its cradle for the next night.
    const int n = std::max(2, (int)((f.len - 1.2f) / 1.24f));
    for (int i = 0; i < n; ++i) for (int h = 0; h < 2; ++h) {
        if (h && i == n - 1) continue;
        const Vec3 c = f.at(.9f + 1.2f * (float)i + .60f * (float)h, .60f + 1.03f * (float)h, .75f);
        NyPart& q = e.k.part(Face{ c, f.r, f.n, 0 });
        reel(q.of(K::Plaster), q.of(K::Wood), c, f.n, .59f);
        rod(q.of(K::Wood), c + f.n * .1f, c + f.n * .3f, .597f, .597f, kCard, 20);
    }
    e.k.solid(f, .3f, .3f + 1.2f * (float)n, 0, 2.2f, .08f, 1.42f);
    const Face c = e.at(.5f * e.w, 2.9f, ToRight);
    NyPart& q = e.k.part(c);
    crate(q.of(K::Metal), c, -.7f, .7f, .10f, .22f, -.5f, .5f, kSignal, 0);
    for (float x : { -.55f, .55f }) for (float d : { -.4f, .4f }) rod(q.of(K::Metal), c.at(x, .08f, d - .04f), c.at(x, .08f, d + .04f), .08f, .08f, kRubber, 8);
    reel(q.of(K::Plaster), q.of(K::Wood), c.at(0, .80f, 0), c.r, .57f);
    e.k.solid(c, -.7f, .7f, 0, 1.4f, -.58f, .58f);
    at(e.k.spot(c, .4f, 1.0f, FolkAct::OnHips, TowerUse::Work, "reel hand", true), 20, 5);
    signOver(e.k.w, f, .5f * f.len, 2.55f, .12f, "ONE TON EACH  MIND THE FEET", kSignal, kInk);
    e.troughs(3.2f, 80);
}
void inkStore(const Den& e) {
    const Face f = e.farWall(), s = e.right();
    static const Vec3 col[4] = { { .10f, .10f, .11f }, { .05f, .25f, .45f }, { .50f, .06f, .25f }, { .66f, .47f, .05f } };
    const int n = std::max(2, (int)((f.len - .8f) / .68f));
    for (int i = 0; i < n; ++i) {
        const Vec3 o = f.at(.7f + .68f * (float)i, 0, .42f);
        lathe(e.k.part(Face{ o, f.r, f.n, 0 }).of(K::Metal), o, { { .29f, 0 }, { .305f, .03f }, { .29f, .06f }, { .29f, .44f }, { .305f, .47f }, { .29f, .5f }, { .29f, .87f }, { 0, .86f } }, col[i % 4], 14);
    }
    e.k.solid(f, .4f, .42f + .68f * (float)n, 0, .88f, .10f, .74f, Surface::Metal);
    rack(e.k, s, .9f, s.len - 1.4f, 1.9f, .45f, 3);
    named(e.k.part(f).of(K::Plaster), f, .5f * f.len, 1.6f, .22f, f.len - 1, "INK  NOT COFFEE", .02f, kSignal);
    const Face b = shifted(e.left(), .5f * e.d, .75f);
    lathe(e.k.part(b).of(K::ZincSheet), b.o, { { .30f, 0 }, { .34f, .60f }, { .32f, .60f }, { .30f, .40f }, { 0, .40f } }, kZinc, 14);
    rod(e.k.part(b).of(K::Wood), b.at(.1f, .35f, .05f), b.at(.32f, 1.25f, .1f), .02f, .02f, kOak, 6);
    e.k.solid(b, -.32f, .32f, 0, .6f, -.32f, .32f, Surface::Metal);
    at(e.k.spot(b, .05f, .72f, FolkAct::Cook, TowerUse::Work, "ink mixer", true), 18, 2, .6f);
    e.troughs(3, 70);
}
void bench_(const Den& e) {                                     // the machinists: a vice, a lathe, the piece that broke last night
    const Face f = e.farWall();
    buffet(e.k.w, shifted(f, 0, .75f), .4f, f.len - .4f, .88f, .70f, K::Wood, kOak * .8f, kOak * .6f, 4);
    NyPart& q = e.k.part(shifted(f, .5f * f.len));
    Mesh& m = q.of(K::Metal);
    for (float x : { .25f, .7f }) { crate(m, f, x * f.len - .08f, x * f.len + .08f, .88f, 1.04f, .48f, .72f, kNavy * 2, 0); rod(m, f.at(x * f.len, .96f, .72f), f.at(x * f.len, .96f, .98f), .018f, .018f, kChrome, 6); }
    crate(q.of(K::Wood), f, .5f, f.len - .5f, 1.25f, 2.05f, 0, .02f, kSage, 0);
    for (int i = 0; i < 12; ++i) { const float x = .8f + (f.len - 1.6f) * (float)i / 11.0f, h = .16f + .05f * (float)((i * 3) % 5); beam(m, f.at(x, 1.95f, .04f), f.at(x, 1.95f - h, .04f), .012f + .006f * (float)(i % 3), i % 4 ? kSteel : kRed); if (i % 2) ball(m, f.at(x, 1.95f - h, .04f), Vec3(.03f, .035f, .015f), kSteel, 3, 7); }
    const Face g = e.at(.5f * e.w, .5f * e.d - .3f, ToDoor);
    NyPart& t = e.k.part(g);
    crate(t.of(K::Metal), g, -.8f, .8f, .55f, .62f, -.4f, .4f, kSteelDark * 1.5f, 0);
    for (float x : { -.7f, .7f }) for (float d : { -.32f, .32f }) beam(t.of(K::Metal), g.at(x, 0, d), g.at(x, .55f, d), .03f, kSteelDark);
    rod(t.of(K::ZincSheet), g.at(-.75f, .92f, 0), g.at(.75f, .92f, 0), .28f, .28f, kZinc, 18);
    for (float x : { -.9f, .75f }) rod(t.of(K::Chrome), g.at(x, .92f, 0), g.at(x + .15f, .92f, 0), .07f, .07f, kChrome, 9);
    e.k.solid(g, -.9f, .9f, 0, 1.2f, -.4f, .4f, Surface::Metal);
    at(e.k.spot(g, 0, .75f, FolkAct::Wipe, TowerUse::Work, "machinist", true), 12, 21, .9f);
    at(e.k.spot(f, .25f * f.len, 1.12f, FolkAct::Counter, TowerUse::Work, "machinist", true), 8, 17, .88f);
    e.troughs(3, 80);
}
void foreman(const Den& e) {
    OfficeLook o; o.desk = Desk::Steel; o.what = "night foreman"; o.from = 19; o.to = 4; o.screen = false;
    privateOffice(e.k, e.room, e.sun, e.way, o);
}
void compressors(const Den& e) { plantRoom(e.k, e.room, e.way); }

// ------------------------------------------------------------- hot metal ---
// A machine that casts a line of type at a time: a keyboard, a magazine leaning over it,
// a pot of metal at its side that is never let go cold.
void lineCaster(Storey& k, const Face& f, bool worked) {
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Metal);
    crate(m, f, -.55f, .62f, 0, .16f, -1.15f, -.10f, kInk * 2, kNoFoot);
    crate(m, f, -.42f, .30f, .16f, 1.05f, -.95f, -.30f, kInk * 2.8f, 0);
    crate(m, f, .34f, .60f, .16f, 1.45f, -.90f, -.55f, kPressDark * 1.6f, 0);
    const Vec3 up = normalize(kUp * .75f - f.n * .66f), out = normalize(kUp * .66f + f.n * .75f);
    block(m, f.at(-.06f, 1.55f, -.62f), f.r * .40f, up * .46f, out * .05f, kBrass * .9f);           // the magazine
    for (int i = 0; i < 9; ++i) block(m, f.at(-.40f + .085f * (float)i, 1.55f, -.62f) + out * .055f, f.r * .008f, up * .42f, out * .006f, kBrass * .5f);
    rod(m, f.at(.46f, 1.10f, -.55f), f.at(.46f, 1.10f, -.38f), .28f, .28f, kInk * 3, 16);               // the wheel of cams
    block(m, f.at(-.10f, .84f, -.16f), f.r * .26f, normalize(kUp + f.n * .5f) * .02f, normalize(f.n - kUp * .5f) * .13f, kInk * 1.6f);
    for (int r = 0; r < 4; ++r) for (int c = 0; c < 3; ++c) block(q.of(K::Paper), f.at(-.27f + .17f * (float)c, .905f - .032f * (float)r, -.24f + .055f * (float)r), f.r * .07f, kUp * .007f, f.n * .014f, c == 1 ? kPaper : c ? Vec3(.10f, .20f, .40f) : kInk * 3);
    lathe(m, f.at(.82f, .55f, -.75f), { { .12f, 0 }, { .19f, .10f }, { .20f, .34f }, { .17f, .34f }, { .16f, .30f } }, kIron * 2.5f, 12);
    lathe(q.glow, f.at(.82f, .85f, -.75f), { { .16f, 0 }, { 0, .002f } }, Vec3(.75f, .42f, .20f), 12);
    beam(m, f.at(.82f, 0, -.75f), f.at(.82f, .56f, -.75f), .05f, kIron * 2);
    crate(m, f, -.72f, -.44f, .70f, .73f, -.55f, -.15f, kSteel, 0);                                     // the slugs come out here, too hot to hold
    for (int i = 0; i < 7; ++i) crate(m, f, -.70f, -.50f, .73f, .755f, -.50f + .04f * (float)i, -.475f + .04f * (float)i, kChrome, 0);
    papers(q.of(K::Plaster), shifted(f, 0, 0, 1.0f), -.05f, .05f, -.34f, 1, 5);
    k.solid(f, -.70f, 1.0f, 0, 1.6f, -1.15f, -.14f, Surface::Metal);
    const Face s = shifted(f, -.08f, .42f);
    chair(k.part(s), turnedBack(s), Seat::Slat, kOak);
    if (worked) { TowerSpot& t = k.spot(s, 0, 0, FolkAct::SitType, TowerUse::Work, "compositor", true); t.table = .86f; t.tableAt = .35f; t.from = 14; t.to = 23; }
    else k.act(s, 0, .30f, TowerAct::Write, "Set a line in hot metal", kStoryCity + 20, .8f);
}
void stone(Storey& k, const Face& f, float wide, bool worked) {   // the steel table where a page is locked up
    NyPart& q = k.part(f);
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    const float a = .5f * wide;
    crate(m, f, -a, a, .92f, 1.0f, -.50f, .50f, kZinc, 0);
    crate(m, f, -a + .1f, a - .1f, .10f, .92f, -.42f, .42f, kPressDark * 1.6f, 0);
    for (int i = 0; i < (int)(wide / .45f); ++i) bar(m, shifted(f, 0, .42f), -a + .16f + .44f * (float)i, -a + .54f + .44f * (float)i, .2f, .84f, 0, .02f, kPressDark * 2.2f, 0);
    const int n = std::max(1, (int)(wide / .72f));
    for (int i = 0; i < n; ++i) {
        const float x = -a + wide * ((float)i + .5f) / (float)n;
        crate(m, f, x - .27f, x + .27f, 1.0f, 1.025f, -.38f, .38f, kIron * 2.5f, 0);
        for (int c = 0; c < 4; ++c) for (int r = 0; r < 3; ++r) if ((c * 5 + r * 3 + i) % 7) crate(m, f, x - .24f + .122f * (float)c, x - .13f + .122f * (float)c, 1.025f, 1.034f, -.34f + .23f * (float)r, -.14f + .23f * (float)r, (c + r + i) % 4 ? kZinc * 1.25f : kBrass, 0);
    }
    lathe(q.of(K::Wood), f.at(a - .2f, 1.0f, .3f), { { .05f, 0 }, { .05f, .10f }, { 0, .10f } }, kOak, 9);
    papers(p, f, -a + .25f, 1.0f, -.42f, 3, 41);
    k.solid(f, -a, a, 0, 1.03f, -.5f, .5f, Surface::Metal);
    if (worked) for (float s : { -.45f, .45f }) at(k.spot(f, s * a, .82f, FolkAct::Counter, TowerUse::Work, "compositor", true), 15, 24, 1.0f);
}
void typeCases(Storey& k, const Face& f, float x0, float x1) {     // drawers of letters, two of them open on the slope
    const int n = std::max(1, (int)((x1 - x0) / .92f));
    for (int i = 0; i < n; ++i) {
        const float a = x0 + (x1 - x0) * (float)i / (float)n, b = x0 + (x1 - x0) * (float)(i + 1) / (float)n;
        NyPart& q = k.part(shifted(f, a));
        Mesh& w = q.of(K::Wood);
        bar(w, f, a + .01f, b - .01f, 0, 1.0f, .02f, .60f, kOak * .8f, kNoFoot);
        for (int r = 0; r < 10; ++r) { bar(w, f, a + .04f, b - .04f, .10f + .088f * (float)r, .175f + .088f * (float)r, .60f, .615f, kOak * 1.15f, 0); bar(q.of(K::Bronze), f, .5f * (a + b) - .05f, .5f * (a + b) + .05f, .125f + .088f * (float)r, .145f + .088f * (float)r, .615f, .63f, kBrass, 0); }
        const Vec3 up = normalize(kUp * .5f - f.n), out = normalize(kUp + f.n * .5f), c = f.at(.5f * (a + b), 1.16f, .32f);
        block(w, c, f.r * (.5f * (b - a) - .03f), up * .30f, out * .02f, kOak);
        for (int r = 0; r < 4; ++r) for (int s = 0; s < 7; ++s) block(q.of(K::ZincSheet), c + f.r * ((b - a - .12f) * (((float)s + .5f) / 7.0f - .5f)) + up * (-.22f + .145f * (float)r) + out * .021f, f.r * .046f, up * .055f, out * .003f, kZinc * (.5f + .1f * (float)((r * 3 + s * 5) % 6)));
    }
    k.solid(f, x0, x1, 0, 1.3f, 0, .62f);
}
void compositors(const Den& e) {
    // Casters along the windows in two ranks, stones in the middle, proofs on the door's wall.
    const int n = std::min(12, (int)((e.w - 3.0f) / 2.35f));
    for (int i = 0; i < n; ++i) lineCaster(e.k, e.at(1.9f + (e.w - 3.6f) * ((float)i + .5f) / (float)n, e.d - 1.75f, ToDoor), i != n / 2);
    if (e.d > 14) for (int i = 0; i < n; i += 2) lineCaster(e.k, e.at(1.9f + (e.w - 3.6f) * ((float)i + 1.0f) / (float)n, e.d - 5.0f, ToDoor), true);
    const int s = std::max(3, (int)((e.w - 6) / 6.0f));
    for (int i = 0; i < s; ++i) stone(e.k, e.at(3.4f + (e.w - 6.8f) * (float)i / (float)(s - 1), 4.8f, ToDoor), 2.8f, i % 3 != 1);
    e.k.act(e.at(3.4f + (e.w - 6.8f) / (float)(s - 1), 4.8f, ToDoor), 0, .85f, TowerAct::Write, "Cut a story to fit the page", kStoryCity + 21, 1.0f);
    const Face w = e.front();
    proofs(e.k, w, .5f * w.len - 4.4f, .5f * w.len + 4.4f, 1.15f, 31);
    clockOn(e.k.w, w, .5f * w.len, 2.35f, .28f);
    typeCases(e.k, w, 1.6f, .5f * w.len - 9.0f);
    typeCases(e.k, w, .5f * w.len + 9.0f, w.len - 1.6f);
    at(e.k.spot(e.at(.5f * e.w, 6.6f, ToDoor), 0, 0, FolkAct::ArmsFolded, TowerUse::Work, "head printer"), 15, 24);
    e.troughs(3.4f, 95);
}
void foundry(const Den& e) {                                    // a page in paper pulp becomes half a cylinder of lead
    const Face f = e.farWall();
    NyPart& q = e.k.part(shifted(f, .5f * f.len));
    Mesh& m = q.of(K::Metal);
    const float x = .5f * f.len;
    lathe(m, f.at(x, 0, 1.0f), { { .72f, 0 }, { .74f, .8f }, { .66f, .92f }, { .58f, .92f }, { .55f, .84f } }, kIron * 2.4f, 18);
    lathe(q.glow, f.at(x, .85f, 1.0f), { { .56f, 0 }, { 0, .004f } }, Vec3(.95f, .45f, .16f), 18);
    lathe(m, f.at(x, 1.75f, 1.0f), { { .80f, 0 }, { .22f, .5f }, { .20f, e.high() - 1.8f } }, kZinc * .8f, 14);     // the hood takes the fumes
    e.k.solid(f, x - .70f, x + .70f, 0, .95f, .3f, 1.7f, Surface::Metal);
    e.lamp(x, 1.3f, e.d - 1.0f, 60, 7, Vec3(1.0f, .5f, .2f));
    for (float o : { -1.0f, 1.0f }) {
        const Face c = shifted(f, x + o * std::min(1.75f, .5f * f.len - .7f), .55f);
        crate(m, c, -.42f, .42f, 0, .7f, -.4f, .4f, kPressDark * 1.8f, kNoFoot);
        for (int i = 0; i < 6; ++i) { const float a = PI * ((float)i + .5f) / 6.0f; block(m, c.at(.32f * std::cos(a), .72f + .32f * std::sin(a), 0), (c.r * std::sin(a) - kUp * std::cos(a)) * .085f, (c.r * std::cos(a) + kUp * std::sin(a)) * .012f, c.n * .34f, kChrome); }
        e.k.solid(c, -.42f, .42f, 0, 1.05f, -.4f, .4f, Surface::Metal);
    }
    at(e.k.spot(f, x - .3f, 2.05f, FolkAct::Cook, TowerUse::Work, "stereotyper", true), 17, 1, .92f);
    const Face s = e.left();
    if (s.len > 4) rack(e.k, s, 1.3f, s.len - 2.4f, 1.8f, .45f, 0);
    e.troughs(3, 60);
}
void readers(const Den& e) {                                    // two and two: one reads aloud, commas and all, the other follows
    const int n = std::max(1, (int)((e.d - 2.4f) / 2.5f)), c = e.w > 5.2f ? 2 : 1;
    for (int j = 0; j < c; ++j) for (int i = 0; i < n; ++i) {
        const Face t = e.at(e.w * ((float)j + .5f) / (float)c, 1.7f + (e.d - 2.0f) * ((float)i + .5f) / (float)n, ToRight);
        NyPart& q = e.k.part(t);
        crate(q.of(K::Wood), t, -.62f, .62f, .71f, .75f, -.40f, .40f, kOak, 0);
        for (float x : { -.56f, .56f }) for (float d : { -.34f, .34f }) beam(q.of(K::Wood), t.at(x, 0, d), t.at(x, .71f, d), .025f, kOak * .8f);
        for (float x : { -.3f, .3f }) papers(q.of(K::Plaster), t, x, .752f, 0, 4, (uint32_t)(i * 5 + j + 60));
        deskLamp(q, t.at(0, .75f, 0), t.r, kBottle * 1.6f);
        e.k.solid(t, -.60f, .60f, 0, .75f, -.38f, .38f);
        spotsAround(e.k, t, .3f, .40f, 1, false, Seat::Slat, kOak, FolkAct::SitTalk, TowerUse::Work, "proofreader");
    }
    const Face w = e.farWall();
    if (e.w > 3) books(e.k.w.h, w, .2f, w.len - .2f, 0, 3, .34f, .05f, kOak);
    e.troughs(3, 80);
}
void plates(const Den& e) {                                     // acid baths, a frame of arc light, rows of finished plates
    const Face f = e.farWall(), s = e.right();
    buffet(e.k.w, shifted(f, 0, .80f), .4f, f.len - .4f, .90f, .72f, K::Stone, kTileWhite * .8f, kZinc, 3);
    NyPart& q = e.k.part(shifted(f, .5f * f.len));
    for (float x = .7f; x < f.len - 1.1f; x += .85f) { crate(q.of(K::Metal), f, x, x + .7f, .90f, .99f, .16f, .72f, kInk * 3, 0); crate(q.of(K::Plaster), f, x + .03f, x + .67f, .97f, .992f, .19f, .69f, (int)(x * 3) & 1 ? Vec3(.16f, .30f, .16f) : Vec3(.30f, .20f, .08f), 0); }
    duct(e.k.w, f.at(.3f, 2.35f, .5f), f.at(f.len - .3f, 2.35f, .5f), .20f, kSteel);
    at(e.k.spot(f, .5f * f.len, 1.2f, FolkAct::Counter, TowerUse::Work, "engraver", true), 14, 23, .95f);
    for (int i = 0; i < (int)((s.len - 2.6f) / .5f); ++i) { const float x = 1.1f + .5f * (float)i; bar(e.k.part(shifted(s, x)).of(K::Chrome), s, x, x + .42f, 1.0f, 1.62f, .03f, .045f, i % 3 ? kChrome : kBrass, 0); }
    e.troughs(3, 75);
}

// --------------------------------------------------------------- pictures ---
void print_(Mesh& m, const Vec3& c, const Vec3& r, const Vec3& n, uint32_t seed) {     // a photograph, wet or dry
    Dice g(seed);
    const Face f{ c, r, n, 0 };
    for (float s : { 1.0f, -1.0f }) facing(m, n * s, c - r * .11f + n * (.001f * s), c + r * .11f + n * (.001f * s), c + r * .11f - kUp * .16f + n * (.001f * s), c - r * .11f - kUp * .16f + n * (.001f * s), kPaper);
    const float sky = g.in(.3f, .7f);
    panel(m, f, -.10f, .10f, -.15f, -.01f, .003f, Vec3(sky, sky, sky));
    panel(m, f, -.10f, .10f, -.15f, -.15f + g.in(.03f, .07f), .005f, Vec3(.07f, .07f, .07f));
    const float x = g.in(-.07f, .02f);
    panel(m, f, x, x + g.in(.02f, .06f), -.13f, -.13f + g.in(.05f, .10f), .007f, Vec3(.16f, .16f, .16f) * g.in(.5f, 2.0f));
}
void darkroom(const Den& e) {                                   // red light, three baths, a line of wet prints
    const Face s = e.left(), o = e.right(), f = e.farWall();
    const float x0 = 1.5f, x1 = s.len - .3f;
    buffet(e.k.w, shifted(s, 0, .78f), x0, x1, .92f, .70f, K::Wood, kSlate * 1.4f, kZinc * .7f, 4);
    NyPart& q = e.k.part(shifted(s, .5f * (x0 + x1)));
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    const int n = 4;
    for (int i = 0; i < n; ++i) {
        const float a = lerpf(x0, x1, ((float)i + .12f) / (float)n), b = lerpf(x0, x1, ((float)i + .88f) / (float)n);
        crate(p, s, a, b, .92f, 1.0f, .18f, .68f, i == n - 1 ? kPaper : Vec3(.42f, .10f, .07f), 0);
        crate(p, s, a + .02f, b - .02f, .985f, 1.002f, .20f, .66f, Vec3(.20f, .16f, .14f), 0);
        crate(p, s, lerpf(a, b, .3f), lerpf(a, b, .3f) + .22f, 1.003f, 1.005f, .32f, .5f, i ? Vec3(.22f, .22f, .22f) : kPaper, 0);
    }
    rod(m, s.at(x1 - .35f, 1.0f, .08f), s.at(x1 - .35f, 1.28f, .08f), .014f, .014f, kChrome, 6);
    rod(m, s.at(x1 - .35f, 1.28f, .08f), s.at(x1 - .35f, 1.22f, .28f), .012f, .012f, kChrome, 6);
    const Vec3 la = s.at(x0, 1.86f, .35f), lb = s.at(x1, 1.86f, .35f);
    beam(m, la, lb, .004f, kSteel);
    for (float t = .3f; t < x1 - x0 - .2f; t += .30f) print_(p, s.at(x0 + t, 1.85f, .35f), s.r, s.n, (uint32_t)(t * 40) + (uint32_t)e.room * 7u);
    // The enlargers stand opposite, each with its own timer.
    const float y0 = .4f, y1 = o.len - 1.4f;
    buffet(e.k.w, shifted(o, 0, .72f), y0, y1, .86f, .66f, K::Wood, kSlate * 1.2f, kInk * 2, 3);
    NyPart& u = e.k.part(shifted(o, .5f * (y0 + y1)));
    const int c = std::max(1, (int)((y1 - y0) / 1.25f));
    for (int i = 0; i < c; ++i) {
        const float x = lerpf(y0, y1, ((float)i + .5f) / (float)c);
        crate(u.of(K::Wood), o, x - .24f, x + .24f, .86f, .90f, .14f, .62f, kPaper * .8f, 0);
        rod(u.of(K::Chrome), o.at(x, .9f, .16f), o.at(x, 1.72f, .20f), .02f, .02f, kChrome, 7);
        lathe(u.of(K::Metal), o.at(x, 1.30f, .38f), { { .03f, 0 }, { .10f, .08f }, { .12f, .20f }, { .10f, .34f }, { 0, .38f } }, kInk * 2.5f, 12);
        crate(u.of(K::Chrome), o, x - .03f, x + .03f, 1.40f, 1.46f, .18f, .34f, kChrome, 0);
        bar(u.glow, o, x + .32f, x + .42f, .95f, 1.0f, .30f, .32f, kSafeRed * .8f, 0);
        if (i < 2) at(e.k.spot(o, x, 1.05f, FolkAct::Counter, TowerUse::Work, "printer of pictures", true), 11.0f + 5 * (float)i, 19.0f + 5 * (float)i, .88f);
    }
    e.k.act(s, lerpf(x0, x1, .4f), 1.05f, TowerAct::Write, "Bring up a print in the bath", kStoryCity + 22, .9f);
    at(e.k.spot(s, lerpf(x0, x1, .75f), 1.05f, FolkAct::Wipe, TowerUse::Work, "darkroom hand", true), 12, 22, 1.0f);
    clockOn(e.k.w, f, .5f * f.len, 2.1f, .2f);
    for (float t : { .3f, .75f }) {                             // the only light there may be
        const Vec3 a = e.p(.5f * e.w, e.high(), t * e.d);
        rod(m, a, a - kUp * .35f, .01f, .01f, kInk, 5);
        lathe(e.k.part(Face{ a, s.r, s.n, 0 }).of(K::Metal), a - kUp * .50f, { { .12f, 0 }, { .10f, .10f }, { .03f, .16f }, { 0, .17f } }, kInk * 2, 10);
        ball(e.k.part(Face{ a, s.r, s.n, 0 }).glow, a - kUp * .50f, Vec3(.09f, .06f, .09f), kSafeRed, 5, 9);
        e.lamp(.5f * e.w, e.high() - .75f, t * e.d, 95, 9, kSafeRed);
    }
}
void photoStudio(const Den& e) {                                // a roll of paper for a horizon, two soft lights, a stool
    const Face f = e.farWall();
    const float c = .5f * f.len, a = std::min(1.6f, c - .4f);
    NyPart& q = e.k.part(shifted(f, c, 1.0f));
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    static const Vec3 paper_[3] = { { .50f, .52f, .55f }, { .56f, .40f, .30f }, { .24f, .34f, .38f } };
    const Vec3 col = paper_[e.k.g.n(3)];
    rod(m, f.at(c - a - .1f, 2.62f, .22f), f.at(c + a + .1f, 2.62f, .22f), .07f, .07f, kCard, 10);
    for (float x : { c - a - .12f, c + a + .12f }) rod(m, f.at(x, 0, .22f), f.at(x, 2.66f, .22f), .02f, .02f, kSteelDark, 6);
    const size_t from = p.verts.size();
    float py = 2.6f, pd = .26f;
    for (int i = 0; i <= 8; ++i) {                              // down the wall and out over the floor without a corner
        const float t = HALF_PI * (float)i / 8.0f, y = i == 8 ? .012f : .55f - .54f * std::sin(t), d = .26f + .55f * (1 - std::cos(t));
        facing(p, f.n + kUp, f.at(c - a, py, pd), f.at(c + a, py, pd), f.at(c + a, y, d), f.at(c - a, y, d), col);
        py = y; pd = d;
    }
    facing(p, kUp, f.at(c - a, .012f, pd), f.at(c + a, .012f, pd), f.at(c + a, .012f, 2.5f), f.at(c - a, .012f, 2.5f), col);
    smooth(p, from, .3f);
    const Face s = shifted(f, c, 1.35f);
    chair(q, s, Seat::Stool, kInk * 2);
    TowerSpot& t = e.k.spot(s, 0, 0, FolkAct::SitStool, TowerUse::Wait, "having a picture taken"); t.seat = .74f;
    for (float x : { -1.0f, 1.0f }) {                          // lights on stands, each a white square
        const Face b = e.at(c + x * std::min(1.9f, c - .5f), e.d - 2.9f, ToFar);
        const Vec3 o = b.at(0, 1.95f, 0), n = normalize(f.at(c, 1.2f, 1.3f) - o), r = normalize(cross(n, kUp)), u = cross(r, n);
        NyPart& g = e.k.part(b);
        rod(g.of(K::Metal), b.o, b.at(0, 1.95f, 0), .018f, .014f, kSteelDark, 6);
        for (int i = 0; i < 3; ++i) { const float w = TWO_PI * (float)i / 3.0f; beam(g.of(K::Metal), b.at(0, .35f, 0), b.at(.4f * std::sin(w), .02f, .4f * std::cos(w)), .012f, kSteelDark); }
        block(g.of(K::Plaster), o + n * .1f, r * .36f, u * .36f, n * .10f, kInk * 1.5f);
        facing(g.glow, n, o + n * .205f - r * .34f - u * .34f, o + n * .205f + r * .34f - u * .34f, o + n * .205f + r * .34f + u * .34f, o + n * .205f - r * .34f + u * .34f, kDay * .9f);
        e.k.solid(b, -.2f, .2f, 0, 2.0f, -.2f, .2f, Surface::ThinMetal);
        e.k.lamp(e.k.t.inPlan(o).x, 1.9f, e.k.t.inPlan(o + n * .5f).z, 70, 8, kDay);
    }
    const Face cam = e.at(c, e.d - 4.2f, ToFar);                 // the big camera, its cloth over the back
    NyPart& g = e.k.part(cam);
    for (int i = 0; i < 3; ++i) { const float w = TWO_PI * ((float)i + .5f) / 3.0f; beam(g.of(K::Wood), cam.at(0, 1.25f, 0), cam.at(.42f * std::sin(w), 0, .42f * std::cos(w)), .018f, kOak); }
    crate(g.of(K::Varnished), cam, -.17f, .17f, 1.27f, 1.60f, -.14f, -.06f, kWalnut * 1.4f, 0);
    for (int i = 0; i < 5; ++i) crate(g.of(K::Plaster), cam, -.14f + .012f * (float)i, .14f - .012f * (float)i, 1.30f + .012f * (float)i, 1.57f - .012f * (float)i, -.06f + .045f * (float)i, -.02f + .045f * (float)i, kInk * (i & 1 ? 1.6f : 1.0f), 0);
    crate(g.of(K::Varnished), cam, -.12f, .12f, 1.32f, 1.55f, .16f, .20f, kWalnut * 1.4f, 0);
    rod(g.of(K::Bronze), cam.at(0, 1.44f, .20f), cam.at(0, 1.44f, .29f), .05f, .045f, kBrass, 12);
    e.k.solid(cam, -.25f, .25f, 0, 1.6f, -.25f, .25f, Surface::ThinMetal);
    at(e.k.spot(cam, 0, -.55f, FolkAct::Photo, TowerUse::Work, "photographer"), 10, 18);
    e.k.act(turnedBack(cam), .55f, .5f, TowerAct::Read, "Look through the ground glass", 22, .8f);
    rail(e.k.w, shifted(e.right(), e.d - 2.0f, .5f), -.7f, .7f, 6, (uint32_t)e.room);
    e.spots(2.6f, 55);
}
void negatives(const Den& e) {
    e.racks(.1f, e.w - .1f, 1.3f, e.d - .1f, false, 2);
    e.troughs(3, 60);
}
void cameraStore(const Den& e) {                                // a counter with a grille, a shelf of cameras each with its number
    const Face f = e.farWall(), c = shifted(f, 0, std::min(2.1f, e.d - 1.7f));
    buffet(e.k.w, c, .15f, f.len - 1.15f, 1.0f, .5f, K::Wood, kOak, kOak * .7f, 3);
    stock(e.k.w.h, f, .2f, f.len - .2f, .5f, 4, .40f, .34f, Goods::Tins, kWalnut);
    NyPart& q = e.k.part(shifted(c, .5f * f.len));
    for (int i = 0; i < 5; ++i) {
        const float x = .5f + .42f * (float)i;
        if (x > f.len - 1.5f) break;
        crate(q.of(K::Metal), c, x - .09f, x + .09f, 1.0f, 1.12f, -.32f, -.22f, kInk * 2, 0);
        rod(q.of(K::Metal), c.at(x, 1.06f, -.22f), c.at(x, 1.06f, -.12f), .042f, .036f, kInk * 3, 10);
    }
    at(e.k.spot(f, .4f * f.len, .85f, FolkAct::Counter, TowerUse::Work, "keeper of the cameras"), 9, 21, 1.0f);
    e.k.act(c, .35f * f.len, .8f, TowerAct::Read, "Sign for a camera", 23, .9f);
    signOver(e.k.w, f, .5f * f.len, 2.35f, .12f, "BRING IT BACK DRY", kInk * 2, kSignal);
    e.troughs(3, 70);
}
void pictureDesk(const Den& e) {
    const int n = std::max(2, (int)((e.w - 5) / 4.8f));
    for (int i = 0; i < n; ++i) {
        const float x = 3.2f + (e.w - 6.4f) * (float)i / (float)(n - 1);
        lightTable(e.k, e.at(x, .50f * e.d + .36f, ToDoor), 2.4f);
        for (float s : { -.55f, .55f }) at(e.k.spot(e.at(x, .50f * e.d - .36f, ToDoor), s, .42f, FolkAct::Wipe, TowerUse::Work, i & 1 ? "picture editor" : "photographer", true), 11, 21, .9f);
        workplace(e.k, e.at(x, e.d - 2.5f, ToDoor), Desk::Steel, true, "picture editor", 10.0f + (float)(i % 3), 19.0f + (float)(i % 3));
    }
    // The best of the week along the wall, large, and one that nobody can say who took.
    const Face w = e.front();
    for (int i = 0; i < 8; ++i) {
        const float x = .5f * w.len + 1.5f * ((float)i - 3.5f);
        painting(e.k.w.h, w, x, 1.2f, i % 3 ? 1.1f : .8f, .85f, i & 1 ? Picture::Bars : Picture::Harbour, kInk * 2);
    }
    e.k.act(w, .5f * w.len, .9f, TowerAct::Read, "Look at the pictures of the week", 24, 1.2f);
    e.k.act(e.at(3.2f, .50f * e.d - .36f, ToDoor), 0, .5f, TowerAct::Write, "Choose the picture for page one", kStoryCity + 23, .9f);
    for (const Face& s : { e.left(), e.right() }) cabinets(e.k.w, s, s.len > 14 ? 7.0f : 5.0f, 5, kInkGreen * 2);
    e.troughs(3.2f, 80);
}

// ---------------------------------------------------------------- drawings ---
void artDesk(const Den& e) {
    const int n = std::max(3, (int)((e.w - 4) / 3.6f));
    for (int i = 0; i < n; ++i) {
        const float x = 2.4f + (e.w - 4.8f) * ((float)i + .5f) / (float)n;
        drawingBoard(e.k, e.at(x, e.d - 1.5f, ToDoor), "illustrator", i + e.k.n);
        if (i + 1 < n && e.d > 9) drawingBoard(e.k, e.at(x + 1.6f, e.d - 4.6f, ToDoor), i % 3 ? "designer" : "map maker", i * 2 + 1);
    }
    // Paper in flat drawers in the middle, a pin-up of layouts over the door's side.
    for (float x : { .3f, .7f }) {
        const Face c = e.at(x * e.w, 3.6f, ToDoor);
        NyPart& q = e.k.part(c);
        crate(q.of(K::Wood), c, -1.3f, 1.3f, .08f, .98f, -.55f, .55f, kInkGreen * 1.5f, 0);
        crate(q.of(K::Wood), c, -1.35f, 1.35f, .98f, 1.02f, -.6f, .6f, kOak, 0);
        for (int r = 0; r < 8; ++r) for (float s : { 1.0f, -1.0f }) { const Face d = s > 0 ? shifted(c, 0, .55f) : turnedBack(shifted(c, 0, -.55f)); for (float u : { -.65f, .65f }) { bar(q.of(K::Wood), d, u - .60f, u + .60f, .12f + .106f * (float)r, .21f + .106f * (float)r, 0, .014f, kInkGreen * 1.9f, 0); bar(q.of(K::Bronze), d, u - .06f, u + .06f, .155f + .106f * (float)r, .17f + .106f * (float)r, .014f, .03f, kBrass, 0); } }
        papers(q.of(K::Plaster), c, -.5f, 1.02f, 0, 7, 71); papers(q.of(K::Plaster), c, .6f, 1.02f, .1f, 5, 72);
        e.k.solid(c, -1.3f, 1.3f, 0, 1.02f, -.55f, .55f);
        at(e.k.spot(c, .4f, .9f, FolkAct::Counter, TowerUse::Work, "art editor", true), 11, 20, 1.02f);
    }
    const Face w = e.front();
    proofs(e.k, w, .5f * w.len - 4.0f, .5f * w.len + 4.0f, 1.2f, 77);
    e.troughs(3.2f, 85);
}
void cartoonist(const Den& e) {
    drawingBoard(e.k, e.at(.5f * e.w, e.d - 1.6f, ToDoor), "cartoonist", 0);
    // Forty years of the same small man in a hat, all over one wall.
    const Face s = e.left(), o = e.right();
    for (int i = 0; i < 18; ++i) {
        const float x = 1.5f + .52f * (float)(i % 6), y = .95f + .52f * (float)(i / 6);
        if (x > s.len - .5f) continue;
        NyPart& q = e.k.part(shifted(s, x));
        Mesh& p = q.of(K::Plaster);
        crate(q.of(K::Wood), s, x - .22f, x + .22f, y, y + .44f, 0, .02f, kInk * 2, 0);
        panel(p, s, x - .20f, x + .20f, y + .02f, y + .42f, .023f, kPaper);
        const float h = .02f * (float)((i * 5) % 7);
        panel(p, s, x - .20f, x + .20f, y + .02f, y + .06f + h * .5f, .026f, Vec3(.30f, .30f, .28f));
        panel(p, s, x - .05f + h, x + .03f + h, y + .06f, y + .20f, .029f, kInk);
        panel(p, s, x - .035f + h, x + .015f + h, y + .20f, y + .25f, .029f, kPaper * .7f);
        panel(p, s, x - .07f + h, x + .05f + h, y + .25f, y + .265f, .031f, kInk); panel(p, s, x - .04f + h, x + .02f + h, y + .265f, y + .31f, .031f, kInk);
    }
    e.k.act(s, std::min(2.8f, .5f * s.len), .85f, TowerAct::Read, "Look at the man in the hat", 25, 1.0f);
    sofa(e.k.w, shifted(o, .45f * o.len, .48f), std::min(1.9f, o.len - 2.6f), kSage);
    e.k.spot(shifted(o, .45f * o.len, .48f), 0, .1f, FolkAct::SitDoze, TowerUse::Wait, "waiting for an idea");
    bin(e.k.w, e.at(.5f * e.w + .95f, e.d - 1.3f, ToDoor), kIron * 2);
    Mesh& p = e.k.part(e.at(.5f * e.w, e.d - 1.2f, ToDoor)).of(K::Plaster);
    for (int i = 0; i < 14; ++i) ball(p, e.p(.5f * e.w + e.k.g.in(.6f, 1.5f), .035f, e.d - e.k.g.in(.5f, 1.6f)), Vec3(.045f, .035f, .04f), kPaper * e.k.g.in(.8f, 1.05f), 3, 5);
    e.spots(2.4f, 70);
}
void crosswords(const Den& e) {                                 // tomorrow's grid as large as the wall lets it be
    const Face f = e.sun == across(e.way) ? e.left() : e.farWall();
    const float side = 1.65f, c = .5f * f.len + .3f, q0 = side / 13.0f;
    NyPart& q = e.k.part(shifted(f, c));
    Mesh& p = q.of(K::Plaster);
    crate(q.of(K::Varnished), f, c - .5f * side - .05f, c + .5f * side + .05f, .70f, .80f + side, 0, .02f, kWalnut, 0);
    panel(p, f, c - .5f * side, c + .5f * side, .75f, .75f + side, .023f, kPaper);
    static const char* const word[3] = { "LEDGER", "HARBOUR", "TOMORROW" };
    for (int r = 0; r < 13; ++r) for (int s = 0; s < 13; ++s) {
        const bool black = (r & 1) && (s & 1) ? true : ((r * 5 + s * 3) % 13 == 0 || ((12 - r) * 5 + (12 - s) * 3) % 13 == 0) && r % 4 != 2;
        const float x = c - .5f * side + q0 * (float)s, y = .75f + q0 * (float)r;
        if (black) panel(p, f, x, x + q0, y, y + q0, .026f, kInk);
    }
    for (int i = 0; i <= 13; ++i) { const float t = q0 * (float)i; panel(p, f, c - .5f * side + t - .004f, c - .5f * side + t + .004f, .75f, .75f + side, .028f, kInk); panel(p, f, c - .5f * side, c + .5f * side, .75f + t - .004f, .75f + t + .004f, .028f, kInk); }
    for (int i = 0; i < 3; ++i) for (int j = 0; word[i][j]; ++j) { const char t[2] = { word[i][j], 0 }; written(p, f, c - .5f * side + q0 * ((float)j + 2.5f), .75f + q0 * (float)(2 + 4 * i) + .025f, .075f, .1f, t, .030f, kNavy * 2); }
    e.k.act(f, c, .85f, TowerAct::Write, "Find the last clue", kStoryClue, 1.0f);
    e.k.spot(f, c + .9f, .8f, FolkAct::ArmsFolded, TowerUse::Meet, "setter of crosswords", true);
    for (float x : { .34f, .74f }) if (e.w > 4.4f || x < .5f) {
        const Face d = e.at(x * e.w + .3f, .62f * e.d, ToDoor);
        const Face s = workplace(e.k, d, Desk::Clerk, false, "setter of crosswords", 10, 18);
        (void)s;
        for (int i = 0; i < 5; ++i) crate(e.k.part(d).of(K::Moulded), d, .1f + .01f * (float)i, .34f, .77f + .05f * (float)i, .815f + .05f * (float)i, -.34f, -.12f, i & 1 ? kRed * .6f : kNavy * 2, 0);
    }
    const Face b = e.right();
    if (b.len > 3.5f) books(e.k.w.h, b, .3f, b.len - 1.4f, 0, 6, .36f, .055f, kOak);
    e.spots(2.2f, 75);
}
void stripRoom(const Den& e) {                                  // the funnies: three boards and a shelf of dolls to draw from
    for (int i = 0; i < 2; ++i) if (e.w > 4 || !i) drawingBoard(e.k, e.at(e.w * (e.w > 4 ? .28f + .44f * (float)i : .5f), e.d - 1.5f, ToDoor), "strip artist", 3 * i);
    const Face s = e.right();
    stock(e.k.w.h, s, .8f, s.len - 1.4f, .8f, 3, .36f, .28f, Goods::Hats, kOak);
    board(e.k.w, e.left(), .5f * e.d + .4f, 1.05f, std::min(2.4f, e.d - 2.4f), .95f, false);
    e.troughs(3, 75);
}
void maps(const Den& e) {
    const Face f = e.sun == across(e.way) ? e.right() : e.farWall();
    const float c = .5f * f.len - .2f, a = std::min(1.7f, c - .5f);
    NyPart& q = e.k.part(shifted(f, c));
    Mesh& p = q.of(K::Plaster);
    crate(q.of(K::Varnished), f, c - a, c + a, .8f, 2.4f, 0, .025f, kWalnut, 0);
    panel(p, f, c - a + .05f, c + a - .05f, .85f, 2.35f, .028f, Vec3(.16f, .32f, .42f));
    Dice g(17);
    for (int i = 0; i < 9; ++i) {                              // islands, and streets on the largest
        const float x = c + a * g.in(-.8f, .7f), y = g.in(.95f, 2.1f), w = g.in(.15f, .55f), h = g.in(.1f, .4f);
        panel(p, f, std::max(c - a + .06f, x - w), std::min(c + a - .06f, x + w), y, std::min(2.33f, y + h), .031f + .001f * (float)i, i % 3 ? Vec3(.56f, .52f, .36f) : Vec3(.40f, .48f, .28f));
    }
    for (int i = 0; i < 10; ++i) panel(p, f, c - .8f * a + .16f * a * (float)i, c - .8f * a + .16f * a * (float)i + .008f, .95f, 2.2f, .045f, kInk * 5);
    drawingBoard(e.k, e.at(.42f * e.w, e.d - 1.6f, ToDoor), "map maker", 1);
    terrestrial(e.k.w, e.at(e.w - .8f, e.d - .8f, ToDoor), .55f, .30f);
    e.k.solid(e.at(e.w - .8f, e.d - .8f, ToDoor), -.3f, .3f, 0, 1.2f, -.3f, .3f);
    e.k.act(f, c, .85f, TowerAct::Read, "Look for the street with no name", 26, 1.0f);
    e.spots(2.3f, 75);
}

// -------------------------------------------------------------- the morgue ---
// Years of the paper bound in boards, as tall as an arm: two rows to a bay.
void volumes(Storey& k, const Face& f, float x0, float x1) {
    const int bays = std::max(1, (int)std::lround((x1 - x0) / 1.5f));
    const float w = (x1 - x0) / (float)bays;
    static const Vec3 cloth[4] = { { .22f, .04f, .03f }, { .05f, .09f, .07f }, { .06f, .07f, .14f }, { .24f, .17f, .08f } };
    for (int i = 0; i < bays; ++i) {
        const float a = x0 + w * (float)i;
        NyPart& q = k.part(shifted(f, a));
        for (float x : { a + .02f, a + w - .02f }) bar(q.of(K::Wood), f, x - .02f, x + .02f, 0, 2.12f, .01f, .44f, kOak * .8f, kNoFoot);
        for (int s = 0; s < 4; ++s) bar(q.of(K::Wood), f, a, a + w, .08f + .66f * (float)s, .11f + .66f * (float)s, .01f, .44f, kOak * .8f, 0);
        for (int s = 0; s < 3; ++s) {
            const Vec3 col = cloth[(i + s) % 4];
            for (float x = a + .06f; x < a + w - .12f; x += .095f) {
                if (((int)(x * 37) + s) % 11 == 0) continue;
                bar(q.of(K::Plaster), f, x, x + .085f, .11f + .66f * (float)s, .66f + .66f * (float)s, .05f, .40f, col * (.9f + .03f * (float)((int)(x * 53) % 7)), kNoFoot);
                bar(q.of(K::Plaster), f, x + .012f, x + .073f, .48f + .66f * (float)s, .53f + .66f * (float)s, .40f, .403f, kGold, 0);
            }
        }
    }
    k.solid(f, x0, x1, 0, 2.12f, 0, .45f);
}
void clippings(const Den& e) {
    // Envelopes by the hundred thousand at the ends, tables under green lamps between them.
    const float side = .30f * e.w;
    e.racks(1.6f, side, e.d > 13 ? 6.0f : 5.0f, e.d - 1.4f, false, 2);
    e.racks(e.w - side, e.w - 1.6f, e.d > 13 ? 6.0f : 5.0f, e.d - 1.4f, false, 2);
    const float x0 = side + 1.6f, x1 = e.w - side - 1.6f;
    const int nu = std::max(2, (int)((x1 - x0) / 3.6f)), nv = std::max(1, (int)((e.d - 6.5f) / 3.0f));
    for (int i = 0; i < nu; ++i) for (int j = 0; j < nv; ++j) {
        const Face t = e.at(lerpf(x0, x1, ((float)i + .5f) / (float)nu), 5.4f + (e.d - 6.4f) * ((float)j + .5f) / (float)nv, ToDoor);
        NyPart& q = e.k.part(t);
        crate(q.of(K::Wood), t, -1.05f, 1.05f, .71f, .76f, -.50f, .50f, kOak * 1.1f, 0);
        for (float x : { -.95f, .95f }) for (float d : { -.42f, .42f }) crate(q.of(K::Wood), t, x - .04f, x + .04f, 0, .71f, d - .04f, d + .04f, kOak * .8f, kNoFoot);
        crate(q.of(K::Wood), t, -1.05f, 1.05f, .76f, .80f, -.02f, .02f, kOak * .8f, 0);
        for (float x : { -.5f, .5f }) { deskLamp(q, t.at(x, .76f, 0), t.r, kBottle * 1.8f); papers(q.of(K::Plaster), t, x + .1f, .765f, x < 0 ? .3f : -.3f, 4, (uint32_t)(i * 7 + j)); }
        if (e.k.g.chance(.6f)) frontPage(q.of(K::Plaster), { t.at(-.35f, .764f, -.45f), t.r, kUp, 0 }, 0, 0, .01f, 0, "", 1);
        e.k.solid(t, -1.05f, 1.05f, 0, .78f, -.5f, .5f);
        spotsAround(e.k, t, 1.05f, .50f, 2, false, Seat::Slat, kOak, FolkAct::SitRead, i == 0 ? TowerUse::Work : TowerUse::Meet, i == 0 ? "archivist" : "reading old papers");
        if ((i + j) % 3 == 1) e.k.act(t, 1.0f, .95f, TowerAct::Read, "Open an envelope of clippings", 30 + i * 4 + j, .9f);
    }
    // The desk where one asks, and the index behind it.
    const float c = .5f * e.w;
    const Face b = e.at(c, 2.9f, ToDoor);
    buffet(e.k.w, b, -1.9f, 1.9f, 1.02f, .55f, K::Wood, kOak, kInkGreen, 6);
    at(e.k.spot(b, -.6f, -.95f, FolkAct::Counter, TowerUse::Work, "keeper of the morgue"), 8, 20, 1.02f);
    e.k.act(b, .4f, .75f, TowerAct::Read, "Ask for an old story", 29, 1.0f);
    lathe(e.k.part(b).of(K::Bronze), b.at(1.4f, 1.02f, -.2f), { { .045f, 0 }, { .04f, .02f }, { 0, .045f } }, kBrass, 9);
    const Face w = e.front();
    for (float s : { -1.0f, 1.0f }) volumes(e.k, w, c + (s < 0 ? -5.6f : 1.0f), c + (s < 0 ? -1.0f : 5.6f));
    volumes(e.k, e.left(), 4.6f, e.d - 1.6f);
    volumes(e.k, e.right(), 1.6f, e.d - 4.6f);
    e.dish(c, 3.2f, 90, kInkGreen);
    e.spots(3.0f, 70);
}
void microfilm(const Den& e) {                                  // hoods one puts one's head into: ninety years at a turn of the hand
    const Face f = e.left();
    const float a = 1.4f, b = f.len - .3f;
    const int n = std::max(2, (int)((b - a) / 1.15f));
    for (int i = 0; i < n; ++i) {
        const float x = lerpf(a, b, ((float)i + .5f) / (float)n);
        NyPart& q = e.k.part(shifted(f, x));
        Mesh& m = q.of(K::Metal);
        bar(q.of(K::Wood), f, x - .52f, x + .52f, .70f, .74f, .02f, .72f, kOak, 0);
        bar(m, f, x - .34f, x + .34f, .74f, 1.40f, .04f, .30f, kSlate * 2.2f, 0);
        for (float s : { -.34f, .32f }) bar(m, f, x + s, x + s + .02f, .80f, 1.40f, .30f, .52f, kSlate * 2.0f, 0);
        bar(m, f, x - .34f, x + .34f, 1.38f, 1.40f, .30f, .52f, kSlate * 2.0f, 0);
        panel(q.glow, f, x - .30f, x + .30f, .84f, 1.36f, .304f, Vec3(.50f, .54f, .46f));
        for (int l = 0; l < 7; ++l) for (int c = 0; c < 3; ++c) panel(q.glow, f, x - .27f + .19f * (float)c, x - .12f + .19f * (float)c - .02f * (float)((l + c) % 3), .90f + .055f * (float)l, .925f + .055f * (float)l, .308f, Vec3(.14f, .15f, .13f));
        rod(m, f.at(x + .36f, .82f, .5f), f.at(x + .44f, .82f, .5f), .03f, .03f, kChrome, 7);
        e.k.solid(f, x - .52f, x + .52f, 0, .74f, 0, .72f);
        const Face s = shifted(f, x, 1.02f);
        chair(e.k.part(s), turnedBack(s), Seat::Slat, kOak);
        TowerSpot& t = e.k.spot(s, 0, 0, FolkAct::SitType, TowerUse::Meet, "reading old papers", true); t.table = .74f;
        if (i == 0) e.k.act(f, x, 1.05f, TowerAct::Computer, "Wind through ninety years", 910, .8f);
    }
    cabinets(e.k.w, e.right(), .5f, std::max(1, (int)((e.d - 2.2f) / .47f)), kInkGreen * 2);
    e.spots(2.6f, 45);
}
void binding(const Den& e) {
    const Face f = e.farWall();
    volumes(e.k, f, .2f, f.len - .2f);
    const Face t = e.at(.5f * e.w, .5f * e.d - .2f, ToDoor);
    NyPart& q = e.k.part(t);
    crate(q.of(K::Wood), t, -1.0f, 1.0f, .84f, .92f, -.45f, .45f, kOak, 0);
    for (float x : { -.9f, .9f }) crate(q.of(K::Wood), t, x - .05f, x + .05f, 0, .84f, -.38f, .38f, kOak * .8f, kNoFoot);
    for (float x : { -.12f, .36f }) rod(q.of(K::Chrome), t.at(x, .92f, .1f), t.at(x, 1.5f, .1f), .02f, .02f, kChrome, 7);      // the press for the backs
    crate(q.of(K::Metal), t, -.2f, .44f, 1.46f, 1.54f, .02f, .18f, kInkGreen * 1.6f, 0);
    rod(q.of(K::Brushed), t.at(.12f, 1.12f, .1f), t.at(.12f, 1.66f, .1f), .025f, .025f, kSteel, 7);
    beam(q.of(K::Brushed), t.at(-.12f, 1.66f, .1f), t.at(.36f, 1.66f, .1f), .018f, kSteel);
    crate(q.of(K::Plaster), t, -.18f, .42f, .92f, 1.10f, -.12f, .36f, kNewsprint, 0);
    e.k.solid(t, -1, 1, 0, .92f, -.45f, .45f);
    at(e.k.spot(t, .1f, .78f, FolkAct::Counter, TowerUse::Work, "bookbinder", true), 9, 17, .92f);
    e.troughs(3, 70);
}
Furnish officeOf(const char* what, bool boss, float from, float to) {
    OfficeLook o;
    o.desk = boss ? Desk::Boss : Desk::Clerk; o.rug = o.sofa = boss; o.books = true; o.what = what; o.from = from; o.to = to;
    return office(o);
}
}

// ------------------------------------------------------------------ floors ---
void pressFloor(Storey& k, const PaperLooks& l, const Ring& r) {
    const FrontRooms o = frontHall(k, r, l.steel, bare({ 1, "Press hall", presses, &l.works }), whole(bare({ 1, "Bundling", bundling, &l.works })), whole(bare({ 1, "Reel store", reelStore, &l.works })), false);
    // The chains with the papers go through over one's head, and so may whoever follows them.
    k.opening(o.left, 1, k.V0 + 1.2f, k.V0 + 4.6f, k.ceiling(o.left) - .05f, kPressDark * 2);
    strip(k, r, 1, l.steel, { { 1, "Ink store", inkStore, &l.works }, { 1, "Oil", store(3), &l.works } });
    strip(k, r, 2, l.steel, { whole(bare({ 1.3f, "Despatch", bundling, &l.works })), { 1, "Plates", plates, &l.works }, { 1, "Machinists", bench_, &l.works }, { .8f, "Night foreman", foreman, &l.plain }, { 1, "Pressmen", changing(kPressGreen * 1.6f), &l.plain }, { 1, "Spare parts", store(0), &l.works } });
    strip(k, r, 3, l.steel, { { 1, "Canteen of the night shift", [](const Den& e) { canteen(e.k, e.room, e.way, false); }, &l.plain } });
    inside(k, r, l.steel, bare({ 1, "Compressors", compressors, &l.works }), { 1, "Switchboard", plain(switchRoom), &l.works });
}
void composingFloor(Storey& k, const PaperLooks& l, const Ring& r) {
    frontHall(k, r, l.steel, { 1, "Composing room", compositors, &l.works }, whole(bare({ 1, "Foundry", foundry, &l.works })), { 1, "Head printer", officeOf("head printer", false, 14, 23), &l.office }, false);
    strip(k, r, 1, l.door, { { 1, "Readers", readers, &l.news } });
    strip(k, r, 2, l.door, { lined({ 1, "Engravers", plates, &l.works }), { 1, "Readers", readers, &l.news }, { 1, "Type store", [](const Den& e) {
        typeCases(e.k, e.left(), 1.4f, e.d - .3f); typeCases(e.k, e.right(), .3f, e.d - 1.4f);
        stone(e.k, e.at(.5f * e.w, .55f * e.d, ToRight), std::min(3.0f, e.d - 4), true); e.troughs(3, 75); }, &l.works },
        { 1, "Night copy", readers, &l.news }, { 1, "Apprentices", [](const Den& e) {
            DeskField q; q.what = "apprentice"; q.screen = false; e.desks(.8f, e.w - .8f, 2.8f, e.d - .8f, ToDoor, q); blackboard(e.k.w, e.front(), e.w - 2.6f, 2.4f, 2); e.troughs(3, 80); }, &l.news }, { 1, "Lockers", changing(kInkGreen * 2), &l.plain } });
    strip(k, r, 3, l.steel, { { 1, "Metal store", store(0), &l.works }, { .8f, "Wash", changing(kZinc), &l.plain } });
    inside(k, r, l.door, { 1, "Coffee", pantry(kInkGreen * 2), &l.plain }, { 1, "Paper store", store(2), &l.plain });
}
void pictureFloor(Storey& k, const PaperLooks& l, const Ring& r) {
    frontHall(k, r, l.door, { 1, "Picture desk", pictureDesk, &l.news }, { 1, "Picture editor", officeOf("picture editor", true, 10, 19), &l.office }, lined({ 1, "Cameras", cameraStore, &l.office }), false);
    strip(k, r, 1, l.door, { bare({ 1, "Portraits", photoStudio, &l.dark }) });
    strip(k, r, 2, l.door, { lined(bare({ 1, "Large studio", photoStudio, &l.dark })), { 1, "Negatives", negatives, &l.plain }, { 1.1f, "Retouching", [](const Den& e) {
        for (float x : { .3f, .7f }) if (e.w > 4 || x < .5f) drawingBoard(e.k, e.at(x * e.w, e.d - 1.5f, ToDoor), "retoucher", 2);
        lightTable(e.k, e.at(.5f * e.w, .5f * e.d - .2f, ToDoor), 2.0f); cabinets(e.k.w, e.right(), .6f, 4, kInkGreen * 2); e.troughs(3, 75); }, &l.news }, { 1, "Negatives", negatives, &l.plain }, { 1, "Photographers", changing(kInkGreen * 1.7f), &l.plain } });
    strip(k, r, 3, l.door, { bare({ 1, "Darkroom three", darkroom, &l.dark }) });
    inside(k, r, l.door, bare({ 1, "Darkroom one", darkroom, &l.dark }), bare({ 1, "Darkroom two", darkroom, &l.dark }));
}
void artFloor(Storey& k, const PaperLooks& l, const Ring& r) {
    frontHall(k, r, l.door, { 1, "Art desk", artDesk, &l.news }, { 1, "Art editor", officeOf("art editor", true, 11, 19), &l.office }, lined({ 1, "Cartoonist", cartoonist, &l.office }), false);
    strip(k, r, 1, l.door, { { 1, "Crosswords", crosswords, &l.office } });
    strip(k, r, 2, l.door, { lined({ 1, "Maps", maps, &l.office }), { 1, "The funnies", stripRoom, &l.news }, { 1.2f, "Layouts", meeting(kOak * 1.3f, kSage, true), &l.office }, { 1, "Lettering", stripRoom, &l.news }, lined({ 1, "Chess and bridge", crosswords, &l.office }) });
    strip(k, r, 3, l.door, { { 1, "Paints and paper", store(3), &l.plain }, { 1, "Models", stripRoom, &l.news } });
    inside(k, r, l.door, { 1, "Coffee", pantry(kInkGreen * 2), &l.plain }, { 1, "Copies", plain(copyRoom), &l.plain });
}
void morgueFloor(Storey& k, const PaperLooks& l, const Ring& r) {
    frontHall(k, r, l.door, { 1, "The morgue", clippings, &l.office }, { 1, "Librarian", officeOf("librarian", true, 9, 18), &l.office }, lined({ 1, "Bindery", binding, &l.news }), false);
    strip(k, r, 1, l.door, { { 1, "Microfilm", microfilm, &l.dark } });
    strip(k, r, 2, l.door, { { 1, "Persons A to K", negatives, &l.plain }, { 1, "Persons L to Z", negatives, &l.plain }, { 1.1f, "Obituaries", [](const Den& e) {     // written in good time, kept up to date
        for (float x : { .3f, .72f }) if (e.w > 4.4f || x < .5f) { const Face d = e.at(x * e.w, .6f * e.d, ToDoor); workplace(e.k, d, Desk::Clerk, false, "writer of obituaries", 10, 18); typewriter(e.k, turnedBack(d), 0, .765f, .45f); }
        cabinets(e.k.w, e.left(), 1.5f, std::max(1, (int)((e.d - 2.0f) / .47f)), kInk * 4);
        e.k.act(e.left(), 2.4f, 1.0f, TowerAct::Read, "Look under your own name", 28, .9f); e.spots(2.4f, 70); }, &l.office }, { 1, "Places and ships", negatives, &l.plain }, { 1, "Readers", readers, &l.news } });
    strip(k, r, 3, l.door, { { 1, "Index", [](const Den& e) { cabinets(e.k.w, e.left(), 1.4f, std::max(1, (int)((e.d - 1.8f) / .47f)), kOak * 1.6f); cabinets(e.k.w, e.right(), .3f, std::max(1, (int)((e.d - 1.8f) / .47f)), kOak * 1.6f);
        const Face d = e.at(.5f * e.w, .55f * e.d, ToDoor); workplace(e.k, d, Desk::Clerk, true, "archivist"); e.spots(2.4f, 70); }, &l.office } });
    inside(k, r, l.door, { 1, "Coffee", pantry(kInkGreen * 2), &l.plain }, { 1, "Lost letters", store(2), &l.plain });
}

} } // namespace pm::nytower
