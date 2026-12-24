// gen.cpp - paints the atlases, grows the plants and writes what the game loads:
//   trees.pmtx      block compressed texture arrays (bark, foliage)
//   trees_imp.pmtx  the impostor views
//   trees.pmtm      meshes, three levels each
//   city_trees_gen <asset dir> [-png] [-bark] [-leaf] [-mesh]
// -mesh skips the painting and reuses the images cached by the last full run.
#include "bark.h"
#include "leaf.h"
#include "impostor.h"
#include <direct.h>

static void cacheOut(const char* path, const std::vector<std::vector<Img>*>& all) {
    FILE* f = fopen(path, "wb"); if (!f) return; for (auto* v : all) { int n = (int)v->size(); fwrite(&n, 4, 1, f); for (Img& i : *v) { int h[3] = { i.w, i.h, i.ch }; fwrite(h, 4, 3, f); std::vector<uint8_t> b(i.d.size()); for (size_t k = 0; k < b.size(); ++k) b[k] = u8(i.d[k] * .5f + .5f); fwrite(b.data(), 1, b.size(), f); } } fclose(f);
}
static bool cacheIn(const char* path, const std::vector<std::vector<Img>*>& all) {
    FILE* f = fopen(path, "rb"); if (!f) return false; for (auto* v : all) { int n = 0; if (fread(&n, 4, 1, f) != 1) { fclose(f); return false; } v->resize(n); for (Img& i : *v) { int h[3]; fread(h, 4, 3, f); i = Img(h[0], h[1], h[2]); std::vector<uint8_t> b(i.d.size()); fread(b.data(), 1, b.size(), f); for (size_t k = 0; k < b.size(); ++k) i.d[k] = (b[k] / 255.f - .5f) * 2; } } fclose(f); return true;
}

int main(int argc, char** argv) {
    std::string out = argc > 1 ? argv[1] : "."; bool png = false, leafOnly = false, barkOnly = false, meshOnly = false;
    for (int i = 2; i < argc; ++i) { std::string a = argv[i]; if (a == "-png") png = true; if (a == "-leaf") leafOnly = true; if (a == "-bark") barkOnly = true; if (a == "-mesh") meshOnly = true; }
    setvbuf(stdout, nullptr, _IONBF, 0);
    double t0 = nowSec(); _mkdir(out.c_str());
    std::vector<Img> bc, bn, bd, lc, ln, ld; std::string cache = std::string(argv[0]) + ".cache"; std::vector<std::vector<Img>*> all = { &bc, &bn, &bd, &lc, &ln, &ld };
    if (meshOnly) { if (!cacheIn(cache.c_str(), all)) { printf("no cache, run without -mesh first\n"); return 1; } }
    else {
        if (!leafOnly) for (int k = 0; k < bCount; ++k) {
            BarkSet s = makeBark(k); printf("bark %s %.1fs\n", kBarkName[k], nowSec() - t0);
            if (png) {
                std::string d = out + "/" + kBarkName[k]; _mkdir(d.c_str()); d += std::string("/") + kBarkName[k];
                pngChannels(d + "_Color.png", s.colour, 0, 3); pngChannels(d + "_Roughness.png", s.data, 0, 1); pngChannels(d + "_AmbientOcclusion.png", s.data, 1, 1);
                Img n = s.normal; for (float& v : n.d) v = v * .5f + .5f; pngChannels(d + "_NormalDX.png", n, 0, 3);
            }
            bc.push_back(s.colour); bn.push_back(s.normal); bd.push_back(s.data);
        }
        if (!barkOnly) for (int k = 0; k < sCount; ++k) {
            Canvas c = makeLeafSlice(k); printf("leaf %s %.1fs cover %.2f\n", kLeafName[k], nowSec() - t0, coverage(c.colour, 1));
            if (png) {
                std::string d = out + "/" + kLeafName[k]; _mkdir(d.c_str()); d += std::string("/") + kLeafName[k];
                pngChannels(d + "_Color.png", c.colour, 0, 4); pngChannels(d + "_Roughness.png", c.data, 0, 1); pngChannels(d + "_Thickness.png", c.data, 1, 1); pngChannels(d + "_AmbientOcclusion.png", c.data, 2, 1);
                Img n = c.normal; for (float& v : n.d) v = v * .5f + .5f; pngChannels(d + "_NormalDX.png", n, 0, 3);
            }
            lc.push_back(c.colour); ln.push_back(c.normal); ld.push_back(c.data);
        }
        if (leafOnly || barkOnly) return 0;
        cacheOut(cache.c_str(), all);
        addTex(bc, COLOUR); addTex(bn, NORMAL2); addTex(bd, DATA); addTex(lc, COLOUR_ALPHA); addTex(ln, NORMAL2); addTex(ld, DATA4); writeTex(out + "/trees.pmtx"); gTex.clear();
    }
    // ---- plants
    std::vector<std::function<MeshB()>> J;
    for (int k = 0; k < 3; ++k) J.push_back([=] { return buildTree(planeSp(), 11 + k * 7, 0, true); });
    for (int k = 0; k < 2; ++k) J.push_back([=] { return buildTree(elmSp(), 23 + k * 9, k == 1, true); });
    for (int k = 0; k < 2; ++k) J.push_back([=] { return buildTree(locustSp(), 37 + k * 5, 0, true); });
    for (int k = 0; k < 4; ++k) J.push_back([=] { MeshB m = buildTree(ginkgoSp(), 53 + (k & 1) * 4, 0, false); youngExtras(m, 53 + k, k >= 2); if (k >= 2) m.name = "ginkgo_grille"; return m; });
    for (int k = 0; k < 3; ++k) J.push_back([=] { return buildHedge(61 + k); });
    J.push_back([] { return buildBush(71, 0); }); J.push_back([] { return buildBush(73, 1); }); J.push_back([] { return buildBush(76, 1); }); J.push_back([] { return buildBush(79, 2); });
    for (int k = 0; k < 2; ++k) J.push_back([=] { return buildTuft(81 + k, 0); });
    J.push_back([] { return buildTuft(84, 1); });
    for (int k = 0; k < 6; ++k) J.push_back([=] { return buildBed(91 + k, k); });
    for (int k = 0; k < 2; ++k) J.push_back([=] { return buildTuft(101 + k, 2); });
    for (int k = 0; k < 2; ++k) J.push_back([=] { return buildTuft(111 + k, 3); });
    std::vector<MeshB> M(J.size()); par((int)J.size(), [&](int i) { M[i] = J[i](); }); printf("grown %.1fs\n", nowSec() - t0);
    ImpTex T = { &bc, &bd, &lc, &ln, &ld }; std::vector<Img> ic, in, id; std::vector<int> imp;
    for (MeshB& m : M) { if (m.group > gGinkgo) { imp.push_back(-1); continue; } Img a, b, c; rasterTree(m, T, a, b, c); imp.push_back((int)ic.size()); ic.push_back(a); in.push_back(b); id.push_back(c); }
    if (png) { std::string d = out + "/impostor"; _mkdir(d.c_str()); for (size_t k = 0; k < ic.size(); ++k) pngChannels(d + "/impostor_" + std::to_string(k) + ".png", ic[k], 0, 4); }
    printf("impostors %.1fs\n", nowSec() - t0); writeMeshes(out + "/trees.pmtm", M, imp);
    addTex(ic, COLOUR_ALPHA); addTex(in, NORMAL2); addTex(id, DATA4); writeTex(out + "/trees_imp.pmtx");
    printf("done %.1fs\n", nowSec() - t0); return 0;
}
