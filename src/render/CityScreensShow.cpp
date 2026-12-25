// CityScreensShow.cpp - the list, the timetable, and what several programmes draw.
#include "CityScreensShow.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace cityscreen {

const std::vector<Listing>& listings() {
    static const std::vector<Listing> all = [] {
        std::vector<Listing> l;
        listFashion(l); listTable(l); listGoods(l); listStage(l); listCity(l); listBands(l);
        return l;
    }();
    return all;
}

namespace {
bool onAir(const Listing& l, float hour) { return l.from <= l.to ? hour >= l.from && hour < l.to : hour >= l.from || hour < l.to; }
// How much of each sort a place carries.
float taste(Spot s, Sort k) {
    //                              advert show  news  sport public art
    static const float mix[(int)Spot::Count][6] = { { 1.0f, 1.2f, .7f, .5f, .15f, .35f }, { 1.0f, .5f, .5f, .8f, .1f, .5f },
        { 1.0f, 1.0f, .3f, .2f, .9f, .2f },
                                                    { .8f, .9f, .6f, .3f, 1.3f, .3f }, { 1.0f, 1.0f, .4f, .4f, .4f, .1f } };
    return mix[(int)s][(int)k];
}
constexpr float kChange = .7f;
constexpr int   kTurns = 12;                                        // programmes in one round of a screen
}

// A screen has a round of twelve programmes drawn by lot from what may run there. The
// round lasts as long as they do together; where the clock stands in it says what is on.
Slot whatIsOn(Spot spot, int shape, int screen, const CityScreensFeed& feed) {
    const std::vector<Listing>& all = listings();
    int  round[kTurns];
    float length = 0;
    float sum = 0;
    static thread_local std::vector<std::pair<int, float>> may;
    may.clear();
    for (int i = 0; i < (int)all.size(); ++i)
        if ((all[(size_t)i].shapes & shape) && onAir(all[(size_t)i], feed.hour)) { const float w = taste(spot, all[(size_t)i].sort);
            may.push_back({ i, w }); sum += w; }
    if (may.empty()) return { -1, 0, 0, -1, 1 };
    const float share = 1.0f / (float)kTurns;
    // One comb of evenly spaced lots, shifted for each screen: the same thing cannot
    // come twice in a row unless the list is shorter than the round.
    float shift = std::fmod(spread(screen * 7 + (int)spot * 131) + .381966f * (float)screen, 1.0f);
    for (int k = 0; k < kTurns; ++k) {
        float at = std::fmod(shift + share * (float)((k * 5) % kTurns) + .7f * share * spread(screen * 31 + k), 1.0f) * sum;
        size_t j = 0;
        while (j + 1 < may.size() && at >= may[j].second) at -= may[j++].second;
        if (k > 0 && may.size() > 1 && may[j].first == round[k - 1]) j = (j + 1) % may.size();
        round[k] = may[j].first;
        length += all[(size_t)round[k]].len;
    }
    const double now = feed.seconds + 13.7 * screen;
    const int turn = (int)std::floor(now / length);
    float t = (float)(now - (double)turn * length);
    int k = 0;
    while (k + 1 < kTurns && t >= all[(size_t)round[k]].len) t -= all[(size_t)round[k++]].len;
    return { round[k], turn * kTurns + k, t, round[(k + kTurns - 1) % kTurns], saturate(t / kChange) };
}

void paintNow(Canvas& c, Canvas& spare, const Slot& s, const CityScreensFeed& feed) {
    const std::vector<Listing>& all = listings();
    if (s.listing < 0) { c.fill(hex(0x050507)); return; }
    const Listing& l = all[(size_t)s.listing];
    if (s.change >= 1 || s.before < 0 || s.before == s.listing) { l.paint(Scene{ c, s.t, l.len, feed, s.turn }); return; }
    const Listing& b = all[(size_t)s.before];
    b.paint(Scene{ c, b.len - .01f, b.len, feed, s.turn - 1 });
    l.paint(Scene{ spare, s.t, l.len, feed, s.turn });
    c.over(spare, s.change, s.turn % 3);
}

std::string clockText(float hour, bool blink) {
    const int m = (int)(hour * 60.0f) % 1440, h = (m / 60) % 12;
    std::string s = std::to_string(h ? h : 12);
    s += blink ? ":" : " ";
    s += (char)('0' + m % 60 / 10);
    s += (char)('0' + m % 10);
    return s;
}

void lockup(Canvas& c, float x, float y, float width, const char* name, const char* line, Look face, const Vec3& ink, float in) {
    if (in <= 0) return;
    const float k = swing(in), high = signtype::fit(name, signtype::face(face), width, .30f);
    const float small = signtype::fit(line, signtype::face(Look::Grotesk), width * .96f, std::max(.052f, high * .34f));
    const float top = y - .5f * (high + small * 1.9f);
    c.text(name, x, top + high + .06f * (1 - k), high, face, Paint(ink, k));
    c.text(line, x, top + high + small * 1.9f + .10f * (1 - k), small, Look::Grotesk, Paint(ink, k * .92f));
}

