// Our cars as the city has them: whole at all three distances, light enough for a street
// full of them, the size the kerbs believe, and pictures of them all without the card.
//
//   node build_drive/cc.mjs build_drive/street_fleet.exe tests/street_fleet.cpp src/game/StreetFleet.cpp
//        src/render/MeshReduce.cpp src/world/NyCars*.cpp --objs --
//   -sizes          prints src/game/StreetFleetSizes.inl anew
//   -pictures <d>   three pages of every car at the three distances, into <d>
#include "ny_cars_view.cpp"
#include "../src/game/StreetFleet.h"
#include "../src/game/CurbCarsRoad.h"
#include <chrono>
#include <set>
#include <string>
#include <thread>

using namespace pm;

static int g_checks = 0, g_failed = 0;
static void check(bool ok, const std::string& what, double got) {
    ++g_checks;
    if (ok) return;
    ++g_failed;
    std::printf("  FAIL  %-60s %.4f\n", what.c_str(), got);
}

static void sizes() {
    for (int k = 0; k < (int)CarKind::Count; ++k) {
        const StreetSize z = streetFleetMeasure((CarKind)k, "assets");
        std::printf("    { %.3ff, %.3ff, %.3ff, %.3ff, %.3ff, %.3ff, %.3ff },    // %s\n", z.front, z.rear, z.wide, z.high, z.belt, z.cabF, z.cabR, carName((CarKind)k));
    }
}

static void whole() {
    size_t bytes = 0;
    double slowest = 0, all = 0;
    std::set<CarKind> met;
    for (int id = 0; id < kNyCars; ++id) {
        const NyCarInfo& f = nyCarInfo((NyCarId)id);
        const CarKind kind = streetFleetKind((NyCarId)id);
        met.insert(kind);
        check(streetFleetSlot(id) == id, "row " + std::to_string(id) + " of the table is out of order", streetFleetSlot(id));
        const StreetSize was = streetFleetSize(kind), is = streetFleetMeasure(kind, "assets");
        const float off = std::max({ std::fabs(was.front - is.front), std::fabs(was.rear - is.rear), std::fabs(was.wide - is.wide), std::fabs(was.high - is.high), std::fabs(was.belt - is.belt), std::fabs(was.cabF - is.cabF), std::fabs(was.cabR - is.cabR) });
        check(off < .04f, std::string(f.name) + ": its line in StreetFleetSizes.inl is old", off);
        const ChassisSpec c = curbChassis((NyCarId)id), own = carChassis(kind);
        check(c.mass == own.mass && c.wheelbase == own.wheelbase && c.tyre.mu == own.tyre.mu, std::string(f.name) + ": drives as itself", c.mass);
        check(curbKind((NyCarId)id) == kind, std::string(f.name) + ": is itself", (double)(int)kind);
        std::printf("%-10s", f.name);
        for (int lod = kNyCarLods - 1; lod >= 0; --lod) for (int look = 0; look < kNyCarLooks; ++look) {
            const auto t0 = std::chrono::steady_clock::now();
            const NyCarModel m = makeNyCar((NyCarId)id, lod, look);
            const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
            slowest = std::max(slowest, ms); all += ms;
            const std::string tag = std::string(f.name) + " lod " + std::to_string(lod) + " look " + std::to_string(look) + ": ";
            if (!look) std::printf("  %6zu (%zu %zu %zu %zu) %4.0f ms", m.tris(), m.paint.idx.size() / 3, m.trim.idx.size() / 3, m.gloss.idx.size() / 3, m.wheels.idx.size() / 3, ms);
            const size_t top[3] = { 34000u, f.sort == NyCarSort::Lorry ? 4600u : 3300u, f.sort == NyCarSort::Lorry ? 1100u : 900u }, low[3] = { 4000, 900, 180 };
            check(m.tris() < top[lod] && m.tris() > low[lod], tag + "triangles", (double)m.tris());
            std::vector<const SimpleMeshData*> solid{ &m.paint, &m.trim, &m.gloss, &m.wheels }, parts = solid;
            for (const SimpleMeshData& p : m.pane) parts.push_back(&p);
            for (const SimpleMeshData& p : m.shard) parts.push_back(&p);
            for (const SimpleMeshData& p : m.lit) parts.push_back(&p);
            parts.push_back(&m.wheel);
            int bad = 0, tint = 0;
            Vec3 lo(9), hi(-9);
            for (size_t k = 0; k < parts.size(); ++k) {
                const SimpleMeshData& q = *parts[k];
                bytes += q.verts.size() * sizeof(PackedVertex) + q.idx.size() * 4;
                for (uint32_t i : q.idx) bad += i >= q.verts.size();
                for (const SimpleVertex& v : q.verts) {
                    bad += !std::isfinite(v.pos.x + v.pos.y + v.pos.z + v.uv[0] + v.uv[1]) || std::fabs(length(v.nrm) - 1) > .03f;
                    tint += std::max({ v.col.x, v.col.y, v.col.z }) > 1.01f || std::min({ v.col.x, v.col.y, v.col.z }) < 0;
                    if (k < 4) { lo = minV(lo, v.pos); hi = maxV(hi, v.pos); }
                }
            }
            check(bad == 0, tag + "numbers and normals", bad);
            check(tint == 0, tag + "colours", tint);
            check(lo.y > -.05f && lo.y < .07f, tag + "stands on the road", lo.y);
            check(hi.y < f.high + (f.sort == NyCarSort::Cab ? .20f : .10f) && hi.y > f.high - (lod == 2 ? .32f : .10f), tag + "height", hi.y - f.high);
            check(std::fabs(hi.z - .5f * f.len) < (lod == 2 ? .22f : .12f) && std::fabs(lo.z + .5f * f.len) < (lod == 2 ? .22f : .12f), tag + "stands in the middle of its length", hi.z + lo.z);
            check(hi.x < .5f * f.wide + .32f, tag + "width", hi.x - .5f * f.wide);
            for (const Vec3& w : m.wheelAt) check(std::fabs(w.y - f.wheel) < .02f && std::fabs(std::fabs(w.x) - f.track) < .12f, tag + "hubs", w.x);
            check(std::fabs(m.wheelAt[0].z - f.axleF) < .02f && std::fabs(m.wheelAt[2].z - f.axleR) < .02f, tag + "axles", m.wheelAt[0].z - f.axleF);
            if (lod < 2) {
                size_t least = 1u << 20;
                for (const SimpleMeshData& p : m.lit) least = std::min(least, p.idx.size() / 3);
                check(least >= 2, tag + "every lamp can shine", (double)least);
                check(m.headAt[1].z > .25f * f.len && m.tailAt[1].z < -.25f * f.len && m.headAt[1].x > .2f, tag + "lamps at the ends", m.headAt[1].z);
            }
            if (!lod) {
                check(!m.pane[0].idx.empty() && !m.shard[0].idx.empty(), tag + "a screen to look through and to break", (double)m.pane[0].idx.size());
                check(m.ticketAt.z > 0 && m.ticketAt.y > .5f * f.belt && m.ticketUp.y > .1f, tag + "a place for the ticket", m.ticketAt.z);
                check(m.seat.x < -.2f && m.seat.y > .2f && m.seat.y < 1.9f && m.rim.z > m.seat.z, tag + "a driver's seat", m.seat.y);
            }
        }
        std::printf("\n");
    }
    std::printf("%d cars, two looks, three levels: %.1f MB on the card, %.0f ms to make them all, the slowest %.0f ms\n", kNyCars, (double)bytes / 1048576.0, all, slowest);
    check(bytes < 260u << 20, "all of them, MB", (double)bytes / 1048576.0);
    for (int k = 0; k < (int)CarKind::Count; ++k) if ((CarKind)k != CarKind::CityBus) check(met.count((CarKind)k) == 1, std::string(carName((CarKind)k)) + " is in the street", k);

    // Who drives by at noon and at night.
    int seen[kNyCars] = {}, cabs = 0, night = 0;
    const int n = 20000;
    for (int i = 0; i < n; ++i) {
        const CurbRoadCar c = curbRoadCar(0x9E3779B9u * (uint32_t)(i + 1), 12);
        ++seen[(int)c.model];
        cabs += nyCarInfo(c.model).sort == NyCarSort::Cab;
        night += nyCarInfo(curbRoadCar(0x9E3779B9u * (uint32_t)(i + 1), 2).model).sort == NyCarSort::Cab;
    }
    check(cabs > n / 7 && cabs < n / 3, "cabs by day, share", (double)cabs / n);
    check(night > cabs, "more of them at night", (double)night / n);
    double poster = 0;
    for (int i = 0; i < kNyCars; ++i) {
        check(seen[i] > 0, std::string(nyCarInfo((NyCarId)i).name) + " drives by", seen[i]);
        if (nyCarInfo((NyCarId)i).common < 1) poster += (double)seen[i] / n;
    }
    check(poster > .01 && poster < .09, "cars out of a poster, share", poster);
    std::printf("noon: %.0f%% cabs, %.1f%% out of a poster\n", 100.0 * cabs / n, 100 * poster);
}

