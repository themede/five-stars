// =============================================================================
//  carriage_bake.cpp - the new bodies of forge/lib/anatomy as small files, so
//  that carriage_test.cpp and carriage_view.cpp can walk in them. Not a test.
//
//    carriage_bake <folder> [figure:female:age ...]      none: everybody the two need
//
//  <folder>\<figure>_<m|w>_<age>.body: level 1 of the skin, weights on the 26 bones
//  (a finger goes with its hand), two eyes. Read by tests/carriage_body.h.
//  Needs forge\build.bat libs. Then (forge\ is not under tests\ or src\, so not by ctest.js):
//    cl /nologo /c /std:c++17 /EHsc /O2 /bigobj /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN /W3 /fp:fast
//       tests\carriage_bake.cpp /Fobuild\forge\recipes\carriage_bake.obj
//    link /nologo /SUBSYSTEM:CONSOLE build\forge\recipes\carriage_bake.obj build\forge\forge_core.lib
//       build\forge\forge_engine.lib /OUT:build\forge\carriage_bake.exe user32.lib gdi32.lib
// =============================================================================
#include "../forge/lib/anatomy/person.h"
#include "carriage_body.h"
using namespace anat;

static bool bake(const std::string& folder, int figure, bool female, float age) {
    Who w; w.female = female; w.age = age; w.shape = pm::figureShape((pm::Figure)figure);
    const Body b = person(w);
    skin::Sources src; src.dresses = true;
    src.carve = [](const Body& q, const Vec3& p, float d) { return face::formOf(q)->dress(p, d); };
    const skin::Flesh f(b, src);
    const skin::GameMesh g = skin::wear(f);
    pm::BakedBody o;
    const auto& P = g.bind(1); const auto& N = g.bindN(1);
    for (size_t i = 0; i < g.count[1]; ++i) {
        pm::BakedVert v; v.pos = P[i]; v.nrm = N[i];
        int left = 255, most = 0;
        for (int k = 0; k < 4; ++k) {
            const int bone = g.w[i].b[k];
            v.bone[k] = (uint8_t)(bone < 26 ? bone : b.rig.hand[(bone - 26) / 15]);
            v.weight[k] = (uint8_t)(g.w[i].w[k] * 255.0f + 0.5f);
            left -= v.weight[k]; if (v.weight[k] > v.weight[most]) most = k;
        }
        v.weight[most] = (uint8_t)(v.weight[most] + left);
        o.verts.push_back(v);
    }
    o.tris = g.tris(1);
    o.skin = (uint32_t)o.verts.size();
    for (int s = 0; s < 2; ++s) {                                // eyes: plain balls
        Vec3 e = b.at("eye"); if (!s) e.x = -e.x;
        const uint32_t base = (uint32_t)o.verts.size(); const int n = 12;
        for (int y = 0; y <= n; ++y) for (int x = 0; x <= n; ++x) {
            const float a = kPi * (float)y / n, c = 2 * kPi * (float)x / n;
            pm::BakedVert v; v.nrm = Vec3(std::sin(a) * std::cos(c), std::sin(a) * std::sin(c), std::cos(a)); v.pos = e + v.nrm * 0.0120f;
            v.bone[0] = (uint8_t)b.rig.head; v.weight[0] = 255; o.verts.push_back(v);
        }
        for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) {
            const uint32_t i = base + (uint32_t)(y * (n + 1) + x);
            for (uint32_t k : { i, i + n + 1, i + 1, i + 1, i + n + 1, i + n + 2 }) o.tris.push_back(k);
        }
    }
    const std::string at = folder + "\\" + pm::bodyFile(figure, female, age);
    const bool ok = o.save(at);
    std::printf("%s %s: %zu vertices, %.0f s\n", ok ? "wrote" : "CANNOT WRITE", at.c_str(), o.verts.size(), f.seconds + g.seconds);
    std::fflush(stdout);
    return ok;
}

int main(int argc, char** argv) {
    if (argc < 2) { std::printf("carriage_bake <folder> [figure:female:age ...]\n"); return 2; }
    std::vector<std::array<int, 3>> who;
    for (int i = 2; i < argc; ++i) {
        std::array<int, 3> q{};
        if (sscanf_s(argv[i], "%d:%d:%d", &q[0], &q[1], &q[2]) != 3) { std::printf("what is '%s'?\n", argv[i]); return 2; }
        who.push_back(q);
    }
    if (who.empty()) {
        for (int f = 0; f < 8; ++f) for (int w = 0; w < 2; ++w) who.push_back({ f, w, 30 });
        for (int f : { 0, 6 }) for (int w = 0; w < 2; ++w) who.push_back({ f, w, 75 });
    }
    int bad = 0;
    for (const auto& q : who) bad += !bake(argv[1], q[0], q[1] != 0, (float)q[2]);
    return bad;
}
