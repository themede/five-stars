// =============================================================================
//  crowd_collision.cpp - headless checks for the body collision pass.
//
//  The steering in Crowd::think() is good enough that bodies rarely touch while
//  the demo runs, which means the resolve() path would otherwise go untested.
//  These cases drive it directly.
//
//  Build (from the repo root, inside a VS x64 developer prompt):
//      cl /nologo /std:c++17 /EHsc /O2 tests\crowd_collision.cpp ^
//         src\game\Crowd.cpp src\touch\BodyContact.cpp src\touch\Brush.cpp src\touch\Fist.cpp src\body\HitReact.cpp src\anim\BodyPlan.cpp src\touch\Underfoot.cpp src\touch\BodyShape.cpp src\body\BodyTypes.cpp src\game\CarContact.cpp src\game\Character.cpp ^
//         src\game\Physique.cpp src\anim\Locomotion.cpp src\anim\Skeleton.cpp ^
//         src\anim\Knockdown.cpp src\anim\Melee.cpp ^
//         src\game\Pedestrian.cpp src\world\Sidewalks.cpp src\world\Roads.cpp ^
//         src\damage\Wound.cpp src\world\Ground.cpp src\world\Water.cpp ^
//         /Fobuild\tobj\ /Fe:build\crowd_collision.exe
// =============================================================================
#include <cstdio>
#include <cmath>
#include <vector>
#include "../src/game/Crowd.h"

using namespace pm;

static int g_failures = 0;

static void check(bool ok, const char* what, double got, double want) {
    if (ok) {
        std::printf("  ok    %-46s (%.4f vs %.4f)\n", what, got, want);
    } else {
        std::printf("  FAIL  %-46s (%.4f vs %.4f)\n", what, got, want);
        ++g_failures;
    }
}

// Smallest gap between any two bodies, negative when they overlap.
static float minSeparation(Crowd& c) {
    float worst = 1e9f;
    for (int i = 0; i < c.count(); ++i)
        for (int j = i + 1; j < c.count(); ++j) {
            float d = lengthXZ(c.actor(i).pos() - c.actor(j).pos());
            worst = std::min(worst, d - (c.actor(i).radius + c.actor(j).radius));
        }
    return worst;
}

