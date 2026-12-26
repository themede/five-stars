// A film crew's gear, whatever it takes to mend a street, a fire's flames and hoses,
// and the crane that lifts a water tank onto a roof.
#include "NyEventThings.h"
#include "NyHarbourKit.h"

namespace pm {
using namespace nykit;
namespace nyevent {
namespace {
const Vec3 kOrange(.62f, .20f, .03f), kWhite(.68f, .68f, .65f), kBlack(.05f, .05f, .055f), kSteel(.28f, .29f, .31f), kYellow(.64f, .44f, .05f), kWood(.38f, .26f, .15f), kPipe(.17f, .18f, .20f);

void tripod(SimpleMeshData& m, float high, float wide) {
    for (int i = 0; i < 3; ++i) {
        const float a = TWO_PI * (float)i / 3;
        const Vec3 foot(wide * std::sin(a), 0, wide * std::cos(a));
        rod(m, foot, Vec3(0, high * .42f, 0), .014f, .016f, kSteel, 6);
    }
    rod(m, Vec3(0, high * .30f, 0), Vec3(0, high, 0), .020f, .015f, kSteel, 7);
}

// A big drum of a lamp on a stand, looking along +z and down, with its four flaps.
void filmLamp(NyPart& p, bool lit) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    tripod(m, 2.9f, .75f);
    const Vec3 f = normalize(Vec3(0, -.30f, 1)), u = normalize(Vec3(0, 1, .30f)), c(0, 3.0f, 0), r(1, 0, 0);
    rod(m, c - f * .22f, c + f * .20f, .20f, .27f, kBlack * 1.8f, 16);
    rod(m, c - f * .30f, c - f * .22f, .12f, .20f, kBlack * 1.8f, 12);
    rod(lit ? p.glow : p.of(NySkin::Plaster), c + f * .20f, c + f * .215f, .24f, .24f, lit ? Vec3(1.0f, .93f, .80f) : Vec3(.30f, .32f, .34f), 18);
    if (lit) p.lit = true;
    for (int i = 0; i < 4; ++i) {
        const Vec3 o = i == 0 ? u : i == 1 ? -u : i == 2 ? r : -r, s = i < 2 ? r : u;
        const Vec3 a = c + f * .21f + o * .27f, b = a + f * .20f + o * .16f;
        cloth(m, a - s * .2f, a + s * .2f, b + s * .27f, b - s * .27f, kBlack * 1.6f);
    }
    for (float x : { -.29f, .29f }) beam(m, Vec3(x, 2.72f, 0), Vec3(x, 3.0f, 0), .012f, kSteel);
    beam(m, Vec3(-.29f, 2.72f, 0), Vec3(.29f, 2.72f, 0), .012f, kSteel);
    box(p.of(NySkin::Plaster), Vec3(.35f, .07f, -.1f), Vec3(.16f, .07f, .10f), kOrange * .8f);          // a sandbag on its foot
}

void filmCamera(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    // On a dolly: a platform with four small wheels, a pillar, the camera at the eye.
    box(p.of(NySkin::Wood), Vec3(0, .20f, -.15f), Vec3(.42f, .03f, .75f), kWood);
    for (float x : { -.34f, .34f }) for (float z : { -.75f, .45f }) rod(m, Vec3(x - .03f, .09f, z), Vec3(x + .03f, .09f, z), .085f, .085f, kBlack, 12);
    rod(m, Vec3(0, .22f, .1f), Vec3(0, 1.28f, .1f), .08f, .06f, kSteel, 12);
    const Vec3 c(0, 1.48f, .1f);
    box(m, c, Vec3(.11f, .13f, .24f), kBlack * 1.6f);
    for (float z : { -.10f, .16f }) rod(m, c + Vec3(-.045f, .25f, z), c + Vec3(.045f, .25f, z), .13f, .13f, kBlack * 1.8f, 16);
    rod(m, c + Vec3(0, .02f, .24f), c + Vec3(0, .02f, .42f), .055f, .062f, kBlack * 1.5f, 14);
    block(m, c + Vec3(0, .02f, .50f), Vec3(.11f, 0, 0), Vec3(0, .09f, 0), Vec3(0, 0, .07f), kBlack * 1.4f);
    beam(m, c + Vec3(.10f, .02f, -.20f), c + Vec3(.16f, .10f, -.42f), .02f, kBlack * 2.0f);
}

// Turns about its origin: the pin on top of CraneBase, 2 m up. A camera hangs at 7 m.
void craneArm(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    for (float x : { -.12f, .12f }) for (float y : { -.10f, .10f }) beam(m, Vec3(x, y, -2.4f), Vec3(x * .5f, y * .6f, 7.0f), .016f, kSteel * 1.4f);
    for (int i = 0; i < 18; ++i) {
        const float z = -2.2f + .5f * (float)i, k = 1.0f - .5f * (z + 2.4f) / 9.4f, s = i % 2 ? 1.0f : -1.0f;
        beam(m, Vec3(-.12f * k, .10f * k * s, z), Vec3(.12f * k, .10f * k * s, z + .5f), .008f, kSteel * 1.3f);
        beam(m, Vec3(.12f * k * s, -.10f * k, z), Vec3(.12f * k * s, .10f * k, z + .5f), .008f, kSteel * 1.3f);
    }
    for (int i = 0; i < 4; ++i) box(m, Vec3(0, -.05f, -2.5f - .12f * (float)i), Vec3(.24f, .20f, .05f), kBlack * 2.0f);
    rod(m, Vec3(0, -.05f, 7.0f), Vec3(0, -.42f, 7.0f), .03f, .03f, kBlack * 2.0f, 8);
    box(m, Vec3(0, -.55f, 7.05f), Vec3(.10f, .12f, .20f), kBlack * 1.6f);
    rod(m, Vec3(0, -.55f, 7.25f), Vec3(0, -.55f, 7.45f), .055f, .065f, kBlack * 1.4f, 12);
}
void craneBase(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    box(m, Vec3(0, .32f, 0), Vec3(.55f, .07f, .75f), kSteel);
    for (float x : { -.62f, .62f }) for (float z : { -.6f, .6f }) rod(m, Vec3(x - .09f, .26f, z), Vec3(x + .09f, .26f, z), .26f, .26f, kBlack, 16);
    rod(m, Vec3(0, .38f, 0), Vec3(0, 1.95f, 0), .13f, .09f, kSteel, 14);
    for (float x : { -.17f, .17f }) box(m, Vec3(x, 1.98f, 0), Vec3(.02f, .14f, .07f), kSteel * 1.3f);
}

void track(NyPart& p) {
    for (float x : { -.31f, .31f }) rod(p.of(NySkin::Brushed), Vec3(x, .055f, -3), Vec3(x, .055f, 3), .022f, .022f, kSteel * 1.5f, 7);
    for (int i = 0; i < 7; ++i) box(p.of(NySkin::Wood), Vec3(0, .02f, -2.85f + .95f * (float)i), Vec3(.42f, .02f, .06f), kWood);
}

void foldChair(NyPart& p) {
    SimpleMeshData& w = p.of(NySkin::Wood);
    for (float x : { -.27f, .27f }) {
        beam(w, Vec3(x, 0, -.20f), Vec3(x, .62f, .20f), .013f, kWood);
        beam(w, Vec3(x, 0, .20f), Vec3(x, .62f, -.20f), .013f, kWood);
        beam(w, Vec3(x, .60f, -.22f), Vec3(x, .98f, -.24f), .013f, kWood);
        beam(w, Vec3(x, .62f, -.24f), Vec3(x, .62f, .24f), .018f, kWood);
    }
    cloth(p.of(NySkin::Moulded), Vec3(-.27f, .46f, -.18f), Vec3(.27f, .46f, -.18f), Vec3(.27f, .47f, .20f), Vec3(-.27f, .47f, .20f), kBlack * 1.5f);
    cloth(p.of(NySkin::Moulded), Vec3(-.27f, .78f, -.235f), Vec3(.27f, .78f, -.235f), Vec3(.27f, .97f, -.24f), Vec3(-.27f, .97f, -.24f), kBlack * 1.5f);
}

// ---- the street's insides ----------------------------------------------------------
// A trench broken open. It cannot be cut into the road, so its rim of slabs stands up
// and hides that it is a dark floor two fingers over the asphalt.
void pit(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Pavement);
    uint32_t rng = 88;
    std::vector<Vec3> in;
    for (int i = 0; i < 13; ++i) { const float a = TWO_PI * (float)i / 13, r = pick(rng, .86f, 1.12f); in.push_back(Vec3(1.55f * r * std::sin(a), 0, 1.15f * r * std::cos(a))); }
    prism(m, in, .0f, .02f, Vec3(.035f, .035f, .04f));
    for (int i = 0; i < 13; ++i) {
        const Vec3 a = in[(size_t)i], b = in[(size_t)((i + 1) % 13)], c = (a + b) * .5f, out = normalize(c);
        const Vec3 up = normalize(kUp + out * pick(rng, -1.1f, -.45f)), side = normalize(cross(up, out)), f = cross(side, up);
        block(m, c + out * .22f + kUp * pick(rng, .10f, .20f), side * (length(b - a) * .52f), up * .05f, f * pick(rng, .22f, .40f), Vec3(.24f, .24f, .25f) * pick(rng, .8f, 1.2f));
    }
}
void heap(NyPart& p) {
    nymesh::heap(p.of(NySkin::Stone), Vec3(), Vec3(1.3f, .8f, 1.0f), 12, Vec3(.26f, .20f, .14f));
    uint32_t rng = 3;
    for (int i = 0; i < 9; ++i) crag(p.of(NySkin::Stone), Vec3(pick(rng, -1.6f, 1.6f), 0, pick(rng, -1.3f, 1.3f)), Vec3(.18f, .16f, .15f), 40u + (uint32_t)i, Vec3(.22f, .21f, .20f), 6);
}

// The wheel is the origin's: it turns about y at .95 m.
void valve(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    lathe(m, Vec3(), { { .20f, 0 }, { .20f, .05f }, { .08f, .08f }, { .07f, .60f }, { .12f, .64f }, { .12f, .76f }, { .03f, .80f }, { .025f, .97f }, { 0, .98f } }, Vec3(.10f, .24f, .40f), 12);
    for (int i = 0; i < 16; ++i) {
        const float a = TWO_PI * (float)i / 16, b = TWO_PI * (float)(i + 1) / 16;
        rod(m, Vec3(.24f * std::sin(a), .95f, .24f * std::cos(a)), Vec3(.24f * std::sin(b), .95f, .24f * std::cos(b)), .018f, .018f, kGay[0], 6);
    }
    for (int i = 0; i < 4; ++i) { const float a = TWO_PI * (float)i / 4; beam(m, Vec3(0, .95f, 0), Vec3(.24f * std::sin(a), .95f, .24f * std::cos(a)), .012f, kGay[0]); }
}

// Orange and white, taller than a lorry: the street's own chimney.
void steamStack(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    lathe(m, Vec3(), { { .62f, 0 }, { .62f, .10f }, { .34f, .30f } }, kBlack * 1.6f, 16);
    for (int i = 0; i < 6; ++i) lathe(m, Vec3(), { { .33f - .015f * (float)i, .30f + .45f * (float)i }, { .315f - .015f * (float)i, .75f + .45f * (float)i } }, i % 2 ? kWhite : kOrange, 16);
    lathe(m, Vec3(), { { .24f, 3.0f }, { .20f, 3.0f }, { .20f, 2.6f } }, kOrange * .7f, 16);
}

void blowhole(NyPart& p) {
    // The cover has gone: the ring it lay in, and the lid itself leaning against the kerb side.
    lathe(p.of(NySkin::Metal), Vec3(), { { .52f, 0 }, { .50f, .035f }, { .36f, .035f }, { .34f, .012f }, { 0, .012f } }, kPipe * .6f, 20);
    const Vec3 u = normalize(Vec3(.0f, .95f, .30f)), f = normalize(Vec3(0, -.30f, .95f));
    rod(p.of(NySkin::Metal), Vec3(1.1f, .36f, .4f) - f * .03f, Vec3(1.1f, .36f, .4f) + f * .03f, .36f, .36f, kPipe * 1.3f, 20);
    for (int i = -2; i <= 2; ++i) block(p.of(NySkin::Metal), Vec3(1.1f, .36f, .4f) + f * .034f + u * (.12f * (float)i), Vec3(.28f - .05f * (float)std::abs(i), 0, 0), u * .02f, f * .006f, kPipe * 1.8f);
}

// A pump, or a generator with a mast of lamps: a box on two wheels with a tow bar.
void trolley(NyPart& p, const Vec3& col, bool mast) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    box(m, Vec3(0, .85f, 0), Vec3(.62f, .42f, 1.05f), col);
    box(m, Vec3(0, 1.30f, 0), Vec3(.64f, .03f, 1.07f), col * .7f);
    for (float x : { -.72f, .72f }) { rod(m, Vec3(x - .09f, .32f, 0), Vec3(x + .09f, .32f, 0), .32f, .32f, kBlack, 16); rod(m, Vec3(x - .095f, .32f, 0), Vec3(x + .095f, .32f, 0), .16f, .16f, kSteel * 1.5f, 10); }
    beam(m, Vec3(0, .45f, 1.05f), Vec3(0, .42f, 1.95f), .035f, kSteel);
    beam(m, Vec3(0, .42f, 1.85f), Vec3(0, 0, 1.85f), .025f, kSteel);
    for (float s : { -1.0f, 1.0f }) for (int i = 0; i < 6; ++i) block(m, Vec3(s * .625f, .66f + .08f * (float)i, -.35f), Vec3(.006f, 0, 0), Vec3(0, .02f, 0), Vec3(0, 0, .45f), kBlack);
    if (!mast) {
        for (float s : { -1.0f, 1.0f }) rod(m, Vec3(s * .3f, .75f, -1.05f), Vec3(s * .3f, .75f, -1.25f), .10f, .10f, kPipe * 1.6f, 12);
        rod(m, Vec3(.35f, 1.33f, .6f), Vec3(.35f, 1.75f, .6f), .04f, .04f, kSteel, 8);
        return;
    }
    rod(m, Vec3(0, 1.3f, -.4f), Vec3(0, 5.2f, -.4f), .055f, .035f, kSteel, 9);
    beam(m, Vec3(-.8f, 5.2f, -.4f), Vec3(.8f, 5.2f, -.4f), .025f, kSteel);
    for (int i = 0; i < 4; ++i) {
        const Vec3 c(-.66f + .44f * (float)i, 5.05f, -.36f);
        block(m, c, Vec3(.17f, 0, 0), normalize(Vec3(0, 1, .35f)) * .13f, normalize(Vec3(0, -.35f, 1)) * .06f, kBlack * 2.0f);
        block(p.glow, c + normalize(Vec3(0, -.35f, 1)) * .065f, Vec3(.15f, 0, 0), normalize(Vec3(0, 1, .35f)) * .11f, normalize(Vec3(0, -.35f, 1)) * .006f, Vec3(1.0f, .94f, .82f));
    }
}

