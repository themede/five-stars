// =============================================================================
//  city_radio.cpp - the seven stations, measured. Nobody listens here: what can be
//  counted is counted - the peak, the mean, the steps at the joins, the key and the
//  tempo as a machine hears them, the silences, the colour, the cost.
//
//  `-wav` also writes a minute of each station to build_ny\radio_<n>.wav, with the end
//  of one item and the beginning of the next in it.
//
//  Build (build_ny\t.bat):
//    t.bat city_radio.cpp src\audio\CityRadio.cpp src\audio\CityRadioSynth.cpp src\audio\CityRadioScore.cpp
//      src\audio\CityRadioBop.cpp src\audio\CityRadioGroove.cpp src\audio\CityRadioQuiet.cpp src\audio\CityRadioTalk.cpp
// =============================================================================
#include "../src/audio/CityRadio.h"
#include "../src/audio/CityRadioScore.h"
#include <algorithm>
#include <chrono>
#include <complex>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <set>
#include <thread>
using namespace pm;
using namespace pm::cityradio;

static int g_failed = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-74s %.3f\n", ok ? "ok  " : "FAIL", what, got);
    g_failed += !ok;
}
using Clock = std::chrono::steady_clock;
static double since(Clock::time_point t) { return std::chrono::duration<double>(Clock::now() - t).count(); }
static void together(int n, const std::function<void(int)>& f) {
    std::vector<std::thread> t;
    for (int i = 0; i < n; ++i) t.emplace_back(f, i);
    for (auto& x : t) x.join();
}

