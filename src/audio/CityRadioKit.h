// =============================================================================
//  CityRadioKit.h - private to CityRadio*.cpp: what a piece of music is made of, and
//  what plays it.
//
//      Note, Part, Piece   a whole piece written out: every note with its beat
//      Guide               what a station sends and when, without playing any of it
//      Band                the players: some seventy voices, a room, a limiter
//
//  A piece is made in two steps. planPiece() settles the key, the tempo, the form and
//  so the length, and costs next to nothing: a station that has been on the air since
//  morning can be joined in the middle by adding up lengths. writePiece() writes the
//  notes, once, when the piece is about to be heard.
//
//  Announcers and advertisements are pieces too, with a mouth among the instruments
//  and lines for the screen.
// =============================================================================
#pragma once
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include "../core/Math.h"

namespace pm {
namespace cityradio {

constexpr int   kRate = 44100;
constexpr int   kBlock = 64;                     // envelopes and filters move once a block
constexpr int   kStations = 7;

struct Rng {
    uint32_t s;
    explicit Rng(uint32_t seed = 1) : s(seed + 0x9E3779B9u) {
        s = (s ^ (s >> 16)) * 0x85EBCA6Bu;
        s = (s ^ (s >> 13)) * 0xC2B2AE35u;
        s ^= s >> 16;
        if (!s) s = 1;
    }
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float white() { return (float)(int32_t)next() * (1.0f / 2147483648.0f); }
    float unit()  { return (float)(next() >> 8) * (1.0f / 16777216.0f); }
    float in(float a, float b) { return a + (b - a) * unit(); }
    int   below(int n) { return n < 2 ? 0 : (int)((next() >> 4) % (uint32_t)n); }
    int   from(int a, int b) { return a + below(b - a + 1); }          // both ends
    bool  chance(float p) { return unit() < p; }
    template <class T, size_t N> const T& pick(const T (&a)[N]) { return a[below((int)N)]; }
};

// ---- the instruments --------------------------------------------------------------
enum class Ins : uint8_t {
    Upright = 0, FingerBass, SynthBass, Piano, Rhodes, Organ, Vibes, Bell, Guitar, Chop,
    Trumpet, Sax, Bone, Horns, Strings, Violin, Cello, Flute, VoiceF, VoiceM, Choir, Pad, Mouth, Drums, Count
};
constexpr int kIns = (int)Ins::Count;
enum class Drum : uint8_t {
    KickFelt = 0, KickDry, KickClub, KickThud, SnareWire, SnareFat, SnareDust, Clap, Rim, Brush, Hat, HatOpen, HatFoot,
    Ride, RideBell, Crash, TomHigh, TomLow, Conga, CongaSlap, Tumba, TimbaleHigh, TimbaleLow, Cowbell, Campana,
    Clave, Guiro, Shaker, Tambourine, Crackle, Count
};
constexpr int kDrums = (int)Drum::Count;
enum Vowel : uint8_t { VowelA = 0, VowelE, VowelI, VowelO, VowelU, VowelM, kVowels };

// ---- a piece ----------------------------------------------------------------------
struct Part { Ins ins = Ins::Piano; float gain = 1.0f, pan = 0.0f, send = 0.15f; };
struct Note {
    float   beat = 0, len = 1;                   // in beats
    float   pitch = 60;                          // MIDI; for the drums a Drum
    float   vel = 0.7f;
    uint8_t part = 0, art = 0;                   // art: the vowel
    int     at = 0, hold = 0;                    // in samples, worked out by finish()
};
struct Section { const char* name = ""; int bar = 0, bars = 0; };
struct Line { float at = 0, len = 0; bool advert = false; std::string who, text; };

enum class Style : int { HardBop = 0, Soul, Disco, Beats, Salsa, Chamber, Ambient };
enum class ItemKind : int { Music = 0, Talk, Advert, Jingle };

struct Piece {
    ItemKind kind = ItemKind::Music;
    Style    style = Style::HardBop;
    uint32_t seed = 0;
    std::string title, by;
    int   key = 0;                               // pitch class of the tonic
    bool  minor = false;
    float tempo = 120.0f;                        // quarter notes a minute
    int   meter = 4;                             // beats a bar
    float swing = 0.5f;                          // where the second half of a pair falls
    float pair = 1.0f;                           // of what: a beat, or half of one
    float slowing = 0.0f;                        // how much slower the last bars get
    float tail = 2.0f;                           // seconds the last chord rings
    float room = 0.6f, dust = 0.0f, air = 0.8f;  // reverberation; wear on the record; how bright the desk is set
    int   form = 0;                              // for the composer
    std::vector<Section> sections;
    std::vector<Part> parts;
    std::vector<Note> notes;                     // in order of `at`
    std::vector<Line> lines;

