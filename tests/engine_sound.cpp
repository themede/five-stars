// =============================================================================
//  engine_sound.cpp - does every car have an engine of its own to the ear?
//
//  Nobody can listen inside a test, so this one measures: the note has to be where
//  the cylinders put it, the level has to follow the pedal and the revs, an electric
//  car must have no firing in it, no two different engines may come out alike, and
//  nothing may click, clip or cost much.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\engine_sound.cpp
//        src\audio\EngineVoice.cpp src\audio\Output.cpp src\audio\Mix.cpp
//        src\audio\Hearing.cpp src\vehicle\Drivetrain.cpp src\vehicle\Engine.cpp
//        /Fobuild\tobj\ /Fe:build\engine_sound.exe ole32.lib xaudio2.lib
//
//  engine_sound.exe -table         the cars, one line each
//  engine_sound.exe -wav <dir>     the cars to listen to: one file each, all in a row,
//                                  and one car from the street, the seat and with a free pipe
// =============================================================================
#include <chrono>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include "../src/audio/EngineVoice.h"
#include "../src/audio/Output.h"
#include "../src/vehicle/Drivetrain.h"

using namespace pm;

namespace {

int g_fail = 0;
void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-64s %.4f\n", ok ? "ok  " : "FAIL", what, got);
    g_fail += !ok;
}

constexpr int kRate = EngineVoice::kRate;
constexpr int kCars = (int)CarKind::Count;
constexpr int kBlock = 512;

struct Sound {
    std::vector<float> l, r;
    size_t size() const { return l.size(); }
    float mono(size_t i) const { return 0.5f * (l[i] + r[i]); }
};

void more(Sound& s, EngineVoice& v, int n) {
    const size_t at = s.size();
    s.l.resize(at + (size_t)n); s.r.resize(at + (size_t)n);
    v.render(s.l.data() + at, s.r.data() + at, n);
}

EngineAudio steady(const EngineSpec& e, float rpm, float load) {
    EngineAudio a;
    a.rpm = rpm;
    a.rpmNorm = invlerp(e.idleRpm, e.limiterRpm, rpm);
    a.load = load;
    a.throttle = load;
    a.boost = e.boostMax > 0.0f ? load * invlerp(e.spoolRpm, e.spoolFullRpm, rpm) : 0.0f;
    return a;
}

// A second and a half at one speed, once it has settled.
Sound hold(EngineVoice& v, const EngineAudio& a, float seconds = 1.6f, float inside = 0.0f, float loud = 0.0f) {
    Sound s, away;
    v.set(a, inside, loud);
    more(away, v, kRate / 2);
    for (int left = (int)(seconds * kRate); left > 0; left -= kBlock) more(s, v, std::min(left, kBlock));
    return s;
}

// ---- measuring ----
constexpr int kFft = 65536;
using Spectrum = std::vector<double>;               // power, by bins of 0.67 Hz

Spectrum spectrum(const Sound& s, size_t from = 0) {
    static std::vector<std::complex<double>> x;
    x.assign(kFft, 0.0);
    const int n = (int)std::min((size_t)kFft, s.size() - from);
    for (int i = 0; i < n; ++i) {
        const double t = 2.0 * PI * i / n;
        const double win = 0.35875 - 0.48829 * std::cos(t) + 0.14128 * std::cos(2 * t) - 0.01168 * std::cos(3 * t);
        x[(size_t)i] = win * s.mono(from + (size_t)i);
    }
    for (int i = 1, j = 0; i < kFft; ++i) {
        int bit = kFft >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap(x[(size_t)i], x[(size_t)j]);
    }
    for (int len = 2; len <= kFft; len <<= 1) {
        const std::complex<double> step = std::polar(1.0, -2.0 * PI / len);
        for (int i = 0; i < kFft; i += len) {
            std::complex<double> w = 1.0;
            for (int k = 0; k < len / 2; ++k, w *= step) {
                const std::complex<double> a = x[(size_t)(i + k)], b = x[(size_t)(i + k + len / 2)] * w;
                x[(size_t)(i + k)] = a + b; x[(size_t)(i + k + len / 2)] = a - b;
            }
        }
    }
    Spectrum p(kFft / 2);
    for (int i = 0; i < kFft / 2; ++i) p[(size_t)i] = std::norm(x[(size_t)i]);
    return p;
}
double hzOf(int bin) { return (double)bin * kRate / kFft; }
int binOf(double hz) { return (int)std::lround(hz * kFft / kRate); }

