// CityVoicesRoad.cpp - what goes by on wheels and rubber, and what it says to the
// one in front.
#include "CityVoicesKit.h"

namespace pm {
namespace cityvoice {
namespace {

struct EngineSort {
    int   cylinders;
    float idle, shift;         // rpm: ticking over, and where it changes up
    float low, step;           // rpm per m/s in first; each gear is this much of the last
    int   gears;
    float pipe, rasp;          // the exhaust's own note, Hz, and how much edge it lets through
    float clatter;             // diesel knock
    float uneven;              // how unlike each other its cylinders are
    float weight;              // loudness of engine against tyres
    float tread;               // and of the tyres
};
constexpr EngineSort kEngine[(int)CityEngine::Count] = {
    { 4, 820.0f, 3300.0f, 460.0f, 0.60f, 5, 118.0f, 0.55f, 0.00f, 0.10f, 0.60f, 0.85f },     // Small
    { 4, 760.0f, 2700.0f, 400.0f, 0.62f, 6,  98.0f, 0.45f, 0.03f, 0.12f, 0.70f, 1.00f },     // Cab
    { 8, 640.0f, 2900.0f, 380.0f, 0.60f, 5,  74.0f, 0.75f, 0.00f, 0.42f, 1.15f, 1.05f },     // Eight
    { 4, 780.0f, 2500.0f, 520.0f, 0.60f, 5,  88.0f, 0.50f, 0.55f, 0.20f, 0.95f, 1.10f },     // Van
    { 6, 560.0f, 1650.0f, 430.0f, 0.68f, 8,  56.0f, 0.60f, 0.80f, 0.16f, 1.45f, 1.35f },     // Lorry
    { 6, 600.0f, 1850.0f, 400.0f, 0.58f, 5,  64.0f, 0.42f, 0.55f, 0.14f, 1.30f, 1.45f },     // Bus
    { 8, 950.0f, 5200.0f, 560.0f, 0.70f, 6, 128.0f, 0.95f, 0.00f, 0.08f, 1.10f, 1.10f },     // Sport: many small cylinders, turning fast
    { 1, 300.0f, 9000.0f, 210.0f, 1.00f, 1, 150.0f, 0.10f, 0.00f, 0.00f, 0.03f, 1.05f },     // Electric: the tyres, and hardly anything else
};

// ---- a vehicle: engine and tyres ------------------------------------------------
struct Vehicle final : Synth {
    const EngineSort& e;
    Rng    rng;
    Phase  fire, whistle;
    int    cylinder = 0, gear = 0;
    float  part[8], rpm, note;
    Blow   shot;
    Pole   box, tail;
    Mode   pipe[2];
    Filter mouth, knock, tread, spray;
    Swell  tick;
    Pink   pink;
    Glide  engine, tyre, wet, turbo;
    Drift  hunt;

    Vehicle(int variant, uint32_t seed) : e(kEngine[(variant < 0 ? 0 : variant) % (int)CityEngine::Count]), rng(seed) {
        for (float& p : part) p = 1.0f + e.uneven * rng.white();
        note = rng.in(0.93f, 1.07f);
        rpm = e.idle;
        fire.p = rng.unit();
    }

    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate, v = d.speed, block = (float)n * dt;
        // The gearbox: up when it has run out of breath, down before it labours.
        float ratio = e.low;
        for (int i = 0; i < gear; ++i) ratio *= e.step;
        const float want = v * ratio, limit = e.shift * (0.8f + 0.5f * d.effort);
        if (want > limit && gear + 1 < e.gears) ++gear;
        else if (gear > 0 && want < 0.42f * limit) --gear;
        const float to = std::max(want, e.idle * (1.0f + 0.35f * d.effort * (v < 2.0f ? 1.0f : 0.0f)));
        rpm += (to - rpm) * (1.0f - std::exp(-block * 7.0f));
        const float turn = rpm * (1.0f + 0.012f * hunt.run(rng, block * 3.0f)) * note;
        const float firing = turn / 60.0f * 0.5f * (float)e.cylinders;
        const float rev = saturate((rpm - e.idle) / (e.shift - e.idle));

