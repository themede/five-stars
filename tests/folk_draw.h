// folk_draw.h - a skinned person as plain triangles, so nyPicture can draw the folk.
#pragma once
#include "ny_view.h"
#include "../src/game/FolkPose.h"
#include "../src/game/FolkProps.h"
#include <fstream>
#include <string>

namespace pm {

struct FolkMesh {
    std::vector<SkinVertex> v;
    std::vector<uint32_t> idx;
    HumanRig rig;
    // The coarsest level of a resident's mesh.
    bool load(const char* path) {
        rig.build();
        std::ifstream in(path, std::ios::binary);
        uint32_t head[4];
        if (!in.read((char*)head, 16) || head[2] != sizeof(SkinVertex)) return false;
        std::vector<char> rest((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        // Two counts and their arrays, over and over; the last ones are the coarsest.
        std::vector<std::pair<size_t, std::pair<uint32_t, uint32_t>>> chunks;
        for (size_t at = 0; at + 8 <= rest.size();) {
            uint32_t n[2];
            memcpy(n, &rest[at], 8);
            const size_t need = (size_t)n[0] * sizeof(SkinVertex) + (size_t)n[1] * 4;
            if (at + 8 + need > rest.size()) break;
            chunks.push_back({ at + 8, { n[0], n[1] } });
            at += 8 + need;
        }
        const size_t per = chunks.size() / 3;
        if (!per) return false;
        for (size_t c = chunks.size() - per; c < chunks.size(); ++c) {
            const uint32_t nv = chunks[c].second.first, ni = chunks[c].second.second, base = (uint32_t)v.size();
            if (!nv || !ni) continue;
            v.resize(base + nv);
            memcpy((void*)&v[base], &rest[chunks[c].first], nv * sizeof(SkinVertex));
            const size_t i0 = idx.size();
            idx.resize(i0 + ni);
            memcpy(&idx[i0], &rest[chunks[c].first + nv * sizeof(SkinVertex)], ni * 4);
            for (size_t i = i0; i < idx.size(); ++i) idx[i] += base;
        }
        return !v.empty();
    }
    void draw(NyPart& out, const FolkPose& p, const Mat4& place, const Vec3& shirt) const {
        Mat4 b[64];
        folkBones(p, rig, place, b);
        SimpleMeshData& m = out.of(NySkin::Plaster);
        std::vector<Vec3> at(v.size());
        for (size_t i = 0; i < v.size(); ++i) {
            Vec3 s;
            for (int k = 0; k < 4; ++k) if (v[i].weight[k]) s = s + transformPoint(b[v[i].bone[k]], v[i].pos) * ((float)v[i].weight[k] / 255.0f);
            at[i] = s;
        }
        const HumanRig& r = rig;
        for (size_t i = 0; i + 2 < idx.size(); i += 3) {
            const Vec3 &a = at[idx[i]], &c = at[idx[i + 1]], &d = at[idx[i + 2]];
            const int bone = v[idx[i]].bone[0];
            Vec3 col = shirt;
            if (bone == r.head || bone == r.neck || bone == r.hand[0] || bone == r.hand[1]) col = Vec3(.50f, .33f, .24f);
            else if (bone == r.foot[0] || bone == r.foot[1] || bone == r.toe[0] || bone == r.toe[1]) col = Vec3(.10f, .08f, .07f);
            else if (bone == r.pelvis || bone == r.thigh[0] || bone == r.thigh[1] || bone == r.calf[0] || bone == r.calf[1]) col = Vec3(.12f, .15f, .24f);
            // The mesh's own winding decides what is outside.
            const Vec3 n = cross(c - a, d - a);
            if (length(n) < 1e-9f) continue;
            nymesh::tri(m, n, a, c, d, col);
        }
    }
    void things(NyPart& out, const FolkPose& p, const Mat4& place, const FolkProps& props) const {
        for (int i = 0; i < p.items; ++i) append(out, props.models[(size_t)p.item[i].prop].part, matFromQuatPos(p.item[i].rot, p.item[i].pos) * place);
    }
    static void append(NyPart& out, const NyPart& in, const Mat4& at) {
        auto one = [&](SimpleMeshData& to, const SimpleMeshData& m) {
            const uint32_t base = (uint32_t)to.verts.size();
            for (SimpleVertex v : m.verts) { v.pos = transformPoint(at, v.pos); v.nrm = normalizeSafe(transformPoint(at, v.nrm) - transformPoint(at, Vec3()), Vec3(0, 1, 0)); to.verts.push_back(v); }
            for (auto i : m.idx) to.idx.push_back((decltype(i))(i + base));
        };
        for (int s = 0; s < (int)NySkin::Count; ++s) one(out.skin[s], in.skin[s]);
        one(out.glass, in.glass); one(out.paint, in.paint); one(out.glow, in.glow);
    }
};

inline Mat4 folkPlace(const Vec3& at, float yaw) { return matFromQuatPos(Quat::rotY(yaw), at); }

} // namespace pm
