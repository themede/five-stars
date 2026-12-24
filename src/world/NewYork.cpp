#include "NewYork.h"
#include "Roads.h"
#include "Water.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace pm {
using namespace ny;
namespace {

float rnd(uint32_t& s) {
    s ^= s << 13; s ^= s >> 17; s ^= s << 5;
    return (float)(s >> 8) * (1.0f / 16777216.0f);
}
float pick(uint32_t& s, float a, float b) { return a + (b - a) * rnd(s); }
int   dice(uint32_t& s, int n) { return std::min((int)(rnd(s) * (float)n), n - 1); }

const Vec3 kNorth(0, 0, 1), kSouth(0, 0, -1), kEast(1, 0, 0), kWest(-1, 0, 0);

// A climb of `rise` over `len` that starts and ends level: straight in the
// middle, rounded off over `soft` metres at each end.
float climb(float s, float len, float rise, float soft) {
    s = clampf(s, 0.0f, len);
    const float g = rise / (len - soft);
    if (s < soft) return 0.5f * g * s * s / soft;
    if (s > len - soft) return rise - 0.5f * g * sq(len - s) / soft;
    return g * (s - 0.5f * soft);
}

float driveY(float z) {
    return std::min(climb(z + 942.0f, 190.0f, kDeckY, 40.0f), climb(942.0f - z, 190.0f, kDeckY, 40.0f));
}
float crossY(float x) {
    float y = climb(x + 578.0f, 190.0f, kDeckY, 40.0f);
    y += climb(x - 300.0f, 390.0f, 8.0f, 80.0f);
    y += climb(x - 770.0f, 300.0f, 4.0f, 150.0f);
    return y - climb(x - 1070.0f, 310.0f, 19.0f - kIslandY, 120.0f);
}

const float kLane2 = kMedian * 0.5f + 2.5f * kHighwayLane;    // the third lane

float roadHalf(int k) { return wideStreet(k) ? 7.0f : 4.6f; }

} // namespace

// =============================== the plan ====================================
namespace ny {
bool wideStreet(int k) {
    return k == 0 || k == 3 || k == 7 || k == 10 || k == 14 || k == 16 || k == 18 || k == 21 || k == 24;
}
float streetHalf(int k) { return wideStreet(k) ? 11.0f : 8.5f; }
const char* avenueName(int i) {
    static const char* const n[kAvenues] = { "Tenth Avenue", "Eighth Avenue", "Fifth Avenue",
                                             "Madison Avenue", "Third Avenue", "First Avenue" };
    return n[i];
}
void streetName(int k, char* out, int n) {
    const int num = k + 10;
    const char* suffix = "th";
    if (num / 10 != 1) suffix = num % 10 == 1 ? "st" : num % 10 == 2 ? "nd" : num % 10 == 3 ? "rd" : "th";
    std::snprintf(out, (size_t)n, "%d%s Street", num, suffix);
}
}

void NewYork::setShore(Shore& s) {
    s.normal = kEast;
    s.distance = kShoreX;
    s.wobbleAmp = 0.0f;            // a bulkhead, not a beach
    s.slopeLen = 1.0f;
    s.maxDepth = 11.0f;
}

