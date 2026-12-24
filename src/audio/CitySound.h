// =============================================================================
//  CitySound.h - what New York sounds like from where you stand.
//
//  A district has thousands of things that make a noise and a machine can afford two
//  dozen. This decides which: everything that could be heard is weighed at the ear -
//  how loud it is, how far off, how many houses stand between, whether anybody would
//  miss it - and the best twenty play. Nothing starts or stops with a cut: a voice
//  that loses its place fades out in one of four spare ones.
//
//  Game side only, and pure: the same feeds in the same order give the same orders.
//  It opens no device. mix() is the audio side; see CityVoicesMix.h for how the two
//  meet.
//
//      CitySound city;                     // some 450 KB: static or on the heap
//      city.init(newYork, seed);
//      city.setRooms(detail.rooms);        // anything with lo, hi, muffle
//      each frame:   city.update(feed, dt);
//      each buffer:  city.mixInto(pcm, frames);     // after AudioOut::render
//
//  Units: metres, seconds, m/s, hours 0..24. Same LH coords as the rest.
// =============================================================================
#pragma once
#include <vector>
#include "CityVoicesMix.h"
#include "../core/Math.h"

namespace pm {

class NewYork;

// ---- what the game tells it every frame ----------------------------------------
struct CityTrain {
    int   id = 0;
    Vec3  a, b;                     // its two ends, on the rails
    Vec3  dir;                      // the way it goes
    float speed = 0.0f;
    float curve = 0.0f;             // 0 straight .. 1 the tightest there is
    float door = 0.0f;              // 0 shut .. 1 open
    bool  under = false;            // in a tunnel, not over the street
};
struct CityCar {
    int   id = 0;                   // the same car, the same number
    Vec3  pos, vel;
    CityEngine engine = CityEngine::Cab;
    float effort = 0.3f;            // throttle 0..1
    bool  honking = false;
    bool  reversing = false;
    bool  doors = false;            // a bus at its stop
};
enum class CityBoatKind : int { Ferry = 0, Tug, Tour, Sail, Buoy };
struct CityBoat { int id = 0; Vec3 pos; CityBoatKind kind = CityBoatKind::Sail; };     // speed is worked out here
struct CitySiren { int id = 0; Vec3 pos, vel; int mode = 0; };

struct CityFeed {
    Vec3   ear, fwd = Vec3(0, 0, 1), vel;      // the listener, and how fast it moves
    float  hour = 12.0f;
    double seconds = 0.0;                      // the movers' clock: the carousel's rides
    float  wind = 2.0f;                        // m/s
    float  rain = 0.0f, wet = 0.0f;            // 0..1: falling, and lying on the road
    float  cabin = 0.0f;                       // 0 outdoors .. 1 in a closed car
    const CityTrain* trains = nullptr; int trainCount = 0;
    const CityCar*   cars = nullptr;   int carCount = 0;
    const CityBoat*  boats = nullptr;  int boatCount = 0;
    const CitySiren* sirens = nullptr; int sirenCount = 0;
    const Vec3*      people = nullptr; int peopleCount = 0;
    const struct CityNoise* noise = nullptr; int noiseCount = 0;       // what is going on in the streets today
};

// How much of each kind of life there is at an hour, 0..1.
struct CityDay { float traffic, people, work, shops, birds, play; };
CityDay cityDay(float hour);

// ---- what stands still ----------------------------------------------------------
enum class CityWhen : uint8_t { Always = 0, Traffic, People, Work, Shops, Birds, Play, Buskers, Carousel, Windy };
struct CityPlace {
    CityVoiceKind kind = CityVoiceKind::Vent;
    int      variant = 0;
    uint32_t seed = 1;
    Vec3     a, b;                             // a line of it; b = a for a point
    float    gain = 1.0f;
    CityWhen when = CityWhen::Always;
    float    on = 0.0f, off = 0.0f;            // seconds it goes on and rests; 0: no rests
};
// A voice of something that comes and goes: a band, a crowd, a dog. The id is its own for as long as it lasts.
struct CityNoise { CityVoiceKind kind = CityVoiceKind::Murmur; int variant = 0; Vec3 pos; float gain = 1.0f; uint32_t id = 0; };
// From the layout: sites, yards, the park, the shore, the bridge, grates, shop lots.
void cityPlaces(const NewYork& city, std::vector<CityPlace>& out);

// A closed space, for what gets in and how it answers.
struct CityRoom { Vec3 lo, hi; float muffle = 0.5f; };

struct CitySoundStats {
    int   playing = 0, leaving = 0, wanted = 0, stolen = 0;
    float muffle = 0.0f;                       // of the room the ear is in
    CityVoiceKind loudest = CityVoiceKind::Count;
};

class CitySound {
public:
    static constexpr int kPlay = 20;           // chosen; the other four slots are for leaving
    float volume = 0.8f;                       // against the player's own sounds

