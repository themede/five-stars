// What grew or was worn: wood, bark, leaves, skin, cloth, leather, hair.
#pragma once
#include "organic_wood.h"
#include "organic_bark.h"
#include "organic_leaves.h"
#include "organic_hide.h"
#include "organic_hair.h"

namespace materials {
// Neutral fibre colours are tinted by the character palette in the shader.
// Work at stitch scale first, then filter it into the requested image.
inline TileRecipe fabric(Tile spec, bool knit) {
    return {spec.name,spec.metres,spec.size,[=](int size, int seed) {
        Yarn yarn;
        yarn.col[0] = Vec3(.66f,.65f,.64f);
        yarn.col[1] = Vec3(.86f,.85f,.82f);
        yarn.col[2] = Vec3(.43f,.43f,.44f);
        yarn.mix[0] = .52f; yarn.mix[1] = .26f; yarn.mix[2] = .22f;
        yarn.seed = seed;
        Swatch cloth = knit ? knitSwatch(24,30,.004f,.0032f,.0011f,yarn,.00010f)
                             : twillSwatch(112,96,.080f/112,.080f/96,3,1,1.f,seed,.00009f);
        Swatch s;
        float L = spec.metres;
        s.begin(L,L,L/size);
        s.field([&](float x, float y, Pixel& p) {
            p = cloth.at(x*cloth.Lx/L,y*cloth.Ly/L,L/size);
            if (!knit) p.c = p.c*lerpf(.85f,.51f,p.k);
            p.c = p.c*(1+.10f*fbmTile(x/L,y/L,6,3,seed+.2f));
            p.h *= .65f;
            p.r = widen(p.r,p.var,.65f);
        });
        s.finish(knit?.0015f:.0008f);
        return s;
    }};
}

inline void addOrganic(std::vector<TileRecipe>& out) {
    using namespace pm::tiles;
    out.insert(out.end(), {
        surface(pm::tiles::wood,.010f,[](float u,float v,int s,Pixel& p){grown::oak(u,v,s,p,pm::tiles::wood.metres);}),
        surface(bark,.030f,[](float u,float v,int s,Pixel& p){grown::furrowed(u,v,s,p,bark.metres);}),
        grown::drawn(planeBark,1,.012f,grown::drawPlaneBark),
        grown::drawn(foliage,2,.016f,[](Swatch& s,float L,int seed){grown::drawLeaves(s,L,seed,grown::Bush());}),
        grown::drawn(pm::tiles::skin,2,.0006f,grown::drawSkin),
        fabric(cloth,true),
        fabric(denim,false),
        grown::drawn(pm::tiles::leather,2,.0012f,grown::drawLeather),
        grown::drawn(hair,3,.0009f,grown::drawHair),
    });
}
} // namespace materials
