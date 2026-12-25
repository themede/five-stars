// NyShoreMove.h - how one mover serves thirty pieces. A piece adds its models and one
// function that says where they are; it is asked only while the eye is near enough.
#pragma once
#include "NyShoreKit.h"

namespace pm {
namespace nyshore {
struct Now {
    double t;
    float hour;
    Vec3 eye;
    const ShoreScene& scene;
    std::vector<NyModel>& models;
    void put(int model, const Mat4& at) const {
        if (model >= 0) models[(size_t)model].at.push_back(at);
    }
    bool night() const { return hour > 18.2f || hour < 6.4f; }
    float beat(double cycle) const { return (float)(t - std::floor(t / cycle) * cycle); }    // seconds into it
    // A sine of so many seconds that never loses its place, however late it is.
    float wave(double cycle, float from = 0) const { return std::sin((float)((t / cycle - std::floor(t / cycle)) * (double)TWO_PI) + from); }
};
struct Moves {
    std::vector<NyModel>& models;
    struct Piece {
        Vec3 at;
        float range;
        std::function<void(const Now&)> pose;
    };
    std::vector<Piece> pieces;
    int add(NyPart&& p, float range) {
        p.range = range;
        if (!p.glow.idx.empty()) p.lit = true;
        models.push_back({ std::move(p), {} });
        return (int)models.size() - 1;
    }
    void piece(const Vec3& at, float range, std::function<void(const Now&)> f) { pieces.push_back({ at, range, std::move(f) }); }
};
// Turned about the upright axis, then set down; about the axis it looks along (a wheel seen from the front); about x.
Mat4 turned(const Vec3& at, float yaw);
Mat4 rolled(const Vec3& at, float yaw, float roll);
Mat4 nodded(const Vec3& at, float yaw, float pitch);
Mat4 sized(Mat4 m, float x, float y, float z);    // stretched in its own space first
// A sheet seen from both sides, for what a mover makes.
inline void cloth(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col) {
    const Vec3 n = normalizeSafe(cross(b - a, c - a) + cross(c - a, d - a), kUp);
    facing(m, n, a, b, c, d, col);
    facing(m, -n, a, b, c, d, col * .8f);
}
// Riders for a ride's drawn seats: rows of dolls in the seat's own space (hips at the origin).
NyPart dolls(const std::vector<Vec3>& hips, uint32_t seed, float armsUp, bool faceBack = false);
}    // namespace nyshore
}    // namespace pm
