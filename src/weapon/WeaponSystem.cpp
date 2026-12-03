// =============================================================================
//  WeaponSystem.cpp - bullet simulation, impacts, tracers, event queue.
// =============================================================================
#include "WeaponSystem.h"

namespace pm {

static const int   kMaxProjectiles = 512;
static const int   kMaxTracers     = 256;
static const int   kMaxBounces     = 8;      // surfaces one round may interact with
static const float kDeadEnergy     = 15.0f;  // J below which a round is spent
static const float kEps            = 0.005f;

// Water as a medium: 800 times the density of air, and sound runs four times
// faster through it. The same drag equation then stops a rifle round in metres.
static Atmosphere makeWater() {
    Atmosphere w;
    w.density = 998.0f;
    w.speedOfSound = 1480.0f;
    return w;
}
static const Atmosphere kWater = makeWater();

// A supersonic round entering water cavitates and starts tumbling almost at
// once, so its real drag is far above the point first figure the drag equation
// would give. This is the factor that turns "stops in twenty metres" into the
// metre or two every ballistics gel test in water actually shows.
static const float kWaterTumble = 8.0f;

void WeaponSystem::init(IWorld* world, uint32_t seed) {
    m_world = world;
    m_rng.seed(seed);
    m_projectiles.clear();
    m_tracers.clear();
    m_events.clear();
    m_projectiles.reserve(64);
    m_tracers.reserve(32);
}

void WeaponSystem::clear() {
    for (Projectile& p : m_projectiles) p.active = false;
    for (Tracer& t : m_tracers) t.active = false;
    m_events.clear();
}

int WeaponSystem::liveProjectiles() const {
    int n = 0;
    for (const Projectile& p : m_projectiles) if (p.active) ++n;
    return n;
}

bool WeaponSystem::aimPoint(const Vec3& origin, const Vec3& dir, float maxDist, int ignore,
                            TraceHit& out) const {
    if (!m_world) return false;
    return m_world->trace(origin, origin + normalizeSafe(dir, Vec3(0, 0, 1)) * maxDist,
                          ignore, out);
}

bool WeaponSystem::predictImpact(const AmmoSpec& ammo, const Vec3& origin, const Vec3& dir,
                                 int ignore, TraceHit& out, float* timeOut) const {
    if (!m_world) return false;

    Vec3 pos = origin;
    Vec3 vel = normalizeSafe(dir, Vec3(0, 0, 1)) * ammo.muzzleVelocity;
    float life = 0.0f;
    float travelled = 0.0f;
    const float h = 0.01f;
    const float maxDist = ammo.maxRange > 1.0f ? ammo.maxRange : 400.0f;
    const float maxT = ammo.maxLifetime > 0.05f ? ammo.maxLifetime : 6.0f;
    const int maxSteps = std::min(800, (int)(maxT / h) + 4);

    for (int i = 0; i < maxSteps && travelled < maxDist; ++i) {
        stepBallisticVelocity(vel, life, ammo, h, m_gravity, m_wind, m_air);
        Vec3 next = pos + vel * h;
        TraceHit hit;
        if (m_world->trace(pos, next, ignore, hit)) {
            out = hit;
            if (timeOut) *timeOut = life + h * saturate(hit.t / std::max(length(next - pos), 1e-4f));
            return true;
        }
        travelled += length(next - pos);
        pos = next;
        life += h;
        if (kineticEnergy(ammo.mass, length(vel)) < kDeadEnergy) break;
    }
    if (timeOut) *timeOut = life;
    return false;
}

// ------------------------------------------------------------- firing -------
void WeaponSystem::pushShotEvent(WeaponEvent& e) {
    e.shotId = m_shotId;
    m_events.push_back(e);
}

void WeaponSystem::fireShot(const ShotRequest& req) {
    if (!req.ammo || !m_world) return;
    const AmmoSpec& ammo = *req.ammo;
    Rng& rng = req.rng ? *req.rng : m_rng;

    ++m_shotId;                         // one id per trigger pull, pellets share it
    m_shotHits = m_shotHeadshots = 0;
    m_shotDamage = 0.0f;

    const int pellets = std::max(1, ammo.pellets);
    const Vec3 aimDir = normalizeSafe(req.aimDir, Vec3(0, 0, 1));

    // Where the shot is aimed at, so bullets that leave the barrel (which sits
    // below and to the side of the eye) still converge on the crosshair.
    TraceHit conv;
    Vec3 convergePoint = req.aimOrigin + aimDir * ammo.maxRange;
    if (m_world->trace(req.aimOrigin, convergePoint, req.owner, conv))
        convergePoint = conv.pos;

    for (int i = 0; i < pellets; ++i) {
        float cone = req.spread + ammo.pelletSpread;
        Vec3 dir = sampleCone(aimDir, cone, rng);

        ++m_roundCounter;
        bool tracer = ammo.tracerEvery > 0 && (m_roundCounter % ammo.tracerEvery) == 0;

        if (ammo.kind == ProjectileKind::Hitscan) {
            traceHitscan(ammo, req.aimOrigin, dir, req.owner, req.muzzlePos, tracer);
            continue;
        }

        // Simulated round: spawn at the muzzle, pointed at the convergence
        // point, then rotated by the same dispersion cone.
        Vec3 toTarget = normalizeSafe(convergePoint - req.muzzlePos, aimDir);
        Vec3 launch = sampleCone(toTarget, cone, rng);

        Projectile* p = allocProjectile();
        if (!p) continue;
        float v0 = ammo.muzzleVelocity * std::max(req.velocityMul, 0.05f);
        p->ammo    = &ammo;
        p->kind    = ammo.kind;
        p->pos     = req.muzzlePos;
        p->prevPos = req.muzzlePos;
        p->vel     = launch * v0;
        p->muzzleEnergy = kineticEnergy(ammo.mass, v0);
        p->energy  = p->muzzleEnergy;
        p->distance = 0.0f;
        p->life    = 0.0f;
        p->fuse    = ammo.fuseTime;
        p->owner   = req.owner;
        p->penLeft = ammo.maxPenetrations;
        p->shotId  = m_shotId;
        p->tracer  = tracer || ammo.kind == ProjectileKind::Grenade;
        p->active  = true;
        p->resting = false;
        p->inWater = false;

        if (req.subDt > 0.0f) stepProjectile(*p, req.subDt);   // sub frame catch up
    }

    // Hitscan resolves inside this call, so the whole trigger pull can be
    // summed up right here - that is what a hitmarker needs. Simulated rounds
    // land later; group their Damage events by shotId instead.
    if (ammo.kind == ProjectileKind::Hitscan) {
        WeaponEvent r;
        r.type = WeaponEventType::ShotResult;
        r.shooter = req.owner;
        r.pos = req.muzzlePos;
        r.dir = aimDir;
        r.value = m_shotDamage;
        r.count = m_shotHits;
        r.zone = m_shotHeadshots > 0 ? HitZone::Head : HitZone::Body;
        pushShotEvent(r);
    }
}

void WeaponSystem::spawnGrenade(const AmmoSpec& ammo, const Vec3& pos, const Vec3& vel, int owner) {
    Projectile* p = allocProjectile();
    if (!p) return;
    p->ammo = &ammo;
    p->kind = ProjectileKind::Grenade;
    p->pos = p->prevPos = pos;
    p->vel = vel;
    p->muzzleEnergy = std::max(kineticEnergy(ammo.mass, length(vel)), 1.0f);
    p->energy = p->muzzleEnergy;
    p->distance = 0.0f;
    p->life = 0.0f;
    p->fuse = ammo.fuseTime;
    p->owner = owner;
    p->penLeft = 0;
    p->tracer = true;
    p->active = true;
    p->resting = false;
}

Projectile* WeaponSystem::allocProjectile() {
    for (Projectile& p : m_projectiles)
        if (!p.active) return &p;
    if ((int)m_projectiles.size() >= kMaxProjectiles) return nullptr;
    m_projectiles.push_back(Projectile());
    return &m_projectiles.back();
}

void WeaponSystem::spawnTracer(const Vec3& from, const Vec3& to, const AmmoSpec& ammo) {
    Vec3 d = to - from;
    float len = length(d);
    if (len < 0.2f || ammo.tracerSpeed <= 0.0f) return;

    Tracer* slot = nullptr;
    for (Tracer& t : m_tracers) if (!t.active) { slot = &t; break; }
    if (!slot) {
        if ((int)m_tracers.size() >= kMaxTracers) return;
        m_tracers.push_back(Tracer());
        slot = &m_tracers.back();
    }
    slot->from = from;
    slot->dir = d * (1.0f / len);
    slot->total = len;
    slot->travelled = 0.0f;
    slot->speed = ammo.tracerSpeed;
    slot->length = ammo.tracerLength;
    slot->active = true;
}

// ------------------------------------------------------------ hitscan -------
void WeaponSystem::traceHitscan(const AmmoSpec& ammo, const Vec3& origin, const Vec3& dir,
                                int owner, const Vec3& visualOrigin, bool tracer) {
    Pass st;
    st.pos = origin;
    st.dir = dir;
    st.muzzleEnergy = kineticEnergy(ammo.mass, ammo.muzzleVelocity);
    st.energy = st.muzzleEnergy;
    st.penLeft = ammo.maxPenetrations;
    st.distance = 0.0f;
    st.alive = true;

    // Hitscan still has to FLY. A straight ray at muzzle energy is what this
    // function used to be, and it made a 5.56 at 200 m hit as hard as it did
    // at the muzzle and sit on the reticle with no drop. Walk the same
    // velocity step the simulated round uses, resolve instantly, keep the
    // fire-rate of hitscan.
    Vec3 vel = dir * ammo.muzzleVelocity;
    float life = 0.0f;
    float remaining = ammo.maxRange;
    Vec3 endPoint = origin + dir * remaining;
    const float h = 0.01f;
    int bounces = 0;
    int steps = 0;
    const int kMaxSteps = 800;

    while (st.alive && remaining > 0.0f && steps < kMaxSteps && bounces < kMaxBounces) {
        ++steps;
        Vec3 a = st.pos;
        stepBallisticVelocity(vel, life, ammo, h, m_gravity, m_wind, m_air);
        Vec3 next = a + vel * h;
        float stepLen = length(next - a);
        if (stepLen < 1e-5f) break;

        TraceHit hit;
        if (!m_world->trace(a, next, owner, hit)) {
            reportNearMiss(a, next, owner, st.energy);
            st.distance += stepLen;
            remaining -= stepLen;
            st.pos = next;
            st.dir = normalizeSafe(vel, st.dir);
            st.energy = kineticEnergy(ammo.mass, length(vel));
            life += h;
            endPoint = next;
            if (st.energy < kDeadEnergy) break;
            continue;
        }

        st.distance += hit.t;
        remaining -= hit.t;
        endPoint = hit.pos;
        reportNearMiss(a, hit.pos, owner, st.energy);
        st.dir = normalizeSafe(vel, st.dir);
        st.energy = kineticEnergy(ammo.mass, length(vel));
        life += h * saturate(hit.t / stepLen);

        float before = st.distance;
        if (!resolveSurface(st, hit, ammo, owner)) break;
        ++bounces;

        if (st.inWater) {
            // A ray cannot model 800x the drag, so give the round the range its
            // energy buys and end it there.
            float perMetre = std::max(penetrationCost(ammo, Surface::Water, 1.0f), 1.0f);
            endPoint = st.pos + st.dir * std::min(st.energy / perMetre, remaining);
            break;
        }
        remaining -= (st.distance - before) + kEps;   // material crossed inside
        vel = st.dir * length(vel);
    }

    if (tracer) spawnTracer(visualOrigin, endPoint, ammo);
}

// ------------------------------------------------- impact resolution --------
bool WeaponSystem::resolveSurface(Pass& st, const TraceHit& hit, const AmmoSpec& ammo, int owner) {
    const SurfaceInfo& si = surfaceInfo(hit.surface);
    const float energyFrac = st.muzzleEnergy > 0.0f ? saturate(st.energy / st.muzzleEnergy) : 0.0f;

    WeaponEvent ie;
    ie.type = hit.surface == Surface::Water ? WeaponEventType::Splash
                                            : WeaponEventType::Impact;
    ie.shooter = owner;
    ie.entity = hit.entity;
    ie.pos = hit.pos;
    ie.dir = hit.normal;
    ie.surface = hit.surface;
    ie.zone = hit.zone;
    ie.value = st.energy;
    pushShotEvent(ie);

    if (hit.entity >= 0) {
        WeaponEvent de;
        de.type = WeaponEventType::Damage;
        de.shooter = owner;
        de.entity = hit.entity;
        de.pos = hit.pos;
        de.dir = st.dir;
        de.surface = hit.surface;
        de.zone = hit.zone;
        de.value = computeDamage(ammo, st.distance, energyFrac, hit.zone, hit.armor);
        de.impulse = ammo.impulse * energyFrac;      // push along the travel dir
        pushShotEvent(de);

        ++m_shotHits;
        m_shotDamage += de.value;
        if (hit.zone == HitZone::Head) ++m_shotHeadshots;
    }

    // dot of the trajectory with the surface: 1 = straight on, 0 = grazing.
    float cosInc = clampf(std::fabs(dot(st.dir, hit.normal)), 0.0f, 1.0f);

    // ---- ricochet (water counts: that is how a stone skips) ----
    if ((si.solid || hit.surface == Surface::Water) && st.penLeft > 0 &&
        rollRicochet(ammo, hit.surface, cosInc, m_rng)) {
        st.dir = deflect(st.dir, hit.normal, 0.05f, m_rng);
        st.energy *= lerpf(0.65f, 0.25f, cosInc);      // grazing keeps more energy
        st.pos = hit.pos + st.dir * kEps;
        --st.penLeft;

        WeaponEvent re = ie;
        re.type = WeaponEventType::Ricochet;
        re.dir = st.dir;
        re.value = st.energy;
        pushShotEvent(re);

        st.alive = st.energy > kDeadEnergy;
        return st.alive;
    }

    // ---- water: no penetration budget, the medium itself does the stopping ----
    if (hit.surface == Surface::Water) {
        st.inWater = !st.inWater;                    // going in, or coming back out
        st.energy *= 0.92f;                          // breaking the surface costs a little
        st.pos = hit.pos + st.dir * kEps;
        st.dir = sampleCone(st.dir, 0.008f, m_rng);
        st.alive = st.energy > kDeadEnergy;
        return st.alive;
    }

    // ---- penetration ----
    float thickness = si.maxThickness;
    TraceHit exit;
    if (m_world->traceExit(hit.pos + st.dir * 0.001f, st.dir,
                           si.maxThickness * 2.0f + 0.05f, owner, exit))
        thickness = std::max(exit.t, 0.001f);

    // An angled shot has to chew through more material than the wall is thick.
    float path = thickness / std::max(cosInc, 0.15f);
    float cost = penetrationCost(ammo, hit.surface, path);

    if (st.penLeft > 0 && st.energy > cost + kDeadEnergy) {
        st.energy -= cost;
        st.pos = hit.pos + st.dir * (thickness + kEps);
        st.distance += thickness;
        st.dir = sampleCone(st.dir, 0.02f * (1.0f - energyFrac) + 0.004f, m_rng);  // tumbling
        if (si.solid) --st.penLeft;

        WeaponEvent pe = ie;
        pe.type = WeaponEventType::Penetrate;
        pe.pos = st.pos;
        pe.dir = st.dir;
        pe.value = thickness;
        pushShotEvent(pe);
        return true;
    }

    st.alive = false;
    return false;
}

// ------------------------------------------------------- near misses --------
void WeaponSystem::reportNearMiss(const Vec3& a, const Vec3& b, int owner, float energy) {
    if (m_suppressRadius <= 0.0f || !m_world) return;

    Vec3 seg = b - a;
    float len = length(seg);
    if (len < 0.01f) return;

    Vec3 mid = a + seg * 0.5f;
    if (m_world->overlapSphere(mid, len * 0.5f + m_suppressRadius, owner, m_nearby) <= 0)
        return;

    for (const OverlapHit& oh : m_nearby) {
        float t = saturate(dot(oh.center - a, seg) / (len * len));
        Vec3  closest = a + seg * t;
        float dist = length(oh.center - closest);

        if (dist < oh.radius * 0.5f) continue;                 // that is a hit, not a miss
        if (dist > m_suppressRadius + oh.radius * 0.5f) continue;

        WeaponEvent e;
        e.type = WeaponEventType::Whizz;
        e.shooter = owner;
        e.entity = oh.entity;
        e.pos = closest;
        e.dir = seg * (1.0f / len);
        e.value = dist;                                        // how close it came
        e.impulse = energy;                                    // how much crack it had
        pushShotEvent(e);
    }
}

// -------------------------------------------------------- simulation --------
void WeaponSystem::stepProjectile(Projectile& p, float dt) {
    const AmmoSpec& ammo = *p.ammo;
    p.prevPos = p.pos;
    m_shotId = p.shotId;                    // events keep pointing at their shot

    if (!p.resting) {
        // Drag works against the air, so wind bends long shots and a cold dense
        // day bleeds velocity faster. Both come from the weather module. Under
        // water the same equation runs against 800 times the density.
        // Drag is integrated in closed form on the speed relative to the medium,
        // which stays stable even at the thousand g the water applies.
        if (p.inWater) {
            Vec3 rel = p.vel;
            float speed = length(rel);
            if (speed > 1e-3f) {
                float decel = dragDecel(ammo, speed, kWater) * kWaterTumble;
                rel *= dragStepSpeed(speed, decel, dt) / speed;
            }
            p.vel = rel + Vec3(0.0f, m_gravity * ammo.gravityScale * dt, 0.0f);
        } else {
            stepBallisticVelocity(p.vel, p.life, ammo, dt, m_gravity, m_wind, m_air);

            // Falling back through the sound barrier shakes a bullet loose: the
            // shock wave reattaches and the round wobbles before it settles.
            if (ammo.transonicYaw > 0.0f) {
                float now = length(p.vel);
                float mach = now / std::max(m_air.speedOfSound, 1.0f);
                if (mach > 0.88f && mach < 1.25f)
                    p.vel = sampleCone(p.vel * (1.0f / now), ammo.transonicYaw * dt, m_rng) * now;
            }
        }
    }

    Vec3 next = p.pos + p.vel * dt;

    TraceHit hit;
    if (m_world->trace(p.pos, next, p.owner, hit)) {
        if (p.kind == ProjectileKind::Grenade) {
            const SurfaceInfo& si = surfaceInfo(hit.surface);

            WeaponEvent ie;
            ie.type = WeaponEventType::Impact;
            ie.shooter = p.owner;
            ie.entity = hit.entity;
            ie.pos = hit.pos;
            ie.dir = hit.normal;
            ie.surface = hit.surface;
            ie.value = length(p.vel);
            pushShotEvent(ie);

            // No fuse means it goes off on contact (a rifle grenade). The
            // epicentre sits just off the surface it struck.
            if (ammo.fuseTime <= 0.0f) {
                p.pos = hit.pos + hit.normal * 0.05f;
                explode(p);
                p.active = false;
                return;
            }

            Vec3 n = hit.normal;
            Vec3 vn = n * dot(p.vel, n);
            Vec3 vt = p.vel - vn;
            p.vel = vt * si.friction - vn * (ammo.bounce * si.bounce * 2.0f);
            p.pos = hit.pos + n * 0.02f;

            if (length(p.vel) < 0.6f) { p.resting = true; p.vel = Vec3(); }
        } else {
            Pass st;
            st.pos = p.pos;
            st.dir = normalizeSafe(p.vel, Vec3(0, 0, 1));
            st.energy = p.energy;
            st.muzzleEnergy = p.muzzleEnergy;
            st.distance = p.distance + hit.t;
            st.penLeft = p.penLeft;
            st.alive = true;
            st.inWater = p.inWater;

            reportNearMiss(p.pos, hit.pos, p.owner, p.energy);
            bool alive = resolveSurface(st, hit, ammo, p.owner);
            p.distance = st.distance;
            p.penLeft = st.penLeft;
            p.energy = st.energy;
            p.pos = st.pos;
            p.inWater = st.inWater;
            if (!alive) { p.pos = hit.pos; p.active = false; return; }

            float newSpeed = std::sqrt(2.0f * std::max(st.energy, 0.0f) /
                                       std::max(ammo.mass, 1e-4f));
            p.vel = st.dir * newSpeed;
        }
    } else {
        if (p.kind != ProjectileKind::Grenade)
            reportNearMiss(p.pos, next, p.owner, p.energy);
        p.distance += length(next - p.pos);
        p.pos = next;
        p.energy = kineticEnergy(ammo.mass, length(p.vel));
    }

    p.life += dt;
    if (ammo.fuseTime > 0.0f) {
        p.fuse -= dt;
        if (p.fuse <= 0.0f) { explode(p); p.active = false; return; }
    }
    if (p.distance > ammo.maxRange || p.life > ammo.maxLifetime ||
        (p.kind == ProjectileKind::Bullet && p.energy < kDeadEnergy))
        p.active = false;
}

void WeaponSystem::explode(const Projectile& p) {
    const AmmoSpec& ammo = *p.ammo;
    if (ammo.explodeRadius <= 0.0f) return;

    WeaponEvent e;
    e.type = WeaponEventType::Explosion;
    e.shooter = p.owner;
    e.pos = p.pos;
    e.dir = Vec3(0, 1, 0);
    e.value = ammo.explodeRadius;
    e.count = (int)ammo.explodeDamage;
    pushShotEvent(e);

    if (ammo.explodeDamage <= 0.0f || !m_world) return;
    if (m_world->overlapSphere(p.pos, ammo.explodeRadius, -1, m_overlap) <= 0) return;

    for (const OverlapHit& oh : m_overlap) {
        // Three probes up the body: a target behind a low wall only catches the
        // part of the blast that can see it.
        const Vec3 up(0.0f, oh.radius * 0.8f, 0.0f);
        const Vec3 probes[3] = { oh.center, oh.center + up, oh.center - up };

        int   visible = 0;
        float nearest = ammo.explodeRadius;
        for (const Vec3& probe : probes) {
            Vec3 d = probe - p.pos;
            float dist = length(d);
            if (dist > ammo.explodeRadius) continue;

            Vec3 dir = dist > 1e-4f ? d * (1.0f / dist) : Vec3(0, 1, 0);
            // Step off whatever the grenade is lying against, or the blast
            // would be blocked by the very floor it landed on.
            Vec3 origin = p.pos + dir * 0.08f;

            TraceHit t;
            bool blocked = m_world->trace(origin, probe, oh.entity, t) && t.t < dist - 0.12f;
            if (blocked) continue;

            ++visible;
            nearest = std::min(nearest, dist);
        }
        if (visible == 0) continue;                        // full cover

        float cover = (float)visible / 3.0f;
        float t = saturate(nearest / ammo.explodeRadius);
        float falloff = 1.0f - t * t;                      // full power at the centre
        float block = saturate(oh.armor) * (1.0f - saturate(ammo.armorPierce));

        WeaponEvent de;
        de.type = WeaponEventType::Damage;
        de.shooter = p.owner;
        de.entity = oh.entity;
        de.pos = oh.center;
        de.dir = normalizeSafe(oh.center - p.pos, Vec3(0, 1, 0));
        de.zone = HitZone::Body;
        de.value = ammo.explodeDamage * falloff * cover * (1.0f - block);
        de.impulse = ammo.impulse * falloff * cover;
        pushShotEvent(de);
    }
}

void WeaponSystem::update(float dt) {
    if (!m_world || dt <= 0.0f) return;

    // Small fixed substeps keep fast rounds stable without over-tracing.
    int steps = (int)std::ceil(dt / 0.01f);
    steps = std::max(1, std::min(steps, 4));
    float h = dt / (float)steps;

    for (Projectile& p : m_projectiles) {
        if (!p.active) continue;
        for (int s = 0; s < steps && p.active; ++s) stepProjectile(p, h);
    }

    for (Tracer& t : m_tracers) {
        if (!t.active) continue;
        t.travelled += t.speed * dt;
        if (t.travelled - t.length > t.total) t.active = false;
    }
}

void WeaponSystem::collectTracers(std::vector<TracerSegment>& out) const {
    out.clear();
    for (const Tracer& t : m_tracers) {
        if (!t.active) continue;
        float head = std::min(t.travelled, t.total);
        float tail = std::max(0.0f, t.travelled - t.length);
        if (tail >= t.total) continue;
        TracerSegment s;
        s.a = t.from + t.dir * tail;
        s.b = t.from + t.dir * head;
        s.alpha = 1.0f - saturate(tail / std::max(t.total, 0.001f)) * 0.5f;
        out.push_back(s);
    }
    // A round in flight is a real object: draw it either way, and let the
    // tracer flag decide how brightly it burns.
    for (const Projectile& p : m_projectiles) {
        if (!p.active) continue;
        TracerSegment s;
        s.a = p.prevPos;
        s.b = p.pos;
        s.alpha = p.tracer ? 1.0f : 0.35f;
        out.push_back(s);
    }
}

} // namespace pm
