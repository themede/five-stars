// =============================================================================
//  wardrobe.cpp - the item table and the files behind it.
//
//  Is there really a garment for every row, on both people, and is each a cut of
//  its own and not another one in a new colour? Is every mesh sound: weights that
//  sum, normals on the side the triangles face, no triangle hung between two
//  limbs? And does an outfit come back out of a save the way it went in?
//
//  Build: tools\wardrobe\build_test.bat, once the forge is built (it lends its engine library).
//  Run from the project folder: build\wardrobe.exe [assets\character\wardrobe] [-table]
//  -table: only the item table and the save, no files.
// =============================================================================
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "../src/game/Save.h"
#include "../src/game/Wardrobe.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got = 0) { std::printf("  %s %s (%.5g)\n", ok ? "ok  " : "FAIL", what, got); if (!ok) ++g_fail; }

static void testTable() {
    std::printf("the item table\n");
    const int n = wearItemCount(); std::set<std::string> ids; std::set<std::wstring> names; std::set<int> fabrics, patterns; int per[WS_COUNT] = {}, dyes = 0, bad = 0, few = 0;
    for (int i = 0; i < n; ++i) {
        const WearItem& it = wearItem(i); ids.insert(it.id); names.insert(it.name); if (it.slot >= WS_COUNT) { ++bad; continue; } ++per[it.slot]; dyes += it.dyes.count; few += it.dyes.count < 2;
        for (const WearMat& m : it.m) { if (m.fabric < FAB_COUNT) { fabrics.insert(m.fabric); patterns.insert(m.pattern); } else if (m.fabric > FAB_COUNT) ++bad; }
        if (it.m[0].fabric >= FAB_COUNT || findWearItem(it.id) != i) { ++bad; std::printf("    %s\n", it.id); }
    }
    check(n >= 100, "at least a hundred items", n); check((int)ids.size() == n, "every id is there once", (double)ids.size()); check((int)names.size() == n, "every name is there once", (double)names.size());
    check(bad == 0, "every row is whole", bad); check(few == 0, "every item comes in two colours or more", few);
    for (int s = 0; s < WS_COUNT; ++s) check(per[s] >= 4, kWearSlotKeys[s], per[s]);
    std::printf("    %zu fabrics, %zu patterns, %d item and colour pairs\n", fabrics.size(), patterns.size(), dyes);
}

// A forearm or a shin has nothing in common with cloth that hangs from anywhere else. (Bones 8-12 and 13-17: the arms, 18-21 and 22-25: the legs.)
static bool together(int a, int b) {
    auto limb = [](int k) { return k >= 22 ? 4 : k >= 18 ? 3 : k >= 13 ? 2 : k >= 8 ? 1 : 0; };
    auto end = [](int k) { return (k >= 10 && k <= 12) || (k >= 15 && k <= 17) || (k >= 19 && k <= 21) || k >= 23; };
    return limb(a) == limb(b) || !(end(a) || end(b));
}

