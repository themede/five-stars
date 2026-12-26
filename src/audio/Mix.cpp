#include "Mix.h"
#include "EngineVoice.h"
#include "../vehicle/Engine.h"
#include <cmath>
#include <algorithm>
#include <cstring>

namespace pm {

const char* mixBusName(MixBus b) {
    switch (b) {
    case MixBus::Foot:    return "foot";
    case MixBus::Engine:  return "engine";
    case MixBus::Wind:    return "wind";
    case MixBus::Rain:    return "rain";
    case MixBus::Thunder: return "thunder";
    case MixBus::Gun:     return "gun";
    case MixBus::Impact:  return "impact";
    case MixBus::Skid:    return "skid";
    case MixBus::Road:    return "road";
    case MixBus::Splash:  return "splash";
    default:              return "mix";
    }
}

MixTimbre mixTimbre(Surface s) {
    MixTimbre t;
    switch (s) {
    case Surface::Concrete:
        t.tone = 1680.0f; t.noise = 0.35f; t.decay = 0.07f; t.bright = 0.85f;
        break;
    case Surface::Stone:
        t.tone = 1320.0f; t.noise = 0.42f; t.decay = 0.08f; t.bright = 0.72f;
        break;
    case Surface::Dirt:
        t.tone = 380.0f;  t.noise = 0.78f; t.decay = 0.12f; t.bright = 0.32f;
        break;
    case Surface::Grass:
        t.tone = 260.0f;  t.noise = 0.88f; t.decay = 0.14f; t.bright = 0.22f;
        break;
    case Surface::Sand:
        t.tone = 210.0f;  t.noise = 0.92f; t.decay = 0.16f; t.bright = 0.16f;
        break;
    case Surface::Wood:
        t.tone = 720.0f;  t.noise = 0.48f; t.decay = 0.11f; t.bright = 0.55f;
        break;
    case Surface::Metal:
    case Surface::ThinMetal:
        t.tone = 2480.0f; t.noise = 0.22f; t.decay = 0.16f; t.bright = 0.95f;
        break;
    case Surface::Water:
        t.tone = 190.0f;  t.noise = 0.95f; t.decay = 0.22f; t.bright = 0.40f;
        break;
    case Surface::Glass:
        t.tone = 2100.0f; t.noise = 0.28f; t.decay = 0.09f; t.bright = 0.90f;
        break;
    case Surface::Foliage:
        t.tone = 240.0f;  t.noise = 0.90f; t.decay = 0.13f; t.bright = 0.18f;
        break;
    default:
        t.tone = 420.0f;  t.noise = 0.70f; t.decay = 0.11f; t.bright = 0.45f;
        break;
    }
    return t;
}

// Inverse-square that stays 1 in your own radius and dies by `maxDist`.
// A linear falloff past the reference is what makes a far rifle go quiet
// instead of hanging on as a thin hiss.
static float falloff(float dist, float ref, float maxDist) {
    if (dist < 0.20f) return 1.0f;
    const float a = ref / (ref + dist);
    const float cut = 1.0f - saturate(dist / std::max(maxDist, ref * 2.0f));
    return a * cut * cut;
}

void AudioMix::setEar(const Vec3& pos, const Vec3& fwd) {
    m_ear = pos;
    m_fwd = normalizeSafe(fwd, Vec3(0, 0, 1));
}

void AudioMix::setWalls(const HearWall* walls, int count) {
    m_nWall = 0;
    if (!walls || count <= 0) return;
    const int n = std::min(count, (int)(sizeof(m_walls) / sizeof(m_walls[0])));
    for (int i = 0; i < n; ++i) m_walls[i] = walls[i];
    m_nWall = n;
}

float AudioMix::arrive(const Vec3& pos, float ref, float maxDist, float* muffleOut) const {
    const float dist = length(pos - m_ear);
    const float open = hearOcclusion(pos, m_ear, m_walls, m_nWall);
    if (muffleOut) *muffleOut = 1.0f - open;
    return falloff(dist, ref, maxDist) * open;
}

float AudioMix::panOf(const Vec3& pos) const {
    const Vec3 d = pos - m_ear;
    const float dist = length(d);
    if (dist < 0.40f) return 0.0f;
    const Vec3 right = normalizeSafe(cross(Vec3(0, 1, 0), m_fwd), Vec3(1, 0, 0));
    const float x = dot(d * (1.0f / dist), right);
    // Far sources collapse toward the middle: a rifle 80 m off to the side
    // should not sit in one ear.
    const float width = 1.0f - saturate((dist - 6.0f) / 50.0f) * 0.50f;
    return clampf(x * width, -1.0f, 1.0f);
}

void AudioMix::addBus(MixBus b, float amp) {
    const int i = (int)b;
    if (i < 0 || i >= (int)MixBus::Count) return;
    m_bus[i] = std::min(m_bus[i] + std::max(amp, 0.0f), 2.0f);
}

void AudioMix::pushVoice(const MixVoice& v) {
    if (v.amp < 0.004f) return;
    MixVoice u = v;
    if (!u.loop && u.id == 0) {
        u.id = m_nextId++;
        if (m_nextId == 0) m_nextId = 1;
    }
    if (m_nVoice < (int)(sizeof(m_voice) / sizeof(m_voice[0]))) {
        m_voice[m_nVoice++] = u;
        return;
    }
    // Full: replace the quietest dying one-shot, never a loop.
    int worst = -1;
    float quiet = 1.0e9f;
    for (int i = 0; i < m_nVoice; ++i) {
        if (m_voice[i].loop) continue;
        const float left = m_voice[i].amp * (1.0f - saturate(m_voice[i].age / std::max(m_voice[i].life, 0.01f)));
        if (left < quiet) { quiet = left; worst = i; }
    }
    if (worst >= 0) m_voice[worst] = u;
}

void AudioMix::foot(const MixStep& s) {
    float muff = 0.0f;
    const float a = arrive(s.pos, 3.4f, 26.0f, &muff) * saturate(s.loudness);
    if (a < 0.004f) return;
    const MixTimbre t = mixTimbre(s.surface);
    MixVoice v;
    v.bus = MixBus::Foot;
    v.amp = a * (0.45f + 0.55f * saturate(s.strength));
    v.tone = t.tone * lerpf(1.0f, 0.62f, muff);
    v.noise = t.noise;
    v.bright = t.bright * (1.0f - muff * 0.75f);
    v.life = t.decay * lerpf(0.85f, 1.35f, saturate(s.strength));
    v.age = 0.0f;
    v.pan = panOf(s.pos);
    v.drive = saturate(s.strength);
    v.air = (s.surface == Surface::Water) ? 1.0f : 0.0f;
    v.surface = s.surface;
    pushVoice(v);
}

void AudioMix::gun(const Vec3& muzzle, float carryMetres, float loudness) {
    float muff = 0.0f;
    const float maxD = std::max(carryMetres, 8.0f);
    const float a = arrive(muzzle, 7.0f, maxD, &muff) * saturate(loudness);
    if (a < 0.004f) return;
    MixVoice v;
    v.bus = MixBus::Gun;
    // Carry is the only number we have for "what kind of gun". A pistol
    // (55 m) is a short slap; a rifle (110+) is crack then boom; a
    // shotgun-ish 130 is fatter and dirtier.
    const float weight = saturate((carryMetres - 40.0f) / 130.0f);
    v.amp = a * 1.15f;
    v.tone = lerpf(210.0f, 72.0f, weight) * lerpf(1.0f, 0.70f, muff);
    v.noise = lerpf(0.42f, 0.68f, weight);
    v.bright = lerpf(0.88f, 0.70f, weight) * (1.0f - muff * 0.70f);
    v.life = lerpf(0.16f, 0.34f, weight);
    v.pan = panOf(muzzle);
    v.drive = weight;
    v.air = muff;
    pushVoice(v);
}

void AudioMix::impact(const Vec3& pos, float energyJ) {
    float muff = 0.0f;
    const float punch = saturate(energyJ / 8000.0f);
    const float a = arrive(pos, 6.0f, 48.0f, &muff) * punch;
    if (a < 0.004f) return;
    MixVoice v;
    v.bus = MixBus::Impact;
    v.amp = a;
    v.tone = lerpf(110.0f, 48.0f, punch);
    v.noise = 0.70f;
    v.bright = 0.35f * (1.0f - muff);
    v.life = lerpf(0.14f, 0.42f, punch);
    v.pan = panOf(pos);
    v.drive = punch;
    pushVoice(v);
}

void AudioMix::clap(const Vec3& pos, float loudness) {
    const float a = saturate(loudness);
    if (a < 0.004f) return;
    MixVoice v;
    v.bus = MixBus::Thunder;
    v.amp = a;
    v.tone = 36.0f;
    v.noise = 0.90f;
    v.bright = 0.12f;
    v.life = lerpf(0.55f, 1.80f, a);
    v.pan = panOf(pos);
    v.drive = a;
    pushVoice(v);
}

void AudioMix::setEngine(const EngineAudio& a, const Vec3& pos, EngineVoice* voice,
                         float inside, float loud) {
    float muff = 0.0f;
    const float dist = arrive(pos, 11.0f, 70.0f, &muff);
    m_engVoice = voice;
    m_engArrive = dist;
    m_engRpm = a.rpm;
    m_engLoad = saturate(a.load);
    m_engBoost = saturate(a.boost);
    m_engCrank = a.cranking;
    m_engLimit = a.limiter;
    m_engPan = panOf(pos);
    if (voice) {
        voice->set(a, inside, loud, muff);
        // A car is wide, and from its own seat it is all round.
        m_engPan *= lerpf(0.75f, 0.15f, saturate(inside));
    }

    float g = 0.0f;
    if (a.cranking) g = 0.22f;
    else if (a.rpm < 80.0f && a.rpmNorm < 0.02f) g = 0.0f;
    else {
        g = 0.07f + 0.34f * saturate(a.rpmNorm) + 0.40f * saturate(a.load);
        if (a.limiter)  g += 0.14f;
        if (a.backfire) g += 0.35f;
        if (a.blowoff)  g += 0.12f;
    }
    m_loop[(int)MixBus::Engine] = dist * saturate(g);
    // Output wants the real crank speed. Tests that only set rpmNorm still
    // get a usable stand-in so a silent mix does not look like a pass.
    const float rpm = a.rpm > 40.0f ? a.rpm : (800.0f + saturate(a.rpmNorm) * 6200.0f);
    m_loopTone[(int)MixBus::Engine] = rpm;
    if (a.backfire && !voice) {
        MixVoice v;
        v.bus = MixBus::Engine;
        v.amp = dist * 0.70f;
        v.tone = 68.0f;
        v.noise = 0.55f;
        v.bright = 0.55f * (1.0f - muff);
        v.life = 0.11f;
        v.pan = m_engPan;
        v.drive = 1.0f;
        pushVoice(v);
    }
    if (a.blowoff && !voice) {
        MixVoice v;
        v.bus = MixBus::Engine;
        v.amp = dist * 0.40f;
        v.tone = 2600.0f;
        v.noise = 0.96f;
        v.bright = 0.75f * (1.0f - muff);
        v.life = 0.14f;
        v.pan = m_engPan;
        v.air = 1.0f;
        pushVoice(v);
    }
}

void AudioMix::setWind(float loudness) {
    m_loop[(int)MixBus::Wind] = saturate(loudness) * 0.55f;
    m_loopTone[(int)MixBus::Wind] = 0.0f;   // unpitched: Output filters noise
}

void AudioMix::setRain(float loudness) {
    m_loop[(int)MixBus::Rain] = saturate(loudness) * 0.48f;
    m_loopTone[(int)MixBus::Rain] = 0.0f;
}

void AudioMix::setRain(float loudness, const RainHeard& on) {
    setRain(loudness);
    m_rainOn.roof = saturate(on.roof);
    m_rainOn.car = saturate(on.car);
    m_rainOn.puddle = saturate(on.puddle);
    m_rainOn.drip = saturate(on.drip);
}

void AudioMix::splash(const Vec3& pos, float litres, float speed) {
    if (litres <= 0.0f) return;
    float muff = 0.0f;
    // The ear hears doublings: a tenth of a litre is a step, ten are a body.
    const float big = saturate((std::log10(std::max(litres, 1.0e-4f)) + 3.0f) / 4.0f);
    const float a = arrive(pos, 3.2f, 34.0f, &muff) * big * lerpf(0.35f, 1.0f, saturate(speed / 6.0f));
    if (a < 0.004f) return;
    MixVoice v;
    v.bus = MixBus::Splash;
    v.amp = a * 0.85f;
    v.tone = lerpf(1500.0f, 420.0f, big) * lerpf(1.0f, 0.6f, muff);
    v.noise = 0.95f;
    v.bright = (0.35f + 0.45f * saturate(speed / 7.0f)) * (1.0f - muff * 0.7f);
    v.life = lerpf(0.10f, 0.55f, big);
    v.pan = panOf(pos);
    v.drive = big;
    v.surface = Surface::Water;
    pushVoice(v);
}

void AudioMix::hiss(const Vec3& pos, float litres, float speed) {
    if (litres <= 0.0f) return;
    const float a = arrive(pos, 7.0f, 60.0f, nullptr) * litres;
    m_hissAcc += a;
    m_hissPan += a * panOf(pos);
    m_hissFast += a * speed;
}

void AudioMix::endHiss(float dt) {
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);
    // Litres a second at the ear, so that it does not depend on the frame rate.
    const float flow = m_hissAcc / dt;
    const float want = 1.0f - std::exp(-flow / 5.0f);
    // Opens with the wheel, closes as the water comes down behind it.
    const float k = 1.0f - std::exp(-dt / (want > m_hissLevel ? 0.03f : 0.22f));
    m_hissLevel += (want - m_hissLevel) * k;
    if (m_hissAcc > 1.0e-6f) {
        m_hissSide += (m_hissPan / m_hissAcc - m_hissSide) * std::max(k, 0.2f);
        m_hissTone = lerpf(700.0f, 2600.0f, saturate(m_hissFast / m_hissAcc / 22.0f));
    }
    m_loop[(int)MixBus::Splash] = m_hissLevel * 0.62f;
    m_loopTone[(int)MixBus::Splash] = m_hissTone;
}

