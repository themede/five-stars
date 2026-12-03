// =============================================================================
//  vault.cpp - does a body actually go over the box?
//
//  The failures that matter here are all numbers: a 1.9 m wall offered as a
//  vault, a landing inside another crate, a "vault" that teleports through
//  the lip, a short person clearing a rail a tall one needs. Nothing here
//  opens D3D.
//
//  Build (from the repo root, inside a VS x64 developer prompt).
//  tests\vault.cpp and src\anim\Vault.cpp collide on a case-insensitive /Fo,
//  so the objects are named explicitly:
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c tests\vault.cpp
//         /Fobuild\tobj\vault_test.obj
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c src\anim\Vault.cpp
//         /Fobuild\tobj\Vault_mod.obj
//      cl /nologo /std:c++17 /EHsc /W4 /WX /O2 /c src\anim\Skeleton.cpp
//         /Fobuild\tobj\skel_vault.obj
//      cl /nologo build\tobj\vault_test.obj build\tobj\Vault_mod.obj
//         build\tobj\skel_vault.obj /Fe:build\vault.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include "../src/anim/Vault.h"

using namespace pm;

static int g_fail = 0;

static void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-54s got %.4f\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-54s %.4f\n", what, got);
}

static bool finite3(const Vec3& v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

static VaultBox boxAt(float x, float y, float z, float hx, float hy, float hz) {
    VaultBox b;
    b.center = Vec3(x, y, z);
    b.half   = Vec3(hx, hy, hz);
    return b;
}

// The timber fence in the scene: a 1.24 m plank 12 cm thick, plus the post
// next to it that is too tall to climb.
static void sceneFence(VaultBox* out) {
    out[0] = boxAt(1.05f, 0.62f, 15.0f, 1.00f, 0.62f, 0.06f); // plank
    out[1] = boxAt(0.00f, 0.80f, 15.0f, 0.07f, 0.80f, 0.07f); // post
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    const float body = 1.79f;
    VaultConfig cfg;

    std::printf("[open air]\n");
    {
        const VaultOffer o = findVault(Vec3(0, 0, 0), 0.0f, 0.0f, body, nullptr, 0, cfg);
        check(!o.ok, "nothing to climb", o.ok ? 1.0 : 0.0);
    }

    std::printf("[a thin fence]\n");
    {
        VaultBox fence = boxAt(0.0f, 0.62f, 4.0f, 1.20f, 0.62f, 0.06f);
        const VaultOffer o = findVault(Vec3(0, 0, 3.0f), 0.0f, 0.0f, body, &fence, 1, cfg);
        check(o.ok, "the fence is a vault", o.ok ? 1.0 : 0.0);
        check(o.kind == VaultKind::Vault, "thin + chest high is Vault", (double)o.kind);
        check(o.height > 1.20f && o.height < 1.28f, "lip is the top of the plank, m", o.height);
        check(o.thickness < 0.15f, "thickness is the plank, m", o.thickness);
        check(o.land.z > fence.center.z, "land is on the far side, z", o.land.z);
        check(o.approach.z < fence.center.z, "approach is on this side, z", o.approach.z);
        check(o.align > 0.95f, "facing the face is aligned", o.align);
    }

    std::printf("[facing the wrong way]\n");
    {
        VaultBox fence = boxAt(0.0f, 0.62f, 4.0f, 1.20f, 0.62f, 0.06f);
        const VaultOffer back = findVault(Vec3(0, 0, 3.0f), PI, 0.0f, body, &fence, 1, cfg);
        check(!back.ok, "back to the fence is not a vault", back.ok ? 1.0 : 0.0);
        const VaultOffer side = findVault(Vec3(0, 0, 3.0f), HALF_PI, 0.0f, body, &fence, 1, cfg);
        check(!side.ok, "side-on is not a vault", side.ok ? 1.0 : 0.0);
    }

    std::printf("[too far]\n");
    {
        VaultBox fence = boxAt(0.0f, 0.62f, 8.0f, 1.20f, 0.62f, 0.06f);
        const VaultOffer o = findVault(Vec3(0, 0, 3.0f), 0.0f, 0.0f, body, &fence, 1, cfg);
        check(!o.ok, "four metres is out of reach", o.ok ? 1.0 : 0.0);
    }

    std::printf("[a wall, a kerb, a building]\n");
    {
        VaultBox wall = boxAt(0.0f, 1.20f, 2.0f, 1.5f, 1.20f, 0.20f); // 2.4 m
        check(!findVault(Vec3(0, 0, 1.0f), 0.0f, 0.0f, body, &wall, 1, cfg).ok,
              "a 2.4 m wall is a wall", 2.4);

        VaultBox kerb = boxAt(0.0f, 0.06f, 2.0f, 1.0f, 0.06f, 0.12f);
        check(!findVault(Vec3(0, 0, 1.2f), 0.0f, 0.0f, body, &kerb, 1, cfg).ok,
              "a kerb is walked, not climbed", 0.12);

        VaultBox house = boxAt(0.0f, 1.0f, 3.0f, 2.0f, 1.0f, 2.0f); // 4 m thick
        check(!findVault(Vec3(0, 0, 0.5f), 0.0f, 0.0f, body, &house, 1, cfg).ok,
              "a 4 m block is a building", 4.0);
    }

    std::printf("[step vs mantle]\n");
    {
        VaultBox crate = boxAt(0.0f, 0.16f, 2.0f, 0.35f, 0.16f, 0.35f); // 0.32 m
        const VaultOffer step = findVault(Vec3(0, 0, 1.15f), 0.0f, 0.0f, body, &crate, 1, cfg);
        check(step.ok && step.kind == VaultKind::Step, "a low crate is a step",
              (double)step.kind);

        VaultBox block = boxAt(0.0f, 0.55f, 2.0f, 0.55f, 0.55f, 0.55f); // 1.1 m cube
        const VaultOffer mant = findVault(Vec3(0, 0, 1.0f), 0.0f, 0.0f, body, &block, 1, cfg);
        check(mant.ok && mant.kind == VaultKind::Mantle, "a metre cube is a mantle",
              (double)mant.kind);
    }

    std::printf("[far side blocked]\n");
    {
        VaultBox pair[2];
        pair[0] = boxAt(0.0f, 0.62f, 2.0f, 0.80f, 0.62f, 0.06f);
        pair[1] = boxAt(0.0f, 0.90f, 3.1f, 0.80f, 0.90f, 0.40f); // fills the landing
        const VaultOffer o = findVault(Vec3(0, 0, 1.1f), 0.0f, 0.0f, body, pair, 2, cfg);
        check(!o.ok, "no vault into a wall", o.ok ? 1.0 : 0.0);
    }

    std::printf("[the actual fence next to its post]\n");
    {
        VaultBox scene[2];
        sceneFence(scene);
        const VaultOffer o = findVault(Vec3(1.05f, 0, 14.20f), 0.0f, 0.0f, body, scene, 2, cfg);
        check(o.ok, "the plank is offered", o.ok ? 1.0 : 0.0);
        check(o.box == 0, "not the post", (double)o.box);
        check(o.kind == VaultKind::Vault, "plank is a vault", (double)o.kind);

        const VaultOffer atPost = findVault(Vec3(0.0f, 0, 13.85f), 0.0f, 0.0f,
                                            body, scene, 2, cfg);
        // The post is 1.60 m; 1.79 * 0.78 = 1.40, so the post itself is too
        // tall. The plank next to it may still win if we are close enough
        // to its face - standing dead on the post we want no climb or the plank.
        check(!atPost.ok || atPost.box == 0, "the post is not climbed",
              atPost.ok ? (double)atPost.box : -1.0);
    }

    std::printf("[a short body fails a tall lip]\n");
    {
        VaultBox rail = boxAt(0.0f, 0.68f, 2.0f, 1.0f, 0.68f, 0.06f); // 1.36 m
        const VaultOffer tall = findVault(Vec3(0, 0, 1.1f), 0.0f, 0.0f, 1.82f, &rail, 1, cfg);
        const VaultOffer shortB = findVault(Vec3(0, 0, 1.1f), 0.0f, 0.0f, 1.50f, &rail, 1, cfg);
        check(tall.ok, "1.82 m reaches 1.36 m", tall.ok ? 1.0 : 0.0);
        check(!shortB.ok, "1.50 m does not", shortB.ok ? 1.0 : 0.0);
    }

    std::printf("[the move itself]\n");
    {
        HumanRig rig;
        rig.build(1.79f);
        Pose pose;
        pose.init(rig.skel);

        VaultBox fence = boxAt(0.0f, 0.62f, 4.0f, 1.20f, 0.62f, 0.06f);
        Vault v;
        v.init(&rig);
        v.setBody(1.79f, 74.0f);
        const VaultOffer o = v.probe(Vec3(0, 0, 3.05f), 0.0f, 0.0f, &fence, 1);
        check(o.ok, "probe agrees with findVault", o.ok ? 1.0 : 0.0);
        check(v.begin(o, Vec3(0, 0, 3.05f), 0.0f), "begin takes a real offer", 1.0);
        check(v.active(), "active after begin", v.active() ? 1.0 : 0.0);
        check(!v.begin(o, Vec3(0, 0, 3.05f), 0.0f), "cannot stack a second climb", 0.0);

        float maxClear = -99.0f;
        float minFootY = 99.0f;
        bool finite = true;
        const float dt = 1.0f / 120.0f;
        for (int i = 0; i < 240 && v.active(); ++i) {
            v.update(dt, pose);
            maxClear = std::max(maxClear, v.lipClearance());
            if ((int)pose.worldPos.size() > rig.head)
                finite = finite && finite3(pose.worldPos[rig.head]);
            minFootY = std::min(minFootY, v.feet().y);
        }
        check(!v.active(), "the move ends", v.active() ? 1.0 : 0.0);
        check(v.consumeFinished(), "finished pulses once", 1.0);
        check(!v.consumeFinished(), "and then clears", 0.0);
        check(v.feet().z > fence.center.z + 0.20f, "feet finished on the far side, z",
              v.feet().z);
        check(std::fabs(v.feet().x) < 0.35f, "and did not slide off the plank, x",
              v.feet().x);
        check(maxClear > -0.05f, "pelvis cleared the lip, m above", maxClear);
        check(minFootY > -0.01f, "published feet stayed on the ground plane, y", minFootY);
        check(finite, "the pose stayed finite", finite ? 1.0 : 0.0);

        Vault empty;
        empty.init(&rig);
        VaultOffer no;
        check(!empty.begin(no, Vec3(), 0.0f), "begin rejects an empty offer", 0.0);
    }

    std::printf("[taller costs more time]\n");
    {
        HumanRig rig;
        rig.build();
        Pose pose;
        pose.init(rig.skel);

        VaultBox low  = boxAt(0.0f, 0.16f, 2.0f, 0.30f, 0.16f, 0.30f);
        VaultBox high = boxAt(0.0f, 0.55f, 2.0f, 0.55f, 0.55f, 0.55f);

        auto duration = [&](const VaultBox& b) {
            Vault v;
            v.init(&rig);
            v.setBody(1.79f);
            const VaultOffer o = v.probe(Vec3(0, 0, 1.05f), 0.0f, 0.0f, &b, 1);
            if (!o.ok) return -1.0f;
            v.begin(o, Vec3(0, 0, 1.05f), 0.0f);
            const float dt = 1.0f / 120.0f;
            float t = 0.0f;
            while (v.active() && t < 4.0f) { v.update(dt, pose); t += dt; }
            return t;
        };
        const float tStep = duration(low);
        const float tMant = duration(high);
        check(tStep > 0.25f && tStep < 0.90f, "a step is under a second, s", tStep);
        check(tMant > tStep + 0.20f, "a mantle takes longer than a step, s", tMant);
    }

    std::printf("[roof is ignored]\n");
    {
        VaultBox roof = boxAt(0.0f, 3.2f, 2.0f, 2.0f, 0.15f, 2.0f);
        check(!findVault(Vec3(0, 0, 0.5f), 0.0f, 0.0f, body, &roof, 1, cfg).ok,
              "a roof you walk under is not a vault", roof.center.y);
    }

    std::printf("[far side is its own ground]\n");
    {
        auto dropY = [](void*, float, float z) -> float {
            return (z > 4.15f) ? -0.70f : 0.0f;
        };
        VaultBox fence = boxAt(0.0f, 0.62f, 4.0f, 1.20f, 0.62f, 0.06f);
        const VaultOffer o = findVault(Vec3(0, 0, 3.0f), 0.0f, 0.0f, body,
                                       &fence, 1, cfg, dropY, nullptr);
        check(o.ok, "a fence on a drop is still a vault", o.ok ? 1.0 : 0.0);
        check(o.approach.y > -0.05f, "approach stays on this bank, m", o.approach.y);
        check(o.land.y < -0.55f, "land is the far bank, m", o.land.y);
    }

    std::printf("[the path keeps a leftover]\n");
    {
        HumanRig rig;
        rig.build(1.79f);
        Pose pose;
        pose.init(rig.skel);
        VaultBox fence = boxAt(0.0f, 0.62f, 4.0f, 1.20f, 0.62f, 0.06f);
        Vault v;
        v.init(&rig);
        v.setBody(1.79f, 74.0f);
        const VaultOffer o = v.probe(Vec3(0, 0, 3.05f), 0.0f, 0.0f, &fence, 1);
        check(v.begin(o, Vec3(0, 0, 3.05f), 0.0f), "begin for leftover", 1.0);
        check(v.leftoverVel().z > 1.10f && v.leftoverVel().z < 3.20f,
              "leftover is the path speed, m/s", v.leftoverVel().z);
        check(std::fabs(v.leftoverVel().x) < 0.15f, "and along the vault, x",
              v.leftoverVel().x);
        const float dt = 1.0f / 120.0f;
        while (v.active()) v.update(dt, pose);
        check(v.consumeFinished(), "finished still pulses", 1.0);
        check(v.leftoverVel().z > 1.10f, "leftover survives the landing, m/s",
              v.leftoverVel().z);
    }

    std::printf("[the landing is a drop the legs have to catch]\n");
    {
        HumanRig rig;
        rig.build(1.79f);
        VaultBox crate = boxAt(0.0f, 0.16f, 2.0f, 0.30f, 0.16f, 0.30f);
        VaultBox fence = boxAt(0.0f, 0.62f, 4.0f, 1.20f, 0.62f, 0.06f);
        VaultBox cube  = boxAt(0.0f, 0.55f, 2.0f, 0.55f, 0.55f, 0.55f);

        auto landOf = [&](const VaultBox& b, float z0) {
            Vault v;
            v.init(&rig);
            v.setBody(1.79f, 74.0f);
            const VaultOffer o = v.probe(Vec3(0, 0, z0), 0.0f, 0.0f, &b, 1);
            v.begin(o, Vec3(0, 0, z0), 0.0f);
            return v;
        };

        Vault step = landOf(crate, 1.05f);
        check(step.kind() == VaultKind::Step, "low crate is a step",
              (double)step.kind());
        check(step.landing().effective < 0.20f, "a step-over is a plant, m",
              step.landing().effective);
        check(!step.shouldTrip(1.0f, 0.0f), "dry shoes catch a step",
              step.shouldTrip(1.0f, 0.0f) ? 1.0 : 0.0);
        check(!step.shouldTrip(0.40f, 0.0f), "and wet ones still do",
              step.shouldTrip(0.40f, 0.0f) ? 1.0 : 0.0);

        Vault rail = landOf(fence, 3.05f);
        check(rail.kind() == VaultKind::Vault, "the plank is a vault",
              (double)rail.kind());
        check(rail.landing().effective > 0.40f && rail.landing().effective < 0.75f,
              "hands take most of the lip, m", rail.landing().effective);
        check(rail.shouldTrip(0.40f, 0.0f), "wet soles do not catch a vault",
              rail.shouldTrip(0.40f, 0.0f) ? 1.0 : 0.0);
        check(rail.tripStrength(0.40f, 0.0f) > 0.30f, "and it is a real trip",
              rail.tripStrength(0.40f, 0.0f));

        Vault mant = landOf(cube, 1.05f);
        check(mant.kind() == VaultKind::Mantle, "the cube is a mantle",
              (double)mant.kind());
        check(mant.shouldTrip(1.0f, 0.0f), "coming off a knee onto the far side trips",
              mant.shouldTrip(1.0f, 0.0f) ? 1.0 : 0.0);

        auto dropY = [](void*, float, float z) -> float {
            return (z > 4.15f) ? -0.70f : 0.0f;
        };
        Vault dropV;
        dropV.init(&rig);
        dropV.setBody(1.79f, 74.0f);
        const VaultOffer dropO = dropV.probe(Vec3(0, 0, 3.05f), 0.0f, 0.0f,
                                             &fence, 1, dropY, nullptr);
        dropV.begin(dropO, Vec3(0, 0, 3.05f), 0.0f);
        check(dropV.landing().bank > 0.55f, "the far bank is a real drop, m",
              dropV.landing().bank);
        check(dropV.landing().effective > rail.landing().effective + 0.20f,
              "and the legs have more to catch than the flat vault, m",
              dropV.landing().effective - rail.landing().effective);
        check(dropV.shouldTrip(1.0f, 0.0f), "dry shoes still lose that bank",
              dropV.shouldTrip(1.0f, 0.0f) ? 1.0 : 0.0);
        check(-dropV.landing().landVy > 3.80f, "impact is a landing, m/s",
              -dropV.landing().landVy);
    }

    std::printf("[a moving crate takes the climb with it]\n");
    {
        HumanRig rig;
        rig.build(1.79f);
        VaultBox crate = boxAt(0.0f, 0.40f, 2.0f, 0.40f, 0.40f, 0.40f);
        Vault v;
        v.init(&rig);
        v.setBody(1.79f, 74.0f);
        const VaultOffer o = v.probe(Vec3(0, 0, 1.05f), 0.0f, 0.0f, &crate, 1);
        check(v.begin(o, Vec3(0, 0, 1.05f), 0.0f), "begin on the crate",
              o.ok ? 1.0 : 0.0);
        const Vec3 lip0 = v.offer().lip;
        const Vec3 feet0 = v.feet();
        const Vec3 land0 = v.offer().land;
        v.carry(Vec3(0.80f, 0.0f, 0.20f));
        check(std::fabs(v.offer().lip.x - lip0.x - 0.80f) < 1.0e-4f,
              "the lip rode the shove, m", v.offer().lip.x - lip0.x);
        check(std::fabs(v.offer().lip.z - lip0.z - 0.20f) < 1.0e-4f,
              "along the shove, m", v.offer().lip.z - lip0.z);
        check(std::fabs(v.feet().x - feet0.x - 0.80f) < 1.0e-4f,
              "and the body stayed on the path, m", v.feet().x - feet0.x);
        check(std::fabs(v.offer().land.z - land0.z - 0.20f) < 1.0e-4f,
              "the far mark moved with it, m", v.offer().land.z - land0.z);
        v.carry(Vec3());
        check(std::fabs(v.offer().lip.x - lip0.x - 0.80f) < 1.0e-4f,
              "a zero carry is a no-op, m", v.offer().lip.x - lip0.x);
    }

    std::printf("[the far side can be a crate lid]\n");
    {
        HumanRig rig;
        rig.build(1.79f);
        VaultBox fence = boxAt(0.0f, 0.62f, 4.0f, 1.20f, 0.62f, 0.06f);
        auto lidY = [](void*, float x, float z) -> float {
            if (std::fabs(x) < 0.70f && z > 4.25f && z < 5.50f) return 0.80f;
            return 0.0f;
        };
        Vault v;
        v.init(&rig);
        v.setBody(1.79f, 74.0f);
        const VaultOffer o = v.probe(Vec3(0, 0, 3.05f), 0.0f, 0.0f,
                                     &fence, 1, lidY, nullptr);
        check(o.ok, "the plank is still a vault", o.ok ? 1.0 : 0.0);
        check(o.land.y > 0.70f && o.land.y < 0.90f,
              "land is the crate, m", o.land.y);
        check(o.approach.y < 0.05f, "this side is still the yard, m", o.approach.y);
        v.begin(o, Vec3(0, 0, 3.05f), 0.0f);
        check(v.landing().bank < 0.05f, "no drop onto a lid, m", v.landing().bank);
    }

    std::printf("\n%s (%d failures)\n", g_fail ? "FAILED" : "all good", g_fail);
    return g_fail ? 1 : 0;
}
