// =============================================================================
//  person_volume.cpp - does the body on the screen weigh what Physique says?
//
//  The mannequin of assets/character is refitted onto a person and filled with
//  rays: what a ray finds between going in and coming out is body. Clothes and
//  shoes count too, so litres are not kilograms; but the same clothes are on
//  everybody, and a body twice as heavy has to be twice as big. So everything
//  is compared with the person each mesh was made as, a man and a woman of
//  thirty, 1.79 m, and part by part: trousers hold more air than a collar does,
//  and a child has less leg and more head to it.
//
//  1.00 = drawn exactly as heavy as they weigh. Flesh of different people is
//  within a few per cent of the same density (a very fat body 0.99 kg a litre, a
//  lean one 1.07), clothes are a bigger share of a small body.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /MP /I%VULKAN_SDK%\Include
//        tests\person_volume.cpp src\game\Person.cpp src\game\Physique.cpp src\anim\BodyFit.cpp
//        src\anim\Skeleton.cpp src\anim\BodyPlan.cpp src\render\MeshBuilder.cpp
//        /Fobuild_skel_lab\tobj\ /Fe:build_skel_lab\person_volume.exe
// =============================================================================
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include "body_fit_row.h"
#include "../src/game/Person.h"
#include "../src/game/Physique.h"

using namespace pm;

struct Part { double all = 0.0, trunk = 0.0, legs = 0.0, arms = 0.0, head = 0.0; };

// Litres of a mesh by rays along z, `step` metres apart. Parts of the mesh run
// into each other and are open at the cuffs: a point is inside while more
// surfaces were entered than left.
static double litres(const std::vector<Vec3>& p, const std::vector<uint32_t>& idx, float step) {
    Vec3 lo(9, 9, 9), hi(-9, -9, -9);
    for (const Vec3& v : p) { lo.x = std::min(lo.x, v.x); lo.y = std::min(lo.y, v.y); hi.x = std::max(hi.x, v.x); hi.y = std::max(hi.y, v.y); }
    const int W = (int)((hi.x - lo.x) / step) + 2, H = (int)((hi.y - lo.y) / step) + 2;
    struct Hit { float z; int way; };
    std::vector<std::vector<Hit>> rays((size_t)W * (size_t)H);
    for (size_t t = 0; t + 2 < idx.size(); t += 3) {
        const Vec3 &a = p[idx[t]], &b = p[idx[t + 1]], &c = p[idx[t + 2]];
        const float area = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
        if (std::fabs(area) < 1.0e-12f) continue;
        // Off the round numbers, so that no ray goes through a vertex.
        const float ox = lo.x + 0.3719f * step, oy = lo.y + 0.4127f * step;
        const int x0 = std::max(0, (int)std::ceil((std::min({ a.x, b.x, c.x }) - ox) / step)), x1 = std::min(W - 1, (int)std::floor((std::max({ a.x, b.x, c.x }) - ox) / step));
        const int y0 = std::max(0, (int)std::ceil((std::min({ a.y, b.y, c.y }) - oy) / step)), y1 = std::min(H - 1, (int)std::floor((std::max({ a.y, b.y, c.y }) - oy) / step));
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                const float qx = ox + (float)x * step, qy = oy + (float)y * step;
                const float u = ((b.x - qx) * (c.y - qy) - (b.y - qy) * (c.x - qx)) / area;
                const float v = ((c.x - qx) * (a.y - qy) - (c.y - qy) * (a.x - qx)) / area;
                const float w = 1.0f - u - v;
                if (u < 0.0f || v < 0.0f || w < 0.0f) continue;
                rays[(size_t)y * (size_t)W + (size_t)x].push_back({ a.z * u + b.z * v + c.z * w, area > 0.0f ? 1 : -1 });
            }
    }
    double sum = 0.0;
    for (std::vector<Hit>& r : rays) {
        std::sort(r.begin(), r.end(), [](const Hit& a, const Hit& b) { return a.z < b.z; });
        int deep = 0;
        for (size_t i = 0; i + 1 < r.size(); ++i) {
            deep += r[i].way;
            if (deep != 0) sum += r[i + 1].z - r[i].z;
        }
    }
    return sum * step * step * 1000.0;
}

