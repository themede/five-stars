// =============================================================================
//  body_fit_logic.cpp - does one body mesh sit on everybody?
//
//  Numbers for row 3 of section 6 in docs/skeleton/PLAN.md, over the whole row
//  of people and every body mesh there is:
//
//    * a person who is the reference times one number gets the old palette, bit
//      for bit;
//    * where two bones meet, both zones put the joint in the same place;
//    * neighbouring vertices never part by more than the stretch explains;
//    * no triangle turns inside out, the sole is on the floor;
//    * the matrices and the refitted mesh are the same body;
//    * the normal the shader would compute is the normal of the surface;
//    * how far the unwrap is pulled, along against across, zone by zone.
//
//  With "-table" the last one is printed as the table in textures.md, with the
//  pixels to a centimetre. "-only man" (or woman, ped_man, ped_woman, lofted,
//  rig) does one part of it, so the parts can run at the same time. "-lod 0"
//  asks the mesh seen from close by; that one takes a minute a mesh.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include
//        tests\body_fit_logic.cpp src\anim\BodyFit.cpp src\anim\BodyPlan.cpp
//        src\anim\Skeleton.cpp src\render\MeshBuilder.cpp
//        /Fobuild\tobj\ /Fe:build\body_fit_logic.exe
// =============================================================================
#include <algorithm>
#include <chrono>
#include <cstring>
#include "body_fit_row.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const std::string& what, double got) {
    std::printf("  %s  %-66s %.5f\n", ok ? "ok  " : "FAIL", what.c_str(), got);
    if (!ok) ++g_fail;
}
static const char* kZoneName[kBodyZoneCount] = {
    "pelvis", "belly", "waist", "chest", "neck", "head", "shoulder", "upper arm",
    "forearm", "hand", "thigh", "shin", "foot", "toe" };

static BodyZone zoneOf(const SkinVertex& v) {
    int w[kBodyZoneCount] = {};
    for (int k = 0; k < 4; ++k) if (v.weight[k]) w[(int)zoneOfBone(v.bone[k])] += v.weight[k];
    return (BodyZone)(std::max_element(w, w + kBodyZoneCount) - w);
}
static int heaviest(const SkinVertex& v) { return std::max(std::max(v.weight[0], v.weight[1]), std::max(v.weight[2], v.weight[3])); }
static Vec3 mulv(const Vec3& a, const Vec3& b) { return Vec3(a.x * b.x, a.y * b.y, a.z * b.z); }
static float degrees(const Vec3& a, const Vec3& b) { return std::atan2(length(cross(a, b)), dot(a, b)) * RAD2DEG; }

// ---------------------------------------------------------------------------
static void testUniformIsTheOldPalette(const HumanRig& ref) {
    std::printf("[build(height): the old palette, bit for bit]\n");
    for (float h : { 1.30f, 1.55f, 1.79f, 1.82f, 1.96f, 2.20f }) {
        HumanRig r; r.build(h);
        BodyFit f; f.build(ref, r);
        const Pose p = stridePose(r, 1.0f, Vec3(3, 0, 7), 0.7f);
        std::vector<Mat4> a, b;
        p.skinningMatrices(ref.skel, r.scale, a);
        f.palette(p, b);
        const bool same = a.size() == b.size() && std::memcmp(a.data(), b.data(), a.size() * sizeof(Mat4)) == 0;
        check(f.uniform() && same, "same 26 matrices, metres tall", h);
    }
    // follow() builds once for a rig and again when the rig is another.
    {
        HumanRig a, b; BodySpec s; s.age = 6.0f; a.build(planFor(s)); s.age = 7.0f; b.build(planFor(s));
        BodyFit f, g; f.follow(ref, a); f.follow(ref, b); g.build(ref, b);
        check(length(f.stretch(ref.chest) - g.stretch(ref.chest)) == 0.0f, "follow() sees the rig grow", f.stretch(ref.chest).y);
    }
    // The same person said as a plan.
    HumanRig r; r.build(referencePlan(1.60f));
    BodyFit f; f.build(ref, r);
    check(f.uniform(), "referencePlan is recognised as one number", r.scale);
}

