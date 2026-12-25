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
        a.carriage.setHeightQuery(fn, user);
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

void Crowd::setFallBodies(FallMaker make, void* user) {
    for (Actor& a : m_actors)
        a.fall.setFallBody(make ? make(user, a) : nullptr);
}

void Crowd::setRise(RiseMaker make, void* user) {
    for (Actor& a : m_actors)
        a.fall.setRise(make ? make(user, a) : nullptr);
}

void Crowd::setSteps(StepMaker make, void* user) {
    for (Actor& a : m_actors)
        a.fall.setSteps(make ? make(user, a) : nullptr);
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
                if (top <= gy + 0.02f || (2.0f * o.half.y) >= Obstacle::kFloorMax) continue;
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
        const float mm = m_wetWorld ? m_wetWorld->depthMM(p.x, p.z) : 0.0f;
        a.ctrl.setWade(mm);
        a.ctrl.setTraction(combinedTraction(shoeGrip(m_weatherT, m_wetWorld, mm, s.feel.surface, a.rain.roof), feel));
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
        a.carriage.init(&a.rig);
        a.ownWalk = (seed + (uint32_t)i * 3571u) | 1u;
        a.carriage.setBody(a.shape, a.phys, a.ownWalk);
        a.carriage.setHeightQuery(m_heightFn, m_heightUser);
        a.gaitOwn = a.loco.cfg;
        a.moveOwn = a.ctrl.config;
        a.loco.cfg = a.carriage.gait(a.gaitOwn);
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
        a.carriage.setBody(a.shape, a.phys, a.ownWalk);     // also while they lie: that is how the manner comes back softly
        plantOnGround(a);
        a.ctrl.setWind(m_wind);
        Vec3 p = a.pos();

        a.pushedT = std::max(0.0f, a.pushedT - dt);
        if (m_wetWorld) feelRain(a, dt);
        a.goalTimer -= dt;
        a.punchTimer -= dt;
        if (a.scareT > 0.0f && (a.scareT -= dt) <= 0.0f && a.foe < 0 && !a.held) {
            a.fleeTimer = std::max(a.fleeTimer, lerpf(5.5f, 3.0f, a.nerve));
            a.fleeFrom = a.scareFrom;
            a.fleePick = 0.0f;
        }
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
        float stroll = 1.0f;        // of a walk: this many of their walking speeds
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
                a.fleePick -= dt;
                if (a.fleePick <= 0.0f || lengthXZ(a.fleeDir) < 0.5f) {
                    a.fleeDir = wayOut(a);
                    a.fleePick = 0.35f;
                }
                desired = a.fleeDir;
                if (a.fleeTimer <= 0.0f) {
                    // Out of breath and out of danger. They do not go back to the
                    // errand that led past it, and they do not keep running: a
                    // quick walk somewhere else that slows as the fright goes.
                    a.fleeDir = Vec3();
                    a.ped.path.clear();
                    a.ped.phase = PedPhase::Walk;
                    a.ped.crossing = -1;
                    a.ped.rethink = 0.0f;
                    a.ped.fright = 1.0f;
                }
                a.goal = p + desired * 12.0f;
                gait = 2;
                a.idleTimer = 0.0f;
            } else if (a.huffT > 0.0f) {
                // Turned to whoever it was, until it is said or he is gone.
                a.huffT -= dt;
                if (a.huffWho == 0) a.huffAt = playerPos;
                const Vec3 to(a.huffAt.x - p.x, 0.0f, a.huffAt.z - p.z);
                if (lengthXZ(to) > 9.0f) a.huffT = 0.0f;
                else if (lengthXZ(to) > 0.2f) a.ctrl.setAimLock(true, std::atan2(to.x, to.z));
                a.glanceAt = a.huffAt; a.glanceT = std::max(a.glanceT, 0.3f);
                desired = Vec3();
            } else if (a.held) {
                desired = normalizeSafe(a.heldGo, Vec3());
                stroll = lengthXZ(a.heldGo) / std::max(a.ctrl.config.walkSpeed, 0.5f);
                gait = 0;
            } else if (m_wetWorld && rainErrand(a, dt, p, desired, gait, stroll)) {
                a.goal = p + desired * 4.0f;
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
                if (a.ped.phase == PedPhase::Wait && !a.ped.stood) findRoomAtKerb(a);
                pedestrianStep(a.ped, m_city, p, a.radius,
                               a.ctrl.config.walkSpeed, dt, m_rng, drive);
                desired = drive.desired;
                gait = drive.gait;
                stroll = drive.pace;
                // Out in it, with nothing overhead: not at a stroll.
                if (a.rain.falls > 0.02f && gait <= 0 && a.ped.phase == PedPhase::Walk)
                    stroll *= 1.0f + a.rain.falls * lerpf(0.22f, 0.55f, a.ped.traits.haste);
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
                        normalizeSafe(a.ped.spot - p, Vec3())) > 0.7f) {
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
                if (drive.square)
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
        for (Actor::Pass& s : a.passing) s.t = std::max(0.0f, s.t - dt);
        const bool hurry = haveFoe || a.fleeTimer > 0.0f || a.ped.phase == PedPhase::Dodge;
        Vec3 target;
        // A quick walk is the bottom of the next gait: the legs decide by the
        // speed whether that is walking, the controller only knows its three.
        float pace = (gait <= 0) ? a.ctrl.config.walkSpeed * stroll
                   : (gait == 1) ? a.ctrl.config.jogSpeed
                                 : a.ctrl.config.sprintSpeed;
        if (gait <= 0 && stroll > 1.0f) gait = 1;
        const float unit = (gait <= 0) ? a.ctrl.config.walkSpeed
                         : (gait == 1) ? a.ctrl.config.jogSpeed
                                       : a.ctrl.config.sprintSpeed;
        // The same legs in another gear are still going at the same speed.
        if (unit != a.steerPace) {
            a.steer = clampLength(a.steer * (a.steerPace / std::max(unit, 0.3f)), 1.0f);
            a.steerPace = unit;
        }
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
            float brake = 1.0f;
            Vec3 corr = avoidance(a, i, dir, pace, playerPos, playerVel,
                                  playerRadius, brake, a.passBias);
            if (raining() && !hurry) {
                const float side = roundPuddle(a, dir, pace, keepKerb, dt);
                corr += Vec3(dir.z, 0.0f, -dir.x) * side;
            }
            if (offKerb(dir * pace + corr) && !offKerb(dir))
                corr = dir * std::min(dot(corr, dir), 0.0f);
            // The brake is on the way forward, not on the step aside: easing
            // off AND shrinking the side-step made two people meeting in a
            // doorway lean on each other at a crawl, neither able to get out
            // of the other's way.
            a.aside = dampV(a.aside, corr, hurry ? 20.0f : 12.0f, dt);
            a.easeOff = damp(a.easeOff, brake, hurry ? 20.0f : 12.0f, dt);
            target = (dir * (pace * a.easeOff) + a.aside) * (std::min(wantLen, 1.0f) /
                                                     std::max(unit, 0.3f));
            // Round somebody, not past them at a run: a step aside turns the
            // walk, it does not add to it.
            const float tl = lengthXZ(target), most = std::min(1.0f, pace * 1.06f / std::max(unit, 0.3f));
            if (tl > most) target = target * (most / tl);
            if (m_obs) target = alongFaces(a, target, dir);
        } else if (!haveFoe) {
            a.aside = Vec3();
            a.easeOff = 1.0f;
            // Standing - at a kerb, at a window, talking. Somebody walking
            // straight at you is not a collision to be had, it is a half step
            // out of their way, taken sideways with the body still facing
            // whatever it was facing. Only for what will actually arrive soon:
            // a stood crowd that shuffled for everybody passing ten metres off
            // would never be still.
            float brake = 1.0f;
            pace = a.ctrl.config.walkSpeed;
            Vec3 corr = avoidance(a, i, Vec3(), pace, playerPos, playerVel,
                                  playerRadius, brake, a.passBias, 1.6f);
            if (offKerb(corr)) corr = -corr;          // the pavement side, then
            if (offKerb(corr)) corr = Vec3();
            const float cl = lengthXZ(corr);
            if (cl > 0.25f)
                target = corr * (std::min(cl, pace * 0.75f) / (cl * std::max(unit, 0.3f)));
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
        a.steer = dampV(a.steer, target, hurry ? 16.0f : 6.5f, dt);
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

        a.loco.cfg = a.carriage.gait(a.gaitOwn);
        a.ctrl.config = a.carriage.tune(a.moveOwn);
        a.ctrl.update(a.steer * a.carriage.stairPace(), gait, dt);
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
Vec3 Crowd::avoidance(Actor& a, int self, const Vec3& dir, float pace,
                      const Vec3& playerPos, const Vec3& playerVel,
                      float playerRadius, float& brake, float& passBias,
                      float horizon) const {
    const float kHorizon  = horizon; // s: a pavement, not a motorway
    const float kPersonal = 0.20f;   // shoulder room on top of the two bodies
    const float kClear    = 0.24f;   // how wide of a box a person steps

    const Vec3 p = a.pos();
    const Vec3 u = dir * pace;
    const float reach = pace * kHorizon + 4.0f;
    brake = 1.0f;

    // Two people on the left do not ask for twice the step two would: on either
    // side the one who asks for most is answered, and that answers the rest.
    const Vec3 across0(dir.z, 0.0f, -dir.x);
    const bool walking = lengthXZ(dir) > 0.5f;
    float toRight = 0.0f, toLeft = 0.0f, faster0 = 0.0f, slower0 = 0.0f;
    Vec3 sum;
    auto add = [&](const Vec3& c) {
        if (!walking) { sum += c; return; }
        const float s = dot(c, across0), f = dot(c, dir);
        toRight = std::max(toRight, s);  toLeft = std::min(toLeft, s);
        faster0 = std::max(faster0, f);  slower0 = std::min(slower0, f);
    };
    // The side this one is passed on: `o` is how far right of my path they go
    // by, `keep` where the rule tips. Once taken it is kept until they are
    // plainly over on the side I am heading for.
    auto sideOf = [&](int who, float o, float keep, float R) {
        Actor::Pass* slot = &a.passing[0];
        for (Actor::Pass& s : a.passing) {
            if (s.who == who && s.t > 0.0f) {
                if (s.side > 0.0f ? o > keep + 0.45f * R : o < keep - 0.45f * R) s.side = -s.side;
                s.t = 0.6f;
                return s.side;
            }
            if (s.t < slot->t) slot = &s;
        }
        slot->who = who;
        slot->t = 0.6f;
        slot->side = (o > keep) ? -1.0f : 1.0f;
        return slot->side;
    };

    const bool onPavement = m_city.walk && m_city.walk->valid() && !a.ped.crossingNow();

    auto passBody = [&](int who, const Vec3& q, const Vec3& w, float rb, float share) {
        const Vec3 x(q.x - p.x, 0.0f, q.z - p.z);
        const float dist = lengthXZ(x);
        if (dist > reach || dist < 1.0e-4f) return;
        // Whoever stands there has no eyes in his back: he is touched first.
        if (a.unaware) return;
        const float yaw = a.ctrl.state().yaw;
        if (!walking && dist > a.radius + rb + 0.04f && x.x * std::sin(yaw) + x.z * std::cos(yaw) < -0.5f * dist) return;
        const Vec3 v(u.x - w.x, 0.0f, u.z - w.z);
        const float vv = v.x * v.x + v.z * v.z;
        const float b = x.x * v.x + x.z * v.z;
        const float R = a.radius + rb + kPersonal;
        // Somebody ahead going the same way. Their back comes nearer so slowly
        // that the time to contact says nothing, and it is not a collision but a
        // choice: fall in behind at a walking distance, or go past for good.
        const float same = dot(w, dir);
        const float along = dot(x, dir);
        if (along > 0.0f && same > 0.35f * pace && same > 0.7f * lengthXZ(w)) {
            const Vec3 r(dir.z, 0.0f, -dir.x);
            const float across = dot(x, r);
            const float clear = a.radius + rb + 0.12f;
            const float gap = along - a.radius - rb;
            const float faster = pace - same;
            if (std::fabs(across) >= clear || gap > 4.0f || faster < -0.05f) return;
            const float hold = same + clampf((gap - 0.75f) * 0.7f, -0.5f, 2.0f);
            if (faster > 0.22f && gap < 1.2f + 2.2f * faster) {
                // Past them on the side they leave more of, the left when it is even.
                const float side = sideOf(who, across, -0.06f, R);
                const float need = clear + 0.06f + side * across;
                add(r * (side * std::min(need / clampf(gap / faster, 0.6f, 2.5f) + 0.10f, 0.55f * pace)));
            }
            brake = std::min(brake, clampf(hold / std::max(pace, 0.3f), 0.25f, 1.0f));
            return;
        }
        if (vv < 1.0e-4f || b <= 0.0f) {
            // Not closing - walking alongside, or already drawing apart. Only
            // a shoulder actually IN the other one gets anything, and then
            // just a drift apart: two people walking together at a hand's
            // width is fine, two people walking together inside each other is
            // the collision pass doing the steering's job every frame.
            const float touch = a.radius + rb + 0.04f;
            if (dist < touch)
                add(x * (-share * pace * 0.45f * (touch - dist) / (touch * dist)));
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
            const float side = sideOf(who, dot(x, e), keep, R);
            const float inside = saturate(1.0f - (dist - a.radius - rb) / kPersonal);
            add(e * (side * share * pace * (0.35f + 0.45f * inside)));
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
        const float side = sideOf(who, o, keep, R);
        const float need = (side > 0.0f) ? (o + R) : (R - o);
        // Faded in over the far edge of the horizon, so somebody walking into
        // range does not arrive as a step change in the steering.
        const float ramp = saturate((kHorizon - t) / 0.9f);
        add(e * (side * share * ramp * need / std::max(t, 0.35f)));

        // Too late to steer round it cleanly: slow down, the way people do
        // when they have left it late.
        if (t < 0.9f && dot(x, dir) > 0.0f)
            brake = std::min(brake, std::max(lerpf(1.0f, 0.35f, (1.0f - t / 0.9f) * square), with));
    };

    // The same side rule for a box: project its corners onto my path and
    // across it, and step past whichever end is nearer.
    struct Block { float aMin, aMax, sMin, sMax, hit; Vec3 d; float sp; Vec3 at; };
    constexpr int kBlocks = 24;
    Block blocks[kBlocks];
    int   nBlocks = 0;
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
        // Wholly behind, or wholly off to one side: most of the street is.
        if (dot(rel, d) < -span - a.radius ||
            std::fabs(dot(rel, e)) > span + a.radius + kClear + 4.0f) return;

        // Only the part of it that lies in the next few steps. A facade met at a
        // slant reaches thirty metres on and twenty across, and none of that is
        // in anybody's way: taken whole, it sends people round the far end of
        // the block, or into the planter in front of it.
        struct Pt { float a, s; };
        Pt poly[8], cut[8];
        int n = 4;
        for (int k = 0; k < 4; ++k) {
            const Vec3 corner = rel + f * ((k < 2) ? hl : -hl) + r * ((k == 1 || k == 2) ? hw : -hw);
            poly[k] = {dot(corner, d), dot(corner, e)};
        }
        const float far0 = sp * kHorizon + 1.0f;
        auto clip = [&](float na, float ns, float lim) {    // keep na*a + ns*s <= lim
            int m = 0;
            for (int k = 0; k < n; ++k) {
                const Pt& u0 = poly[k]; const Pt& u1 = poly[(k + 1) % n];
                const float h0 = na * u0.a + ns * u0.s - lim, h1 = na * u1.a + ns * u1.s - lim;
                if (h0 <= 0.0f && m < 8) cut[m++] = u0;
                if ((h0 < 0.0f && h1 > 0.0f) || (h0 > 0.0f && h1 < 0.0f)) {
                    const float q = h0 / (h0 - h1);
                    if (m < 8) cut[m++] = {u0.a + (u1.a - u0.a) * q, u0.s + (u1.s - u0.s) * q};
                }
            }
            n = m;
            for (int k = 0; k < n; ++k) poly[k] = cut[k];
        };
        clip(-1.0f, 0.0f, a.radius);
        clip(1.0f, 0.0f, far0);
        if (n == 0) return;                                 // behind, or not yet
        float aMin = 1e9f, aMax = -1e9f, sMin = 1e9f, sMax = -1e9f;
        for (int k = 0; k < n; ++k) {
            aMin = std::min(aMin, poly[k].a); aMax = std::max(aMax, poly[k].a);
            sMin = std::min(sMin, poly[k].s); sMax = std::max(sMax, poly[k].s);
        }
        // Walking along its face is not walking into it: beside a wall a
        // person keeps a hand's width, or two people never pass on a pavement.
        const float grow = a.radius + (aMin < a.radius ? 0.05f : kClear);
        sMin -= grow; sMax += grow;
        if (sMin > 4.0f || sMax < -4.0f || nBlocks >= kBlocks) return;
        // Where the body itself would meet it, if it would.
        clip(0.0f, 1.0f, grow);
        clip(0.0f, -1.0f, grow);
        float hit = 1e9f;
        for (int k = 0; k < n; ++k) hit = std::min(hit, poly[k].a - a.radius);
        aMin -= a.radius; aMax += a.radius;
        blocks[nBlocks++] = {aMin, aMax, sMin, sMax, hit, d, sp, Vec3(c.x, 0.0f, c.z)};
    };

    // Once everything that stands in the way is known: a bench hard by a planter,
    // or a post a foot from a wall, is ONE thing to go round. Asked one at a time
    // the first says left, the second says right, and the walker stands between
    // them leaning on both.
    auto passBlocks = [&]() {
        const Block* first = nullptr;
        for (int k = 0; k < nBlocks; ++k) {
            const Block& b = blocks[k];
            if (b.hit > b.sp * kHorizon) continue;
            if (!first || b.hit < first->hit) first = &b;
        }
        if (!first) return;                                 // the path already clears them
        float sMin = first->sMin, sMax = first->sMax, aMin = first->aMin, aMax = first->aMax;
        bool in[kBlocks] = {};
        in[first - blocks] = true;
        for (bool more = true; more;) {
            more = false;
            for (int k = 0; k < nBlocks; ++k) {
                const Block& b = blocks[k];
                if (in[k] || b.sMin > sMax || b.sMax < sMin ||
                    b.aMin > aMax + 0.5f || b.aMax < aMin - 0.5f) continue;
                in[k] = more = true;
                sMin = std::min(sMin, b.sMin); sMax = std::max(sMax, b.sMax);
                aMin = std::min(aMin, b.aMin); aMax = std::max(aMax, b.aMax);
            }
        }
        const Vec3 d = first->d;
        const Vec3 e(d.z, 0.0f, -d.x);
        const float ahead = std::max(first->hit, 0.0f);

        // Right means ending up past its right-hand edge, which is a shift of
        // sMax; left is -sMin. The last choice gets a head start so a box
        // straight ahead is not gone round both ways in turn - for this
        // obstacle, not for the next one down the street.
        if (lengthXZ(first->at - a.passAt) > 2.5f) passBias = 0.0f;
        a.passAt = first->at;
        // The strip between a bollard and the traffic is not a way round it,
        // unless one is standing in it already.
        auto gutter = [&](float across) {
            Vec3 escape;
            return onPavement && ahead > 0.5f &&
                   m_city.walk->roadwayDepth(p + d * ahead + e * across, escape) > 0.0f
                   ? 2.0f : 0.0f;
        };
        const float right = sMax - 0.5f * passBias + gutter(sMax + 0.35f);
        const float left  = -sMin + 0.5f * passBias + gutter(sMin - 0.35f);
        const float side  = (right <= left) ? 1.0f : -1.0f;
        const float shift = (side > 0.0f) ? sMax : -sMin;
        passBias = side;
        const float t = ahead / first->sp;
        add(e * (side * std::min(shift / std::max(t, 0.45f), pace * 1.4f + 0.6f)));
        // Right up against the face of it: ease off while the side-step takes.
        // Alongside it (the face already behind the chest) is just walking.
        if (first->hit >= 0.0f && first->hit < 0.35f)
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
        passBody(b.entity, b.pos(), b.ctrl.state().velocity, b.radius, helps ? 0.7f : 1.0f);
    }
    // The player does not avoid anybody, so the crowd takes the whole miss.
    if (const LowBody* low = m_floor.low(0)) {
        Vec3 c, f;
        float hl, hw;
        FloorPeople::box(*low, c, f, hl, hw);
        if (a.foe != 0) passBox(c, f, hl, hw, Vec3());
    } else if (a.foe != 0) passBody(0, playerPos, playerVel, playerRadius, 1.0f);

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
        // The whole street is not asked about every frame: what stands within
        // reach and a few steps more is remembered until those are walked.
        const float gone = std::fabs(p.x - a.nearAt.x) + std::fabs(p.z - a.nearAt.z);
        if (a.nearFrom != m_obs || a.nearOf != m_obs->size() || gone + reach > a.nearReach ||
            ++a.nearAge > 30) {
            a.nearFrom = m_obs;
            a.nearOf = m_obs->size();
            a.nearAt = p;
            a.nearReach = reach + 3.0f;
            a.nearAge = 0;
            a.nearBy.clear();
            for (size_t k = 0; k < m_obs->size(); ++k) {
                const Obstacle& o = (*m_obs)[k];
                if (o.blocksBody() && std::fabs(o.center.x - p.x) - o.half.x < a.nearReach &&
                    std::fabs(o.center.z - p.z) - o.half.z < a.nearReach) a.nearBy.push_back((int)k);
            }
        }
        for (const int k : a.nearBy) {
            const Obstacle& o = (*m_obs)[(size_t)k];
            if (std::fabs(o.center.x - p.x) - o.half.x > reach ||
                std::fabs(o.center.z - p.z) - o.half.z > reach || !o.blocksBody()) continue;
            const float top = o.center.y + o.half.y;
            if (p.y >= top - 0.12f && 2.0f * o.half.y < Obstacle::kFloorMax) continue;
            passBox(o.center, Vec3(0, 0, 1), o.half.z, o.half.x, Vec3());
        }
    }

    passBlocks();

    Vec3 corr = walking ? across0 * (toRight + toLeft) + dir * (faster0 + slower0) : sum;
    const float cl = lengthXZ(corr);
    const float cap = pace * 1.25f + 0.4f;
    if (cl > cap) corr = corr * (cap / cl);
    return corr;
}