struct Body { SkinMeshData mesh; HeadMarks marks; HumanRig made; };

static Part measure(const Body& b, const HumanRig& rig) {
    BodyFit fit;
    fit.build(b.made, rig, b.marks);
    std::vector<Vec3> p(b.mesh.verts.size());
    std::vector<int> zone(p.size());
    for (size_t i = 0; i < p.size(); ++i) {
        const SkinVertex& v = b.mesh.verts[i];
        p[i] = fit.point(v.pos, v.bone, v.weight);
        int k = 0;
        for (int j = 1; j < 4; ++j) if (v.weight[j] > v.weight[k]) k = j;
        const BodyZone z = zoneOfBone(v.bone[k]);
        zone[i] = z == BodyZone::Head || z == BodyZone::Neck ? 0 :
                  z == BodyZone::Shoulder || z == BodyZone::UpperArm || z == BodyZone::Forearm || z == BodyZone::Hand ? 1 :
                  z == BodyZone::Thigh || z == BodyZone::Shin || z == BodyZone::Foot || z == BodyZone::Toe ? 2 : 3;
    }
    const float step = 0.004f * rig.height / 1.79f;
    Part r;
    std::vector<uint32_t> of[4];
    for (size_t t = 0; t + 2 < b.mesh.idx.size(); t += 3) {
        std::vector<uint32_t>& o = of[zone[b.mesh.idx[t]]];
        o.insert(o.end(), { b.mesh.idx[t], b.mesh.idx[t + 1], b.mesh.idx[t + 2] });
    }
    r.all = litres(p, b.mesh.idx, step);
    r.head = litres(p, of[0], step);
    r.arms = litres(p, of[1], step);
    r.legs = litres(p, of[2], step);
    r.trunk = litres(p, of[3], step);
    return r;
}

