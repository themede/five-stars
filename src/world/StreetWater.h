// =============================================================================
//  StreetWater.h - the water that stands in the street.
//
//  Weather knows how much rain falls and one number for "how wet". This is
//  WHERE that water is: a depth for every quarter of a metre around the
//  camera. The shaders draw puddles from it and the tyres and shoes feel the
//  same puddles, so nothing ever splashes where there is no water to see.
//
//  depth = capacity * max(0, fill - bed) + disturbance
//    fill .......... 0..1, how far the hollows are filled: rain raises it, sun
//                    and wind take it down again
//    bed ........... 0..1, how high the point lies among its neighbours: fixed
//                    in the world, the same puddle comes back in every shower
//    capacity ...... millimetres when full: the gutter is deep, a kerb is not
//    disturbance ... what a wheel or a foot has pushed aside. It flows back
//                    from the water around it and no water is made or lost.
//    slope ......... on a hill (LandHeight.h) the capacity shrinks to a film and a
//                    stream in the gutter, and grows at the foot
//
//  Who does what:
//    cars, people ... depth(), film(), then push(): water leaves the place and
//                     a WaterHit is recorded with the litres that were thrown
//    fx, sound ...... hits() once a frame, after everybody has pushed
//    shaders ........ streetWaterMM() in common.hlsli (t20)
//
//  Order in a frame: update() -> everybody pushes -> hits() read -> upload().
//  Units: metres, seconds, millimetres of water, litres.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "../core/Math.h"

namespace pm {

namespace gpu { class Device; class Texture; }
class RoadNet;
class Ground;

enum class WaterHitKind : uint8_t { Tyre = 0, Foot, Body, Drip };

// Water thrown up this frame.
struct WaterHit {
    Vec3  pos;                 // on the surface
    Vec3  vel;                 // of what hit it, m/s
    float width  = 0.1f;       // metres across
    float depth  = 0.0f;       // mm it was standing in
    float litres = 0.0f;       // thrown, not merely shoved aside
    WaterHitKind kind = WaterHitKind::Foot;
    int   who = -1;            // an entity, if the caller has one
};

struct StreetWaterSettings {
    float fillSpeed = 1.0f;    // the clock of the hollows; puddles in a minute, not in an hour
    float drySeconds = 260.0f; // from brim to nothing in still 20 C air
    float maxMM = 64.0f;       // the deepest the texture can say
};

class StreetWater {
public:
    static constexpr int   kN = 384;          // cells a side
    static constexpr float kCell = 0.25f;     // metres
    static constexpr float kHalf = kN * kCell * 0.5f;

    // Both may be null: then everything is open dirt.
    void init(const RoadNet* roads, const Ground* ground, uint32_t seed = 0x9E11u);

    // rainMMH from Weather::rainRate(), temperature in C, wind in m/s.
    // `melt` 0..1 is thaw feeding the hollows without any rain.
    void update(float dt, const Vec3& focus, float rainMMH, float temperature, float wind);

    // Puts the hollows in the state this rain would have led to.
    void settle(float rainMMH);
    void  setFill(float f) { m_fill = saturate(f); m_dirty = true; }
    float fill() const { return m_fill; }

    // ---- questions ----
    float depthMM(float x, float z) const;            // bilinear; 0 outside the window
    float depth(float x, float z) const { return depthMM(x, z) * 0.001f; }   // metres
    bool  covers(float x, float z) const;             // inside the window
    // Mean over a patch, for a tyre: one cell is wider than the tread but a
    // wheel at speed crosses several in a step.
    float depthAlongMM(const Vec3& a, const Vec3& b) const;

    // ---- pushing ----
    // Something `width` wide went through from a to b at `vel`. Water goes to
    // the sides, the fast part of it into the air. Returns the litres thrown.
    float push(const Vec3& a, const Vec3& b, const Vec3& vel, float width,
               WaterHitKind kind, int who = -1);

    const std::vector<WaterHit>& hits() const { return m_hits; }

    // ---- drawing ----
    bool  createTexture(gpu::Device* dev);
    void  release();
    void  upload();
    gpu::Texture* texture() const { return m_tex; }
    // For cbuffer CBWeather: x 1 / window size, y half window (0 = no field),
    // z focus x, w focus z.
    void  constants(float out[4]) const;

    double totalLitres() const;                       // for tests and the panel
    StreetWaterSettings settings;

private:
    // bed 0..255, capacity mm * 4, how fast it runs off a slope 0..255
    struct Site { uint8_t bed = 0, cap = 0, run = 0; };
    Site  siteAt(int i, int j) const;
    void  scroll(int ci, int cj, bool all);
    float cellMM(int o) const;
    static int wrap(int i) { return ((i % kN) + kN) % kN; }
    static int at(int i, int j) { return wrap(j) * kN + wrap(i); }
    bool  inside(int i, int j) const {
        return i >= m_i0 && j >= m_j0 && i < m_i0 + kN && j < m_j0 + kN;
    }

    const RoadNet* m_roads = nullptr;
    const Ground*  m_ground = nullptr;
    uint32_t m_seed = 1;
    std::vector<int> m_near;                          // links that reach the strip being filled
    std::vector<Site>  m_site;
    std::vector<uint8_t> m_kind;                      // Surface of each cell
    std::vector<float> m_push, m_next;                // disturbance, mm
    std::vector<uint8_t> m_bytes;                     // rg: sqrt depth, stir
    std::vector<uint8_t> m_stir;                      // 255 = just been through
    std::vector<WaterHit> m_hits;
    int   m_i0 = 0, m_j0 = 0;                         // world cell of the window's corner
    int   m_ai = 0, m_aj = 0, m_bi = -1, m_bj = -1;   // cells that are disturbed
    bool  m_ready = false, m_dirty = true;
    float m_fill = 0.0f, m_acc = 0.0f, m_stirAcc = 0.0f;
    Vec3  m_focus;
    gpu::Device*  m_dev = nullptr;
    gpu::Texture* m_tex = nullptr;
};

} // namespace pm
