#include "Scent.h"
#include <cmath>
#include <algorithm>

namespace pm {
namespace {

constexpr float kUseful = 0.018f;
constexpr float kDead   = 0.008f;

Vec3 xz(const Vec3& v) { return Vec3(v.x, 0.0f, v.z); }

} // namespace

const char* scentKindName(ScentKind k) {
    switch (k) {
        case ScentKind::Person:  return "person";
        case ScentKind::Blood:   return "blood";
        case ScentKind::Food:    return "food";
        case ScentKind::Animal:  return "animal";
        case ScentKind::Exhaust: return "exhaust";
        case ScentKind::Smoke:   return "smoke";
        default:                 return "?";
    }
}

ScentKindInfo scentInfo(ScentKind k) {
    ScentKindInfo i;
    switch (k) {
    case ScentKind::Person:
        i.halfLife = 32.0f; i.drift = 0.70f; i.rise = 0.03f;
        i.spread = 0.16f;   i.holdWet = 1.55f; i.weight = 1.00f;
        break;
    case ScentKind::Blood:
        // Heavier, sticks to the ground, rain takes longer to lift it.
        i.halfLife = 70.0f; i.drift = 0.28f; i.rise = 0.00f;
        i.spread = 0.10f;   i.holdWet = 2.10f; i.weight = 1.80f;
        break;
    case ScentKind::Food:
        i.halfLife = 18.0f; i.drift = 0.62f; i.rise = 0.05f;
        i.spread = 0.20f;   i.holdWet = 1.15f; i.weight = 0.85f;
        break;
    case ScentKind::Animal:
        i.halfLife = 28.0f; i.drift = 0.68f; i.rise = 0.03f;
        i.spread = 0.17f;   i.holdWet = 1.45f; i.weight = 1.00f;
        break;
    case ScentKind::Exhaust:
        i.halfLife = 9.0f;  i.drift = 0.95f; i.rise = 0.12f;
        i.spread = 0.34f;   i.holdWet = 0.70f; i.weight = 0.45f;
        break;
    case ScentKind::Smoke:
        i.halfLife = 14.0f; i.drift = 0.92f; i.rise = 0.55f;
        i.spread = 0.40f;   i.holdWet = 0.55f; i.weight = 0.35f;
        break;
    default:
        break;
    }
    return i;
}

float scentHalfLife(ScentKind k, const ScentWeather& wx) {
    const ScentKindInfo inf = scentInfo(k);
    // Rain is a wash, not a breeze: it multiplies the decay, it does not
    // just add a bit of drift. A downpour (rain = 1) cuts the life to a
    // fifth; a drizzle barely shows.
    const float wash = 1.0f + 4.0f * saturate(wx.rain);
    // Wet ground holds what has already settled. Blood and sweat gain more
    // than exhaust, which is what holdWet is.
    const float hold = 1.0f + inf.holdWet * saturate(wx.wetness);
    // Q10-ish: every 10 C above 10 C shortens the life. Cold air keeps a
    // trail; a hot afternoon thins it.
    const float heat = std::pow(1.7f, (wx.temperature - 10.0f) * 0.10f);
    const float life = inf.halfLife * hold / (wash * std::max(heat, 0.35f));
    return clampf(life, 0.6f, 240.0f);
}

float scentFalloff(float distance, float radius, float strength) {
    if (strength <= 0.0f) return 0.0f;
    const float sigma = std::max(radius, 0.12f);
    const float d = std::max(distance, 0.0f);
    // Core: a Gaussian the size of the cloud. Tail: a longer cone a tracker
    // can still work, at a fraction of the peak. The tail is why a dog can
    // pick a two-metre-old step from a couple of metres to the side.
    const float core = std::exp(-0.5f * sq(d / sigma));
    const float tail = saturate(1.0f - d / (sigma * 4.2f));
    return strength * (core + tail * 0.32f);
}

// ---------------------------------------------------------------------------
void ScentField::clear() { m_puffs.clear(); }

void ScentField::dropWeakest() {
    if (m_puffs.empty()) return;
    int worst = 0;
    float score = 1.0e9f;
    for (int i = 0; i < (int)m_puffs.size(); ++i) {
        const ScentPuff& p = m_puffs[(size_t)i];
        const float s = p.strength * (1.0f - saturate(p.age / maxAge));
        if (s < score) { score = s; worst = i; }
    }
    m_puffs[(size_t)worst] = m_puffs.back();
    m_puffs.pop_back();
}

int ScentField::emit(const Vec3& pos, ScentKind kind, float strength, float radius) {
    strength = saturate(strength);
    if (strength < kDead) return -1;
    if ((int)m_puffs.size() >= std::max(8, maxPuffs)) dropWeakest();

    ScentPuff p;
    p.pos = pos;
    p.age = 0.0f;
    p.strength = strength;
    p.radius = std::max(0.12f, radius);
    p.kind = kind;
    m_puffs.push_back(p);
    return (int)m_puffs.size() - 1;
}

int ScentField::emitStep(const Vec3& prev, const Vec3& cur,
                         ScentKind kind, float strength, float radius) {
    const float stride = lengthXZ(cur - prev);
    // A standstill still sheds: a hiding body is a slow leak, not a silence.
    const float move = saturate(stride / 0.70f);
    const float s = strength * lerpf(0.22f, 1.0f, move);
    return emit(cur, kind, s, radius);
}

void ScentField::update(float dt, const ScentWeather& wx) {
    if (dt <= 0.0f) return;
    const float windSp = length(wx.wind);

    int n = 0;
    for (ScentPuff& p : m_puffs) {
        const ScentKindInfo inf = scentInfo(p.kind);
        const float life = scentHalfLife(p.kind, wx);
        const float decay = std::exp(-0.693147f * dt / std::max(life, 0.2f));
        p.strength *= decay;
        p.age += dt;

        // Drift rides the wind, but a heavy smell (blood) barely leaves the
        // print it was left in. Rise is buoyancy, extra in heat.
        const float heatRise = 1.0f + saturate((wx.temperature - 10.0f) * 0.03f);
        const float drift = inf.drift / std::max(inf.weight, 0.2f);
        p.pos += wx.wind * (drift * dt);
        p.pos.y += inf.rise * heatRise * dt;

        // Diffusion: radius grows, a bit faster in wind (shear).
        const float shear = 1.0f + 0.08f * windSp;
        p.radius += inf.spread * shear * dt;

        // Rain also knocks a light cloud toward the ground. Blood is already
        // there; smoke is the one that shows it.
        if (wx.rain > 0.05f && inf.weight < 1.2f)
            p.pos.y -= wx.rain * 0.35f * dt;

        if (p.pos.y < 0.0f) p.pos.y = 0.0f;

        const bool dead = p.strength < kDead || p.age > maxAge || p.pos.y > 14.0f;
        if (!dead) m_puffs[(size_t)n++] = p;
    }
    m_puffs.resize((size_t)n);
}

float ScentField::puffAt(const ScentPuff& p, const Vec3& at,
                         float acuity, float range) const {
    const float d = length(at - p.pos);
    float v = scentFalloff(d, p.radius, p.strength);
    // A poor nose does not just scale the peak down: it also loses the tail,
    // which is most of what makes a track work at a distance.
    v *= saturate(acuity);
    const float reach = range * (0.45f + 0.70f * saturate(acuity));
    if (reach > 1.0e-4f) v *= saturate(1.0f - d / reach);
    else v = 0.0f;
    return v;
}

ScentSample ScentField::sampleFilter(const ScentNose& nose, const ScentKind* only) const {
    ScentSample s;
    if (m_puffs.empty()) return s;

    const Vec3 fwd = normalizeSafe(xz(nose.fwd), Vec3(0, 0, 1));
    const Vec3 left(-fwd.z, 0.0f, fwd.x);
    const float step = clampf(nose.range * 0.12f, 0.45f, 1.6f);

    float best = 0.0f;
    Vec3 pull;
    float ageW = 0.0f;
    float ageSum = 0.0f;

    for (int i = 0; i < (int)m_puffs.size(); ++i) {
        const ScentPuff& p = m_puffs[(size_t)i];
        if (only && p.kind != *only) continue;
        const float v = puffAt(p, nose.pos, nose.acuity, nose.range);
        if (v <= 0.0f) continue;

        s.intensity += v;
        const Vec3 to = p.pos - nose.pos;
        pull += to * v;
        ageSum += p.age * v;
        ageW += v;

        if (v > best) {
            best = v;
            s.puff = i;
            s.kind = p.kind;
        }

        // Side samples for the tracker: a weave is "left is stronger".
        s.ahead += puffAt(p, nose.pos + fwd * step,  nose.acuity, nose.range);
        s.left  += puffAt(p, nose.pos + left * step, nose.acuity, nose.range);
        s.right += puffAt(p, nose.pos - left * step, nose.acuity, nose.range);
    }

    // Several overlapping puffs should not blow past 1. Soft compress.
    s.intensity = 1.0f - std::exp(-s.intensity * 1.15f);
    s.ahead     = 1.0f - std::exp(-s.ahead * 1.15f);
    s.left      = 1.0f - std::exp(-s.left  * 1.15f);
    s.right     = 1.0f - std::exp(-s.right * 1.15f);

    if (ageW > 1.0e-6f) s.age = ageSum / ageW;
    if (lengthSq(pull) > 1.0e-10f) s.gradient = normalize(pull);
    return s;
}

ScentSample ScentField::sample(const ScentNose& nose) const {
    return sampleFilter(nose, nullptr);
}

ScentSample ScentField::sampleKind(const ScentNose& nose, ScentKind kind) const {
    return sampleFilter(nose, &kind);
}

// ---------------------------------------------------------------------------
Vec3 scentFollow(const ScentSample& s, const Vec3& wind) {
    const float windSp = lengthXZ(wind);
    Vec3 up = windSp > 1.0e-4f ? normalize(xz(wind)) * -1.0f : Vec3();
    Vec3 grad = xz(s.gradient);
    if (lengthSq(grad) < 1.0e-8f && lengthSq(up) < 1.0e-8f) return Vec3();
    if (lengthSq(grad) < 1.0e-8f) return up;
    grad = normalize(grad);
    // In a stretched plume the deposits sit DOWNWIND of the source. Walking
    // the gradient then walks you along the trail, not toward the body. Once
    // the nose is actually in the smell, turn upwind.
    const float inPlume = saturate((s.intensity - 0.05f) * 4.0f);
    const float stretch = saturate(windSp / 4.0f);
    const float upW = inPlume * stretch * 0.72f;
    Vec3 dir = lerp(grad, up, upW);
    const float l = lengthXZ(dir);
    return l > 1.0e-5f ? dir * (1.0f / l) : grad;
}

void ScentTracker::reset() {
    last = ScentSample();
    heading = Vec3(0, 0, 1);
    lost = 1.0e6f;
    weave = 0.0f;
    peak = 0.0f;
}

Vec3 ScentTracker::update(const ScentSample& s, const Vec3& wind, float dt) {
    last = s;
    if (s.intensity > peak) peak = s.intensity;

    if (s.intensity >= kUseful) {
        lost = 0.0f;
        Vec3 want = scentFollow(s, wind);
        // Prefer the stronger side when the gradient is flat: that is the
        // cast a dog makes across a fading print.
        if (lengthSq(want) < 1.0e-6f || std::fabs(s.left - s.right) > 0.04f) {
            const Vec3 fwd = normalizeSafe(xz(heading), Vec3(0, 0, 1));
            const Vec3 side(-fwd.z, 0.0f, fwd.x);
            const float bias = clampf(s.left - s.right, -1.0f, 1.0f);
            want = normalizeSafe(want + side * (bias * 0.85f), fwd);
        }
        heading = normalizeSafe(dampV(heading, want, 6.0f, dt), want);
        return heading;
    }

    lost += dt;
    if (lost > 5.0f) {
        peak *= std::exp(-dt * 0.4f);
        return Vec3();
    }

    // Lost the plume: quarter across the last heading, not a spin. The weave
    // period is about a second and a half, wide enough to recut a trail the
    // wind has shifted.
    weave += dt * 4.2f;
    const Vec3 fwd = normalizeSafe(xz(heading), Vec3(0, 0, 1));
    const Vec3 side(-fwd.z, 0.0f, fwd.x);
    const float w = std::sin(weave);
    heading = normalizeSafe(fwd * 0.55f + side * (w * 0.85f), fwd);
    return heading;
}

} // namespace pm
