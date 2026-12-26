#include "Output.h"
#include "EngineVoice.h"
#include <cmath>
#include <cstring>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <xaudio2.h>

namespace pm {
namespace {

float white(uint32_t& rng) {
    rng = rng * 1664525u + 1013904223u;
    return (float)((rng >> 8) & 0xFFFFFF) / 8388608.0f - 1.0f;
}

float sine01(float ph) {
    return std::sin(ph * TWO_PI);
}

// Cheap 3-pole pink-ish. Real pink is overkill; this is what rain and wind
// need so they are not a white hiss sitting on top of everything.
float pinkOf(AudioVoiceDSP& d, float w) {
    d.pink0 += (w - d.pink0) * 0.012f;
    d.pink1 += (w - d.pink1) * 0.055f;
    d.pink2 += (w - d.pink2) * 0.22f;
    return d.pink0 * 0.50f + d.pink1 * 0.32f + d.pink2 * 0.18f;
}

// Ringing 2-pole. Metal, wood and the body of a gun live here.
float modeTick(float& y1, float& y2, float x, float freq, float decay, float dt) {
    freq = clampf(freq, 20.0f, 8000.0f);
    const float w = TWO_PI * freq;
    const float r = std::exp(-decay * dt);
    const float b = 2.0f * r * std::cos(w * dt);
    const float y = b * y1 - r * r * y2 + x;
    y2 = y1;
    y1 = clampf(y, -6.0f, 6.0f);
    return y1;
}

void onePole(float& s, float x, float cut) {
    s += (x - s) * saturate(cut);
}

void panGain(float pan, float& gL, float& gR) {
    const float a = (clampf(pan, -1.0f, 1.0f) + 1.0f) * (0.25f * PI);
    gL = std::cos(a);
    gR = std::sin(a);
}

// Envelope used when the mix handed us peak amp and a lifetime. Attack is
// a few milliseconds so a foot is a plant, not a square gate.
float envOne(float t, float life, float atk) {
    if (t < 0.0f || life < 1.0e-4f) return 0.0f;
    if (t >= life) return 0.0f;
    const float a = t < atk ? (t / std::max(atk, 1.0e-5f)) : 1.0f;
    const float u = 1.0f - t / life;
    return a * u * u;
}

struct Stereo { float l = 0, r = 0; };

Stereo widen(float mono, float side, float pan) {
    float gL, gR;
    panGain(pan, gL, gR);
    Stereo o;
    o.l = (mono - side) * gL;
    o.r = (mono + side) * gR;
    return o;
}

Stereo footSample(const MixVoice& v, AudioVoiceDSP& d, float t, float dt) {
    const float env = envOne(t, v.life, 0.0025f);
    if (env < 1.0e-5f && t > 0.02f) return Stereo();

    const float w = white(d.rng);
    const float pk = pinkOf(d, w);
    const float heel = (t < 0.006f) ? (1.0f - t / 0.006f) : 0.0f;
    const float drive = 0.45f + 0.55f * saturate(v.drive);
    const Surface s = v.surface;

    float bodyHz = 140.0f;
    float ringHz = std::max(v.tone, 80.0f);
    float ringDec = 18.0f;
    float grit = 0.35f;
    float click = 0.55f;
    float thud = 0.70f;

    switch (s) {
    case Surface::Concrete:
        bodyHz = 165.0f; ringHz = 2100.0f; ringDec = 28.0f;
        grit = 0.18f; click = 0.95f; thud = 0.85f;
        break;
    case Surface::Stone:
        bodyHz = 150.0f; ringHz = 1400.0f; ringDec = 22.0f;
        grit = 0.28f; click = 0.70f; thud = 0.80f;
        break;
    case Surface::Dirt:
        bodyHz = 95.0f;  ringHz = 380.0f;  ringDec = 14.0f;
        grit = 0.72f; click = 0.22f; thud = 0.95f;
        break;
    case Surface::Grass:
        bodyHz = 70.0f;  ringHz = 240.0f;  ringDec = 20.0f;
        grit = 0.90f; click = 0.08f; thud = 0.28f;
        break;
    case Surface::Sand:
        bodyHz = 60.0f;  ringHz = 210.0f;  ringDec = 24.0f;
        grit = 1.00f; click = 0.04f; thud = 0.18f;
        break;
    case Surface::Wood:
        bodyHz = 190.0f; ringHz = 520.0f;  ringDec = 11.0f;
        grit = 0.32f; click = 0.40f; thud = 0.75f;
        break;
    case Surface::Metal:
    case Surface::ThinMetal:
        bodyHz = 220.0f; ringHz = std::max(v.tone, 1200.0f);
        ringDec = (s == Surface::ThinMetal) ? 8.0f : 5.5f;
        grit = 0.12f; click = 0.85f; thud = 0.55f;
        break;
    case Surface::Glass:
        bodyHz = 280.0f; ringHz = 2400.0f; ringDec = 9.0f;
        grit = 0.10f; click = 1.00f; thud = 0.30f;
        break;
    case Surface::Water:
        bodyHz = 90.0f;  ringHz = 180.0f;  ringDec = 16.0f;
        grit = 0.95f; click = 0.10f; thud = 0.40f;
        break;
    case Surface::Foliage:
        bodyHz = 65.0f;  ringHz = 260.0f;  ringDec = 20.0f;
        grit = 0.92f; click = 0.06f; thud = 0.22f;
        break;
    default:
        bodyHz = 110.0f; ringHz = 420.0f;  ringDec = 16.0f;
        grit = 0.55f; click = 0.35f; thud = 0.70f;
        break;
    }

    // One short kick, then the modes ring on their own. Feeding them for
    // the whole heel made a high-Q metal ring climb until the limiter ate
    // every surface equally.
    const float kick = (t < dt * 1.8f) ? drive * (2.4f + 0.4f * w) : 0.0f;
    const float body = modeTick(d.y1, d.y2, kick * thud, bodyHz, 14.0f, dt);
    const float ring = modeTick(d.z1, d.z2, kick * click * 0.45f, ringHz, ringDec, dt);

    onePole(d.lp, pk, 0.18f);
    onePole(d.hp, pk - d.lp, 0.35f);
    float tex = d.hp * grit + d.lp * grit * 0.45f;
    if (s == Surface::Water || v.air > 0.5f) {
        // Splash: grit falls in pitch as the droplet opens.
        const float sweep = lerpf(1800.0f, 280.0f, saturate(t / std::max(v.life, 0.05f)));
        const float f = saturate(sweep / 8000.0f);
        onePole(d.lp2, pk, f);
        tex = (pk - d.lp2) * 0.55f + d.lp2 * 0.35f;
    }
    tex *= env * (0.35f + 0.65f * grit);

    const float clickN = heel * click * (w * 0.65f + (w - d.lp) * 0.55f) * v.bright;
    float mono = (body * 0.70f + ring * 0.45f + tex + clickN * 0.55f) * env * drive;
    mono *= 0.36f;
    return widen(mono, d.hp * grit * env * 0.08f, v.pan);
}

Stereo gunSample(const MixVoice& v, AudioVoiceDSP& d, float t, float dt) {
    if (t < 0.0f || t > v.life + 0.05f) return Stereo();
    const float w = white(d.rng);
    const float weight = saturate(v.drive);
    const float crackT = lerpf(0.0045f, 0.0070f, weight);
    const float bodyT  = lerpf(0.040f, 0.085f, weight);
    const float tailT  = lerpf(0.11f, 0.22f, weight);

    const float crack = std::exp(-t / crackT);
    const float body  = std::exp(-t / bodyT);
    const float tail  = std::exp(-t / tailT);

    onePole(d.lp, w, 0.08f);
    const float hp = w - d.lp;
    const float boomHz = std::max(v.tone, 55.0f);
    d.ph = wrap01(d.ph + boomHz * dt);
    const float boom = sine01(d.ph) * body * (0.55f + 0.45f * weight);
    const float snap = hp * crack * (1.15f - 0.35f * weight) * (0.55f + 0.45f * v.bright);
    const float room = pinkOf(d, w) * tail * 0.22f;
    // A heavier gun has more chest; a pistol is almost all snap.
    float mono = snap * 0.70f + boom * 0.48f + d.lp * body * 0.35f + room;
    mono *= 1.45f;
    return widen(mono, hp * crack * 0.06f, v.pan);
}

Stereo impactSample(const MixVoice& v, AudioVoiceDSP& d, float t, float dt) {
    const float env = envOne(t, v.life, 0.0015f);
    if (env < 1.0e-5f && t > 0.03f) return Stereo();
    const float w = white(d.rng);
    const float punch = saturate(v.drive);
    const float x = (t < 0.0015f) ? (0.9f + 0.1f * w) * (0.7f + 0.6f * punch) : 0.0f;
    const float boom = modeTick(d.y1, d.y2, x * (0.6f + 0.8f * punch),
                                std::max(v.tone, 40.0f), 9.0f, dt);
    const float mid  = modeTick(d.z1, d.z2, x * 0.25f, 340.0f + punch * 180.0f, 16.0f, dt);
    onePole(d.lp, w, 0.10f);
    const float crunch = (w - d.lp) * env * (0.25f + 0.35f * punch);
    float mono = (boom * 0.70f + mid * 0.28f + crunch) * env;
    mono *= 0.85f;
    return widen(mono, crunch * 0.10f, v.pan);
}

Stereo thunderSample(const MixVoice& v, AudioVoiceDSP& d, float t, float dt) {
    if (t < 0.0f || t > v.life) return Stereo();
    const float atk = 0.070f;
    const float a = t < atk ? (t / atk) : 1.0f;
    const float tail = 1.0f - saturate(t / v.life);
    const float env = a * tail * tail;
    const float w = white(d.rng);
    const float br = pinkOf(d, w);
    // Rumble sits well below speech. A slow wander keeps it from being a
    // fixed oscillator, which is what made the old clap a tone.
    d.slow += (white(d.rng) - d.slow) * 0.0009f;
    onePole(d.lp, br + d.slow * 0.4f, 0.018f);
    onePole(d.lp2, d.lp, 0.012f);
    float crackle = 0.0f;
    if (t < 0.22f && white(d.rng) > 0.992f)
        d.pulse = 1.0f;
    d.pulse *= std::exp(-dt / 0.012f);
    crackle = d.pulse * (w - d.lp) * 0.55f;
    float mono = (d.lp2 * 1.35f + d.lp * 0.45f + crackle) * env;
    mono *= 1.10f;
    const float side = (br - d.lp) * env * 0.08f;
    return widen(mono, side, v.pan);
}

Stereo engineLoop(const MixVoice& v, AudioVoiceDSP& d, const AudioMix& mix, float dt) {
    float rpm = mix.engineRpm();
    if (rpm < 40.0f) rpm = v.tone > 40.0f ? v.tone : 0.0f;
    if (mix.engineCrank()) {
        // Starter: irregular mechanical clicks plus a low grind, no combustion.
        d.ph = wrap01(d.ph + 11.0f * dt * (0.92f + 0.16f * pinkOf(d, white(d.rng))));
        const float prev = d.pulse;
        d.pulse = d.ph;
        float tick = 0.0f;
        if (d.pulse < prev) tick = 0.9f + 0.2f * white(d.rng);
        d.lp += (tick - d.lp) * 0.18f;
        onePole(d.lp2, white(d.rng), 0.04f);
        const float mono = d.lp * 0.55f + d.lp2 * 0.22f + sine01(d.ph) * 0.08f;
        return widen(mono * 0.70f, 0.0f, v.pan);
    }
    if (rpm < 80.0f) return Stereo();

    const float load = saturate(mix.engineLoad() > 0.0f ? mix.engineLoad() : v.drive);
    const float boost = saturate(mix.engineBoost() > 0.0f ? mix.engineBoost() : v.air);
    const float rpmN = saturate((rpm - 800.0f) / 6200.0f);
    const float revHz = rpm / 60.0f;
    const float fireHz = revHz * 2.0f;          // I4 four-stroke
    // Idle is lumpy. A limiter drops pulses, which is the fuel cut.
    d.slow += (white(d.rng) - d.slow) * 0.004f;
    const float jitter = (0.014f + (1.0f - rpmN) * 0.050f) * d.slow;
    const float prev = d.ph;
    d.ph = wrap01(d.ph + fireHz * (1.0f + jitter) * dt);
    if (d.ph < prev) {
        bool skip = mix.engineLimit() && white(d.rng) > 0.35f;
        d.pulse = skip ? 0.0f : (0.50f + 0.50f * load);
        d.pulse *= 0.85f + 0.15f * white(d.rng);
    }
    const float pDecay = lerpf(0.011f, 0.0055f, rpmN);
    d.pulse *= std::exp(-dt / pDecay);

    d.ph2 = wrap01(d.ph2 + revHz * dt);
    d.ph3 = wrap01(d.ph3 + (3500.0f + boost * 4800.0f) * dt);

    // Exhaust: the pulse through a darkening low-pass, plus the first two
    // orders so it reads as a motor and not as a click track.
    const float orders = sine01(d.ph) * (0.22f + 0.28f * load)
                       + sine01(wrap01(d.ph * 2.0f)) * (0.10f + 0.16f * load)
                       + sine01(d.ph2) * 0.08f;
    const float raw = d.pulse * (0.90f + 0.25f * load) + orders;
    const float cut = 0.028f + rpmN * 0.055f + load * 0.030f;
    onePole(d.lp, raw, cut);
    onePole(d.lp2, d.lp, cut * 0.65f);

    const float raspN = pinkOf(d, white(d.rng));
    onePole(d.hp, raspN, 0.12f);
    const float rasp = (raspN - d.hp) * load * 0.18f;

    const float whistle = sine01(d.ph3) * boost * 0.065f;
    onePole(d.hpB, white(d.rng), 0.20f);
    const float hiss = (white(d.rng) - d.hpB) * boost * 0.045f;

    float mono = d.lp2 * 0.95f + rasp + whistle + hiss;
    // Cycle-to-cycle grit so a high rpm is a motor, not a clean oscillator.
    mono += d.pulse * 0.12f + (raspN - d.hp) * (0.04f + 0.07f * load);
    mono *= 0.68f;
    return widen(mono, rasp * 0.15f, v.pan);
}

Stereo engineShot(const MixVoice& v, AudioVoiceDSP& d, float t, float dt) {
    const float env = envOne(t, v.life, 0.0010f);
    if (env < 1.0e-5f) return Stereo();
    const float w = white(d.rng);
    if (v.air > 0.5f || v.tone > 800.0f) {
        // Dump valve: air hiss, slight downward sweep, no bang.
        const float fc = lerpf(0.35f, 0.12f, saturate(t / std::max(v.life, 0.05f)));
        onePole(d.lp, w, fc);
        const float hiss = (w - d.lp) * env;
        return widen(hiss * 0.70f, hiss * 0.08f, v.pan);
    }
    // Backfire: a short exhaust pop.
    const float x = (t < 0.0015f) ? 1.1f : 0.0f;
    const float boom = modeTick(d.y1, d.y2, x, 70.0f, 12.0f, dt);
    onePole(d.lp, w, 0.10f);
    const float snap = (w - d.lp) * env * 0.45f;
    return widen((boom * 0.80f + snap) * env, snap * 0.06f, v.pan);
}

Stereo windSample(const MixVoice& v, AudioVoiceDSP& d, float dt) {
    (void)dt;
    const float w1 = white(d.rng);
    const float w2 = white(d.rng);
    const float p = pinkOf(d, w1);
    // Gusts: a very slow wander on the amplitude, not a 90 Hz tone.
    d.slow += (white(d.rng) - d.slow) * 0.0004f;
    d.slow2 += (d.slow - d.slow2) * 0.0008f;
    const float gust = 0.70f + 0.30f * d.slow2;
    onePole(d.lp, p, 0.08f);
    onePole(d.hp, p - d.lp * 0.4f, 0.03f);
    onePole(d.lpB, w2, 0.07f);
    const float air = (d.hp * 0.65f + d.lp * 0.35f) * gust;
    const float side = (w2 - d.lpB) * 0.12f * gust;
    return widen(air * 0.72f, side, v.pan);
}

// Rain is thousands of small hits, and what they fall on is most of the sound.
// Four beds share one stream of drops: the hush of an open street, the dull
// drumming of a roof over the ear, thin steel in a car, and the plink of a
// bubble closing in standing water.
Stereo rainSample(const MixVoice& v, AudioVoiceDSP& d, const AudioMix& mix, float dt) {
    const RainHeard& on = mix.rainOn();
    const float in = std::max(on.roof, on.car);         // how far under cover
    const float w = white(d.rng);
    const float p = pinkOf(d, w);
    // Bed: high-passed hush, no pitched oscillator. The old 2.4 kHz saw
    // is why rain whistled.
    onePole(d.lp, p, 0.22f);
    const float open = p - d.lp * 0.55f;
    // Under cover the street comes in through the walls: only its low part.
    onePole(d.lpB, p, 0.045f);
    const float hush = lerpf(open, d.lpB * 1.5f, in * 0.85f) * (1.0f - on.drip * 0.8f);

    d.drop -= dt;
    if (d.drop <= 0.0f) {
        // Poisson-ish droplets. Heavier rain (louder loop) ticks more.
        const float rate = (18.0f + saturate(v.amp * 3.0f) * 70.0f) * lerpf(1.0f, 0.10f, on.drip);
        const float u = std::max(white(d.rng) * 0.5f + 0.5f, 1.0e-3f);
        d.drop = -std::log(u) / rate;
        d.pulse = 0.55f + 0.45f * (white(d.rng) * 0.5f + 0.5f);
        const float pick = white(d.rng) * 0.5f + 0.5f;
        if (pick < on.puddle * 0.45f) {
            // A drop that traps a bubble: a short falling chirp, 1 to 3 kHz.
            d.slow = 1000.0f + 2000.0f * (white(d.rng) * 0.5f + 0.5f);
            d.slow2 = 0.45f + 0.55f * (white(d.rng) * 0.5f + 0.5f);
        }
        if (in > 0.05f) d.hpB = d.pulse;                // and it beats on the roof
    }
    d.pulse *= std::exp(-dt / 0.012f);
    d.slow2 *= std::exp(-dt / 0.014f);
    d.ph = wrap01(d.ph + d.slow * dt);
    const float tick = d.pulse * (w - d.lp) * (1.0f - in * 0.8f);
    const float plink = sine01(d.ph) * d.slow2 * 0.30f * (1.0f - in * 0.7f);

    // The skin of the roof: timber and tar answer low, a car's higher and drier.
    float drum = 0.0f;
    if (in > 0.01f) {
        const float hz = lerpf(130.0f, 420.0f, on.car);
        drum = modeTick(d.y1, d.y2, d.hpB * 0.16f, hz, 95.0f, dt)
             + modeTick(d.z1, d.z2, d.hpB * 0.10f, hz * 2.63f, 140.0f, dt) * 0.7f;
        d.hpB = 0.0f;
        drum = std::tanh(drum) * in * 0.8f;
    }
    const float side = white(d.rng) * hush * 0.18f;
    return widen(hush * 0.42f + tick * 0.55f + plink + drum, side, v.pan);
}

// A splash: the slap of the sole, the sheet tearing, then drops coming down.
Stereo splashSample(const MixVoice& v, AudioVoiceDSP& d, float t, float dt) {
    const float env = envOne(t, v.life, 0.003f);
    if (env < 1.0e-5f) return Stereo();
    const float w = white(d.rng), pk = pinkOf(d, w);
    const float u = saturate(t / std::max(v.life, 0.02f));
    const float x = t < dt * 1.8f ? 0.8f + 0.2f * w : 0.0f;
    const float slap = modeTick(d.y1, d.y2, x * v.drive, 95.0f, 26.0f, dt);
    // The band falls as the film opens.
    onePole(d.lp, w, saturate(lerpf(v.tone * 3.2f, v.tone * 0.9f, u) / 7000.0f));
    onePole(d.lp2, d.lp, 0.030f);
    const float sheet = (d.lp - d.lp2) * (0.55f + 0.45f * v.bright);
    // Patter: single beads, thicker as the big ones land.
    d.drop -= dt;
    if (d.drop <= 0.0f) {
        const float r = std::max(white(d.rng) * 0.5f + 0.5f, 1.0e-3f);
        d.drop = -std::log(r) / (60.0f + 160.0f * v.drive);
        d.pulse = r;
        d.slow = 900.0f + 2200.0f * (white(d.rng) * 0.5f + 0.5f);
    }
    d.pulse *= std::exp(-dt / 0.006f);
    d.ph = wrap01(d.ph + d.slow * dt);
    const float beads = d.pulse * (sine01(d.ph) * 0.35f + (w - d.lp) * 0.25f) * u * 1.6f;
    const float mono = (slap * 0.45f + sheet * 1.15f + beads + pk * 0.10f) * env;
    return widen(mono, sheet * env * 0.14f, v.pan);
}

// A tyre through water: broad band noise whose body moves up with speed.
Stereo hissLoop(const MixVoice& v, AudioVoiceDSP& d, float dt) {
    (void)dt;
    const float w = white(d.rng);
    const float cut = saturate((v.tone > 50.0f ? v.tone : 1200.0f) / 5200.0f);
    onePole(d.lp, w, cut);
    onePole(d.lp2, d.lp, 0.035f);
    d.slow += (white(d.rng) - d.slow) * 0.0025f;
    const float torn = 1.0f + 2.2f * d.slow;            // it never runs even
    const float mono = (d.lp - d.lp2) * torn * 0.75f + d.lp2 * 0.5f;
    return widen(mono, (w - d.lp) * 0.10f, v.pan);
}

Stereo skidSample(const MixVoice& v, AudioVoiceDSP& d, float dt) {
    (void)dt;
    const float w = white(d.rng);
    const float fc = clampf(v.tone > 20.0f ? v.tone : 1200.0f, 400.0f, 2800.0f);
    // State-variable band-pass: tyre scream is a noisy resonance, not a sine.
    const float f = 2.0f * std::sin(PI * saturate(fc / (float)AudioOut::sampleRate()));
    const float q = 0.28f;
    d.hp = w - d.lp - d.bp * q;
    d.bp += d.hp * f;
    d.lp += d.bp * f;
    d.slow += (white(d.rng) - d.slow) * 0.008f;
    const float flutter = 1.0f + d.slow * 0.12f;
    const float mono = d.bp * flutter * 0.55f;
    return widen(mono, d.hp * 0.06f, v.pan);
}

// A car rolling: the tread hums low and broad and wavers with the joints of the road,
// the air is a hush above it that comes in gusts. Through closed glass only the hum
// and the bottom of the hush are left.
Stereo roadSample(const MixVoice& v, AudioVoiceDSP& d, float dt) {
    const float fs = (float)AudioOut::sampleRate();
    auto cut = [&](float hz) { return 1.0f - std::exp(-TWO_PI * hz / fs); };
    (void)dt;
    const float w = white(d.rng), w2 = white(d.rng), in = v.drive;
    onePole(d.lp, w, cut(v.tone * lerpf(1.0f, 0.45f, in)));
    onePole(d.lp2, d.lp, cut(70.0f));
    d.slow += (white(d.rng) - d.slow) * 0.0012f;
    const float tread = (d.lp - d.lp2) * (1.0f + 5.0f * d.slow) * lerpf(2.6f, 3.6f, in);
    onePole(d.lpB, w2, cut(lerpf(2600.0f, 750.0f, in)));
    onePole(d.hpB, d.lpB, cut(320.0f));
    d.slow2 += (white(d.rng) - d.slow2) * 0.0003f;
    const float air = (d.lpB - d.hpB) * (1.0f + 9.0f * d.slow2) * lerpf(1.35f, 2.2f, in);
    return widen(lerpf(tread, air, v.air), air * 0.22f * v.air, v.pan);
}

Stereo voiceSample(const MixVoice& v, AudioVoiceDSP& d,
                   const AudioMix& mix, float t, float dt) {
    Stereo s;
    if (v.loop) {
        switch (v.bus) {
        case MixBus::Engine: s = engineLoop(v, d, mix, dt); break;
        case MixBus::Wind:   s = windSample(v, d, dt); break;
        case MixBus::Rain:   s = rainSample(v, d, mix, dt); break;
        case MixBus::Splash: s = hissLoop(v, d, dt); break;
        case MixBus::Skid:   s = skidSample(v, d, dt); break;
        case MixBus::Road:   s = roadSample(v, d, dt); break;
        default: break;
        }
    } else {
        switch (v.bus) {
        case MixBus::Foot:    s = footSample(v, d, t, dt); break;
        case MixBus::Gun:     s = gunSample(v, d, t, dt); break;
        case MixBus::Impact:  s = impactSample(v, d, t, dt); break;
        case MixBus::Thunder: s = thunderSample(v, d, t, dt); break;
        case MixBus::Engine:  s = engineShot(v, d, t, dt); break;
        case MixBus::Splash:  s = splashSample(v, d, t, dt); break;
        default: break;
        }
    }
    s.l *= v.amp;
    s.r *= v.amp;
    return s;
}

} // namespace

bool AudioOut::init() {
    release();
    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(hr) && hr != RPC_E_CHANGED_MODE) return false;

