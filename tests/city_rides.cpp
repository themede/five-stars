// =============================================================================
//  city_rides.cpp - Pier 19, everything one can ride in New York, and the boats
//  the player steers.
//
//  The timetables are held against the movers that draw the ferry, the carousel,
//  the swings and the hired boats. The excursion boat and the helicopter are flown
//  round their whole way against everything that stands or moves. Riders wander the
//  decks at random. The boats are thrown about the river and the pond by a helmsman
//  who does not look where he is going.
//  `city_rides.exe look` also writes pictures to build_ny/play.
//
//  Build (build_ny\t.bat, all on one line, with /I%VULKAN_SDK%\Include):
//    t.bat city_rides.cpp src\game\CityRides.cpp src\game\CityRidesBoat.cpp src\game\CityGamesBall.cpp
//      src\world\NyParts.cpp and every src\world\Ny*.cpp without "Render" in its name
//      src\world\Kings*.cpp src\world\NewYork.cpp src\world\StandTops.cpp src\world\Highway.cpp
//      src\world\Roads.cpp src\world\Ground.cpp src\world\Water.cpp src\world\Sidewalks.cpp src\game\Shops.cpp
// =============================================================================
#include "ny_walk.h"
#include "../src/game/CityGamesBall.h"
#include "../src/game/CityRides.h"
#include "../src/game/CityRidesBoat.h"
#include "../src/world/NyHarbourKit.h"
#include "../src/world/NyHarbourMove.h"
#include "../src/world/NyPark.h"
#include "../src/world/NyParts.h"
#include "../src/world/NyPlay.h"
#include "../src/world/NyPlayWays.h"
#include "../src/world/Roads.h"
#include <chrono>
#include <cstring>
using namespace pm;
using namespace pm::nyplay;

static int g_failed = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-74s %.4g\n", ok ? "ok  " : "FAIL", what, got);
    g_failed += !ok;
}
static RoadNet g_net;
static NewYork g_city;
static NyDetail g_play, g_all;
static StandTops g_tops;
static Water g_water;

struct Box { Vec3 lo{ 1e9f, 1e9f, 1e9f }, hi{ -1e9f, -1e9f, -1e9f }; };
static Box boxOf(const NyPart& p) { Box b; p.bounds(b.lo, b.hi); return b; }
struct Hold { Vec3 c, r, f; float hx, hz, y0, y1; };
static Hold holdOf(const Box& b, const Mat4& at) {
    Hold h;
    const Vec3 o = transformPoint(at, Vec3());
    h.f = transformPoint(at, Vec3(0, 0, 1)) - o; h.f.y = 0; h.f = normalize(h.f);
    h.r = cross(Vec3(0, 1, 0), h.f);
    h.c = o + h.r * (0.5f * (b.lo.x + b.hi.x)) + h.f * (0.5f * (b.lo.z + b.hi.z));
    h.hx = 0.5f * (b.hi.x - b.lo.x); h.hz = 0.5f * (b.hi.z - b.lo.z);
    h.y0 = o.y + b.lo.y; h.y1 = o.y + b.hi.y;
    return h;
}
static bool touch(const Hold& a, const Hold& b) {
    if (a.y1 < b.y0 || b.y1 < a.y0) return false;
    const Vec3 d = b.c - a.c;
    for (const Vec3& n : { a.r, a.f, b.r, b.f }) {
        const float ra = a.hx * std::fabs(dot(a.r, n)) + a.hz * std::fabs(dot(a.f, n)), rb = b.hx * std::fabs(dot(b.r, n)) + b.hz * std::fabs(dot(b.f, n));
        if (std::fabs(d.x * n.x + d.z * n.z) > ra + rb) return false;
    }
    return true;
}
static Hold holdOf(const Vec3& c, const Vec3& h) { return { c, Vec3(1, 0, 0), Vec3(0, 0, 1), h.x, h.z, c.y - h.y, c.y + h.y }; }
static float apart(const Mat4& a, const Mat4& b) { float d = 0; for (int i = 0; i < 4; ++i) for (int k = 0; k < 3; ++k) d = std::max(d, std::fabs(a.m[i][k] - b.m[i][k])); return d; }

