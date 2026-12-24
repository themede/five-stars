// =============================================================================
//  city_sound.cpp - the voices of New York and the mixer, measured.
//
//  Every voice is played into memory and looked at: is it a number, is it loud enough
//  and not too loud, does it sit in the part of the spectrum where the real thing
//  does, does it click - at a sample or where one block meets the next. Then the
//  tunes, the room, and what the lot of them cost. Nothing goes to a loudspeaker.
//
//  Build (build_ny\t.bat takes the test and the sources):
//    build_ny\t.bat city_sound.cpp src\audio\CityVoices.cpp src\audio\CityVoicesRail.cpp
//        src\audio\CityVoicesRoad.cpp src\audio\CityVoicesShore.cpp src\audio\CityVoicesWorks.cpp
//        src\audio\CityVoicesPeople.cpp src\audio\CityVoicesMusic.cpp
//        src\audio\CityVoicesHall.cpp src\audio\CityVoicesMix.cpp
//  `city_sound.exe wav` also writes one WAV a voice into build_ny\snd.
// =============================================================================
#include <chrono>
#include <complex>
#include <cstdio>
#include <cstring>
#include <memory>
#include <thread>
#include <vector>
#include <xmmintrin.h>
#include "../src/audio/CityVoicesMix.h"
#include "../src/core/Math.h"
using namespace pm;

namespace {

int failed = 0;
void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-62s %.4f\n", ok ? "ok  " : "FAIL", what, got);
    failed += !ok;
}

using Sound = std::vector<float>;

Sound play(CityVoiceKind k, int variant, uint32_t seed, const CityDrive& d, float seconds) {
    static CityVoice v;
    v.start(k, variant, seed);
    Sound s((size_t)(seconds * (float)kCityRate) / kCityBlock * kCityBlock);
    for (size_t i = 0; i < s.size(); i += kCityBlock) v.render(&s[i], kCityBlock, d);
    return s;
}

float rmsOf(const float* s, size_t n) {
    double e = 0;
    for (size_t i = 0; i < n; ++i) e += (double)s[i] * s[i];
    return (float)std::sqrt(e / (double)std::max<size_t>(n, 1));
}
// The loudest half second: a dog is not quiet because it pauses.
float loudest(const Sound& s) {
    const size_t w = kCityRate / 2;
    float best = 0;
    for (size_t i = 0; i + w <= s.size(); i += w / 4) best = std::max(best, rmsOf(&s[i], w));
    return best;
}

void fft(std::vector<std::complex<float>>& a) {
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i) {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap(a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1) {
        const std::complex<float> step = std::polar(1.0f, -TWO_PI / (float)len);
        for (size_t i = 0; i < n; i += len) {
            std::complex<float> w = 1.0f;
            for (size_t k = 0; k < len / 2; ++k, w *= step) {
                const auto u = a[i + k], v = a[i + k + len / 2] * w;
                a[i + k] = u + v; a[i + k + len / 2] = u - v;
            }
        }
    }
}
constexpr size_t kBins = 8192;
// Power in every bin, over the whole sound.
std::vector<double> spectrum(const float* s, size_t n) {
    std::vector<double> p(kBins / 2, 0.0);
    std::vector<std::complex<float>> a(kBins);
    for (size_t at = 0; at + kBins <= n; at += kBins / 2) {
        for (size_t i = 0; i < kBins; ++i) a[i] = s[at + i] * (0.5f - 0.5f * std::cos(TWO_PI * (float)i / (float)kBins));
        fft(a);
        for (size_t i = 1; i < kBins / 2; ++i) p[i] += std::norm(a[i]);
    }
    return p;
}
float hzOf(size_t bin) { return (float)bin * (float)kCityRate / (float)kBins; }
// The frequency with half the power on either side of it.
float middle(const std::vector<double>& p) {
    double all = 0, sum = 0;
    for (double x : p) all += x;
    for (size_t i = 0; i < p.size(); ++i) if ((sum += p[i]) >= 0.5 * all) return hzOf(i);
    return 0;
}
float shareOf(const std::vector<double>& p, float lo, float hi) {
    double all = 1.0e-20, in = 0;
    for (size_t i = 0; i < p.size(); ++i) { all += p[i]; if (hzOf(i) >= lo && hzOf(i) < hi) in += p[i]; }
    return (float)(in / all);
}

