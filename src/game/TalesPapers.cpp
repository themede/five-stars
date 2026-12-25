// TalesPapers.cpp - letters, front pages, posters, ledgers, music and photographs, held
// up to the eye; and the twelve small pictures of the tales. Like the story's, they are
// drawn, not stored: a few dozen rectangles, discs and lines each, in one ink.
#include "TalesScreen.h"
#include "StoryPen.h"

namespace pm {
using namespace jobink;
using namespace storyink;
namespace {
const UiColor kBlue(0.16f, 0.22f, 0.42f), kRed(0.52f, 0.13f, 0.11f), kPosterRed(0.58f, 0.16f, 0.12f), kCream(0.95f, 0.91f, 0.80f);
const Vec3 kPhoto(0.93f, 0.90f, 0.84f);
}

void TaleScreen::paper(StoryPen& p, const TalePaper& s) {
    using K = TalePaperKind;
    const bool news = s.kind == K::News, photo = s.kind == K::Photo, poster = s.kind == K::Poster, score = s.kind == K::Score, ledger = s.kind == K::Ledger;
    const float in = 2.2f * p.cell, big = 0.92f * p.h - 2.6f * p.line, lh = (score ? 1.7f : poster ? 1.45f : 1.25f) * p.line;
    // As wide as reads well; wider when it would not fit under one another.
    float w = std::min((news ? 72.0f : photo ? 74.0f : poster ? 50.0f : 62.0f) * p.cell, 0.92f * p.w), h = 0.0f, pic = 0.0f, head = 0.0f, high = 0.0f, small_ = 1.0f;
    const float foothigh = 1.25f * p.line;
    std::vector<std::string> body, foot, title;
    for (;; w = std::min(w * 1.12f, 0.92f * p.w)) {
        if (w >= 0.919f * p.w) small_ *= 0.88f;
        const float room = w - 2.0f * in;
        const bool large = news || poster;
        body = p.lines(s.text, room);
        foot = p.lines(s.foot, room);
        title = large ? std::vector<std::string>() : p.lines(s.title, room);
        high = large ? std::min((poster ? 0.085f : 0.055f) * w, 2.4f * p.line) * small_ : 0.0f;
        head = large ? p.headline(0, 0, room, high, 3, s.title, kPrint, true, true) : 0.0f;
        const float words = head + lh * (float)body.size() + foothigh * (float)(foot.size() + title.size()) + (large ? 3.6f : 1.8f) * p.line;
        pic = photo ? 0.60f * room : poster ? 0.40f * room : news ? 0.30f * room : 0.0f;
        pic = std::min(pic, std::max(big - words - 2.0f * in, 0.0f));
        if (pic < 3.0f * p.line) pic = 0.0f;
        h = 2.0f * in + words + pic;
        if (h <= big || small_ < 0.3f) break;
    }
    const float x = 0.5f * (p.w - w), y0 = std::max(0.5f * (p.h - 1.8f * p.line - h), 0.0f), left = x + in, room = w - 2.0f * in;
    p.fill(0, 0, p.w, p.h, UiColor(0.02f, 0.02f, 0.03f, 0.62f));
    p.fill(x + 5.0f * p.s, y0 + 6.0f * p.s, w, h, UiColor(0, 0, 0, 0.45f));
    p.fill(x, y0, w, h, news ? kNews : poster ? kCream : photo ? UiColor(0.95f, 0.93f, 0.88f) : kSheet);
    float y = y0 + in;
    auto put = [&](const std::vector<std::string>& l, const UiColor& c, bool middle, float pitch) {
        for (const std::string& t : l) { p.ink(middle ? left + 0.5f * (room - p.width(t)) : left, y, t, c); y += pitch; }
    };
    if (news) {
        y += p.headline(left, y, room, high, 3, s.title, kPrint, true) + 0.6f * p.line;
        p.fill(left, y, room, 2.0f * p.s, kPrint);
        p.fill(left, y + 4.0f * p.s, room, 1.0f * p.s, kPrint);
        y += 0.9f * p.line;
        if (pic > 0.0f) { picture(p, s.picture, left, y, room, pic - 0.6f * p.line, Vec3(0.86f, 0.85f, 0.81f)); y += pic; }
        put(body, kPrint, false, lh);
        y += 0.4f * p.line;
        p.fill(left, y, room, 1.0f * p.s, kPrint);
        y += 0.5f * p.line;
        put(foot, kFaded, false, foothigh);
    } else if (poster) {
        p.edge(x + 0.5f * in, y0 + 0.5f * in, w - in, h - in, kPosterRed, 3.0f * p.s);
        y += p.headline(left, y, room, high, 3, s.title, kPosterRed, true) + 0.9f * p.line;
        if (pic > 0.0f) { picture(p, s.picture, left + 0.1f * room, y, 0.8f * room, pic - 0.8f * p.line, Vec3(0.95f, 0.80f, 0.56f)); y += pic; }
        put(body, kPrint, true, lh);
        y += 0.8f * p.line;
        put(foot, kFaded, true, foothigh);
    } else if (photo) {
        if (pic > 0.0f) picture(p, s.picture, left, y, room, pic, kPhoto);
        y += pic + 0.6f * p.line;
        put(title, kPrint, false, foothigh);
        y += 0.3f * p.line;
        put(body, kFaded, false, lh);
        y += 0.5f * p.line;
        put(foot, kBlue, false, foothigh);              // in ink, by hand
    } else {
        put(title, ledger ? kRed : kFaded, score, foothigh);
        y += 0.4f * p.line;
        p.fill(left, y, room, 1.0f * p.s, kFaded);
        y += 0.5f * p.line;
        for (size_t i = 0; i < body.size(); ++i) {
            const float at = y + lh * (float)i;
            if (ledger) p.fill(left, at + 1.13f * p.line, room, 1.0f * p.s, kRule);
            // Between the staves, where words are written.
            if (score) for (int k = 0; k < 5; ++k) p.fill(left, at + p.line + 0.10f * p.line * (float)k + 0.08f * p.line, room, 1.0f, UiColor(kFaded.r, kFaded.g, kFaded.b, 0.45f));
        }
        put(body, kPrint, false, lh);
        y += 0.6f * p.line;
        put(foot, ledger ? kFaded : kBlue, false, foothigh);
    }
    p.middle(0.5f * p.w, p.h - 1.7f * p.line, "[Enter] put it away", kDim);
}

void TaleScreen::picture(StoryPen& p, TalePicture what, float x, float y, float w, float h, const Vec3& ink) {
    if (w < 8.0f || h < 8.0f) return;
    auto tone = [&](float v, float a = 1.0f) { return UiColor(ink.x * v, ink.y * v, ink.z * v, a); };
    auto at = [&](float u, float v, float uw, float vh, float c, float a = 1.0f) {        // shares of the picture, from its upper left
        const float x0 = saturate(u), v0 = saturate(v), x1 = saturate(u + uw), v1 = saturate(v + vh);
        p.fill(x + x0 * w, y + v0 * h, (x1 - x0) * w, (v1 - v0) * h, tone(c, a));
    };
    auto to = [&](float u0, float v0, float u1, float v1, float c, float thick) { p.stroke(x + u0 * w, y + v0 * h, x + u1 * w, y + v1 * h, tone(c), std::max(thick * h, 1.0f)); };
    auto disc = [&](float u, float v, float r, float c, float a = 1.0f) { p.disc(x + u * w, y + v * h, r * std::min(w, h), tone(c, a)); };
    auto dusk = [&](float down, float a, float b) { for (int i = 0; i < 12; ++i) at(0, down * (float)i / 12.0f, 1, down / 12.0f + 0.004f, a + (b - a) * (float)i / 11.0f); };
    // Somebody standing: a coat and a head, `v` where the feet are.
    auto man = [&](float u, float v, float tall, float c) { const float k = 0.15f * tall * h / w; at(u - k, v - 0.78f * tall, 2.0f * k, 0.78f * tall, c); disc(u, v - 0.88f * tall, 0.10f * tall * h / std::min(w, h), c); };
    JobRand r((uint32_t)what * 97u + 5u);
    switch (what) {
    case TalePicture::Horn:                      // a lamp over an empty stand, and a horn on the chair
        at(0, 0, 1, 1, 0.08f);
        for (int i = 0; i < 9; ++i) at(0.44f - 0.030f * (float)i, 0.14f + 0.075f * (float)i, 0.12f + 0.060f * (float)i, 0.078f, 0.15f + 0.012f * (float)i);
        at(0.47f, 0.06f, 0.06f, 0.08f, 0.75f);
        at(0.0f, 0.82f, 1.0f, 0.18f, 0.22f);
        at(0.36f, 0.62f, 0.24f, 0.03f, 0.50f); at(0.37f, 0.62f, 0.02f, 0.22f, 0.50f); at(0.57f, 0.38f, 0.02f, 0.46f, 0.50f);
        to(0.36f, 0.56f, 0.56f, 0.56f, 0.98f, 0.030f); to(0.56f, 0.56f, 0.63f, 0.48f, 0.98f, 0.030f); to(0.56f, 0.56f, 0.63f, 0.64f, 0.98f, 0.030f); to(0.63f, 0.47f, 0.63f, 0.65f, 0.98f, 0.026f);
        for (int i = 0; i < 3; ++i) at(0.43f + 0.035f * (float)i, 0.47f, 0.014f, 0.09f, 0.90f);
        at(0.08f, 0.50f, 0.18f, 0.32f, 0.30f); at(0.06f, 0.46f, 0.22f, 0.05f, 0.42f);
        for (int i = 0; i < 9; ++i) at(0.085f + 0.019f * (float)i, 0.60f, 0.013f, 0.05f, 0.85f);
        break;
    case TalePicture::House: {                   // eight flats, seven lights, no door
        dusk(1.0f, 0.20f, 0.52f);
        at(0.30f, 0.10f, 0.40f, 0.80f, 0.13f); at(0.28f, 0.08f, 0.44f, 0.035f, 0.28f);
        for (int f = 0; f < 4; ++f) for (int c = 0; c < 4; ++c) { const bool lit = (f * 4 + c) != 6 && (f < 3 || c > 1); at(0.335f + 0.092f * (float)c, 0.17f + 0.165f * (float)f, 0.048f, 0.095f, lit ? 0.96f : 0.06f); }
        at(0.345f, 0.68f, 0.085f, 0.22f, 0.02f);
        for (int i = 0; i < 3; ++i) at(0.325f - 0.012f * (float)i, 0.89f + 0.025f * (float)i, 0.125f + 0.024f * (float)i, 0.026f, 0.34f + 0.06f * (float)i);
        at(0.0f, 0.22f, 0.27f, 0.70f, 0.20f); at(0.73f, 0.16f, 0.27f, 0.76f, 0.20f); at(0, 0.965f, 1, 0.035f, 0.30f);
        break;
    }
    case TalePicture::Chess:                     // from a child's height: a knight, and the board going off into the distance
        dusk(0.55f, 0.55f, 0.80f);
        for (int row = 0; row < 6; ++row)
            for (int c = 0; c < 8; ++c) {
                const float v0 = 0.55f + 0.45f * (float)(row * row) / 36.0f, v1 = 0.55f + 0.45f * (float)((row + 1) * (row + 1)) / 36.0f, wide = 0.55f + 0.45f * (v1 - 0.55f) / 0.45f;
                at(0.5f - 0.5f * wide + wide * (float)c / 8.0f, v0, wide / 8.0f + 0.002f, v1 - v0 + 0.004f, (row + c) % 2 ? 0.18f : 0.88f);
            }
        disc(0.37f, 0.86f, 0.13f, 0.08f); at(0.31f, 0.74f, 0.12f, 0.12f, 0.08f); at(0.325f, 0.40f, 0.09f, 0.36f, 0.08f); at(0.26f, 0.36f, 0.14f, 0.13f, 0.08f); at(0.36f, 0.28f, 0.035f, 0.10f, 0.08f); disc(0.335f, 0.41f, 0.016f, 0.85f);
        for (float u : { 0.62f, 0.76f }) { disc(u, 0.50f, 0.055f, 0.95f); at(u - 0.022f, 0.52f, 0.044f, 0.13f, 0.95f); at(u - 0.045f, 0.64f, 0.09f, 0.035f, 0.95f); }
        break;
    case TalePicture::Tunnel:                    // a very small station: a hand would fill it
        at(0, 0, 1, 1, 0.05f);
        for (int i = 9; i > 0; --i) disc(0.5f, 0.56f, 0.052f * (float)i, 0.10f + 0.055f * (float)(10 - i));
        at(0.0f, 0.70f, 1.0f, 0.30f, 0.05f);
        at(0.08f, 0.66f, 0.32f, 0.05f, 0.62f); at(0.60f, 0.66f, 0.32f, 0.05f, 0.62f);
        to(0.44f, 0.98f, 0.49f, 0.62f, 0.75f, 0.012f); to(0.56f, 0.98f, 0.51f, 0.62f, 0.75f, 0.012f);
        for (int i = 0; i < 7; ++i) { disc(0.10f + 0.045f * (float)i, 0.42f + 0.012f * (float)i, 0.020f, 1.0f); disc(0.90f - 0.045f * (float)i, 0.42f + 0.012f * (float)i, 0.020f, 1.0f); }
        for (int i = 0; i < 8; ++i) { man(0.10f + 0.036f * (float)i, 0.665f, 0.095f * r.in(0.9f, 1.1f), 0.22f); if (i != 3) man(0.63f + 0.036f * (float)i, 0.665f, 0.095f * r.in(0.9f, 1.1f), 0.22f); }
        break;
    case TalePicture::Pot:                       // the big one, on the boil, and nine bowls
        at(0, 0, 1, 1, 0.16f); at(0, 0.78f, 1, 0.22f, 0.40f);
        at(0.28f, 0.34f, 0.44f, 0.40f, 0.70f); at(0.26f, 0.30f, 0.48f, 0.05f, 0.92f); at(0.28f, 0.68f, 0.44f, 0.06f, 0.48f); at(0.20f, 0.42f, 0.08f, 0.035f, 0.82f); at(0.72f, 0.42f, 0.08f, 0.035f, 0.82f);
        at(0.33f, 0.38f, 0.03f, 0.27f, 0.95f);
        for (int i = 0; i < 3; ++i) for (int k = 0; k < 5; ++k) disc(0.38f + 0.12f * (float)i + 0.018f * (float)((k * 3 + i) % 3 - 1), 0.25f - 0.050f * (float)k, 0.020f + 0.008f * (float)k, 0.80f, 0.30f);
        for (int i = 0; i < 9; ++i) { const float u = 0.065f + 0.109f * (float)i; at(u - 0.038f, 0.86f, 0.076f, 0.030f, 0.98f); at(u - 0.026f, 0.89f, 0.052f, 0.035f, 0.80f); }
        break;
    case TalePicture::Cab:                       // rain, a kerb, a roof light
        dusk(0.72f, 0.10f, 0.26f); at(0, 0.72f, 1, 0.28f, 0.16f);
        for (int i = 0; i < 30; ++i) at(r.in(0.0f, 0.96f), r.in(0.04f, 0.50f), 0.022f, 0.030f, r.in(0.25f, 0.7f));
        at(0.14f, 0.56f, 0.72f, 0.17f, 0.88f); at(0.28f, 0.40f, 0.40f, 0.17f, 0.88f); at(0.31f, 0.43f, 0.16f, 0.12f, 0.20f); at(0.49f, 0.43f, 0.16f, 0.12f, 0.20f);
        at(0.41f, 0.32f, 0.14f, 0.075f, 1.0f);
        for (int i = 0; i < 12; ++i) at(0.16f + 0.058f * (float)i, 0.62f + 0.022f * (float)(i % 2), 0.029f, 0.022f, 0.10f);
        for (float u : { 0.28f, 0.72f }) { disc(u, 0.74f, 0.085f, 0.05f); disc(u, 0.74f, 0.036f, 0.60f); }
        at(0.85f, 0.60f, 0.03f, 0.05f, 1.0f); for (int i = 0; i < 6; ++i) at(0.88f, 0.60f - 0.008f * (float)i, 0.02f * (float)(i + 1), 0.05f + 0.016f * (float)i, 0.9f, 0.07f);
        for (int i = 0; i < 40; ++i) { const float u = r.in(0.02f, 0.98f), v = r.in(0.0f, 0.86f); to(u, v, u - 0.012f, v + 0.08f, 0.62f, 0.004f); }
        break;
    case TalePicture::Garden:                    // tubs on a parapet, the towers behind
        dusk(0.80f, 0.88f, 0.62f);
        for (int i = 0; i < 13; ++i) { const float tall = r.in(0.16f, 0.48f); at((float)i / 13.0f, 0.72f - tall, 0.070f, tall + 0.05f, 0.42f + 0.10f * (float)(i % 3)); }
        at(0, 0.74f, 1, 0.26f, 0.26f); at(0, 0.71f, 1, 0.045f, 0.50f);
        for (int i = 0; i < 4; ++i) {
            const float u = 0.14f + 0.24f * (float)i;
            at(u - 0.075f, 0.76f, 0.15f, 0.17f, 0.14f); at(u - 0.082f, 0.75f, 0.164f, 0.030f, 0.60f);
            at(u - 0.004f, 0.32f, 0.008f, 0.44f, 0.10f);
            for (int k = 0; k < 9; ++k) disc(u + 0.050f * (float)((k * 5) % 3 - 1) + 0.012f * (float)(k % 2), 0.36f + 0.042f * (float)k, 0.040f, 0.16f + 0.05f * (float)(k % 3));
            for (int k = 0; k < 4; ++k) disc(u + 0.034f * (float)((k * 2) % 3 - 1), 0.45f + 0.075f * (float)k, 0.024f, 0.98f);
        }
        break;
    case TalePicture::Night: {                   // a street, one lit window, one lamp, twenty to three
        at(0, 0, 1, 1, 0.05f);
        for (int b = 0; b < 4; ++b) { const float u = 0.02f + 0.245f * (float)b, top = 0.10f + 0.06f * (float)((b * 3) % 4); at(u, top, 0.235f, 0.80f - top, 0.12f + 0.02f * (float)(b % 2)); for (int f = 0; f < 5; ++f) for (int c = 0; c < 4; ++c) if (top + 0.06f + 0.12f * (float)f < 0.70f) at(u + 0.024f + 0.052f * (float)c, top + 0.05f + 0.12f * (float)f, 0.030f, 0.060f, b == 2 && f == 1 && c == 1 ? 1.0f : 0.055f); }
        at(0, 0.80f, 1, 0.20f, 0.18f);
        for (int i = 6; i > 0; --i) disc(0.20f, 0.50f, 0.042f * (float)i, 0.9f, 0.09f);
        at(0.195f, 0.50f, 0.010f, 0.36f, 0.45f); disc(0.20f, 0.49f, 0.034f, 1.0f);
        man(0.30f, 0.90f, 0.30f, 0.03f);
        p.clock(x + 0.82f * w, y + 0.24f * h, 0.13f * std::min(w, h), 2.67f, tone(0.95f), tone(0.06f));
        break;
    }
    case TalePicture::Oven:                      // the mouth of it, and what is on the peel
        for (int row = 0; row < 10; ++row) for (int c = 0; c < 13; ++c) at((float)c / 12.0f - (row % 2 ? 0.0f : 0.042f), 0.1f * (float)row + 0.004f, 0.078f, 0.088f, 0.34f + 0.05f * (float)((row * 7 + c * 5) % 4));
        for (int i = 0; i < 9; ++i) { const float k = (float)i / 9.0f, half = 0.27f * std::sqrt(1.0f - (1.0f - k) * (1.0f - k)); at(0.5f - half - 0.03f, 0.20f + 0.035f * (float)i, 2.0f * half + 0.06f, 0.040f, 0.62f); }
        for (int i = 0; i < 9; ++i) { const float k = (float)i / 9.0f, half = 0.25f * std::sqrt(1.0f - (1.0f - k) * (1.0f - k)); at(0.5f - half, 0.24f + 0.031f * (float)i, 2.0f * half, 0.036f, 0.05f); }
        at(0.25f, 0.50f, 0.50f, 0.18f, 0.05f);
        for (int i = 0; i < 9; ++i) { const float u = 0.30f + 0.05f * (float)i, t = r.in(0.08f, 0.20f); at(u, 0.66f - t, 0.026f, t, 0.98f); at(u + 0.007f, 0.66f - 1.4f * t, 0.012f, 0.4f * t, 0.80f); }
        at(0.20f, 0.68f, 0.60f, 0.045f, 0.78f);
        at(0.485f, 0.84f, 0.03f, 0.16f, 0.70f); disc(0.5f, 0.82f, 0.115f, 0.72f); disc(0.5f, 0.82f, 0.095f, 0.98f); for (int i = 0; i < 6; ++i) disc(0.5f + 0.040f * std::sin((float)i * 1.05f), 0.82f + 0.060f * std::cos((float)i * 1.05f), 0.014f, 0.30f);
        break;
    case TalePicture::Boat:                      // the River Belle going under the third lamp
        dusk(0.62f, 0.45f, 0.85f); at(0, 0.62f, 1, 0.38f, 0.32f);
        for (int i = 0; i < 24; ++i) at(0.043f * (float)((i * 11) % 23), 0.65f + 0.014f * (float)i, 0.08f, 0.005f, 0.55f);
        at(0, 0.24f, 1, 0.030f, 0.15f);
        for (int i = 0; i < 9; ++i) { at(0.055f + 0.111f * (float)i, 0.15f, 0.006f, 0.09f, 0.15f); disc(0.058f + 0.111f * (float)i, 0.145f, 0.020f, i == 2 ? 1.0f : 0.35f); }
        at(0.06f, 0.24f, 0.045f, 0.42f, 0.18f); at(0.86f, 0.24f, 0.045f, 0.42f, 0.18f);
        at(0.24f, 0.62f, 0.50f, 0.10f, 0.10f); at(0.28f, 0.53f, 0.40f, 0.09f, 0.95f); at(0.32f, 0.45f, 0.26f, 0.08f, 0.80f); at(0.52f, 0.32f, 0.05f, 0.13f, 0.12f); at(0.52f, 0.345f, 0.05f, 0.03f, 0.85f);
        for (int i = 0; i < 9; ++i) at(0.30f + 0.041f * (float)i, 0.555f, 0.020f, 0.035f, 0.14f);
        to(0.74f, 0.62f, 0.80f, 0.60f, 0.10f, 0.02f);
        break;
    case TalePicture::Stage: {                   // the curtain, a lighthouse of painted board, one bulb
        at(0, 0, 1, 1, 0.10f); at(0, 0.80f, 1, 0.20f, 0.40f);
        for (int i = 0; i < 7; ++i) { at(0.030f * (float)i, 0.0f, 0.030f, 0.84f - 0.02f * (float)(i % 2), 0.36f + 0.16f * (float)(i % 2)); at(0.97f - 0.030f * (float)i, 0.0f, 0.030f, 0.84f - 0.02f * (float)(i % 2), 0.36f + 0.16f * (float)(i % 2)); }
        for (int i = 0; i < 16; ++i) at((float)i / 16.0f, 0.0f, 0.063f, 0.08f + 0.05f * (float)(i % 2), 0.52f);
        for (int i = 0; i < 8; ++i) at(0.455f - 0.006f * (float)i, 0.34f + 0.058f * (float)i, 0.09f + 0.012f * (float)i, 0.060f, i % 2 ? 0.92f : 0.45f);
        at(0.44f, 0.315f, 0.12f, 0.025f, 0.30f); at(0.465f, 0.235f, 0.07f, 0.08f, 1.0f); at(0.455f, 0.21f, 0.09f, 0.028f, 0.30f);
        for (int i = 0; i < 9; ++i) { at(0.535f + 0.020f * (float)i, 0.262f - 0.006f * (float)i, 0.021f, 0.024f + 0.012f * (float)i, 0.9f, 0.28f); at(0.444f - 0.020f * (float)i, 0.262f - 0.006f * (float)i, 0.021f, 0.024f + 0.012f * (float)i, 0.9f, 0.28f); }
        man(0.66f, 0.88f, 0.24f, 0.04f);
        for (int i = 0; i < 12; ++i) disc(0.04f + 0.084f * (float)i, 1.0f - 0.030f, 0.045f, 0.04f);
        break;
    }
    case TalePicture::Press:                     // a flat-bed press, a wheel, and a sheet coming out
        at(0, 0, 1, 1, 0.70f); at(0, 0.84f, 1, 0.16f, 0.34f);
        disc(0.26f, 0.48f, 0.27f, 0.12f); disc(0.26f, 0.48f, 0.22f, 0.70f);
        for (int i = 0; i < 4; ++i) { const float a = 0.785f * (float)i + 0.3f, k = 0.24f * std::min(w, h); to(0.26f - k / w * std::sin(a), 0.48f - k / h * std::cos(a), 0.26f + k / w * std::sin(a), 0.48f + k / h * std::cos(a), 0.12f, 0.022f); }
        disc(0.26f, 0.48f, 0.045f, 0.12f);
        at(0.34f, 0.44f, 0.44f, 0.09f, 0.16f); at(0.38f, 0.53f, 0.05f, 0.31f, 0.16f); at(0.70f, 0.53f, 0.05f, 0.31f, 0.16f); at(0.44f, 0.22f, 0.22f, 0.14f, 0.16f); at(0.41f, 0.16f, 0.28f, 0.06f, 0.10f); at(0.53f, 0.36f, 0.04f, 0.08f, 0.10f);
        at(0.62f, 0.40f, 0.32f, 0.030f, 1.0f); at(0.80f, 0.42f, 0.14f, 0.24f, 1.0f);
        for (int i = 0; i < 6; ++i) at(0.815f, 0.455f + 0.032f * (float)i, i ? 0.11f : 0.08f, i ? 0.010f : 0.018f, 0.20f);
        break;
    default: at(0, 0, 1, 1, 0.40f);
    }
    p.edge(x, y, w, h, tone(0.35f), std::max(1.5f * p.s, 1.0f));
}

} // namespace pm
