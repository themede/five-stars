// What goes on a head besides hair: hats and helmets, veils and wraps, hoods, glasses,
// headphones. Hats are cut from the skull without a face, so they sit on every head.
#include "TownsfolkBody.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace tfolk {

namespace {
float hump(float x, float wide) { return std::exp(-sq(x / wide)); }
float backOf(float a) { return 0.5f - 0.5f * std::cos(a); }        // 0 at the face, 1 at the nape
constexpr float kTop = 1.8030f;
} // namespace

// The skull grown by `ease`; `flat` cuts the crown off lower, for what is not round on top.
TfShape TfTailor::dome(float ease, float flat) const {
    TfShape s = skull(std::max(ease, 0.003f));
    const auto was = s.pos;
    s.pos = [=](float a, float y) {
        Vec3 p = was(a, std::max(y, 1.725f));
        p.y = y;
        // Over the skull's own top the dome goes on by as much as it stands off.
        const float over_ = saturate((y - 1.745f) / (kTop - 1.745f));
        p.y += (ease + 0.004f - flat) * over_ * over_;
        return p;
    };
    return s;
}

void TfTailor::hat() {
    const TfHat kind = m_wear.hat;
    if (kind == TfHat::None) return;
    const TfHold h = TfHold::on(m_rig.head);
    const Vec3 col = m_wear.cHat, trimCol = m_wear.cTrim;
    const std::vector<float> us = onceRound(m_sew.n(20, 12, 6));
    // A crown over a line that may be higher at the brow than at the nape.
    auto crown = [&](const char* name, float ease, float flat, float front, float back, const TfPaint& p, int rows, const std::function<void(TfSheet&)>& shape = nullptr) {
        const TfShape s = dome(ease, flat);
        const int n = m_d == 0 ? rows : m_d == 1 ? std::max(4, rows - 2) : 3;
        TfSheet o(n + 1, (int)us.size(), true);
        for (int r = 0; r <= n; ++r) for (int c = 0; c < o.cols; ++c) {
            const float a = us[(size_t)c], low = lerpf(front, back, backOf(a)), t = std::max(0, r - 1) / (float)(n - 1), y = lerpf(low, kTop, 1.0f - std::pow(1.0f - t, 1.3f));
            const Vec3 q = s.pos(a, y);
            // The lowest row turns in under the edge.
            o.at(r, c) = r ? q : Vec3(q.x * 0.90f, q.y + 0.002f, q.z * 0.90f);
            o.h[(size_t)o.id(r, c)] = h;
        }
        o.crease[1] = 1; o.shade(0, 0.4f); o.low = o.high = true;
        if (shape) shape(o);
        m_sew.sew(name, 7, o, p);
        return s;
    };
    // A flat ring round the head, or a part of it: brims and peaks.
    auto brim = [&](const char* name, float y, float inner, const std::function<float(float)>& out, const std::function<float(float)>& drop, float a0, float a1, const TfPaint& p, float thick = 0.004f) {
        const bool all = a1 - a0 > 6.2f;
        TfShape s;
        const TfShape d = dome(inner, 0.0f);
        s.hold = [h](float, float) { return h; };
        // v runs inwards, so that u x v looks up.
        s.pos = [=](float a, float v) { const Vec3 q = d.pos(a, y); const Vec3 o = normalizeSafe(Vec3(q.x, 0, q.z), Vec3(0, 0, 1)); const float w = out(a) * (1.0f - v); return Vec3(q.x, y, q.z) + o * w + Vec3(0, drop(a) * (1.0f - v) * (1.0f - v), 0); };
        const std::vector<float> vs = m_d == 0 ? std::vector<float>{ 0.0f, 0.5f, 1.0f } : std::vector<float>{ 0.0f, 1.0f };
        if (all) {
            TfSheet o((int)vs.size() * 2, (int)us.size(), true);
            for (int r = 0; r < o.rows; ++r) for (int c = 0; c < o.cols; ++c) {
                // Up the outside from below: under side from the head out, then over it back in.
                const int k = (int)vs.size(), i = r < k ? k - 1 - r : r - k;
                o.at(r, c) = s.pos(us[(size_t)c], vs[(size_t)i]) + Vec3(0, r < k ? -thick : 0.0f, 0);
                o.h[(size_t)o.id(r, c)] = h;
                if (r < k) o.ao[(size_t)o.id(r, c)] = 0.45f;
            }
            m_sew.sew(name, 8, o, p);
        } else m_sew.sew(name, 8, slab(s, spread(a0, a1, m_sew.n(9, 5, 3)), vs, thick), p);
    };
    auto fixed = [](float v) { return [v](float) { return v; }; };
    const TfPaint cloth(col), wool(col, TfStuff::Wool), trim(trimCol), leather(col, TfStuff::Leather), hard(col, TfStuff::Plastic);

    switch (kind) {
    case TfHat::Beanie: case TfHat::Bobble: {
        // Ribs, a turned-up edge, a slack top.
        const TfShape s = crown("beanie", 0.013f, -0.018f, 1.7360f, 1.6680f, wool, 6, [&](TfSheet& o) {
            for (int r = 2; r < o.rows; ++r) for (int c = 0; c < o.cols; ++c) { Vec3& q = o.at(r, c); const float k = 1.0f + (c % 2 ? 0.012f : -0.012f); q.x *= k; q.z = q.z * k - 0.010f * saturate((q.y - 1.76f) / 0.05f); }
        });
        TfShape tilted = s;
        const auto base = s.pos;
        tilted.pos = [base](float a, float y) { return base(a, y - 0.068f * backOf(a)); };
        if (m_d < 2) m_sew.sew("turn-up", 8, band(tilted, us, 1.7330f, 1.7700f, 0.007f), wool.times(0.86f));
        if (kind == TfHat::Bobble) m_sew.sew("bobble", 8, ball(Vec3(0, 1.8580f, -0.012f), Vec3(0.027f, 0.026f, 0.027f), h, m_sew.n(9, 6, 4), m_sew.n(5, 3, 2)), TfPaint(trimCol, TfStuff::Wool));
        break;
    }
    case TfHat::Cap: case TfHat::CapBack: {
        const bool back = kind == TfHat::CapBack;
        crown("cap", 0.011f, -0.002f, 1.7430f, 1.7000f, cloth, 5);
        if (m_d == 0) m_sew.sew("button", 8, ball(Vec3(0, 1.8190f, -0.003f), Vec3(0.007f, 0.004f, 0.007f), h, 5, 2), trim);
        const float mid = back ? PI : 0.0f;
        brim("peak", back ? 1.7060f : 1.7450f, 0.010f, [mid](float a) { const float u = (a - mid) / 1.02f; return 0.072f * std::sqrt(std::max(0.0f, 1.0f - u * u)); },
             [mid](float a) { return -0.016f - 0.020f * sq((a - mid) / 0.95f); }, mid - 1.0f, mid + 1.0f, trimCol.x + trimCol.y > 0.02f ? trim : cloth);
        if (m_d == 0 && !back) {
            // A plain patch where others have a badge.
            const TfShape s = dome(0.011f, -0.002f);
            m_sew.sew("patch", 8, patch(s, 3, 3, [](float a, float b) { return TfUV{ (a - 0.5f) * 0.50f, 1.757f + 0.024f * b }; }, 0.0025f, true), trim);
        }
        break;
    }
    case TfHat::Flat: case TfHat::Beret: {
        const bool beret = kind == TfHat::Beret;
        crown(beret ? "beret" : "flat cap", beret ? 0.012f : 0.018f, 0.004f, 1.7480f, 1.7080f, wool, 5, [&](TfSheet& o) {
            for (int r = 2; r < o.rows; ++r) for (int c = 0; c < o.cols; ++c) {
                Vec3& q = o.at(r, c);
                const float up = saturate((q.y - 1.750f) / 0.03f), out = 1.0f - saturate((q.y - 1.795f) / 0.02f);
                if (beret) { q.x = q.x * (1.0f + 0.26f * up * out) + 0.016f * up; q.z *= 1.0f + 0.16f * up * out; q.y -= 0.012f * up * saturate(0.5f + q.x * 8.0f); }
                else { q.z = q.z * (1.0f + 0.10f * up * out) + 0.020f * up * saturate(q.z * 20.0f); q.x *= 1.0f + 0.12f * up * out; q.y -= 0.010f * up; }
            }
        });
        if (!beret) brim("peak", 1.7480f, 0.012f, [](float a) { return 0.040f * std::sqrt(std::max(0.0f, 1.0f - sq(a / 1.0f))); }, fixed(-0.014f), -0.96f, 0.96f, wool.times(0.85f), 0.006f);
        break;
    }
    case TfHat::Fedora: case TfHat::Broad: case TfHat::Sun: case TfHat::Bucket: {
        const bool sun = kind == TfHat::Sun, broad = kind == TfHat::Broad, bucket = kind == TfHat::Bucket;
        const TfPaint& p = bucket || sun ? cloth : wool;
        const float line = bucket ? 1.7400f : 1.7450f;
        crown("hat", 0.013f, bucket ? 0.004f : -0.024f, line, line - 0.022f, p, 6, [&](TfSheet& o) {
            for (int r = 1; r < o.rows; ++r) for (int c = 0; c < o.cols; ++c) {
                Vec3& q = o.at(r, c);
                const float up = saturate((q.y - 1.765f) / 0.03f);
                if (!bucket) { q.x *= 1.0f + 0.16f * up; q.z *= 1.0f + 0.12f * up; }
                // The dent along the top, and the pinch at its front.
                if (!sun && !bucket && r > o.rows - 4) { q.y -= 0.015f * hump(q.x, 0.022f) * up; if (q.z > 0.02f) q.x *= 0.80f; }
            }
        });
        const float w = sun ? 0.095f : broad ? 0.078f : bucket ? 0.050f : 0.055f;
        brim("brim", line + 0.003f, 0.010f, fixed(w), [=](float a) { return bucket ? -0.022f : sun ? -0.016f + 0.010f * std::sin(3.0f * a) : broad ? 0.002f : 0.010f * std::fabs(std::sin(a)) - 0.012f * std::max(std::cos(a), 0.0f); }, 0.0f, TWO_PI, p);
        if (!bucket) m_sew.sew("hat band", 8, band(dome(0.013f, -0.024f), us, line - 0.002f, line + 0.020f, 0.0035f), trim);
        break;
    }
    case TfHat::Helmet: {
        crown("helmet", 0.024f, 0.006f, 1.7480f, 1.7120f, hard, 6);
        brim("brim", 1.7520f, 0.020f, [](float a) { return 0.012f + 0.034f * std::pow(saturate(std::cos(a)), 1.5f); }, [](float a) { return -0.006f * std::cos(a) - 0.022f * backOf(a); }, 0.0f, TWO_PI, hard);
        if (m_d < 2) {
            const TfShape s = dome(0.024f, 0.006f);
            // The three ribs over the shell.
            for (int i = -1; i <= 1; ++i) {
                std::vector<TfBead> l;
                for (int k = 0; k < 6; ++k) { const float t = -1.15f + 2.3f * (float)k / 5.0f; l.push_back({ Vec3(0.026f * (float)i, 1.7185f + 0.1115f * std::cos(t) - 0.004f * std::fabs((float)i), 0.118f * std::sin(t)), i ? 0.005f : 0.010f, 0.006f, h }); }
                m_sew.sew("rib", 8, tube(l, 4, Vec3(1, 0, 0)), hard.times(0.92f));
            }
        }
        break;
    }
    case TfHat::Toque: case TfHat::Scrub: {
        const bool toque = kind == TfHat::Toque;
        crown(toque ? "toque" : "scrub cap", 0.012f, toque ? -0.085f : -0.006f, 1.7430f, 1.6900f, cloth, 6, [&](TfSheet& o) {
            if (!toque) return;
            for (int r = 2; r < o.rows; ++r) for (int c = 0; c < o.cols; ++c) { Vec3& q = o.at(r, c); const float up = saturate((q.y - 1.79f) / 0.05f); const float k = 1.0f + (0.55f + (c % 2 ? 0.10f : -0.06f)) * up; if (r < o.rows - 1) { q.x *= k; q.z *= k; } }
        });
        if (!toque && m_d == 0) for (int i = 0; i < 2; ++i) m_sew.sew("ties", 7, tube({ { Vec3(sign(i) * 0.016f, 1.628f, -0.122f), 0.004f, 0.010f, h }, { Vec3(0, 1.685f, -0.110f), 0.004f, 0.006f, h } }, 4, Vec3(0, 0, 1)), cloth);
        break;
    }
    case TfHat::Turban: case TfHat::Wrap: {
        // Turn upon turn, each a roll laid aslant; a wrap goes up high at the back instead.
        const bool high = kind == TfHat::Wrap;
        crown("cap", 0.014f, high ? -0.030f : 0.0f, 1.7480f, 1.6900f, cloth.times(0.8f), 5);
        const int turns = m_d == 2 ? 2 : high ? 4 : 5;
        for (int k = 0; k < turns; ++k) {
            const float t = (float)k / (float)(turns - 1);
            std::vector<TfBead> l;
            const int n = m_sew.n(14, 9, 6);
            const TfShape s = dome(0.010f, 0.0f);
            const float slant = (k % 2 ? 1.0f : -1.0f) * (high ? 0.010f : 0.014f);
            TfSheet roll(5, n, true);
            for (int r = 0; r < 5; ++r) for (int c = 0; c < n; ++c) {
                const float a = TWO_PI * (float)c / (float)n, y = lerpf(1.742f, high ? 1.800f : 1.785f, t) - 0.030f * backOf(a) * (1.0f - t) + slant * std::sin(a) + (high ? 0.045f * t * backOf(a) : 0.0f);
                const float q = PI * ((float)r / 4.0f - 0.5f), out = (high ? 0.020f + 0.008f * t : 0.026f - 0.006f * t) * std::cos(q);
                Vec3 on = s.pos(a, std::min(y, 1.780f));
                on.y = y;
                roll.at(r, c) = on + normalizeSafe(Vec3(on.x, 0, on.z), Vec3(0, 0, 1)) * (out - 0.004f) + Vec3(0, 0.018f * std::sin(q), 0);
                roll.h[(size_t)roll.id(r, c)] = h;
                if (r == 0 || r == 4) roll.ao[(size_t)roll.id(r, c)] = 0.45f;
            }
            m_sew.sew("turn", 8, roll, k % 2 ? cloth.times(0.90f) : cloth);
        }
        if (high && m_d < 2) m_sew.sew("knot", 8, ball(Vec3(0.018f, 1.832f, 0.052f), Vec3(0.034f, 0.026f, 0.024f), h, m_sew.n(8, 6, 4), m_sew.n(5, 3, 2)), trim);
        break;
    }
    case TfHat::Kufi: {
        crown("kufi", 0.014f, 0.012f, 1.7560f, 1.7280f, cloth, 4);
        if (m_d == 0) m_sew.sew("edge", 8, band(dome(0.014f, 0.012f), us, 1.7560f, 1.7660f, 0.0022f), trim);
        break;
    }
    case TfHat::Peaked: {
        // A doorman's: a stiff ring, a flat plate wider than it, a shiny peak.
        crown("cap", 0.012f, 0.004f, 1.7480f, 1.7260f, cloth, 6, [&](TfSheet& o) {
            for (int r = 2; r < o.rows; ++r) for (int c = 0; c < o.cols; ++c) { Vec3& q = o.at(r, c); const float up = saturate((q.y - 1.766f) / 0.016f), in = r == o.rows - 1 ? 0.3f : 1.0f; q.x *= 1.0f + 0.30f * up * in; q.z *= 1.0f + 0.24f * up * in; q.y += 0.018f * up + 0.10f * std::max(q.z, 0.0f) * up; }
        });
        brim("peak", 1.7500f, 0.012f, [](float a) { return 0.050f * std::sqrt(std::max(0.0f, 1.0f - sq(a / 1.05f))); }, fixed(-0.022f), -1.0f, 1.0f, TfPaint(Vec3(.012f, .012f, .014f), TfStuff::Plastic), 0.003f);
        if (m_d < 2) m_sew.sew("cap band", 8, band(dome(0.012f, 0.004f), us, 1.7500f, 1.7680f, 0.003f), trim);
        if (m_d == 0) m_sew.sew("knob", 8, ball(Vec3(0, 1.7790f, 0.1220f), Vec3(0.009f, 0.010f, 0.005f), h, 6, 3), TfPaint(Vec3(.62f, .46f, .16f), TfStuff::Metal));
        break;
    }
    case TfHat::Hijab: {
        // Close round the face, over the hair, and down over the shoulders.
        const TfShape s = skull(0.013f);
        TfShape v;
        const TfShape tr = trunk(TfCut{ TfCurve{ { 0.0f, m_wear.over != TfOver::None ? 0.036f : 0.026f } }, 0, 0, 6, 1, 0, 0 });
        v.pos = [=](float a, float t) {
            // t: 0 at the hem on the chest .. 0.5 under the chin .. 1 at the crown.
            const float b = std::min(a, TWO_PI - a), y = lerpf(1.425f + 0.030f * backOf(a), kTop, t);
            const Vec3 up = s.pos(a, std::max(y, 1.640f)), down_ = tr.pos(a, std::min(y, 1.50f));
            const float k = smoothstep01((1.640f - y) / 0.150f);
            Vec3 p = lerp(up, down_, k);
            const float neck_ = hump(y - 1.565f, 0.035f);
            p.x *= 1.0f - 0.14f * neck_; p.z = p.z * (1.0f - 0.16f * neck_) + (b < 1.0f ? -0.010f * neck_ : 0.0f);
            p.y = y;
            const Vec3 o = normalizeSafe(Vec3(p.x, 0, p.z), Vec3(0, 0, 1));
            return p + o * (0.004f * std::sin(26.0f * y + 2.2f * std::sin(a)) * saturate((1.66f - y) / 0.05f));
        };
        v.hold = [=, this_ = this](float a, float t) { const float y = lerpf(1.425f + 0.030f * backOf(a), kTop, t); return mixHold(this_->trunkHold(0.10f * std::sin(a), std::min(y, 1.5f)), h, smoothstep01((y - 1.500f) / 0.115f)); };
        // The face is a hole in it: the columns next to it are pulled to its edge.
        const int n = m_sew.n(20, 12, 8);
        std::vector<float> ts = m_d == 0 ? std::vector<float>{ 0.0f, 0.10f, 0.20f, 0.30f, 0.38f, 0.445f, 0.53f, 0.63f, 0.73f, 0.80f, 0.865f, 0.93f, 1.0f } : m_d == 1 ? std::vector<float>{ 0.0f, 0.20f, 0.38f, 0.445f, 0.63f, 0.80f, 0.865f, 1.0f } : std::vector<float>{ 0.0f, 0.42f, 0.86f, 1.0f };
        TfSheet o((int)ts.size(), n, true);
        auto hole = [&](float t) { const float y = lerpf(1.440f, kTop, t); return y > 1.592f && y < 1.7560f ? 0.98f * std::sqrt(std::max(0.0f, 1.0f - sq((y - 1.674f) / 0.084f))) : 0.0f; };
        for (int r = 0; r < o.rows; ++r) for (int c = 0; c < n; ++c) {
            const float t = ts[(size_t)r], g = std::max(hole(t), 0.10f);
            const float a = c == 0 ? 0.0f : lerpf(g, TWO_PI - g, (float)(c - 1) / (float)(n - 2));
            o.at(r, c) = v.pos(a, t);
            o.h[(size_t)o.id(r, c)] = v.hold(a, t);
            if (c <= 1 || c == n - 1) o.ao[(size_t)o.id(r, c)] = hole(t) > 0.0f ? 0.7f : 1.0f;
        }
        o.low = o.high = true;
        m_sew.sew("hijab", 7, o, [&](int r, int c) -> const TfPaint* {
            if (r >= 0 && r + 1 < o.rows && (c == 0 || c == n - 1) && std::max(hole(ts[(size_t)r]), hole(ts[(size_t)r + 1])) > 0.05f) return nullptr;
            return r < 0 ? &trim : &cloth;
        });
        break;
    }
    case TfHat::Flaps: {
        crown("hat", 0.017f, -0.006f, 1.7560f, 1.6800f, cloth, 5);
        const TfPaint fur(trimCol, TfStuff::Wool);
        const TfShape s = dome(0.017f, -0.006f);
        m_sew.sew("fur", 8, patch(s, m_sew.n(7, 4, 3), 3, [](float a, float b) { return TfUV{ (a - 0.5f) * 1.7f, 1.7480f + 0.034f * b }; }, 0.014f, true), fur);
        for (int i = 0; i < 2; ++i) {
            const float sg = sign(i);
            const TfShape k = skull(0.014f);
            m_sew.sew("flap", 8, patch(k, m_sew.n(5, 3, 2), m_sew.n(4, 3, 2), [sg](float a, float b) { return TfUV{ sg * 1.50f + (a - 0.5f) * (0.75f + 0.25f * b), lerpf(1.632f, 1.735f, b) }; }, 0.008f, true), fur);
        }
        break;
    }
    case TfHat::Hood: hood(true, TfPaint(col, m_wear.top == TfTop::Hoodie && m_wear.over == TfOver::None ? TfStuff::Wool : TfStuff::Cloth)); break;
    case TfHat::Muffs: {
        const TfPaint fur(col, TfStuff::Wool);
        for (int i = 0; i < 2; ++i) m_sew.sew("muff", 8, ball(Vec3(sign(i) * 0.091f, 1.690f, -0.004f), Vec3(0.017f, 0.033f, 0.031f), h, m_sew.n(9, 6, 4), m_sew.n(5, 3, 2)), fur);
        std::vector<TfBead> l;
        for (int k = 0; k < m_sew.n(9, 6, 4); ++k) { const float t = PI * (0.03f + 0.94f * (float)k / (float)(m_sew.n(9, 6, 4) - 1)); l.push_back({ Vec3(0.092f * std::cos(t), 1.703f + 0.128f * std::sin(t), -0.004f), 0.003f, 0.008f, h }); }
        m_sew.sew("bow", 8, tube(l, 4, Vec3(0, 1, 0)), trim);
        break;
    }
    default: break;
    }
}

