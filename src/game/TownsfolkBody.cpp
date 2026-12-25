#include "TownsfolkBody.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace tfolk {

namespace {
// The sine and the cosine of a rounded box rather than of a circle.
float boxed(float s, float e) { return s < 0.0f ? -std::pow(-s, e) : std::pow(s, e); }
constexpr float kTrunkBox = 2.0f / 2.35f, kLimbBox = 1.0f;
float hump(float x, float wide) { return std::exp(-sq(x / wide)); }
// 0 under the joint, 1 over it, half on it.
float past(float y, float joint, float half) { return smoothstep01((y - joint + half) / (2.0f * half)); }
constexpr float kShoulderY = 1.45f, kHipY = 0.93f;
// The root of the neck is not level: low at the throat, higher at the sides, highest behind.
float rise(float cs) { return 0.030f * (1.0f - std::pow(0.5f + 0.5f * cs, 1.5f)); }
} // namespace

TfTailor::TfTailor(const HumanRig& rig, const TfPersona& who, const TfOutfit& wears, int detail, TfMesh& out)
    : m_rig(rig), m_who(who), m_wear(wears), m_out(out), m_sew(out, detail), m_d(detail) {
    const TfFigure& f = who.fig;
    const float w = f.female, g = clampf(f.fat, -1.0f, 1.6f), up = std::max(g, 0.0f), m = f.muscle, kid = f.child ? 1.0f : 0.0f;
    m_fat = g;
    // Half the width, and how far it goes to the front and to the back. Below the
    // hips it is the line round both legs, which is what a skirt hangs from.
    m_w = TfCurve{ { 0.10f, 0.145f }, { 0.50f, 0.158f + 0.012f * up }, { 0.80f, 0.176f + 0.012f * g + 0.005f * w }, { 0.92f, 0.179f + 0.020f * g + 0.004f * w }, { 1.00f, 0.163f + 0.024f * g + 0.002f * w },
                   { 1.10f, 0.147f + 0.032f * g - 0.018f * w * (1.0f - 0.5f * saturate(up)) }, { 1.20f, 0.150f + 0.026f * g - 0.018f * w }, { 1.32f, 0.166f + 0.015f * g + 0.012f * m - 0.014f * w - 0.012f * kid },
                   { 1.40f, 0.172f + 0.010f * g + 0.012f * m - 0.014f * w - 0.016f * kid }, { 1.450f, 0.174f + 0.006f * g + 0.010f * m - 0.014f * w - 0.016f * kid },
                   { 1.482f, 0.142f + 0.006f * g + 0.012f * m - 0.012f * w - 0.014f * kid }, { 1.512f, 0.080f + 0.006f * up + 0.006f * m - 0.009f * w - 0.006f * kid }, { 1.54f, 0.066f + 0.005f * up - 0.008f * w } };
    m_f = TfCurve{ { 0.10f, 0.075f }, { 0.50f, 0.088f + 0.010f * up }, { 0.80f, 0.100f + 0.010f * g }, { 0.92f, 0.104f + 0.014f * g }, { 1.02f, 0.106f + 0.024f * g }, { 1.12f, 0.104f + 0.026f * g - 0.008f * w },
                   { 1.22f, 0.110f + 0.022f * g - 0.006f * w }, { 1.33f, 0.120f + 0.012f * g + 0.010f * m - 0.014f * w - 0.006f * kid }, { 1.41f, 0.108f + 0.006f * g + 0.008f * m - 0.010f * w }, { 1.45f, 0.086f + 0.004f * g },
                   { 1.482f, 0.064f }, { 1.512f, 0.056f + 0.004f * up }, { 1.54f, 0.052f } };
    m_b = TfCurve{ { 0.10f, 0.090f }, { 0.50f, 0.095f + 0.010f * up }, { 0.80f, 0.108f + 0.010f * g }, { 0.92f, 0.118f + 0.016f * g }, { 1.02f, 0.100f + 0.018f * g }, { 1.12f, 0.088f + 0.022f * g }, { 1.24f, 0.100f + 0.016f * g - 0.006f * w },
                   { 1.36f, 0.114f + 0.010f * g + 0.008f * m - 0.012f * w - 0.008f * kid }, { 1.43f, 0.108f + 0.008f * g + 0.006f * m - 0.012f * w }, { 1.482f, 0.086f + 0.008f * up + 0.008f * m - 0.010f * w }, { 1.512f, 0.068f + 0.006f * up - 0.006f * w }, { 1.54f, 0.060f } };
    const float thick = 1.0f + 0.13f * g + 0.10f * m - 0.13f * w - 0.12f * kid;
    m_armX = TfCurve{ { 0.92f, 0.0255f * (0.4f + 0.6f * thick) }, { 1.02f, 0.034f * thick }, { 1.11f, 0.042f * thick }, { 1.17f, 0.040f * thick }, { 1.28f, 0.046f * thick }, { 1.38f, 0.051f * thick }, { 1.45f, 0.056f * (0.35f + 0.65f * thick) } };
    m_armZ = TfCurve{ { 0.92f, 0.031f * (0.4f + 0.6f * thick) }, { 1.02f, 0.038f * thick }, { 1.11f, 0.044f * thick }, { 1.17f, 0.043f * thick }, { 1.28f, 0.050f * thick }, { 1.38f, 0.057f * thick }, { 1.45f, 0.060f * (0.35f + 0.65f * thick) } };
    const float leg = 1.0f + 0.12f * g + 0.05f * m - 0.02f * w - 0.09f * kid;
    m_legX = TfCurve{ { 0.09f, 0.036f }, { 0.18f, 0.038f * leg }, { 0.33f, 0.054f * leg }, { 0.46f, 0.052f * leg }, { 0.52f, 0.056f * leg }, { 0.68f, 0.069f * leg }, { 0.84f, 0.080f * leg }, { 0.93f, 0.077f * leg } };
    m_legZ = TfCurve{ { 0.09f, 0.041f }, { 0.18f, 0.042f * leg }, { 0.33f, 0.057f * leg }, { 0.46f, 0.055f * leg }, { 0.52f, 0.060f * leg }, { 0.68f, 0.074f * leg }, { 0.84f, 0.090f * leg }, { 0.93f, 0.096f * leg } };
    m_calf = TfCurve{ { 0.09f, 0.0f }, { 0.20f, -0.006f }, { 0.34f, -0.016f }, { 0.50f, 0.002f }, { 0.70f, 0.006f }, { 0.90f, 0.0f } };      // the shin is ahead of its flesh
    m_bust = f.child ? 0.0f : w * (0.036f + 0.018f * up + 0.008f * std::min(g, 0.0f));
    m_belly = up * (0.075f - 0.030f * w) + (f.age > 45.0f ? 0.018f * (1.0f - w) : 0.0f) + (f.child ? 0.010f : 0.0f);
    m_seat = 0.012f + 0.016f * w + 0.014f * up;
    m_neckR = 0.053f + 0.008f * up + 0.007f * m - 0.010f * w - 0.012f * kid;
    m_splay = 0.022f * up + 0.006f * m;                          // arms hang outside whatever there is
    m_apart = 0.008f * up;
    m_stoop = saturate((f.age - 62.0f) / 20.0f);
    // A child's head is nearly a grown one's, on a body that is not.
    m_headSize = f.child ? clampf(0.95f / std::max(f.height, 0.5f), 1.0f, 1.42f) : 1.0f - 0.025f * w;
    m_skin = TfPaint(who.skin, TfStuff::Skin);
    m_hair = TfPaint(who.hairCol, TfStuff::Hair);
}

