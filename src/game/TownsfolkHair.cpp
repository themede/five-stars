// Hair, in three ways: a cap that lies on the skull, a fall that hangs from it, and
// what is tied, plaited or piled up. Under a hat only what would stick out is left.
#include "TownsfolkBody.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace tfolk {

namespace {
float hashOf(int a, int b) {
    uint32_t h = (uint32_t)a * 2654435761u ^ ((uint32_t)b + 0x9E3779B9u) * 2246822519u;
    h ^= h >> 15; h *= 3266489917u; h ^= h >> 13;
    return (float)(h >> 8) / 16777216.0f;
}
float hump(float x, float wide) { return std::exp(-sq(x / wide)); }
constexpr float kTop = 1.8030f;
// Whose hair the hat hides altogether, and whose it only presses down.
bool hides(TfHat h) { return h == TfHat::Hijab || h == TfHat::Turban || h == TfHat::Wrap || h == TfHat::Hood || h == TfHat::Scrub || h == TfHat::Toque; }
bool presses(TfHat h) { return h != TfHat::None && h != TfHat::Muffs; }

const TfCurve& manLine() { static const TfCurve c{ { 0.0f, 1.7560f }, { 0.45f, 1.7570f }, { 0.72f, 1.7480f }, { 0.95f, 1.7180f }, { 1.12f, 1.6780f }, { 1.27f, 1.6720f }, { 1.42f, 1.7150f }, { 1.70f, 1.7100f }, { 1.95f, 1.6780f }, { 2.40f, 1.6420f }, { PI, 1.6320f } }; return c; }
const TfCurve& womanLine() { static const TfCurve c{ { 0.0f, 1.7530f }, { 0.50f, 1.7500f }, { 0.80f, 1.7360f }, { 1.02f, 1.7080f }, { 1.20f, 1.6920f }, { 1.42f, 1.7150f }, { 1.70f, 1.7080f }, { 1.95f, 1.6720f }, { 2.40f, 1.6360f }, { PI, 1.6240f } }; return c; }
} // namespace

// A cap from a line round the head up to the crown. `line` and `thick` go by the angle
// from the face, `top` is what the crown has more of.
void TfTailor::cap(const char* name, const TfCurve& line, const TfCurve& thick, float rough, const TfPaint& p, float top) {
    const TfShape s = skull(0.0f), smooth = skull(0.003f);
    std::vector<float> us = onceRound(m_sew.n(20, 12, 6));
    if (m_d < 2) for (float& u : us) u += 0.16f * std::sin(2.0f * u) * -0.5f;            // closer at the temples
    const std::vector<float> vs = m_d == 0 ? std::vector<float>{ 0.0f, 0.05f, 0.22f, 0.45f, 0.68f, 0.88f, 1.0f } : m_d == 1 ? std::vector<float>{ 0.0f, 0.10f, 0.50f, 0.85f, 1.0f } : std::vector<float>{ 0.0f, 0.55f, 1.0f };
    TfSheet o((int)vs.size(), (int)us.size(), true);
    for (int r = 0; r < o.rows; ++r) for (int c = 0; c < o.cols; ++c) {
        const float a = us[(size_t)c], b = std::min(wrap01(a / TWO_PI), 1.0f - wrap01(a / TWO_PI)) * TWO_PI, v = vs[(size_t)r];
        const float low = line(b), y = lerpf(low, kTop, 1.0f - std::pow(1.0f - v, 1.25f));
        const float n1 = hashOf(c, r) - 0.5f, up = saturate((y - 1.72f) / 0.08f);
        const float t = r == 0 ? -0.0015f : (thick(b) + top * up * up) * (0.55f + 0.45f * saturate(v * 5.0f)) * (1.0f + rough * 2.0f * n1);
        const size_t i = (size_t)o.id(r, c);
        o.p[i] = (r == 0 ? s : smooth).off(a, y, t);
        o.h[i] = TfHold::on(m_rig.head);
        // Strands: light and dark side by side, darker where it is short.
        o.tone[i] = Vec3(1, 1, 1) * ((0.80f + 0.42f * hashOf(c, 77)) * (0.82f + 0.25f * v));
        if (r <= 1) o.ao[i] = 0.62f;
    }
    o.high = true;
    m_sew.sew(name, 5, o, p);
}

