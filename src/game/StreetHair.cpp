// Hair of the street: cards along the skull, as many as the distance needs.
//
// A card is a narrow strip the strand shader cuts into a dozen fibres (common.hlsli
// strandCover). Here every hairdo is a rule: where the roots are, which way a lock is
// combed, how far it stands off, what it is tied to. The skull under it was measured on
// the heads of the two residents (first hit of a ray from kMid). Nothing is painted on
// those heads, so the hair has to cover by itself: a layer close to the skin, the hairdo
// over it, and along the hairline short fine hairs, or it would end like a cap.
#include "StreetPeople.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace street {
using namespace tfolk;

namespace {

const Vec3 kMid(0, 1.705f, -.005f);
constexpr float kDeg = 3.14159265f / 180.f;
constexpr int kHead = 6, kNeck = 5, kChest = 4;

// Millimetres from kMid to the skin: rows from 50 degrees below to the crown, columns from the front to the back.
const float kSkull[2][15][13] = { {
    { 102, 107, 127, 116, 109, 103, 99, 99, 101, 103, 103, 99, 96 },
    { 118, 111, 119, 111, 102, 92, 86, 86, 89, 88, 91, 90, 90 },
    { 129, 122, 117, 105, 93, 84, 77, 79, 80, 81, 82, 85, 86 },
    { 137, 112, 113, 97, 86, 78, 76, 75, 75, 78, 81, 82, 82 },
    { 115, 100, 108, 90, 81, 77, 77, 74, 75, 78, 81, 81, 81 },
    { 108, 106, 106, 87, 80, 78, 77, 76, 77, 80, 83, 84, 83 },
    { 110, 110, 101, 87, 80, 79, 80, 80, 80, 83, 86, 87, 86 },
    { 109, 107, 99, 88, 81, 80, 81, 82, 84, 86, 88, 89, 88 },
    { 107, 105, 99, 91, 84, 81, 82, 85, 88, 90, 91, 90, 89 },
    { 104, 103, 99, 93, 87, 85, 85, 89, 92, 94, 93, 92, 91 },
    { 101, 100, 98, 94, 90, 88, 89, 92, 94, 95, 95, 94, 93 },
    { 98, 98, 97, 95, 93, 92, 92, 93, 95, 96, 96, 95, 95 },
    { 96, 96, 96, 95, 94, 94, 94, 94, 95, 95, 95, 95, 95 },
    { 95, 95, 95, 95, 95, 94, 94, 94, 95, 95, 95, 95, 95 },
    { 94, 94, 94, 94, 94, 94, 94, 94, 94, 94, 94, 94, 94 } }, {
    { 100, 105, 118, 108, 100, 93, 91, 92, 92, 96, 98, 95, 94 },
    { 112, 110, 116, 107, 96, 87, 81, 81, 82, 84, 88, 88, 89 },
    { 128, 121, 117, 103, 91, 81, 74, 74, 76, 78, 81, 84, 85 },
    { 134, 115, 113, 95, 83, 75, 73, 71, 73, 77, 80, 81, 82 },
    { 110, 100, 107, 87, 77, 73, 73, 71, 72, 76, 80, 81, 81 },
    { 103, 105, 103, 84, 76, 74, 73, 73, 75, 78, 82, 83, 83 },
    { 108, 109, 99, 84, 77, 75, 76, 77, 78, 81, 85, 86, 86 },
    { 111, 108, 98, 85, 78, 76, 77, 79, 81, 84, 87, 88, 87 },
    { 109, 107, 98, 88, 81, 78, 79, 82, 85, 88, 89, 89, 88 },
    { 105, 103, 97, 90, 84, 81, 82, 85, 89, 91, 91, 90, 90 },
    { 101, 100, 96, 92, 88, 86, 86, 88, 90, 92, 92, 92, 91 },
    { 97, 96, 95, 93, 91, 89, 89, 90, 91, 92, 92, 92, 92 },
    { 94, 94, 93, 92, 92, 91, 91, 91, 91, 92, 92, 92, 92 },
    { 92, 92, 92, 92, 92, 91, 91, 91, 91, 91, 91, 91, 91 },
    { 91, 91, 91, 91, 91, 91, 91, 91, 91, 91, 91, 91, 91 } } };

float hash(uint32_t a, uint32_t b) { uint32_t h = a * 2654435761u ^ (b + 0x9E3779B9u) * 2246822519u; h ^= h >> 15; h *= 3266489917u; h ^= h >> 13; return (h & 0xFFFFFF) / 16777215.f; }
float bell(float x, float w) { x /= w; return std::exp(-x * x); }
float rise(float a, float b, float x) { const float t = saturate((x - a) / (b - a)); return t * t * (3 - 2 * t); }
Vec3 across(const Vec3& d, const Vec3& n) { return d - n * dot(d, n); }          // what of d lies in the surface

struct Skull {
    int w;
    float radius(float az, float el) const {        // az from the front, 0 .. 180, el up
        const float x = clampf(az / 15.f, 0.f, 11.999f), y = clampf((el + 50.f) / 10.f, 0.f, 13.999f); const int i = (int)x, j = (int)y; const float u = x - i, v = y - j;
        const auto& r = kSkull[w]; return .001f * lerpf(lerpf(r[j][i], r[j][i + 1], u), lerpf(r[j + 1][i], r[j + 1][i + 1], u), v);
    }
    static void angles(const Vec3& d, float& az, float& el) { az = std::atan2(std::fabs(d.x), d.z) / kDeg; el = std::asin(clampf(d.y, -1.f, 1.f)) / kDeg; }
    float line(float az) const {                    // where the hair begins
        static const TfCurve man{ { 0, 33 }, { 20, 33 }, { 38, 31 }, { 50, 25 }, { 58, 14 }, { 66, 4 }, { 74, -7 }, { 82, -4 }, { 90, 8 }, { 106, 9 }, { 118, -3 }, { 132, -26 }, { 150, -38 }, { 180, -40 } };
        static const TfCurve woman{ { 0, 31 }, { 20, 29 }, { 36, 25 }, { 48, 17 }, { 58, 8 }, { 67, 0 }, { 75, -8 }, { 83, -4 }, { 91, 7 }, { 106, 8 }, { 118, -4 }, { 132, -27 }, { 150, -40 }, { 180, -43 } };
        return w ? woman(az) : man(az);
    }
    Vec3 at(const Vec3& d, float h) const { float az, el; angles(d, az, el); return kMid + d * (radius(az, el) + h); }
    // The head, the neck and the shoulders with a coat on them: hair stays outside.
    void keepOut(Vec3& p, float h) const {
        const Vec3 d = p - kMid; const float r = length(d);
        if (r > 1e-5f && p.y > 1.61f) { float az, el; angles(d * (1 / r), az, el); const float s = radius(az, std::max(el, -50.f)) + h; if (r < s) p = kMid + d * (s / r); }
        if (p.y >= 1.64f) return;
        static const TfCurve back{ { 1.30f, .162f }, { 1.38f, .155f }, { 1.44f, .140f }, { 1.49f, .112f }, { 1.53f, .088f }, { 1.57f, .074f }, { 1.62f, .076f } };
        static const TfCurve front{ { 1.30f, .150f }, { 1.38f, .138f }, { 1.44f, .112f }, { 1.49f, .078f }, { 1.53f, .056f }, { 1.57f, .050f }, { 1.62f, .050f } };
        static const TfCurve wide{ { 1.30f, .26f }, { 1.44f, .24f }, { 1.475f, .19f }, { 1.50f, .125f }, { 1.53f, .082f }, { 1.57f, .066f }, { 1.62f, .066f } };
        const float a = wide(p.y) + h, b = (p.z < 0 ? back(p.y) : front(p.y)) + h, x = p.x / a, z = (p.z + .004f) / b, k = std::sqrt(x * x + z * z);
        if (k >= 1 || k < 1e-4f) return;
        if (p.y < 1.52f) { const float need = std::sqrt(std::max(1 - x * x, 0.f)); p.z = (p.z < 0 ? -need : need) * b - .004f; }      // off a shoulder to the front or the back, not out over the arm
        else { p.x /= k; p.z = (p.z + .004f) / k - .004f; }
    }
    Vec3 out(const Vec3& p) const { return normalizeSafe(p - Vec3(0, std::min(p.y, kMid.y), kMid.z), Vec3(0, 1, 0)); }
};

class Comb {
public:
    Skull s; uint32_t salt; bool near_; std::vector<SkinVertex>& v; std::vector<uint32_t>& i; int card = 0;
    float cut = 1, from = 0;                                                     // what part of a grown lock a card shows: to its thin tip at 1, cut straight at .7; from .13 without the loose roots
    Comb(const Who& w, int level, std::vector<SkinVertex>& v_, std::vector<uint32_t>& i_) : s{ w.woman() ? 1 : 0 }, salt((uint32_t)w.look * 7919u + w.salt), near_(level <= 1), v(v_), i(i_) {}
    int n(int fine, int coarse) const { return near_ ? fine : coarse; }
    float n(float fine, float coarse) const { return near_ ? fine : coarse; }
    float own(uint32_t k) const { return hash(salt, 1000 + k); }                  // of this person, 0..1
    float lot(int k, uint32_t what) const { return hash(salt + (uint32_t)k * 131u, what); }