static void pictures(const std::string& dir) {
    std::vector<NyCarModel> keep;
    keep.reserve(128);
    const int cols = 4, rows = 8, w = 400, h = 230;
    for (int lod = 0; lod < 3; ++lod) for (int view = 0; view < (lod == 2 ? 1 : 2); ++view) {
        carview::Canvas c(cols * w, rows * h);
        for (int id = 0; id < kNyCars; ++id) {
            std::vector<carview::Item> items;
            std::vector<carview::Shade> shades;
            keep.push_back(makeNyCar((NyCarId)id, lod, 0));
            const NyCarInfo& f = nyCarInfo((NyCarId)id);
            carview::addCar(items, shades, keep.back(), Mat4::identity(), f.paint[0]);
            const float d = f.len * .80f + f.high * .50f;
            const Vec3 eye = view == 0 ? Vec3(.62f * d, 1.5f, .84f * d) : Vec3(-.60f * d, 1.7f, -.84f * d);
            const int x = id % cols * w, y = id / cols * h;
            carview::shoot(c, x, y, x + w, y + h, items, shades, eye, Vec3(0, .45f * f.high, 0), 38);
        }
        c.save((dir + "/fleet_l" + std::to_string(lod) + (view ? "_rear.bmp" : "_front.bmp")).c_str());
        keep.clear();
    }
}

int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "-sizes") { sizes(); return 0; }
    streetFleet("assets");
    if (argc > 2 && std::string(argv[1]) == "-pictures") { pictures(argv[2]); return 0; }
    whole();
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