// ---- what a machine hears ----
struct Heard {
    std::vector<float> l, r;
    size_t size() const { return l.size(); }
};
static void fft(std::vector<std::complex<float>>& a) {
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i) { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(a[i], a[j]); }
    for (size_t len = 2; len <= n; len <<= 1) {
        const std::complex<float> w = std::polar(1.0f, -6.2831853f / (float)len);
        for (size_t i = 0; i < n; i += len) {
            std::complex<float> u(1, 0);
            for (size_t k = 0; k < len / 2; ++k) { const auto x = a[i + k], y = a[i + k + len / 2] * u; a[i + k] = x + y; a[i + k + len / 2] = x - y; u *= w; }
        }
    }
}
static std::vector<float> power(const Heard& h, size_t at, size_t n) {
    std::vector<std::complex<float>> a(n);
    for (size_t i = 0; i < n; ++i) a[i] = at + i < h.size() ? 0.5f * (h.l[at + i] + h.r[at + i]) * (0.5f - 0.5f * std::cos(6.2831853f * (float)i / (float)n)) : 0.0f;
    fft(a);
    std::vector<float> p(n / 2);
    for (size_t i = 0; i < n / 2; ++i) p[i] = std::norm(a[i]);
    return p;
}
struct Colour { double band[5] = {}, centre = 0; };          // shares: under 120, 120-500, 500-2000, 2000-6000, over
static Colour colour(const Heard& h) {
    Colour c;
    double all = 0;
    for (size_t at = 0; at + 4096 <= h.size(); at += 44100) {
        const auto p = power(h, at, 4096);
        for (size_t i = 1; i < p.size(); ++i) {
            const double f = (double)i * kRate / 4096;
            c.band[f < 120 ? 0 : f < 500 ? 1 : f < 2000 ? 2 : f < 6000 ? 3 : 4] += p[i];
            c.centre += f * std::sqrt(p[i]); all += std::sqrt(p[i]);
        }
    }
    double sum = 0;
    for (double b : c.band) sum += b;
    for (double& b : c.band) b /= sum;
    c.centre /= all;
    return c;
}
// Krumhansl's profiles against how much of each pitch class there is.
static int keyOf(const Heard& h, bool& minor, double& sureness) {
    double chroma[12] = {};
    for (size_t at = 0; at + 16384 <= h.size(); at += 22050) {
        const auto p = power(h, at, 16384);
        double one[12] = {}, sum = 1e-9;
        for (size_t i = 1; i < p.size(); ++i) {
            const double f = (double)i * kRate / 16384;
            if (f < 60 || f > 1500) continue;
            if (!(p[i] > p[i - 1] && i + 1 < p.size() && p[i] >= p[i + 1])) continue;
            const double m = 69 + 12 * std::log2(f / 440), near_ = std::round(m);
            one[((int)near_ % 12 + 12) % 12] += std::sqrt(p[i]) * std::exp(-8 * (m - near_) * (m - near_));
        }
        for (double v : one) sum += v;
        for (int i = 0; i < 12; ++i) chroma[i] += one[i] / sum;
    }
    static const double kD[12] = { 6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88 }, kM[12] = { 6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17 };
    double best = -9, second = -9; int key = 0;
    for (int m = 0; m < 2; ++m)
        for (int k = 0; k < 12; ++k) {
            const double* q = m ? kM : kD;
            double ma = 0, mb = 0, ab = 0, aa = 0, bb = 0;
            for (int i = 0; i < 12; ++i) { ma += chroma[i] / 12; mb += q[i] / 12; }
            for (int i = 0; i < 12; ++i) { const double a = chroma[(i + k) % 12] - ma, b = q[i] - mb; ab += a * b; aa += a * a; bb += b * b; }
            const double c = ab / std::sqrt(aa * bb + 1e-20);
            if (c > best) { second = best; best = c; key = k; minor = m != 0; } else second = std::max(second, c);
        }
    sureness = best - second;
    return key;
}
// Which beat fits the onsets best, out of all between 45 and 230 a minute; and how well one given does.
static double beatFit(const std::vector<float>& flux, double bpm) {
    const double lag = 60.0 / bpm * kRate / 512.0;
    double s = 0, n = 0;
    for (int m = 1; m <= 4; ++m) {
        const double L = lag * m; const size_t k = (size_t)L; const float u = (float)(L - (double)k);
        for (size_t i = 0; i + k + 1 < flux.size(); ++i) { s += flux[i] * (flux[i + k] * (1 - u) + flux[i + k + 1] * u) / m; }
        n += 1.0 / m;
    }
    double e = 0;
    for (float v : flux) e += v * v;
    return s / n / e;
}
static std::vector<float> onsets(const Heard& h) {
    std::vector<float> flux, was(512);
    for (size_t at = 0; at + 1024 <= h.size(); at += 512) {
        const auto p = power(h, at, 1024);
        float s = 0;
        for (size_t i = 1; i < 512; ++i) { const float v = std::log1p(2000.0f * std::sqrt(p[i]) / 256.0f); s += std::fmax(v - was[i], 0.0f); was[i] = v; }
        flux.push_back(s);
    }
    std::vector<float> out(flux.size());
    for (size_t i = 0; i < flux.size(); ++i) {
        float m = 0; int n = 0;
        for (size_t k = i > 40 ? i - 40 : 0; k < std::min(i + 40, flux.size()); ++k) { m += flux[k]; ++n; }
        out[i] = flux[i] - m / (float)n;
    }
    return out;
}
static double loudness(const Heard& h) {
    double s = 0; float a = 0;
    for (size_t i = 0; i < h.size(); ++i) { const float m = 0.5f * (h.l[i] + h.r[i]); a += 0.018f * (m - a); const float v = m - 0.75f * a; s += v * v; }
    return 10 * std::log10(s / (double)std::max<size_t>(h.size(), 1) + 1e-12);
}
static double quietest(const Heard& h) {         // the longest silence, seconds
    int run = 0, most = 0;
    for (size_t at = 0; at + 441 <= h.size(); at += 441) {
        double s = 0;
        for (size_t i = at; i < at + 441; ++i) s += h.l[i] * h.l[i] + h.r[i] * h.r[i];
        run = std::sqrt(s / 882) < 0.0016 ? run + 1 : 0;           // -56 dB
        most = std::max(most, run);
    }
    return most * 0.01;
}

