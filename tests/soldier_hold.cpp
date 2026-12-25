// =============================================================================
//  soldier_hold.cpp - the resident mesh files and the two-handed hold.
//
//  Two things that go wrong silently. A mesh file can load and still be wrong:
//  a weight that does not sum, a bone the rig does not have, a triangle wound
//  against its own normals (drawn inside out), a UV off the atlas. And a hold
//  can look right from the front while a hand is five centimetres off the gun.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\soldier_hold.cpp
//       src\anim\WeaponHold.cpp src\anim\Skeleton.cpp src\game\Physique.cpp
//       /Fobuild\tobj\ /Fe:build\soldier_hold.exe
//  Run from the project folder after exporting both citizens.
// =============================================================================
#include <array>
#include <set>
#include <cstdint>
#include <cstdio>
#include <cmath>
#include <vector>
#include "../src/anim/WeaponHold.h"
#include "../src/anim/Hands.h"

using namespace pm;

static int g_fail = 0;
static void check(bool ok, const char* what, double got = 0.0) {
    printf("  %s %s (%.5g)\n", ok ? "ok  " : "FAIL", what, got);
    if (!ok) ++g_fail;
}

// Same layout as SkinVertex in Renderer.h, without dragging D3D in.
struct V {
    Vec3 pos, nrm, col;
    uint8_t bone[4], weight[4], mat[4];
    float uv[2];
    int8_t tan[4];
};

static void testMesh(const char* path) {
    printf("mesh file\n");
    FILE* f = nullptr;
    fopen_s(&f, path, "rb");
    check(f != nullptr, path);
    if (!f) return;
    uint32_t head[4] = {};
    check(fread(head, 4, 4, f) == 4 && head[0] == 0x4B534D50u, "magic");
    check(head[2] == sizeof(V), "vertex size matches", (double)head[2]);
    size_t prevTris = (size_t)-1;
    std::set<std::array<float, 3>> body;                 // places of the body's vertices, for the neck
    for (uint32_t l = 0; l < head[3]; ++l) {
        for (int part = 0; part < 2; ++part) {
            uint32_t n[2] = {};
            if (fread(n, 4, 2, f) != 2) { check(false, "truncated"); fclose(f); return; }
            std::vector<V> v(n[0]);
            std::vector<uint32_t> ix(n[1]);
            const bool got = fread(v.data(), sizeof(V), n[0], f) == n[0] &&
                             fread(ix.data(), 4, n[1], f) == n[1];
            if (!got) { check(false, "truncated"); fclose(f); return; }

            int badSum = 0, badBone = 0, badUv = 0, badNrm = 0, badIdx = 0;
            float lo = 1e9f, hi = -1e9f;
            for (const V& q : v) {
                int s = 0;
                for (int k = 0; k < 4; ++k) { s += q.weight[k]; if (q.bone[k] >= kHumanSkinBoneCount && !isFingerBone(q.bone[k])) ++badBone; }
                if (s != 255) ++badSum;
                if (!(q.uv[0] >= 0 && q.uv[0] <= 1 && q.uv[1] >= 0 && q.uv[1] <= 1)) ++badUv;
                if (!(std::fabs(length(q.nrm) - 1.0f) < 0.01f)) ++badNrm;
                lo = std::min(lo, q.pos.y); hi = std::max(hi, q.pos.y);
            }
            size_t against = 0, tris = ix.size() / 3;
            for (size_t i = 0; i + 2 < ix.size(); i += 3) {
                if (ix[i] >= n[0] || ix[i+1] >= n[0] || ix[i+2] >= n[0]) { ++badIdx; continue; }
                const V &a = v[ix[i]], &b = v[ix[i+1]], &c = v[ix[i+2]];
                const Vec3 g = cross(b.pos - a.pos, c.pos - a.pos);
                if (dot(g, a.nrm + b.nrm + c.nrm) < 0.0f) ++against;
            }
            printf(" lod %u %s: %u verts %zu tris\n", l, part ? "head" : "body", n[0], tris);
            check(badIdx == 0, "indices in range", badIdx);
            check(badSum == 0, "weights sum to 255", badSum);
            check(badBone == 0, "bones exist on the rig", badBone);
            check(badUv == 0, "uv inside the atlas", badUv);
            check(badNrm == 0, "normals are unit", badNrm);
            // A sliver has no side to speak of; a patch that is inside out has hundreds.
            check(against * 5000 <= tris, "triangles face their normals, against", (double)against);
            if (part == 0) {
                body.clear();
                for (const V& q : v) if (q.pos.y > 1.45f) body.insert({ q.pos.x, q.pos.y, q.pos.z });
                check(lo > -0.02f && lo < 0.02f, "soles on the ground", lo);
                check(hi > 1.4f && hi < 1.70f, "torso reaches collar", hi);
                check(tris < prevTris, "coarser than the level before", (double)tris);
                prevTris = tris;
            } else {
                // Dressed, the neck runs down into the collar. Undressed, head and
                // body end on one ring: then they must share its vertices.
                std::set<std::array<float, 3>> shared;
                for (const V& q : v) { const std::array<float, 3> k = { q.pos.x, q.pos.y, q.pos.z }; if (body.count(k)) shared.insert(k); }
                check(hi > 1.75f && hi < 1.95f, "crown where it should be", hi);
                check(lo < 1.55f || shared.size() >= 40, "head extends into collar or shares its ring, vertices", (double)shared.size());
            }
        }
    }
    fclose(f);
}

// Where the closed hand's bar is, from the pose the skinning will use.
static Vec3 barOf(const HumanRig& r, const Pose& p, int side) {
    const float in = (side == 1) ? -0.036f : 0.036f;
    return p.worldPos[r.hand[side]] + rotate(p.worldRot[r.hand[side]], Vec3(in, -0.083f, 0.0f) * r.scale);
}

