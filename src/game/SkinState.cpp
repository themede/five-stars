#include "SkinState.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>

namespace pm {

namespace {

float ramp(float from, float to, float v) { return smoothstep01((v - from) / (to - from)); }

// Eases with one time constant on the way up and another on the way down, seconds.
void ease(float& v, float target, float up, float down, float dt) {
    v = saturate(target + (v - target) * std::exp(-dt / (target > v ? up : down)));
}

uint8_t byte(float v) { return (uint8_t)std::lround(saturate(v) * 255.0f); }

const char* const kHeld[8] = { "blush", "face", "pallor", "blue", "goose", "sweat", "run", "veins" };

bool starts(const char* text, const char* with) { return text && std::strncmp(text, with, std::strlen(with)) == 0; }

} // namespace

void SkinState::init(uint32_t seed, float tanned) {
    SkinState fresh;
    std::copy(m_held, m_held + 9, fresh.m_held); fresh.m_holds = m_holds;      // what -living asked for stays
    *this = fresh;
    m_seed = (uint8_t)((seed * 2654435761u) >> 24);
    const float t = saturate(tanned), share[kSkinRegions] = { 1, 1, .45f, .15f, .3f };
    for (int i = 0; i < kSkinRegions; ++i) m_tan[i] = t * share[i];
    publish();
}

void SkinState::update(float dt, const SkinDrive& d, const FigureShape& shape) {
    if (!(dt > 0.0f)) return;
    dt = std::min(dt, 1.0f);

    // Blood leaves the skin when it is cold, when he is afraid and when he has lost it.
    const float chill = std::max(1.0f - ramp(24.0f, 30.0f, d.skinC), .8f * saturate(d.shiver));
    const float pale = saturate(std::max({ .75f * chill, .85f * saturate(d.fear), saturate(d.bloodLoss) }));
    ease(m_pallor, pale, d.fear > .5f ? 2.5f : 14.0f, 22.0f, dt);
    // Lips and nails: the blood that is left there has given its oxygen away.
    ease(m_blue, std::max(1.0f - ramp(20.0f, 26.5f, d.skinC), 1.0f - ramp(34.2f, 35.9f, d.coreC)), 25.0f, 40.0f, dt);

    // And comes back to it with work and heat. Fear and cold win over it.
    const float hot = std::max(ramp(.25f, .95f, d.effort), .9f * ramp(37.3f, 38.6f, d.coreC));
    ease(m_blush, hot * (1.0f - .8f * m_pallor), 11.0f, 45.0f, dt);
    ease(m_face, std::max(saturate(d.shame), .45f * ramp(.25f, .8f, chill)) * (1.0f - .5f * m_pallor), 3.5f, 16.0f, dt);

    // The sweat of heat comes from BodyHeat; hard work and a fright bring some at once.
    const float wash = saturate(d.rinse);
    const float damp_ = saturate(std::max({ saturate(d.sweat), .8f * ramp(.45f, 1.0f, d.effort), .3f * saturate(d.fear) }));
    ease(m_sweat, damp_ * (1.0f - wash), 16.0f, wash > .3f ? 4.0f : 70.0f, dt);
    ease(m_run, ramp(.45f, .95f, m_sweat), 14.0f, 30.0f, dt);

    ease(m_goose, saturate(std::max(1.0f - ramp(26.0f, 30.0f, d.skinC), .55f * saturate(d.fear))) * (1.0f - m_blush), 4.0f, 14.0f, dt);

    // Veins stand on what is dry and trained, and swell with work and heat.
    const float arms = std::max(shape.muscle[kForearmMuscles], shape.muscle[kUpperArmMuscles]);
    const float dry = 1.0f - ramp(.04f, .32f, shape.fat);
    const float swell = std::max(m_blush, ramp(33.5f, 35.5f, d.skinC));
    ease(m_vein, dry * lerpf(.18f, 1.0f, ramp(.4f, 1.5f, arms)) * lerpf(.55f, 1.0f, swell) * (1.0f - .6f * chill), 12.0f, 40.0f, dt);

    // A sunny day outdoors (a quarter of it in full sun) takes an eighth of the way to brown; it fades in weeks.
    if (d.days > 0.0f)
        for (int i = 0; i < kSkinRegions; ++i) {
            const float gain = .55f * saturate(d.sun) * (1.0f - saturate(d.cover[i])), loss = 1.0f / 28.0f, all = gain + loss, to = gain / all;
            m_tan[i] = saturate(to + (m_tan[i] - to) * std::exp(-all * d.days));
        }
    publish();
}

void SkinState::publish() {
    float* const value[8] = { &m_blush, &m_face, &m_pallor, &m_blue, &m_goose, &m_sweat, &m_run, &m_vein };
    for (int i = 0; i < 8; ++i) if (m_holds & (1u << i)) *value[i] = m_held[i];
    if (m_holds & (1u << 8)) m_tan[kSkinHead] = m_tan[kSkinForearm] = m_held[8];     // the lines stay where the shirt was
    m_look.blush = byte(m_blush); m_look.face = byte(m_face); m_look.pallor = byte(m_pallor); m_look.blue = byte(m_blue);
    m_look.goose = byte(m_goose); m_look.sweat = byte(m_sweat); m_look.run = byte(m_run);
    m_look.veinArm = byte(m_vein); m_look.veinNeck = byte(m_vein * .7f);
    for (int i = 0; i < kSkinRegions; ++i) m_look.tan[i] = byte(m_tan[i]);
    m_look.seed = m_seed;
    m_look.on = 255;
}

bool SkinState::stage(const char* text) {
    static const struct { const char* name; const char* as; } moods[] = {
        { "calm",   "blush=0,face=0,pallor=0,blue=0,goose=0,sweat=0,run=0" },
        { "spent",  "blush=1,face=0,pallor=0,blue=0,goose=0,sweat=1,run=1" },
        { "cold",   "blush=0,face=.4,pallor=.85,blue=.9,goose=1,sweat=0,run=0" },
        { "afraid", "blush=0,face=0,pallor=.9,blue=.15,goose=.6,sweat=.35,run=0" } };
    bool known = true;
    while (text && *text) {
        const char* end = std::strchr(text, ',');
        const size_t n = end ? (size_t)(end - text) : std::strlen(text);
        const char* eq = (const char*)std::memchr(text, '=', n);
        bool found = false;
        if (!eq) {
            for (const auto& m : moods) if (std::strlen(m.name) == n && !std::strncmp(text, m.name, n)) { stage(m.as); found = true; }
        } else {
            const size_t name = (size_t)(eq - text);
            const float v = saturate((float)std::atof(eq + 1));
            for (int i = 0; i < 8; ++i)
                if (std::strlen(kHeld[i]) == name && !std::strncmp(text, kHeld[i], name)) { m_held[i] = v; m_holds |= 1u << i; found = true; }
            if (name == 3 && !std::strncmp(text, "tan", 3)) { m_held[8] = v; m_holds |= 1u << 8; found = true; }
        }
        known = known && found;
        if (!end) break;
        text = end + 1;
    }
    publish();
    return known;
}

FigureShape shapeFromFat(float fatShare, float female) {
    FigureShape s;
    float lo = 0, hi = kMaxFat;
    for (int i = 0; i < 16; ++i) { const float mid = .5f * (lo + hi); (fatShareOf(mid, female) < fatShare ? lo : hi) = mid; }
    s.fat = .5f * (lo + hi);
    return s;
}

SkinDrive skinInAir(float airC, float effort, float fear) {
    SkinDrive d;
    d.effort = saturate(effort);
    d.fear = saturate(fear);
    d.skinC = clampf(31.2f + .22f * (airC - 18.0f) + 1.8f * d.effort, 20.0f, 36.0f);
    d.sweat = saturate(ramp(27.0f, 38.0f, airC) + .5f * d.effort * ramp(8.0f, 30.0f, airC));
    return d;
}

void skinCover(const char* top, bool outer, const char* legs, float cover[kSkinRegions]) {
    const bool vest = starts(top, "tank") || starts(top, "jersey_basket"), tee = (starts(top, "tee") && !starts(top, "tee_long")) || starts(top, "polo") || starts(top, "shirt_hawaii") || starts(top, "shirt_safari"), bare = !top || !*top;
    cover[kSkinHead] = 0;
    cover[kSkinForearm]  = outer || !(vest || tee || bare) ? 1.0f : 0.0f;
    cover[kSkinUpperArm] = outer || !(vest || bare) ? 1.0f : 0.0f;
    cover[kSkinTrunk]    = outer || !bare ? 1.0f : 0.0f;
    cover[kSkinLeg]      = starts(legs, "shorts") || !legs || !*legs ? 0.0f : 1.0f;
}

} // namespace pm
