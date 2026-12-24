// Walls and what is set into them: masonry, render, metal, windows, doors.
#pragma once
#include "walls_painted.h"

namespace materials {
inline void renderCoat(float u, float v, int seed, Pixel& p) {
    float wash = fbmTile(u,v,6,5,seed+.5f);
    float trowel = fbmTile(u,v*4,9,3,seed+4.f);
    float grain = fbmTile(u,v,174,2,seed+7.f);
    float flake = sst(.32f,.39f,wash+.4f*grain);
    p.c = Vec3(.79f,.75f,.68f)*(1+.18f*wash+.055f*trowel+.12f*grain-.18f*flake);
    p.h = .004f*wash+.001f*trowel+.002f*grain-.003f*flake;
    p.r = .84f+.10f*grain+.10f*flake;
}

inline void enamel(float u, float v, int seed, Pixel& p) {
    float flecks = fbmTile(u,v,167,2,seed+1.f);
    float patina = fbmTile(u,v,9,4,seed+6.f);
    float rust = sst(.29f,.44f,patina+flecks*.55f);
    p.c = lerp(Vec3(.48f,.49f,.5f),Vec3(.63f,.42f,.25f),rust)*(1+.15f*patina+.11f*flecks);
    p.h = .00025f*flecks + .00034f*patina - .00056f*rust;
    p.r = .43f+.4f*rust+.15f*flecks;
}

// Window projections use a centred unit cube. In that mesh +V is up.
// A bevel on each sash catches the same light as the masonry outside it.
inline void sash(float u, float v, int seed, Pixel& p) {
    float x = std::min(u,1-u), y = std::min(v,1-v);
    float rim = std::min(x,y*1.48f);
    float bar = std::min(std::fabs(u-.5f)-.016f, std::fabs(v-.51f)*1.48f-.036f);
    float mullion = std::min(bar,std::fabs(fr((v-.01f)*2)-.5f)*.74f-.011f);
    float d = std::min(rim-.098f,mullion);
    float frame = sst(.002f,-.002f,d);
    float wood = fbmTile(u*3,v,29,3,seed+.2f);
    float outer = sst(.054f,.048f,rim);
    float inset = sst(.016f,.002f,std::fabs(rim-.06f));
    Vec3 enamel = lerp(Vec3(.76f,.73f,.66f), Vec3(.23f,.235f,.24f), outer);
    enamel = enamel*(1+.12f*wood-.43f*inset);
    float curtain = sst(.135f,.095f,x + .04f*v);
    float blind = sst(.75f,.77f,v)*(.55f+.20f*std::cos(160*v));
    Vec3 pane = lerp(Vec3(.17f,.225f,.256f), Vec3(.41f,.52f,.60f),v);
    pane = lerp(pane,Vec3(.55f,.57f,.56f),saturate(curtain+blind));
    pane = pane*(.64f+.36f*sst(.0f,.043f,d));
    p.c = lerp(pane,enamel,frame);
    p.h = .021f*sst(.006f,-.009f,d)+.009f*outer-.005f*inset+.00031f*wood*frame;
    p.r = lerpf(.115f,.58f+.12f*wood,frame);
}
// Thin anodised frames around a single pane. The interior shader identifies
// the transparent region by its low roughness, before rain is applied.
inline void storefrontGlass(float u, float v, int seed, Pixel& p) {
    float x = std::min(u,1-u), y = std::min(v,1-v)*1.52f;
    float edge = std::min(x,y);
    float frame = sst(.041f,.036f,edge);
    float seal = sst(.006f,.002f,std::fabs(edge-.032f));
    float streak = fbmTile(u*7,v,21,3,seed+11.f);
    float dust = (.48f+.8f*streak+.45f*fbmTile(u,v,160,2,seed+2.f))*sst(.15f,.026f,edge);
    Vec3 glass = lerp(Vec3(.125f,.175f,.207f),Vec3(.29f,.405f,.50f),v)*(1+.33f*dust+.047f*streak);
    Vec3 metal = Vec3(.235f,.249f,.26f)*(1+.22f*streak-.59f*seal+.58f*sst(.004f,0.f,std::fabs(edge-.021f)));
    p.c = lerp(glass,metal,frame);
    p.h = .012f*sst(.045f,.031f,edge)-.003f*seal+.00015f*streak*frame;
    p.r = lerpf(.087f+.125f*dust,.48f+.32f*seal,frame);
}
inline void entrance(float u, float v, int seed, Pixel& p) {
    float x = std::min(u,1-u), y = std::min(v,1-v);
    float panel = std::min(x-.17f,.43f-x);
    panel = std::min(panel, std::min(y-.095f,std::fabs(v-.48f)-.048f)*2.f);
    float trim = sst(.03f,0.f,std::fabs(panel));
    float outer = sst(.092f,.087f,std::min(x,y*2.f));
    float grain = fbmTile(u*11,v,14,3,seed+3.f);
    float brass = sst(.036f,.027f,length(Vec3(u-.86f,2*(v-.51f),0)));
    Vec3 wood = Vec3(.345f,.22f,.158f)*(1+.22f*grain+.33f*trim-.16f*sst(0,.01f,panel));
    p.c = lerp(lerp(wood, Vec3(.20f,.18f,.15f),outer),Vec3(.86f,.64f,.33f),brass);
    p.h = .013f*trim+.023f*outer+.018f*brass-.01f*sst(-.006f,.008f,panel)+.0005f*grain;
    p.r = .52f+.13f*grain-.24f*brass;
}

inline kit::Finish wall(float ao, float reach = 0, Vec3 mean = Vec3(0,0,0)) {
    kit::Finish f; f.ao = ao; f.reach = reach; f.mean = mean; return f;
}

inline void addWalls(std::vector<TileRecipe>& out) {
    using namespace pm::tiles;
    out.insert(out.end(), {
        kit::built<Brickwork>(brick, wall(.018f, 0, Vec3(.588f,.416f,.333f))),
        kit::built<Limestone>(stone, wall(.016f, .22f, Vec3(.718f,.686f,.608f))),
        kit::built<Brownstone>(brownstone, wall(.016f, .25f)),
        kit::built<Render>(plaster, wall(.012f, 0, Vec3(.792f,.753f,.682f))),
        surface(window,.038f,sash),
        surface(storefront,.023f,storefrontGlass),
        surface(door,.045f,entrance),
        kit::built<PaintedIron>(iron, wall(.004f, .045f, Vec3(.482f,.490f,.494f))),
        kit::built<PaintedBrick>(brickpaint, wall(.018f)),
    });
}
} // namespace materials
