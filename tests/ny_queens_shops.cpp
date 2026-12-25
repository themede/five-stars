// ny_queens_shops - Meridian Avenue's shops, the night market, five rooms to eat and wash in.
//   EXTRA="src/world/NyCivicKit.cpp ..." bash build_ny/queens/q.sh ny_queens_shops QueensAve ... [-- one word per picture]
#include "ny_queens_common.cpp"
// The elevated line is somebody else's and its bumper() was still unwritten when this was: a fallback the linker takes only while there is no real one.
extern "C" void nyShopsNoBumper() {}
#pragma comment(linker, "/alternatename:?bumper@rail@queenspart@pm@@YAXAEAULayers@123@AEBUVec3@3@1@Z=nyShopsNoBumper")
using namespace qt;
int main(int argc, char** argv) {
    Bench b;
    Budget cap;
    cap.whole = 625000;
    cap.solids = 300;
    const NyDetail d = audit(b, "avenue", avenue, cap);
    Budget busy;
    busy.solids = 350;
    const NyDetail m = audit(b, "market", market, busy);
    motion("market", marketRide);
    Budget rooms;
    rooms.solids = 200;
    const NyDetail five = audit(b, "eating", eating, rooms);
    // ---- on foot ----
    auto brightest = [](const NyDetail& q) { float top = 0;
        for (const NyPart& p : q.parts) for (const SimpleMeshData& s : p.skin) for (const SimpleVertex& v : s.verts) top = std::max({ top, v.col.x,
        v.col.y, v.col.z }); return top; };
    for (const NyDetail* q : { &d, &m, &five }) check(brightest(*q) <= .85f, "no paint brighter than chalk", brightest(*q));
    int fronts = 0;
    for (const House& s : b.town.houses) fronts += s.kind == Home::Shops;
    check(fronts > 200 && d.parts.size() > 100, "shops in the plan", fronts);
    for (int i = 0; i + 1 < kCols; ++i) for (float side : { -1.0f, 1.0f }) {
        const float x0 = kX[i] + lineX(i) + 2, x1 = kX[i + 1] - lineX(i + 1) - 2, wall = kElZ + side * lineZ(kMeridian),
            kerb = kElZ + side * kerbZ(kMeridian), z = wall - side * 2.0f;
        if (side < 0 && (i < 2 || x0 > 2990)) continue;        // the market, the green, the park
        walk(b, d, "the pavement before the shops", Vec3(x0 - 2, -1, std::min(wall, kerb)), Vec3(x1 + 2, 3, std::max(wall, kerb)), Vec3(x0, 0, z),
            { Vec3(.5f * (x0 + x1), 0, z), Vec3(x1, 0, z) });
    }
    walk(b, m, "the market, from Gantry Street", Vec3(1990, -1, 1172), Vec3(2150, 4, 1322), Vec3(2146, 0, 1240), { Vec3(2120, 0, 1235.5f),
        Vec3(2060, 0, 1232.8f), Vec3(2060, 0, 1247.2f), Vec3(2016.4f, 0, 1222), Vec3(2050, 0, 1258.6f),
        Vec3(2050, 0, 1212.6f), Vec3(2088, 0, 1267), Vec3(2017, 0, 1188), Vec3(2100, 0, 1186.3f), Vec3(2067, 0, 1314), Vec3(2036, 0, 1294.8f),
            Vec3(2036, .8f, 1302), Vec3(2085, 0, 1288), Vec3(2067, 0, 1299), Vec3(1994, 0, 1240) });
    walk(b, m, "the green", Vec3(2155, -1, 1172), Vec3(2312, 4, 1322), Vec3(2162, 0, 1200), { Vec3(2234, 0, 1200), Vec3(2234, 0, 1220),
        Vec3(2266, 0, 1179.2f) });
    walk(b, m, "the green's north lawn", Vec3(2155, -1, 1252), Vec3(2312, 4, 1322), Vec3(2162, 0, 1284), { Vec3(2234, 0, 1280.6f),
        Vec3(2182, 0, 1291.2f), Vec3(2262, 0, 1313), Vec3(2300, 0, 1284) });
    walk(b, five, "the diner, its counter, its kitchen, its yard", Vec3(2328, -1, 1292), Vec3(2362, 3, 1326), Vec3(2346, 0, 1322),
        { Vec3(2346, .15f, 1314), Vec3(2356, .15f, 1313.8f), Vec3(2336.6f, .15f, 1313.8f), Vec3(2350, .15f, 1312.3f), Vec3(2342, .15f, 1309),
        Vec3(2349.5f, 0, 1302) });
    walk(b, five, "the bakery and its ovens", Vec3(2557, -1, 1334), Vec3(2574, 3, 1364), Vec3(2562.6f, 0, 1338), { Vec3(2562.6f, .15f, 1344),
        Vec3(2566, .15f, 1348.6f), Vec3(2561.3f, .15f, 1353.4f), Vec3(2565, .15f, 1358.2f) });
    walk(b, five, "the laundry", Vec3(2397, -1, 1334), Vec3(2414, 3, 1364), Vec3(2405.5f, 0, 1338), { Vec3(2405.5f, .15f, 1343.6f),
        Vec3(2405.4f, .15f, 1353.6f), Vec3(2401.7f, .15f, 1350), Vec3(2409.3f, .15f, 1357.8f) });
    walk(b, five, "the spice merchants", Vec3(2897, -1, 1296), Vec3(2915, 3, 1326), Vec3(2906, 0, 1322), { Vec3(2906, .15f, 1316.4f),
        Vec3(2906.4f, .15f, 1308.8f), Vec3(2910.5f, .15f, 1304.2f), Vec3(2905, .15f, 1303) });
    walk(b, five, "the dumpling house", Vec3(3077, -1, 1334), Vec3(3097, 3, 1364), Vec3(3083.2f, 0, 1338), { Vec3(3083.2f, .15f, 1343.6f),
        Vec3(3084.6f, .15f, 1349.1f), Vec3(3091, .15f, 1344.2f), Vec3(3092.6f, .15f, 1355.6f), Vec3(3085, .15f, 1359) });
    check(five.rooms.size() >= 10, "rooms", (double)five.rooms.size());
    int sells = 0, sits = 0;
    for (const NyPlace& p : five.places) { sells += p.use == NyUse::Shop; sits += p.use == NyUse::Seat; }
    check(sells == 5 && sits >= 15, "a counter in each, and seats", sells * 100 + sits);

    struct Look { const char* name; Vec3 eye, to; float fov; };
    static const Look looks[] = {
        { "ave1", { 2560, 1.7f, 1339.5f }, { 2600, 3.2f, 1346 }, 65 }, { "ave2", { 2600, 1.7f, 1324 }, { 2612, 4.2f, 1342 }, 75 },
            { "ave3", { 2608, 1.7f, 1337 }, { 2612, 1.8f, 1342 }, 70 },
        { "ave4", { 2700, 1.7f, 1320.4f }, { 2720, 1.9f, 1320.6f }, 70 }, { "ave5", { 2640, 22, 1330 }, { 2700, 2, 1330 }, 60 },
            { "ave6", { 2872, 1.7f, 1337.5f }, { 2885, 1.9f, 1343 }, 65 },
        { "ave7", { 2905, 1.7f, 1323 }, { 2896, 1.6f, 1318 }, 70 }, { "ave8", { 2030, 1.7f, 1336 }, { 2045, 2.5f, 1343 }, 70 }, };
    static const Look fair[] = {
        { "mk1", { 2149, 1.7f, 1240 }, { 2130, 3.4f, 1240 }, 70 }, { "mk2", { 2112, 1.7f, 1236.8f }, { 2080, 2.6f, 1240 }, 72 },
            { "mk3", { 2053, 1.7f, 1234.0f }, { 2049, 1.5f, 1230 }, 75 },
        { "mk4", { 2060, 38, 1330 }, { 2066, 0, 1258 }, 62 }, { "mk5", { 2070, 1.7f, 1212 }, { 2050, 1.6f, 1216 }, 72 },
            { "mk6", { 2040, 1.7f, 1286 }, { 2036, 2.6f, 1303 }, 75 },
        { "mk7", { 2095, 1.7f, 1283 }, { 2104, 4.2f, 1300 }, 78 }, { "mk8", { 2024, 1.7f, 1196 }, { 2016, 1.8f, 1186 }, 75 },
            { "mk9", { 2067, 1.7f, 1324 }, { 2067, 3, 1300 }, 70 },
        { "gr1", { 2222, 1.7f, 1189 }, { 2234, 2.4f, 1204 }, 70 }, { "gr2", { 2229, 1.7f, 1271 }, { 2234, 1.8f, 1284 }, 72 },
            { "gr3", { 2236, 34, 1158 }, { 2234, 0, 1215 }, 68 },
        { "gr4", { 2173, 1.7f, 1287 }, { 2183, 1.0f, 1292 }, 72 }, { "gr5", { 2256, 1.7f, 1172 }, { 2266, 2, 1181 }, 78 },
            { "gr6", { 2250, 1.7f, 1302 }, { 2262, 1, 1311 }, 78 }, };
    static const Look in[] = {
        { "ea1", { 2346, 1.7f, 1329 }, { 2346, 3.0f, 1310 }, 78 }, { "ea2", { 2356.4f, 1.75f, 1313.2f }, { 2342, 1.3f, 1313.4f }, 78 },
            { "ea3", { 2343, 1.75f, 1307.4f }, { 2350, 1.2f, 1305 }, 80 },
        { "ea4", { 2564, 1.7f, 1332 }, { 2565.5f, 3.2f, 1342 }, 78 }, { "ea5", { 2562.6f, 1.75f, 1343.4f }, { 2567, 1.4f, 1350 }, 78 },
            { "ea6", { 2562, 1.75f, 1353.5f }, { 2566.5f, 1.1f, 1358 }, 80 },
        { "ea7", { 2405.4f, 1.7f, 1332 }, { 2405.5f, 3.2f, 1342 }, 78 }, { "ea8", { 2405.4f, 1.75f, 1343.2f }, { 2405, 1.2f, 1352 }, 80 },
        { "ea9", { 2906, 1.7f, 1329 }, { 2906, 3.4f, 1318 }, 78 }, { "eb1", { 2906, 1.75f, 1316.8f }, { 2906.4f, 1.3f, 1308 }, 80 },
            { "eb2", { 2904, 1.75f, 1309.6f }, { 2911, 1.6f, 1314 }, 78 },
        { "eb3", { 3086, 1.7f, 1331 }, { 3087, 4, 1342 }, 80 }, { "eb4", { 3083.2f, 1.75f, 1343.2f }, { 3088, 1.3f, 1350 }, 80 },
            { "eb5", { 3093, 1.75f, 1355.6f }, { 3085, 1.1f, 1360 }, 80 }, { "eb6", { 2352, 14, 1282 }, { 2346, 1, 1306 }, 70 }, };
    for (const Look& l : in) if (wants(argc, argv, l.name)) { char f[40]; std::snprintf(f, sizeof f, "sh_%s", l.name);
        picture(b, five, f, l.eye, l.to, l.fov); }
    for (const Look& l : looks) if (wants(argc, argv, l.name)) { char f[40]; std::snprintf(f, sizeof f, "sh_%s", l.name);
        picture(b, d, f, l.eye, l.to, l.fov); }
    NyDetail live = m;
    addRide(live, marketRide, 1234.0, 21);
    for (const Look& l : fair) if (wants(argc, argv, l.name)) { char f[40]; std::snprintf(f, sizeof f, "sh_%s", l.name);
        picture(b, live, f, l.eye, l.to, l.fov); }
    return done();
}
