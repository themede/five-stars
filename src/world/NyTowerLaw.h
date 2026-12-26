#pragma once
// NyTowerLaw.h - what the two files of Quarrier House share: its colours, its doors and the few
// pieces that stand on the firm's own floors as well as on those it lets.
#include "NyTowerTrading.h"
#include <cmath>
#include <cstdio>

namespace pm { namespace nytower { namespace quarrier {
using namespace nymesh;
using namespace towercore;
enum Use { Reception = 1, Conference, Library, Court, WarRoom, Practice, Records, Night, Refectory, Doctors, Consulate, Plant, Senior };
using corliss::Open;
using corliss::lightLines;
using corliss::woodDoor;
using corliss::steelDoor;

const char* const kPartners[] = { "H. QUARRIER", "A. PELL", "J. STURGESS", "M. OKONEDO", "R. VANE", "D. LISSOM", "P. ACHTERBERG", "C. MARLOWE", "E. TANNENBAUM", "F. DRISCOLL", "S. IVERNE", "L. CATESBY", "T. HOLROYD", "B. SARKANY", "W. FENWICK", "G. OSTROM",
    "I. MAKEPEACE", "N. DELACOUR", "V. HARGREAVE", "O. BRANDT", "K. WESTLAKE", "U. PRENTISS", "Y. ABERNATHY", "J. CORRIGAN" };
constexpr int kPartnerCount = (int)(sizeof kPartners / sizeof kPartners[0]);
const Vec3 kBench(.24f, .13f, .065f), kBaize(.05f, .17f, .10f), kOxblood(.21f, .045f, .04f), kBrief(.40f, .27f, .15f);

inline float midU(const Box3& b) { return .5f * (b.u0 + b.u1); }
inline float midV(const Box3& b) { return .5f * (b.v0 + b.v1); }
inline bool longU(const Box3& b) { return b.u1 - b.u0 > b.v1 - b.v0; }
inline float halfLong(const Box3& b) { return .5f * std::max(b.u1 - b.u0, b.v1 - b.v0); }

struct Looks { RoomLook hall, lobby, stair, tiled, room, dark, plain; Vec3 cloth; };

Looks looks(const Storey& k);
DoorSpec glazed(const char* label, bool locked = false);
void beginRing(Storey& k, const Looks& l, bool rich);
void endRing(Storey& k, const Ring& r, bool pictures);
void table(Storey& k, const Face& f, float hx, float hz, const Vec3& top, float high = .75f);
void readingTable(Storey& k, const Face& f, float hx, const char* who);
void flag(Storey& k, const Vec3& foot, const Vec3& a, const Vec3& b);
void cot(Storey& k, const Face& f, const char* name, int id);

// ---- NyTowerLawLets.cpp ----
void refectoryFloor(Storey& k, const Looks& l);
void doctorsFloor(Storey& k, const Looks& l);
void consulateFloor(Storey& k, const Looks& l);
} } } // namespace pm::nytower::quarrier