// A kerb fills up like a kerb: whoever comes to one where somebody already stands
// on the place they had in mind stands beside them or behind, on the nearest
// place that is free. Everybody making for the same half metre is a scrum.
void Crowd::findRoomAtKerb(Actor& a) const {
    Ped& me = a.ped;
    const Vec3 over = normalizeSafe(me.toKerb - me.fromKerb, Vec3(0, 0, 1));
    const Vec3 side(over.z, 0.0f, -over.x);
    const Vec3 base = me.fromKerb - over * (0.40f + 0.55f * me.lane);
    const Vec3 p = a.pos();
    auto room = [&](const Vec3& at) {
        float least = 1e9f;
        for (const Actor& b : m_actors) {
            if (&b == &a || b.fall.active()) continue;
            const float need = a.radius + b.radius + 0.12f;
            // Those stood there, and those nearer to their own place than I am
            // to mine, were first.
            const bool still = b.ctrl.state().speed < 0.3f;
            if (still) least = std::min(least, lengthXZ(b.pos() - at) - need);
            if (b.ped.phase == PedPhase::Wait &&
                (b.ped.stood || lengthXZ(b.ped.spot - b.pos()) < lengthXZ(at - p)))
                least = std::min(least, lengthXZ(b.ped.spot - at) - need);
        }
        return least;
    };
    if (room(me.spot) >= -0.04f) return;
    static const float kAside[5] = { 0.0f, 0.68f, -0.68f, 1.36f, -1.36f };
    Vec3 best = me.spot, escape;
    float bestCost = 1e9f;
    for (int row = 0; row < 4; ++row)
        for (float s : kAside) {
            const Vec3 at = base - over * (0.62f * row) + side * s;
            if (m_city.walk->roadwayDepth(at, escape) > 0.0f || room(at) < 0.0f) continue;
            bool boxed = false;
            for (const int k : a.nearBy) {
                if (a.nearFrom != m_obs || a.nearOf != m_obs->size()) break;    // an old list
                const Obstacle& o = (*m_obs)[(size_t)k];
                boxed = boxed || (std::fabs(o.center.x - at.x) < o.half.x + a.radius + 0.05f &&
                                  std::fabs(o.center.z - at.z) < o.half.z + a.radius + 0.05f);
            }
            const float cost = lengthXZ(at - base) + 0.5f * lengthXZ(at - p);
            if (!boxed && cost < bestCost) { bestCost = cost; best = at; }
        }
    me.spot = best;
}

