#include "CityVoicesMix.h"
#include "../core/Math.h"
#include <cstring>
#if defined(_M_X64) || defined(__SSE2__)
#include <xmmintrin.h>
#define PM_CITY_SSE 1
#endif

namespace pm {
namespace {

// Ringing that dies away ends in numbers so small that the processor takes a hundred
// times as long over each. Counted as nothing while the city is being mixed.
struct NoCrumbs {
#ifdef PM_CITY_SSE
    unsigned was = _mm_getcsr();
    NoCrumbs() { _mm_setcsr(was | 0x8040u); }
    ~NoCrumbs() { _mm_setcsr(was); }
#endif
    NoCrumbs(const NoCrumbs&) = delete;
    NoCrumbs& operator=(const NoCrumbs&) = delete;
#ifndef PM_CITY_SSE
    NoCrumbs() {}
#endif
};

constexpr float kStep = (float)kCityBlock / (float)kCityRate;

float knee(float x) {
    const float a = std::fabs(x);
    if (a <= 0.75f) return x;
    return (x < 0.0f ? -1.0f : 1.0f) * (0.75f + 0.24f * std::tanh((a - 0.75f) / 0.24f));
}

} // namespace

void CityMixer::reset() {
    for (Slot& s : m_slot) {
        s.voice.stop();
        s.serial = 0;
        s.left = s.right = s.send = s.a = s.b = 0.0f;
        std::memset(s.late, 0, sizeof(s.late));
    }
    m_hall.clear();
    m_master = m_peak = 0.0f;
    m_hold = 1.0f;
}

int CityMixer::sounding() const {
    int n = 0;
    for (const Slot& s : m_slot) n += s.voice.live() && s.left + s.right > 1.0e-5f;
    return n;
}

// One voice for one block. False when it added nothing.
bool CityMixer::turn(Slot& s, const CityOrder& o, float* left, float* right, float* send, int n) {
    bool leaving = false;
    if (o.serial != s.serial) {
        if (s.voice.live() && s.left + s.right > 1.0e-4f) leaving = true;     // whoever sits here goes first
        else {
            s.serial = o.serial;
            s.left = s.right = s.send = s.a = s.b = 0.0f;
            if (!o.serial) { s.voice.stop(); return false; }
            s.voice.start(o.kind, o.variant, o.seed);
            s.drive = o.drive;
            s.cut = o.cut;
            s.wide = o.wide;
            std::memset(s.late, 0, sizeof(s.late));
        }
    }
    if (!s.voice.live()) return false;

    float toL, toR, toSend, k;
    if (leaving) {
        // 40 dB in some 20 ms, and the last crumb of it straight to nothing.
        const float keep = s.left + s.right < 0.004f ? 0.0f : 0.5f;
        toL = s.left * keep; toR = s.right * keep; toSend = s.send * keep;
        k = 1.0f;
    } else {
        const float a = (clampf(o.pan, -1.0f, 1.0f) * (1.0f - o.wide) + 1.0f) * 0.25f * PI;
        const float r = 1.0f - std::exp(-kStep / 0.045f), d = 1.0f - std::exp(-kStep / 0.07f);
        toL = o.gain * std::cos(a) * 1.18f; toR = o.gain * std::sin(a) * 1.18f; toSend = o.gain * o.send;
        // A bang must not be faded in: what is new and brief starts where it belongs.
        k = s.left + s.right == 0.0f && cityVoiceLife(o.kind, o.variant, o.seed) > 0.0f ? 1.0f : r;
        s.cut += (o.cut - s.cut) * r;
        s.wide += (o.wide - s.wide) * r;
        s.drive.speed += (o.drive.speed - s.drive.speed) * d;
        s.drive.effort += (o.drive.effort - s.drive.effort) * d;
        s.drive.wet += (o.drive.wet - s.drive.wet) * d;
        s.drive.pitch += (o.drive.pitch - s.drive.pitch) * d;
        s.drive.mode = o.drive.mode;
    }
    const float inv = 1.0f / (float)n;
    const float dl = (s.left + (toL - s.left) * k - s.left) * inv, dr = (s.right + (toR - s.right) * k - s.right) * inv,
                ds = (s.send + (toSend - s.send) * k - s.send) * inv;

    float x[kCityBlock];
    s.voice.render(x, n, s.drive);
    if (s.cut < 15000.0f) {
        const float c = 1.0f - std::exp(-TWO_PI * std::max(s.cut, 60.0f) / (float)kCityRate);
        for (int i = 0; i < n; ++i) { s.a += (x[i] - s.a) * c; s.b += (s.a - s.b) * c; x[i] = s.b; }
    } else { s.a = s.b = x[n - 1]; }

    float gl = s.left, gr = s.right, gs = s.send;
    if (s.wide > 0.01f) {
        for (int i = 0; i < n; ++i) {
            const float y = s.late[(s.at - 733) & 1023], z = s.late[(s.at - 409) & 1023];
            s.late[s.at] = x[i];
            s.at = (s.at + 1) & 1023;
            gl += dl; gr += dr; gs += ds;
            left[i]  += gl * lerpf(x[i], 0.8f * x[i] - 0.6f * z, s.wide);
            right[i] += gr * lerpf(x[i], 0.6f * z + 0.8f * y, s.wide);
            send[i]  += gs * x[i];
        }
    } else {
        for (int i = 0; i < n; ++i) {
            gl += dl; gr += dr; gs += ds;
            left[i] += gl * x[i]; right[i] += gr * x[i]; send[i] += gs * x[i];
        }
    }
    s.left = std::max(gl, 0.0f); s.right = std::max(gr, 0.0f); s.send = std::max(gs, 0.0f);
    if (leaving && toL + toR == 0.0f) s.left = s.right = s.send = 0.0f;
    return true;
}

void CityMixer::block(const CityOrders& o, float* out, int n) {
    float left[kCityBlock] = {}, right[kCityBlock] = {}, send[kCityBlock] = {};
    for (int i = 0; i < kCitySlots; ++i) turn(m_slot[i], o.slot[i], left, right, send, n);
    m_hall.set(o.room);
    m_hall.run(send, left, right, n);

    // The bus keeps itself under seven tenths: a siren, a train and a jackhammer at
    // once are a crowd and not a crack.
    float top = 0.0f;
    for (int i = 0; i < n; ++i) top = std::max(top, std::max(std::fabs(left[i]), std::fabs(right[i])));
    const float hold = top * o.master > 0.7f ? 0.7f / (top * o.master) : 1.0f;
    const float from = m_master * m_hold;
    m_hold = hold < m_hold ? hold : m_hold + (hold - m_hold) * 0.012f;
    m_master += (o.master - m_master) * 0.08f;
    const float step = (m_master * m_hold - from) / (float)n;
    float g = from;
    m_peak = 0.0f;
    for (int i = 0; i < n; ++i) {
        g += step;
        const float l = knee(left[i] * g), r = knee(right[i] * g);
        out[2 * i] += l;
        out[2 * i + 1] += r;
        m_peak = std::max(m_peak, std::max(std::fabs(l), std::fabs(r)));
    }
}

void CityMixer::add(const CityOrders& o, float* out, int frames) {
    NoCrumbs quick;
    for (int at = 0; at < frames; at += kCityBlock) block(o, out + 2 * at, std::min(kCityBlock, frames - at));
}

void cityAddTo(short* pcm, const float* city, int samples) {
    for (int i = 0; i < samples; ++i) {
        if (city[i] == 0.0f) continue;                      // a silent city changes no bit
        pcm[i] = (short)(knee((float)pcm[i] / 32767.0f + city[i]) * 32767.0f);
    }
}

} // namespace pm
