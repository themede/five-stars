// CityRadioScore.h - private to the composers (CityRadioScore, Bop, Groove, Quiet):
// chords written as steps of the key, and a hand that writes notes into a piece.
#pragma once
#include <initializer_list>
#include <utility>
#include "CityRadioKit.h"

namespace pm {
namespace cityradio {

struct Chord {
    int root = 0, kind = 0;                      // pitch class; a row of the table in CityRadioScore.cpp
    int mask() const;                            // a bit for each pitch class in it
    int tones() const;
    int tone(int i) const;                       // semitones over the root; beyond tones(): an octave up
};
struct Change { float beat = 0, len = 4; Chord c; };
// Chords bar by bar, with a space between; "a/b" shares a bar. A chord is a step of
// the major scale on the tonic, with b or # before it, and a kind: (nothing) major,
// m, 7, M7, m7, h half-diminished, o diminished, 9, m9, b9, 6, m6, s suspended.
// "2m7/57 1M7" is two-five-one in two bars.
struct Changes {
    std::vector<Change> list;
    float beats = 0;
    int   bars = 0;
    const Chord& at(float beat) const;           // repeats for ever
    const Change& change(float beat, float* start = nullptr) const;
};
Changes changes(const char* text, int key, int meter);

struct Tune { std::vector<Note> notes; float beats = 0; };       // beats from its own start

// How a melody likes to move.
struct Manner {
    float lo = 60, hi = 79;
    float busy = 0.5f;                           // share of the places on the grid that sound
    float grid = 0.5f;                           // beats
    float late = 0.4f;                           // how willingly between the beats
    float leap = 0.18f;
};

class Score {
public:
    Piece& p;
    Rng r;
    Score(Piece& piece, uint32_t salt) : p(piece), r(piece.seed ^ salt) {}

    int  add(Ins ins, float gain, float pan = 0.0f, float send = 0.15f);
    void put(int part, float beat, float len, float pitch, float vel, int art = 0);
    void hit(Drum d, float beat, float vel);
    // Sixteenths of a bar, or of what `cells` says: '.' nothing, 'o' a touch, 'x' a stroke, 'X' a hard one.
    void pattern(Drum d, float beat, const char* cells, float vel = 1.0f, float cell = 0.25f);
    float barBeat(int bar) const { return (float)(bar * p.meter); }

    int   scale(const Chord& c) const;           // the key's notes, bent to hold the chord's
    static float snap(float pitch, int mask);
    static float move(float pitch, int mask, int steps);
    // `n` notes of a chord nearest to those before it: how hands and quartets move.
    std::vector<float> voicing(const Chord& c, int n, float lo, float hi, std::vector<float>& before, bool rootless = false) const;

    // A melody of 8 bars or so: a figure, the same bent, something else, home.
    Tune  tune(const Changes& c, int bars, const Manner& m);
    void  play(const Tune& t, int part, float beat, float vel, float shift = 0.0f, float legato = 1.0f, int art = 0);
    // The same melody a third or a sixth below, on the chord's notes.
    void  under(const Tune& t, const Changes& c, int part, float beat, float vel, float below = 3.0f, float legato = 1.0f, int art = 0);
    // Made up on the spot: lines that aim at the chord on the beat. heat 0..1 to 0..1.
    void  solo(int part, float beat, const Changes& c, int bars, const Manner& m, float heat0, float heat1, float vel, int art = 0);
    void  walk(int part, float beat, const Changes& c, int bars, float vel, float lo = 28, float hi = 48);

    void  finish();                              // seconds, order, ends

private:
    int m_kit[3] = { -1, -1, -1 };
};

// The composers.
void planBop(Piece& p, Rng& r);      void writeBop(Piece& p);      void bedBop(Score& s, int bars);
void planSalsa(Piece& p, Rng& r);    void writeSalsa(Piece& p);    void bedSalsa(Score& s, int bars);
void planSoul(Piece& p, Rng& r);     void writeSoul(Piece& p);     void bedSoul(Score& s, int bars);
void planDisco(Piece& p, Rng& r);    void writeDisco(Piece& p);    void bedDisco(Score& s, int bars);
void planBeats(Piece& p, Rng& r);    void writeBeats(Piece& p);    void bedBeats(Score& s, int bars);
void planChamber(Piece& p, Rng& r);  void writeChamber(Piece& p);  void bedChamber(Score& s, int bars);
void planAmbient(Piece& p, Rng& r);  void writeAmbient(Piece& p);  void bedAmbient(Score& s, int bars);
// Sections one after another.
void lay(Piece& p, std::initializer_list<std::pair<const char*, int>> s);

} // namespace cityradio
} // namespace pm
