#include "NyHarbourBoats.h"

namespace pm {
namespace nyharbour {
using namespace nykit;
namespace {
const Vec3 kWhite(.68f, .68f, .65f), kIron(.06f, .07f, .075f), kPane(.045f, .06f, .075f), kTeak(.42f, .28f, .16f),
           kRope(.45f, .38f, .26f), kRust(.27f, .13f, .08f), kLit(.80f, .62f, .36f);

// A light a ship carries: a small lens in a hood.
void lantern(NyPart& p, const Vec3& at, const Vec3& col, float r = 0.11f) {
    lathe(p.glow, at, { { r * .8f, 0 }, { r, r * 2 } }, col, 6);
    lathe(p.of(NySkin::Ironwork), at + kUp * (r * 2), { { r * 1.3f, 0 }, { 0, r } }, kIron, 6);
}
void tyres(SimpleMeshData& m, const Hull& h, float from, float to, int n, float y) {
    for (int i = 0; i < n; ++i)
        for (float s : { -1.0f, 1.0f }) {
            const float t = lerpf(from, to, n > 1 ? (float)i / (float)(n - 1) : 0.5f), x = h.halfAt(t);
            const Vec3 c(s * x, y, t * 0.5f * h.len);
            rod(m, c, c + Vec3(s * .24f, 0, 0), .42f, .36f, Vec3(.022f, .022f, .024f), 10);
        }
}
}

float Hull::halfAt(float s) const {
    const float e = s > 0 ? 1.0f - std::pow(s, fullBow) : 1.0f - std::pow(-s, fullStern) * (1.0f - transom);
    return 0.5f * beam * std::max(e, 0.03f);
}
float Hull::sheerAt(float s) const { return s > 0 ? lerpf(mid, bow, s * s) : lerpf(mid, stern, s * s); }

void hull(NyPart& p, const Hull& h, int stations) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    SimpleMeshData& deck = p.of(NySkin::Wood);
    struct Row { Vec3 v[5]; };                 // keel, bilge, boot top, sheer, deck edge; the right side
    auto row = [&](float s) {
        const float z = 0.5f * h.len * s, w = h.halfAt(s), lean = h.rake * std::pow(std::max(s, 0.0f), 4.0f);
        const float fine = 1.0f - 0.35f * std::pow(std::fabs(s), 3.0f), top = h.sheerAt(s);
        const float keel = -h.draft * (1.0f - 0.75f * std::pow(std::fabs(s), 6.0f));
        return Row{ { Vec3(0, keel, z), Vec3(w * .78f * fine, keel * .8f, z), Vec3(w * lerpf(1, fine, .6f), .16f, z + lean * .2f),
                      Vec3(w, top, z + lean), Vec3(std::max(w - .10f, .01f), top - h.bulwark, z + lean * .95f) } };
    };
    for (int i = 0; i < stations; ++i) {
        // Closer together at the ends, where the shape is.
        auto at = [&](int k) { const float t = -1.0f + 2.0f * (float)k / (float)stations; return std::sin(t * HALF_PI); };
        const Row a = row(at(i)), b = row(at(i + 1));
        for (float s : { -1.0f, 1.0f }) {
            auto f = [&](const Vec3& v) { return Vec3(v.x * s, v.y, v.z); };
            facing(m, Vec3(s, -1, 0), f(a.v[0]), f(b.v[0]), f(b.v[1]), f(a.v[1]), h.below);
            facing(m, Vec3(s, 0, 0), f(a.v[1]), f(b.v[1]), f(b.v[2]), f(a.v[2]), h.below);
            facing(m, Vec3(s, 0, 0), f(a.v[2]), f(b.v[2]), f(b.v[3]), f(a.v[3]), h.side);
            if (h.bulwark > 0.05f) {
                facing(m, Vec3(-s, 0, 0), f(a.v[4]), f(b.v[4]), f(b.v[3]) - Vec3(s * .1f, 0, 0), f(a.v[3]) - Vec3(s * .1f, 0, 0), h.side * 1.3f);
                facing(m, kUp, f(a.v[3]) - Vec3(s * .1f, 0, 0), f(b.v[3]) - Vec3(s * .1f, 0, 0), f(b.v[3]), f(a.v[3]), h.deck);
            }
        }
        auto mir = [](const Vec3& v) { return Vec3(-v.x, v.y, v.z); };
        facing(deck, kUp, mir(a.v[4]), a.v[4], b.v[4], mir(b.v[4]), h.deck);
        for (int end : { 0, stations - 1 }) {
            if (end != i) continue;
            const Row& e = end == 0 ? a : b;
            const Vec3 out(0, 0, end == 0 ? -1.0f : 1.0f);
            for (int k = 0; k < 3; ++k) facing(m, out, mir(e.v[k]), e.v[k], e.v[k + 1], mir(e.v[k + 1]), k < 2 ? h.below : h.side);
            if (h.bulwark > 0.05f) facing(m, -out, mir(e.v[4]), e.v[4], Vec3(e.v[4].x, e.v[3].y, e.v[4].z), Vec3(-e.v[4].x, e.v[3].y, e.v[4].z), h.side * 1.3f);
        }
    }
}

void cabin(NyPart& p, const Vec3& foot, const Vec3& half, const Vec3& wallCol, const Vec3& roof, float low, float high, float pane, bool lit) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    const Vec3 c = foot + kUp * half.y;
    box(m, c, half, wallCol);
    box(m, foot + kUp * (2 * half.y + .06f), half + Vec3(.16f, .06f - half.y, .16f), roof);
    if (high <= low) return;
    for (int side = 0; side < 4; ++side) {
        const Vec3 out = side < 2 ? Vec3(side ? 1.0f : -1.0f, 0, 0) : Vec3(0, 0, side == 3 ? 1.0f : -1.0f);
        const Vec3 along = cross(kUp, out);
        const float run = side < 2 ? half.z : half.x, dist = side < 2 ? half.x : half.z;
        const int n = std::max(1, (int)std::floor(2 * (run - .15f) / pane));
        const float step = 2 * (run - .15f) / (float)n;
        for (int i = 0; i < n; ++i) {
            const Vec3 q = foot + out * (dist + .02f) + along * (-run + .15f + step * ((float)i + .5f)) + kUp * (.5f * (low + high));
            const Vec3 a = along * (step * .5f - .07f), b = kUp * (.5f * (high - low));
            facing(m, out, q - a - b, q + a - b, q + a + b, q - a + b, kPane);
        }
        if (lit) {
            const Vec3 q = foot + out * (dist + .025f) + kUp * (high + .12f), a = along * (run - .3f), b = kUp * .05f;
            facing(p.glow, out, q - a - b, q + a - b, q + a + b, q - a + b, kLit);
        }
    }
}