static void pier() {
    std::printf("[Pier 19]\n");
    check(nyCheck(g_play).all() == 0, "its geometry is sound", 0);
    auto mover = makeNyPlay();
    std::vector<NyPart> models;
    for (const NyModel& m : mover->models) models.push_back(m.part);
    check(nyCheck(models).all() == 0, "so are the things that move", 0);
    check(g_play.solids.size() < 260, "solids", (double)g_play.solids.size());
    // Nothing of anyone else's stands where it does.
    int meet = 0;
    std::vector<NewYork::Solid> old;
    g_city.solidsNear(Vec3(834, 0, kPierZ), 110, old);
    for (const NewYork::Solid& a : old) for (const NewYork::Solid& b : g_play.solids) {
        if (a.center.x == b.center.x && a.center.z == b.center.z && a.half.x == b.half.x) continue;      // itself, the district has it by now
        const Vec3 d = a.center - b.center, h = a.half + b.half - Vec3(.02f, .02f, .02f);
        bool own = false;
        for (const NewYork::Solid& c : g_play.solids) own = own || (c.center.x == a.center.x && c.center.y == a.center.y && c.center.z == a.center.z);
        if (!own && std::fabs(d.x) < h.x && std::fabs(d.y) < h.y && std::fabs(d.z) < h.z) {
            // The entry's steps cover the promenade's railing, as at every pier.
            if (a.half.y < .56f && a.half.z > 70.0f) continue;
            if (meet++ < 5) std::printf("      %.1f %.1f %.1f (%.2f %.2f %.2f) in %.1f %.1f %.1f (%.2f %.2f %.2f)\n", a.center.x, a.center.y, a.center.z, a.half.x, a.half.y, a.half.z, b.center.x, b.center.y, b.center.z, b.half.x, b.half.y, b.half.z);
        }
    }
    check(meet == 0, "clear of everything that was there", meet);
    NyDetail none;
    NyWalker walk(g_city, none, Vec3(752, -2, kPierZ - 24), Vec3(908, 6, kPierZ + 18));
    check(walk.flood(Vec3(758, 0, kPierZ)) > 1000, "one can walk onto it from the street", 0);
    struct Spot { const char* what; Vec3 at; };
    const Spot spots[] = { { "the bar", g_play.places[0].pos }, { "the pool table", Vec3(kPool.x, kDeckY, kPool.z - 1.4f) }, { "the mark for the darts", Vec3(kDarts.x + 2.6f, kDeckY, kDarts.z) }, { "the cabinet", kArcade - Vec3(0, 0, .85f) },
                           { "the handball court", Vec3(kWallX - 5, kDeckY, kWallZ) }, { "the helicopter", kPad }, { "the excursion boat's gate", kTourGate - Vec3(.4f, 0, 0) }, { "the motor boat", Vec3(kMooring.x, 0, kPierZ - 19.2f) } };
    for (const Spot& s : spots) { char b[80]; std::snprintf(b, 80, "and walk to %s", s.what); check(walk.reached(s.at, .7f), b, 0); }
}

static void courts() {
    std::printf("[the street courts]\n");
    const std::vector<Hoop> h = Hoop::find(g_all.solids);
    int drawn = 0;
    for (const Hoop& k : h) {
        // The iron of the ring is there where the ball will meet it.
        float best = 9;
        for (const NyPart& p : g_all.parts) for (const SimpleMeshData& m : p.skin) for (const SimpleVertex& v : m.verts) {
            const Vec3 d = v.pos - k.ring;
            if (std::fabs(d.x) + std::fabs(d.z) < .6f && std::fabs(d.y) < .1f) best = std::min(best, std::fabs(lengthXZ(d) - k.r) + std::fabs(d.y));
        }
        drawn += best < .05f;
    }
    check(h.size() >= 4 && h.size() % 2 == 0, "hoops in the district", (double)h.size());
    check(drawn == (int)h.size(), "each where its ring is drawn", drawn);
}

static void timetables() {
    std::printf("[the timetables, against the movers that draw them]\n");
    auto harbour = makeNyHarbour();
    auto park = makeNyPark();
    // The ferry is the longest thing afloat but the barges; the horses are known by their number.
    float ferryOff = 0, rowOff = 0, horseOff = 0, swingOff = 0;
    int ferryModel = -1, rowModel[2] = { -1, -1 };
    std::vector<int> horse;
    int swing = -1;
    for (size_t i = 0; i < harbour->models.size() && ferryModel < 0; ++i) { const Box b = boxOf(harbour->models[i].part); if (harbour->models[i].at.size() == 2 && b.hi.y > 14 && std::fabs(b.hi.z - 30) < 2) ferryModel = (int)i; }
    for (size_t i = 0; i < park->models.size(); ++i) {
        const Box b = boxOf(park->models[i].part);
        const float len = b.hi.z - b.lo.z;
        if (b.hi.y > 3.8f && b.hi.y < 4.0f && b.lo.y > -.7f) horse.push_back((int)i);
        if (b.hi.y < .1f && b.lo.y < -1.9f) swing = (int)i;
        if (len > 3.4f && len < 3.8f && b.hi.y < 1.4f && b.hi.y > 1.1f) rowModel[rowModel[0] < 0 ? 0 : 1] = (int)i;
    }
    check(ferryModel >= 0 && horse.size() == 4 && swing >= 0 && rowModel[1] >= 0, "found among the models", (double)horse.size());
    if (ferryModel < 0 || horse.size() != 4 || swing < 0 || rowModel[1] < 0) return;
    for (int k = 0; k < 700; ++k) {
        const double t = 3.37 * k + 86400.0 * (k % 5);
        harbour->update(t, 12, Vec3());
        park->update(t, 12, Vec3());
        for (int i = 0; i < 2; ++i) {
            ferryOff = std::max(ferryOff, apart(ferry(t, i).at, harbour->models[(size_t)ferryModel].at[(size_t)i]));
            rowOff = std::max(rowOff, apart(rower(t, i).at, park->models[(size_t)rowModel[i]].at[0]));
        }
        for (int i = 0; i < kSwings; ++i) swingOff = std::max(swingOff, length(swingSeat(t, i) - transformPoint(park->models[(size_t)swing].at[(size_t)i], Vec3(0, -1.915f, 0))));
        for (int i = 0; i < kMounts; ++i) {
            const Mount m = mount(t, i);
            if (m.chariot) continue;
            float best = 1e9f;
            for (int h : horse) for (const Mat4& a : park->models[(size_t)h].at) best = std::min(best, length(transformPoint(a, Vec3(0, 1.25f, 0)) - m.seat));
            horseOff = std::max(horseOff, best);
        }
    }
    check(ferryOff < .02f, "the ferries", ferryOff);
    check(rowOff < .02f, "the hired rowing boats", rowOff);
    check(horseOff < .02f, "every horse of the carousel", horseOff);
    check(swingOff < .02f, "the swings", swingOff);
}