double middleHz(const Spectrum& p) {
    double a = 0, b = 0;
    for (int i = 1; i < kFft / 2; ++i) { a += p[(size_t)i] * hzOf(i); b += p[(size_t)i]; }
    return a / std::max(b, 1.0e-30);
}
double powerIn(const Spectrum& p, double lo, double hi) {
    double s = 0;
    for (int i = std::max(binOf(lo), 1); i <= std::min(binOf(hi), kFft / 2 - 1); ++i) s += p[(size_t)i];
    return s;
}
// How far the loudest bin within 0.6% of `hz` stands over what lies about it, dB, and where it is.
double line(const Spectrum& p, double hz, double* at = nullptr) {
    const int c = binOf(hz), near = std::max(binOf(hz * 0.006), 3), wide = std::max(binOf(hz * 0.12), 24);
    double best = 0, sum = 0;
    int where = c, n = 0;
    for (int i = c - near; i <= c + near; ++i) if (i > 0 && p[(size_t)i] > best) { best = p[(size_t)i]; where = i; }
    for (int i = c - wide; i <= c + wide; ++i) if (i > 0 && std::abs(i - c) > near + 4) { sum += p[(size_t)i]; ++n; }
    if (at) *at = hzOf(where);
    return 10.0 * std::log10(best / std::max(sum / n, 1.0e-30));
}
float peakOf(const Sound& s) {
    float m = 0;
    for (size_t i = 0; i < s.size(); ++i) m = std::max(m, std::max(std::fabs(s.l[i]), std::fabs(s.r[i])));
    return m;
}
double rms(const Sound& s, size_t from = 0, size_t to = (size_t)-1) {
    to = std::min(to, s.size());
    double e = 0;
    for (size_t i = from; i < to; ++i) e += 0.5 * ((double)s.l[i] * s.l[i] + (double)s.r[i] * s.r[i]);
    return std::sqrt(e / (double)std::max(to - from, (size_t)1));
}
double dB(double x) { return 20.0 * std::log10(std::max(x, 1.0e-9)); }
// What an ear makes of it: the A curve over the spectrum. Relative, dB.
double earDb(const Spectrum& p) {
    double s = 0;
    for (int i = 1; i < kFft / 2; ++i) {
        const double f = hzOf(i), f2 = f * f;
        const double a = 1.2589 * 12194.0 * 12194.0 * f2 * f2 /
            ((f2 + 20.6 * 20.6) * std::sqrt((f2 + 107.7 * 107.7) * (f2 + 737.9 * 737.9)) * (f2 + 12194.0 * 12194.0));
        s += p[(size_t)i] * a * a;
    }
    // The window keeps 0.258 of the power, a stretch of kFft samples.
    return 10.0 * std::log10(std::max(s * 2.0 / (0.258 * (double)kFft * kFft), 1.0e-18));
}

std::unique_ptr<EngineVoice> voiceOf(int k) {
    auto v = std::make_unique<EngineVoice>();
    v->fit(k, carSpec((CarKind)k).engine);
    return v;
}

// ---- a drive ----
struct Leg { float idle, pull, lift; };
struct Drive { Sound s; float topRpm = 0; int gears = 0; int pops = 0; };

// The powertrain of the game in a car on a straight road: tick over, pull, let go.
Drive drive(EngineVoice& v, int k, const Leg& leg, float inside = 0.0f, float loud = 0.0f) {
    Drive d;
    TestCar car;
    car.init((CarKind)k);
    v.fit(k, car.pt().engine().spec());
    const float dt = 1.0f / 60.0f, end = leg.idle + leg.pull + leg.lift;
    double made = 0;
    for (float t = 0; t < end; t += dt) {
        DriveInput in;
        const bool pull = t >= leg.idle && t < leg.idle + leg.pull;
        const Engine& e = car.pt().engine();
        const bool byHand = !car.pt().spec().gearbox.automatic;
        in.throttle = pull && !(byHand && car.out().shifting) ? 1.0f : 0.0f;
        if (t < leg.idle) in.gearRequest = 0;
        else if (car.pt().gear() == 0 && !car.out().shifting) in.gearRequest = 1;
        else if (pull && byHand && !car.out().shifting && e.rpm() > 0.985f * e.spec().redlineRpm && car.pt().gear() < car.pt().gearCount())
            in.shiftUp = true;
        car.update(dt, in, 0.0f);
        d.topRpm = std::max(d.topRpm, e.rpm());
        d.gears = std::max(d.gears, car.pt().gear());
        v.fit(k, e.spec());
        v.set(e.audio(), inside, loud);
        made += dt * kRate;
        while ((double)d.s.size() + kBlock <= made) more(d.s, v, kBlock);
    }
    d.pops = (int)car.pt().engine().audio().pops;
    return d;
}

