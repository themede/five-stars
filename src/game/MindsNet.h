// =============================================================================
//  MindsNet.h - the ground people walk on, as they have it in their heads.
//
//  Straight stretches of pavement between the corners of the blocks, the crossings
//  from kerb to kerb, the paths of the park, the walk by the river. Every metre of a
//  stretch knows how far one can step aside there before a hydrant, a stoop or the
//  kerb: the posts and boxes of the district are felt out once, at the start.
//
//  The way to a corner is asked for again and again, so what is kept is not ways but
//  fields: how far every corner is from the one somebody wants to get to. A way is then
//  read off downhill. A field costs a tenth of a millisecond, the way a few microseconds.
//
//  Metres; the ground is y = 0. This is the flat plan, on a hill too: Minds puts who walks
//  on it at their true height when it shows them (mindReal), and nothing in here is lifted.
// =============================================================================
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include "../core/Math.h"
#include "../world/LandHeight.h"

namespace pm {

class NewYork;
class RoadNet;
class StandTops;
class WalkNet;

inline float mindEase(float a, float b, float x) { const float u = clampf((x - a) / std::max(b - a, 1e-4f), 0.0f, 1.0f); return u * u * (3.0f - 2.0f * u); }

// relief: from the world to the plan and back. Underground nothing is lifted.
inline Vec3 mindPlan(Vec3 p) { if (p.y > -0.6f) p.y -= Land::floorAt(p.x, p.z); return p; }
inline Vec3 mindReal(Vec3 p) { if (p.y > -0.6f) p.y += Land::floorAt(p.x, p.z); return p; }

struct MindRoom { float left = 0.0f, right = 0.0f; };         // how far a body's middle may be off the line; left + right < 0: shut

enum class MindGround : uint8_t { Pavement = 0, Crossing, Path, Joint };

// From corner `a` to corner `b`, dead straight. A crossing begins and ends a few paces from
// its corners: it lies where the bars are painted.
struct MindStrip {
    int   a = -1, b = -1;
    Vec3  from, dir, right;                                   // right: of somebody who goes from a to b
    float long_ = 0.0f, step = 1.0f;
    std::vector<MindRoom> room;                               // every `step` metres, both ends in
    MindGround kind = MindGround::Pavement;
    int   block = -1;                                         // numbers of MindsNet::blocks()
    float in = 0.0f;                                          // the houses: 1 on the right, -1 on the left, 0 none
    float busy = 0.6f;                                        // how many people it draws, 0..1
    bool  avenue = false;
    // A crossing: the light it goes by, and the part of it that is road.
    int   crossing = -1;
    float road0 = 0.0f, road1 = 0.0f;
    Vec3 at(float s, float side = 0.0f) const { return from + dir * s + right * side; }
    MindRoom roomAt(float s) const {
        if (room.empty()) return MindRoom();
        const float u = clampf(s / step, 0.0f, (float)(room.size() - 1));
        const size_t i = (size_t)u, k = i + 1 < room.size() ? i + 1 : i;
        const float t = u - (float)i;
        return { lerpf(room[i].left, room[k].left, t), lerpf(room[i].right, room[k].right, t) };
    }
};
struct MindCorner { Vec3 at; std::vector<int> strips; int block = -1; int piece = -1; };          // corners of one piece can reach each other

// One stretch of a way, walked from s0 to s1; s0 > s1: from b towards a.
struct MindLeg { int strip = -1; float s0 = 0.0f, s1 = 0.0f; };
struct MindSpotOn { int strip = -1; float s = 0.0f, side = 0.0f; bool good() const { return strip >= 0; } };

class MindsNet {
public:
    static constexpr float kBody = 0.27f;                     // half a body, shoulders turned a little

    void build(const NewYork& city, const StandTops& tops, const WalkNet& walk, const RoadNet& roads);

    const std::vector<MindStrip>&  strips() const { return m_strips; }
    const std::vector<MindCorner>& corners() const { return m_corners; }
    const MindStrip& strip(int i) const { return m_strips[(size_t)i]; }
    int   piece(int strip_) const { return m_corners[(size_t)strip(strip_).a].piece; }
    float pieceLong(int p) const { return p < 0 ? 0.0f : m_pieces[(size_t)p]; }       // metres of ground in it