TfPaint TfTailor::dyed(const Vec3&, TfStuff s) const { return TfPaint(Vec3(1, 1, 1), s, true); }

// ---- who holds what ----------------------------------------------------------------------
TfHold TfTailor::trunkHold(float x, float y) const {
    const HumanRig& r = m_rig;
    TfHold h;
    const float a = past(y, 1.10f, 0.055f), b = past(y, 1.24f, 0.055f), c = past(y, 1.38f, 0.055f), d = past(y, 1.535f, 0.028f), e = past(y, 1.62f, 0.03f);
    h.add(r.pelvis, 1.0f - a).add(r.spine1, a * (1.0f - b)).add(r.spine2, a * b * (1.0f - c));
    // The top of the shoulder goes with the collar bone, and its end a little with the arm.
    const float out = smoothstep01((std::fabs(x) - 0.055f) / 0.10f) * past(y, 1.435f, 0.055f);
    const int side = x > 0.0f ? 1 : 0;
    h.add(r.chest, a * b * c * (1.0f - d) * (1.0f - 0.55f * out)).add(r.clav[side], a * b * c * (1.0f - d) * 0.55f * out);
    return h.add(r.neck, d * (1.0f - e)).add(r.head, d * e).even();
}

TfHold TfTailor::skirtHold(float x, float y) const {
    if (y >= 1.0f) return trunkHold(x, y);
    // From the hips down cloth goes with the legs: each side with its own, the middle with both.
    const HumanRig& r = m_rig;
    const float with = smoothstep01((1.0f - y) / 0.15f), right = smoothstep01((x + 0.10f) / 0.20f), shin = past(0.50f - y, 0.0f, 0.07f);
    TfHold h = trunkHold(x, y);
    for (float& w : h.w) w *= 1.0f - with;
    for (int i = 0; i < 2; ++i) {
        const float s = with * (i ? right : 1.0f - right);
        h.add(r.thigh[i], s * (1.0f - shin)).add(r.calf[i], s * shin);
    }
    return h.even();
}

