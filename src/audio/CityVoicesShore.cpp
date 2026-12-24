// CityVoicesShore.cpp - the river: what sails, floats, flies and blows there.
#include "CityVoicesKit.h"

namespace pm {
namespace cityvoice {
namespace {

// ---- ship horns -----------------------------------------------------------------
// Compressed air through a diaphragm as wide as a table. Each has its signal: the
// ferry one long blast, the tug a long and a short, the sightseer three short.
struct Blasts { int count; float len[3]; float gap; float hz[3]; int pipes; };
constexpr Blasts kBlasts[3] = {
    { 1, { 3.2f, 0, 0 },       0.0f, { 87.3f, 110.0f, 130.8f }, 3 },
    { 2, { 1.9f, 0.6f, 0 },    0.6f, { 138.6f, 174.6f, 0 },     2 },
    { 3, { 0.7f, 0.7f, 1.1f }, 0.5f, { 185.0f, 220.0f, 0 },     2 } };
const Blasts& blastsOf(int v) { return kBlasts[(v < 0 ? 0 : v) % 3]; }

struct ShipHorn final : Synth {
    const Blasts& b;
    Rng    rng;
    Phase  pipe[3];
    Filter bell;
    Pole   dc, top;
    Pink   pink;
    float  t = 0.0f, press = 0.0f, tune;

    ShipHorn(int variant, uint32_t seed) : b(blastsOf(variant)), rng(seed) { tune = rng.in(0.97f, 1.03f); }

    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate;
        bell.set(420.0f, 0.9f, dt);
        const float up = share(1.6f, dt), down = share(1.3f, dt), low = share(35.0f, dt), cut = share(1500.0f, dt);
        for (int i = 0; i < n; ++i) {
            t += dt;
            bool on = false;
            float at = 0.0f;
            for (int k = 0; k < b.count; ++k) { on = on || (t >= at && t < at + b.len[k]); at += b.len[k] + b.gap; }
            press += ((on ? 1.0f : 0.0f) - press) * (on ? up : down);
            float x = 0.0f;
            for (int k = 0; k < b.pipes; ++k) {
                const float inc = b.hz[k] * tune * (0.965f + 0.035f * press) * dt;
                pipe[k].step(inc);
                x += pulseOf(pipe[k].p, inc, 0.24f);
            }
            x = x * press / (float)b.pipes;
            const float y = top.low(0.9f * x + 0.8f * bell.band(x) + 0.10f * press * pink.run(rng.white()), cut);
            out[i] = 0.34f * (y - dc.low(y, low));
        }
    }
};

// ---- ship engines ---------------------------------------------------------------
// Slow enough to count, felt through the pier before it is heard, and the water it
// pushes out from under the stern.
struct ShipEngine final : Synth {
    Rng    rng;
    Phase  fire;
    Mode   hull[3];
    Blow   blow;
    Pink   pink;
    Filter wash, deep;
    Drift  roll;
    Glide  foam;
    float  rate, tune;

    ShipEngine(int variant, uint32_t seed) : rng(seed) {
        rate = variant == 1 ? 9.0f : variant == 2 ? 15.0f : 7.2f;
        tune = rng.in(0.93f, 1.07f);
    }
    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate, v = d.speed, r = roll.run(rng, (float)n * dt * 0.4f);
        static constexpr float kHz[3] = { 41.0f, 66.0f, 118.0f };
        for (int i = 0; i < 3; ++i) hull[i].set(kHz[i] * tune, 0.20f - 0.04f * (float)i, dt);
        wash.set(520.0f + 120.0f * r, 0.6f, dt);
        deep.set(90.0f, 0.7f, dt);
        foam.aim(saturate(v / 7.0f) * (0.8f + 0.2f * r), n);
        const float turns = rate * (0.62f + 0.55f * saturate(v / 7.0f)) * dt, soft = share(140.0f, dt);
        for (int i = 0; i < n; ++i) {
            if (fire.step(turns)) blow.hit(rng.in(0.8f, 1.0f));
            const float b = blow.run(soft), p = pink.run(rng.white());
            out[i] = 0.34f * (hull[0].run(b) + 0.8f * hull[1].run(b) + 0.35f * hull[2].run(b)) + 0.25f * deep.low(p)
                   + 0.55f * foam.run() * wash.band(p);
        }
    }
};

// ---- the bell on a buoy ---------------------------------------------------------
// Four clappers hung round one bell, and the sea to swing them: never a rhythm.
struct BuoyBell final : Synth {
    static constexpr int kModes = 6;
    Rng   rng;
    Mode  part[kModes];
    Blow  blow;
    Clock next;
    float hz;