    // The stretch somebody at p is on, no further than `within` from its free part.
    MindSpotOn locate(const Vec3& p, float within = 6.0f, bool crossings = false) const;
    // Stretches with a part closer than `radius`.
    void near_(const Vec3& p, float radius, std::vector<int>& out) const;

    // The way from one place to another. `whim` 0: the shortest; else a number of the
    // walker's own, who takes one of the ways that are about as short.
    // False when there is none.
    bool  route(const MindSpotOn& from, const MindSpotOn& to, uint32_t whim, std::vector<MindLeg>& out) const;
    float distance(const MindSpotOn& from, const MindSpotOn& to) const;               // 1e9: no way
    // Round about: a walk of about `metres` that comes back to where it began.
    bool  loop(const MindSpotOn& from, float metres, uint32_t seed, std::vector<MindLeg>& out) const;
    static float longOf(const std::vector<MindLeg>& way) { float l = 0; for (const MindLeg& g : way) l += std::fabs(g.s1 - g.s0); return l; }
    // Where one is after so many metres of it.
    Vec3  along(const std::vector<MindLeg>& way, float metres, Vec3* dir = nullptr, int* leg = nullptr) const;

    // ---- what stands in the way ----
    struct Box { float x0, z0, x1, z1, y0, y1; };
    // Everything at the height of a body near p: a tall thing or one to stumble over.
    template <class F> void boxesAt(const Vec3& p, F f) const {
        for (const Area& a : m_areas) {
            const int x = (int)std::floor((p.x - a.x0) * 0.25f), z = (int)std::floor((p.z - a.z0) * 0.25f);
            if (x < 0 || z < 0 || x >= a.w || z >= a.h) continue;
            const size_t c = a.first + (size_t)(z * a.w + x);
            for (uint32_t i = m_begin[c]; i < m_begin[c + 1]; ++i) if (!f(m_boxes[m_list[i]])) return;
            return;
        }
    }
    bool  free(const Vec3& p, float r) const;                 // room for a body this wide
    bool  freeLine(const Vec3& a, const Vec3& b, float r) const;
    // Out of whatever p is in by the shortest way. True when it had to move.
    bool  push(Vec3& p, float r) const;
    // On some block's paving, by `in` metres at least.
    bool  paved(const Vec3& p, float in = 0.0f) const;
    int   blockAt(const Vec3& p) const;
    struct Paved { float x0, z0, x1, z1, hx0, hz0, hx1, hz1; int zone; bool kings; };       // kerbs, then building lines
    const std::vector<Paved>& blocks() const { return m_blocks; }
    const StandTops* tops() const { return m_tops; }

    struct Stats { int fields = 0, asked = 0; } mutable stats;

private:
    struct Area { float x0, z0; int w, h; size_t first; };
    struct Field { int to = -1; uint32_t used = 0; std::vector<float> far_; };
    int   corner(const Vec3& p, int block, float merge = 0.6f);
    void  gather(const NewYork& city);
    void  side(int block, const Vec3& a, const Vec3& b, float toRight, float toLeft, float in, MindGround kind, float busy);
    MindRoom feel(const Vec3& p, const Vec3& r, float lo, float hi) const;
    void  ring(int block);
    void  park(const NewYork& city);
    void  river();
    void  hang();
    void  joints();
    void  crossings(const WalkNet& walk, const RoadNet& roads);
    int   cornerNear(const Vec3& p, float reach, int notBlock);
    int   split(int strip, float s);
    void  pieces();
    void  index();
    float cost(const MindStrip& s) const { return s.kind == MindGround::Crossing ? s.long_ + 11.0f : s.long_; }
    const std::vector<float>& field(int corner) const;
    void  add(MindStrip s) { m_corners[(size_t)s.a].strips.push_back((int)m_strips.size()); m_corners[(size_t)s.b].strips.push_back((int)m_strips.size()); m_strips.push_back(std::move(s)); }

    std::vector<MindStrip>  m_strips;
    std::vector<MindCorner> m_corners;
    std::vector<float>      m_pieces;
    std::vector<Paved>      m_blocks;
    std::vector<Area>       m_areas;
    std::vector<Box>        m_boxes;
    std::vector<uint32_t>   m_begin, m_list;
    std::vector<std::vector<int>> m_cells;                    // strips by 32 m squares, hashed
    const StandTops* m_tops = nullptr;
    mutable std::vector<Field> m_fields;
    mutable uint32_t m_clock = 0;
};

} // namespace pm