TfHold TfTailor::armHold(int side, float y) const {
    const HumanRig& r = m_rig;
    const float hand_ = past(0.92f - y, 0.0f, 0.022f), fore = past(1.17f - y, 0.0f, 0.045f);
    return TfHold().add(r.upperarm[side], 1.0f - fore).add(r.lowerarm[side], fore * (1.0f - hand_)).add(r.hand[side], fore * hand_).even();
}

TfHold TfTailor::legHold(int side, float y) const {
    const HumanRig& r = m_rig;
    const float foot = past(0.09f - y, 0.0f, 0.03f), shin = past(0.50f - y, 0.0f, 0.055f), hip = 1.0f - smoothstep01((1.0f - y) / 0.15f);      // as a skirt or a shirt's hem, or it would come through them
    return TfHold().add(r.pelvis, hip).add(r.thigh[side], (1.0f - shin) * (1.0f - hip)).add(r.calf[side], shin * (1.0f - foot)).add(r.foot[side], shin * foot).even();
}

// ---- where the body is ---------------------------------------------------------------------
float TfTailor::trunkHalf(float y) const { return m_w(y); }

float TfTailor::angleAt(float x, float y, float ease) const {
    return std::asin(clampf(std::pow(clampf(std::fabs(x) / (m_w(y) + ease), 0.0f, 0.97f), 1.0f / kTrunkBox), 0.0f, 0.97f)) * signf(x);
}

TfShape TfTailor::trunk(const TfCut& cut) const {
    TfShape s;
    const float chestW = m_w(1.34f), chestF = m_f(1.33f) + 0.55f * m_bust, chestB = m_b(1.34f), hipW = m_w(0.94f), hipF = m_f(1.0f), hipB = m_b(0.92f) + m_seat;
    s.pos = [=, this_ = this](float a, float y) {
        const float e = cut.ease(y), sn = std::sin(a), cs = std::cos(a);
        float w = this_->m_w(y), f = this_->m_f(y), b = this_->m_b(y);
        // A straight cut goes from the chest to the hips and does not know about the waist.
        if (cut.straight > 0.0f && y < 1.34f) {
            const float t = saturate((1.34f - y) / 0.40f);
            w = lerpf(w, std::max(w, lerpf(chestW, hipW, t)), cut.straight);
            f = lerpf(f, std::max(f, lerpf(chestF, hipF, t)), cut.straight);
            b = lerpf(b, std::max(b, lerpf(chestB, hipB, t)), cut.straight);
        }
        const float x = (w + e) * boxed(sn, kTrunkBox), c = boxed(cs, kTrunkBox);
        float z = (c > 0.0f ? f : b) * c + e * c;
        const float ax = std::fabs(x);
        if (c > 0.0f) {
            // Cloth goes from one breast to the other and does not dip between them.
            const float two = hump(ax - 0.070f, 0.048f), between = ax < 0.070f ? lerpf(two, 1.0f, saturate(0.45f + 25.0f * e)) : two;
            const float under = y < 1.325f ? lerpf(hump(y - 1.325f, 0.055f), hump(y - 1.325f, 0.16f), saturate(cut.straight + 8.0f * e)) : hump(y - 1.325f, 0.062f);
            z += this_->m_bust * between * under * c;
            z += this_->m_belly * hump(y - 1.09f, y < 1.09f ? 0.11f : 0.15f) * hump(x, 0.15f) * c;
        } else {
            z -= this_->m_seat * hump(ax - 0.075f, 0.075f) * hump(y - 0.915f, 0.075f) * -c;
            z += 0.006f * hump(x, 0.022f) * hump(y - 1.20f, 0.16f) * saturate(1.0f - 30.0f * e);      // the spine's hollow
        }
        float r = 0.0f;
        if (cut.fold > 0.0f && y < cut.foldFrom) {
            const float t = saturate((cut.foldFrom - y) / 0.45f);
            r += cut.fold * t * std::cos(a * (float)cut.folds + 0.8f * std::sin(a * 2.0f + 1.0f));
        }
        if (cut.puff > 0.0f) r += cut.puff * (std::pow(std::fabs(std::sin(PI * y * cut.tubes)), 0.45f) - 0.75f);
        // At the collar it is the neck it goes round, and no longer the shoulders.
        const float up = smoothstep01((y - 1.478f) / 0.034f), nr = (this_->m_neckR + 0.0045f + e) * 1.12f;
        return Vec3(lerpf(x + r * sn, nr * sn, up), y + rise(cs) * smoothstep01((y - 1.42f) / 0.085f), lerpf(z + r * cs, nr * 1.02f * cs - 0.007f, up));
    };
    s.hold = [this_ = this](float a, float y) { return this_->skirtHold((this_->m_w(y)) * boxed(std::sin(a), kTrunkBox), y); };
    return s;
}

