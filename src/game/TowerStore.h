// =============================================================================
//  TowerStore.h - the storeys that exist just now.
//
//  Whoever needs one asks for it each frame with want(); it is made on a thread of its
//  own and handed over by collect(). A storey nobody has asked for in a while is let go.
//  What is made is always the same, so nothing is lost by forgetting it.
// =============================================================================
#pragma once
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>
#include "TowerNav.h"

namespace pm {

struct TowerChunk { NyPart part; Vec3 lo, hi; bool well = false; };    // what goes to the card at once
struct TowerFloor {                          // one storey with what the game made of it
    std::unique_ptr<TowerStorey> s;           // its patches have gone into the chunks
    std::vector<TowerChunk> chunks;
    std::vector<SimpleMeshData> texts;       // what is written on each door
    TowerNav nav;
    std::vector<float>   open;               // how far each door stands open, 0..1
    std::vector<uint8_t> held;               // somebody is near it, this frame
    int      tower = 0, number = 0;
    uint32_t id = 0;                         // never used twice: for whoever keeps something of it
    float    unwanted = 0;                   // seconds since anybody asked
};

class TowerStore {
public:
    ~TowerStore();
    void want(int tower, int number);
    // Once a frame, after the wants. `wait`: stand still until all of them are there.
    void collect(float dt, bool wait);
    TowerFloor* get(int tower, int number);
    const std::vector<std::unique_ptr<TowerFloor>>& all() const { return m_have; }
    void forget();                           // all of it, at once
    bool busy() const { return !m_asked.empty(); }
private:
    void run();
    struct Key { int tower, number; bool operator==(const Key& o) const { return tower == o.tower && number == o.number; } };
    std::vector<std::unique_ptr<TowerFloor>> m_have;
    std::vector<Key> m_asked, m_wants;       // given to the thread; wanted this frame
    uint32_t m_next = 1;
    // Shared with the thread.
    std::thread m_thread;
    std::mutex m_lock;
    std::condition_variable m_wake, m_done;
    std::deque<Key> m_queue;
    std::vector<std::unique_ptr<TowerFloor>> m_made;
    bool m_stop = false;
};

} // namespace pm
