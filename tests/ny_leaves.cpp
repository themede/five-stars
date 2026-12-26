// The fallen leaves of autumn and the turning of the crowns: everything lies on the ground and
// nothing in it, a bank has no edge to be seen, a leaf is the size of a leaf, and a crown loses
// what the calendar says it loses. ny_leaves.exe [list] : where the thickest of it lies
#include "city_events_town.h"
#include "../src/world/NySeasons.h"
#include "../src/world/NySeasonsLeaves.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
using namespace pm;
#include "ny_seasons_cars.h"

static int g_bad = 0;
static void check(bool ok, const char* what) { printf("  %s  %s\n", ok ? "ok " : "BAD", what); if (!ok) ++g_bad; }

static void things() {
    printf("things\n");
    struct { SeasonItem item; Vec3 size; const char* name; } all[] = {
        { SeasonItem::LeafCarpet, Vec3(2.2f, 10, .95f), "carpet" }, { SeasonItem::LeafDrift, Vec3(2.3f, .13f, -.42f), "drift at a kerb" },
        { SeasonItem::LeafDrift, Vec3(2, .2f, .5f), "drift at a wall" }, { SeasonItem::LeafHeap, Vec3(.95f, .5f, 0), "heap" },
        { SeasonItem::LeafSacks, Vec3(.9f, 0, 0), "sacks" }, { SeasonItem::CrownLeaves, Vec3(3, 10, 0), "foot" }, { SeasonItem::LeafWreath, Vec3(.23f, 0, 0), "wreath" } };
    bool above = true, sunk = true, sized = true, inside = true, cheaper = true, whole = true, coloured = true;
    for (const auto& t : all) for (uint32_t seed = 1; seed < 40; ++seed) for (int rough = 0; rough < 2; ++rough) {
        SeasonPlace p; p.item = t.item; p.size = t.size; p.seed = seed * 7919u; p.yaw = .7f * (float)seed; p.leaf = (int8_t)(seed % 7) - 1;
        NyPart part, far_; NyDetail none;
        seasonBuild(p, part, none, 300, rough != 0);
        const NyLeaves& m = part.leaves;
        const SeasonRoom r = seasonMake(t.item).room(t.size);
        whole = whole && !m.verts.empty() && m.idx.size() % 3 == 0;
        for (uint32_t i : m.idx) whole = whole && i < m.verts.size();
        for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
            const FallenVert* v[3] = { &m.verts[m.idx[i]], &m.verts[m.idx[i + 1]], &m.verts[m.idx[i + 2]] };
            const bool bank = v[0]->slice == kLeafBed;
            for (const FallenVert* q : v) {
                const Vec3 at = Vec3(q->pos[0], q->pos[1], q->pos[2]);
                const Vec3 in(dot(at, p.right()), at.y, dot(at, p.fwd()));
                if (t.item != SeasonItem::LeafWreath) above = above && (bank || in.y > 0.0f);
                inside = inside && in.x > r.x0 - .30f && in.x < r.x1 + .30f && in.z > r.z0 - .30f && in.z < r.z1 + .30f && in.y < r.y1 + .2f;
                coloured = coloured && q->r + q->g + q->b > 0 && q->still == 255;
            }
            if (!bank) for (int k = 0; k < 3; ++k) {
                const Vec3 e(v[k]->pos[0] - v[(k + 1) % 3]->pos[0], v[k]->pos[1] - v[(k + 1) % 3]->pos[1], v[k]->pos[2] - v[(k + 1) % 3]->pos[2]);
                sized = sized && length(e) < (rough ? .60f : .32f);
            }
        }
        // The rim of a bank: an edge that belongs to one triangle only must be under the ground, or against what stopped the wind.
        if (t.item != SeasonItem::LeafSacks) {
            std::map<std::pair<uint32_t, uint32_t>, int> edge;
            auto key = [&](uint32_t i) { const FallenVert& v = m.verts[i]; return (uint32_t)((int)std::lround(v.pos[0] * 2000) * 73856093 ^ (int)std::lround(v.pos[1] * 2000) * 19349663 ^ (int)std::lround(v.pos[2] * 2000) * 83492791); };
            for (int pass = 0; pass < 2; ++pass) for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
                if (m.verts[m.idx[i]].slice != kLeafBed) continue;
                for (int k = 0; k < 3; ++k) {
                    const uint32_t a = m.idx[i + (size_t)k], b = m.idx[i + (size_t)(k + 1) % 3], x = key(a), y = key(b);
                    int& n = edge[{ std::min(x, y), std::max(x, y) }];
                    if (!pass) { ++n; continue; }
                    if (n != 1) continue;
                    const Vec3 at(m.verts[a].pos[0], m.verts[a].pos[1], m.verts[a].pos[2]);
                    const float in = std::fabs(dot(at, p.fwd())), stem = lengthXZ(at);
                    const bool stopped = t.item == SeasonItem::LeafDrift ? in < .02f : t.item == SeasonItem::LeafCarpet && stem < .12f;
                    if (!stopped) sunk = sunk && at.y < (t.item == SeasonItem::LeafCarpet ? .045f : .006f);
                }
            }
        }
        if (!rough) { seasonBuild(p, far_, none, 300, true); cheaper = cheaper && far_.tris() * 5 < part.tris() * 3; }
        if (seed == 1) printf("       %-16s %s %5zu tris\n", t.name, rough ? "far " : "near", part.tris());
    }
    check(whole, "every one has leaves, and every triangle its corners");
    check(above, "no leaf is under the ground");
    check(sunk, "a bank runs out into the ground, it has no edge");
    check(sized, "a leaf is the size of a leaf");
    check(inside, "all of it lies in its room");
    check(coloured, "every leaf has a colour and lies still");
    check(cheaper, "from afar it costs three fifths at most");
}

