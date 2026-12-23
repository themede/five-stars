// =============================================================================
//  SkinBind.cpp - see SkinBind.h.
// =============================================================================
#include "SkinBind.h"
#include <algorithm>
#include <cmath>

namespace pm {

static void findNeighbours(const SoftBody& b, SkinRig& rig) {
    const int n = b.nodeCount();
    const std::vector<Vec3>& rest = rig.rest;
    // Beams that hold shape. A stop (Limit) is slack until it bottoms out and
    // a support only pushes: neither says how a node's surroundings turned.
    auto holds = [](const Beam& e) { return e.kind != BeamKind::Limit && e.kind != BeamKind::Support; };
    std::vector<std::vector<int>> same((size_t)n), any((size_t)n);
    for (const Beam& e : b.beams) {
        if (!holds(e) || e.broken) continue;
        any[e.a].push_back(e.b);
        any[e.b].push_back(e.a);
        if (b.ngroup[e.a] == b.ngroup[e.b]) {
            same[e.a].push_back(e.b);
            same[e.b].push_back(e.a);
        }
    }
    rig.start.assign((size_t)n + 1, 0);
    rig.nbr.clear();
    for (int i = 0; i < n; ++i) {
        // Three neighbours of its own part that are not all on one line
        // tell its turn; a bumper's three nodes in a row do not.
        const std::vector<int>& s = same[(size_t)i];
        bool enough = false;
        for (size_t a = 0; a < s.size() && !enough; ++a)
            for (size_t c = a + 1; c < s.size() && !enough; ++c) {
                const Vec3 u = rest[(size_t)s[a]] - rest[(size_t)i], v = rest[(size_t)s[c]] - rest[(size_t)i];
                enough = lengthSq(cross(u, v)) > 0.05f * lengthSq(u) * lengthSq(v) + 1.0e-12f;   // 13 degrees apart
            }
        const std::vector<int>& use = enough ? s : any[(size_t)i];
        rig.start[(size_t)i] = (int)rig.nbr.size();
        rig.nbr.insert(rig.nbr.end(), use.begin(), use.end());
    }
    rig.start[(size_t)n] = (int)rig.nbr.size();
}

void buildSkinRig(const SoftBody& b, const std::vector<Vec3>& rest, SkinRig& rig) {
    rig.rest = rest;
    rig.q.assign((size_t)b.nodeCount(), Quat::identity());
    findNeighbours(b, rig);
}

void dropTorn(const SoftBody& b, SkinRig& rig) { findNeighbours(b, rig); }

void updateSkinRig(SkinRig& rig, const std::vector<Vec3>& x) {
    const int n = (int)rig.rest.size();
    for (int i = 0; i < n; ++i) {
        // A = sum (x_j - x_i)(X_j - X_i)^T / |X_j - X_i|^2, as its three
        // columns: each neighbour counts the same, near or far.
        Vec3 a0, a1, a2;
        const Vec3 xi = x[(size_t)i], ri = rig.rest[(size_t)i];
        for (int k = rig.start[(size_t)i]; k < rig.start[(size_t)i + 1]; ++k) {
            const int j = rig.nbr[(size_t)k];
            const Vec3 p = x[(size_t)j] - xi, r = rig.rest[(size_t)j] - ri;
            const float inv = 1.0f / std::max(lengthSq(r), 1.0e-6f);
            a0 += p * (r.x * inv);
            a1 += p * (r.y * inv);
            a2 += p * (r.z * inv);
        }
        Quat q = rig.q[(size_t)i];
        for (int it = 0; it < 16; ++it) {
            const Vec3 e0 = rotate(q, Vec3(1, 0, 0)), e1 = rotate(q, Vec3(0, 1, 0)), e2 = rotate(q, Vec3(0, 0, 1));
            const Vec3 om = (cross(e0, a0) + cross(e1, a1) + cross(e2, a2)) *
                            (1.0f / (std::fabs(dot(e0, a0) + dot(e1, a1) + dot(e2, a2)) + 1.0e-9f));
            const float wl = length(om);
            if (wl < 1.0e-6f) break;
            q = normalize(Quat::axisAngle(om * (1.0f / wl), wl) * q);
        }
        rig.q[(size_t)i] = q;
    }
}

std::vector<int> skinNodes(const SoftBody& b, const std::vector<int>& groups) {
    std::vector<int> out;
    for (int i = 0; i < b.nodeCount(); ++i)
        for (int g : groups)
            if (g >= 0 && b.ngroup[(size_t)i] == g) { out.push_back(i); break; }
    return out;
}

SkinBind bindVertex(const SkinRig& rig, const std::vector<int>& nodes, const Vec3& p) {
    SkinBind s;
    // The five nearest.
    int id[5] = { -1, -1, -1, -1, -1 };
    float d2[5] = { 1e30f, 1e30f, 1e30f, 1e30f, 1e30f };
    for (int i : nodes) {
        const float d = lengthSq(rig.rest[(size_t)i] - p);
        if (d >= d2[4]) continue;
        int k = 4;
        while (k > 0 && d2[k - 1] > d) { d2[k] = d2[k - 1]; id[k] = id[k - 1]; --k; }
        d2[k] = d;
        id[k] = i;
    }
    if (id[0] < 0) return s;
    s.reach = std::sqrt(d2[0]);
    const float soft = 0.03f * 0.03f;
    const float cut = id[4] >= 0 ? 1.0f / (d2[4] + soft) : 0.0f;
    float sum = 0.0f;
    for (int k = 0; k < 4; ++k) {
        if (id[k] < 0) break;
        s.n[k] = (uint16_t)id[k];
        s.w[k] = std::max(1.0f / (d2[k] + soft) - cut, 0.0f);
        sum += s.w[k];
    }
    if (sum <= 0.0f) { s.w[0] = 1.0f; sum = 1.0f; }   // four nodes as near as the fifth
    for (float& w : s.w) w /= sum;
    return s;
}

void skinVertex(const SkinRig& rig, const std::vector<Vec3>& x, const SkinBind& s, const Vec3& p0,
                const Vec3& n0, const Vec3& t0, Vec3& pos, Vec3& nrm, Vec3& tan) {
    Vec3 p, n, t;
    for (int k = 0; k < 4; ++k) {
        const float w = s.w[k];
        if (w <= 0.0f) continue;
        const int i = s.n[k];
        const Quat& q = rig.q[(size_t)i];
        p += (x[(size_t)i] + rotate(q, p0 - rig.rest[(size_t)i])) * w;
        n += rotate(q, n0) * w;
        t += rotate(q, t0) * w;
    }
    pos = p;
    nrm = normalizeSafe(n, n0);
    tan = normalizeSafe(t - nrm * dot(t, nrm), t0);
}

} // namespace pm
