// What is worn over the rest: suits and overcoats with lapels, quilted jackets, leather,
// denim and rainwear, and the coats that say what somebody does for a living.
#include "TownsfolkBody.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace tfolk {

namespace {
const TfPaint kBrass(Vec3(.60f, .44f, .15f), TfStuff::Metal), kSteel(Vec3(.45f, .46f, .48f), TfStuff::Metal), kDarkButton(Vec3(.018f, .016f, .015f), TfStuff::Plastic);
const Vec3 kReflex(.72f, .72f, .66f);
} // namespace

void TfTailor::over() {
    switch (m_wear.over) {
    case TfOver::Suit: case TfOver::Blazer: case TfOver::Overcoat: case TfOver::Trench: case TfOver::Peacoat: tailored(m_wear.over); break;
    case TfOver::Puffer: case TfOver::LongPuffer: case TfOver::Gilet: quilted(m_wear.over); break;
    case TfOver::Doorman: case TfOver::Guard: case TfOver::LabCoat: case TfOver::ChefWhites: case TfOver::HiVis: uniform(m_wear.over); break;
    default: casual(m_wear.over); break;
    }
}

// Lapels, a shoulder with some padding, a waist.
void TfTailor::tailored(TfOver kind) {
    const float w = m_who.fig.female;
    const bool coat = kind == TfOver::Overcoat || kind == TfOver::Trench, pea = kind == TfOver::Peacoat, two = kind == TfOver::Trench || pea;
    const TfStuff st = kind == TfOver::Trench ? TfStuff::Cloth : TfStuff::Wool;
    const TfPaint shirt = clothOf(m_wear.top, m_wear.cTop);
    Shell s;
    s.name = "jacket"; s.layer = 3;
    s.cloth = s.sleeves = dyed(m_wear.cOver, st);
    s.trim = s.cloth.times(0.85f);
    s.under = &shirt; s.opens = true;
    const float e = coat ? 0.032f : pea ? 0.028f : 0.019f;
    s.hem = kind == TfOver::Overcoat ? 0.500f : kind == TfOver::Trench ? 0.460f : pea ? 0.800f : 0.810f + 0.020f * w;
    s.rows = coat ? 16 : 12;
    s.cut.ease = coat ? TfCurve{ { 0.45f, e + 0.040f }, { 0.80f, e + 0.018f }, { 1.02f, e }, { 1.12f, e - 0.004f }, { 1.33f, e - 0.004f }, { 1.45f, 0.021f }, { 1.482f, 0.020f }, { 1.52f, 0.013f } }
                      : TfCurve{ { 0.80f, e + 0.012f }, { 0.92f, e + 0.004f }, { 1.12f, e }, { 1.33f, e - 0.002f }, { 1.45f, 0.016f }, { 1.482f, 0.017f }, { 1.52f, 0.011f } };
    s.cut.straight = coat ? 0.80f - 0.35f * w : 0.62f - 0.45f * w;
    if (coat) { s.cut.fold = 0.010f; s.cut.folds = 5; s.cut.foldFrom = 0.95f; }
    s.sleeve = coat ? 0.918f : 0.932f;
    s.sleeveEase = TfCurve{ { 0.92f, coat ? 0.026f : 0.015f }, { 1.17f, coat ? 0.024f : 0.015f }, { 1.38f, coat ? 0.021f : 0.013f }, { 1.45f, coat ? 0.019f : 0.013f } };
    const float button = kind == TfOver::Overcoat ? 1.190f : kind == TfOver::Trench ? 1.270f : pea ? 1.300f : two ? 1.20f : 1.135f;
    const bool open_ = m_wear.open && !two;
    if (open_) s.open = TfCurve{ { s.hem, 0.075f }, { 1.05f, 0.060f }, { 1.30f, 0.066f }, { 1.50f, 0.050f } };
    else s.open = TfCurve{ { s.hem, coat || pea ? 0.004f : 0.034f }, { button - (coat ? 0.25f : 0.14f), 0.0f }, { button, 0.0f }, { 1.400f, two ? 0.034f : 0.046f }, { 1.50f, 0.052f } };
    // An open coat shows the shirt above the belt and the trousers below it.
    shell(s);
    m_coatHem = s.hem;
    const TfShape on = shapeOf(s);
    innerCollar(true);
    if (open_ && m_d < 2) {
        const TfPaint legs_(m_wear.cLow);
        m_sew.sew("front", 4, patch(on, 3, m_sew.n(4, 2, 2), [=, this_ = this](float a, float b) { const float y = lerpf(s.hem + 0.002f, 1.03f, b); return TfUV{ this_->angleAt(s.open(y) * (2.0f * a - 1.0f), y, s.cut.ease(y)), y }; }, 0.0015f), legs_);
    }
    lapels(s, open_ ? std::min(button, 1.15f) : button, two ? 0.074f : coat ? 0.066f : 0.056f - 0.008f * w, two ? 0.05f : 0.32f, s.cloth.times(0.93f));
    if (!open_) {
        if (two) buttons(on, 0.062f, kind == TfOver::Trench ? 1.13f : 0.99f, 1.26f, kind == TfOver::Trench ? 2 : 3, kDarkButton, true);
        else buttons(on, 0.0f, coat ? 1.00f : 1.045f, button, coat ? 3 : 2, kDarkButton);
    }
    if (m_d < 2 && !two && kind != TfOver::Overcoat) {
        // The breast pocket, sometimes with a corner of white in it, and two flaps.
        pocket(on, -0.080f, 1.318f, 0.080f, 0.018f, s.cloth.times(0.84f), 0.0035f);
        if (m_d == 0 && w < 0.5f && m_wear.neck == TfNeck::Tie) pocket(on, -0.080f, 1.334f, 0.052f, 0.014f, TfPaint(Vec3(.68f, .67f, .64f)), 0.0050f);
    }
    if (m_d < 2) for (int i = 0; i < 2; ++i) pocket(on, sign(i) * (coat ? 0.125f : 0.115f), coat ? 0.945f : 0.965f, 0.115f, 0.046f, s.cloth.times(0.86f));
    if (kind == TfOver::Trench) {
        belt(on, 1.080f, 0.022f, s.cloth.times(0.82f), true);
        // The flap over the shoulder and the straps on the sleeves.
        if (m_d == 0) for (int i = 0; i < 2; ++i) {
            m_sew.sew("epaulet", 4, patch(on, 2, 4, [=](float a, float b) { const float t = sign(i) * (HALF_PI + 0.18f * (0.5f - a)); return TfUV{ t, lerpf(1.447f, 1.500f, b) }; }, 0.007f, true), s.cloth.times(0.90f));
            m_sew.sew("cuff strap", 4, band(arm(i, s.sleeveEase), onceRound(12), 0.965f, 0.985f, 0.004f), s.cloth.times(0.82f));
        }
    }
    // A bit of the shirt under the sleeve.
    if (!coat && m_d == 0 && m_wear.top == TfTop::Shirt) for (int i = 0; i < 2; ++i) m_sew.sew("cuff", 2, band(arm(i, TfCurve{ { 0.0f, 0.007f } }), onceRound(10), 0.920f, 0.945f, 0.001f), shirt);
}

