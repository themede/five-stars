// =============================================================================
//  body_plan_girth.cpp - how thick is the body the meshes were modelled around?
//
//  BodyPlan::flesh says how far to stretch the mesh, so 1 has to mean a known
//  number of centimetres. This cuts every body mesh there is at the places a
//  tape goes round ("-scan" prints every cut). They turn out to be a clothed man
//  of 1.79 and BMI 23, which is what BodyPlan.cpp takes a flesh of 1 to be.
//
//  Then the same tape goes round people of every age with that mesh put on by
//  BodyFit: each girth over the girth of the mesh must be the measured one of
//  that age over the measured one of that man. Tables: Snyder 1977 and ANSUR II,
//  docs/skeleton/proportions.md.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /I%VULKAN_SDK%\Include
//        tests\body_plan_girth.cpp src\anim\BodyFit.cpp src\anim\BodyPlan.cpp
//        src\anim\Skeleton.cpp src\render\MeshBuilder.cpp
//        /Fobuild\tobj\ /Fe:build\body_plan_girth.exe
// =============================================================================
#include <algorithm>
#include <cstring>
#include "body_fit_row.h"

using namespace pm;

struct Tape { float girth = 0, wide = 0, deep = 0; };

// The tape pulled tight round these points, seen from above.
static Tape hullOf(std::vector<Vec3>& c) {
    Tape r;
    if (c.size() < 3) return r;
    std::sort(c.begin(), c.end(), [](const Vec3& a, const Vec3& b) { return a.x < b.x || (a.x == b.x && a.z < b.z); });
    std::vector<Vec3> h(2 * c.size());
    size_t k = 0;
    const auto turn = [](const Vec3& o, const Vec3& a, const Vec3& b) {
        return (a.x - o.x) * (b.z - o.z) - (a.z - o.z) * (b.x - o.x);
    };
    for (size_t i = 0; i < c.size(); ++i) { while (k >= 2 && turn(h[k - 2], h[k - 1], c[i]) <= 0) --k; h[k++] = c[i]; }
    for (size_t i = c.size() - 1, low = k + 1; i-- > 0;) { while (k >= low && turn(h[k - 2], h[k - 1], c[i]) <= 0) --k; h[k++] = c[i]; }
    float x0 = 9, x1 = -9, z0 = 9, z1 = -9;
    for (size_t i = 0; i + 1 < k; ++i) {
        r.girth += std::hypot(h[i + 1].x - h[i].x, h[i + 1].z - h[i].z);
        x0 = std::min(x0, h[i].x); x1 = std::max(x1, h[i].x);
        z0 = std::min(z0, h[i].z); z1 = std::max(z1, h[i].z);
    }
    r.wide = x1 - x0; r.deep = z1 - z0;
    return r;
}

// Round everything the plane y = at cuts.
static Tape tapeRound(const std::vector<Vec3>& p, const std::vector<uint32_t>& idx, float at) {
    std::vector<Vec3> c;
    for (size_t t = 0; t + 2 < idx.size(); t += 3)
        for (int e = 0; e < 3; ++e) {
            const Vec3& a = p[idx[t + (size_t)e]];
            const Vec3& b = p[idx[t + (size_t)(e + 1) % 3]];
            if ((a.y > at) == (b.y > at)) continue;
            c.push_back(lerp(a, b, (at - a.y) / (b.y - a.y)));
        }
    return hullOf(c);
}

// Triangles hung on the given bones only, so an arm does not join the chest.
static std::vector<uint32_t> partOf(const SkinMeshData& m, const std::vector<int>& bones) {
    std::vector<uint32_t> out;
    const auto mine = [&](uint32_t v) {
        const SkinVertex& s = m.verts[v];
        int best = 0;
        for (int i = 1; i < 4; ++i) if (s.weight[i] > s.weight[best]) best = i;
        return std::find(bones.begin(), bones.end(), (int)s.bone[best]) != bones.end();
    };
    for (size_t t = 0; t + 2 < m.idx.size(); t += 3)
        if (mine(m.idx[t]) && mine(m.idx[t + 1]) && mine(m.idx[t + 2]))
            out.insert(out.end(), { m.idx[t], m.idx[t + 1], m.idx[t + 2] });
    return out;
}

