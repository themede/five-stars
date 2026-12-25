// =============================================================================
//  WetBody.h - the rain and the street's water, as one person has them.
//
//  Weather says how hard it rains, StreetWater says how deep the street stands.
//  This is what the two do to somebody: which of their clothes are wet, what a
//  shoe does to a puddle and a puddle to a shoe, and what the fan of a car does
//  to whoever stands at the kerb.
//
//    WetBody ....... wetness in six places. A drop falls from above, so the hair
//                    and the shoulders go first; what they cannot hold runs down
//                    to the shirt and the trousers. The shins and the shoes get
//                    theirs from the street. Everything dries at a steady rate,
//                    as cloth does, and slowly.
//    RainWorld ..... the only door to the weather and the water. It is a bundle
//                    of questions, so that the crowd links with neither. A null
//                    RainWorld, or one with `on` false, is a dry day, and then
//                    nobody does anything that they did not do before.
//    footInWater ... a shoe comes down. The one call that makes a splash.
//    bodyInWater ... a whole person does.
//    sprayOnto ..... litres from this frame's fans that reached somebody.
//
//  Everything here is inline: the tests that link the crowd need no new source.
//  What has to be drawn - umbrellas, drops off a sleeve - is WetGear.h.
//  Units: metres, seconds, millimetres of water, mm/h of rain, litres, C.
// =============================================================================
#pragma once
#include <cstdint>
#include <vector>
#include "../core/Math.h"
#include "../world/Ground.h"
#include "../world/StreetWater.h"

namespace pm {

enum class WetZone : int { Hair = 0, Shoulders, Trunk, Thighs, Shins, Shoes, Count };

// For the skinned shader, gBodyWet: hair, shoulders, trunk, thighs; shins,
// shoes, the film running over all of it, and 1 = this person's own.
struct BodyWetGPU { float v[8] = { 0, 0, 0, 0, 0, 0, 0, 0 }; };

// What falls on somebody this frame.
struct WetAir {
    float rainMMH = 0.0f;        // in the open
    float airC    = 15.0f;
    float wind    = 0.0f;        // m/s
    float speed   = 0.0f;        // their own, m/s: a runner meets the rain in front
    bool  roof    = false;
    float held    = 0.0f;        // 0..1, how far an umbrella is up over them
    float paper   = 0.0f;        // 0..1, something held on the head
};

struct WetBodySettings {
    float soakSpeed  = 1.6f;     // the clock of getting wet; 1 is a real shirt in real rain
    float drySeconds = 420.0f;   // soaked cloth to dry, still air at 15 C, under a roof
};

class WetBody {
public:
    WetBodySettings settings;

    void  reset() { for (float& w : m_w) w = 0.0f; m_film = 0.0f; }
    float at(WetZone z) const { return m_w[(int)z]; }
    float film() const { return m_film; }
    bool  dry() const {
        for (float w : m_w) if (w > 0.0f) return false;
        return m_film <= 0.0f;
    }
    // Of all the clothes, by how much of the body each covers.
    float overall() const {
        static const float share[kZones] = { 0.08f, 0.17f, 0.34f, 0.22f, 0.13f, 0.06f };
        float s = 0.0f;
        for (int i = 0; i < kZones; ++i) s += share[i] * m_w[i];
        return s;
    }

