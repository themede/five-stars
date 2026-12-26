// =============================================================================
//  NyWagonKit.h - what the vehicles in NyWagon*.cpp are made with.
//
//  A body is a Shell: its outline from the side is one line along the top and one
//  along the bottom, its width comes from the height and from how near the ends it
//  is, and wheel arches are cut out of it. A bonnet, a van, a tank and a bus are the
//  same thing with other numbers. Everything else - glass, seams, letters - is laid
//  on a shell by asking it where its surface is.
//
//  The same code makes the near model and the far one; Kit::fine says which, and a
//  thing nobody could see from eighty metres is not built when it is false.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "NyWagon.h"

namespace pm {
namespace nywagon {

namespace ink {
const Vec3 white(.64f, .65f, .65f), cream(.60f, .56f, .45f), black(.05f, .05f, .054f), rubber(.052f, .05f, .05f);
const Vec3 glass(.055f, .07f, .085f), dark(.075f, .078f, .085f), grey(.24f, .25f, .27f), silver(.46f, .47f, .49f);
const Vec3 chrome(.66f, .67f, .69f), red(.52f, .055f, .05f), blue(.05f, .12f, .36f), navy(.05f, .065f, .15f);
const Vec3 green(.055f, .24f, .13f), yellow(.68f, .47f, .05f), orange(.66f, .27f, .05f), wood(.36f, .22f, .11f);
const Vec3 leather(.20f, .085f, .05f), skin(.50f, .33f, .24f), skinDark(.24f, .14f, .09f);
const Vec3 lampWhite(1.0f, .95f, .84f), lampRed(1.0f, .04f, .03f), lampAmber(1.0f, .45f, .05f), lampBlue(.10f, .25f, 1.0f);
}

struct P2 { float z, y; };               // a point of an outline seen from the side

float along(const std::vector<P2>& line, float z);       // y of an outline at z

struct Shell {
    std::vector<P2> top, bottom;         // front to back
    float wide = 1.0f;                   // half, at the belt
    float belt = 1.0f;
    float tuck = 0.0f, lean = 0.0f;      // narrower by this at the bottom, and at the highest point
    float crown = 0.0f;                  // the edge between side and roof is cut off by this much
    float nose = 0.0f, tail = 0.0f, round = 0.3f;     // the ends narrow by nose and tail over the last `round`
    struct Arch { float z, y, r; };
    std::vector<Arch> arches;
    struct Band { float below; Vec3 col; };
    std::vector<Band> bands;             // colours by height, lowest first; above the last it is `col`
    Vec3  col = ink::white;
    Vec3  roof = Vec3(-1, 0, 0);         // the lid's own colour, when x is not negative
    bool  closed = true;                 // a floor under it

    float topAt(float z) const { return along(top, z); }
    float bottomAt(float z) const { return along(bottom, z); }
    float width(float z, float y) const;       // half
    float high() const;                        // of the highest point
};

struct Kit {
    NyPart& part;
    bool    fine;
    Kit(NyPart& p, bool f) : part(p), fine(f) {}

    SimpleMeshData& metal() { return part.of(NySkin::Metal); }
    SimpleMeshData& cloth() { return part.of(NySkin::Plaster); }
    SimpleMeshData& glow()  { return part.glow; }

    void shell(const Shell& s);
    // Laid on a shell's side, e = 1 the right, -1 the left, 0 both. Corners as seen
    // from the right: lower front, lower back, upper back, upper front.
    void patch(const Shell& s, int e, P2 a, P2 b, P2 c, P2 d, const Vec3& col, float proud = 0.008f);
    void window(const Shell& s, int e, P2 a, P2 b, P2 c, P2 d);       // glass in a black surround
    void seam(const Shell& s, int e, float z, float y0, float y1);    // the gap of a door
    void stripe(const Shell& s, int e, float z0, float z1, float y0, float y1, const Vec3& col);
    // Laid on the slope between two points of the top line: a windscreen.
    void slope(const Shell& s, P2 low, P2 high, float in, const Vec3& col, float proud = 0.008f);
    void screen(const Shell& s, P2 low, P2 high, float in);           // glass, surround and wipers

