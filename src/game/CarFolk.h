// =============================================================================
//  CarFolk.h - people inside the cars, cabs and buses of New York.
//
//  Traffic has drivers with a mind (Drivers.h), the street has people with a face
//  (Townsfolk, StreetPeople): this puts the one at the wheel as the other. Where one
//  can sit a car says itself (CarRoom), a bus has a list (busPlaces). The same person
//  is at the wheel who gets out to shout about a dent.
//
//      begin(...)                 once a frame
//      traffic(...) bus(...) hired(...)      who is there, after everything has moved
//      draw(...)                  in every pass, as FolkDraw
//
//  Only where the glass is clear: a car's own windows are dark until its finest model
//  is drawn, so nobody is there either. In shadow maps and mirrors there is nobody:
//  the roof has shaded them already. Far off a pose is kept for some frames.
// =============================================================================
#pragma once
#include <unordered_map>
#include <vector>
#include "CarRoom.h"
#include "Folk.h"
#include "Townsfolk.h"

namespace pm {
class Renderer;
class Traffic;
class Drivers;
class CityFleet;
class CurbCarStock;
struct Driver;

// One who sits, in the space and the metres of the car.
struct CarSitter {
    Vec3  hip;
    float roof = 99.0f, floor = 0.0f, ahead = 0.0f;
    float lean = .26f;                   // radians, while there is room for it
    float rest = -1e9f, restLean = .24f; // of the backrest, as CarSeat has them
    float hat = 0.0f;                    // what is on the head stands this high over it
    bool  drives = false;
    Vec3  rim, axis = Vec3(0, .39f, -.92f);
    float rimR = .18f;
    float steer = 0.0f;                  // of the front wheels, + right
    float wave = 0.0f, shake = 0.0f;     // 0..1: thanks somebody, tells somebody what he thinks
    float duck = 0.0f;                   // 0..1: down behind the wheel
    float glance = 0.0f;                 // where the road goes next, -1 left .. 1 right
    uint32_t seed = 1;
};

class CarFolk {
public:
    const Townsfolk* town = nullptr;     // only one with StreetPeople: the old picture had nobody
    TownsfolkMoment  moment;
    bool on = true;
    static constexpr float kCars = 26.0f, kBuses = 60.0f;         // metres; inside kCars a car has its clear windows

    void init(const HumanRig& mesh) { m_mesh = mesh; }
    bool shows() const;
    void begin(double seconds, const FolkFrustum& view);
    void traffic(const Traffic& t, const Drivers& d, const CurbCarStock& stock, float hour);
    void buses(const CityFleet& f, float hour);
    void hired(const Mat4& body, const CarRoom& room, float steer);              // the cab the player rides in
    void draw(Renderer& gfx, bool shadowPass) const;
    size_t shown() const { return m_count; }

    // The pose alone, for tests too. Gives back how far the head is through the roof: 0 or less, it fits.
    static float pose(const CarSitter& s, float scale, double seconds, FolkPose& out);
    static CarRoom cabRoom();                                    // of the hired one, whose body is the old traffic's; from its centre of mass
    // How many of a hundred seats of a bus are taken.
    static float crush(float hour);

private:
    struct Kept { FolkPose pose; double at = -1e9; uint32_t used = 0; int look = -1; float scale = 1.0f; };
    struct Shown { int look; float away; std::vector<Mat4> bones; };
    struct Aboard { int leg = -1; };
    bool  sees(const Vec3& p, float radius) const;
    int   driverLook(int kind, uint32_t seed);                    // whoever would get out: driverPerson()
    int   guest(uint32_t seed, int sex = -1);                    // a grown-up with nothing on the back and nothing tall on the head
    void  sit(uint32_t key, int look, uint32_t seed, const CarSitter& s, const Mat4& place, float away, float further);
    void  show(const Kept& k, const Mat4& place, float away);
    HumanRig m_mesh;
    FolkFrustum m_view;
    double m_seconds = 0.0;
    uint32_t m_frame = 0;
    std::unordered_map<uint32_t, Kept> m_kept;
    std::unordered_map<uint32_t, int> m_guests;
    std::unordered_map<uint64_t, int> m_drivers;
    std::vector<Aboard> m_aboard;
    std::vector<Shown> m_shown;
    size_t m_count = 0;
};

} // namespace pm