TfShape TfTailor::neck(float ease) const {
    TfShape s;
    const float r = m_neckR + ease;
    s.pos = [r](float a, float y) {
        // It leans forward, as necks do, and is widest where it comes out of the shoulders.
        const float t = saturate((y - 1.46f) / 0.16f), k = 1.0f + 0.20f * sq(1.0f - t);
        return Vec3(r * k * std::sin(a), y + rise(std::cos(a)) * saturate((1.61f - y) / 0.07f), r * k * 1.02f * std::cos(a) - 0.012f + 0.014f * t);
    };
    s.hold = [this_ = this](float, float y) { return this_->trunkHold(0.0f, y); };
    return s;
}

// How far a sleeve's head stands over the joint: less than it is wide.
float TfTailor::shoulderRise(const TfCurve& ease) const { return 0.63f * m_armX(kShoulderY) + 0.65f * ease(kShoulderY); }

TfShape TfTailor::arm(int side, const TfCurve& ease) const {
    TfShape s;
    const float sg = sign(side);
    s.pos = [=, this_ = this](float a, float y) {
        const float e = ease(y), top = shoulderRise(ease), dome_ = y > kShoulderY ? std::sqrt(std::max(0.0f, 1.0f - sq((y - kShoulderY) / top))) : 1.0f;
        const float x = (this_->m_armX(y) + e) * dome_, z = (this_->m_armZ(y) + e) * dome_;
        const float out = this_->m_splay * smoothstep01((y - 0.95f) / 0.2f) - 0.007f * smoothstep01((y - 1.38f) / 0.07f) - 0.022f * (1.0f - dome_);          // and its top leans to the neck
        return Vec3(sg * (0.175f + out) + x * std::sin(a), y, z * std::cos(a) + 0.003f);
    };
    s.hold = [=, this_ = this](float, float y) { return this_->armHold(side, y); };
    return s;
}

TfShape TfTailor::leg(int side, const TfCurve& ease) const {
    TfShape s;
    const float sg = sign(side);
    s.pos = [=, this_ = this](float a, float y) {
        const float e = ease(y), top = m_legX(kHipY) + ease(kHipY), dome_ = y > kHipY ? std::sqrt(std::max(0.0f, 1.0f - sq((y - kHipY) / top))) : 1.0f;
        const float x = (this_->m_legX(y) + e) * dome_, z = (this_->m_legZ(y) + e) * dome_;
        return Vec3(sg * (0.095f + this_->m_apart * smoothstep01((y - 0.3f) / 0.5f)) + x * std::sin(a), y, z * std::cos(a) + this_->m_calf(y));
    };
    s.hold = [=, this_ = this](float, float y) { return this_->legHold(side, y); };
    return s;
}

// ---- what is bare --------------------------------------------------------------------------
void TfTailor::bareNeck() {
    const TfShape s = neck(0.0f);
    TfSheet n = loft(s, onceRound(m_sew.n(12, 8, 5)), m_d == 0 ? std::vector<float>{ 1.465f, 1.505f, 1.55f, 1.595f, 1.64f } : m_d == 1 ? std::vector<float>{ 1.47f, 1.54f, 1.63f } : std::vector<float>{ 1.48f, 1.63f }, true);
    n.low = n.high = true;
    // The head's shadow, and the two cords that make a neck out of a pipe.
    for (int r = 0; r < n.rows; ++r)
        for (int c = 0; c < n.cols; ++c) {
            const size_t i = (size_t)n.id(r, c);
            const float up = saturate((n.p[i].y - 1.50f) / 0.09f);
            n.ao[i] = 1.0f - 0.42f * up;
            n.tone[i] = Vec3(1, 1, 1) * (1.0f - 0.10f * up);
        }
    m_sew.sew("neck", 0, n, m_skin);
}

