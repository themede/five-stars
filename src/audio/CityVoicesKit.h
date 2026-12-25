// CityVoicesKit.h - what the voices are put together from. Used by the
// CityVoices*.cpp files and by nothing else.
//
// Everything runs on `dt`, the length of one sample as the source lives it. Doppler
// is nothing but a longer or a shorter dt, so every tone, filter and rhythm of a
// voice goes up and down together and no voice has to know about it.
#pragma once
#include "CityVoices.h"
#include "../core/Math.h"
#include <cmath>
#include <new>

namespace pm {
namespace cityvoice {

struct Rng {
    uint32_t s;
    explicit Rng(uint32_t seed = 1) : s(seed * 2654435761u + 0x9E3779B9u) { if (!s) s = 1; next(); next(); }
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float white() { return (float)(int32_t)next() * (1.0f / 2147483648.0f); }
    float unit()  { return (float)(next() >> 8) * (1.0f / 16777216.0f); }
    float in(float a, float b) { return a + (b - a) * unit(); }
    int   below(int n) { return (int)(next() % (uint32_t)n); }
    bool  chance(float p) { return unit() < p; }
};

// Sine of a phase in turns, 0 <= p < 1. A parabola bent onto the curve: the error is
// a tenth of a percent, sixty decibels under anything that is played with it.
inline float sin1(float p) {
    const float x = p < 0.5f ? p : p - 1.0f;
    const float y = 8.0f * x - 16.0f * x * std::fabs(x);
    return y * (0.775f + 0.225f * std::fabs(y));
}
inline float midiHz(float m) { return 440.0f * std::exp2((m - 69.0f) / 12.0f); }

struct Phase {
    float p = 0.0f;
    // One sample on; true on the sample that begins a new turn.
    bool step(float turns) { p += turns; if (p < 1.0f) return false; p -= 1.0f; if (p >= 1.0f) p = 0.0f; return true; }
    float sine() const { return sin1(p); }
};
// The corner of a saw, rounded over one sample either side so it does not fold back
// as a second, wrong note.
inline float corner(float p, float inc) {
    if (p < inc) { const float t = p / inc; return t + t - t * t - 1.0f; }
    if (p > 1.0f - inc) { const float t = (p - 1.0f) / inc; return t * t + t + t + 1.0f; }
    return 0.0f;
}
inline float sawOf(float p, float inc) { return 2.0f * p - 1.0f - corner(p, inc); }
inline float pulseOf(float p, float inc, float width) {
    float q = p + 1.0f - width;
    if (q >= 1.0f) q -= 1.0f;
    return sawOf(p, inc) - sawOf(q, inc) + 1.0f - 2.0f * width;      // no steady part
}

// First order. `k` is the share of the way gone each sample.
inline float share(float hz, float dt) { return 1.0f - std::exp(-TWO_PI * hz * dt); }
struct Pole {
    float y = 0.0f;
    float low(float x, float k)  { return y += (x - y) * k; }
    float high(float x, float k) { y += (x - y) * k; return x - y; }
};

// Second order, all three outputs. Its middle can be moved while it rings without
// blowing up, which a plain biquad does not promise.
struct Filter {
    float a = 0, b = 0, g = 0, k = 1, n = 0;
    void set(float hz, float q, float dt) {
        const float x = PI * clampf(hz * dt, 1.0e-5f, 0.42f), xx = x * x;
        g = x * (15.0f - xx) / (15.0f - 6.0f * xx);               // tan, near enough up to there
        k = 1.0f / q;
        n = 1.0f / (1.0f + g * (g + k));
    }
    float m_low = 0, m_band = 0;
    void run(float x) {
        const float v1 = (a + g * (x - b)) * n, v2 = b + g * v1;
        a = 2.0f * v1 - a; b = 2.0f * v2 - b;
        m_band = v1; m_low = v2;
    }
    float low(float x)  { run(x); return m_low; }
    float band(float x) { run(x); return k * m_band; }              // 1 at its middle
    float high(float x) { run(x); return x - k * m_band - m_low; }
};

// Something struck that rings: a rail, a bell, a plate. A blow of 1 rings at 1 and is
// down to a thousandth of it after `ring` seconds.
struct Mode {
    float y1 = 0, y2 = 0, c = 0, r = 0, s = 0;
    void set(float hz, float ring, float dt) {
        const float w = TWO_PI * clampf(hz * dt, 0.0f, 0.45f), q = std::exp(-6.9f * dt / ring);
        c = 2.0f * q * std::cos(w); r = q * q; s = std::sin(w);
    }
    float run(float blow) {
        const float y = c * y1 - r * y2 + blow * s;
        y2 = y1;
        return y1 = y;
    }
};

// A blow is never one sample: a millisecond of push, so what it strikes answers and
// the loudspeaker does not click. run() gives the push to whatever is struck: it adds
// up to the power of the blow, so a Mode under it rings at that. `v` is its shape alone,
// for what is heard directly.
struct Blow {
    float v = 0.0f, to = 0.0f;
    void hit(float power) { to += power; }
    // `soft` is the share per sample: larger is harder.
    float run(float soft) { v += (to - v) * soft; to -= to * soft; return v * soft; }
};

// Up fast, down slowly: a puff of air, a pluck, a syllable.
struct Swell {
    float v = 0.0f, peak = 0.0f;
    void hit(float power) { peak = power; }
    float run(float up, float down) {
        if (peak > 0.0f) { v += (peak * 1.02f - v) * up; if (v >= peak) peak = 0.0f; }
        else v -= v * down;
        return v;
    }
};

// Noise with as much in every octave: wind, water, tyres, breath.
struct Pink {
    float a = 0, b = 0, c = 0, deep = 0;
    float run(float w) {
        a = 0.99765f * a + w * 0.0990460f;
        b = 0.96300f * b + w * 0.2965164f;
        c = 0.57000f * c + w * 1.0526913f;
        const float x = (a + b + c + w * 0.1848f) * 0.22f;
        deep += (x - deep) * 0.007f;            // nothing under 50 Hz: it only eats room
        return x - deep;
    }
};

// A value that wanders between -1 and 1 and never jumps. Stepped once a block.
struct Drift {
    float from = 0, to = 0, t = 1;
    float run(Rng& r, float turns) {
        t += turns;
        if (t >= 1.0f) { from = to; to = r.white(); t = 0.0f; }
        return lerpf(from, to, smoothstep01(t));
    }
};

// Follows a value given once a block, one small step a sample.
struct Glide {
    float v = 0.0f, d = 0.0f;
    void aim(float to, int n) { d = (to - v) / (float)n; }
    float run() { return v += d; }
};

struct Clock {                          // counts down to the next thing that happens
    float left = 0.0f;
    bool run(float dt) { left -= dt; return left <= 0.0f; }
};

// A throat and a mouth, for everything that talks, calls or barks. The buzz is a saw
// with its top taken off; three resonances over it are the vowel.
struct Throat {
    Phase  buzz;
    Pole   soft;
    Filter mouth[3];
    float  size = 1.0f;                 // 1 a man, 1.18 a woman, 1.4 a child
    float  f[3] = { 500, 1500, 2500 };
    void vowel(int v, float k);         // move the mouth towards vowel 0..6 by the share k
    void shape(float dt);               // once a block
    float run(float hz, float dt, float breath) {
        const float inc = hz * dt;
        buzz.step(inc);
        const float x = soft.low(sawOf(buzz.p, inc), 0.22f) + breath;
        return mouth[0].band(x) + 0.55f * mouth[1].band(x) + 0.30f * mouth[2].band(x);
    }
};

template <class T> Synth* put(void* room, int variant, uint32_t seed) {
    static_assert(sizeof(T) <= kVoiceRoom, "a voice has outgrown its room");
    return new (room) T(variant, seed);
}
// Each makes the kinds it knows and says nullptr to the rest.
Synth* makeRail(void* room, CityVoiceKind k, int variant, uint32_t seed);
Synth* makeRoad(void* room, CityVoiceKind k, int variant, uint32_t seed);
Synth* makeShore(void* room, CityVoiceKind k, int variant, uint32_t seed);
Synth* makeWorks(void* room, CityVoiceKind k, int variant, uint32_t seed);
Synth* makePeople(void* room, CityVoiceKind k, int variant, uint32_t seed);
Synth* makeMusic(void* room, CityVoiceKind k, int variant, uint32_t seed);
float hornLife(int variant, uint32_t seed);
float shipHornLife(int variant);
float dogLife(int variant, uint32_t seed);
float bellLife(int strokes);

} // namespace cityvoice
} // namespace pm
