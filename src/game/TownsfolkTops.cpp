// Everything cut for the trunk goes through shell(): a tube from a hem to a collar with
// two sleeves, closed or open in front. What makes a shirt a shirt is laid on it after.
#include "TownsfolkBody.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace tfolk {

namespace {
float hump(float x, float wide) { return std::exp(-sq(x / wide)); }
} // namespace

void TfTailor::shell(const Shell& s) {
    const TfShape on = shapeOf(s);
    const int n = m_sew.n(s.cut.fold > 0.0f || s.opens ? 24 : 20, 12, 7);
    // Rows: even ones, closer over the shoulders where the shape turns in.
    std::vector<float> ys;
    if (s.cut.puff > 0.0f && m_d == 0) {
        for (float y = s.hem; y < 1.44f; y += 0.5f / s.cut.tubes) ys.push_back(y);
        ys.push_back(1.450f); ys.push_back(1.480f);
        if (s.collar > 1.485f) ys.push_back(s.collar);
    } else if (s.collar > 1.46f) {
        const int low = m_d == 0 ? s.rows : m_d == 1 ? std::max(4, s.rows * 5 / 9) : 2 + (s.hem < 0.7f ? 1 : 0);
        ys = m_d < 2 ? spread(s.hem, 1.405f, low, { s.hem + s.hemBand, 1.325f }) : spread(s.hem, 1.400f, low);
        for (float y : m_d == 0 ? std::vector<float>{ 1.440f, 1.466f, 1.490f } : m_d == 1 ? std::vector<float>{ 1.450f, 1.484f } : std::vector<float>{ 1.472f }) if (y < s.collar - 0.01f) ys.push_back(y);
        ys.push_back(s.collar);
    } else ys = m_d == 2 ? spread(s.hem, s.collar, 3) : spread(s.hem, s.collar, m_d == 0 ? s.rows : std::max(3, s.rows * 5 / 9), { s.hem + s.hemBand });
    const int rows = (int)ys.size() + 1;
    TfSheet o(rows, n, true);
    for (int r = 0; r < rows; ++r) {
        const float y = ys[(size_t)std::max(r - 1, 0)], gap = s.opens ? std::max(s.open(y), 0.0015f) : 0.0f;
        const float ao_ = s.opens ? std::min(angleAt(gap, y, s.cut.ease(y)), 1.15f) : TWO_PI / (float)n;
        for (int c = 0; c < n; ++c) {
            const float a = c == 0 ? 0.0f : lerpf(ao_, TWO_PI - ao_, (float)(c - 1) / (float)(n - 2));
            Vec3 p = on.pos(a, y);
            if (r == 0 && m_d < 2) p = Vec3(p.x * 0.93f, p.y + 0.004f, p.z * 0.93f);           // the hem has a thickness
            const size_t i = (size_t)o.id(r, c);
            o.p[i] = p;
            o.h[i] = on.hold(a, y);
            // Under the arms and between folds less of the sky is seen.
            const float pit = hump(std::fabs(std::sin(a)) - 1.0f, 0.12f) * hump(y - 1.36f, 0.12f);
            o.ao[i] = 1.0f - 0.40f * pit - (s.cut.fold > 0.0f && y < s.cut.foldFrom ? 0.18f * (0.5f - 0.5f * std::cos(a * (float)s.cut.folds)) : 0.0f) - (r == 0 ? 0.5f : 0.0f);
            if (s.opens && (c == 0)) o.ao[i] *= 0.80f;
        }
    }
    o.low = o.high = true;
    o.crease[1] = 1;
    if (s.collar > 1.46f && s.bareCollar) o.crease[(size_t)rows - 1] = 1;
    // Through a gap one sees the shirt, and below the belt the trousers and no shirt.
    const TfPaint lower = m_wear.over == TfOver::Suit && m_wear.low == TfLow::Trousers ? dyed(m_wear.cOver, TfStuff::Wool).times(0.70f) : TfPaint(m_wear.cLow * 0.75f);
    const float belt_ = s.layer >= 3 && m_wear.whole == TfWhole::None ? (m_wear.tucked || s.cut.ease(1.0f) < 0.025f ? 1.035f : 0.93f) : 0.0f;
    const TfPaint shadow = m_skin.times(0.42f), dark = s.cloth.times(0.40f), inner = s.under ? *s.under : m_skin, innerDark = inner.times(0.5f);
    std::vector<TfPaint> lines;
    for (const Vec3& c : s.stripe) { TfPaint p = s.cloth; p.col = c; lines.push_back(p); }
    m_sew.sew(s.name, s.layer, o, [&](int r, int c) -> const TfPaint* {
        if (r < 0) return &dark;
        if (r >= rows - 1) return s.collar > 1.46f && s.bareCollar ? &shadow : s.under ? &innerDark : &dark;
        const float y = 0.5f * (ys[(size_t)std::max(r - 1, 0)] + ys[(size_t)r]);
        if (s.opens && (c == 0 || c == n - 1) && s.open(y) > 0.003f) return y < belt_ ? &lower : &inner;
        if (r == 0) return &dark;
        if (s.tank && y > 1.40f) {
            // Cut out round the arms and down to the collar bones.
            const float a = TWO_PI * ((float)c + (s.opens ? 0.0f : 0.5f)) / (float)n, sn = std::fabs(std::sin(a));
            if (sn > 0.88f || (sn < 0.52f && y > (std::cos(a) > 0.0f ? 1.43f : 1.47f)) || (sn > 0.80f && y > 1.46f)) return &m_skin;
        }
        if (s.hemBand > 0.0f && y < s.hem + s.hemBand) return &s.trim;
        if (!lines.empty()) return &lines[(size_t)(r - 1) % lines.size()];
        return &s.cloth;
    });
    if (s.sleeve > 0.0f) for (int i = 0; i < 2; ++i) sleeve(i, s);
    if (s.layer >= 2) { m_outer = on; m_hasOuter = true; }
}

