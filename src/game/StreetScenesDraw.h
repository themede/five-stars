// =============================================================================
//  StreetScenesDraw.h - the scenes on the pavements as movers, bodies and particles.
//
//  Two movers go in with the district's others: what the scenes bring and what their
//  people hold. Bodies are posed for whoever is in the picture only.
// =============================================================================
#pragma once
#include <memory>
#include <unordered_map>
#include <vector>
#include "Townsfolk.h"
#include "StreetScenes.h"
#include "FolkProps.h"

namespace pm {
class Renderer;
class Soldier;
struct FolkFrustum;
struct FolkFace;
struct ParticleVertex;

class StreetScenesDraw {
public:
    const Townsfolk* town = nullptr;           // as for Folk
    TownsfolkMoment  moment;                   // the weather they dress for
    void init(const HumanRig& mesh) { m_mesh = mesh; }
    // Appends the two movers. The renderer owns their geometry afterwards; this keeps filling them.
    void makeMovers(std::vector<std::unique_ptr<NyMover>>& out);
    // After StreetScenes::update and before the movers' transforms are read.
    void update(const StreetScenes& s, double seconds, const FolkFrustum& view);
    void draw(Renderer& gfx, const Soldier* people, bool shadowPass, bool shadowMap) const;
    void faces(std::vector<FolkFace>& out) const;      // as CityEventsDraw::faces
    // Smoke, dust and spray, for Renderer::drawParticles.
    void particles(const StreetScenes& s, std::vector<ParticleVertex>& out) const;

    float reach = 62.0f;
    int   cap = 60;                      // bodies at once, the nearest

private:
    struct Shown { Mat4 place; float away; int look, town = -1; float says = 0.0f; std::vector<Mat4> bones; };
    struct Seen { float away; const SceneActor* who; int site; };
    int dressed(const SceneActor& a);
    HumanRig m_mesh;
    NyScenesThings* m_things = nullptr;
    FolkProps* m_props = nullptr;
    std::vector<Shown> m_shown;
    size_t m_count = 0;
    std::unordered_map<uint32_t, int> m_children;
    std::vector<Seen> m_order;
    FolkPose m_pose;
    std::vector<SceneHeld> m_held;
};

} // namespace pm
