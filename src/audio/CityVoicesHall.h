// CityVoicesHall.h - the room everything is heard in. Eight delays that feed each
// other through a matrix that loses nothing, so what is lost is only what the walls
// take. Their lengths are the room's own: a shop answers in a hundredth of a second, a
// station hall in a tenth.
#pragma once
#include "CityVoices.h"

namespace pm {

struct CityRoomSound {
    float size  = 12.0f;     // metres between walls, on the average
    float ring  = 0.5f;      // seconds to die away by 60 dB
    float dull  = 0.4f;      // 0 tiles, 1 carpets: how much sooner the top goes
    float level = 0.0f;      // how much of it is heard at all; 0 in the open
};

class CityHall {
public:
    static constexpr float kLeast = 2.5f, kMost = 26.0f;    // sizes it can take
    void set(const CityRoomSound& r) { m_want = r; }
    // Adds the answer to n mono samples. Another size of room fades this one out and
    // starts the next from silence: a delay that changed length would slide in pitch.
    void run(const float* in, float* left, float* right, int n);
    void clear();
    float size() const { return m_size; }

private:
    static constexpr int kLines = 8, kLong = 8192;
    float m_line[kLines][kLong] = {};
    float m_damp[kLines] = {};
    int   m_len[kLines] = {};
    float m_keep[kLines] = {};
    int   m_at = 0;
    CityRoomSound m_want;
    float m_size = 0.0f, m_gain = 0.0f, m_low = 0.0f;
};

} // namespace pm
