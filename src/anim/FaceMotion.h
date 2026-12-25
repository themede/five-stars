// =============================================================================
//  FaceMotion.h - what a face does: blinks, looks, speaks, feels.
//
//  FacePose is the handful of weights the skinned shaders read (common.hlsli
//  moveFace). FaceMotion makes one a frame for a person who matters; idle() is
//  a pure function of time and a seed for everybody else in the street.
//
//    FaceInput in;                       // all of it optional
//    in.speech = talking ? 1 : 0;        // the mouth finds its own syllables
//    in.lookAt = point; in.looking = 1;  // world space, 0 = the eyes wander
//    in.mood.pain = .6f;                 // weights 0..1, they mix and ease in
//    in.shut = 1;                        // eyes held closed (asleep, knocked out)
//    face.update(headSkinMatrix, in, dt);
//    gfx.setBones(bones, n, &hair.pose(), &face.pose());
// =============================================================================
#pragma once
#include "../core/Math.h"
#include <cstdint>

namespace pm {

struct FacePose {
    float shut[2] = { 0, 0 };             // lids, [0] the eye at +x, [1] at -x: 0 open, 1 closed
    float yaw = 0, pitch = 0;             // gaze in the head's frame, radians: + towards +x, + up
    float jaw = 0;                        // 0 closed, 1 as far as it goes
    float round = 0;                      // lips drawn together and forward: o, u
    float smile = 0;                      // corners out and up; negative: down
    float part = 0;                       // lips off the teeth
    float browIn = 0, browOut = 0;        // brows raised, inner and outer half
    float frown = 0;                      // brows down and together
    float squint = 0;                     // lids narrowed, cheeks up; negative: eyes wide
    float pupil = 0;                      // 0 daylight, 1 dark
    float sneer = 0;                      // nose wrinkled, upper lip up
    float converge = 0;                   // each eye turned in towards something near, radians
    float spare = 0;
};

struct FaceMood { float smile = 0, effort = 0, pain = 0, surprise = 0; };

struct FaceInput {
    float    speech = 0;                  // 0 silent, 1 speaking
    FaceMood mood;
    Vec3     lookAt;                      // world space
    float    looking = 0;                 // how much of the gaze lookAt has
    float    shut = 0;                    // lids held down
    float    dark = 0;                    // 0 day, 1 night: the pupils
};

class FaceMotion {
public:
    const FacePose& pose() const { return m_pose; }

    // `head` is the head's skinning matrix (bind to world), as HairMotion takes it.
    void update(const Mat4& head, const FaceInput& in, float dt) {
        if (dt <= 0.0f) return;
        dt = std::min(dt, 0.1f);
        m_time += dt;
        m_mood.smile    = damp(m_mood.smile,    in.mood.smile,    6.0f, dt);
        m_mood.effort   = damp(m_mood.effort,   in.mood.effort,   9.0f, dt);
        m_mood.pain     = damp(m_mood.pain,     in.mood.pain,    in.mood.pain > m_mood.pain ? 22.0f : 3.5f, dt);
        m_mood.surprise = damp(m_mood.surprise, in.mood.surprise, in.mood.surprise > m_mood.surprise ? 16.0f : 4.0f, dt);
        m_speech = damp(m_speech, in.speech, 14.0f, dt);
        m_shut   = damp(m_shut, in.shut, 7.0f, dt);

        // Where to look. The eyes hold a point, then jump: 30 to 60 ms, both at
        // once. With something to look at they wander over it, not off it.
        m_hold -= dt;
        if (m_hold <= 0.0f) {
            const float free = 1.0f - 0.75f * saturate(in.looking);
            m_roam[0] = (rnd() - 0.5f) * 0.26f * free;
            m_roam[1] = (rnd() - 0.55f) * 0.12f * free;
            m_hold = 0.35f + 2.1f * rnd() * rnd();
        }
        float yaw = m_roam[0], pitch = m_roam[1], converge = 0.022f;
        if (in.looking > 0.0f) {
            const Vec3 d = in.lookAt - transformPoint(head, Vec3(0, 1.678f, 0.072f));
            Vec3 l;
            float* c[3] = { &l.x, &l.y, &l.z };
            for (int i = 0; i < 3; ++i) *c[i] = dot(d, normalize(Vec3(head.m[i][0], head.m[i][1], head.m[i][2])));
            const float flat = std::sqrt(l.x * l.x + l.z * l.z);
            if (l.z > -0.3f * flat && flat > 0.05f) {
                yaw   = lerpf(yaw,   yaw   + std::atan2(l.x, std::max(l.z, 0.05f)), in.looking);
                pitch = lerpf(pitch, pitch + std::atan2(l.y, flat), in.looking);
                converge = lerpf(converge, std::min(0.12f, 0.030f / flat), in.looking);
            }
        }
        yaw = clampf(yaw, -0.60f, 0.60f); pitch = clampf(pitch, -0.45f, 0.36f);
        const float jump = std::fabs(yaw - m_aim[0]) + std::fabs(pitch - m_aim[1]);
        if (jump > 0.32f && m_blink > 0.35f && rnd() < 0.6f) m_blink = 0.0f;  // a long look away takes the lids with it
        m_aim[0] = yaw; m_aim[1] = pitch;
        m_gaze[0] = damp(m_gaze[0], yaw,   55.0f, dt);
        m_gaze[1] = damp(m_gaze[1], pitch, 55.0f, dt);

        m_blink += dt; m_next -= dt;
        if (m_next <= 0.0f) {
            m_blink = 0.0f;
            const float tense = saturate(m_mood.pain + 0.5f * m_speech);
            m_next = rnd() < 0.14f ? 0.36f : lerpf(1.6f + 5.0f * rnd(), 0.9f + 2.4f * rnd(), tense);
        }
        FacePose p = expression(m_mood);
        speak(p, m_time, m_speech);
        breathe(p, m_time);
        close(p, std::max(blinkAt(m_blink), m_shut));
        p.yaw = m_gaze[0]; p.pitch = m_gaze[1]; p.converge = converge;
        p.pupil = in.dark;
        m_pose = p;
    }

