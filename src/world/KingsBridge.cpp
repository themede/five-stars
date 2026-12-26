// The bridge's second reach: masonry piers from the rock, then one steel arch over
// the channel, its deck hung from it and going down inside. And the memorial arch
// that stands over the parkway where the bridge lets go of the traffic.
#include "KingsKit.h"

namespace pm {
namespace kingspart {
namespace {
constexpr float kFrom = 1718.0f, kTo = 1898.0f, kMid = 0.5f * (kFrom + kTo), kHalf = 0.5f * (kTo - kFrom);
constexpr float kRib = 14.0f;                    // from the centre line: past three lanes and a parapet
constexpr float kSpring = 5.0f, kCrown = 58.0f;
const Vec3 kGreen(.16f, .29f, .26f);             // verdigris, over red lead where it is thin

float ribY(float x, float deep) {                // the lower chord; the upper is `deep` above it
    const float t = (x - kMid) / kHalf;
    return kSpring + (kCrown - kSpring) * (1.0f - t * t) + deep * (0.72f + 0.28f * t * t);
}
}

void bridge(const NewYork& city, NyDetail& out) {
    NyPart steel, stone;
    SimpleMeshData& m = steel.of(NySkin::RivetPlate);
    SimpleMeshData& s = stone.of(NySkin::Stone);
    auto deckAt = [&](float x) {
        DeckHit h;
        return city.decks().below(x, ny::kCrossZ + 5.0f, 60.0f, h) ? h.y : 0.0f;
    };
    const int panels = 20;
    const float step = 2.0f * kHalf / (float)panels;
    for (float side : { -1.0f, 1.0f }) {
        const float z = ny::kCrossZ + side * kRib;
        auto low = [&](int i) { const float x = kFrom + step * (float)i; return Vec3(x, ribY(x, 0), z); };
        auto top = [&](int i) { const float x = kFrom + step * (float)i; return Vec3(x, ribY(x, 7.5f), z); };
        for (int i = 0; i < panels; ++i) {
            beam(m, low(i), low(i + 1), .62f, kGreen);
            beam(m, top(i), top(i + 1), .62f, kGreen);
            beam(m, low(i), top(i), .30f, kGreen * .9f);
            // The web leans towards the crown on both halves, as an arch's does.
            if (i < panels / 2) beam(m, low(i), top(i + 1), .26f, kGreen * .9f);
            else beam(m, top(i), low(i + 1), .26f, kGreen * .9f);
            const Vec3 a = low(i);
            const float d = deckAt(a.x);
            if (i > 0 && a.y > d + 2.0f)                               // hangers, in pairs
                for (float e : { -.35f, .35f }) rod(m, Vec3(a.x + e, a.y - .4f, z), Vec3(a.x + e, d - 1.6f, z), .06f, .06f, kGreen * .7f, 5);
            else if (i > 0) beam(m, Vec3(a.x, a.y, z), Vec3(a.x, d - 1.6f, z), .34f, kGreen);
        }
        // Stiffening girder along the deck's edge, under the parapet.
        for (int i = 0; i < panels; ++i) {
            const float x0 = kFrom + step * (float)i, x1 = x0 + step, a = deckAt(x0) - 1.1f, b = deckAt(x1) - 1.1f, g = z - side * 1.2f;
            beam(m, Vec3(x0, a, g), Vec3(x1, b, g), .18f, kGreen);
            beam(m, Vec3(x0, a - 2.4f, g), Vec3(x1, b - 2.4f, g), .22f, kGreen);
            beam(m, Vec3(x0, a, g), Vec3(.5f * (x0 + x1), .5f * (a + b) - 2.4f, g), .11f, kGreen);
            beam(m, Vec3(.5f * (x0 + x1), .5f * (a + b) - 2.4f, g), Vec3(x1, b, g), .11f, kGreen);
        }
    }
    for (int i = 0; i <= panels; ++i) {
        const float x = kFrom + step * (float)i, y = ribY(x, 0), d = deckAt(x);
        const Vec3 l(x, 0, ny::kCrossZ - kRib), r(x, 0, ny::kCrossZ + kRib);
        beam(m, l + kUp * (d - 1.7f), r + kUp * (d - 1.7f), .42f, kGreen * .85f);          // floor beams
        if (y < d + 7.0f) continue;                                                        // room for a lorry first
        beam(m, l + kUp * y, r + kUp * y, .34f, kGreen);
        const float y1 = ribY(x, 7.5f);
        beam(m, l + kUp * y1, r + kUp * y1, .34f, kGreen);
        if (i < panels && ribY(x + step, 0) > deckAt(x + step) + 7.0f) {                   // laced between the ribs
            const float n = ribY(x + step, 7.5f);
            beam(m, l + kUp * y1, r + Vec3(step, n, 0), .20f, kGreen * .9f);
            beam(m, r + kUp * y1, l + Vec3(step, n, 0), .20f, kGreen * .9f);
        }
    }
    // A red light on the crown, white ones along it.
    for (float side : { -1.0f, 1.0f })
        for (int i = 2; i < panels - 1; i += 2) {
            const float x = kFrom + step * (float)i;
            ball(steel.glow, Vec3(x, ribY(x, 7.5f) + 1.0f, ny::kCrossZ + side * kRib), Vec3(.26f, .26f, .26f), i == panels / 2 ? Vec3(.85f, .05f, .03f) : Vec3(.62f, .68f, .74f), 4, 6);
        }

    // Abutments: stone towers either side of the road with a balcony to look from.
    for (float x : { kFrom - 3.0f, kTo + 5.0f }) {
        const float d = deckAt(x), foot = x < kings::kBankX ? -13.0f : -.1f;
        for (float side : { -1.0f, 1.0f }) {
            const Vec3 c(x, 0, ny::kCrossZ + side * (kRib + .9f));
            auto tier = [&](float y0, float y1, float hx, float hz, const Vec3& col) {
                box(s, Vec3(c.x, .5f * (y0 + y1), c.z), Vec3(hx, .5f * (y1 - y0), hz), col);
            };
            tier(foot, 2.0f, 5.4f, 2.05f, kGranite * .8f);
            tier(2.0f, d + 6.0f, 4.4f, 1.75f, kGranite);
            tier(d + 6.0f, d + 6.7f, 4.9f, 2.0f, kLime);
            tier(d + 6.7f, d + 11.0f, 3.2f, 1.6f, kGranite);
            tier(d + 11.0f, d + 11.6f, 3.7f, 1.95f, kLime);
            hip(m, Vec3(c.x, d + 11.6f, c.z), 3.2f, 1.6f, 1.8f, .1f, Vec3(.20f, .33f, .28f));
            for (float e : { -1.4f, 1.4f }) {                          // tall blind slots
                const Side f(c + Vec3(e, 0, 0), Vec3(0, 0, side));
                f.sheet(s, -.55f, .55f, d + 1.0f, d + 5.0f, 1.77f, kGranite * .45f);
            }
            out.solid(Vec3(c.x, .5f * (foot + d + 11.0f), c.z), Vec3(4.4f, .5f * (d + 11.0f - foot), 1.75f));
            ball(stone.glow, Vec3(c.x, d + 14.0f, c.z), Vec3(.3f, .3f, .3f), kWarm * .8f, 5, 8);
        }
    }
    // Between the rock and the arch the road stands on masonry piers, cutwaters to the stream.
    for (float x : { 1590.0f, 1652.0f }) {
        const float y = deckAt(x) - 1.3f;
        std::vector<Vec3> o{ Vec3(x - 2.8f, 0, 240 - 8.5f), Vec3(x, 0, 240 - 12), Vec3(x + 2.8f, 0, 240 - 8.5f), Vec3(x + 2.8f, 0, 240 + 8.5f), Vec3(x, 0, 240 + 12), Vec3(x - 2.8f, 0, 240 + 8.5f) };
        prism(s, o, -13.0f, 3.0f, kGranite * .8f);
        box(s, Vec3(x, .5f * (y + 3.0f), 240), Vec3(2.0f, .5f * (y - 3.0f), 8.3f), kGranite);
        box(s, Vec3(x, y - .45f, 240), Vec3(2.6f, .45f, 9.0f), kLime);
        out.solid(Vec3(x, -3.0f, 240), Vec3(2.6f, 6.0f, 9.5f));
        out.solid(Vec3(x, .5f * (y + 3.0f), 240), Vec3(2.0f, .5f * (y - 3.0f), 8.3f));
    }
    // Plate girders from pier to pier.
    const float at[4] = { 1552.0f, 1590.0f, 1652.0f, 1715.0f };
    for (int i = 0; i < 3; ++i)
        for (float z : { -7.5f, -2.5f, 2.5f, 7.5f })
            for (float x = at[i]; x < at[i + 1] - .1f; x += (at[i + 1] - at[i]) / 4.0f) {
                const float x1 = x + (at[i + 1] - at[i]) / 4.0f, a = deckAt(x) - 1.0f, b = deckAt(x1) - 1.0f;
                for (float o : { -.14f, .14f })
                    facing(m, Vec3(0, 0, o), Vec3(x, a - 1.5f, 240 + z + o), Vec3(x1, b - 1.5f, 240 + z + o), Vec3(x1, b, 240 + z + o), Vec3(x, a, 240 + z + o), kGreen * .8f);
                facing(m, -kUp, Vec3(x, a - 1.5f, 240 + z - .35f), Vec3(x1, b - 1.5f, 240 + z - .35f), Vec3(x1, b - 1.5f, 240 + z + .35f), Vec3(x, a - 1.5f, 240 + z + .35f), kGreen * .7f);
            }
    out.parts.push_back(std::move(steel));
    out.parts.push_back(std::move(stone));
}

// Three openings: one over each roadway of the parkway and a low one over the walk
// between them. The piers stand in the strip of trees and on the pavements.
void memorialArch(NyDetail& out) {
    const float X = kings::kAvenueX[kings::kParkway], Z = 194.0f, D = 2.6f;
    NyPart big, fine;
    fine.range = 260.0f;
    SimpleMeshData& s = big.of(NySkin::Stone);
    SimpleMeshData& f = fine.of(NySkin::Stone);
    struct Pier { float c, half; };
    const Pier piers[4] = { { -13.4f, 2.0f }, { -2.55f, 1.15f }, { 2.55f, 1.15f }, { 13.4f, 2.0f } };
    const float spring = 7.0f, top = 13.6f;
    for (const Pier& p : piers) {
        box(s, Vec3(X + p.c, .5f, Z), Vec3(p.half + .18f, .5f, D + .18f), kGranite);
        box(s, Vec3(X + p.c, .5f * (1 + spring), Z), Vec3(p.half, .5f * (spring - 1), D), kLime);
        out.solid(Vec3(X + p.c, .5f * top, Z), Vec3(p.half, .5f * top, D));
    }
    // The arches, ring by ring, and the wall over them as a fan of strips.
    auto opening = [&](float x0, float x1, float from, float over) {
        const float r = .5f * (x1 - x0), c = .5f * (x0 + x1);
        const int n = 14;
        for (int i = 0; i < n; ++i) {
            const float a0 = PI * (float)i / (float)n, a1 = PI * (float)(i + 1) / (float)n;
            const Vec3 p(X + c - r * std::cos(a0), from + r * std::sin(a0), Z), q(X + c - r * std::cos(a1), from + r * std::sin(a1), Z);
            const Vec3 d(0, 0, D);
            facing(s, Vec3(X + c, from, Z) - (p + q) * .5f, p - d, q - d, q + d, p + d, kLime * .8f);
            for (float k : { -1.0f, 1.0f }) {
                facing(s, d * k, p + d * k, q + d * k, Vec3(q.x, over, Z + D * k), Vec3(p.x, over, Z + D * k), kLime);
                // Voussoirs stand a hand proud of the wall, the keystone more.
                const Vec3 o0 = (p - Vec3(X + c, from, Z)) * (1 + .55f / r), o1 = (q - Vec3(X + c, from, Z)) * (1 + .55f / r), m0(X + c, from, Z);
                const Vec3 e(0, 0, (D + (i == n / 2 || i == n / 2 - 1 ? .20f : .09f)) * k);
                facing(f, d * k, p + e, q + e, m0 + o1 + e, m0 + o0 + e, kLime * (i & 1 ? 1.0f : .9f));
                facing(f, o0 + o1, m0 + o0 + e, m0 + o1 + e, m0 + o1 + d * k, m0 + o0 + d * k, kLime * .85f);
            }
        }
    };
    opening(-11.4f, -3.7f, spring, top);
    opening(3.7f, 11.4f, spring, top);
    opening(-1.4f, 1.4f, 3.4f, spring);
    box(s, Vec3(X, .5f * (spring + top), Z), Vec3(1.4f, .5f * (top - spring), D), kLime);
    for (const Pier& p : piers) box(s, Vec3(X + p.c, .5f * (spring + top), Z), Vec3(p.half, .5f * (top - spring), D), kLime);
    out.solid(Vec3(X, 15.6f, Z), Vec3(15.4f, 2.1f, D));
    // Entablature, attic, and a stepped crown.
    auto band = [&](float y, float h, float grow, const Vec3& col) { box(s, Vec3(X, y + h, Z), Vec3(15.4f + grow, h, D + grow), col); };
    band(top, .35f, .25f, kLime); band(top + .7f, .55f, .05f, kLime * .92f); band(top + 1.8f, .22f, .65f, kLime); band(top + 2.2f, 1.75f, -.3f, kLime * .97f);
    band(top + 5.7f, .20f, .1f, kLime);
    box(s, Vec3(X, top + 6.9f, Z), Vec3(7.5f, .8f, 2.0f), kLime * .95f);
    for (float x = -15.2f; x <= 15.2f; x += .8f) for (float k : { -1.0f, 1.0f }) box(f, Vec3(X + x, top + 1.68f, Z + k * (D + .38f)), Vec3(.17f, .12f, .20f), kLime);
    for (float k : { -1.0f, 1.0f }) {
        text(fine.of(NySkin::Ironwork), Vec3(X, top + 3.4f, Z + k * (D - .22f)), Vec3(0, 0, k), .95f, "TO THOSE WHO CROSSED THE WATER", kIron, .03f);
        for (const Pier& p : piers) {                                  // columns on pedestals before each pier, a shield above
            const float z = Z + k * (D + .55f), r = p.half > 1.5f ? .42f : .30f;
            box(f, Vec3(X + p.c, 1.0f, z), Vec3(r + .18f, 1.0f, .5f), kLime * .9f);
            lathe(f, Vec3(X + p.c, 2.0f, z), { { r * 1.3f, 0 }, { r * 1.3f, .15f }, { r, .35f }, { r * .84f, 9.6f }, { r * 1.35f, 10.5f }, { r * 1.35f, 10.8f } }, kLime, 14);
            box(f, Vec3(X + p.c, 13.2f, z), Vec3(r + .2f, .42f, .52f), kLime * .95f);
            if (p.half > 1.5f) out.solid(Vec3(X + p.c, 1.0f, z), Vec3(r + .18f, 1.0f, .5f));
        }
    }
    // A chariot of the river: four horses abreast and a figure standing with a lantern.
    SimpleMeshData& b = fine.of(NySkin::Metal);
    const Vec3 bronze(.17f, .30f, .25f);
    const float y = top + 7.7f;
    for (int i = 0; i < 4; ++i) {
        const Vec3 h(X - 3.3f + 2.2f * (float)i, y, Z - .6f - .3f * (float)(i % 3));
        ball(b, h + Vec3(0, 1.75f, 0), Vec3(.42f, .50f, 1.05f), bronze, 6, 8);
        rod(b, h + Vec3(0, 1.95f, -.75f), h + Vec3(0, 3.0f, -1.45f), .30f, .19f, bronze, 7);
        ball(b, h + Vec3(0, 3.0f, -1.75f), Vec3(.17f, .20f, .42f), bronze, 5, 6);
        for (float s2 : { -.22f, .22f }) {
            rod(b, h + Vec3(s2, 1.5f, .75f), h + Vec3(s2, 0, .85f), .15f, .08f, bronze, 5);
            const float up = (i & 1) == (s2 > 0) ? .9f : .1f;          // one foreleg lifted
            rod(b, h + Vec3(s2, 1.5f, -.75f), h + Vec3(s2, .75f + .3f * up, -1.15f - .3f * up), .14f, .09f, bronze, 5);
            rod(b, h + Vec3(s2, .75f + .3f * up, -1.15f - .3f * up), h + Vec3(s2, up * .5f, -1.0f - .2f * up), .09f, .07f, bronze, 5);
        }
        rod(b, h + Vec3(0, 1.9f, 1.0f), h + Vec3(0, .7f, 1.35f), .13f, .03f, bronze, 5);
    }
    box(b, Vec3(X, y + .9f, Z + 1.35f), Vec3(1.3f, .55f, .55f), bronze);
    for (float s2 : { -1.45f, 1.45f }) rod(b, Vec3(X + s2 - .08f, y + .75f, Z + 1.3f), Vec3(X + s2 + .08f, y + .75f, Z + 1.3f), .72f, .72f, bronze * .8f, 14);
    lathe(b, Vec3(X, y + 1.4f, Z + 1.35f), { { .55f, 0 }, { .36f, 1.2f }, { .42f, 1.7f }, { .14f, 2.05f }, { .20f, 2.25f }, { 0, 2.55f } }, bronze, 10);
    rod(b, Vec3(X + .3f, y + 3.0f, Z + 1.35f), Vec3(X + .75f, y + 4.4f, Z + 1.1f), .10f, .07f, bronze, 6);
    ball(fine.glow, Vec3(X + .78f, y + 4.6f, Z + 1.1f), Vec3(.18f, .22f, .18f), kWarm * .85f, 5, 8);
    out.parts.push_back(std::move(big));
    out.parts.push_back(std::move(fine));
}
}
} // namespace pm
