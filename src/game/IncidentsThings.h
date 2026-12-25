// =============================================================================
//  IncidentsThings.h - what the incidents of the street are played with.
//
//  Models for src/game/Incidents: a snatched bag, a runaway cart, a cradle on a wall, a
//  scaffold. What the large events have already (cones, barriers, flames, jets) is taken
//  from NyEventThings and is not here.
//
//  A model's origin is on the ground at its middle, +z ahead, metres, unless its line
//  says otherwise. "Carried": the origin is the middle of the thing. "Wall": the origin
//  is at the foot of a wall, the thing stands out along +z.
// =============================================================================
#pragma once
#include "../world/NyDetail.h"

namespace pm {

enum class IncidentThing : int {
    // carried
    HandBag = 0, GuitarCase, Wallet, PaperBag, Parcel, Teddy, PaperSheet, KeyRing, RingBox, SoupPot, CakeBox, SprayCan, Bouquet, Suitcase, Blanket, Puppet,
    // in the street
    HotDogCart, CafeTable, CrateStack, CratesDown, Bicycle, Bin, BinDoused, Grate, CardBox, CollectTable, ChessTable, WatchCase, CoinHat, Stool, Bench, Ladder,
    Saloon, SaloonRed, Taxi, SportCar,
    // where people work and play
    BrokenHydrant, HydrantKey, Scaffold, Plank, Cradle, Winch, Sofa, Tripod, MicStand, Plinth, MusicStand, PuppetBooth, Radio, Kite, Extinguisher,
    MuralA, MuralB, MuralC,        // wall: 3.4 m along x, further on each time
    SignYes,                       // carried over the head by its stick
    Count
};
constexpr int kIncidentThings = (int)IncidentThing::Count;

struct IncidentPiece { IncidentThing what = IncidentThing::HandBag; Mat4 at; };
// Half the box one bumps into when it stands on the ground; y 0: nothing to bump into.
Vec3 incidentSolid(IncidentThing t);

class IncidentsThings : public NyMover {
public:
    IncidentsThings();
    void show(const std::vector<IncidentPiece>& all) {
        for (NyModel& m : models) m.at.clear();
        for (const IncidentPiece& p : all) models[(size_t)p.what].at.push_back(p.at);
    }
    void update(double, float, const Vec3&) override {}
};

} // namespace pm