// Up it is a cowl open at the face; down it is a roll of cloth behind the neck.
void TfTailor::hood(bool up, const TfPaint& cloth) {
    const TfHold head_ = TfHold::on(m_rig.head);
    if (up) {
        const TfShape s = skull(0.026f), tr = trunk(TfCut{ TfCurve{ { 0.0f, 0.040f } }, 0, 0, 6, 1, 0, 0 });
        const int n = m_sew.n(18, 11, 8);
        const std::vector<float> ts = m_d == 0 ? std::vector<float>{ 0.0f, 0.16f, 0.32f, 0.42f, 0.54f, 0.66f, 0.78f, 0.87f, 0.94f, 1.0f } : std::vector<float>{ 0.0f, 0.30f, 0.44f, 0.66f, 0.87f, 1.0f };
        auto yOf = [](float t) { return lerpf(1.470f, kTop, t); };
        auto hole = [&](float t) { const float y = yOf(t); return y > 1.575f && y < 1.775f ? 1.12f * std::sqrt(std::max(0.0f, 1.0f - sq((y - 1.675f) / 0.103f))) : 0.0f; };
        TfSheet o((int)ts.size(), n, true);
        for (int r = 0; r < o.rows; ++r) for (int c = 0; c < n; ++c) {
            const float t = ts[(size_t)r], y = yOf(t), g = std::max(hole(t), 0.14f), a = c == 0 ? 0.0f : lerpf(g, TWO_PI - g, (float)(c - 1) / (float)(n - 2));
            Vec3 p = lerp(s.pos(a, std::max(y, 1.655f)), tr.pos(a, 1.480f), smoothstep01((1.655f - y) / 0.17f));
            // It is made for a bigger head and falls back at the top.
            p.y = y + 0.020f * saturate((y - 1.74f) / 0.05f);
            if (c <= 1 || c == n - 1) p.z += 0.022f * saturate(hole(t));
            else if (p.z < 0.0f) p.z -= 0.018f * saturate((y - 1.60f) / 0.08f);
            o.at(r, c) = p;
            o.h[(size_t)o.id(r, c)] = mixHold(trunkHold(p.x, 1.46f), head_, smoothstep01((y - 1.500f) / 0.12f));
        }
        o.low = o.high = true;
        // The lining is seen past the face, so there is one.
        TfSheet in = o;
        for (Vec3& p : in.p) { const Vec3 c(0, p.y, -0.01f); p = c + (p - c) * 0.90f; }
        auto open_ = [&](int r, int c) { return r >= 0 && r + 1 < o.rows && (c == 0 || c == n - 1) && std::max(hole(ts[(size_t)r]), hole(ts[(size_t)r + 1])) > 0.05f; };
        m_sew.sew("hood", 7, o, [&](int r, int c) -> const TfPaint* { return open_(r, c) ? nullptr : &cloth; });
        if (m_d < 2) {
            const TfPaint dark = cloth.times(0.35f);
            TfSheet back(in.rows, in.cols, true);
            for (int r = 0; r < in.rows; ++r) for (int c = 0; c < n; ++c) { back.at(r, c) = in.at(r, n - 1 - c); back.h[(size_t)back.id(r, c)] = in.h[(size_t)in.id(r, n - 1 - c)]; back.ao[(size_t)back.id(r, c)] = 0.35f; }
            m_sew.sew("lining", 5, back, [&](int r, int c) -> const TfPaint* { const int k = n - 2 - c; return open_(r, k < 0 ? k + n : k) || r < 0 || r + 1 >= back.rows ? nullptr : &dark; });
        }
        return;
    }
    if (m_d == 2) return;
    const bool coat = m_wear.over != TfOver::None && m_wear.over != TfOver::Cardigan;
    const float out = coat ? 0.022f : 0.010f;
    std::vector<TfBead> l;
    const int n = m_sew.n(11, 7, 5);
    for (int i = 0; i < n; ++i) {
        const float t = 2.0f * (float)i / (float)(n - 1) - 1.0f, a = PI + t * 2.55f, fat = 0.5f + 0.5f * std::cos(t * PI * 0.92f);
        const float r = 0.078f + out + 0.016f * fat;
        l.push_back({ Vec3(r * std::sin(a), 1.500f - 0.012f * fat + 0.016f * (1.0f - fat), r * 1.02f * std::cos(a) - 0.004f), 0.013f + 0.024f * fat, 0.011f + 0.018f * fat, trunkHold(0.0f, 1.44f) });
    }
    m_sew.sew("hood", 5, tube(l, m_sew.n(8, 5, 4), Vec3(0, 1, 0)), cloth);
    if (m_d == 0 && !coat) for (int i = 0; i < 2; ++i) {
        const TfHold c = trunkHold(0.03f, 1.42f);
        const float z = m_f(1.44f) + 0.75f * m_bust * 0.4f + 0.022f;
        m_sew.sew("cord", 6, tube({ { Vec3(sign(i) * 0.030f, 1.385f, m_f(1.385f) + m_bust * 0.55f + 0.022f), 0.0030f, 0.0030f, c }, { Vec3(sign(i) * 0.029f, 1.440f, z), 0.0025f, 0.0025f, c }, { Vec3(sign(i) * 0.024f, 1.492f, m_f(1.49f) + 0.020f), 0.0025f, 0.0025f, c } }, 4, Vec3(1, 0, 0)), TfPaint(Vec3(.60f, .60f, .58f)));
    }
}

