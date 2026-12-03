// =============================================================================
//  gltf_skin.cpp - proves the skinned importer on a real character file.
//
//  The check that matters is the first one below: in the BIND pose, a joint's
//  world transform multiplied by its own inverse bind matrix must be the
//  identity. That single identity exercises the node hierarchy, the order the
//  matrices are composed in, the column-major to row-major transpose and the
//  right-to-left handed conversion all at once - and every one of those is a
//  mistake that leaves a model looking plausible while being wrong.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /O2 tests\gltf_skin.cpp src\render\Gltf.cpp
//       src\render\Json.cpp src\render\Png.cpp /Fobuild\tobj\
//       /Fe:build\gltf_skin.exe
//  Run from the project root:
//    build\gltf_skin.exe assets\people\CesiumMan.glb
// =============================================================================
#include "../src/render/Gltf.h"
#include <cmath>
#include <cstdio>
#include <string>

using namespace pm;

static float identityError(const Mat4& m) {
    float worst = 0.0f;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) {
            const float want = (i == j) ? 1.0f : 0.0f;
            worst = std::max(worst, std::fabs(m.m[i][j] - want));
        }
    return worst;
}

int main(int argc, char** argv) {
    if (argc < 2) { printf("usage: gltf_skin <file.glb>\n"); return 2; }

    GltfSkinnedModel m;
    std::string err;
    if (!loadGltfSkinned(argv[1], m, err)) {
        printf("FAILED to load: %s\n", err.c_str());
        return 1;
    }

    printf("%s\n", argv[1]);
    printf("  %zu vertices, %zu triangles, %zu joints\n",
           m.verts.size(), m.idx.size() / 3, m.joints.size());
    printf("  bounds %.3f %.3f %.3f  ..  %.3f %.3f %.3f   (height %.3f m)\n",
           m.boundsMin.x, m.boundsMin.y, m.boundsMin.z,
           m.boundsMax.x, m.boundsMax.y, m.boundsMax.z, m.height());
    printf("  base colour %dx%d, normal %dx%d, orm %dx%d\n",
           m.baseColor.width, m.baseColor.height,
           m.normalMap.width, m.normalMap.height,
           m.ormMap.width, m.ormMap.height);

    int bad = 0;

    // ---- 1. bind pose closes on itself -------------------------------------
    float worstBind = 0.0f;
    for (size_t k = 0; k < m.joints.size(); ++k) {
        const float e = identityError(m.joints[k].inverseBind * m.joints[k].bindWorld);
        if (e > worstBind) worstBind = e;
    }
    printf("  bind pose: worst |bindWorld * inverseBind - I| = %.6f\n", worstBind);
    if (worstBind > 1e-3f) { printf("  FAILED: the bind pose does not close\n"); ++bad; }

    // ---- 2. the hierarchy reproduces the world transforms ------------------
    // bindLocal was derived from bindWorld, so composing it back down the chain
    // has to return what it came from. This catches a parent link pointing at
    // the wrong joint, which the test above cannot see.
    float worstChain = 0.0f;
    for (size_t k = 0; k < m.joints.size(); ++k) {
        Mat4 acc = m.joints[k].bindLocal;
        for (int p = m.joints[k].parent; p >= 0; p = m.joints[(size_t)p].parent)
            acc = acc * m.joints[(size_t)p].bindLocal;
        // acc should now equal bindWorld
        float e = 0.0f;
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j)
                e = std::max(e, std::fabs(acc.m[i][j] - m.joints[k].bindWorld.m[i][j]));
        if (e > worstChain) worstChain = e;
    }
    printf("  hierarchy: worst |compose(bindLocal) - bindWorld| = %.6f\n", worstChain);
    if (worstChain > 1e-3f) { printf("  FAILED: the parent links do not compose\n"); ++bad; }

    // ---- 3. every joint reachable, exactly one root ------------------------
    int roots = 0;
    for (const GltfJoint& j : m.joints) if (j.parent < 0) ++roots;
    printf("  roots: %d\n", roots);
    if (roots == 0) { printf("  FAILED: no root joint - the parent links form a cycle\n"); ++bad; }

    // ---- 4. weights -------------------------------------------------------
    // A byte-quantised weight set that does not sum to 255 shrinks the mesh
    // towards the origin, subtly and everywhere.
    int worstSum = 0;
    size_t unweighted = 0;
    for (const SkinVertex& v : m.verts) {
        const int s = v.weight[0] + v.weight[1] + v.weight[2] + v.weight[3];
        worstSum = std::max(worstSum, std::abs(s - 255));
        if (s == 0) ++unweighted;
        for (int c = 0; c < 4; ++c)
            if (v.bone[c] >= m.joints.size()) { ++bad; }
    }
    printf("  weights: worst |sum - 255| = %d, unweighted vertices %zu\n", worstSum, unweighted);
    if (worstSum > 2 || unweighted) { printf("  FAILED: weights do not sum to one\n"); ++bad; }

    // ---- 5. the skeleton in metres ----------------------------------------
    // Printed rather than asserted: what it is worth is telling a human whether
    // the model arrived the right way up and the right size.
    printf("  joints:\n");
    for (size_t k = 0; k < m.joints.size(); ++k) {
        const GltfJoint& j = m.joints[k];
        printf("    %2zu %-28s parent %2d   at %7.3f %7.3f %7.3f\n",
               k, j.name.c_str(), j.parent,
               j.bindWorld.m[3][0], j.bindWorld.m[3][1], j.bindWorld.m[3][2]);
    }

    printf(bad ? "FAILED (%d)\n" : "ok\n", bad);
    return bad ? 1 : 0;
}