    BuoyBell(int, uint32_t seed) : rng(seed) { hz = rng.in(395.0f, 470.0f); next.left = rng.in(0.1f, 0.9f); }

    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate;
        static constexpr float kPart[kModes] = { 0.5f, 1.0f, 1.19f, 1.51f, 2.02f, 3.1f }, kRing[kModes] = { 4.5f, 3.6f, 2.6f, 1.8f, 1.3f, 0.6f },
                               kLoud[kModes] = { 0.35f, 0.7f, 0.45f, 0.3f, 0.35f, 0.18f };
        for (int i = 0; i < kModes; ++i) part[i].set(hz * kPart[i], kRing[i], dt);
        const float soft = share(1100.0f, dt);
        for (int i = 0; i < n; ++i) {
            if (next.run(dt)) {
                blow.hit(rng.in(0.25f, 0.7f) * (0.5f + 0.5f * d.effort));
                // Two clappers often follow each other as it leans.
                next.left = rng.chance(0.35f) ? rng.in(0.16f, 0.4f) : rng.in(1.2f, 4.2f) * (1.5f - d.effort);
            }
            const float b = blow.run(soft);
            float s = 0.0f;
            for (int k = 0; k < kModes; ++k) s += kLoud[k] * part[k].run(b);
            out[i] = 0.28f * s;
        }
    }
};

// ---- gulls ----------------------------------------------------------------------
// The long call: a few low croaks, then a run of cries that starts high and slow and
// gets shorter and lower. Two birds, never quite together.
struct Gulls final : Synth {
    struct Bird {
        Phase  p;
        Filter beak, beak2;
        float  t = 0.0f, len = 0.0f, wait = 0.0f, hz = 1200.0f, power = 0.0f, size = 1.0f;
        int    left = 0, of = 1;
    } bird[2];
    Rng  rng;

    Gulls(int, uint32_t seed) : rng(seed) {
        for (int i = 0; i < 2; ++i) { bird[i].wait = rng.in(0.1f, 1.5f) + 2.0f * (float)i; bird[i].size = rng.in(0.88f, 1.14f); bird[i].of = bird[i].left = 3 + rng.below(4); bird[i].power = rng.in(0.5f, 1.0f); }
    }
    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate;
        for (Bird& b : bird) {
            b.beak.set(2500.0f * b.size, 2.6f, dt);
            b.beak2.set(4300.0f * b.size, 3.0f, dt);
        }
        for (int i = 0; i < n; ++i) {
            const float w = rng.white();
            float s = 0.0f;
            for (Bird& b : bird) {
                b.t += dt;
                if (b.t >= b.len + b.wait) {
                    if (b.left <= 0) { b.of = b.left = 2 + rng.below(7); b.wait = rng.in(1.5f, 8.0f) * (1.7f - 1.4f * d.effort); b.power = rng.in(0.4f, 1.0f); b.len = 0.0f; b.t = 0.0f; continue; }
                    const float through = 1.0f - (float)b.left / (float)b.of;
                    --b.left;
                    b.len = lerpf(0.46f, 0.20f, through) * rng.in(0.9f, 1.1f);
                    b.wait = lerpf(0.10f, 0.05f, through);
                    b.hz = lerpf(1180.0f, 900.0f, through) * b.size * rng.in(0.97f, 1.03f);
                    b.t = 0.0f;
                }
                if (b.t >= b.len) { s += 0.95f * b.beak.band(0.0f) + 0.55f * b.beak2.band(0.0f); continue; }
                const float u = b.t / b.len;
                // Up into the cry and down out of it.
                const float hz = b.hz * (0.72f + 0.55f * std::min(u * 5.0f, 1.0f) - 0.42f * u * u);
                const float inc = hz * dt, e = saturate(u * 14.0f) * saturate((1.0f - u) * 5.0f) * b.power;
                b.p.step(inc);
                const float x = e * (sawOf(b.p.p, inc) + 0.18f * w);
                s += 0.95f * b.beak.band(x) + 0.55f * b.beak2.band(x) + 0.10f * x;
            }
            out[i] = 0.42f * s;
        }
    }
};