void TfTailor::sleeve(int side, const Shell& s) {
    const TfShape a = arm(side, s.sleeveEase);
    const int n = m_sew.n(10, 7, 4);
    const float top = 1.45f + shoulderRise(s.sleeveEase);
    std::vector<float> ys;
    const float long_ = 1.45f - s.sleeve;
    if (s.cut.puff > 0.0f && m_d == 0) { for (float y = s.sleeve; y < 1.45f; y += 0.5f / s.cut.tubes) ys.push_back(y); }
    else ys = spread(s.sleeve, 1.45f, m_d == 0 ? std::max(3, (int)(long_ * 15.0f)) : m_d == 1 ? std::max(2, (int)(long_ * 8.0f)) : 2, { m_d == 2 ? 0.0f : s.sleeve + s.cuffBand, long_ > 0.3f && m_d != 1 ? 1.17f : 0.0f });
    for (float t : m_d == 0 ? std::vector<float>{ 0.55f, 0.92f } : m_d == 1 ? std::vector<float>{ 0.80f } : std::vector<float>{ 0.80f }) ys.push_back(1.45f + (top - 1.45f) * t);
    const int rows = (int)ys.size() + 1;
    TfSheet o(rows, n, true);
    for (int r = 0; r < rows; ++r) {
        const float y = ys[(size_t)std::max(r - 1, 0)];
        const Vec3 mid = lerp(a.pos(0, y), a.pos(PI, y), 0.5f);
        for (int c = 0; c < n; ++c) {
            const float u = TWO_PI * (float)c / (float)n;
            Vec3 p = a.pos(u, y), d = p - mid;
            const size_t i = (size_t)o.id(r, c);
            if (r == 0 && m_d == 2) {}
            else if (r == 0) { const float in = 0.024f / std::max(length(d), 0.024f); d = d * std::max(in, 0.72f); p = mid + d + Vec3(0, 0.004f, 0); }
            else if (s.cut.puff > 0.0f && y < 1.45f) p = p + normalizeSafe(d, Vec3(0, 0, 1)) * (s.cut.puff * 0.8f * (std::pow(std::fabs(std::sin(PI * (y - s.sleeve) * s.cut.tubes)), 0.45f) - 0.75f));
            else if (m_d == 0 && long_ > 0.3f && r > 1) {
                // Creases inside the elbow and where the cuff piles up.
                const float crease_ = 0.0038f * hump(y - 1.17f, 0.06f) * (std::cos(u) > 0 ? 1.0f : 0.3f) + 0.0024f * hump(y - s.sleeve - 0.05f, 0.05f);
                p = p + normalizeSafe(d, Vec3(0, 0, 1)) * (crease_ * std::sin(y * 210.0f + 2.0f * std::sin(u)));
            }
            o.p[i] = p;
            o.h[i] = a.hold(u, y);
            // The side towards the body is in its shade.
            o.ao[i] = (sign(side) * std::sin(u) < -0.3f ? 0.72f : 1.0f) * (r == 0 ? 0.4f : 1.0f);
        }
    }
    o.low = o.high = true; o.crease[1] = 1;
    const TfPaint dark = s.sleeves.times(0.35f);
    std::vector<TfPaint> lines;
    for (const Vec3& c : s.stripe) { TfPaint p = s.sleeves; p.col = c; lines.push_back(p); }
    m_sew.sew(side ? "sleeve r" : "sleeve l", s.layer, o, [&](int r, int) -> const TfPaint* {
        if (r <= 0) return &dark;
        const float y = 0.5f * (ys[(size_t)r - 1] + ys[(size_t)std::min(r, (int)ys.size() - 1)]);
        if (s.cuffBand > 0.0f && y < s.sleeve + s.cuffBand) return &s.trim;
        return lines.empty() ? &s.sleeves : &lines[(size_t)(r - 1) % lines.size()];
    });
}