void TfTailor::bareArm(int side, float from) {
    const TfShape s = arm(side, TfCurve{ { 0.0f, 0.0f } });
    const bool whole_ = from > 1.40f;
    TfSheet a = loft(s, onceRound(m_sew.n(10, 7, 4)), whole_ ? spread(0.905f, kShoulderY + shoulderRise(TfCurve{ { 0.0f, 0.0f } }) - 0.0005f, m_sew.n(11, 7, 4), { 1.17f, 1.45f }) : spread(0.905f, from, m_sew.n(from > 1.15f ? 8 : 4, from > 1.15f ? 5 : 3, 2)), true);
    a.low = a.high = true;
    for (size_t i = 0; i < a.p.size(); ++i) if (std::fabs(a.p[i].y - 1.165f) < 0.03f && a.p[i].z < 0.0f) a.tone[i] = Vec3(0.93f, 0.86f, 0.84f);     // an elbow
    m_sew.sew(side ? "arm r" : "arm l", 0, a, m_skin);
}

void TfTailor::bareLeg(int side, float from, float to, const TfPaint& paint) {
    const TfShape s = leg(side, TfCurve{ { 0.0f, paint.stuff == TfStuff::Skin ? 0.0f : 0.003f } });
    TfSheet l = loft(s, onceRound(m_sew.n(12, 8, 5)), spread(from, to, m_sew.n(std::max(4, (int)((to - from) * 14.0f)), to - from > 0.5f ? 5 : 3, 2), { 0.50f }), true);
    l.low = l.high = true;
    for (size_t i = 0; i < l.p.size(); ++i) {
        const float in = sign(side) * l.p[i].x < 0.095f ? 0.72f : 1.0f;
        l.ao[i] = lerpf(in, 1.0f, saturate(1.0f - l.p[i].y));
        if (paint.stuff == TfStuff::Skin && std::fabs(l.p[i].y - 0.50f) < 0.05f && l.p[i].z > 0.03f) l.tone[i] = Vec3(1.02f, 0.92f, 0.90f);
    }
    m_sew.sew(side ? "leg r" : "leg l", paint.stuff == TfStuff::Skin ? 0 : 1, l, paint);
}

