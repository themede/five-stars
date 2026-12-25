// CityVoicesRail.cpp - trains. A six-car train is sixty-odd tonnes a car on steel
// wheels over jointed rail: every axle strikes every joint, and on the viaduct the
// whole street underneath is the soundbox.
#include "CityVoicesKit.h"

namespace pm {
namespace cityvoice {
namespace {

// Where the axles of a car are along the 15.6 m from one car to the next: two under
// each end. Heard from one spot they pass as da-dum, da-dum ... da-dum, da-dum.
constexpr float kPitch = 15.6f;
constexpr float kAxle[4] = { 1.45f, 3.55f, 12.05f, 14.15f };

struct Axles {
    float at = 0.0f;
    int   next = 0;
    // True on the sample an axle meets the joint.
    bool run(float metres) {
        at += metres;
        if (at < kAxle[next]) return false;
        if (++next == 4) { next = 0; at -= kPitch; }
        return true;
    }
};

// ---- wheels on rail -------------------------------------------------------------
struct Roll final : Synth {
    Rng    rng;
    Axles  axles;
    Mode   rail[4];
    Blow   blow;
    Swell  grit;
    Pink   pink;
    Filter roar, sing;
    Pole   body;
    Drift  sway;
    Glide  loud;
    float  other = -1.0f;              // the joint of the far rail, a little later
    bool   under;

    Roll(int variant, uint32_t seed) : rng(seed), under(variant == 1) { axles.at = rng.in(0.0f, 1.4f); }

    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate, v = d.speed, block = (float)n * dt;
        static constexpr float kHz[4] = { 78.0f, 186.0f, 437.0f, 1130.0f }, kRing[4] = { 0.16f, 0.13f, 0.10f, 0.07f };
        for (int i = 0; i < 4; ++i) rail[i].set(kHz[i] * (under ? 0.86f : 1.0f), kRing[i] * (under ? 1.5f : 1.0f), dt);
        const float swing = sway.run(rng, block * 0.7f);
        roar.set(170.0f + 14.0f * v + 30.0f * swing, 0.7f, dt);
        sing.set(900.0f + 55.0f * v, 1.6f, dt);
        const float fast = saturate(v / 13.0f);
        loud.aim(std::pow(fast, 1.3f) * (1.0f + 0.2f * swing), n);
        const float soft = share(900.0f, dt), hard = 0.35f + 0.65f * fast;
        const float up = share(900.0f, dt), down = share(9.0f, dt), low = share(130.0f, dt);
        for (int i = 0; i < n; ++i) {
            if (axles.run(v * dt)) {
                const float p = hard * rng.in(0.75f, 1.1f);
                blow.hit(p);
                grit.hit(0.5f * p);
                other = rng.in(0.10f, 0.22f) / std::max(v, 1.0f) * 6.0f;
            }
            if (other > 0.0f && (other -= dt) <= 0.0f) blow.hit(0.35f * hard);
            const float b = blow.run(soft), w = rng.white(), p = pink.run(w), g = loud.run();
            const float ring = 0.62f * rail[0].run(b) + 0.42f * rail[1].run(b) + 0.24f * rail[2].run(b) + 0.09f * rail[3].run(b);
            out[i] = 0.85f * ring + g * (0.62f * roar.band(p) + 0.22f * sing.band(w) + 0.45f * body.low(p, low)) + 0.30f * grit.run(up, down) * p;
        }
    }
};

// ---- the steel over the street --------------------------------------------------
// The girders hum far below the wheels, and every plate that has worked loose since
// it was riveted rattles after the axle that shook it.
struct Viaduct final : Synth {
    Rng    rng;
    Axles  axles;
    Pink   pink;
    Mode   girder[4];
    Filter deep, plate;
    Pole   second;
    Blow   blow;
    Swell  rattle;
    Glide  loud;
    float  detune;

