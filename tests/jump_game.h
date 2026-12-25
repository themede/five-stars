// =============================================================================
//  jump_game.h - one frame of main.cpp on foot, without the city: ground, vault,
//  jumper, controller, landing, pose. Shared by jump_feel, jump_land, jump_sheet.
// =============================================================================
#pragma once
#include <cmath>
#include <functional>
#include <vector>
#include "../src/anim/HeroMotion.h"
#include "../src/anim/Vault.h"
#include "../src/anim/Locomotion.h"
#include "../src/anim/Knockdown.h"
#include "../src/body/AirBody.h"
#include "../src/game/Jumper.h"

using namespace pm;

using HeightF = std::function<float(float, float)>;
static float heightCb(void* u, float x, float z) { return (*static_cast<HeightF*>(u))(x, z); }

struct Move { Vec3 dir; int gait = 0; bool jump = false; };

// ---------------------------------------------------------------------------
//  One frame of main.cpp, without the city.
// ---------------------------------------------------------------------------
struct Game {
    HumanRig rig;
    Physique phys = makePhysique(1.79f, 0.0f);
    Character hero;
    Locomotion loco;
    Jumper jumper;
    HeroMotion motion;
    AirBody air;
    bool newAir = true;              // false: the game as it was before AirBody
    AirLanding landed = AirLanding::Knees;
    float landVy = 0.0f;             // of the last landing, m/s down
    int rolls = 0, onHands = 0;
    Vault vault;
    Knockdown fall;
    Pose pose;
    HeightF ground = [](float, float) { return 0.0f; };
    std::vector<VaultBox> boxes;
    // The ground, and on a box its top, as StandOn has it in the game.
    HeightF floor;
    bool onTop = false;
    float topAt(const Vec3& p, float wide) const {
        float y = -1.0e9f;
        for (const VaultBox& b : boxes) {
            const float dx = std::max(std::fabs(p.x - b.center.x) - b.half.x, 0.0f), dz = std::max(std::fabs(p.z - b.center.z) - b.half.z, 0.0f);
            const float top = b.center.y + b.half.y;
            if (dx * dx + dz * dz <= wide * wide && p.y >= top - 0.13f) y = std::max(y, top);
        }
        return y;
    }
    VaultOffer offer;
    float traction = 1.0f, limp = 0.0f;

    int trips = 0, slips = 0, snags = 0, vaults = 0;
    float t = 0;

    void init(const Vec3& at, float yaw) {
        floor = [this](float x, float z) {
            const float h = ground(x, z), top = topAt(Vec3(x, hero.state().pos.y + 0.29f, z), 0.0f);
            return onTop || top < h + 0.36f ? std::max(h, top) : h;
        };
        rig.build(phys.height);
        pose.init(rig.skel);
        hero.init(at, yaw);
        hero.applyPhysique(phys);
        hero.setGroundHeight(ground(at.x, at.z));
        loco.init(&rig);
        loco.setHeightQuery(heightCb, &floor);
        loco.reset(hero.state());
        loco.cfg.snagSpeed = 1.0e3f;
        jumper.init(); jumper.setBody(phys);
        jumper.cfg.windup = newAir ? AirConfig().windup : 0.07f;
        motion.init(&rig, &loco);
        motion.setHeightQuery(heightCb, &floor);
        vault.init(&rig); vault.setBody(phys);
        air.init(&rig, phys);
        air.setHeightQuery(heightCb, &floor);
        fall.init(&rig);
        fall.setHeightQuery(heightCb, &ground);
    }

    Vec3 normalAt(float x, float z) const {
        const float e = 0.35f;
        return normalize(Vec3(ground(x - e, z) - ground(x + e, z), 2 * e, ground(x, z - e) - ground(x, z + e)));
    }

    void tripNow(float s) { if (!fall.active()) { fall.trip(hero, s); if (fall.active()) ++trips; } }