// Which way to run. Straight away from it is only the best answer in a field: in
// a street it is as often a wall or the traffic. Sixteen ways are looked down and
// the one that gets furthest away with nothing in it wins, the way they are
// already running first.
Vec3 Crowd::wayOut(const Actor& a) const {
    const Vec3 p = a.pos();
    const Vec3 away = normalizeSafe(Vec3(p.x - a.fleeFrom.x, 0.0f, p.z - a.fleeFrom.z), Vec3(0, 0, 1));
    const bool town = m_city.walk && m_city.walk->valid();
    const float kLook = 8.0f;
    Vec3 best = away;
    float bestScore = -1e9f;
    Vec3 escape;
    const bool running = lengthXZ(a.fleeDir) > 0.5f;
    for (int k = running ? -1 : 0; k < 16; ++k) {
        const float ang = k * (TWO_PI / 16.0f), c = std::cos(ang), s = std::sin(ang);
        const Vec3 d = (k < 0) ? a.fleeDir
                               : Vec3(away.x * c + away.z * s, 0.0f, away.z * c - away.x * s);
        float clear = kLook;
        if (m_obs)
            for (const Obstacle& o : *m_obs) {
                if (!o.blocksBody()) continue;
                const float top = o.center.y + o.half.y;
                if (p.y >= top - 0.12f && 2.0f * o.half.y < Obstacle::kFloorMax) continue;
                const float hx = o.half.x + a.radius + 0.05f, hz = o.half.z + a.radius + 0.05f;
                const float rx = o.center.x - p.x, rz = o.center.z - p.z;
                if (std::fabs(rx) > hx + kLook || std::fabs(rz) > hz + kLook) continue;
                float t0 = 0.0f, t1 = clear;
                auto slab = [&](float r, float h, float v) {
                    if (std::fabs(v) < 1.0e-4f) { if (std::fabs(r) > h) t1 = -1.0f; return; }
                    const float u0 = (r - h) / v, u1 = (r + h) / v;
                    t0 = std::max(t0, std::min(u0, u1));
                    t1 = std::min(t1, std::max(u0, u1));
                };
                slab(rx, hx, d.x);
                slab(rz, hz, d.z);
                // Leaning on it already counts only for the ways into it.
                if (t0 < t1 && (t0 > 0.0f || rx * d.x + rz * d.z > 0.0f)) clear = std::min(clear, t0);
            }
        float score = dot(d, away) * 1.1f + 1.5f * std::min(clear / 6.0f, 1.0f) +
                      0.3f * dot(d, a.fleeDir) + (k < 0 ? 0.3f : 0.0f);
        if (clear < 1.2f) score -= 1.5f;
        if (town) {
            if (m_city.walk->roadwayDepth(p + d * 2.0f, escape) > 0.0f) score -= 0.8f;
            if (m_city.walk->roadwayDepth(p + d * 4.5f, escape) > 0.0f) score -= 0.4f;
        }
        if (score > bestScore) { bestScore = score; best = d; }
    }
    return best;
}

