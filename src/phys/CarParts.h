// =============================================================================
//  CarParts.h - what hangs, what falls off, and what breaks.
//
//  A lattice bends and tears; this says what that means for the PARTS a car
//  is made of (VehicleDef). It knows no doors and no bonnets, only how each
//  part is held (lat.groupOfPart gives its nodes, the kinds of the beams that
//  tie them to the rest say what each one is for):
//
//    on       as it was made
//    loose    its latch has torn (every Latch beam), or its hinges have and it
//             is on its latch, or of all its bolts there are those in one spot
//             left (a bumper by one end): what is left of its fasteners is a
//             line it turns about. Beams that only held a shut panel down on
//             its stops go with the latch. A door on rails slides along them
//    off      every fastener has torn (Hinge, Latch, Mount; for a part without
//             any, everything but the stops): its nodes are cut out of the
//             lattice into a SoftBody of its own, dents and speed and all,
//             which lands, slides, settles and sleeps. What it carries goes
//             with it: the window and the mirror with their door, the doors
//             with their cab
//
//  A wheel is held by CarHybrid's rule (too little of its mounts left) and
//  leaves as a rigid disc that keeps its spin and rolls away.
//
//  A loose panel swings from the car's own motion, gravity and the air. While
//  the lattice is awake its nodes do that by themselves. Asleep, the panel is
//  a rigid body with one degree of freedom, its line of hinges, driven by the
//  same things and stopped where the lattice's own beams would stop it (the
//  Support beams it rests on, the strap that stops it opening); what it does
//  to the car is handed to the car. The two hand over to each other at every
//  switch, angle and speed.
//
//  Glass and lamps break on what their frames go through. Laminated glass
//  cracks and stays in its frame, tempered glass is gone. Each breaks once.
// =============================================================================
#pragma once
#include <memory>
#include <vector>
#include "CarHybrid.h"
#include "CarSystem.h"

namespace pm {

enum class PartState : uint8_t { On = 0, Loose, Off };
enum class GlassState : uint8_t { Whole = 0, Cracked, Burst };

class CarParts : public CarSystem {
public:
    ~CarParts() override;

    // ---- asking (part: index into VehicleDef::parts) -----------------------
    // Of a part with no nodes of its own, what carries it.
    PartState  state(int part) const;
    GlassState glass(int part) const;       // Whole for what is not glass
    bool       lampBroken(int part) const;
    // How far a loose part stands open, radians from where it shuts (0: shut);
    // metres for a door that slides.
    float      opening(int part) const;
    // What it takes to open a hinged part once its latch lets go, N at its far
    // edge: its hinges' own friction as built, hundreds where a bent frame has
    // it wedged (a man pulls some 400), kNoOpening where its hinges are bent
    // out of line or it has run into the metal beside it.
    float openingForce(int part) const;
    static constexpr float kNoOpening = 1.0e9f;
    // Where a node of the car's lattice is now, on the car or on whatever has
    // come off it (a wheel's nodes turn with the wheel). What draws a part asks
    // this for the nodes the part is bound to and need not know what happened.
    Vec3 nodePos(int node) const;
    // What came off, for whoever wants to push it about: the part's own body,
    // or the one that took it along; null while it is on the car.
    const SoftBody* piece(int part) const;
    int  pieceCount() const { return (int)m_pieces.size(); }
    // A wheel that came off: index into PhysWorld::rigids(), -1 while it is on.
    int  wheelBody(int station) const { return m_wheelBody[station]; }

    // ---- doing -------------------------------------------------------------
    // As the crash does it: a shot latch, a hand that pulls the door off, a
    // stone through the glass.
    void unlatch(int part);
    void tearOff(int part);                 // glass and lamps in something else break instead
    void tearWheel(int station);            // off with the next step
    void breakGlass(int part, const Vec3* at = nullptr);   // `at`: where it was hit, world

    void attach(CarHybrid& car) override;
    void detach(CarHybrid& car) override;
    void beforeStep(CarHybrid& car, float dt) override;
    void afterStep(CarHybrid& car, float dt) override;
    void repair(CarHybrid& car) override;
    void save(std::vector<float>& out) const override;
    bool load(CarHybrid& car, const float* in, int count) override;

