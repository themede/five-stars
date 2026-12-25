// =============================================================================
//  CityVoicesMix.h - the audio side: plays what it is told to, into a block.
//
//  The game side writes a CityOrders: for each of 24 places, which voice sits there
//  and how loud, how far to the side, how muffled. It is a whole picture every time
//  and not a list of events, so a picture that is never read loses nothing.
//
//  Today AudioOut renders on the game's own thread. CityHandoff works there and goes
//  on working if the sound gets a thread of its own: three copies change hands by one
//  atomic exchange, so neither side ever waits or reads half a picture.
// =============================================================================
#pragma once
#include <atomic>
#include "CityVoicesHall.h"

namespace pm {

constexpr int kCitySlots = 24;

struct CityOrder {
    uint32_t serial = 0;             // a new number is a new voice; 0 is nobody
    CityVoiceKind kind = CityVoiceKind::Count;
    int      variant = 0;
    uint32_t seed = 0;
    float    gain = 0.0f;
    float    pan = 0.0f;             // -1 left .. 1 right
    float    cut = 18000.0f;         // Hz; what walls and air leave of the top
    float    send = 0.0f;            // into the room
    float    wide = 0.0f;            // 0 a point, 1 all round
    CityDrive drive;
};
struct CityOrders {
    CityOrder     slot[kCitySlots];
    CityRoomSound room;
    float         master = 1.0f;
};

template <class T> class CityHandoff {
public:
    T& write() { return m_box[m_back]; }
    void publish() { m_back = m_middle.exchange(m_back | kFresh, std::memory_order_acq_rel) & 3; }
    const T& read() {
        if (m_middle.load(std::memory_order_relaxed) & kFresh) m_front = m_middle.exchange(m_front, std::memory_order_acq_rel) & 3;
        return m_box[m_front];
    }
private:
    static constexpr int kFresh = 4;
    T m_box[3];
    std::atomic<int> m_middle{ 1 };
    int m_back = 0, m_front = 2;
};

class CityMixer {
public:
    void reset();
    // Adds `frames` of interleaved stereo to `out`. No locks, nothing allocated.
    void add(const CityOrders& o, float* out, int frames);

    int   sounding() const;          // voices with any gain left
    float peak() const { return m_peak; }

private:
    struct Slot {
        CityVoice voice;
        uint32_t  serial = 0;
        float     left = 0, right = 0, send = 0, cut = 18000.0f, wide = 0;
        float     a = 0, b = 0;      // the two poles of its muffling
        CityDrive drive;
        float     late[1024] = {};   // a wide voice reaches the other ear later
        int       at = 0;
    };
    void block(const CityOrders& o, float* out, int n);
    bool turn(Slot& s, const CityOrder& o, float* left, float* right, float* send, int n);

    Slot     m_slot[kCitySlots];
    CityHall m_hall;
    float    m_master = 0.0f, m_peak = 0.0f, m_hold = 1.0f;
};

// Two sounds in one: `city` (interleaved, floats) added to 16-bit samples. Straight
// through up to three quarters, then a knee; AudioOut never goes over two thirds by
// itself, so the game's own sound is not bent by being here.
void cityAddTo(short* pcm, const float* city, int samples);

} // namespace pm
