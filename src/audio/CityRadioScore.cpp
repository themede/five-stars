// CityRadioScore.cpp - harmony, melody and the clock of a piece. See CityRadioScore.h.
#include "CityRadioScore.h"
#include <algorithm>
#include <cstring>

namespace pm {
namespace cityradio {
namespace {
struct Kind { const char* name; int n; int tone[5]; };
const Kind kKinds[] = {
    { "", 3, { 0, 4, 7 } }, { "m", 3, { 0, 3, 7 } }, { "7", 4, { 0, 4, 7, 10 } }, { "M7", 4, { 0, 4, 7, 11 } }, { "m7", 4, { 0, 3, 7, 10 } },
    { "h", 4, { 0, 3, 6, 10 } }, { "o", 4, { 0, 3, 6, 9 } }, { "9", 5, { 0, 4, 7, 10, 14 } }, { "m9", 5, { 0, 3, 7, 10, 14 } }, { "b9", 5, { 0, 4, 7, 10, 13 } },
    { "6", 4, { 0, 4, 7, 9 } }, { "m6", 4, { 0, 3, 7, 9 } }, { "s", 4, { 0, 5, 7, 10 } }, { "M9", 5, { 0, 4, 7, 11, 14 } } };
const int kMajor[7] = { 0, 2, 4, 5, 7, 9, 11 };
int pc(int x) { return ((x % 12) + 12) % 12; }
}

int Chord::tones() const { return kKinds[kind].n; }
int Chord::tone(int i) const { const Kind& k = kKinds[kind]; return k.tone[i % k.n] + 12 * (i / k.n); }
int Chord::mask() const {
    int m = 0;
    for (int i = 0; i < tones(); ++i) m |= 1 << pc(root + tone(i));
    return m;
}

Changes changes(const char* text, int key, int meter) {
    Changes out;
    for (const char* s = text; *s;) {
        while (*s == ' ') ++s;
        if (!*s) break;
        const char* end = s;
        int parts = 1;
        for (; *end && *end != ' '; ++end) parts += *end == '/';
        const float len = (float)meter / (float)parts;
        for (int i = 0; i < parts; ++i) {
            int root = 0;
            if (*s == 'b' && s[1] >= '1' && s[1] <= '7') { root = -1; ++s; } else if (*s == '#') { root = 1; ++s; }
            root += kMajor[std::min(std::max(*s - '1', 0), 6)];
            ++s;
            const char* stop = s;
            while (stop < end && *stop != '/') ++stop;
            Change c;
            c.beat = out.beats; c.len = len; c.c.root = pc(key + root);
            for (int k = 0; k < (int)(sizeof kKinds / sizeof kKinds[0]); ++k)
                if (std::strlen(kKinds[k].name) == (size_t)(stop - s) && std::strncmp(kKinds[k].name, s, (size_t)(stop - s)) == 0) c.c.kind = k;
            out.list.push_back(c);
            out.beats += len;
            s = stop + (*stop == '/');
        }
        ++out.bars;
        s = end;
    }
    return out;
}
const Change& Changes::change(float beat, float* start) const {
    const float turn = std::floor((beat + 1e-3f) / beats) * beats, x = beat + 1e-3f - turn;
    size_t i = list.size() - 1;
    while (i > 0 && list[i].beat > x) --i;
    if (start) *start = turn + list[i].beat;
    return list[i];
}
const Chord& Changes::at(float beat) const { return change(beat).c; }

void lay(Piece& p, std::initializer_list<std::pair<const char*, int>> s) {
    for (const auto& q : s) if (q.second > 0) p.sections.push_back({ q.first, p.bars(), q.second });
}

// ---- time ------------------------------------------------------------------------------
double Piece::secondsAt(double beat) const {
    const double all = bars() * meter, last = 2.0 * meter, spb = 60.0 / tempo;
    double s = beat;
    if (slowing > 0.0f && beat > all - last) { const double x = std::fmin(beat - (all - last), last); s += slowing * x * x / (2.0 * last); }
    return s * spb;
}
const char* Piece::sectionAt(double second) const {
    const char* name = "";
    for (const Section& s : sections) if (secondsAt((double)(s.bar * meter)) <= second + 1e-6) name = s.name;
    return name;
}

void Score::finish() {
    const float pair = p.pair;
    auto swung = [&](float beat) {
        const float base = std::floor(beat / pair) * pair, x = (beat - base) / pair;
        return base + pair * (x < 0.5f ? 2.0f * x * p.swing : p.swing + (2.0f * x - 1.0f) * (1.0f - p.swing));
    };
    const int end = (int)(p.secondsAt((double)(p.bars() * p.meter)) * kRate), most = p.samples();
    std::vector<Note> keep;
    keep.reserve(p.notes.size());
    for (Note& n : p.notes) {
        const Ins ins = p.parts[n.part].ins;
        // Nobody is a machine: a few milliseconds this way or that, the drums less.
        const float loose = p.style == Style::Disco ? 0.0015f : ins == Ins::Drums ? 0.0025f : 0.006f;
        n.at = std::max((int)((p.secondsAt(swung(n.beat)) + loose * r.in(-1, 1)) * kRate), 0);
        const int stop = (int)(p.secondsAt(swung(n.beat + n.len)) * kRate);
        n.hold = std::max(std::min(stop, end + (int)(0.5f * p.tail * kRate)) - n.at, kRate / 40);
        if (n.at < std::min(end + kRate / 8, most - kRate / 4)) keep.push_back(n);
    }
    std::stable_sort(keep.begin(), keep.end(), [](const Note& a, const Note& b) { return a.at < b.at; });
    p.notes.swap(keep);
}

// ---- writing ---------------------------------------------------------------------------------
int Score::add(Ins ins, float gain, float pan, float send) {
    Part q; q.ins = ins; q.gain = gain; q.pan = pan; q.send = send;
    p.parts.push_back(q);
    return (int)p.parts.size() - 1;
}
void Score::put(int part, float beat, float len, float pitch, float vel, int art) {
    if (part < 0 || beat < 0.0f || vel <= 0.01f) return;
    Note n;
    n.part = (uint8_t)part; n.beat = beat; n.len = std::fmax(len, 0.05f); n.pitch = pitch; n.vel = std::fmin(vel, 1.0f); n.art = (uint8_t)art;
    p.notes.push_back(n);
}
void Score::hit(Drum d, float beat, float vel) {
    int side = 0;
    switch (d) {
    case Drum::Hat: case Drum::HatOpen: case Drum::HatFoot: case Drum::Shaker: case Drum::TomHigh: case Drum::Conga: case Drum::CongaSlap: case Drum::Tumba: case Drum::Guiro: side = 1; break;
    case Drum::Ride: case Drum::RideBell: case Drum::Crash: case Drum::TomLow: case Drum::Cowbell: case Drum::Campana: case Drum::TimbaleHigh: case Drum::TimbaleLow: case Drum::Tambourine: case Drum::Clave: side = 2; break;
    default: break;
    }
    if (m_kit[side] < 0) m_kit[side] = add(Ins::Drums, side ? 1.9f : 1.0f, side == 1 ? -0.35f : side == 2 ? 0.38f : 0.0f, side ? 0.16f : 0.07f);
    put(m_kit[side], beat, 0.25f, (float)d, vel * r.in(0.92f, 1.0f));
}
void Score::pattern(Drum d, float beat, const char* cells, float vel, float cell) {
    for (int i = 0; cells[i]; ++i) {
        const float v = cells[i] == 'o' ? 0.38f : cells[i] == 'x' ? 0.72f : cells[i] == 'X' ? 1.0f : 0.0f;
        if (v > 0.0f) hit(d, beat + cell * (float)i, v * vel);
    }
}

int Score::scale(const Chord& c) const {
    static const int kKeys[2] = { 0xAB5, 0x5AD };              // major; natural minor
    const int base = kKeys[p.minor ? 1 : 0], chord = c.mask();
    int m = ((base << p.key) | (base >> (12 - p.key))) & 0xFFF;
    // A note the key does not have pushes out the one it stands in for.
    for (int i = 0; i < 12; ++i)
        if ((chord >> i & 1) && !(m >> i & 1))
            for (int side : { 1, 11 }) { const int k = (i + side) % 12; if (!(chord >> k & 1)) m &= ~(1 << k); }
    return m | chord;
}
float Score::snap(float pitch, int mask) {
    const int q = (int)std::lround(pitch);
    for (int d = 0; d < 7; ++d) {
        const int lo = q - d, hi = q + d;
        const bool below = pitch < (float)q;
        if (mask >> pc(below ? lo : hi) & 1) return (float)(below ? lo : hi);
        if (mask >> pc(below ? hi : lo) & 1) return (float)(below ? hi : lo);
    }
    return (float)q;
}
float Score::move(float pitch, int mask, int steps) {
    int q = (int)std::lround(pitch);
    const int d = steps < 0 ? -1 : 1;
    for (int left = std::abs(steps); left > 0;) { q += d; if (mask >> pc(q) & 1) --left; }
    return (float)q;
}

std::vector<float> Score::voicing(const Chord& c, int n, float lo, float hi, std::vector<float>& before, bool rootless) const {
    std::vector<int> tones;
    // What matters most first: the third, the seventh, then colour, then fifth and root.
    const int all = c.tones();
    if (!rootless || all < 4) tones.push_back(c.tone(0));
    tones.push_back(c.tone(1));
    if (all > 3) tones.push_back(c.tone(3));
    if (all > 4) tones.push_back(c.tone(4));
    tones.push_back(c.tone(2));
    while ((int)tones.size() < n) tones.push_back(tones[tones.size() - (size_t)std::min(all, (int)tones.size())] + 12);
    tones.resize((size_t)n);
    std::vector<int> pcs;
    for (int t : tones) pcs.push_back(pc(c.root + t));
    std::sort(pcs.begin(), pcs.end());
    pcs.erase(std::unique(pcs.begin(), pcs.end()), pcs.end());
    std::vector<float> best;
    float cost = 1e9f;
    for (size_t turn = 0; turn < pcs.size(); ++turn)
        for (int low = (int)lo; low < (int)lo + 13; ++low) {
            if (pc(low) != pcs[turn]) continue;
            std::vector<float> v;
            int at = low;
            for (int i = 0; i < n; ++i) {
                const int want = pcs[(turn + (size_t)i) % pcs.size()];
                if (i) { ++at; while (pc(at) != want) ++at; }
                v.push_back((float)at);
            }
            float e = 0;
            for (int i = 0; i < n; ++i) e += before.size() == v.size() ? std::fabs(v[(size_t)i] - before[(size_t)i]) : std::fabs(v[(size_t)i] - 0.5f * (lo + hi));
            e += 6.0f * std::fmax(v.back() - hi, 0.0f);
            if (e < cost) { cost = e; best = v; }
        }
    before = best;
    return best;
}

// ---- melody ---------------------------------------------------------------------------------------
Tune Score::tune(const Changes& c, int bars, const Manner& m) {
    Tune t;
    t.beats = barBeat(bars);
    // Two figures, two bars long each: where the notes fall, and which way they go.
    struct Figure { std::vector<float> at; std::vector<int> step; };
    const float len = barBeat(2);
    Figure f[2];
    for (Figure& g : f) {
        const int cells = (int)(len / m.grid + 0.5f);
        const float stop = len - (float)p.meter * r.in(0.30f, 0.55f);       // room to breathe
        for (int i = 0; i < cells; ++i) {
            const float b = m.grid * (float)i;
            if (b >= stop) break;
            const float beat = b - std::floor(b), bar = std::fmod(b, (float)p.meter);
            const float want = bar == 0.0f ? 0.95f : beat == 0.0f ? 0.85f : beat == 0.5f ? m.late * 1.4f : m.late * 0.7f;
            if (r.chance(want * m.busy * 1.3f)) g.at.push_back(b);
        }
        if (g.at.size() < 3) g.at = { 0.0f, 1.5f, 3.0f };
        int was = 0, sum = 0;
        for (size_t i = 0; i < g.at.size(); ++i) {
            int s = std::abs(was) > 2 ? (was > 0 ? -1 : 1) : r.chance(m.leap) ? r.from(2, 4) * (r.chance(0.6f) ? 1 : -1) : r.chance(0.12f) ? 0 : r.chance(0.5f) ? 1 : -1;
            if (std::abs(sum + s) > 5) s = -s;
            if (i == 0) s = 0;
            g.step.push_back(s);
            sum += s; was = s;
        }
    }
    const float middle = 0.5f * (m.lo + m.hi);
    static const int kPlan[3][4] = { { 0, 0, 1, 0 }, { 0, 1, 0, 1 }, { 0, 0, 0, 1 } };
    const int* plan = kPlan[r.below(3)];
    static const float kArch[3][4] = { { -1, 1, 4, 0 }, { 2, 0, 3, -2 }, { -3, 0, 3, 1 } };
    const float* arch = kArch[r.below(3)];
    float last = middle;
    for (int k = 0; k * 2 < bars; ++k) {
        const Figure& g = f[plan[k % 4]];
        const float from = len * (float)k;
        const bool home = k * 2 + 2 >= bars, half = (k % 4) == 1;
        const size_t n = home ? std::max<size_t>(g.at.size() / 2 + 1, 2) : g.at.size();
        float q = snap(middle + arch[k % 4], c.at(from + g.at[0]).mask());
        for (size_t i = 0; i < n; ++i) {
            const float b = from + g.at[i];
            const Chord& ch = c.at(b);
            if (i) q = move(q, scale(ch), g.step[i]);
            const float frac = b - std::floor(b);
            if (frac == 0.0f || i == 0) q = snap(q, ch.mask());
            while (q > m.hi) q -= 12.0f;
            while (q < m.lo) q += 12.0f;
            float l = (i + 1 < n ? g.at[i + 1] : len - 0.12f * len) - g.at[i];
            if (i + 1 == n) {
                // A phrase ends on something that belongs there; the last one, at home.
                q = home ? snap(last + 0.3f * (q - last), 1 << p.key | 1 << pc(p.key + 7) | 1 << pc(p.key + (p.minor ? 3 : 4))) : snap(q, ch.mask());
                if (home) q = snap(q, ch.mask());
                while (q > m.hi) q -= 12.0f;
                while (q < m.lo) q += 12.0f;
                l = std::fmin(l, home ? 0.8f * (float)p.meter : half ? 3.0f : 2.0f);
            }
            Note o;
            o.beat = b; o.len = std::fmin(l, 0.75f * (float)p.meter); o.pitch = q;
            o.vel = (frac == 0.0f ? 0.80f : 0.70f) + 0.10f * std::fmin(1.0f, (q - m.lo) / std::fmax(m.hi - m.lo, 1.0f));
            t.notes.push_back(o);
            last = q;
        }
    }
    return t;
}
void Score::play(const Tune& t, int part, float beat, float vel, float shift, float legato, int art) {
    int k = 0;
    for (const Note& n : t.notes) {
        // A singer needs vowels: long notes open, short ones as they come.
        static const int kSung[5] = { VowelA, VowelO, VowelE, VowelA, VowelU };
        put(part, beat + n.beat, n.len * legato, n.pitch + shift, n.vel * vel, art < 0 ? (n.len > 1.4f ? VowelA : kSung[k % 5]) : art);
        ++k;
    }
}
void Score::under(const Tune& t, const Changes& c, int part, float beat, float vel, float below, float legato, int art) {
    for (const Note& n : t.notes) put(part, beat + n.beat, n.len * legato, snap(n.pitch - below - 0.4f, c.at(n.beat).mask()), n.vel * vel, art);
}

void Score::solo(int part, float beat, const Changes& c, int bars, const Manner& m, float heat0, float heat1, float vel, int art) {
    const float end = barBeat(bars);
    float at = r.chance(0.5f) ? 0.5f : 1.0f, q = 0.5f * (m.lo + m.hi);
    int dir = r.chance(0.5f) ? 1 : -1;
    while (at < end - 1.0f) {
        const float heat = lerpf(heat0, heat1, at / end), stop = std::fmin(at + (float)p.meter * r.in(1.0f, 1.6f + 1.6f * heat), end - 0.5f);
        while (at < stop) {
            const float frac = at - std::floor(at);
            const Chord& now = c.at(at);
            // Doubled now and then when it gets hot; a long note now and then when not.
            const bool quick = frac == 0.0f && r.chance(0.30f * heat);
            const bool slow = r.chance(0.30f - 0.25f * heat);
            const float step = quick ? m.grid * 0.5f : slow ? m.grid * (float)r.from(2, 4) : m.grid;
            const int run = quick ? 4 : 1;
            for (int k = 0; k < run; ++k) {
                if (frac == 0.0f && k == 0) q = snap(q + (float)dir * r.in(1.0f, r.chance(m.leap) ? 7.0f : 3.5f), now.mask());
                else {
                    const float next = snap(q + 2.0f * (float)dir, c.at(at + m.grid).mask());
                    q = r.chance(0.28f) && std::fabs(next - q) > 1.5f ? next - (float)dir : move(q, scale(now), dir);
                }
                if (q > m.hi - 2.0f) dir = -1; else if (q < m.lo + 2.0f) dir = 1; else if (r.chance(0.20f)) dir = -dir;
                q = clampf(q, m.lo, m.hi);
                if (at + step >= stop && k + 1 == run) q = snap(q, now.mask());
                put(part, beat + at, (at + step >= stop ? 1.6f : 0.93f) * step, q, vel * (0.72f + 0.16f * heat + 0.12f * r.unit()), art < 0 ? r.below(5) : art);
                at += step;
            }
        }
        at = std::ceil(at / m.grid) * m.grid + m.grid * (float)r.from(1, heat > 0.6f ? 3 : 5);
    }
}

void Score::walk(int part, float beat, const Changes& c, int bars, float vel, float lo, float hi) {
    const int beats = bars * p.meter;
    float q = 0.5f * (lo + hi);
    auto rootBy = [&](const Chord& ch, float to) { float x = snap(to, 1 << ch.root); while (x < lo) x += 12.0f; while (x > hi) x -= 12.0f; return x; };
    for (int i = 0; i < beats; ++i) {
        float start = 0;
        const float b = (float)i;
        const Change& ch = c.change(b, &start);
        const bool first = std::fabs(b - start) < 0.01f, leaving = b + 1.01f >= start + ch.len;
        if (first) q = rootBy(ch.c, q);
        else if (leaving) {
            // Into the next root from a half step, a whole one, or the fifth above it.
            const float to = rootBy(c.at(b + 1.0f), q);
            q = to + (r.chance(0.45f) ? 1.0f : r.chance(0.5f) ? -1.0f : r.chance(0.5f) ? 7.0f : -5.0f);
        } else {
            const int dir = q > hi - 6 ? -1 : q < lo + 6 ? 1 : r.chance(0.5f) ? 1 : -1;
            q = r.chance(0.6f) ? snap(q + 3.5f * (float)dir, ch.c.mask()) : move(q, scale(ch.c), dir);
        }
        while (q > hi) q -= 12.0f;
        while (q < lo) q += 12.0f;
        put(part, beat + b, 0.92f, q, vel * (first ? 1.0f : 0.90f));
        if (r.chance(0.07f)) put(part, beat + b + 0.5f, 0.35f, q, vel * 0.6f);
    }
}

// ---- which composer ------------------------------------------------------------------------------------
namespace {
struct Maker { void (*plan)(Piece&, Rng&); void (*write)(Piece&); void (*bed)(Score&, int); };
const Maker kMaker[kStations] = {
    { planBop, writeBop, bedBop }, { planSoul, writeSoul, bedSoul }, { planDisco, writeDisco, bedDisco }, { planBeats, writeBeats, bedBeats },
    { planSalsa, writeSalsa, bedSalsa }, { planChamber, writeChamber, bedChamber }, { planAmbient, writeAmbient, bedAmbient } };
}
Piece planPiece(Style s, uint32_t seed) {
    Piece p;
    p.style = s; p.seed = seed;
    Rng r(seed);
    p.title = pieceTitle(s, seed);
    p.by = pieceBand(s, seed);
    kMaker[(int)s].plan(p, r);
    return p;
}
void writePiece(Piece& p) {
    p.notes.clear(); p.parts.clear();
    p.notes.reserve(6000);
    kMaker[(int)p.style].write(p);
}
void writeBed(Piece& p, float gain) {
    Score s(p, 0xBEDu);
    const size_t part = p.parts.size();
    kMaker[(int)p.style].bed(s, p.bars());
    for (size_t i = part; i < p.parts.size(); ++i) p.parts[i].gain *= gain;
}

} // namespace cityradio
} // namespace pm