void NewYork::layRoads(RoadNet& net) {
    const float cross = kCrossZ;
    int nameAve[kAvenues], nameSt[kStreets];
    for (int i = 0; i < kAvenues; ++i) nameAve[i] = net.addName(avenueName(i));
    for (int k = 0; k < kStreets; ++k) { char b[32]; streetName(k, b, 32); nameSt[k] = net.addName(b); }
    const int nameDrive = net.addName("River Drive"), nameCross = net.addName("Crosstown Expressway");
    const int nameBridge = net.addName("Kings Bridge"), nameRamp = net.addName("Ramp");
    const int nameLoop = net.addName("Rock Island Loop");

    auto street = [&](int a, int b, bool wide, int name, RoadClass cls) {
        const int id = wide ? net.addLink(a, b, 2, 2, cls == RoadClass::Avenue ? 3.6f : 3.5f, 13.5f)
                            : net.addLink(a, b, 1, 1, 4.6f, 10.0f);
        net.setName(id, name);
        net.setClass(id, cls);
        return id;
    };

    // ---- the grid -----------------------------------------------------------
    int at[kAvenues][kStreets];
    int westEnd = -1, footN[kAvenues], footS[kAvenues];    // ramp feet on an avenue
    for (int i = 0; i < kAvenues; ++i) {
        footN[i] = footS[i] = -1;
        int prev = -1;
        for (int k = 0; k < kStreets; ++k) {
            at[i][k] = -1;
            auto join = [&](int n) {
                if (prev >= 0) street(prev, n, true, nameAve[i], RoadClass::Avenue);
                prev = n;
            };
            if (k == kCross) {
                if (i == 0) join(westEnd = net.addNode(Vec3(kAvenueX[0], 0, cross)));
                if (i == 1 || i == 4) {
                    join(footS[i] = net.addNode(Vec3(kAvenueX[i], 0, cross - kRampOut)));
                    join(footN[i] = net.addNode(Vec3(kAvenueX[i], 0, cross + kRampOut)));
                }
                continue;
            }
            join(at[i][k] = net.addNode(Vec3(kAvenueX[i], 0, streetZ(k))));
        }
    }
    for (int k = 0; k < kStreets; ++k)
        for (int i = 0; i + 1 < kAvenues; ++i) {
            if (k == kCross) continue;
            if (i == 1 && k >= 18 && k <= 20) continue;       // the park
            street(at[i][k], at[i + 1][k], wideStreet(k), nameSt[k], RoadClass::Street);
        }

    // ---- out to the river ---------------------------------------------------
    const int kFeet[3] = { 3, 10, 18 };
    int driveW[3], driveE[3];
    for (int j = 0; j < 3; ++j) {
        const float z = streetZ(kFeet[j]);
        driveW[j] = net.addNode(Vec3(kDriveX - kRampOut, 0, z));
        driveE[j] = net.addNode(Vec3(kDriveX + kRampOut, 0, z));
        street(at[kAvenues - 1][kFeet[j]], driveW[j], true, nameSt[kFeet[j]], RoadClass::Street);
        // Where only one ramp uses the far foot, the piece to it runs its way.
        const int id = j == 1 ? net.addLink(driveW[j], driveE[j], 2, 2, 3.5f, 13.5f)
                              : net.addLink(driveW[j], driveE[j], j == 0 ? 2 : 0, j == 0 ? 0 : 2, 3.5f, 11.0f);
        net.setName(id, nameSt[kFeet[j]]);
    }
    const int south = net.addNode(Vec3(kDriveX, 0, streetZ(0)));
    const int north = net.addNode(Vec3(kDriveX, 0, streetZ(24)));
    street(at[kAvenues - 1][0], south, true, nameSt[0], RoadClass::Street);
    street(at[kAvenues - 1][24], north, true, nameSt[24], RoadClass::Street);

    // ---- the highways -------------------------------------------------------
    auto line = [&](bool ns, float from, float to) {
        std::vector<Vec3> p;
        const int n = std::max(2, (int)std::ceil((to - from) / 5.0f));
        for (int i = 0; i <= n; ++i) {
            const float s = lerpf(from, to, (float)i / (float)n);
            p.push_back(ns ? Vec3(kDriveX, driveY(s), s) : Vec3(s, crossY(s), cross));
        }
        return p;
    };
    auto highway = [&](int a, int b, bool ns, float from, float to, int lanes, int name) {
        const int id = net.addShapedLink(a, b, line(ns, from, to), RoadClass::Highway,
                                         lanes, lanes, kHighwayLane, 23.0f, kMedian);
        net.setName(id, name);
    };
    // Between the highway's node and a foot, `along` metres on. `side` is which
    // side of the highway, `on` whether it climbs.
    auto ramp = [&](int foot, int join, bool on) {
        const Vec3 f = net.node(foot).pos, h = net.node(join).pos;
        const bool ns = std::fabs(h.z - f.z) > std::fabs(h.x - f.x);
        const Vec3 run = ns ? Vec3(0, 0, f.z > h.z ? 1.0f : -1.0f) : Vec3(f.x > h.x ? 1.0f : -1.0f, 0, 0);
        const Vec3 out = ns ? Vec3(f.x > h.x ? 1.0f : -1.0f, 0, 0) : Vec3(0, 0, f.z > h.z ? 1.0f : -1.0f);
        std::vector<Vec3> p;
        for (int i = 0; i <= 38; ++i) {
            const float d = kRampRun * (float)i / 38.0f;
            Vec3 q = h + run * d + out * lerpf(kLane2, kRampOut, smoothstep01((d - 12.0f) / 85.0f));
            q.y = h.y - climb(d - 46.0f, 132.0f, h.y, 26.0f);
            p.push_back(q);
        }
        if (on) std::reverse(p.begin(), p.end());
        const int id = on ? net.addShapedLink(foot, join, p, RoadClass::Ramp, 1, 0, 3.6f, 15.0f)
                          : net.addShapedLink(join, foot, p, RoadClass::Ramp, 1, 0, 3.6f, 14.0f);
        net.setName(id, nameRamp);
    };

    // River Drive. Its ends are ramps of their own, so the first and last
    // interchanges only face the middle.
    const float zj[4] = { streetZ(3) + kRampRun, streetZ(10) - kRampRun, streetZ(10) + kRampRun,
                          streetZ(18) - kRampRun };
    int nj[4];
    for (int j = 0; j < 4; ++j) nj[j] = net.addNodeAt(Vec3(kDriveX, driveY(zj[j]), zj[j]));
    highway(south, nj[0], true, streetZ(0), zj[0], 2, nameDrive);
    highway(nj[0], nj[1], true, zj[0], zj[1], 3, nameDrive);
    highway(nj[1], nj[2], true, zj[1], zj[2], 2, nameDrive);
    highway(nj[2], nj[3], true, zj[2], zj[3], 3, nameDrive);
    highway(nj[3], north, true, zj[3], streetZ(24), 2, nameDrive);
    ramp(driveE[0], nj[0], true);  ramp(driveW[0], nj[0], false);
    ramp(driveE[1], nj[1], false); ramp(driveW[1], nj[1], true);
    ramp(driveE[1], nj[2], true);  ramp(driveW[1], nj[2], false);
    ramp(driveE[2], nj[3], false); ramp(driveW[2], nj[3], true);

    // The crosstown, and the bridge it becomes.
    const float xj[3] = { kAvenueX[1] + kRampRun, kAvenueX[4] - kRampRun, 1400.0f };
    int cj[3];
    for (int j = 0; j < 3; ++j) cj[j] = net.addNodeAt(Vec3(xj[j], crossY(xj[j]), cross));
    const int shore = net.addNodeAt(Vec3(740.0f, crossY(740.0f), cross));
    highway(westEnd, cj[0], false, kAvenueX[0], xj[0], 2, nameCross);
    highway(cj[0], cj[1], false, xj[0], xj[1], 3, nameCross);
    highway(cj[1], shore, false, xj[1], 740.0f, 2, nameCross);
    highway(shore, cj[2], false, 740.0f, xj[2], 2, nameBridge);
    ramp(footS[1], cj[0], true);  ramp(footN[1], cj[0], false);
    ramp(footS[4], cj[1], false); ramp(footN[4], cj[1], true);

    // Round the rock and back. Two halves, so that it is a road between two
    // junctions like every other.
    const int apex = net.addNodeAt(Vec3(kIslandX + 40.0f, kIslandY, cross));
    std::vector<Vec3> half;
    const float off = kMedian * 0.5f + kHighwayLane;
    const Vec3 b0(xj[2], kIslandY, cross - off), b3(kIslandX, kIslandY, cross - 40.0f);
    for (int i = 0; i < 24; ++i) {
        const float t = (float)i / 24.0f, u = 1.0f - t;
        const Vec3 b1 = b0 + Vec3(38, 0, 0), b2 = b3 - Vec3(38, 0, 0);
        half.push_back(b0 * (u * u * u) + b1 * (3 * u * u * t) + b2 * (3 * u * t * t) + b3 * (t * t * t));
    }
    for (int i = 0; i <= 20; ++i) {
        const float a = HALF_PI * (float)i / 20.0f;
        half.push_back(Vec3(kIslandX + 40.0f * std::sin(a), kIslandY, cross - 40.0f * std::cos(a)));
    }
    std::vector<Vec3> back(half.rbegin(), half.rend());
    for (Vec3& p : back) p.z = 2.0f * cross - p.z;
    net.setName(net.addShapedLink(cj[2], apex, half, RoadClass::Ramp, 2, 0, kHighwayLane, 11.0f), nameLoop);
    net.setName(net.addShapedLink(apex, cj[2], back, RoadClass::Ramp, 2, 0, kHighwayLane, 11.0f), nameLoop);

    net.finish(0x4E5943u);
}

const char* NewYork::placeName(const Vec3& p) {
    if (std::fabs(p.x - kDriveX) < 13.0f && p.y > 3.0f && p.y < 12.0f) return "River Drive";
    if (std::fabs(p.z - kCrossZ) < 13.0f && p.y > 3.0f)
        return p.x > kShoreX && p.x < 1400.0f ? "Kings Bridge" : p.x >= 1400.0f ? "Rock Island" : "Crosstown Expressway";
    if (p.x > kShoreX) return p.x > 1390.0f ? "Rock Island" : "East River";
    if (p.x > kParkX0 && p.x < kParkX1 && p.z > kParkZ0 && p.z < kParkZ1) return "Hamilton Green";
    for (int i = 0; i < kAvenues; ++i)
        if (std::fabs(p.x - kAvenueX[i]) < kAvenueHalf) return avenueName(i);
    if (p.x > 733.0f) return "Riverfront Walk";
    static char name[2][32];
    static int flip = 0;
    for (int k = 0; k < kStreets; ++k)
        if (k != kCross && std::fabs(p.z - streetZ(k)) < streetHalf(k)) {
            char s[24];
            streetName(k, s, 24);
            flip ^= 1;
            std::snprintf(name[flip], 32, "%s %s", p.x < kAvenueX[2] ? "West" : "East", s);
            return name[flip];
        }
    if (p.z < -640.0f) return p.x < 0 ? "West Village" : "Alphabet Yards";
    if (p.z > 720.0f) return "Uptown";
    return p.x > 430.0f ? "East Side" : p.x < -330.0f ? "West Side" : "Midtown";
}

Vec3 NewYork::spawn()        { return Vec3(-69.5f, 0, -148.0f); }
float NewYork::spawnYaw()    { return 0.0f; }
CityPad NewYork::carPad()    { return { Vec3(-54.6f, 0, -128.0f), 0.0f }; }

float NyBlock::away(const Vec3& p) const {
    const float dx = std::max(std::max(px0 - p.x, p.x - px1), 0.0f);
    const float dz = std::max(std::max(pz0 - p.z, p.z - pz1), 0.0f);
    return std::sqrt(dx * dx + dz * dz);
}

// ============================== the buildings ================================
namespace {
const Vec3 kBrickTint[] = {
    // Over a photograph of red brick, which is most of the colour already: the green
    // and blue in these take it to brown, buff and the greys of painted fronts.
    { .36f, .26f, .24f }, { .34f, .34f, .32f }, { .27f, .22f, .22f }, { .48f, .58f, .56f },
    { .26f, .29f, .32f }, { .50f, .66f, .66f }, { .22f, .20f, .22f }, { .38f, .46f, .42f } };
const Vec3 kBrownTint[] = { { .33f, .21f, .16f }, { .38f, .25f, .19f }, { .29f, .19f, .15f }, { .44f, .33f, .26f } };
const Vec3 kStoneTint[] = { { .60f, .56f, .49f }, { .52f, .50f, .46f }, { .66f, .61f, .52f }, { .45f, .45f, .45f } };
const Vec3 kGlassTint[] = { { .20f, .25f, .30f }, { .30f, .33f, .35f }, { .16f, .19f, .22f }, { .27f, .30f, .28f } };
const Vec3 kRoof(.13f, .13f, .135f);

NyBox makeBox(const Vec3& c, const Vec3& h, const Vec3& tint, NySkin skin, bool solid = true, bool roof = false) {
    NyBox b;
    b.center = c; b.half = h; b.tint = tint; b.skin = skin; b.solid = solid; b.roof = roof;
    return b;
}
}