void chest(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    box(m, Vec3(0, .19f, 0), Vec3(.36f, .19f, .20f), kGay[0]);
    box(m, Vec3(0, .43f, -.19f), Vec3(.36f, .19f, .012f), kGay[0] * .8f);
    for (int i = 0; i < 4; ++i) beam(m, Vec3(-.26f + .17f * (float)i, .385f, -.12f), Vec3(-.22f + .17f * (float)i, .40f, .14f), .014f, kSteel * 1.5f);
}

// A grey street cabinet with a switch in it; its door turns about its left edge.
void relayBox(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    const Vec3 grey(.22f, .27f, .24f);
    box(m, Vec3(0, .78f, -.05f), Vec3(.42f, .78f, .20f), grey);
    box(m, Vec3(0, 1.58f, -.02f), Vec3(.46f, .03f, .27f), grey * .8f);
    box(m, Vec3(0, .85f, .152f), Vec3(.36f, .62f, .004f), kBlack * 1.4f);
    for (int i = 0; i < 6; ++i) rod(p.of(NySkin::Plaster), Vec3(-.25f + .10f * (float)i, 1.05f, .15f), Vec3(-.25f + .10f * (float)i, 1.33f, .16f), .024f, .024f, kGay[1] * .8f, 7);
    box(p.of(NySkin::Moulded), Vec3(.02f, .72f, .165f), Vec3(.13f, .16f, .012f), kWhite);
    beam(m, Vec3(.02f, .72f, .18f), Vec3(.02f, .60f, .27f), .018f, kGay[0]);
}
void relayDoor(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    const Vec3 grey(.22f, .27f, .24f);
    box(m, Vec3(.38f, .83f, 0), Vec3(.38f, .68f, .014f), grey);
    for (int i = 0; i < 5; ++i) box(m, Vec3(.38f, .42f + .06f * (float)i, .018f), Vec3(.24f, .012f, .006f), kBlack);
    tri(p.of(NySkin::Plaster), Vec3(0, 0, 1), Vec3(.26f, 1.10f, .016f), Vec3(.50f, 1.10f, .016f), Vec3(.38f, 1.32f, .016f), kGay[1]);
    box(m, Vec3(.70f, .85f, .03f), Vec3(.015f, .07f, .02f), kSteel * 1.8f);
}

