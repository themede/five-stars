// townsfolk_view.cpp - pictures of the townsfolk, to be looked at.
//   bash build_ny/people/go.sh townsfolk_view crowd 0          forty people, standing and walking
//   ... faces 0 | acts 12 | cast 0 | castback 0 | levels 5 | season -4      close heads; one of them in every act; the list; near, mid, far; a street
#include "../src/game/FolkGait.h"
#include "../src/game/Townsfolk.h"
#include "folk_fit.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace pm;

namespace {
// A small painter with a light that is the sun, a sky and a floor, and normals bent over each triangle.
struct Canvas {
    int W, H;
    std::vector<Vec3> px;
    std::vector<float> depth;
    Vec3 eye, f, r, u;
    float k;
    Canvas(int w, int h, const Vec3& eye_, const Vec3& at, float fov) : W(w), H(h), px((size_t)(w * h), Vec3(.42f, .47f, .52f)), depth((size_t)(w * h), 1e9f), eye(eye_) {
        f = normalize(at - eye); r = normalize(cross(Vec3(0, 1, 0), f)); u = cross(f, r);
        k = 0.5f * (float)h / std::tan(0.5f * fov * PI / 180.0f);
    }
    struct Corner { Vec3 p, n, c; float ao, rough; };
    void tri(const Corner* q) {
        float x[3], y[3], z[3];
        for (int i = 0; i < 3; ++i) { const Vec3 d = q[i].p - eye; z[i] = dot(d, f); if (z[i] < 0.05f) return; x[i] = 0.5f * (float)W + dot(d, r) * k / z[i]; y[i] = 0.5f * (float)H - dot(d, u) * k / z[i]; }
        // From behind it is not there, as in the game.
        if (dot(cross(q[1].p - q[0].p, q[2].p - q[0].p), q[0].p - eye) >= 0.0f) return;
        const float area = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]);
        if (std::fabs(area) < 1e-7f) return;
        const int x0 = std::max(0, (int)std::min({ x[0], x[1], x[2] })), x1 = std::min(W - 1, (int)std::max({ x[0], x[1], x[2] }) + 1), y0 = std::max(0, (int)std::min({ y[0], y[1], y[2] })), y1 = std::min(H - 1, (int)std::max({ y[0], y[1], y[2] }) + 1);
        for (int j = y0; j <= y1; ++j) for (int i = x0; i <= x1; ++i) {
            const float X = (float)i + 0.5f, Y = (float)j + 0.5f;
            const float a = ((x[1] - X) * (y[2] - Y) - (x[2] - X) * (y[1] - Y)) / area, b = ((x[2] - X) * (y[0] - Y) - (x[0] - X) * (y[2] - Y)) / area, g = 1.0f - a - b;
            if (a < 0 || b < 0 || g < 0) continue;
            const float zz = 1.0f / (a / z[0] + b / z[1] + g / z[2]);
            float& d = depth[(size_t)(j * W + i)];
            if (zz >= d) continue;
            d = zz;
            const float wa = a * zz / z[0], wb = b * zz / z[1], wg = g * zz / z[2];
            const Vec3 n = normalizeSafe(q[0].n * wa + q[1].n * wb + q[2].n * wg, Vec3(0, 1, 0)), c = q[0].c * wa + q[1].c * wb + q[2].c * wg, p = q[0].p * wa + q[1].p * wb + q[2].p * wg;
            const float ao = q[0].ao * wa + q[1].ao * wb + q[2].ao * wg;
            const Vec3 sun = normalize(Vec3(-0.55f, 0.75f, -0.60f)), v = normalize(eye - p), h = normalize(sun + v);
            const float s = std::max(dot(n, sun), 0.0f), shine = (1.0f - q[0].rough) * std::pow(std::max(dot(n, h), 0.0f), 8.0f + 60.0f * (1.0f - q[0].rough)) * 0.35f;
            const Vec3 light = Vec3(2.1f, 1.95f, 1.7f) * s + lerp(Vec3(.42f, .37f, .32f), Vec3(.75f, .85f, 1.0f), 0.5f + 0.5f * n.y) * ao;
            px[(size_t)(j * W + i)] = c * light + Vec3(1, 1, 1) * (shine * (s > 0 ? 1.0f : 0.2f));
        }
    }
    void floor(float y) {
        for (int j = 0; j < H; ++j) for (int i = 0; i < W; ++i) {
            const Vec3 d = f + r * (((float)i + 0.5f - 0.5f * (float)W) / k) + u * ((0.5f * (float)H - (float)j - 0.5f) / k);
            if (d.y >= -1e-4f) continue;
            const float t = (y - eye.y) / d.y;
            float& z = depth[(size_t)(j * W + i)];
            if (t >= z) continue;
            z = t;
            const Vec3 p = eye + d * t;
            const bool joint = std::fabs(p.x - std::floor(p.x)) < 0.012f || std::fabs(p.z - std::floor(p.z)) < 0.012f;
            px[(size_t)(j * W + i)] = Vec3(.36f, .355f, .34f) * (joint ? 0.7f : 1.0f);
        }
    }
    bool save(const char* file) const {
        FILE* o = nullptr;
        if (fopen_s(&o, file, "wb") || !o) return false;
        const int row = (W * 3 + 3) & ~3;
        const uint32_t bytes = (uint32_t)(row * H), size = 54 + bytes, off = 54, info = 40;
        uint8_t h[54] = { 'B', 'M' };
        const uint16_t one = 1, bits = 24;
        std::memcpy(h + 2, &size, 4); std::memcpy(h + 10, &off, 4); std::memcpy(h + 14, &info, 4); std::memcpy(h + 18, &W, 4); std::memcpy(h + 22, &H, 4); std::memcpy(h + 26, &one, 2); std::memcpy(h + 28, &bits, 2); std::memcpy(h + 34, &bytes, 4);
        std::fwrite(h, 1, 54, o);
        std::vector<uint8_t> line((size_t)row);
        for (int y = H - 1; y >= 0; --y) {
            for (int x = 0; x < W; ++x) { const Vec3 c = px[(size_t)(y * W + x)]; const float v[3] = { c.z, c.y, c.x }; for (int i = 0; i < 3; ++i) line[(size_t)(x * 3 + i)] = (uint8_t)(255.0f * std::pow(clampf(v[i] / (1.0f + 0.25f * v[i]), 0.0f, 1.0f), 1.0f / 2.2f)); }
            std::fwrite(line.data(), 1, (size_t)row, o);
        }
        std::fclose(o);
        return true;
    }
};