static void testFiles(const std::string& dir) {
    for (const char* who : { "man", "woman" }) {
        std::printf("the garments of the %s\n", who);
        int missing = 0, weights = 0, inside = 0, heavy = 0, torn = 0; std::map<uint64_t, std::string> shapes; int twins = 0; size_t bytes = 0; double worst = 0;
        for (int i = 0; i < wearItemCount(); ++i) {
            const std::string id = wearItem(i).id; ClothData d; std::string err; if (!d.read(dir + "/" + who + "/" + id + ".cloth", err)) { ++missing; std::printf("    %s\n", err.c_str()); continue; }
            uint64_t h = 1469598103934665603ull; for (const ClothVertex& q : d.v[0]) for (uint16_t p : q.pos) h = (h ^ p) * 1099511628211ull;
            if (!shapes.emplace(h, id).second) { ++twins; std::printf("    %s has the mesh of %s\n", id.c_str(), shapes[h].c_str()); }
            for (int l = 0; l < 3; ++l) bytes += d.v[l].size() * sizeof(ClothVertex) + d.i[l].size() * 2;
            if (!(d.i[0].size() > d.i[1].size() && d.i[1].size() >= d.i[2].size() && (d.i[2].size() > 0 || wearItem(i).slot == WS_EYES || wearItem(i).slot == WS_NECK)) || d.i[0].size() / 3 > 20000) { ++heavy; std::printf("    %s: %zu %zu %zu triangles\n", id.c_str(), d.i[0].size()/3, d.i[1].size()/3, d.i[2].size()/3); }
            for (const ClothVertex& q : d.v[0]) if (q.weight[0] + q.weight[1] + q.weight[2] + q.weight[3] != 255) ++weights;
            auto pos = [&](int l, uint16_t a) { const uint16_t* p = d.v[l][a].pos; return Vec3(p[0] / 65535.f * 2 - 1, p[1] / 65535.f * 2, p[2] / 65535.f * 2 - 1); };
            auto nrm = [&](int l, uint16_t a) { float x = d.v[l][a].nrm[0] / 32767.f, y = d.v[l][a].nrm[1] / 32767.f, z = 1 - std::fabs(x) - std::fabs(y); if (z < 0) { const float t = x; x = (1 - std::fabs(y)) * (t < 0 ? -1.f : 1.f); y = (1 - std::fabs(t)) * (y < 0 ? -1.f : 1.f); } return normalize(Vec3(x, y, z)); };
            for (int l = 0; l < 3; ++l) {
                size_t wrong = 0, tris = 0, hung = 0;
                for (size_t t = 0; t + 2 < d.i[l].size(); t += 3) {
                    const uint16_t a = d.i[l][t], b = d.i[l][t + 1], c = d.i[l][t + 2]; const Vec3 f = cross(pos(l, b) - pos(l, a), pos(l, c) - pos(l, a)); if (length(f) < 2e-7f) continue; ++tris;
                    wrong += dot(f, nrm(l, a) + nrm(l, b) + nrm(l, c)) < 0;
                    const uint16_t v[3] = { a, b, c };
                    for (int e = 0; e < 3; ++e) { const ClothVertex &p = d.v[l][v[e]], &q = d.v[l][v[(e + 1) % 3]]; int alone = 0; for (int x = 0; x < 4; ++x) { int w = p.weight[x]; for (int y = 0; y < 4; ++y) if (q.weight[y] && q.bone[y] == p.bone[x]) w -= q.weight[y]; alone += w > 0 ? w : 0; }
                        int m = 0, k = 0; for (int x = 1; x < 4; ++x) { if (p.weight[x] > p.weight[m]) m = x; if (q.weight[x] > q.weight[k]) k = x; }
                        if (alone > 215 && !together(p.bone[m], q.bone[k])) { ++hung; if (hung == 1) std::printf("    %s, level %d: bone %d at %.2f %.2f %.2f next to bone %d\n", id.c_str(), l, p.bone[m], pos(l, v[e]).x, pos(l, v[e]).y, pos(l, v[e]).z, q.bone[k]); break; } }
                }
                const double share = tris ? (double)wrong / tris : 0; worst = std::max(worst, share); if (share > .02) { ++inside; std::printf("    %s, level %d: %.1f%% of the triangles face away from their normals\n", id.c_str(), l, share * 100); }
                torn += hung > 0;
            }
        }
        check(missing == 0, "every item loads", missing); check(twins == 0, "no two share a mesh", twins); check(weights == 0, "weights sum to one", weights);
        check(inside == 0, "triangles face the way of their normals", worst); check(heavy == 0, "levels get lighter (a chain is gone past 30 m), none over 20000 triangles", heavy); check(torn == 0, "nothing hangs between two limbs", torn);
        std::printf("    %.1f MB of meshes\n", bytes / 1048576.);
    }
}

static void testSave() {
    std::printf("an outfit through a save\n");
    int wrong = 0, runs = 0; const char* path = "wardrobe_test.sav"; std::string err; std::vector<std::vector<int>> of(WS_COUNT); for (int i = 0; i < wearItemCount(); ++i) of[wearItem(i).slot].push_back(i);
    for (int r = 0; r < 60; ++r) {           // every item at least once, every colour in turn
        Outfit a[2]; for (int w = 0; w < 2; ++w) for (int s = 0; s < WS_COUNT; ++s) { const int k = (r + w * 7) % ((int)of[s].size() + 1); a[w].item[s] = (int16_t)(k ? of[s][k - 1] : -1); a[w].dye[s] = (uint8_t)(k ? r % wearItem(a[w].item[s]).dyes.count : 0); }
        WorldSave s; for (int w = 0; w < 2; ++w) for (const std::string& l : outfitLines(a[w])) s.wear.push_back((w ? "woman " : "man ") + l);
        WorldSave t; if (!saveWorld(path, s, err) || !loadWorld(path, t, err)) { ++wrong; continue; }
        Outfit b[2]; for (const std::string& l : t.wear) { const bool w = l.compare(0, 6, "woman ") == 0; if (!readOutfitLine(l.c_str() + (w ? 6 : 4), b[w])) ++wrong; }
        wrong += a[0] != b[0] || a[1] != b[1]; ++runs;
    }
    std::remove(path); check(wrong == 0, "comes back as it was", wrong); check(runs == 60, "outfits tried", runs);
    Outfit o = defaultOutfit(false); const Outfit was = o;
    check(!readOutfitLine("top no_such_shirt 2", o) && !readOutfitLine("knees tee_crew 0", o) && !readOutfitLine("top jeans_wide 0", o) && !readOutfitLine("", o) && o == was, "a line this build does not know changes nothing");
    check(readOutfitLine("top tee_crew 250", o) && o.dye[WS_TOP] < wearItem(o.item[WS_TOP]).dyes.count, "a colour that is not there is brought back in range", o.dye[WS_TOP]);
    for (int w = 0; w < 2; ++w) check(defaultOutfit(w == 1).item[WS_TOP] >= 0 && defaultOutfit(w == 1).item[WS_LEGS] >= 0 && defaultOutfit(w == 1).item[WS_SHOES] >= 0, "nobody starts undressed", w);
}

int main(int argc, char** argv) {
    std::string dir = "assets/character/wardrobe"; bool table = false; for (int i = 1; i < argc; ++i) if (!strcmp(argv[i], "-table")) table = true; else dir = argv[i];
    testTable(); testSave(); if (!table) testFiles(dir);
    std::printf(g_fail ? "\n%d FAILED\n" : "\nall ok\n", g_fail); return g_fail != 0;
}
