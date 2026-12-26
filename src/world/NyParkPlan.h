// NyParkPlan.h - what the park's files share: the ground they build on, and the
// meshes that are used both standing still and by the mover.
#pragma once
#include "NyHarbourKit.h"
#include "NyPark.h"

namespace pm {
namespace nypark {
using namespace nykit;

const Vec3 kIron(.05f, .07f, .06f), kGreen(.05f, .13f, .08f), kOak(.42f, .29f, .17f), kStone(.56f, .53f, .46f), kSchist(.26f, .26f, .27f),
           kBronze(.17f, .23f, .18f), kGravel(.50f, .44f, .34f), kWhite(.68f, .68f, .65f), kCopper(.22f, .40f, .34f), kLeaf(.55f, .75f, .40f), kGilt(.58f, .44f, .15f);

struct Lawn {
    NyDetail& d;
    const NyBlock& b;
    Vec3 c;                                    // the fountain
    NyPatches big{ 60.0f, 0.0f }, fine{ 40.0f, 85.0f };
    uint32_t rng = 0x9A2Cu;
    struct Keep { float x0, z0, x1, z1; };
    std::vector<Keep> keep;                    // ground that is spoken for
    std::vector<std::vector<Vec3>> walks;      // centre lines of the winding paths
    std::vector<Vec3> shore;                   // the pond's edge
    NyGreenPlan plan;                          // for the ground that is grown (NyGreen)

    SimpleMeshData& of(const Vec3& p, NySkin s) { return big.at(p).of(s); }
    SimpleMeshData& small(const Vec3& p, NySkin s) { return fine.at(p).of(s); }
    float toTree(const Vec3& p) const;
    float toWalk(const Vec3& p) const;         // winding or straight, to the middle of it
    bool  straight(const Vec3& p, float m) const;   // on one of the block's own paths, or within m
    bool  taken(const Vec3& p, float m) const;
    // The nearest place to p with `r` metres clear all round.
    Vec3  settle(const Vec3& p, float r) const;
    void  paving(const Vec3& c, float hx, float hz, const Vec3& col, float y = 0.045f);
    void  disc(const Vec3& c, float r, const Vec3& col, float y = 0.045f);
};
void buildPond(Lawn& l);
void buildBoathouse(Lawn& l);
void buildCarousel(Lawn& l);
void buildBandstand(Lawn& l);
void buildGlasshouse(Lawn& l);
void buildFolly(Lawn& l);
void buildPlayground(Lawn& l);
void buildCourt(Lawn& l);
void buildChess(Lawn& l);
void buildZoo(Lawn& l);
void buildStatues(Lawn& l);

// Prancing, a metre and a half at the shoulder, standing on y = 0, facing +z.
NyPart horse(const Vec3& coat, const Vec3& mane, const Vec3& tack, bool saddled);
NyPart person(const Vec3& all, int stance);    // a statue of one, 1.8 m
NyPart seaLion(bool swimming);
NyPart rowboat(const Vec3& paint, bool rower); // 3.6 m, bow to +z, afloat at y = 0; the oars are apart
}
} // namespace pm
