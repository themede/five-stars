// ny_queens_rail - the elevated line, the viaduct with its goods trains, the yard.
//
//   bash build_ny/queens/q.sh ny_queens_rail QueensEl QueensElStation QueensElTrain QueensHigh QueensHighUnder QueensYard QueensYardHouses QueensYardStock QueensYardGoods [-- el high under yard ...]
#include "ny_queens_common.cpp"
#include "../src/world/QueensElKit.h"
using namespace qt;
namespace el = pm::queensel;
namespace qr = pm::queenspart::rail;

static void line(const Bench& b, const NyDetail& d) {
    std::printf("== the line\n");
    const qr::ElPlan p = qr::elPlan(b.town);
    float longest = 0, shortest = 99;
    int street = 0;
    for (size_t i = 0; i + 1 < p.bents.size(); ++i) { longest = std::max(longest, p.bents[i + 1] - p.bents[i]);
        shortest = std::min(shortest, p.bents[i + 1] - p.bents[i]); }
    for (float x : p.bents) for (int i = 0; i < kCols; ++i) street += std::fabs(x - kX[i]) < kerbX(i) + .5f;
    check(street == 0, "columns in a side street", street);
    check(longest < 20.5f && shortest > 9.0f, "longest span", longest);
    // Nothing of the stairs in the way of what stands on the kerb, and two metres of pavement left beside them.
    int clash = 0;
    float out = 0;
    for (const NewYork::Solid& s : d.solids) {
        if (s.center.y - s.half.y > 1.9f) continue;
        out = std::max(out, std::fabs(s.center.z - kElZ) + s.half.z);
        for (const NewYork::Solid& w : b.walls)
            if (w.half.x < 1 && std::fabs(w.center.x - s.center.x) < w.half.x + s.half.x && std::fabs(w.center.z - s.center.z) < w.half.z + s.half.z && std::fabs(w.center.y - s.center.y) < w.half.y + s.half.y && clash++ < 4)
                std::printf("        lamp or bin in the iron: %.1f %.1f\n", w.center.x, w.center.z);
    }
    check(clash == 0, "lamps, bins and hydrants in the iron", clash);
    check(out < 10.0f, "how far the iron comes over the pavement (houses at 12)", out);
    // On foot, from each pavement up to each platform and down to the other pavement; and on to the track.
    for (const qr::ElStop& s : p.stops) {
        const float x = el::kStationX[s.i], w = s.w;
        const Vec3 foot(s.x + w * (s.footA() - 1.2f), 0, kElZ - 9.0f);
        std::vector<Vec3> to{ Vec3(foot.x, 0, kElZ + 9.0f), Vec3(s.x - w * 3.0f, qr::kMezzY, kElZ), Vec3(s.x + w * 4.5f, qr::kMezzY, kElZ) };
        for (float o : { -5.0f, 5.0f }) for (float u : { -38.0f, 0.0f, 38.0f }) to.push_back(Vec3(x + u, kElFloorY, kElZ + o));
        to.push_back(Vec3(x + 45.0f, 8.9f, kElZ - 4.0f));
        char what[64];
        std::snprintf(what, sizeof(what), "%s: up, through, along, and down the other side", el::stationName(s.i));
        walk(b, d, what, Vec3(x - 52, 0, kElZ - 14), Vec3(x + 52, 0, kElZ + 14), foot, to);
    }
    walk(b, d, "the pavement under a station", Vec3(2350, 0, kElZ - 14), Vec3(2460, 0, kElZ + 14), Vec3(2352, 0, kElZ + 10.8f),
        { Vec3(2456, 0, kElZ + 10.8f), Vec3(2456, 0, kElZ - 10.8f) });
}

