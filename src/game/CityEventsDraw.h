// =============================================================================
//  CityEventsDraw.h - an EventScene as movers, bodies and particles.
//
//  Three movers go in with the district's others: what the events bring, what their
//  people hold, their lorries. The bodies are posed for whoever is in the picture
//  only: a parade has two hundred people and ten of them are behind the camera.
// =============================================================================
#pragma once
#include <memory>
#include <vector>
#include "Townsfolk.h"
#include "CityEvents.h"
#include "FolkProps.h"

namespace pm {
class Renderer;
class Soldier;
struct FolkFrustum;
struct FolkFace;
struct ParticleVertex;

// The lorries the events use, every moving piece a model of its own.
class EventWagons : public NyMover {
public:
    EventWagons();
    void show(const std::vector<EventWagon>& all, const Vec3& eye, const WagonSomeone& someone = {});
    void update(double, float, const Vec3&) override {}
private:
    struct Set { WagonKind kind; int look; size_t first; std::vector<WagonPiece> pieces; };      // geometry moved into `models`
    std::vector<Set> m_sets;
};

class CityEventsDraw {
public:
    const Townsfolk* town = nullptr;           // as for Folk
    TownsfolkMoment  moment;                   // the weather they dress for
    void init(const HumanRig& mesh);
    // Appends the three movers. The renderer owns their geometry afterwards; this keeps filling them.
    void makeMovers(std::vector<std::unique_ptr<NyMover>>& out);
    // After CityEvents::update and before the movers' transforms are read.
    // `more`: others to be drawn the same way, those with dogs (CityAnimals::people).
    void update(const EventScene& s, double seconds, const FolkFrustum& view, const std::vector<EventPerson>* more = nullptr);
    void draw(Renderer& gfx, const Soldier* people, bool shadowPass, bool shadowMap) const;
    // Whose mouths there are, and who of them talks: FolkSpeech.h.
    void faces(std::vector<FolkFace>& out) const;
    // Steam and spray, for Renderer::drawParticles.
    void particles(const EventScene& s, std::vector<ParticleVertex>& out) const;

    WagonSomeone someone;                // who sits on the events' wagons: WagonRiders.h
    float reach = 75.0f;
    int   cap = 110;                     // bodies at once, the nearest

private:
    struct Shown { Mat4 place; float away; int look, town = -1; float says = 0.0f; std::vector<Mat4> bones; };
    HumanRig m_mesh;
    NyEventThings* m_things = nullptr;
    EventWagons* m_wagons = nullptr;
    FolkProps* m_props = nullptr;
    std::vector<Shown> m_shown;
    size_t m_count = 0;
    std::vector<std::pair<float, int>> m_order;
    FolkPose m_pose;
    std::vector<EventPiece> m_held;
};

} // namespace pm