    void update(float dt, const WetAir& a) {
        if (dt <= 0.0f || (a.rainMMH <= 0.05f && dry())) return;
        const float mmh = a.roof ? 0.0f : std::max(a.rainMMH, 0.0f);
        if (mmh > 0.05f) {
            // Rain comes down at some 7 m/s. The wind and one's own pace make it
            // come in at a slant, and that is what wets a front.
            const float slant = std::min((a.wind + a.speed) / 7.0f, 1.5f);
            float in[kZones] = { 1.00f, 0.90f, 0.06f + 0.24f * slant, 0.05f + 0.26f * slant,
                                 0.10f + 0.22f * slant, 0.40f };
            const float under[kZones] = { 0.02f, 0.04f, 0.25f, 0.55f, 0.90f, 0.90f };
            for (int i = 0; i < kZones; ++i) in[i] *= lerpf(1.0f, under[i], saturate(a.held));
            in[0] *= 1.0f - 0.85f * saturate(a.paper);
            in[1] *= 1.0f - 0.25f * saturate(a.paper);
            // What a soaked place cannot take runs on to the one below it.
            in[1] += 0.25f * in[0] * m_w[0];
            in[2] += 0.40f * in[1] * sq(m_w[1]);
            in[3] += 0.45f * in[2] * sq(m_w[2]);
            in[4] += 0.45f * in[3] * sq(m_w[3]);
            static const float holds[kZones] = { 0.35f, 0.45f, 0.50f, 0.60f, 0.60f, 0.90f };   // mm
            for (int i = 0; i < kZones; ++i)
                add(i, in[i] * mmh / 3600.0f * settings.soakSpeed / holds[i] * dt);
        }
        // Water on the surface: there in seconds, and gone again in a dozen.
        const float open = a.roof ? 0.0f : lerpf(1.0f, 0.12f, saturate(a.held));
        const float want = saturate(a.rainMMH / 14.0f) * open;
        m_film = damp(m_film, want, want > m_film ? 0.30f : 0.09f, dt);
        if (want <= 0.0f && m_film < 0.004f) m_film = 0.0f;

        // Drying is a steady loss, not a fading: the last of it goes as fast as
        // the first. Air full of rain takes next to nothing.
        const float damping = 1.0f - 0.9f * saturate(a.rainMMH / 4.0f);
        const float warm = clampf(0.40f + 0.04f * a.airC, 0.12f, 2.0f);
        const float air = warm * (1.0f + 0.16f * (a.roof ? 0.3f * a.wind : a.wind) + 0.05f * a.speed) * damping;
        static const float pace[kZones] = { 1.10f, 1.15f, 0.95f, 0.90f, 0.80f, 0.50f };
        for (int i = 0; i < kZones; ++i)
            m_w[i] = std::max(0.0f, m_w[i] - pace[i] * air * dt / std::max(settings.drySeconds, 1.0f));
    }

    // A shoe went into `mm` of water at `speed`.
    void step(float mm, float speed) {
        if (mm <= 0.15f) return;
        add((int)WetZone::Shoes, mm / 14.0f);
        add((int)WetZone::Shins, std::min(mm, 40.0f) * speed / 420.0f);
        if (speed > 3.0f) add((int)WetZone::Thighs, std::min(mm, 40.0f) * (speed - 3.0f) / 900.0f);
    }
    // Litres that hit the body from the side: a wheel throws low.
    void splash(float litres) {
        if (litres <= 0.0f) return;
        static const float high[kZones] = { 0.25f, 0.45f, 1.30f, 2.60f, 3.20f, 2.20f };
        for (int i = 0; i < kZones; ++i) add(i, high[i] * litres);
        m_film = std::max(m_film, saturate(litres * 1.5f));
    }
    // Lying in it.
    void lieIn(float mm, float share = 1.0f) {
        if (mm <= 0.15f) return;
        const float k = saturate(mm / 6.0f) * share;
        static const float most[kZones] = { 0.55f, 0.80f, 0.85f, 0.85f, 0.80f, 0.70f };
        for (int i = 0; i < kZones; ++i) m_w[i] = std::max(m_w[i], most[i] * k);
        m_film = std::max(m_film, 0.7f * k);
    }
    // Stood or swum in deep water, up to this share of the height.
    void sink(float share) {
        static const float up[kZones] = { 0.93f, 0.80f, 0.60f, 0.38f, 0.14f, 0.02f };
        for (int i = 0; i < kZones; ++i) if (share > up[i]) m_w[i] = 1.0f;
    }

    // How hard they drip, 0..1: from the hands, the elbows and the hem.
    float drips() const {
        const float cloth = 0.5f * (at(WetZone::Shoulders) + at(WetZone::Trunk));
        return saturate(std::max(m_film * smoothstep01((cloth - 0.15f) / 0.5f),
                                 smoothstep01((cloth - 0.80f) / 0.2f) * 0.5f));
    }

