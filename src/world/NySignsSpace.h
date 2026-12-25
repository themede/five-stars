// NySignsSpace.h - what is in the way of a sign, and the city as the signs see it.
#pragma once
#include <map>
#include "../render/CityScreensAir.h"
#include "NySigns.h"
#include "NySignsHang.h"

namespace pm {
namespace nysign {

// Every triangle of the parts already built, every box of the layout that is not a
// house, every tree and lamp post, and each sign as it is hung.
class Space {
public:
    void read(const NewYork& city, const NyDetail& out);
    bool free(const Vec3& lo, const Vec3& hi) const;
    // The same for a box before a wall: along it, up, out from it.
    bool free(const Wall& w, float x0, float x1, float y0, float y1, float z0, float z1) const;
    void take(const Vec3& lo, const Vec3& hi);
    void take(const Wall& w, float x0, float x1, float y0, float y1, float z0, float z1);
    size_t held() const { return m_boxes.size(); }
private:
    struct Box { float lo[3], hi[3]; Vec3 n; float d; };             // a triangle keeps its plane; n 0 for a whole box
    static constexpr float kCell = 4.0f, kX0 = -760, kZ0 = -1240;
    static constexpr int kW = 420, kD = 520;
    void add(const Box& b);
    std::vector<Box> m_boxes;
    std::vector<std::vector<uint32_t>> m_cells;
};

// Things drawn by the mover only near the eye: one mesh each, stood in many places.
struct Props {
    enum Kind : int { Window, Stand, Sandwich, Stripes, HourHand, MinuteHand, Bulbs, Blink };
    struct Placed { int model; Vec3 pos; float yaw, wide, tall; int seed; };
    std::vector<NyModel> models;
    std::vector<Kind>    kinds;
    std::vector<Placed>  placed;
    std::map<uint32_t, int> index;                                  // what was asked for before
    std::map<int, std::vector<NewYork::Solid>> solids;              // of a stand, in its own space
    int window(int trade, int panes, bool screen), stand(int trade, int variant), sandwich(int trade, int variant), only(Kind k, int phase);
    void put(int model, const Wall& w, float x, float y, float z, float wide = 1, float tall = 1, int seed = 0);
};

struct SignSite {
    const NewYork& city;
    NyDetail& out;
    nyhouse::Town town;
    Space space;
    Props& props;
    std::vector<CityScreenPanel>& screens;
    Directory names;
    NySignCount n;
    std::vector<Vec3> playhouses;
    float share = 1;
    // By how far away they are read. A patch with a range stays small.
    NyPatches fine{ 40, 46 }, mid{ 60, 125 }, big{ 90, 340 }, sky{ 90, 700 };
    SignSite(const NewYork& c, NyDetail& o, Props& p, std::vector<CityScreenPanel>& s) : city(c), out(o), town(c), props(p), screens(s) {}
    Inks inks(const Vec3& p) { return { &fine.at(p), &mid.at(p), &big.at(p), &out.solids, &out.lamps }; }
};
constexpr float kSquareX = -60, kSquareZ = 40;                      // the middle of Lantern Square
float squareness(const Vec3& p);                                    // 1 in the square, 0 from 260 m on
Quarter quarterOf(const nyhouse::House& h, const Vec3& p);

struct Bay { float x = 0, y = 0, most = 0; bool ok = false; };         // from the middle of the shop, above the pavement
Bay bayOver(const nyhouse::House& h, float middle, float half);

void hangFronts(SignSite& c);         // NySignsPlace.cpp
void hangHigh(SignSite& c);           // NySignsHigh.cpp: blades, roofs, walls, banners
void hangScreens(SignSite& c);        // NySignsLit.cpp
std::unique_ptr<NyMover> signMover(Props&& p);

} // namespace nysign
} // namespace pm
