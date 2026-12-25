// Whole garments: dresses, and what people wear who came here from everywhere.
#include "TownsfolkBody.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace tfolk {

void TfTailor::whole() {
    const TfWhole k = m_wear.whole;
    if (k == TfWhole::Sari) { sari(); return; }
    const bool coat = m_wear.over != TfOver::None;
    Shell s;
    s.name = "dress"; s.layer = 2; s.rows = 16;
    s.cloth = s.sleeves = dyed(m_wear.cTop);
    s.trim = TfPaint(m_wear.cTrim);
    s.cut.ease = TfCurve{ { 0.40f, 0.080f }, { 0.75f, 0.040f }, { 0.95f, 0.014f }, { 1.10f, 0.009f }, { 1.33f, 0.008f }, { 1.45f, 0.007f }, { 1.52f, 0.005f } };
    s.hem = 0.480f; s.sleeve = 1.290f;
    s.sleeveEase = TfCurve{ { 1.20f, 0.018f }, { 1.45f, 0.007f } };
    s.opens = true; s.under = &m_skin; s.open = TfCurve{ { 1.390f, 0.0f }, { 1.51f, 0.052f } };
    bool trousers_ = false, collar_ = false;
    switch (k) {
    case TfWhole::Summer:
        s.hem = 0.520f; s.sleeve = 0.0f; s.tank = true;
        s.cut.fold = 0.022f; s.cut.folds = 7; s.cut.foldFrom = 0.98f; break;
    case TfWhole::Midi: s.hem = 0.360f; s.cut.fold = 0.020f; s.cut.folds = 6; s.cut.foldFrom = 0.98f; break;
    case TfWhole::ShirtDress:
        s.hem = 0.500f; s.sleeve = 1.080f; s.sleeveEase = TfCurve{ { 1.05f, 0.018f }, { 1.45f, 0.008f } }; s.cuffBand = 0.03f; s.trim = s.cloth.times(0.85f);
        s.cut.fold = 0.012f; s.cut.foldFrom = 0.95f; s.open = TfCurve{ { 1.400f, 0.0f }, { 1.51f, 0.034f } }; collar_ = true; break;
    case TfWhole::Knit:
        s.hem = 0.560f; s.sleeve = 0.930f; s.cuffBand = 0.05f; s.trim = s.cloth.times(0.85f); s.cloth.stuff = s.sleeves.stuff = s.trim.stuff = TfStuff::Wool;
        s.cut.ease = TfCurve{ { 0.50f, 0.026f }, { 0.90f, 0.016f }, { 1.33f, 0.012f }, { 1.52f, 0.008f } }; s.cut.straight = 0.35f;
        s.sleeveEase = TfCurve{ { 0.92f, 0.007f }, { 0.99f, 0.014f }, { 1.45f, 0.010f } }; s.opens = false; break;
    case TfWhole::Evening:
        s.hem = 0.130f; s.rows = 20; s.sleeve = 0.0f; s.tank = true; s.cloth.stuff = TfStuff::Shiny;
        s.cut.ease = TfCurve{ { 0.10f, 0.105f }, { 0.50f, 0.044f }, { 0.80f, 0.012f }, { 1.33f, 0.005f }, { 1.52f, 0.003f } }; s.cut.fold = 0.014f; s.cut.foldFrom = 0.72f; break;
    case TfWhole::Kurta: case TfWhole::Kameez: {
        const bool woman = k == TfWhole::Kameez;
        s.hem = woman ? 0.560f : 0.600f; s.sleeve = woman ? 1.060f : 0.940f; s.cuffBand = 0.028f; s.hemBand = 0.030f; trousers_ = true;
        s.cut.ease = TfCurve{ { 0.55f, 0.044f }, { 0.90f, 0.026f }, { 1.33f, 0.017f }, { 1.45f, 0.011f }, { 1.52f, 0.008f } }; s.cut.straight = woman ? 0.55f : 0.9f;
        s.cut.fold = 0.008f; s.cut.foldFrom = 0.95f;
        s.sleeveEase = TfCurve{ { 0.92f, 0.017f }, { 1.20f, 0.017f }, { 1.45f, 0.011f } }; s.open = TfCurve{ { 1.380f, 0.0f }, { 1.51f, 0.014f } }; break;
    }
    case TfWhole::Abaya: case TfWhole::Thobe: {
        const bool woman = k == TfWhole::Abaya;
        s.hem = woman ? 0.060f : 0.105f; s.rows = 20; s.sleeve = 0.925f; s.cuffBand = woman ? 0.040f : 0.0f;
        s.cut.ease = TfCurve{ { 0.06f, woman ? 0.125f : 0.085f }, { 0.50f, woman ? 0.085f : 0.060f }, { 0.95f, 0.036f }, { 1.33f, 0.024f }, { 1.45f, 0.014f }, { 1.52f, 0.009f } };
        s.cut.straight = 1.0f; s.cut.fold = 0.015f; s.cut.folds = 6; s.cut.foldFrom = 1.05f;
        s.sleeveEase = TfCurve{ { 0.92f, woman ? 0.040f : 0.020f }, { 1.20f, 0.027f }, { 1.45f, 0.014f } }; s.opens = !woman; s.open = TfCurve{ { 1.440f, 0.0f }, { 1.51f, 0.016f } }; collar_ = !woman; break;
    }
    case TfWhole::Boubou:
        s.hem = 0.090f; s.rows = 20; s.sleeve = 1.000f; s.cuffBand = 0.030f; s.hemBand = 0.045f; s.cloth.stuff = s.sleeves.stuff = TfStuff::Shiny;
        s.cut.ease = TfCurve{ { 0.09f, 0.140f }, { 0.50f, 0.110f }, { 0.95f, 0.062f }, { 1.33f, 0.036f }, { 1.45f, 0.020f }, { 1.52f, 0.010f } };
        s.cut.straight = 1.0f; s.cut.fold = 0.024f; s.cut.folds = 6; s.cut.foldFrom = 1.20f;
        s.sleeveEase = TfCurve{ { 0.98f, 0.095f }, { 1.20f, 0.058f }, { 1.45f, 0.019f } }; s.open = TfCurve{ { 1.400f, 0.0f }, { 1.51f, 0.022f } }; break;
    case TfWhole::Wrapper: {
        // Printed cloth: bands of the print go round, the blouse of the same.
        s.hem = 0.150f; s.rows = 21; s.sleeve = 1.170f;
        s.cut.ease = TfCurve{ { 0.15f, 0.052f }, { 0.50f, 0.036f }, { 0.95f, 0.014f }, { 1.33f, 0.009f }, { 1.52f, 0.006f } };
        s.sleeveEase = TfCurve{ { 1.15f, 0.048f }, { 1.25f, 0.026f }, { 1.45f, 0.013f } };
        const Vec3 a = m_wear.cTop, b = m_wear.cTrim, c = m_wear.cNeck;
        s.cloth = s.sleeves = TfPaint(a); s.stripe = { a, a, b, a, c, a };
        s.open = TfCurve{ { 1.400f, 0.0f }, { 1.50f, 0.080f } }; break;
    }
    default: break;
    }
    if (coat) {
        // The coat is what is seen above; the dress comes out below it.
        m_shirtHem = s.hem;
        over();
        if (m_coatHem >= s.hem) {
            Shell low = s;
            low.collar = std::min(1.055f, std::max(m_coatHem + 0.10f, s.hem + 0.06f));
            if (m_coatHem > 0.80f) low.collar = 1.02f;
            low.bareCollar = false; low.opens = false; low.sleeve = 0.0f; low.hemBand = 0.0f; low.rows = 9; low.stripe.clear();
            low.cloth = TfPaint(m_wear.cTop, s.cloth.stuff);
            const TfShape was = m_outer;
            shell(low);
            m_outer = was;
        }
    } else {
        shell(s);
        const TfShape on = shapeOf(s);
        if (s.sleeve > 1.0f || s.sleeve == 0.0f) for (int i = 0; i < 2; ++i) bareArm(i, s.sleeve == 0.0f ? 1.50f : s.sleeve + 0.035f);
        if (collar_) collarFold(s.cloth.times(0.93f), 0.30f, k == TfWhole::Thobe ? 0.032f : 0.036f, k == TfWhole::Thobe ? 0.0f : 0.034f, 0.009f, 3);
        if (k == TfWhole::ShirtDress) { belt(on, 1.100f, 0.016f, TfPaint(m_wear.cTrim, TfStuff::Leather), true); buttons(on, 0.0f, 0.60f, 1.38f, 8, TfPaint(Vec3(.55f, .52f, .46f), TfStuff::Plastic)); }
        if (k == TfWhole::Midi) belt(on, 1.105f, 0.013f, TfPaint(m_wear.cTrim), false);
        if (k == TfWhole::Thobe) buttons(on, 0.0f, 1.30f, 1.43f, 4, s.cloth.times(0.8f));
        if (k == TfWhole::Summer && m_d < 2) {
            // Flowers, or what is one from three metres away.
            const TfPaint petal(m_wear.cTrim);
            for (int i = 0; i < m_sew.n(34, 12, 0); ++i) {
                const float a = 2.399963f * (float)i, y = lerpf(0.55f, 1.38f, wrap01((float)i * 0.7548777f)), r = 0.011f + 0.004f * (float)(i % 3), wide = r / (0.14f + 0.12f * saturate((0.95f - y) * 2.0f));
                m_sew.sew("flower", 3, patch(on, 2, 2, [=](float u, float v) { return TfUV{ a + (u - 0.5f + (v - 0.5f) * 0.5f) * 2.0f * wide, y + (v - 0.5f + (0.5f - u) * 0.5f) * 2.0f * r }; }, 0.006f), petal);
            }
        }
        if (k == TfWhole::Boubou && m_d < 2) {
            // Stitching round the neck and down the breast.
            const TfPaint thread(m_wear.cTrim, TfStuff::Metal);
            for (int i = 0; i < 2; ++i) sash("stitching", on, [=](float t) { return TfUV{ sign(i) * (0.16f + 0.34f * std::sin(PI * t * 0.8f)), lerpf(1.180f, 1.492f, t) }; }, 0.016f, 0.0032f, m_sew.n(9, 5, 2), thread, 3);
            sash("stitching", on, [](float t) { return TfUV{ 0.0f, lerpf(1.150f, 1.400f, t) }; }, 0.050f, 0.0028f, m_sew.n(6, 3, 2), thread, 3);
        }
        if ((k == TfWhole::Kurta || k == TfWhole::Kameez) && m_d < 2) sash("placket", on, [](float t) { return TfUV{ 0.0f, lerpf(1.230f, 1.385f, t) }; }, 0.030f, 0.0028f, m_sew.n(5, 3, 2), s.trim, 3);
        if (k == TfWhole::Abaya && m_d < 2) sash("edge", on, [&](float t) { return TfUV{ 0.0f, lerpf(s.hem + 0.01f, 1.490f, t) }; }, 0.030f, 0.0028f, m_sew.n(12, 6, 2), s.trim, 3);
        m_shirtHem = s.hem;
    }
    if (trousers_) { const float hem = m_coatHem; m_coatHem = std::min(m_coatHem, s.hem); trousers(); m_coatHem = hem; }
    else if (std::min(s.hem, m_coatHem) > 0.10f) {
        const bool tights = m_wear.gloves || m_wear.shoe == TfShoe::TallBoots || m_wear.shoe == TfShoe::Boots;
        for (int i = 0; i < 2; ++i) bareLeg(i, 0.085f, std::min(std::min(s.hem, m_coatHem) + 0.13f, 0.90f), tights ? TfPaint(Vec3(.022f, .020f, .024f), TfStuff::Shiny) : m_skin);
    }
}