// Girth over the median stature at 2, 3, 4, 6 .. 18 years and grown, at the BMI
// typical for the age: boys, girls.
struct Girth { const char* name; float v[2][11]; };
static const float kAges[11] = { 2, 3, 4, 6, 8, 10, 12, 14, 16, 18, 30 };
static const Girth kGirths[] = {
    { "hips", {
        { .5966f, .5444f, .5215f, .4984f, .4916f, .4938f, .5024f, .5018f, .5062f, .5143f, .5339f },
        { .5878f, .5471f, .5304f, .5111f, .5085f, .5155f, .5220f, .5390f, .5558f, .5703f, .5960f } } },
    { "waist", {
        { .5332f, .5066f, .4834f, .4487f, .4306f, .4262f, .4291f, .4158f, .4145f, .4265f, .4600f },
        { .5515f, .5071f, .4858f, .4529f, .4395f, .4373f, .4305f, .4266f, .4355f, .4456f, .4750f } } },
    { "chest", {
        { .5655f, .5385f, .5212f, .4971f, .4848f, .4814f, .4843f, .4875f, .5034f, .5232f, .5480f },
        { .5710f, .5342f, .5152f, .4933f, .4844f, .4871f, .4866f, .4883f, .5005f, .5106f, .5400f } } },
    { "thigh", {
        { .3129f, .3029f, .2960f, .2861f, .2847f, .2890f, .2960f, .2931f, .2945f, .3025f, .3199f },
        { .3284f, .3131f, .3078f, .3000f, .3014f, .3079f, .3104f, .3176f, .3280f, .3378f, .3540f } } },
    { "calf", {
        { .2312f, .2160f, .2067f, .1985f, .1963f, .1962f, .1989f, .1985f, .1993f, .2021f, .2065f },
        { .2320f, .2182f, .2092f, .1999f, .1972f, .1985f, .1981f, .2001f, .2048f, .2090f, .2180f } } },
    { "upper arm", {
        { .1818f, .1659f, .1578f, .1473f, .1428f, .1421f, .1459f, .1470f, .1525f, .1604f, .1696f },
        { .1827f, .1673f, .1589f, .1486f, .1452f, .1454f, .1443f, .1448f, .1503f, .1542f, .1653f } } },
    { "forearm", {
        { .1809f, .1651f, .1577f, .1478f, .1426f, .1407f, .1422f, .1435f, .1468f, .1526f, .1583f },
        { .1795f, .1651f, .1569f, .1463f, .1419f, .1403f, .1381f, .1372f, .1406f, .1416f, .1494f } } },
};

// The loop a level cut makes on the mesh, carried along with the fit.
static Tape carried(const FitMesh& m, const std::vector<Vec3>& to, const std::vector<uint32_t>& idx, float at) {
    std::vector<Vec3> c;
    for (size_t t = 0; t + 2 < idx.size(); t += 3)
        for (int e = 0; e < 3; ++e) {
            const uint32_t a = idx[t + (size_t)e], b = idx[t + (size_t)(e + 1) % 3];
            const float ya = m.body.verts[a].pos.y, yb = m.body.verts[b].pos.y;
            if ((ya > at) == (yb > at)) continue;
            c.push_back(lerp(to[a], to[b], (at - ya) / (yb - ya)));
        }
    return hullOf(c);
}

// Told only: how wide BodyFit goes against what the plan asks for, and where its
// head ends. Both are its business.
static void tellHeavy(const FitMesh& m, const HumanRig& ref) {
    const std::vector<int> trunk = { ref.pelvis, ref.spine1, ref.spine2, ref.chest, ref.neck, ref.clav[0], ref.clav[1] };
    const std::vector<uint32_t> part = partOf(m.body, trunk);
    const bool woman = m.name.find("woman") != std::string::npos;
    HumanRig meshRig; meshRig.build(meshPlan(woman ? 1.0f : 0.0f));
    std::vector<Vec3> same;
    for (const SkinVertex& v : m.body.verts) same.push_back(v.pos);
    const float own = carried(m, same, part, 1.16f).girth;
    for (float bmi : { 16.0f, 23.0f, 28.0f, 33.0f, 37.0f, 47.0f }) {
        BodySpec s; s.female = woman ? 1.0f : 0.0f; s.bmi = bmi;
        HumanRig r; r.build(planFor(s));
        BodyFit fit; fit.build(meshRig, r, m.marks);
        std::vector<Vec3> to(m.body.verts.size());
        for (size_t v = 0; v < to.size(); ++v) to[v] = fit.point(m.body.verts[v].pos, m.body.verts[v].bone, m.body.verts[v].weight);
        const Vec3 f = r.plan.at(BodyZone::Belly), g = meshRig.plan.at(BodyZone::Belly);
        float top = 0.0f;
        for (const SkinVertex& v : m.head.verts) top = std::max(top, fit.point(v.pos, v.bone, v.weight).y);
        std::printf("  BMI %2.0f: waist %.2f of the mesh's, the plan asks %.2f; crown %+.1f mm over the stature\n", bmi,
                    carried(m, to, part, 1.16f).girth / own, 0.59f * f.x / g.x + 0.41f * f.z / g.z, 1000.0f * (top - r.plan.height));
    }
}

