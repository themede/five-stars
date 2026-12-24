// CityRadioSynth.cpp - the instruments of the stations: waves with a filter, plucked
// strings, struck bars, a tine piano, throats, and thirty drums recorded once at the
// start out of sines and noise. Everything is worked out a block at a time; within a
// block only phases, delay lines and filters move.
#include "CityRadioKit.h"
#include <algorithm>
#include <cstring>

namespace pm {
namespace cityradio {
namespace {
constexpr int kSize = 1024, kLevels = 10;
enum Wave : int { WSaw = 0, WPulse, WReed, WBow, WHammer, WWire, WBarsDark, WBarsFull, WGlottis, WPipe, WCount };

float harmonic(Wave w, int n) {
    const float x = (float)n;
    switch (w) {
    case WSaw:     return 1.0f / x;
    case WPulse:   return std::sin(3.14159265f * x * 0.27f) / x;
    case WReed:    return (1.0f + 1.6f * std::exp(-0.25f * (x - 3.5f) * (x - 3.5f))) / x * (n == 2 ? 0.55f : 1.0f);
    case WBow:     return (n & 1 ? 1.0f : 0.72f) / x;
    case WHammer:  return 1.0f / std::pow(x, 1.7f);
    case WWire:    return n % 7 == 0 ? 0.0f : (n == 1 ? 0.4f : 1.0f) / std::pow(x, 1.05f);
    // Drawbars, counted from an octave below the key: 16', 8', 5 1/3', 4' ...
    case WBarsDark: return n == 1 ? 0.8f : n == 2 ? 1.0f : n == 3 ? 0.75f : n == 4 ? 0.12f : 0.0f;
    case WBarsFull: return n == 1 ? 0.7f : n == 2 ? 1.0f : n == 3 ? 0.5f : n == 4 ? 0.7f : n == 6 ? 0.4f : n == 8 ? 0.45f : n == 10 ? 0.2f : n == 12 ? 0.25f : n == 16 ? 0.3f : 0.0f;
    case WGlottis: return 1.0f / std::pow(x, 1.45f);
    case WPipe:    return n == 1 ? 1.0f : n == 2 ? 0.28f : n == 3 ? 0.12f : n == 4 ? 0.04f : n == 5 ? 0.02f : 0.0f;
    default:       return 0.0f;
    }
}

struct Sound { int at = 0, n = 0; };
}

struct Tables {
    std::vector<float> wave;                     // WCount * kLevels * (kSize + 1)
    std::vector<float> drum;
    Sound sound[kDrums];
    const float* at(int w, float f) const {      // the table with nothing above hearing in it
        int l = 0;
        while (l < kLevels - 1 && f * (float)(512 >> l) > 19000.0f) ++l;
        return &wave[(size_t)((w * kLevels + l) * (kSize + 1))];
    }
    Tables();
private:
    void cook(Drum d);
};

Tables::Tables() {
    std::vector<float> sine((size_t)kSize);
    for (int i = 0; i < kSize; ++i) sine[(size_t)i] = (float)std::sin(6.283185307179586 * i / kSize);
    wave.assign((size_t)(WCount * kLevels * (kSize + 1)), 0.0f);
    for (int w = 0; w < WCount; ++w) {
        float even = 1.0f;
        for (int l = 0; l < kLevels; ++l) {
            float* t = &wave[(size_t)((w * kLevels + l) * (kSize + 1))];
            for (int n = 1; n <= (512 >> l); ++n) {
                const float a = harmonic((Wave)w, n);
                if (std::fabs(a) < 1e-5f) continue;
                for (int i = 0; i < kSize; ++i) t[i] += a * sine[(size_t)(i * n & (kSize - 1))];
            }
            if (l == 0) {
                double sum = 0;
                for (int i = 0; i < kSize; ++i) sum += t[i] * t[i];
                even = 0.3f / (float)std::sqrt(sum / kSize);
            }
            for (int i = 0; i < kSize; ++i) t[i] *= even;
            t[kSize] = t[0];
        }
    }
    drum.reserve(1 << 20);
    for (int d = 0; d < kDrums; ++d) cook((Drum)d);
}

// One hit of each drum. `out` runs from the first sample; the last twentieth fades.
void Tables::cook(Drum d) {
    Rng r(900u + (uint32_t)d);
    std::vector<float> y;
    auto take = [&](float seconds) { y.assign((size_t)(seconds * kRate), 0.0f); };
    auto t = [](size_t i) { return (float)i / (float)kRate; };
    // A skin: a sine that falls from f1 to f0.
    auto skin = [&](float f0, float f1, float fall, float ring, float gain) {
        float p = 0;
        for (size_t i = 0; i < y.size(); ++i) {
            p = wrap01(p + (f0 + (f1 - f0) * std::exp(-t(i) / fall)) / kRate);
            y[i] += gain * sin1(p) * std::exp(-t(i) / ring) * std::fmin(1.0f, t(i) * 1500.0f);
        }
    };
    auto hiss = [&](float hz, float q, int kind, float rise, float ring, float gain, float from = 0.0f) {
        Low2 f; f.set(hz, q);
        for (size_t i = (size_t)(from * kRate); i < y.size(); ++i) {
            const float s = t(i) - from, n = r.white(), v = kind == 0 ? f.low(n) : kind == 1 ? f.band(n) : f.high(n);
            y[i] += gain * v * std::fmin(1.0f, s / rise) * std::exp(-s / ring);
        }
    };
    // Six square waves that agree about nothing: a plate of bronze.
    auto plate = [&](float base, float hp, float ring, float gain) {
        static const float kRatio[6] = { 1.0f, 1.342f, 1.2312f, 1.6532f, 1.9523f, 2.1523f };
        float p[6] = {};
        Low2 f; f.set(hp, 0.8f);
        for (size_t i = 0; i < y.size(); ++i) {
            float s = 0;
            for (int k = 0; k < 6; ++k) { p[k] = wrap01(p[k] + base * kRatio[k] / kRate); s += p[k] < 0.5f ? 1.0f : -1.0f; }
            y[i] += gain * 0.2f * f.high(s) * std::exp(-t(i) / ring) * std::fmin(1.0f, t(i) * 2000.0f);
        }
    };
    float peak = 0.8f;
    switch (d) {
    case Drum::KickFelt:   take(.28f); skin(58, 95, .02f, .07f, 1); hiss(900, .7f, 0, .001f, .006f, .5f); peak = .7f; break;
    case Drum::KickDry:    take(.30f); skin(62, 160, .018f, .08f, 1); hiss(2400, .7f, 0, .001f, .005f, .6f); break;
    case Drum::KickClub:   take(.36f); skin(52, 210, .022f, .11f, 1); hiss(3600, .8f, 1, .001f, .004f, .7f); break;
    case Drum::KickThud:   take(.50f); skin(47, 130, .03f, .15f, 1); hiss(500, .7f, 0, .001f, .012f, .5f); break;
    case Drum::SnareWire:  take(.26f); skin(195, 240, .01f, .05f, .6f); hiss(3800, .6f, 1, .001f, .07f, 1.1f); break;
    case Drum::SnareFat:   take(.34f); skin(172, 230, .012f, .08f, .9f); hiss(2600, .5f, 1, .001f, .10f, 1.3f); break;
    case Drum::SnareDust:  take(.30f); skin(160, 210, .012f, .07f, 1); hiss(1900, .6f, 1, .002f, .085f, 1.4f); break;
    case Drum::Clap:       take(.34f); for (int k = 0; k < 3; ++k) hiss(1350, 1.4f, 1, .001f, .008f, 1, .011f * (float)k); hiss(1250, 1.0f, 1, .001f, .075f, .8f, .034f); break;
    case Drum::Rim:        take(.09f); skin(1650, 1750, .01f, .012f, .7f); skin(480, 520, .01f, .016f, .6f); hiss(3000, .8f, 1, .001f, .004f, .6f); peak = .6f; break;
    case Drum::Brush:      take(.24f); hiss(3600, .5f, 1, .05f, .06f, 1); peak = .35f; break;
    case Drum::Hat:        take(.08f); plate(420, 7200, .018f, 1); hiss(8500, .7f, 2, .001f, .014f, .5f); peak = .45f; break;
    case Drum::HatOpen:    take(.48f); plate(420, 6800, .13f, 1); hiss(8000, .7f, 2, .001f, .12f, .45f); peak = .45f; break;
    case Drum::HatFoot:    take(.09f); plate(400, 5200, .022f, 1); peak = .35f; break;
    case Drum::Ride:       take(1.3f); plate(318, 5600, .34f, .8f); hiss(7000, .6f, 2, .001f, .16f, .25f); skin(3150, 3150, 1, .05f, .30f); peak = .42f; break;
    case Drum::RideBell:   take(1.2f); plate(330, 4200, .30f, .5f); skin(1046, 1046, 1, .30f, .4f); skin(2715, 2715, 1, .22f, .4f); peak = .45f; break;
    case Drum::Crash:      take(2.2f); plate(287, 3600, .55f, .7f); hiss(5200, .5f, 2, .002f, .50f, .8f); peak = .6f; break;
    case Drum::TomHigh:    take(.45f); skin(168, 215, .03f, .13f, 1); hiss(1500, .7f, 0, .001f, .01f, .4f); break;
    case Drum::TomLow:     take(.60f); skin(98, 135, .04f, .18f, 1); hiss(1200, .7f, 0, .001f, .01f, .4f); break;
    case Drum::Conga:      take(.42f); skin(228, 246, .02f, .12f, 1); hiss(1300, .8f, 1, .001f, .008f, .7f); break;
    case Drum::CongaSlap:  take(.16f); skin(330, 420, .008f, .025f, .6f); hiss(2300, 1.2f, 1, .001f, .018f, 1.3f); break;
    case Drum::Tumba:      take(.50f); skin(168, 182, .02f, .15f, 1); hiss(900, .8f, 1, .001f, .008f, .6f); break;
    case Drum::TimbaleHigh:take(.40f); skin(415, 440, .01f, .08f, .8f); skin(690, 690, 1, .06f, .4f); hiss(4200, .7f, 1, .001f, .03f, .6f); break;
    case Drum::TimbaleLow: take(.45f); skin(298, 318, .01f, .10f, .8f); skin(505, 505, 1, .07f, .4f); hiss(3600, .7f, 1, .001f, .03f, .6f); break;
    case Drum::Cowbell:
    case Drum::Campana: {
        take(.34f);
        const float a = d == Drum::Cowbell ? 562.0f : 418.0f, b = 1.504f * a;
        float p = 0, q = 0;
        Low2 f; f.set(1.7f * a, 1.6f);
        for (size_t i = 0; i < y.size(); ++i) {
            p = wrap01(p + a / kRate); q = wrap01(q + b / kRate);
            y[i] = f.band((p < .5f ? .5f : -.5f) + (q < .5f ? .5f : -.5f)) * (0.7f * std::exp(-t(i) / .02f) + 0.5f * std::exp(-t(i) / .08f)) * std::fmin(1.0f, t(i) * 2000.0f);
        }
        peak = .6f; break;
    }
    case Drum::Clave:      take(.12f); skin(2480, 2500, .01f, .022f, 1); skin(3710, 3710, 1, .008f, .2f); peak = .6f; break;
    case Drum::Guiro:      take(.24f); for (int k = 0; k < 13; ++k) hiss(3200 + 90.0f * (float)k, 2.2f, 1, .001f, .0035f, .5f + .04f * (float)k, .015f * (float)k); peak = .35f; break;
    case Drum::Shaker:     take(.10f); hiss(6400, .8f, 1, .018f, .018f, 1); peak = .3f; break;
    case Drum::Tambourine: take(.24f); hiss(7600, 1.6f, 1, .001f, .045f, 1); skin(5230, 5230, 1, .06f, .15f); skin(6970, 6970, 1, .05f, .15f); peak = .4f; break;
    default: {                                   // Crackle: two seconds of an old record's own opinion
        take(2.0f);
        Low2 f; f.set(2600, .8f);
        for (size_t i = 0; i < y.size(); ++i) {
            float n = 0.012f * r.white();
            if (r.chance(9.0f / kRate)) n += r.in(-1, 1) * r.unit();
            else if (r.chance(60.0f / kRate)) n += 0.18f * r.in(-1, 1);
            y[i] = f.low(n);
        }
        peak = .5f;
    }
    }
    float top = 1e-6f;
    for (float v : y) top = std::max(top, std::fabs(v));
    const size_t fade = y.size() / 20;
    sound[(int)d] = { (int)drum.size(), (int)y.size() };
    for (size_t i = 0; i < y.size(); ++i) {
        const float edge = d == Drum::Crackle ? std::fmin(1.0f, (float)i / 400.0f) : 1.0f;
        drum.push_back(y[i] * peak / top * edge * std::fmin(1.0f, (float)(y.size() - i) / (float)fade));
    }
    drum.push_back(0.0f); drum.push_back(0.0f);
}

const Tables& tables() { static const Tables t; return t; }

// ---- instruments made of a wave, or two, and a filter -------------------------------------
namespace {
struct Patch {
    int   wave, over;                            // over: a second wave that dies away sooner; -1 none
    int   many; float cents;
    float a, d, s, r;                            // seconds; s 0: a struck thing, d its ringing
    float cutMul, cutAdd, cutEnv, cutFall, q;    // where the filter stands, and how it opens at the start
    float vib, vibRate, vibLate;                 // cents, Hz, seconds before it comes
    float breath, scoop;                         // scoop: cents below, at the very start
};
const Patch& patch(Ins i) {
    static const Patch kNone  = { WSaw, -1, 1, 0, .01f, 1, 1, .1f, 4, 500, 0, .1f, .7f, 0, 5, 1, 0, 0 };
    static const Patch kFBass = { WSaw, WHammer, 1, 0, .004f, 1.1f, 0, .06f, 3.2f, 260, 2.4f, .09f, .8f, 0, 5, 1, 0, 0 };
    static const Patch kSBass = { WPulse, WSaw, 2, 5, .004f, 1.6f, .25f, .05f, 3.0f, 90, 2.4f, .13f, 1.3f, 0, 5, 1, 0, 0 };
    static const Patch kPiano = { WHammer, WWire, 2, 1.3f, .002f, 2.6f, 0, .10f, 9, 1500, .6f, .2f, .6f, 0, 5, 1, 0, 0 };
    static const Patch kOrgan = { WBarsDark, -1, 1, 0, .005f, 1, 1, .035f, 14, 2500, 0, .1f, .6f, 9, 6.4f, 0, 0, 0 };
    static const Patch kTrump = { WSaw, -1, 1, 0, .024f, .25f, .82f, .07f, 3.0f, 700, .9f, .10f, .8f, 13, 5.4f, .30f, .004f, 35 };
    static const Patch kSax   = { WReed, -1, 1, 0, .028f, .3f, .85f, .08f, 3.4f, 650, .7f, .12f, .9f, 15, 5.0f, .28f, .016f, 55 };
    static const Patch kBone  = { WSaw, -1, 1, 0, .034f, .3f, .85f, .09f, 2.6f, 420, .8f, .12f, .8f, 11, 5.0f, .35f, .004f, 45 };
    static const Patch kHorns = { WSaw, -1, 3, 8, .020f, .22f, .75f, .07f, 3.8f, 1300, 1.2f, .09f, .8f, 6, 5.2f, .4f, .003f, 30 };
    static const Patch kStrng = { WSaw, -1, 3, 11, .085f, 1, .95f, .30f, 2.6f, 2700, .2f, .3f, .6f, 9, 5.6f, .2f, 0, 0 };
    static const Patch kViola = { WBow, -1, 1, 0, .055f, .6f, .88f, .13f, 3.2f, 1700, .3f, .15f, .7f, 16, 5.7f, .22f, .006f, 12 };
    static const Patch kCello = { WBow, -1, 1, 0, .070f, .7f, .88f, .16f, 4.0f, 750, .3f, .18f, .8f, 13, 5.2f, .28f, .006f, 10 };
    static const Patch kFlute = { WPipe, -1, 1, 0, .045f, .5f, .9f, .09f, 6, 1500, 0, .1f, .6f, 13, 5.0f, .30f, .045f, 18 };
    static const Patch kPad   = { WSaw, -1, 3, 13, 1.3f, 2, .9f, 2.0f, 1.3f, 330, .6f, 3.0f, .8f, 5, .23f, 0, 0, 0 };
    switch (i) {
    case Ins::FingerBass: return kFBass; case Ins::SynthBass: return kSBass; case Ins::Piano: return kPiano;
    case Ins::Organ: return kOrgan; case Ins::Trumpet: return kTrump; case Ins::Sax: return kSax; case Ins::Bone: return kBone;
    case Ins::Horns: return kHorns; case Ins::Strings: return kStrng; case Ins::Violin: return kViola; case Ins::Cello: return kCello;
    case Ins::Flute: return kFlute; case Ins::Pad: return kPad; default: return kNone;
    }
}
bool isThroat(Ins i) { return i == Ins::VoiceF || i == Ins::VoiceM || i == Ins::Choir || i == Ins::Mouth; }
bool isPlucked(Ins i) { return i == Ins::Upright || i == Ins::Guitar || i == Ins::Chop; }
bool isBars(Ins i) { return i == Ins::Vibes || i == Ins::Bell; }

inline float look(const float* t, float phase) {
    const float x = phase * (float)kSize;
    const int i = (int)x;
    return t[i] + (t[i + 1] - t[i]) * (x - (float)i);
}
inline float after(int samples, float seconds) { return std::exp(-(float)samples / (seconds * (float)kRate)); }

// How long a struck string rings: low ones long, high ones short.
float ringing(float f, float at) { return at * std::pow(std::fmin(262.0f / f, 6.0f), 0.65f); }

// What each instrument has to be multiplied by for its middle notes to be equally loud.
struct Evens { float of[kIns]; Evens() { for (int i = 0; i < kIns; ++i) of[i] = (Ins)i == Ins::Drums ? 0.42f : 0.085f / std::max(bareLoudness((Ins)i), 1e-5f); } };
const Evens& evens() { static const Evens e; return e; }
}

float bareLoudness(Ins ins) {
    if (ins == Ins::Drums) return 1.0f;
    static const float kMiddle[kIns] = { 36, 36, 36, 60, 60, 60, 67, 74, 55, 64, 67, 60, 52, 62, 64, 69, 48, 74, 67, 55, 62, 55, 50, 0 };
    std::unique_ptr<Band> b(new Band);
    Part p; p.ins = ins; p.gain = -1.0f; p.send = 0.0f;           // below zero: bare, see strike()
    Note n; n.pitch = kMiddle[(int)ins]; n.vel = 0.7f; n.hold = kRate; n.art = VowelA;
    b->strike(n, p, 0);
    float l[kBlock], r[kBlock], was = 0, loudest = 0;
    double sum = 0;
    int count = 0;
    for (int k = 0; k < (ins == Ins::Pad ? 1400 : 500); ++k) {
        b->play(l, r, kBlock, 0.0f, 0.0f);
        // The ear makes little of the lowest octaves: weigh by a gentle high pass.
        for (int i = 0; i < kBlock; ++i) { was += 0.018f * (l[i] - was); const float v = l[i] - 0.75f * was; sum += v * v; }
        if (++count == 160) { loudest = std::max(loudest, (float)std::sqrt(sum / (count * kBlock))); sum = 0; count = 0; }
    }
    return loudest;
}

// ---- the band ---------------------------------------------------------------------------------
void Band::silence() {
    for (Voice& v : m_voice) v.ins = Ins::Count;
    for (bool& t : m_taken) t = false;
    m_room.clear();
}
int Band::playing() const {
    int n = 0;
    for (const Voice& v : m_voice) n += v.ins != Ins::Count;
    return n;
}

void Band::strike(const Note& n, const Part& p, int wait, int late) {
    if (late > 0 && (p.ins == Ins::Drums || isPlucked(p.ins) || isBars(p.ins) || n.hold - late < kRate / 5)) return;
    int line = -1;
    if (isPlucked(p.ins)) {
        for (int i = 0; i < kLines && line < 0; ++i) if (!m_taken[i]) line = i;
        if (line < 0) { ++dropped; return; }
    }
    Voice* v = nullptr;
    for (Voice& q : m_voice) if (q.ins == Ins::Count) { v = &q; break; }
    if (!v) { ++dropped; return; }
    *v = Voice{};
    v->ins = p.ins; v->wait = wait; v->hold = std::max(n.hold - late, 64); v->art = n.art;
    v->rng = Rng(m_serial++ * 7919u);
    v->vel = clampf(n.vel, 0.02f, 1.0f);
    v->f = clampf(midiHz(n.pitch), 16.0f, 9000.0f);
    const bool bare = p.gain < 0.0f;
    const float loud = (bare ? 1.0f : p.gain * evens().of[(int)p.ins]) * v->vel * (0.35f + 0.65f * v->vel) * 1.35f;
    const float a = 0.7853982f * (clampf(p.pan, -1.0f, 1.0f) + 1.0f);
    v->left = bare ? loud : loud * std::cos(a) * 1.4142f;
    v->right = bare ? loud : loud * std::sin(a) * 1.4142f;
    v->send = p.send;
    if (p.ins == Ins::Drums) {
        const Sound& s = tables().sound[std::min(std::max((int)n.pitch, 0), kDrums - 1)];
        v->pos = 0.0f; v->line = s.at; v->hold = s.n;
        v->step = v->art == 1 ? 1.0f : v->rng.in(0.985f, 1.015f);
        return;
    }
    const Patch& q = patch(p.ins);
    for (int k = 0; k < 3; ++k) {
        v->ph[k] = p.ins == Ins::Piano || isThroat(p.ins) || p.ins == Ins::Rhodes ? 0.0f : v->rng.unit();
        const float spread = p.ins == Ins::Choir ? 9.0f : q.cents;
        v->detune[k] = std::exp2((k == 0 ? 0.0f : k == 1 ? spread : -spread) / 1200.0f);
    }
    v->wob = v->rng.unit();
    v->bright = 1.0f;
    if (isBars(p.ins)) {
        static const float kVibes[4] = { 1.0f, 4.0f, 10.2f, 0.0f }, kBell[4] = { 1.0f, 2.0f, 3.01f, 5.43f };
        static const float kVibesLoud[4] = { 1.0f, 0.22f, 0.05f, 0.0f }, kBellLoud[4] = { 1.0f, 0.35f, 0.30f, 0.14f };
        const bool bell = p.ins == Ins::Bell;
        const float ring = ringing(v->f, bell ? 2.2f : 1.7f);
        for (int k = 0; k < 4; ++k) {
            const float f = v->f * (bell ? kBell[k] : kVibes[k]), loudK = (bell ? kBellLoud[k] : kVibesLoud[k]) * (k ? v->vel : 1.0f);
            if (f <= 0.0f || f > 16000.0f || loudK <= 0.0f) continue;
            const float w = 6.2831853f * f / kRate, e = std::exp(-1.0f / (ring / (1.0f + 1.4f * (float)k) * kRate));
            v->c1[k] = 2.0f * e * std::cos(w); v->c2[k] = -e * e;
            v->y1[k] = loudK * std::sin(w) * 0.5f;
        }
    }
    if (line >= 0) {
        // The pluck: noise, softer for a soft finger, put on the string at once.
        m_taken[line] = true;
        v->line = line;
        float* d = m_line[line];
        const float dull = p.ins == Ins::Upright ? 0.10f + 0.10f * v->vel : p.ins == Ins::Chop ? 0.5f + 0.4f * v->vel : 0.35f + 0.4f * v->vel;
        const int period = std::min((int)((float)kRate / v->f) + 2, 2000);
        float s = 0, mean = 0;
        std::memset(d, 0, sizeof m_line[line]);
        for (int i = 0; i < period; ++i) { s += dull * (v->rng.white() - s); d[i] = s; mean += s; }
        mean /= (float)period;
        const int pick = std::max((int)((float)period * (p.ins == Ins::Upright ? 0.32f : 0.19f)), 1);
        float peak = 1e-4f;
        for (int i = period - 1; i >= 0; --i) { d[i] = d[i] - mean - (i >= pick ? 0.8f * (d[i - pick] - mean) : 0.0f); peak = std::max(peak, std::fabs(d[i])); }
        for (int i = 0; i < period; ++i) d[i] *= 0.7f / peak;
        v->at = period;
        v->pos = (float)period;
    }
    if (late > 0) { v->env = 0.0f; v->age = 0.0f; }
}

bool Band::turnWave(Voice& v, float* out, int from, int n) {
    const Patch& q = patch(v.ins);
    const int m = n - from;
    const bool struck = q.s <= 0.0f || v.ins == Ins::SynthBass;
    const float before = v.env;
    if (v.released) v.env *= after(m, q.r);
    else if (v.age < q.a) v.env = std::fmin(1.0f, v.env + (float)m / (q.a * kRate));
    else v.env = q.s + (v.env - q.s) * after(m, struck ? ringing(v.f, q.d) : q.d);
    v.bright *= after(m, q.over >= 0 && q.cutFall > 0.0f ? (v.ins == Ins::Piano ? ringing(v.f, 0.55f) : q.cutFall) : q.cutFall);
    // Pitch: slides into the note, then sings.
    v.wob = wrap01(v.wob + q.vibRate * (float)m / kRate);
    const float sing = q.vib * saturate((v.age - q.vibLate) * 3.0f) * sin1(v.wob) - q.scoop * std::exp(-v.age / 0.035f);
    const float f = v.f * std::exp2(sing / 1200.0f), low = v.ins == Ins::Organ ? 0.5f : 1.0f;
    const float open = v.ins == Ins::Pad ? 0.55f + 0.45f * sin1(wrap01(v.wob * 0.5f)) : 1.0f;
    v.flt.set((v.f * q.cutMul * (0.45f + 0.75f * v.vel) * open + q.cutAdd) * (1.0f + q.cutEnv * v.bright), q.q);
    int wave = q.wave;
    if (v.ins == Ins::Organ && v.art) wave = WBarsFull;
    const Tables& T = tables();
    const float* w0 = T.at(wave, f * low);
    const float* w1 = q.over >= 0 ? T.at(q.over, f) : nullptr;
    const float step = f * low / kRate, over = w1 ? v.bright * (0.35f + 0.65f * v.vel) : 0.0f;
    const float d0 = step * v.detune[0], d1 = step * v.detune[1], d2 = step * v.detune[2], slope = (v.env - before) / (float)m;
    // An organ's rotating horn is heard in the loudness as well.
    const float swell = v.ins == Ins::Organ ? 1.0f + 0.10f * sin1(wrap01(v.wob + 0.25f)) : 1.0f;
    float e = before;
    const float scale = q.many == 1 ? 1.0f : q.many == 2 ? 0.7f : 0.58f;
    for (int i = from; i < n; ++i) {
        float x = look(w0, v.ph[0]);
        if (w1) x += over * look(w1, v.ph[0]);
        if ((v.ph[0] += d0) >= 1.0f) v.ph[0] -= 1.0f;
        if (q.many > 1) { x += look(w0, v.ph[1]); if ((v.ph[1] += d1) >= 1.0f) v.ph[1] -= 1.0f; }
        if (q.many > 2) { x += look(w0, v.ph[2]); if ((v.ph[2] += d2) >= 1.0f) v.ph[2] -= 1.0f; }
        if (q.breath > 0.0f) x += q.breath * v.rng.white() * (1.0f + 5.0f * v.bright);
        e += slope;
        out[i] = v.flt.low(x * scale) * e * swell;
    }
    v.level = v.env;
    return v.released || struck ? v.env > 0.0006f || v.age < 0.05f : true;
}

bool Band::turnString(Voice& v, float* out, int from, int n) {
    float* d = m_line[v.line];
    // How fast the string loses its top, and itself: a damped one at once.
    const float ring = v.ins == Ins::Upright ? ringing(v.f, 0.55f) : v.ins == Ins::Chop ? 0.13f : ringing(v.f, 1.5f);
    const float loss = v.ins == Ins::Upright ? 0.42f : v.ins == Ins::Chop ? 0.20f : 0.14f;
    const float stop = v.released ? 0.045f : ring;
    const float keep = std::exp(-1.0f / (stop * v.f));
    const float delay = (float)kRate / v.f - loss / (1.0f - loss);
    float e = 0;
    for (int i = from; i < n; ++i) {
        const float x = (float)v.at - delay;
        const int k = (int)std::floor(x);
        const float u = x - (float)k, y = d[k & 2047] * (1.0f - u) + d[(k + 1) & 2047] * u;
        v.lp = (1.0f - loss) * y + loss * v.lp;
        d[v.at & 2047] = keep * v.lp + 1e-15f;
        ++v.at;
        // A wooden body under the bass; nothing but the string for the rest.
        out[i] = y;
        e = std::fmax(e, std::fabs(y));
    }
    while (v.at >= 4096) v.at -= 2048;             // kept small: a float has to hold it and a fraction
    if (v.ins == Ins::Upright) {
        // The wood answers a third above the open string.
        if (v.age == 0.0f) v.flt.set(105.0f, 1.1f);
        for (int i = from; i < n; ++i) out[i] = 0.8f * out[i] + 0.9f * v.flt.band(out[i]);
    }
    v.level = std::fmax(e, v.level * 0.97f);
    return v.level > 0.0009f;
}

bool Band::turnBars(Voice& v, float* out, int from, int n) {
    const float before = v.released ? v.bright : 1.0f;
    if (v.released) v.bright *= after(n - from, v.ins == Ins::Bell ? 1.2f : 0.25f);
    const float slope = ((v.released ? v.bright : 1.0f) - before) / (float)(n - from);
    float g = before, peak = 0;
    // The motor under the vibraphone.
    v.wob = wrap01(v.wob + 5.1f * (float)(n - from) / kRate);
    const float fan = v.ins == Ins::Vibes ? 1.0f + 0.16f * sin1(v.wob) : 1.0f;
    for (int i = from; i < n; ++i) {
        float s = 0;
        for (int k = 0; k < 4; ++k) { const float y = v.c1[k] * v.y1[k] + v.c2[k] * v.y2[k]; v.y2[k] = v.y1[k]; v.y1[k] = y; s += y; }
        g += slope;
        out[i] = s * g * (v.dc + (fan - v.dc) * (float)(i - from) / (float)(n - from));
        peak = std::fmax(peak, std::fabs(s * g));
    }
    v.dc = fan;
    v.level = std::fmax(peak, v.level * 0.9f);
    return v.level > 0.0006f;
}

bool Band::turnTine(Voice& v, float* out, int from, int n) {
    const int m = n - from;
    const float before = v.env, bell0 = v.bright;
    v.env = v.age == 0.0f ? 1.0f : v.env * after(m, v.released ? 0.09f : ringing(v.f, 1.5f));
    v.bright *= after(m, 0.16f);
    const float step = v.f / kRate, se = (v.env - before) / (float)m, sb = (v.bright - bell0) / (float)m;
    const float bark = 0.12f + 0.22f * v.vel, tine = v.f < 1200.0f ? 0.05f * v.vel : 0.0f;
    float e = before, b = bell0;
    for (int i = from; i < n; ++i) {
        if ((v.ph[0] += step) >= 1.0f) v.ph[0] -= 1.0f;
        if ((v.ph[1] += step * 14.0f) >= 1.0f) v.ph[1] -= std::floor(v.ph[1]);
        e += se; b += sb;
        const float mod = sin1(v.ph[0]);
        out[i] = e * 0.5f * (sin1(wrap01(v.ph[0] + (0.04f + bark * b * 0.6f + bark * 0.3f * e) * mod + tine * b * sin1(v.ph[1]))));
    }
    v.level = v.env;
    return v.env > 0.0006f;
}

bool Band::turnThroat(Voice& v, float* out, int from, int n) {
    static const float kForm[kVowels][3] = { { 730, 1090, 2440 }, { 500, 1840, 2480 }, { 290, 2250, 3010 }, { 540, 860, 2410 }, { 320, 870, 2240 }, { 250, 1050, 2200 } };
    static const float kLoud[kVowels][3] = { { 1.0f, .60f, .22f }, { 1.0f, .45f, .28f }, { 1.0f, .32f, .30f }, { 1.0f, .50f, .10f }, { 1.0f, .30f, .06f }, { .7f, .08f, .03f } };
    const int m = n - from;
    const bool talks = v.ins == Ins::Mouth;
    const float a = talks ? 0.018f : v.ins == Ins::Choir ? 0.11f : 0.055f, r = talks ? 0.030f : v.ins == Ins::Choir ? 0.22f : 0.10f;
    const float before = v.env;
    if (v.released) v.env *= after(m, r); else v.env = std::fmin(1.0f, v.env + (float)m / (a * kRate));
    v.wob = wrap01(v.wob + 5.3f * (float)m / kRate);
    const float vib = talks ? -60.0f * v.age * 5.0f : 26.0f * saturate((v.age - 0.18f) * 3.0f) * sin1(v.wob) - 70.0f * std::exp(-v.age / 0.05f);
    const float f = v.f * std::exp2(vib / 1200.0f), size = v.ins == Ins::VoiceF ? 1.17f : talks ? (v.f > 150.0f ? 1.15f : 1.0f) : v.ins == Ins::Choir ? 1.08f : 1.0f;
    const int art = v.art % kVowels;
    for (int k = 0; k < 3; ++k) {
        const float c = std::fmax(kForm[art][k] * size, k == 0 ? f * 1.02f : 0.0f);
        v.form[k].set(c, c / (75.0f + 45.0f * (float)k));
    }
    const float* w = tables().at(WGlottis, f);
    const float step = f / kRate, slope = (v.env - before) / (float)m;
    const int many = v.ins == Ins::Choir ? 3 : 1;
    float e = before;
    for (int i = from; i < n; ++i) {
        float x = 0;
        for (int k = 0; k < many; ++k) { x += look(w, v.ph[k]); if ((v.ph[k] += step * v.detune[k]) >= 1.0f) v.ph[k] -= 1.0f; }
        x += 0.03f * v.rng.white();
        e += slope;
        out[i] = e * (kLoud[art][0] * v.form[0].band(x) + 2.2f * kLoud[art][1] * v.form[1].band(x) + 5.0f * kLoud[art][2] * v.form[2].band(x));
        // The consonant before it: a breath of noise.
        if (talks && v.age < 0.03f) out[i] += 0.05f * v.vel * (v.rng.white() - v.lp) * std::fmin(1.0f, (float)(i - from) / 48.0f + v.age * 900.0f) * (1.0f - v.age / 0.03f);
    }
    v.level = v.env;
    return !v.released || v.env > 0.0008f;
}

bool Band::turnDrum(Voice& v, float* out, int from, int n) {
    const float* s = &tables().drum[(size_t)v.line];
    for (int i = from; i < n; ++i) {
        const int k = (int)v.pos;
        if (k >= v.hold) return false;
        out[i] = s[k] + (s[k + 1] - s[k]) * (v.pos - (float)k);
        v.pos += v.step;
    }
    return true;
}

bool Band::turn(Voice& v, float* out, int n) {
    if (v.wait >= n) { v.wait -= n; return true; }
    const int from = v.wait;
    v.wait = 0;
    bool on;
    if (v.ins == Ins::Drums) on = turnDrum(v, out, from, n);
    else {
        if (!v.released && v.hold <= 0) v.released = true;
        on = isPlucked(v.ins) ? turnString(v, out, from, n) : isBars(v.ins) ? turnBars(v, out, from, n)
           : v.ins == Ins::Rhodes ? turnTine(v, out, from, n) : isThroat(v.ins) ? turnThroat(v, out, from, n) : turnWave(v, out, from, n);
        v.hold -= n - from;
    }
    v.age += (float)(n - from) / kRate;
    return on;
}

void Band::play(float* l, float* r, int n, float room, float air) {
    float send[kBlock] = {}, one[kBlock];
    std::memset(l, 0, sizeof(float) * (size_t)n);
    std::memset(r, 0, sizeof(float) * (size_t)n);
    for (Voice& v : m_voice) {
        if (v.ins == Ins::Count) continue;
        if (v.wait >= n) { v.wait -= n; continue; }
        std::memset(one, 0, sizeof one);
        const bool on = turn(v, one, n);
        const float a = v.left, b = v.right, c = v.send * 0.5f * (a + b);
        for (int i = 0; i < n; ++i) { l[i] += a * one[i]; r[i] += b * one[i]; send[i] += c * one[i]; }
        if (on) continue;
        if (v.line >= 0 && isPlucked(v.ins)) m_taken[v.line] = false;
        v.ins = Ins::Count;
    }
    if (room > 0.0f) m_room.add(send, l, r, n, room);
    for (int i = 0; i < n; ++i) {                // a shelf from two thousand up
        m_tilt[0] += 0.27f * (l[i] - m_tilt[0]); m_tilt[1] += 0.27f * (r[i] - m_tilt[1]);
        l[i] += air * (l[i] - m_tilt[0]); r[i] += air * (r[i] - m_tilt[1]);
    }
}

// Eight echoes that lose their top each time round, four for each ear, smeared by two
// all-passes: Schroeder's room, as small as it can be made.
void Room::clear() { std::memset(m_comb, 0, sizeof m_comb); std::memset(m_all, 0, sizeof m_all); std::memset(m_low, 0, sizeof m_low); }
void Room::add(const float* in, float* l, float* r, int n, float size) {
    static const int kLong[kCombs] = { 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 }, kPass[kAlls] = { 556, 441, 579, 464 };
    const float back = 0.70f + 0.23f * saturate(size), dull = 0.38f - 0.12f * size;
    for (int i = 0; i < n; ++i) {
        float side[2] = {};
        const float x = in[i] * 0.10f + 1e-16f;
        for (int k = 0; k < kCombs; ++k) {
            float& y = m_comb[k][m_combAt[k]];
            side[k & 1] += y;
            m_low[k] = y + (m_low[k] - y) * dull;
            y = x + m_low[k] * back;
            if (++m_combAt[k] >= kLong[k]) m_combAt[k] = 0;
        }
        for (int k = 0; k < kAlls; ++k) {
            float& y = m_all[k][m_allAt[k]];
            const float s = side[k & 1], out = y - 0.5f * s;
            y = s + 0.5f * out;
            side[k & 1] = out;
            if (++m_allAt[k] >= kPass[k]) m_allAt[k] = 0;
        }
        l[i] += side[0];
        r[i] += side[1];
    }
}

} // namespace cityradio
} // namespace pm
