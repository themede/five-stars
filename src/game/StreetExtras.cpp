// What the wardrobe has not got: a sari, a kurta, an abaya, the skirt of a dress, a
// headscarf, a turban, a cook's hat, an apron, a stethoscope. Each is laid over what
// the person has on already: the distance is measured there and then, round the trunk,
// the arms and the head, so nothing here knows the body it is for.
//
// Angles round a body: 0 ahead, + to +x. Metres, in the bind pose, before the build.
#include "StreetPeople.h"
#include "../anim/Hands.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace pm {
namespace street {
using namespace tfolk;

namespace {

float bell(float x, float w) { x /= w; return std::exp(-x * x); }
float rise(float a, float b, float x) { const float t = saturate((x - a) / (b - a)); return t * t * (3 - 2 * t); }
float lot(uint32_t a, uint32_t b) { uint32_t h = a * 2654435761u ^ (b + 0x9E3779B9u) * 2246822519u; h ^= h >> 15; h *= 3266489917u; h ^= h >> 13; return (h & 0xFFFF) / 65535.f; }
int  shut(float v) { v = clampf(v, 0.f, 1.f); return (int)std::lround(255 * (v <= .0031308f ? v * 12.92f : 1.055f * std::pow(v, 1 / 2.4f) - .055f)); }
uint32_t toHex(const Vec3& c) { return (uint32_t)shut(c.x) << 16 | (uint32_t)shut(c.y) << 8 | (uint32_t)shut(c.z); }
const Vec3 kGold(.58f, .40f, .10f), kBlack(.012f, .012f, .014f);

// ---- how far out something reaches, round an axis -------------------------------------------
class Reach {
public:
    Reach() = default;
    Reach(float from, float to, float step, int around) : m_y0(from), m_dy(step), m_ny((int)std::ceil((to - from) / step) + 1), m_na(around), m_r((size_t)(m_ny * around), 0.f), m_v((size_t)(m_ny * around), -1) {}
    void put(float a, float y, float r, int vertex) {
        const int k = (int)std::lround((y - m_y0) / m_dy); if (k < 0 || k >= m_ny) return;
        const size_t at = (size_t)(k * m_na + turn((int)std::lround(a / TWO_PI * m_na))); if (r > m_r[at]) { m_r[at] = r; m_v[at] = vertex; }
    }
    // Gaps are closed from both sides; an empty row takes the nearest that is not.
    void fill() {
        std::vector<char> any((size_t)m_ny, 0);
        for (int k = 0; k < m_ny; ++k) {
            float* r = &m_r[(size_t)(k * m_na)]; int* v = &m_v[(size_t)(k * m_na)]; int n = 0; for (int c = 0; c < m_na; ++c) n += r[c] > 0;
            if (n == 0 || n < m_na / 6) continue;
            any[(size_t)k] = 1; if (n == m_na) continue;
            const std::vector<float> was(r, r + m_na); const std::vector<int> wv(v, v + m_na);
            for (int c = 0; c < m_na; ++c) if (was[(size_t)c] <= 0) {
                int a = 1, b = 1; while (was[(size_t)turn(c - a)] <= 0) ++a; while (was[(size_t)turn(c + b)] <= 0) ++b;
                r[c] = lerpf(was[(size_t)turn(c - a)], was[(size_t)turn(c + b)], (float)a / (float)(a + b)); v[c] = wv[(size_t)turn(a < b ? c - a : c + b)];
            }
        }
        for (int k = 0; k < m_ny; ++k) if (!any[(size_t)k]) for (int d = 1; d < m_ny; ++d) {
            const int o = k + d < m_ny && any[(size_t)(k + d)] ? k + d : k - d >= 0 && any[(size_t)(k - d)] ? k - d : -1; if (o < 0) continue;
            for (int c = 0; c < m_na; ++c) { m_r[(size_t)(k * m_na + c)] = m_r[(size_t)(o * m_na + c)]; m_v[(size_t)(k * m_na + c)] = m_v[(size_t)(o * m_na + c)]; }
            break;
        }
    }
    float operator()(float a, float y) const {
        if (m_r.empty()) return 0;
        const float u = a / TWO_PI * m_na, v = clampf((y - m_y0) / m_dy, 0.f, (float)(m_ny - 1)); const int c = (int)std::floor(u), k = std::min((int)v, std::max(m_ny - 2, 0)); const float fu = u - c, fv = v - k;
        auto g = [&](int kk, int cc) { return m_r[(size_t)(std::min(kk, m_ny - 1) * m_na + turn(cc))]; };
        return lerpf(lerpf(g(k, c), g(k, c + 1), fu), lerpf(g(k + 1, c), g(k + 1, c + 1), fu), fv);
    }
    // Cloth does not go into a hollow narrower than `wide` radians: both its edges hold it.
    float taut(float a, float y, float wide) const {
        float r = (*this)(a, y); const int n = std::max(1, (int)(wide / TWO_PI * m_na)), step = std::max(1, n / 8);
        for (int k = step; k <= n; k += step) { const float d = TWO_PI * k / m_na; r = std::max(r, std::max((*this)(a - d, y), (*this)(a + d, y)) * std::cos(d)); }
        return r;
    }
    int vertex(float a, float y) const { if (m_v.empty()) return -1; const int k = std::max(0, std::min(m_ny - 1, (int)std::lround((y - m_y0) / m_dy))); return m_v[(size_t)(k * m_na + turn((int)std::lround(a / TWO_PI * m_na)))]; }
private:
    int turn(int c) const { return ((c % m_na) + m_na) % m_na; }
    float m_y0 = 0, m_dy = 1; int m_ny = 0, m_na = 1; std::vector<float> m_r; std::vector<int> m_v;
};

struct Spot { float a, y; };
float spline(float a, float b, float c, float d, float t) { return .5f * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t * t * t); }
struct Ring { float y, grow, add, pleat = 0, front = 0; };        // of a hat: height over the crown; the head times and plus

// ---- the sewing room --------------------------------------------------------------------------
class Atelier {
public:
    Atelier(const HumanRig& rig, const Who& w, int level, Level& out, ClothMats& mats, int first)
        : m_rig(rig), m_w(w), m_o(w.wear), m_out(out), m_mats(mats), m_first(first), m_next(first), m_fine(level <= 1), m_on(dressFor(w)) {
        // The garments lie in the order in which they were fitted: from the inside out.
        std::sort(m_on.begin(), m_on.end(), [](const Piece& a, const Piece& b) { return wearItem(a.item).rank < wearItem(b.item).rank; }); measure();
    }
    void work() { tailor(); retouch(); straps(); uniforms(); dress(); aprons(); neckwear(); headgear(); bags(); }

private:
    struct Under { Vec3 p; const uint8_t *bone, *weight; int group; bool arm; int side; };      // group: the garment, 100 skin, 101 head
    struct Grid {
        int rows, cols; std::vector<Vec3> p, mid; std::vector<TfHold> h; std::vector<float> u, v, ao, edge;
        Grid(int r, int c) : rows(r), cols(c), p((size_t)(r * c)), mid((size_t)r), h((size_t)(r * c)), u((size_t)(r * c)), v((size_t)(r * c)), ao((size_t)(r * c), 1.f), edge((size_t)(r * c), 1.f) {}
        size_t id(int r, int c) const { return (size_t)(r * cols + c); }
    };
    struct Robe { float top = 1.1f, hem = .5f; TfCurve ease; float fold = .012f; int folds = 7; float foldFrom = .95f, keep = .10f, band = 0; int cloth = 0, trim = 0; };

    void  measure();
    void  scan(Reach& to, const std::function<bool(const Under&)>& who, const std::function<bool(const Vec3&, float&, float&, float&)>& where);
    int   garment(WearSlot s) const { for (size_t k = 0; k < m_on.size(); ++k) if (wearItem(m_on[k].item).slot == s) return (int)k; return -1; }
    int   mat(int fabric, const Vec3& a, const Vec3& b, const Vec3& c, int pattern = PAT_NONE, float scale = 1, float metal = 0, float rough = 1);
    int   mat(int fabric, const Vec3& a) { return mat(fabric, a, a, a); }
    int   metal(const Vec3& a, float rough = 1) { return mat(FAB_METAL, a, a, a, PAT_NONE, 1, 1, rough); }
    void  recloth(int group, int from) { if (group >= 0 && group * 6 + 5 < kMats) for (int k = 0; k < 6; ++k) if (k != 4) m_mats.m[group * 6 + k] = m_mats.m[from]; }   // 4 are its buttons

    TfHold holdOf(int vertex) const;
    TfHold holdNear(const Vec3& p) const;
    TfHold skirtHold(float x, float y) const;
    Vec3  at(const Reach& r, float a, float y, float lift = 0) const { const float d = r(a, y) + lift; return Vec3(std::sin(a) * d, y, m_cz + std::cos(a) * d); }
    Vec3  settle(Vec3 p, float lift, Vec3* normal = nullptr) const;           // onto what is outermost on the trunk
    float angleAt(float x, float y) const { float a = 0; for (int k = 0; k < 6; ++k) a = std::asin(clampf(x / std::max(m_outer(a, y), .02f), -.98f, .98f)); return a; }
    float roof(float x, float z) const;
    Vec3  front(float x, float y, bool back = false) const { const float a = angleAt(std::fabs(x), y); return at(m_outer, (x < 0 ? -1 : 1) * (back ? PI - a : a), y); }      // by the distance from the middle
    Vec3  above(float x, float z) const { const float h = roof(x, z); return Vec3(x, (h > 0 ? h : 1.45f) + .006f, z); }
    std::vector<Vec3> round(float side, float x, std::initializer_list<std::pair<float, float>> down) const {      // from the nape over the shoulder and down the front
        std::vector<Vec3> p{ at(m_outer, PI, 1.490f), front(side * .045f, 1.488f, true), above(side * x, -.030f), above(side * (x + .004f), .010f) }; for (const auto& d : down) p.push_back(front(side * d.first, d.second)); return p; }
    float ringAt(float a, float y) const { const Vec3 e = at(m_outer, a, std::min(m_top - .058f, y)); return std::sqrt(sq(e.x) + sq(e.z - m_skull.z)); }
    Vec3  joint(int side, float y) const;

    void sew(const Grid& g, bool wrap, int cloth, int style = 0, int cut = -1, int cloth2 = 0, float wrinkle = .25f);
    void robe(const Robe& r);
    void sleeve(int side, float cuff, float top, const TfCurve& ease, int cloth, float band, int trim);
    void ribbon(const std::vector<Spot>& path, const TfCurve& wide, float lift, int cloth, float from = -1, float to = 1, float ripple = 0, float thick = .0015f);
    void lay(const std::vector<Vec3>& path, const TfCurve& wide, float lift, int cloth, float from = -1, float to = 1, float ripple = 0, float thick = .0015f);      // the same, by points in space
    void belt(float y, float wide, float lift, int cloth) { std::vector<Spot> r; for (int k = 0; k <= 12; ++k) r.push_back({ PI + TWO_PI * k / 12, y }); ribbon(r, TfCurve{ { 0, wide }, { 1, wide } }, lift, cloth); }
    void patch(float x, float y, float w, float h, float lift, int cloth, float point = 0, int style = 4, bool back = false);
    void ball(const Vec3& c, const Vec3& r, int cloth, const TfHold& h, float box = 2, float yaw = 0);
    void tube(const std::vector<Vec3>& line, float rx, float ry, int cloth, const std::vector<TfHold>& h);
    void hat(const std::vector<Ring>& rings, int cloth, float back, int pleats = 0, int style = 0);
    void hatRound(float y, float tall, float lift, float from, float to, int cloth);
    void brim(float y, float from, float to, const std::function<float(float)>& out, const std::function<float(float)>& drop, int cloth);
    void veil(float lift, float half, float wide, float forward, bool cape, int cloth);
    void turban(int cloth, int cloth2);

    void tailor(); void straps(); void retouch(); void dress(); void sari(); void headgear(); void neckwear(); void aprons(); void uniforms(); void bags();

