// CityVoicesMusic.cpp - whoever plays in the street, the carousel's organ and the
// church clock. The tunes are made up as they go, by CityTune, in a real scale with
// a real form: a listener forgives a plain melody but not one that wanders.
#include "CityVoicesKit.h"

namespace pm {
namespace {

struct ScaleSteps { int count; int8_t step[7]; };
constexpr ScaleSteps kScale[(int)CityScale::Count] = {
    { 7, { 0, 2, 4, 5, 7, 9, 11 } }, { 5, { 0, 2, 4, 7, 9, 0, 0 } }, { 6, { 0, 3, 5, 6, 7, 10, 0 } },
    { 7, { 0, 2, 3, 5, 7, 9, 10 } }, { 7, { 0, 2, 3, 5, 7, 8, 11 } }, { 7, { 0, 2, 4, 5, 7, 9, 10 } } };

// Bars, in quarters of a beat; zero ends one. The last of each is the closing bar.
constexpr uint8_t kFour[8][8] = { { 4, 4, 4, 4 }, { 6, 2, 4, 4 }, { 4, 2, 2, 8 }, { 2, 2, 4, 2, 2, 4 }, { 3, 3, 2, 4, 4 }, { 2, 2, 2, 2, 8 }, { 8, 2, 2, 4 }, { 12, 4 } };
constexpr uint8_t kThree[6][8] = { { 4, 4, 4 }, { 6, 2, 4 }, { 8, 4 }, { 2, 2, 4, 4 }, { 4, 2, 2, 4 }, { 8, 4 } };
// The chord under each bar, as scale steps: home, away, further away, home.
constexpr uint8_t kChords[2][4] = { { 0, 3, 4, 0 }, { 3, 0, 1, 4 } };

uint32_t roll(uint32_t& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
int below(uint32_t& s, int n) { return (int)((roll(s) >> 4) % (uint32_t)n); }

} // namespace

int CityTune::step(int degree) const {
    const ScaleSteps& s = kScale[(int)m_scale];
    const int octave = (degree >= 0 ? degree : degree - s.count + 1) / s.count;
    return m_root + 12 * octave + s.step[degree - octave * s.count];
}
bool CityTune::holds(int midi) const {
    const ScaleSteps& s = kScale[(int)m_scale];
    const int k = ((midi - m_root) % 12 + 12) % 12;
    for (int i = 0; i < s.count; ++i) if (s.step[i] == k) return true;
    return false;
}

int CityTune::writeBar(int line, int from, bool close, int chord) {
    const int size = kScale[(int)m_scale].count;
    const uint8_t* beat = m_beats == 3 ? kThree[close ? 5 : below(m_rng, 5)] : kFour[close ? 7 : below(m_rng, 7)];
    int at = from, quarter = 0;
    int heading = below(m_rng, 2) ? 1 : -1;
    for (int i = 0; i < 8 && beat[i]; ++i) {
        // Mostly the next step, sometimes a leap, and a leap is answered by a step back.
        const int leap = below(m_rng, 5);
        int to = at + (leap == 0 ? 3 * heading : leap == 1 ? 0 : heading);
        if (leap == 0) heading = -heading;
        if (size == 7 && quarter % 8 == 0)                     // a strong beat sits in the chord
            while (((to - chord) % 7 + 7) % 7 % 2 != 0 || ((to - chord) % 7 + 7) % 7 == 6) to += heading;
        while (step(to) > m_high) { heading = -1; to -= size; }  // off the instrument: the same note an octave in
        while (step(to) < m_low)  { heading = 1;  to += size; }
        if (below(m_rng, 4) == 0) heading = -heading;
        if (close && i == 0) {
            to = 0;                                            // home, in whichever octave is nearer
            if (at > size / 2 && step(size) <= m_high) to = size;
        }
        const bool rest = close && beat[i + 1] == 0;
        int& n = m_count[line];
        if (n < kMost) m_line[line][n++] = { (int8_t)to, beat[i], (uint8_t)(rest ? 0 : quarter == 0 ? 255 : quarter % 8 == 0 ? 210 : quarter % 4 == 0 ? 180 : 140), (uint8_t)chord };
        quarter += beat[i];
        at = to;
    }
    return at;
}

void CityTune::begin(uint32_t seed, CityScale scale, int root, int low, int high, int beatsPerBar) {
    m_rng = seed * 2246822519u + 77u;
    if (!m_rng) m_rng = 5;
    roll(m_rng);
    m_scale = scale; m_root = root; m_low = low; m_high = high;
    m_beats = beatsPerBar == 3 ? 3 : 4;
    m_section = m_at = m_round = m_chord = 0;
    m_split = false;
    const int size = kScale[(int)scale].count;
    for (int line = 0; line < 2; ++line) {
        m_count[line] = 0;
        int at = line == 0 ? 2 : size;
        const uint32_t motif = m_rng;
        for (int bar = 0; bar < 4; ++bar) {
            // The third bar is the first one's rhythm and turns again, on another chord.
            const uint32_t keep = m_rng;
            if (bar == 2) m_rng = motif;
            at = writeBar(line, at, bar == 3 && line == 0, kChords[line][bar]);
            if (bar == 2) m_rng = keep;
        }
    }
}

CityNote CityTune::next() {
    if (m_split) { m_split = false; return m_owed; }
    const int line = m_section == 2 ? 1 : 0;
    const Slot& s = m_line[line][m_at];
    CityNote note;
    note.midi = s.accent ? step(s.degree) : 0;
    note.beats = 0.25f * (float)s.quarter;
    note.accent = (float)s.accent / 255.0f;
    m_chord = s.chord;
    if (++m_at >= m_count[line]) {
        m_at = 0;
        if (++m_section == 4) { m_section = 0; ++m_round; }
    }
    // From the second time on: a long note is touched by its neighbour on the way.
    if (m_round > 0 && s.accent && s.quarter >= 4 && below(m_rng, 5) == 0) {
        const int by = step(s.degree + 1) <= m_high ? 1 : -1;
        m_owed = { note.midi, note.beats - 0.5f, 0.6f };
        m_split = m_owed.beats > 0.1f;
        if (m_split) { note.midi = step(s.degree + by); note.beats = 0.5f; }
    }
    return note;
}

namespace cityvoice {
namespace {

// Reads a tune off against a clock: which note is on, since when, for how long yet.
struct Player {
    CityTune tune;
    CityNote note;
    float t = 0.0f, len = 0.0f, beat = 0.6f, swing = 0.0f, at = 0.0f;
    // One block on. True when a new note (or a rest) begins.
    bool run(float block) {
        t += block;
        if (t < len) return false;
        t -= len;
        note = tune.next();
        // Swing: what falls on the half of a beat comes late, and what is before it
        // is longer by as much.
        const float from = at, to = at + note.beats;
        len = beat * (lean(to) - lean(from));
        at = to - std::floor(to / 16.0f) * 16.0f;
        return true;
    }
    float lean(float b) const { const float f = b - std::floor(b); return b + swing * (0.5f - std::fabs(f - 0.5f)); }
};

// ---- a saxophone on a corner ----------------------------------------------------
struct Sax final : Synth {
    Rng    rng;
    Player play;
    Phase  reed, shake;
    Pink   pink;
    Filter bore, bell[2];
    Pole   dc;
    float  hz = 220.0f, blow = 0.0f, want = 0.0f, scoop = 0.0f;

