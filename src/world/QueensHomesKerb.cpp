// QueensHomesKerb.cpp - what goes on along the kerbs of the quiet streets: rubbish day,
// folding chairs, chalk, a hoop over the gutter, a hydrant somebody has opened, and one
// street where all of them have carried their tables out.
#include "QueensHomesKit.h"

namespace pm { namespace queenspart { namespace qhomes {
namespace {
constexpr float kWalk = 4.4f;                             // building line to kerb on these streets
constexpr float kPartyZ = 1660.0f, kPartyX0 = 3190.0f, kPartyX1 = 3322.0f;     // Orchard Road, one block of it

bool taken(const NyBlock& b, const Vec3& c, float r) {
    for (const NyTree& t : b.trees) if (lengthXZ(t.pos - c) < r) return true;
    for (const CityLamp& l : b.lamps) if (lengthXZ(l.pos - c) < r) return true;
    for (const CityFixture& f : b.fixtures) if (lengthXZ(f.base - c) < r + .3f) return true;
    return false;
}
void bag(Kit& k, float x, float z, float r, uint32_t& g) {
    const Vec3 col = rnd(g) < .8f ? ink::black * 1.3f : Vec3(.52f, .52f, .54f);
    k.lathe(k[S::BlackBag], x, 0, z, { { .85f * r, 0 }, { r, .55f * r }, { .55f * r, 1.2f * r }, { .04f, 1.42f * r }, { .10f, 1.42f * r + .12f } },
        col, 5);
}
void rubbish(Kit& k, uint32_t& g) {
    const int n = 2 + dice(g, 2);
    for (int i = 0; i < n; ++i) bag(k, -.7f + .55f * (float)i + pick(g, -.1f, .1f), pick(g, -.15f, .2f), pick(g, .24f, .34f), g);
    switch (dice(g, 7)) {
    case 0: {                                                           // a sofa that has had its day
        const Vec3 c = kCloth[dice(g, 8)] * 1.5f;
        slab(k, k[S::Plaster], -2.6f, -1.1f, .08f, .42f, -.35f, .35f, c); slab(k, k[S::Plaster], -2.6f, -1.1f, .42f, .85f, -.35f, -.15f, c * .9f);
        for (float x : { -2.7f, -1.15f }) slab(k, k[S::Plaster], x, x + .15f, .08f, .62f, -.35f, .35f, c * 1.1f);
        k.solid(-1.9f, .4f, 0, .8f, .4f, .35f, Surface::Wood);
        break;
    }
    // a mattress
    case 1: k.sheet(k[S::Plaster], Vec3(0, .2f, 1), Vec3(-2.3f, .02f, .30f), Vec3(-1.0f, .02f, .25f), Vec3(-1.0f, 1.75f, -.05f),
        Vec3(-2.3f, 1.75f, 0), Vec3(.60f, .58f, .52f), true); break;
    // a television
    case 2: slab(k, k[S::Wood], -1.75f, -1.05f, 0, .55f, -.25f, .25f, kPine * .5f); face(k, k[S::Metal], -1.68f, -1.25f, .10f, .47f, .26f, kPane);
    break;
    case 3: case 4: for (int i = 0; i < 3; ++i) slab(k, k[S::Plaster], -1.6f - .1f * (float)i, -.95f - .05f * (float)i, .32f * (float)i,
        .32f * (float)i + .30f, -.22f, .2f, ink::card * (1 - .08f * (float)i)); break;
    default: trashCan(k, -1.25f, 0); trashCan(k, -1.9f, .05f);
    }
}
void hopscotch(Kit& k, uint32_t& g) {
    const Vec3 chalk = lerp(kWhite, kBloom[dice(g, 7)], .35f);
    static const char* const no[8] = { "1", "2", "3", "4", "5", "6", "7", "8" };
    const float s = .42f;
    int n = 0;
    auto cell = [&](float x, float z) {
        for (float q : { 0.0f, s }) { k.flat(k[S::Plaster], x, z + q - .015f, x + s, z + q + .015f, .030f, chalk);
            k.flat(k[S::Plaster], x + q - .015f, z, x + q + .015f, z + s, .034f, chalk); }
        k.text(k[S::Plaster], no[n++], Vec3(x + .5f * s, .032f, z + .5f * s), Vec3(0, 0, -1), Vec3(1, 0, 0), .22f, chalk);
    };
    for (int row = 0; row < 6; ++row) { const float x = -1.3f + (s + .02f) * (float)row; if (row == 2 || row == 4) { cell(x, -s - .01f);
        cell(x, .01f); } else cell(x, -.5f * s); }
    for (int i = 0; i < 3; ++i) k.flat(k[S::Plaster], 1.6f + .3f * (float)i, -.4f + .1f * (float)i, 1.75f + .3f * (float)i, -.25f + .1f * (float)i,
        .031f, kBloom[dice(g, 7)]);
}
void chairs(Kit& k, uint32_t& g) {
    const int n = 2 + dice(g, 2);
    for (int i = 0; i < n; ++i) lawnChair(k, -.8f + .8f * (float)i, 0, pick(g, -.35f, .35f) + (rnd(g) < .5f ? PI : 0), kCloth[dice(g, 8)]);
    // ice and what is in it
    slab(k, k[S::Plaster], 1.35f, 1.85f, .02f, .34f, -.17f, .17f, kCloth[1] * 1.3f); slab(k, k[S::Plaster], 1.33f, 1.87f, .34f, .40f, -.19f, .19f,
        kVinyl);
    // the ball game
    slab(k, k[S::Plaster], 1.48f, 1.72f, .40f, .60f, -.06f, .06f, ink::black * 2); k.pipe(k[S::Metal], Vec3(1.70f, .60f, 0), Vec3(1.95f, .98f, 0),
        .006f, kZinc, 3);
}
// Chalked and painted on the tarmac: bases, a box on the pavement side, last summer's score.
void stickball(Kit& k) {
    const Vec3 c = kWhite * .8f;
    for (int i = 0; i < 3; ++i) {
        const float x = -7.0f + 7.0f * (float)i, z = i == 1 ? 2.6f : 1.2f;
        k.flat(k[S::Plaster], x - .3f, z - .3f, x + .3f, z + .3f, .050f, c);
    }
    for (float s : { -.55f, .55f }) k.flat(k[S::Plaster], -9.0f, 1.2f + s - .03f, -7.6f, 1.2f + s + .03f, .050f, c);
    k.text(k[S::Plaster], "HOME", Vec3(-7.0f, .052f, .55f), Vec3(-1, 0, 0), Vec3(0, 0, -1), .32f, c);
    k.text(k[S::Plaster], "ORCHARD 9 LARCH 7", Vec3(1.5f, .052f, .5f), Vec3(-1, 0, 0), Vec3(0, 0, -1), .30f, kBloom[2]);
}
void hydrant(Kit& k, uint32_t& g) {
    // Off with the cap: a rope of water over the gutter, and the street black with it.
    const Vec3 wet(.045f, .05f, .058f), water(.52f, .60f, .66f);
    std::vector<Vec3> rim;
    for (int i = 0; i < 14; ++i) { const float a = TWO_PI * (float)i / 14, r = pick(g, .8f, 1.1f);
        rim.push_back(Vec3(2.6f * r * std::sin(a), .045f, 1.75f + 1.55f * r * std::cos(a))); }
    for (int i = 0; i < 14; ++i) k.tri(k[S::Metal], kUp, Vec3(0, .045f, 1.75f), rim[(size_t)i], rim[(size_t)((i + 1) % 14)], wet);
    k.flat(k[S::Metal], -9.0f, .62f, 5.0f, .95f, .056f, wet * 1.4f);       // running away along the kerb
    for (int j = 0; j < 5; ++j) {
        const float off = .11f * (float)(j - 2);
        Vec3 q(0, .55f, .2f);
        for (int i = 1; i <= 4; ++i) {
            const float t = (float)i / 4;
            const Vec3 n(off * 3.6f * t, .55f + .75f * t * (1.0f - 1.72f * t) * (1 - .1f * std::fabs((float)j - 2)), .2f + 1.55f * t);
            k.pipe(k[S::Plaster], q, n, .022f + .012f * t, water * (.9f + .05f * (float)(j % 3)), 3);
            q = n;
        }
        k.ball(k[S::Plaster], q.x, .06f, q.z, .16f, .07f, .14f, water, 2, 5);
    }
}
void party(Kit& k, uint32_t& g, int nth) {
    // One long table to a house, a paper cloth, whatever each of them cooks best.
    const Vec3 paper = nth % 3 == 0 ? kVinyl : nth % 3 == 1 ? kBloom[0] * .9f : kPoolBlue;
    k.box(k[S::Plaster], 0, .74f, 0, 1.5f, .02f, .38f, paper, Whole);
    for (float s : { -1.0f, 1.0f }) face(k, k[S::Plaster], -1.5f, 1.5f, .50f, .74f, s * .385f, paper * .9f, s < 0);
    for (float s : { -1.2f, 1.2f }) for (float q : { -.3f, .3f }) k.pipe(k[S::ZincSheet], Vec3(s, 0, q), Vec3(s, .74f, q), .018f, kZinc, 3);
    k.solid(0, .38f, 0, 1.5f, .38f, .38f, Surface::Wood);
    for (int i = 0; i < 6; ++i) {
        const float x = -1.25f + .5f * (float)i, z = pick(g, -.18f, .18f);
        switch (dice(g, 4)) {
        // a pot with its lid on
        case 0: k.lathe(k[S::Metal], x, .76f, z, { { .17f, 0 }, { .19f, .16f }, { .02f, .20f }, { .03f, .24f }, { 0, .25f } }, kZinc, 7); break;
        case 1: k.lathe(k[S::Plaster], x, .76f, z, { { .10f, 0 }, { .19f, .09f }, { 0, .08f } }, kBloom[dice(g, 7)], 7);
        k.ball(k[S::Grass], x, .85f, z, .15f, .07f, .15f, kLeafy, 2, 6); break;
        // cake
        case 2: k.lathe(k[S::Plaster], x, .76f, z, { { .16f, 0 }, { .16f, .10f }, { 0, .11f } }, Vec3(.40f, .24f, .12f), 8); break;
        default: for (int j = 0; j < 3; ++j) k.lathe(k[S::Plaster], x - .1f + .1f * (float)j, .76f, z, { { .035f, 0 }, { .035f, .16f },
            { .012f, .22f }, { 0, .24f } }, j & 1 ? kCloth[0] : kBloom[5], 5);
        }
    }
    for (int i = 0; i < 3; ++i) gardenChair(k, -.95f + .95f * (float)i, -.75f, pick(g, -.3f, .3f), nth & 1 ? kVinyl : kCloth[0] * 1.3f);
    if (nth % 3 == 0) { barbecue(k, 2.2f, 0, 1); k.solid(2.2f, .5f, 0, .3f, .5f, .3f); }
    for (int i = 0; i < 3; ++i) { const Vec3 b(-1.45f + .18f * (float)i, 1.75f + .16f * (float)(i % 2), .1f * (float)(i - 1));
        k.pipe(k[S::Plaster], Vec3(-1.45f, .76f, 0), b, .004f, kVinyl, 3); k.ball(k[S::Plaster], b.x, b.y + .17f, b.z, .13f, .17f, .13f,
        kBloom[(nth + i) % 7], 3, 5); }
}
void bunting(NyDetail& out, Layers& L, uint32_t& g) {
    for (float x = kPartyX0; x <= kPartyX1; x += 16.0f) {
        const float half = 5.2f;                                         // from pole to pole across the street, high enough for a fire engine
        const Vec3 a(x, 6.9f, kPartyZ - half), b(x + 1.5f, 6.9f, kPartyZ + half);
        Kit k(L.cars.at(Vec3(x, 0, kPartyZ)), out, Frame{ Vec3(), Vec3(1, 0, 0), Vec3(0, 0, 1) });
        for (const Vec3& e : { a, b }) { k.pipe(k[S::Softwood], Vec3(e.x, 0, e.z), e, .035f, kPine, 4);
            out.solid(Vec3(e.x, 3.4f, e.z), Vec3(.05f, 3.4f, .05f), Surface::Wood); }
        const int n = 12;
        Vec3 last = a;
        for (int i = 1; i <= n; ++i) {
            const float t = (float)i / (float)n;
            const Vec3 q = lerp(a, b, t) - kUp * (3.6f * t * (1 - t));
            k.sheet(k[S::Plaster], Vec3(1, 0, 0), last - kUp * .01f, q - kUp * .01f, q + kUp * .01f, last + kUp * .01f, kVinyl, true);
            const Vec3 m = (last + q) * .5f, d = (q - last) * .32f, col = kBloom[(i + dice(g, 2)) % 7];
            for (float s : { -1.0f, 1.0f }) k.tri(k[S::Plaster], Vec3(s, 0, 0), m - d, m + d, m - kUp * .34f, col);
            last = q;
        }
    }
}
} // namespace

void kerbLife(const Here& here, Layers& L, NyDetail& out) {
    int nth = 0, balls = 0;
    for (const House& h : here.town.houses) {
        if ((h.kind != Home::Terrace && h.kind != Home::Detached) || h.at.x0 > 3550) continue;
        const queenspart::Front q(h);
        uint32_t g = seedAt(q.at.x, q.at.z, 91);
        const NyBlock* in = nullptr;
        for (const NyBlock& b : here.town.blocks) if (q.at.x > b.x0 - 1 && q.at.x < b.x1 + 1 && q.at.z > b.z0 - 1 && q.at.z < b.z1 + 1) { in = &b;
            break; }
        if (!in) continue;
        const float kerb = h.front + kWalk;
        const Vec3 at = q.p(pick(g, -.25f, .25f) * q.half, 0, kerb - .95f);
        // Not over the end of the block, where the crossing is.
        if (h.out.z != 0 ? at.x < in->x0 + 3 || at.x > in->x1 - 3 : at.z < in->z0 + 8 || at.z > in->z1 - 8) continue;
        const float street = h.out.x != 0 ? 0 : at.z + h.out.z * (.95f + 4.6f);
        bool wide = h.out.x != 0;                                        // two lanes each way: no games there
        for (int i = 0; i < kRows; ++i) wide = wide || (wideZ(i) && std::fabs(kZ[i] - (at.z + h.out.z * (.95f + kerbZ(i)))) < 1);
        const Frame f = Frame::facing(at, h.out);
        Kit k(L.fine.at(at), out, f);
        if (h.out.z != 0 && std::fabs(street - kPartyZ) < 1 && at.x > kPartyX0 && at.x < kPartyX1) {
            if (nth % 4 != 2 && !taken(*in, at, 1.9f)) party(k, g, nth);
            ++nth;
            continue;
        }
        // The lorry comes down one street in three on any morning, and everybody has put out for it.
        const uint32_t row = seedAt(h.out.x != 0 ? q.at.x : in->x0, h.out.x != 0 ? in->z0 : q.at.z, 17) >> 6;
        const float c = rnd(g);
        if (row % 3 == 0 && c < .31f) { if (!taken(*in, k.at(Vec3(-.85f, 0, 0)), 2.0f)) rubbish(k, g); continue; }
        const float e = c - (row % 3 == 0 ? .31f : 0);
        if (e < .045f) { if (!taken(*in, at, 1.5f)) chairs(k, g); }
        else if (e < .075f) { Kit w = k.in(0, 0, -1.1f); if (!taken(*in, w.f.o, .6f)) hopscotch(w, g); }
        else if (e < .115f) { if (!taken(*in, at, .7f)) { library(k, 0, 0, kDoors[dice(g, 9)] * 1.2f, g);
            k.solid(0, .8f, 0, .3f, .8f, .2f, Surface::Wood); } }
        else if (e < .145f && !wide && h.out.z != 0) { if (!taken(*in, at, 1.6f)) { hoop(k, 0, 1.30f, 3.05f, true);
            k.solid(0, 1.6f, .55f, .07f, 1.6f, .07f); } }
        else if (e < .175f) { Kit w = k.in(0, 0, .1f, HALF_PI + .1f); if (!taken(*in, at, 1.1f)) nystreet::bicycle(w, kBloom[dice(g, 7)]); }
        else if (e < .20f && !wide && h.out.z < 0 && balls < 9) { Kit s = k.in(0, 0, .95f + .4f); stickball(s); ++balls; }
    }
    uint32_t g = 0x7E1Du;
    bunting(out, L, g);
    // Hydrants of the quiet streets: one in nine is open this afternoon.
    int seen = 0;
    for (const NyBlock& b : here.town.blocks) {
        if (b.zone != NyZone::Brownstone && b.zone != NyZone::Frame) continue;
        for (const CityFixture& f : b.fixtures) {
            if (f.kind != FixtureKind::Hydrant || f.out.z == 0) continue;
            const float mid = f.base.z + f.out.z * (.6f + 4.6f);
            bool quiet = false;
            for (int i = 0; i < kRows; ++i) quiet = quiet || (!wideZ(i) && i != kMeridian && std::fabs(kZ[i] - mid) < .5f);
            if (!quiet || ++seen % 9 != 4) continue;
            Kit k(L.fine.at(f.base), out, Frame::facing(f.base, f.out));
            hydrant(k, g);
        }
    }
}
}}} // namespace pm::queenspart::qhomes