// Down in tubes. A gilet is one without sleeves, over whatever has some.
void TfTailor::quilted(TfOver kind) {
    const TfPaint inner = clothOf(m_wear.top, m_wear.cTop);
    Shell s;
    s.name = "puffer"; s.layer = 3;
    s.cloth = s.sleeves = dyed(m_wear.cOver, TfStuff::Shiny);
    s.trim = s.cloth.times(0.70f);
    s.under = &inner; s.opens = true;
    const bool long_ = kind == TfOver::LongPuffer, vest = kind == TfOver::Gilet;
    s.hem = long_ ? 0.560f : 0.870f;
    s.cut.puff = vest ? 0.012f : 0.017f; s.cut.tubes = long_ ? 10.5f : 13.0f;
    s.cut.ease = TfCurve{ { 0.50f, 0.050f }, { 0.87f, 0.030f }, { 1.00f, 0.046f }, { 1.33f, 0.040f }, { 1.45f, 0.027f }, { 1.482f, 0.024f }, { 1.52f, 0.018f } };
    if (vest) s.cut.ease = TfCurve{ { 0.87f, 0.028f }, { 1.00f, 0.034f }, { 1.33f, 0.028f }, { 1.45f, 0.018f }, { 1.52f, 0.014f } };
    s.cut.straight = 0.85f;
    s.open = m_wear.open || vest ? TfCurve{ { s.hem, 0.034f }, { 1.20f, 0.040f }, { 1.50f, 0.045f } } : TfCurve{ { 1.440f, 0.0f }, { 1.51f, 0.022f } };
    if (!vest) { s.sleeve = 0.922f; s.sleeveEase = TfCurve{ { 0.92f, 0.018f }, { 0.97f, 0.034f }, { 1.20f, 0.034f }, { 1.45f, 0.027f } }; }
    else {
        // The jumper's own sleeves come out of it.
        Shell in;
        in.cloth = in.sleeves = inner; in.trim = inner.times(0.85f); in.layer = 2;
        in.sleeve = 0.930f; in.cuffBand = 0.05f; in.sleeveEase = TfCurve{ { 0.92f, 0.008f }, { 0.99f, 0.019f }, { 1.45f, 0.010f } };
        for (int i = 0; i < 2; ++i) sleeve(i, in);
        // Its armholes have an edge.
    }
    shell(s);
    m_coatHem = s.hem;
    const TfShape on = shapeOf(s);
    if (!(m_wear.open || vest)) zip(on, s.hem, 1.47f, s.trim);
    if (m_wear.top == TfTop::Hoodie) hood(false, inner); else collarFold(s.cloth.times(0.92f), 0.26f, 0.058f, 0.0f, 0.014f, 4);
    innerCollar(true);
    if (m_d == 0 && !vest) for (int i = 0; i < 2; ++i) m_sew.sew("cuff", 3, band(arm(i, s.sleeveEase), onceRound(12), 0.920f, 0.945f, -0.002f), s.trim);
}