// The highest thing in every five metres of the district, by triangles and by boxes.
struct Heights {
    static constexpr float kCell = 5.0f, kX = -760, kZ = -1100;
    static constexpr int kW = 480, kH = 450;
    std::vector<float> top = std::vector<float>((size_t)(kW * kH), 0.0f);
    void raise(float x0, float z0, float x1, float z1, float y) {
        for (int z = std::max(0, (int)((z0 - kZ) / kCell)); z <= std::min(kH - 1, (int)((z1 - kZ) / kCell)); ++z)
            for (int x = std::max(0, (int)((x0 - kX) / kCell)); x <= std::min(kW - 1, (int)((x1 - kX) / kCell)); ++x) top[(size_t)(z * kW + x)] = std::max(top[(size_t)(z * kW + x)], y);
    }
    float near_(const Vec3& p, float r, Vec3* at = nullptr) const {      // how close anything comes to p, up to r
        float best = r;
        for (int z = std::max(0, (int)((p.z - r - kZ) / kCell)); z <= std::min(kH - 1, (int)((p.z + r - kZ) / kCell)); ++z)
            for (int x = std::max(0, (int)((p.x - r - kX) / kCell)); x <= std::min(kW - 1, (int)((p.x + r - kX) / kCell)); ++x) {
                const float dx = std::max(std::fabs(kX + kCell * ((float)x + .5f) - p.x) - .5f * kCell, 0.0f), dz = std::max(std::fabs(kZ + kCell * ((float)z + .5f) - p.z) - .5f * kCell, 0.0f);
                const float l = std::sqrt(dx * dx + dz * dz + sq(std::max(p.y - top[(size_t)(z * kW + x)], 0.0f)));
                if (l < best) { best = l; if (at) *at = Vec3(kX + kCell * (float)x, top[(size_t)(z * kW + x)], kZ + kCell * (float)z); }
            }
        return best;
    }
};
static void flight() {
    std::printf("[the helicopter]\n");
    Heights h;
    for (const NyBlock* b : g_city.allBlocks()) for (const NyBox& x : b->boxes) h.raise(x.center.x - x.half.x, x.center.z - x.half.z, x.center.x + x.half.x, x.center.z + x.half.z, x.center.y + x.half.y);
    for (const NyBox& x : g_city.landmarks()) h.raise(x.center.x - x.half.x, x.center.z - x.half.z, x.center.x + x.half.x, x.center.z + x.half.z, x.center.y + x.half.y);
    for (const NyPart& p : g_all.parts) for (const SimpleMeshData& m : p.skin) for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
        const Vec3 &a = m.verts[m.idx[i]].pos, &b = m.verts[m.idx[i + 1]].pos, &c = m.verts[m.idx[i + 2]].pos;
        h.raise(std::min({ a.x, b.x, c.x }), std::min({ a.z, b.z, c.z }), std::max({ a.x, b.x, c.x }), std::max({ a.z, b.z, c.z }), std::max({ a.y, b.y, c.y }));
    }
    float clear_ = 1e9f, jump = 0, push = 0, fast = 0, tilt = 0, spin = 0, hiClear = 1e9f;
    double worst = 0;
    Vec3 by;
    Craft a = copter(0), b = copter(.05);
    Vec3 v0 = (b.pos - a.pos) * 20.0f;
    auto harbour = makeNyHarbour();
    float others = 1e9f;
    for (double t = .1; t < kCopterCycle * 2; t += .05) {
        const Craft c = copter(t);
        const Vec3 v = (c.pos - b.pos) * 20.0f;
        jump = std::max(jump, length(v - v0) * 20.0f);
        fast = std::max(fast, length(v));
        spin = std::max(spin, std::fabs(wrapPi(c.yaw - b.yaw)) * 20.0f);
        tilt = std::max(tilt, std::acos(clampf(c.at.m[1][1], -1.0f, 1.0f)));
        push = std::max(push, std::fabs(c.at.m[3][0] - c.pos.x));
        v0 = v; b = c;
        if (copterLanding(t).in || c.pos.x > 860) continue;                 // over the pad there is the pad
        Vec3 q;
        const float l = h.near_(c.pos, 120, &q);
        if (l < clear_) { clear_ = l; worst = t; by = q; }
        if (std::fmod(t, 1.0) < .05) {
            harbour->update(t, 12, Vec3());
            for (size_t i = 0; i < harbour->models.size(); ++i) if (((nyharbour::HarbourMover&)*harbour).kind[i] == nyharbour::Craft::Flyer) for (const Mat4& m : harbour->models[i].at) others = std::min(others, length(transformPoint(m, Vec3()) - c.pos));
        }
    }
    (void)hiClear;
    std::printf("      way %.0f m, nearest at %.1f s: %.0f %.0f %.0f by %.0f %.0f %.0f, over %s\n", copterWay().length(), worst, copter(worst).pos.x, copter(worst).pos.y, copter(worst).pos.z, by.x, by.y, by.z, copterView(worst));
    // At any phase of the two rounds: from their whole tracks, not only from where they happened to be.
    float tracks = 1e9f;
    for (double t = 0; t < kCopterCycle; t += .5) for (float k = 0; k < TWO_PI; k += .02f) {
        const Vec3 p = copter(t).pos;
        tracks = std::min({ tracks, length(Vec3(1230 + 320 * std::sin(k), 165 + 14 * std::sin(2 * k), 100 + 880 * std::cos(k)) - p), length(Vec3(40 + 620 * std::sin(k), 430 + 10 * std::sin(2 * k), 820 * std::cos(k)) - p) });
    }
    check(clear_ > 25, "metres clear of every tower, roof and mast", clear_);
    check(tracks > 25 && others > 25, "metres clear of the other two helicopters, whatever the hour", tracks);
    check(jump < 9.0f, "smooth: its hardest push, m/s2", jump);
    check(tilt < .55f, "steepest lean, rad", tilt);
    check(fast > 14 && fast < 45, "top speed, m/s", fast);
    check(spin < .6f, "quickest turn, rad/s", spin);
    check(push < .001f && length(copter(10).pos - kPad) < .01f && std::fabs(wrapPi(copter(10).yaw - copter(kCopterCycle - 1).yaw)) < .01f, "stands on its pad, and as it stood before", 0);
}