void person(Canvas& c, const Townsfolk& town, int look, int level, const FolkPose& p, const Mat4& place) {
    const HumanRig& rig = folkRig();
    Mat4 b[kHumanSkinBoneCount];
    folkBones(p, rig, place, b);
    const tfolk::TfMesh& m = town.models()[(size_t)town.modelOf(look)].mesh[level];
    for (int k = 0; k < 2; ++k) {
        const Vec3 tint = k ? town.tintOf(look) : Vec3(1, 1, 1);
        std::vector<Canvas::Corner> v(m.part[k].v.size());
        for (size_t i = 0; i < v.size(); ++i) {
            const SkinVertex& s = m.part[k].v[i];
            Vec3 at, n;
            for (int j = 0; j < 4; ++j) if (s.weight[j]) { const Mat4& t = b[s.bone[j]]; const float w = (float)s.weight[j] / 255.0f; const Vec3 q = transformPoint(t, s.pos); at += q * w; n += (transformPoint(t, s.pos + s.nrm) - q) * w; }
            v[i] = { at, normalizeSafe(n, Vec3(0, 1, 0)), s.col * tint, (float)s.mat[2] / 255.0f, (float)s.mat[0] / 255.0f };
        }
        for (size_t i = 0; i + 2 < m.part[k].idx.size(); i += 3) { const Canvas::Corner q[3] = { v[m.part[k].idx[i]], v[m.part[k].idx[i + 1]], v[m.part[k].idx[i + 2]] }; c.tri(q); }
    }
}

struct Level_ : FolkFeet::Floor { float under(float, float, float) const override { return 0.0f; } };

// A step in the middle of a walk, facing +z at the origin.
void walking(const FolkWho& who, FolkCarry carry, float seconds, FolkPose& out, Vec3& off) {
    Level_ flat;
    FolkFeet feet;
    feet.place(Vec3(), 0, who.scale, who.seed);
    Vec3 pos;
    const int n = (int)((2.0f + seconds) * 60.0f);
    for (int i = 0; i < n; ++i) { const float v = 1.25f * who.scale * std::min(1.0f, (float)i / 40.0f); pos.z += v / 60.0f; feet.step(1.0f / 60.0f, pos, 0, Vec3(0, 0, v), flat); }
    FolkStride s;
    feet.stride(s);
    folkWalk(s, carry, 3.0f + seconds, who, out);
    off = Vec3(0, feet.at().y, 0);
}
Mat4 stand(float x, float z, float yaw) { return matFromQuatPos(Quat::rotY(yaw), Vec3(x, 0, z)); }
} // namespace

