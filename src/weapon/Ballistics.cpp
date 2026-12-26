// =============================================================================
//  Ballistics.cpp - material table, terminal ballistics maths, test world.
// =============================================================================
#include "Ballistics.h"
#include "../world/LandHeight.h"
#include <algorithm>
#include <cmath>

namespace pm {

// -------------------------------------------------------- surface table -----
// `resistance` is joules spent per metre of material per mm^2 of bullet cross
// section. Calibrated so a 9x19 (~575 J) crosses ~10 cm of wood or ~7 mm of
// concrete, while 5.56 (~1700 J) crosses ~5 cm of concrete or ~1 cm of steel.
static const SurfaceInfo kSurfaces[(int)Surface::Count] = {
    // name        density  resist  ricoDeg  maxThick  bounce  fric   solid
    { "default",     1500.f,  500.f,  18.f,   0.30f,   0.35f, 0.55f, true  },
    { "dirt",        1600.f,  220.f,  15.f,   1.00f,   0.18f, 0.80f, true  },
    { "sand",        1700.f,  380.f,  10.f,   0.80f,   0.08f, 0.92f, true  },
    { "grass",       1200.f,   40.f,  12.f,   0.15f,   0.22f, 0.78f, true  },
    { "wood",         700.f,  110.f,  12.f,   0.20f,   0.30f, 0.62f, true  },
    { "stone",       2400.f,  900.f,  20.f,   0.50f,   0.45f, 0.45f, true  },
    { "concrete",    2300.f, 1200.f,  20.f,   0.30f,   0.42f, 0.48f, true  },
    { "metal",       7800.f, 6000.f,  25.f,   0.05f,   0.55f, 0.35f, true  },
    { "thin_metal",  7800.f,  900.f,  22.f,   0.01f,   0.50f, 0.40f, true  },
    { "glass",       2500.f,   60.f,   5.f,   0.02f,   0.10f, 0.50f, true  },
    { "water",       1000.f,  300.f,  30.f,   2.00f,   0.05f, 0.95f, false },
    { "flesh",       1050.f,   45.f,   5.f,   0.40f,   0.05f, 0.90f, true  },
    { "foliage",      300.f,    8.f,   4.f,   0.30f,   0.10f, 0.85f, false },
};

// --------------------------------------------------------- atmosphere -------
Atmosphere Atmosphere::atAltitude(float metres, float seaLevelTempC) {
    Atmosphere a;
    a.temperatureC = seaLevelTempC - 0.0065f * metres;              // ISA lapse rate
    float T0 = seaLevelTempC + 273.15f;
    a.pressurePa = 101325.0f * std::pow(std::max(1.0f - 0.0065f * metres / T0, 0.05f), 5.2561f);
    a.recompute();
    return a;
}

// G1 drag curve, sampled at the Mach numbers that matter. Subsonic it is cheap
// to fly, around Mach 1 the drag nearly triples, then it slowly eases off.
float dragCoefficientG1(float mach) {
    static const float kMach[] = { 0.00f, 0.60f, 0.80f, 0.90f, 0.95f, 1.00f, 1.05f,
                                   1.20f, 1.50f, 2.00f, 2.50f, 3.00f, 4.00f, 5.00f };
    static const float kCd[]   = { 0.263f, 0.273f, 0.310f, 0.365f, 0.463f, 0.547f, 0.582f,
                                   0.610f, 0.573f, 0.510f, 0.458f, 0.415f, 0.360f, 0.331f };
    const int n = (int)(sizeof(kMach) / sizeof(kMach[0]));

    if (mach <= kMach[0]) return kCd[0];
    if (mach >= kMach[n - 1]) return kCd[n - 1];
    for (int i = 1; i < n; ++i) {
        if (mach <= kMach[i]) {
            float t = (mach - kMach[i - 1]) / (kMach[i] - kMach[i - 1]);
            return lerpf(kCd[i - 1], kCd[i], t);
        }
    }
    return kCd[n - 1];
}

float dragDecel(const AmmoSpec& ammo, float speed, const Atmosphere& air) {
    if (speed < 1e-3f) return 0.0f;

    // Legacy path: a plain quadratic drag constant, no air, no Mach.
    if (ammo.formFactor <= 0.0f) return ammo.dragK * speed * speed;

    float mach = speed / std::max(air.speedOfSound, 1.0f);
    float cd   = ammo.formFactor * dragCoefficientG1(mach);
    float area = PI * sq(ammo.caliber * 0.5f);
    return 0.5f * air.density * cd * area * speed * speed / std::max(ammo.mass, 1e-5f);
}

Vec3 dragAcceleration(const AmmoSpec& ammo, const Vec3& relVel, const Atmosphere& air) {
    float v = length(relVel);
    if (v < 1e-3f) return Vec3();
    return relVel * (-dragDecel(ammo, v, air) / v);
}

float dragStepSpeed(float speed, float decel, float dt) {
    if (speed <= 1e-4f || decel <= 0.0f || dt <= 0.0f) return speed;
    float k = decel / (speed * speed);            // 1/m, independent of speed
    return speed / (1.0f + k * speed * dt);       // exact for dv/dt = -k v^2
}

float dragSpeedAfter(float speed, float decel, float distance) {
    if (speed <= 1e-4f || distance <= 0.0f) return speed;
    if (decel <= 0.0f) return speed;
    float k = decel / (speed * speed);
    return speed * std::exp(-k * distance);
}

float dragFlightTime(float speed, float decel, float distance) {
    if (speed <= 1e-4f || distance <= 0.0f) return 0.0f;
    if (decel <= 0.0f) return distance / speed;
    float k = decel / (speed * speed);
    return (std::exp(k * distance) - 1.0f) / (k * speed);
}

void stepBallisticVelocity(Vec3& vel, float life, const AmmoSpec& ammo, float dt,
                           float gravity, const Vec3& wind, const Atmosphere& air) {
    // Drag works against the air, so a crosswind bends the path and a cold
    // dense day bleeds velocity faster. Closed form on the relative speed,
    // same as the live projectile, so the solver cannot outrun the bullet.
    Vec3 rel = vel - wind;
    float speed = length(rel);
    if (speed > 1e-3f) {
        float decel = dragDecel(ammo, speed, air);
        rel *= dragStepSpeed(speed, decel, dt) / speed;
    }
    vel = rel + wind;

    Vec3 acc(0.0f, gravity * ammo.gravityScale, 0.0f);

    // Gyroscopic drift: Litz's t^1.83, differentiated into an acceleration.
    if (ammo.spinDrift != 0.0f && life > 0.02f) {
        Vec3 flat = Vec3(vel.x, 0.0f, vel.z);
        if (lengthSq(flat) > 1e-4f) {
            Vec3 right = normalize(cross(Vec3(0, 1, 0), normalize(flat)));
            acc += right * (1.519f * ammo.spinDrift * std::pow(life, -0.17f));
        }
    }
    vel += acc * dt;
}

// ------------------------------------------------------ recoil physics ------
RecoilImpulse computeRecoil(const AmmoSpec& ammo, float gunMass, float holdMass,
                            float boreHeight, float gyrRadius, float gasMul) {
    RecoilImpulse r;
    gunMass = std::max(gunMass, 0.1f);

    // Ejecta: every pellet of the payload, plus the powder gas leaving the
    // muzzle faster than the bullet itself.
    float payload = ammo.mass * (float)std::max(1, ammo.pellets);
    float gas = ammo.powderMass * ammo.gasFactor * gasMul;
    r.momentum = (payload + gas) * ammo.muzzleVelocity;

    r.gunVelocity = r.momentum / gunMass;
    r.energy = 0.5f * gunMass * sq(r.gunVelocity);

    // The bore sits above the pivot, so that momentum also spins the gun up.
    float inertia = std::max((gunMass + holdMass) * sq(gyrRadius), 1e-3f);
    r.pitchRate = r.momentum * boreHeight / inertia;
    return r;
}

const SurfaceInfo& surfaceInfo(Surface s) {
    int i = (int)s;
    if (i < 0 || i >= (int)Surface::Count) i = 0;
    return kSurfaces[i];
}

const char* surfaceName(Surface s) { return surfaceInfo(s).name; }

// ------------------------------------------------------------- IWorld -------
bool IWorld::traceExit(const Vec3& enter, const Vec3& dir, float maxDepth,
                       int ignore, TraceHit& out) const {
    // Shoot back from beyond the obstacle towards the entry point: the first
    // surface we meet is the far side of the wall we are inside of. Convex
    // geometry only, which is what walls and crates are.
    const Vec3 far_ = enter + dir * maxDepth;
    const Vec3 near_ = enter + dir * 0.001f;
    TraceHit back;
    if (!trace(far_, near_, ignore, back)) return false;

    out = back;
    out.t = maxDepth - back.t;                 // thickness crossed
    if (out.t < 0.0f) out.t = 0.0f;
    out.normal = -back.normal;                 // face the direction of travel
    return true;
}

// ------------------------------------------------------------- damage -------
float hitZoneMultiplier(HitZone z) {
    switch (z) {
        case HitZone::Head: return 3.0f;
        case HitZone::Neck: return 2.0f;
        case HitZone::Arm:  return 0.75f;
        case HitZone::Hand: return 0.60f;
        case HitZone::Leg:  return 0.70f;
        case HitZone::Foot: return 0.55f;
        default:            return 1.0f;
    }
}

float computeDamage(const AmmoSpec& ammo, float distance, float energyFrac,
                    HitZone zone, float armor) {
    float falloff = 1.0f;
    if (distance > ammo.falloffStart) {
        float t = invlerp(ammo.falloffStart, ammo.falloffEnd, distance);
        falloff = lerpf(1.0f, ammo.minDamageFrac, t);
    }
    float dmg = ammo.damage * falloff * saturate(energyFrac) * hitZoneMultiplier(zone);
    float block = saturate(armor) * (1.0f - saturate(ammo.armorPierce));
    return dmg * (1.0f - block);
}

float penetrationCost(const AmmoSpec& ammo, Surface s, float thickness) {
    const SurfaceInfo& si = surfaceInfo(s);
    if (!si.solid) thickness *= 0.25f;                  // water/foliage are cheap
    float radiusMm = ammo.caliber * 500.0f;             // m -> mm, then halved
    float areaMm2  = PI * sq(radiusMm);
    float power    = ammo.penetrationPower > 0.0f ? ammo.penetrationPower : 1.0f;
    return si.resistance * std::max(thickness, 0.0f) * areaMm2 / power;
}

bool rollRicochet(const AmmoSpec& ammo, Surface s, float cosIncidence, Rng& rng) {
    const SurfaceInfo& si = surfaceInfo(s);
    if (si.ricochetDeg <= 0.0f) return false;
    // Angle between the trajectory and the surface plane: small = grazing.
    float fromNormal = std::acos(clampf(std::fabs(cosIncidence), 0.0f, 1.0f));
    float grazingDeg = (HALF_PI - fromNormal) * RAD2DEG;
    if (grazingDeg > si.ricochetDeg) return false;
    float p = ammo.ricochetChance * (1.0f - grazingDeg / si.ricochetDeg);
    return rng.unit() < p;
}

Vec3 deflect(const Vec3& dir, const Vec3& normal, float scatterRad, Rng& rng) {
    Vec3 d = normalizeSafe(dir, Vec3(0, 0, 1));
    Vec3 n = normalizeSafe(normal, Vec3(0, 1, 0));
    Vec3 r = d - n * (2.0f * dot(d, n));
    return sampleCone(normalize(r), scatterRad, rng);
}

Vec3 sampleCone(const Vec3& dir, float halfAngle, Rng& rng) {
    Vec3 f = normalizeSafe(dir, Vec3(0, 0, 1));
    if (halfAngle <= 1e-6f) return f;

    Vec3 up = std::fabs(f.y) > 0.99f ? Vec3(1, 0, 0) : Vec3(0, 1, 0);
    Vec3 right = normalize(cross(up, f));
    Vec3 realUp = cross(f, right);

    // sqrt keeps the distribution uniform over the disc instead of centre heavy.
    float r     = std::tan(halfAngle) * std::sqrt(rng.unit());
    float theta = rng.unit() * TWO_PI;
    Vec3 offset = right * (r * std::cos(theta)) + realUp * (r * std::sin(theta));
    return normalize(f + offset);
}

Vec3 solveBallisticAim(const Vec3& from, const Vec3& target, float muzzleSpeed,
                       float gravity, const Vec3& targetVel, int iterations) {
    Vec3 aimPoint = target;
    if (muzzleSpeed <= 1e-3f) return normalizeSafe(target - from, Vec3(0, 0, 1));

    for (int i = 0; i < iterations; ++i) {
        float dist = length(aimPoint - from);
        float t    = dist / muzzleSpeed;
        // Lead the mover and lift the aim by the drop it will accumulate.
        // Vacuum: t = dist/v0, which is why the physical solver exists.
        aimPoint = target + targetVel * t + Vec3(0, 0.5f * gravity * sq(t), 0);
    }
    return normalizeSafe(aimPoint - from, Vec3(0, 0, 1));
}

static void flyBallistic(Vec3& pos, Vec3& vel, float& life, float& distance,
                         const AmmoSpec& ammo, float dt,
                         float gravity, const Vec3& wind, const Atmosphere& air) {
    stepBallisticVelocity(vel, life, ammo, dt, gravity, wind, air);
    Vec3 next = pos + vel * dt;
    distance += length(next - pos);
    pos = next;
    life += dt;
}

BallisticAim solveBallisticAimEx(const Vec3& from, const Vec3& target,
                                 const AmmoSpec& ammo, float gravity,
                                 const Vec3& wind, const Atmosphere& air,
                                 const Vec3& targetVel, int iterations) {
    BallisticAim out;
    Vec3 delta = target - from;
    float range = length(delta);
    out.dir = normalizeSafe(delta, Vec3(0, 0, 1));
    if (ammo.muzzleVelocity <= 1e-3f || range < 1e-3f) {
        out.reached = range < 1e-3f;
        out.impactSpeed = ammo.muzzleVelocity;
        return out;
    }

    // Same clock the live projectile uses (a 120 Hz frame chopped to one step).
    const float dt = 1.0f / 120.0f;
    const float maxT = ammo.maxLifetime > 0.05f ? ammo.maxLifetime : 6.0f;
    const int maxSteps = std::max(8, (int)(maxT / dt) + 4);
    Vec3 want = target;
    iterations = std::max(1, iterations);

    for (int iter = 0; iter < iterations; ++iter) {
        Vec3 wantDelta = want - from;
        float wantRange = std::max(length(wantDelta), 0.1f);
        Vec3 wantDir = wantDelta * (1.0f / wantRange);

        Vec3 pos = from, prev = from;
        Vec3 vel = out.dir * ammo.muzzleVelocity, prevVel = vel;
        float life = 0.0f, travelled = 0.0f, prevLife = 0.0f;
        bool crossed = false;

        for (int n = 0; n < maxSteps; ++n) {
            prev = pos; prevVel = vel; prevLife = life;
            flyBallistic(pos, vel, life, travelled, ammo, dt, gravity, wind, air);
            float along = dot(pos - from, wantDir);
            float prevAlong = dot(prev - from, wantDir);
            if (prevAlong < wantRange && along >= wantRange) {
                float u = (wantRange - prevAlong) / std::max(along - prevAlong, 1e-5f);
                pos = prev + (pos - prev) * u;
                vel = prevVel + (vel - prevVel) * u;
                life = prevLife + (life - prevLife) * u;
                crossed = true;
                break;
            }
            if (along > wantRange + 20.0f) break;
            if (lengthSq(vel) < 400.0f) break;
        }

        Vec3 los = wantDir;
        float along = dot(pos - from, los);
        Vec3 onLine = from + los * along;
        out.time = life;
        out.drop = onLine.y - pos.y;
        Vec3 right = normalizeSafe(cross(Vec3(0, 1, 0), los), Vec3(1, 0, 0));
        out.drift = dot(pos - onLine, right);
        out.impactSpeed = length(vel);
        out.miss = length(pos - want);
        out.reached = crossed && out.miss < 1.25f;

        want = target + targetVel * out.time;

        // Aim off by the miss at the target's range, not by the closest point
        // on the arc - an undershoot's closest point sits short of the target
        // and the correction then never grows.
        Vec3 error = want - pos;
        out.dir = normalizeSafe(out.dir * wantRange + error, out.dir);
        if (out.miss < 0.04f && iter > 0) break;
    }

    // After the last correction the residual miss is ~0, which is useless on
    // a reticle. Report the holdover / holdoff the launch actually took, in
    // metres at the (original) target's range.
    {
        float ground = std::max(lengthXZ(target - from), 0.1f);
        float flat = std::max(length(Vec3(out.dir.x, 0.0f, out.dir.z)), 1e-5f);
        float losRise = (target.y - from.y) / ground;
        out.drop = (out.dir.y / flat - losRise) * ground;
        Vec3 los = normalizeSafe(Vec3(target.x - from.x, 0.0f, target.z - from.z),
                                 Vec3(0, 0, 1));
        Vec3 right = normalizeSafe(cross(Vec3(0, 1, 0), los), Vec3(1, 0, 0));
        out.drift = -dot(out.dir, right) * ground;
    }
    return out;
}

// ---------------------------------------------------------- TestWorld -------
void TestWorld::addBox(const Vec3& center, const Vec3& halfSize, Surface s, int entity) {
    Box b;
    b.mn = center - halfSize;
    b.mx = center + halfSize;
    b.surface = s;
    b.entity = entity;
    boxes.push_back(b);
}

void TestWorld::addCharacter(const Vec3& feet, int entity, float armor) {
    Capsule c;
    c.base   = feet;
    c.entity = entity;
    c.armor  = armor;
    capsules.push_back(c);
}

// Slab test; only reports entries from the outside, which is what the exit
// trace in IWorld::traceExit relies on.
static bool rayBox(const Vec3& o, const Vec3& d, float len, const Vec3& mn, const Vec3& mx,
                   float& tOut, Vec3& nOut) {
    float tmin = 0.0f, tmax = len;
    int   axis = 0;
    float sign = 1.0f;

    const float od[3] = { o.x, o.y, o.z };
    const float dd[3] = { d.x, d.y, d.z };
    const float mnd[3] = { mn.x, mn.y, mn.z };
    const float mxd[3] = { mx.x, mx.y, mx.z };

    for (int i = 0; i < 3; ++i) {
        if (std::fabs(dd[i]) < 1e-8f) {
            if (od[i] < mnd[i] || od[i] > mxd[i]) return false;
            continue;
        }
        float inv = 1.0f / dd[i];
        float t1 = (mnd[i] - od[i]) * inv;
        float t2 = (mxd[i] - od[i]) * inv;
        float s  = -1.0f;
        if (t1 > t2) { float tmp = t1; t1 = t2; t2 = tmp; s = 1.0f; }
        if (t1 > tmin) { tmin = t1; axis = i; sign = s; }
        if (t2 < tmax) tmax = t2;
        if (tmin > tmax) return false;
    }
    if (tmin <= 0.0f) return false;             // started inside: no front face
    tOut = tmin;
    nOut = Vec3(axis == 0 ? sign : 0.0f, axis == 1 ? sign : 0.0f, axis == 2 ? sign : 0.0f);
    return true;
}

// Ray vs upright capsule (cylinder body + two spherical caps).
static bool rayCapsule(const Vec3& o, const Vec3& d, float len,
                       const Vec3& base, float height, float radius,
                       float& tOut, Vec3& nOut) {
    const float yLo = base.y + radius;
    const float yHi = base.y + height - radius;

    float best = len;
    bool  found = false;

    // Infinite cylinder in XZ.
    float ax = o.x - base.x, az = o.z - base.z;
    float a = d.x * d.x + d.z * d.z;
    if (a > 1e-8f) {
        float b = 2.0f * (ax * d.x + az * d.z);
        float c = ax * ax + az * az - radius * radius;
        float disc = b * b - 4.0f * a * c;
        if (disc >= 0.0f) {
            float sq_ = std::sqrt(disc);
            float t0 = (-b - sq_) / (2.0f * a);
            float t1 = (-b + sq_) / (2.0f * a);
            for (float t : { t0, t1 }) {
                if (t <= 0.0f || t >= best) continue;
                Vec3 p = o + d * t;
                if (p.y < yLo || p.y > yHi) continue;
                best = t;
                nOut = normalize(Vec3(p.x - base.x, 0.0f, p.z - base.z));
                found = true;
                break;
            }
        }
    }

    // Spherical caps.
    const Vec3 caps[2] = { Vec3(base.x, yLo, base.z), Vec3(base.x, yHi, base.z) };
    for (const Vec3& cc : caps) {
        Vec3 m = o - cc;
        float b = 2.0f * dot(m, d);
        float c = dot(m, m) - radius * radius;
        float disc = b * b - 4.0f * c;                  // |d| == 1
        if (disc < 0.0f) continue;
        float sq_ = std::sqrt(disc);
        float t0 = (-b - sq_) * 0.5f;
        float t1 = (-b + sq_) * 0.5f;
        for (float t : { t0, t1 }) {
            if (t <= 0.0f || t >= best) continue;
            best = t;
            nOut = normalize((o + d * t) - cc);
            found = true;
            break;
        }
    }

    if (found) tOut = best;
    return found;
}

// Raised ground: `t` comes in as the end of the ray and goes out as where it meets the
// land inside the hills' rectangle. From below there is no ground, as with the plane.
static bool rayLand(const Vec3& a, const Vec3& dir, float groundY, float& t, Vec3& n) {
    float from = 0.0f, to = t;
    auto clip = [&](float o, float d, float lo, float hi) {
        if (std::fabs(d) < 1e-9f) { if (o < lo || o > hi) to = -1.0f; return; }
        const float p = (lo - o) / d, q = (hi - o) / d;
        from = std::max(from, std::min(p, q)); to = std::min(to, std::max(p, q));
    };
    clip(a.x, dir.x, Land::x0, Land::x1);
    clip(a.z, dir.z, Land::z0, Land::z1);
    clip(a.y, dir.y, -1.0e9f, groundY + Land::top + 0.01f);
    if (to < from) return false;
    auto over = [&](float s) {
        const Vec3 p = a + dir * s;
        return p.y - groundY - Land::floor(p.x, p.z);
    };
    float gap = over(from);
    if (gap <= 0.0f) return false;
    const float closing = std::fabs(dir.y) + 0.2f;             // no street is as steep as one in five
    for (float s = from; s < to; ) {
        // Long strides while high: a house may stand two metres off the street beside it.
        const float next = std::min(to, s + std::max(1.5f, (gap - 2.5f) / closing));
        const float there = over(next);
        if (there > 0.0f) { s = next; gap = there; continue; }
        float lo = s, hi = next;
        for (int i = 0; i < 14; ++i) { const float mid = 0.5f * (lo + hi); (over(mid) > 0.0f ? lo : hi) = mid; }
        t = lo;
        const Vec3 p = a + dir * lo, q = a + dir * (hi + 0.01f);
        if (Land::floor(q.x, q.z) - Land::floor(p.x, p.z) > 0.04f) {
            // The step up to a house that stands higher than its pavement.
            n = std::fabs(dir.x) > std::fabs(dir.z) ? Vec3(dir.x > 0 ? -1.0f : 1.0f, 0, 0) : Vec3(0, 0, dir.z > 0 ? -1.0f : 1.0f);
            return true;
        }
        const bool level = Land::floor(p.x + 0.2f, p.z) == Land::floor(p.x - 0.2f, p.z) && Land::floor(p.x, p.z + 0.2f) == Land::floor(p.x, p.z - 0.2f);
        n = level ? Vec3(0, 1, 0) : normalize(Vec3(-Land::gradeAt(p.x, p.z, Vec3(1, 0, 0)), 1.0f, -Land::gradeAt(p.x, p.z, Vec3(0, 0, 1))));
        return true;
    }
    return false;
}

bool TestWorld::trace(const Vec3& a, const Vec3& b, int ignore, TraceHit& out) const {
    Vec3 delta = b - a;
    float len = length(delta);
    if (len < 1e-6f) return false;
    Vec3 dir = delta * (1.0f / len);

    TraceHit best;
    best.t = len;

    auto ground = [&](float t, const Vec3& n) {
        best.hit = true;
        best.t = t;
        best.pos = a + dir * t;
        best.normal = n;
        best.surface = groundSurfaceFn
                     ? groundSurfaceFn(groundSurfaceUser, best.pos.x, best.pos.z)
                     : groundSurface;
        best.entity = -1;
        best.zone = HitZone::Body;
        best.armor = 0.0f;
    };
    const bool hills = Land::floor
        && std::max(a.x, b.x) > Land::x0 && std::min(a.x, b.x) < Land::x1
        && std::max(a.z, b.z) > Land::z0 && std::min(a.z, b.z) < Land::z1;

    // Ground plane. Under a hill there is none.
    if (dir.y < -1e-6f && a.y > groundY) {
        float t = (groundY - a.y) / dir.y;
        const Vec3 p = a + dir * t;
        const bool under = hills && p.x > Land::x0 && p.x < Land::x1 && p.z > Land::z0 && p.z < Land::z1;
        if (t > 0.0f && t < best.t && !under) ground(t, Vec3(0, 1, 0));
    }

    for (const Box& box : boxes) {
        if (box.entity >= 0 && box.entity == ignore) continue;
        float t; Vec3 n;
        if (rayBox(a, dir, best.t, box.mn, box.mx, t, n) && t < best.t) {
            best.hit = true;
            best.t = t;
            best.pos = a + dir * t;
            best.normal = n;
            best.surface = box.surface;
            best.entity = box.entity;
            best.zone = HitZone::Body;
            best.armor = 0.0f;
        }
    }

    for (const Capsule& cap : capsules) {
        if (cap.entity == ignore) continue;
        float t; Vec3 n;
        if (rayCapsule(a, dir, best.t, cap.base, cap.height, cap.radius, t, n) && t < best.t) {
            Vec3 p = a + dir * t;
            float h = (p.y - cap.base.y) / std::max(cap.height, 1e-3f);
            HitZone zone = HitZone::Body;
            if      (h >= cap.headFrom) zone = HitZone::Head;
            else if (h >= cap.headFrom - 0.06f) zone = HitZone::Neck;
            else if (h < 0.08f) zone = HitZone::Foot;
            else if (h < 0.48f) zone = HitZone::Leg;

            best.hit = true;
            best.t = t;
            best.pos = p;
            best.normal = n;
            best.surface = Surface::Flesh;
            best.entity = cap.entity;
            best.zone = zone;
            best.armor = cap.armor;
        }
    }

    // Last: the march is then no longer than it has to be.
    if (hills) {
        float t = best.t; Vec3 n;
        if (rayLand(a, dir, groundY, t, n)) ground(t, n);
    }

    if (best.hit) out = best;
    return best.hit;
}

int TestWorld::overlapSphere(const Vec3& center, float radius, int ignore,
                             std::vector<OverlapHit>& out) const {
    out.clear();

    for (const Capsule& cap : capsules) {
        if (cap.entity == ignore) continue;
        Vec3  mid = Vec3(cap.base.x, cap.base.y + cap.height * 0.5f, cap.base.z);
        float bound = cap.height * 0.5f;                  // bounding sphere of the body
        if (length(mid - center) > radius + bound) continue;

        OverlapHit h;
        h.entity = cap.entity;
        h.center = mid;
        h.radius = bound;
        h.armor  = cap.armor;
        out.push_back(h);
    }

    for (const Box& box : boxes) {
        if (box.entity < 0 || box.entity == ignore) continue;
        Vec3  mid = (box.mn + box.mx) * 0.5f;
        float bound = length(box.mx - mid);
        if (length(mid - center) > radius + bound) continue;

        OverlapHit h;
        h.entity = box.entity;
        h.center = mid;
        h.radius = bound;
        out.push_back(h);
    }

    return (int)out.size();
}

} // namespace pm
