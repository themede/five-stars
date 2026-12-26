// What people sell, carry, drink from and run under: stalls, the high striker, the
// marathon's arch and tables, a protest's boards.
#include "NyEventThings.h"
#include "NyHarbourKit.h"

namespace pm {
using namespace nykit;
namespace nyevent {
namespace {
const Vec3 kWood(.40f, .28f, .16f), kDark(.20f, .14f, .08f), kWhite(.68f, .68f, .65f), kBlack(.05f, .05f, .055f), kSteel(.28f, .29f, .31f);

// A frame of poles, a striped roof with a scalloped edge, a counter with a skirt. What
// lies on the counter is the trade's own. Lit by three bulbs after dark.
void booth(NyPart& p, const Vec3& a, const Vec3& b) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    for (float x : { -1.45f, 1.45f }) {
        beam(p.of(NySkin::Brushed), Vec3(x, 0, .55f), Vec3(x, 2.25f, .55f), .025f, kSteel);
        beam(p.of(NySkin::Brushed), Vec3(x, 0, -1.25f), Vec3(x, 2.65f, -1.25f), .025f, kSteel);
    }
    const int n = 10;
    for (int i = 0; i < n; ++i) {
        const float x0 = -1.6f + .32f * (float)i, x1 = x0 + .32f;
        const Vec3 col = i % 2 ? a : b;
        cloth(m, Vec3(x0, 2.70f, -1.35f), Vec3(x1, 2.70f, -1.35f), Vec3(x1, 2.22f, .95f), Vec3(x0, 2.22f, .95f), col);
        // The scallop hangs from the front edge.
        const Vec3 l(x0, 2.22f, .95f), r(x1, 2.22f, .95f), d(0, -.16f, .02f);
        cloth(m, l, r, r + d, l + d, col);
        for (float s : { -1.0f, 1.0f }) tri(m, Vec3(0, 0, s), l + d, r + d, (l + r) * .5f + d * 1.75f, col);
    }
    block(p.of(NySkin::Wood), Vec3(0, .86f, .35f), Vec3(1.45f, 0, 0), Vec3(0, .025f, 0), Vec3(0, 0, .36f), kWood);
    for (int i = 0; i < 9; ++i) {
        const float x0 = -1.42f + .3156f * (float)i;
        facing(m, Vec3(0, 0, 1), Vec3(x0, .05f, .69f), Vec3(x0 + .3156f, .05f, .69f + (i % 2 ? .03f : -.03f)), Vec3(x0 + .3156f, .84f, .69f), Vec3(x0, .84f, .69f), i % 2 ? a * .9f : a);
    }
    for (float s : { -1.0f, 1.0f }) facing(m, Vec3(s, 0, 0), Vec3(s * 1.42f, .05f, .0f), Vec3(s * 1.42f, .05f, .69f), Vec3(s * 1.42f, .84f, .69f), Vec3(s * 1.42f, .84f, .0f), a * .9f);
    for (int i = -1; i <= 1; ++i) ball(p.glow, Vec3(.9f * (float)i, 2.10f, .5f), Vec3(.055f, .075f, .055f), Vec3(1.0f, .78f, .45f), 4, 7);
}

void stallFruit(NyPart& p) {
    booth(p, kGay[3], kWhite);
    SimpleMeshData& m = p.of(NySkin::Plaster);
    uint32_t rng = 31;
    const Vec3 fruit[6] = { { .55f, .08f, .05f }, { .64f, .30f, .03f }, { .30f, .46f, .07f }, { .62f, .52f, .08f }, { .22f, .07f, .20f }, { .60f, .16f, .10f } };
    for (int i = 0; i < 6; ++i) {
        // Trays propped towards the buyer, each with its own heap.
        const Vec3 c(-1.18f + .47f * (float)i, .97f, .36f);
        const Vec3 up = normalize(Vec3(0, 1, .45f)), f = normalize(Vec3(0, -.45f, 1));
        block(p.of(NySkin::Wood), c, Vec3(.215f, 0, 0), up * .035f, f * .30f, kDark);
        for (int r = 0; r < 5; ++r) for (int k = 0; k < 4; ++k)
            ball(m, c + up * .075f + Vec3(-.15f + .10f * (float)k + pick(rng, -.012f, .012f), 0, 0) + f * (-.23f + .115f * (float)r), Vec3(.054f, .052f, .054f), fruit[i] * pick(rng, .85f, 1.15f), 3, 6);
    }
    for (int i = 0; i < 5; ++i) rod(m, Vec3(-1.1f + .5f * (float)i, 2.05f, -.9f), Vec3(-1.08f + .5f * (float)i, 1.72f, -.88f), .06f, .02f, Vec3(.60f, .50f, .10f), 6);
}

void stallBread(NyPart& p) {
    booth(p, kGay[4], Vec3(.62f, .52f, .36f));
    SimpleMeshData& m = p.of(NySkin::Plaster);
    uint32_t rng = 77;
    const Vec3 crust(.44f, .24f, .09f);
    for (int i = 0; i < 9; ++i) {
        const Vec3 c(-1.2f + .30f * (float)i, .94f, .22f + .20f * (float)(i % 2));
        if (i % 3 == 0) for (int k = 0; k < 5; ++k) rod(m, c + Vec3(.05f * (float)(k - 2), .02f + .045f * (float)(k % 2), -.24f), c + Vec3(.05f * (float)(k - 2) + pick(rng, -.02f, .02f), .03f + .045f * (float)(k % 2), .28f), .035f, .03f, crust * pick(rng, .9f, 1.2f), 6);
        else if (i % 3 == 1) { ball(m, c, Vec3(.13f, .10f, .13f), crust, 5, 10); for (float x : { -.05f, .05f }) block(m, c + Vec3(x, .088f, 0), Vec3(.007f, 0, .02f), Vec3(0, .012f, 0), Vec3(-.02f, 0, .07f), kWhite); }
        else for (int k = 0; k < 6; ++k) { const float a = TWO_PI * (float)k / 6; ball(m, c + Vec3(.085f * std::sin(a), 0, .085f * std::cos(a)), Vec3(.055f, .045f, .055f), crust * 1.2f, 4, 6); }
    }
    // Jars at the back, honey and pickles.
    block(p.of(NySkin::Wood), Vec3(0, 1.28f, -1.1f), Vec3(1.35f, 0, 0), Vec3(0, .015f, 0), Vec3(0, 0, .12f), kWood);
    for (int i = 0; i < 12; ++i) {
        const Vec3 c(-1.2f + .218f * (float)i, 1.295f, -1.1f);
        lathe(m, c, { { .05f, 0 }, { .055f, .13f }, { .04f, .15f } }, i % 3 ? Vec3(.55f, .30f, .04f) : Vec3(.26f, .36f, .08f), 8);
        lathe(m, c, { { .045f, .15f }, { .045f, .175f }, { 0, .176f } }, kGay[i % 4], 8);
    }
}

void stallCloth(NyPart& p) {
    booth(p, kGay[5], kGay[1]);
    SimpleMeshData& m = p.of(NySkin::Plaster);
    // Scarves over a rail, hats on the counter.
    beam(p.of(NySkin::Brushed), Vec3(-1.4f, 1.95f, -.6f), Vec3(1.4f, 1.95f, -.6f), .015f, kSteel);
    for (int i = 0; i < 11; ++i) {
        const float x = -1.3f + .26f * (float)i, l = .55f + .18f * (float)((i * 7) % 4);
        cloth(m, Vec3(x - .09f, 1.96f, -.575f), Vec3(x + .09f, 1.96f, -.575f), Vec3(x + .10f, 1.96f - l, -.54f), Vec3(x - .08f, 1.96f - l, -.54f), kGay[(i * 3) % 8]);
        cloth(m, Vec3(x - .09f, 1.96f, -.625f), Vec3(x + .09f, 1.96f, -.625f), Vec3(x + .08f, 1.96f - .8f * l, -.66f), Vec3(x - .10f, 1.96f - .8f * l, -.66f), kGay[(i * 3) % 8] * .9f);
    }
    for (int i = 0; i < 7; ++i) {
        const Vec3 c(-1.15f + .385f * (float)i, .89f, .32f + .10f * (float)(i % 2));
        const Vec3 col = kGay[(i * 5 + 2) % 8];
        lathe(m, c, { { .17f, 0 }, { .165f, .015f }, { .095f, .02f }, { .09f, .11f }, { .05f, .135f }, { 0, .13f } }, col, 12);
        lathe(m, c, { { .097f, .022f }, { .096f, .045f } }, kBlack, 12);
    }
}

// Pegs and rings: throw three.
void stallGames(NyPart& p) {
    booth(p, kGay[0], kGay[6]);
    SimpleMeshData& m = p.of(NySkin::Plaster);
    for (int r = 0; r < 3; ++r) for (int i = 0; i < 7; ++i) {
        const Vec3 c(-1.2f + .40f * (float)i + (r % 2 ? .1f : -.1f), .55f + .28f * (float)r, -.55f - .28f * (float)r);
        lathe(m, c, { { .05f, 0 }, { .05f, .09f }, { .02f, .16f }, { .02f, .22f }, { 0, .221f } }, kGay[(i + r * 3) % 8], 8);
    }
    for (int r = 0; r < 3; ++r) block(p.of(NySkin::Wood), Vec3(0, .53f + .28f * (float)r, -.55f - .28f * (float)r), Vec3(1.38f, 0, 0), Vec3(0, .02f, 0), Vec3(0, 0, .13f), kWood);
    for (int i = 0; i < 4; ++i) for (int k = 0; k < 8; ++k) {
        const float a = TWO_PI * (float)k / 8, b = TWO_PI * (float)(k + 1) / 8;
        const Vec3 c(-.6f + .4f * (float)i, .895f + .012f * (float)(i % 2), .4f);
        rod(m, c + Vec3(.08f * std::sin(a), 0, .08f * std::cos(a)), c + Vec3(.08f * std::sin(b), 0, .08f * std::cos(b)), .009f, .009f, kGay[i], 5);
    }
    // The prizes: bears, sitting along the back.
    for (int i = 0; i < 5; ++i) {
        const Vec3 c(-1.1f + .55f * (float)i, 1.62f, -1.12f), col = i % 2 ? Vec3(.40f, .24f, .12f) : Vec3(.62f, .56f, .46f);
        ball(m, c, Vec3(.12f, .14f, .11f), col, 5, 8); ball(m, c + Vec3(0, .20f, .02f), Vec3(.09f, .085f, .085f), col, 5, 8);
        for (float s : { -1.0f, 1.0f }) { ball(m, c + Vec3(s * .075f, .275f, .01f), Vec3(.03f, .03f, .02f), col, 3, 6); ball(m, c + Vec3(s * .08f, -.10f, .12f), Vec3(.045f, .045f, .08f), col, 4, 6); ball(m, c + Vec3(s * .13f, .03f, .06f), Vec3(.035f, .07f, .035f), col, 4, 6); }
        for (float s : { -1.0f, 1.0f }) box(m, c + Vec3(s * .03f, .215f, .104f), Vec3(.009f, .009f, .006f), kBlack);
    }
    block(p.of(NySkin::Wood), Vec3(0, 1.45f, -1.12f), Vec3(1.4f, 0, 0), Vec3(0, .018f, 0), Vec3(0, 0, .13f), kWood);
}

// A tower with lamps up it, a bell on top, a pad to strike before it (+z).
void striker(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    box(p.of(NySkin::Wood), Vec3(0, .08f, .35f), Vec3(.65f, .08f, .95f), kDark);
    box(m, Vec3(0, 2.4f, 0), Vec3(.28f, 2.25f, .07f), kGay[0]);
    box(m, Vec3(0, 2.4f, .075f), Vec3(.05f, 2.2f, .012f), kWhite);
    for (int i = 0; i < 9; ++i) {
        const float y = .55f + .46f * (float)i;
        box(m, Vec3(.15f, y, .078f), Vec3(.07f, .012f, .006f), kGay[1]);
        ball(p.glow, Vec3(-.17f, y, .09f), Vec3(.04f, .04f, .03f), i % 2 ? Vec3(1.0f, .30f, .12f) : Vec3(1.0f, .80f, .30f), 3, 7);
    }
    lathe(p.of(NySkin::Metal), Vec3(0, 4.68f, .06f), { { .20f, 0 }, { .18f, .05f }, { .12f, .16f }, { .03f, .20f }, { 0, .21f } }, Vec3(.60f, .44f, .12f), 14);
    box(m, Vec3(0, 5.07f, 0), Vec3(.72f, .17f, .06f), kGay[2]);
    text(m, Vec3(0, 4.96f, .08f), Vec3(0, 0, 1), .22f, "STRONG", kGay[1], .015f);
    text(m, Vec3(0, 4.96f, -.08f), Vec3(0, 0, -1), .22f, "STRONG", kGay[1], .015f);
    lathe(m, Vec3(0, .16f, .95f), { { .17f, 0 }, { .17f, .10f }, { .14f, .13f }, { 0, .131f } }, kBlack, 14);
}

// START one way, FINISH the other: 9 m wide, five high, blown up.
void arch(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    const Vec3 a(.08f, .34f, .52f);
    for (float x : { -4.6f, 4.6f }) {
        for (int i = 0; i < 6; ++i) lathe(m, Vec3(x, .75f * (float)i, 0), { { .42f, 0 }, { .52f, .18f }, { .52f, .57f }, { .42f, .75f } }, i % 2 ? kWhite : a, 14);
        box(m, Vec3(x, .05f, 0), Vec3(.7f, .05f, .7f), kBlack);
    }
    for (int i = 0; i < 12; ++i) rod(m, Vec3(-5.1f + .85f * (float)i, 5.0f, 0), Vec3(-5.1f + .85f * (float)(i + 1), 5.0f, 0), .56f, .56f, i % 2 ? kWhite : a, 14);
    block(m, Vec3(0, 5.0f, 0), Vec3(3.2f, 0, 0), Vec3(0, .44f, 0), Vec3(0, 0, .60f), a);
    text(m, Vec3(0, 4.68f, .615f), Vec3(0, 0, 1), .62f, "FINISH", kWhite);
    text(m, Vec3(0, 4.68f, -.615f), Vec3(0, 0, -1), .62f, "START", kWhite);
}

void waterTable(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    block(m, Vec3(0, .74f, 0), Vec3(1.2f, 0, 0), Vec3(0, .02f, 0), Vec3(0, 0, .38f), kWhite);
    for (float x : { -1.05f, 1.05f }) for (float z : { -.30f, .30f }) rod(p.of(NySkin::Brushed), Vec3(x, 0, z), Vec3(x * .95f, .72f, z), .015f, .015f, kSteel, 6);
    for (int i = 0; i < 9; ++i) for (int k = 0; k < 4; ++k) lathe(m, Vec3(-1.05f + .20f * (float)i, .76f, -.24f + .14f * (float)k), { { .028f, 0 }, { .038f, .095f }, { .034f, .095f }, { .033f, .080f }, { 0, .080f } }, Vec3(.10f, .36f, .56f), 7);
    lathe(m, Vec3(.95f, .76f, 0), { { .17f, 0 }, { .19f, .32f }, { .19f, .42f }, { .06f, .46f }, { 0, .46f } }, kGay[4], 14);
}

void mileSign(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    rod(p.of(NySkin::Brushed), Vec3(0, 0, 0), Vec3(0, 2.6f, 0), .025f, .025f, kSteel, 7);
    lathe(m, Vec3(), { { .26f, 0 }, { .26f, .08f }, { .05f, .14f } }, kBlack, 12);
    block(m, Vec3(0, 2.3f, 0), Vec3(.42f, 0, 0), Vec3(0, .42f, 0), Vec3(0, 0, .03f), kGay[1]);
    for (float s : { -1.0f, 1.0f }) { text(m, Vec3(0, 2.28f, .035f * s), Vec3(0, 0, s), .30f, "20", kBlack); text(m, Vec3(0, 2.03f, .035f * s), Vec3(0, 0, s), .16f, "MILE", kBlack); }
}

// A board on a stick. Short words: they have to be read from across a road.
void board(NyPart& p, const char* top, const char* low, const Vec3& col, const Vec3& ink) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    rod(p.of(NySkin::Wood), Vec3(0, -.30f, 0), Vec3(0, 1.25f, 0), .014f, .014f, kWood, 6);
    block(m, Vec3(0, 1.02f, .02f), Vec3(.44f, 0, 0), Vec3(0, .31f, 0), Vec3(0, 0, .008f), col);
    for (float s : { -1.0f, 1.0f }) {
        const float z = .02f + .010f * s, h = std::min(.20f, .80f / (.95f * (float)std::strlen(top) - .28f)), l = std::min(.20f, .80f / (.95f * (float)std::strlen(low) - .28f));
        text(m, Vec3(0, 1.07f, z), Vec3(0, 0, s), h, top, ink);
        text(m, Vec3(0, .78f, z), Vec3(0, 0, s), l, low, ink);
    }
}

void banner(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    for (int i = 0; i < 5; ++i) {
        const float x0 = -2.0f + .8f * (float)i, z0 = .04f * (float)(i % 2), z1 = .04f * (float)((i + 1) % 2);
        cloth(m, Vec3(x0, 0, z0), Vec3(x0 + .8f, 0, z1), Vec3(x0 + .8f, -.85f, z1 * 1.5f), Vec3(x0, -.85f, z0 * 1.5f), kWhite);
    }
    for (float s : { -1.0f, 1.0f }) text(m, Vec3(0, -.62f, s > 0 ? .07f : -.02f), Vec3(0, 0, s), .34f, "SIT DOWN", kGay[0]);
}

void pumpkins(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    uint32_t rng = 9;
    auto one = [&](const Vec3& c, float r) {
        const Vec3 col = Vec3(.60f, .25f, .03f) * pick(rng, .85f, 1.12f);
        for (int i = 0; i < 7; ++i) { const float a = TWO_PI * (float)i / 7; ball(m, c + Vec3(.42f * r * std::sin(a), r * .78f, .42f * r * std::cos(a)), Vec3(r * .60f, r * .78f, r * .60f), i % 2 ? col : col * .92f, 5, 7); }
        rod(m, c + kUp * (r * 1.45f), c + Vec3(.2f * r, r * 1.95f, 0), .16f * r, .10f * r, Vec3(.18f, .26f, .08f), 6);
    };
    for (int i = 0; i < 5; ++i) one(Vec3(-.95f + .46f * (float)i, 0, pick(rng, -.05f, .05f)), .23f);
    for (int i = 0; i < 4; ++i) one(Vec3(-.72f + .46f * (float)i, 0, .45f), .21f);
    for (int i = 0; i < 4; ++i) one(Vec3(-.72f + .46f * (float)i, .30f, .16f), .19f);
}

void crate(NyPart& p) {
    SimpleMeshData& w = p.of(NySkin::Wood);
    box(w, Vec3(0, .02f, 0), Vec3(.30f, .015f, .20f), kDark);
    for (int k = 0; k < 3; ++k) for (float s : { -1.0f, 1.0f }) {
        block(w, Vec3(0, .06f + .10f * (float)k, s * .20f), Vec3(.31f, 0, 0), Vec3(0, .04f, 0), Vec3(0, 0, .008f), kWood);
        block(w, Vec3(s * .30f, .06f + .10f * (float)k, 0), Vec3(.008f, 0, 0), Vec3(0, .04f, 0), Vec3(0, 0, .195f), kWood * .92f);
    }
    uint32_t rng = 4;
    for (int i = 0; i < 6; ++i) for (int k = 0; k < 4; ++k) ball(p.of(NySkin::Plaster), Vec3(-.235f + .094f * (float)i, .24f + pick(rng, 0, .03f), -.135f + .09f * (float)k), Vec3(.048f, .046f, .048f), Vec3(.52f, .08f, .05f) * pick(rng, .8f, 1.2f), 3, 6);
}
}

