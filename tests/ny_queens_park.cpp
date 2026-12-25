// ny_queens_park - Exposition Meadows, Hillrest Cemetery, Gantry Point: sound, within
// their means, open to walk in, and what moves there keeps to its place.
//
//   EXTRA="src/world/NyPark.cpp ..." bash build_ny/queens/q.sh ny_queens_park QueensPark ... [-- picture names]
#include "ny_queens_common.cpp"
#include "../src/world/QueensParkHill.h"
using namespace qt;
using namespace pm::queenspart::qpark;

static void fair(const Bench& b, const NyDetail& d) {
    std::printf("== walks in the fairground\n");
    check(d.trees.size() <= 440, "trees", (double)d.trees.size());
    walk(b, d, "from the railway's stair to the globe, the basin's edge, the west gate", Vec3(3010, 0, 1090), Vec3(3135, 0, 1322),
        Vec3(3085, 0, 1320),
         { Vec3(3085, .040f, 1300), Vec3(3092, 0, 1200), Vec3(3114, 0, 1140), Vec3(3020, 0, 1142) });
    walk(b, d, "through the hole in the pavilion's fence, over the map, among the towers", Vec3(3150, 0, 1185), Vec3(3285, 0, 1322),
        Vec3(3190, 0, 1193.5f), { Vec3(3203, 0, 1236), Vec3(3190, 0, 1255), Vec3(3277, 0, 1300), Vec3(3268, 0, 1240) });
    walk(b, d, "into the museum and round the table", Vec3(3295, 0, 1235), Vec3(3345, 0, 1275), Vec3(3320, 0, 1240), { Vec3(3320, 0, 1256.5f),
        Vec3(3312.5f, 0, 1262), Vec3(3327.5f, 0, 1262), Vec3(3321.5f, 0, 1268.2f) });
    walk(b, d, "through the boathouse and out along the jetty", Vec3(3325, 0, 1090), Vec3(3365, 0, 1140), Vec3(3345, 0, 1133), { Vec3(3346, 0, 1123),
        Vec3(3349.6f, 0, 1124), Vec3(3345, .36f, 1103) });
    walk(b, d, "over both bridges and the island", Vec3(3395, 0, 1030), Vec3(3430, 0, 1130), Vec3(3412, 0, 1122), { Vec3(3412, .9f, 1100),
        Vec3(3409, .45f, 1081), Vec3(3416, .45f, 1081), Vec3(3412, .9f, 1062), Vec3(3412, 0, 1035) });
    walk(b, d, "into the bird dome", Vec3(3280, 0, 1175), Vec3(3320, 0, 1210), Vec3(3288, 0, 1192), { Vec3(3300, 0, 1192), Vec3(3302, 0, 1186) });
    walk(b, d, "up the half pipe and the playground's huts", Vec3(3375, 0, 1270), Vec3(3490, 0, 1306), Vec3(3437, 0, 1270), { Vec3(3462, 0, 1287),
        Vec3(3470.6f, 1.62f, 1287), Vec3(3387.8f, 1.6f, 1286.8f), Vec3(3395.4f, 1.6f, 1286.8f) });
    walk(b, d, "onto the carousel", Vec3(3245, 0, 1150), Vec3(3282, 0, 1185), Vec3(3277, 0, 1165), { Vec3(3266, .30f, 1165) });
    // Boats keep off the land, and the water is as wide as it is drawn.
    int stuck = 0;
    for (const NyTree& t : d.trees) stuck += toShore(t.pos) < 1 && lengthXZ(t.pos - Vec3(kIsleX, 0,
        kIsleZ)) > kIsleRx && lengthXZ(t.pos - Vec3(kHeronX, 0, kHeronZ)) > kHeronR;
    check(stuck == 0, "trees in the lake", stuck);
}

