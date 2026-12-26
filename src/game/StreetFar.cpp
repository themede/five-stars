// People from further off: points that lie in one small box become one. No edge is
// weighed and nothing is remembered; at the distance it is drawn from a box is two
// pixels wide.
#include "StreetPeople.h"
#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace pm {
namespace street {

Coarse coarser(const Coarse& fine, float cell, float headCell) {
    struct Sum { Vec3 p{ 0, 0, 0 }, n{ 0, 0, 0 }, c{ 0, 0, 0 }; float k = 0, ao = 0; uint32_t rep = 0; float best = 1e9f; };
    std::unordered_map<uint64_t, uint32_t> box; std::vector<Sum> sum; std::vector<uint32_t> to(fine.v.size());
    box.reserve(fine.v.size() / 4);
    for (size_t a = 0; a < fine.v.size(); ++a) {
        const SkinVertex& v = fine.v[a]; const float h = v.pos.y > 1.56f ? headCell : cell; int top = 0; for (int k = 1; k < 4; ++k) if (v.weight[k] > v.weight[top]) top = k;
        // Left from right and front from back, or a sleeve closes with the ribs; a hand keeps to itself.
        const int b = v.bone[top], limb = b >= 9 && b <= 12 ? 1 : b >= 14 && b <= 17 ? 2 : b >= 26 ? (v.pos.x < 0 ? 1 : 2) : b >= 18 && b <= 21 && v.pos.y < .80f ? 3 : b >= 22 && b <= 25 && v.pos.y < .80f ? 4 : 0;
        const int face = std::fabs(v.nrm.x) > std::fabs(v.nrm.z) ? (v.nrm.x > 0 ? 0 : 1) : (v.nrm.z > 0 ? 2 : 3);
        const uint64_t id = (uint64_t)(int)std::floor(v.pos.x / h + 512) << 40 | (uint64_t)(int)std::floor(v.pos.y / h + 8) << 20 | (uint64_t)(int)std::floor(v.pos.z / h + 512) << 6 | (uint64_t)limb << 3 | (uint64_t)(limb ? face : 0);
        const auto t = box.emplace(id, (uint32_t)sum.size()); if (t.second) sum.emplace_back();
        Sum& s = sum[t.first->second]; s.p = s.p + v.pos; s.n = s.n + v.nrm; s.c = s.c + v.col; s.ao += v.mat[2]; s.k += 1; to[a] = t.first->second;
    }
    for (Sum& s : sum) { s.p = s.p * (1 / s.k); s.c = s.c * (1 / s.k); }
    for (size_t a = 0; a < fine.v.size(); ++a) { Sum& s = sum[to[a]]; const float d = lengthSq(fine.v[a].pos - s.p); if (d < s.best) { s.best = d; s.rep = (uint32_t)a; } }
    Coarse out; out.v.resize(sum.size());
    for (size_t k = 0; k < sum.size(); ++k) {
        const Sum& s = sum[k]; SkinVertex v = fine.v[s.rep]; v.pos = lerp(v.pos, s.p, .55f); v.nrm = normalizeSafe(s.n, v.nrm); v.col = s.c; v.mat[2] = (uint8_t)std::min(255.f, s.ao / s.k); out.v[k] = v;
    }
    std::unordered_map<uint64_t, uint8_t> had; had.reserve(sum.size() * 2);
    for (size_t t = 0; t + 2 < fine.i.size(); t += 3) {
        uint32_t a = to[fine.i[t]], b = to[fine.i[t + 1]], c = to[fine.i[t + 2]]; if (a == b || b == c || a == c) continue;
        while (a > b || a > c) { const uint32_t x = a; a = b; b = c; c = x; }
        if (!had.emplace((uint64_t)a << 42 | (uint64_t)b << 21 | c, (uint8_t)1).second) continue;
        out.i.push_back(a); out.i.push_back(b); out.i.push_back(c);
    }
    return out;
}

} // namespace street
} // namespace pm