        engine.aim(e.weight * (0.34f + 0.30f * rev + 0.62f * d.effort), n);
        const float roll = std::pow(v / 15.0f, 1.35f);
        tyre.aim(e.tread * std::min(roll, 1.5f), n);
        wet.aim(d.wet * std::min(v * v / 170.0f, 1.1f), n);
        turbo.aim(e.clatter > 0.4f ? 0.05f * rev * d.effort : 0.0f, n);

        for (int i = 0; i < 2; ++i) pipe[i].set(e.pipe * (i ? 2.7f : 1.0f), i ? 0.03f : 0.06f, dt);
        mouth.set(240.0f + 1500.0f * e.rasp * (0.25f + 0.75f * d.effort) + 0.6f * firing, 0.7f, dt);
        knock.set(2100.0f, 1.3f, dt);
        tread.set(620.0f + 24.0f * v, 0.65f, dt);
        spray.set(3800.0f, 0.6f, dt);
        const float soft = share(260.0f + 900.0f * e.rasp, dt), up = share(2500.0f, dt), down = share(70.0f, dt);
        const float low = share(95.0f, dt), dc = share(24.0f, dt), sing = (1500.0f + 2.2f * rpm) * dt;
        for (int i = 0; i < n; ++i) {
            if (fire.step(firing * dt)) {
                if (++cylinder >= e.cylinders) cylinder = 0;
                shot.hit(part[cylinder] * rng.in(0.93f, 1.07f));
                tick.hit(e.clatter * rng.in(0.5f, 1.0f));
            }
            whistle.step(sing);
            const float w = rng.white(), p = pink.run(w), b = shot.run(soft);
            const float pulse = shot.v - tail.low(shot.v, dc);
            const float bark = mouth.low(1.5f * pulse + 0.40f * pipe[0].run(b) + 0.22f * pipe[1].run(b) + 0.05f * p);
            const float t = tyre.run();
            out[i] = 0.70f * engine.run() * (bark + 0.30f * tick.run(up, down) * knock.band(w)) + turbo.run() * whistle.sine()
                   + t * (0.62f * tread.band(p) + 0.55f * box.low(p, low)) + 0.24f * wet.run() * spray.high(w);
        }
    }
};

// ---- the city's own hum ---------------------------------------------------------
// Everything too far off to be anything: thousands of tyres behind a hundred walls,
// and under them engines whose notes no longer have an owner.
struct Wash final : Synth {
    Rng    rng;
    Pink   pink;
    Filter low, mid, hiss;
    Phase  hum[3];
    Drift  heave[3], breath, stray[3];
    Glide  a, b, c, h[3];