static void excursion() {
    std::printf("[the excursion boat]\n");
    auto harbour = makeNyHarbour();
    const nyharbour::HarbourMover& hm = (const nyharbour::HarbourMover&)*harbour;
    auto mine = makeNyPlay();
    const Box hull = boxOf(mine->models[0].part);
    std::vector<NewYork::Solid> all, near_;
    for (float z = -900; z < 900; z += 90) { g_city.solidsNear(Vec3(920, 0, z), 90, near_); all.insert(all.end(), near_.begin(), near_.end()); }
    int hits = 0, meets = 0;
    float fast = 0, spin = 0, jump = 0;
    Vec3 spinAt;
    Craft was = tour(0);
    float speedWas = 0;
    // Three rounds of the longest period there is on the river: tugs, sightseers, ferries, yachts.
    std::vector<Box> boxes;
    for (const NyModel& m : harbour->models) boxes.push_back(boxOf(m.part));
    for (double t = .5; t < 10800; t += .5) {
        const Craft c = tour(t);
        const float v = length(c.pos - was.pos) * 2;
        fast = std::max(fast, v); jump = std::max(jump, std::fabs(v - speedWas) * 2); speedWas = v;
        { const float w = std::fabs(wrapPi(c.yaw - was.yaw)) * 2; if (w > spin) { spin = w; spinAt = c.pos; } }
        was = c;
        const Hold h = holdOf(hull, c.at);
        if (t < kTourCycle) for (const NewYork::Solid& s : all) if (lengthXZ(s.center - h.c) < 60 + lengthXZ(s.half) && touch(h, holdOf(s.center, s.half)))
            if (hits++ < 5) std::printf("      at %.0f: %.0f %.0f touches %.1f %.1f %.1f\n", t, c.pos.x, c.pos.z, s.center.x, s.center.y, s.center.z);
        harbour->update(t, 12, Vec3());
        for (size_t i = 0; i < hm.models.size(); ++i) {
            if (hm.kind[i] != nyharbour::Craft::Boat && hm.kind[i] != nyharbour::Craft::Buoy) continue;
            for (const Mat4& m : hm.models[i].at) if (lengthXZ(transformPoint(m, Vec3()) - h.c) < 90 && touch(h, holdOf(boxes[i], m)))
                if (meets++ < 5) std::printf("      at %.0f: %.0f %.0f meets model %zu\n", t, c.pos.x, c.pos.z, i);
        }
    }
    std::printf("      turns quickest at %.0f %.0f\n", spinAt.x, spinAt.z);
    check(hits == 0, "touches nothing that stands", hits);
    check(meets == 0, "meets nobody in three hours", meets);
    check(fast > 2 && fast < 8, "top speed, m/s", fast);
    check(spin < .25f, "quickest turn, rad/s", spin);
    check(jump < .6f, "hardest push, m/s2", jump);
    check(tourLanding(5).in && !tourLanding(300).in && tourLanding(890).in, "leaves and comes back on time", tourWay().length());
}

