// CityGamesArcade.h - two games in one cabinet, 320 by 200, sixty steps a second.
//
//   Switchyard   Wagons roll in from the left; three points send each to one of four
//                sidings. Each goes to the siding of its own colour, or into the buffers.
//   Pigeon Post  A pigeon over the roofs with a letter for the lit window: flap to stay
//                up, let it fall in time, mind the water towers and the kites.
#pragma once
#include <cstdint>
#include <vector>

namespace pm {

struct ArcadeKeys { bool up = false, down = false, left = false, right = false, fire = false; };   // pressed this frame

struct SwitchyardGame {
    static constexpr float kStep = 1.0f / 60.0f;
    struct Wagon { int colour = 0, leg = 0; float at = 0; int to = -1; bool lost = false; };  // leg 0 the lead, 1 upper or lower, 2 a siding
    // The points: 0 the first, 1 the upper pair's, 2 the lower pair's. True throws downward.
    bool  point[3] = { false, false, false };
    int   chosen = 0, lives = 3, score = 0, level = 1, chain = 0;
    bool  over = false;
    std::vector<Wagon> wagon;
    float flash[4] = { 0, 0, 0, 0 };                               // a siding that has just had one: + right, - wrong
    void  begin(uint32_t seed);
    void  step(const ArcadeKeys& k);
    float pace() const;                                            // of a wagon, screen widths a second
    static void place(const Wagon& w, float& x, float& y);         // on the 320 x 200 screen
    static float row(int siding) { return 34.0f + 44.0f * (float)siding; }
private:
    uint32_t m_seed = 1;
    float m_next = 0;
    int   m_sent = 0;
};

struct PigeonGame {
    static constexpr float kStep = 1.0f / 60.0f, kX = 70.0f;       // the bird stays there; the town goes by
    struct Roof { float x = 0, wide = 0, top = 0; int kind = 0; bool served = false; };       // kind 1 water tower, 2 a lit window
    struct Kite { float x = 0, y = 0, phase = 0; };
    float y = 90, vy = 0, run = 0, wind = 0;
    int   letters = 5, lives = 3, score = 0, streak = 0;
    bool  over = false;
    float hurt = 0;                                                // seconds left of being let off
    bool  falling = false;
    float lx = 0, ly = 0, lvx = 0, lvy = 0;                        // the letter in the air
    std::vector<Roof> roof;
    std::vector<Kite> kite;
    float speed() const;
    void  begin(uint32_t seed);
    void  step(const ArcadeKeys& k);
private:
    float rnd();
    void  knock();
    uint32_t m_seed = 1;
    float m_edge = 0;
};

} // namespace pm
