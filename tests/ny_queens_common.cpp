// ny_queens_common.cpp - what every ny_queens_*.cpp includes: the third borough as a
// place to test in, whether or not it is wired into NewYork.cpp yet.
//
//   Bench b;                       the city, the roads with the borough's added, the plan;
//                                  the plan's houses are solid in b.city
//   audit(b, "park", fairground)   geometry, budgets, clear roads, clear decks, clear houses
//   picture(b, d, "park_globe", eye, to, 60)      build_ny/queens/park_globe.bmp
//
// Included, not compiled: it is a header by another name.
#pragma once
#include "ny_walk.h"
#include "../src/world/QueensKit.h"
#include "../src/world/Sidewalks.h"
#include <cstring>
#include <functional>

namespace qt {
using namespace pm;
using namespace pm::queenspart;

inline int& checks() { static int n = 0; return n; }
inline int& failed() { static int n = 0; return n; }
inline bool check(bool ok, const char* what, double got = 0) {
    ++checks();
    if (!ok) ++failed();
    std::printf("  %s  %s (%.6g)\n", ok ? "ok  " : "FAIL", what, got);
    return ok;
}
inline int done() { std::printf("%d checks, %d failed\n", checks(), failed()); return failed() ? 1 : 0; }

// A block's boxes, trees and iron as NewYork::solidsNear would have them.
inline void blockSolids(const std::vector<NyBlock>& blocks, std::vector<NewYork::Solid>& out) {
    for (const NyBlock& b : blocks) {
        for (const NyBox& x : b.boxes) if (x.solid) out.push_back({ x.center, x.half, Surface::Stone, false, false });
        for (const NyTree& t : b.trees) out.push_back({ t.pos + Vec3(0, 1.5f, 0), Vec3(.17f, 1.5f, .17f), Surface::Wood, false, false });
        for (const CityLamp& l : b.lamps) out.push_back({ Vec3(l.pos.x, .5f * l.pos.y, l.pos.z), Vec3(.09f, .5f * l.pos.y, .09f), Surface::Metal,
            false, false });
        for (const CityFixture& f : b.fixtures) {
            const Vec3 h = f.kind == FixtureKind::Hydrant ? Vec3(.22f, .42f, .24f) : f.kind == FixtureKind::Bin ? Vec3(.31f, .49f, .31f) : Vec3(.35f,
                .59f, .31f);
            out.push_back({ f.base + Vec3(0, h.y, 0), h, Surface::Metal, false, false });
        }
    }
}

struct Bench {
    RoadNet net;
    NewYork city;
    Town    town;
    std::vector<NewYork::Solid> walls;
    // Every lane of the borough's streets, by cells of 5 m, for "is this over a road".
    std::vector<std::vector<Vec3>> lanes;
    static constexpr int kW = 360, kH = 230;
    static int cell(float x, float z) { return (int)clampf((x - 1880) / 5, 0, kW - 1) + kW * (int)clampf((z - 870) / 5, 0, kH - 1); }