// ---- pigeons --------------------------------------------------------------------
// Coo, a rolling one, and now and then somebody takes off: wing claps, faster than
// can be counted and slowing down.
struct Pigeons final : Synth {
    Rng    rng;
    Phase  voice, roll;
    Clock  coo, flight;
    float  t = 10.0f, len = 1.0f, hz = 330.0f, power = 0.5f;
    float  up = 10.0f, beat = 0.0f, flaps = 0.0f;
    Swell  clap;
    Pink   pink;
    Filter feather, crop;

    Pigeons(int, uint32_t seed) : rng(seed) { coo.left = rng.in(0.1f, 0.8f); flight.left = rng.in(3.0f, 14.0f); }

    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate;
        crop.set(420.0f, 2.0f, dt);
        feather.set(1500.0f, 0.8f, dt);
        const float rise = share(260.0f, dt), fall = share(16.0f, dt);
        for (int i = 0; i < n; ++i) {
            if (coo.run(dt)) {
                t = 0.0f; len = rng.in(0.5f, 1.15f); hz = rng.in(270.0f, 370.0f); power = rng.in(0.45f, 1.0f);
                coo.left = len + rng.in(0.15f, 2.2f) * (1.5f - d.effort);
            }
            if (flight.run(dt)) { up = 0.0f; beat = 0.0f; flaps = rng.in(0.9f, 1.8f); flight.left = rng.in(6.0f, 26.0f) * (1.6f - d.effort); }
            float s = 0.0f;
            t += dt;
            if (t < len) {
                const float u = t / len, e = saturate(u * 7.0f) * saturate((1.0f - u) * 4.0f) * power;
                roll.step(23.0f * dt);
                voice.step(hz * (0.92f + 0.16f * std::sin(PI * u)) * dt);
                s = e * (0.62f + 0.38f * roll.sine()) * voice.sine();
            }
            if (up < flaps) {
                up += dt;
                beat += dt * (13.0f - 4.5f * up);
                if (beat >= 1.0f) { beat -= 1.0f; clap.hit(rng.in(0.6f, 1.0f) * (1.0f - 0.7f * up / flaps)); }
            }
            const float p = pink.run(rng.white());
            out[i] = 0.24f * s + 0.10f * crop.band(s) + 0.55f * clap.run(rise, fall) * feather.band(p);
        }
    }
};

// ---- water against stone --------------------------------------------------------
// Each small wave: a slap, the run back down, and air caught underneath that comes up
// as bubbles, every one a note rising as it shrinks.
struct Lapping final : Synth {
    Rng    rng;
    Pink   pink;
    Filter slap, wash, deep;
    Swell  hit[2];
    Clock  wave[2], pop;
    struct Bubble { Phase p; float hz = 0, e = 0; } bubble[4];
    int    turn = 0;
    Drift  swell;
    Glide  bed;

