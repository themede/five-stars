// QueensHomesFlats.cpp - the garden apartments: six floors of brick round a door with a
// name over it, a canopy to the kerb, courts with benches behind, washing and a tank on
// the roof. And past the last of them, what a borough looks like when it goes on.
#include "QueensHomesKit.h"

namespace pm { namespace queenspart { namespace qhomes {
namespace {
// A bench for a court, looking along +z of k: a seat, a back, two iron ends.
void seat(const Plot& p, Kit k) {
    Mesh &w = k[S::Wood], &m = k[S::Metal];
    for (float z : { -.12f, .12f }) k.box(w, 0, .44f, z, .92f, .02f, .10f, kPlank, Front | Top | Right | Left);
    k.sheet(w, Vec3(0, .2f, 1), Vec3(-.92f, .54f, -.24f), Vec3(.92f, .54f, -.24f), Vec3(.92f, .88f, -.33f), Vec3(-.92f, .88f, -.33f), kPlank * 1.1f,
        true);
    for (float s : { -.8f, .8f }) {
        k.sheet(m, Vec3(s, 0, 0), Vec3(s, 0, .16f), Vec3(s, 0, .22f), Vec3(s, .66f, .22f), Vec3(s, .66f, .16f), kIron, true);
        k.sheet(m, Vec3(s, 0, 0), Vec3(s, 0, -.24f), Vec3(s, 0, -.17f), Vec3(s, .88f, -.32f), Vec3(s, .88f, -.36f), kIron, true);
        k.sheet(m, Vec3(s, 0, 0), Vec3(s, .60f, -.28f), Vec3(s, .60f, .2f), Vec3(s, .66f, .2f), Vec3(s, .66f, -.28f), kIron, true);
    }
    p.out.solid(k.at(Vec3(0, .42f, -.05f)), std::fabs(k.f.x.x) > .5f ? Vec3(.92f, .42f, .3f) : Vec3(.3f, .42f, .92f), Surface::Wood);
}
const char* const kNames[] = { "THE MARIGOLD", "LARCHMERE", "HAWTHORN COURT", "THE BELVOIR", "ORCHARD HOUSE", "QUINCE GARDENS", "THE LENNART", "DAMSON HALL", "FAIRVIEW ARMS",
                               "THE ROSALIND", "CELTIC GARDENS", "MEADOW COURT", "THE ALCOTT", "GEORGIAN HALL", "SAXON HOUSE", "THE WINTERMERE",
                                   "HALFMOON COURT" };

// Balconies down the wall, a ladder between each two, the lowest one drawn up.
void fireEscape(Kit& k, const nyhouse::Bays& w, float x, float hw) {
    Mesh& m = k[S::Metal];
    const Vec3 iron = kIron * 1.2f;
    for (int f = 0; f < w.floors; ++f) {
        const float y = w.y(f) - w.h - .12f;
        k.box(m, x, y, .55f, hw, .025f, .50f, iron, Whole & ~Back);
        for (float q : { .90f }) {
            k.sheet(m, Vec3(0, 0, 1), Vec3(x - hw, y + q - .025f, 1.04f), Vec3(x + hw, y + q - .025f, 1.04f), Vec3(x + hw, y + q + .025f, 1.04f),
                Vec3(x - hw, y + q + .025f, 1.04f), iron, true);
            for (float s : { -1.0f, 1.0f }) k.sheet(m, Vec3(s, 0, 0), Vec3(x + s * hw, y + q - .025f, .05f), Vec3(x + s * hw, y + q - .025f, 1.04f),
                Vec3(x + s * hw, y + q + .025f, 1.04f), Vec3(x + s * hw, y + q + .025f, .05f), iron, true);
        }
        for (int i = 0; i < 4; ++i) slat(k, m, x + hw * (-.99f + .66f * (float)i), y, y + .9f, 1.045f, .018f, iron);
        if (f + 1 < w.floors) {                                         // a stair of plates between two strings
            const float s = f & 1 ? 1.0f : -1.0f;
            const Vec3 a(x - s * hw * .55f, y, 0), b(x + s * hw * .55f, y + w.step, 0);
            for (float q : { .42f, .80f }) k.sheet(m, Vec3(0, 0, 1), a + Vec3(0, -.07f, q), b + Vec3(0, -.07f, q), b + Vec3(0, .07f, q),
                a + Vec3(0, .07f, q), iron, true);
            for (int i = 1; i < 4; ++i) { const Vec3 c = lerp(a, b, (float)i / 4) + Vec3(0, 0, .61f); k.sheet(m, kUp, c + Vec3(-.09f, 0, -.19f),
                c + Vec3(.09f, 0, -.19f), c + Vec3(.09f, 0, .19f), c + Vec3(-.09f, 0, .19f), iron, true); }
        } else for (float q : { -.2f, .2f }) k.pipe(m, Vec3(x + q, y, .3f), Vec3(x + q, y + 3.2f, .12f), .02f, iron, 3);       // to the roof
    }
}
void tank(Kit& k, float x, float y, float z) {
    Mesh& m = k[S::Metal];
    for (float a : { -1.0f, 1.0f }) for (float b : { -1.0f, 1.0f }) k.pipe(m, Vec3(x + a * 1.25f, y, z + b * 1.25f), Vec3(x + a * 1.05f, y + 3.1f,
        z + b * 1.05f), .08f, kIron * 1.8f, 4);
    for (float a : { -1.0f, 1.0f }) { k.pipe(m, Vec3(x - 1.2f, y + .3f, z + a * 1.2f), Vec3(x + 1.1f, y + 2.8f, z + a * 1.1f), .03f, kIron * 1.8f,
        3); k.pipe(m, Vec3(x + a * 1.2f, y + .3f, z + 1.2f), Vec3(x + a * 1.1f, y + 2.8f, z - 1.1f), .03f, kIron * 1.8f, 3); }
    slab(k, m, x - 1.4f, x + 1.4f, y + 3.05f, y + 3.2f, z - 1.4f, z + 1.4f, kIron * 2.0f, Whole);
    k.lathe(k[S::Staves], x, y + 3.2f, z, { { 1.55f, 0 }, { 1.45f, 2.9f }, { 1.62f, 2.9f }, { 0, 4.0f } }, Vec3(.27f, .19f, .13f), 10);
}
} // namespace

void flats(const Plot& p) {
    Kit r = p.roof(), b = p.body(), k = p.fine();
    const House& h = p.h;
    const nyhouse::Bays &w = p.pane[0], &bw = p.pane[1];
    uint32_t& g = p.rng;
    const Vec3 stone = h.look % 3 ? kLime * .95f : kLime * lerpf(.7f, .9f, p.f01()), cloth_ = kCloth[h.look % 8];
    const float H = p.half;

    // The door: two leaves between piers, a fanlight, two storeys of stone over it where the wall is blind.
    slab(r, r[S::Stone], -2.7f, 2.7f, 0, 3.7f, 0, .30f, stone, kFace3 | Top);
    if (h.look % 2) { folded(r, false, 0, 3.7f, .20f, .18f, { { -2.9f, 0 }, { 0, .95f }, { 2.9f, 0 } }, .08f, stone * .9f, S::Stone, stone, stone); }
    else { slab(r, r[S::Stone], -3.0f, 3.0f, 3.7f, 3.95f, 0, .55f, stone, kOnWall); for (float s : { -2.3f, 2.3f }) k.lathe(k[S::Stone], s, 3.95f,
        .30f, { { .14f, 0 }, { .10f, .12f }, { .24f, .42f }, { .06f, .62f }, { 0, .8f } }, stone, 7); }
    face(b, b[S::Metal], -1.35f, 1.35f, .16f, 2.95f, .315f, kPane * 1.4f);
    slab(b, b[S::Granite], -2.0f, 2.0f, 0, .16f, .30f, 1.4f, kGranite);
    p.out.solid(b.f.at(0, .08f, .85f), h.out.x != 0 ? Vec3(.55f, .08f, 2.0f) : Vec3(2.0f, .08f, .55f));
    const Vec3 brass(.46f, .33f, .12f);
    for (float x : { -1.35f, 0.0f, 1.35f }) k.box(k[S::Metal], x, 1.55f, .34f, .05f, 1.40f, .035f, brass, kFace3);
    for (float y : { .22f, 2.32f, 2.95f }) k.box(k[S::Metal], 0, y, .345f, 1.38f, .045f, .035f, brass, kOnWall);
    for (float s : { -.12f, .12f }) k.pipe(k[S::Metal], Vec3(s, .95f, .42f), Vec3(s, 1.55f, .42f), .02f, brass, 4);
    for (float s : { -2.0f, 2.0f }) {
        k.lathe(k.glow(), s, 2.0f, .48f, { { .07f, 0 }, { .13f, .38f } }, kWarm * .8f, 6);
        k.lathe(k[S::Ironwork], s, 2.38f, .48f, { { .17f, 0 }, { .03f, .18f }, { 0, .3f } }, kIron, 6);
        k.box(k[S::Ironwork], s, 1.94f, .40f, .06f, .05f, .12f, kIron, Whole);
        slab(k, k[S::Stone], s - .3f, s + .3f, 0, 3.55f, .30f, .38f, stone * 1.06f, kFace3);
    }
    slab(k, k[S::Metal], -2.42f + .0f, -1.62f, 1.0f, 1.65f, .38f, .42f, brass * .9f, kOnWall);      // the bells, one to a flat
    for (int i = 0; i < 12; ++i) face(k, k[S::Plaster], -2.35f + .2f * (float)(i % 4), -2.25f + .2f * (float)(i % 4), 1.09f + .2f * (float)(i / 4),
        1.15f + .2f * (float)(i / 4), .435f, kWhite);
    p.out.lamps.push_back({ b.f.at(0, 3.1f, 1.9f), kWarm, 110, 11, 66, 30 });
    const char* name = kNames[(h.look + (int)h.at.x0) % (int)(sizeof(kNames) / sizeof(kNames[0]))];
    const float size = std::min(.42f, .42f * 3.3f / std::max(.1f, r.text(r[S::Ironwork], name, Vec3(), Vec3(-1, 0, 0), kUp, .42f, kIron, .15f, true)));
    b.text(b[S::Ironwork], name, Vec3(0, 3.36f, .315f), Vec3(-1, 0, 0), kUp, size, kIron, .15f);

    // Canvas on brass from the door to the kerb, where nothing grows in its way.
    const float far_ = p.open ? p.front + 3.3f : p.front - .2f;
    const int n = 5;
    for (int i = 0; i < n; ++i) {
        const float a = PI * (float)i / (float)n, c = PI * (float)(i + 1) / (float)n;
        const Vec3 u(-1.25f * std::cos(a), 2.62f + .50f * std::sin(a), 0), v(-1.25f * std::cos(c), 2.62f + .50f * std::sin(c), 0), z0(0, 0, .56f),
            z1(0, 0, far_);
        const Vec3 o(-std::cos(.5f * (a + c)), std::sin(.5f * (a + c)), 0);
        b.sheet(b[S::Plaster], o, u + z0, v + z0, v + z1, u + z1, cloth_ * (i & 1 ? 1.06f : 1.0f), true);
        b.tri(b[S::Plaster], Vec3(0, 0, 1), Vec3(0, 2.62f, far_ - .02f), u + z1 - Vec3(0, 0, .02f), v + z1 - Vec3(0, 0, .02f), cloth_);
    }
    for (float s : { -1.25f, 1.25f }) {
        b.sheet(b[S::Plaster], Vec3(s, 0, 0), Vec3(s, 2.44f, .56f), Vec3(s, 2.44f, far_), Vec3(s, 2.63f, far_), Vec3(s, 2.63f, .56f), cloth_ * .9f,
            true);
        for (float z : { 2.2f, far_ - .15f }) { b.pipe(b[S::Metal], Vec3(s, 0, z), Vec3(s, 2.62f, z), .036f, brass * 1.2f, 4);
            p.out.solid(b.f.at(s, 1.3f, z), Vec3(.05f, 1.3f, .05f), Surface::Metal); }
    }
    char no[8];
    std::snprintf(no, sizeof no, "%d", 1 + (int)(h.at.x0 - 1900) / 2);
    b.text(b[S::Plaster], no, Vec3(0, 2.82f, far_ + .01f), Vec3(-1, 0, 0), kUp, .24f, kWhite);
    b.flat(b[S::Stone], -1.5f, 1.4f, 1.5f, p.front, .036f, kFlag);

    // Lawns, hedges and benches before the ground floor's windows.
    for (float s : { -1.0f, 1.0f }) {
        const float a = s * 1.6f, c = s * (H - .3f);
        b.flat(b[S::Grass], std::min(a, c), .1f, std::max(a, c), p.front - .36f, .034f, kTurf);
        const Fence f = h.look % 3 == 0 ? Fence::Iron : Fence::Hedge;
        fence(b, k, a, c, p.front - .3f, f, h.tint);
        p.fenceSolid(a, p.front - .3f, c, p.front - .3f, .85f, .2f);
        for (int i = 0; i < 3; ++i) { const float x = lerpf(a, c, ((float)i + p.in(.2f, .8f)) / 3); if (i % 2) bush(k, x, 0, .8f, p.in(.4f, .65f),
            kHedge * p.in(.8f, 1.1f)); else flowers(k, x - .6f, x + .6f, .5f, 1.3f, 4, g); }
        b.flat(b[S::Stone], s * 1.5f, 1.45f, s * 4.4f, 2.6f, .044f, kFlag * .95f);
        seat(p, k.in(s * 3.4f, 0, 1.75f));
        // Cellar doors at the foot of the wall, propped open on one side.
        if (s * p.next > 0) {
            const float x = s * (H - 2.2f);
            slab(k, k[S::Brick], x - .85f, x + .85f, 0, .34f, .05f, 1.35f, h.tint, kFace3);
            k.sheet(k[S::Metal], Vec3(0, 1, .3f), Vec3(x - .85f, .62f, .1f), Vec3(x, .62f, .1f), Vec3(x, .35f, 1.36f), Vec3(x - .85f, .35f, 1.36f),
                kZinc * .7f);
            k.sheet(k[S::Metal], Vec3(1, .1f, 0), Vec3(x + .87f, .4f, .2f), Vec3(x + .87f, .4f, 1.3f), Vec3(x + .97f, 1.2f, 1.3f),
                Vec3(x + .97f, 1.25f, .2f), kZinc * .7f, true);
            k.sheet(k[S::Plaster], Vec3(0, 1, .3f), Vec3(x, .60f, .1f), Vec3(x + .85f, .60f, .1f), Vec3(x + .85f, .34f, 1.36f), Vec3(x, .34f, 1.36f),
                ink::black);
        }
    }
    // Lives at the windows.
    for (int f = 0; f < w.floors; ++f)
        for (int i = 0; i < w.cols; ++i) {
            if (f == 0 && std::fabs(w.x(i)) < 5.15f) continue;
            const float x = w.x(i), y = w.y(f) - w.h, c = p.f01();
            if (c < .08f) slab(b, b[S::Metal], x - .31f, x + .31f, y, y + .38f, .05f, .42f, kVinyl * .9f, kFace3 | Top);
            else if (c < .13f) { slab(k, k[S::Softwood], x - w.w, x + w.w, y - .02f, y + .16f, .20f, .40f, kPine * .7f, kFace3 | Top);
                for (int q = 0; q < 3; ++q) k.lathe(k[S::Plaster], x + w.w * (-.66f + .66f * (float)q), y + .16f, .30f, { { .17f, 0 }, { 0, .16f } },
                kBloom[(h.look + f) % 7], 5); }
            // a rug, airing
            else if (c < .16f && f > 0) k.sheet(k[S::Plaster], Vec3(0, 0, 1), Vec3(x - .4f, y - .75f, .21f), Vec3(x + .4f, y - .75f, .21f),
                Vec3(x + .4f, y + .05f, .20f), Vec3(x - .4f, y + .05f, .20f), kCloth[p.n(8)] * 1.4f);
        }

    // ---- behind: iron stairs, a court, children ----
    Kit q = p.yard();
    fireEscape(q, bw, bw.pier(std::max(1, bw.cols / 4)), 1.5f);
        const float end = std::min(p.room, 14.0f);
    if (end > 3.0f && h.out.x == 0) {
        q.flat(q[S::Stone], -H, 1.6f, H, end - .1f, .040f, kDrive * .8f);
        slab(q, q[S::Moulded], -.8f, .8f, 0, 2.5f, 0, .26f, kWhite * .75f, kFace3 | Top);
        face(q, q[S::Ironwork], -.55f, .55f, .02f, 2.3f, .275f, kIron * 2);
        for (int i = 0; i < 2; ++i) bin(q, 2.0f + .72f * (float)i, .6f, i % 2 ? kCloth[0] : kIron * 2);
        const float cz = .5f * (1.6f + end);
        if (end > 6) {
            if (h.look & 1) swing(q, -.45f * H, cz); else slide(q, -.40f * H, cz - 1.0f);
            q.lathe(q[S::Wood], .22f * H, 0, cz, { { 1.35f, 0 }, { 1.35f, .28f }, { 1.2f, .28f }, { 0, .20f } }, Vec3(.56f, .47f, .32f), 8);
            for (int i = 0; i < 2; ++i) q.ball(q[S::Plaster], .22f * H + .4f * (float)(i - 1), .22f, cz + .3f * (float)(i % 2), .13f, .11f, .13f,
                kBloom[i], 2, 5);
            p.out.solid(q.f.at(.22f * H, .1f, cz), Vec3(.95f, .14f, .95f), Surface::Wood);
        } else hoop(q, -.5f * H, .1f, 3.05f, false);
        for (float x : { -.8f }) { seat(p, q.in(x * H, 0, end - .7f, PI)); }
        const Vec3 a(-.9f * H, 3.6f, .1f), c(-.9f * H, 3.4f, end - .4f);
        q.pipe(q[S::Ironwork], Vec3(c.x, 0, c.z), c, .05f, kIron * 1.5f, 4);
        washing(q, a, c, g);
        p.out.trees.push_back({ q.f.at(.62f * H, 0, end - 1.8f), p.in(8, 12), p.in(2.2f, 3.2f), p.n(1000) });
    }
    // ---- on the roof ----
    const float y = h.high;
    tank(r, (h.look & 1 ? .62f : -.62f) * H, y, -.62f * p.deep);
    const float lx = (h.look & 1 ? -.75f : .25f) * H;
    for (int i = 0; i < 1; ++i) {
        const Vec3 a(lx, y + 1.95f, -.75f * p.deep + 1.6f * (float)i), c(lx + .5f * H, y + 1.95f, a.z);
        for (const Vec3& e : { a, c }) b.pipe(b[S::Ironwork], Vec3(e.x, y, e.z), e, .035f, kIron * 1.6f, 3);
        washing(b, a, c, g);
    }
    for (int i = 0; i < 1; ++i) { const float x = p.in(-.85f, .85f) * H, z = -p.in(.1f, .35f) * p.deep;
        b.pipe(r[S::ZincSheet], Vec3(x, y, z), Vec3(x, y + 2.6f, z), .02f, kZinc, 3); for (int j = 0; j < 3; ++j) b.pipe(r[S::ZincSheet],
        Vec3(x - .5f + .1f * (float)j, y + 2.5f - .22f * (float)j, z), Vec3(x + .5f - .1f * (float)j, y + 2.5f - .22f * (float)j, z), .012f, kZinc,
        3); }
}

// ================================ the rest ===================================
// From the last row to the edge of the land: streets of houses losing height and
// colour, faces to the west only, windows in bands. It is seen from the park, from the
// trains, out of an aeroplane; nobody walks there.
void beyond(NyDetail& out) {
    nya::Patches p(200, 0);
    uint32_t g = 0x9E57u;
    const Vec3 haze(.36f, .38f, .40f);
    auto part = [&](const Vec3& c) -> NyPart& { return p.at(c); };
    for (int row = 0; row < 11; ++row) {
        const float x = 3607.0f + 36.0f * (float)row, fade = .10f + .055f * (float)row;
        for (float z = 942.0f + 3.0f * (float)(row % 3); z < 1735.0f; ) {
            const float w = pick(g, 11.0f, 30.0f), gap = rnd(g) < .22f ? 9.0f : pick(g, .0f, 2.5f);
            const float z1 = std::min(z + w, 1738.0f);
            const bool track = z < 1518.0f && z1 > 1482.0f;               // the viaduct goes on
            if (!track && z1 - z > 7) {
                const float tall = lerpf(19.0f, 8.0f, (float)row / 10.0f) * pick(g, .55f, 1.15f), deep = pick(g, 9.0f, 14.0f);
                const Vec3 c(x + .5f * deep, 0, .5f * (z + z1)), tint = lerp(rnd(g) < .6f ? kBrickRed * pick(g, .7f,
                    1.2f) : rnd(g) < .5f ? kBrickBuff : kVinyl * .8f, haze, fade);
                NyPart& q = part(c);
                Kit k(q, out, Frame::facing(Vec3(x, 0, c.z), Vec3(-1, 0, 0)));
                const float hw = .5f * (z1 - z);
                Mesh& m = q.of(tall < 9.0f && rnd(g) < .5f ? S::Plaster : S::Brick);
                slab(k, m, -hw, hw, 0, tall, -deep, 0, tint, Front | Left | Right);
                if (tall < 9.5f && rnd(g) < .75f) {                       // a pitched roof, seen from the front and the gables
                    const float rise = pick(g, 2.0f, 3.4f);
                    k.sheet(q.of(S::Metal), Vec3(0, 1, 1), Vec3(-hw, tall, .2f), Vec3(hw, tall, .2f), Vec3(hw, tall + rise, -.5f * deep),
                        Vec3(-hw, tall + rise, -.5f * deep), lerp(kShingle[dice(g, 6)], haze, fade));
                    for (float s : { -1.0f, 1.0f }) k.tri(m, Vec3(s, 0, 0), Vec3(s * hw, tall, 0), Vec3(s * hw, tall, -deep),
                        Vec3(s * hw, tall + rise, -.5f * deep), tint * .95f);
                } else {
                    k.sheet(q.of(S::Metal), Vec3(0, 1, 0), Vec3(-hw, tall, 0), Vec3(hw, tall, 0), Vec3(hw, tall, -deep), Vec3(-hw, tall, -deep),
                        lerp(kPitch, haze, fade));
                    if (rnd(g) < .5f) slab(k, m, -.3f * hw, .1f * hw, tall, tall + 2.4f, -.7f * deep, -.35f * deep, tint * .9f, kFace3 | Top);
                    if (rnd(g) < .22f && row < 4) { Kit t = k.in(.45f * hw, 0, -.5f * deep); tank(t, 0, tall, 0); }
                }
                const int floors = std::max(1, (int)((tall - .8f) / 3.0f)), cols = row < 2 ? std::max(2, (int)(2 * hw / 6.0f)) : 1;
                for (int f = 0; f < floors; ++f) for (int i = 0; i < cols; ++i) {
                    const float a = -hw + 2 * hw * ((float)i + .14f) / (float)cols, b = -hw + 2 * hw * ((float)i + .86f) / (float)cols;
                    face(k, q.of(S::Metal), a, b, 1.1f + 3.0f * (float)f, 2.6f + 3.0f * (float)f, .06f + .012f * (float)row,
                        lerp(kPane, haze, .5f * fade));
                }
            }
            z = z1 + gap;
        }
    }
    // The land as laid stops at x = 3600: these streets bring their own ground.
    for (float x = 3600.0f; x < 4000.0f; x += 101.0f) facing(part(Vec3(x + 50, 0, 1335)).of(S::Pavement), kUp, Vec3(x, 0, 930),
        Vec3(x + 101, 0, 930), Vec3(x + 101, 0, 1742), Vec3(x, 0, 1742), lerp(kSteel * .8f, haze, .3f));
    // The gas holder: a drum half risen in its cage.
    {
        const Vec3 o(3700, 0, 1160);
        NyPart& q = part(o);
        Mesh& m = q.of(S::Metal);
        const float R = 24;
        lathe(m, o, { { R, 0 }, { R, 21 }, { R - 1.2f, 22.2f }, { 0, 25 } }, Vec3(.30f, .34f, .33f), 28);
        for (int i = 0; i < 14; ++i) {
            const float a = TWO_PI * (float)i / 14, b = TWO_PI * (float)(i + 1) / 14;
            const Vec3 u = o + heading(a) * (R + 1.6f), v = o + heading(b) * (R + 1.6f);
            beam(m, u, u + kUp * 38, .42f, kIron * 2.2f);
            for (float y : { 13.0f, 25.5f, 37.6f }) beam(m, u + kUp * y, v + kUp * y, .26f, kIron * 2.2f);
            beam(m, u + kUp * 25.5f, v + kUp * 37.6f, .09f, kIron * 2.2f); beam(m, v + kUp * 25.5f, u + kUp * 37.6f, .09f, kIron * 2.2f);
        }
    }
    // Two churches: one with a needle of slate, one with a green copper cap.
    for (int i = 0; i < 2; ++i) {
        const Vec3 o = i ? Vec3(3652, 0, 1598) : Vec3(3668, 0, 1392);
        NyPart& q = part(o);
        const Vec3 wall = i ? kBrickBuff * .8f : kGranite * 1.05f, roof = i ? Vec3(.18f, .34f, .28f) : Vec3(.16f, .17f, .19f);
        const float high = i ? 27.0f : 31.0f, h = i ? 3.6f : 3.2f;
        box(q.of(S::Stone), o + kUp * (.5f * high), Vec3(h, .5f * high, h), wall);
        box(q.of(S::Stone), o + kUp * high, Vec3(h + .5f, .45f, h + .5f), wall * 1.1f);
        lathe(q.of(S::Metal), o, i ? std::vector<Ring>{ { h * 1.15f, high + .4f }, { h * 1.2f, high + 2.5f }, { h * .8f, high + 6 },
            { h * .35f, high + 8 }, { h * .35f, high + 11 }, { .1f, high + 15 }, { 0, high + 15.2f } }
                                   : std::vector<Ring>{ { h * 1.35f, high + .4f }, { h * .82f, high + 5 }, { .10f, high + 27 },
                                       { 0, high + 27.2f } }, roof, 8);
        beam(q.of(S::GoldLeaf), o + kUp * (high + (i ? 15 : 27)), o + kUp * (high + (i ? 17.4f : 29.6f)), .09f, kGilt);
        beam(q.of(S::GoldLeaf), o + Vec3(0, high + (i ? 16.5f : 28.7f), -.7f), o + Vec3(0, high + (i ? 16.5f : 28.7f), .7f), .09f, kGilt);
        Kit k(q, out, Frame::facing(o - Vec3(h, 0, 0), Vec3(-1, 0, 0)));
        for (float s : { -1.2f, 1.2f }) { slab(k, q.of(S::Stone), s - .7f, s + .7f, high - 8, high - 2.4f, 0, .06f, kIron, Front); }
        k.disc(q.of(S::Metal), Vec3(0, high - 11, .08f), Vec3(0, 0, 1), 1.3f, kVinyl, 12);
        Kit nave = k.in(0, 0, -h - 13);                                   // the nave runs away to the east
        slab(nave, q.of(S::Stone), -6, 6, 0, 11, -13, 13, wall * .95f, kFace3);
        folded(nave, false, 0, 11, 0, 13, { { -6, 0 }, { 0, 7.5f }, { 6, 0 } }, .5f, roof, S::Stone, wall * .95f, wall);
    }
    p.into(out);
}
}}} // namespace pm::queenspart::qhomes