// ---- hands ---------------------------------------------------------------------------------
// The palm looks inwards and the thumb ahead. The fingers are half closed: round a cup,
// a strap or a phone they are right, and hanging down they are what hands do.
void TfTailor::hand(int side) {
    const float sg = sign(side), k = (1.0f - 0.10f * m_who.fig.female) * (m_wear.gloves ? 1.14f : 1.0f);
    const TfPaint p = m_wear.gloves ? TfPaint(m_wear.cTrim, TfStuff::Leather) : m_skin;
    const TfHold h = TfHold::on(m_rig.hand[side]);
    const TfHold wrist = armHold(side, 0.92f);
    if (m_d == 2) {
        const Vec3 at(sg * 0.175f, 0, 0);
        TfSheet s = tube({ { at + Vec3(-sg * 0.030f, 0.775f, 0), 0.014f, 0.028f, h }, { at + Vec3(0, 0.925f, 0), 0.022f, 0.028f, wrist } }, 4, Vec3(1, 0, 0));
        m_sew.sew("hand", 0, s, p);
        return;
    }
    const Vec3 at(sg * 0.175f, 0, 0.002f);
    std::vector<TfBead> palm_ = { { at + Vec3(-sg * 0.002f, 0.829f, 0), 0.0105f * k, 0.037f * k, h }, { at + Vec3(0, 0.850f, 0), 0.0140f * k, 0.040f * k, h }, { at + Vec3(0, 0.880f, 0.001f), 0.0165f * k, 0.037f * k, h },
                                  { at + Vec3(0, 0.908f, 0), 0.0180f * k, 0.029f * k, wrist }, { at + Vec3(0, 0.932f, 0), 0.0215f * k, 0.0265f * k, armHold(side, 0.94f) } };
    if (m_d == 1) {
        // Palm and fingers in one, as in a mitten.
        const std::vector<TfBead> mitt{ { at + Vec3(-sg * 0.042f, 0.770f, 0), 0.007f * k, 0.026f * k, h }, { at + Vec3(-sg * 0.014f, 0.800f, 0), 0.011f * k, 0.036f * k, h }, palm_[2], palm_[4] };
        m_sew.sew("palm", 0, tube(mitt, 6, Vec3(1, 0, 0)), p);
    } else m_sew.sew("palm", 0, tube(palm_, 7, Vec3(1, 0, 0)), p);
    auto finger = [&](const Vec3& root, float len, float r, float a0, float a1, float lean) {
        const Vec3 d0(-sg * std::sin(a0), -std::cos(a0), lean), d1(-sg * std::sin(a1), -std::cos(a1), lean * 0.4f);
        const Vec3 mid = root + d0 * (len * 0.52f), tip = mid + d1 * (len * 0.48f);
        return tube({ { root - d0 * 0.012f, r * 1.05f, r * 1.05f, h }, { mid, r, r, h }, { tip, r * 0.72f, r * 0.72f, h } }, 4, Vec3(0, 0, 1));
    };
    if (m_d == 0) {
        static const float z[4] = { 0.0285f, 0.0098f, -0.0092f, -0.0275f }, l[4] = { 0.074f, 0.083f, 0.077f, 0.060f }, r[4] = { 0.0090f, 0.0092f, 0.0088f, 0.0078f };
        for (int i = 0; i < 4; ++i)
            m_sew.sew("finger", 0, finger(at + Vec3(-sg * 0.001f, 0.834f, z[i] * k), l[i] * k, r[i] * k, 0.26f + 0.07f * (float)i, 0.80f + 0.10f * (float)i, z[i] * 0.8f), p);
    }
    const Vec3 t0 = at + Vec3(-sg * 0.004f, 0.888f, 0.026f * k), t1 = t0 + Vec3(-sg * 0.012f, -0.030f, 0.022f) * k, t2 = t1 + Vec3(-sg * 0.012f, -0.030f, 0.004f) * k;
    m_sew.sew("thumb", 0, tube({ { t0, 0.0125f * k, 0.0125f * k, h }, { t1, 0.0108f * k, 0.0108f * k, h }, { t2, 0.0078f * k, 0.0078f * k, h } }, m_sew.n(5, 3, 3), Vec3(1, 0, 0)), p);
}

// ---- feet ------------------------------------------------------------------------------------
// (angle, 0..1): from the outline on the ground up over the instep to the ankle.
TfShape TfTailor::footShape(int side, float grow, float topY) const {
    TfShape s;
    const float sg = sign(side), k = 1.0f - 0.07f * m_who.fig.female;
    s.pos = [=](float a, float t) {
        const float sn = std::sin(a), cs = std::cos(a);
        // Plan: broad at the ball, narrow at the heel, and turned in towards the big toe.
        const float z = 0.058f + (cs > 0.0f ? 0.128f : 0.122f) * k * boxed(cs, 0.86f), along = saturate((z + 0.065f) / 0.25f);
        const float wide = (0.031f + 0.016f * smoothstep01(along / 0.65f)) * k, in = -sg * 0.007f * smoothstep01((along - 0.45f) / 0.5f);
        const Vec3 sole(wide * boxed(sn, 0.80f) + in + grow * sn, 0.0f, z + grow * cs);
        const Vec3 ankle((0.036f * k + grow) * sn, 0.0f, (0.042f * k + grow) * cs - 0.004f);
        const float go = cs > 0.0f ? smoothstep01((t - 0.22f) / 0.78f) : smoothstep01(t);
        const Vec3 p = lerp(sole, ankle, go);
        return Vec3(sg * 0.095f + p.x * (1.0f + 0.05f * std::sin(PI * saturate(t * 2.0f))), 0.014f + (topY - 0.014f) * (cs > 0.0f ? lerpf(t, std::sqrt(t), 0.30f) : t), p.z);
    };
    const HumanRig* r = &m_rig;
    s.hold = [=](float a, float t) {
        const float z = 0.058f + 0.125f * std::cos(a), toe = smoothstep01((z - 0.10f) / 0.055f) * smoothstep01((0.72f - t) / 0.3f), shin = 0.75f * smoothstep01((t - 0.62f) / 0.38f);
        return TfHold().add(r->foot[side], (1.0f - toe) * (1.0f - shin)).add(r->toe[side], toe).add(r->calf[side], shin * (1.0f - toe)).even();
    };
    return s;
}

void TfTailor::feet() { for (int i = 0; i < 2; ++i) shoe(i); }

