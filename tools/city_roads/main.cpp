// city_roads generator: paints every road and sidewalk texture set.
//   roads_gen.exe <outdir> [only-name]
// The PNGs come out stored; pack.js compresses them losslessly.
#include "covers.h"
#include <chrono>

int main(int argc, char** argv) {
    std::string out = argc > 1 ? argv[1] : "raw", only = argc > 2 ? argv[2] : "";
    auto want = [&](const char* n) { return only.empty() || only == n; };
    auto t0 = std::chrono::steady_clock::now();
    CreateDirectoryA(out.c_str(), nullptr);
    const int N = 1024;
    // height range each set is stored with; RoadsVisual.cpp knows the same table
    if (want("asphalt_fresh")) writeSet(out, "asphalt_fresh", asphalt({ -.00022f, Vec3(.205f,.205f,.208f), .80f, .000f, .05f, .03f, 1.0f, 11 }, N, .90f), -.004f, .002f);
    if (want("asphalt_worn"))  writeSet(out, "asphalt_worn",  asphalt({ -.00062f, Vec3(.300f,.297f,.292f), .30f, .012f, .30f, .07f, 1.0f, 12 }, N, .90f), -.004f, .002f);
    if (want("asphalt_old"))   writeSet(out, "asphalt_old",   asphalt({ -.00125f, Vec3(.385f,.378f,.366f), .06f, .060f, .55f, .10f, 1.06f, 13 }, N, .90f), -.004f, .002f);
    if (want("asphalt_crazed")) writeSet(out, "asphalt_crazed", asphalt({ -.00100f, Vec3(.350f,.345f,.335f), .12f, .035f, .50f, .09f, 1.02f, 14 }, N, 1.20f, true), -.010f, .002f);
    if (want("concrete_new"))  writeSet(out, "concrete_new",  concrete(N, 1.20f, 21, .15f, Vec3(.640f,.628f,.600f), 1.f), -.003f, .0015f);
    if (want("concrete_worn")) writeSet(out, "concrete_worn", concrete(N, 1.20f, 22, .80f, Vec3(.560f,.545f,.515f), .45f), -.003f, .0015f);
    if (want("bluestone"))     writeSet(out, "bluestone", bluestone(N, 1.50f), -.004f, .004f);
    TexSet gr, so;
    if (want("granite") || want("treepit")) gr = granite(N, .80f);
    if (want("granite"))       writeSet(out, "granite", gr, -.003f, .002f);
    if (want("soil") || want("treepit")) so = soil(N, .80f);
    if (want("soil"))          writeSet(out, "soil", so, -.010f, .014f);
    if (want("manhole_a"))     writeSet(out, "manhole_a", manhole(N, 0), -.020f, .004f);
    if (want("manhole_b"))     writeSet(out, "manhole_b", manhole(N, 1), -.020f, .004f);
    if (want("valves"))        writeSet(out, "valves", valves(N), -.020f, .004f);
    if (want("drain"))         writeSet(out, "drain", drain(N, N), -.020f, .004f);
    if (want("hatch"))         writeSet(out, "hatch", hatch(N), -.020f, .010f);
    if (want("tactile"))       writeSet(out, "tactile", tactile(N), -.004f, .006f);
    if (want("treepit"))       writeSet(out, "treepit", treepit(N, so, gr), -.050f, .020f);
    if (want("vent"))          writeSet(out, "vent", vent(N), -.020f, .004f);
    if (want("symbols"))       writeSymbols(out);
    printf("%.1f s\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
    return 0;
}
