// =============================================================================
//  Output.h - XAudio2 playback of the mix.
//
//  The mix is numbers. This is the device: a short ring of PCM buffers filled
//  from the current voices. A footstep on metal and a footstep on sand have
//  to actually sound different, and an engine has to be a pulse train at the
//  firing frequency rather than a saw that tracks rpm as pitch.
//
//  Init can fail (no device, remote session). The game keeps running; the mix
//  is still readable. render() works without a device so a test can inspect
//  the PCM. Play is best-effort.
// =============================================================================
#pragma once
#include "Mix.h"
#include <cstdint>

struct IXAudio2;
struct IXAudio2MasteringVoice;
struct IXAudio2SourceVoice;

namespace pm {

// Filter and oscillator memory for one voice. Output keeps a slot per bus
// for loops and a small pool for one-shots, matched by MixVoice::id.
struct AudioVoiceDSP {
    uint32_t id = 0;
    uint32_t rng = 1;
    float born = -1.0f;
    float ph = 0, ph2 = 0, ph3 = 0;
    float lp = 0, lp2 = 0, hp = 0, bp = 0;
    float lpB = 0, hpB = 0;
    float y1 = 0, y2 = 0;
    float z1 = 0, z2 = 0;
    float pulse = 0;
    float slow = 0, slow2 = 0;
    float pink0 = 0, pink1 = 0, pink2 = 0;
    float drop = 0.015f;
    bool  live = false;
};

class AudioOut {
public:
    bool init();
    void release();
    bool ready() const { return m_src != nullptr; }

    // Pulls voices off the mix and keeps two buffers queued. Call after
    // AudioMix::update so new one-shots exist this frame.
    void update(const AudioMix& mix);

    void setGain(float g) { m_gain = saturate(g); }

    // Adds its own stereo block to each one rendered here.
    using Extra = void (*)(void* user, short* pcm, int frames);
    void setExtra(Extra fn, void* user) { m_extra = fn; m_extraUser = user; }

    // Interleaved stereo PCM. Safe without init().
    void render(short* dst, int frames, const AudioMix& mix);
    void reset();

    static int sampleRate() { return kRate; }
    static int channels()   { return 2; }

private:
    IXAudio2*               m_xa = nullptr;
    IXAudio2MasteringVoice* m_master = nullptr;
    IXAudio2SourceVoice*    m_src = nullptr;

    static const int kRate = 44100;
    static const int kBufSamples = 512;
    // Rendered on the game's thread: what is queued has to outlast a slow frame.
    static const int kBufCount = 6, kQueued = 4;
    Extra m_extra = nullptr;
    void* m_extraUser = nullptr;
    short m_buf[kBufCount][kBufSamples * 2] = {};
    int   m_next = 0;
    float m_gain = 0.70f;

    AudioVoiceDSP m_loop[(int)MixBus::Count];
    AudioVoiceDSP m_shot[20];

    float m_stream = 0.0f;
    float m_lpL = 0.0f, m_lpR = 0.0f;
    float m_peak = 0.0f;
    float m_engGain = 0.0f, m_engPan = 0.0f;    // the engine's own voice, gliding
};

} // namespace pm
