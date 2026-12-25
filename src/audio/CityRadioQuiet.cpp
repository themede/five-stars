// CityRadioQuiet.cpp - two composers who do not own a drum: chamber music for four or
// five, in a form that comes back to where it began, and slow music for late trains.
#include "CityRadioScore.h"
#include <algorithm>

namespace pm {
namespace cityradio {
namespace {
const char* const kThemeD[] = { "1 4 57 1 6m 2m 57 1", "1 6m 4 5 1 2m 1/57 1", "1 5 6m 3m 4 1 2m/57 1", "1/4 1/5 1/6m 2m/5 1/17 4/2m 1/57 1", "1 3m 4 1 2m 6m 57 1" };
const char* const kThemeM[] = { "1m 5 1m 4m 1m 2h/57 1m/57 1m", "1m 4m b7 b3 b6 4m 57 1m", "1m b6 4m 57 1m b6 2h/57 1m", "1m/5 1m 4m/1m 5 b3/b7 b6 4m/57 1m" };
const char* const kTrioD[] = { "4 1 57 1 4 1 27 5", "6m 3m 6m 37 6m 2m 27 57", "4 4 1 1 2m 57 6m 57", "1m b6 b3 b7 4m 1m 27 57" };
const char* const kTrioM[] = { "b3 b7 b3 b6 b3 b7 5 57", "b6 b3 4m 1m b6 b3 27 57", "b3 b3 b7 b7 4m 1m 5 57", "4m b7 b3 b6 2h 5 1m 57" };

struct Seats { int first, second, tenor, low, guest; float lift = 0.0f; };      // lift: when a viola has to play the bass

// The three below the tune. How: 0 held, 1 murmuring eighths, 2 broken chords, 3 after the beat, 4 plucked.
void below(Score& s, const Seats& a, float beat, const Changes& c, int bars, int how, float vel) {
    std::vector<float> hand;
    const float m = (float)s.p.meter;
    for (int b = 0; b < bars; ++b) {
        const float bar = s.barBeat(b);
        // The cello: the root where the chord begins, a step or a fifth on the way out of the bar.
        const auto low = [&](float at, float len, float q, float v) { s.put(a.low, at, len, a.lift > 0.0f && q < 48.0f ? q + 12.0f : q, v); };
        for (float at = bar; at < bar + m - 0.1f;) {
            float start = 0;
            const Change& k = c.change(at, &start);
            const float len = std::fmin(start + k.len, bar + m) - at;
            const float root = s.snap(45.0f + a.lift, 1 << k.c.root);
            if (len >= 3.0f && how != 0) {
                low(beat + at, len - 1.05f, root, vel * 0.95f);
                const float to = s.snap(root, 1 << c.at(start + k.len).root);
                low(beat + at + len - 1.0f, 0.95f, std::fabs(to - root) < 1.0f ? s.snap(root + (a.lift > 0.0f ? 5.0f : -5.0f), k.c.mask()) : s.move(to, s.scale(k.c), to > root ? -1 : 1), vel * 0.8f);
            } else low(beat + at, len * 0.98f, root, vel * 0.95f);
            at += len;
        }
        for (float at = 0; at < m - 0.1f;) {
            const Chord& ch = c.at(bar + at);
            const float len = std::fmin(c.change(bar + at).len, m);
            const std::vector<float> v = s.voicing(ch, 3, 53, 69, hand);
            if (how == 0) { s.put(a.tenor, beat + bar + at, len * 0.98f, v[0], vel * 0.8f); s.put(a.second, beat + bar + at, len * 0.98f, v[2], vel * 0.8f); }
            for (float x = 0; how && x < len - 0.1f; x += 0.5f) {
                const int i = (int)(x * 2.0f + 0.5f);
                const bool on = i % 2 == 0;
                const float t = beat + bar + at + x, soft = vel * (i == 0 ? 0.75f : 0.62f);
                if (how == 1) { s.put(a.tenor, t, 0.48f, v[0], soft); s.put(a.second, t, 0.48f, v[on ? 2 : 1], soft); }
                else if (how == 2) { static const int kTurn[4] = { 0, 2, 1, 2 }; s.put(i & 2 ? a.second : a.tenor, t, 0.55f, v[(size_t)kTurn[i & 3]], soft); }
                else if (how == 3 && on && i > 0) { s.put(a.tenor, t, 0.45f, v[0], soft); s.put(a.second, t, 0.45f, v[1], soft); s.put(a.second, t, 0.45f, v[2], soft); }
                else if (how == 4 && a.guest >= 0) { static const int kPick[6] = { 0, 1, 2, 1, 2, 1 }; s.put(a.guest, t, 0.9f, v[(size_t)kPick[i % 6]] + (i % 6 == 4 ? 12.0f : 0.0f), soft * 1.1f); if (i == 0) s.put(a.tenor, t, len * 0.95f, v[1], vel * 0.5f); }
            }
            at += len;
        }
    }
}
// The tune with more notes in it: every long note walks to the next one.
Tune adorned(Score& s, const Tune& t, const Changes& c) {
    Tune out;
    out.beats = t.beats;
    for (size_t i = 0; i < t.notes.size(); ++i) {
        const Note& n = t.notes[i];
        const float to = i + 1 < t.notes.size() ? t.notes[i + 1].pitch : n.pitch;
        const int cells = (int)(n.len / 0.5f + 0.01f);
        if (cells < 2 || i + 1 == t.notes.size()) { out.notes.push_back(n); continue; }
        float q = n.pitch;
        for (int k = 0; k < cells; ++k) {
            Note o = n;
            o.beat = n.beat + 0.5f * (float)k; o.len = 0.48f; o.pitch = q;
            if (k) o.vel *= 0.86f;
            out.notes.push_back(o);
            const int mask = s.scale(c.at(o.beat + 0.5f));
            q = k % 2 == 0 && k + 2 < cells ? s.move(n.pitch, mask, s.r.chance(0.5f) ? 1 : -1) : k + 2 >= cells ? s.move(to, mask, to > q ? -1 : 1) : n.pitch;
        }
    }
    return out;
}
}

void planChamber(Piece& p, Rng& r) {
    static const int kKeys[] = { 0, 2, 4, 5, 7, 9, 10, 3 };
    p.key = r.pick(kKeys);
    p.minor = r.chance(0.4f);
    p.form = r.below(4096);
    p.meter = r.chance(0.4f) ? 3 : 4;
    p.tempo = std::floor(p.meter == 3 ? r.in(92, 138) : r.in(72, 118));
    p.slowing = 0.8f; p.room = 0.85f; p.air = 0.4f; p.tail = 1.2f;
    const bool brisk = p.tempo * 4.0f / (float)p.meter > 118.0f;
    lay(p, { { "intro", 4 }, { "theme", 16 }, { "solo: cello", brisk ? 16 : 8 }, { "bridge", 16 }, { "solo: violin", brisk ? 16 : 8 }, { "theme", 8 }, { "ending", 4 } });
}
void writeChamber(Piece& p) {
    Score s(p, 0xCA11u);
    const int f = p.form, guest = f >> 4 & 3;
    Seats a;
    a.first = s.add(guest == 2 ? Ins::Flute : Ins::Violin, 0.85f, -0.35f, 0.32f);
    a.second = s.add(Ins::Violin, 0.52f, -0.12f, 0.32f);
    a.tenor = s.add(Ins::Violin, 0.52f, 0.18f, 0.32f);
    a.low = s.add(Ins::Cello, 0.62f, 0.36f, 0.30f);
    a.guest = guest == 1 ? s.add(Ins::Piano, 0.62f, 0.05f, 0.30f) : guest == 3 ? s.add(Ins::Guitar, 0.70f, 0.05f, 0.30f) : -1;
    const Changes A = changes(p.minor ? kThemeM[f & 3] : kThemeD[(f & 7) % 5], p.key, p.meter), B = changes(p.minor ? kTrioM[f >> 6 & 3] : kTrioD[f >> 6 & 3], p.key, p.meter);
    const Changes close = changes(p.minor ? "4m 1m/57 1m 1m" : "4 1/57 1 1", p.key, p.meter);
    Manner sing; sing.lo = 67; sing.hi = 86; sing.busy = s.r.in(0.52f, 0.68f); sing.late = 0.35f; sing.leap = 0.16f;
    const Tune tune = s.tune(A, 8, sing), rich = adorned(s, tune, A);
    Manner calm = sing; calm.busy = 0.45f; calm.late = 0.25f;
    const Tune trio = s.tune(B, 8, calm);
    const int way = s.r.from(1, 3), other = way % 3 + 1;
    const bool plucks = a.guest >= 0;
    for (const Section& q : p.sections) {
        const float beat = s.barBeat(q.bar);
        const std::string name = q.name;
        if (name == "intro") {
            below(s, a, beat, A, 4, plucks ? 4 : 0, 0.62f);
            // Somebody hums the first two bars before anybody else is ready.
            for (const Note& n : tune.notes) if (n.beat < s.barBeat(2)) s.put(a.second, beat + s.barBeat(2) + n.beat, n.len, n.pitch - 12.0f, 0.55f);
        } else if (name == "theme") for (int b = 0; b < q.bars; b += 8) {
            const float at = beat + s.barBeat(b);
            below(s, a, at, A, 8, b ? way : plucks && q.bar < 8 ? 4 : way, b ? 0.72f : 0.62f);
            s.play(b || q.bar > 20 ? rich : tune, a.first, at, b ? 0.88f : 0.78f);
        } else if (name == "solo: cello") for (int b = 0; b < q.bars; b += 8) {
            // The tune goes down to the cello; the violin has a line of its own over it.
            const float at = beat + s.barBeat(b);
            Seats up = a; up.low = a.tenor; up.tenor = a.second; up.lift = 9.0f;
            below(s, up, at, A, 8, other == 2 ? 1 : other, 0.55f);
            s.play(tune, a.low, at, 0.98f, -24.0f);
            for (int k = 0; k < 8; k += 2) { const float x = s.barBeat(k) + 1.0f; float n = s.snap(77.0f + 2.0f * (float)(k & 2), A.at(x).mask()); s.put(a.first, at + x, (float)p.meter - 1.2f, n, 0.5f); n = s.move(n, s.scale(A.at(s.barBeat(k + 1))), -1); s.put(a.first, at + s.barBeat(k + 1), (float)p.meter - 0.8f, s.snap(n, A.at(s.barBeat(k + 1)).mask()), 0.5f); }
        } else if (name == "bridge") for (int b = 0; b < q.bars; b += 8) {
            const float at = beat + s.barBeat(b);
            below(s, a, at, B, 8, plucks && b ? 4 : b ? 1 : 0, 0.60f + 0.012f * (float)b);
            s.play(trio, a.first, at, 0.75f + 0.012f * (float)b);
            if (b) s.under(trio, B, a.second, at, 0.62f, 4);
        } else if (name == "ending") {
            below(s, a, beat, close, 2, 1, 0.66f);
            for (const Note& n : tune.notes) if (n.beat >= tune.beats - s.barBeat(2)) s.put(a.first, beat + n.beat - tune.beats + s.barBeat(2), n.len, s.snap(n.pitch, close.at(n.beat - tune.beats + s.barBeat(2)).mask()), 0.72f);
            const Chord& home = close.list.back().c;
            const float last = beat + s.barBeat(2), len = s.barBeat(2) - 0.2f;
            std::vector<float> h;
            const std::vector<float> v = s.voicing(home, 3, 55, 72, h);
            s.put(a.low, last, len, s.snap(43, 1 << p.key), 0.75f); s.put(a.tenor, last, len, v[0], 0.65f); s.put(a.second, last, len, v[1], 0.65f); s.put(a.second, last, len, v[2], 0.6f);
            s.put(a.first, last, len, s.snap(79, 1 << p.key), 0.70f);
            if (plucks) for (int i = 0; i < 5; ++i) s.put(a.guest, last + 0.25f * (float)i, len, s.snap(48.0f + 6.0f * (float)i, home.mask()), 0.6f);
        } else {
            below(s, a, beat, A, q.bars, other, 0.66f);
            Manner m; m.lo = 67; m.hi = 91; m.leap = 0.2f;
            for (int b = 0; b < q.bars; b += 8) { if (b == 0) s.play(rich, a.first, beat, 0.88f); else s.solo(a.first, beat + s.barBeat(b), A, 8, m, 0.4f, 0.8f, 0.92f); }
        }
    }
    s.finish();
}
void bedChamber(Score& s, int bars) {
    const Changes c = changes(s.p.minor ? kThemeM[1] : kThemeD[2], s.p.key, s.p.meter);
    Seats a;
    a.first = -1; a.second = s.add(Ins::Violin, 0.5f, -0.2f, 0.3f); a.tenor = s.add(Ins::Violin, 0.5f, 0.2f, 0.3f); a.low = s.add(Ins::Cello, 0.7f, 0.3f, 0.3f); a.guest = s.add(Ins::Guitar, 0.6f, 0.0f, 0.3f);
    below(s, a, 0, c, bars, 4, 0.6f);
}

// ===================================== ambient ===========================================
namespace {
const char* const kAirM[] = { "1m9 1m9 b6M7 b6M7 4m9 4m9 b7 b7", "1m9 1m9 4m9 4m9 b3M7 b3M7 b7 b7", "4m9 4m9 1m9 1m9 b6M7 b6M7 1m9 1m9" };
const char* const kAirD[] = { "1M9 1M9 4M9 4M9 6m9 6m9 4M9 4M9", "4M9 4M9 1M9 1M9 2m9 2m9 5s 5s", "1M9 1M9 3m7 3m7 4M9 4M9 1M9 1M9" };
// A sound and its echoes down the platform.
void drop(Score& s, int part, float beat, float len, float pitch, float vel, float gap, int times) {
    for (int i = 0; i <= times; ++i) { s.put(part, beat + gap * (float)i, len, pitch, vel); vel *= 0.58f; }
}
void clouds(Score& s, int pad, int low, float beat, const Changes& c, int bars, float vel, std::vector<float>& hand, float from = 0.0f) {
    const float end = s.barBeat(bars);
    for (float at = 0; at < end; at += 8.0f) {
        const Chord& ch = c.at(from + at);
        const float len = std::fmin(8.6f, end - at + 0.5f);
        for (float q : s.voicing(ch, 4, 55, 76, hand)) s.put(pad, beat + at, len, q, vel * s.r.in(0.85f, 1.0f));
        const float root = s.snap(38, 1 << ch.root);
        s.put(low, beat + at, len, root, vel); 
        s.put(low, beat + at, len, s.snap(45, 1 << s.p.key), vel * 1.1f);      // the floor stays where it is
    }
}
}
void planAmbient(Piece& p, Rng& r) {
    p.key = r.below(12);
    p.minor = r.chance(0.5f);
    p.form = r.below(4096);
    p.tempo = std::floor(r.in(54, 68));
    p.room = 1.0f; p.air = 0.2f; p.slowing = 0.3f; p.tail = 4.0f;
    lay(p, { { "intro", 8 }, { "theme", 16 }, { r.chance(0.5f) ? "solo: flute" : "solo: guitar", r.chance(0.5f) ? 8 : 16 }, { "bridge", 8 }, { "theme", 8 }, { "ending", 6 } });
}
void writeAmbient(Piece& p) {
    Score s(p, 0xA1Bu);
    const int f = p.form;
    const int pad = s.add(Ins::Pad, 0.95f, -0.15f, 0.40f), low = s.add(Ins::Pad, 0.85f, 0.15f, 0.20f), bell = s.add(f & 1 ? Ins::Bell : Ins::Vibes, 0.55f, 0.35f, 0.55f);
    const int keys = s.add(f & 2 ? Ins::Piano : Ins::Rhodes, 0.70f, -0.25f, 0.50f), choir = s.add(Ins::Choir, 0.42f, 0.0f, 0.55f), bow = s.add(Ins::Cello, 0.45f, 0.3f, 0.50f);
    const std::string by = p.sections[2].name;
    const int solo = s.add(by == "solo: flute" ? Ins::Flute : Ins::Guitar, by == "solo: flute" ? 0.60f : 0.85f, -0.1f, 0.55f);
    const Changes c = changes(p.minor ? kAirM[(f >> 2 & 3) % 3] : kAirD[(f >> 2 & 3) % 3], p.key, 4), far_ = changes(p.minor ? "b6M7 b6M7 b3M7 b3M7 4m9 4m9 5s 5s" : "6m9 6m9 3m7 3m7 4M9 4M9 5s 5s", p.key, 4);
    const int five = p.minor ? (1 | 1 << 3 | 1 << 5 | 1 << 7 | 1 << 10) : (1 | 1 << 2 | 1 << 4 | 1 << 7 | 1 << 9);
    const int mask = ((five << p.key) | (five >> (12 - p.key))) & 0xFFF;          // five notes that cannot quarrel
    Manner m; m.lo = 65; m.hi = 84; m.busy = 0.26f; m.late = 0.3f; m.leap = 0.35f;
    const Tune tune = s.tune(c, 8, m);
    const float gap = f & 16 ? 0.75f : 1.5f;
    std::vector<float> hand;
    for (const Section& q : p.sections) {
        const float beat = s.barBeat(q.bar);
        const std::string name = q.name;
        const Changes& h = name == "bridge" ? far_ : c;
        clouds(s, pad, low, beat, h, q.bars, name == "intro" ? 0.72f : name == "ending" ? 0.62f : 0.82f, hand);
        const int drops = name == "bridge" ? q.bars : q.bars * 3 / 4;
        for (int i = 0; i < drops; ++i) {
            const float at = 0.5f * (float)s.r.below(q.bars * 8 - 4);
            if (at > s.barBeat(q.bars) - 3.0f && name == "ending") continue;
            drop(s, bell, beat + at, 2.0f, s.snap(s.r.in(70, 92), mask & h.at(at).mask() ? mask & h.at(at).mask() : h.at(at).mask()), s.r.in(0.35f, 0.65f), gap, 3);
        }
        if (name == "theme") for (int b = 0; b < q.bars; b += 8) {
            for (const Note& n : tune.notes) drop(s, keys, beat + s.barBeat(b) + n.beat, n.len + 1.0f, n.pitch - (b ? 12.0f : 0.0f), n.vel * 0.85f, gap, 1);
            if (b) for (int k = 0; k < 8; k += 2) s.put(choir, beat + s.barBeat(b + k) + 1.0f, 6.0f, s.snap(67, c.at(s.barBeat(k) + 1.0f).mask()), 0.5f, VowelU);
        } else if (name == "bridge") {
            for (int k = 0; k < q.bars; k += 2) { const float x = s.barBeat(k); s.put(bow, beat + x, 7.6f, s.snap(55.0f + (float)(k & 4), h.at(x).mask()), 0.7f); s.put(choir, beat + x + 2.0f, 5.5f, s.snap(70, h.at(x).mask()), 0.5f, k & 2 ? VowelO : VowelA); }
        } else if (name == by) {
            Manner air; air.lo = by == "solo: flute" ? 70.0f : 57.0f; air.hi = air.lo + 19; air.grid = 1.0f; air.leap = 0.35f;
            for (int b = 0; b < q.bars; b += 4) s.solo(solo, beat + s.barBeat(b), c, 3, air, 0.0f, 0.25f, 0.8f);
            for (float x = 0; by == "solo: guitar" && x < s.barBeat(q.bars); x += 1.0f) s.put(solo, beat + x, 3.0f, s.snap(48.0f + 5.0f * (float)((int)x % 4), c.at(x).mask()), 0.5f);
        }
    }
    s.finish();
}
void bedAmbient(Score& s, int bars) {
    const Changes c = changes(s.p.minor ? kAirM[0] : kAirD[0], s.p.key, 4);
    const int pad = s.add(Ins::Pad, 0.8f, 0.0f, 0.4f), low = s.add(Ins::Pad, 0.6f, 0.0f, 0.2f), bell = s.add(Ins::Bell, 0.5f, 0.3f, 0.5f);
    std::vector<float> hand;
    clouds(s, pad, low, 0, c, bars, 0.75f, hand);
    for (int b = 0; b < bars; ++b) drop(s, bell, s.barBeat(b) + 1.0f, 2.0f, s.snap(s.r.in(72, 86), c.at(s.barBeat(b) + 1.0f).mask()), 0.5f, 0.75f, 2);
}

} // namespace cityradio
} // namespace pm
