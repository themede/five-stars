// =============================================================================
//  Mix.h - what actually arrives at one ear.
//
//  Every system already knew how loud it was at the source: a footstep carries
//  a surface and a strength, the engine publishes rpm and load, weather has a
//  rain/wind 0..1, a rifle has metres of carry. None of them knew the rest.
//  This is the missing mix - distance, the walls from Hearing.h, and a decay
//  so a bang is a bang rather than a level that sticks.
//
//  It does not play anything. Output.h turns the same numbers into PCM. Tests
//  and a HUD can read the buses without a device.
//
//  Units: metres, seconds, 0..1 gains. Same LH coords as the rest.
// =============================================================================
#pragma once
#include "Hearing.h"
#include "../weapon/WeaponTypes.h"
#include <cstdint>

namespace pm {

struct EngineAudio;
class EngineVoice;

enum class MixBus : int {
    Foot = 0, Engine, Wind, Rain, Thunder, Gun, Impact, Skid, Splash, Road, Count
};
const char* mixBusName(MixBus b);

// A landing the gait already measured. Copied rather than including
// Locomotion.h: audio should not pull the skeleton in to hear a foot.
struct MixStep {
    Vec3    pos;
    Surface surface = Surface::Dirt;
    float   strength = 0.5f;
    float   loudness = 0.5f;
};

// What the rain falls on, as heard from here. All 0..1, all 0 = open street.
struct RainHeard {
    float roof = 0.0f;          // a roof overhead: the hush goes, drumming comes
    float car = 0.0f;           // sitting in one: drops on thin steel
    float puddle = 0.0f;        // standing water near the ear: plinks
    float drip = 0.0f;          // only the edges are still giving
};

// How a surface colours a footstep: the tone and the noise, not a sample name.
struct MixTimbre {
    float tone = 420.0f;        // Hz, the body of the hit
    float noise = 0.70f;        // 0 = pitched, 1 = grit
    float decay = 0.11f;        // seconds the envelope lasts
    float bright = 0.45f;       // high-frequency leftover after the hit
};

MixTimbre mixTimbre(Surface s);

// One decaying voice the output can synthesise. Positions are already gone:
// distance and occlusion were applied when the voice was born. The extra
// fields are what stop every bang being the same saw-plus-hiss: a foot
// keeps its surface, a gun keeps how far it carries, the engine keeps
// load and boost so the device can build a note instead of a tone.
struct MixVoice {
    MixBus   bus = MixBus::Foot;
    uint32_t id = 0;            // stable across buffers so filters can ring
    float    amp = 0.0f;
    float    tone = 120.0f;     // Hz, or rpm on the engine loop
    float    noise = 0.5f;
    float    bright = 0.4f;
    float    age = 0.0f;
    float    life = 0.10f;
    float    pan = 0.0f;        // -1 left, +1 right, already distance-narrowed
    float    drive = 0.0f;      // heel weight / engine load / gun mass
    float    air = 0.0f;        // turbo / splash / extra hiss
    Surface  surface = Surface::Dirt;
    bool     loop = false;
};

class AudioMix {
public:
    void setEar(const Vec3& pos, const Vec3& fwd = Vec3(0, 0, 1));
    const Vec3& ear() const { return m_ear; }

    void setWalls(const HearWall* walls, int count);
    void setMaster(float v) { m_master = saturate(v); }
    float master() const { return m_master; }

    // ---- one shots ---------------------------------------------------------
    void foot(const MixStep& s);
    void gun(const Vec3& muzzle, float carryMetres, float loudness = 1.0f);
    void impact(const Vec3& pos, float energyJ);
    // Thunder is already shaped by distance when Weather hands it over.
    void clap(const Vec3& pos, float loudness);