    hr = XAudio2Create(&m_xa, 0, XAUDIO2_DEFAULT_PROCESSOR);
    if (FAILED(hr) || !m_xa) { m_xa = nullptr; return false; }

    hr = m_xa->CreateMasteringVoice(&m_master);
    if (FAILED(hr) || !m_master) { release(); return false; }

    WAVEFORMATEX fmt = {};
    fmt.wFormatTag = WAVE_FORMAT_PCM;
    fmt.nChannels = 2;
    fmt.nSamplesPerSec = kRate;
    fmt.wBitsPerSample = 16;
    fmt.nBlockAlign = 4;
    fmt.nAvgBytesPerSec = kRate * 4;

    hr = m_xa->CreateSourceVoice(&m_src, &fmt);
    if (FAILED(hr) || !m_src) { release(); return false; }

    m_src->Start(0);
    return true;
}

void AudioOut::release() {
    if (m_src)    { m_src->DestroyVoice();    m_src = nullptr; }
    if (m_master) { m_master->DestroyVoice(); m_master = nullptr; }
    if (m_xa)     { m_xa->Release();          m_xa = nullptr; }
}

void AudioOut::reset() {
    std::memset(m_loop, 0, sizeof(m_loop));
    std::memset(m_shot, 0, sizeof(m_shot));
    for (int i = 0; i < (int)MixBus::Count; ++i) m_loop[i].rng = 0xA11D10u + (uint32_t)i * 97u;
    for (int i = 0; i < 20; ++i) m_shot[i].rng = 0x51ED00u + (uint32_t)i * 131u;
    m_stream = 0.0f;
    m_lpL = m_lpR = 0.0f;
    m_peak = 0.0f;
    m_engGain = m_engPan = 0.0f;
}