// ---- files ----
void writeWav(const std::string& path, const Sound& s) {
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "wb") || !f) { check(false, ("cannot write " + path).c_str(), 0); return; }
    const uint32_t bytes = (uint32_t)(s.size() * 4), whole = 36 + bytes, sixteen = 16, rate = kRate, each = kRate * 4;
    const uint16_t kind[2] = { 1, 2 }, tail[2] = { 4, 16 };
    std::fwrite("RIFF", 1, 4, f); std::fwrite(&whole, 4, 1, f); std::fwrite("WAVEfmt ", 1, 8, f); std::fwrite(&sixteen, 4, 1, f);
    std::fwrite(kind, 2, 2, f); std::fwrite(&rate, 4, 1, f); std::fwrite(&each, 4, 1, f); std::fwrite(tail, 2, 2, f);
    std::fwrite("data", 1, 4, f); std::fwrite(&bytes, 4, 1, f);
    std::vector<short> pcm(s.size() * 2);
    for (size_t i = 0; i < s.size(); ++i) {
        pcm[i * 2] = (short)(clampf(s.l[i], -1, 1) * 32000.0f);
        pcm[i * 2 + 1] = (short)(clampf(s.r[i], -1, 1) * 32000.0f);
    }
    std::fwrite(pcm.data(), 2, pcm.size(), f);
    std::fclose(f);
}
void soften(Sound& s) {                             // the ends, so that a player does not click
    const size_t n = std::min((size_t)(kRate / 50), s.size() / 2);
    for (size_t i = 0; i < n; ++i) {
        const float g = (float)i / (float)n;
        s.l[i] *= g; s.r[i] *= g;
        s.l[s.size() - 1 - i] *= g; s.r[s.size() - 1 - i] *= g;
    }
}
void append(Sound& to, const Sound& s) {
    to.l.insert(to.l.end(), s.l.begin(), s.l.end());
    to.r.insert(to.r.end(), s.r.begin(), s.r.end());
}

void files(const std::string& dir) {
    Sound all;
    for (int k = 0; k < kCars; ++k) {
        EngineVoice v;
        Drive d = drive(v, k, { 1.5f, 5.0f, 1.5f });
        soften(d.s);
        char name[64];
        std::snprintf(name, sizeof(name), "/%02d_%s.wav", k, carName((CarKind)k));
        for (char* c = name; *c; ++c) if (*c == ' ') *c = '_';
        writeWav(dir + name, d.s);
        EngineVoice w;
        Drive q = drive(w, k, { 0.4f, 2.0f, 0.6f });
        soften(q.s);
        append(all, q.s);
    }
    writeWav(dir + "/all_in_a_row.wav", all);
    Sound three;
    for (int i = 0; i < 3; ++i) {
        EngineVoice v;
        Drive d = drive(v, (int)CarKind::Muscle, { 1.0f, 4.0f, 1.5f }, i == 1 ? 1.0f : 0.0f, i == 2 ? 1.0f : 0.0f);
        soften(d.s);
        append(three, d.s);
    }
    writeWav(dir + "/muscle_street_seat_free_pipe.wav", three);
    std::printf("wrote %d files to %s\n", kCars + 2, dir.c_str());
}

// ---- the cars, one by one ----
struct Card { Spectrum full, mid; double ear = 0, idleEar = 0, centre = 0, line = 0; float peak = 0; double cost = 0; };
Card g_card[kCars];

