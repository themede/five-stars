#include "StreetWater.h"
#include "Ground.h"
#include "LandHeight.h"
#include "Roads.h"
#include <algorithm>
#include <cmath>

namespace pm {

namespace {
float hash(int x, int y, uint32_t s) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + s * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (float)((h ^ (h >> 16)) & 0xffffffu) / 16777215.0f;
}
float noise(float x, float y, uint32_t s) {
    const float fx = std::floor(x), fy = std::floor(y);
    float u = x - fx, v = y - fy;
    u = u * u * (3.0f - 2.0f * u); v = v * v * (3.0f - 2.0f * v);
    const int i = (int)fx, j = (int)fy;
    return lerpf(lerpf(hash(i, j, s), hash(i + 1, j, s), u),
                 lerpf(hash(i, j + 1, s), hash(i + 1, j + 1, s), u), v);
}
constexpr float kTick = 1.0f / 30.0f;

// What a hill does to the water of a place: how fast it runs off, 0..1, and how much
// of what ran off comes to rest here, 0..1. Both 0 where all is level.
struct Slope { float runs = 0.0f, fed = 0.0f; };
Slope slopeAt(float x, float z) {
    constexpr float kFar = 26.0f;                  // a foot gathers from this far up
    Slope s;
    if (!Land::street || x < Land::x0 - kFar || x > Land::x1 + kFar || z < Land::z0 - kFar || z > Land::z1 + kFar) return s;
    const float gx = Land::gradeAt(x, z, Vec3(1, 0, 0)), gz = Land::gradeAt(x, z, Vec3(0, 0, 1));
    const float grade = std::sqrt(gx * gx + gz * gz);
    s.runs = saturate((grade - 0.003f) / 0.027f);
    s.runs = s.runs * s.runs * (3.0f - 2.0f * s.runs);
    if (grade > 0.02f) return s;
    const float here = Land::street(x, z);
    float up = 0.0f, down = 0.0f;
    for (int k = 0; k < 4; ++k) {
        const float d = Land::street(x + (k == 0 ? kFar : k == 1 ? -kFar : 0.0f), z + (k == 2 ? kFar : k == 3 ? -kFar : 0.0f)) - here;
        up = std::max(up, d); down = std::max(down, -d);
    }
    // Not a shelf half way up: there it runs on.
    s.fed = saturate(up / 0.5f) * (1.0f - saturate(down / 0.3f)) * (1.0f - grade / 0.02f);
    return s;
}
}

void StreetWater::init(const RoadNet* roads, const Ground* ground, uint32_t seed) {
    m_roads = roads; m_ground = ground; m_seed = seed;
    const size_t n = (size_t)kN * kN;
    m_site.assign(n, Site()); m_kind.assign(n, (uint8_t)Surface::Dirt);
    m_push.assign(n, 0.0f); m_next.assign(n, 0.0f);
    m_stir.assign(n, 0); m_bytes.assign(n * 2, 0);
    m_hits.clear();
    m_ai = m_aj = 0; m_bi = m_bj = -1;
    m_ready = false; m_dirty = true;
    m_fill = m_acc = m_stirAcc = 0.0f;
}