// ---------------------------------------------------------------------------
static void testJointsMeet(const HumanRig& ref, const std::vector<FitPerson>& row) {
    std::printf("[two zones put their joint in the same place]\n");
    float worst = 0.0f, worstEnd = 0.0f, flesh = 0.0f, lop = 0.0f, girth = 0.0f, collar = 0.0f;
    std::string whoGirth;
    std::string who, whoEnd, whoFlesh;
    for (const FitPerson& p : row) {
        BodyFit f; f.build(ref, p.rig, loftedMarks());
        for (int b = 2; b < kHumanSkinBoneCount; ++b) {
            const int a = ref.skel.bones[(size_t)b].parent;
            const Vec3 at = ref.skel.bindWorldPos[(size_t)b];
            const Vec3 u = transformPoint(f.local(a), at - ref.skel.bindWorldPos[(size_t)a]) + p.rig.skel.bindWorldPos[(size_t)a];
            const Vec3 v = transformPoint(f.local(b), Vec3(0, 0, 0)) + p.rig.skel.bindWorldPos[(size_t)b];
            const float d = length(u - v);
            const std::string label = p.name + " " + ref.skel.bones[(size_t)b].name;
            if (d > worst) { worst = d; who = label; }
            // How far the flesh of a limb starts beside its joint.
            const float e = length(v - p.rig.skel.bindWorldPos[(size_t)b]);
            if (b == ref.clav[0] || b == ref.clav[1]) collar = std::max(collar, e);
            else if (e > worstEnd && b != ref.handEnd[0] && b != ref.handEnd[1] && b != ref.headEnd) { worstEnd = e; whoEnd = label; }      // marks, not joints
        }
        // Girth given up so that no zone is pulled out of shape.
        for (int b : { 1, 2, 3, 5, 9, 10, 18, 19 }) {
            const Vec3 a = p.rig.plan.at(zoneOfBone(b)), c = f.stretch(b);
            const float g = std::fabs((c.x + c.z) / (a.x + a.z) - 1.0f);
            if (g > girth) { girth = g; whoGirth = p.name + " " + ref.skel.bones[(size_t)b].name; }
        }
        // The plan promises flesh.y is the length ratio. Does it keep it?
        for (int b : { ref.spine1, ref.spine2, ref.lowerarm[0], ref.thigh[0] }) {
            const float d = std::fabs(p.rig.plan.at(zoneOfBone(b)).y / f.stretch(b).y - 1.0f);
            if (d > flesh) { flesh = d; whoFlesh = p.name + " " + ref.skel.bones[(size_t)b].name; }
        }
        for (int b : { 8, 9, 10, 11, 18, 19, 20, 21 }) {
            const int o = b + (b < 18 ? 5 : 4);
            lop = std::max(lop, std::fabs(f.stretch(b).x - f.stretch(o).x) + std::fabs(f.stretch(b).y - f.stretch(o).y) + std::fabs(f.stretch(b).z - f.stretch(o).z));
        }
    }
    check(worst < 1.0e-4f, "worst step at a joint, m (" + who + ")", worst);
    check(worstEnd < 0.025f, "flesh starts beside its joint by at most, m (" + whoEnd + ")", worstEnd);
    check(flesh < 0.03f, "BodyPlan::flesh.y against the joints (" + whoFlesh + ")", flesh);
    check(collar < 0.035f, "... a collar bone, which hardly turns, m", collar);
    check(girth < 0.12f, "girth given up to spare the unwrap, share (" + whoGirth + ")", girth);
    check(lop < 1.0e-5f, "left and right alike", lop);
}

// ---------------------------------------------------------------------------
struct Worst { float v = 0.0f; std::string who; void take(float x, const std::string& w) { if (x > v) { v = x; who = w; } } };

static std::string where(const FitPerson& p, const SkinVertex& v) {
    char b[96];
    std::snprintf(b, sizeof b, "%s %s tag %d at %.3f %.3f %.3f", p.name.c_str(), kZoneName[(int)zoneOf(v)], v.mat[3], v.pos.x, v.pos.y, v.pos.z);
    return b;
}

struct Stretch {               // of the unwrap, per zone
    double area = 0, areaRef = 0;
    float  worst = 1.0f;       // along against across, relative to the mesh
    std::string who;
    std::vector<std::pair<float, float>> all;      // ratio, area: for percentiles
};

static void linearOf(const BodyFit& f, const SkinVertex& v, Vec3 r[3]) {
    const float h = 0.0005f;
    const Vec3 d[3] = { Vec3(h, 0, 0), Vec3(0, h, 0), Vec3(0, 0, h) };
    for (int k = 0; k < 3; ++k)
        r[k] = (f.point(v.pos + d[k], v.bone, v.weight) - f.point(v.pos - d[k], v.bone, v.weight)) * (0.5f / h);
}

struct MeshReport {
    Worst edge, longEdge, fold, sole, pathBind, pathRigid, pathBlend, nrmRigid, nrmAll;
    size_t flipped = 0, tris = 0, facetOver[kBodyZoneCount] = {};
    std::string flipWho;
    std::vector<float> nrm, facet;
    Stretch zone[kBodyZoneCount];
};

