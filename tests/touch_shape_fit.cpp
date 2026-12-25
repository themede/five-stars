// =============================================================================
//  touch_shape_fit.cpp - the sixteen capsules measured on the body meshes the
//  game draws, and how far the ones in BodyShape.cpp are from the skin.
//
//    touch_shape_fit.exe          how far, for the four meshes and for people
//                                 of other ages and builds; fails past the limits
//    touch_shape_fit.exe fit      looks for better ones and prints the table
//                                 kFit of BodyShape.cpp (half a minute)
//
//  "Off" is measured at the skin: the distance from a point of the mesh to the
//  union of the capsules. + = the skin sticks out of them (two people would
//  sink into each other), - = they stick out of the skin (air is left).
//
//  Build: node tools\phys\ctest.js touch_shape_fit --wx --dir build_touch_shape
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include /DUNICODE /D_UNICODE
//        tests\touch_shape_fit.cpp src\touch\BodyShape.cpp src\body\BodyTypes.cpp
//        src\anim\Skeleton.cpp src\anim\BodyPlan.cpp src\anim\BodyFit.cpp
//        src\game\Physique.cpp src\render\MeshBuilder.cpp
//        /Fobuild\tobj\ /Fe:build\touch_shape_fit.exe
// =============================================================================
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include "body_fit_row.h"
#include "../src/touch/BodyShape.h"

using namespace pm;

struct Skin { std::vector<Vec3> p; std::vector<float> w; std::vector<int> part; };

static int partOfBone(int b) {
    switch (b) {
    case 0: case 1: return 0;  case 2: case 3: return 1;  case 4: return 2;
    case 5: case 6: case 7: return 3;
    case 8: case 13: return 2;
    case 9: return 4; case 10: return 6; case 11: case 12: return 8;
    case 14: return 5; case 15: return 7; case 16: case 17: return 9;
    case 18: return 10; case 19: return 12; case 20: case 21: return 14;
    case 22: return 11; case 23: return 13; default: return 15;
    }
}

// The arms well out of the way, the feet a little apart: a hand inside the
// trousers would be measured as trousers. `bent` = elbows and knees too, so
// that a shin cannot do the work of a thigh.
static Pose spread(const HumanRig& r, bool bent = false) {
    Pose p; p.init(r.skel);
    for (int i = 0; i < 2; ++i) {
        const float s = i ? 1.0f : -1.0f;
        p.localRot[(size_t)r.upperarm[i]] = Quat::rotZ(s * (bent ? 35.0f : 25.0f) * DEG2RAD);
        p.localRot[(size_t)r.thigh[i]] = Quat::rotZ(s * 6.0f * DEG2RAD);
        if (!bent) continue;
        p.localRot[(size_t)r.lowerarm[i]] = Quat::rotX(-70.0f * DEG2RAD);
        p.localRot[(size_t)r.thigh[i]] = Quat::rotZ(s * 8.0f * DEG2RAD) * Quat::rotX(-40.0f * DEG2RAD);
        p.localRot[(size_t)r.calf[i]] = Quat::rotX(60.0f * DEG2RAD);
    }
    p.computeWorld(r.skel);
    return p;
}

static Skin skinOf(const FitMesh& m, const HumanRig& ref, const HumanRig& who, const Pose& pose, int every) {
    Skin s;
    BodyFit fit; fit.build(ref, who, m.marks);
    std::vector<Mat4> b; fit.palette(pose, b);
    for (const SkinMeshData* d : { &m.body, &m.head }) {
        std::vector<float> area(d->verts.size(), 0.0f);
        for (size_t t = 0; t + 2 < d->idx.size(); t += 3) {
            const Vec3 &x = d->verts[d->idx[t]].pos, &y = d->verts[d->idx[t + 1]].pos, &z = d->verts[d->idx[t + 2]].pos;
            const float a = length(cross(y - x, z - x)) / 6.0f;
            for (int k = 0; k < 3; ++k) area[d->idx[t + k]] += a;
        }
        for (size_t i = 0; i < d->verts.size(); i += (size_t)every) {
            const SkinVertex& v = d->verts[i];
            if (area[i] <= 0.0f) continue;
            Vec3 p; float w = 0; int top = 0;
            for (int k = 0; k < 4; ++k) {
                if (!v.weight[k]) continue;
                p += transformPoint(b[v.bone[k]], v.pos) * (float)v.weight[k];
                w += (float)v.weight[k];
                if (v.weight[k] > v.weight[top]) top = k;
            }
            s.p.push_back(p * (1.0f / w)); s.w.push_back(area[i]); s.part.push_back(partOfBone(v.bone[top]));
        }
    }
    return s;
}

static float dist(const TouchCap& c, const Vec3& p) {
    const Vec3 d = c.b - c.a;
    const float t = clampf(dot(p - c.a, d) / std::max(dot(d, d), 1e-9f), 0.0f, 1.0f);
    return length(p - c.a - d * t) - c.r;
}
static float off(const BodyShape& b, const Vec3& p) {
    float d = 1e9f;
    for (const TouchCap& c : b.cap) d = std::min(d, dist(c, p));
    return d;
}

