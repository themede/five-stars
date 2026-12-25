// head.h - what hair is grown on: a finished person as the game wears them
// (resident.mesh), and the marks of the head. Nothing here is a fixed place: eyes are the
// middles of the eyeballs, the ear is where the head is widest, the lashes of the
// mesh show where the edge of the lid is. docs/anatomy/HAIR.md, section 2.
#pragma once
#include "../../../src/hair/HairAsset.h"
#include "../../../src/render/Renderer.h"
#include "../../../src/anim/Skeleton.h"
#include "../../core/base.h"
#include "../../core/noise.h"
#include <array>
#include <cstdio>
#include <functional>
#include <map>
#include <unordered_map>

namespace hair {
using namespace pm;

struct Marks {
    Vec3 eye, ear, vertex, chin, mouth;     // of the +x side where there are two; world, bind pose
    float side = .072f;                     // half width of the head at the temple
};
struct LashRoot { Vec3 p, tip; bool upper; };
struct Head {
    HairSkin all;                           // head and body, for the solids
    HairSkin skin;                          // the skin of the head alone
    std::vector<uint32_t> vertex;           // which vertex of the head mesh each of `skin` is
    std::vector<float> line;                // per vertex of `skin`: metres above the hair line, less than 0 = none grows
    std::vector<LashRoot> lash;
    Marks m; bool woman = false;
    float mm = .001f, across = .001f;       // a millimetre of the portraits on this head, up and across
};

inline Vec3 unit(const Vec3& v, const Vec3& or_ = Vec3(0,-1,0)) { return normalizeSafe(v, or_); }
inline Vec3 flip(const Vec3& v, float side) { return Vec3(v.x*side, v.y, v.z); }

// The line hair starts at, millimetres above the pupils by the direction seen from the middle of
// the head: the same curve the portraits were painted with (portrait/head.h hairline()), stretched to
// this head by the height of its crown.
inline float hairLine(float az, bool woman) {
    auto s = [](float a, float b, float x) { return smoothstep01((x - a)/(b - a)); };
    return woman ? 70 - 31*s(.10f,.78f,az) - 35*s(.84f,1.36f,az) + 13*s(1.39f,1.66f,az) - 78*s(1.76f,2.68f,az)
                 : 67 - 9*s(.3f,.89f,az) - 54*s(.87f,1.36f,az) + 13*s(1.39f,1.66f,az) - 78*s(1.76f,2.68f,az);
}

inline bool loadHead(const std::string& path, Head& h, std::string& error) {
    FILE* f = nullptr; if (fopen_s(&f, path.c_str(), "rb") || !f) { error = path + " is missing"; return false; }
    uint32_t top[4]; bool ok = fread(top, 4, 4, f) == 4 && top[2] == sizeof(SkinVertex); std::vector<SkinVertex> v[2]; std::vector<uint32_t> ix[2];
    for (int p = 0; p < 2 && ok; ++p) { uint32_t n[2]; ok = fread(n, 4, 2, f) == 2 && n[0] < 2000000 && n[1] < 12000000; if (!ok) break; v[p].resize(n[0]); ix[p].resize(n[1]); ok = fread(v[p].data(), sizeof(SkinVertex), n[0], f) == n[0] && fread(ix[p].data(), 4, n[1], f) == n[1]; }
    fclose(f); if (!ok) { error = path + " is damaged or of another build"; return false; }
    // Connected parts of the head: the largest is the skin, the smallest blades are lashes.
    const std::vector<SkinVertex>& q = v[1]; const std::vector<uint32_t>& t = ix[1]; std::vector<int> up(q.size()), id(q.size()); std::map<std::array<int,3>, int> weld;
    for (size_t i = 0; i < q.size(); ++i) { up[i] = (int)i; id[i] = weld.insert({ { (int)std::lround(q[i].pos.x*1e5f), (int)std::lround(q[i].pos.y*1e5f), (int)std::lround(q[i].pos.z*1e5f) }, (int)i }).first->second; }
    auto root = [&](int a) { while (up[a] != a) a = up[a] = up[up[a]]; return a; };
    auto cards = [&](uint32_t i) { return q[i].mat[3] == 106; }; auto ball = [&](uint32_t i) { return q[i].mat[3] == 109 || q[i].mat[3] == 110; };
    for (size_t k = 0; k + 2 < t.size(); k += 3) if (!cards(t[k])) for (int e = 1; e < 3; ++e) up[root(id[t[k]])] = root(id[t[k + e]]);
    std::map<int, std::vector<uint32_t>> part; for (size_t i = 0; i < q.size(); ++i) if (!cards((uint32_t)i)) part[root(id[i])].push_back((uint32_t)i);
    int big = -1; size_t most = 0; for (auto& p : part) if (p.second.size() > most) { most = p.second.size(); big = p.first; }
    if (big < 0) { error = path + " has no head"; return false; }
    Vec3 eye; int n = 0; for (size_t i = 0; i < q.size(); ++i) if (ball((uint32_t)i)) { eye = eye + Vec3(std::fabs(q[i].pos.x), q[i].pos.y, q[i].pos.z); ++n; h.woman = q[i].mat[3] == 110; }
    if (!n) { error = path + " has no eyeballs"; return false; } h.m.eye = eye*(1.f/n);
    std::vector<int> to(q.size(), -1);
    for (uint32_t i : part[big]) { to[i] = (int)h.skin.p.size(); h.skin.p.push_back(q[i].pos); h.skin.n.push_back(q[i].nrm); h.vertex.push_back(i); }
    for (size_t k = 0; k + 2 < t.size(); k += 3) if (to[t[k]] >= 0) for (int e = 0; e < 3; ++e) h.skin.tri.push_back((uint32_t)to[t[k + e]]);
    for (auto& p : part) if (p.second.size() < 40 && std::fabs(q[p.second[0]].pos.y - h.m.eye.y) < .025f) {
        // A blade: its two widest points are the root. They come in pairs from root to tip.
        const auto& i = p.second; const size_t e = i.size(); LashRoot l; for (size_t k = 0; k + 14 <= e; k += 14) { l.p = (q[i[k]].pos + q[i[k + 1]].pos)*.5f; l.tip = (q[i[k + 12]].pos + q[i[k + 13]].pos)*.5f; l.upper = l.tip.y > l.p.y; h.lash.push_back(l); } }
    HumanRig rig; rig.build(); h.skin.head = rig.skel.bindWorldPos[rig.head]; h.skin.chest = rig.skel.bindWorldPos[rig.chest];
    h.all = h.skin; const uint32_t base = (uint32_t)h.all.p.size(); for (const SkinVertex& s : v[0]) { h.all.p.push_back(s.pos); h.all.n.push_back(s.nrm); } for (uint32_t k : ix[0]) h.all.tri.push_back(k + base);

    // ---- marks ----
    Marks& m = h.m; m.vertex = Vec3(0, -9, 0); for (const Vec3& p : h.skin.p) if (p.y > m.vertex.y) m.vertex = p; m.vertex.x = 0;
    float wide = 0; for (const Vec3& p : h.skin.p) if (p.y > m.eye.y - .045f && p.y < m.eye.y + .015f) wide = std::max(wide, p.x);
    Vec3 ear; n = 0; for (const Vec3& p : h.skin.p) if (p.x > wide - .006f && p.y > m.eye.y - .045f && p.y < m.eye.y + .015f) { ear = ear + p; ++n; } m.ear = ear*(1.f/std::max(1, n)); m.ear.y = m.eye.y - .018f; m.ear.z += .006f;
    m.side = 0; for (const Vec3& p : h.skin.p) if (std::fabs(p.y - m.eye.y - .030f) < .004f) m.side = std::max(m.side, p.x);
    m.chin = Vec3(0, 0, -9); for (const Vec3& p : h.skin.p) if (std::fabs(p.x) < .004f && p.y < m.eye.y - .092f && p.y > m.eye.y - .135f && p.z > m.chin.z) m.chin = p;
    m.mouth = Vec3(0, lerpf(m.eye.y, m.chin.y, .62f), m.chin.z);
    const float mm = h.mm = h.woman ? .001030f : .001085f, across = h.across = h.woman ? .000900f : .000950f;
    for (const Vec3& p : h.skin.p) { const float x = std::fabs(p.x)/across, y = (p.y - m.eye.y)/mm, z = p.z/mm; h.line.push_back((y - hairLine(std::atan2(x/74.f, (z + 7)/92.f), h.woman))*mm); }
    // Ears stand in the way of the curve: what is on them grows nothing.
    for (size_t i = 0; i < h.skin.p.size(); ++i) { const Vec3& p = h.skin.p[i]; if (std::fabs(p.x) > m.side + .001f && p.y < m.ear.y + .036f && p.y > m.ear.y - .05f && p.z > m.ear.z - .030f && p.z < m.ear.z + .022f) h.line[i] = -1; }
    return true;
}
} // namespace hair