    // ---- thresholds (docs/physics/STATUS.md, Ф6) ---------------------------
    // How hard one node of a pane's frame was jerked against the car within one
    // outer step, how far the frame has gone out of true (burstBend below), and
    // the blow the whole car took: its speed against its own mean of the last
    // tenth of a second, all it sees of the bags and heads that reach the
    // glass. How far the beams about the frame flowed says nothing: the cowl's
    // does as much along a wall at 60 as in one. Over eight vehicles a scrape at
    // 60 is a blow of up to 4 and one at 100 of 8.5, a wall met square at 30
    // of 7 to 8.7, at 60 of 10 and more.
    float crackJerk = 8.0f, crackBend = 0.012f, crackBlow = 9.0f;    // laminated; m/s, m, m/s
    // Tempered; m/s. Ф6 had 5 from the bare lattice. Measured again on the
    // whole car, four kinds of it: into a wall at 60 at most 5.9 but for the
    // sports car's 9; side on into a post at 30, 7.5 to 12 beside it and at
    // most 6.3 on the far side, where the glass stays in.
    float burstJerk = 7.5f;
    // ... or how far its frame has gone out of true, m between any two of its
    // corners, and stayed there: tempered glass does not bend with it, but it
    // does ride out a body that springs back, in its rubber. Over six vehicles
    // in walls and posts at 30 to 80 a body springs past 40 mm for up to
    // 130 ms and is back; one that is bent stays past it.
    float burstBend = 0.04f;
    float burstBendTime = 0.15f;          // s
    float lampTouch = 15.0f, glassTouch = 60.0f;     // J of a rub on the thing itself, in one Scrape
    float lampBend = 0.015f, lampJerk = 8.0f;        // a side of its triangle, m; m/s
    // What each has been through at worst so far, whether it broke or not.
    float glassStretch(int part) const;
    float glassJerk(int part) const;

private:
    // A part with nodes of its own.
    struct Item {
        int part = -1, group = -1;
        int parent = -1;                  // the nearest ancestor that is an item
        std::vector<int> nodes;           // its own and those of every item it carries
        std::vector<int> hinge, latch;    // its fasteners (a Mount counts as a hinge)
        std::vector<int> press;           // the rest that ties it on; torn with the latch
        std::vector<int> stops;           // Support and Limit beams to the rest
        std::vector<int> keep;            // what makes its hinges hinges once it hangs: addKeepers
        std::vector<int> tris;            // skin within it: what the air pushes
        // A panel is a sheet to the lattice, but what it weighs with sits
        // behind its skin: this far, along the sheet's own normal (the sum of
        // its triangles' as they wind). 0 for what is no sheet.
        float behind = 0.0f;
        PartState state = PartState::On;
        int  piece = -1;                  // what it is in once off
        // Swinging, asleep: about the line p + u, body axes. Angles from where
        // it was handed over.
        bool  slides = false;             // on rails, along u: ang and vel are metres, inertia its mass
        int   cut = 0;                    // of its bolts' beams, last step
        int   corner[2] = { -1, -1 };     // of a bumper held by the car's own front face: left, right
        bool  bolted = false;             // held at more than a line can hold, by nothing that opens
        bool  swings = false, resting = false;
        Vec3  p, u;
        float ang = 0.0f, vel = 0.0f, lo = 0.0f, hi = 0.0f, shut = 0.0f;
        float inertia = 0.0f, mass = 0.0f, still = 0.0f;
        std::vector<Vec3> base;           // its nodes as handed over
        std::vector<Vec3> rel;            // awake: their speed against the car, body axes
        PanelShape shape;                 // awake: what it keeps to
        Vec3  pushed, turned;             // its momentum against the car, last step (world)
    };
    struct Pane {
        int part = -1, glass = -1;        // def.parts, lat.glass (-1: the lattice has none for it)
        bool laminated = false;
        std::vector<int> frame, beams;    // the nodes round it, the beams that hold those
        GlassState state = GlassState::Whole;
        std::vector<Vec3> rel;            // its frame's speeds against the car, last step
        float stretch = 0.0f, jerk = 0.0f;
        int carrier = -1;                 // the item it sits in, -1 the body
        int from = -1;                    // the node of its frame that took the worst of it
        float bentFor = 0.0f;             // s its frame has been out of true
    };
    struct Lamp {
        int part = -1, lamp = -1;
        int n[3] = { -1, -1, -1 };
        float side[3] = {};               // of its triangle, as built
        bool broken = false;
        Vec3 rel[3];
        int carrier = -1;
    };
    // Where a node that has left is: node `index` of a piece, or `at` in the
    // axes of wheel `index` (piece kOnWheel).
    static constexpr int kOnWheel = -2;
    struct Where { int piece = -1, index = -1; Vec3 at; };