    // Roots spread evenly above the hairline, which wavers a little; `ok` may leave some out.
    template <class G, class F> void roots(int count, G&& ok, F&& each) {
        int k = 0; const int all = (int)(count * 1.75f);                         // the hair covers four sevenths of the ball
        for (int a = 0; a < all; ++a) {
            const float y = 1 - 2 * (a + .5f) / all, t = 2.39996323f * a + 6.f * own(90), r = std::sqrt(std::max(1 - y * y, 0.f));
            const Vec3 d = normalize(Vec3(std::cos(t) * r, y, std::sin(t) * r) + Vec3(lot(a, 1) - .5f, lot(a, 2) - .5f, lot(a, 3) - .5f) * .10f);
            float az, el; Skull::angles(d, az, el); const float up = el - s.line(az) - 2.5f * (lot(a, 4) - .4f); if (up < 0 || !ok(d, az, el, up)) continue;
            each(k++, d, az, el, up);
        }
    }

    // A strip through these points, `tip` of the width at its end.
    void strip(const std::vector<Vec3>& p, float wide, float tip, float ao, float lay = 0, const Vec3* facing = nullptr) {
        const int m = (int)p.size(); if (m < 2) return; const uint32_t base = (uint32_t)v.size(); float len = 0; for (int k = 1; k < m; ++k) len += length(p[(size_t)k] - p[(size_t)k - 1]);
        float at = 0; const float roll = (hash((uint32_t)card * 77u + salt, 5) - .5f) * .5f + lay * 1.4f;
        for (int k = 0; k < m; ++k) {
            const Vec3 q = p[(size_t)k], along = normalizeSafe(p[(size_t)std::min(k + 1, m - 1)] - p[(size_t)std::max(k - 1, 0)], Vec3(0, -1, 0)); if (k) at += length(q - p[(size_t)k - 1]);
            const Vec3 o = facing ? *facing : s.out(q); Vec3 side = normalizeSafe(cross(along, o), Vec3(1, 0, 0)); Vec3 nn = normalizeSafe(cross(side, along), o); if (dot(nn, o) < 0) nn = nn * -1.f;
            side = normalize(side * std::cos(roll) + nn * std::sin(roll)); const Vec3 up = normalizeSafe(o * .75f + across(o, along) * .5f, o);
            const float t = len > 1e-6f ? at / len : 0, half = wide * .5f * lerpf(1.f, tip, t * t) * (k == 0 ? .8f : 1.f);
            for (int e = 0; e < 2; ++e) {
                SkinVertex x; x.pos = q + side * (e ? half : -half); x.nrm = normalize(up + side * (e ? .38f : -.38f)); x.col = Vec3(lerpf(from, cut, t), len, card + (e ? .90f : .02f)); hold(x, q);
                x.mat[0] = 196; x.mat[1] = 0; x.mat[2] = (uint8_t)std::lround(255 * clampf(ao, .2f, 1.f)); x.mat[3] = 106; x.uv[0] = x.uv[1] = .5f;
                x.tan[0] = (int8_t)std::lround(side.x * 127); x.tan[1] = (int8_t)std::lround(side.y * 127); x.tan[2] = (int8_t)std::lround(side.z * 127); x.tan[3] = 127; v.push_back(x);
            }
            if (k) { const uint32_t a = base + (uint32_t)(k - 1) * 2, q6[6] = { a, a + 1, a + 2, a + 1, a + 3, a + 2 }; i.insert(i.end(), q6, q6 + 6); }
        }
        ++card;
    }
    static void hold(SkinVertex& x, const Vec3& q) {        // what hangs low goes with the neck and the chest
        const float low = rise(1.600f, 1.500f, q.y), lower = rise(1.52f, 1.40f, q.y); const int c = (int)std::lround(255 * low * lower * .85f), k = (int)std::lround(255 * low * (1 - lower) * .7f);
        x.bone[0] = kHead; x.bone[1] = kNeck; x.bone[2] = kChest; x.bone[3] = 0; x.weight[0] = (uint8_t)(255 - c - k); x.weight[1] = (uint8_t)k; x.weight[2] = (uint8_t)c; x.weight[3] = 0;
    }