// The feet against the deck that is drawn: the nearest face looking up at that place.
static float deckUnder(const NyPart& p, const Vec3& at) {
    float best = 1e9f;
    for (const SimpleMeshData& m : p.skin) for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
        const SimpleVertex &a = m.verts[m.idx[i]], &b = m.verts[m.idx[i + 1]], &c = m.verts[m.idx[i + 2]];
        if (a.nrm.y < .7f) continue;
        const float d = (b.pos.x - a.pos.x) * (c.pos.z - a.pos.z) - (c.pos.x - a.pos.x) * (b.pos.z - a.pos.z);
        if (std::fabs(d) < 1e-9f) continue;
        const float u = ((at.x - a.pos.x) * (c.pos.z - a.pos.z) - (c.pos.x - a.pos.x) * (at.z - a.pos.z)) / d, v = ((b.pos.x - a.pos.x) * (at.z - a.pos.z) - (at.x - a.pos.x) * (b.pos.z - a.pos.z)) / d;
        if (u < 0 || v < 0 || u + v > 1) continue;
        const float y = a.pos.y + u * (b.pos.y - a.pos.y) + v * (c.pos.y - a.pos.y);
        if (std::fabs(y - at.y) < std::fabs(best)) best = at.y - y;
    }
    return best;
}
static void riders() {
    std::printf("[riders]\n");
    auto harbour = makeNyHarbour();
    int ferryModel = 0;
    const NyPart* deckOf[2] = { &harbour->models[(size_t)ferryModel].part, nullptr };
    auto mine = makeNyPlay();
    deckOf[1] = &mine->models[0].part;
    uint32_t rng = 77;
    int off = 0, trips = 0, ashore = 0;
    float under = 0, drift = 0;
    for (int trip = 0; trip < 60; ++trip) {
        const bool belle = trip % 3 == 2;
        const int which = trip & 1;
        // Wait at the gate until something can be boarded.
        CityRide r;
        double t = 500.0 * trip;
        const Vec3 gate = belle ? kTourGate : trip % 4 < 2 ? Vec3(809, 1.2f, which ? 14.0f : -14.0f) : Vec3(nyharbour::kBankX + 3, 0, which ? 14.0f : -14.0f);
        char text[160];
        while (!CityRide::find(t, gate, r) && t < 500.0 * trip + 2000) { if (!CityRide::offer(t, gate, text, 160)) ++off; t += .5; }
        if (!r.aboard()) { ++off; continue; }
        ++trips;
        const float dt = trip % 5 == 0 ? 1 / 15.0f : trip % 5 == 1 ? 1 / 240.0f : 1 / 60.0f;
        Vec3 v;
        const double t0 = t;
        for (int step = 0; t < t0 + 330; ++step, t += dt) {
            if (nykit::rnd(rng) < dt * .8f) { const float a = nykit::pick(rng, 0, TWO_PI); v = nykit::heading(a) * nykit::pick(rng, 0, 6); }
            if (nykit::rnd(rng) < dt * .05f) r.climb(t);
            const Vec3 before = r.local;
            r.walk(t, dt, v);
            drift = std::max(drift, lengthXZ(r.local - before) - 6.2f * dt);
            float y;
            if (!CityRide::stands(r.kind, r.deck, r.local.x, r.local.z, y)) ++off;
            // Back from the world into her space, onto the deck that is drawn.
            if (step % 97 == 0) {
                const float d = deckUnder(*deckOf[belle], Vec3(r.local.x, y, r.local.z));
                if (std::fabs(d) > std::fabs(under)) { under = d; if (std::fabs(d) > .15f) std::printf("      deck %d of %s at %.2f %.2f: %.2f over it\n", r.deck, belle ? "the Belle" : "the ferry", r.local.x, r.local.z, d); }
            }
            if (step % 400 == 0) r.line(t, text, 160);
        }
        Vec3 feet;
        for (int k = 0; k < 4000 && r.aboard(); ++k, t += .5) if (r.leave(t, feet)) ++ashore;
        float y;
        if (feet.x < 1000 && !(g_tops.below(feet.x, feet.z, feet.y + .3f, y) && std::fabs(y - feet.y) < .05f)) { ++off; std::printf("      ashore on nothing at %.1f %.1f %.1f\n", feet.x, feet.y, feet.z); }
    }
    check(trips == 60 && ashore == 60, "sixty trips, and off again at the end of each", ashore);
    check(off == 0, "nobody off a deck, in a wall or stood up at the gate", off);
    check(std::fabs(under) < .1f, "their feet on the deck that is drawn, m", under);
    check(drift < .02f, "never carried further than they walk", drift);
    // The other three: on, round and off.
    double still = 0;
    while (!carouselStill(still)) still += 1;
    CityRide h, s, c;
    check(CityRide::find(still, nypark::kCarousel + Vec3(0, nypark::kCarouselY, -7.4f), h) && h.kind == CityRide::Kind::Carousel, "a horse from the edge of the platform", h.index);
    Vec3 p;
    float lo = 1e9f, hi = -1e9f;
    for (double t = still; t < still + 140; t += .1) { const float y = h.seat(t).y; lo = std::min(lo, y); hi = std::max(hi, y); }
    check(hi - lo > .3f && !h.leave(still + 60, p), "it goes up and down, and there is no getting off while it turns", hi - lo);
    const int first = h.index;
    h.other(still); check(h.index != first, "another horse for the asking", h.index);
    check(h.leave(still + 140, p) && !h.aboard(), "off when it has stopped", p.y);
    check(CityRide::find(3, Vec3(nypark::kSwingX + 1.0f, 0, nypark::kSwingZ + .8f), s) && s.kind == CityRide::Kind::Swing && s.leave(4, p) && std::fabs(p.y) < .01f, "a swing, and off it", s.index);
    check(CityRide::find(5, kPad + Vec3(2, 0, 1), c) && c.kind == CityRide::Kind::Copter && !c.leave(200, p) && c.leave(kCopterCycle + 5, p) && std::fabs(p.y - kPad.y) < .05f, "the helicopter, but not out of it in the air", p.x);
}