void hoseCoil(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    for (int k = 0; k < 3; ++k) for (int i = 0; i < 16; ++i) {
        const float a = TWO_PI * (float)i / 16, b = TWO_PI * (float)(i + 1) / 16, r = .48f - .10f * (float)k;
        rod(m, Vec3(r * std::sin(a), .05f, r * std::cos(a)), Vec3(r * std::sin(b), .05f, r * std::cos(b)), .045f, .045f, Vec3(.50f, .42f, .26f), 7);
    }
}

void jet(NyPart& p) {
    // Three strands wound round one another: water under pressure is not a stick.
    SimpleMeshData& m = p.of(NySkin::Plaster);
    for (int s = 0; s < 3; ++s) for (int i = 0; i < 8; ++i) {
        const float t0 = (float)i / 8, t1 = (float)(i + 1) / 8, a0 = TWO_PI * ((float)s / 3 + .8f * t0), a1 = TWO_PI * ((float)s / 3 + .8f * t1);
        const float r0 = .20f, r1 = .20f;                  // as wide at the end as at the start: pieces follow each other
        rod(m, Vec3(r0 * std::sin(a0), r0 * std::cos(a0), t0), Vec3(r1 * std::sin(a1), r1 * std::cos(a1), t1), .28f, .28f, s ? Vec3(.52f, .62f, .68f) : Vec3(.64f, .70f, .74f), 6);
    }
    // Lit as one round body, not as a bundle of facets: water has no edges.
    for (SimpleVertex& v : m.verts) v.nrm = normalizeSafe(Vec3(v.pos.x, v.pos.y, 0) + v.nrm * .15f, kUp);
}
void splash(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    uint32_t rng = 14;
    for (int i = 0; i < 26; ++i) {
        const float a = TWO_PI * (float)i / 26, r = pick(rng, .55f, 1.0f), h = pick(rng, .08f, .34f);
        const Vec3 d(std::sin(a), 0, std::cos(a)), t(d.z, 0, -d.x);
        cloth(m, d * (r * .8f) - t * .07f, d * (r * .8f) + t * .07f, d * r + kUp * h + t * .02f, d * r + kUp * h - t * .02f, Vec3(.60f, .68f, .72f));
    }
}