    Bench() {
        NewYork::layRoads(net);
        bool there = false;
        for (int i = 0; i < net.linkCount(); ++i) there = there || !std::strcmp(net.streetName(i), "Meridian Bridge");
        if (!there) { queens::layRoads(net); net.finish(0x4E5943u); }
        town = queens::plan();
        city.build(net);
        blockSolids(town.blocks, walls);
        if (!there) city.addSolids(walls);
        lanes.resize((size_t)(kW * kH));
        for (int i = 0; i < net.linkCount(); ++i) {
            const RoadLink& L = net.link(i);
            if (L.fast() || net.node(L.a).pos.x < 1900 || net.node(L.b).pos.z < 900) continue;
            for (int k = 0; k < 2; ++k) for (int j = 0; j < L.lanes[k]; ++j) {
                const LaneRef r{ i, k, j };
                for (float s = 0; s < net.laneLength(r); s += 1.5f) { const Vec3 p = net.lanePoint(r, s);
                    lanes[(size_t)cell(p.x, p.z)].push_back(p); }
            }
        }
    }
    Here here() const { return { city, net, town }; }
    bool overLane(const Vec3& p, float wide = 1.25f) const {
        for (int dx = -1; dx <= 1; ++dx) for (int dz = -1; dz <= 1; ++dz)
            for (const Vec3& q : lanes[(size_t)cell(p.x + 5.0f * (float)dx,
                p.z + 5.0f * (float)dz)]) if (std::fabs(q.x - p.x) < wide && std::fabs(q.z - p.z) < wide) return true;
        return false;
    }
};

using Make = std::function<void(const Here&, NyDetail&)>;
struct Budget { size_t whole = 600000, always = 150000, near_ = 60000; int solids = 700; };

inline NyDetail made(const Bench& b, const Make& make) { NyDetail d; make(b.here(), d); return d; }

// Everything that can be said of a piece without knowing what it is.
inline NyDetail audit(const Bench& b, const char* name, const Make& make, const Budget& cap = Budget()) {
    std::printf("== %s\n", name);
    NyDetail d = made(b, make);
    {
        const NyFaults f = nyCheck(d);
        check(f.all() == 0, "geometry is sound: faults", f.all());
        const NyDetail e = made(b, make);
        bool same = d.parts.size() == e.parts.size() && d.solids.size() == e.solids.size() && d.lamps.size() == e.lamps.size();
        for (size_t i = 0; same && i < d.parts.size(); ++i)
            for (int s = 0; s < (int)NySkin::Count; ++s) {
                const auto &p = d.parts[i].skin[s].verts, &q = e.parts[i].skin[s].verts;
                same = same && p.size() == q.size() && (p.empty() || !std::memcmp(p.data(), q.data(), p.size() * sizeof(p[0])));
            }
        check(same, "the same twice running", (double)d.parts.size());
    }
    // ---- triangles ----
    size_t whole = 0, always = 0, worst = 0;
    Vec3 where;
    struct Patch { Vec3 lo, hi; float range; size_t tris; };
    std::vector<Patch> patches;
    for (const NyPart& p : d.parts) {
        whole += p.tris();
        if (p.range <= 0) { always += p.tris(); continue; }
        Patch q{ Vec3(1e9f, 1e9f, 1e9f), Vec3(-1e9f, -1e9f, -1e9f), p.range, p.tris() };
        p.bounds(q.lo, q.hi);
        patches.push_back(q);
    }
    for (float x = 1890; x < 3620; x += 24)
        for (float z = 900; z < 2010; z += 24) {
            size_t n = 0;
            for (const Patch& q : patches) if (sq(std::max({ q.lo.x - x, x - q.hi.x, 0.0f })) + sq(std::max({ q.lo.z - z, z - q.hi.z,
                0.0f })) < sq(q.range)) n += q.tris;
            if (n > worst) { worst = n; where = Vec3(x, 0, z); }
        }
    std::printf("        %zu parts; most within range at %.0f %.0f\n", d.parts.size(), where.x, where.z);
    check(whole <= cap.whole, "triangles in all", (double)whole);
    check(always <= cap.always, "triangles always drawn", (double)always);
    check(worst <= cap.near_, "most triangles within range of one place", (double)worst);
    // ---- solids ----
    int thin = 0, most = 0;
    for (const NewYork::Solid& s : d.solids) if ((std::min(s.half.x,
        s.half.z) < .029f || s.half.y < .05f) && thin++ < 4) std::printf("        thin solid at %.1f %.1f %.1f\n", s.center.x, s.center.y,
        s.center.z);
    check(thin == 0, "solids too thin to matter", thin);
    const float R = b.city.cfg.solidLoad;
    for (float x = 1900; x < 3600; x += 40)
        for (float z = 920; z < 2000; z += 40) {
            int n = 0;
            for (const NewYork::Solid& s : d.solids) if (sq(std::max(std::fabs(s.center.x - x) - s.half.x,
                0.0f)) + sq(std::max(std::fabs(s.center.z - z) - s.half.z, 0.0f)) < R * R) ++n;
            if (n > most) { most = n; where = Vec3(x, 0, z); }
        }
    std::printf("        %zu solids; most round %.0f %.0f\n", d.solids.size(), where.x, where.z);
    check(most <= cap.solids, "most of its own solids round one place", most);
    // ---- roads ----
    int hang = 0, stand = 0, deck = 0, out = 0, inside = 0;
    for (const NyPart& p : d.parts)
        for (const SimpleMeshData& m : p.skin)
            for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
                const Vec3 A = m.verts[m.idx[i]].pos, B = m.verts[m.idx[i + 1]].pos, C = m.verts[m.idx[i + 2]].pos, mid = (A + B + C) * (1 / 3.0f);
                for (const Vec3& q : { A, B, C, mid })
                    if (q.y > .25f && q.y < 5.4f && q.x > 1890 && b.overLane(q)) {
                        if (hang++ < 5) std::printf("        over a lane: %.1f %.1f %.1f\n", q.x, q.y, q.z); break; }
                DeckHit h;
                if (mid.x > 1880 && std::fabs(mid.z - kBridgeZ) < 8.0f && mid.x < kBridgeDown && b.city.decks().below(mid.x, mid.z, 60,
                    h) && mid.y > h.y + .3f && mid.y < h.y + 5.0f && deck++ < 5)
                    std::printf("        on the bridge's road: %.1f %.1f %.1f\n", mid.x, mid.y, mid.z);
            }
    for (const NewYork::Solid& s : d.solids) {
        if (s.center.x > 1890 && (s.center.z + s.half.z < 900 || s.center.x - s.half.x > 4300)) ++out;
        if (s.center.y - s.half.y > 5.4f || s.center.x < 1890) continue;
        bool hit = false;
        for (float x = s.center.x - s.half.x; !hit && x <= s.center.x + s.half.x + .01f; x += std::max(.5f, std::min(2.0f, 2 * s.half.x)))
            for (float z = s.center.z - s.half.z; !hit && z <= s.center.z + s.half.z + .01f;
                z += std::max(.5f, std::min(2.0f, 2 * s.half.z))) hit = b.overLane(Vec3(x, 0, z));
        if (hit && stand++ < 5) std::printf("        stands in a lane: %.1f %.1f %.1f\n", s.center.x, s.center.y, s.center.z);
    }
    // Deep inside a house of the plan: a clash. A hand's breadth in its wall is a fitting.
    for (const NewYork::Solid& s : d.solids)
        for (const House& h : b.town.houses) {
            const float in = std::min({ s.center.x + s.half.x - h.at.x0, h.at.x1 - s.center.x + s.half.x, s.center.z + s.half.z - h.at.z0,
                h.at.z1 - s.center.z + s.half.z });
            if (in > .6f && s.center.y - s.half.y < h.high - .3f) { if (inside++ < 5) std::printf("        in a house: %.1f %.1f %.1f\n", s.center.x,
                s.center.y, s.center.z); break; }
        }
    check(hang == 0, "triangles hanging over a street under 5.4 m", hang);
    check(stand == 0, "solids standing in a street", stand);
    check(deck == 0, "triangles in the way on the bridge's road", deck);
    check(inside == 0, "solids inside the plan's houses", inside);
    check(out == 0, "solids outside the borough", out);
    std::printf("        %zu lamps, %zu rooms, %zu places, %zu labels\n", d.lamps.size(), d.rooms.size(), d.places.size(), d.labels.size());
    for (const NyPlace& p : d.places) {
        bool stuck = false;
        for (const NewYork::Solid& s : d.solids)
            stuck = stuck || (std::fabs(p.pos.x - s.center.x) < s.half.x && std::fabs(p.pos.z - s.center.z) < s.half.z && s.center.y + s.half.y > p.pos.y + .45f && s.center.y - s.half.y < p.pos.y + 1.6f);
        if (stuck) check(false, p.name, p.pos.x);
    }
    return d;
}