// What the ground is like here: how high among its neighbours, and how much
// water stands in it when it is full.
StreetWater::Site StreetWater::siteAt(int i, int j) const {
    const float x = ((float)i + 0.5f) * kCell, z = ((float)j + 0.5f) * kCell;
    // Pans metres across, broken by smaller ones; stretched so that a quarter
    // of the ground is hollow and most of it only ever carries a film.
    float n = 0.58f * noise(x * 0.23f, z * 0.23f, m_seed)
            + 0.28f * noise(x * 0.61f, z * 0.61f, m_seed + 7u)
            + 0.14f * noise(x * 1.70f, z * 1.70f, m_seed + 19u);
    float bed = saturate((n - 0.25f) * 2.35f);
    float cap = 0.0f;

    // Distance to the nearest kerb face, + is on the roadway.
    float inRoad = -1.0e9f;
    if (m_roads) {
        for (int li : m_near) {
            const RoadLink& L = m_roads->link(li);
            const Vec3 rel = Vec3(x, 0, z) - m_roads->node(L.a).pos;
            const float along = dot(rel, L.dir);
            if (along < 0.0f || along > L.length) continue;
            inRoad = std::max(inRoad, L.halfWidth() - std::fabs(dot(rel, L.right)));
        }
    }
    float gutter = 0.0f;
    if (inRoad > 0.0f) {
        cap = 16.0f;
        // The crown sheds to the sides, and the last metre is the gutter: it
        // fills first and it fills deepest.
        bed += 0.22f * saturate(inRoad / 5.0f);
        const float g = saturate(1.0f - inRoad / 0.95f);
        bed = lerpf(bed, 0.10f + 0.35f * bed, g);
        cap = lerpf(cap, 46.0f, g * g);
        gutter = g * g;
    } else if (inRoad > -0.20f) {
        bed = 1.0f; cap = 1.0f;                        // the kerb itself
    } else {
        // One kind of ground runs into the next over a metre or so: sampled at
        // one point, a puddle would be cut off along the edge of a rectangle.
        static const int off[5][2] = { { 0, 0 }, { 2, 1 }, { -1, 2 }, { -2, -1 }, { 1, -2 } };   // cells
        float raise = 0.0f;
        for (const int* d : off) {
            const Surface s = (Surface)m_kind[inside(i + d[0], j + d[1]) ? at(i + d[0], j + d[1]) : at(i, j)];
            switch (s) {
            case Surface::Concrete: cap += 14.0f; break;
            case Surface::Stone:    cap += 9.0f;  raise += 0.10f; break;
            case Surface::Grass:    cap += 12.0f; raise += 0.30f; break;   // it drinks first
            case Surface::Sand:     break;
            case Surface::Water:    break;
            default:                cap += 15.0f; raise += 0.06f; break;
            }
        }
        cap *= 0.2f; bed += raise * 0.2f;
    }
    Site out;
    if (cap > 1.0f) {
        // On a slope nothing stands: a film goes down the road, a shallow stream down
        // the gutter, which runs in any rain. The foot gets what ran off.
        const Slope s = slopeAt(x, z);
        cap = lerpf(cap, std::min(cap, lerpf(0.7f, 6.0f, gutter)), s.runs);
        bed = lerpf(bed, bed * (1.0f - 0.7f * gutter), s.runs);
        cap += 14.0f * s.fed;
        bed *= 1.0f - 0.40f * s.fed;
        out.run = (uint8_t)(s.runs * 255.0f + 0.5f);
    }
    out.bed = (uint8_t)(saturate(bed) * 255.0f + 0.5f);
    out.cap = (uint8_t)(clampf(cap, 0.0f, 63.0f) * 4.0f + 0.5f);
    return out;
}

void StreetWater::scroll(int ci, int cj, bool all) {
    const int oi = m_i0, oj = m_j0;
    m_i0 = ci - kN / 2; m_j0 = cj - kN / 2;
    if (std::abs(m_i0 - oi) >= kN || std::abs(m_j0 - oj) >= kN) all = true;

    // Only the links that reach the window: a whole city has thousands.
    m_near.clear();
    if (m_roads) {
        const float x0 = m_i0 * kCell, z0 = m_j0 * kCell, x1 = x0 + kN * kCell, z1 = z0 + kN * kCell;
        for (int li = 0; li < m_roads->linkCount(); ++li) {
            const RoadLink& L = m_roads->link(li);
            const Vec3 a = m_roads->node(L.a).pos, b = m_roads->node(L.b).pos;
            const float h = L.halfWidth() + 1.0f;
            if (std::max(a.x, b.x) + h < x0 || std::min(a.x, b.x) - h > x1 ||
                std::max(a.z, b.z) + h < z0 || std::min(a.z, b.z) - h > z1) continue;
            m_near.push_back(li);
        }
    }
    // What the ground is, once for every new cell; then the sites, which look two
    // cells around them - so also those that were at the rim of the old window.
    auto old = [&](int i, int j, int rim) {
        return !all && i >= oi + rim && j >= oj + rim && i < oi + kN - rim && j < oj + kN - rim;
    };
    for (int j = m_j0; j < m_j0 + kN; ++j)
        for (int i = m_i0; i < m_i0 + kN; ++i) {
            if (old(i, j, 0)) { i = std::max(i, std::min(oi + kN, m_i0 + kN) - 1); continue; }
            const int o = at(i, j);
            m_kind[o] = (uint8_t)(m_ground ? m_ground->surfaceAt(((float)i + 0.5f) * kCell, ((float)j + 0.5f) * kCell) : Surface::Dirt);
            m_push[o] = 0.0f; m_stir[o] = 0;
        }
    for (int j = m_j0; j < m_j0 + kN; ++j)
        for (int i = m_i0; i < m_i0 + kN; ++i)
            if (!old(i, j, 2)) m_site[at(i, j)] = siteAt(i, j);
    m_dirty = true;
}

