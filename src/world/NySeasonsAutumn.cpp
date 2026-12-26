// Autumn: what comes off the trees and what is done about it, and the week of the turkey.
// The crowns themselves turn and thin in tree.hlsl, leaf by leaf (seasonCrown says how far);
// what lies on the ground is made of the same leaves (NySeasonsLeaves.h).
#include "NySeasonsLeaves.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyseason {
namespace {
void leafDrift(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Along a kerb or a wall: swept there by the wind, steep against it and running out thin the
    // other way, thick in places and gone in others. x along it, size.z deep.
    // A depth below nought: it lies on the other side, towards -z.
    const float h = p.size.x, z = std::fabs(p.size.z), way = p.size.z < 0 ? -1.0f : 1.0f, y = p.size.y, ox = pick(rng, 0, 90), oz = pick(rng, 0, 90);
    auto bank = [&](float x, float in) {                                  // how high it lies
        const float t = in / (z * (1.1f + .45f * drifting(x * .9f + ox, 3.0f))), end = 1.0f - sq(x / h);
        const float swept = saturate(.62f + .75f * drifting(x * .75f + ox, oz)) * std::sqrt(saturate(end * 1.4f));
        const float side = t < .16f ? .72f + 1.75f * t : saturate(1.0f - (t - .16f) / .84f);
        return y * swept * side * side * (1.0f + .22f * drifting(x * 5 + ox, in * 7 + oz)) + .012f * drifting(x * 9, in * 9 + ox);
    };
    leafBank(k, p.leaf, k.rough ? 12 : 34, k.rough ? 4 : 9, [&](float u, float v) {
        const float x = lerpf(-h, h, u), in = z * 1.5f * v * v;
        return Vec3(x, std::max(bank(x, in) - .012f - .03f * saturate((v - .7f) * 3.3f), -.03f), in * way);
    });
    const int n = (int)(h * 2 * (34.0f + 70.0f * z) * (k.rough ? .30f : 1.0f));
    for (int i = 0; i < n; ++i) {
        const float x = h * (rnd(rng) + rnd(rng) - 1.0f + pick(rng, -.45f, .45f)) * .92f, in = z * 1.6f * std::pow(rnd(rng), 1.7f);
        if (std::fabs(x) > h) continue;
        const float on = std::max(bank(x, in), 0.0f), e = .04f;
        const Vec3 up(bank(x - e, in) - bank(x + e, in), 2 * e, (bank(x, in - e) - bank(x, in + e)) * way);
        layLeaf(k, Vec3(x, .010f + on + .012f * rnd(rng), in * way), up + Vec3(pick(rng, -.03f, .03f), 0, pick(rng, -.03f, .03f)), p.leaf, rng, k.rough ? 1.7f : 1.0f, .35f * rnd(rng));
    }
    pressDown(k);
}
void leafCarpet(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // What a street tree has dropped so far: a bank in the pit round its stem, then thinner
    // outward in patches, and a line of them where the kerb stopped the wind. size.y is how
    // tall the tree is, size.z how far behind the kerb it stands (0: not at a kerb).
    const float r = p.size.x, ox = pick(rng, 0, 90), oz = pick(rng, 0, 90), kerb = p.size.z;
    const bool  pit = p.size.y > 0;
    auto ground = [&](float x, float z) { return pit ? std::max(moundAt(p.size.y, std::sqrt(x * x + z * z)), std::fabs(x) < .82f && std::fabs(z) < .56f ? .036f : 0.0f) : 0.0f; };
    if (pit) {
        auto rim = [&](float u) { return .60f + .17f * drifting(std::sin(u * TWO_PI) * 1.4f + ox, std::cos(u * TWO_PI) * 1.4f + oz); };
        auto bank = [&](float u, float v) {
            const float q = lerpf(.10f, rim(u), v), a = u * TWO_PI, x = q * std::sin(a), z = q * std::cos(a);
            return Vec3(x, ground(x, z) + .060f * (1.0f - v * v) * (1.0f + .45f * drifting(x * 5 + ox, z * 5 + oz)) - .020f * v, z);
        };
        leafBank(k, p.leaf, k.rough ? 10 : 26, k.rough ? 2 : 5, bank, true);
        for (int i = 0, n = k.rough ? 26 : 120; i < n; ++i) {
            const float u = rnd(rng), v = std::sqrt(rnd(rng)) * 1.15f;
            const Vec3 c = v < 1 ? bank(u, v) : Vec3(rim(u) * v * std::sin(u * TWO_PI), .02f, rim(u) * v * std::cos(u * TWO_PI));
            layLeaf(k, Vec3(c.x, std::max(c.y, ground(c.x, c.z)) + .008f + .014f * rnd(rng), c.z), Vec3(pick(rng, -.35f, .35f), 1, pick(rng, -.35f, .35f)), p.leaf, rng, k.rough ? 1.6f : 1.0f, .3f * rnd(rng));
        }
    }
    const int n = (int)(r * r * (k.rough ? 17 : 58));
    for (int i = 0; i < n; ++i) {
        Vec3 q;
        if (kerb > 0 && rnd(rng) < .28f) q = Vec3(pick(rng, -r, r), 0, -kerb + .06f * (rnd(rng) - rnd(rng)) - .05f);
        else {
            q = circle(rnd(rng) * TWO_PI, r * std::pow(rnd(rng), .66f));
            if (rnd(rng) > .55f + .8f * drifting(q.x * 1.3f + ox, q.z * 1.3f + oz)) continue;
        }
        layLeaf(k, Vec3(q.x, ground(q.x, q.z) + .007f + .012f * rnd(rng), q.z), Vec3(pick(rng, -.10f, .10f), 1, pick(rng, -.10f, .10f)), p.leaf, rng, k.rough ? 1.6f : 1.0f, .25f * rnd(rng));
    }
    pressDown(k);
}
void leafHeap(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Raked, and about to be jumped into: a rake stands in it.
    const float r = p.size.x, y = p.size.y, ox = pick(rng, 0, 90), oz = pick(rng, 0, 90), wide = pick(rng, .78f, .92f);
    auto heap_ = [&](float u, float v) {
        const float a = u * TWO_PI, s = std::sin(a), c = std::cos(a), rim = r * (1.0f + .17f * drifting(s * 1.3f + ox, c * 1.3f + oz)), q = v * rim;
        const float x = q * s, z = q * c * wide, up = y * (.5f + .5f * std::cos(PI * std::pow(v, .88f)));
        return Vec3(x, up * (1.0f + .26f * drifting(x * 2.3f + oz, z * 2.3f + ox)) + .020f * drifting(x * 8, z * 8 + ox) * (1 - v) - .035f * v * v, z);
    };
    leafBank(k, p.leaf, k.rough ? 12 : 34, k.rough ? 4 : 11, heap_, true);
    for (int i = 0, n = (int)(r * (k.rough ? 80 : 330)); i < n; ++i) {
        const float u = rnd(rng), v = std::sqrt(rnd(rng)) * 1.35f, e = .03f;
        if (v < 1) {
            const Vec3 c = heap_(u, v);
            Vec3 up = cross(heap_(u + e, v) - heap_(u - e, v), heap_(u, std::min(v + e, 1.0f)) - heap_(u, std::max(v - e, 0.0f)));
            up = normalizeSafe(up.y < 0 ? up * -1.0f : up, Vec3(0, 1, 0));
            layLeaf(k, c + up * (.004f + .020f * rnd(rng)), up + Vec3(pick(rng, -.55f, .55f), pick(rng, 0, .3f), pick(rng, -.55f, .55f)), p.leaf, rng, k.rough ? 1.7f : 1.05f, .3f * rnd(rng));
        } else {
            const Vec3 c(r * v * std::sin(u * TWO_PI), .008f + .012f * rnd(rng), r * v * wide * std::cos(u * TWO_PI));
            if (rnd(rng) < 2.6f - 1.9f * v) layLeaf(k, c, Vec3(pick(rng, -.12f, .12f), 1, pick(rng, -.12f, .12f)), p.leaf, rng, k.rough ? 1.7f : 1.0f);
        }
    }
    if (p.seed & 1) {
        const Vec3 a(r * .3f, y * .55f, r * .2f), b = a + Vec3(.35f, 1.15f, .12f);
        k.pipe(k[S::Wood], a, b, .013f, kWood, 5);
        for (int i = -4; i <= 4; ++i)
            k.pipe(k[S::Metal], a, a + Vec3(.045f * (float)i, -.32f, .10f + .02f * (float)(i & 1)), .005f, Vec3(.12f, .30f, .12f), 3);
    }
    pressDown(k);
}
// A paper sack that has been filled: flat sides that bulge, corners worn round, a crumpled neck.
void sack(Kit& k, float y, bool open, const Vec3& col, uint32_t& rng) {
    SimpleMeshData& m = k[S::Plaster];
    const int       sides = k.rough ? 8 : 20, rings = k.rough ? 4 : 10;
    const float     seed = pick(rng, 0, 90), lean = pick(rng, -.03f, .03f);
    auto at = [&](float u, float v) {
        const float a = u * TWO_PI, s = std::sin(a), c = std::cos(a), round = std::pow(std::pow(std::fabs(s), 3.4f) + std::pow(std::fabs(c), 3.4f), -1.0f / 3.4f);
        const float belly = 1.0f + .10f * std::sin(PI * saturate(v * 1.15f)) - .05f * sq(1 - v), neck = saturate((v - .78f) / .22f), pinch = open ? 1.0f - .06f * neck : 1.0f - .78f * neck * neck * (3 - 2 * neck);
        const float crease = 1.0f + (.030f + .05f * neck) * drifting(u * 13.0f + seed, v * 6.0f) * (v > .02f ? 1.0f : .3f);
        return Vec3(s * round * .185f * belly * crease * (open ? 1.0f : 1.0f + .06f * neck) + lean * v, 2 * y * v, c * round * .135f * belly * crease * pinch);
    };
    const uint32_t from = (uint32_t)m.verts.size();
    for (int j = 0; j <= rings; ++j) for (int i = 0; i <= sides; ++i) {
        const float u = (float)i / (float)sides, v = (float)j / (float)rings, e = .02f;
        auto wrap = [&](float q) { return at(q - std::floor(q), v); };
        Vec3 n = cross(at(u >= 1 ? 0.0f : u, std::min(v + e, 1.0f)) - at(u >= 1 ? 0.0f : u, std::max(v - e, 0.0f)), wrap(u + e) - wrap(u - e));
        const Vec3 q = wrap(u);
        if (n.x * q.x + n.z * q.z < 0) n = n * -1.0f;
        n = normalizeSafe(n, Vec3(0, 1, 0));
        SimpleVertex w;
        w.pos = k.at(q); w.nrm = k.f.dir(n.x, n.y, n.z); w.col = col * lerpf(.72f, 1.0f, saturate(v * 5)); w.uv[0] = u * 1.1f; w.uv[1] = v * 2 * y;
        m.verts.push_back(w);
    }
    for (int j = 0; j < rings; ++j) for (int i = 0; i < sides; ++i) {
        const uint32_t q = from + (uint32_t)(j * (sides + 1) + i), e = q + (uint32_t)sides + 1;
        for (uint32_t z : { q, e, e + 1, q, e + 1, q + 1 }) m.idx.push_back(z);
        if (open && j + 2 >= rings) for (uint32_t z : { q, e + 1, e, q, q + 1, e + 1 }) m.idx.push_back(z);      // the inside of the mouth
    }
}
void leafSacks(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Paper sacks by the kerb, rolled shut or still open, and what fell beside them.
    SimpleMeshData& m = k[S::Plaster]; const int n = std::max(2, (int)(p.size.x * 2 / .46f));
    for (int i = 0; i < n; ++i) {
        Kit q = k.in(-p.size.x + .23f + .46f * (float)i, 0, pick(rng, -.08f, .08f), pick(rng, -.35f, .35f));
        const float y = pick(rng, .36f, .44f);
        const bool open = dice(rng, 3) == 0;
        const Vec3 c = kCard * pick(rng, .9f, 1.2f);
        sack(q, y, open, c, rng);
        if (open) {
            leafBank(q, p.leaf, 10, 3, [&](float u, float v) { const float a = u * TWO_PI; return Vec3(.165f * v * std::sin(a), 2 * y - .05f + .07f * (1 - v * v), .118f * v * std::cos(a)); }, true, true);
            for (int j = 0; j < (k.rough ? 6 : 26); ++j) {
                const Vec3 c2 = circle(rnd(rng) * TWO_PI, std::sqrt(rnd(rng)));
                layLeaf(q, Vec3(c2.x * .16f, 2 * y + .03f - .05f * lengthSq(c2) + .02f * rnd(rng), c2.z * .11f), Vec3(pick(rng, -.7f, .7f), 1, pick(rng, -.7f, .7f)), p.leaf, rng, k.rough ? 1.5f : .9f, .2f * rnd(rng));
            }
        } else if (!k.rough)
            for (int j = 0; j < 9; ++j) {                                 // the rolled neck, tied
                const float x0 = -.17f + .038f * (float)j;
                q.pipe(m, Vec3(x0, 2 * y + .008f * std::sin(j * 1.7f), 0), Vec3(x0 + .040f, 2 * y + .008f * std::sin(j * 1.7f + 1.7f), 0), .024f, c * .92f, 7);
            }
    }
    for (int i = 0; i < (k.rough ? 8 : 30); ++i)
        layLeaf(k, Vec3(pick(rng, -p.size.x, p.size.x), .008f + .01f * rnd(rng), pick(rng, -.24f, .24f)), Vec3(pick(rng, -.1f, .1f), 1, pick(rng, -.1f, .1f)), p.leaf, rng, k.rough ? 1.5f : 1.0f);
    k.solid(0, .38f, 0, p.size.x, .38f, .17f, Surface::Wood);
    pressDown(k);
}
void crownLeaves(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // A tree in its last week. The last leaves are on the tree itself (seasonCrown); here is what
    // the weather makes of it: they catch in the bark at the foot, one over another.
    const float s = clampf(p.size.y / 12.0f, .4f, 1.2f);
    for (int i = 0, n = k.rough ? 8 : 34; i < n; ++i) {
        const float a = rnd(rng) * TWO_PI, q = s * (.20f + .30f * rnd(rng) * rnd(rng)), on = moundAt(p.size.y, q);
        layLeaf(k, circle(a, q) + Vec3(0, on + .035f + .05f * rnd(rng) * (1 - q / s), 0), Vec3(std::sin(a) * pick(rng, .2f, 1.6f), 1, std::cos(a) * pick(rng, .2f, 1.6f)), p.leaf, rng, k.rough ? 1.5f : 1.0f, .5f * rnd(rng));
    }
    pressDown(k);
}
void hayBale(Kit& k, float x, float y, float z, float yaw, uint32_t& rng) {
    Kit q = k.in(x, y, z, yaw);
    SimpleMeshData& m = q[S::Plaster];
    q.box(m, 0, .20f, 0, .45f, .20f, .22f, kStraw);
    for (float e : { -.18f, .18f }) { q.box(m, e, .20f, 0, .010f, .204f, .224f, Vec3(.30f, .18f, .06f)); }
    for (int i = 0; i < 26; ++i) {
        const Vec3 a(pick(rng, -.45f, .45f), pick(rng, .05f, .40f), dice(rng, 2) ? .22f : -.22f);
        q.pipe(m, a, a + Vec3(pick(rng, -.09f, .09f), pick(rng, -.05f, .06f), a.z > 0 ? .05f : -.05f), .004f, kStraw * pick(rng, .8f, 1.35f), 3);
    }
}
void hayBales(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Sold with everything on them: two below, one above, squashes and a sheaf.
    hayBale(k, -.48f, 0, 0, .05f, rng); hayBale(k, .48f, 0, .03f, -.06f, rng); hayBale(k, 0, .40f, -.04f, .1f, rng);
    pumpkin(k, Vec3(-.72f, .40f, 0), .17f, 0, rng);
    pumpkin(k, Vec3(.68f, .40f, .02f), .21f, 0, rng);
    pumpkin(k, Vec3(.05f, .80f, -.02f), .19f, 0, rng);
    pumpkin(k, Vec3(-.95f, 0, .38f), .23f, 0, rng);
    pumpkin(k, Vec3(.2f, 0, .42f), .14f, 0, rng);
    pumpkin(k, Vec3(.92f, 0, .40f), .16f, 0, rng);
    for (int i = 0; i < 5; ++i) {
        static const Vec3 g[4] = { { .20f, .30f, .08f }, { .70f, .56f, .18f }, { .62f, .60f, .50f }, { .50f, .20f, .05f } };
        const float x = -.55f + .28f * (float)i;
        k.lathe(k[S::Plaster], x, 0, .50f + .05f * (float)(i & 1), { { .03f, 0 }, { .075f, .05f }, { .050f, .12f }, { .030f, .20f }, { 0, .22f } },
                g[i % 4], 8);
    } // gourds
    k.solid(0, .3f, 0, .93f, .3f, .24f, Surface::Wood); (void)p;
}
void cornSheaf(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Stalks tied to a post or a pillar, taller than whoever tied them.
    SimpleMeshData& m = k[S::Plaster];
    const float y = p.size.y;
    for (int i = 0; i < 16; ++i) {
        const float a = TWO_PI * (float)i / 16.0f, t = pick(rng, .85f, 1.08f);
        const Vec3 f = circle(a, .27f), w = circle(a, .12f) + Vec3(0, y * .55f, 0), e = circle(a, pick(rng, .20f, .36f)) + Vec3(0, y * t, 0);
        const Vec3 c = kStraw * pick(rng, .6f, 1.1f);
        k.pipe(m, f, w, .014f, c, 4);
        k.pipe(m, w, e, .011f, c, 4);
        for (int j = 0; j < 3; ++j) {
            const Vec3 r = j ? lerp(w, e, .3f * (float)j) : lerp(f, w, .6f), d = circle(a + pick(rng, -1, 1), 1), s(d.z * .024f, 0, -d.x * .024f),
                       b = r + d * .20f + Vec3(0, .10f, 0), g = r + d * .36f - Vec3(0, .10f, 0);
            k.sheet(m, Vec3(0, 1, 0), r - s, r + s, b + s, b - s, c * 1.15f, true);
            k.tri(m, Vec3(0, 1, 0), b - s, b + s, g, c);
            k.tri(m, Vec3(0, -1, 0), b - s, b + s, g, c * .75f);
        }
        if (i % 4 == 0)
            k.lathe(m, w.x * 1.35f, w.y + .16f, w.z * 1.35f, { { .015f, 0 }, { .028f, .05f }, { .022f, .15f }, { 0, .19f } },
                    i % 8 ? Vec3(.70f, .48f, .08f) : Vec3(.30f, .05f, .05f), 6);
    }
    k.lathe(m, 0, y * .52f, 0, { { .14f, 0 }, { .15f, .05f }, { .14f, .10f } }, Vec3(.50f, .20f, .04f), 10);
    bow(k, Vec3(0, y * .55f, .16f), .24f, Vec3(.52f, .20f, .04f));
}
void leafWreath(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // On a door in the two months before the fir one: leaves, corn cobs, a small squash.
    const float r = p.size.x;
    SimpleMeshData& m = k[S::Plaster];
    for (int i = 0; i < 14; ++i)
        k.pipe(m, Vec3(r * std::sin(.449f * (float)i), r * std::cos(.449f * (float)i), .05f),
               Vec3(r * std::sin(.449f * (float)(i + 1)), r * std::cos(.449f * (float)(i + 1)), .05f), r * .15f, Vec3(.22f, .13f, .06f), 5);
    for (int i = 0; i < (k.rough ? 26 : 74); ++i) {
        const float a = rnd(rng) * 6.28f, q = r * pick(rng, .78f, 1.18f);
        static const TreeKind of[4] = { TreeKind::Oak, TreeKind::Pear, TreeKind::Plane, TreeKind::Elm };
        const TreeKind t = of[dice(rng, 4)];
        layLeaf(k, Vec3(q * std::sin(a), q * std::cos(a), pick(rng, .07f, .12f)), Vec3(std::sin(a) * .5f + pick(rng, -.3f, .3f), std::cos(a) * .5f + pick(rng, -.3f, .3f), 1), t, rng,
                r * (k.rough ? .75f : .52f) / leafCells(t).size, .3f * rnd(rng));
    }
    for (int i = 0; i < 3; ++i) {
        const float a = 2.6f + .5f * (float)i;
        k.lathe(m, r * std::sin(a), r * std::cos(a) - .05f, .14f, { { r * .06f, 0 }, { r * .12f, r * .15f }, { 0, r * .55f } },
                i == 1 ? Vec3(.34f, .06f, .05f) : Vec3(.72f, .50f, .09f), 6);
    }
}
// ---- the week of the turkey ----------------------------------------------------------------
void turkey(Kit& k, const Vec3& foot, float s, uint32_t& rng) {
    Kit q = k.in(foot.x, foot.y, foot.z); SimpleMeshData& m = q[S::Plaster]; const Vec3 b(.22f, .11f, .05f);
    for (int ring = 0; ring < 2; ++ring)
        for (int i = 0; i < 11; ++i) {
            const float a = -1.45f + 2.9f * (float)i / 10.0f, r = s * (ring ? .40f : .56f), w = s * (ring ? .055f : .075f);
            const Vec3 d(std::sin(a), std::cos(a), 0), e(d.y, -d.x, 0), c(0, .34f * s, -.10f * s + .03f * s * (float)ring);
            const Vec3 col = (i + ring) % 3 == 0 ? Vec3(.55f, .16f, .04f) : (i + ring) % 3 == 1 ? Vec3(.62f, .42f, .10f) : b * 1.3f;
            q.sheet(m, Vec3(0, 0, 1), c, c + d * (r * .7f) - e * w, c + d * r, c + d * (r * .7f) + e * w, col, true);
            q.sheet(m, Vec3(0, 0, 1), c + d * (r * .86f) + Vec3(0, 0, .003f), c + d * (r * .93f) - e * w * .5f + Vec3(0, 0, .003f),
                    c + d * r + Vec3(0, 0, .003f), c + d * (r * .93f) + e * w * .5f + Vec3(0, 0, .003f), kCream);
        }
    q.ball(m, 0, .32f * s, 0, .20f * s, .19f * s, .24f * s, b, 6, 9);
    q.pipe(m, Vec3(0, .40f * s, .17f * s), Vec3(0, .60f * s, .25f * s), .045f * s, Vec3(.42f, .10f, .08f), 6);
    q.ball(m, 0, .63f * s, .27f * s, .062f * s, .062f * s, .068f * s, Vec3(.48f, .12f, .10f), 5, 7);
    q.pipe(m, Vec3(0, .62f * s, .32f * s), Vec3(0, .60f * s, .40f * s), .018f * s, Vec3(.70f, .46f, .08f), 5);
    q.pipe(m, Vec3(0, .60f * s, .34f * s), Vec3(.01f, .51f * s, .33f * s), .015f * s, kRibbon, 4);
    for (float e : { -.035f, .035f }) q.ball(m, e * s, .65f * s, .325f * s, .010f * s, .010f * s, .008f * s, kDark, 3, 5);
    for (float e : { -.08f, .08f }) {
        q.pipe(m, Vec3(e * s, .16f * s, 0), Vec3(e * s, .01f, .03f * s), .012f * s, Vec3(.55f, .30f, .08f), 4);
        for (float t : { -.05f, 0.0f, .05f })
            q.pipe(m, Vec3(e * s, .01f, .03f * s), Vec3((e + t) * s, .008f, .11f * s), .008f * s, Vec3(.55f, .30f, .08f), 3);
    }
    (void)rng;
}
void harvestBoard(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // Before a butcher or a market: a turkey as tall as a child, a board that takes orders.
    k.box(k[S::Wood], -.35f, .09f, 0, .55f, .09f, .36f, kWood);
    k.flat(k[S::Wicker], -.88f, -.34f, .18f, .34f, .185f, kStraw);
    turkey(k, Vec3(-.35f, .19f, -.02f), 1.15f, rng);
    Kit q = k.in(.72f, 0, .05f, -.2f);
    q.box(q[S::Wood], 0, .62f, .02f, .36f, .50f, .015f, kDark, nystreet::Whole);
    for (float e : { -.33f, .33f }) {
        q.box(q[S::Wood], e, .62f, .02f, .025f, .56f, .02f, kWood, nystreet::Whole);
        q.pipe(q[S::Wood], Vec3(e, 1.1f, 0), Vec3(e, 0, -.40f), .016f, kWood, 4);
    }
    static const char* const says[3] = { "ORDER YOUR BIRD", "PIES FROM NOON", "OPEN TO NINE" };
    words(q, q[S::Moulded], says[p.seed % 3u], Vec3(0, .98f, .038f), .10f, kWhite, .60f);
    words(q, q[S::Plaster], "FRESH 3 A POUND", Vec3(0, .78f, .038f), .08f, kGold, .58f);
    words(q, q[S::Moulded], "SQUASH  ROOTS", Vec3(0, .62f, .038f), .08f, kWhite, .54f);
    words(q, q[S::Plaster], "CLOSED THURSDAY", Vec3(0, .44f, .038f), .07f, kGold, .58f);
    pumpkin(k, Vec3(.25f, 0, .34f), .15f, 0, rng);
    pumpkin(k, Vec3(-.98f, 0, .30f), .19f, 0, rng);
    k.solid(-.35f, .5f, 0, .55f, .5f, .36f, Surface::Wood);
}
void pieTable(Kit& k, const SeasonPlace& p, uint32_t& rng) {
    // The parish gives dinner on the pavement: pans under steam, a stack of plates, pies.
    const float h = p.size.x; const Vec3 c(.50f, .22f, .05f); SimpleMeshData &m = k[S::Plaster], &t = k[S::Metal]; table(k, 0, 0, h, .38f, .76f, &c);
    for (int i = 0; i < 3; ++i) {
        const float x = -h + .38f + .62f * (float)i;
        k.box(t, x, .83f, 0, .26f, .06f, .18f, kSilver);
        static const Vec3 in[3] = { { .60f, .46f, .24f }, { .18f, .30f, .06f }, { .56f, .24f, .05f } };
        heap(k, m, Vec3(x, .87f, 0), .22f, .15f, .05f, in[i], rng, 8, 2);
        k.pipe(t, Vec3(x + .1f, .90f, .05f), Vec3(x + .24f, 1.05f, .22f), .008f, kSteel, 4);
    }
    for (float x = -h + 2.1f; x < h - .1f; x += .30f) {
        k.lathe(m, x, .765f, pick(rng, -.18f, .18f), { { .10f, 0 }, { .13f, .035f }, { .11f, .045f }, { 0, .048f } }, Vec3(.52f, .30f, .10f), 11);
        k.disc(m, Vec3(x, .815f, 0), Vec3(0, 1, 0), .085f, dice(rng, 2) ? Vec3(.48f, .18f, .03f) : Vec3(.34f, .04f, .05f), 9);
    }
    for (float e : { -h, h }) k.pipe(t, Vec3(e, 0, -.36f), Vec3(e, 2.35f, -.36f), .018f, kIron, 5);
    cloth(k, m, Vec3(-h, 2.32f, -.36f), Vec3(h, 2.32f, -.36f), Vec3(h, 1.82f, -.36f), Vec3(-h, 1.82f, -.36f), kCream, 6, .015f);
    words(k, m, p.seed & 1 ? "DINNER FOR ANYONE" : "COME AND EAT", Vec3(0, 2.07f, -.33f), .24f, Vec3(.46f, .12f, .03f), 2 * h - .3f);
    k.solid(0, .38f, 0, h, .38f, .38f, Surface::Wood);
    for (int i = 0; i < 3; ++i) k.box(m, -h - .30f, .16f + .32f * (float)i, 0, .20f, .15f, .26f, kCard * (1.0f - .08f * (float)i), nystreet::Whole);
}

const Maker table_[] = {
    { SeasonItem::LeafCarpet, "carpet of leaves", SeasonLayer::Fallen, false, true, PM_ROOM(-s.x, s.x, 0, .20f, -s.x, s.x), leafCarpet },
    { SeasonItem::LeafDrift, "drift of leaves", SeasonLayer::Fallen, false, true, PM_ROOM(-s.x, s.x, 0, s.y + .1f, std::min(0.0f, s.z * 1.7f), std::max(0.0f, s.z * 1.7f)), leafDrift },
    { SeasonItem::LeafHeap, "heap of leaves", SeasonLayer::Fallen, false, false,
      PM_ROOM(-s.x * 1.25f, s.x * 1.25f, 0, s.y + 1.2f, -s.x * 1.25f, s.x * 1.25f), leafHeap },
    { SeasonItem::LeafSacks, "sacks of leaves", SeasonLayer::Small, true, false, PM_ROOM(-s.x, s.x, 0, .98f, -.25f, .25f), leafSacks },
    { SeasonItem::CrownLeaves, "leaves at the foot", SeasonLayer::Fallen, false, false, PM_ROOM(-.65f, .65f, 0, .35f, -.65f, .65f), crownLeaves },
    { SeasonItem::HayBales, "bales of straw", SeasonLayer::Small, true, false, PM_ROOM(-1.2f, 1.12f, 0, 1.25f, -.32f, .65f), hayBales },
    { SeasonItem::CornSheaf, "sheaf of corn", SeasonLayer::Small, true, false, PM_ROOM(-.42f, .42f, 0, s.y * 1.1f, -.42f, .42f), cornSheaf },
    { SeasonItem::LeafWreath, "wreath of leaves", SeasonLayer::Small, false, false,
      PM_ROOM(-s.x * 1.4f, s.x * 1.4f, -s.x * 1.4f, s.x * 1.4f, 0, .22f), leafWreath },
    { SeasonItem::HarvestBoard, "turkey board", SeasonLayer::Small, true, false, PM_ROOM(-1.2f, 1.15f, 0, 1.3f, -.45f, .5f), harvestBoard },
    { SeasonItem::PieTable, "dinner table", SeasonLayer::Small, true, false, PM_ROOM(-s.x - .55f, s.x + .05f, 0, 2.4f, -1.05f, .42f), pieTable },
};
} // namespace
Makers autumnMakers() { return makersOf(table_); }

} // namespace nyseason
} // namespace pm