struct Err { float rms = 0, mean = 0, out = 0, in = 0; };     // out, in: 95 of 100 are inside these
static Err errorOf(const BodyShape& b, const Skin& s, int part) {
    std::vector<std::pair<float, float>> d; double sw = 0, s1 = 0, s2 = 0;
    for (size_t i = 0; i < s.p.size(); ++i) {
        if (part >= 0 && s.part[i] != part) continue;
        const float e = off(b, s.p[i]);
        d.push_back({ e, s.w[i] }); sw += s.w[i]; s1 += e * s.w[i]; s2 += e * e * s.w[i];
    }
    Err r; if (d.empty()) return r;
    std::sort(d.begin(), d.end());
    double c = 0; bool lo = false;
    for (const auto& q : d) { c += q.second; if (!lo && c > 0.05 * sw) { r.in = q.first; lo = true; } if (c < 0.95 * sw) r.out = q.first; }
    r.mean = (float)(s1 / sw); r.rms = (float)std::sqrt(s2 / sw);
    return r;
}

// --- the search ------------------------------------------------------------
// Offsets of the two ends from the part's two bones, in the part's bone frame,
// and the radius. The trunk is a capsule across the body, the same on both sides.
struct Row { Vec3 a, b; float r; };
static void capsOf(const HumanRig& g, const Pose& p, const Row* row, BodyShape& s) {
    for (int i = 0; i < kPartCount; ++i) {
        const Part q = (Part)i;
        const bool right = i >= 4 && (i & 1);
        const Row& w = row[i >= 4 ? 4 + (i - 4) / 2 : i];
        const Vec3 m(right ? -1.0f : 1.0f, 1, 1);
        const Quat rot = p.worldRot[(size_t)partBone(g, q)];
        const bool trunk = i < 3;
        s.cap[i].a = p.worldPos[(size_t)partBone(g, q)] + rotate(rot, w.a * m);
        s.cap[i].b = p.worldPos[(size_t)(trunk ? partBone(g, q) : partEndBone(g, q))] + rotate(rot, w.b * m);
        s.cap[i].r = w.r;
    }
}
struct Knob { float* v; float* mirror; float sign, lo, hi; };
struct Look { Pose pose; std::vector<Skin> skins; };

static void search(const std::vector<Look>& looks, const HumanRig& g, Row* row) {
    std::vector<Knob> k;
    for (int i = 0; i < 10; ++i) {
        if (i < 3) {                                          // across: x mirrored, y and z shared
            const float lo[3] = { -0.03f, 0.02f, -0.06f }, hi[3] = { 0.05f, 0.12f, 0.06f };
            k.push_back({ &row[i].b.x, &row[i].a.x, -1.0f, 0.0f, 0.2f });
            k.push_back({ &row[i].b.y, &row[i].a.y, 1.0f, lo[i], hi[i] });
            k.push_back({ &row[i].b.z, &row[i].a.z, 1.0f, -0.05f, 0.05f });
        } else {
            for (Vec3* e : { &row[i].a, &row[i].b }) {        // an end stays by its joint
                const float w = i == 3 || i == 6 || i == 9 ? 0.09f : 0.04f;
                if (i > 3) k.push_back({ &e->x, nullptr, 0, -0.04f, 0.04f });
                k.push_back({ &e->y, nullptr, 0, -w, w });
                k.push_back({ &e->z, nullptr, 0, -w, w });
            }
        }
        k.push_back({ &row[i].r, nullptr, 0, 0.02f, 0.2f });
    }
    const auto cost = [&] {
        double e = 0; int n = 0;
        for (const Look& l : looks) {
            BodyShape s; capsOf(g, l.pose, row, s);
            for (const Skin& m : l.skins) {
                double c = 0, w = 0;
                for (size_t i = 0; i < m.p.size(); ++i) { const float d = off(s, m.p[i]); c += d * d * m.w[i]; w += m.w[i]; }
                e += c / w; ++n;
            }
        }
        return e / (double)n;
    };
    std::vector<float> step(k.size(), 0.012f);
    double best = cost();
    for (int sweep = 0; sweep < 70; ++sweep) {
        const double was = best;
        for (size_t i = 0; i < k.size(); ++i) {
            const float v0 = *k[i].v;
            const auto put = [&](float v) { v = clampf(v, k[i].lo, k[i].hi); *k[i].v = v; if (k[i].mirror) *k[i].mirror = v * k[i].sign; };
            bool ok = false;
            for (float s : { step[i], -step[i] }) {
                put(v0 + s);
                const double c = cost();
                if (c < best) { best = c; step[i] = s * 1.3f; ok = true; break; }
            }
            if (!ok) { put(v0); step[i] *= 0.5f; if (std::fabs(step[i]) < 0.0004f) step[i] = 0.0004f; }
        }
        if (sweep > 20 && was - best < best * 1e-4) break;
    }
    std::printf("search: rms %.1f mm\n", 1000.0 * std::sqrt(best));
}