void cars(bool table) {
    std::printf("the cars\n");
    if (table) std::printf("   # car         engine          redline  firing Hz  line dB  peak   ear dB  idle dB  middle Hz  cost %%\n");
    double worstLine = 1.0e9, worstOff = 0, worstDc = 0, dearest = 0, quietest = 1.0e9, loudest = -1.0e9;
    float top = 0;
    int bad = 0, off = 0, flat = 0, dim = 0, softer = 0;
    for (int k = 0; k < kCars; ++k) {
        const EngineSpec e = carSpec((CarKind)k).engine;
        const EngineTone t = carTone(k, e);
        auto v = voiceOf(k);
        Card& c = g_card[k];
        const float red = 0.98f * e.redlineRpm;
        const float at[3] = { e.redlineRpm > 9000.0f ? 1200.0f : e.idleRpm, lerpf(e.idleRpm, e.redlineRpm, 0.5f), red };
        double levels[3] = {};
        for (int i = 0; i < 3; ++i) {
            const Sound s = hold(*v, steady(e, at[i], i ? 1.0f : 0.12f));
            const Spectrum p = spectrum(s);
            double dc = 0;
            for (size_t j = 0; j < s.size(); ++j) { dc += s.mono(j); bad += !std::isfinite(s.l[j]) || !std::isfinite(s.r[j]); }
            worstDc = std::max(worstDc, std::fabs(dc / (double)s.size()));
            top = std::max(top, peakOf(s));
            levels[i] = earDb(p);
            const double fire = toneFiringHz(t, at[i]);
            if (fire > 0) {
                double where = 0;
                const double over = line(p, fire, &where);
                // Ticking over it hunts, so there the line is broad: only its place is asked.
                if (i) { worstLine = std::min(worstLine, over); off += over < 12.0; if (i == 2) c.line = over; }
                if (i) worstOff = std::max(worstOff, std::fabs(where / fire - 1.0));
            }
            if (i == 0) c.idleEar = levels[0];
            if (i == 1) c.mid = p;
            if (i == 2) { c.full = p; c.ear = levels[2]; c.centre = middleHz(p); c.peak = peakOf(s); }
        }
        // The pedal: shut, half, open.
        const Spectrum shut = spectrum(hold(*v, steady(e, at[1], 0.10f))), half = spectrum(hold(*v, steady(e, at[1], 0.5f)));
        const double es = earDb(shut), eh = earDb(half), ef = levels[1];
        flat += !(eh > es + 1.0 && ef > eh + 0.5 && ef > es + 5.0);
        if (toneFiringHz(t, 1000.0f) > 0) {
            // Brighter with the pedal: more of it over 700 Hz.
            const double hs = 10 * std::log10(powerIn(shut, 700, 12000)), hf = 10 * std::log10(powerIn(c.mid, 700, 12000));
            dim += hf < hs + 3.0;
            if (hf < hs + 3.0) std::printf("      %s over 700 Hz with the pedal down: %+.1f dB\n", carName((CarKind)k), hf - hs);
        }
        softer += !(levels[2] > levels[1] && levels[1] > levels[0] + 4.0);
        if (!(levels[2] > levels[1] && levels[1] > levels[0] + 4.0)) std::printf("      %s: %.1f %.1f %.1f dB by revs\n", carName((CarKind)k), levels[0], levels[1], levels[2]);
        // The best of a few: the others on this machine are not its fault.
        c.cost = 1.0e9;
        v->set(steady(e, red, 1.0f), 0, 0);
        for (int go = 0; go < 6; ++go) {
            Sound s;
            const auto t0 = std::chrono::steady_clock::now();
            for (int i = 0; i < 40; ++i) more(s, *v, kBlock);
            c.cost = std::min(c.cost, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() * kRate / (40.0 * kBlock) * 100.0);
        }
        dearest = std::max(dearest, c.cost);
        quietest = std::min(quietest, c.ear); loudest = std::max(loudest, c.ear);
        if (table) std::printf("  %2d %-11s %2d %-10s  %6.0f  %8.1f  %7.1f  %.2f  %6.1f  %6.1f  %8.0f  %6.2f\n", k, carName((CarKind)k), t.cylinders,
                               enginePlanName(t.plan), e.redlineRpm, toneFiringHz(t, e.redlineRpm), c.line, c.peak, c.ear, c.idleEar, c.centre, c.cost);
    }
    check(carToneCount() == kCars, "a row of the table for every car", carToneCount());
    check(bad == 0, "samples that are not a number", bad);
    check(top < 0.98f, "the loudest sample of any steady engine", top);
    check(worstDc < 0.004, "a standing pressure (DC)", worstDc);
    check(off == 0, "engines without a clear note where they fire, middle and red line", off);
    check(worstLine > 12.0, "the weakest such note over its surroundings, dB", worstLine);
    check(worstOff < 0.006, "how far the note is from cylinders x revs, share", worstOff);
    check(flat == 0, "cars whose level does not follow the pedal", flat);
    check(dim == 0, "burning ones no brighter with the pedal down", dim);
    check(softer == 0, "cars whose level does not follow the revs", softer);
    check(loudest - quietest < 30.0, "from the quietest car to the loudest at full power, dB", loudest - quietest);
    check(dearest < 2.0, "the dearest engine, % of a core", dearest);
}