    // ---- loops, written every frame ----------------------------------------
    // With a `voice` (EngineVoice.h) the car sounds like itself, and its shots and
    // its dump valve come out of the voice too; without one it is the plain four of
    // before. The voice has to outlive the next AudioOut::render. `inside` 0..1 is how
    // much of the ear sits in its cabin, `loud` 0..1 a freer exhaust than it was sold with.
    void setEngine(const EngineAudio& a, const Vec3& pos, EngineVoice* voice = nullptr,
                   float inside = 0.0f, float loud = 0.0f);
    void setWind(float loudness);
    void setRain(float loudness);
    void setRain(float loudness, const RainHeard& on);
    void setSkid(float amount, const Vec3& pos);
    // The car the ear rides in or stands by, rolling: tyres on asphalt and the air that
    // the body tears. `speed` in m/s, 0 with no wheel on the ground; `inside` 0..1 as above.
    // It is all an electric car has to say at speed.
    void setRoad(float speed, const Vec3& pos, float inside = 0.0f);

    // ---- water thrown up (StreetWater::hits) -------------------------------
    // One splash: a shoe, somebody falling, a drip off an awning.
    void splash(const Vec3& pos, float litres, float speed);
    // Tyres are one sound, not a splash a frame. Between beginHiss and endHiss
    // every wheel in water adds its litres; endHiss turns them into the loop.
    void beginHiss() { m_hissAcc = 0.0f; m_hissPan = 0.0f; m_hissFast = 0.0f; }
    void hiss(const Vec3& pos, float litres, float speed);
    void endHiss(float dt);

    void update(float dt);

    float bus(MixBus b) const { return m_bus[(int)b]; }
    float level() const { return m_level; }          // mix of everything at the ear
    float muffle() const { return m_muffle; }        // 0 clear, 1 behind a berm

    int voices(MixVoice* out, int maxOut) const;
    int voiceCount() const { return m_nVoice; }

    const RainHeard& rainOn() const { return m_rainOn; }

    // What the engine was doing when setEngine last ran. Output needs the
    // real rpm, not a 40-200 Hz stand-in, or every car is a sawtooth.
    float engineRpm() const { return m_engRpm; }
    float engineLoad() const { return m_engLoad; }
    float engineBoost() const { return m_engBoost; }
    bool  engineCrank() const { return m_engCrank; }
    bool  engineLimit() const { return m_engLimit; }
    EngineVoice* engineVoice() const { return m_engVoice; }
    float engineArrive() const { return m_engArrive; }      // distance and walls, 0..1
    float enginePan() const { return m_engPan; }

private:
    float arrive(const Vec3& pos, float ref, float maxDist, float* muffleOut) const;
    float panOf(const Vec3& pos) const;
    void  pushVoice(const MixVoice& v);
    void  addBus(MixBus b, float amp);

    Vec3  m_ear;
    Vec3  m_fwd = Vec3(0, 0, 1);
    HearWall m_walls[48];
    int   m_nWall = 0;
    float m_master = 0.55f;

    float m_bus[(int)MixBus::Count] = {};
    float m_loop[(int)MixBus::Count] = {};
    float m_loopTone[(int)MixBus::Count] = {};
    float m_level = 0.0f;
    float m_muffle = 0.0f;

    MixVoice m_voice[24];
    int   m_nVoice = 0;
    uint32_t m_nextId = 1;

    float m_engRpm = 0.0f;
    float m_engLoad = 0.0f;
    float m_engBoost = 0.0f;
    float m_engPan = 0.0f;
    bool  m_engCrank = false;
    bool  m_engLimit = false;
    EngineVoice* m_engVoice = nullptr;
    float m_engArrive = 0.0f;
    float m_skidPan = 0.0f;
    float m_roadPan = 0.0f, m_roadIn = 0.0f, m_roadRush = 0.0f;
    RainHeard m_rainOn;
    float m_hissAcc = 0.0f, m_hissPan = 0.0f, m_hissFast = 0.0f;
    float m_hissLevel = 0.0f, m_hissSide = 0.0f, m_hissTone = 0.0f;
};

} // namespace pm
