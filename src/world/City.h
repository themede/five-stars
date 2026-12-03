// =============================================================================
//  City.h - one authored district on the road graph the rest of the town
//           already drives on.
//
//  The engine never had a second map format. A city is still RoadNet nodes
//  and links, the same Prop boxes the yard already uses, and a lawn the
//  Ground module can classify as grass. What this file adds is the LAYOUT:
//  which streets exist, which block is a park, where a body starts.
//
//  Greenwich Village is the one district. Washington Square Park is the
//  point of it: a hole in the graph, a stone walk, an arch on the north
//  rim, a fountain in the middle. Buildings facing the square are stacked
//  boxes (stoop, cornice, windows) because that is the only static
//  primitive the renderer has - the silhouette is authored, not a single
//  tinted cube.
// =============================================================================
#pragma once
#include <vector>
#include "../core/Math.h"
#include "../weapon/WeaponTypes.h"

namespace pm {

class RoadNet;
class Ground;

struct CityBox {
    Vec3    center;
    Vec3    half;
    Vec3    tint = Vec3(1.0f, 1.0f, 1.0f);
    Surface surface = Surface::Concrete;
    float   yaw = 0.0f;            // radians about Y; collision stays AABB
    int     building = -1;         // index into buildings(); -1 = street furniture
};

// What a run of boxes adds up to. The boxes stay the collision and the fallback
// picture; Facades reads this and draws a house in their place.
enum class CityBuildingKind : int { House = 0, Institution, Church };

struct CityBuilding {
    CityBuildingKind kind = CityBuildingKind::House;
    Vec3 center;                   // of the main mass, whatever stands in front of it
    Vec3 half;
    Vec3 out = Vec3(0, 0, 1);      // the street side, axis aligned
    int  variant = 0;
    bool detail = false;           // has rails, a cellar box, an escape, a shop
};

enum class CityPlantKind : int { Grass = 0, Hedge, Sapling };

struct CityPlant {
    CityPlantKind kind = CityPlantKind::Sapling;
    Vec3  pos;
    float yaw = 0.0f;
    float height = 0.0f;           // 0 = Vegetation picks
    float radius = 0.0f;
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

    void installRoads(RoadNet& net) const;
    void installLawns(Ground& ground) const;
    void installPaths(Ground& ground) const;

    const char* districtName() const { return "Greenwich Village"; }
    const char* parkName() const     { return "Washington Square Park"; }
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
    const std::vector<CityBuilding>& buildings() const { return m_buildings; }
    const std::vector<CityLamp>&  lamps()  const { return m_lamps; }
    const std::vector<CityPlant>& plants() const { return m_plants; }

private:
    enum Face { North = 0, South, East, West };

    struct Rect { float x0, z0, x1, z1; };

    void addBox(const Vec3& center, const Vec3& half, const Vec3& tint, Surface s,
                float yaw = 0.0f);
    void beginBuilding(CityBuildingKind kind, const Vec3& center, const Vec3& half,
                       const Vec3& out, int variant, bool detail);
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
    void addLampPost(const Vec3& at, const Vec3& color);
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
    std::vector<CityBuilding> m_buildings;
    int  m_building = -1;          // the one addBox() is adding to
    std::vector<CityLamp>  m_lamps;
    std::vector<CityPlant> m_plants;
    std::vector<Rect>      m_paths;
};

} // namespace pm