static int testPeople(const FitMesh& m, const HumanRig& ref) {
    int fail = 0;
    const std::vector<int> trunk = { ref.pelvis, ref.spine1, ref.spine2, ref.chest, ref.neck, ref.clav[0], ref.clav[1] };
    const std::vector<int> hips = { ref.pelvis, ref.spine1, ref.thigh[0], ref.thigh[1] };
    const std::vector<int> arm = { ref.upperarm[1], ref.lowerarm[1], ref.hand[1] }, leg = { ref.thigh[1], ref.calf[1], ref.foot[1] };
    const struct { const std::vector<int>* bones; float y; float within; } cut[7] = {
        { &hips, 0.92f, 0.06f }, { &trunk, 1.16f, 0.06f }, { &trunk, 1.40f, 0.08f }, { &leg, 0.72f, 0.05f },
        { &leg, 0.30f, 0.06f }, { &arm, 1.26f, 0.05f }, { &arm, 1.06f, 0.06f } };
    std::vector<Vec3> same;
    for (const SkinVertex& v : m.body.verts) same.push_back(v.pos);
    std::vector<uint32_t> part[7];
    float own[7];
    for (int k = 0; k < 7; ++k) { part[k] = partOf(m.body, *cut[k].bones); own[k] = carried(m, same, part[k], cut[k].y).girth; }
    float worst[7] = {}; int who[7] = {};
    const bool woman = m.name.find("woman") != std::string::npos;
    HumanRig meshRig; meshRig.build(meshPlan(woman ? 1.0f : 0.0f));
    const float manH = 1.7685f, H = 1.7685f, herH = 1.6334f;
    for (int g = 0; g < 2; ++g)
        for (int i = 0; i < 11; ++i) {
            BodySpec s; s.age = kAges[i]; s.female = (float)g;
            HumanRig r; r.build(planFor(s));
            BodyFit fit; fit.build(meshRig, r, m.marks);
            std::vector<Vec3> to(m.body.verts.size());
            for (size_t v = 0; v < to.size(); ++v) to[v] = fit.point(m.body.verts[v].pos, m.body.verts[v].bone, m.body.verts[v].weight);
            std::printf("  %s %2.0f ", g ? "f" : "m", kAges[i]);
            for (int k = 0; k < 7; ++k) {
                // The person the mesh is: grown, 1.79 m, girths going as stature to the 0.6.
                const float mesh = woman ? kGirths[k].v[1][10] * herH * std::pow(1.79f / herH, 0.6f)
                                         : kGirths[k].v[0][10] * manH * std::pow(1.79f / H, 0.6f);
                const float want = kGirths[k].v[g][i] * typicalHeight(kAges[i], (float)g) / mesh;
                const float got = carried(m, to, part[k], cut[k].y).girth / own[k];
                std::printf(" %s %.2f/%.2f", kGirths[k].name, got, want);
                if (const float e = std::fabs(got / want - 1.0f); e > worst[k]) { worst[k] = e; who[k] = g * 100 + (int)kAges[i]; }
            }
            std::printf("\n");
        }
    for (int k = 0; k < 7; ++k) {
        const bool ok = worst[k] < cut[k].within;
        std::printf("  %s  %s on %s, off the measured girth by, share (%s %d)  %.4f\n", ok ? "ok  " : "FAIL", kGirths[k].name,
                    m.name.c_str(), who[k] >= 100 ? "f" : "m", who[k] % 100, worst[k]);
        fail += ok ? 0 : 1;
    }
    return fail;
}