void TfTailor::casual(TfOver kind) {
    const TfPaint inner = clothOf(m_wear.top, m_wear.cTop);
    const float w = m_who.fig.female;
    Shell s;
    s.name = "jacket"; s.layer = 3; s.under = &inner; s.opens = true;
    s.hem = 0.885f; s.sleeve = 0.925f;
    s.cut.ease = TfCurve{ { 0.86f, 0.017f }, { 0.96f, 0.026f }, { 1.33f, 0.022f }, { 1.45f, 0.015f }, { 1.52f, 0.011f } };
    s.cut.straight = 0.65f - 0.25f * w;
    s.sleeveEase = TfCurve{ { 0.92f, 0.012f }, { 1.00f, 0.018f }, { 1.20f, 0.017f }, { 1.45f, 0.013f } };
    s.cloth = s.sleeves = dyed(m_wear.cOver);
    s.trim = s.cloth.times(0.80f);
    const TfCurve ajar{ { 0.45f, 0.040f }, { 1.10f, 0.046f }, { 1.35f, 0.056f }, { 1.50f, 0.050f } }, shut{ { 1.400f, 0.0f }, { 1.51f, 0.034f } };
    s.open = m_wear.open ? ajar : shut;
    switch (kind) {
    case TfOver::Biker: {
        s.cloth = s.sleeves = dyed(m_wear.cOver, TfStuff::Leather); s.trim = s.cloth.times(0.8f);
        s.hem = 0.940f;
        s.cut.ease = TfCurve{ { 0.93f, 0.014f }, { 1.33f, 0.014f }, { 1.45f, 0.013f }, { 1.52f, 0.009f } };
        s.sleeveEase = TfCurve{ { 0.92f, 0.010f }, { 1.20f, 0.013f }, { 1.45f, 0.011f } };
        s.open = m_wear.open ? ajar : TfCurve{ { 1.250f, 0.0f }, { 1.40f, 0.045f }, { 1.50f, 0.052f } };
        shell(s);
        const TfShape on = shapeOf(s);
        lapels(s, 1.255f, 0.070f, 0.10f, s.cloth.times(0.86f));
        if (m_d < 2) {
            // The zip runs aslant, and so do the pockets.
            if (!m_wear.open) sash("zip", on, [&](float t) { return TfUV{ lerpf(0.42f, 0.10f, t), lerpf(0.950f, 1.255f, t) }; }, 0.009f, 0.004f, m_sew.n(7, 3, 2), kSteel, 4);
            for (int i = 0; i < 2; ++i) sash("pocket zip", on, [&](float t) { return TfUV{ sign(i) * lerpf(0.95f, 0.70f, t), lerpf(1.020f, 1.095f, t) }; }, 0.008f, 0.004f, 3, kSteel, 4);
            belt(on, 0.962f, 0.018f, s.cloth.times(0.75f), true);
        }
        break;
    }
    case TfOver::Denim: {
        s.hem = 0.925f; s.hemBand = 0.045f; s.cuffBand = 0.045f; s.trim = s.cloth.times(0.86f);
        s.cut.ease = TfCurve{ { 0.92f, 0.016f }, { 1.33f, 0.019f }, { 1.45f, 0.014f }, { 1.52f, 0.010f } };
        shell(s);
        const TfShape on = shapeOf(s);
        collarFold(s.cloth.times(0.92f), 0.42f, 0.036f, 0.042f, 0.016f, 4);
        for (int i = 0; i < 2; ++i) {
            pocket(on, sign(i) * 0.082f, 1.270f, 0.084f, 0.082f, s.cloth.times(0.92f), 0.0035f);
            pocket(on, sign(i) * 0.082f, 1.338f, 0.088f, 0.022f, s.cloth.times(0.84f), 0.0060f);
            // The seams, in a lighter thread.
            if (m_d == 0) sash("seam", on, [&](float t) { return TfUV{ sign(i) * lerpf(0.42f, 0.66f, t), lerpf(0.975f, 1.262f, t) }; }, 0.0045f, 0.0016f, 6, s.cloth.times(1.9f), 4);
        }
        if (!m_wear.open) buttons(on, 0.0f, 0.950f, 1.385f, 5, kBrass);
        break;
    }
    case TfOver::Raincoat: case TfOver::Shell: {
        const bool rain = kind == TfOver::Raincoat;
        s.cloth = s.sleeves = dyed(m_wear.cOver, TfStuff::Shiny); s.trim = s.cloth.times(0.78f);
        s.hem = rain ? 0.640f : 0.850f; s.rows = rain ? 14 : 12;
        s.cut.ease = rain ? TfCurve{ { 0.60f, 0.056f }, { 0.90f, 0.040f }, { 1.33f, 0.030f }, { 1.45f, 0.020f }, { 1.52f, 0.013f } } : TfCurve{ { 0.84f, 0.026f }, { 1.00f, 0.032f }, { 1.33f, 0.028f }, { 1.45f, 0.019f }, { 1.52f, 0.013f } };
        s.cut.straight = 1.0f;
        if (rain) { s.cut.fold = 0.012f; s.cut.folds = 6; s.cut.foldFrom = 1.05f; }
        s.sleeveEase = TfCurve{ { 0.92f, 0.018f }, { 1.20f, 0.026f }, { 1.45f, 0.019f } };
        s.open = TfCurve{ { 1.450f, 0.0f }, { 1.51f, 0.020f } };
        shell(s);
        const TfShape on = shapeOf(s);
        zip(on, s.hem + 0.01f, 1.465f, rain ? s.trim : TfPaint(m_wear.cTrim, TfStuff::Plastic));
        if (m_wear.hat != TfHat::Hood) hood(false, s.cloth.times(0.88f));
        for (int i = 0; i < 2; ++i) {
            pocket(on, sign(i) * 0.115f, rain ? 0.900f : 0.950f, 0.120f, 0.030f, s.trim);
            // A shell has a yoke of another colour over the shoulders.
            if (!rain && m_d < 2) m_sew.sew("yoke", 4, band(arm(i, s.sleeveEase), onceRound(m_sew.n(12, 8, 5)), 1.340f, 1.385f, 0.0025f), TfPaint(m_wear.cTrim, TfStuff::Shiny));
        }
        if (!rain && m_d < 2) m_sew.sew("chest band", 4, band(on, onceRound(m_sew.n(22, 14, 8)), 1.275f, 1.320f, 0.0025f), TfPaint(m_wear.cTrim, TfStuff::Shiny));
        break;
    }
    case TfOver::Cardigan: {
        s.cloth = s.sleeves = dyed(m_wear.cOver, TfStuff::Wool); s.trim = s.cloth.times(0.82f);
        s.hem = 0.840f; s.hemBand = 0.040f; s.cuffBand = 0.050f;
        s.cut.ease = TfCurve{ { 0.83f, 0.018f }, { 0.95f, 0.024f }, { 1.33f, 0.018f }, { 1.45f, 0.013f }, { 1.52f, 0.009f } };
        s.open = m_wear.open ? ajar : TfCurve{ { 1.200f, 0.0f }, { 1.40f, 0.034f }, { 1.51f, 0.050f } };
        shell(s);
        const TfShape on = shapeOf(s);
        const TfCurve gap = s.open;
        // The band round the edge, up one side and down the other.
        if (m_d < 2) for (int i = 0; i < 2; ++i) sash("edge", on, [&](float t) { const float y = lerpf(s.hem + 0.004f, 1.500f, i ? t : 1.0f - t); return TfUV{ sign(i) * angleAt(gap(y) + 0.012f, y, s.cut.ease(y)), y }; }, 0.026f, 0.0040f, m_sew.n(9, 4, 2), s.trim, 4);
        if (!m_wear.open) buttons(on, 0.0f, 0.900f, 1.190f, 5, kDarkButton);
        break;
    }
    case TfOver::Bomber: {
        s.cloth = s.sleeves = dyed(m_wear.cOver, TfStuff::Shiny); s.trim = TfPaint(m_wear.cTrim, TfStuff::Wool);
        s.hem = 0.910f; s.hemBand = 0.050f; s.cuffBand = 0.048f;
        s.cut.ease = TfCurve{ { 0.90f, 0.011f }, { 0.99f, 0.036f }, { 1.20f, 0.034f }, { 1.40f, 0.024f }, { 1.45f, 0.018f }, { 1.52f, 0.011f } };
        s.sleeveEase = TfCurve{ { 0.92f, 0.008f }, { 0.985f, 0.028f }, { 1.20f, 0.026f }, { 1.45f, 0.018f } };
        s.open = m_wear.open ? ajar : TfCurve{ { 1.430f, 0.0f }, { 1.51f, 0.030f } };
        shell(s);
        const TfShape on = shapeOf(s);
        if (!m_wear.open) zip(on, s.hem, 1.45f, kSteel);
        if (m_d < 2) m_sew.sew("collar", 4, band(neck(0.0f), onceRound(m_sew.n(16, 10, 6)), 1.488f, 1.520f, 0.0150f), s.trim);
        break;
    }
    case TfOver::Parka: {
        s.hem = 0.690f; s.rows = 14;
        s.cut.ease = TfCurve{ { 0.68f, 0.050f }, { 0.95f, 0.040f }, { 1.33f, 0.034f }, { 1.45f, 0.023f }, { 1.52f, 0.015f } };
        s.cut.straight = 0.9f;
        s.sleeveEase = TfCurve{ { 0.92f, 0.020f }, { 1.20f, 0.028f }, { 1.45f, 0.022f } };
        s.open = m_wear.open ? ajar : TfCurve{ { 1.450f, 0.0f }, { 1.51f, 0.020f } };
        shell(s);
        const TfShape on = shapeOf(s);
        if (!m_wear.open && m_d < 2) sash("flap", on, [&](float t) { return TfUV{ 0.06f, lerpf(s.hem + 0.01f, 1.465f, t) }; }, 0.050f, 0.0055f, m_sew.n(9, 5, 2), s.cloth.times(0.90f), 4);
        for (int i = 0; i < 2; ++i) { pocket(on, sign(i) * 0.115f, 0.880f, 0.125f, 0.130f, s.cloth.times(0.90f), 0.007f); pocket(on, sign(i) * 0.115f, 1.000f, 0.130f, 0.030f, s.cloth.times(0.82f), 0.009f); }
        if (m_d == 0) belt(on, 1.085f, 0.006f, s.trim, false);
        if (m_wear.hat != TfHat::Hood) {
            hood(false, s.cloth.times(0.90f));
            // Its edge of fur lies round the neck.
            if (m_d < 2) {
                std::vector<TfBead> l;
                const int n = m_sew.n(13, 8, 5);
                for (int i = 0; i < n; ++i) { const float a = PI + lerpf(-2.7f, 2.7f, (float)i / (float)(n - 1)), k = 0.5f - 0.5f * std::cos(a); l.push_back({ Vec3((0.105f + 0.030f * k) * std::sin(a), 1.512f + 0.010f * k + (i % 2 ? 0.004f : 0.0f), (0.100f + 0.036f * k) * std::cos(a)), 0.017f, 0.017f, trunkHold(0, 1.44f) }); }
                m_sew.sew("fur", 5, tube(l, m_sew.n(6, 4, 3), Vec3(0, 1, 0)), TfPaint(m_wear.cTrim, TfStuff::Wool));
            }
        }
        break;
    }
    default: shell(s); break;
    }
    m_coatHem = s.hem;
    if (m_wear.open && m_d < 2 && s.hem < 0.98f) {
        const TfShape on = shapeOf(s);
        const TfPaint legs_(m_wear.cLow);
        m_sew.sew("front", 3, patch(on, 3, 2, [=, this_ = this](float a, float b) { const float y = lerpf(s.hem + 0.002f, m_wear.tucked ? 1.02f : 0.90f, b); return TfUV{ this_->angleAt(s.open(y) * (2.0f * a - 1.0f), y, s.cut.ease(y)), y }; }, 0.0012f), legs_);
    }
    innerCollar(true);
}

