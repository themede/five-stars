// =============================================================================
//  CityScreensAir.h - the pictures on the air, painted on a thread of their own.
//
//  Hundreds of screens hang in the city, but only a few pictures are painted:
//  a channel is one picture, and every screen of its size and place shows one
//  of the channels. The thread paints the channels somebody can see, the
//  nearest first, and hands over finished pictures; the game never waits.
//
//  Eighteen channels, 1.47 million pixels: 5.9 MB, 7.8 MB with mips.
// =============================================================================
#pragma once
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>
#include "CityScreensShow.h"

namespace pm {

// Where one screen hangs. `right` runs the way the picture is read.
struct CityScreenPanel {
    Vec3  mid, right = Vec3(1, 0, 0), up = Vec3(0, 1, 0);
    float half = 1, high = .5f;                // half its width and half its height
    int   shape = cityscreen::Wide;
    cityscreen::Spot spot = cityscreen::Spot::Square;
    int   id = 0;                              // neighbours want different ones
    float range = 160;                         // beyond this it is not painted for
    Vec3  out() const { return cross(up, right); }
};

class CityScreensAir {
public:
    struct Channel { int shape, w, h; cityscreen::Spot spot; };
    static constexpr int kChannels = 18;
    static const Channel& channel(int i);
    // The channel a screen shows: always the same one, so nothing jumps as one walks.
    static int channelOf(const CityScreenPanel& p);

    ~CityScreensAir() { stop(); }
    void start();
    void stop();
    // How near the closest viewer of each channel stands (or < 0 for nobody), and the news.
    void ask(const CityScreensFeed& feed, const float near_[kChannels]);
    // The next finished picture, nullptr when none is new. It stays valid until the next take().
    const std::vector<uint8_t>* take(int& channel);
    Vec3  mean(int channel) const { return m_mean[channel]; }     // linear light of the last one taken
    double paintMs() const { return m_ms; }    // a slow average over pictures
    int    painted() const { return m_count; }

private:
    void work();
    std::thread m_thread;
    std::mutex  m_lock;
    std::condition_variable m_wake;
    bool m_stop = false, m_new = false;
    CityScreensFeed m_feed;
    float  m_near[kChannels] = {};
    double m_done[kChannels] = {};             // the clock at which each was last painted
    std::vector<uint8_t> m_ready[kChannels], m_out;
    Vec3   m_readyMean[kChannels], m_mean[kChannels];
    bool   m_has[kChannels] = {};
    int    m_next = 0;
    double m_ms = 0;
    int    m_count = 0;
};

} // namespace pm