static void testHold(float height) {
    printf("hold, %.2f m\n", height);
    HumanRig rig;
    rig.build(height);
    WeaponGrip grip;
    float worst[3][2] = {};
    float muzzleErr = 0.0f, stray = 0.0f;
    bool finite = true;

    for (int mode = 0; mode < 3; ++mode) {           // ready, sprint, aim
        WeaponHold hold;
        hold.init(&rig);
        Pose pose;
        pose.init(rig.skel);
        for (int f = 0; f < 240; ++f) {
            // A torso that leans, twists and bobs like a gait does.
            const float t = f / 60.0f;
            pose.resetToBind(rig.skel);
            pose.localPos[rig.pelvis].y += 0.03f * std::sin(t * 9.0f);
            pose.localRot[rig.spine1] = Quat::rotX(0.10f + 0.04f * std::sin(t * 5.0f));
            pose.localRot[rig.chest]  = Quat::rotY(0.14f * std::sin(t * 4.5f));
            for (int s = 0; s < 2; ++s)
                pose.localRot[rig.upperarm[s]] = Quat::rotX(0.6f * std::sin(t * 4.5f + 3.1f * s));
            pose.computeWorld(rig.skel);
            const Pose before = pose;

            WeaponHoldInput in;
            in.armed = in.hands = true;
            in.sprint = mode == 1 ? 1.0f : 0.0f;
            in.aim = mode == 2 ? 1.0f : 0.0f;
            in.aimDir = normalize(Vec3(0.35f * std::sin(t), 0.20f * std::cos(t * 1.3f), 1.0f));
            hold.update(1.0f / 60.0f, in, grip, pose);

            for (size_t b = 0; b < pose.worldPos.size(); ++b)
                if (!(pose.worldPos[b].x == pose.worldPos[b].x)) finite = false;
            // Legs and spine are none of its business.
            stray = std::max(stray, length(pose.worldPos[rig.foot[0]] - before.worldPos[rig.foot[0]]));
            stray = std::max(stray, length(pose.worldPos[rig.head] - before.worldPos[rig.head]));
            if (f < 60) continue;

            const Vec3 gr = hold.gripPos() + rotate(hold.gripRot(), grip.right);
            const Vec3 gl = hold.gripPos() + rotate(hold.gripRot(), grip.left - grip.leftAxis * hold.leftSlide());
            worst[mode][1] = std::max(worst[mode][1], length(barOf(rig, pose, 1) - gr));
            worst[mode][0] = std::max(worst[mode][0], length(barOf(rig, pose, 0) - gl));
            if (mode == 2)
                muzzleErr = std::max(muzzleErr, length(rotate(hold.gripRot(), Vec3(0, 0, 1)) - in.aimDir));
        }
    }
    check(finite, "no NaN");
    check(stray < 1e-4f, "legs and head untouched", stray);
    const char* name[3] = { "ready", "sprint", "aim" };
    for (int m = 0; m < 3; ++m) {
        char buf[64];
        snprintf(buf, sizeof buf, "%s: right hand on the grip, m", name[m]);
        check(worst[m][1] < 0.004f, buf, worst[m][1]);
        snprintf(buf, sizeof buf, "%s: left hand on the handguard, m", name[m]);
        check(worst[m][0] < 0.004f, buf, worst[m][0]);
    }
    check(muzzleErr < 0.01f, "the bore is on the aim line", muzzleErr);
}

static void testReleased() {
    printf("not holding\n");
    HumanRig rig;
    rig.build(1.82f);
    WeaponHold hold;
    hold.init(&rig);
    Pose pose;
    pose.init(rig.skel);
    pose.localRot[rig.upperarm[0]] = Quat::rotX(0.4f);
    pose.computeWorld(rig.skel);
    const Pose before = pose;
    WeaponHoldInput in;                       // unarmed
    float moved = 0.0f;
    for (int f = 0; f < 30; ++f) {
        hold.update(1.0f / 60.0f, in, WeaponGrip(), pose);
        for (size_t b = 0; b < pose.worldPos.size(); ++b)
            moved = std::max(moved, length(pose.worldPos[b] - before.worldPos[b]));
    }
    check(moved < 1e-5f, "an unarmed pose is left alone", moved);

    // Both hands, then a fall: the gun must not jump, it goes with the hand.
    in.armed = in.hands = true;
    for (int f = 0; f < 90; ++f) { pose = before; hold.update(1.0f / 60.0f, in, WeaponGrip(), pose); }
    Vec3 last = hold.gripPos();
    float jump = 0.0f;
    in.hands = false;
    for (int f = 0; f < 60; ++f) {
        pose = before;
        hold.update(1.0f / 60.0f, in, WeaponGrip(), pose);
        jump = std::max(jump, length(hold.gripPos() - last));
        last = hold.gripPos();
    }
    check(jump < 0.16f, "largest step of the gun in one frame, m", jump);
}

int main(int argc, char** argv) {
    // Or name the meshes of an export that is not shipped yet.
    for (int i = 1; i < argc; ++i) testMesh(argv[i]);
    if (argc < 2) {
        testMesh("assets\\character\\man\\resident.mesh");
        testMesh("assets\\character\\woman\\resident.mesh");
    }
    testHold(1.79f);
    testHold(1.82f);
    testHold(1.60f);
    testHold(2.00f);
    testReleased();
    printf(g_fail ? "\n%d FAILED\n" : "\nall ok\n", g_fail);
    return g_fail ? 1 : 0;
}
