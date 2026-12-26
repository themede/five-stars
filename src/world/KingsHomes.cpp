// What people have put on and round their houses: gardens before the brownstones,
// porches and roofs on the wooden ones, fences, sheds and washing behind; shop
// fronts on Larkin Avenue; docks, hoists and painted names on the stores.
#include "KingsKit.h"
#include "KingsInLots.h"

namespace pm {
namespace kingspart {
namespace {
// The front of a house: `at` the middle of its wall at the pavement, `half` its half width.
struct Front : Side {
    float half, deep;
    explicit Front(const KingsHouse& h)
        : Side(Vec3(h.out.x > 0 ? h.at.x1 : h.out.x < 0 ? h.at.x0 : .5f * (h.at.x0 + h.at.x1), 0,
                    h.out.z > 0 ? h.at.z1 : h.out.z < 0 ? h.at.z0 : .5f * (h.at.z0 + h.at.z1)), h.out),
          half(.5f * (h.out.x != 0 ? h.at.z1 - h.at.z0 : h.at.x1 - h.at.x0)), deep(h.out.x != 0 ? h.at.x1 - h.at.x0 : h.at.z1 - h.at.z0) {}
};
void solidAt(NyDetail& out, const Side& f, float r, float up, float o, float hr, float hu, float ho, Surface s) {
    out.solid(f.p(r, up, o), f.half(hr, hu, ho), s);
}
void bush(SimpleMeshData& m, const Vec3& at, float r, uint32_t& rng) {
    ball(m, at + kUp * (r * .75f), Vec3(r, r * pick(rng, .8f, 1.1f), r), kHedge * pick(rng, .8f, 1.15f), 3, 6);
}

// A brownstone's: iron at the pavement, a clipped hedge or a bed, flags to the stoop.
void garden(const KingsHouse& h, NyDetail& out, NyPart& p, uint32_t& rng) {
    const Front f(h);
    const float line = h.front - .15f;
    SimpleMeshData& iron = p.of(NySkin::Metal);
    SimpleMeshData& green = p.of(NySkin::Grass);
    const float gate = .75f;
    for (float s : { -1.0f, 1.0f }) {
        const float r0 = s * gate, r1 = s * (f.half - .06f), mid = .5f * (r0 + r1), w = std::fabs(r1 - r0) * .5f;
        for (float y : { .16f, .92f }) f.box(iron, mid, y, line, w, .022f, .022f, kIron);
        for (float r = std::min(r0, r1); r <= std::max(r0, r1) + .01f; r += .26f) f.slat(iron, r, .04f, 1.02f, line, .013f, kIron);
        rod(iron, f.p(r0, 0, line), f.p(r0, 1.15f, line), .045f, .045f, kIron, 6);
        ball(iron, f.p(r0, 1.2f, line), Vec3(.07f, .08f, .07f), kIron, 4, 6);
        solidAt(out, f, mid, .5f, line, w, .5f, .05f, Surface::Metal);
        // The bed, between fence and areaway.
        const float b0 = 2.3f, b1 = line - .15f;
        facing(green, kUp, f.p(s * 1.0f, .045f, b0), f.p(s * (f.half - .1f), .045f, b0), f.p(s * (f.half - .1f), .045f, b1), f.p(s * 1.0f, .045f, b1), Vec3(.8f, .9f, .6f));
        f.box(p.of(NySkin::Granite), s * 1.0f, .05f, .5f * (b0 + b1), .05f, .07f, .5f * (b1 - b0), kGranite);
        const int kind = (h.look / 7 + (s > 0)) % 4;
        if (kind == 0) f.box(green, s * (.5f * f.half + .5f), .42f, b1 - .28f, .5f * f.half - .65f, .38f, .22f, kHedge);
        else if (kind == 1) for (int i = 0; i < 3; ++i) bush(green, f.p(s * pick(rng, 1.4f, f.half - .5f), 0, pick(rng, b0 + .35f, b1 - .4f)), pick(rng, .25f, .5f), rng);
        else if (kind == 2) for (int i = 0; i < 6; ++i) {              // flowers
            const Vec3 q = f.p(s * pick(rng, 1.2f, f.half - .3f), .04f, pick(rng, b0 + .2f, b1 - .2f));
            Side(q, f.out).slat(green, 0, 0, .2f, 0, .10f, kHedge);
            ball(p.of(NySkin::Plaster), q + kUp * .24f, Vec3(.10f, .08f, .10f), kPaint[dice(rng, 8)], 3, 5);
        } else { const Vec3 q = f.p(s * (.5f * f.half + .5f), 0, .5f * (b0 + b1)); lathe(p.of(NySkin::Stone), q, { { .28f, 0 }, { .18f, .12f }, { .14f, .3f }, { .36f, .68f }, { .38f, .76f }, { 0, .74f } }, kLime * .9f, 10); bush(green, q + kUp * .65f, .38f, rng); }
    }
    for (int i = 0; i < 3; ++i) f.box(p.of(NySkin::Granite), 0, .03f, 2.45f + .72f * (float)i, .62f, .03f, .33f, kGranite * pick(rng, .85f, 1.1f));
    if (h.look % 3 == 0) {                                             // bins behind the fence
        for (float r : { -.35f, .3f }) lathe(iron, f.p(f.half - .8f + r, .04f, 2.7f), { { .24f, 0 }, { .28f, .62f }, { .31f, .64f }, { .1f, .78f }, { 0, .79f } }, Vec3(.30f, .31f, .31f), 9);
    }
    // A window box and a lamp by the door.
    if (h.look % 2) f.box(p.of(NySkin::Planks), .55f * f.half, 1.55f, .14f, .55f, .11f, .13f, kTimber);
    ball(p.glow, f.p(.95f, 3.05f, .14f), Vec3(.08f, .12f, .08f), kWarm * .8f, 4, 6);
}

// A wooden house: the roof seen from everywhere, the porch and the yard from near.
void frameHouse(const KingsHouse& h, NyDetail& out, NyPart& far_, NyPart& p, uint32_t& rng) {
    const Front f(h);
    const Vec3 wood = kWhite * pick(rng, .82f, 1.0f), mid = f.p(0, h.high, -.5f * f.deep);
    static const Vec3 kTiles[4] = { { .17f, .15f, .14f }, { .24f, .13f, .10f }, { .14f, .18f, .17f }, { .20f, .18f, .15f } };
    const Vec3 tiles = kTiles[h.look % 4];
    const int kind = (h.look / 4) % 3;
    const float hx = h.out.x != 0 ? .5f * f.deep : f.half, hz = h.out.x != 0 ? f.half : .5f * f.deep;
    if (kind == 0) gable(far_, mid, f.out, .5f * f.deep, f.half, 2.7f, .35f, tiles, h.skin, h.tint);           // the gable to the street
    else if (kind == 1) { hip(far_.of(NySkin::RoofShingle), mid, hx, hz, 2.6f, .4f, tiles);                                // four slopes and a dormer
        const Side d(f.p(0, h.high, -1.6f), f.out);
        d.box(far_.of(h.skin), 0, .85f, 0, 1.0f, .75f, .8f, h.tint);
        gable(far_, d.p(0, 1.6f, 0), f.out, .8f, 1.0f, .6f, .15f, tiles, h.skin, h.tint);
        d.sheet(far_.of(NySkin::Metal), -.5f, .5f, .45f, 1.35f, .82f, kPane);
    } else gable(far_, mid, f.right, f.half, .5f * f.deep, 2.9f, .35f, tiles, h.skin, h.tint);
    if (kind == 0) { f.sheet(far_.of(NySkin::Metal), -.45f, .45f, h.high + .5f, h.high + 1.6f, .03f, kPane); for (float s : { -.52f, .52f }) f.box(p.of(NySkin::Wood), s, h.high + 1.05f, .04f, .07f, .62f, .04f, wood); }
    const Vec3 c = f.p(f.half * (h.look & 8 ? .5f : -.5f), h.high + 1.2f, -.62f * f.deep);
    box(far_.of(NySkin::Brick), c + kUp * .9f, Vec3(.35f, 1.7f, .45f), Vec3(.36f, .17f, .12f));
    box(far_.of(NySkin::Stone), c + kUp * 2.65f, Vec3(.42f, .08f, .52f), kLime * .7f);

    // The porch: a floor on lattice, posts, a rail, a roof of its own.
    const float w = f.half, D = 2.3f, floor = .54f, eave = 2.95f;
    SimpleMeshData& t = p.of(NySkin::Wood);
    f.box(t, 0, floor - .06f, .5f * D, w, .06f, .5f * D, kPlank * 1.1f);
    f.sheet(t, -w, w, .02f, floor - .12f, D - .06f, wood * .45f);
    for (float s : { -1.0f, 1.0f }) { const Side e(f.p(s * w, 0, 0), f.right * s); facing(t, e.out, f.p(s * w, .02f, 0), f.p(s * w, .02f, D), f.p(s * w, floor, D), f.p(s * w, floor, 0), wood * .45f); }
    for (int i = 0; i < 2; ++i) f.box(t, 0, .09f * (float)(i + 1), D + .15f + .3f * (float)(1 - i), .8f, .09f * (float)(i + 1), .15f, kPlank);
    const bool round = h.look % 5 == 0;
    for (float r : { -w + .12f, -.95f, .95f, w - .12f }) {
        if (round) lathe(t, f.p(r, floor, D - .14f), { { .15f, 0 }, { .15f, .1f }, { .11f, .15f }, { .09f, eave - floor - .15f }, { .15f, eave - floor - .05f }, { .15f, eave - floor } }, wood, 8);
        else beam(t, f.p(r, floor, D - .14f), f.p(r, eave, D - .14f), .065f, wood);
        if (!round) for (float s : { -.35f, .35f }) if (std::fabs(r + s) < w) beam(t, f.p(r, eave - .4f, D - .14f), f.p(r + s, eave - .03f, D - .14f), .03f, wood);
    }
    for (float s : { -1.0f, 1.0f }) {
        const float a = s * .95f, b = s * (w - .12f), m = .5f * (a + b), hw = .5f * std::fabs(b - a);
        for (float y : { floor + .12f, floor + .82f }) f.box(t, m, y, D - .14f, hw, .03f, .035f, wood);
        for (float r = -hw + .1f; r < hw; r += .23f) f.slat(t, m + r, floor + .14f, floor + .8f, D - .14f, .022f, wood);
        beam(t, f.p(s * (w - .06f), floor + .82f, .05f), f.p(s * (w - .06f), floor + .82f, D - .14f), .03f, wood);
        const Side e(f.p(s * (w - .06f), 0, 0), f.right);
        for (float o = .3f; o < D - .2f; o += .4f) e.slat(t, -dot(f.out, e.right) * -o, floor + .1f, floor + .8f, 0, .022f, wood);
        beam(t, f.p(s * .86f, floor + .85f, D), f.p(s * .86f, .85f, D + .85f), .025f, wood); beam(t, f.p(s * .86f, 0, D + .85f), f.p(s * .86f, .88f, D + .85f), .03f, wood);
        solidAt(out, f, m, floor + .42f, D - .14f, hw, .42f, .05f, Surface::Wood);
    }
    const Vec3 a = f.p(-w - .2f, eave + .75f, .02f), b = f.p(w + .2f, eave + .75f, .02f), e1 = f.p(w + .2f, eave, D + .25f), e0 = f.p(-w - .2f, eave, D + .25f);
    facing(far_.of(NySkin::Metal), kUp + f.out * .3f, a, b, e1, e0, tiles * 1.1f);
    f.box(far_.of(NySkin::Wood), 0, eave - .02f, D + .2f, w + .2f, .10f, .05f, wood);
    facing(t, -kUp, f.p(-w - .2f, eave, .02f), f.p(w + .2f, eave, .02f), e1 - kUp * .01f, e0 - kUp * .01f, wood * .8f);
    for (float s : { -1.0f, 1.0f }) tri(t, f.right * s, f.p(s * (w + .2f), eave + .75f, .02f), f.p(s * (w + .2f), eave, .02f), f.p(s * (w + .2f), eave, D + .25f), wood * .85f);
    // Door, its frame, a light; a chair or a swing seat to sit in.
    const Vec3 door = kPaint[(h.look / 11) % 8] * .7f;
    f.box(t, 0, floor + 1.08f, .06f, .50f, 1.08f, .05f, door);
    for (float s : { -.57f, .57f }) f.box(t, s, floor + 1.12f, .07f, .07f, 1.14f, .07f, wood);
    f.box(t, 0, floor + 2.27f, .08f, .70f, .08f, .10f, wood);
    f.sheet(p.of(NySkin::Metal), -.3f, .3f, floor + 1.35f, floor + 1.95f, .115f, kPane);
    ball(p.of(NySkin::Enamel), f.p(.4f, floor + 1.0f, .14f), Vec3(.03f, .03f, .03f), kPaint[2], 3, 5);
    ball(p.glow, f.p(.78f, floor + 1.9f, .14f), Vec3(.07f, .1f, .07f), kWarm * .8f, 4, 6);
    const float seat = (h.look & 1 ? .62f : -.62f) * w;
    if (h.look % 3 == 0) {
        for (float s : { -.65f, .65f }) beam(p.of(NySkin::Ironwork), f.p(seat + s, floor + .55f, 1.0f), f.p(seat + s, eave, 1.0f), .010f, kIron);
        f.box(t, seat, floor + .46f, 1.0f, .7f, .03f, .24f, wood); f.box(t, seat, floor + .76f, .78f, .7f, .25f, .025f, wood);
    } else if (h.look % 3 == 1) for (float s : { -.42f, .42f }) {
        f.box(t, seat + s, floor + .42f, .95f, .24f, .025f, .24f, kPlank); f.box(t, seat + s, floor + .72f, .72f, .24f, .30f, .02f, kPlank);
        for (float x : { -.22f, .22f }) { beam(t, f.p(seat + s + x, floor, .75f), f.p(seat + s + x, floor + 1.0f, .70f), .02f, kPlank); beam(t, f.p(seat + s + x, floor, 1.15f), f.p(seat + s + x, floor + .6f, 1.15f), .02f, kPlank); }
    }
    // The yard to the pavement: grass, a path, a low fence or a hedge.
    const float line = h.front - .12f, edge = f.half + 1.05f;
    SimpleMeshData& g = p.of(NySkin::Grass);
    const int fence = (h.look / 13) % 3;
    f.box(p.of(NySkin::Granite), 0, .02f, .5f * (D + .9f + h.front), .55f, .025f, .5f * (h.front - D - .9f), kGranite);
    for (float s : { -1.0f, 1.0f }) {
        facing(g, kUp, f.p(s * .6f, .04f, D), f.p(s * edge, .04f, D), f.p(s * edge, .04f, line), f.p(s * .6f, .04f, line), Vec3(1, 1, 1));
        const float m = s * .5f * (edge + .65f), hw = .5f * (edge - .65f);
        if (fence == 0) for (float r = -hw; r <= hw + .01f; r += .27f) f.slat(t, m + r, 0, .86f, line, .065f, wood);
        if (fence == 0) for (float y : { .2f, .65f }) f.box(t, m, y, line - .03f, hw, .035f, .02f, wood);
        if (fence == 1) f.box(g, m, .40f, line - .15f, hw, .40f, .22f, kHedge);
        if (fence == 2) { f.box(p.of(NySkin::Brick), m, .25f, line - .06f, hw, .25f, .10f, Vec3(.42f, .22f, .16f)); f.box(p.of(NySkin::Stone), m, .52f, line - .06f, hw + .02f, .03f, .14f, kLime * .8f); }
        solidAt(out, f, m, .42f, line - .08f, hw, .42f, .1f, Surface::Wood);
        for (int i = h.look % 3 ? 1 : 0; i < 2; ++i) bush(g, f.p(s * pick(rng, 1.4f, edge - .4f), 0, D + pick(rng, .35f, .7f)), pick(rng, .28f, .52f), rng);
    }
    if (h.look % 6 == 0) { rod(p.of(NySkin::Enamel), f.p(edge - 1.0f, 0, line - .8f), f.p(edge - 1.0f, 5.5f, line - .8f), .035f, .02f, kWhite, 6); }
}

void flatsDoor(const KingsHouse& h, NyDetail& out, NyPart& p, uint32_t& rng) {
    // A canopy to the kerb line, brass, urns; lawns with a low rail either side of the way in.
    const Front f(h);
    const Vec3 cloth_ = kPaint[(h.look / 3) % 4] * .8f;
    SimpleMeshData& m = p.of(NySkin::Metal);
    SimpleMeshData& s = p.of(NySkin::Stone);
    for (int i = 0; i < 6; ++i) {
        const float a0 = PI * (float)i / 6, a1 = PI * (float)(i + 1) / 6;
        cloth(p.of(NySkin::Plaster), f.p(-1.4f * std::cos(a0), 2.75f + .55f * std::sin(a0), .15f), f.p(-1.4f * std::cos(a1), 2.75f + .55f * std::sin(a1), .15f), f.p(-1.4f * std::cos(a1), 2.75f + .55f * std::sin(a1), h.front - .3f), f.p(-1.4f * std::cos(a0), 2.75f + .55f * std::sin(a0), h.front - .3f), cloth_);
        tri(p.of(NySkin::Plaster), f.out, f.p(0, 2.75f, h.front - .28f), f.p(-1.4f * std::cos(a0), 2.75f + .55f * std::sin(a0), h.front - .28f), f.p(-1.4f * std::cos(a1), 2.75f + .55f * std::sin(a1), h.front - .28f), cloth_);
    }
    f.box(s, 0, 1.55f, .1f, 2.2f, 1.75f, .12f, kLime);
    f.box(m, 0, 1.25f, .2f, 1.1f, 1.25f, .05f, Vec3(.30f, .22f, .09f));
    for (float r : { -.55f, .55f }) f.sheet(m, r - .42f, r + .42f, .3f, 2.3f, .26f, kPane);
    f.box(s, 0, 3.5f, .2f, 2.6f, .16f, .3f, kLime);
    ball(p.glow, f.p(0, 2.95f, .9f), Vec3(.16f, .12f, .16f), kWarm * .85f, 4, 8);
    out.lamps.push_back({ f.p(0, 2.6f, 1.2f), kWarm, 90, 9, 66, 30 });
    facing(s, kUp, f.p(-1.5f, .045f, .2f), f.p(1.5f, .045f, .2f), f.p(1.5f, .045f, h.front), f.p(-1.5f, .045f, h.front), kGranite * .8f);
    for (float k : { -1.0f, 1.0f }) {
        for (float o : { .4f, h.front - .4f }) { rod(m, f.p(k * 1.4f, 0, o), f.p(k * 1.4f, 2.75f, o), .035f, .035f, Vec3(.45f, .33f, .13f), 6); }
        const Vec3 u = f.p(k * 1.9f, 0, h.front - .5f);
        lathe(s, u, { { .30f, 0 }, { .2f, .15f }, { .16f, .35f }, { .42f, .8f }, { .44f, .9f }, { 0, .86f } }, kLime, 10);
        bush(p.of(NySkin::Grass), u + kUp * .75f, .42f, rng);
        out.solid(u + kUp * .6f, Vec3(.3f, .6f, .3f));
        facing(p.of(NySkin::Grass), kUp, f.p(k * 2.6f, .04f, .5f), f.p(k * (f.half - .5f), .04f, .5f), f.p(k * (f.half - .5f), .04f, h.front - .3f), f.p(k * 2.6f, .04f, h.front - .3f), Vec3(1, 1, 1));
        for (float y : { .25f, .5f }) f.box(m, k * .5f * (f.half + 2.1f), y, h.front - .3f, .5f * (f.half - 3.1f), .018f, .018f, kIron);
        for (float r = 2.6f; r < f.half - .4f; r += 1.6f) { beam(m, f.p(k * r, 0, h.front - .3f), f.p(k * r, .56f, h.front - .3f), .022f, kIron); if (dice(rng, 3) == 0) bush(p.of(NySkin::Grass), f.p(k * (r + .6f), 0, 1.0f), pick(rng, .35f, .7f), rng); }
    }
    text(m, f.p(0, 3.8f, .16f), f.out, .5f, word({ "THE ALDEN", "BAY COURT", "LINDEN HALL", "THE MARIUS", "ROPEWALK ARMS", "HOLT HOUSE", "SEAGATE TERRACE" }, h.look % 7), kIron, .03f);
}
}

void gardens(const NewYork& city, NyDetail& out) {
    NyPatches near_(56.0f, 62.0f);
    uint32_t rng = 0x6A4Du;
    for (const KingsHouse& h : city.kingsHouses()) {
        const Vec3 c(.5f * (h.at.x0 + h.at.x1), 0, .5f * (h.at.z0 + h.at.z1));
        if (h.kind == NyZone::Brownstone) garden(h, out, near_.at(c), rng);
        else if (h.kind == NyZone::Flats) flatsDoor(h, out, near_.at(c), rng);
    }
    near_.into(out);
}
void porches(const NewYork& city, NyDetail& out) {
    NyPatches near_(56.0f, 62.0f), roofs(150.0f, 0.0f);
    uint32_t rng = 0x40AE5u;
    for (const KingsHouse& h : city.kingsHouses()) {
        const Vec3 c(.5f * (h.at.x0 + h.at.x1), 0, .5f * (h.at.z0 + h.at.z1));
        if (h.kind == NyZone::Frame) frameHouse(h, out, roofs.at(c), near_.at(c), rng);
    }
    near_.into(out);
    roofs.into(out);
}

// =================================== shops ===================================
namespace {
struct Trade { const char* name; int goods; };         // 0 crates outside, 1 dummies, 2 cakes, 3 tins, 4 nothing, 5 chairs
const Trade kTrades[] = {
    { "BAKERY", 2 }, { "GREENGROCER", 0 }, { "HARDWARE", 3 }, { "TAILOR", 1 }, { "PHARMACY", 3 }, { "BOOKS", 3 }, { "FISH MARKET", 0 }, { "BARBER", 4 },
    { "SHOES", 1 }, { "DELICATESSEN", 2 }, { "LAUNDRY", 4 }, { "COFFEE", 5 }, { "RECORDS", 3 }, { "TOYS", 1 }, { "FLOWERS", 0 }, { "PIZZERIA", 5 },
    { "WATCH REPAIR", 3 }, { "FABRICS", 1 }, { "BUTCHER", 2 }, { "LUNCHEONETTE", 5 }, { "PAWNBROKER", 3 }, { "HATS", 1 }, { "FURNITURE", 4 }, { "CANDY", 2 } };

void shopfront(const KingsHouse& h, int number, NyDetail& out, NyPart& big, NyPart& p, uint32_t& rng) {
    const Front f(h);
    const Trade& t = kTrades[number % (int)(sizeof(kTrades) / sizeof(kTrades[0]))];
    const Vec3 col = kPaint[(h.look / 5) % 8] * .75f, trim = h.look & 1 ? kPaint[5] : kPaint[2];
    SimpleMeshData& w = p.of(NySkin::Wood);
    SimpleMeshData& m = p.of(NySkin::Metal);
    const float W = f.half - .12f, sill = .62f, head = 2.95f, door = h.look & 2 ? .55f * W : 0.0f;
    // One dark sheet for the glass, seen from afar as well; frame, goods and signs near.
    f.sheet(big.of(NySkin::Metal), -W, W, .10f, 3.05f, .04f, kPane);
    f.box(big.of(NySkin::Wood), 0, 3.42f, .16f, W + .1f, .38f, .12f, col);
    f.box(w, 0, 3.84f, .24f, W + .14f, .06f, .24f, trim);
    for (float s : { -1.0f, 1.0f }) f.box(w, s * W, 1.55f, .12f, .14f, 1.55f, .14f, col);
    for (float s : { -1.0f, 1.0f }) {                                  // the stall riser and window each side of the door
        const float a = door + s * .62f, b = s * (W - .1f);
        if ((b - a) * s < .6f) continue;
        const float c = .5f * (a + b), hw = .5f * std::fabs(b - a);
        f.box(w, c, .5f * sill, .13f, hw, .5f * sill, .10f, col);
        f.box(w, c, sill, .17f, hw, .04f, .15f, trim);
        f.box(w, c, head - .55f, .13f, hw, .03f, .05f, trim);
        const int panes = std::max(1, (int)std::lround(hw * 2 / 1.7f));
        for (int i = 0; i <= panes; ++i) f.box(w, c - hw + 2 * hw * (float)i / (float)panes, .5f * (sill + head), .13f, .035f, .5f * (head - sill), .05f, trim);
        for (int i = 0; i < panes * 3; ++i) {                          // what is in the window
            const Vec3 q = f.p(c - hw + 2 * hw * ((float)i + .5f) / (float)(panes * 3), sill + .05f, .10f), g = kPaint[dice(rng, 8)];
            if (t.goods == 1 && i % 2 == 0) { lathe(p.of(NySkin::Plaster), q, { { .10f, 0 }, { .02f, .04f }, { .02f, .45f }, { .13f, .55f }, { .10f, .8f }, { .15f, 1.05f }, { .05f, 1.15f }, { .06f, 1.3f }, { 0, 1.38f } }, g, 7); }
            else if (t.goods == 2) { for (int k = 0; k < 3; ++k) ball(p.of(NySkin::Plaster), q + kUp * (.08f + .28f * (float)k), Vec3(.11f, .07f, .05f), Vec3(.52f, .33f, .15f) * pick(rng, .8f, 1.15f), 3, 5); }
            else if (t.goods == 3) for (int k = 0; k < 4; ++k) f.box(m, -dot(f.at - q, f.right), sill + .16f + .30f * (float)k, .08f, .09f, .11f, .035f, kPaint[dice(rng, 8)]);
        }
    }
    f.box(w, door, 1.12f, .08f, .50f, 1.12f, .05f, col * .8f);         // the door, its glass, the light over it
    f.sheet(m, door - .34f, door + .34f, .75f, 2.05f, .135f, kPane * 1.6f);
    f.sheet(m, door - .45f, door + .45f, 2.35f, 2.85f, .10f, kPane * 1.6f);
    beam(m, f.p(door + .36f, .9f, .17f), f.p(door + .36f, 1.25f, .17f), .018f, kPaint[2]);
    solidAt(out, f, 0, 1.7f, .12f, W, 1.7f, .12f, Surface::Wood);
    const float size = std::min(.46f, 1.75f * W / textWidth(t.name, 1.0f));
    text(h.look % 4 == 0 ? big.glow : m, f.p(0, 3.42f - .5f * size, .29f), f.out, size, t.name, h.look % 4 == 0 ? Vec3(.85f, .36f, .20f) : trim, .02f);
    ball(p.glow, f.p(door, 2.6f, .5f), Vec3(.09f, .07f, .09f), kWarm * .85f, 4, 6);
    if (number % 3 == 0) out.lamps.push_back({ f.p(0, 2.7f, .9f), kWarm, 95, 9, 66, 30 });
    if (h.look % 5 < 3) {                                              // an awning, striped or plain
        const int n = std::max(3, (int)(2 * W / .55f));
        for (int i = 0; i < n; ++i) {
            const float r0 = -W + 2 * W * (float)i / (float)n, r1 = -W + 2 * W * (float)(i + 1) / (float)n;
            const Vec3 c = h.look % 5 == 0 ? kPaint[(h.look / 9) % 8] : i & 1 ? kPaint[5] : kPaint[(h.look / 9) % 8];
            cloth(p.of(NySkin::Plaster), f.p(r0, 3.0f, .27f), f.p(r1, 3.0f, .27f), f.p(r1, 2.5f, 1.55f), f.p(r0, 2.5f, 1.55f), c);
            f.sheet(p.of(NySkin::Plaster), r0, r1, 2.28f, 2.5f, 1.55f, c);
        }
    } else {                                                           // a sign hung out from the wall
        const float r = (h.look & 16 ? .8f : -.8f) * W;
        beam(m, f.p(r, 4.75f, .1f), f.p(r, 4.75f, 1.25f), .025f, kIron); beam(m, f.p(r, 5.2f, .1f), f.p(r, 4.75f, 1.0f), .012f, kIron);
        const Side e(f.p(r, 4.3f, .75f), f.right);
        block(w, e.at, f.out * .45f, kUp * .34f, f.right * .03f, col);
        for (float s : { -1.0f, 1.0f }) lathe(p.of(NySkin::Metal), e.at + f.right * (s * .035f), { { 0, 0 }, { .2f, 0 } }, trim, 10);
    }
    // On the pavement: crates of fruit, or two tables; an A-board by the door.
    if (t.goods == 0) for (int i = 0; i < 5; ++i) {
        const float r = -W + .5f + (2 * W - 1.0f) * (float)i / 4;
        if (std::fabs(r - door) < .9f) continue;
        block(w, f.p(r, .52f, .72f), f.right * .42f, kUp * .05f + f.out * .02f, f.out * .30f - kUp * .1f, kPlank * 1.2f);
        for (float s : { -.36f, .36f }) beam(w, f.p(r + s, 0, .72f), f.p(r + s, .5f, .72f), .03f, kPlank);
        const Vec3 g = kPaint[dice(rng, 8)];
        for (int k = 0; k < 10; ++k) ball(p.of(NySkin::Plaster), f.p(r - .3f + .15f * (float)(k % 5), .64f - .08f * (float)(k / 5), .60f + .22f * (float)(k / 5)), Vec3(.07f, .07f, .07f), g * pick(rng, .8f, 1.15f), 3, 5);
    }
    if (t.goods == 5) for (float s : { -1.0f, 1.0f }) {
        const float r = s * .55f * W + (std::fabs(s * .55f * W - door) < 1.2f ? -s * .9f : 0);
        if (std::fabs(r - door) < 1.0f) continue;
        lathe(m, f.p(r, 0, 1.0f), { { .2f, 0 }, { .03f, .05f }, { .03f, .70f }, { .33f, .72f }, { .33f, .75f }, { 0, .75f } }, kPaint[5], 9);
        for (float k : { -.6f, .6f }) { f.box(w, r + k, .45f, 1.0f, .18f, .02f, .18f, kPlank); f.box(w, r + k * 1.28f, .68f, 1.0f, .02f, .2f, .17f, kPlank); for (float a : { -.15f, .15f }) for (float b : { -.15f, .15f }) beam(m, f.p(r + k + a, 0, 1 + b), f.p(r + k + a, .45f, 1 + b), .012f, kIron); }
        solidAt(out, f, r, .38f, 1.0f, .75f, .38f, .3f, Surface::Wood);
    }
    if (h.look % 7 == 0) for (float s : { -1.0f, 1.0f }) block(w, f.p(door + .95f, .45f, 1.35f + s * .16f), f.right * .28f, kUp * .45f - f.out * (s * .13f), f.out * .015f, s > 0 ? col : trim);
    // Over the shop: a cornice with brackets.
    for (float r = -W + .3f; r < W; r += .75f) f.box(p.of(NySkin::Metal), r, h.high - .62f, .22f, .07f, .16f, .20f, Vec3(.22f, .22f, .20f));
}
}

void shops(const NewYork& city, NyDetail& out) {
    NyPatches near_(56.0f, 78.0f), big(150.0f, 0.0f);
    uint32_t rng = 0x5400Fu;
    int n = 0;
    for (const KingsHouse& h : city.kingsHouses()) {
        if (h.kind != NyZone::Shops) continue;
        const Vec3 c(.5f * (h.at.x0 + h.at.x1), 0, .5f * (h.at.z0 + h.at.z1));
        shopfront(h, n++ * 7, out, big.at(c), near_.at(c), rng);
        // On the roof: a stack, a skylight, or a board on a frame.
        NyPart& r = big.at(c);
        const Vec3 t = c + kUp * h.high;
        if (h.look % 9 == 0) {
            const Side b(t + h.out * (h.out.x != 0 ? .5f * (h.at.x1 - h.at.x0) - 1.2f : 0), h.out);
            b.box(r.of(NySkin::SignBoard), 0, 2.7f, 0, 3.1f, 1.3f, .07f, kPaint[h.look % 8]);
            for (float s : { -2.4f, 0.0f, 2.4f }) { beam(r.of(NySkin::Ironwork), b.p(s, 0, -.15f), b.p(s, 4, -.15f), .06f, kIron); beam(r.of(NySkin::Ironwork), b.p(s, 0, -1.6f), b.p(s, 3, -.15f), .05f, kIron); }
            text(r.of(NySkin::Enamel), b.p(0, 2.35f, .09f), h.out, .72f, word({ "DRINK FIZZ", "TIDE SOAP", "KELPO", "SMOKED EEL", "GOOD BEDS" }, h.look % 5), kWhite, .01f);
        } else { box(r.of(NySkin::Brick), t + Vec3(1.2f, .7f, 1.8f), Vec3(.35f, .7f, .35f), Vec3(.36f, .17f, .12f)); if (h.look & 1) hip(r.of(NySkin::Metal), t + Vec3(-1.0f, .02f, -1.0f), 1.0f, .8f, .5f, 0, Vec3(.30f, .34f, .36f)); }
    }
    near_.into(out);
    big.into(out);
}

// =================================== lofts ===================================
void lofts(const NewYork& city, NyDetail& out) {
    NyPatches near_(80.0f, 150.0f), big(150.0f, 0.0f);
    uint32_t rng = 0x10F75u;
    static const char* const names[] = { "HOLLIS BROS TEA", "NORTH RIVER STORES", "E. MARL SPICES", "COOPERAGE NO 4", "BALE AND SONS", "KETTLE WORKS", "OAKUM - TAR - ROPE", "PELL SUGAR", "PAPER BOXES", "GRANT COFFEE" };
    int n = 0;
    for (const KingsHouse& h : city.kingsHouses()) {
        if (h.kind != NyZone::Loft) continue;
        const Front f(h);
        const Vec3 c(.5f * (h.at.x0 + h.at.x1), 0, .5f * (h.at.z0 + h.at.z1));
        NyPart& p = near_.at(c);
        NyPart& g = big.at(c);
        SimpleMeshData& m = p.of(NySkin::Metal);
        // Bays by width: a loading door every other one, under a canopy hung on rods.
        const int bays = std::max(2, (int)(f.half / 3.2f));
        for (int i = 0; i < bays; ++i) {
            const float r = -f.half + 2 * f.half * ((float)i + .5f) / (float)bays;
            if ((i + h.look) % 2) continue;
            const Vec3 shut = kPaint[(h.look + i) % 8] * .45f;
            f.box(m, r, 1.6f, .06f, 1.45f, 1.6f, .06f, shut);
            for (float y = .25f; y < 3.1f; y += .3f) f.box(m, r, y, .13f, 1.42f, .025f, .015f, shut * 1.4f);
            f.box(p.of(NySkin::Stone), r, 3.3f, .1f, 1.75f, .14f, .13f, kLime * .7f);
            f.box(p.of(NySkin::Planks), r, .42f, .75f, 1.7f, .42f, .7f, kPlank * .8f);                    // the dock
            solidAt(out, f, r, .42f, .75f, 1.7f, .42f, .7f, Surface::Wood);
            f.box(m, r, 3.75f, 1.2f, 2.0f, .06f, 1.2f, kIron * 2.5f);
            for (float s : { -1.8f, 1.8f }) { beam(m, f.p(r + s, 3.8f, 2.3f), f.p(r + s, 5.3f, .05f), .018f, kIron); f.box(p.of(NySkin::Granite), r + s, .3f, .12f, .12f, .3f, .12f, kGranite); }
        }
        // A hoist beam over a column of doors, painted iron stars where the ties come through.
        const float x = (h.look % 3 - 1) * .4f * f.half;
        beam(m, f.p(x, h.high - 1.1f, -.2f), f.p(x, h.high - 1.1f, 1.9f), .11f, kIron * 2);
        beam(m, f.p(x, h.high - 1.2f, 1.7f), f.p(x, h.high - 3.6f, 1.7f), .012f, kIron); f.box(m, x, h.high - 3.7f, 1.7f, .09f, .14f, .06f, kIron * 2);
        for (float y = 7.4f; y < h.high - 2.5f; y += 3.6f) for (float r = -f.half + 2.0f; r < f.half - 1; r += 5.2f)
            for (int k = 0; k < 5; ++k) { const float a = TWO_PI * (float)k / 5, b = PI / 5; tri(m, f.out, f.p(r, y, .09f), f.p(r + .22f * std::sin(a), y + .22f * std::cos(a), .05f), f.p(r + .09f * std::sin(a + b), y + .09f * std::cos(a + b), .05f), kIron); tri(m, f.out, f.p(r, y, .09f), f.p(r + .22f * std::sin(a), y + .22f * std::cos(a), .05f), f.p(r + .09f * std::sin(a - b), y + .09f * std::cos(a - b), .05f), kIron); }
        // The firm's name along the top, or down in big faded letters on every third.
        const char* name = names[n % 10];
        const float size = std::min(n % 3 ? .9f : 1.7f, 1.7f * f.half / textWidth(name, 1.0f));
        const float y = n % 3 ? h.high - .85f : 4.25f;
        if (n % 3 == 0) f.box(g.of(NySkin::Plaster), 0, y + .5f * size, .035f, .5f * textWidth(name, size) + .6f, .5f * size + .3f, .03f, kPitch * 1.2f);
        text(g.of(NySkin::Plaster), f.p(0, y, .075f), f.out, size, name, kWhite * .9f);
        // Roof: a timber tank on a frame, and a bulkhead.
        const Vec3 t = c + Vec3(pick(rng, -.3f, .3f) * (h.at.x1 - h.at.x0), h.high, pick(rng, -.3f, .3f) * (h.at.z1 - h.at.z0));
        if (h.look % 3 != 1) {
            for (int k = 0; k < 4; ++k) { const Vec3 o = heading(HALF_PI * ((float)k + .5f)) * 1.5f; beam(g.of(NySkin::Ironwork), t + o * 1.2f, t + o + kUp * 3.2f, .09f, kIron * 2); beam(g.of(NySkin::Ironwork), t + o + kUp * 3.1f, t + heading(HALF_PI * ((float)k + 1.5f)) * 1.5f + kUp * 3.1f, .08f, kIron * 2); }
            lathe(g.of(NySkin::Wood), t + kUp * 3.2f, { { 1.75f, 0 }, { 1.6f, 3.2f }, { 1.8f, 3.2f }, { 0, 4.5f } }, Vec3(.28f, .19f, .13f), 14);
        } else for (int k = 0; k < 3; ++k) {                           // north lights
            const Vec3 q = t + Vec3(0, 0, -4.0f + 4.0f * (float)k), u(0, 2.0f, 0), w(4.0f, 0, 0), d(0, 0, 3.4f);
            facing(g.of(NySkin::Metal), Vec3(0, 0, 1), q - w + d, q + w + d, q + w + d + u, q - w + d + u, kPane * 2);
            facing(g.of(NySkin::Metal), Vec3(0, 1, -.6f), q - w, q + w, q + w + d + u, q - w + d + u, kPitch * 1.3f);
            for (float s : { -1.0f, 1.0f }) tri(g.of(NySkin::Brick), Vec3(s, 0, 0), q + w * s, q + w * s + d, q + w * s + d + u, h.tint);
        }
        ++n;
    }
    near_.into(out);
    big.into(out);
}

// =================================== yards ===================================
// Behind the houses, seen from the roofs, the elevated bits of road and through gaps:
// board fences between plots, trees, sheds, washing.
void yards(const NewYork& city, NyDetail& out) {
    NyPatches p(64.0f, 110.0f);
    uint32_t rng = 0x7A4D5u;
    for (const KingsHouse& h : city.kingsHouses()) {
        if (h.kind != NyZone::Frame && h.kind != NyZone::Brownstone) continue;
        const Front f(h);
        // The depth free behind is half the block's inside.
        const NyBlock* in = nullptr;
        const Vec3 back = f.p(0, 0, -f.deep - 1.0f);
        for (const NyBlock& b : city.kings()) if (back.x > b.x0 && back.x < b.x1 && back.z > b.z0 && back.z < b.z1) in = &b;
        if (!in) continue;
        const float room = (h.out.x != 0 ? .5f * (in->x1 - in->x0) : .5f * (in->z1 - in->z0)) - h.front - f.deep;
        if (room < 5 || h.out.x != 0 || kingsin::yardTaken(back.x, back.z)) continue;
        NyPart& q = p.at(back);
        SimpleMeshData& w = q.of(NySkin::Wood);
        const float o = -f.deep, edge = f.half + (h.kind == NyZone::Frame ? 1.1f : 0.0f);
        const Vec3 board = kPlank * pick(rng, .7f, 1.3f);
        const float len = room - .2f;
        for (float a = 0; a < len; a += 1.5f) {
            const float hw = .5f * std::min(1.5f, len - a) - .03f;
            const Vec3 c = f.p(edge, .85f, o - a - hw);
            Side(c, f.right).slat(w, 0, -.85f, .85f, 0, hw, board * pick(rng, .9f, 1.1f));
            if ((int)(a / 1.5f) % 2) Side(c + f.out * hw, f.right).slat(w, 0, -.85f, .95f, .03f, .06f, board * .8f);
        }
        if (h.out.z > 0) for (float r = -edge; r < edge; r += 1.6f) f.slat(w, r + .8f, 0, 1.7f, o - len, .78f, board * pick(rng, .9f, 1.1f));
        // Back steps, and one thing or another in the plot.
        for (int i = 0; i < 3; ++i) f.box(w, -.3f * f.half, .09f + .18f * (float)i, o - .9f + .3f * (float)i, .6f, .09f + .001f * (float)i, .16f, kPlank);
        const int kind = h.look % 6;
        if (kind == 0) {                                               // washing on a line
            const Vec3 a = f.p(-.7f * edge, 2.0f, o - 1.5f), b = f.p(.6f * edge, 2.0f, o - len + 1.0f);
            for (const Vec3& e : { a, b }) beam(w, Vec3(e.x, 0, e.z), e + kUp * .1f, .05f, kPlank);
            beam(w, a, b, .006f, kWhite);
            const Vec3 d = normalize(b - a);
            for (float s = .6f; s < length(b - a) - 1.0f; s += pick(rng, .8f, 1.2f)) { const float hw = pick(rng, .22f, .4f), dh = pick(rng, .5f, 1.1f); const Vec3 e = a + d * s; cloth(q.of(NySkin::Moulded), e - d * hw, e + d * hw, e + d * hw - kUp * dh, e - d * hw - kUp * dh, dice(rng, 2) ? kWhite : kPaint[dice(rng, 8)]); }
        } else if (kind == 1) {
            const Vec3 c = f.p(.4f * edge, 0, o - len + 1.6f);
            box(w, c + kUp * 1.0f, Vec3(1.2f, 1.0f, 1.1f), board * .9f);
            gable(q, c + kUp * 2.0f, f.right, 1.2f, 1.1f, .6f, .12f, kPitch * 1.4f, NySkin::Wood, board * .9f);
        } else if (kind == 2 || kind == 3) {
            out.trees.push_back({ f.p(pick(rng, -.5f, .5f) * edge, 0, o - .55f * len), pick(rng, 5, 9), pick(rng, 1.8f, 3.0f), dice(rng, 1000) });
        } else if (kind == 4) for (int i = 0; i < 4; ++i) {            // beans
            const float r = -.6f * edge + .4f * edge * (float)i;
            f.box(q.of(NySkin::Brick), r, .08f, o - .55f * len, .4f, .08f, .32f * len, kTimber * .7f);
            for (float a = -.28f; a < .3f; a += .14f) bush(q.of(NySkin::Grass), f.p(r, .1f, o - .55f * len + a * len), pick(rng, .16f, .3f), rng);
        } else { lathe(q.of(NySkin::Enamel), f.p(0, 0, o - .5f * len), { { 1.5f, 0 }, { 1.5f, .5f }, { 1.42f, .5f }, { 1.42f, .4f }, { 0, .4f } }, kPaint[7], 16); f.box(w, -.6f * edge, .4f, o - .4f * len, .7f, .04f, .4f, kPlank); }
    }
    p.into(out);
}
}
} // namespace pm
