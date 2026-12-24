// The waterfront: its geometry, that it can be walked, and that nothing afloat or in
// the air ever touches anything. `ny_harbour.exe look` also writes the pictures.
#include "ny_walk.h"
#include "../src/world/NyHarbour.h"
#include "../src/world/NyHarbourMove.h"
#include "../src/world/Roads.h"
#include <cstring>
using namespace pm;
using namespace pm::nyharbour;

namespace {
int failed = 0;
void check(bool ok, const char* what) { std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what); failed += !ok; }

// A box turned about the upright axis, and one that is not.
struct Hold { Vec3 c, r, f; float hx, hz, y0, y1; };
Hold holdOf(const NyModel& m, const Mat4& at) {
    Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
    m.part.bounds(lo, hi);
    Hold h;
    const Vec3 o = transformPoint(at, Vec3());
    h.f = transformPoint(at, Vec3(0, 0, 1)) - o; h.f.y = 0; h.f = normalize(h.f);
    h.r = cross(Vec3(0, 1, 0), h.f);
    h.c = o + h.r * (0.5f * (lo.x + hi.x)) + h.f * (0.5f * (lo.z + hi.z));
    h.hx = 0.5f * (hi.x - lo.x); h.hz = 0.5f * (hi.z - lo.z);
    h.y0 = o.y + lo.y; h.y1 = o.y + hi.y;
    return h;
}
bool touch(const Hold& a, const Hold& b) {
    if (a.y1 < b.y0 || b.y1 < a.y0) return false;
    const Vec3 d = b.c - a.c;
    for (const Vec3& n : { a.r, a.f, b.r, b.f }) {
        const float ra = a.hx * std::fabs(dot(a.r, n)) + a.hz * std::fabs(dot(a.f, n)), rb = b.hx * std::fabs(dot(b.r, n)) + b.hz * std::fabs(dot(b.f, n));
        if (std::fabs(d.x * n.x + d.z * n.z) > ra + rb) return false;
    }
    return true;
}
Hold boxed(const Vec3& c, const Vec3& h) { return { c, Vec3(1, 0, 0), Vec3(0, 0, 1), h.x, h.z, c.y - h.y, c.y + h.y }; }
}

