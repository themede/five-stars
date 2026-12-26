// NyGreenPlan.h - a piece of planted ground as its builder laid it out: what is
// paved and how high, where the hedges run, what grows. NyGreen makes it live.
// Pure data, so whoever builds a park needs to know nothing about the renderer.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "NewYork.h"

namespace pm {

struct NyGreenPlan {
    enum Kind { Rect, Disc, Walk, Shape };
    struct Paved {
        Kind  kind;
        float y;                       // the height it is drawn at
        float r;                       // radius of a disc, half the width of a walk
        bool  edged;                   // a row of setts along it
        std::vector<Vec3> p;           // two corners, a centre, a centre line, an outline
    };
    struct Hedge { Vec3 a, b; float half, high; };

    NyRect lawn = { 0, 0, 0, 0 };
    std::vector<Paved>  paved;
    std::vector<Hedge>  hedges;
    std::vector<NyTree> trees;

    void rect(float x0, float z0, float x1, float z1, float y, bool edged = true) { paved.push_back({ Rect, y, 0, edged, { Vec3(x0, 0, z0), Vec3(x1, 0, z1) } }); }
    void disc(const Vec3& c, float r, float y, bool edged = true) { paved.push_back({ Disc, y, r, edged, { c } }); }
    void walk(const std::vector<Vec3>& line, float half, float y) { paved.push_back({ Walk, y, half, true, line }); }
    void shape(const std::vector<Vec3>& outline, float y) { paved.push_back({ Shape, y, 0, false, outline }); }
    // Metres to the edge of one paved piece, negative inside.
    static float toEdge(const Paved& q, const Vec3& p) {
        auto line = [&](const Vec3& a, const Vec3& b) {
            const Vec3 u = b - a, o = p - a;
            return lengthXZ(o - u * clampf(dot(o, u) / std::max(dot(u, u), 1e-6f), 0.0f, 1.0f));
        };
        switch (q.kind) {
        case Rect: {
            const float dx = std::max(q.p[0].x - p.x, p.x - q.p[1].x), dz = std::max(q.p[0].z - p.z, p.z - q.p[1].z);
            return dx > 0 && dz > 0 ? std::sqrt(dx * dx + dz * dz) : std::max(dx, dz);
        }
        case Disc: return lengthXZ(p - q.p[0]) - q.r;
        case Walk: {
            float d = 1e9f;
            for (size_t i = 0; i + 1 < q.p.size(); ++i) d = std::min(d, line(q.p[i], q.p[i + 1]));
            return d - q.r;
        }
        default: {
            float d = 1e9f;
            bool in = false;
            for (size_t i = 0, k = q.p.size() - 1; i < q.p.size(); k = i++) {
                d = std::min(d, line(q.p[k], q.p[i]));
                if ((q.p[i].z > p.z) != (q.p[k].z > p.z) && p.x < (q.p[k].x - q.p[i].x) * (p.z - q.p[i].z) / (q.p[k].z - q.p[i].z) + q.p[i].x) in = !in;
            }
            return in ? -d : d;
        }
        }
    }
    // Lengths laid end to end become one hedge.
    void hedge(const Vec3& a, const Vec3& b, float half, float high) {
        if (!hedges.empty() && lengthXZ(hedges.back().b - a) < 0.02f && lengthXZ(cross(normalizeSafe(hedges.back().b - hedges.back().a, Vec3(1, 0, 0)), normalizeSafe(b - a, Vec3(1, 0, 0)))) < 0.01f) hedges.back().b = b;
        else hedges.push_back({ a, b, half, high });
    }
};

} // namespace pm
