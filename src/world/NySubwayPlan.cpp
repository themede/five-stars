// NySubwayPlan.cpp - the plan of each station: where its platforms are, where the
// stairs come through, how large the hall above is, and what colours it was given.
#include "NySubwayKit.h"
#include <algorithm>
#include <cmath>

namespace pm { namespace nysub {

// ================================ the network ================================
namespace {
Station eighth(const char* name, int street, Layout l, int corners, std::initializer_list<float> mouths = {}) {
    Station t{ name, street, false, ny::streetZ(street), 62.0f, -9.0f, l == Layout::Express ? 11.1f : 10.1f, l, corners };
    if (street == 1 || street == 23) t.wall = 8.6f;
    t.line = kEighth; t.avenue = -330.0f; t.cross = t.mid; t.kerb = ny::wideStreet(street) ? 7.0f : 4.6f; t.hallHalf = kHallHalf;
    int c = 0;
    for (float m : mouths) t.mouth[c++] = m;
    return t;
}
// A deep one lies off its avenue, at the `end` of the platform away from which one goes.
Station deep(const char* name, int line, float avenue, float cross, float kerb, float hallHalf_, int end, int host, int corners, const char* where, std::initializer_list<float> mouths = {}) {
    Station t{ name, 0, false, 0.0f, 47.0f, -16.5f, kDeepWall, Layout::Deep, corners };
    t.line = line; t.avenue = avenue; t.cross = cross; t.kerb = kerb; t.hallHalf = hallHalf_; t.end = end; t.host = host; t.where = where;
    t.mid = avenue - (float)end * (hallHalf_ + kShaft + kBoxEnd + t.half);
    int c = 0;
    for (float m : mouths) t.mouth[c++] = m;
    return t;
}
std::vector<Station> network() {
    std::vector<Station> v(kStation, kStation + kStations);
    for (int i = 0; i < kStations; ++i) v[(size_t)i].line = v[(size_t)i].shuttle ? kShuttleLine : kFifth;
    // Eighth Avenue: 8 to 16.
    v.push_back(eighth("FOUNDRY",        1,  Layout::Side,    2 | 4 | 8));
    v.push_back(eighth("MERCHANTS",      4,  Layout::Express, 1 | 2));
    v.push_back(eighth("LIBRARY",        7,  Layout::Side,    2));
    v.push_back(eighth("EIGHTH AVENUE",  10, Layout::Express, 4, { 0, 0, 16.5f, 0 }));
    v.push_back(eighth("HATTERS ROW",    13, Layout::Side,    1 | 4, { 6.5f, 0, 9.5f, 0 }));
    Station g = eighth("CROSSTOWN",      15, Layout::Ghost, 0);
    g.half = 35.0f;                                      // never opened, never finished
    v.push_back(g);
    v.push_back(eighth("PARK WEST",      17, Layout::Side,    1 | 8, { 0, 0, 0, 6.0f }));
    v.push_back(eighth("CARRIAGE GATE",  20, Layout::Express, 1 | 2 | 8));
    v.push_back(eighth("NORTH END",      23, Layout::Side,    1 | 2 | 4));
    // The crosstown: 17 to 22.
    const float cross = ny::streetZ(10), north = ny::streetZ(23);
    v.push_back(deep("EIGHTH AVENUE", kCrosstown, -330.0f, cross, 7.0f, kHallHalf, 1, 11, 0, ""));
    v.push_back(deep("TERMINAL",      kCrosstown, kX,      cross, 7.0f, kHallHalf, 1, 2, 0, ""));
    v.push_back(deep("FIRST AVENUE",  kCrosstown, 630.0f,  cross, 7.0f, kHallHalf, 1, -1, 1 | 4, "20TH STREET"));
    v.push_back(deep("ROPEWALK",      kCrosstown, 2160.0f, -80.0f, 4.6f, kHallHalf, 1, -1, 2 | 8, "IVY STREET"));
    v.push_back(deep("KINGS PARKWAY", kCrosstown, 2372.0f, -80.0f, 4.6f, 12.9f, 1, -1, 1 | 2 | 4 | 8, "IVY STREET", { 0, 0, 9.0f, 9.0f }));
    v.push_back(deep("EAST END",      kCrosstown, 2705.0f, -80.0f, 4.6f, 7.1f, 1, -1, 1 | 2 | 4 | 8, "IVY STREET"));
    // The line to Queens: 23 to 29.
    v.push_back(deep("NORTH END",      kNorthern, -330.0f, north, 4.6f, kHallHalf, -1, 16, 0, ""));
    v.push_back(deep("UPTOWN",         kNorthern, kX,      north, 4.6f, kHallHalf, -1, 5, 0, ""));
    v.push_back(deep("KILN HILL",      kNorthern, 430.0f,  north, 4.6f, 9.4f, -1, -1, 2 | 8, "33RD STREET", { 0, 7.0f, 0, 9.5f }));
    v.push_back(deep("HALFMOON",       kNorthern, 2320.0f, 1330.0f, 7.2f, 9.2f, -1, -1, 1 | 2 | 4 | 8, "MERIDIAN AVENUE", { 0, 0, 9.0f, 9.0f }));
    v.push_back(deep("HAWTHORN",       kNorthern, 2660.0f, 1330.0f, 7.2f, 9.2f, -1, -1, 1 | 2 | 4 | 8, "MERIDIAN AVENUE", { 0, 0, 9.0f, 9.0f }));
    v.push_back(deep("EXPOSITION",     kNorthern, 3000.0f, 1330.0f, 7.2f, 9.2f, -1, -1, 1 | 2 | 4 | 8, "MERIDIAN AVENUE", { 0, 0, 9.0f, 9.0f }));
    v.push_back(deep("EASTERN MEADOW", kNorthern, 3510.0f, 1330.0f, 7.2f, 9.2f, 1, -1, 1 | 2 | 4 | 8, "MERIDIAN AVENUE", { 0, 9.5f, 9.0f, 10.5f }));
    return v;
}
const std::vector<Station>& all() { static const std::vector<Station> v = network(); return v; }
}
const Station& stationAt(int i) { return all()[(size_t)i]; }
int stationCount() { return (int)all().size(); }
const std::vector<Stair>& allStairs() {
    static const std::vector<Stair> v = [] {
        std::vector<Stair> q = stairs();
        for (int i = kStations; i < stationCount(); ++i) stairsOf(stationAt(i), i, q);
        return q;
    }();
    return v;
}
const LineLook& lineOf(int line) {
    static const LineLook v[kLines] = {
        { "Fifth Avenue",  "H", ink::lineCol, true, Vec3(kX, 0, 0), -kLineEnd, kLineEnd },
        { "Shuttle",       "S", ink::shuttleCol, false, Vec3(0, 0, kShuttleZ), -39.4f, 394.4f },
        { "Eighth Avenue", "K", Vec3(.03f, .10f, .40f), true, Vec3(-330.0f, 0, 0), -kLineEnd, kLineEnd },
        { "Crosstown",     "T", Vec3(.62f, .20f, .02f), false, Vec3(0, 0, ny::streetZ(10) + 1.1f), -463.6f, 2675.4f },
        { "Northern",      "Y", Vec3(.28f, .04f, .30f), false, Vec3(0, 0, ny::streetZ(23) - 1.1f), -297.4f, 3479.9f } };
    return v[line];
}
const std::vector<Service>& services() {
    static const std::vector<Service> v = {
        { "H", "Fifth Avenue",          kFifth,       0, kLineTrains, kCars, false, { 0, 1, 2, 4, 5 } },
        { "S", "Shuttle",               kShuttleLine, kShuttle, 1, kShuttleCars, false, { 6, 7 } },
        { "K", "Eighth Avenue local",   kEighth,      kTrains, kEighthTrains, kCars, false, { 8, 9, 10, 11, 12, 14, 15, 16 } },
        { "W", "Eighth Avenue express", kEighth,      kTrains + kEighthTrains, kExpressTrains, kCars, true, { 9, 11, 15 } },
        { "T", "Crosstown to Kings",    kCrosstown,   kTrains + kEighthTrains + kExpressTrains, 5, kDeepCars, false, { 17, 18, 19, 20, 21, 22 } },
        { "Y", "Northern to Queens",    kNorthern,    kTrains + kEighthTrains + kExpressTrains + 5, 6, kDeepCars, false, { 23, 24, 25, 26, 27, 28, 29 } } };
    return v;
}
int serviceOf(int train) {
    int k = 0;
    for (size_t i = 0; i < services().size(); ++i) if (train >= services()[i].first) k = (int)i;
    return k;
}
int trainCount() { static const int n = services().back().first + services().back().trains; return n; }
std::vector<int> onLine(int line) {
    std::vector<int> v;
    for (int i = 0; i < stationCount(); ++i) if (stationAt(i).line == line) v.push_back(i);
    std::sort(v.begin(), v.end(), [](int a, int b) { return stationAt(a).mid < stationAt(b).mid; });
    return v;
}
int marksOf(const Station& t) {
    int m = 0;
    for (size_t i = 0; i < services().size(); ++i) for (int q : services()[i].stops) if (&stationAt(q) == &t) m |= 1 << i;
    return m;
}
Way hallWay(int i) {
    const Station& t = stationAt(i);
    return t.kerb > 0 ? Way{ Vec3(t.avenue, 0, 0), true } : wayOf(t.line);
}
// A deep line's passage leaves its hall a little off the crossing's middle: a stair
// to the older platforms has its first step there.
std::vector<Gap> hallDoors(int i, int side) {
    std::vector<Gap> v;
    if (const SignalRoom q = i == 2 && side < 0 ? signalRoom() : SignalRoom(); q.any) v.push_back({ q.door0, q.door1, kHallY, kHallY + 2.2f });
    if (i == 2 && side > 0) v.push_back({ kShuttleZ - 5.0f, kShuttleZ - 2.6f, kHallY, kHallY + 2.5f });   // to the shuttle
    for (int j = kStations; j < stationCount(); ++j) {
        const Station& t = stationAt(j);
        if (t.layout != Layout::Deep || (t.host < 0 ? j : t.host) != i || side != -t.end) continue;
        const float s = lineOf(t.line).o.z + middle(t.line, t.mid);
        v.push_back({ s - 1.7f, s + 1.7f, kHallY, kHallY + 2.5f });
    }
    return v;
}

// ================================ one station ================================
Rect2 boxOf(int i) {
    const Station& t = stationAt(i);
    const float s0 = t.mid - t.half - kBoxEnd, s1 = t.mid + t.half + kBoxEnd;
    if (t.layout == Layout::Deep) { const float m = middle(t.line, t.mid); return { m - t.wall, s0, m + t.wall, s1 }; }
    return t.layout == Layout::Single ? Rect2{ -t.wall, s0, kShuttleTrack + kReach, s1 } : Rect2{ -t.wall, s0, t.wall, s1 };
}

Behind behindOf(int i) {
    switch (stationAt(i).layout) {
    case Layout::Vault:  return { true, 1, 5.3f, 8.3f, true };
    case Layout::Single: return { true, i == 6 ? -1 : 1, -5.0f, -2.6f, false };
    default:             return {};
    }
}

std::vector<Platform> platformsOf(int i) {
    const Station& t = stationAt(i);
    float s0 = t.mid - t.half, s1 = t.mid + t.half;
    const Behind b = behindOf(i);                        // there the floor goes on to the end wall
    if (b.end > 0) s1 += kBoxEnd;
    if (b.end < 0) s0 -= kBoxEnd;
    if (t.layout == Layout::Single) return { { { -t.wall, s0, kShuttleTrack - kEdge, s1 }, 2 } };
    if (t.layout == Layout::Island) { const float h = spread(t.line, t.mid) - kEdge; return { { { -h, s0, h, s1 }, 3 } }; }
    const float out = spread(t.line, t.mid);
    if (t.layout == Layout::Deep) { const float m = middle(t.line, t.mid), h = out - kEdge; return { { { m - h, s0 - (t.end < 0 ? kBoxEnd : 0.0f), m + h, s1 + (t.end > 0 ? kBoxEnd : 0.0f) }, 3 } }; }
    if (t.layout == Layout::Express) return { { { -out + kEdge, s0, -kInner - kEdge, s1 }, 3 }, { { kInner + kEdge, s0, out - kEdge, s1 }, 3 } };
    return { { { -t.wall, s0, -out - kEdge, s1 }, 2 }, { { out + kEdge, s0, t.wall, s1 }, 1 } };
}

Hall hallOf(int i) {
    const Station& t = stationAt(i);
    Hall h;
    if (t.host >= 0 || (t.layout == Layout::Ghost && !t.corners)) return h;
    const float c = crossing(t), y = t.platformY();
    // How far out the hall goes, to the foot of its furthest stair on that side.
    auto reachOf = [&](int a, int b) {
        float m = 0.0f;
        for (int q : { a, b }) if (t.corners & (1 << q)) m = std::max(m, t.mouth[q] > 0 ? t.mouth[q] : 5.2f);
        return crossKerb(t) + m + kFlight + kLand;
    };
    h.half = hallHalf(t);
    const int rises = (int)std::ceil((kHallY - y) / 0.178f);
    auto flight = [&](float a0, float a1, float top, int dir, float run) {
        Flight f{ a0, a1, top, kHallY, y, run, 0.0f, dir, rises };
        const float whole = run * (float)(rises - 1);
        f.hole = std::min(whole, run * std::ceil(2.75f / ((kHallY - y) / (float)rises)));     // open until there is room for a head
        h.flights.push_back(f);
    };
    if (i == 6) { flight(-5.0f, -2.6f, boxOf(6).s0 - 0.2f - kTread * (float)(rises - 1), 1, kTread); return h; }
    h.any = true;
    if (t.shuttle) {
        h.s1 = c - (crossKerb(t) + 5.2f) - kFlight + 0.05f; h.s0 = boxOf(7).s1 - 3.6f;
        flight(-5.0f, -2.6f, boxOf(7).s1 + 0.2f + kTread * (float)(rises - 1), -1, kTread);
        h.gate1 = h.flights[0].top + 1.9f;
        return h;
    }
    const bool south = (t.corners & 3) != 0, north = (t.corners & 12) != 0;
    h.s0 = south ? c - reachOf(0, 1) - 0.1f : c - 9.2f;
    h.s1 = north ? c + reachOf(2, 3) + 0.1f : c + 9.2f;
    if (south) h.gate0 = c - 8.8f;
    if (north) h.gate1 = c + 8.8f;
    switch (t.layout) {
    case Layout::Island: flight(-0.8f, 0.8f, c - 1.0f, -1, kTread); flight(-0.8f, 0.8f, c + 1.0f, 1, kTread); break;
    case Layout::Deep: break;
    case Layout::Express:                                // into the middle of each island
        for (float e : { -1.0f, 1.0f }) { flight(e * 5.3f - 0.8f, e * 5.3f + 0.8f, c - 1.0f, -1, kTread); flight(e * 5.3f - 0.8f, e * 5.3f + 0.8f, c + 1.0f, 1, kTread); }
        break;
    case Layout::Vault: {
        const float run = 0.30f, top = boxOf(i).s1 + 1.5f + run * (float)(rises - 1);
        for (float e : { -1.0f, 1.0f }) flight(std::min(e * 5.3f, e * 8.3f), std::max(e * 5.3f, e * 8.3f), top, -1, run);
        break;
    }
    default: flight(t.wall - 1.6f, t.wall, c + 1.0f, 1, kTread); flight(-t.wall, -t.wall + 1.6f, c - 1.0f, -1, kTread);
    }
    return h;
}

const Look& lookOf(int i) {
    //  tile, frieze, accent, base, steel, floor, ceiling
    static const Look all[] = {
        { Vec3(.60f, .58f, .50f), Vec3(.035f, .08f, .24f), Vec3(.62f, .40f, .06f), Vec3(.09f, .09f, .10f), Vec3(.05f, .10f, .22f), Vec3(.30f, .29f, .27f), Vec3(.50f, .49f, .45f) },
        { Vec3(.62f, .61f, .57f), Vec3(.30f, .045f, .04f), Vec3(.10f, .30f, .20f), Vec3(.13f, .05f, .04f), Vec3(.27f, .035f, .03f), Vec3(.27f, .26f, .25f), Vec3(.52f, .51f, .48f) },
        { Vec3(.55f, .56f, .52f), Vec3(.05f, .25f, .22f), Vec3(.66f, .60f, .42f), Vec3(.05f, .10f, .09f), Vec3(.06f, .24f, .21f), Vec3(.33f, .31f, .28f), Vec3(.48f, .49f, .47f) },
        { Vec3(.30f, .285f, .24f), Vec3(.11f, .14f, .07f), Vec3(.36f, .27f, .10f), Vec3(.05f, .05f, .045f), Vec3(.14f, .09f, .06f), Vec3(.16f, .15f, .13f), Vec3(.18f, .17f, .15f) },
        { Vec3(.58f, .50f, .36f), Vec3(.06f, .22f, .09f), Vec3(.62f, .56f, .38f), Vec3(.16f, .13f, .09f), Vec3(.05f, .15f, .07f), Vec3(.36f, .32f, .26f), Vec3(.60f, .47f, .31f) },
        { Vec3(.60f, .57f, .58f), Vec3(.20f, .06f, .26f), Vec3(.58f, .50f, .20f), Vec3(.08f, .05f, .09f), Vec3(.17f, .06f, .21f), Vec3(.29f, .28f, .29f), Vec3(.50f, .48f, .49f) },
        { Vec3(.60f, .59f, .54f), Vec3(.28f, .15f, .04f), Vec3(.60f, .56f, .46f), Vec3(.08f, .07f, .06f), Vec3(.30f, .16f, .04f), Vec3(.29f, .28f, .27f), Vec3(.48f, .47f, .44f) },
        { Vec3(.56f, .60f, .60f), Vec3(.05f, .22f, .34f), Vec3(.66f, .34f, .08f), Vec3(.05f, .07f, .09f), Vec3(.05f, .19f, .28f), Vec3(.29f, .29f, .29f), Vec3(.47f, .49f, .50f) },
        // Eighth Avenue: brick red and coke at the works, green shades at the library, felt colours at the hatters.
        { Vec3(.50f, .47f, .42f), Vec3(.34f, .09f, .04f), Vec3(.14f, .13f, .13f), Vec3(.10f, .07f, .06f), Vec3(.20f, .07f, .04f), Vec3(.25f, .24f, .23f), Vec3(.40f, .39f, .37f) },
        { Vec3(.58f, .59f, .60f), Vec3(.04f, .11f, .36f), Vec3(.60f, .46f, .12f), Vec3(.06f, .07f, .11f), Vec3(.05f, .12f, .33f), Vec3(.30f, .30f, .31f), Vec3(.50f, .51f, .52f) },
        { Vec3(.60f, .56f, .45f), Vec3(.05f, .20f, .11f), Vec3(.46f, .30f, .11f), Vec3(.12f, .08f, .05f), Vec3(.16f, .10f, .05f), Vec3(.34f, .30f, .24f), Vec3(.54f, .51f, .43f) },
        { Vec3(.60f, .61f, .61f), Vec3(.42f, .05f, .10f), Vec3(.10f, .24f, .44f), Vec3(.10f, .10f, .12f), Vec3(.22f, .23f, .26f), Vec3(.32f, .32f, .33f), Vec3(.52f, .52f, .53f) },
        { Vec3(.57f, .54f, .55f), Vec3(.30f, .12f, .30f), Vec3(.62f, .44f, .10f), Vec3(.12f, .07f, .12f), Vec3(.24f, .10f, .24f), Vec3(.29f, .27f, .28f), Vec3(.48f, .46f, .47f) },
        { Vec3(.27f, .265f, .25f), Vec3(.25f, .245f, .23f), Vec3(.30f, .28f, .24f), Vec3(.16f, .155f, .15f), Vec3(.15f, .09f, .06f), Vec3(.20f, .195f, .18f), Vec3(.21f, .205f, .19f) },
        { Vec3(.56f, .60f, .50f), Vec3(.12f, .28f, .10f), Vec3(.58f, .34f, .14f), Vec3(.07f, .11f, .06f), Vec3(.09f, .20f, .08f), Vec3(.30f, .31f, .27f), Vec3(.50f, .52f, .46f) },
        { Vec3(.61f, .55f, .44f), Vec3(.40f, .22f, .06f), Vec3(.12f, .14f, .30f), Vec3(.15f, .09f, .05f), Vec3(.28f, .16f, .05f), Vec3(.33f, .29f, .24f), Vec3(.52f, .48f, .40f) },
        { Vec3(.55f, .58f, .61f), Vec3(.10f, .22f, .32f), Vec3(.64f, .62f, .56f), Vec3(.06f, .09f, .12f), Vec3(.08f, .17f, .25f), Vec3(.28f, .29f, .31f), Vec3(.48f, .50f, .52f) },
        // The crosstown: enamel and concrete; a rope walk's tar and hemp, a fairground's red and cream at its end.
        { Vec3(.46f, .47f, .48f), Vec3(.62f, .20f, .02f), Vec3(.60f, .58f, .52f), Vec3(.10f, .10f, .11f), Vec3(.40f, .13f, .02f), Vec3(.28f, .28f, .29f), Vec3(.40f, .41f, .42f) },
        { Vec3(.60f, .58f, .50f), Vec3(.05f, .25f, .22f), Vec3(.62f, .20f, .02f), Vec3(.06f, .11f, .10f), Vec3(.10f, .22f, .20f), Vec3(.34f, .31f, .27f), Vec3(.56f, .52f, .43f) },
        { Vec3(.52f, .57f, .60f), Vec3(.07f, .30f, .44f), Vec3(.60f, .62f, .60f), Vec3(.05f, .10f, .14f), Vec3(.08f, .22f, .32f), Vec3(.27f, .29f, .31f), Vec3(.44f, .48f, .51f) },
        { Vec3(.47f, .38f, .26f), Vec3(.13f, .09f, .06f), Vec3(.56f, .44f, .24f), Vec3(.10f, .07f, .05f), Vec3(.18f, .11f, .06f), Vec3(.27f, .23f, .18f), Vec3(.45f, .37f, .26f) },
        { Vec3(.58f, .60f, .54f), Vec3(.08f, .26f, .13f), Vec3(.60f, .32f, .30f), Vec3(.08f, .12f, .08f), Vec3(.09f, .22f, .12f), Vec3(.31f, .31f, .28f), Vec3(.52f, .54f, .48f) },
        { Vec3(.64f, .58f, .46f), Vec3(.50f, .06f, .05f), Vec3(.08f, .26f, .42f), Vec3(.16f, .05f, .05f), Vec3(.42f, .06f, .05f), Vec3(.34f, .30f, .25f), Vec3(.58f, .52f, .41f) },
        // To Queens: clay at the kilns, night blue and silver under the moon, hedge green, glass and steel for the fair, sky over the meadow.
        { Vec3(.50f, .53f, .56f), Vec3(.28f, .04f, .30f), Vec3(.58f, .60f, .60f), Vec3(.09f, .06f, .10f), Vec3(.24f, .06f, .26f), Vec3(.27f, .28f, .30f), Vec3(.42f, .44f, .46f) },
        { Vec3(.59f, .56f, .58f), Vec3(.20f, .06f, .26f), Vec3(.62f, .54f, .22f), Vec3(.09f, .06f, .10f), Vec3(.18f, .07f, .22f), Vec3(.30f, .28f, .30f), Vec3(.52f, .48f, .50f) },
        { Vec3(.52f, .33f, .22f), Vec3(.30f, .10f, .05f), Vec3(.62f, .50f, .32f), Vec3(.16f, .08f, .05f), Vec3(.24f, .10f, .06f), Vec3(.29f, .23f, .19f), Vec3(.48f, .33f, .24f) },
        { Vec3(.20f, .24f, .36f), Vec3(.55f, .57f, .60f), Vec3(.64f, .62f, .48f), Vec3(.05f, .06f, .12f), Vec3(.40f, .42f, .46f), Vec3(.22f, .23f, .28f), Vec3(.10f, .13f, .26f) },
        { Vec3(.58f, .58f, .48f), Vec3(.14f, .30f, .12f), Vec3(.62f, .30f, .34f), Vec3(.09f, .12f, .07f), Vec3(.12f, .24f, .11f), Vec3(.31f, .30f, .26f), Vec3(.53f, .53f, .44f) },
        { Vec3(.62f, .63f, .62f), Vec3(.60f, .30f, .03f), Vec3(.05f, .20f, .46f), Vec3(.12f, .13f, .14f), Vec3(.48f, .50f, .52f), Vec3(.36f, .36f, .36f), Vec3(.58f, .59f, .59f) },
        { Vec3(.54f, .61f, .64f), Vec3(.12f, .34f, .46f), Vec3(.62f, .60f, .32f), Vec3(.07f, .12f, .14f), Vec3(.13f, .28f, .36f), Vec3(.29f, .32f, .32f), Vec3(.50f, .57f, .60f) } };
    return all[i];
}

Vec3 vaultAt(int i, float t, float s) {
    const Station& q = stationAt(i);
    const float g = PI * t;
    return wayOf(q.line).p(-q.wall * std::cos(g), q.platformY() + 2.1f + 5.2f * std::pow(std::max(std::sin(g), 0.0f), 0.85f), s);
}

}} // namespace pm::nysub