    void step(const Move& mIn, float dt) {
        Move m = mIn;
        t += dt;
        const Vec3 at = hero.state().pos;
        hero.setTraction(traction);
        hero.setGroundNormal(normalAt(at.x, at.z));
        hero.setMedium(1, 1, 1);
        hero.setFloating(false, 0);
        {
            // Off a thing as low as a stair he keeps the height until his side is clear of it.
            const float under = ground(at.x, at.z);
            float y = topAt(at, 0.0f);
            if (y < under && !jumper.airborne() && at.y > under + 0.02f && at.y < under + 0.36f) y = topAt(at, 0.30f);
            onTop = y > under;
            hero.setGroundHeight(onTop ? y : under);
        }

        offer = vault.active() ? vault.offer()
              : vault.probe(hero.state().pos, hero.state().yaw, hero.groundHeight(),
                            boxes.empty() ? nullptr : boxes.data(), (int)boxes.size(), heightCb, &ground, hero.state().speed);
        if (m.jump && offer.ok && !vault.active() && !fall.active() && !jumper.airborne())
            if (vault.begin(offer, hero.state().pos, hero.state().yaw, hero.state().speed)) ++vaults;
        if (fall.active() && vault.active()) vault.reset();
        if (vault.active() || air.owns()) jumper.cancel(nullptr);
        else if (fall.active()) jumper.cancel(&hero);
        else {
            JumpInput ji;
            ji.pressed = m.jump && !offer.ok;
            jumper.update(dt, hero, ji);
            if (jumper.state().landed && !jumper.airborne()) hero.absorbLand(jumper.landingEffort(-jumper.state().landVy));
        }
        const bool asked = lengthSq(m.dir) > 0.01f;
        if (vault.active() || air.owns()) { m.dir = Vec3(); m.gait = 0; }
        hero.update(m.dir, m.gait, dt);
        if (!vault.active() && !air.owns()) collide(dt);

        if (jumper.state().landed) {
            const float vy = landVy = -jumper.state().landVy;
            landed = air.choose(vy, hero.state().speed, limp);
            if (newAir && landed != AirLanding::Knees) {
                air.setBoxes(boxes.data(), (int)boxes.size());
                if (!air.begin(landed, hero.state(), vy, pose) && landed == AirLanding::Roll &&
                    air.begin(AirLanding::Hands, hero.state(), vy, pose)) landed = AirLanding::Hands;
                if (air.owns()) ++(landed == AirLanding::Roll ? rolls : onHands);
            }
            const float hold = jumper.giveWay(hero.traction(), limp, hero.state().speed, jumper.jumped());
            if (newAir && landed == AirLanding::Fall) {
                // From high up there is no losing the balance first: he goes down at once.
                const Vec3 face(std::sin(hero.state().yaw), 0, std::cos(hero.state().yaw));
                if (!fall.active()) { fall.knock(hero, face * std::min(0.45f * vy, 5.0f), 0.8f * phys.height); if (fall.active()) ++trips; }
            } else if (newAir) {
                if (!air.owns() && vy > hold) { air.slip(0.5f + (vy - hold) / 3.0f); hero.absorbLand(2.60f); ++slips; }
            } else if (vy > hold) tripNow(clampf(0.28f + (vy - hold) / 2.40f, 0.28f, 1.15f));
        }

        const bool owned = vault.active();
        if (owned) {
            vault.update(dt, pose);
            hero.setGroundHeight(vault.feet().y);
            hero.teleport(vault.feet());
            hero.setYaw(vault.yaw());
            if (vault.consumeFinished()) {
                hero.setVelocity(vault.leftoverVel());
                const float vy = -vault.landing().landVy;
                hero.absorbLand(jumper.landingEffort(vy));
                if (vy > jumper.giveWay(hero.traction(), limp, hero.state().speed)) {
                    air.slip(vault.tripStrength(hero.traction(), limp)); hero.absorbLand(2.60f); ++slips;      // he catches it
                }
            } else hero.setVelocity(Vec3());
        }

        const bool path = air.owns();
        if (path) {
            air.update(dt, pose, asked);
            hero.setGroundHeight(air.feet().y);
            hero.teleport(air.feet());
            hero.setYaw(air.yaw());
            hero.setVelocity(air.velocity());
        }
        const CharacterState& cs = hero.state();
        loco.setGroundY(motion.floorUnder(cs, owned ? vault.floorY() : hero.groundHeight(), !jumper.airborne() && !owned && !path && !fall.active(), dt));
        if (fall.active()) {
            fall.update(dt, hero, pose);
            motion.forget();
            if (!fall.active()) { loco.reset(hero.state()); loco.absorbLand(hero.recover()); }
        } else if (owned) {
            motion.finish(MoveMode::Vault, cs, 0, dt, pose);
            if (!vault.active()) { motion.land(cs, vault.lead(), 0.0f); loco.absorbLand(hero.recover()); }
        } else if (path) {
            motion.finish(air.rolling() || landed == AirLanding::Roll ? MoveMode::Air : MoveMode::Vault, cs, 0, dt, pose);
            if (!air.owns()) motion.land(cs, air.lead(), 0.0f);
        } else if (jumper.airborne()) {
            motion.air(jumper.state(), cs, dt, pose);
            if (newAir) air.air(jumper.state(), cs, motion.lead(), 1.0f, dt, pose);
            motion.finish(MoveMode::Air, cs, 0, dt, pose);
        } else {
            if (jumper.state().landed) { motion.land(cs, motion.lead(), dt); loco.absorbLand(hero.recover()); }
            loco.update(cs, dt, pose);
            if (newAir) air.ground(jumper.state(), cs, dt, pose);
            motion.finish(MoveMode::Gait, cs, newAir ? AirBody::dip(jumper.state()) : jumper.state().windup, dt, pose);
            Locomotion::Snag sn;
            while (loco.consumeSnag(sn)) { ++snags; tripNow(clampf(sn.rise / 0.22f, 0.35f, 1.15f)); }
        }
    }