// Can a body get from `from` to every one of `to`? `d` is the piece; the city's houses are walls.
inline bool walk(const Bench& b, const NyDetail& d, const char* what, const Vec3& lo, const Vec3& hi, const Vec3& from, const std::vector<Vec3>& to) {
    NyWalker body(b.city, d, lo, hi);
    body.flood(from);
    int missed = 0;
    for (const Vec3& t : to) if (!body.reached(t)) { ++missed; std::printf("        not reached: %.1f %.1f %.1f\n", t.x, t.y, t.z); }
    return check(missed == 0, what, missed);
}

// The borough round a piece, as plainly as the plan has it: walls with dark panes, kerbs, trees.
inline std::vector<NyPart> standIn(const Bench& b) {
    std::vector<NyPart> out = nyStandIn(b.city);
    out.emplace_back();
    NyPart& p = out.back();
    for (const NyBlock& q : b.town.blocks) {
        nymesh::box(p.of(NySkin::Pavement), Vec3(.5f * (q.px0 + q.px1), -.008f, .5f * (q.pz0 + q.pz1)), Vec3(.5f * (q.px1 - q.px0), .012f,
            .5f * (q.pz1 - q.pz0)), Vec3(.5f, .5f, .48f));
        for (const NyBox& x : q.boxes) if (x.drawn) nymesh::box(p.of(x.skin), x.center, x.half, x.tint);
        for (const CityFacade& f : q.facades)
            for (int s = 0; s < 4; ++s) {
                if (!(f.faces & (1 << s))) continue;
                const Vec3 o = s == 0 ? f.out : s == 1 ? -f.out : s == 2 ? cross(Vec3(0, 1, 0), f.out) : -cross(Vec3(0, 1, 0), f.out),
                    r = cross(Vec3(0, 1, 0), o);
                const float w = std::fabs(dot(r, f.half)), d = std::fabs(dot(o, f.half));
                const int n = std::max(1, (int)(2 * w / 2.7f)), m = std::max(1, (int)(2 * f.half.y / 3.0f));
                for (int i = 0; i < n; ++i) for (int j = 0; j < m; ++j) {
                    const Vec3 c = f.center + o * (d + .02f) + r * (w * (2.0f * ((float)i + .5f) / (float)n - 1)) + Vec3(0,
                        f.half.y * (2.0f * ((float)j + .55f) / (float)m - 1), 0);
                    nymesh::facing(p.of(NySkin::Metal), o, c - r * .5f - Vec3(0, .8f, 0), c + r * .5f - Vec3(0, .8f, 0), c + r * .5f + Vec3(0, .8f,
                        0), c - r * .5f + Vec3(0, .8f, 0), Vec3(.06f, .08f, .10f));
                }
            }
        for (const CityLamp& l : q.lamps) nymesh::rod(p.of(NySkin::Metal), Vec3(l.pos.x, 0, l.pos.z), l.pos, .07f, .05f, Vec3(.1f, .12f, .12f), 5);
    }
    return out;
}
inline void trees(NyPart& p, const std::vector<NyTree>& all) {
    for (const NyTree& t : all) {
        nymesh::rod(p.of(NySkin::Wood), t.pos, t.pos + Vec3(0, .5f * t.height, 0), .16f, .1f, Vec3(.2f, .15f, .1f), 6);
        nymesh::ball(p.of(NySkin::Grass), t.pos + Vec3(0, .68f * t.height, 0), Vec3(t.radius, .32f * t.height, t.radius) * .8f, Vec3(.7f, .9f, .5f),
            5, 8);
    }
}
inline void picture(const Bench& b, const NyDetail& d, const char* name, const Vec3& eye, const Vec3& to, float fov) {
    static const std::vector<NyPart> round = standIn(b);
    std::vector<NyPart> all = round;
    all.insert(all.end(), d.parts.begin(), d.parts.end());
    for (const NyBlock& q : b.town.blocks) trees(all[0], q.trees);
    trees(all[0], d.trees);
    char file[96];
    std::snprintf(file, sizeof(file), "%s.bmp", name);
    nyPicture(all, eye, to, fov, file);
}