    void init(const NewYork& city, uint32_t seed = 0x50F7u);
    // Without a district: nothing stands between things, only what is fed is heard.
    void initEmpty(uint32_t seed = 0x50F7u);
    void addPlace(const CityPlace& p);
    void addWall(float x0, float z0, float x1, float z1, float top) { m_house.push_back({ x0, z0, x1, z1, top }); }
    template <class Rooms> void setRooms(const Rooms& rooms) {
        m_room.clear();
        for (const auto& r : rooms) m_room.push_back({ r.lo, r.hi, r.muffle });
        settleRooms();
    }

    void update(const CityFeed& f, float dt);

    const CityOrders& orders() const { return m_last; }
    const CitySoundStats& stats() const { return m_stats; }
    const std::vector<CityPlace>& places() const { return m_place; }

    // Audio side.
    void mix(float* stereo, int frames) { m_mixer.add(m_hand.read(), stereo, frames); }      // adds
    void mixInto(short* stereo, int frames);                                                // adds, bent under full scale
    const CityMixer& mixer() const { return m_mixer; }

private:
    struct House { float x0, z0, x1, z1, top; };
    // Something that could be heard, this frame.
    struct Cand {
        uint64_t key;
        CityVoiceKind kind;
        int      variant;
        uint32_t seed;
        Vec3     pos, vel;
        float    gain, busy;                   // sent with the order; and how loud the voice makes itself, to be weighed by
        CityDrive drive;
        int      room;
        bool     bed;                          // all round the ear, from nowhere
        // worked out by weigh():
        float    fall, open, cut, dist, score;
    };
    struct Event { uint64_t key; CityVoiceKind kind; int variant; uint32_t seed; Vec3 pos, vel; uint64_t on; float gain, age, life; };
    struct Voice {
        Cand     c;
        uint32_t serial = 0;                   // 0: the slot is free
        float    fade = 0.0f, age = 0.0f, open = 0.0f, cut = 18000.0f;
        float    out = 0.0f;                   // seconds it takes to leave; 0 while it stays
    };
    // Something that moves, from one frame to the next.
    struct Track { uint64_t key; Vec3 pos, vel; float speed, change, door, stood; bool honk, doors, seen; };

    void gather(const CityFeed& f, float dt);
    void gatherTrains(const CityFeed& f, float dt);
    void gatherCars(const CityFeed& f, float dt);
    void gatherBoats(const CityFeed& f, float dt);
    void gatherPlaces(const CityFeed& f);
    float awake(const CityPlace& p, const CityFeed& f) const;
    void gatherPeople(const CityFeed& f);
    void chance(const CityFeed& f, float dt);
    void sirenPasses(const CityFeed& f, float dt);
    void strikeHour(const CityFeed& f);
    void weigh(Cand& c, const CityFeed& f) const;
    void choose(float dt);
    void write(const CityFeed& f);
    void settleRooms();

    Cand* add(uint64_t key, CityVoiceKind kind, int variant, const Vec3& pos, const Vec3& vel, float gain, float busy);
    void  fire(CityVoiceKind kind, int variant, const Vec3& pos, const Vec3& vel, uint64_t on = 0, float gain = 1.0f);
    Track& track(uint64_t key, const Vec3& pos, float dt);
    int   roomAt(const Vec3& p) const;
    float through(const Vec3& a, const Vec3& b) const;       // metres of house between two points
    float unit();
    bool  now(float perSecond, float dt) { return unit() < perSecond * dt; }

    std::vector<House>     m_house;
    std::vector<CityRoom>  m_room;
    std::vector<CityPlace> m_place;
    std::vector<int>       m_placeRoom, m_spot;              // each place's room; and those that only now and then make a sound
    std::vector<Cand>      m_cand;
    std::vector<int>       m_order;
    std::vector<Event>     m_event;
    std::vector<Track>     m_track;
    Voice    m_voice[kCitySlots];
    uint32_t m_rng = 1, m_serial = 0, m_eventNo = 0;
    double   m_clock = 0.0, m_bellRest = 0.0;
    float    m_hourWas = -1.0f;
    int      m_earRoom = -1;
    bool     m_houses = false;
    float    m_sirenWait = 40.0f;
    struct { bool on = false; Vec3 pos, vel; float left = 0.0f; int mode = 0; float turn = 0.0f; uint32_t id = 0; } m_pass;
    int      m_bell = -1;                                     // the place with the church clock
    CitySoundStats m_stats;
    CityOrders m_last;
    CityHandoff<CityOrders> m_hand;
    CityMixer m_mixer;
};

} // namespace pm
