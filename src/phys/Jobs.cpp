// =============================================================================
//  Jobs.cpp - see Jobs.h.
// =============================================================================
#include "Jobs.h"

namespace pm {

static thread_local int t_slot = 0;

int JobPool::slot() { return t_slot; }

void JobPool::start(int workers) {
    stop();
    if (workers < 0) {
        const int hw = (int)std::thread::hardware_concurrency();
        workers = hw > 2 ? hw - 2 : 0;
    }
    m_quit = false;
    for (int i = 0; i < workers; ++i)
        m_threads.emplace_back([this, i] { t_slot = i + 1; worker(); });
}

void JobPool::stop() {
    {
        std::lock_guard<std::mutex> lk(m_mutex);
        m_quit = true;
    }
    m_wake.notify_all();
    for (auto& t : m_threads) t.join();
    m_threads.clear();
}

void JobPool::drain() {
    for (;;) {
        const int i = m_next.fetch_add(1, std::memory_order_relaxed);
        if (i >= m_n) break;
        m_fn(m_ctx, i);
        m_finished.fetch_add(1, std::memory_order_acq_rel);
    }
}

void JobPool::worker() {
    uint64_t seen = 0;
    for (;;) {
        {
            std::unique_lock<std::mutex> lk(m_mutex);
            m_wake.wait(lk, [&] { return m_quit || m_generation != seen; });
            if (m_quit) return;
            seen = m_generation;
            ++m_busy;
        }
        drain();
        {
            std::lock_guard<std::mutex> lk(m_mutex);
            --m_busy;
        }
        m_done.notify_all();
    }
}

void JobPool::run(int n, Fn fn, void* ctx) {
    if (n <= 0) return;
    if (m_threads.empty() || n == 1) {
        for (int i = 0; i < n; ++i) fn(ctx, i);
        return;
    }
    {
        // A worker that woke late for the last generation may still be on
        // its way out of drain(); the counters are not ours until it is.
        std::unique_lock<std::mutex> lk(m_mutex);
        m_done.wait(lk, [&] { return m_busy == 0; });
        m_fn = fn;
        m_ctx = ctx;
        m_n = n;
        m_next.store(0, std::memory_order_relaxed);
        m_finished.store(0, std::memory_order_relaxed);
        ++m_generation;
    }
    m_wake.notify_all();
    drain();
    // Every job has been claimed; wait until each has finished AND no worker
    // is still inside drain() looking at this generation's counters.
    std::unique_lock<std::mutex> lk(m_mutex);
    m_done.wait(lk, [&] {
        return m_finished.load(std::memory_order_acquire) >= m_n && m_busy == 0;
    });
}

} // namespace pm
