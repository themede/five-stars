// PhoneAppsGames.cpp - two small games for a long platform. See PhoneApps.h.
//
//  Pigeon Ledge: a pigeon on a window ledge, lunch falling from the floors above, and now and
//  then a flower pot. The wind takes everything that falls to one side.
//
//  Rounds: twenty-five rooms and in some of them a clock. Every step takes half an hour off each
//  clock; standing before one winds it. A new clock is hung every ten steps. The first one
//  that stops ends the shift.
#include "PhoneAppsPen.h"

namespace pm {
using namespace phoneink;
namespace {
constexpr float kLanes = 7.0f;
float roll(uint32_t& s) { s = s * 1664525u + 1013904223u; return (float)(s >> 8) / 16777216.0f; }
constexpr int kFull = 24;                               // half hours
}

void PhoneApps::ledge(PhonePage& g, float dt) {
    PagePen& p = g.p;
    const DevUIInput& u = g.in.ui;
    const float L = p.line, top = g.y + 1.6f * L, h = g.h - 1.6f * L, lane = g.w / kLanes;
    Ledge& q = m_ledge;
    const bool start = u.navActivate || (u.mouseClicked && jobInside(u, g.x, top, g.w, h));
    if (!q.on && start) { const uint32_t r = q.r * 7919u + (uint32_t)(m_now * 10) + 1; q = Ledge{}; q.r = r; q.on = true; q.next = 0.6f; }
    else if (q.on) {
        q.t += dt;
        const float hard = std::fmin(q.t / 90.0f, 1.0f);
        if (u.navLeft) q.x -= 1;
        if (u.navRight) q.x += 1;
        if (u.mouseClicked && jobInside(u, g.x, top, g.w, h)) q.x += u.mouseX < g.x + (q.x + 0.5f) * lane ? -1 : 1;
        q.x = clampf(std::round(q.x), 0, kLanes - 1);
        if ((q.gust -= dt) <= 0) { q.wind = (int)(roll(q.r) * 3) - 1; q.gust = 4 + 4 * roll(q.r); }
        if ((q.next -= dt) <= 0 && q.f.size() < 12) {
            q.next = lerpf(1.05f, 0.42f, hard) * (0.8f + 0.4f * roll(q.r));
            const float k = roll(q.r);
            q.f.push_back({ std::floor(roll(q.r) * kLanes), 0, lerpf(0.30f, 0.62f, hard) * (0.85f + 0.3f * roll(q.r)), k < 0.55f ? 0 : k < 0.68f ? 1 : 2 });      // crumb, pretzel, pot
        }
        for (Falling& b : q.f) { b.y += b.v * dt; b.x = clampf(b.x + 0.35f * (float)q.wind * dt * (b.kind == 2 ? 0.4f : 1.0f), 0, kLanes - 1); }
        for (size_t i = 0; i < q.f.size();) {
            Falling& b = q.f[i];
            const bool caught = b.y > 0.80f && b.y < 0.93f && std::fabs(b.x - q.x) < 0.62f;
            if (caught) { if (b.kind == 2) { if (--q.lives <= 0) { q.on = false; q.over = true; m_ledgeBest = std::max(m_ledgeBest, q.points); } } else q.points += b.kind ? 5 : 1; }
            if (caught || b.y > 0.97f) q.f.erase(q.f.begin() + (std::ptrdiff_t)i); else ++i;
        }
    }
    p.text(g.x + p.u(14.0f), g.y + 0.2f * L, jobText("%d", q.points), kGold);
    p.right(g.x + g.w - p.u(14.0f), g.y + 0.2f * L, jobText("best %d", m_ledgeBest), kDim);
    for (int i = 0; i < 3; ++i) p.q.mark(uimark::Heart, g.x + 0.5f * g.w + ((float)i - 1.5f) * (p.q.markSize() + p.u(4.0f)), g.y + 0.2f * L, i < q.lives ? kInk : kLine);
    // The wall: bricks by the row, two windows, somebody's light.
    p.fill(g.x, top, g.w, h, UiColor(.235f, .145f, .125f, 1));
    const int courses = (int)(h / (0.8f * L));
    for (int i = 1; i < courses; ++i) p.fill(g.x, top + 0.8f * L * (float)i, g.w, 1, UiColor(.17f, .10f, .09f, 1));
    for (int i = 0; i < 4; ++i) {
        const float wx = g.x + (0.10f + 0.48f * (float)(i % 2)) * g.w, wy = top + (0.08f + 0.40f * (float)(i / 2)) * h;
        p.fill(wx, wy, 0.32f * g.w, 0.24f * h, i == 1 ? UiColor(.62f, .50f, .26f, 1) : UiColor(.09f, .11f, .15f, 1));
        p.fill(wx, wy + 0.115f * h, 0.32f * g.w, 2, UiColor(.55f, .52f, .47f, 1)); p.fill(wx - 3, wy + 0.24f * h, 0.32f * g.w + 6, 0.35f * L, UiColor(.55f, .52f, .47f, 1));
    }
    p.fill(g.x, top + 0.95f * h, g.w, 0.05f * h, UiColor(.70f, .66f, .60f, 1));
    for (const Falling& b : q.f) {
        const float cx = g.x + (b.x + 0.5f) * lane, cy = top + b.y * h, s = 0.42f * lane;
        if (b.kind == 0) p.fill(cx - 0.18f * s, cy - 0.18f * s, 0.4f * s, 0.36f * s, UiColor(.95f, .84f, .58f, 1));
        else if (b.kind == 1) { p.edge(cx - 0.4f * s, cy - 0.35f * s, 0.4f * s, 0.5f * s, UiColor(.86f, .55f, .24f, 1), 2); p.edge(cx, cy - 0.35f * s, 0.4f * s, 0.5f * s, UiColor(.86f, .55f, .24f, 1), 2); }
        else { p.fill(cx - 0.4f * s, cy - 0.1f * s, 0.8f * s, 0.55f * s, UiColor(.78f, .36f, .20f, 1)); p.fill(cx - 0.05f * s, cy - 0.6f * s, 0.1f * s, 0.5f * s, UiColor(.32f, .60f, .30f, 1)); p.fill(cx - 0.18f * s, cy - 0.75f * s, 0.36f * s, 0.25f * s, UiColor(.95f, .45f, .55f, 1)); }
    }
    const float bx = g.x + (q.x + 0.5f) * lane, by = top + 0.95f * h, s = 0.8f * lane;
    p.fill(bx - 0.40f * s, by - 0.42f * s, 0.62f * s, 0.32f * s, UiColor(.62f, .66f, .74f, 1)); p.fill(bx + 0.08f * s, by - 0.66f * s, 0.24f * s, 0.34f * s, UiColor(.46f, .56f, .62f, 1));
    p.fill(bx + 0.32f * s, by - 0.55f * s, 0.12f * s, 0.07f * s, kGold); p.fill(bx + 0.20f * s, by - 0.60f * s, 0.05f * s, 0.05f * s, UiColor(.9f, .3f, .2f, 1));
    p.fill(bx - 0.18f * s, by - 0.12f * s, 0.05f * s, 0.12f * s, kGold); p.fill(bx + 0.04f * s, by - 0.12f * s, 0.05f * s, 0.12f * s, kGold);
    if (q.on && q.wind) p.middle(g.x + 0.5f * g.w, top + 0.3f * L, q.wind > 0 ? "wind to the right" : "wind to the left", kDim);
    if (!q.on) {
        const float by_ = top + 0.36f * h;
        p.q.fill({ g.x + p.u(16.0f), by_, g.w - p.u(32.0f), 5.4f * L }, kPage, p.u(12.0f));
        p.middle(g.x + 0.5f * g.w, by_ + 0.5f * L, q.over ? jobText("A pot. %d points.", q.points) : "Left and right to walk.", kInk);
        p.middle(g.x + 0.5f * g.w, by_ + 1.8f * L, q.over ? "He shakes it off." : "Eat what falls, not the pots.", kDim);
        p.middle(g.x + 0.5f * g.w, by_ + 3.6f * L, "Enter: lunch", kGold);
    }
}

void PhoneApps::roundsTurn(int dx, int dy) {
    Rounds& q = m_rounds;
    const int x = q.x + dx, y = q.y + dy;
    if (x < 0 || x > 4 || y < 0 || y > 4) return;           // a wall costs nothing
    q.x = x; q.y = y; ++q.turn;
    for (int& c : q.left) if (c > 0 && --c == 0) { q.on = false; q.over = true; }
    int& here = q.left[y * 5 + x];
    if (q.over && here == 0) { // reached it as it stopped: that counts as in time if it was the only one
        int stopped = 0; for (int i = 0; i < 25; ++i) stopped += q.left[i] == 0;
        if (stopped == 1) { q.over = false; q.on = true; here = kFull; }
    }
    if (here > 0) here = kFull;
    if (q.over) { m_roundsBest = std::max(m_roundsBest, q.turn); return; }
    if (q.turn % 10 == 0) {
        std::vector<int> empty;
        for (int i = 0; i < 25; ++i) if (q.left[i] < 0 && i != y * 5 + x) empty.push_back(i);
        if (!empty.empty()) q.left[(size_t)empty[(size_t)(roll(q.r) * (float)empty.size())]] = kFull;
    }
}

void PhoneApps::rounds(PhonePage& g) {
    PagePen& p = g.p;
    const DevUIInput& u = g.in.ui;
    const float L = p.line;
    Rounds& q = m_rounds;
    const float room = std::fmin(g.w - p.u(24.0f), g.h - 6.4f * L), s = room / 5, x0 = g.x + 0.5f * (g.w - room), y0 = g.y + 1.7f * L;
    if (!q.on) {
        if (u.navActivate || (u.mouseClicked && jobInside(u, g.x, y0, g.w, g.h - 1.7f * L))) {
            const uint32_t r = q.r * 7919u + (uint32_t)(m_now * 10) + 1;
            q = Rounds{}; q.r = r; q.on = true;
            for (int& c : q.left) c = -1;                   // no clock in it
            for (int i : { 0, 9, 22 }) q.left[i] = kFull;
        }
    } else {
        int dx = (int)u.navRight - (int)u.navLeft, dy = dx ? 0 : (int)u.navDown - (int)u.navUp;
        if (u.mouseClicked && jobInside(u, x0, y0, room, room)) {      // towards the room that was pressed
            const int tx = (int)((u.mouseX - x0) / s) - q.x, ty = (int)((u.mouseY - y0) / s) - q.y;
            dx = dy = 0;
            if (std::abs(tx) >= std::abs(ty)) dx = tx > 0 ? 1 : tx < 0 ? -1 : 0; else dy = ty > 0 ? 1 : -1;
        }
        if (dx || dy) roundsTurn(dx, dy);
    }
    p.text(g.x + p.u(14.0f), g.y + 0.2f * L, jobText("step %d", q.turn), kGold);
    p.right(g.x + g.w - p.u(14.0f), g.y + 0.2f * L, jobText("best %d", m_roundsBest), kDim);
    int clocks = 0, least = kFull;
    for (int i = 0; i < 25; ++i) {
        const float x = x0 + s * (float)(i % 5), y = y0 + s * (float)(i / 5), cx = x + 0.5f * s, cy = y + 0.5f * s, r = 0.36f * s;
        const bool me = (q.on || q.over) && i == q.y * 5 + q.x;
        const int left = q.on || q.over ? q.left[i] : i == 0 || i == 9 || i == 22 ? kFull : -1;
        p.q.fill({ x + p.u(1.5f), y + p.u(1.5f), s - p.u(3.0f), s - p.u(3.0f) }, me ? UiColor(0.27f, 0.205f, 0.095f, 1) : kCard, p.u(6.0f));
        if (left < 0) { if (me) p.disc(cx, cy, 0.13f * s, kInk); continue; }
        ++clocks; least = std::min(least, left);
        const UiColor c = left <= 6 ? kBad : left <= 12 ? kGold : kGood;
        for (int k = 0; k < 12; ++k) { const float a = TWO_PI * ((float)k + 0.5f) / 12, b = TWO_PI / 24 * 0.8f; p.stroke(cx + r * std::sin(a - b), cy - r * std::cos(a - b), cx + r * std::sin(a + b), cy - r * std::cos(a + b), 2 * k < left ? c : kLine, std::fmax(0.08f * s, 1.5f)); }
        const float a = TWO_PI * (float)(kFull - left) / (float)kFull;
        p.stroke(cx, cy, cx + 0.62f * r * std::sin(a), cy - 0.62f * r * std::cos(a), me ? kInk : kDim, 2);
    }
    const float ty = y0 + room + 0.5f * L;
    if (q.on) p.text(g.x + p.u(14.0f), ty, jobText("%d clocks, the lowest: %d steps", clocks, least), least <= 6 ? kBad : kDim);
    else {
        p.text(g.x + p.u(14.0f), ty, q.over ? jobText("One stopped after %d steps.", q.turn) : "Each step costs half an hour.", kInk, g.w - p.u(28.0f));
        p.text(g.x + p.u(14.0f), ty + 1.2f * L, q.over ? "It happens to the best of them." : "Stand before one to wind it.", kDim, g.w - p.u(28.0f));
        p.text(g.x + p.u(14.0f), ty + 2.6f * L, "Enter: begin the shift", kGold, g.w - p.u(28.0f));
    }
}

} // namespace pm