// Sixty metres, a bow at each end, so it never turns round.
NyPart ferry() {
    NyPart p;
    const Vec3 green(.05f, .17f, .13f), cream(.66f, .60f, .45f), red(.40f, .07f, .05f);
    Hull h{ 60, 15, 2.6f, 2.7f, 2.3f, 2.7f };
    h.fullBow = 3.2f; h.fullStern = 3.2f; h.transom = .03f; h.side = green; h.deck = Vec3(.17f, .17f, .17f);
    hull(p, h, 18);
    SimpleMeshData& m = p.of(NySkin::Metal);
    for (float s : { -1.0f, 1.0f })                                   // rubbing strake
        for (int i = 0; i < 12; ++i) {
            const float a = -.82f + 1.64f * (float)i / 12, b = -.82f + 1.64f * (float)(i + 1) / 12;
            beam(m, Vec3(s * (h.halfAt(a) + .08f), 1.7f, a * 30), Vec3(s * (h.halfAt(b) + .08f), 1.7f, b * 30), .16f, Vec3(.03f, .03f, .03f));
        }
    cabin(p, Vec3(0, 2.3f, 0), Vec3(6.6f, 1.55f, 21.0f), cream, green, 1.0f, 2.3f, 1.6f, true);
    cabin(p, Vec3(0, 5.5f, 0), Vec3(6.1f, 1.45f, 17.5f), cream, green, .95f, 2.2f, 1.6f, true);
    box(m, Vec3(0, 5.46f, 0), Vec3(7.0f, .06f, 24.0f), Vec3(.17f, .19f, .18f));
    for (float s : { -1.0f, 1.0f }) {
        railing(m, Vec3(s * 6.9f, 5.52f, -23.8f), Vec3(s * 6.9f, 5.52f, 23.8f), 1.05f, 2.4f, kWhite, 3, .03f);
        railing(m, Vec3(-6.9f, 5.52f, s * 23.8f), Vec3(6.9f, 5.52f, s * 23.8f), 1.05f, 2.2f, kWhite, 3, .03f);
        railing(m, Vec3(s * 6.0f, 8.6f, -17), Vec3(s * 6.0f, 8.6f, 17), 1.0f, 2.4f, kWhite, 3, .03f);
        // Stanchions holding the open ends of the upper deck.
        for (float z : { 22.0f, 23.6f }) for (float x : { -5.6f, 5.6f }) rod(m, Vec3(x, 2.35f, s * z), Vec3(x, 5.42f, s * z), .10f, .10f, cream, 8);
        // A wheelhouse for each way she goes, its glass leaning out.
        const Vec3 w(0, 8.55f, s * 14.2f);
        cabin(p, w, Vec3(2.7f, 1.35f, 1.9f), cream, green, 1.1f, 2.3f, .9f, true);
        for (float x : { -3.5f, 3.5f }) box(m, w + Vec3(x, .1f, 0), Vec3(.8f, .08f, 1.2f), green);
        lantern(p, w + Vec3(-3.9f, .3f, 0), Vec3(.75f, .06f, .04f));
        lantern(p, w + Vec3(3.9f, .3f, 0), Vec3(.05f, .6f, .16f));
        rod(m, w + Vec3(0, 2.8f, 0), w + Vec3(0, 6.6f, 0), .09f, .05f, kWhite, 6);
        beam(m, w + Vec3(-1.1f, 5.2f, 0), w + Vec3(1.1f, 5.2f, 0), .04f, kWhite);
        lantern(p, w + Vec3(0, 6.6f, 0), Vec3(.8f, .78f, .7f));
        // The gate across the end of the car deck.
        railing(m, Vec3(-4.2f, 2.45f, s * 25.4f), Vec3(4.2f, 2.45f, s * 25.4f), 1.2f, .7f, Vec3(.55f, .42f, .06f), 2, .035f);
        for (float z : { -7.5f, 0.0f, 7.5f }) {                        // boats on their davits
            const Vec3 b(s * 6.7f, 9.0f, z);
            ball(m, b, Vec3(.75f, .55f, 2.4f), Vec3(.60f, .22f, .06f), 5, 8);
            box(m, b + kUp * .18f, Vec3(.70f, .10f, 2.1f), kWhite);
            for (float e : { -1.7f, 1.7f }) {
                beam(m, Vec3(s * 5.9f, 8.6f, z + e), Vec3(s * 6.0f, 10.4f, z + e), .06f, kWhite);
                beam(m, Vec3(s * 6.0f, 10.4f, z + e), Vec3(s * 6.8f, 10.5f, z + e), .05f, kWhite);
            }
        }
        text(m, Vec3(s * 6.64f, 4.75f, 0), Vec3(s, 0, 0), .55f, "KINGS FERRY", green);
    }
    // One funnel, raked neither way.
    lathe(m, Vec3(0, 8.6f, 0), { { 1.5f, 0 }, { 1.4f, 3.2f } }, red, 14);
    lathe(m, Vec3(0, 11.8f, 0), { { 1.46f, 0 }, { 1.4f, 1.0f }, { 1.1f, 1.0f }, { 1.05f, .5f }, { 0, .5f } }, kIron, 14);
    for (float z : { -5.5f, 5.5f }) lathe(m, Vec3(2.6f, 8.6f, z), { { .28f, 0 }, { .28f, 1.3f }, { .55f, 1.7f }, { .5f, 2.0f }, { 0, 1.9f } }, cream, 8);
    return p;
}