    Viaduct(int, uint32_t seed) : rng(seed) { detune = rng.in(0.92f, 1.08f); axles.at = rng.in(0.0f, 1.4f); }

    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate, v = d.speed;
        static constexpr float kHz[4] = { 34.0f, 47.0f, 63.0f, 92.0f };
        for (int i = 0; i < 4; ++i) girder[i].set(kHz[i] * detune, 0.55f - 0.08f * (float)i, dt);
        deep.set(62.0f + 1.5f * v, 0.8f, dt);
        plate.set(340.0f * detune, 2.5f, dt);
        const float fast = saturate(v / 12.0f);
        loud.aim(fast * std::sqrt(fast), n);
        const float soft = share(260.0f, dt), up = share(300.0f, dt), down = share(5.0f, dt), top = share(240.0f, dt);
        for (int i = 0; i < n; ++i) {
            if (axles.run(v * dt)) { blow.hit((0.3f + 0.7f * fast) * rng.in(0.7f, 1.0f)); rattle.hit(rng.in(0.2f, 0.8f) * fast); }
            const float w = pink.run(rng.white()), b = blow.run(soft), g = loud.run();
            const float hum = girder[0].run(b) + 0.8f * girder[1].run(b) + 0.6f * girder[2].run(b) + 0.35f * girder[3].run(b);
            out[i] = second.low(0.27f * hum + 1.5f * g * deep.low(w), top) + 0.20f * rattle.run(up, down) * plate.band(w);
        }
    }
};

// ---- motors ---------------------------------------------------------------------
// Gears whine in step with the wheels; standing still, the fans and the compressor.
struct Motor final : Synth {
    Rng   rng;
    Phase gear, mesh, fan, pump;
    Pink  pink;
    Pole  soft;
    Filter air;
    Glide whine, idle, chug;
    Drift strain;
    float tone;

    Motor(int variant, uint32_t seed) : rng(seed) { tone = (variant ? 47.0f : 56.0f) * rng.in(0.96f, 1.04f); }

    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate, v = d.speed, s = strain.run(rng, (float)n * dt * 2.0f);
        const float hz = 40.0f + tone * v * (1.0f + 0.004f * s);
        const float moving = saturate(v / 2.0f);
        whine.aim(moving * (0.25f + 0.75f * d.effort) * (1.0f - 0.4f * saturate(v / 26.0f)), n);
        idle.aim(1.0f - 0.7f * moving, n);
        chug.aim(v < 0.3f ? 1.0f : 0.0f, n);
        air.set(420.0f, 0.8f, dt);
        const float cut = share(2600.0f, dt), a = hz * dt, b = hz * 0.327f * dt;
        for (int i = 0; i < n; ++i) {
            gear.step(a); mesh.step(b); fan.step(118.0f * dt); pump.step(8.7f * dt);
            const float p = pink.run(rng.white());
            const float w = sawOf(gear.p, a) * 0.30f + mesh.sine() * 0.55f;
            const float thump = std::max(pump.sine(), 0.0f);
            out[i] = soft.low(whine.run() * w * 0.62f, cut)
                   + idle.run() * (0.10f * fan.sine() + 0.45f * air.band(p)) + chug.run() * thump * thump * 0.34f * (fan.sine() + 2.0f * p) * 0.6f;
        }
    }
};

// ---- brakes ---------------------------------------------------------------------
// Iron on the wheel treads: a rush, with a howl that drops as it slows and lets go
// with a sigh of air at the end. `effort` is the brake.
struct Brake final : Synth {
    Rng    rng;
    Pink   pink;
    Filter rush, howl[3], sigh;
    Drift  waver;
    Glide  press, sing;
    Swell  air;
    float  was = 0.0f;
    float  base;

    Brake(int, uint32_t seed) : rng(seed) { base = rng.in(1750.0f, 2300.0f); }

    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate, v = d.speed, w = waver.run(rng, (float)n * dt * 5.0f);
        rush.set(950.0f + 60.0f * v, 0.8f, dt);
        static constexpr float kPart[3] = { 1.0f, 1.62f, 2.41f };
        for (int i = 0; i < 3; ++i) howl[i].set(base * kPart[i] * (0.86f + 0.010f * v + 0.006f * w), 60.0f, dt);
        sigh.set(3400.0f, 0.7f, dt);
        press.aim(d.effort * saturate(v / 3.0f), n);
        // The howl belongs to the last few metres a second.
        sing.aim(d.effort * smoothstep01(v / 1.2f) * smoothstep01((11.0f - v) / 7.0f) * (0.75f + 0.25f * w), n);
        if (was > 0.4f && v <= 0.4f) air.hit(0.55f);
        was = v;
        const float up = share(60.0f, dt), down = share(0.55f, dt);
        for (int i = 0; i < n; ++i) {
            const float x = rng.white(), s = sing.run();
            const float h = howl[0].band(x) + 0.7f * howl[1].band(x) + 0.35f * howl[2].band(x);
            out[i] = 0.55f * press.run() * rush.band(pink.run(x)) + 1.9f * s * h + 0.40f * air.run(up, down) * sigh.band(x);
        }
    }
};