    // Everybody else: no state, nothing to update. The seed keeps two people
    // from blinking together.
    static FacePose idle(float time, uint32_t seed, float speech = 0, const FaceMood& mood = FaceMood()) {
        const float t = time + 7.31f * (float)(seed % 97u);
        FacePose p = expression(mood);
        speak(p, t, speech);
        breathe(p, t);
        // One blink somewhere in every four seconds, sometimes two.
        const float cell = std::floor(t / 4.1f), in = t - cell * 4.1f, at = 0.3f + 2.8f * hash(cell, seed);
        float b = blinkAt(in - at);
        if (hash(cell + 0.5f, seed) < 0.18f) b = std::max(b, blinkAt(in - at - 0.34f));
        close(p, b);
        const float u = t * 0.71f + 0.09f * std::sin(t * 3.3f), n = std::floor(u), k = smoothstep01((u - n - 0.93f) / 0.055f);
        p.yaw      = lerpf(hash(n, seed + 1u) - 0.5f, hash(n + 1.0f, seed + 1u) - 0.5f, k) * 0.26f;
        p.pitch    = lerpf(hash(n, seed + 2u) - 0.55f, hash(n + 1.0f, seed + 2u) - 0.55f, k) * 0.12f;
        p.converge = 0.015f;
        return p;
    }

    // Lids over time since the blink began: down in 70 ms, up in 170.
    static float blinkAt(float t) {
        if (t <= 0.0f || t >= 0.29f) return 0.0f;
        if (t < 0.070f) return smoothstep01(t / 0.070f);
        if (t < 0.105f) return 1.0f;
        const float k = (t - 0.105f) / 0.185f;
        return (1.0f - k) * (1.0f - k) * (1.0f + 0.6f * k);
    }

    static FacePose expression(const FaceMood& m) {
        FacePose p;
        const float s = saturate(m.smile), e = saturate(m.effort), h = saturate(m.pain), w = saturate(m.surprise);
        p.smile   =  0.90f * s + 0.10f * e - 0.55f * h - 0.10f * w;
        p.part    =  0.42f * s + 0.70f * e + 0.85f * h + 0.10f * w;
        p.jaw     =  0.05f * s + 0.05f * e + 0.22f * h + 0.42f * w;
        p.round   =  0.22f * w;
        p.browIn  =  0.10f * s + 0.55f * h + 0.95f * w;
        p.browOut =  0.12f * s + 1.00f * w;
        p.frown   =  0.75f * e + 0.85f * h;
        p.squint  =  0.42f * s + 0.55f * e + 0.85f * h - 0.90f * w;
        p.sneer   =  0.45f * e + 0.75f * h;
        p.shut[0] = p.shut[1] = 0.30f * h;
        return p;
    }

private:
    static float hash(float n, uint32_t seed) {
        const float v = std::sin(n * 12.9898f + (float)(seed % 1021u) * 7.233f) * 43758.5453f;
        return v - std::floor(v);
    }
    float rnd() {
        m_rng = m_rng * 1664525u + 1013904223u;
        return (float)(m_rng >> 8) / 16777216.0f;
    }
    static void close(FacePose& p, float k) { p.shut[0] = std::max(p.shut[0], saturate(k)); p.shut[1] = std::max(p.shut[1], saturate(k)); }

    // Four or five syllables a second, in phrases, open and closed vowels mixed.
    static void speak(FacePose& p, float t, float k) {
        if (k <= 0.001f) return;
        const float phrase = smoothstep01((std::sin(t * 1.9f) + std::sin(t * 1.13f + 1.0f) + 1.35f) * 1.6f);
        const float syllable = saturate(0.46f + 0.36f * std::sin(t * 27.0f + 1.3f * std::sin(t * 5.1f)) + 0.26f * std::sin(t * 17.3f + 0.7f));
        const float vowel = 0.5f + 0.5f * std::sin(t * 9.7f + 1.7f * std::sin(t * 3.7f));
        const float a = k * phrase * syllable;
        p.jaw   += a * lerpf(0.20f, 0.42f, vowel);
        p.round += k * phrase * 0.75f * smoothstep01((0.42f - vowel) / 0.42f);
        p.part  += a * 0.38f;
        p.smile += k * phrase * 0.16f * vowel;
        p.browIn += k * 0.22f * saturate(std::sin(t * 1.9f + 0.6f));
        p.browOut += k * 0.16f * saturate(std::sin(t * 1.9f + 0.6f));
    }
    static void breathe(FacePose& p, float t) {
        p.jaw     += 0.004f + 0.004f * std::sin(t * 1.7f);
        p.browIn  += 0.030f * std::sin(t * 0.83f);
        p.browOut += 0.025f * std::sin(t * 0.61f + 1.0f);
        p.smile   += 0.035f + 0.030f * std::sin(t * 0.37f);
    }

    FacePose m_pose;
    FaceMood m_mood;
    float    m_time = 0, m_speech = 0, m_shut = 0;
    float    m_roam[2] = { 0, 0 }, m_aim[2] = { 0, 0 }, m_gaze[2] = { 0, 0 }, m_hold = 0.4f;
    float    m_blink = 1.0f, m_next = 1.7f;
    uint32_t m_rng = 0x2F6E2B1u;
};

} // namespace pm