// A station from a second of its own on, as the player's own radio plays it.
static Heard listen(int station, double from, double seconds, RadioWhere where = RadioWhere::Cabin, double* cpu = nullptr) {
    std::unique_ptr<CityRadio> r(new CityRadio);
    r->init();
    Heard h;
    CityRadioFeed f;
    f.station = station; f.gain = 1.0f; f.where = where;
    std::vector<float> b(1024);
    const int blocks = (int)(seconds * kRate / 512);
    h.l.reserve((size_t)blocks * 512); h.r.reserve((size_t)blocks * 512);
    const auto t = Clock::now();
    for (int i = 0; i < blocks; ++i) {
        f.clock = from + (double)i * 512 / kRate;
        r->update(f);
        r->mix(b.data(), 512);
        for (int k = 0; k < 512; ++k) { h.l.push_back(b[(size_t)(2 * k)]); h.r.push_back(b[(size_t)(2 * k + 1)]); }
    }
    if (cpu) *cpu = since(t) / seconds;
    return h;
}
static void wav(const char* path, const Heard& h) {
    FILE* f = nullptr;
    if (fopen_s(&f, path, "wb") != 0 || !f) return;
    const uint32_t bytes = (uint32_t)h.size() * 4, riff = bytes + 36, sixteen = 16, rate = kRate, second = kRate * 4;
    const uint16_t pcm = 1, two = 2, four = 4, bits = 16;
    fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&sixteen, 4, 1, f); fwrite(&pcm, 2, 1, f); fwrite(&two, 2, 1, f);
    fwrite(&rate, 4, 1, f); fwrite(&second, 4, 1, f); fwrite(&four, 2, 1, f); fwrite(&bits, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&bytes, 4, 1, f);
    std::vector<int16_t> s(h.size() * 2);
    for (size_t i = 0; i < h.size(); ++i) { s[2 * i] = (int16_t)std::lround(32767 * clampf(h.l[i], -1, 1)); s[2 * i + 1] = (int16_t)std::lround(32767 * clampf(h.r[i], -1, 1)); }
    fwrite(s.data(), 4, h.size(), f);
    fclose(f);
}

