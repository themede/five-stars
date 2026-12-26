// QueensBridgeRock.cpp - the islet the Meridian Bridge crosses: a sea wall of rough
// stone, elms, the shell of a fever hospital that shut a lifetime ago with trees
// growing through its floors, a keeper's light at the point, a landing for boats.
#include "QueensKit.h"

namespace pm { namespace queenspart {
void bridgeRock(NyDetail& out);
namespace {
constexpr float kGrass = 1.9f;                       // the top of it
const Vec3 kAshlar(.40f, .39f, .36f), kMoss(.24f, .27f, .19f), kSoot(.26f, .25f, .23f), kIvy(.34f, .52f, .24f);

// A wall in ruin: whole below, with window holes, broken off along a ragged line on top.
// It runs from a to b along x or z; `gate` leaves out the middle bay's lower window down to the ground.
void ruinWall(NyDetail& out, NyPart& p, const Vec3& a, const Vec3& b, const Vec3& face, float high, int bays, uint32_t seed, bool gate) {
    SimpleMeshData& m = p.of(NySkin::Stone);
    const float len = length(b - a), bay = len / (float)bays, storey = 3.7f, th = .32f;
    const Vec3 r = (b - a) * (1 / len);
    auto part = [&](float u0, float u1, float y0, float y1, const Vec3& col, float proud = 0) { if (y1 - y0 > .02f) block(m,
        a + r * (.5f * (u0 + u1)) + kUp * (.5f * (y0 + y1)), r * (.5f * (u1 - u0)), kUp * (.5f * (y1 - y0)), face * (th + proud), col); };
    std::vector<float> top;
    for (int i = 0; i <= bays; ++i) top.push_back(high * pick(seed, .52f, 1.0f));
    for (int i = 0; i < bays; ++i) {
        const float u = bay * (float)i, h = top[(size_t)i], w0 = u + .5f * bay - .62f, w1 = u + .5f * bay + .62f;
        const Vec3 tone = kAshlar * pick(seed, .86f, 1.08f);
        part(u, w0, 0, h, tone); part(w1, u + bay, 0, top[(size_t)i + 1] * .5f + h * .5f, tone * .96f);
        for (int s = 0; (float)s * storey < h; ++s) {
            const float y = storey * (float)s, sill = gate && i == bays / 2 && s == 0 ? 0 : y + 1.1f, head = y + 3.0f;
            part(w0, w1, y, std::min(sill, h), tone * .92f);
            if (head < h) part(w0, w1, head, std::min(y + storey, h), tone);
            if (sill > 0 && sill < h) part(w0 - .15f, w1 + .15f, sill - .16f, sill + .001f, kLime * .8f, .10f);
            if (head + .3f < h) part(w0 - .25f, w1 + .25f, head - .001f, head + .3f, kLime * .8f, .07f);
            if (sill > 0 && head < h && rnd(seed) < .4f) for (float e : { -.3f, .3f }) beam(p.of(NySkin::Wood),
                a + r * (.5f * (w0 + w1) + e) + kUp * sill, a + r * (.5f * (w0 + w1) + e * pick(seed, .3f, 1.4f)) + kUp * head, .04f, kPlank * .6f);
        }
        if (rnd(seed) < .5f) for (int k = 0; k < 10; ++k) { const float e = u + pick(seed, .1f, .9f), y = pick(seed, .5f, h * .85f);
            ball(p.of(NySkin::Grass), a + r * e + kUp * y + face * th, Vec3(std::fabs(r.x) * .5f + std::fabs(face.x) * .16f, .62f,
            std::fabs(r.z) * .5f + std::fabs(face.z) * .16f), kIvy * pick(seed, .8f, 1.2f), 4, 6); }
    }
    const float half = .5f * len, low = high * .5f;
    auto solid = [&](float u0, float u1) { const Vec3 c = a + r * (.5f * (u0 + u1)) + kUp * (.5f * low);
        out.solid(c, Vec3(std::fabs(r.x) * .5f * (u1 - u0) + std::fabs(face.x) * th, .5f * low,
        std::fabs(r.z) * .5f * (u1 - u0) + std::fabs(face.z) * th)); };
    if (gate) { const float g0 = bay * ((float)(bays / 2) + .5f) - .62f; solid(0, g0); solid(g0 + 1.24f, len); }
    else solid(half - half, len);
}
}

void bridgeRock(NyDetail& out) {
    out.parts.emplace_back();
    NyPart always;
    NyPatches fine(80, 420);
    // The shore of it, by a ring of points: long and thin like a ship, blunt at the west end.
    const float x0 = kRockX0 + 2, x1 = kRockX1 - 2, cx = .5f * (x0 + x1), cz = 1240, hx = .5f * (x1 - x0), hz = 33;
    const int n = 44;
    uint32_t seed = seedAt(cx, cz, 5);
    std::vector<Vec3> ring;
    for (int i = 0; i < n; ++i) {
        const float a = TWO_PI * (float)i / n, c = std::cos(a), s = std::sin(a), k = pick(seed, .965f, 1.0f);
        ring.push_back(Vec3(cx + hx * k * (c < 0 ? -1.0f : 1.0f) * std::pow(std::fabs(c), .55f), 0,
            cz + hz * k * (s < 0 ? -1.0f : 1.0f) * std::pow(std::fabs(s), .62f)));
    }
    SimpleMeshData &g = always.of(NySkin::Stone), &lawn = always.of(NySkin::Grass);
    for (int i = 0; i < n; ++i) {
        const Vec3 &a = ring[(size_t)i], &b = ring[(size_t)((i + 1) % n)], mid((a.x + b.x) * .5f, 0, (a.z + b.z) * .5f),
            o = normalizeSafe(mid - Vec3(cx, 0, cz), Vec3(1, 0, 0));
        const float e0 = -13, e1 = -.6f;
        auto up = [](const Vec3& p, float y) { return Vec3(p.x, y, p.z); };
        facing(g, o, up(a, e0), up(b, e0), up(b, e1), up(a, e1), kMoss * .6f);
        for (int k = 0; k < 4; ++k) facing(g, o, up(a, e1 + .72f * (float)k), up(b, e1 + .72f * (float)k), up(b, e1 + .72f * (float)(k + 1)),
            up(a, e1 + .72f * (float)(k + 1)), (k ? kAshlar : kMoss) * pick(seed, .82f, 1.1f));
        const Vec3 ai = lerp(a, Vec3(cx, 0, a.z), 1.1f / std::max(1.2f, std::fabs(a.x - cx))), bi = lerp(b, Vec3(cx, 0, b.z),
            1.1f / std::max(1.2f, std::fabs(b.x - cx)));
        const Vec3 aj(ai.x, 0, cz + (ai.z - cz) * .965f), bj(bi.x, 0, cz + (bi.z - cz) * .965f);
        facing(g, kUp, up(a, e1 + 2.88f), up(b, e1 + 2.88f), up(bj, e1 + 2.88f), up(aj, e1 + 2.88f), kLime * .8f);       // the coping
        facing(g, -o, up(aj, e1 + 2.88f), up(bj, e1 + 2.88f), up(bj, kGrass), up(aj, kGrass), kAshlar);
        tri(lawn, kUp, Vec3(cx, kGrass, cz), up(aj, kGrass), up(bj, kGrass), Vec3(.42f, .52f, .28f));
        if (i % 2) { const Vec3 c = mid + o * pick(seed, .5f, 1.6f); crag(fine.at(c).of(NySkin::Stone), up(c, -1.6f), Vec3(pick(seed, 1.2f, 2.6f),
            pick(seed, 1.6f, 2.8f), pick(seed, 1.0f, 2.0f)), dice(seed, 9999) + 1u, kMoss * 1.3f, 7); }
    }
    out.solid(Vec3(cx, .5f * (kGrass - 13), cz), Vec3(hx * .80f, .5f * (kGrass + 13), hz * .95f)); out.solid(Vec3(cx, .5f * (kGrass - 13), cz),
        Vec3(hx * .95f, .5f * (kGrass + 13), hz * .62f));

    // ---- the hospital: a long shell and two wings, south of the bridge
    const Vec3 o(1476, kGrass, 1217.5f);
    NyPart& w = fine.at(o);
    ruinWall(out, w, o + Vec3(-24, 0, -7), o + Vec3(24, 0, -7), Vec3(0, 0, -1), 12.5f, 13, seedAt(o.x, o.z, 1), true);
    ruinWall(out, w, o + Vec3(-24, 0, 5), o + Vec3(24, 0, 5), Vec3(0, 0, 1), 11.5f, 13, seedAt(o.x, o.z, 2), true);
    for (float e : { -24.0f, -8.0f, 8.0f, 24.0f }) ruinWall(out, w, o + Vec3(e, 0, -6.68f), o + Vec3(e, 0, 4.68f), Vec3(e < 0 ? -1.0f : 1.0f, 0, 0),
        std::fabs(e) > 9 ? 12.0f : 6.8f, 3, seedAt(e, o.z, 3), std::fabs(e) < 9);
    {   // The middle tower keeps its height, and a clock that stopped.
        SimpleMeshData& m = w.of(NySkin::Stone);
        const Vec3 c = o + Vec3(0, 0, -9.6f);
        for (float ex : { -1.0f, 1.0f }) { box(m, c + Vec3(ex * 1.9f, 7.2f, 0), Vec3(.7f, 7.2f, 2.3f), kAshlar);
            out.solid(c + Vec3(ex * 1.9f, 7.2f, 0), Vec3(.7f, 7.2f, 2.3f)); }
        box(m, c + kUp * 9.2f, Vec3(1.2f, 5.0f, 1.9f), kAshlar * .94f); box(m, c + kUp * 14.55f, Vec3(2.9f, .18f, 2.6f), kLime * .8f);
        for (float ex : { -2.3f, -.77f, .77f, 2.3f }) for (float ez : { -2.1f, 2.1f }) box(m, c + Vec3(ex, 15.05f, ez), Vec3(.4f, .34f, .3f),
            kAshlar);
        for (float s : { -1.0f, 1.0f }) { const Vec3 f = c + Vec3(0, 12.0f, s * 1.92f); rod(m, f, f + Vec3(0, 0, s * .06f), 1.05f, 1.05f, kLime, 18);
            beam(w.of(NySkin::Ironwork), f + Vec3(0, 0, s * .09f), f + Vec3(-.35f, .5f, s * .09f), .04f, kIron);
            beam(w.of(NySkin::Ironwork), f + Vec3(0, 0, s * .09f), f + Vec3(.1f, -.8f, s * .09f), .035f, kIron); }
        nykit::text(m, c + Vec3(0, 4.7f, -2.36f), Vec3(0, 0, -1), .42f, "FEVER WARD", kSoot, .04f);
    }
    uint32_t rs = seedAt(o.x, o.z, 9);
    for (int i = 0; i < 70; ++i) { const Vec3 c = o + Vec3(pick(rs, -23, 23), pick(rs, -.1f, .15f), pick(rs, -6, 4));
        const float s = pick(rs, .15f, .5f); block(w.of(i % 4 ? NySkin::Stone : NySkin::Wood), c, heading(pick(rs, 0, 6)) * s,
        Vec3(.2f, 1, 0) * (.4f * s), heading(pick(rs, 0, 6) + 1) * .3f * s, i % 4 ? kAshlar * pick(rs, .7f, 1.1f) : kPlank * .6f); }
    // joists, one fallen in
    for (float x : { -17.0f, -3.0f, 15.0f }) for (int k = 0; k < 4; ++k) beam(w.of(NySkin::Wood), o + Vec3(x + 1.3f * (float)k, 3.7f, -6.7f),
        o + Vec3(x + 1.3f * (float)k + .4f, k == 2 ? .3f : 3.7f, k == 2 ? 1.0f : 4.7f), .11f, kPlank * .55f);
    // ---- trees, inside the walls too; paths; a fence that has given up
    const float tree[16][3] = { { -13, -1, 9 }, { 13, 1, 10 }, { 3, -1, 7 }, { -44, 2, 11 }, { -38, -8, 9 }, { 38, -5, 10 }, { 50, 4, 9 },
        { -58, 22, 10 }, { -46, 36, 12 }, { -30, 44, 11 }, { -14, 39, 9 }, { 4, 45, 12 }, { 20, 38, 10 }, { 36, 44, 11 }, { 50, 36, 9 },
        { -20, 47, 9 } };
    for (int i = 0; i < 16; ++i) { const Vec3 c = o + Vec3(tree[i][0], 0, tree[i][1]);
        out.trees.push_back({ c, tree[i][2], .30f * tree[i][2], 7000 + 131 * i }); if (i > 2) out.solid(c + kUp * 1.6f, Vec3(.2f, 1.6f, .2f),
        Surface::Wood); }
    for (int i = 0; i < 60; ++i) { const Vec3 c(pick(rs, x0 + 12, x1 - 12), kGrass, i & 1 ? pick(rs, 1252, 1268) : pick(rs, 1225, 1230));
        NyPart& q = fine.at(c); ball(q.of(NySkin::Grass), c + kUp * .2f, Vec3(pick(rs, .5f, 1.1f), pick(rs, .4f, .9f), pick(rs, .5f, 1.1f)),
        kHedge * pick(rs, .7f, 1.1f), 3, 6); }
    mat(always.of(NySkin::Pavement), 1412, 1226.5f, 1532, 1228.6f, kGrass + .02f, Vec3(.40f, .36f, .29f)); mat(always.of(NySkin::Pavement), 1530,
        1228.6f, 1532, 1256, kGrass + .03f, Vec3(.40f, .36f, .29f));
    // ---- the light at the north-east point
    {
        const Vec3 c(1531, kGrass, 1261);
        SimpleMeshData &m = always.of(NySkin::Stone), &t = always.of(NySkin::Metal);
        lathe(m, c, { { 2.5f, 0 }, { 2.5f, .7f }, { 2.0f, .9f }, { 1.45f, 9.2f }, { 2.0f, 9.8f }, { 2.0f, 10.1f }, { 0, 10.1f } }, kAshlar * 1.15f,
            8);
        lathe(t, c, { { 1.0f, 10.1f }, { 1.0f, 10.8f } }, kIron, 8); lathe(always.glow, c, { { .92f, 10.8f }, { .92f, 12.2f } }, Vec3(1, .74f, .38f),
            8); lathe(t, c, { { 1.25f, 12.2f }, { .9f, 12.7f }, { .2f, 13.4f }, { .2f, 13.7f }, { 0, 14.2f } }, Vec3(.20f, .36f, .30f), 8);
        for (int i = 0; i < 8; ++i) { const Vec3 a = c + heading(TWO_PI * (float)i / 8) * 1.85f + kUp * 10.1f,
            b = c + heading(TWO_PI * (float)(i + 1) / 8) * 1.85f + kUp * 10.1f; beam(t, a, a + kUp, .035f, kIron);
            beam(t, a + kUp, b + kUp, .035f, kIron); beam(t, a + kUp * .5f, b + kUp * .5f, .02f, kIron); }
        block(always.of(NySkin::Wood), c + Vec3(0, 1.1f, -2.12f), Vec3(.5f, 0, 0), kUp * 1.05f, Vec3(0, .03f, .2f), kGreenSteel * 1.5f);
        for (int k = 0; k < 3; ++k) box(t, c + Vec3(0, 3.6f + 2.1f * (float)k, -1.95f + .12f * (float)k), Vec3(.28f, .5f, .12f), kPane);
        out.solid(c + kUp * 5, Vec3(1.8f, 5, 1.8f)); out.lamps.push_back({ c + kUp * 11.5f, kWarm, 900, 46 });
        place(out, NyUse::Look, c + Vec3(0, 0, -3), "The keeper's light. Nobody keeps it now", 0);
    }
    // ---- a landing on the south side, steps up the wall
    {
        const Vec3 c(1446, 0, cz - hz - 3.2f);
        NyPart& q = fine.at(c);
        for (int i = 0; i < 12; ++i) block(q.of(NySkin::Wood), c + Vec3(-2.75f + .5f * (float)i, .55f, 0), Vec3(.23f, 0, 0), kUp * .05f,
            Vec3(0, 0, 3.4f), kPlank * (i % 3 ? .9f : .75f));
        for (float ex : { -2.8f, 2.8f }) for (float ez : { -3.2f, 0.0f }) rod(q.of(NySkin::Wood), c + Vec3(ex, -13, ez), c + Vec3(ex, 1.5f, ez),
            .17f, .16f, kPlank * .6f, 7);
        out.solid(c + kUp * .3f, Vec3(2.95f, .3f, 3.4f), Surface::Wood);
        nykit::stairs(out, q.of(NySkin::Stone), c + Vec3(0, .6f, 2.0f), Vec3(0, 0, 1), 2.2f, kGrass + .38f - .6f, 2.8f, 9, kAshlar, -.5f);
        // one down again, on to the grass
        box(q.of(NySkin::Stone), Vec3(c.x, 2.0f, cz - hz + 2.1f), Vec3(1.1f, .09f, .5f), kAshlar); out.solid(Vec3(c.x, 1.0f, cz - hz + 2.0f),
            Vec3(1.1f, 1.09f, .6f));
        block(q.of(NySkin::SignBoard), c + Vec3(3.6f, 3.0f, 5.6f), Vec3(1.2f, 0, 0), kUp * .5f, Vec3(0, 0, .05f), kWhite);
        beam(q.of(NySkin::Planks), c + Vec3(3.6f, 1.9f, 5.66f), c + Vec3(3.6f, 3.2f, 5.66f), .06f, kPlank);
        for (int k = 0; k < 2; ++k) nykit::text(q.of(NySkin::Metal), c + Vec3(3.6f, 3.08f - .36f * (float)k, 5.54f), Vec3(0, 0, -1), .24f,
            k ? "NO LANDING" : "CITY LAND", kRust);
        place(out, NyUse::Look, c + kUp * .6f, "Fever Island. Shut since 1938");
    }
    out.parts.back() = std::move(always);
    fine.into(out);
}
}} // namespace pm::queenspart
