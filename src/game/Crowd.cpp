#include "Crowd.h"
#include "../body/HitReact.h"
#include "CarContact.h"
#include "../damage/Wound.h"

namespace pm {

// Everything a punch needs to know about whoever is on the receiving end. The
// player is not in the crowd, so this is how the same code lands a fist on them
// and on an NPC without either being a special case.
struct Body {
    Character* ctrl = nullptr;
    Knockdown* fall = nullptr;
    Melee*     fists = nullptr;
    const Physique* phys = nullptr;
    float*     health = nullptr;
    BodyWounds* wounds = nullptr;
};


// How much of the momentum a punch carries turns into damage. Health is out of
// a hundred, so this is what says a good hook is a third of somebody and a jab
// is a tenth - the ratio between them comes from the physics, not from here.
static const float kDamagePerImpulse = 0.75f;

float Crowd::rnd01() {
    m_rng = m_rng * 1664525u + 1013904223u;
    return (float)((m_rng >> 8) & 0xFFFFFF) / 16777216.0f;
}
float Crowd::rndRange(float a, float b) { return a + (b - a) * rnd01(); }

Vec3 Crowd::pickGoal() {
    float a = rnd01() * TWO_PI;
    float r = std::sqrt(rnd01()) * areaRadius;     // uniform over the disc
    return Vec3(std::cos(a) * r, 0.0f, std::sin(a) * r);
}

Actor* Crowd::find(int entity) {
    for (Actor& a : m_actors) if (a.entity == entity) return &a;
    return nullptr;
}

void Crowd::setHeightQuery(Locomotion::HeightFn fn, void* user) {
    m_heightFn = fn;
    m_heightUser = user;
    for (Actor& a : m_actors) {
        a.loco.setHeightQuery(fn, user);
        a.fall.setHeightQuery(fn, user);
        plantOnGround(a);
    }
}

void Crowd::setLidQuery(Knockdown::HeightFn fn, void* user) {
    m_lidFn = fn;
    m_lidUser = user;
    for (Actor& a : m_actors)
        a.fall.setLidQuery(fn, user);
}

void Crowd::plantOnGround(Actor& a) {
    const Vec3 p = a.pos();
    if (m_ground) {
        const GroundSample s = m_ground->sample(p);
        float gy = s.height;
        Vec3 gn = s.normal;
        float sink = s.feel.sink;
        GroundFeel feel = s.feel;
        if (m_obs) {
            for (const Obstacle& o : *m_obs) {
                if (!o.blocksBody()) continue;
                const float top = o.center.y + o.half.y;
                if (top <= gy + 0.02f || (2.0f * o.half.y) >= 2.55f) continue;
                if (p.y < top - 0.42f) continue;   // a hop lands on it; a walk into the side does not
                if (std::fabs(p.x - o.center.x) > o.half.x - 0.04f) continue;
                if (std::fabs(p.z - o.center.z) > o.half.z - 0.04f) continue;
                gy = top;
                gn = Vec3(0, 1, 0);
                sink = 0.0f;
                // The top is the contact. The yard under the box is not.
                feel.sink = 0.0f;
                feel.slip = 0.0f;
                feel.stepMul = 1.0f;
                feel.traction = std::max(feel.traction, 1.0f);
            }
        }
        a.ctrl.setGroundHeight(gy);
        a.ctrl.setSink(sink);
        a.ctrl.setGroundNormal(gn);
        a.ctrl.setTraction(combinedTraction(m_weatherT, feel));
        a.loco.setGroundY(gy);
        a.loco.setFeel(feel);
        return;
    }
    if (!m_heightFn) return;
    const float y = m_heightFn(m_heightUser, p.x, p.z);
    a.ctrl.setGroundHeight(y);
    a.ctrl.setSink(0.0f);
    a.loco.setGroundY(y);
    const float eps = 0.35f;
    a.ctrl.setGroundNormal(heightFieldNormal(
        m_heightFn(m_heightUser, p.x - eps, p.z),
        m_heightFn(m_heightUser, p.x + eps, p.z),
        m_heightFn(m_heightUser, p.x, p.z - eps),
        m_heightFn(m_heightUser, p.x, p.z + eps), eps));
}

// ---------------------------------------------------------------------------
void Crowd::init(HumanRig* meshRig, int count, uint32_t seed, float radius) {
    m_rig = meshRig;
    m_rng = seed ? seed : 1u;
    areaRadius = radius;
    m_actors.clear();
    m_actors.resize(count);

    for (int i = 0; i < count; ++i) {
        Actor& a = m_actors[i];
        a.entity = i + 1;                          // 0 is the player
        a.meshVariant = i % 6;

        // One roll decides the whole body, and everything else is derived from
        // it: a rig at that height, a radius from that volume, speeds from
        // those legs, punches from that mass.
        a.phys = randomPhysique(m_rng);
        a.rig.build(a.phys.height);
        a.radius = a.phys.radius();

        a.ctrl.init(pickGoal(), rnd01() * TWO_PI - PI);
        a.ctrl.applyPhysique(a.phys);

        a.fall.init(&a.rig, seed + (uint32_t)i * 7919u);
        a.fall.setBody(a.phys);
        a.fall.setHeightQuery(m_heightFn, m_heightUser);
        a.fall.setLidQuery(m_lidFn, m_lidUser);
        a.baseStepSpeed = a.fall.cfg.stepSpeed;

        a.fists.init(&a.rig, seed + (uint32_t)i * 2749u + 17u);
        a.fists.setBody(a.phys);
        a.fists.cfg.clench = true;
        a.aim.rng = seed + (uint32_t)i * 6151u + 31u;
        a.react = std::make_shared<HitReact>();
        a.react->init(&a.rig, a.phys, seed + (uint32_t)i * 4099u + 5u);

        a.nerve = rnd01();
        a.speedMul = rndRange(0.92f, 1.08f);

        // How this one behaves on a pavement: in a hurry or not, careful with a
        // gap or not, waits for the green or does not. Rolled here even when
        // there is no town, so that giving them one later costs nothing - and
        // rolled off a stream of its own, so that adding a pavement brain does
        // not quietly deal everybody a different body.
        uint32_t pedSeed = seed + (uint32_t)i * 40503u + 991u;
        pedestrianRoll(a.ped, pedSeed);

        // Two people the same size still do not walk the same. This is the
        // difference between a crowd and sixteen copies - on top of the height
        // and weight, which are doing the heavy lifting.
        a.ctrl.config.walkSpeed   *= a.speedMul;
        a.ctrl.config.jogSpeed    *= a.speedMul;
        a.ctrl.config.sprintSpeed *= a.speedMul;
        a.ctrl.config.turnRateStand *= rndRange(0.85f, 1.15f);
        a.ctrl.config.accelGround   *= rndRange(0.85f, 1.15f);

        a.loco.init(&a.rig);
        a.under.init(&a.rig);
        a.loco.cfg.stridePerSpeed *= rndRange(0.92f, 1.08f);
        a.loco.cfg.armSwingGain   *= rndRange(0.80f, 1.25f);
        a.loco.cfg.stanceWidth    += rndRange(-0.012f, 0.022f);
        a.loco.cfg.toeOutAngle    += rndRange(-0.06f, 0.10f);
        a.loco.setHeightQuery(m_heightFn, m_heightUser);
        a.loco.reset(a.ctrl.state());
        plantOnGround(a);

        a.pose.init(a.rig.skel);
        a.brush.init(&a.rig);

        a.goal = pickGoal();
        a.goalTimer = rndRange(6.0f, 20.0f);
        a.idleTimer = (rnd01() < 0.25f) ? rndRange(1.0f, 5.0f) : 0.0f;
        a.gait = (rnd01() < 0.65f) ? 0 : 1;
    }

    // About a third of the crowd walks in pairs. They share an errand, they
    // keep a shoulder's width, and they do not start a fight with the person
    // they came with.
    for (int i = 0; i + 1 < (int)m_actors.size(); i += 2) {
        if (rnd01() > 0.32f) continue;
        m_actors[(size_t)i].buddy     = m_actors[(size_t)i + 1].entity;
        m_actors[(size_t)i + 1].buddy = m_actors[(size_t)i].entity;
    }
}

void Crowd::startFight(Actor& a, int foe, const Vec3& foePos) {
    a.foe = foe;
    a.foeTimer = rndRange(6.0f, 13.0f);
    a.punchTimer = rndRange(0.20f, 0.55f);
    a.fleeTimer = 0.0f;
    a.idleTimer = 0.0f;
    a.goal = foePos;
}

// ---------------------------------------------------------------------------
//  The town. Handing the crowd a pavement network turns the wander above into
//  a pedestrian; everything else about them is unchanged.
// ---------------------------------------------------------------------------
void Crowd::setCity(WalkNet* walk, const RoadNet* net,
                    const std::vector<VehicleSense>* cars) {
    m_city.walk = walk;
    m_city.net = net;
    m_city.cars = cars;
    m_city.range = std::max(areaRadius, 55.0f);
    for (Actor& a : m_actors) pedestrianStart(a.ped, m_city, a.pos(), m_rng);
}

bool Crowd::canPlace(const Actor& actor, const Vec3& spot) const {
    if (m_city.walk->onRoadway(spot)) return false;
    if (m_obs) {
        for (const Obstacle& box : *m_obs) {
            if (!box.blocksBody()) continue;
            if (std::fabs(spot.x - box.center.x) < box.half.x + actor.radius &&
                std::fabs(spot.z - box.center.z) < box.half.z + actor.radius) return false;
        }
    }
    for (const Actor& other : m_actors) {
        if (&other == &actor) continue;
        if (lengthXZ(spot - other.pos()) < actor.radius + other.radius + 0.35f) return false;
    }
    return true;
}

void Crowd::populate(const Vec3& around, float radius) {
    if (!m_city.walk || !m_city.walk->valid()) return;
    m_city.home = Vec3(around.x, 0.0f, around.z);
    m_city.range = std::max(radius, 25.0f);

    for (Actor& a : m_actors) {
        Vec3 spot;
        bool placed = false;
        for (int attempt = 0; attempt < 16 && !placed; ++attempt)
            placed = m_city.walk->randomSpot(m_city.home, 3.0f, m_city.range, m_rng, spot) &&
                     canPlace(a, spot);
        if (!placed) continue;
        a.ctrl.teleport(spot);
        a.loco.reset(a.ctrl.state());
        plantOnGround(a);
        pedestrianStart(a.ped, m_city, spot, m_rng);
        a.steer = Vec3();
        a.stuckT = 0.0f;
    }
}

void Crowd::stream(const Vec3& viewPos, const Vec3& viewFwd) {
    if (!m_city.walk || !m_city.walk->valid()) return;

    // Wherever the player is IS the middle of town as far as the crowd is
    // concerned: goals are picked around here, and anybody who has been left
    // behind is brought back to it.
    m_city.home = Vec3(viewPos.x, 0.0f, viewPos.z);
    const Vec3 fwd = normalizeSafe(Vec3(viewFwd.x, 0.0f, viewFwd.z), Vec3(0, 0, 1));

    for (Actor& a : m_actors) {
        // Never move a body somebody may be looking at, and never move one out
        // of a fight or off the ground - a person who vanishes mid punch is
        // worse than a street with nobody in it.
        if (a.fall.active() || a.foe >= 0) continue;

        const Vec3 d = a.pos() - m_city.home;
        const float dist = lengthXZ(d);
        const bool seen = dot(normalizeSafe(Vec3(d.x, 0.0f, d.z), fwd), fwd) > 0.35f;
        if (dist < 75.0f || (seen && dist < 150.0f)) continue;

        for (int tries = 0; tries < 8; ++tries) {
            Vec3 spot;
            if (!m_city.walk->randomSpot(m_city.home, 26.0f, 58.0f, m_rng, spot)) break;
            const Vec3 rel = spot - m_city.home;
            // Not in front of the player, unless it is far enough that a person
            // is a few pixels and the fog has them anyway.
            if (dot(normalizeSafe(rel, fwd), fwd) > 0.2f && lengthXZ(rel) < 46.0f)
                continue;
            if (!canPlace(a, spot)) continue;
            a.ctrl.teleport(spot);
            a.loco.reset(a.ctrl.state());
            plantOnGround(a);
            pedestrianStart(a.ped, m_city, spot, m_rng);
            a.steer = Vec3();
            a.stuckT = 0.0f;
            a.fleeTimer = 0.0f;
            break;
        }
    }
}

int Crowd::inRoadway() const {
    if (!m_city.walk) return 0;
    int n = 0;
    Vec3 escape;
    for (const Actor& a : m_actors)
        if (m_city.walk->roadwayDepth(a.pos(), escape) > 0.0f) ++n;
    return n;
}

int Crowd::waitingToCross() const {
    int n = 0;
    for (const Actor& a : m_actors) if (a.ped.phase == PedPhase::Wait) ++n;
    return n;
}

// ---------------------------------------------------------------------------
//  Steering. Goal seeking plus a repulsion field: the field is what stops the
//  crowd from constantly colliding, the collision pass below is only the
//  backstop for when it fails. On top of that sits one more state - having a
//  fight - which replaces the goal with a person.
// ---------------------------------------------------------------------------
void Crowd::think(float dt, const Vec3& playerPos, float playerRadius,
                  bool playerDown, const Vec3& playerVel) {
    m_playerPos = playerPos;

    for (int i = 0; i < (int)m_actors.size(); ++i) {
        Actor& a = m_actors[i];
        plantOnGround(a);
        a.ctrl.setWind(m_wind);
        Vec3 p = a.pos();

        a.flinch = damp(a.flinch, 0.0f, 3.0f, dt);
        a.goalTimer -= dt;
        a.punchTimer -= dt;
        // A body that has just been beaten does not recover while it is still
        // in the fight.
        a.health = std::min(100.0f, a.health + dt * (a.foe >= 0 ? 0.0f : 4.0f));

        // Being hurt is not an abstraction: what it takes away is the ability
        // to get your feet back under you, so a tired body loses the balance
        // race it would have won fresh, and goes down to a punch that would
        // otherwise only have rocked it.
        a.fall.cfg.stepSpeed = a.baseStepSpeed * (0.40f + 0.60f * saturate(a.health * 0.01f));

        // Nobody steers off their feet: the knockdown solver has the body until
        // it is back on them, and a stagger is no different - that is the whole
        // point of a stagger.
        a.lookTraffic = false;
        a.lookClock += dt;
        if (a.fall.active()) {
            a.fists.setGuard(false);
            a.ctrl.setGaitCap(2);
            a.ctrl.update(Vec3(), 1, dt);
            // Whatever they were steering at is gone; getting up starts from
            // standing, not from the old side-step.
            a.steer = Vec3();
            a.stuckT = 0.0f;
            // Whatever route they were walking ended when they hit the ground:
            // they will be somewhere else when they get up, and a stale path
            // would walk them back through the traffic that put them there.
            a.ped.path.clear();
            a.ped.phase = PedPhase::Walk;
            a.ped.crossing = -1;
            continue;
        }

        int gait = a.gait;
        Vec3 desired;
        bool guard = false;

        // ---- who are we interested in -------------------------------------
        Vec3 foePos;
        float foeRadius = playerRadius;
        bool haveFoe = false;
        if (a.foe >= 0) {
            a.foeTimer -= dt;
            if (a.foe == 0) {
                foePos = playerPos;
                haveFoe = !playerDown;
            } else if (Actor* f = find(a.foe)) {
                foePos = f->pos();
                foeRadius = f->radius;
                // No kicking a man when he is down: once they are on the floor
                // the argument is over.
                haveFoe = !f->fall.grounded();
            }
            if (!haveFoe || a.foeTimer <= 0.0f || a.health < 22.0f) {
                // Out of interest, out of reach, or out of the fight.
                if (a.health < 22.0f) {
                    a.fleeTimer = 4.5f;
                    a.fleeFrom = foePos;
                }
                a.foe = -1;
                haveFoe = false;
            }
        }

        if (haveFoe) {
            // Face them whatever the feet are doing - that is what aim lock is
            // for, and it lets the body circle without turning its back.
            const Vec3 toFoe = Vec3(foePos.x - p.x, 0.0f, foePos.z - p.z);
            const float d = lengthXZ(toFoe);
            const Vec3 n = normalizeSafe(toFoe, Vec3(0, 0, 1));
            a.ctrl.setAimLock(true, std::atan2(n.x, n.z));
            // Aim at the chest, not the feet: the old call flattened Y, so
            // every punch travelled along the ground plane and landed at the
            // same height whether the other person was tall or short.
            float foeChest = 1.40f;
            if (a.foe != 0) {
                if (Actor* f = find(a.foe)) foeChest = f->phys.height * 0.72f;
            }
            const Vec3 aim(n.x, foeChest - (p.y + a.phys.shoulderHeight()), n.z);
            a.fists.setTarget(true, normalizeSafe(aim, n));

            // Far off they walk up. Near by the fists say how close the punch
            // they have in mind has to be, measured to the skin.
            BodyShape foeBody;
            const Actor* foeA = (a.foe != 0) ? find(a.foe) : nullptr;
            const bool near = d < 2.2f && !a.pose.worldPos.empty() && shapeOf(a.foe, foeBody);
            if (near) {
                const FistStance g = fistStance(a.aim, a.fists, a.rig, p, foeBody,
                                                0.25f + 0.35f * saturate(a.phys.build + 0.5f), dt);
                desired = n * g.along;
                gait = 0;
                if (g.ready && a.punchTimer <= 0.0f && !(foeA && foeA->fall.active())) {
                    if (fistThrow(a.aim, a.fists, a.rig, a.pose, a.ctrl.state().yaw, foeBody))
                        a.punchTimer = rndRange(0.40f, 1.10f);
                } else {
                    guard = true;
                }
            } else if (d > a.phys.reach() + foeRadius) {
                desired = n;
                gait = (d > 3.5f) ? 1 : 0;
            }
        } else {
            a.ctrl.setAimLock(false, 0.0f);
            a.fists.setTarget(false, Vec3(0, 0, 1));

            if (a.fleeTimer > 0.0f) {
                // Run away from whoever started it, for a few seconds.
                a.fleeTimer -= dt;
                desired = normalizeSafe(p - a.fleeFrom, Vec3(0, 0, 1));
                a.goal = p + desired * 12.0f;
                gait = 2;
                a.idleTimer = 0.0f;
            } else if (a.held) {
                desired = Vec3();
            } else if (a.idleTimer > 0.0f && !(m_city.walk && m_city.walk->valid())) {
                // In a town the pedestrian brain owns standing still: this
                // timer would otherwise freeze somebody next to a kerb with
                // their eyes shut.
                a.idleTimer -= dt;
                desired = Vec3();
            } else if (m_city.walk && m_city.walk->valid()) {
                // A town. Everything above is still true - the same controller,
                // the same gait, the same body - but "which way" now comes from
                // somebody who knows where the kerb is and what is coming down
                // the road (src/game/Pedestrian.cpp).
                PedDrive drive;
                pedestrianStep(a.ped, m_city, p, a.radius,
                               a.ctrl.config.walkSpeed, dt, m_rng, drive);
                desired = drive.desired;
                gait = drive.gait;
                a.goal = p + desired * 4.0f;
                // Waiting at a kerb is not standing still with your eyes shut:
                // the head turns to whatever is coming. Only the head - the
                // body squares up to the crossing, through the same aim lock
                // the fighting code uses, and holds it.
                a.lookTraffic = drive.faceTraffic;
                a.lookYaw = drive.faceYaw;

                // A kerb has room for a few. Somebody already stood on the spot
                // this one is shuffling towards is the front of the queue, not
                // a place to push into - so this is as close as it gets.
                if (a.ped.phase == PedPhase::Wait && lengthXZ(desired) > 0.01f &&
                    dot(normalizeSafe(desired, Vec3()),
                        normalizeSafe(a.ped.fromKerb - p, Vec3())) > 0.7f) {
                    const Vec3 d = normalizeSafe(desired, Vec3());
                    for (const Actor& b : m_actors) {
                        if (&b == &a || b.fall.active()) continue;
                        const Vec3 rel(b.pos().x - p.x, 0.0f, b.pos().z - p.z);
                        const float dist = lengthXZ(rel);
                        if (dist > a.radius + b.radius + 0.25f) continue;
                        if (dot(rel, d) < 0.3f * dist) continue;
                        if (b.ctrl.state().speed > 0.4f) continue;
                        desired = Vec3();
                        break;
                    }
                }
                if (drive.square && lengthXZ(desired) < 0.05f)
                    a.ctrl.setAimLock(true, drive.squareYaw);
                // A dodge is a jump back, not a U-turn. Steering the facing at
                // the escape made a person walking into the road turn round at
                // a run first, and the arc of that turn carried them along the
                // lane into the car they were escaping. Held facing the car,
                // the feet go straight where they are sent.
                if (a.ped.phase == PedPhase::Dodge)
                    a.ctrl.setAimLock(true, drive.faceYaw);

                if (a.buddy >= 0) {
                    if (Actor* b = find(a.buddy)) {
                        if (!b->fall.active() && a.ped.phase == PedPhase::Walk &&
                            b->ped.phase == PedPhase::Walk) {
                            const Vec3 toB = b->pos() - p;
                            const float d = lengthXZ(toB);
                            if (d > 1.8f && d < 9.0f)
                                desired = normalizeSafe(desired * 0.65f +
                                                        normalizeSafe(toB, desired) * 0.35f,
                                                        desired);
                            if (a.ped.rethink < 8.0f) a.ped.goal = b->ped.goal;
                        }
                    }
                }

                // People still find reasons - but not in the middle of a road.
                if (a.nerve > 0.62f && a.ped.phase == PedPhase::Walk &&
                    rnd01() < dt * 0.010f)
                    for (Actor& b : m_actors) {
                        if (&b == &a || b.entity == a.buddy) continue;
                        if (b.fall.active() || b.nerve < 0.45f) continue;
                        if (b.ped.crossingNow() || lengthXZ(b.pos() - p) > 3.2f) continue;
                        startFight(a, b.entity, b.pos());
                        startFight(b, a.entity, p);
                        break;
                    }
            } else {
                if (lengthXZ(a.goal - p) < 1.1f || a.goalTimer <= 0.0f) {
                    a.goal = pickGoal();
                    a.goalTimer = rndRange(7.0f, 22.0f);
                    if (rnd01() < 0.35f) a.idleTimer = rndRange(1.5f, 6.0f);
                    a.gait = (rnd01() < 0.65f) ? 0 : 1;
                }
                desired = normalizeSafe(a.goal - p, Vec3());

                // People who are up for it occasionally find a reason. Rare
                // enough to be an event rather than a brawl, and it only ever
                // happens between two who are both up for it.
                if (a.nerve > 0.62f && rnd01() < dt * 0.010f) {
                    for (Actor& b : m_actors) {
                        if (&b == &a || b.entity == a.buddy) continue;
                        if (b.fall.active() || b.nerve < 0.45f) continue;
                        if (lengthXZ(b.pos() - p) > 3.2f) continue;
                        startFight(a, b.entity, b.pos());
                        startFight(b, a.entity, p);
                        break;
                    }
                }
            }
        }

        a.fists.setGuard(guard);
        // A punch and a guard are work the legs cannot also spend on a sprint.
        a.ctrl.setGaitCap((guard || a.fists.busy()) ? 0 : 2);
        const float hurt = 1.0f - saturate(a.health * 0.01f);
        a.ctrl.setStrain(hurt);
        a.fists.setStrain(hurt);

        // Stay inside the play area. A town has no fence: the pavements ARE the
        // boundary, and whoever has wandered too far is brought back by the
        // streaming instead.
        if (!m_city.walk) {
            float distOut = lengthXZ(p) - areaRadius;
            if (distOut > -2.0f)
                desired += normalizeSafe(-p, Vec3()) *
                           saturate((distOut + 2.0f) / 2.0f) * 2.0f;
        }

        // ---- where the legs actually go ------------------------------------
        // The route (or the fight, or the flight) says which way. What is in
        // the way decides how: every body, car and block ahead is met in the
        // head first, as a time to contact, and passed on the side that costs
        // least. The old field only pushed once somebody was already within a
        // metre and a half, which is a crowd of bumper cars: people step aside
        // at five metres, and they do it once, not every other frame.
        Vec3 want(desired.x, 0.0f, desired.z);
        const float wantLen = lengthXZ(want);
        Vec3 target;
        // Out of somebody's way is never into the traffic's. Whoever has no
        // business in the road does not side-step into it; they pass on the
        // pavement side or ease off instead.
        const bool keepKerb = m_city.walk && m_city.walk->valid() &&
                              !a.ped.crossingNow() && a.fleeTimer <= 0.0f;
        auto offKerb = [&](const Vec3& step) {
            Vec3 escape;
            return keepKerb && lengthXZ(step) > 1.0e-3f &&
                   m_city.walk->roadwayDepth(p + normalizeSafe(step, Vec3()) * 0.7f,
                                             escape) > 0.0f;
        };
        if (wantLen > 0.01f) {
            const Vec3 dir = want * (1.0f / wantLen);
            const float pace = (gait <= 0) ? a.ctrl.config.walkSpeed
                             : (gait == 1) ? a.ctrl.config.jogSpeed
                                           : a.ctrl.config.sprintSpeed;
            float brake = 1.0f;
            Vec3 corr = avoidance(a, i, dir, pace, playerPos, playerVel,
                                  playerRadius, brake, a.passBias);
            if (offKerb(dir * pace + corr) && !offKerb(dir))
                corr = dir * std::min(dot(corr, dir), 0.0f);
            // The brake is on the way forward, not on the step aside: easing
            // off AND shrinking the side-step made two people meeting in a
            // doorway lean on each other at a crawl, neither able to get out
            // of the other's way.
            target = (dir * (pace * brake) + corr) * (std::min(wantLen, 1.0f) /
                                                     std::max(pace, 0.3f));
            const float tl = lengthXZ(target);
            if (tl > 1.0f) target = target * (1.0f / tl);
        } else if (!haveFoe) {
            // Standing - at a kerb, at a window, talking. Somebody walking
            // straight at you is not a collision to be had, it is a half step
            // out of their way, taken sideways with the body still facing
            // whatever it was facing. Only for what will actually arrive soon:
            // a stood crowd that shuffled for everybody passing ten metres off
            // would never be still.
            float brake = 1.0f;
            const float pace = a.ctrl.config.walkSpeed;
            Vec3 corr = avoidance(a, i, Vec3(), pace, playerPos, playerVel,
                                  playerRadius, brake, a.passBias, 1.6f);
            if (offKerb(corr)) corr = -corr;          // the pavement side, then
            if (offKerb(corr)) corr = Vec3();
            const float cl = lengthXZ(corr);
            if (cl > 0.25f)
                target = corr * (std::min(cl, pace * 0.75f) / (cl * std::max(pace, 0.3f)));
            // A side-step, not a turn: while one is being taken or eased out
            // of, the body keeps facing what it was facing (or the crossing it
            // has squared up to).
            if ((cl > 0.25f || lengthXZ(a.steer) > 0.02f) && !a.ctrl.aimLock())
                a.ctrl.setAimLock(true, a.ctrl.state().yaw);
        }
        // Eased, not snapped. An emergency - a car, a fight, running for it -
        // is allowed to be quick; a stroll is not allowed to twitch. The
        // length of this vector is the throttle, so a reversal passes through
        // a slow patch on its way round, which is exactly what a pivot is.
        const bool urgent = haveFoe || a.fleeTimer > 0.0f ||
                            a.ped.phase == PedPhase::Dodge;
        a.steer = dampV(a.steer, target, urgent ? 16.0f : 6.5f, dt);
        a.steer.y = 0.0f;

        // Leaning on something and getting nowhere - a car parked across the
        // pavement, a corner the route cut. Two and a half seconds of that and
        // they give up on this way round, the way a person would: try the other
        // side, or find somewhere else to be.
        if (wantLen > 0.3f && a.ctrl.state().speed < 0.20f)
            a.stuckT += dt;
        else
            a.stuckT = std::max(0.0f, a.stuckT - 2.0f * dt);
        if (a.stuckT > 2.4f) {
            a.stuckT = 0.0f;
            a.passBias = (a.passBias >= 0.0f) ? -1.0f : 1.0f;
            if (m_city.walk && m_city.walk->valid()) {
                if (a.ped.phase == PedPhase::Walk) {
                    a.ped.path.clear();
                    a.ped.rethink = 0.0f;
                }
            } else if (!haveFoe && a.fleeTimer <= 0.0f) {
                a.goal = pickGoal();
                a.goalTimer = rndRange(7.0f, 22.0f);
            }
        }

        a.ctrl.update(a.steer, gait, dt);
        a.ctrl.addImpulse(a.brush.push(dt, a.ctrl.state().velocity));
    }
}

// ---------------------------------------------------------------------------
//  Avoidance. The velocity to ADD to `dir * pace` so this walker gets past
//  everything in front of it instead of into it.
//
//  Bodies are discs, and two discs on straight lines either meet or they do
//  not: solving |x - v t| = R gives the time to contact, and the closest
//  approach gives how far off the miss is. The sideways speed that turns the
//  miss into R by the time of contact is the answer - not a guess from a
//  force field, so it is exactly as big as the situation needs and it does
//  not flip-flop between frames. Two people who both avoid each take half.
//
//  Which way: away from the side the other one is already on, and when they
//  are dead ahead, to the right. Both of them see the same geometry, so both
//  pick the same rule and pass cleanly - the pavement dance is two people
//  using different rules.
//
//  Boxes - a crate, a kiosk, a car parked across the footway - are passed by
//  the nearer end, remembered in `passBias` so a box half a metre off centre
//  is not gone round left one frame and right the next.
// ---------------------------------------------------------------------------
Vec3 Crowd::avoidance(const Actor& a, int self, const Vec3& dir, float pace,
                      const Vec3& playerPos, const Vec3& playerVel,
                      float playerRadius, float& brake, float& passBias,
                      float horizon) const {
    const float kHorizon  = horizon; // s: a pavement, not a motorway
    const float kPersonal = 0.20f;   // shoulder room on top of the two bodies
    const float kClear    = 0.24f;   // how wide of a box a person steps

    const Vec3 p = a.pos();
    const Vec3 u = dir * pace;
    const float reach = pace * kHorizon + 4.0f;
    Vec3 corr;
    brake = 1.0f;

    auto passBody = [&](const Vec3& q, const Vec3& w, float rb, float share) {
        const Vec3 x(q.x - p.x, 0.0f, q.z - p.z);
        const float dist = lengthXZ(x);
        if (dist > reach || dist < 1.0e-4f) return;
        const Vec3 v(u.x - w.x, 0.0f, u.z - w.z);
        const float vv = v.x * v.x + v.z * v.z;
        const float b = x.x * v.x + x.z * v.z;
        const float R = a.radius + rb + kPersonal;
        if (vv < 1.0e-4f || b <= 0.0f) {
            // Not closing - walking alongside, or already drawing apart. Only
            // a shoulder actually IN the other one gets anything, and then
            // just a drift apart: two people walking together at a hand's
            // width is fine, two people walking together inside each other is
            // the collision pass doing the steering's job every frame.
            const float touch = a.radius + rb + 0.04f;
            if (dist < touch)
                corr += x * (-share * pace * 0.45f * (touch - dist) / (touch * dist));
            return;
        }
        const float inv = 1.0f / std::sqrt(vv);
        const Vec3 e(v.z * inv, 0.0f, -v.x * inv);          // right of the relative motion
        // Somebody coming the other way is passed on the right unless they are
        // well over already: that is what makes lanes of a crowd.
        const float keep = (dot(w, dir) < -0.2f) ? 0.55f * R : 0.15f * R;
        const float c = dist * dist - R * R;
        // Only what is squarely in the way is worth slowing down for, and
        // never to less than the pace of whoever is walking ahead.
        const float miss = std::fabs(dot(x, e));
        const float square = saturate(1.6f - 2.0f * miss / R);
        const float with = saturate(dot(w, dir) / std::max(pace, 0.3f));

        if (c <= 0.0f) {
            // Already inside the shoulder room and still closing. Nothing to
            // plan: ease off and lean out of it.
            const float o = dot(x, e);
            const float side = (o > keep) ? -1.0f : 1.0f;
            const float inside = saturate(1.0f - (dist - a.radius - rb) / kPersonal);
            corr += e * (side * share * pace * (0.35f + 0.45f * inside));
            if (dot(x, dir) > 0.0f)
                brake = std::min(brake, std::max(lerpf(1.0f, 0.35f, inside * square), with));
            return;
        }

        const float disc = b * b - vv * c;
        if (disc <= 0.0f) return;                           // the lines miss by more than R
        const float t = (b - std::sqrt(disc)) / vv;
        if (t > kHorizon) return;

        // Where they are relative to me at the closest approach, across my
        // relative path: + means they would go by on my right.
        const float tc = b / vv;
        const Vec3 m(x.x - v.x * tc, 0.0f, x.z - v.z * tc);
        const float o = dot(m, e);
        const float side = (o > keep) ? -1.0f : 1.0f;
        const float need = (side > 0.0f) ? (o + R) : (R - o);
        // Faded in over the far edge of the horizon, so somebody walking into
        // range does not arrive as a step change in the steering.
        const float ramp = saturate((kHorizon - t) / 0.9f);
        corr += e * (side * share * ramp * need / std::max(t, 0.35f));

        // Too late to steer round it cleanly: slow down, the way people do
        // when they have left it late.
        if (t < 0.9f && dot(x, dir) > 0.0f)
            brake = std::min(brake, std::max(lerpf(1.0f, 0.35f, (1.0f - t / 0.9f) * square), with));
    };

    // The same side rule for a box: project its corners onto my path and
    // across it, and step past whichever end is nearer.
    auto passBox = [&](const Vec3& c, const Vec3& f, float hl, float hw, const Vec3& boxVel) {
        const Vec3 rel(c.x - p.x, 0.0f, c.z - p.z);
        const float span = std::sqrt(hl * hl + hw * hw);
        if (lengthXZ(rel) - span > reach) return;
        const Vec3 v(u.x - boxVel.x, 0.0f, u.z - boxVel.z);
        const float sp = lengthXZ(v);
        if (sp < 0.05f) return;
        const Vec3 d = v * (1.0f / sp);
        const Vec3 e(d.z, 0.0f, -d.x);
        const Vec3 r(f.z, 0.0f, -f.x);

        float aMin = 1e9f, aMax = -1e9f, sMin = 1e9f, sMax = -1e9f;
        for (int k = 0; k < 4; ++k) {
            const Vec3 corner = rel + f * ((k & 1) ? hl : -hl) + r * ((k & 2) ? hw : -hw);
            const float along = dot(corner, d), across = dot(corner, e);
            aMin = std::min(aMin, along);  aMax = std::max(aMax, along);
            sMin = std::min(sMin, across); sMax = std::max(sMax, across);
        }
        // Walking along its face is not walking into it: beside a wall a
        // person keeps a hand's width, or two people never pass on a pavement.
        const float grow = a.radius + (aMin < 0.0f ? 0.05f : kClear);
        sMin -= grow; sMax += grow;
        aMin -= a.radius; aMax += a.radius;
        if (aMax < 0.0f || aMin > sp * kHorizon) return;    // behind, or not yet
        if (sMin > 0.0f || sMax < 0.0f) return;             // the path already clears it

        // Right means ending up past its right-hand edge, which is a shift of
        // sMax; left is -sMin. The last choice gets a head start so a box
        // straight ahead is not gone round both ways in turn.
        const float right = sMax - 0.6f * passBias;
        const float left  = -sMin + 0.6f * passBias;
        const float side  = (right <= left) ? 1.0f : -1.0f;
        const float shift = (side > 0.0f) ? sMax : -sMin;
        passBias = side;
        const float t = std::max(aMin, 0.0f) / sp;
        corr += e * (side * std::min(shift / std::max(t, 0.45f), pace * 1.4f + 0.6f));
        // Right up against the face of it: ease off while the side-step takes.
        // Alongside it (the face already behind the chest) is just walking.
        if (aMin >= 0.0f && aMin < 0.35f)
            brake = std::min(brake, 0.55f);
    };

    // People. Somebody you are fighting is not somebody you walk round. A body
    // on the floor is walked round like a box would be - it does not move.
    for (int j = 0; j < (int)m_actors.size(); ++j) {
        if (j == self) continue;
        const Actor& b = m_actors[(size_t)j];
        if (b.entity == a.foe) continue;
        if (const LowBody* low = m_floor.low(b.entity)) {
            Vec3 c, f;
            float hl, hw;
            FloorPeople::box(*low, c, f, hl, hw);
            passBox(c, f, hl, hw, Vec3());
            continue;
        }
        const bool helps = !b.fall.active() && lengthXZ(b.steer) > 0.2f &&
                           b.foe < 0;
        passBody(b.pos(), b.ctrl.state().velocity, b.radius, helps ? 0.5f : 1.0f);
    }
    // The player does not avoid anybody, so the crowd takes the whole miss.
    if (const LowBody* low = m_floor.low(0)) {
        Vec3 c, f;
        float hl, hw;
        FloorPeople::box(*low, c, f, hl, hw);
        if (a.foe != 0) passBox(c, f, hl, hw, Vec3());
    } else if (a.foe != 0) passBody(playerPos, playerVel, playerRadius, 1.0f);

    // Cars that are standing or creeping - parked on the kerb, backing out,
    // stopped across a crossing. A car doing traffic speed is a different
    // question with a different answer (Pedestrian's Dodge), and walking round
    // it is not it.
    if (m_city.cars) {
        for (const VehicleSense& c : *m_city.cars) {
            const Vec3 cv(c.bodyVel.x, 0.0f, c.bodyVel.z);
            if (lengthXZ(cv) > 2.5f) continue;
            passBox(c.pos, normalizeSafe(Vec3(c.fwd.x, 0.0f, c.fwd.z), Vec3(0, 0, 1)),
                    c.halfLength, c.halfWidth, cv);
        }
    }

    // The world: crates, benches, kiosks, walls - whatever stands at body height
    // and is not somewhere to stand.
    if (m_obs) {
        for (const Obstacle& o : *m_obs) {
            if (!o.blocksBody()) continue;
            const float top = o.center.y + o.half.y;
            if (p.y >= top - 0.12f && 2.0f * o.half.y < 2.55f) continue;
            passBox(o.center, Vec3(0, 0, 1), o.half.z, o.half.x, Vec3());
        }
    }

    const float cl = lengthXZ(corr);
    const float cap = pace * 1.25f + 0.4f;
    if (cl > cap) corr = corr * (cap / cl);
    return corr;
}

// ---------------------------------------------------------------------------
//  Collision
// ---------------------------------------------------------------------------
float Crowd::pushOutOfWorld(Character& c, float r, Vec3* outN) {
    float worst = 0.0f;
    Vec3  worstN;
    if (!m_obs) return 0.0f;
    for (const Obstacle& o : *m_obs) {
        if (!o.blocksBody()) continue;
        Vec3 p = c.state().pos;
        Vec3 mn = o.center - o.half, mx = o.center + o.half;
        // On the lid of a crate or a bench: that is standing, not a wall.
        // A brownstone is taller than a person; its top is not this case.
        if (p.y >= mx.y - 0.12f && (mx.y - mn.y) < 2.55f) continue;

        float cx = clampf(p.x, mn.x, mx.x);
        float cz = clampf(p.z, mn.z, mx.z);
        Vec3 d(p.x - cx, 0.0f, p.z - cz);
        float dist = lengthXZ(d);

        float into = 0.0f;
        Vec3 n;
        if (!(dist < r)) continue;
        if (dist > 1e-4f) {
            n = d * (1.0f / dist);
            into = c.pushOut(n * (r - dist), n);
            ++m_contacts;
        } else {
            // Centre inside the box: leave through the nearest face.
            float dxMin = p.x - mn.x, dxMax = mx.x - p.x;
            float dzMin = p.z - mn.z, dzMax = mx.z - p.z;
            float best = dxMin; n = Vec3(-1, 0, 0);
            if (dxMax < best) { best = dxMax; n = Vec3(1, 0, 0); }
            if (dzMin < best) { best = dzMin; n = Vec3(0, 0, -1); }
            if (dzMax < best) { best = dzMax; n = Vec3(0, 0, 1); }
            into = c.pushOut(n * (best + r), n);
            ++m_contacts;
        }
        if (into > worst) { worst = into; worstN = n; }
    }
    if (outN && worst > 0.0f) *outN = worstN;
    return worst;
}

// A walk into a crate is a stop. A jog or a sprint into one has to run the
// balance race: the wall hands back the cancelled inward speed as an impulse
// along the contact normal, and Knockdown decides stagger vs pavement.
void Crowd::impactWall(Character& body, Knockdown& fall, float height,
                       float into, const Vec3& n) {
    if (!(into >= 1.95f)) return;
    if (fall.grounded() || fall.phase() == FallPhase::Falling) return;
    const float J = body.mass() * into * 0.40f;
    fall.hit(body, n * J, height);
}

// A walk into somebody is a shoulder, not a ghost. The shove is the
// cancelled close; the look is who just hit you; the stagger only
// starts once it is a jog. A sprint is still a tackle.
void Crowd::bowlInto(Character& hitter, float hitterMass,
                     Character& victim, Knockdown& victimFall, float victimChest,
                     float reach, Actor* victimActor) {
    if (victimFall.grounded() || victimFall.phase() == FallPhase::Falling) return;
    const Vec3 d = victim.state().pos - hitter.state().pos;
    if (!(lengthXZ(d) <= reach)) return;
    const Vec3 n = normalizeSafe(Vec3(d.x, 0.0f, d.z), Vec3(0, 0, 1));
    // Who is actually running at whom. Relative closing alone would blame
    // a standing body for being arrived at, and knock the sprinter over.
    const float approach = dot(hitter.state().velocity, n);
    if (!(approach >= BrushConfig().tackle)) return;      // slower than that is Brush's
    const float closing = approach - dot(victim.state().velocity, n);
    if (!(closing >= BrushConfig().tackle)) return;

    if (victimActor) {
        victimActor->flinch = std::max(victimActor->flinch, saturate(closing / 2.40f));
        victimActor->glanceAt = hitter.state().pos;
        victimActor->glanceT = std::max(victimActor->glanceT, 0.85f + 0.55f * saturate(closing / 3.0f));
    }
    hitter.addImpulse(n * (-closing * 0.35f));
    victimFall.hit(victim, n * (closing * hitterMass * 0.55f), victimChest);
}

// A car is a solid, standing or moving, and it is the same solid for the
// player and for everybody else. It used to be a wall only while it stood
// still and a ghost the moment it rolled faster than a walk - a queue creeping
// up to a crossing went straight through the people on it, and the player,
// who was never on this list at all, walked through every car in town.
//
// Three outcomes, and the knockdown solver picks between the first two:
//
//  * the bodywork is arriving (a bumper, a swinging tail): the body is put on
//    the outside of it and carried at its speed, and anything past a crawl is
//    a strike at bumper height - a nudge stays a stagger, a real hit is the
//    bonnet. Once per hit, not once per frame: the old per-frame report
//    scored the same slow shunt thirty times a second.
//  * the body is arriving (a sprint into a parked flank): the same wall slam
//    a crate already gives.
//  * the body is already lying in the road: it is under the bumper line, and
//    the car goes over it rather than bulldozing it down the street in front
//    of the grille. The wheels are what it feels, once per pass.
void Crowd::meetCars(Character& body, float radius, float height, Knockdown* fall,
                     int entity, Actor* actor, float dt, float& hitT) {
    if (!m_city.cars) return;
    // Kept clear beyond the radius, so the next frame of a creeping car is
    // not already a fresh contact - and so the traffic's own circle test,
    // which runs before this, does not see a body it has just been told about.
    const float kSkin = 0.04f;

    for (const VehicleSense& c : *m_city.cars) {
        if (c.rider == entity) continue;
        CarTouch t;
        if (!carTouch(c, body.state().pos, body.state().velocity, radius, kSkin, dt, t))
            continue;

        const bool lying = fall && (fall->grounded() || fall->phase() == FallPhase::Falling);
        const float carSpeed = lengthXZ(t.skinVel);
        if (lying && carSpeed > 1.5f) {
            if (hitT <= 0.0f && carSpeed > 2.0f) {
                const Vec3 along = normalizeSafe(t.skinVel, t.normal);
                fall->strike(body, along * std::min(carSpeed * 0.30f, 2.6f), 0.12f);
                if (actor) {
                    actor->health = std::max(0.0f, actor->health - (6.0f + 1.6f * carSpeed));
                    actor->flinch = 1.0f;
                    actor->hitByRider = c.rider;
                }
                hitT = 0.8f;
                ++m_runOvers;
            }
            continue;
        }

        // A real hit hands its speed over through the knockdown solver, which
        // already adds what the feet were carrying: carrying the body at the
        // bumper's speed here AND striking it would throw it twice as far.
        const bool strikes = fall && hitT <= 0.0f && t.arriving > 1.20f && !lying;
        body.pushOut(t.push, t.normal, strikes ? Vec3() : t.skinVel);
        ++m_contacts;
        ++m_carContacts;
        if (!fall || hitT > 0.0f) continue;

        if (strikes) {
            // The same door a fist and a crate already use: a velocity handed
            // over at a height. strike() lets a parking nudge stay a stagger
            // and only takes the legs away once the bodywork really arrives.
            fall->strike(body, t.normal * t.closing, c.bumper);
            if (actor) {
                actor->health = std::max(0.0f, actor->health - t.closing * 3.0f);
                actor->flinch = 1.0f;
                actor->glanceAt = c.pos;
                actor->glanceT = std::max(actor->glanceT, 1.6f);
                actor->foe = -1;
                actor->fleeTimer = 5.0f;
                actor->fleeFrom = body.state().pos - t.normal * 3.0f;
                actor->idleTimer = 0.0f;
                actor->hitByRider = c.rider;
            }
            hitT = 0.5f;
            ++m_carHits;
        } else if (t.walkingIn > 1.95f && t.arriving < 0.5f && !lying) {
            impactWall(body, *fall, height * 0.70f, t.walkingIn, t.normal);
            hitT = 0.5f;
        } else if (actor && t.arriving > 0.25f) {
            // A bumper nosing into your legs gets a look, and a step back.
            actor->glanceAt = c.pos;
            actor->glanceT = std::max(actor->glanceT, 1.1f);
            actor->flinch = std::max(actor->flinch, 0.25f);
        }
    }
}

// The kerb. Not a wall - people are shoved off one all the time, and one who
// has been shoved walks back up rather than being snapped there. This is only
// what stops a crowd from slowly drifting into a road nobody meant to be in;
// anybody with business in the road (crossing it, running out of the way of
// something, or being chased) is left alone.
void Crowd::pushOutOfRoad(Actor& a) {
    if (!m_city.walk || !m_city.walk->valid()) return;
    if (a.ped.crossingNow() || a.fall.active() || a.fleeTimer > 0.0f || a.foe >= 0)
        return;
    Vec3 escape;
    const float depth = m_city.walk->roadwayDepth(a.pos(), escape);
    if (depth <= 0.0f) return;
    a.ctrl.pushOut(escape * std::min(depth, 0.16f), escape);
    ++m_contacts;
}

void Crowd::resolve(Character& player, float playerRadius, float dt,
                    Knockdown* playerFall) {
    m_contacts = 0;
    m_carContacts = m_carHits = m_runOvers = 0;
    m_playerCarHitT = std::max(0.0f, m_playerCarHitT - dt);
    for (Actor& a : m_actors) {
        a.carHitT = std::max(0.0f, a.carHitT - dt);
        a.hitByRider = -1;
    }
    const float playerMass = std::max(player.mass(), 1.0f);
    const float playerChest = player.physique().height * 0.64f;

    // Who is on the ground. Pairs with one of them in it have rules of their
    // own (FloorPeople::meet), and the cylinders below leave them alone.
    m_floorMen.clear();
    if (m_playerRig && m_playerPose)
        m_floorMen.push_back({ 0, m_playerRig, m_playerPose, &player, playerFall, m_playerRaised });
    for (Actor& a : m_actors)
        m_floorMen.push_back({ a.entity, &a.rig, &a.pose, &a.ctrl, &a.fall, a.under.raised() });
    m_floor.gather(m_floorMen.data(), (int)m_floorMen.size(), dt);
    const bool playerLow = m_floor.low(0) != nullptr;

    // Player into the crowd, and the crowd into the player. A sprinting
    // NPC used to only shove; the same momentum that flattened them now
    // has to be won by the player's own feet.
    for (Actor& a : m_actors) {
        if (playerLow || m_floor.low(a.entity)) continue;
        bowlInto(player, playerMass, a.ctrl, a.fall, a.phys.height * 0.64f,
                 a.radius + 0.55f, &a);
        if (playerFall)
            bowlInto(a.ctrl, a.mass(), player, *playerFall, playerChest,
                     a.radius + playerRadius + 0.25f, nullptr);
    }

    // Everybody still on their feet, by the bodies that are drawn. Pairs with
    // somebody low in them belong to m_floor.
    m_bodies.begin();
    for (Actor& a : m_actors) {
        const int who = m_bodies.add(a.rig, a.pose, a.ctrl, a.fall.active(), a.entity);
        m_bodies.weigh(who, a.mass(), a.radius);
        if (m_floor.low(a.entity)) m_bodies.leave(who);
    }
    const bool playerHere = !m_playerAboard;
    if (playerHere) {
        const bool drawn = m_playerRig && m_playerPose;
        const int who = m_bodies.add(drawn ? *m_playerRig : *m_rig, drawn ? *m_playerPose : m_noPose,
                                     player, playerFall && playerFall->active(), 0);
        m_bodies.weigh(who, playerMass, playerRadius);
        if (playerLow) m_bodies.leave(who);
    }
    m_bodies.solve(dt);
    for (int i = 0; i < (int)m_actors.size(); ++i) m_bodies.apply(i, m_actors[(size_t)i].ctrl);
    if (playerHere) m_bodies.apply((int)m_actors.size(), player);
    m_contacts = m_bodies.contacts();
    m_floor.meet(dt);

    for (Actor& a : m_actors) {
        Vec3 n;
        const float into = pushOutOfWorld(a.ctrl, a.radius, &n);
        impactWall(a.ctrl, a.fall, a.phys.height * 0.70f, into, n);
        meetCars(a.ctrl, a.radius, a.phys.height, &a.fall, a.entity, &a, dt, a.carHitT);
        pushOutOfRoad(a);
    }
    {
        Vec3 n;
        const float into = pushOutOfWorld(player, playerRadius, &n);
        if (playerFall)
            impactWall(player, *playerFall, player.physique().height * 0.70f, into, n);
        // Entity 0. Their own car says so through its rider; any other car is
        // nothing to a body that is sitting in one.
        if (!m_playerAboard)
            meetCars(player, playerRadius, player.physique().height, playerFall, 0,
                     nullptr, dt, m_playerCarHitT);
    }
}

// ---------------------------------------------------------------------------
void Crowd::animate(float dt) {
    m_dt = dt;
    for (Actor& a : m_actors) {
        if (a.foe < 0 || a.fall.active() || a.pose.worldPos.empty()) continue;
        BodyShape foeBody;
        if (!shapeOf(a.foe, foeBody)) continue;
        fistAim(a.aim, a.fists, a.rig, a.pose, a.ctrl.state().yaw, foeBody, dt);
        if (a.foe == 0) {
            if (m_hero.hands)           // the player asked for the guard: it reads all
                fistGuard(*m_hero.fists, *m_hero.rig, *m_hero.pose, m_hero.yaw, a.aim, a.fists, 1.0f);
        } else if (Actor* f = find(a.foe)) {
            if (!f->pose.worldPos.empty())
                fistGuard(f->fists, f->rig, f->pose, f->ctrl.state().yaw, a.aim, a.fists);
        }
    }

    for (Actor& a : m_actors) {
        plantOnGround(a);
        if (a.fall.active()) {
            // Off its feet the gait has nothing to say, and neither do the
            // fists. When the body gets back up the gait has to be restarted
            // from where it is standing now, or it plants its first step where
            // it fell over.
            a.fists.reset();
            a.fall.update(dt, a.ctrl, a.pose);
            a.under.fall(dt, m_floor, a.entity, a.fall, a.pose);
            if (a.fall.consumeLanded())
                a.health = std::max(0.0f, a.health - Knockdown::landHurt(a.fall.landingSpeed()));
            if (!a.fall.active()) {
                a.loco.reset(a.ctrl.state());
                a.loco.absorbLand(a.ctrl.recover());
            }
        } else {
            // A beaten body does not walk evenly. Health is the only
            // wound the crowd has, so the side is just which person
            // they are - two people shot in the same fight still limp
            // on opposite legs.
            const float hurt = 1.0f - saturate(a.health * 0.01f);
            if (hurt > 0.22f)
                a.loco.setLimp(saturate((hurt - 0.18f) / 0.55f), a.entity & 1);
            else
                a.loco.setLimp(0.0f, -1);
            a.loco.setBurden(m_rain, 0.0f, hurt, (a.foe >= 0) ? 0.40f : 0.0f);
            {
                const float yaw = a.ctrl.state().yaw;
                Vec3 look(std::sin(yaw), 0.0f, std::cos(yaw));
                if (a.glanceT > 0.0f) {
                    a.glanceT = std::max(0.0f, a.glanceT - dt);
                    look = normalizeSafe(Vec3(a.glanceAt.x - a.pos().x, 1.50f,
                                              a.glanceAt.z - a.pos().z), look);
                } else if (a.foe >= 0) {
                    look = normalizeSafe(Vec3(a.goal.x - a.pos().x, 1.45f,
                                              a.goal.z - a.pos().z), look);
                } else if (a.lookTraffic) {
                    // At a kerb: the head is on the road, the body is not.
                    look = Vec3(std::sin(a.lookYaw), -0.04f, std::cos(a.lookYaw));
                } else {
                    const Vec3 toP(m_playerPos.x - a.pos().x, 0.0f,
                                   m_playerPos.z - a.pos().z);
                    const float d = lengthXZ(toP);
                    if (d > 0.40f && d < 4.80f && dot(toP, look) > -0.35f * d) {
                        look = normalizeSafe(Vec3(toP.x, 1.55f, toP.z), look);
                    } else if (a.ctrl.state().speed < 0.20f) {
                        // Standing about, nobody in particular: the eyes wander.
                        // Two slow sines per person, so nobody looks round in
                        // step with anybody else.
                        const float ph = (float)a.entity * 1.91f;
                        const float g = 0.62f * std::sin(a.lookClock * 0.37f + ph) +
                                        0.30f * std::sin(a.lookClock * 0.91f + ph * 2.3f);
                        look = Vec3(std::sin(yaw + g), 0.0f, std::cos(yaw + g));
                    }
                }
                a.loco.setLook(look);
            }
            a.loco.update(a.ctrl.state(), dt, a.pose);
            a.under.walk(dt, m_floor, a.entity, a.ctrl.state(), a.loco, a.pose);
            float met = 0.0f;
            if (a.under.consumeTrip(met)) a.fall.trip(a.ctrl, met);
            Locomotion::Snag sn;
            while (a.loco.consumeSnag(sn)) {
                if (!a.fall.active())
                    a.fall.trip(a.ctrl, clampf(sn.rise / 0.22f, 0.35f, 1.15f));
            }
            if (!a.fall.active() && a.ctrl.slideExcess() > 3.60f &&
                a.ctrl.traction() < 0.62f)
                a.fall.slip(a.ctrl, saturate((a.ctrl.slideExcess() - 3.20f) / 2.40f));
            a.fists.update(dt, a.ctrl.state(), a.pose);
        }
        const bool handsUp = a.fists.busy() || a.fists.guarding();
        if (a.react) a.react->setHandsBusy(handsUp, handsUp);
        if (a.react && !a.fall.grounded()) a.react->layer(dt, a.pose);
    }
}

// After everybody's gait, floor and fists. The order was measured: feet are
// settled last, because Brush turns the hips (docs/touch/brush.md).
void Crowd::touch(float dt, const BrushBody* player) {
    m_brushBodies.clear();
    for (Actor& a : m_actors) {
        const float pace = (a.gait <= 0) ? a.ctrl.config.walkSpeed : a.ctrl.config.jogSpeed;
        m_brushBodies.push_back({ &a.brush, &a.rig, &a.pose, a.ctrl.state().velocity, a.steer * pace,
                                  a.mass(), a.fall.active() || a.foe >= 0 || a.fists.busy() });
    }
    if (player) m_brushBodies.push_back(*player);
    brushAll(m_brushBodies.data(), (int)m_brushBodies.size(), dt);
    m_bodies.settle(dt);
    for (Actor& a : m_actors) skin(a);
}

// One mesh, every body: the pose belongs to this person's rig and the mesh is
// scaled onto it from its own bind pose, so the feet the gait planted are the
// feet you see.
void Crowd::skin(Actor& a) {
    const float meshScale = (m_rig && m_rig->scale > 0.01f) ? m_rig->scale : 1.0f;
    a.pose.skinningMatrices(m_rig->skel, a.rig.scale / meshScale, a.bones);
    fistClench(*m_rig, a.fists, a.bones);
}

bool Crowd::shapeOf(int entity, BodyShape& out) {
    if (entity == 0) {
        if (!m_hero.rig || !m_hero.present || m_hero.pose->worldPos.empty()) return false;
        out = shapeAt(*m_hero.rig, *m_hero.pose, m_playerPos);
        return true;
    }
    const Actor* f = find(entity);
    if (!f || f->pose.worldPos.empty()) return false;
    out = shapeAt(f->rig, f->pose, f->pos());
    return true;
}

// ---------------------------------------------------------------------------
//  Fists
// ---------------------------------------------------------------------------
// One punch that has touched one body. The impulse goes straight into the
// knockdown solver, which is the same door a car bumper uses: what happens next -
// nothing, a stagger, the pavement - is decided there by this body's own mass and
// how quickly its own feet move.
static void landPunch(Body& v, const FistHit& s, PunchHit& out) {
    const float J = s.impulse * ((s.guarded && v.fists) ? v.fists->cfg.guardLet : 1.0f);
    out.by = s.by;
    out.guarded = s.guarded;
    out.damage = J * kDamagePerImpulse;
    out.where = s.point;
    if (v.health) {
        const float had = *v.health;
        *v.health = std::max(0.0f, had - out.damage);
        out.took = had - *v.health;
        out.fatal = had > 0.0f && *v.health <= 0.0f;
    }
    if (v.fists) v.fists->takeHit(s.guarded ? 0.25f : 0.85f);
    if (v.wounds && !s.guarded)
        v.wounds->hit(hitZoneOf(s.part), WoundKind::Blunt, J * 3.2f, sideOf(s.part));

    if (s.guarded) {
        // Blocked: it still moves you, it just does not take your balance.
        v.ctrl->addImpulse(s.dir * (J / std::max(v.phys->mass, 1.0f)));
        return;
    }

    const HitResult r = v.fall->hit(*v.ctrl, s.dir * J, clampf(s.height, 0.05f, v.phys->height));
    out.staggered = (r == HitResult::Stagger);
    out.knockedDown = (r == HitResult::Fall);

    // Out of it. Not because the punch was big enough to throw a body around -
    // it never is - but because a body with nothing left does not catch itself,
    // and that is what going down actually is.
    if (v.health && *v.health <= 0.0f && !v.fall->grounded()) {
        v.fall->knock(*v.ctrl, s.dir * (v.fall->cfg.minKnockSpeed * 1.25f),
                      v.phys->height * 0.70f);
        out.knockedDown = true;
    }
}

// Being hit is an argument. Whether you take it up depends on how you are built
// and how it is going: size, nerve, and what is left of you.
void Crowd::offended(Actor& a, int attacker, const Vec3& attackerPos, float attackerMass,
                     const PunchHit& h) {
    a.flinch = 1.0f;
    if (a.foe == attacker) return;
    const float odds = a.nerve * saturate(a.health * 0.01f) *
                       clampf(a.phys.mass / std::max(attackerMass, 1.0f), 0.5f, 1.6f);
    if (odds > 0.42f && !h.knockedDown) {
        startFight(a, attacker, attackerPos);
    } else {
        a.foe = -1;
        a.fleeTimer = 5.0f;
        a.fleeFrom = attackerPos;
        a.idleTimer = 0.0f;
    }
}

// A strike of somebody who has no body here. The fist is swept from Strike::from
// to Strike::pos against the skin of everybody: touching counts, near does not.
PunchHit Crowd::resolvePunch(int attacker, const Vec3& attackerPos, float attackerMass,
                             const Melee::Strike& s) {
    PunchHit out;
    if (!s.live) return out;
    const float ball = 0.038f;
    Actor* best = nullptr;
    float bestT = 2.0f;
    TouchContact at;
    for (Actor& a : m_actors) {
        if (a.entity == attacker || a.pose.worldPos.empty()) continue;
        if (lengthXZ(Vec3(s.pos.x - a.pos().x, 0.0f, s.pos.z - a.pos().z)) > 1.6f) continue;
        float t;
        TouchContact c;
        if (!sweepBall(shapeAt(a.rig, a.pose, a.pos()), s.from, s.pos, ball, t, c) || t >= bestT) continue;
        bestT = t; best = &a; at = c;
    }
    if (!best) return out;

    FistHit h;
    h.by = attacker; h.who = best->entity;
    h.hand = s.hand; h.kind = s.kind; h.part = at.b;
    h.normal = at.normal; h.dir = s.dir; h.speed = s.speed; h.impulse = s.impulse;
    h.point = lerp(s.from, s.pos, bestT) - at.normal * ball;
    h.height = std::max(h.point.y - best->pos().y, 0.05f);
    h.guarded = at.b >= Part::UpperArmL && at.b <= Part::HandR &&
                best->fists.guarding() && !best->fall.grounded();
    BodyEvent e;
    e.kind = BodyEventKind::Punch;
    e.part = h.part; e.point = h.point;
    e.impulse = h.dir * (h.impulse * (h.guarded ? best->fists.cfg.guardLet : 1.0f));
    if (best->react) best->react->hit(best->pose, e);

    Body v;
    v.ctrl = &best->ctrl; v.fall = &best->fall; v.fists = &best->fists;
    v.phys = &best->phys; v.health = &best->health;
    landPunch(v, h, out);
    out.entity = best->entity;
    offended(*best, attacker, attackerPos, attackerMass, out);
    return out;
}

void Crowd::setPlayerBody(const CrowdPlayer& p) {
    m_hero = p;
    if (m_heroReact || !p.rig || !p.phys) return;
    m_heroReact = std::make_shared<HitReact>();
    m_heroReact->init(p.rig, *p.phys, 0xF158u);
}

void Crowd::playerReact(float dt) {
    if (!m_heroReact || m_hero.pose->worldPos.empty()) return;
    const bool busy = !m_hero.hands || m_hero.fists->busy() || m_hero.fists->guarding();
    m_heroReact->setHandsBusy(busy, busy);
    m_heroReact->layer(dt, *m_hero.pose);
}

void Crowd::playerPunch(bool heavy, const Vec3& look) {
    if (!m_hero.rig) return;
    Melee& me = *m_hero.fists;
    m_heroFoe = -1;
    const Vec3 f = normalizeSafe(Vec3(look.x, 0.0f, look.z), Vec3(0, 0, 1));
    float best = 1.0e9f;
    for (const Actor& a : m_actors) {
        const Vec3 d(a.pos().x - m_playerPos.x, 0.0f, a.pos().z - m_playerPos.z);
        const float len = lengthXZ(d);
        if (len > 1.7f || a.fall.grounded() || dot(d, f) < 0.60f * len) continue;
        const float score = len + 0.8f * (1.0f - dot(d, f) / std::max(len, 0.01f));
        if (score < best) { best = score; m_heroFoe = a.entity; }
    }
    BodyShape s;
    m_hero.aim->plan = !heavy ? PunchKind::Jab : m_hero.aim->rnd() < 0.5f ? PunchKind::Cross : PunchKind::Hook;
    if (m_heroFoe >= 0 && !m_hero.pose->worldPos.empty() && shapeOf(m_heroFoe, s))
        fistThrow(*m_hero.aim, me, *m_hero.rig, *m_hero.pose, m_hero.yaw, s, true, &look);
    else
        me.throwPunch(heavy);
}

void Crowd::playerAim(float dt) {
    BodyShape s;
    if (!m_hero.rig || !m_hero.hands || m_heroFoe < 0 || m_hero.pose->worldPos.empty() ||
        !shapeOf(m_heroFoe, s)) return;
    fistAim(*m_hero.aim, *m_hero.fists, *m_hero.rig, *m_hero.pose, m_hero.yaw, s, dt);
    if (Actor* f = find(m_heroFoe))
        if (f->foe == 0)
            fistGuard(f->fists, f->rig, f->pose, f->ctrl.state().yaw, *m_hero.aim, *m_hero.fists);
}

// Everybody near a raised fist, once, with every pose of the frame finished. A
// fist that meets skin stops there, and that is the hit; nothing else is.
float Crowd::resolveFight(Character& player, Knockdown& playerFall, Melee& playerFists,
                          const Physique& playerBody, float& playerHealth,
                          BodyWounds* playerWounds) {
    static constexpr int kMen = 24;
    m_punches.clear();
    FistMan men[kMen];
    Actor* act[kMen] = {};
    int n = 0;

    const bool heroIn = m_hero.rig && m_hero.present && !m_hero.pose->worldPos.empty();
    if (!m_hero.rig && playerFists.strike().live) {     // no body given: the bare strike
        const Melee::Strike ps = playerFists.strike();
        const PunchHit p = resolvePunch(0, player.state().pos, playerBody.mass, ps);
        if (p.entity >= 0) {
            m_punches.push_back(p);
            playerFists.consumeStrike();
            playerFists.reportContact();
        }
    }
    const auto raised = [](const Melee& f) { return f.busy() || f.guardWeight() > 0.05f; };
    if (heroIn) {
        FistMan& m = men[n++];
        m.id = 0; m.rig = m_hero.rig; m.pose = m_hero.pose;
        m.fists = m_hero.hands ? &playerFists : nullptr;
        m.state = m_hero.aim; m.react = m_heroReact.get();
        m.pos = player.state().pos; m.yaw = player.state().yaw; m.down = playerFall.grounded();
    }
    const auto add = [&](Actor& a) {
        act[n] = &a;
        FistMan& m = men[n++];
        m.id = a.entity; m.rig = &a.rig; m.pose = &a.pose; m.fists = &a.fists;
        m.state = &a.aim; m.react = a.react.get();
        m.pos = a.pos(); m.yaw = a.ctrl.state().yaw; m.down = a.fall.grounded();
    };
    // The fighters first, then whoever stands in their way.
    for (Actor& a : m_actors)
        if (n < kMen && !a.pose.worldPos.empty() && (a.foe >= 0 || raised(a.fists))) add(a);
    const int fighters = n;
    for (Actor& a : m_actors) {
        if (a.foe >= 0 || raised(a.fists)) continue;
        bool near = false;
        for (int i = 0; i < fighters && !near; ++i)
            near = (act[i] || (m_hero.hands && raised(playerFists))) && lengthXZ(men[i].pos - a.pos()) < 2.4f;
        if (near && n < kMen && !a.pose.worldPos.empty()) add(a);
        else a.aim.seen = false;
    }
    if (fighters == (heroIn ? 1 : 0) && !(heroIn && m_hero.hands && raised(playerFists))) {
        if (heroIn) m_hero.aim->seen = false;
        return 0.0f;
    }

    FistHit hits[kMen];
    const int got = fistMeet(men, n, m_dt, hits, kMen);
    float playerDamage = 0.0f;
    for (int k = 0; k < got; ++k) {
        const FistHit& h = hits[k];
        PunchHit out;
        out.entity = h.who;
        Body v;
        if (Actor* a = act[h.whoIndex]) {
            v.ctrl = &a->ctrl; v.fall = &a->fall; v.fists = &a->fists;
            v.phys = &a->phys; v.health = &a->health;
            landPunch(v, h, out);
            const Actor* by = act[h.byIndex];
            offended(*a, h.by, men[h.byIndex].pos, by ? by->mass() : playerBody.mass, out);
        } else {
            v.ctrl = &player; v.fall = &playerFall; v.fists = &playerFists;
            v.phys = &playerBody; v.health = &playerHealth; v.wounds = playerWounds;
            landPunch(v, h, out);
            playerDamage += out.damage;
        }
        m_punches.push_back(out);
    }
    for (int i = 0; i < n; ++i) if (act[i]) skin(*act[i]);      // arms have moved
    return playerDamage;
}

bool Crowd::knockDown(int entity, const Vec3& dv, float height) {
    for (Actor& a : m_actors) {
        if (a.entity != entity) continue;
        if (a.fall.grounded()) return false;
        // A bumper is not always the pavement: strike() lets a parking
        // nudge stay a stagger and only takes the legs away once the
        // bodywork is really arriving.
        const HitResult r = a.fall.strike(a.ctrl, dv, height);
        if (r == HitResult::None) return false;
        // Whatever hit that hard also hurt, and they will want to be somewhere
        // else once they are up again.
        a.flinch = 1.0f;
        a.foe = -1;
        a.fleeTimer = 5.0f;
        a.fleeFrom = Vec3(a.pos().x - dv.x, 0.0f, a.pos().z - dv.z);
        a.idleTimer = 0.0f;
        return true;
    }
    return false;
}

int Crowd::down() const {
    int n = 0;
    for (const Actor& a : m_actors) if (a.fall.grounded() ||
                                        a.fall.phase() == FallPhase::Falling) ++n;
    return n;
}

int Crowd::staggering() const {
    int n = 0;
    for (const Actor& a : m_actors) if (a.fall.staggering()) ++n;
    return n;
}

int Crowd::fighting() const {
    int n = 0;
    for (const Actor& a : m_actors) if (a.foe >= 0) ++n;
    return n;
}

void Crowd::applyHit(int entity, const Vec3& shooterPos, float damage, Vec3 impulse) {
    for (Actor& a : m_actors) {
        if (a.entity != entity) continue;
        Vec3 away = normalizeSafe(Vec3(a.pos().x - shooterPos.x, 0.0f, a.pos().z - shooterPos.z),
                                  Vec3(0, 0, 1));
        a.health -= damage;
        a.flinch = 1.0f;
        a.foe = -1;
        a.fleeTimer = 4.5f;
        a.fleeFrom = Vec3(shooterPos.x, 0.0f, shooterPos.z);
        a.ctrl.addImpulse(away * clampf(damage * 0.02f, 0.25f, 1.8f));
        a.idleTimer = 0.0f;

        // The catalogue impulse is what a ragdoll would take. The feet
        // need more than that before they lose a step, so a round is
        // scaled into the same currency a punch already uses. A call
        // with no impulse (a parked nudge, debris after strike) stays
        // a flinch.
        Vec3 shove = impulse;
        shove.y = 0.0f;
        if (lengthXZ(shove) < 0.5f)
            shove = away * clampf(damage * 0.45f, 0.0f, 40.0f);
        const float j = lengthXZ(shove);
        if (j >= 8.0f && !a.fall.active())
            a.fall.hit(a.ctrl, shove * 3.2f, a.chestHeight());
        return;
    }
}

bool Crowd::attention(const Vec3& from, float yaw, float maxDist, Vec3& outDir) const {
    const Vec3 fwd(std::sin(yaw), 0.0f, std::cos(yaw));
    float best = maxDist;
    bool found = false;
    Vec3 at;
    for (const Actor& a : m_actors) {
        if (a.fall.grounded()) continue;
        const Vec3 d(a.pos().x - from.x, 0.0f, a.pos().z - from.z);
        const float dist = lengthXZ(d);
        if (dist < 0.40f || dist > maxDist) continue;
        if (dot(d, fwd) < 0.20f * dist) continue;
        if (dist < best) {
            best = dist;
            at = a.pos() + Vec3(0.0f, a.phys.height * 0.86f, 0.0f);
            found = true;
        }
    }
    if (!found) return false;
    outDir = normalizeSafe(at - from, fwd);
    return true;
}

} // namespace pm