// What a place costs, patch by patch: for whoever has to make it cheaper.
static void bill(const NyDetail& d, float x, float z) {
    std::map<int, size_t> sum;
    for (const NyPart& p : d.parts) {
        Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
        p.bounds(lo, hi);
        if (p.range <= 0 || sq(std::max({ lo.x - x, x - hi.x, 0.0f })) + sq(std::max({ lo.z - z, z - hi.z, 0.0f })) >= sq(p.range)) continue;
        sum[(int)p.range] += p.tris();
        if (p.tris() < 2000) continue;
        std::printf("        %6zu to %3.0f m: %.0f..%.0f, %.0f..%.0f;", p.tris(), p.range, lo.x, hi.x, lo.z, hi.z);
        for (int s = 0; s < (int)NySkin::Count; ++s) std::printf(" %zu", p.skin[s].idx.size() / 3);
        std::printf("\n");
    }
    for (const auto& s : sum) std::printf("        to %d m: %zu\n", s.first, s.second);
}

// What floats on the lake floats all the time, and never through an island or a bridge.
static void afloat() {
    auto ride = parkRides();
    std::vector<NyModel> models;
    ride->models(models);
    size_t least = 1000000, most = 0;
    int aground = 0;
    for (double t = 0; t < 900; t += 1.7) {
        ride->pose(models, t, 14);
        size_t n = 0;
        for (const NyModel& k : models) for (const Mat4& a : k.at) {
            const Vec3 p = transformPoint(a, Vec3());
            if (toShore(p) > -.8f || std::fabs(p.y - kLakeY) > .2f) continue;
            ++n;
            aground += sq((p.x - kIsleX) / (kIsleRx + .8f)) + sq((p.z - kIsleZ) / (kIsleRz + .8f)) < 1 || lengthXZ(p - Vec3(kHeronX, 0,
                kHeronZ)) < kHeronR + .8f || std::fabs(p.x - kIsleX) < 1.6f || (std::fabs(p.x - kBoatX) < 2 && p.z > 1099.5f);
        }
        least = std::min(least, n); most = std::max(most, n);
    }
    check(least == most && least > 12, "boats and birds on the lake, always", (double)least);
    check(aground == 0, "aground or under a bridge", aground);
}

static void hillside(const Bench& b, const NyDetail& d) {
    std::printf("== the hill\n");
    // Feet stand on the tops of the solids; the turf is what is seen. How far apart are they?
    const Hill hill;
    NyDetail steps;
    hill.solids(steps);
    float sink = 0, floats = 0, top = 0;
    for (float x = 2712; x < 2954; x += .37f)
        for (float z = 1021; z < 1141; z += .37f) {
            float feet = 0;
            for (const NewYork::Solid& s : steps.solids) if (std::fabs(x - s.center.x) <= s.half.x && std::fabs(z - s.center.z) <= s.half.z) feet = std::max(feet, s.center.y + s.half.y);
            const float turf = hill.at(x, z) > 0 ? hill.at(x, z) + .02f : 0;
            sink = std::max(sink, turf - feet); floats = std::max(floats, feet - turf); top = std::max(top, feet);
        }
    check(sink < .125f, "deepest a foot sinks into the turf", sink);
    check(floats < .125f, "highest it stands over it", floats);
    check(top > 8.9f, "the summit", top);
    walk(b, d, "through the arch and up the stair to the top; the chapel, the lodge, the columbarium", Vec3(2660, 0, 1008), Vec3(2990, 0, 1160),
        Vec3(2668, 0, 1085),
         { Vec3(2690, 0, 1085), Vec3(2847.5f, 9, 1083.5f), Vec3(2690, 0, 1112), Vec3(2690, 0, 1122.5f), Vec3(2966, 0, 1045), Vec3(2830, 0, 1150),
             Vec3(2900, 0, 1016.5f), Vec3(2986, 0, 1085) });
}