static void onePart(const std::string& name, const HumanRig& ref, const FitPerson& p, const BodyFit& f,
                    const SkinMeshData& m, bool body, MeshReport& rep) {
    const size_t n = m.verts.size();
    std::vector<Vec3> at(n), nr(n);
    std::vector<uint8_t> quiet(n, 1);              // held by one bone, and so are its neighbours
    for (size_t i = 0; i < n; ++i) if (heaviest(m.verts[i]) != 255) quiet[i] = 0;
    {
        const std::vector<uint8_t> self = quiet;
        for (size_t t = 0; t + 2 < m.idx.size(); t += 3)
            for (int k = 0; k < 3; ++k) {
                const uint32_t a = m.idx[t + (size_t)k], b = m.idx[t + (size_t)((k + 1) % 3)];
                const bool same = self[a] && self[b] && zoneOf(m.verts[a]) == zoneOf(m.verts[b]);
                if (!same) quiet[a] = quiet[b] = 0;
            }
    }
    std::vector<Vec3> lin(n * 3);
    float lowRef = 9.0f, low = 9.0f;
    for (size_t i = 0; i < n; ++i) {
        const SkinVertex& v = m.verts[i];
        const Vec3 tan((float)v.tan[0] / 127.0f, (float)v.tan[1] / 127.0f, (float)v.tan[2] / 127.0f);
        const FitVertex q = f.vertex(v.pos, v.nrm, tan, v.bone, v.weight);
        at[i] = q.pos; nr[i] = q.nrm;
        linearOf(f, v, &lin[i * 3]);
        // Volume left where the head is reshaped, against what the zones round
        // it leave: under zero the skin is inside out, near it is a crease.
        if (f.head().on && BodyFit::headWeight(v.bone, v.weight) > 0.0f) {
            Vec3 a, b, c;
            f.head().at(v.pos, a, b, c);
            const HeadShape& hs = f.head();
            rep.fold.take(1.0f - dot(a, cross(b, c)) / std::min(1.0f, hs.neck[0] * hs.neck[1] * hs.neck[2]), where(p, v));
        }
        lowRef = std::min(lowRef, v.pos.y); low = std::min(low, q.pos.y);
    }
    if (body) rep.sole.take(std::fabs(low - lowRef * f.stretch(ref.foot[0]).y), p.name);

    std::vector<SkinVertex> moved = m.verts;
    refitMesh(f, moved, m.idx);
    // Bind pose, both paths; then a stride, the matrices against the person's
    // own rig on the refitted mesh.
    std::vector<Mat4> pal, own;
    const Pose stride = stridePose(p.rig, 1.0f, Vec3(0, 0, 0), 0.4f);
    f.palette(stride, pal);
    stride.skinningMatrices(p.rig.skel, own);
    for (size_t i = 0; i < n; ++i) {
        const SkinVertex& v = m.verts[i];
        rep.pathBind.take(length(moved[i].pos - at[i]), p.name);
        Vec3 h = v.pos;
        if (f.head().on) h += (f.head().at(v.pos) - v.pos) * BodyFit::headWeight(v.bone, v.weight);
        Vec3 a(0, 0, 0), b(0, 0, 0);
        for (int k = 0; k < 4; ++k) if (v.weight[k]) {
            const float w = (float)v.weight[k] / 255.0f;
            a += transformPoint(pal[v.bone[k]], h) * w;
            b += transformPoint(own[v.bone[k]], moved[i].pos) * w;
        }
        (heaviest(v) == 255 ? rep.pathRigid : rep.pathBlend).take(length(a - b), p.name + " " + kZoneName[(int)zoneOf(v)]);
        // The refitted normal is read off the surface; the matrix one is what
        // the corrected shader has.
        const float d = degrees(nr[i], moved[i].nrm);
        rep.nrm.push_back(d);
        rep.nrmAll.take(d, p.name + " " + kZoneName[(int)zoneOf(v)]);
        if (quiet[i]) rep.nrmRigid.take(d, p.name + " " + kZoneName[(int)zoneOf(v)]);
    }

    // The same said by the triangles alone, which know nothing of matrices: the
    // normal of the mesh's own facet carried by the map, against the normal of
    // the moved facet. The map is taken at the middle of the facet, and only
    // facets small enough for a flat piece to stand for it are asked.
    for (size_t t = 0; t + 2 < m.idx.size(); t += 3) {
        const uint32_t a = m.idx[t], b = m.idx[t + 1], c = m.idx[t + 2];
        if (!quiet[a] || !quiet[b] || !quiet[c]) continue;
        const Vec3 pa = m.verts[a].pos, pb = m.verts[b].pos, pc = m.verts[c].pos, g0 = cross(pb - pa, pc - pa);
        const float l = std::max(length(pb - pa), std::max(length(pc - pa), length(pc - pb)));
        const bool bends = zoneOf(m.verts[a]) == BodyZone::Head || zoneOf(m.verts[a]) == BodyZone::Neck;
        if (l > (bends ? 0.005f : 0.008f) || length(g0) < 0.05f * l * l) continue;      // a sliver has no normal to speak of
        SkinVertex mid = m.verts[a];
        mid.pos = (pa + pb + pc) * (1.0f / 3.0f);
        Vec3 r[3];
        linearOf(f, mid, r);
        rep.facet.push_back(degrees(normalByRows(r[0], r[1], r[2], normalize(g0)), normalize(cross(at[b] - at[a], at[c] - at[a]))));
        if (rep.facet.back() > 1.0f) ++rep.facetOver[(int)zoneOf(mid)];
    }

    for (size_t t = 0; t + 2 < m.idx.size(); t += 3) {
        const uint32_t ix[3] = { m.idx[t], m.idx[t + 1], m.idx[t + 2] };
        for (int k = 0; k < 3; ++k) {
            const uint32_t a = ix[k], b = ix[(k + 1) % 3];
            const Vec3 e = m.verts[b].pos - m.verts[a].pos;
            const Vec3 want = ((lin[a * 3] + lin[b * 3]) * e.x + (lin[a * 3 + 1] + lin[b * 3 + 1]) * e.y + (lin[a * 3 + 2] + lin[b * 3 + 2]) * e.z) * 0.5f;
            // Over a long edge (a hair card, the lofted body's rings) the map may
            // bend: that is a share of the edge, not a gap.
            const float d = length(at[b] - at[a] - want), l = length(e);
            if (l < 0.010f) rep.edge.take(d, where(p, m.verts[a]) + ", edge " + std::to_string((int)std::lround(l * 1.0e4f) / 10.0f).substr(0, 4) + " mm");
            else rep.longEdge.take(d / l, where(p, m.verts[a]) + ", edge " + std::to_string((int)std::lround(l * 1000.0f)) + " mm");
        }
        const SkinVertex &A = m.verts[ix[0]], &B = m.verts[ix[1]], &C = m.verts[ix[2]];
        const Vec3 g0 = cross(B.pos - A.pos, C.pos - A.pos), g1 = cross(at[ix[1]] - at[ix[0]], at[ix[2]] - at[ix[0]]);
        const float area0 = length(g0), area1 = length(g1);
        if (area0 < 2.0e-8f) continue;                    // a sliver has no side
        ++rep.tris;
        const float s0 = dot(g0, A.nrm + B.nrm + C.nrm), s1 = dot(g1, nr[ix[0]] + nr[ix[1]] + nr[ix[2]]);
        if (s0 > 0.3f * area0 && s1 < 0.0f) { ++rep.flipped; rep.flipWho = where(p, A); }

        // The unwrap: the map from the mesh's triangle to the person's, its two
        // stretches. The mesh's own unwrap is what it is; this is what the
        // person adds.
        const Vec3 e1 = B.pos - A.pos, e2 = C.pos - A.pos, u = normalizeSafe(e1, Vec3(1, 0, 0)), w = normalizeSafe(cross(cross(e1, e2), u), Vec3(0, 1, 0));
        const float x1 = dot(e1, u), x2 = dot(e2, u), y2 = dot(e2, w);
        if (std::fabs(x1 * y2) < 1.0e-9f) continue;
        const Vec3 f1 = at[ix[1]] - at[ix[0]], f2 = at[ix[2]] - at[ix[0]];
        const Vec3 du = f1 * (1.0f / x1), dv = (f2 - du * x2) * (1.0f / y2);
        const float aa = dot(du, du), bb = dot(dv, dv), ab = dot(du, dv);
        const float mid = 0.5f * (aa + bb), dif = std::sqrt(std::max(0.0f, 0.25f * sq(aa - bb) + ab * ab));
        const float hi = std::sqrt(mid + dif), lo = std::sqrt(std::max(1.0e-9f, mid - dif));
        Stretch& z = rep.zone[(int)zoneOf(A)];
        z.all.push_back({ hi / lo, area0 });
        z.area += area1; z.areaRef += area0;
        (void)name;
    }
}

