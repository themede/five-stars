// =============================================================================
//  CityRidesBoat.h - the two boats the player steers: a motor boat on the river
//  and a rowing boat on the park's pond.
//
//  A hull is three velocities - ahead, sideways, turning - and what pushes on them:
//  the screw or the oars, the water's drag (little ahead, much sideways, with the
//  hump a planing hull has to climb over), wind, current. It rides the waves of
//  Water at four points. Against the quays, the piers, the kerb of the pond and
//  other ships it is a row of circles.
//
//  It cannot be driven onto land. Whatever the pushing apart leaves unsettled, the
//  boat goes back to the last place where it was free, with its way off.
//
//  Sub-steps are 1/240 s and no step is longer, so nothing depends on the frame rate.
// =============================================================================
#pragma once
#include <vector>
#include "../world/NyPlay.h"
#include "../world/Water.h"

namespace pm {
class StandTops;
namespace nyharbour { struct HarbourMover; }

// Another vessel: a box turned about the upright axis, and how it moves.
struct BoatShip { Vec3 pos, ahead, vel; float halfWide = 1, halfLong = 1, middle = 0; };   // middle: its box's, along `ahead`

// What a boat floats among. Built once; `sail()` each frame for what moves.
class BoatSea {
public:
    void init(const NewYork& city, const StandTops& tops, const Water& water);
    // How big each ship is: while the mover still has its meshes, before they go to the renderer.
    void measure(const nyharbour::HarbourMover& harbour);
    void sail(const nyharbour::HarbourMover* harbour, double seconds, float dt);

    const std::vector<BoatShip>& ships(bool pond) const { return pond ? m_rowers : m_ships; }
    const std::vector<Vec3>& pond() const { return m_pond; }
    const Water*     water() const { return m_water; }
    const StandTops* tops() const { return m_tops; }
    // Fixed boxes a hull at p could touch, by a list kept while p stays near.
    const std::vector<NewYork::Solid>& walls(const Vec3& p) const;

private:
    const NewYork*   m_city = nullptr;
    const StandTops* m_tops = nullptr;
    const Water*     m_water = nullptr;
    std::vector<Vec3> m_pond;
    std::vector<BoatShip> m_ships, m_rowers;
    struct Was { size_t model; Vec3 lo, hi; std::vector<Vec3> at; };
    std::vector<Was> m_was;
    mutable std::vector<NewYork::Solid> m_walls;
    mutable Vec3 m_wallsAt{ 1e9f, 0, 1e9f };
};

struct BoatHelm { float ahead = 0.0f, turn = 0.0f; };       // -1..1; turn + is to the right

class PlayerBoat {
public:
    enum class Kind : int { Motor = 0, Rowing };
    explicit PlayerBoat(Kind k);

    Kind kind() const { return m_kind; }
    bool pond() const { return m_kind == Kind::Rowing; }
    void place(const Vec3& p, float yaw);
    void moor() { place(m_home, m_homeYaw); }            // back where it is hired
    void step(float dt, const BoatHelm& h, const BoatSea& sea, const Vec3& wind);

    Vec3  position() const { return m_pos; }             // on the water, at the hull's middle
    float yaw() const { return m_yaw; }
    Vec3  velocity() const;
    float speed() const { return m_ahead; }
    Mat4  transform() const;
    Vec3  feet() const;                                  // of whoever steers, on her sole; the hips when rowing
    bool  sits() const { return pond(); }
    float bump() const { return m_bump; }                // m/s into something this step, for the sound and the shake
    float engine() const { return m_power; }             // 0..1, for the sound
    float stroke() const { return m_stroke; }            // 0..1 round one pull at the oars
    bool  pulling() const { return m_pulling; }

    // From the bank to her, and from her to a quay, a float, a stair or the pond's kerb.
    bool  reach(const Vec3& feet) const;
    bool  land(const BoatSea& sea, Vec3& feet) const;
    // Into the frame's scene; and foam and spray where the water can show it.
    void  show(PlayScene& s) const;
    void  foam(Water& w, float dt) const;

    // For the test: how deep the hull is in something fixed, metres.
    float aground(const BoatSea& sea) const;

private:
    struct Shape { int circles; float r, z[5]; };
    static const Shape& shape(Kind k);
    struct Touch { Vec3 n, at, vel; float deep; };       // out of the obstacle
    void  touching(const BoatSea& sea, bool moving, std::vector<Touch>& out) const;
    void  push(float dt, const BoatHelm& h, const BoatSea& sea, const Vec3& wind);
    void  collide(const BoatSea& sea);
    void  ride(float dt, const BoatSea& sea);
    void  meet(const Touch& t);

    Kind  m_kind;
    Vec3  m_pos, m_home, m_goodPos;
    float m_yaw = 0, m_homeYaw = 0, m_goodYaw = 0;
    float m_ahead = 0, m_side = 0, m_turn = 0;           // m/s, m/s to the right, rad/s to the right
    float m_power = 0, m_rudder = 0, m_stroke = 0, m_oar[2] = { 0, 0 };
    bool  m_pulling = false;
    float m_bump = 0, m_left = 0;
    Spring1 m_heave, m_nose, m_lean;
    mutable std::vector<Touch> m_touch;
};

} // namespace pm
