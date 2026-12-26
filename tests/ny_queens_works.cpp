// ny_queens_works - the houses of worship, the repair shops, the stores and tanks, the
// studios, and what moves among them.
//
//   EXTRA="$(cat build_ny/queens/works_extra.txt)" bash build_ny/queens/q.sh ny_queens_works $(cat build_ny/queens/works_src.txt) [-- picture words]
#include "ny_queens_common.cpp"
#include "../src/world/QueensStudioKit.h"
using namespace qt;

// Where the faults that audit() counts are, and what each range costs.
static void where(const NyDetail& d) {
    int shown = 0;
    std::map<float, size_t> cost;
    for (const NyPart& p : d.parts) {
        cost[p.range] += p.tris();
        for (int s = 0; s <= (int)NySkin::Count; ++s) {
            const SimpleMeshData& m = s < (int)NySkin::Count ? p.skin[s] : p.glow;
            for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
                const SimpleVertex &a = m.verts[m.idx[i]], &c = m.verts[m.idx[i + 1]], &e = m.verts[m.idx[i + 2]];
                const Vec3 n = cross(c.pos - a.pos, e.pos - a.pos);
                if (length(n) > 1e-7f && dot(n, a.nrm) < 0 && shown++
                    < 12) std::printf("        inside out at %.2f %.2f %.2f, skin %d, range %.0f, size %g\n", a.pos.x, a.pos.y, a.pos.z, s,
                    p.range, length(n));
            }
        }
    }
    for (const auto& [r, n] : cost) std::printf("        range %.0f: %zu triangles\n", r, n);
}

struct View { const char* name; Vec3 eye, to; float fov; };

