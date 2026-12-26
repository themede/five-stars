// =============================================================================
//  EngineVoice.h - the engine of one car, made sample by sample.
//
//  No recordings. Every cylinder pushes its own pulse into its own exhaust, in
//  the order it really fires; the pipe rings, the silencer dulls it, and round
//  that lie the intake, the valve gear, a diesel's knock, a turbo, a blower. An
//  electric car has none of it: a motor and the current that feeds it.
//
//  What a car is made of is an EngineTone: a row of numbers, no state. carTone()
//  has one for every car of the fleet, engineTone() reads one off any EngineSpec
//  (motorcycles, trucks, a car nobody has listened to yet).
//
//  Use, once a frame:
//      voice.fit((int)kind, engine.spec());                  // costs nothing if it is the same car
//      mix.setEngine(engine.audio(), pos, &voice, inside, loud);
//  AudioOut plays it. render() needs no device, so a test can measure it.
//
//  All of it on one thread, like the rest of the mix.
// =============================================================================
#pragma once
#include "../vehicle/Engine.h"
#include <cstdint>
#include <memory>

namespace pm {

constexpr int kVoiceCylinders = 16;

// How the pistons stand, as far as the ear cares: who fires when, and into which
// of the two exhausts.
enum class EnginePlan : int {
    Inline = 0,         // evenly into one pipe
    Banks,              // evenly, left and right in turn: V6, flat plane V8, V10, V12, W16
    CrossV8,            // evenly in all, unevenly in each pipe
    Boxer4,             // left left right right, and one side's headers are longer
    OddV10,             // 90 and 54 degrees in turn: a crank without split pins
    Rotary,             // two rotors, three faces each, a cycle of three turns
    VTwin,
    Electric,
    Count
};

struct EngineTone {
    EnginePlan plan = EnginePlan::Inline;
    int   cylinders = 4;
    float idleRpm = 800.0f, topRpm = 7000.0f;   // where rpmNorm is 0 and 1

    // ---- exhaust ----
    float header  = 0.0f;       // ms, how unequal the headers are
    float spread  = 0.10f;      // how unlike each other the cylinders are
    float pipe    = 2.8f;       // m, from the valves to the silencer
    float ring    = 0.45f;      // 0..1, how much of a wave comes back up it
    float open    = 0.45f;      // 0 a limousine's silencers, 1 none
    float rasp    = 0.45f;      // steepness of the pulse and the tearing of the gas
    float lump    = 0.05f;      // how badly it ticks over
    float crackle = 0.0f;       // shots in the pipe with the pedal up
    float deep    = 0.45f;      // under 140 Hz
    float mouthHz[2] = { 420.0f, 1500.0f };     // where the exhaust sings
    float mouth[2]   = { 0.40f, 0.25f };

    // ---- the rest of a burning engine ----
    float intake  = 0.40f, intakeHz = 220.0f;
    float cam     = 0.0f;       // 0..1 of the rev range where a second cam comes in, 0: none
    float ticks   = 0.30f;      // valve gear and chain
    float fan     = 0.0f;       // a big cooling fan
    float knock   = 0.0f;       // diesel
    float whistle = 0.0f, whistleHz = 6000.0f;  // turbo, and its note at full boost
    float valve   = 0.0f;       // dump valve: 1 a sneeze, -1 none, so the air flutters back
    float blower  = 0.0f;       // supercharger
    float gear    = 0.0f;       // straight cut gears

    // ---- electric ----
    float motor   = 0.0f;
    float poles   = 24.0f;      // whines to a turn of the rotor
    float hum     = 0.0f;       // the note that is played on purpose

    float close   = 0.3f;       // how much of it gets into the cabin past the bulkhead
    float level   = 0.10f;      // how loud it is at the top, pedal down: RMS over 250 Hz
};

EngineTone engineTone(const EngineSpec& s);
// `kind` is (int)CarKind. A car the table does not know, or one that has been given
// another sort of engine, is read off the spec.
EngineTone carTone(int kind, const EngineSpec& s);
int        carToneCount();
const char* enginePlanName(EnginePlan p);

// Firings a second, by what is heard: the physics count four cylinders in cars that
// have twelve.
float toneFiringHz(const EngineTone& t, float rpm);

class EngineVoice {
public:
    static constexpr int kRate = 44100;

    EngineVoice();
    virtual ~EngineVoice();
    EngineVoice(const EngineVoice&) = delete;
    EngineVoice& operator=(const EngineVoice&) = delete;

    // Another car: the old one fades out in 20 ms and the new one in, so it may be
    // called at any moment. It listens to itself first, a few milliseconds of work, and
    // evens out what its pipes make too loud or too quiet along the revs.
    void fit(const EngineTone& t);
    void fit(int kind, const EngineSpec& s);
    const EngineTone& tone() const { return m_tone; }

    // Once a frame; AudioMix::setEngine does it. `inside` 0 the street, 1 the
    // driver's seat. `loud` 0 as from the factory, 1 a pipe with nothing in it.
    // `wall` 1: behind something solid.
    void set(const EngineAudio& a, float inside, float loud, float wall = 0.0f) {
        m_now = a; m_inside = saturate(inside); m_loud = saturate(loud); m_wall = saturate(wall);
    }

    // The next `n` samples of each ear, -1..1. Virtual, so that whoever plays the
    // mix without an engine does not have to link one.
    virtual void render(float* l, float* r, int n);
    void reset();                       // as if just made, the same car in it

private:
    struct Works;
    std::unique_ptr<Works> m_works;
    EngineTone  m_tone;
    EngineAudio m_now;
    float m_inside = 0.0f, m_loud = 0.0f, m_wall = 0.0f;
    int   m_kind = -1;                  // what fit() was last given
    float m_key[6] = {};
};

} // namespace pm
