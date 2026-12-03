// atlas.h - lays every piece's unwrap into a square atlas and bakes the maps.
//
// Packing is a skyline packer over the pieces' W x H rectangles in metres times
// one pixels-per-metre value, found by bisection so the atlas is as full as it
// gets. Every piece then gets painted texel by texel: the paint sees position,
// normal, unwrap coordinates, edge factor and baked occlusion, and writes colour,
// roughness, metalness, height and extra occlusion. Height becomes the normal
// map with the unwrap stretch taken into account, so a bump is the same height
// in millimetres on every piece. Gaps are filled by dilation so mips do not
// bleed the background into the seams.
#pragma once
#include "shape.h"

struct Atlas {
    int N = 0; std::vector<Vec3> c; std::vector<float> r, m, ao; std::vector<float> nx, ny; std::vector<uint8_t> ok;
    float ppm = 0;      // texels per metre at density 1
    float fill = 0;     // share of the atlas covered by pieces
};
const int kMaxAtlases = 4;
extern Atlas AT[kMaxAtlases];

// Places the pieces of `atlas` at `ppm`; false if they do not fit in N x N.
bool packAtlas(int atlas, int N, float ppm, bool commit);
// Packs at the highest ppm that fits, then paints and dilates every map.
void bakeAtlas(int atlas, int N);
// Writes <dir>/<prefix>_Color, _NormalDX, _Roughness, _Metallic, _AmbientOcclusion .png
void writeAtlas(int atlas, const std::string& dir, const std::string& prefix);
// Mean roughness and metalness inside each piece's rectangle (for vertex material bytes).
struct PieceRect { int px, py, pw, ph; bool rot; float rough, metal; };
std::vector<PieceRect> pieceRects();
