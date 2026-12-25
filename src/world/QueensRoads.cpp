// QueensRoads.cpp - the third borough's streets: their names, their widths, where
// they stop short for a park or a hill of graves, and the bridge that brings them in.
#include "Queens.h"
#include "Roads.h"
#include <algorithm>
#include <cmath>

namespace pm { namespace queens {
bool wideX(int i) { return i == 2 || i == 4 || i == 6 || i == 9; }
bool wideZ(int k) { return k == 2 || k == kPlaza || k == kMeridian || k == 6 || k == 8; }
float kerbX(int i) { return wideX(i) ? 7.0f : 4.6f; }
float kerbZ(int k) { return k == kMeridian ? 7.2f : wideZ(k) ? 7.0f : 4.6f; }
float lineX(int i) { return wideX(i) ? 11.4f : 9.0f; }
float lineZ(int k) { return k == kMeridian ? 12.0f : wideZ(k) ? 11.4f : 9.0f; }

const char* nameX(int i) {
    static const char* const n[kCols] = { "Cooperage Street", "Gantry Street", "Halfmoon Street", "Damson Street", "Hawthorn Street",
                                          "Larch Street", "Exposition Street", "Marigold Street", "Pavilion Street", "Eastern Meadow Road" };
    return n[i];
}
const char* nameZ(int k) {
    static const char* const n[kRows] = { "Yardmaster Road", "Anvil Road", "Carriage Road", "Plaza Boulevard", "Meridian Avenue",
                                          "Quince Road", "Longarch Road", "Orchard Road", "Aerodrome Road" };
    return n[k];
}

bool roadE(int i, int k) {
    if (i < 0 || i + 1 >= kCols) return false;
    switch (k) {
    case 1: return i < 4;                       // as far as the graves
    case 2: return i < 6;                       // ... and round them to the park
    case kPlaza: return i >= 2 && i < 6;        // before that the bridge is overhead
    case 7: return i >= 2;                      // the studios have the rest
    default: return k >= 0 && k < kRows;
    }
}
bool roadN(int i, int k) {
    if (i < 0 || i >= kCols || k < 0 || k + 1 >= kRows) return false;
    if (i == 1) return k < 6;
    if (i == 5) return k >= 2;
    if (i == 7 || i == 8) return k >= kMeridian;
    return true;
}
bool node(int i, int k) {
    return i >= 0 && i < kCols && k >= 0 && k < kRows && (roadE(i, k) || roadE(i - 1, k)) && (roadN(i, k) || roadN(i, k - 1));
}

// A climb of `rise` over `len`, level at both ends and rounded over `soft` metres.
static float climb(float s, float len, float rise, float soft) {
    s = clampf(s, 0.0f, len);
    const float g = rise / (len - soft);
    if (s < soft) return 0.5f * g * s * s / soft;
    if (s > len - soft) return rise - 0.5f * g * sq(len - s) / soft;
    return g * (s - 0.5f * soft);
}
constexpr float kTurnX = ny::kDriveX + kTurnR;                    // 815: heading east from here on
// Metres of road from the junction at the end of River Drive to that point.
static float bend() { return (kBridgeZ - kTurnR - 960.0f) + HALF_PI * kTurnR; }
// The decks' collision is square boxes, and on a bend a steep one stands up out of the road
// behind it: so the climb is before the turn and after it, and the turn itself nearly level.
static float roadY(float s) {                                     // by metres driven, up to the top of the first span
    const float turn = kBridgeZ - kTurnR - 960.0f, out = bend();
    return climb(s - 8.0f, turn - 8.0f, 6.1f, 40.0f) + climb(s - turn + 40.0f, out - turn + 80.0f, 4.5f, 40.0f) + climb(s - out, 250.0f, 6.4f, 60.0f);
}
float deckY(float x) {
    float y = roadY(bend() + x - kTurnX);
    y += climb(x - 900.0f, 280.0f, 2.4f, 130.0f);                 // arched a little over the water
    y -= climb(x - 1570.0f, 320.0f, 10.9f, 70.0f);
    return y - climb(x - 2140.0f, kBridgeDown - 2140.0f, 8.5f, 36.0f);
}

static int nodeAt(const RoadNet& net, float x, float z) {
    for (int i = 0; i < net.nodeCount(); ++i) {
        const Vec3 p = net.node(i).pos;
        if (std::fabs(p.x - x) < 0.5f && std::fabs(p.z - z) < 0.5f && std::fabs(p.y) < 0.5f) return i;
    }
    return -1;
}

void layRoads(RoadNet& net) {
    // Both of these stand already: the corner where River Drive comes down, and the
    // north end of Kings' first street.
    const int drive = nodeAt(net, ny::kDriveX, 960.0f), kingsEnd = nodeAt(net, kings::kAvenueX[0], kings::kStreetZ[0]);
    int at[kCols][kRows], nx[kCols], nz[kRows];
    for (int i = 0; i < kCols; ++i) nx[i] = net.addName(nameX(i));
    for (int k = 0; k < kRows; ++k) nz[k] = net.addName(nameZ(k));
    for (int i = 0; i < kCols; ++i) for (int k = 0; k < kRows; ++k) at[i][k] = node(i, k) ? net.addNode(Vec3(kX[i], 0, kZ[k])) : -1;
    auto street = [&](int a, int b, bool wide, float kerb, int name) {
        const int id = wide ? net.addLink(a, b, 2, 2, 0.5f * kerb, 13.0f) : net.addLink(a, b, 1, 1, kerb, 9.5f);
        if (!wide) net.setParking(id, 2.05f);
        net.setName(id, name);
        net.setClass(id, wide ? RoadClass::Avenue : RoadClass::Street);
    };
    for (int k = 0; k < kRows; ++k)
        for (int i = 0, last = -1; i < kCols; ++i) {
            if (!roadE(i - 1, k)) last = -1;
            if (at[i][k] < 0) continue;
            if (last >= 0) street(last, at[i][k], wideZ(k), kerbZ(k), nz[k]);
            last = at[i][k];
        }
    for (int i = 0; i < kCols; ++i)
        for (int k = 0, last = -1; k < kRows; ++k) {
            if (!roadN(i, k - 1)) last = -1;
            if (at[i][k] < 0) continue;
            if (last >= 0) street(last, at[i][k], wideX(i), kerbX(i), nx[i]);
            last = at[i][k];
        }
    if (kingsEnd >= 0) street(kingsEnd, at[0][0], false, kerbX(0), nx[0]);

    // ---- the bridge -------------------------------------------------------------
    if (drive < 0) return;
    const int name = net.addName("Meridian Bridge");
    std::vector<Vec3> line;
    const float straight = kBridgeZ - kTurnR - 960.0f;
    for (float s = 0; s < straight; s += 5.0f) line.push_back(Vec3(ny::kDriveX, roadY(s), 960.0f + s));
    for (int i = 0; i <= 36; ++i) {
        const float a = HALF_PI * (float)i / 36.0f;
        line.push_back(Vec3(kTurnX - kTurnR * std::cos(a), roadY(straight + kTurnR * a), kBridgeZ - kTurnR + kTurnR * std::sin(a)));
    }
    auto deck = [&](int a, int b, const std::vector<Vec3>& p, float speed) {
        net.setName(net.addShapedLink(a, b, p, RoadClass::Highway, 2, 2, ny::kHighwayLane, speed, ny::kMedian), name);
    };
    auto run = [&](std::vector<Vec3> p, float x0, float x1) {
        const int n = (int)std::ceil((x1 - x0) / 5.0f);
        for (int i = 1; i <= n; ++i) { const float x = lerpf(x0, x1, (float)i / (float)n); p.push_back(Vec3(x, deckY(x), kBridgeZ)); }
        return p;
    };
    const float mid = 0.5f * (kRockX0 + kRockX1);
    const int top = net.addNodeAt(Vec3(850.0f, deckY(850.0f), kBridgeZ)), rock = net.addNodeAt(Vec3(mid, deckY(mid), kBridgeZ));
    deck(drive, top, run(line, kTurnX, 850.0f), 16.0f);
    deck(top, rock, run({ Vec3(850.0f, deckY(850.0f), kBridgeZ) }, 850.0f, mid), 22.0f);
    deck(rock, at[2][kPlaza], run({ Vec3(mid, deckY(mid), kBridgeZ) }, mid, kX[2]), 20.0f);
}

// ================================= names =====================================
const char* placeName(const Vec3& p) {
    if (p.x < kBankX || (std::fabs(p.z - kBridgeZ) < 13.0f && p.x < kBridgeDown && p.y > 3.0f)) return "Meridian Bridge";
    if (p.z > kRunwayZ - 90.0f && p.x > kAirfield.x0) return "Marsh Point Airfield";
    if (std::fabs(p.z - kElZ) < 8.0f && p.x > kElX0 && p.x < kElX1 && p.y > 4.5f) return "Meridian Avenue Elevated";
    for (int k = 0; k < kRows; ++k) {
        if (std::fabs(p.z - kZ[k]) > lineZ(k)) continue;
        for (int i = 0; i + 1 < kCols; ++i) if (p.x > kX[i] - lineX(i) && p.x < kX[i + 1] + lineX(i + 1) && roadE(i, k)) return nameZ(k);
    }
    for (int i = 0; i < kCols; ++i) {
        if (std::fabs(p.x - kX[i]) > lineX(i)) continue;
        for (int k = 0; k + 1 < kRows; ++k) if (p.z > kZ[k] && p.z < kZ[k + 1] && roadN(i, k)) return nameX(i);
        if (i == 0 && p.z < kZ[0]) return nameX(0);
    }
    struct Area { const NyRect& r; const char* name; };
    static const Area areas[] = { { kYard, "Meadow Yard" }, { kGantry, "Gantry Point" }, { kMarket, "The Lantern Market" },
        { kGreen, "Bridge Green" }, { kRepairA, "The Iron Corner Works" },
                                  { kRepairB, "The Iron Corner Works" }, { kGraves, "Hillrest Cemetery" }, { kFair, "Exposition Meadows" },
                                      { kStudios, "Silverline Studios" },
                                  { kAirfield, "Marsh Point Airfield" }, { kTanks, "Marsh Point Tanks" } };
    for (const Area& a : areas) if (a.r.has(p.x, p.z)) return a.name;
    return p.z < 1165.0f ? "Anvil Town" : p.z < 1330.0f ? "Meridian Gardens" : p.z < 1570.0f ? "Longarch" : "Orchard Village";
}
std::vector<NyLabel> labels() {
    auto mid = [](const NyRect& r) { return Vec3(0.5f * (r.x0 + r.x1), 0, 0.5f * (r.z0 + r.z1)); };
    return { { "ANVIL TOWN", Vec3(2150, 0, 1085), 0 }, { "MERIDIAN GARDENS", Vec3(2740, 0, 1240), 0 }, { "LONGARCH", Vec3(2660, 0, 1500), 0 },
        { "ORCHARD VILLAGE", Vec3(3080, 0, 1660), 0 },
             { "Meadow Yard", Vec3(2700, 0, 955), 1 }, { "Gantry Point", Vec3(1938, 0, 1420), 1 }, { "Lantern Market", mid(kMarket), 1 },
                 { "Bridge Green", mid(kGreen), 2 },
             { "Iron Corner Works", Vec3(2490, 0, 1042), 1 }, { "Hillrest Cemetery", mid(kGraves), 1 }, { "Exposition Meadows", mid(kFair), 1 },
                 { "Silverline Studios", mid(kStudios), 1 },
             { "Marsh Point Airfield", Vec3(3000, 0, 1880), 1 }, { "Meridian Bridge", Vec3(1300, 0, 1240), 1 },
                 { "Halfway Rock", Vec3(1476, 0, 1195), 2 } };
}
}} // namespace pm::queens
