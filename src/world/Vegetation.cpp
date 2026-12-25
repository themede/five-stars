#include "Vegetation.h"
#include "Water.h"
#include "Sidewalks.h"
#include <cmath>
#include <algorithm>

namespace pm {

SwayParams plantSway(PlantKind k) {
    SwayParams p;
    switch (k) {
    case PlantKind::Grass:
        p.freq = 2.85f; p.damping = 0.18f; p.response = 0.048f;
        p.flutter = 0.62f; p.maxBend = 0.95f;
        break;
    case PlantKind::Reed:
        p.freq = 1.45f; p.damping = 0.14f; p.response = 0.058f;
        p.flutter = 0.78f; p.maxBend = 1.15f;
        break;
    case PlantKind::Hedge:
        p.freq = 0.85f; p.damping = 0.38f; p.response = 0.011f;
        p.flutter = 0.14f; p.maxBend = 0.32f;
        break;
    case PlantKind::Sapling:
        p.freq = 0.56f; p.damping = 0.32f; p.response = 0.009f;
        p.flutter = 0.26f; p.maxBend = 0.165f;
        break;
    default:
        break;
    }
    return p;
}

const char* plantName(PlantKind k) {
    switch (k) {
    case PlantKind::Grass:   return "grass";
    case PlantKind::Reed:    return "reed";
    case PlantKind::Hedge:   return "hedge";
    case PlantKind::Sapling: return "sapling";
    default:                 return "plant";
    }
}

void Vegetation::init(uint32_t seed) {
    m_rng = seed ? seed : 1u;
    clear();
}

void Vegetation::clear() {
    m_plants.clear();
    m_maxBend = 0.0f;
}

int Vegetation::plant(PlantKind k, const Vec3& at, float yaw, bool plantedBed, TreeSpecies species) {
    const int before = (int)m_plants.size();
    if (!tryAdd(k, at.x, at.z, yaw, plantedBed, species)) return -1;
    if (before >= 0 && before < (int)m_plants.size())
        m_plants[(size_t)before].base.y = at.y;
    return before;
}

void Vegetation::addKeepOut(const Vec3& center, const Vec3& half) {
    m_keep.push_back(KeepOut{ center, half });
}

float Vegetation::rnd01() {
    m_rng = m_rng * 1664525u + 1013904223u;
    return (float)((m_rng >> 8) & 0xFFFFFFu) / (float)0x1000000u;
}

bool Vegetation::insideKeep(float x, float z) const {
    for (const KeepOut& k : m_keep) {
        if (std::fabs(x - k.center.x) <= k.half.x + 0.20f &&
            std::fabs(z - k.center.z) <= k.half.z + 0.20f)
            return true;
    }
    return false;
}

bool Vegetation::hardGround(float x, float z) const {
    if (insideKeep(x, z)) return true;
    if (!m_walk || !m_walk->valid()) return false;
    const Vec3 p(x, 0.0f, z);
    if (m_walk->onRoadway(p)) return true;
    const Vec3 pav = m_walk->nearestPavement(p);
    return lengthXZ(pav - p) < settings.pavementKeep;
}

float Vegetation::groundY(float x, float z) const {
    return m_water ? m_water->bedHeight(x, z) : 0.0f;
}

float Vegetation::stillDepth(float x, float z) const {
    return m_water ? m_water->stillDepth(x, z) : 0.0f;
}

bool Vegetation::tryAdd(PlantKind k, float x, float z, float yaw, bool plantedBed, TreeSpecies species) {
    if ((int)m_plants.size() >= settings.maxPlants) return false;
    if (plantedBed ? (m_walk && m_walk->onRoadway(Vec3(x,0,z))) : hardGround(x, z)) return false;

    const float depth = stillDepth(x, z);
    if (k == PlantKind::Reed) {
        if (depth < settings.reedMinDepth || depth > settings.reedMaxDepth) return false;
    } else if (depth > 0.03f) {
        return false;
    }

    Plant p;
    p.kind = k;
    p.base = Vec3(x, groundY(x, z), z);
    p.yaw = yaw;
    SwayParams sway = plantSway(k);
    switch (k) {
    case PlantKind::Grass:
        p.height = rndRange(0.22f, 0.48f);
        p.radius = rndRange(0.10f, 0.20f);
        p.color = Vec3(rndRange(0.22f, 0.36f), rndRange(0.36f, 0.50f), rndRange(0.12f, 0.22f));
        break;
    case PlantKind::Reed:
        p.height = rndRange(0.70f, 1.25f);
        p.radius = rndRange(0.03f, 0.06f);
        p.color = Vec3(rndRange(0.30f, 0.42f), rndRange(0.36f, 0.46f), rndRange(0.16f, 0.26f));
        break;
    case PlantKind::Hedge:
        p.height = rndRange(0.85f, 1.25f);
        p.radius = rndRange(0.38f, 0.55f);
        p.color = Vec3(rndRange(0.28f, 0.40f), rndRange(0.48f, 0.62f), rndRange(0.18f, 0.28f));
        break;
    case PlantKind::Sapling: {
        p.height = rndRange(1.6f, 2.6f);
        p.radius = rndRange(0.35f, 0.55f);
        p.color = Vec3(rndRange(0.32f, 0.48f), rndRange(0.50f, 0.68f), rndRange(0.22f, 0.34f));
        // Keep the placement RNG untouched. Reordering beds should not change
        // the silhouette at an existing address.
        uint32_t key = uint32_t(int(std::round(x*100))) * 73856093u ^
                       uint32_t(int(std::round(z*100))) * 19349663u;
        key ^= key >> 16;
        key *= 0x7feb352du;
        key ^= key >> 15;
        p.species = species == TreeSpecies::Auto ? TreeSpecies(1 + key % treeSpeciesCount) : species;
        p.treeShape = int((key >> 8) % treeShapesPerSpecies);
        float flex = p.species == TreeSpecies::Birch ? 1.36f :
                     p.species == TreeSpecies::Willow ? 1.14f :
                     p.species == TreeSpecies::Maple ? .82f :
                     p.species == TreeSpecies::Plane ? .71f : 1.f;
        sway.freq *= (.91f + .18f * float(key >> 24) / 255.f) / std::sqrt(flex);
        sway.response *= flex;
        break;
    }
    default:
        break;
    }
    p.sway.init(sway, m_rng);
    m_plants.push_back(p);
    return true;
}

void Vegetation::addHedgeRow(float x, float z) {
    const float yaw = rndRange(-PI, PI);
    const Vec3 along(std::sin(yaw), 0.0f, std::cos(yaw));
    const int n = 3 + (int)(rnd01() * 2.5f);
    for (int i = 0; i < n; ++i) {
        const Vec3 p = Vec3(x, 0, z) + along * (0.80f * (float)i);
        // The shrub's long axis is local X. The row direction uses local Z.
        tryAdd(PlantKind::Hedge, p.x, p.z, yaw - HALF_PI);
    }
}

void Vegetation::populate(const Vec3& centre, float radius) {
    clear();
    const float r = std::max(radius, 8.0f);
    const float step = std::max(settings.grassStep, 0.80f);
    const float r2 = r * r;

    for (float x = centre.x - r; x <= centre.x + r; x += step) {
        for (float z = centre.z - r; z <= centre.z + r; z += step) {
            if ((int)m_plants.size() >= settings.maxPlants) return;
            const float jx = x + (rnd01() - 0.5f) * step * 0.72f;
            const float jz = z + (rnd01() - 0.5f) * step * 0.72f;
            const float dx = jx - centre.x, dz = jz - centre.z;
            if (dx * dx + dz * dz > r2) continue;
            if (hardGround(jx, jz)) continue;

            const float depth = stillDepth(jx, jz);
            if (depth > settings.reedMaxDepth) continue;

            if (depth >= settings.reedMinDepth) {
                if (rnd01() < settings.reedChance)
                    tryAdd(PlantKind::Reed, jx, jz, rndRange(-PI, PI));
                continue;
            }

            const float roll = rnd01();
            if (roll < settings.grassChance)
                tryAdd(PlantKind::Grass, jx, jz, rndRange(-PI, PI));
            else if (roll < settings.grassChance + settings.hedgeChance)
                addHedgeRow(jx, jz);
            else if (roll < settings.grassChance + settings.hedgeChance + settings.treeChance)
                tryAdd(PlantKind::Sapling, jx, jz, rndRange(-PI, PI));
        }
    }
}

void Vegetation::installObstacles(Wind& wind) const {
    // A hedge is a leaky wall. A sapling is a thinner one, higher up, so the
    // air still gets through at shin height the way it does under a real tree.
    // The wind field only stores AABBs, so a yawed hedge becomes the AABB of
    // its own oriented box - a diagonal row otherwise shelters the wrong yard.
    for (const Plant& p : m_plants) {
        if (p.kind == PlantKind::Hedge) {
            const float across = p.radius * 1.05f;
            const float along  = p.radius * 0.40f;
            const float c = std::fabs(std::cos(p.yaw));
            const float s = std::fabs(std::sin(p.yaw));
            const Vec3 half(across * c + along * s, p.height * 0.50f,
                            across * s + along * c);
            const Vec3 mid(p.base.x, p.base.y + half.y, p.base.z);
            wind.addObstacle(mid - half, mid + half, 0.42f);
        } else if (p.kind == PlantKind::Sapling) {
            const Vec3 half(p.radius * 0.70f, p.height * 0.28f, p.radius * 0.70f);
            const Vec3 mid(p.base.x, p.base.y + p.height * 0.72f, p.base.z);
            wind.addObstacle(mid - half, mid + half, 0.62f);
        }
    }
}

void Vegetation::update(float dt, const Wind& wind, const Vec3& viewPos) {
    m_maxBend = 0.0f;
    const float range2 = settings.updateRange * settings.updateRange;
    for (Plant& p : m_plants) {
        const float dx = p.base.x - viewPos.x;
        const float dz = p.base.z - viewPos.z;
        if (dx * dx + dz * dz > range2) continue;
        // Drive the oscillator at the crown, not the roots: that is the
        // height the log profile actually has wind at, and it is why a
        // sapling leans from the top while the grass at its feet is calmer.
        const Vec3 sample(p.base.x, p.base.y + p.height * 0.72f, p.base.z);
        const WindSample air = wind.sample(sample);
        p.sway.update(air, dt);
        if (p.kind == PlantKind::Sapling) {
            // Overlapping building wakes can cancel the mean at a single spot.
            // The exposed tips still catch passing eddies. Use that flow only
            // for foliage, keeping the trunk driven by the sheltered pressure.
            const Vec3 top = p.base + Vec3(0,p.height,0);
            const float eddies = .46f * length(wind.velocityFast(top));
            const float energy = saturate(std::max(air.speed,eddies) * (.32f + .09f * air.gust));
            p.flutter = damp(p.flutter, energy, 7.f, std::max(0.f, dt));
        }
        m_maxBend = std::max(m_maxBend, p.sway.bend());
    }
}

int Vegetation::countOf(PlantKind k) const {
    int n = 0;
    for (const Plant& p : m_plants) if (p.kind == k) ++n;
    return n;
}

} // namespace pm