void AudioMix::setSkid(float amount, const Vec3& pos) {
    float muff = 0.0f;
    const float a = arrive(pos, 8.0f, 40.0f, &muff) * saturate(amount);
    m_loop[(int)MixBus::Skid] = a * 0.70f;
    m_loopTone[(int)MixBus::Skid] = lerpf(900.0f, 1600.0f, saturate(amount))
                                  * (1.0f - muff * 0.4f);
    m_skidPan = panOf(pos);
}

void AudioMix::setRoad(float speed, const Vec3& pos, float inside) {
    float muff = 0.0f;
    const float v = std::max(speed, 0.0f), a = arrive(pos, 7.0f, 90.0f, &muff);
    // The tyres go with the speed, the air with its square: at a hundred they are even.
    const float roll = 0.30f * std::pow(saturate(v / 38.0f), 1.25f), rush = 0.24f * std::min(v * v / (28.0f * 28.0f), 2.6f);
    m_roadIn = saturate(inside);
    m_loop[(int)MixBus::Road] = a * (roll + 0.6f * rush) * lerpf(1.0f, 0.62f, m_roadIn);
    m_loopTone[(int)MixBus::Road] = lerpf(320.0f, 1150.0f, saturate(v / 45.0f)) * (1.0f - 0.4f * muff);
    m_roadRush = rush / std::max(roll + rush, 1.0e-4f);
    m_roadPan = panOf(pos) * (1.0f - m_roadIn);
}