static float percentile(std::vector<std::pair<float, float>>& v, float q) {     // by area
    if (v.empty()) return 1.0f;
    std::sort(v.begin(), v.end());
    double all = 0, sum = 0;
    for (const auto& e : v) all += e.second;
    for (const auto& e : v) { sum += e.second; if (sum >= all * q) return e.first; }
    return v.back().first;
}

// Width and height of the picture a mesh wears, out of the file's first bytes.
static int atlasSide(const std::string& png) {
    unsigned char b[24] = {};
    std::FILE* f = nullptr;
    if (fopen_s(&f, png.c_str(), "rb") == 0 && f) {
        const size_t got = std::fread(b, 1, sizeof b, f);
        std::fclose(f);
        if (got == sizeof b) return (b[18] << 8) | b[19];
    }
    return 0;
}

// Pixels to a centimetre: of the mesh as made, and left on the smallest and the
// tallest. Half the zone has at least the first, nine tenths at least the second.
static void density(const HumanRig& ref, const std::vector<FitPerson>& row, const FitMesh& m, const std::string& assets) {
    const int side[2] = { atlasSide(assets + "/" + m.name + "/body/resident_body_Color.png"), atlasSide(assets + "/" + m.name + "/head/resident_head_Color.png") };
    if (!side[0] || !side[1]) return;
    std::printf("        pixels to a cm, body %d, head %d: half of the zone over / nine tenths over\n", side[0], side[1]);
    std::vector<std::pair<float, float>> all[4][2][kBodyZoneCount];
    const char* who[4] = { "", "2 y m", "8 y m", "2.05 m" };
    for (int w = 0; w < 4; ++w) {
        BodyFit f;
        if (w == 0) f.build(ref, ref, m.marks);
        for (const FitPerson& p : row) if (p.name == who[w]) f.build(ref, p.rig, m.marks);
        for (int part = 0; part < 2; ++part) {
            const SkinMeshData& d = part ? m.head : m.body;
            std::vector<Vec3> at;
            for (const SkinVertex& v : d.verts) at.push_back(f.point(v.pos, v.bone, v.weight));
            for (size_t t = 0; t + 2 < d.idx.size(); t += 3) {
                const SkinVertex &A = d.verts[d.idx[t]], &B = d.verts[d.idx[t + 1]], &C = d.verts[d.idx[t + 2]];
                if (part && A.mat[3] == 106) continue;            // strands of hair have their own strip
                const float a = length(cross(at[d.idx[t + 1]] - at[d.idx[t]], at[d.idx[t + 2]] - at[d.idx[t]])) * 1.0e4f;
                const float uv = std::fabs((B.uv[0] - A.uv[0]) * (C.uv[1] - A.uv[1]) - (C.uv[0] - A.uv[0]) * (B.uv[1] - A.uv[1])) * sq((float)side[part]);
                if (a > 1.0e-5f && uv > 0.0f) all[w][part][(int)zoneOf(A)].push_back({ std::sqrt(uv / a), a });
            }
        }
    }
    std::printf("        %-15s %13s %13s %13s %13s\n", "", "as made", who[1], who[2], who[3]);
    for (int part = 0; part < 2; ++part) for (int z = 0; z < kBodyZoneCount; ++z) {
        double sum = 0;
        for (const auto& e : all[0][part][z]) sum += e.second;
        if (sum < 20.0) continue;                                // cm2 twice over: a few stray triangles
        std::printf("        %-4s %-10s", part ? "head" : "body", kZoneName[z]);
        for (int w = 0; w < 4; ++w) std::printf("  %5.1f /%5.1f", percentile(all[w][part][z], 0.5f), percentile(all[w][part][z], 0.1f));
        std::printf("   %.0f cm2\n", sum * 0.5);
    }
}