void TfTailor::shoe(int side) {
    const TfShoe kind = m_wear.shoe;
    const bool bare = kind == TfShoe::Sandals, low = kind == TfShoe::Flats || kind == TfShoe::Pumps;
    const bool boot = kind == TfShoe::Boots || kind == TfShoe::WorkBoots || kind == TfShoe::HighTops, tall = kind == TfShoe::TallBoots || kind == TfShoe::RainBoots;
    const bool sporty = kind == TfShoe::Sneakers || kind == TfShoe::HighTops;
    const float grow = bare ? 0.0f : low ? 0.003f : sporty || boot || tall ? 0.009f : 0.005f, top_ = low ? 0.100f : 0.112f;
    const TfShape s = footShape(side, grow, top_);
    const TfStuff st = sporty ? TfStuff::Cloth : kind == TfShoe::RainBoots ? TfStuff::Plastic : TfStuff::Leather;
    const TfPaint upper(m_wear.cShoe, st), dark(m_wear.cShoe * 0.35f + Vec3(.004f, .004f, .004f), st), trim(m_wear.cTrim, st);
    const TfPaint sole(sporty ? Vec3(.62f, .61f, .57f) : kind == TfShoe::WorkBoots ? Vec3(.20f, .12f, .06f) : Vec3(.022f, .018f, .016f), TfStuff::Plastic);
    const TfPaint sock(m_wear.socks ? Vec3(.55f, .55f, .52f) : m_skin.col, m_wear.socks ? TfStuff::Wool : TfStuff::Skin);
    const int n = m_sew.n(12, 8, 4);
    const std::vector<float> us = onceRound(n, PI / (float)n), ts = m_d == 0 ? std::vector<float>{ 0.0f, 0.18f, 0.42f, 0.70f, 1.0f } : m_d == 1 ? std::vector<float>{ 0.0f, 0.45f, 1.0f } : std::vector<float>{ 0.0f, 1.0f };
    TfSheet u = loft(s, us, ts, true);
    u.low = u.high = true;
    u.shade(0, 0.55f);
    m_sew.sew("shoe", 1, u, [&](int r, int c) -> const TfPaint* {
        const float cs = std::cos(us[(size_t)c] + PI / (float)n);
        if (bare) return m_d == 2 && r <= 0 ? &upper : &m_skin;
        if (m_d == 1 && r < 0) return &sole;
        if (m_d == 2 && low) return r >= 0 && cs < 0.6f ? &sock : &upper;
        if (low) return r >= u.rows - 2 || (m_d == 0 && r >= u.rows - 3 && cs > -0.2f && cs < 0.72f) ? &sock : &upper;        // cut low over the instep
        if (sporty && m_d == 0) return r <= 0 && cs > 0.55f ? &trim : r >= 2 && r < u.rows - 1 && cs > 0.75f ? &trim : &upper;
        return r >= u.rows - 1 && m_d < 2 ? &dark : &upper;
    });
    // The sole stands out a little all round.
    if (m_d == 0) {
        const float edge = sporty ? 0.004f : 0.003f, high = sporty ? 0.024f : kind == TfShoe::WorkBoots ? 0.028f : 0.017f;
        TfSheet b(3, n, true);
        for (int r = 0; r < 3; ++r) for (int c = 0; c < n; ++c) {
            const float a = us[(size_t)c];
            const Vec3 p = s.pos(a, 0.0f), o(std::sin(a), 0, std::cos(a));
            b.at(r, c) = Vec3(p.x, 0, p.z) + o * (r == 2 ? -0.004f : edge) + Vec3(0, r == 0 ? 0.0f : high - (r == 2 ? 0.0f : 0.002f), 0);
            b.h[(size_t)b.id(r, c)] = s.hold(a, 0.0f);
        }
        b.low = b.high = true; b.crease[0] = b.crease[1] = 1;
        m_sew.sew("sole", 1, b, sole);
    }
    if (bare && m_d < 2)
        for (float a0 : { 0.36f, -0.05f }) {
            // Two straps over the foot, one behind the toes and one at the ankle.
            const bool front = a0 > 0.0f;
            const TfPaint strap(m_wear.cShoe, TfStuff::Leather);
            m_sew.sew("strap", 2, patch(s, 7, 2, [=](float p, float q) { const float a = lerpf(-1.0f, 1.0f, p) * (front ? 0.95f : 1.7f); return TfUV{ a, (front ? 0.16f : 0.60f) + 0.11f * q + (front ? 0.22f : 0.12f) * std::cos(a) }; }, 0.004f), strap);
        }
    if ((kind == TfShoe::Oxfords || boot || sporty) && m_d == 0) {
        const TfPaint lace(sporty ? Vec3(.70f, .70f, .68f) : dark.col, TfStuff::Cloth);
        for (int i = 0; i < 3; ++i) m_sew.sew("lace", 2, patch(s, 3, 2, [=](float p, float q) { return TfUV{ (p - 0.5f) * (0.42f + 0.10f * (float)i), 0.44f + 0.13f * (float)i + 0.035f * q }; }, 0.003f), lace);
    }
    if (kind == TfShoe::Pumps && m_d == 0)
        m_sew.sew("heel", 1, tube({ { Vec3(sign(side) * 0.095f, 0.0f, -0.048f), 0.010f, 0.010f, TfHold::on(m_rig.foot[side]) }, { Vec3(sign(side) * 0.095f, 0.030f, -0.044f), 0.019f, 0.019f, TfHold::on(m_rig.foot[side]) } }, 6, Vec3(1, 0, 0)), upper);
    if (boot || tall) {
        const float h = tall ? 0.385f : kind == TfShoe::HighTops ? 0.150f : 0.205f;
        const float e = tall ? 0.024f : 0.009f;
        const TfShape l = leg(side, TfCurve{ { 0.09f, 0.010f }, { h, e } });
        TfSheet shaft = loft(l, onceRound(m_sew.n(12, 8, 5)), spread(0.080f, h, m_sew.n(tall ? 6 : 4, 3, 2)), true);
        shaft.low = shaft.high = true;
        m_sew.sew("shaft", 2, shaft, [&](int r, int) { return r >= shaft.rows - 1 ? &dark : &upper; });
    } else if (m_wear.socks && !low && !bare) {
        TfSheet so = loft(leg(side, TfCurve{ { 0.0f, 0.004f } }), onceRound(m_sew.n(10, 7, 5)), spread(0.085f, 0.200f, m_sew.n(3, 2, 2)), true);
        so.low = so.high = true;
        m_sew.sew("sock", 1, so, sock);
    }
}

