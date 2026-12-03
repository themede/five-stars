#include "Wildlife.h"
#include "Objects.h"
#include "../world/Ground.h"
#include "../audio/Hearing.h"
#include <algorithm>
#include <cmath>

namespace pm {

float Wildlife::rnd01() {
    m_rng = m_rng * 1664525u + 1013904223u;
    return (float)((m_rng >> 8) & 0xFFFFFF) / 16777215.0f;
}
float Wildlife::rndRange(float a, float b) { return a + (b - a) * rnd01(); }

float Wildlife::groundAt(float x, float z) const {
    if (m_ground) return m_ground->heightAt(x, z);
    return m_world.height ? m_world.height(m_world.heightUser, x, z) : 0.0f;
}

static bool onBlockTop(const Obstacle& o, const Vec3& p) {
    return p.y >= o.center.y + o.half.y - 0.12f && o.half.y * 2.0f < 2.55f;
}

// A bench or a crate under the pads is the ground. A brownstone is not.
static float lidUnder(const AnimalWorld& w, const Vec3& p, float ground) {
    float best = ground;
    if (!w.blocks) return best;
    for (const Obstacle& o : *w.blocks) {
        if (!o.blocksBody()) continue;
        const float top = o.center.y + o.half.y;
        if (top <= best + 0.02f || o.half.y * 2.0f >= 2.55f) continue;
        if (p.y < top - 0.42f) continue;   // falling onto it is a landing
        if (std::fabs(p.x - o.center.x) > o.half.x - 0.02f) continue;
        if (std::fabs(p.z - o.center.z) > o.half.z - 0.02f) continue;
        best = top;
    }
    return best;
}

Vec3 Wildlife::groundNormal(float x, float z) const {
    if (m_ground) return m_ground->normalAt(x, z);
    if (!m_world.height) return Vec3(0, 1, 0);
    const float eps = 0.35f;
    return heightFieldNormal(groundAt(x - eps, z), groundAt(x + eps, z),
                             groundAt(x, z - eps), groundAt(x, z + eps), eps);
}

void Wildlife::applyGround(WildAnimal& a) {
    const float x = a.body.pos().x, z = a.body.pos().z;
    float field = groundAt(x, z);
    Vec3 n = groundNormal(x, z);
    float traction = m_grip;
    float sink = 0.0f;
    if (m_ground) {
        const GroundSample s = m_ground->sample(x, z);
        field = s.height;
        n = s.normal;
        traction = combinedTraction(m_grip, s.feel);
        sink = s.feel.sink;
    }
    const float g = lidUnder(m_world, a.body.pos(), field);
    const bool onPerch = a.mind.perched && !a.body.st.airborne;
    const bool onLid = g > field + 0.02f;
    a.body.st.groundY = onPerch ? std::max(a.mind.perchY, g) : g;
    a.body.setGroundNormal((onPerch || onLid) ? Vec3(0, 1, 0) : n);
    a.body.setTraction(traction);
    a.body.setSink((onPerch || onLid) ? 0.0f : sink);
}

void Wildlife::init(uint32_t seed) {
    m_rng = seed ? seed : 1u;
    // One reference rig per species, at the species reference size. Every
    // mesh is built from these and every animal is skinned onto its own rig
    // scaled to match, so a runt and a big one share one mesh.
    for (int i = 0; i < (int)Species::Count; ++i)
        m_ref[i].build(animalSpec((Species)i).body, 1.0f);
    m_animals.clear();
    m_sense.clear();
    m_catches = 0;
    m_populated = false;
}

int Wildlife::spawn(Species s, const Vec3& at, float homeRange) {
    const AnimalSpec& sp = animalSpec(s);
    WildAnimal a;
    float size = 1.0f + (rnd01() * 2.0f - 1.0f) * sp.sizeVar;
    a.body.build(s, size, (uint32_t)(m_rng ^ 0xA5A5u));
    float gy = groundAt(at.x, at.z);
    a.body.place(Vec3(at.x, gy, at.z), rndRange(-PI, PI), gy);
    a.body.entity = entityBase + (int)m_animals.size();
    a.body.variant = (int)(rnd01() * 3.0f) % 3;
    // Health follows mass, not a shared 100: a 9 mm that drops a rat only
    // wounds a deer, and that falls out of the kilograms rather than a table.
    a.body.health = 16.0f + a.body.mass * 2.4f;
    animalRoll(a.mind, sp, m_rng);
    animalStart(a.mind, Vec3(at.x, gy, at.z), homeRange);
    a.spawnHome = a.mind.home;
    m_animals.push_back(a);
    // Every gait in the list points at the rig inside its own body, and a
    // vector that grows moves all of them. Re-point the lot, every time.
    for (WildAnimal& w : m_animals) w.body.rebind();
    return (int)m_animals.size() - 1;
}

int Wildlife::spawnGroup(Species s, const Vec3& at, float spread, float homeRange) {
    const AnimalSpec& sp = animalSpec(s);
    int n = sp.groupMin + (int)(rnd01() * (float)(sp.groupMax - sp.groupMin + 1));
    n = std::max(1, std::min(n, sp.groupMax));
    int first = -1;
    for (int i = 0; i < n; ++i) {
        float a = rndRange(-PI, PI);
        float r = spread * std::sqrt(rnd01());
        Vec3 p = at + Vec3(std::cos(a) * r, 0.0f, std::sin(a) * r);
        int idx = spawn(s, p, homeRange);
        // One group, one home: that is what keeps a flock a flock instead of
        // six birds who happen to have started together.
        m_animals[(size_t)idx].mind.home = at;
        m_animals[(size_t)idx].spawnHome = at;
        if (first < 0) first = idx;
    }
    return first;
}

// ---------------------------------------------------------------------------
//  Who lives where. The habitat in the species table decides it, and the shore
//  line splits the world into town and water the same way the sea does for
//  everything else.
// ---------------------------------------------------------------------------
void Wildlife::populate(const Vec3& centre, float radius, float shoreZ) {
    m_centre = centre;
    m_radius = radius;
    m_shoreZ = shoreZ;
    m_populated = true;

    auto spot = [&](Habitat h) {
        for (int tries = 0; tries < 24; ++tries) {
            float a = rndRange(-PI, PI);
            float r = radius * (0.25f + 0.75f * std::sqrt(rnd01()));
            Vec3 p = centre + Vec3(std::cos(a) * r, 0.0f, std::sin(a) * r);
            float z = p.z;
            bool ok = true;
            switch (h) {
                case Habitat::Shore: ok = (z > shoreZ - 14.0f && z < shoreZ + 4.0f); break;
                case Habitat::Field: ok = (z < shoreZ - 40.0f); break;
                default:             ok = (z < shoreZ - 6.0f); break;
            }
            if (!ok) continue;
            if (groundAt(p.x, p.z) < -0.4f) continue;      // in the sea
            p.y = groundAt(p.x, p.z);
            return p;
        }
        return centre;
    };

    // A street's worth of everything. The numbers are what a town actually
    // looks like: a lot of pigeons, a few rats you rarely see, one or two dogs.
    spawnGroup(Species::Pigeon,  spot(Habitat::Street), 4.0f, 26.0f);
    spawnGroup(Species::Pigeon,  spot(Habitat::Street), 4.0f, 26.0f);
    spawnGroup(Species::Crow,    spot(Habitat::Roof),   8.0f, 40.0f);
    spawnGroup(Species::Rat,     spot(Habitat::Street), 2.5f, 12.0f);
    spawnGroup(Species::Rat,     spot(Habitat::Street), 2.5f, 12.0f);
    spawnGroup(Species::Cat,     spot(Habitat::Yard),   2.0f, 18.0f);
    spawnGroup(Species::Cat,     spot(Habitat::Yard),   2.0f, 18.0f);
    spawnGroup(Species::Dog,     spot(Habitat::Street), 3.0f, 30.0f);
    spawnGroup(Species::Seagull, spot(Habitat::Shore),  7.0f, 45.0f);
    spawnGroup(Species::Goat,    spot(Habitat::Field),  5.0f, 30.0f);
    spawnGroup(Species::Deer,    spot(Habitat::Field),  6.0f, 55.0f);
}

// ---------------------------------------------------------------------------
void Wildlife::buildSenses() {
    m_sense.resize(m_animals.size());
    for (size_t i = 0; i < m_animals.size(); ++i) {
        const WildAnimal& a = m_animals[i];
        AnimalSense& s = m_sense[i];
        s.pos = a.body.pos();
        s.vel = a.body.st.vel;
        s.species = a.body.species;
        s.mass = a.body.mass;
        s.radius = a.body.radius;
        s.fear = a.mind.fear;
        s.airborne = a.body.st.airborne;
        s.alive = a.alive;
    }
    m_world.animals = &m_sense;
}

void Wildlife::think(float dt) {
    buildSenses();

    for (size_t i = 0; i < m_animals.size(); ++i) {
        WildAnimal& a = m_animals[i];
        applyGround(a);
        a.body.setWind(m_wind);
        if (!a.alive) {
            a.deadTime += dt;
            a.body.st.lying = true;
            AnimalDrive rest;
            rest.lying = true;
            a.body.move(rest, dt);
            continue;
        }

        AnimalDrive d;
        animalThink(a.mind, a.body, m_world, (int)i, dt, d);
        a.body.move(d, dt);
    }

    // Did anybody catch anything? A catch is not a kill here - the point of it
    // is the scatter, and a town with a permanent pile of dead pigeons in it
    // is a different game.
    for (size_t i = 0; i < m_animals.size(); ++i) {
        WildAnimal& a = m_animals[i];
        if (!a.alive || a.mind.act != AnimalAct::Chase) continue;
        int t = a.mind.target;
        if (t < 0 || t >= (int)m_animals.size() || t == (int)i) continue;
        WildAnimal& prey = m_animals[(size_t)t];
        if (!prey.alive) continue;
        float d = lengthXZ(prey.body.pos() - a.body.pos());
        if (d > a.body.radius + prey.body.radius + 0.12f) continue;
        a.mind.hunger = std::max(0.0f, a.mind.hunger - 0.45f);
        a.mind.content = saturate(a.mind.content + 0.35f);
        a.mind.act = AnimalAct::Watch;
        a.mind.hold = 2.0f;
        a.mind.target = -1;
        // The prey gets the fright of its life and the speed that goes with it.
        prey.mind.fear = 1.0f;
        prey.mind.startle = 1.0f;
        prey.mind.threatPos = a.body.pos();
        prey.mind.hasThreat = true;
        prey.mind.hold = 0.0f;
        ++m_catches;
    }
}

// ---------------------------------------------------------------------------
void Wildlife::settleOne(WildAnimal& a, float dt) {
    AnimalBody& b = a.body;
    if (b.st.airborne) return;

    // Out of the blocks. Positional, like the crowd: push out by the overlap
    // and take away the velocity that was driving into it.
    if (m_world.blocks) {
        for (const Obstacle& o : *m_world.blocks) {
            if (!o.blocksBody()) continue;
            Vec3 p = b.st.pos;
            if (onBlockTop(o, p)) continue;
            float dx = p.x - o.center.x, dz = p.z - o.center.z;
            float ex = o.half.x + b.radius, ez = o.half.z + b.radius;
            float ox = ex - std::fabs(dx), oz = ez - std::fabs(dz);
            if (ox <= 0.0f || oz <= 0.0f) continue;
            if (ox < oz) {
                b.st.pos.x = o.center.x + signf(dx) * ex;
                if (signf(dx) * b.st.vel.x < 0.0f) b.st.vel.x = 0.0f;
            } else {
                b.st.pos.z = o.center.z + signf(dz) * ez;
                if (signf(dz) * b.st.vel.z < 0.0f) b.st.vel.z = 0.0f;
            }
            b.st.speed = lengthXZ(b.st.vel);
        }
    }

    // Out of the people. One sided on purpose: a pigeon does not move a person,
    // and whether a dog does is the crowd's business, not this module's.
    if (m_world.people) {
        for (const PersonSense& ps : *m_world.people) {
            Vec3 d = b.st.pos - ps.pos;
            d.y = 0.0f;
            float room = ps.radius + b.radius;
            float dist = lengthXZ(d);
            if (dist > room || dist < 1e-4f) continue;
            b.st.pos = b.st.pos + normalize(d) * (room - dist);
        }
    }

    // Back onto the surface, and out of the sea if it does not care for water.
    // standY keeps the pads in the dirt; a lid or a perch is still a crust.
    const float field = groundAt(b.st.pos.x, b.st.pos.z);
    float g = lidUnder(m_world, b.st.pos, field);
    if (a.mind.perched) g = std::max(g, a.mind.perchY);
    if (a.mind.perched || g > field + 0.02f) b.setSink(0.0f);
    b.st.groundY = g;
    b.st.pos.y = b.st.standY();

    if (b.spec().waterShy > 0.5f && m_world.waterY > -1.0e5f && g < m_world.waterY - 0.25f) {
        // Wading out of its depth: walk back up the beach the short way.
        Vec3 inland = normalizeSafe(Vec3(b.st.pos.x - m_centre.x, 0, b.st.pos.z - m_centre.z),
                                    Vec3(0, 0, -1)) * -1.0f;
        b.st.pos = b.st.pos + inland * (2.0f * dt * std::max(b.spec().walkSpeed, 0.5f));
    }
}

void Wildlife::resolve(float dt) {
    // Everybody against everybody, mass weighted. Small numbers of animals and
    // a straight O(n^2): forty bodies is nothing, and a grid here would be a
    // structure to keep correct for no measurable gain.
    for (size_t i = 0; i < m_animals.size(); ++i) {
        WildAnimal& A = m_animals[i];
        if (!A.alive || A.body.st.airborne) continue;
        for (size_t j = i + 1; j < m_animals.size(); ++j) {
            WildAnimal& B = m_animals[j];
            if (!B.alive || B.body.st.airborne) continue;
            Vec3 d = B.body.st.pos - A.body.st.pos;
            d.y = 0.0f;
            float room = A.body.radius + B.body.radius;
            float dist = lengthXZ(d);
            if (dist > room || dist < 1e-4f) continue;
            Vec3 n = normalize(d);
            float overlap = room - dist;
            float ma = A.body.mass, mb = B.body.mass;
            float share = mb / std::max(ma + mb, 1e-3f);
            A.body.st.pos = A.body.st.pos - n * (overlap * share);
            B.body.st.pos = B.body.st.pos + n * (overlap * (1.0f - share));
        }
    }
    for (WildAnimal& a : m_animals) settleOne(a, dt);
}

void Wildlife::animate(float dt) {
    for (WildAnimal& a : m_animals) {
        // One mesh per species, built at the species reference size; this
        // animal has its own rig at its own size, so the mesh is scaled onto
        // it - the same trick that gives the crowd one body mesh per height.
        const AnimalRig& ref = m_ref[(int)a.body.species];
        a.body.animate(dt, &ref.skel, a.body.rig.scale);
    }
}

// ---------------------------------------------------------------------------
void Wildlife::stream(const Vec3& viewPos, const Vec3& viewFwd) {
    if (!m_populated) return;
    Vec3 fwd = normalizeSafe(Vec3(viewFwd.x, 0, viewFwd.z), Vec3(0, 0, 1));
    for (WildAnimal& a : m_animals) {
        Vec3 d = a.body.pos() - viewPos;
        d.y = 0.0f;
        float dist = lengthXZ(d);
        if (dist < cullRange) continue;
        if (a.alive && dot(normalizeSafe(d, fwd), fwd) > 0.2f) continue;  // still ahead: leave it

        // Put it back in front of the camera, out to the side and out of sight.
        float ang = rndRange(-1.1f, 1.1f);
        float r = rndRange(cullRange * 0.45f, cullRange * 0.78f);
        Vec3 dir(fwd.x * std::cos(ang) + fwd.z * std::sin(ang), 0.0f,
                 -fwd.x * std::sin(ang) + fwd.z * std::cos(ang));
        Vec3 p = viewPos + dir * r;
        float g = groundAt(p.x, p.z);
        if (g < -0.3f && a.body.spec().waterShy > 0.5f) continue;  // that is the sea
        a.body.place(Vec3(p.x, g, p.z), rndRange(-PI, PI), g);
        a.body.health = 16.0f + a.body.mass * 2.4f;
        a.body.stamina = 1.0f;
        a.alive = true;
        a.deadTime = 0.0f;
        animalStart(a.mind, Vec3(p.x, g, p.z), a.mind.range);
    }
}

void Wildlife::startle(const Vec3& at, float radius, float strength) {
    HearWall walls[64];
    int nWall = 0;
    if (m_world.blocks) {
        for (const Obstacle& o : *m_world.blocks) {
            if (nWall >= 64) break;
            if (o.half.y < 0.45f) continue;
            if (looksMovable(o.half)) continue;   // a crate is not a shed
            HearWall& w = walls[nWall++];
            w.center = o.center;
            w.half = o.half;
            w.absorb = (o.half.y >= 1.20f) ? 0.86f : 0.48f;
        }
    }

    for (WildAnimal& a : m_animals) {
        if (!a.alive) continue;
        // Hearing is a species number: a bang that empties a street of pigeons
        // is barely worth a look to something that cannot hear it.
        float r = std::min(radius, a.body.spec().hearing);
        const Vec3 ear = a.body.pos() + Vec3(0.0f, a.body.bodyHeight(), 0.0f);
        const float open = hearOcclusion(at, ear, walls, nWall);
        if (open < 0.04f) continue;
        animalStartle(a.mind, a.body, at, r, strength * open);
    }
}

int Wildlife::indexOfEntity(int entity) const {
    for (int i = 0; i < (int)m_animals.size(); ++i)
        if (m_animals[(size_t)i].body.entity == entity) return i;
    return -1;
}

bool Wildlife::applyHitEntity(int entity, const Vec3& from, float damage) {
    const int i = indexOfEntity(entity);
    return i >= 0 ? applyHit(i, from, damage) : false;
}

bool Wildlife::applyHit(int index, const Vec3& from, float damage) {
    if (index < 0 || index >= (int)m_animals.size()) return false;
    WildAnimal& a = m_animals[(size_t)index];
    if (!a.alive) return false;
    a.body.health -= damage;
    a.mind.fear = 1.0f;
    a.mind.startle = 1.0f;
    a.mind.threatPos = from;
    a.mind.hasThreat = true;
    a.mind.hold = 0.0f;
    if (a.body.health <= 0.0f) {
        a.alive = false;
        a.deadTime = 0.0f;
        a.body.st.lying = true;
        a.body.st.vel = Vec3();
        a.body.st.speed = 0.0f;
        return true;
    }
    return false;
}

bool Wildlife::knockDown(int index, const Vec3& dv, float height) {
    if (index < 0 || index >= (int)m_animals.size()) return false;
    WildAnimal& a = m_animals[(size_t)index];
    if (!a.alive) return false;
    // Energy over body mass: the same rule the people are knocked down by, and
    // it is why a bumper that rolls a person simply removes a rat.
    float ke = 0.5f * a.body.mass * lengthSq(dv);
    float take = ke / std::max(a.body.mass, 0.05f) * 1.4f;
    (void)height;
    return applyHit(index, a.body.pos() - dv, take);
}

// ---------------------------------------------------------------------------
int Wildlife::countOf(Species s) const {
    int n = 0;
    for (const WildAnimal& a : m_animals) if (a.alive && a.body.species == s) ++n;
    return n;
}
int Wildlife::flying() const {
    int n = 0;
    for (const WildAnimal& a : m_animals) if (a.alive && a.body.st.airborne) ++n;
    return n;
}
int Wildlife::fleeing() const {
    int n = 0;
    for (const WildAnimal& a : m_animals)
        if (a.alive && (a.mind.act == AnimalAct::Flee || a.mind.act == AnimalAct::Dodge ||
                        a.mind.act == AnimalAct::Takeoff)) ++n;
    return n;
}
int Wildlife::hunting() const {
    int n = 0;
    for (const WildAnimal& a : m_animals)
        if (a.alive && (a.mind.act == AnimalAct::Chase || a.mind.act == AnimalAct::Stalk)) ++n;
    return n;
}

int Wildlife::nearest(const Vec3& p, float& dist) const {
    int best = -1;
    float bd = 1.0e9f;
    for (size_t i = 0; i < m_animals.size(); ++i) {
        if (!m_animals[i].alive) continue;
        float d = lengthXZ(m_animals[i].body.pos() - p);
        if (d < bd) { bd = d; best = (int)i; }
    }
    dist = bd;
    return best;
}

} // namespace pm