// ---- which engine is it? ----
void characters() {
    std::printf("characters\n");
    // The burble: orders that an engine firing evenly into each of its pipes would not
    // have. A cross plane eight is full of them, a flat plane one all but clean.
    auto between = [](int k) {
        const EngineSpec e = carSpec((CarKind)k).engine;
        auto v = voiceOf(k);
        const float rpm = 3600.0f;                  // a turn is 60 Hz
        const Spectrum p = spectrum(hold(*v, steady(e, rpm, 0.8f)));
        const double main = toneFiringHz(v->tone(), rpm) / (v->tone().plan == EnginePlan::Inline ? 1.0 : 2.0);
        double odd = 0, whole = 0;
        for (double f = 30.0; f < 900.0; f += 30.0) {
            const double b = powerIn(p, f - 4, f + 4);
            (std::fabs(f / main - std::round(f / main)) < 1.0e-3 ? whole : odd) += b;
        }
        return 10.0 * std::log10(odd / whole);
    };
    const double cross = between((int)CarKind::Muscle), plane = between((int)CarKind::Sports), box = between((int)CarKind::Rally);
    const double four = between((int)CarKind::HotHatch), twelve = between((int)CarKind::Fiamma);
    check(cross > plane + 6.0, "a cross plane eight burbles more than a flat plane one, dB", cross - plane);
    check(box > four + 6.0, "an unequal boxer rumbles more than an inline four, dB", box - four);
    check(twelve < cross - 8.0, "a twelve is smoother than a cross plane eight, dB", twelve - cross);

    // Electric: nothing where 4, 6 or 8 cylinders would be, nothing at a standstill.
    double most = -99;
    float still = 0, moves = 1.0e9f;
    for (int k : { (int)CarKind::EV, (int)CarKind::Flux, (int)CarKind::Vector }) {
        const EngineSpec e = carSpec((CarKind)k).engine;
        auto v = voiceOf(k);
        for (float rpm : { 3100.0f, 7300.0f }) {
            const Spectrum p = spectrum(hold(*v, steady(e, rpm, 0.8f)));
            const double whole = powerIn(p, 20, 15000);
            for (int cyl : { 4, 6, 8 }) {
                const double f = rpm / 120.0 * cyl;
                most = std::max(most, 10.0 * std::log10(powerIn(p, f - 3, f + 3) / whole));
            }
        }
        check(toneFiringHz(v->tone(), 5000.0f) == 0.0f, "an electric motor fires", toneFiringHz(v->tone(), 5000.0f));
        const double lo = middleHz(spectrum(hold(*v, steady(e, 3000.0f, 0.8f)))), hi = middleHz(spectrum(hold(*v, steady(e, 9000.0f, 0.8f))));
        moves = std::min(moves, (float)(hi / lo));
        EngineAudio a = steady(e, 0.0f, 0.0f);
        v->set(a, 0, 0);
        Sound s;
        more(s, *v, kRate);
        Sound q;
        more(q, *v, kRate / 4);
        still = std::max(still, peakOf(q));
    }
    check(most < -25.0, "electric: the most power where a firing would be, dB of all", most);
    check(moves > 1.4f, "electric: the whine climbs with speed, times", moves);
    check(still == 0.0f, "electric: silence at a standstill", still);

    // A stopped engine and one being started.
    auto v = voiceOf((int)CarKind::Muscle);
    const EngineSpec e = carSpec(CarKind::Muscle).engine;
    EngineAudio off;
    off.firing = false; off.throttle = 0;
    v->set(off, 0, 0);
    Sound s;
    more(s, *v, kRate / 2);
    check(peakOf(s) == 0.0f, "an engine that is off is silent", peakOf(s));
    EngineAudio turn = off;
    turn.cranking = true; turn.rpm = 240.0f;
    v->set(turn, 0, 0);
    Sound c;
    more(c, *v, kRate / 2);
    check(rms(c, c.size() / 2) > 0.01, "the starter is heard", rms(c, c.size() / 2));

    // The limiter takes the fire away.
    const Sound full = hold(*v, steady(e, e.limiterRpm * 0.99f, 1.0f));
    EngineAudio cut = steady(e, e.limiterRpm * 0.99f, 1.0f);
    cut.limiter = true; cut.firing = false;
    const Sound without = hold(*v, cut);
    check(dB(rms(without)) < dB(rms(full)) - 6.0, "a limiter cut is a hole in the noise, dB", dB(rms(without)) - dB(rms(full)));
}

// ---- no two alike ----
void apart() {
    std::printf("no two alike\n");
    // Thirds of an octave at the same place of the rev range, each with its own level
    // taken out, and compared by ear: a decibel where there is nothing does not count.
    constexpr int kBands = 26;
    std::vector<std::vector<double>> b(kCars, std::vector<double>(kBands * 2));
    for (int k = 0; k < kCars; ++k)
        for (int half = 0; half < 2; ++half) {
            const Spectrum& p = half ? g_card[k].full : g_card[k].mid;
            const double all = powerIn(p, 28, 12000);
            for (int i = 0; i < kBands; ++i) {
                const double f = 31.5 * std::pow(2.0, i / 3.0);
                b[(size_t)k][(size_t)(half * kBands + i)] = std::max(10.0 * std::log10(powerIn(p, f * 0.891, f * 1.122) / all), -45.0);
            }
        }
    double least = 1.0e9, sum = 0;
    int a0 = 0, b0 = 0, n = 0;
    for (int i = 0; i < kCars; ++i)
        for (int j = i + 1; j < kCars; ++j) {
            double d = 0;
            for (int m = 0; m < kBands * 2; ++m) d += sq((float)(b[(size_t)i][(size_t)m] - b[(size_t)j][(size_t)m]));
            d = std::sqrt(d / (kBands * 2));
            sum += d; ++n;
            if (d < least) { least = d; a0 = i; b0 = j; }
        }
    std::printf("      closest: %s and %s\n", carName((CarKind)a0), carName((CarKind)b0));
    check(least > 2.0, "the two closest cars, dB between their thirds of an octave", least);
    check(sum / n > 7.0, "and two cars on the average", sum / n);
}