int main(int argc, char** argv) {
    Bench b;
    if (wants(argc, argv, "prices")) {                            // what one of each thing costs
        using namespace queenspart::works;
        auto price = [](const char* what, const std::function<void(Hand&)>& f) { NyDetail d; { Sheets s(d);
                Hand h(s, Frame::facing(Vec3(2400, 0, 1040), Vec3(0, 0, 1))); f(h); } size_t n = 0; for (const NyPart& p : d.parts) n += p.tris();
            std::printf("%s %zu; ", what, n); };
        price("saloon", [](Hand& h) { parked(h, 0, 0, 0, nystreet::Car::Saloon, Vec3(.3f, .3f, .3f)); });
        price("wreck", [](Hand& h) { wreck(h, 0, 0, 0, 0, .9f, Vec3(.3f, .3f, .3f), 5); });
        price("tyres x5", [](Hand& h) { tyreStack(h.kit, 0, 0, 5); }); price("tyre wall 4 m", [](Hand& h) { tyreWall(h.kit, 0, 4, 0, 4, 0); });
        price("drum", [](Hand& h) { barrelDrum(h.kit, 0, 0, 0, Vec3(.3f, .3f, .3f)); });
        price("pallets x5", [](Hand& h) { pallets(h.kit, 0, 0, 5); });
        price("lorry", [](Hand& h) { lorry(h, Load::Box, Vec3(.3f, .3f, .3f), Vec3(.3f, .3f, .3f), "NAME OF FIRM"); });
        price("fork lift", [](Hand& h) { forklift(h, Vec3(.3f, .3f, .3f), 1); });
        price("tin 10 m", [](Hand& h) { corrugated(h.kit, 0, 10, 0, 4, 0, Vec3(.3f, .3f, .3f), 5); });
        price("board", [](Hand& h) { board(h.kit, "ROJAS & SONS MUFFLERS", 0, 4, 0, 9, 1, Vec3(.3f, .3f, .3f), Vec3(.5f, .5f, .5f),
                "WELDING - CUSTOM PIPES - 20 MINUTES"); });
        price("bunting", [](Hand& h) { bunting(h.kit, Vec3(-6, 4, 0), Vec3(6, 4, 0), .4f, 4); });
        price("mesh 10 m", [](Hand& h) { mesh(h, 0, 10, 0, 2.4f, Vec3(.3f, .3f, .3f)); }); price("garage", [](Hand& h) { garage(h); });
        price("body shop", [](Hand& h) { bodyShop(h); }); price("wash", [](Hand& h) { carWash(h); }); price("yard", [](Hand& h) { scrapYard(h); });
        price("stage 3 inside", [](Hand& h) { stageInside(h); }); price("props", [](Hand& h) { propStore(h); });
        price("chair", [](Hand& h) { directorsChair(h, 0, 0, 0, "ARDEN", Vec3(.3f, .3f, .3f)); });
        price("camera", [](Hand& h) { filmCamera(h.kit, true); });
        price("shirt", [](Hand& h) { nyshop::shirt(h.kit, 0, 1, 0, .5f, 1, Vec3(.3f, .3f, .3f), true); });
        price("light", [](Hand& h) { lightStand(h.kit, 0, 0, 2, 0, true); });
        std::printf("\n"); return 0;
    }
    if (wants(argc, argv, "sheds")) {
        for (const House& h : b.town.houses) if (h.kind == Home::Shed) std::printf("%.1f..%.1f %.1f..%.1f out %.0f %.0f high %.1f front %.1f\n",
            h.at.x0, h.at.x1, h.at.z0, h.at.z1, h.out.x, h.out.z, h.high, h.front); return 0; }
    Budget few;
    few.solids = 300; few.near_ = 62000;
    if (argc < 2 || wants(argc, argv, "faith")) {
        const NyDetail d = audit(b, "worship", worship, few);
        where(d);
        const Vec3 lo(2486, -1, 1576), hi(2548, 40, 1656);
        walk(b, d, "the church: nave, font, chancel, chapel, tower, gallery, garden", lo, hi, Vec3(2495.5f, 0, 1604), {
            Vec3(2512, .45f, 1604.2f), Vec3(2510, .45f, 1600.5f), Vec3(2539.5f, .9f, 1604.2f), Vec3(2520, .45f, 1616), Vec3(2508, .45f, 1616),
                Vec3(2507.5f, 4.15f, 1604.2f), Vec3(2509, 0, 1631) });
        const Vec3 lo2(2826, -1, 1576), hi2(2890, 40, 1656);
        walk(b, d, "the temple: gate, court, tank, canteen, hall, all three shrines", lo2, hi2, Vec3(2835, 0, 1610), {
            Vec3(2850, 0, 1604), Vec3(2850.3f, 0, 1634.7f), Vec3(2872, 0, 1635), Vec3(2862, .6f, 1610.2f), Vec3(2874, .6f, 1610.2f),
                Vec3(2875, .6f, 1603.2f), Vec3(2875, .6f, 1617.2f) });
        const Vec3 lo3(2998, -1, 1576), hi3(3062, 40, 1656);
        walk(b, d, "the mosque: portal, court, washing place, hall, niche, garden", lo3, hi3, Vec3(3007, 0, 1624.2f), {
            Vec3(3019, .15f, 1624.2f), Vec3(3022, .15f, 1635), Vec3(3042, .45f, 1622), Vec3(3053, .45f, 1624.2f), Vec3(3036, .45f, 1634),
                Vec3(3025, 0, 1595) });
        const View v[] = {
            { "faith_church", Vec3(2478, 1.7f, 1622), Vec3(2510, 14, 1606), 75 }, {
                "faith_church_over", Vec3(2470, 40, 1655), Vec3(2520, 6, 1614), 60 },
            { "faith_nave", Vec3(2507.5f, 2.15f, 1604.2f), Vec3(2540, 4.2f, 1604.2f), 75 }, {
                "faith_loft", Vec3(2532, 2.3f, 1603.0f), Vec3(2505, 5.2f, 1605.5f), 70 },
            { "faith_temple", Vec3(2825, 1.7f, 1602), Vec3(2846, 9, 1611), 72 }, {
                "faith_temple_over", Vec3(2818, 34, 1650), Vec3(2862, 4, 1613), 60 },
            { "faith_court", Vec3(2849, 1.7f, 1601), Vec3(2866, 4, 1614), 75 }, {
                "faith_hall", Vec3(2860, 2.3f, 1609), Vec3(2882, 2.6f, 1610.5f), 75 },
            { "faith_mosque", Vec3(2994, 1.7f, 1610), Vec3(3020, 11, 1626), 75 }, {
                "faith_mosque_over", Vec3(2990, 42, 1590), Vec3(3036, 5, 1618), 60 },
            { "faith_mcourt", Vec3(3017.5f, 1.85f, 1629), Vec3(3030, 5, 1622), 80 }, {
                "faith_prayer", Vec3(3030.5f, 2.15f, 1629), Vec3(3054, 5.0f, 1622), 80 } };
        for (const View& q : v) if (wants(argc, argv, "pictures") || wants(argc, argv, q.name)) picture(b, d, q.name, q.eye, q.to, q.fov);
    }
    if (argc < 2 || wants(argc, argv, "repairs")) {
        Budget cap; cap.solids = 450; cap.near_ = 80000;                 // the cars in the yard are cars: docs/city/shapes.md
        const NyDetail d = audit(b, "repairs", repairs, cap);
        where(d);
        const Vec3 lo(2325, -1, 1000), hi(2400, 20, 1085), lo2(2400, -1, 1000), hi2(2486, 20, 1085), lo3(2492, -1, 1000), hi3(2582, 20, 1085),
            lo4(2570, -1, 1000), hi4(2655, 20, 1085);
        walk(b, d, "the garage: bays, office, pit, back door, lane", lo2, hi2, Vec3(2451, 0, 1006.5f), {
            Vec3(2452.8f, 0, 1019), Vec3(2443.7f, 0, 1017.5f), Vec3(2443.7f, 0, 1021.6f), Vec3(2455, 0, 1026), Vec3(2442.1f, 0, 1030.2f),
                Vec3(2445, 0, 1036), Vec3(2430, 0, 1042.5f) });
        walk(b, d, "the body shop: floor, booth, counter, back door", lo3, hi3, Vec3(2551, 0, 1006.5f), {
            Vec3(2551.6f, 0, 1016), Vec3(2551, 0, 1022.3f), Vec3(2548, 0, 1023.8f), Vec3(2542, 0, 1016), Vec3(2558.9f, 0, 1030.8f),
                Vec3(2559, 0, 1038) });
        walk(b, d, "the wash, end to end, and out to the lane", lo, hi, Vec3(2329.5f, 0, 1064), { Vec3(2340, 0, 1065.4f), Vec3(2364, 0, 1065.4f),
                Vec3(2368, 0, 1060) });
        walk(b, d, "the scrap yard: gate, press, back way to the lane", lo4, hi4, Vec3(2628, 0, 1078), { Vec3(2630, 0, 1062), Vec3(2633, 0, 1050),
                Vec3(2624, 0, 1040) });
        walk(b, d, "the pavement of Yardmaster Road", lo2, hi2, Vec3(2404, 0, 1007.5f), { Vec3(2480, 0, 1007.5f) });
        walk(b, d, "the lane of the first block, end to end", lo2, hi2, Vec3(2402, 0, 1040), { Vec3(2484, 0, 1042.5f) });
        const View v[] = {
            { "rep_over", Vec3(2322, 46, 992), Vec3(2410, 0, 1046), 65 }, { "rep_over2", Vec3(2662, 42, 1100), Vec3(2590, 0, 1046), 65 }, {
                "rep_street", Vec3(2400, 1.7f, 1004), Vec3(2440, 3, 1012), 75 },
            { "rep_lane", Vec3(2395, 1.7f, 1041.5f), Vec3(2440, 1.5f, 1043), 75 }, {
                "rep_garage", Vec3(2450, 1.7f, 1014.5f), Vec3(2445, 1.6f, 1028), 85 }, {
                "rep_garage2", Vec3(2446.8f, 1.7f, 1026.5f), Vec3(2460, 1.8f, 1016), 85 },
            { "rep_front", Vec3(2451, 1.7f, 996), Vec3(2451, 3, 1012), 80 }, {
                "rep_body", Vec3(2560.5f, 1.7f, 1015), Vec3(2545, 1.8f, 1028), 85 }, {
                "rep_booth", Vec3(2550.3f, 1.7f, 1023.5f), Vec3(2546, 1.2f, 1029), 85 },
            { "rep_wash", Vec3(2326, 1.7f, 1057), Vec3(2344, 2.6f, 1064), 75 }, {
                "rep_washin", Vec3(2343, 1.7f, 1061.6f), Vec3(2362, 1.4f, 1064), 80 }, {
                "rep_scrap", Vec3(2629, 1.7f, 1082), Vec3(2620, 3, 1058), 85 },
            { "rep_scrap2", Vec3(2640, 13, 1078), Vec3(2616, 2, 1056), 80 }, {
                "rep_truck", Vec3(2412, 1.7f, 1038), Vec3(2406, 1.5f, 1043.5f), 80 }, {
                "rep_row", Vec3(2530, 1.7f, 1083), Vec3(2560, 3, 1074), 75 } };
        NyDetail m = d;
        addRide(m, workRides, 1022, 14);
        for (const View& q : v) if (wants(argc, argv, "pictures") || wants(argc, argv, q.name)) picture(b, m, q.name, q.eye, q.to, q.fov);
    }
    if (argc < 2 || wants(argc, argv, "stores")) {
        const NyDetail d = audit(b, "stores", stores, few);
        where(d);
        walk(b, d, "the pump house, its desk and its pumps", Vec3(2170, -1, 1820), Vec3(2215, 20, 1862), Vec3(2193, 0, 1852),
            { Vec3(2193, 0, 1843), Vec3(2199, 0, 1841.3f), Vec3(2186, 0, 1841.2f) });
        walk(b, d, "tank 11: over the wall, up the stair, round the top", Vec3(1995, -1, 1812), Vec3(2045, 30, 1862), Vec3(2005, 0, 1855),
            { Vec3(2005, 0, 1845), Vec3(2020, 11.45f, 1834) });
        walk(b, d, "the yard between two rows, and a dock", Vec3(1990, -1, 1030), Vec3(2060, 20, 1056), Vec3(1992, 0, 1042.5f),
            { Vec3(2055, 0, 1042.5f), Vec3(2012, 1.12f, 1035.3f) });
        walk(b, d, "the pavement of Aerodrome Road past the doors", Vec3(2000, -1, 1750), Vec3(2090, 20, 1765), Vec3(2004, 0, 1759.3f),
            { Vec3(2086, 0, 1759.3f) });
        const View v[] = {
            { "sto_over", Vec3(1975, 48, 985), Vec3(2080, 0, 1055), 65 }, { "sto_street", Vec3(2030, 1.7f, 1000), Vec3(2060, 6, 1012), 80 }, {
                "sto_yard", Vec3(2010, 1.7f, 1042.5f), Vec3(2050, 2.5f, 1041), 80 }, {
                "sto_yard2", Vec3(2205, 1.7f, 1124), Vec3(2240, 2.5f, 1122), 80 },
            { "sto_dock", Vec3(2068, 1.7f, 1044), Vec3(2060, 2, 1035), 85 }, {
                "sto_spur", Vec3(2022, 1.7f, 1795.5f), Vec3(2050, 2.5f, 1788), 75 }, {
                "sto_tanks", Vec3(1965, 60, 1990), Vec3(2110, 0, 1860), 65 }, { "sto_farm", Vec3(1990, 1.7f, 1858), Vec3(2040, 6, 1858), 80 },
            { "sto_top", Vec3(2020, 13.2f, 1828), Vec3(1935, 26, 1850), 75 }, {
                "sto_pump", Vec3(2186, 1.7f, 1843.5f), Vec3(2200, 1.6f, 1837), 85 }, {
                "sto_works", Vec3(2330, 1.7f, 1880), Vec3(2384, 16, 1850), 85 }, { "sto_gas", Vec3(2205, 1.7f, 1870), Vec3(2250, 14, 1888), 85 },
            { "sto_tower", Vec3(1968, 1.7f, 1815), Vec3(1938, 24, 1850), 85 }, { "sto_tower2", Vec3(1890, 22, 1905), Vec3(1938, 30, 1850), 75 }, {
                "sto_bay", Vec3(2226, 1.7f, 1802), Vec3(2212, 3, 1812), 85 } };
        for (const View& q : v) if (wants(argc, argv, "pictures") || wants(argc, argv, q.name)) picture(b, d, q.name, q.eye, q.to, q.fov);
    }
    if (argc < 2 || wants(argc, argv, "studios")) {
        const NyDetail d = audit(b, "studios", studios, few);
        where(d);
        walk(b, d, "the gate and the avenue, past the stages", Vec3(2255, -1, 1645), Vec3(2316, 20, 1672), Vec3(2311, 0, 1653),
            { Vec3(2296, 0, 1653), Vec3(2258, 0, 1657) });
        walk(b, d, "stage 3: the room, the ship, the catwalk", Vec3(2226, -1, 1660), Vec3(2272, 25, 1723), Vec3(2249, 0, 1663), {
            Vec3(2249, 0, 1680), Vec3(2262.2f, 0, 1700.5f), Vec3(2243.5f, 0, 1700), Vec3(2243.5f, 0, 1709.5f), Vec3(2229.2f, 7.6f, 1700),
                Vec3(2252, 7.6f, 1705), Vec3(2269, 7.6f, 1690) });
        walk(b, d, "the prop store and its rows", Vec3(2277, -1, 1662), Vec3(2305, 12, 1700), Vec3(2297, 0, 1666), { Vec3(2291, 0, 1674),
                Vec3(2291, 0, 1696), Vec3(2300, 0, 1680.2f), Vec3(2281.5f, 0, 1692) });
        walk(b, d, "the west, through the saloon doors and out behind", Vec3(2080, -1, 1602), Vec3(2166, 15, 1642), Vec3(2088, 0, 1620),
            { Vec3(2160, 0, 1620), Vec3(2102.5f, .1f, 1630.5f), Vec3(2102.5f, 0, 1633.2f) });
        walk(b, d, "Paris, the metro, a cafe table", Vec3(2046, -1, 1602), Vec3(2092, 15, 1637), Vec3(2086, 0, 1620), { Vec3(2053.5f, 0, 1621),
                Vec3(2063.5f, 0, 1614) });
        walk(b, d, "the yard of props to the sea", Vec3(1998, -1, 1640), Vec3(2150, 20, 1715), Vec3(2140, 0, 1657), { Vec3(2098, 0, 1682),
                Vec3(2026, 0, 1656), Vec3(2068, 0, 1700) });
        const View v[] = {
            { "stu_over", Vec3(2335, 52, 1560), Vec3(2215, 0, 1660), 65 }, { "stu_gate", Vec3(2330, 1.7f, 1664), Vec3(2300, 6, 1650), 85 }, {
                "stu_office", Vec3(2331, 1.7f, 1600), Vec3(2300, 8, 1618), 85 }, { "stu_ave", Vec3(2280, 1.7f, 1657), Vec3(2220, 5, 1658), 85 },
            { "stu_stage", Vec3(2250, 1.7f, 1675), Vec3(2256, 3.4f, 1700), 90 }, {
                "stu_set", Vec3(2258.5f, 1.7f, 1696), Vec3(2262, 1.6f, 1706), 85 }, {
                "stu_ship", Vec3(2243.5f, 1.7f, 1698.5f), Vec3(2243.5f, 1.4f, 1710), 80 }, {
                "stu_cat", Vec3(2229.3f, 9.3f, 1700), Vec3(2254, 2, 1699), 90 },
            { "stu_props", Vec3(2291, 1.7f, 1672.5f), Vec3(2290.5f, 1.8f, 1690), 90 }, {
                "stu_west", Vec3(2088, 1.7f, 1618), Vec3(2120, 3.2f, 1622), 85 }, {
                "stu_west2", Vec3(2158, 1.7f, 1622), Vec3(2120, 3.2f, 1617), 85 }, { "stu_back", Vec3(2112, 1.7f, 1641), Vec3(2095, 3, 1633), 85 },
            { "stu_paris", Vec3(2080, 1.7f, 1617), Vec3(2050, 5.5f, 1621), 90 }, { "stu_yard", Vec3(2100, 1.7f, 1676), Vec3(2085, 4, 1700), 95 }, {
                "stu_yard2", Vec3(2066, 1.7f, 1684), Vec3(2050, 5, 1700), 85 }, { "stu_sea", Vec3(2028, 1.8f, 1650), Vec3(1998, 5, 1659), 85 }, {
                "stu_lot", Vec3(1985, 48, 1745), Vec3(2090, 0, 1650), 65 }, { "stu_lane", Vec3(2170, 1.7f, 1654), Vec3(2110, 2, 1662), 80 } };
        NyDetail m = d;
        addRide(m, workRides, 1022, 14);
        for (const View& q : v) if (wants(argc, argv, "pictures") || wants(argc, argv, q.name)) picture(b, m, q.name, q.eye, q.to, q.fov);
    }
    if (wants(argc, argv, "movers")) {                           // the small moving things, close to
        using namespace queenspart::works;
        NyDetail d = made(b, worship), e = made(b, studios), g = made(b, repairs);
        for (NyDetail* q : { &e, &g }) for (NyPart& p : q->parts) d.parts.push_back(std::move(p));
        addRide(d, workRides, 1032, 14);
        const Vec3 off(-3, .4f, -3);
        for (const auto& [name, at] : { std::pair<const char*, Vec3>{ "mov_bell", churchBell() }, { "mov_vane", churchVane() },
            { "mov_gong", templeBell() }, { "mov_flag", templeFlag() } })
            picture(b, d, name, at + off, at, 70);
        picture(b, d, "mov_light", searchlight().at + Vec3(9, 2, -7), searchlight().at, 60);
        picture(b, d, "mov_crane", craneSpot().at + Vec3(10, 6, 13), craneSpot().at + Vec3(-3, 5, 0), 80);
    }
    if (argc < 2 || wants(argc, argv, "rides")) motion("workRides", workRides);
    return done();
}