    void build(CarHybrid& car);
    void addStops(CarHybrid& car);
    void addStraps(CarHybrid& car);
    void addKeepers(CarHybrid& car);
    void clearPieces();
    std::vector<int> latched(const Item& it, const Vec3& p, const Vec3& u) const;
    float wedged(const Item& it, const std::vector<Vec3>& at, const Vec3& p, const Vec3& u, bool shut) const;
    bool opposes(const Item& it, const Beam& bm, const Vec3& p, const Vec3& u, float open) const;
    int  itemAt(int part) const;                    // its own item, or what carries it; -1 the body
    void loosen(CarHybrid& car, Item& it);
    void unzip(CarHybrid& car, Item& it);
    void touched(CarHybrid& car, const Vec3& at, float joules);
    void cornerIn(CarHybrid& car, Item& it);
    bool byOneEnd(CarHybrid& car, Item& it);
    void letSwing(CarHybrid& car, Item& it);        // its beams from then on
    void leave(CarHybrid& car, Item& it, bool tell);
    void wheelOff(CarHybrid& car, int k, bool tell);
    void addWheelBody(CarHybrid& car, int k, const Vec3& x, const Quat& q, const Vec3& v, const Vec3& w);
    void pushWheels();
    void addPane(CarHybrid& car, int part);
    void addLamp(CarHybrid& car, int part);
    void watch(CarHybrid& car, float dt);                     // glass and lamps, lattice awake
    void watchPieces(CarHybrid& car);               // glass that left with its door
    void settlePieces(float dt);
    void dropHung(CarHybrid& car, float dt);
    bool liesOn(const SoftBody& below, const SoftBody& piece) const;
    void breakPane(CarHybrid& car, Pane& p, const Vec3* at = nullptr);
    void breakLamp(CarHybrid& car, Lamp& l);
    void moveGlass(int item);                       // into the item's own nodes: its frame is no longer the body
    bool carries(int item, int other) const;        // other is item or rides on it
    Vec3 nodeVel(int node) const;
    Vec3 middle(const std::vector<int>& nodes) const;
    // The line an item turns about now, with its nodes at `at` (body axes),
    // turned so that opening is positive. False if what is left holds it fast.
    bool hingeLine(const Item& it, const std::vector<Vec3>& at, Vec3& p, Vec3& u) const;
    // From where it is (nodes at `at`) to where it shut, about that line.
    float toShut(const Item& it, const std::vector<Vec3>& at, const Vec3& p, const Vec3& u) const;
    float slid(const Item& it, const std::vector<Vec3>& at, Vec3& u) const;
    Vec3 outOfPlace(const Item& it, const std::vector<Vec3>& at) const;
    void hang(CarHybrid& car, Item& it);
    void swing(CarHybrid& car, Item& it, const Vec3& accel, const Vec3& spinAccel, float dt);
    void place(CarHybrid& car, Item& it, Vec3& lin, Vec3& ang) const;
    void bodyAxes(const CarHybrid& car, std::vector<Vec3>& at) const;

    CarHybrid* m_car = nullptr;
    PhysWorld* m_world = nullptr;
    std::vector<Item> m_items;            // a parent before what it carries
    std::vector<int>  m_itemOf;           // by part: its own item or -1
    std::vector<int>  m_nodeItem;         // by node: the item whose own it is, -1 the body or a wheel
    std::vector<Pane> m_panes;
    std::vector<Lamp> m_lamps;
    std::vector<std::unique_ptr<SoftBody>> m_pieces;
    std::vector<int>   m_pieceItem;       // by piece: the item that came off
    std::vector<PanelShape> m_pieceShape;
    Vec3  m_mean;                         // the car's speed over the last tenth of a second
    std::vector<float> m_pieceHung;       // s it has gone along with the car on nothing but a hooked edge
    std::vector<float> m_pieceStill;      // s it has lain still, whoever kept waking it
    std::vector<Where> m_where;           // by node
    std::vector<int>   m_map;             // scratch for cutOut
    std::vector<Vec3>  m_at;              // ... and for the nodes in body axes
    int  m_wheelBody[kMaxWheels];
    float m_wheelBehind[kMaxWheels] = {};  // its weight is this far along its axle from its middle: the hub, m
    int  m_wheelGroup[kMaxWheels];        // the rigid group each wheel uses, kept for the next time
    bool m_awake = false;                 // the lattice, last step
    bool m_anyLoose = false;
    Vec3 m_pv, m_pw;                      // the car's speeds last step
};

} // namespace pm
