// From the waist down: trousers of every width, shorts, skirts. And what goes round the
// neck and over the shoulder: ties, scarves, bags.
#include "TownsfolkBody.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace tfolk {

namespace {
float hump(float x, float wide) { return std::exp(-sq(x / wide)); }
bool isSkirt(TfLow l) { return l == TfLow::Mini || l == TfLow::Pencil || l == TfLow::Pleated || l == TfLow::LongSkirt; }
} // namespace

void TfTailor::legs() {
    if (m_wear.low == TfLow::None) return;
    if (isSkirt(m_wear.low)) skirt(); else trousers();
}

void TfTailor::trousers() {
    const TfLow k = m_wear.low;
    // A suit's trousers are of the jacket's cloth, so they are tinted with it.
    const bool suit = m_wear.over == TfOver::Suit && k == TfLow::Trousers && m_wear.whole == TfWhole::None;
    const bool denim = k == TfLow::Jeans || k == TfLow::Slim || k == TfLow::Flared || k == TfLow::Wide || k == TfLow::Dungarees;
    const TfPaint p = suit ? dyed(m_wear.cOver, TfStuff::Wool).times(0.92f) : TfPaint(m_wear.cLow, k == TfLow::Leggings ? TfStuff::Shiny : k == TfLow::Joggers ? TfStuff::Wool : TfStuff::Cloth);
    const TfPaint trim = p.times(0.80f), dark = p.times(0.45f), hemP = k == TfLow::Joggers ? trim : p.times(denim ? 1.25f : 0.90f);
    const bool boots = m_wear.shoe == TfShoe::TallBoots || m_wear.shoe == TfShoe::RainBoots, tucks = boots || m_wear.shoe == TfShoe::WorkBoots;
    const bool shorts = k == TfLow::Shorts;
    float hem = shorts ? 0.545f : k == TfLow::Joggers ? 0.115f : k == TfLow::Leggings ? 0.120f : k == TfLow::Slim ? 0.088f : 0.050f;
    if (tucks) hem = boots ? 0.300f : 0.170f;
    TfCurve ease;
    switch (k) {
    case TfLow::Trousers: ease = TfCurve{ { 0.05f, 0.030f }, { 0.16f, 0.030f }, { 0.35f, 0.022f }, { 0.52f, 0.021f }, { 0.80f, 0.011f }, { 0.95f, 0.006f } }; break;
    case TfLow::Jeans:    ease = TfCurve{ { 0.05f, 0.026f }, { 0.16f, 0.024f }, { 0.35f, 0.015f }, { 0.52f, 0.015f }, { 0.80f, 0.009f }, { 0.95f, 0.006f } }; break;
    case TfLow::Slim:     ease = TfCurve{ { 0.05f, 0.018f }, { 0.22f, 0.014f }, { 0.35f, 0.006f }, { 0.80f, 0.006f }, { 0.95f, 0.005f } }; break;
    case TfLow::Wide:     ease = TfCurve{ { 0.05f, 0.058f }, { 0.35f, 0.042f }, { 0.52f, 0.034f }, { 0.80f, 0.016f }, { 0.95f, 0.007f } }; break;
    case TfLow::Flared:   ease = TfCurve{ { 0.05f, 0.058f }, { 0.25f, 0.030f }, { 0.48f, 0.008f }, { 0.80f, 0.006f }, { 0.95f, 0.005f } }; break;
    case TfLow::Cargo:    ease = TfCurve{ { 0.05f, 0.032f }, { 0.35f, 0.028f }, { 0.52f, 0.027f }, { 0.80f, 0.016f }, { 0.95f, 0.007f } }; break;
    case TfLow::Joggers:  ease = TfCurve{ { 0.10f, 0.008f }, { 0.19f, 0.026f }, { 0.52f, 0.024f }, { 0.80f, 0.014f }, { 0.95f, 0.007f } }; break;
    case TfLow::Dungarees: ease = TfCurve{ { 0.05f, 0.034f }, { 0.35f, 0.030f }, { 0.52f, 0.028f }, { 0.80f, 0.020f }, { 0.95f, 0.016f } }; break;
    case TfLow::Shorts:   ease = TfCurve{ { 0.53f, 0.034f }, { 0.80f, 0.018f }, { 0.95f, 0.007f } }; break;
    default:              ease = TfCurve{ { 0.05f, 0.003f }, { 0.95f, 0.004f } }; break;
    }
    if (tucks) ease = TfCurve{ { hem, 0.003f }, { hem + 0.12f, 0.018f }, { 0.55f, 0.018f }, { 0.80f, 0.011f }, { 0.95f, 0.006f } };
    const float full = 0.93f + m_legX(0.93f) + ease(0.93f) - 0.002f, topY = m_coatHem < 0.84f ? std::min(m_coatHem + 0.13f, full) : full;
    for (int i = 0; i < 2; ++i) {
        const TfShape s = leg(i, ease);
        const int n = m_sew.n(12, 7, 4);
        std::vector<float> ys = spread(hem, std::min(topY, 0.93f), m_d == 0 ? std::max(5, (int)((topY - hem) * 12.0f)) : m_d == 1 ? 5 : 2, { !shorts ? 0.50f : 0.0f, m_d == 0 ? hem + 0.035f : 0.0f });
        if (topY > 0.94f) for (float t : m_d == 0 ? std::vector<float>{ 0.6f } : std::vector<float>{ 0.75f }) ys.push_back(0.93f + (topY - 0.93f) * t);
        const int rows = (int)ys.size() + 1;
        TfSheet o(rows, n, true);
        for (int r = 0; r < rows; ++r) {
            const float y = ys[(size_t)std::max(r - 1, 0)];
            const Vec3 mid = lerp(s.pos(0, y), s.pos(PI, y), 0.5f);
            for (int c = 0; c < n; ++c) {
                const float a = TWO_PI * ((float)c + 0.5f) / (float)n;
                Vec3 q = s.pos(a, y);
                const Vec3 d = q - mid;
                const size_t id = (size_t)o.id(r, c);
                if (r == 0) { if (m_d < 2) q = mid + d * 0.80f + Vec3(0, 0.005f, 0); }
                else if (m_d == 0 && !shorts && k != TfLow::Leggings) {
                    // It breaks over the shoe and creases behind the knee.
                    const float deep = 0.0052f * hump(y - hem - 0.045f, 0.045f) * (k == TfLow::Slim ? 0.5f : 1.0f) + 0.0040f * hump(y - 0.50f, 0.06f) * (std::cos(a) < 0 ? 1.0f : 0.35f) + 0.0030f * hump(y - 0.86f, 0.04f);
                    q = q + normalizeSafe(d, Vec3(0, 0, 1)) * (deep * std::sin(y * 165.0f + 2.5f * std::sin(a + 0.6f)));
                    // Pressed ones have an edge down the front.
                    if (k == TfLow::Trousers && y < 0.75f) q.z += 0.006f * hump(std::sin(a), 0.25f) * (std::cos(a) > 0 ? 1.0f : -1.0f);
                }
                o.p[id] = q; o.h[id] = s.hold(a, y);
                const float inside = sign(i) * std::sin(a) < -0.4f ? 1.0f : 0.0f;
                o.ao[id] = (1.0f - 0.40f * inside * saturate((y - 0.35f) / 0.5f)) * (r == 0 ? 0.45f : 1.0f);
                // Jeans are paler where they are worn.
                if (denim) o.tone[id] = Vec3(1, 1, 1) * (1.0f + 0.55f * saturate(std::cos(a)) * (hump(y - 0.72f, 0.14f) + 0.7f * hump(y - 0.49f, 0.06f)));
            }
        }
        o.low = o.high = true; o.crease[1] = 1;
        m_sew.sew(i ? "trousers r" : "trousers l", 1, o, [&](int r, int) -> const TfPaint* { return r <= 0 ? &dark : m_d == 0 && r == 1 && (denim || k == TfLow::Joggers) ? &hemP : &p; });
        if (shorts) bareLeg(i, 0.085f, hem + 0.06f, m_skin);
        if (k == TfLow::Leggings && !tucks) bareLeg(i, 0.085f, hem + 0.03f, m_skin);
        if (k == TfLow::Cargo && m_d < 2) m_sew.sew("cargo pocket", 2, patch(s, 3, 2, [&](float a, float b) { return TfUV{ sign(i) * HALF_PI + (a - 0.5f) * 1.5f, lerpf(0.560f, 0.700f, b) }; }, 0.012f, true), p.times(0.92f));
        if (k == TfLow::Joggers && m_d < 2 && m_wear.cTrim.x > 0.3f)
            sash("stripe", s, [&](float t) { return TfUV{ sign(i) * HALF_PI, lerpf(hem + 0.02f, 0.92f, t) }; }, 0.024f, 0.0022f, m_sew.n(9, 5, 2), TfPaint(m_wear.cTrim), 2);
    }
    if (m_coatHem < 0.84f) return;                              // nothing of the waist is seen
    // The seat: closed between the legs, open to the shirt.
    const TfCut cut{ TfCurve{ { 0.84f, k == TfLow::Dungarees ? 0.026f : 0.010f }, { 0.95f, k == TfLow::Dungarees ? 0.030f : 0.009f }, { 1.06f, k == TfLow::Dungarees ? 0.030f : 0.013f } }, 0, 0, 6, 1, 0, 0 };
    const TfShape s = trunk(cut);
    const float up = k == TfLow::Dungarees && m_wear.over == TfOver::None ? 1.075f : m_wear.tucked && m_coatHem > 5.0f ? 1.048f : std::min(1.048f, std::max(std::min(m_shirtHem, m_coatHem) + 0.06f, 0.95f));
    TfSheet w = loft(s, onceRound(m_sew.n(20, 12, 7)), m_d == 0 ? spread(0.842f, up, 5, { 0.875f }) : m_d == 1 ? spread(0.842f, up, 3) : spread(0.850f, up, 2), true);
    for (int c = 0; c < w.cols; ++c) {
        Vec3& q = w.at(0, c);
        q.x *= 0.62f; q.z *= 0.80f; w.ao[(size_t)w.id(0, c)] = 0.45f;
    }
    w.low = w.high = true;
    m_sew.sew("seat", 1, w, [&](int r, int) -> const TfPaint* { return r >= w.rows - 1 ? &dark : &p; });
    if (k == TfLow::Dungarees && m_wear.over == TfOver::None && m_hasOuter) { bib(p); return; }
    if (m_wear.tucked && m_wear.over != TfOver::Guard) {
        const bool dressy = k == TfLow::Trousers || denim || k == TfLow::Cargo;
        belt(s, 1.034f, 0.016f, dressy ? TfPaint(m_wear.cShoe * 0.6f + Vec3(.01f, .008f, .006f), TfStuff::Leather) : trim, dressy);
    }
    if (m_d == 0 && denim) for (int i = 0; i < 2; ++i) {
        // Pockets behind, and the seam of the ones in front.
        m_sew.sew("back pocket", 2, patch(s, 3, 3, [&](float a, float b) { return TfUV{ PI + sign(i) * 0.52f + (a - 0.5f) * 0.52f, lerpf(0.905f, 1.000f, b) }; }, 0.0035f, true), p.times(0.90f));
        sash("seam", s, [&](float t) { return TfUV{ sign(i) * lerpf(0.72f, 1.25f, t), 1.020f - 0.055f * t * t }; }, 0.004f, 0.0018f, 5, p.times(1.7f), 2);
    }
}

