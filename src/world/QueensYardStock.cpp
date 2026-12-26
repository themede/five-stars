// QueensYardStock.cpp - what runs on the goods lines: box cars, tanks, hoppers, open
// wagons, containers on flats, a caboose, a road diesel, a yard engine and a steam
// engine that has been kept. A body to be known by from afar, and the iron that shows
// when it stands in front of one.
#include "QueensElKit.h"

namespace pm {
namespace queenspart {
namespace rail {
namespace {
const Vec3 kFrame(.045f, .043f, .042f), kWheel(.20f, .17f, .15f), kLetter(.66f, .64f, .57f);
constexpr float kDeck = 1.12f;                     // of a wagon's floor over the rails

// A strip lying against a side: seen only from outside.
void lath(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& w, const Vec3& col) {
    Vec3 n = normalizeSafe(cross(b - a, w), Y);
    if (n.x * a.x < 0) n = -n;
    facing(m, n, a - w, b - w, b + w, a + w, col);
}

struct Car {
    NyPart &body, &fine;
    float half;
    SimpleMeshData& b(NySkin s = NySkin::Metal) { return body.of(s); }
    SimpleMeshData& f(NySkin s = NySkin::Metal) { return fine.of(s); }

    // A wheel seen from outside, and its tread.
    void wheel(float x, float z, float r, const Vec3& col = kWheel) {
        const float s = x > 0 ? 1.0f : -1.0f;
        for (int i = 0; i < 8; ++i) {
            const float a = TWO_PI * (float)i / 8, e = TWO_PI * (float)(i + 1) / 8;
            const Vec3 p(0, std::cos(a) * r, std::sin(a) * r), q(0, std::cos(e) * r, std::sin(e) * r), c(x, r, z);
            tri(f(), X * s, c, c + p, c + q, i & 1 ? col : col * .85f);
            facing(f(), p + q, c + p, c + q, c + q - X * (s * .13f), c + p - X * (s * .13f), kRailHead * .8f);
        }
    }
    void truck(float z, int axles = 2) {
        const float gap = axles == 2 ? .88f : 1.05f;
        for (int i = 0; i < axles; ++i) {
            const float w = z + gap * ((float)i * 2 - (float)(axles - 1));
            for (float s : { -.80f, .80f }) wheel(s, w, .44f);
            bar(f(), Vec3(-.72f, .44f, w), Vec3(.72f, .44f, w), Y * .06f, Z * .06f, kFrame);
        }
        const float e = gap * (float)(axles - 1) + .32f;
        for (float s : { -1.0f, 1.0f }) {
            bar(f(), Vec3(s * .98f, .62f, z - e), Vec3(s * .98f, .62f, z + e), X * .06f, Y * .09f, kFrame * 1.5f);
            for (int i = 0; i + 1 < axles; ++i) { const float m = z + gap * ((float)i * 2 - (float)(axles - 2));
                box(f(), Vec3(s * .98f, .40f, m), Vec3(.07f, .14f, .36f), kFrame * 1.8f); }
        }
        box(b(), Vec3(0, .82f, z), Vec3(.90f, .14f, .42f), kFrame);
    }
    void ends() {
        for (float s : { -1.0f, 1.0f }) {
            bar(f(), Vec3(0, .86f, s * (half - .3f)), Vec3(0, .86f, s * (half + .42f)), X * .08f, Y * .09f, kFrame * 1.6f);
            box(f(), Vec3(.03f, .86f, s * (half + .36f)), Vec3(.13f, .15f, .09f), kFrame * 2.2f);
        }
    }
    void sill(const Vec3& col = kFrame) { box(b(), Vec3(0, .98f, 0), Vec3(1.38f, .14f, half), col); }
    // A ladder on a side: two rails and rungs.
    void ladder(float x, float z, float y0, float y1) {
        for (float d : { -.2f, .2f }) lath(f(), Vec3(x, y0, z + d), Vec3(x, y1, z + d), Z * .02f, kLetter * .6f);
        for (float y = y0 + .15f; y < y1; y += .38f) lath(f(), Vec3(x, y, z - .2f), Vec3(x, y, z + .2f), Y * .018f, kLetter * .6f);
    }
    void name(float x, float y, float z, float high, const char* s, const Vec3& col = kLetter) { for (float d : { -1.0f, 1.0f }) text(b(),
        Vec3(d * x, y, z * d), X * d, high, s, col); }
    void small(float x, float y, float z, float high, const char* s, const Vec3& col = kLetter) { for (float d : { -1.0f, 1.0f }) text(f(),
        Vec3(d * x, y, z * d), X * d, high, s, col); }
};

void boxCar(Car& c, const Vec3& paint, const char* name, const char* number, int style) {
    const float w = 1.50f, top = 4.25f;
    c.sill(); c.truck(-c.half + 1.75f); c.truck(c.half - 1.75f); c.ends();
    box(c.b(), Vec3(0, .5f * (kDeck + top), 0), Vec3(w, .5f * (top - kDeck), c.half - .12f), paint);
    for (float s : { -1.0f, 1.0f }) facing(c.b(), Vec3(s * .16f, 1, 0), Vec3(s * (w + .05f), top - .01f, -c.half), Vec3(s * (w + .05f), top - .01f,
        c.half), Vec3(0, top + .24f, c.half), Vec3(0, top + .24f, -c.half), Vec3(.30f, .30f, .29f));
    for (float s : { -1.0f, 1.0f }) tri(c.b(), Z * s, Vec3(-w - .05f, top - .01f, s * (c.half - .1f)), Vec3(w + .05f, top - .01f,
        s * (c.half - .1f)), Vec3(0, top + .24f, s * (c.half - .1f)), paint * .8f);
    for (float s : { -1.0f, 1.0f }) {
        // A sliding door with its rail; ribs; ribbed ends.
        box(c.b(), Vec3(s * (w + .03f), .5f * (kDeck + top) - .05f, s * .15f), Vec3(.045f, .5f * (top - kDeck) - .15f, style == 1 ? 1.5f : 1.1f),
            paint * 1.18f);
        for (float y : { kDeck + .06f, top - .14f }) bar(c.f(), Vec3(s * (w + .07f), y, -2.9f), Vec3(s * (w + .07f), y, 2.9f), X * .035f, Y * .03f,
            paint * .6f);
        lath(c.f(), Vec3(s * (w + .10f), kDeck + .3f, s * .15f - .75f), Vec3(s * (w + .10f), top - .4f, s * .15f - .75f), Z * .025f, kLetter * .5f);
        for (int i = 0; i < 12; ++i) {
            const float z = -c.half + .55f + (2 * c.half - 1.1f) * (float)i / 11;
            if (std::fabs(z - s * .15f) < 1.65f) continue;
            lath(c.f(), Vec3(s * (w + .022f), kDeck, z), Vec3(s * (w + .022f), top, z), Z * .035f, paint * .72f);
        }
        for (int i = 0; i < 6; ++i) bar(c.f(), Vec3(-w + .1f, kDeck + .4f + .5f * (float)i, s * (c.half - .10f)),
            Vec3(w - .1f, kDeck + .4f + .5f * (float)i, s * (c.half - .10f)), Z * .04f, Y * .06f, paint * .85f);
        c.ladder(s * (w + .05f), s * (c.half - .45f), 1.0f, top - .1f);
        c.ladder(s * (w + .05f), -s * (c.half - .45f), 1.0f, 2.4f);
    }
    c.name(w + .035f, 2.95f, -.5f * c.half - .45f, std::min(.62f, 4.6f / (.95f * (float)std::strlen(name))), name);
    c.small(w + .035f, 2.35f, -.5f * c.half - .45f, .26f, number);
    if (style == 2) for (float s : { -1.0f, 1.0f }) facing(c.b(), X * s, Vec3(s * (w + .028f), 1.55f, -c.half + .2f), Vec3(s * (w + .028f), 1.55f,
        c.half - .2f), Vec3(s * (w + .028f), 1.95f, c.half - .2f), Vec3(s * (w + .028f), 1.95f, -c.half + .2f), Vec3(.60f, .44f, .08f));
}

void tankCar(Car& c, const Vec3& paint, const Vec3& band, const char* name, const char* number) {
    const float r = 1.36f, y = kDeck + r + .02f, l = c.half - .55f;
    c.sill(); c.truck(-c.half + 1.7f); c.truck(c.half - 1.7f); c.ends();
    rod(c.b(), Vec3(0, y, -l + .35f), Vec3(0, y, l - .35f), r, r, paint, 12);
    for (float s : { -1.0f, 1.0f }) { rod(c.b(), Vec3(0, y, s * (l - .35f)), Vec3(0, y, s * (l - .06f)), r, r * .72f, paint * .95f, 12); }
    rod(c.b(), Vec3(0, y, -.9f), Vec3(0, y, .9f), r + .015f, r + .015f, band, 12);
    rod(c.b(), Vec3(0, y + r - .1f, 0), Vec3(0, y + r + .42f, 0), .48f, .48f, paint * .9f, 9);
    rod(c.f(), Vec3(0, y + r + .42f, 0), Vec3(0, y + r + .52f, 0), .30f, .26f, kFrame * 3, 10);
    for (float s : { -1.0f, 1.0f }) {
        // Saddles, a gangway round the dome, handrails down the side.
        box(c.b(), Vec3(0, kDeck + .22f, s * (l - .7f)), Vec3(1.15f, .22f, .22f), kFrame);
        bar(c.f(), Vec3(s * (r + .06f), y + .25f, -l + .4f), Vec3(s * (r + .06f), y + .25f, l - .4f), X * .02f, Y * .02f, kLetter * .8f);
        box(c.f(), Vec3(s * .85f, y + r - .02f, 0), Vec3(.36f, .025f, 1.1f), kFrame * 3);
        for (float z : { -1.05f, 1.05f }) beam(c.f(), Vec3(s * 1.18f, y + r, z), Vec3(s * 1.18f, y + r + .9f, z), .018f, kLetter * .8f);
        beam(c.f(), Vec3(s * 1.18f, y + r + .9f, -1.05f), Vec3(s * 1.18f, y + r + .9f, 1.05f), .018f, kLetter * .8f);
        c.ladder(s * (r + .07f), 0, 1.0f, y + r - .1f);
        // Letters on the round of it: a flat board would be cheaper, and nobody paints one.
    }
    c.name(r + .02f, y - .10f, -2.6f, std::min(.55f, 3.4f / (.95f * (float)std::strlen(name))), name, band * .3f + kLetter * .7f);
    c.small(r + .02f, y - .10f, 2.6f, .26f, number, kLetter);
}

void hopper(Car& c, const Vec3& paint, bool covered, const char* name, const char* number) {
    const float w = 1.52f, top = covered ? 4.35f : 3.65f, l = c.half - .15f, belly = 1.95f;
    c.sill(); c.truck(-c.half + 1.6f); c.truck(c.half - 1.6f); c.ends();
    for (float s : { -1.0f, 1.0f }) {
        facing(c.b(), X * s, Vec3(s * w, belly, -l), Vec3(s * w, belly, l), Vec3(s * w, top, l), Vec3(s * w, top, -l), paint);
        // The ends slope in over the trucks to the chutes between.
        facing(c.b(), Vec3(0, -.8f, s), Vec3(-w, belly, s * l), Vec3(w, belly, s * l), Vec3(w, .75f, s * 1.3f), Vec3(-w, .75f, s * 1.3f),
            paint * .7f);
        facing(c.b(), Z * s, Vec3(-w, belly, s * l), Vec3(w, belly, s * l), Vec3(w, top, s * l), Vec3(-w, top, s * l), paint * .92f);
        facing(c.b(), X * s, Vec3(s * w, belly, -l), Vec3(s * w, belly, l), Vec3(s * w, .75f, 1.3f), Vec3(s * w, .75f, -1.3f), paint * .9f);
        for (float z : { -.75f, .75f }) box(c.f(), Vec3(s * .75f, .62f, z), Vec3(.5f, .14f, .4f), kFrame * 1.6f);
        for (int i = 0; i < 9; ++i) { const float z = -l + .12f + (2 * l - .24f) * (float)i / 8; bar(c.f(), Vec3(s * (w + .04f), belly - .05f, z),
            Vec3(s * (w + .04f), top, z), X * .045f, Z * .05f, paint * .85f); }
        bar(c.f(), Vec3(s * (w + .03f), top - .03f, -l), Vec3(s * (w + .03f), top - .03f, l), X * .07f, Y * .07f, paint * 1.1f);
        c.ladder(s * (w + .10f), s * (l - .35f), 1.0f, top - .1f);
    }
    if (covered) {
        for (float s : { -1.0f, 1.0f }) facing(c.b(), Vec3(s * .25f, 1, 0), Vec3(s * w, top, -l), Vec3(s * w, top, l), Vec3(0, top + .32f, l),
            Vec3(0, top + .32f, -l), paint * 1.05f);
        for (float s : { -1.0f, 1.0f }) tri(c.b(), Z * s, Vec3(-w, top, s * l), Vec3(w, top, s * l), Vec3(0, top + .32f, s * l), paint * .9f);
        for (int i = 0; i < 4; ++i) rod(c.f(), Vec3(0, top + .25f, -4.2f + 2.8f * (float)i), Vec3(0, top + .46f, -4.2f + 2.8f * (float)i), .38f,
            .36f, paint * .8f, 9);
    } else {                                       // heaped with coal, two humps
        facing(c.b(), Y, Vec3(-w + .05f, top - .35f, -l + .05f), Vec3(w - .05f, top - .35f, -l + .05f), Vec3(w - .05f, top - .35f, l - .05f),
            Vec3(-w + .05f, top - .35f, l - .05f), Vec3(.025f, .025f, .028f));
        for (float z : { -.5f * l, .48f * l }) ball(c.b(NySkin::Stone), Vec3(.05f, top - .40f, z), Vec3(1.35f, .62f, .52f * l),
            Vec3(.030f, .030f, .034f), 5, 9);
    }
    c.name(w + .035f, covered ? 3.25f : 2.75f, 0, std::min(.66f, 7.5f / (.95f * (float)std::strlen(name))), name);
    c.small(w + .035f, covered ? 2.6f : 2.25f, -.5f * l, .26f, number);
}

void gondola(Car& c) {
    const Vec3 paint(.26f, .12f, .075f);
    const float w = 1.46f, top = 2.45f, l = c.half - .1f;
    c.sill(); c.truck(-c.half + 1.7f); c.truck(c.half - 1.7f); c.ends();
    for (float s : { -1.0f, 1.0f }) {
        box(c.b(), Vec3(s * w, .5f * (kDeck + top), 0), Vec3(.05f, .5f * (top - kDeck), l), paint);
        box(c.b(), Vec3(0, .5f * (kDeck + top), s * l), Vec3(w, .5f * (top - kDeck), .05f), paint * .9f);
        for (int i = 0; i < 11; ++i) lath(c.f(), Vec3(s * (w + .075f), kDeck, -l + .2f + (2 * l - .4f) * (float)i / 10), Vec3(s * (w + .075f), top,
            -l + .2f + (2 * l - .4f) * (float)i / 10), Z * .05f, paint * .75f);
    }
    // Scrap: beams, plate, a wheel or two.
    uint32_t r = 0x51u;
    for (int i = 0; i < 26; ++i) {
        const Vec3 at(pick(r, -.9f, .9f), 1.5f + .035f * (float)i, pick(r, -l + 1.4f, l - 1.4f)), d = heading(pick(r, -.7f, .7f)) + Y * pick(r,
            -.25f, .25f);
        bar(i < 14 ? c.b() : c.f(), at - normalize(d) * pick(r, .7f, 1.4f), at + normalize(d) * pick(r, .7f, 1.4f), cross(Y, normalize(d)) * pick(r,
            .05f, .30f), Y * .05f, (i % 3 ? kRust : kSteel) * pick(r, .5f, 1.2f));
    }
    facing(c.b(), Y, Vec3(-w, 1.55f, -l), Vec3(w, 1.55f, -l), Vec3(w, 1.55f, l), Vec3(-w, 1.55f, l), kRust * .5f);
    c.name(w + .06f, 1.65f, 0, .48f, "SALTWATER IRON");
}

void container(Car& c, float y, float z, float l, const Vec3& paint, const char* name) {
    const float w = 1.22f, h = 1.295f;
    box(c.b(), Vec3(0, y + h, z), Vec3(w, h, l), paint);
    for (float s : { -1.0f, 1.0f }) {
        const int n = (int)(l * 2 / .62f);
        for (int i = 0; i < n; ++i) lath(c.f(), Vec3(s * (w + .012f), y + .14f, z - l + .3f + .62f * (float)i),
            Vec3(s * (w + .012f), y + 2 * h - .14f, z - l + .3f + .62f * (float)i), Z * .09f, paint * .82f);
        for (float e : { -1.0f, 1.0f }) box(c.f(), Vec3(s * (w - .03f), y + h, z + e * (l - .03f)), Vec3(.06f, h + .01f, .06f), paint * .7f);
        text(c.b(), Vec3(s * (w + .03f), y + 1.25f, z), X * s, std::min(.72f, 1.7f * l / (.95f * (float)std::strlen(name))), name, kLetter);
        for (float d : { -.7f, -.25f, .25f, .7f }) bar(c.f(), Vec3(d, y + .12f, z + s * (l + .03f)), Vec3(d, y + 2 * h - .12f, z + s * (l + .03f)),
            X * .02f, Z * .02f, kLetter * .8f);
    }
}
void flat(Car& c, int load) {
    c.truck(-c.half + 1.7f); c.truck(c.half - 1.7f); c.ends();
    box(c.b(), Vec3(0, .98f, 0), Vec3(load ? 1.05f : 1.45f, .14f, c.half), load ? Vec3(.40f, .28f, .05f) : kFrame * 1.5f);
    if (load == 1) { container(c, kDeck + .02f, -.5f * c.half + .05f, .5f * c.half - .25f, Vec3(.09f, .19f, .33f), "BLUE HERON");
        container(c, kDeck + .02f, .5f * c.half - .05f, .5f * c.half - .25f, Vec3(.44f, .15f, .06f), "ORSA LINE"); }
    if (load == 2) { container(c, kDeck + .02f, 0, c.half - .55f, Vec3(.13f, .30f, .20f), "HALVORSEN SEA");
        container(c, kDeck + 2.63f, 0, c.half - .55f, Vec3(.46f, .45f, .42f), "PELAGO"); }
    if (load) return;
    for (int r = 0; r < 3; ++r) for (int i = 0; i < 5 - r; ++i)          // trunks between stakes
        rod(c.b(NySkin::Planks), Vec3(-1.0f + .5f * (float)i + .25f * (float)r, kDeck + .28f + .44f * (float)r, -c.half + .6f),
            Vec3(-1.0f + .5f * (float)i + .25f * (float)r, kDeck + .28f + .44f * (float)r, c.half - .6f), .25f, .23f,
            Vec3(.25f, .17f, .105f) * (1 + .1f * (float)((i + r) % 3)), 8);
    for (float s : { -1.0f, 1.0f }) for (int i = 0; i < 6; ++i) bar(c.f(),
        Vec3(s * 1.38f, 1.0f, -c.half + 1.2f + (2 * c.half - 2.4f) * (float)i / 5), Vec3(s * 1.38f, 2.75f,
        -c.half + 1.2f + (2 * c.half - 2.4f) * (float)i / 5), X * .05f, Z * .05f, kPlank);
}

void caboose(Car& c) {
    const Vec3 paint(.46f, .075f, .04f);
    const float l = c.half - .9f, w = 1.42f, top = 3.55f;
    c.sill(); c.truck(-c.half + 1.7f); c.truck(c.half - 1.7f); c.ends();
    box(c.b(NySkin::Planks), Vec3(0, .5f * (kDeck + top), 0), Vec3(w, .5f * (top - kDeck), l), paint);
    box(c.b(), Vec3(0, top + .06f, 0), Vec3(w + .14f, .06f, c.half), kFrame * 2);
    box(c.b(NySkin::Wood), Vec3(0, top + .52f, .6f), Vec3(1.15f, .42f, 1.25f), paint);
    box(c.b(), Vec3(0, top + .97f, .6f), Vec3(1.30f, .05f, 1.45f), kFrame * 2);
    for (float s : { -1.0f, 1.0f }) {
        for (float z : { -2.6f, -1.0f, 1.9f }) { box(c.b(), Vec3(s * (w + .005f), 2.55f, z), Vec3(.02f, .38f, .30f), kPane);
            box(c.f(NySkin::Wood), Vec3(s * (w + .02f), 2.12f, z), Vec3(.04f, .04f, .38f), kLetter); }
        box(c.b(), Vec3(s * 1.155f, top + .56f, .6f), Vec3(.02f, .24f, .9f), kPane);
        for (float x : { -1.3f, 1.3f }) bar(c.f(), Vec3(x, 1.1f, s * (c.half - .06f)), Vec3(x, top, s * (c.half - .06f)), X * .025f, Z * .025f,
            Vec3(.60f, .46f, .08f));
        for (float y : { 1.65f, 2.05f }) beam(c.f(), Vec3(-1.3f, y, s * (c.half - .06f)), Vec3(1.3f, y, s * (c.half - .06f)), .02f,
            Vec3(.60f, .46f, .08f));
        rod(c.fine.glow, Vec3(1.25f, 2.95f, s * (c.half - .03f)), Vec3(1.25f, 2.95f, s * (c.half + .05f)), .09f, .09f, Vec3(1.0f, .06f, .03f), 8);
        for (int i = 0; i < 24; ++i) lath(c.f(NySkin::Planks), Vec3(s * (w + .008f), kDeck, -l + 2 * l * ((float)i + .5f) / 24),
            Vec3(s * (w + .008f), top, -l + 2 * l * ((float)i + .5f) / 24), Z * .012f, paint * .6f);
    }
    rod(c.f(), Vec3(.7f, top, -2.0f), Vec3(.7f, top + .8f, -2.0f), .08f, .08f, kFrame * 2, 7);
    c.name(w + .05f, 1.45f, .3f, .36f, "COLDHARBOR 88");
}

const Vec3 kNavy(.05f, .10f, .20f), kSun(.66f, .45f, .06f);
void diesel(Car& c) {                              // a road engine: cab forward, long hood behind, six axles
    const float h = c.half;
    c.truck(-h + 2.9f, 3); c.truck(h - 2.9f, 3); c.ends();
    box(c.b(), Vec3(0, 1.28f, 0), Vec3(1.45f, .20f, h), kFrame);
    rod(c.b(), Vec3(0, .82f, -1.7f), Vec3(0, .82f, 1.7f), .62f, .62f, kFrame * 1.6f, 10);
    const float rear = -h + 1.0f, cab0 = h - 5.0f, cab1 = h - 2.6f, nose = h - 1.0f, top = 4.15f;
    box(c.b(), Vec3(0, .5f * (1.48f + top), .5f * (rear + cab0)), Vec3(.98f, .5f * (top - 1.48f), .5f * (cab0 - rear)), kNavy);
    box(c.b(), Vec3(0, 2.95f, .5f * (cab0 + cab1)), Vec3(1.46f, 1.47f, .5f * (cab1 - cab0)), kNavy);
    box(c.b(), Vec3(0, 4.46f, .5f * (cab0 + cab1)), Vec3(1.50f, .05f, .5f * (cab1 - cab0) + .1f), kNavy * .7f);
    box(c.b(), Vec3(0, 2.10f, .5f * (cab1 + nose)), Vec3(1.05f, .62f, .5f * (nose - cab1)), kNavy);
    for (float s : { -1.0f, 1.0f }) {
        facing(c.b(), X * s, Vec3(s * 1.0f, 1.9f, rear), Vec3(s * 1.0f, 1.9f, cab0), Vec3(s * 1.0f, 2.35f, cab0), Vec3(s * 1.0f, 2.35f, rear), kSun);
        box(c.b(), Vec3(s * 1.465f, 3.45f, .5f * (cab0 + cab1)), Vec3(.02f, .42f, .85f), kPane);
        box(c.b(), Vec3(s * .72f, 3.62f, cab1 + .005f), Vec3(.52f, .34f, .02f), kPane);
        for (int i = 0; i < 9; ++i) { const float z = rear + .9f + (cab0 - rear - 1.8f) * (float)i / 8;
            box(c.f(), Vec3(s * .99f, 3.0f, z), Vec3(.02f, .48f, .42f), kNavy * (i & 1 ? 1.5f : 1.25f)); }
        for (int i = 0; i < 10; ++i) lath(c.f(), Vec3(s * 1.005f, 3.62f, rear + .5f + .16f * (float)i), Vec3(s * 1.005f, 4.05f,
            rear + .5f + .16f * (float)i), Z * .05f, kFrame);
        for (float y : { 1.95f, 2.45f }) beam(c.f(), Vec3(s * 1.42f, y, rear), Vec3(s * 1.42f, y, cab0), .018f, kSun);
        for (int i = 0; i < 7; ++i) beam(c.f(), Vec3(s * 1.42f, 1.48f, lerpf(rear, cab0, (float)i / 6)), Vec3(s * 1.42f, 2.45f,
            lerpf(rear, cab0, (float)i / 6)), .018f, kSun);
        for (float e : { -1.0f, 1.0f }) for (int i = 0; i < 3; ++i) box(c.f(), Vec3(s * 1.36f, .45f + .28f * (float)i, e * (h - .25f)),
            Vec3(.16f, .02f, .16f), kSun);
        rod(c.fine.glow, Vec3(s * .16f, 2.90f, nose), Vec3(s * .16f, 2.90f, nose + .03f), .10f, .09f, Vec3(1.0f, .93f, .75f), 8);
        text(c.b(), Vec3(s * 1.03f, 2.72f, -.6f), X * s, .72f, "NORTHWAY", kSun);
        text(c.f(), Vec3(s * 1.485f, 2.25f, .5f * (cab0 + cab1)), X * s, .40f, "4417", kSun);
    }
    box(c.f(), Vec3(0, 2.90f, nose - .06f), Vec3(.36f, .16f, .06f), kFrame * 2);
    for (float z : { rear + 1.4f, rear + 3.1f }) rod(c.f(), Vec3(0, top, z), Vec3(0, top + .10f, z), .62f, .62f, kFrame * 1.6f, 12);
    box(c.f(), Vec3(0, top + .16f, -1.2f), Vec3(.30f, .16f, .55f), kFrame);
    for (float s : { -1.0f, 1.0f }) for (int i = 0; i < 5; ++i) facing(c.b(), Z * s, Vec3(-1.4f + .56f * (float)i, .65f, s * (h + .005f)),
        Vec3(-1.12f + .56f * (float)i, .65f, s * (h + .005f)), Vec3(-.84f + .56f * (float)i, 1.45f, s * (h + .005f)), Vec3(-1.12f + .56f * (float)i,
        1.45f, s * (h + .005f)), kSun);
}
void switcher(Car& c) {                            // the yard's own: a high cab at one end and a short hood
    const Vec3 paint(.52f, .19f, .035f);
    const float h = c.half;
    c.truck(-h + 1.9f); c.truck(h - 1.9f); c.ends();
    box(c.b(), Vec3(0, 1.22f, 0), Vec3(1.42f, .20f, h), kFrame);
    box(c.b(), Vec3(0, 2.32f, 1.0f), Vec3(.86f, .90f, h - 1.7f), paint);
    box(c.b(), Vec3(0, 2.72f, -h + 1.7f), Vec3(1.44f, 1.30f, 1.15f), paint);
    box(c.b(), Vec3(0, 4.07f, -h + 1.7f), Vec3(1.55f, .05f, 1.3f), kFrame * 2);
    for (float s : { -1.0f, 1.0f }) {
        box(c.b(), Vec3(s * 1.445f, 3.32f, -h + 1.7f), Vec3(.02f, .42f, .85f), kPane);
        for (float d : { -1.0f, 1.0f }) box(c.b(), Vec3(s * 1.0f, 3.45f, -h + 1.7f + d * 1.155f), Vec3(.34f, .34f, .02f), kPane);
        for (int i = 0; i < 6; ++i) box(c.f(), Vec3(s * .87f, 2.3f, -.9f + 1.0f * (float)i), Vec3(.02f, .6f, .40f), paint * (i & 1 ? .8f : 1.15f));
        beam(c.f(), Vec3(s * 1.38f, 2.35f, -h + 2.9f), Vec3(s * 1.38f, 2.35f, h - .1f), .018f, kLetter);
        for (int i = 0; i < 6; ++i) beam(c.f(), Vec3(s * 1.38f, 1.42f, lerpf(-h + 2.9f, h - .1f, (float)i / 5)), Vec3(s * 1.38f, 2.35f,
            lerpf(-h + 2.9f, h - .1f, (float)i / 5)), .018f, kLetter);
        text(c.f(), Vec3(s * 1.47f, 2.25f, -h + 1.7f), X * s, .44f, "MY 6", kLetter);
        for (float e : { -1.0f, 1.0f }) for (int i = 0; i < 5; ++i) if (s > 0) facing(c.b(), Z * e, Vec3(-1.4f + .56f * (float)i, .7f,
            e * (h + .005f)), Vec3(-1.12f + .56f * (float)i, .7f, e * (h + .005f)), Vec3(-.84f + .56f * (float)i, 1.41f, e * (h + .005f)),
            Vec3(-1.12f + .56f * (float)i, 1.41f, e * (h + .005f)), kLetter);
    }
    rod(c.f(), Vec3(0, 3.2f, 2.0f), Vec3(0, 3.75f, 2.0f), .16f, .18f, kFrame * 1.5f, 9);
    rod(c.fine.glow, Vec3(0, 2.95f, h - .72f), Vec3(0, 2.95f, h - .68f), .15f, .14f, Vec3(1.0f, .93f, .75f), 10);
    ball(c.fine.glow, Vec3(0, 4.22f, -h + 1.7f), Vec3(.09f, .11f, .09f), Vec3(1.0f, .55f, .05f), 5, 8);
}
void steam(Car& c) {                               // four coupled wheels a side and a tender, black and brass
    const Vec3 black(.030f, .031f, .034f), brass(.58f, .42f, .13f), red(.42f, .05f, .03f);
    const float h = c.half, r = .92f, y = 2.45f, front = h - .6f, cab = -.9f;
    rod(c.b(), Vec3(0, y, cab), Vec3(0, y, front), r, r * .94f, black * 1.3f, 16);
    rod(c.b(), Vec3(0, y, front), Vec3(0, y, front + .12f), r * .80f, r * .70f, black * 2, 16);
    for (float z : { cab + 1.2f, cab + 3.0f, front - 1.7f }) rod(c.f(), Vec3(0, y, z), Vec3(0, y, z + .07f), r + .014f, r + .014f, brass, 16);
    lathe(c.b(), Vec3(0, y + r * .8f, front - .9f), { { .26f, 0 }, { .20f, .3f }, { .20f, .95f }, { .33f, 1.3f }, { .30f, 1.4f }, { .16f, 1.38f } },
        black * 1.3f, 12);
    lathe(c.f(), Vec3(0, y + r * .9f, cab + 3.9f), { { .34f, 0 }, { .34f, .3f }, { .22f, .55f }, { 0, .62f } }, brass, 12);
    lathe(c.f(), Vec3(0, y + r * .9f, cab + 2.1f), { { .30f, 0 }, { .30f, .3f }, { .18f, .5f }, { 0, .55f } }, black * 1.5f, 12);
    rod(c.fine.glow, Vec3(0, y + r + .32f, front + .05f), Vec3(0, y + r + .32f, front + .12f), .17f, .16f, Vec3(1.0f, .9f, .65f), 10);
    box(c.f(), Vec3(0, y + r + .32f, front - .08f), Vec3(.20f, .20f, .13f), black * 1.6f);
    box(c.b(), Vec3(0, 1.20f, .5f * (cab + h)), Vec3(1.32f, .06f, .5f * (h - cab)), red);
    box(c.b(), Vec3(0, .95f, .5f * (cab + h) - .3f), Vec3(.45f, .30f, .5f * (h - cab) - .4f), black);
    // Cab with a wide roof; behind it the tender, heaped.
    for (float s : { -1.0f, 1.0f }) {
        box(c.b(), Vec3(s * 1.32f, 1.95f, cab - .7f), Vec3(.04f, .70f, .85f), black * 1.4f);
        for (float z : { cab + .10f, cab - 1.50f }) box(c.b(), Vec3(s * 1.32f, 3.0f, z), Vec3(.04f, .40f, .05f), black * 1.4f);
        text(c.f(), Vec3(s * 1.375f, 1.85f, cab - .7f), X * s, .36f, "318", brass);
        for (int i = 0; i < 4; ++i) {
            const float z = cab + .9f + 1.45f * (float)i;
            c.wheel(s * .80f, z, .68f, red);
            rod(c.f(), Vec3(s * .80f, .68f, z), Vec3(s * .87f, .68f, z), .16f, .15f, brass * .7f, 8);
        }
        bar(c.f(), Vec3(s * .90f, .50f, cab + .9f), Vec3(s * .90f, .50f, cab + 5.25f), X * .025f, Y * .06f, Vec3(.46f, .46f, .47f));
        rod(c.b(), Vec3(s * .98f, .95f, front - .9f), Vec3(s * .98f, .95f, front + .15f), .30f, .30f, black * 1.4f, 11);
        beam(c.f(), Vec3(s * .98f, .85f, front - .9f), Vec3(s * .92f, .55f, cab + 3.8f), .035f, Vec3(.46f, .46f, .47f));
        c.wheel(s * .80f, front - .2f, .36f, red);
        beam(c.f(), Vec3(s * 1.0f, y + .45f, cab + .2f), Vec3(s * .97f, y + .45f, front - .2f), .016f, brass);
        text(c.b(), Vec3(s * 1.36f, 2.05f, -h + 2.6f), X * s, .38f, "LAKE AND PRAIRIE", brass);
        box(c.b(), Vec3(0, .35f, h - .1f), Vec3(1.2f, .06f, .10f), red);
    }
    box(c.b(), Vec3(0, 2.50f, cab + .14f), Vec3(1.30f, 1.25f, .04f), black * 1.5f);
    box(c.b(), Vec3(0, 3.45f, cab - .75f), Vec3(1.45f, .05f, 1.05f), black * 1.8f);
    const float t0 = -h + .3f, t1 = cab - 2.1f;
    box(c.b(), Vec3(0, 2.0f, .5f * (t0 + t1)), Vec3(1.34f, .80f, .5f * (t1 - t0)), black * 1.4f);
    ball(c.b(NySkin::Stone), Vec3(0, 2.72f, .5f * (t0 + t1) + .3f), Vec3(1.15f, .52f, .40f * (t1 - t0)), Vec3(.028f, .028f, .030f), 5, 9);
    box(c.b(), Vec3(0, 1.05f, .5f * (t0 + t1)), Vec3(1.2f, .14f, .5f * (t1 - t0) + .1f), black);
    c.truck(t0 + 1.2f); c.truck(t1 - 1.2f);
    c.ends();
}
} // namespace

StockSize stockSize(Stock s) {
    switch (s) {
    case Stock::Box: case Stock::BoxB: case Stock::BoxC: return { 7.3f, 4.5f };
    case Stock::Tank: case Stock::TankB: return { 6.7f, 4.4f };
    case Stock::Hopper: return { 6.6f, 3.8f };
    case Stock::HopperB: return { 6.8f, 4.8f };
    case Stock::Gondola: return { 7.0f, 2.5f };
    case Stock::Flat: return { 7.2f, 2.8f };
    case Stock::Stack: case Stock::StackB: return { 7.5f, 5.3f };
    case Stock::Caboose: return { 5.4f, 4.6f };
    case Stock::Diesel: return { 8.9f, 4.5f };
    case Stock::Switcher: return { 6.2f, 4.2f };
    default: return { 8.6f, 4.3f };
    }
}
void stock(Stock s, NyPart& body, NyPart& fine) {
    Car c{ body, fine, stockSize(s).half };
    switch (s) {
    case Stock::Box:      boxCar(c, Vec3(.33f, .105f, .06f), "COLDHARBOR", "CH 40718", 0); break;
    case Stock::BoxB:     boxCar(c, Vec3(.075f, .20f, .155f), "LAKE AND PRAIRIE", "LP 22065", 1); break;
    case Stock::BoxC:     boxCar(c, Vec3(.075f, .13f, .26f), "NORTHWAY", "NW 9134", 2); break;
    case Stock::Tank:     tankCar(c, Vec3(.040f, .040f, .043f), Vec3(.50f, .10f, .05f), "PENDRY OIL", "PX 118"); break;
    case Stock::TankB:    tankCar(c, Vec3(.54f, .53f, .49f), Vec3(.10f, .26f, .34f), "MILDEN DAIRY", "MD 73"); break;
    case Stock::Hopper:   hopper(c, Vec3(.115f, .105f, .10f), false, "SALTWATER", "TW 60331"); break;
    case Stock::HopperB:  hopper(c, Vec3(.47f, .44f, .36f), true, "ORRIN GRAIN", "OG 5502"); break;
    case Stock::Gondola:  gondola(c); break;
    case Stock::Flat:     flat(c, 0); break;
    case Stock::Stack:    flat(c, 1); break;
    case Stock::StackB:   flat(c, 2); break;
    case Stock::Caboose:  caboose(c); break;
    case Stock::Diesel:   diesel(c); break;
    case Stock::Switcher: switcher(c); break;
    default:              steam(c); break;
    }
}
} // namespace rail
} // namespace queenspart
} // namespace pm