// ---- glasses and headphones ---------------------------------------------------------------------
void TfTailor::specs() {
    if (m_who.specs == TfSpecs::None || m_d == 2) return;
    const TfHold h = TfHold::on(m_rig.head);
    const bool sun = m_who.specs == TfSpecs::Sun, round = m_who.specs == TfSpecs::Round, heavy = m_who.specs == TfSpecs::Heavy;
    const TfPaint frame(round ? Vec3(.35f, .26f, .10f) : Vec3(.012f, .010f, .010f), round ? TfStuff::Metal : TfStuff::Plastic), lens(Vec3(.012f, .013f, .016f), TfStuff::Glass);
    const float rx = round ? 0.0185f : 0.0215f, ry = round ? 0.0180f : sun ? 0.0175f : 0.0145f, r = heavy ? 0.0024f : round ? 0.0011f : 0.0017f, box = round ? 2.0f : 3.2f, y = 1.6965f, z = 0.1005f;
    const float cx = 0.0320f;
    const int n = m_sew.n(12, 6, 4);
    for (int i = 0; i < 2; ++i) {
        const float sg = sign(i);
        auto rim = [&](float a, float k) {
            const float s = std::sin(a), c = std::cos(a), d = std::pow(std::pow(std::fabs(s), box) + std::pow(std::fabs(c), box), -1.0f / box);
            const float x = sg * cx + rx * k * s * d;
            return Vec3(x, y + ry * k * c * d, z - 4.5f * x * x);        // bent round the face
        };
        if (sun) {
            TfSheet l(2, n, true);
            for (int c = 0; c < n; ++c) { const float a = -TWO_PI * (float)c / (float)n; l.at(0, c) = rim(a, 1.0f); l.at(1, c) = rim(a, 0.5f) + Vec3(0, 0, 0.0015f); l.h[(size_t)l.id(0, c)] = l.h[(size_t)l.id(1, c)] = h; }
            l.high = true;
            m_sew.sew("lens", 7, l, lens);
        }
        if (m_d == 0) {
            TfSheet o(n, 4, true);
            for (int k = 0; k < n; ++k) {
                const float a = TWO_PI * (float)k / (float)n;
                const Vec3 m = rim(a, 1.0f), u = normalize(m - Vec3(sg * cx, y, m.z)), f(0, 0, 1);
                const Vec3 q[4] = { m + u * r, m - f * r, m - u * r, m + f * r };
                for (int c = 0; c < 4; ++c) { o.at(k, c) = q[c]; o.h[(size_t)o.id(k, c)] = h; }
            }
            // Closed on itself: the first ring again at the end.
            TfSheet full(n + 1, 4, true);
            for (int k = 0; k <= n; ++k) for (int c = 0; c < 4; ++c) { full.at(k, c) = o.at(k % n, c); full.h[(size_t)full.id(k, c)] = h; }
            m_sew.sew("rim", 7, full, frame);
        }
        // The arm back to the ear.
        const float x0 = sg * (cx + rx);
        m_sew.sew("temple", 7, tube({ { Vec3(sg * 0.0815f, y + 0.001f, -0.012f), r, r * 1.2f, h }, { Vec3(sg * 0.0800f, y + 0.005f, 0.035f), r, r * 1.2f, h }, { Vec3(x0, y + ry * 0.45f, z - 4.5f * x0 * x0), r, r * 1.3f, h } }, 4, Vec3(1, 0, 0)), frame);
    }
    if (m_d == 0) m_sew.sew("bridge", 7, tube({ { Vec3(-(cx - rx), y + 0.004f, z - 0.0005f), r, r, h }, { Vec3(0, y + 0.0065f, z + 0.0055f), r, r, h }, { Vec3(cx - rx, y + 0.004f, z - 0.0005f), r, r, h } }, 4, Vec3(0, 1, 0)), frame);
}

