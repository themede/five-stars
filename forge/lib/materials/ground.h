// What lies underfoot: road, pavement, paving, soil, lawn.
#pragma once
#include "common.h"

namespace materials {
// Staggered granite flags. End joints line up across the repeat even where
// a row switches from long slabs to short ones. Colour, polish and relief
// share the same quartz, mica and chipped edges.
inline void granite(float u, float v, int seed, Pixel& p) {
    float y = v*16;
    int row = wrapi(int(y),16);
    int count = row%4 == 0 ? 6 : row%4 == 2 ? 10 : 8;
    float x = u*count + .5f*(row&1);
    int col = wrapi(int(x),count);
    float dx = (.5f-std::fabs(fr(x)-.5f))*pm::tiles::plaza.metres/count;
    float dy = (.5f-std::fabs(fr(y)-.5f))*.30f;
    float slab = hf(col,row,seed), hue = hf(col,row,seed+2)-.5f;
    float wash = fbmTile(u,v,7,4,seed+11.f);
    float grit = fbmTile(u,v,584,2,seed+8.f);
    float grain = fbmTile(u,v,227,3,seed+4.f);
    float vein = fbmTile(u+wash*.016f,v*2,33,3,seed+22.f);
    float fleck = grit+.46f*grain+.17f*vein;
    float quartz = sst(.16f,.38f,fleck), mica = sst(-.15f,-.34f,fleck);
    float chip = sst(.14f,.36f,grain+.52f*grit+.24f*vein);
    float d = std::min(dx,dy)-.0032f-.006f*chip+.002f*grit;
    float face = sst(-.0016f,.0016f,d), bevel = sst(-.0028f,.0044f,d);
    float polish = sst(.005f,.045f,d)*(.40f+slab*.53f);
    Vec3 color = lerp(Vec3(.438f,.45f,.465f),Vec3(.644f,.63f,.58f),slab);
    color = color + Vec3(.064f,.028f,-.069f)*hue;
    color = color*(1+.21f*wash+.17f*vein+.27f*quartz-.32f*mica+.22f*grit+.14f*(face-bevel));
    p.c = lerp(Vec3(.195f,.18f,.16f)*(1+.43f*grain),color,face);
    p.h = (.006f+.0012f*slab)*bevel+.0014f*grain+.0009f*grit+.0005f*quartz
          -.0007f*mica-.001f*chip+.0018f*vein;
    p.r = .87f-.21f*polish-.12f*quartz+.08f*mica+.08f*vein;
}

// Concrete flags with tar-filled expansion joints, worn edges and pinholes.
inline void sidewalk(float u, float v, int seed, Pixel& p) {
    float cloud = fbmTile(u,v,6,4,seed+.3f);
    float grit = fbmTile(u,v,260,2,seed+1.f);
    float cut = std::min(std::fabs(fr(3*u+.5f)-.5f),std::fabs(fr(3*v+.5f)-.5f))*1.2f;
    float d = cut + .006f*grit - .011f*sst(.12f,.39f,fbmTile(u,v,51,3,seed+3.f));
    float face = sst(.003f,.010f,d), rim = sst(.003f,.018f,d);
    float sand = fbmTile(u,v,571,2,seed+12.f);
    float brush = fbmTile(u,v*13,36,3,seed+9.f);
    float pores = sst(.16f,.36f,grit+cloud*.3f+sand*.47f);
    float slab = hf((int)(u*3),(int)(v*3),seed);
    p.c = lerp(Vec3(.19f,.18f,.17f),Vec3(.57f,.56f,.54f),face)
         * (.93f+.15f*slab + .21f*cloud + .17f*grit - .23f*pores + .11f*(face-rim)
            + .17f*sand + .09f*brush);
    p.h = .010f*rim + .0012f*grit - .0018f*pores + .0007f*brush + .0006f*sand;
    p.r = .58f + .24f*face + .12f*cloud + .08f*brush;
}

inline void aggregate(float u, float v, int seed, Pixel& p, bool road) {
    float coarse = fbmTile(u,v,5,4,seed+.4f);
    float mid = fbmTile(u,v,39,3,seed+7.f);
    float grit = fbmTile(u,v,274,2,seed+17.f);
    float stones = sst(.12f,.32f,grit + .3f*mid);
    float recess = sst(-.19f,-.41f,grit);
    // Displace the crack network at three scales. Only the weathered
    // patches open up, so there is no continuous repeating polygon outline.
    float edge = worleyTile(u+.026f*mid+.08f*coarse, v+.005f*grit+.035f*mid,4,seed+22.f);
    float crack = sst(.024f,0.f,edge)*sst(.06f,.31f,coarse);
    Vec3 matrix = road ? Vec3(.294f,.303f,.32f) : Vec3(.50f,.455f,.386f);
    Vec3 fleck = road ? Vec3(.57f,.54f,.51f) : Vec3(.72f,.68f,.61f);
    p.c = lerp(matrix, fleck, stones*.60f) *
          (1 + .36f*coarse + .23f*mid + .32f*grit - .28f*recess - .60f*crack);
    p.h = .0022f*grit+.0008f*stones-.0015f*recess-.004f*crack+.006f*coarse+.002f*mid;
    p.r = .80f+.12f*mid+.08f*coarse-.17f*stones+.15f*crack;
    if (road) {
        float quartz = fbmTile(u,v,523,2,seed+33.f);
        float tar = sst(.07f,.015f,edge)*sst(.10f,.26f,-coarse);
        float mineral = sst(.16f,.31f,quartz+.47f*grit);
        p.c = lerp(p.c*(1+.25f*quartz+.28f*mineral),Vec3(.158f,.158f,.165f),tar);
        p.h += .0008f*quartz+.00055f*mineral+.0013f*tar;
        p.r += .06f*quartz-.12f*mineral-.25f*tar;
    }
}

// A bank of overlapping blades. Neighbours are evaluated across the tile
// boundary and use the wrapped cell for their random numbers.
inline void blades(float u, float v, int seed, Pixel& p) {
    int n = 68;
    float x = u*n, y = v*n;
    float clump = fbmTile(u,v,5,4,seed+9.f);
    float grain = fbmTile(u,v,171,2,seed+17.f);
    float best = 0, tone = .57f;
    for (int j=-1; j<=1; ++j) for (int i=-1; i<=1; ++i) {
        int a = (int)x+i, b = (int)y+j;
        int A = wrapi(a,n), B = wrapi(b,n);
        float dx = x-a-hf(A,B,seed), dy = y-b-hf(A,B,seed+1);
        float dir = 2*kPi*hf(A,B,seed+2);
        float X = (dx*std::cos(dir)+dy*std::sin(dir))/.98f;
        float Y = (dy*std::cos(dir)-dx*std::sin(dir))/.18f;
        float width = 1-X*X-std::fabs(Y);
        if (width <= 0) continue;
        float h = width*.56f + hf(A,B,seed+4)*.44f;
        if (h <= best) continue;
        best = h;
        tone = .65f+.43f*hf(A,B,seed+3)+.20f*h+.14f*sst(.08f,.01f,std::fabs(Y));
    }
    p.c = Vec3(.40f,.465f,.285f)*
          (tone+.43f*clump+.21f*grain);
    p.h = .002f*best+.002f*grain+.01f*clump;
    p.r = .88f-.19f*best+.07f*grain;
}

inline void addGround(std::vector<TileRecipe>& out) {
    using namespace pm::tiles;
    out.insert(out.end(), {
        surface(plaza,.018f,granite),
        surface(pavement,.030f,sidewalk),
        surface(asphalt,.014f,[](float u,float v,int s,Pixel& p){aggregate(u,v,s,p,true);}),
        surface(soil,.020f,[](float u,float v,int s,Pixel& p){aggregate(u,v,s,p,false);}),
        surface(lawn,.006f,blades),
    });
}
} // namespace materials
