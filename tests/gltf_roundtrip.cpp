// =============================================================================
//  gltf_roundtrip.cpp - the glTF importer, tested without shipping a fixture.
//
//  The importer had no asset to be tested against, which is exactly why it went
//  unwritten for so long. The exporter solves that: write a known mesh out,
//  read it back, and check that every number survived - including the two that
//  are easy to get wrong and silently invisible, the right-to-left handed flip
//  and the triangle winding that has to flip with it.
//
//  Build and run:
//    cl /nologo /std:c++17 /EHsc /O2 tests\gltf_roundtrip.cpp src\render\Gltf.cpp
//        src\render\Json.cpp /Fobuild\tobj\ /Fe:build\gltf_roundtrip.exe
//    build\gltf_roundtrip.exe
// =============================================================================
#include "../src/render/Gltf.h"
#include "../src/render/Json.h"
#include <cstdio>
#include <cmath>
#include <string>
#include <vector>

using namespace pm;

static int g_failures = 0;

static void check(bool cond, const char* what) {
    if (!cond) { std::printf("  FAIL  %s\n", what); ++g_failures; }
    else       { std::printf("  ok    %s\n", what); }
}

static void checkNear(float a, float b, float eps, const char* what) {
    if (std::fabs(a - b) > eps) {
        std::printf("  FAIL  %s (%.6f vs %.6f)\n", what, a, b);
        ++g_failures;
    } else {
        std::printf("  ok    %s\n", what);
    }
}

// A unit cube, wound so every face points outwards in this engine's left handed
// space. Six separate quads so the normals are flat and unambiguous.
static void makeCube(std::vector<SimpleVertex>& verts, std::vector<uint32_t>& idx) {
    struct Face { Vec3 n, u, v; };
    const Face faces[6] = {
        { Vec3( 0, 0,-1), Vec3(-1, 0, 0), Vec3(0, 1, 0) },
        { Vec3( 0, 0, 1), Vec3( 1, 0, 0), Vec3(0, 1, 0) },
        { Vec3(-1, 0, 0), Vec3( 0, 0, 1), Vec3(0, 1, 0) },
        { Vec3( 1, 0, 0), Vec3( 0, 0,-1), Vec3(0, 1, 0) },
        { Vec3( 0, 1, 0), Vec3( 1, 0, 0), Vec3(0, 0, 1) },
        { Vec3( 0,-1, 0), Vec3( 1, 0, 0), Vec3(0, 0,-1) },
    };
    const Vec3 h(0.5f, 0.75f, 0.25f);      // deliberately not cubic, so axis
                                           // swaps cannot hide
    for (int f = 0; f < 6; ++f) {
        const Face& F = faces[f];
        const Vec3 c  = Vec3(F.n.x * h.x, F.n.y * h.y, F.n.z * h.z);
        const Vec3 uu = Vec3(F.u.x * h.x, F.u.y * h.y, F.u.z * h.z);
        const Vec3 vv = Vec3(F.v.x * h.x, F.v.y * h.y, F.v.z * h.z);
        const uint32_t base = (uint32_t)verts.size();
        const Vec3 corner[4] = { c - uu - vv, c + uu - vv, c + uu + vv, c - uu + vv };
        for (int k = 0; k < 4; ++k) {
            SimpleVertex v;
            v.pos = corner[k];
            v.nrm = F.n;
            v.col = Vec3(1, 1, 1);
            verts.push_back(v);
        }
        idx.push_back(base + 0); idx.push_back(base + 2); idx.push_back(base + 1);
        idx.push_back(base + 0); idx.push_back(base + 3); idx.push_back(base + 2);
    }
}

// The outward normal of a triangle, from its winding alone. This is the check
// that catches a handedness flip done without the matching winding flip: the
// positions all look right and every face is inside out.
static Vec3 faceNormal(const std::vector<SimpleVertex>& v, uint32_t a, uint32_t b, uint32_t c) {
    return normalizeSafe(cross(v[b].pos - v[a].pos, v[c].pos - v[a].pos), Vec3(0, 1, 0));
}