    void collide(float dt) {
        const float r = 0.30f;
        for (const VaultBox& b : boxes) {
            const Vec3 p = hero.state().pos;
            if (p.y >= b.center.y + b.half.y - 0.12f) continue;
            const float cx = clampf(p.x, b.center.x - b.half.x, b.center.x + b.half.x);
            const float cz = clampf(p.z, b.center.z - b.half.z, b.center.z + b.half.z);
            const Vec3 d(p.x - cx, 0, p.z - cz);
            const float dist = lengthXZ(d);
            if (dist >= r || dist <= 1e-4f) continue;
            // Coming down beside it he is moved out, not put out in one frame.
            const bool beside = jumper.airborne() && p.y > b.center.y + b.half.y - 0.70f;
            hero.pushOut(d * ((beside ? std::min(r - dist, 2.4f * dt) : r - dist) / dist), d * (1.0f / dist));
        }
    }

    // Lowest point of a sole over the ground under it, m.
    float sole(int i) const {
        const Vec3 a = pose.worldPos[rig.foot[i]];
        const Quat q = pose.worldRot[rig.foot[i]];
        float low = 1e9f;
        const float zs[2] = { -0.055f * rig.scale, rig.plan.ballZ };
        for (float z : zs) {
            const Vec3 p = a + rotate(q, Vec3(0, -rig.ankleHeight, z));
            float d = p.y - ground(p.x, p.z);
            // Inside the corner of a step it is as deep as the way out, not as high as the step.
            if (d < 0) for (float o : { 0.01f, 0.02f, 0.03f, 0.04f, 0.06f, 0.08f })
                for (float s : { -o, o }) if (p.y >= ground(p.x, p.z + s)) d = std::max(d, -o);
            low = std::min(low, d);
        }
        return low;
    }
};
