// CityGamesBall.h - a ball that bounces, and the two games with one: basketball at the
// street courts and one-wall handball on Pier 19.
#pragma once
#include <vector>
#include "../core/Math.h"
#include "../world/NewYork.h"

namespace pm {

// What can be heard, for whoever makes the sounds. `hard` is 0..1.
struct GameSound {
    enum What : int { Bounce = 0, Rim, Board, Net, Wall, Click, Cushion, Pocket, Dart, Piece, Splash, Reel, Snap, Blip, Win, Lose } what = Bounce;
    Vec3  at;
    float hard = 0.5f;
};
using GameSounds = std::vector<GameSound>;

struct GameBall {
    Vec3  pos, vel, spin;                        // spin in rad/s about the world's axes
    float r = 0.12f;
    // One thing touched: out of it along n, bouncing by `lively`, dragged along by `grip`.
    float touch(const Vec3& n, float deep, float lively, float grip);        // the speed it came in with
    void  fall(float dt, float drag);
};

// One end of a court: a ring on a board on a pole.
struct Hoop {
    Vec3  ring, board, out;                      // the ring's middle, the board's; `out` is into the court
    float r = 0.23f, halfWide = 0.85f, halfHigh = 0.5f;
    Vec3  pole;                                  // its foot
    float floor = 0.0f;
    static std::vector<Hoop> find(const std::vector<NewYork::Solid>& solids);
};

class HoopGame {
public:
    static constexpr float kStep = 1.0f / 480.0f, kRound = 60.0f;
    void  begin(const Hoop& h, const Vec3& feet);
    // `aim` is where the view points, `charge` the button held down: let go, it flies.
    void  update(float dt, const Vec3& feet, const Vec3& aim, bool charge, GameSounds* out);
    void  startRound() { left = kRound; round = 0; }

    Hoop  hoop;
    GameBall ball;
    enum class Hold : int { Hand = 0, Flying, Loose } hold = Hold::Hand;
    float power = 0;                             // 0..1 while the button is down
    float notch() const { return m_notch; }      // where on the meter this place wants it
    float onLine() const { return m_line; }      // how far the aim is off, radians, + to the right
    int   streak = 0, best = 0, made = 0, thrown = 0;
    int   round = 0;                             // points in this round
    float left = 0;                              // seconds of it; 0: no round on
    int   ended = -1;                            // the points of a round that has just ended, once
    int   shotWorth() const { return m_worth; }  // 2, or 3 from further out
    float netSwing = 0, said = 0;                // `said`: seconds left to show `word`
    const char* word = "";
    float spinTurn = 0;

    // The shot itself, for a test: from the hand toward the ring at that strength.
    static Vec3 launch(const Vec3& from, const Vec3& way, float power);
    static float ideal(const Vec3& from, const Hoop& h);
    void  step(GameSounds* out);                 // one kStep of the flying ball

private:
    void  collide(GameSounds* out);
    void  miss();
    float m_left = 0, m_notch = 0, m_line = 0, m_age = 0;
    int   m_worth = 2;
    bool  m_over = false, m_was = false, m_touched = false, m_counted = false;
};

// One wall, one ball, no racket: it may bounce once before it is struck again.
class HandballGame {
public:
    static constexpr float kStep = 1.0f / 480.0f;
    void begin(const Vec3& feet);
    void update(float dt, const Vec3& feet, const Vec3& aim, bool strike, GameSounds* out);

    GameBall ball;
    enum class Hold : int { Hand = 0, Rally, Dead } hold = Hold::Hand;
    int   rally = 0, best = 0, score = 0;        // hits in a row; the score counts low, hard ones double
    int   bounces = 0;                           // since the wall
    bool  reach = false;                         // near enough to strike now
    float said = 0;
    const char* word = "";
    float spinTurn = 0;
    void  step(GameSounds* out);

private:
    void  dead(const char* why);
    float m_left = 0, m_age = 0;
    bool  m_toWall = false, m_was = false;
    Vec3  m_feet;
};

} // namespace pm