bool NewYork::underDeck(float x0, float z0, float x1, float z1, float top) const {
    const float m = 3.0f;
    for (float x = x0 - m; ; x = std::min(x + 5.0f, x1 + m)) {
        for (float z = z0 - m; ; z = std::min(z + 5.0f, z1 + m)) {
            if (m_decks.ceiling(x, z, -5.0f) < top) return true;
            if (z >= z1 + m) break;
        }
        if (x >= x1 + m) break;
    }
    return false;
}

void NewYork::house(NyBlock& b, const Lot& lot, NyZone zone, uint32_t& rng) {
    const bool ew = lot.out.x != 0.0f;
    const float wide = ew ? lot.z1 - lot.z0 : lot.x1 - lot.x0;
    const float deep = ew ? lot.x1 - lot.x0 : lot.z1 - lot.z0;
    if (wide < 5.0f || deep < 6.0f) return;
    const int variant = dice(rng, 60);
    // `inset` steps the front back from the building line, `cut` the sides and rear.
    auto body = [&](float inset, float cut, float bottom, float top, const Vec3& tint, NySkin skin,
                    CityFacade::Kind kind, bool detail, unsigned faces, bool upper) {
        float x0 = lot.x0 + cut, x1 = lot.x1 - cut, z0 = lot.z0 + cut, z1 = lot.z1 - cut;
        if (lot.out.x > 0) x1 = lot.x1 - inset;
        if (lot.out.x < 0) x0 = lot.x0 + inset;
        if (lot.out.z > 0) z1 = lot.z1 - inset;
        if (lot.out.z < 0) z0 = lot.z0 + inset;
        const Vec3 c(0.5f * (x0 + x1), 0.5f * (bottom + top), 0.5f * (z0 + z1));
        const Vec3 h(0.5f * (x1 - x0), 0.5f * (top - bottom), 0.5f * (z1 - z0));
        b.boxes.push_back(makeBox(c, h, tint, skin, true, true));
        CityFacade f{ c, h, lot.out, variant, detail, kind };
        f.faces = (unsigned char)faces;
        f.upper = upper;
        b.facades.push_back(f);
        b.top = std::max(b.top, top);
        return b.boxes.size() - 1;
    };
    // Every few houses along an avenue the ground floor is a real shop, made
    // elsewhere: the house then starts at its ceiling.
    auto front = [&](float inset, float top, const Vec3& tint, NySkin skin, CityFacade::Kind kind, unsigned faces) {
        const float cz = 0.5f * (lot.z0 + lot.z1);
        const bool shop = ew && !lot.corner && wide > 7.4f && wide < 24.0f && deep > 14.0f && std::fabs(cz) < 760.0f &&
                          zone != NyZone::Strip && zone != NyZone::Tower && m_shopTurn++ % 5 == 2;
        const float high = 4.4f;
        const size_t i = body(inset, 0.0f, shop ? high : 0.0f, top, tint, skin, kind, true, faces, shop);
        if (shop) {
            const NyBox& B = b.boxes[i];
            m_shops.push_back({ { B.center.x - B.half.x, B.center.z - B.half.z, B.center.x + B.half.x, B.center.z + B.half.z }, lot.out, high });
        }
        return i;
    };
    // A parapet round the roof and what stands on it.
    auto roof = [&](size_t bodyIndex, const Vec3& tint, bool tank) {
        const NyBox B = b.boxes[bodyIndex];
        const float y = B.center.y + B.half.y;
        const Vec3 h = B.half;
        for (int s : { -1, 1 }) {
            b.boxes.push_back(makeBox(B.center + Vec3(s * (h.x - 0.12f), h.y + 0.40f, 0), Vec3(0.14f, 0.42f, h.z), tint, B.skin, false));
            b.boxes.push_back(makeBox(B.center + Vec3(0, h.y + 0.40f, s * (h.z - 0.12f)), Vec3(h.x, 0.42f, 0.14f), tint, B.skin, false));
        }
        if (std::min(h.x, h.z) < 2.9f) return;
        const Vec3 at = B.center + Vec3(pick(rng, -.4f, .4f) * h.x, h.y, pick(rng, -.4f, .4f) * h.z);
        b.boxes.push_back(makeBox(at + Vec3(0, 1.3f, 0), Vec3(1.3f, 1.3f, 1.7f), tint * 0.8f, NySkin::Plaster, true, true));
        if (tank) waterTower(b, Vec3(B.center.x - 0.45f * h.x, y, B.center.z + 0.35f * h.z));
    };

    if (zone == NyZone::Brownstone) {
        const float h = 11.0f + 1.1f * (float)dice(rng, 4);
        const Vec3 tint = rnd(rng) < 0.6f ? kBrownTint[dice(rng, 4)] : kBrickTint[dice(rng, 8)];
        const NySkin skin = tint.x < 0.40f ? NySkin::Plaster : NySkin::Brick;
        const size_t i = body(2.1f, 0.0f, 0, h, tint, skin, CityFacade::Brownstone, true, lot.corner ? 15u : 3u, false);
        const NyBox B = b.boxes[i];
        // The cornice, and the stoop CityRender draws, as something to climb.
        const float f = ew ? B.half.x : B.half.z;
        const Vec3 side = ew ? Vec3(0, 0, 1) : Vec3(1, 0, 0), aside(std::fabs(lot.out.x), 0, std::fabs(lot.out.z));
        b.boxes.push_back(makeBox(B.center + lot.out * (f + 0.22f) + Vec3(0, B.half.y - 0.22f, 0),
                                  side * (wide * 0.5f) + aside * 0.24f + Vec3(0, 0.26f, 0), tint * 0.62f, NySkin::Plaster, false));
        NyBox stoop = makeBox(Vec3(B.center.x, 0.38f, B.center.z) + lot.out * (f + 1.0f),
                              side * 1.15f + aside * 1.0f + Vec3(0, 0.38f, 0), tint, NySkin::Stone);
        stoop.drawn = false;
        b.boxes.push_back(stoop);
        roof(i, tint * 0.8f, false);
        return;
    }
    if (zone == NyZone::Tenement || zone == NyZone::Strip) {
        const float h = zone == NyZone::Strip ? 8.6f + 2.7f * (float)dice(rng, 2) : 14.2f + 2.75f * (float)dice(rng, 3);
        const Vec3 tint = kBrickTint[dice(rng, 8)];
        const size_t i = front(0.9f, h, tint, NySkin::Brick, CityFacade::Brownstone, lot.corner ? 15u : 3u);
        const NyBox B = b.boxes[i];
        const float f = ew ? B.half.x : B.half.z;
        const Vec3 side = ew ? Vec3(0, 0, 1) : Vec3(1, 0, 0), aside(std::fabs(lot.out.x), 0, std::fabs(lot.out.z));
        b.boxes.push_back(makeBox(B.center + lot.out * (f + 0.18f) + Vec3(0, B.half.y - 0.35f, 0),
                                  side * (wide * 0.5f) + aside * 0.30f + Vec3(0, 0.38f, 0), Vec3(.17f, .20f, .19f), NySkin::Metal, false));
        roof(i, tint * 0.85f, rnd(rng) < 0.3f && wide > 8.0f);
        return;
    }
    if (zone == NyZone::Warehouse) {
        const float h = 9.0f + 3.6f * (float)dice(rng, 5);
        const Vec3 tint = kBrickTint[dice(rng, 8)] * 0.9f;
        roof(body(0.0f, 0.0f, 0, h, tint, NySkin::Brick, CityFacade::Campus, false, 15u, false), tint, rnd(rng) < 0.6f);
        return;
    }
    if (zone == NyZone::Midrise || wide < 17.0f) {
        const float h = 24.0f + 3.4f * (float)dice(rng, zone == NyZone::Tower ? 11 : 8);
        const bool stone = rnd(rng) < 0.35f;
        const Vec3 tint = stone ? kStoneTint[dice(rng, 4)] : kBrickTint[dice(rng, 8)];
        const size_t i = front(0.0f, h, tint, stone ? NySkin::Stone : NySkin::Brick, CityFacade::Tower, 15u);
        if (h > 40.0f && wide > 14.0f)
            roof(body(3.0f, 2.6f, h, h + 3.4f * (float)(2 + dice(rng, 3)), tint, stone ? NySkin::Stone : NySkin::Brick,
                      CityFacade::Tower, false, 15u, true), tint, true);
        else roof(i, tint, rnd(rng) < 0.65f);
        return;
    }
    // A tower: a base that holds the street line, a shaft behind it, a crown.
    const bool glass = rnd(rng) < 0.45f;
    const Vec3 tint = glass ? kGlassTint[dice(rng, 4)] : (rnd(rng) < 0.6f ? kStoneTint[dice(rng, 4)] : kBrickTint[3 + dice(rng, 3)]);
    const NySkin skin = glass ? NySkin::Metal : NySkin::Stone;
    const float centre = 1.0f - saturate(length(Vec3(b.centre().x - 70.0f, 0, b.centre().z + 60.0f)) / 520.0f);
    const float base = 17.7f + 3.4f * (float)dice(rng, 4);
    const float shaft = base + 34.0f + 3.4f * (float)dice(rng, 10) + 3.4f * std::floor(centre * 22.0f * rnd(rng));
    const float cut = std::min(4.0f, 0.12f * std::min(wide, deep));
    body(0.0f, 0.0f, 0, base, tint, skin, CityFacade::Tower, true, 15u, false);
    const size_t s = body(cut, cut, base, shaft, tint, skin, CityFacade::Tower, false, 15u, true);
    if (glass || rnd(rng) < 0.35f) { roof(s, tint * 0.8f, false); return; }
    const float top = shaft + 3.4f * (float)(3 + dice(rng, 5));
    roof(body(cut * 2.2f, cut * 2.2f, shaft, top, tint, skin, CityFacade::Tower, false, 15u, true), tint * 0.85f, true);
}