// A strip laid along a line on a surface: ties, straps, zips, lines of braid.
void TfTailor::sash(const char* name, const TfShape& on, const std::function<TfUV(float)>& path, float wide, float lift, int n, const TfPaint& p, int layer) {
    TfSheet o(n, 4, false);
    for (int r = 0; r < n; ++r) {
        const float t = (float)r / (float)(n - 1), e = 0.02f;
        const TfUV a = path(t), b = path(std::max(t - e, 0.0f)), c = path(std::min(t + e, 1.0f));
        const Vec3 at = on.pos(a.u, a.v), nn = on.normal(a.u, a.v), go = normalizeSafe(on.pos(c.u, c.v) - on.pos(b.u, b.v), Vec3(0, 1, 0)), side = normalizeSafe(cross(go, nn), Vec3(1, 0, 0));
        const float x[4] = { -0.5f, -0.5f, 0.5f, 0.5f }, y[4] = { -0.004f, lift, lift, -0.004f };
        for (int k = 0; k < 4; ++k) { o.at(r, k) = at + side * (x[k] * wide) + nn * y[k]; o.h[(size_t)o.id(r, k)] = on.hold(a.u, a.v); }
    }
    m_sew.sew(name, layer, o, p);
}

// A collar that stands up round the neck and is folded over: `gap` is half the opening at
// the throat, in radians, `wide` how far the fold stands off at its edge.
void TfTailor::collarFold(const TfPaint& p, float gap, float stand, float fall, float wide, int layer) {
    if (m_d == 2) return;
    const TfShape s = neck(0.0f);
    const std::vector<float> us = spread(gap, TWO_PI - gap, m_sew.n(15, 9, 5));
    const bool turned = fall > 0.0f;
    TfSheet o(turned ? 4 : 3, (int)us.size(), false);
    const float base = 1.488f, top_ = base + stand;
    for (int c = 0; c < o.cols; ++c) {
        const float a = us[(size_t)c], front = 0.5f + 0.5f * std::cos(a), low = -0.030f * front;           // it dips to the throat
        const float y[4] = { turned ? top_ - fall : base, top_, top_ - 0.001f, base }, r[4] = { 0.013f + wide, turned ? 0.013f : 0.011f, 0.007f, 0.006f };
        for (int k = 0; k < o.rows; ++k) {
            const int q = turned ? k : (k == 0 ? 0 : k + (k == 1 ? 0 : 1));
            const float yy = y[q] + low * (q == 1 || q == 2 ? 0.55f : 1.0f);
            const Vec3 on = s.pos(a, std::max(yy, 1.46f)), out(std::sin(a), 0, std::cos(a));
            Vec3 at = on + out * r[q];
            if (q == 0) at = at + Vec3(0, 0, 0.006f * front);
            // Its edge lies on whatever is under it.
            if (m_hasOuter && (q == 0 || q == 3) && (layer >= 4 || m_wear.over == TfOver::None)) {
                const Vec3 w = m_outer.pos(a, yy);
                const float have = std::sqrt(sq(at.x) + sq(at.z)), want = std::sqrt(sq(w.x) + sq(w.z)) + (q == 0 ? 0.0045f : -0.001f);
                if (want > have && have > 1e-3f) { const float grow = std::min(want, have + 0.016f) / have; at.x *= grow; at.z *= grow; }
            }
            at.y = on.y;
            o.at(k, c) = at;
            o.h[(size_t)o.id(k, c)] = trunkHold(0.0f, std::min(yy, 1.52f));
            if (q >= 2) o.ao[(size_t)o.id(k, c)] = 0.45f;
        }
    }
    o.crease[1] = 1;
    m_sew.sew("collar", layer, o, p);
}

