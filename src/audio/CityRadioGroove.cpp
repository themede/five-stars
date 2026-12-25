// CityRadioGroove.cpp - three composers who start with the drums: soul, disco, and
// beats made in a back room out of somebody else's records.
#include "CityRadioScore.h"
#include <algorithm>

namespace pm {
namespace cityradio {
namespace {
// A bass line of one bar in sixteenths: R root, 8 the octave, 5 the fifth, 7 the
// seventh, 3 the third, a a half step under the next chord's root, '-' holds on.
void bassline(Score& s, int part, float beat, const Changes& c, int bars, const char* const* cells, int many, float vel, float low = 34) {
    for (int b = 0; b < bars; ++b) {
        const char* line = cells[b % many];
        for (int i = 0; i < 16; ++i) {
            if (line[i] == '.' || line[i] == '-') continue;
            const float at = s.barBeat(b) + 0.25f * (float)i;
            const Chord& ch = c.at(at);
            float root = s.snap(low + 4.0f, 1 << ch.root);
            if (root < low - 2.0f) root += 12.0f;
            float q = root;
            switch (line[i]) {
            case '8': q += 12.0f; break;
            case '5': q += (float)ch.tone(2); break;
            case '3': q += (float)ch.tone(1); break;
            case '7': q += ch.tones() > 3 ? (float)ch.tone(3) - 12.0f : -5.0f; break;
            case 'a': q = s.snap(low + 4.0f, 1 << c.at(s.barBeat(b + 1)).root) - 1.0f; break;
            default: break;
            }
            while (q < 28.0f) q += 12.0f;         // there is no string below
            int hold = 1;
            while (i + hold < 16 && line[i + hold] == '-') ++hold;
            s.put(part, beat + at, 0.25f * (float)hold * (hold > 1 ? 0.95f : 0.85f), q, vel * (i % 4 == 0 ? 1.0f : 0.86f));
        }
    }
}
// Chords on a rhythm of sixteenths, the hand moving as little as it can.
void chords(Score& s, int part, float beat, const Changes& c, int bars, const char* const* cells, int many, float vel, float len, int notes, float lo, float hi, int art = 0) {
    std::vector<float> hand;
    for (int b = 0; b < bars; ++b)
        for (int i = 0; cells[b % many][i]; ++i) {
            const char k = cells[b % many][i];
            if (k == '.') continue;
            const float at = s.barBeat(b) + 0.25f * (float)i;
            for (float q : s.voicing(c.at(at), notes, lo, hi, hand, true)) s.put(part, beat + at, len, q, vel * (k == 'X' ? 1.0f : k == 'x' ? 0.8f : 0.5f), art);
        }
}
// Long chords, one to a change; the top note may walk.
void pads(Score& s, int part, float beat, const Changes& c, int bars, float vel, int notes, float lo, float hi, int art = 0) {
    std::vector<float> hand;
    const float end = s.barBeat(bars);
    for (float turn = 0; turn < end; turn += c.beats)
        for (const Change& k : c.list)
            if (turn + k.beat < end) for (float q : s.voicing(k.c, notes, lo, hi, hand, true)) s.put(part, beat + turn + k.beat, std::fmin(k.len, end - turn - k.beat) * 0.97f, q, vel, art);
}
void fill(Score& s, float barAt, Drum snare, float vel) {
    static const char* const kFills[] = { "............x.xx", "........x..x.xxX", "..........xxxx.X", "............xoxX" };
    const char* f = kFills[s.r.below(4)];
    for (int i = 0; f[i]; ++i) if (f[i] != '.') s.hit(i > 13 ? Drum::TomLow : i > 11 ? Drum::TomHigh : snare, barAt + 0.25f * (float)i, vel * (f[i] == 'X' ? 1.0f : f[i] == 'o' ? 0.4f : 0.75f));
}

// ===================================== soul =============================================
const char* const kVerse[] = { "1M7 6m7 2m7 57", "1M7 3m7 4M7 5s", "1 b7 4 1", "1M7/6m7 2m7/57", "16 16 4M7 4m6" };
const char* const kVerseMin[] = { "1m7 1m7 4m7 57", "1m7 b7 4m7 1m7", "1m7 b6M7 4m7 5s", "1m9 4m9 1m9 57" };
const char* const kHook[] = { "4M7 3m7 2m7 1M7", "1 5 6m7 4M7", "4M7 5 3m7 6m7", "2m7 5s 1M7 6m7" };
const char* const kHookMin[] = { "b6M7 b7 1m7 1m7", "4m7 b7 b3M7 b6M7", "b6M7 57 1m7 47", "4m7 1m7 b6M7 57" };
const char* const kBassSoul[][2] = { { "R--..R.R5-..8.7.", "R--..R.R5-..a.a." }, { "R-....R-..R.5-7-", "R-....R-..5.3-a-" }, { "R---..5-R-..5-8-", "R---..5-R-..7-a-" }, { "R..R..R-..8-7-5-", "R..R..R-..5-3-a-" } };
struct Groove { const char *kick, *snare, *hat, *ghost; };
const Groove kSoulKit[] = { { "x......xx.x.....", "....X.......X...", "x.x.x.x.x.x.x.x.", ".......o.o......" }, { "x..x....x..x....", "....X.......X..o", "x.o.x.o.x.o.x.o.", "..o....o........" },
                            { "x.....x...x.....", "....X.......X...", "xoxoxoxoxoxoxoxo", ".........o.....o" }, { "x.....xx........", "........X.......", "x.x.x.x.x.x.x.x.", "...o......o....." } };

void soulDrums(Score& s, float beat, int bars, const Groove& g, float vel, bool ride) {
    for (int b = 0; b < bars; ++b) {
        const float at = beat + s.barBeat(b);
        const bool last = b + 1 == bars;
        s.pattern(Drum::KickDry, at, g.kick, 0.92f * vel);
        s.pattern(Drum::SnareFat, at, g.snare, 0.80f * vel);
        s.pattern(Drum::SnareWire, at, g.ghost, 0.45f * vel);
        s.pattern(ride ? Drum::Ride : Drum::Hat, at, g.hat, 0.60f * vel);
        if (last) fill(s, at, Drum::SnareFat, 0.7f * vel); else if (b % 4 == 3) s.hit(Drum::HatOpen, at + 3.5f, 0.5f * vel);
        for (float t : { 1.0f, 3.0f }) if (ride) s.hit(Drum::Tambourine, at + t, 0.6f * vel);
    }
    s.hit(Drum::Crash, beat, 0.42f * vel);
}
}

void planSoul(Piece& p, Rng& r) {
    static const int kKeys[] = { 0, 2, 3, 5, 7, 8, 10 };
    p.key = r.pick(kKeys);
    p.minor = r.chance(0.35f);
    p.form = r.below(4096);
    p.tempo = std::floor(r.chance(0.4f) ? r.in(68, 80) : r.in(88, 112));
    p.swing = r.in(0.51f, 0.57f); p.pair = 0.5f;
    p.room = 0.5f; p.slowing = p.tempo < 82.0f ? 0.6f : 0.0f; p.tail = 1.0f;
    static const char* const kSolo[4] = { "solo: sax", "solo: organ", "solo: guitar", "solo: trumpet" };
    const int more = p.tempo > 86.0f ? 8 : 0;
    lay(p, { { "intro", 4 }, { "theme", 8 + more }, { "chorus", 8 }, { "theme", 8 }, { "chorus", 8 }, { kSolo[r.below(4)], 8 }, { "bridge", 8 }, { "chorus", 8 + more }, { "ending", 4 } });
}
void writeSoul(Piece& p) {
    Score s(p, 0x50Bu);
    const int f = p.form;
    const bool woman = s.r.chance(0.55f);
    const int bass = s.add(Ins::FingerBass, 0.95f, 0.0f, 0.05f), organ = s.add(Ins::Organ, 0.34f, -0.35f, 0.22f), chop = s.add(Ins::Chop, 0.62f, 0.42f, 0.14f);
    const int keys = s.add(Ins::Rhodes, 0.46f, 0.22f, 0.16f), horns = s.add(Ins::Horns, 0.52f, 0.25f, 0.22f), strings = s.add(Ins::Strings, 0.36f, -0.2f, 0.34f);
    const int lead = s.add(woman ? Ins::VoiceF : Ins::VoiceM, 0.95f, 0.0f, 0.26f), choir = s.add(Ins::Choir, 0.46f, 0.12f, 0.30f);
    const int solo = s.add(std::string(p.sections[5].name) == "solo: sax" ? Ins::Sax : std::string(p.sections[5].name) == "solo: organ" ? Ins::Organ : std::string(p.sections[5].name) == "solo: guitar" ? Ins::Guitar : Ins::Trumpet, 0.80f, 0.1f, 0.25f);
    const Changes verse = changes(p.minor ? kVerseMin[f & 3] : kVerse[(f & 7) % 5], p.key, 4), hook = changes(p.minor ? kHookMin[f >> 3 & 3] : kHook[f >> 3 & 3], p.key, 4);
    const Changes bridge = changes(p.minor ? "b3M7 b3M7 b7 b7 b6M7 b6M7 5s 57" : f & 32 ? "4M7 4M7 3m7 6m7 2m7 2m7 5s 57" : "6m7 6m7 3m7 3m7 4M7 4m6 5s 57", p.key, 4);
    const char* const* line = kBassSoul[f >> 6 & 3];
    const Groove& kit = kSoulKit[p.tempo < 82.0f ? 3 : (f >> 8 & 3) % 3];
    static const char* const kChop[][2] = { { "....x.......x...", "....x.......x..o" }, { "..o.x...o..xx...", "..o.x...o...x.x." }, { "o.o.x.o.o.o.x.o.", "o.o.x.o.o.o.xoxo" } };
    static const char* const kKeys[][2] = { { "x.....x.........", "x.........x....." }, { "x...............", "......x.x......." } };
    static const char* const kStab[][2] = { { "................", "..........x.xX.." }, { "......x.X.......", "................" }, { "............x.X.", "............xxX." } };
    const char* const* chopCells = kChop[(f >> 10 & 3) % 3]; const char* const* keyCells = kKeys[f >> 5 & 1]; const char* const* stab = kStab[(f >> 4 & 7) % 3];
    Manner sing; sing.lo = woman ? 59.0f : 50.0f; sing.hi = woman ? 76.0f : 67.0f; sing.busy = s.r.in(0.42f, 0.56f); sing.late = 0.75f;
    Manner big = sing; big.lo += 3; big.hi += 2; big.busy = 0.42f;
    const Tune tune = s.tune(verse, 8, sing), refrain = s.tune(hook, 8, big), middle = s.tune(bridge, 8, big);
    for (const Section& q : p.sections) {
        const float beat = s.barBeat(q.bar);
        const std::string name = q.name;
        const Changes& c = name == "chorus" || name == "ending" ? hook : name == "bridge" ? bridge : verse;
        if (name == "ending") {
            // Two bars of the refrain, then the chord everybody has been waiting for.
            bassline(s, bass, beat, c, 2, line, 2, 0.85f);
            soulDrums(s, beat, 2, kit, 0.9f, true);
            chords(s, chop, beat, c, 2, chopCells, 2, 0.7f, 0.2f, 3, 60, 76);
            for (const Note& n : refrain.notes) if (n.beat < 7.0f) s.put(lead, beat + n.beat, n.len, n.pitch, 0.8f, VowelO);
            Chord home; home.root = p.key; home.kind = p.minor ? 4 : 3;
            std::vector<float> h;
            for (float k : s.voicing(home, 4, 55, 74, h)) { s.put(organ, beat + 8, 7, k, 0.6f); s.put(strings, beat + 8, 7.5f, k + 12.0f, 0.6f); s.put(keys, beat + 8, 7, k, 0.7f); }
            s.put(bass, beat + 8, 6, s.snap(37, 1 << p.key), 0.9f);
            s.put(lead, beat + 8, 5, s.snap(0.5f * (sing.lo + sing.hi) + 4, home.mask()), 0.75f, VowelA);
            s.hit(Drum::KickDry, beat + 8, 0.9f); s.hit(Drum::Crash, beat + 8, 0.6f);
            continue;
        }
        const bool full = name == "chorus" || name == "bridge";
        if (name == "intro") { soulDrums(s, beat, q.bars, kit, 0.75f, false); bassline(s, bass, beat + 8, c, 2, line, 2, 0.8f); chords(s, keys, beat, c, q.bars, keyCells, 2, 0.8f, 1.4f, 4, 55, 72); chords(s, horns, beat, c, q.bars, stab, 2, 0.7f, 0.3f, 3, 60, 74); continue; }
        soulDrums(s, beat, q.bars, kit, full ? 1.0f : 0.85f, full);
        bassline(s, bass, beat, c, q.bars, line, 2, 0.88f);
        chords(s, chop, beat, c, q.bars, chopCells, 2, full ? 0.75f : 0.6f, 0.22f, 3, 60, 76);
        chords(s, keys, beat, c, q.bars, keyCells, 2, 0.7f, 1.4f, 4, 55, 72);
        if (full) { pads(s, strings, beat, c, q.bars, 0.62f, 3, 67, 84); pads(s, organ, beat, c, q.bars, 0.55f, 3, 57, 72, 1); }
        else pads(s, organ, beat, c, q.bars, 0.42f, 3, 57, 72);
        if (name == "theme") for (int b = 0; b < q.bars; b += 8) { s.play(tune, lead, beat + s.barBeat(b), 0.92f, 0, 0.95f, -1); if (b || q.bar > 16) chords(s, horns, beat + s.barBeat(b), c, 8, stab, 2, 0.55f, 0.3f, 3, 60, 74); }
        else if (name == "chorus") for (int b = 0; b < q.bars; b += 8) { s.play(refrain, lead, beat + s.barBeat(b), 1.0f, 0, 0.98f, -1); s.under(refrain, hook, choir, beat + s.barBeat(b), 0.75f, 4, 1.0f, VowelO); s.under(refrain, hook, choir, beat + s.barBeat(b), 0.6f, -3, 1.0f, VowelO); chords(s, horns, beat + s.barBeat(b), c, 8, stab, 2, 0.75f, 0.3f, 3, 60, 76); }
        else if (name == "bridge") { s.play(middle, lead, beat, 0.95f, 0, 1.0f, -1); pads(s, choir, beat, c, 8, 0.45f, 3, 60, 76, VowelU); }
        else {
            Manner m; m.lo = 57; m.hi = 79; m.grid = 0.5f; m.leap = 0.22f;
            s.solo(solo, beat, c, q.bars, m, 0.35f, 0.95f, 0.95f, p.parts[(size_t)solo].ins == Ins::Organ ? 1 : 0);
        }
    }
    s.finish();
}
void bedSoul(Score& s, int bars) {
    const Changes c = changes(s.p.minor ? kVerseMin[0] : kVerse[0], s.p.key, 4);
    const int bass = s.add(Ins::FingerBass, 1.0f), keys = s.add(Ins::Rhodes, 0.55f, 0.2f);
    static const char* const kKeys[2] = { "x.....x.........", "x.........x....." };
    soulDrums(s, 0, bars, kSoulKit[0], 0.6f, false);
    bassline(s, bass, 0, c, bars, kBassSoul[0], 2, 0.8f);
    chords(s, keys, 0, c, bars, kKeys, 2, 0.7f, 1.4f, 4, 55, 72);
}

// ======================================= disco =============================================
namespace {
const char* const kDanceMin[] = { "1m7 1m7 4m7 4m7 b7 b7 b3M7 57", "1m7 b7 b6M7 57 1m7 b7 b6M7 57", "4m7 b7 b3M7 b6M7 2h 57 1m7 1m7", "1m7 1m7 b6M7 b6M7 4m7 4m7 5s 57" };
const char* const kDanceMaj[] = { "1M7 1M7 6m7 6m7 2m7 2m7 57 57", "4M7 5 3m7 6m7 2m7 5s 1M7 1M7", "1M7 3m7 4M7 5s 1M7 3m7 4M7 5s" };
const char* const kHotMin[] = { "1m7 4m7 1m7 4m7", "b6M7 b7 1m7 1m7", "4m7 1m7 b6M7 57" };
const char* const kHotMaj[] = { "4M7 3m7 2m7 5s", "2m7 57 1M7 6m7", "1M7 b7 4M7 5s" };
const char* const kBassDisco[][2] = { { "R.8.R.8.R.8.R.8.", "R.8.R.8.R.8.5.a." }, { "R..8..R.R..8..5.", "R..8..R.7..R..a." }, { "R-8.R-8.5-8.7-8.", "R-8.R-8.5-3.R-a." }, { "R.RR8.R.R.RR8.7.", "R.RR8.R.5.5583a." } };

void discoDrums(Score& s, float beat, int bars, float vel, bool hats, bool claps, bool shaker) {
    for (int b = 0; b < bars; ++b) {
        const float at = beat + s.barBeat(b);
        s.pattern(Drum::KickClub, at, "X...X...X...X...", 0.92f * vel);
        if (hats) { s.pattern(Drum::HatOpen, at, "..x...x...x...x.", 0.72f * vel); s.pattern(Drum::Hat, at, "x..ox..ox..ox..o", 0.55f * vel); }
        if (claps) { s.pattern(Drum::Clap, at, "....x.......x...", 0.75f * vel); s.pattern(Drum::SnareFat, at, "....x.......x..o", 0.55f * vel); }
        if (shaker) s.pattern(Drum::Conga, at, "o..x..o.o..xx.o.", 0.50f * vel);
        if (b % 8 == 7) fill(s, at, Drum::SnareFat, 0.65f * vel);
    }
    s.hit(Drum::Crash, beat, 0.5f * vel);
}
// Strings that run up to the next line.
void runUp(Score& s, int part, float end, const Chord& to, float vel) {
    float q = s.snap(86, to.mask());
    for (int i = 1; i <= 7; ++i) { q = s.move(q, s.scale(to), -1); s.put(part, end - 0.25f * (float)i, 0.24f, q, vel * (1.0f - 0.05f * (float)i)); }
}
}
void planDisco(Piece& p, Rng& r) {
    p.key = r.below(12);
    p.minor = r.chance(0.65f);
    p.form = r.below(4096);
    p.tempo = std::floor(r.in(112, 127));
    p.room = 0.55f; p.tail = 0.9f;
    static const char* const kSolo[4] = { "solo: strings", "solo: sax", "solo: guitar", "solo: keys" };
    lay(p, { { "intro", 8 }, { "theme", 16 }, { "chorus", 8 }, { "theme", 8 }, { "chorus", 8 }, { kSolo[r.below(4)], r.chance(0.5f) ? 8 : 16 }, { "bridge", 8 }, { "chorus", 16 }, { "ending", 4 } });
}
void writeDisco(Piece& p) {
    Score s(p, 0xD15Cu);
    const int f = p.form;
    const bool woman = s.r.chance(0.65f);
    const std::string by = p.sections[5].name;
    const int bass = s.add(s.r.chance(0.5f) ? Ins::FingerBass : Ins::SynthBass, 0.85f, 0.0f, 0.03f), chop = s.add(Ins::Chop, 0.60f, 0.45f, 0.12f), keys = s.add(Ins::Rhodes, 0.46f, -0.3f, 0.15f);
    const int high = s.add(Ins::Strings, 0.50f, -0.25f, 0.34f), wide = s.add(Ins::Strings, 0.34f, 0.3f, 0.34f), horns = s.add(Ins::Horns, 0.52f, 0.2f, 0.22f);
    const int lead = s.add(woman ? Ins::VoiceF : Ins::VoiceM, 0.88f, 0.0f, 0.26f), choir = s.add(Ins::Choir, 0.52f, 0.0f, 0.28f);
    const int solo = by == "solo: strings" ? high : s.add(by == "solo: sax" ? Ins::Sax : by == "solo: guitar" ? Ins::Guitar : Ins::Rhodes, 0.80f, 0.1f, 0.24f);
    const Changes verse = changes(p.minor ? kDanceMin[f & 3] : kDanceMaj[(f & 3) % 3], p.key, 4), hook = changes(p.minor ? kHotMin[(f >> 2 & 3) % 3] : kHotMaj[(f >> 2 & 3) % 3], p.key, 4);
    const char* const* line = kBassDisco[f >> 4 & 3]; const char* const* hot = kBassDisco[(f >> 4 & 3) ^ 1];
    static const char* const kChop[][2] = { { "x.oxx.oxx.oxx.ox", "x.oxx.oxx.oxxxox" }, { "o.x.oox.o.x.oox.", "o.x.oox.o.x.xox." } };
    static const char* const kKeysOn[2] = { "..x..x....x..x..", "..x..x..x...x..." };
    static const char* const kStab[][2] = { { "X.....X.........", "..........x.x.X." }, { "............x..X", "..X............." } };
    const char* const* cut = kChop[f >> 6 & 1]; const char* const* stab = kStab[f >> 7 & 1];
    Manner sing; sing.lo = woman ? 60.0f : 52.0f; sing.hi = woman ? 77.0f : 69.0f; sing.busy = 0.5f; sing.late = 0.65f;
    Manner big = sing; big.busy = 0.38f; big.lo += 2;
    Manner sky; sky.lo = 74; sky.hi = 91; sky.busy = 0.36f; sky.late = 0.3f;
    const Tune tune = s.tune(verse, 8, sing), refrain = s.tune(hook, 8, big), above = s.tune(hook, 8, sky);
    for (const Section& q : p.sections) {
        const float beat = s.barBeat(q.bar), end = beat + s.barBeat(q.bars);
        const std::string name = q.name;
        const Changes& c = name == "chorus" || name == "ending" ? hook : verse;
        if (name == "intro") {
            // One player at a time comes through the door.
            discoDrums(s, beat, q.bars, 0.9f, true, false, true);
            bassline(s, bass, beat + s.barBeat(2), c, 6, line, 2, 0.85f);
            chords(s, chop, beat + s.barBeat(4), c, 4, cut, 2, 0.7f, 0.12f, 3, 60, 76);
            pads(s, wide, beat + s.barBeat(4), c, 4, 0.55f, 3, 64, 80);
            runUp(s, high, end, verse.list[0].c, 0.8f);
        } else if (name == "bridge") {
            // The floor to itself: drums, a hand on the congas, the bass, and voices.
            discoDrums(s, beat, q.bars, 1.0f, true, false, true);
            bassline(s, bass, beat, c, q.bars, hot, 2, 0.95f);
            pads(s, choir, beat + s.barBeat(4), c, 4, 0.55f, 3, 60, 76, VowelA);
            for (int k = 0; k < 16; ++k) s.hit(Drum::SnareFat, end - 4.0f + 0.25f * (float)k, 0.2f + 0.045f * (float)k);
            runUp(s, high, end, hook.list[0].c, 0.9f);
        } else if (name == "ending") {
            discoDrums(s, beat, 3, 0.95f, true, true, false);
            bassline(s, bass, beat, c, 3, hot, 2, 0.9f);
            for (const Note& n : refrain.notes) if (n.beat < 11.5f) { s.put(lead, beat + n.beat, n.len, n.pitch, 0.85f, VowelA); s.put(high, beat + n.beat, n.len, n.pitch + 12.0f, 0.6f); }
            const Chord& home = verse.list[0].c;
            Chord h; h.root = p.key; h.kind = p.minor ? 4 : 3;
            std::vector<float> v;
            (void)home;
            for (float k : s.voicing(h, 4, 58, 76, v)) { s.put(horns, beat + 12, 0.8f, k, 0.95f); s.put(wide, beat + 12, 3.5f, k + 12.0f, 0.7f); s.put(keys, beat + 12, 3, k, 0.8f); }
            s.put(bass, beat + 12, 2.5f, s.snap(38, 1 << p.key), 1.0f);
            s.hit(Drum::KickClub, beat + 12, 1.0f); s.hit(Drum::Crash, beat + 12, 0.75f);
        } else {
            const bool hotNow = name == "chorus";
            discoDrums(s, beat, q.bars, 1.0f, true, true, hotNow);
            bassline(s, bass, beat, c, q.bars, hotNow ? hot : line, 2, 0.92f);
            chords(s, chop, beat, c, q.bars, cut, 2, 0.62f, 0.12f, 3, 60, 76);
            chords(s, keys, beat, c, q.bars, kKeysOn, 2, 0.6f, 0.3f, 4, 55, 72);
            pads(s, wide, beat, c, q.bars, hotNow ? 0.60f : 0.40f, 3, 64, 80);
            if (hotNow) for (int b = 0; b < q.bars; b += 8) {
                const float at = beat + s.barBeat(b);
                s.play(refrain, lead, at, 1.0f, 0, 0.95f, -1);
                s.under(refrain, hook, choir, at, 0.7f, 4, 0.95f, VowelA); s.under(refrain, hook, choir, at, 0.6f, -3, 0.95f, VowelA);
                s.play(above, high, at, 0.75f);
                chords(s, horns, at, c, 8, stab, 2, 0.8f, 0.22f, 3, 62, 77);
            } else if (name == "theme") for (int b = 0; b < q.bars; b += 8) {
                s.play(tune, lead, beat + s.barBeat(b), 0.92f, 0, 0.92f, -1);
                if (b || q.bar > 20) chords(s, horns, beat + s.barBeat(b), c, 8, stab, 2, 0.55f, 0.22f, 3, 62, 77);
            } else {
                Manner m; m.lo = by == "solo: strings" ? 72.0f : 60.0f; m.hi = m.lo + 22; m.grid = 0.5f; m.leap = 0.2f;
                s.solo(solo, beat, c, q.bars, m, 0.4f, 0.9f, 0.95f);
            }
            runUp(s, high, end, hotNow ? verse.list[0].c : hook.list[0].c, 0.7f);
        }
    }
    s.finish();
}
void bedDisco(Score& s, int bars) {
    const Changes c = changes(s.p.minor ? kDanceMin[1] : kDanceMaj[2], s.p.key, 4);
    const int bass = s.add(Ins::FingerBass, 0.95f), chop = s.add(Ins::Chop, 0.5f, 0.4f);
    static const char* const kChop[2] = { "o.x.oox.o.x.oox.", "o.x.oox.o.x.xox." };
    discoDrums(s, 0, bars, 0.7f, true, false, false);
    bassline(s, bass, 0, c, bars, kBassDisco[0], 2, 0.8f);
    chords(s, chop, 0, c, bars, kChop, 2, 0.6f, 0.12f, 3, 60, 76);
}

// ======================================= beats ===============================================
namespace {
const char* const kLoop[] = { "1m9 4m9 b7 b3M7", "1m9 b6M7 4m9 57", "4m9 57 1m9 1m9", "2h 57 1m9 1m9/b7", "1m9 1m9 b6M7 57", "b6M7 57 1m9 4m9" };
const char* const kLoopMaj[] = { "2m9 57 1M9 6m7", "4M9 3m7 2m9 1M9", "1M9 6m9 2m9 5s", "4M9 4m6 1M9 1M9" };
const Groove kDusty[] = { { "X......x..X.....", "....X.......X...", "x.x.x.x.x.x.x.x.", ".......o......o." }, { "X..x......Xx....", "....X.......X...", "x.x.x.xxx.x.x.x.", ".........o......" },
                          { "X.......x.X..x..", "....X.......X...", "x.x.x.x.x.x.x.xx", "..............oo" }, { "X.x....x..X.....", "....X.......X...", "x...x...x...x...", ".......o........" } };
const char* const kBassBeats[][2] = { { "R-----..R-5-....", "R-----..R-..5-a-" }, { "R---..8-..7-....", "R---..8-..5-a-.." }, { "R--R----..5-R-..", "R--R----7---a-.." } };

void dustyDrums(Score& s, float beat, int bars, const Groove& g, float vel) {
    for (int b = 0; b < bars; ++b) {
        const float at = beat + s.barBeat(b);
        s.pattern(Drum::KickThud, at, g.kick, vel);
        s.pattern(Drum::SnareDust, at, g.snare, 0.85f * vel);
        s.pattern(Drum::SnareDust, at, g.ghost, 0.40f * vel);
        s.pattern(Drum::Hat, at, g.hat, 0.55f * vel);
        if (b % 4 == 3) s.hit(Drum::HatOpen, at + 3.5f, 0.40f * vel);
        if (b % 8 == 7) { s.hit(Drum::KickThud, at + 3.25f, 0.6f * vel); s.hit(Drum::SnareDust, at + 3.75f, 0.6f * vel); }
    }
}
}
void planBeats(Piece& p, Rng& r) {
    p.key = r.below(12);
    p.minor = r.chance(0.7f);
    p.form = r.below(4096);
    p.tempo = std::floor(r.in(78, 95));
    p.swing = r.in(0.56f, 0.63f); p.pair = 0.5f;
    p.room = 0.4f; p.dust = r.in(0.4f, 0.9f); p.air = 0.3f; p.tail = 1.3f;
    static const char* const kSolo[5] = { "solo: flute", "solo: vibes", "solo: trumpet", "solo: guitar", "solo: sax" };
    lay(p, { { "intro", 4 }, { "theme", 16 }, { kSolo[r.below(5)], 8 }, { "bridge", r.chance(0.5f) ? 4 : 8 }, { "theme", 8 }, { kSolo[r.below(5)], 8 }, { "theme", 8 }, { "ending", 4 } });
}
void writeBeats(Piece& p) {
    Score s(p, 0xBEA7u);
    const int f = p.form;
    const bool upright = f & 1;
    const int bass = s.add(upright ? Ins::Upright : Ins::SynthBass, upright ? 1.15f : 0.92f, 0.0f, 0.04f), keys = s.add(f & 2 ? Ins::Rhodes : Ins::Piano, 0.72f, -0.15f, 0.16f);
    const int bell = s.add(Ins::Vibes, 0.52f, 0.3f, 0.26f), wide = s.add(Ins::Strings, 0.30f, 0.1f, 0.35f), voice = s.add(Ins::Choir, 0.36f, -0.25f, 0.34f), worn = s.add(Ins::Drums, 0.30f, 0.0f, 0.0f);
    auto player = [&](const std::string& n) { return n == "solo: flute" ? Ins::Flute : n == "solo: vibes" ? Ins::Vibes : n == "solo: trumpet" ? Ins::Trumpet : n == "solo: guitar" ? Ins::Guitar : Ins::Sax; };
    const Changes loop = changes(p.minor ? kLoop[(f >> 2 & 7) % 6] : kLoopMaj[f >> 2 & 3], p.key, 4), away = changes(p.minor ? "4m9 4m9 b6M7 57" : "4M9 4m6 2m9 5s", p.key, 4);
    const Groove& kit = kDusty[f >> 5 & 3];
    const char* const* line = kBassBeats[(f >> 7 & 3) % 3];
    static const char* const kHand[][4] = { { "x.......x..x....", "x.......x.......", "x.......x..x....", "x.....x...x....." }, { "x..x............", "x..x......x.....", "x..x............", "x..x....x..x...." },
                                            { "x...............", "......x.........", "x...............", "....x.....x....." }, { "x..x..x...x.....", "x..x..x.........", "x..x..x...x.....", "x.....x...x..x.." } };
    const char* const* hand = kHand[f >> 9 & 3];
    // The sample: a melody of two bars that goes round and round, and one that answers.
    Manner m; m.lo = 65; m.hi = 82; m.busy = 0.36f; m.late = 0.8f;
    const Tune sample = s.tune(loop, 4, m);
    Manner low = m; low.lo = 58; low.hi = 74; low.busy = 0.28f;
    const Tune second = s.tune(loop, 8, low);
    const float turn = 1.88f * p.tempo / 60.0f;
    for (float b = 0; b < s.barBeat(p.bars()) + 1.0f; b += turn) s.put(worn, b, 0.25f, (float)Drum::Crackle, 0.4f + 0.5f * p.dust, 1);
    for (const Section& q : p.sections) {
        const float beat = s.barBeat(q.bar);
        const std::string name = q.name;
        const bool drums = name != "intro" && name != "bridge" && name != "ending";
        const Changes& c = name == "bridge" ? away : loop;
        const int bars = name == "ending" ? 3 : q.bars;
        chords(s, keys, beat, c, bars, hand, 4, name == "bridge" ? 0.6f : 0.78f, name == "bridge" ? 2.5f : 0.9f, 4, 52, 70);
        if (drums) { dustyDrums(s, beat, q.bars, kit, 0.95f); bassline(s, bass, beat, c, q.bars, line, 2, 0.92f, 31); }
        if (name == "intro" || name == "theme" || name == "ending") for (int b = 0; b + 4 <= q.bars; b += 4) if (name != "ending") s.play(sample, bell, beat + s.barBeat(b), 0.75f);
        if (name == "theme" && q.bars > 8) s.play(second, voice, beat + s.barBeat(8), 0.7f, 0, 1.0f, VowelU);
        if (name == "bridge") { pads(s, wide, beat, c, q.bars, 0.6f, 3, 60, 77); bassline(s, bass, beat, c, q.bars, line, 2, 0.6f, 31); for (int b = 0; b < q.bars; ++b) s.pattern(Drum::Shaker, beat + s.barBeat(b), "x.ox.ox.x.ox.ox.", 0.7f); }
        if (name.compare(0, 4, "solo") == 0) {
            const Ins who = player(name);
            const int part = s.add(who, 0.66f, 0.12f, 0.32f);
            Manner k; k.lo = who == Ins::Flute ? 70.0f : who == Ins::Vibes ? 65.0f : 57.0f; k.hi = k.lo + 20; k.leap = 0.2f; k.late = 0.7f;
            s.solo(part, beat, c, q.bars, k, 0.15f, 0.6f, 0.85f);
        }
        if (name == "ending") {
            Chord h; h.root = p.key; h.kind = p.minor ? 8 : 13;
            std::vector<float> v;
            for (float k : s.voicing(h, 4, 52, 70, v)) s.put(keys, beat + 12, 4, k, 0.7f);
            s.put(bass, beat + 12, 3.5f, s.snap(36, 1 << p.key), 0.8f);
        }
    }
    s.finish();
}
void bedBeats(Score& s, int bars) {
    const Changes c = changes(s.p.minor ? kLoop[0] : kLoopMaj[2], s.p.key, 4);
    const int bass = s.add(Ins::SynthBass, 1.0f), keys = s.add(Ins::Rhodes, 0.65f, -0.1f);
    static const char* const kHand[2] = { "x.......x..x....", "x.......x......." };
    dustyDrums(s, 0, bars, kDusty[0], 0.7f);
    bassline(s, bass, 0, c, bars, kBassBeats[0], 2, 0.8f, 31);
    chords(s, keys, 0, c, bars, kHand, 2, 0.7f, 1.2f, 4, 52, 70);
}

} // namespace cityradio
} // namespace pm