float StreetWater::cellMM(int o) const {
    const Site& s = m_site[o];
    const float still = (float)s.cap * 0.25f * std::max(0.0f, m_fill - (float)s.bed / 255.0f);
    return std::max(0.0f, still + m_push[o]);
}

void StreetWater::settle(float rainMMH) {
    m_fill = rainMMH > 0.05f ? 1.0f - std::exp(-rainMMH / 12.0f) : 0.0f;
    m_dirty = true;
}

void StreetWater::update(float dt, const Vec3& focus, float rainMMH, float temperature, float wind) {
    if (m_site.empty()) return;
    m_hits.clear();
    m_focus = focus;
    const int ci = (int)std::floor(focus.x / kCell), cj = (int)std::floor(focus.z / kCell);
    // In steps of eight cells: a strip now and then rather than a line a frame.
    if (!m_ready || std::abs(ci - (m_i0 + kN / 2)) >= 8 || std::abs(cj - (m_j0 + kN / 2)) >= 8) {
        scroll(ci, cj, !m_ready);
        m_ready = true;
    }

    // ---- filling and drying ------------------------------------------------
    const float before = m_fill;
    const float t = std::max(dt, 0.0f) * settings.fillSpeed;
    const float want = rainMMH > 0.05f ? 1.0f - std::exp(-rainMMH / 12.0f) : 0.0f;
    if (want > m_fill)
        m_fill += (want - m_fill) * (1.0f - std::exp(-t * rainMMH / 900.0f));
    else if (temperature > 0.0f) {
        const float air = (0.35f + 0.0325f * temperature) * (1.0f + 0.08f * wind);
        m_fill = std::max(want, m_fill - t * air / std::max(settings.drySeconds, 1.0f));
    }
    if (std::fabs(m_fill - before) > 0.0f) m_dirty = true;

    // ---- what was pushed aside flows back ----------------------------------
    m_acc = std::min(m_acc + dt, 4.0f * kTick);
    while (m_acc >= kTick) {
        m_acc -= kTick;
        if (m_bi < m_ai) continue;
        // The box is in world cells and may have scrolled out of the window.
        m_ai = std::max(m_ai - 1, m_i0 + 1); m_aj = std::max(m_aj - 1, m_j0 + 1);
        m_bi = std::min(m_bi + 1, m_i0 + kN - 2); m_bj = std::min(m_bj + 1, m_j0 + kN - 2);
        int li = 1 << 30, lj = 1 << 30, hi = -(1 << 30), hj = -(1 << 30);
        for (int j = m_aj; j <= m_bj; ++j)
            for (int i = m_ai; i <= m_bi; ++i) m_next[at(i, j)] = m_push[at(i, j)];
        // Each pair of neighbours exchanges once, so the sum cannot change. The
        // higher one gives no more than an eighth of what it has: four sides
        // together never take a cell below dry.
        auto flow = [&](int o, int q) {
            const float a = m_push[o], b = m_push[q];
            if (a == b) return;
            const int from = a > b ? o : q, to = a > b ? q : o;
            const float have = cellMM(from);
            if (have <= 0.0f || m_site[to].cap == 0) return;
            // Shallow water creeps over rough stone, deep water runs: the track of a
            // wheel stays open for a second or two in a film and closes at once in a gutter.
            const float k = clampf(have * 0.0012f, 0.004f, 0.16f);
            const float f = std::min(k * std::fabs(a - b), have * 0.24f);
            m_next[from] -= f; m_next[to] += f;
        };
        for (int j = m_aj; j <= m_bj; ++j)
            for (int i = m_ai; i <= m_bi; ++i) {
                const int o = at(i, j);
                if (i < m_bi) flow(o, at(i + 1, j));
                if (j < m_bj) flow(o, at(i, j + 1));
            }
        for (int j = m_aj; j <= m_bj; ++j)
            for (int i = m_ai; i <= m_bi; ++i) {
                const int o = at(i, j);
                // Slowly forgotten as well: rain, drains and the camber.
                float v = m_next[o] * (1.0f - kTick / 14.0f);
                if (std::fabs(v) < 0.02f) v = 0.0f;
                m_push[o] = v;
                if (m_stir[o]) m_stir[o] = (uint8_t)std::max(0, (int)m_stir[o] - 3);
                if (v != 0.0f || m_stir[o]) {
                    li = std::min(li, i); hi = std::max(hi, i);
                    lj = std::min(lj, j); hj = std::max(hj, j);
                }
            }
        m_ai = li; m_aj = lj; m_bi = hi; m_bj = hj;
        if (m_bi < m_ai) { m_ai = m_aj = 0; m_bi = m_bj = -1; }
        m_dirty = true;
    }
}

