#include "Fire.h"
#include <cmath>

namespace pm {

const char* fuelName(FuelKind k) {
    switch (k) {
        case FuelKind::Grass:  return "grass";
        case FuelKind::Brush:  return "brush";
        case FuelKind::Wood:   return "wood";
        case FuelKind::Cloth:  return "cloth";
        case FuelKind::Petrol: return "petrol";
        default:               return "none";
    }
}

FuelSpec fuelSpec(FuelKind k) {
    FuelSpec s;
    switch (k) {
    case FuelKind::Grass:
        s.ignite = 0.34f; s.burn = 0.48f; s.spread = 2.15f;
        s.heat = 0.62f; s.rain = 1.35f;
        break;
    case FuelKind::Brush:
        s.ignite = 0.48f; s.burn = 0.95f; s.spread = 1.20f;
        s.heat = 0.82f; s.rain = 1.05f;
        break;
    case FuelKind::Wood:
        s.ignite = 0.72f; s.burn = 0.32f; s.spread = 0.52f;
        s.heat = 1.00f; s.rain = 0.55f;
        break;
    case FuelKind::Cloth:
        s.ignite = 0.40f; s.burn = 1.35f; s.spread = 1.55f;
        s.heat = 0.58f; s.rain = 1.20f;
        break;
    case FuelKind::Petrol:
        s.ignite = 0.12f; s.burn = 2.20f; s.spread = 2.80f;
        s.heat = 1.15f; s.rain = 0.70f;
        break;
    default:
        s.ignite = 2.0f; s.burn = 0.0f; s.spread = 0.0f;
        s.heat = 0.0f; s.rain = 1.0f;
        break;
    }
    return s;
}

void FireField::init(int nx, int nz, float cellMetres, const Vec3& origin) {
    m_nx = nx > 0 ? nx : 0;
    m_nz = nz > 0 ? nz : 0;
    m_cell = cellMetres > 1e-4f ? cellMetres : 1.0f;
    m_origin = origin;
    const int n = m_nx * m_nz;
    m_cells.assign((size_t)n, FireCell());
    m_heatIn.assign((size_t)n, 0.0f);
    m_wet = 0.0f;
    m_rain = 0.0f;
    m_wind = Vec3();
}

void FireField::clear() {
    for (FireCell& c : m_cells) c = FireCell();
    for (float& h : m_heatIn) h = 0.0f;
}

void FireField::fill(FuelKind k, float load, float wet) {
    for (int z = 0; z < m_nz; ++z)
        for (int x = 0; x < m_nx; ++x)
            setFuel(x, z, k, load, wet);
}

void FireField::setFuel(int x, int z, FuelKind k, float load, float wet) {
    if (!inBounds(x, z)) return;
    FireCell& c = m_cells[(size_t)index(x, z)];
    c.kind  = k;
    c.load  = (k == FuelKind::None) ? 0.0f : saturate(load);
    c.wet   = saturate(wet);
    if (c.load <= 0.0f) {
        c.kind = FuelKind::None;
        c.lit = false;
        c.flame = 0.0f;
    }
}

void FireField::setFuelAt(const Vec3& p, FuelKind k, float load, float wet) {
    int x = 0, z = 0;
    if (worldToCell(p, x, z)) setFuel(x, z, k, load, wet);
}

void FireField::setFuelDisk(const Vec3& p, float radius, FuelKind k,
                            float load, float wet) {
    if (m_nx <= 0 || m_nz <= 0) return;
    const float r = std::max(radius, m_cell * 0.5f);
    const float r2 = r * r;
    for (int z = 0; z < m_nz; ++z) {
        for (int x = 0; x < m_nx; ++x) {
            const Vec3 c = cellCenter(x, z);
            const float d2 = (c.x - p.x) * (c.x - p.x) + (c.z - p.z) * (c.z - p.z);
            if (d2 > r2) continue;
            const float fall = 1.0f - std::sqrt(d2) / r;
            setFuel(x, z, k, load * saturate(fall), wet);
        }
    }
}

void FireField::reseat(const Vec3& origin) {
    if (m_nx <= 0 || m_nz <= 0) return;
    struct Kept {
        Vec3 p;
        FireCell c;
    };
    std::vector<Kept> keep;
    keep.reserve(64);
    for (int z = 0; z < m_nz; ++z) {
        for (int x = 0; x < m_nx; ++x) {
            const FireCell& c = m_cells[(size_t)index(x, z)];
            if (!c.lit && c.flame < 0.02f && c.heat < 0.10f &&
                c.kind != FuelKind::Petrol)
                continue;
            Kept k;
            k.p = cellCenter(x, z);
            k.c = c;
            keep.push_back(k);
        }
    }
    const int nx = m_nx, nz = m_nz;
    const float cell = m_cell;
    init(nx, nz, cell, origin);
    for (const Kept& k : keep) {
        int x = 0, z = 0;
        if (!worldToCell(k.p, x, z)) continue;
        m_cells[(size_t)index(x, z)] = k.c;
    }
}

void FireField::ignite(int x, int z, float heat) {
    if (!inBounds(x, z)) return;
    FireCell& c = m_cells[(size_t)index(x, z)];
    if (c.kind == FuelKind::None || c.load < 0.02f) return;
    c.heat = saturate(c.heat + saturate(heat));
    const FuelSpec fs = fuelSpec(c.kind);
    const float need = fs.ignite * (1.0f + settings.wetIgnite * c.wet);
    if (c.heat >= need) {
        c.lit = true;
        c.flame = std::max(c.flame, 0.40f);
    }
}

void FireField::igniteAt(const Vec3& p, float radius, float heat) {
    if (m_nx <= 0 || m_nz <= 0) return;
    const float r = std::max(radius, m_cell * 0.5f);
    const float r2 = r * r;
    for (int z = 0; z < m_nz; ++z) {
        for (int x = 0; x < m_nx; ++x) {
            const Vec3 c = cellCenter(x, z);
            const float d2 = (c.x - p.x) * (c.x - p.x) + (c.z - p.z) * (c.z - p.z);
            if (d2 > r2) continue;
            const float fall = 1.0f - std::sqrt(d2) / r;
            ignite(x, z, heat * saturate(fall));
        }
    }
}

void FireField::setWetness(float w) {
    m_wet = saturate(w);
    // A global film soaks every cell that is not already a puddle.
    for (FireCell& c : m_cells)
        if (c.wet < m_wet) c.wet = m_wet;
}

void FireField::setRain(float r) { m_rain = saturate(r); }
void FireField::setWind(const Vec3& metresPerSec) {
    m_wind = Vec3(metresPerSec.x, 0.0f, metresPerSec.z);
}

bool FireField::inBounds(int x, int z) const {
    return x >= 0 && z >= 0 && x < m_nx && z < m_nz;
}

bool FireField::worldToCell(const Vec3& p, int& x, int& z) const {
    if (m_cell <= 1e-8f || m_nx <= 0 || m_nz <= 0) return false;
    const float fx = (p.x - m_origin.x) / m_cell;
    const float fz = (p.z - m_origin.z) / m_cell;
    x = (int)std::floor(fx);
    z = (int)std::floor(fz);
    return inBounds(x, z);
}

Vec3 FireField::cellCenter(int x, int z) const {
    return Vec3(m_origin.x + ((float)x + 0.5f) * m_cell,
                m_origin.y,
                m_origin.z + ((float)z + 0.5f) * m_cell);
}

const FireCell& FireField::cell(int x, int z) const {
    return inBounds(x, z) ? m_cells[(size_t)index(x, z)] : m_empty;
}

FireCell& FireField::cell(int x, int z) {
    return inBounds(x, z) ? m_cells[(size_t)index(x, z)] : m_empty;
}

int FireField::burningCount() const {
    int n = 0;
    for (const FireCell& c : m_cells) if (c.lit && c.flame > 0.04f) ++n;
    return n;
}

float FireField::totalFlame() const {
    float s = 0.0f;
    for (const FireCell& c : m_cells) s += c.flame;
    return s;
}

float FireField::totalLoad() const {
    float s = 0.0f;
    for (const FireCell& c : m_cells) s += c.load;
    return s;
}

FireSample FireField::sample(const Vec3& p) const {
    FireSample s;
    if (m_cells.empty()) return s;
    int cx = 0, cz = 0;
    worldToCell(p, cx, cz);

    float heat = 0.0f, flame = 0.0f, best = 0.0f;
    FuelKind kind = FuelKind::None;
    bool lit = false;
    const float reach = m_cell * 2.6f;
    const int rad = 2;
    const int x0 = cx - rad, x1 = cx + rad;
    const int z0 = cz - rad, z1 = cz + rad;
    for (int z = z0; z <= z1; ++z) {
        for (int x = x0; x <= x1; ++x) {
            if (!inBounds(x, z)) continue;
            const FireCell& c = m_cells[(size_t)index(x, z)];
            if (c.flame < 0.01f && c.heat < 0.01f) continue;
            const Vec3 mid = cellCenter(x, z);
            const float d = lengthXZ(p - mid);
            const float w = saturate(1.0f - d / reach);
            if (w <= 0.0f) continue;
            const FuelSpec fs = fuelSpec(c.kind);
            heat  += c.heat  * w;
            flame += c.flame * fs.heat * w;
            if (c.flame * w > best) {
                best = c.flame * w;
                kind = c.kind;
                lit = c.lit;
            }
        }
    }
    s.heat  = saturate(heat);
    s.flame = saturate(flame);
    s.kind  = kind;
    s.lit   = lit;
    return s;
}

void FireField::update(float dt) {
    if (dt <= 0.0f || m_cells.empty()) return;
    dt = std::min(dt, 0.10f);

    const int n = (int)m_cells.size();
    m_heatIn.assign((size_t)n, 0.0f);

    const float wlen = lengthXZ(m_wind);
    const Vec3 wdir = normalizeSafe(m_wind, Vec3(0, 0, 1));
    static const int kDx[4] = { 1, -1, 0,  0 };
    static const int kDz[4] = { 0,  0, 1, -1 };

    // 1. Burning cells push heat into their neighbours. A two-pass write
    //    so the east face does not light a step before the west one.
    for (int z = 0; z < m_nz; ++z) {
        for (int x = 0; x < m_nx; ++x) {
            const FireCell& c = m_cells[(size_t)index(x, z)];
            if (!c.lit || c.flame < 0.03f) continue;
            const FuelSpec fs = fuelSpec(c.kind);
            for (int i = 0; i < 4; ++i) {
                const int nx = x + kDx[i];
                const int nz = z + kDz[i];
                if (!inBounds(nx, nz)) continue;
                const FireCell& ncell = m_cells[(size_t)index(nx, nz)];
                if (ncell.kind == FuelKind::None || ncell.load < 0.02f) continue;
                float carry = 1.0f;
                if (wlen > 0.05f) {
                    const Vec3 step((float)kDx[i], 0.0f, (float)kDz[i]);
                    const float down = saturate(dot(step, wdir));
                    carry = 1.0f + down * settings.windCarry * wlen;
                }
                const float wetBlock = 1.0f - saturate(ncell.wet) * settings.wetSpread;
                m_heatIn[(size_t)index(nx, nz)] +=
                    c.flame * fs.spread * carry * wetBlock * dt;
            }
        }
    }

    // 2. Apply heat, consume fuel, light or go out.
    for (int i = 0; i < n; ++i) {
        FireCell& c = m_cells[(size_t)i];
        if (c.kind == FuelKind::None) {
            c.heat  = std::max(0.0f, c.heat  - settings.heatCool * dt);
            c.flame = 0.0f;
            c.lit   = false;
            continue;
        }

        const FuelSpec fs = fuelSpec(c.kind);
        c.heat = saturate(c.heat + m_heatIn[(size_t)i]);

        if (c.lit) {
            // Rain has to be allowed to win: a flame that keeps climbing
            // toward 1 at 4.5 /s will shrug off any shower.
            const float soak = saturate(m_rain);
            if (soak < 0.20f)
                c.flame = moveTowards(c.flame, 1.0f, settings.flameRise * dt * (1.0f - soak * 4.0f));
            c.load  = std::max(0.0f, c.load - fs.burn * std::max(c.flame, 0.15f) * dt);
            c.heat  = std::max(c.heat, c.flame * 0.85f);

            if (soak > 0.01f) {
                const float kill = soak * settings.rainKill * fs.rain * dt;
                c.flame = std::max(0.0f, c.flame - kill);
                c.heat  = std::max(0.0f, c.heat  - kill * 0.65f);
            }
            if (c.load < 0.02f || c.flame < 0.04f) {
                c.lit = false;
                c.flame = 0.0f;
                if (c.load < 0.02f) {
                    c.load = 0.0f;
                    c.kind = FuelKind::None;
                }
            }
        } else {
            c.flame = 0.0f;
            c.heat = std::max(0.0f, c.heat - settings.heatCool * (1.0f + 0.8f * c.wet) * dt);
            if (m_rain > 0.01f)
                c.heat = std::max(0.0f, c.heat - m_rain * 0.55f * dt);

            const float need = fs.ignite * (1.0f + settings.wetIgnite * c.wet);
            if (c.load > 0.04f && c.heat >= need) {
                c.lit = true;
                c.flame = 0.28f;
            }
        }
    }
}

} // namespace pm
