// =============================================================================
//  Radio.h - the car radio, as a clock, not a playlist.
//
//  Mix can hiss. It cannot decide WHAT is on. A GTA radio is not a file you
//  press play on: every station has been broadcasting since this morning, and
//  sitting down is joining a show mid-bar. Two cars on Coast FM hear the
//  same chorus. Getting out does not pause the city.
//
//  This is that clock:
//
//      Station   a named loop of songs and ads. Offset = (world + phase)
//                modulo the loop. The catalogue is fixed, so a test can
//                pin a time to a title.
//      Tune      next / prev wrap the live stations. Off is its own seat
//                (index -1); toggle remembers where you were.
//      Cabin     a fade. The speaker is in the car: gain goes up when you
//                sit and dies when you leave. Off is silence in the same
//                speaker, not a missing fade.
//      Flash     stars going UP ducks the music and puts a headline over
//                it. The station clock does not stop. When the flash ends
//                you are on the bar the city had reached, not the one you
//                left.
//
//  Nobody here writes a PCM sample. The readout is station, title, offset,
//  cabin gain and whether news is talking. Mix can follow those numbers
//  later; a test checks them without a speaker.
//
//  Units: seconds. Same world clock the rest of the frame already has.
// =============================================================================
#pragma once

namespace pm {

struct RadioConfig {
    float cabinIn   = 7.0f;    // fade-in lambda, 1/s
    float cabinOut  = 5.0f;    // fade-out
    float newsHold  = 3.40f;   // seconds a flash talks
    float newsDuck  = 0.12f;   // music gain while the headline is up
};

const char* radioHeadline(int stars);

class Radio {
public:
    RadioConfig cfg;

    void reset();

    // Absolute broadcast clock. Two radios given the same number sit
    // on the same bar. update() advances it by dt if you never set it.
    void setClock(float seconds);
    float clock() const { return m_world; }

    // One frame. `inCar` drives the cabin fade. `stars` rising while
    // you are in a live station starts a news flash.
    void update(float dt, bool inCar, int stars);
    // Dash wiring in main: cabin is set separately, stars via setTalk.
    void setCabin(bool inCar) { m_inCar = inCar; }
    void setTalk(int /*weatherKind*/, int stars) { m_talkStars = stars; }
    void update(float dt) { update(dt, m_inCar, m_talkStars); }
    void bang(float) { m_seek = 1.0f; }
    float seekFlash() const { return m_seek; }
    const char* nowPlaying() const { return title(); }
    float mix() const { return musicGain(); }
    const char* bulletin() const { return news() ? headline() : ""; }
    const char* call() const { return callsign(); }

    void next();
    void prev();
    void setStation(int i);     // -1 = off
    void toggle();              // off <-> last live station

    int         station() const { return m_station; }
    bool        off() const { return m_station < 0; }
    const char* callsign() const;
    const char* stationName() const;
    const char* title() const;          // current song / ad, or "radio off"
    float       offset() const;         // seconds into that segment
    bool        music() const;          // false on ads, talk, off, news
    float       cabin() const { return m_cabin; }
    float       musicGain() const;      // cabin * duck, 0 if off
    bool        news() const { return m_news > 0.0f; }
    float       newsT() const;          // 0..1 while a flash is up
    const char* headline() const;
    const char* prompt() const;

    static int         stationCount();
    static const char* stationCallsign(int i);
    static const char* stationNameAt(int i);
    static float       stationLoop(int i);

    // Where the clock sits on a station, without touching this radio.
    // `title` / `off` / `music` come back for that instant.
    static void locate(int station, float worldTime,
                       const char** title, float* offset, bool* music);

private:
    void refresh();
    void beginNews(int stars);

    float m_world = 0.0f;
    int   m_station = 0;
    int   m_last = 0;
    float m_cabin = 0.0f;
    int   m_stars = 0;
    float m_news = 0.0f;
    int   m_newsStars = 0;
    int   m_talkStars = 0;
    float m_seek = 0.0f;
    bool  m_inCar = false;

    const char* m_title = "radio off";
    float m_offset = 0.0f;
    bool  m_music = false;
};

// The dash in main.cpp was wired under this name.
using CarRadio = Radio;

} // namespace pm