// ---- the writing ----
static std::string melodyOf(const Piece& p) {    // the loudest solo part's opening, as steps and times
    std::string s;
    std::map<int, int> count;
    for (const Note& n : p.notes) if (p.parts[n.part].ins != Ins::Drums) ++count[n.part];
    float was = 0, at = 0; int left = 60;
    for (const Note& n : p.notes) {
        if (p.parts[n.part].ins == Ins::Drums || --left < 0) continue;
        char b[24]; std::snprintf(b, sizeof b, "%d:%d ", (int)(n.pitch - was), (int)std::lround(4 * (n.beat - at)));
        s += b; was = n.pitch; at = n.beat;
    }
    return s;
}
static void writing() {
    std::printf("-- the pieces\n");
    static const float kLo[kIns] = { 27, 26, 24, 24, 24, 24, 40, 50, 36, 40, 50, 44, 36, 45, 45, 48, 34, 58, 52, 40, 45, 30, 30, 0 };
    static const float kHi[kIns] = { 60, 64, 60, 108, 100, 96, 100, 110, 92, 92, 96, 92, 80, 96, 108, 105, 76, 100, 90, 84, 92, 96, 80, 40 };
    double slowest = 0;
    int bad = 0, shapeless = 0, most = 0;
    double shortest = 1e9, longest = 0;
    size_t tunes = 0, titles = 0, pieces = 0;
    for (int st = 0; st < kStations; ++st) {
        std::set<std::string> tune, title;
        std::set<int> keys, tempi;
        for (uint32_t k = 0; k < 60; ++k) {
            const auto t = Clock::now();
            Piece p = planPiece(station(st).style, Guide::seedOf(st, (int)k * 3));
            const double planned = p.seconds();
            writePiece(p);
            slowest = std::max(slowest, since(t));
            shortest = std::min(shortest, p.seconds()); longest = std::max(longest, p.seconds());
            std::set<std::string> has;
            for (const Section& s : p.sections) has.insert(std::string(s.name).substr(0, 4));
            shapeless += !(has.count("intr") && has.count("them") && has.count("solo") && has.count("brid") && has.count("endi")) || planned != p.seconds();
            for (const Note& n : p.notes) {
                const int i = (int)p.parts[n.part].ins;
                if (n.pitch < kLo[i] || n.pitch > kHi[i] || !std::isfinite(n.pitch + n.vel) || n.at < 0 || n.at + n.hold > p.samples() + kRate / 4) { static std::set<int> told; if (told.insert(st * 100 + i).second) std::printf("      station %d: instrument %d plays %.0f, %d of %d\n", st, i, n.pitch, n.at + n.hold, p.samples()); ++bad; }
            }
            most = std::max(most, (int)p.notes.size());
            tune.insert(melodyOf(p)); title.insert(p.title);
            keys.insert(p.key * 2 + p.minor); tempi.insert((int)p.tempo);
        }
        tunes += tune.size(); titles += title.size(); pieces += 60;
        if (keys.size() < 8 || tempi.size() < 9) ++shapeless;
    }
    check(shapeless == 0, "420 pieces: each has intro, theme, solo, bridge and ending; keys and tempi vary", shapeless);
    check(bad == 0, "every note in its instrument's compass and inside the piece", bad);
    check(tunes == pieces, "no two begin alike", (double)tunes);
    check(titles > pieces * 90 / 100, "titles that differ, of 420", (double)titles);
    check(shortest > 100 && longest < 330, "shortest piece, seconds", shortest);
    check(longest < 330, "longest piece, seconds", longest);
    check(slowest < 0.012, "ms to write the slowest one", slowest * 1000);
    std::printf("      the busiest has %d notes; %d advertisements\n", most, advertCount());
    // Rubs: notes a half step apart held against each other for half a beat or more, and notes
    // on the beat that neither the key nor a chord of it knows.
    double rubs = 0, worstRub = 0;
    for (int st = 0; st < kStations; ++st) {
        double rub = 0, held = 0;
        for (int k = 0; k < 12; ++k) {
            Piece p = planPiece(station(st).style, Guide::seedOf(st, k * 5));
            writePiece(p);
            for (size_t i = 0; i < p.notes.size(); ++i) {
                const Note& a = p.notes[i];
                if (p.parts[a.part].ins == Ins::Drums || a.len < 0.5f) continue;
                held += 1;
                bool bad_ = false;
                for (size_t j = i + 1; j < p.notes.size() && p.notes[j].beat < a.beat + a.len - 0.45f && !bad_; ++j) {
                    const Note& b = p.notes[j];
                    bad_ = p.parts[b.part].ins != Ins::Drums && b.len >= 0.45f && std::fabs(std::fabs(a.pitch - b.pitch) - 1.0f) < 0.1f && a.part != b.part;
                }
                rub += bad_;
            }
        }
        std::printf("      %-10s %.1f %% of its held notes rub a half step against another\n", station(st).call, 100 * rub / held);
        rubs += rub / held / kStations; worstRub = std::max(worstRub, rub / held);
    }
    check(worstRub < 0.08, "the worst station for that, share", worstRub);
    int odd = 0;
    std::set<char> letters;
    auto read = [&](const std::string& s) { for (char c : s) { if (c < 32 || c > 126) ++odd; } odd += s.find('{') != std::string::npos || s.empty(); };
    size_t longestLine = 0; int lines = 0;
    for (int st = 0; st < kStations; ++st) {
        Guide g; g.tune(st);
        for (int i = 0; i < 330; ++i) {
            const Piece p = g.plan(i);
            read(p.title); read(p.by);
            for (const Line& l : p.lines) { read(l.text); read(l.who); longestLine = std::max(longestLine, l.text.size()); ++lines; if (l.at < 0 || l.at + l.len > p.seconds()) ++odd; }
            if (i && p.kind == ItemKind::Advert && Guide::kindOf(i - 1) == ItemKind::Advert && g.plan(i - 1).title == p.title) ++odd;
        }
    }
    check(odd == 0, "spoken lines are plain letters, filled in, and end before the item does", odd);
    std::printf("      %d lines spoken in 330 items a station; the longest has %d letters\n", lines, (int)longestLine);
}

