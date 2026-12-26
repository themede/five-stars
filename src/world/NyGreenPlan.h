// NyGreenPlan.h - a piece of planted ground as its builder laid it out: what is
// paved and how high, where the hedges run, what grows. NyGreen makes it live.
// Pure data, so whoever builds a park needs to know nothing about the renderer.
#pragma once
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
    // Lengths laid end to end become one hedge.
    void hedge(const Vec3& a, const Vec3& b, float half, float high) {
        if (!hedges.empty() && lengthXZ(hedges.back().b - a) < 0.02f && lengthXZ(cross(normalizeSafe(hedges.back().b - hedges.back().a, Vec3(1, 0, 0)), normalizeSafe(b - a, Vec3(1, 0, 0)))) < 0.01f) hedges.back().b = b;
        else hedges.push_back({ a, b, half, high });
    }
};

} // namespace pm
