// QueensStudioStage.cpp - the inside of stage 3 on a day when two films share it: a living
// room with one wall missing, the corridor of a ship that never left the ground, the people's
// chairs and lamps in the dark between them, a catwalk overhead. And the store where every
// lamp, crown and rubber lobster waits for its next film.
#include "QueensStudioKit.h"

namespace pm { namespace queenspart { namespace works {
namespace {
const Vec3 kDark(.085f, .085f, .09f), kPaper(.20f, .34f, .30f);

// A cable from a to b on the floor, never quite straight.
void cable(Pen& p, float x0, float z0, float x1, float z1, uint32_t seed) {
    Vec3 last(x0, .06f, z0); const float a = pick(seed, .3f, .9f), f = pick(seed, 3, 7);
    for (int i = 1; i <= 9; ++i) { const float u = (float)i / 9;
        const Vec3 q(lerpf(x0, x1, u) + a * std::sin(f * u) * (1 - u), .06f, lerpf(z0, z1, u) + a * std::sin(f * u * .7f + 1) * (1 - u) * u * 2);
        p.pipe(K::Moulded, last, q, .022f, i % 9 == 0 ? ink::orange : ink::black, 3); last = q; }
}

// Three walls of a living room, 9 x 6.5 m, open to the cameras at +z. h: the middle of its back wall.
void livingRoom(Hand h) {
    Pen &t = h.trim, &k = h.kit; const float w = 4.6f, d = 6.4f, high = 3.4f;
    const Coat paper{ K::Plaster, kPaper }, raw{ K::Wood, kPlank * .9f };
    wallAt(t, -w, w, 0, high, -.12f, 0, { { -3.6f, -1.7f, .95f, 2.6f }, { 2.6f, 3.6f, .02f, 2.2f } }, paper, raw, Surface::Wood);
    flank(t, 1, -w, -d, 0, 0, high, .12f, { { -4.6f, -3.0f, .95f, 2.5f } }, paper, raw, Surface::Wood);
    flank(t, -1, w, 0, d, 0, high, .12f, {}, paper, raw, Surface::Wood);
    flatBack(k, -w, 2.3f, high, -.12f, -1);
    // Stripes in the paper, a rail, skirting; the floor of boards; a rug.
    for (int i = 0; i < 24; ++i) { const float x = -w + .2f + .385f * (float)i; if ((x > -3.8f && x < -1.6f) || (x > 2.4f && x < 3.8f)) continue;
        k.face(k.of(K::Paper), x - .05f, x + .05f, .9f, high, .006f, kPaper * 1.35f);
    } k.slab(K::SignBoard, -w, 2.55f, .84f, .92f, 0, .04f, ink::cream, fAll & ~fB); k.slab(K::SignBoard, -w, 2.55f, 0, .16f, 0, .03f, ink::cream, fAll & ~fB);
    for (int i = 0; i < 16; ++i) t.floor(K::Wood, -w + .575f * (float)i, -w + .575f * (float)(i + 1), 0, d, .055f,
        ink::oak * (.75f + .08f * (float)((i * 3) % 4))); k.floor(K::Plaster, -2.4f, 1.6f, 1.6f, 4.8f, .068f, ink::wine * 1.3f);
    k.floor(K::Plaster, -2.1f, 1.3f, 1.9f, 4.5f, .074f, ink::cream * .8f); k.floor(K::Plaster, -1.8f, 1.0f, 2.2f, 4.2f, .080f, ink::wine * 1.1f);
    // Out of the window a painted garden, a yard behind it, lit from below. Nobody ever looks left.
    t.face(t.of(K::Plaster), -5.0f, -.4f, 0, 3.2f, -1.7f, ink::sky * 1.2f);
    t.face(t.of(K::Plaster), -5.0f, -.4f, 0, 1.4f, -1.69f, ink::leaf * 1.6f);
    for (int i = 0; i < 5; ++i) t.disc(t.of(K::Grass), Vec3(-4.6f + .95f * (float)i, 1.55f + .16f * (float)(i % 3), -1.68f + .004f * (float)i),
        Vec3(0, 0, 1), .55f, ink::leaf * (1.4f + .3f * (float)(i % 2)), 11);
    for (float x : { -3.6f, -2.65f, -1.7f }) k.slab(K::SignBoard, x - .04f, x + .04f, .95f, 2.6f, -.09f, .03f, ink::cream);
    for (float y : { .95f, 1.8f, 2.6f }) k.slab(K::SignBoard, -3.64f, -1.66f, y - .04f, y + .04f, -.09f, .03f, ink::cream, fAll);
    for (float x : { -3.85f, -1.45f }) for (int i = 0; i < 4; ++i) k.pipe(K::Plaster, Vec3(x - .21f + .14f * (float)i, .3f, .1f),
        Vec3(x - .21f + .14f * (float)i, 2.75f, .08f), .08f, ink::red * (i & 1 ? .7f : .85f), 5);
    k.pipe(K::Wood, Vec3(-4.2f, 2.78f, .1f), Vec3(-1.1f, 2.78f, .1f), .03f, ink::brass, 5);
    // A fireplace that glows, a mirror, a clock; two shelves of spines glued together.
    t.slab(K::Stone, -.75f, 1.55f, 0, 1.25f, 0, .38f, ink::cream); k.face(k.of(K::Plaster), -.2f, 1.0f, .1f, .9f, .386f, ink::black);
    k.slab(K::Stone, -.9f, 1.7f, 1.25f, 1.33f, 0, .48f, ink::cream, fAll); h.solid(-.75f, 1.55f, 0, 1.3f, 0, .4f);
    for (int i = 0; i < 4; ++i) nymesh::tri(k.glow(), k.f.z, k.at(Vec3(-.05f + .25f * (float)i, .15f, .39f)),
        k.at(Vec3(.22f + .25f * (float)i, .15f, .39f)), k.at(Vec3(.08f + .25f * (float)i, .45f + .12f * (float)(i % 3), .39f)),
        Vec3(1, .40f, .08f)); nyshop::clock(k, .4f, 1.62f, .35f, .17f);
    k.slab(K::Wood, -.35f, 1.15f, 1.95f, 2.95f, 0, .05f, ink::brass, fAll & ~fB);
    k.face(k.of(K::Metal), -.25f, 1.05f, 2.05f, 2.85f, .055f, ink::mirror); h.lamp(.4f, .8f, 1.0f, Vec3(1, .5f, .2f), 12, 4);
    // Settee, armchair, low table with a tray, lamps, a piano without insides, a stair to nothing.
    const Vec3 plush(.34f, .11f, .08f); k.slab(K::Plaster, -1.9f, .5f, .12f, .46f, 4.0f, 4.85f, plush, fAll);
    k.slab(K::Plaster, -1.9f, .5f, .46f, .95f, 4.65f, 4.9f, plush, fAll);
    for (float x : { -1.95f, .33f }) k.slab(K::Plaster, x, x + .22f, .12f, .66f, 3.95f, 4.9f, plush * .9f, fAll);
    for (float x : { -1.68f, -.98f, -.28f }) k.slab(K::Plaster, x, x + .58f, .46f, .56f, 4.02f, 4.62f, plush * 1.25f, fAll);
    h.solid(-1.95f, .55f, 0, .42f, 4.0f, 4.65f, Surface::Wood); h.solid(-1.95f, .55f, 0, .95f, 4.65f, 4.9f, Surface::Wood);
    h.seat(-.7f, 0, 4.1f, 0, -1, "Sit down on the set");
    k.slab(K::Varnished, -1.4f, .1f, .36f, .42f, 2.6f, 3.3f, ink::walnut, fAll);
    for (float x : { -1.35f, .0f }) for (float z : { 2.65f, 3.2f }) k.slab(K::Varnished, x, x + .05f, .06f, .36f, z, z + .05f, ink::walnut);
    h.solid(-1.4f, .1f, 0, .42f, 2.6f, 3.3f, Surface::Wood); nyshop::cup(h.bits, -.9f, .42f, 2.9f, ink::white);
    nyshop::cup(h.bits, -.4f, .42f, 3.05f, ink::white); h.bits.ball(K::Moulded, -.65f, .56f, 2.95f, .13f, .13f, .13f, ink::cream, 5, 8);
    nyshop::chair(k.in(2.2f, .06f, 2.2f, 3), ink::walnut, true); { Pen f = k.in(-4.1f, 0, 3.6f, 1);
        f.slab(K::SignBoard, -.75f, .75f, .06f, 1.25f, -.35f, .25f, ink::black * 2, fSides | fT);
        f.slab(K::SignBoard, -.75f, .75f, .68f, .76f, .25f, .55f, ink::black * 2, fAll);
        f.slab(K::Moulded, -.7f, .7f, .76f, .785f, .28f, .53f, ink::white, fF | fT);
        for (int i = 0; i < 9; ++i) h.bits.in(-4.1f, 0, 3.6f, 1).slab(K::Plaster, -.6f + .145f * (float)i, -.54f + .145f * (float)i, .785f, .80f,
            .28f, .42f, ink::black); f.solid(-.75f, .75f, 0, 1.25f, -.35f, .5f, Surface::Wood); }
    for (int i = 0; i < 9; ++i) { const float z = 5.6f - .27f * (float)i, y = .2f * (float)(i + 1);
        t.slab(K::Wood, 3.5f, 4.45f, 0, y, z - .27f, z, ink::oak * .9f); h.solid(3.5f, 4.45f, 0, y, z - .27f, z, Surface::Wood);
        k.pipe(K::SignBoard, Vec3(3.54f, y, z - .13f), Vec3(3.54f, y + .85f, z - .13f), .025f, ink::cream, 4);
    } k.pipe(K::Varnished, Vec3(3.54f, 1.05f, 5.5f), Vec3(3.54f, 2.72f, 3.2f), .04f, ink::walnut, 5);
    t.slab(K::Wood, 3.5f, 4.45f, 1.7f, 1.8f, 2.4f, 3.2f, ink::oak, fAll); h.solid(3.5f, 4.45f, 1.65f, 1.8f, 2.4f, 3.2f, Surface::Wood);
    k.pipe(K::Bronze, Vec3(-3.9f, .06f, 1.0f), Vec3(-3.9f, 1.55f, 1.0f), .02f, ink::brass, 5);
    k.pipe(k.of(K::Moulded), Vec3(-3.9f, 1.45f, 1.0f), Vec3(-3.9f, 1.85f, 1.0f), .30f, .17f, ink::cream, 10);
    k.pipe(k.glow(), Vec3(-3.9f, 1.46f, 1.0f), Vec3(-3.9f, 1.5f, 1.0f), .2f, .2f, kWarm, 8);
    h.look(1.6f, 0, 5.3f, "Scene 41: she comes down a stair that stops at the ceiling");
}

// A ship's passage 14 m long, its frames eight-sided. h: the middle of its open end, looking out.
void corridor(Hand h) {
    Pen &t = h.trim, &k = h.kit; const float w = 1.45f, high = 2.7f, len = 14; const Vec3 hull(.52f, .55f, .57f), trim(.30f, .33f, .36f);
    const Vec3 ring[8] = { { -w + .5f, 0, 0 }, { -w, .6f, 0 }, { -w, high - .7f, 0 }, { -w + .6f, high, 0 }, { w - .6f, high, 0 }, {
            w, high - .7f, 0 }, { w, .6f, 0 }, { w - .5f, 0, 0 } };
    t.floor(K::Metal, -w + .4f, w - .4f, -len, 0, .06f, trim);
    for (int i = 0; i < 28; ++i) k.floor(K::Enamel, -.55f, .55f, -.5f * (float)i - .42f, -.5f * (float)i - .08f, .066f, ink::black * 2);
    for (int i = 0; i < 7; ++i) {
        const float z0 = -2.0f * (float)i, z1 = z0 - 2.0f;
        for (int j = 0; j < 7; ++j) { const Vec3 a = ring[j], b = ring[j + 1], mid = (a + b) * .5f, in = Vec3(0, 1.3f, 0) - mid;
            const bool window = i == 3 && j == 1;
            if (!window) { t.sheet(t.of(K::Plaster), in, a + Vec3(0, 0, z0), b + Vec3(0, 0, z0), b + Vec3(0, 0, z1), a + Vec3(0, 0, z1),
                    hull * (j == 3 ? .8f : 1.0f));
                t.sheet(t.of(K::Wood), -in, a * 1.02f + Vec3(0, 0, z0), b * 1.02f + Vec3(0, 0, z0), b * 1.02f + Vec3(0, 0, z1),
                    a * 1.02f + Vec3(0, 0, z1), kPlank * .8f); }
            // The frame between two lengths: a rib that stands in, its edge lit.
            const Vec3 a2 = a + in * .10f, b2 = b + in * .10f;
            k.sheet(k.of(K::Metal), in, a2 + Vec3(0, 0, z0), b2 + Vec3(0, 0, z0), b2 + Vec3(0, 0, z0 - .28f), a2 + Vec3(0, 0, z0 - .28f), trim);
            for (float q : { 1.0f, -1.0f }) k.sheet(k.of(K::Metal), Vec3(0, 0, q), a + Vec3(0, 0, q > 0 ? z0 : z0 - .28f),
                b + Vec3(0, 0, q > 0 ? z0 : z0 - .28f), b2 + Vec3(0, 0, q > 0 ? z0 : z0 - .28f), a2 + Vec3(0, 0, q > 0 ? z0 : z0 - .28f), trim); }
        for (float q : { -1.0f, 1.0f }) {
            k.slab(k.glow(), q * (w - .06f) - .02f, q * (w - .06f) + .02f, 1.92f, 1.98f, z1 + .1f, z0 - .4f, i == 4 ? ink::neonRed : kCool, fAll);
            for (int j = 0; j < 3; ++j) { const float y = .8f + .36f * (float)j;
                h.bits.slab(K::Metal, q * (w - .04f) - .03f, q * (w - .04f) + .03f, y, y + .28f, z1 + .3f + .1f * (float)j, z0 - .6f,
                    j == 1 ? ink::orange * .8f : trim * 1.3f, fAll);
                h.bits.slab(h.bits.glow(), q * (w - .08f) - .015f, q * (w - .08f) + .015f, y + .08f, y + .14f, z1 + .5f,
                    z1 + .5f + .12f * (float)(1 + (i + j) % 4), (i + j) % 3 ? ink::neonGreen : ink::neonBlue, fAll); } }
        if (i % 2 == 0) h.lamp(0, 2.3f, z0 - 1, i == 4 ? Vec3(1, .3f, .25f) : kCool, 22, 6);
    }
    // Through the one window, stars: a black cloth with holes in it.
    t.sheet(t.of(K::Plaster), Vec3(1, 0, 0), Vec3(-w - .9f, .2f, -5.6f), Vec3(-w - .9f, .2f, -8.4f), Vec3(-w - .9f, 2.6f, -8.4f),
        Vec3(-w - .9f, 2.6f, -5.6f), ink::black, true); uint32_t seed = 2001;
    for (int i = 0; i < 26; ++i) { const float y = pick(seed, .5f, 2.4f), z = pick(seed, -8.2f, -5.8f), r = pick(seed, .008f, .02f);
        h.bits.slab(h.bits.glow(), -w - .88f, -w - .87f, y - r, y + r, z - r, z + r, ink::white, fR); }
    for (float q : { -1.0f, 1.0f }) h.solid(q * w - .06f, q * w + .06f, 0, high, -len, 0, Surface::Wood);
    h.solid(-w, w, high, high + .12f, -len, 0, Surface::Wood);
    // The far door, half open for the last six months; its hazard stripes.
    t.slab(K::Metal, -w, -.45f, .06f, high, -len - .1f, -len, trim * 1.2f, fAll);
    t.slab(K::Metal, .45f + .4f, w, .06f, high, -len - .1f, -len, trim * 1.2f, fAll);
    h.solid(-w, -.45f, 0, high, -len - .1f, -len, Surface::Metal); h.solid(.85f, w, 0, high, -len - .1f, -len, Surface::Metal);
    for (int i = 0; i < 6; ++i) {
        k.slab(K::Moulded, -.60f, -.46f, .2f + .36f * (float)i, .38f + .36f * (float)i, -len, -len + .01f, ink::yellow, fF);
    } letters(k, "DECK 7", -1.0f, 1.9f, -len + .012f, .16f, .8f, ink::black);
    // Outside: legs and ply, and what holds it up.
    for (int i = 0; i < 5; ++i) for (float q : { -1.0f, 1.0f }) { const float z = -.6f - 3.2f * (float)i;
        k.slab(K::Planks, q * (w + .14f) - .05f, q * (w + .14f) + .05f, 0, high + .2f, z - .05f, z + .05f, kPlank, fSides | fT);
        k.pipe(K::Planks, Vec3(q * (w + .2f), 1.9f, z), Vec3(q * (w + 1.0f), .04f, z), .045f, kPlank, 4); }
    h.look(0, 0, 1.3f, "The good ship Persephone. Mind the end: it is plywood");
}
} // namespace

void stageInside(Hand h) {
    Pen &t = h.trim, &k = h.kit, &b = h.bulk; const float w = kStageHalf - .4f, d = kStageDeep - .4f, high = kStageHigh; uint32_t seed = 313;
    b.floor(K::Pavement, -w, w, -d, -.4f, .032f, Vec3(.17f, .165f, .16f)); b.floor(K::Pavement, -4, 4, -.4f, 0, .032f, Vec3(.17f, .165f, .16f));
    h.room(-w, w, 0, high + 4.6f, -d, -.4f, "Stage 3", .10f, .5f);
    // Quilted walls: long black pads, one torn.
    for (float q : { -1.0f, 1.0f }) { Pen f = beside(t, -q, q * w); for (int i = 0; i < 16; ++i) { const float a = -q * (1.9f + 3.3f * (float)i);
            f.slab(K::Moulded, a - 1.55f, a + 1.55f, .3f, 6.2f, 0, .10f, kDark * (i % 3 ? 1.0f : 1.25f), fAll & ~fB); } }
    livingRoom(h.in(-11.5f, 0, -40)); corridor(h.in(5.5f, 0, -30));
    // A wall of green, and its floor of the same, two crosses for the machine to find.
    { Pen f = t.in(-20.3f, 0, -15, 1); f.slab(K::Plaster, -6, 6, .04f, 5.6f, 0, .1f, Vec3(.08f, .52f, .14f), fAll & ~fB);
        f.floor(K::Plaster, -6, 6, .1f, 4.4f, .045f, Vec3(.08f, .52f, .14f));
        for (float x : { -3.0f, 0.0f, 3.0f }) for (float y : { 1.6f, 3.6f }) {
            f.face(f.of(K::Moulded), x - .2f, x + .2f, y - .02f, y + .02f, .105f, ink::white);
            f.face(f.of(K::Moulded), x - .02f, x + .02f, y - .2f, y + .2f, .108f, ink::white);
        } h.solid(-20.4f, -20.1f, 0, 5.6f, -21, -9, Surface::Wood); }
    k.ball(K::Plaster, -17.9f, .55f, -15, .55f, .55f, .55f, ink::orange, 7, 11); h.solid(-18.3f, -17.5f, 0, 1.0f, -15.4f, -14.6f, Surface::Wood);
    h.look(-16.2f, 0, -15, "This will be a planet. For now it is a beach ball");
    // Cameras on rails before the room, lamps on stands, somebody's chairs, the screens they watch.
    { Hand c = h.in(-11.8f, 0, -29.5f, 2); filmCamera(c.kit, true); c.solid(-.45f, .45f, 0, 1.6f, -.9f, .6f, Surface::Metal);
        for (float x : { -.45f, .45f }) h.kit.slab(K::Brushed, -11.8f + x - .03f, -11.8f + x + .03f, .035f, .07f, -31.5f, -25.5f, ink::steel,
            fT | fR | fL); for (int i = 0; i < 9; ++i) h.kit.slab(K::Wood, -12.4f, -11.2f, .033f, .045f, -31.3f + .7f * (float)i,
            -31.15f + .7f * (float)i, kPlank, fT); }
    filmCamera(k.in(-7.6f, .03f, -31.0f, 2), false); h.solid(-7.95f, -7.25f, 0, 1.7f, -31.4f, -30.5f, Surface::Metal);
    filmCamera(k.in(4.0f, .03f, -25.5f, 2), true); h.solid(3.5f, 4.5f, 0, 1.6f, -26.1f, -24.6f, Surface::Metal);
    struct L { float x, z, high, yaw; };
    for (const L& q : { L{ -15.9f, -32, 2.6f, 2.6f }, L{ -8.0f, -29.3f, 3.0f, -2.8f }, L{ 2.6f, -27, 2.4f, 2.7f }, L{ 9.0f, -28, 2.8f, -2.7f },
            L{ -16.8f, -20.5f, 2.8f, -.9f }, L{ -16.8f, -9.6f, 2.8f, -2.2f } }) { lightStand(k, q.x, q.z, q.high, q.yaw, true);
        h.solid(q.x - .2f, q.x + .2f, 0, q.high, q.z - .2f, q.z + .2f, Surface::Metal);
        cable(h.bits, q.x, q.z, .5f + pick(seed, -1, 1), -20 + pick(seed, -2, 2), seed + 3); }
    h.lamp(-11.5f, 4.6f, -34, kWarm, 190, 13); h.lamp(-14.5f, 4.5f, -14.5f, ink::white * 1.3f, 150, 12); h.lamp(4.5f, 4.5f, -24, kCool, 120, 12);
    h.lamp(0, 9, -8, kCool, 160, 18);
    directorsChair(h, -10.2f, -26.4f, 2, "DIRECTOR", ink::black * 3, "Sit in the director's chair");
    directorsChair(h, -9.1f, -26.2f, 2, "ARDEN", ink::red, "Sit in Miss Arden's chair"); directorsChair(h, -13.6f, -26.0f, 2, "MOTHER", ink::blue);
    directorsChair(h, 2.4f, -23.6f, 2, "CAPTAIN", ink::green * 1.6f, "Sit in the captain's chair");
    { Pen m = k.in(-14.9f, 0, -27.6f, 2); m.slab(K::Enamel, -.9f, .9f, .1f, .95f, -.35f, .35f, ink::black * 3, fAll);
        for (float x : { -.45f, .45f }) { m.slab(K::Moulded, x - .38f, x + .38f, 1.0f, 1.55f, -.12f, 0, ink::black * 2, fAll);
            m.face(m.glow(), x - .34f, x + .34f, 1.04f, 1.50f, .004f, x < 0 ? Vec3(.16f, .26f, .22f) : Vec3(.28f, .16f, .10f));
        } h.solid(-15.8f, -14.0f, 0, 1.55f, -27.95f, -27.25f, Surface::Metal); }
    // The clapper on its case; a microphone on a pole; a table with coffee and four kinds of biscuit.
    k.slab(K::Softwood, -11.0f, -10.4f, .03f, .33f, -28.0f, -27.6f, ink::pine, fAll);
    k.slab(K::SignBoard, -10.92f, -10.5f, .33f, .62f, -27.82f, -27.80f, ink::black * 2, fAll);
    for (int i = 0; i < 5; ++i) k.slab(K::Wood, -10.92f + .084f * (float)i, -10.85f + .084f * (float)i, .64f, .70f, -27.83f, -27.79f,
        i & 1 ? ink::black : ink::white, fAll); k.pipe(K::Enamel, Vec3(-6.2f, 1.9f, -29.6f), Vec3(-9.8f, 2.9f, -34.0f), .018f, ink::black * 2, 4);
    k.pipe(K::Plaster, Vec3(-9.7f, 2.87f, -33.9f), Vec3(-10.1f, 2.80f, -34.4f), .06f, ink::steel * .6f, 7);
    lightStand(k, -6.2f, -29.6f, 1.75f, 0, false);
    Dice g(1212); { Hand c = h.in(-14, 0, -2.4f, 2); c.kit.slab(K::Moulded, -2.4f, 2.4f, .05f, .86f, -.4f, .4f, ink::white, fSides);
        c.kit.slab(K::Moulded, -2.45f, 2.45f, .86f, .9f, -.45f, .45f, ink::white, fAll); c.solid(-2.4f, 2.4f, 0, .9f, -.4f, .4f, Surface::Wood);
        for (float x : { -1.8f, -1.3f }) c.kit.turnedOn(K::Metal, x, .9f, 0, { { .16f, 0 }, { .16f, .4f }, { .08f, .5f }, { 0, .52f } },
            ink::chrome, 9); for (int i = 0; i < 9; ++i) nyshop::cup(c.bits, -.9f + .16f * (float)i, .9f, .15f * (float)(i % 3) - .15f,
            i & 1 ? ink::white : ink::red);
        for (int i = 0; i < 4; ++i) {
            c.bits.disc(c.bits.of(K::Moulded), Vec3(.75f + .42f * (float)i, .915f, 0), Vec3(0, 1, 0), .19f, ink::cream, 10);
            for (int j = 0; j < 5; ++j) c.bits.ball(K::Plaster, .75f + .42f * (float)i + g.in(-.1f, .1f), .94f, g.in(-.1f, .1f), .05f, .025f, .05f,
                ink::card * (.6f + .3f * (float)i), 3, 6);
        } place(h.s.out, NyUse::Shop, c.at(0, 0, 1.0f), "Catering: whatever the crew left", c.yaw(0, -1), (int)ShopKind::Coffee); }
    // Flats of other films leaning on the wall, a ladder, cases on wheels.
    for (int i = 0; i < 6; ++i) { const float x = 11.0f + .32f * (float)i, z = -9 - .7f * (float)i;
        static const Vec3 col[6] = { { .52f, .40f, .28f }, { .20f, .34f, .46f }, { .50f, .46f, .40f }, { .36f, .10f, .09f }, {
                .46f, .48f, .30f }, { .30f, .30f, .34f } };
        t.sheet(t.of(K::Plaster), Vec3(-1, .15f, 0), Vec3(x, .04f, z), Vec3(x, .04f, z - 3.4f), Vec3(x + .55f, 3.9f, z - 3.4f),
            Vec3(x + .55f, 3.9f, z), col[i], true); } h.solid(11.0f, 13.3f, 0, 3.8f, -15.9f, -9.0f, Surface::Wood);
    for (int i = 0; i < 7; ++i) { const float x = 15.6f + (i % 2 ? 1.2f : 0), z = -5.0f - 1.1f * (float)(i / 2), y = i > 4 ? .9f : 0;
        k.slab(K::Moulded, x - .55f, x + .55f, y + .08f, y + .85f, z - .4f, z + .4f, i % 3 ? ink::black * 3 : ink::blue, fAll);
        for (float q : { -.53f, .53f }) k.slab(K::Brushed, x + q - .03f, x + q + .03f, y + .06f, y + .87f, z - .42f, z + .42f, ink::steel, fAll);
    } h.solid(15.0f, 17.4f, 0, 1.0f, -8.9f, -4.6f, Surface::Metal);
    // The catwalk: two sides and two crossings of grating, lamps hung under, a stair up the east wall.
    const float cy = 7.6f;
    auto deck = [&](float x0, float x1, float z0, float z1) { t.slab(K::Ironwork, x0, x1, cy - .12f, cy, z0, z1, ink::iron * 2.4f, fAll);
        h.solid(x0, x1, cy - .2f, cy, z0, z1, Surface::Metal); };
    auto guard = [&](const Vec3& a, const Vec3& c) { const float l = length(c - a); const int n = std::max(1, (int)(l / 2.2f));
        for (float y : { .55f, 1.05f }) t.pipe(K::Enamel, a + kUp * y, c + kUp * y, .022f, ink::yellow * .8f, 3);
        for (int i = 0; i <= n; ++i) t.pipe(K::Enamel, lerp(a, c, (float)i / n), lerp(a, c, (float)i / n) + kUp * 1.05f, .022f, ink::yellow * .8f,
            3); h.solid(std::min(a.x, c.x) - .03f, std::max(a.x, c.x) + .03f, cy, cy + 1.05f, std::min(a.z, c.z) - .03f, std::max(a.z, c.z) + .03f,
            Surface::Metal); };
    const float x0 = w - 1.5f, zA = -14, zB = -38; deck(-w + .1f, -w + 1.6f, -d + 2, -3); deck(x0, w - .1f, -d + 2, -16.42f);
    deck(-w + 1.6f, x0, zA - .7f - 3, zA + .7f - 3); deck(-w + 1.6f, x0, zB - .7f, zB + .7f);
    for (const auto& z : { std::pair<float, float>{ -d + 2, zB - .7f }, { zB + .7f, zA - 3.7f }, { zA - 2.3f,
                -3.0f } }) guard(Vec3(-w + 1.6f, cy, z.first), Vec3(-w + 1.6f, cy, z.second));
    for (const auto& z : { std::pair<float, float>{ -d + 2, zB - .7f }, { zB + .7f, zA - 3.7f } }) guard(Vec3(x0, cy, z.first),
        Vec3(x0, cy, z.second));
    for (float z : { zA - 3.7f, zA - 2.3f, zB - .7f, zB + .7f }) guard(Vec3(-w + 1.6f, cy, z), Vec3(x0, cy, z));
    for (float z : { zA - 3, zB }) for (int i = 0; i < 8; ++i) { const float x = -15 + 4.2f * (float)i;
        k.pipe(K::Ironwork, Vec3(x, cy - .12f, z), Vec3(x, cy - .6f, z), .025f, ink::iron, 4);
        k.pipe(k.of(K::Enamel), Vec3(x, cy - .55f, z), Vec3(x, cy - 1.0f, z + (z < -30 ? .25f : -.25f)), .15f, .22f, ink::black * 3, 8);
        k.disc(i % 3 ? k.glow() : k.of(K::Metal), Vec3(x, cy - 1.0f, z + (z < -30 ? .25f : -.25f)), Vec3(0, -1, z < -30 ? .5f : -.5f), .2f,
            i % 3 ? Vec3(1, .88f, .66f) : ink::pane, 8); }
    for (float z = -d + 3; z < -3; z += 6) for (float q : { -1.0f, 1.0f }) if (q < 0 || z < -17) t.pipe(K::Metal, Vec3(q * (w - .9f), cy, z),
        Vec3(q * (w - .9f), high + (q * q > .9f ? 1.2f : 0), z), .03f, ink::iron, 3);
    const int n = 39; for (int i = 0; i < n; ++i) { const float y = cy * (float)(i + 1) / n, z = -5.9f - .27f * (float)i;
        k.slab(K::Ironwork, x0, w - .1f, y - .06f, y, z - .28f, z, ink::iron * 2.4f, fAll);
        h.solid(x0, w - .1f, std::max(0.0f, y - .4f), y, z - .28f, z, Surface::Metal);
        if (i % 5 == 0) k.pipe(K::Enamel, Vec3(x0, y, z - .18f), Vec3(x0, y + 1.0f, z - .18f), .022f, ink::yellow * .8f, 3);
    } t.pipe(K::Enamel, Vec3(x0, 1.2f, -6.0f), Vec3(x0, cy + 1.0f, -16.4f), .025f, ink::yellow * .8f, 3);
    t.pipe(K::Ironwork, Vec3(x0, .1f, -5.9f), Vec3(x0, cy - .1f, -16.6f), .06f, ink::iron * 2, 4);
    place(h.s.out, NyUse::Look, h.at(-3, cy, zB), "From up here nothing has a ceiling");
    // Under the roof the trusses, seen when one looks up.
    for (int i = 0; i < 8; ++i) { const float z = -4.0f - 6.6f * (float)i; Vec3 last(-w, high, z);
        for (int j = 1; j <= 8; ++j) { const float a = PI * (float)j / 8; const Vec3 q(-w * std::cos(a), high + 4.7f * std::sin(a), z);
            t.pipe(K::Ironwork, last, q, .08f, ink::iron * 2, 4); if (j < 8) t.pipe(K::Ironwork, q, Vec3(q.x, high, z), .04f, ink::iron * 2, 3);
            last = q; } t.pipe(K::Ironwork, Vec3(-w, high, z), Vec3(w, high, z), .08f, ink::iron * 2, 4); }
}

namespace {
Vec3 oneOf(Dice& g, std::initializer_list<Vec3> l) { return *(l.begin() + g.n((int)l.size())); }
// One odd thing, about .35 m wide, on a shelf at y.
void prop(Pen& p, Dice& g, int kind, float x, float y, float z) {
    const Vec3 brass = ink::brass, plaster(.62f, .60f, .54f);
    switch (kind % 15) {
    // a bust
    case 0: p.turnedOn(K::Plaster, x, y, z, { { .11f, 0 }, { .08f, .1f }, { .14f, .18f }, { .05f, .27f } }, plaster, 8);
    p.ball(K::Plaster, x, y + .36f, z, .085f, .12f, .10f, plaster, 4, 6); break;
    case 1: p.turnedOn(K::Metal, x, y, z, { { .10f, 0 }, { .03f, .04f }, { .03f, .22f }, { .02f, .24f } }, brass, 7);
    p.pipe(p.of(K::Moulded), Vec3(x, y + .22f, z), Vec3(x, y + .42f, z), .15f, .08f, oneOf(g, { ink::red, ink::green, ink::cream }), 9); break;
    // a telephone
    case 2: p.slab(K::Plaster, x - .12f, x + .12f, y, y + .10f, z - .1f, z + .1f, oneOf(g, { ink::black * 2, ink::red, ink::cream }), fAll);
    p.pipe(K::Moulded, Vec3(x - .13f, y + .15f, z), Vec3(x + .13f, y + .15f, z), .03f, ink::black * 2, 5);
    p.disc(p.of(K::Chrome), Vec3(x, y + .06f, z + .105f), Vec3(0, 0, 1), .05f, ink::chrome, 9); break;
    case 3: p.ball(K::Plaster, x, y + .22f, z, .14f, .14f, .14f, ink::sky * .9f, 4, 7);
    p.turnedOn(K::Varnished, x, y, z, { { .1f, 0 }, { .03f, .03f }, { .03f, .09f } }, ink::walnut, 7); break;
    // alas
    case 4: p.ball(K::Plaster, x, y + .13f, z, .10f, .12f, .12f, ink::cream, 4, 6);
    for (float s : { -.04f, .04f }) p.disc(p.of(K::Moulded), Vec3(x + s, y + .14f, z + .115f), Vec3(0, 0, 1), .025f, ink::black, 7);
    p.slab(K::Moulded, x - .05f, x + .05f, y, y + .05f, z + .02f, z + .11f, ink::cream * .9f, fAll); break;
    // a crown
    case 5: p.turnedOn(K::Metal, x, y, z, { { .13f, 0 }, { .13f, .1f }, { .15f, .2f } }, brass * 1.2f, 9);
    for (int i = 0; i < 5; ++i) { const float a = TWO_PI * (float)i / 5;
        p.ball(K::Enamel, x + .14f * std::cos(a), y + .23f, z + .14f * std::sin(a), .025f, .035f, .025f, i & 1 ? ink::red : ink::blue, 2, 4);
    } break;
    // a chest
    case 6: p.slab(K::Wood, x - .17f, x + .17f, y, y + .16f, z - .11f, z + .11f, ink::oak * .8f, fAll);
    p.slab(K::Metal, x - .175f, x + .175f, y + .10f, y + .12f, z - .115f, z + .115f, brass, fSides);
    p.pipe(K::Wood, Vec3(x - .17f, y + .16f, z), Vec3(x + .17f, y + .16f, z), .1f, ink::oak * .8f, 8); break;
    case 7: p.disc(p.of(K::Plaster), Vec3(x, y + .19f, z + .055f), Vec3(0, 0, 1), .14f, ink::cream, 10);
    p.face(p.of(K::Moulded), x - .01f, x + .01f, y + .19f, y + .30f, z + .06f, ink::black);
    p.face(p.of(K::Moulded), x, x + .08f, y + .18f, y + .20f, z + .06f, ink::black);
    p.slab(K::Varnished, x - .19f, x + .19f, y, y + .36f, z - .06f, z + .05f, ink::walnut, fAll); break;
    // rubber lobster
    case 8: p.ball(K::Plaster, x, y + .07f, z, .06f, .05f, .17f, ink::red, 3, 6);
    for (float s : { -1.0f, 1.0f }) {
        p.pipe(K::Moulded, Vec3(x + s * .05f, y + .07f, z + .1f), Vec3(x + s * .13f, y + .08f, z + .2f), .018f, ink::red, 4);
        p.ball(K::Moulded, x + s * .13f, y + .09f, z + .24f, .035f, .02f, .055f, ink::red, 3, 6); } break;
    // a typewriter
    case 9: p.slab(K::Metal, x - .16f, x + .16f, y, y + .1f, z - .15f, z + .15f, ink::black * 2.4f, fAll);
    p.slab(K::Enamel, x - .15f, x + .15f, y + .1f, y + .19f, z - .15f, z - .02f, ink::black * 2.4f, fAll);
    p.slab(K::Moulded, x - .11f, x + .11f, y + .19f, y + .32f, z - .10f, z - .09f, ink::white, fAll); break;
    case 10: p.turnedOn(K::Plaster, x, y, z, { { .07f, 0 }, { .13f, .14f }, { .06f, .3f }, { .08f, .36f } },
        oneOf(g, { ink::blue, ink::mint, ink::wine }), 9); break;
    // a helmet
    case 11: p.ball(K::Metal, x, y + .17f, z, .12f, .16f, .14f, ink::steel, 4, 6);
    p.slab(K::Enamel, x - .1f, x + .1f, y + .13f, y + .16f, z + .10f, z + .15f, ink::black, fAll);
    p.pipe(p.of(K::Moulded), Vec3(x, y + .33f, z), Vec3(x, y + .42f, z - .16f), .04f, .015f, ink::red, 5); break;
    // a wireless
    case 12: p.slab(K::Wood, x - .17f, x + .17f, y, y + .24f, z - .11f, z + .11f, ink::oak, fAll);
    p.disc(p.of(K::Plaster), Vec3(x - .05f, y + .12f, z + .113f), Vec3(0, 0, 1), .08f, ink::card, 10);
    for (float v : { .07f, .16f }) p.disc(p.of(K::Metal), Vec3(x + .11f, y + v, z + .113f), Vec3(0, 0, 1), .025f, brass, 7); break;
    case 13: for (int i = 0; i < 5; ++i) p.slab(K::Plaster, x - .15f + .01f * (float)(i % 3), x + .13f, y + .055f * (float)i,
        y + .05f + .055f * (float)i, z - .1f, z + .1f, oneOf(g, { ink::wine, ink::green, ink::blue, ink::oak }), fAll); break;
    // a bear
    default: p.ball(K::Plaster, x, y + .12f, z, .11f, .12f, .08f, ink::card * .8f, 3, 6);
    p.ball(K::Plaster, x, y + .30f, z, .09f, .09f, .08f, ink::card * .8f, 3, 6);
    for (float s : { -.07f, .07f }) { p.ball(K::Plaster, x + s, y + .37f, z, .03f, .03f, .02f, ink::card, 2, 4);
        p.ball(K::Plaster, x + s * 1.3f, y + .05f, z + .08f, .04f, .04f, .07f, ink::card * .8f, 2, 4); } break;
    }
}
}

// The store, 22 x 28 m: racks of things in rows, big things along the walls, a counter with a cage.
void propStore(Hand h) {
    const Coat out{ K::Brick, Vec3(.40f, .24f, .17f) }, in{ K::Plaster, Vec3(.46f, .45f, .40f) }; Pen &b = h.bulk, &t = h.trim, &k = h.kit;
    const float w = 11, d = 28, high = 5.6f;
    wallAt(b, -w, w, 0, high, -.3f, 0, { { -7.4f, -4.4f, .02f, 3.4f }, { -1.0f, 6.4f, 2.6f, 3.9f }, { 7.6f, 8.8f, .02f, 2.3f } }, out, in);
    wallAt(b, -w, w, 0, high, -d, -d + .3f, {}, in, out);
    for (float q : { -1.0f, 1.0f }) flank(b, q, q * w, .3f, d - .3f, 0, high, .3f, {}, out, in, Surface::Stone, true, fT);
    b.slab(K::Metal, -w, w, high, high + .3f, -d, 0, kPitch * 1.6f, fAll); h.solid(-w, w, high, high + .3f, -d, 0);
    b.floor(K::Pavement, -w + .3f, w - .3f, -d + .3f, 0, .033f, Vec3(.32f, .30f, .27f));
    t.face(t.of(K::Metal), -1.0f, 6.4f, 2.6f, 3.9f, -.12f, kPane * 1.6f);
    for (float x : { .85f, 2.7f, 4.55f }) k.slab(K::Enamel, x - .03f, x + .03f, 2.6f, 3.9f, -.14f, -.06f, ink::cream, fAll);
    t.slab(K::BoardConcrete, -w - .05f, w + .05f, high + .3f, high + .55f, -.4f, .1f, kConcrete, fAll);
    board(t, "PROPERTIES", 0, 4.75f, .01f, 9, 1.0f, Vec3(.10f, .30f, .32f), ink::cream, "IF WE HAVE NOT GOT IT NOBODY DIED WITH IT");
    roller(t, -7.4f, -4.4f, 2.9f, 3.4f, .01f, ink::steel); h.room(-w + .3f, w - .3f, 0, high, -d + .3f, -.3f, "Silverline properties", .22f, .55f);
    Dice g(1937); int n = 0;
    for (int r = 0; r < 4; ++r) for (int c = 0; c < 2; ++c) {
        const float x0 = c ? 1.2f : -7.6f, x1 = c ? 7.6f : -1.2f, z = -8.0f - 4.4f * (float)r; Hand q = h.in(.5f * (x0 + x1), 0, z);
        const float l = .5f * (x1 - x0);
        for (int i = 0; i <= 3; ++i) { const float x = lerpf(-l, l, (float)i / 3);
            for (float o : { -.45f, .45f }) q.kit.slab(K::Ironwork, x - .03f, x + .03f, .03f, 3.1f, o - .03f, o + .03f, ink::iron * 3, fSides); }
        for (float y : { .2f, .85f, 1.5f, 2.15f, 2.8f }) q.kit.slab(K::Planks, -l, l, y - .04f, y, -.48f, .48f, kPlank * .8f, fAll);
        q.solid(-l, l, 0, 3.0f, -.48f, .48f, Surface::Wood);
        for (int f = 0; f < 5; ++f) for (int s : { -1, 1 }) { const float y = .2f + .65f * (float)f; const int kind = n++ % 15;
            for (float x = -l + .35f; x < l - .2f; x += f == 4 ? 1.5f : .95f) { Pen o = q.bits.in(x, y, .24f * (float)s, s > 0 ? 0 : 2);
                prop(o, g, f == 4 ? 6 + 7 * (n % 2) : kind + (g.n(3) == 0 ? g.n(15) : 0), 0, 0, 0); } }
        static const char* const names[8] = { "HEADS", "LAMPS & BELLS", "ROYAL", "BONES ETC", "SEA", "WAR (OLD)", "OFFICE", "TOYS - ASK" };
        q.kit.slab(K::Moulded, -.9f, .9f, 3.15f, 3.5f, -.02f, .02f, ink::cream, fAll);
        for (float o : { 1.0f, -1.0f }) letters(q.kit, names[2 * r + c], 0, 3.32f, o * .026f, .2f, 1.6f, ink::black, .18f, o);
    }
    // Along the walls: suits of armour, a throne, a stuffed crocodile overhead, coffins on end, the costumes.
    for (int i = 0; i < 3; ++i) { const float z = -7.6f - 2.4f * (float)i, x = -10.0f; const Vec3 c = ink::steel * (1 - .12f * (float)i);
        k.slab(K::Varnished, x - .4f, x + .4f, .03f, .2f, z - .4f, z + .4f, ink::walnut);
        for (float s : { -.12f, .12f }) k.pipe(k.of(K::Metal), Vec3(x, .2f, z + s), Vec3(x, .95f, z + s), .08f, .10f, c, 6);
        k.ball(K::Metal, x, 1.3f, z, .19f, .36f, .25f, c, 6, 9); k.ball(K::Metal, x, 1.82f, z, .13f, .17f, .13f, c, 5, 8);
        k.slab(K::Enamel, x + .10f, x + .14f, 1.8f, 1.84f, z - .09f, z + .09f, ink::black, fAll);
        for (float s : { -.33f, .33f }) k.pipe(K::Metal, Vec3(x, 1.52f, z + s * .8f), Vec3(x + .1f, .95f, z + s), .06f, c, 6);
        k.pipe(K::Wood, Vec3(x + .25f, .2f, z + .45f), Vec3(x + .25f, 2.6f, z + .45f), .02f, ink::oak, 4);
        h.solid(x - .4f, x + .4f, 0, 2.0f, z - .4f, z + .4f, Surface::Metal); }
    { Hand c = h.in(-10.4f, 0, -17.0f, 1); c.kit.slab(K::Wood, -.5f, .5f, .03f, .5f, 0, .75f, ink::brass, fStand);
        c.kit.slab(K::Plaster, -.4f, .4f, .5f, .56f, .1f, .72f, ink::wine * 1.5f, fAll);
        c.kit.slab(K::Wood, -.5f, .5f, .5f, 2.1f, 0, .12f, ink::brass, fAll);
        c.kit.slab(K::Plaster, -.38f, .38f, .7f, 1.9f, .12f, .15f, ink::wine * 1.5f, fF);
        for (float x : { -.5f, .38f }) c.kit.slab(K::Wood, x, x + .12f, .5f, .85f, .1f, .75f, ink::brass, fAll);
        c.solid(-.5f, .5f, 0, .42f, .12f, .75f, Surface::Wood); c.solid(-.5f, .5f, 0, 2.1f, 0, .12f, Surface::Wood);
        c.seat(0, 0, .5f, 0, 1, "Sit on the throne of three kingdoms"); }
    for (int i = 0; i < 3; ++i) { const float z = -20.5f - 1.1f * (float)i; Pen c = k.in(-10.6f, 0, z, 1);
        c.sheet(c.of(K::Wood), Vec3(0, 0, 1), Vec3(-.25f, .04f, .42f), Vec3(.25f, .04f, .42f), Vec3(.42f, 1.5f, .3f), Vec3(-.42f, 1.5f, .3f),
            ink::walnut * (1 + .3f * (float)i));
        c.sheet(c.of(K::Wood), Vec3(0, 0, 1), Vec3(-.42f, 1.5f, .3f), Vec3(.42f, 1.5f, .3f), Vec3(.27f, 2.0f, .26f), Vec3(-.27f, 2.0f, .26f),
            ink::walnut * (1 + .3f * (float)i));
        for (float s : { -1.0f, 1.0f }) c.sheet(c.of(K::Wood), Vec3(s, 0, 0), Vec3(s * .25f, .04f, .42f), Vec3(s * .42f, 1.5f, .3f),
            Vec3(s * .42f, 1.5f, 0), Vec3(s * .25f, .04f, 0), ink::walnut * .8f); } h.solid(-10.7f, -10.2f, 0, 2.0f, -23.2f, -20.0f, Surface::Wood);
    { Pen c = k.in(0, 4.3f, -10.2f); const Vec3 hide(.16f, .24f, .10f); c.ball(K::Plaster, 0, 0, 0, .9f, .22f, .34f, hide, 6, 9);
        c.pipe(c.of(K::Plaster), Vec3(-.7f, .02f, 0), Vec3(-2.6f, .10f, .3f), .20f, .02f, hide, 7);
        c.pipe(c.of(K::Plaster), Vec3(.75f, .02f, 0), Vec3(1.35f, 0, 0), .20f, .15f, hide, 7);
        c.pipe(c.of(K::Plaster), Vec3(1.3f, .05f, 0), Vec3(2.2f, .08f, 0), .14f, .08f, hide, 6);
        c.pipe(c.of(K::Plaster), Vec3(1.3f, -.06f, 0), Vec3(2.1f, -.14f, 0), .12f, .06f, hide * 1.4f, 6);
        for (float x : { -.6f, .6f }) {
            for (float s : { -1.0f, 1.0f }) c.pipe(K::Plaster, Vec3(x, -.1f, s * .25f), Vec3(x + .15f, -.32f, s * .5f), .06f, hide, 5);
            c.pipe(K::Ironwork, Vec3(x, .2f, 0), Vec3(x, 1.3f, 0), .012f, ink::iron, 3); } }
    for (int r = 0; r < 3; ++r) { const float z = -8.5f - 5.2f * (float)r;
        k.pipe(K::Chrome, Vec3(10.2f, 1.95f, z - 2.1f), Vec3(10.2f, 1.95f, z + 2.1f), .025f, ink::chrome, 5);
        for (float o : { -2.1f, 2.1f }) k.pipe(K::Chrome, Vec3(10.2f, .04f, z + o), Vec3(10.2f, 1.95f, z + o), .025f, ink::chrome, 5);
        for (int i = 0; i < 13; ++i) nyshop::shirt(h.bits.in(10.2f, 0, z - 1.9f + .31f * (float)i, 1), 0, 1.85f, 0, .55f, g.in(.9f, 1.5f),
            oneOf(g, { ink::red, ink::wine, ink::brass, ink::green, ink::violet, ink::cream, ink::blue }), g.n(2) == 0);
        h.solid(9.95f, 10.45f, 0, 1.95f, z - 2.1f, z + 2.1f, Surface::Wood); }
    // The keeper's counter; a ledger; what is out and since when.
    k.slab(K::Wood, 1.2f, 6.2f, .03f, 1.0f, -3.5f, -2.9f, ink::oak * .8f);
    k.slab(K::Varnished, 1.1f, 6.3f, 1.0f, 1.06f, -3.6f, -2.8f, ink::walnut, fAll); h.solid(1.1f, 6.3f, 0, 1.06f, -3.6f, -2.8f, Surface::Wood);
    nyshop::till(k, 5.4f, 1.06f, -3.2f, ink::brass); h.bits.slab(K::Moulded, 2.2f, 2.9f, 1.06f, 1.12f, -3.4f, -3.0f, ink::cream, fAll);
    for (int i = 0; i < 5; ++i) prop(h.bits, g, 3 * i + 1, 3.2f + .42f * (float)i, 1.06f, -3.25f);
    place(h.s.out, NyUse::Shop, h.at(3.6f, 0, -2.0f), "Properties: things from finished films", h.yaw(0, -1), (int)ShopKind::Pawn);
    h.look(-8.6f, 0, -10.0f, "Three knights. The middle one has a zip");
    for (float z : { -5.8f, -14.5f, -23.0f }) for (float x : { -4.4f, 4.4f }) hangingTube(h, x, high - .5f, z, 2.4f, true,
        z > -10 || x > 0 ? 95.0f : 0); h.street(8.2f, 3.0f, .9f, kWarm, 80, 8);
}
}}} // namespace pm::queenspart::works
