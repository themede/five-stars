// The head: one skull with a profile, and what is laid on it. It has to be read at
// three metres, so what counts is where the shadows are - under the brow, the nose
// and the lip - and that the eyes are light with something dark in them.
#include "TownsfolkBody.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace tfolk {

namespace {
constexpr float kSkullBox = 2.0f / 2.2f;
constexpr float kChin = 1.588f, kCrown = 1.8035f;
float boxed(float s, float e) { return s < 0.0f ? -std::pow(-s, e) : std::pow(s, e); }
float hump(float x, float wide) { return std::exp(-sq(x / wide)); }
float unitOf(uint32_t a, uint32_t b) {
    uint32_t h = a * 2654435761u ^ (b + 0x9E3779B9u) * 2246822519u;
    h ^= h >> 15; h *= 3266489917u; h ^= h >> 13;
    return (float)(h >> 8) / 16777216.0f;
}
} // namespace

// Chin to crown. Grown by `grow` it is a scalp for hair or a lining for a hat, and
// from there on it has no nose.
TfShape TfTailor::skull(float grow) const {
    const TfFace f = m_who.face;
    const float w = m_who.fig.female, kid = m_who.fig.child ? 1.0f : 0.0f, old = saturate((m_who.fig.age - 55.0f) / 25.0f), fat = std::max(m_fat, 0.0f);
    const float jaw = 1.0f + 0.10f * f.jaw - 0.09f * w - 0.05f * kid + 0.13f * fat, cheek = 1.0f + 0.045f * f.cheeks + 0.07f * fat + 0.05f * kid, chin = 0.004f * f.chin + 0.002f * (1.0f - w) - 0.004f * kid;
    const TfCurve side{ { 1.586f, 0.026f * jaw }, { 1.597f, 0.041f * jaw }, { 1.615f, 0.0545f * jaw }, { 1.636f, 0.0625f * (0.5f * jaw + 0.5f * cheek) }, { 1.660f, 0.0690f * cheek }, { 1.690f, 0.0735f }, { 1.725f, 0.0765f }, { 1.750f, 0.0750f },
                       { 1.772f, 0.0655f }, { 1.790f, 0.0455f }, { 1.800f, 0.0240f }, { 1.804f, 0.006f } };
    const TfCurve front{ { 1.586f, 0.066f + chin }, { 1.594f, 0.080f + chin }, { 1.606f, 0.0890f + chin }, { 1.614f, 0.0890f + chin }, { 1.622f, 0.0850f + 0.5f * chin }, { 1.629f, 0.0890f }, { 1.6355f, 0.0880f }, { 1.642f, 0.0905f },
                        { 1.651f, 0.0870f }, { 1.670f, 0.0850f }, { 1.697f, 0.0850f }, { 1.714f, 0.0920f + 0.002f * f.brow - 0.003f * w - 0.003f * kid }, { 1.735f, 0.0920f + 0.002f * w + 0.004f * kid }, { 1.757f, 0.0840f + 0.003f * kid },
                        { 1.778f, 0.0640f }, { 1.792f, 0.0400f }, { 1.800f, 0.0210f }, { 1.804f, 0.006f } };
    const TfCurve back{ { 1.586f, 0.010f }, { 1.605f, 0.030f }, { 1.625f, 0.050f }, { 1.650f, 0.072f }, { 1.680f, 0.090f }, { 1.712f, 0.099f }, { 1.742f, 0.098f }, { 1.768f, 0.082f }, { 1.788f, 0.056f }, { 1.800f, 0.027f }, { 1.804f, 0.006f } };
    const float bare = saturate(1.0f - grow * 400.0f), len = 0.0215f + 0.005f * f.nose - 0.003f * w - 0.009f * kid + 0.002f * old, wide = 0.0135f + 0.0025f * f.noseWide - 0.001f * w;
    const float lips = 0.0030f + 0.0018f * f.lips + 0.0006f * w, deep = 0.0085f + 0.0015f * f.eyes - 0.002f * w - 0.003f * kid, bone = 0.0030f + 0.0015f * f.cheeks;
    TfShape s;
    s.pos = [=](float a, float y) {
        const float sn = std::sin(a), cs = std::cos(a), c = boxed(cs, kSkullBox);
        const float x = (side(y) + grow) * boxed(sn, kSkullBox), ax = std::fabs(x);
        float z = ((cs > 0.0f ? front(y) : back(y)) + grow) * c;
        if (cs > 0.0f && bare > 0.0f) {
            // The nose: a ridge that grows downwards, wings at its end, and straight back under it.
            const float down = saturate((1.706f - y) / 0.044f), tip = y > 1.6585f ? down * (0.30f + 0.70f * down) : saturate((y - 1.6485f) / 0.010f);
            const float ridge = hump(x, lerpf(0.0075f, wide, down * down));
            float d = len * tip * ridge;
            d += 0.0045f * hump(ax - wide, 0.0055f) * hump(y - 1.6585f, 0.0070f);
            d -= deep * hump(ax - 0.0305f, 0.0165f) * hump(y - 1.698f, 0.0105f);                  // the sockets
            d += bone * hump(ax - 0.043f, 0.020f) * hump(y - 1.672f, 0.014f);
            d += lips * hump(x, 0.022f) * (hump(y - 1.6415f, 0.0048f) + 1.15f * hump(y - 1.6285f, 0.0052f));
            d -= 0.0022f * hump(x, 0.026f) * hump(y - 1.6352f, 0.0028f);
            d -= old * 0.0045f * hump(ax - 0.044f, 0.016f) * hump(y - 1.648f, 0.016f);            // cheeks that have gone in
            d -= 0.0018f * hump(ax - 0.026f - 0.5f * saturate(1.655f - y), 0.0050f) * hump(y - 1.648f, 0.014f) * (0.4f + old);
            z += d * bare;
        }
        return Vec3(x, y + 0.004f * f.longFace * (y < 1.69f ? (y - 1.69f) / 0.10f : 0.0f), z);
    };
    const TfHold h = TfHold::on(m_rig.head);
    s.hold = [h](float, float) { return h; };
    return s;
}

