// NyCarsList.h - how the cars in NyCarsList.cpp and NyCarsWork.cpp begin.
#pragma once
#include "NyCarsKit.h"

namespace pm {
namespace nycars {

struct paint {                                           // what the makers mixed
    static const Vec3 white, black, silver, graphite, red, wine, navy, blue, sky, green, mint, cream, tan, brown, gold, orange, yellow, cab, lime, teal;
};
Shape start(const char* make, const char* name, int year, NyCarSort sort, float len, float wide, float high, float axleF, float axleR, float wheel, float mass, float common,
            const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d);
void screens(Shape& s, float z0, float z1, float z2, float z3, float roofHalf);
void chrome(Shape& s, Bumper b);
void seventies(Shape& s);
void eighties(Shape& s);
void modern(Shape& s);

Shape haymaker();
Shape stevedore();
Shape packhorse();
Shape longshore();
Shape tallboy();
Shape breadbox();
Shape lollop();
Shape fareway();
Shape embassy();
Shape requiem();
Shape trestle();

} // namespace nycars
} // namespace pm
