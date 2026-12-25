// minds_draw.h - somebody dressed by Townsfolk, with what they hold, as plain triangles.
#pragma once
#include "folk_draw.h"
#include "../src/game/MindsStage.h"
#include "../src/game/Townsfolk.h"

namespace pm {

inline void mindsBody(NyPart& out, const Townsfolk& town, int look, int level, const Mat4* b) {
    const tfolk::TfMesh& m = town.models()[(size_t)town.modelOf(look)].mesh[level];
    SimpleMeshData& to = out.of(NySkin::Plaster);
    for (int k = 0; k < 2; ++k) {
        const Vec3 tint = k ? town.tintOf(look) : Vec3(1, 1, 1);
        std::vector<Vec3> at(m.part[k].v.size());
        for (size_t i = 0; i < at.size(); ++i) {
            const SkinVertex& s = m.part[k].v[i];
            for (int j = 0; j < 4; ++j) if (s.weight[j]) at[i] += transformPoint(b[s.bone[j]], s.pos) * ((float)s.weight[j] / 255.0f);
        }
        for (size_t i = 0; i + 2 < m.part[k].idx.size(); i += 3) {
            const uint32_t p = m.part[k].idx[i], q = m.part[k].idx[i + 1], r = m.part[k].idx[i + 2];
            const Vec3 n = cross(at[q] - at[p], at[r] - at[p]);
            if (length(n) < 1e-9f) continue;
            const Vec3 c = m.part[k].v[p].col * tint * 1.7f;
            nymesh::tri(to, n, at[p], at[q], at[r], Vec3(clampf(c.x, .02f, .8f), clampf(c.y, .02f, .8f), clampf(c.z, .02f, .8f)));
        }
    }
}
inline void mindsMover(NyPart& out, const NyMover& m, const Vec3& eye, float within) {
    for (const NyModel& one : m.models) for (const Mat4& at : one.at) if (length(transformPoint(at, Vec3()) - eye) < within) FolkMesh::append(out, one.part, at);
}

} // namespace pm
