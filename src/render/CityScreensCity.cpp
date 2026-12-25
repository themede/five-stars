// CityScreensCity.cpp - news, weather, scores and what the city wants everybody to know.
#include "CityScreensShow.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm {
namespace cityscreen {
namespace {

// What the desk reads out when the game has nothing to say.
const char* const kNews[] = {
    "BRIDGE TOLL STAYS AS IT IS, SAYS MAYOR WHO CROSSED BY BOAT", "MAN RETURNS LIBRARY BOOK AFTER 41 YEARS, ASKS TO RENEW",
        "HARBOUR SEAL NAMED HONORARY PILOT", "SUBWAY RUNS ON TIME, COMMUTERS SUSPICIOUS",
    "BAKERS OF KINGS SETTLE THE QUESTION OF THE ROUND ROLL", "PARK POND FROZEN; DUCKS ASK WHERE TO GO", "TENANTS ON 9TH STREET WIN HEAT", "WATER TOWER REPAIRED BY THE GRANDSON OF ITS BUILDER",
};
std::string headline(const Scene& s, int k) {
    const std::vector<std::string>& n = s.feed.news;
    if (k < (int)n.size()) return signtype::upper(n[(size_t)k].c_str());
    return kNews[(size_t)(s.feed.day * 3 + k + s.turn / 12) % (sizeof(kNews) / sizeof(kNews[0]))];
}

void newsDesk(const Scene& s) {
    Canvas& c = s.c;
    const float W = c.W(), H = c.H(), x = W * (c.tall() ? .5f : .28f), y = H * (c.tall() ? .52f : .84f);
    c.fill(Paint::slope(hex(0x0A1E3C), hex(0x14508A), { 0, 0 }, { W, H }));
    for (int i = 0; i < 9; ++i) { const float q = std::fmod((float)i * .23f + s.t * .03f, 2.1f) - .1f;
        c.poly({ { q, 0 }, { q + .07f, 0 }, { q - .25f, H }, { q - .32f, H } }, Paint(hex(0x5FA8E8), .10f)); }
    auto w = c.window(0, 0, W, y);
    const float say = .4f + .6f * std::fabs(std::sin(s.t * 11) * std::sin(s.t * 3.7f)), nod = .006f * std::sin(s.t * 1.9f);
    c.blob({ { x - .30f, y + .04f }, { x - .25f, y - .20f }, { x, y - .29f }, { x + .25f, y - .20f }, { x + .30f, y + .04f } }, hex(0x7A1F3D));
    c.poly({ { x - .06f, y - .29f }, { x + .06f, y - .29f }, { x, y - .14f } }, hex(0xF4E9DA)); c.rect(x - .04f, y - .34f, .08f, .08f, hex(0x9B6A4B));
    c.oval(x, y - .435f + nod, .15f, .185f, hex(0x1E1512)); c.oval(x, y - .42f + nod, .108f, .138f, hex(0xB57E5C));
    c.poly(Canvas::smooth({ { x - .115f, y - .44f + nod }, { x - .08f, y - .56f + nod }, { x + .10f, y - .57f + nod }, { x + .12f, y - .44f + nod },
        { x + .03f, y - .51f + nod } }, true), hex(0x1E1512));
    for (float e : { -.042f, .042f }) c.oval(x + e, y - .435f + nod, .015f, std::fmod(s.t, 3.7f) < .13f ? .002f : .010f, hex(0x1A1210));
    c.oval(x, y - .355f + nod, .032f, .006f + .014f * say, hex(0x7C2430));
    w.back();
    if (c.tall()) {
        c.rect(0, y, W, H - y, hex(0xF3F5F7)); c.rect(0, y, W, .11f, hex(0xC8202F));
        c.text("SEVENTEEN NEWS", W * .5f, y + .080f, .058f, Look::Heavy, Vec3(1, 1, 1));
        const int k = (int)(s.t / 3.4f);
        c.story(headline(s, k).c_str(), .06f, y + .24f, W - .12f, .072f, Look::Grotesk,
            Paint(hex(0x14202E), saturate((s.t - 3.4f * (float)k) / .3f)));
        c.text(clockText(s.feed.hour, std::fmod(s.t, 1.0f) < .5f), W - .06f, H - .07f, .06f, Look::Grotesk, hex(0xC8202F), At::Right);
        return;
    }
    // The picture beside her changes with the story; the band below carries it.
    const float px = W * .53f, pw = W * .43f, py = .10f, ph = .52f;
    const int k = (int)(s.t / 3.6f);
    c.rect(px - .012f, py - .012f, pw + .024f, ph + .024f, Vec3(1, 1, 1));
    { auto v = c.window(px, py, pw, ph); const float z = s.t - 3.6f * (float)k;
      static const Vec3 sky[3] = { hex(0x86B7D8), hex(0xE59A6B), hex(0x4B5B78) };
      c.rect(px, py, pw, ph, sky[(k + s.turn) % 3]); auto g = c.turned(px, py + ph * .92f, 0, 1);
      skyline(c, 0, .32f, hex(0x26364A), (uint32_t)(k * 5 + s.turn), .03f * z); c.rect(0, 0, pw, .2f, hex(0x4B6A78)); g.back();
      if ((k + s.turn) % 2) { const float q = px + pw * (.2f + .10f * z);
          c.poly({ { q - .11f, py + ph * .86f }, { q + .13f, py + ph * .86f }, { q + .10f, py + ph * .95f }, { q - .09f, py + ph * .95f } },
          hex(0xF2F2F2)); c.rect(q - .05f, py + ph * .76f, .10f, .055f, hex(0xE2531F)); }
      else for (int i = 0; i < 4; ++i) { Pose p; p.armL = 2.4f + .3f * std::sin(s.t * 6 + (float)i);
          figure(c, px + pw * (.18f + .21f * (float)i), py + ph * 1.02f, .26f, p, i & 1 ? hex(0xC98E63) : hex(0xE8BE9C),
          i & 1 ? hex(0xC8202F) : hex(0xF1C453), hex(0x223040)); } }
    c.rect(0, H * .80f, W, .15f, hex(0xF3F5F7)); c.rect(0, H * .80f, .40f, .15f, hex(0xC8202F));
    c.text("SEVENTEEN", .20f, H * .80f + .068f, .046f, Look::Heavy, Vec3(1, 1, 1));
    c.text("NEWS", .20f, H * .80f + .125f, .040f, Look::Wide, Vec3(1, 1, 1));
    const std::string h = headline(s, k);
    const std::vector<std::string> l = signtype::wrap(h.c_str(), signtype::face(Look::Grotesk), .044f, W - .46f);
    for (size_t i = 0; i < l.size() && i < 2; ++i) c.text(l[i], .43f, H * .80f + (l.size() > 1 ? .062f : .092f) + .062f * (float)i,
        l.size() > 1 ? .042f : .050f, Look::Grotesk, hex(0x14202E), At::Left);
    c.rect(W - .22f, H * .80f - .075f, .22f, .075f, hex(0x14202E));
    c.text(clockText(s.feed.hour, std::fmod(s.t, 1.0f) < .5f), W - .11f, H * .80f - .018f, .045f, Look::Grotesk, Vec3(1, 1, 1));
}

struct Share { const char* sign; float worth; };
const Share kShares[] = { { "ORV", 42.18f }, { "TNBY", 18.40f }, { "MRZK", 71.05f }, { "FNW", 12.77f }, { "ZEF", 33.62f }, { "BLMK", 25.90f }, { "OSTR", 118.35f }, { "KUP", 9.44f }, { "WLTR", 27.31f }, { "GRND", 54.80f }, { "VOLT", 203.12f }, { "LUMN", 88.06f } };
constexpr int kShareCount = (int)(sizeof(kShares) / sizeof(kShares[0]));
// A price wanders by slow sums of sines, so any screen at any moment agrees with the rest.
float price(int i, double at) {
    const float a = (float)(at / 40.0) + (float)i * 2.3f;
    return kShares[i].worth * (1 + .030f * std::sin(a) + .017f * std::sin(a * 2.7f + 1) + .008f * std::sin(a * 7.1f + (float)i));
}
std::string money(float v) { char b[24]; std::snprintf(b, sizeof b, "%.2f", (double)v); return b; }

void exchange(const Scene& s) {
    Canvas& c = s.c;
    const float W = c.W(), H = c.H();
    const Vec3 up = hex(0x37E07A), down = hex(0xFF4B3E);
    c.fill(hex(0x05080C));
    const int rows = c.tall() ? 9 : 6;
    const float rh = H * (c.tall() ? .055f : .118f), y0 = H * (c.tall() ? .10f : .17f), tw = c.tall() ? W : W * .46f;
    c.text("EXCHANGE", .05f, y0 - .03f, c.tall() ? .075f : .070f, Look::Wide, hex(0xF2B33D), At::Left);
    for (int i = 0; i < rows; ++i) {
        const int k = (i + s.turn * 5) % kShareCount;
        const float now = price(k, s.feed.seconds), was = price(k, s.feed.seconds - 90), y = y0 + rh * ((float)i + .78f);
        if (i & 1) c.rect(0, y - rh * .78f, tw, rh, hex(0x0E1620));
        const float z = rh * .50f, d = (now / was - 1) * 100;
        c.text(kShares[k].sign, .05f, y, z, Look::Grotesk, Vec3(1, 1, 1), At::Left);
        c.text(money(now), tw * .70f, y, z, Look::Grotesk, hex(0xF2B33D), At::Right);
        const Vec3 col = d >= 0 ? up : down; const float ax = tw * .77f, ay = y - z * .45f, a = z * .38f * (d >= 0 ? 1 : -1);
        c.poly({ { ax - z * .38f, ay + a }, { ax + z * .38f, ay + a }, { ax, ay - a } }, col);
        c.text(money(std::fabs(d)), tw * .97f, y, z * .82f, Look::Grotesk, col, At::Right);
    }
    // One of them drawn out as a line that grows.
    const float gx = c.tall() ? .06f : W * .52f, gw = c.tall() ? W - .12f : W * .44f, gy = c.tall() ? H * .92f : H * .86f,
        gh = c.tall() ? H * .24f : H * .56f;
    const int k = (s.turn * 5 + (int)(s.t / 4)) % kShareCount;
    std::vector<Pt> p; float lo = 1e9f, hi = 0;
    for (int i = 0; i <= 48; ++i) { const float v = price(k, s.feed.seconds - 6.0 * (48 - i)); lo = std::min(lo, v); hi = std::max(hi, v); }
    for (int i = 0; i <= 48; ++i) p.push_back({ gx + gw * (float)i / 48.0f,
        gy - gh * (price(k, s.feed.seconds - 6.0 * (48 - i)) - lo) / std::max(.01f, hi - lo) });
    for (int i = 0; i < 5; ++i) c.line({ { gx, gy - gh * .25f * (float)i }, { gx + gw, gy - gh * .25f * (float)i } }, .003f, hex(0x223040));
    std::vector<Pt> under = p; under.push_back({ gx + gw, gy }); under.push_back({ gx, gy });
    const Vec3 col = p.back().y < p.front().y ? up : down;
    c.poly(under, Paint::slope(col, col, { 0, gy - gh }, { 0, gy }, .45f, .03f)); c.line(p, .010f, col);
    c.disc(p.back().x, p.back().y, .012f + .010f * std::fabs(std::sin(s.t * 3)), col);
    c.text(kShares[k].sign, gx, gy - gh - .04f, .075f, Look::Heavy, Vec3(1, 1, 1), At::Left);
    c.text(money(price(k, s.feed.seconds)), gx + gw, gy - gh - .04f, .065f, Look::Grotesk, hex(0xF2B33D), At::Right);
}

// The sky of a day, drawn at a point: 0 sun, 1 cloud, 2 rain, 3 snow, 4 moon.
void sky(Canvas& c, float x, float y, float r, int k, float t) {
    if (k == 0) { for (int i = 0; i < 10; ++i) { const float a = TWO_PI * (float)i / 10.0f + t * .3f;
        c.line({ { x + std::cos(a) * r * .72f, y + std::sin(a) * r * .72f }, { x + std::cos(a) * r, y + std::sin(a) * r } }, r * .11f,
        hex(0xFFC93C)); } c.disc(x, y, r * .55f, hex(0xFFC93C)); return; }
    if (k == 4) { c.disc(x, y, r * .7f, hex(0xF4EBC1));
        for (int i = 0; i < 3; ++i) c.disc(x + r * (.1f + .25f * (float)i - .3f), y + r * (.2f - .25f * (float)i), r * .11f, hex(0xD8CFA2)); return; }
    if (k == 1) c.disc(x + r * .35f, y - r * .40f, r * .42f, hex(0xFFC93C));
    const Vec3 grey = k == 1 ? Vec3(1, 1, 1) : hex(0xC5D0DA);
    c.disc(x - r * .45f, y, r * .36f, grey); c.disc(x, y - r * .22f, r * .50f, grey); c.disc(x + r * .5f, y + .02f * r, r * .34f, grey);
    c.rect(x - r * .45f, y - .05f * r, r * .95f, r * .41f, grey);
    for (int i = 0; k > 1 && i < 6; ++i) {
        const float u = std::fmod(t * (k == 2 ? 1.6f : .5f) + spread(i), 1.0f), q = x + r * (-.5f + .2f * (float)i), v = y + r * (.45f + .55f * u);
        if (k == 2) c.line({ { q, v }, { q - r * .06f, v + r * .18f } }, r * .06f, Paint(hex(0x7CC4F5), 1 - u));
            else c.star(q, v, r * .11f, r * .04f, 6, Paint(Vec3(1, 1, 1), 1 - .6f * u), t);
    }
}

void weather(const Scene& s) {
    Canvas& c = s.c;
    const float W = c.W(), H = c.H(), h = s.feed.hour;
    const bool dark = h < 6.5f || h > 19.5f;
    const int now = s.feed.snow ? 3 : s.feed.rain > .15f ? 2 : dark ? 4 : s.feed.day % 3 == 1 ? 1 : 0;
    const Vec3 a = now == 2 ? hex(0x3D5166) : dark ? hex(0x0D1B40) : now == 3 ? hex(0x7C95AD) : hex(0x1D86D8);
    c.fill(Paint::slope(a, a * 1.7f + Vec3(.05f, .05f, .05f), { 0, 0 }, { 0, H }));
    const float x = W * (c.tall() ? .5f : .25f), y = H * (c.tall() ? .24f : .34f);
    sky(c, x, y, .22f, now, s.t);
    char b[32]; std::snprintf(b, sizeof b, "%d\xC2\xB0", (int)std::lround(s.feed.celsius * 1.8f + 32));
    const float tx = W * (c.tall() ? .5f : .70f), ty = H * (c.tall() ? .53f : .42f);
    c.text(b, tx, ty, .27f, Look::Light, Vec3(1, 1, 1));
    static const char* const word[5] = { "CLEAR AND BRIGHT", "SUN AND CLOUD", "RAIN. TAKE THE UMBRELLA", "SNOW. TAKE THE TRAIN", "A CLEAR NIGHT" };
    c.text(word[now], tx, ty + .095f, .052f, Look::Grotesk, Vec3(1, 1, 1));
    std::snprintf(b, sizeof b, "WIND %d MPH", (int)std::lround(s.feed.wind * 2.24f)); c.text(b, tx, ty + .17f, .042f, Look::Light, Vec3(1, 1, 1));
    static const char* const name[7] = { "MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN" };
    const int n = c.tall() ? 3 : 5;
    for (int i = 0; i < n; ++i) {
        const int d = s.feed.day + i + 1;
        const float in = swing(s.in(.5f + .15f * (float)i)), cw = (W - .10f) / (float)n, q = .05f + cw * ((float)i + .5f),
            yy = H * (c.tall() ? .71f : .68f) + .2f * (1 - in);
        c.pill(q - cw * .45f, yy, cw * .90f, H * .27f, .03f, Paint(Vec3(1, 1, 1), .18f * in));
        c.text(name[d % 7], q, yy + .065f, .040f, Look::Grotesk, Paint(Vec3(1, 1, 1), in));
        sky(c, q, yy + .145f, .055f, (int)(spread(d * 3) * 2.8f) + (now == 3 && spread(d) > .5f ? 1 : 0), s.t);
        std::snprintf(b, sizeof b, "%d", (int)std::lround(s.feed.celsius * 1.8f + 32 + 14 * (spread(d) - .5f)));
        c.text(b, q, yy + .255f, .044f, Look::Grotesk, Paint(Vec3(1, 1, 1), in));
    }
}

void countdown(const Scene& s) {                                    // to midnight, or to the weekend, whichever is nearer
    Canvas& c = s.c;
    const float W = c.W(), H = c.H(), left = (24.0f - s.feed.hour) * 3600.0f;
    const int h = (int)(left / 3600), m = (int)(left / 60) % 60, q = (int)left % 60;
    c.fill(hex(0x0B0714));
    for (int i = 0; i < 26; ++i) {                                  // fireworks, five sparks deep
        const float u = std::fmod(s.t * .45f + .37f * (float)(i / 9), 1.0f), a = TWO_PI * (float)i / 9.0f, cx = W * (.2f + .3f * (float)(i / 9)),
            cy = H * (.24f + .12f * spread(i / 9 + 3)); static const Vec3 col[3] = { hex(0xFFD34D), hex(0xFF5C8A), hex(0x5CE1FF) };
        for (int k = 0; k < 5; ++k) { const float r = (.05f + .05f * (float)k) * swing(u) * 1.6f;
            c.disc(cx + std::cos(a) * r, cy + std::sin(a) * r + .1f * u * u, .010f * (1 - u), Paint(col[i / 9], 1 - u)); }
    }
    char b[8];
    if (c.tall()) {
        const int v[3] = { h, m, q }; static const char* const w[3] = { "HOURS", "MINUTES", "SECONDS" };
        for (int i = 0; i < 3; ++i) { const float y = H * (.38f + .19f * (float)i); std::snprintf(b, sizeof b, "%02d", v[i]);
            c.text(b, W * .40f, y, .23f, Look::Narrow, hex(0xFFE9A6));
            c.text(w[i], W * .60f, y - .02f, .050f, Look::Grotesk, hex(0xB9A8D8), At::Left); }
    } else {
        const int v[3] = { h, m, q };
        for (int i = 0; i < 3; ++i) { const float x = W * (.21f + .29f * (float)i); std::snprintf(b, sizeof b, "%02d", v[i]);
            c.pill(x - .22f, H * .34f, .44f, .40f, .04f, Paint(hex(0x2A1C44), .85f));
            c.text(b, x, H * .34f + .30f, .22f, Look::Narrow, hex(0xFFE9A6));
            c.line({ { x - .22f, H * .34f + .20f }, { x + .22f, H * .34f + .20f } }, .005f, hex(0x0B0714));
            if (i) for (float e : { .14f, .26f }) c.disc(x - W * .145f, H * .34f + e, .014f, hex(0xFFE9A6)); }
    }
    c.fitted("UNTIL TOMORROW", W * .5f, H * .14f, W * .84f, .10f, Look::Wide, Vec3(1, 1, 1));
    c.text("MAKE SOMETHING OF IT", W * .5f, H - .07f, .060f, Look::Grotesk, hex(0xB9A8D8));
}

const char* const kTeams[] = { "HARBOR", "KINGS", "RIVERMEN", "PILOTS", "BRICKS", "OWLS", "FERRIES", "COMETS" };
// The day's games: the same everywhere, further along as the evening goes on.
void game(const Scene& s, int k, int& a, int& b, int& sa, int& sb, int& inning) {
    const int g = s.feed.day * 4 + k; const float at = saturate((s.feed.hour - 13 - 2 * (float)(k % 4)) / 3.0f);
    a = (g * 2 + s.feed.day) % 8; b = (a + 1 + g % 6) % 8; inning = at <= 0 ? 0 : at >= 1 ? 10 : 1 + (int)(at * 9);
    sa = (int)(spread(g) * 8.9f * at); sb = (int)(spread(g + 500) * 8.9f * at);
}

void scores(const Scene& s) {
    Canvas& c = s.c;
    const float W = c.W(), H = c.H();
    c.fill(Paint::slope(hex(0x0F5132), hex(0x07301D), { 0, 0 }, { 0, H }));
    for (int i = 0; i < 8; i += 2) c.poly({ { W * (float)i / 8, 0 }, { W * (float)(i + 1) / 8, 0 }, { W * (float)(i + 1) / 8 - .3f, H },
        { W * (float)i / 8 - .3f, H } }, Paint(Vec3(1, 1, 1), .035f));
    c.fitted("TODAY'S GAMES", W * .5f, H * (c.tall() ? .10f : .15f), W * .8f, .095f, Look::Slab, hex(0xF7F1DC));
    for (int k = 0; k < 4; ++k) {
        int a, b, sa, sb, in; game(s, k, a, b, sa, sb, in);
        const float go = swing(s.in(.3f + .2f * (float)k)), cw = c.tall() ? W - .12f : W * .45f, ch = c.tall() ? H * .185f : H * .34f,
            x = (c.tall() ? .06f : W * (.035f + .48f * (float)(k & 1))) + (1 - go) * .4f,
            y = c.tall() ? H * (.15f + .21f * (float)k) : H * (.23f + .385f * (float)(k / 2));
        c.pill(x, y, cw, ch, .025f, Paint(hex(0xF7F1DC), go));
        for (int r = 0; r < 2; ++r) {
            const int team = r ? b : a; const float yy = y + ch * (.36f + .34f * (float)r);
            c.disc(x + .06f, yy - .022f, .028f, Paint(hex((uint32_t)(0x305070 + team * 0x1F2A13)), go));
            c.text(kTeams[team], x + .11f, yy, .052f, Look::Heavy, Paint(hex(0x14281E), go), At::Left);
            c.text(in ? std::to_string(r ? sb : sa) : "-", x + cw - .05f, yy, .062f, Look::Heavy,
                Paint((r ? sb > sa : sa > sb) ? hex(0xB3261E) : hex(0x14281E), go), At::Right);
        }
        c.text(in == 0 ? "LATER TODAY" : in > 9 ? "FINAL" : "INNING " + std::to_string(in), x + .05f, y + ch * .92f, .030f, Look::Grotesk,
            Paint(hex(0x4C6B5A), go), At::Left);
    }
}

void fight(const Scene& s) {
    Canvas& c = s.c;
    const float W = c.W(), H = c.H(), x = W * .5f, y = H * (c.tall() ? .80f : .98f), in = swing(s.in(.1f, .5f)),
        jab = std::max(0.0f, std::sin(s.t * 3.1f)), cross = std::max(0.0f, -std::sin(s.t * 3.1f));
    c.fill(hex(0xE3B23C)); c.poly({ { x + .12f, 0 }, { W, 0 }, { W, H }, { x - .12f, H } }, hex(0x9E1B1B));
    for (int e = -1; e <= 1; e += 2) {
        const float f = (float)e, go = e < 0 ? jab : cross, q = x + f * lerpf(.9f, .27f - .05f * go, in), h = c.tall() ? .62f : .70f;
        const Vec3 skin = e < 0 ? hex(0x5B3A28) : hex(0xD9A47E), glove = e < 0 ? hex(0x9E1B1B) : hex(0xE3B23C);
        c.oval(q, y - h * .90f, .075f, .10f, skin);
        c.poly(Canvas::smooth({ { q + f * .08f, y - h * .92f }, { q + f * .05f, y - h * 1.05f }, { q - f * .06f, y - h * 1.03f },
            { q - f * .02f, y - h * .96f } }, true), hex(0x1A1210));
        c.blob({ { q - .15f, y - h * .70f }, { q, y - h * .76f }, { q + .15f, y - h * .70f }, { q + .12f, y - h * .30f }, { q - .12f, y - h * .30f }
            }, skin); c.rect(q - .125f, y - h * .33f, .25f, h * .33f, glove);  c.rect(q - .125f, y - h * .33f, .25f, .035f, hex(0xF2EDE0));
        for (int k = 0; k < 2; ++k) { const float reach = k ? go : 0, sy = y - h * .66f;
            const Pt el{ q - f * (.12f + .02f * (float)k), sy + .13f - .10f * reach },
            fist{ q - f * (.10f + .20f * reach + .05f * (float)k), sy - .06f + .015f * std::sin(s.t * 7 + (float)k) };
            c.line({ { q + f * (k ? .02f : -.12f), sy }, el, fist }, .055f, skin * (k ? 1.0f : .85f)); c.disc(fist.x, fist.y, .055f, glove); }
    }
    c.fitted("DUBOIS  VS  KOVAR", x, H * (c.tall() ? .13f : .15f), W * (c.tall() ? .92f : .74f), .12f, Look::Slab, hex(0x1A0D08));
    if (s.t > 2) { auto h = c.turned(x, H * (c.tall() ? .91f : .84f), -.04f, bounce(s.in(2, .35f)));
        c.pill(-W * .46f, -.065f, W * .92f, .14f, .015f, hex(0x1A0D08));
        c.fitted("SATURDAY \xC2\xB7 15 ROUNDS \xC2\xB7 MILL STREET ARENA", 0, .025f, W * .86f, .058f, Look::Grotesk, hex(0xF4D88A)); }
}

void notice(const Scene& s) {
    Canvas& c = s.c;
    const float W = c.W(), H = c.H(); const bool hot = !s.feed.notice.empty();
    static const char* const calm[6] = { "HELLO. STAND CLEAR OF THE DOORS, OF THE EDGE AND OF EACH OTHER'S BAGS.",
        "HYDRANTS ARE FOR FIRES. DO NOT PARK ON ONE EVEN FOR A MINUTE.", "CHECK ON THE NEIGHBOUR YOU HAVE NOT SEEN THIS WEEK.",
        "THE WATER IS FINE. DRINK IT.", "IF YOU SEE SMOKE, GO DOWN THE STAIRS AND THEN CALL.", "CURB YOUR DOG. HE KNOWS WHAT HE DID." };
    const Vec3 a = hot ? hex(0xD62718) : hex(0x0B5394), ink(1, 1, 1);
    c.fill(a);
    if (hot) for (int i = -2; i < 14; ++i) { const float x = ((float)i + std::fmod(s.t * .8f, 2.0f)) * .16f;
        if (i & 1) for (float y : { 0.0f, H - .07f }) c.poly({ { x, y }, { x + .16f, y }, { x + .09f, y + .07f }, { x - .07f, y + .07f } },
        hex(0xFFD23F)); }
    c.disc(.16f, .21f, .085f, ink); c.text(hot ? "!" : "I", .16f, .21f + .052f, .105f, Look::Heavy, a);
    c.text(hot ? "CITY NOTICE" : "FROM YOUR CITY", .29f, .235f, c.tall() ? .052f : .062f, Look::Heavy, ink, At::Left);
    const std::string body = hot ? signtype::upper(s.feed.notice.c_str()) : calm[(size_t)(s.turn / 3 + s.feed.day) % 6];
    float z = .115f; while (z > .05f && .40f
        + z * 1.5f * (float)signtype::wrap(body.c_str(), signtype::face(Look::Grotesk), z, W - .16f).size() > H - .08f) z *= .92f;
    c.story(body.c_str(), .08f, .30f + z * 1.2f, W - .16f, z, Look::Grotesk, Paint(ink, s.in(.2f)));
}

void lines(const Scene& s) {                                        // how the trains run, line by line
    Canvas& c = s.c;
    static const Vec3 col[8] = { hex(0xE3342F), hex(0x2E7D4F), hex(0x7B3FA0), hex(0x1F62B5), hex(0xF28C28), hex(0x8A8D91), hex(0xE8B820),
        hex(0x9A5B2E) }; static const char* const name[8] = { "1", "4", "7", "A", "D", "S", "Q", "J" };
    static const char* const say[5] = { "GOOD SERVICE", "GOOD SERVICE", "GOOD SERVICE", "SLOW TODAY", "EVERY 8 MINUTES" };
    const float W = c.W(), H = c.H(); const int n = c.tall() ? 8 : 6;
    c.fill(hex(0x101114)); c.text("TRAINS NOW", .06f, H * (c.tall() ? .085f : .135f), c.tall() ? .060f : .075f, Look::Heavy, Vec3(1, 1, 1),
        At::Left); c.text(clockText(s.feed.hour, std::fmod(s.t, 1.0f) < .5f), W - .06f, H * (c.tall() ? .085f : .135f), c.tall() ? .058f : .070f,
        Look::Grotesk, hex(0xF2B33D), At::Right);
    const float y0 = H * (c.tall() ? .13f : .20f), rh = (H - y0 - .03f) / (float)n;
    for (int i = 0; i < n; ++i) {
        const int k = (i + s.turn) % 8, how = s.feed.snow ? 3 + i % 2 : (int)(spread(k * 11 + s.feed.day * 7 + (int)s.feed.hour) * 5) % 5;
        const float y = y0 + rh * ((float)i + .5f), r = std::min(.055f, rh * .40f);
        c.rect(.04f, y0 + rh * (float)i, W - .08f, .003f, hex(0x33363C)); c.disc(.11f, y, r, col[k]);
        c.text(name[k], .11f, y + r * .52f, r * 1.05f, Look::Grotesk, k == 6 ? hex(0x101114) : Vec3(1, 1, 1));
        c.text(say[how], .20f, y + .020f, .045f, Look::Grotesk, how == 3 ? hex(0xFFB02E) : hex(0xE9EBEE), At::Left);
        if (!c.tall()) { const float at = std::fmod(s.t * .12f + spread(k), 1.0f) * (W * .36f);
            c.line({ { W * .58f, y }, { W * .94f, y } }, .010f, col[k] * .6f);
            for (int q = 0; q < 5; ++q) c.disc(W * .58f + W * .09f * (float)q, y, .012f, hex(0xE9EBEE));
            c.pill(W * .58f + at - .035f, y - .017f, .07f, .034f, .012f, col[k]); }
    }
}

void lostCat(const Scene& s) {
    Canvas& c = s.c;
    const float W = c.W(), H = c.H(), x = W * (c.tall() ? .5f : .27f), y = H * (c.tall() ? .60f : .90f);
    const Vec3 fur = hex(0xE08A3C), dark = hex(0xB3621E);
    c.fill(hex(0xFBF7EC));
    c.blob({ { x - .20f, y }, { x - .19f, y - .22f }, { x - .08f, y - .36f }, { x + .08f, y - .36f }, { x + .19f, y - .22f }, { x + .20f, y } },
        fur); c.line(Canvas::smooth({ { x + .17f, y - .03f }, { x + .32f, y - .06f }, { x + .33f, y - .22f + .05f * std::sin(s.t * 2) },
        { x + .27f + .04f * std::sin(s.t * 2), y - .30f } }, false), .055f, fur);
    const float tilt = .18f * std::sin(s.t * .9f); auto h = c.turned(x, y - .42f, tilt);
    for (float e : { -1.0f, 1.0f }) { c.poly({ { e * .15f, -.02f }, { e * .15f, -.21f }, { e * .03f, -.11f } }, fur);
        c.poly({ { e * .13f, -.05f }, { e * .135f, -.165f }, { e * .055f, -.10f } }, hex(0xF2B8A0)); }
    c.oval(0, 0, .165f, .135f, fur); for (int i = -1; i <= 1; ++i) c.line({ { .035f * (float)i, -.12f }, { .028f * (float)i, -.065f } }, .014f, dark);
    const float shut = std::fmod(s.t, 4.2f) < .16f ? .15f : 1.0f;
    for (float e : { -1.0f, 1.0f }) { c.oval(e * .062f, -.005f, .034f, .034f * shut, hex(0xD9E86A));
        c.oval(e * .062f, -.005f, .010f, .028f * shut, hex(0x14140F));
        for (int k = 0; k < 3; ++k) c.line({ { e * .05f, .055f + .008f * (float)k }, { e * .21f, .035f + .025f * (float)k } }, .004f, hex(0x7A5A3A));
        }
    c.poly({ { -.016f, .038f }, { .016f, .038f }, { 0, .056f } }, hex(0xD9726A));
    c.line(Canvas::smooth({ { -.045f, .080f }, { -.02f, .088f }, { 0, .06f }, { .02f, .088f }, { .045f, .080f } }, false), .006f, hex(0x5A2A14));
    h.back();
    c.rect(x - .085f, y - .305f, .17f, .022f, hex(0x2E5AA8)); c.disc(x, y - .27f, .017f, hex(0xF2C230));
    const float tx = W * (c.tall() ? .5f : .72f), ty = H * (c.tall() ? .13f : .24f);
    c.fitted("LOST CAT", tx, ty, W * (c.tall() ? .84f : .46f), .16f, Look::Heavy, hex(0xC8202F));
    const float by = c.tall() ? H * .70f : H * .40f;
    static const char* const l[4] = { "ANSWERS TO PROFESSOR.", "DOES NOT ANSWER, REALLY.", "ONE WHITE FOOT. FAT.", "REWARD: ORANGE CAKE" };
    for (int i = 0; i < 4; ++i) c.text(l[i], tx, by + .095f * (float)i, c.tall() ? .055f : .050f, Look::Grotesk,
        Paint(i == 3 ? hex(0xC8202F) : hex(0x26221C), s.in(.5f + .5f * (float)i)));
}

void welcome(const Scene& s) {
    Canvas& c = s.c;
    const float W = c.W(), H = c.H(), t = s.t; const int k = (int)(t / 1.25f);
    static const char* const hello[8] = { "WELCOME", "BIENVENIDOS", u8"\u6B22\u8FCE", "BENVENUTI", u8"\uD658\uC601\uD569\uB2C8\uB2E4", "BIENVENUE",
        u8"\u0414\u041E\u0411\u0420\u041E \u041F\u041E\u0416\u0410\u041B\u041E\u0412\u0410\u0422\u042C", "WITAMY" };
    static const Vec3 g[8] = { hex(0x0B6E8A), hex(0xE5532D), hex(0x8A1C4A), hex(0x2E7D4F), hex(0x2B3A8C), hex(0xD99A1E), hex(0x5A2D82),
        hex(0xB3261E) };
    int w = (k + s.turn) % 8; if (!signtype::knows(hello[w])) w = 0;
    c.fill(g[(k + s.turn) % 8]); const Vec3 warm = hex(0xFFE7A8);
    skyline(c, H, .42f, g[(k + s.turn) % 8] * .45f, 9, t * .05f, &warm);
    const float in = saturate((t - 1.25f * (float)k) / .25f);
    c.fitted(hello[w], W * .5f, H * (c.tall() ? .34f : .40f) + .1f * (1 - swing(in)), W * .88f, .24f, Look::Heavy, Paint(Vec3(1, 1, 1), in));
    c.text("EIGHT MILLION. ROOM FOR ONE MORE.", W * .5f, H * (c.tall() ? .42f : .54f),
        signtype::fit("EIGHT MILLION. ROOM FOR ONE MORE.", signtype::face(Look::Grotesk), W * .84f, .055f), Look::Grotesk, warm);
}

void blood(const Scene& s) {
    Canvas& c = s.c;
    const float W = c.W(), H = c.H(), x = W * (c.tall() ? .5f : .25f), y = H * (c.tall() ? .34f : .52f),
        full = .15f + .85f * ease(std::fmod(s.t, 4.5f) / 3.2f), r = .24f; const Vec3 red = hex(0xC8102E);
    c.fill(hex(0xFBEFEF));
    const std::vector<Pt> drop = Canvas::smooth({ { x, y - r * 1.5f }, { x + r * .45f, y - r * .55f }, { x + r * .92f, y + r * .25f },
        { x + r * .62f, y + r * .88f }, { x, y + r * 1.08f }, { x - r * .62f, y + r * .88f }, { x - r * .92f, y + r * .25f },
        { x - r * .45f, y - r * .55f } }, true);
    c.poly(drop, hex(0xF3CACA)); { auto w = c.window(0, y + r * 1.1f - 2.65f * r * full, W, H); c.poly(drop, red); } c.line(drop, .012f, red, true);
    for (int i = 0; i < 2; ++i) { const float b = std::fmod(s.t, 1.0f) < .3f ? .02f : 0;
        c.rect(x - .028f - b * .3f, y - .10f, .056f, .20f, Vec3(1, 1, 1)); c.rect(x - .10f, y - .028f, .20f, .056f, Vec3(1, 1, 1)); }
    lockup(c, W * (c.tall() ? .5f : .70f), H * (c.tall() ? .74f : .42f), W * (c.tall() ? .84f : .50f), "GIVE A PINT", "GET A BISCUIT AND A STORY",
        Look::Heavy, red, s.in(.3f));
    c.text("CITY HOSPITAL, TODAY UNTIL SIX", W * (c.tall() ? .5f : .70f), H * (c.tall() ? .92f : .78f), c.tall() ? .048f : .046f, Look::Grotesk,
        hex(0x4A1A22));
}

void lottery(const Scene& s) {
    Canvas& c = s.c;
    const float W = c.W(), H = c.H(); c.fill(Paint::round(hex(0x2A9D4F), hex(0x0B4A26), { W * .5f, H * .55f }, .9f));
    c.fitted("LUCKY SEVEN", W * .5f, H * (c.tall() ? .17f : .21f), W * .86f, .13f, Look::Script, hex(0xFFE36B));
    const int n = 6, per = c.tall() ? 2 : 6; const float r = c.tall() ? .16f : .125f;
    for (int i = 0; i < n; ++i) {
        const float in = s.in(.6f + .9f * (float)i, .7f); if (in <= 0) continue;
        const float tx = c.tall() ? W * (.30f + .40f * (float)(i % per)) : W * ((float)i + .5f) / (float)n,
            ty = c.tall() ? H * (.33f + .19f * (float)(i / per)) : H * .52f, x = lerpf(-.3f, tx, swing(in)),
            no = 1 + std::floor(spread(s.feed.day * 6 + i) * 48);
        auto h = c.turned(x, ty, -(1 - in) * 9); const Vec3 col = i == 5 ? hex(0xE63946) : hex(0xFFF7E0);
        c.disc(.015f, .02f, r, Paint(Vec3(), .3f)); c.disc(0, 0, r, Paint::round(col, col * .72f, { -r * .3f, -r * .4f }, r * 1.6f));
        c.text(std::to_string((int)no), 0, r * .36f, r * .72f, Look::Heavy, i == 5 ? Vec3(1, 1, 1) : hex(0x14301E));
    }
    c.text("YESTERDAY'S NUMBERS. TONIGHT'S ARE OUT THERE.", W * .5f, H * .90f,
        signtype::fit("YESTERDAY'S NUMBERS. TONIGHT'S ARE OUT THERE.", signtype::face(Look::Grotesk), W * .92f, .055f), Look::Grotesk,
        Paint(Vec3(1, 1, 1), s.in(5.5f)));
}

void ribbons(const Scene& s) {                                      // nothing is sold here for ten seconds
    Canvas& c = s.c;
    const float W = c.W(), H = c.H();
    static const Vec3 col[6] = { hex(0xF94144), hex(0xF8961E), hex(0xF9C74F), hex(0x90BE6D), hex(0x43AA8B), hex(0x577590) };
    c.fill(hex(0x10131C));
    for (int i = 0; i < 18; ++i) {
        std::vector<Pt> p; const float y = H * ((float)i + .5f) / 18.0f;
        for (int k = 0; k <= 14; ++k) { const float u = (float)k / 14.0f;
            p.push_back({ u * (W + .2f) - .1f,
            y + .16f * std::sin(u * 5 + s.t * .8f + (float)i * .35f + (float)s.turn) * std::sin(s.t * .4f + u * 3) }); }
        c.line(Canvas::smooth(p, false, 3), H / 18.0f * (.55f + .4f * std::sin(s.t * .9f + (float)i * .8f)),
            Paint(lerp(col[i % 6], col[(i + 1) % 6], .5f + .5f * std::sin(s.t + (float)i)), .92f));
    }
}
} // namespace

// The words of the bands come from the same desk; Bands asks for them here.
std::string deskLine(const Scene& s, int k) { return headline(s, k); }
std::string shareLine(int k, double at, bool& up) { const int i = k % kShareCount; const float now = price(i, at), was = price(i, at - 90);
    up = now >= was; return std::string(kShares[i].sign) + " " + money(now); }
std::string gameLine(const Scene& s, int k) { int a, b, sa, sb, in; game(s, k, a, b, sa, sb, in); return in == 0 ? std::string(kTeams[a]) + " AT " + kTeams[b] + " LATER" : std::string(kTeams[a]) + " " + std::to_string(sa) + "  " + kTeams[b] + " " + std::to_string(sb) + (in > 9 ? "  FINAL" : "  INNING " + std::to_string(in)); }

void listCity(std::vector<Listing>& l) {
    l.push_back({ "News desk", Sort::News, Wide | Tall, 10.8f, newsDesk });
    l.push_back({ "Exchange", Sort::News, Wide | Tall, 8, exchange });
    l.push_back({ "Weather", Sort::News, Wide | Tall, 8, weather });
    l.push_back({ "Countdown", Sort::Art, Wide | Tall, 8, countdown, 18, 24 });
    l.push_back({ "Scores", Sort::Sport, Wide | Tall, 8, scores });
    l.push_back({ "Dubois v Kovar", Sort::Sport, Wide | Tall, 8, fight });
    l.push_back({ "City notice", Sort::Public, Wide | Tall, 8, notice });
    l.push_back({ "Trains now", Sort::Public, Wide | Tall, 9, lines });
    l.push_back({ "Lost cat", Sort::Public, Wide | Tall, 8, lostCat });
    l.push_back({ "Welcome", Sort::Public, Wide | Tall, 10, welcome });
    l.push_back({ "Give a pint", Sort::Public, Wide | Tall, 9, blood });
    l.push_back({ "Lucky Seven", Sort::Public, Wide | Tall, 9, lottery });
    l.push_back({ "Ribbons", Sort::Art, Wide | Tall, 10, ribbons });
}

} // namespace cityscreen
} // namespace pm