    // A lock that grows out of the head and is combed as it goes: `way(p, t)` where to, `lift(t)` how far off.
    template <class W, class L> std::vector<Vec3> grow(const Vec3& d, float len, int segs, W&& way, L&& lift, float fall = 0) const {
        std::vector<Vec3> p; p.reserve((size_t)segs + 1); Vec3 q = s.at(d, lift(0.f)); p.push_back(q); Vec3 dir = way(q, 0.f); const float step = len / segs;
        for (int k = 1; k <= segs; ++k) {
            const float t = (float)k / segs, h = lift(t); const Vec3 o = s.out(q), go = way(q, t); dir = normalizeSafe(lerp(dir, go, .6f) + Vec3(0, -fall * t, 0), go);
            if (q.y > 1.60f) dir = normalizeSafe(across(dir, o), dir);
            q = q + dir * step;
            if (q.y > 1.60f) {      // along the head it keeps its height, further down it hangs
                const Vec3 e = q - kMid; const float r = length(e); float az, el; Skull::angles(e * (1 / r), az, el); if (el > -20.f || fall <= 0) { const float want = s.radius(az, el) + h; q = kMid + e * (lerpf(r, want, r < want ? 1.f : .75f) / r); }
            }
            s.keepOut(q, h); p.push_back(q);
        }
        return p;
    }
    // Waves and curls, put on afterwards: off the line by `size`, `turns` to the lock.
    void curl(std::vector<Vec3>& p, float size, float turns, float phase, bool round) const {
        const int m = (int)p.size(); const std::vector<Vec3> a = p;
        for (int k = 1; k < m; ++k) {
            const float t = (float)k / (m - 1), f = 6.2832f * turns * t + phase, g = size * rise(0, .3f, t); const Vec3 along = normalizeSafe(a[(size_t)std::min(k + 1, m - 1)] - a[(size_t)k - 1], Vec3(0, -1, 0)), o = s.out(a[(size_t)k]), side = normalizeSafe(cross(along, o), Vec3(1, 0, 0));
            p[(size_t)k] = a[(size_t)k] + side * (g * std::sin(f)) + o * (round ? g * (.6f + .6f * std::cos(f)) : g * .5f * std::sin(f + 1.1f)); s.keepOut(p[(size_t)k], .002f);
        }
    }

    // Close to the skin, dark, so that no scalp shows between the locks. Combed like the rest it is bare
    // where the hair parts, at a crown or a parting: there (`seam`) a second lot lies across it.
    template <class G, class W, class S> void under(int fine, int coarse, G&& ok, W&& way, S&& seam) {
        cut = .40f;
        roots(n(fine, coarse), ok, [&](int k, const Vec3& d, float, float, float up) {
            auto p = grow(d, n(.036f, .046f) * lerpf(.35f, 1.f, rise(0, 16, up)), 3, [&](const Vec3& q, float) { return way(q); }, [&](float) { return .0020f; }); strip(p, n(.0190f, .0330f) * slim(up), 1.f, .45f + .1f * lot(k, 71)); });
        from = .13f;
        roots(n(700, 260), ok, [&](int k, const Vec3& d, float, float, float up) {
            if (up < 4 || !seam(s.at(d, 0))) return; const float sg = lot(k, 72) < .5f ? -1.f : 1.f, len = n(.026f, .036f); const Vec3 d0 = normalize(d - across(Vec3(sg, 0, 0), d) * (len * 5));
            auto p = grow(d0, len, 2, [&](const Vec3& q, float) { return normalizeSafe(across(Vec3(sg, 0, 0), s.out(q)), Vec3(0, 1, 0)); }, [&](float) { return .0013f; }); strip(p, n(.0110f, .0230f), 1.f, .40f + .1f * lot(k, 73)); });
        cut = 1; from = 0;
    }
    static float slim(float up) { return lerpf(.34f, 1.f, rise(0, 12, up)); }     // cards by the hairline are fine ones
    // The first hairs along the hairline: short, fine, thinning out towards the skin.
    template <class G, class W> void edge(int count, float len, G&& ok, W&& way) {
        if (!near_) count = count / 4;
        for (int k = 0; k < count; ++k) {
            const float az = 180.f * (k + lot(k, 81)) / count, sg = lot(k, 82) < .5f ? -1.f : 1.f, el = s.line(az) - 3.f + 7.f * lot(k, 83); const Vec3 d(sg * std::sin(az * kDeg) * std::cos(el * kDeg), std::sin(el * kDeg), std::cos(az * kDeg) * std::cos(el * kDeg)); if (!ok(d, az, el, 0.f)) continue;
            auto p = grow(d, len * (.6f + .7f * lot(k, 84)), 2, [&](const Vec3& q, float) { return normalizeSafe(way(q) + Vec3(lot(k, 85) - .5f, lot(k, 86) - .5f, lot(k, 87) - .5f) * .5f, Vec3(0, 1, 0)); }, [&](float t) { return .0006f + .0025f * t; }); strip(p, n(.0032f, .011f), .5f, .9f);
        }
    }