    Wash(int, uint32_t seed) : rng(seed) {}

    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate, block = (float)n * dt, busy = d.effort;
        const float g = breath.run(rng, block * 0.23f);
        low.set(120.0f + 25.0f * heave[0].run(rng, block * 0.3f), 0.6f, dt);
        mid.set(430.0f + 260.0f * busy + 90.0f * heave[1].run(rng, block * 0.4f), 0.55f, dt);
        hiss.set(3000.0f, 0.6f, dt);
        a.aim(0.9f * (0.35f + 0.65f * busy), n);
        b.aim(busy * (0.62f + 0.16f * g), n);
        c.aim(d.wet * busy * (0.16f + 0.05f * heave[2].run(rng, block * 0.5f)), n);
        float inc[3];
        for (int k = 0; k < 3; ++k) {
            inc[k] = (54.0f + 23.0f * (float)k + 9.0f * stray[k].run(rng, block * 0.17f)) * dt;
            h[k].aim(0.05f * busy * (0.5f + 0.5f * stray[k].from), n);
        }
        for (int i = 0; i < n; ++i) {
            const float w = rng.white(), p = pink.run(w);
            float s = a.run() * low.low(p) - b.run() * mid.band(p) + c.run() * hiss.band(w);
            for (int k = 0; k < 3; ++k) { hum[k].step(inc[k]); s += h[k].run() * hum[k].sine(); }
            out[i] = 0.75f * s;
        }
    }
};

// ---- horns ----------------------------------------------------------------------
// What is said with it: on, off, on, off ... seconds. The first four are manners, the
// rest are New York.
struct Phrase { float part[8]; };
constexpr Phrase kPhrase[7] = {
    { { 0.13f } }, { { 0.12f, 0.11f, 0.14f } }, { { 0.42f } }, { { 0.14f, 0.10f, 0.55f } },
    { { 1.35f } }, { { 0.22f, 0.12f, 0.24f, 0.12f, 0.95f } }, { { 0.60f, 0.16f, 0.62f, 0.14f, 1.70f } } };
constexpr float kHornTail = 0.25f;
const Phrase& phraseOf(uint32_t seed) { return kPhrase[(seed >> 3) % 7u]; }

struct Horn final : Synth {
    struct Sort { int reeds; float hz[3]; float bright, hard, attack; };
    const Sort& s;
    const Phrase& say;
    Rng    rng;
    Phase  reed[3];
    Filter cone, throat;
    Pole   dc;
    float  t = 0.0f, until = 0.0f, press = 0.0f, tune;
    int    at = 0;
    bool   on = true;

    static const Sort& sort(int v) {
        static constexpr Sort kSort[(int)CityHorn::Count] = {
            { 1, { 466.0f, 0, 0 },              2700.0f, 0.22f, 90.0f },
            { 2, { 415.0f, 519.0f, 0 },         2300.0f, 0.28f, 80.0f },
            { 2, { 311.0f, 392.0f, 0 },         1900.0f, 0.30f, 70.0f },
            { 3, { 233.0f, 294.0f, 349.0f },    1300.0f, 0.38f, 28.0f } };
        return kSort[(v < 0 ? 0 : v) % (int)CityHorn::Count];
    }
    Horn(int variant, uint32_t seed) : s(sort(variant)), say(phraseOf(seed)), rng(seed) {
        tune = rng.in(0.96f, 1.04f);
        until = say.part[0];
    }
    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate;
        cone.set(s.bright, 1.1f, dt);
        throat.set(5200.0f, 0.7f, dt);
        const float up = share(s.attack / 6.0f, dt), down = share(14.0f, dt), low = share(120.0f, dt);
        for (int i = 0; i < n; ++i) {
            t += dt;
            if (t >= until) {
                on = !on;
                ++at;
                if (at < 8 && say.part[at] > 0.0f) until += say.part[at];
                else { on = false; until = 1.0e9f; }
            }
            press += ((on ? 1.0f : 0.0f) - press) * (on ? up : down);
            // The diaphragm comes up to its note as the current does.
            const float bend = (0.94f + 0.06f * press) * tune * dt;
            float x = 0.0f;
            for (int k = 0; k < s.reeds; ++k) {
                const float inc = s.hz[k] * bend;
                reed[k].step(inc);
                x += pulseOf(reed[k].p, inc, s.hard);
            }
            x *= press / (0.7f + 0.55f * (float)s.reeds);
            const float y = throat.low(0.55f * x + 1.3f * cone.band(x));
            out[i] = 0.30f * (y - dc.low(y, low));
        }
    }
};

// ---- air ------------------------------------------------------------------------
// Variant 0: the parking brake let go, one great sneeze. 1: a bus opening its doors,
// two short ones and the leaves folding.
struct AirBrake final : Synth {
    Rng    rng;
    bool   doors;
    float  t = 0.0f;
    int    puff = 0;
    Swell  air;
    Filter jet, chest;
    Mode   valve;
    Blow   knock;

