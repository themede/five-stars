// What grew or was worn: wood, bark, leaves, skin, cloth, leather, hair.
#pragma once
#include "common.h"

namespace materials {
inline void timber(float u, float v, int seed, Pixel& p, bool tree) {
    float across = tree ? u : v;
    float along = tree ? v : u;
    float warp = fbmTile(across,along,5,4,seed+.5f);
    float radial = across + warp*.05f;
    float lines = fbmTile(radial*7,along,11,4,seed+2.f);
    float fibres = fbmTile(radial*14,along,19,2,seed+6.f);
    float growth = std::sin(2*kPi*(radial*34+lines*.38f));
    float split = sst(.22f,.39f,lines+fibres*.32f);
    float groove = tree ? split : sst(.022f,.004f,std::fabs(fr(across*10+.5f)-.5f));
    p.c = Vec3(.51f,.45f,.39f)*(1+.16f*warp+.37f*lines+.21f*fibres+.06f*growth-.57f*groove);
    p.h = (tree?.005f:.001f)*(lines+.5f*fibres) - .004f*groove + .00016f*growth;
    p.r = (tree?.85f:.58f) + .18f*groove + .13f*lines;
}

// A bank of overlapping leaves. Neighbours are evaluated across the tile
// boundary and use the wrapped cell for their random numbers.
inline void leaves(float u, float v, int seed, Pixel& p) {
    int n = 24;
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
        float Y = (dy*std::cos(dir)-dx*std::sin(dir))/.56f;
        float width = 1-X*X-std::fabs(Y);
        if (width <= 0) continue;
        float h = width*.56f + hf(A,B,seed+4)*.44f;
        if (h <= best) continue;
        best = h;
        tone = .65f+.43f*hf(A,B,seed+3)+.20f*h+.14f*sst(.08f,.01f,std::fabs(Y));
    }
    p.c = Vec3(.53f,.58f,.47f)*
          (tone+.43f*clump+.21f*grain);
    p.h = .006f*best+.002f*grain+.01f*clump;
    p.r = .88f-.19f*best+.07f*grain;
}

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
inline TileRecipe grain(Tile spec, bool human) {
    return {spec.name,spec.metres,spec.size,[=](int size,int seed) {
        float L = spec.metres;
        Swatch s = human ? skinSwatch(L,.00082f,.000060f,seed,L/size)
                          : leatherSwatch(L,.00125f,.00016f,seed,L/size);
        auto& level = s.lv.front();
        for (int y=0; y<size; ++y) for (int x=0; x<size; ++x) {
            int i = y*size+x;
            float u = (x+.5f)/size, v = (y+.5f)/size;
            float blush = fbmTile(u,v,5,4,seed+.42f), spot = fbmTile(u,v,35,3,seed+5.f);
            Vec3 base = human ? Vec3(.72f+.067f*blush,.70f+.025f*blush,.69f+.012f*blush)
                              : Vec3(.48f,.465f,.45f)*(1+.23f*blush);
            level.c[i] = base*(level.c[i].x + spot*.08f - .15f*sst(.29f,.41f,spot));
            level.r[i] = saturate(level.r[i]+.09f*blush);
        }
        // Rebuild filtered levels after the colour pass.
        s.lv.resize(1);
        s.finish(human?.0007f:.0015f);
        return s;
    }};
}
inline void strands(float u,float v,int seed,Pixel& p) {
    float drift = fbmTile(u,v,3,3,seed+.7f);
    float x = u+.037f*drift;
    float bundle = fbmTile(x*9,v,5,3,seed+2.f);
    float fibres = fbmTile(x*41,v,6,2,seed+4.f);
    p.c = Vec3(.52f,.50f,.48f)*(1+.44f*bundle+.49f*fibres);
    p.h = .00026f*bundle+.00009f*fibres;
    p.r = .39f+.21f*bundle;
}

inline void addOrganic(std::vector<TileRecipe>& out) {
    using namespace pm::tiles;
    out.insert(out.end(), {
        surface(pm::tiles::wood,.010f,[](float u,float v,int s,Pixel& p){timber(u,v,s,p,false);}),
        surface(bark,.012f,[](float u,float v,int s,Pixel& p){timber(u,v,s,p,true);}),
        surface(foliage,.012f,leaves),
        grain(pm::tiles::skin,true),
        fabric(cloth,true),
        fabric(denim,false),
        grain(pm::tiles::leather,false),
        surface(hair,.00055f,strands),
    });
}
} // namespace materials