    const HumanRig& m_rig; const Who& m_w; const TfOutfit& m_o; Level& m_out; ClothMats& m_mats; int m_first, m_next; bool m_fine; std::vector<Piece> m_on;
    std::vector<Under> m_v; std::vector<uint32_t> m_i; std::vector<uint8_t> m_hold;
    Reach m_inner, m_outer, m_coat, m_arm[2], m_sleeve[2], m_head; std::vector<float> m_roof; static constexpr int kRoof = 44; static constexpr float kCell = .012f;
    float m_cz = -.005f, m_coatHem = 9, m_top = 1.805f, m_hairy = 0; Vec3 m_skull; bool m_flip = false;
};

// ---- measuring -----------------------------------------------------------------------------------
void Atelier::scan(Reach& to, const std::function<bool(const Under&)>& who, const std::function<bool(const Vec3&, float&, float&, float&)>& where) {
    std::vector<char> ok(m_v.size()); for (size_t k = 0; k < m_v.size(); ++k) ok[k] = who(m_v[k]);
    for (size_t t = 0; t + 2 < m_i.size(); t += 3) {
        const uint32_t i0 = m_i[t], i1 = m_i[t + 1], i2 = m_i[t + 2]; if (!ok[i0] || !ok[i1] || !ok[i2]) continue;
        const Vec3 A = m_v[i0].p, B = m_v[i1].p, C = m_v[i2].p; const int n = std::min(12, 1 + (int)(std::sqrt(std::max(lengthSq(B - A), std::max(lengthSq(C - A), lengthSq(C - B)))) / .008f));
        for (int i = 0; i <= n; ++i) for (int k = 0; i + k <= n; ++k) {
            const float b = (float)i / n, c = (float)k / n; float a, y, r; if (where(A * (1 - b - c) + B * b + C * c, a, y, r)) to.put(a, y, r, (int)(b > .5f ? i1 : c > .5f ? i2 : i0));
        }
    }
    to.fill();
}

Vec3 Atelier::joint(int s, float y) const {
    const Vec3 a = m_rig.skel.bindWorldPos[(size_t)m_rig.upperarm[s]], b = m_rig.skel.bindWorldPos[(size_t)m_rig.lowerarm[s]], c = m_rig.skel.bindWorldPos[(size_t)m_rig.hand[s]];
    return y > b.y ? lerp(b, a, std::min((y - b.y) / (a.y - b.y), 1.f)) : lerp(c, b, (y - c.y) / (b.y - c.y));
}

void Atelier::measure() {
    // Bones and weights are copied: what is sewn goes into the same vectors.
    const size_t all = m_out.cloth.size() + m_out.skin.size() + m_out.head.size(); m_v.clear(); m_v.reserve(all); m_hold.assign(all * 8, 0);
    auto put = [&](const Vec3& p, const uint8_t bone[4], const uint8_t weight[4], int group) {
        uint8_t* at_ = &m_hold[m_v.size() * 8]; memcpy(at_, bone, 4); memcpy(at_ + 4, weight, 4); int arm = 0;
        for (int k = 0; k < 4; ++k) { const int b = rigBone(bone[k]); for (int s = 0; s < 2; ++s) if (b == m_rig.upperarm[s] || b == m_rig.lowerarm[s] || b == m_rig.hand[s] || b == m_rig.handEnd[s]) arm += weight[k]; }
        m_v.push_back({ p, at_, at_ + 4, group, arm > 127 && std::fabs(p.x) > .115f, p.x > 0 ? 1 : 0 });
    };
    for (const WardVertex& v : m_out.cloth) put(Vec3(v.pos[0], v.pos[1], v.pos[2]), v.bone, v.weight, v.kind[0] / 6);
    m_i = m_out.clothIdx;
    { const uint32_t b = (uint32_t)m_v.size(); for (const SkinVertex& v : m_out.skin) put(v.pos, v.bone, v.weight, 100); for (uint32_t i : m_out.skinIdx) m_i.push_back(b + i); }
    { const uint32_t b = (uint32_t)m_v.size(); for (const SkinVertex& v : m_out.head) put(v.pos, v.bone, v.weight, v.pos.y > 1.56f ? 101 : 100); for (uint32_t i : m_out.headIdx) m_i.push_back(b + i); }
    // Which way round a triangle looks outwards is taken from the garments.
    float way = 0; for (size_t t = 0; t + 2 < m_out.clothIdx.size(); t += 33) {
        const WardVertex &a = m_out.cloth[m_out.clothIdx[t]], &b = m_out.cloth[m_out.clothIdx[t + 1]], &c = m_out.cloth[m_out.clothIdx[t + 2]]; if (a.kind[2]) continue;
        const Vec3 p(a.pos[0], a.pos[1], a.pos[2]); way += dot(normalizeSafe(cross(Vec3(b.pos[0], b.pos[1], b.pos[2]) - p, Vec3(c.pos[0], c.pos[1], c.pos[2]) - p), Vec3(0, 0, 0)), Vec3((float)a.nrm[0], (float)a.nrm[1], (float)a.nrm[2]));
    }
    m_flip = way < 0;

    const int coat = garment(WS_OUTER), bag = garment(WS_BAG), neck = garment(WS_NECK), hat_ = garment(WS_HEAD), eyes = garment(WS_EYES), hands = garment(WS_HANDS), wrist = garment(WS_WRIST);
    auto loose = [=](int g) { return g == bag || g == neck || g == hat_ || g == eyes || g == hands || g == wrist; };
    const float cz = m_cz; auto round = [cz](const Vec3& p, float& a, float& y, float& r) { const float z = p.z - cz; a = std::atan2(p.x, z); y = p.y; r = std::sqrt(p.x * p.x + z * z); return true; };
    m_inner = Reach(0, 1.80f, .012f, 96); m_outer = m_inner;
    scan(m_inner, [&](const Under& u) { return !u.arm && u.group != coat && !loose(u.group); }, round);
    scan(m_outer, [&](const Under& u) { return !u.arm && !loose(u.group); }, round);
    m_coatHem = 9; if (coat >= 0) {
        for (const Under& u : m_v) if (u.group == coat && !u.arm) m_coatHem = std::min(m_coatHem, u.p.y);
        m_coat = Reach(0, 1.60f, .012f, 96); scan(m_coat, [&](const Under& u) { return !u.arm && u.group == coat; }, round);
    }
    for (int s = 0; s < 2; ++s) {
        auto limb = [this, s](const Vec3& p, float& a, float& y, float& r) { const Vec3 c = joint(s, p.y); const float x = p.x - c.x, z = p.z - c.z; a = std::atan2(x, z); y = p.y; r = std::sqrt(x * x + z * z); return r < .16f; };
        m_sleeve[s] = Reach(.70f, 1.50f, .014f, 40); if (coat >= 0) scan(m_sleeve[s], [&](const Under& u) { return u.arm && u.side == s && u.group != coat && !loose(u.group); }, limb);
        m_arm[s] = Reach(.70f, 1.50f, .014f, 40);
        scan(m_arm[s], [&](const Under& u) { return u.arm && u.side == s && !loose(u.group); }, [this, s](const Vec3& p, float& a, float& y, float& r) { const Vec3 c = joint(s, p.y); const float x = p.x - c.x, z = p.z - c.z; a = std::atan2(x, z); y = p.y; r = std::sqrt(x * x + z * z); return r < .16f; });
    }
    // The head, as a ball: angle and elevation.
    float z0 = 9, z1 = -9, top = 0; for (const Under& u : m_v) if (u.group == 101) { top = std::max(top, u.p.y); if (std::fabs(u.p.y - 1.72f) < .03f) { z0 = std::min(z0, u.p.z); z1 = std::max(z1, u.p.z); } }
    const bool blind = z0 > z1; m_skull = Vec3(0, 1.70f, blind ? 0.f : (z0 + z1) * .5f); if (!blind) m_top = top;
    m_head = Reach(-1.2f, HALF_PI, .06f, 72); const Vec3 c = m_skull;
    if (blind) { for (int k = 0; k < 47; ++k) for (int i = 0; i < 72; ++i) { const float e = -1.2f + .06f * k, a = TWO_PI * i / 72; const Vec3 d(std::sin(a) * std::cos(e), std::sin(e), std::cos(a) * std::cos(e)); m_head.put(a, e, 1 / std::sqrt(sq(d.x / .078f) + sq(d.y / .105f) + sq(d.z / .098f)), 0); } m_head.fill(); }
    else scan(m_head, [](const Under& u) { return u.group == 101; }, [c](const Vec3& p, float& a, float& y, float& r) { const Vec3 d = p - c; r = length(d); a = std::atan2(d.x, d.z); y = std::asin(clampf(d.y / std::max(r, 1e-4f), -1.f, 1.f)); return true; });
    // From above, for what lies on the shoulders.
    m_roof.assign((size_t)(kRoof * kRoof), 0.f);
    for (size_t t = 0; t + 2 < m_i.size(); t += 3) {
        const Under &A = m_v[m_i[t]], &B = m_v[m_i[t + 1]], &C = m_v[m_i[t + 2]]; if (A.group == 101 || loose(A.group) || A.p.y < 1.30f || A.p.y > 1.56f) continue;
        for (int i = 0; i <= 4; ++i) for (int k = 0; i + k <= 4; ++k) { const Vec3 p = A.p * (1 - (i + k) * .25f) + B.p * (i * .25f) + C.p * (k * .25f); const int x = (int)std::lround(p.x / kCell) + kRoof / 2, z = (int)std::lround(p.z / kCell) + kRoof / 2; if (x >= 0 && z >= 0 && x < kRoof && z < kRoof) { float& h = m_roof[(size_t)(z * kRoof + x)]; h = std::max(h, p.y); } }
    }
    switch (m_w.person.hair) { case TfHairdo::Bald: case TfHairdo::Buzz: m_hairy = .003f; break; case TfHairdo::Afro: case TfHairdo::Curly: case TfHairdo::Locs: m_hairy = .018f; break; default: m_hairy = .011f; break; }
    if (hidesHair(m_w)) m_hairy = 0;
}

float Atelier::roof(float x, float z) const {
    const float u = x / kCell + kRoof / 2, v = z / kCell + kRoof / 2; const int i = (int)std::floor(u), k = (int)std::floor(v); float s = 0, w = 0;
    for (int a = 0; a < 2; ++a) for (int b = 0; b < 2; ++b) { const int ii = i + a, kk = k + b; if (ii < 0 || kk < 0 || ii >= kRoof || kk >= kRoof) continue; const float h = m_roof[(size_t)(kk * kRoof + ii)], q = (a ? u - i : 1 - u + i) * (b ? v - k : 1 - v + k); if (h > 0) { s += h * q; w += q; } }
    return w > .2f ? s / w : 0.f;
}

// ---- weights ---------------------------------------------------------------------------------------
TfHold Atelier::holdOf(int vertex) const {
    if (vertex < 0 || vertex >= (int)m_v.size()) return TfHold::on(m_rig.chest);
    const Under& u = m_v[(size_t)vertex]; TfHold h; for (int k = 0; k < 4; ++k) h.add(rigBone(u.bone[k]), u.weight[k] / 255.f); return h.even();
}
TfHold Atelier::holdNear(const Vec3& p) const {
    float best = 1e9f; int at_ = -1; for (size_t k = 0; k < m_v.size(); ++k) { if (m_v[k].arm || m_v[k].group == 101) continue; const float d = lengthSq(m_v[k].p - p); if (d < best) { best = d; at_ = (int)k; } }
    return holdOf(at_);
}
TfHold Atelier::skirtHold(float x, float y) const {
    // From the hips down cloth goes with the legs: each side with its own, the middle with both.
    const float with = rise(1.00f, .84f, y), right = rise(-.10f, .10f, x), shin = rise(.56f, .42f, y) * .85f; TfHold h; h.add(m_rig.pelvis, 1 - with);
    for (int i = 0; i < 2; ++i) { const float s = with * (i ? right : 1 - right); h.add(m_rig.thigh[i], s * (1 - shin)); h.add(m_rig.calf[i], s * shin); }
    return h.even();
}

// ---- cloth -------------------------------------------------------------------------------------------
int Atelier::mat(int fabric, const Vec3& a, const Vec3& b, const Vec3& c, int pattern, float scale, float metal_, float rough) {
    WearItem it = wearItem(0); for (int k = 0; k < 6; ++k) it.m[k] = WearMat{ (uint8_t)fabric, (uint8_t)pattern, scale, 0, 1, 2, metal_, rough };
    const uint32_t rgb[6] = { toHex(a), toHex(b), toHex(c), 0, 0, 0 }; WearMatCB m[6]; memset(m, 0, sizeof(m)); wearMaterials(it, rgb, m);
    for (int k = m_first; k < m_next; ++k) if (!memcmp(&m_mats.m[k], &m[0], sizeof(WearMatCB))) return k;
    if (m_next >= kMats) return kMats - 1;
    m_mats.m[m_next] = m[0]; return m_next++;
}

void Atelier::sew(const Grid& g, bool wrap, int cloth, int style, int cut, int cloth2, float wrinkle) {
    const int R = g.rows, C = g.cols; std::vector<Vec3> n((size_t)(R * C)), t((size_t)(R * C)); float out = 0;
    for (int r = 0; r < R; ++r) for (int c = 0; c < C; ++c) {
        const int c0 = c ? c - 1 : wrap ? C - 2 : 0, c1 = c + 1 < C ? c + 1 : wrap ? 1 : C - 1; const Vec3 du = g.p[g.id(r, c1)] - g.p[g.id(r, c0)], dv = g.p[g.id(std::min(r + 1, R - 1), c)] - g.p[g.id(std::max(r - 1, 0), c)];
        const Vec3 x = cross(du, dv); const float l = length(x); const size_t k = g.id(r, c); n[k] = l > 1e-10f ? x * (1 / l) : Vec3(0, 0, 0); t[k] = normalizeSafe(du, Vec3(1, 0, 0)); out += dot(n[k], g.p[k] - g.mid[(size_t)r]);
    }
    const float sg = out < 0 ? -1.f : 1.f;
    // A pole has no normal of its own.
    for (int r = 0; r < R; ++r) for (int c = 0; c < C; ++c) if (lengthSq(n[g.id(r, c)]) < .5f) { Vec3 s(0, 0, 0); const int k = r ? r - 1 : r + 1; for (int q = 0; q < C; ++q) s = s + n[g.id(k, q)]; n[g.id(r, c)] = normalizeSafe(s, Vec3(0, sg, 0)); }
    const bool two = cut > 0 && cut < R - 1, turn = (sg < 0) != m_flip;
    for (int part = 0; part < (two ? 2 : 1); ++part) {
        const int r0 = part ? cut : 0, r1 = two && !part ? cut : R - 1; const uint32_t base = (uint32_t)m_out.cloth.size();
        for (int r = r0; r <= r1; ++r) for (int c = 0; c < C; ++c) {
            const size_t k = g.id(r, c); WardVertex v; memset(&v, 0, sizeof(v)); const Vec3 q = n[k] * sg; const TfHold& h = g.h[k];
            v.pos[0] = g.p[k].x; v.pos[1] = g.p[k].y; v.pos[2] = g.p[k].z; v.nrm[0] = (int16_t)(q.x * 32767); v.nrm[1] = (int16_t)(q.y * 32767); v.nrm[2] = (int16_t)(q.z * 32767); v.nrm[3] = 32767;
            v.tan[0] = (int8_t)(t[k].x * 127); v.tan[1] = (int8_t)(t[k].y * 127); v.tan[2] = (int8_t)(t[k].z * 127); v.tan[3] = 127; v.uv[0] = g.u[k]; v.uv[1] = g.v[k];
            int left = 255, top = 0; for (int i = 0; i < 4; ++i) { const int w = (int)(h.w[i] * 255 + .5f); v.bone[i] = (uint8_t)h.bone[i]; v.weight[i] = (uint8_t)w; left -= w; if (h.w[i] > h.w[top]) top = i; } v.weight[top] = (uint8_t)(v.weight[top] + left);
            v.seam[0] = 255; v.seam[1] = (uint8_t)(saturate(g.edge[k] / .0625f) * 255); v.seam[2] = (uint8_t)(saturate(g.ao[k]) * 255); v.seam[3] = (uint8_t)(wrinkle * 255);
            v.kind[0] = (uint8_t)(part ? cloth2 : cloth); v.kind[1] = (uint8_t)style; m_out.cloth.push_back(v);
        }
        for (int r = 0; r < r1 - r0; ++r) for (int c = 0; c + 1 < C; ++c) {
            const uint32_t a = base + (uint32_t)(r * C + c), b = a + 1, d = a + (uint32_t)C, e = d + 1; const uint32_t q[6] = { a, b, e, a, e, d };
            for (int k = 0; k < 6; k += 3) { m_out.clothIdx.push_back(q[k]); m_out.clothIdx.push_back(q[k + (turn ? 2 : 1)]); m_out.clothIdx.push_back(q[k + (turn ? 1 : 2)]); }
        }
    }
}

// Round the trunk and down from it: over the widest it met on its way and hardly closer again.
void Atelier::robe(const Robe& s) {
    if (s.top - s.hem < .04f) return;
    const int C = (m_fine ? 84 : 42) + 1; const float step = m_fine ? .026f : .052f; std::vector<float> ys; for (float y = s.top; y > s.hem + s.band + step * .4f; y -= step) ys.push_back(y);
    int cut = -1; if (s.band > 0) { cut = (int)ys.size(); ys.push_back(s.hem + s.band); } ys.push_back(s.hem);
    Grid g((int)ys.size(), C); std::vector<float> fall((size_t)C, 0.f); const float ph = lot((uint32_t)m_w.look, m_w.salt + 71) * TWO_PI;
    for (int r = 0; r < g.rows; ++r) {
        const float y = ys[(size_t)r], dy = r ? ys[(size_t)r - 1] - y : 0.f, wide = lerpf(.5f, 1.35f, rise(1.05f, .90f, y)), f = s.fold * rise(s.foldFrom, s.hem, y), low = rise(1.02f, .90f, y); g.mid[(size_t)r] = Vec3(0, y, m_cz);
        for (int c = 0; c < C; ++c) {
            const float a = PI + TWO_PI * (c % (C - 1)) / (C - 1); float d = lerpf(m_inner(a, y) + .0008f, m_inner.taut(a, y, wide) + .0025f, rise(s.top - .01f, s.top - .13f, y));
            d = std::max(d, fall[(size_t)c] - s.keep * dy); fall[(size_t)c] = d;
            // Less of it at the sides, where the hands hang.
            const float hand = bell(y - .92f, .20f) * std::pow(std::fabs(std::sin(a)), 4.f); d += s.ease(y) * (1 - .55f * hand);
            const float w = .68f * std::sin(a * s.folds + ph + 1.3f * std::sin(a * 2 + ph)) + .32f * std::sin(a * (s.folds + 4) - ph * 2); d += f * (w + .6f) * (1 - .6f * hand);
            if (m_coatHem < 5 && y > m_coatHem - .01f && m_coat.vertex(a, y) >= 0) d = std::min(d, m_coat(a, y) - .008f);
            else if (m_coatHem < 5 && y <= m_coatHem - .01f) d = std::min(d, m_coat.taut(a, m_coatHem + .02f, .8f) + .22f * (m_coatHem - y));      // let out by the coat only little by little
            const size_t k = g.id(r, c); const Vec3 p(std::sin(a) * d, y, m_cz + std::cos(a) * d); g.p[k] = p; g.h[k] = low >= 1 ? skirtHold(p.x, y) : mixHold(holdOf(m_inner.vertex(a, y)), skirtHold(p.x, y), low);
            g.u[k] = (TWO_PI * c / (C - 1) - PI) * .19f; g.v[k] = y; g.edge[k] = y - s.hem; g.ao[k] = s.fold > .004f ? 1 - .30f * rise(s.foldFrom, s.hem + .1f, y) * saturate(.3f - w) : 1.f;
        }
    }
    // Even it out, never inwards: single cells of what is under it are not cloth.
    for (int pass = 0; pass < 2; ++pass) { const std::vector<Vec3> was = g.p; for (int r = 1; r + 1 < g.rows; ++r) for (int c = 0; c < C; ++c) { const Vec3 m = (was[g.id(r - 1, c)] + was[g.id(r + 1, c)]) * .5f; Vec3& q = g.p[g.id(r, c)]; const Vec3 z = lerp(q, Vec3(m.x, q.y, m.z), .5f); if (sq(z.x) + sq(z.z - m_cz) > sq(q.x) + sq(q.z - m_cz)) q = z; } }
    sew(g, true, s.cloth, s.band > 0 ? 0 : 3, cut, s.trim, .35f);
}

void Atelier::sleeve(int side, float cuff, float top, const TfCurve& ease, int cloth, float band, int trim) {
    const int C = (m_fine ? 32 : 16) + 1; const float step = m_fine ? .024f : .05f; std::vector<float> ys; for (float y = top; y > cuff + band + step * .4f; y -= step) ys.push_back(y);
    int cut = -1; if (band > 0) { cut = (int)ys.size(); ys.push_back(cuff + band); } ys.push_back(cuff);
    Grid g((int)ys.size(), C); std::vector<float> fall((size_t)C, 0.f); const Reach& R = m_arm[side]; const float out = side ? 1.f : -1.f, elbow = m_rig.skel.bindWorldPos[(size_t)m_rig.lowerarm[side]].y;
    for (int r = 0; r < g.rows; ++r) {
        const float y = ys[(size_t)r], e = ease(y), fore = rise(elbow + .06f, elbow - .06f, y); const Vec3 m = joint(side, y); g.mid[(size_t)r] = Vec3(m.x, y, m.z);
        for (int c = 0; c < C; ++c) {
            // Wide ones hang out and back, not into the ribs.
            const float a = TWO_PI * (c % (C - 1)) / (C - 1); float d = lerpf(R(a, y) + .0008f, R.taut(a, y, .8f) + .0025f, rise(top - .01f, top - .10f, y)) + e * (.72f + .28f * out * std::sin(a) + .12f * std::sin(a * 5 + 1.7f * side)); if (e > .012f) { d = std::max(d, fall[(size_t)c] - .10f * step); fall[(size_t)c] = d; } const size_t k = g.id(r, c);
            g.p[k] = Vec3(m.x + std::sin(a) * d, y - .25f * e * saturate(-std::cos(a)) * (r == g.rows - 1 ? 1.f : .5f), m.z + std::cos(a) * d);
            g.h[k] = y > 1.36f || e < .01f ? holdOf(R.vertex(a, y)) : TfHold().add(m_rig.upperarm[side], 1 - fore).add(m_rig.lowerarm[side], fore).even();
            g.u[k] = 4 + (a - PI) * .06f; g.v[k] = y; g.edge[k] = y - cuff; g.ao[k] = out * std::sin(a) < -.3f ? .75f : 1.f;
        }
    }
    sew(g, true, cloth, band > 0 || top - cuff < .05f ? 0 : 3, cut, trim, .35f);
}

// Where a point comes to lie on the trunk: from the side, or on the shoulders from above.
Vec3 Atelier::settle(Vec3 p, float lift, Vec3* normal) const {
    Vec3 n(0, 0, 1);
    for (int pass = 0; pass < 2; ++pass) {
        const float z = p.z - m_cz, rp = std::sqrt(p.x * p.x + z * z), a = std::atan2(p.x, z); const Vec3 rad(std::sin(a), 0, std::cos(a));
        n = normalizeSafe(cross(at(m_outer, a + .07f, p.y) - at(m_outer, a - .07f, p.y), at(m_outer, a, p.y + .012f) - at(m_outer, a, p.y - .012f)), rad); if (dot(n, rad) < 0) n = n * -1.f;
        float d = (rp - m_outer(a, p.y)) * dot(n, rad); const float h = p.y > 1.38f ? roof(p.x, p.z) : 0.f;
        if (h > 1.36f) {
            const float l = roof(p.x - .015f, p.z), r = roof(p.x + .015f, p.z), b = roof(p.x, p.z - .015f), f = roof(p.x, p.z + .015f); const Vec3 m = normalize(Vec3(l > 0 && r > 0 ? (l - r) / .03f : 0.f, 1, b > 0 && f > 0 ? (b - f) / .03f : 0.f));
            const float e = (p.y - h) * m.y; if (std::fabs(e) < std::fabs(d) && m.y > .35f) { d = e; n = m; }
        }
        p = p + n * clampf(lift - d, -.05f, .08f);
    }
    if (normal) *normal = n;
    return p;
}

void Atelier::ribbon(const std::vector<Spot>& path, const TfCurve& wide, float lift, int cloth, float from, float to, float ripple, float thick) {
    // An angle goes on past a half turn, so the steps between are taken here and not in space.
    std::vector<Vec3> p; for (size_t k = 0; k + 1 < path.size(); ++k) for (int i = 0; i < 3; ++i) {
        const Spot p0 = path[k ? k - 1 : 0], p1 = path[k], p2 = path[k + 1], p3 = path[std::min(k + 2, path.size() - 1)]; p.push_back(at(m_outer, spline(p0.a, p1.a, p2.a, p3.a, i / 3.f), spline(p0.y, p1.y, p2.y, p3.y, i / 3.f)));
    }
    p.push_back(at(m_outer, path.back().a, path.back().y)); lay(p, wide, lift, cloth, from, to, ripple, thick);
}

void Atelier::lay(const std::vector<Vec3>& path, const TfCurve& wide, float lift, int cloth, float from, float to, float ripple, float thick) {
    // Small even steps, rounded where it turns.
    std::vector<Vec3> line; const float step = m_fine ? .016f : .034f;
    for (size_t k = 0; k + 1 < path.size(); ++k) {
        const Vec3 p0 = path[k ? k - 1 : 0], p1 = path[k], p2 = path[k + 1], p3 = path[std::min(k + 2, path.size() - 1)]; const int per = std::max(1, (int)std::lround(length(p2 - p1) / step));
        for (int i = 0; i < per + (k + 2 == path.size() ? 1 : 0); ++i) { const float t = (float)i / per; line.push_back(settle(Vec3(spline(p0.x, p1.x, p2.x, p3.x, t), spline(p0.y, p1.y, p2.y, p3.y, t), spline(p0.z, p1.z, p2.z, p3.z, t)), lift)); }
    }
    for (int pass = 0; pass < 2; ++pass) { const std::vector<Vec3> was = line; for (size_t k = 1; k + 1 < line.size(); ++k) line[k] = lerp(was[k], (was[k - 1] + was[k + 1]) * .5f, .5f); }
    const int in = ripple > 0 && m_fine ? 9 : 3, C = in + 2; Grid g((int)line.size(), C); float along = 0;
    for (int r = 0; r < g.rows; ++r) {
        const Vec3 p = line[(size_t)r], q = line[(size_t)std::min(r + 1, g.rows - 1)] - line[(size_t)std::max(r - 1, 0)]; if (r) along += length(p - line[(size_t)r - 1]);
        Vec3 n; settle(p, lift, &n); const Vec3 s = normalizeSafe(cross(n, q), Vec3(1, 0, 0)); const float w = wide((float)r / (g.rows - 1)) * .5f; const TfHold h = holdNear(p); g.mid[(size_t)r] = p - n * .2f;
        for (int c = 0; c < C; ++c) {
            const bool edge = c == 0 || c == C - 1; const float t = (float)(std::min(std::max(c - 1, 0), in - 1)) / (in - 1), x = lerpf(from, to, t), wave = .55f * std::sin(x * 4.3f + along * 5 + from) + .45f * std::sin(x * 9.1f - along * 3.5f + 1.3f * std::sin(along * 7)); const size_t k = g.id(r, c);
            g.p[k] = settle(p + s * (x * w), edge ? std::max(lift - .003f, 0.f) : lift + thick + ripple * .5f * (1 + wave));
            g.h[k] = in > 3 && !edge ? holdNear(g.p[k]) : h; g.u[k] = x * w; g.v[k] = along; g.edge[k] = edge ? 0.f : std::min(t, 1 - t) * w * 2; g.ao[k] = edge ? .6f : ripple > 0 ? .75f + .25f * wave : 1.f;
        }
    }
    for (int pass = 0; pass < 2; ++pass) { const std::vector<Vec3> was = g.p; for (int r = 1; r + 1 < g.rows; ++r) for (int c = 0; c < C; ++c) g.p[g.id(r, c)] = lerp(was[g.id(r, c)], (was[g.id(r - 1, c)] + was[g.id(r + 1, c)]) * .5f, .5f); }
    sew(g, false, cloth, 0, -1, 0, .2f);
}

void Atelier::patch(float x, float y, float w, float h, float lift, int cloth, float point, int style, bool back) {
    const int n = m_fine ? 6 : 3; Grid g(n + 2, n + 2); const TfHold hold = holdNear(at(m_outer, back ? PI : angleAt(x, y), y));
    for (int r = 0; r < g.rows; ++r) for (int c = 0; c < g.cols; ++c) {
        const bool edge = r == 0 || c == 0 || r == g.rows - 1 || c == g.cols - 1; const float s = (float)(std::min(std::max(c - 1, 0), n - 1)) / (n - 1) - .5f, t = (float)(std::min(std::max(r - 1, 0), n - 1)) / (n - 1);
        const float yy = y + (t - .5f) * h + point * h * 4 * s * s * (1 - t), xx = x + s * w, a = back ? PI - angleAt(xx, yy) : angleAt(xx, yy); const size_t k = g.id(r, c);
        g.p[k] = settle(at(m_outer, a, yy), edge ? -.001f : lift); g.h[k] = hold; g.u[k] = xx; g.v[k] = yy; g.edge[k] = edge ? 0.f : std::min(std::min(s + .5f, .5f - s) * w, std::min(t, 1 - t) * h); g.ao[k] = edge ? .55f : 1.f; g.mid[(size_t)r] = Vec3(0, yy, m_cz);
    }
    sew(g, false, cloth, style, -1, 0, .1f);
}

void Atelier::ball(const Vec3& c, const Vec3& r, int cloth, const TfHold& h, float box, float yaw) {
    const int R = m_fine ? 11 : 6, C = (m_fine ? 20 : 12) + 1; Grid g(R, C); const Quat turn = Quat::rotY(yaw); auto soft = [box](float v) { return signf(v) * std::pow(std::fabs(v), 2 / box); };
    for (int k = 0; k < R; ++k) {
        const float e = PI * ((float)k / (R - 1) - .5f), ce = k == 0 || k == R - 1 ? 0.f : std::cos(e); g.mid[(size_t)k] = c;
        for (int i = 0; i < C; ++i) { const float a = TWO_PI * (i % (C - 1)) / (C - 1); const size_t q = g.id(k, i); g.p[q] = c + rotate(turn, Vec3(soft(std::sin(a)) * soft(ce) * r.x, soft(std::sin(e)) * r.y, soft(std::cos(a)) * soft(ce) * r.z)); g.h[q] = h; g.u[q] = TWO_PI * i / (C - 1) * std::max(r.x, r.z); g.v[q] = e * r.y * 1.3f; }
    }
    sew(g, true, cloth);
}

void Atelier::tube(const std::vector<Vec3>& line, float rx, float ry, int cloth, const std::vector<TfHold>& h) {
    const int C = (m_fine ? 8 : 5) + 1; Grid g((int)line.size(), C); float along = 0; Vec3 last(0, 0, 0);
    for (int r = 0; r < g.rows; ++r) {
        const Vec3 p = line[(size_t)r], t = normalizeSafe(line[(size_t)std::min(r + 1, g.rows - 1)] - line[(size_t)std::max(r - 1, 0)], Vec3(0, 1, 0)); Vec3 s = r ? last - t * dot(last, t) : cross(t, std::fabs(t.y) > .8f ? Vec3(1, 0, 0) : Vec3(0, 1, 0)); s = normalizeSafe(s, Vec3(1, 0, 0)); last = s; const Vec3 b = cross(t, s); if (r) along += length(p - line[(size_t)r - 1]);
        for (int c = 0; c < C; ++c) { const float a = TWO_PI * (c % (C - 1)) / (C - 1); const size_t k = g.id(r, c); g.p[k] = p + s * (rx * std::cos(a)) + b * (ry * std::sin(a)); g.h[k] = h.size() == line.size() ? h[(size_t)r] : h[0]; g.u[k] = a * rx; g.v[k] = along; } g.mid[(size_t)r] = p;
    }
    sew(g, true, cloth);
}

// ---- hats ----------------------------------------------------------------------------------------------
void Atelier::hat(const std::vector<Ring>& rings, int cloth, float back, int pleats, int style) {
    const int C = (m_fine ? 72 : 36) + 1; Grid g((int)rings.size(), C); const TfHold h = TfHold::on(m_rig.head); float up = 0;
    for (int r = 0; r < g.rows; ++r) {
        const Ring& q = rings[(size_t)r]; if (r) up += std::fabs(q.y - rings[(size_t)r - 1].y) + std::fabs(q.grow - rings[(size_t)r - 1].grow) * .1f; g.mid[(size_t)r] = Vec3(0, m_top - .06f, m_skull.z);
        for (int c = 0; c < C; ++c) {
            const float a = TWO_PI * (c % (C - 1)) / (C - 1), behind = .5f - .5f * std::cos(a), y = m_top + q.y - back * behind * saturate(1 - (q.y + .06f) / .08f) + q.front * (1 - behind), fold = std::cos(a * pleats);
            const float d = q.grow > 0 ? std::max(ringAt(a, y), .06f) * q.grow + q.add + m_hairy * std::min(q.grow, 1.f) + q.pleat * fold : 0.f; const size_t k = g.id(r, c); g.p[k] = Vec3(std::sin(a) * d, y, m_skull.z + std::cos(a) * d); g.h[k] = h; g.u[k] = a * .1f; g.v[k] = up; g.edge[k] = up; g.ao[k] = q.pleat > 0 ? .8f + .2f * fold : 1.f;
        }
    }
    sew(g, true, cloth, style, -1, 0, .15f);
}
void Atelier::hatRound(float y, float tall, float lift, float from, float to, int cloth) {
    const int C = m_fine ? 41 : 17; Grid g(5, C); const TfHold h = TfHold::on(m_rig.head); static const float dy[5] = { 0, .06f, .5f, .94f, 1 }, l[5] = { -1, .85f, 1, .85f, -1 };
    for (int r = 0; r < 5; ++r) { g.mid[(size_t)r] = Vec3(0, m_top + y, m_skull.z); for (int c = 0; c < C; ++c) {
        const float a = lerpf(from, to, (float)c / (C - 1)), yy = m_top + y + tall * dy[r], d = ringAt(a, yy) + m_hairy + (l[r] > 0 ? lift * l[r] : .001f); const size_t k = g.id(r, c);
        g.p[k] = Vec3(std::sin(a) * d, yy, m_skull.z + std::cos(a) * d); g.h[k] = h; g.u[k] = a * .1f; g.v[k] = tall * dy[r]; g.ao[k] = l[r] > 0 ? 1.f : .5f; } }
    sew(g, to - from > 6, cloth);
}
void Atelier::brim(float y, float from, float to, const std::function<float(float)>& out, const std::function<float(float)>& drop, int cloth) {
    const int C = m_fine ? 65 : 25; const TfHold h = TfHold::on(m_rig.head); static const float s[4] = { 0, .5f, .92f, 1 };
    for (int under = 0; under < 2; ++under) {                                  // over it and under it
        Grid g(4, C); for (int r = 0; r < 4; ++r) { g.mid[(size_t)r] = Vec3(0, m_top + y + (under ? 1.f : -1.f), m_skull.z); for (int c = 0; c < C; ++c) {
            const float a = lerpf(from, to, (float)c / (C - 1)), d = ringAt(a, 9) + m_hairy + .003f + out(a) * s[r]; const size_t k = g.id(r, c);
            g.p[k] = Vec3(std::sin(a) * d, m_top + y + drop(a) * s[r] * s[r] - (under && r < 3 ? .003f : 0.f), m_skull.z + std::cos(a) * d); g.h[k] = h; g.u[k] = a * .15f; g.v[k] = s[r] * out(a); g.edge[k] = (1 - s[r]) * out(a); g.ao[k] = under ? .6f : 1.f; } }
        sew(g, to - from > 6, cloth, 0, -1, 0, .05f);
    }
}

// Round the face, over the head and down: a headscarf over the shoulders, or a hood out of its collar.
void Atelier::veil(float lift, float half, float wide, float forward, bool cape, int cloth) {
    const int C = m_fine ? 61 : 31, low = m_fine ? 20 : 9, high = m_fine ? 13 : 7, R = low + high; const float mid = 1.676f, cy = m_skull.y; Grid g(R, C);
    const TfHold head = TfHold::on(m_rig.head); auto hole = [&](float y) { return wide * std::sqrt(std::max(0.f, 1 - sq((y - mid) / half))); };
    for (int r = 0; r < R; ++r) {
        for (int c = 0; c < C; ++c) {
            const float s = (float)std::min(std::max(c - 1, 0), C - 3) / (C - 3), a0 = TWO_PI * s, back = .5f - .5f * std::cos(a0), e = r < low ? 0.f : HALF_PI * (float)(r - low) / (high - 1); const size_t k = g.id(r, c); const bool rim = c == 0 || c == C - 1;
            const float hem = cape ? lerpf(1.375f, 1.400f, back) + .035f * sq(std::sin(a0)) : 1.462f + .012f * back, y = r < low ? lerpf(hem, cy, (float)r / low) : cy + std::sin(e) * (m_top - cy), open_ = hole(y), a = lerpf(open_, TWO_PI - open_, s); Vec3 p;
            // Over ears and nape a scarf goes in one sweep; behind it lies on the hair put up under it, and falls from there in folds.
            const float behind = cape ? rise(.25f, .75f, back) : 0.f, span = cape ? lerpf(.55f, 1.25f, behind) : .55f, bun = cape ? .034f * bell(a - PI, .85f) : 0.f;
            if (r < low) {
                // From the chin to the breast it falls straight, gathered a little under the chin.
                float d = m_outer.taut(a, y, span); if (y > 1.46f && y < 1.61f) { const float t = (y - 1.46f) / .15f; d = std::max(d, lerpf(m_outer.taut(a, 1.46f, .5f), m_outer.taut(a, 1.61f, .6f), t) - (cape ? lerpf(.024f, -.006f, behind) : .012f) * std::sin(PI * t)); }
                d += bun * rise(1.52f, 1.67f, y);
                const float f = cape ? lerpf(.0055f * std::sin(34 * y + 2.6f * std::sin(a) + 2.5f * std::cos(a)) * rise(1.64f, 1.58f, y), .0065f * std::sin(9.5f * a + 7 * y + .8f * std::sin(5 * y)) * rise(1.70f, 1.56f, y) + .0025f * std::sin(38 * y - 4 * std::fabs(a - PI)) * rise(1.56f, 1.64f, y), behind) : 0.f; d += lift + f; p = Vec3(std::sin(a) * d, y, m_cz + std::cos(a) * d); g.ao[k] = 1 - .25f * saturate(-f / .0055f);
            } else p = m_skull + Vec3(std::sin(a) * std::cos(e), std::sin(e), std::cos(a) * std::cos(e)) * (m_head.taut(a, e, cape ? lerpf(.35f, 1.0f, behind) : .35f) + lift + .004f * std::sin(e) + bun * sq(std::cos(e)) + (cape ? .0025f * std::sin(9 * e + 3 * std::fabs(a - PI)) * behind * std::cos(e) : 0.f));
            if (forward > 0) { p.z += forward * std::max(0.f, std::cos(a)) * rise(1.58f, 1.68f, y) * saturate(open_ * 2 + .3f); if (p.z < m_skull.z) p.z -= .018f * rise(1.60f, 1.70f, y); p.y += .012f * rise(1.74f, 1.80f, y); }
            if (rim && open_ > .02f) { const Vec3 o(0, p.y, m_skull.z); p = o + (p - o) * (forward > 0 ? .86f : .93f); g.ao[k] = .5f; }          // turned in towards the face
            const float up = rise(1.50f, 1.61f, y); g.p[k] = p; g.h[k] = up >= 1 ? head : mixHold(holdOf(m_outer.vertex(a, std::min(y, 1.50f))), head, up); g.u[k] = (a - PI) * .12f + 6; g.v[k] = y + e * .05f; g.edge[k] = std::min(y - hem, open_ > .02f ? std::min(s, 1 - s) * .5f : 1.f);
        }
        g.mid[(size_t)r] = r < low ? Vec3(0, g.p[g.id(r, C / 2)].y, m_cz) : m_skull;
    }
    sew(g, false, cloth, cape ? 4 : 0, -1, 0, .45f);
}

void Atelier::turban(int cloth, int cloth2) {
    const TfHold h = TfHold::on(m_rig.head); const int C = (m_fine ? 64 : 32) + 1; const float deg = PI / 180;
    auto on = [&](Grid& g, int r, int c, float a, float e, float lift) { const size_t k = g.id(r, c); g.p[k] = m_skull + Vec3(std::sin(a) * std::cos(e), std::sin(e), std::cos(a) * std::cos(e)) * (m_head.taut(a, e, .3f) + lift); g.h[k] = h; g.u[k] = a * .11f; g.mid[(size_t)r] = m_skull; return k; };
    { Grid g(m_fine ? 9 : 5, C); for (int r = 0; r < g.rows; ++r) for (int c = 0; c < C; ++c) { const float e = lerpf(24 * deg, HALF_PI, (float)r / (g.rows - 1)); const size_t k = on(g, r, c, TWO_PI * (c % (C - 1)) / (C - 1), e, .020f); g.v[k] = e * .1f; g.ao[k] = .8f; } sew(g, true, cloth2, 0, -1, 0, .4f); }
    const int turns = 7;
    for (int n = 0; n < turns; ++n) {
        const float t = (float)n / (turns - 1), sg = n % 2 ? 1.f : -1.f; Grid g(m_fine ? 11 : 6, C);
        for (int r = 0; r < g.rows; ++r) for (int c = 0; c < C; ++c) {
            // Up to one side and down on the other: at the forehead they cross.
            const float a = TWO_PI * (c % (C - 1)) / (C - 1), front = .5f + .5f * std::cos(a), q = PI * ((float)r / (g.rows - 1) - .5f), e = (lerpf(16, 58, t) + sg * (15 - 5 * t) * std::sin(a) - 15 * (1 - front) * (1 - .7f * t) + 6 * front * (1 - t) + (11.5f - 1.5f * t) * std::sin(q)) * deg;
            const size_t k = on(g, r, c, a, e, .010f + (.026f - .006f * t) * std::cos(q) + .0022f * std::sin(q * 7 + n) * std::cos(q)); g.v[k] = q * .025f + n * .1f; g.ao[k] = .45f + .55f * std::cos(q * .9f);
        }
        sew(g, true, n % 2 ? cloth2 : cloth, 0, -1, 0, .5f);
    }
}

// ---- what is worn --------------------------------------------------------------------------------------
// The jackets are cut straight, for a man's shoulders. On a woman they are taken in towards what is under them.
void Atelier::tailor() {
    const int g = garment(WS_OUTER); if (g < 0 || !m_w.woman()) return;
    const std::string id = wearItem(m_on[(size_t)g].item).id; const bool jacket = id == "suit_jacket" || id == "blazer_tweed"; if (!jacket && id != "overcoat" && id != "trench" && id != "peacoat") return;
    const float keep = jacket ? .38f : .55f;
    const int under = garment(WS_TOP);
    for (WardVertex& v : m_out.cloth) {
        if (v.kind[0] / 6 != g && v.kind[0] / 6 != under) continue; const Vec3 p(v.pos[0], v.pos[1], v.pos[2]); const int s = p.x > 0 ? 1 : 0; float arm = 0;
        for (int k = 0; k < 4; ++k) { const int b = rigBone(v.bone[k]); if (b == m_rig.upperarm[s] || b == m_rig.lowerarm[s] || b == m_rig.hand[s]) arm += v.weight[k] / 255.f; }
        auto in = [&](const Reach& R, const Vec3& c, float least, float room) { const float x = p.x - c.x, z = p.z - c.z, r = std::sqrt(x * x + z * z), to = R.taut(std::atan2(x, z), p.y, .6f) + least; return r > to && r > 1e-3f ? std::min(r - to, room) * (1 - keep) / r : 0.f; };
        const float pad = rise(.105f, .165f, std::fabs(p.x)) * rise(1.30f, 1.42f, p.y); const Vec3 in_ = Vec3(p.x > 0 ? -.010f : .010f, -.006f, 0) * pad;      // the padding of the shoulder
        if (v.kind[0] / 6 == under) {                     // its sleeve lies close to the arm, which is no thicker than this on any of them
            if (arm > 0 && p.y > .90f) { const Vec3 c = joint(s, p.y); const float x = p.x - c.x, z = p.z - c.z, r = std::sqrt(x * x + z * z), thick = lerpf(.038f, .056f, rise(1.18f, 1.34f, p.y)); if (r > thick) { const float k = (1 - (thick + (r - thick) * .4f) / r) * arm * rise(1.42f, 1.34f, p.y); v.pos[0] -= x * k; v.pos[2] -= z * k; } }
            if (arm < 1 && p.y > .98f && p.y < 1.40f && m_coat.vertex(std::atan2(p.x, p.z - m_cz), p.y) >= 0) { const float r = std::sqrt(p.x * p.x + (p.z - m_cz) * (p.z - m_cz)), k = std::min(.010f, r * .1f) / std::max(r, .02f) * (1 - arm) * rise(.98f, 1.06f, p.y) * rise(1.40f, 1.33f, p.y); v.pos[0] -= p.x * k; v.pos[2] -= (p.z - m_cz) * k; }
            v.pos[0] += in_.x * 1.4f; v.pos[1] += in_.y * 1.5f; continue;
        }
        // The waist more than the breast; the hem and the lapels hang as they were.
        const float waist = (.35f + .65f * bell(p.y - 1.12f, .16f)) * rise(.98f, 1.07f, p.y); Vec3 move(0, 0, 0);
        if (arm < 1 && p.y < 1.40f) { const float k = in(m_inner, Vec3(0, 0, m_cz), .008f, .05f) * waist * rise(1.40f, 1.32f, p.y); move = Vec3(p.x, 0, p.z - m_cz) * (-k * (1 - arm)); }
        if (arm > 0 && p.y > .75f) { const Vec3 c = joint(s, p.y); const float k = in(m_sleeve[s], c, .006f, .05f); move = move + Vec3(p.x - c.x, 0, p.z - c.z) * (-k * arm); }
        move = move + in_;
        v.pos[0] += move.x; v.pos[1] += move.y; v.pos[2] += move.z;
    }
    measure();
}

// The straps of a rucksack over what is really on the shoulders: those it came with were lifted cell by cell.
void Atelier::straps() {
    const int g = garment(WS_BAG); if (g < 0 || strcmp(wearItem(m_on[(size_t)g].item).id, "backpack") || g * 6 >= kMats) return;
    std::vector<uint32_t> keep; keep.reserve(m_out.clothIdx.size()); int first = -1;
    for (size_t t = 0; t + 2 < m_out.clothIdx.size(); t += 3) {
        bool strap = false; for (int k = 0; k < 3; ++k) { const WardVertex& v = m_out.cloth[m_out.clothIdx[t + k]]; if (v.kind[0] / 6 != g) break; if (first < 0) first = v.kind[0]; strap |= v.pos[2] > m_cz - m_outer(PI, v.pos[1]) + .012f || v.pos[1] > 1.445f; }
        if (!strap) for (int k = 0; k < 3; ++k) keep.push_back(m_out.clothIdx[t + k]);
    }
    m_out.clothIdx.swap(keep); const int cloth = g * 6, web = mat(FAB_WEBBING, kBlack), clip = mat(FAB_PLASTIC, kBlack);
    for (float z : { -1.f, 1.f }) {
        auto on = [&](float x, float y, bool back) { const float a = angleAt(x, y); return at(m_outer, z * (back ? PI - a : a), y); }; auto top = [&](float x, float dz) { const float h = roof(z * x, dz); return Vec3(z * x, (h > 0 ? h : 1.45f) + .006f, dz); };
        lay({ on(.070f, 1.36f, true), on(.098f, 1.42f, true), top(.116f, -.045f), top(.122f, .000f), on(.116f, 1.400f, false), on(.110f, 1.32f, false), on(.114f, 1.225f, false) }, TfCurve{ { 0, .046f }, { .45f, .056f }, { .9f, .050f }, { 1, .030f } }, .006f, cloth, -1, 1, 0, .007f);
        const float a0 = angleAt(.112f, 1.235f); ribbon({ { z * a0, 1.235f }, { z * (a0 + .28f), 1.13f }, { z * 1.75f, 1.05f }, { z * 2.5f, 1.02f } }, TfCurve{ { 0, .022f }, { 1, .022f } }, .005f, web);
        const Vec3 p = settle(on(.112f, 1.222f, false), .013f); ball(p, Vec3(.016f, .012f, .004f), clip, holdNear(p), 4, z * .8f);
    }
}

void Atelier::retouch() {
    auto plain = [&](int g, int fabric) { if (g < 0 || g * 6 + 5 >= kMats) return; const float* a = m_mats.m[g * 6].a; recloth(g, mat(fabric, Vec3(a[0], a[1], a[2]))); };
    if (m_o.neck == TfNeck::Tie) if (const int g = garment(WS_NECK); g >= 0 && g * 6 + 2 < kMats) {      // most ties are plain or nearly
        const float l = lot(m_w.salt, 61), c[3] = { m_o.cNeck.x, m_o.cNeck.y, m_o.cNeck.z };
        for (int k = 0; k < 3; ++k) { WearMatCB& m = m_mats.m[g * 6 + k]; for (int i = 0; i < 3; ++i) { m.a[i] = c[i]; m.c[i] = lerpf(c[i], .55f, .28f); } if (l < .55f || k) m.pat[0] = PAT_NONE; else if (l < .8f) { m.pat[0] = PAT_DOTS; m.pat[1] = .010f; } }
    }
    for (int g = 0; g < (int)m_on.size(); ++g) { const char* id = wearItem(m_on[(size_t)g].item).id; if (strcmp(id, "hoodie") && strcmp(id, "sweatshirt") && strcmp(id, "joggers")) continue;      // sweatshirt cloth is smooth outside and heavy
        if (!strcmp(id, "hoodie") && g * 6 + 5 < kMats) { const float* a = m_mats.m[g * 6].a; const int k = mat(FAB_JERSEY, Vec3(a[0], a[1], a[2])); m_mats.m[g * 6] = m_mats.m[k]; m_mats.m[g * 6 + 1] = m_mats.m[k]; }
        for (WardVertex& v : m_out.cloth) if (v.kind[0] / 6 == g) v.seam[3] = (uint8_t)(v.seam[3] * .55f); }
    if (m_o.neck == TfNeck::Scarf || m_o.neck == TfNeck::LongScarf) if (const int g = garment(WS_NECK); g >= 0 && g * 6 + 5 < kMats) {      // the stripes are for a few
        const float l = lot(m_w.salt, 63); const Vec3 c = m_o.cNeck, d = lerp(c, c.y > .25f ? c * .45f : Vec3(.55f, .53f, .48f), .6f); if (l < .80f) { const int k = l < .5f ? mat(FAB_KNIT, c) : mat(FAB_FLANNEL, c, d, c * .7f, PAT_TARTAN, .11f); for (int i = 0; i < 6; ++i) m_mats.m[g * 6 + i] = m_mats.m[k]; }
    }
    if (m_o.whole == TfWhole::None && m_o.low == TfLow::Leggings) plain(garment(WS_LEGS), FAB_NYLON);
    if (m_o.whole == TfWhole::None && m_o.top == TfTop::Scrubs) { plain(garment(WS_TOP), FAB_POPLIN); plain(garment(WS_LEGS), FAB_POPLIN); }
    if (m_o.over == TfOver::LabCoat) recloth(garment(WS_OUTER), mat(FAB_TWILL, m_o.cOver));
    if (m_o.over == TfOver::Guard) recloth(garment(WS_TOP), mat(FAB_POPLIN, m_o.cOver));
    if (m_o.over == TfOver::ChefWhites) recloth(garment(WS_TOP), mat(FAB_TWILL, m_o.cOver));
}

void Atelier::dress() {
    if (m_o.whole == TfWhole::None) return;
    if (m_o.whole == TfWhole::Sari) { sari(); return; }
    const Vec3 a = m_o.cTop, b = m_o.cTrim, c = m_o.cNeck, pale = lerp(a, Vec3(.75f, .72f, .66f), .55f), deep = a * .55f; const float l = lot((uint32_t)m_w.look, m_w.salt + 5);
    int cloth = 0, trim = 0; Robe r; bool sleeves = false; TfCurve wide; float cuff = .93f, from = 1.2f, band = 0; r.top = 1.115f;
    switch (m_o.whole) {
    case TfWhole::Summer: cloth = l < .4f ? mat(FAB_POPLIN, a, deep, b, PAT_FLORAL, .085f) : l < .7f ? mat(FAB_POPLIN, a, deep, b, PAT_DOTS, .016f) : mat(FAB_LINEN, a); r.hem = .52f; r.ease = TfCurve{ { .50f, .085f }, { .75f, .045f }, { .98f, .012f }, { 1.12f, .002f } }; r.fold = .018f; r.folds = 9; r.foldFrom = 1.05f; break;
    case TfWhole::Midi: cloth = l < .35f ? mat(FAB_SATIN, a, deep, pale, PAT_FLORAL, .10f, 0, 1.7f) : l < .55f ? mat(FAB_POPLIN, a, deep, pale, PAT_DOTS, .013f) : mat(FAB_SATIN, a, a, a, PAT_NONE, 1, 0, 1.9f); r.hem = .36f; r.ease = TfCurve{ { .34f, .075f }, { .70f, .040f }, { .98f, .010f }, { 1.12f, .002f } }; r.fold = .016f; r.folds = 8; r.foldFrom = 1.02f; break;
    case TfWhole::ShirtDress: cloth = mat(FAB_POPLIN, a, a, pale, l < .5f ? PAT_STRIPE_V : PAT_NONE, .010f); r.hem = .50f; r.ease = TfCurve{ { .48f, .040f }, { .90f, .014f }, { 1.12f, .002f } }; r.fold = .010f; break;
    case TfWhole::Knit: cloth = mat(l < .5f ? FAB_RIB : FAB_KNIT, a); r.hem = .54f; r.top = 1.135f; r.ease = TfCurve{ { .5f, .010f }, { .9f, .006f }, { 1.14f, .002f } }; r.fold = 0; r.keep = .45f; break;
    case TfWhole::Evening: cloth = mat(FAB_SATIN, a, a, a, PAT_NONE, 1, 0, 1.3f); r.hem = .075f; r.top = 1.14f; r.ease = TfCurve{ { .07f, .085f }, { .45f, .030f }, { .80f, .006f }, { 1.14f, .002f } }; r.fold = .016f; r.folds = 6; r.foldFrom = .75f; r.keep = .22f; break;
    case TfWhole::Kurta: cloth = trim = mat(FAB_LINEN, a); r.hem = .60f; r.top = 1.275f; r.ease = TfCurve{ { .55f, .034f }, { .95f, .018f }, { 1.20f, .006f }, { 1.28f, .0015f } }; r.fold = .008f; r.folds = 6; r.keep = .02f; break;
    case TfWhole::Kameez: cloth = mat(l < .5f ? FAB_SATIN : FAB_POPLIN, a, lerp(a, b, .5f), b, l < .6f ? PAT_PAISLEY : PAT_NONE, .075f, 0, 1.6f); trim = mat(FAB_SATIN, b, b, b, PAT_NONE, 1, .3f); r.hem = .56f; r.top = 1.275f; r.ease = TfCurve{ { .55f, .034f }, { .95f, .018f }, { 1.20f, .006f }, { 1.28f, .0015f } }; r.fold = .008f; r.folds = 6; r.keep = .02f; r.band = .035f; break;
    case TfWhole::Thobe: cloth = mat(FAB_POPLIN, a); r.hem = .10f; r.top = 1.275f; r.ease = TfCurve{ { .1f, .055f }, { .5f, .042f }, { .95f, .022f }, { 1.20f, .006f }, { 1.28f, .0015f } }; r.fold = .011f; r.folds = 6; r.foldFrom = 1.05f; r.keep = 0; break;
    case TfWhole::Abaya: cloth = mat(FAB_POPLIN, a); trim = mat(FAB_SATIN, lerp(a, b, .5f), a, kGold, l < .5f ? PAT_PAISLEY : PAT_NONE, .035f); r.hem = .055f; r.top = 1.285f; r.ease = TfCurve{ { .05f, .095f }, { .5f, .065f }, { .95f, .030f }, { 1.20f, .008f }, { 1.29f, .0015f } }; r.fold = .016f; r.folds = 7; r.foldFrom = 1.12f; r.keep = 0;
        sleeves = true; cuff = .925f; from = 1.30f; band = .035f; wide = TfCurve{ { .92f, .040f }, { 1.10f, .022f }, { 1.30f, .001f } }; break;
    case TfWhole::Boubou: cloth = mat(FAB_SATIN, a, lerp(a, b, .35f), lerp(a, Vec3(1, 1, 1), .15f), PAT_PAISLEY, .16f, 0, 1.8f); trim = mat(FAB_SATIN, b, a, b, PAT_WEAVE, 1, .45f, 1.3f); r.hem = .085f; r.top = 1.30f; r.ease = TfCurve{ { .08f, .115f }, { .5f, .090f }, { .95f, .052f }, { 1.20f, .014f }, { 1.30f, .0015f } }; r.fold = .022f; r.foldFrom = 1.18f; r.keep = 0; r.band = .045f;
        sleeves = true; cuff = 1.00f; from = 1.40f; band = .03f; wide = TfCurve{ { .98f, .085f }, { 1.20f, .050f }, { 1.40f, .001f } }; break;
    default: cloth = mat(FAB_POPLIN, a, b, c, l < .5f ? PAT_PAISLEY : PAT_FLORAL, .15f); trim = mat(FAB_POPLIN, b, a, c, PAT_ARGYLE, .06f); r.hem = .14f; r.ease = TfCurve{ { .14f, .034f }, { .5f, .024f }, { .95f, .008f }, { 1.12f, .002f } }; r.fold = .007f; r.folds = 5; r.keep = .12f; r.band = .06f; break;
    }
    // The top is of the same cloth, and so is what is hidden below it. Trousers stay as they are.
    const bool open_ = m_coatHem > 5, trousers = m_o.whole == TfWhole::Kurta || m_o.whole == TfWhole::Kameez || m_o.whole == TfWhole::Thobe;
    recloth(garment(WS_TOP), cloth); if (!trousers) recloth(garment(WS_LEGS), cloth);
    r.cloth = cloth; r.trim = trim; if (!open_) {                                                              // a coat may hang open down to the waist, a parka is shut
        const char* id = wearItem(m_on[(size_t)garment(WS_OUTER)].item).id; const bool hangs = !strcmp(id, "overcoat") || !strcmp(id, "suit_jacket") || !strcmp(id, "blazer_tweed") || !strcmp(id, "cardigan"); r.top = std::min(r.top, hangs ? 1.12f : m_coatHem + .16f);
    }
    robe(r); if (!open_) return;
    if (sleeves) for (int s = 0; s < 2; ++s) sleeve(s, cuff, from, wide, cloth, band, trim);
    measure();                                                                 // what comes now lies on the dress
    switch (m_o.whole) {
    case TfWhole::Midi: belt(1.105f, .034f, .0035f, cloth); break;
    case TfWhole::ShirtDress: belt(1.105f, .034f, .0035f, mat(FAB_LEATHER, b)); patch(0, 1.105f, .040f, .040f, .008f, metal(kGold), 0, 0); break;
    case TfWhole::Kameez: ribbon({ { 0, 1.44f }, { 0, 1.35f }, { 0, 1.24f } }, TfCurve{ { 0, .042f }, { 1, .034f } }, .0025f, trim); break;
    case TfWhole::Kurta: ribbon({ { 0, 1.45f }, { 0, 1.35f }, { 0, 1.22f } }, TfCurve{ { 0, .034f }, { 1, .034f } }, .0020f, cloth); break;
    case TfWhole::Abaya: ribbon({ { 0, 1.46f }, { 0, 1.2f }, { 0, .9f }, { 0, .6f }, { 0, .3f }, { 0, .10f } }, TfCurve{ { 0, .030f }, { 1, .034f } }, .0025f, trim); break;
    case TfWhole::Boubou:
        ribbon({ { 0, 1.47f }, { 0, 1.38f }, { 0, 1.27f }, { 0, 1.16f } }, TfCurve{ { 0, .070f }, { .6f, .10f }, { 1, .06f } }, .0025f, trim);
        for (float g : { -1.f, 1.f }) ribbon({ { g * .75f, 1.478f }, { g * .55f, 1.42f }, { g * .52f, 1.32f }, { g * .32f, 1.20f }, { 0, 1.15f } }, TfCurve{ { 0, .022f }, { 1, .022f } }, .0030f, trim);
        break;
    default: break;
    }
}

void Atelier::sari() {
    const Vec3 a = m_o.cTop, b = m_o.cTrim; const int silk = mat(FAB_SATIN, a, lerp(a, b, .3f), b, lot((uint32_t)m_w.look, 9) < .6f ? PAT_DOTS : PAT_NONE, .030f, 0, 1.5f), gold = mat(FAB_SATIN, b, a, b, PAT_PAISLEY, .030f, .5f, 1.2f);
    recloth(garment(WS_TOP), mat(FAB_SATIN, m_o.cNeck, m_o.cNeck, m_o.cNeck, PAT_NONE, 1, 0, 1.7f)); recloth(garment(WS_LEGS), silk);
    Robe r; r.top = 1.075f; r.hem = .045f; r.ease = TfCurve{ { .04f, .055f }, { .45f, .036f }, { .85f, .014f }, { 1.08f, .003f } }; r.fold = .009f; r.folds = 6; r.foldFrom = .98f; r.keep = .03f; r.band = .055f; r.cloth = silk; r.trim = gold; robe(r); measure();
    // Pleats, tucked in at the front, each over the next.
    for (int k = 0, n = m_fine ? 7 : 4; k < n; ++k) { const float x = -.30f + .60f * k / (n - 1); ribbon({ { x * .55f, 1.05f }, { x * .7f, .80f }, { x * .9f, .45f }, { x * 1.05f, .06f } }, TfCurve{ { 0, .020f }, { 1, .046f } }, .004f + .0016f * k, silk, -1, 1, 0, .006f); }
    // From the right hip across the breast, over the left shoulder and down the back.
    const std::vector<Spot> way{ { 1.75f, 1.02f }, { 1.05f, 1.08f }, { .35f, 1.20f }, { -.30f, 1.36f }, { -.85f, 1.458f }, { -1.55f, 1.478f }, { -2.25f, 1.450f }, { -2.55f, 1.30f }, { -2.62f, 1.02f }, { -2.62f, .74f } }; const TfCurve wide{ { 0, .16f }, { .25f, .21f }, { .5f, .13f }, { .7f, .17f }, { 1, .24f } };
    ribbon(way, wide, .007f, silk, -1, 1, .006f); ribbon(way, wide, .0145f, gold, -1.02f, -.76f); ribbon(way, wide, .0145f, gold, .76f, 1.02f);
}

void Atelier::headgear() {
    const TfHold h = TfHold::on(m_rig.head); const Vec3 c = m_o.cHat, t = m_o.cTrim;
    switch (m_o.hat) {
    case TfHat::Hijab: veil(.0075f, .086f, .93f, 0, true, mat(FAB_POPLIN, c)); break;
    case TfHat::Hood: { const int g = garment(WS_OUTER) >= 0 ? garment(WS_OUTER) : garment(WS_TOP); veil(.026f, .108f, 1.10f, .030f, false, g >= 0 && g * 6 < kMats ? g * 6 : mat(FAB_FLEECE, c)); break; }
    case TfHat::Turban: turban(mat(FAB_POPLIN, c), mat(FAB_POPLIN, c * .90f)); break;
    case TfHat::Kufi: hat({ { -.066f, 1, .004f }, { -.050f, 1, .006f }, { -.018f, 1.01f, .006f }, { .000f, .97f, .005f }, { .009f, .84f, .003f }, { .013f, .55f, 0 }, { .014f, 0, 0 } }, mat(FAB_CHUNKY, c, lerp(c, t, .4f), c * .8f, PAT_WEAVE), .012f, 0, 4); break;
    case TfHat::Toque: hat({ { -.066f, 1, .004f }, { -.060f, 1, .006f }, { .000f, 1.02f, .006f }, { .012f, 1.03f, .006f }, { .018f, 1.10f, .006f, .003f }, { .050f, 1.28f, .008f, .006f }, { .085f, 1.36f, .008f, .006f }, { .105f, 1.26f, .006f, .006f }, { .114f, .95f, 0, .004f }, { .112f, .5f, 0, .002f }, { .108f, 0, 0 } }, mat(FAB_TWILL, c), .010f, 15, 4); break;
    case TfHat::Scrub: hat({ { -.060f, 1, .003f }, { -.052f, 1.01f, .006f }, { -.025f, 1.06f, .007f, .0015f }, { .002f, 1.02f, .007f, .0025f }, { .018f, .84f, .006f, .002f }, { .026f, .5f, .003f }, { .028f, 0, 0 } }, mat(FAB_POPLIN, c, c * .5f, lerp(c, Vec3(.8f, .8f, .8f), .6f), PAT_DOTS, .012f), .055f, 13, 4); break;
    case TfHat::Peaked: {
        hat({ { -.062f, 1, .003f }, { -.030f, 1.01f, .005f }, { -.012f, 1.13f, .008f, 0, .006f }, { .006f, 1.27f, .010f, 0, .014f }, { .012f, 1.26f, .008f, 0, .018f }, { .015f, 1.10f, .004f, 0, .018f }, { .013f, .5f, 0, 0, .010f }, { .012f, 0, 0, 0, .006f } }, mat(FAB_TWILL, c), .010f);
        hatRound(-.060f, .028f, .0085f, -PI, PI, mat(FAB_WEBBING, m_o.over == TfOver::Doorman ? kGold * .8f : t)); brim(-.058f, -1.08f, 1.08f, [](float a) { return .058f * std::sqrt(std::max(0.f, 1 - sq(a / 1.09f))) + .001f; }, [](float) { return -.026f; }, mat(FAB_PLASTIC, kBlack));
        ball(Vec3(0, m_top - .020f, m_skull.z + ringAt(0, 9) + m_hairy + .020f), Vec3(.014f, .017f, .005f), metal(kGold), h); break; }
    case TfHat::Broad: {
        const bool her = m_w.woman(); const int k = mat(her ? FAB_STRAW : FAB_MELTON, c); hat({ { -.060f, 1, .003f }, { -.030f, 1, .006f }, { .012f, .97f, .006f }, { .032f, .90f, .005f }, { .040f, .78f, .003f }, { .036f, .5f, 0 }, { .030f, 0, 0 } }, k, .010f); hatRound(-.057f, .030f, .0095f, -PI, PI, mat(FAB_SATIN, t));
        brim(-.058f, -PI, PI, [her](float) { return her ? .105f : .080f; }, [](float a) { return .010f * std::fabs(std::sin(a)) - .008f * std::cos(a) - .006f; }, k); break; }
    case TfHat::Flaps: {
        const int fur = mat(FAB_SHERPA, t); hat({ { -.060f, 1, .006f }, { -.030f, 1.03f, .010f }, { .004f, 1.0f, .012f }, { .020f, .82f, .010f }, { .027f, .5f, .004f }, { .029f, 0, 0 } }, mat(FAB_CANVAS, c), .050f); hatRound(-.062f, .050f, .024f, -1.0f, 1.0f, fur);
        hatRound(-.185f, .150f, .022f, 1.10f, 2.10f, fur); hatRound(-.185f, .150f, .022f, -2.10f, -1.10f, fur); break; }
    default: break;
    }
    const bool muff = m_o.hat == TfHat::Muffs; if (!m_o.phones && !muff) return;
    const float lift = m_hairy + (m_o.hat != TfHat::None && !muff ? .012f : .004f), x = std::max(m_head(HALF_PI, -.05f), m_head(-HALF_PI, -.05f)) + m_hairy; const int shell = mat(FAB_PLASTIC, t);
    std::vector<Vec3> l; const int n = m_fine ? 21 : 11; for (int k = 0; k < n; ++k) { const float q = PI * (float)k / (n - 1), e = std::fabs(HALF_PI - q) / HALF_PI, d = std::max(m_head(q < HALF_PI ? HALF_PI : -HALF_PI, HALF_PI * (1 - e)) + lift + .006f, lerpf(m_top - m_skull.y + lift, x + .014f, std::pow(e, 1.5f))); l.push_back(m_skull + Vec3(std::cos(q) * d, std::sin(q) * d, -.002f)); }
    tube(l, .010f, .0038f, shell, { h });
    for (float g : { -1.f, 1.f }) {
        const Vec3 ear = m_skull + Vec3(g * x, -.012f, 0); if (muff) { ball(ear + Vec3(g * .010f, 0, 0), Vec3(.018f, .038f, .036f), mat(FAB_SHERPA, c), h, 2.3f); continue; }
        ball(ear + Vec3(g * .004f, 0, 0), Vec3(.012f, .037f, .033f), mat(FAB_LEATHER, kBlack), h, 2.5f); ball(ear + Vec3(g * .016f, 0, 0), Vec3(.012f, .031f, .027f), shell, h, 2.7f);
    }
}

void Atelier::neckwear() {
    switch (m_o.neck) {
    case TfNeck::Lanyard: {
        const int cord = mat(FAB_WEBBING, m_o.cNeck); for (float z : { -1.f, 1.f }) lay(round(z, .080f, { { .078f, 1.40f }, { .045f, 1.28f }, { .006f, 1.155f } }), TfCurve{ { 0, .012f }, { 1, .012f } }, .003f, cord);
        patch(0, 1.105f, .058f, .088f, .006f, mat(FAB_PLASTIC, Vec3(.70f, .70f, .68f)), 0, 0); patch(0, 1.118f, .030f, .034f, .0075f, mat(FAB_PLASTIC, Vec3(.35f, .22f, .16f)), 0, 0); patch(0, 1.080f, .044f, .010f, .0075f, cord, 0, 0); break; }
    case TfNeck::Stethoscope: {
        const int hose = mat(FAB_RUBBER, kBlack), steel = metal(Vec3(.55f, .55f, .56f)); const TfCurve w{ { 0, .010f }, { 1, .010f } };
        lay(round(1, .084f, { { .086f, 1.40f }, { .080f, 1.28f }, { .072f, 1.19f } }), w, .004f, hose, -1, 1, 0, .006f); lay(round(-1, .084f, { { .086f, 1.40f }, { .080f, 1.27f } }), w, .004f, hose, -1, 1, 0, .006f);
        const Vec3 p = settle(front(.072f, 1.175f), .010f), q = settle(front(-.080f, 1.255f), .008f); ball(p, Vec3(.018f, .018f, .008f), steel, holdNear(p), 2.2f, .4f); ball(q, Vec3(.006f, .022f, .006f), steel, holdNear(q)); break; }
    case TfNeck::Shawl: { const int k = mat(m_o.whole != TfWhole::None ? FAB_LINEN : FAB_FLANNEL, m_o.cNeck, m_o.cNeck * .7f, lerp(m_o.cNeck, Vec3(.8f, .8f, .8f), .4f), lot(m_w.salt, 77) < .4f ? PAT_PAISLEY : PAT_NONE, .06f); for (float z : { -1.f, 1.f }) lay(round(z, .108f, { { .104f, 1.40f }, { .092f, 1.28f }, { .085f, 1.10f }, { .080f, z > 0 ? .98f : .87f } }), TfCurve{ { 0, .10f }, { .3f, .10f }, { .5f, .115f }, { 1, .15f } }, .008f, k, -1, 1, .0045f, .001f); break; }
    default: break;
    }
}

void Atelier::aprons() {
    if (!m_o.apron) return;
    const Vec3 c = m_o.cTrim; const int k = mat(m_o.gloves ? FAB_PLASTIC : c.x > .4f ? FAB_TWILL : FAB_CANVAS, c), tie = mat(FAB_WEBBING, c * .8f); const float hem = .56f, top = 1.065f;
    const int C = m_fine ? 37 : 17, R = m_fine ? 21 : 10; Grid g(R, C); std::vector<float> fall((size_t)C, 0.f);
    for (int r = 0; r < R; ++r) { const float y = lerpf(top, hem, (float)r / (R - 1)); g.mid[(size_t)r] = Vec3(0, y, m_cz); for (int i = 0; i < C; ++i) {
        const float s = (float)i / (C - 1), a = lerpf(-1.45f, 1.45f, s); float d = std::max(m_outer.taut(a, y, 1.2f) + .010f, fall[(size_t)i] - .05f * (top - hem) / (R - 1)); fall[(size_t)i] = d; d += rise(1.0f, .5f, y) * (.014f + .006f * std::sin(a * 6 + 1));
        const size_t q = g.id(r, i); g.p[q] = Vec3(std::sin(a) * d, y, m_cz + std::cos(a) * d); g.h[q] = mixHold(holdOf(m_outer.vertex(a, y)), skirtHold(g.p[q].x, y), rise(1.02f, .90f, y)); g.u[q] = a * .19f; g.v[q] = y; g.edge[q] = std::min(y - hem, std::min(s, 1 - s) * .55f); } }
    sew(g, false, k, 4, -1, 0, .3f);
    if (m_o.over != TfOver::ChefWhites) {
        const int n = m_fine ? 15 : 8, m = m_fine ? 13 : 7; Grid b(m, n);
        for (int r = 0; r < m; ++r) for (int i = 0; i < n; ++i) { const float t = (float)r / (m - 1), s = 2.f * i / (n - 1) - 1, y = lerpf(1.055f, 1.345f, t), x = s * lerpf(.155f, .108f, std::pow(t, .7f)), a = angleAt(x, y); const size_t q = b.id(r, i); b.p[q] = settle(at(m_outer, a, y), .010f); b.h[q] = holdOf(m_outer.vertex(a, y)); b.u[q] = x; b.v[q] = y; b.edge[q] = std::min((1 - t) * .3f, (1 - std::fabs(s)) * .12f); b.mid[(size_t)r] = Vec3(0, y, m_cz); }
        sew(b, false, k, 4, -1, 0, .15f); for (float z : { -1.f, 1.f }) lay(round(z, .082f, { { .090f, 1.41f }, { .095f, 1.335f } }), TfCurve{ { 0, .022f }, { 1, .022f } }, .006f, tie);
    }
    std::vector<Spot> round; for (int q = 0; q <= 8; ++q) round.push_back({ lerpf(1.40f, TWO_PI - 1.40f, q / 8.f), 1.058f }); const TfCurve w{ { 0, .023f }, { 1, .023f } }; ribbon(round, w, .008f, tie);
    ribbon({ { PI, 1.055f }, { PI + .12f, .98f }, { PI + .14f, .86f } }, w, .008f, tie); ribbon({ { PI, 1.055f }, { PI - .12f, .98f }, { PI - .10f, .84f } }, w, .008f, tie);
    if (m_o.gloves) return;
    // Two pockets, on the apron's own points.
    const int c0 = C * 3 / 10, c1 = C - 1 - c0, r0 = R * 32 / 100, r1 = R * 60 / 100; for (int s = 0; s < 2; ++s) {
        const int from = s ? (C - 1) / 2 : c0, to = s ? c1 : (C - 1) / 2; Grid p(r1 - r0 + 1, to - from + 1);
        for (int r = r0; r <= r1; ++r) { p.mid[(size_t)(r - r0)] = g.mid[(size_t)r]; for (int i = from; i <= to; ++i) { const size_t q = p.id(r - r0, i - from), o = g.id(r, i); const Vec3 v = g.p[o] - Vec3(0, g.p[o].y, m_cz); p.p[q] = g.p[o] + normalizeSafe(v, Vec3(0, 0, 1)) * .0035f; p.h[q] = g.h[o]; p.u[q] = g.u[o]; p.v[q] = g.v[o]; p.edge[q] = std::min(std::min(i - from, to - i), std::min(r - r0, r1 - r)) * .018f; } }
        sew(p, false, k, 4, -1, 0, .1f);
    }
}

void Atelier::uniforms() {
    const TfOver o = m_o.over; if (o != TfOver::Doorman && o != TfOver::Guard && o != TfOver::ChefWhites && o != TfOver::LabCoat) return;
    auto button = [&](float x, float y, float r, float lift, int m) { Vec3 n; const Vec3 p = settle(at(m_outer, angleAt(x, y), y), lift, &n); ball(p, Vec3(r, r, r * .5f), m, holdNear(p), 2, std::atan2(n.x, n.z)); };
    auto shoulder = [&](int m, float w) { for (float z : { -1.f, 1.f }) { Grid g(6, 5); for (int r = 0; r < 6; ++r) for (int c = 0; c < 5; ++c) { const float x = z * lerpf(.082f, .152f, r / 5.f), zz = -.004f + (c / 4.f - .5f) * w, y = roof(x, zz); const size_t k = g.id(r, c); g.p[k] = Vec3(x, (y > 0 ? y : 1.45f) + (c == 0 || c == 4 ? .001f : .006f), zz); g.h[k] = holdNear(g.p[k]); g.u[k] = zz; g.v[k] = x; g.mid[(size_t)r] = Vec3(x, 1.2f, 0); } sew(g, false, m, 0, -1, 0, .05f); } };
    if (o == TfOver::Doorman) {
        const int gold = metal(kGold), braid = mat(FAB_WEBBING, kGold, kGold, kGold, PAT_NONE, 1, .4f); for (int i = 0; i < 5; ++i) for (float x : { -.062f, .062f }) button(x, 1.36f - .082f * i, .0105f, .003f, gold);
        shoulder(braid, .052f); const TfCurve e{ { .9f, .0035f }, { 1.1f, .0035f } }; for (int s = 0; s < 2; ++s) { sleeve(s, .985f, .997f, e, braid, 0, braid); sleeve(s, 1.008f, 1.014f, e, braid, 0, braid); }
    }
    if (o == TfOver::Guard) {
        const int web = mat(FAB_WEBBING, kBlack), hard = mat(FAB_PLASTIC, kBlack), word = mat(FAB_TWILL, m_o.cTrim.x > .2f ? m_o.cTrim : Vec3(.55f, .55f, .52f)); belt(1.022f, .048f, .005f, web); patch(0, 1.022f, .050f, .044f, .011f, hard, 0, 0);
        shoulder(mat(FAB_TWILL, m_o.cOver * .6f), .046f); patch(.080f, 1.345f, .040f, .046f, .004f, metal(kGold), .3f, 0); patch(-.080f, 1.365f, .074f, .016f, .003f, word, 0, 0); patch(0, 1.345f, .24f, .055f, .008f, word, 0, 4, true);
        for (float x : { -1.3f, 1.3f }) { const float r = m_outer(x, 1.0f) + .022f; const Vec3 p(std::sin(x) * r, .995f, m_cz + std::cos(x) * r); ball(p, Vec3(.030f, .050f, .019f), x > 0 ? hard : web, holdNear(p), 5, x); }
        const Vec3 p = settle(at(m_outer, -.72f, 1.415f), .015f); ball(p, Vec3(.018f, .030f, .011f), hard, holdNear(p), 4, -.6f); ribbon({ { -.72f, 1.40f }, { -1.0f, 1.25f }, { -1.25f, 1.05f } }, TfCurve{ { 0, .006f }, { 1, .006f } }, .004f, hard, -1, 1, 0, .003f);
    }
    if (o == TfOver::ChefWhites) {
        // The front goes across, twice buttoned.
        const int k = mat(FAB_TWILL, m_o.cOver), b = mat(FAB_PLASTIC, m_o.cOver.x > .3f ? m_o.cTrim * .6f : Vec3(.7f, .7f, .68f)), n = m_fine ? 13 : 7, m = m_fine ? 17 : 9; Grid g(m, n);
        for (int r = 0; r < m; ++r) for (int i = 0; i < n; ++i) { const float t = (float)r / (m - 1), s = (float)i / (n - 1), y = lerpf(.90f, 1.462f, t), half = .085f - .035f * rise(.55f, 1, t), x = lerpf(-half, half, s), a = angleAt(x, y); const size_t q = g.id(r, i); g.p[q] = settle(at(m_outer, a, y), i == 0 || i == n - 1 ? .001f : .0045f); g.h[q] = holdOf(m_outer.vertex(a, y)); g.u[q] = x; g.v[q] = y; g.edge[q] = std::min(std::min(s, 1 - s) * .16f, std::min(t, 1 - t) * .55f); g.mid[(size_t)r] = Vec3(0, y, m_cz); }
        sew(g, false, k, 4, -1, 0, .2f); for (int i = 0; i < 5; ++i) for (float x : { -.058f, .058f }) button(x, 1.395f - .075f * i, .009f, .008f, b);
    }
    if (o == TfOver::LabCoat && m_fine) { patch(.088f, 1.345f, .007f, .050f, .008f, mat(FAB_PLASTIC, kBlack), 0, 0); patch(.102f, 1.345f, .007f, .050f, .008f, mat(FAB_PLASTIC, Vec3(.03f, .06f, .30f)), 0, 0); }
}

void Atelier::bags() {
    if (m_o.bag == TfBag::Shoulder || m_o.bag == TfBag::Tote) {
        const bool tote = m_o.bag == TfBag::Tote; const int k = mat(tote ? FAB_CANVAS : FAB_GRAIN, m_o.cBag), dark = mat(tote ? FAB_WEBBING : FAB_LEATHER, m_o.cBag * .75f); const Vec3 half = tote ? Vec3(.040f, .165f, .155f) : Vec3(.048f, .100f, .135f);
        const float y = tote ? 1.035f : 1.085f, x = std::max(m_outer(HALF_PI + .55f, y), m_outer(HALF_PI + .8f, y)) * .86f + half.x + .018f, top = std::max(roof(.118f, 0), 1.40f) + .006f; const TfHold high = holdNear(Vec3(.118f, top, 0)), low = mixHold(holdNear(Vec3(.12f, 1.25f, -.06f)), TfHold::on(m_rig.pelvis), .45f); const Vec3 c(x, y, -.125f);
        ball(c, half, k, low, 6, .25f); if (!tote) ball(c + Vec3(half.x * .8f, half.y * .35f, 0), Vec3(.012f, half.y * .55f, half.z * .97f), dark, low, 6, .25f);
        for (int s = 0; s < 2; ++s) {                                          // two handles over one shoulder
            const Vec3 a = c + Vec3(0, half.y * .9f, half.z * (s ? .55f : -.55f)), b(.118f, top, s ? .012f : -.018f); std::vector<Vec3> l; std::vector<TfHold> h;
            for (int i = 0; i < 9; ++i) { const float t = i / 8.f; Vec3 p = lerp(a, b, t); p.x += .030f * std::sin(PI * t); p.z += (s ? .030f : -.020f) * std::sin(PI * t); l.push_back(p); h.push_back(mixHold(low, high, t)); } l.push_back(Vec3(.105f, top - .004f, s ? .03f : -.045f)); h.push_back(high); tube(l, .0095f, .0035f, dark, h);
        }
    }
    if (m_o.bag == TfBag::CourierBox) {
        const TfHold h = mixHold(holdNear(Vec3(0, 1.38f, -.12f)), holdNear(Vec3(0, 1.15f, -.12f)), .4f); const float d = .165f; const Vec3 c(0, 1.275f, m_cz - m_outer(PI, 1.30f) - d - .012f); ball(c, Vec3(.205f, .215f, d), mat(FAB_NYLON, m_o.cBag, m_o.cBag, m_o.cBag, PAT_NONE, 1, 0, 1.3f), h, 14);
        ball(c + Vec3(0, -.07f, 0), Vec3(.2075f, .014f, d + .0025f), mat(FAB_PLASTIC, Vec3(.72f, .72f, .66f)), h, 14); ball(c + Vec3(0, .212f, 0), Vec3(.207f, .010f, d + .002f), mat(FAB_WEBBING, kBlack), h, 14);
    }
}

} // namespace