static void boats() {
    std::printf("[the boats]\n");
    auto harbour = makeNyHarbour();
    const nyharbour::HarbourMover& hm = (const nyharbour::HarbourMover&)*harbour;
    BoatSea sea;
    sea.init(g_city, g_tops, g_water);
    check(sea.pond().size() == 64, "the pond's kerb", (double)sea.pond().size());
    {   // Starting places are water, and one can step across to and from them.
        PlayerBoat m(PlayerBoat::Kind::Motor), r(PlayerBoat::Kind::Rowing);
        sea.sail(&hm, 0, 0);
        check(m.aground(sea) <= 0 && r.aground(sea) <= 0, "both lie free at their moorings", m.aground(sea) + r.aground(sea));
        Vec3 a, b;
        const bool la = m.land(sea, a), lb = r.land(sea, b);
        check(la && std::fabs(a.y - .15f) < .02f && m.reach(a), "from the motor boat to the float and back", a.y);
        check(lb && r.reach(b), "from the rowing boat to the stage and back", b.y);
    }
    {   // How she goes: full ahead on open water, then let go.
        PlayerBoat m(PlayerBoat::Kind::Motor);
        m.place(Vec3(1330, nyharbour::kWater, -400), 0);
        float at10 = 0;
        BoatSea open;
        open.init(g_city, g_tops, g_water);
        for (int i = 0; i < 60 * 14; ++i) { m.step(1 / 60.0f, { 1, 0 }, open, Vec3()); if (m.speed() < 10) at10 = (float)i / 60; }
        const float top = m.speed();
        check(top > 11 && top < 17, "motor boat: top speed, m/s", top);
        check(at10 > 2 && at10 < 9, "seconds to ten metres a second", at10);
        const float yaw0 = m.yaw();
        float turned = 0, was = yaw0;
        const Vec3 p0 = m.position();
        for (int i = 0; i < 60 * 6; ++i) { m.step(1 / 60.0f, { 1, 1 }, open, Vec3()); turned += wrapPi(m.yaw() - was); was = m.yaw(); }
        check(turned > 2 && turned < 8, "to the right when told so: radians in six seconds", turned);
        (void)p0;
        for (int i = 0; i < 60 * 12; ++i) m.step(1 / 60.0f, {}, open, Vec3());
        check(std::fabs(m.speed()) < 1.2f, "and loses her way without the engine", m.speed());
        PlayerBoat r(PlayerBoat::Kind::Rowing);
        r.place(Vec3(-261, nypark::kPondY, 588), 0);
        BoatSea quiet;
        quiet.init(g_city, g_tops, g_water);
        float best = 0;
        for (int i = 0; i < 60 * 5; ++i) { r.step(1 / 60.0f, { 1, 0 }, quiet, Vec3()); best = std::max(best, r.speed()); }
        check(best > 1.2f && best < 2.8f, "rowing boat: speed, m/s", best);
    }
    // Drift: the wind takes an idle boat with it.
    {
        PlayerBoat m(PlayerBoat::Kind::Motor);
        m.place(Vec3(1330, nyharbour::kWater, 500), 0);
        const Vec3 p0 = m.position();
        for (int i = 0; i < 60 * 30; ++i) m.step(1 / 60.0f, {}, sea, Vec3(10, 0, 0));
        check(m.position().x - p0.x > 3 && m.position().x - p0.x < 60, "half a minute's drift in a fresh wind, m", m.position().x - p0.x);
    }
    // Long, blind, at every frame rate, the ships under way all round.
    uint32_t rng = 4021;
    float worst = 0, inShip = 0, bump = 0, rough = 0;
    int bad = 0, landings = 0, drowned = 0;
    long steps = 0;
    const float rates[] = { 15, 24, 30, 60, 144, 240 };
    for (int run = 0; run < 24; ++run) {
        const bool pond = run % 4 == 3;
        PlayerBoat b(pond ? PlayerBoat::Kind::Rowing : PlayerBoat::Kind::Motor);
        BoatSea s;
        s.init(g_city, g_tops, g_water);
        static const Vec3 from[] = { Vec3(853, 0, -376), Vec3(870, 0, 100), Vec3(840, 0, 520), Vec3(1700, 0, -300), Vec3(905, 0, -700), Vec3(1990, 0, -350), Vec3(2300, 0, -1010), Vec3(1500, 0, 330) };
        if (!pond) { b.place(from[run % 8] + Vec3(0, nyharbour::kWater, 0), nykit::pick(rng, 0, 6)); if (b.aground(s) > 0) { b.moor(); } }
        const float dt = 1 / rates[run % 6];
        BoatHelm h;
        float held = 0;
        for (float t = 0; t < 240; t += dt, ++steps) {
            if ((held -= dt) < 0) { held = nykit::pick(rng, .5f, 7); h.ahead = nykit::rnd(rng) < .75f ? 1.0f : nykit::pick(rng, -1, 1); h.turn = nykit::rnd(rng) < .4f ? 0.0f : nykit::pick(rng, -1, 1); }
            const double when = 97.0 * run + t;
            if (!pond) harbour->update(when, 12, Vec3());
            s.sail(&hm, when, dt);
            const Vec3 was = b.position();
            b.step(dt, h, s, Vec3(4, 0, 3));
            const Vec3 p = b.position();
            if (!std::isfinite(p.x + p.y + p.z + b.yaw() + b.speed())) { ++bad; break; }
            rough = std::max(rough, lengthXZ(p - was) - 21 * std::min(dt, .25f) - .3f);
            const float deep = b.aground(s);
            worst = std::max(worst, deep);
            bump = std::max(bump, b.bump());
            for (const BoatShip& o : s.ships(pond)) {
                const Vec3 d = p - o.pos - o.ahead * o.middle;
                const float x = std::fabs(dot(d, cross(nykit::kUp, o.ahead))), z = std::fabs(dot(d, o.ahead));
                if (x < o.halfWide && z < o.halfLong) inShip += dt;
            }
            if (pond ? false : g_water.stillDepth(p.x, p.z) < .5f) ++drowned;
            Vec3 q;
            float y;
            if (b.land(s, q)) { ++landings; if (q.y > .02f && !(g_tops.below(q.x, q.z, q.y + .05f, y) && std::fabs(y - q.y) < .02f)) ++bad; }
        }
    }
    check(bad == 0, "never a number that is not one, never landed on air", (double)steps);
    check(worst < .02f, "deepest into land, pier or kerb, m", worst);
    check(drowned == 0, "always water under her", drowned);
    check(inShip < 2.0f, "seconds inside another ship, of ninety minutes", inShip);
    check(rough < .5f, "never thrown", rough);
    check(bump > 3, "and she did hit things, m/s", bump);
    check(landings > 100, "places found to land on the way", landings);
}