    Sax(int, uint32_t seed) : rng(seed) {
        static constexpr int kRoot[4] = { 53, 55, 58, 51 };
        static constexpr CityScale kIn[3] = { CityScale::Blues, CityScale::Dorian, CityScale::MajorFive };
        play.tune.begin(seed, kIn[seed % 3u], kRoot[(seed >> 2) & 3], 49, 75, 4);
        play.beat = 60.0f / rng.in(76.0f, 112.0f);
        play.swing = 0.32f;
    }
    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate, block = (float)n * dt;
        if (play.run(block)) {
            if (play.note.midi) { want = 0.45f + 0.55f * play.note.accent; scoop = rng.chance(0.4f) ? 0.055f : 0.015f; }
            else want = 0.0f;
        }
        if (play.t > play.len - 0.055f) want = 0.0f;           // the tongue between two notes
        shake.step(5.1f * block);
        scoop *= std::exp(-block * 13.0f);
        const float depth = 0.0085f * saturate((play.t - 0.28f) * 3.0f);
        if (play.note.midi) {
            const float to = midiHz((float)play.note.midi) * (1.0f - scoop + depth * shake.sine());
            hz += (to - hz) * (1.0f - std::exp(-block * 70.0f));
        }
        bore.set(std::min(hz * (2.2f + 6.5f * blow), 5200.0f), 0.8f, dt);
        bell[0].set(690.0f, 1.6f, dt); bell[1].set(1480.0f, 2.2f, dt);
        const float up = share(9.0f, dt), down = share(12.0f, dt), low = share(80.0f, dt), inc = hz * dt;
        for (int i = 0; i < n; ++i) {
            blow += (want - blow) * (want > blow ? up : down);
            reed.step(inc);
            const float air = pink.run(rng.white());
            // The reed beats against the mouthpiece: closed for a third of the time, so
            // neither a saw nor a square.
            const float x = blow * (0.65f * sawOf(reed.p, inc) + 0.45f * pulseOf(reed.p, inc, 0.36f) + 0.16f * air);
            const float y = bore.low(x);
            const float z = 0.55f * y + 0.62f * bell[0].band(y) + 0.42f * bell[1].band(y);
            out[i] = 0.46f * (z - dc.low(z, low));
        }
    }
};

// ---- a violin -------------------------------------------------------------------
// The string is a saw; the violin is what the box does to it.
struct Violin final : Synth {
    Rng    rng;
    Player play;
    Phase  string[2], shake;
    Pink   pink;
    Filter box[5], bow;
    float  hz = 440.0f, press = 0.0f, want = 0.0f, second = 0.0f, other = 0.0f;
    Pole   dc;