// What makes dungarees of trousers: a bib with a pocket, a lower one behind, straps with brass on them.
void TfTailor::bib(const TfPaint& p) {
    const TfShape on = m_outer;
    const TfTailor* const me = this;
    const TfPaint seam = p.times(1.5f), brass(Vec3(.58f, .42f, .15f), TfStuff::Metal);
    auto panel = [&](const char* name, float mid, float top_, float low, float high) {
        m_sew.sew(name, 4, patch(on, m_sew.n(6, 4, 3), m_sew.n(6, 3, 2), [=](float a, float b) { const float y = lerpf(1.045f, top_, b); return TfUV{ mid + me->angleAt((2.0f * a - 1.0f) * lerpf(low, high, std::pow(b, 0.7f)), y, 0.02f), y }; }, 0.017f, true), p);
    };
    panel("bib", 0.0f, 1.335f, 0.150f, 0.090f);
    panel("bib", PI, 1.250f, 0.150f, 0.045f);
    if (m_d == 2) return;
    for (int i = 0; i < 2; ++i) {
        const float sg = sign(i), a0 = angleAt(0.078f, 1.33f, 0.02f);
        sash("strap", on, [=](float t) {
            // Up from the bib's corner, over the shoulder, and down to the middle of the back.
            if (t < 0.40f) return TfUV{ sg * lerpf(a0, 0.62f, t / 0.40f), lerpf(1.318f, 1.455f, t / 0.40f) };
            if (t < 0.65f) { const float k = (t - 0.40f) / 0.25f; return TfUV{ sg * lerpf(0.62f, PI - 0.60f, k), 1.455f + 0.034f * std::sin(PI * k) }; }
            const float k = (t - 0.65f) / 0.35f;
            return TfUV{ sg * lerpf(PI - 0.60f, PI - 0.12f, k), lerpf(1.455f, 1.235f, k) };
        }, 0.030f, 0.0130f, m_sew.n(14, 8, 3), p.times(0.92f), 5);
        if (m_d == 0) m_sew.sew("clasp", 6, patch(on, 2, 2, [=, this_ = this](float a, float b) { const float y = 1.298f + 0.026f * b; return TfUV{ this_->angleAt(sg * 0.076f + (a - 0.5f) * 0.026f, y, 0.02f), y }; }, 0.0220f, true), brass);
    }
    m_sew.sew("bib pocket", 5, patch(on, 3, 2, [=, this_ = this](float a, float b) { const float y = 1.195f + 0.085f * b; return TfUV{ this_->angleAt((a - 0.5f) * 0.115f, y, 0.02f), y }; }, 0.0205f, true), p.times(0.88f));
    if (m_d == 0) sash("seam", on, [=, this_ = this](float t) { return TfUV{ this_->angleAt((t - 0.5f) * 0.170f, 1.322f, 0.02f), 1.322f }; }, 0.004f, 0.0190f, 5, seam, 5);
}