NyPart containerStack(int wide, int high, int deep, uint32_t seed) {
    static const Vec3 paint[7] = { { .34f, .10f, .06f }, { .07f, .17f, .30f }, { .12f, .26f, .16f }, { .44f, .30f, .07f },
                                   { .40f, .40f, .38f }, { .22f, .09f, .05f }, { .10f, .28f, .30f } };
    // Forty foot boxes along z, middle of the stack at the origin.
    NyPart p;
    SimpleMeshData& m = p.of(NySkin::Enamel);
    const float W = 2.44f, H = 2.6f, L = 12.2f;
    for (int k = 0; k < deep; ++k)
        for (int i = 0; i < wide; ++i) {
            const int n = std::max(1, high - (dice(seed, 5) == 0 ? 1 : 0) - (dice(seed, 7) == 0 ? 1 : 0));
            for (int j = 0; j < n; ++j) {
                const Vec3 col = paint[dice(seed, 7)] * pick(seed, .8f, 1.15f);
                const Vec3 c(((float)i - .5f * (float)(wide - 1)) * (W + .12f), H * ((float)j + .5f), ((float)k - .5f * (float)(deep - 1)) * (L + .5f));
                box(p.of(NySkin::Corrugated), c, Vec3(.5f * W, .5f * H - .02f, .5f * L), col);
                // The frame only where it can be seen, on the outer walls, and the rods of the doors.
                for (float s : { -1.0f, 1.0f }) {
                    if ((s < 0 && i == 0) || (s > 0 && i == wide - 1))
                        for (float e : { -1.0f, 1.0f }) {
                            const float x = c.x + s * .5f * W, y = c.y + e * (.5f * H - .08f), z = c.z + e * (.5f * L - .06f);
                            beam(m, Vec3(x, y, c.z - .5f * L), Vec3(x, y, c.z + .5f * L), .05f, col * .85f);
                            beam(m, Vec3(x, c.y - .5f * H + .13f, z), Vec3(x, c.y + .5f * H - .13f, z), .06f, col * .85f);
                        }
                    if ((s < 0 && k == 0) || (s > 0 && k == deep - 1))
                        for (float x : { -.75f, -.35f, .35f, .75f }) beam(m, c + Vec3(x, -1.2f, s * (.5f * L + .03f)), c + Vec3(x, 1.2f, s * (.5f * L + .03f)), .03f, kWhite * .7f);
                }
            }
        }
    return p;
}

NyPart cargoBarge(float len, float beam_, int cargo) {
    NyPart p;
    SimpleMeshData& m = p.of(NySkin::Metal);
    const float hx = .5f * beam_, hz = .5f * len, top = 1.7f;
    const Vec3 side(.16f, .10f, .075f);
    box(m, Vec3(0, .5f * (top - 1.9f), 0), Vec3(hx, .5f * (top + 1.9f), hz - 2.2f), side, &kRust);
    for (float s : { -1.0f, 1.0f }) {                                 // the raked ends
        const float a = hz - 2.2f;
        facing(m, Vec3(0, -.4f, s), Vec3(-hx, -1.9f, s * a), Vec3(hx, -1.9f, s * a), Vec3(hx, .5f, s * hz), Vec3(-hx, .5f, s * hz), side);
        facing(m, Vec3(0, 0, s), Vec3(-hx, .5f, s * hz), Vec3(hx, .5f, s * hz), Vec3(hx, top, s * hz), Vec3(-hx, top, s * hz), side);
        facing(m, kUp, Vec3(-hx, top, s * a), Vec3(hx, top, s * a), Vec3(hx, top, s * hz), Vec3(-hx, top, s * hz), kRust);
        for (float x : { -1.0f, 1.0f }) {
            facing(m, Vec3(x, 0, 0), Vec3(x * hx, -1.9f, s * a), Vec3(x * hx, .5f, s * hz), Vec3(x * hx, top, s * hz), Vec3(x * hx, top, s * a), side);
            for (float z : { a, a * .4f }) {
                const Vec3 b(x * (hx - .5f), top, s * z);
                for (float e : { -.3f, .3f }) lathe(m, b + Vec3(0, 0, e), { { .14f, 0 }, { .14f, .45f }, { .2f, .5f }, { .2f, .58f }, { 0, .6f } }, kIron, 8);
            }
        }
        lantern(p, Vec3(s * (hx - .3f), top, hz - .4f), s < 0 ? Vec3(.75f, .06f, .04f) : Vec3(.05f, .6f, .16f));
    }
    if (cargo == 0) {
        // Gravel behind steel boards, in three heaps.
        const float w = hx - 1.1f, l = hz - 5.0f;
        for (float s : { -1.0f, 1.0f }) {
            block(m, Vec3(s * w, top + .7f, 0), Vec3(.08f, 0, 0), kUp * .7f, Vec3(0, 0, l), side * 1.2f);
            block(m, Vec3(0, top + .7f, s * l), Vec3(w, 0, 0), kUp * .7f, Vec3(0, 0, .08f), side * 1.2f);
            for (int i = 0; i < 9; ++i) box(m, Vec3(s * (w + .14f), top + .7f, -l + 2 * l * ((float)i + .5f) / 9), Vec3(.06f, .7f, .08f), side);
        }
        SimpleMeshData& g = p.of(NySkin::Pavement);
        const Vec3 grit(.34f, .31f, .27f);
        box(g, Vec3(0, top + .4f, 0), Vec3(w - .1f, .4f, l - .1f), grit);
        for (int i = 0; i < 3; ++i) {
            const Vec3 c(0, top + .78f, (float)(i - 1) * l * .64f);
            const float r = std::min(w, l * .32f) - .15f;
            lathe(g, c, { { r, 0 }, { r * .62f, 1.15f }, { r * .2f, 2.1f }, { 0, 2.25f } }, grit * (i == 1 ? .88f : 1.08f), 13);
        }
    } else if (cargo == 1) {
        const NyPart s = containerStack(std::max(1, (int)((beam_ - 1.6f) / 2.56f)), 3, std::max(1, (int)((len - 9.0f) / 12.7f)), 77u + (uint32_t)len);
        append(p, s, pose(Vec3(0, top, 0), 0));
    }
    return p;
}

