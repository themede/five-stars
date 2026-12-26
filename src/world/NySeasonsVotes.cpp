// An election between two people who do not exist, and a pennant for a team that does not
// either: posters, garden signs, the hall where one votes; then blue and gold on
// everything that will hold still.
#include "NySeasonsKit.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyseason {
namespace {
const SeasonCandidate& standing(uint32_t seed) { return seasonCandidate(seasonYear(buildDay()), (int)(seed & 1u)); }

// A face for a poster, in four flat colours, z = 0 facing +z. Which head belongs to which
// name follows from the name's own letters, so a candidate has one face all over town.
void face(Kit& k, const Vec3& c, float s, const SeasonCandidate& who) {
    SimpleMeshData& m = k[S::Plaster];
    uint32_t id = 0;
    for (const char* q = who.name; *q; ++q) id = id * 31u + (uint32_t)*q;
    static const Vec3 skins[5] = { { .56f, .38f, .28f }, { .36f, .22f, .14f }, { .62f, .46f, .36f }, { .22f, .13f, .085f }, { .48f, .32f, .20f } };
    static const Vec3 hairs[4] = { { .06f, .045f, .04f }, { .42f, .42f, .42f }, { .26f, .13f, .06f }, { .16f, .10f, .07f } };
    const Vec3 skin = skins[id % 5u], hair = hairs[(id >> 3) % 4u];
    auto oval = [&](float x, float y, float rx, float ry, float z, const Vec3& col, int n = 14, float from = 0, float to = TWO_PI) {
        for (int i = 0; i < n; ++i) {
            const float a = from + (to - from) * (float)i / (float)n, b = from + (to - from) * (float)(i + 1) / (float)n;
            k.tri(m, Vec3(0, 0, 1), c + Vec3(x * s, y * s, z), c + Vec3((x + rx * std::sin(a)) * s, (y + ry * std::cos(a)) * s, z),
                  c + Vec3((x + rx * std::sin(b)) * s, (y + ry * std::cos(b)) * s, z), col);
        }
    };
    const bool longHair = (id >> 6) & 1, beard = !longHair && ((id >> 7) & 1), glasses = (id >> 8) & 1;
    if (longHair) oval(0, .02f, .44f, .56f, .001f, hair, 16);
    k.sheet(m, Vec3(0, 0, 1), c + Vec3(-.62f * s, -.95f * s, .002f), c + Vec3(.62f * s, -.95f * s, .002f), c + Vec3(.34f * s, -.48f * s, .002f),
            c + Vec3(-.34f * s, -.48f * s, .002f), who.a * .8f);
    k.sheet(m, Vec3(0, 0, 1), c + Vec3(-.13f * s, -.58f * s, .003f), c + Vec3(.13f * s, -.58f * s, .003f), c + Vec3(.11f * s, -.28f * s, .003f),
            c + Vec3(-.11f * s, -.28f * s, .003f), skin * .85f);
    k.tri(m, Vec3(0, 0, 1), c + Vec3(-.15f * s, -.50f * s, .004f), c + Vec3(.15f * s, -.50f * s, .004f), c + Vec3(0, -.86f * s, .004f), kWhite);
    oval(0, 0, .32f, .42f, .005f, skin, 16);
    oval(0, .16f, .345f, .30f, .006f, hair, 10, -HALF_PI - .25f, HALF_PI + .25f);
    oval(.02f, .05f, .27f, .25f, .007f, skin, 12);
    if (beard) oval(0, -.17f, .27f, .26f, .0065f, hair, 10, HALF_PI, PI + HALF_PI);
    for (float e : { -.12f, .12f }) {
        oval(e, .05f, .045f, .028f, .009f, kWhite * 1.1f, 8);
        oval(e, .05f, .020f, .022f, .010f, kDark, 6);
        k.box(m, c.x + e * s, c.y + .115f * s, c.z + .009f, .060f * s, .012f * s, .001f, hair * .8f, nystreet::Front);
        if (glasses) k.hoop(m, c + Vec3(e * s, .05f * s, .012f), Vec3(0, 0, 1), .065f * s, .080f * s, kDark, 10);
    }
    k.tri(m, Vec3(0, 0, 1), c + Vec3(-.035f * s, -.08f * s, .010f), c + Vec3(.045f * s, -.08f * s, .010f), c + Vec3(.01f * s, .04f * s, .010f),
          skin * .78f);
    for (int i = 0; i < 5; ++i) {
        const float a = -.10f + .04f * (float)i;
        k.box(m, c.x + (a + .02f) * s, c.y + (-.19f + 1.8f * sq(a + .02f)) * s, c.z + .010f, .022f * s, .016f * s, .001f,
              i == 0 || i == 4 ? Vec3(.40f, .10f, .08f) : kWhite * 1.1f, nystreet::Front);
    }
}
// One sheet of paper: name, face, what is promised. hx by hy, facing +z.
void sheetOf(Kit& k, const Vec3& c, float hx, float hy, const SeasonCandidate& who, int look) {
    SimpleMeshData& m = k[S::Plaster];
    k.box(m, c.x, c.y, c.z, hx, hy, .003f, who.b * 1.02f, nystreet::Whole);
    if (look == 0) {                                            // the face over the name
        k.box(m, c.x, c.y + hy * .25f, c.z + .0035f, hx * .90f, hy * .62f, .0005f, lerp(who.a, who.b, .45f), nystreet::Front);
        face(k, c + Vec3(0, hy * .32f, .005f), hx * .78f, who);
        k.box(m, c.x, c.y - hy * .62f, c.z + .012f, hx, hy * .27f, .001f, who.a, nystreet::Front);
        words(k, m, who.short_, c + Vec3(0, -hy * .54f, .0145f), hy * .25f, who.b * 1.1f, hx * 1.8f);
        words(k, m, who.says, c + Vec3(0, -hy * .78f, .0145f), hy * .10f, who.b, hx * 1.8f);
    } else if (look == 1) {                                     // only words, as large as they go
        k.box(m, c.x, c.y + hy * .1f, c.z + .0035f, hx * .94f, hy * .52f, .0005f, who.a, nystreet::Front);
        words(k, m, who.short_, c + Vec3(0, hy * .12f, .006f), hy * .55f, who.b * 1.1f, hx * 1.7f, false, .2f);
        words(k, m, who.says, c + Vec3(0, -hy * .66f, .006f), hy * .22f, who.a, hx * 1.8f);
        words(k, m, "VOTE", c + Vec3(0, hy * .80f, .006f), hy * .20f, who.a, hx * 1.8f);
    } else {                                                    // stripes and a tick
        for (int i = 0; i < 5; ++i) k.box(m, c.x, c.y + hy * (.82f - .16f * (float)i), c.z + .0035f, hx, hy * .045f, .0005f, who.a, nystreet::Front);
        k.pipe(m, c + Vec3(hx * .30f, -hy * .02f, .012f), c + Vec3(hx * .08f, -hy * .30f, .012f), hx * .07f, who.a, 4);
        k.pipe(m, c + Vec3(hx * .08f, -hy * .30f, .012f), c + Vec3(-hx * .42f, hy * .28f, .012f), hx * .07f, who.a, 4);
        words(k, m, who.short_, c + Vec3(0, -hy * .66f, .006f), hy * .30f, who.a, hx * 1.8f, false, .2f);
    }
}

// ---- the election ------------------------------------------------------------------------
void bannerAcross(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // A cloth over the street between two wires, read from both ends of it. Holes are cut in
    // it for the wind, as people do who have lost one.
    const SeasonCandidate& w = standing(p.seed);
    const float h = p.size.x, sag = p.size.y;
    const std::vector<Vec3> top = hanging(Vec3(-h, 0, 0), Vec3(h, 0, 0), sag, 12);
    wire(k, top, .009f, kSteel);
    const float half = std::min(3.4f, h * .52f), y = -sag * (1.0f - sq(half / h)) - .06f, tall = 1.05f;
    SimpleMeshData& m = k[S::Plaster];
    const std::vector<Vec3> low = { { -h, -sag - tall, 0 }, { -half, y - tall, 0 }, { half, y - tall, 0 }, { h, -sag - tall, 0 } };
    wire(k, low, .006f, kSteel);
    const int n = 10;
    for (int i = 0; i < n; ++i) {
        const float a = -half + 2 * half * (float)i / (float)n, b = -half + 2 * half * (float)(i + 1) / (float)n;
        auto z = [&](float x) { return .05f * std::sin(2.3f * x + (float)(p.seed % 5u)); };
        auto t = [&](float x) { return -sag * (1.0f - sq(x / h)) - .06f; };
        k.sheet(m, Vec3(0, 0, 1), Vec3(a, y - tall, z(a)), Vec3(b, y - tall, z(b)), Vec3(b, t(b), z(b)), Vec3(a, t(a), z(a)), w.a, true);
    }
    for (bool back : { false, true }) {
        const float z = back ? -.062f : .062f;
        words(k, m, w.name, Vec3(0, y - .34f, z), .44f, w.b * 1.1f, half * 1.8f, back, .19f);
        words(k, m, w.says, Vec3(0, y - .82f, z), .20f, w.b, half * 1.8f, back);
    }
    (void)rng;
}
void posterRow(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Pasted on a blank wall or a hoarding, edge to edge, one over another; somebody has
    // been along with the other side's. x along the wall, size.y the height of a sheet.
    const float h = p.size.x, hy = p.size.y * .5f, hx = hy * .70f;
    const int n = std::max(1, (int)(h / hx));
    for (int i = 0; i < n; ++i) {
        const uint32_t side = rnd(rng) < .8f ? p.seed : p.seed + 1u;
        Kit q = k.in(n > 1 ? -h + hx + 2 * (h - hx) * (float)i / (float)(n - 1) : 0.0f, hy + .02f * pick(rng, -1, 1), .012f + .004f * (float)(i & 1));
        sheetOf(q, Vec3(0, 0, 0), hx * .97f, hy * .97f, standing(side), dice(rng, 3));
        if (rnd(rng) < .22f) {
            const float t = pick(rng, .3f, .8f);
            q.tri(q[S::Plaster], Vec3(0, .2f, 1), Vec3(hx * .97f, hy * .97f, .030f), Vec3(hx * (1 - t), hy * .97f, .030f),
                  Vec3(hx * .97f, hy * (1 - t), .030f), kCream * .8f);
            q.tri(q[S::Plaster], Vec3(0, .3f, 1), Vec3(hx * (1 - t), hy * .97f, .030f), Vec3(hx * .97f, hy * (1 - t), .030f),
                  Vec3(hx * .45f, hy * .30f, .09f), kCream);
        } // a corner that has come away
    }
}
void yardSigns(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // On wire legs in a front garden: one, or two that disagree.
    const int n = p.size.x > .7f ? 2 : 1;
    for (int i = 0; i < n; ++i) {
        Kit q = k.in(n > 1 ? -.45f + .9f * (float)i : 0.0f, 0, pick(rng, -.05f, .05f), pick(rng, -.25f, .25f));
        for (float e : { -.22f, .22f }) q.pipe(q[S::Brushed], Vec3(e, 0, 0), Vec3(e, .55f, 0), .005f, kSteel, 3);
        sheetOf(q, Vec3(0, .58f, .004f), .32f, .22f, standing(p.seed + (uint32_t)i), 1);
        Kit b = q.in(0, 0, 0, PI);
        sheetOf(b, Vec3(0, .58f, .004f), .32f, .22f, standing(p.seed + (uint32_t)i), 1);
    }
}
void voteTable(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Volunteers of one side: leaflets, badges, a parasol, a board with the candidate on it.
    const SeasonCandidate& w = standing(p.seed);
    SimpleMeshData& m = k[S::Plaster];
    table(k, 0, 0, .75f, .33f, .76f, &w.a);
    words(k, m, w.short_, Vec3(0, .46f, .372f), .20f, w.b * 1.1f, 1.3f, false, .2f);
    for (int i = 0; i < 5; ++i)
        k.box(m, -.55f + .22f * (float)i, .79f + .01f * (float)(i % 3), pick(rng, -.12f, .12f), .075f, .025f + .01f * (float)(i % 3), .105f,
              i & 1 ? kWhite : w.b, nystreet::Whole);
    k.lathe(m, .58f, .77f, .08f, { { .09f, 0 }, { .13f, .06f }, { 0, .045f } }, w.b, 10);
    for (int i = 0; i < 12; ++i)
        k.disc(m, Vec3(.58f + pick(rng, -.07f, .07f), .825f + .004f * (float)i, .08f + pick(rng, -.07f, .07f)), Vec3(pick(rng, -.3f, .3f), 1, .2f),
               .026f, i & 1 ? w.a * 1.3f : kWhite, 8);
    Kit q = k.in(1.10f, 0, -.05f, -.15f);
    for (float e : { -.3f, .3f }) {
        q.pipe(q[S::Wood], Vec3(e, 0, .06f), Vec3(e, 1.45f, 0), .016f, kWood, 4);
        q.pipe(q[S::Wood], Vec3(e, 1.4f, -.01f), Vec3(e, 0, -.42f), .014f, kWood, 4);
    }
    sheetOf(q, Vec3(0, .98f, .035f), .36f, .50f, w, 0);
    for (int i = 0; i < 4; ++i) {
        const Vec3 b(-.72f + .09f * (float)i, 1.55f + .18f * (float)(i % 2), -.22f + .07f * (float)i);
        k.pipe(m, Vec3(-.70f, .77f, -.2f), b, .003f, kWhite, 3);
        k.ball(m, b.x, b.y + .16f, b.z, .13f, .16f, .13f, i & 1 ? w.a * 1.5f : w.b, 5, 8);
    }
    k.solid(0, .38f, 0, .75f, .38f, .33f, Surface::Wood);
}
void voteSign(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // By the door of the hall where one votes, on the day itself and the week before.
    SimpleMeshData& m = k[S::Plaster];
    k.box(m, 0, .72f, .02f, .34f, .52f, .014f, kWhite, nystreet::Whole);
    for (float e : { -.31f, .31f }) k.pipe(k[S::Wood], Vec3(e, 1.2f, 0), Vec3(e, 0, -.38f), .016f, kWood, 4);
    for (float e : { -.31f, .31f }) k.pipe(k[S::Wood], Vec3(e, 1.2f, .02f), Vec3(e, 0, .06f), .016f, kWood, 4);
    k.box(m, 0, 1.08f, .036f, .34f, .16f, .001f, kThree[2], nystreet::Front);
    words(k, m, "VOTE", Vec3(0, 1.08f, .039f), .20f, kWhite, .58f, false, .2f);
    words(k, m, "HERE", Vec3(0, .80f, .037f), .18f, kThree[0], .58f, false, .2f);
    const bool left = p.seed & 1;
    k.box(m, 0, .53f, .037f, .17f, .030f, .001f, kThree[2], nystreet::Front);
    k.tri(m, Vec3(0, 0, 1), Vec3(left ? .15f : -.15f, .62f, .038f), Vec3(left ? .15f : -.15f, .44f, .038f), Vec3(left ? .28f : -.28f, .53f, .038f),
          kThree[2]);
    words(k, m, "SIX TO NINE", Vec3(0, .33f, .037f), .065f, kDark, .58f);
    k.solid(0, .6f, -.15f, .34f, .6f, .25f, Surface::Wood);
    (void)rng;
}

// ---- the pennant ----------------------------------------------------------------------------
void teamLamp(Kit& k, SimpleMeshData& m, const Vec3& c, float s, const Vec3& col) {
    // The team's mark: a harbour lantern in seven strokes.
    auto quad_ = [&](float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3) {
        k.sheet(m, Vec3(0, 0, 1), c + Vec3(x0, y0, 0) * s, c + Vec3(x1, y1, 0) * s, c + Vec3(x2, y2, 0) * s, c + Vec3(x3, y3, 0) * s, col);
    };
    quad_(-.34f, -.50f, .34f, -.50f, .30f, -.40f, -.30f, -.40f);
    quad_(-.26f, .22f, .26f, .22f, .34f, .30f, -.34f, .30f);
    quad_(-.28f, -.40f, -.20f, -.40f, -.18f, .22f, -.26f, .22f);
    quad_(.20f, -.40f, .28f, -.40f, .26f, .22f, .18f, .22f);
    quad_(-.24f, .30f, .24f, .30f, .08f, .44f, -.08f, .44f);
    quad_(-.05f, .44f, .05f, .44f, .05f, .56f, -.05f, .56f);
    k.tri(m, Vec3(0, 0, 1), c + Vec3(-.10f, -.32f, 0) * s, c + Vec3(.10f, -.32f, 0) * s, c + Vec3(0, .12f, 0) * s, col);
}
void pennantAcross(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    const float h = p.size.x;
    for (int i = 0; i < 2; ++i) {
        const std::vector<Vec3> l =
            hanging(Vec3(-h, .5f * (float)i, .5f * (float)i), Vec3(h, .5f * (float)i, .5f * (float)i), p.size.y * (1.0f - .3f * (float)i), 14);
        wire(k, l, .007f, kDark);
        flags(k, l, i ? .30f : .46f, i ? .42f : .72f, kTeam, 2, false, .20f);
    }
    if (p.seed & 1) {
        Kit q = k.in(0, -p.size.y - .95f, 0);
        q.box(q[S::Plaster], 0, 0, 0, 1.75f, .34f, .012f, kTeam[0], nystreet::Whole);
        for (bool b : { false, true }) words(q, q[S::Plaster], kSeasonTeam, Vec3(0, 0, b ? -.016f : .016f), .38f, kTeam[1] * 1.1f, 3.1f, b, .2f);
        for (float e : { -1.6f, 1.6f }) q.pipe(q[S::Metal], Vec3(e, .34f, 0), Vec3(e, .95f, 0), .005f, kDark, 3);
    }
    (void)rng;
}
void teamPost(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    const bool tall = p.size.y > 5.5f;
    const float y = tall ? 5.35f : 3.75f, w = tall ? .68f : .48f, drop = tall ? 1.8f : 1.10f;
    SimpleMeshData& m = k[S::Plaster];
    for (float yy : { y, y - drop }) k.pipe(k[S::Ironwork], Vec3(.05f, yy, 0), Vec3(.16f + w, yy, 0), .014f, kIron, 4);
    k.box(m, .12f + .5f * w, y - .5f * drop, 0, .5f * w, .5f * drop - .02f, .004f, kTeam[0], nystreet::Whole);
    for (float e : { 1.0f, -1.0f }) {
        Kit q = k.in(.12f + .5f * w, y - .5f * drop, 0, e > 0 ? 0.0f : PI);
        teamLamp(q, m, Vec3(0, .16f * drop, .008f), .52f * w, kTeam[1] * 1.1f);
        words(q, m, kSeasonTeam, Vec3(0, -.24f * drop, .008f), .12f, kTeam[1], w * .86f);
        words(q, m, "CHAMPIONS", Vec3(0, -.36f * drop, .008f), .09f, kWhite, w * .86f);
    }
    (void)rng;
}
void teamSheet(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // A bed sheet out of an upper window, painted by whoever lives there; it hangs by its corners.
    static const char* const says[6] = { "GO LANTERNS", "AT LAST", "GRANDPA SAW IT", "LIGHTS ON", "STILL AWAKE", "ONE MORE YEAR" };
    const float h = p.size.x, y = p.size.y;
    SimpleMeshData& m = k[S::Plaster];
    const int n = 8;
    auto at = [&](float u, float v) {
        return Vec3(-h + 2 * h * u, -y * v - .10f * std::sin(PI * u) * (1 - v), .07f + .035f * std::sin(5.0f * u + 2.0f * v) * v);
    };
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < 3; ++j) {
            const float a = (float)i / (float)n, b = (float)(i + 1) / (float)n, c = (float)j / 3.0f, d = (float)(j + 1) / 3.0f;
            k.sheet(m, Vec3(0, 0, 1), at(a, d), at(b, d), at(b, c), at(a, c), kWhite * (i & 1 ? 1.03f : .97f));
        }
    words(k, m, says[p.seed % 6u], Vec3(0, -y * .42f, .115f), y * .30f, kTeam[0], h * 1.75f, false, .2f);
    teamLamp(k, m, Vec3(-h * .75f, -y * .80f, .115f), y * .30f, kTeam[1]);
    teamLamp(k, m, Vec3(h * .75f, -y * .80f, .115f), y * .30f, kTeam[1]);
    (void)rng;
}
void kerbPaint(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Along the edge of a pavement in the two colours, and the mark on the flags beside it.
    const float h = p.size.x;
    const int n = (int)(h * 2 / 1.2f);
    for (int i = 0; i < n; ++i) {
        const float a = -h + 2 * h * (float)i / (float)n, b = -h + 2 * h * (float)(i + 1) / (float)n;
        k.flat(k[S::Plaster], a, .02f, b - .02f, .17f, .046f, kTeam[i & 1] * pick(rng, .85f, 1.05f));
    }
    if (p.seed & 1) {
        Kit q = k.in(0, .047f, 1.0f);
        SimpleMeshData& m = q[S::Plaster];
        for (int i = 0; i < 16; ++i) {
            const float a = TWO_PI * (float)i / 16.0f, b = TWO_PI * (float)(i + 1) / 16.0f;
            q.sheet(m, Vec3(0, 1, 0), circle(a, .62f), circle(b, .62f), circle(b, .54f), circle(a, .54f), kTeam[1]);
            q.tri(m, Vec3(0, 1, 0), Vec3(0, 0, 0), circle(a, .54f), circle(b, .54f), kTeam[0]);
        }
        q.tri(m, Vec3(0, 1, 0), Vec3(-.16f, .002f, .25f), Vec3(.16f, .002f, .25f), Vec3(0, .002f, -.30f), kTeam[1]);
    }
}
void giantCap(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Blown up by a fan, twice as wide as a car: before the stadium shop and on one square.
    SimpleMeshData& m = k[S::Plaster];
    const float r = p.size.x;
    for (int i = 0; i < 12; ++i)
        for (int j = 0; j < 5; ++j) {
            auto at = [&](int a, int b) {
                const float t = TWO_PI * (float)a / 12.0f, v = HALF_PI * (float)b / 5.0f;
                const float q = 1.0f + .05f * (a & 1 ? 1.0f : 0.0f) * std::cos(v);
                return Vec3(r * std::sin(t) * std::cos(v) * q, .22f + r * .82f * std::sin(v), r * std::cos(t) * std::cos(v) * q);
            };
            const Vec3 a = at(i, j), b = at(i + 1, j), c = at(i + 1, j + 1), d = at(i, j + 1);
            k.sheet(m, a + b + c + d - Vec3(0, .8f, 0), a, b, c, d, i / 2 % 2 ? kTeam[0] : kTeam[0] * 1.35f);
        }
    for (int i = 0; i < 10; ++i) {
        const float a = -1.15f + .23f * (float)i, b = a + .23f;
        const Vec3 A = circle(a, r) + Vec3(0, .30f, 0), B = circle(b, r) + Vec3(0, .30f, 0);
        auto o = [&](float t) { return Vec3(r * std::sin(t) * 1.02f, .20f, r * std::cos(t) + r * .75f * std::cos(t * 1.35f)); };
        k.sheet(m, Vec3(0, 1, 0), A, B, o(b), o(a), kTeam[1]);
        k.sheet(m, Vec3(0, -1, 0), A - Vec3(0, .10f, 0), B - Vec3(0, .10f, 0), o(b) - Vec3(0, .08f, 0), o(a) - Vec3(0, .08f, 0), kTeam[1] * .6f);
    }
    k.ball(m, 0, .25f + r * .83f, 0, .10f * r, .07f * r, .10f * r, kTeam[1], 4, 8);
    teamLamp(k, m, Vec3(0, .25f + r * .45f, r * .99f), r * .60f, kTeam[1] * 1.1f);
    for (int i = 0; i < 4; ++i) {
        const Vec3 q = circle(HALF_PI * (float)i + .8f, r * 1.35f);
        k.pipe(m, q, circle(HALF_PI * (float)i + .8f, r) + Vec3(0, .55f, 0), .008f, kWhite, 3);
    }
    k.solid(0, .5f * r, 0, r * .8f, .5f * r, r * .8f, Surface::Wood);
    (void)rng;
}
void scarfStall(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Scarves on a rail, caps in towers, foam hands: whoever sells them was here last year too.
    SimpleMeshData& m = k[S::Plaster];
    table(k, 0, 0, .95f, .36f, .80f, &kTeam[0]);
    for (float e : { -.95f, .95f }) k.pipe(k[S::Ironwork], Vec3(e, 0, -.34f), Vec3(e, 2.05f, -.34f), .017f, kIron, 5);
    k.pipe(k[S::Ironwork], Vec3(-.95f, 2.03f, -.34f), Vec3(.95f, 2.03f, -.34f), .015f, kIron, 5);
    for (int i = 0; i < 8; ++i) {
        const float x = -.80f + .22f * (float)i, y = 2.05f;
        for (int j = 0; j < 6; ++j) k.box(m, x, y - .09f - .17f * (float)j, -.31f, .070f, .084f, .010f, kTeam[(i + j) & 1], nystreet::Whole);
        for (int j = -2; j <= 2; ++j)
            k.pipe(m, Vec3(x + .027f * (float)j, y - 1.02f, -.31f), Vec3(x + .027f * (float)j, y - 1.12f, -.31f), .005f, kTeam[1], 3);
    }
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 3; ++j) {
            const float x = -.75f + .26f * (float)i, y = .81f + .055f * (float)j;
            k.lathe(m, x, y, .08f, { { .095f, 0 }, { .090f, .05f }, { .04f, .10f }, { 0, .11f } }, kTeam[(i + j) & 1], 9);
            k.box(m, x, y + .008f, .20f, .065f, .006f, .06f, kTeam[(i + j + 1) & 1], nystreet::Whole);
        }
    for (int i = 0; i < 2; ++i) {
        const float x = .42f + .30f * (float)i;
        k.box(m, x, 1.00f, .05f, .10f, .14f, .035f, kTeam[1], nystreet::Whole);
        k.box(m, x + .045f, 1.26f, .05f, .032f, .14f, .035f, kTeam[1], nystreet::Whole);
        k.box(m, x - .125f, 1.02f, .05f, .03f, .07f, .035f, kTeam[1], nystreet::Whole);
        words(k, m, "1", Vec3(x, 1.0f, .087f), .14f, kTeam[0]);
    }
    words(k, m, "ALL REAL WOOL", Vec3(0, .45f, .395f), .13f, kTeam[1], 1.6f);
    k.solid(0, .4f, 0, .95f, .4f, .36f, Surface::Wood);
    (void)p; (void)rng;
}

