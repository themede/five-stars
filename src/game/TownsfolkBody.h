// =============================================================================
//  TownsfolkBody.h - who is to be dressed, in what, and the tailor who does it.
//
//  Everybody is cut on the folk's one rig, the reference body in its bind pose,
//  so every pose they know fits every one of them. What sets people apart is what
//  is round the bones: width, belly, bust, a bent back, a child's big head. How
//  tall they are is FolkWho::scale, which the pose code has always taken; a child
//  is a scale of 0.60 to 0.85 and a head made bigger here to go with it.
//
//  Units: metres on the reference body. Angles round a body: 0 ahead, + to +x.
// =============================================================================
#pragma once
#include "TownsfolkMesh.h"

namespace pm {
namespace tfolk {

enum class TfHairdo : uint8_t { Bald = 0, Buzz, Short, SidePart, Tousled, Curly, Afro, Pixie, Bob, Long, Wavy, Ponytail, Bun, TopKnot, Braids, Locs, Cornrows, Pigtails, Fringe, Mohawk, Quiff, Count };
enum class TfBeard : uint8_t { None = 0, Stubble, Goatee, Moustache, Short, Full, Long, Count };
enum class TfHat : uint8_t { None = 0, Beanie, Bobble, Cap, CapBack, Fedora, Flat, Sun, Bucket, Helmet, Toque, Turban, Hijab, Wrap, Kufi, Peaked, Broad, Hood, Flaps, Muffs, Scrub, Beret, Count };
enum class TfSpecs : uint8_t { None = 0, Round, Square, Heavy, Sun, Count };
enum class TfTop : uint8_t { None = 0, Tee, LongTee, Stripes, Shirt, Blouse, Polo, Sweater, Turtleneck, Hoodie, Tank, Scrubs, Jersey, Count };
enum class TfOver : uint8_t { None = 0, Suit, Blazer, Overcoat, Trench, Puffer, LongPuffer, Biker, Denim, Raincoat, Cardigan, Gilet, HiVis, Bomber, Parka, Doorman, Guard, LabCoat, ChefWhites, Shell, Peacoat, Count };
enum class TfLow : uint8_t { None = 0, Trousers, Jeans, Slim, Wide, Cargo, Joggers, Shorts, Leggings, Mini, Pencil, Pleated, LongSkirt, Flared, Dungarees, Count };
enum class TfWhole : uint8_t { None = 0, Summer, Midi, ShirtDress, Knit, Evening, Sari, Kurta, Kameez, Abaya, Thobe, Boubou, Wrapper, Count };
enum class TfShoe : uint8_t { Sneakers = 0, Oxfords, Boots, WorkBoots, Pumps, Flats, Sandals, TallBoots, RainBoots, HighTops, Count };
enum class TfBag : uint8_t { None = 0, Rucksack, School, Messenger, Shoulder, Tote, Crossbody, CourierBox, Bum, Count };
enum class TfNeck : uint8_t { None = 0, Tie, BowTie, Scarf, LongScarf, Shawl, Beads, Lanyard, Kerchief, Stethoscope, Count };

struct TfFigure {
    float female = 0.0f;           // 0 .. 1
    float age = 32.0f;
    float fat = 0.0f;              // -1 thin .. 0 .. 1.5 very heavy
    float muscle = 0.0f;           // 0 .. 1
    bool  child = false;
    float height = 1.0f;           // of the reference body: goes into FolkWho::scale
};

// One face out of a few numbers, each about -1 .. 1.
struct TfFace {
    float jaw = 0, chin = 0, cheeks = 0, nose = 0, noseWide = 0, lips = 0, brow = 0, eyes = 0, longFace = 0;
};

struct TfOutfit {
    TfTop   top = TfTop::Tee;
    TfOver  over = TfOver::None;
    TfLow   low = TfLow::Jeans;
    TfWhole whole = TfWhole::None;
    TfShoe  shoe = TfShoe::Sneakers;
    TfHat   hat = TfHat::None;
    TfBag   bag = TfBag::None;
    TfNeck  neck = TfNeck::None;
    bool    gloves = false, phones = false, apron = false, tucked = false, open = false, socks = false;
    Vec3 cTop = Vec3(.55f, .55f, .53f), cTrim = Vec3(.08f, .08f, .09f), cOver = Vec3(.06f, .06f, .07f), cLow = Vec3(.045f, .06f, .10f);
    Vec3 cShoe = Vec3(.60f, .60f, .58f), cHat = Vec3(.05f, .05f, .06f), cBag = Vec3(.05f, .05f, .05f), cNeck = Vec3(.25f, .05f, .05f);
};

struct TfPersona {
    TfFigure fig;
    TfFace   face;
    TfHairdo hair = TfHairdo::Short;
    TfBeard  beard = TfBeard::None;
    TfSpecs  specs = TfSpecs::None;
    bool     earrings = false, makeup = false;
    Vec3     skin = Vec3(.52f, .34f, .25f), hairCol = Vec3(.030f, .020f, .014f), eye = Vec3(.06f, .035f, .02f);
};

// How a garment for the upper body hangs.
struct TfCut {
    TfCurve ease;                  // over the body, by height
    float   straight = 0.0f;       // 1: from the chest straight down, whatever the waist does
    float   fold = 0.0f;           // depth of the folds at the hem
    int     folds = 6;
    float   foldFrom = 1.0f;       // they begin here
    float   puff = 0.0f, tubes = 0.0f;            // quilting: how deep, and how many to a metre
};

class TfTailor {
public:
    TfTailor(const HumanRig& rig, const TfPersona& who, const TfOutfit& wears, int detail, TfMesh& out);
    void dress();                  // all of it

private:
    // ---- the body under everything ------------------------------------------- Body.cpp
    TfShape trunk(const TfCut& cut) const;                        // (angle, height), hem to neck
    TfShape neck(float ease) const;
    TfShape arm(int side, const TfCurve& ease) const;             // (angle, height), wrist to shoulder
    TfShape leg(int side, const TfCurve& ease) const;             // (angle, height), ankle to hip
    TfHold  trunkHold(float x, float y) const;
    TfHold  skirtHold(float x, float y) const;
    TfHold  armHold(int side, float y) const;
    TfHold  legHold(int side, float y) const;
    float   trunkHalf(float y) const;                             // half the width there
    float   angleAt(float x, float y, float ease) const;          // where the trunk's front is x from the middle
    static float sign(int side) { return side ? 1.0f : -1.0f; }
    float shoulderRise(const TfCurve& ease) const;
    void bareNeck();
    void bareArm(int side, float from);                           // from the wrist up to here
    void bareLeg(int side, float from, float to, const TfPaint& paint);
    void hand(int side);
    void feet();
    void shoe(int side);
    TfShape footShape(int side, float grow, float topY) const;