    Violin(int, uint32_t seed) : rng(seed) {
        static constexpr int kRoot[4] = { 62, 64, 57, 67 };
        static constexpr CityScale kIn[3] = { CityScale::HarmonicMinor, CityScale::Major, CityScale::Mixolydian };
        play.tune.begin(seed ^ 0x51u, kIn[seed % 3u], kRoot[(seed >> 2) & 3], 55, 86, (seed & 16u) ? 3 : 4);
        play.beat = 60.0f / rng.in(66.0f, 104.0f);
    }
    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate, block = (float)n * dt;
        if (play.run(block)) {
            want = play.note.midi ? 0.5f + 0.5f * play.note.accent : 0.0f;
            // Sometimes the open string below sounds along with a long note.
            const int low = play.tune.root() - 12 >= 55 ? play.tune.root() - 12 : play.tune.root();
            const bool twice = play.note.midi && play.note.beats >= 1.9f && rng.chance(0.5f);
            second = twice ? 0.45f : 0.0f;
            if (twice) other = midiHz((float)low);
        }
        if (play.t > play.len - 0.03f) want *= 0.8f;           // the bow turns round
        shake.step(5.9f * block);
        if (play.note.midi) {
            const float to = midiHz((float)play.note.midi) * (1.0f + 0.0065f * saturate((play.t - 0.16f) * 4.0f) * shake.sine());
            hz += (to - hz) * (1.0f - std::exp(-block * 45.0f));
        }
        static constexpr float kBox[5] = { 282.0f, 455.0f, 560.0f, 1150.0f, 2850.0f }, kSharp[5] = { 5.0f, 5.0f, 4.0f, 2.0f, 1.8f };
        for (int k = 0; k < 5; ++k) box[k].set(kBox[k], kSharp[k], dt);
        bow.set(3600.0f, 0.8f, dt);
        const float slow = share(5.0f, dt), low = share(120.0f, dt), a = hz * dt, b = std::max(other, 20.0f) * dt;
        float two = second * press;
        for (int i = 0; i < n; ++i) {
            press += (want - press) * slow;
            string[0].step(a); string[1].step(b);
            const float w = rng.white();
            const float x = press * (sawOf(string[0].p, a) + 0.05f * bow.band(w) * (1.0f + string[0].p)) + two * sawOf(string[1].p, b);
            const float y = 0.20f * x + 0.34f * box[0].band(x) + 0.36f * box[1].band(x) + 0.26f * box[2].band(x) + 0.26f * box[3].band(x) + 0.30f * box[4].band(x);
            out[i] = 0.33f * (y - dc.low(y, low));
        }
    }
};

// ---- buckets --------------------------------------------------------------------
// Three upturned tubs, a pan and a pair of sticks. The pattern is a bar of sixteen kept
// for four, with the fourth broken up.
struct Buckets final : Synth {
    struct Drum { Mode a, b; Blow blow; } drum[4];
    Rng     rng;
    Swell   stick;
    Filter  snap;
    uint8_t beat[4][16];
    float   step = 0.1f, left = 0.05f, tune;
    int     at = 0, bar = 0;