// A water tower: legs, staves and a cone of boards. The far view needs it as much
// as the near one, so it is boxes like the rest of the building.
void NewYork::waterTower(NyBlock& b, const Vec3& at) {
    for (int sx : { -1, 1 }) for (int sz : { -1, 1 })
        b.boxes.push_back(makeBox(at + Vec3(sx * 1.1f, 1.7f, sz * 1.1f), Vec3(0.09f, 1.7f, 0.09f), Vec3(.10f, .11f, .12f), NySkin::Metal, false));
    b.boxes.push_back(makeBox(at + Vec3(0, 3.45f, 0), Vec3(1.45f, 0.09f, 1.45f), Vec3(.10f, .11f, .12f), NySkin::Metal, false));
    NyBox tank = makeBox(at + Vec3(0, 5.2f, 0), Vec3(1.6f, 1.7f, 1.6f), Vec3(.30f, .20f, .13f), NySkin::Wood);
    tank.round = true;
    b.boxes.push_back(tank);
    b.top = std::max(b.top, at.y + 8.0f);
}

void NewYork::fillBlock(NyBlock& b, uint32_t seed) {
    uint32_t rng = seed;
    const float W = b.x1 - b.x0, D = b.z1 - b.z0;
    const NyZone zone = b.zone;
    auto put = [&](float x0, float z0, float x1, float z1, const Vec3& out, bool corner, NyZone z) {
        if (underDeck(x0, z0, x1, z1, 14.0f)) return;
        house(b, Lot{ x0, z0, x1, z1, out, corner }, z, rng);
    };
    // Down one side, in lots of about `want` metres.
    auto rowX = [&](float x0, float x1, float z0, float z1, const Vec3& out, float lo, float hi, NyZone z) {
        for (float x = x0; x1 - x > 4.0f; ) {
            float w = pick(rng, lo, hi);
            if (x1 - x - w < lo * 0.8f) w = x1 - x;
            put(x, z0, x + w, z1, out, false, z);
            x += w;
        }
    };
    auto rowZ = [&](float z0, float z1, float x0, float x1, const Vec3& out, float lo, float hi, NyZone z) {
        for (float s = z0; z1 - s > 4.0f; ) {
            float w = pick(rng, lo, hi);
            if (z1 - s - w < lo * 0.8f) w = z1 - s;
            put(x0, s, x1, s + w, out, s == z0 || s + w >= z1 - 0.01f, z);
            s += w;
        }
    };
    if (W < 45.0f) {                         // a single row along an avenue
        const Vec3 out = b.x0 < kAvenueX[0] || b.x0 > kAvenueX[5] ? (b.x0 < 0 ? kEast : kWest) : kEast;
        rowZ(b.z0, b.z1, b.x0, b.x1, out, zone == NyZone::Warehouse ? 18.0f : 9.0f,
             zone == NyZone::Warehouse ? 34.0f : 15.0f, zone);
        return;
    }
    if (D < 45.0f) {                         // ... and along the end streets
        rowX(b.x0, b.x1, b.z0, b.z1, b.z0 < 0 ? kNorth : kSouth, 12.0f, 24.0f, NyZone::Midrise);
        return;
    }
    if (zone == NyZone::Tower) {
        // Whole ends of the block on the avenues, wide lots between them.
        const float end = 44.0f;
        put(b.x0, b.z0, b.x0 + end, b.z1, kWest, true, NyZone::Tower);
        put(b.x1 - end, b.z0, b.x1, b.z1, kEast, true, NyZone::Tower);
        const float mid = 0.5f * (b.z0 + b.z1);
        rowX(b.x0 + end + 0.6f, b.x1 - end - 0.6f, b.z0, mid - 1.5f, kSouth, 14.0f, 38.0f, NyZone::Tower);
        rowX(b.x0 + end + 0.6f, b.x1 - end - 0.6f, mid + 1.5f, b.z1, kNorth, 14.0f, 38.0f, NyZone::Tower);
        return;
    }
    const float end = 24.0f, row = std::min(0.40f * D, 25.0f);
    const NyZone ends = zone == NyZone::Brownstone ? NyZone::Tenement : zone == NyZone::Tenement ? NyZone::Tenement : zone;
    const float lo = zone == NyZone::Midrise ? 15.0f : 6.6f, hi = zone == NyZone::Midrise ? 27.0f : zone == NyZone::Tenement ? 9.6f : 7.6f;
    rowZ(b.z0, b.z1, b.x0, b.x0 + end, kWest, zone == NyZone::Midrise ? 18.0f : 8.0f, zone == NyZone::Midrise ? 32.0f : 13.0f, ends);
    rowZ(b.z0, b.z1, b.x1 - end, b.x1, kEast, zone == NyZone::Midrise ? 18.0f : 8.0f, zone == NyZone::Midrise ? 32.0f : 13.0f, ends);
    rowX(b.x0 + end, b.x1 - end, b.z0, b.z0 + row, kSouth, lo, hi, zone);
    rowX(b.x0 + end, b.x1 - end, b.z1 - row, b.z1, kNorth, lo, hi, zone);
}