void writeWav(const char* name, const float* s, size_t samples, int channels) {
    char path[256];
    std::snprintf(path, sizeof(path), "build_ny/snd/%s.wav", name);
    for (char* c = path; *c; ++c) if (*c == ' ') *c = '_';
    FILE* f = nullptr;
    if (fopen_s(&f, path, "wb") || !f) return;
    const uint32_t bytes = (uint32_t)(samples * 2), head[] = { 36 + bytes, 16, (uint32_t)kCityRate, (uint32_t)(kCityRate * 2 * channels) };
    const uint16_t kind[] = { 1, (uint16_t)channels }, tail[] = { (uint16_t)(2 * channels), 16 };
    std::fwrite("RIFF", 1, 4, f); std::fwrite(&head[0], 4, 1, f); std::fwrite("WAVEfmt ", 1, 8, f); std::fwrite(&head[1], 4, 1, f);
    std::fwrite(kind, 2, 2, f); std::fwrite(&head[2], 4, 2, f); std::fwrite(tail, 2, 2, f); std::fwrite("data", 1, 4, f); std::fwrite(&bytes, 4, 1, f);
    for (size_t i = 0; i < samples; ++i) { const short x = (short)(clampf(s[i], -1, 1) * 32767.0f); std::fwrite(&x, 2, 1, f); }
    std::fclose(f);
}

// How each voice is driven when it is measured, and where half its power should lie.
struct Expect { CityVoiceKind kind; int variant; CityDrive drive; float seconds, low, high; };
CityDrive drive(float speed, float effort, float wet = 0) { CityDrive d; d.speed = speed; d.effort = effort; d.wet = wet; return d; }
using K = CityVoiceKind;
const Expect kExpect[] = {
    { K::TrainRoll,    0, drive(13, .5f), 6, 60, 450 },     { K::TrainRoll,    1, drive(13, .5f), 6, 50, 450 },
    { K::TrainViaduct, 0, drive(13, .5f), 6, 25, 130 },     { K::TrainMotor,   0, drive(9, .8f), 5, 120, 900 },
    { K::TrainBrake,   0, drive(6, .9f), 5, 900, 5000 },    { K::TrainSqueal,  0, drive(7, .9f), 6, 1200, 5000 },
    { K::DoorChime,    0, drive(0, .5f), 3.4f, 550, 1000 },
    { K::Vehicle,      0, drive(12, .4f), 6, 60, 900 },     { K::Vehicle,      1, drive(0, .1f), 6, 30, 400 },
    { K::Vehicle,      2, drive(9, .9f), 6, 40, 700 },      { K::Vehicle,      3, drive(9, .5f), 6, 50, 900 },
    { K::Vehicle,      4, drive(8, .8f), 6, 30, 900 },      { K::Vehicle,      5, drive(8, .5f), 6, 30, 900 },
    { K::TrafficWash,  0, drive(0, .8f), 8, 50, 600 },
    { K::Horn,         0, drive(0, 1), 3.8f, 400, 3500 },   { K::Horn,         1, drive(0, 1), 3.8f, 350, 3000 },
    { K::Horn,         2, drive(0, 1), 3.8f, 280, 2600 },   { K::Horn,         3, drive(0, 1), 3.8f, 200, 1800 },
    { K::AirBrake,     0, drive(0, 1), 1.6f, 1200, 8000 },  { K::AirBrake,     1, drive(0, 1), 1.6f, 900, 8000 },
    { K::ReverseBeep,  0, drive(0, 1), 4, 900, 1200 },      { K::Siren,        0, drive(0, 1), 11, 700, 2200 },
    { K::ShipHorn,     0, drive(0, 1), 4.8f, 80, 500 },     { K::ShipHorn,     1, drive(0, 1), 4.7f, 120, 600 },
    { K::ShipEngine,   0, drive(7, 1), 6, 30, 200 },        { K::BuoyBell,     0, drive(0, .6f), 12, 180, 1000 },
    { K::Gulls,        0, drive(0, 1), 14, 1800, 5500 },    { K::Pigeons,      0, drive(0, 1), 14, 230, 1200 },
    { K::Lapping,      0, drive(0, .5f), 12, 120, 1500 },   { K::CableWind,    0, drive(12, 1), 8, 120, 900 },
    { K::Hammer,       0, drive(0, 1), 12, 200, 3000 },     { K::Hammer,       1, drive(0, 1), 12, 400, 2200 },
    { K::Drill,        0, drive(0, 1), 12, 350, 4000 },     { K::Drill,        1, drive(0, 1), 12, 60, 1500 },
    { K::Compressor,   0, drive(0, 1), 12, 40, 700 },       { K::Vent,         0, drive(0, 1), 5, 80, 900 },
    { K::Steam,        0, drive(0, 1), 6, 500, 6000 },      { K::Clatter,      0, drive(0, 1), 10, 1200, 6500 },
    { K::ShopDoor,     0, drive(0, 1), 2.4f, 100, 4000 },
    { K::Dog,          0, drive(0, 1), 1.8f, 600, 3500 },   { K::Dog,          2, drive(0, 1), 1.8f, 200, 1500 },
    { K::Dog,          3, drive(0, 1), 3.9f, 280, 2200 },   { K::Basketball,   0, drive(0, 1), 14, 80, 600 },
    { K::RoomTone,     0, drive(0, 1), 6, 50, 700 },        { K::RoomTone,     1, drive(0, 1), 6, 40, 400 },
    { K::RoomTone,     2, drive(0, 1), 8, 25, 300 },
    { K::Murmur,       0, drive(0, .8f), 10, 180, 1000 },   { K::MarketCall,   0, drive(0, 1), 12, 250, 1500 },
    { K::Playground,   0, drive(0, 1), 12, 450, 2500 },
    { K::Sax,          0, drive(0, 1), 20, 200, 1300 },     { K::Violin,       0, drive(0, 1), 20, 250, 1800 },
    { K::Buckets,      0, drive(0, 1), 12, 70, 900 },       { K::Organ,        0, drive(0, 1), 14, 200, 1600 },
    { K::HourBell,     3, drive(0, 1), 13.4f, 70, 450 } };