// ---- all of it, in the order the layers need -----------------------------------------------------
void TfTailor::dress() {
    bareNeck();
    head();
    if (m_wear.whole != TfWhole::None) whole();
    else {
        if (m_wear.over != TfOver::None) {
            over();
            if (m_wear.top == TfTop::Hoodie && m_wear.over != TfOver::Suit) hood(false, TfPaint(m_wear.cTop, TfStuff::Wool));
        } else top();
        legs();
    }
    if (m_wear.apron) apron();
    feet();
    for (int i = 0; i < 2; ++i) hand(i);
    neckwear();
    hair();
    beard();
    hat();
    specs();
    if (m_wear.phones) headphones();
    bag();
    // What grows and what bends: the head round its joint, an old back forward from the ribs up.
    const float size = m_headSize, stoop = m_stoop;
    const int head_ = m_rig.head, headEnd = m_rig.headEnd;
    int arms[8], n = 0;
    for (int i = 0; i < 2; ++i) for (int b : { m_rig.upperarm[i], m_rig.lowerarm[i], m_rig.hand[i], m_rig.handEnd[i] }) arms[n++] = b;
    m_sew.finish([&](Vec3& p, const TfHold& h) {
        const float hw = h.of(head_) + h.of(headEnd);
        if (hw > 0.0f) {
            const Vec3 joint(0, 1.612f, 0);
            p = lerp(p, joint + (p - joint) * size, hw);
        }
        if (stoop <= 0.0f) return;
        float arm_ = 0.0f;
        for (int b : arms) arm_ += h.of(b);
        const float y = lerpf(p.y, kShoulderY, saturate(arm_)), t = saturate((y - 1.18f) / 0.42f);
        p.z += stoop * (0.050f * t * t - 0.012f * hump(y - 1.36f, 0.08f));
        p.y -= stoop * 0.022f * t * t;
    });
}

void townBuild(const HumanRig& rig, const TfPersona& who, const TfOutfit& wears, int detail, TfMesh& out) {
    out = TfMesh();
    TfTailor(rig, who, wears, detail, out).dress();
}

Vec3 townDyeOf(const TfOutfit& w) { return w.whole != TfWhole::None ? w.cTop : w.over != TfOver::None ? w.cOver : w.cTop; }

} // namespace tfolk
} // namespace pm