void TfTailor::buttons(const TfShape& on, float x, float from, float to, int n, const TfPaint& p, bool pairs) {
    if (m_d) return;
    for (int i = 0; i < n; ++i) for (int k = 0; k < (pairs ? 2 : 1); ++k) {
        const float y = lerpf(from, to, n > 1 ? (float)i / (float)(n - 1) : 0.0f), xx = k ? -x : x, r = pairs ? 0.0095f : 0.0062f, a = angleAt(xx, y, 0.01f), da = r / 0.13f;
        TfSheet b(2, 6, true);
        for (int c = 0; c < 6; ++c) {
            const float t = -TWO_PI * (float)c / 6.0f;
            // Seen from ahead clockwise is outwards for a ring that grows inwards.
            b.at(0, c) = on.off(a + da * std::sin(t), y + r * std::cos(t), 0.001f);
            b.at(1, c) = on.off(a + 0.75f * da * std::sin(t), y + 0.75f * r * std::cos(t), 0.0055f);
            b.h[(size_t)b.id(0, c)] = b.h[(size_t)b.id(1, c)] = on.hold(a, y);
        }
        b.high = true;
        m_sew.sew("button", 5, b, p);
    }
}

void TfTailor::pocket(const TfShape& on, float x, float y, float w, float h, const TfPaint& p, float lift) {
    if (m_d == 2) return;
    const float a0 = angleAt(x - 0.5f * w, y, 0.012f), a1 = angleAt(x + 0.5f * w, y, 0.012f);
    m_sew.sew("pocket", 4, patch(on, m_sew.n(3, 2, 2), 2, [=](float a, float b) { return TfUV{ lerpf(a0, a1, a), y + h * b }; }, lift, true), p);
}

void TfTailor::zip(const TfShape& on, float from, float to, const TfPaint& p) {
    if (m_d == 2) return;
    sash("zip", on, [=](float t) { return TfUV{ 0.0f, lerpf(from, to, t) }; }, 0.012f, 0.0035f, m_sew.n(9, 5, 2), p, 4);
}

void TfTailor::belt(const TfShape& on, float y, float half, const TfPaint& p, bool buckle) {
    m_sew.sew("belt", 4, band(on, onceRound(m_sew.n(20, 12, 7)), y - half, y + half, 0.0045f), p);
    if (buckle && m_d == 0) m_sew.sew("buckle", 5, patch(on, 2, 2, [=](float a, float b) { return TfUV{ (a - 0.5f) * 0.36f, y + (b - 0.5f) * half * 2.3f }; }, 0.008f, true), TfPaint(Vec3(.55f, .48f, .32f), TfStuff::Metal));
}