void AudioMix::update(float dt) {
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);
    std::memset(m_bus, 0, sizeof(m_bus));
    m_muffle = 0.0f;
    float muffAcc = 0.0f, muffW = 0.0f;

    // Loops first: they are the bed the one-shots sit on.
    for (int i = 0; i < (int)MixBus::Count; ++i) {
        if (m_loop[i] < 0.004f) continue;
        addBus((MixBus)i, m_loop[i]);
    }

    int w = 0;
    for (int i = 0; i < m_nVoice; ++i) {
        MixVoice& v = m_voice[i];
        v.age += dt;
        const float env = v.loop ? 1.0f
                                 : (1.0f - saturate(v.age / std::max(v.life, 0.01f)));
        const float a = v.amp * env;
        if (!v.loop && (v.age >= v.life || a < 0.003f)) continue;
        addBus(v.bus, a);
        muffAcc += (1.0f - v.bright) * a;
        muffW += a;
        m_voice[w++] = v;
    }
    m_nVoice = w;

    m_muffle = (muffW > 1.0e-4f) ? saturate(muffAcc / muffW) : 0.0f;

    float acc = 0.0f;
    for (int i = 0; i < (int)MixBus::Count; ++i) acc += m_bus[i] * m_bus[i];
    m_level = saturate(std::sqrt(acc) * m_master);
}