namespace {
// Which way the front of the skull is x from the middle: two steps from a circle are plenty.
float faceAngle(const TfShape& s, float x, float y) {
    float a = std::asin(clampf(x / 0.078f, -0.95f, 0.95f));
    for (int k = 0; k < 5; ++k) {
        const float e = 0.01f, d = (s.pos(a + e, y).x - s.pos(a - e, y).x) / (2.0f * e);
        a += clampf((x - s.pos(a, y).x) / std::max(d, 0.02f), -0.3f, 0.3f);
    }
    return a;
}
} // namespace

void TfTailor::head() {
    const TfShape s = skull(0.0f);
    std::vector<float> us;
    const std::vector<float> half = m_d == 0 ? std::vector<float>{ 0.10f, 0.20f, 0.33f, 0.48f, 0.66f, 0.88f, 1.20f, 1.65f, 2.30f } : m_d == 1 ? std::vector<float>{ 0.24f, 0.70f, 1.35f, 2.20f } : std::vector<float>{ 0.65f, 1.70f };
    us.push_back(0.0f);
    for (float a : half) us.push_back(a);
    us.push_back(PI);
    for (size_t i = half.size(); i-- > 0;) us.push_back(TWO_PI - half[i]);
    const std::vector<float> vs = m_d == 0 ? std::vector<float>{ kChin, 1.597f, 1.608f, 1.619f, 1.6285f, 1.6352f, 1.6415f, 1.6490f, 1.6580f, 1.6680f, 1.6810f, 1.6970f, 1.7130f, 1.7300f, 1.7500f, 1.7720f, 1.7910f, kCrown }
                                : m_d == 1 ? std::vector<float>{ kChin, 1.610f, 1.635f, 1.648f, 1.660f, 1.697f, 1.714f, 1.755f, 1.790f } : std::vector<float>{ kChin, 1.630f, 1.725f, 1.788f };
    TfSheet h = loft(s, us, vs, true);
    h.low = h.high = true;
    wrinkles(h, us, vs);
    const bool covered = m_who.hair != TfHairdo::Bald && m_who.hair != TfHairdo::Fringe;
    // Nobody looks under the hair.
    m_sew.sew("head", 0, h, [&](int r, int c) -> const TfPaint* {
        if (!covered || r < 0) return &m_skin;
        const float y = vs[(size_t)std::min(r, (int)vs.size() - 1)], a = us[(size_t)c], b = std::min(a, TWO_PI - a);
        return m_d < 2 && (y > 1.771f || (b > 2.0f && y > 1.67f)) ? nullptr : &m_skin;
    });
    ears();
    if (m_d < 2) features();
    else m_sew.sew("eyes", 6, patch(s, 3, 2, [](float a, float b) { return TfUV{ (a - 0.5f) * 1.05f, lerpf(1.690f, 1.708f, b) }; }, 0.009f), TfPaint(m_who.skin * 0.42f, TfStuff::Skin));       // from afar two eyes are a shadow
    if (m_d < 2) brows();
}