    // Letters 7 cells high, `size` metres; centred on `at`, read along `right`.
    void letters(const Vec3& at, const Vec3& right, const Vec3& up, float size, const std::string& text, const Vec3& col, float room = 1e9f);      // smaller, to fit `room` metres
    // The same on both sides of a body `x` metres from its middle.
    void sides(float x, float y, float z, float size, const std::string& text, const Vec3& col, float room = 1e9f);

    void box(float x, float y, float z, float hx, float hy, float hz, const Vec3& col) { nymesh::box(metal(), Vec3(x, y, z), Vec3(hx, hy, hz), col); }
    void pair(float x, float y, float z, float hx, float hy, float hz, const Vec3& col) { for (float e : { -1.0f, 1.0f }) box(e * x, y, z, hx, hy, hz, col); }
    void bar(const Vec3& a, const Vec3& b, float r, const Vec3& col, int sides = 6);        // round, no caps when thin
    void bars(Vec3 a, Vec3 b, float r, const Vec3& col);              // and its mirror image across x
    // A box with its upright edges cut off: tanks, lockers, lamps housings.
    void soft(const Vec3& c, const Vec3& h, float cut, const Vec3& col);
    void mirror(float x, float y, float z, float high);               // on its arm, both sides
    void plate(float y, float z, float face, const std::string& text);
    void grille(float y0, float y1, float half, float z, int bars, const Vec3& frame);
    void rung(float x0, float x1, float y, float z, const Vec3& col); // a step
    // Something turned about the x axis: (x, r) from one side to the other.
    void turned(const Vec3& c, const std::vector<nymesh::Ring>& xr, const Vec3& col, int sides);