NyPart tugAndBarge(int cargo) {
    // One rigid unit, wired together: the barge ahead, the tug in its notch.
    NyPart p;
    append(p, cargoBarge(58, 14, cargo), pose(Vec3(0, 0, 12.5f), 0));
    NyPart t;
    const Vec3 hullCol = cargo ? Vec3(.05f, .13f, .24f) : Vec3(.27f, .05f, .04f), house(.62f, .56f, .42f);
    Hull h{ 25, 8.4f, 2.6f, 3.0f, 1.5f, 1.7f };
    h.fullBow = 3.4f; h.fullStern = 3.6f; h.transom = .45f; h.side = hullCol; h.bulwark = .7f; h.deck = Vec3(.20f, .12f, .09f);
    hull(t, h, 14);
    SimpleMeshData& m = t.of(NySkin::Metal);
    tyres(m, h, -.7f, .7f, 7, .85f);
    block(m, Vec3(0, 1.5f, 12.6f), Vec3(1.3f, 0, 0), kUp * 1.5f, Vec3(0, 0, .45f), Vec3(.03f, .03f, .03f));      // the pushing knee
    cabin(t, Vec3(0, .9f, .5f), Vec3(2.6f, 1.35f, 5.6f), house, hullCol, 1.2f, 2.0f, 1.5f);
    cabin(t, Vec3(0, 3.7f, 2.6f), Vec3(2.0f, 1.2f, 2.4f), house, hullCol, 1.0f, 2.1f, .8f, true);
    cabin(t, Vec3(0, 6.2f, 3.0f), Vec3(1.5f, 1.15f, 1.4f), house, hullCol, 1.0f, 2.0f, .75f, true);
    for (float x : { -1.4f, 1.4f }) {
        lathe(m, Vec3(x, 3.7f, -2.4f), { { .55f, 0 }, { .5f, 2.3f }, { .54f, 2.35f }, { .54f, 3.0f }, { .3f, 3.0f }, { 0, 2.9f } }, hullCol, 10);
        railing(m, Vec3(x * 1.8f, 3.75f, -4.8f), Vec3(x * 1.8f, 3.75f, 0), 1.0f, 1.2f, house, 2);
    }
    rod(m, Vec3(0, 8.6f, 2.4f), Vec3(0, 12.3f, 2.0f), .11f, .06f, house, 6);
    beam(m, Vec3(-1, 10.7f, 2.2f), Vec3(1, 10.7f, 2.2f), .05f, house);
    for (float y : { 10.9f, 11.6f, 12.3f }) lantern(t, Vec3(0, y, 2.2f), Vec3(.8f, .74f, .6f));
    lathe(m, Vec3(0, .9f, -8.6f), { { .5f, 0 }, { .32f, .3f }, { .32f, .9f }, { .5f, 1.1f }, { 0, 1.12f } }, kIron, 10);   // towing bitt
    append(p, t, pose(Vec3(0, 0, -29.4f), 0));
    for (float x : { -1.0f, 1.0f }) beam(p.of(NySkin::Ironwork), Vec3(x * 3.4f, 1.9f, -24.0f), Vec3(x * 6.2f, 1.9f, -13.5f), .05f, kIron);
    return p;
}