namespace {

AudioVoiceDSP* grabLoop(AudioVoiceDSP* loops, MixBus bus) {
    AudioVoiceDSP& d = loops[(int)bus];
    d.live = true;
    if (d.rng == 0) d.rng = 1;
    return &d;
}

AudioVoiceDSP* grabShot(AudioVoiceDSP* shots, int n, uint32_t id, float stream, float age) {
    (void)age;
    if (id == 0) id = 0xFFFFFFFFu;
    for (int i = 0; i < n; ++i) {
        if (shots[i].id == id) {
            shots[i].live = true;
            return &shots[i];
        }
    }
    for (int i = 0; i < n; ++i) {
        if (shots[i].id == 0) {
            shots[i] = AudioVoiceDSP();
            shots[i].id = id;
            shots[i].rng = id * 747796405u + 1u;
            if (shots[i].rng == 0) shots[i].rng = 1;
            // The mix has already aged this voice by a frame. Starting t
            // at that age would skip the heel and the gun crack, which
            // are the whole point of a realistic one-shot.
            shots[i].born = stream;
            shots[i].live = true;
            return &shots[i];
        }
    }
    int worst = 0;
    float oldest = shots[0].born;
    for (int i = 1; i < n; ++i) {
        if (shots[i].born < oldest) { oldest = shots[i].born; worst = i; }
    }
    shots[worst] = AudioVoiceDSP();
    shots[worst].id = id;
    shots[worst].rng = id * 747796405u + 1u;
    if (shots[worst].rng == 0) shots[worst].rng = 1;
    shots[worst].born = stream;
    shots[worst].live = true;
    return &shots[worst];
}

// How loud the player's engine stands in the mix against everything else.
constexpr float kOwnEngine = 2.4f;

} // namespace

