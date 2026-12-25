#include "Radio.h"
#include "../core/Math.h"
#include <cmath>
#include <cstdio>

namespace pm {

struct RadioSeg {
    const char* title;
    float dur;
    bool  music;
};

struct RadioStationDef {
    const char* callsign;
    const char* name;
    const RadioSeg* segs;
    int nSegs;
    float phase;
};

// Times are short on purpose: a test can walk a whole loop in a second of
// simulated time, and a drive still hears a change of song.

static const RadioSeg kCoast[] = {
    { "Palm Drift",          18.0f, true  },
    { "ad: City Air",          6.0f, false },
    { "Neon Boardwalk",      22.0f, true  },
    { "ad: Bolt Cola",         5.0f, false },
    { "After Hours",         16.0f, true  },
};

static const RadioSeg kRock[] = {
    { "Broken Overpass",     20.0f, true  },
    { "ad: Hardware Row",      5.0f, false },
    { "Last Exit West",      24.0f, true  },
    { "ad: Long Haul Co",      4.0f, false },
    { "Chrome and Dust",     18.0f, true  },
};

static const RadioSeg kPulse[] = {
    { "Night Grid",          21.0f, true  },
    { "ad: Night Market",      5.0f, false },
    { "Pink Concrete",       19.0f, true  },
    { "Warehouse 4am",       23.0f, true  },
};

static const RadioSeg kTalk[] = {
    { "Open Line: traffic",  14.0f, false },
    { "ad: Fried Bird",        5.0f, false },
    { "Weather on the 8s",   10.0f, false },
    { "Open Line: the mayor", 16.0f, false },
    { "ad: Bolt Cola",         4.0f, false },
};

static const RadioSeg kFever[] = {
    { "Mirrorball Monday",   19.0f, true  },
    { "ad: Stacked Sandwich",  5.0f, false },
    { "Velvet Kerb",         21.0f, true  },
    { "ad: City Air",          4.0f, false },
    { "Sunset Strut",        17.0f, true  },
};

static const RadioStationDef kStations[] = {
    { "ESCAPE", "The Fire Escape",  kCoast, (int)(sizeof(kCoast) / sizeof(kCoast[0])),  0.0f },
    { "STOOP", "Stoop Radio",  kRock,  (int)(sizeof(kRock)  / sizeof(kRock[0])),  11.0f },
    { "MIRROR", "Mirror Ferry",  kPulse, (int)(sizeof(kPulse) / sizeof(kPulse[0])),   7.5f },
    { "BASEMENT", "Basement Door",  kTalk,  (int)(sizeof(kTalk)  / sizeof(kTalk[0])),    3.0f },
    { "AZOTEA", "Radio Azotea",  kFever, (int)(sizeof(kFever) / sizeof(kFever[0])),  15.0f },
    { "QUIET CAR", "The Quiet Car", kCoast, (int)(sizeof(kCoast) / sizeof(kCoast[0])), 5.0f },
    { "LAST TRAIN", "After the Last Train", kPulse, (int)(sizeof(kPulse) / sizeof(kPulse[0])), 9.0f },
};

static constexpr int kStationN = (int)(sizeof(kStations) / sizeof(kStations[0]));

static float loopOf(const RadioStationDef& s) {
    float t = 0.0f;
    for (int i = 0; i < s.nSegs; ++i) t += s.segs[i].dur;
    return t > 1.0e-3f ? t : 1.0e-3f;
}

static void locateDef(const RadioStationDef& s, float worldTime,
                      const char** title, float* offset, bool* music) {
    const float loop = loopOf(s);
    float u = std::fmod(worldTime + s.phase, loop);
    if (u < 0.0f) u += loop;
    for (int i = 0; i < s.nSegs; ++i) {
        const RadioSeg& g = s.segs[i];
        if (u < g.dur) {
            if (title)  *title = g.title;
            if (offset) *offset = u;
            if (music)  *music = g.music;
            return;
        }
        u -= g.dur;
    }
    if (title)  *title = s.segs[0].title;
    if (offset) *offset = 0.0f;
    if (music)  *music = s.segs[0].music;
}

int Radio::stationCount() { return kStationN; }

const char* Radio::stationCallsign(int i) {
    if (i < 0 || i >= kStationN) return "OFF";
    return kStations[i].callsign;
}

const char* Radio::stationNameAt(int i) {
    if (i < 0 || i >= kStationN) return "off";
    return kStations[i].name;
}

float Radio::stationLoop(int i) {
    if (i < 0 || i >= kStationN) return 0.0f;
    return loopOf(kStations[i]);
}

void Radio::locate(int station, float worldTime,
                   const char** title, float* offset, bool* music) {
    if (station < 0 || station >= kStationN) {
        if (title)  *title = "radio off";
        if (offset) *offset = 0.0f;
        if (music)  *music = false;
        return;
    }
    locateDef(kStations[station], worldTime, title, offset, music);
}

const char* radioHeadline(int stars) {
    switch (stars) {
        case 1:  return "police looking for a suspect";
        case 2:  return "armed suspect, avoid the area";
        case 3:  return "citywide search underway";
        case 4:  return "armed and dangerous, all units";
        default: return stars >= 5 ? "stay indoors, city locked down"
                                   : "we interrupt this broadcast";
    }
}

void Radio::reset() {
    m_world = 0.0f;
    m_station = 0;
    m_last = 0;
    m_cabin = 0.0f;
    m_stars = 0;
    m_news = 0.0f;
    m_newsStars = 0;
    m_talkStars = 0;
    m_seek = 0.0f;
    m_inCar = false;
    refresh();
}

void Radio::setClock(float seconds) {
    m_world = seconds;
    refresh();
}

void Radio::refresh() {
    if (m_station < 0) {
        m_title = "radio off";
        m_offset = 0.0f;
        m_music = false;
        return;
    }
    locateDef(kStations[m_station], m_world, &m_title, &m_offset, &m_music);
}

void Radio::beginNews(int stars) {
    m_news = cfg.newsHold;
    m_newsStars = stars > 0 ? stars : 1;
}

void Radio::update(float dt, bool inCar, int stars) {
    if (dt < 0.0f) dt = 0.0f;
    m_world += dt;
    m_inCar = inCar;

    const float target = inCar ? 1.0f : 0.0f;
    const float lam = inCar ? cfg.cabinIn : cfg.cabinOut;
    m_cabin = damp(m_cabin, target, lam, dt);

    if (inCar && m_station >= 0 && stars > m_stars)
        beginNews(stars);
    m_stars = stars;

    if (m_news > 0.0f) {
        m_news -= dt;
        if (m_news < 0.0f) m_news = 0.0f;
    }
    if (m_seek > 0.0f) {
        m_seek -= dt * 3.2f;
        if (m_seek < 0.0f) m_seek = 0.0f;
    }
    refresh();
}

void Radio::setStation(int i) {
    if (i < 0) {
        if (m_station >= 0) m_last = m_station;
        m_station = -1;
        m_news = 0.0f;
        refresh();
        return;
    }
    int s = i % kStationN;
    if (s < 0) s += kStationN;
    m_station = s;
    m_last = s;
    m_news = 0.0f;
    m_seek = 1.0f;
    refresh();
}

void Radio::next() {
    if (m_station < 0) { setStation(m_last >= 0 ? m_last : 0); return; }
    setStation((m_station + 1) % kStationN);
}

void Radio::prev() {
    if (m_station < 0) { setStation(m_last >= 0 ? m_last : 0); return; }
    setStation((m_station + kStationN - 1) % kStationN);
}

void Radio::toggle() {
    if (m_station < 0) setStation(m_last >= 0 ? m_last : 0);
    else               setStation(-1);
}

const char* Radio::callsign() const {
    return m_station < 0 ? "OFF" : kStations[m_station].callsign;
}

const char* Radio::stationName() const {
    return m_station < 0 ? "off" : kStations[m_station].name;
}

const char* Radio::title() const { return m_title; }
float Radio::offset() const { return m_offset; }
bool Radio::music() const { return m_music && m_news <= 0.0f && m_station >= 0; }

float Radio::musicGain() const {
    if (m_station < 0) return 0.0f;
    float g = m_cabin;
    if (m_news > 0.0f) g *= cfg.newsDuck;
    return saturate(g);
}

float Radio::newsT() const {
    if (m_news <= 0.0f) return 0.0f;
    const float hold = cfg.newsHold > 1.0e-3f ? cfg.newsHold : 1.0e-3f;
    return saturate(1.0f - m_news / hold);
}

const char* Radio::headline() const {
    if (m_news <= 0.0f) return "";
    return radioHeadline(m_newsStars);
}

const char* Radio::prompt() const {
    static char buf[80];
    if (m_news > 0.0f && m_inCar) {
        std::snprintf(buf, sizeof(buf), "NEWS  %s", headline());
        return buf;
    }
    if (m_station < 0) return "radio off";
    std::snprintf(buf, sizeof(buf), "%s  %s", stationName(), m_title);
    return buf;
}

} // namespace pm
