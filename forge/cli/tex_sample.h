// tex_sample.h - a material to copy from, `forge textures sample`. It is not in
// the game and not in a run over everything.
//
// It shows how a material declares a knob: ask for the value at the top of the
// builder, once, and hand plain numbers to the paint. Never call param() inside
// the paint: that runs on every thread at once and the list of knobs is shared.
#pragma once
#include "../core/noise.h"
#include "../core/param.h"
#include "../lib/materials/common.h"

namespace tex {

inline TileRecipe sampleRecipe() {
    static const materials::Tile spec{ "sample", 1.2f, 1024 };
    return { spec.name, spec.metres, spec.size, [](int size, int seed) {
        //                         key       default  lowest  highest  what the person sees
        const int   courses = 2 * iparam("courses", 4,     2,      8,     "pairs of tile rows");
        const float joint   =      param("joint",   .006f, .002f,  .020f, "joint width, m");
        const float cushion =      param("cushion", .002f, 0,      .006f, "how round a tile is, m");
        const float worn    =      param("worn",    .35f,  0,      1,     "how pale the edges are");
        const float gloss   =      param("gloss",   .5f,   0,      1,     "glaze: 0 matt, 1 shiny");
        const float L = spec.metres;
        return materials::surface(spec, .012f, [=](float u, float v, int s, materials::Pixel& p) {
            const float y = v * courses, row = std::floor(y), x = u * courses * .5f + .5f * ((int)row & 1), col = std::floor(x);
            const float w = L / courses * 2, h = L / courses, lx = (x - col) * w, ly = (y - row) * h;
            const int id = wrapi((int)col, courses / 2) + 64 * (int)row;
            const float edge = std::min(std::min(lx, w - lx), std::min(ly, h - ly)) - .5f * joint;     // metres from the joint
            const float tile = saturate(edge / .0012f), round = saturate(edge / .02f);
            const float grain = noiseTile(Vec3(u * 160, v * 160, s + .5f), 160), tone = hf(id, 1, s) - .5f;
            const Vec3 clay = Vec3(.43f, .47f, .46f) * (1 + .10f * tone + .05f * grain);
            const Vec3 pale = lerp(clay, Vec3(.66f, .65f, .61f), worn * (1 - saturate(edge / .006f)));
            const Vec3 grout = Vec3(.52f, .50f, .47f) * (1 + .12f * grain);
            p.c = lerp(grout, pale, tile);
            p.h = -.003f * (1 - tile) + cushion * (1 - (1 - round) * (1 - round)) * tile + .00012f * grain;
            p.r = lerpf(.86f, lerpf(.62f, .22f, gloss) + .06f * grain, tile);
        }).build(size, seed);
    } };
}

} // namespace tex