// A shot, heard. Whoever is near runs, each when it has sunk in; further off
// they only walk faster and calm down on their own.
void Crowd::alarm(const Vec3& at, float radius) {
    for (Actor& a : m_actors) {
        const float d = lengthXZ(a.pos() - at);
        if (d > radius || a.foe >= 0 || a.fall.active()) continue;
        a.ped.fright = 1.0f;
        if (d > std::min(radius, 22.0f) || a.scareT > 0.0f) continue;
        a.scareFrom = Vec3(at.x, 0.0f, at.z);
        a.scareT = 0.12f + 0.35f * a.ped.lane + 0.02f * d;
    }
}

// Up against something, the way on is along it. Leaning into the corner of a
// bollard with the way round half a step to the side is a balance the feet never
// leave: whatever part of the step goes into the face is turned along it.
Vec3 Crowd::alongFaces(const Actor& a, Vec3 step, const Vec3& dir) const {
    const Vec3 p = a.pos();
    const float len = lengthXZ(step);
    if (len < 0.02f) return step;
    for (const int k : a.nearBy) {
        const Obstacle& o = (*m_obs)[(size_t)k];
        const float dx = p.x - clampf(p.x, o.center.x - o.half.x, o.center.x + o.half.x);
        const float dz = p.z - clampf(p.z, o.center.z - o.half.z, o.center.z + o.half.z);
        const float d2 = dx * dx + dz * dz, near = a.radius + 0.06f;
        if (d2 > near * near || d2 < 1.0e-8f || !o.blocksBody()) continue;
        const float top = o.center.y + o.half.y;
        if (p.y >= top - 0.12f && 2.0f * o.half.y < Obstacle::kFloorMax) continue;
        const Vec3 n = Vec3(dx, 0.0f, dz) * (1.0f / std::sqrt(d2));
        const float into = dot(step, n);
        if (into >= 0.0f) continue;
        Vec3 slide = step - n * into;
        const float sl = lengthXZ(slide);
        Vec3 t = (sl > 0.15f * len) ? slide * (1.0f / sl) : Vec3(n.z, 0.0f, -n.x);
        if (sl <= 0.15f * len) {
            // Square on: round it by the side already chosen.
            const Vec3 r(dir.z, 0.0f, -dir.x);
            if (dot(t, r * (a.passBias >= 0.0f ? 1.0f : -1.0f) + dir * 0.3f) < 0.0f) t = -t;
        }
        step = t * std::max(sl, 0.6f * len);
    }
    return step;
}

// ---------------------------------------------------------------------------
//  Collision
// ---------------------------------------------------------------------------
float Crowd::pushOutOfWorld(Character& c, float r, Vec3* outN, float* outTop) {
    float worst = 0.0f, worstTop = 0.0f;
    Vec3  worstN;
    if (!m_obs) return 0.0f;
    for (const Obstacle& o : *m_obs) {
        Vec3 p = c.state().pos;
        if (m_step > 0.0f ? !o.blocksBodyAt(p.y, m_step) : !o.blocksBody()) continue;
        Vec3 mn = o.center - o.half, mx = o.center + o.half;
        // On the lid of a crate or a bench: that is standing, not a wall.
        // A brownstone is taller than a person; its top is not this case.
        if (p.y >= mx.y - 0.12f && (mx.y - mn.y) < Obstacle::kFloorMax) continue;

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
        if (into > worst) { worst = into; worstN = n; worstTop = mx.y - p.y; }
    }
    if (outN && worst > 0.0f) *outN = worstN;
    if (outTop) *outTop = worstTop;
    return worst;
}

// Somebody walked, ran or was thrown into somebody. Both bodies are where the
// parting has left them; what is settled here is the speed. It is shared by the
// two weights like in any meeting of two bodies, and handed over by
// Knockdown::shove in the time that takes, starting this very frame.
// People about their business see each other and go round, also when they hurry
// over a crossing; what is left of it is a shoulder. Whoever flees or has lost
// his balance goes into whoever is there.
bool Crowd::runsBlind(const Actor& a) const {
    return a.fall.staggering() || (a.fleeTimer > 0.0f && a.ctrl.state().speed > push.runs);
}