// A tongue that twists up; two of them turn against each other.
void flame(NyPart& p, uint32_t seed) {
    p.lit = true;
    const Vec3 col[3] = { { 1.0f, .24f, .03f }, { 1.0f, .50f, .06f }, { 1.0f, .82f, .30f } };
    for (int k = 0; k < 3; ++k) for (int i = 0; i < 5; ++i) {
        const float a = TWO_PI * ((float)i + pick(seed, -.2f, .2f)) / 5, r = .42f - .12f * (float)k, h = (1.25f - .28f * (float)k) * pick(seed, .7f, 1.1f);
        const Vec3 foot(r * .7f * std::sin(a), 0, r * .7f * std::cos(a)), tip(r * .5f * std::sin(a + .9f), h, r * .5f * std::cos(a + .9f));
        const Vec3 mid = lerp(foot, tip, .42f) * 1.18f;
        rod(p.glow, foot, mid, .10f, .15f - .03f * (float)k, col[k] * .8f, 5);
        rod(p.glow, mid, tip, .15f - .03f * (float)k, .0f, col[k] * .8f, 5);
    }
}
void smoke(NyPart& p, uint32_t seed, const Vec3& col) {
    for (int i = 0; i < 7; ++i) {
        const float a = TWO_PI * (float)i / 7;
        ball(p.of(NySkin::Plaster), i ? Vec3(.34f * std::sin(a), pick(seed, -.22f, .22f), .34f * std::cos(a)) : Vec3(0, .08f, 0), Vec3(1, .9f, 1) * (i ? pick(seed, .20f, .32f) : .42f), col * pick(seed, .85f, 1.15f), 5, 8);
    }
    for (SimpleMeshData& m : p.skin) for (SimpleVertex& v : m.verts) v.nrm = normalizeSafe(v.pos + v.nrm * .25f, kUp);
}

