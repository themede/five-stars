#define _CRT_SECURE_NO_WARNINGS
// ny_signs.cpp - the signs in their places: nothing in the way, no overlap, the cost,
// and pictures of a dozen streets.   build_ny/neon/signs.sh [picture numbers | none]
#include "../src/world/NyParts.h"
#include "../src/world/NySignsSpace.h"
#include "../src/world/CityRender.h"
#include "../src/world/Roads.h"
#include "ny_signs_view.cpp"
#include "ny_view.h"
#include <chrono>
#include <cstdlib>
#include <set>
using namespace nysign;
// CityRender is linked for the shape of its facades; nothing here draws with it.
namespace pm {
bool Renderer::addLight(const PunctualLight&) { return false; }
GpuMesh Renderer::createSimpleMesh(const std::vector<SimpleVertex>&, const std::vector<uint32_t>&) { return {}; }
void GpuMesh::release() {}
void Renderer::drawStatic(const GpuMesh&, const Mat4&, const Vec3&, bool, float) {}
}
static int checks = 0, failed = 0;
static void check(bool ok, const char* what) { ++checks; if (!ok) { ++failed; std::printf("FAILED: %s\n", what); } }
static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

int main(int argc, char** argv) {
    static RoadNet net; static NewYork city; NewYork::layRoads(net); city.build(net);
    static NyDetail rest; buildNyParts(city, net, rest, NyWithoutSigns);
    const size_t parts0 = rest.parts.size(), solids0 = rest.solids.size(), lamps0 = rest.lamps.size();
    static Space before; before.read(city, rest);
    const double t0 = now();
    const char* thin = std::getenv("NY_SIGNS_SHARE");
    const NySignCount n = buildNySigns(city, rest, thin ? (float)std::atof(thin) : 1.0f);
    const double built = now() - t0;
    std::printf("fronts %d (refused %d) names %d windows %d awnings %d to let %d menus %d\ngoods %d boards %d blades %d blinkers %d marquees %d clocks %d poles %d\nroofs %d ghosts %d murals %d bills %d banners %d screens %d lamps %d\ntrades %d, different names %d\n",
        n.fronts, n.refused, n.names, n.windows, n.awnings, n.toLet, n.menus, n.goods, n.boards, n.blades, n.blinkers, n.marquees, n.clocks, n.poles,
            n.roofs, n.ghosts, n.murals, n.bills, n.banners, n.screens, n.lamps, n.trades, n.differentNames);
    std::vector<NyPart> mine(rest.parts.begin() + (std::ptrdiff_t)parts0, rest.parts.end());
    size_t tris = 0, verts = 0, byRange[4] = {};
    float widest = 0;
    for (const NyPart& p : mine) { tris += p.tris(); byRange[p.range < 50 ? 0 : p.range < 130 ? 1 : p.range < 400 ? 2 : 3] += p.tris();
        for (const SimpleMeshData& m : p.skin) verts += m.verts.size(); verts += p.glow.verts.size();
        Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f); p.bounds(lo, hi); const float span = std::max(hi.x - lo.x, hi.z - lo.z);
        if (span > 140) std::printf("  wide patch %.0f..%.0f %.0f..%.0f range %.0f\n", lo.x, hi.x, lo.z, hi.z, p.range);
        widest = std::max(widest, span);
        if (p.range == 340) std::printf("wall paint x %.0f..%.0f y %.0f..%.0f z %.0f..%.0f\n", lo.x, hi.x, lo.y, hi.y, lo.z, hi.z); }
    std::printf("%zu patches, %zu triangles (46 m %zu, 125 m %zu, 340 m %zu, 700 m %zu), %.0f MB, widest %.0f m, built in %.2f s, %zu solids, %zu lamps\n", mine.size(), tris, byRange[0], byRange[1], byRange[2], byRange[3], (double)(verts * sizeof(SimpleVertex) + tris * 12) / 1048576.0, widest, built, rest.solids.size() - solids0, rest.lamps.size() - lamps0);
    const NyFaults f = nyCheck(mine);
    check(f.nan == 0 && f.twisted * 500 < (int)tris && f.tint == 0, "geometry is sound");
    check(n.fronts > 2500 && n.names > n.fronts * 7 / 10, "most shops have their name over the window");
    check((int)trades().size() >= 60 && n.trades >= 60, "sixty trades and more are in business");
    check(nameCount() >= 600 && n.differentNames >= 500, "six hundred names, most of them in use");
    check(widest < 140, "patches are small enough to be dropped");
    check(rest.lamps.size() - lamps0 < 130, "few lamps");
    check(tris < 3000000, "triangles");

    // Lettering no larger layer of anything else stands before: every flat sign in clear air.
    const double t1 = now();
    std::unique_ptr<NyMover> mover = makeNySigns();
    size_t in = 0, all = 0, modelTris = 0;
    for (NyModel& m : mover->models) { modelTris += m.part.tris(); std::vector<NyPart> one(1); one[0] = m.part;
        const NyFaults q = nyCheck(one, false); if (q.nan || q.twisted * 50 > (int)q.tris) ++in; }
    check(in == 0, "the mover's meshes are sound");
    std::printf("%zu models for the mover, %zu triangles\n", mover->models.size(), modelTris);

    // Does anything of mine cut into what was there? Points of my triangles, a hand off the wall, against the old city.
    in = 0; Vec3 where;
    for (const NyPart& p : mine) for (int s = 0; s < (int)NySkin::Count; ++s) for (size_t i = 0; i < p.skin[s].verts.size(); i += 9) {
        const Vec3 q = p.skin[s].verts[i].pos; ++all;
        if (q.y < .1f) continue;
        if (!before.free(q - Vec3(.004f, .004f, .004f), q + Vec3(.004f, .004f, .004f))) { ++in; where = q;
            if (in % 400 == 1) std::printf("  touches at %.2f %.2f %.2f\n", q.x, q.y, q.z); }
    }
    std::printf("%zu of %zu points of the signs touch something older\n", in, all);
    check(in * 200 < all, "signs keep clear of the city's own parts");
    // Pavements: two metres to walk before every stand and board.
    int narrow = 0, road = 0;
    for (size_t i = solids0; i < rest.solids.size(); ++i) { const NewYork::Solid& s = rest.solids[i];
        for (float x : { -1.0f, 1.0f }) for (float z
        : { -1.0f, 1.0f }) if (nyhouse::Town::roadway(s.center.x + x * s.half.x, s.center.z + z * s.half.z)) ++road; int open = 0;
        for (const Vec3& d : { Vec3(1, 0, 0), Vec3(-1, 0, 0), Vec3(0, 0, 1), Vec3(0, 0, -1) }) { bool ok = true;
        for (float r = .9f; r < 2.6f; r += .3f) { const Vec3 q = s.center + d * r; ok = ok && !nyhouse::Town::roadway(q.x, q.z); } open += ok; }
        if (!open) ++narrow; }
    check(road == 0, "nothing stands on a roadway"); check(narrow == 0, "room to walk past everything");
    // Screens: in front of what they hang on, nothing before them.
    int covered = 0;
    for (const CityScreenPanel& p : nySignScreens()) { const Wall w(p.mid, p.out());
        if (!before.free(w, -p.half * .9f, p.half * .9f, -p.high * .9f, p.high * .9f, .004f, .30f)) {
        if (++covered < 6) std::printf("  covered screen at %.1f %.1f %.1f spot %d\n", p.mid.x, p.mid.y, p.mid.z, (int)p.spot); } }
    std::printf("%d of %zu screens have something before them\n", covered, nySignScreens().size());
    check(covered * 20 <= (int)nySignScreens().size(), "screens can be seen");

    int bySpot[(int)cityscreen::Spot::Count] = {}; const CityScreenPanel* hall = nullptr;
    for (const CityScreenPanel& p : nySignScreens()) { ++bySpot[(int)p.spot]; if (p.spot == cityscreen::Spot::Subway) hall = &p; }
    std::printf("screens: square %d, shop windows %d, pavements %d, subway halls %d\n", bySpot[0], bySpot[1], bySpot[2], bySpot[3]);
    if (hall) std::printf("  one in a hall at %.1f %.1f %.1f looking %.0f %.0f\n", hall->mid.x, hall->mid.y, hall->mid.z, hall->out().x,
        hall->out().z);
    for (size_t i = lamps0; i < rest.lamps.size(); ++i) if (rest.lamps[i].intensity == 85) std::printf("  marquee at %.1f %.1f\n",
        rest.lamps[i].pos.x, rest.lamps[i].pos.z);
    check(bySpot[0] > 60 && bySpot[1] > 60 && bySpot[2] > 60 && bySpot[3] > 0, "screens hang in every kind of place");

    // The mover: the same answer to the same question, and cheap.
    size_t draws = 0, most = 0, drawnTris = 0;
    const double t2 = now(); int frames = 0;
    for (float z = -900; z < 700; z += 2) { mover->update(100 + z * .016, 21.3f, Vec3(-69, 1.7f, z)); size_t d = 0, k = 0;
        for (const NyModel& m : mover->models) { size_t skins = !m.part.glow.idx.empty();
        for (const SimpleMeshData& s : m.part.skin) skins += !s.idx.empty(); d += m.at.size() * skins; k += m.at.size() * m.part.tris(); }
        draws += d; most = std::max(most, d); drawnTris = std::max(drawnTris, k); ++frames; }
    std::printf("mover %.4f ms a frame along Fifth Avenue; %.0f draws on average, %zu at most, %zu triangles at most (before the view drops half)\n",
        (now() - t2) * 1000 / frames, (double)draws / frames, most, drawnTris);
    check((now() - t2) * 1000 / frames < .1, "the mover is cheap");
    auto stamp = [&](double t) { double s = 0;
        for (float z = -150; z < 200; z += 50) { mover->update(t, 21.3f, Vec3(-69, 1.7f, z));
        for (const NyModel& m : mover->models) for (const Mat4& a : m.at) for (int i = 0; i < 16; ++i) s += (&a.m[0][0])[i] * (i + 1)
        + (&m - mover->models.data()) * .01; } return s; };
    const double a = stamp(12.3), b = stamp(40.1), c = stamp(12.3); check(a == c && a != b, "the picture is a function of the time"); (void)t1;

    // ---- pictures
    struct View { Vec3 eye, at; float fov; bool night; };
    const View views[] = {
        { { -66, 1.7f, 4 }, { -52, 6, 60 }, 70, true },       { { -66, 1.7f, 4 }, { -52, 6, 60 }, 70, false },
            { { -63, 9, 92 }, { -60, 9, 20 }, 72, true },         { { -69.5f, 1.7f, -148 }, { -71, 3, -120 }, 70, false },
        { { -325, 1.7f, 210 }, { -340, 4, 250 }, 70, false }, { { -325, 1.7f, 210 }, { -340, 4, 250 }, 70, true },
            { { 205, 1.7f, 330 }, { 190, 4, 372 }, 70, false },   { { 435, 1.7f, 90 }, { 448, 4, 130 }, 70, true },
        { { -120, 1.7f, 321 }, { -150, 3, 328 }, 70, false }, { { 300, 1.7f, 401 }, { 330, 3, 408 }, 70, false },
            { { -240, 1.7f, 79 }, { -200, 3, 88 }, 70, true },   { { 560, 1.7f, -238 }, { 590, 4, -232 }, 70, false },
        { { 0, 0, 0 }, { 0, 0, 0 }, 0, false } };
    std::vector<int> want;
    for (int i = 1; i < argc; ++i) if (std::isdigit((unsigned char)argv[i][0])) want.push_back(std::atoi(argv[i]));
    std::vector<View> list(std::begin(views), std::end(views) - 1);
    for (int i = 1; i < argc; ++i) if (argv[i][0] == '@') { View v{}; int night = 0;
        if (sscanf_s(argv[i] + 1, "%f,%f,%f,%f,%f,%f,%f,%d", &v.eye.x, &v.eye.y, &v.eye.z, &v.at.x, &v.at.y, &v.at.z, &v.fov, &night) == 8) {
        v.night = night != 0; want.push_back((int)list.size()); list.push_back(v); } }
    if (!want.empty()) {
        std::vector<NyPart> walls(1);                                // the houses themselves
        for (const NyBlock& bl : city.blocks()) { bool close = false; for (int i : want) close = close || bl.away(list[(size_t)i].eye) < 320;
            if (!close) continue; walls.emplace_back(); CityBatches bt; int id = 0;
            for (const CityFacade& fa : bl.facades) CityRender::bakeFacade(bt, fa, ++id, CityRender::Part::All); NyPart& q = walls.back();
            q.of(NySkin::Stone) = std::move(bt.masonry); q.of(NySkin::Metal) = std::move(bt.iron); q.of(NySkin::Plaster) = std::move(bt.fabric);
            q.of(NySkin::Wood) = std::move(bt.oak); q.glass = std::move(bt.glass); q.glow = std::move(bt.lenses);
            for (const NyBox& x : bl.boxes) if (x.drawn) { if (x.half.y > .06f) nymesh::box(q.of(x.skin), x.center, x.half, x.tint); } }
        std::vector<cityscreen::Canvas> pic, spare;
        CityScreensFeed feed; feed.seconds = 431; feed.hour = 21.3f;
        for (int i = 0; i < CityScreensAir::kChannels; ++i) { const CityScreensAir::Channel& ch = CityScreensAir::channel(i);
            pic.emplace_back(ch.w, ch.h); spare.emplace_back(ch.w, ch.h);
            cityscreen::paintNow(pic.back(), spare.back(), cityscreen::whatIsOn(ch.spot, ch.shape, i, feed), feed); }
        for (int i : want) {
            const View& v = list[(size_t)i];
            Shot s(v.eye, v.at, v.fov, v.night);
            for (const NyPart& p : walls) s.part(p);
            for (const NyPart& p : rest.parts) s.part(p);
            mover->update(431, v.night ? 21.3f : 14.2f, v.eye);
            for (const NyModel& m : mover->models) for (const Mat4& at : m.at) { NyPart q = m.part; q.range = 0;
                auto move = [&](SimpleMeshData& d) {
                for (SimpleVertex& x : d.verts) { const Vec3 o = transformPoint(at, Vec3(0, 0, 0)); x.nrm = normalize(transformPoint(at, x.nrm) - o);
                x.pos = transformPoint(at, x.pos); } }; for (SimpleMeshData& d : q.skin) move(d); move(q.glow); s.part(q); }
            for (const CityScreenPanel& p : nySignScreens()) if (length(p.mid - v.eye) < p.range + 40) s.screen(p,
                pic[(size_t)CityScreensAir::channelOf(p)]);
            s.ground();
            char file[64]; std::snprintf(file, sizeof file, "build_ny/neon/street%d.bmp", i); s.save(file);
        }
    }
    std::printf("%d checks, %d failed\n", checks, failed);
    return failed ? 1 : 0;
}
