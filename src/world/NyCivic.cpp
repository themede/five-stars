#include "NyCivic.h"
#include "NyCivicParts.h"

namespace pm { namespace nyciv {
namespace {
// Building lines are at z 171 and 309 and x 442 and 618; a hand's breadth is left to
// the neighbours so that no two walls lie in one plane.
const Lot kLots[(int)Civic::Count] = {
    { "PRECINCT",    -303.0f, -253.2f, 266.2f, 309.0f, 0, precinct },
    { "HOSPITAL",     562.0f,  618.0f, 200.4f, 228.2f, 3, hospital },
    { "FIRE HOUSE",   292.70f, 303.30f, 266.2f, 309.0f, 0, firehouse },
    { "THEATRE",      149.62f, 174.37f, 252.0f, 309.0f, 0, theatre },
    { "JAZZ CELLAR",  306.51f, 314.01f, 171.0f, 195.0f, 1, cellar },
    { "CINEMA",       442.0f,  486.0f, 252.2f, 280.0f, 2, cinema },
    { "HOTEL",         16.28f,  28.41f, 252.2f, 309.0f, 0, hotel },
    { "SCHOOL",       574.0f,  618.0f, 251.6f, 280.0f, 3, school },
    { "BATHS",         87.06f,  99.73f, 171.0f, 227.8f, 1, bath },
    { "POST OFFICE",  394.46f, 406.74f, 267.0f, 309.0f, 0, postOffice },
    { "BANK",         244.18f, 256.82f, 171.0f, 212.0f, 1, bank },
    { "TELEVISION",   442.0f,  486.0f, 200.4f, 228.0f, 2, studio },
};
}
const Lot& lotOf(Civic c) { return kLots[(int)c]; }
nya::Plan planOf(const Lot& l) {
    nya::Plan p{ NyBlock(), nya::Plan::West };
    const float w = l.x1 - l.x0, d = l.z1 - l.z0;
    switch (l.front) {
    case 0:  p.o = Vec3(l.x1, 0, l.z1); p.r = Vec3(-1, 0, 0); p.in = Vec3(0, 0, -1); break;
    case 1:  p.o = Vec3(l.x0, 0, l.z0); p.r = Vec3(1, 0, 0);  p.in = Vec3(0, 0, 1);  break;
    case 2:  p.o = Vec3(l.x0, 0, l.z1); p.r = Vec3(0, 0, -1); p.in = Vec3(1, 0, 0);  break;
    default: p.o = Vec3(l.x1, 0, l.z0); p.r = Vec3(0, 0, 1);  p.in = Vec3(-1, 0, 0); break;
    }
    p.w = l.front < 2 ? w : d; p.deep = l.front < 2 ? d : w;
    return p;
}
} // namespace nyciv

void buildNyCivic(const NewYork&, const RoadNet&, NyDetail& out) {
    for (int i = 0; i < (int)nyciv::Civic::Count; ++i) {
        const nyciv::Lot& l = nyciv::lotOf((nyciv::Civic)i);
        l.build(nyciv::planOf(l), out);
    }
}
} // namespace pm
