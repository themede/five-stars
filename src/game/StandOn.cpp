#include "StandOn.h"
#include "CarBody.h"
#include "../vehicle/Chassis.h"
#include <algorithm>
#include <cmath>
#include <memory>

namespace pm {

// ---------------------------------------------------------------------------
//  A car from above
// ---------------------------------------------------------------------------
void CarTop::build(CarKind kind) {
    const ChassisSpec spec = carChassis(kind);
    CarBody::CityModel m;
    CarBody::buildCityModel(kind, spec, Vec3(1, 1, 1), false, m);
    std::vector<const SimpleMeshData*> parts = { &m.shell, &m.metal };
    for (const SimpleMeshData& p : m.panel) parts.push_back(&p);
    for (const SimpleMeshData& p : m.glass) parts.push_back(&p);
    for (const SimpleMeshData& p : m.clear) parts.push_back(&p);

    z0 = 1.0e9f; z1 = -1.0e9f;
    for (const SimpleMeshData* p : parts) for (const SimpleVertex& v : p->verts) {
        z0 = std::min(z0, v.pos.z);
        z1 = std::max(z1, v.pos.z);
    }
    if (z1 - z0 < 0.5f) { z0 = -0.5f * spec.bodyLength; z1 = -z0; }

    // Heights over a grid of half the car: it is the same on both sides.
    constexpr int kX = 24;
    const float wide = 0.5f * spec.bodyWidth + 0.05f, dx = wide / kX, dz = (z1 - z0) / kN;
    float grid[kN][kX] = {};
    for (const SimpleMeshData* p : parts) for (size_t t = 0; t + 2 < p->idx.size(); t += 3) {
        const Vec3 &a = p->verts[p->idx[t]].pos, &b = p->verts[p->idx[t + 1]].pos, &c = p->verts[p->idx[t + 2]].pos;
        const float area = (b.x - a.x) * (c.z - a.z) - (c.x - a.x) * (b.z - a.z);
        if (std::fabs(area) < 1.0e-8f) continue;
        const int i0 = std::max(0, (int)((std::min({ a.z, b.z, c.z }) - z0) / dz - 0.5f));
        const int i1 = std::min(kN - 1, (int)((std::max({ a.z, b.z, c.z }) - z0) / dz + 0.5f));
        const int j0 = std::max(0, (int)(std::min({ a.x, b.x, c.x }) / dx - 0.5f));
        const int j1 = std::min(kX - 1, (int)(std::max({ a.x, b.x, c.x }) / dx + 0.5f));
        for (int i = i0; i <= i1; ++i) for (int j = j0; j <= j1; ++j) {
            const float x = (j + 0.5f) * dx, z = z0 + (i + 0.5f) * dz;
            const float u = ((x - a.x) * (c.z - a.z) - (c.x - a.x) * (z - a.z)) / area;
            const float v = ((b.x - a.x) * (z - a.z) - (x - a.x) * (b.z - a.z)) / area;
            if (u < -0.01f || v < -0.01f || u + v > 1.01f) continue;
            grid[i][j] = std::max(grid[i][j], a.y + u * (b.y - a.y) + v * (c.y - a.y) + spec.cgHeight);
        }
    }
    for (int i = 0; i < kN; ++i) {
        // The middle of a few: a wiper or a badge is not the bonnet.
        float mid[5];
        for (int j = 0; j < 5; ++j) mid[j] = grid[i][j * 2];
        std::sort(mid, mid + 5);
        h[i] = mid[2];
        half[i] = dx;
        for (int j = 0; j < kX && grid[i][j] > h[i] - 0.10f; ++j) half[i] = (j + 1) * dx;
    }
    const std::vector<float> raw(h, h + kN);
    for (int i = 1; i + 1 < kN; ++i)
        h[i] = std::max(std::min(raw[i - 1], raw[i]), std::min(std::max(raw[i - 1], raw[i]), raw[i + 1]));

    // The flat parts: long enough for two feet and no steeper than one walks.
    flat.clear();
    for (int i = 0; i < kN; ) {
        int e = i;
        float lo = h[i], hi = h[i], side = half[i];
        while (e + 1 < kN && h[i] > 0.35f && std::fabs(h[e + 1] - h[e]) < 0.45f * dz &&
               std::max(hi, h[e + 1]) - std::min(lo, h[e + 1]) < 0.20f) {
            ++e;
            lo = std::min(lo, h[e]);
            hi = std::max(hi, h[e]);
        }
        const float a = z0 + i * dz, b = z0 + (e + 1) * dz;
        for (int j = i + (e - i) / 4; j <= e - (e - i) / 4; ++j) side = j == i + (e - i) / 4 ? half[j] : std::min(side, half[j]);
        if (b - a > 0.50f && side > 0.30f) flat.push_back({ a, b, side });
        i = e + 1;
    }
    // An open car: between the bonnet and the boot he stands on the seats.
    if (!flat.empty()) for (int i = 0; i < kN; ++i) {
        const float z = z0 + (i + 0.5f) * dz;
        if (z < flat.front().z0 || z > flat.back().z1 || h[i] > 0.55f) continue;
        h[i] = 0.55f;
        half[i] = std::max(half[i], 0.60f);
    }
}

bool CarTop::at(float x, float z, float& y, float& slope) const {
    const float dz = (z1 - z0) / kN, f = (z - z0) / dz - 0.5f;
    if (z < z0 + 0.04f || z > z1 - 0.04f) return false;
    const int i = std::min(std::max((int)std::floor(f), 0), kN - 2);
    const float u = saturate(f - (float)i);
    y = lerpf(h[i], h[i + 1], u);
    slope = (h[i + 1] - h[i]) / dz;
    return std::fabs(x) < lerpf(half[i], half[i + 1], u) - 0.04f && y > 0.35f;
}

const CarTop& CarTop::of(CarKind kind) {
    static std::unique_ptr<CarTop> made[(int)CarKind::Count];
    std::unique_ptr<CarTop>& t = made[(int)kind];
    if (!t) { t = std::make_unique<CarTop>(); t->build(kind); }
    return *t;
}

// ---------------------------------------------------------------------------
//  Round the body
// ---------------------------------------------------------------------------
static constexpr float kNear = 6.0f;

void StandOn::begin(const std::vector<Obstacle>* obstacles, const LooseWorld* loose, const Vec3& feet) {
    m_obs = obstacles;
    m_loose = loose;
    m_feet = feet;
    m_near.clear();
    m_cars.clear();
    m_boxes.clear();
    m_square = 0;
    if (!m_obs) return;
    for (int i = 0; i < (int)m_obs->size(); ++i) {
        const Obstacle& o = (*m_obs)[(size_t)i];
        if (o.half.x <= 0.05f || o.center.y < -10.0f) continue;
        if (std::fabs(feet.x - o.center.x) > o.half.x + kNear || std::fabs(feet.z - o.center.z) > o.half.z + kNear) continue;
        m_boxes.push_back(VaultBox{ o.center, o.half, 0.0f, i });
        // Crates are floors through LooseWorld, with their weight and their speed.
        // Obstacle::blocksBody lets a body through whatever ends below 0.35 m: it
        // is no wall, but it is a floor. So is a slab that hangs over his head, once he is on it.
        if (2.0f * o.half.y < kTallest && !(m_loose && m_loose->isMovableSlot(i))) m_near.push_back(i);
    }
    m_square = (int)m_boxes.size();
}

void StandOn::car(int id, CarKind kind, const Vec3& at, const Vec3& fwd, const Vec3& vel, float yawRate) {
    if (lengthXZ(at - m_feet) > kNear + 3.0f) return;
    Car c;
    c.id = id;
    c.top = &CarTop::of(kind);
    c.at = at;
    c.fwd = normalizeSafe(Vec3(fwd.x, 0, fwd.z), Vec3(0, 0, 1));
    c.side = Vec3(c.fwd.z, 0, -c.fwd.x);
    c.vel = vel;
    c.yawRate = yawRate;
    m_cars.push_back(c);
    if (lengthXZ(vel) > carSpeedMax || std::fabs(yawRate) > 0.3f) return;

    const Vec3 me = m_feet - at;
    const float mz = dot(me, c.fwd);
    for (const CarTop::Flat& f : c.top->flat) {
        // As high as it is where he comes on to it.
        float y = 0.0f, slope = 0.0f;
        const float in = std::min(0.27f, 0.45f * (f.z1 - f.z0));
        if (!c.top->at(0.0f, clampf(mz, f.z0 + in, f.z1 - in), y, slope)) continue;
        VaultBox b;
        const float mid = 0.5f * (f.z0 + f.z1);
        b.center = at + c.fwd * mid + Vec3(0, 0.5f * y, 0);
        b.half = Vec3(f.half, 0.5f * y, 0.5f * (f.z1 - f.z0));
        b.yaw = std::atan2(c.fwd.x, c.fwd.z);
        b.id = idOfCar(id);
        m_boxes.push_back(b);
    }
}

Vec3 StandOn::carVel(const Car& c, const Vec3& at) const {
    const Vec3 r = at - c.at;
    return Vec3(c.vel.x + c.yawRate * r.z, 0.0f, c.vel.z - c.yawRate * r.x);
}

Vec3 StandOn::velocityOf(int id, const Vec3& at) const {
    const int n = carOf(id);
    if (n < 0) return id >= 0 && m_loose ? m_loose->slotVelocity(id) : Vec3();
    for (const Car& c : m_cars) if (c.id == n) return carVel(c, at);
    return Vec3();
}

bool StandOn::lidAt(float x, float z, Support& out) const {
    out = Support();
    LooseWorld::Support l;
    if (m_loose && m_loose->lidAt(x, z, l) && l.ok) static_cast<LooseWorld::Support&>(out) = l;
    const float most = m_feet.y + 0.42f;        // more is a wall beside him
    if (m_obs) for (int i : m_near) {
        const Obstacle& o = (*m_obs)[(size_t)i];
        const float top = o.center.y + o.half.y;
        if (top > most || (out.ok && top <= out.y)) continue;
        if (std::fabs(x - o.center.x) > o.half.x - 0.04f || std::fabs(z - o.center.z) > o.half.z - 0.04f) continue;
        out = Support();
        out.ok = true;
        out.y = top;
        out.box = i;
    }
    for (const Car& c : m_cars) {
        const Vec3 d = Vec3(x, 0, z) - Vec3(c.at.x, 0, c.at.z);
        float y, slope;
        if (!c.top->at(dot(d, c.side), dot(d, c.fwd), y, slope)) continue;
        y += c.at.y;
        if (y > most || (out.ok && y <= out.y)) continue;
        out = Support();
        out.ok = true;
        out.y = y;
        out.normal = normalizeSafe(Vec3(0, 1, 0) - c.fwd * slope, Vec3(0, 1, 0));
        out.vel = carVel(c, Vec3(x, 0, z));
        out.car = c.id;
    }
    return out.ok;
}

bool StandOn::groundAt(const Vec3& feet, Support& out) const {
    if (!lidAt(feet.x, feet.z, out)) return false;
    // A crate has always let a hop on to it from further down. On the slope of a
    // windscreen one step is higher than on a lid.
    // Nothing stops him at a low one, so he walks up on to it like a stair.
    const float under = out.box >= 0 ? ((*m_obs)[(size_t)out.box].blocksBody() ? kStep : 0.36f) : out.car >= 0 ? 0.30f : 0.42f;
    if (feet.y < out.y - under) { out = Support(); return false; }
    return true;
}

bool StandOn::overEdge(const Vec3& feet, float radius, float ground, Support& out) const {
    if (feet.y < ground + 0.02f || feet.y > ground + 0.36f) return false;       // lower is a floor, higher a fall
    for (const VaultBox& b : m_boxes) {
        if (b.id < 0 || std::fabs(b.center.y + b.half.y - feet.y) > 0.03f || !(*m_obs)[(size_t)b.id].blocksBody()) continue;
        const float dx = std::max(std::fabs(feet.x - b.center.x) - b.half.x, 0.0f), dz = std::max(std::fabs(feet.z - b.center.z) - b.half.z, 0.0f);
        if (dx * dx + dz * dz >= radius * radius) continue;
        out = Support();
        out.ok = true;
        out.y = b.center.y + b.half.y;
        out.box = b.id;
        out.vel = velocityOf(b.id, feet);
        return true;
    }
    return false;
}

Vec3 StandOn::offEdge(const Vec3& feet, float radius) const {
    Vec3 best;
    const auto beside = [&](float top, const Vec3& n, float out) {
        if (feet.y > top + 0.05f || feet.y < top - 0.70f) return;
        if (out > 0.0f && out > length(best)) best = n * out;
    };
    for (const VaultBox& o : m_boxes) {
        if (o.id < 0 || !(*m_obs)[(size_t)o.id].blocksBody()) continue;
        const Vec3 near_(clampf(feet.x, o.center.x - o.half.x, o.center.x + o.half.x), 0, clampf(feet.z, o.center.z - o.half.z, o.center.z + o.half.z));
        Vec3 d = Vec3(feet.x, 0, feet.z) - near_;
        const float dist = length(d);
        if (dist < 1.0e-3f || dist > radius) continue;
        beside(o.center.y + o.half.y, d * (1.0f / dist), radius - dist);
    }
    for (const Car& c : m_cars) {
        const Vec3 d = feet - c.at;
        if (d.y < 0.10f || lengthXZ(d) > 4.0f) continue;
        const float hx = std::min(c.top->half[CarTop::kN / 2] + 0.25f, 1.05f) + radius;
        const float x = dot(d, c.side), z = dot(d, c.fwd);
        const float ox = hx - std::fabs(x), oz = z > 0 ? c.top->z1 + radius - z : z - c.top->z0 + radius;
        if (ox <= 0.0f || oz <= 0.0f) continue;
        best = ox < oz ? c.side * (x > 0 ? ox : -ox) : c.fwd * (z > 0 ? oz : -oz);
    }
    return best;
}

} // namespace pm
