// swatch.h - material swatches: a small rectangle of a surface's own structure,
// built from its real geometry and laid over a piece as a tile.
//
// Why: a paint is evaluated once per texel. Noise finer than a texel aliases
// and the mips average it to a flat colour, which is why the first cloth read
// as painted plastic. A swatch is made once, at many texels per millimetre,
// from the structure the material really has (yarn loops of a knit, warp and
// weft of a twill, leather grain, skin pores), then filtered down to the
// texel it lands in. What the texel can still show stays relief; what it
// cannot shows up as the right mean colour, as occlusion and as roughness.
//
// Channels, per swatch texel:
//   c    sRGB colour the builder chose (white times a tone when it leaves
//        the colour to the paint)
//   h    height in metres
//   r    roughness
//   k    a free mask the builder fills (warp 1 / weft 0, purl 1 / knit 0 ...):
//        the paint colours by it, and since it is filtered like the rest a
//        paint may lerp by it after filtering
//   m    metalness, 0 unless a builder sets it (bakeTile then writes a map)
//   ao   cavity occlusion from the height field
//   var  slope variance the level can no longer show (roughness widening)
//
// Sizes are metres. A swatch tiles in x and y with no seam; everything drawn
// into it wraps.
#pragma once
#include "shape.h"

struct Swatch {
    float Lx = .01f, Ly = .01f; int Nx = 0, Ny = 0;
    struct Level { int nx = 0, ny = 0; std::vector<Vec3> c; std::vector<float> h, r, k, ao, sv, var, m; };
    std::vector<Level> lv;                  // lv[0] is drawn into, the rest are its mips (after finish)
    struct Px { Vec3 c = Vec3(1,1,1); float h = 0, r = .8f, k = 0, ao = 1, var = 0, m = 0; };

    // A swatch Lx by Ly metres at `texel` metres per texel, cleared to a floor.
    void begin(float Lx, float Ly, float texel, Vec3 c = Vec3(1,1,1), float h = 0, float r = .8f);
    int idx(int x, int y) const { return ((y % Ny + Ny) % Ny)*Nx + ((x % Nx + Nx) % Nx); }
    float texel() const { return Lx/Nx; }

    // A tube (yarn, thread, cord) through points (x, y, z of its axis), radius
    // `rad`, flattened in height by `flat`. It is drawn where its surface comes
    // out above what is there. `shade` colours it from its length s (metres
    // from the first point) and across (-1..1 over its width), and may change
    // the height it adds (dh, metres) and the mask.
    typedef std::function<void(float s, float across, Px& out, float& dh)> TubeShade;
    void tube(const std::vector<Vec3>& pts, float rad, float flat, const TubeShade& shade, int id = 0);
    // Any field: fn(x, y, px) edits the texel at (x, y) metres. It must tile
    // over Lx by Ly itself (use the tiling noise in noise.h).
    void field(const std::function<void(float x, float y, Px& px)>& fn);

    // Occlusion from the height field (horizon search out to `radius`
    // metres), slope variance, and the mip pyramid. Call once after drawing.
    void finish(float radius);
    float reach = 0;                        // the radius finish was called with: bakeTile makes the final occlusion map from it

    // Filtered value at (x, y) metres (any value, it wraps) for a texel `fw`
    // metres wide (S::fw at bake time).
    Px at(float x, float y, float fw) const;
    // Mean of the whole swatch (what it looks like from far away).
    Px mean() const { return at(0, 0, 1e3f); }
    // A picture of it for a person or an agent to look at: colour lit from the
    // upper left by its own relief, then the height, then the mask, side by
    // side, `tiles` x `tiles` repeats, `px` texels wide each (from level 0).
    bool dumpPng(const std::string& path, int tiles = 2, int px = 384) const;
};

// Roughness `r` widened by the slope variance a texel lost (GGX: alpha^2 adds
// the variance of the slopes), with the relief scaled by `amt`.
inline float widen(float r, float var, float amt = 1) { float a2 = r*r*r*r + var*amt*amt; return std::min(1.f, std::sqrt(std::sqrt(a2))); }

// ------------------------------------------------------- the materials ---
// A yarn: plies twisted round each other, fibres of up to four colours
// (heather), halo of loose fibre.
struct Yarn {
    Vec3 col[4] = { Vec3(.8f,.8f,.8f), Vec3(.8f,.8f,.8f), Vec3(.8f,.8f,.8f), Vec3(.8f,.8f,.8f) };
    float mix[4] = { 1, 0, 0, 0 };          // share of fibres of each colour
    int plies = 2; float twist = 1.6f;      // twists per yarn diameter
    float fuzz = .5f;                       // loose fibre, 0..1
    float rough = .86f;
    int seed = 1;
};
// Stockinette, the face of every jumper: columns (wales) of V-shaped loops.
// `w` stitch width, `h` row height, `rad` yarn radius (about 0.28 w).
Swatch knitSwatch(int cols, int rows, float w, float h, float rad, const Yarn& y, float texel);
// Rib: `knit` knit wales then `purl` purl wales, repeated; k = 1 on purl.
Swatch ribSwatch(int repeats, int knit, int purl, int rows, float w, float h, float rad, const Yarn& y, float texel);
// Twill (denim, drill, gabardine): warp threads run along y and float over
// `over` picks and under `under`, shifted one pick per end (right hand). k = 1
// on warp. Warp ends are slubby: thickness and tone change along each one.
Swatch twillSwatch(int ends, int picks, float warpPitch, float weftPitch, int over, int under, float slub, int seed, float texel);
// Plain weave canvas / poplin; k = 1 on warp.
Swatch plainSwatch(int ends, int picks, float warpPitch, float weftPitch, float slub, int seed, float texel);
// Full grain leather: cells of the grain, pores, the fine wrinkles of the
// hide. `cell` grain cell size (about 0.4 mm on a shoe).
Swatch leatherSwatch(float L, float cell, float depth, int seed, float texel);
// Suede and nubuck: the nap - a felt of short fibres, blotchy where it was
// brushed different ways; no grain. `fibre` about 0.1 mm.
Swatch suedeSwatch(float L, float fibre, float depth, int seed, float texel);
// Skin micro relief: pores and the crossing furrows between them.
// `pore` spacing (0.5 to 1 mm on a cheek), depth in metres.
Swatch skinSwatch(float L, float pore, float depth, int seed, float texel);