// ---- the sound of whole pieces, key and tempo ----
static void sound() {
    std::printf("-- whole pieces, four a station\n");
    struct Row { double loud = 0, key = 0, related = 0, tempo = 0, quiet = 0, peak = 0; int n = 0, dropped = 0; Colour c; std::string note; };
    Row row[kStations];
    together(kStations * 4, [&](int job) {
        const int st = job / 4;
        Piece p = planPiece(station(st).style, Guide::seedOf(st, (job % 4) * 2));
        writePiece(p);
        std::unique_ptr<Band> band(new Band);
        Heard h;
        size_t next = 0;
        float l[kBlock], r[kBlock];
        const float g = station(st).level;
        for (int pos = 0; pos < p.samples(); pos += kBlock) {
            while (next < p.notes.size() && p.notes[next].at < pos + kBlock) { const Note& n = p.notes[next++]; band->strike(n, p.parts[n.part], std::max(n.at - pos, 0)); }
            band->play(l, r, kBlock, p.room, p.air);
            for (int i = 0; i < kBlock; ++i) { h.l.push_back(g * l[i]); h.r.push_back(g * r[i]); }
        }
        bool minor = false; double sure = 0;
        const int key = keyOf(h, minor, sure);
        const int up = ((key - p.key) % 12 + 12) % 12;
        const bool right = up == 0 && minor == p.minor;
        // The neighbours a listener confuses it with: the parallel, the relative, a fifth either way, a minor key's dominant.
        const bool near_ = up == 0 || (minor != p.minor && up == (p.minor ? 3 : 9)) || (minor == p.minor && (up == 5 || up == 7)) || (p.minor && !minor && up == 7);
        const auto on = onsets(h);
        double best = 0, at = 0;
        for (double b = 50; b < 230; b *= 1.004) { const double v = beatFit(on, b); if (v > best) { best = v; at = b; } }
        const double ratio = at / p.tempo;
        bool intime = false;
        for (double m : { 0.25, 1.0 / 3, 0.5, 2.0 / 3, 0.75, 1.0, 4.0 / 3, 1.5, 2.0, 3.0, 4.0 }) intime = intime || std::fabs(ratio / m - 1) < 0.015;
        float peak = 0;
        for (size_t i = 0; i < h.size(); ++i) peak = std::max(peak, std::max(std::fabs(h.l[i]), std::fabs(h.r[i])));
        const Colour c = colour(h);
        static std::atomic_flag lock = ATOMIC_FLAG_INIT;
        while (lock.test_and_set()) std::this_thread::yield();
        Row& o = row[st];
        ++o.n; o.loud += loudness(h) / 4; o.key += right; o.related += near_; o.tempo += intime; o.quiet = std::max(o.quiet, quietest(h)); o.peak = std::max(o.peak, (double)peak); o.dropped += band->dropped;
        for (int i = 0; i < 5; ++i) o.c.band[i] += c.band[i] / 4;
        o.c.centre += c.centre / 4;
        char b[96]; std::snprintf(b, sizeof b, " [%d%s heard %d%s, %.0f heard %.0f]", p.key, p.minor ? "m" : "", key, minor ? "m" : "", p.tempo, at);
        o.note += b;
        lock.clear();
    });
    double key = 0, near_ = 0, tempo = 0, lo = 1e9, hi = -1e9, quiet = 0; int dropped = 0;
    std::printf("      station      loud    <120   -500  -2000  -6000   over  centre  key near time  silence peak\n");
    for (int i = 0; i < kStations; ++i) {
        const Row& o = row[i];
        std::printf("      %-10s %6.1f  %6.3f %6.3f %6.3f %6.3f %6.3f  %5.0f   %.0f   %.0f   %.0f   %.2f   %.2f  %d\n", station(i).call, o.loud, o.c.band[0], o.c.band[1], o.c.band[2], o.c.band[3], o.c.band[4], o.c.centre, o.key, o.related, o.tempo, o.quiet, o.peak, o.dropped);
        std::printf("       %s\n", o.note.c_str());
        key += o.key; near_ += o.related; if (i != (int)Style::Ambient) tempo += o.tempo; lo = std::min(lo, o.loud); hi = std::max(hi, o.loud); quiet = std::max(quiet, o.quiet); dropped += o.dropped;
    }
    check(near_ >= 26, "key heard right or as its nearest neighbour, of 28", near_);
    check(key >= 17, "key heard exactly, of 28", key);
    check(tempo >= 21, "tempo heard right, or doubled or halved, of the 24 with a beat", tempo);
    check(hi - lo < 2.0, "dB between the loudest station and the softest", hi - lo);
    check(quiet < 1.3, "the longest silence inside a piece, seconds", quiet);
    check(dropped == 0, "notes nobody was free to play", dropped);
    const auto& C = [&](Style s) -> const Colour& { return row[(int)s].c; };
    check(C(Style::Disco).band[4] > 2 * C(Style::Beats).band[4], "disco has twice the glitter of the dusty beats", C(Style::Disco).band[4] / C(Style::Beats).band[4]);
    check(C(Style::Beats).band[0] > 0.2 && C(Style::Beats).band[0] > C(Style::HardBop).band[0], "the beats are the heaviest below 120 Hz of the two", C(Style::Beats).band[0]);
    check(C(Style::Chamber).band[0] < 0.15, "chamber music keeps off the bottom", C(Style::Chamber).band[0]);
    check(C(Style::Ambient).centre < 0.6 * C(Style::Disco).centre, "ambient is darker than disco by far", C(Style::Ambient).centre / C(Style::Disco).centre);
    check(C(Style::Salsa).centre > C(Style::Beats).centre, "salsa is brighter than the beats: brass, bells and guiro", C(Style::Salsa).centre / C(Style::Beats).centre);
}