void buildFair(std::vector<NyModel>& all) {
    stallFruit(slot(all, EventThing::StallFruit, 190));
    stallBread(slot(all, EventThing::StallBread, 190));
    stallCloth(slot(all, EventThing::StallCloth, 190));
    stallGames(slot(all, EventThing::StallGames, 190));
    striker(slot(all, EventThing::Striker, 220));
    lathe(slot(all, EventThing::StrikerPuck, 120).of(NySkin::Enamel), Vec3(), { { .06f, -.05f }, { .06f, .05f }, { 0, .06f } }, kBlack * 2.0f, 10);
    NyPart& mallet = slot(all, EventThing::Mallet, 60);
    rod(mallet.of(NySkin::Wood), Vec3(0, -.15f, 0), Vec3(0, .82f, 0), .017f, .015f, kWood, 7);
    rod(mallet.of(NySkin::Wood), Vec3(0, .86f, -.16f), Vec3(0, .86f, .16f), .085f, .085f, kDark, 12);
    arch(slot(all, EventThing::Arch, 420));
    waterTable(slot(all, EventThing::WaterTable, 110));
    mileSign(slot(all, EventThing::MileSign, 170));
    lathe(slot(all, EventThing::Cup, 40).of(NySkin::Plaster), Vec3(), { { .028f, 0 }, { .038f, .095f }, { .034f, .095f }, { .033f, .080f }, { 0, .080f } }, Vec3(.10f, .36f, .56f), 8);
    board(slot(all, EventThing::SignBench, 130), "MORE", "BENCHES", kWhite, kGay[2]);
    board(slot(all, EventThing::SignLunch, 130), "LONGER", "LUNCH", kGay[1], kBlack);
    board(slot(all, EventThing::SignTrain, 130), "NIGHT", "TRAINS", kGay[2], kWhite);
    board(slot(all, EventThing::SignPigeon, 130), "BE KIND TO", "PIGEONS", kWhite, kGay[3]);
    banner(slot(all, EventThing::HeldBanner, 150));
    pumpkins(slot(all, EventThing::Pumpkins, 110));
    crate(slot(all, EventThing::Crate, 90));
}
}
} // namespace pm