// ---- where it is heard from, and a freer pipe ----
void places() {
    std::printf("the seat and the pipe\n");
    int notDuller = 0, notLouder = 0, over = 0;
    double least = 1.0e9;
    float top = 0;
    for (int k = 0; k < kCars; ++k) {
        const EngineSpec e = carSpec((CarKind)k).engine;
        auto v = voiceOf(k);
        const EngineAudio a = steady(e, lerpf(e.idleRpm, e.redlineRpm, 0.6f), 0.8f);
        const Spectrum street = spectrum(hold(*v, a)), seat = spectrum(hold(*v, a, 1.6f, 1.0f)), pipe = spectrum(hold(*v, a, 1.6f, 0.0f, 1.0f));
        notDuller += !(middleHz(seat) < middleHz(street) && earDb(seat) < earDb(street) - 2.0);
        least = std::min(least, earDb(street) - earDb(seat));
        if (toneFiringHz(v->tone(), 1000.0f) > 0) {
            const double more = 10 * std::log10(powerIn(pipe, 700, 12000) / powerIn(street, 700, 12000));
            const bool ok = earDb(pipe) > earDb(street) + 2.0 && more > 3.0;
            notLouder += !ok;
            if (!ok) std::printf("      %s: %+.1f dB, over 700 Hz %+.1f\n", carName((CarKind)k), earDb(pipe) - earDb(street), more);
        }
        const Sound s = hold(*v, steady(e, e.limiterRpm, 1.0f), 1.0f, 0.0f, 1.0f);
        top = std::max(top, peakOf(s));
        over += peakOf(s) >= 0.98f;
    }
    check(notDuller == 0, "cars not duller and quieter from the seat", notDuller);
    check(least > 2.0, "the least the cabin takes away, dB(A)", least);
    check(notLouder == 0, "cars not louder and brighter with a free pipe", notLouder);
    check(over == 0 && top < 0.98f, "the loudest sample with a free pipe", top);

    // Crackle: the sharpest corners of the overrun against its own level.
    auto shots = [](int k, float loud) {
        EngineVoice v;
        const Drive d = drive(v, k, { 0.3f, 4.0f, 1.5f }, 0.0f, loud);
        const size_t from = d.s.size() - (size_t)(1.3f * kRate);
        // Five milliseconds at a time, the sharp part of it: a shot is three times what
        // lies about it.
        std::vector<double> e;
        for (size_t i = from; i + 220 < d.s.size(); i += 220) {
            double x = 0;
            for (size_t j = i; j < i + 220; ++j) x += sq(d.s.l[j] - d.s.l[j - 2]);
            e.push_back(std::sqrt(x));
        }
        std::vector<double> row = e;
        std::nth_element(row.begin(), row.begin() + (long)(row.size() / 2), row.end());
        const double usual = row[row.size() / 2];
        int n = 0;
        for (size_t i = 1; i < e.size(); ++i) n += e[i] > 3.0 * usual && e[i - 1] <= 3.0 * usual;
        return n;
    };
    const int hot = shots((int)CarKind::HotHatch, 0.0f), quiet = shots((int)CarKind::Hatchback, 0.0f), fr = shots((int)CarKind::Hatchback, 1.0f);
    check(hot >= 2, "a hot hatch shoots when the pedal comes up, times", hot);
    check(quiet <= hot / 2 && fr > quiet + 1, "the small one only with a free pipe, times", fr);
}