// ---- hours on the air ----
static void air() {
    std::printf("-- on the air\n");
    std::printf("      written once, listened to in the middle: twelve hours of each running order\n");
    int holes = 0; double soon = 1e9; int items = 0;
    for (int st = 0; st < kStations; ++st) {
        Guide g; g.tune(st);
        double end = -1;
        for (double t = 0; t < 12 * 3600.0;) {
            const Guide::Spot s = g.at(t);
            if (end >= 0 && std::fabs(s.start - end) > 1e-6) ++holes;
            if (t < s.start - 1e-6 || t >= s.start + s.length) ++holes;
            end = s.start + s.length; t = end + 1e-7; ++items;
            soon = std::min(soon, s.length);
        }
        Guide late; late.tune(st);
        const Guide::Spot a = late.at(9 * 3600.0 + 77), b = g.at(9 * 3600.0 + 77);
        holes += a.index != b.index || a.start != b.start;
    }
    check(holes == 0, "one thing begins as the other ends, and joining late finds the same", holes);
    std::printf("      %d items, the shortest %.1f s\n", items, soon);

    // Across the joins, hours apart, for every station: no step, no hole, no clipping.
    struct Join { double step = 0, quiet = 0, peak = 0, mean = 0; };
    Join j[kStations];
    together(kStations, [&](int st) {
        Guide g; g.tune(st);
        double from = 600;
        for (int k = 0; k < 6; ++k) {
            Guide::Spot s = g.at(from);
            const double at = s.start + s.length;
            const Heard h = listen(st, at - 4.0, 8.0);
            const size_t mid = (size_t)(4.0 * kRate);
            // The second difference is where a click shows: at the join against everywhere near.
            auto kink = [&](size_t a, size_t b) { float m = 0; for (size_t i = a; i < b; ++i) m = std::max(m, std::fabs(h.l[i + 1] - 2 * h.l[i] + h.l[i - 1])); return m; };
            const float here = kink(mid - 100, mid + 140), before = kink(mid - 2 * kRate, mid - 200);
            j[st].step = std::max(j[st].step, (double)std::max(here - before, 0.0f));
            j[st].quiet = std::max(j[st].quiet, quietest(h));
            double ml = 0;
            for (size_t i = 0; i < h.size(); ++i) { ml += h.l[i]; j[st].peak = std::max(j[st].peak, (double)std::max(std::fabs(h.l[i]), std::fabs(h.r[i]))); }
            j[st].mean = std::max(j[st].mean, std::fabs(ml / (double)h.size()));
            from = at + 3600.0 * 1.3 * (k + 1);
        }
    });
    double step = 0, quiet = 0, peak = 0, mean = 0;
    for (const Join& x : j) { step = std::max(step, x.step); quiet = std::max(quiet, x.quiet); peak = std::max(peak, x.peak); mean = std::max(mean, x.mean); }
    check(step < 0.03, "no step at 42 joins over nine hours", step);
    check(quiet < 1.4, "no hole at them longer than a breath, seconds", quiet);
    check(peak < 0.999, "nothing clips", peak);
    check(mean < 0.002, "nothing leans to one side", mean);
}

