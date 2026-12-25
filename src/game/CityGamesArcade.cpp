// CityGamesArcade.cpp - see CityGamesArcade.h.
#include "CityGamesArcade.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
uint32_t roll(uint32_t& s) { s = s * 1664525u + 1013904223u; return s >> 8; }
}
// ================================== Switchyard ==================================
void SwitchyardGame::begin(uint32_t seed) { *this = SwitchyardGame(); m_seed = seed; m_next = .8f; }
float SwitchyardGame::pace() const { return .16f + .022f * (float)std::min(level - 1, 12); }

void SwitchyardGame::place(const Wagon& w, float& x, float& y) {
    // The lead ends at x = 100, the second pair of points stand at 190, the buffers at 296.
    const float mid = .5f * (row(1) + row(2)), up = w.to < 2 ? .5f * (row(0) + row(1)) : .5f * (row(2) + row(3));
    auto slope = [](float a, float b, float k) { k = std::min(std::max(k, 0.0f), 1.0f); return a + (b - a) * k * k * (3 - 2 * k); };
    if (w.leg == 0) { x = 8 + 92 * w.at; y = mid; }
    else if (w.leg == 1) { x = 100 + 90 * w.at; y = slope(mid, up, w.at * 1.5f); }
    else { x = 190 + 106 * w.at; y = slope(up, row(w.to), w.at * 2.2f); }
}
void SwitchyardGame::step(const ArcadeKeys& k) {
    for (float& f : flash) f = f > 0 ? std::max(0.0f, f - kStep) : std::min(0.0f, f + kStep);
    if (over) return;
    // Left the first points, up and down the other two; fire throws them.
    if (k.left) chosen = 0;
    if (k.up) chosen = 1;
    if (k.down) chosen = 2;
    if (k.right && chosen == 0) chosen = 1;
    if (k.fire) point[chosen] = !point[chosen];
    if ((m_next -= kStep) <= 0) {
        Wagon w;
        w.colour = (int)(roll(m_seed) % 4u);
        wagon.push_back(w);
        ++m_sent;
        level = 1 + m_sent / 8;
        // Never nearer to each other than the points can be thrown between them.
        m_next = std::max(.85f, 3.4f - .24f * (float)(level - 1)) * (.85f + .3f * (float)(roll(m_seed) % 100u) / 100.0f);
    }
    static const float length[3] = { 92, 92, 108 };
    for (Wagon& w : wagon) {
        w.at += pace() * 320 * kStep / length[w.leg];
        if (w.at < 1) continue;
        w.at -= 1;
        if (w.leg == 0) { w.leg = 1; w.to = point[0] ? 2 : 0; }        // to: which half, and then which siding
        else if (w.leg == 1) { w.leg = 2; w.to += point[w.to < 2 ? 1 : 2] ? 1 : 0; }
        else {
            w.lost = true;
            const bool right = w.to == w.colour;
            flash[w.to] = right ? .5f : -.8f;
            if (right) { ++chain; score += 10 + 2 * std::min(chain - 1, 20); }
            else { chain = 0; if (--lives <= 0) { lives = 0; over = true; } }
        }
    }
    wagon.erase(std::remove_if(wagon.begin(), wagon.end(), [](const Wagon& w) { return w.lost; }), wagon.end());
}

// ================================== Pigeon Post =================================
float PigeonGame::rnd() { return (float)(roll(m_seed) & 0xFFFF) / 65535.0f; }
float PigeonGame::speed() const { return 62.0f + std::min(run / 90.0f, 58.0f); }
void PigeonGame::begin(uint32_t seed) { *this = PigeonGame(); m_seed = seed; m_edge = 0; }
void PigeonGame::knock() {
    if (hurt > 0) return;
    hurt = 1.6f;
    streak = 0;
    if (--lives <= 0) { lives = 0; over = true; }
}
void PigeonGame::step(const ArcadeKeys& k) {
    if (over) return;
    hurt = std::max(0.0f, hurt - kStep);
    const float dx = speed() * kStep;
    run += dx;
    // The town ahead, roof after roof.
    m_edge -= dx;
    while (m_edge < 360) {
        Roof r;
        r.x = m_edge;
        r.wide = 34 + 34 * rnd();
        const float hard = std::min(run / 4000.0f, 1.0f);
        r.top = 168 - (30 + 34 * hard) * rnd();
        const float q = rnd();
        r.kind = run < 60 ? 0 : q < .20f + .12f * hard ? 1 : q < .62f ? 2 : 0;
        roof.push_back(r);
        if (r.kind == 0 && run > 700 && rnd() < .25f + .3f * hard) kite.push_back({ r.x + r.wide * .5f, 40 + 60 * rnd(), rnd() * 6 });
        m_edge += r.wide + 4 + 10 * rnd();
    }
    for (Roof& r : roof) r.x -= dx;
    for (Kite& t : kite) { t.x -= dx * 1.12f; t.phase += 2.4f * kStep; t.y += 14 * kStep * std::sin(t.phase); }
    wind = 18 * std::sin(run / 420.0f) * std::min(run / 1500.0f, 1.0f);
    // The bird.
    vy += 330 * kStep;
    if (k.fire || k.up) vy = -118;
    vy = std::min(vy, 190.0f);
    y += vy * kStep;
    if (y < 8) { y = 8; vy = std::max(vy, 0.0f); }
    for (const Roof& r : roof) {
        const bool over_ = kX + 6 > r.x && kX - 6 < r.x + r.wide;
        if (over_ && y + 5 > r.top) { y = r.top - 5; if (vy > 0) vy = -90; knock(); }
        const float cx = r.x + .5f * r.wide;
        if (r.kind == 1 && std::fabs(cx - kX) < 15 && y + 4 > r.top - 34) knock();
    }
    if (y > 184) { y = 184; vy = -118; knock(); }
    for (const Kite& t : kite) if (std::fabs(t.x - kX) < 11 && std::fabs(t.y - y) < 10) knock();
    // The letter: with the bird's own way on it, and the wind's.
    if ((k.down || k.right) && !falling && letters > 0) { falling = true; lx = kX; ly = y + 6; lvx = .45f * speed(); lvy = std::max(vy * .3f, 0.0f); --letters; }
    if (falling) {
        lvy += 210 * kStep;
        lvx += (wind - .8f * lvx) * kStep;
        lx += (lvx - 0.55f * speed()) * kStep;
        ly += lvy * kStep;
        for (Roof& r : roof) {
            if (lx < r.x || lx > r.x + r.wide || ly < r.top - 2) continue;
            const float cx = r.x + .5f * r.wide;
            if (r.kind == 2 && !r.served && std::fabs(lx - cx) < 13) { r.served = true; ++streak; score += 25 + 5 * std::min(streak - 1, 15); letters = std::min(letters + 2, 9); }
            else streak = 0;
            falling = false;
            break;
        }
        if (ly > 200 || lx < -10) { falling = false; streak = 0; }
    }
    if (letters == 0 && !falling) { over = true; }
    score += (int)(run / 200.0f) > (int)((run - dx) / 200.0f) ? 1 : 0;
    roof.erase(std::remove_if(roof.begin(), roof.end(), [](const Roof& r) { return r.x + r.wide < -20; }), roof.end());
    kite.erase(std::remove_if(kite.begin(), kite.end(), [](const Kite& t) { return t.x < -20; }), kite.end());
}
} // namespace pm
