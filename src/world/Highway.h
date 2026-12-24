// =============================================================================
//  Highway.h - roads with something underneath them.
//
//  The rest of the world asks how high the ground is at (x, z), and there is one
//  answer. A viaduct has two. Decks keeps every highway and ramp of a RoadNet as
//  a strip of mitred quads - the same cross sections the lanes are measured from
//  - and answers the question a body on a bridge is really asking: what is the
//  highest road here that is not above me?
//
//  Three things come out of the same strips, so they cannot disagree:
//    * the surface, for wheels and feet;
//    * the rails, which hold a car on the road. They are lines with a normal that
//      turns smoothly along them, not a row of boxes, so there is no corner
//      between two of them for a bumper to catch on;
//    * the solids - piers, embankments, slabs, rail boxes - for everything that
//      only understands boxes: a person, a bullet, the camera.
//
//  Geometry only. HighwayRender.cpp draws it.
// =============================================================================
#pragma once
#include <utility>
#include <vector>
#include "../core/Math.h"
#include "StandTops.h"

namespace pm {

class RoadNet;
class Ground;

struct DeckHit {
    float y = 0.0f;
    float grade = 0.0f;       // rise per metre along the road
    int   link = -1;          // RoadNet link, or -1 on a pad
};

class Decks {
public:
    enum class Kind : int { Pier = 0, Wall, Rail, Slab, Cap };
    struct Solid { Vec3 center, half; Kind kind; };

    // One cross section after another along a link.
    struct Strip {
        int link = -1;
        std::vector<Vec3> p, right;        // centre line, y = the surface
        std::vector<float> l, r;           // width to the left and to the right
        std::vector<unsigned char> railL, railR;   // is there a rail after i
        bool median = false;
    };
    // An edge cars do not cross. The road is on the side the normals point to.
    struct Rail { Vec3 a, b, na, nb; bool both = false; };
    struct Disc { Vec3 c; float r; };
    // A pair of columns (or one, half = 0) with a beam under the deck.
    struct Bent { Vec3 top, right; float half; float foot; };

    void clear();
    void build(const RoadNet& net);
    // Columns between these x stand in the river, so they start on its bed.
    float waterX = 1e9f, landX = 1e9f;
    // Between these x something else carries the highway - a bridge's cables, its
    // arches - so it has no columns there. Ramps keep theirs.
    std::vector<std::pair<float, float>> spans;
    // A round flat top at c.y, part of the road surface: the rock the bridge
    // lands on. Call before build().
    void addDisc(const Vec3& c, float radius) { m_discs.push_back({ c, radius }); }

    bool valid() const { return !m_strips.empty(); }
    // The highest deck at (x, z) that is no higher than `maxY`.
    bool below(float x, float z, float maxY, DeckHit& hit) const;
    // The underside of the lowest deck above `y`, or 1e9.
    float ceiling(float x, float z, float y) const;

    // A car as an oriented box against the rails: how far to move it, and the
    // contact. False when it touches nothing.
    struct Contact { Vec3 push, normal, point; };
    bool hold(const Vec3& centre, float yaw, float halfWidth, float halfLength,
              float bottomY, Contact& out) const;

    const std::vector<Strip>& strips() const { return m_strips; }
    const std::vector<Rail>&  rails()  const { return m_rails; }
    const std::vector<Solid>& solids() const { return m_solids; }
    const std::vector<Disc>&  discs()  const { return m_discs; }
    const std::vector<Bent>&  bents()  const { return m_bents; }

    static constexpr float kThick    = 1.0f;    // surface to underside
    static constexpr float kRailHigh = 0.95f;
    static constexpr float kShoulder = 0.5f;

private:
    struct Quad { int strip, i; };
    int  cell(float x, float z) const;
    bool onQuad(const Quad& q, float x, float z, float& t, float& side) const;
    void index();
    bool covered(int strip, const Vec3& p) const;
    void widenGores(const RoadNet& net);
    void layRails(const RoadNet& net);
    void laySolids();
    void layColumns(const RoadNet& net);

    std::vector<Strip> m_strips;
    std::vector<Rail>  m_rails;
    std::vector<Solid> m_solids;
    std::vector<Disc>  m_discs;
    std::vector<Bent>  m_bents;
    std::vector<std::vector<Quad>> m_quads;
    std::vector<std::vector<int>>  m_railCells;
    float m_x0 = 0.0f, m_z0 = 0.0f;
    int   m_w = 0, m_h = 0;
};

// What one body stands on. The ground everywhere, and a deck wherever there is
// one at or below the body. `refY` is that body's own height, kept up to date by
// whoever moves it; the callback has the shape every module already takes.
struct GroundProbe {
    const Ground* ground = nullptr;
    const Decks*  decks = nullptr;
    const StandTops* tops = nullptr;   // for bodies on foot: steps, platforms, roofs
    float refY = 0.0f, refX = 0.0f, refZ = 0.0f;
    float reach = 0.65f;         // how far above refY a surface may still count
    bool  onFloor = false;       // aboard something with a floor of its own, at `floor`
    float floor = 0.0f;

    static constexpr float kDeep = -40.0f;   // no floor at all
    float height(float x, float z) const;
    // The deck or the top above the ground here, if there is one to stand on.
    bool  raised(float x, float z, float& y) const;
    static float cb(void* user, float x, float z) {
        return static_cast<const GroundProbe*>(user)->height(x, z);
    }
    // For a body on the ground, whose feet may poke through a wall its middle is
    // held by: behind the wall is no lower than on this side.
    static float fallen(void* user, float x, float z);
};

} // namespace pm