    AirBrake(int variant, uint32_t seed) : rng(seed), doors(variant == 1) {}

    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate;
        const float open = air.v;                            // the pitch of the jet falls with the pressure
        jet.set(2100.0f + 3200.0f * open, 0.8f, dt);
        chest.set(480.0f, 0.9f, dt);
        valve.set(310.0f, 0.09f, dt);
        const float up = share(110.0f, dt), down = share(doors ? 2.2f : 0.85f, dt), soft = share(700.0f, dt);
        for (int i = 0; i < n; ++i) {
            const float at = doors ? 0.42f * (float)puff : 0.03f + 1.05f * (float)puff;
            if (puff < 2 && t >= at) { air.hit(puff ? 0.45f : 1.0f); knock.hit(0.4f); ++puff; }
            t += dt;
            const float w = rng.white(), g = air.run(up, down);
            out[i] = g * (0.62f * jet.band(w) + 0.5f * chest.band(w)) + 0.4f * valve.run(knock.run(soft));
        }
    }
};

// ---- reversing ------------------------------------------------------------------
struct Beep final : Synth {
    Phase  tone;
    Filter shell;
    float  t = 0.0f, g = 0.0f, hz;
    Beep(int variant, uint32_t seed) { Rng r(seed); hz = (variant ? 1180.0f : 1040.0f) * r.in(0.95f, 1.05f); }
    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate, k = share(60.0f, dt), inc = hz * dt;
        shell.set(1.4f * hz, 1.0f, dt);
        for (int i = 0; i < n; ++i) {
            if ((t += dt) >= 1.0f) t -= 1.0f;
            g += ((t < 0.5f ? 1.0f : 0.0f) - g) * k;
            tone.step(inc);
            out[i] = 0.30f * g * shell.low(pulseOf(tone.p, inc, 0.5f));
        }
    }
};

// ---- sirens ---------------------------------------------------------------------
// One oscillator whose pitch is chased up and down. Changing the mode bends the note
// from where it is, as the switch on the dashboard does.
struct Siren final : Synth {
    Phase  cycle, tone;
    Filter cone, bell;
    float  hz = 520.0f, g = 0.0f;
    Siren(int, uint32_t seed) { Rng r(seed); cycle.p = r.unit(); }

    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate;
        const float rate = d.mode == 1 ? 3.1f : d.mode == 2 ? 0.95f : 0.19f, chase = share(d.mode == 2 ? 14.0f : 9.0f, dt);
        cone.set(1500.0f, 0.9f, dt);
        bell.set(4200.0f, 0.7f, dt);
        const float on = share(4.0f, dt);
        for (int i = 0; i < n; ++i) {
            cycle.step(rate * dt);
            // Up quickly, down slowly: a motor gaining and losing its speed.
            const float p = cycle.p, u = p < 0.35f ? p / 0.35f : 1.0f - (p - 0.35f) / 0.65f;
            const float want = d.mode == 2 ? (p < 0.5f ? 640.0f : 860.0f) : 590.0f + 830.0f * u * (2.0f - u);
            hz += (want - hz) * chase;
            g += (1.0f - g) * on;
            const float inc = hz * dt;
            tone.step(inc);
            const float x = pulseOf(tone.p, inc, 0.42f);
            out[i] = 0.24f * g * bell.low(0.5f * x + cone.band(x));
        }
    }
};

} // namespace

float hornLife(int, uint32_t seed) {
    float t = kHornTail;
    for (float p : phraseOf(seed).part) t += p;
    return t;
}

Synth* makeRoad(void* room, CityVoiceKind k, int variant, uint32_t seed) {
    switch (k) {
    case CityVoiceKind::Vehicle:     return put<Vehicle>(room, variant, seed);
    case CityVoiceKind::TrafficWash: return put<Wash>(room, variant, seed);
    case CityVoiceKind::Horn:        return put<Horn>(room, variant, seed);
    case CityVoiceKind::AirBrake:    return put<AirBrake>(room, variant, seed);
    case CityVoiceKind::ReverseBeep: return put<Beep>(room, variant, seed);
    case CityVoiceKind::Siren:       return put<Siren>(room, variant, seed);
    default:                         return nullptr;
    }
}

} // namespace cityvoice
} // namespace pm