// Lapels follow the edge of the opening from the button up to the neck, and are laid back.
void TfTailor::lapels(const Shell& s, float button, float wide, float notch, const TfPaint& p) {
    const TfShape on = shapeOf(s);
    if (m_d < 2) for (int i = 0; i < 2; ++i) {
        const float sg = sign(i);
        const TfCut cut = s.cut;
        const TfCurve open_ = s.open;
        m_sew.sew("lapel", 4, patch(on, m_sew.n(3, 2, 2), m_sew.n(8, 4, 2), [=, this_ = this](float a, float b) {
            const float y = lerpf(button, 1.487f, b), across = sg > 0 ? a : 1.0f - a;
            // Widest under the notch; above it is the collar's end.
            const float w = wide * (b < 0.70f ? std::pow(b / 0.70f, 0.75f) : b < 0.76f ? 1.0f - notch : 0.92f - 0.25f * (b - 0.76f));
            return TfUV{ sg * this_->angleAt(open_(y) - 0.002f + w * across, y, cut.ease(y)), y - 0.022f * across * (b > 0.6f ? 1.0f : b / 0.6f) };
        }, 0.0065f, true), p);
    }
    collarFold(p, 0.62f, 0.034f, 0.040f, 0.016f, 4);
}

// ---- shirts and what is worn for one ------------------------------------------------------------------
TfPaint TfTailor::clothOf(TfTop t, const Vec3& c) const {
    const bool wool = t == TfTop::Sweater || t == TfTop::Turtleneck || t == TfTop::Hoodie;
    return TfPaint(c, wool ? TfStuff::Wool : TfStuff::Cloth);
}

void TfTailor::innerCollar(bool under) {
    const TfPaint p = under ? clothOf(m_wear.top, m_wear.cTop) : m_wear.top == TfTop::Polo ? TfPaint(m_wear.cTrim) : dyed(m_wear.cTop);
    const TfShape nk = neck(0.0f);
    switch (m_wear.top) {
    case TfTop::Shirt: case TfTop::Polo: collarFold(p, m_wear.neck == TfNeck::Tie || m_wear.neck == TfNeck::BowTie ? 0.10f : 0.34f, 0.038f, 0.034f, 0.010f, 3); break;
    case TfTop::Turtleneck:
        if (m_d < 2) m_sew.sew("roll", 3, band(nk, onceRound(m_sew.n(14, 9, 6)), 1.495f, 1.558f, 0.0105f), clothOf(m_wear.top, m_wear.cTop));
        break;
    case TfTop::Tee: case TfTop::LongTee: case TfTop::Stripes: case TfTop::Sweater: case TfTop::Jersey: case TfTop::Hoodie:
        if (m_d == 0) m_sew.sew("neckband", 3, band(nk, onceRound(16), 1.487f, 1.504f, 0.0115f), m_wear.top == TfTop::Jersey ? TfPaint(m_wear.cTrim) : under ? p : p.times(0.86f));
        break;
    default: break;
    }
}