// Hangs round the back of the head from one side of the face to the other. `side` is where it
// begins, as an angle from the face; past the chin it is the shoulders' and the back's.
void TfTailor::fall(const char* name, float from, float to, float side, float thick, float wave, float flick) {
    const TfShape sk = skull(0.0f);
    TfShape s;
    const TfCut close{ TfCurve{ { 0.0f, m_hasOuter && m_wear.over != TfOver::None ? 0.036f : 0.018f } }, 0, 0, 6, 1, 0, 0 };
    const TfShape back = trunk(close);
    const bool heavy = wave > 0.0f;
    s.pos = [=, this_ = this](float a, float y) {
        const float onHead = std::max(y, 1.690f);
        // Below the shoulders it narrows and lies on the back.
        const float down = smoothstep01((1.56f - y) / 0.09f), b = PI + (a - PI) * lerpf(1.0f, 0.60f, down);
        Vec3 p = sk.pos(b, onHead);
        const Vec3 o(std::sin(b), 0, std::cos(b));
        const float t = thick * (0.75f + 0.25f * saturate((1.76f - y) / 0.05f)) + (heavy ? 0.010f * saturate((1.70f - y) / 0.10f) : 0.0f);
        p = p + o * t;
        p.y = y;
        // Round the neck it falls straight, so there is room for the neck in it.
        const float below = saturate((1.690f - y) / 0.10f);
        p.z += below * 0.006f * (b > 1.2f && b < TWO_PI - 1.2f ? -1.0f : 0.0f);
        if (y < 1.52f) {
            const float bz = back.pos(b, std::max(y, 1.30f)).z;
            p.z = std::min(p.z, lerpf(p.z, std::min(p.z, bz - 0.010f), smoothstep01((1.52f - y) / 0.05f)));
        }
        p = p + o * (wave * std::sin(y * 62.0f + a * 3.0f) * saturate((1.72f - y) / 0.06f));
        p = p + o * (flick * sq(saturate((to + 0.06f - y) / 0.06f)));
        (void)this_;
        return p;
    };
    const HumanRig* r = &m_rig;
    s.hold = [=](float a, float y) {
        const float shoulder = smoothstep01((1.60f - y) / 0.13f), front = 0.75f + 0.25f * saturate(std::fabs(a - PI) / 1.5f);
        return TfHold().add(r->head, 1.0f - shoulder).add(r->neck, shoulder * (1.0f - shoulder) * 0.6f).add(r->chest, shoulder * front).even();
    };
    const int nu = m_sew.n(15, 9, 5);
    TfSheet o = slab(s, spread(side, TWO_PI - side, nu), spread(to, from, m_sew.n(std::max(4, (int)((from - to) * 26.0f)), 4, 3)), 0.012f);
    for (int k = 0; k < o.rows; ++k) for (int c = 0; c < o.cols; ++c) {
        const int q = c < nu ? c : 2 * nu - 1 - c;
        o.tone[(size_t)o.id(k, c)] = Vec3(1, 1, 1) * ((0.78f + 0.46f * hashOf(q, 5)) * (1.12f - 0.25f * (float)k / (float)(o.rows - 1)));
        // The ends are not cut with a ruler.
        if (k == 0) o.at(k, c).y += 0.016f * (hashOf(q, 6) - 0.5f) - 0.018f * hump((float)q - 0.5f * (float)(nu - 1), 0.3f * (float)nu);
    }
    m_sew.sew(name, 5, o, m_hair);
}

void TfTailor::ponytail(float y, float length_, float r) {
    const TfShape s = skull(0.0f);
    const Vec3 root = s.off(PI, y, 0.010f);
    const TfHold h = TfHold::on(m_rig.head), c = trunkHold(0, 1.40f);
    std::vector<TfBead> line;
    const int n = m_sew.n(7, 4, 3);
    for (int i = 0; i < n; ++i) {
        const float t = (float)i / (float)(n - 1);
        // Out a little, then down: it weighs something.
        const Vec3 p = root + Vec3(0, 0.018f * std::sin(PI * std::min(1.0f, 2.2f * t)) - length_ * t * t * (1.25f - 0.25f * t), -0.052f * std::sin(HALF_PI * std::min(1.0f, 1.8f * t)) + 0.012f * t);
        const float w = r * (i == 0 ? 0.55f : 0.75f + 0.55f * std::sin(PI * (0.18f + 0.72f * t))) * (i == n - 1 ? 0.35f : 1.0f);
        line.push_back({ p, w * 1.15f, w * 0.85f, mixHold(h, c, 0.55f * smoothstep01((1.60f - p.y) / 0.20f)) });
    }
    std::reverse(line.begin(), line.end());
    m_sew.sew("ponytail", 6, tube(line, m_sew.n(9, 6, 4), Vec3(1, 0, 0)), m_hair);
    if (m_d == 0) m_sew.sew("band", 6, tube({ { root + Vec3(0, -0.002f, 0.004f), 0.015f, 0.015f, h }, { root + Vec3(0, 0.006f, -0.012f), 0.016f, 0.016f, h } }, 7, Vec3(1, 0, 0)), TfPaint(m_wear.cTrim));
}

