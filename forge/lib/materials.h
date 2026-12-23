// The unit square repeats once per tile. Relief and joint sizes are in metres.
#pragma once
#include "../core/tile.h"
#include "../../src/render/MaterialTiles.h"

namespace materials {
using Pixel = Swatch::Px;
using Tile = pm::tiles::Tile;

template<class PaintFn>
TileRecipe surface(Tile spec, float radius, PaintFn paint) {
    return {spec.name, spec.metres, spec.size, [=](int size, int seed) {
        Swatch s;
        float L = spec.metres;
        s.begin(L, L, L/size);
        s.field([&](float x, float y, Pixel& p) {
            paint(x/L, y/L, seed, p);
        });
        s.finish(radius);
        return s;
    }};
}

// A running bond with eroded arrises. Wrap the row BEFORE computing the
// stagger so the top of the tile always mates with the bottom.
inline TileRecipe masonry(Tile spec, int cols, int rows, float joint, float depth,
                           Vec3 base, Vec3 pointing, float variation) {
    return surface(spec, .022f, [=](float u, float v, int seed, Pixel& p) {
        float grain = fbmTile(u, v, 191, 3, seed+4.f);
        float flakes = fbmTile(u, v, 48, 3, seed+8.f);
        float stain = fbmTile(u, v, 5, 4, seed+12.f);
        float y = v*rows;
        int row = wrapi((int)std::floor(y), rows);
        float x = u*cols + .5f*(row&1);
        int col = wrapi((int)std::floor(x), cols);
        float dx = (.5f - std::fabs(fr(x)-.5f))*spec.metres/cols;
        float dy = (.5f - std::fabs(fr(y)-.5f))*spec.metres/rows;
        float chip = .0045f*sst(.12f,.42f,flakes+grain*.42f);
        float d = std::min(dx,dy) - joint*.5f + grain*.003f + flakes*.004f - chip;
        float face = sst(-.0018f,.0018f,d);
        float bevel = sst(-.003f,.0045f,d);
        float fired = hf(col,row,seed)-.5f, red = hf(col,row,seed+1)-.5f;
        float pits = sst(.21f,.40f,fbmTile(u,v,443,2,seed+21.f)+.28f*flakes);
        float ridges = fbmTile(u,v*5,43,3,seed+26.f);
        Vec3 block = base*(1+variation*fired+.20f*flakes+.18f*grain+.105f*ridges-.24f*pits);
        block = block + Vec3(.08f,-.04f,-.09f)*(red*variation);
        block = block*(1+.08f*sst(.009f,.002f,d));
        p.c = lerp(pointing*(1+.17f*grain), block, face)*(1+.20f*stain);
        p.h = (depth+.002f*fired)*bevel+.0015f*grain+.0018f*flakes-.55f*chip
              + face*(.0007f*ridges-.0014f*pits);
        p.r = .93f - .16f*face + grain*.09f + flakes*.08f + .12f*pits;
    });
}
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

inline void renderCoat(float u, float v, int seed, Pixel& p) {
    float wash = fbmTile(u,v,6,5,seed+.5f);
    float trowel = fbmTile(u,v*4,9,3,seed+4.f);
    float grain = fbmTile(u,v,174,2,seed+7.f);
    float flake = sst(.32f,.39f,wash+.4f*grain);
    p.c = Vec3(.79f,.75f,.68f)*(1+.18f*wash+.055f*trowel+.12f*grain-.18f*flake);
    p.h = .004f*wash+.001f*trowel+.002f*grain-.003f*flake;
    p.r = .84f+.10f*grain+.10f*flake;
}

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

inline void enamel(float u, float v, int seed, Pixel& p) {
    float flecks = fbmTile(u,v,167,2,seed+1.f);
    float patina = fbmTile(u,v,9,4,seed+6.f);
    float rust = sst(.29f,.44f,patina+flecks*.55f);
    p.c = lerp(Vec3(.48f,.49f,.5f),Vec3(.63f,.42f,.25f),rust)*(1+.15f*patina+.11f*flecks);
    p.h = .00025f*flecks + .00034f*patina - .00056f*rust;
    p.r = .43f+.4f*rust+.15f*flecks;
}

// A bank of overlapping leaves or blades. Neighbours are evaluated across
// the tile boundary and use the wrapped cell for their random numbers.
inline void leaves(float u, float v, int seed, Pixel& p, bool grass) {
    int n = grass ? 68 : 24;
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
        float Y = (dy*std::cos(dir)-dx*std::sin(dir))/(grass?.18f:.56f);
        float width = 1-X*X-std::fabs(Y);
        if (width <= 0) continue;
        float h = width*.56f + hf(A,B,seed+4)*.44f;
        if (h <= best) continue;
        best = h;
        tone = .65f+.43f*hf(A,B,seed+3)+.20f*h+.14f*sst(.08f,.01f,std::fabs(Y));
    }
    p.c = (grass ? Vec3(.40f,.465f,.285f) : Vec3(.53f,.58f,.47f))*
          (tone+.43f*clump+.21f*grain);
    p.h = (grass?.002f:.006f)*best+.002f*grain+.01f*clump;
    p.r = .88f-.19f*best+.07f*grain;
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
} // namespace materials

inline std::vector<TileRecipe> materialRecipes() {
    using namespace pm::tiles;
    using namespace materials;
    return {
        masonry(brick,10,30,.009f,.0075f,Vec3(.56f,.37f,.29f),Vec3(.68f,.62f,.53f),.40f),
        masonry(stone,4,8,.005f,.004f,Vec3(.72f,.69f,.61f),Vec3(.48f,.46f,.41f),.13f),
        surface(plaza,.018f,granite),
        surface(pavement,.030f,sidewalk),
        surface(plaster,.018f,renderCoat),
        surface(window,.038f,sash),
        surface(storefront,.023f,storefrontGlass),
        surface(door,.045f,entrance),
        surface(iron,.002f,enamel),
        surface(asphalt,.014f,[](float u,float v,int s,Pixel& p){aggregate(u,v,s,p,true);}),
        surface(soil,.020f,[](float u,float v,int s,Pixel& p){aggregate(u,v,s,p,false);}),
        surface(pm::tiles::wood,.010f,[](float u,float v,int s,Pixel& p){timber(u,v,s,p,false);}),
        surface(bark,.012f,[](float u,float v,int s,Pixel& p){timber(u,v,s,p,true);}),
        surface(lawn,.006f,[](float u,float v,int s,Pixel& p){leaves(u,v,s,p,true);}),
        surface(foliage,.012f,[](float u,float v,int s,Pixel& p){leaves(u,v,s,p,false);}),
        grain(pm::tiles::skin,true),
        fabric(cloth,true),
        fabric(denim,false),
        grain(pm::tiles::leather,false),
        surface(hair,.00055f,strands),
    };
}
