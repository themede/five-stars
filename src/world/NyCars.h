// =============================================================================
//  NyCars.h - the cars of the city: thirty one invented models, from a
//  1957 saloon with fins to an electric two-seater.
//
//  Each is grown from about forty numbers by one generator, three
//  times over: about 6000 triangles for a car one stands beside, 1200 for one across
//  the street, 300 for one down the block. What parks at a kerb (CurbCars) and what
//  drives past (Traffic) is made of the same pieces, so a parked car can drive off.
//
//  Space: x right, y up, +z forward, metres, the origin on the ground under the
//  middle of the car. No device: CurbCarsRender puts the meshes on the card.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "../render/MeshBuilder.h"
#include "../render/Renderer.h"

namespace pm {

enum class NyCarId : int {
    Pip = 0, Minnow, Wisp, Errand, Halden, Civility, Cordelia, Baronet, Homestead, Outfield, Evensong, Quillon, Razorbill, Cormorant,
    Promenade, Skylight, Moonliner, Tamarack, Escarpment, Drover, Haymaker, Stevedore, Packhorse, Longshore, Tallboy, Breadbox,
    Lollop, Fareway, Embassy, Requiem, Trestle, Spare, Count
};
constexpr int kNyCars = (int)NyCarId::Count;
constexpr int kNyCarLods = 3;
constexpr int kNyCarLooks = 2;           // 0 washed and whole, 1 lived in: dirt, dents, a rack, a sticker, a grey door

enum class NyCarSort : int { Small = 0, Saloon, Large, Estate, Coupe, Open, Sports, Tall, Pickup, Van, Lorry, Cab, Special };

struct NyCarInfo {
    const char* make;
    const char* name;
    int   year;
    NyCarSort sort;
    float len, wide, high;               // the box round it, mirrors left out
    float axleF, axleR, wheel, track;    // z of the axles, radius, half the track
    float mass;                          // kg
    float common;                        // how many stand at the kerb, against the others
    Vec3  paint[4];                      // the colours it is sold in
    float belt = 0, cabF = 0, cabR = 0;  // for boxes round it: height of the lower one, and from where to where the upper one stands
};
const NyCarInfo& nyCarInfo(NyCarId id);
// The game puts its own cars in place of these (game/StreetFleet): then both questions,
// nyCarInfo() and makeNyCar(), are answered by them. Before anything has asked.
struct NyCarModel;
void setNyCars(const NyCarInfo& (*info)(NyCarId), NyCarModel (*make)(NyCarId, int lod, int look));
bool nyCarsTheirOwn();                   // nobody has

enum class NyCarPane : int { Screen = 0, Rear, Left, Right, Count };
enum class NyCarLamp : int { Head = 0, Tail, Stop, TurnLeft, TurnRight, Count };
constexpr int kNyCarPanes = (int)NyCarPane::Count;
constexpr int kNyCarLamps = (int)NyCarLamp::Count;

struct NyCarModel {
    NyCarId id = NyCarId::Pip;
    int     lod = 0, look = 0;
    SimpleMeshData paint;                // white: multiply by the car's colour
    SimpleMeshData trim;                 // rubber, plastic, cloth, plates: its own colours
    SimpleMeshData gloss;                // chrome, lamp glass and, on the coarser two, dark windows
    SimpleMeshData wheels;               // all four where they stand
    SimpleMeshData wheel;                // one, about its hub, the outer face towards +x. Not on the coarsest
    SimpleMeshData pane[kNyCarPanes];    // glass to see through, only on the finest
    SimpleMeshData shard[kNyCarPanes];   // what is left in the frame when it is broken
    SimpleMeshData lit[kNyCarLamps];     // drawn over the lamp when it shines. Not on the coarsest
    Vec3  wheelAt[4];                    // hubs: front left, front right, rear left, rear right
    Vec3  headAt[2], tailAt[2];          // the middle of the lamps, left and right
    Vec3  ticketAt, ticketUp;            // where a warden tucks the ticket, and the slope of the glass there
    Vec3  seat, rim;                     // the driver's hip on his cushion and the hub of his steering wheel. On the finest only
    Vec3  rimAxis;                       // out of that wheel towards the driver ...
    float rimR = 0;                      // ... and its radius; 0: not said
    size_t tris() const;                 // of one that stands at the kerb
};
NyCarModel makeNyCar(NyCarId id, int lod, int look);

// Everything of a car in one mesh with its colour baked in, moved to where it stands:
// what a whole street of far ones is merged from.
void appendNyCar(SimpleMeshData& to, const NyCarModel& m, const Mat4& at, const Vec3& paint);

// Loose things that go with a parked car.
SimpleMeshData makeNyCarClamp();         // round the hub of a wheel, outer face towards +x
SimpleMeshData makeNyCarTicket();        // flat on the glass: x across, y up it
SimpleMeshData makeNyCarCrumbs();        // broken glass on the ground, a metre across

} // namespace pm
