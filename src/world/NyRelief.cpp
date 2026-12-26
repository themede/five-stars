#include "NyRelief.h"
#include "NyDetail.h"
#include "LandHeight.h"
#include <algorithm>
#include <cmath>

namespace pm {
bool NyRelief::s_on = false;
std::vector<NyRelief::Lot> NyRelief::s_lots;

namespace {
// Metres at the crossings of an avenue with the streets, south to north. Everything not
// named here is at 0, and has to be: subway stairs, ramps, decks, the named buildings.
// Kiln Hill: Third Avenue climbs from 24th Street and is down again by 33rd.
constexpr float kThird[ny::kStreets] = { 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0,  0, 1.2f, 2.8f, 6.5f, 9.5f, 5.5f, 2.0f, 0, 0 };
float node(int avenue, int street) { return avenue == 4 ? kThird[street] : 0.0f; }

// 0..1, level at both ends and rounded over a fifth of the way.
float ease(float t) {
    constexpr float s = 0.18f, g = 1.0f / (1.0f - s);
    if (t <= 0.0f) return 0.0f;
    if (t >= 1.0f) return 1.0f;
    if (t < s) return 0.5f * g * t * t / s;
    if (t > 1.0f - s) return 1.0f - 0.5f * g * (1.0f - t) * (1.0f - t) / s;
    return g * (t - 0.5f * s);
}

constexpr float kCell = 10.0f, kReach = 2.5f;           // no question about a lot looks further than this
constexpr int   kW = (int)((NyRelief::kX1 - NyRelief::kX0) / kCell) + 1, kH = (int)((NyRelief::kZ1 - NyRelief::kZ0) / kCell) + 1;
std::vector<int> s_cells[(size_t)(kW * kH)];

// How far from its walls a house takes along what is at a height: what hangs before it, what is
// fixed to it, and next to nothing of what stands on the pavement. A post by a wall is
// stretched between the two, and stays in one piece.
float reachAt(float y) { return y > 1.4f ? 2.2f : y > 0.3f ? 0.16f : 0.06f; }

float apart(const NyRect& r, float x, float z) {
    return std::hypot(std::max(std::max(r.x0 - x, x - r.x1), 0.0f), std::max(std::max(r.z0 - z, z - r.z1), 0.0f));
}
bool inside(float x, float z) { return x > NyRelief::kX0 && x < NyRelief::kX1 && z > NyRelief::kZ0 && z < NyRelief::kZ1; }
}

void NyRelief::on(bool yes) {
    s_on = yes;
    Land::street = yes ? &NyRelief::street : nullptr;
    Land::floor = yes ? &NyRelief::floor : nullptr;
    Land::x0 = kX0; Land::x1 = kX1; Land::z0 = kZ0; Land::z1 = kZ1; Land::top = 0.0f;
    for (float h : kThird) Land::top = std::max(Land::top, h);
    s_lots.clear();
    for (auto& c : s_cells) c.clear();
}

float NyRelief::blend(float x, float z) {
    int a = 0;
    while (a < ny::kAvenues - 2 && x >= ny::kAvenueX[a + 1]) ++a;
    const int k = std::clamp((int)((z + 960.0f) / 80.0f), 0, ny::kStreets - 2);
    const float ax = ny::kAvenueX[a] + ny::kAvenueHalf, bx = ny::kAvenueX[a + 1] - ny::kAvenueHalf;
    const float az = ny::streetZ(k) + ny::streetHalf(k), bz = ny::streetZ(k + 1) - (k + 1 == 23 ? 20.0f : ny::streetHalf(k + 1));      // level before the subway stairs of the last street; mirrored in common.hlsli
    const float u = ease((x - ax) / (bx - ax)), v = ease((z - az) / (bz - az));
    return lerpf(lerpf(node(a, k), node(a + 1, k), u), lerpf(node(a, k + 1), node(a + 1, k + 1), u), v);
}

float NyRelief::grade(float x, float z, const Vec3& d) {
    return s_on && inside(x, z) ? Land::gradeAt(x, z, d) : 0.0f;
}

bool NyRelief::raised(float x, float z, float r) {
    if (!s_on || x < kX0 - r || x > kX1 + r || z < kZ0 - r || z > kZ1 + r) return false;
    if (street(x, z) > 0.01f) return true;
    for (int i = 0; r > 0.0f && i < 8; ++i) {
        const float a = TWO_PI * (float)i / 8.0f;
        if (street(x + r * std::sin(a), z + r * std::cos(a)) > 0.01f) return true;
    }
    return false;
}

const NyRelief::Lot* NyRelief::lotAt(float x, float z, float around) {
    if (s_lots.empty() || !inside(x, z)) return nullptr;
    const Lot* best = nullptr;
    float near_ = std::min(around, kReach) + 1e-4f;
    for (int i : s_cells[(size_t)((int)((z - kZ0) / kCell) * kW + (int)((x - kX0) / kCell))]) {
        const float d = apart(s_lots[(size_t)i].at, x, z);
        if (d < near_) { near_ = d; best = &s_lots[(size_t)i]; }
    }
    return best;
}

const NyRelief::Lot* NyRelief::holds(const Vec3& p) { return lotAt(p.x, p.z, reachAt(p.y)); }

float NyRelief::floor(float x, float z) {
    if (!s_on || !inside(x, z)) return 0.0f;
    const Lot* l = lotAt(x, z);
    return l ? l->y : blend(x, z);
}

float NyRelief::datum(const Vec3& p) {
    if (!s_on || !inside(p.x, p.z) || p.y < -0.6f) return 0.0f;        // tunnels stay where they are
    // What touches a wall goes with the house, and so does what hangs before it.
    const Lot* l = lotAt(p.x, p.z, reachAt(p.y));
    return l ? l->y : blend(p.x, p.z);
}

void NyRelief::settle(const NewYork& city, const NyDetail& detail) {
    s_lots.clear();
    for (auto& c : s_cells) c.clear();
    if (!s_on) return;
    auto add = [&](const NyRect& r, const Vec3& out, const Vec3& door, bool known) {
        if (r.x1 < kX0 || r.x0 > kX1 || r.z1 < kZ0 || r.z0 > kZ1) return;
        Lot l;
        l.at = r; l.out = out; l.door = known;
        l.y = l.low = street(door.x, door.z);
        for (float x = r.x0; ; x = std::min(x + 1.0f, r.x1)) { l.low = std::min(l.low, std::min(street(x, r.z0), street(x, r.z1))); if (x >= r.x1) break; }
        for (float z = r.z0; ; z = std::min(z + 1.0f, r.z1)) { l.low = std::min(l.low, std::min(street(r.x0, z), street(r.x1, z))); if (z >= r.z1) break; }
        s_lots.push_back(l);
    };
    for (const NyBlock& b : city.blocks()) {
        if (b.x1 < kX0 || b.x0 > kX1 || b.z1 < kZ0 || b.z0 > kZ1) continue;
        for (const CityFacade& f : b.facades) {
            const float bottom = f.center.y - f.half.y;
            const NyRect r{ f.center.x - f.half.x, f.center.z - f.half.z, f.center.x + f.half.x, f.center.z + f.half.z };
            bool shop = false;
            for (const NyShopLot& s : city.shopLots())
                shop = shop || (std::fabs(s.at.x0 - r.x0) < .1f && std::fabs(s.at.z0 - r.z0) < .1f && std::fabs(bottom - s.high) < .1f);
            if (bottom > 0.1f && !shop) continue;
            Vec3 door = f.center + Vec3(f.out.x * (f.half.x + .4f), 0, f.out.z * (f.half.z + .4f));
            bool known = false;
            for (const Vec3& d : detail.doors) if (apart(r, d.x, d.z) < 0.8f) { door = d + f.out * .4f; known = true; }
            add(r, f.out, door, known);
        }
    }
    // Rooms that are in no house of the layout's: made as houses of their own.
    for (const NyRoom& r : detail.rooms) {
        const float x = 0.5f * (r.lo.x + r.hi.x), z = 0.5f * (r.lo.z + r.hi.z);
        if (r.lo.y < -0.6f || r.lo.y > 1.5f || !inside(x, z)) continue;
        bool have = false;
        for (const Lot& l : s_lots) have = have || l.at.has(x, z);
        if (!have) add({ r.lo.x - .3f, r.lo.z - .3f, r.hi.x + .3f, r.hi.z + .3f }, Vec3(0, 0, 1), Vec3(x, 0, z), false);
    }
    // A house of several boxes is one house: they stand at one level, the one with a door says which.
    bool again = true;
    for (int pass = 0; again && pass < 8; ++pass) {
        again = false;
        for (size_t i = 0; i < s_lots.size(); ++i)
            for (size_t j = i + 1; j < s_lots.size(); ++j) {
                Lot &a = s_lots[i], &b = s_lots[j];
                if (std::min(a.at.x1, b.at.x1) - std::max(a.at.x0, b.at.x0) < 0.2f || std::min(a.at.z1, b.at.z1) - std::max(a.at.z0, b.at.z0) < 0.2f || a.y == b.y) continue;
                auto area = [](const Lot& l) { return (l.at.x1 - l.at.x0) * (l.at.z1 - l.at.z0); };
                const bool first = a.door != b.door ? a.door : area(a) >= area(b);
                if (a.door && b.door) continue;
                (first ? b : a).y = (first ? a : b).y;
                (first ? b : a).door = (first ? a : b).door;
                again = true;
            }
    }
    for (int i = 0; i < (int)s_lots.size(); ++i) {
        const NyRect& r = s_lots[(size_t)i].at;
        const int x0 = std::max(0, (int)((r.x0 - kReach - kX0) / kCell)), x1 = std::min(kW - 1, (int)((r.x1 + kReach - kX0) / kCell));
        const int z0 = std::max(0, (int)((r.z0 - kReach - kZ0) / kCell)), z1 = std::min(kH - 1, (int)((r.z1 + kReach - kZ0) / kCell));
        for (int z = z0; z <= z1; ++z) for (int x = x0; x <= x1; ++x) s_cells[(size_t)(z * kW + x)].push_back(i);
    }
}

// ================================= meshes ====================================
void NyRelief::raise(SimpleMeshData& m, size_t from, float by) {
    if (by != 0.0f) for (size_t i = from; i < m.verts.size(); ++i) m.verts[i].pos.y += by;
}

void NyRelief::lift(SimpleMeshData& m, bool open, std::vector<uint32_t>* went) {
    if (!s_on || m.verts.empty()) return;
    auto high = [&](const Vec3& p) { return open ? street(p.x, p.z) : datum(p); };
    bool any = false;
    for (const SimpleVertex& v : m.verts) if (inside(v.pos.x, v.pos.z)) { any = true; break; }
    if (!any) {                                          // a long sheet may still pass over
        Vec3 lo = m.verts[0].pos, hi = lo;
        for (const SimpleVertex& v : m.verts) { lo = minV(lo, v.pos); hi = maxV(hi, v.pos); }
        if (hi.x < kX0 || lo.x > kX1 || hi.z < kZ0 || lo.z > kZ1) return;
    }
    // An edge is cut by what it is alone, so two triangles that share it stay together.
    auto cut = [&](const Vec3& a, const Vec3& b) {
        const float l = lengthXZ(b - a);
        if (l < 2.6f || (!inside(a.x, a.z) && !inside(b.x, b.z) && l < 200.0f)) return 0.0f;
        // From a house to the street is a step, not a bend: no cut would smooth it.
        if (!open) for (const Vec3& p : { a, b, lerp(a, b, .5f) }) if (lotAt(p.x, p.z, reachAt(p.y))) return 0.0f;
        const float ha = high(a), hb = high(b);
        for (float t : { .25f, .5f, .75f }) if (std::fabs(high(lerp(a, b, t)) - lerpf(ha, hb, t)) > 0.004f) return l;
        return 0.0f;
    };
    auto middle = [&](uint32_t i, uint32_t j) {
        const SimpleVertex a = m.verts[i], b = m.verts[j];
        SimpleVertex v = a;
        v.pos = lerp(a.pos, b.pos, .5f);
        v.nrm = normalizeSafe(a.nrm + b.nrm, a.nrm);
        v.col = lerp(a.col, b.col, .5f);
        for (int k = 0; k < 2; ++k) v.uv[k] = .5f * (a.uv[k] + b.uv[k]);
        m.verts.push_back(v);
        return (uint32_t)m.verts.size() - 1;
    };
    std::vector<uint32_t> todo, done, all;
    all.swap(m.idx);
    done.reserve(all.size());
    if (went) went->clear();
    // One after another, so that they stay in their order.
    for (size_t next = 0; next + 2 < all.size() || !todo.empty(); ) {
        if (todo.empty()) {
            if (went) went->push_back((uint32_t)done.size());
            todo.assign(all.begin() + (std::ptrdiff_t)next, all.begin() + (std::ptrdiff_t)next + 3);
            next += 3;
        }
        const uint32_t c = todo[todo.size() - 1], b = todo[todo.size() - 2], a = todo[todo.size() - 3];
        todo.resize(todo.size() - 3);
        const Vec3 A = m.verts[a].pos, B = m.verts[b].pos, C = m.verts[c].pos;
        if (std::max(cut(A, B), std::max(cut(B, C), cut(C, A))) <= 0.0f) { done.insert(done.end(), { a, b, c }); continue; }
        // The longest bent side goes. In a sliver the longest of all: there the other rule can go round for ever.
        const float la = lengthXZ(B - A), lb = lengthXZ(C - B), lc = lengthXZ(A - C), far_ = std::max(la, std::max(lb, lc));
        const bool sliver = std::fabs((B.x - A.x) * (C.z - A.z) - (B.z - A.z) * (C.x - A.x)) < 0.001f * far_ * far_;
        const float ab = sliver ? la : cut(A, B), bc = sliver ? lb : cut(B, C), ca = sliver ? lc : cut(C, A), most = std::max(ab, std::max(bc, ca));
        if (ab == most)      { const uint32_t n = middle(a, b); todo.insert(todo.end(), { a, n, c, n, b, c }); }
        else if (bc == most) { const uint32_t n = middle(b, c); todo.insert(todo.end(), { a, b, n, a, n, c }); }
        else                 { const uint32_t n = middle(c, a); todo.insert(todo.end(), { a, b, n, n, b, c }); }
    }
    if (went) went->push_back((uint32_t)done.size());
    m.idx.swap(done);
    for (SimpleVertex& v : m.verts) {
        const Vec3 p = v.pos;
        if (!inside(p.x, p.z)) continue;
        v.pos.y += high(p);
        if (!open && lotAt(p.x, p.z, reachAt(p.y))) continue;
        const float gx = grade(p.x, p.z, Vec3(1, 0, 0)), gz = grade(p.x, p.z, Vec3(0, 0, 1));
        if (gx == 0.0f && gz == 0.0f) continue;
        v.nrm = normalizeSafe(Vec3(v.nrm.x - gx * v.nrm.y, v.nrm.y, v.nrm.z - gz * v.nrm.y), v.nrm);
        const Vec3 t = normalizeSafe(Vec3(v.tan[0], v.tan[1] + gx * v.tan[0] + gz * v.tan[2], v.tan[2]), Vec3(1, 0, 0));
        v.tan[0] = (int8_t)std::lround(t.x * 127); v.tan[1] = (int8_t)std::lround(t.y * 127); v.tan[2] = (int8_t)std::lround(t.z * 127);
    }
}

// ================================= solids ====================================
void NyRelief::lift(const NewYork::Solid& s, std::vector<NewYork::Solid>& out) {
    const Vec3 lo = s.center - s.half, hi = s.center + s.half;
    if (!s_on || s.deck || s.half.x <= 0.0f || hi.y < -0.6f || hi.x < kX0 || lo.x > kX1 || hi.z < kZ0 || lo.z > kZ1) { out.push_back(s); return; }
    // Down to `foot`, so that nobody gets under a wall whose house stands higher than the pavement.
    auto put = [&](const Vec3& c, const Vec3& h, float by, float foot) {
        NewYork::Solid r = s;
        const float top = c.y + h.y + by, bottom = lo.y < 0.3f && lo.y > -0.6f ? std::min(lo.y + by, foot) : lo.y + by;
        r.center = Vec3(c.x, 0.5f * (top + bottom), c.z);
        r.half = Vec3(h.x, 0.5f * (top - bottom), h.z);
        out.push_back(r);
    };
    const Lot* l = lotAt(s.center.x, s.center.z, reachAt(lo.y));    if (l) { put(s.center, s.half, l->y, l->low); return; }
    // In the open: pieces, each at its own height. The ends of one differ by a tenth of a metre at most.
    const bool alongX = s.half.x > s.half.z;
    const float len = 2.0f * std::max(s.half.x, s.half.z);
    float rise = 0.0f;
    const Vec3 d = alongX ? Vec3(1, 0, 0) : Vec3(0, 0, 1);
    for (float t = -0.5f; t < 0.5f; t += 0.125f) {
        const Vec3 a = s.center + d * (t * len), b = s.center + d * ((t + 0.125f) * len);
        rise = std::max(rise, std::fabs(street(b.x, b.z) - street(a.x, a.z)) * 8.0f);
    }
    const int n = len < 2.4f ? 1 : std::clamp((int)std::ceil(rise / 0.10f), 1, std::max(1, (int)(len / 0.6f)));
    for (int i = 0; i < n; ++i) {
        const Vec3 c = s.center + d * (len * (((float)i + 0.5f) / (float)n - 0.5f));
        Vec3 h = s.half;
        (alongX ? h.x : h.z) /= (float)n;
        const float y = lo.y > 1.4f ? datum(Vec3(c.x, lo.y, c.z)) : street(c.x, c.z), over = hi.y > 1.4f && lo.y <= 1.4f ? datum(Vec3(c.x, hi.y, c.z)) - y : 0.0f;    // a post by a wall reaches as high as it is drawn
        h.y += 0.5f * over;
        put(Vec3(c.x, s.center.y + 0.5f * over, c.z), h, y, y + lo.y - std::min(0.5f * rise / (float)n + 0.02f, 0.25f));
    }
}

void NyRelief::lift(std::vector<NewYork::Solid>& all) {
    if (!s_on) return;
    std::vector<NewYork::Solid> out;
    out.reserve(all.size() + 64);
    for (const NewYork::Solid& s : all) lift(s, out);
    all.swap(out);
}

} // namespace pm
