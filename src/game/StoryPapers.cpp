// StoryPapers.cpp - letters, front pages, photographs and ledgers, held up to the eye.
// The photographs are drawn, not stored: sky, water, stone and lamps out of a few
// dozen rectangles and lines, in the greys of the paper's own darkroom.
#include "StoryScreen.h"
#include "StoryPen.h"

namespace pm {
using namespace jobink;
using namespace storyink;
namespace {
UiColor grey(float v, float a = 1.0f) { return UiColor(v * 1.02f, v * 0.99f, v * 0.93f, a); }          // a warm print
}

void StoryScreen::paper(StoryPen& p, const StoryPaper& s) {
    const float in = 2.2f * p.cell, lh = 1.25f * p.line, big = 0.92f * p.h - 2.6f * p.line;
    const bool front = s.kind == StoryPaperKind::Front, photo = s.kind == StoryPaperKind::Photograph;
    // As wide as reads well; wider when it would not fit under one another.
    float w = std::min((front ? 76.0f : photo ? 74.0f : 62.0f) * p.cell, 0.92f * p.w), h = 0.0f, pic = 0.0f, head = 0.0f, high = 0.0f, side = 0.0f;
    float small_ = 1.0f;                         // of the headline and the picture, once there is no more width
    std::vector<std::string> body, foot, title;
    for (;; w = std::min(w * 1.12f, 0.92f * p.w)) {
        if (w >= 0.919f * p.w) small_ *= 0.88f;
        const float room = w - 2.0f * in;
        pic = side = 0.0f;
        foot = p.lines(s.foot, room);
        title = front ? std::vector<std::string>() : p.lines(s.title, room);
        if (front) {
            high = std::min(0.055f * w, 2.6f * p.line) * small_;
            head = p.headline(0, 0, room, high, 3, s.title, kPrint, true, true);
            side = s.picture != StoryPicture::None ? 0.42f * room * small_ : 0.0f;
            body = p.lines(s.text, room - side - (side > 0.0f ? 2.0f * p.cell : 0.0f));
            h = in + 2.3f * p.line + 1.6f * p.line + head + p.line + std::max(lh * (float)body.size(), 0.72f * side) + p.line + lh * (float)foot.size() + 0.6f * in;
        } else {
            body = p.lines(s.text, room);
            const float words = lh * (float)(body.size() + foot.size() + title.size()) + 1.7f * p.line;
            if (photo) pic = std::min(0.60f * room, std::max(big - words - 2.0f * in, 0.0f));
            h = 2.0f * in + words + pic;
        }
        if (h <= big || small_ < 0.3f) break;
    }
    const float x = 0.5f * (p.w - w), y0 = std::max(0.5f * (p.h - 1.8f * p.line - h), 0.0f), r = x + w - in;
    p.fill(0, 0, p.w, p.h, UiColor(0.02f, 0.02f, 0.03f, 0.62f));
    p.fill(x + 5.0f * p.s, y0 + 6.0f * p.s, w, h, UiColor(0, 0, 0, 0.45f));
    p.fill(x, y0, w, h, front ? kNews : photo ? grey(0.93f) : kSheet);
    const float left = x + in, room = w - 2.0f * in;
    float y = y0 + in;
    auto put = [&](const std::vector<std::string>& l, float at, const UiColor& c, bool middle) {
        for (const std::string& t : l) { p.ink(middle ? at + 0.5f * (room - p.width(t)) : at, y, t, c); y += lh; }
    };
    if (front) {
        const float mast = std::min(1.5f * p.line, room / 22.0f);
        p.large(left + 0.5f * (room - StoryPen::largeWidth("The Evening Lantern", mast)), y, mast, "The Evening Lantern", kPrint);
        y = y0 + in + 2.0f * p.line;
        p.fill(left, y, room, 2.0f * p.s, kPrint);
        p.fill(left, y + 4.0f * p.s, room, 1.0f * p.s, kPrint);
        y = y0 + in + 3.1f * p.line;
        y += p.headline(left, y, room, high, 3, s.title, kPrint, true) + p.line;
        const float top = y;
        if (side > 0.0f) picture(p, s, r - side, top, side, 0.72f * side);
        put(body, left, kPrint, false);
        y = std::max(y, top + 0.72f * side) + 0.4f * p.line;
        p.fill(left, y, room, 1.0f * p.s, kPrint);
        y += 0.6f * p.line;
        put(foot, left, kFaded, false);
    } else if (photo) {
        picture(p, s, left, y, room, pic);
        y += pic + 0.7f * p.line;
        put(title, left, kPrint, false);
        y += 0.3f * p.line;
        put(body, left, kFaded, false);
        y += 0.5f * p.line;
        put(foot, left, UiColor(0.16f, 0.22f, 0.42f), false);        // in ink, by hand
    } else {
        const bool ledger = s.kind == StoryPaperKind::Ledger;
        put(title, left, ledger ? UiColor(0.40f, 0.14f, 0.12f) : kFaded, false);
        y += 0.6f * p.line;
        p.fill(left, y - 0.2f * p.line, room, 1.0f * p.s, kFaded);
        y += 0.3f * p.line;
        if (ledger) for (size_t i = 0; i < body.size(); ++i) p.fill(left, y + lh * (float)(i + 1) - 0.12f * p.line, room, 1.0f * p.s, kRule);
        put(body, left, kPrint, false);
        y += 0.6f * p.line;
        put(foot, left, ledger ? kFaded : UiColor(0.16f, 0.22f, 0.42f), false);
    }
    p.middle(0.5f * p.w, p.h - 1.7f * p.line, "[Enter] put it away", kDim);
}

void StoryScreen::picture(StoryPen& p, const StoryPaper& s, float x, float y, float w, float h) {
    if (h < 8.0f || w < 8.0f) return;
    auto at = [&](float u, float v, float uw, float vh, float c, float a = 1.0f) {        // shares of the picture, from its upper left
        const float x0 = std::max(u, 0.0f), y0 = std::max(v, 0.0f), x1 = std::min(u + uw, 1.0f), y1 = std::min(v + vh, 1.0f);
        p.fill(x + x0 * w, y + y0 * h, (x1 - x0) * w, (y1 - y0) * h, grey(c, a));
    };
    auto to = [&](float u0, float v0, float u1, float v1, float c, float thick) { p.stroke(x + u0 * w, y + v0 * h, x + u1 * w, y + v1 * h, grey(c), std::max(thick * h, 1.0f)); };
    auto sky = [&](float down, float a, float b) { for (int i = 0; i < 14; ++i) at(0, down * (float)i / 14.0f, 1, down / 14.0f + 0.004f, a + (b - a) * (float)i / 13.0f); };
    auto people = [&](float ground, float tall, int n, float c, uint32_t seed) {
        JobRand r(seed);
        for (int i = 0; i < n; ++i) {
            const float t = tall * r.in(0.85f, 1.1f), k = 0.20f * t * h / w, u = std::min(std::max(((float)i + r.in(0.1f, 0.9f)) / (float)n, 0.02f), 0.98f);
            at(u - k, ground - 0.80f * t, 2.0f * k, 0.80f * t, c * r.in(0.7f, 1.3f));
            p.disc(x + u * w, y + (ground - 0.90f * t) * h, 0.10f * t * h, grey(c * r.in(1.2f, 2.0f)));
        }
    };
    const float cw = std::min(w, h);
    switch (s.picture) {
    case StoryPicture::Clock:                    // a hall, light falling in, a kiosk and its clock
        sky(1.0f, 0.30f, 0.14f);
        for (int i = 0; i < 5; ++i) { at(0.06f + 0.20f * (float)i, 0.08f, 0.09f, 0.42f, 0.62f); at(0.10f + 0.20f * (float)i, 0.08f, 0.01f, 0.42f, 0.26f); at(0.06f + 0.20f * (float)i, 0.28f, 0.09f, 0.012f, 0.26f); }
        for (int i = 0; i < 6; ++i) at(0.005f + 0.198f * (float)i, 0.0f, 0.035f, 0.80f, 0.22f);
        at(0, 0.80f, 1, 0.20f, 0.36f);
        people(0.90f, 0.24f, 17, 0.10f, 41);
        at(0.41f, 0.62f, 0.18f, 0.32f, 0.17f); at(0.39f, 0.60f, 0.22f, 0.03f, 0.48f); at(0.485f, 0.46f, 0.03f, 0.15f, 0.50f);
        p.clock(x + 0.5f * w, y + 0.34f * h, 0.17f * cw, s.number, grey(0.90f), grey(0.09f));
        people(1.02f, 0.30f, 9, 0.07f, 9);
        break;
    case StoryPicture::Bridge: {                 // two towers, the cables, the water, and two men who did not want to be in it
        sky(0.66f, 0.42f, 0.80f);
        for (int i = 0; i < 16; ++i) at((float)i / 16.0f, 0.60f - 0.05f * (float)((i * 7) % 5) / 4.0f, 0.066f, 0.10f, 0.54f);
        at(0, 0.66f, 1, 0.34f, 0.34f);
        for (int i = 0; i < 26; ++i) at(0.04f * (float)((i * 11) % 25), 0.68f + 0.011f * (float)i, 0.05f + 0.01f * (float)(i % 4), 0.004f, 0.52f);
        at(0, 0.555f, 1, 0.022f, 0.16f);
        const float tower[2] = { 0.28f, 0.76f };
        for (float u : tower) {
            at(u - 0.030f, 0.16f, 0.016f, 0.52f, 0.13f); at(u + 0.014f, 0.16f, 0.016f, 0.52f, 0.13f);
            for (float v : { 0.16f, 0.30f, 0.44f }) at(u - 0.030f, v, 0.060f, 0.025f, 0.13f);
        }
        auto cable = [](float u) { const float k = (u - 0.52f) / 0.24f; return u < 0.28f ? 0.17f + (0.28f - u) * 1.35f : u > 0.76f ? 0.17f + (u - 0.76f) * 1.6f : 0.17f + 0.35f * (1.0f - k * k); };
        for (int i = 0; i < 50; ++i) {
            const float u0 = (float)i / 50.0f, u1 = (float)(i + 1) / 50.0f;
            to(u0, std::min(cable(u0), 0.555f), u1, std::min(cable(u1), 0.555f), 0.15f, 0.008f);
            if (cable(u0) < 0.55f) to(u0, cable(u0), u0, 0.555f, 0.30f, 0.002f);
        }
        at(0, 0.90f, 1, 0.012f, 0.10f); at(0, 0.95f, 1, 0.012f, 0.10f);
        for (int i = 0; i < 14; ++i) at((float)i / 13.0f - 0.003f, 0.90f, 0.006f, 0.10f, 0.10f);
        for (float u : { 0.09f, 0.155f }) {
            at(u - 0.022f, 0.76f, 0.044f, 0.24f, 0.08f);
            p.disc(x + u * w, y + 0.725f * h, 0.036f * h, grey(0.40f));
            at(u - 0.024f, 0.700f, 0.048f, 0.010f, 0.46f); at(u - 0.014f, 0.664f, 0.028f, 0.038f, 0.46f);
        }
        break;
    }
    case StoryPicture::Platform:                 // tiles, vault ribs, a name, one lit clock
        at(0, 0, 1, 1, 0.10f);
        for (int r = 0; r < 9; ++r) for (int c = 0; c < 22; ++c) at(0.002f + (float)c / 22.0f, 0.24f + 0.052f * (float)r, 0.041f, 0.044f, 0.24f + 0.10f * (float)((r * 5 + c * 3) % 4) / 3.0f - 0.010f * std::fabs((float)c - 14.0f));
        for (int i = 0; i < 7; ++i) at(0.06f + 0.145f * (float)i, 0.0f, 0.020f, 0.72f, 0.17f);
        at(0.09f, 0.33f, 0.42f, 0.16f, 0.09f); at(0.10f, 0.345f, 0.40f, 0.13f, 0.62f);
        p.headline(x + 0.115f * w, y + 0.375f * h, 0.37f * w, 0.070f * h, 1, "Cooper Gate", grey(0.10f), true);
        for (int i = 5; i > 0; --i) p.disc(x + 0.70f * w, y + 0.36f * h, (0.12f + 0.035f * (float)i) * cw, grey(0.75f, 0.07f));
        p.clock(x + 0.70f * w, y + 0.36f * h, 0.12f * cw, 9.8f, grey(0.97f), grey(0.10f));
        at(0.695f, 0.0f, 0.010f, 0.23f, 0.40f);
        at(0, 0.72f, 1, 0.015f, 0.52f); at(0, 0.735f, 1, 0.12f, 0.32f); at(0.58f, 0.735f, 0.24f, 0.12f, 0.46f);
        at(0, 0.855f, 1, 0.145f, 0.05f); at(0, 0.90f, 1, 0.010f, 0.40f); at(0, 0.96f, 1, 0.012f, 0.46f);
        break;
    case StoryPicture::Tower: {                  // the city from above by its windows, and six dials without a light
        at(0, 0, 1, 1, 0.07f);
        JobRand r(254);
        for (int row = 0; row < 5; ++row)
            for (int i = 0; i < 15; ++i) {
                const float ww = 0.055f + 0.012f * (float)row, u = ((float)i + r.in(0.0f, 0.5f)) / 15.0f, v = 0.30f + 0.16f * (float)row;
                at(u, v, ww, 1.0f - v, 0.10f + 0.018f * (float)row);
                for (int k = 0; k < 9; ++k) if (r.dice(2)) at(u + ww * (0.15f + 0.28f * (float)(k % 3)), v + 0.02f + 0.03f * (float)(k / 3), 0.16f * ww, 0.013f, r.in(0.45f, 0.95f));
            }
        for (int i = 0; i < 40; ++i) at(0.47f + 0.0011f * (float)i, 0.34f + 0.0165f * (float)i, 0.012f + 0.0011f * (float)i, 0.007f, 0.80f);
        const float dial[6][2] = { { 0.16f, 0.52f }, { 0.31f, 0.70f }, { 0.41f, 0.45f }, { 0.64f, 0.62f }, { 0.78f, 0.48f }, { 0.89f, 0.74f } };
        for (const float* d : dial) { p.disc(x + d[0] * w, y + d[1] * h, 0.040f * cw, grey(0.34f)); p.disc(x + d[0] * w, y + d[1] * h, 0.032f * cw, grey(0.03f)); }
        break;
    }
    case StoryPicture::Ferry: {                  // the painting: evening, a paddle boat, a house with one lit window
        sky(0.60f, 0.30f, 0.74f);
        at(0, 0.60f, 1, 0.40f, 0.26f);
        for (int i = 0; i < 24; ++i) at(0.043f * (float)((i * 13) % 23), 0.62f + 0.015f * (float)i, 0.07f, 0.005f, 0.40f + 0.012f * (float)(i % 5));
        p.disc(x + 0.20f * w, y + 0.52f * h, 0.055f * cw, grey(0.92f));
        at(0.10f, 0.58f, 0.36f, 0.070f, 0.12f); at(0.14f, 0.50f, 0.27f, 0.080f, 0.50f);
        for (int i = 0; i < 8; ++i) at(0.155f + 0.032f * (float)i, 0.525f, 0.014f, 0.030f, 0.90f);
        at(0.25f, 0.34f, 0.028f, 0.16f, 0.10f);
        for (int i = 0; i < 6; ++i) p.disc(x + (0.27f + 0.035f * (float)i) * w, y + (0.31f - 0.026f * (float)i) * h, (0.022f + 0.006f * (float)i) * cw, grey(0.34f, 0.55f));
        at(0.60f, 0.30f, 0.34f, 0.36f, 0.20f); at(0.58f, 0.27f, 0.38f, 0.040f, 0.13f); at(0.56f, 0.655f, 0.44f, 0.030f, 0.11f);
        for (int i = 0; i < 7; ++i) at(0.58f + 0.062f * (float)i, 0.685f, 0.012f, 0.16f, 0.09f);
        at(0.725f, 0.38f, 0.110f, 0.160f, 0.94f);
        at(0.760f, 0.440f, 0.026f, 0.100f, 0.16f); p.disc(x + 0.773f * w, y + 0.422f * h, 0.018f * h, grey(0.22f));
        at(0.790f, 0.415f, 0.022f, 0.050f, 1.0f); p.fill(x + 0.797f * w, y + 0.452f * h, 0.008f * w, 0.010f * h, UiColor(0.70f, 0.16f, 0.12f));       // the seal
        at(0.778f, 0.38f, 0.004f, 0.160f, 0.30f);
        break;
    }
    default: at(0, 0, 1, 1, 0.40f);
    }
    p.edge(x, y, w, h, grey(0.12f), std::max(1.5f * p.s, 1.0f));
}

} // namespace pm
