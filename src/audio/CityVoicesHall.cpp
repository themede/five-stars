#include "CityVoicesHall.h"
#include "../core/Math.h"
#include <cstring>

namespace pm {

void CityHall::clear() {
    std::memset(m_line, 0, sizeof(m_line));
    std::memset(m_damp, 0, sizeof(m_damp));
    m_low = m_gain = 0.0f;
}

void CityHall::run(const float* in, float* left, float* right, int n) {
    const float want = clampf(m_want.size, kLeast, kMost);
    const bool other = std::fabs(want - m_size) > 0.12f * m_size;
    if (other && m_gain < 0.004f) {
        clear();
        m_size = want;
        // No two lengths in a simple ratio, or the room sings one note.
        static constexpr float kPart[kLines] = { 1.0f, 1.127f, 1.271f, 1.409f, 1.553f, 1.723f, 1.889f, 2.083f };
        for (int k = 0; k < kLines; ++k)
            m_len[k] = std::min((int)(want * kPart[k] / 343.0f * (float)kCityRate) | 1, kLong - 1);
    }
    const float aim = other ? 0.0f : m_want.level;
    if (m_gain < 1.0e-5f && aim <= 0.0f && m_want.level <= 0.0f) return;

    const float ring = std::max(m_want.ring, 0.1f);
    for (int k = 0; k < kLines; ++k) m_keep[k] = std::exp(-6.9f * (float)m_len[k] / (ring * (float)kCityRate));
    const float wall = 0.75f - 0.62f * saturate(m_want.dull);
    // 25 ms out, 25 ms in.
    const float step = (aim > m_gain ? 1.0f : -1.0f) / (0.025f * (float)kCityRate) * std::max(m_want.level, 0.2f);
    for (int i = 0; i < n; ++i) {
        if (m_gain != aim) m_gain = std::fabs(aim - m_gain) <= std::fabs(step) ? aim : m_gain + step;
        m_low += (in[i] - m_low) * 0.012f;                 // no mud: the lowest octave stays dry
        const float x = 0.35f * (in[i] - m_low);
        float v[kLines], sum = 0.0f;
        for (int k = 0; k < kLines; ++k) {
            const float y = m_line[k][(m_at - m_len[k]) & (kLong - 1)];
            m_damp[k] += (y - m_damp[k]) * wall;
            v[k] = m_damp[k] * m_keep[k];
            sum += v[k];
        }
        sum *= 2.0f / (float)kLines;
        for (int k = 0; k < kLines; ++k) m_line[k][m_at] = v[k] - sum + ((k & 1) ? -x : x);
        m_at = (m_at + 1) & (kLong - 1);
        left[i]  += m_gain * (v[0] + v[2] - v[4] + v[6]);
        right[i] += m_gain * (v[1] - v[3] + v[5] + v[7]);
    }
}

} // namespace pm
