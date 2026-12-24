// What grew or was worn: wood, bark, leaves, skin, cloth, leather, hair.
#pragma once
#include "organic_wood.h"
#include "organic_bark.h"
#include "organic_leaves.h"
#include "organic_hide.h"
#include "organic_hair.h"
#include "organic_cloth.h"

namespace materials {
// Skin, hair and cloth are tinted by the character's palette in the shader, so
// they stay neutral. Oak, bark and foliage are divided by their mean colour and
// multiplied by the object's: keep that mean where it is.
inline void addOrganic(std::vector<TileRecipe>& out) {
    using namespace pm::tiles;
    out.insert(out.end(), {
        surface(pm::tiles::wood,.010f,[](float u,float v,int s,Pixel& p){grown::oak(u,v,s,p,pm::tiles::wood.metres);}),
        surface(bark,.030f,[](float u,float v,int s,Pixel& p){grown::furrowed(u,v,s,p,bark.metres);}),
        grown::drawn(planeBark,1,.012f,grown::drawPlaneBark),
        grown::drawn(foliage,2,.016f,[](Swatch& s,float L,int seed){grown::drawLeaves(s,L,seed,grown::Bush());}),
        grown::drawn(pm::tiles::skin,2,.0006f,grown::drawSkin),
        grown::drawn(cloth,2,.0015f,grown::drawWool),
        grown::drawn(denim,2,.0008f,grown::drawDenim),
        grown::drawn(pm::tiles::leather,2,.0012f,grown::drawLeather),
        grown::drawn(hair,3,.0009f,grown::drawHair),
        surface(greyPlanks,.012f,[](float u,float v,int s,Pixel& p){grown::greyBoards(u,v,s,p,greyPlanks.metres);}),
        surface(paintedPlanks,.010f,[](float u,float v,int s,Pixel& p){grown::paintedBoards(u,v,s,p,paintedPlanks.metres);}),
        surface(walnut,.006f,[](float u,float v,int s,Pixel& p){grown::varnished(u,v,s,p,walnut.metres);}),
        grown::drawn(jersey,2,.0006f,grown::drawJersey),
        grown::drawn(canvas,2,.0010f,grown::drawCanvas),
        grown::drawn(tweed,2,.0010f,grown::drawTweed),
        grown::drawn(corduroy,2,.0018f,grown::drawCorduroy),
        grown::drawn(pm::tiles::suede,2,.0005f,grown::drawSuede),
    });
}
} // namespace materials