    BodyWetGPU gpu() const {
        BodyWetGPU g;
        for (int i = 0; i < kZones; ++i) g.v[i] = m_w[i];
        g.v[6] = m_film;
        g.v[7] = 1.0f;
        return g;
    }

private:
    static constexpr int kZones = (int)WetZone::Count;
    void add(int i, float x) { if (x > 0.0f) m_w[i] = 1.0f - (1.0f - m_w[i]) * std::exp(-x); }
    float m_w[kZones] = {};
    float m_film = 0.0f;
};

// ---------------------------------------------------------------------------
// Somewhere to stand out of the rain.
struct ShelterSpot {
    Vec3 pos;
    Vec3 out = Vec3(0, 0, 1);    // the way one looks from there: at the street
};

struct RainWorld {
    bool  on      = false;       // any water about: falling or standing
    float rainMMH = 0.0f;
    float airC    = 15.0f;
    Vec3  wind;
    float puddleMM = 0.0f;       // Weather::puddleDepth(): what traction() took off for it
    Vec3  eye;                   // water moves only near the camera
    float reach   = 34.0f;

    void* user = nullptr;
    float (*depthFn)(void* user, float x, float z) = nullptr;            // mm
    float (*pushFn)(void* user, const Vec3& a, const Vec3& b, const Vec3& vel,
                    float width, WaterHitKind kind, int who) = nullptr;  // litres thrown
    bool  (*roofFn)(void* user, const Vec3& p) = nullptr;
    const std::vector<WaterHit>* hits = nullptr;                         // this frame's, all kinds
    std::vector<ShelterSpot> spots;

    float depthMM(float x, float z) const { return on && depthFn ? depthFn(user, x, z) : 0.0f; }
    bool  roofed(const Vec3& p) const { return roofFn && roofFn(user, p); }
    bool  reaches(const Vec3& p) const { return lengthXZ(p - eye) < reach; }
};

// What a shoe has left on this ground, from what the weather took off for the
// whole map. Weather::traction() already holds the wet film and an average
// puddle (0.12 at 2.5 mm): the average is given back and the puddle that is
// really here is taken. A sole that slides on wet stone and iron is the only
// thing added. `t` comes back untouched on a dry day and on ice.
inline float shoeGrip(float t, const RainWorld* w, float mmHere, Surface s, bool roof = false) {
    if (!w || !w->on || w->airC <= 0.5f) return t;
    t += 0.12f * saturate(w->puddleMM / 2.5f);
    t -= 0.12f * saturate(mmHere / 2.5f) + 0.05f * saturate((mmHere - 8.0f) / 30.0f);
    if (!roof && t < 0.98f) {
        if (s == Surface::Metal || s == Surface::Glass) t -= 0.08f;
        else if (s == Surface::Stone)                   t -= 0.05f;
    }
    return clampf(t, 0.30f, 1.0f);
}

// How fast a sole is going as it meets the ground, for somebody moving at `v`.
// The swinging leg is pulled back before it lands, so the shoe comes in slower
// than the body, and at a run it comes down hard.
inline Vec3 soleVelocity(const Vec3& v) {
    const float s = lengthXZ(v);
    return Vec3(v.x * 0.72f, -(0.45f + 0.38f * s), v.z * 0.72f);
}

struct FootWet { float mm = 0.0f, litres = 0.0f, speed = 0.0f; };

// A shoe comes down at `at`, pointing along `yaw`. `fall` is any downward speed
// on top of the stride's: a jump landing.
inline FootWet footInWater(const RainWorld* w, const Vec3& at, float yaw, const Vec3& bodyVel,
                           int who, WetBody* wet, float fall = 0.0f) {
    FootWet r;
    if (!w || !w->on || !w->reaches(at)) return r;
    r.mm = w->depthMM(at.x, at.z);
    Vec3 v = soleVelocity(bodyVel);
    v.y -= fall;
    r.speed = length(v);
    if (r.mm > 0.15f && w->pushFn) {
        const Vec3 f(std::sin(yaw), 0.0f, std::cos(yaw));
        r.litres = w->pushFn(w->user, at - f * 0.07f, at + f * 0.14f, v, 0.11f, WaterHitKind::Foot, who);
    }
    if (wet) wet->step(r.mm, r.speed);
    return r;
}

// Somebody came down full length, from `hips` towards `head`.
inline float bodyInWater(const RainWorld* w, const Vec3& hips, const Vec3& head, const Vec3& bodyVel,
                         float landing, int who, WetBody* wet) {
    if (!w || !w->on || !w->reaches(hips)) return 0.0f;
    const Vec3 along = normalizeSafe(Vec3(head.x - hips.x, 0, head.z - hips.z), Vec3(0, 0, 1));
    Vec3 a = hips - along * 0.45f, b = hips + along * 0.65f;
    float mm = 0.0f;
    for (int k = 0; k < 5; ++k) {
        const Vec3 p = lerp(a, b, (float)k * 0.25f);
        mm += 0.2f * w->depthMM(p.x, p.z);
    }
    if (wet) wet->lieIn(mm);
    if (mm <= 0.15f || !w->pushFn) return 0.0f;
    return w->pushFn(w->user, a, b, Vec3(bodyVel.x, -std::max(landing, 1.0f), bodyVel.z), 0.42f,
                     WaterHitKind::Body, who);
}

// How much of this frame's fans lands on somebody standing at `p`. A tyre
// throws to both sides, further the faster it goes, and a little ahead; most of
// what it lifts goes past. `by` is the one that gave the most.
inline float sprayOnto(const RainWorld* w, const Vec3& p, int self, const WaterHit** by = nullptr) {
    if (!w || !w->on || !w->hits) return 0.0f;
    float sum = 0.0f, worst = 0.0f;
    for (const WaterHit& h : *w->hits) {
        if ((h.kind != WaterHitKind::Tyre && h.kind != WaterHitKind::Foot && h.kind != WaterHitKind::Body) ||
            h.litres < 0.02f) continue;
        if (h.kind != WaterHitKind::Tyre && h.who == self) continue;
        const float v = lengthXZ(h.vel);
        const float reach = h.kind == WaterHitKind::Tyre ? clampf(0.28f * v, 0.5f, 3.4f)
                                                         : clampf(0.18f * length(h.vel), 0.3f, 1.2f);
        const Vec3 d(p.x - h.pos.x, 0.0f, p.z - h.pos.z);
        const float dist = lengthXZ(d);
        if (dist > reach) continue;
        const Vec3 f = v > 0.1f ? Vec3(h.vel.x / v, 0, h.vel.z / v) : Vec3(0, 0, 1);
        const float ahead = dist > 0.05f ? dot(d, f) / dist : 0.0f;
        const float to = saturate(1.15f - std::fabs(ahead - 0.25f));       // across, not along
        const float got = h.litres * 0.20f * to * (1.0f - dist / reach);
        sum += got;
        if (got > worst) { worst = got; if (by) *by = &h; }
    }
    return sum;
}

// ---------------------------------------------------------------------------
// What one passer-by makes of the rain. Everything about them is rolled from
// who they are, so that it costs the crowd's dice nothing.
enum class RainGear : int { None = 0, Paper, Umbrella };

struct RainMind {
    WetBody  body;
    RainGear gear = RainGear::None;
    float bold = 0.5f;            // 0 looks for a roof at once, 1 walks on through it
    bool  rolled = false;

