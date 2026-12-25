// =============================================================================
//  CitySoundFeed.h - what the city's sound has to know, taken from the game each frame.
//
//  CitySound (src/audio) knows nothing of cars, trains or people; this is the only
//  place that knows both sides.
// =============================================================================
#pragma once
#include <memory>
#include <vector>
#include "../audio/CitySound.h"
#include "../world/NyDetail.h"

namespace pm {

class Traffic;
class CityFleet;
class CityService;
class Crowd;
class Weather;

class CitySoundFeed {
public:
    CitySound sound;
    // Filled by the game each frame before update(): what today's events and the animals are heard by, and who else is about.
    std::vector<CityNoise> noise;
    std::vector<Vec3>      also;

    struct Moment {
        double seconds = 0.0;            // the timetable's clock
        float  hour = 12.0f;
        Vec3   ear, forward;
        bool   inCabin = false;
        float  volume = 0.8f;
    };
    void init(const NewYork& city, const NyDetail& detail);
    void update(const Moment& m, const Traffic& traffic, const CityFleet& fleet, const CityService& service, const Crowd& crowd,
                const Weather& weather, const std::vector<std::unique_ptr<NyMover>>& movers, float dt);

private:
    std::vector<CityTrain> m_trains;
    std::vector<CityCar>   m_cars;
    std::vector<CitySiren> m_sirens;
    std::vector<CityBoat>  m_boats;
    std::vector<Vec3>      m_people;
    Vec3 m_earWas;
    bool m_have = false;
};

} // namespace pm