    Lapping(int, uint32_t seed) : rng(seed) { wave[0].left = rng.in(0.05f, 0.5f); wave[1].left = rng.in(0.7f, 1.6f); }

    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate, rough = d.effort;
        const float s0 = swell.run(rng, (float)n * dt * 0.35f);
        slap.set(560.0f + 200.0f * s0, 0.8f, dt);
        wash.set(1500.0f + 500.0f * hit[0].v, 0.6f, dt);
        deep.set(210.0f, 0.8f, dt);
        bed.aim(0.20f + 0.25f * rough + 0.08f * s0, n);
        const float up0 = share(9.0f, dt), down0 = share(1.1f, dt), up1 = share(4.0f, dt), down1 = share(0.45f, dt);
        const float grow = 1.0f + 2.2f * dt, fade = 1.0f - 13.0f * dt;
        for (int i = 0; i < n; ++i) {
            if (wave[0].run(dt)) { hit[0].hit(rng.in(0.35f, 1.0f) * (0.5f + 0.5f * rough)); wave[0].left = rng.in(0.7f, 2.3f) * (1.4f - 0.7f * rough); pop.left = rng.in(0.08f, 0.3f); }
            if (wave[1].run(dt)) { hit[1].hit(rng.in(0.3f, 0.8f)); wave[1].left = rng.in(1.8f, 4.0f); }
            if (pop.run(dt)) {
                Bubble& b = bubble[turn++ & 3];
                if (b.e < 0.02f) { b.hz = rng.in(380.0f, 1250.0f); b.e = rng.in(0.15f, 0.5f); b.p.p = 0.0f; }
                pop.left = rng.in(0.03f, 0.6f);
            }
            const float w = rng.white(), p = pink.run(w), a = hit[0].run(up0, down0), c = hit[1].run(up1, down1);
            float s = a * (0.9f * slap.band(p) + 0.8f * deep.low(p)) + 0.55f * (c + bed.run()) * wash.band(p);
            for (Bubble& b : bubble) {
                if (b.e < 1.0e-4f) continue;
                b.hz *= grow; b.e *= fade;
                b.p.step(b.hz * dt);
                s += 0.20f * b.e * b.p.sine();
            }
            out[i] = 0.75f * s;
        }
    }
};

// ---- wind in the bridge ---------------------------------------------------------
// Air shed from a round wire sings at a fifth of its speed over the wire's width. The
// suspenders are a few thicknesses, so a gust slides a loose chord up and down.
struct CableWind final : Synth {
    Rng    rng;
    Pink   pink;
    Filter wire[4], rush;
    Drift  gust, own[4];
    Glide  g[4], bed;
    float  tune;

    CableWind(int, uint32_t seed) : rng(seed) { tune = rng.in(0.92f, 1.08f); }

    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate, block = (float)n * dt;
        const float air = d.speed * (1.0f + 0.35f * gust.run(rng, block * 0.4f));
        static constexpr float kWide[4] = { 0.0095f, 0.0068f, 0.0052f, 0.0036f };
        const float blow = saturate(air / 14.0f), hard = blow * std::sqrt(blow);
        for (int k = 0; k < 4; ++k) {
            const float o = own[k].run(rng, block * (0.5f + 0.2f * (float)k));
            wire[k].set(0.2f * std::max(air, 0.8f) / kWide[k] * tune * (1.0f + 0.03f * o), 32.0f, dt);
            g[k].aim(hard * saturate(0.55f + 0.6f * o) / (1.0f + 0.3f * (float)k), n);
        }
        rush.set(260.0f + 26.0f * air, 0.6f, dt);
        bed.aim(hard, n);
        for (int i = 0; i < n; ++i) {
            const float w = rng.white(), p = pink.run(w);
            float s = 0.75f * bed.run() * rush.band(p);
            for (int k = 0; k < 4; ++k) s += 2.6f * g[k].run() * wire[k].band(p);
            out[i] = s;
        }
    }
};

} // namespace

float shipHornLife(int variant) {
    const Blasts& b = blastsOf(variant);
    float t = 1.6f;
    for (int k = 0; k < b.count; ++k) t += b.len[k] + (k ? b.gap : 0.0f);
    return t;
}

Synth* makeShore(void* room, CityVoiceKind k, int variant, uint32_t seed) {
    switch (k) {
    case CityVoiceKind::ShipHorn:   return put<ShipHorn>(room, variant, seed);
    case CityVoiceKind::ShipEngine: return put<ShipEngine>(room, variant, seed);
    case CityVoiceKind::BuoyBell:   return put<BuoyBell>(room, variant, seed);
    case CityVoiceKind::Gulls:      return put<Gulls>(room, variant, seed);
    case CityVoiceKind::Pigeons:    return put<Pigeons>(room, variant, seed);
    case CityVoiceKind::Lapping:    return put<Lapping>(room, variant, seed);
    case CityVoiceKind::CableWind:  return put<CableWind>(room, variant, seed);
    default:                        return nullptr;
    }
}

} // namespace cityvoice
} // namespace pm