void bottle(Canvas& c, float x, float y, float h, const Vec3& glass, const Vec3& label, float fill) {
    const float r = .155f * h;
    auto side = [&](float sx) {
        return std::vector<Pt>{ { x + sx * r * .92f, y }, { x + sx * r, y - .04f * h }, { x + sx * r, y - .22f * h },
            { x + sx * r * .84f, y - .34f * h }, { x + sx * r * .98f, y - .50f * h },
                                { x + sx * r * .62f, y - .68f * h }, { x + sx * r * .38f, y - .80f * h }, { x + sx * r * .36f, y - .95f * h } };
    };
    std::vector<Pt> a = Canvas::smooth(side(1), false), b = Canvas::smooth(side(-1), false);
    a.insert(a.end(), b.rbegin(), b.rend());
    c.poly(a, Paint::slope(lerp(glass, Vec3(1, 1, 1), .18f), glass * .55f, { x - r, y }, { x + r, y }));
    if (fill < 1) { auto w = c.window(x - 1.1f * r, y - h, 2.2f * r, h * (.2f + .7f * (1 - fill)));
        c.poly(a, Paint(lerp(glass, Vec3(1, 1, 1), .5f), .5f)); }
    c.rect(x - r * .97f, y - .50f * h, r * 1.94f, .21f * h, label);
    c.pill(x - r * .46f, y - h, r * .92f, .06f * h, .01f * h, lerp(label, Vec3(1, 1, 1), .3f));
    c.line({ { x - r * .62f, y - .06f * h }, { x - r * .62f, y - .27f * h } }, .025f * h, Paint(Vec3(1, 1, 1), .45f));
    c.line({ { x - r * .30f, y - .72f * h }, { x - r * .22f, y - .92f * h } }, .018f * h, Paint(Vec3(1, 1, 1), .45f));
}

void figure(Canvas& c, float x, float y, float h, const Pose& p, const Vec3& skin, const Vec3& top, const Vec3& legs, bool skirt) {
    // Hips at .52 of the height, shoulders at .82; limbs are capsules, the trunk a shield.
    const Pt hip{ x, y - .515f * h };
    const Pt neck{ x + std::sin(p.lean) * .31f * h, hip.y - std::cos(p.lean) * .31f * h };
    auto limb = [&](Pt from, float a, float b, float upper, float lower, float t0, float t1, const Vec3& u, const Vec3& l) {
        const Pt k{ from.x + std::sin(a) * upper * h, from.y + std::cos(a) * upper * h },
            e{ k.x + std::sin(a + b) * lower * h, k.y + std::cos(a + b) * lower * h };
        c.line({ k, e }, t1 * h, l);
        c.line({ from, k }, t0 * h, u);
        return e;
    };
    const Pt sl{ neck.x + .075f * h, neck.y + .02f * h }, sr{ neck.x - .075f * h, neck.y + .02f * h };
    const Pt hr = limb(sr, p.armR, p.foreR, .165f, .16f, .058f, .044f, top * .8f, skirt ? skin : top * .8f);
    c.disc(hr.x, hr.y, .024f * h, skin);
    for (int i = 0; i < 2; ++i) {
        const Pt f = limb({ hip.x + (i ? .034f : -.034f) * h, hip.y }, i ? p.legL : p.legR, i ? p.shinL : p.shinR, .255f, .245f, .085f, .058f,
            skirt ? skin : legs * (i ? 1.0f : .8f), skirt ? skin : legs * (i ? 1.0f : .8f));
        c.oval(f.x + .022f * h, f.y + .008f * h, .046f * h, .02f * h, legs * .4f);
    }
    if (skirt) c.poly({ { hip.x - .06f * h, hip.y - .06f * h }, { hip.x + .06f * h, hip.y - .06f * h },
        { hip.x + (.11f + .3f * std::sin(p.legL)) * h, hip.y + .16f * h }, { hip.x + (-.11f + .3f * std::sin(p.legR)) * h, hip.y + .16f * h } },
        legs);
    c.blob({ { sr.x - .02f * h, sr.y - .02f * h }, { neck.x, neck.y - .012f * h }, { sl.x + .02f * h, sl.y - .02f * h },
        { hip.x + .068f * h, hip.y - .02f * h }, { hip.x, hip.y + .03f * h }, { hip.x - .068f * h, hip.y - .02f * h } }, top);
    const Pt hl = limb(sl, p.armL, p.foreL, .165f, .16f, .058f, .044f, top, skirt ? skin : top);
    c.disc(hl.x, hl.y, .024f * h, skin);
    const Pt head{ neck.x + std::sin(p.lean + p.head) * .085f * h, neck.y - std::cos(p.lean + p.head) * .085f * h };
    c.line({ neck, head }, .042f * h, skin * .9f);
    c.oval(head.x, head.y - .012f * h, .044f * h, .056f * h, skin, p.head);
}

void skyline(Canvas& c, float base, float high, const Vec3& col, uint32_t seed, float shift, const Vec3* lights) {
    const float w = .085f;
    const int first = (int)std::floor(shift / w);
    for (int i = first; (float)i * w - shift < c.W(); ++i) {
        const int k = i + (int)(seed * 97u);
        const float x = (float)i * w - shift, h = high * (.35f + .65f * spread(k) * spread(k + 5)), y = base - h;
        c.rect(x, y, w * 1.02f, h + .002f, col);
        if (spread(k + 11) > .62f) c.poly({ { x + .02f, y }, { x + w * .5f, y - .16f * high }, { x + w - .02f, y } }, col);
        if (spread(k + 12) > .80f) c.rect(x + .5f * w - .003f, y - .26f * high, .006f, .27f * high, col);
        if (!lights) continue;
        for (int r = 0; (float)r * .034f < h - .03f; ++r)
            for (int q = 0; q < 3; ++q)
                if (spread(k * 97 + r * 13 + q) > .52f) c.rect(x + .012f + .024f * (float)q, y + .014f + .034f * (float)r, .013f, .018f,
                    Paint(*lights, .55f + .45f * spread(k + r * 7 + q)));
    }
}

} // namespace cityscreen
} // namespace pm