// ---- the lift ------------------------------------------------------------------------
void craneTruck(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    box(m, Vec3(0, 1.05f, -.4f), Vec3(1.22f, .28f, 4.9f), kYellow);
    box(m, Vec3(0, 1.55f, 4.55f), Vec3(1.20f, .95f, .85f), kYellow);
    box(m, Vec3(0, 2.05f, 5.41f), Vec3(1.02f, .36f, .012f), Vec3(.05f, .07f, .09f));
    for (float s : { -1.0f, 1.0f }) {
        box(m, Vec3(s * 1.205f, 2.05f, 4.6f), Vec3(.012f, .34f, .55f), Vec3(.05f, .07f, .09f));
        ball(p.glow, Vec3(s * .85f, 1.0f, 5.41f), Vec3(.13f, .10f, .04f), Vec3(1.0f, .95f, .85f), 4, 8);
        for (float z : { 4.2f, 2.6f, -2.8f, -4.2f }) { rod(m, Vec3(s * .80f, .55f, z), Vec3(s * 1.22f, .55f, z), .55f, .55f, kBlack, 18); rod(m, Vec3(s * .81f, .55f, z), Vec3(s * 1.235f, .55f, z), .26f, .26f, kSteel * 1.6f, 12); }
        // Legs run out and stand on timbers.
        for (float z : { 1.2f, -5.0f }) {
            box(m, Vec3(s * 1.65f, .85f, z), Vec3(.95f, .11f, .12f), kYellow * .85f);
            rod(m, Vec3(s * 2.5f, .16f, z), Vec3(s * 2.5f, .85f, z), .07f, .09f, kSteel * 1.5f, 10);
            box(p.of(NySkin::Wood), Vec3(s * 2.5f, .08f, z), Vec3(.32f, .08f, .32f), kWood);
        }
    }
    lathe(m, Vec3(0, 1.33f, -1.6f), { { 1.05f, 0 }, { 1.05f, .18f }, { 0, .181f } }, kBlack * 1.6f, 24);
}
// Turns about y on the truck at (0, 1.52, -1.6); the boom's pin is at (0, 1.0, -.6) of it.
void craneTurret(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    box(m, Vec3(0, .10f, -.4f), Vec3(1.05f, .10f, 1.9f), kYellow);
    box(m, Vec3(0, .65f, -1.95f), Vec3(1.10f, .50f, .45f), kBlack * 2.0f);
    box(m, Vec3(-.80f, .85f, .65f), Vec3(.36f, .75f, .62f), kYellow);
    box(m, Vec3(-.80f, 1.10f, 1.275f), Vec3(.30f, .42f, .01f), Vec3(.05f, .07f, .09f));
    box(m, Vec3(-1.165f, 1.10f, .65f), Vec3(.01f, .40f, .48f), Vec3(.05f, .07f, .09f));
    for (float x : { -.34f, .34f }) block(m, Vec3(x, .62f, -.6f), Vec3(.05f, 0, 0), Vec3(0, .55f, 0), Vec3(0, 0, .30f), kYellow * .85f);
    rod(m, Vec3(-.45f, .45f, -1.25f), Vec3(.45f, .45f, -1.25f), .26f, .26f, kSteel, 14);
}
void craneBoom(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    // Four boxes, one out of the other.
    const float z[5] = { -.5f, 8.0f, 14.5f, 20.5f, 26.0f };
    for (int i = 0; i < 4; ++i) {
        const float w = .27f - .045f * (float)i, h = .36f - .06f * (float)i, mid = .5f * (z[i] - (i ? .4f : 0) + z[i + 1]);
        block(m, Vec3(0, 0, mid), Vec3(w, 0, 0), Vec3(0, h, 0), Vec3(0, 0, z[i + 1] - mid), i % 2 ? kYellow * .9f : kYellow);
    }
    for (float x : { -.12f, .12f }) block(m, Vec3(x, -.05f, 26.2f), Vec3(.02f, 0, 0), Vec3(0, .32f, 0), Vec3(0, 0, .35f), kYellow * .8f);
    rod(m, Vec3(-.10f, 0, 26.4f), Vec3(.10f, 0, 26.4f), .20f, .20f, kSteel, 14);
    beam(m, Vec3(0, .44f, .5f), Vec3(0, .24f, 26.2f), .018f, kBlack);
}
void craneHook(NyPart& p) {
    // Hangs from its origin.
    SimpleMeshData& m = p.of(NySkin::Metal);
    box(m, Vec3(0, -.32f, 0), Vec3(.14f, .30f, .20f), kYellow);
    for (int i = 0; i < 7; ++i) {
        const float a = -.2f * PI + 1.35f * PI * (float)i / 7, b = -.2f * PI + 1.35f * PI * (float)(i + 1) / 7;
        rod(m, Vec3(0, -.85f - .13f * std::sin(a) , .13f * std::cos(a)), Vec3(0, -.85f - .13f * std::sin(b), .13f * std::cos(b)), .035f, .03f, kSteel, 7);
    }
    beam(m, Vec3(0, -.62f, 0), Vec3(0, -.78f, .10f), .035f, kSteel);
}
// The city's own hat: cedar staves, iron hoops, a cone. It hangs from chains: origin at the hook.
void waterTank(NyPart& p) {
    const Vec3 c(0, -5.2f, 0), cedar(.34f, .22f, .13f);
    const int n = 22;
    for (int i = 0; i < n; ++i) {
        const float a = TWO_PI * (float)i / n, b = TWO_PI * (float)(i + 1) / n;
        const Vec3 u(1.5f * std::sin(a), 0, 1.5f * std::cos(a)), v(1.5f * std::sin(b), 0, 1.5f * std::cos(b));
        facing(p.of(NySkin::Wood), u + v, c + u, c + v, c + v + kUp * 2.9f, c + u + kUp * 2.9f, cedar * (.85f + .3f * (float)((i * 7) % 5) / 5));
        tri(p.of(NySkin::Wood), -kUp, c, c + u, c + v, cedar * .6f);
    }
    for (float y : { .2f, .8f, 1.5f, 2.2f, 2.75f }) lathe(p.of(NySkin::Enamel), c, { { 1.515f, y }, { 1.53f, y + .02f }, { 1.515f, y + .05f } }, kBlack * 2.0f, n);
    lathe(p.of(NySkin::Metal), c, { { 1.72f, 2.88f }, { 1.70f, 2.96f }, { .10f, 4.0f }, { 0, 4.02f } }, Vec3(.13f, .12f, .11f), n);
    for (int i = 0; i < 4; ++i) { const float a = TWO_PI * ((float)i + .5f) / 4; beam(p.of(NySkin::Brushed), c + Vec3(1.6f * std::sin(a), 2.8f, 1.6f * std::cos(a)), Vec3(0, -.05f, 0), .015f, kSteel); }
}
}

