// =============================================================================
//  CityRadio.h - seven stations of music that is made while it is heard.
//
//  Radio.h is the dial: which station, how loud the cabin is, whether the news talks
//  over it. This is what comes out of the loudspeaker. Nothing is on disk: a station
//  is a composer, a band and a running order, and every piece, with its introduction,
//  its solos and its last chord, is worked out from a number. The same second of the
//  same day gives the same bar, so two cars on one station play one tune.
//
//      CityRadio radio;                       // some 800 KB, on the heap
//      radio.init();                          // half a second or less; once
//      each frame:   radio.update(feed);      // which station, where from, how loud
//      each buffer:  radio.mixInto(pcm, n);   // after AudioOut::render, adds
//      on screen:    radio.now()              // the piece, the band, what is being said
//
//  At most two stations sound at once: the player's own and the loudest from outside.
//  update() and mixInto() may live on different threads.
//
//  Nobody recorded anything and nobody is quoted: no melody here is anybody else's.
//  Units: seconds, metres. Same LH coords as the rest.
// =============================================================================
#pragma once
#include <atomic>
#include <memory>
#include <string>
#include "../core/Math.h"
#include "CityVoicesMix.h"                        // CityHandoff

namespace pm {

enum class RadioWhere : int { Cabin = 0, Passing, Shop, Pocket, Count };     // round you; from a car; a shop's; one carried on foot

// Something else that is playing: a car that goes by, a shop with its door open.
struct CityRadioSource { int id = 0; RadioWhere where = RadioWhere::Shop; int station = 0; Vec3 pos; float gain = 1.0f; };

struct CityRadioFeed {
    double clock = 0.0;               // seconds since the game's world began; may jump
    int    station = -1;              // the player's own; -1 off
    RadioWhere where = RadioWhere::Cabin;
    float  gain = 0.0f;               // Radio::musicGain(): the cabin's fade and the news in one
    Vec3   ear, right = Vec3(1, 0, 0);
    float  shut = 0.0f;               // 0 outdoors .. 1 in a closed car: what outside loses
    const CityRadioSource* others = nullptr; int otherCount = 0;
};

enum class CityRadioTalk : int { Music = 0, Talk, Advert, Jingle };
struct CityRadioNow {
    int  station = -1;
    CityRadioTalk kind = CityRadioTalk::Music;
    std::string title, by;            // the piece and its band; the announcer; the shop
    std::string part;                 // "solo: sax"
    std::string who, line;            // what is being said this second, for the subtitles
    double at = 0.0, length = 0.0;    // seconds
};

class CityRadio {
public:
    static constexpr int kStations = 7;
    static const char* call(int station);         // for the dash, ten letters at most
    static const char* name(int station);
    static const char* motto(int station);
    static const char* style(int station);        // "hard bop"
    static const char* host(int station);
    // Which station a passing car or a shop has on: always the same for the same one.
    static int stationOfCar(int id);              // -1: silent, as most are
    static int stationOfShop(const char* name);

    CityRadio();
    ~CityRadio();
    CityRadio(const CityRadio&) = delete;
    CityRadio& operator=(const CityRadio&) = delete;

    float volume = 0.75f;             // against the city
    void init();
    void update(const CityRadioFeed& f);
    const CityRadioNow& now() const { return m_now; }
    // What a station is sending at a second, whether anybody listens or not.
    static CityRadioNow at(int station, double clock);
    int  outside() const { return m_outside; }    // the id of the source that is heard, or -1

    // Audio side: adds to 16-bit stereo at 44100, never over full scale.
    void mixInto(short* stereo, int frames);
    void mix(float* stereo, int frames);          // the same as floats, overwriting

private:
    struct Deck;
    struct Order { int station = -1; double clock = 0.0; float left = 0, right = 0; RadioWhere where = RadioWhere::Cabin; float cut = 20000.0f; };
    struct Orders { Order own, other; uint32_t frame = 0; };
    std::unique_ptr<Deck> m_deck[2];
    CityHandoff<Orders> m_hand;
    CityRadioNow m_now;
    struct Guides;
    std::unique_ptr<Guides> m_guides;
    int m_outside = -1;
    uint32_t m_frame = 0;
    float m_rest[128] = {};                       // of the last block, not asked for yet
    int   m_restAt = 64;
};

} // namespace pm