static void cost(bool files) {
    std::printf("-- ten minutes of every station, and the bill\n");
    double worst = 0;
    std::vector<Heard> minute(kStations);
    // One after another on one core, or the figure would mean nothing.
    for (int st = 0; st < kStations; ++st) {
        double c = 0;
        listen(st, 40, 45, RadioWhere::Cabin, &c);
        std::printf("      %-10s %.2f %% of a core\n", station(st).call, 100 * c);
        worst = std::max(worst, c);
    }
    check(worst < 0.05, "the dearest station, share of one core", worst);
    std::vector<double> peak(kStations), mean(kStations), quiet(kStations), jump(kStations), loud(kStations);
    together(kStations, [&](int st) {
        Guide g; g.tune(st);
        const Heard h = listen(st, 30, 240);
        peak[(size_t)st] = 0; double m = 0;
        for (size_t i = 0; i < h.size(); ++i) { peak[(size_t)st] = std::max(peak[(size_t)st], (double)std::max(std::fabs(h.l[i]), std::fabs(h.r[i]))); m += h.l[i]; }
        mean[(size_t)st] = std::fabs(m / (double)h.size()); quiet[(size_t)st] = quietest(h); loud[(size_t)st] = loudness(h);
        if (files) {
            // A minute with a join in it: the last of a talk and the start of what it announced.
            int k = g.at(30).index; double at = g.at(30).start;
            while (Guide::kindOf(k) != ItemKind::Talk) at += g.length(k++);
            minute[(size_t)st] = listen(st, at - 8.0, 60);
        }
    });
    double p = 0, m = 0, q = 0, lo = 1e9, hi = -1e9;
    for (size_t i = 0; i < (size_t)kStations; ++i) { p = std::max(p, peak[i]); m = std::max(m, mean[i]); q = std::max(q, quiet[i]); lo = std::min(lo, loud[i]); hi = std::max(hi, loud[i]); std::printf("      %-10s peak %.3f  loudness %.1f dB  longest silence %.2f s\n", station((int)i).call, peak[i], loud[i], quiet[i]); }
    check(p < 0.999, "highest sample in 28 minutes", p);
    check(m < 0.001, "largest mean", m);
    check(q < 1.4, "longest silence, seconds", q);
    check(hi - lo < 4.0, "dB between stations over four minutes, talk and all", hi - lo);
    if (files) for (int st = 0; st < kStations; ++st) { char b[64]; std::snprintf(b, sizeof b, "build_ny/radio_%d.wav", st); wav(b, minute[(size_t)st]); std::printf("      wrote %s\n", b); }
}

