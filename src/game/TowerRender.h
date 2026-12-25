// =============================================================================
//  TowerRender.h - the storeys that are there, on the card.
//
//  A storey comes as a dozen patches (TowerStore makes them on its thread) and goes up a
//  few in a frame. Drawn is the storey the eye is on; of its neighbours the stair wells,
//  as far as one looks up and down them. Doors and lifts are drawn one by one from a
//  model each: only those near enough to be seen moving.
// =============================================================================
#pragma once
#include <vector>
#include "../world/NewYorkRender.h"
#include "../world/NyTowerMoving.h"
#include "TowerLifts.h"
#include "TowerStore.h"

namespace pm {

struct TowerDraw {                           // what to show, from the director
    const TowerStore* store = nullptr;
    const TowerLifts* lifts = nullptr;       // of the tower the player is in or at
    int   tower = -1, storey = -1;           // where the eye is; -1: outside
    int   next = -1;                         // the storey the player's lift is going to: it has to be there when the doors open
    bool  stair = false;                     // the eye is in a stair well
    bool  rough = false;                     // a building site: iron with rust on it
    bool  lit = true;                        // the current is on
    struct Flame { Vec3 pos; float size; };
    std::vector<Flame> flames;
    double seconds = 0;
    struct Cradle { Vec3 at, out; };                            // the window cleaners', and the way they face when they turn from the wall
    std::vector<Cradle> cradles;
    float emergency = 0;                     // 0..1: red lamps over the doors
};

class TowerRender {
public:
    ~TowerRender() { release(); }
    void create(const NyTiles& tiles) { m_tiles = tiles; }
    void release();
    void update(Renderer& gfx, const TowerDraw& d, const Vec3& eye, bool all);
    void draw(Renderer& gfx, bool depthOnly, const Vec3& eye);
    // Whether a storey is on the card: a lift does not open onto one that is not.
    bool ready(int tower, int storey) const;
    struct Stats { int storeys = 0, draws = 0; size_t tris = 0, bytes = 0; };
    const Stats& stats() const { return m_stats; }
private:
    static constexpr int kPaint = (int)NySkin::Count, kGlass = kPaint + 1, kGlow = kPaint + 2, kMeshes = kPaint + 3;
    struct Up { GpuMesh mesh[kMeshes]; Vec3 lo, hi; bool well = false; size_t bytes = 0; };
    struct Floor { uint32_t id = 0; int tower = 0, number = 0; bool kept = false, whole = false; size_t sent = 0; std::vector<uint8_t> done; std::vector<Up> up; std::vector<GpuMesh> text; };
    struct One { const GpuMesh* mesh; Mat4 at; int slot; };     // something that moves, for this frame
    size_t send(Renderer& gfx, Up& u, const NyPart& p);
    void   drop(Floor& f);
    void   put(const Up& u, const Mat4& at);
    NyTiles m_tiles;
    TowerDraw m_show;
    std::vector<Floor> m_floors;
    Up   m_leaf[(int)TowerDoorLook::Count][2], m_cab, m_slide[2], m_shut, m_flame, m_cradle;
    int  m_cabKind = -1, m_shutOf = -1;
    bool m_leaves = false, m_shutOn = false;
    std::vector<One> m_ones;
    Stats m_stats;
};

} // namespace pm
