// The museum ship: a three masted barque, eighty odd metres of iron hull, square
// rigged on the fore and main and fore-and-aft on the mizzen. Her sails are furled.
#include "NyHarbourPiers.h"
#include "NyHarbourBoats.h"

namespace pm {
namespace nyharbour {
namespace {
const Vec3 kSpar(.46f, .29f, .13f), kCanvas(.60f, .56f, .46f), kRig(.045f, .04f, .035f), kOchre(.50f, .33f, .12f);

struct Mast { float z, high; int yards; };

void mast(NyPart& p, NyPart& fine, const Mast& k, const Hull& h) {
    SimpleMeshData& w = p.of(NySkin::Wood);
    SimpleMeshData& r = fine.of(NySkin::Wood);
    const float y0 = 1.6f, lowTop = k.high * .40f, midTop = k.high * .70f;
    const Vec3 at(0, 0, k.z);
    rod(w, at + kUp * y0, at + kUp * (lowTop + 1.5f), .40f, .33f, kSpar, 12);
    rod(w, at + Vec3(0, lowTop - 1.0f, .42f), at + Vec3(0, midTop + 1.0f, .42f), .27f, .20f, kSpar, 10);
    rod(w, at + Vec3(0, midTop - .8f, .2f), at + Vec3(0, k.high, .2f), .17f, .07f, kSpar, 8);
    ball(p.of(NySkin::Metal), at + Vec3(0, k.high, .2f), Vec3(.16f, .10f, .16f), Vec3(.6f, .45f, .12f), 4, 8);
    box(w, at + kUp * lowTop, Vec3(1.7f, .06f, 1.1f), kSpar * .8f);                       // the top
    box(w, at + kUp * midTop, Vec3(1.1f, .05f, .5f), kSpar * .8f);
    // Shrouds with their ratlines, both sides, then the topmast's.
    const float rail = h.sheerAt(k.z / (.5f * h.len));
    const float wide = h.halfAt(k.z / (.5f * h.len)) + .10f;
    for (float s : { -1.0f, 1.0f }) {
        const int n = 6;
        Vec3 foot[6], head[6];
        for (int i = 0; i < n; ++i) {
            foot[i] = at + Vec3(s * wide, rail, -.4f - .85f * (float)i);
            head[i] = at + Vec3(s * .35f, lowTop - .3f, -.05f - .08f * (float)i);
            beam(r, foot[i], head[i], .022f, kRig);
            lathe(r, foot[i], { { .09f, 0 }, { .11f, .12f }, { .09f, .24f }, { 0, .24f } }, kRig, 6);
        }
        for (float t = .07f; t < .90f; t += .045f) beam(r, lerp(foot[0], head[0], t), lerp(foot[n - 1], head[n - 1], t), .012f, kRig);
        const Vec3 a0 = at + Vec3(s * 1.65f, lowTop, -.9f), a1 = at + Vec3(s * 1.65f, lowTop, .5f), b = at + Vec3(s * .2f, midTop, .2f);
        for (int i = 0; i < 4; ++i) beam(r, lerp(a0, a1, (float)i / 3), b + Vec3(0, 0, .05f * (float)i), .018f, kRig);
        for (float t = .08f; t < .9f; t += .07f) beam(r, lerp(a0, b, t), lerp(a1, b, t), .011f, kRig);
        beam(r, at + Vec3(s * wide, rail, -5.4f), at + Vec3(0, k.high - 1, .2f), .018f, kRig);
    }
    // Yards, each with its sail rolled along the top of it and the footrope below.
    for (int i = 0; i < k.yards; ++i) {
        const float t = (float)i / (float)std::max(1, k.yards - 1), y = lerpf(lowTop * .90f, k.high * .93f, t), half = lerpf(11.0f, 5.2f, t);
        const Vec3 c = at + Vec3(0, y, .85f - .35f * t);
        for (float s : { -1.0f, 1.0f }) {
            rod(w, c, c + Vec3(s * half, 0, 0), lerpf(.24f, .13f, t), .07f, kSpar, 8);
            const Vec3 roll = c + Vec3(0, lerpf(.36f, .20f, t), .12f);
            rod(p.of(NySkin::Plaster), roll, roll + Vec3(s * half * .92f, -.08f, 0), lerpf(.30f, .18f, t), lerpf(.13f, .08f, t), kCanvas, 7);
            for (float e = .15f; e < .9f; e += .125f) block(r, roll + Vec3(s * half * e, -.02f, 0), Vec3(.04f, 0, 0), kUp * lerpf(.32f, .20f, t), Vec3(0, 0, lerpf(.31f, .19f, t)), kRig * 2);
            beam(r, c + Vec3(s * half * .97f, 0, 0), at + Vec3(0, y + lerpf(4.0f, 2.0f, t), .3f), .014f, kRig);        // lift
            beam(r, c + Vec3(s * .5f, -.75f, -.1f), c + Vec3(s * half * .5f, -.95f, -.1f), .012f, kRig);
            beam(r, c + Vec3(s * half * .5f, -.95f, -.1f), c + Vec3(s * half * .95f, -.1f, 0), .012f, kRig);
        }
    }
}
}

void buildMuseumShip(Quay& q, const Vec3& mid) {
    NyPart p, fine;
    fine.range = 260.0f;
    Hull h{ 84, 11.6f, 3.4f, 4.5f, 3.2f, 4.0f };
    h.fullBow = 3.0f; h.fullStern = 3.4f; h.transom = .42f; h.rake = 2.6f; h.bulwark = 1.1f;
    h.side = kBlack * 1.2f; h.deck = Vec3(.43f, .32f, .20f);
    hull(p, h, 24);
    SimpleMeshData& m = p.of(NySkin::Metal);
    SimpleMeshData& w = p.of(NySkin::Wood);
    SimpleMeshData& s1 = fine.of(NySkin::Metal);
    // A white strake with painted ports, and a gilt line over it.
    for (int i = 0; i < 26; ++i) {
        const float a = -.90f + 1.76f * (float)i / 26, b = -.90f + 1.76f * (float)(i + 1) / 26;
        for (float s : { -1.0f, 1.0f }) {
            auto at = [&](float t, float y, float off) { return Vec3(s * (h.halfAt(t) + off), h.sheerAt(t) - y, t * 42 + 2.6f * std::pow(std::max(t, 0.0f), 4.0f)); };
            facing(m, Vec3(s, 0, 0), at(a, 1.50f, .03f), at(b, 1.50f, .03f), at(b, .72f, .03f), at(a, .72f, .03f), kWhite);
            facing(m, Vec3(s, 0, 0), lerp(at(a, 1.36f, .06f), at(b, 1.36f, .06f), .3f), lerp(at(a, 1.36f, .06f), at(b, 1.36f, .06f), .7f),
                   lerp(at(a, .86f, .06f), at(b, .86f, .06f), .7f), lerp(at(a, .86f, .06f), at(b, .86f, .06f), .3f), kBlack);
            beam(w, at(a, -.03f, 0), at(b, -.03f, 0), .12f, kSpar * .8f);
        }
    }
    // Deckhouses, hatches, the wheel, skylights, boats on skids.
    const float deck = 2.1f;                                          // over the water, amidships
    struct House { float z, hx, hz, high; };
    const House houses[3] = { { 15.0f, 2.3f, 4.2f, 2.3f }, { -13.0f, 2.1f, 3.4f, 2.2f }, { -28.5f, 2.6f, 3.2f, 2.1f } };
    auto deckAt = [&](float z) { return h.sheerAt(z / 42) - h.bulwark; };
    auto world = [&](const Vec3& v) { return mid + Vec3(v.z, v.y, -v.x); };
    auto solid = [&](const Vec3& c, const Vec3& half) { q.d.solid(world(c), Vec3(half.z, half.y, half.x), Surface::Wood); };
    for (const House& k : houses) {
        cabin(p, Vec3(0, deckAt(k.z) - .03f, k.z), Vec3(k.hx, .5f * k.high, k.hz), Vec3(.60f, .55f, .43f), Vec3(.14f, .20f, .18f), 1.1f, 1.75f, 1.5f, true);
        solid(Vec3(0, deckAt(k.z) + .5f * k.high, k.z), Vec3(k.hx, .5f * k.high, k.hz));
        for (float x : { -1.0f, 1.0f }) box(w, Vec3(x * (k.hx + .02f), deckAt(k.z) + .95f, k.z - k.hz + .8f), Vec3(.03f, .92f, .38f), kSpar * .6f);
    }
    for (float z : { 7.2f, -21.0f }) {
        box(w, Vec3(0, deckAt(z) + .35f, z), Vec3(1.9f, .38f, 2.2f), kSpar * .7f);
        box(fine.of(NySkin::Plaster), Vec3(0, deckAt(z) + .76f, z), Vec3(1.8f, .04f, 2.1f), Vec3(.20f, .22f, .17f));
        solid(Vec3(0, deckAt(z) + .37f, z), Vec3(1.9f, .40f, 2.2f));
    }
    {
        const Vec3 c(0, deckAt(-35.0f), -35.0f);
        for (int i = 0; i < 8; ++i) { const Vec3 a(std::cos(TWO_PI * i / 8.0f), std::sin(TWO_PI * i / 8.0f), 0); beam(s1, c + kUp * 1.05f, c + kUp * 1.05f + a * .95f, .025f, kSpar); }
        for (int i = 0; i < 16; ++i) {
            auto a = [&](int k) { return c + kUp * 1.05f + Vec3(std::cos(TWO_PI * k / 16.0f), std::sin(TWO_PI * k / 16.0f), 0) * .74f; };
            beam(s1, a(i), a(i + 1), .035f, kSpar);
        }
        box(w, c + Vec3(0, .5f, -.4f), Vec3(.35f, .55f, .3f), kSpar * .7f);
        solid(c + kUp * .55f, Vec3(.5f, .55f, .5f));
        lathe(s1, c + Vec3(0, 0, 1.4f), { { .22f, 0 }, { .16f, .5f }, { .16f, .95f }, { .24f, 1.0f }, { .18f, 1.25f }, { 0, 1.32f } }, Vec3(.55f, .40f, .13f), 10);
    }
    for (float s : { -1.0f, 1.0f }) append(p, skiff(kWhite), pose(Vec3(s * 1.15f, deckAt(15) + 2.75f, 15.0f), 0, 0, 0, 1.5f));
    // The anchor windlass, catheads and an anchor each side.
    rod(s1, Vec3(-1.6f, deckAt(33) + .6f, 33), Vec3(1.6f, deckAt(33) + .6f, 33), .38f, .38f, kBlack * 1.6f, 10);
    solid(Vec3(0, deckAt(33) + .5f, 33), Vec3(1.7f, .5f, .5f));
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 a(s * 4.6f, 3.0f, 37.4f);
        beam(s1, a, a - kUp * 2.0f, .09f, kBlack);
        beam(s1, a - kUp * 2.0f + Vec3(0, 0, -.8f), a - kUp * 1.9f + Vec3(0, 0, .8f), .09f, kBlack);
        beam(s1, a + Vec3(0, -.3f, -.7f), a + Vec3(0, -.3f, .7f), .06f, kBlack);
    }
    text(m, Vec3(0, 2.75f, -42.06f), Vec3(0, 0, -1), .42f, "MERIDIAN", Vec3(.62f, .46f, .14f));
    // Masts, bowsprit, the stays with furled headsails, the mizzen's gaff and boom.
    const Mast masts[3] = { { 24.0f, 40.0f, 5 }, { -4.0f, 43.0f, 5 }, { -23.8f, 34.0f, 0 } };
    for (const Mast& k : masts) {
        mast(p, fine, k, h);
        solid(Vec3(0, deckAt(k.z) + 1.5f, k.z), Vec3(.42f, 1.5f, .42f));
    }
    const Vec3 tip(0, 9.0f, 58.0f);
    rod(w, Vec3(0, 3.9f, 40.5f), tip, .36f, .12f, kSpar, 10);
    SimpleMeshData& r = fine.of(NySkin::Wood);
    for (int i = 0; i < 4; ++i) {
        const Vec3 a = lerp(Vec3(0, 4.6f, 43), tip, .25f + .25f * (float)i), b(0, 15.0f + 7.6f * (float)i, 24.4f);
        beam(r, a, b, .02f, kRig);
        rod(fine.of(NySkin::Plaster), a, lerp(a, b, .30f), .20f, .06f, kCanvas, 6);
    }
    beam(r, tip, Vec3(0, .9f, 43.2f), .03f, kRig);
    beam(r, Vec3(0, 16, -3.6f), Vec3(0, deckAt(20) + .5f, 21), .02f, kRig);
    beam(r, Vec3(0, 29, -3.6f), Vec3(0, 16.5f, 24.0f), .02f, kRig);
    beam(r, Vec3(0, 42, -3.7f), Vec3(0, 28, 24.2f), .02f, kRig);
    beam(r, Vec3(0, 13, -23.4f), Vec3(0, deckAt(-6) + .5f, -6), .02f, kRig);
    beam(r, Vec3(0, 33, -23.6f), Vec3(0, 17, -4.0f), .02f, kRig);
    beam(r, Vec3(0, 33.5f, -23.7f), Vec3(0, 3.9f, -41.5f), .02f, kRig);
    rod(w, Vec3(0, 5.0f, -24.4f), Vec3(0, 5.6f, -38.5f), .20f, .11f, kSpar, 8);
    rod(w, Vec3(0, 12.0f, -24.4f), Vec3(0, 17.5f, -33.5f), .16f, .08f, kSpar, 8);
    rod(p.of(NySkin::Plaster), Vec3(0, 5.4f, -24.9f), Vec3(0, 5.95f, -37.5f), .34f, .16f, kCanvas, 7);
    // Bunting from the bowsprit over the trucks, and a string of lights for the evening.
    const Vec3 line[5] = { tip, Vec3(0, 40, 24.2f), Vec3(0, 43, -3.8f), Vec3(0, 34, -23.6f), Vec3(0, 4.6f, -41.0f) };
    static const Vec3 flags[4] = { { .55f, .06f, .05f }, { .68f, .67f, .62f }, { .05f, .12f, .38f }, { .62f, .48f, .06f } };
    for (int i = 0; i < 4; ++i) {
        beam(r, line[i], line[i + 1], .012f, kRig);
        const int n = (int)(length(line[i + 1] - line[i]) / 1.6f);
        for (int k = 1; k < n; ++k) {
            const Vec3 a = lerp(line[i], line[i + 1], (float)k / (float)n);
            if (k % 3 == 0) { lathe(fine.glow, a - kUp * .25f, { { .07f, 0 }, { .09f, .1f }, { 0, .2f } }, Vec3(.85f, .66f, .36f), 5); continue; }
            for (float s : { -1.0f, 1.0f })
                facing(fine.of(NySkin::Plaster), Vec3(s, 0, 0), a + Vec3(s * .004f, 0, -.36f), a + Vec3(s * .004f, 0, .36f), a + Vec3(s * .004f, -.55f, .36f), a + Vec3(s * .004f, -.55f, -.36f), flags[(k + i) % 4]);
        }
    }
    const Mat4 at = pose(mid, HALF_PI);
    NyPart body;
    append(body, p, at);
    NyPart rig;
    append(rig, fine, at);
    rig.range = fine.range;
    // The rigging is in three lengths: a patch with a range has to be small.
    q.d.parts.push_back(std::move(body));
    q.d.parts.push_back(std::move(rig));

    // What there is to stand on: the deck in levels a stride high, and its bulwarks.
    const int kinds = 42;
    float from = -40.0f, level = std::floor(deckAt(from) / .19f);
    for (int i = 1; i <= kinds; ++i) {
        const float z = -40.0f + 80.0f * (float)i / kinds, now = std::floor(deckAt(z) / .19f);
        if (now == level && i < kinds) continue;
        const float a = from, b = i == kinds ? z : z - 80.0f / kinds, c = .5f * (a + b), hz = .5f * (b - a) + .001f;
        const float wide = std::min(h.halfAt(a / 42), h.halfAt(b / 42)), top = std::max((level + .5f) * .19f, deck);
        if (hz > .05f) {
            solid(Vec3(0, .5f * (top - 3.0f), c), Vec3(wide, .5f * (top + 3.0f), hz));
            for (float s : { -1.0f, 1.0f }) solid(Vec3(s * (wide - .08f), top + .5f, c), Vec3(.14f, .6f, hz));
        }
        from = b; level = now;
    }
}
}
} // namespace pm