void TfTailor::headphones() {
    if (m_d == 2) return;
    const TfHold h = TfHold::on(m_rig.head);
    const TfPaint shell_(m_wear.cTrim, TfStuff::Plastic), pad(Vec3(.02f, .02f, .02f), TfStuff::Leather);
    for (int i = 0; i < 2; ++i) {
        const float sg = sign(i);
        m_sew.sew("pad", 8, ball(Vec3(sg * 0.0865f, 1.690f, -0.004f), Vec3(0.0110f, 0.0320f, 0.0290f), h, m_sew.n(9, 6, 4), m_sew.n(4, 3, 2)), pad);
        m_sew.sew("cup", 8, ball(Vec3(sg * 0.0980f, 1.690f, -0.004f), Vec3(0.0115f, 0.0270f, 0.0240f), h, m_sew.n(9, 6, 4), m_sew.n(4, 3, 2)), shell_);
    }
    const bool hat_ = m_wear.hat != TfHat::None;
    std::vector<TfBead> l;
    const int n = m_sew.n(11, 7, 5);
    const float high = 0.124f + (hat_ ? 0.014f : 0.0f) + (m_who.hair == TfHairdo::Curly || m_who.hair == TfHairdo::Wavy ? 0.018f : m_who.hair == TfHairdo::Bald || m_who.hair == TfHairdo::Buzz ? 0.0f : 0.010f);
    for (int k = 0; k < n; ++k) { const float t = PI * (0.02f + 0.96f * (float)k / (float)(n - 1)); l.push_back({ Vec3(0.0985f * std::cos(t), 1.700f + high * std::sin(t), -0.006f), 0.0040f, 0.0105f, h }); }
    m_sew.sew("bow", 8, tube(l, 5, Vec3(0, 1, 0)), shell_);
}

} // namespace tfolk
} // namespace pm