int main(int argc, char** argv) {
    HumanRig ref; ref.build();
    std::vector<FitMesh> meshes;
    meshes.push_back(loftedMesh(ref));
    for (const char* n : { "man", "woman", "ped_man", "ped_woman" }) {
        FitMesh m;
        if (residentMesh("assets/character", n, 0, m)) meshes.push_back(m);
    }
    const std::vector<int> trunk = { ref.pelvis, ref.spine1, ref.spine2, ref.chest, ref.neck, ref.clav[0], ref.clav[1] };
    const std::vector<int> hips = { ref.pelvis, ref.spine1, ref.thigh[0], ref.thigh[1] };
    const std::vector<int> neck = { ref.neck, ref.head, ref.chest };
    const std::vector<int> arm = { ref.clav[1], ref.upperarm[1], ref.lowerarm[1], ref.hand[1], ref.handEnd[1] };
    const std::vector<int> leg = { ref.thigh[1], ref.calf[1], ref.foot[1], ref.toe[1] };
    if (argc < 2 || std::strcmp(argv[1], "-scan") != 0) {
        int fail = 0;
        for (const FitMesh& m : meshes)
            if (m.name == "ped_man" || m.name == "ped_woman") {
                std::printf("[%s: girth over the mesh's own, got/measured]\n", m.name.c_str());
                fail += testPeople(m, ref);
                tellHeavy(m, ref);
            }
        std::printf("\n%s (%d failures)\n", fail ? "FAILED" : "all good", fail);
        return fail ? 1 : 0;
    }
    for (const FitMesh& m : meshes) {
        std::printf("[%s]\n", m.name.c_str());
        std::vector<Vec3> p, ph;
        for (const SkinVertex& v : m.body.verts) p.push_back(v.pos);
        for (const SkinVertex& v : m.head.verts) ph.push_back(v.pos);
        const auto scan = [&](const char* what, const std::vector<int>& bones, float y0, float y1, float step) {
            const std::vector<uint32_t> part = partOf(m.body, bones);
            for (float y = y0; y <= y1 + 1e-4f; y += step) {
                const Tape t = tapeRound(p, part, y);
                std::printf("  %-6s y %.3f  girth %.3f  wide %.3f  deep %.3f\n", what, y, t.girth, t.wide, t.deep);
            }
        };
        scan("hips", hips, 0.86f, 1.02f, 0.02f);
        scan("trunk", trunk, 1.04f, 1.48f, 0.04f);
        scan("neck", neck, 1.50f, 1.60f, 0.02f);
        scan("arm", arm, 0.80f, 1.42f, 0.04f);
        scan("leg", leg, 0.06f, 0.90f, 0.06f);
        const SkinMeshData& hm = m.head.verts.empty() ? m.body : m.head;
        const std::vector<uint32_t> part = m.head.verts.empty() ? partOf(m.body, { ref.head, ref.headEnd }) : m.head.idx;
        for (float y = 1.60f; y < 1.82f; y += 0.02f) {
            const Tape t = tapeRound(m.head.verts.empty() ? p : ph, part, y);
            std::printf("  head   y %.3f  girth %.3f  wide %.3f  deep %.3f\n", y, t.girth, t.wide, t.deep);
        }
        float top = -9, low = 9, toe = -9, heel = 9, fw = 0;
        for (const SkinVertex& v : hm.verts) { top = std::max(top, v.pos.y); }
        for (const Vec3& q : p) if (q.y < 0.05f) { low = std::min(low, q.y); toe = std::max(toe, q.z); heel = std::min(heel, q.z); fw = std::max(fw, q.x); }
        std::printf("  top %.3f  sole %.3f  toe %.3f  heel %.3f  outer edge of the foot %.3f\n", top, low, toe, heel, fw);
        float tip = 9;
        for (size_t i = 0; i < p.size(); ++i) if (m.body.verts[i].bone[0] == ref.hand[1] || m.body.verts[i].bone[0] == ref.handEnd[1]) tip = std::min(tip, p[i].y);
        std::printf("  fingertip %.3f (hand_end %.3f)\n", tip, ref.skel.bindWorldPos[(size_t)ref.handEnd[1]].y);
    }
    return 0;
}