int main() {
    // The rays themselves, on a thing whose volume is known.
    {
        std::vector<Vec3> p;
        for (int i = 0; i < 8; ++i) p.push_back(Vec3((i & 1) ? 0.1f : -0.1f, (i & 2) ? 0.2f : -0.2f, (i & 4) ? 0.15f : -0.15f));
        const std::vector<uint32_t> box = { 0,2,1, 1,2,3, 4,5,6, 5,7,6, 0,1,4, 1,5,4, 2,6,3, 3,6,7, 0,4,2, 2,4,6, 1,3,5, 3,7,5 };
        std::printf("  a box of 24.00 litres measures %.2f\n", litres(p, box, 0.004f));
    }
    Body body[2];
    for (int w = 0; w < 2; ++w) {
        FitMesh m;
        if (!residentMesh("assets/character", w ? "ped_woman" : "ped_man", 2, m)) { std::printf("  no assets/character here: nothing to measure\n"); return 0; }
        body[w].mesh = m.body;
        const uint32_t base = (uint32_t)m.body.verts.size();
        body[w].mesh.verts.insert(body[w].mesh.verts.end(), m.head.verts.begin(), m.head.verts.end());
        for (uint32_t i : m.head.idx) body[w].mesh.idx.push_back(base + i);
        body[w].marks = m.marks;
        body[w].made.build(meshPlan((float)w));
    }
    const auto person = [&](float age, float height, float female, float build) {
        BodySpec s;
        s.age = age; s.height = height; s.female = female; s.build = build;
        return makePerson(s);
    };
    // Litres of each part per kilogram of that part, on the person of the mesh.
    double ref[2][4] = {};
    const auto kilos = [](const Person& p, double (&k)[4]) {
        const SegmentShares s = segmentShares(p.spec.age);
        const double m = p.phys.mass / s.total();
        k[0] = m * s.head;
        k[1] = m * 2.0 * (s.upperArm + s.forearm + s.hand);
        k[2] = m * 2.0 * (s.thigh + s.shin + s.foot);
        k[3] = m * s.trunk;
    };
    for (int w = 0; w < 2; ++w) {
        const Person who = person(30, 1.79f, (float)w, 0);
        HumanRig rig;
        rig.build(who.plan);
        const Part v = measure(body[w], rig);
        const double l[4] = { v.head, v.arms, v.legs, v.trunk };
        double k[4];
        kilos(who, k);
        for (int i = 0; i < 4; ++i) ref[w][i] = l[i] / k[i];
        std::printf("  %s of 30, 1.79 m, %.1f kg: %.1f l dressed; litres per kilogram: head %.2f arms %.2f legs %.2f trunk %.2f\n",
                    w ? "woman" : "man", who.phys.mass, v.all, ref[w][0], ref[w][1], ref[w][2], ref[w][3]);
    }
    const auto line = [&](float age, float height, float female, float build) {
        const Person who = person(age, height, female, build);
        HumanRig rig;
        rig.build(who.plan);
        const Part v = measure(body[female > 0.5f && age >= 13.0f ? 1 : 0], rig);      // small girls on the plain mesh, as in skeleton_view
        const int w = female > 0.5f && age >= 13.0f ? 1 : 0;
        const double l[4] = { v.head, v.arms, v.legs, v.trunk };
        double kg[4], q[4], got = 0.0, want = 0.0;
        kilos(who, kg);
        for (int i = 0; i < 4; ++i) { q[i] = l[i] / (kg[i] * ref[w][i]); got += l[i]; want += kg[i] * ref[w][i]; }
        const double k = got / want;
        const BodyPlan& p = who.plan;
        std::printf("  %s %2.0f y  %.2f m  BMI %4.1f  %6.1f kg  %6.1f l   drawn / weighed %.2f    head %.2f arms %.2f legs %.2f trunk %.2f   plan: hips %.2fx%.2f waist %.2fx%.2f\n",
                    female > 0.5f ? "f" : "m", age, who.phys.height, who.phys.bmi(), who.phys.mass, v.all, k, q[0], q[1], q[2], q[3],
                    p.at(BodyZone::Pelvis).x, p.at(BodyZone::Pelvis).z, p.at(BodyZone::Belly).x, p.at(BodyZone::Belly).z);
        return k;
    };
    std::printf("[litres on the screen against kilograms in Physique]\n");
    double worst[4] = {};
    const auto keep = [&](int g, double k) { worst[g] = std::max(worst[g], std::fabs(k - 1.0)); };
    keep(1, line(30, 1.79f, 0, 0));
    keep(1, line(30, 1.65f, 1, 0));
    for (float a : { 2.0f, 4.0f, 6.0f, 8.0f, 10.0f, 12.0f, 14.0f, 16.0f }) for (float f : { 0.0f, 1.0f }) keep(0, line(a, 0, f, 0));
    for (float h : { 1.50f, 1.63f, 1.90f, 2.05f }) for (float f : { 0.0f, 1.0f }) keep(1, line(30, h, f, 0));
    for (float f : { 0.0f, 1.0f }) keep(1, line(75, 0, f, 0));
    std::printf("[thin and heavy]\n");
    for (float f : { 0.0f, 1.0f }) for (float b : { -1.0f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f }) keep(b < 2.5f ? 2 : 3, line(30, f > 0.5f ? 1.65f : 1.79f, f, b));
    uint32_t rng = 7u;
    int over = 0;
    const int n = 20000;
    for (int i = 0; i < n; ++i) over += randomPerson(rng).phys.bmi() > 33.0f;
    std::printf("  worst: children %.0f%%, grown of the usual build %.0f%%, thin and stout to BMI 33 %.0f%%\n", 100 * worst[0], 100 * worst[1], 100 * worst[2]);
    std::printf("  over BMI 33 the worst is %.0f%%; %.0f%% of a street are over it\n", 100 * worst[3], 100.0 * over / n);
    const bool ok = worst[0] < 0.08 && worst[1] < 0.06 && worst[2] < 0.07 && worst[3] < 0.10;
    std::printf("%s\n", ok ? "all good" : "FAILED");
    return ok ? 0 : 1;
}
