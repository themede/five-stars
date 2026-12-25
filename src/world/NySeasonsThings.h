// =============================================================================
//  NySeasonsThings.h - the seasons' things that move: what people hold, wear and push,
//  the dragon, the ball that comes down at midnight.
//
//  One mover with a model for each. Whoever directs the people (src/game/NySeasonsLife)
//  says every frame where each copy is.
//
//  Three frames are used, by group:
//    held     the origin is in the fist, y along the thumb's side of it, z ahead
//    worn     the frame of a bone: the head's, the chest's, a foot's, as the body stands
//    placed   on the ground, x to the right, z the way it goes
// =============================================================================
#pragma once
#include "NyDetail.h"

namespace pm {

enum class SeasonThing : int {
    // ---- held: tools ----
    SnowShovel = 0,
    Rake,
    Broom,
    CarBrush,
    IceScraper,
    WaterCan,
    PaintBrush,
    Ladle,
    Tongs,
    // ---- held: winter ----
    Songbook,
    Bell,
    FirCarried,
    FirNetted,
    LightCoil,
    Mug,
    Candle,
    GiftBag,
    Parcel,
    SledRope,
    // ---- held: feasts ----
    Sparkler,
    SparklerCold,
    Horn,
    Balloon,
    BalloonBunch,
    HandLantern,
    RedEnvelope,
    PaperFan,
    DragonPole,
    Pearl,
    Cymbal,
    // ---- held: summer and spring ----
    IceCream,
    Kite,
    KiteReel,
    WaterGun,
    SmallFlag,
    ColourFlag,
    Lemonade,
    Bouquet,
    Corn,
    // ---- held: autumn, votes, the pennant ----
    PumpkinPail,
    PumpkinHeld,
    LeafArmful,
    PlateFull,
    RoastTray,
    Leaflet,
    PlacardOne,
    PlacardTwo,
    Megaphone,
    FoamHand,
    ScarfHeld,
    Cup,
    // ---- worn on the head (frame of the head) ----
    RedCap,
    BobbleHat,
    Earmuffs,
    Antlers,
    PartyHat,
    StarGlasses,
    StrawHat,
    WitchHat,
    PumpkinHead,
    CatEars,
    SkullFace,
    PirateHat,
    Crown,
    SpaceHelmet,
    SharkHood,
    FoxFace,
    TeamCap,
    TurkeyHat,
    PaperCrown,
    LionHead,
    // ---- worn on the chest ----
    GhostSheet,
    Cape,
    Bones,
    Wings,
    RobotBox,
    ScarfWorn,
    ColourCape,
    SwimRing,
    Apron,
    VoteSash,
    LionCloth,
    // ---- worn on the foot ----
    Skate,
    // ---- placed ----
    SeatedSled,
    HomeFir,
    SkateSeal,
    IceMachine,
    Ladder,
    SaltCart,
    StreetPiano,
    SwitchBox,
    StringTangle,
    BeachBall,
    CandyBowl,
    Easel,
    // ---- the dragon: its head, a rib with the cloth to the next one, its tail ----
    DragonHead,
    DragonRib,
    DragonTail,
    // ---- the last night of the year ----
    BallGold,
    BallCool, // the same ball, other lamps burning: shown by turns it twinkles
    BallLatch,
    Snowflake,
    LeafFalling,
    PetalFalling,
    RedScrap, // in the air, by the handful
    Count
};
constexpr int kSeasonThings = (int)SeasonThing::Count;

struct SeasonPieceAt {
    SeasonThing what = SeasonThing::Count;
    Mat4        at;
};

class NySeasonsThings : public NyMover {
public:
    NySeasonsThings();
    void clear();
    void add(SeasonThing t, const Mat4& at) { models[(size_t)t].at.push_back(at); }
    void update(double, float, const Vec3&) override {}
};

namespace nyseason {
void buildHeld(std::vector<NyModel>& all);        // NySeasonsThings.cpp
void buildWorn(std::vector<NyModel>& all);        // NySeasonsThingsWear.cpp
void buildPlaced(std::vector<NyModel>& all);      // NySeasonsThingsBig.cpp
}

} // namespace pm
