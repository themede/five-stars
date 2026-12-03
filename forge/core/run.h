// run.h - the standard run of a recipe: build, check, occlusion, bake, write
// maps, write the mesh file, view. A recipe fills a Recipe and calls forgeRun;
// FORGE_MAIN(makeRecipe) gives it a Windows entry point.
//
// Arguments:  -hi            final size atlases (else half size)
//             -set key=value change a knob (param.h); repeatable
//             -draft <dir>   build, bake, check, write the draft (draft.h) to
//                            <dir> and stop: what the forge program runs
//             -nolod         leave the levels of detail out of the draft
//             -export        write the mesh file, the thing file and the maps
//                            where the recipe ships them, and stop
//             -noview        with neither: stop once the draft is written
// With none of -draft, -export, -noview the run writes a draft to forge_draft\
// in the current folder, opens the viewer and writes sheet.png there.
// Every run writes forge.log with the time of each step. -export fails (rc 2)
// if checkThing finds a problem in the gameplay data.
#pragma once
#include "ao.h"
#include "mesh.h"
#include "view.h"
#include "thing.h"
#include "draft.h"

struct AtlasSpec { int sizeHi = 2048, sizeLo = 1024; std::string dir, prefix; };
struct Recipe {
    std::string name;
    std::function<void()> setup;            // once: rig, lofts, tables
    std::function<void()> build;            // every piece; run again per LOD level
    AoOptions ao;
    std::vector<AtlasSpec> atlases;         // in atlas index order
    std::string meshFile;                   // written with -export
    std::vector<std::string> partNames;     // log names of the mesh parts
    std::function<void()> data;             // once after level 0: mass, sound, collision, sockets, actions (thing.h)
    LodSpec lods;
    Budget budget;                          // checked when set (check.h)
    ViewSetup view;                         // shots (none: auto framed), poses (none: rigid)
};
// Builds, bakes and checks into `d`, with the maps written under `dir`.
// Returns false (reason in the log) if nothing could be built.
bool makeDraft(Recipe& r, const std::string& args, const std::string& dir, Draft& d, FILE* log);
int forgeRun(Recipe r, const std::string& args);
// Entry point for a recipe exe (console subsystem); `make` returns the filled Recipe.
int forgeMain(Recipe (*make)(), int argc, char** argv);
#define FORGE_MAIN(make) int main(int argc, char** argv) { return forgeMain(make, argc, argv); }

// Renders the sheet of a loaded draft: the shots of sheetShots for the viewer's
// window, the wire tile through the first shot, then the draft's own tiles.
bool renderSheet(Viewer& v, const Draft& d, const std::vector<std::string>& head, Image& sheet, std::vector<ViewShot>& shots, std::vector<Image>& renders, std::string& error);