// A blouse, five metres of cloth round the hips, and the end of it over the left shoulder.
void TfTailor::sari() {
    const TfPaint cloth = dyed(m_wear.cTop), border(m_wear.cTrim, TfStuff::Metal), blouse(m_wear.cNeck);
    Shell b;
    b.name = "blouse"; b.layer = 2; b.rows = 7;
    b.cloth = b.sleeves = blouse; b.trim = border;
    b.hem = 1.170f; b.sleeve = 1.285f; b.cuffBand = 0.016f;
    b.cut.ease = TfCurve{ { 1.17f, 0.004f }, { 1.45f, 0.006f }, { 1.52f, 0.005f } };
    b.sleeveEase = TfCurve{ { 1.25f, 0.008f }, { 1.45f, 0.006f } };
    b.opens = true; b.under = &m_skin; b.open = TfCurve{ { 1.390f, 0.0f }, { 1.51f, 0.060f } };
    // A hand's breadth of waist is bare.
    TfSheet waist = loft(trunk(TfCut{ TfCurve{ { 0.0f, 0.0f } }, 0, 0, 6, 1, 0, 0 }), onceRound(m_sew.n(22, 12, 7)), m_d == 0 ? spread(1.02f, 1.22f, 5) : spread(1.02f, 1.22f, 2), true);
    waist.low = waist.high = true;
    m_sew.sew("waist", 0, waist, m_skin);
    for (int i = 0; i < 2; ++i) bareArm(i, 1.320f);
    shell(b);
    Shell s;
    s.name = "sari"; s.layer = 2; s.rows = 18;
    s.cloth = cloth; s.trim = border; s.hemBand = 0.040f;
    s.hem = 0.050f; s.collar = 1.070f; s.bareCollar = false;
    s.cut.ease = TfCurve{ { 0.05f, 0.075f }, { 0.45f, 0.046f }, { 0.85f, 0.018f }, { 1.07f, 0.013f } };
    s.cut.fold = 0.012f; s.cut.folds = 5; s.cut.foldFrom = 0.95f;
    shell(s);
    const TfShape skirt_ = shapeOf(s);
    // The pleats, tucked in at the front.
    if (m_d < 2) for (int i = 0; i < m_sew.n(6, 3, 0); ++i) sash("pleat", skirt_, [=](float t) { return TfUV{ (-0.30f + 0.12f * (float)i) * lerpf(1.25f, 0.55f, t), lerpf(0.070f, 1.050f, t) }; }, 0.024f, 0.012f, m_sew.n(9, 5, 2), cloth.times(i % 2 ? 0.86f : 0.97f), 3);
    const TfShape on = trunk(TfCut{ TfCurve{ { 0.60f, 0.040f }, { 1.05f, 0.020f }, { 1.33f, 0.017f }, { 1.45f, 0.014f }, { 1.52f, 0.012f } }, 0.4f, 0, 6, 1, 0, 0 });
    // Across the breast from the right hip, narrowing to the shoulder ...
    auto front = [](float a, float t) { return TfUV{ lerpf(lerpf(-0.55f, -1.42f, t), lerpf(1.65f, -0.52f, std::pow(t, 0.85f)), a), lerpf(1.030f + 0.020f * a, 1.484f, t) }; };
    m_sew.sew("pallu", 4, patch(on, m_sew.n(8, 5, 3), m_sew.n(9, 5, 3), front, 0.004f, true), [&](int, int c) -> const TfPaint* { return m_d < 2 && c == m_sew.n(8, 5, 3) - 1 ? &border : &cloth; });
    // ... over it, and down the back.
    m_sew.sew("pallu", 4, patch(on, m_sew.n(7, 4, 3), m_sew.n(5, 3, 2), [](float a, float t) { return TfUV{ lerpf(-PI + 0.42f, -0.52f, a), lerpf(1.462f, 1.492f, t) }; }, 0.008f, true), cloth);
    m_sew.sew("pallu", 4, slab(on, spread(PI + 0.22f, PI + 1.30f, m_sew.n(6, 4, 3)), spread(0.740f, 1.478f, m_sew.n(10, 5, 3)), 0.005f), [&](int r, int) -> const TfPaint* { return r <= 0 ? &border : &cloth; });
    m_shirtHem = s.hem;
    TfCut outer; outer.ease = TfCurve{ { 0.60f, 0.042f }, { 1.05f, 0.026f }, { 1.33f, 0.022f }, { 1.45f, 0.018f }, { 1.52f, 0.014f } };
    m_outer = trunk(outer);
}

} // namespace tfolk
} // namespace pm