// The strip the crosstown runs through: a row of low houses with their backs to
// it on each side, and what the city does with the ground under a highway.
void NewYork::buildStrip(NyBlock& b, uint32_t& rng) {
    auto row = [&](float z0, float z1, const Vec3& out) {
        for (float x = b.x0; b.x1 - x > 5.0f; ) {
            float w = pick(rng, 7.0f, 13.0f);
            if (b.x1 - x - w < 6.0f) w = b.x1 - x;
            if (rnd(rng) > 0.10f && !underDeck(x, z0, x + w, z1, 14.0f))
                house(b, Lot{ x, z0, x + w, z1, out, false }, NyZone::Strip, rng);
            x += w;
        }
    };
    row(b.z0, b.z0 + 24.0f, kSouth);
    row(b.z1 - 24.0f, b.z1, kNorth);
    b.boxes.push_back(makeBox(Vec3(b.centre().x, 0.008f, kCrossZ), Vec3(0.5f * (b.x1 - b.x0), 0.004f, 0.5f * (b.z1 - b.z0) - 25.0f),
                              Vec3(1, 1, 1), NySkin::Asphalt, false));
    // Stacks of pallets and steel boxes along the back walls.
    for (float x = b.x0 + 14.0f; x < b.x1 - 14.0f; x += pick(rng, 11.0f, 26.0f))
        for (int s : { -1, 1 }) {
            if (rnd(rng) < 0.45f) continue;
            const float z = kCrossZ + (float)s * (0.5f * (b.z1 - b.z0) - 27.5f);
            if (rnd(rng) < 0.5f) {
                // A shipping container: ribs down the sides, a frame, doors at one end.
                static const Vec3 kPaints[6] = { Vec3(.34f, .10f, .06f), Vec3(.07f, .14f, .24f), Vec3(.08f, .20f, .14f),
                                                 Vec3(.42f, .22f, .05f), Vec3(.30f, .30f, .28f), Vec3(.22f, .07f, .07f) };
                const Vec3 paint = kPaints[dice(rng, 6)];
                auto bit = [&](const Vec3& at, const Vec3& half, const Vec3& tint) {
                    b.boxes.push_back(makeBox(Vec3(x, 0, z) + at, half, tint, NySkin::Metal, false, false));
                };
                b.boxes.push_back(makeBox(Vec3(x, 1.32f, z), Vec3(3.0f, 1.20f, 1.16f), paint, NySkin::Metal, true, false));
                for (int t : { -1, 1 }) {
                    for (int i = 0; i < 12; ++i) bit(Vec3(-2.68f + 0.487f * (float)i, 1.32f, 1.175f * (float)t), Vec3(0.12f, 1.12f, 0.02f), paint * 1.12f);
                    for (float y : { 0.14f, 2.52f }) bit(Vec3(0, y, 1.17f * (float)t), Vec3(3.05f, 0.08f, 0.05f), paint * 0.8f);
                    for (int e : { -1, 1 }) bit(Vec3(2.98f * (float)e, 1.33f, 1.15f * (float)t), Vec3(0.08f, 1.27f, 0.08f), paint * 0.8f);
                    for (float d : { 0.30f, 0.80f }) bit(Vec3(3.03f, 1.32f, d * (float)t), Vec3(0.025f, 1.12f, 0.025f), Vec3(.42f, .42f, .40f));
                }
            } else
                b.boxes.push_back(makeBox(Vec3(x, 0.55f, z), Vec3(0.6f, 0.55f, 0.6f), Vec3(.50f, .38f, .24f), NySkin::Wood));
        }
}

void NewYork::buildPark(NyBlock& b, uint32_t& rng) {
    const Vec3 c = b.centre();
    const float hx = 0.5f * (b.x1 - b.x0), hz = 0.5f * (b.z1 - b.z0);
    b.boxes.push_back(makeBox(Vec3(c.x, 0.012f, c.z), Vec3(hx, 0.004f, hz), Vec3(1, 1, 1), NySkin::Grass, false));
    auto path = [&](float x0, float z0, float x1, float z1) {
        b.boxes.push_back(makeBox(Vec3(0.5f * (x0 + x1), 0.020f, 0.5f * (z0 + z1)),
                                  Vec3(0.5f * (x1 - x0), 0.003f, 0.5f * (z1 - z0)), Vec3(.8f, .78f, .72f), NySkin::Pavement, false));
    };
    path(b.x0, c.z - 3, b.x1, c.z + 3);
    path(c.x - 3, b.z0, c.x + 3, b.z1);
    path(b.x0 + 16, b.z0 + 16, b.x1 - 16, b.z0 + 20);
    path(b.x0 + 16, b.z1 - 20, b.x1 - 16, b.z1 - 16);
    path(b.x0 + 16, b.z0 + 16, b.x0 + 20, b.z1 - 16);
    path(b.x1 - 20, b.z0 + 16, b.x1 - 16, b.z1 - 16);
    path(c.x - 22, c.z - 22, c.x + 22, c.z + 22);
    // The fountain: a basin, a bowl.
    for (int s : { -1, 1 }) {
        b.boxes.push_back(makeBox(Vec3(c.x + s * 6.0f, 0.30f, c.z), Vec3(0.35f, 0.30f, 6.35f), kStoneTint[1], NySkin::Stone));
        b.boxes.push_back(makeBox(Vec3(c.x, 0.30f, c.z + s * 6.0f), Vec3(6.35f, 0.30f, 0.35f), kStoneTint[1], NySkin::Stone));
    }
    b.boxes.push_back(makeBox(Vec3(c.x, 1.2f, c.z), Vec3(0.5f, 1.2f, 0.5f), kStoneTint[0], NySkin::Stone));
    b.boxes.push_back(makeBox(Vec3(c.x, 2.5f, c.z), Vec3(1.7f, 0.18f, 1.7f), kStoneTint[0], NySkin::Stone));
    // An iron fence all round, open where the paths come in.
    auto fence = [&](float x0, float z0, float x1, float z1) {
        b.boxes.push_back(makeBox(Vec3(0.5f * (x0 + x1), 0.55f, 0.5f * (z0 + z1)),
                                  Vec3(std::max(0.5f * (x1 - x0), 0.05f), 0.55f, std::max(0.5f * (z1 - z0), 0.05f)),
                                  Vec3(.05f, .07f, .06f), NySkin::Metal));
        b.boxes.back().fence = true;
    };
    for (float z : { b.z0 + 0.4f, b.z1 - 0.4f }) { fence(b.x0, z, c.x - 5, z); fence(c.x + 5, z, b.x1, z); }
    for (float x : { b.x0 + 0.4f, b.x1 - 0.4f }) { fence(x, b.z0, x, c.z - 5); fence(x, c.z + 5, x, b.z1); }
    for (int i = 0; i < 230; ++i) {
        const Vec3 p(pick(rng, b.x0 + 4, b.x1 - 4), 0, pick(rng, b.z0 + 4, b.z1 - 4));
        const float ax = std::fabs(p.x - c.x), az = std::fabs(p.z - c.z);
        if (ax < 5 || az < 5 || (ax < 26 && az < 26)) continue;
        if (std::fabs(ax - (hx - 18)) < 4 || std::fabs(az - (hz - 18)) < 4) continue;
        bool room = true;
        for (const NyTree& t : b.trees) if (lengthXZ(t.pos - p) < 6.5f) room = false;
        if (room) b.trees.push_back({ p, pick(rng, 8.0f, 14.0f), pick(rng, 2.6f, 4.0f), i });
    }
    for (int s : { -1, 1 })
        for (float d = 30.0f; d < hx - 25.0f; d += 17.0f) {
            b.fixtures.push_back({ FixtureKind::Bench, Vec3(c.x + s * d, 0, c.z + 4.0f), kSouth, 0 });
            b.fixtures.push_back({ FixtureKind::Bench, Vec3(c.x + s * d, 0, c.z - 4.0f), kNorth, 0 });
            b.lamps.push_back({ Vec3(c.x + s * (d + 8.0f), 3.6f, c.z + 4.2f), Vec3(1, .76f, .46f), 170, 15, 66, 22 });
        }
}

