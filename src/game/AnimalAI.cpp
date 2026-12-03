#include "AnimalAI.h"
#include <cmath>

namespace pm {

static inline float rnd01(uint32_t& s) {
    s = s * 1664525u + 1013904223u;
    return (float)((s >> 8) & 0xFFFFFF) / 16777215.0f;
}
static inline float rndRange(uint32_t& s, float a, float b) { return a + (b - a) * rnd01(s); }

const char* animalActName(AnimalAct a) {
    switch (a) {
        case AnimalAct::Idle:     return "idle";
        case AnimalAct::Wander:   return "wander";
        case AnimalAct::Graze:    return "graze";
        case AnimalAct::Forage:   return "forage";
        case AnimalAct::Watch:    return "watch";
        case AnimalAct::Flee:     return "flee";
        case AnimalAct::Dodge:    return "dodge";
        case AnimalAct::Threaten: return "threaten";
        case AnimalAct::Stalk:    return "stalk";
        case AnimalAct::Chase:    return "chase";
        case AnimalAct::Beg:      return "beg";
        case AnimalAct::Follow:   return "follow";
        case AnimalAct::Rest:     return "rest";
        case AnimalAct::Takeoff:  return "takeoff";
        case AnimalAct::Fly:      return "fly";
        case AnimalAct::Land:     return "land";
        case AnimalAct::Perch:    return "perch";
        default:                  return "?";
    }
}

void animalRoll(AnimalMind& m, const AnimalSpec& sp, uint32_t& rng) {
    auto vary = [&rng](float base, float spread) {
        return saturate(base + (rnd01(rng) * 2.0f - 1.0f) * spread);
    };
    m.traits.boldness    = vary(sp.boldness,    0.22f);
    m.traits.sociability = vary(sp.sociability, 0.20f);
    m.traits.aggression  = vary(sp.aggression,  0.18f);
    m.traits.curiosity   = vary(sp.curiosity,   0.22f);
    m.traits.appetite    = vary(sp.appetite,    0.20f);
    m.traits.energy      = vary(0.55f,          0.25f);
    m.hunger    = rndRange(rng, 0.10f, 0.55f);
    m.callTimer = rndRange(rng, 3.0f, 25.0f);
    m.rng = (rng ^ 0x9E3779B9u) | 1u;
}

void animalStart(AnimalMind& m, const Vec3& home, float range) {
    m.home = home;
    m.range = range;
    m.goal = home;
    m.hasGoal = false;
    m.act = AnimalAct::Idle;
    m.actTime = 0.0f;
    m.hold = rndRange(m.rng, 0.4f, 2.5f);
    m.fear = m.alert = 0.0f;
    m.perched = false;
}

void animalStartle(AnimalMind& m, const AnimalBody& b, const Vec3& at,
                   float radius, float strength) {
    float d = length(b.pos() - at);
    if (d > radius) return;
    float k = strength * (1.0f - d / std::max(radius, 0.01f));
    // A bold animal still jumps at a bang - it just gets over it sooner.
    m.startle = std::min(1.0f, m.startle + k);
    m.fear    = std::min(1.0f, m.fear + k * (1.2f - 0.5f * m.traits.boldness));
    m.threatPos = at;
    m.hasThreat = true;
    m.hold = 0.0f;
}

// ---------------------------------------------------------------------------
namespace {

struct Percept {
    int   person = -1;
    float personDist = 1.0e9f;
    Vec3  personPos;
    float menace = 0.0f;

    int   car = -1;
    float carTTC = 1.0e9f;
    Vec3  carEscape;            // unit, the way out of its path

    int   pred = -1;            // the animal it is most worried about
    float predDist = 1.0e9f;
    float predLevel = 0.0f;
    Vec3  predPos;

    int   prey = -1;
    float preyDist = 1.0e9f;
    Vec3  preyPos, preyVel;
    float preyRadius = 0.2f;
    bool  preyAlerted = false;   // it has seen us: there is nothing left to stalk

    int   flock = 0;            // neighbours of its own kind
    Vec3  flockPos, flockVel, separation;
    float neighbourFear = 0.0f;