static void cost() {
    std::printf("[what it costs]\n");
    auto harbour = makeNyHarbour();
    BoatSea sea;
    sea.init(g_city, g_tops, g_water);
    PlayerBoat m(PlayerBoat::Kind::Motor);
    const auto a = std::chrono::steady_clock::now();
    for (int i = 0; i < 600; ++i) { sea.sail((const nyharbour::HarbourMover*)harbour.get(), i / 60.0, 1 / 60.0f); m.step(1 / 60.0f, { 1, std::sin(i * .01f) }, sea, Vec3()); }
    const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - a).count() / 600;
    check(us < 400, "microseconds a frame for the boat at sea", us);
}

static void pictures() {
    const float z = kPierZ;
    auto shot = [](const NyDetail& d, const Vec3& e, const Vec3& t, float fov, const char* n) { nyPicture(d, e, t, fov, (std::string("build_ny/play/") + n + ".bmp").c_str()); };
    shot(g_play, Vec3(930, 40, z - 60), Vec3(840, 0, z), 60, "air");
    shot(g_play, Vec3(781.5f, 3.1f, z + 3.6f), Vec3(792, 2.0f, z + 9), 80, "bar");
    shot(g_play, Vec3(783.0f, 2.9f, z + 10.4f), Vec3(780, 2.9f, z + 10.4f), 25, "darts");
    shot(g_play, Vec3(796, 2.8f, z + 8.2f), Vec3(795.6f, 2.2f, z + 12), 45, "arcade");
    // The movers as they stand at a moment, with the player's things among them.
    auto mine = makeNyPlay();
    PlayScene s;
    BoatSea sea;
    sea.init(g_city, g_tops, g_water);
    PlayerBoat m(PlayerBoat::Kind::Motor), r(PlayerBoat::Kind::Rowing);
    m.show(s);
    for (int i = 0; i < 190; ++i) r.step(1 / 60.0f, { 1, 0 }, sea, Vec3());
    r.show(s);
    s.pool = true;
    for (int i = 0; i < 16; ++i) s.poolBall.push_back(Vec3(-.8f + .11f * (float)i, (float)i, .3f * std::sin((float)i * 2)));
    s.cueTip = Vec3(-.85f, 0, 0); s.cueDir = Vec3(1, 0, .1f);
    s.dart = { Vec3(0, .103f, 0), Vec3(.05f, -.06f, 0), Vec3(0, 0, 0) };
    s.board = true;
    s.boardAt = nykit::pose(kPool + Vec3(0, .1f, -3.0f), 0);
    static const int8_t back[8] = { 4, 2, 3, 5, 6, 3, 2, 4 };
    for (int i = 0; i < 8; ++i) { s.men[i] = back[i]; s.men[8 + i] = 1; s.men[48 + i] = -1; s.men[56 + i] = -back[i]; }
    mine->show(s);
    mine->update(20, 12, Vec3());
    NyDetail d = g_play;
    for (const NyModel& k : mine->models) for (const Mat4& at : k.at) { NyPart p; nykit::append(p, k.part, at); d.parts.push_back(p); }
    shot(d, Vec3(872, 9, z - 32), Vec3(880, 1, z - 6), 65, "pad");
    shot(d, Vec3(860, 2.0f, z - 28), Vec3(850, 0, z - 20), 60, "mooring");
    shot(d, Vec3(858.6f, 1.6f, z - 25.4f), Vec3(853.4f, .25f, z - 21.3f), 50, "motor");
    shot(d, Vec3(847.6f, 1.6f, z - 24.6f), Vec3(852.6f, .25f, z - 21.3f), 50, "motor2");
    shot(d, Vec3(787, 2.9f, z + 5.2f), Vec3(788, 2.0f, z + 7.2f), 65, "pool");
    shot(d, Vec3(781.4f, 2.95f, z + 10.1f), Vec3(780.2f, 2.93f, z + 10.4f), 40, "darts2");
    shot(d, Vec3(788.3f, 2.32f, z + 3.55f), Vec3(788, 2.10f, z + 4.0f), 60, "board");
    shot(g_all, Vec3(-231, 2.2f, 582), Vec3(-226, .6f, 588), 60, "stage");
    NyDetail pond = g_all;
    for (const NyModel& k : mine->models) for (const Mat4& at : k.at) { NyPart p; nykit::append(p, k.part, at); pond.parts.push_back(p); }
    shot(pond, Vec3(-231, 2.2f, 594), Vec3(-226, .3f, 591), 60, "rowing");
}

int main(int argc, char** argv) {
    const auto start = std::chrono::steady_clock::now();
    auto lap = [&](const char* s) { std::printf("  -- %s, %.1f s\n", s, std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count()); };
    NewYork::layRoads(g_net);
    g_city.build(g_net);
    buildNyParts(g_city, g_net, g_all);
    buildNyPlay(g_city, g_net, g_play);
    g_city.addSolids(g_all.solids);
    if (g_all.places.empty() || [&] { for (const NyPlace& p : g_all.places) if (std::strcmp(p.name, "The Slip Tavern") == 0) return false; return true; }()) g_city.addSolids(g_play.solids);
    g_city.standTops(g_tops);
    g_water.init();
    Shore shore;
    NewYork::setShore(shore);
    g_water.setShore(shore);
    g_water.update(1 / 60.0f, Vec3(900, 5, 0));
    lap("the district is built");
    pier(); courts(); timetables(); flight(); lap("flown"); excursion(); riders(); lap("ridden"); boats(); cost();
    lap("done");
    if (argc > 1 && !std::strcmp(argv[1], "look")) pictures();
    std::printf("%d failed\n", g_failed);
    return g_failed ? 1 : 0;
}
