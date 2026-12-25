// CityScreensAir.cpp - which picture is painted next, and the hand-over.
#include "CityScreensAir.h"
#include <algorithm>
#include <chrono>

namespace pm {
using namespace cityscreen;

const CityScreensAir::Channel& CityScreensAir::channel(int i) {
    static const Channel all[kChannels] = {
        { Wide, 512, 288, Spot::Square }, { Wide, 512, 288, Spot::Square }, { Wide, 512, 288, Spot::Square }, { Wide, 512, 288, Spot::Square },
        { Tall, 288, 512, Spot::Square }, { Tall, 288, 512, Spot::Square }, { Tall, 288, 512, Spot::Square },
        { Band, 1024, 64, Spot::Square }, { Band, 1024, 64, Spot::Square },
        { Wide, 256, 144, Spot::Shop }, { Wide, 256, 144, Spot::Shop }, { Wide, 256, 144, Spot::Subway }, { Wide, 256, 144, Spot::Subway },
        { Tall, 144, 256, Spot::Shelter }, { Tall, 144, 256, Spot::Shelter }, { Tall, 144, 256, Spot::Shelter },
        { Strip, 256, 96, Spot::Taxi }, { Strip, 256, 96, Spot::Taxi },
    };
    return all[i];
}

int CityScreensAir::channelOf(const CityScreenPanel& p) {
    int fit[kChannels], n = 0;
    for (int pass = 0; pass < 2 && !n; ++pass)                      // its own place first, else anything of the shape
        for (int i = 0; i < kChannels; ++i)
            if (channel(i).shape == p.shape && (pass || channel(i).spot == p.spot)) fit[n++] = i;
    return n ? fit[(p.id % n + n) % n] : 0;
}

void CityScreensAir::start() {
    if (m_thread.joinable()) return;
    m_stop = false;
    for (int i = 0; i < kChannels; ++i) { m_near[i] = -1; m_done[i] = -1e9; m_has[i] = false; }
    m_thread = std::thread([this] { work(); });
}

void CityScreensAir::stop() {
    if (!m_thread.joinable()) return;
    { std::lock_guard<std::mutex> hold(m_lock); m_stop = true; }
    m_wake.notify_all();
    m_thread.join();
}

void CityScreensAir::ask(const CityScreensFeed& feed, const float near_[kChannels]) {
    {
        std::unique_lock<std::mutex> hold(m_lock, std::try_to_lock);
        if (!hold.owns_lock()) return;                              // it is handing over a picture: ask again next frame
        m_feed = feed;
        for (int i = 0; i < kChannels; ++i) m_near[i] = near_[i];
        m_new = true;
    }
    m_wake.notify_one();
}

const std::vector<uint8_t>* CityScreensAir::take(int& which) {
    std::unique_lock<std::mutex> hold(m_lock, std::try_to_lock);
    if (!hold.owns_lock()) return nullptr;
    for (int k = 0; k < kChannels; ++k) {
        const int i = (m_next + k) % kChannels;
        if (!m_has[i]) continue;
        std::swap(m_out, m_ready[i]);
        m_has[i] = false; m_mean[i] = m_readyMean[i]; m_next = i + 1; which = i;
        return &m_out;
    }
    return nullptr;
}

void CityScreensAir::work() {
    std::unique_ptr<Canvas> spare[kChannels];
    std::vector<uint8_t> mine;
    CityScreensFeed feed;
    for (;;) {
        int pick = -1;
        {
            std::unique_lock<std::mutex> hold(m_lock);
            m_wake.wait(hold, [&] { return m_stop || m_new; });
            if (m_stop) return;
            m_new = false;
            // The one furthest behind its due: twenty pictures a second close by,
            // eight at two hundred metres. A picture nobody fetched is not repeated.
            double most = 1;
            for (int i = 0; i < kChannels; ++i) {
                if (m_near[i] < 0 || m_has[i]) continue;
                const double due = m_feed.seconds < m_done[i] ? 9 : (m_feed.seconds - m_done[i]) * lerpf(20, 8, saturate(m_near[i] / 200));
                if (due > most) { most = due; pick = i; }
            }
            if (pick < 0) continue;
            feed = m_feed;
            m_done[pick] = feed.seconds;
        }
        const Channel& c = channel(pick);
        const auto t0 = std::chrono::steady_clock::now();
        Canvas a(c.w, c.h);
        // The second canvas is needed for a change of programme only.
        const Slot now = whatIsOn(c.spot, c.shape, pick, feed);
        if (now.change < 1 && !spare[pick]) spare[pick] = std::make_unique<Canvas>(c.w, c.h);
        if (now.change < 1) paintNow(a, *spare[pick], now, feed); else { paintNow(a, a, now, feed); spare[pick].reset(); }
        const Vec3 mean = a.mean();
        mine = a.pixels();
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        std::lock_guard<std::mutex> hold(m_lock);
        std::swap(m_ready[pick], mine);
        m_readyMean[pick] = mean; m_has[pick] = true; ++m_count;
        m_ms = m_count == 1 ? ms : m_ms * .95 + ms * .05;
        m_new = true;                                               // look at once whether another is due
    }
}

} // namespace pm