    Buckets(int, uint32_t seed) : rng(seed) {
        step = 60.0f / rng.in(98.0f, 124.0f) / 4.0f;
        tune = rng.in(0.92f, 1.1f);
        write();
    }
    void write() {
        for (int i = 0; i < 16; ++i) {
            beat[0][i] = (uint8_t)(i == 0 || i == 10 ? 230 : i % 4 == 3 && rng.chance(0.35f) ? 170 : 0);      // the big tub
            beat[1][i] = (uint8_t)(i == 4 || i == 12 ? 240 : rng.chance(0.22f) ? 90 : 0);                     // the hard one
            beat[2][i] = (uint8_t)(rng.chance(0.30f) ? 130 : 0);                                             // the small one
            beat[3][i] = (uint8_t)(i % 2 == 0 ? (i % 4 == 0 ? 120 : 80) : rng.chance(0.4f) ? 50 : 0);         // the pan
        }
    }
    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate;
        static constexpr float kA[4] = { 88.0f, 205.0f, 318.0f, 1240.0f }, kB[4] = { 151.0f, 560.0f, 745.0f, 3170.0f },
                               kRing[4] = { 0.22f, 0.10f, 0.12f, 0.16f }, kLoud[4] = { 0.55f, 0.75f, 0.60f, 0.30f };
        for (int k = 0; k < 4; ++k) { drum[k].a.set(kA[k] * tune, kRing[k], dt); drum[k].b.set(kB[k] * tune, 0.6f * kRing[k], dt); }
        snap.set(2300.0f, 0.8f, dt);
        const float soft = share(1300.0f, dt), up = share(1500.0f, dt), down = share(38.0f, dt);
        for (int i = 0; i < n; ++i) {
            if ((left -= dt) <= 0.0f) {
                const bool fill = bar == 3 && at >= 8;
                for (int k = 0; k < 4; ++k) {
                    float p = (float)beat[k][at] / 255.0f;
                    if (fill && k < 3) p = (at + bar) % 3 == k || rng.chance(0.25f) ? rng.in(0.4f, 0.9f) : 0.0f;
                    if (p <= 0.0f) continue;
                    p *= rng.in(0.82f, 1.0f);
                    drum[k].blow.hit(p);
                    if (k == 1) stick.hit(p);
                }
                left += step * (at % 2 ? 0.94f : 1.06f) * rng.in(0.985f, 1.015f);
                if (++at == 16) { at = 0; if (++bar == 4) { bar = 0; if (rng.chance(0.5f)) write(); } }
            }
            float s = 0.26f * stick.run(up, down) * snap.band(rng.white());
            for (int k = 0; k < 4; ++k) { const float b = drum[k].blow.run(soft); s += kLoud[k] * (drum[k].a.run(b) + 0.45f * drum[k].b.run(b)); }
            out[i] = 0.62f * s;
        }
    }
};

// ---- the carousel's organ -------------------------------------------------------
// A waltz off a punched card: two ranks of pipes on the tune, oom on the bass, pah pah
// on the chord, a drum and a triangle worked by the same card. `effort` is how fast the
// ride turns; the bellows are on the same shaft, so it runs down with it.
struct Organ final : Synth {
    Rng    rng;
    Player play;
    Phase  flute[2], bass, reed[3], shake;
    float  lead = 0.0f, oom = 0.0f, pah = 0.0f, hzLead = 440.0f, hzBass = 110.0f, hzChord[3] = { 220, 277, 330 };
    float  wantLead = 0.0f, wantOom = 0.0f, wantPah = 0.0f, beatAt = 0.0f;
    int    beat = 2;
    Blow   tap, ting;
    Swell  snare;
    Mode   drum, triangle;
    Filter box, wire;
    float  power = 0.0f;

