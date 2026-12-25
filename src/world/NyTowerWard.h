// =============================================================================
//  NyTowerWard.h - what the two halves of the hospital share: colours, beds and what
//  stands round them, desks with a nurse behind. NyTowerWard.cpp has the storeys where
//  people lie, NyTowerClinic.cpp those where something is done to them.
// =============================================================================
#pragma once
#include "NyTowerWing.h"

namespace pm { namespace nytower { namespace wing {

struct Care {
    RoomLook hall, lobby, stair, tiled, ward, room, clean, plain, soft;
    Vec3     tone, blanket, wood;
};
Care care(const Storey& k);
DoorSpec wardDoor(const Care& c, const char* label, bool locked = false, float wide = 1.10f);

// ---- round a bed ----
struct Patient {
    const char* who = "patient";
    float  side = 1.0f;                                       // the locker, along x
    bool   empty = false, visited = false, drip = false, screen = false, cot = false;
    float  ask = 1.50f;                                       // where one stands to keep them company
    int    id = 0;                                            // of the visit
    Vec3   blanket = Vec3(.38f, .52f, .54f);
};
void sickBed(Storey& k, const Face& f, const Patient& p);    // its head on the wall at d = 0
void bedCurtain(Storey& k, const Face& f, float half, float deep, float open, float side, const Vec3& col);
void station(Storey& k, const Face& f, float wide, const Care& c, const char* ask, const char* who, int id);
void seatRow(Storey& k, const Face& f, float x0, float x1, const Vec3& a, const Vec3& b, const char* who, float from, float to);
void couch(Storey& k, const Face& f, const Vec3& cloth);      // to be looked at on: against a wall, its long side
void lightBox(Storey& k, const Face& f, float x, float y, int bone);
void cupboard(Storey& k, const Face& f, float a, float b, const Vec3& col, uint32_t seed);     // glass doors, bottles behind
void skeleton(Storey& k, const Face& f);
void fridge(Storey& k, const Face& f, float x, const Vec3& inside);

// ---- small rooms of every ward ----
enum Closet { Way = 0, Linen, Sluice, Drugs, Pantry, BathRoom, Stores, Notes, Cleaner, Sister };
void closets(Storey& k, const Celled& all, const Care& c);
void treatment(const Den& d, const Care& c, int kind);       // 0 general, 1 eyes, 2 plaster, 3 teeth, 4 blood, 5 dressings
void dayRoom(const Den& d, const Care& c, bool children);

// ---- storeys: NyTowerWard.cpp ----
void wardFloor(Storey& k, const Care& c, const Ring& r);
void intensiveFloor(Storey& k, const Care& c, const Ring& r);
void childrenFloor(Storey& k, const Care& c, const Ring& r);
void maternityFloor(Storey& k, const Care& c, const Ring& r);
void privateFloor(Storey& k, const Care& c, const Ring& r);
void physioFloor(Storey& k, const Care& c, const Ring& r);
// Beds head on to walls that stand out from the windows, a bay between every two of the cuts.
struct BedLook { const char* who = "patient"; int perSide = 2; float pitch = 2.45f, open = .8f, full = .85f; bool glass = false, cot = false, infants = false, oneSide = false, wired = false; };
void bedBays(const Den& h, const Care& c, int wall, const std::vector<Bay>& cuts, const BedLook& l);
// Two rows with a passage of their own between: rooms at the windows, small ones toward the corridor.
struct Track { Den hall; std::vector<Den> sun; Celled inner; };
Track track(Storey& k, const Ring& r, const Care& c, int wall, float a, float b, float sun, float hall, float want, const RoomLook& l, const char* name, const std::vector<Cell>& list, float doorWide = 1.1f);

} } } // namespace pm::nytower::wing