void TfTailor::skirt() {
    const TfLow k = m_wear.low;
    const TfPaint cloth(m_wear.cLow, k == TfLow::Pencil ? TfStuff::Wool : TfStuff::Cloth);
    Shell s;
    s.name = "skirt"; s.layer = 2;
    s.cloth = cloth; s.trim = cloth.times(0.85f);
    s.collar = 1.055f; s.bareCollar = false;
    s.hem = k == TfLow::Mini ? 0.640f : k == TfLow::Pencil ? 0.500f : k == TfLow::Pleated ? 0.480f : 0.170f;
    s.rows = k == TfLow::LongSkirt ? 13 : 9;
    s.cut.ease = k == TfLow::Pencil ? TfCurve{ { 0.45f, 0.020f }, { 0.80f, 0.010f }, { 1.06f, 0.010f } } : k == TfLow::Mini ? TfCurve{ { 0.64f, 0.032f }, { 0.90f, 0.012f }, { 1.06f, 0.010f } }
             : k == TfLow::Pleated ? TfCurve{ { 0.45f, 0.092f }, { 0.72f, 0.046f }, { 0.86f, 0.012f }, { 1.06f, 0.008f } } : TfCurve{ { 0.17f, 0.125f }, { 0.50f, 0.074f }, { 0.86f, 0.012f }, { 1.06f, 0.008f } };
    if (k == TfLow::Pleated) { s.cut.fold = 0.016f; s.cut.folds = m_d == 0 ? 13 : 7; s.cut.foldFrom = 0.85f; }
    if (k == TfLow::LongSkirt) { s.cut.fold = 0.020f; s.cut.folds = 6; s.cut.foldFrom = 0.84f; }
    // Under a coat only what comes out of it, and the coat holds it in.
    if (m_coatHem < 0.80f) { s.cut.ease = TfCurve{ { 0.17f, k == TfLow::LongSkirt ? 0.090f : 0.040f }, { 0.50f, 0.036f }, { 0.80f, 0.010f }, { 1.06f, 0.008f } }; s.cut.fold *= 0.5f; s.cut.foldFrom = 0.62f; }
    if (m_coatHem < 0.80f) s.collar = std::max(m_coatHem + 0.12f, s.hem + 0.06f);
    const bool hidden = m_coatHem < s.hem - 0.01f;
    const TfShape was = m_outer; const bool had = m_hasOuter;
    if (!hidden) shell(s);
    m_outer = was; m_hasOuter = had;                            // a bag still hangs on the coat
    const bool tights = m_wear.gloves || m_wear.shoe == TfShoe::TallBoots || m_wear.shoe == TfShoe::Boots || m_coatHem < 0.80f;
    const TfPaint leg_ = tights ? TfPaint(Vec3(.022f, .020f, .024f), TfStuff::Shiny) : m_skin;
    const float hem = std::min(s.hem, m_coatHem);
    for (int i = 0; i < 2; ++i) bareLeg(i, 0.085f, std::min(hem + 0.13f, 0.90f), leg_);
    if (m_wear.tucked && m_coatHem > 5.0f && m_d < 2) belt(shapeOf(s), 1.035f, 0.018f, cloth.times(0.6f), false);
}