    // Everything drawn tight to one point: a tail, a bun, two plaits. `half`: which side of the head, 0 both.
    void pulled(const Vec3& tie, int count, float half = 0) {
        auto mine = [&](const Vec3& d, float, float, float) { return half == 0 || d.x * half >= .003f; };
        auto way = [&](const Vec3& q) { return normalizeSafe(across(tie - normalizeSafe(q - kMid, tie), s.out(q)), Vec3(0, 1, 0)); };
        under(count / 2, count / 2, mine, way, [&](const Vec3& q) { return half != 0 && std::fabs(q.x) < .014f; }); edge(half == 0 ? 600 : 520, .026f, mine, way); const uint32_t more = half > 0 ? 300 : 0;
        roots(count, mine, [&](int k, const Vec3& d, float, float, float up) {
            const float far_ = std::acos(clampf(dot(d, tie), -1.f, 1.f)), arc = std::min(1.f, (.075f + .03f * lot(k, 11 + more)) / std::max(far_ * .090f, .001f)), layer = lot(k, 12 + more); const int seg = n(4, 3); std::vector<Vec3> p;
            for (int a = 0; a <= seg; ++a) { const float t = arc * a / seg; p.push_back(s.at(normalizeSafe(lerp(d, tie, t), d), .001f + .0065f * (.3f + .7f * layer) * (a == 0 ? .5f * rise(0, 12, up) : 1.f) + .006f * rise(.35f, .05f, far_ * (1 - t)))); }
            strip(p, n(.0095f, .0190f) * slim(up), .8f, .62f + .38f * layer);
        });
    }
    void ball(const Vec3& c, float r, float flat, const Vec3& out, int count, float wide) {
        const Vec3 u = normalizeSafe(cross(out, Vec3(0, .3f, 1)), Vec3(1, 0, 0)), w = cross(out, u); cut = .5f;
        for (int k = 0; k < count; ++k) {
            const float t0 = 6.2832f * lot(k, 21), y0 = 1.9f * (lot(k, 22) - .35f), sweep = 1.5f + .8f * lot(k, 23), tilt = .7f * (lot(k, 24) - .5f), lay = .90f + .14f * lot(k, 25); std::vector<Vec3> p; const int seg = n(5, 3);
            for (int a = 0; a <= seg; ++a) { const float t = t0 + sweep * a / seg, y = clampf(y0 + tilt * (2.f * a / seg - 1), -.8f, .97f), q = std::sqrt(1 - y * y); p.push_back(c + (u * (std::cos(t) * q) + w * (std::sin(t) * q) + out * (y * flat)) * (r * lay)); }
            const Vec3 face = normalizeSafe(p[(size_t)seg / 2] - c, out); strip(p, wide, .9f, .50f + .5f * rise(.90f, 1.04f, lay), 0, &face);
        }
        cut = 1;
    }
    // A tail: many locks out of one tie, over the back or a shoulder.
    void tail(const Vec3& from, const Vec3& out, float len, float r0, float r1, int count, float wide, float wave) {
        const Vec3 u = normalizeSafe(cross(out, Vec3(0, 1, 0)), Vec3(1, 0, 0)); cut = .85f;
        for (int k = 0; k < count; ++k) {
            const float a = 6.2832f * lot(k, 31), q = std::sqrt(lot(k, 32)), l = len * (.72f + .30f * lot(k, 33)); const int seg = n(8, 6); std::vector<Vec3> p; Vec3 c = from, dir = out;
            for (int b = 0; b <= seg; ++b) {
                const float t = (float)b / seg, r = lerpf(.009f, lerpf(r0, r1, t), rise(0, .22f, t)) * (1 - .35f * rise(.7f, 1.f, t)); const Vec3 v2 = normalizeSafe(cross(dir, u), out);
                Vec3 x = c + (u * std::cos(a) + v2 * std::sin(a)) * (q * r) + u * (wave * std::sin(13.f * t + a * .3f)); s.keepOut(x, .003f + .6f * r * (1 + q * std::sin(a))); p.push_back(x);
                dir = normalize(lerp(dir, Vec3(0, -1, 0), std::min(1.f, 4.6f / seg))); c = c + dir * (l / seg);
            }
            const Vec3 face = normalizeSafe(u * std::cos(a) + (out + Vec3(0, .4f, 0)) * (std::sin(a) * .9f) + out * .25f, out); strip(p, wide, .55f, .55f + .45f * q, 0, &face);
        }
        cut = 1;
    }
    // Three strands over and under each other along the curve a, b, c.
    void plait(const Vec3& a, const Vec3& b, const Vec3& c, float r, int turns, bool tight) {
        const int seg = near_ ? turns * (tight ? 2 : 4) : std::max(turns, 5); cut = .42f; from = .13f;
        for (int k = 0; k < 3; ++k) for (int back = 0; back < (near_ && !tight ? 2 : 1); ++back) {
            std::vector<Vec3> p; Vec3 face0(0, 0, 1);
            for (int e = 0; e <= seg; ++e) {
                const float t = (float)e / seg, f = 6.2832f * (turns * t * .5f + k / 3.f), g = r * (1 - .35f * t) * rise(-.08f, .06f, t); const Vec3 q = a * ((1 - t) * (1 - t)) + b * (2 * t * (1 - t)) + c * (t * t);
                const Vec3 along = normalizeSafe((b - a) * (1 - t) + (c - b) * t, Vec3(0, -1, 0)), o = s.out(q), side = normalizeSafe(cross(along, o), Vec3(1, 0, 0)); Vec3 front = normalizeSafe(cross(side, along), o); if (dot(front, o) < 0) front = front * -1.f; if (e == seg / 2) face0 = front;
                p.push_back(q + side * (g * .72f * std::sin(f)) + front * (g * (.42f * std::sin(2 * f) + (back ? -.45f : .40f))));
            }
            strip(p, r * 1.55f, .75f, back ? .55f : .92f, 0, &face0);
        }
        cut = 1; from = 0; if (tight) return; const Vec3 down = normalizeSafe(c - b, Vec3(0, -1, 0));
        for (int k = 0; k < n(8, 3); ++k) { std::vector<Vec3> p; for (int e = 0; e < 3; ++e) p.push_back(c + down * (.016f * e) + Vec3(lot(k, 41) - .5f, 0, lot(k, 42) - .5f) * (.010f + .008f * e)); strip(p, r * .8f, .4f, .9f); }
    }
    // One rope of hair, round: cards about its middle.
    void rope(const std::vector<Vec3>& p, float r, float ao, int sides) {
        const int m = (int)p.size(); const Vec3 face = s.out(p[(size_t)m / 2]), along = normalizeSafe(p[(size_t)m - 1] - p[0], Vec3(0, -1, 0)), side = normalizeSafe(cross(along, face), Vec3(1, 0, 0)); cut = .55f; from = .13f;
        for (int k = 0; k < sides; ++k) {
            const float a = 6.2832f * k / sides; const Vec3 off = face * std::cos(a) + side * std::sin(a); std::vector<Vec3> q;
            for (int e = 0; e < m; ++e) q.push_back(p[(size_t)e] + off * (r * (.55f + .16f * std::sin(e * 2.4f + k + p[0].x * 300)))); strip(q, r * 2.0f, .85f, ao * (.72f + .28f * std::max(std::cos(a), 0.f)), 0, &off);
        }
        cut = 1; from = 0;
    }
};

const auto kAll = [](const Vec3&, float, float, float) { return true; };

} // namespace