static void testMesh(const HumanRig& ref, const std::vector<FitPerson>& row, const FitMesh& m, bool table) {
    std::printf("[%s: %zu + %zu vertices on %zu people]\n", m.name.c_str(), m.body.verts.size(), m.head.verts.size(), row.size());
    MeshReport all;
    std::vector<std::string> lines;
    float worstZone[kBodyZoneCount]; std::string whoZone[kBodyZoneCount];
    Worst other;                                    // a man's mesh on women and the other way round: nobody wears that, but it is told
    float smallest[kBodyZoneCount], largest[kBodyZoneCount];
    for (int z = 0; z < kBodyZoneCount; ++z) { worstZone[z] = 1.0f; smallest[z] = 9.0f; largest[z] = 0.0f; }
    for (const FitPerson& p : row) {
        BodyFit f; f.build(ref, p.rig, m.marks);
        MeshReport rep;
        onePart(m.name, ref, p, f, m.body, true, rep);
        if (!m.head.verts.empty()) onePart(m.name, ref, p, f, m.head, false, rep);
        if (table) lines.push_back(p.name + ":");
        for (int z = 0; z < kBodyZoneCount; ++z) {
            Stretch& s = rep.zone[z];
            if (s.all.empty()) continue;
            const float q = percentile(s.all, 0.95f), k = (float)std::sqrt(s.area / s.areaRef);
            const bool grown = p.rig.plan.age > 15.0f, hers = p.rig.plan.female > 0.5f;
            if (grown && m.name != "lofted" && hers != (m.name.find("woman") != std::string::npos)) other.take(q, std::string(kZoneName[z]) + ", " + p.name);
            else if (q > worstZone[z]) { worstZone[z] = q; whoZone[z] = p.name; }
            if (table && q > 1.35f) { char b[48]; std::snprintf(b, sizeof b, " %s %.2f", kZoneName[z], q); lines.back() += b; }
            smallest[z] = std::min(smallest[z], k); largest[z] = std::max(largest[z], k);
        }
        const auto join = [](Worst& a, const Worst& b) { a.take(b.v, b.who); };
        join(all.edge, rep.edge); join(all.longEdge, rep.longEdge); join(all.fold, rep.fold); join(all.sole, rep.sole); join(all.pathBind, rep.pathBind);
        join(all.pathRigid, rep.pathRigid); join(all.pathBlend, rep.pathBlend);
        join(all.nrmRigid, rep.nrmRigid); join(all.nrmAll, rep.nrmAll);
        for (int z = 0; z < kBodyZoneCount; ++z) all.facetOver[z] += rep.facetOver[z];
        all.flipped += rep.flipped; all.tris += rep.tris;
        if (rep.flipped) all.flipWho = rep.flipWho;
        all.nrm.insert(all.nrm.end(), rep.nrm.begin(), rep.nrm.end());
        all.facet.insert(all.facet.end(), rep.facet.begin(), rep.facet.end());
    }
    check(all.edge.v < 0.002f, "neighbours part beyond the stretch by, m (" + all.edge.who + ")", all.edge.v);
    check(all.longEdge.v < 0.20f, "... edges over 10 mm bend by, share of the edge (" + all.longEdge.who + ")", all.longEdge.v);
    check(all.fold.v < 0.75f, "the head folds up by at most, share of its volume (" + all.fold.who + ")", all.fold.v);
    check(all.flipped == 0, "triangles inside out " + all.flipWho, (double)all.flipped);
    check(all.sole.v < 0.001f, "sole off the floor by, m (" + all.sole.who + ")", all.sole.v);
    check(all.pathBind.v < 1.0e-4f, "matrices and refitted mesh, bind, m", all.pathBind.v);
    check(all.pathRigid.v < 1.0e-3f, "... in a stride, one bone, m (" + all.pathRigid.who + ")", all.pathRigid.v);
    std::printf("        ... in a stride, between bones, m (%s)  %.5f\n", all.pathBlend.who.c_str(), all.pathBlend.v);
    check(all.nrmRigid.v < 1.0f, "shader normal against the surface, one bone, deg (" + all.nrmRigid.who + ")", all.nrmRigid.v);
    std::sort(all.nrm.begin(), all.nrm.end());
    const auto q = [&](double x) { return all.nrm[(size_t)(x * (double)(all.nrm.size() - 1))]; };
    std::printf("        ... everywhere: half under %.2f, 95%% under %.2f, 99%% under %.2f, worst %.1f deg (%s)\n",
                q(0.5), q(0.95), q(0.99), all.nrmAll.v, all.nrmAll.who.c_str());
    if (!all.facet.empty()) {
        std::sort(all.facet.begin(), all.facet.end());
        check(all.facet[(size_t)(0.99 * (double)(all.facet.size() - 1))] < 1.0f, "... and against the facets, 99% of one-bone facets, deg", all.facet[(size_t)(0.99 * (double)(all.facet.size() - 1))]);
    }
    std::printf("        over 1 deg, facets of %zu:", all.facet.size());
    for (int i = 0; i < kBodyZoneCount; ++i) if (all.facetOver[i]) std::printf(" %s %zu", kZoneName[i], all.facetOver[i]);
    std::printf("\n");
    Worst z;
    for (int i = 0; i < kBodyZoneCount; ++i) if (largest[i] > 0.0f) z.take(worstZone[i], std::string(kZoneName[i]) + ", " + whoZone[i]);
    check(z.v < 1.35f, "unwrap, along against across, 95% of the zone (" + z.who + ")", z.v);
    if (other.v > 0.0f) std::printf("        ... on grown people of the other sex, who never wear it (%s)  %.5f\n", other.who.c_str(), other.v);
    if (table) {
        std::printf("        over 1.35:");
        for (const std::string& l : lines) if (l.back() != ':') std::printf(" %s;", l.c_str());
        std::printf("\n");
        std::printf("        %-10s %9s %-10s %9s %9s\n", "zone", "along/acr", "worst on", "smallest", "largest");
        for (int i = 0; i < kBodyZoneCount; ++i)
            if (largest[i] > 0.0f)
                std::printf("        %-10s %9.3f %-10s %9.3f %9.3f\n", kZoneName[i], worstZone[i], whoZone[i].c_str(), smallest[i], largest[i]);
    }
}