// Blood, shade and years, point by point.
void TfTailor::wrinkles(TfSheet& s, const std::vector<float>&, const std::vector<float>&) const {
    const TfFigure& f = m_who.fig;
    const float man = 1.0f - f.female, old = saturate((f.age - 50.0f) / 30.0f), light = saturate(m_who.skin.x * 1.6f);
    const bool stubble = m_who.beard == TfBeard::Stubble;
    for (size_t i = 0; i < s.p.size(); ++i) {
        const Vec3 p = s.p[i];
        const float ax = std::fabs(p.x), front = saturate((p.z - 0.01f) / 0.05f);
        Vec3 t(1, 1, 1);
        const float blush = front * hump(ax - 0.040f, 0.020f) * hump(p.y - 1.665f, 0.017f) * (f.child ? 1.2f : m_who.makeup ? 1.3f : 0.7f);
        t = t * lerp(Vec3(1, 1, 1), Vec3(1.10f, 0.84f, 0.82f), saturate(blush) * (0.5f + 0.5f * light));
        t = t * lerp(Vec3(1, 1, 1), Vec3(1.06f, 0.86f, 0.82f), front * hump(p.x, 0.014f) * hump(p.y - 1.659f, 0.011f) * 0.8f);        // the tip of the nose
        const float socket = front * hump(ax - 0.031f, 0.017f) * hump(p.y - 1.698f, 0.013f);
        t = t * (1.0f - (0.20f + 0.10f * old) * socket);
        t = t * (1.0f - 0.30f * front * hump(p.x, 0.013f) * hump(p.y - 1.6485f, 0.0045f));                                          // under the nose
        t = t * (1.0f - 0.12f * front * hump(p.x, 0.018f) * hump(p.y - 1.621f, 0.0045f));                                           // under the lip
        // A man's chin is a shade bluer, shaved or not.
        const float shave = man * (f.child || f.age < 17.0f ? 0.0f : 1.0f) * saturate((1.655f - p.y) / 0.012f) * saturate((p.z + 0.02f) / 0.04f) * (hump(p.x, 0.018f) * hump(p.y - 1.635f, 0.006f) > 0.5f ? 0.2f : 1.0f);
        t = t * lerp(Vec3(1, 1, 1), stubble ? Vec3(0.55f, 0.56f, 0.60f) : Vec3(0.90f, 0.91f, 0.93f), shave);
        s.tone[i] = t;
        s.ao[i] = std::min(1.0f - 0.35f * saturate((1.603f - p.y) / 0.015f), 1.0f - 0.35f * socket);
    }
}