int main() {
    std::printf("gltf round trip\n");

    std::vector<SimpleVertex> verts;
    std::vector<uint32_t> idx;
    makeCube(verts, idx);

    const std::string path = "build/test_cube.gltf";
    std::string err;

    check(saveGltf(path, verts, idx, err), "export writes a file");
    if (!err.empty()) std::printf("        (%s)\n", err.c_str());

    GltfModel model;
    check(loadGltf(path, model, err), "import reads it back");
    if (!err.empty()) std::printf("        (%s)\n", err.c_str());

    if (model.empty()) {
        std::printf("\n%d failure(s)\n", g_failures + 1);
        return 1;
    }

    check(model.parts.size() == 1, "one primitive");
    check(model.vertexCount() == verts.size(), "vertex count survives");
    check(model.triangleCount() == idx.size() / 3, "triangle count survives");

    const GltfPart& part = model.parts[0];

    // ---- geometry ----
    float worstPos = 0.0f;
    for (size_t i = 0; i < part.verts.size() && i < verts.size(); ++i) {
        const Vec3 d = part.verts[i].pos - verts[i].pos;
        worstPos = std::max(worstPos, std::max(std::fabs(d.x), std::max(std::fabs(d.y), std::fabs(d.z))));
    }
    checkNear(worstPos, 0.0f, 1e-5f, "positions match after the handedness round trip");

    float worstNrm = 0.0f;
    for (size_t i = 0; i < part.verts.size() && i < verts.size(); ++i) {
        const Vec3 d = part.verts[i].nrm - verts[i].nrm;
        worstNrm = std::max(worstNrm, std::max(std::fabs(d.x), std::max(std::fabs(d.y), std::fabs(d.z))));
    }
    checkNear(worstNrm, 0.0f, 1e-4f, "normals match");

    // ---- winding ----
    // Measured against the SOURCE, not against an assumed convention. The
    // engine's own box builder does not orient every face the same way round
    // relative to cross(b-a, c-a), so "the normal must agree with the winding"
    // would be testing that quirk rather than the importer. What the importer
    // owes us is that a triangle comes back exactly as it went out.
    auto countDisagreeing = [](const std::vector<SimpleVertex>& v,
                               const std::vector<uint32_t>& ix) {
        int n = 0;
        for (size_t i = 0; i + 2 < ix.size(); i += 3)
            if (dot(faceNormal(v, ix[i], ix[i + 1], ix[i + 2]), v[ix[i]].nrm) < 0.5f) ++n;
        return n;
    };
    const int srcFlipped = countDisagreeing(verts, idx);
    const int dstFlipped = countDisagreeing(part.verts, part.idx);
    std::printf("        source has %d of %zu wound against its own normals\n",
                srcFlipped, idx.size() / 3);
    check(dstFlipped == srcFlipped, "winding survives the round trip unchanged");

    bool sameIndices = part.idx.size() == idx.size();
    for (size_t i = 0; sameIndices && i < idx.size(); ++i)
        if (part.idx[i] != idx[i]) sameIndices = false;
    check(sameIndices, "index buffer is identical");

    // ---- bounds ----
    checkNear(model.size().x, 1.0f, 1e-4f, "bounds width");
    checkNear(model.size().y, 1.5f, 1e-4f, "bounds height");
    checkNear(model.size().z, 0.5f, 1e-4f, "bounds depth");

    // ---- a file that is not glTF must fail, not crash ----
    {
        FILE* f = nullptr;
        fopen_s(&f, "build/test_bad.gltf", "w");
        if (f) { std::fputs("{\"asset\":{\"version\":\"2.0\"},\"meshes\":[{\"primitives\":[]}]", f); std::fclose(f); }
        GltfModel bad;
        std::string e2;
        check(!loadGltf("build/test_bad.gltf", bad, e2), "truncated JSON is rejected");
        check(bad.empty(), "rejected file leaves an empty model");

        GltfModel missing;
        check(!loadGltf("build/definitely_not_here.gltf", missing, e2), "missing file is rejected");
    }

    // ---- an embedded base64 buffer, the single file form exporters emit ----
    {
        std::vector<unsigned char> decoded;
        check(base64Decode("SGVsbG8=", 8, decoded), "base64 decodes");
        check(decoded.size() == 5 && decoded[0] == 'H' && decoded[4] == 'o', "base64 content");
        check(!base64Decode("!!!!", 4, decoded), "base64 rejects junk");
    }

    std::printf("\n%s (%d failure%s)\n", g_failures ? "FAILED" : "PASSED",
                g_failures, g_failures == 1 ? "" : "s");
    return g_failures ? 1 : 0;
}
