#include "NyRoofsKit.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace pm {
namespace nyhouse {
using namespace nymesh;

// =============================== geometry ====================================
Vec3 Frame::half(float w, float h, float d) const {
    return Vec3(std::fabs(r.x) * w + std::fabs(n.x) * d, h, std::fabs(r.z) * w + std::fabs(n.z) * d);
}

void crate(SimpleMeshData& m, const Frame& f, float x, float y, float z, float w, float h, float d,
           const Vec3& col, unsigned faces, const Vec3* top) {
    const Vec3 c = f.at(x, y, z), X = f.r * w, Y = kUp * h, Z = f.n * d;
    auto side = [&](unsigned bit, const Vec3& o, const Vec3& u, const Vec3& v, const Vec3& tint) {
        if (faces & bit) facing(m, o, c + o - u - v, c + o + u - v, c + o + u + v, c + o - u + v, tint);
    };
    side(Front, Z, X, Y, col);  side(Back, -Z, X, Y, col);
    side(Right, X, Z, Y, col);  side(Left, -X, Z, Y, col);
    side(Top, Y, X, Z, top ? *top : col);
    side(Bottom, -Y, X, Z, col);
}

void sheet(SimpleMeshData& m, const Frame& f, float x, float y, float z, float w, float h, const Vec3& col) {
    facing(m, f.n, f.at(x - w, y - h, z), f.at(x + w, y - h, z), f.at(x + w, y + h, z), f.at(x - w, y + h, z), col);
}
void mat(SimpleMeshData& m, const Frame& f, float x, float y, float z, float w, float d, const Vec3& col) {
    facing(m, kUp, f.at(x - w, y, z - d), f.at(x + w, y, z - d), f.at(x + w, y, z + d), f.at(x - w, y, z + d), col);
}
void cloth(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& drop, const Vec3& col) {
    const Vec3 n = normalizeSafe(cross(b - a, drop), Vec3(1, 0, 0)), lift = n * 0.004f;
    facing(m, n, a + lift, b + lift, b + drop + lift, a + drop + lift, col);
    facing(m, -n, a - lift, b - lift, b + drop - lift, a + drop - lift, col);
}

namespace {
void across(const Vec3& d, Vec3& x, Vec3& y) {
    x = normalizeSafe(cross(std::fabs(d.y) > 0.9f ? Vec3(1, 0, 0) : kUp, d), Vec3(1, 0, 0));
    y = cross(d, x);
}
}

void pipe(SimpleMeshData& m, const Vec3& a, const Vec3& b, float ra, float rb, const Vec3& col, int sides) {
    Vec3 x, y;
    across(normalizeSafe(b - a, kUp), x, y);
    for (int i = 0; i < sides; ++i) {
        const float s = TWO_PI * (float)i / (float)sides, e = TWO_PI * (float)(i + 1) / (float)sides;
        const Vec3 p = x * std::cos(s) + y * std::sin(s), q = x * std::cos(e) + y * std::sin(e);
        const size_t first = m.verts.size();
        facing(m, p + q, a + p * ra, a + q * ra, b + q * rb, b + p * rb, col);
        for (size_t v = first; v < m.verts.size(); ++v) {            // round to the light, few sides or not
            const Vec3 d = normalizeSafe(b - a, kUp), o = m.verts[v].pos - a, n = o - d * dot(o, d);
            m.verts[v].nrm = normalizeSafe(n, m.verts[v].nrm);
        }
    }
}
void disc(SimpleMeshData& m, const Vec3& c, const Vec3& axis, float r, const Vec3& col, int sides) {
    Vec3 x, y;
    across(axis, x, y);
    auto rim = [&](int i) { const float a = TWO_PI * (float)i / (float)sides; return c + (x * std::cos(a) + y * std::sin(a)) * r; };
    for (int i = 1; i + 1 < sides; ++i) tri(m, axis, rim(0), rim(i), rim(i + 1), col);
}

void ladder(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& out, const Vec3& col, float rung) {
    const Vec3 d = b - a, u = normalizeSafe(d, kUp), side = normalizeSafe(cross(u, out), Vec3(1, 0, 0)) * 0.21f;
    const Vec3 deep = out * 0.025f, wide = normalizeSafe(side, Vec3(1, 0, 0)) * 0.02f;
    for (float s : { -1.0f, 1.0f }) {
        // A flat bar: its face and its outer edge. The other two look at the wall.
        const Vec3 p = a + side * s, q = b + side * s, o = wide * s;
        facing(m, out, p - wide + deep, p + wide + deep, q + wide + deep, q - wide + deep, col);
        facing(m, o, p + o - deep, p + o + deep, q + o + deep, q + o - deep, col);
    }
    const int n = std::max(1, (int)(length(d) / rung));
    for (int i = 0; i < n; ++i) {
        const Vec3 c = a + d * (((float)i + 0.5f) / (float)n), t = u * 0.018f;
        facing(m, out, c - side - t, c + side - t, c + side + t, c - side + t, col);
    }
}

// =============================== lettering ===================================
namespace {
// Points on a grid 4 wide and 6 high, joined up; a space lifts the pen.
const char* strokesOf(char c) {
    static const char* const abc[26] = {
        "002640 1232", "000636453303 33413000", "46060040", "00062644422000", "46060040 0333", "460600 0333",
        "460600404323", "0006 4640 0343", "2026", "46400002", "0006 460340", "060040", "0006234640", "00064046",
        "0006464000", "0006464303", "0006464000 2240", "0006464303 2340", "460603434000", "0646 2620", "06004046",
        "062046", "0610233046", "0640 4600", "062346 2320", "06460040" };
    static const char* const digits[10] = {
        "0006464000", "152620", "064643030040", "06464000 0343", "060343 4640", "460603434000",
        "460600404303", "064620", "0006464000 0343", "430306464000" };
    if (c >= 'A' && c <= 'Z') return abc[c - 'A'];
    if (c >= '0' && c <= '9') return digits[c - '0'];
    if (c == '-') return "1333";
    if (c == '.') return "2021";
    if (c == '\'') return "2526";
    return "";
}
float advance(char c) { return c == ' ' ? 0.50f : c == 'I' || c == '.' || c == '\'' || c == '1' ? 0.52f : c == 'M' || c == 'W' ? 0.98f : 0.84f; }
}

float lettersWidth(const char* text, float height) {
    float w = 0.0f;
    for (const char* c = text; *c; ++c) w += advance(*c);
    return w * height;
}
float lettersFit(const char* text, float width, float most) {
    return std::min(most, width / std::max(lettersWidth(text, 1.0f), 0.01f));
}

void letters(SimpleMeshData& m, const Frame& f, float x, float y, float z, float height,
             const char* text, const Vec3& col, Letters look, float weight) {
    const float t = 0.5f * weight * height;
    float pen = -0.5f * lettersWidth(text, height);
    int layer = 0;
    for (const char* c = text; *c; ++c) {
        const float cell = advance(*c) * height;
        const float wide = (*c == 'M' || *c == 'W' ? 0.76f : 0.60f) * height - 2.0f * t;
        const float left = pen + 0.5f * (cell - wide);
        auto place = [&](const char* p) {
            return Vec3(left + wide * (float)(p[0] - '0') / 4.0f, t + (height - 2.0f * t) * (float)(p[1] - '0') / 6.0f, 0);
        };
        const char* s = strokesOf(*c);
        for (; s[0] && s[1]; ) {
            if (s[0] == ' ') { ++s; continue; }
            if (!s[2] || s[2] == ' ') { s += 2; continue; }
            const Vec3 a = place(s), b = place(s + 2), d = normalizeSafe(b - a, kUp);
            const Vec3 e(-d.y * t, d.x * t, 0), p = a - d * t, q = b + d * t;
            // Strokes meet at corners: a hair of depth between them keeps that still.
            const float lift = z + 0.003f * (float)(layer++ % 3);
            auto on = [&](const Vec3& v, float depth) { return f.at(x - v.x, y + v.y, depth); };
            facing(m, f.n, on(p - e, lift), on(q - e, lift), on(q + e, lift), on(p + e, lift), col);
            if (look == Letters::Both)
                facing(m, -f.n, on(p - e, lift - 0.02f), on(q - e, lift - 0.02f), on(q + e, lift - 0.02f), on(p + e, lift - 0.02f), col * 0.5f);
            s += 2;
        }
        pen += cell;
    }
}

// ================================ windows ====================================
Bays baysOf(const Tier& t, int side) {
    const CityFacade& b = t.facade;
    const bool tower = b.kind == CityFacade::Tower, campus = b.kind == CityFacade::Campus;
    const Vec3 across = cross(kUp, b.out);
    const Vec3 n = side == 0 ? b.out : side == 1 ? -b.out : side == 2 ? across : -across, right = cross(kUp, n);
    Bays y;
    const float height = 2.0f * b.half.y;
    y.base = b.upper ? 0.0f : tower ? 4.1f : campus ? 3.55f : 3.20f;
    y.floors = std::max(1, (int)std::round((height - y.base) / (tower ? 3.40f : campus ? 3.46f : 2.73f)));
    y.step = (height - y.base) / (float)y.floors;
    y.h = y.step * (tower ? .39f : .312f);
    y.across = std::fabs(dot(b.half, right));
    y.edge = tower ? .36f : .48f;
    const float bay = tower ? 2.25f : campus ? 2.50f : side >= 2 ? 2.82f : 2.08f;
    y.cols = std::max(2, (int)std::round((y.across - y.edge) * 2.0f / bay));
    y.dx = (y.across - y.edge) * 2.0f / (float)y.cols;
    y.w = tower ? y.dx * ((b.variant & 1) ? .43f : .376f) : std::min(y.dx * .335f, .57f + .044f * (float)(b.variant % 3));
    if (side == 0 && b.kind == CityFacade::Brownstone && b.detail && b.variant % 2 == 1)
        y.balcony = y.across * .42f * (right.x + right.z);
    return y;
}
float Bays::pierBy(float want) const {
    float best = 0.0f, d = 1e9f;
    for (int i = 0; i <= cols; ++i) {
        const float p = pier(i);
        if (std::fabs(p - balcony) < 1.45f) continue;
        if (std::fabs(p - want) < d) { d = std::fabs(p - want); best = p; }
    }
    return best;
}

// ================================ the town ===================================
namespace {
constexpr float kX0 = -720.0f, kZ0 = -1040.0f, kCell = 30.0f;
constexpr int   kNx = 50, kNz = 70;
int cellX(float x) { return std::max(0, std::min(kNx - 1, (int)std::floor((x - kX0) / kCell))); }
int cellZ(float z) { return std::max(0, std::min(kNz - 1, (int)std::floor((z - kZ0) / kCell))); }
}

template <class F> void Town::each(const Vec3& lo, const Vec3& hi, F&& f) const {
    for (int i = cellX(lo.x); i <= cellX(hi.x); ++i)
        for (int k = cellZ(lo.z); k <= cellZ(hi.z); ++k)
            for (int b : m_grid[(size_t)(k * kNx + i)]) {
                const Box& x = m_boxes[(size_t)b];
                if (x.lo.x < hi.x && x.hi.x > lo.x && x.lo.y < hi.y && x.hi.y > lo.y && x.lo.z < hi.z && x.hi.z > lo.z) f(x);
            }
}

Town::Town(const NewYork& city) : m_grid((size_t)(kNx * kNz)) {
    const std::vector<NyBlock>& blocks = city.blocks();
    for (size_t i = 0; i < blocks.size(); ++i) {
        const NyBlock& b = blocks[i];
        if (b.zone == NyZone::Park || b.zone == NyZone::Shore || b.zone == NyZone::Landmark) continue;
        size_t nextFacade = 0;
        for (const NyBox& x : b.boxes) {
            // Pavings and lawns are boxes too. Nothing can be inside those.
            if (!x.drawn || x.half.y < 0.05f) continue;
            const bool body = nextFacade < b.facades.size() && lengthSq(b.facades[nextFacade].center - x.center) < 1e-6f;
            const Vec3 h = x.round ? Vec3(x.half.x * 1.12f, x.half.y + 0.6f, x.half.z * 1.12f) : x.half;
            const Vec3 up = x.round ? Vec3(0, 0.6f, 0) : Vec3();
            // Over a shop (NewYork::shopLots) the house starts at the shop's ceiling:
            // to this file it is a house like any other, with somebody else's front.
            const bool shop = body && b.facades[nextFacade].upper && x.center.y - x.half.y < 5.0f;
            m_boxes.push_back({ x.center - h + up, x.center + h + up, body, x.round });
            if (shop) m_boxes.back().lo.y = 0.0f;
            const Box& kept = m_boxes.back();
            for (int gx = cellX(kept.lo.x); gx <= cellX(kept.hi.x); ++gx)
                for (int gz = cellZ(kept.lo.z); gz <= cellZ(kept.hi.z); ++gz) m_grid[(size_t)(gz * kNx + gx)].push_back((int)m_boxes.size() - 1);
            if (!body) continue;
            const CityFacade& f = b.facades[nextFacade++];
            if (!f.upper || shop) {
                House h2;
                h2.shop = shop;
                h2.block = (int)i;
                h2.zone = b.zone;
                h2.out = f.out;
                h2.glass = x.skin == NySkin::Metal;
                h2.seed = (uint32_t)(int)std::lround(f.center.x * 13.0f) * 73856093u ^
                          (uint32_t)(int)std::lround(f.center.z * 11.0f) * 19349663u ^ (uint32_t)f.variant * 83492791u;
                // The ends of a brownstone block are tenements: fillBlock says so.
                h2.kind = f.kind == CityFacade::Campus ? Kind::Warehouse
                        : f.kind == CityFacade::Tower ? Kind::Midrise
                        : b.zone == NyZone::Strip ? Kind::Strip
                        : b.zone == NyZone::Brownstone && f.out.x == 0.0f ? Kind::Brownstone : Kind::Tenement;
                m_houses.push_back(h2);
            }
            House& h3 = m_houses.back();
            h3.tiers.push_back({ x.center - x.half, x.center + x.half, x.tint, x.skin, f });
            if (shop) h3.tiers.back().lo.y = 0.0f;
            // Only a tower steps back this low.
            if (f.upper && !shop && h3.tiers.front().hi.y < 30.0f) h3.kind = Kind::Tower;
        }
    }
    for (House& h : m_houses) {
        const Tier& t = h.top();
        each(Vec3(t.lo.x + .5f, t.hi.y + 0.9f, t.lo.z + .5f), Vec3(t.hi.x - .5f, t.hi.y + 20.0f, t.hi.z - .5f),
             [&](const Box& b) { if (!b.body) h.above = std::max(h.above, b.hi.y - t.hi.y); });
    }
}

bool Town::roadway(float x, float z) {
    if (std::fabs(z) < 967.0f)
        for (float a : ny::kAvenueX) if (std::fabs(x - a) < 7.2f) return true;
    if (x < ny::kAvenueX[0] - 7.2f || x > 672.0f) return false;
    const bool east = x > ny::kAvenueX[5] + 7.2f;                // only five streets go on to the river
    if (x > ny::kParkX0 - 6.0f && x < ny::kParkX1 + 6.0f && z > ny::kParkZ0 && z < ny::kParkZ1) return false;
    for (int k = 0; k < ny::kStreets; ++k)
        if (k != ny::kCross && (!east || k == 0 || k == 3 || k == 10 || k == 18 || k == 24) && std::fabs(z - ny::streetZ(k)) < (ny::wideStreet(k) ? 7.0f : 4.6f)) return true;
    return false;
}

bool Town::clear(const Vec3& lo, const Vec3& hi) const {
    bool ok = true;
    each(lo, hi, [&](const Box&) { ok = false; });
    return ok;
}
void Town::boxesIn(const Vec3& lo, const Vec3& hi, std::vector<Box>& out) const {
    out.clear();
    each(lo, hi, [&](const Box& b) {
        for (const Box& o : out) if (lengthSq(o.lo - b.lo) + lengthSq(o.hi - b.hi) < 1e-8f) return;
        out.push_back(b);
    });
}

float Town::beside(const Side& s, float s0, float s1) const {
    const Vec3 a = s.f.at(s0, 0, 0.05f), b = s.f.at(s1, 0, 1.3f);
    float top = 0.0f;
    each(Vec3(std::min(a.x, b.x), 0.5f, std::min(a.z, b.z)), Vec3(std::max(a.x, b.x), 500.0f, std::max(a.z, b.z)),
         [&](const Box& x) { if (x.body) top = std::max(top, x.hi.y); });
    return top;
}

Side Town::side(const House& h, size_t tier, int i) const {
    const Tier& t = h.tiers[tier];
    const Vec3 s = cross(kUp, h.out), n = i == 0 ? h.out : i == 1 ? -h.out : i == 2 ? s : -s;
    const Vec3 half = (t.hi - t.lo) * 0.5f, c = (t.hi + t.lo) * 0.5f;
    Side w{ Frame(Vec3(c.x, t.lo.y, c.z) + n * std::fabs(dot(half, n)), n), 0, t.hi.y - t.lo.y, false, false };
    w.half = std::fabs(dot(half, w.f.r));
    w.blind = (t.facade.faces & (1 << i)) == 0;
    // A road just past the pavement, and nobody else's house in between.
    for (float d = 2.0f; d <= 12.0f && !w.street; d += 1.0f) {
        const Vec3 p = w.f.at(0, 0, d);
        w.street = roadway(p.x, p.z);
    }
    if (w.street) w.street = beside(w, -w.half + 0.3f, w.half - 0.3f) < 1.0f;
    return w;
}

// ================================= a roof ====================================
bool Plan::open(float ax, float az, float bx, float bz) const {
    if (ax < x0 || az < z0 || bx > x1 || bz > z1) return false;
    for (const Rect& r : m_used) if (ax < r.x1 && bx > r.x0 && az < r.z1 && bz > r.z0) return false;
    return true;
}
bool Plan::find(Dice& g, float hx, float hz, Vec3& at) {
    if (x1 - x0 < 2 * hx || z1 - z0 < 2 * hz) return false;
    for (int i = 0; i < 16; ++i) {
        at = Vec3(g.in(x0 + hx, x1 - hx), y, g.in(z0 + hz, z1 - hz));
        if (!open(at.x - hx, at.z - hz, at.x + hx, at.z + hz)) continue;
        take(at.x - hx - 0.15f, at.z - hz - 0.15f, at.x + hx + 0.15f, at.z + hz + 0.15f);
        return true;
    }
    return false;
}
bool Plan::edge(Dice& g, const Vec3& n, float half, float deep, Vec3& at) {
    const bool ew = n.x != 0.0f;
    const float a0 = (ew ? z0 : x0) + half, a1 = (ew ? z1 : x1) - half;
    if (a1 < a0 || (ew ? x1 - x0 : z1 - z0) < deep) return false;
    const float line = ew ? (n.x > 0 ? x1 : x0) : (n.z > 0 ? z1 : z0), in = (n.x + n.z) * -0.5f * deep;
    for (int i = 0; i < 12; ++i) {
        const float s = i == 0 ? 0.5f * (a0 + a1) + g.in(-.2f, .2f) * (a1 - a0) : g.in(a0, a1);
        at = ew ? Vec3(line + in, y, s) : Vec3(s, y, line + in);
        const float hx = ew ? 0.5f * deep : half, hz = ew ? half : 0.5f * deep;
        const float e = 0.001f;                                   // the edge itself counts as inside
        if (!open(at.x - hx + e, at.z - hz + e, at.x + hx - e, at.z + hz - e)) continue;
        take(at.x - hx, at.z - hz, at.x + hx, at.z + hz);
        return true;
    }
    return false;
}

Plan roofPlan(const Town& town, const House& h) {
    const Tier& t = h.top();
    Plan p(t.lo.x + 0.30f, t.lo.z + 0.30f, t.hi.x - 0.30f, t.hi.z - 0.30f, t.hi.y);
    std::vector<Town::Box> in;
    // Over the parapet's foot and inside its line: only what stands on the roof.
    town.boxesIn(Vec3(p.x0, p.y + 0.1f, p.z0), Vec3(p.x1, p.y + 20.0f, p.z1), in);
    for (const Town::Box& b : in) if (!b.body) p.take(b.lo.x - 0.2f, b.lo.z - 0.2f, b.hi.x + 0.2f, b.hi.z + 0.2f);
    // Where a taller neighbour looks out over this roof, his windows keep their light.
    for (int i = 0; i < 4; ++i) {
        const Side s = town.side(h, h.tiers.size() - 1, i);
        if (town.beside(s, -s.half + .1f, s.half - .1f) < p.y + 0.9f) continue;
        const Vec3 a = s.f.at(-s.half, 0, -0.85f), b = s.f.at(s.half, 0, 0);
        p.take(std::min(a.x, b.x), std::min(a.z, b.z), std::max(a.x, b.x), std::max(a.z, b.z));
    }
    return p;
}

} // namespace nyhouse
} // namespace pm