bool hidesHair(const Who& w) { const TfHat h = w.wear.hat; return h == TfHat::Hijab || h == TfHat::Turban || h == TfHat::Hood || h == TfHat::Scrub; }

void sewExtras(const HumanRig& rig, const Who& w, int level, Level& out, ClothMats& mats, int firstMat) {
    const TfOutfit& o = w.wear; const TfHat h = o.hat; const TfNeck n = o.neck; const TfOver c = o.over; const TfBag b = o.bag;
    const bool head = o.phones || h == TfHat::Hijab || h == TfHat::Hood || h == TfHat::Turban || h == TfHat::Kufi || h == TfHat::Toque || h == TfHat::Scrub || h == TfHat::Peaked || h == TfHat::Broad || h == TfHat::Flaps || h == TfHat::Muffs;
    const bool neck = n == TfNeck::Lanyard || n == TfNeck::Stethoscope || n == TfNeck::Shawl || n == TfNeck::Tie || n == TfNeck::Scarf || n == TfNeck::LongScarf, over = c == TfOver::Doorman || c == TfOver::Guard || c == TfOver::ChefWhites || c == TfOver::LabCoat, bag = b == TfBag::Shoulder || b == TfBag::Tote || b == TfBag::CourierBox;
    const bool taken = w.woman() && (c == TfOver::Suit || c == TfOver::Blazer || c == TfOver::Overcoat || c == TfOver::Trench || c == TfOver::Peacoat);
    if (taken || b == TfBag::Rucksack || b == TfBag::School || head || neck || over || bag || o.apron || o.whole != TfWhole::None || o.low == TfLow::Leggings || o.low == TfLow::Joggers || o.top == TfTop::Scrubs || o.top == TfTop::Hoodie || o.top == TfTop::Sweater) Atelier(rig, w, level, out, mats, std::min(firstMat, kMats - 1)).work();
}

} // namespace street
} // namespace pm