void growHair(const Who& w, int level, std::vector<SkinVertex>& v, std::vector<uint32_t>& i) {
    const TfHairdo kind = w.person.hair; if (kind == TfHairdo::Bald) return;
    Comb c(w, level, v, i); const bool woman = w.woman(), near_ = c.near_;
    const float part = (c.own(1) < .5f ? -1.f : 1.f), vol = .80f + .45f * c.own(2), longer = .88f + .26f * c.own(3), mess = c.own(4);
    const Vec3 crown = normalize(Vec3(.10f * part, .84f, -.50f));
    auto atCrown = [&](const Vec3& q) { return length(q - c.s.at(crown, 0)) < .030f; };

    // Away from the crown of the head: forward over the brow, down at the sides and behind.
    auto whorl = [&](const Vec3& p, float forward) {
        const Vec3 o = c.s.out(p), d = normalizeSafe(p - kMid, o), g = normalizeSafe(across(d - crown, o), Vec3(0, 0, 1));
        return normalizeSafe(across(g + Vec3(0, -.35f, forward * (.25f + .75f * std::max(o.y, 0.f))), o), g);
    };
    struct Crop { float len, lift, forward, jitter, curl, turns, sides, sweep, fade; };
    auto cropped = [&](int fine, int coarse, float wideFine, float wideCoarse, const Crop& m, bool base = true) {
        auto way = [&](const Vec3& q) { const Vec3 o = c.s.out(q); return normalizeSafe(whorl(q, m.forward) + across(Vec3(m.sweep * part, 0, 0), o) * rise(.3f, .8f, o.y), Vec3(0, 0, 1)); };
        if (base) c.under(330, 110, kAll, way, atCrown); c.edge(460, std::min(.018f, m.len * .8f), kAll, way);
        c.roots(c.n(fine, coarse), kAll, [&](int k, const Vec3& d, float az, float el, float up) {
            const float top = rise(8, 48, el), layer = c.lot(k, 6), low = rise(50, 70, az), l = m.len * lerpf(m.sides, 1.f, top) * (.75f + .5f * c.lot(k, 7)) * lerpf(lerpf(.50f, m.fade, low), 1.f, rise(0, lerpf(14, 30, low), up)); const Vec3 off(c.lot(k, 8) - .5f, c.lot(k, 9) - .5f, c.lot(k, 10) - .5f);
            const float h = m.lift * lerpf(.35f, 1.f, top) * (.25f + .75f * layer) * lerpf(.35f, 1.f, rise(0, 12, up));
            auto p = c.grow(d, l, m.turns > 1 ? c.n(7, 4) : c.n(4, 3), [&](const Vec3& q, float) { return normalizeSafe(way(q) + off * m.jitter, Vec3(0, 0, 1)); }, [&](float t) { return .0015f + h * rise(-.15f, .55f, t) * (1 - .45f * t * t); });
            if (m.curl > 0) c.curl(p, m.curl * (.7f + .6f * c.lot(k, 13)), m.turns, 6.28f * c.lot(k, 14), true);
            c.cut = m.turns > 1 ? .62f : .9f;
            c.strip(p, (near_ ? wideFine : wideCoarse) * Comb::slim(up), .75f, .55f + .45f * layer, .25f * m.jitter * (c.lot(k, 15) - .5f));
        });
        c.cut = 1;
    };
    // Down from a parting, over the ears, on to the shoulders.
    const float parting = part * (.006f + .024f * c.own(5));
    auto combed = [&](const Vec3& q) { return normalizeSafe(across(Vec3(q.x > parting ? 1.f : -1.f, -.35f, -.45f), c.s.out(q)), Vec3(0, -1, 0)); };
    auto atParting = [&](const Vec3& q) { return std::fabs(q.x - parting) < .016f; };
    auto hanging = [&](int fine, int coarse, float endY, float lift, float wave, float turns, float flick, bool fringe, float blunt, bool base = true) {
        if (base) { c.under(330, 110, kAll, combed, atParting); c.edge(460, .024f, kAll, combed); }
        c.cut = blunt;
        c.roots(c.n(fine, coarse), kAll, [&](int k, const Vec3& d, float az, float el, float up) {
            const Vec3 root = c.s.at(d, 0); const float side = root.x > parting ? 1.f : -1.f, layer = c.lot(k, 6), end = endY + .05f * (c.lot(k, 7) - .4f), l = std::max((root.y - end) * 1.12f + .045f * rise(20, 80, el), .05f);
            const bool bang = fringe && az < 48 && el < 64; const float back = .30f + .55f * (1 - bell(az - 20, 45)) + .1f * layer, h = lift * (.3f + .7f * layer) * lerpf(.35f, 1.f, rise(0, 16, up));
            auto way = [&](const Vec3& q, float t) {
                const Vec3 o = c.s.out(q); if (bang) return normalizeSafe(across(Vec3(.10f * side, -1, .55f), o), Vec3(0, -1, 0));
                const float hang = rise(1.765f, 1.695f, q.y); Vec3 g = lerp(across(Vec3(side, -.15f, -back * .8f), o), Vec3(0, -1, -.10f * rise(1.70f, 1.62f, q.y)), hang);
                if (hang > .5f && q.z > .012f) g = g + Vec3(0, 0, -1.1f * rise(1.60f, 1.70f, q.y));      // off the face, behind the cheekbone
                if (t > .7f) g = g + across(o, g) * (flick * (t - .7f) * 3);
                return normalizeSafe(g, Vec3(0, -1, 0)); };
            auto p = c.grow(d, bang ? .036f + .040f * rise(22, 60, el) + .010f * c.lot(k, 9) : l, bang ? c.n(4, 3) : c.n(9, 6), way, [&](float t) { return .002f + h * (bang ? .35f : 1.f) * rise(-.1f, .35f, t) + (bang ? .003f * t : 0.f); }, bang ? .1f : .7f);
            if (wave > 0 && !bang) c.curl(p, wave * (.7f + .5f * c.lot(k, 13)), turns, az * .06f + .9f * c.lot(k, 14), turns > 2.5f);
            c.strip(p, c.n(.0125f, .027f) * (bang ? 1.f : std::min(Comb::slim(up), lerpf(.45f, 1.f, rise(0, .020f, std::fabs(root.x - parting))))), .72f, .50f + .5f * layer);
        });
        c.cut = 1;
    };

    switch (kind) {
    case TfHairdo::Buzz: cropped(800, 220, .0080f, .0180f, { .013f, .0030f, .3f, .3f, 0, 0, .9f, 0, .6f }); break;
    case TfHairdo::Short: cropped(820, 250, .0092f, .0195f, { .040f * longer, .0125f * vol, -.35f + 1.1f * c.own(9), .35f + .4f * mess, 0, 0, .5f, .9f, .35f }); break;
    case TfHairdo::Pixie: cropped(820, 250, .0092f, .0195f, { .054f * longer, .0135f * vol, .7f, .35f + .4f * mess, 0, 0, .75f, .9f, .5f }); break;
    case TfHairdo::Tousled: cropped(850, 250, .0092f, .0200f, { .060f * longer, .0230f * vol, .5f, 1.1f, .0040f, .8f, .62f, .4f, .45f }); break;
    case TfHairdo::Curly: {
        const bool falls = woman && w.person.fig.age < 60;
        cropped(falls ? 640 : 720, falls ? 190 : 230, .0100f, .0230f, { (woman ? .080f : .058f) * longer, (woman ? .034f : .026f) * vol, .3f, .9f, .0075f, 1.5f, woman ? 1.f : .7f, .2f, .45f });
        if (falls) hanging(150, 50, 1.565f, .030f * vol, .0100f, 3.2f, 0, false, .7f, false);
        break;
    }
    case TfHairdo::Afro: {
        // A cloud: coils that lie in shells, the outermost sticking out of it.
        const float big = (woman ? .054f : .043f) * (.75f + .6f * c.own(6)); auto way = [&](const Vec3& q) { return whorl(q, 0); }; c.under(330, 110, kAll, way, atCrown); c.edge(360, .010f, kAll, way);
        c.roots(c.n(1700, 420), kAll, [&](int k, const Vec3& d, float az, float el, float up) {
            const float shell = std::pow(c.lot(k, 6), .55f), h = big * shell * lerpf(.18f, 1.f, rise(-1, 24, up)) * lerpf(.72f, 1.f, rise(-20, 40, el)) * (.92f + .16f * std::sin(az * .11f + el * .13f + 6 * c.own(7)));
            const float a = 6.2832f * c.lot(k, 8), l = c.n(.018f, .028f), stand = .25f + .55f * c.lot(k, 9); const Vec3 u = normalizeSafe(cross(d, Vec3(.2f, .3f, 1)), Vec3(1, 0, 0)), w2 = cross(d, u), q = c.s.at(d, h * .92f), dir = normalize(u * std::cos(a) + w2 * std::sin(a) + d * stand), bend = cross(d, dir);
            std::vector<Vec3> p; const int seg = c.n(3, 2); for (int e = 0; e <= seg; ++e) { const float t = (float)e / seg - .5f; p.push_back(q + dir * (l * t) + bend * (l * .85f * (t * t * 4 - .5f)) - d * (l * 1.4f * t * t)); }
            c.strip(p, c.n(.0085f, .0260f), .8f, .58f + .42f * shell * shell, 0, &d);
        });
        break;
    }
    case TfHairdo::SidePart: case TfHairdo::Quiff: {
        const bool quiff = kind == TfHairdo::Quiff; const float at = -part * .030f;
        auto comb = [&](const Vec3& q, bool over) {
            const Vec3 o = c.s.out(q); float az, el; Skull::angles(normalizeSafe(q - kMid, o), az, el); const Vec3 g = quiff ? across(Vec3(.30f * part, .10f, -1), o) : across(Vec3(part * (over ? 1.f : -1.f), -.1f, over ? .05f : -.25f), o);
            return normalizeSafe(lerp(whorl(q, -.3f), normalizeSafe(g, o), rise(18, 42, el)), Vec3(0, -1, 0)); };
        auto side = [&](const Vec3& q) { return comb(q, (q.x - at) * part > 0); }; c.under(330, 110, kAll, side, [&](const Vec3& q) { return atCrown(q) || (!quiff && std::fabs(q.x - at) < .016f && q.y > 1.75f); }); c.edge(460, .017f, kAll, side);
        c.roots(c.n(820, 250), kAll, [&](int k, const Vec3& d, float az, float el, float up) {
            const Vec3 root = c.s.at(d, 0), off = Vec3(c.lot(k, 8) - .5f, c.lot(k, 9) - .5f, c.lot(k, 10) - .5f) * .22f; const float layer = c.lot(k, 6), top = rise(18, 42, el), fore = top * rise(120, 40, az); const bool over = (root.x - at) * part > 0;
            const float l = lerpf(.026f, quiff ? .080f : .072f, top) * longer * (.8f + .35f * c.lot(k, 7)), h = lerpf(.0045f, quiff ? .010f + .015f * fore : .012f, top) * (.25f + .75f * layer) * vol * lerpf(quiff ? .5f : .35f, 1.f, rise(0, 12, up)) * (quiff ? 1.f : rise(-.008f, .016f, std::fabs(root.x - at)) + .1f);
            auto p = c.grow(d, l, c.n(5, 3), [&](const Vec3& q, float) { return normalizeSafe(comb(q, over) + off, Vec3(0, -1, 0)); }, [&](float t) { return .0015f + h * (quiff ? std::sin(3.14159f * std::pow(t, .75f)) + .22f : rise(-.2f, .5f, t) * (1 - .3f * t)); });
            c.strip(p, c.n(.0092f, .0200f) * std::min(Comb::slim(up), quiff ? 1.f : lerpf(.5f, 1.f, rise(0, .018f, std::fabs(root.x - at)))), .75f, .55f + .45f * layer);
        });
        break;
    }
    case TfHairdo::Bob: hanging(500, 125, 1.578f - .02f * c.own(6), .026f * vol, 0, 0, -1.f, w.person.fig.age < 45 && c.own(8) < .6f, .66f); break;
    case TfHairdo::Long: hanging(480, 125, 1.395f + .06f * c.own(6), .024f * vol, .0030f, 1.1f, 0, c.own(8) < .22f, .82f); break;
    case TfHairdo::Wavy: hanging(480, 125, 1.440f + .06f * c.own(6), .030f * vol, .0105f, 2.3f, .3f, false, .9f); break;
    case TfHairdo::Ponytail: {
        const Vec3 tie = normalize(Vec3(0, .10f + .45f * c.own(6), -1)); c.pulled(tie, c.n(620, 210)); const Vec3 at = c.s.at(tie, .010f);
        c.ball(at + tie * .004f, .0125f, .8f, tie, c.n(16, 5), c.n(.007f, .014f)); c.tail(at + tie * .008f, normalize(tie + Vec3(0, .15f, 0)), .19f + .10f * c.own(7), .021f, .027f, c.n(110, 26), c.n(.0105f, .0240f), .003f);
        break;
    }
    case TfHairdo::Pigtails:
        for (int e = 0; e < 2; ++e) {
            const float side = e ? 1.f : -1.f; const Vec3 tie = normalize(Vec3(side, .12f, -.55f)); c.pulled(tie, c.n(620, 210), side); const Vec3 at = c.s.at(tie, .010f);
            c.ball(at, .012f, .8f, tie, c.n(12, 4), c.n(.007f, .014f)); c.tail(at + tie * .006f, normalize(tie + Vec3(side * .5f, .25f, 0)), .15f + .06f * c.own(7), .019f, .024f, c.n(64, 16), c.n(.0105f, .0240f), .003f);
        }
        break;
    case TfHairdo::Bun: case TfHairdo::TopKnot: {
        const bool high = kind == TfHairdo::TopKnot; const Vec3 tie = high ? normalize(Vec3(0, .93f, -.34f)) : normalize(Vec3(0, -.05f + .45f * c.own(6), -1)); c.pulled(tie, c.n(640, 220));
        const float r = (high ? .027f : .032f) * (.88f + .25f * c.own(7)); const Vec3 at = c.s.at(tie, .004f + r * .72f); c.ball(at, r, .82f, tie, c.n(110, 30), c.n(.0100f, .0210f)); c.ball(at, r * .8f, .8f, tie, c.n(30, 12), c.n(.013f, .024f));
        if (woman && !high) for (int k = 0; k < c.n(6, 0); ++k) {      // what has got away from it
            const float side = k % 2 ? 1.f : -1.f; const Vec3 d = normalize(Vec3(side * (.80f + .1f * c.lot(k, 51)), .16f + .1f * c.lot(k, 52), .42f)); auto p = c.grow(d, .06f + .04f * c.lot(k, 53), 5, [&](const Vec3&, float) { return normalize(Vec3(side * .05f, -1, -.1f)); }, [&](float) { return .004f; }, .6f); c.curl(p, .003f, 1.f, k * 1.7f, false); c.strip(p, .005f, .4f, .95f); }
        break;
    }
    case TfHairdo::Braids:
        if (woman) for (int e = 0; e < 2; ++e) { const float side = e ? 1.f : -1.f; const Vec3 tie = normalize(Vec3(side * .72f, -.42f, -.50f)); c.pulled(tie, c.n(620, 210), side); c.plait(c.s.at(tie, .006f), Vec3(side * .092f, 1.545f, -.012f), Vec3(side * .080f, 1.375f - .05f * c.own(6), .150f), .0145f, 9, false); }
        else { const Vec3 tie = normalize(Vec3(0, -.30f, -1)); c.pulled(tie, c.n(620, 210)); c.plait(c.s.at(tie, .008f), Vec3(0, 1.55f, -.135f), Vec3(0, 1.37f, -.168f), .0155f, 9, false); }
        break;
    case TfHairdo::Cornrows: {
        // Rows along the head, each a tight plait with skin showing between them.
        const int rows = 11; const Vec3 axis(1, 0, 0);
        for (int r = 0; r < rows; ++r) {
            const float x = (r - (rows - 1) * .5f) / ((rows - 1) * .5f), lat = x * .90f, cl = std::sqrt(std::max(1 - lat * lat, 0.f)); std::vector<Vec3> mid;
            for (int e = 0; e <= 40; ++e) { const float a = (.05f + .95f * e / 40.f) * 3.4f; const Vec3 d = normalize(axis * lat + Vec3(0, std::sin(a), std::cos(a)) * cl); float az, el; Skull::angles(d, az, el); if (el < c.s.line(az) + 1 || (std::fabs(x) > .8f && el < 9)) { if (mid.size() > 4) break; mid.clear(); continue; } mid.push_back(c.s.at(d, .0035f)); }
            const int m = (int)mid.size(), seg = c.n(38, 10); if (m < 4) continue;
            for (int k = 0; k < c.n(3, 2); ++k) {
                std::vector<Vec3> p; for (int e = 0; e <= seg; ++e) { const float t = (float)e / seg * (m - 1), f = 6.2832f * (e / 4.f + k / 3.f); const int j = std::min((int)t, m - 2); const Vec3 q = lerp(mid[(size_t)j], mid[(size_t)j + 1], t - j), o = c.s.out(q), side = normalizeSafe(cross(mid[(size_t)j + 1] - mid[(size_t)j], o), axis); p.push_back(q + side * (near_ ? .0034f * std::sin(f) : 0.f) + o * (.0020f * std::sin(2 * f) + .0015f)); }
                c.cut = .36f; c.from = .13f; c.strip(p, c.n(.0085f, .0125f), 1.f, .85f); c.cut = 1; c.from = 0;
            }
            if (woman) { const Vec3 e = mid.back(); c.plait(e, Vec3(e.x * 1.1f, 1.56f, std::min(e.z - .02f, -.09f)), Vec3(e.x * 1.25f, 1.42f - .04f * c.own(6), -.158f), .0068f, c.n(9, 6), true); }
        }
        break;
    }
    case TfHairdo::Locs: {
        const float end = (woman ? 1.44f : 1.50f) + .06f * c.own(6), r = c.n(.0082f, .0110f); c.under(420, 130, kAll, combed, atParting); c.edge(300, .018f, kAll, combed);
        c.roots(c.n(105, 44), kAll, [&](int k, const Vec3& d, float az, float el, float) {
            const Vec3 root = c.s.at(d, 0); const float side = root.x > parting ? 1.f : -1.f, layer = c.lot(k, 6), l = std::max(.06f, (root.y - end - .06f * c.lot(k, 7)) * 1.1f + .03f * rise(20, 80, el)), front = rise(75, 40, az);
            auto p = c.grow(d, l, c.n(8, 5), [&](const Vec3& q, float) { const Vec3 o = c.s.out(q); const float hang = rise(1.765f, 1.695f, q.y); Vec3 g = lerp(across(Vec3(side * (.8f + .4f * front), -.1f, -.8f), o), Vec3(0, -1, -.1f), hang); if (hang > .5f && q.z > .005f) g = g + Vec3(0, 0, -1.2f * rise(1.60f, 1.70f, q.y)); return normalizeSafe(g, Vec3(0, -1, 0)); },
                [&](float t) { return .006f + .016f * layer * rise(-.2f, .4f, t); }, .7f);
            c.curl(p, .0045f, 1.8f, 6.28f * c.lot(k, 9), false); c.rope(p, r * (.85f + .35f * c.lot(k, 10)), .42f + .58f * c.lot(k, 16), near_ ? 3 : 2);
        });
        break;
    }
    case TfHairdo::Fringe: {
        // What is left: a wreath from ear to ear, and a few drawn over the top.
        auto left = [&](const Vec3&, float az, float el, float) { return az > 62 && el < 30 + 14 * rise(110, 170, az); }; auto down = [&](const Vec3& q) { return normalizeSafe(across(Vec3(0, -1, -.55f), c.s.out(q)), Vec3(0, -1, 0)); }; c.under(360, 120, left, down, [](const Vec3&) { return false; }); c.edge(200, .014f, left, down);
        c.roots(c.n(1000, 330), left, [&](int k, const Vec3& d, float, float, float up) {
            const float layer = c.lot(k, 6); const Vec3 off = Vec3(c.lot(k, 8) - .5f, c.lot(k, 9) - .5f, c.lot(k, 10) - .5f) * .5f;
            auto p = c.grow(d, .034f * longer * (.7f + .5f * c.lot(k, 7)) * lerpf(.6f, 1.f, rise(0, 14, up)), c.n(4, 3), [&](const Vec3& q, float) { return normalizeSafe(down(q) + off, Vec3(0, -1, 0)); }, [&](float t) { return .0015f + .0095f * vol * (.25f + .75f * layer) * rise(-.1f, .6f, t); }); c.strip(p, c.n(.0090f, .0195f), .7f, .6f + .4f * layer); });
        for (int k = 0; k < c.n(34, 0); ++k) { const Vec3 d = normalize(Vec3(part * .80f, .62f, .30f - .9f * c.lot(k, 61))); auto p = c.grow(d, .085f + .03f * c.lot(k, 62), 5, [&](const Vec3& q, float) { return normalizeSafe(across(Vec3(-part, .1f, -.15f), c.s.out(q)), Vec3(0, 1, 0)); }, [&](float) { return .0025f; }); c.strip(p, .0055f, .5f, 1.f); }
        break;
    }
    case TfHairdo::Mohawk: {
        cropped(480, 180, .0100f, .0180f, { .012f, .0026f, .3f, .3f, 0, 0, .9f, 0, .6f }); const int m = c.n(420, 80);
        for (int k = 0; k < m; ++k) {
            const float t = (k + .5f) / m, a = lerpf(.62f, 2.95f, t), l = (.072f + .022f * c.own(6)) * std::pow(std::sin(3.14159f * (.16f + .74f * t)), .6f) * (.75f + .3f * c.lot(k, 7)); const Vec3 d = normalize(Vec3((c.lot(k, 6) - .5f) * .20f, std::sin(a), std::cos(a))), q = c.s.at(d, .001f), lean = normalize(d + Vec3((c.lot(k, 8) - .5f) * .16f - d.x * 1.2f, 0, -.22f + .15f * (c.lot(k, 9) - .5f)));
            const int seg = c.n(4, 3); std::vector<Vec3> p; for (int e = 0; e <= seg; ++e) { const float u = (float)e / seg; p.push_back(q + lean * (l * u) + Vec3(0, 0, -.012f * u * u)); }
            const Vec3 face = c.lot(k, 10) < .8f ? Vec3(c.lot(k, 11) < .5f ? -1.f : 1.f, .1f, 0) : Vec3(0, .3f, 1); c.strip(p, c.n(.0100f, .0240f), .55f, .6f + .4f * c.lot(k, 12), 0, &face);
        }
        break;
    }
    default: cropped(820, 250, .0092f, .0195f, { .045f, .012f, .8f, .4f, 0, 0, .6f, .4f, .4f }); break;
    }
}

} // namespace street
} // namespace pm