bool StreetWater::covers(float x, float z) const {
    const int i = (int)std::floor(x / kCell - 0.5f), j = (int)std::floor(z / kCell - 0.5f);
    return m_ready && inside(i, j) && inside(i + 1, j + 1);
}

float StreetWater::depthMM(float x, float z) const {
    if (!covers(x, z)) return 0.0f;
    const float u = x / kCell - 0.5f, v = z / kCell - 0.5f;
    const int i = (int)std::floor(u), j = (int)std::floor(v);
    const float fu = u - (float)i, fv = v - (float)j;
    return lerpf(lerpf(cellMM(at(i, j)), cellMM(at(i + 1, j)), fu),
                 lerpf(cellMM(at(i, j + 1)), cellMM(at(i + 1, j + 1)), fu), fv);
}

float StreetWater::depthAlongMM(const Vec3& a, const Vec3& b) const {
    const Vec3 d = b - a;
    const int n = std::min(8, 1 + (int)(lengthXZ(d) / kCell));
    float sum = 0.0f;
    for (int k = 0; k < n; ++k) {
        const Vec3 p = a + d * (((float)k + 0.5f) / (float)n);
        sum += depthMM(p.x, p.z);
    }
    return sum / (float)n;
}

float StreetWater::push(const Vec3& a, const Vec3& b, const Vec3& vel, float width,
                        WaterHitKind kind, int who) {
    const Vec3 mid = (a + b) * 0.5f;
    const float before = depthAlongMM(a, b);
    if (before < 0.15f || width <= 0.0f) return 0.0f;
    const float speed = length(vel);
    // A slow foot shoves the water; from about 3 m/s it starts to fly, and a
    // tyre at town speed throws most of what it meets.
    const float flung = saturate((speed - 1.0f) / 11.0f);
    const float shove = saturate(speed / 2.5f);
    if (shove <= 0.0f) return 0.0f;

    const Vec3 d = b - a;
    const float len = lengthXZ(d);
    Vec3 dir = len > 1.0e-4f ? Vec3(d.x / len, 0, d.z / len) : normalizeSafe(Vec3(vel.x, 0, vel.z), Vec3(0, 0, 1));
    const Vec3 side(dir.z, 0, -dir.x);
    const float half = width * 0.5f, reach = half + kCell * 0.5f;
    double thrownMM = 0.0;      // summed over cells
    // A wheel passes a cell over several frames, and what it does to it must not
    // depend on how many. A foot comes down once.
    const float part01 = kind == WaterHitKind::Tyre ? std::min(1.0f, len / (2.0f * reach)) : 1.0f;

    const float r = reach + kCell;
    const int i0 = (int)std::floor((std::min(a.x, b.x) - r) / kCell), i1 = (int)std::floor((std::max(a.x, b.x) + r) / kCell);
    const int j0 = (int)std::floor((std::min(a.z, b.z) - r) / kCell), j1 = (int)std::floor((std::max(a.z, b.z) + r) / kCell);
    for (int j = j0; j <= j1; ++j)
        for (int i = i0; i <= i1; ++i) {
            if (!inside(i, j)) continue;
            const Vec3 c(((float)i + 0.5f) * kCell, 0, ((float)j + 0.5f) * kCell);
            const Vec3 rel(c.x - a.x, 0, c.z - a.z);
            const float s = clampf(dot(rel, dir), 0.0f, len);
            const Vec3 off = rel - dir * s;
            const float dist = lengthXZ(off);
            if (dist > reach) continue;
            const int o = at(i, j);
            const float have = cellMM(o);
            if (have <= 0.0f) continue;
            // How much of this cell the thing covers.
            const float cover = width / (width + kCell * 0.5f) * saturate((reach - dist) / (kCell * 0.5f));
            const float take = have * (1.0f - std::pow(1.0f - 0.85f * cover * shove, part01));
            if (take <= 0.0f) continue;
            m_push[o] -= take;
            const float up = take * flung;
            thrownMM += up;
            // The rest goes to the sides. So does what flew, in the end: it is
            // put down now, a little further out, rather than followed drop by drop.
            const float sgn = dot(off, side) >= 0.0f ? 1.0f : -1.0f;
            const float fars[2] = { reach + kCell * 0.6f, reach + kCell * (1.0f + 5.0f * flung) };
            const float part[2] = { take - up, up };
            for (int k = 0; k < 2; ++k)
                for (int e = -1; e <= 1; e += 2) {
                    const float share = part[k] * (((float)e == sgn) ? 0.75f : 0.25f);
                    const Vec3 q = c + side * ((float)e * fars[k]);
                    const int qi = (int)std::floor(q.x / kCell), qj = (int)std::floor(q.z / kCell);
                    // Landed on something that holds no water: it stays here.
                    const int to = inside(qi, qj) && m_site[at(qi, qj)].cap ? at(qi, qj) : o;
                    m_push[to] += share;
                    if (to != o) {
                        m_stir[to] = std::max<uint8_t>(m_stir[to], (uint8_t)(120.0f * shove));
                        m_ai = m_bi < m_ai ? qi : std::min(m_ai, qi); m_bi = std::max(m_bi, qi);
                        m_aj = m_bj < m_aj ? qj : std::min(m_aj, qj); m_bj = std::max(m_bj, qj);
                    }
                }
            // A film has nothing in it to churn; two millimetres do.
            m_stir[o] = std::max<uint8_t>(m_stir[o], (uint8_t)(255.0f * shove * saturate(have * 0.5f)));
            m_ai = m_bi < m_ai ? i : std::min(m_ai, i); m_bi = std::max(m_bi, i);
            m_aj = m_bj < m_aj ? j : std::min(m_aj, j); m_bj = std::max(m_bj, j);
        }
    m_dirty = true;

    const float litres = (float)(thrownMM * kCell * kCell);        // 1 mm on 1 m2 is a litre
    if (litres > 0.002f && m_hits.size() < 512) {
        WaterHit h;
        h.pos = mid; h.vel = vel; h.width = width; h.depth = before;
        h.litres = litres; h.kind = kind; h.who = who;
        m_hits.push_back(h);
    }
    return litres;
}

double StreetWater::totalLitres() const {
    double sum = 0.0;
    for (int o = 0; o < (int)m_site.size(); ++o) sum += cellMM(o);
    return sum * kCell * kCell;
}

void StreetWater::constants(float out[4]) const {
    out[0] = 1.0f / (kN * kCell);
    out[1] = m_ready && m_tex ? kHalf - 9.0f * kCell : 0.0f;
    out[2] = ((float)(m_i0 + kN / 2)) * kCell;
    out[3] = ((float)(m_j0 + kN / 2)) * kCell;
}

} // namespace pm
