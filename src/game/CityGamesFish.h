// CityGamesFish.h - a rod off the piers: cast, wait, strike, bring it in.
#pragma once
#include "CityGamesBall.h"

namespace pm {

struct FishKind {
    const char* name;
    float from, to;                              // hours it feeds; past midnight when from > to
    int   sky;                                   // 0 any, 1 dry, 2 rain, 3 fog
    float often, light, heavy;                   // how common; kilograms
    float fight;                                 // how hard for its weight
    const char* note;
};
constexpr int kFish = 16;
const FishKind& fishKind(int i);

struct FishFeed {
    float dt = 0;
    Vec3  feet, aim;                             // the view's direction
    bool  hold = false;                          // the button: charges the cast, strikes, reels
    float hour = 12, rain = 0, fog = 0;
    float water = -0.35f;                        // the surface where the float is
    bool  open = true;                           // water where a cast at that length would fall
};

class FishGame {
public:
    enum class State : int { Ready = 0, Charging, Flying, Waiting, Bite, Fight, Landed, Lost };
    void  begin(uint32_t seed);
    void  update(const FishFeed& f, GameSounds* out);

    State state = State::Ready;
    float power = 0;                             // of the cast
    float tension = 0;                           // 0..1.2; it parts when left above one
    float line = 0;                              // metres out
    float slack = 0;                             // 0..1: how near the hook is to falling out
    int   fish = -1;                             // what is on it, or was
    float kilos = 0;
    bool  running = false;                       // it is making off
    int   caught = -1;                           // set once when one is landed
    const char* word = "";
    float said = 0;
    Vec3  grip, tip, floatAt;                    // of the rod, and on the water
    float bend = 0;
    static Vec3 reach(const Vec3& feet, const Vec3& aim, float power);     // where a cast comes down, on y = 0
    // Which one takes it at this hour under this sky; -1 when `roll` 0..1 is over all of them.
    static float appetite(int kind, float hour, float rain, float fog);
    static int   taker(float hour, float rain, float fog, float roll);

private:
    float rnd();
    void  lose(const char* why, GameSounds* out);
    float m_time = 0, m_wait = 0, m_turn = 0, m_over = 0, m_strength = 1, m_nibble = 0;
    Vec3  m_from, m_to, m_side;
    bool  m_was = false;
    uint32_t m_seed = 1;
};

} // namespace pm
