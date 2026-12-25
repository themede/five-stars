// CityGamesDarts.cpp - see CityGamesDarts.h.
#include "CityGamesDarts.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
const int kRing[20] = { 20, 1, 18, 4, 13, 6, 10, 15, 2, 17, 3, 19, 7, 16, 8, 11, 14, 9, 12, 5 };
constexpr float kBull = .00635f, kTwentyFive = .0159f, kTreble0 = .099f, kTreble1 = .107f, kDouble0 = .162f;
}
std::string DartHit::name() const {
    if (!value) return "MISS";
    if (value == 25) return times == 2 ? "BULL" : "25";
    return (times == 3 ? "T" : times == 2 ? "D" : "") + std::to_string(value);
}
DartHit DartsGame::at(float x, float y) {
    const float r = std::sqrt(x * x + y * y);
    DartHit h;
    if (!(r < kOuter)) return h;
    if (r < kTwentyFive) { h.value = 25; h.times = r < kBull ? 2 : 1; return h; }
    float a = std::atan2(x, y) / TWO_PI * 20.0f + .5f;
    a -= 20.0f * std::floor(a / 20.0f);
    h.value = kRing[std::min((int)a, 19)];
    h.times = r >= kDouble0 ? 2 : r >= kTreble0 && r < kTreble1 ? 3 : 1;
    return h;
}
Vec3 DartsGame::middle(int value, int times) {
    if (value == 25) return Vec3(times == 2 ? 0 : .011f, 0, 0);
    int i = 0;
    while (i < 19 && kRing[i] != value) ++i;
    const float a = TWO_PI * (float)i / 20, r = times == 3 ? .5f * (kTreble0 + kTreble1) : times == 2 ? .5f * (kDouble0 + kOuter) : .135f;
    return Vec3(r * std::sin(a), r * std::cos(a), 0);
}
std::string DartsGame::way(int n, int darts) {
    auto fits = [](int v) { return (v <= 40 && v > 0 && v % 2 == 0) || v == 50; };
    auto last = [](int v) { return v == 50 ? std::string("BULL") : "D" + std::to_string(v / 2); };
    if (darts < 1 || n < 2 || n > 170) return "";
    if (fits(n)) return last(n);
    if (darts < 2) return "";
    // One before it: singles that leave a double, then trebles from the top; the fewest darts first.
    static const int want[] = { 40, 32, 36, 24, 20, 16, 8, 50 };
    for (int d : want) if (n - d > 0 && n - d <= 20) return std::to_string(n - d) + " " + last(d);
    for (int t = 20; t > 0; --t) if (fits(n - 3 * t)) return "T" + std::to_string(t) + " " + last(n - 3 * t);
    if (fits(n - 25)) return "25 " + last(n - 25);
    if (n - 50 > 0 && fits(n - 50)) return "BULL " + last(n - 50);
    if (darts < 3) return "";
    for (int t = 20; t > 0; --t) { const std::string s = way(n - 3 * t, 2); if (!s.empty()) return "T" + std::to_string(t) + " " + s; }
    const std::string s = way(n - 50, 2);
    if (!s.empty()) return "BULL " + s;
    const std::string r = way(n - 20, 2);
    return r.empty() ? "" : "20 " + r;
}
float DartsGame::roll() {
    // Three dice thrown together: near enough to a bell.
    float v = 0;
    for (int i = 0; i < 3; ++i) { m_seed = m_seed * 1664525u + 1013904223u; v += (float)((m_seed >> 8) & 0xFFFF) / 65535.0f; }
    return (v - 1.5f) * 2.0f;
}
void DartsGame::begin(int skill, bool alone_, bool first, uint32_t seed) {
    *this = DartsGame();
    strength = skill; alone = alone_; mine = first || alone_; m_seed = seed;
    if (!mine) m_wait = 1.5f;
}
void DartsGame::update(float dt, const Vec3& aim, bool steady, GameSounds* out) {
    if (!(dt > 0)) return;
    dt = std::min(dt, .1f);
    said = std::max(0.0f, said - dt);
    m_time += dt;
    m_push *= std::exp(-3 * dt);
    if (m_wait > 0) {
        m_wait -= dt;
        if (m_wait <= 0 && m_clear) { stuck.clear(); hits.clear(); visit = 0; m_clear = false; if (!mine) m_wait = .9f; }
        if (m_wait > 0) return;
    }
    if (over) return;
    if (mine) {
        // Held, the breath stills the hand for two seconds and a half; then it is worse than before.
        m_breath = steady && m_breath > 0 ? std::max(0.0f, m_breath - dt / 2.5f) : std::min(1.0f, m_breath + dt / 3.5f * (steady ? 0.0f : 1.0f));
        const float calm = steady && m_breath > 0 ? .22f : steady ? 1.5f : 1.0f, w = .0085f * calm;
        m_aim = aim;
        const Vec3 sway(std::sin(1.7f * m_time) + .6f * std::sin(2.9f * m_time + 1), std::sin(1.3f * m_time + 2) + .6f * std::sin(3.7f * m_time), 0);
        const Vec3 to = aim + sway * w + Vec3(0, .03f * m_push, 0);
        m_hand += (to - m_hand) * (1 - std::exp(-14 * dt));
        return;
    }
    // The house: what it needs, where that is, and how near it lands to it.
    static const float off[3] = { .036f, .017f, .0075f };
    const int n = left[1];
    const std::string how = way(n, 3 - (int)stuck.size());
    int value = 20, times = strength ? 3 : 1;
    if (!how.empty()) {
        const std::string t = how.substr(0, how.find(' '));
        times = t[0] == 'T' ? 3 : t[0] == 'D' ? 2 : 1;
        value = t == "BULL" ? 25 : std::atoi(t.c_str() + (times > 1 ? 1 : 0));
        if (t == "BULL") times = 2;
    } else if (n < 62) { value = n % 2 ? (n > 21 ? 19 : 1) : (n > 22 ? 20 : 2); times = 1; if (n - value < 2) value = 1; }
    land(middle(value, times) + Vec3(roll(), roll(), 0) * off[strength], out);
}
void DartsGame::release(GameSounds* out) {
    if (!throwing()) return;
    ++darts;
    m_push = 1;
    // Even a still hand is not a vice.
    land(m_hand + Vec3(roll(), roll(), 0) * .0028f, out);
}
void DartsGame::land(const Vec3& p, GameSounds* out) {
    const DartHit h = at(p.x, p.y);
    const int who = mine ? 0 : 1;
    if (stuck.empty()) before = left[who];
    stuck.push_back(p);
    hits.push_back(h);
    if (out) out->push_back({ GameSound::Dart, p, h.value ? .5f : .9f });
    const int rest = left[who] - h.score();
    m_wait = .35f;
    if (rest == 0 && h.times == 2) {
        left[who] = 0;
        visit += h.score();
        over = true;
        winner = mine ? 1 : -1;
        if (mine) { checkout = before; bestVisit = std::max(bestVisit, visit); }
        visits[who].push_back(visit);
        word = mine ? "Game shot" : "The house checks out"; said = 4;
        return;
    }
    if (rest < 2) { finishVisit(true); return; }
    left[who] = rest;
    visit += h.score();
    if (stuck.size() >= 3) finishVisit(false);
    else if (!mine) m_wait = .9f;
}
void DartsGame::finishVisit(bool bust) {
    const int who = mine ? 0 : 1;
    if (bust) { left[who] = before; visit = 0; word = "Bust"; said = 2; }
    else {
        if (mine) { bestVisit = std::max(bestVisit, visit); tons += visit == 180; }
        if (visit >= 100) { word = visit == 180 ? "One hundred and eighty!" : std::to_string(visit) + ", well thrown"; said = 2; }
    }
    visits[who].push_back(visit);
    if (!alone) mine = !mine;
    m_clear = true;
    m_wait = 1.6f;
}
} // namespace pm