void voices(bool wav) {
    std::printf("voices (seed 7)                  loudest  peak   middle Hz   first   step  block\n");
    bool heard[kCityVoiceKinds] = {};
    int bad = 0;
    double dear = 0;
    for (const Expect& e : kExpect) {
        const auto t0 = std::chrono::steady_clock::now();
        const Sound s = play(e.kind, e.variant, 7, e.drive, e.seconds);
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / e.seconds;
        dear = std::max(dear, ms);
        heard[(int)e.kind] = true;
        float peak = 0, step = 0;
        bool number = true;
        double atEdge = 0, inside = 0;
        for (size_t i = 0; i < s.size(); ++i) {
            number = number && std::isfinite(s[i]);
            peak = std::max(peak, std::fabs(s[i]));
            if (i < 2) continue;
            // The bend at every sample: a value that jumps where two blocks meet makes
            // those bends larger than the others.
            const float jump = std::fabs(s[i] - s[i - 1]), bend = s[i] - 2 * s[i - 1] + s[i - 2];
            step = std::max(step, jump);
            (i % kCityBlock == 0 ? atEdge : inside) += (double)bend * bend;
        }
        const double seam = atEdge * (kCityBlock - 1) / std::max(inside, 1.0e-20);
        const float loud = loudest(s), mid = middle(spectrum(s.data(), s.size()));
        const bool ok = number && peak < 0.98f && peak > 0.05f && loud > 0.018f && loud < 0.32f && mid >= e.low && mid <= e.high
                     && std::fabs(s[0]) < 0.02f && step < 0.5f && seam < 1.8;
        std::printf("  %s %-16s %d %5.1f ms/s  %.3f  %.3f  %7.0f   %.4f  %.3f  %.2f\n", ok ? "ok  " : "FAIL", cityVoiceInfo(e.kind).name, e.variant, ms, loud, peak, mid,
                    std::fabs(s[0]), step, seam);
        bad += !ok;
        if (wav) {
            char name[64];
            std::snprintf(name, sizeof(name), "%s_%d", cityVoiceInfo(e.kind).name, e.variant);
            writeWav(name, s.data(), s.size(), 1);
        }
    }
    check(bad == 0, "voices out of their band", bad);
    int silent = 0;
    for (bool h : heard) silent += !h;
    check(silent == 0, "kinds nobody listened to", silent);
    check(dear < 4.0, "dearest voice, ms per second", dear);
}