// ---- what is worn to work ------------------------------------------------------------------------
void TfTailor::uniform(TfOver kind) {
    const TfPaint inner = clothOf(m_wear.top, m_wear.cTop);
    Shell s;
    s.name = "uniform"; s.layer = 3; s.under = &inner; s.opens = true;
    s.cloth = s.sleeves = dyed(m_wear.cOver);
    s.sleeve = 0.928f;
    s.cut.straight = 0.7f;
    s.cut.ease = TfCurve{ { 0.45f, 0.050f }, { 0.85f, 0.030f }, { 1.33f, 0.022f }, { 1.45f, 0.016f }, { 1.52f, 0.011f } };
    s.sleeveEase = TfCurve{ { 0.92f, 0.015f }, { 1.20f, 0.017f }, { 1.45f, 0.013f } };
    s.trim = TfPaint(m_wear.cTrim);
    switch (kind) {
    case TfOver::Doorman: {
        // A long coat, two rows of brass, braid at the cuffs and on the shoulders.
        s.cloth.stuff = s.sleeves.stuff = TfStuff::Wool;
        s.hem = 0.500f; s.rows = 16; s.cuffBand = 0.060f;
        s.cut.fold = 0.010f; s.cut.folds = 5; s.cut.foldFrom = 0.95f;
        s.open = TfCurve{ { 1.440f, 0.0f }, { 1.51f, 0.024f } };
        shell(s);
        const TfShape on = shapeOf(s);
        const TfPaint gold(Vec3(.52f, .36f, .10f), TfStuff::Metal);
        buttons(on, 0.062f, 1.000f, 1.400f, 5, gold, true);
        if (m_d < 2) {
            belt(on, 1.075f, 0.018f, TfPaint(m_wear.cTrim), true);
            for (int i = 0; i < 2; ++i) {
                m_sew.sew("braid", 4, band(arm(i, s.sleeveEase), onceRound(m_sew.n(12, 8, 5)), 0.992f, 1.000f, 0.0035f), gold);
                m_sew.sew("epaulet", 4, patch(on, 3, 4, [=](float a, float b) { return TfUV{ sign(i) * HALF_PI + 0.42f * (a - 0.5f), lerpf(1.440f, 1.497f, b) }; }, 0.010f, true), gold);
            }
            collarFold(TfPaint(m_wear.cTrim), 0.30f, 0.040f, 0.038f, 0.014f, 4);
        }
        break;
    }
    case TfOver::Guard: {
        // Somebody's private guard: a dark shirt with a plain shield and a word on nothing.
        s.hem = 0.960f; s.rows = 11;
        s.cut.ease = TfCurve{ { 0.95f, 0.012f }, { 1.05f, 0.020f }, { 1.33f, 0.016f }, { 1.45f, 0.012f }, { 1.52f, 0.009f } };
        s.open = TfCurve{ { 1.440f, 0.0f }, { 1.51f, 0.022f } }; s.cuffBand = 0.045f; s.trim = s.cloth.times(0.8f);
        shell(s);
        const TfShape on = shapeOf(s);
        collarFold(s.cloth.times(0.85f), 0.20f, 0.036f, 0.036f, 0.010f, 4);
        buttons(on, 0.0f, 1.03f, 1.43f, 6, kDarkButton);
        for (int i = 0; i < 2; ++i) { pocket(on, sign(i) * 0.080f, 1.270f, 0.094f, 0.100f, s.cloth.times(0.88f)); pocket(on, sign(i) * 0.080f, 1.350f, 0.098f, 0.024f, s.cloth.times(0.75f), 0.006f); }
        if (m_d < 2) {
            m_sew.sew("shield", 5, patch(on, 3, 3, [=, this_ = this](float a, float b) { const float y = 1.383f + 0.042f * b; return TfUV{ this_->angleAt(0.080f + (a - 0.5f) * (0.034f - 0.018f * (1.0f - b) * (1.0f - b)), y, 0.014f), y }; }, 0.008f, true), TfPaint(Vec3(.62f, .60f, .52f), TfStuff::Metal));
            belt(trunk(s.cut), 0.985f, 0.026f, TfPaint(Vec3(.012f, .012f, .012f), TfStuff::Leather), true);
            const TfHold hip = trunkHold(0.0f, 0.97f);
            for (int i = 0; i < 2; ++i) m_sew.sew("pouch", 5, block(Vec3(sign(i) * (m_w(0.98f) + 0.024f), 0.975f, 0.030f), Vec3(0.018f, 0.042f, 0.030f), Quat::identity(), hip), TfPaint(Vec3(.014f, .014f, .014f), TfStuff::Leather));
            // The radio on the shoulder, and its lead.
            const TfHold ch = trunkHold(0.09f, 1.41f);
            m_sew.sew("radio", 5, block(on.off(-0.62f, 1.425f, 0.016f), Vec3(0.017f, 0.028f, 0.012f), Quat::rotY(-0.5f), ch), TfPaint(Vec3(.016f, .016f, .018f), TfStuff::Plastic));
            m_sew.sew("patch", 5, patch(arm(1, s.sleeveEase), 3, 3, [](float a, float b) { return TfUV{ HALF_PI + (a - 0.5f) * 1.0f, 1.330f + 0.060f * b }; }, 0.0035f, true), TfPaint(m_wear.cTrim));
        }
        break;
    }
    case TfOver::LabCoat: {
        s.hem = 0.560f; s.rows = 14;
        s.cut.fold = 0.008f; s.cut.foldFrom = 1.0f;
        s.open = m_wear.open ? TfCurve{ { 0.55f, 0.070f }, { 1.05f, 0.052f }, { 1.50f, 0.052f } } : TfCurve{ { 0.55f, 0.030f }, { 0.75f, 0.0f }, { 1.230f, 0.0f }, { 1.50f, 0.055f } };
        shell(s);
        const TfShape on = shapeOf(s);
        lapels(s, 1.235f, 0.052f, 0.25f, s.cloth.times(0.94f));
        for (int i = 0; i < 2; ++i) pocket(on, sign(i) * 0.115f, 0.880f, 0.125f, 0.150f, s.cloth.times(0.93f));
        pocket(on, 0.085f, 1.270f, 0.085f, 0.095f, s.cloth.times(0.93f));
        if (m_d == 0) for (int i = 0; i < 2; ++i) m_sew.sew("pen", 5, patch(on, 2, 2, [=, this_ = this](float a, float b) { const float y = 1.320f + 0.062f * b; return TfUV{ this_->angleAt(0.066f + 0.014f * (float)i + 0.007f * a, y, 0.02f), y }; }, 0.008f, true), TfPaint(i ? Vec3(.40f, .03f, .03f) : Vec3(.03f, .06f, .35f), TfStuff::Plastic));
        buttons(on, 0.0f, 0.86f, 1.21f, 3, TfPaint(Vec3(.55f, .55f, .52f), TfStuff::Plastic));
        break;
    }
    case TfOver::ChefWhites: {
        s.hem = 0.850f;
        s.cut.ease = TfCurve{ { 0.84f, 0.024f }, { 1.33f, 0.020f }, { 1.45f, 0.014f }, { 1.52f, 0.010f } };
        s.open = TfCurve{ { 1.470f, 0.0f }, { 1.51f, 0.014f } }; s.cuffBand = 0.060f; s.trim = s.cloth.times(0.90f);
        shell(s);
        const TfShape on = shapeOf(s);
        buttons(on, 0.058f, 1.080f, 1.420f, 5, TfPaint(m_wear.cTrim, TfStuff::Plastic), true);
        if (m_d < 2) sash("front", on, [&](float t) { return TfUV{ lerpf(0.52f, 0.62f, t), lerpf(s.hem + 0.01f, 1.440f, t) }; }, 0.006f, 0.0035f, m_sew.n(8, 4, 2), s.cloth.times(0.75f), 4);
        collarFold(s.cloth.times(0.95f), 0.16f, 0.040f, 0.0f, 0.004f, 4);
        break;
    }
    default: {
        // A vest that is seen before its owner: over a hoodie or a jacket, with two bands of silver.
        const TfPaint glow(kReflex, TfStuff::Shiny);
        Shell in;
        in.cloth = in.sleeves = inner; in.trim = inner.times(0.8f); in.layer = 2; in.name = "under";
        in.hem = 0.870f; in.collar = 1.10f; in.hemBand = 0.050f; in.sleeve = 0.930f; in.cuffBand = 0.05f; in.rows = 6;
        in.cut.ease = TfCurve{ { 0.86f, 0.014f }, { 0.96f, 0.022f } }; in.cut.straight = 0.5f;
        in.sleeveEase = TfCurve{ { 0.92f, 0.010f }, { 0.99f, 0.021f }, { 1.45f, 0.012f } };
        shell(in);
        s.sleeve = 0.0f; s.hem = 0.920f;
        s.cut.ease = TfCurve{ { 0.90f, 0.032f }, { 1.33f, 0.029f }, { 1.45f, 0.020f }, { 1.52f, 0.013f } };
        s.open = m_wear.open ? TfCurve{ { 0.92f, 0.040f }, { 1.50f, 0.050f } } : TfCurve{ { 1.300f, 0.0f }, { 1.50f, 0.050f } };
        shell(s);
        const TfShape on = shapeOf(s);
        for (float y : { 1.030f, 1.170f }) m_sew.sew("reflector", 4, band(on, onceRound(m_sew.n(22, 14, 8)), y, y + 0.045f, 0.0030f), glow);
        if (m_d < 2) for (int i = 0; i < 2; ++i) for (int k = 0; k < 2; ++k) {
            const float side = sign(i);
            sash("reflector", on, [=](float t) { return TfUV{ side * (k ? lerpf(2.55f, 2.35f, t) : lerpf(0.55f, 0.85f, t)), lerpf(1.215f, 1.462f, t) }; }, 0.045f, 0.0032f, m_sew.n(5, 3, 2), glow, 4);
        }
        if (m_wear.top == TfTop::Hoodie) hood(false, inner);
        break;
    }
    }
    if (kind != TfOver::HiVis) m_coatHem = s.hem; else m_coatHem = 0.870f;
    innerCollar(true);
}

