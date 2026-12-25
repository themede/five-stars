// CityScreensBands.cpp - long low screens: the ribbon round a building and the roof of a cab.
#include "CityScreensShow.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace cityscreen {
std::string deskLine(const Scene& s, int k);
std::string shareLine(int k, double at, bool& up);
std::string gameLine(const Scene& s, int k);

namespace {
// Words that run from right to left as lamps: `x` is where the run has got to. Returns its length.
struct Word { std::string s; Vec3 col; };
void run(const Scene& s, const std::vector<Word>& w, float speed, Look face, float high) {
    Canvas& c = s.c;
    const float gap = high * 1.4f, y = .5f * (c.H() + high);
    float all = 0;
    std::vector<float> len;
    for (const Word& i : w) { len.push_back(signtype::measure(i.s.c_str(), signtype::face(face), high) + gap); all += len.back(); }
    float x = c.W() * .35f - s.t * speed;
    while (x > 0) x -= all;
    for (size_t i = 0; x < c.W(); i = (i + 1) % w.size()) { if (x + len[i] > 0) c.text(w[i].s, x, y, high, face, w[i].col, At::Left); x += len[i]; }
}
// The gaps between the lamps.
void lamps(Canvas& c) {
    for (int y = 0; y < c.high(); ++y) { uint8_t* p = c.row(y);
        for (int x = 0; x < c.wide(); ++x) if (y % 4 == 3 || x % 4 == 3) for (int k = 0; k < 3; ++k) p[x * 4 + k] = (uint8_t)(p[x * 4 + k] * 5 / 8); }
}

void newsBand(const Scene& s) {
    s.c.fill(hex(0x0A0400)); std::vector<Word> w;
    if (!s.feed.notice.empty()) w.push_back({ signtype::upper(s.feed.notice.c_str()), hex(0xFF4030) });
    for (int k = 0; k < 6; ++k) { w.push_back({ deskLine(s, k), hex(0xFFA51E) }); w.push_back({ u8"\u00B7", hex(0xFF4030) }); }
    run(s, w, 1.9f, Look::Grotesk, .56f); lamps(s.c);
}
void shareBand(const Scene& s) {
    s.c.fill(hex(0x020605)); std::vector<Word> w;
    for (int k = 0; k < 12; ++k) { bool up; const std::string a = shareLine(k, s.feed.seconds, up);
        w.push_back({ a + (up ? " +" : " -"), up ? hex(0x39F07E) : hex(0xFF5040) }); }
    run(s, w, 1.6f, Look::Grotesk, .54f); lamps(s.c);
}
void gameBand(const Scene& s) {
    s.c.fill(hex(0x02060E)); std::vector<Word> w;
    for (int k = 0; k < 4; ++k) { w.push_back({ gameLine(s, k), hex(0xF4F6FF) }); w.push_back({ "*", hex(0x4F9BFF) }); }
    run(s, w, 1.7f, Look::Grotesk, .54f); lamps(s.c);
}
void timeBand(const Scene& s) {                                     // time and temperature, over and over, as on a bank
    Canvas& c = s.c; c.fill(hex(0x070302));
    const std::string a = clockText(s.feed.hour, std::fmod(s.t, 1.0f) < .5f),
        b = std::to_string((int)std::lround(s.feed.celsius * 1.8f + 32)) + u8"\u00B0";
    for (int i = 0; i < 4; ++i) { const float x = c.W() * ((float)i + .5f) / 4.0f;
        c.text(((int)(s.t / 2) + i) & 1 ? a : b, x, .5f * (c.H() + .66f), .66f, Look::Wide, i & 1 ? hex(0xFFD36B) : hex(0xFF7A2E)); }
    lamps(c);
}
void chevrons(const Scene& s) {
    Canvas& c = s.c; c.fill(hex(0x0C0212)); const float d = .62f, go = std::fmod(s.t * 1.5f, 1.0f) * d;
    static const Vec3 col[4] = { hex(0xFF2E88), hex(0xFFB52E), hex(0x2EE6FF), hex(0x9B5CFF) }; const int k0 = (int)(s.t * 1.5f);
    for (int i = -2; (float)i * d < c.W() + d; ++i) { const float x = (float)i * d + go; const Vec3& k = col[((i - k0) % 4 + 4) % 4];
        c.poly({ { x, 0 }, { x + d * .55f, 0 }, { x + d * .95f, .5f }, { x + d * .55f, 1 }, { x, 1 }, { x + d * .40f, .5f } }, k); }
    const float w = signtype::measure("ALL NIGHT LONG", signtype::face(Look::Heavy), .52f);
    for (float u : { .25f, .75f }) { c.rect(c.W() * u - w * .5f - .3f, 0, w + .6f, 1, hex(0x0C0212));
        c.text("ALL NIGHT LONG", c.W() * u, .76f, .52f, Look::Heavy, Vec3(1, 1, 1)); }
}
void bulbsBand(const Scene& s) {                                    // three rows of coloured bulbs in a wave
    Canvas& c = s.c; c.fill(hex(0x140404));
    const int n = 96; for (int i = 0; i < n; ++i) for (int r = 0; r < 4; ++r) {
        const float v = .5f + .5f * std::sin((float)i * .22f - s.t * 4 + (float)r * .6f);
        c.disc(c.W() * ((float)i + .5f) / (float)n, .14f + .24f * (float)r, .065f, lerp(hex(0x3A1008), v > .5f ? hex(0xFFE08A) : hex(0xFF5A2A), v)); }
}

// ---- the roof of a cab: one glance at thirty feet -------------------------
void capLine(const Scene& s, const char* name, const char* line, const Vec3& ground, const Vec3& ink, Look face) {
    Canvas& c = s.c; c.fill(ground); const float k = swing(s.in(0, .4f)), h = signtype::fit(name, signtype::face(face), c.W() * .88f, .46f);
    c.text(name, c.W() * .5f + (1 - k) * c.W(), .16f + .46f, h, face, ink);
    c.text(line, c.W() * .5f - (1 - k) * c.W(), .88f, signtype::fit(line, signtype::face(Look::Grotesk), c.W() * .9f, .15f), Look::Grotesk, ink);
}
void cabCola(const Scene& s) { capLine(s, "ORVELLO", "THE BIG COLD COLA", hex(0xD81E26), hex(0xFFF1DE), Look::Brush);
    const float x = s.c.W() * (s.t / s.len * 1.6f - .3f);
    s.c.poly({ { x, 0 }, { x + .2f, 0 }, { x - .1f, 1 }, { x - .3f, 1 } }, Paint(Vec3(1, 1, 1), .16f).lit()); }
void cabShow(const Scene& s) { capLine(s, "BRASS!", "MERIDIAN THEATRE NIGHTLY", hex(0x5A0C16), hex(0xF9D976), Look::Slab); Canvas& c = s.c;
    for (int i = 0; i < 26; ++i) for (float y : { .06f, .95f }) c.disc(c.W() * ((float)i + .5f) / 26.0f, y, .032f,
    (i + (int)(s.t * 9)) % 3 ? hex(0x8A4A14) : hex(0xFFF1B8)); }
void cabHat(const Scene& s) { capLine(s, "DOLLOWAY", s.feed.rain > .15f ? "YOUR HAIR IS GETTING WET" : "THIS HEAD COULD BE YOURS", hex(0xF0E2BE),
    hex(0x2A1A14), Look::Slab); }
void cabTime(const Scene& s) { capLine(s, clockText(s.feed.hour, std::fmod(s.t, 1.0f) < .5f).c_str(), "OSTRADA. THE HOUR IS YOURS", hex(0x0D1B2A),
    hex(0xF0DDB0), Look::Didone); }
void cabNoodle(const Scene& s) {
    capLine(s, "NOODLE DOCK", s.feed.hour < 5 || s.feed.hour > 22 ? "STILL OPEN. OF COURSE" : "TURN LEFT NOW", hex(0x12203A), hex(0xFFD36B),
    Look::Wide); }
void cabNews(const Scene& s) {
    Canvas& c = s.c; c.fill(hex(0xF3F5F7)); c.rect(0, 0, c.W(), .30f, hex(0xC8202F));
    c.text("SEVENTEEN NEWS", .10f, .225f, .15f, Look::Heavy, Vec3(1, 1, 1), At::Left);
    const std::string h = deskLine(s, s.turn % 4); const float z = .30f, len = signtype::measure(h.c_str(), signtype::face(Look::Grotesk), z);
    c.text(h, c.W() * .3f - s.t * (len / s.len), .80f, z, Look::Grotesk, hex(0x14202E), At::Left);
}
} // namespace

void listBands(std::vector<Listing>& l) {
    l.push_back({ "News band", Sort::News, Band, 40, newsBand });
    l.push_back({ "Share band", Sort::News, Band, 24, shareBand });
    l.push_back({ "Score band", Sort::Sport, Band, 18, gameBand });
    l.push_back({ "Time band", Sort::Public, Band, 10, timeBand });
    l.push_back({ "Chevrons", Sort::Art, Band, 9, chevrons });
    l.push_back({ "Bulb wave", Sort::Art, Band, 9, bulbsBand });
    l.push_back({ "Cab: Orvello", Sort::Advert, Strip, 6, cabCola });
    l.push_back({ "Cab: Brass!", Sort::Show, Strip, 6, cabShow });
    l.push_back({ "Cab: Dolloway", Sort::Advert, Strip, 6, cabHat });
    l.push_back({ "Cab: Ostrada", Sort::Advert, Strip, 6, cabTime });
    l.push_back({ "Cab: Noodle Dock", Sort::Advert, Strip, 6, cabNoodle });
    l.push_back({ "Cab: news", Sort::News, Strip, 9, cabNews });
}

} // namespace cityscreen
} // namespace pm