static void crowns() {
    printf("crowns\n");
    // The two rules of tree.hlsl together: a twig comes off whole, a leaf by itself.
    bool share = true;
    for (float bare : { .1f, .3f, .5f, .8f, .95f }) {
        int up = 0, n = 0; uint32_t rng = 77;
        for (int i = 0; i < 200000; ++i, ++n) {
            const float card = nyseason::rnd(rng), id = .06f + .94f * nyseason::rnd(rng), q = id * 7.31f + card;
            const bool gone = card < .6f * bare * bare || q - std::floor(q) < 1 - (1 - bare) / (1 - .6f * bare * bare);
            up += !gone;
        }
        share = share && std::fabs((float)up / (float)n - (1 - bare)) < .03f;
    }
    check(share, "twig by twig and leaf by leaf a crown loses what it should");
    bool grows = true, green = true; int kinds[(int)TreeKind::Count] = {};
    for (uint32_t t = 1; t < 400; ++t) {
        float was = 0;
        for (int d = 200; d < 330; ++d) { const float now = seasonCrown(d, t).turned; grows = grows && now >= was - 1e-4f && now < 1; was = now; }
        green = green && seasonCrown(200, t).turned == 0 && seasonCrown(130, t).turned == 0 && was > .8f;
        const float h = 8.0f + (float)(t % 6);
        ++kinds[(int)treeKindOf(seasonPaint(t), h, h * (.2f + .02f * (float)(t % 9)), t)];
    }
    check(grows, "a crown never turns back before winter");
    check(green, "green in summer, turned by the end of November");
    check(kinds[0] > 40 && kinds[1] > 40 && kinds[2] > 40 && kinds[4] > 40 && kinds[5] > 15, "all five kinds stand in the streets");
}

int main(int argc, char** argv) {
    if (argc > 1 && !strcmp(argv[1], "list")) {
        static Town t; t.build();
        static NySeasons s; s.threaded = false;
        static KerbCars kerb; kerb.survey(t, s);
        s.init(t.city, t.net, t.d, t.tops);
        const SeasonItem want[] = { SeasonItem::LeafHeap, SeasonItem::LeafDrift, SeasonItem::LeafCarpet, SeasonItem::LeafSacks };
        for (SeasonItem i : want) {
            int n = 0; for (const SeasonPlace& p : s.places()) n += p.item == i;
            printf("%s: %d\n", seasonMake(i).name, n);
            for (const SeasonPlace& p : s.places())
                if (p.item == i && seasonUp(p.set, p.seed, 300) && (argc < 5 || lengthXZ(p.pos - Vec3((float)atof(argv[2]), 0, (float)atof(argv[3]))) < atof(argv[4])))
                    printf("   %8.1f %5.2f %8.1f  yaw %5.2f  size %.2f %.2f %.2f  kind %d\n", p.pos.x, p.pos.y, p.pos.z, p.yaw, p.size.x, p.size.y, p.size.z, p.leaf);
        }
        return 0;
    }
    things();
    crowns();
    printf(g_bad ? "FAILED, %d bad\n" : "all passed, %d bad\n", g_bad);
    return g_bad != 0;
}