    void smooth(float crease = 0.62f);   // rounds the shading across shallow edges, radians
};

enum class Hub { Lorry, Dual, Car, Van, Spoked, Moped, Wood };
void wheel(Kit& k, float r, float width, Hub hub, const Vec3& paint = ink::silver);

// Lamp glass, both sides at once: x from the middle, facing z * face.
void lens(NyPart& p, float x, float y, float z, float w, float h, float face, const Vec3& col);
void lensOne(NyPart& p, const Vec3& c, float w, float h, const Vec3& out, const Vec3& col);
// A lamp that is seen from all round.
void lensBox(NyPart& p, const Vec3& c, const Vec3& half, const Vec3& col);

// A lorry's front half, from the windscreen to the wall behind the seats.
struct Cab {
    float front, back;                   // z
    float floor, sill, head;             // bottom of the body, of the windows, the roof
    float wide;
    float bonnet = 0.0f;                 // how far the bonnet reaches in front of the screen; 0: flat front
    float hood = 0.0f;                   // its height
    float axle, wheel;
    Vec3  col, low;                      // paint, and below the door handles
    int   doors = 1;                     // 2: a crew cab
};
Shell cab(Kit& k, const Cab& c);

// Somebody sitting or standing. Points in the vehicle's space.
struct Figure {
    Vec3 hip, chest, head;               // the middle of the hips, between the shoulders, the skull
    Vec3 hand[2];                        // left, right
    Vec3 foot[2];
    bool legs = true;                    // false: pedalling, somebody else adds them
    Vec3 coat = ink::navy, trousers = ink::dark, skin = ink::skin, hat = ink::black;
    int  hatKind = 0;                    // 0 hair, 1 crash helmet, 2 cycling helmet, 3 top hat, 4 hard hat
    float girth = 1.0f;
};
void figure(Kit& k, const Figure& f);         // all of it; or without what is on the head, and that alone
void figureBody(Kit& k, const Figure& f);
void figureHat(Kit& k, const Figure& f);
void limb(Kit& k, const Vec3& a, const Vec3& b, float ra, float rb, const Vec3& col);
// The two halves of a leg that something else moves, hung from the origin down -y.
void legPieces(WagonModel& m, const Vec3& hip, float apart, const Vec3& foot, float rise, float reach, float b1, float b2,
               const Vec3& trousers, const Vec3& shoe);

// The pieces of a model, and the shorthand its makers use.
struct Maker {
    WagonModel& m;
    WagonSize   size;
    int         look;
    struct Sitting { Figure as; WagonSitter who; WagonMove move = WagonMove::Fixed; bool absent = false; };
    std::vector<Sitting> people;         // made into pieces of their own when the rest is done: makeWagon()
    // Somebody on it. In the far mesh a figure like everything else; near by one that can make room.
    void person(Kit& k, const Figure& f, WagonSitter who = WagonSitter(), WagonMove move = WagonMove::Fixed, bool absent = false) {
        if (!k.fine) { figure(k, f); return; }
        who.hip = f.hip; who.chest = f.chest; who.head = f.head; who.hat = f.hatKind;
        for (int i = 0; i < 2; ++i) { who.hand[i] = f.hand[i]; who.foot[i] = f.foot[i]; }
        people.push_back({ f, who, move, absent });
    }
    // `draw` is called twice: for the near body, and for the far mesh.
    template <class F> void body(F draw, bool behind = false) {
        WagonPiece p;
        p.part.range = 420.0f;
        p.behind = behind;
        Kit near_(p.part, true);
        draw(near_);
        near_.smooth();
        m.pieces.push_back(std::move(p));
        Kit far_(behind ? m.farTrailer : m.whole, false);
        draw(far_);
    }
    // A wheel on both ends of each axle; the outer face `x` from the middle.
    void wheels(const std::vector<float>& axles, float x, float width, Hub hub, WagonMove move, bool behind = false, const Vec3& paint = ink::silver, float r = 0.0f);
    template <class F> WagonPiece& piece(WagonMove move, F draw, float range = 200.0f) {
        WagonPiece p;
        p.move = move;
        p.part.range = range;
        Kit k(p.part, true);
        draw(k);
        k.smooth();
        m.pieces.push_back(std::move(p));
        return m.pieces.back();
    }
    // Lamp glass that is on or off as a whole.
    template <class F> WagonPiece& lamps(WagonMove move, F draw) {
        WagonPiece p;
        p.move = move;
        p.always = true;
        p.part.range = 420.0f;
        p.part.lit = move != WagonMove::Head;
        draw(p.part);
        m.pieces.push_back(std::move(p));
        return m.pieces.back();
    }
    // The usual ones: head and tail, brake, indicators at the four corners.
    struct Lights { float headX, headY, headZ, tailX, tailY, tailZ, w = .13f, h = .09f; bool single = false; };
    void lights(const Lights& l);
};

// NyWagonLorries.cpp, NyWagonCity.cpp, NyWagonCars.cpp, NyWagonBuses.cpp, NyWagonCycles.cpp, NyWagonHorse.cpp
void boxLorry(Maker& m);   void artic(Maker& m);     void tanker(Maker& m);    void flatbed(Maker& m);
void mixer(Maker& m);      void tow(Maker& m);
void refuse(Maker& m);     void sweeper(Maker& m);   void fireEngine(Maker& m); void ambulance(Maker& m);
void patrolCar(Maker& m);  void patrolVan(Maker& m); void foodTruck(Maker& m);
void schoolBus(Maker& m);  void coach(Maker& m);
void motorcycle(Maker& m); void scooter(Maker& m);   void courier(Maker& m);   void pedicab(Maker& m);
void carriage(Maker& m);
// A private car's body, for the tow truck to carry.
void saloon(Kit& k, const Vec3& paint);

} // namespace nywagon
} // namespace pm