// A ride by itself: sound models, and nothing that jumps or is thrown about.
struct Motion { double from = 1000, seconds = 600; float topSpeed = 30, topPull = 60, hour = 14; size_t drawn = 90000; float low = -9; };
inline void motion(const char* name, std::unique_ptr<Ride> (*make)(), const Motion& lim = Motion()) {
    std::printf("== %s, moving\n", name);
    auto ride = make();
    std::vector<NyModel> models;
    ride->models(models);
    std::vector<NyPart> parts;
    size_t drawn = 0;
    ride->pose(models, lim.from, lim.hour);
    for (const NyModel& k : models) { parts.push_back(k.part); drawn += k.part.tris() * k.at.size(); }
    for (size_t i = 0; i < parts.size(); ++i) if (nyCheck({ parts[i] }, false).all()) std::printf("        model %zu is not sound\n", i);
    check(nyCheck(parts).all() == 0, "models are sound", (double)models.size());
    check(drawn <= lim.drawn, "triangles drawn if all were in sight", (double)drawn);
    const float dt = 1 / 60.0f;
    const Vec3 probe[2] = { Vec3(0, 0, 0), Vec3(.7f, .7f, .7f) };
    std::vector<Vec3> last, step;
    std::vector<size_t> count;
    int jumps = 0, jerks = 0, sunk = 0;
    float top = 0;
    for (int f = 0; f < (int)(lim.seconds * 60); ++f) {
        ride->pose(models, lim.from + (double)f / 60.0, lim.hour);
        size_t n = 0;
        std::vector<size_t> now;
        for (const NyModel& k : models) now.push_back(k.at.size());
        const bool fresh = now != count;                 // something came or went: compare from the next frame on
        count = now;
        for (size_t k = 0; k < models.size(); ++k)
            for (const Mat4& a : models[k].at)
                for (const Vec3& q : probe) {
                    const Vec3 p = transformPoint(a, q);
                    if (last.size() <= n) { last.push_back(p); step.push_back(Vec3()); }
                    if (!fresh && f) {
                        const Vec3 d = p - last[n];
                        top = std::max(top, length(d) / dt);
                        if (length(d) > lim.topSpeed * dt && jumps++ < 4) std::printf("        model %zu at %.2f s: %.1f m/s at %.1f %.1f %.1f\n", k,
                            (double)f / 60.0, length(d) / dt, p.x, p.y, p.z);
                        if (f > 2 && length(step[n]) > 0 && length(d - step[n]) > lim.topPull * dt * dt + .003f && jerks++ < 4)
                            std::printf("        model %zu at %.2f s: pushed at %.1f %.1f %.1f\n", k, (double)f / 60.0, p.x, p.y, p.z);
                        step[n] = d;
                    } else step[n] = Vec3();
                    if (p.y < lim.low) ++sunk;
                    last[n] = p;
                    ++n;
                }
    }
    std::printf("        fastest thing %.1f m/s\n", top);
    check(jumps == 0, "jumps between two frames", jumps);
    check(jerks == 0, "pushes harder than a machine gives", jerks);
    check(sunk == 0, "sinks", sunk);
    std::vector<Mat4> a, c;
    ride->pose(models, 1234.5, 9);
    for (const NyModel& k : models) a.insert(a.end(), k.at.begin(), k.at.end());
    auto other = make();
    std::vector<NyModel> more;
    other->models(more);
    other->pose(more, 99999, 20);
    other->pose(more, 1234.5, 9);
    for (const NyModel& k : more) c.insert(c.end(), k.at.begin(), k.at.end());
    check(a.size() == c.size() && (a.empty() || !std::memcmp(a.data(), c.data(), a.size() * sizeof(Mat4))), "position is a function of time alone",
        (double)a.size());
}
inline void addRide(NyDetail& d, std::unique_ptr<Ride> (*make)(), double seconds, float hour) {
    struct One : NyMover { void update(double, float, const Vec3&) override {} } m;
    auto ride = make();
    ride->models(m.models);
    ride->pose(m.models, seconds, hour);
    nyAppendMover(d.parts, m);
}
inline bool wants(int argc, char** argv, const char* word) { for (int i = 1; i < argc; ++i) if (!std::strcmp(argv[i], word)) return true;
    return false; }
} // namespace qt