void TfTailor::ears() {
    if (m_d == 2) return;
    const bool under = m_wear.hat == TfHat::Hijab || m_wear.hat == TfHat::Muffs || m_wear.hat == TfHat::Flaps || m_wear.hat == TfHat::Hood;
    const bool hair = m_who.hair == TfHairdo::Long || m_who.hair == TfHairdo::Wavy || m_who.hair == TfHairdo::Bob || m_who.hair == TfHairdo::Afro || m_who.hair == TfHairdo::Locs;
    if (under || hair) return;
    const TfHold h = TfHold::on(m_rig.head);
    for (int i = 0; i < 2; ++i) {
        const float sg = sign(i);
        // A shell set at an angle: a rim, and a hollow a shade darker.
        const Vec3 mid(sg * 0.0795f, 1.690f, -0.006f);
        TfSheet e = ball(Vec3(), Vec3(0.0060f, 0.0290f, 0.0165f), h, m_sew.n(7, 4, 4), m_sew.n(4, 2, 2));
        for (size_t k = 0; k < e.p.size(); ++k) {
            const Vec3 q = e.p[k];
            const bool lobe = q.y < -0.010f;
            const Vec3 bent(q.x * sg * 1.0f, q.y, q.z * (lobe ? 0.72f : 1.0f));
            if (std::fabs(q.y) < 0.014f && q.x > 0.002f) { e.ao[k] = 0.55f; e.tone[k] = Vec3(0.82f, 0.68f, 0.66f); }
            e.p[k] = mid + rotate(Quat::rotY(sg * 0.42f) * Quat::rotX(-0.12f), Vec3(q.x, bent.y, bent.z));
        }
        m_sew.sew("ear", 0, e, m_skin);
        if (m_who.earrings && m_d == 0) m_sew.sew("earring", 6, ball(mid + Vec3(sg * 0.002f, -0.034f, 0.002f), Vec3(0.0042f, 0.0050f, 0.0042f), h, 5, 2), TfPaint(Vec3(.75f, .55f, .20f), TfStuff::Metal));
    }
}