    // ---- the head ------------------------------------------------------------ Face.cpp, Hair.cpp, Hats.cpp
    TfShape skull(float grow) const;                              // (angle, height), chin to crown
    void head();
    void features();
    void ears();
    void wrinkles(TfSheet& s, const std::vector<float>& us, const std::vector<float>& vs) const;
    void hair();
    void cap(const char* name, const TfCurve& line, const TfCurve& thick, float rough, const TfPaint& p, float top);
    void fall(const char* name, float from, float to, float side, float thick, float wave, float flick);
    void ponytail(float y, float length, float r);
    void beard();
    void brows();
    void hat();
    void specs();
    void headphones();
    TfShape dome(float ease, float flat) const;
    void hood(bool up, const TfPaint& cloth);

    // ---- clothes -------------------------------------------------------------- Tops.cpp, Coats.cpp, Low.cpp, World.cpp
    struct Shell {
        const char* name = "top";
        int   layer = 2;
        TfCut cut;
        float hem = 0.90f, collar = 1.512f;                       // from where to where
        float sleeve = 0.0f;                                      // it ends at this height; 0: none
        TfCurve sleeveEase;
        TfPaint cloth, sleeves, trim;
        const TfPaint* under = nullptr;                           // seen where it is open
        TfCurve open;                                             // half the gap, by height; empty: closed
        bool  opens = false;
        bool  tank = false;                                       // no shoulders: two straps are left of them
        bool  bareCollar = true;                                  // the neck comes out of skin, not of cloth
        float hemBand = 0.0f, cuffBand = 0.0f;                    // knitted edges
        int   rows = 12;
        std::vector<Vec3> stripe;                                 // colours by row, round and round
        float stripeWide = 0.05f;
    };
    void shell(const Shell& s);
    TfShape shapeOf(const Shell& s) const { return trunk(s.cut); }
    void sleeve(int side, const Shell& s);
    void sash(const char* name, const TfShape& on, const std::function<TfUV(float)>& path, float wide, float lift, int n, const TfPaint& p, int layer = 5);
    void collarFold(const TfPaint& p, float gap, float stand, float fall, float wide, int layer);
    void lapels(const Shell& s, float button, float wide, float notch, const TfPaint& p);
    void buttons(const TfShape& on, float x, float from, float to, int n, const TfPaint& p, bool pairs = false);
    void pocket(const TfShape& on, float x, float y, float w, float h, const TfPaint& p, float lift = 0.004f);
    void zip(const TfShape& on, float from, float to, const TfPaint& p);
    void belt(const TfShape& on, float y, float half, const TfPaint& p, bool buckle);
    void top();
    void innerCollar(bool under);                                 // of the shirt, with a coat over it or not
    TfPaint clothOf(TfTop t, const Vec3& c) const;
    void over();
    void tailored(TfOver kind);
    void quilted(TfOver kind);
    void casual(TfOver kind);
    void uniform(TfOver kind);
    void apron();
    void legs();
    void trousers();
    void bib(const TfPaint& cloth);
    void skirt();
    void whole();
    void sari();
    void neckwear();
    void bag();
    void straps(const TfShape& on, float x, float down, const TfPaint& p);

    // ---- what is known ----------------------------------------------------------
    const HumanRig&  m_rig;
    const TfPersona& m_who;
    const TfOutfit&  m_wear;
    TfMesh&          m_out;
    TfNeedle         m_sew;
    int              m_d;                                         // detail: 0 near .. 2 far
    TfCurve m_w, m_f, m_b;                                        // the trunk: half width, front, back
    TfCurve m_armX, m_armZ, m_legX, m_legZ, m_calf;
    TfCurve m_headW, m_headF, m_headB;
    float   m_fat = 0, m_bust = 0, m_belly = 0, m_seat = 0, m_neckR = 0.054f, m_splay = 0, m_apart = 0, m_headSize = 1, m_stoop = 0;
    TfPaint m_skin, m_hair;
    // What is over what, found while dressing.
    float   m_coatHem = 9.0f;                                     // the lowest hem over the legs
    float   m_shirtHem = 9.0f;
    TfShape m_outer;                                              // of the outermost layer on the trunk
    bool    m_hasOuter = false;
    Vec3 lit(const Vec3& c) const { return c; }
    TfPaint dyed(const Vec3&, TfStuff s = TfStuff::Cloth) const;  // white, and tinted when drawn
};

// Everything that does not go through a card: one person at one level of detail.
void townBuild(const HumanRig& rig, const TfPersona& who, const TfOutfit& wears, int detail, TfMesh& out);
// The colour the tinted part stands for in the outfit as it was thought of.
Vec3 townDyeOf(const TfOutfit& wears);

} // namespace tfolk
} // namespace pm