static void shore(const Bench& b, const NyDetail& d) {
    std::printf("== walks by the river\n");
    check(d.trees.size() <= 180, "trees", (double)d.trees.size());
    for (int i = 0; i < 4; ++i) walk(b, d, i ? i == 1 ? "the supper pier" : i == 2 ? "the garden pier" : "the fishing pier" : "the sun pier",
        Vec3(1845, 0, kPierZ[i] - 14), Vec3(1912, 0, kPierZ[i] + 14), Vec3(1908, 0, kPierZ[i]), { Vec3(1896, .6f, kPierZ[i]),
        Vec3(1849.4f, .6f, kPierZ[i]) });
    walk(b, d, "down to the ferry and round its shelter", Vec3(1860, 0, 1650), Vec3(1912, 0, 1675), Vec3(1908, 0, 1662), { Vec3(1890, .2f, 1662),
        Vec3(1866, .2f, 1659), Vec3(1876, .2f, 1664) });
    walk(b, d, "the kayak shed and its float", Vec3(1882, 0, 940), Vec3(1960, 0, 975), Vec3(1912, 0, 958), { Vec3(1935, 0, 958), Vec3(1939, 0, 962),
        Vec3(1888, .12f, 958) });
    walk(b, d, "aboard the tug, into its wheelhouse, down again", Vec3(1920, 0, 1176), Vec3(1956, 0, 1216), Vec3(1938, 0, 1184),
        { Vec3(1936.4f, .8f, 1193), Vec3(1938, .8f, 1196.6f), Vec3(1938, 0, 1184) });
    walk(b, d, "up the stone seats", Vec3(1912, 0, 1515), Vec3(1934, 0, 1545), Vec3(1915, 0, 1530), { Vec3(1928, 1.68f, 1530),
        Vec3(1928.5f, 1.68f, 1534) });
    walk(b, d, "among the dogs", Vec3(1912, 0, 1272), Vec3(1958, 0, 1308), Vec3(1916, 0, 1290), { Vec3(1938, 0, 1290) });
    walk(b, d, "all along the promenade", Vec3(1899, 0, 930), Vec3(1918, 0, 1980), Vec3(1907, 0, 936), { Vec3(1907, 0, 1240), Vec3(1909, 0, 1405),
        Vec3(1907, 0, 1972) });
}