    Vec3  crowdPush;            // out of whoever is standing too close
};

float groundAt(const AnimalWorld& w, float x, float z) {
    return w.height ? w.height(w.heightUser, x, z) : 0.0f;
}

// Repulsion from the world blocks a body cannot walk through. Cheap and
// local: an animal is small and the blocks are few, and anything cleverer
// belongs to a path finder this does not need.
Vec3 avoidBlocks(const AnimalWorld& w, const Vec3& pos, float radius) {
    Vec3 push;
    if (!w.blocks) return push;
    for (const Obstacle& o : *w.blocks) {
        if (!o.blocksBody()) continue;
        if (pos.y >= o.center.y + o.half.y - 0.12f && o.half.y * 2.0f < 2.55f)
            continue;
        float dx = pos.x - o.center.x, dz = pos.z - o.center.z;
        float ox = std::fabs(dx) - (o.half.x + radius + 0.45f);
        float oz = std::fabs(dz) - (o.half.z + radius + 0.45f);
        if (ox > 0.0f || oz > 0.0f) continue;          // clear of it
        // Push out along the shallower axis, which is the way out.
        if (ox > oz) push.x += signf(dx) * (-ox) * 1.2f;
        else         push.z += signf(dz) * (-oz) * 1.2f;
    }
    return push;
}

// Water. Everything except a gull treats the sea as a wall it can see.
Vec3 avoidWater(const AnimalWorld& w, const AnimalSpec& sp, const Vec3& pos,
                const Vec3& dir) {
    if (sp.waterShy < 0.5f || w.waterY < -1.0e5f || !w.height) return Vec3();
    const float look = 2.5f;
    Vec3 ahead = pos + dir * look;
    if (groundAt(w, ahead.x, ahead.z) > w.waterY - 0.05f) return Vec3();
    // Turn along the shore: try both sides and take the dry one.
    Vec3 right(dir.z, 0.0f, -dir.x);
    Vec3 a = pos + right * look, b = pos - right * look;
    bool dryA = groundAt(w, a.x, a.z) > w.waterY - 0.05f;
    bool dryB = groundAt(w, b.x, b.z) > w.waterY - 0.05f;
    if (dryA && !dryB) return right * 1.6f;
    if (dryB && !dryA) return right * -1.6f;
    return dir * -1.6f;         // nowhere dry ahead: go back
}

void buildPercept(Percept& p, const AnimalMind& m, const AnimalBody& b,
                  const AnimalWorld& w, int self) {
    const AnimalSpec& sp = b.spec();
    const Vec3 pos = b.pos();

    if (w.people) {
        for (size_t i = 0; i < w.people->size(); ++i) {
            const PersonSense& ps = (*w.people)[i];
            Vec3 d = ps.pos - pos;
            float dist = lengthXZ(d);
            if (dist > sp.sight * 1.5f) continue;
            // Somebody walking past is background; somebody heading straight
            // at you is the thing that gets an animal off a pavement.
            Vec3 toMe = normalizeSafe(pos - ps.pos, Vec3(0, 0, 1));
            float closing = dot(ps.vel, toMe);
            float menace = saturate(ps.menace + saturate(closing * 0.35f));
            float weight = dist - menace * 6.0f;      // effectively nearer
            if (weight < p.personDist) {
                p.personDist = dist;
                p.person = (int)i;
                p.personPos = ps.pos;
                p.menace = menace;
            }
        }
    }

    if (w.cars) {
        for (size_t i = 0; i < w.cars->size(); ++i) {
            const VehicleSense& c = (*w.cars)[i];
            float speed = lengthXZ(c.vel);
            if (speed < 1.2f) continue;
            Vec3 fwd = normalizeSafe(Vec3(c.fwd.x, 0, c.fwd.z), Vec3(0, 0, 1));
            Vec3 right(fwd.z, 0.0f, -fwd.x);
            Vec3 rel = pos - Vec3(c.pos.x, 0, c.pos.z);
            float along = dot(rel, fwd) - c.halfLength;
            float lateral = dot(rel, right);
            if (along < -1.0f) continue;                      // already past
            if (std::fabs(lateral) > c.halfWidth + b.radius + 1.1f) continue;
            float ttc = along / std::max(speed, 0.5f);
            if (ttc < p.carTTC) {
                p.carTTC = ttc;
                p.car = (int)i;
                // Out of the way is sideways, and towards the nearer kerb.
                float side = (std::fabs(lateral) < 0.05f) ? 1.0f : signf(lateral);
                p.carEscape = right * side;
            }
        }
    }

    if (w.animals) {
        const std::vector<AnimalSense>& all = *w.animals;
        for (size_t i = 0; i < all.size(); ++i) {
            if ((int)i == self) continue;
            const AnimalSense& a = all[i];
            if (!a.alive) continue;
            Vec3 d = a.pos - pos;
            float dist = length(d);
            if (dist > sp.sight) continue;

            float threat = threatOf(a.species, b.species);
            if (threat > 0.05f) {
                float level = threat * saturate(1.0f - dist / std::max(sp.sight, 1.0f) * 0.7f);
                if (level > p.predLevel) {
                    p.predLevel = level;
                    p.pred = (int)i;
                    p.predDist = dist;
                    p.predPos = a.pos;
                }
            }
            if (huntsSpecies(b.species, a.species) && !a.airborne && dist < p.preyDist) {
                p.prey = (int)i;
                p.preyDist = dist;
                p.preyPos = a.pos;
                p.preyVel = a.vel;
                p.preyRadius = a.radius;
                p.preyAlerted = (a.fear > 0.45f) || lengthXZ(a.vel) > 1.0f;
            }
            if (a.species == b.species) {
                if (dist < sp.sight * 0.5f) {
                    p.flock++;
                    p.flockPos = p.flockPos + a.pos;
                    p.flockVel = p.flockVel + a.vel;
                    // Panic travels: one of your own kind bolting is reason
                    // enough, and nobody stops to check what for.
                    float heard = a.fear * saturate(1.0f - dist / (sp.hearing * 0.6f));
                    p.neighbourFear = std::max(p.neighbourFear, heard);
                }
                float room = sp.personalSpace + a.radius + b.radius;
                if (dist < room && dist > 1e-3f)
                    p.separation = p.separation + (pos - a.pos) * ((room - dist) / dist);
            } else if (dist < b.radius + a.radius + 0.5f && dist > 1e-3f) {
                p.crowdPush = p.crowdPush + (pos - a.pos) * (1.0f / dist);
            }
        }
        if (p.flock > 0) {
            p.flockPos = p.flockPos * (1.0f / (float)p.flock);
            p.flockVel = p.flockVel * (1.0f / (float)p.flock);
        }
    }
    (void)m;
}

// The distance at which this individual decides it has had enough. Not a
// constant: the species baseline, how bold this one is, how fast the thing is
// coming, whether it has just been startled, and whether it is already tense.
float flightDistance(const AnimalSpec& sp, const AnimalMind& m, float menace) {
    float d = sp.fleeDist;
    d *= lerpf(1.55f, 0.55f, m.traits.boldness);   // a shy one leaves early
    d *= (1.0f + 0.85f * menace);                  // ... and sooner from a runner
    d *= (1.0f + 0.70f * m.startle);               // a bang makes everything closer
    d *= (1.0f + 0.45f * m.fear);
    d *= (1.0f - 0.25f * saturate(m.content));     // a settled animal sits tighter
    return d;
}

} // namespace

// ---------------------------------------------------------------------------
void animalThink(AnimalMind& m, const AnimalBody& b, const AnimalWorld& w,
                 int self, float dt, AnimalDrive& out) {
    const AnimalSpec& sp = b.spec();
    const Vec3 pos = b.pos();
    out = AnimalDrive();

    m.actTime += dt;
    m.hold -= dt;
    m.startle = std::max(0.0f, m.startle - dt * 0.28f);
    m.called = false;
    m.callTimer -= dt;

    Percept p;
    buildPercept(p, m, b, w, self);

    // ---- how worried is it, and about what -------------------------------
    // One threat wins: whichever of the nearest person and the nearest bigger
    // animal is inside its own flight distance by the most.
    const float fidPerson = flightDistance(sp, m, p.menace);
    const float fidAnimal = flightDistance(sp, m, p.predLevel * 0.8f) * (0.6f + p.predLevel);

    float personPress = (p.person >= 0) ? (fidPerson - p.personDist) / std::max(fidPerson, 0.5f) : -1.0f;
    float animalPress = (p.pred >= 0) ? (fidAnimal - p.predDist) / std::max(fidAnimal, 0.5f) : -1.0f;

    bool  threatIsPerson = personPress >= animalPress;
    float press = std::max(personPress, animalPress);
    Vec3  threatPos = threatIsPerson ? p.personPos : p.predPos;
    float threatDist = threatIsPerson ? p.personDist : p.predDist;
    m.hasThreat = (press > -0.9f) && (p.person >= 0 || p.pred >= 0);
    if (m.hasThreat) {
        m.threatPos = threatPos;
        m.threatPerson = threatIsPerson ? p.person : -1;
        m.threatAnimal = threatIsPerson ? -1 : p.pred;
    }

    // Fear rises fast and falls slowly - that asymmetry is most of why a
    // frightened animal keeps looking over its shoulder.
    float wantFear = saturate(std::max(press, 0.0f) * 1.2f
                            + m.startle * 0.8f + p.neighbourFear * 0.9f);
    m.fear = (wantFear > m.fear) ? damp(m.fear, wantFear, 14.0f, dt)
                                 : damp(m.fear, wantFear, 0.60f, dt);

    float watchRange = sp.alertDist * (1.0f + 0.5f * p.menace);
    float wantAlert = saturate(m.fear * 1.1f
                    + (threatDist < watchRange ? (1.0f - threatDist / watchRange) : 0.0f)
                    + (p.prey >= 0 ? 0.6f : 0.0f));
    m.alert = (wantAlert > m.alert) ? damp(m.alert, wantAlert, 10.0f, dt)
                                    : damp(m.alert, wantAlert, 1.2f, dt);

    m.hunger = saturate(m.hunger + dt * 0.010f * (0.4f + m.traits.appetite));
    m.content = saturate(m.content + dt * (m.fear > 0.3f ? -0.5f : 0.05f * (1.0f - m.hunger)));
    m.boredom = saturate(m.boredom + dt * 0.05f * m.traits.energy);

    const bool canFly = sp.flies;
    const bool inAir  = b.st.airborne;

    // ---- the order of business -------------------------------------------
    auto enter = [&m](AnimalAct a, float holdFor) {
        if (m.act != a) { m.act = a; m.actTime = 0.0f; }
        m.hold = holdFor;
    };

    // 1. A car. Nothing else matters for the next second and a half.
    if (!inAir && p.carTTC < 1.7f) {
        enter(AnimalAct::Dodge, 0.5f);
        m.fear = std::max(m.fear, 0.85f);
    }
    // 2. Something dangerous, too close - or a bang, which needs no threat at
    //    all. Whatever made the noise, the answer is the same and it is not
    //    "stand still and work out what that was".
    else if ((m.fear > 0.45f && press > 0.0f) || m.startle > 0.45f) {
        // An animal that is cornered, cross, and big enough to mean it stands
        // its ground instead - which is the only reason a stray dog is worth
        // being careful around.
        bool cornered = threatDist < fidPerson * 0.55f;
        bool wantsFight = threatIsPerson && m.traits.aggression > 0.45f &&
                          m.traits.boldness > 0.5f && b.mass > 8.0f && !canFly;
        if (wantsFight && cornered) enter(AnimalAct::Threaten, 0.8f);
        else if (canFly && !inAir)  enter(AnimalAct::Takeoff, 0.6f);
        else                        enter(AnimalAct::Flee, 0.5f);
    }
    // 3. Worth watching, not worth leaving over.
    else if (m.alert > 0.45f && threatDist < watchRange && m.act != AnimalAct::Chase &&
             m.act != AnimalAct::Stalk && !inAir && m.hold <= 0.0f) {
        enter(AnimalAct::Watch, rndRange(m.rng, 0.8f, 2.2f));
    }
    // 4. Something to catch. A hunter that is not hungry still plays, but it
    //    gives up far sooner.
    else if (p.prey >= 0 && !inAir && b.stamina > 0.30f && m.fear < 0.35f &&
             (m.hunger > 0.35f || m.traits.curiosity > 0.7f) &&
             (m.act == AnimalAct::Chase || m.act == AnimalAct::Stalk || m.hold <= 0.0f)) {
        const float pounce = b.radius + p.preyRadius + b.rig.bodyLength * 2.2f;
        // Cats and rats stalk, dogs simply run. And nobody stalks something
        // that is already running: the whole point of a stalk is not being
        // seen, so the moment it is over it is a chase.
        bool ambusher = sp.gait.bounds && !p.preyAlerted;
        if (ambusher && p.preyDist > pounce && m.act != AnimalAct::Chase)
            enter(AnimalAct::Stalk, 0.4f);
        else
            enter(AnimalAct::Chase, 0.4f);
        m.target = p.prey;
    }
    // 5. Worn out.
    else if (b.stamina < 0.22f && m.fear < 0.25f && !inAir) {
        enter(AnimalAct::Rest, 3.0f);
    }
    // 6. Hungry, with somewhere to get it.
    else if (m.hunger > 0.45f && m.fear < 0.3f && m.hold <= 0.0f && !inAir) {
        bool begging = sp.scavenges && p.person >= 0 && p.personDist < 9.0f &&
                       m.traits.boldness > 0.55f && p.menace < 0.35f;
        if (begging)         enter(AnimalAct::Beg, rndRange(m.rng, 2.0f, 6.0f));
        else if (sp.grazes)  enter(AnimalAct::Graze, rndRange(m.rng, 4.0f, 12.0f));
        else                 enter(AnimalAct::Forage, rndRange(m.rng, 3.0f, 9.0f));
    }
    // 7. In the air and content to stay there, or on the ground with nothing
    //    pressing: wander, sit about, or go up for the sake of it.
    else if (m.hold <= 0.0f) {
        if (inAir) {
            bool comeDown = m.airTime > rndRange(m.rng, 14.0f, 40.0f) || b.stamina < 0.35f;
            enter(comeDown ? AnimalAct::Land : AnimalAct::Fly, 1.0f);
        } else if (m.act == AnimalAct::Perch && m.actTime < rndRange(m.rng, 8.0f, 30.0f)) {
            enter(AnimalAct::Perch, 1.5f);
        } else if (canFly && m.boredom > 0.7f && rnd01(m.rng) < 0.5f) {
            enter(AnimalAct::Takeoff, 0.6f);
            m.boredom = 0.0f;
        } else if (rnd01(m.rng) < 0.35f * m.traits.energy) {
            enter(AnimalAct::Wander, rndRange(m.rng, 3.0f, 10.0f));
            m.hasGoal = false;
        } else {
            enter(AnimalAct::Idle, rndRange(m.rng, 1.5f, 5.0f));
        }
    }

    // ---- and what that means for the body --------------------------------
    Vec3 desired;
    int  gear = 0;
    bool wantAir = inAir;
    float climb = 0.0f;
    bool  lookSet = false;
    Vec3  lookAt;

    auto towards = [&pos](const Vec3& t) {
        return normalizeSafe(Vec3(t.x - pos.x, 0.0f, t.z - pos.z), Vec3());
    };
    auto pickGoal = [&](float radius) {
        float a = rndRange(m.rng, -PI, PI);
        float r = radius * std::sqrt(rnd01(m.rng));
        m.goal = m.home + Vec3(std::cos(a) * r, 0.0f, std::sin(a) * r);
        m.goal.y = groundAt(w, m.goal.x, m.goal.z);
        m.hasGoal = true;
    };

    switch (m.act) {
        case AnimalAct::Dodge: {
            desired = p.carEscape;
            if (lengthSq(desired) < 0.01f) desired = towards(m.home);
            gear = 2;
            lookSet = p.car >= 0;
            if (lookSet && w.cars) lookAt = (*w.cars)[(size_t)p.car].pos;
            break;
        }
        case AnimalAct::Flee: {
            Vec3 away = normalizeSafe(Vec3(pos.x - m.threatPos.x, 0, pos.z - m.threatPos.z),
                                      Vec3(0, 0, 1));
            // Running flat out in a straight line away from a person is what a
            // prey animal does; running with the flock is what a social one
            // does, and it looks completely different.
            if (p.flock > 1 && m.traits.sociability > 0.5f) {
                Vec3 withThem = normalizeSafe(p.flockVel, away);
                away = normalize(away * 0.65f + withThem * 0.55f);
            }
            desired = away;
            gear = (m.fear > 0.7f) ? 2 : 1;
            lookSet = threatDist < sp.sight * 0.6f;
            lookAt = m.threatPos;
            // Far enough, calm enough: stop.
            if (threatDist > fidPerson * 2.0f && m.fear < 0.35f && m.hold <= 0.0f)
                enter(AnimalAct::Watch, 1.2f);
            break;
        }
        case AnimalAct::Threaten: {
            desired = Vec3();
            // Facing it, front on, and moving a step towards it now and then.
            if (m.actTime > 1.2f && rnd01(m.rng) < 0.02f) {
                desired = towards(m.threatPos);
                gear = 1;
            }
            lookSet = true; lookAt = m.threatPos;
            if (m.callTimer <= 0.0f) { m.called = true; m.callTimer = rndRange(m.rng, 0.4f, 1.1f); }
            if (threatDist > fidPerson * 1.6f) enter(AnimalAct::Watch, 1.0f);
            break;
        }
        case AnimalAct::Watch: {
            desired = Vec3();
            lookSet = m.hasThreat; lookAt = m.threatPos;
            break;
        }
        case AnimalAct::Stalk: {
            Vec3 to = towards(p.preyPos);
            desired = to;
            gear = 0;
            out.crouch = 1.0f;
            lookSet = true; lookAt = p.preyPos;
            // A stalking cat freezes whenever it thinks it has been seen.
            if (std::sin(m.actTime * 1.7f) > 0.75f) desired = Vec3();
            if (p.prey < 0) enter(AnimalAct::Watch, 1.0f);
            break;
        }
        case AnimalAct::Chase: {
            if (p.prey < 0 || b.stamina < 0.12f || m.actTime > 9.0f) {
                enter(AnimalAct::Watch, 1.5f);
                break;
            }
            // Aim where it is going, not where it is. The lead time is the
            // distance over the closing speed, which is what an animal that
            // cuts a corner is actually doing.
            float lead = p.preyDist / std::max(sp.runSpeed, 1.0f);
            Vec3 aim = p.preyPos + p.preyVel * lead;
            desired = towards(aim);
            gear = 2;
            out.crouch = 0.25f;
            lookSet = true; lookAt = p.preyPos;
            break;
        }
        case AnimalAct::Beg: {
            if (p.person < 0) { enter(AnimalAct::Forage, 2.0f); break; }
            float want = 1.6f + b.rig.bodyLength;
            desired = towards(p.personPos);
            if (p.personDist < want) { desired = Vec3(); out.happy = 0.8f; }
            gear = (p.personDist > 6.0f) ? 1 : 0;
            lookSet = true; lookAt = p.personPos + Vec3(0, 1.4f, 0);
            out.happy = std::max(out.happy, 0.55f * m.traits.sociability);
            m.hunger = std::max(0.0f, m.hunger - dt * 0.02f);
            break;
        }
        case AnimalAct::Follow: {
            if (p.person < 0) { enter(AnimalAct::Wander, 2.0f); break; }
            desired = towards(p.personPos);
            gear = (p.personDist > 5.0f) ? 1 : 0;
            if (p.personDist < 2.2f) desired = Vec3();
            out.happy = 0.7f;
            lookSet = true; lookAt = p.personPos + Vec3(0, 1.4f, 0);
            break;
        }
        case AnimalAct::Graze:
        case AnimalAct::Forage: {
            out.feeding = true;
            m.hunger = std::max(0.0f, m.hunger - dt * 0.055f);
            m.content = saturate(m.content + dt * 0.08f);
            // A step every few seconds to the next mouthful, and a look up:
            // nothing that eats with its head down keeps it there for long.
            float beat = std::fmod(m.actTime, 4.2f);
            if (beat > 3.4f) {
                desired = towards(m.goal);
                gear = 0;
                out.feeding = false;
            } else if (beat < 0.5f) {
                out.feeding = false;                 // head up, checking
                out.alert = std::max(out.alert, 0.35f);
            }
            if (!m.hasGoal || lengthXZ(m.goal - pos) < 0.8f) pickGoal(m.range * 0.6f);
            if (m.hunger < 0.12f) enter(AnimalAct::Idle, 2.0f);
            break;
        }
        case AnimalAct::Rest: {
            desired = Vec3();
            out.lying = true;
            m.content = saturate(m.content + dt * 0.12f);
            if (b.stamina > 0.8f && m.hold <= 0.0f) enter(AnimalAct::Idle, 1.0f);
            break;
        }
        case AnimalAct::Takeoff: {
            wantAir = true;
            climb = sp.flyClimb;
            gear = 2;
            desired = (lengthSq(m.threatPos) > 0.0f && m.fear > 0.3f)
                    ? normalizeSafe(Vec3(pos.x - m.threatPos.x, 0, pos.z - m.threatPos.z),
                                    Vec3(0, 0, 1))
                    : towards(m.goal);
            if (lengthSq(desired) < 0.01f) desired = Vec3(std::sin(b.st.yaw), 0, std::cos(b.st.yaw));
            m.perched = false;
            m.airTime = 0.0f;
            if (m.actTime > 1.2f && b.st.pos.y > b.st.groundY + 2.0f)
                enter(AnimalAct::Fly, 1.0f);
            break;
        }
        case AnimalAct::Fly: {
            wantAir = true;
            m.airTime += dt;
            if (!m.hasGoal || lengthXZ(m.goal - pos) < 6.0f)
                pickGoal(m.range * 1.6f + 18.0f);

            Vec3 steer = towards(m.goal);
            // Flocking, straight out of Reynolds: keep apart, line up, stay
            // together. Birds that ignore each other look like a screensaver.
            if (p.flock > 0 && m.traits.sociability > 0.3f) {
                Vec3 coh = normalizeSafe(Vec3(p.flockPos.x - pos.x, 0, p.flockPos.z - pos.z), Vec3());
                Vec3 ali = normalizeSafe(Vec3(p.flockVel.x, 0, p.flockVel.z), Vec3());
                Vec3 sep = normalizeSafe(Vec3(p.separation.x, 0, p.separation.z), Vec3());
                float s = m.traits.sociability;
                steer = normalizeSafe(steer * 0.55f + coh * (0.55f * s) +
                                      ali * (0.45f * s) + sep * 1.10f, steer);
            }
            desired = steer;
            gear = (m.fear > 0.4f) ? 2 : 1;

            // Height. It wants its cruising altitude above whatever is under
            // it right now, which is what makes a flock lift over a building.
            float terrain = groundAt(w, pos.x, pos.z);
            float wantAlt = terrain + sp.cruiseAlt * (0.7f + 0.6f * m.traits.energy)
                          + m.fear * 6.0f;
            climb = clampf((wantAlt - pos.y) * 0.6f, -sp.flyClimb * 1.5f, sp.flyClimb);
            lookSet = true; lookAt = m.goal + Vec3(0, pos.y - 1.0f, 0);
            if (m.callTimer <= 0.0f) { m.called = true; m.callTimer = rndRange(m.rng, 4.0f, 18.0f); }
            break;
        }
        case AnimalAct::Land: {
            wantAir = true;
            // Pick the spot once: the top of a block if there is one nearby -
            // that is what a bird does with a town - otherwise the ground.
            if (!m.hasGoal || m.actTime < dt * 1.5f) {
                m.goal = m.home;
                m.perchY = groundAt(w, m.goal.x, m.goal.z);
                if (w.blocks && !w.blocks->empty() && rnd01(m.rng) < 0.7f) {
                    int best = -1; float bestD = 1.0e9f;
                    for (size_t i = 0; i < w.blocks->size(); ++i) {
                        const Obstacle& o = (*w.blocks)[i];
                        float top = o.center.y + o.half.y;
                        if (top < 0.8f) continue;             // not worth sitting on
                        float d = lengthXZ(o.center - pos);
                        if (d < bestD && d < m.range * 2.0f + 30.0f) { bestD = d; best = (int)i; }
                    }
                    if (best >= 0) {
                        const Obstacle& o = (*w.blocks)[(size_t)best];
                        m.goal = Vec3(o.center.x + rndRange(m.rng, -0.6f, 0.6f) * o.half.x,
                                      0.0f,
                                      o.center.z + rndRange(m.rng, -0.6f, 0.6f) * o.half.z);
                        m.perchY = o.center.y + o.half.y;
                    }
                }
                m.hasGoal = true;
            }
            desired = towards(m.goal);
            gear = 0;
            float above = pos.y - m.perchY;
            float dist = lengthXZ(m.goal - pos);
            // Come down on a glide slope rather than a lift shaft: sink at the
            // rate that arrives at the spot at the same time the wings do.
            float slope = -above / std::max(dist / std::max(sp.flySpeed * 0.6f, 1.0f), 0.35f);
            climb = clampf(slope, -sp.flyClimb * 1.6f, 0.5f);
            lookSet = true; lookAt = m.goal;
            if (above < 0.25f && dist < 2.0f) {
                wantAir = false;
                m.perched = m.perchY > groundAt(w, pos.x, pos.z) + 0.5f;
                enter(m.perched ? AnimalAct::Perch : AnimalAct::Idle,
                      rndRange(m.rng, 2.0f, 6.0f));
                m.airTime = 0.0f;
            }
            break;
        }
        case AnimalAct::Perch: {
            desired = Vec3();
            m.content = saturate(m.content + dt * 0.05f);
            if (m.hasThreat && threatDist < sp.sight) { lookSet = true; lookAt = m.threatPos; }
            break;
        }
        case AnimalAct::Wander: {
            if (!m.hasGoal || lengthXZ(m.goal - pos) < 0.9f + b.radius) {
                pickGoal(m.range);
                if (m.hold < 1.0f) m.hold = 1.0f;
            }
            desired = towards(m.goal);
            gear = (m.traits.energy > 0.75f && rnd01(m.rng) < 0.002f) ? 1 : 0;
            if (m.act == AnimalAct::Wander && m.actTime > 1.0f && m.hold <= 0.0f)
                m.boredom = saturate(m.boredom - dt);
            break;
        }
        case AnimalAct::Idle:
        default: {
            desired = Vec3();
            // Looking about is what an idle animal is FOR: it is the cheapest
            // thing in the module and the most of what makes one look awake.
            float t = m.actTime * 0.7f + (float)(m.rng & 255u) * 0.05f;
            if (std::fmod(t, 3.0f) < 1.2f) {
                lookSet = true;
                float a = b.st.yaw + noise1(t) * 1.1f;
                lookAt = pos + Vec3(std::sin(a), 0.35f, std::cos(a)) * 6.0f;
            }
            if (m.hasThreat && threatDist < watchRange) { lookSet = true; lookAt = m.threatPos; }
            break;
        }
    }

    // ---- steering corrections every act shares ----------------------------
    if (!inAir && lengthSq(desired) > 0.01f) {
        desired = desired + avoidBlocks(w, pos, b.radius);
        desired = desired + avoidWater(w, sp, pos, normalizeSafe(desired, Vec3(0, 0, 1)));
        desired = desired + p.separation * 0.6f + p.crowdPush * 0.5f;
        // Home is a rubber band, not a fence: an animal a long way out of its
        // patch drifts back rather than hitting a wall.
        float fromHome = lengthXZ(pos - m.home);
        if (fromHome > m.range * 1.3f && m.act != AnimalAct::Flee && m.act != AnimalAct::Dodge)
            desired = desired + normalizeSafe(Vec3(m.home.x - pos.x, 0, m.home.z - pos.z),
                                              Vec3()) * (1.2f * saturate(fromHome / m.range - 1.3f));
        desired = normalizeSafe(Vec3(desired.x, 0.0f, desired.z), Vec3());
    } else if (inAir) {
        desired = normalizeSafe(Vec3(desired.x, 0.0f, desired.z),
                                Vec3(std::sin(b.st.yaw), 0, std::cos(b.st.yaw)));
    }

    out.desired = desired;
    out.gear = gear;
    out.wantAir = wantAir;
    out.climbWish = climb;
    out.hasLook = lookSet;
    out.lookAt = lookAt;
    out.fear = m.fear;
    out.alert = std::max(out.alert, m.alert);
    out.happy = std::max(out.happy, saturate(m.content * 0.5f + (m.act == AnimalAct::Follow ? 0.5f : 0.0f)));
    if (m.act == AnimalAct::Stalk) out.crouch = 1.0f;
    out.crouch = std::max(out.crouch, m.fear * 0.35f);
}

} // namespace pm