void Crowd::pushes(Character& player, float playerMass, Knockdown* playerFall) {
    const int hero = (int)m_actors.size();
    const std::vector<BodyTouch>& touch = m_bodies.touches();
    for (size_t i = 0; i < touch.size(); ++i) {
        // The deepest place of the pair speaks for it.
        const BodyTouch* t = &touch[i];
        bool first = true;
        for (size_t j = 0; j < touch.size() && first; ++j)
            if (touch[j].a == t->a && touch[j].b == t->b)
                if (touch[j].at.depth > t->at.depth || (touch[j].at.depth == t->at.depth && j < i)) first = false;
        if (!first) continue;
        if ((t->a == hero) != (t->b == hero)) {
            // Somebody he goes on pressing while they still step for their balance
            // takes those steps out of his way.
            Actor& a = m_actors[(size_t)(t->a == hero ? t->b : t->a)];
            if (a.fall.shoved() && a.pushedT < push.again - 0.20f) {
                const Vec3 to(a.pos().x - player.state().pos.x, 0.0f, a.pos().z - player.state().pos.z);
                const float yaw = player.state().yaw;
                const Vec3 go(std::sin(yaw), 0.0f, std::cos(yaw)), across(go.z, 0.0f, -go.x);
                const float is = dot(to, across);
                if (dot(to, go) > 0.0f)
                    a.fall.press(across * ((is > 0.03f || (is > -0.03f && (a.entity & 1))) ? push.aside : -push.aside), m_dt);
            }
        }
        if (t->closing < 0.5f) continue;
        const float height = t->at.point.y;

        // What the arms and feet were doing about it is in the pose the stagger
        // starts from. Left on, it would be added a second time and then fade.
        const auto stagger = [&](Actor& a, const Vec3& dv, float up, float turn, const Vec3& from) {
            const bool was = a.fall.active();
            a.fall.shove(a.ctrl, dv, up, turn, from);
            if (was || !a.fall.active()) return;
            a.brush.reset();
            m_bodies.loose((int)(&a - m_actors.data()));
        };
        struct Side { Character* c; Knockdown* f; Brush* b; const Pose* pose; float m; Actor* a; };
        const auto side = [&](int who) {
            if (who == hero) return Side{ &player, playerFall, nullptr, m_playerPose, playerMass, nullptr };
            Actor& a = m_actors[(size_t)who];
            return Side{ &a.ctrl, &a.fall, &a.brush, &a.pose, a.mass(), &a };
        };
        Side s[2] = { side(t->a), side(t->b) };
        const Vec3 way = normalizeSafe(Vec3(s[0].c->state().pos.x - s[1].c->state().pos.x, 0.0f,
                                            s[0].c->state().pos.z - s[1].c->state().pos.z), Vec3(0, 0, 1));
        // Whoever comes on is the one who pushes. The speeds are those of before
        // the parting: it does not take any from a pair that rams.
        const Vec3 v0 = s[0].c->state().velocity, v1 = s[1].c->state().velocity;
        const bool aComes = -dot(v0, way) > dot(v1, way);
        Side& by = aComes ? s[0] : s[1];
        Side& on = aComes ? s[1] : s[0];
        const Vec3 n0 = aComes ? -way : way;                    // from him into the other
        const Vec3 rel = by.c->state().velocity - on.c->state().velocity;
        const float closing = dot(rel, n0);
        float& cool = on.a ? on.a->pushedT : m_playerPushedT;
        if (closing < 0.5f || cool > 0.0f) continue;
        if (on.f && (on.f->grounded() || on.f->phase() == FallPhase::Falling)) continue;

        const float share = by.m / (by.m + on.m);
        const float give = std::min(closing * share * push.legs, push.most);
        const float lose = closing * (1.0f - share);
        const bool seen = on.a && on.a->foe >= 0;
        if (give < push.felt || seen || (by.a && on.a && !runsBlind(*by.a))) continue;                 // a shoulder: Brush has it
        cool = push.again;

        // Between where he is and where he was going: a push off the middle also
        // sends the other one that way.
        Vec3 n = normalizeSafe(n0 * 0.6f + normalizeSafe(Vec3(rel.x, 0, rel.z), n0) * 0.4f, n0);
        // Still staggering and run into again: out of the way, to the side he is
        // on already. Nobody is driven along the street in front of somebody.
        if (on.a && on.a->fall.shoved()) {
            const Vec3 go = normalizeSafe(Vec3(by.c->state().velocity.x, 0, by.c->state().velocity.z), n0), across(go.z, 0, -go.x);
            const float is = dot(on.c->state().pos - by.c->state().pos, across);
            n = normalizeSafe(n + across * ((is > 0.03f || (is > -0.03f && (on.a->entity & 1))) ? 0.9f : -0.9f), n);
        }
        // The player runs past them, not behind them: they go off to the side they are on.
        else if (on.a && !by.a && closing > push.runs) {
            const Vec3 go = normalizeSafe(Vec3(by.c->state().velocity.x, 0, by.c->state().velocity.z), n0), across(go.z, 0, -go.x);
            const float is = dot(on.c->state().pos - by.c->state().pos, across);
            n = normalizeSafe(n + across * ((is > 0.03f || (is > -0.03f && (on.a->entity & 1))) ? push.past : -push.past), n);
        }
        const Vec3 at = t->at.point;
        const Vec3 faceBy = by.c->state().pos + Vec3(0, by.c->physique().height * 0.92f, 0);
        const Vec3 faceOn = on.c->state().pos + Vec3(0, on.c->physique().height * 0.92f, 0);
        const Vec3 arm(at.x - on.c->state().pos.x, 0.0f, at.z - on.c->state().pos.z);
        const float turn = (arm.z * n.x - arm.x * n.z) * give * 9.0f;    // rad/s about the spine

        if (!on.a) {
            // The player: a shoulder and a few short strides, never the floor.
            if (playerFall && !playerFall->sure())
                playerFall->bumped(player, n * (give * playerMass), playerMass > 0 ? player.physique().height * 0.64f : 1.1f);
            else player.addImpulse(n * std::min(give, 1.0f));
            m_playerJolt = { true, at, n, give, faceBy };
        } else {
            Actor& a = *on.a;
            stagger(a, n * give, clampf(height - a.pos().y, 0.50f * a.phys.height, 0.80f * a.phys.height), turn, faceBy);
            a.upset = std::max(a.upset, give);
            a.huffWho = by.a ? by.a->entity : 0;
            a.huffAt = by.c->state().pos;
            a.idleTimer = 0.0f;
        }
        if (!by.a) {
            player.addImpulse(n0 * -std::min(lose * push.player, std::max(dot(player.state().velocity, n0), 0.0f)));
            // Out of a sprint it costs him the stride as well.
            if (closing > 4.0f) player.absorbLand(2.60f + 0.25f * saturate((closing - 4.0f) / 2.5f));
            m_playerJolt = { true, at, -n0, lose * push.player, faceOn };
        } else if (by.a->fall.staggering() || lose > 1.2f) {
            stagger(*by.a, n0 * -lose, 0.60f * by.a->phys.height, 0.0f, faceOn);
        } else {
            by.c->addImpulse(n0 * -lose);
            by.b->jolt(*by.pose, at, -n0, lose, faceOn);
        }
    }
}