int main(int argc, char** argv) {
    Bench b;
    Budget cap;
    cap.solids = 380;
    const NyDetail park = audit(b, "fairground", fairground, cap);
    fair(b, park);
    if (wants(argc, argv, "bill")) { bill(park, 3258, 1140); bill(park, 3330, 1236); }
    motion("parkRides", parkRides);
    afloat();
    const NyDetail stones = audit(b, "graves", graves, cap);
    hillside(b, stones);
    if (wants(argc, argv, "bill")) bill(stones, 2810, 1092);
    const NyDetail bank = audit(b, "riverside", riverside, cap);
    shore(b, bank);
    if (wants(argc, argv, "bill")) bill(bank, 1914, 1380);
    struct Shot { const char* name; int piece; Vec3 eye, to; float fov; };
    const Shot shots[] = {
        { "park_over", 0, Vec3(3010, 170, 960), Vec3(3260, 0, 1190), 65 }, { "park_axis", 0, Vec3(3089, 1.7f, 1311), Vec3(3085, 12, 1140), 65 },
            { "park_globe", 0, Vec3(3040, 1.7f, 1180), Vec3(3085, 17, 1140), 75 },
        { "park_pavilion", 0, Vec3(3160, 1.7f, 1190), Vec3(3215, 14, 1240), 80 }, { "park_floor", 0, Vec3(3186, 1.7f, 1218), Vec3(3235, 6, 1240),
            80 }, { "park_museum", 0, Vec3(3306, 1.7f, 1236), Vec3(3330, 7, 1262), 75 },
        { "park_model", 0, Vec3(3312.5f, 1.75f, 1255.6f), Vec3(3321, .8f, 1262.5f), 75 }, { "park_lake", 0, Vec3(3296, 1.7f, 1113),
            Vec3(3400, 1, 1085), 70 }, { "park_cafe", 0, Vec3(3338.5f, 1.7f, 1120), Vec3(3350, 1.1f, 1125), 85 },
        { "park_boats", 0, Vec3(3372, 1.7f, 1124), Vec3(3340, 1, 1112), 75 }, { "park_play", 0, Vec3(3424, 1.7f, 1272), Vec3(3395, 1, 1292), 75 },
            { "park_skate", 0, Vec3(3446, 1.7f, 1277), Vec3(3466, 1, 1291), 80 },
        { "grave_over", 1, Vec3(2640, 60, 960), Vec3(2800, 0, 1080), 65 }, { "grave_view", 1, Vec3(2842, 10.6f, 1072), Vec3(2700, 3, 1090), 60 },
            { "grave_gate", 1, Vec3(2655, 1.7f, 1080), Vec3(2677, 5, 1086), 80 }, { "grave_stair", 1, Vec3(2704, 1.7f, 1086), Vec3(2760, 5, 1080),
            70 },
        { "grave_rows", 1, Vec3(2797, 7.1f, 1064), Vec3(2780, 5.5f, 1070), 75 }, { "grave_top", 1, Vec3(2862, 10.6f, 1072), Vec3(2850, 11, 1081),
            80 }, { "grave_chapel", 1, Vec3(2690.5f, 1.7f, 1110.5f), Vec3(2690, 1.8f, 1125), 80 }, { "grave_yard", 1, Vec3(2703, 1.7f, 1100),
            Vec3(2690, 4, 1112), 80 },
        { "grave_dig", 1, Vec3(2697, 1.7f, 1036), Vec3(2688, .5f, 1042), 75 }, { "grave_urns", 1, Vec3(2960, 1.7f, 1047), Vec3(2973, 1, 1044), 85 },
            { "grave_east", 1, Vec3(2995, 40, 1140), Vec3(2850, 4, 1080), 60 }, { "grave_path", 1, Vec3(2830, 6.0f, 1118), Vec3(2800, 5, 1106), 80 },
        { "river_over", 2, Vec3(1780, 70, 1330), Vec3(1930, 0, 1430), 70 }, { "river_gantry", 2, Vec3(1862, 2.3f, 1405), Vec3(1905, 8, 1405), 75 },
            { "river_land", 2, Vec3(1950, 1.7f, 1404), Vec3(1904, 7, 1400), 75 }, { "river_sign", 2, Vec3(1908, 1.7f, 1100), Vec3(1950, 8, 1110),
            85 },
        { "river_tug", 2, Vec3(1923, 1.7f, 1184), Vec3(1939, 1.5f, 1197), 80 }, { "river_beach", 2, Vec3(1914, 1.7f, 1002), Vec3(1942, 1, 1028),
            80 }, { "river_kayak", 2, Vec3(1888, 1.7f, 946), Vec3(1935, 2, 960), 75 }, { "river_dogs", 2, Vec3(1919, 1.7f, 1276),
            Vec3(1940, .8f, 1292), 80 },
        { "river_bar", 2, Vec3(1890, 2.3f, 1465), Vec3(1870, 1.5f, 1459), 80 }, { "river_beds", 2, Vec3(1920, 1.8f, 1637), Vec3(1938, 1, 1660), 80 },
            { "river_mist", 2, Vec3(1922, 1.7f, 1588), Vec3(1931, 1.6f, 1606), 80 }, { "river_ferry", 2, Vec3(1908, 1.8f, 1655), Vec3(1880, 2, 1663),
            80 },
        { "river_fish", 2, Vec3(1893, 2.3f, 1863), Vec3(1855, 1.6f, 1861), 70 }, { "river_walk", 2, Vec3(1907, 1.7f, 1540), Vec3(1906, 2, 1440),
            70 }, { "river_seats", 2, Vec3(1910, 1.7f, 1518), Vec3(1926, 1, 1531), 80 }, { "river_south", 2, Vec3(1908, 1.7f, 1765),
            Vec3(1935, 2, 1830), 80 },
        { "park_ride", 0, Vec3(3281, 1.7f, 1150), Vec3(3262, 3, 1165), 75 }, { "park_dome", 0, Vec3(3286, 1.7f, 1184), Vec3(3304, 4, 1192), 80 },
            { "park_field", 0, Vec3(3122, 1.7f, 1076), Vec3(3080, 1, 1045), 75 }, { "park_east", 0, Vec3(3500, 90, 1000), Vec3(3330, 0, 1170), 65 },
    };
    for (const Shot& s : shots) {
        if (!wants(argc, argv, "pictures") && !wants(argc, argv, s.name)) continue;
        NyDetail d = s.piece == 1 ? stones : s.piece ? bank : park;
        addRide(d, parkRides, 1023.0, 14);
        picture(b, d, s.name, s.eye, s.to, s.fov);
    }
    return done();
}
