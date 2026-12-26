// =============================================================================
//  WheelHands.h - where a driver's two hands are on the rim, and when one lets go.
//
//  A hand that holds goes where the rim goes. It can do that for a part of a turn
//  only: over the top the arm is out, at the bottom the lap is in the way. So it
//  lets go before that, comes round through the air and takes the rim again further
//  back, while the other one goes on turning: push and pull, never both off at
//  once. On the way back to straight ahead the rim runs through both hands, as a
//  driver lets it, and they stay at a quarter to three.
//
//  Angles are clockwise from the top of the wheel as the driver sees it, radians,
//  the same way `rim` counts: plus is a turn to the right. Header only, no pose.
// =============================================================================
#pragma once
#include "../core/Math.h"

namespace pm {

class WheelHands {
public:
    struct Limits {
        float top = 0.12f;      // how near to twelve o'clock a hand goes
        float low = 0.62f;      // how far below a quarter to three
    };
    static constexpr float kHome = 1.53f;

    void reset() { *this = WheelHands(); }

    void update(float rim, float dt, const Limits& lim) {
        if (!m_ready || std::fabs(rim - m_rim) > 2.0f) {      // the first frame, or another car
            m_rim = rim; m_rate = m_run = m_still = 0.0f; m_ready = true;
            for (Hand& h : m_hand) h = Hand();
            return;
        }
        const float turn = rim - m_rim;
        const float rate = turn / std::max(dt, 1.0e-4f);
        m_rim = rim;
        m_rate = damp(m_rate, rate, 30.0f, dt);
        const float fast = std::fabs(m_rate);
        // Back to the middle and quickly: the hands only guide.
        const bool back = m_rate * rim < 0.0f && fast > 3.2f;
        m_run = damp(m_run, back ? 1.0f : 0.0f, back ? 22.0f : 9.0f, dt);
        m_still = fast < 0.30f ? m_still + dt : 0.0f;

        const float low = kHome + lim.low;
        for (int i = 0; i < 2; ++i) {
            Hand& h = m_hand[i];
            const float d = side(i) * turn;                   // outwards from the top is plus
            if (h.away) {
                h.t += dt / h.time;
                const float s = smoothstep01(h.t);
                h.from += d * (1.0f - s);                     // it leaves and lands at the speed of the rim
                h.to = clampf(h.to + d * s, lim.top, low);
                h.at = lerpf(h.from, h.to, s);
                if (h.t >= 1.0f) { h.away = false; h.at = h.to; }
                continue;
            }
            h.at += d * (1.0f - 0.85f * m_run);
            h.at = lerpf(h.at, moveTowards(h.at, kHome, 7.0f * dt), m_run);
            h.at = clampf(h.at, lim.top, low);                // nobody to take over: the rim slips through
        }

        // Who has to let go next: the one with less of its way left.
        if (m_hand[0].away || m_hand[1].away) return;
        int who = -1;
        float least = 1.0e9f;
        for (int i = 0; i < 2; ++i) {
            const float way = side(i) * m_rate;
            const float room = way > 0.0f ? low - m_hand[i].at : m_hand[i].at - lim.top;
            const float left = fast > 0.35f ? room / fast : 1.0e8f;       // seconds
            if (left < least) { least = left; who = i; }
        }
        if (who >= 0 && least < std::max(0.045f, dt) && m_run < 0.5f) {
            Hand& h = m_hand[who];
            const bool down = side(who) * m_rate > 0.0f;
            // Taken again where the longest pull lies ahead.
            const float to = down ? lerpf(kHome - 0.55f, lim.top + 0.35f, saturate(fast / 6.0f)) : low - 0.06f;
            const Hand& o = m_hand[1 - who];
            const float room = side(1 - who) * m_rate > 0.0f ? low - o.at : o.at - lim.top;
            if (room > 0.05f) { go(h, to, saturate(fast / 5.0f)); return; }
        }
        // Held so for a while: back to a quarter to three, one hand after the other.
        // In a long bend a hand that is not far from there stays where it is.
        if (m_still > 0.45f) {
            const float a = std::fabs(m_hand[0].at - kHome), b = std::fabs(m_hand[1].at - kHome);
            Hand& h = m_hand[a > b ? 0 : 1];
            if (std::max(a, b) > (std::fabs(rim) < 0.20f ? 0.34f : 0.72f)) { go(h, kHome, 0.0f); m_still = 0.20f; }
        }
    }

    // Clockwise from the top. i: 0 left, 1 right.
    float angle(int i) const { return side(i) * m_hand[i].at; }
    // 0 on the rim .. 1 in the air between two holds.
    float off(int i) const { return m_hand[i].away ? std::sin(PI * saturate(m_hand[i].t)) : 0.0f; }
    // The fingers: open before the hand leaves and closed only when it is there.
    float open(int i) const {
        const Hand& h = m_hand[i];
        return h.away ? smoothstep01(h.t / 0.22f) * (1.0f - smoothstep01((h.t - 0.72f) / 0.28f)) : 0.22f * m_run;
    }
    bool away(int i) const { return m_hand[i].away; }

private:
    struct Hand {
        float at = kHome;                 // outwards from the top, either hand
        float from = 0.0f, to = 0.0f, t = 0.0f, time = 0.2f;
        bool  away = false;
    };
    static float side(int i) { return i == 0 ? -1.0f : 1.0f; }
    static void go(Hand& h, float to, float hurry) {
        h.from = h.at; h.to = to; h.t = 0.0f; h.away = true;
        h.time = clampf(0.13f + 0.13f * std::fabs(to - h.at), 0.17f, 0.32f) * lerpf(1.0f, 0.58f, hurry);
    }

    Hand  m_hand[2];
    float m_rim = 0.0f, m_rate = 0.0f;
    float m_run = 0.0f;                   // 1: the rim runs back through the hands
    float m_still = 0.0f;                 // s the rim has been held where it is
    bool  m_ready = false;
};

} // namespace pm
