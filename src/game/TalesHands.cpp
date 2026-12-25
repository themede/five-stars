// TalesHands.cpp - see TalesHands.h.
#include "TalesHands.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
constexpr float kNote = 0.42f, kRest = 0.16f;        // a note sounds, and the silence after it
}

// One, two and three steps, so arranged that every setting can be reached: the
// determinant of the three rows is not a multiple of five.
int TaleHands::turn(int valve, int gauge) {
    static const int by[3][3] = { { 1, 0, 2 }, { 2, 1, 0 }, { 0, 3, 1 } };
    return by[valve][gauge];
}

void TaleHands::phrase() {
    // Never three of the same: that is a key held down and not a tune.
    while ((int)m_tune.size() < m.round + 3) {
        const int n = m_rng.dice(3);
        const size_t k = m_tune.size();
        if (k >= 2 && m_tune[k - 1] == n && m_tune[k - 2] == n) continue;
        m_tune += (char)n;
    }
    m_at = 0;
    m_time = -0.7f;
    m.mine = false;
    m.lit = -1;
}

void TaleHands::begin(TaleHandKind kind, int rounds, const std::string& code, float seconds, uint32_t seed) {
    *this = TaleHands();
    m_rng = JobRand(seed);
    m.on = true;
    m.kind = kind;
    m.rounds = std::max(rounds, 1);
    m.most = kSlips;
    m_code = code;
    m_seconds = seconds > 0.0f ? seconds : 12.0f;
    switch (kind) {
    case TaleHandKind::Echo: phrase(); break;
    case TaleHandKind::Valves: {
        for (int g = 0; g < 3; ++g) m.want[g] = m.gauge[g] = m_rng.dice(5);
        // Turned away from the marks by some honest turns, so that there is a way back.
        int n[3];
        do for (int& k : n) k = m_rng.dice(4); while (n[0] + n[1] + n[2] < 3);
        for (int v = 0; v < 3; ++v) for (int g = 0; g < 3; ++g) m.gauge[g] = (m.gauge[g] + n[v] * turn(v, g)) % 5;
        if (m.gauge[0] == m.want[0] && m.gauge[1] == m.want[1] && m.gauge[2] == m.want[2]) for (int g = 0; g < 3; ++g) m.gauge[g] = (m.gauge[g] + turn(0, g)) % 5;
        break;
    }
    case TaleHandKind::Lock: for (int& g : m.gauge) g = m_rng.dice(10); break;
    case TaleHandKind::Needle: m.lo = 0.38f; m.hi = 0.62f; m_speed = 0.55f; break;
    case TaleHandKind::Steady: m.needle = 0.55f; m.lo = 0.40f; m.hi = 0.72f; break;
    default: break;
    }
}

void TaleHands::update(float dt, int key, bool use) {
    if (m_done || !m.on || spoiled()) return;
    m_wait = std::max(m_wait - dt, 0.0f);
    m_time += dt;
    switch (m.kind) {
    case TaleHandKind::Echo:
        if (!m.mine) {
            m.hint = "Listen";
            const float each = kNote + kRest;
            const int n = m_time < 0.0f ? -1 : (int)(m_time / each);
            m.lit = n >= 0 && n < (int)m_tune.size() && m_time - each * (float)n < kNote ? m_tune[(size_t)n] : -1;
            if (n >= (int)m_tune.size()) { m.mine = true; m.lit = -1; }
            break;
        }
        m.hint = "Now you: 1, 2, 3";
        if (m_wait <= 0.0f) m.lit = -1;
        if (key < 0 || key > 2) break;
        m.lit = key;
        m_wait = 0.2f;
        if (key != m_tune[(size_t)m_at]) { slip(); phrase(); m.hint = "Not quite"; break; }
        if (++m_at < (int)m_tune.size()) break;
        if (++m.round >= m.rounds) m_done = true; else phrase();
        break;
    case TaleHandKind::Valves:
        m.hint = "1, 2, 3 turn the valves; every gauge to its mark";
        if (key >= 0 && key < 3) for (int g = 0; g < 3; ++g) m.gauge[g] = (m.gauge[g] + turn(key, g)) % 5;
        // It has to stay there for a breath.
        if (m.gauge[0] != m.want[0] || m.gauge[1] != m.want[1] || m.gauge[2] != m.want[2]) m_out = 0.0f;
        else if ((m_out += dt) > 0.6f) m_done = true;
        break;
    case TaleHandKind::Lock:
        m.hint = m_wait > 0.0f ? "It does not give" : "1, 2, 3 turn the wheels; the use key tries it";
        if (key >= 0 && key < 3) m.gauge[key] = (m.gauge[key] + 1) % 10;
        if (!use || m_wait > 0.0f) break;
        m_done = m_code.size() == 3;
        for (int i = 0; i < 3 && m_done; ++i) m_done = m.gauge[i] == m_code[(size_t)i] - '0';
        if (!m_done) m_wait = 1.0f;
        break;
    case TaleHandKind::Needle: {
        m.hint = m_wait > 0.0f && m.slips ? "Missed it" : "The use key, when it is in the mark";
        const float p = std::fmod(m_time * m_speed, 2.0f);
        m.needle = p < 1.0f ? p : 2.0f - p;
        if (!use || m_wait > 0.0f) break;
        if (m.needle < m.lo || m.needle > m.hi) { slip(); break; }
        m_wait = 0.35f;
        if (++m.round >= m.rounds) { m_done = true; break; }
        const float half = std::max(0.12f - 0.014f * (float)m.round, 0.065f), mid = m_rng.in(0.2f, 0.8f);
        m.lo = mid - half;
        m.hi = mid + half;
        m_speed = std::min(0.55f + 0.05f * (float)m.round, 0.85f);
        break;
    }
    case TaleHandKind::Steady: {
        m.needle -= (0.15f + 0.05f * std::sin(1.3f * m_time)) * dt;
        if (use) m.needle += 0.11f;
        m.needle = clampf(m.needle, 0.0f, 1.0f);
        const bool in = m.needle >= m.lo && m.needle <= m.hi;
        m.hint = in ? "Good. Keep it there" : m.needle < m.lo ? "Too low: tap the use key" : "Too high: let it sink";
        if (in) { m.held = std::min(m.held + dt / m_seconds, 1.0f); m_out = 0.0f; }
        else if ((m_out += dt) > 3.0f) { slip(); m_out = 0.0f; }
        m_done = m.held >= 1.0f;
        break;
    }
    default: m_done = true;
    }
}

} // namespace pm