// Eyes, lips and nostrils are cut out of the face they lie on.
void TfTailor::features() {
    const TfShape s = skull(0.0f);
    const TfFace& f = m_who.face;
    const float w = m_who.fig.female, kid = m_who.fig.child ? 1.0f : 0.0f, old = saturate((m_who.fig.age - 55.0f) / 25.0f);
    auto cut = [&](const char* name, int nu, int nv, float cx, float cy, float lift, const std::function<Vec3(float, float)>& xy, const TfPaint& p) {
        std::vector<TfUV> grid((size_t)(nu * nv));
        for (int r = 0; r < nv; ++r) for (int c = 0; c < nu; ++c) {
            const Vec3 q = xy((float)c / (float)(nu - 1), (float)r / (float)(nv - 1));
            grid[(size_t)(r * nu + c)] = { faceAngle(s, cx + q.x, cy + q.y), cy + q.y };
        }
        m_sew.sew(name, 6, patch(s, nu, nv, [&](float a, float b) { return grid[(size_t)((int)(b * (float)(nv - 1) + 0.5f) * nu + (int)(a * (float)(nu - 1) + 0.5f))]; }, lift), p);
    };
    const float ex = 0.0310f + 0.0010f * f.eyes, ey = 1.6975f, eh = 0.0058f + 0.0006f * w + 0.0014f * kid - 0.0010f * old, ew = 0.0140f + 0.0006f * w;
    const TfPaint white(Vec3(.62f, .59f, .56f), TfStuff::Eye), iris(m_who.eye, TfStuff::Eye), black(Vec3(.006f, .005f, .005f), TfStuff::Eye);
    const TfPaint lash(m_who.makeup ? Vec3(.010f, .008f, .008f) : m_who.skin * 0.16f, TfStuff::Skin), lid(m_who.makeup ? m_who.skin * Vec3(.62f, .48f, .52f) : m_who.skin * 0.70f, TfStuff::Skin);
    for (int i = 0; i < 2; ++i) {
        const float sg = sign(i), cx = sg * ex;
        // Out towards the ear the slit goes up a little.
        auto almond = [=](float a, float b) {
            const float x = (2.0f * a - 1.0f) * ew, arch = std::pow(std::max(0.0f, 1.0f - sq(x / ew)), 0.62f);
            return Vec3(x, (b < 0.5f ? -0.80f : 1.0f) * arch * eh * std::fabs(2.0f * b - 1.0f) + 0.0012f * x * sg / ew, 0);
        };
        if (m_d == 0) {
            cut("eye", 7, 3, cx, ey, 0.0007f, almond, white);
            cut("iris", 4, 4, cx, ey, 0.0014f, [=](float a, float b) {
                const float x = 2.0f * a - 1.0f, y = 2.0f * b - 1.0f, k = 0.0064f;        // a square pressed into a disc
                const Vec3 d(x * std::sqrt(1.0f - 0.5f * y * y), y * std::sqrt(1.0f - 0.5f * x * x), 0);
                return Vec3(d.x * k, std::min(d.y * k, eh * 0.86f), 0);
            }, iris);
            cut("pupil", 2, 2, cx, ey + 0.0003f, 0.0019f, [=](float a, float b) { return Vec3((a - 0.5f) * 0.0048f, (b - 0.5f) * 0.0050f, 0); }, black);
            cut("lash", 7, 2, cx, ey, 0.0017f, [=](float a, float b) { const Vec3 q = almond(a, 1.0f); return q * 1.02f + Vec3(0, b * (0.0016f + 0.0012f * w) * (1.0f - 0.6f * sq(2.0f * a - 1.0f)) - 0.0004f, 0); }, lash);
            cut("lid", 6, 2, cx, ey, 0.0009f, [=](float a, float b) { const Vec3 q = almond(a, 1.0f); return Vec3(q.x * 1.06f, q.y + 0.0012f + b * 0.0034f * (1.0f - sq(2.0f * a - 1.0f)), 0); }, lid);
            if (old > 0.2f) cut("bag under the eye", 5, 2, cx, ey - 0.011f, 0.0006f, [=](float a, float b) { const float x = 2.0f * a - 1.0f; return Vec3(x * 0.012f, -0.0035f * (1.0f - x * x) + 0.0015f * b, 0); }, TfPaint(m_who.skin * 0.72f, TfStuff::Skin));
        } else {
            cut("eye", 4, 2, cx, ey, 0.0016f, [=](float a, float b) { const Vec3 q = almond(a, b); return q; }, white);
            cut("iris", 2, 2, cx, ey, 0.0030f, [=](float a, float b) { return Vec3((a - 0.5f) * 0.0108f, (b - 0.5f) * 0.0100f, 0); }, TfPaint(m_who.eye * 0.6f, TfStuff::Eye));
        }
    }
    // The mouth: two lips with a line between them.
    const Vec3 rosy = m_who.makeup ? lerp(m_who.skin, Vec3(.42f, .035f, .045f), 0.62f) : m_who.skin * Vec3(0.92f, 0.60f, 0.58f);
    const float mw = 0.0235f - 0.002f * kid + 0.001f * f.lips, full = 1.0f + 0.30f * f.lips + 0.15f * w - 0.35f * old;
    const float lift = m_d ? 0.0026f : 0.0018f;
    cut("lip", m_sew.n(8, 4, 2), m_sew.n(3, 2, 2), 0, 1.6354f, lift, [=](float a, float b) {
        const float x = 2.0f * a - 1.0f, bow = 1.0f - 0.22f * hump(x, 0.16f);
        return Vec3(x * mw, b * 0.0076f * full * bow * std::pow(std::max(0.0f, 1.0f - x * x), 0.7f), 0);
    }, TfPaint(rosy * 0.86f, TfStuff::Skin));
    cut("lip", m_sew.n(8, 4, 2), m_sew.n(3, 2, 2), 0, 1.6354f, lift, [=](float a, float b) { const float x = 2.0f * a - 1.0f; return Vec3(x * mw * 0.94f, (b - 1.0f) * 0.0084f * full * std::sqrt(std::max(0.0f, 1.0f - x * x)), 0); }, TfPaint(rosy, TfStuff::Skin));
    cut("mouth", m_sew.n(8, 3, 2), 2, 0, 1.6352f, lift + 0.0008f, [=](float a, float b) { const float x = 2.0f * a - 1.0f; return Vec3(x * mw * 1.04f, (b - 0.5f) * 0.0018f * (1.0f - 0.7f * x * x) - 0.0005f * (1.0f - x * x) + 0.0010f * x * x, 0); }, TfPaint(m_who.skin * Vec3(.20f, .11f, .10f), TfStuff::Skin));
    if (m_d == 0) for (int i = 0; i < 2; ++i)
        cut("nostril", 3, 2, sign(i) * 0.0068f, 1.6515f, 0.0008f, [](float a, float b) { return Vec3((a - 0.5f) * 0.0050f, (b - 0.5f) * 0.0026f, 0); }, TfPaint(m_who.skin * 0.34f, TfStuff::Skin));
    // From the nose to the corners of the mouth, once one has laughed enough.
    if (m_d == 0 && m_who.fig.age > 48.0f) for (int i = 0; i < 2; ++i) {
        const float sg = sign(i);
        cut("crease", 2, 5, 0, 0, 0.0007f, [=](float a, float b) { return Vec3(sg * (0.0310f - 0.0125f * b * b) + (a - 0.5f) * 0.0022f, 1.630f + 0.026f * b, 0); }, TfPaint(m_who.skin * 0.66f, TfStuff::Skin));
        cut("crow's foot", 2, 3, 0, 0, 0.0007f, [=](float a, float b) { return Vec3(sg * (0.0480f + 0.008f * a), 1.6950f + 0.007f * (b - 0.5f) * a + 0.0008f * (b - 0.5f), 0); }, TfPaint(m_who.skin * 0.78f, TfStuff::Skin));
    }
    if (m_d == 0 && m_who.fig.age > 60.0f) for (int k = 0; k < 2; ++k)
        cut("line on the brow", 6, 2, 0, 1.729f + 0.009f * (float)k, 0.0006f, [](float a, float b) { const float x = 2.0f * a - 1.0f; return Vec3(x * 0.032f, 0.0013f * (b - 0.5f) + 0.002f * std::cos(3.0f * x), 0); }, TfPaint(m_who.skin * 0.74f, TfStuff::Skin));
}