void TfTailor::hair() {
    const TfHat hat_ = m_wear.hat;
    const TfHairdo d = m_who.hair;
    if (hides(hat_) || d == TfHairdo::Bald) return;
    const bool woman = m_who.fig.female > 0.5f, flat = presses(hat_);
    const TfCurve& line = woman ? womanLine() : manLine();
    const TfHold h = TfHold::on(m_rig.head);
    const TfPaint p = m_hair;
    // Pressed down it is as thick as a hat allows; what hangs goes on hanging.
    auto thin = [&](const TfCurve& c, float rough, float top) {
        if (flat) cap("hair", line, TfCurve{ { 0.0f, 0.004f }, { 0.9f, 0.004f }, { 1.3f, 0.006f }, { PI, 0.007f } }, 0.0f, p, 0.0f);
        else cap("hair", line, c, rough, p, top);
    };
    auto plain = [&](float t) { return TfCurve{ { 0.0f, t }, { PI, t } }; };
    auto lock = [&](const char* name, const Vec3& a, const Vec3& b, const Vec3& c, float r0, float r1, int beads, bool plait) {
        std::vector<TfBead> l;
        const TfHold chest = trunkHold(0, 1.40f);
        for (int i = 0; i < beads; ++i) {
            const float t = 1.0f - (float)i / (float)(beads - 1), k = 1.0f - t;
            const Vec3 q = a * (k * k) + b * (2.0f * k * t) + c * (t * t);
            const float w = lerpf(r0, r1, t) * (plait && i % 2 ? 0.72f : 1.0f) * (i == 0 ? 0.5f : 1.0f);
            l.push_back({ q, w, w, mixHold(h, chest, 0.65f * smoothstep01((1.60f - q.y) / 0.16f)) });
        }
        m_sew.sew(name, 6, tube(l, m_sew.n(6, 4, 3), Vec3(1, 0, 0)), p);
    };
    switch (d) {
    case TfHairdo::Buzz:     cap("hair", line, plain(0.0022f), 0.0f, p, 0.0f); break;
    case TfHairdo::Short:    thin(TfCurve{ { 0.0f, 0.011f }, { 0.8f, 0.009f }, { 1.4f, 0.006f }, { 2.2f, 0.007f }, { PI, 0.007f } }, 0.18f, 0.007f); break;
    case TfHairdo::Tousled:  thin(TfCurve{ { 0.0f, 0.018f }, { 0.8f, 0.015f }, { 1.4f, 0.011f }, { PI, 0.012f } }, 0.55f, 0.012f); break;
    case TfHairdo::Curly:    thin(TfCurve{ { 0.0f, 0.023f }, { 0.9f, 0.022f }, { 1.4f, 0.021f }, { PI, 0.021f } }, 0.50f, 0.014f); break;
    case TfHairdo::Pixie:    thin(TfCurve{ { 0.0f, 0.013f }, { 0.8f, 0.013f }, { 1.4f, 0.010f }, { PI, 0.010f } }, 0.30f, 0.010f); break;
    case TfHairdo::Cornrows:
        cap("hair", line, plain(0.0035f), 0.0f, p, 0.0f);
        if (!flat && m_d == 0) {
            const TfShape s = skull(0.003f);
            for (int i = -3; i <= 3; ++i) {
                std::vector<TfBead> l;
                for (int k = 0; k < 7; ++k) {
                    // Rows from the brow over the crown to the nape.
                    const float t = PI * (0.17f + 0.72f * (float)k / 6.0f), x = 0.019f * (float)i;
                    const Vec3 dir = normalize(Vec3(x / 0.072f * 0.75f, std::sin(t), std::cos(t)));
                    l.push_back({ Vec3(dir.x * 0.079f, 1.700f + dir.y * 0.107f, dir.z * (dir.z > 0 ? 0.096f : 0.102f)), 0.0060f, 0.0050f, h });
                }
                m_sew.sew("row", 6, tube(l, 4, Vec3(1, 0, 0)), p.times(0.8f + 0.1f * (float)(i & 1)));
            }
        }
        if (!woman) break;
        for (int i = 0; i < (m_d == 2 ? 0 : 5); ++i) {
            const float x = 0.026f * (float)(i - 2);
            lock("braid", Vec3(x, 1.655f, -0.082f), Vec3(x * 1.3f, 1.58f, -0.120f), Vec3(x * 1.4f, 1.40f, -0.150f), 0.0085f, 0.0060f, m_sew.n(9, 4, 3), true);
        }
        break;
    case TfHairdo::SidePart: case TfHairdo::Quiff: {
        if (flat) { thin(plain(0.006f), 0, 0); break; }
        // Not the same on both sides: a parting, and a wave away from it.
        thin(TfCurve{ { 0.0f, 0.016f }, { 0.7f, 0.013f }, { 1.3f, 0.005f }, { 2.2f, 0.006f }, { PI, 0.007f } }, 0.10f, 0.009f);
        if (m_d == 2) break;
        const TfShape s = skull(0.004f);
        const bool quiff = d == TfHairdo::Quiff;
        const int nu = m_sew.n(8, 5, 3);
        TfSheet w(nu, 6, true);
        for (int r = 0; r < nu; ++r) {
            const float t = (float)r / (float)(nu - 1), x = lerpf(-0.050f, 0.054f, t);
            const float high = quiff ? 0.024f * std::sin(PI * (0.15f + 0.75f * t)) : 0.012f * std::sin(PI * (0.10f + 0.70f * t));
            const Vec3 at(x, 1.767f + high - 0.45f * std::fabs(x) * std::fabs(x) / 0.05f, 0.074f - 6.0f * x * x + (quiff ? 0.008f : 0.004f));
            const float r1 = 0.013f + (quiff ? 0.006f : 0.002f), k = r == 0 || r == nu - 1 ? 0.35f : 1.0f;
            for (int c = 0; c < 6; ++c) {
                const float a = TWO_PI * (float)c / 6.0f;
                w.at(r, c) = at + Vec3(0, r1 * k * std::cos(a), -r1 * 1.9f * k * std::sin(a) - 0.012f);
                w.h[(size_t)w.id(r, c)] = h;
                w.tone[(size_t)w.id(r, c)] = Vec3(1, 1, 1) * (0.85f + 0.35f * hashOf(r, c));
            }
        }
        w.low = w.high = true;
        m_sew.sew("wave", 6, w, p);
        break;
    }
    case TfHairdo::Afro: {
        if (flat) { thin(plain(0.006f), 0, 0); fall("hair", 1.70f, 1.655f, 1.35f, 0.030f, 0.0f, 0.0f); break; }
        cap("afro", woman ? womanLine() : manLine(), TfCurve{ { 0.0f, 0.040f }, { 0.7f, 0.050f }, { 1.3f, 0.062f }, { PI, 0.062f } }, 0.10f, p, 0.012f);
        break;
    }
    case TfHairdo::Bob:
        thin(TfCurve{ { 0.0f, 0.010f }, { 0.9f, 0.013f }, { PI, 0.016f } }, 0.06f, 0.007f);
        fall("bob", flat ? 1.695f : 1.735f, 1.600f, 0.98f, 0.020f, 0.0f, -0.012f);
        if (!flat && m_d < 2 && m_who.fig.age < 45.0f) {
            // A fringe down to the brows.
            const TfShape s = skull(0.006f);
            m_sew.sew("fringe", 6, patch(s, m_sew.n(9, 5, 3), 3, [](float a, float b) { const float u = lerpf(-1.02f, 1.02f, a); return TfUV{ u, lerpf(1.722f - 0.006f * u * u, 1.776f, b) }; }, 0.007f, true), p);
        }
        break;
    case TfHairdo::Long:
        thin(TfCurve{ { 0.0f, 0.007f }, { 0.9f, 0.012f }, { PI, 0.015f } }, 0.05f, 0.006f);
        fall("long hair", flat ? 1.695f : 1.735f, 1.365f, 1.04f, 0.018f, 0.0f, 0.004f);
        break;
    case TfHairdo::Wavy:
        thin(TfCurve{ { 0.0f, 0.011f }, { 0.9f, 0.019f }, { PI, 0.022f } }, 0.16f, 0.010f);
        fall("wavy hair", flat ? 1.695f : 1.735f, 1.420f, 1.00f, 0.027f, 0.0058f, 0.012f);
        break;
    case TfHairdo::Ponytail:
        thin(plain(0.0055f), 0.06f, 0.003f);
        ponytail(flat ? 1.680f : 1.735f, 0.260f, 0.023f);
        break;
    case TfHairdo::Pigtails:
        thin(plain(0.0060f), 0.06f, 0.003f);
        for (int i = 0; i < 2; ++i) {
            const float sg = sign(i);
            lock("pigtail", Vec3(sg * 0.074f, 1.700f, -0.050f), Vec3(sg * 0.135f, 1.715f, -0.060f), Vec3(sg * 0.108f, 1.560f, -0.045f), 0.013f, 0.020f, m_sew.n(6, 4, 3), false);
            if (m_d == 0) m_sew.sew("ribbon", 6, ball(Vec3(sg * 0.083f, 1.703f, -0.052f), Vec3(0.010f, 0.015f, 0.015f), h, 6, 3), TfPaint(m_wear.cTrim));
        }
        break;
    case TfHairdo::Bun: case TfHairdo::TopKnot: {
        thin(plain(0.0055f), 0.05f, 0.003f);
        const bool high = d == TfHairdo::TopKnot;
        if (flat && high) break;
        TfSheet b = ball(high ? Vec3(0, 1.832f, -0.028f) : Vec3(0, 1.690f, -0.122f), high ? Vec3(0.030f, 0.027f, 0.030f) : Vec3(0.036f, 0.034f, 0.029f), h, m_sew.n(10, 6, 4), m_sew.n(6, 3, 2));
        for (int r = 0; r < b.rows; ++r) for (int c = 0; c < b.cols; ++c) b.tone[(size_t)b.id(r, c)] = Vec3(1, 1, 1) * (0.72f + 0.5f * hashOf(r + c, 9));
        m_sew.sew("bun", 6, b, p);
        break;
    }
    case TfHairdo::Braids:
        thin(plain(0.0065f), 0.08f, 0.003f);
        if (woman) for (int i = 0; i < 2; ++i) lock("plait", Vec3(sign(i) * 0.060f, 1.660f, -0.055f), Vec3(sign(i) * 0.095f, 1.56f, -0.03f), Vec3(sign(i) * 0.085f, 1.370f, 0.125f), 0.016f, 0.012f, m_sew.n(12, 5, 3), true);
        else lock("plait", Vec3(0, 1.660f, -0.090f), Vec3(0, 1.56f, -0.13f), Vec3(0, 1.38f, -0.150f), 0.017f, 0.011f, m_sew.n(11, 5, 3), true);
        break;
    case TfHairdo::Locs: {
        thin(plain(0.0130f), 0.30f, 0.006f);
        if (m_d == 2) { fall("locs", 1.70f, 1.47f, 1.1f, 0.016f, 0, 0); break; }
        const int n = m_sew.n(13, 8, 5);
        const TfShape s = skull(0.004f);
        for (int i = 0; i < n; ++i) {
            const float a = lerpf(1.12f, TWO_PI - 1.12f, (float)i / (float)(n - 1)), end = 1.470f + 0.05f * hashOf(i, 3);
            const Vec3 root = s.off(a, 1.735f, 0.005f), o(std::sin(a), 0, std::cos(a)), under = s.off(a, 1.690f, 0.020f);
            lock("loc", root, under + o * 0.010f, Vec3(under.x * 0.95f, end, std::min(under.z - 0.012f, -0.055f - 0.075f * saturate(-o.z + 0.2f))), 0.0125f, 0.0085f, m_sew.n(5, 3, 3), false);
        }
        break;
    }
    case TfHairdo::Fringe:
        // What is left: a wreath from ear to ear.
        cap("hair", TfCurve{ { 0.0f, 1.795f }, { 0.95f, 1.790f }, { 1.16f, 1.690f }, { 1.30f, 1.678f }, { 1.45f, 1.715f }, { 1.70f, 1.710f }, { 1.95f, 1.676f }, { PI, 1.634f } }, TfCurve{ { 0.0f, -0.004f }, { 1.0f, -0.003f }, { 1.3f, 0.006f }, { PI, 0.008f } }, 0.12f, p, flat ? 0.0f : -0.030f);
        break;
    case TfHairdo::Mohawk:
        cap("hair", line, plain(0.0022f), 0.0f, p, 0.0f);
        if (!flat) {
            TfSheet m = tube({ { Vec3(0, 1.762f, 0.080f), 0.012f, 0.008f, h }, { Vec3(0, 1.800f, 0.055f), 0.016f, 0.030f, h }, { Vec3(0, 1.822f, 0.005f), 0.017f, 0.036f, h }, { Vec3(0, 1.806f, -0.055f), 0.016f, 0.034f, h }, { Vec3(0, 1.740f, -0.098f), 0.013f, 0.024f, h }, { Vec3(0, 1.665f, -0.090f), 0.010f, 0.010f, h } }, m_sew.n(6, 4, 4), Vec3(1, 0, 0));
            m_sew.sew("crest", 6, m, p);
        }
        break;
    default: break;
    }
}

} // namespace tfolk
} // namespace pm