void TfTailor::top() {
    const TfTop t = m_wear.top;
    if (t == TfTop::None) return;
    const float w = m_who.fig.female;
    Shell s;
    s.name = "top";
    s.cloth = s.sleeves = dyed(m_wear.cTop, clothOf(t, m_wear.cTop).stuff);
    s.trim = TfPaint(m_wear.cTrim, s.cloth.stuff);
    s.hem = m_wear.low == TfLow::Dungarees ? 1.015f : m_wear.tucked ? 0.985f : 0.885f;
    s.cut.ease = TfCurve{ { 0.88f, 0.021f }, { 1.10f, 0.015f }, { 1.33f, 0.009f }, { 1.45f, 0.007f }, { 1.52f, 0.006f } };
    s.cut.straight = 0.55f - 0.25f * w;
    s.sleeve = 1.270f;
    s.sleeveEase = TfCurve{ { 1.20f, 0.017f }, { 1.45f, 0.007f } };
    switch (t) {
    case TfTop::LongTee: s.sleeve = 0.945f; s.sleeveEase = TfCurve{ { 0.92f, 0.006f }, { 1.20f, 0.007f }, { 1.45f, 0.006f } }; break;
    case TfTop::Stripes: {
        s.sleeve = 0.985f; s.rows = 15;
        s.sleeveEase = TfCurve{ { 0.92f, 0.006f }, { 1.20f, 0.008f }, { 1.45f, 0.006f } };
        s.cloth = s.sleeves = TfPaint(m_wear.cTop);
        s.stripe = { m_wear.cTop, m_wear.cTop, m_wear.cTrim };
        break;
    }
    case TfTop::Shirt: case TfTop::Blouse:
        s.sleeve = 0.935f;
        s.sleeveEase = t == TfTop::Blouse ? TfCurve{ { 0.92f, 0.005f }, { 0.98f, 0.024f }, { 1.20f, 0.020f }, { 1.45f, 0.009f } } : TfCurve{ { 0.92f, 0.007f }, { 1.00f, 0.013f }, { 1.20f, 0.013f }, { 1.45f, 0.007f } };
        s.cuffBand = 0.045f; s.trim = s.cloth.times(0.93f);
        s.opens = true; s.under = &m_skin;
        s.open = t == TfTop::Blouse ? TfCurve{ { 1.34f, 0.0f }, { 1.50f, 0.048f } } : m_wear.neck == TfNeck::Tie || m_wear.neck == TfNeck::BowTie ? TfCurve{ { 1.49f, 0.0f }, { 1.51f, 0.002f } } : TfCurve{ { 1.425f, 0.0f }, { 1.51f, 0.030f } };
        break;
    case TfTop::Polo: s.opens = true; s.under = &m_skin; s.open = TfCurve{ { 1.425f, 0.0f }, { 1.51f, 0.026f } }; s.cuffBand = 0.022f; break;
    case TfTop::Sweater: case TfTop::Turtleneck:
        s.sleeve = 0.925f; s.hem = 0.890f; s.hemBand = 0.055f; s.cuffBand = 0.055f; s.trim = s.cloth.times(0.80f);
        s.cut.ease = TfCurve{ { 0.88f, 0.012f }, { 0.97f, 0.024f }, { 1.20f, 0.022f }, { 1.40f, 0.014f }, { 1.52f, 0.009f } };
        s.sleeveEase = TfCurve{ { 0.92f, 0.008f }, { 0.99f, 0.020f }, { 1.20f, 0.015f }, { 1.45f, 0.011f } };
        break;
    case TfTop::Hoodie:
        s.sleeve = 0.925f; s.hem = 0.875f; s.hemBand = 0.060f; s.cuffBand = 0.055f; s.trim = s.cloth.times(0.82f);
        s.cut.ease = TfCurve{ { 0.87f, 0.013f }, { 0.97f, 0.030f }, { 1.20f, 0.028f }, { 1.40f, 0.018f }, { 1.52f, 0.011f } };
        s.sleeveEase = TfCurve{ { 0.92f, 0.009f }, { 0.99f, 0.026f }, { 1.20f, 0.020f }, { 1.45f, 0.013f } };
        break;
    case TfTop::Tank: s.sleeve = 0.0f; s.tank = true; s.cut.ease = TfCurve{ { 0.88f, 0.019f }, { 1.10f, 0.013f }, { 1.33f, 0.005f }, { 1.45f, 0.003f }, { 1.52f, 0.003f } }; s.cut.straight = 0.2f; break;
    case TfTop::Scrubs: s.sleeve = 1.235f; s.hem = 0.840f; s.cut.ease = TfCurve{ { 0.84f, 0.026f }, { 1.20f, 0.024f }, { 1.40f, 0.013f }, { 1.52f, 0.008f } }; s.cut.straight = 0.9f; s.sleeveEase = TfCurve{ { 1.20f, 0.026f }, { 1.45f, 0.012f } };
        s.opens = true; s.under = &m_skin; s.open = TfCurve{ { 1.375f, 0.0f }, { 1.50f, 0.052f } }; break;
    case TfTop::Jersey: s.sleeve = 1.215f; s.hem = 0.830f; s.cut.ease = TfCurve{ { 0.83f, 0.030f }, { 1.20f, 0.028f }, { 1.40f, 0.015f }, { 1.52f, 0.009f } }; s.cut.straight = 1.0f; s.sleeveEase = TfCurve{ { 1.20f, 0.028f }, { 1.45f, 0.013f } }; s.cuffBand = 0.025f; break;
    default: break;
    }
    if (m_wear.tucked) {
        // It bags over the belt.
        s.cut.ease = TfCurve{ { 0.98f, 0.003f }, { 1.052f, 0.006f }, { 1.10f, 0.022f }, { 1.33f, 0.012f }, { 1.45f, 0.008f }, { 1.52f, 0.006f } };
        s.cut.straight = 0.0f;
    }
    shell(s);
    m_shirtHem = s.hem;
    const TfShape on = shapeOf(s);
    if (s.sleeve > 1.0f || s.sleeve == 0.0f) for (int i = 0; i < 2; ++i) bareArm(i, s.sleeve == 0.0f ? 1.50f : s.sleeve + 0.035f);
    innerCollar(false);
    switch (t) {
    case TfTop::Shirt: case TfTop::Blouse:
        if (m_d < 2) sash("placket", on, [&](float q) { return TfUV{ 0.0f, lerpf(s.hem + 0.004f, t == TfTop::Blouse ? 1.345f : 1.425f, q) }; }, 0.026f, 0.0022f, m_sew.n(8, 4, 2), s.cloth.times(0.95f), 3);
        buttons(on, 0.0f, s.hem + 0.05f, t == TfTop::Blouse ? 1.33f : 1.41f, 6, TfPaint(Vec3(.62f, .60f, .55f), TfStuff::Plastic));
        if (t == TfTop::Shirt && w < 0.5f) pocket(on, 0.075f, 1.285f, 0.090f, 0.095f, s.cloth.times(0.94f), 0.003f);
        break;
    case TfTop::Hoodie: {
        hood(false, s.cloth.times(0.92f));
        // The pouch: wide below, cut away at the sides.
        if (m_d < 2) m_sew.sew("pouch", 4, patch(on, m_sew.n(6, 3, 2), 3, [=, this_ = this](float a, float b) { const float y = lerpf(0.945f, 1.120f, b); return TfUV{ this_->angleAt((2.0f * a - 1.0f) * lerpf(0.138f, 0.090f, b), y, 0.028f), y }; }, 0.008f, true), s.cloth.times(0.93f));
        break;
    }
    case TfTop::Scrubs: pocket(on, 0.070f, 1.260f, 0.085f, 0.095f, s.cloth.times(0.92f)); pocket(on, 0.085f, 0.900f, 0.110f, 0.130f, s.cloth.times(0.92f)); pocket(on, -0.085f, 0.900f, 0.110f, 0.130f, s.cloth.times(0.92f)); break;
    case TfTop::Jersey:
        // A number and nobody's name.
        if (m_d < 2) for (int k = 0; k < 2; ++k) {
            const TfPaint ink(m_wear.cTrim);
            // Read from outside: + x is on the left of whoever looks at the chest.
            const float c = k ? PI : 0.0f, x0 = -0.052f;
            const int digit = (int)(m_who.fig.age) % 5;
            for (int q = 0; q < 2; ++q) {
                // Bars of two figures, each on a grid of three by five.
                static const char* const kFig[5] = { "11 01 01 01 11", "11 10 11 01 11", "11 01 11 01 11", "10 10 11 01 01", "11 10 11 11 11" };
                const char* f = kFig[(digit + q * 2) % 5];
                for (int r = 0; r < 5; ++r) for (int b = 0; b < 2; ++b) if (f[r * 3 + b] == '1') {
                    const float x = x0 + 0.056f * (float)q + 0.024f * (float)b, y = 1.330f - 0.030f * (float)r;
                    m_sew.sew("number", 4, patch(on, 2, 2, [=](float a, float v) { return TfUV{ c - (x + 0.024f * (1.0f - a)) * 7.6f, y - 0.030f * (1.0f - v) }; }, 0.003f), ink);
                }
            }
        }
        break;
    default: break;
    }
}

} // namespace tfolk
} // namespace pm
