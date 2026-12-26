// gen.cpp - paints the atlases, grows the plants and writes what the game loads:
//   trees.pmtx      block compressed texture arrays (bark, foliage)
//   trees_imp.pmtx  the impostor views
//   trees.pmtm      meshes, three levels each
//   city_trees_gen <asset dir> [-png] [-bark] [-leaf] [-mesh]
// -mesh skips the painting and reuses the images cached by the last full run.
// -look (see look.h) does the same and only takes pictures of the big trees, into <asset dir>.
#include "bark.h"
#include "leaf.h"
#include "species.h"
#include "look.h"
#include <direct.h>

static void cacheOut(const char* path, const std::vector<std::vector<Img>*>& all) {
    FILE* f = fopen(path, "wb"); if (!f) return; for (auto* v : all) { int n = (int)v->size(); fwrite(&n, 4, 1, f); for (Img& i : *v) { int h[3] = { i.w, i.h, i.ch }; fwrite(h, 4, 3, f); std::vector<uint8_t> b(i.d.size()); for (size_t k = 0; k < b.size(); ++k) b[k] = u8(i.d[k] * .5f + .5f); fwrite(b.data(), 1, b.size(), f); } } fclose(f);
}
static bool cacheIn(const char* path, const std::vector<std::vector<Img>*>& all) {
    FILE* f = fopen(path, "rb"); if (!f) return false; for (auto* v : all) { int n = 0; if (fread(&n, 4, 1, f) != 1) { fclose(f); return false; } v->resize(n); for (Img& i : *v) { int h[3]; fread(h, 4, 3, f); i = Img(h[0], h[1], h[2]); std::vector<uint8_t> b(i.d.size()); fread(b.data(), 1, b.size(), f); for (size_t k = 0; k < b.size(); ++k) i.d[k] = (b[k] / 255.f - .5f) * 2; } } fclose(f); return true;
}

int main(int argc, char** argv) {
    std::string out = argc > 1 ? argv[1] : "."; std::string look; LookAt eye; bool png = false, leafOnly = false, barkOnly = false, meshOnly = false;
    for (int i = 2; i < argc; ++i) { std::string a = argv[i]; if (a == "-png") png = true; if (a == "-leaf") leafOnly = true; if (a == "-bark") barkOnly = true; if (a == "-mesh") meshOnly = true; if (a == "-look") { meshOnly = true; look = i + 1 < argc && argv[i + 1][0] != '-' ? argv[++i] : "all"; } if (i + 1 < argc) { if (a == "-turn") eye.turn = (float)atof(argv[++i]); if (a == "-bare") eye.bare = (float)atof(argv[++i]); if (a == "-lod") eye.lod = atoi(argv[++i]); } }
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
    for (int k = 0; k < 2; ++k) J.push_back([=] { return buildTree(planeSp(k), 11 + k * 7, 0, true); });
    for (int k = 0; k < 2; ++k) J.push_back([=] { return buildTree(elmSp(k), 23 + k * 13, k == 1, true); });
    for (int k = 0; k < 2; ++k) J.push_back([=] { return buildTree(locustSp(k), 37 + k * 5, 0, true); });
    for (int k = 0; k < 2; ++k) J.push_back([=] { return buildTree(oakSp(k), 131 + k * 5, 0, true); });
    for (int k = 0; k < 2; ++k) J.push_back([=] { return buildTree(pearSp(k), 151 + k * 5, 0, true); });
    if (!look.empty()) {
        J.push_back([] { return buildTree(ginkgoSp(), 53, 0, false); }); std::vector<MeshB> M(J.size()); par((int)J.size(), [&](int i) { M[i] = J[i](); }); printf("grown %.1fs\n", nowSec() - t0); ImpTex T = { &bc, &bd, &lc, &ln, &ld };
        std::vector<std::string> names; for (MeshB& m : M) if (look == "all" || m.name == look) names.push_back(m.name); std::string last; 
        for (size_t k = 0; k < M.size(); ++k) { MeshB& m = M[k]; if ((look != "all" && m.name != look) || m.name == last) continue; last = m.name; std::vector<Img> row; for (size_t j = k; j < M.size() && M[j].name == m.name; ++j) { LookAt e = eye; const float far = std::max(M[j].height * 1.15f, M[j].radius * 2.4f); e.eye = Vec3(far * .35f, 1.7f, -far); e.at = Vec3(0, M[j].height * .47f, 0); row.push_back(lookTree(M[j], T, e)); if (look != "all") { e.eye = Vec3(-3.2f, 1.7f, -3.6f); e.at = Vec3(0, 3.6f, 0); e.fov = 62; row.push_back(lookTree(M[j], T, e)); } }
            size_t bt = 0, lt = 0; bt = m.bark[0].i.size() / 3; lt = m.leaf[0].i.size() / 3; printf("%-8s H %.2f R %.2f bark %zu/%zu/%zu leaf %zu/%zu/%zu\n", m.name.c_str(), m.height, m.radius, bt, m.bark[1].i.size() / 3, m.bark[2].i.size() / 3, lt, m.leaf[1].i.size() / 3, m.leaf[2].i.size() / 3); pngChannels(out + "/look_" + m.name + ".png", lookSheet(row), 0, 3); }
        printf("looked %.1fs\n", nowSec() - t0); return 0;
    }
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
    for (MeshB& m : M) { if (!isTree(m.group)) { imp.push_back(-1); continue; } Img a, b, c; rasterTree(m, T, a, b, c); imp.push_back((int)ic.size()); ic.push_back(a); in.push_back(b); id.push_back(c); }
    if (png) { std::string d = out + "/impostor"; _mkdir(d.c_str()); for (size_t k = 0; k < ic.size(); ++k) pngChannels(d + "/impostor_" + std::to_string(k) + ".png", ic[k], 0, 4); }
    printf("impostors %.1fs\n", nowSec() - t0); writeMeshes(out + "/trees.pmtm", M, imp);
    addTex(ic, COLOUR_ALPHA); addTex(in, NORMAL2); addTex(id, DATA4); writeTex(out + "/trees_imp.pmtx");
    printf("done %.1fs\n", nowSec() - t0); return 0;
}
