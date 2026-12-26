// =============================================================================
//  NySeasonsLifeDraw.h - the people of the seasons as movers, bodies and particles.
//
//  Three movers go in with the district's others: the seasons' own things, those the events
//  have already, and what folk hold. Bodies are posed for whoever is in the picture only.
//  rider() poses the player while NySeasonsLife::ride() has him.
// =============================================================================
#pragma once
#include <memory>
#include <unordered_map>
#include <vector>
#include "NySeasonsLife.h"
#include "FolkProps.h"
#include "Townsfolk.h"

namespace pm {
class Renderer;
class Soldier;
struct FolkFrustum;
struct FolkFace;
struct ParticleVertex;

class NySeasonsLifeDraw {
public:
    const Townsfolk* town = nullptr;           // as for Folk
    TownsfolkMoment  moment;                   // the weather they dress for
    void init(const HumanRig& mesh) { m_mesh = mesh; }
    // Appends the three movers. The renderer owns their geometry afterwards; this keeps filling them.
    void makeMovers(std::vector<std::unique_ptr<NyMover>>& out);
    // After NySeasonsLife::update and before the movers' transforms are read.
    void update(const SeasonScene& s, double seconds, const FolkFrustum& view);
    // The player's bones while ride().on, in the world; what he holds goes to the movers.
    // After update(). `rig` is the one his body is drawn with.
    void rider(const SeasonRide& r, double seconds, const HumanRig& rig, std::vector<Mat4>& bones);
    void draw(Renderer& gfx, const Soldier* people, bool shadowPass, bool shadowMap) const;
    void faces(std::vector<FolkFace>& out) const;      // as CityEventsDraw::faces
    // Steam, spray and puffs of snow, for Renderer::drawParticles.
    void particles(const SeasonScene& s, std::vector<ParticleVertex>& out) const;
    int  shown() const { return (int)m_count; }

    float reach = 75.0f;
    int   cap = 120;                           // bodies at once, the nearest

private:
    struct Shown { Mat4 place; float away; int look, town = -1; float says = 0.0f; std::vector<Mat4> bones; };
    int  dressed(const SeasonPerson& p);
    void hold(const Mat4& place);
    HumanRig m_mesh;
    NySeasonsThings* m_things = nullptr;
    NyEventThings*   m_events = nullptr;
    FolkProps*       m_props = nullptr;
    std::vector<Shown> m_shown;
    size_t m_count = 0;
    std::unordered_map<uint32_t, int> m_children;
    std::vector<std::pair<float, int>> m_order;
    FolkPose m_pose;
    std::vector<EventPiece>    m_heldEvents;
    std::vector<SeasonPieceAt> m_held;
};

} // namespace pm
