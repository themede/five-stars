// =============================================================================
//  StreetHit.h - a car runs into the street, and the street gives way.
//
//  Thousands of things stand about; standing, one is a row in a table and costs
//  nothing. The ones a moving car could reach are put into a physics world of
//  their own (phys/World.h, phys/Break.h), bolted down as they are. In that world
//  the car is a STAND-IN: a body of its weight that begins every frame where the
//  car began it, runs the frame's steps, and hits what it hits. What it then
//  differs by from the car's own path - speed, turn, place - is what the hit cost,
//  and the car is given exactly that (StreetPush). So a square hit, a clip with the
//  wing and a post falling on the roof are one rule.
//
//  Walls are there for the things, not for the stand-in: the car's own chassis has
//  already met those.
//
//  No device and no car in here: tests/street_things.cpp drives it with a box.
// =============================================================================
#pragma once
#include <functional>
#include <unordered_map>
#include <vector>
#include "../phys/Break.h"
#include "../phys/World.h"
#include "../world/StreetKinds.h"

namespace pm {

struct StreetCar {
    Vec3  center, half;            // the body's box
    Quat  rot = Quat::identity();
    Vec3  vel, spin;
    float mass = 1350.0f;
};

struct StreetPush {
    bool  any = false;
    Vec3  dv, dx;                  // to add to the car's speed and place, flat
    float dw = 0.0f, dyaw = 0.0f;  // and to its turning and heading
    float energy = 0.0f;           // J the car lost
    Vec3  at;                      // where
};

struct StreetNews {
    enum Kind : uint8_t { Down, Snapped, Knock } kind = Knock;     // left its foot; a part came off; it landed or was hit
    int   thing = -1;
    Vec3  at, dir;
    float energy = 0.0f;
};

struct StreetPiece { int thing = -1, piece = 0; Mat4 at; Vec3 pos; };

class StreetHit : private PhysStepHook {
public:
    ~StreetHit() override { shutdown(); }
    void init(std::vector<StreetThing> things, StaticWorld::HeightFn ground, void* user);
    void shutdown();
    // The boxes round the car that are not things. The first kWalls are taken.
    struct Wall { Vec3 center, half; };
    void setWalls(const std::vector<Wall>& near_);

    // A frame. `car`: null when nobody drives. `at`: where to look for things that
    // may go home again.
    StreetPush update(float dt, const StreetCar* car, const Vec3& eye, const Vec3& look);
    void reset();                  // everything back on its foot

    int  find(const Vec3& foot) const;                    // -1: no such thing
    bool down(int thing) const { return m_state[(size_t)thing].down; }
    bool down(const Vec3& foot) const { const int i = find(foot); return i >= 0 && down(i); }
    const StreetThing& thing(int i) const { return m_things[(size_t)i]; }
    int  count() const { return (int)m_things.size(); }
    const std::vector<int>& fallen() const { return m_down; }
    float groundAt(float x, float z) const { return m_static.groundAt(x, z); }

    std::vector<StreetNews> news;                         // whoever reads it clears it
    std::function<void(int thing, bool down)> onChange;   // it is not where it stood; it is again
    // Every part of everything that is down, as it lies this frame.
    const std::vector<StreetPiece>& pieces() const { return m_pieces; }

    float homeAfter = 320.0f;      // m from the eye at which a fallen thing is put back
    int   lyingMost = 150;
    struct Stats { float plantMs = 0.0f; int planted = 0, down = 0, awake = 0; float ms = 0.0f; };
    const Stats& stats() const { return m_stats; }

    static constexpr int kWalls = 400;

private:
    struct State { uint32_t id = 0; bool down = false; };
    static int64_t cell(float x, float z) { return ((int64_t)std::floor(x / 16.0f) << 32) ^ (uint32_t)(int)std::floor(z / 16.0f); }
    void plantNear(const StreetCar& car);
    void makeWay(const StreetCar& car);
    static bool still(const StreetCar& car);
    bool under(const StreetCar& car, const Vec3& p) const;
    bool closeTo(const StreetCar& car) const;
    void stand(const StreetCar& car, const Vec3& from, float yawBack);
    void leave();
    void home(int thing);
    void beforeStep(float dt) override;
    void afterStep(float dt) override;

    std::vector<StreetThing> m_things;
    std::vector<State>       m_state;
    std::unordered_map<int64_t, std::vector<int>> m_cells;
    std::vector<int>         m_planted, m_down;
    std::vector<StreetPiece> m_pieces;
    std::vector<int>         m_walls;
    StaticWorld m_static;
    PhysWorld   m_world;
    BreakWorld  m_break;
    int   m_body = -1;             // the stand-in, or -1
    Vec3  m_x0, m_v0, m_wheel[4];  // how the frame began
    float m_y0[4] = {}, m_t = 0.0f;
    std::vector<float> m_quiet;    // by body: s until it may be heard again
    bool  m_ready = false;
    Vec3  m_lastCar;
    Stats m_stats;
};

} // namespace pm
