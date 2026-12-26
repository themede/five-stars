#include "CitySoundFeed.h"
#include "CityFleet.h"
#include "StreetFleet.h"
#include "CityService.h"
#include "Crowd.h"
#include "Traffic.h"
#include "../world/NyElevated.h"
#include "../world/NyHarbourMove.h"
#include "../world/NySubway.h"
#include "../world/Weather.h"

namespace pm {

// Whose engine it is among the few the street knows.
static CityEngine heardAs(CarKind k) {
    switch (k) {
    case CarKind::Hatchback: return CityEngine::Small;
    case CarKind::Muscle: case CarKind::Wagon: case CarKind::Stallion: case CarKind::Comet: return CityEngine::Eight;
    case CarKind::Van: case CarKind::SUV: case CarKind::Summit: return CityEngine::Van;
    case CarKind::BoxTruck: return CityEngine::Lorry;
    case CarKind::CityBus: return CityEngine::Bus;
    case CarKind::EV: case CarKind::Flux: case CarKind::Vector: return CityEngine::Electric;
    case CarKind::HotHatch: case CarKind::Rally: case CarKind::Sedan: case CarKind::Regent: return CityEngine::Cab;
    default: return CityEngine::Sport;
    }
}

void CitySoundFeed::init(const NewYork& city, const NyDetail& detail) {
    sound.init(city);                    // first: it clears the rooms
    sound.setRooms(detail.rooms);
}

void CitySoundFeed::update(const Moment& m, const Traffic& traffic, const CityFleet& fleet, const CityService& service, const Crowd& crowd,
                           const Weather& weather, const std::vector<std::unique_ptr<NyMover>>& movers, float dt) {
    m_trains.clear(); m_cars.clear(); m_sirens.clear(); m_boats.clear(); m_people.clear();

    for (int k = 0; k < nyel::kTrains; ++k) {
        CityTrain t;
        for (int i = 0; i < nyel::kCars; ++i)      // off the straight track: a crossover, and the wheels sing
            if (std::fabs(std::fabs(nyel::car(m.seconds, k, i).pos.x - nyel::kX) - nyel::kTrack) > 0.05f) t.curve = 0.8f;
        const nyel::Car a = nyel::car(m.seconds, k, 0), b = nyel::car(m.seconds, k, nyel::kCars - 1);
        t.id = k; t.a = a.pos; t.b = b.pos; t.dir = a.dir; t.speed = a.speed; t.door = a.door;
        m_trains.push_back(t);
    }
    for (int k = 0; k < nysub::kTrains; ++k) {
        const nysub::Car a = nysub::car(m.seconds, k, 0), b = nysub::car(m.seconds, k, nysub::carsOf(k) - 1);
        CityTrain t;
        t.id = 100 + k; t.a = a.pos; t.b = b.pos; t.dir = a.dir; t.speed = a.speed; t.door = a.door; t.under = true;
        m_trains.push_back(t);
    }
    for (int i = 0; i < traffic.count(); ++i) {
        const TrafficCar& tc = traffic.car(i);
        CityCar c;
        c.id = i; c.pos = tc.pos;
        c.vel = tc.wrecked() ? tc.vel : tc.forward() * tc.speed;
        c.engine = heardAs(tc.model >= 0 && streetFleetOn() ? streetFleetKind((NyCarId)tc.model) : tc.kind);
        c.effort = saturate(0.15f + tc.accel / 3.0f);
        c.honking = tc.horn > 0; c.reversing = tc.speed < -0.3f;
        m_cars.push_back(c);
    }
    for (size_t i = 0; i < fleet.poses().size(); ++i) {
        const FleetPose& p = fleet.poses()[i];
        const bool bus = p.kind == FleetKind::Bus;
        CityCar c;
        c.id = 1000 + (int)i; c.pos = p.pos + Vec3(0, 0.8f, 0); c.vel = p.forward() * p.speed;
        c.engine = bus ? CityEngine::Bus : CityEngine::Cab;
        c.effort = p.braking ? 0.0f : 0.35f;
        c.doors = bus && p.doors;
        m_cars.push_back(c);
    }
    service.sounds(m_cars, m_sirens);
    for (const auto& mover : movers) {
        const auto* h = dynamic_cast<const nyharbour::HarbourMover*>(mover.get());
        if (!h) continue;
        int hull = 0;                    // in the order the harbour makes them: ferry, two tugs, the sightseer, yachts
        for (size_t k = 0; k < h->models.size(); ++k) {
            const bool boat = h->kind[k] == nyharbour::Craft::Boat, buoy = h->kind[k] == nyharbour::Craft::Buoy;
            if (!boat && !buoy) continue;
            const CityBoatKind sort = buoy ? CityBoatKind::Buoy : hull == 0 ? CityBoatKind::Ferry
                                    : hull < 3 ? CityBoatKind::Tug : hull == 3 ? CityBoatKind::Tour : CityBoatKind::Sail;
            hull += boat;
            for (size_t j = 0; j < h->models[k].at.size(); ++j)
                m_boats.push_back({ (int)(k * 100 + j), transformPoint(h->models[k].at[j], Vec3()), sort });
        }
    }
    for (int i = 0; i < crowd.count(); ++i) m_people.push_back(crowd.actor(i).pos());
    m_people.insert(m_people.end(), also.begin(), also.end());

    CityFeed f;
    f.ear = m.ear; f.fwd = m.forward;
    // A cut of the camera is not a speed: no Doppler from it.
    const Vec3 moved = m.ear - m_earWas;
    if (m_have && dt > 1e-3f && length(moved) < 100.0f * dt) f.vel = moved / dt;
    m_earWas = m.ear;
    m_have = true;
    f.hour = m.hour; f.seconds = m.seconds;
    f.wind = length(weather.out().wind); f.rain = weather.out().rainLoudness; f.wet = weather.wetness();
    f.cabin = m.inCabin ? 1.0f : 0.0f;
    f.trains = m_trains.data(); f.trainCount = (int)m_trains.size();
    f.sirens = m_sirens.data(); f.sirenCount = (int)m_sirens.size();
    f.cars = m_cars.data();     f.carCount = (int)m_cars.size();
    f.boats = m_boats.data();   f.boatCount = (int)m_boats.size();
    f.people = m_people.data(); f.peopleCount = (int)m_people.size();
    f.noise = noise.data(); f.noiseCount = (int)noise.size();
    sound.volume = m.volume;
    sound.update(f, dt);
}

} // namespace pm
