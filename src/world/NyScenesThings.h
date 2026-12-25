// =============================================================================
//  NyScenesThings.h - what the small scenes of the pavement are played with.
//
//  Models for src/game/StreetScenes: carts, stalls, tools, furniture on its way into
//  a house, an artist's easel, a chess table, a hat in the wind. Each is one NyModel of
//  one mover; the scenes say every frame where each of them is.
//
//  A model's origin is on the ground at its middle, +z ahead, metres, unless its line
//  says otherwise. "Held": the origin is in the fist, y along the thumb, z out of the
//  palm, as FolkProps has it. "Stretched": one metre along +z, one across; see sceneSpan().
//  Every placed copy is a draw for each skin it uses, so a cart is one model with all its
//  jars on it, and nearly everything is painted plaster.
// =============================================================================
#pragma once
#include "NyDetail.h"

namespace pm {

enum class SceneThing : int {
    // ---- food (NyScenesFood.cpp) ----
    HotDogCart = 0,                // 1.9 m along x, counter at 0.98, parasol; the customer at +z
    HalalCart,                     // a box 2.7 m along x, open to +z; its floor is 0.25 up, its counter 1.14
    CoffeeCart,                    // the same in steel, 2.3 m
    ChestnutCart, IceTrike, TamaleCart,
    FruitStand,                    // 3.8 m along x, its back at z = 0, tiers down to z = 1.0
    HotDog, FoamBox, PaperCone, IceCone, Bread,                  // held
    SoupTable,                     // 1.8 m along x, urn and bowls, top at 0.76
    Bowl, Ladle,                   // held
    BreadRack,                     // on wheels, 1.6 high
    // ---- trade (NyScenesTrade.cpp) ----
    ShineStand,                    // a chair on two steps: seat 1.02 up, rests for the feet 0.60
    NewsStack, BookTable, FlowerStand, GlassesRack, ScarfRail, UmbrellaBin, Telescope, MoonBoard,
    TreeRow,                       // 3.6 m of firs leaning on a rail, back at z = 0
    NetTree,                       // a fir in its net, 2 m along z, origin in the middle
    PalmTable, FoldChair, Stool, Crate,               // stool 0.46, crate 0.34
    Bouquet, FoldedPaper, Glasses,                               // held
    Easel, EaselFace,              // the easel's board leans at 1.2; the portrait to be laid on it
    Clipboard, PetitionStand, PreachBox, PreachSign, Kettle, HandBell, SongBook,        // bell, book, clipboard: held
    Suitcase, LuggageCart, RopePost, VelvetRope,                 // the rope stretched, sagging
    ClubSign,                      // on a wall: origin at its middle
    TownMap,                       // held between two hands: the origin is its middle
    CoinHat, Radio,
    // ---- work (NyScenesWorks.cpp) ----
    BrokenSlab, Compressor, Hammer, Shovel, StopSign,            // hammer: origin at its handles, point 1.0 below. Sign, shovel: held
    Cone, Rail, ToolBag,
    Cradle, Cable,                 // 3 m along x, its floor at y = 0.06. Cable stretched
    Bucket, Squeegee, PoleSqueegee,                              // held; the pole is 2.1 m along +y
    TicketPad, PosterA, PosterB, PosterC, PasteBrush,            // posters: on a wall, origin at the middle
    Ladder,                        // a pair of steps 2.2 m high, climbed from +z
    Bulb, ShutterBox, Shutter,     // the shutter: 2.4 m along x, one metre down from its origin, to be stretched
    ShutterPole, TrashBag, TrashPile, Hose, Jet,                 // hose and jet stretched
    Fence, WetPaint, PaintPot, PaintBrush,
    DoorHole, DoorLeaf,            // against a wall; the leaf hangs at x = 0 and is 1.04 wide
    // ---- moving, carrying (NyScenesHome.cpp) ----
    Sofa, Mattress, Piano, Mirror, FloorLamp, BoxStack, Carton, Armchair, PotPlant,     // carton: origin in its middle
    Trolley, Parcels,              // the trolley's axle at the origin, its handle up; parcels stand on its toe
    Bicycle, BikeFrame, BikeWheel, // the frame without the front wheel. The wheel turns about x
    PaperBag, Orange, Hat, SheetA, SheetB, Skateboard, SchoolSign,
    Awning,                        // 4.4 m along x on a wall, its front edge 1.5 m out and 2.45 up
    UmbrellaA, UmbrellaB, UmbrellaC, UmbrellaBroken,             // held
    Hydrant, Spray, Puddle,        // the spray goes out along +z and falls in 4 m
    // ---- shows and games (NyScenesPlay.cpp) ----
    Cardboard, BoomBox, Plinth, JuggleBall, Card, CardTable, BubbleWand, Bubble,
    TvCamera, BoomPole, Mic, SoftLight, Reflector,               // camera on the right shoulder; pole along +z
    ChessTable, ChessClock, DominoTable, Domino, DutchRope,      // the rope: one metre of arc, 3.4 m along x, turns about x
    Chalk, RubberBall, GrateHole, KeyLine, RingBox, Cigarette, Lantern, Confetti, Note,
    Count
};
constexpr int kSceneThings = (int)SceneThing::Count;

struct ScenePiece { SceneThing what = SceneThing::Cone; Mat4 at; };
Mat4 sceneSpan(const Vec3& a, const Vec3& b, float thick);

class NyScenesThings : public NyMover {
public:
    NyScenesThings();
    void clear() { for (NyModel& m : models) m.at.clear(); }
    void add(SceneThing t, const Mat4& at) { models[(size_t)t].at.push_back(at); }
    void show(const std::vector<ScenePiece>& all) { clear(); for (const ScenePiece& p : all) add(p.what, p.at); }
    // The scenes fill the transforms themselves, before this is called.
    void update(double, float, const Vec3&) override {}
};

namespace nyscene {
void buildFood(std::vector<NyModel>& all);
void buildTrade(std::vector<NyModel>& all);
void buildWorks(std::vector<NyModel>& all);
void buildHome(std::vector<NyModel>& all);
void buildPlay(std::vector<NyModel>& all);

inline NyPart& slot(std::vector<NyModel>& all, SceneThing t, float range) { NyPart& p = all[(size_t)t].part; p.range = range; return p; }
// The colours of painted wood, enamel and cloth.
const Vec3 kRed(.52f, .06f, .045f), kGold(.66f, .46f, .07f), kBlue(.06f, .19f, .42f), kGreen(.06f, .27f, .13f), kOrange(.66f, .22f, .03f),
           kWhite(.68f, .67f, .63f), kCream(.62f, .55f, .40f), kBlack(.04f, .04f, .045f), kSteel(.40f, .42f, .44f), kDull(.20f, .21f, .22f),
           kWood(.42f, .28f, .15f), kDark(.17f, .10f, .055f), kCard(.46f, .32f, .18f), kLeaf(.07f, .22f, .06f), kRope(.46f, .38f, .26f);
// A sheet seen from both sides.
void cloth(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col);
// A parasol of eight cloths in two colours on a pole, `y` its rim and `r` how wide.
void parasol(NyPart& p, const Vec3& foot, float y, float r, const Vec3& a, const Vec3& b);
// A wheel in the yz plane: tyre, rim, spokes.
void wheel(SimpleMeshData& m, const Vec3& c, float r, float thick, const Vec3& tyre, const Vec3& rim, int spokes);
// A striped cloth roof from a wall at z0 down to z1, with a scalloped edge.
void stripes(SimpleMeshData& m, float x0, float x1, float z0, float y0, float z1, float y1, int n, const Vec3& a, const Vec3& b, float drop = .16f);
// Writing on a board facing `out`; fits it into `wide`.
void words(SimpleMeshData& m, const Vec3& foot, float high, const char* s, const Vec3& col, float wide = 1e9f, const Vec3& out = Vec3(0, 0, 1));
}
} // namespace pm