// Trees, lamps and the small iron of a pavement, along the kerbs of a block.
void NewYork::furnish(NyBlock& b, const RoadNet&, uint32_t& rng) {
    const bool homes = b.zone == NyZone::Brownstone || b.zone == NyZone::Tenement || b.zone == NyZone::Midrise;
    struct Side { Vec3 from, along, in; float len; bool avenue; };
    const Side sides[4] = {
        { Vec3(b.px0, 0, b.pz0), kEast, kNorth, b.px1 - b.px0, false },
        { Vec3(b.px0, 0, b.pz1), kEast, kSouth, b.px1 - b.px0, false },
        { Vec3(b.px0, 0, b.pz0), kNorth, kEast, b.pz1 - b.pz0, true },
        { Vec3(b.px1, 0, b.pz0), kNorth, kWest, b.pz1 - b.pz0, true } };
    for (int si = 0; si < 4; ++si) {
        const Side& s = sides[si];
        if (s.len < 30.0f) continue;
        // Only where there is a road along it.
        const Vec3 out = -s.in, mid = s.from + s.along * (0.5f * s.len) + out * 3.0f;
        const bool street = s.avenue ? (std::fabs(mid.x - kAvenueX[0]) < 8 || std::fabs(mid.x - kAvenueX[1]) < 8 ||
                                        std::fabs(mid.x - kAvenueX[2]) < 8 || std::fabs(mid.x - kAvenueX[3]) < 8 ||
                                        std::fabs(mid.x - kAvenueX[4]) < 8 || std::fabs(mid.x - kAvenueX[5]) < 8)
                                     : std::fabs(std::remainder(mid.z, 80.0f)) < 8.0f && std::fabs(mid.z) < 966.0f;
        if (!street) continue;
        auto spot = [&](float d, float in) { return s.from + s.along * d + s.in * in; };
        auto open = [&](const Vec3& p) {
            for (float dx : { -1.6f, 0.0f, 1.6f }) for (float dz : { -1.6f, 0.0f, 1.6f })
                if (m_decks.ceiling(p.x + dx, p.z + dz, -2.0f) < 100.0f) return false;
            return true;
        };
        for (float d = 12.0f; d < s.len - 10.0f; d += s.avenue ? 27.0f : 34.0f) {
            const Vec3 p = spot(d, 0.55f);
            const float h = 7.2f;
            if (!open(p)) continue;
            const bool low = !s.avenue || underElevated(p.x, p.z);
            b.lamps.push_back({ Vec3(p.x, low ? 4.4f : h, p.z), Vec3(1.0f, .80f, .56f), low ? 230.0f : 420.0f,
                                low ? 20.0f : 27.0f, 66, 26 });
        }
        if (homes)
            for (float d = 17.0f + pick(rng, 0, 4); d < s.len - 14.0f; d += pick(rng, 9.5f, 16.0f)) {
                const Vec3 p = spot(d, 0.95f);
                if (std::fabs(std::fmod(d - 12.0f, s.avenue ? 27.0f : 34.0f)) < 2.0f || !open(p)) continue;
                b.trees.push_back({ p, pick(rng, 6.5f, 9.5f), pick(rng, 1.7f, 2.4f), dice(rng, 1000) });
            }
        b.trees.erase(std::remove_if(b.trees.begin(), b.trees.end(),
                                     [](const NyTree& t) { return underElevated(t.pos.x, t.pos.z); }), b.trees.end());
        const size_t first = b.fixtures.size();
        b.fixtures.push_back({ FixtureKind::Hydrant, spot(7.5f, 0.6f), out, 0 });
        b.fixtures.push_back({ FixtureKind::Bin, spot(5.0f, 0.75f), out, 0 });
        if (s.avenue) {
            b.fixtures.push_back({ FixtureKind::Bin, spot(s.len - 5.0f, 0.75f), out, 0 });
            if (rnd(rng) < 0.5f) b.fixtures.push_back({ FixtureKind::Mailbox, spot(s.len - 8.0f, 0.8f), out, 0 });
            if (rnd(rng) < 0.25f) b.fixtures.push_back({ FixtureKind::Newsstand, spot(0.5f * s.len + 4.0f, 1.2f), s.in, 0 });
            if (b.zone == NyZone::Tower && rnd(rng) < 0.5f)
                b.fixtures.push_back({ FixtureKind::Cart, spot(0.35f * s.len, 1.0f), s.in, dice(rng, 4) });
        }
        for (float d = 40.0f; d < s.len - 20.0f; d += pick(rng, 50.0f, 90.0f))
            b.fixtures.push_back({ FixtureKind::Grate, spot(d, 1.4f) + Vec3(0, .015f, 0), out, 0 });
        b.fixtures.erase(std::remove_if(b.fixtures.begin() + (std::ptrdiff_t)first, b.fixtures.end(),
                                        [&](const CityFixture& f) { return !open(f.base); }), b.fixtures.end());
    }
}

// Between First Avenue and the river: the drive on its columns, asphalt under it,
// a walk along the bulkhead.
void NewYork::buildShore(uint32_t& rng) {
    for (int j = 0; j < 12; ++j) {
        NyBlock b{};
        b.zone = NyZone::Shore;
        b.x0 = b.px0 = 672.0f; b.x1 = b.px1 = kShoreX;
        b.z0 = b.pz0 = -960.0f + 160.0f * (float)j;
        b.z1 = b.pz1 = b.z0 + 160.0f;
        const float zc = b.centre().z;
        b.boxes.push_back(makeBox(Vec3(704, 0.006f, zc), Vec3(32, 0.004f, 80), Vec3(1, 1, 1), NySkin::Asphalt, false));
        b.boxes.push_back(makeBox(Vec3(750, 0.010f, zc), Vec3(15, 0.004f, 80), Vec3(1, 1, 1), NySkin::Pavement, false));
        // The bulkhead's face, its cap and the railing on it.
        b.boxes.push_back(makeBox(Vec3(kShoreX - 0.2f, -5.6f, zc), Vec3(0.35f, 5.58f, 80), kStoneTint[3], NySkin::Stone, false));
        b.boxes.push_back(makeBox(Vec3(kShoreX - 0.35f, 0.10f, zc), Vec3(0.45f, 0.10f, 80), kStoneTint[1], NySkin::Stone, false));
        b.boxes.push_back(makeBox(Vec3(kShoreX - 0.4f, 0.60f, zc), Vec3(0.06f, 0.52f, 80), Vec3(.07f, .11f, .12f), NySkin::Metal));
        b.boxes.back().fence = true;
        for (float z = b.z0 + 8; z < b.z1; z += 16.0f) {
            const bool lawn = std::fmod(std::fabs(z), 96.0f) < 48.0f;
            if (m_decks.ceiling(745, z, 0.0f) < 100.0f) continue;
            if (lawn)
                b.boxes.push_back(makeBox(Vec3(744, 0.016f, z), Vec3(4.0f, 0.004f, 6.5f), Vec3(1, 1, 1), NySkin::Grass, false));
            b.trees.push_back({ Vec3(744, 0, z + pick(rng, -2, 2)), pick(rng, 6.5f, 9.5f), pick(rng, 1.8f, 2.6f), dice(rng, 1000) });
            b.fixtures.push_back({ FixtureKind::Bench, Vec3(761.5f, 0, z), kEast, 0 });
            if (((int)((z - b.z0) / 16.0f) & 1) == 0)
                b.lamps.push_back({ Vec3(757.5f, 3.9f, z + 6), Vec3(1, .78f, .50f), 200, 17, 66, 22 });
        }
        b.top = 10.0f;
        m_blocks.push_back(b);
    }
}