int main(int argc, char** argv) {
    static RoadNet net;
    static NewYork city;
    NewYork::layRoads(net);
    city.build(net);
    NyDetail d, again;
    buildNyHarbour(city, net, d);
    buildNyHarbour(city, net, again);

    // ---- geometry and what it costs -----------------------------------------
    check(nyCheck(d).all() == 0, "geometry is sound");
    size_t all = 0, beyond = 0, twice = 0, vertsA = 0, vertsB = 0;
    bool same = d.parts.size() == again.parts.size();
    for (size_t i = 0; i < d.parts.size(); ++i) {
        const NyPart& p = d.parts[i];
        Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
        p.bounds(lo, hi);
        const bool far_ = hi.x < -640 || lo.x > 1600 || lo.z > 959 || hi.z < -959 || (hi.x - lo.x > 200);
        (far_ ? beyond : all) += p.tris();
        if (same) for (int s = 0; s < (int)NySkin::Count; ++s) {
            const auto &a = p.skin[s].verts, &b = again.parts[i].skin[s].verts;
            vertsA += a.size(); vertsB += b.size();
            if (a.size() == b.size()) for (size_t k = 0; k < a.size(); ++k) twice += a[k].pos.x != b[k].pos.x || a[k].pos.y != b[k].pos.y || a[k].pos.z != b[k].pos.z;
        }
    }
    check(same && vertsA == vertsB && twice == 0 && d.solids.size() == again.solids.size(), "the same twice running");
    std::printf("        waterfront %zu triangles, beyond the district %zu; %zu solids, %zu lamps\n", all, beyond, d.solids.size(), d.lamps.size());
    check(all < 600000, "waterfront under 600,000 triangles");
    check(beyond < 120000, "far shore under 120,000 triangles");
    int most = 0;
    size_t dense = 0;
    for (float z = -960; z <= 960; z += 20) {
        const Vec3 at(800, 0, z);
        int n = 0;
        for (const NewYork::Solid& s : d.solids) {
            const float x = std::max(std::fabs(s.center.x - at.x) - s.half.x, 0.0f), y = std::max(std::fabs(s.center.z - at.z) - s.half.z, 0.0f);
            n += x * x + y * y < 95 * 95;
        }
        most = std::max(most, n);
        size_t t = 0;
        for (const NyPart& p : d.parts) {
            Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
            p.bounds(lo, hi);
            const float x = std::max(std::max(lo.x - at.x, at.x - hi.x), 0.0f), y = std::max(std::max(lo.z - at.z, at.z - hi.z), 0.0f);
            if (p.range > 0 && x * x + y * y < p.range * p.range) t += p.tris();
        }
        dense = std::max(dense, t);
    }
    std::printf("        at most %d solids within 95 m, %zu triangles of the ranged patches in range\n", most, dense);
    check(most < 450, "solids fit the pool");
    check(dense < 60000, "ranged patches under 60,000 triangles at any one place");

    // ---- where it stands ------------------------------------------------------
    int road = 0, thin = 0, inDeck = 0;
    std::vector<Decks::Solid> decks = city.decks().solids();
    for (const NewYork::Solid& s : d.solids) {
        road += s.center.x - s.half.x < 760.0f;
        thin += std::min(s.half.x, s.half.z) < 0.03f || s.half.y < 0.1f;
        for (const Decks::Solid& k : decks) inDeck += touch(boxed(s.center, s.half), boxed(k.center, k.half));
        for (const NyBox& k : city.landmarks()) inDeck += k.solid && touch(boxed(s.center, s.half), boxed(k.center, k.half));
    }
    int stray = 0;
    for (const NyPart& p : d.parts)
        for (const SimpleMeshData& m : p.skin) for (const SimpleVertex& v : m.verts)
            stray += v.pos.x > -640 && v.pos.x < 760.5f && std::fabs(v.pos.z) < 1005 && v.pos.y > -0.5f;
    check(road == 0 && stray == 0, "nothing over a road or off the river's edge");
    check(thin == 0, "no solid too thin to matter");
    check(inDeck == 0, "nothing in a highway, the bridge or its anchorage");

    // ---- on foot from the promenade -------------------------------------------
    struct Trip { const char* name; Vec3 lo, hi, from; std::vector<Vec3> to; };
    const float D = kDeck, F = kWater + .5f;
    const std::vector<Trip> trips = {
        { "cargo dock: the crane, the yard, the lanes", Vec3(755, 0, -875), Vec3(850, 0, -660), Vec3(758, 0, -768), { Vec3(830, D, -782), Vec3(790, D, -765), Vec3(840, D, -670), Vec3(793, D, -835) } },
        { "timber pier: through the shed to the end, the steps to the water", Vec3(755, 0, -495), Vec3(882, 0, -460), Vec3(758, 0, -480), { Vec3(820, D, -480), Vec3(875, D, -480), Vec3(866, D - .19f * 12, -470 + .34f * 12.5f) } },
        { "finger pier: the pavilion, the far rail, the steps to the water", Vec3(755, 0, -260), Vec3(908, 0, -208), Vec3(758, 0, -240), { Vec3(891, D, -240), Vec3(904, D, -230), Vec3(839.5f, D - .19f * 12, -252 - .34f * 12.5f) } },
        { "the ship: over the rail, along the deck, forward and aft", Vec3(755, 0, -260), Vec3(908, 0, -208), Vec3(758, 0, -240), { Vec3(843, 1.84f, -221.5f), Vec3(851, 1.84f, -216.5f), Vec3(872, 2.4f, -219.9f), Vec3(810, 2.21f, -219.9f) } },
        { "ferry house: the hall, both gates", Vec3(755, 0, -40), Vec3(815, 0, 40), Vec3(758, 0, 0), { Vec3(789, D, 0), Vec3(808, D, -14), Vec3(808, D, 14), Vec3(789, D, -27) } },
        { "marina: down the brow, along the floats", Vec3(755, 0, 425), Vec3(880, 0, 470), Vec3(758, 0, 448), { Vec3(872, F, 448), Vec3(794, F, 459), Vec3(870.8f, F, 437), Vec3(770, D, 440) } },
        { "floating bath: round the pool and into it", Vec3(755, 0, 634), Vec3(804, 0, 710), Vec3(758, 0, 672), { Vec3(796, D, 700), Vec3(787, D, 648), Vec3(784, .35f, 678) } } };
    for (const Trip& t : trips) {
        NyWalker w(city, d, t.lo, t.hi);
        const int n = w.flood(t.from);
        bool ok = n > 0;
        for (const Vec3& p : t.to) if (!w.reached(p)) { ok = false; std::printf("        not reached: %.1f %.2f %.1f (of %d)\n", p.x, p.y, p.z, n); }
        check(ok, t.name);
    }
    {
        NyWalker w(city, d, Vec3(915, 0, 790), Vec3(945, 0, 812));
        w.flood(Vec3(919.0f, -1.0f, 800));
        check(w.reached(Vec3(923.5f, 1.05f, 800)), "lighthouse: out of the water and up to the door");
    }

    // ---- everything that moves ------------------------------------------------
    std::unique_ptr<NyMover> made = makeNyHarbour();
    HarbourMover& m = static_cast<HarbourMover&>(*made);
    NyFaults faults;
    size_t moving = 0, copies = 0;
    {
        std::vector<NyPart> parts;
        for (NyModel& k : m.models) { parts.push_back(k.part); parts.back().range = 0; moving += k.part.tris(); copies += k.at.size() * k.part.tris(); }
        faults = nyCheck(parts);
    }
    check(faults.all() == 0, "models are sound");
    std::printf("        %zu models, %zu triangles, %zu drawn if all were in sight\n", m.models.size(), moving, copies);
    // No jumps: a minute of frames at each turn of the timetable and four seconds every half minute.
    int jumps = 0, twitch = 0;
    double steps = 0;
    std::vector<std::vector<Mat4>> last(m.models.size());
    auto window = [&](double from, double len) {
        for (auto& l : last) l.clear();
        for (int i = 0; i < (int)(len * 60); ++i, ++steps) {
            m.update(from + i / 60.0, 12, Vec3());
            for (size_t k = 0; k < m.models.size(); ++k) {
                const std::vector<Mat4>& at = m.models[k].at;
                if (m.kind[k] != Craft::Wake && !last[k].empty()) {
                    if (at.size() != last[k].size()) { ++jumps; continue; }
                    const float most_ = m.kind[k] == Craft::Buoy ? .02f : m.kind[k] == Craft::Boat ? .22f : .95f;
                    for (size_t c = 0; c < at.size(); ++c) {
                        jumps += length(transformPoint(at[c], Vec3()) - transformPoint(last[k][c], Vec3())) > most_;
                        if (m.kind[k] == Craft::Part) continue;
                        for (const Vec3& a : { Vec3(1, 0, 0), Vec3(0, 0, 1) })
                            twitch += length(transformPoint(at[c], a) - transformPoint(at[c], Vec3()) - transformPoint(last[k][c], a) + transformPoint(last[k][c], Vec3())) > .035f;
                    }
                }
                last[k] = at;
            }
        }
    };
    for (double t = 0; t < 3600; t += 30) window(t + 7.3, 4);
    for (double t : { 0.0, 180.0, 300.0, 480.0, 600.0, 1200.0, 3600.0 }) window(std::max(0.0, t - 10), 20);
    std::printf("        %.0f frames looked at: %d jumps, %d twitches\n", steps, jumps, twitch);
    check(jumps == 0 && twitch == 0, "nothing jumps between two frames, all through an hour");

    // Touching: every second and a third of an hour, against each other, the solids, and
    // every corner of the still geometry low enough or high enough to be hit.
    std::vector<Hold> walls;
    for (const NewYork::Solid& s : d.solids) walls.push_back(boxed(s.center, s.half));
    for (const NyBox& k : city.landmarks()) walls.push_back(boxed(k.center, k.half));
    for (const Decks::Solid& k : decks) if (k.center.x > 760) walls.push_back(boxed(k.center, k.half));
    walls.push_back(boxed(Vec3(ny::kIslandX, 0, ny::kCrossZ), Vec3(ny::kIslandR, 10, ny::kIslandR)));
    walls.push_back(boxed(Vec3(365, 0, 0), Vec3(400, 1, 3000)));      // the land
    walls.push_back(boxed(Vec3(kBankX + 300, 0, 0), Vec3(300, 1, 3000)));
    std::map<std::pair<int, int>, std::vector<Vec3>> corners;
    for (const NyPart& p : d.parts) for (const SimpleMeshData& s : p.skin) for (const SimpleVertex& v : s.verts)
        if (v.pos.x > 760 && v.pos.y > -2.5f) corners[{ (int)std::floor(v.pos.x / 8), (int)std::floor(v.pos.z / 8) }].push_back(v.pos);
    int bumps = 0, scrapes = 0, meet = 0, low = 0;
    for (double t = 0; t < 3600; t += 4.0 / 3) {
        m.update(t, 12, Vec3());
        std::vector<Hold> h;
        std::vector<Craft> what;
        for (size_t k = 0; k < m.models.size(); ++k) if (m.kind[k] == Craft::Boat || m.kind[k] == Craft::Flyer || m.kind[k] == Craft::Buoy)
            for (const Mat4& at : m.models[k].at) { h.push_back(holdOf(m.models[k], at)); what.push_back(m.kind[k]); }
        for (size_t i = 0; i < h.size(); ++i) {
            for (size_t k = i + 1; k < h.size(); ++k) if (touch(h[i], h[k])) { if (!meet++) std::printf("        meet at %.1f s: %.0f %.0f and %.0f %.0f\n", t, h[i].c.x, h[i].c.z, h[k].c.x, h[k].c.z); }
            const bool roofs = h[i].c.x < 765;
            low += what[i] == Craft::Flyer && roofs && h[i].y0 < 340;
            const float reach = h[i].hx + h[i].hz;
            for (const Hold& w : walls)
                if (std::fabs(w.c.x - h[i].c.x) < reach + w.hx && std::fabs(w.c.z - h[i].c.z) < reach + w.hz && touch(h[i], w)) { if (!bumps++) std::printf("        bump at %.1f s: %.0f %.0f\n", t, h[i].c.x, h[i].c.z); }
            for (int x = (int)std::floor((h[i].c.x - reach) / 8); x <= (int)std::floor((h[i].c.x + reach) / 8); ++x)
                for (int z = (int)std::floor((h[i].c.z - reach) / 8); z <= (int)std::floor((h[i].c.z + reach) / 8); ++z) {
                    const auto f = corners.find({ x, z });
                    if (f == corners.end()) continue;
                    for (const Vec3& v : f->second) {
                        const Vec3 e = v - h[i].c;
                        if (std::fabs(dot(e, h[i].r)) < h[i].hx && std::fabs(dot(e, h[i].f)) < h[i].hz && v.y > h[i].y0 && v.y < h[i].y1 && !scrapes++)
                            std::printf("        scrape at %.1f s: %.1f %.1f %.1f\n", t, v.x, v.y, v.z);
                    }
                }
        }
    }
    check(meet == 0, "no two boats, birds or helicopters ever meet");
    check(bumps == 0, "none touches land, a pier, the island or the bridge");
    check(scrapes == 0, "none touches a pile, a rope or a moored boat");
    check(low == 0, "over the land nothing flies under 340 m");
    {
        std::unique_ptr<NyMover> other = makeNyHarbour();
        other->update(2222.2, 3, Vec3(9, 9, 9));
        m.update(17.0, 12, Vec3());
        m.update(2222.2, 12, Vec3());
        bool equal = true;
        for (size_t k = 0; k < m.models.size(); ++k) for (size_t c = 0; c < m.models[k].at.size(); ++c)
            equal = equal && std::memcmp(&m.models[k].at[c], &other->models[k].at[c], sizeof(Mat4)) == 0;
        check(equal, "position is a function of time alone");
    }

    // ---- pictures ---------------------------------------------------------------
    if (argc > 1 && !std::strcmp(argv[1], "look")) {
        std::vector<NyPart> scene = nyStandIn(city);
        for (NyPart& p : d.parts) scene.push_back(std::move(p));
        m.update(argc > 3 ? std::atof(argv[3]) : 95.0, 12, Vec3());
        nyAppendMover(scene, m);
        struct Shot { const char* name; Vec3 eye, at; float fov; };
        const std::vector<Shot> shots = {
            { "walk_n", Vec3(755, 1.7f, -300), Vec3(790, 6, -200), 65 },     { "walk_s", Vec3(755, 1.7f, 60), Vec3(785, 5, -40), 65 },
            { "ferry_e", Vec3(900, 14, 70), Vec3(815, 6, 0), 60 },          { "ferry_in", Vec3(777, 2.9f, 9), Vec3(797, 4, -10), 75 },
            { "ferry_front", Vec3(728, 1.7f, 0), Vec3(780, 9, 0), 65 },     { "pier", Vec3(782, 2.9f, -243), Vec3(860, 5, -236), 70 },
            { "pavilion", Vec3(868, 2.9f, -246), Vec3(893, 5, -239), 65 },  { "ship", Vec3(905, 9, -160), Vec3(845, 14, -220), 60 },
            { "ship_deck", Vec3(836, 3.6f, -222.6f), Vec3(880, 7, -219), 75 }, { "ship_name", Vec3(790, 3, -205), Vec3(815, 5, -222), 60 },
            { "timber", Vec3(748, 1.7f, -468), Vec3(800, 5, -482), 65 },    { "timber_in", Vec3(790, 2.9f, -481), Vec3(850, 4, -478), 70 },
            { "timber_end", Vec3(925, 6, -440), Vec3(860, 3, -480), 60 },   { "dock", Vec3(770, 2.9f, -768), Vec3(850, 14, -786), 75 },
            { "dock_air", Vec3(930, 60, -640), Vec3(820, 5, -760), 60 },    { "marina", Vec3(784, 3.0f, 440), Vec3(850, 1, 452), 70 },
            { "marina_air", Vec3(900, 30, 400), Vec3(820, 0, 450), 60 },    { "bath", Vec3(776, 2.9f, 660), Vec3(795, 2, 690), 75 },
            { "bath_air", Vec3(840, 28, 630), Vec3(786, 0, 675), 60 },      { "light", Vec3(900, 4, 790), Vec3(930, 6, 800), 60 },
            { "deck_e", Vec3(1000, 20.5f, 245), Vec3(1700, 30, 240), 70 },     { "deck_ne", Vec3(1000, 18, 252), Vec3(1500, 45, 900), 70 },
            { "deck_n", Vec3(1000, 18, 252), Vec3(1050, 45, 1200), 70 },    { "deck_nw", Vec3(1000, 18, 252), Vec3(500, 45, 900), 70 },
            { "deck_sw", Vec3(1000, 18, 228), Vec3(600, 45, -400), 70 },    { "deck_s", Vec3(1000, 18, 228), Vec3(1050, 40, -900), 70 },
            { "deck_se", Vec3(1000, 18, 228), Vec3(1500, 40, -500), 70 },   { "ave_n", Vec3(-60, 1.7f, 700), Vec3(-60, 25, 960), 65 },
            { "ave_s", Vec3(200, 1.7f, -700), Vec3(200, 25, -960), 65 },    { "street_w", Vec3(-420, 1.7f, -400), Vec3(-600, 25, -400), 65 },
            { "street_e", Vec3(560, 1.7f, -160), Vec3(800, 6, -160), 65 },  { "air", Vec3(500, 420, -900), Vec3(900, 0, 100), 70 },
            { "far_bank", Vec3(1560, 6, -60), Vec3(1760, 18, 40), 65 },     { "over_w", Vec3(-200, 160, 0), Vec3(-1200, 60, 100), 70 },
            { "ferry_mid", Vec3(1190, 9, 85), Vec3(1230, 5, 34), 65 },      { "tug", Vec3(0, 0, 0), Vec3(0, 0, 0), 60 },
            { "tour", Vec3(0, 0, 0), Vec3(0, 0, 0), 60 },                   { "yacht", Vec3(0, 0, 0), Vec3(0, 0, 0), 60 },
            { "heli", Vec3(0, 0, 0), Vec3(0, 0, 0), 60 } };
        for (Shot s : shots) {
            if (argc > 2 && std::strcmp(argv[2], "all") && !std::strstr(argv[2], s.name)) continue;
            auto beside = [&](size_t model, const Vec3& off) { s.at = transformPoint(m.models[model].at[0], Vec3(0, 3, 0)); s.eye = s.at + off; };
            if (!std::strcmp(s.name, "tug")) beside(1, Vec3(38, 8, 55));
            if (!std::strcmp(s.name, "tour")) beside(3, Vec3(18, 5, 26));
            if (!std::strcmp(s.name, "yacht")) beside(4, Vec3(9, 2, 14));
            if (!std::strcmp(s.name, "heli")) beside(16, Vec3(7, 2, 10));
            char f[96];
            std::snprintf(f, sizeof f, "build_ny/harbour_%s.bmp", s.name);
            check(nyPicture(scene, s.eye, s.at, s.fov, f), s.name);
        }
    }
    std::printf("%d failed\n", failed);
    return failed != 0;
}
