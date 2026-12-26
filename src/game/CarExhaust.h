// =============================================================================
//  CarExhaust.h - what comes out of the pipes, and the smoke of tyres and fires.
//
//  Every car has its pipes where its model has them: assets/cars/pipes/<Name>.txt,
//  a line for each mouth. Out of them comes what that engine makes at that moment:
//
//    * steam, when it is cold outside or the engine has just been started;
//    * the thin blue haze of petrol, thicker from the carburettors of an old car;
//    * soot, when a diesel is given more fuel than its turbo has air for yet;
//    * a flame and a bang, when the pedal comes up at high revs or the limiter cuts.
//      EngineAudio counts the bangs, so what is seen is what is heard.
//
//  One pool of puffs for everybody, so that it has one limit. Once a frame:
//
//      ex.begin(eye, air);  ex.feed(engine) for each that runs;  ex.end(dt);
//      ex.draw(gfx);        ex.lights(...)
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>
#include "../core/Math.h"
#include "../vehicle/Drivetrain.h"

namespace pm {

class Renderer;
struct ParticleVertex;
struct PunctualLight;

struct ExhaustPipe { Vec3 at, dir = Vec3(0, 0, -1); float r = 0.03f; };       // body axes, but y from the road
struct ExhaustKit {
    std::vector<ExhaustPipe> pipes;
    bool  electric = false, diesel = false;
    float old = 0;              // 0..1: carburettors and no catalyst
    float crackle = 0.3f;       // how readily it bangs
};
const ExhaustKit& exhaustKit(CarKind kind, const std::string& root);          // read once

struct ExhaustAir { Vec3 wind; float degrees = 20, rain = 0; };

struct ExhaustEngine {
    uint32_t id = 0;            // the same car every frame
    CarKind  kind = CarKind::Sedan;
    Vec3     pos, vel;          // its centre of mass
    Quat     rot;
    float    cg = 0.5f;         // height of that above the road
    float    revs = 0, throttle = 0, load = 0, boost = 0;                     // 0..1
    float    coolant = 90;      // degrees
    float    free = 0;          // 0..1, how much of the silencer is gone
    bool     firing = true, cranking = false;
    uint32_t pops = 0;          // bangs so far
};

class CarExhaust {
public:
    void setRoot(const std::string& r) { m_root = r; }
    void begin(const Vec3& eye, const ExhaustAir& air) { m_eye = eye; m_air = air; }
    void feed(const ExhaustEngine& e);
    void end(float dt);
    void draw(Renderer& gfx);
    int  lights(PunctualLight* out, int most) const;                          // of the flames

    // Anybody else's smoke, in the same pool.
    struct Puff {
        Vec3  pos, vel, col = Vec3(0.8f, 0.8f, 0.82f);
        float life = 1, age = 0, from = 0.1f, to = 0.8f, alpha = 0.3f, rnd = 0;
        float rise = 0.35f, drag = 1.6f, windy = 0.6f;                        // m/s in still air, 1/s, share of the wind it takes on
        float dense = 0;                                                      // 1: soot, which hangs instead of melting
        bool  fire = false;
    };
    void puff(const Puff& p);
    float dice() { m_rng = m_rng * 1664525u + 1013904223u; return (float)(m_rng >> 8 & 0xFFFFFF) / 16777216.0f; }

    size_t count() const { return m_puffs.size(); }
    const std::vector<Puff>& puffs() const { return m_puffs; }
    static constexpr size_t kMost = 1100;
    static constexpr float  kFar = 65.0f;                                     // metres: nobody sees an exhaust further off

private:
    struct Engine {
        ExhaustEngine now;
        float due = 0, soot = 0, pedal = 0, warm = 0, start = 0, flash = 0, spun = 0;
        uint32_t pops = 0;
        int   pipe = 0;
        bool  fed = false, fresh = true, was = false;
        Vec3  light;
    };
    void run(Engine& e, float dt);
    void bang(Engine& e, const ExhaustKit& kit);

    std::string m_root;
    Vec3 m_eye;
    ExhaustAir m_air;
    std::unordered_map<uint32_t, Engine> m_engines;
    std::vector<Puff> m_puffs;
    std::vector<ParticleVertex> m_out;
    std::vector<std::pair<float, int>> m_order;
    uint32_t m_rng = 0x51F15EEDu;
};

// Everybody else: the traffic, those who leave the kerb or come to it, the buses. Their
// revs are guessed from the speed, as if through a box of six.
class Traffic;
class CurbCars;
class CityFleet;
void feedStreet(CarExhaust& ex, const Traffic& traffic, const CurbCars* kerb, const CityFleet* fleet);

} // namespace pm