// ---- round the neck ---------------------------------------------------------------------------------------
void TfTailor::neckwear() {
    if (!m_hasOuter || m_wear.neck == TfNeck::None) return;
    const TfShape on = m_outer;
    const TfPaint c(m_wear.cNeck), wool(m_wear.cNeck, TfStuff::Wool);
    const bool coat = m_wear.over != TfOver::None;
    const float room = coat ? 0.018f : 0.0f;
    auto loop = [&](const char* name, float r, float thick, float y, const TfPaint& p, float drop) {
        std::vector<TfBead> l;
        const int n = m_sew.n(15, 9, 6);
        for (int i = 0; i <= n; ++i) {
            const float a = PI + TWO_PI * (float)i / (float)n, front = 0.5f + 0.5f * std::cos(a);
            l.push_back({ Vec3(r * std::sin(a), y - drop * front + 0.004f * std::sin(a * 5.0f), r * 1.05f * std::cos(a) + 0.010f * front), thick * (1.0f + 0.10f * std::sin(a * 3.0f)), thick * 1.15f, trunkHold(0.0f, 1.500f) });
        }
        m_sew.sew(name, 6, tube(l, m_sew.n(7, 5, 4), Vec3(0, 1, 0)), p);
    };
    switch (m_wear.neck) {
    case TfNeck::Tie:
        if (m_d == 2) { sash("tie", on, [](float t) { return TfUV{ 0.0f, lerpf(1.10f, 1.49f, t) }; }, 0.075f, 0.010f, 2, c, 5); break; }
        {
            // Two blades of a tie are one here: broad below, narrow at the knot, a point at the end.
            const bool shut = coat && !m_wear.open;
            const float end = shut ? 1.150f : 1.030f;
            TfSheet t(m_sew.n(9, 5, 3), 5, false);
            for (int r = 0; r < t.rows; ++r) for (int k = 0; k < 5; ++k) {
                const float v = (float)r / (float)(t.rows - 1), y = lerpf(end, 1.478f, v), wide = lerpf(0.040f, 0.017f, std::pow(v, 0.8f)) * (r == 0 ? 0.12f : 1.0f), x = (float)(k - 2) * 0.5f * wide, a = angleAt(x, y, 0.016f);
                t.at(r, k) = on.off(a, y, k == 0 || k == 4 ? -0.002f : k == 2 ? 0.0058f : 0.0048f);
                t.h[(size_t)t.id(r, k)] = on.hold(a, y);
            }
            m_sew.sew("tie", 3, t, c);
            m_sew.sew("knot", 5, ball(on.off(0.0f, 1.486f, 0.006f), Vec3(0.0155f, 0.0165f, 0.0095f), trunkHold(0, 1.49f), m_sew.n(6, 4, 4), 2), c.times(0.85f));
        }
        break;
    case TfNeck::BowTie:
        for (int i = 0; i < 2 && m_d < 2; ++i) m_sew.sew("bow", 5, tube({ { on.off(0, 1.490f, 0.010f), 0.006f, 0.005f, trunkHold(0, 1.49f) }, { on.off(0, 1.490f, 0.010f) + Vec3(sign(i) * 0.030f, 0.001f, -0.003f), 0.018f, 0.006f, trunkHold(0, 1.49f) } }, 6, Vec3(0, 1, 0)), c);
        break;
    case TfNeck::Scarf: case TfNeck::LongScarf: {
        const bool long_ = m_wear.neck == TfNeck::LongScarf;
        loop("scarf", 0.082f + room, 0.027f, 1.527f, wool, 0.030f);
        if (m_d == 2) break;
        loop("scarf", 0.076f + room, 0.023f, 1.560f, wool.times(0.90f), 0.030f);
        for (int i = 0; i < (long_ ? 2 : 1); ++i) {
            const float x = i ? -0.055f : 0.045f, end = long_ ? 1.02f + 0.07f * (float)i : 1.260f;
            sash("scarf end", on, [&](float t) { const float y = lerpf(end, 1.490f, t); return TfUV{ angleAt(x * (0.7f + 0.3f * (1.0f - t)), y, 0.04f), y }; }, 0.078f, 0.017f, m_sew.n(8, 4, 2), wool.times(0.95f), 5);
        }
        break;
    }
    case TfNeck::Shawl:
        loop("shawl", 0.092f + room, 0.022f, 1.512f, c, 0.020f);
        for (int i = 0; i < 2; ++i) sash("shawl end", on, [&](float t) { const float y = lerpf(0.930f + 0.05f * (float)i, 1.490f, t); return TfUV{ sign(i) * angleAt(0.082f, y, 0.03f), y }; }, 0.105f, 0.015f, m_sew.n(9, 5, 2), c.times(0.95f), 5);
        break;
    case TfNeck::Beads: case TfNeck::Lanyard: {
        if (m_d == 2) break;
        // Both hang in a line from the nape to the breast.
        const bool card = m_wear.neck == TfNeck::Lanyard;
        const float low = card ? 1.180f : 1.385f;
        for (int i = 0; i < 2; ++i) sash(card ? "lanyard" : "beads", on, [&](float t) { return TfUV{ sign(i) * lerpf(0.015f, 0.85f, t), lerpf(low, 1.494f, std::pow(t, card ? 0.9f : 1.6f)) }; }, card ? 0.010f : 0.008f, card ? 0.003f : 0.007f, m_sew.n(8, 4, 2), TfPaint(m_wear.cNeck, card ? TfStuff::Cloth : TfStuff::Metal), 5);
        if (card) m_sew.sew("card", 5, patch(on, 2, 2, [&](float a, float b) { return TfUV{ (a - 0.5f) * 0.42f, lerpf(1.105f, 1.182f, b) }; }, 0.006f, true), TfPaint(Vec3(.66f, .66f, .63f), TfStuff::Plastic));
        break;
    }
    case TfNeck::Kerchief:
        loop("kerchief", 0.066f + room, 0.013f, 1.510f, c, 0.022f);
        if (m_d < 2) m_sew.sew("knot", 6, ball(Vec3(0, 1.482f, 0.086f + room), Vec3(0.014f, 0.012f, 0.010f), trunkHold(0, 1.48f), 6, 3), c);
        break;
    case TfNeck::Stethoscope: {
        if (m_d == 2) break;
        const TfPaint hose(Vec3(.015f, .015f, .018f), TfStuff::Plastic);
        for (int i = 0; i < 2; ++i) sash("hose", on, [&](float t) { const float q = lerpf(0.0f, 1.0f, t); return TfUV{ sign(i) * lerpf(0.36f, 2.75f, q), 1.490f - (i ? 0.215f : 0.170f) * sq(saturate(1.0f - 2.2f * q)) }; }, 0.009f, 0.0095f, m_sew.n(12, 6, 3), hose, 6);
        m_sew.sew("bell", 6, ball(on.off(0.36f, 1.268f, 0.012f), Vec3(0.017f, 0.017f, 0.006f), trunkHold(0.05f, 1.27f), m_sew.n(8, 5, 4), 3), TfPaint(Vec3(.5f, .5f, .52f), TfStuff::Metal));
        break;
    }
    default: break;
    }
}