int main() {
    HumanRig rig;
    rig.build();

    std::printf("rig: %d bones, leg reach %.3f m\n\n", rig.skel.count(), rig.legReach);

    // ---- 1. a pile of bodies must separate --------------------------------
    {
        std::printf("[1] eight bodies spawned on the same spot\n");
        Crowd crowd;
        crowd.init(&rig, 8, 12345u, 20.0f);
        for (int i = 0; i < crowd.count(); ++i)
            crowd.actor(i).ctrl.teleport(Vec3(0, 0, 0));

        Character player;
        player.init(Vec3(0, 0, 0), 0.0f);

        float before = minSeparation(crowd);
        for (int step = 0; step < 120; ++step)      // 2 s at 60 Hz
            crowd.resolve(player, 0.32f, 1.0f / 60.0f);
        float after = minSeparation(crowd);

        check(before < 0.0f, "start overlapping", before, 0.0);
        check(after > -0.001f, "no overlap left after 2 s", after, 0.0);
    }

    // ---- 2. mass ratio: the heavier body wins -------------------------------
    //
    // Nobody is given a privileged mass any more - the player used to weigh
    // three people so that they could shoulder a crowd aside, and now they
    // weigh whatever they weigh. So this is the check that a contact is
    // settled by the two weights and by nothing else.
    {
        std::printf("[2] a heavy body walks into a light one\n");
        Crowd crowd;
        crowd.init(&rig, 1, 777u, 20.0f);
        Actor& npc = crowd.actor(0);
        npc.phys = makePhysique(1.62f, -0.6f);          // small and slight
        npc.radius = npc.phys.radius();
        npc.ctrl.teleport(Vec3(0.20f, 0, 0));

        Character player;
        player.init(Vec3(0, 0, 0), 0.0f);
        player.applyPhysique(makePhysique(1.92f, 0.9f)); // big and heavy

        Vec3 npcBefore = npc.pos();
        Vec3 plrBefore = player.state().pos;
        crowd.resolve(player, 0.32f, 1.0f / 60.0f);

        float npcMoved = lengthXZ(npc.pos() - npcBefore);
        float plrMoved = lengthXZ(player.state().pos - plrBefore);
        float gap = lengthXZ(npc.pos() - player.state().pos)
                  - (npc.radius + 0.32f);

        std::printf("      %.0f kg into %.0f kg\n", player.mass(), npc.mass());
        check(gap > -0.001f, "separated in a single step", gap, 0.0);
        // The split is exactly the inverse mass ratio, which for these two
        // bodies is a bit under two to one.
        check(npcMoved > plrMoved * 1.6f, "the light one yields more",
              npcMoved / std::max(plrMoved, 1e-5f), 1.6);
        check(crowd.contacts() > 0, "contact was counted", crowd.contacts(), 1.0);
    }

    // ---- 2b. two of the same weight share it evenly ------------------------
    {
        std::printf("[2b] two identical bodies meet\n");
        Crowd crowd;
        crowd.init(&rig, 1, 4242u, 20.0f);
        Actor& npc = crowd.actor(0);
        npc.phys = makePhysique(1.79f, 0.0f);
        npc.radius = npc.phys.radius();
        npc.ctrl.teleport(Vec3(0.20f, 0, 0));

        Character player;
        player.init(Vec3(0, 0, 0), 0.0f);
        player.applyPhysique(makePhysique(1.79f, 0.0f));

        Vec3 npcBefore = npc.pos();
        Vec3 plrBefore = player.state().pos;
        crowd.resolve(player, 0.32f, 1.0f / 60.0f);

        float npcMoved = lengthXZ(npc.pos() - npcBefore);
        float plrMoved = lengthXZ(player.state().pos - plrBefore);
        check(std::fabs(npcMoved - plrMoved) < 0.002f, "neither one gives way",
              npcMoved - plrMoved, 0.0);
    }

    // ---- 3. world blocks ---------------------------------------------------
    {
        std::printf("[3] player pushed into a wall\n");
        std::vector<Obstacle> obs;
        obs.push_back(Obstacle{ Vec3(0, 1.0f, 3.0f), Vec3(2.0f, 1.0f, 0.4f) });  // solid
        obs.push_back(Obstacle{ Vec3(0, 1.9f, -3.0f), Vec3(2.0f, 0.15f, 2.0f) }); // roof

        check(obs[0].blocksBody(), "wall is solid", obs[0].blocksBody() ? 1 : 0, 1);
        check(!obs[1].blocksBody(), "high roof is walk-through",
              obs[1].blocksBody() ? 1 : 0, 0);

        Crowd crowd;
        crowd.init(&rig, 0, 5u, 20.0f);
        crowd.setObstacles(&obs);

        // Standing inside the wall, still driving forwards into it.
        Character player;
        player.init(Vec3(0, 0, 2.9f), 0.0f);
        player.addImpulse(Vec3(0, 0, 3.0f));

        crowd.resolve(player, 0.32f, 1.0f / 60.0f);

        float edge = 3.0f - 0.4f;                       // near face of the wall
        float clearance = edge - player.state().pos.z - 0.32f;
        check(clearance > -0.001f, "pushed clear of the near face", clearance, 0.0);
        check(player.state().velocity.z <= 0.001f, "velocity into the wall cancelled",
              player.state().velocity.z, 0.0);

        // Walking under the roof must not displace anyone.
        Character walker;
        walker.init(Vec3(0, 0, -3.0f), 0.0f);
        crowd.resolve(walker, 0.32f, 1.0f / 60.0f);
        check(lengthXZ(walker.state().pos - Vec3(0, 0, -3.0f)) < 1e-5f,
              "roof does not block the body", lengthXZ(walker.state().pos - Vec3(0, 0, -3.0f)), 0.0);
    }

    // ---- 4. a crowd left alone stays sane ---------------------------------
    {
        std::printf("[4] 16 bodies steering for 30 s\n");
        std::vector<Obstacle> obs;
        obs.push_back(Obstacle{ Vec3(4, 1.0f, 0), Vec3(1.0f, 1.0f, 1.0f) });

        Crowd crowd;
        crowd.init(&rig, 16, 99u, 14.0f);               // tight area, forces contact
        crowd.setObstacles(&obs);

        Character player;
        player.init(Vec3(0, 0, 0), 0.0f);

        float worstOverlap = 0.0f;
        float furthest = 0.0f;
        int totalContacts = 0;
        const float dt = 1.0f / 60.0f;

        for (int step = 0; step < 1800; ++step) {
            crowd.think(dt, player.state().pos, 0.32f);
            crowd.resolve(player, 0.32f, dt);
            totalContacts += crowd.contacts();
            worstOverlap = std::min(worstOverlap, minSeparation(crowd));
            for (int i = 0; i < crowd.count(); ++i)
                furthest = std::max(furthest, lengthXZ(crowd.actor(i).pos()));
        }

        check(totalContacts > 0, "bodies actually collided", totalContacts, 1.0);
        check(worstOverlap > -0.06f, "overlap never got deep", worstOverlap, -0.06);
        check(furthest < 14.0f + 6.0f, "nobody escaped the area", furthest, 20.0);
    }

    // ---- 5. a wall slam is a stagger, a walk into it is not ---------------
    {
        std::printf("[5] sprinting into a wall vs walking into it\n");
        std::vector<Obstacle> obs;
        obs.push_back(Obstacle{ Vec3(0, 1.0f, 3.0f), Vec3(2.0f, 1.0f, 0.4f) });

        Crowd crowd;
        crowd.init(&rig, 0, 5u, 20.0f);
        crowd.setObstacles(&obs);

        Character runner;
        runner.init(Vec3(0, 0, 2.85f), 0.0f);
        runner.setVelocity(Vec3(0, 0, 5.4f));
        Knockdown runFall;
        runFall.init(&rig);
        runFall.setBody(runner.physique());
        crowd.resolve(runner, 0.32f, 1.0f / 60.0f, &runFall);
        check(runFall.staggering() || runFall.active(),
              "a sprint into a wall is a stagger",
              runFall.active() ? 1.0 : 0.0, 1.0);

        Character walker;
        walker.init(Vec3(0, 0, 2.85f), 0.0f);
        walker.setVelocity(Vec3(0, 0, 1.2f));
        Knockdown walkFall;
        walkFall.init(&rig);
        walkFall.setBody(walker.physique());
        crowd.resolve(walker, 0.32f, 1.0f / 60.0f, &walkFall);
        check(!walkFall.active(), "a walk into a wall is just a stop",
              walkFall.active() ? 1.0 : 0.0, 0.0);
        check(walker.state().velocity.z <= 0.001f, "and the inward speed is gone",
              walker.state().velocity.z, 0.0);
    }

    // ---- 6. an NPC sprinting into the player is a hit ---------------------
    {
        std::printf("[6] somebody runs into the player\n");
        Crowd crowd;
        crowd.init(&rig, 1, 9u, 20.0f);
        Actor& npc = crowd.actor(0);
        npc.ctrl.teleport(Vec3(0, 0, 0));
        npc.ctrl.setVelocity(Vec3(0, 0, 5.8f));
        npc.ctrl.setYaw(0.0f);

        Character player;
        player.init(Vec3(0, 0, 0.50f), 0.0f);
        Knockdown playerFall;
        playerFall.init(&rig);
        playerFall.setBody(player.physique());

        crowd.resolve(player, 0.32f, 1.0f / 60.0f, &playerFall);
        check(playerFall.staggering() || playerFall.active(),
              "the player has to fight for their feet",
              playerFall.active() ? 1.0 : 0.0, 1.0);
    }

    // ---- 7. a round is a stagger, not just a flinch -----------------------
    {
        std::printf("[7] a rifle round in the chest\n");
        Crowd crowd;
        crowd.init(&rig, 1, 11u, 20.0f);
        Actor& npc = crowd.actor(0);
        npc.phys = makePhysique(1.75f, 0.0f);
        npc.fall.setBody(npc.phys);
        npc.ctrl.teleport(Vec3(0, 0, 0));
        npc.ctrl.setVelocity(Vec3());

        crowd.applyHit(npc.entity, Vec3(0, 0, -2.0f), 33.0f, Vec3(0, 0, 22.0f));
        check(npc.health < 80.0f, "the round took health", npc.health, 67.0);
        check(npc.fall.staggering() || npc.fall.active(),
              "and the feet have to run",
              npc.fall.active() ? 1.0 : 0.0, 1.0);
        check(npc.fleeTimer > 0.0f, "they want to be somewhere else",
              npc.fleeTimer, 4.5);
    }

    // ---- 8. a walk or a jog is a shoulder, a run is a tackle ---------------
    // Bodies meet where their skins do and src/touch/Brush answers for it, so
    // both people need a pose and the whole frame has to run.
    {
        std::printf("[8] walking, jogging and running into somebody\n");
        const struct { const char* n; int gait; } G[] = { { "walk", 0 }, { "jog", 1 }, { "run", 2 } };
        for (const auto& g : G) {
            const float dt = 1.0f / 60.0f;
            Crowd crowd;
            crowd.init(&rig, 1, 13u, 20.0f);
            Actor& npc = crowd.actor(0);
            npc.ctrl.teleport(Vec3(0.25f, 0, 3.5f));
            npc.ctrl.setVelocity(Vec3());
            npc.ctrl.setYaw(PI);

            const Physique body = makePhysique(1.79f, 0.0f);
            HumanRig mine; mine.build(body.height);
            Character me; me.init(Vec3(), 0.0f); me.applyPhysique(body);
            Locomotion loco; loco.init(&mine); loco.reset(me.state());
            Knockdown fall; fall.init(&mine, 3u); fall.setBody(body);
            Brush brush; brush.init(&mine);
            Pose pose; pose.init(mine.skel);

            float bumped = 0.0f, turned = 0.0f, pace = 0.0f;
            bool fell = false, down = false;
            for (int i = 0; i < 240; ++i) {
                me.update(Vec3(0, 0, 1), g.gait, dt);
                if (!fall.active()) me.addImpulse(brush.push(dt, me.state().velocity));
                npc.ctrl.update(Vec3(), 1, dt);
                npc.ctrl.addImpulse(npc.brush.push(dt, npc.ctrl.state().velocity));
                if (bumped <= 0.0f) pace = std::max(pace, lengthXZ(me.state().velocity));
                crowd.resolve(me, body.radius(), dt, &fall);
                if (fall.active()) fall.update(dt, me, pose);
                else loco.update(me.state(), dt, pose);
                crowd.animate(dt);
                const BrushBody b{ &brush, &mine, &pose, me.state().velocity,
                                   Vec3(0, 0, 1) * pace, me.mass(), fall.active() };
                crowd.touch(dt, &b);
                bumped = std::max(bumped, npc.brush.bumped());
                turned = std::max(turned, std::fabs(npc.brush.turn()));
                fell = fell || npc.fall.active();
                down = down || npc.fall.grounded() || npc.fall.phase() == FallPhase::Falling;
            }
            std::printf("  %s, %.1f m/s\n", g.n, pace);
            if (g.gait < 2) {
                check(bumped > 0.20f, "it is felt as a shoulder, m/s", bumped, 0.20);
                check(turned > 0.10f, "which gives way, rad", turned, 0.10);
                // A step or two for the balance, docs/touch/bump.md; not the floor.
                check(!down && !fall.active(), "but nobody goes down over it",
                      down ? 1.0 : 0.0, 0.0);
            } else {
                check(fell, "that one takes them off their feet", fell ? 1.0 : 0.0, 1.0);
            }
        }
    }

    // ---- 9. the eyes find the person in front -----------------------------
    {
        std::printf("[9] attention picks the body in front\n");
        Crowd crowd;
        crowd.init(&rig, 2, 17u, 20.0f);
        crowd.actor(0).ctrl.teleport(Vec3(0, 0, 2.40f));
        crowd.actor(1).ctrl.teleport(Vec3(4.0f, 0, 0));
        Vec3 dir;
        const bool saw = crowd.attention(Vec3(0, 0, 0), 0.0f, 5.20f, dir);
        check(saw, "someone is in front", saw ? 1.0 : 0.0, 1.0);
        check(dir.z > 0.55f, "and the look is toward them, z", dir.z, 0.55);
        Vec3 none;
        const bool empty = crowd.attention(Vec3(0, 0, 0), PI, 5.20f, none);
        check(!empty, "nobody behind the shoulders counts", empty ? 1.0 : 0.0, 0.0);
    }

    std::printf("\n%s (%d failure%s)\n", g_failures ? "FAILED" : "PASSED",
                g_failures, g_failures == 1 ? "" : "s");
    return g_failures ? 1 : 0;
}
