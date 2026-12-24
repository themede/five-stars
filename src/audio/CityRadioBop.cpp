// CityRadioBop.cpp - two composers for a band in a room: hard bop for a quintet, and
// salsa for as many as the bus would hold.
#include "CityRadioScore.h"
#include <algorithm>

namespace pm {
namespace cityradio {
namespace {
// ================================== hard bop =====================================
// A and B parts, eight bars each; the blues are twelve and have no B of their own.
const char* const kMajorA[] = { "1M7/6m7 2m7/57 3m7/67 2m7/57 1M7/17 4M7/b77 3m7/6b9 2m7/57", "1M7 1M7 2m7 57 3m7 67 2m7/57 16",
                                "16/#1o 2m7/57 16/#1o 2m7/57 17 4M7 2m7/57 16", "2m7 57 1M7 6m7 2m7 57 1M7/47 3m7/67" };
const char* const kMinorA[] = { "1m7 1m7 2h 5b9 1m7 47 2h/5b9 1m6", "1m6/b67 57 1m6/b67 57 4m7 b77 b3M7 2h/5b9",
                                "1m7 b77 b6M7 5b9 1m7 b77 b6M7/5b9 1m6", "4m7 b77 b3M7 b6M7 2h 5b9 1m6 1m6" };
const char* const kMajorB[] = { "3m7 67 2m7 57 3m7 67 27 57", "4m7 b77 b3M7 b3M7 3m7 67 2m7 57", "37 37 67 67 27 27 2m7 57", "4M7 #4o 1M7 67 27 27 2m7 57" };
const char* const kMinorB[] = { "4m7 b77 b3M7 b6M7 2h 57 1m7 5b9", "b3M7 b3M7 b6M7 b6M7 27 27 2h 5b9", "4m7 4m7 1m7 1m7 27 27 5s 5b9", "17 17 4m7 4m7 b77 b77 b3M7 5b9" };
const char* const kBlues[] = { "17 47 17 17 47 #4o 17 67 2m7 57 17/67 2m7/57", "17 17 17 17 47 47 17 17 57 47 17 57",
                               "1m7 4m7 1m7 1m7 4m7 4m7 1m7 1m7 b67 5b9 1m7 2h/5b9", "1m6 1m6 1m6 1m6 4m7 4m7 1m6 1m6 2h 5b9 1m6 5b9" };
struct BopForm { std::string a, b, all; int bars; bool blues; };
BopForm bopForm(const Piece& p) {
    BopForm f;
    const int i = p.form & 3, j = p.form >> 2 & 3;
    f.blues = (p.form >> 4 & 3) == 0;
    f.b = p.minor ? kMinorB[j] : kMajorB[j];
    if (f.blues) { f.a = kBlues[(p.minor ? 2 : 0) + (i & 1)]; f.all = f.a; f.bars = 12; }
    else { f.a = p.minor ? kMinorA[i] : kMajorA[i]; f.all = f.a + " " + f.a + " " + f.b + " " + f.a; f.bars = 32; }
    return f;
}
// What a pianist's left mind does in a bar: where, and how long.
struct Stab { float at, len; };
const std::vector<Stab> kComp[] = { { { 0, .4f }, { 1.5f, 1.2f } }, { { 1.5f, .4f } }, { { .5f, .4f }, { 2.5f, 1.0f } }, { { 1.0f, .5f }, { 2.5f, .4f } }, { { 0, 1.6f } }, { { 1.5f, .4f }, { 3.5f, .8f } }, {} };

void bopDrums(Score& s, float beat, int bars, float heat, bool brushes) {
    const int m = s.p.meter;
    for (int b = 0; b < bars; ++b) {
        const float at = beat + s.barBeat(b);
        const Drum top = brushes ? Drum::Brush : Drum::Ride;
        for (int i = 0; i < m; ++i) {
            const bool second = m == 3 ? i > 0 : i & 1;
            s.hit(top, at + (float)i, second ? 0.70f : 0.58f);
            if (second && (i != 2 || m == 4)) { s.hit(top, at + (float)i + 0.5f, 0.42f); s.hit(Drum::HatFoot, at + (float)i, 0.60f); }
            s.hit(Drum::KickFelt, at + (float)i, 0.26f);
            if (s.r.chance(0.16f + 0.26f * heat)) s.hit(s.r.chance(0.7f) ? Drum::SnareWire : Drum::KickFelt, at + (float)i + (s.r.chance(0.8f) ? 0.5f : 0.0f), 0.26f + 0.34f * heat * s.r.unit());
        }
        if (b + 1 == bars)                       // into what comes next
            for (int i = 0; i < 4; ++i) if (s.r.chance(0.75f)) s.hit(i < 2 ? Drum::SnareWire : i == 2 ? Drum::TomHigh : Drum::TomLow, at + (float)m - 2.0f + 0.5f * (float)i, 0.40f + 0.12f * (float)i);
    }
}
void bopComp(Score& s, int part, float beat, const Changes& c, int bars, float vel, float quiet = 0.25f) {
    std::vector<float> hand;
    for (int b = 0; b < bars; ++b) {
        if (s.r.chance(quiet)) continue;
        for (const Stab& k : kComp[s.r.below(6)]) {
            if (k.at >= (float)s.p.meter) continue;
            const float at = s.barBeat(b) + k.at;
            // A stab just before the bar line belongs to the next chord.
            const Chord& ch = c.at(k.at > (float)s.p.meter - 0.6f ? at + 0.6f : at);
            for (float q : s.voicing(ch, 4, 52, 69, hand, true)) s.put(part, beat + at, k.len, q, vel * s.r.in(0.85f, 1.05f));
        }
    }
}
}

void planBop(Piece& p, Rng& r) {
    static const int kKeys[] = { 0, 5, 10, 3, 8, 7, 2 };
    p.key = r.pick(kKeys);
    p.minor = r.chance(0.5f);
    p.form = r.below(64);
    p.meter = (p.form >> 4 & 3) != 0 && r.chance(0.15f) ? 3 : 4;
    p.tempo = std::floor(p.meter == 3 ? r.in(138, 176) : r.in(128, 212));
    p.swing = 0.68f - 0.08f * saturate((p.tempo - 128.0f) / 90.0f);
    p.room = 0.45f; p.slowing = r.chance(0.35f) ? 0.5f : 0.0f; p.tail = 0.9f;
    const bool blues = (p.form >> 4 & 3) == 0;
    const int chorus = blues ? 12 : 16;
    const int more = p.tempo > 170.0f ? 2 : 1;
    lay(p, { { "intro", r.chance(0.5f) ? 4 : 8 } });
    if (blues) lay(p, { { "theme", 24 } }); else lay(p, { { "theme", 16 }, { "bridge", 8 }, { "theme", 8 } });
    const int first = r.below(3);
    static const char* const kSolo[3] = { "solo: sax", "solo: trumpet", "solo: piano" };
    for (int i = 0; i < 3; ++i) lay(p, { { kSolo[(first + i) % 3], chorus * (blues ? (i == 0 ? 2 : more) : i == 0 ? 2 : more) } });
    if (blues) lay(p, { { "bridge", 8 }, { "theme", 12 } }); else lay(p, { { "bridge", 8 }, { "theme", 8 } });
    lay(p, { { "ending", 4 } });
}

void writeBop(Piece& p) {
    Score s(p, 0xB0Bu);
    const BopForm f = bopForm(p);
    const int bass = s.add(Ins::Upright, 1.0f, 0.05f, 0.08f), piano = s.add(Ins::Piano, 0.52f, -0.30f, 0.20f);
    const int horn = s.add(Ins::Trumpet, 0.62f, 0.22f, 0.26f), sax = s.add(Ins::Sax, 0.66f, -0.14f, 0.24f), hand = s.add(Ins::Piano, 0.80f, -0.30f, 0.20f);
    const Changes A = changes(f.a.c_str(), p.key, p.meter), B = changes(f.b.c_str(), p.key, p.meter), all = changes(f.all.c_str(), p.key, p.meter);
    const Changes shout = changes(p.minor ? "4m7 4m7 1m7 1m7 27 27 2h 5b9" : "47 47 17 17 27 27 2m7 57", p.key, p.meter);
    Manner head; head.lo = 62; head.hi = 79; head.busy = s.r.in(0.42f, 0.62f); head.late = s.r.in(0.45f, 0.8f);
    const Tune theme = s.tune(A, A.bars, head);
    Manner mid = head; mid.lo = 55; mid.hi = 73; mid.busy *= 0.8f;
    const Tune bridge = s.tune(f.blues ? shout : B, 8, mid);
    Manner air; air.lo = 58; air.hi = 82; air.leap = 0.28f;
    Manner low = air; low.lo = 51; low.hi = 74;
    Manner keys = air; keys.lo = 62; keys.hi = 88;
    const bool brushes = p.tempo < 142.0f && p.meter == 4, together = s.r.chance(0.35f);
    int played = 0;                              // eights of the theme so far, to stay in its form
    for (const Section& q : p.sections) {
        const float beat = s.barBeat(q.bar);
        const std::string name = q.name;
        if (name == "intro") {
            // The last bars of the form, piano first, then the rest.
            const float from = A.beats - s.barBeat(4);
            Changes tag;
            for (int i = 0; i < q.bars * p.meter; ++i) { Change c; c.beat = (float)i; c.len = 1; c.c = A.at(from + std::fmod((float)i, s.barBeat(4))); tag.list.push_back(c); }
            tag.beats = s.barBeat(q.bars); tag.bars = q.bars;
            bopComp(s, piano, beat, tag, q.bars, 0.75f, 0.0f);
            s.walk(bass, beat, tag, q.bars, 0.75f);
            bopDrums(s, beat, q.bars, 0.2f, brushes);
            if (q.bars > 4) s.solo(hand, beat + s.barBeat(2), tag, q.bars - 2, keys, 0.3f, 0.6f, 0.6f);
        } else if (name == "theme") {
            for (int b = 0; b < q.bars; b += A.bars) {
                const float at = beat + s.barBeat(b);
                s.play(theme, horn, at, 0.9f, 0.0f, 0.95f);
                if (together) s.play(theme, sax, at, 0.8f, -12.0f, 0.95f); else s.under(theme, A, sax, at, 0.78f, played & 1 ? 5.0f : 3.0f, 0.95f);
                bopComp(s, piano, at, A, A.bars, 0.62f);
                s.walk(bass, at, A, A.bars, 0.82f);
                bopDrums(s, at, A.bars, 0.4f, brushes);
                s.hit(Drum::Crash, at, 0.42f);
                ++played;
            }
        } else if (name == "bridge") {
            const Changes& c = f.blues ? shout : B;
            s.play(bridge, sax, beat, 0.95f);
            if (q.bar > p.bars() / 2) s.under(bridge, c, horn, beat, 0.7f, -4.0f); else for (int b = 1; b < 8; b += 2) s.put(horn, beat + s.barBeat(b) + 1.5f, 0.5f, s.snap(67, c.at(s.barBeat(b) + 1.5f).mask()), 0.55f);
            bopComp(s, piano, beat, c, 8, 0.66f, 0.1f);
            s.walk(bass, beat, c, 8, 0.85f);
            bopDrums(s, beat, 8, 0.6f, brushes);
        } else if (name == "ending") {
            // Three times round the turn, and a chord to go home on.
            const Changes turn = changes(p.minor ? "2h/5b9 1m6 2h/5b9 1m6" : "2m7/57 3m7/67 2m7/57 16", p.key, p.meter);
            for (const Note& n : theme.notes) if (n.beat >= theme.beats - s.barBeat(2)) { s.put(horn, beat + n.beat - theme.beats + s.barBeat(2), n.len, n.pitch, 0.8f); s.put(sax, beat + n.beat - theme.beats + s.barBeat(2), n.len, s.snap(n.pitch - 4.0f, turn.at(n.beat - theme.beats + s.barBeat(2)).mask()), 0.7f); }
            bopComp(s, piano, beat, turn, 3, 0.62f, 0.0f);
            s.walk(bass, beat, turn, 3, 0.82f);
            bopDrums(s, beat, 3, 0.4f, brushes);
            std::vector<float> was;
            const float last = beat + s.barBeat(3);
            for (float k : s.voicing(turn.at(s.barBeat(3)), 4, 53, 70, was)) s.put(piano, last, 3.8f, k, 0.7f);
            s.put(horn, last, 3.5f, s.snap(74, 1 << p.key), 0.7f);
            s.put(sax, last, 3.5f, s.snap(63, turn.at(s.barBeat(3)).mask()), 0.7f);
            s.put(bass, last, 3.8f, 36.0f + (float)(p.key > 7 ? p.key - 12 : p.key), 0.85f);
            s.hit(Drum::Crash, last, 0.55f); s.hit(Drum::KickFelt, last, 0.8f);
        } else {
            const bool byPiano = name == "solo: piano", bySax = name == "solo: sax";
            s.solo(byPiano ? hand : bySax ? sax : horn, beat, all, q.bars, byPiano ? keys : bySax ? low : air, 0.3f, 0.95f, 0.92f);
            // The two horns that are not playing lean in behind the end of it.
            if (!byPiano && q.bars > 12)
                for (int b = q.bars - 8; b < q.bars; b += 2) {
                    const float at = s.barBeat(b) + 1.5f;
                    const float k = s.snap(63, all.at(at).mask());
                    s.put(bySax ? horn : sax, beat + at, 0.4f, k, 0.45f); s.put(bySax ? horn : sax, beat + at + 1.0f, 1.2f, s.move(k, s.scale(all.at(at + 1.0f)), 1), 0.45f);
                }
            bopComp(s, piano, beat, all, q.bars, byPiano ? 0.45f : 0.60f, byPiano ? 0.4f : 0.2f);
            s.walk(bass, beat, all, q.bars, 0.85f);
            bopDrums(s, beat, q.bars, 0.7f, brushes && !bySax);
        }
    }
    s.finish();
}
void bedBop(Score& s, int bars) {
    const Changes c = changes(s.p.minor ? "1m7 47 2h 5b9" : "1M7 67 2m7 57", s.p.key, s.p.meter);
    const int bass = s.add(Ins::Upright, 1.1f, 0.0f, 0.08f), piano = s.add(Ins::Piano, 0.5f, -0.3f, 0.2f);
    s.walk(bass, 0, c, bars, 0.8f);
    bopComp(s, piano, 0, c, bars, 0.6f);
    bopDrums(s, 0, bars, 0.2f, true);
}

// ===================================== salsa =========================================
namespace {
const char* const kVerseM[] = { "1m 1m 4m 4m 57 57 1m 1m", "1m 4m 57 1m 1m 4m 57 1m", "1m b7 b6 57 1m b7 b6 57", "4m 4m 1m 1m 57 57 1m 17" };
const char* const kVerseD[] = { "1 1 2m 2m 57 57 1 1", "1 6m 2m 57 1 6m 2m 57", "1 17 4 4 57 57 1 1", "4 4 1 6m 2m 57 1 1" };
const char* const kCallM[] = { "1m 4m 57 4m", "1m 57 57 1m", "1m/4m 57 1m/4m 57", "1m b7 b6 57" };
const char* const kCallD[] = { "1 4 57 4", "1 2m 57 1", "1/4 57/4 1/4 57/4", "16 6m 2m 57" };

// Everything is counted in pairs of bars, the clave's length: two strokes, then three.
void salsaDrums(Score& s, float beat, int bars, bool loud) {
    for (int b = 0; b < bars; b += 2) {
        const float at = beat + s.barBeat(b);
        s.pattern(Drum::Clave, at, "..x.x...x..x..x.", 0.62f, 0.5f);
        s.pattern(Drum::CongaSlap, at, "..x.....o.x.....", 0.85f, 0.5f);
        s.pattern(Drum::Conga, at, "......xx......xx", 0.85f, 0.5f);
        s.pattern(Drum::Tumba, at, "...........xo...", 0.80f, 0.5f);
        s.pattern(Drum::Guiro, at, "x.oox.oox.oox.oo", 0.55f, 0.5f);
        if (loud) {
            s.pattern(Drum::Campana, at, "x.oox.oox.oxx.ox", 0.62f, 0.5f);
            s.pattern(Drum::KickDry, at, "...x...x...x...x", 0.35f, 0.5f);
        } else s.pattern(Drum::Rim, at, "x.xx.xx.x.xx.x.x", 0.34f, 0.5f);
        if (b + 2 >= bars) for (int i = 0; i < 5; ++i) s.hit(i < 3 ? Drum::TimbaleHigh : Drum::TimbaleLow, at + 6.0f + 0.4f * (float)i, 0.45f + 0.1f * (float)i);
    }
    if (loud) s.hit(Drum::Crash, beat, 0.45f);
}
// The bass never plays the one: it says where the next chord is before it comes.
void tumbao(Score& s, int part, float beat, const Changes& c, int bars, float vel) {
    for (int b = 0; b < bars; ++b) {
        const float at = s.barBeat(b);
        const float root = s.snap(38, 1 << c.at(at + 1.5f).root);
        if (b == 0) s.put(part, beat, 1.4f, root, vel);
        s.put(part, beat + at + 1.5f, 1.4f, root + (root > 38 ? -5.0f : 7.0f), vel * 0.9f);
        s.put(part, beat + at + 3.0f, 2.3f, s.snap(38, 1 << c.at(at + 4.0f).root), vel);
    }
}
void montuno(Score& s, int part, float beat, const Changes& c, int bars, float vel, int shape) {
    static const float kAt[9] = { 0, 1, 1.5f, 2.5f, 3.5f, 4.5f, 5.5f, 6.5f, 7.5f };
    static const int kTone[3][9] = { { 0, 2, 1, 2, 0, 1, 2, 1, 0 }, { 2, 0, 1, 0, 2, 1, 0, 1, 2 }, { 0, 1, 2, 1, 2, 0, 1, 2, 1 } };
    for (int b = 0; b < bars; b += 2)
        for (int i = 0; i < 9; ++i) {
            const float at = s.barBeat(b) + kAt[i];
            const Chord& ch = c.at(i == 4 || i == 8 ? at + 0.5f : at);
            const float q = s.snap(62.0f + 4.0f * (float)kTone[shape][i], ch.mask());
            s.put(part, beat + at, 0.42f, q, vel * (i & 1 ? 0.95f : 0.8f)); s.put(part, beat + at, 0.42f, q + 12.0f, vel * 0.85f);
        }
}
// A riff for the brass: one bar of question, one of answer, the same rhythm all through.
void riff(Score& s, int part, float beat, const Changes& c, int bars, float vel, uint32_t seed, float at0) {
    Rng r(seed);
    std::vector<float> where; std::vector<int> step;
    for (float x = r.chance(0.5f) ? 0.0f : 0.5f; x < 6.0f; x += r.chance(0.55f) ? 0.5f : r.chance(0.5f) ? 1.0f : 1.5f) { where.push_back(x); step.push_back(r.from(-2, 2)); }
    for (int b = 0; b < bars; b += 2) {
        float q = at0;
        for (size_t i = 0; i < where.size(); ++i) {
            const float at = s.barBeat(b) + where[i];
            const Chord& ch = c.at(at);
            q = where[i] == std::floor(where[i]) ? s.snap(q + (float)step[i], ch.mask()) : s.move(q, s.scale(ch), step[i] == 0 ? 1 : step[i]);
            q = clampf(q, at0 - 8.0f, at0 + 8.0f);
            const float l = i + 1 < where.size() ? where[i + 1] - where[i] : 1.2f;
            s.put(part, beat + at, 0.8f * l, q, vel);
        }
    }
}
}

void planSalsa(Piece& p, Rng& r) {
    static const int kKeys[] = { 0, 2, 5, 7, 9, 10 };
    p.key = r.pick(kKeys);
    p.minor = r.chance(0.65f);
    p.form = r.below(256);
    p.tempo = std::floor(r.in(172, 212));
    p.room = 0.5f; p.air = 1.4f; p.tail = 0.8f;
    static const char* const kSolo[4] = { "solo: piano", "solo: trumpet", "solo: congas", "solo: flute" };
    const int one = r.below(4), two = (one + r.from(1, 3)) % 4;
    lay(p, { { "intro", 8 }, { "theme", 16 }, { "chorus", 16 }, { kSolo[one], r.chance(0.5f) ? 16 : 24 }, { "bridge", 16 }, { "theme", 16 },
             { kSolo[two], 16 }, { "chorus", r.chance(0.5f) ? 16 : 24 }, { "ending", 4 } });
}
void writeSalsa(Piece& p) {
    Score s(p, 0x5A15u);
    const int bass = s.add(Ins::FingerBass, 0.90f, 0.0f, 0.06f), piano = s.add(Ins::Piano, 0.56f, -0.30f, 0.16f), horns = s.add(Ins::Horns, 0.78f, 0.25f, 0.24f);
    const int bones = s.add(Ins::Bone, 0.50f, 0.40f, 0.22f), choir = s.add(Ins::Choir, 0.66f, -0.05f, 0.25f);
    const bool woman = s.r.chance(0.4f);
    const int lead = s.add(woman ? Ins::VoiceF : Ins::VoiceM, 0.82f, 0.0f, 0.22f), horn = s.add(Ins::Trumpet, 0.70f, 0.2f, 0.26f), flute = s.add(Ins::Flute, 0.80f, 0.15f, 0.28f);
    const int i = p.form & 3, j = p.form >> 2 & 3, shape = (p.form >> 4 & 15) % 3;
    const Changes verse = changes(p.minor ? kVerseM[i] : kVerseD[i], p.key, 4), call = changes(p.minor ? kCallM[j] : kCallD[j], p.key, 4);
    Manner sing; sing.lo = woman ? 60.0f : 52.0f; sing.hi = woman ? 76.0f : 68.0f; sing.busy = s.r.in(0.5f, 0.65f); sing.late = 0.7f;
    Manner crowd = sing; crowd.lo = 57; crowd.hi = 71; crowd.busy = 0.55f;
    const Tune tune = s.tune(verse, 8, sing), answer = s.tune(call, 4, crowd);
    const uint32_t mambo = p.seed * 31u + 7u;
    for (const Section& q : p.sections) {
        const float beat = s.barBeat(q.bar);
        const std::string name = q.name;
        const bool loud = name != "theme" && name != "intro";
        const Changes& c = name == "theme" ? verse : call;
        if (name != "ending") {
            salsaDrums(s, beat, q.bars, loud);
            montuno(s, piano, beat, c, q.bars, loud ? 0.80f : 0.66f, shape);
            if (name == "intro") tumbao(s, bass, beat + s.barBeat(4), c, q.bars - 4, 0.8f); else tumbao(s, bass, beat, c, q.bars, 0.85f);
        }
        if (name == "intro") riff(s, horns, beat + s.barBeat(4), c, 4, 0.8f, mambo, 69);
        else if (name == "theme") {
            for (int b = 0; b < q.bars; b += 8) s.play(tune, lead, beat + s.barBeat(b), 0.95f, 0.0f, 0.95f, -1);
            for (int b = 3; b < q.bars; b += 4) { const float at = s.barBeat(b) + 1.5f; for (float k : { 64.0f, 69.0f }) s.put(horns, beat + at, 0.4f, s.snap(k, c.at(at).mask()), 0.6f); s.put(horns, beat + at + 1.0f, 0.8f, s.snap(71, c.at(at + 1.0f).mask()), 0.65f); }
        } else if (name == "chorus") {
            // The crowd sings, the singer makes something up in the gaps.
            for (int b = 0; b < q.bars; b += 4) {
                for (const Note& n : answer.notes) if (n.beat < 8.0f) { s.put(choir, beat + s.barBeat(b) + n.beat, 0.9f * n.len, n.pitch, 0.85f, n.len > 1 ? VowelA : VowelE); s.put(choir, beat + s.barBeat(b) + n.beat, 0.9f * n.len, s.snap(n.pitch + 3.6f, c.at(n.beat).mask()), 0.7f, n.len > 1 ? VowelA : VowelE); }
                Changes gap = call;
                s.solo(lead, beat + s.barBeat(b + 2), gap, 2, sing, 0.35f, 0.5f, 0.85f, -1);
            }
            if (q.bar > p.bars() / 2) riff(s, horns, beat, c, q.bars, 0.62f, mambo + 1, 71);
        } else if (name == "bridge") {
            riff(s, horns, beat, c, q.bars, 0.92f, mambo + 2, 72);
            riff(s, bones, beat, c, q.bars, 0.85f, mambo + 3, 55);
        } else if (name == "ending") {
            // Everybody together, and out.
            static const float kHits[] = { 0, 1.5f, 3.0f, 4.0f, 5.5f, 7.0f, 8.0f };
            for (float at : kHits) {
                const Chord& ch = at >= 7.0f ? verse.list[0].c : call.at(at);
                const float l = at == 8.0f ? 7.0f : 0.5f;
                for (float k : { 62.0f, 66.0f, 71.0f }) { s.put(horns, beat + at, l, s.snap(k, ch.mask()), 0.85f); s.put(piano, beat + at, l, s.snap(k - 6.0f, ch.mask()), 0.8f); }
                s.put(bass, beat + at, l, s.snap(38, 1 << ch.root), 0.95f);
                s.hit(Drum::TimbaleHigh, beat + at, 0.8f); s.hit(Drum::KickDry, beat + at, 0.8f); s.hit(at == 8.0f ? Drum::Crash : Drum::Campana, beat + at, 0.6f);
            }
        } else {
            Manner high; high.lo = 65; high.hi = 86; high.leap = 0.25f;
            if (name == "solo: piano") for (int oct = 0; oct < 2; ++oct) { const Rng keep = s.r; s.solo(piano, beat, c, q.bars, high, 0.4f, 0.9f, oct ? 0.7f : 0.9f); if (!oct) { s.r = keep; high.lo -= 12; high.hi -= 12; } }
            else if (name == "solo: trumpet") { high.lo = 62; high.hi = 82; s.solo(horn, beat, c, q.bars, high, 0.3f, 0.95f, 0.95f); }
            else if (name == "solo: flute") { high.lo = 72; high.hi = 93; s.solo(flute, beat, c, q.bars, high, 0.4f, 0.95f, 0.95f); }
            else for (int k = 0; k < q.bars * 8; ++k) {
                const float heat = (float)k / (float)(q.bars * 8);
                if (s.r.chance(0.45f + 0.35f * heat)) s.hit(s.r.chance(0.3f) ? Drum::CongaSlap : s.r.chance(0.6f) ? Drum::Conga : Drum::Tumba, beat + 0.5f * (float)k, 0.6f + 0.4f * s.r.unit());
                if (s.r.chance(0.35f * heat)) s.hit(Drum::Conga, beat + 0.5f * (float)k + 0.25f, 0.6f);
            }
            if (q.bars > 16) riff(s, horns, beat + s.barBeat(q.bars - 8), c, 8, 0.55f, mambo + 1, 67);
        }
    }
    s.finish();
}
void bedSalsa(Score& s, int bars) {
    const Changes c = changes(s.p.minor ? "1m 4m 57 4m" : "1 4 57 4", s.p.key, 4);
    const int bass = s.add(Ins::FingerBass, 1.0f), piano = s.add(Ins::Piano, 0.6f, -0.3f);
    salsaDrums(s, 0, bars, false);
    tumbao(s, bass, 0, c, bars, 0.75f);
    montuno(s, piano, 0, c, bars, 0.6f, 1);
}

} // namespace cityradio
} // namespace pm
