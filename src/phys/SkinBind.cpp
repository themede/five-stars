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
    // Beams that hold shape. A stop (Limit) is slack until it bottoms out, a
    // support only pushes, and what is across a hinge or a latch turns by
    // itself: none of them says how a node's surroundings turned.
    auto holds = [](const Beam& e) {
        return e.kind != BeamKind::Limit && e.kind != BeamKind::Support && e.kind != BeamKind::Hinge && e.kind != BeamKind::Latch;
    };
    std::vector<std::vector<int>> same((size_t)n), any((size_t)n);
    for (size_t k = 0; k < b.beams.size() && k < rig.torn.size(); ++k) {
        const Beam& e = b.beams[k];
        if (!holds(e) || rig.torn[k]) continue;
        any[e.a].push_back(e.b);
        any[e.b].push_back(e.a);
        if (b.ngroup[e.a] == b.ngroup[e.b]) {
            same[e.a].push_back(e.b);
            same[e.b].push_back(e.a);
        }
    }
    // Two neighbours that are not on one line with it tell a node's turn; a
    // bumper's three nodes in a row do not.
    auto tell = [&](int i, const std::vector<int>& s) {
        for (size_t a = 0; a < s.size(); ++a)
            for (size_t c = a + 1; c < s.size(); ++c) {
                const Vec3 u = rest[(size_t)s[a]] - rest[(size_t)i], v = rest[(size_t)s[c]] - rest[(size_t)i];
                if (lengthSq(cross(u, v)) > 0.25f * lengthSq(u) * lengthSq(v) + 1.0e-12f) return true;   // 30 degrees apart
            }
        return false;
    };
    std::vector<uint8_t> own((size_t)n), lost((size_t)n);   // told by its own part; by nothing
    for (int i = 0; i < n; ++i) {
        own[(size_t)i] = tell(i, same[(size_t)i]);
        lost[(size_t)i] = !own[(size_t)i] && !tell(i, any[(size_t)i]);
    }
    // Each lost piece, gathered under its first node, or under a node beside
    // it that does know.
    rig.as.assign((size_t)n, -1);
    std::vector<std::vector<int>> piece((size_t)n);
    for (int i = 0; i < n; ++i) {
        if (rig.as[(size_t)i] >= 0) continue;
        std::vector<int>& p = piece[(size_t)i];
        p.push_back(i);
        rig.as[(size_t)i] = i;
        if (!lost[(size_t)i]) continue;
        int knows = -1;
        for (size_t k = 0; k < p.size(); ++k)
            for (int j : same[(size_t)p[k]]) {
                if (!lost[(size_t)j]) knows = j;
                else if (rig.as[(size_t)j] < 0) { rig.as[(size_t)j] = i; p.push_back(j); }
            }
        if (knows < 0) continue;
        for (int k : p) rig.as[(size_t)k] = knows;
        p.clear();
    }
    // A point of a panel turns as what carries it: its own dent tilts nothing.
    for (const SoftFold& f : b.folds)
        if (f.press > 0.0f) { rig.as[f.p] = rig.as[f.a]; piece[f.p].clear(); }
    rig.row.assign((size_t)n, Vec3());
    rig.start.assign((size_t)n + 1, 0);
    rig.from.clear();
    rig.to.clear();
    for (int i = 0; i < n; ++i) {
        rig.start[(size_t)i] = (int)rig.to.size();
        for (int a : piece[(size_t)i])
            for (int j : own[(size_t)a] ? same[(size_t)a] : any[(size_t)a]) {
                rig.from.push_back(a);
                rig.to.push_back(j);
                const Vec3 r = rest[(size_t)j] - rest[(size_t)a];
                if (lost[(size_t)i] && lengthSq(r) > lengthSq(rig.row[(size_t)i])) rig.row[(size_t)i] = r;
            }
        rig.row[(size_t)i] = normalizeSafe(rig.row[(size_t)i], Vec3());
    }
    rig.start[(size_t)n] = (int)rig.to.size();
}

void buildSkinRig(const SoftBody& b, const std::vector<Vec3>& rest, SkinRig& rig) {
    rig.rest = rest;
    rig.q.assign((size_t)b.nodeCount(), Quat::identity());
    rig.at.assign((size_t)b.nodeCount(), SkinFrame());
    rig.bent.assign((size_t)b.nodeCount(), 0.0f);
    rig.torn.assign(b.beams.size(), 0);
    dropTorn(b, rig);
}

void dropTorn(const SoftBody& b, SkinRig& rig, const std::vector<int>* home) {
    for (size_t k = 0; k < b.beams.size() && k < rig.torn.size(); ++k) {
        const Beam& e = b.beams[k];
        if (home && (*home)[e.a] != (*home)[e.b]) rig.torn[k] = 1;
        else if (!b.gone(e.a) || !b.gone(e.b) || !home) rig.torn[k] |= e.broken;
    }
    findNeighbours(b, rig);
}