void TfTailor::brows() {
    const TfShape s = skull(0.0f);
    const float w = m_who.fig.female, k = 1.0f + 0.25f * m_who.face.brow, old = saturate((m_who.fig.age - 60.0f) / 20.0f);
    const TfPaint p(lerp(m_hair.col * 0.9f, m_who.skin * 0.35f, 0.25f), TfStuff::Skin);
    for (int i = 0; i < 2; ++i) {
        const float sg = sign(i);
        const int nu = m_sew.n(6, 3, 2);
        std::vector<TfUV> grid((size_t)(nu * 2));
        for (int r = 0; r < 2; ++r) for (int c = 0; c < nu; ++c) {
            // Low at the nose, up, and down again at the end; a woman's is thinner and higher.
            const float t = (float)c / (float)(nu - 1), from = sg > 0 ? t : 1.0f - t, x = sg * lerpf(0.0125f, 0.0465f, from);
            const float y = 1.7105f + 0.0018f * w + 0.0060f * std::sin(PI * 0.62f * from) - 0.003f * from + (r ? 1.0f : 0.0f) * (0.0068f - 0.0024f * w) * k * (1.0f - 0.55f * from) + 0.001f * old;
            grid[(size_t)(r * nu + c)] = { faceAngle(s, x, y), y };
        }
        m_sew.sew("brow", 6, patch(s, nu, 2, [&](float a, float b) { return grid[(size_t)((b > 0.5f ? nu : 0) + (int)(a * (float)(nu - 1) + 0.5f))]; }, m_d ? 0.0022f : 0.0011f), p);
    }
}