static void trains() {
    std::printf("== the timetable: round in %.1f s\n", el::elCycle());
    int same = 0, off = 0, wrong = 0, moving = 0;
    float closest = 1e9f;
    int called[el::kStations][2] = {};
    for (double t = 0; t < el::elCycle(); t += .25) {
        el::Car c[el::kTrains][el::kCars];
        for (int i = 0; i < el::kTrains; ++i) for (int j = 0; j < el::kCars; ++j) c[i][j] = el::elCar(t, i, j);
        for (int i = 0; i < el::kTrains; ++i) {
            for (int j = 0; j < el::kCars; ++j) {
                const el::Car& q = c[i][j];
                if (q.pos.x - el::kCarHalf < kElX0 + 2 || q.pos.x + el::kCarHalf > kElX1 - 2) ++off;
                if (q.door > 0 && (q.speed > 0 || q.station < 0)) ++moving;
                if (q.door > .9f) { called[q.station][q.side > 0] = 1;
                    if (std::fabs(q.pos.x - el::kStationX[q.station]) > el::kPlatformHalf - el::kCarHalf + .5f || std::fabs(std::fabs(q.pos.z - kElZ) - el::kTrack) > .01f) ++wrong; }
                for (int k = i + 1; k < el::kTrains; ++k) for (int m = 0; m < el::kCars; ++m) {
                    const Vec3 d = c[k][m].pos - q.pos;
                    if (std::fabs(d.x) < 2 * el::kCarHalf && std::fabs(d.z) < 2 * el::kCarWide + .3f) ++same;
                    if (std::fabs(d.z) < 2.9f) closest = std::min(closest, std::fabs(d.x));
                }
            }
        }
    }
    int calls = 0;
    for (auto& s : called) calls += (s[0] || s[1]);
    check(same == 0, "two trains on one piece of track", same);
    check(closest > 100, "nearest two trains on the same track come", closest);
    check(off == 0, "past the buffers", off);
    check(moving == 0, "doors open under way", moving);
    check(wrong == 0, "stopped short of the platform", wrong);
    check(calls == el::kStations, "stations served", calls);
}

static void high(const Bench& b, const NyDetail& d) {
    std::printf("== the viaduct\n");
    int bad = 0;
    float most = 0, least = 99;
    for (const qr::HighBay& a : qr::highBays()) {
        most = std::max(most, a.x1 - a.x0); least = std::min(least, a.x1 - a.x0);
        if (a.street) for (int i = 0; i < kCols;
            ++i) if (std::fabs(kX[i] - .5f * (a.x0 + a.x1)) < 1 && (a.x1 < kX[i] + lineX(i) || a.x0 > kX[i] - lineX(i))) ++bad;
    }
    check(bad == 0, "piers on a pavement", bad);
    check(most < 40 && least > 17, "widest arch", most);
    // From street to street behind the houses, on both sides of the piers.
    for (int i = 2; i + 1 < kCols; ++i) {
        const float a = kX[i] + lineX(i) - 2, e = kX[i + 1] - lineX(i + 1) + 2;
        char what[64];
        std::snprintf(what, sizeof(what), "under the arches, %s to the next", nameX(i));
        walk(b, d, what, Vec3(a - 2, 0, 1480), Vec3(e + 2, 0, 1520), Vec3(a, 0, 1486), { Vec3(e, 0, 1486), Vec3(e, 0, 1514),
            Vec3(.72f * a + .28f * e, 0, 1500) });
    }
}

static void yardWalks(const Bench& b, const NyDetail& d) {
    std::printf("== the yard\n");
    walk(b, d, "in at the gate, to the office", Vec3(1998, 0, 970), Vec3(2080, 0, 996), Vec3(2034, 0, 993), { Vec3(2014, 0, 988.4f),
        Vec3(2060, 0, 985) });
    walk(b, d, "into the shed, its pit and its floors", Vec3(2080, 0, 958), Vec3(2160, 0, 992), Vec3(2150, 0, 975), { Vec3(2100, 0, 970.6f),
        Vec3(2090, .95f, 975), Vec3(2090, .95f, 966.5f), Vec3(2120, .95f, 966.5f), Vec3(2134, 0, 981.0f) });
    walk(b, d, "up to the levers", Vec3(2210, 0, 978), Vec3(2256, 0, 996), Vec3(2242, 0, 993), { Vec3(2228, 3.6f, 986.3f),
        Vec3(2223.2f, 3.6f, 986.0f) });
    walk(b, d, "over the footbridge", Vec3(2540, 0, 926), Vec3(2580, 0, 996), Vec3(2569, 0, 993), { Vec3(2560, 6, 950), Vec3(2571.5f, 0, 928) });
}

