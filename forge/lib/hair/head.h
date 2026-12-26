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
    Marks m; bool woman = false, anatomical = false;
    float mm = .001f, across = .001f;       // a millimetre of the portraits on this head, up and across
};

inline Vec3 unit(const Vec3& v, const Vec3& or_ = Vec3(0,-1,0)) { return normalizeSafe(v, or_); }
inline Vec3 flip(const Vec3& v, float side) { return Vec3(v.x*side, v.y, v.z); }

// The hair line the skin maps of the anatomical heads are made with (forge/lib/anatomy/maps_skin.inl, hairline()): by the height
// of the glabella and of the ear, and the angle from the front.
inline float anatomicalLine(const Vec3& p, float eyeY, bool f) {
    const float a = std::atan2(std::fabs(p.x), p.z)*RAD2DEG, g = eyeY + .017f, e = eyeY - .0185f, up = .052f;
    const float k[][2] = { {0,g+up},{22,g+up+.002f},{36,g+up-.002f},{47,g+(f?.030f:.032f)},{57,g+(f?.014f:.010f)},{66,g-.006f},{73,e+.006f},{79,e-.002f},{86,e+.022f},{96,e+.030f},{108,e+.020f},{118,e-.014f},{135,e-.044f},{180,e-.056f} };
    float y = k[13][1]; for (int i = 0; i < 13; ++i) if (a <= k[i+1][0]) { y = lerpf(k[i][1], k[i+1][1], smoothstep01((a - k[i][0])/(k[i+1][0] - k[i][0]))); break; } return p.y - y + .0025f*noise(p*140.f);
}
// Where lashes stand on a head that carries none: seen from the front, the edge between skin and eyeball in every column.
template <class Ball> void lidEdges(const std::vector<SkinVertex>& q, const std::vector<uint32_t>& t, const Ball& ball, Head& h) {
    const float c = .0002f; const int W = 180, H = 130;
    for (int s = 0; s < 2; ++s) {
        const float sg = s ? -1.f : 1.f, x0 = h.m.eye.x*sg - W*c*.5f, y0 = h.m.eye.y - H*c*.5f; std::vector<float> z(W*H, -9.f); std::vector<uint8_t> isBall(W*H, 0);
        for (size_t k = 0; k + 2 < t.size(); k += 3) { const Vec3 &A = q[t[k]].pos, &B = q[t[k+1]].pos, &C = q[t[k+2]].pos; if (q[t[k]].mat[3] == 106) continue;
            const int ax = std::max(0, (int)std::ceil((std::min(A.x, std::min(B.x, C.x)) - x0)/c)), bx = std::min(W - 1, (int)std::floor((std::max(A.x, std::max(B.x, C.x)) - x0)/c)), ay = std::max(0, (int)std::ceil((std::min(A.y, std::min(B.y, C.y)) - y0)/c)), by = std::min(H - 1, (int)std::floor((std::max(A.y, std::max(B.y, C.y)) - y0)/c));
            const float d = (B.x - A.x)*(C.y - A.y) - (C.x - A.x)*(B.y - A.y); if (std::fabs(d) < 1e-14f) continue;
            for (int y = ay; y <= by; ++y) for (int x = ax; x <= bx; ++x) { const float px = x0 + x*c, py = y0 + y*c, u = ((px - A.x)*(C.y - A.y) - (C.x - A.x)*(py - A.y))/d, v = ((B.x - A.x)*(py - A.y) - (px - A.x)*(B.y - A.y))/d; if (u < 0 || v < 0 || u + v > 1) continue;
                const float w = A.z*(1 - u - v) + B.z*u + C.z*v; if (w > z[y*W + x]) { z[y*W + x] = w; isBall[y*W + x] = ball(t[k]); } } }
        for (int x = 2; x < W - 2; x += 4) { int lo = -1, hi = -1; for (int y = 1; y < H - 1; ++y) if (isBall[y*W + x]) { if (lo < 0) lo = y; hi = y; } if (lo < 1 || hi - lo < 12) continue;       // not in the corners
            auto at = [&](int y) { return Vec3(x0 + x*c, y0 + y*c, z[y*W + x]); };
            h.lash.push_back({ at(std::min(H - 1, hi + 2)), at(hi + 2) + Vec3(0,.005f,.005f), true }); h.lash.push_back({ at(std::max(0, lo - 2)), at(lo - 2) + Vec3(0,-.004f,.004f), false }); }
    }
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
    auto made = [&](uint32_t i) { return q[i].mat[3] == 113 || q[i].mat[3] == 114; };       // eyeballs of the anatomical heads (forge/lib/anatomy)
    auto cards = [&](uint32_t i) { return q[i].mat[3] == 106; }; auto ball = [&](uint32_t i) { return q[i].mat[3] == 109 || q[i].mat[3] == 110 || made(i); };
    for (size_t k = 0; k + 2 < t.size(); k += 3) if (!cards(t[k])) for (int e = 1; e < 3; ++e) up[root(id[t[k]])] = root(id[t[k + e]]);
    std::map<int, std::vector<uint32_t>> part; for (size_t i = 0; i < q.size(); ++i) if (!cards((uint32_t)i)) part[root(id[i])].push_back((uint32_t)i);
    int big = -1; size_t most = 0; for (auto& p : part) if (p.second.size() > most) { most = p.second.size(); big = p.first; }
    if (big < 0) { error = path + " has no head"; return false; }
    Vec3 eye; int n = 0; for (size_t i = 0; i < q.size(); ++i) if (ball((uint32_t)i)) { eye = eye + Vec3(std::fabs(q[i].pos.x), q[i].pos.y, q[i].pos.z); ++n; h.woman = q[i].mat[3] == 110 || q[i].mat[3] == 114; h.anatomical |= made((uint32_t)i); }
    if (!n) { error = path + " has no eyeballs"; return false; } h.m.eye = eye*(1.f/n);
    std::vector<int> to(q.size(), -1);
    for (uint32_t i : part[big]) { to[i] = (int)h.skin.p.size(); h.skin.p.push_back(q[i].pos); h.skin.n.push_back(q[i].nrm); h.vertex.push_back(i); }
    for (size_t k = 0; k + 2 < t.size(); k += 3) if (to[t[k]] >= 0) for (int e = 0; e < 3; ++e) h.skin.tri.push_back((uint32_t)to[t[k + e]]);
    for (auto& p : part) if (p.second.size() < 40 && std::fabs(q[p.second[0]].pos.y - h.m.eye.y) < .025f) {
        // A blade: its two widest points are the root. They come in pairs from root to tip.
        const auto& i = p.second; const size_t e = i.size(); LashRoot l; for (size_t k = 0; k + 14 <= e; k += 14) { l.p = (q[i[k]].pos + q[i[k + 1]].pos)*.5f; l.tip = (q[i[k + 12]].pos + q[i[k + 13]].pos)*.5f; l.upper = l.tip.y > l.p.y; h.lash.push_back(l); } }
    if (h.anatomical) lidEdges(q, t, [&](uint32_t i) { return ball(i); }, h);
    HumanRig rig; rig.build(); h.skin.head = rig.skel.bindWorldPos[rig.head]; h.skin.chest = rig.skel.bindWorldPos[rig.chest];
    h.all = h.skin; const uint32_t base = (uint32_t)h.all.p.size(); for (const SkinVertex& s : v[0]) { h.all.p.push_back(s.pos); h.all.n.push_back(s.nrm); } for (uint32_t k : ix[0]) h.all.tri.push_back(k + base);

    // ---- marks ----
    Marks& m = h.m; m.vertex = Vec3(0, -9, 0); for (const Vec3& p : h.skin.p) if (p.y > m.vertex.y) m.vertex = p; m.vertex.x = 0;
    float wide = 0; for (const Vec3& p : h.skin.p) if (p.y > m.eye.y - .045f && p.y < m.eye.y + .015f) wide = std::max(wide, p.x);
    Vec3 ear; n = 0; for (const Vec3& p : h.skin.p) if (p.x > wide - .006f && p.y > m.eye.y - .045f && p.y < m.eye.y + .015f) { ear = ear + p; ++n; } m.ear = ear*(1.f/std::max(1, n)); m.ear.y = m.eye.y - .018f; m.ear.z += .006f;
    m.side = 0; for (const Vec3& p : h.skin.p) if (std::fabs(p.y - m.eye.y - .030f) < .004f) m.side = std::max(m.side, p.x);
    m.chin = Vec3(0, 0, -9); for (const Vec3& p : h.skin.p) if (std::fabs(p.x) < .004f && p.y < m.eye.y - .092f && p.y > m.eye.y - .135f && p.z > m.chin.z) m.chin = p;
    m.mouth = Vec3(0, lerpf(m.eye.y, m.chin.y, .62f), m.chin.z);
    h.mm = h.woman ? .001030f : .001085f; h.across = h.woman ? .000900f : .000950f;
    for (const Vec3& p : h.skin.p) h.line.push_back(h.anatomical ? anatomicalLine(p, m.eye.y, h.woman) : pm::aboveHairLine(p, m.eye.y, h.woman));
    // Ears stand in the way of the curve: what is on them grows nothing.
    for (size_t i = 0; i < h.skin.p.size(); ++i) { const Vec3& p = h.skin.p[i]; if (std::fabs(p.x) > m.side + .001f && p.y < m.ear.y + .036f && p.y > m.ear.y - .05f && p.z > m.ear.z - .030f && p.z < m.ear.z + .022f) h.line[i] = -1; }
    return true;
}
} // namespace hair
