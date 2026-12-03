// =============================================================================
//  Fire.h - ignition, spread, and what the weather does to a flame.
//
//  Weather already knows rain, wetness and wind. Vegetation is fuel that
//  does not yet burn. A grenade, a crash and a stove all wanted the same
//  missing number: does this patch catch, and where does the flame go next.
//
//  This is a local field, not a whole-map sim. A grid of cells holds a
//  FuelKind, how much of it is left, how wet it is, and whether it is on
//  fire. Heat leaks to the four neighbours; the wind makes the downwind
//  face take more; rain and a wet load raise the ignition point and eat
//  the flame. When the load is gone the cell is ash and stays out.
//
//  Nothing here draws, and nothing here owns Weather. The game feeds
//  wetness / rain / wind in and reads heatAt() back for light, damage
//  and a startle. A headless test is the same loop without D3D.
//
//  Units: metres, seconds, 0..1 fractions. Same LH coords as the rest.
// =============================================================================
#pragma once
#include <vector>
#include "../core/Math.h"

namespace pm {

enum class FuelKind : int {
    None = 0,
    Grass,     // fast, weak, dies in a shower
    Brush,
    Wood,      // slow to catch, long and hot
    Cloth,
    Petrol,    // a puddle: ignites from a spark
    Count
};

const char* fuelName(FuelKind k);

// What a kind of fuel does, dry, in still air. Wetness and wind are
// layered on by the field, the same way Ground leaves ice to Weather.
struct FuelSpec {
    float ignite = 0.55f;   // heat 0..1 that lights a dry cell
    float burn   = 0.80f;   // load consumed per second at full flame
    float spread = 1.00f;   // heat pushed to a neighbour per second
    float heat   = 0.80f;   // how hot a full flame reads at the cell
    float rain   = 1.00f;   // how fast rain eats this flame
};

FuelSpec fuelSpec(FuelKind k);

struct FireCell {
    FuelKind kind = FuelKind::None;
    float load  = 0.0f;     // 0..1 remaining
    float wet   = 0.0f;     // 0..1, from weather or a puddle
    float heat  = 0.0f;     // 0..1, the ignition progress
    float flame = 0.0f;     // 0..1, how much is actually burning
    bool  lit   = false;
};

struct FireSettings {
    float rainKill   = 1.55f;   // flame lost per second at rain = 1
    float heatCool   = 0.85f;   // heat decay per second when nothing feeds it
    float windCarry  = 0.14f;   // extra spread per (m/s) of downwind
    float wetIgnite  = 2.50f;   // ignite threshold *= 1 + wet * this
    float wetSpread  = 0.82f;   // incoming heat *= 1 - wet * this
    float flameRise  = 4.5f;    // how fast a new flame climbs to 1
};

// One sample a damage, light or AI system can read without walking the grid.
struct FireSample {
    float heat  = 0.0f;     // 0..1
    float flame = 0.0f;
    FuelKind kind = FuelKind::None;
    bool  lit = false;
};

class FireField {
public:
    void init(int nx, int nz, float cellMetres, const Vec3& origin);

    void clear();
    void fill(FuelKind k, float load = 1.0f, float wet = 0.0f);
    void setFuel(int x, int z, FuelKind k, float load = 1.0f, float wet = 0.0f);
    void setFuelAt(const Vec3& p, FuelKind k, float load = 1.0f, float wet = 0.0f);
    // A puddle, a splash, a leaking tank. Overwrites whatever was there.
    void setFuelDisk(const Vec3& p, float radius, FuelKind k,
                     float load = 1.0f, float wet = 0.0f);

    // Slide the window. Cells that are still hot keep their world position;
    // everything else is empty for the caller to seed again.
    void reseat(const Vec3& origin);

    // A spark. Heat 1 lights dry grass and petrol; wood still needs a moment.
    void ignite(int x, int z, float heat = 1.0f);
    void igniteAt(const Vec3& p, float radius, float heat = 1.0f);

    // What the weather already computed. Call before update().
    void setWetness(float w);
    void setRain(float r);
    void setWind(const Vec3& metresPerSec);

    void update(float dt);

    bool inBounds(int x, int z) const;
    bool worldToCell(const Vec3& p, int& x, int& z) const;
    Vec3 cellCenter(int x, int z) const;

    const FireCell& cell(int x, int z) const;
    FireCell& cell(int x, int z);

    FireSample sample(const Vec3& p) const;
    float heatAt(const Vec3& p) const { return sample(p).heat; }
    float flameAt(const Vec3& p) const { return sample(p).flame; }

    int   burningCount() const;
    float totalFlame() const;
    float totalLoad() const;

    int   nx() const { return m_nx; }
    int   nz() const { return m_nz; }
    float cellSize() const { return m_cell; }
    const Vec3& origin() const { return m_origin; }

    FireSettings settings;
    float wetness() const { return m_wet; }
    float rain() const { return m_rain; }
    Vec3  wind() const { return m_wind; }

private:
    int index(int x, int z) const { return z * m_nx + x; }

    int   m_nx = 0, m_nz = 0;
    float m_cell = 1.0f;
    Vec3  m_origin;
    std::vector<FireCell> m_cells;
    std::vector<float>    m_heatIn;
    float m_wet = 0.0f;
    float m_rain = 0.0f;
    Vec3  m_wind;
    FireCell m_empty;
};

} // namespace pm