// ---------------------------------------------------------------------------
//  skin() as it is, and as proposed: n * M against n * inverse-transpose(M).
static void testShaderNormal(const HumanRig& ref, const std::vector<FitPerson>& row) {
    std::printf("[the normal in skin(): as it was, and with the three crosses]\n");
    float was = 0.0f, rows = 0.0f, now = 0.0f;
    std::string who;
    for (const FitPerson& p : row) {
        BodyFit f; f.build(ref, p.rig, loftedMarks());
        std::vector<Mat4> pal;
        f.palette(stridePose(p.rig, 1.0f, Vec3(0, 0, 0), 0.4f), pal);
        for (int b = 1; b < kHumanSkinBoneCount; ++b) {
            const Mat4& m = pal[(size_t)b];
            const Vec3 r0(m.m[0][0], m.m[0][1], m.m[0][2]), r1(m.m[1][0], m.m[1][1], m.m[1][2]), r2(m.m[2][0], m.m[2][1], m.m[2][2]);
            for (int i = 0; i < 200; ++i) {
                const float y = 1.0f - 2.0f * ((float)i + 0.5f) / 200.0f, a = 2.39996f * (float)i, s = std::sqrt(1.0f - y * y);
                const Vec3 n(std::cos(a) * s, y, std::sin(a) * s);
                const Vec3 t = normalizeSafe(cross(n, std::fabs(n.y) < 0.9f ? Vec3(0, 1, 0) : Vec3(1, 0, 0)), Vec3(1, 0, 0)), c = cross(n, t);
                const auto map = [&](const Vec3& v) { return r0 * v.x + r1 * v.y + r2 * v.z; };
                const Vec3 truth = normalize(cross(map(t), map(c)));
                const float d = degrees(normalize(map(n)), truth);
                if (d > was) { was = d; who = p.name + " " + ref.skel.bones[(size_t)b].name; }
                rows = std::max(rows, degrees(normalize(r0 * (n.x / dot(r0, r0)) + r1 * (n.y / dot(r1, r1)) + r2 * (n.z / dot(r2, r2))), truth));
                now = std::max(now, degrees(normalByRows(r0, r1, r2, n), truth));
            }
        }
    }
    std::printf("        as it is now, worst, deg (%s)  %.2f\n", who.c_str(), was);
    std::printf("        rows over their squared length, worst, deg  %.2f\n", rows);
    check(now < 0.05f, "three cross products, worst, deg", now);
}

