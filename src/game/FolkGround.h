// =============================================================================
//  FolkGround.h - one hall of the district, as somebody on foot has it.
//
//  Cut into small squares: how high the floor is, whether a body fits over it, how
//  far off the nearest thing is that one would bump into or fall from. Made out of
//  the solids and of the drawn triangles too, because plenty of chairs and plants
//  are drawn and have no solid. Used once, while the folk are being placed; what is
//  kept afterwards is only the ways and the places found on it.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "../world/NewYork.h"
#include "../world/StandTops.h"

namespace pm {

// A way to walk: a line with the free room beside it. It stays on the flat plan it was found
// on: over a hill the heights here are those over the ground, see FolkPlan.h.
struct FolkNode { Vec3 p; float left = 0.0f, right = 0.0f; };       // how far one can step aside
struct FolkWay {
    std::vector<FolkNode> at;                                       // half a metre apart
    float long_ = 0.0f;
    bool  level = true;                                             // no step anywhere on it
    bool  ring = false;                                             // the last node is the first again
    // Over a road, from `a` to `b` metres along, when the light says so.
    struct Gate { float a, b; int crossing; };
    std::vector<Gate> gates;
    // The place `s` metres along it, the way it runs there, the room beside it.
    FolkNode spot(float s, Vec3* dir = nullptr) const;
};

// A drawn triangle, for what the solids leave out.
struct FolkTri { Vec3 a, b, c; float up = 0.0f; bool paved = false; };

struct FolkChair {
    Vec3  at;                      // the floor under the hips
    float yaw = 0.0f;
    float seat = 0.46f;            // over the floor
    float table = 0.0f, tableAt = 0.0f;
    bool  back = false;            // something to lean against
};

class FolkGround {
public:
    static constexpr float kBody = 0.27f;                           // half a body, shoulders turned a little
    static constexpr float kRise = 0.21f;                           // one step of a stair

    // `floor`: about where the feet are. Whatever is 4 m over it is of no interest.
    void lay(const Vec3& lo, const Vec3& hi, float floor, float cell, const std::vector<NewYork::Solid>& solids,
             const std::vector<FolkTri>& tris, const StandTops& tops);
    // Nobody goes in here: before the floods.
    void shut(const Vec3& lo, const Vec3& hi);
    // Everywhere one can walk to from here, over what is walkable already.
    int  flood(const Vec3& from);
    // Whatever large pieces of floor nobody named a way to.
    void floodRest(float atLeast);
    // Distances, once the floods are done.
    void measure();

    float area() const { return m_cell * m_cell * (float)m_count; }
    bool  floorAt(float x, float z, float& y) const;                // false where nobody can walk
    float clear(float x, float z) const;                            // to the nearest thing, from the middle of a body; < 0: not walkable
    bool  paved(float x, float z) const { const int c = cellAt(x, z); return c >= 0 && m_paved[(size_t)c]; }
    bool  anyPaved() const { return m_anyPaved; }
    // The nearest place with so much room round it, no further than `within`.
    bool  settle(Vec3& p, float room, float within) const;
    // The way to the nearest thing standing there, or to the nearest drop: a unit direction.
    bool  towards(const Vec3& p, float reach, bool drop, Vec3& dir, float& dist) const;
    // A flat wall behind somebody: how far from p along `dir` a tall solid's face is, 1e9 for none.
    float wall(const Vec3& p, const Vec3& dir) const;
    // A free place, any, by a number; false when there is none with that much room.
    bool  pick(uint32_t n, float room, float most, Vec3& p) const;

    bool  way(const Vec3& from, const Vec3& to, FolkWay& out) const;

    // Somewhere to sit near `p`, facing `yaw`, as it is drawn; and the seats like it round about.
    int   chairs(const Vec3& p, float yaw, std::vector<FolkChair>& out, int most) const;
    // Benches nobody named a place at, all over the hall.
    int   strays(std::vector<FolkChair>& out, int most) const;
    // A counter or a stove before somebody who stands: how high, how far.
    bool  counter(const Vec3& p, float yaw, float& high, float& at) const;

private:
    struct Relief;
    // The seat whose front edge is behind `from`, for somebody who would face `yaw`.
    bool seat(const Relief& map, const Vec3& from, float yaw, float reach, FolkChair& c) const;
    static bool taken(const std::vector<FolkChair>& all, const Vec3& p);
    int  cellAt(float x, float z) const {
        const int cx = (int)std::floor((x - m_lo.x) / m_cell), cz = (int)std::floor((z - m_lo.z) / m_cell);
        return cx < 0 || cz < 0 || cx >= m_w || cz >= m_h ? -1 : cz * m_w + cx;
    }
    Vec3 middle(int c) const { return Vec3(m_lo.x + m_cell * ((float)(c % m_w) + 0.5f), m_y[(size_t)c], m_lo.z + m_cell * ((float)(c / m_w) + 0.5f)); }
    void fill(int cx, int cz, float y0, float y1);
    bool body(int c, float y) const;
    bool onFloor(const Vec3& p, float slack) const;                 // by the boxes themselves, not by the squares
    bool line(const Vec3& a, const Vec3& b, float room) const;

    Vec3  m_lo, m_hi;
    float m_floor = 0.0f, m_base = 0.0f, m_cell = 0.2f;
    int   m_w = 0, m_h = 0, m_count = 0;
    bool  m_anyPaved = false;
    std::vector<uint32_t> m_full;                                   // a bit for each 15 cm of height
    std::vector<float>    m_y, m_clear;
    std::vector<uint8_t>  m_seen, m_drop, m_paved;
    std::vector<int>      m_free;                                   // walkable, in the order found
    std::vector<NewYork::Solid> m_solids;
    const std::vector<FolkTri>* m_tris = nullptr;
    std::vector<std::vector<int>> m_bin;                            // triangles by 2 m squares
    int   m_bw = 0, m_bh = 0;
    const StandTops* m_tops = nullptr;
};

} // namespace pm
