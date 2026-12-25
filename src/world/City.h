// =============================================================================
//  City.h - authored districts on the road graph the rest of the town
//           already drives on.
//
//  The engine never had a second map format. A city is still RoadNet nodes
//  and links, the same Prop boxes the yard already uses, and a lawn the
//  Ground module can classify as grass. What this file adds is the LAYOUT:
//  which streets exist, which block is a park, where a body starts.
//
//  City.cpp authors Greenwich Village, TimesSquare.cpp the Theatre District.
// =============================================================================
#pragma once
#include <vector>
#include "../core/Math.h"
#include "../weapon/WeaponTypes.h"
#include "TreeSpecies.h"

namespace pm {

class RoadNet;
class Ground;
class WalkNet;

struct CityBox {
    Vec3    center;
    Vec3    half;
    Vec3    tint = Vec3(1.0f, 1.0f, 1.0f);
    Surface surface = Surface::Concrete;
    float   yaw = 0.0f;            // radians about Y; collision stays AABB
    bool    batched = false;       // collision proxy, detailed by CityRender
    bool    tread = false;         // walkable top, registered with Ground
};

struct CityScreen {
    static constexpr int sheets = 3, posters = sheets*4;
    Vec3 center, normal;           // outward-facing plane in world space
    float width, height;
    int variant;

    // Change one group every five seconds. The light cast on the street
    // follows the same schedule as the poster on the wall.
    static int activePoster(int id, float seconds) {
        const int slot = id/4;
        const int phase = (int(seconds/5.f)+slot)/sheets;
        return (id+4*phase)%posters;
    }
};

// Street-level sets share a local frame and one collision footprint per set.
enum class FixtureKind {
    Bench, Cafe, Cart, Newsstand, BikeRack, Hydrant, Bin, Mailbox,
    Signpost, Subway, Bollard, TreeBed, Grate, Manhole, WaterTower, Flowers
};

struct CityFixture {
    FixtureKind kind;
    Vec3 base, out;
    int variant;
};

// Grass and stone edging share the exact limits of a rectangular garden bed.
struct GardenPlot { Vec3 center, half; };

struct CityFacade {
    enum Kind { Brownstone, Campus, Tower, DuffyLot };
    Vec3 center, half, out;        // primary wall and street-facing normal
    int variant;
    bool detail;
    Kind kind = Brownstone;
};

enum class CityPlantKind : int { Grass = 0, Hedge, Sapling };

struct CityPlant {
    CityPlantKind kind = CityPlantKind::Sapling;
    Vec3  pos;
    float yaw = 0.0f;
    float height = 0.0f;           // 0 = Vegetation picks
    float radius = 0.0f;
    bool plantedBed = false;
    TreeSpecies species = TreeSpecies::Auto;
    bool treeGrate = false;
};

struct CityLamp {
    Vec3  pos;
    Vec3  color = Vec3(1.00f, 0.78f, 0.52f);
    float intensity = 180.0f;
    float range = 20.0f;
    float outerDeg = 58.0f;
    float fixture = 22.0f;
};

struct CityPad {
    Vec3  pos;
    float yaw = 0.0f;
};

class City {
public:
    void buildGreenwichVillage();
    void buildTimesSquare(bool surveyed = true);
    void connectPlazas(WalkNet& walk) const;

    void installRoads(RoadNet& net) const;
    void installLawns(Ground& ground) const;
    void installPaths(Ground& ground) const;

    const char* districtName() const { return m_plan.name; }
    const char* parkName() const     { return m_plan.landmark; }
    // Nearest readable name for a body: the park, a street, or the district.
    const char* placeName(const Vec3& p) const;

    Vec3    spawn() const    { return m_spawn; }
    float   spawnYaw() const { return m_spawnYaw; }
    Vec3    hospital() const { return m_hospital; }
    Vec3    fountain() const { return m_fountain; }
    Vec3    arch() const     { return m_arch; }
    CityPad carPad() const   { return m_car; }

    bool inPark(const Vec3& p) const;
    bool onPath(const Vec3& p) const;

    const std::vector<CityBox>&   boxes()  const { return m_boxes; }
    const std::vector<CityFacade>& facades() const { return m_facades; }
    const std::vector<CityScreen>& screens() const { return m_screens; }
    const std::vector<CityFixture>& fixtures() const { return m_fixtures; }
    const std::vector<GardenPlot>& gardenPlots() const { return m_gardenPlots; }
    bool hasParkArch() const { return m_hasParkArch; }
    const std::vector<CityLamp>&  lamps()  const { return m_lamps; }
    const std::vector<CityPlant>& plants() const { return m_plants; }

private:
    enum Face { North = 0, South, East, West };

    struct Rect { float x0, z0, x1, z1; };

    // A district may supply its own graph and names. Keep the Village usable
    // by standalone physics tests that do not link any other districts.
    struct DistrictPlan {
        const char* name = "Greenwich Village";
        const char* landmark = "Washington Square Park";
        void (*roads)(RoadNet&) = nullptr;
        const char* (*place)(const Vec3&) = nullptr;
    } m_plan;

    void addBox(const Vec3& center, const Vec3& half, const Vec3& tint, Surface s,
                float yaw = 0.0f);
    void addBrownstone(float x, float z, float hx, float hy, float hz,
                       int variant, Face face, bool detail);
    void addNyuBlock(float x, float z);
    void addChurch(float x, float z);
    void addParkFurniture();
    void addParkFence();
    void addStreetWalls();
    void addStreetFurniture();
    void addParkLamps();
    void addParkPlants();
    void addStreetTree(float x, float z, TreeSpecies species, int seed);
    void addLampPost(const Vec3& at, const Vec3& color);
    void batchFrom(std::size_t first);
    void addPathRect(float x0, float z0, float x1, float z1);
    void addPathStrip(float x0, float z0, float x1, float z1, float half);
    void addPathRing(float cx, float cz, float r, float half, int n);

    Vec3    m_spawn;
    float   m_spawnYaw = 0.0f;
    Vec3    m_hospital;
    Vec3    m_fountain;
    Vec3    m_arch;
    CityPad m_car;
    float   m_lawnX0 = 0.0f, m_lawnZ0 = 0.0f, m_lawnX1 = 0.0f, m_lawnZ1 = 0.0f;

    std::vector<CityBox>   m_boxes;
    std::vector<CityFacade> m_facades;
    std::vector<CityScreen> m_screens;
    std::vector<CityFixture> m_fixtures;
    std::vector<GardenPlot> m_gardenPlots;
    bool m_hasParkArch = false;
    std::vector<CityLamp>  m_lamps;
    std::vector<CityPlant> m_plants;
    std::vector<Rect>      m_paths;
};

} // namespace pm
