// run.h - the standard run of a recipe: build, check, occlusion, bake, write
// maps, write the mesh file, view. A recipe fills a Recipe and calls forgeRun;
// FORGE_MAIN(makeRecipe) gives it a Windows entry point.
//
// Arguments:  -hi        final size atlases (else half size)
//             -export    write the mesh file and stop (no window)
//             -nowrite   do not write the maps
//             -only n    view just shot n
//             -noview    stop after writing
// Every run writes forge.log with the time of each step. With -export the
// thing file (<meshFile minus .mesh>.thing) is written next to the mesh, and
// the run fails if checkThing finds a problem in the gameplay data.
#pragma once
#include "ao.h"
#include "mesh.h"
#include "view.h"
#include "thing.h"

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
    ViewSetup view;                         // shots (none: auto framed), poses (none: rigid); map dirs and atlas count are filled in
};
int forgeRun(Recipe r, const std::string& args);
// Entry point for a recipe exe (console subsystem); `make` returns the filled Recipe.
int forgeMain(Recipe (*make)(), int argc, char** argv);
#define FORGE_MAIN(make) int main(int argc, char** argv) { return forgeMain(make, argc, argv); }
