// =============================================================================
//  ShoreRidesStalls.h - the six stalls of the midway as games. Each lives in its
//  stall's own space (NyShoreStalls.h): x to the player's left, z toward him, the
//  counter at 0, and aims at the very targets the park draws.
//
//      Ring o Roses    five rings over the necks of bottles. Held longer, thrown harder
//      Dead Eye        fourteen pellets at tin ducks; 200 points win
//      Regatta         water into a clown's swaying mouth, against five others
//      Milk Round      three balls for three pyramids of tin bottles
//      Swish           five balls at a hoop
//      Ring the Bell   three blows with a mallet: let go when it is highest
//
//  The odds are those of the thing itself - weight, bounce, the size of a hoop - and
//  no dice are thrown but for the rivals in the race.
// =============================================================================
#pragma once
#include <memory>
#include <string>
#include "../world/NyShoreScene.h"
#include "../world/NyShoreStalls.h"

namespace pm {
enum class ShoreCue : uint8_t { None, Coin, Board, Start, Stop, Bump, Splash, Shot, Tin, Clatter, Ring, Bell, Throw, Bounce, Net, Win, Lose, Ticket };

struct ShoreAim {
    double t = 0;
    Vec3 dir{ 0, 0, -1 };    // where he looks, in the stall's space
    bool held = false;
};

class ShoreStall {
public:
    static std::unique_ptr<ShoreStall> make(nyshore::Stall s, uint32_t seed);
    virtual ~ShoreStall() = default;

    // Any length of frame: it is cut into steps of a 240th of a second inside.
    void step(const ShoreAim& a, float dt);
    virtual void show(double t, ShoreScene& s) const = 0;
    virtual void line(char* out, int n) const = 0;    // the state of the game in a few words
    virtual float meter() const { return -1.0f; }     // 0..1 to draw a bar, below 0: none
    Vec3 eye() const { return m_eye; }                // in the stall's space

    nyshore::Stall game() const { return m_game; }
    bool over() const { return m_over; }
    int prize() const { return m_prize; }    // 0 nothing, 1 small, 2 middling, 3 the big one
    int score() const { return m_score; }
    ShoreCue takeCue() {
        const ShoreCue c = m_cue;
        m_cue = ShoreCue::None;
        return c;
    }

    static constexpr float kStep = 1.0f / 240.0f;

protected:
    virtual void tick(const ShoreAim& a) = 0;
    void end(int prize) {
        if (m_over) return;
        m_over = true;
        m_prize = prize;
        m_cue = prize ? ShoreCue::Win : ShoreCue::Lose;
    }
    nyshore::Stall m_game = nyshore::Stall::Rings;
    Vec3 m_eye{ 0, 1.62f, nyshore::kStallHand };
    int m_score = 0, m_prize = 0;
    bool m_over = false;
    ShoreCue m_cue = ShoreCue::None;

private:
    float m_left = 0;
};
int shoreTickets(int prize);
}    // namespace pm
