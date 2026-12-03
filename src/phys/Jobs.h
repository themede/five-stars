// =============================================================================
//  Jobs.h - a fork-join pool for the physics islands.
//
//  The engine had no threads at all. Physics is the first thing that needs
//  them, and it needs exactly one shape of parallelism: "here are N islands,
//  solve each of them, tell me when all are done". Nothing is shared between
//  two islands within a step, so no job ever waits on another, and the result
//  cannot depend on which thread picked which island - the single and the
//  many threaded runs come out bit for bit the same, which a test checks.
//
//  The calling thread works too, so a pool of zero workers is simply the
//  serial loop, and that is what tests use as the reference.
// =============================================================================
#pragma once
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <vector>

namespace pm {

class JobPool {
public:
    using Fn = void (*)(void* ctx, int index);

    ~JobPool() { stop(); }

    // `workers` < 0 picks hardware threads minus two (one for the game, one
    // for the driver), at least zero.
    void start(int workers = -1);
    void stop();
    int  workers() const { return (int)m_threads.size(); }
    // Which thread is running this job: 0 the caller, 1..workers() the pool.
    // For scratch memory owned per thread and sized before the jobs start.
    static int slot();

    // fn(ctx, i) for every i in [0, n). Returns when all of them have run.
    // Jobs are taken in index order, so put the most expensive first.
    void run(int n, Fn fn, void* ctx);

    template <class F>
    void forEach(int n, F& f) {
        run(n, [](void* c, int i) { (*(F*)c)(i); }, &f);
    }

private:
    void worker();
    void drain();

    std::vector<std::thread> m_threads;
    std::mutex              m_mutex;
    std::condition_variable m_wake;
    std::condition_variable m_done;
    uint64_t         m_generation = 0;
    bool             m_quit = false;
    Fn               m_fn = nullptr;
    void*            m_ctx = nullptr;
    int              m_n = 0;
    std::atomic<int> m_next{ 0 };
    std::atomic<int> m_finished{ 0 };
    int              m_busy = 0;      // workers inside drain() for this generation
};

} // namespace pm