void NewYork::buildBridge() {
    const Vec3 steel(.24f, .33f, .37f);
    auto add = [&](Vec3 c, Vec3 h, Vec3 tint, NySkin skin, bool solid = true) { m_marks.push_back(makeBox(c, h, tint, skin, solid)); };
    for (float x : { kTowerX0, kTowerX1 }) {
        const float deck = crossY(x);
        for (int s : { -1, 1 }) {
            const float z = kCrossZ + (float)s * 11.4f;
            add(Vec3(x, -3.0f, z), Vec3(5.0f, 11.0f, 4.2f), kStoneTint[3], NySkin::Stone);          // caisson
            add(Vec3(x, 33.0f, z), Vec3(1.9f, 27.0f, 1.5f), steel, NySkin::Metal);
            add(Vec3(x, 62.0f, z), Vec3(1.5f, 3.0f, 1.2f), steel, NySkin::Metal);
        }
        add(Vec3(x, deck - 2.2f, kCrossZ), Vec3(1.4f, 1.1f, 11.4f), steel, NySkin::Metal);
        for (float y : { deck + 12.0f, 44.0f, 58.0f })
            add(Vec3(x, y, kCrossZ), Vec3(1.3f, 1.5f, 10.0f), steel, NySkin::Metal);
    }
    add(Vec3(781.0f, 0.0f, kCrossZ), Vec3(9.0f, 13.5f, 13.0f), kStoneTint[0], NySkin::Stone);       // anchorage
    // The rock. Something to stop a boat or a swimmer; the top is the deck's.
    add(Vec3(kIslandX, -2.2f, kCrossZ), Vec3(46.0f, 12.0f, 46.0f), kStoneTint[3], NySkin::Stone);
    m_marks.back().drawn = false;
    // On it: the bridge keeper's house and a light.
    const float y = kIslandY;
    add(Vec3(kIslandX - 8, y + 4.0f, kCrossZ + 8), Vec3(9, 4.0f, 7), kBrickTint[0], NySkin::Brick);
    add(Vec3(kIslandX - 8, y + 8.4f, kCrossZ + 8), Vec3(9.5f, 0.4f, 7.5f), kStoneTint[1], NySkin::Stone);
    add(Vec3(kIslandX + 10, y + 9.0f, kCrossZ - 6), Vec3(2.2f, 9.0f, 2.2f), Vec3(.72f, .70f, .66f), NySkin::Plaster);
    add(Vec3(kIslandX + 10, y + 18.4f, kCrossZ - 6), Vec3(2.7f, 0.4f, 2.7f), steel, NySkin::Metal);
    add(Vec3(kIslandX + 10, y + 20.0f, kCrossZ - 6), Vec3(1.4f, 1.3f, 1.4f), Vec3(.9f, .8f, .5f), NySkin::Plaster);
    // The other side of the river, a mile off and mostly haze.
    uint32_t rng = 0x5719u;
    for (float z = -1500.0f; z < 1500.0f; ) {
        const float w = pick(rng, 24.0f, 70.0f), h = pick(rng, 12.0f, 40.0f) + (rnd(rng) < 0.2f ? pick(rng, 20, 90) : 0.0f);
        const float x = 1880.0f + pick(rng, 0, 110);
        add(Vec3(x, 0.5f * h - 1.0f, z + 0.5f * w), Vec3(pick(rng, 12, 30), 0.5f * h + 1.0f, 0.5f * w),
            rnd(rng) < 0.5f ? kBrickTint[dice(rng, 8)] : kStoneTint[dice(rng, 4)], NySkin::Stone, false);
        z += w + pick(rng, 0.0f, 18.0f);
    }
    add(Vec3(2050, -0.6f, 0), Vec3(200, 1.4f, 1700), kStoneTint[3], NySkin::Stone, false);
}

// ================================= build =====================================
void NewYork::build(const RoadNet& net, uint32_t seed) {
    m_blocks.clear(); m_marks.clear(); m_lamps.clear(); m_labels.clear();
    m_extra.clear();
    m_decks.clear();
    m_decks.addDisc(Vec3(kIslandX, kIslandY, kCrossZ), kIslandR);
    m_decks.waterX = kShoreX;
    m_decks.spanX0 = kShoreX + 4.0f;
    m_decks.spanX1 = 1396.0f;
    m_decks.build(net);

    uint32_t rng = seed;
    auto nextK = [](int k) { return k + 1 == kCross ? k + 2 : k + 1; };
    auto zoneOf = [&](int i, int k) {
        const float z = streetZ(k);
        if (i >= 1 && i <= 3 && z >= -480.0f && z < 160.0f) return NyZone::Tower;
        if (i == 2 && z >= 160.0f && z < 720.0f) return NyZone::Tower;
        if (i == 3 && z >= 160.0f && z < 480.0f) return NyZone::Tower;
        if (z < -640.0f) return i <= 1 ? NyZone::Brownstone : i >= 3 ? NyZone::Tenement : (k & 1) ? NyZone::Brownstone : NyZone::Midrise;
        if (z >= 720.0f) return i <= 2 ? NyZone::Brownstone : NyZone::Midrise;
        if (i == 4) return NyZone::Tenement;
        if (i == 0) return z < -160.0f ? NyZone::Warehouse : NyZone::Tenement;
        return NyZone::Midrise;
    };
    for (int k = 0; k + 1 < kStreets; k = nextK(k)) {
        const int k2 = nextK(k);
        for (int i = 0; i + 1 < kAvenues; ++i) {
            NyBlock b{};
            b.x0 = kAvenueX[i] + kAvenueHalf;     b.x1 = kAvenueX[i + 1] - kAvenueHalf;
            b.z0 = streetZ(k) + streetHalf(k);    b.z1 = streetZ(k2) - streetHalf(k2);
            b.px0 = kAvenueX[i] + 7.2f;           b.px1 = kAvenueX[i + 1] - 7.2f;
            b.pz0 = streetZ(k) + roadHalf(k);     b.pz1 = streetZ(k2) - roadHalf(k2);
            const bool park = i == 1 && k >= 17 && k <= 20;
            if (park && k > 17) continue;
            if (park) { b.z1 = streetZ(21) - streetHalf(21); b.pz1 = streetZ(21) - roadHalf(21); }
            b.zone = park ? NyZone::Park : k2 == k + 2 ? NyZone::Strip : zoneOf(i, k);
            for (const NySiteAt& s : kSites)
                if (s.avenue == i && s.street == k) { b.zone = NyZone::Landmark; m_site[(int)s.site] = (int)m_blocks.size(); }
            uint32_t r = seed ^ (uint32_t)((i + 1) * 73856093) ^ (uint32_t)((k + 1) * 19349663);
            for (int w = 0; w < 4; ++w) rnd(r);
            if (park) buildPark(b, r);
            else if (b.zone == NyZone::Strip) buildStrip(b, r);
            else if (b.zone != NyZone::Landmark) fillBlock(b, r);
            furnish(b, net, r);
            m_blocks.push_back(std::move(b));
        }
    }
    // One row beyond the outside roads closes the view at the edges.
    for (int k = 0; k + 1 < kStreets; k = nextK(k)) {
        const int k2 = nextK(k);
        NyBlock b{};
        b.zone = streetZ(k) < -160.0f ? NyZone::Warehouse : NyZone::Tenement;
        b.z0 = b.pz0 = streetZ(k) + streetHalf(k) * (k == 0 ? -1.0f : 0.0f);
        b.z1 = b.pz1 = streetZ(k2) + streetHalf(k2) * (k2 == kStreets - 1 ? 1.0f : 0.0f);
        b.x1 = kAvenueX[0] - kAvenueHalf; b.x0 = b.x1 - 28.0f;
        b.px0 = b.x0; b.px1 = kAvenueX[0] - 7.2f;
        fillBlock(b, seed + 977u * (uint32_t)(k + 1));
        m_blocks.push_back(std::move(b));
    }
    for (int i = 0; i + 1 < kAvenues; ++i)
        for (int s : { -1, 1 }) {
            NyBlock b{};
            b.zone = NyZone::Midrise;
            b.x0 = b.px0 = kAvenueX[i] - (i == 0 ? 12.0f : 0.0f);
            b.x1 = b.px1 = kAvenueX[i + 1] + (i + 2 == kAvenues ? 40.0f : 0.0f);
            const float n0 = 960.0f + 11.0f, n1 = n0 + 28.0f;
            b.z0 = s < 0 ? -n1 : n0;  b.z1 = s < 0 ? -n0 : n1;
            b.pz0 = s < 0 ? -n1 : 967.0f; b.pz1 = s < 0 ? -967.0f : n1;
            fillBlock(b, seed + 5503u * (uint32_t)(i + 1) + (s < 0 ? 17u : 0u));
            m_blocks.push_back(std::move(b));
        }
    const int gaps[6] = { 0, 3, 10, 18, 24, 24 };
    for (int j = 0; j < 4; ++j) {
        // Long, so they are cut into pieces a camera can lose behind it.
        const float from = streetZ(gaps[j]) + 11.0f, to = streetZ(gaps[j + 1]) - 11.0f;
        const int n = std::max(1, (int)std::lround((to - from) / 150.0f));
        for (int p = 0; p < n; ++p) {
            NyBlock b{};
            b.zone = NyZone::Warehouse;
            b.x0 = kAvenueX[5] + kAvenueHalf; b.x1 = 670.0f;
            b.px0 = kAvenueX[5] + 7.2f; b.px1 = 672.0f;
            b.z0 = lerpf(from, to, (float)p / (float)n);
            b.z1 = lerpf(from, to, (float)(p + 1) / (float)n);
            b.pz0 = p == 0 ? b.z0 - 4.0f : b.z0;
            b.pz1 = p == n - 1 ? b.z1 + 4.0f : b.z1;
            fillBlock(b, seed + 3301u * (uint32_t)(j * 8 + p + 1));
            m_blocks.push_back(std::move(b));
        }
    }
    buildShore(rng);
    buildBridge();
    for (const NyBlock& b : m_blocks) m_lamps.insert(m_lamps.end(), b.lamps.begin(), b.lamps.end());

    // Highway lamps, on the parapet, every other bent.
    const std::vector<Decks::Strip>& strips = m_decks.strips();
    for (const Decks::Strip& s : strips) {
        if (!s.median) continue;
        for (size_t i = 4; i + 1 < s.p.size(); i += 7)
            if (s.p[i].y > 1.0f)
                m_lamps.push_back({ s.p[i] + Vec3(0, 8.6f, 0), Vec3(1.0f, .74f, .44f), 620, 34, 72, 26 });
    }

    m_labels = {
        { "WEST VILLAGE", Vec3(-330, 0, -800), 0 }, { "MIDTOWN", Vec3(70, 0, -200), 0 },
        { "EAST SIDE", Vec3(530, 0, -320), 0 },     { "WEST SIDE", Vec3(-465, 0, -80), 0 },
        { "ALPHABET YARDS", Vec3(430, 0, -800), 0 }, { "UPTOWN", Vec3(0, 0, 840), 0 },
        { "Hamilton Green", Vec3(-195, 0, 560), 1 },
        { "Rock Island", Vec3(kIslandX, 0, kCrossZ - 84), 1 }, { "East River", Vec3(1000, 0, -420), 1 },
        { "Riverfront Walk", Vec3(752, 0, -120), 2 } };
}