// ---- the dial, a passing car, a shop ----
static void dial() {
    std::printf("-- the dial, and other people's radios\n");
    std::unique_ptr<CityRadio> r(new CityRadio);
    const auto t0 = Clock::now();
    r->init();
    check(since(t0) < 1.0, "seconds to make every instrument", since(t0));
    CityRadioFeed f;
    f.gain = 1.0f;
    std::vector<short> pcm(1024);
    std::vector<float> all;
    double slow = 0;
    float was = 0, kink = 0, w2 = 0;
    for (int i = 0; i < 1400; ++i) {             // round the dial, twice a second, and off
        f.station = i < 1300 ? (i / 43) % 8 - 1 : -1;
        f.clock = 500 + i * 512.0 / kRate;
        std::fill(pcm.begin(), pcm.end(), (short)0);
        r->update(f);
        const auto t = Clock::now();
        r->mixInto(pcm.data(), 512);
        slow = std::max(slow, since(t));
        for (int k = 0; k < 512; ++k) { const float x = (float)pcm[(size_t)(2 * k)] / 32768; if (i % 43 < 6) kink = std::max(kink, std::fabs(x - 2 * was + w2)); w2 = was; was = x; if (i > 1350) all.push_back(x); }
    }
    float rest = 0;
    for (float x : all) rest = std::max(rest, std::fabs(x));
    check(rest == 0.0f, "off is off", rest);
    check(kink < 0.9f, "turning the dial makes no step a drum would not", kink);
    check(slow < 0.012, "ms, the slowest 512 samples with a change of station in it", slow * 1000);
    // Full scale from the game already: added to, and still inside.
    f.station = 2; int over = 0;
    for (int i = 0; i < 200; ++i) { for (size_t k = 0; k < pcm.size(); ++k) pcm[k] = (short)(k / 50 % 2 ? 32767 : -32768); f.clock += 512.0 / kRate; r->update(f); r->mixInto(pcm.data(), 512); for (short s : pcm) over += s == -32768; }
    check(over == 0, "on top of a full-scale game it bends and does not wrap", over);
    // A car goes past with its windows up; then the same distance from a shop.
    f = CityRadioFeed{};
    std::vector<float> b(1024);
    double left = 0, right = 0, most = 0, last = 0; Heard car, shop;
    CityRadioSource s; s.id = 5; s.station = 3; s.where = RadioWhere::Passing;
    for (int i = 0; i < 900; ++i) {
        s.pos = Vec3(-60.0f + 0.134f * (float)i, 0, 4);
        f.others = &s; f.otherCount = 1; f.clock = 700 + i * 512.0 / kRate;
        r->update(f); r->mix(b.data(), 512);
        double e = 0;
        for (int k = 0; k < 512; ++k) { const double l = b[(size_t)(2 * k)], q = b[(size_t)(2 * k + 1)]; (i < 420 ? left : right) += i < 420 ? l * l - q * q : q * q - l * l; e += l * l + q * q; if (i > 380 && i < 520) { car.l.push_back((float)l); car.r.push_back((float)q); } }
        most = std::max(most, e); if (i > 890) last = std::max(last, e);
    }
    check(left > 0 && right > 0, "a passing car goes from the left ear to the right", left);
    check(last < 0.0005 * most, "... and is gone at the end of the block", last / most);
    s.where = RadioWhere::Shop; s.pos = Vec3(0, 0, 3); s.id = 77;
    for (int i = 0; i < 400; ++i) { f.clock = 900 + i * 512.0 / kRate; r->update(f); r->mix(b.data(), 512); if (i > 100) for (int k = 0; k < 512; ++k) { shop.l.push_back(b[(size_t)(2 * k)]); shop.r.push_back(b[(size_t)(2 * k + 1)]); } }
    check(colour(car).band[0] + colour(car).band[1] > 0.93, "from a passing car only the bottom comes through", colour(car).band[0] + colour(car).band[1]);
    check(colour(shop).band[0] < 0.03 && loudness(shop) > -60, "a shop's loudspeaker has no bottom at all", colour(shop).band[0]);
    int silent = 0; std::set<int> on;
    for (int i = 0; i < 1000; ++i) { const int k = CityRadio::stationOfCar(i); silent += k < 0; if (k >= 0) on.insert(k); }
    check(silent > 650 && silent < 900 && on.size() >= 4, "of a thousand cars this many are quiet", silent);
    // What the screen is told.
    int named = 0, spoken = 0, wrong = 0; std::string line;
    f = CityRadioFeed{}; f.station = 1; f.gain = 1;
    for (double t = 0; t < 3600; t += 0.5) { f.clock = t; r->update(f); const CityRadioNow& n = r->now(); named += !n.title.empty(); if (!n.line.empty() && n.line != line) { ++spoken; line = n.line; } wrong += n.kind == CityRadioTalk::Music && !n.line.empty(); wrong += n.at < 0 || n.at > n.length || n.station != 1; }
    check(named == 7200 && wrong == 0, "an hour of titles without a gap", named);
    check(spoken > 30, "lines for the subtitles in it", spoken);
    std::printf("      at eight in the evening on %s: \"%s\", %s\n", CityRadio::name(0), CityRadio::at(0, 72000).title.c_str(), CityRadio::at(0, 72000).by.c_str());
}

int main(int argc, char** argv) {
    const auto t = Clock::now();
    const bool files = argc > 1 && std::strcmp(argv[1], "-wav") == 0;
    writing();
    sound();
    air();
    dial();
    cost(files);
    std::printf("%s, %d failed, %.1f s\n", g_failed ? "NOT GOOD" : "all good", g_failed, since(t));
    return g_failed != 0;
}
