// =============================================================================
//  NyEventThings.h - what stands, floats and bursts when something happens in town.
//
//  Models for src/game/CityEvents: floats and balloons, stalls, barriers, lamps of a
//  film crew, a crane, hoses, fireworks, confetti. Each is one NyModel of one mover;
//  the events say where every one of them is each frame and this file knows nothing
//  of calendars, crowds or rewards.
//
//  A model's origin is on the ground at its middle, +z ahead, metres, unless its
//  line below says otherwise. Things that are stretched (Rope, Hose, Jet) are one
//  metre long from the origin along +z and one across: see eventSpan().
//
//  Everything that flies in crowds (confetti, sparks, rice, flames) is a cluster in
//  one mesh, so a shower of three hundred is a handful of draws.
// =============================================================================
#pragma once
#include "NyDetail.h"

namespace pm {

enum class EventThing : int {
    // ---- in any street ----
    Barrier = 0,                   // a sawhorse, 2.4 m along x
    Cone, ClosedSign,
    Rope,                          // stretched
    Bunting,                       // 14 m of little flags along x, hung at y = 0, sagging 0.9
    Streamer,                      // a cloth over a street, 9 m along x, its top edge at y = 0
    // ---- the parade ----
    FloatLight, FloatGarden, FloatClock, FloatKettle,
    WhaleBalloon, PigeonBalloon, PretzelBalloon, RocketBalloon,      // origin at the belly, 13 to 16 m long
    Drum, BassDrum, Trumpet, Trombone, Baton,      // held: see each builder
    // ---- fair, market, marathon, protest ----
    StallFruit, StallBread, StallCloth, StallGames,      // 3 m along x, the keeper behind (-z), the counter ahead
    Pumpkins, Crate,
    Striker, StrikerPuck,          // the high striker; what flies up it
    Mallet,
    Arch, WaterTable, MileSign, Cup,
    SignBench, SignLunch, SignTrain, SignPigeon,         // on a stick: the origin is where a hand holds it
    HeldBanner,                    // 4 m along x, its top edge at y = 0
    // ---- film ----
    FilmLamp, FilmLampLit, Reflector, FilmCamera, CraneBase, CraneArm,       // the arm turns about its origin, 7 m ahead of it
    Track, FoldChair, BoomPole,
    // ---- things that go wrong, and their mending ----
    Pit, SpoilHeap, Valve, PipeLength, SteamStack, Blowhole, Pump, LightMast, ToolChest, RelayBox, RelayDoor, Candle,
    Hose,                          // stretched
    HoseCoil, Jet,                 // stretched: water in one piece
    SplashRing,
    FlameA, FlameB, SmokeA, SmokeB,          // about a metre across, to be scaled
    // ---- the lift ----
    CraneTruck, CraneTurret, CraneBoom, CraneHook, WaterTank, LandingMark,   // the boom runs 26 m along +z from its pin
    // ---- over the river, at the church, in the park ----
    Barge, MortarRack,
    BurstRed, BurstRedLate, BurstGold, BurstGoldLate, BurstGreen, BurstGreenLate, BurstBlue, BurstBlueLate,   // of radius one
    WillowEarly, WillowLate, ShellTrail,
    FlowerArch, FlowerPost, Rice, ConfettiA, ConfettiB,
    Base, HomePlate, Bat, Ball, Backstop, Bleacher, ScoreBoard,
    SnowBig, SnowMid, SnowHead, Snowball, Sled,
    PaperLantern, LanternTable, Stage,
    Drift,                         // snow lying two metres wide
    Count
};
constexpr int kEventThings = (int)EventThing::Count;

struct EventPiece { EventThing what = EventThing::Cone; Mat4 at; };

// From a to b, `thick` across: for Rope, Hose and Jet.
Mat4 eventSpan(const Vec3& a, const Vec3& b, float thick);

class NyEventThings : public NyMover {
public:
    NyEventThings();
    // Whoever directs the events fills these before the movers are updated.
    void clear() { for (NyModel& m : models) m.at.clear(); }
    void add(EventThing t, const Mat4& at) { models[(size_t)t].at.push_back(at); }
    void show(const std::vector<EventPiece>& all) { clear(); for (const EventPiece& p : all) add(p.what, p.at); }
    void update(double, float, const Vec3&) override {}
};

// The builders, by file. Each makes the models it knows.
namespace nyevent {
void buildStreet(std::vector<NyModel>& all);        // NyEventThings.cpp
void buildParade(std::vector<NyModel>& all);        // NyEventThingsParade.cpp
void buildFair(std::vector<NyModel>& all);          // NyEventThingsFair.cpp
void buildWorks(std::vector<NyModel>& all);         // NyEventThingsWorks.cpp
void buildSky(std::vector<NyModel>& all);           // NyEventThingsSky.cpp
inline NyPart& slot(std::vector<NyModel>& all, EventThing t, float range) {
    NyPart& p = all[(size_t)t].part;
    p.range = range;
    return p;
}
// Paint for whatever is festive, strong and a little chalky.
const Vec3 kGay[8] = { { .62f, .09f, .08f }, { .68f, .48f, .06f }, { .07f, .30f, .55f }, { .10f, .42f, .22f },
                       { .60f, .24f, .05f }, { .42f, .12f, .40f }, { .68f, .66f, .60f }, { .10f, .45f, .48f } };
// A sheet seen from both sides.
inline void cloth(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col) {
    const Vec3 n = normalizeSafe(cross(b - a, d - a) + cross(d - c, b - c), Vec3(0, 1, 0));
    nymesh::facing(m, n, a, b, c, d, col);
    nymesh::facing(m, -n, a, b, c, d, col * .85f);
}
}
} // namespace pm