void City::buildNewYork() {
    *this = City{};
    m_plan = { "New York", "Hamilton Green", &NewYork::layRoads, &NewYork::placeName };
    m_spawn = NewYork::spawn();
    m_spawnYaw = NewYork::spawnYaw();
    m_fountain = Vec3(0.5f * (kParkX0 + kParkX1), 0, 0.5f * (kParkZ0 + kParkZ1));
    m_hospital = Vec3(-50.0f, 0, -290.0f);
    m_car = NewYork::carPad();
    m_lawnX0 = kParkX0; m_lawnX1 = kParkX1; m_lawnZ0 = kParkZ0; m_lawnZ1 = kParkZ1;
}

void NewYork::standTops(StandTops& out) const {
    out.clear();
    for (const NyRect& r : m_cuts) out.addCut({ r.x0, r.z0, r.x1, r.z1 });
    for (const NyRect& r : m_vaults) out.addVault({ r.x0, r.z0, r.x1, r.z1 });
    for (const NyBlock& b : m_blocks)
        for (const NyBox& x : b.boxes) if (x.solid) out.add(x.center, x.half);
    for (const NyBox& x : m_marks) if (x.solid) out.add(x.center, x.half);
    for (const Solid& s : m_extra) if (!s.deck && !s.rail) out.add(s.center, s.half);
    for (const Decks::Solid& s : m_decks.solids())
        if (s.kind == Decks::Kind::Rail) out.add(s.center, s.half, false);
}

void NewYork::solidsNear(const Vec3& p, float radius, std::vector<Solid>& out) const {
    out.clear();
    auto close = [&](const Vec3& c, const Vec3& h) {
        const float dx = std::max(std::fabs(c.x - p.x) - h.x, 0.0f), dz = std::max(std::fabs(c.z - p.z) - h.z, 0.0f);
        return dx * dx + dz * dz < radius * radius;
    };
    auto surface = [](NySkin s) {
        return s == NySkin::Metal ? Surface::Metal : s == NySkin::Wood ? Surface::Wood : Surface::Stone;
    };
    for (const NyBlock& b : m_blocks) {
        if (b.away(p) > radius) continue;
        for (const NyBox& x : b.boxes)
            if (x.solid && close(x.center, x.half)) out.push_back({ x.center, x.half, surface(x.skin), false });
        for (const NyTree& t : b.trees)
            if (close(t.pos, Vec3(.2f, 1, .2f)))
                out.push_back({ t.pos + Vec3(0, 1.5f, 0), Vec3(0.17f, 1.5f, 0.17f), Surface::Wood, false });
        for (const CityFixture& f : b.fixtures) {
            Vec3 h;
            switch (f.kind) {
            case FixtureKind::Bench:     h = Vec3(1.27f, .43f, .35f); break;
            case FixtureKind::Hydrant:   h = Vec3(.22f, .42f, .24f); break;
            case FixtureKind::Bin:       h = Vec3(.31f, .49f, .31f); break;
            case FixtureKind::Mailbox:   h = Vec3(.35f, .59f, .31f); break;
            case FixtureKind::Newsstand: h = Vec3(1.57f, 1.32f, .85f); break;
            case FixtureKind::Cart:      h = Vec3(1.20f, .79f, .62f); break;
            default: continue;
            }
            if (f.out.x != 0.0f) std::swap(h.x, h.z);
            const Vec3 c = f.base + Vec3(0, h.y, 0);
            if (close(c, h)) out.push_back({ c, h, Surface::Metal, false });
        }
        for (const CityLamp& l : b.lamps) {
            const Vec3 c(l.pos.x, 0.5f * l.pos.y, l.pos.z), h(.09f, 0.5f * l.pos.y, .09f);
            if (close(c, h)) out.push_back({ c, h, Surface::Metal, false });
        }
    }
    for (const Decks::Solid& s : m_decks.solids())
        if (close(s.center, s.half)) out.push_back({ s.center, s.half, Surface::Concrete, s.kind == Decks::Kind::Slab,
                                                               s.kind == Decks::Kind::Rail });
    for (const NyBox& x : m_marks)
        if (x.solid && close(x.center, x.half)) out.push_back({ x.center, x.half, surface(x.skin), false });
    for (const Solid& s : m_extra)
        if (close(s.center, s.half)) out.push_back(s);
    // Nearest first, so a full pool loses the far ones.
    std::sort(out.begin(), out.end(), [&](const Solid& a, const Solid& b) {
        auto d = [&](const Solid& s) {
            return sq(std::max(std::fabs(s.center.x - p.x) - s.half.x, 0.0f)) + sq(std::max(std::fabs(s.center.z - p.z) - s.half.z, 0.0f)) +
                   sq(3.0f * std::max(std::fabs(s.center.y - p.y) - s.half.y, 0.0f));
        };
        return d(a) < d(b);
    });
}

} // namespace pm