// They have their feet back. Whoever has the nerve turns round and wants to know
// what that was; the others look and get away from there at a quick walk.
void Crowd::steady(Actor& a) {
    a.unaware = false;          // he knows now
    if (a.upset < push.cross) { a.upset = 0.0f; return; }
    const Vec3 at = a.huffWho == 0 ? m_playerPos : a.huffAt;
    a.glanceAt = at;
    a.glanceT = std::max(a.glanceT, 1.6f);
    if (a.nerve > 0.40f) a.huffT = 1.6f + 0.8f * a.nerve;
    else a.ped.fright = 1.0f;
    a.upset = 0.0f;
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
void Crowd::meetCars(Character& body, float radius, Knockdown* fall,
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
            // They ran into it. A wall like any other: Knockdown::slam.
            fall->slam(body, t.walkingIn, t.normal, 1.0f);      // a wing or a door
            if (entity == 0 && t.walkingIn > m_playerInto) { m_playerInto = t.walkingIn; m_playerWall = t.normal; }
            hitT = 0.5f;
        } else if (actor && t.arriving > 0.25f) {
            // A bumper nosing into your legs gets a look, and a step back.
            actor->glanceAt = c.pos;
            actor->glanceT = std::max(actor->glanceT, 1.1f);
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
    m_dt = dt;
    m_contacts = 0;
    m_carContacts = m_carHits = m_runOvers = 0;
    m_playerCarHitT = std::max(0.0f, m_playerCarHitT - dt);
    for (Actor& a : m_actors) {
        a.carHitT = std::max(0.0f, a.carHitT - dt);
        a.hitByRider = -1;
    }
    const float playerMass = std::max(player.mass(), 1.0f);
    m_playerPushedT = std::max(0.0f, m_playerPushedT - dt);

    // Who is on the ground. Pairs with one of them in it have rules of their
    // own (FloorPeople::meet), and the cylinders below leave them alone.
    m_floorMen.clear();
    if (m_playerRig && m_playerPose)
        m_floorMen.push_back({ 0, m_playerRig, m_playerPose, &player, playerFall, m_playerRaised });
    for (Actor& a : m_actors)
        m_floorMen.push_back({ a.entity, &a.rig, &a.pose, &a.ctrl, &a.fall, a.under.raised() });
    m_floor.gather(m_floorMen.data(), (int)m_floorMen.size(), dt);
    const bool playerLow = m_floor.low(0) != nullptr;

    // Everybody still on their feet, by the bodies that are drawn. Pairs with
    // somebody low in them belong to m_floor.
    m_bodies.begin();
    for (Actor& a : m_actors) {
        const int who = m_bodies.add(a.rig, a.pose, a.ctrl, a.fall.active(), a.entity);
        m_bodies.weigh(who, a.mass(), a.radius);
        if (runsBlind(a)) m_bodies.ram(who);
        if (a.pushedT > 0.0f) m_bodies.spare(who);
        if (m_floor.low(a.entity)) m_bodies.leave(who);
    }
    const bool playerHere = !m_playerAboard;
    if (playerHere) {
        const bool drawn = m_playerRig && m_playerPose;
        const int who = m_bodies.add(drawn ? *m_playerRig : *m_rig, drawn ? *m_playerPose : m_noPose,
                                     player, playerFall && playerFall->active(), 0);
        m_bodies.weigh(who, playerMass, playerRadius);
        m_bodies.ram(who);
        if (player.state().hasInput && player.gaitUsed() > 0 && !(playerFall && playerFall->active()))
            m_bodies.barge(who, push.barge * (player.gaitUsed() > 1 ? player.config.sprintSpeed : player.config.jogSpeed));
        if (playerLow) m_bodies.leave(who);
    }
    m_bodies.solve(dt);
    for (int i = 0; i < (int)m_actors.size(); ++i) m_bodies.apply(i, m_actors[(size_t)i].ctrl);
    if (playerHere) m_bodies.apply((int)m_actors.size(), player);
    pushes(player, playerMass, playerFall);
    m_contacts = m_bodies.contacts();
    m_floor.meet(dt);

    for (Actor& a : m_actors) {
        Vec3 n;
        float top = 0.0f;
        const float into = pushOutOfWorld(a.ctrl, a.radius, &n, &top);
        a.fall.slam(a.ctrl, into, n, top);
        meetCars(a.ctrl, a.radius, &a.fall, a.entity, &a, dt, a.carHitT);
        pushOutOfRoad(a);
    }
    {
        Vec3 n;
        float top = 0.0f;
        m_playerInto = pushOutOfWorld(player, playerRadius, &n, &top);
        m_playerWall = n;
        if (playerFall) playerFall->slam(player, m_playerInto, n, top);
        // Entity 0. Their own car says so through its rider; any other car is
        // nothing to a body that is sitting in one.
        if (!m_playerAboard)
            meetCars(player, playerRadius, playerFall, 0,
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
            const bool landed = a.fall.consumeLanded();
            if (raining() && !a.pose.worldPos.empty()) {
                // Down in it, and again for every stride's length they slide on.
                const Vec3 v = a.ctrl.state().velocity;
                a.rain.slid += a.fall.grounded() ? lengthXZ(v) * dt : 0.0f;
                if (landed || a.rain.slid > 0.6f) {
                    a.rain.slid = 0.0f;
                    bodyInWater(m_wetWorld, a.pose.worldPos[a.rig.pelvis], a.pose.worldPos[a.rig.head], v,
                                landed ? a.fall.landingSpeed() : 0.0f, a.entity, &a.rain.body);
                }
            }
            if (landed)
                a.health = std::max(0.0f, a.health - Knockdown::landHurt(a.fall.landingSpeed()));
            if (!a.fall.active()) {
                a.loco.reset(a.ctrl.state());
                a.loco.absorbLand(a.ctrl.recover());
                steady(a);
            }
        } else {
            // A beaten body does not walk evenly, nor get up evenly. Health is the only
            // wound the crowd has, so the side is just which person
            // they are - two people shot in the same fight still limp
            // on opposite legs.
            const float hurt = 1.0f - saturate(a.health * 0.01f);
            const float limp = hurt > 0.22f ? saturate((hurt - 0.18f) / 0.55f) : 0.0f;
            a.loco.setLimp(limp, limp > 0.0f ? a.entity & 1 : -1);
            if (RiseHook* up = a.fall.rise()) up->setLimp(a.entity & 1 ? 0.0f : limp, a.entity & 1 ? limp : 0.0f);
            a.loco.setBurden(m_wetWorld ? a.rain.falls : m_rain, 0.0f, hurt, (a.foe >= 0) ? 0.40f : 0.0f);
            {
                const float yaw = a.ctrl.state().yaw;
                Vec3 look(std::sin(yaw), 0.0f, std::cos(yaw));
                // A direction: what counts is how much higher the other face is.
                const float up = 1.65f - 0.92f * a.phys.height;
                if (a.glanceT > 0.0f) {
                    a.glanceT = std::max(0.0f, a.glanceT - dt);
                    look = normalizeSafe(Vec3(a.glanceAt.x - a.pos().x, up,
                                              a.glanceAt.z - a.pos().z), look);
                } else if (a.foe >= 0) {
                    look = normalizeSafe(Vec3(a.goal.x - a.pos().x, up,
                                              a.goal.z - a.pos().z), look);
                } else if (a.lookTraffic) {
                    // At a kerb: the head is on the road, the body is not.
                    look = Vec3(std::sin(a.lookYaw), -0.04f, std::cos(a.lookYaw));
                } else {
                    const Vec3 toP(m_playerPos.x - a.pos().x, 0.0f,
                                   m_playerPos.z - a.pos().z);
                    const float d = lengthXZ(toP);
                    if (d > 0.40f && d < 4.80f && dot(toP, look) > -0.35f * d) {
                        look = normalizeSafe(Vec3(toP.x, up, toP.z), look);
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
            a.fall.handOver(dt, a.ctrl, a.pose);
            a.under.walk(dt, m_floor, a.entity, a.ctrl.state(), a.loco, a.pose);
            float met = 0.0f;
            if (a.under.consumeTrip(met)) a.fall.trip(a.ctrl, met);
            Locomotion::Snag sn;
            while (a.loco.consumeSnag(sn)) {
                if (!a.fall.active() && a.fall.stumble(a.ctrl, sn.rise) == HitResult::Stagger)
                    a.loco.absorbLand(a.ctrl.recover());
            }
            if (!a.fall.active() && a.ctrl.slideExcess() > 3.60f &&
                a.ctrl.traction() < 0.62f)
                a.fall.slip(a.ctrl, saturate((a.ctrl.slideExcess() - 3.20f) / 2.40f));
            CarriageInput carry;
            carry.allow = a.fall.active() || a.foe >= 0 || a.fists.busy() || a.fists.guarding() ? 0.0f : 1.0f;
            a.carriage.update(carry, a.ctrl.state(), a.loco, dt, a.pose);
            a.fists.update(dt, a.ctrl.state(), a.pose);
            if (m_wetWorld) rainArm(a, dt);
        }
        // "What was that?": the forearms come up and open for a moment.
        a.huff = damp(a.huff, a.huffT > 0.7f && a.huffT < 1.9f && !a.fall.active() && a.foe < 0 ? 1.0f : 0.0f, 9.0f, dt);
        if (a.huff > 0.01f && !a.fall.active()) {
            for (int i = 0; i < 2; ++i) {
                const float s = i ? 1.0f : -1.0f, w = a.huff * (i == (a.entity & 1) ? 1.0f : 0.65f);
                Quat& up = a.pose.localRot[(size_t)a.rig.upperarm[i]];
                Quat& low = a.pose.localRot[(size_t)a.rig.lowerarm[i]];
                up = slerp(up, Quat::rotX(-0.38f) * Quat::rotZ(s * 0.34f) * Quat::rotY(s * 0.75f), w);
                low = slerp(low, Quat::rotX(-1.15f), w);
            }
            a.pose.computeWorld(a.rig.skel);
        }
        const bool handsUp = a.fists.busy() || a.fists.guarding();
        if (a.react) a.react->setHandsBusy(handsUp, handsUp);
        if (a.react && !a.fall.grounded() && !a.fall.carried()) a.react->layer(dt, a.pose);
    }
}

// After everybody's gait, floor and fists. The order was measured: feet are
// settled last, because Brush turns the hips (docs/touch/brush.md).
void Crowd::touch(float dt, const BrushBody* player) {
    m_brushBodies.clear();
    for (Actor& a : m_actors) {
        m_brushBodies.push_back({ &a.brush, &a.rig, &a.pose, a.ctrl.state().velocity, a.steer * a.steerPace,
                                  a.mass(), a.fall.active() || a.foe >= 0 || a.fists.busy(), a.fall.staggering(), a.unaware });
    }
    if (player) {
        m_brushBodies.push_back(*player);
        if (m_playerJolt.on && player->brush && !player->off)
            player->brush->jolt(*player->pose, m_playerJolt.at, m_playerJolt.n, m_playerJolt.dv, m_playerJolt.face);
    }
    m_playerJolt.on = false;
    brushAll(m_brushBodies.data(), (int)m_brushBodies.size(), dt);
    m_bodies.settle(dt);
    for (Actor& a : m_actors) { a.fall.watch(dt, a.ctrl, a.pose); skin(a); }
}

// One mesh, every body: the pose belongs to this person's rig and the mesh is
// scaled onto it from its own bind pose, so the feet the gait planted are the
// feet you see.
void Crowd::skin(Actor& a) {
    const float meshScale = (m_rig && m_rig->scale > 0.01f) ? m_rig->scale : 1.0f;
    a.pose.skinningMatrices(m_rig->skel, a.rig.scale / meshScale, a.bones);
    if (!fingers) fistClench(*m_rig, a.fists, a.bones);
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
void Crowd::resolveFight(Character& player, Knockdown& playerFall, Melee& playerFists,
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
        return;
    }

    FistHit hits[kMen];
    const int got = fistMeet(men, n, m_dt, hits, kMen);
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
        }
        m_punches.push_back(out);
    }
    for (int i = 0; i < n; ++i) if (act[i]) skin(*act[i]);      // arms have moved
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
        a.foe = -1;
        a.fleeTimer = 4.5f;
        a.fleeFrom = Vec3(shooterPos.x, 0.0f, shooterPos.z);
        a.ctrl.addImpulse(away * clampf(damage * 0.02f, 0.25f, 1.8f));
        a.idleTimer = 0.0f;

        // The catalogue impulse is what a ragdoll would take. The feet
        // need more than that before they lose a step, so a round is
        // scaled into the same currency a punch already uses. A call
        // with no impulse (a parked nudge, debris after strike) stays
        // nothing the feet feel.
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

// ---------------------------------------------------------------------------
//  The rain. What it does to people is WetBody.h; what they do about it is here.
//  None of it runs without a RainWorld, and none of it touches the crowd's dice.
// ---------------------------------------------------------------------------
void Crowd::feelRain(Actor& a, float dt) {
    RainMind& m = a.rain;
    const RainWorld& w = *m_wetWorld;
    m.roll(a.entity);
    m.again = std::max(0.0f, m.again - dt);
    m.calm  = std::max(0.0f, m.calm - dt);
    m.cross = std::max(0.0f, m.cross - dt);
    m.got   = damp(m.got, 0.0f, 0.8f, dt);
    if (!w.on && m.body.dry() && m.up <= 0.0f && m.carried <= 0.0f && m.spot < 0) { m.falls = 0.0f; m.roof = false; return; }

    if ((m.roofT -= dt) <= 0.0f) {
        m.roofT = 0.22f + 0.015f * (float)(a.entity % 7);
        m.roof = w.on && w.roofed(a.pos() + Vec3(0.0f, 1.2f, 0.0f));
    }
    const float rain = w.on ? w.rainMMH : 0.0f;
    const bool handsFree = !a.fall.active() && a.foe < 0 && a.fleeTimer <= 0.0f;
    const bool wants = handsFree && !m.roof && rain > (m.gear == RainGear::Paper ? 5.0f : 1.5f);
    m.up = (m.gear == RainGear::None) ? 0.0f : moveTowards(m.up, wants ? 1.0f : 0.0f, dt * (handsFree ? 1.5f : 5.0f));
    m.carried = rain > 1.0f && m.gear == RainGear::Umbrella ? 25.0f : std::max(0.0f, m.carried - dt);

    const float open = m.roof ? 0.0f : m.gear == RainGear::Umbrella ? lerpf(1.0f, 0.18f, m.up)
                                     : m.gear == RainGear::Paper ? lerpf(1.0f, 0.75f, m.up) : 1.0f;
    m.falls = damp(m.falls, saturate(rain / 12.0f) * open, 2.0f, dt);
    if (rain <= 0.0f && m.falls < 1.0e-3f) m.falls = 0.0f;

    WetAir air;
    air.rainMMH = rain;
    air.airC = w.airC;
    air.wind = lengthXZ(w.wind);
    air.speed = a.ctrl.state().speed;
    air.roof = m.roof;
    air.held = m.gear == RainGear::Umbrella ? m.up : 0.0f;
    air.paper = m.gear == RainGear::Paper ? m.up : 0.0f;
    m.body.update(dt, air);

    if (m.spot >= 0 && (!handsFree || !w.on)) leaveShelter(a, 5.0f);
}

void Crowd::leaveShelter(Actor& a, float again) {
    a.rain.spot = -1;
    a.rain.there = false;
    a.rain.again = again;
    // The errand is thought of afresh, from here.
    a.ped.path.clear();
    a.ped.phase = PedPhase::Walk;
    a.ped.crossing = -1;
    a.ped.rethink = 0.0f;
    a.ped.haveLast = false;
}

// What the rain makes somebody do instead of their errand. False: nothing, the
// errand goes on.
bool Crowd::rainErrand(Actor& a, float dt, const Vec3& p, Vec3& desired, int& gait, float& stroll) {
    RainMind& m = a.rain;
    if (!raining()) return false;
    const RainWorld& w = *m_wetWorld;
    if (a.ped.phase != PedPhase::Walk && m.spot < 0) return false;    // not in the road

    // Drenched by a car: they stop and look after it.
    if (m.cross > 0.0f) {
        const Vec3 to = normalizeSafe(Vec3(m.crossAt.x - p.x, 0.0f, m.crossAt.z - p.z), Vec3(0, 0, 1));
        a.ctrl.setAimLock(true, std::atan2(to.x, to.z));
        desired = Vec3();
        gait = 0;
        a.ped.haveLast = false;
        return true;
    }

    auto taken = [&](int k) {
        const Vec3& at = w.spots[(size_t)k].pos;
        for (const Actor& b : m_actors)
            if (&b != &a && (b.rain.spot == k || lengthXZ(b.pos() - at) < 0.70f)) return true;
        return lengthXZ(m_playerPos - at) < 0.70f;
    };
    if (m.spot < 0) {
        if (w.spots.empty() || w.rainMMH < 5.0f || m.again > 0.0f || m.roof || m.gear == RainGear::Umbrella) return false;
        m.again = 0.8f + 0.1f * (float)(a.entity % 5);
        // Whoever came with somebody goes where they go.
        const Actor* with = a.buddy >= 0 ? find(a.buddy) : nullptr;
        if (m.bold > 0.62f && !(with && with->rain.spot >= 0)) { m.again = 6.0f; return false; }
        float best = 20.0f;
        int at = -1;
        for (int k = 0; k < (int)w.spots.size(); ++k) {
            const Vec3 to(w.spots[(size_t)k].pos.x - p.x, 0.0f, w.spots[(size_t)k].pos.z - p.z);
            const float d = lengthXZ(to);
            if (d >= best || taken(k)) continue;
            // Straight there, on the pavement, with nothing in between.
            bool clear = true;
            const int n = 1 + (int)(d / 0.6f);
            for (int s = 0; s <= n && clear; ++s) {
                const Vec3 q = p + to * ((float)s / (float)n);
                if (m_city.walk && m_city.walk->valid() && m_city.walk->onRoadway(q)) clear = false;
                if (m_obs && clear)
                    for (const Obstacle& o : *m_obs)
                        if (std::fabs(q.x - o.center.x) < o.half.x + 0.18f &&
                            std::fabs(q.z - o.center.z) < o.half.z + 0.18f && o.blocksBody()) { clear = false; break; }
            }
            if (!clear) continue;
            best = d;
            at = k;
        }
        if (at < 0) { m.again = 2.5f; return false; }
        m.spot = at;
        m.there = false;
        m.spotT = 0.0f;
    }

    if (m.spot >= (int)w.spots.size()) { leaveShelter(a, 5.0f); return false; }
    const ShelterSpot& s = w.spots[(size_t)m.spot];
    const Vec3 to(s.pos.x - p.x, 0.0f, s.pos.z - p.z);
    const float d = lengthXZ(to);
    m.spotT += dt;
    a.ped.haveLast = false;
    // It has let up, or it never will; or the way there turned out not to be one.
    if (d > 26.0f || w.rainMMH < 2.0f || (m.there && m.spotT > m.patience) || (!m.there && m.spotT > 14.0f)) {
        leaveShelter(a, w.rainMMH < 2.0f ? 5.0f : 45.0f + 60.0f * m.bold);
        return false;
    }
    if (d < 0.35f && !m.there) { m.there = true; m.spotT = 0.0f; }
    if (m.there && d < 0.9f) {
        desired = Vec3();
        gait = 0;
        a.ctrl.setAimLock(true, std::atan2(s.out.x, s.out.z));
        return true;
    }
    desired = to * (1.0f / std::max(d, 1.0e-3f));
    gait = d > 2.5f ? 1 : 0;
    stroll = 1.0f;
    return true;
}

// Round deep water, not through it. A few ways of passing are laid over the next
// steps, the depth is read along each, and the driest that is not a detour wins.
// The gutter runs the whole length of the street: every way crosses it, so none
// is better and they step through. Returns the step to the right, m/s.
float Crowd::roundPuddle(Actor& a, const Vec3& dir, float pace, bool keepKerb, float dt) const {
    RainMind& m = a.rain;
    const RainWorld& w = *m_wetWorld;
    const Vec3 p = a.pos();
    if (!w.reaches(p) || pace < 0.4f) { m.aim = 0.0f; m.side = damp(m.side, 0.0f, 6.0f, dt); return m.side; }
    const Vec3 r(dir.z, 0.0f, -dir.x);
    const float every = 0.12f;
    if ((m.look -= dt) <= 0.0f) {
        m.look = every;
        // Wet shoes stop minding.
        const float minds = 1.0f - 0.45f * m.body.at(WetZone::Shoes);
        static const float offs[] = { 0.0f, 0.30f, -0.30f, 0.60f, -0.60f, 0.95f, -0.95f, 1.35f, -1.35f, 1.80f, -1.80f };
        static const float along[] = { 0.35f, 0.75f, 1.15f, 1.6f, 2.1f, 2.7f, 3.3f };
        float best = 1.0e9f, bestOff = 0.0f;
        for (const float off : offs) {
            float cost = 0.40f * std::fabs(off);
            if (off * m.aim < 0.0f) cost += 0.60f;            // the side once taken is kept
            for (const float s : along) {
                const Vec3 q = p + dir * s + r * (off * smoothstep01(s / 1.7f));
                cost += minds * smoothstep01((w.depthMM(q.x, q.z) - 2.5f) / 9.0f);
                Vec3 out;
                // Off the road the answer is zero everywhere, so the margin goes into the place asked about.
                if (keepKerb && off != 0.0f && m_city.walk->roadwayDepth(q + r * (off > 0.0f ? 0.15f : -0.15f), out) > 0.0f) cost += 4.0f;
            }
            if (cost < best - 1.0e-4f) { best = cost; bestOff = off; }
            if (off == 0.0f && cost < 0.35f) break;           // dry enough as it is
        }
        m.aim = bestOff;
    }
    const float want = clampf(m.aim * 1.25f * pace / 1.4f, -0.62f * pace, 0.62f * pace);
    m.side = damp(m.side, want, 5.0f, dt);
    return m.side;
}

void Crowd::meetSpray(float dt) {
    if (!raining()) return;
    (void)dt;
    for (Actor& a : m_actors) {
        const Vec3 p = a.pos();
        if (!m_wetWorld->reaches(p)) continue;
        const WaterHit* by = nullptr;
        const float litres = sprayOnto(m_wetWorld, p, a.entity, &by);
        if (litres <= 0.0f || !by) continue;
        RainMind& m = a.rain;
        m.body.splash(litres);
        m.got += litres;
        if (m.got < 0.10f || m.calm > 0.0f || a.fall.active() || a.foe >= 0 || a.fleeTimer > 0.0f) continue;
        // A start back from it, and then a look after whoever it was.
        m.cross = 2.8f;
        m.calm = 10.0f;
        ++m.drenched;
        m.crossAt = by->pos + Vec3(by->vel.x, 0.0f, by->vel.z) * 1.2f;
        a.glanceAt = m.crossAt;
        a.glanceT = m.cross;
        const Vec3 away = normalizeSafe(Vec3(p.x - by->pos.x, 0.0f, p.z - by->pos.z), Vec3(0, 0, 1));
        Vec3 out;
        if (!m_city.walk || m_city.walk->roadwayDepth(p + away * 0.6f, out) <= 0.0f) a.ctrl.addImpulse(away * 0.9f);
    }
}

// The one arm that is not walking: up with an umbrella, on the head with a
// newspaper, or shaking a fist after a car. Over the finished gait and fists.
void Crowd::rainArm(Actor& a, float dt) {
    RainMind& m = a.rain;
    const bool busy = a.fists.busy() || a.fists.guarding();
    const bool holds = m.gear != RainGear::None && m.up > 0.0f;
    m.shake = damp(m.shake, m.cross > 0.0f && m.cross < 2.3f && a.nerve > 0.30f && !busy ? 1.0f : 0.0f, 9.0f, dt);
    if (m.shake < 1.0e-3f) m.shake = 0.0f;
    if (busy || (!holds && m.shake <= 0.0f) || a.pose.worldPos.empty()) return;

    const HumanRig& rig = a.rig;
    const Quat face = Quat::rotY(a.ctrl.state().yaw);
    const auto raise = [&](int side, const Vec3& local, const Vec3& pole, float weight) {
        const float s = side ? 1.0f : -1.0f, k = rig.armScale;
        const Vec3 at = a.pose.worldPos[rig.upperarm[side]] + rotate(face, Vec3(local.x * s, local.y, local.z) * k);
        solveTwoBoneIK(a.pose, rig.skel, rig.upperarm[side], rig.lowerarm[side], at,
                       rotate(face, Vec3(pole.x * s, pole.y, pole.z)), rig.upperArmLen, rig.forearmLen, weight);
        a.pose.localRot[rig.hand[side]] = slerp(a.pose.localRot[rig.hand[side]], Quat::identity(), weight);
    };
    if (holds) {
        const float w = smoothstep01(m.up);
        if (m.gear == RainGear::Umbrella) raise(1, Vec3(-0.05f, -0.17f, 0.27f), Vec3(0.35f, -1.0f, -0.25f), w);
        else {
            // On the slope of the paper beside the crown, fingers up it, palm down on it.
            const Vec3 crown = a.pose.worldPos[rig.head] + Vec3(0, kSkullTop * rig.headScale, 0);
            const Vec3 wrist = crown + rotate(face, Vec3(0.235f, -0.095f, 0.03f));
            solveTwoBoneIK(a.pose, rig.skel, rig.upperarm[1], rig.lowerarm[1], wrist,
                           rotate(face, Vec3(1.0f, 0.1f, 0.55f)), rig.upperArmLen, rig.forearmLen, w);
            a.pose.computeWorld(rig.skel);
            const Vec3 reach = rotate(face, normalize(Vec3(-0.80f, 0.60f, 0.08f)));
            const Vec3 back = normalize(cross(reach, rotate(face, Vec3(0, 0, 1.0f))));       // of the hand
            const Quat flat = quatFromBasis(back, reach * -1.0f, cross(back, reach * -1.0f));
            Quat& hand = a.pose.localRot[rig.hand[1]];
            hand = slerp(hand, inverse(a.pose.worldRot[rig.lowerarm[1]]) * flat, w);
        }
    }
    // The free hand: the other is keeping them dry.
    if (m.shake > 0.0f)
        raise(holds ? 0 : 1, Vec3(0.06f, 0.17f + 0.045f * std::sin(m.cross * 19.0f), 0.30f), Vec3(0.6f, -1.0f, 0.0f), m.shake);
    a.pose.computeWorld(rig.skel);
}

} // namespace pm