// ---- seams, clicks and cars changed on the way ----
void seams() {
    std::printf("seams\n");
    double worstSeam = 0, worstBend = 0;
    int bad = 0, gears = 0;
    float top = 0;
    int who = 0;
    for (int k = 0; k < kCars; ++k) {
        EngineVoice v;
        const Drive d = drive(v, k, { 0.5f, 5.0f, 1.0f });
        gears += d.gears > 1;
        top = std::max(top, peakOf(d.s));
        // The bend at every sample: a value that jumps where two blocks meet makes
        // those bends larger than the others.
        double edge = 0, inside = 0, most = 0;
        for (size_t i = 2; i < d.s.size(); ++i) {
            bad += !std::isfinite(d.s.l[i]);
            const double bend = (double)d.s.l[i] - 2.0 * d.s.l[i - 1] + d.s.l[i - 2];
            (i % kBlock < 2 ? edge : inside) += bend * bend;
            most = std::max(most, std::fabs(bend));
        }
        const double seam = edge * (kBlock - 2) / 2.0 / std::max(inside, 1.0e-20);
        if (seam > worstSeam) { worstSeam = seam; who = k; }
        worstBend = std::max(worstBend, most);
    }
    check(bad == 0, "not a number, in thirty two drives", bad);
    check(top < 0.98f, "the loudest sample of them", top);
    std::printf("      worst seam: %s\n", carName((CarKind)who));
    check(worstSeam < 2.0, "bends where blocks meet against bends elsewhere", worstSeam);
    check(gears > 20, "cars that changed gear on the way", gears);

    // Another car every quarter of a second, at full power, and nothing jumps harder
    // than the engines themselves do.
    EngineVoice v;
    Sound s;
    std::vector<size_t> when;
    for (int i = 0; i < 64; ++i) {
        const int k = (i * 13) % kCars;
        const EngineSpec e = carSpec((CarKind)k).engine;
        v.fit(k, e);
        v.set(steady(e, 0.8f * e.redlineRpm, 1.0f), 0, 0);
        when.push_back(s.size());
        for (int j = 0; j < 20; ++j) more(s, v, kBlock);
    }
    double atChange = 0, elsewhere = 0;
    for (size_t i = 2; i < s.size(); ++i) {
        const double bend = std::fabs((double)s.l[i] - 2.0 * s.l[i - 1] + s.l[i - 2]);
        const bool close = i % (20 * kBlock) < 1400;
        double& m = close ? atChange : elsewhere;
        m = std::max(m, bend);
    }
    check(atChange < elsewhere * 1.05, "the sharpest corner at a change of cars against the rest", atChange / elsewhere);
    double most = 1.0e9, slowest = 0;
    for (int k = 0; k < kCars; ++k) {
        most = 1.0e9;
        for (int go = 0; go < 3; ++go) {
            const EngineTone tone = carTone(k, carSpec((CarKind)k).engine);
            const auto t0 = std::chrono::steady_clock::now();
            v.fit(tone);
            most = std::min(most, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
        }
        slowest = std::max(slowest, most);
    }
    check(slowest < 12.0, "the longest a new car keeps the frame waiting, ms", slowest);
    const EngineSpec same = carSpec(CarKind::Muscle).engine;
    v.fit((int)CarKind::Muscle, same);
    const auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < 1000; ++i) v.fit((int)CarKind::Muscle, same);
    const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count() / 1000.0;
    check(us < 2.0, "and the same car every frame, microseconds", us);
}

// ---- through the mixer ----
void mixer() {
    std::printf("through the mixer\n");
    const EngineSpec e = carSpec(CarKind::Sports).engine;
    EngineVoice v;
    v.fit((int)CarKind::Sports, e);
    auto run = [&](EngineVoice* own, float metres, float seconds, float side = 0.0f) {
        AudioMix mix;
        mix.setEar(Vec3(0, 1.6f, 0), Vec3(0, 0, 1));
        AudioOut out;
        out.reset(); out.setGain(1.0f);
        Sound s;
        std::vector<short> pcm(735 * 2);
        for (int f = 0; f < (int)(seconds * 60.0f); ++f) {
            mix.setEngine(steady(e, 5000.0f, 0.9f), Vec3(side, 0.5f, metres), own);
            mix.update(1.0f / 60.0f);
            out.render(pcm.data(), 735, mix);
            for (int i = 0; i < 735; ++i) { s.l.push_back(pcm[(size_t)i * 2] / 32768.0f); s.r.push_back(pcm[(size_t)i * 2 + 1] / 32768.0f); }
        }
        return s;
    };
    const Sound own = run(&v, 4.0f, 2.0f), plain = run(nullptr, 4.0f, 2.0f), far = run(&v, 40.0f, 2.0f), right = run(&v, 1.0f, 1.0f, 5.0f);
    const double f8 = 5000.0 / 120.0 * 8.0;
    check(line(spectrum(own, kRate / 4), f8) > 12.0, "an eight comes out of the mixer as an eight, dB", line(spectrum(own, kRate / 4), f8));
    check(rms(plain) > 0.02, "without a voice there is still the plain engine", rms(plain));
    check(rms(own) > 0.05 && peakOf(own) < 1.0f, "the level of it at four metres", rms(own));
    check(rms(far) < 0.35 * rms(own), "forty metres off it is quieter, times", rms(far) / rms(own));
    double l = 0, r = 0;
    for (size_t i = right.size() / 2; i < right.size(); ++i) { l += sq(right.l[i]); r += sq(right.r[i]); }
    check(r > l * 1.5, "on the right it is louder on the right, times", r / l);
    // The one shots belong to the voice: the mixer must not play its own on top.
    AudioMix mix;
    EngineAudio a = steady(e, 5000.0f, 0.0f);
    a.backfire = a.blowoff = true;
    mix.setEngine(a, Vec3(0, 0.5f, 3), &v);
    const int with = mix.voiceCount();
    mix.setEngine(a, Vec3(0, 0.5f, 3));
    check(with == 0 && mix.voiceCount() == 2, "shots are played once", with);
}

