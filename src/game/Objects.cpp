#include "Objects.h"
#include "../weapon/Ballistics.h"
#include <cmath>

namespace pm {

float BarrierFork::barrierHit(int block, const Vec3& point, const Vec3& normal,
                              const Vec3& dir, float energy, float mass) {
    if (first) {
        const float e = first->barrierHit(block, point, normal, dir, energy, mass);
        if (e >= 0.0f) return e;
    }
    return second ? second->barrierHit(block, point, normal, dir, energy, mass)
                  : -1.0f;
}

static float derivedMass(const Vec3& half) {
    const float vol = std::max(8.0f * half.x * half.y * half.z, 0.01f);
    // Hollow-ish wood: a crate is boards around air, a bench is slats.
    // Clamped so a cone is a kick and a big crate is a two-man shove.
    return clampf(vol * 62.0f, 4.0f, 260.0f);
}

static Vec3 aabbOf(const Quat& rot, const Vec3& half) {
    const Vec3 x = rotate(rot, Vec3(half.x, 0, 0));
    const Vec3 y = rotate(rot, Vec3(0, half.y, 0));
    const Vec3 z = rotate(rot, Vec3(0, 0, half.z));
    return Vec3(std::fabs(x.x) + std::fabs(y.x) + std::fabs(z.x),
                std::fabs(x.y) + std::fabs(y.y) + std::fabs(z.y),
                std::fabs(x.z) + std::fabs(y.z) + std::fabs(z.z));
}

static const Vec3 kNowhere(0.0f, -1000.0f, 0.0f);

void LooseWorld::init(DebrisSystem* debris, LooseLinks links) {
    m_debris = debris;
    m_links = links;
    m_items.clear();
    m_lastAbsorbed = 0.0f;
    m_wreckBase = -1;
    m_wreckSlots = 0;
    m_wreckPiece.clear();
}

int LooseWorld::add(int prop, const Vec3& center, const Vec3& half, const Vec3& tint,
                    float mass) {
    if (!m_debris || prop < 0) return -1;
    Item it;
    it.prop = prop;
    it.home = center;
    it.half = half;
    it.tint = tint;
    it.mass = mass > 0.01f ? mass : derivedMass(half);

    DebrisPiece p;
    p.pos = center;
    p.rot = Quat::identity();
    p.half = half;
    p.mass = it.mass;
    p.restitution = 0.18f;
    p.friction = 0.64f;
    p.kind = DebrisKind::Chunk;
    p.tint = tint;
    p.life = 0.0f;
    p.pinned = true;
    p.source = prop;
    p.resting = true;
    it.piece = m_debris->spawn(p);
    if (it.piece < 0) return -1;
    m_debris->piece(it.piece).resting = true;
    m_debris->piece(it.piece).vel = Vec3();
    m_debris->piece(it.piece).angVel = Vec3();

    m_items.push_back(it);
    plant((int)m_items.size() - 1);
    return (int)m_items.size() - 1;
}

void LooseWorld::reset() {
    if (!m_debris) return;
    for (size_t i = 0; i < m_items.size(); ++i) {
        Item& it = m_items[i];
        DebrisPiece fresh;
        fresh.pos = it.home;
        fresh.rot = Quat::identity();
        fresh.half = it.half;
        fresh.mass = it.mass;
        fresh.restitution = 0.18f;
        fresh.friction = 0.64f;
        fresh.kind = DebrisKind::Chunk;
        fresh.tint = it.tint;
        fresh.life = 0.0f;
        fresh.pinned = true;
        fresh.source = it.prop;
        fresh.resting = true;
        it.piece = m_debris->spawn(fresh);
        if (it.piece >= 0) {
            m_debris->piece(it.piece).resting = true;
            m_debris->piece(it.piece).vel = Vec3();
            m_debris->piece(it.piece).angVel = Vec3();
        }
        plant((int)i);
    }
    for (int s = 0; s < m_wreckSlots; ++s) {
        if (s < (int)m_wreckPiece.size()) m_wreckPiece[(size_t)s] = -1;
        bury(m_wreckBase + s);
        clearWorld(m_wreckBase + s);
    }
}

int LooseWorld::awake() const {
    if (!m_debris) return 0;
    int n = 0;
    for (size_t i = 0; i < m_items.size(); ++i) {
        if (m_items[i].piece < 0) continue;
        const DebrisPiece& p = m_debris->piece(m_items[i].piece);
        if (p.active && !p.resting) ++n;
    }
    return n;
}

int LooseWorld::indexOfProp(int prop) const {
    for (size_t i = 0; i < m_items.size(); ++i)
        if (m_items[i].prop == prop) return (int)i;
    return -1;
}

bool LooseWorld::ownsProp(int prop) const { return indexOfProp(prop) >= 0; }

int LooseWorld::propOf(int i) const {
    if (i < 0 || i >= (int)m_items.size()) return -1;
    return m_items[(size_t)i].prop;
}

const DebrisPiece* LooseWorld::pieceOf(int i) const {
    if (!m_debris || i < 0 || i >= (int)m_items.size()) return nullptr;
    const int p = m_items[(size_t)i].piece;
    return p >= 0 ? &m_debris->piece(p) : nullptr;
}

DebrisPiece* LooseWorld::pieceOf(int i) {
    if (!m_debris || i < 0 || i >= (int)m_items.size()) return nullptr;
    const int p = m_items[(size_t)i].piece;
    return p >= 0 ? &m_debris->piece(p) : nullptr;
}

bool LooseWorld::solidEnough(const DebrisPiece& p) const {
    if (!p.active) return false;
    if (p.resting) return true;
    const Vec3 up = rotate(p.rot, Vec3(0, 1, 0));
    const float tumble = length(p.angVel);
    const float speed = length(p.vel);
    // Upright and sliding is still a wall you push. End over end is a
    // projectile, and keeping its AABB would trap a body inside a spin.
    return tumble < 2.4f && speed < 5.5f && up.y > 0.62f;
}

void LooseWorld::bury(int prop) {
    if (!m_links.obstacles || prop < 0 || prop >= (int)m_links.obstacles->size())
        return;
    (*m_links.obstacles)[(size_t)prop] = Obstacle{ kNowhere, Vec3() };
    if (m_links.carBlocks && prop < (int)m_links.carBlocks->size())
        (*m_links.carBlocks)[(size_t)prop] = SolidBox{ kNowhere, Vec3() };
}

void LooseWorld::writeWorld(int slot, const DebrisPiece& p) {
    if (!m_links.world || slot < 0 || slot >= (int)m_links.world->boxes.size())
        return;
    const Vec3 h = aabbOf(p.rot, p.half);
    m_links.world->boxes[(size_t)slot].mn = p.pos - h;
    m_links.world->boxes[(size_t)slot].mx = p.pos + h;
}

void LooseWorld::clearWorld(int slot) {
    if (!m_links.world || slot < 0 || slot >= (int)m_links.world->boxes.size())
        return;
    m_links.world->boxes[(size_t)slot].mn = kNowhere;
    m_links.world->boxes[(size_t)slot].mx = kNowhere;
}

void LooseWorld::plant(int i) {
    if (i < 0 || i >= (int)m_items.size() || !m_debris) return;
    const Item& it = m_items[(size_t)i];
    if (it.piece < 0 || it.prop < 0) return;
    const DebrisPiece& p = m_debris->piece(it.piece);
    if (!p.active) { bury(it.prop); clearWorld(it.prop); return; }
    const Vec3 h = aabbOf(p.rot, p.half);
    if (m_links.obstacles && it.prop < (int)m_links.obstacles->size())
        (*m_links.obstacles)[(size_t)it.prop] = Obstacle{ p.pos, h };
    if (m_links.carBlocks && it.prop < (int)m_links.carBlocks->size())
        (*m_links.carBlocks)[(size_t)it.prop] = SolidBox{ p.pos, h };
    writeWorld(it.prop, p);
}

void LooseWorld::setWreckage(int base, int slots) {
    m_wreckBase = base;
    m_wreckSlots = std::max(slots, 0);
    m_wreckPiece.assign((size_t)m_wreckSlots, -1);
}

void LooseWorld::plantSlot(int slot, const DebrisPiece& p) {
    if (m_wreckBase < 0 || slot < 0 || slot >= m_wreckSlots) return;
    const int prop = m_wreckBase + slot;
    const Vec3 h = aabbOf(p.rot, p.half);
    // A door lying on the pavement is still a shin. The crowd only treats
    // a box as solid when its top is above 0.35 m; the real half of a
    // panel is a couple of centimetres, so we grow just that list.
    Vec3 crowdH = h;
    crowdH.y = std::max(crowdH.y, 0.42f);
    if (m_links.obstacles && prop < (int)m_links.obstacles->size())
        (*m_links.obstacles)[(size_t)prop] = Obstacle{ p.pos, crowdH };
    if (m_links.carBlocks && prop < (int)m_links.carBlocks->size())
        (*m_links.carBlocks)[(size_t)prop] = SolidBox{ p.pos, h };
    writeWorld(prop, p);
}

void LooseWorld::syncWreckage() {
    if (!m_debris || m_wreckBase < 0) return;
    for (int s = 0; s < m_wreckSlots; ++s) {
        m_wreckPiece[(size_t)s] = -1;
        bury(m_wreckBase + s);
        clearWorld(m_wreckBase + s);
    }
    int slot = 0;
    auto take = [&](bool walls) {
        for (int i = 0; i < m_debris->count() && slot < m_wreckSlots; ++i) {
            const DebrisPiece& p = m_debris->piece(i);
            if (!p.active || p.pinned) continue;
            if (p.kind == DebrisKind::Shard) continue;
            if (p.mass < 0.35f) continue;
            if (p.life > 0.0f && p.age > p.life - 1.2f) continue;
            const bool wall = solidEnough(p);
            if (walls != wall) continue;
            bool taken = false;
            for (int s = 0; s < slot; ++s)
                if (m_wreckPiece[(size_t)s] == i) { taken = true; break; }
            if (taken) continue;
            m_wreckPiece[(size_t)slot] = i;
            if (wall) plantSlot(slot, p);
            else writeWorld(m_wreckBase + slot, p);
            ++slot;
        }
    };
    take(true);    // a door on the pavement is a wall first
    take(false);   // leftover slots still catch a tumbling bay for a round
}

void LooseWorld::sync() {
    if (!m_debris) return;
    for (size_t i = 0; i < m_items.size(); ++i) {
        const Item& it = m_items[i];
        if (it.piece < 0) { bury(it.prop); clearWorld(it.prop); continue; }
        const DebrisPiece& p = m_debris->piece(it.piece);
        if (!p.active) { bury(it.prop); clearWorld(it.prop); continue; }
        writeWorld(it.prop, p);
        if (solidEnough(p)) plant((int)i);
        else bury(it.prop);
    }
    syncWreckage();
}

void LooseWorld::buryCarSolids() {
    if (!m_links.carBlocks) return;
    for (size_t i = 0; i < m_items.size(); ++i) {
        const int prop = m_items[i].prop;
        if (prop < 0 || prop >= (int)m_links.carBlocks->size()) continue;
        (*m_links.carBlocks)[(size_t)prop] = SolidBox{ kNowhere, Vec3() };
    }
    if (m_wreckBase < 0) return;
    for (int s = 0; s < m_wreckSlots; ++s) {
        const int prop = m_wreckBase + s;
        if (prop < 0 || prop >= (int)m_links.carBlocks->size()) continue;
        (*m_links.carBlocks)[(size_t)prop] = SolidBox{ kNowhere, Vec3() };
    }
}

void LooseWorld::wakeWith(int i, const Vec3& j, const Vec3& at) {
    if (!m_debris || i < 0 || i >= (int)m_items.size()) return;
    const int piece = m_items[(size_t)i].piece;
    if (piece < 0) return;
    m_debris->impulse(piece, j, at);
}

void LooseWorld::throwPiece(int piece, const Vec3& dir, float energy, float meff,
                            const Vec3& point) {
    if (!m_debris || piece < 0) return;
    DebrisPiece& p = m_debris->piece(piece);
    if (!p.active) return;
    const float m = std::max(p.mass, 0.5f);
    const float closing = std::sqrt(2.0f * energy / std::max(meff, 1.0f));
    const float red = meff * m / (meff + m);
    const float J = red * closing;
    const Vec3 push = normalizeSafe(dir, Vec3(0, 0, 1));
    m_debris->impulse(piece, push * J, point);
    p.vel.y += clampf(closing * 0.12f, 0.0f, 3.5f);
    p.skipHull = true;
    const float ratio = meff / (meff + m);
    m_lastAbsorbed = energy * (1.0f - ratio * ratio);
}

int LooseWorld::pickPiece(const Vec3& worldPoint, float pad) const {
    if (!m_debris) return -1;
    int best = -1;
    float bestD = pad;
    for (int pi = 0; pi < m_debris->count(); ++pi) {
        const DebrisPiece& p = m_debris->piece(pi);
        if (!p.active || p.kind == DebrisKind::Shard) continue;
        const Vec3 h = aabbOf(p.rot, p.half);
        const Vec3 d(std::fabs(worldPoint.x - p.pos.x) - h.x,
                     std::fabs(worldPoint.y - p.pos.y) - h.y,
                     std::fabs(worldPoint.z - p.pos.z) - h.z);
        const float outside = std::max(d.x, std::max(d.y, d.z));
        if (outside > pad) continue;
        if (outside < bestD) { bestD = outside; best = pi; }
    }
    return best;
}

int LooseWorld::pieceIndexOfSlot(int slot) const {
    const int i = indexOfProp(slot);
    if (i >= 0) return m_items[(size_t)i].piece;
    if (m_wreckBase >= 0 && slot >= m_wreckBase &&
        slot < m_wreckBase + m_wreckSlots) {
        const int s = slot - m_wreckBase;
        if (s >= 0 && s < (int)m_wreckPiece.size())
            return m_wreckPiece[(size_t)s];
    }
    return -1;
}

bool LooseWorld::isMovableSlot(int slot) const {
    return pieceIndexOfSlot(slot) >= 0;
}

float LooseWorld::slotMass(int slot) const {
    const int p = pieceIndexOfSlot(slot);
    if (!m_debris || p < 0) return 20.0f;
    return std::max(m_debris->piece(p).mass, 1.0f);
}

Vec3 LooseWorld::slotVelocity(int slot) const {
    const int p = pieceIndexOfSlot(slot);
    if (!m_debris || p < 0) return Vec3();
    return m_debris->piece(p).vel;
}

bool LooseWorld::lidAt(float x, float z, Support& out) const {
    out = Support();
    if (!m_links.obstacles) return false;
    float best = -1.0e9f;

    auto consider = [&](int slot) {
        if (slot < 0 || slot >= (int)m_links.obstacles->size()) return;
        const Obstacle& o = (*m_links.obstacles)[(size_t)slot];
        if (!o.blocksBody()) return;
        const float top = o.center.y + o.half.y;
        if (std::fabs(x - o.center.x) > o.half.x - 0.04f) return;
        if (std::fabs(z - o.center.z) > o.half.z - 0.04f) return;
        if (top <= best) return;
        best = top;
        out.ok = true;
        out.y = top;
        out.normal = Vec3(0, 1, 0);
        out.vel = slotVelocity(slot);
        out.slot = slot;
    };

    for (size_t i = 0; i < m_items.size(); ++i) {
        const int prop = m_items[i].prop;
        if (prop >= 0) consider(prop);
    }
    for (int s = 0; s < m_wreckSlots; ++s)
        consider(m_wreckBase + s);
    return out.ok;
}

bool LooseWorld::groundAt(const Vec3& feet, float radius, Support& out) const {
    (void)radius;
    if (!lidAt(feet.x, feet.z, out)) return false;
    if (feet.y < out.y - 0.42f) {
        out = Support();
        return false;
    }
    return true;
}

bool LooseWorld::supportAt(const Vec3& feet, float radius, Support& out) const {
    if (!groundAt(feet, radius, out)) return false;
    if (feet.y > out.y + 0.58f) {
        out = Support();
        return false;
    }
    return true;
}

float LooseWorld::barrierHit(int block, const Vec3& point, const Vec3& normal,
                             const Vec3& dir, float energy, float mass) {
    (void)normal;
    if (energy < 1.0f) return -1.0f;
    const float meff = std::max(mass, 1.0f);

    const int i = indexOfProp(block);
    if (i >= 0) {
        const Item& it = m_items[(size_t)i];
        throwPiece(it.piece, dir, energy, meff, point);
        bury(it.prop);
        return m_lastAbsorbed;
    }
    if (m_wreckBase >= 0 && block >= m_wreckBase &&
        block < m_wreckBase + m_wreckSlots) {
        const int slot = block - m_wreckBase;
        const int piece = m_wreckPiece[(size_t)slot];
        if (piece < 0) return -1.0f;
        throwPiece(piece, dir, energy, meff, point);
        m_wreckPiece[(size_t)slot] = -1;
        bury(block);
        return m_lastAbsorbed;
    }
    return -1.0f;
}

float LooseWorld::shovePiece(int piece, int slot, const Vec3& pos, float radius,
                             const Vec3& vel, float bodyM) {
    if (!m_debris || !m_links.obstacles || piece < 0 || slot < 0) return 0.0f;
    if (slot >= (int)m_links.obstacles->size()) return 0.0f;
    DebrisPiece& p = m_debris->piece(piece);
    if (!p.active) return 0.0f;

    const Obstacle& o = (*m_links.obstacles)[(size_t)slot];
    if (!o.blocksBody()) return 0.0f;

    const Vec3 mn = o.center - o.half, mx = o.center + o.half;
    // On the lid, not the side: the weight is support, not a shove.
    if (pos.y >= mx.y - 0.12f) return 0.0f;
    const float cx = clampf(pos.x, mn.x, mx.x);
    const float cz = clampf(pos.z, mn.z, mx.z);
    Vec3 d(pos.x - cx, 0.0f, pos.z - cz);
    const float dist = lengthXZ(d);
    const float reach = radius + 0.05f;   // start pushing before the skin
    Vec3 n;
    float pen = 0.0f;
    if (dist > 1.0e-4f) {
        if (dist >= reach) return 0.0f;
        n = d * (1.0f / dist);
        pen = reach - dist;
    } else {
        const float dxMin = pos.x - mn.x, dxMax = mx.x - pos.x;
        const float dzMin = pos.z - mn.z, dzMax = mx.z - pos.z;
        float best = dxMin; n = Vec3(-1, 0, 0);
        if (dxMax < best) { best = dxMax; n = Vec3(1, 0, 0); }
        if (dzMin < best) { best = dzMin; n = Vec3(0, 0, -1); }
        if (dzMax < best) { best = dzMax; n = Vec3(0, 0, 1); }
        pen = best + reach;
    }
    if (pen <= 0.0f) return 0.0f;

    const Vec3 into = n * -1.0f;
    const Vec3 rel(vel.x - p.vel.x, 0.0f, vel.z - p.vel.z);
    const float closing = std::max(0.0f, -dot(rel, n));
    const float m = std::max(p.mass, 0.5f);
    const float red = bodyM * m / (bodyM + m);
    float J = red * closing;
    // Walking into a face that is not quite closing yet still has to
    // start the box; a crate sliding past is not that.
    if (dot(vel, into) > 0.25f)
        J = std::max(J, red * lengthXZ(vel) * 0.55f);
    if (J < 0.35f && pen < 0.02f) return 0.0f;

    const Vec3 at = Vec3(cx, clampf(pos.y + 0.55f, mn.y, mx.y), cz);
    m_debris->impulse(piece, into * J, at);
    m_lastShoveOnBody += n * (J / bodyM);
    m_lastShoveJ += J;

    const float share = bodyM / (bodyM + m);
    p.pos += into * (pen * share);
    p.vel.y = std::max(p.vel.y, 0.0f);
    return share;
}

bool LooseWorld::load(int slot, const Vec3& at, float bodyM, const Vec3& bodyVel,
                      float dt, float downSpeed) {
    const int piece = pieceIndexOfSlot(slot);
    if (!m_debris || piece < 0 || dt <= 0.0f) return false;
    DebrisPiece& p = m_debris->piece(piece);
    if (!p.active) return false;
    const float mB = std::max(bodyM, 1.0f);
    const float mC = std::max(p.mass, 0.5f);
    m_debris->impulse(piece, Vec3(0.0f, -mB * 9.81f * dt, 0.0f), at);
    if (downSpeed > 0.8f)
        m_debris->impulse(piece, Vec3(0.0f, -mB * downSpeed * 0.55f, 0.0f), at);
    const Vec3 rel(bodyVel.x - p.vel.x, 0.0f, bodyVel.z - p.vel.z);
    const float tl = lengthXZ(rel);
    if (tl > 0.12f) {
        const float red = mB * mC / (mB + mC);
        const float N = mB * 9.81f * dt;
        const float jt = std::min(tl * red * 0.35f, 0.60f * N);
        m_debris->impulse(piece, rel * (jt / tl), at);
    }
    return true;
}

float LooseWorld::shoveBody(const Vec3& pos, float radius, const Vec3& vel, float mass) {
    m_lastShoveOnBody = Vec3();
    m_lastShoveJ = 0.0f;
    if (!m_debris || !m_links.obstacles) return 0.0f;
    const float bodyM = std::max(mass, 1.0f);
    float bestYield = 0.0f;

    for (size_t i = 0; i < m_items.size(); ++i) {
        const Item& it = m_items[i];
        if (it.piece < 0 || it.prop < 0) continue;
        DebrisPiece& p = m_debris->piece(it.piece);
        if (!p.active) continue;
        const float y = shovePiece(it.piece, it.prop, pos, radius, vel, bodyM);
        if (y <= 0.0f) continue;
        bestYield = std::max(bestYield, y);
        writeWorld(it.prop, p);
        // Gave way: leave the leftover overlap out of the crowd this step
        // so a walk-push is a walk. A dumpster stays a wall.
        if (y > 0.38f) bury(it.prop);
        else if (solidEnough(p)) plant((int)i);
        else bury(it.prop);
    }
    for (int s = 0; s < m_wreckSlots; ++s) {
        const int piece = m_wreckPiece[(size_t)s];
        if (piece < 0) continue;
        DebrisPiece& p = m_debris->piece(piece);
        if (!p.active) continue;
        const float y = shovePiece(piece, m_wreckBase + s, pos, radius, vel, bodyM);
        if (y <= 0.0f) continue;
        bestYield = std::max(bestYield, y);
        writeWorld(m_wreckBase + s, p);
        if (y > 0.38f) bury(m_wreckBase + s);
        else if (solidEnough(p)) plantSlot(s, p);
        else bury(m_wreckBase + s);
    }
    return bestYield;
}

bool LooseWorld::hitImpulse(const Vec3& worldPoint, const Vec3& j) {
    if (!m_debris || lengthSq(j) < 0.25f) return false;
    const int piece = pickPiece(worldPoint, 0.10f);
    if (piece < 0) return false;
    m_debris->impulse(piece, j, worldPoint);
    for (size_t i = 0; i < m_items.size(); ++i)
        if (m_items[i].piece == piece) bury(m_items[i].prop);
    for (int s = 0; s < m_wreckSlots; ++s) {
        if (m_wreckPiece[(size_t)s] != piece) continue;
        m_wreckPiece[(size_t)s] = -1;
        bury(m_wreckBase + s);
    }
    return true;
}

bool LooseWorld::hitPoint(const Vec3& worldPoint, const Vec3& dir, float energy) {
    if (energy < 12.0f || !m_debris) return false;
    const int piece = pickPiece(worldPoint, 0.08f);
    if (piece < 0) return false;
    const float m = std::max(m_debris->piece(piece).mass, 0.5f);
    const float J = std::sqrt(2.0f * energy * std::min(m, 8.0f));
    const Vec3 push = normalizeSafe(dir, Vec3(0, 0, 1)) * J;
    m_debris->impulse(piece, push + Vec3(0, J * 0.12f, 0), worldPoint);
    for (size_t i = 0; i < m_items.size(); ++i)
        if (m_items[i].piece == piece) bury(m_items[i].prop);
    for (int s = 0; s < m_wreckSlots; ++s) {
        if (m_wreckPiece[(size_t)s] != piece) continue;
        m_wreckPiece[(size_t)s] = -1;
        bury(m_wreckBase + s);
    }
    m_lastAbsorbed = std::min(energy, 0.5f * J * J / m);
    return true;
}

int LooseWorld::blast(const Vec3& center, float radius, float energy) {
    if (radius <= 0.0f || energy <= 0.0f || !m_debris) return 0;
    int n = 0;
    auto kick = [&](int piece) {
        if (piece < 0) return;
        DebrisPiece& p = m_debris->piece(piece);
        if (!p.active || p.kind == DebrisKind::Shard) return;
        const float dist = length(p.pos - center);
        if (dist > radius + length(p.half)) return;
        const float f = 1.0f - saturate(dist / std::max(radius, 0.1f));
        const float share = energy * f * f;
        if (share < 40.0f) return;
        const Vec3 away = normalizeSafe(p.pos - center, Vec3(0, 1, 0));
        const float J = std::sqrt(2.0f * share * std::min(p.mass, 12.0f));
        m_debris->impulse(piece, away * J + Vec3(0, J * 0.28f, 0), p.pos);
        ++n;
    };
    for (size_t i = 0; i < m_items.size(); ++i) {
        kick(m_items[i].piece);
        if (m_items[i].piece >= 0) bury(m_items[i].prop);
    }
    for (int s = 0; s < m_wreckSlots; ++s) {
        const int piece = m_wreckPiece[(size_t)s];
        if (piece < 0) continue;
        kick(piece);
        m_wreckPiece[(size_t)s] = -1;
        bury(m_wreckBase + s);
    }
    return n;
}

} // namespace pm