// Things that must hold for any seed, at any drive, and while the drive is changing.
void anySeed() {
    std::printf("any seed, any drive\n");
    float peak = 0, step = 0;
    int odd = 0, unlike = 0, same = 0, late = 0;
    static CityVoice v, w;
    for (int k = 0; k < kCityVoiceKinds; ++k)
        for (uint32_t seed = 1; seed <= 5; ++seed) {
            const K kind = (K)k;
            v.start(kind, (int)seed - 1, seed * 7919u);
            w.start(kind, (int)seed - 1, seed * 7919u);
            float a[kCityBlock], b[kCityBlock], last = 0, energy = 0, top = 0, most = 0;
            const int blocks = 900;
            for (int i = 0; i < blocks; ++i) {
                CityDrive d;
                const float t = (float)i / (float)blocks;
                d.speed = 28.0f * std::fabs(std::sin(5.0f * t)); d.effort = 0.5f + 0.5f * std::sin(11.0f * t); d.wet = t;
                d.pitch = 1.0f + 0.25f * std::sin(9.0f * t); d.mode = (i / 90) % 3;
                v.render(a, kCityBlock, d); w.render(b, kCityBlock, d);
                same += std::memcmp(a, b, sizeof(a)) == 0;
                for (float x : a) { odd += !std::isfinite(x); top = std::max(top, std::fabs(x)); most = std::max(most, std::fabs(x - last)); last = x; energy += x * x; }
            }
            unlike += energy > 0;
            if (top >= 1.0f || most >= 0.6f || energy <= 0) std::printf("       %s %d: peak %.2f step %.2f\n", cityVoiceInfo(kind).name, (int)seed - 1, top, most);
            peak = std::max(peak, top); step = std::max(step, most);
            const float life = cityVoiceLife(kind, (int)seed - 1, seed * 7919u);
            if (life > 0) {                                    // a one-shot ends when it said it would
                for (int i = 0; i < (int)(life * 1.6f * (float)kCityRate / kCityBlock); ++i) v.render(a, kCityBlock, CityDrive());
                late += v.live();
            }
        }
    check(odd == 0, "samples that are not numbers", odd);
    check(peak < 1.0f, "highest peak of any", peak);
    check(step < 0.6f, "largest step between two samples", step);
    check(same == 900 * 5 * kCityVoiceKinds, "blocks alike for the same seed", same);
    check(unlike == 5 * kCityVoiceKinds, "of them, not silent", unlike);
    check(late == 0, "one-shots that outlived themselves", late);
    const Sound a = play(K::Sax, 0, 3, CityDrive(), 2), b = play(K::Sax, 0, 4, CityDrive(), 2);
    check(std::memcmp(a.data(), b.data(), a.size() * sizeof(float)) != 0, "another seed is another sound", 1);
}

float loudAt(K k, int variant, CityDrive d, float lo, float hi) {
    const Sound s = play(k, variant, 11, d, 5);
    const auto p = spectrum(s.data() + kCityRate / 2, s.size() - kCityRate / 2);
    return rmsOf(s.data(), s.size()) * std::sqrt(shareOf(p, lo, hi));
}