// ---------------------------------------------------------------------------
static void testHead(const HumanRig& ref, const std::vector<FitPerson>& row) {
    std::printf("[the head: reshaped, never folded, smooth in age]\n");
    const HeadMarks marks[3] = { loftedMarks(), portraitMarks(false), portraitMarks(true) };
    const char* name[3] = { "lofted", "man", "woman" };
    for (int m = 0; m < 3; ++m) {
        float eyes = 0.0f;
        for (const FitPerson& p : row) {
            BodyFit f; f.build(ref, p.rig, marks[m]);
            const HeadShape h = f.head();
            // An eyeball stays a ball: the map round its centre, its three axes.
            Vec3 a, b, c;
            h.at(Vec3(marks[m].eyeX, marks[m].eyeY, marks[m].eyeZ), a, b, c);
            const Vec3 sz = f.stretch(ref.head);
            const float l[3] = { length(mulv(a, sz)), length(mulv(b, sz)), length(mulv(c, sz)) };
            eyes = std::max(eyes, *std::max_element(l, l + 3) / *std::min_element(l, l + 3) - 1.0f);
        }
        check(eyes < 0.12f, std::string(name[m]) + ": eyeball out of round by", eyes);
    }
    // A birthday moves nothing by a jump, and the grown head is the mesh's own.
    float step = 0.0f, grown = 0.0f, atAge = 0.0f;
    const HeadMarks mk = portraitMarks(false);
    std::vector<Vec3> prev;
    for (float age = 2.0f; age <= 30.0f; age += 0.1f) {
        BodySpec s; s.age = age;
        HumanRig r; r.build(planFor(s));
        BodyFit f; f.build(ref, r, mk);
        const HeadShape h = f.head();
        std::vector<Vec3> now;
        for (float x = -0.08f; x <= 0.081f; x += 0.02f) for (float y = 1.55f; y <= 1.81f; y += 0.02f) for (float z = -0.10f; z <= 0.111f; z += 0.02f) {
            const Vec3 q = h.at(Vec3(x, y, z));
            now.push_back(q);
            // A grown one only has its chin, eyes and crown set to the plan's.
            if (age > 18.5f && y > mk.chinY && z > 0.03f) grown = std::max(grown, length(q - Vec3(x, y, z)));
        }
        if (!prev.empty()) for (size_t i = 0; i < now.size(); ++i)
            if (length(now[i] - prev[i]) > step) { step = length(now[i] - prev[i]); atAge = age; }
        prev = now;
    }
    check(step < 0.0012f, "a tenth of a year moves the head by at most, m (at " + std::to_string((int)atAge) + ")", step);
    check(grown < 0.016f, "a grown face is moved by at most, m", grown);
    std::printf("        eyes above the chin, share of the head:");
    for (float age : { 2.0f, 4.0f, 6.0f, 10.0f, 14.0f, 30.0f }) {
        BodySpec s; s.age = age;
        HumanRig r; r.build(planFor(s));
        BodyFit f; f.build(ref, r, mk);
        const HeadShape h = f.head();
        std::printf("  %.0f y %.3f", age, (h.at(Vec3(mk.eyeX, mk.eyeY, mk.eyeZ)).y - mk.chinY) / (mk.crownY - mk.chinY));
    }
    std::printf("\n");
    Worst eyeOff, crownOff;
    for (int m = 0; m < 3; ++m) for (const FitPerson& p : row) {
        BodyFit f; f.build(ref, p.rig, marks[m]);
        const uint8_t bone[4] = { 6, 0, 0, 0 }, w[4] = { 255, 0, 0, 0 };
        eyeOff.take(std::fabs(f.point(Vec3(marks[m].eyeX, marks[m].eyeY, marks[m].eyeZ), bone, w).y - p.rig.plan.eyeY), p.name + " " + name[m]);
        crownOff.take(std::fabs(f.point(Vec3(0, marks[m].crownY, 0), bone, w).y - p.rig.plan.height), p.name + " " + name[m]);
    }
    check(eyeOff.v < 0.001f, "drawn eyes off BodyPlan::eyeY, m (" + eyeOff.who + ")", eyeOff.v);
    check(crownOff.v < 0.001f, "crown off the person's height, m (" + crownOff.who + ")", crownOff.v);
}

