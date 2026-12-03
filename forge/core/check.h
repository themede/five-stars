// check.h - the checks of PLAN.md section 4, run on what a recipe built, and
// the three picture tiles of the sheet that are not renders (wire, unwrap, maps).
//
// Each check adds one line to a Report: a name, a level and the numbers behind
// it. Levels: ok, warn (look at it), FAIL (wrong, fix it), n/a (does not apply
// to this thing yet, and the line says why). The thresholds are in check.cpp
// next to each check, with the reason for the number.
//
// What is checked:
//   mesh    degenerate triangles, parts turned inside out, winding that flips
//           between neighbours, holes (a nearly closed part with a few open edges)
//   unwrap  texels claimed by two triangles (overlap), stretch and density off
//           the atlas's texels per metre, gap between pieces in the atlas
//   colour  albedo darker or brighter than real materials get, metal neither
//           metal nor not
//   skin    weights that do not sum to one, bones the skeleton does not have
//   seams   colour jumps across an unwrap seam on a smooth surface
//   lod     silhouette of each level against level 0, at the distance the
//           level is shown from, in pixels of a 1080p screen
//   budget  triangles per level and texture memory against the recipe's budget
// Tiled surfaces (repetition check) come with stage 6.
#pragma once
#include "atlas.h"
#include "image.h"
#include "view.h"

enum { kNA = -1, kOk = 0, kWarn = 1, kFail = 2 };
struct CheckLine { std::string name; int level = kOk; std::string text; };
struct Report {
    std::vector<CheckLine> lines;
    void add(const char* name, int level, const char* fmt, ...);
    int count(int level) const;
    int worst() const;
    static const char* levelName(int level);
};
// Budgets stay parameters until the open world's numbers are fixed: 0 = not set.
struct Budget { int tris[3] = {0, 0, 0}; float texMB = 0; };

// Triangles of the built pieces at rest: one atlas or all, pieces whose unwrap
// is smaller than minArea (m^2) left out, as the mesh file's levels do.
struct Soup { std::vector<Vec3> p; std::vector<uint32_t> ix; size_t tris() const { return ix.size() / 3; } };
Soup soupOf(int atlas = -1, float minArea = 0);

// Texel coordinates of a vertex in its atlas (texels, origin at the top left).
inline float texX(const Piece& P, const Vtx& q) { return P.px + P.ax(q) / P.AW() * P.pw; }
inline float texY(const Piece& P, const Vtx& q) { return P.py + P.ay(q) / P.AH() * P.ph; }
// How many triangles cover each texel centre of the atlas (0, 1, 2 = overlap),
// with a fill rule that gives a texel on a shared edge to exactly one side.
std::vector<uint8_t> coverage(int atlas);

void checkMesh(Report& r);
void checkUnwrap(Report& r, int atlases, const std::vector<std::vector<uint8_t>>& cover, const std::vector<int>& shippedSize);
void checkColour(Report& r, int atlases, const std::vector<std::vector<uint8_t>>& cover);
// bones <= 0: nothing is skinned.
void checkSkin(Report& r, int bones, const bool rigid[kMaxAtlases], int atlases);
void checkSeams(Report& r, int atlases);
// levels: soups of level 0, 1, 2 (rest pose); dist: metres each level is shown from.
void checkLods(Report& r, const std::vector<Soup>& levels, const float dist[3], float fovY = 1.05f);
void checkBudget(Report& r, const Budget& b, const size_t tris[3], int levels, double texBytes);

// Hidden-line wireframe of a soup through a shot's camera, w x h, light grey ground.
Image wireImage(const Soup& s, const ViewShot& v, int w, int h);
// The atlas at `size` px: every triangle coloured by how far its texel density
// is off (green right, yellow 1.5x, red 2x or more, blue too few texels,
// violet more than needed),
// overlap in magenta, piece rectangles outlined.
Image unwrapImage(int atlas, int size, const std::vector<uint8_t>& cover);
// Colour, normal, roughness, metalness, occlusion and coverage in a 2 x 3 grid.
Image mapsImage(int atlas, int w, int h, const std::vector<uint8_t>& cover);
