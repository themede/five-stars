// What stands out of doors in large sheets: woods on a far hill, riveted steel of bridges and of the
// elevated railway, quilted steel of diners and food carts, the film of rubbish bags.
#pragma once
#include "lofts.h"

namespace materials {
// Woods seen from across the river: crowns side by side, big and small, a few already turned.
struct Woods {
    float L; int seed;
    Woods(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float wu = u + .006f*noise2(u,v, 22,22,seed+1), wv = v + .006f*noise2(u,v, 22,22,seed+2);
        float top = -9; int id = 0; float in = 0;
        for (int k = 0; k < 4; ++k) {
            const int n = k == 0 ? 9 : k == 1 ? 12 : k == 2 ? 16 : 23; const Cell c = cells(wu + .31f*k, wv + .17f*k, n,n,seed+5+k,.95f); const float r = .50f + .16f*rnd(c.id,1), q = 1 - sq(c.d1/r); if (q <= 0) continue;
            const float h = (k == 0 ? 4.2f : k == 1 ? 3.4f : k == 2 ? 2.7f : 2.0f)*std::sqrt(q) + 1.8f*(rnd(c.id,2)-.5f); if (h > top) top = h, id = c.id, in = q;
        }
        if (top < -1.2f) top = -1.2f, in = 0;
        const float clumps = fbm2(u,v, 70,70,3,seed+9), leaf = noise2(u,v, 260,260,seed+12);
        b.h = top + .55f*clumps + .12f*leaf; b.id = id; b.m[0] = in; b.m[1] = clumps; b.m[2] = leaf;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        static const Vec3 crown[8] = { Vec3(.345f,.365f,.220f), Vec3(.370f,.385f,.225f), Vec3(.325f,.350f,.215f), Vec3(.400f,.395f,.225f), Vec3(.445f,.405f,.220f), Vec3(.355f,.370f,.225f), Vec3(.425f,.375f,.215f), Vec3(.400f,.350f,.215f) };
        const float q = rnd(b.id,4); Vec3 c = crown[std::min(7,(int)(8*q*(.62f + .38f*rnd(b.id,5))))];
        c = c*(1 + .16f*b.m[1] + .10f*b.m[2] + .10f*noise2(u,v, 5,5,seed+20)); c = c*lerpf(.40f, 1.06f, .35f*sst(-1.4f,.8f,around.relief) + .65f*std::sqrt(b.m[0])); p.c = c; p.r = .92f;
    }
};

// Riveted steel under many coats of paint: plates that lap, a double row of rivets along each seam, stiffeners' rows between.
struct RivetPlate {
    float L; int seed;
    RivetPlate(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float x = u*L, y = v*L, lap = L/2, py = std::fmod(y, lap), row = L/8;       // a seam every half tile; rows of rivets an eighth apart
        const int n = 16, r = wrapi((int)std::floor(y/row), 8); const float px = L/n*(fr(u*n + (r & 1 ? .5f : 0.f)) - .5f), ry = y - row*(std::floor(y/row) + .5f), d = std::sqrt(px*px + ry*ry), R = .0145f;
        const int cap = wrapi((int)std::floor(u*n + (r & 1 ? .5f : 0.f)), n) + n*r; const float lost = rnd(cap+seed,3) < .015f ? .25f : 1.f;
        const float head = d < R ? .0082f*std::sqrt(1 - sq(d/R)) : 0, fillet = .0010f*sst(R + .006f, R, d);
        const float step = .0060f*sst(.0016f,-.0016f, std::fabs(py - .5f*lap) - .25f*lap), coat = .00018f*fbm2(u,v, 60,60,3,seed+1) + .00030f*noise2(u,v, 26,9,seed+2);
        b.h = std::max(head*lost, fillet) + step + coat; b.m[0] = head > 0 ? 1.f : 0.f; b.m[1] = std::exp(-std::fabs(std::fabs(py - .5f*lap) - .25f*lap)/.004f); b.m[2] = sst(R + .004f, R, d); (void)x;
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near& around, Pixel& p) const {
        using namespace kit;
        const float tone = fbm2(u,v, 5,5,5,seed+20), rub = sst(.0009f,.0040f,around.relief), chip = sst(.86f,.96f, noise2(u,v, 46,46,seed+22) + .35f*noise2(u,v, 130,130,seed+23) + .14f*b.m[2]);
        Vec3 c = Vec3(.500f,.505f,.500f)*(1 + .045f*tone + .07f*rub - .20f*b.m[1]); c = lerp(c, Vec3(.330f,.225f,.165f), .75f*chip); p.c = c; p.r = .46f + .06f*tone + .30f*chip;
    }
};

// Stainless steel pressed into quilts: pillows between crossing creases, wiped every night.
struct QuiltSteel {
    float L; int seed;
    QuiltSteel(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float n = 6, a = fr((u+v)*n) - .5f, c = fr((u-v)*n) - .5f, da = .5f - std::fabs(a), dc = .5f - std::fabs(c), e = std::min(da,dc);
        b.h = .0052f*std::sqrt(saturate(std::sin(3.14159f*da)*std::sin(3.14159f*dc))) - .0009f*std::exp(-e/.016f); b.m[0] = e; b.m[1] = noise2(u,v, 14,420,seed+1);
        b.h += .000012f*b.m[1];
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit;
        const float wipe = fbm2(u + .10f*noise2(u,v,3,3,seed+2),v, 5,8,4,seed+20); p.c = Vec3(.700f,.702f,.700f)*(1 + .03f*b.m[1] - .16f*std::exp(-b.m[0]/.022f)); p.r = .24f + .07f*sst(-.2f,.5f,wipe) + .05f*std::fabs(b.m[1]) + .12f*std::exp(-b.m[0]/.03f); p.m = 1;
    }
};

// Black film over whatever is in the bag: long creases to the knot, short ones across, stretched shine.
struct BlackBag {
    float L; int seed;
    BlackBag(Tile spec, int, int s) : L(spec.metres), seed(s) {}
    void shape(float u, float v, kit::Body& b) const {
        using namespace kit;
        const float wu = u + .035f*noise2(u,v, 5,4,seed+1), wv = v + .035f*noise2(u,v, 4,5,seed+2);
        const float lon = 1 - std::fabs(1.7f*noise2(wu,wv, 17,4,seed+3)), cross_ = 1 - std::fabs(1.7f*noise2(wu,wv, 9,13,seed+4)), fine = 1 - std::fabs(1.7f*noise2(wu,wv, 38,21,seed+5));
        const float a = lon*lon*lon, c = cross_*cross_*cross_, f = fine*fine*fine, lump = noise2(u,v, 5,5,seed+6);
        b.h = .0066f*a + .0032f*c + .0014f*f + .0050f*lump; b.m[0] = std::max(a, std::max(.8f*c, .5f*f));
    }
    void dress(float u, float v, const kit::Body& b, const kit::Near&, Pixel& p) const {
        using namespace kit; p.c = Vec3(.200f,.202f,.208f)*(1 + .28f*b.m[0] + .05f*fbm2(u,v, 6,6,4,seed+20)); p.r = .30f + .10f*(1 - b.m[0]) + .04f*noise2(u,v, 90,90,seed+21);
    }
};

inline void addOuter(std::vector<TileRecipe>& out) {
    using namespace pm::tiles;
    out.insert(out.end(), {
        kit::built<Woods>(woods, wall(1.8f, 0, Vec3(0,0,0), .8f)), kit::built<RivetPlate>(rivetplate, wall(.012f, 0, Vec3(0,0,0), .8f)),
        kit::built<QuiltSteel>(quiltsteel, wall(.012f, 0, Vec3(0,0,0), .8f)), kit::built<BlackBag>(blackbag, wall(.012f, 0, Vec3(0,0,0), .8f)),
    });
}
} // namespace materials