// Whatever rolls in the yard, against whatever stands there.
static void clearWay(const NyDetail& d) {
    struct One : NyMover { void update(double, float, const Vec3&) override {} } m;
    auto ride = goodsTrains();
    ride->models(m.models);
    int hits = 0, looked = 0;
    for (double t = 0; t < 640; t += 1.5) {
        ride->pose(m.models, t, 12.0f);
        for (const NyModel& o : m.models) {
            Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
            o.part.bounds(lo, hi);
            for (const Mat4& a : o.at) {
                const Vec3 at(a.m[3][0], a.m[3][1], a.m[3][2]), f(a.m[2][0], a.m[2][1], a.m[2][2]), r(a.m[0][0], a.m[0][1], a.m[0][2]);
                if (at.z > 995) continue;
                ++looked;
                for (int i = 0; i <= 12; ++i) for (float s : { -1.3f, 0.0f, 1.3f }) for (float y : { .8f, 2.6f }) {
                    const Vec3 p = at + f * lerpf(lo.z + .3f, hi.z - .3f, (float)i / 12) + r * s + Vec3(0, y, 0);
                    for (const NewYork::Solid& q : d.solids) if (std::fabs(p.x - q.center.x) < q.half.x && std::fabs(p.y - q.center.y) < q.half.y && std::fabs(p.z - q.center.z) < q.half.z && hits++ < 4) std::printf("        rolls into something at %.1f %.1f %.1f\n", p.x, p.y, p.z);
                }
            }
        }
    }
    check(hits == 0 && looked > 1000, "rolling stock into standing things", hits);
}

