// Hamilton Green: its geometry, that everything keeps off the trees and can be walked
// to, and that what moves never touches anything. `ny_park.exe look` writes the pictures.
#include "ny_walk.h"
#include "../src/world/NyPark.h"
#include "../src/world/Roads.h"
#include <cstring>
using namespace pm;
using namespace pm::nypark;

namespace {
int failed = 0;
void check(bool ok, const char* what) { std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what); failed += !ok; }

struct Hold { Vec3 c, h; int model; };
// A box round a model where it is: small things and round paths, so an upright one will do.
Hold holdOf(const NyModel& m, const Mat4& at, int model) {
    Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
    for (const SimpleMeshData& s : m.part.skin) for (const SimpleVertex& v : s.verts) {
        const Vec3 p = transformPoint(at, v.pos);
        lo = Vec3(std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)); hi = Vec3(std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z));
    }
    return { (lo + hi) * .5f, (hi - lo) * .5f, model };
}
bool touch(const Vec3& a, const Vec3& ha, const Vec3& b, const Vec3& hb) {
    return std::fabs(a.x - b.x) < ha.x + hb.x && std::fabs(a.y - b.y) < ha.y + hb.y && std::fabs(a.z - b.z) < ha.z + hb.z;
}
float away(const Vec3& p, const Vec3& c, const Vec3& h) { return std::hypot(std::max(std::fabs(p.x - c.x) - h.x, 0.0f), std::max(std::fabs(p.z - c.z) - h.z, 0.0f)); }
}

