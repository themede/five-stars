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
        grown::laid(pm::tiles::wood,grown::floorBoards(),.010f,.40f,grown::oak),
        grown::grew(bark,.030f,1.1f,.22f,[](float u,float v,int s,Pixel& p){grown::furrowed(u,v,s,p,bark.metres);}),
        grown::drawn(planeBark,1,.012f,grown::drawPlaneBark,1.1f),
        grown::drawn(foliage,2,.016f,[](Swatch& s,float L,int seed){
            grown::Bush b; b.leaf=grown::knob(foliage,"leaf",b.leaf,.02f,.14f,"length of a leaf, m"); b.slim=grown::knob(foliage,"slim",b.slim,.15f,.95f,"width of a leaf over its length");
            b.twigs=(int)(b.twigs*sq(.05f/b.leaf)); grown::drawLeaves(s,L,seed,b);},1.2f),
        grown::drawn(pm::tiles::skin,2,.0006f,grown::drawSkin),
        grown::drawn(cloth,2,.0015f,grown::drawWool),
        grown::drawn(denim,2,.0008f,grown::drawDenim),
        grown::drawn(pm::tiles::leather,2,.0012f,grown::drawLeather),
        grown::drawn(hair,3,.0009f,grown::drawHair),
        grown::laid(greyPlanks,grown::deckBoards(),.012f,.50f,grown::greyBoards),
        grown::laid(paintedPlanks,grown::sidingBoards(),.010f,.40f,grown::paintedBoards),
        grown::laid(walnut,grown::counterBoards(),.006f,.30f,grown::varnished),
        grown::drawn(jersey,2,.0006f,grown::drawJersey),
        grown::drawn(canvas,2,.0010f,grown::drawCanvas),
        grown::drawn(tweed,2,.0010f,grown::drawTweed),
        grown::drawn(corduroy,2,.0018f,grown::drawCorduroy),
        grown::drawn(pm::tiles::suede,2,.0005f,grown::drawSuede),
        grown::drawn(ivy,1,.030f,grown::drawIvy,1.2f),
        grown::grew(pm::tiles::plywood,.008f,1.15f,.50f,[](float u,float v,int s,Pixel& p){grown::plywood(u,v,s,p,pm::tiles::plywood.metres);}),
    });
}
} // namespace materials