int AudioMix::voices(MixVoice* out, int maxOut) const {
    if (!out || maxOut <= 0) return 0;
    int n = 0;
    // Loops as sustained voices so the output does not have to know the buses.
    for (int i = 0; i < (int)MixBus::Count && n < maxOut; ++i) {
        if (m_loop[i] < 0.004f) continue;
        MixVoice v;
        v.bus = (MixBus)i;
        v.amp = m_loop[i] * m_master;
        v.tone = m_loopTone[i];
        v.noise = (i == (int)MixBus::Rain || i == (int)MixBus::Wind ||
                   i == (int)MixBus::Skid || i == (int)MixBus::Splash || i == (int)MixBus::Road) ? 0.92f : 0.35f;
        v.bright = (i == (int)MixBus::Rain) ? 0.80f : 0.35f;
        v.loop = true;
        v.life = 1.0f;
        if (i == (int)MixBus::Engine) {
            v.drive = m_engLoad;
            v.air = m_engBoost;
            v.pan = m_engPan;
        } else if (i == (int)MixBus::Skid) {
            v.pan = m_skidPan;
        } else if (i == (int)MixBus::Splash) {
            v.pan = m_hissSide;
        } else if (i == (int)MixBus::Road) {
            v.pan = m_roadPan; v.drive = m_roadIn; v.air = m_roadRush;
        }
        out[n++] = v;
    }
    for (int i = 0; i < m_nVoice && n < maxOut; ++i) {
        MixVoice v = m_voice[i];
        // Envelope is applied per sample in Output so a 12 ms buffer does
        // not freeze a footstep into a square pulse. Bus levels above
        // already used the decaying amp.
        v.amp *= m_master;
        if (v.amp < 0.003f) continue;
        out[n++] = v;
    }
    return n;
}

} // namespace pm
