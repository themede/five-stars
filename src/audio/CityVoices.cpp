#include "CityVoicesKit.h"
#include <cstring>

namespace pm {
namespace {

using G = CityGroup;
//                 name            group     level  ref  reach weight typical
constexpr CityVoiceInfo kInfo[kCityVoiceKinds] = {
    { "train roll",     G::Rail,    0.95f, 14.0f, 330.0f, 1.6f, 0.15f },
    { "viaduct",        G::Rail,    0.80f, 12.0f, 240.0f, 1.5f, 0.15f },
    { "train motor",    G::Rail,    0.40f,  8.0f, 120.0f, 0.9f, 0.12f },
    { "train brake",    G::Rail,    0.45f, 12.0f, 220.0f, 1.3f, 0.10f },
    { "train squeal",   G::Rail,    0.38f, 14.0f, 300.0f, 1.2f, 0.10f },
    { "door chime",     G::Signal,  0.42f,  7.0f,  75.0f, 1.5f, 0.12f },
    { "vehicle",        G::Engine,  0.62f,  4.5f, 130.0f, 1.0f, 0.13f },
    { "traffic wash",   G::Bed,     0.30f, 60.0f, 900.0f, 1.8f, 0.12f },
    { "horn",           G::Signal,  0.55f, 11.0f, 420.0f, 1.5f, 0.17f },
    { "air brake",      G::Signal,  0.40f,  6.0f,  90.0f, 1.0f, 0.08f },
    { "reversing beep", G::Signal,  0.26f,  8.0f, 130.0f, 0.8f, 0.12f },
    { "siren",          G::Siren,   0.70f, 24.0f, 900.0f, 2.0f, 0.18f },
    { "ship horn",      G::Water,   0.85f, 60.0f,1700.0f, 2.0f, 0.18f },
    { "ship engine",    G::Water,   0.55f, 22.0f, 380.0f, 0.9f, 0.13f },
    { "buoy bell",      G::Water,   0.40f, 18.0f, 420.0f, 0.9f, 0.05f },
    { "gulls",          G::Bird,    0.32f, 12.0f, 260.0f, 1.0f, 0.06f },
    { "pigeons",        G::Bird,    0.20f,  4.0f,  45.0f, 0.7f, 0.06f },
    { "lapping water",  G::Water,   0.36f,  8.0f, 110.0f, 1.1f, 0.08f },
    { "wind in cables", G::Water,   0.34f, 40.0f, 420.0f, 0.8f, 0.10f },
    { "hammering",      G::Work,    0.50f, 11.0f, 300.0f, 1.0f, 0.07f },
    { "drill",          G::Work,    0.50f, 11.0f, 280.0f, 1.0f, 0.13f },
    { "compressor",     G::Work,    0.34f,  8.0f, 170.0f, 0.7f, 0.12f },
    { "vent",           G::Air,     0.16f,  4.0f,  45.0f, 0.6f, 0.11f },
    { "steam",          G::Air,     0.20f,  4.0f,  50.0f, 0.7f, 0.09f },
    { "clatter",        G::Life,    0.24f,  4.5f,  40.0f, 0.9f, 0.05f },
    { "shop door",      G::Signal,  0.32f,  4.0f,  40.0f, 0.9f, 0.05f },
    { "dog",            G::Signal,  0.50f,  8.0f, 200.0f, 1.0f, 0.09f },
    { "basketball",     G::Life,    0.42f,  8.0f, 130.0f, 1.0f, 0.06f },
    { "room air",       G::Bed,     0.16f, 30.0f, 200.0f, 1.6f, 0.10f },
    { "murmur",         G::People,  0.30f,  7.0f,  80.0f, 1.3f, 0.08f },
    { "market call",    G::People,  0.40f,  8.0f, 130.0f, 1.2f, 0.10f },
    { "playground",     G::People,  0.36f, 11.0f, 150.0f, 1.1f, 0.07f },
    { "saxophone",      G::Music,   0.42f,  8.0f, 170.0f, 1.7f, 0.15f },
    { "violin",         G::Music,   0.34f,  7.0f, 130.0f, 1.7f, 0.13f },
    { "buckets",        G::Music,   0.44f,  9.0f, 190.0f, 1.6f, 0.10f },
    { "carousel organ", G::Music,   0.42f, 13.0f, 200.0f, 1.6f, 0.14f },
    { "church bell",    G::Bell,    0.80f, 45.0f,1100.0f, 2.2f, 0.10f },
};

} // namespace

const CityVoiceInfo& cityVoiceInfo(CityVoiceKind k) {
    return kInfo[(int)k < kCityVoiceKinds ? (int)k : 0];
}

float cityVoiceLife(CityVoiceKind k, int variant, uint32_t seed) {
    switch (k) {
    case CityVoiceKind::DoorChime: return 3.4f;
    case CityVoiceKind::Horn:      return cityvoice::hornLife(variant, seed);
    case CityVoiceKind::AirBrake:  return 1.6f;
    case CityVoiceKind::ShipHorn:  return cityvoice::shipHornLife(variant);
    case CityVoiceKind::ShopDoor:  return 2.4f;
    case CityVoiceKind::Dog:       return cityvoice::dogLife(variant, seed);
    case CityVoiceKind::HourBell:  return cityvoice::bellLife(variant);
    default:                       return 0.0f;
    }
}

void CityVoice::start(CityVoiceKind kind, int variant, uint32_t seed) {
    using namespace cityvoice;
    m_kind = kind;
    m_age = 0.0f;
    m_life = cityVoiceLife(kind, variant, seed);
    m_synth = nullptr;
    for (auto make : { makeRail, makeRoad, makeShore, makeWorks, makePeople, makeMusic })
        if ((m_synth = make(m_room, kind, variant, seed)) != nullptr) return;
}

void CityVoice::render(float* out, int n, const CityDrive& d) {
    if (!m_synth) { std::memset(out, 0, (size_t)n * sizeof(float)); return; }
    CityDrive safe = d;
    safe.pitch = clampf(d.pitch, 0.5f, 2.0f);
    safe.speed = std::max(d.speed, 0.0f);
    safe.effort = saturate(d.effort);
    safe.wet = saturate(d.wet);
    m_synth->render(out, n, safe);
    // Noise has no highest peak, only an unlikely one. The rare one is bent, not cut.
    for (int i = 0; i < n; ++i) {
        const float a = std::fabs(out[i]);
        if (a > 0.75f) out[i] = std::copysign(0.75f + 0.22f * std::tanh((a - 0.75f) / 0.22f), out[i]);
    }
    if (m_life <= 0.0f) return;
    // The end of a one-shot, whatever is still ringing in it.
    const float dt = safe.pitch / (float)kCityRate, tail = 0.08f;
    if (m_age + (float)n * dt > m_life - tail)
        for (int i = 0; i < n; ++i) out[i] *= saturate((m_life - m_age - (float)i * dt) / tail);
    m_age += (float)n * dt;
    if (m_age >= m_life) m_synth = nullptr;
}

namespace cityvoice {

void Throat::vowel(int v, float k) {
    static constexpr float kVowel[7][3] = { { 730, 1090, 2440 }, { 530, 1840, 2480 }, { 300, 2250, 3000 }, { 570, 840, 2410 },
                                            { 320, 870, 2240 },  { 640, 1190, 2390 }, { 490, 1350, 1690 } };
    for (int i = 0; i < 3; ++i) f[i] += (kVowel[v % 7][i] * size - f[i]) * k;
}
void Throat::shape(float dt) {
    mouth[0].set(f[0], 6.0f, dt);
    mouth[1].set(f[1], 9.0f, dt);
    mouth[2].set(f[2], 9.0f, dt);
}

} // namespace cityvoice
} // namespace pm