    Organ(int, uint32_t seed) : rng(seed) {
        play.tune.begin(seed, CityScale::Major, 72 + (int)(seed % 3u) * 2 - 2, 69, 91, 3);
        play.beat = 60.0f / 168.0f;
        beatAt = play.beat;
    }
    void render(float* out, int n, const CityDrive& d) override {
        const float turn = 0.35f + 0.65f * d.effort, dt = d.pitch * turn / (float)kCityRate, block = (float)n * dt;
        if (play.run(block)) { if (play.note.midi) hzLead = midiHz((float)play.note.midi); wantLead = play.note.midi ? 1.0f : 0.0f; }
        else if (play.t > play.len - 0.035f) wantLead = 0.0f;
        beatAt += block;
        if (beatAt >= play.beat) {
            beatAt -= play.beat;
            beat = (beat + 1) % 3;
            const int c = play.tune.chord();
            if (beat == 0) { hzBass = midiHz((float)(play.tune.step(c) - 24)); wantOom = 1.0f; tap.hit(0.8f); }
            else {
                for (int k = 0; k < 3; ++k) hzChord[k] = midiHz((float)(play.tune.step(c + 2 * k) - 12));
                wantPah = 1.0f; snare.hit(0.5f);
                if (beat == 2 && rng.chance(0.4f)) ting.hit(0.5f);
            }
        } else if (beatAt > 0.6f * play.beat) wantOom = wantPah = 0.0f;
        shake.step(6.1f * block);
        const float wave = 1.0f + 0.004f * shake.sine();
        box.set(2400.0f, 0.7f, dt); wire.set(4200.0f, 0.8f, dt);
        drum.set(104.0f, 0.12f, dt); triangle.set(4380.0f, 0.8f, dt);
        const float valve = share(26.0f, dt), soft = share(900.0f, dt), up = share(700.0f, dt), down = share(12.0f, dt), fill = share(3.0f, dt);
        const float on = saturate(d.effort * 2.5f);
        const float l0 = hzLead * wave * dt, l1 = 2.004f * hzLead * wave * dt, b0 = hzBass * dt;
        for (int i = 0; i < n; ++i) {
            power += (on - power) * fill;
            lead += (wantLead - lead) * valve; oom += (wantOom - oom) * valve; pah += (wantPah - pah) * valve;
            flute[0].step(l0); flute[1].step(l1); bass.step(b0);
            float chord = 0.0f;
            for (int k = 0; k < 3; ++k) { const float inc = hzChord[k] * dt; reed[k].step(inc); chord += pulseOf(reed[k].p, inc, 0.5f); }
            const float f = flute[0].sine(), g = flute[1].sine();
            const float pipes = lead * (0.60f * f + 0.16f * f * f * f + 0.34f * g + 0.10f * pulseOf(flute[0].p, l0, 0.5f))
                              + 0.42f * oom * bass.sine() * (1.0f + 0.3f * bass.sine()) + 0.085f * pah * chord;
            const float w = rng.white();
            const float s = box.low(pipes) + 0.24f * drum.run(tap.run(soft)) + 0.10f * snare.run(up, down) * wire.band(w) + 0.05f * triangle.run(ting.run(soft));
            out[i] = 0.34f * power * s;
        }
    }
};

// ---- the church clock -----------------------------------------------------------
// A bell is five notes that agreed to be one: the hum an octave under, the prime, the
// minor third that makes it sad, the fifth, the octave. Each is a close pair, because
// no bell was ever cast quite round, and the pairs beat.
constexpr float kStroke = 2.7f, kDying = 8.0f;
struct Bell final : Synth {
    static constexpr int kParts = 7;
    Rng   rng;
    Mode  part[kParts][2];
    Blow  clapper;
    Swell iron;
    Filter clang;
    int   left;
    float next = 0.02f, hz;

    Bell(int strokes, uint32_t seed) : rng(seed), left(std::max(strokes, 1)) { hz = rng.in(160.0f, 172.0f); }

    void render(float* out, int n, const CityDrive& d) override {
        const float dt = d.pitch / (float)kCityRate;
        static constexpr float kPart[kParts] = { 0.5f, 1.0f, 1.19f, 1.5f, 2.0f, 2.67f, 4.1f }, kRing[kParts] = { 11.0f, 7.0f, 5.5f, 3.5f, 3.8f, 2.0f, 0.9f },
                               kLoud[kParts] = { 0.42f, 0.5f, 0.42f, 0.18f, 0.5f, 0.26f, 0.13f };
        for (int k = 0; k < kParts; ++k)
            for (int j = 0; j < 2; ++j) part[k][j].set(hz * kPart[k] * (j ? 1.0f + 0.0016f / kPart[k] : 1.0f), kRing[k], dt);
        clang.set(1900.0f, 0.9f, dt);
        const float soft = share(620.0f, dt), up = share(900.0f, dt), down = share(24.0f, dt);
        for (int i = 0; i < n; ++i) {
            if (left > 0 && (next -= dt) <= 0.0f) { --left; next = kStroke; clapper.hit(rng.in(0.9f, 1.0f)); iron.hit(0.4f); }
            const float b = clapper.run(soft);
            float s = 0.20f * iron.run(up, down) * clang.band(rng.white());
            for (int k = 0; k < kParts; ++k) s += kLoud[k] * (part[k][0].run(b) + 0.6f * part[k][1].run(b));
            out[i] = 0.115f * s;
        }
    }
};

} // namespace

float bellLife(int strokes) { return kStroke * (float)(std::max(strokes, 1) - 1) + kDying; }

Synth* makeMusic(void* room, CityVoiceKind k, int variant, uint32_t seed) {
    switch (k) {
    case CityVoiceKind::Sax:      return put<Sax>(room, variant, seed);
    case CityVoiceKind::Violin:   return put<Violin>(room, variant, seed);
    case CityVoiceKind::Buckets:  return put<Buckets>(room, variant, seed);
    case CityVoiceKind::Organ:    return put<Organ>(room, variant, seed);
    case CityVoiceKind::HourBell: return put<Bell>(room, variant, seed);
    default:                      return nullptr;
    }
}

} // namespace cityvoice
} // namespace pm
