#include "Breakable.h"
#include <cmath>

namespace pm {

// Tuned against one benchmark, not looked up: 1.5 t at 30 km/h is ~52 kJ, and
// that has to flatten a fence, fold a rail and lose to a concrete block.
static const BreakMaterialInfo kMaterials[] = {
    // name        J/m^3      bullet  chunk  density  rest  tint
    { "wood",      150000.0f, 2.6f,  0.30f,  620.0f, 0.22f, Vec3(0.46f, 0.34f, 0.21f) },
    { "plank",      90000.0f, 3.2f,  0.36f,  520.0f, 0.26f, Vec3(0.56f, 0.44f, 0.29f) },
    { "glass",      26000.0f, 6.0f,  0.14f, 2500.0f, 0.10f, Vec3(0.62f, 0.72f, 0.74f) },
    { "plastic",   120000.0f, 2.2f,  0.22f, 1100.0f, 0.34f, Vec3(0.72f, 0.70f, 0.66f) },
    { "metal",     900000.0f, 0.9f,  0.45f, 7800.0f, 0.18f, Vec3(0.55f, 0.57f, 0.60f) },
    { "brick",     900000.0f, 1.2f,  0.24f, 1900.0f, 0.12f, Vec3(0.55f, 0.34f, 0.28f) },
    { "concrete", 2600000.0f, 0.8f,  0.30f, 2400.0f, 0.10f, Vec3(0.62f, 0.61f, 0.58f) },
};

const BreakMaterialInfo& breakMaterial(BreakMaterial m) {
    const int i = (int)m;
    const int n = (int)(sizeof(kMaterials) / sizeof(kMaterials[0]));
    return kMaterials[(i >= 0 && i < n) ? i : 0];
}

void BreakableWorld::init(DebrisSystem* debris, uint32_t seed) {
    m_debris = debris;
    m_rng = seed ? seed : 1u;
    m_items.clear();
}

float BreakableWorld::rnd01() {
    m_rng = m_rng * 1664525u + 1013904223u;
    return (float)((m_rng >> 8) & 0xFFFFFF) / 16777216.0f;
}

int BreakableWorld::add(const BreakableSpec& s) {
    Breakable b;
    b.spec = s;
    const BreakMaterialInfo& mi = breakMaterial(s.material);
    const float volume = std::max(8.0f * s.half.x * s.half.y * s.half.z, 1.0e-4f);
    b.maxHealth = s.health > 0.0f ? s.health : mi.energyPerM3 * volume;
    b.health = b.maxHealth;
    m_items.push_back(b);
    return (int)m_items.size() - 1;
}

void BreakableWorld::reset() {
    for (size_t i = 0; i < m_items.size(); ++i) {
        m_items[i].health = m_items[i].maxHealth;
        m_items[i].broken = false;
        m_items[i].lean = 0.0f;
        m_items[i].leanAxis = Vec3(1, 0, 0);
        m_items[i].wave = 0;
    }
    m_wave = 1;
    m_lastDebrisStrikes = 0;
    m_lastDebrisBreaks = 0;
}

int BreakableWorld::blockOwner(int block) const {
    if (block < 0) return -1;
    for (size_t i = 0; i < m_items.size(); ++i)
        if (!m_items[i].broken && m_items[i].spec.block == block) return (int)i;
    return -1;
}

// ------------------------------------------------------------ structure ----
// How far apart two boxes are. Zero if they overlap; the gap along the
// separating axis otherwise. A fence's planks sit a few centimetres apart on
// purpose, so "touching" has to mean "close enough to share a post".
static float aabbSeparation(const Vec3& c0, const Vec3& h0, const Vec3& c1, const Vec3& h1) {
    const Vec3 d(std::fabs(c0.x - c1.x) - (h0.x + h1.x),
                 std::fabs(c0.y - c1.y) - (h0.y + h1.y),
                 std::fabs(c0.z - c1.z) - (h0.z + h1.z));
    const Vec3 o(std::max(d.x, 0.0f), std::max(d.y, 0.0f), std::max(d.z, 0.0f));
    return length(o);
}

static float aabbPointDist(const Vec3& c, const Vec3& h, const Vec3& p) {
    const Vec3 d(std::fabs(p.x - c.x) - h.x,
                 std::fabs(p.y - c.y) - h.y,
                 std::fabs(p.z - c.z) - h.z);
    const Vec3 o(std::max(d.x, 0.0f), std::max(d.y, 0.0f), std::max(d.z, 0.0f));
    return length(o);
}

// A post stands up and is skinny. A beam is long and shallow. Those two
// shapes are how a fence is actually built, and the collapse rules are
// different for each: lose the posts and the rail has nothing to sit on.
static bool isPost(const BreakableSpec& s) {
    const float w = 2.0f * std::max(s.half.x, s.half.z);
    const float h = 2.0f * s.half.y;
    return h > 1.45f * w && std::max(s.half.x, s.half.z) < 0.30f;
}

static bool isBeam(const BreakableSpec& s) {
    const float span = 2.0f * std::max(s.half.x, s.half.z);
    return span > 1.20f * (2.0f * s.half.y) || span > 1.4f;
}

static float materialCouple(BreakMaterial a, BreakMaterial b) {
    if ((int)a > (int)b) { const BreakMaterial t = a; a = b; b = t; }
    if (a == BreakMaterial::Plank && b == BreakMaterial::Wood)   return 0.62f;
    if (a == BreakMaterial::Plank && b == BreakMaterial::Plank)  return 0.52f;
    if (a == BreakMaterial::Wood  && b == BreakMaterial::Wood)   return 0.40f;
    if (a == BreakMaterial::Metal && b == BreakMaterial::Metal)  return 0.55f;
    if (a == BreakMaterial::Metal && b == BreakMaterial::Brick)  return 0.38f;
    if (a == BreakMaterial::Glass)                               return 0.70f;
    if (a == BreakMaterial::Brick && b == BreakMaterial::Brick)  return 0.22f;
    if (a == BreakMaterial::Concrete || b == BreakMaterial::Concrete) return 0.06f;
    return (a == b) ? 0.32f : 0.12f;
}

// How much of a flying chunk's kinetic energy a material actually feels.
// A 12 kg timber at 6 m/s is only ~200 J - a shove, not a car - but it is a
// shove against a few centimetres of plank, not against the whole bay's
// toughness. The scale is that concentration, the same idea as bulletScale,
// tuned so a fence knocks over the next fence and loses to concrete.
static float debrisScale(BreakMaterial m) {
    switch (m) {
        case BreakMaterial::Glass:    return 72.0f;
        case BreakMaterial::Plank:    return 26.0f;
        case BreakMaterial::Wood:     return 16.0f;
        case BreakMaterial::Plastic:  return 20.0f;
        case BreakMaterial::Metal:    return 3.6f;
        case BreakMaterial::Brick:    return 2.4f;
        case BreakMaterial::Concrete: return 0.55f;
        default:                      return 8.0f;
    }
}

// Radians past which gravity finishes the job. Timber snaps sooner than a
// steel rail, which will fold a long way before it lets go.
static float collapseLean(BreakMaterial m) {
    switch (m) {
        case BreakMaterial::Glass:    return 0.16f;
        case BreakMaterial::Plank:    return 0.42f;
        case BreakMaterial::Wood:     return 0.48f;
        case BreakMaterial::Plastic:  return 0.40f;
        case BreakMaterial::Metal:    return 0.64f;
        case BreakMaterial::Brick:    return 0.28f;
        case BreakMaterial::Concrete: return 0.36f;
        default:                      return 0.45f;
    }
}

void BreakableWorld::beginWave() {
    ++m_wave;
    if (m_wave == 0) m_wave = 1;
}

int BreakableWorld::postsNear(int i, bool standingOnly) const {
    if (i < 0 || i >= (int)m_items.size()) return 0;
    const BreakableSpec& s = m_items[(size_t)i].spec;
    int n = 0;
    for (int j = 0; j < (int)m_items.size(); ++j) {
        if (j == i) continue;
        const Breakable& o = m_items[(size_t)j];
        if (standingOnly && o.broken) continue;
        if (!isPost(o.spec)) continue;
        if (aabbSeparation(s.center, s.half, o.spec.center, o.spec.half) > 0.42f) continue;
        ++n;
    }
    return n;
}

// ------------------------------------------------------------ damage -------
void BreakableWorld::damageItem(int i, float energy, const Vec3& point, const Vec3& dir,
                                bool bullet) {
    damageItem(i, energy, point, dir, bullet, 0);
}

void BreakableWorld::damageItem(int i, float energy, const Vec3& point, const Vec3& dir,
                                bool bullet, int hop) {
    if (i < 0 || i >= (int)m_items.size()) return;
    Breakable& b = m_items[(size_t)i];
    if (b.broken || energy <= 0.0f) return;
    // One contribution per collapse event: two neighbours falling in the same
    // instant must not each dump a full share into the piece between them.
    if (hop > 0 && b.wave == m_wave) return;
    b.wave = m_wave;

    const BreakMaterialInfo& mi = breakMaterial(b.spec.material);
    const float remaining = std::max(b.health, 0.0f);
    float applied = bullet ? energy * mi.bulletScale : energy;

    // A structure hanging by a thread does not get a second life as a wall.
    // Once it is down to a sliver of its strength, a shove that would have
    // bounced off a healthy one finishes it.
    if (!bullet && remaining > 0.0f && remaining < b.maxHealth * 0.18f &&
        applied > remaining * 0.35f) {
        applied = remaining;
    }

    const float eaten = std::min(applied, remaining);
    m_lastAbsorbed = eaten;
    b.health -= applied;

    // It is shoved out of true by the moment of the hit, not by a health bar.
    // Taller pieces tip further for the same energy, which is why a post leans
    // and a kerb does not.
    const Vec3 flat = normalizeSafe(Vec3(dir.x, 0.0f, dir.z), Vec3(0, 0, 1));
    if (lengthSq(flat) > 1.0e-6f)
        b.leanAxis = normalizeSafe(cross(Vec3(0, 1, 0), flat), b.leanAxis);
    const float height = std::max(b.spec.half.y * 2.0f, 0.2f);
    const float tip = (eaten / std::max(b.maxHealth, 1.0f)) * (0.16f + 0.07f * height);
    b.lean = std::min(b.lean + tip, 0.90f);

    const bool fell = b.health <= 0.0f;
    const float leftover = std::max(applied - eaten, 0.0f);
    if (fell) shatterInner(i, point, dir, leftover);

    // Neighbours take what this one could not hold - leftover kinetic, plus
    // the structural load of a support that just vanished.
    if (hop < 2) {
        const float carry = fell ? std::max(leftover, eaten * 0.32f)
                                 : eaten * 0.18f;
        spreadFrom(i, carry, point, dir, hop + 1, fell);
    }
}

void BreakableWorld::spreadFrom(int src, float energy, const Vec3& point, const Vec3& dir,
                                int hop, bool srcFell) {
    (void)point;
    if (energy < 90.0f) return;
    if (src < 0 || src >= (int)m_items.size()) return;
    const Breakable& s = m_items[(size_t)src];
    const Vec3 push = normalizeSafe(Vec3(dir.x, 0.0f, dir.z), Vec3(0, 0, 1));

    for (int j = 0; j < (int)m_items.size(); ++j) {
        if (j == src) continue;
        const Breakable& n = m_items[(size_t)j];
        if (n.broken || n.wave == m_wave) continue;

        const float gap = aabbSeparation(s.spec.center, s.spec.half,
                                         n.spec.center, n.spec.half);
        if (gap > 0.42f) continue;

        const float couple = materialCouple(s.spec.material, n.spec.material);
        if (couple < 0.08f) continue;

        Vec3 toN(n.spec.center.x - s.spec.center.x, 0.0f,
                 n.spec.center.z - s.spec.center.z);
        const float along = 0.40f + 0.60f * saturate(
            dot(normalizeSafe(toN, push), push));
        const float near = 1.0f - saturate(gap / 0.42f);
        const float share = couple * along * (0.50f + 0.50f * near);

        // A post that goes is a support that has gone. A rail that goes yanks
        // the next bay. Both are on top of the kinetic share, and both decay
        // with hop so one car does not flatten a whole street.
        float structural = 0.0f;
        if (srcFell) {
            const float hopFade = (hop <= 1) ? 1.0f : 0.35f;
            if (isPost(s.spec) && isBeam(n.spec))
                structural = n.maxHealth * 0.34f * hopFade;
            else if (isBeam(s.spec) && isPost(n.spec))
                structural = n.maxHealth * 0.14f * hopFade;
            else if (isBeam(s.spec) && isBeam(n.spec))
                structural = n.maxHealth * ((hop <= 1) ? 0.40f : 0.12f);
        }

        const float passed = energy * share + structural;
        if (passed < 80.0f) continue;
        const Vec3 hitDir = normalizeSafe(n.spec.center - s.spec.center, dir);
        damageItem(j, passed, n.spec.center, hitDir, false, hop);
    }

    // A beam whose last post just fell has nothing left to sit on. Energy
    // spread may have missed it (too far, already paid this wave); gravity
    // does not care.
    if (srcFell && isPost(s.spec)) {
        for (int j = 0; j < (int)m_items.size(); ++j) {
            if (j == src) continue;
            Breakable& n = m_items[(size_t)j];
            if (n.broken || n.wave == m_wave) continue;
            if (!isBeam(n.spec)) continue;
            if (aabbSeparation(s.spec.center, s.spec.half,
                               n.spec.center, n.spec.half) > 0.42f) continue;
            if (postsNear(j, true) == 0 && postsNear(j, false) >= 1)
                damageItem(j, n.health * 0.90f + 80.0f, n.spec.center, dir, false, hop);
        }
    }
}

bool BreakableWorld::hitPoint(const Vec3& worldPoint, const Vec3& dir, float energy,
                              float radius) {
    int best = -1;
    float bestD = 1.0e9f;
    for (size_t i = 0; i < m_items.size(); ++i) {
        const Breakable& b = m_items[i];
        if (b.broken) continue;
        const Vec3 d(std::fabs(worldPoint.x - b.spec.center.x) - b.spec.half.x - radius,
                     std::fabs(worldPoint.y - b.spec.center.y) - b.spec.half.y - radius,
                     std::fabs(worldPoint.z - b.spec.center.z) - b.spec.half.z - radius);
        const float outside = std::max(d.x, std::max(d.y, d.z));
        if (outside > 0.0f) continue;
        if (outside < bestD) { bestD = outside; best = (int)i; }
    }
    if (best < 0) return false;
    beginWave();
    damageItem(best, energy, worldPoint, dir, true);
    return m_items[(size_t)best].broken;
}

int BreakableWorld::blast(const Vec3& center, float radius, float energy) {
    if (radius <= 0.0f) return 0;
    beginWave();
    int destroyed = 0;
    // Walk backwards: shatter() can append nothing, but the guard costs nothing
    // either and this loop is the one place indices could move in future.
    for (int i = (int)m_items.size() - 1; i >= 0; --i) {
        Breakable& b = m_items[(size_t)i];
        if (b.broken) continue;
        // Distance to the box, not to a bounding sphere: a long wall has most
        // of its mass a long way from its centre, and a blast against one end
        // must not treat the far end as equally close.
        const float dist = aabbPointDist(b.spec.center, b.spec.half, center);
        if (dist > radius) continue;
        const float f = 1.0f - saturate(dist / radius);
        const Vec3 away = normalizeSafe(b.spec.center - center, Vec3(0, 1, 0));
        damageItem(i, energy * f * f, b.spec.center, away, false);
        if (b.broken) ++destroyed;
    }
    return destroyed;
}

float BreakableWorld::barrierHit(int block, const Vec3& point, const Vec3& normal,
                                 const Vec3& dir, float energy, float mass) {
    (void)normal;
    (void)mass;
    const int i = blockOwner(block);
    if (i < 0) return -1.0f;
    // What is left of its health is what it costs to finish, and that is what
    // the car pays. A fence with a hundred joules left in it is free; a crash
    // barrier takes most of a corner's worth of speed with it.
    const float toBreak = std::max(m_items[(size_t)i].health, 0.0f);
    beginWave();
    damageItem(i, energy, point, dir, false);
    return m_items[(size_t)i].broken ? std::min(toBreak, energy) : -1.0f;
}

// ----------------------------------------------------------- fracture ------
void BreakableWorld::shatter(int i, const Vec3& point, const Vec3& dir, float energy) {
    if (i < 0 || i >= (int)m_items.size()) return;
    const float leftover = std::max(energy - std::max(m_items[(size_t)i].health, 0.0f), 0.0f);
    beginWave();
    shatterInner(i, point, dir, leftover);
    if (i >= 0 && i < (int)m_items.size() && m_items[(size_t)i].broken)
        spreadFrom(i, std::max(leftover, m_items[(size_t)i].maxHealth * 0.20f),
                   point, dir, 1, true);
}

void BreakableWorld::shatterInner(int i, const Vec3& point, const Vec3& dir, float leftover) {
    if (i < 0 || i >= (int)m_items.size()) return;
    Breakable& b = m_items[(size_t)i];
    if (b.broken) return;
    b.broken = true;
    b.health = 0.0f;
    b.wave = m_wave;

    // The solid has to go NOW, before the caller resolves anything against it.
    if (m_sink) m_sink(m_sinkUser, i);

    if (m_debris) {
        const BreakMaterialInfo& mi = breakMaterial(b.spec.material);
        const Vec3 half = b.spec.half;

        // How many pieces: the material's natural chunk size, capped so that a
        // long wall does not fill the debris pool on its own.
        int n[3];
        for (int a = 0; a < 3; ++a) {
            const float extent = 2.0f * (a == 0 ? half.x : (a == 1 ? half.y : half.z));
            n[a] = std::min(std::max((int)std::floor(extent / mi.chunkSize + 0.5f), 1), 4);
        }
        while (n[0] * n[1] * n[2] > 24) {
            int biggest = (n[0] >= n[1] && n[0] >= n[2]) ? 0 : (n[1] >= n[2] ? 1 : 2);
            n[biggest] = std::max(n[biggest] - 1, 1);
            if (n[0] * n[1] * n[2] <= 24) break;
            if (n[0] == 1 && n[1] == 1 && n[2] == 1) break;
        }

        const Vec3 ch(half.x / (float)n[0], half.y / (float)n[1], half.z / (float)n[2]);
        const float chunkMass = std::max(mi.density * 8.0f * ch.x * ch.y * ch.z, 0.05f);

        // Leftover after paying for what was left of the barrier is what throws
        // the pieces. A finishing tap on a fence that was already gone should
        // not fling timber like a 50 kJ smash; a leaning post that tips over
        // under its own weight still drops, it does not explode.
        const float totalMass = chunkMass * (float)(n[0] * n[1] * n[2]);
        const float fromHit = leftover > 0.0f
                            ? std::sqrt(2.0f * leftover / std::max(totalMass, 0.1f))
                            : 0.0f;
        const float fromLean = b.lean * (2.2f + 0.8f * std::max(half.y, 0.2f));
        const float burst = std::min(std::max(fromHit, fromLean), 11.0f);
        const Vec3 push = normalizeSafe(dir, Vec3(0, 1, 0));

        for (int ix = 0; ix < n[0]; ++ix)
        for (int iy = 0; iy < n[1]; ++iy)
        for (int iz = 0; iz < n[2]; ++iz) {
            DebrisPiece p;
            p.half = ch;
            p.pos = b.spec.center +
                    Vec3(((float)ix * 2.0f + 1.0f) / (float)n[0] - 1.0f,
                         ((float)iy * 2.0f + 1.0f) / (float)n[1] - 1.0f,
                         ((float)iz * 2.0f + 1.0f) / (float)n[2] - 1.0f) * half;
            p.rot = Quat::identity();
            p.mass = chunkMass;
            p.restitution = mi.restitution;
            p.friction = 0.68f;
            p.kind = DebrisKind::Chunk;
            p.source = i;
            p.tint = b.spec.tint * mi.tint;
            p.life = 26.0f;

            // Pieces near where it was struck leave faster than the far end,
            // which is what makes a fence fold away from the car rather than
            // exploding evenly like a firework.
            const float nearness = 1.0f - saturate(length(p.pos - point) /
                                               std::max(length(half) * 2.0f, 0.3f));
            const Vec3 out = normalizeSafe(p.pos - b.spec.center, push);
            p.vel = push * (burst * (0.35f + 0.85f * nearness)) +
                    out * (burst * 0.50f) +
                    Vec3(0.0f, burst * 0.22f * rnd01(), 0.0f);
            p.angVel = Vec3(rnd01() * 2.0f - 1.0f, rnd01() * 2.0f - 1.0f,
                            rnd01() * 2.0f - 1.0f) * (burst * 1.4f + 1.0f);
            m_debris->spawn(p);
        }
    }
}

void BreakableWorld::applyDebrisStrikes() {
    m_lastDebrisStrikes = 0;
    m_lastDebrisBreaks = 0;
    if (!m_debris) return;

    for (int pi = 0; pi < m_debris->count(); ++pi) {
        DebrisPiece& p = m_debris->piece(pi);
        if (!p.active || p.resting) continue;
        // Glass is a cloud, not a battering ram: it skitters off and fades.
        if (p.kind == DebrisKind::Shard) continue;
        // Just spawned inside its own bay - give it a moment to leave before
        // it is allowed to pay the neighbour it was born against.
        if (p.age < 0.07f) continue;
        if (p.mass < 0.35f) continue;

        const float speed = length(p.vel);
        if (speed < 1.75f) continue;
        const float ke = 0.5f * p.mass * speed * speed;
        if (ke < 55.0f) continue;

        const float reach = length(p.half) + 0.10f;
        int best = -1;
        float bestDist = reach;
        Vec3 bestDir;

        for (int i = 0; i < (int)m_items.size(); ++i) {
            const Breakable& b = m_items[(size_t)i];
            if (b.broken) continue;
            if (p.source == i) continue;
            const float dist = aabbPointDist(b.spec.center, b.spec.half, p.pos);
            if (dist > bestDist) continue;
            const Vec3 away = b.spec.center - p.pos;
            const float closing = dot(p.vel, normalizeSafe(away, p.vel));
            if (closing < 0.40f) continue;
            best = i;
            bestDist = dist;
            bestDir = normalizeSafe(p.vel, away);
        }
        if (best < 0) continue;

        const BreakMaterial mat = m_items[(size_t)best].spec.material;
        const float strike = ke * debrisScale(mat);
        if (strike < 80.0f) continue;

        const bool wasBroken = m_items[(size_t)best].broken;
        beginWave();
        damageItem(best, strike, p.pos, bestDir, false);
        ++m_lastDebrisStrikes;
        if (!wasBroken && m_items[(size_t)best].broken) ++m_lastDebrisBreaks;

        // The piece paid. A wall that held takes most of its speed; one that
        // gave way lets the rest of the cloud keep going, slower.
        const float keep = m_items[(size_t)best].broken ? 0.42f : 0.26f;
        p.vel *= keep;
        const Vec3 n = normalizeSafe(p.pos - m_items[(size_t)best].spec.center,
                                     Vec3(0, 1, 0));
        p.vel += n * 0.75f;
        p.resting = false;
    }
}

void BreakableWorld::update(float dt) {
    if (dt <= 0.0f) return;
    applyDebrisStrikes();
    for (int i = 0; i < (int)m_items.size(); ++i) {
        Breakable& b = m_items[(size_t)i];
        if (b.broken) continue;
        const BreakMaterialInfo& mi = breakMaterial(b.spec.material);
        const float dmg = b.damage();

        // Compromised pieces keep tipping under their own weight. Masonry
        // creeps slowly; timber goes once it has started.
        if (dmg > 0.55f) {
            const float masonry = (mi.density > 1800.0f &&
                                   b.spec.material != BreakMaterial::Metal) ? 0.28f : 1.0f;
            b.lean = std::min(b.lean + dmg * dmg * 0.14f * masonry * dt, 0.92f);
        } else if (b.lean > 0.0f &&
                   (mi.density < 2000.0f || b.spec.material == BreakMaterial::Metal)) {
            // Healthy timber and steel spring back a little once whatever
            // pushed them has gone; brick stays where it was shoved.
            b.lean = damp(b.lean, dmg * 0.16f, 1.4f, dt);
        }

        if (b.lean >= collapseLean(b.spec.material) && dmg > 0.40f) {
            const Vec3 fallDir = normalizeSafe(cross(b.leanAxis, Vec3(0, 1, 0)),
                                               Vec3(0, 0, 1));
            beginWave();
            shatterInner(i, b.spec.center, fallDir, b.maxHealth * 0.12f * b.lean);
            spreadFrom(i, b.maxHealth * 0.22f, b.spec.center, fallDir, 1, true);
        }
    }
}

} // namespace pm