int main(int argc, char** argv) {
    const char* what = argc > 1 ? argv[1] : "crowd";
    const int from = argc > 2 ? std::atoi(argv[2]) : 0;
    Townsfolk town;
    town.build(folkRig());
    const int n = (int)town.models().size();
    std::printf("%d members, %d models\n", (int)town.members().size(), n);
    char file[128];
    std::snprintf(file, sizeof(file), "build_ny/people/%s_%d.bmp", what, from);
    if (!std::strcmp(what, "faces")) {
        // Six heads, as near as one ever gets.
        Canvas c(1800, 1000, Vec3(0, 1.62f, -5.2f), Vec3(0, 1.60f, 0), 7.6f);
        for (int i = 0; i < 6; ++i) {
            const int m = (from + i) % (int)town.members().size();
            const Townsfolk::Member& w = town.members()[(size_t)m];
            int d = 0; while (d < 3 && !w.has[d]) ++d;
            FolkWho who; who.seed = 5; who.scale = 1.0f;
            FolkPose p; folkPose(FolkAct::Stand, 0.0f, who, FolkFit(), p);
            const float x = -0.52f + 0.21f * (float)i, y = 0.0f;
            person(c, town, w.model[d] * Townsfolk::kTints, 0, p, matFromQuatPos(Quat::rotY(PI + (i % 2 ? 0.55f : -0.12f)), Vec3(x, y, 0)));
            std::printf("%s; ", w.name);
        }
        c.save(file);
    } else if (!std::strcmp(what, "acts")) {
        static const FolkAct acts[] = { FolkAct::Stand, FolkAct::Phone, FolkAct::Call, FolkAct::ArmsFolded, FolkAct::OnHips, FolkAct::Pockets, FolkAct::Strap, FolkAct::Bags, FolkAct::Sit, FolkAct::SitCrossed, FolkAct::SitPhone, FolkAct::SitEat, FolkAct::SitStool, FolkAct::SitSteps, FolkAct::Dance, FolkAct::Bow };
        Canvas c(1800, 1000, Vec3(0, 3.0f, -13.0f), Vec3(0, 1.75f, 0), 19.5f);
        for (int i = 0; i < 16; ++i) {
            FolkWho who; who.seed = 9u + (uint32_t)i; who.scale = town.stature(from * Townsfolk::kTints, 1);
            FolkPose p; folkPose(acts[i], 4.0f, who, folkFitFor(acts[i]), p);
            person(c, town, from * Townsfolk::kTints, 0, p, matFromQuatPos(Quat::rotY(PI + (i % 2 ? 0.7f : -0.5f)), Vec3(-3.4f + 0.97f * (float)(i % 8), i < 8 ? 0.0f : 2.0f, i < 8 ? 0.0f : 0.2f)));
        }
        c.save(file);
    } else if (!std::strcmp(what, "levels")) {
        Canvas c(1800, 1000, Vec3(0, 1.3f, -9.0f), Vec3(0, 1.0f, 0), 15.0f);
        for (int i = 0; i < 9; ++i) {
            const int m = (from + 7 * (i / 3)) % n;
            FolkWho who; who.seed = 4u + (uint32_t)(i / 3); who.scale = town.stature(m * Townsfolk::kTints, 1);
            FolkPose p; Vec3 off; walking(who, FolkCarry::Free, 0.3f, p, off);
            person(c, town, m * Townsfolk::kTints, i % 3, p, stand(-1.72f + 0.43f * (float)i, 0, PI - 0.5f));
            std::printf("%d ", town.models()[(size_t)m].mesh[i % 3].triangles());
        }
        c.floor(0.0f);
        c.save(file);
    } else {
        // Forty: in four rows, every other one walking.
        const bool back = !std::strcmp(what, "castback"), list = back || !std::strcmp(what, "cast"), season = !std::strcmp(what, "season");
        Canvas c(1900, 1050, Vec3(0, 6.2f, -17.0f), Vec3(0, 0.35f, 1.2f), 17.5f);
        for (int i = 0; i < 40; ++i) {
            TownsfolkMoment t;
            t.degrees = season ? (float)from : 16.0f; t.hour = 13.0f; t.rain = season && from == 12 ? 0.8f : 0.0f;
            t.place = (TownsfolkPlace)(i % 9);
            const uint32_t seed = (uint32_t)(1000 + from * 40 + i);
            const int look = list ? ((from * 40 + i) % n) * Townsfolk::kTints : town.lookFor(seed * 7919u, t);
            FolkWho who; who.seed = seed; who.scale = town.stature(look, seed);
            FolkPose p;
            Vec3 off;
            if (i % 2) walking(who, FolkCarry::Free, 0.13f * (float)(i % 8), p, off);
            else folkPose(i % 4 ? FolkAct::Stand : i % 8 ? FolkAct::Phone : FolkAct::Pockets, 4.0f, who, FolkFit(), p);
            const int row = i / 10;
            person(c, town, look, 0, p, stand(-4.05f + 0.90f * (float)(i % 10) + (row % 2 ? 0.25f : 0.0f), -2.2f + 2.6f * (float)row, (back ? 0.0f : PI) + 0.6f * std::sin((float)i * 2.1f)));
        }
        c.floor(0.0f);
        c.save(file);
    }
    std::printf("-> %s\n", file);
    return 0;
}
