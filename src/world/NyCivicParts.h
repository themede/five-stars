// NyCivicParts.h - the lots of the twelve buildings, and who builds on each. For
// NyCivic*.cpp and their test; nobody else needs it.
#pragma once
#include "NyLandmarksAKit.h"

namespace pm { namespace nyciv {

enum class Civic : int { Precinct = 0, Hospital, Firehouse, Theatre, Cellar, Cinema, Hotel, School, Bath, PostOffice, Bank, Studio, Count };

// The lot as the world has it, and the way its front looks: 0 north, 1 south, 2 west, 3 east.
struct Lot {
    const char* name;
    float x0, x1, z0, z1;
    int   front;
    void (*build)(const nya::Plan& plan, NyDetail& out);
};
const Lot& lotOf(Civic c);
nya::Plan planOf(const Lot& l);
inline nya::Plan planOf(Civic c) { return planOf(lotOf(c)); }

// What NyCivicMove moves, in the plan of the building it is in: the cinema screen, the
// theatre curtain, the revolving door of the hotel, the pool of the baths.
struct Sheet { float u0, u1, y0, y1, v; };
const Sheet kScreen{ 6.6f, 21.2f, 1.75f, 8.35f, 41.85f };
const Sheet kHouseCurtain{ 6.55f, 20.65f, 1.12f, 8.45f, 46.3f };
const Vec3  kRevolving(4.7f, .15f, 1.15f);          // u, floor, v
const Sheet kPool{ 2.6f, 10.07f, .15f, 1.18f, 0 };    // v from kPoolV0 to kPoolV1
const float kPoolV0 = 23.0f, kPoolV1 = 47.0f;

void precinct(const nya::Plan& plan, NyDetail& out);
void hospital(const nya::Plan& plan, NyDetail& out);
void firehouse(const nya::Plan& plan, NyDetail& out);
void theatre(const nya::Plan& plan, NyDetail& out);
void cellar(const nya::Plan& plan, NyDetail& out);
void cinema(const nya::Plan& plan, NyDetail& out);
void hotel(const nya::Plan& plan, NyDetail& out);
void school(const nya::Plan& plan, NyDetail& out);
void bath(const nya::Plan& plan, NyDetail& out);
void postOffice(const nya::Plan& plan, NyDetail& out);
void bank(const nya::Plan& plan, NyDetail& out);
void studio(const nya::Plan& plan, NyDetail& out);

} } // namespace pm::nyciv