int main(int argc, char** argv) {
    const Bench b;
    Budget el_, high_, yard_;
    el_.solids = 350; high_.solids = 200; yard_.solids = 350;
    const NyDetail e = audit(b, "elevated", railway, el_);
    line(b, e);
    trains();
    Motion m;
    m.topSpeed = 15.5f; m.topPull = 14;
    motion("elevated trains", elTrains, m);
    const NyDetail h = audit(b, "viaduct", viaduct, high_);
    high(b, h);
    const NyDetail y = audit(b, "yard", yard, yard_);
    yardWalks(b, y);
    walk(b, y, "the white lines along the fence to the footbridge", Vec3(2240, 0, 980), Vec3(2580, 0, 992), Vec3(2248, 0, 987),
        { Vec3(2544, 0, 987), Vec3(2571, 0, 987) });
    clearWay(y);
    m.topPull = 40;
    motion("goods trains", goodsTrains, m);
    // Pictures by word, each what one would stand and look at.
    struct Shot { const char* word; int what; Vec3 eye, to; float fov; double t; };
    static const Shot shots[] = {
        { "el_street", 0, { 2375, 1.7f, 1339.6f }, { 2430, 7.0f, 1332 }, 66, 30 }, { "el_across", 0, { 2392, 1.7f, 1319.5f }, { 2412, 7.4f, 1336 },
            70, 30 }, { "el_platform", 0, { 2378, 11.8f, 1335.6f }, { 2420, 11.4f, 1331 }, 66, 60 },
        { "el_house", 0, { 2399, 7.4f, 1335.2f }, { 2410, 6.9f, 1326 }, 74, 60 }, { "el_above", 0, { 2040, 32, 1290 }, { 2110, 6, 1332 }, 55, 200 },
            { "el_under", 0, { 2470, 1.7f, 1330 }, { 2540, 6, 1331 }, 66, 30 },
        { "el_train", 0, { 2452, 10.5f, 1322 }, { 2425, 10.8f, 1329 }, 60, 60 }, { "el_foot", 0, { 2381, 1.7f, 1341.5f }, { 2391, 3.4f, 1338.4f },
            66, 30 }, { "el_end", 0, { 1996, 1.7f, 1322 }, { 2012, 8.4f, 1331 }, 60, 200 },
        { "high_far", 1, { 2230, 60, 1360 }, { 2420, 24, 1500 }, 62, 175 }, { "high_pylon", 1, { 2118, 1.7f, 1478 }, { 2168, 30, 1500 }, 74, 160 },
            { "high_street", 1, { 2478, 1.7f, 1462 }, { 2500, 18, 1500 }, 74, 160 },
        { "high_deck", 1, { 2196, 52, 1488 }, { 2330, 38, 1500 }, 60, 150 }, { "high_east", 1, { 3500, 26, 1450 }, { 3585, 14, 1500 }, 60, 245 },
            { "high_close", 1, { 2520, 1.7f, 1486 }, { 2560, 14, 1502 }, 74, 160 },
        { "under_cars", 1, { 2182, 1.7f, 1512 }, { 2205, 1.5f, 1496 }, 72, 10 }, { "under_mural", 1, { 2272, 1.7f, 1500 }, { 2244, 5, 1500 }, 70,
            10 }, { "under_garden", 1, { 2374, 3.4f, 1515.4f }, { 2388, .8f, 1504 }, 72, 10 },
        { "under_ball", 1, { 2340, 1.7f, 1512 }, { 2352, 2, 1498 }, 74, 10 }, { "under_play", 1, { 2536, 2.6f, 1511 }, { 2550, 1.2f, 1498 }, 74,
            10 }, { "under_hoops", 1, { 2503, 2.2f, 1511 }, { 2520, 1.8f, 1499 }, 74, 10 },
        { "under_skate", 1, { 3043, 2.0f, 1512 }, { 3026, 1, 1498 }, 74, 10 }, { "under_boules", 1, { 2842, 1.9f, 1513 }, { 2858, .5f, 1499 }, 74,
            10 }, { "under_birds", 1, { 2716, 1.8f, 1498 }, { 2728, 1.6f, 1508 }, 78, 10 },
        { "yard_over", 2, { 2020, 34, 1012 }, { 2230, 0, 955 }, 62, 90 }, { "yard_road", 2, { 2590, 1.7f, 993 }, { 2540, 4.5f, 968 }, 70, 90 },
            { "yard_shed", 2, { 2158, 1.7f, 976 }, { 2130, 4, 973 }, 74, 90 },
        { "yard_pit", 2, { 2126, 2.65f, 973.4f }, { 2096, 1.9f, 976.5f }, 76, 90 }, { "yard_box", 2, { 2240, 1.7f, 977 }, { 2229, 3.4f, 985 }, 72,
            90 }, { "yard_levers", 2, { 2232.4f, 5.3f, 988 }, { 2225, 4.6f, 984 }, 76, 90 },
        { "yard_bridge", 2, { 2560, 7.7f, 975 }, { 2470, 1, 950 }, 66, 90 }, { "yard_table", 2, { 3376, 7, 990 }, { 3398, .8f, 971 }, 64, 95 },
            { "yard_between", 2, { 2440, 1.7f, 955.2f }, { 2480, 2.2f, 957 }, 66, 90 },
        { "yard_east", 2, { 3300, 22, 1000 }, { 3400, 0, 965 }, 60, 90 }, { "yard_west", 2, { 2006, 3.4f, 974 }, { 2036, .8f, 954 }, 76, 90 },
            { "yard_path", 2, { 2262, 1.7f, 987.0f }, { 2320, 1.5f, 984.5f }, 70, 90 }, { "yard_levers2", 2, { 2224.0f, 5.3f, 988 },
            { 2231, 4.6f, 984.4f }, 76, 90 }, { "yard_stair", 2, { 2574, 1.7f, 994 }, { 2563, 3, 986 }, 70, 90 },
            { "yard_gate", 2, { 2042, 1.7f, 999 }, { 2030, 2.6f, 986 }, 74, 90 } };
    const bool all = wants(argc, argv, "pictures");
    for (const Shot& s : shots) {
        if (!all && !wants(argc, argv, s.word)) continue;
        NyDetail one = s.what == 0 ? e : s.what == 1 ? h : y;
        if (s.what == 0) addRide(one, elTrains, s.t, 10.3f); else addRide(one, goodsTrains, s.t, 10.3f);
        picture(b, one, s.word, s.eye, s.to, s.fov);
    }
    return done();
}