void behaviour() {
    std::printf("what it does is heard\n");
    const float dry = loudAt(K::Vehicle, 1, drive(14, .3f, 0), 3000, 12000), wet = loudAt(K::Vehicle, 1, drive(14, .3f, 1), 3000, 12000);
    check(wet > 1.8f * dry, "a wet road hisses: top of a car, wet over dry", wet / dry);
    const float slow = loudAt(K::Vehicle, 1, drive(3, .3f), 0, 20000), fast = loudAt(K::Vehicle, 1, drive(20, .3f), 0, 20000);
    check(fast > 1.5f * slow, "a fast car over a slow one", fast / slow);
    const float idle = loudAt(K::Vehicle, 4, drive(0, 0), 0, 20000), pull = loudAt(K::Vehicle, 4, drive(4, 1), 0, 20000);
    check(pull > 1.4f * idle, "a lorry pulling over one ticking over", pull / idle);
    check(loudAt(K::TrainViaduct, 0, drive(13, 0), 0, 160) > 0.8f * loudAt(K::TrainViaduct, 0, drive(13, 0), 0, 20000), "the viaduct is all under 160 Hz",
          loudAt(K::TrainViaduct, 0, drive(13, 0), 0, 160) / loudAt(K::TrainViaduct, 0, drive(13, 0), 0, 20000));
    check(loudAt(K::TrainRoll, 0, drive(0, 0), 0, 20000) < 0.01f, "a standing train does not roll", loudAt(K::TrainRoll, 0, drive(0, 0), 0, 20000));
    check(loudAt(K::CableWind, 0, drive(14, 0), 0, 20000) > 4.0f * loudAt(K::CableWind, 0, drive(3, 0), 0, 20000), "a gale in the cables over a breeze",
          loudAt(K::CableWind, 0, drive(14, 0), 0, 20000) / loudAt(K::CableWind, 0, drive(3, 0), 0, 20000));

    // Joints: 13 m/s over a car every 15.6 m is a rhythm. Its period is in the envelope.
    const Sound s = play(K::TrainRoll, 0, 5, drive(13, 0), 12);
    std::vector<float> env;
    float e = 0;
    for (size_t i = 0; i < s.size(); ++i) { e += (std::fabs(s[i]) - e) * 0.01f; if (i % 441 == 0) env.push_back(e); }
    float mean = 0;
    for (float x : env) mean += x / (float)env.size();
    auto alike = [&](int lag) { float r = 0; for (size_t i = 0; i + (size_t)lag < env.size(); ++i) r += (env[i] - mean) * (env[i + (size_t)lag] - mean); return r / (float)(env.size() - (size_t)lag); };
    int best = 60;
    for (int lag = 60; lag < 200; ++lag) if (alike(lag) > alike(best)) best = lag;
    check(std::abs(best - 120) <= 4, "a car passes the joint every 1.20 s", 0.01 * best);
}

// The strongest pitch in a window, or 0: how far must it be shifted to look the same.
float pitchOf(const float* s, int n) {
    double e = 0;
    for (int i = 0; i < n; ++i) e += (double)s[i] * s[i];
    if (e / n < 4.0e-4) return 0;
    std::vector<double> r(420, 0.0);
    double top = 0;
    for (int lag = 36; lag < 420; ++lag) {
        double x = 0, a = 0, b = 0;
        for (int i = 0; i + lag < n; i += 2) { x += (double)s[i] * s[i + lag]; a += (double)s[i] * s[i]; b += (double)s[i + lag] * s[i + lag]; }
        r[(size_t)lag] = x / std::sqrt(a * b + 1.0e-12);
        top = std::max(top, r[(size_t)lag]);
    }
    if (top < 0.85) return 0;
    for (size_t lag = 37; lag < 419; ++lag)
        if (r[lag] > 0.94 * top && r[lag] >= r[lag - 1] && r[lag] >= r[lag + 1]) {
            const double c = r[lag - 1] - 2 * r[lag] + r[lag + 1], by = c < -1e-9 ? 0.5 * (r[lag - 1] - r[lag + 1]) / c : 0.0;
            return (float)(kCityRate / ((double)lag + by));
        }
    return 0;
}