NyPart sightseer() {
    NyPart p;
    const Vec3 blue(.05f, .16f, .36f);
    Hull h{ 34, 8.4f, 1.7f, 2.9f, 1.6f, 1.6f };
    h.fullBow = 2.2f; h.fullStern = 6; h.transom = .85f; h.rake = 2.0f; h.side = kWhite; h.bulwark = .1f; h.below = blue; h.deck = Vec3(.30f, .33f, .35f);
    hull(p, h, 16);
    SimpleMeshData& m = p.of(NySkin::Metal);
    for (int i = 0; i < 14; ++i)
        for (float s : { -1.0f, 1.0f }) {                              // a blue line along the side
            const float a = -1 + 1.6f * (float)i / 14, b = -1 + 1.6f * (float)(i + 1) / 14;
            beam(m, Vec3(s * (h.halfAt(a) + .02f), 1.12f, a * 17), Vec3(s * (h.halfAt(b) + .02f), 1.12f, b * 17), .13f, blue);
        }
    cabin(p, Vec3(0, 1.5f, -2.5f), Vec3(3.4f, 1.25f, 10.5f), kWhite, blue, .75f, 2.1f, 1.35f, true);
    // The open deck above: rails, rows of seats, an awning over the after half.
    const float y = 4.1f;
    for (float s : { -1.0f, 1.0f }) railing(m, Vec3(s * 3.4f, y, -12.8f), Vec3(s * 3.4f, y, 7.8f), 1.05f, 1.6f, kWhite, 3, .025f);
    railing(m, Vec3(-3.4f, y, -12.8f), Vec3(3.4f, y, -12.8f), 1.05f, 1.6f, kWhite, 3, .025f);
    for (float z = -11.6f; z < 2.0f; z += 1.15f)
        for (float x : { -1.9f, 1.9f }) {
            box(m, Vec3(x, y + .42f, z), Vec3(1.15f, .05f, .22f), blue * 1.4f);
            box(m, Vec3(x, y + .72f, z - .22f), Vec3(1.15f, .24f, .03f), blue * 1.4f);
            for (float k : { -.8f, .8f }) box(m, Vec3(x + k, y + .2f, z), Vec3(.03f, .2f, .15f), kWhite);
        }
    cabin(p, Vec3(0, y, 5.0f), Vec3(1.9f, 1.15f, 1.6f), kWhite, blue, .95f, 2.0f, .85f, true);
    for (float x : { -3.2f, 3.2f }) for (float z : { -12.4f, -8.8f, -5.2f }) rod(m, Vec3(x, y, z), Vec3(x, y + 2.5f, z), .04f, .04f, kWhite, 6);
    box(p.of(NySkin::Plaster), Vec3(0, y + 2.55f, -8.8f), Vec3(3.5f, .05f, 4.0f), Vec3(.62f, .62f, .60f));
    rod(m, Vec3(0, y + 2.4f, 4.6f), Vec3(0, y + 5.0f, 4.2f), .06f, .04f, kWhite, 6);
    lantern(p, Vec3(0, y + 5.0f, 4.2f), Vec3(.8f, .78f, .7f));
    for (float s : { -1.0f, 1.0f }) {
        text(m, Vec3(s * 3.43f, 1.68f, -2.5f), Vec3(s, 0, 0), .42f, "RIVER BELLE", blue);
        railing(m, Vec3(s * 3.2f, 1.62f, 8.6f), Vec3(s * .5f, 2.75f, 17.6f), .95f, 1.3f, kWhite, 2, .025f);
        lantern(p, Vec3(s * 2.1f, y + 1.4f, 5.4f), s < 0 ? Vec3(.75f, .06f, .04f) : Vec3(.05f, .6f, .16f));
    }
    return p;
}

NyPart yachtHull(int look, SailPlan& s) {
    NyPart p;
    static const Vec3 paint[4] = { { .66f, .66f, .64f }, { .04f, .07f, .16f }, { .30f, .05f, .05f }, { .60f, .55f, .42f } };
    const float L = 8.6f + .9f * (float)(look % 3);
    Hull h{ L, L * .31f, .75f, 1.25f, .92f, .95f };
    h.fullBow = 1.9f; h.fullStern = 3.0f; h.transom = .62f; h.rake = .7f; h.side = paint[look % 4]; h.deck = kTeak; h.below = Vec3(.05f, .09f, .16f);
    hull(p, h, 12);
    SimpleMeshData& m = p.of(NySkin::Metal);
    s = { L, 1.25f * L, .08f * L, .47f * L };
    const float hz = .5f * L;
    // Coachroof, windows, the well with its seats and a wheel, rails at both ends.
    cabin(p, Vec3(0, .88f, .02f * L), Vec3(.78f, .26f, .20f * L), kWhite, kWhite, .16f, .38f, .7f);
    box(m, Vec3(0, .95f, -.31f * L), Vec3(.72f, .02f, .12f * L), Vec3(.11f, .11f, .11f));
    for (float x : { -.82f, .82f }) box(m, Vec3(x, 1.06f, -.31f * L), Vec3(.14f, .16f, .13f * L), kWhite);
    rod(m, Vec3(0, .9f, -.36f * L), Vec3(0, 1.55f, -.36f * L), .05f, .05f, kWhite, 6);
    rod(m, Vec3(0, 1.5f, -.36f * L - .04f), Vec3(0, 1.5f, -.36f * L + .02f), .42f, .42f, Vec3(.2f, .2f, .2f), 10);
    for (float x : { -1.0f, 1.0f }) {
        railing(m, Vec3(x * h.halfAt(.45f) * .9f, 1.05f, .45f * hz), Vec3(x * .16f, 1.25f, .97f * hz), .55f, .9f, kWhite * .8f, 1, .014f);
        railing(m, Vec3(x * h.halfAt(-.45f) * .92f, .95f, -.45f * hz), Vec3(x * h.halfAt(-.97f) * .9f, .95f, -.97f * hz), .55f, .9f, kWhite * .8f, 1, .014f);
    }
    // The mast, its shrouds and stays.
    const Vec3 foot(0, .95f, s.boom), head(0, s.mast, s.boom);
    rod(m, foot, head, .085f, .05f, kWhite * .85f, 8);
    const float sp = .55f * s.mast;
    beam(m, Vec3(-.65f, sp, s.boom), Vec3(.65f, sp, s.boom), .025f, kWhite * .85f);
    for (float x : { -1.0f, 1.0f }) {
        beam(m, Vec3(x * h.halfAt(.1f) * .92f, .95f, s.boom), Vec3(x * .65f, sp, s.boom), .010f, kIron);
        beam(m, Vec3(x * .65f, sp, s.boom), head - kUp * .15f, .010f, kIron);
    }
    beam(m, Vec3(0, 1.2f, s.stay), head - kUp * .1f, .010f, kIron);
    beam(m, Vec3(0, .98f, -.98f * hz), head, .010f, kIron);
    lantern(p, head, Vec3(.8f, .78f, .7f), .06f);
    return p;
}
NyPart mainSail(const SailPlan& s, int look) {
    NyPart p;
    SimpleMeshData& m = p.of(NySkin::Plaster);
    const float y = 1.75f, foot = .40f * s.len, top = s.mast - .3f;
    beam(p.of(NySkin::Enamel), Vec3(0, y - .06f, 0), Vec3(0, y - .06f, -foot), .05f, kWhite * .85f);
    // Panels, narrowing up the mast with a round leech; every other one a shade darker for the seams.
    const Vec3 cloth = look % 4 == 2 ? Vec3(.42f, .12f, .07f) : Vec3(.70f, .69f, .64f);
    const int n = 7;
    auto leech = [&](float t) { return -foot * (1 - t) * (1 + .35f * t) - .02f; };
    for (int i = 0; i < n; ++i) {
        const float a = (float)i / n, b = (float)(i + 1) / n;
        const Vec3 q[4] = { Vec3(0, lerpf(y, top, a), -.08f), Vec3(0, lerpf(y, top, a), leech(a) - .08f), Vec3(0, lerpf(y, top, b), leech(b) - .08f), Vec3(0, lerpf(y, top, b), -.08f) };
        for (float k : { -1.0f, 1.0f }) facing(m, Vec3(k, 0, 0), q[0], q[1], q[2], q[3], cloth * (i & 1 ? .94f : 1.0f));
    }
    return p;
}
NyPart jib(const SailPlan& s) {
    NyPart p;
    const float reach = s.stay - s.boom;
    const Vec3 tack(0, 1.35f, -.1f), clew(0, 1.6f, -reach * .95f), head(0, s.mast * .86f, -reach * .86f);
    for (float k : { -1.0f, 1.0f }) tri(p.of(NySkin::Plaster), Vec3(k, 0, 0), tack, clew, head, Vec3(.70f, .69f, .64f));
    return p;
}