int main(int argc, char** argv) {
    HumanRig ref; ref.build();
    std::vector<FitMesh> mesh;
    for (const char* n : { "man", "woman", "ped_man", "ped_woman" }) {
        FitMesh m;
        if (residentMesh("assets/character", n, 0, m)) mesh.push_back(m);
        else std::printf("no mesh %s\n", n);
    }
    if (mesh.empty()) return 1;
    const Pose pose = spread(ref);

    if (argc > 1 && !std::strcmp(argv[1], "fit")) {
        std::vector<Look> looks(2);
        for (int l = 0; l < 2; ++l) {
            looks[l].pose = spread(ref, l == 1);
            for (const FitMesh& m : mesh) looks[l].skins.push_back(skinOf(m, ref, ref, looks[l].pose, std::max(1, (int)(m.body.verts.size() + m.head.verts.size()) / 1500)));
        }
        Row across[10] = {
            { Vec3(-0.06f, 0, 0), Vec3(0.06f, 0, 0), 0.12f }, { Vec3(-0.05f, 0.07f, 0), Vec3(0.05f, 0.07f, 0), 0.12f },
            { Vec3(-0.07f, 0, 0), Vec3(0.07f, 0, 0), 0.12f }, { Vec3(0, 0, 0), Vec3(0, 0, 0), 0.085f },
            { Vec3(), Vec3(), 0.048f }, { Vec3(), Vec3(), 0.038f }, { Vec3(), Vec3(), 0.035f },
            { Vec3(), Vec3(), 0.075f }, { Vec3(), Vec3(), 0.05f }, { Vec3(), Vec3(), 0.04f } };
        search(looks, ref, across);
        for (const Row& r : across)
            std::printf("    { Vec3(%.3ff, %.3ff, %.3ff), Vec3(%.3ff, %.3ff, %.3ff), %.3ff },\n", r.a.x, r.a.y, r.a.z, r.b.x, r.b.y, r.b.z, r.r);
        BodyShape s; capsOf(ref, looks[0].pose, across, s);
        for (size_t m = 0; m < mesh.size(); ++m) { const Err e = errorOf(s, looks[0].skins[m], -1); std::printf("  %-10s rms %.1f mean %+.1f  %+.1f..%+.1f mm\n", mesh[m].name.c_str(), e.rms * 1000, e.mean * 1000, e.in * 1000, e.out * 1000); }
        return 0;
    }

    int bad = 0;
    std::printf("the drawn meshes on the reference rig, mm: rms, mean, and between what 9 of 10 are\n");
    for (const FitMesh& m : mesh) {
        const Skin s = skinOf(m, ref, ref, pose, 3);
        BodyShape b; shapeFromPose(ref, pose, b);
        const Err e = errorOf(b, s, -1);
        const bool ok = e.rms < 0.016f; bad += !ok;
        std::printf("%s %-10s rms %5.1f  mean %+5.1f  %+6.1f .. %+5.1f |", ok ? "ok  " : "FAIL", m.name.c_str(), e.rms * 1000, e.mean * 1000, e.in * 1000, e.out * 1000);
        for (int p : { 0, 1, 2, 3, 4, 6, 8, 10, 12, 14 }) { const Err q = errorOf(b, s, p); std::printf(" %s %.0f/%+.0f", partName((Part)p), q.rms * 1000, q.mean * 1000); }
        std::printf("\n");
    }
    std::printf("other people, by BodyPlan::flesh\n");
    const struct { const char* n; float age, h, female, build; } W[] = {
        { "6 y", 6, 0, 0, 0 }, { "10 y", 10, 0, 1, 0 }, { "1.55 f", 30, 1.55f, 1, 0 }, { "1.55 m", 30, 1.55f, 0, 0 }, { "1.96 m", 30, 1.96f, 0, 0 },
        { "1.79 slight", 30, 1.79f, 0, -1 }, { "1.79 heavy", 30, 1.79f, 0, 1 }, { "1.65 f heavy", 40, 1.65f, 1, 1 }, { "75 y", 75, 0, 0, 0 } };
    for (const auto& w : W) {
        BodySpec sp; sp.age = w.age; sp.height = w.h; sp.female = w.female; sp.build = w.build;
        HumanRig r; r.build(planFor(sp));
        const FitMesh& m = mesh[std::min(mesh.size() - 1, (size_t)(w.female > 0.5f ? 1 : 0))];
        const Pose p = spread(r);
        const Skin s = skinOf(m, ref, r, p, 3);
        BodyShape b; shapeFromPose(r, p, b);
        const Err e = errorOf(b, s, -1);
        const bool ok = e.rms < 0.020f; bad += !ok;
        std::printf("%s %-12s rms %5.1f  mean %+5.1f  %+6.1f .. %+5.1f |", ok ? "ok  " : "FAIL", w.n, e.rms * 1000, e.mean * 1000, e.in * 1000, e.out * 1000);
        for (int q : { 0, 1, 2, 3, 4, 6, 8, 10, 12, 14 }) { const Err x = errorOf(b, s, q); std::printf(" %s %.0f/%+.0f", partName((Part)q), x.rms * 1000, x.mean * 1000); }
        std::printf("\n");
    }
    std::printf(bad ? "%d FAILED\n" : "all ok\n", bad);
    return bad ? 1 : 0;
}
