// CityGamesPool.h - eight-ball on the tavern's table.
//
// The balls slide and roll on the cloth with all three spins, meet each other and the
// cushions' noses, and drop where the slate is cut away. Everything is flat: no jumps.
#pragma once
#include <vector>
#include "CityGamesBall.h"
#include "CityGamesMind.h"

namespace pm {

struct PoolBall { Vec3 pos, vel, spin; bool in = true; };          // pos and vel on the cloth, y = 0

struct PoolShot { Vec3 dir{ 1, 0, 0 }; float power = 0.5f, side = 0, high = 0; };   // side, high: where the tip meets it, -1..1

struct PoolTable {
    static constexpr float kR = 0.0286f, kHalfX = 0.99f, kHalfZ = 0.495f, kStep = 1.0f / 1600.0f;
    static constexpr float kFastest = 7.5f;                        // m/s at full strength
    PoolBall ball[16];                                             // 0 the cue ball, 8 the black
    // What happened since strike().
    int  first = 0;                                                // the first ball touched, 0 none
    bool railAfter = false, scratch = false;
    int  rails = 0;                                                // balls that met a cushion
    std::vector<int> potted;

    void rack(uint32_t seed);
    void strike(const PoolShot& s);
    bool step(GameSounds* out = nullptr);                          // one kStep; false when all lie still
    bool still() const;
    bool free(const Vec3& p, int but = 0) const;                   // room for ball `but`
    static const Vec3& pocket(int i);                              // 0..5
    static float mouth(int i);
    double energy() const;                                         // of movement, for a kilogram of ball
};

struct PoolGame {
    enum class Turn : int { Place = 0, Aim, Rolling, Over };
    PoolTable table;
    Turn turn = Turn::Aim;
    bool mine = true, open = true, breaking = true;
    int  group = 0;                                                // the player's: 1 solids, 2 stripes, 0 not yet
    int  strength = 1, winner = 0, run = 0, bestRun = 0;
    PoolShot shot;                                                 // the one being aimed, or just made
    float said = 0;
    std::string word;

    void begin(int skill, bool playerBreaks, uint32_t seed);
    ~PoolGame() { stop(); }
    PoolGame() = default;
    PoolGame(const PoolGame&) = delete;
    PoolGame& operator=(const PoolGame&) = delete;

    void update(float dt, GameSounds* out);
    bool place(const Vec3& p);                                     // the cue ball in hand
    void strike(const PoolShot& s, GameSounds* out);
    int  leftOf(int group_) const;
    int  groupOf(bool player) const { return !group ? 0 : player ? group : 3 - group; }
    bool legalFirst(int ball, bool player) const;
    // What the house would play here, by trying many shots out. Runs on its own thread in a game.
    static PoolShot choose(const PoolTable& t, int group_, bool open_, int skill, uint32_t seed, bool inHand, Vec3* put, const std::atomic<bool>* halt = nullptr);

private:
    void stop() { m_halt = true; if (m_think.joinable()) m_think.join(); m_halt = false; }
    void settle();
    void say(const std::string& w) { word = w; said = 2.6f; }
    std::thread m_think;
    std::atomic<bool> m_halt{ false }, m_ready{ false };
    PoolShot m_plan;
    Vec3 m_put;
    float m_left = 0, m_wait = 0;
    uint32_t m_seed = 1;
};

} // namespace pm