void buildWorks(std::vector<NyModel>& all) {
    filmLamp(slot(all, EventThing::FilmLamp, 150), false);
    filmLamp(slot(all, EventThing::FilmLampLit, 260), true);
    {
        NyPart& p = slot(all, EventThing::Reflector, 110);
        tripod(p.of(NySkin::Metal), 1.3f, .5f);
        const Vec3 f = normalize(Vec3(0, .35f, 1)), u = normalize(Vec3(0, 1, -.35f));
        block(p.of(NySkin::Moulded), Vec3(0, 1.55f, 0), Vec3(.75f, 0, 0), u * .75f, f * .015f, kWhite * 1.1f);
        for (float s : { -1.0f, 1.0f }) block(p.of(NySkin::Brushed), Vec3(s * .77f, 1.55f, 0), Vec3(.02f, 0, 0), u * .78f, f * .025f, kSteel);
    }
    filmCamera(slot(all, EventThing::FilmCamera, 110));
    craneBase(slot(all, EventThing::CraneBase, 170));
    craneArm(slot(all, EventThing::CraneArm, 200));
    track(slot(all, EventThing::Track, 90));
    foldChair(slot(all, EventThing::FoldChair, 70));
    {
        NyPart& p = slot(all, EventThing::BoomPole, 90);              // held at the origin, the microphone at the far end
        rod(p.of(NySkin::Enamel), Vec3(0, 0, -.6f), Vec3(0, 0, 2.6f), .014f, .010f, kBlack * 2.0f, 6);
        rod(p.of(NySkin::Moulded), Vec3(0, -.12f, 2.42f), Vec3(0, -.12f, 2.80f), .05f, .05f, kBlack * 3.0f, 9);
        beam(p.of(NySkin::Enamel), Vec3(0, 0, 2.6f), Vec3(0, -.12f, 2.6f), .008f, kBlack);
    }
    pit(slot(all, EventThing::Pit, 130));
    heap(slot(all, EventThing::SpoilHeap, 130));
    valve(slot(all, EventThing::Valve, 90));
    {
        NyPart& p = slot(all, EventThing::PipeLength, 110);
        rod(p.of(NySkin::Metal), Vec3(0, .27f, -1.8f), Vec3(0, .27f, 1.8f), .24f, .24f, kPipe, 16);
        rod(p.of(NySkin::Metal), Vec3(0, .27f, 1.62f), Vec3(0, .27f, 1.95f), .27f, .27f, kPipe * 1.1f, 16);
        rod(p.of(NySkin::Enamel), Vec3(0, .27f, 1.951f), Vec3(0, .27f, 1.956f), .21f, .21f, kBlack * .5f, 16);
        for (float z : { -1.1f, 1.1f }) box(p.of(NySkin::Wood), Vec3(0, .03f, z), Vec3(.45f, .03f, .07f), kWood);
    }
    steamStack(slot(all, EventThing::SteamStack, 220));
    blowhole(slot(all, EventThing::Blowhole, 90));
    trolley(slot(all, EventThing::Pump, 140), kGay[3], false);
    trolley(slot(all, EventThing::LightMast, 240), kYellow, true);
    chest(slot(all, EventThing::ToolChest, 60));
    relayBox(slot(all, EventThing::RelayBox, 100));
    relayDoor(slot(all, EventThing::RelayDoor, 80));
    {
        NyPart& p = slot(all, EventThing::Candle, 80);
        lathe(p.of(NySkin::Moulded), Vec3(), { { .06f, 0 }, { .07f, .015f }, { .022f, .02f }, { .020f, .15f }, { 0, .155f } }, kWhite, 8);
        lathe(p.glow, Vec3(), { { .006f, .155f }, { .016f, .175f }, { .010f, .205f }, { 0, .23f } }, Vec3(1.0f, .66f, .22f), 6);
        p.lit = true;
    }
    rod(slot(all, EventThing::Hose, 130).of(NySkin::Plaster), Vec3(), Vec3(0, 0, 1), .5f, .5f, Vec3(.50f, .42f, .26f), 7);
    hoseCoil(slot(all, EventThing::HoseCoil, 80));
    jet(slot(all, EventThing::Jet, 260));
    splash(slot(all, EventThing::SplashRing, 130));
    flame(slot(all, EventThing::FlameA, 400), 3);
    flame(slot(all, EventThing::FlameB, 400), 21);
    smoke(slot(all, EventThing::SmokeA, 900), 5, Vec3(.075f, .072f, .072f));
    smoke(slot(all, EventThing::SmokeB, 900), 8, Vec3(.17f, .17f, .175f));
    craneTruck(slot(all, EventThing::CraneTruck, 260));
    craneTurret(slot(all, EventThing::CraneTurret, 260));
    craneBoom(slot(all, EventThing::CraneBoom, 500));
    craneHook(slot(all, EventThing::CraneHook, 260));
    waterTank(slot(all, EventThing::WaterTank, 400));
    {
        NyPart& p = slot(all, EventThing::LandingMark, 160);           // a cross of tape, a finger over the road
        for (float s : { -1.0f, 1.0f }) block(p.of(NySkin::Plaster), Vec3(0, .02f, 0), Vec3(1.2f, 0, s * 1.2f), Vec3(0, .008f + .002f * s, 0), Vec3(-s * .07f, 0, .07f), kOrange);
        lathe(p.of(NySkin::Moulded), Vec3(), { { 1.9f, .012f }, { 1.78f, .016f } }, kWhite, 28);
    }
}
}
} // namespace pm