void AudioOut::render(short* dst, int frames, const AudioMix& mix) {
    if (!dst || frames <= 0) return;

    MixVoice vs[16];
    const int n = mix.voices(vs, 16);
    const float dt = 1.0f / (float)kRate;
    const float muff = mix.muffle();
    const float cut = lerpf(0.16f, 0.035f, muff);

    for (int i = 0; i < (int)MixBus::Count; ++i) m_loop[i].live = false;
    for (int i = 0; i < 20; ++i) m_shot[i].live = false;

    // The player's engine plays itself, a stretch at a time. Its level and side glide
    // from block to block: a car seen every frame from another place must not tick.
    EngineVoice* own = mix.engineVoice();
    const float ownTo = own ? kOwnEngine * mix.engineArrive() * mix.master() : 0.0f;
    if (m_engGain < 1.0e-4f && ownTo < 1.0e-3f) own = nullptr;
    float ownL[kBufSamples], ownR[kBufSamples];

    AudioVoiceDSP* dsp[16] = {};
    for (int v = 0; v < n; ++v) {
        if (vs[v].loop && vs[v].bus == MixBus::Engine && mix.engineVoice()) continue;
        if (vs[v].loop) dsp[v] = grabLoop(m_loop, vs[v].bus);
        else            dsp[v] = grabShot(m_shot, 20, vs[v].id, m_stream, vs[v].age);
    }

    for (int i = 0; i < frames; ++i) {
        float L = 0.0f, R = 0.0f;
        const float t0 = m_stream + (float)i * dt;
        for (int v = 0; v < n; ++v) {
            if (!dsp[v]) continue;
            const float t = vs[v].loop ? 0.0f : (t0 - dsp[v]->born);
            const Stereo s = voiceSample(vs[v], *dsp[v], mix, t, dt);
            L += s.l;
            R += s.r;
        }

        // A wall eats the highs. Linked so the image does not wander.
        m_lpL += (L - m_lpL) * cut;
        m_lpR += (R - m_lpR) * cut;
        L = lerpf(L, m_lpL, muff);
        R = lerpf(R, m_lpR, muff);

        // After the wall: the voice has one of its own, and a footstep behind a shed is
        // no reason for the engine to go dull.
        if (own) {
            const int at = i % kBufSamples;
            if (at == 0) own->render(ownL, ownR, std::min(kBufSamples, frames - i));
            m_engGain += (ownTo - m_engGain) * 0.004f;
            m_engPan += (mix.enginePan() - m_engPan) * 0.004f;
            float gL, gR;
            panGain(m_engPan, gL, gR);
            L += ownL[at] * gL * m_engGain;
            R += ownR[at] * gR * m_engGain;
        }

        L *= m_gain;
        R *= m_gain;
        const float peak = std::max(std::fabs(L), std::fabs(R));
        m_peak = std::max(peak, m_peak * 0.9994f);
        if (m_peak > 0.92f) {
            const float g = 0.92f / m_peak;
            L *= g; R *= g;
        }
        L = std::tanh(L) * 30000.0f;
        R = std::tanh(R) * 30000.0f;
        if (L > 32767.0f) L = 32767.0f;
        if (L < -32768.0f) L = -32768.0f;
        if (R > 32767.0f) R = 32767.0f;
        if (R < -32768.0f) R = -32768.0f;
        dst[i * 2]     = (short)L;
        dst[i * 2 + 1] = (short)R;
    }

    m_stream += (float)frames * dt;
    for (int i = 0; i < 20; ++i) {
        if (!m_shot[i].live) m_shot[i].id = 0;
    }
}

void AudioOut::update(const AudioMix& mix) {
    if (!m_src) return;
    XAUDIO2_VOICE_STATE st;
    m_src->GetState(&st);
    int guard = 0;
    while (st.BuffersQueued < (UINT32)kQueued && guard++ < kBufCount) {
        short* dst = m_buf[m_next];
        render(dst, kBufSamples, mix);
        if (m_extra) m_extra(m_extraUser, dst, kBufSamples);
        XAUDIO2_BUFFER xb = {};
        xb.AudioBytes = (UINT32)(kBufSamples * 2 * sizeof(short));
        xb.pAudioData = (BYTE*)dst;
        if (FAILED(m_src->SubmitSourceBuffer(&xb))) break;
        m_next = (m_next + 1) % kBufCount;
        m_src->GetState(&st);
    }
}

} // namespace pm