const Maker table_[] = {
    { SeasonItem::BannerAcross, "election banner", SeasonLayer::Hung, false, true, PM_ROOM(-s.x, s.x, -s.y - 1.2f, .1f, -.1f, .1f), bannerAcross },
    { SeasonItem::PosterRow, "posters", SeasonLayer::Small, false, false, PM_ROOM(-s.x, s.x, 0, s.y, 0, .12f), posterRow },
    { SeasonItem::YardSigns, "garden signs", SeasonLayer::Small, true, false, PM_ROOM(-s.x, s.x, 0, .85f, -.2f, .2f), yardSigns },
    { SeasonItem::VoteTable, "volunteers' table", SeasonLayer::Small, true, false, PM_ROOM(-.95f, 1.5f, 0, 2.1f, -1.05f, .4f), voteTable },
    { SeasonItem::VoteSign, "vote here", SeasonLayer::Small, true, false, PM_ROOM(-.36f, .36f, 0, 1.28f, -.42f, .1f), voteSign },
    { SeasonItem::PennantAcross, "pennants", SeasonLayer::Hung, false, true, PM_ROOM(-s.x, s.x, -s.y - 1.4f, .5f, -.2f, .7f), pennantAcross },
    { SeasonItem::TeamPost, "team flag", SeasonLayer::Stand, false, false, PM_ROOM(-.1f, .9f, 2.55f, 5.4f, -.12f, .12f), teamPost },
    { SeasonItem::TeamSheet, "painted sheet", SeasonLayer::Small, false, false, PM_ROOM(-s.x, s.x, -s.y, .05f, 0, .2f), teamSheet },
    { SeasonItem::KerbPaint, "painted kerb", SeasonLayer::Small, false, false, PM_ROOM(-s.x, s.x, 0, .05f, 0, 1.65f), kerbPaint },
    { SeasonItem::GiantCap, "giant cap", SeasonLayer::Stand, true, false, PM_ROOM(-s.x * 1.3f, s.x * 1.3f, 0, s.x * 1.2f, -s.x * 1.1f, s.x * 1.9f),
      giantCap },
    { SeasonItem::ScarfStall, "scarves", SeasonLayer::Small, true, false, PM_ROOM(-1.0f, 1.0f, 0, 2.1f, -1.05f, .42f), scarfStall },
};
} // namespace
Makers voteMakers() { return makersOf(table_); }

} // namespace nyseason
} // namespace pm