// A bib and a skirt, tied behind. It goes over everything on the front.
void TfTailor::apron() {
    if (!m_hasOuter) return;
    const TfShape on = m_outer;
    const TfPaint p(m_wear.cTrim), dark = p.times(0.75f);
    const bool bib = m_wear.over != TfOver::ChefWhites;
    TfShape low = trunk(TfCut{ TfCurve{ { 0.50f, 0.050f }, { 0.90f, 0.036f }, { 1.05f, 0.030f } }, 0.6f, 0.006f, 4, 0.95f, 0, 0 });
    m_sew.sew("apron", 4, slab(low, spread(-1.45f, 1.45f, m_sew.n(13, 7, 4)), spread(0.560f, 1.070f, m_sew.n(9, 5, 3)), 0.004f), p);
    if (bib) m_sew.sew("bib", 4, patch(on, m_sew.n(7, 4, 3), m_sew.n(7, 4, 2), [=, this_ = this](float a, float b) { const float y = lerpf(1.050f, 1.365f, b); return TfUV{ this_->angleAt((2.0f * a - 1.0f) * lerpf(0.145f, 0.100f, b), y, 0.02f), y }; }, 0.012f, true), p);
    if (m_d < 2) {
        belt(low, 1.060f, 0.010f, dark, false);
        if (bib) for (int i = 0; i < 2; ++i) sash("strap", on, [=, this_ = this](float t) { return TfUV{ sign(i) * lerpf(this_->angleAt(0.092f, 1.36f, 0.02f), 1.15f, t), lerpf(1.355f, 1.488f, t) }; }, 0.020f, 0.0065f, 5, dark, 5);
        pocket(low, 0.0f, 0.830f, 0.190f, 0.110f, p.times(0.90f), 0.007f);
    }
}

} // namespace tfolk
} // namespace pm
