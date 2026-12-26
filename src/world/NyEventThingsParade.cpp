// The parade: four floats on one kind of undercarriage, four balloons the size of a
// bus, and the band's instruments.
#include "NyEventThings.h"
#include "NyHarbourKit.h"

namespace pm {
using namespace nykit;
namespace nyevent {
namespace {
const Vec3 kBrass(.62f, .44f, .12f), kWhite(.68f, .68f, .65f), kBlack(.05f, .05f, .055f), kSteel(.30f, .31f, .33f), kWood(.36f, .24f, .13f);
constexpr float kDeck = 1.05f;             // the floor of a float

// Skirted down to a hand's breadth over the road, a fringe of petals, lights along the
// edge, and wheels just showing. 2.7 m wide and 8 long.
void undercarriage(NyPart& p, const Vec3& skirt, const Vec3& trim) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    block(m, Vec3(0, .60f, 0), Vec3(1.30f, 0, 0), Vec3(0, .43f, 0), Vec3(0, 0, 3.95f), skirt);
    box(p.of(NySkin::Planks), Vec3(0, kDeck, 0), Vec3(1.36f, .04f, 4.02f), kWood);
    // Swags: half discs hung from the edge, all the way round.
    auto swag = [&](const Vec3& a, const Vec3& b, const Vec3& out) {
        const int n = 6;
        const Vec3 c = (a + b) * .5f;
        for (int i = 0; i < n; ++i) {
            const float s = PI * (float)i / n, e = PI * (float)(i + 1) / n;
            tri(m, out, c, c - (b - a) * (.5f * std::cos(s)) - kUp * (.42f * std::sin(s)), c - (b - a) * (.5f * std::cos(e)) - kUp * (.42f * std::sin(e)), trim);
        }
        ball(p.glow, a + out * .03f + kUp * .02f, Vec3(.05f, .05f, .05f), Vec3(1.0f, .82f, .50f), 3, 6);
    };
    for (float s : { -1.0f, 1.0f }) {
        for (int i = 0; i < 8; ++i) swag(Vec3(s * 1.315f, 1.0f, -3.9f + .975f * (float)i), Vec3(s * 1.315f, 1.0f, -3.9f + .975f * (float)(i + 1)), Vec3(s, 0, 0));
        for (int i = 0; i < 3; ++i) swag(Vec3(-1.25f + .833f * (float)i, 1.0f, s * 3.965f), Vec3(-1.25f + .833f * (float)(i + 1), 1.0f, s * 3.965f), Vec3(0, 0, s));
        for (float z : { -2.5f, 2.6f }) rod(p.of(NySkin::Enamel), Vec3(s * .95f, .30f, z), Vec3(s * 1.18f, .30f, z), .30f, .30f, kBlack, 14);
    }
}

void flower(SimpleMeshData& m, const Vec3& foot, float high, float r, const Vec3& petal, uint32_t& rng) {
    const Vec3 top = foot + Vec3(pick(rng, -.2f, .2f), high, pick(rng, -.2f, .2f));
    rod(m, foot, top, .05f, .035f, Vec3(.10f, .34f, .10f), 6);
    const Vec3 leaf = lerp(foot, top, .45f);
    for (float s : { -1.0f, 1.0f }) cloth(m, leaf, leaf + Vec3(s * .28f, .12f, .12f), leaf + Vec3(s * .55f, .25f, 0), leaf + Vec3(s * .28f, .12f, -.12f), Vec3(.12f, .38f, .11f));
    const Vec3 out = normalize(Vec3(pick(rng, -.5f, .5f), .8f, pick(rng, -.5f, .5f)));
    const Vec3 x = normalize(cross(out, Vec3(0, 0, 1))), y = cross(x, out);
    const int n = 9;
    for (int i = 0; i < n; ++i) {
        const float a = TWO_PI * (float)i / n, w = .32f;
        const Vec3 d = x * std::cos(a) + y * std::sin(a), l = x * std::cos(a - w) + y * std::sin(a - w), q = x * std::cos(a + w) + y * std::sin(a + w);
        cloth(m, top, top + l * (r * .65f) + out * (r * .16f), top + d * r + out * (r * .05f), top + q * (r * .65f) + out * (r * .16f), petal);
    }
    ball(m, top + out * .05f, Vec3(r * .24f, r * .24f, r * .24f), kGay[1], 5, 8);
}

// A lighthouse on rocks with a rowing boat before it; its lamp burns by day.
void floatLight(NyPart& p) {
    undercarriage(p, Vec3(.06f, .22f, .36f), kWhite);
    SimpleMeshData& m = p.of(NySkin::Plaster);
    uint32_t rng = 71;
    for (int i = 0; i < 7; ++i) crag(p.of(NySkin::Stone), Vec3(pick(rng, -.8f, .8f), kDeck + .04f, pick(rng, -3.3f, -.6f)), Vec3(.5f, pick(rng, .4f, .9f), .55f), 90u + (uint32_t)i, Vec3(.24f, .24f, .25f), 8);
    const Vec3 c(0, kDeck + .5f, -1.9f);
    for (int i = 0; i < 5; ++i) {
        const float r0 = .74f - .07f * (float)i, r1 = r0 - .07f;
        lathe(m, c, { { r0, .52f * (float)i }, { r1, .52f * (float)(i + 1) } }, i % 2 ? kGay[0] : kWhite, 16);
    }
    lathe(p.of(NySkin::Enamel), c, { { .39f, 2.60f }, { .62f, 2.62f }, { .62f, 2.68f }, { .30f, 2.70f } }, kBlack, 16);
    lathe(p.glow, c, { { .27f, 2.70f }, { .27f, 3.14f } }, Vec3(1.0f, .86f, .50f), 12);
    lathe(m, c, { { .40f, 3.14f }, { .24f, 3.40f }, { 0, 3.62f } }, kGay[0], 16);
    // The boat, riding on two waves.
    for (int i = 0; i < 5; ++i) rod(m, Vec3(-1.2f, kDeck + .10f, .2f + .75f * (float)i), Vec3(1.2f, kDeck + .10f, .2f + .75f * (float)i), .26f, .26f, i % 2 ? Vec3(.10f, .34f, .46f) : Vec3(.16f, .42f, .52f), 10);
    const Vec3 b(0, kDeck + .42f, 1.9f);
    std::vector<Vec3> hull;
    for (int i = 0; i < 14; ++i) { const float a = TWO_PI * (float)i / 14; hull.push_back(b + Vec3(.56f * std::sin(a), 0, 1.35f * std::cos(a) * (std::cos(a) > 0 ? 1.15f : .9f))); }
    std::vector<Vec3> keel;
    for (const Vec3& v : hull) keel.push_back(lerp(b, v, .62f));
    for (size_t i = 0; i < hull.size(); ++i) {
        const size_t k = (i + 1) % hull.size();
        const Vec3 mid = (hull[i] + hull[k]) * .5f - b;
        facing(m, mid - kUp * .3f, keel[i], keel[k], hull[k] + kUp * .5f, hull[i] + kUp * .5f, kGay[3]);
        facing(m, -mid, keel[i] + kUp * .04f, keel[k] + kUp * .04f, hull[k] * .97f + b * .03f + kUp * .5f, hull[i] * .97f + b * .03f + kUp * .5f, Vec3(.34f, .26f, .16f));
        tri(m, kUp, b + kUp * .04f, keel[i] + kUp * .04f, keel[k] + kUp * .04f, Vec3(.30f, .22f, .14f));
    }
    for (float z : { -.45f, .45f }) box(p.of(NySkin::Wood), b + Vec3(0, .32f, z), Vec3(.42f, .02f, .12f), kWood);
}

void floatGarden(NyPart& p) {
    undercarriage(p, Vec3(.14f, .36f, .12f), kGay[1]);
    SimpleMeshData& m = p.of(NySkin::Plaster);
    uint32_t rng = 1177;
    ball(p.of(NySkin::Grass), Vec3(0, kDeck, -.9f), Vec3(1.25f, .55f, 2.7f), Vec3(.55f, .75f, .40f), 6, 14);
    for (int i = 0; i < 15; ++i) {
        const float z = -3.2f + .36f * (float)i, x = (i % 3 - 1) * .8f;
        flower(m, Vec3(x, kDeck + .25f, z), pick(rng, .9f, 2.3f), pick(rng, .35f, .62f), kGay[(i * 5) % 7], rng);
    }
    // A bee the size of a dog on a wire, and a throne under an arch of leaves in front.
    const Vec3 bee(.25f, kDeck + 3.1f, .3f);
    rod(m, Vec3(.25f, kDeck + .5f, .1f), bee, .015f, .015f, kSteel, 5);
    for (int i = 0; i < 4; ++i) ball(m, bee + Vec3(0, 0, -.24f + .17f * (float)i), Vec3(.20f - .02f * (float)std::abs(i - 1), .20f, .13f), i % 2 ? kBlack : kGay[1], 5, 9);
    for (float s : { -1.0f, 1.0f }) cloth(m, bee + Vec3(s * .1f, .15f, 0), bee + Vec3(s * .5f, .42f, .16f), bee + Vec3(s * .72f, .40f, -.05f), bee + Vec3(s * .4f, .25f, -.20f), kWhite);
    box(p.of(NySkin::Planks), Vec3(0, kDeck + .24f, 2.7f), Vec3(.42f, .22f, .30f), kWood);
    box(p.of(NySkin::Planks), Vec3(0, kDeck + .95f, 2.42f), Vec3(.42f, .55f, .04f), kWood);
    for (int i = 0; i < 12; ++i) {
        const float a = PI * (float)i / 11;
        ball(m, Vec3(1.05f * std::cos(a), kDeck + .2f + 1.85f * std::sin(a), 2.35f), Vec3(.20f, .20f, .20f), i % 3 ? Vec3(.12f, .36f, .12f) : kGay[(i * 2) % 7], 4, 8);
    }
}

// A town clock with cog wheels, stopped for ever at a quarter to noon: lunch time.
void floatClock(NyPart& p) {
    undercarriage(p, Vec3(.34f, .10f, .28f), kBrass);
    SimpleMeshData& m = p.of(NySkin::Plaster);
    const Vec3 c(0, kDeck, -1.4f);
    box(m, c + kUp * 1.35f, Vec3(.72f, 1.35f, .72f), Vec3(.20f, .28f, .36f));
    for (float s : { -1.0f, 1.0f }) box(m, c + Vec3(s * .72f, 1.35f, .0f), Vec3(.07f, 1.37f, .80f), kWhite);
    lathe(m, c + kUp * 2.70f, { { 1.05f, 0 }, { 1.08f, .10f }, { .55f, .60f }, { .16f, 1.05f }, { .06f, 1.45f }, { 0, 1.5f } }, kGay[0], 4);
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 f = c + Vec3(0, 1.95f, s * .73f), out(0, 0, s);
        rod(m, f, f + out * .06f, .58f, .58f, kWhite, 24);
        for (int i = 0; i < 12; ++i) { const float a = TWO_PI * (float)i / 12; box(m, f + out * .065f + Vec3(.47f * std::sin(a), .47f * std::cos(a), 0), Vec3(.025f, .045f, .008f), kBlack); }
        beam(m, f + out * .075f, f + out * .075f + Vec3(s * .03f, .30f, 0), .02f, kBlack);
        beam(m, f + out * .085f, f + out * .085f + Vec3(-s * .43f, .01f, 0), .015f, kBlack);
    }
    // Cogs, meshing across the deck.
    const struct { float x, z, r; int teeth; Vec3 col; } cogs[4] = { { -.45f, .55f, .80f, 14, kBrass }, { .52f, 1.62f, .62f, 11, kGay[2] }, { -.42f, 2.62f, .74f, 13, kGay[4] }, { .70f, 3.25f, .42f, 8, kGay[3] } };
    for (const auto& g : cogs) {
        const Vec3 o(g.x, kDeck + .15f + g.r, g.z);
        rod(m, o - Vec3(.07f, 0, 0), o + Vec3(.07f, 0, 0), g.r * .86f, g.r * .86f, g.col, g.teeth * 2);
        rod(m, o - Vec3(.13f, 0, 0), o + Vec3(.13f, 0, 0), g.r * .22f, g.r * .22f, kSteel, 10);
        for (int i = 0; i < g.teeth; ++i) {
            const float a = TWO_PI * ((float)i + .5f) / (float)g.teeth;
            const Vec3 d(0, std::cos(a), std::sin(a)), t(0, -std::sin(a), std::cos(a));
            block(m, o + d * (g.r * .92f), Vec3(.065f, 0, 0), d * (g.r * .10f), t * (g.r * PI * .45f / (float)g.teeth), g.col);
        }
    }
}

// A kettle that could boil a pond, and cups to go with it.
void floatKettle(NyPart& p) {
    undercarriage(p, Vec3(.56f, .30f, .10f), kGay[2]);
    SimpleMeshData& m = p.of(NySkin::Plaster);
    const Vec3 c(0, kDeck + .04f, -1.5f), blue(.12f, .34f, .56f);
    lathe(m, c, { { .75f, 0 }, { 1.10f, .35f }, { 1.18f, .90f }, { .95f, 1.45f }, { .55f, 1.72f } }, blue, 22);
    lathe(m, c, { { .60f, 1.72f }, { .62f, 1.78f }, { .30f, 1.98f }, { .08f, 2.02f }, { .16f, 2.16f }, { .10f, 2.28f }, { 0, 2.30f } }, kWhite, 18);
    Vec3 last = c + Vec3(0, .55f, 1.0f);
    float r = .30f;
    for (int i = 1; i <= 5; ++i) {                                     // the spout
        const float t = (float)i / 5;
        const Vec3 q = c + Vec3(0, .55f + 1.05f * smoothstep01(t), 1.0f + .95f * t);
        rod(m, last, q, r, r - .035f, blue * 1.1f, 12);
        r -= .035f; last = q;
    }
    for (int i = 0; i < 8; ++i) {                                      // the handle over the top
        const float a = PI * (float)i / 8, b = PI * (float)(i + 1) / 8;
        rod(m, c + Vec3(0, 1.5f + 1.25f * std::sin(a), .85f * std::cos(a)), c + Vec3(0, 1.5f + 1.25f * std::sin(b), .85f * std::cos(b)), .07f, .07f, kBlack, 8);
    }
    for (int i = 0; i < 9; ++i) { const float a = TWO_PI * (float)i / 9; ball(m, c + Vec3(1.17f * std::sin(a), .85f, 1.17f * std::cos(a)), Vec3(.14f, .14f, .14f), kGay[(i % 3) * 2], 4, 8); }
    for (int i = 0; i < 4; ++i) {
        const Vec3 u((i % 2 ? .62f : -.62f), kDeck + .04f, 1.55f + .95f * (float)(i / 2) + .3f * (float)(i % 2));
        lathe(m, u, { { .42f, .02f }, { .46f, .06f }, { .20f, .05f } }, kWhite, 14);
        lathe(m, u, { { .16f, .06f }, { .30f, .22f }, { .34f, .48f }, { .30f, .48f }, { .26f, .40f }, { 0, .39f } }, kGay[(i * 2 + 1) % 8], 14);
        for (int k = 0; k < 4; ++k) { const float a = -.5f * PI + PI * (float)k / 4, b = a + PI / 4; rod(m, u + Vec3(.31f + .15f * std::cos(a), .28f + .13f * std::sin(a), 0), u + Vec3(.31f + .15f * std::cos(b), .28f + .13f * std::sin(b), 0), .03f, .03f, kGay[(i * 2 + 1) % 8], 6); }
    }
}

// ---- balloons ----------------------------------------------------------------------
// Skins of rings along z: (z, half width, half height, height of the middle).
struct Loop { float z, x, y, up; };
void skin(SimpleMeshData& m, const std::vector<Loop>& l, int sides, const Vec3& back, const Vec3& belly) {
    auto at = [&](size_t k, int i) {
        const float a = TWO_PI * (float)i / (float)sides;
        return Vec3(l[k].x * std::sin(a), l[k].up + l[k].y * std::cos(a), l[k].z);
    };
    for (size_t k = 0; k + 1 < l.size(); ++k)
        for (int i = 0; i < sides; ++i) {
            const Vec3 a = at(k, i), b = at(k, i + 1), c = at(k + 1, i + 1), d = at(k + 1, i);
            const Vec3 mid(0, .5f * (l[k].up + l[k + 1].up), .5f * (l[k].z + l[k + 1].z));
            const float up = (a.y + b.y + c.y + d.y) * .25f - mid.y;
            // Out of the ring, tipped by how it widens.
            Vec3 out = (a + b + c + d) * .25f - mid;
            const float ra = .5f * (l[k].x + l[k].y), rb = .5f * (l[k + 1].x + l[k + 1].y);
            out = normalizeSafe(out, kUp) + Vec3(0, 0, (ra - rb) * (l[k + 1].z > l[k].z ? 1.0f : -1.0f) / std::max(std::fabs(l[k + 1].z - l[k].z), .05f));
            const Vec3 col = up < -.25f * (l[k].y + l[k + 1].y) * .5f ? belly : back;
            if (l[k].x < .01f) tri(m, out, a, c, d, col);
            else if (l[k + 1].x < .01f) tri(m, out, a, b, c, col);
            else facing(m, out, a, b, c, d, col);
        }
}
// Seams and the rings ropes are tied to.
void tether(NyPart& p, const Vec3& at) {
    ball(p.of(NySkin::Brushed), at, Vec3(.10f, .06f, .10f), kSteel, 4, 8);
}

void whale(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    const Vec3 blue(.10f, .24f, .40f), pale(.60f, .62f, .60f);
    skin(m, { { 7.2f, 0, 0, 2.6f }, { 6.8f, 1.2f, 1.0f, 2.5f }, { 5.6f, 2.2f, 1.9f, 2.4f }, { 3.4f, 2.7f, 2.4f, 2.45f }, { .8f, 2.7f, 2.45f, 2.5f }, { -1.8f, 2.2f, 2.0f, 2.7f },
              { -4.0f, 1.35f, 1.3f, 3.2f }, { -5.6f, .70f, .70f, 3.9f }, { -6.8f, .35f, .35f, 4.7f }, { -7.0f, 0, 0, 4.8f } }, 20, blue, pale);
    for (float s : { -1.0f, 1.0f }) {
        // Flukes and flippers are fat, being blown up too.
        block(m, Vec3(s * 1.1f, 4.85f, -7.1f), Vec3(s * 1.15f, .25f, -.25f), Vec3(0, .16f, 0), Vec3(s * .25f, .05f, .65f), blue);
        block(m, Vec3(s * 3.1f, 1.2f, 2.2f), Vec3(s * 1.1f, -.55f, -.35f), Vec3(.1f, .16f, 0), Vec3(-s * .15f, 0, .55f), blue * .9f);
        ball(m, Vec3(s * 2.14f, 2.75f, 5.0f), Vec3(.16f, .26f, .26f), kWhite, 6, 10);
        ball(m, Vec3(s * 2.26f, 2.75f, 5.08f), Vec3(.10f, .15f, .15f), kBlack, 5, 8);
        for (int i = 0; i < 6; ++i) rod(m, Vec3(s * (.35f + .32f * (float)i), .62f - .03f * (float)i, 5.0f - .15f * (float)i), Vec3(s * (.35f + .32f * (float)i), .28f, 1.0f), .035f, .035f, Vec3(.42f, .46f, .48f), 5);
    }
    // The spout, and a small hat, because it is a holiday.
    for (int i = 0; i < 6; ++i) { const float a = TWO_PI * (float)i / 6; rod(m, Vec3(0, 4.8f, 2.8f), Vec3(.75f * std::sin(a), 6.2f, 2.8f + .75f * std::cos(a)), .10f, .26f, Vec3(.42f, .58f, .68f), 7); }
    lathe(m, Vec3(0, 4.45f, 4.55f), { { .95f, 0 }, { .95f, .08f }, { .52f, .10f }, { .50f, .95f }, { 0, .96f } }, kGay[0], 14);
    for (float z : { 4.5f, 0.0f, -4.0f }) for (float s : { -1.0f, 1.0f }) tether(p, Vec3(s * (z < -3 ? .6f : 1.5f), z < -3 ? 2.0f : .42f, z));
}

void pigeon(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    const Vec3 grey(.34f, .38f, .44f), pale(.50f, .53f, .56f), bar(.09f, .10f, .13f);
    skin(m, { { 4.6f, 0, 0, 2.9f }, { 4.2f, 1.3f, 1.4f, 2.9f }, { 2.6f, 2.35f, 2.35f, 2.8f }, { .4f, 2.6f, 2.45f, 2.75f }, { -2.0f, 2.0f, 1.8f, 2.9f }, { -4.2f, 1.2f, .8f, 3.2f }, { -6.6f, 1.5f, .28f, 3.35f }, { -6.7f, 0, 0, 3.35f } }, 20, grey, pale);
    // The neck shines green and violet; that is what makes it a pigeon.
    skin(m, { { 2.5f, 0, 0, 5.2f }, { 2.6f, 1.25f, .9f, 5.1f }, { 3.6f, 1.35f, 1.35f, 5.4f }, { 4.4f, .8f, 1.0f, 5.5f }, { 4.7f, 0, 0, 5.5f } }, 16, Vec3(.12f, .36f, .30f), Vec3(.34f, .18f, .40f));
    ball(m, Vec3(0, 7.1f, 3.9f), Vec3(1.15f, 1.15f, 1.2f), grey * .9f, 8, 14);
    rod(m, Vec3(0, 6.95f, 4.9f), Vec3(0, 6.6f, 5.9f), .30f, .06f, bar * 2.0f, 10);
    ball(m, Vec3(0, 7.15f, 5.02f), Vec3(.32f, .18f, .22f), kWhite, 4, 8);
    for (float s : { -1.0f, 1.0f }) {
        ball(m, Vec3(s * 1.06f, 7.3f, 4.2f), Vec3(.12f, .24f, .24f), kGay[4], 5, 10);
        ball(m, Vec3(s * 1.13f, 7.3f, 4.25f), Vec3(.09f, .13f, .13f), kBlack, 4, 8);
        skin(m, { { 2.3f, 0, 0, 3.1f }, { 1.9f, .42f, 1.0f, 3.1f }, { -.4f, .5f, 1.35f, 3.1f }, { -3.2f, .35f, .8f, 3.3f }, { -5.0f, 0, 0, 3.4f } }, 12, grey * 1.12f, grey);
        // Both wings were laid on the middle: move the last one out to its side.
        const size_t n = 4 * 12 * 4;
        for (size_t i = m.verts.size() - std::min(m.verts.size(), n); i < m.verts.size(); ++i) m.verts[i].pos.x += s * 2.35f;
        for (int k = 0; k < 2; ++k) block(m, Vec3(s * 2.83f, 3.1f, -.9f - 1.0f * (float)k), Vec3(.04f, 0, 0), Vec3(0, .85f - .15f * (float)k, 0), Vec3(0, 0, .20f), bar);
        rod(m, Vec3(s * .8f, .75f, .8f), Vec3(s * .8f, .1f, 1.0f), .22f, .18f, Vec3(.60f, .22f, .20f), 8);
        for (int k = -1; k <= 1; ++k) rod(m, Vec3(s * .8f, .1f, 1.0f), Vec3(s * .8f + .45f * (float)k, .05f, 1.75f), .15f, .10f, Vec3(.60f, .22f, .20f), 7);
    }
    for (float z : { 3.0f, -.5f, -4.5f }) for (float s : { -1.0f, 1.0f }) tether(p, Vec3(s * (z < -3 ? .8f : 1.4f), z < -3 ? 2.55f : .95f, z));
}

// Three loops of dough, salted. The rope of dough is a path given by a few turns.
void pretzel(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    const Vec3 crust(.46f, .20f, .06f), salt(.72f, .71f, .68f);
    auto way = [](float t) {
        // The knot every baker ties: two arms cross and come to rest on the loop.
        const float a = lerpf(-4.0f, 4.0f, t);
        return Vec3(.42f * std::sin(10.0f * a) + .30f * signf(a) * smoothstep01(std::fabs(a) - 2.6f), 2.3f + 1.75f * (2.5f - .3f * a * a) * std::cos(a), 1.95f * (3.3f - .4f * a * a) * std::sin(a));
    };
    const int n = 72;
    uint32_t rng = 5;
    for (int i = 0; i < n; ++i) {
        const float t0 = (float)i / n, t1 = (float)(i + 1) / n;
        auto fat = [](float t) { return .42f + .34f * std::sin(PI * t); };
        rod(m, way(t0), way(t1), fat(t0), fat(t1), crust * (1.0f + .12f * std::sin(9.0f * t0)), 12);
        ball(m, way(t1), Vec3(fat(t1), fat(t1), fat(t1)) * .995f, crust, 6, 10);
        for (int k = 0; k < 3; ++k) {
            const float a = pick(rng, -1.3f, 1.3f), s = rnd(rng) < .5f ? -1.0f : 1.0f;
            const Vec3 q = way(t0) + Vec3(s * std::cos(a), std::sin(a), 0) * (fat(t0) + .01f);
            box(m, q, Vec3(.07f, .07f, .07f), salt);
        }
    }
    for (float t : { .22f, .26f, .30f, .70f, .74f, .78f }) tether(p, way(t) - kUp * .7f);
}

void rocket(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    skin(m, { { 7.4f, 0, 0, 2.6f }, { 6.6f, .55f, .55f, 2.6f }, { 5.0f, 1.35f, 1.35f, 2.6f } }, 18, kGay[0], kGay[0] * .9f);
    skin(m, { { 5.0f, 1.35f, 1.35f, 2.6f }, { 2.6f, 1.85f, 1.85f, 2.6f }, { -1.5f, 1.85f, 1.85f, 2.6f }, { -4.2f, 1.25f, 1.25f, 2.6f } }, 18, kWhite, kWhite * .92f);
    skin(m, { { -4.2f, 1.25f, 1.25f, 2.6f }, { -4.9f, .85f, .85f, 2.6f }, { -5.0f, 0, 0, 2.6f } }, 18, kBlack * 2.0f, kBlack * 2.0f);
    for (float x : { 1.0f, -1.0f }) for (int i = 0; i < 3; ++i) {
        const Vec3 c(x * 1.80f, 2.9f, 3.0f - 1.7f * (float)i);
        rod(m, c, c + Vec3(x * .10f, 0, 0), .46f, .46f, kGay[1], 16);
        rod(m, c + Vec3(x * .05f, 0, 0), c + Vec3(x * .13f, 0, 0), .32f, .32f, Vec3(.10f, .30f, .42f), 16);
    }
    for (int i = 0; i < 4; ++i) {
        const float a = TWO_PI * ((float)i + .5f) / 4;
        const Vec3 d(std::sin(a), std::cos(a), 0), t(std::cos(a), -std::sin(a), 0), o(0, 2.6f, -3.6f);
        const Vec3 q[4] = { o + d * 1.2f + Vec3(0, 0, 1.6f), o + d * 3.0f + Vec3(0, 0, -1.2f), o + d * 3.0f + Vec3(0, 0, -2.0f), o + d * 1.0f + Vec3(0, 0, -.8f) };
        for (float s : { -1.0f, 1.0f }) facing(m, t * s, q[0] + t * (s * .14f), q[1] + t * (s * .14f), q[2] + t * (s * .14f), q[3] + t * (s * .14f), kGay[2]);
        for (int k = 0; k < 4; ++k) { const Vec3 e = q[(k + 1) % 4] - q[k]; facing(m, cross(t, e) * (dot(cross(t, e), (q[0] + q[1] + q[2] + q[3]) * .25f - q[k]) > 0 ? -1.0f : 1.0f), q[k] - t * .14f, q[(k + 1) % 4] - t * .14f, q[(k + 1) % 4] + t * .14f, q[k] + t * .14f, kGay[2] * .9f); }
    }
    // Its fire: three tongues, gold in red.
    for (int i = 0; i < 5; ++i) { const float a = TWO_PI * (float)i / 5; rod(m, Vec3(.4f * std::sin(a), 2.6f + .4f * std::cos(a), -4.9f), Vec3(.65f * std::sin(a), 2.6f + .65f * std::cos(a), -6.6f - .5f * (float)(i % 2)), .38f, .03f, i % 2 ? kGay[1] : kGay[4], 9); }
    for (float z : { 4.4f, .5f, -3.5f }) for (float s : { -1.0f, 1.0f }) tether(p, Vec3(s * .9f, z > 0 && z < 1 ? .98f : 1.5f, z));
}

// ---- the band ------------------------------------------------------------------------
// A drum hangs with its middle at the origin, its heads up and down; the bass drum's
// heads look left and right.
void drum(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    lathe(m, Vec3(), { { .18f, -.12f }, { .18f, .12f } }, kGay[2], 18);
    for (float y : { -.13f, .10f }) lathe(p.of(NySkin::Bronze), Vec3(), { { .165f, y }, { .19f, y }, { .19f, y + .03f }, { .165f, y + .03f } }, kBrass, 18);
    lathe(m, Vec3(), { { .168f, .125f }, { 0, .126f } }, kWhite, 18);
    for (int i = 0; i < 10; ++i) { const float a = TWO_PI * (float)i / 10, b = a + .314f; beam(m, Vec3(.184f * std::sin(a), -.1f, .184f * std::cos(a)), Vec3(.184f * std::sin(b), .1f, .184f * std::cos(b)), .005f, kWhite); }
}
void bassDrum(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    rod(m, Vec3(-.19f, 0, 0), Vec3(.19f, 0, 0), .36f, .36f, kGay[0], 24);
    for (float s : { -1.0f, 1.0f }) {
        rod(m, Vec3(s * .19f, 0, 0), Vec3(s * .196f, 0, 0), .335f, .335f, kWhite, 24);
        rod(p.of(NySkin::Bronze), Vec3(s * .16f, 0, 0), Vec3(s * .185f, 0, 0), .375f, .375f, kBrass, 24);
        for (int i = 0; i < 5; ++i) { const float a = TWO_PI * (float)i / 5; tri(m, Vec3(s, 0, 0), Vec3(s * .199f, 0, 0), Vec3(s * .199f, .20f * std::cos(a - .3f), .20f * std::sin(a - .3f)), Vec3(s * .199f, .20f * std::cos(a + .3f), .20f * std::sin(a + .3f)), kGay[2]); }
    }
}
// Brass starts at the lips (the origin) and goes along +z.
void trumpet(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    rod(m, Vec3(0, 0, .0f), Vec3(0, 0, .025f), .012f, .007f, kBrass, 8);
    rod(m, Vec3(0, 0, .02f), Vec3(0, 0, .36f), .007f, .008f, kBrass, 7);
    rod(m, Vec3(0, 0, .36f), Vec3(0, 0, .46f), .008f, .022f, kBrass, 12);
    rod(m, Vec3(0, 0, .46f), Vec3(0, 0, .50f), .022f, .060f, kBrass, 14);
    rod(m, Vec3(0, -.085f, .10f), Vec3(0, -.085f, .34f), .007f, .007f, kBrass, 7);
    for (float z : { .10f, .34f }) beam(m, Vec3(0, 0, z), Vec3(0, -.085f, z), .006f, kBrass);
    for (int i = 0; i < 3; ++i) rod(m, Vec3(0, -.10f, .18f + .03f * (float)i), Vec3(0, .045f, .18f + .03f * (float)i), .011f, .011f, kBrass * .9f, 8);
}
void trombone(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    rod(m, Vec3(0, 0, 0), Vec3(0, 0, .95f), .010f, .007f, kBrass, 7);
    rod(m, Vec3(0, -.10f, .16f), Vec3(0, -.10f, .95f), .007f, .007f, kBrass, 7);
    beam(m, Vec3(0, 0, .95f), Vec3(0, -.10f, .95f), .007f, kBrass);
    beam(m, Vec3(0, 0, .30f), Vec3(0, -.10f, .30f), .005f, kBrass);
    rod(m, Vec3(-.10f, .02f, -.22f), Vec3(-.10f, .02f, .30f), .008f, .012f, kBrass, 7);
    rod(m, Vec3(-.10f, .02f, .30f), Vec3(-.10f, .02f, .46f), .012f, .035f, kBrass, 12);
    rod(m, Vec3(-.10f, .02f, .46f), Vec3(-.10f, .02f, .53f), .035f, .105f, kBrass, 16);
    beam(m, Vec3(-.10f, .02f, .10f), Vec3(0, 0, .10f), .006f, kBrass);
    beam(m, Vec3(-.10f, .02f, -.22f), Vec3(0, -.10f, -.16f), .008f, kBrass);
    beam(m, Vec3(0, -.10f, -.16f), Vec3(0, -.10f, .16f), .007f, kBrass);
}
}