    bool  roof = false;           // over their head now
    float roofT = 0.0f;           // s until they are asked about again
    float falls = 0.0f;           // 0..1 of a downpour that gets to them, eased
    float up = 0.0f;              // 0..1, the umbrella (or the paper) is over them
    float carried = 0.0f;         // s it is still in the hand after the rain

    // Round a puddle.
    float look = 0.0f;            // s until the ground ahead is read again
    float aim = 0.0f;             // m to the right of their way, where they mean to pass
    float side = 0.0f;            // the step being taken, m/s, eased, + right

    // Under an awning.
    int   spot = -1;              // of RainWorld::spots
    bool  there = false;
    float spotT = 0.0f;           // s they have been at it
    float patience = 90.0f;
    float again = 0.0f;           // s until they would look for one

    // Drenched by a car.
    float got = 0.0f;             // litres lately
    float cross = 0.0f;           // s of standing there furious
    float calm = 0.0f;            // s until it can happen again
    Vec3  crossAt;
    float shake = 0.0f;           // 0..1, the fist is up
    int   drenched = 0;           // times, a readout

    float slid = 0.0f;            // m slid along the ground since the last push

    void roll(int entity) {
        if (rolled) return;
        rolled = true;
        uint32_t h = (uint32_t)entity * 2654435761u;
        h ^= h >> 15; h *= 2246822519u; h ^= h >> 13;
        const float u = (float)(h & 0xffffu) / 65535.0f;
        gear = u < 0.42f ? RainGear::Umbrella : u < 0.62f ? RainGear::Paper : RainGear::None;
        bold = (float)(h >> 16) / 65535.0f;
        patience = 60.0f + 110.0f * (1.0f - bold);
    }
};

} // namespace pm