void tunes() {
    std::printf("melodies\n");
    int out = 0, high = 0, notes = 0, home = 0, ends = 0, leaps = 0;
    for (int s = 0; s < (int)CityScale::Count; ++s)
        for (uint32_t seed = 1; seed < 40; ++seed) {
            CityTune t;
            t.begin(seed, (CityScale)s, 60, 55, 79, seed & 1 ? 3 : 4);
            const float line = 4.0f * (seed & 1 ? 3.0f : 4.0f);
            float beats = 0;
            int last = 0, before = 0;
            for (int i = 0; i < 200; ++i) {
                const CityNote n = t.next();
                beats += n.beats;
                if (n.midi) {
                    ++notes;
                    out += !t.holds(n.midi); high += n.midi < 55 || n.midi > 79;
                    if (before) leaps += std::abs(n.midi - before) > 12;
                    before = last = n.midi;
                }
                const float in = std::fmod(beats, 4.0f * line);
                if (in < 1.0e-3f) { ++ends; home += last % 12 == 0; }        // the end of a whole verse
            }
        }
    check(out == 0, "notes outside their scale", out);
    check(high == 0, "notes outside the instrument", high);
    check(leaps * 50 < notes, "leaps of more than an octave, in a thousand", 1000.0 * leaps / notes);
    check(ends > 100 && home == ends, "verses that end on the key note, of all", (double)home / std::max(ends, 1));

    // And as played: the pitches in the sound fit some scale far better than chance.
    static constexpr int kSteps[6][8] = { { 0, 2, 4, 5, 7, 9, 11, -1 }, { 0, 2, 4, 7, 9, -1 }, { 0, 3, 5, 6, 7, 10, -1 }, { 0, 2, 3, 5, 7, 9, 10, -1 }, { 0, 2, 3, 5, 7, 8, 11, -1 }, { 0, 2, 4, 5, 7, 9, 10, -1 } };
    for (K k : { K::Sax, K::Violin }) {
        float worst = 1, voicedLeast = 1;
        for (uint32_t seed : { 3u, 7u, 20u, 41u }) {
            const Sound s = play(k, 0, seed, CityDrive(), 16);
            float cls[12] = {}, all = 0, frames = 0;
            for (size_t at = 0; at + 1800 < s.size(); at += 1500) {
                ++frames;
                const float hz = pitchOf(&s[at], 1800);
                if (hz <= 0) continue;
                const float m = 69 + 12 * std::log2(hz / 440.0f), r = std::round(m);
                all += 1;
                if (std::fabs(m - r) < 0.35f) cls[((int)r % 12 + 12) % 12] += 1;
            }
            float best = 0;
            for (int root = 0; root < 12; ++root)
                for (const auto& sc : kSteps) { float in = 0; for (int i = 0; sc[i] >= 0; ++i) in += cls[(root + sc[i]) % 12]; best = std::max(best, in); }
            worst = std::min(worst, best / std::max(all, 1.0f));
            voicedLeast = std::min(voicedLeast, all / frames);
        }
        check(voicedLeast > 0.35f, k == K::Sax ? "saxophone: share of it with a clear pitch" : "violin: share of it with a clear pitch", voicedLeast);
        check(worst > 0.85f, k == K::Sax ? "saxophone: of that, in one scale" : "violin: of that, in one scale", worst);
    }
}

// ---- the mixer -----------------------------------------------------------------
CityOrder order(uint32_t serial, K k, int variant, float gain, float pan, CityDrive d) {
    CityOrder o;
    o.serial = serial; o.kind = k; o.variant = variant; o.seed = serial * 31u + 7u; o.gain = gain; o.pan = pan; o.drive = d;
    return o;
}
Sound mixed(CityMixer& m, const CityOrders& o, float seconds) {
    Sound s((size_t)(seconds * (float)kCityRate) * 2, 0.0f);
    m.add(o, s.data(), (int)(s.size() / 2));
    return s;
}
float peakOf(const Sound& s) { float p = 0; for (float x : s) p = std::max(p, std::fabs(x)); return p; }
float stepOf(const Sound& s) { float p = 0; for (size_t i = 2; i < s.size(); ++i) p = std::max(p, std::fabs(s[i] - s[i - 2])); return p; }