// ---- beards ----------------------------------------------------------------------------------
void TfTailor::beard() {
    const TfBeard b = m_who.beard;
    if (b == TfBeard::None || b == TfBeard::Stubble || m_d == 2) return;
    const TfShape s = skull(0.0f);
    TfPaint p = m_hair;
    p.col = lerp(p.col, p.col * Vec3(1.5f, 1.25f, 1.05f), 0.4f);
    const bool lip = b != TfBeard::Short || m_who.fig.age > 30.0f;
    if (lip) {
        // The moustache: two wings from under the nose.
        const float wide = b == TfBeard::Moustache ? 0.029f : 0.026f, thick = b == TfBeard::Goatee || b == TfBeard::Short ? 0.0025f : 0.0048f;
        const int n = m_sew.n(9, 5, 3);
        std::vector<TfUV> g((size_t)(n * 3));
        for (int r = 0; r < 3; ++r) for (int c = 0; c < n; ++c) {
            const float x = 2.0f * (float)c / (float)(n - 1) - 1.0f, y = 1.6400f + 0.0100f * 0.5f * (float)r * (1.0f - 0.55f * x * x) - 0.0065f * x * x;
            g[(size_t)(r * n + c)] = { faceAngle(s, x * wide, y), y };
        }
        m_sew.sew("moustache", 6, patch(s, n, 3, [&](float a, float t) { return g[(size_t)((int)(t * 2.0f + 0.5f) * n + (int)(a * (float)(n - 1) + 0.5f))]; }, thick, true), p);
    }
    if (b == TfBeard::Moustache) return;
    // The rest is a bib from ear to ear, with room left for the mouth.
    const bool goatee = b == TfBeard::Goatee;
    const float reach = goatee ? 0.42f : 1.36f, thick = b == TfBeard::Short ? 0.004f : goatee ? 0.006f : b == TfBeard::Full ? 0.011f : 0.013f;
    const float down = b == TfBeard::Long ? 0.120f : b == TfBeard::Full ? 0.022f : goatee ? 0.008f : 0.004f;
    const int nu = m_sew.n(13, 7, 4), nv = m_sew.n(b == TfBeard::Long ? 8 : 6, 4, 3);
    TfSheet m(nv + 2, nu + 2, false);
    const TfHold h = TfHold::on(m_rig.head), chest = trunkHold(0, 1.44f);
    for (int r = 0; r < m.rows; ++r) for (int c = 0; c < m.cols; ++c) {
        const bool edge = r == 0 || c == 0 || r == m.rows - 1 || c == m.cols - 1;
        const float u = 2.0f * (float)std::min(std::max(c - 1, 0), nu - 1) / (float)(nu - 1) - 1.0f, v = (float)std::min(std::max(r - 1, 0), nv - 1) / (float)(nv - 1);
        const float a = u * reach, side = std::fabs(u);
        // Its upper line: under the lip in the middle, up over the cheek to the ear.
        const float upper = goatee ? 1.6265f - 0.012f * side : lerpf(1.6250f, 1.6420f, smoothstep01((std::fabs(a) - 0.22f) / 0.16f)) + 0.036f * smoothstep01((std::fabs(a) - 0.65f) / 0.75f);
        const float lower = 1.589f + 0.014f * side * side;
        const float y = lerpf(lower, upper, v);
        const Vec3 on = s.pos(a, std::max(y, 1.589f));
        const float grown = (1.0f - v) * (1.0f - v) * (1.0f - 0.75f * side * side);
        Vec3 q = on + s.normal(a, std::max(y, 1.592f)) * (edge ? -0.002f : thick * (0.45f + 0.55f * (1.0f - v)) * (0.8f + 0.4f * unitOf((uint32_t)c, (uint32_t)r)));
        q.y -= down * grown; q.z += down * grown * 0.16f;
        if (r == 0) q = Vec3(on.x * 0.75f, 1.594f - down * 0.55f * (1.0f - side * side), on.z * 0.72f);
        m.at(r, c) = q;
        m.h[(size_t)m.id(r, c)] = b == TfBeard::Long ? mixHold(h, chest, 0.45f * saturate((1.57f - q.y) / 0.10f)) : h;
        m.tone[(size_t)m.id(r, c)] = Vec3(1, 1, 1) * (0.78f + 0.45f * unitOf((uint32_t)c + 40u, (uint32_t)r));
        if (edge) m.ao[(size_t)m.id(r, c)] = 0.6f;
    }
    m_sew.sew("beard", 6, m, p);
}

} // namespace tfolk
} // namespace pm