NyPart cruiser(int look) {
    NyPart p;
    static const Vec3 trim[3] = { { .04f, .08f, .18f }, { .18f, .04f, .04f }, { .05f, .13f, .11f } };
    const Vec3 t = trim[look % 3];
    Hull h{ 11.0f, 3.7f, .8f, 1.9f, 1.25f, 1.1f };
    h.fullBow = 2.0f; h.fullStern = 7; h.transom = .92f; h.rake = 1.1f; h.side = look % 2 ? kWhite : t; h.deck = Vec3(.55f, .53f, .47f); h.bulwark = .15f;
    hull(p, h, 12);
    SimpleMeshData& m = p.of(NySkin::Metal);
    cabin(p, Vec3(0, 1.1f, .3f), Vec3(1.35f, .75f, 2.2f), kWhite, kWhite, .75f, 1.3f, .9f);
    // The raked screen and the flying bridge over it.
    facing(m, Vec3(0, 1, 1), Vec3(-1.3f, 1.95f, 3.4f), Vec3(1.3f, 1.95f, 3.4f), Vec3(1.15f, 2.6f, 2.55f), Vec3(-1.15f, 2.6f, 2.55f), kPane);
    block(m, Vec3(0, 1.5f, 3.0f), Vec3(1.3f, 0, 0), kUp * .42f, Vec3(0, 0, .55f), kWhite);
    for (float x : { -1.25f, 1.25f }) block(m, Vec3(x, 3.0f, -.2f), Vec3(.05f, 0, 0), kUp * .28f, Vec3(0, 0, 1.6f), kWhite);
    block(m, Vec3(0, 3.0f, 1.4f), Vec3(1.25f, 0, 0), kUp * .30f, Vec3(0, .1f, .05f), t);
    box(m, Vec3(0, 3.05f, .1f), Vec3(.8f, .28f, .3f), Vec3(.55f, .5f, .4f));
    for (float x : { -1.2f, 1.2f }) beam(m, Vec3(x, 2.7f, -1.5f), Vec3(x * .8f, 4.4f, -1.2f), .05f, kWhite);
    beam(m, Vec3(-.98f, 4.4f, -1.2f), Vec3(.98f, 4.4f, -1.2f), .06f, kWhite);
    lathe(m, Vec3(0, 4.45f, -1.2f), { { .28f, 0 }, { .28f, .14f }, { 0, .2f } }, kWhite, 10);
    box(m, Vec3(0, 1.35f, -4.3f), Vec3(1.4f, .25f, .35f), t);
    for (float x : { -1.0f, 1.0f }) railing(m, Vec3(x * 1.6f, 1.35f, 1.0f), Vec3(x * .15f, 1.95f, 6.1f), .65f, 1.1f, kWhite * .85f, 1, .015f);
    return p;
}
NyPart runabout(int look) {
    NyPart p;
    const bool varnish = look % 2 == 0;
    Hull h{ 6.2f, 2.1f, .4f, .95f, .72f, .62f };
    h.fullBow = 2.1f; h.fullStern = 6; h.transom = .85f; h.rake = .5f; h.side = varnish ? Vec3(.30f, .13f, .06f) : kWhite; h.deck = varnish ? Vec3(.36f, .17f, .08f) : Vec3(.5f, .5f, .47f);
    hull(p, h, 10);
    SimpleMeshData& m = p.of(NySkin::Metal);
    box(m, Vec3(0, .74f, -.7f), Vec3(.82f, .015f, 1.5f), Vec3(.08f, .08f, .08f));
    for (float z : { -1.5f, -.3f }) {
        box(m, Vec3(0, .88f, z), Vec3(.78f, .12f, .26f), Vec3(.42f, .10f, .07f));
        box(m, Vec3(0, 1.06f, z - .27f), Vec3(.78f, .22f, .05f), Vec3(.42f, .10f, .07f));
    }
    facing(m, Vec3(0, .6f, 1), Vec3(-.85f, .8f, .95f), Vec3(.85f, .8f, .95f), Vec3(.75f, 1.18f, .65f), Vec3(-.75f, 1.18f, .65f), kPane);
    facing(m, Vec3(0, -.6f, -1), Vec3(-.85f, .8f, .94f), Vec3(.85f, .8f, .94f), Vec3(.75f, 1.18f, .64f), Vec3(-.75f, 1.18f, .64f), kPane);
    block(m, Vec3(0, .75f, -3.25f), Vec3(.2f, 0, 0), kUp * .42f, Vec3(0, 0, .22f), Vec3(.12f, .12f, .13f));
    return p;
}
NyPart skiff(const Vec3& paint) {
    NyPart p;
    Hull h{ 3.9f, 1.35f, .16f, .62f, .42f, .5f };
    h.fullBow = 2.0f; h.fullStern = 3.5f; h.transom = .6f; h.side = paint; h.below = paint * .7f; h.deck = kTeak; h.bulwark = .28f;
    hull(p, h, 10);
    SimpleMeshData& w = p.of(NySkin::Wood);
    for (float z : { -1.35f, -.25f, .85f }) block(w, Vec3(0, .32f, z), Vec3(h.halfAt(z / 1.95f) - .06f, 0, 0), kUp * .025f, Vec3(0, 0, .13f), kTeak * 1.2f);
    for (float x : { -.3f, .3f }) {
        rod(w, Vec3(x, .40f, -1.3f), Vec3(x, .44f, 1.0f), .022f, .022f, kTeak * 1.3f, 6);
        block(w, Vec3(x, .45f, 1.3f), Vec3(.07f, 0, 0), kUp * .012f, Vec3(0, 0, .32f), kTeak * 1.3f);
    }
    return p;
}