    int    bars() const { return sections.empty() ? 0 : sections.back().bar + sections.back().bars; }
    double secondsAt(double beat) const;
    double seconds() const { return secondsAt((double)(bars() * meter)) + tail; }
    int    samples() const { return (int)(seconds() * kRate); }
    const char* sectionAt(double second) const;
};

Piece planPiece(Style s, uint32_t seed);
void  writePiece(Piece& p);                      // after planPiece, once
// What a talk or a jingle stands on: a few bars of the station's own style, quieter.
void  writeBed(Piece& p, float gain);

// Of CityRadioTalk.cpp.
struct StationDef {
    const char* call; const char* name; const char* line;        // KBOP, its name, what it says of itself
    Style style;
    const char* host; bool woman; float pitch;                   // who talks, and how high
    int   logo[5];                                               // its own five notes, steps from the tonic
    float level;                                                 // what makes the seven equally loud
};
const StationDef& station(int i);
std::string pieceTitle(Style s, uint32_t seed);
std::string pieceBand(Style s, uint32_t seed);
Piece planTalk(int station, uint32_t seed, const Piece& before, const Piece& after);
Piece planAdvert(int station, uint32_t seed);
Piece planJingle(int station, uint32_t seed);
void  writeTalk(Piece& p, int station);          // talk, advert and jingle alike
int   advertCount();

// ---- what is on, and when -------------------------------------------------------------
class Guide {
public:
    struct Spot { int index = 0; double start = 0.0; double length = 0.0; };
    void tune(int station) { m_station = station; m_at = Spot{}; m_known = false; }
    int  station() const { return m_station; }
    Spot at(double clock);                       // the item on the air at that second
    Piece plan(int index) const;                 // not yet written
    double length(int index) const;
    static uint32_t seedOf(int station, int index);
    static ItemKind kindOf(int index);
    static double joined(int station) { return 4000.0 + 331.0 * station; }      // on the air before the game's clock began
private:
    int  m_station = 0;
    bool m_known = false;
    Spot m_at;
};

// ---- the players -------------------------------------------------------------------------
struct Tables;                                   // waves and drums, made once for everybody
const Tables& tables();

struct Low2 {                                    // two poles, any of its outputs
    float a = 0, b = 0;
    float a1 = 1, a2 = 0, a3 = 0, k = 1.4142f;
    void set(float hz, float q) {
        const float g = std::tan(3.14159265f * std::fmin(hz, 0.45f * (float)kRate) / (float)kRate);
        k = 1.0f / q; a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    float low(float x)  { const float v3 = x - b, v1 = a1 * a + a2 * v3, v2 = b + a2 * a + a3 * v3; a = 2 * v1 - a; b = 2 * v2 - b; return v2; }
    float band(float x) { const float v3 = x - b, v1 = a1 * a + a2 * v3, v2 = b + a2 * a + a3 * v3; a = 2 * v1 - a; b = 2 * v2 - b; return k * v1; }
    float high(float x) { const float v3 = x - b, v1 = a1 * a + a2 * v3, v2 = b + a2 * a + a3 * v3; a = 2 * v1 - a; b = 2 * v2 - b; return x - k * v1 - v2; }
};

struct Voice {
    Ins   ins = Ins::Count;                      // Count: free
    int   wait = 0, hold = 0;                    // samples to the start, and to the end of the key
    float f = 440, vel = 1, left = 0, right = 0, send = 0;
    float env = 0, level = 0, age = 0;           // level: how loud it last was
    float bright = 0, wob = 0;
    bool  released = false;
    float ph[3] = {}, detune[3] = {};
    Low2  flt, form[3];
    float y1[4] = {}, y2[4] = {}, c1[4] = {}, c2[4] = {};       // struck bars and bells
    int   line = -1, at = 0;                     // a string's delay line
    float pos = 0, step = 1;                     // in a drum's recording
    float lp = 0, dc = 0;
    uint8_t art = 0;
    Rng   rng{ 1 };
};

class Room {
public:
    void clear();
    void add(const float* in, float* l, float* r, int n, float size);
private:
    static constexpr int kCombs = 8, kAlls = 4;
    float m_comb[kCombs][2048] = {}, m_all[kAlls][700] = {}, m_low[kCombs] = {};
    int   m_combAt[kCombs] = {}, m_allAt[kAlls] = {};
};

class Band {
public:
    static constexpr int kVoices = 72, kLines = 22;
    void silence();                              // everybody stops at once
    void strike(const Note& n, const Part& p, int wait, int late = 0);         // late: how much of it has gone by
    // One block, not limited, added to nothing: l and r are overwritten.
    void play(float* l, float* r, int n, float room, float air);
    int  playing() const;
    int  dropped = 0;                            // notes nobody was free for
private:
    bool turn(Voice& v, float* out, int n);
    bool turnWave(Voice& v, float* out, int from, int n);
    bool turnString(Voice& v, float* out, int from, int n);
    bool turnBars(Voice& v, float* out, int from, int n);
    bool turnTine(Voice& v, float* out, int from, int n);
    bool turnThroat(Voice& v, float* out, int from, int n);
    bool turnDrum(Voice& v, float* out, int from, int n);
    Voice m_voice[kVoices];
    float m_line[kLines][2048] = {};
    bool  m_taken[kLines] = {};
    Room  m_room;
    float m_tilt[2] = {};
    uint32_t m_serial = 1;
};
// How loud one plain note of an instrument comes out, before it is evened up.
float bareLoudness(Ins i);

inline float midiHz(float m) { return 440.0f * std::exp2((m - 69.0f) / 12.0f); }
inline float sin1(float p) {                     // of a phase in turns, 0 <= p < 1
    const float x = p < 0.5f ? p : p - 1.0f, y = 8.0f * x - 16.0f * x * std::fabs(x);
    return y * (0.775f + 0.225f * std::fabs(y));
}

} // namespace cityradio
} // namespace pm