void buildParade(std::vector<NyModel>& all) {
    floatLight(slot(all, EventThing::FloatLight, 320));
    floatGarden(slot(all, EventThing::FloatGarden, 320));
    floatClock(slot(all, EventThing::FloatClock, 320));
    floatKettle(slot(all, EventThing::FloatKettle, 320));
    whale(slot(all, EventThing::WhaleBalloon, 700));
    pigeon(slot(all, EventThing::PigeonBalloon, 700));
    pretzel(slot(all, EventThing::PretzelBalloon, 700));
    rocket(slot(all, EventThing::RocketBalloon, 700));
    drum(slot(all, EventThing::Drum, 90));
    bassDrum(slot(all, EventThing::BassDrum, 120));
    trumpet(slot(all, EventThing::Trumpet, 60));
    trombone(slot(all, EventThing::Trombone, 70));
    // A staff a yard long, held near its lower end.
    NyPart& b = slot(all, EventThing::Baton, 90);
    rod(b.of(NySkin::Wood), Vec3(0, -.25f, 0), Vec3(0, .95f, 0), .012f, .014f, kWood, 7);
    ball(b.of(NySkin::Bronze), Vec3(0, 1.0f, 0), Vec3(.06f, .07f, .06f), kBrass, 6, 10);
    for (int i = 0; i < 3; ++i) cloth(b.of(NySkin::Plaster), Vec3(0, .88f, 0), Vec3(.02f, .88f, 0), Vec3(.05f + .03f * (float)i, .55f, .05f * (float)(i - 1)), Vec3(.02f + .03f * (float)i, .55f, .05f * (float)(i - 1)), kGay[i * 2]);
}
}
} // namespace pm