// ---------------------------------------------------------------------------
//  The stout. They are outside the row on purpose: cloth over a belly is drawn
//  out, and that is told, not failed. What must hold is that they are stout.
static void testStout(const HumanRig& ref, const FitMesh& m) {
    std::printf("[%s on the stout: the girth asked for, and what the unwrap pays]\n", m.name.c_str());
    float worst = 0.0f;
    for (float bmi : { 23.0f, 30.0f, 35.0f, 40.0f, 50.0f }) {
        BodySpec s; s.bmi = bmi; s.female = m.name.find("woman") != std::string::npos ? 1.0f : 0.0f;
        FitPerson p; p.name = "BMI " + std::to_string((int)bmi); p.rig.build(planFor(s));
        BodyFit f; f.build(ref, p.rig, m.marks);
        MeshReport rep;
        onePart(m.name, ref, p, f, m.body, true, rep);
        const Vec3 a = p.rig.plan.at(BodyZone::Waist), b = f.stretch(ref.spine2), c = p.rig.plan.at(BodyZone::Thigh), d = f.stretch(ref.thigh[0]);
        const float waist = (b.x + b.z) / (a.x + a.z), thigh = (d.x + d.z) / (c.x + c.z);
        worst = std::max(worst, std::max(std::fabs(waist - 1.0f), std::fabs(thigh - 1.0f)));
        std::printf("        %s: waist %.2f of the mesh's, given %.2f of it; thigh %.2f, given %.2f; unwrap", p.name.c_str(), 0.5f * (a.x + a.z), waist, 0.5f * (c.x + c.z), thigh);
        for (int z : { 0, 1, 2, 3, 7, 10, 11 }) std::printf(" %s %.2f", kZoneName[z], percentile(rep.zone[z].all, 0.95f));
        std::printf("; edge %.1f mm, inside out %zu\n", rep.edge.v * 1000.0f, rep.flipped);
    }
    check(worst < 0.08f, "girth lost on the stout, share", worst);
}

// ---------------------------------------------------------------------------
static void testCost(const HumanRig& ref, const std::vector<FitPerson>& row, const FitMesh& m) {
    std::printf("[what it costs]\n");
    using clk = std::chrono::steady_clock;
    const auto us = [](clk::time_point a, clk::time_point b) { return std::chrono::duration<double, std::micro>(b - a).count(); };
    BodyFit f;
    auto t0 = clk::now();
    for (int i = 0; i < 2000; ++i) f.build(ref, row[(size_t)i % row.size()].rig, m.marks);
    auto t1 = clk::now();
    check(us(t0, t1) / 2000 < 20.0, "BodyFit::build, us", us(t0, t1) / 2000);
    f.build(ref, row[4].rig, m.marks);
    const Pose p = stridePose(row[4].rig, 1.0f);
    std::vector<Mat4> pal;
    t0 = clk::now();
    for (int i = 0; i < 20000; ++i) f.palette(p, pal);
    t1 = clk::now();
    check(us(t0, t1) / 20000 < 6.0, "BodyFit::palette, us a person a frame", us(t0, t1) / 20000);
    std::vector<SkinVertex> v = m.body.verts;
    t0 = clk::now();
    refitMesh(f, v, m.body.idx);
    t1 = clk::now();
    std::printf("        refitMesh, %zu vertices, ms  %.1f\n", v.size(), us(t0, t1) / 1000);
}

int main(int argc, char** argv) {
    bool table = false;
    std::string only;                       // "-only man": that mesh and nothing else, to run them side by side
    std::string assets = "assets/character";
    int lod = 1;                            // "-lod 0" for the one seen from close by
    for (int i = 1; i < argc; ++i) { if (std::string(argv[i]) == "-table") table = true; else if (std::string(argv[i]) == "-lod" && i + 1 < argc) lod = std::atoi(argv[++i]); else if (std::string(argv[i]) == "-only" && i + 1 < argc) only = argv[++i]; else assets = argv[i]; }

    HumanRig ref; ref.build();
    const std::vector<FitPerson> row = fitRow();
    if (only.empty() || only == "rig") {
        testUniformIsTheOldPalette(ref);
        testJointsMeet(ref, row);
        testShaderNormal(ref, row);
        testHead(ref, row);
    }

    const FitMesh lofted = loftedMesh(ref);
    if (only.empty() || only == lofted.name) testMesh(ref, row, lofted, table);
    for (const char* name : { "man", "woman", "ped_man", "ped_woman" }) {
        FitMesh m;
        if (!only.empty() && only != name) continue;
        if (residentMesh(assets, name, lod, m)) { testMesh(ref, row, m, table); testStout(ref, m); if (table) density(ref, row, m, assets); }
        else std::printf("[%s: not here, skipped]\n", name);
    }
    if (only.empty() || only == "rig") testCost(ref, row, lofted);
    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