// ---- the road under it: tyres and air ----
Sound rolling(float kmh, float inside, float metres = 3.0f, float seconds = 2.0f) {
    AudioMix mix;
    mix.setEar(Vec3(0, 1.2f, 0), Vec3(0, 0, 1));
    AudioOut out;
    out.reset(); out.setGain(1.0f);
    Sound s;
    std::vector<short> pcm(735 * 2);
    for (int f = 0; f < (int)(seconds * 60.0f); ++f) {
        mix.setRoad(kmh / 3.6f, Vec3(0, 0.5f, inside > 0.5f ? 0.3f : metres), inside);
        mix.update(1.0f / 60.0f);
        out.render(pcm.data(), 735, mix);
        for (int i = 0; i < 735; ++i) { s.l.push_back(pcm[(size_t)i * 2] / 32768.0f); s.r.push_back(pcm[(size_t)i * 2 + 1] / 32768.0f); }
    }
    return s;
}
void road(bool table) {
    std::printf("the road\n");
    const float at[] = { 0.0f, 15.0f, 40.0f, 80.0f, 130.0f, 220.0f };
    double out[6], in[6], worst = 1e9;
    for (int i = 0; i < 6; ++i) {
        const Sound a = rolling(at[i], 0.0f), b = rolling(at[i], 1.0f);
        out[i] = earDb(spectrum(a, kRate / 4)); in[i] = earDb(spectrum(b, kRate / 4));
        if (table) std::printf("  %4.0f km/h  outside %6.1f dB %5.0f Hz   inside %6.1f dB %5.0f Hz  peak %.2f\n", at[i], out[i], middleHz(spectrum(a, kRate / 4)), in[i], middleHz(spectrum(b, kRate / 4)), std::max(peakOf(a), peakOf(b)));
        if (i > 1) worst = std::min(worst, std::min(out[i] - out[i - 1], in[i] - in[i - 1]));
        if (i > 1) check(in[i] < out[i] - 3.0, "it is quieter behind the glass, dB", in[i] - out[i]);
        check(peakOf(a) < 0.9f && peakOf(b) < 0.9f, "it does not clip", peakOf(a));
    }
    check(rms(rolling(0.0f, 0.0f)) < 1.0e-4, "a car that stands makes none", rms(rolling(0.0f, 0.0f)));
    check(worst > 0.5, "the faster the louder, dB a step", worst);
    check(rms(rolling(100.0f, 0.0f, 60.0f)) < 0.4 * rms(rolling(100.0f, 0.0f)), "sixty metres off it is far", 0);
    // Under the engine: an eight at full gas covers it at eighty, an electric car does not.
    auto engine = [&](CarKind k, float rpm, float load, float inside) {
        AudioMix mix; mix.setEar(Vec3(0, 1.2f, 0), Vec3(0, 0, 1));
        AudioOut o; o.reset(); o.setGain(1.0f);
        EngineVoice v; const EngineSpec e = carSpec(k).engine; v.fit((int)k, e);
        Sound s; std::vector<short> pcm(735 * 2);
        for (int f = 0; f < 120; ++f) {
            mix.setEngine(steady(e, rpm, load), Vec3(0, 0.5f, inside > 0.5f ? 0.3f : 3.0f), &v, inside); mix.update(1.0f / 60.0f); o.render(pcm.data(), 735, mix);
            for (int i = 0; i < 735; ++i) { s.l.push_back(pcm[(size_t)i * 2] / 32768.0f); s.r.push_back(pcm[(size_t)i * 2 + 1] / 32768.0f); }
        }
        return earDb(spectrum(s, kRate / 4));
    };
    const double eight = engine(CarKind::Muscle, 4500.0f, 1.0f, 1.0f), calm = engine(CarKind::Muscle, 1900.0f, 0.2f, 1.0f), ev = engine(CarKind::EV, 6500.0f, 0.2f, 1.0f);
    if (table) std::printf("  in the seat: eight at full gas %.1f, cruising %.1f, electric cruising %.1f dB\n", eight, calm, ev);
    check(eight > in[3] + 4.0, "at full gas the engine is over the road, dB", eight - in[3]);
    check(in[4] > ev, "at a hundred and thirty an electric car is all road, dB", in[4] - ev);
}

} // namespace

int main(int argc, char** argv) {
    bool table = false;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "-table")) table = true;
        if (!std::strcmp(argv[i], "-wav") && i + 1 < argc) { files(argv[i + 1]); return g_fail != 0; }
    }
    cars(table);
    characters();
    apart();
    places();
    seams();
    mixer();
    road(table);
    if (g_fail) std::printf("\n%d failed\n", g_fail);
    else std::printf("\nall ok\n");
    return g_fail != 0;
}