NyPart helicopter(const Vec3& paint) {
    NyPart p;
    SimpleMeshData& m = p.of(NySkin::Metal);
    ball(m, Vec3(0, 1.75f, .4f), Vec3(1.15f, 1.15f, 2.3f), paint, 9, 14);
    // The glazed nose: patches of the same egg, a little larger.
    for (int i = -2; i <= 2; ++i)
        for (int j = 0; j < 2; ++j) {
            auto at = [&](float a, float b) { return Vec3(0, 1.75f, .4f) + Vec3(std::sin(a) * std::cos(b) * 1.18f, std::sin(b) * 1.18f, std::cos(a) * std::cos(b) * 2.34f); };
            const float a0 = (float)i * .42f - .19f, a1 = (float)i * .42f + .19f, b0 = -.38f + .50f * (float)j, b1 = b0 + .46f;
            facing(m, at(.5f * (a0 + a1), .5f * (b0 + b1)) - Vec3(0, 1.75f, .4f), at(a0, b0), at(a1, b0), at(a1, b1), at(a0, b1), kPane);
        }
    for (float x : { -1.0f, 1.0f }) block(m, Vec3(x * 1.09f, 2.0f, -.45f), Vec3(.06f, 0, 0), kUp * .34f, Vec3(0, 0, .55f), kPane);
    rod(m, Vec3(0, 2.0f, -1.4f), Vec3(0, 2.35f, -6.6f), .42f, .14f, paint, 10);
    block(m, Vec3(0, 2.9f, -6.6f), Vec3(.05f, 0, 0), Vec3(0, .75f, -.25f), Vec3(0, 0, .34f), paint);
    block(m, Vec3(0, 2.35f, -5.8f), Vec3(1.05f, 0, 0), kUp * .04f, Vec3(0, 0, .25f), kWhite);
    for (int i = 0; i < 2; ++i) block(m, Vec3(.2f, 2.5f, -6.9f), Vec3(.02f, 0, 0), i ? kUp * .8f : kUp * .06f, i ? Vec3(0, 0, .07f) : Vec3(0, 0, .8f), kIron);
    block(m, Vec3(0, 2.95f, -.2f), Vec3(.45f, 0, 0), kUp * .28f, Vec3(0, 0, 1.0f), paint * .8f);
    rod(m, Vec3(0, 3.1f, 0), Vec3(0, 3.65f, 0), .09f, .09f, kIron, 8);
    for (float x : { -1.05f, 1.05f }) {
        rod(m, Vec3(x, .12f, -1.6f), Vec3(x, .12f, 2.0f), .05f, .05f, kIron, 6);
        rod(m, Vec3(x, .12f, 2.0f), Vec3(x, .38f, 2.5f), .05f, .05f, kIron, 6);
        for (float z : { -.8f, 1.2f }) rod(m, Vec3(x, .12f, z), Vec3(x * .6f, .95f, z), .04f, .04f, kIron, 6);
    }
    lantern(p, Vec3(0, .45f, .4f), Vec3(.8f, .05f, .04f));
    lantern(p, Vec3(0, 3.65f, -6.8f), Vec3(.8f, .78f, .7f));
    return p;
}
NyPart rotor() {
    NyPart p;
    SimpleMeshData& m = p.of(NySkin::Metal);
    lathe(m, Vec3(0, 3.6f, 0), { { .2f, 0 }, { .2f, .16f }, { 0, .22f } }, kIron, 8);
    for (int i = 0; i < 4; ++i) {
        const Vec3 f = heading(HALF_PI * (float)i);
        block(m, Vec3(0, 3.7f, 0) + f * 2.65f, cross(kUp, f) * .14f, kUp * .015f, f * 2.5f, Vec3(.08f, .08f, .085f));
    }
    return p;
}
NyPart gullBody() {
    NyPart p;
    SimpleMeshData& m = p.of(NySkin::Plaster);
    ball(m, Vec3(), Vec3(.075f, .07f, .21f), kWhite, 5, 6);
    ball(m, Vec3(0, .035f, .21f), Vec3(.042f, .042f, .055f), kWhite, 4, 6);
    rod(m, Vec3(0, .03f, .25f), Vec3(0, .02f, .32f), .014f, .004f, Vec3(.6f, .38f, .05f), 4);
    block(m, Vec3(0, .01f, -.25f), Vec3(.05f, 0, 0), kUp * .006f, Vec3(0, 0, .08f), kWhite);
    return p;
}
NyPart gullWing(float side) {
    // From the shoulder out: grey above, white below, a black tip.
    NyPart p;
    SimpleMeshData& m = p.of(NySkin::Plaster);
    const float x[4] = { .05f, .30f, .56f, .70f }, fwd[4] = { .10f, .15f, .05f, -.07f }, back[4] = { -.09f, -.04f, -.08f, -.11f }, y[4] = { 0, .05f, .03f, .0f };
    for (int i = 0; i < 3; ++i)
        for (float up : { 1.0f, -1.0f })
            facing(m, kUp * up, Vec3(side * x[i], y[i] + .006f * up, fwd[i]), Vec3(side * x[i + 1], y[i + 1] + .006f * up, fwd[i + 1]),
                   Vec3(side * x[i + 1], y[i + 1] + .006f * up, back[i + 1]), Vec3(side * x[i], y[i] + .006f * up, back[i]),
                   i == 2 ? Vec3(.04f, .04f, .045f) : up > 0 ? Vec3(.40f, .43f, .46f) : kWhite);
    return p;
}
NyPart buoy(bool red) {
    NyPart p;
    SimpleMeshData& m = p.of(NySkin::Metal);
    const Vec3 c = red ? Vec3(.46f, .05f, .04f) : Vec3(.03f, .22f, .10f);
    lathe(m, Vec3(), { { .8f, -.9f }, { 1.25f, -.6f }, { 1.25f, .55f }, { .9f, .75f }, { 0, .8f } }, c, 14);
    for (int i = 0; i < 4; ++i) {
        const Vec3 a = heading(HALF_PI * (float)i + .4f), b = heading(HALF_PI * (float)(i + 1) + .4f);
        beam(m, a * .8f + kUp * .7f, a * .28f + kUp * 3.2f, .04f, c);
        beam(m, a * .55f + kUp * 1.95f, b * .55f + kUp * 1.95f, .03f, c);
        // Day marks: a square can to port, a pointed nun to starboard.
        if (red) tri(m, a + b + kUp * .4f, a * .62f + kUp * 1.95f, b * .62f + kUp * 1.95f, kUp * 3.3f, c);
        else facing(m, a + b, a * .5f + kUp * 2.0f, b * .5f + kUp * 2.0f, b * .5f + kUp * 3.1f, a * .5f + kUp * 3.1f, c);
    }
    lathe(m, kUp * 3.15f, { { .3f, 0 }, { .3f, .08f }, { 0, .1f } }, kIron, 8);
    lantern(p, kUp * 3.25f, red ? Vec3(.85f, .05f, .03f) : Vec3(.05f, .70f, .20f), .15f);
    return p;
}
NyPart wake(float len, float beam_) {
    // Two low ridges of broken water opening from the bow, and the churned lane astern.
    NyPart p;
    SimpleMeshData& m = p.of(NySkin::Plaster);
    const Vec3 foam(.50f, .55f, .55f);
    const int n = 8;
    auto ridge = [&](float x0, float x1, float z0, float z1, float high, float wide) {
        for (int i = 0; i < n; ++i) {
            const float a = (float)i / n, b = (float)(i + 1) / n;
            auto h = [&](float t) { return high * std::sin(PI * std::min(t * 2.5f + .06f, 1.0f - .5f * t)) * (1.0f - t); };
            const Vec3 p0(lerpf(x0, x1, a), 0, lerpf(z0, z1, a)), p1(lerpf(x0, x1, b), 0, lerpf(z0, z1, b));
            const float w0 = wide * (.4f + a), w1 = wide * (.4f + b);
            for (float s : { -1.0f, 1.0f })
                facing(m, Vec3(s * high, wide, 0), p0 + kUp * h(a), p1 + kUp * h(b), p1 + Vec3(s * w1, -.15f, 0), p0 + Vec3(s * w0, -.15f, 0), foam * (.75f + .25f * (1 - a)));
        }
    };
    const float hz = .5f * len, hx = .5f * beam_;
    for (float s : { -1.0f, 1.0f }) ridge(s * hx * .55f, s * (hx + len * .28f), hz * .86f, -hz * 1.35f, .38f, .55f);
    ridge(0, 0, -hz * .98f, -hz * 1.9f, .24f, hx * .55f);
    return p;
}
}
} // namespace pm
