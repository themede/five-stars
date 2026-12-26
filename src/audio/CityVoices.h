// =============================================================================
//  CityVoices.h - what each thing in New York sounds like.
//
//  Nothing here is a recording. A voice is a small machine that makes the noise
//  the way the real thing does: a wheel strikes a rail joint and the rail rings,
//  a cylinder fires and the pipe answers, a talker's throat buzzes behind a mouth
//  that changes shape. What it is doing (how fast, how hard, how wet) comes in
//  with every block; where it is, and how much of it arrives, is somebody else's
//  business (CitySound decides, CityVoicesMix does).
//
//    CityVoicesKit     oscillators, filters, ringing modes, slow chance
//    CityVoicesRail    trains, over the street and under it
//    CityVoicesRoad    engines, tyres, horns, air brakes, sirens
//    CityVoicesShore   ships, buoys, birds, water, wind in the bridge
//    CityVoicesWorks   building sites, vents, kitchens, doors, dogs, a ball court
//    CityVoicesPeople  voices without words
//    CityVoicesMusic   street musicians, the carousel, the church clock
//    CityVoicesHall    the room all of it is heard in
//    CityVoicesMix     adds the playing voices to the game's own sound
//    CityVoicesPlaces  where in the district the still ones stand
//
//  A voice never allocates: it is built inside CityVoice's own memory, so the
//  audio side may start one in the middle of a block. Same seed, same sound.
//
//  Units: metres, seconds, Hz; mono samples, +-1 at the most.
// =============================================================================
#pragma once
#include <cstddef>
#include <cstdint>

namespace pm {

constexpr int kCityRate  = 44100;     // AudioOut's
constexpr int kCityBlock = 128;       // the most samples asked of a voice at once: 2.9 ms

enum class CityVoiceKind : uint8_t {
    TrainRoll = 0, TrainViaduct, TrainMotor, TrainBrake, TrainSqueal, DoorChime,
    Vehicle, TrafficWash, Horn, AirBrake, ReverseBeep, Siren,
    ShipHorn, ShipEngine, BuoyBell, Gulls, Pigeons, Lapping, CableWind,
    Hammer, Drill, Compressor, Vent, Steam, Clatter, ShopDoor, Dog, Basketball, RoomTone,
    Murmur, MarketCall, Playground,
    Sax, Violin, Buckets, Organ, HourBell,
    Count
};
constexpr int kCityVoiceKinds = (int)CityVoiceKind::Count;

// Voices that would drown each other are counted together.
enum class CityGroup : uint8_t { Rail = 0, Engine, Signal, Siren, Water, Bird, Work, Air, Life, People, Music, Bell, Bed, Count };

struct CityVoiceInfo {
    const char* name;
    CityGroup   group;
    float level;        // gain at `ref` metres
    float ref, reach;   // full loudness inside ref, nothing beyond reach
    float weight;       // how much it matters when there are too many
    float typical;      // rms of the voice itself at a normal drive, to weigh it by ear
};
const CityVoiceInfo& cityVoiceInfo(CityVoiceKind k);

// Seconds a voice lasts; 0 for one that goes on until it is told to stop.
float cityVoiceLife(CityVoiceKind k, int variant, uint32_t seed);

// What the thing is doing right now. A voice uses what makes sense for it.
struct CityDrive {
    float speed  = 0.0f;    // m/s: a train, a car, a boat, the wind
    float effort = 0.5f;    // 0..1: throttle, brake, bustle, how rough the water is
    float wet    = 0.0f;    // 0..1: the road
    float pitch  = 1.0f;    // Doppler: above 1 when it is coming nearer
    int   mode   = 0;       // sirens: 0 wail, 1 yelp, 2 two-tone
};

// Which of its sorts a voice is. The numbers are what `variant` takes.
enum class CityEngine : int { Small = 0, Cab, Eight, Van, Lorry, Bus, Sport, Electric, Count };
enum class CityHorn   : int { Compact = 0, Sedan, Large, Lorry, Count };
enum class CityDog    : int { Terrier = 0, Hound, Mastiff, SeaLion, Count };
enum class CityRoomAir : int { Shop = 0, Hall, Tunnel, Count };

namespace cityvoice {
constexpr size_t kVoiceRoom = 3072;    // bytes; the largest voice has to fit

struct Synth {
    // Writes n samples (n <= kCityBlock), replacing what is in `out`.
    virtual void render(float* out, int n, const CityDrive& d) = 0;
protected:
    ~Synth() = default;                // never deleted: a voice owns nothing
};
}

class CityVoice {
public:
    CityVoice() = default;
    CityVoice(const CityVoice&) = delete;
    CityVoice& operator=(const CityVoice&) = delete;

    void start(CityVoiceKind kind, int variant, uint32_t seed);
    void stop() { m_synth = nullptr; }
    bool live() const { return m_synth != nullptr; }
    CityVoiceKind kind() const { return m_kind; }

    // Replaces `out`. Silence when not live, and after a one-shot has run out.
    void render(float* out, int n, const CityDrive& d);

private:
    alignas(16) unsigned char m_room[cityvoice::kVoiceRoom] = {};
    cityvoice::Synth* m_synth = nullptr;
    CityVoiceKind m_kind = CityVoiceKind::Count;
    float m_age = 0.0f, m_life = 0.0f;
};

// ---- melodies --------------------------------------------------------------
enum class CityScale : int { Major = 0, MajorFive, Blues, Dorian, HarmonicMinor, Mixolydian, Count };

struct CityNote {
    int   midi = 0;          // 69 is the A at 440 Hz; 0 for a rest
    float beats = 1.0f;
    float accent = 0.7f;     // 0..1
};

// An endless tune: four-bar lines in the order A A B A, each line answering its
// first bar, B higher than A, and every last line coming home to the key note.
// The next time round the same tune is ornamented a little.
class CityTune {
public:
    void begin(uint32_t seed, CityScale scale, int root, int low, int high, int beatsPerBar);
    CityNote next();
    bool holds(int midi) const;               // is this note of the scale?
    int  root() const { return m_root; }
    // The chord under the note that comes next, as a scale step 0..6.
    int  chord() const { return m_chord; }
    int  step(int degree) const;              // scale step to midi, any octave

private:
    struct Slot { int8_t degree; uint8_t quarter; uint8_t accent; uint8_t chord; };   // length in quarters of a beat
    int  writeBar(int at, int from, bool close, int chord);

    static constexpr int kMost = 96;
    Slot     m_line[2][kMost] = {};           // A and B
    int      m_count[2] = {};
    uint32_t m_rng = 1;
    CityScale m_scale = CityScale::Major;
    int m_root = 60, m_low = 55, m_high = 79, m_beats = 4;
    int m_section = 0, m_at = 0, m_round = 0, m_chord = 0;
    bool m_split = false;                     // half of an ornamented note is still owed
    CityNote m_owed;
};

} // namespace pm
