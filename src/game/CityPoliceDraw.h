// =============================================================================
//  CityPoliceDraw.h - the services as movers and bodies.
//
//  Four movers go in with the district's others: what they wear and hold, the horses,
//  the helicopter, what the folk's poses hold. Bodies are posed only for whoever is in
//  the picture; dress is left out by distance, what is read from afar last.
//  Torches, beacons and the helicopter's light are among CityPolice::scene().lights.
// =============================================================================
#pragma once
#include <memory>
#include <vector>
#include "CityPolice.h"
#include "CityPoliceKit.h"
#include "FolkProps.h"

namespace pm {
class Renderer;
class Soldier;
struct FolkFrustum;

class CityPoliceDraw {
public:
    void init(const HumanRig& mesh) { m_mesh = mesh; }
    // Appends the movers. The renderer owns their geometry afterwards; this keeps filling them.
    void makeMovers(std::vector<std::unique_ptr<NyMover>>& out);
    // After CityPolice::update and before the movers' transforms are read.
    void update(const CityPolice& police, double seconds, const FolkFrustum& view);
    // `people`: a man's body and a woman's, as CityEventsDraw::draw has them.
    void draw(Renderer& gfx, const Soldier* people, bool shadowPass, bool shadowMap) const;

    float reach = 95.0f;
    int   cap = 60;

private:
    struct Shown { float away; uint8_t woman, outfit, skin; float flinch; std::vector<Mat4> bones; };
    HumanRig m_mesh;
    PoliceThings* m_things = nullptr;
    PoliceStable* m_stable = nullptr;
    PoliceHangar* m_hangar = nullptr;
    NyEventThings* m_events = nullptr;
    FolkProps* m_props = nullptr;
    std::vector<Shown> m_shown;
    size_t m_count = 0;
    std::vector<std::pair<float, int>> m_order;
    FolkPose m_pose;
    std::vector<EventPiece> m_held;
    std::vector<PolicePieceAt> m_dress;
};

} // namespace pm
