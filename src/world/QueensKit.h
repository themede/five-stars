// =============================================================================
//  QueensKit.h - shared by Queens*.cpp only: the pieces the entry in Queens.cpp
//  calls, a few colours, and shapes more than one of them needs.
//
//  Side, gable, hip, mat, cloth and Ride come from KingsKit.h, railings, stairs,
//  lamp posts, benches and lettering from NyHarbourKit.h. Buildings one can walk
//  into are easiest with nyciv::Works (NyCivicKit.h).
// =============================================================================
#pragma once
#include "KingsKit.h"
#include "Queens.h"
#include "Roads.h"

namespace pm {
namespace queenspart {
using namespace nykit;
using kingspart::Side; using kingspart::Ride; using kingspart::gable; using kingspart::hip; using kingspart::mat; using kingspart::cloth;
using namespace queens;

// What a piece is given: the city as built, the roads, and the borough's plan.
struct Here {
    const NewYork& city;
    const RoadNet& net;
    const Town&    town;
};

// ---- still ------------------------------------------------------------------
void bridge(const Here& h, NyDetail& out);           // QueensBridge: the trusses, the islet, the arches on land
void railway(const Here& h, NyDetail& out);          // QueensEl*: steel over Meridian Avenue, stairs and stations
void viaduct(const Here& h, NyDetail& out);          // QueensHigh: the stone one, and what people have made under it
void yard(const Here& h, NyDetail& out);             // QueensYard: tracks, sheds, the signal box
void avenue(const Here& h, NyDetail& out);           // QueensAve*: shop fronts, signs, stalls on the pavement
void market(const Here& h, NyDetail& out);           // QueensMarket*: the night market, the plaza
void eating(const Here& h, NyDetail& out);           // QueensEat*: diner, bakery, dumplings, laundry, spices
void homes(const Here& h, NyDetail& out);            // QueensHomes*: stoops, porches, drives, gardens, one house open
void worship(const Here& h, NyDetail& out);          // QueensFaith*: church, temple, mosque
void repairs(const Here& h, NyDetail& out);          // QueensRepair*: two blocks of workshops
void stores(const Here& h, NyDetail& out);           // QueensStores: docks, hoists and names on the warehouses, the tank farm
void studios(const Here& h, NyDetail& out);          // QueensStudio*: stages, a street that is only fronts
void fairground(const Here& h, NyDetail& out);       // QueensPark*: the globe, the pavilion, the lake
void graves(const Here& h, NyDetail& out);           // QueensGraves: the hill
void riverside(const Here& h, NyDetail& out);        // QueensGantry: the waterfront
void airfield(const Here& h, NyDetail& out);         // QueensAir*: terminal, apron, runway, hangars

// ---- moving -----------------------------------------------------------------
std::unique_ptr<Ride> elTrains();
std::unique_ptr<Ride> goodsTrains();                 // on the viaduct and in the yard
std::unique_ptr<Ride> marketRide();                  // lanterns, spits, smoke, a sign that turns
std::unique_ptr<Ride> workRides();                   // the car lift, a crane, the wash
std::unique_ptr<Ride> parkRides();                   // rowing boats, fountains, a model aeroplane
std::unique_ptr<Ride> planes();                      // aeroplanes, tugs, the radar

// ---- colours ----------------------------------------------------------------
const Vec3 kIron(.055f, .065f, .060f), kWhite(.70f, .69f, .65f), kPane(.055f, .068f, .085f), kGranite(.42f, .41f, .39f), kLime(.60f, .56f, .47f),
           kRust(.30f, .15f, .09f), kPitch(.115f, .115f, .12f), kSteel(.22f, .28f, .31f), kGreenSteel(.10f, .20f, .16f), kConcrete(.44f, .43f, .41f),
           kPlank(.40f, .32f, .24f), kBrickRed(.42f, .17f, .12f), kBrickBuff(.50f, .40f, .27f), kHedge(.42f, .62f, .30f), kWarm(1.0f, .78f, .48f),
               kCool(.80f, .92f, 1.0f);

// The front of a house of the plan: `at` the middle of its wall at the pavement.
struct Front : Side {
    float half, deep;                                 // half its width; front wall to back wall
    explicit Front(const House& h)
        : Side(Vec3(h.out.x > 0 ? h.at.x1 : h.out.x < 0 ? h.at.x0 : .5f * (h.at.x0 + h.at.x1), 0,
                    h.out.z > 0 ? h.at.z1 : h.out.z < 0 ? h.at.z0 : .5f * (h.at.z0 + h.at.z1)), h.out),
          half(.5f * (h.out.x != 0 ? h.at.z1 - h.at.z0 : h.at.x1 - h.at.x0)), deep(h.out.x != 0 ? h.at.x1 - h.at.x0 : h.at.z1 - h.at.z0) {}
};
// A solid in a Side's frame. Only for sides square to the world.
inline void solidAt(NyDetail& out, const Side& f, float r, float up, float o, float hr, float hu, float ho, Surface s) {
    out.solid(f.p(r, up, o), f.half(hr, hu, ho), s);
}
// The seed of a thing by where it stands, so that adding one does not change the next.
inline uint32_t seedAt(float x, float z, uint32_t salt = 0) {
    uint32_t s = (uint32_t)(int32_t)std::lround(x * 4.0f) * 73856093u ^ (uint32_t)(int32_t)std::lround(z * 4.0f) * 19349663u ^ (salt * 83492791u + 0x9E37u);
    s |= 1u;
    for (int i = 0; i < 4; ++i) rnd(s);
    return s;
}
inline bool overlaps(const NyRect& a, const NyRect& b, float gap = 0.0f) {
    return a.x0 - gap < b.x1 && b.x0 < a.x1 + gap && a.z0 - gap < b.z1 && b.z0 < a.z1 + gap;
}
// A lamp in a room: lit at noon too.
inline void roomLamp(NyDetail& out, const Vec3& at, const Vec3& col, float power, float range) {
    CityLamp l;
    l.pos = at; l.color = col; l.intensity = power; l.range = range; l.outerDeg = 78.0f; l.always = true;
    out.lamps.push_back(l);
}
inline void place(NyDetail& out, NyUse use, const Vec3& pos, const char* name, float yaw = 0.0f, int id = 0, float radius = 1.2f) {
    NyPlace p;
    p.use = use; p.pos = pos; p.yaw = yaw; p.id = id; p.radius = radius;
    std::snprintf(p.name, sizeof(p.name), "%s", name);
    out.places.push_back(p);
}
inline void room(NyDetail& out, const Vec3& lo, const Vec3& hi, const char* name, float ambient, float muffle) {
    NyRoom r;
    r.lo = lo; r.hi = hi; r.ambient = ambient; r.muffle = muffle;
    std::snprintf(r.name, sizeof(r.name), "%s", name);
    out.rooms.push_back(r);
}
} // namespace queenspart
} // namespace pm
