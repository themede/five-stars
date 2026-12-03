// draft.h - what one run of a recipe hands to whoever shows it.
//
// `forge_<recipe> -draft <dir>` builds, bakes and checks, then writes the draft
// and stops: <dir>/draft.bin, the maps in <dir>/tex_<k> (the PNG files the game
// reads, through the game's own loader) and <dir>/thing.txt. The forge program
// (forge/cli/forge.cpp) keeps its window and renderer open across runs and only
// reads drafts, so a recipe that fails to compile, crashes or hangs never takes
// the window down, and the last good draft stays on screen.
//
// draft.bin, little endian, version 1: 'FDRF', version, then the fields of
// Draft in order. Meshes are already posed (rigid or skinned by the recipe's
// pose function), so the reader needs no recipe code.
#pragma once
#include "check.h"
#include "param.h"

struct DVtx { Vec3 p, n; float uv[2]; int8_t tan[4]; };
struct DMesh { std::vector<DVtx> v; std::vector<uint32_t> ix; };
struct DTile { std::string name; Image im; };
struct Draft {
    std::string name;
    int atlases = 0; std::vector<std::string> mapDirs;     // absolute, one per atlas
    float stage = 1; Vec3 lo, hi;                          // backdrop scale, rest bounds
    std::vector<std::vector<DMesh>> pose;                  // [pose][atlas], level 0
    std::vector<std::vector<DMesh>> lod;                   // [level][atlas], pose 0; level 0 is pose[0]
    float lodDist[3] = {0, 9, 30};                         // metres each level takes over from
    std::vector<ViewShot> shots;                           // the recipe's own; none: framed by the viewer
    bool hasFocus = false; Vec3 focus;                     // close-up target
    bool hasThing = false; ThingData thing;
    std::vector<std::string> notes;                        // the numbers, one line each
    Report report;
    std::vector<Param> params;
    std::vector<DTile> tiles;                              // pictures that are not renders: wire, unwrap, maps
    double seconds = 0;                                    // the run, start to draft written
};
bool writeDraft(const std::string& dir, const Draft& d);
bool readDraft(const std::string& dir, Draft& d, std::string& error);