// ---- bags ---------------------------------------------------------------------------------------------------
// Two straps of a rucksack, from under the arm over the shoulder.
void TfTailor::straps(const TfShape& on, float x, float down, const TfPaint& p) {
    if (m_d == 2) return;
    for (int i = 0; i < 2; ++i) {
        const float sg = sign(i), a0 = angleAt(x + 0.030f, down, 0.03f), a1 = angleAt(x, 1.430f, 0.02f);
        sash("strap", on, [=](float t) {
            // Up the breast, over the top at the slope of the shoulder, a little way down behind.
            if (t < 0.55f) { const float k = t / 0.55f; return TfUV{ sg * lerpf(a0, a1, k), lerpf(down, 1.445f, k) }; }
            const float k = (t - 0.55f) / 0.45f;
            return TfUV{ sg * lerpf(a1, PI - 0.62f, k), 1.445f + 0.040f * std::sin(PI * std::min(1.0f, k * 1.05f)) - 0.025f * k };
        }, 0.044f, 0.0105f, m_sew.n(12, 7, 3), p, 6);
    }
}

void TfTailor::bag() {
    if (!m_hasOuter || m_wear.bag == TfBag::None) return;
    const TfShape on = m_outer;
    const TfBag k = m_wear.bag;
    const TfPaint c(m_wear.cBag, k == TfBag::Shoulder || k == TfBag::Crossbody ? TfStuff::Leather : TfStuff::Cloth), dark = c.times(0.6f), lighter = c.times(1.35f);
    const TfHold back = mixHold(trunkHold(0, 1.40f), trunkHold(0, 1.20f), 0.35f);
    const float behind = on.pos(PI, 1.30f).z;
    switch (k) {
    case TfBag::Rucksack: case TfBag::School: {
        const bool school = k == TfBag::School;
        const float h = school ? 0.190f : 0.215f, d = school ? 0.075f : 0.082f, w = school ? 0.155f : 0.150f, y = 1.265f;
        TfSheet b = block(Vec3(0, y, behind - d + 0.010f), Vec3(w, h, d), Quat::rotX(0.05f), back, 3.0f, m_sew.n(12, 8, 6));
        // Rounded at the top, and packed.
        for (int cc = 0; cc < b.cols; ++cc) { Vec3& q = b.at(3, cc); q.y += 0.020f * (1.0f - sq(q.x / w)); Vec3& u = b.at(2, cc); u.y -= 0.028f; u.z -= 0.004f; }
        m_sew.sew("rucksack", 6, b, c);
        if (m_d < 2) {
            m_sew.sew("front pocket", 6, block(Vec3(0, y - 0.075f, behind - 2.0f * d - 0.008f), Vec3(w * 0.78f, h * 0.44f, 0.026f), Quat::rotX(0.05f), back, 3.0f, m_sew.n(10, 6, 4)), lighter);
            if (m_d == 0) m_sew.sew("handle", 6, tube({ { Vec3(-0.026f, y + h, behind - d), 0.005f, 0.004f, back }, { Vec3(-0.018f, y + h + 0.028f, behind - d), 0.005f, 0.004f, back }, { Vec3(0.018f, y + h + 0.028f, behind - d), 0.005f, 0.004f, back }, { Vec3(0.026f, y + h, behind - d), 0.005f, 0.004f, back } }, 5, Vec3(0, 0, 1)), dark);
        }
        straps(on, 0.082f, 1.120f, dark);
        break;
    }
    case TfBag::CourierBox: {
        // What comes on a bicycle: a cube with a band that shines.
        const float w = 0.200f, h = 0.205f, d = 0.170f, y = 1.300f;
        const Vec3 mid(0, y, behind - d + 0.004f);
        m_sew.sew("box", 6, block(mid, Vec3(w, h, d), Quat::identity(), back, 14.0f, m_sew.n(16, 8, 4)), c);
        if (m_d < 2) m_sew.sew("shine", 6, block(mid + Vec3(0, -0.060f, 0), Vec3(w + 0.0025f, 0.014f, d + 0.0025f), Quat::identity(), back, 14.0f, m_sew.n(16, 8, 4)), TfPaint(Vec3(.72f, .72f, .66f), TfStuff::Shiny));
        straps(on, 0.088f, 1.140f, dark);
        break;
    }
    case TfBag::Messenger: case TfBag::Crossbody: {
        const bool small_ = k == TfBag::Crossbody;
        // Hung from the left shoulder, it lies behind the right hip, where the hand does not swing.
        const TfHold hip = mixHold(TfHold::on(m_rig.pelvis), trunkHold(0, 1.10f), 0.4f);
        const float y = small_ ? 0.985f : 0.945f;
        const Vec3 at = on.off(small_ ? 0.75f : 2.45f, y, small_ ? 0.030f : 0.042f);
        const Quat turn = Quat::rotY(small_ ? 0.60f : 2.55f);
        const Vec3 half = small_ ? Vec3(0.100f, 0.068f, 0.030f) : Vec3(0.175f, 0.122f, 0.043f);
        m_sew.sew("bag", 6, block(at, half, turn, hip, 6.0f, m_sew.n(12, 8, 4)), c);
        if (m_d < 2) m_sew.sew("flap", 6, block(at + rotate(turn, Vec3(0, half.y * 0.32f, half.z * 0.60f)), Vec3(half.x * 1.01f, half.y * 0.70f, half.z * 0.46f), turn, hip, 6.0f, m_sew.n(12, 8, 4)), lighter);
        for (int i = 0; i < 2; ++i) sash("strap", on, [&](float t) {
            const float a = i ? lerpf(2.30f, TWO_PI - 1.35f, t) : lerpf(small_ ? 1.05f : 1.45f, -1.20f, t);
            return TfUV{ a, lerpf(1.035f, 1.486f, std::pow(t, 0.92f)) };
        }, small_ ? 0.020f : 0.040f, 0.0105f, m_sew.n(12, 7, 4), dark, 6);
        break;
    }
    case TfBag::Shoulder: case TfBag::Tote: {
        const bool tote = k == TfBag::Tote;
        const TfHold hip = mixHold(trunkHold(0.05f, 1.36f), TfHold::on(m_rig.pelvis), 0.35f);
        const float sg = 1.0f, x = m_w(1.15f) + 0.055f, y = tote ? 1.060f : 1.120f, z = -0.135f;
        const Vec3 at(sg * x, y, z);
        const Vec3 half = tote ? Vec3(0.038f, 0.170f, 0.150f) : Vec3(0.045f, 0.095f, 0.125f);
        const Quat turn = Quat::rotY(0.22f * sg);
        TfSheet b = block(at, half, turn, hip, 5.0f, m_sew.n(12, 8, 4));
        for (int cc = 0; cc < b.cols; ++cc) { Vec3& q = b.at(3, cc); q = at + (q - at) * Vec3(0.60f, 1.0f, tote ? 1.0f : 0.80f); }
        m_sew.sew("bag", 6, b, c);
        if (m_d == 2) break;
        const Vec3 top_ = on.off(HALF_PI - 0.25f, 1.482f, 0.014f);
        for (int i = 0; i < 2; ++i) {
            // Two handles over one shoulder.
            const float e = i ? 0.055f : -0.055f;
            m_sew.sew("handle", 6, tube({ { at + Vec3(-0.004f, half.y * 0.94f, 0.5f * half.z), 0.004f, 0.011f, hip }, { Vec3(lerpf(at.x, top_.x, 0.55f) + 0.018f, lerpf(at.y + half.y, top_.y, 0.70f), 0.055f + e * 0.2f), 0.004f, 0.011f, trunkHold(0.14f, 1.42f) },
                { Vec3(top_.x, top_.y + 0.004f, 0.004f + e * 0.4f), 0.005f, 0.011f, trunkHold(0.14f, 1.47f) }, { Vec3(lerpf(at.x, top_.x, 0.55f) + 0.018f, lerpf(at.y + half.y, top_.y, 0.70f), -0.120f + e * 0.2f), 0.004f, 0.011f, trunkHold(0.14f, 1.42f) },
                { at + Vec3(-0.004f, half.y * 0.94f, -0.5f * half.z), 0.004f, 0.011f, hip } }, 5, Vec3(1, 0, 0)), dark);
        }
        break;
    }
    case TfBag::Bum: {
        const TfHold h = trunkHold(0, 1.05f);
        belt(on, 1.060f, 0.012f, dark, false);
        m_sew.sew("bum bag", 6, block(on.off(0.12f, 1.050f, 0.030f), Vec3(0.105f, 0.052f, 0.036f), Quat::rotY(0.08f), h, 3.0f, m_sew.n(10, 7, 4)), c);
        break;
    }
    default: break;
    }
}

} // namespace tfolk
} // namespace pm