int main(int argc, char** argv) {
    static RoadNet net;
    static NewYork city;
    NewYork::layRoads(net);
    city.build(net);
    const NyBlock* b = nullptr;
    for (const NyBlock& k : city.blocks()) if (k.zone == NyZone::Park) b = &k;
    NyDetail d, again;
    buildNyPark(city, net, d);
    buildNyPark(city, net, again);

    // ---- geometry and what it costs -----------------------------------------
    check(nyCheck(d).all() == 0, "geometry is sound");
    size_t tris = 0, ranged = 0, twice = 0;
    bool same = d.parts.size() == again.parts.size() && d.solids.size() == again.solids.size();
    for (size_t i = 0; i < d.parts.size(); ++i) {
        tris += d.parts[i].tris();
        if (d.parts[i].range > 0) ranged += d.parts[i].tris();
        if (same) for (int s = 0; s < (int)NySkin::Count; ++s) {
            const auto &a = d.parts[i].skin[s].verts, &e = again.parts[i].skin[s].verts;
            if (a.size() != e.size()) { same = false; break; }
            for (size_t k = 0; k < a.size(); ++k) twice += std::memcmp(&a[k].pos, &e[k].pos, sizeof(Vec3)) != 0;
        }
    }
    check(same && twice == 0, "the same twice running");
    int most = 0;
    size_t dense = 0;
    for (float x = b->x0; x <= b->x1; x += 12) for (float z = b->z0; z <= b->z1; z += 12) {
        int n = 0;
        for (const NewYork::Solid& s : d.solids) n += away(Vec3(x, 0, z), s.center, s.half) < 95;
        most = std::max(most, n);
        size_t t = 0;
        for (const NyPart& p : d.parts) {
            Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
            p.bounds(lo, hi);
            if (p.range > 0 && away(Vec3(x, 0, z), (lo + hi) * .5f, (hi - lo) * .5f) < p.range) t += p.tris();
        }
        dense = std::max(dense, t);
    }
    std::printf("        %zu triangles, %zu of them in ranged patches, at most %zu in range; %zu solids, at most %d within 95 m; %zu lamps\n", tris, ranged, dense, d.solids.size(), most, d.lamps.size());
    check(tris < 600000 && tris - ranged < 120000, "triangles within the budget");
    check(dense < 60000, "ranged patches at any one place");
    check(most < 450, "solids fit the pool");

    // ---- where it stands ------------------------------------------------------
    int outside = 0, thin = 0, trunks = 0, crowns = 0, paved = 0, fixtures = 0, blocked = 0, own = 0;
    std::vector<NewYork::Solid> old;
    for (const NewYork::Solid& s : d.solids) {
        outside += s.center.x - s.half.x < b->x0 - .4f || s.center.x + s.half.x > b->x1 + .4f || s.center.z - s.half.z < b->z0 - .4f || s.center.z + s.half.z > b->z1 + .4f;
        thin += std::min(s.half.x, s.half.z) < .03f || (s.half.y < .1f && s.center.y + s.half.y < .15f);
        for (const NyTree& t : b->trees) if (away(t.pos, s.center, s.half) < .35f) { if (!trunks++) std::printf("        trunk %.1f %.1f in a solid at %.1f %.1f\n", t.pos.x, t.pos.z, s.center.x, s.center.z); }
        for (const CityFixture& f : b->fixtures) if (away(f.base, s.center, s.half) < .5f) { if (!fixtures++) std::printf("        fixture %.1f %.1f, solid %.1f %.1f\n", f.base.x, f.base.z, s.center.x, s.center.z); }
        for (const CityLamp& f : b->lamps) fixtures += away(f.pos, s.center, s.half) < .15f;
        for (const NyBox& k : b->boxes) if (k.solid && !k.fence && touch(s.center, s.half, k.center, k.half)) ++own;
        // The straight paths stay open: the cross, the ring; only the finger posts' plaza has statues in it.
        const Vec3 c = b->centre();
        auto lane = [&](float x0, float z0, float x1, float z1) { return s.center.y - s.half.y < 2.2f && touch(Vec3(s.center.x, 0, s.center.z), Vec3(s.half.x, 1, s.half.z), Vec3(.5f * (x0 + x1), 0, .5f * (z0 + z1)), Vec3(.5f * (x1 - x0), 1, .5f * (z1 - z0))); };
        if (lane(c.x - 3, b->z0, c.x + 3, b->z1) || lane(b->x0, c.z - 3, b->x1, c.z + 3) || lane(b->x0 + 16, b->z0 + 16, b->x1 - 16, b->z0 + 20) || lane(b->x0 + 16, b->z1 - 20, b->x1 - 16, b->z1 - 16) ||
            lane(b->x0 + 16, b->z0 + 16, b->x0 + 20, b->z1 - 16) || lane(b->x1 - 20, b->z0 + 16, b->x1 - 16, b->z1 - 16)) { if (!blocked++) std::printf("        on a path: %.1f %.1f\n", s.center.x, s.center.z); }
    }
    for (const NyPart& p : d.parts) for (int k = 0; k < (int)NySkin::Count; ++k) {
        const SimpleMeshData& m = p.skin[k];
        for (const SimpleVertex& v : m.verts) {
            outside += v.pos.x < b->px0 || v.pos.x > b->px1 || v.pos.z < b->pz0 || v.pos.z > b->pz1;
            for (const NyTree& t : b->trees) {
                const Vec3 e = v.pos - t.pos - Vec3(0, .68f * t.height, 0);
                if (std::fabs(e.x) < t.radius && std::fabs(e.z) < t.radius && sq(e.x / t.radius) + sq(e.z / t.radius) + sq(e.y / (.32f * t.height)) < .55f) { if (!crowns++) std::printf("        in a crown: %.1f %.1f %.1f\n", v.pos.x, v.pos.y, v.pos.z); }
            }
        }
        for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
            const Vec3 &q = m.verts[m.idx[i]].pos, &r = m.verts[m.idx[i + 1]].pos, &s = m.verts[m.idx[i + 2]].pos;
            if (std::max(q.y, std::max(r.y, s.y)) > .25f || nyBase((NySkin)k) != NySkin::Pavement) continue;
            const float x0 = std::min(q.x, std::min(r.x, s.x)), x1 = std::max(q.x, std::max(r.x, s.x)), z0 = std::min(q.z, std::min(r.z, s.z)), z1 = std::max(q.z, std::max(r.z, s.z));
            for (const NyTree& t : b->trees) {
                if (t.pos.x < x0 || t.pos.x > x1 || t.pos.z < z0 || t.pos.z > z1) continue;
                auto side = [&](const Vec3& a, const Vec3& e) { return (e.x - a.x) * (t.pos.z - a.z) - (e.z - a.z) * (t.pos.x - a.x); };
                const float A = side(q, r), B = side(r, s), C = side(s, q);
                paved += (A >= 0 && B >= 0 && C >= 0) || (A <= 0 && B <= 0 && C <= 0);
            }
        }
    }
    check(outside == 0, "nothing outside the park, so nothing over a road");
    check(thin == 0, "no solid too thin or too low to matter");
    check(trunks == 0 && paved == 0, "no tree stands in a wall or in the middle of a path");
    check(crowns == 0, "nothing sticks into the crowns");
    check(fixtures == 0 && own == 0, "benches, lamps and the fountain are left alone");
    check(blocked == 0, "the straight paths stay open");
    if (crowns) std::printf("        %d in crowns\n", crowns);

    // ---- on foot from the south gate ------------------------------------------
    {
        NyWalker w(city, d, Vec3(b->x0, 0, b->z0 - 1), Vec3(b->x1, 0, b->z1 + 1));
        w.landX = 1e9f;
        const int n = w.flood(Vec3(b->centre().x, 0, b->z0 + 2));
        std::printf("        %d places reached from the south gate\n", n);
        const Vec3 c = b->centre();
        const struct { const char* name; Vec3 p; } to[] = {
            { "the other three gates", Vec3(c.x, 0, b->z1 - 1) }, { "east gate", Vec3(b->x1 - 1, 0, c.z) }, { "west gate", Vec3(b->x0 + 1, 0, c.z) },
            { "the carousel's floor", kCarousel + Vec3(5.5f, kCarouselY, 0) }, { "the bridge, its crown", kPond + Vec3(0, 2.4f, 0) }, { "the bridge, the north bank", kPond + Vec3(0, 0, 14) },
            { "inside the boathouse", kBoathouse }, { "the landing stage", kBoathouse + Vec3(-13.5f, .36f, 0) }, { "the bandstand's stage", kBandstand + Vec3(0, .95f, 1) },
            { "inside the glasshouse, east", kGlasshouse + Vec3(10.5f, 0, 0) }, { "inside the glasshouse, west", kGlasshouse + Vec3(-10.5f, 0, 0) }, { "under the folly's arch", kFolly }, { "in the folly's tower", kFolly + Vec3(5.4f, 0, 1.6f) },
            { "on the ball court", kCourt }, { "the playground's tower", kPlay + Vec3(-5.4f, 1.6f, 3.4f) }, { "the swings", Vec3(kSwingX, 0, kSwingZ - 1.8f) }, { "a chess table", kChess + Vec3(-1.2f, 0, -2.3f) },
            { "round the sea lions", kZoo + Vec3(-8.0f, 0, 0) }, { "before the dens", kZoo + Vec3(4, 0, 6.6f) } };
        for (const auto& t : to) check(w.reached(t.p, .8f), t.name);
        check(!w.reached(kZoo + Vec3(3, 0, 0), .5f), "the sea lions' pool is fenced");
    }

    // ---- everything that moves ------------------------------------------------
    std::unique_ptr<NyMover> made = makeNyPark();
    NyMover& m = *made;
    {
        std::vector<NyPart> parts;
        size_t one = 0, copies = 0;
        m.update(0, 12, Vec3());
        for (NyModel& k : m.models) { parts.push_back(k.part); one += k.part.tris(); copies += k.at.size() * k.part.tris(); }
        check(nyCheck(parts).all() == 0, "models are sound");
        std::printf("        %zu models, %zu triangles, %zu drawn if all were in sight\n", m.models.size(), one, copies);
        check(copies < 90000, "moving things are cheap enough");
    }
    int jumps = 0, frames = 0;
    std::vector<std::vector<Mat4>> last(m.models.size());
    auto window = [&](double from, double len) {
        for (auto& l : last) l.clear();
        for (int i = 0; i < (int)(len * 60); ++i, ++frames) {
            m.update(from + i / 60.0, 12, Vec3());
            for (size_t k = 0; k < m.models.size(); ++k) {
                const auto& at = m.models[k].at;
                if (!last[k].empty()) {
                    if (at.size() != last[k].size()) { ++jumps; continue; }
                    for (size_t c = 0; c < at.size(); ++c) for (const Vec3& a : { Vec3(), Vec3(1, 0, 0), Vec3(0, 0, 1) })
                        if (length(transformPoint(at[c], a) - transformPoint(last[k][c], a)) > .07f && !jumps++) std::printf("        model %zu jumps at %.2f\n", k, from + i / 60.0);
                }
                last[k] = at;
            }
        }
    };
    for (double t = 0; t < 3600; t += 30) window(t + 3.1, 4);
    for (double t = 0; t < 3600; t += 140) window(std::max(0.0, t + 98), 44);
    std::printf("        %d frames looked at, %d jumps\n", frames, jumps);
    check(jumps == 0, "nothing jumps between two frames, all through an hour");

    // Boats, birds, sea lions against each other, the solids and the water's edge.
    int meet = 0, bumps = 0, ashore = 0;
    for (double t = 0; t < 3600; t += 1.7) {
        m.update(t, 12, Vec3());
        std::vector<Hold> h;
        for (size_t k = 5; k < m.models.size(); ++k) for (const Mat4& at : m.models[k].at) h.push_back(holdOf(m.models[k], at, (int)k));
        for (size_t i = 0; i < h.size(); ++i) {
            const Hold& a = h[i];
            if (a.model == 5) continue;                                // the swings, held by their frame
            for (size_t k = i + 1; k < h.size(); ++k) {
                const bool crew = a.model <= 8 && h[k].model == 8;      // a boat and its own oars
                if (!crew && h[k].model != 5 && touch(a.c, a.h, h[k].c, h[k].h) && !meet++) std::printf("        meet at %.1f: models %d and %d\n", t, a.model, h[k].model);
            }
            for (const NewYork::Solid& s : d.solids) if (std::fabs(s.center.x - a.c.x) < 20 && touch(a.c, a.h, s.center, s.half) && !bumps++) std::printf("        model %d bumps at %.1f: %.1f %.1f %.1f\n", a.model, t, s.center.x, s.center.y, s.center.z);
        }
    }
    // The kerb is Stone a hand above the water; no boat's box may hold a corner of it.
    std::vector<Vec3> kerb;
    for (const NyPart& p : d.parts) for (const SimpleMeshData& s : p.skin) for (const SimpleVertex& v : s.verts)
        if (lengthXZ(v.pos - kPond) < 32 && v.pos.y > .16f && v.pos.y < 1.2f && std::fabs(v.pos.x - kPond.x) > 2.9f) kerb.push_back(v.pos);
    for (double t = 0; t < 200; t += .5) {
        m.update(t, 12, Vec3());
        for (size_t k = 6; k < m.models.size(); ++k) for (const Mat4& at : m.models[k].at) {
            const Hold a = holdOf(m.models[k], at, (int)k);
            if (lengthXZ(a.c - kPond) > 40) continue;
            for (const Vec3& v : kerb) if (std::fabs(v.x - a.c.x) < a.h.x && std::fabs(v.z - a.c.z) < a.h.z && !ashore++) std::printf("        model %zu ashore at %.1f: %.1f %.2f %.1f\n", k, t, v.x, v.y, v.z);
        }
    }
    check(meet == 0, "boats, birds and sea lions never meet");
    check(bumps == 0 && ashore == 0, "and never touch the bridge, the stage, the reeds or the bank");
    {
        std::unique_ptr<NyMover> other = makeNyPark();
        other->update(1234.5, 3, Vec3(9, 9, 9));
        m.update(1234.5, 12, Vec3());
        bool equal = true;
        for (size_t k = 0; k < m.models.size(); ++k) for (size_t c = 0; c < m.models[k].at.size(); ++c) equal = equal && std::memcmp(&m.models[k].at[c], &other->models[k].at[c], sizeof(Mat4)) == 0;
        check(equal, "position is a function of time alone");
    }

    // ---- pictures ---------------------------------------------------------------
    if (argc > 1 && !std::strcmp(argv[1], "look")) {
        std::vector<NyPart> scene = nyStandIn(city);
        for (NyPart& p : d.parts) scene.push_back(std::move(p));
        m.update(argc > 3 ? std::atof(argv[3]) : 45.0, 12, Vec3());
        nyAppendMover(scene, m);
        const Vec3 c = b->centre();
        struct Shot { const char* name; Vec3 eye, at; float fov; };
        const Shot shots[] = {
            { "gate", Vec3(c.x + 2, 1.7f, b->z0 - 9), Vec3(c.x, 3.2f, b->z0 + 20), 65 },         { "hedges", Vec3(c.x + 1, 1.7f, 470), Vec3(c.x - 1, 1.5f, 540), 65 },
            { "plaza", c + Vec3(-8, 1.7f, -21), c + Vec3(6, 2.5f, 10), 70 },                     { "carousel", kCarousel + Vec3(17, 1.7f, -3), kCarousel + Vec3(0, 2.8f, 0), 65 },
            { "horses", kCarousel + Vec3(9.2f, 1.9f, 2), kCarousel + Vec3(0, 1.8f, -2.5f), 70 },  { "pond", kPond + Vec3(-14, 1.7f, -19), kPond + Vec3(3, 1, 2), 70 },
            { "bridge", kPond + Vec3(0, 1.7f, -17), kPond + Vec3(0, 1.8f, 0), 65 },              { "bridge_side", kPond + Vec3(14, 1.6f, 4), kPond + Vec3(-2, 1.4f, 0), 65 },
            { "boathouse", kPond + Vec3(6, 3.0f, 7), kBoathouse + Vec3(0, 2.6f, 0), 60 },         { "boathouse_e", kBoathouse + Vec3(16, 1.7f, -6), kBoathouse + Vec3(0, 3, 0), 65 },
            { "glass", kGlasshouse + Vec3(-10, 1.7f, -20), kGlasshouse + Vec3(0, 4.5f, 0), 65 }, { "glass_in", kGlasshouse + Vec3(-10.5f, 1.7f, .4f), kGlasshouse + Vec3(5, 2.8f, 0), 75 },
            { "band", kBandstand + Vec3(-7, 1.7f, -16), kBandstand + Vec3(0, 3.2f, 0), 65 },      { "folly", kFolly + Vec3(-4, 1.7f, -13), kFolly + Vec3(1, 2.4f, 0), 65 },
            { "play", kPlay + Vec3(13, 3.2f, -10), kPlay + Vec3(-2, 1, 1), 65 },                 { "court", kCourt + Vec3(-10, 1.7f, 3), kCourt + Vec3(12, 2, -1), 70 },
            { "chess", kChess + Vec3(4, 1.7f, -6), kChess + Vec3(-2, .6f, 0), 65 },               { "zoo", kZoo + Vec3(17, 2.0f, -3), kZoo + Vec3(0, 1.6f, 2), 70 },
            { "zoo_in", kZoo + Vec3(9, 1.8f, -4), kZoo + Vec3(-2, 1.5f, 6), 75 },                 { "statue", Vec3(-190, 1.7f, 436), Vec3(-181, 3, 447), 65 },
            { "path", Vec3(-215, 1.7f, 452), Vec3(-250, 1, 470), 70 },                            { "path2", Vec3(-150, 1.7f, 640), Vec3(-112, 2, 632), 70 },
            { "rocks", Vec3(-190, 1.7f, 484), Vec3(-166, 1, 478), 65 },                           { "zoo_goats", kZoo + Vec3(3, 1.7f, -4.6f), kZoo + Vec3(7, .6f, -8.3f), 70 },
            { "air_s", c + Vec3(0, 105, -205), c + Vec3(0, 0, -55), 65 },                         { "air_n", c + Vec3(-120, 90, 150), c + Vec3(-20, 0, 20), 70 },
            { "top", c + Vec3(0, 265, -1), c, 62 },                                              { "board", Vec3(-196.6f, 1.6f, 419.4f), Vec3(-200.2f, 1.35f, 419.4f), 60 }, { "kiosk", Vec3(-201, 1.7f, 431), Vec3(-207, 1.5f, 434), 65 }, { "signpost", Vec3(-198, 1.7f, 533.5f), Vec3(-199.6f, 2.5f, 538.2f), 60 } };
        for (const Shot& s : shots) {
            if (argc > 2 && std::strcmp(argv[2], "all") && !std::strstr(argv[2], s.name)) continue;
            char f[96];
            std::snprintf(f, sizeof f, "build_ny/park_%s.bmp", s.name);
            check(nyPicture(scene, s.eye, s.at, s.fov, f), s.name);
        }
    }
    std::printf("%d failed\n", failed);
    return failed != 0;
}