// ---- flanges in a curve ---------------------------------------------------------
// The wheel sticks to the rail and slips, thousands of times a second, on one of a
// few notes of its own. Which one wins changes as the axles come round.
struct Squeal final : Synth {
    Rng   rng;
    struct Tone { Phase p; Drift slide, grip; Glide g; float hz; } tone[4];
    Pink  pink;
    Filter scrape;
    Glide press;

    Squeal(int, uint32_t seed) : rng(seed) {
        static constexpr float kHz[4] = { 1380.0f, 2140.0f, 3270.0f, 4480.0f };
        for (int i = 0; i < 4; ++i) tone[i].hz = kHz[i] * rng.in(0.94f, 1.06f);
    }
    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate, block = (float)n * dt, on = d.effort * saturate(d.speed / 4.0f);
        float inc[4];
        for (int k = 0; k < 4; ++k) {
            Tone& t = tone[k];
            inc[k] = t.hz * (1.0f + 0.012f * t.slide.run(rng, block * 6.0f)) * dt;
            const float grip = saturate(1.4f * t.grip.run(rng, block * (1.6f + 0.5f * (float)k)));
            t.g.aim(on * grip * grip / (1.0f + 0.45f * (float)k), n);
        }
        press.aim(on, n);
        scrape.set(2600.0f, 1.0f, dt);
        for (int i = 0; i < n; ++i) {
            float s = 0.0f;
            const float rough = pink.run(rng.white());
            for (int k = 0; k < 4; ++k) { tone[k].p.step(inc[k]); s += tone[k].g.run() * tone[k].p.sine(); }
            out[i] = 0.38f * s * (1.0f + 0.5f * rough) + 0.20f * press.run() * scrape.band(rough);
        }
    }
};

// ---- doors ----------------------------------------------------------------------
// The line's own two notes: a fourth up when the doors open, the same fourth down
// before they close. Then the leaves run and meet.
struct Chime final : Synth {
    Rng    rng;
    float  t = 0.0f;
    bool   closing;
    Phase  tone[2], over[2];
    Pink   pink;
    Filter leaf;
    Mode   stop[2];
    Blow   blow;
    bool   met = false;

    Chime(int variant, uint32_t seed) : rng(seed), closing(variant == 1) {}

    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate;
        const float a = midiHz(closing ? 81.0f : 76.0f) * dt, b = midiHz(closing ? 76.0f : 81.0f) * dt;
        const float runAt = closing ? 1.15f : 0.35f, runFor = 1.1f;
        leaf.set(620.0f, 1.2f, dt);
        stop[0].set(96.0f, 0.12f, dt); stop[1].set(410.0f, 0.08f, dt);
        const float soft = share(500.0f, dt);
        for (int i = 0; i < n; ++i) {
            t += dt;
            tone[0].step(a); over[0].step(a * 3.0f); tone[1].step(b); over[1].step(b * 3.0f);
            float s = 0.0f;
            for (int k = 0; k < 2; ++k) {
                const float u = t - 0.02f - 0.42f * (float)k;
                if (u <= 0.0f) continue;
                const float e = saturate(u * 160.0f) * std::exp(-3.6f * u);
                s += e * (tone[k].sine() + 0.16f * over[k].sine() * std::exp(-7.0f * u));
            }
            const float r = t - runAt, running = saturate(r * 14.0f) * saturate((runFor - r) * 14.0f);
            if (!met && r > runFor) { met = true; blow.hit(0.8f); }
            const float hit = blow.run(soft);
            out[i] = 0.42f * s + 0.35f * running * leaf.band(pink.run(rng.white())) + 0.45f * stop[0].run(hit) + 0.20f * stop[1].run(hit);
        }
    }
};

} // namespace

Synth* makeRail(void* room, CityVoiceKind k, int variant, uint32_t seed) {
    switch (k) {
    case CityVoiceKind::TrainRoll:    return put<Roll>(room, variant, seed);
    case CityVoiceKind::TrainViaduct: return put<Viaduct>(room, variant, seed);
    case CityVoiceKind::TrainMotor:   return put<Motor>(room, variant, seed);
    case CityVoiceKind::TrainBrake:   return put<Brake>(room, variant, seed);
    case CityVoiceKind::TrainSqueal:  return put<Squeal>(room, variant, seed);
    case CityVoiceKind::DoorChime:    return put<Chime>(room, variant, seed);
    default:                          return nullptr;
    }
}

} // namespace cityvoice
} // namespace pm