void mixer(bool wav) {
    std::printf("mixer\n");
    auto m = std::make_unique<CityMixer>();
    auto o = std::make_unique<CityOrders>();
    check(peakOf(mixed(*m, *o, 0.5f)) == 0.0f, "nobody playing is exactly nothing", 0);
    std::vector<short> pcm(512, 1234), was = pcm;
    std::vector<float> none(512, 0.0f);
    cityAddTo(pcm.data(), none.data(), 512);
    check(pcm == was, "and changes no bit of the game's own sound", 1);

    // A seat taken from one voice by another, with no warning from the director.
    o->slot[0] = order(1, K::Organ, 0, 0.8f, 0, drive(0, 1));
    Sound s = mixed(*m, *o, 2.0f);
    const float usual = stepOf(s);
    o->slot[0] = order(2, K::TrafficWash, 0, 0.3f, 0, drive(0, .8f));
    Sound t = mixed(*m, *o, 0.5f);
    check(std::fabs(t[0] - s[s.size() - 2]) < 1.5f * usual && stepOf(t) < 1.5f * usual, "taking a seat steps no further than the tune does", stepOf(t) / usual);
    o->slot[0] = CityOrder();
    t = mixed(*m, *o, 0.5f);
    check(stepOf(t) < usual, "nor does leaving it", stepOf(t));
    check(peakOf(mixed(*m, *o, 0.1f)) < 1.0e-4f, "and then it is gone", 0);

    // Left and right.
    m->reset(); *o = CityOrders();
    o->slot[3] = order(5, K::Violin, 0, 0.8f, 0.9f, drive(0, 1));
    s = mixed(*m, *o, 3.0f);
    double l = 0, r = 0;
    for (size_t i = 0; i < s.size(); i += 2) { l += s[i] * s[i]; r += s[i + 1] * s[i + 1]; }
    check(r > 20 * l, "what is on the right is on the right", r / l);
    // A wall: the top goes, the bottom stays.
    auto topShare = [&](float cut) {
        m->reset(); *o = CityOrders();
        o->slot[0] = order(9, K::TrainRoll, 0, 0.9f, 0, drive(14, 1));
        o->slot[0].cut = cut;
        s = mixed(*m, *o, 3.0f);
        Sound one(s.size() / 2);
        for (size_t i = 0; i < one.size(); ++i) one[i] = s[2 * i];
        const auto p = spectrum(one.data(), one.size());
        return shareOf(p, 1500, 20000);
    };
    const float clear = topShare(18000), walled = topShare(500);
    check(walled < 0.1f * clear, "behind a wall, what is left of the top", walled / clear);

    // Rooms. A clap, and how long each takes to be quiet.
    auto ring = [&](float size, float seconds) {
        auto h = std::make_unique<CityHall>();
        h->set({ size, seconds, 0.2f, 1.0f });
        float x[kCityBlock] = {}, a[kCityBlock], b[kCityBlock];
        std::vector<double> e;
        for (int i = 0; i < 900; ++i) {
            for (float& v : x) v = 0;
            if (i == 20) for (int j = 0; j < 40; ++j) x[j] = (j & 4) ? -0.8f : 0.8f;
            std::memset(a, 0, sizeof(a)); std::memset(b, 0, sizeof(b));
            h->run(x, a, b, kCityBlock);
            double sum = 0;
            for (int j = 0; j < kCityBlock; ++j) sum += (double)a[j] * a[j] + (double)b[j] * b[j];
            e.push_back(sum);
        }
        // What is left of all of it after each block; from -5 to -25 dB, times three.
        for (size_t i = e.size() - 1; i-- > 0;) e[i] += e[i + 1];
        int from = 0, to = 0;
        for (size_t i = 20; i < e.size(); ++i) { if (!from && e[i] < e[20] * 0.316) from = (int)i; if (!to && e[i] < e[20] * 0.00316) to = (int)i; }
        return 3.0f * (float)(to - from) * (float)kCityBlock / (float)kCityRate;
    };
    const float shop = ring(4, 0.4f), hall = ring(16, 2.2f);
    check(shop > 0.15f && shop < 0.6f, "a shop rings, seconds", shop);
    check(hall > 1.2f && hall < 3.0f, "a hall rings, seconds", hall);
    // Walking from one into the other.
    m->reset(); *o = CityOrders();
    o->slot[0] = order(3, K::Organ, 0, 0.6f, 0, drive(0, 1)); o->slot[0].send = 0.8f;
    o->room = { 4, .4f, .6f, .6f };
    const float before = stepOf(mixed(*m, *o, 2.0f));
    o->room = { 18, 2.5f, .3f, .9f };
    const float during = stepOf(mixed(*m, *o, 1.0f)), after = stepOf(mixed(*m, *o, 2.0f));
    check(during < 1.3f * std::max(before, after), "from room to room without a click", during / std::max(before, after));

    // Everything at once, much too loud: it bends and does not break.
    m->reset(); *o = CityOrders();
    static const K kLoud[] = { K::Siren, K::TrainRoll, K::TrainViaduct, K::Drill, K::Horn, K::ShipHorn };
    for (int i = 0; i < kCitySlots; ++i) o->slot[i] = order((uint32_t)i + 1, kLoud[i % 6], i % 2, 1.6f, 0, drive(15, 1));
    s = mixed(*m, *o, 4.0f);
    int odd = 0;
    for (float x : s) odd += !std::isfinite(x);
    check(odd == 0 && peakOf(s) < 0.995f, "twenty-four at full voice, the peak", peakOf(s));
    int hard = 0;
    for (float x : s) hard += std::fabs(x) > 0.95f;
    check(hard < (int)s.size() / 500, "of it pressed against the top, in a thousand", 1000.0 * hard / (double)s.size());
    if (wav) writeWav("everything", s.data(), s.size(), 2);

    // Two threads: what is read is one picture, whole, and never older than the last.
    {
        auto hand = std::make_unique<CityHandoff<CityOrders>>();
        std::atomic<bool> done{ false };
        int torn = 0, back = 0, seen = 0;
        std::thread reader([&] {
            uint32_t last = 0;
            for (bool more = true; more;) {
                more = !done.load();
                const CityOrders& got = hand->read();
                const uint32_t n = got.slot[0].serial;
                for (const CityOrder& x : got.slot) torn += x.serial != n;
                back += n < last; seen += n != last; last = n;
            }
        });
        for (uint32_t i = 1; i <= 200000; ++i) { for (CityOrder& x : hand->write().slot) x.serial = i; hand->publish(); }
        done = true;
        reader.join();
        check(torn == 0 && back == 0 && hand->read().slot[0].serial == 200000, "pictures handed over whole and in order, seen", seen);
    }

    // The bill: twenty-four different voices in a hall.
    m->reset(); *o = CityOrders();
    static const K kAll[kCitySlots] = { K::TrainRoll, K::TrainViaduct, K::TrainMotor, K::TrainBrake, K::TrainSqueal, K::Vehicle, K::Vehicle, K::Vehicle, K::Vehicle, K::Vehicle, K::Vehicle,
        K::TrafficWash, K::Siren, K::ShipEngine, K::Gulls, K::Lapping, K::Drill, K::Compressor, K::Steam, K::Clatter, K::Murmur, K::Playground, K::Sax, K::Organ };
    for (int i = 0; i < kCitySlots; ++i) { o->slot[i] = order((uint32_t)i + 1, kAll[i], i % 4, 0.2f, 0.5f * std::sin((float)i), drive(9, .7f, .5f)); o->slot[i].send = 0.3f; o->slot[i].cut = 6000; }
    o->room = { 16, 2.0f, .3f, .8f };
    mixed(*m, *o, 0.2f);
    double best = 1.0e9;
    for (int k = 0; k < 4; ++k) {
        const auto t0 = std::chrono::steady_clock::now();
        s = mixed(*m, *o, 2.0f);
        best = std::min(best, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 2.0);
    }
    check(m->sounding() >= 22, "voices sounding", m->sounding());
    check(best < 25.0, "24 voices and a hall, ms per second of sound", best);
}

} // namespace

int main(int argc, char** argv) {
    const bool wav = argc > 1 && !std::strcmp(argv[1], "wav");
    const auto t0 = std::chrono::steady_clock::now();
    _mm_setcsr(_mm_getcsr() | 0x8040u);           // as the mixer has it
    voices(wav);
    anySeed();
    behaviour();
    tunes();
    mixer(wav);
    std::printf("%d failed, %.1f s, a mixer is %zu KB\n", failed, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(), sizeof(CityMixer) / 1024);
    return failed != 0;
}