void updateSkinRig(SkinRig& rig, const std::vector<Vec3>& x) {
    const int n = (int)rig.rest.size();
    for (int i = 0; i < n; ++i) {
        if (rig.as[(size_t)i] != i) continue;
        // A = sum (x_j - x_i)(X_j - X_i)^T / |X_j - X_i|^2, as its three
        // columns: each neighbour counts the same, near or far.
        Vec3 a0, a1, a2;
        float off = 0.0f;
        for (int k = rig.start[(size_t)i]; k < rig.start[(size_t)i + 1]; ++k) {
            const int j = rig.to[(size_t)k], h = rig.from[(size_t)k];
            const Vec3 p = x[(size_t)j] - x[(size_t)h], r = rig.rest[(size_t)j] - rig.rest[(size_t)h];
            const float inv = 1.0f / std::max(lengthSq(r), 1.0e-6f);
            off += sq(length(p) * std::sqrt(inv) - 1.0f);
            a0 += p * (r.x * inv);
            a1 += p * (r.y * inv);
            a2 += p * (r.z * inv);
        }
        rig.bent[(size_t)i] = std::sqrt(off / (float)std::max(rig.start[(size_t)i + 1] - rig.start[(size_t)i], 1));
        Quat q = rig.q[(size_t)i];
        // Most nodes are there in three or four; one whose neighbours are
        // nearly in a row takes long to find its roll.
        for (int it = 0; it < 48; ++it) {
            const Vec3 e0 = rotate(q, Vec3(1, 0, 0)), e1 = rotate(q, Vec3(0, 1, 0)), e2 = rotate(q, Vec3(0, 0, 1));
            Vec3 om = (cross(e0, a0) + cross(e1, a1) + cross(e2, a2)) *
                      (1.0f / (std::fabs(dot(e0, a0) + dot(e1, a1) + dot(e2, a2)) + 1.0e-9f));
            const Vec3 row = rotate(q, rig.row[(size_t)i]);
            om -= row * dot(om, row);
            const float wl = length(om);
            if (wl < 1.0e-6f) break;
            q = normalize(Quat::axisAngle(om * (1.0f / wl), wl) * q);
        }
        rig.q[(size_t)i] = q;
    }
    // A bonnet folds in two with hardly a beam of it any shorter: what is turned
    // against its neighbours is bent as well, 60 degrees as good as a quarter shorter.
    for (int i = 0; i < n; ++i) {
        if (rig.as[(size_t)i] != i) continue;
        const Quat& a = rig.q[(size_t)i];
        float most = 0.0f;
        for (int k = rig.start[(size_t)i]; k < rig.start[(size_t)i + 1]; ++k) {
            const Quat& b = rig.q[(size_t)rig.as[(size_t)rig.to[(size_t)k]]];
            most = std::max(most, 1.0f - sq(a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w));
        }
        rig.bent[(size_t)i] = std::max(rig.bent[(size_t)i], 0.5f * std::sqrt(std::max(most, 0.0f)));
    }
    for (int i = 0; i < n; ++i) {
        rig.q[(size_t)i] = rig.q[(size_t)rig.as[(size_t)i]];
        rig.bent[(size_t)i] = rig.bent[(size_t)rig.as[(size_t)i]];
        const Quat& q = rig.q[(size_t)i];
        const Vec3& r = rig.rest[(size_t)i];
        SkinFrame& f = rig.at[(size_t)i];
        f.buckle = skinBuckle(rig.bent[(size_t)i]);
        f.x = rotate(q, Vec3(1, 0, 0));
        f.y = rotate(q, Vec3(0, 1, 0));
        f.z = rotate(q, Vec3(0, 0, 1));
        f.o = x[(size_t)i] - (f.x * r.x + f.y * r.y + f.z * r.z);
    }
}

Vec3 skinCrease(const Vec3& p) {
    // Two folds across one another, neither along the car nor square to it. A
    // triangle wave: straight between its creases.
    auto fold = [&](const Vec3& k, float at) {
        const float t = dot(p, k) + at;
        return 4.0f * std::fabs(t - std::floor(t + 0.5f)) - 1.0f;
    };
    const float a = fold(Vec3(1.5f, 1.0f, 2.3f), 0.13f), b = fold(Vec3(-2.4f, 3.4f, 1.8f), 0.57f), c = fold(Vec3(3.2f, -1.8f, -4.2f), 0.31f);
    return Vec3(0.55f * a + 0.45f * c, 0.6f * b + 0.4f * a, 0.55f * c - 0.45f * b);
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

} // namespace pm
