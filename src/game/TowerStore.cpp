// See TowerStore.h.
#include "TowerStore.h"
#include "../world/NyKinds.h"
#include "../world/NyTowerMoving.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
void append(SimpleMeshData& to, SimpleMeshData& from) {
    if (from.idx.empty()) return;
    if (to.idx.empty()) { to = std::move(from); return; }
    const uint32_t base = (uint32_t)to.verts.size();
    to.verts.insert(to.verts.end(), from.verts.begin(), from.verts.end());
    to.idx.reserve(to.idx.size() + from.idx.size());
    for (uint32_t i : from.idx) to.idx.push_back(base + i);
}
// A storey is written in many small patches; the card would rather have a few.
void gather(NyDetail& d, bool well, std::vector<TowerChunk>& out) {
    constexpr float kCell = 15.0f;
    struct Key { int x, z; };
    std::vector<Key> keys;
    const size_t first = out.size();
    for (NyPart& p : d.parts) {
        Vec3 lo(1e9f), hi(-1e9f);
        p.bounds(lo, hi);
        if (lo.x > hi.x) continue;
        const Key k{ (int)std::floor(.5f * (lo.x + hi.x) / kCell), (int)std::floor(.5f * (lo.z + hi.z) / kCell) };
        size_t i = 0;
        while (i < keys.size() && (keys[i].x != k.x || keys[i].z != k.z)) ++i;
        if (i == keys.size()) { keys.push_back(k); out.emplace_back(); out.back().well = well; out.back().lo = lo; out.back().hi = hi; }
        TowerChunk& c = out[first + i];
        for (int s = 0; s < (int)NySkin::Count; ++s) append(c.part.skin[s], p.skin[s]);
        append(c.part.glass, p.glass); append(c.part.paint, p.paint); append(c.part.glow, p.glow);
        c.lo = Vec3(std::min(c.lo.x, lo.x), std::min(c.lo.y, lo.y), std::min(c.lo.z, lo.z));
        c.hi = Vec3(std::max(c.hi.x, hi.x), std::max(c.hi.y, hi.y), std::max(c.hi.z, hi.z));
    }
    for (size_t i = first; i < out.size(); ++i) nySettle(out[i].part, true);      // here, on the thread that builds, not in the frame
    d.parts.clear();
    d.parts.shrink_to_fit();
}
}

TowerStore::~TowerStore() {
    { std::lock_guard<std::mutex> hold(m_lock); m_stop = true; }
    m_wake.notify_all();
    if (m_thread.joinable()) m_thread.join();
}

void TowerStore::run() {
    std::unique_lock<std::mutex> hold(m_lock);
    for (;;) {
        m_wake.wait(hold, [&] { return m_stop || !m_queue.empty(); });
        if (m_stop) return;
        const Key k = m_queue.front();
        m_queue.pop_front();
        hold.unlock();
        auto f = std::make_unique<TowerFloor>();
        f->tower = k.tower; f->number = k.number;
        f->s = buildTowerStorey(k.tower, k.number);
        if (f->s) {
            f->nav.build(*f->s);
            gather(f->s->rooms, false, f->chunks);
            gather(f->s->wells, true, f->chunks);
            f->open.assign(f->s->doors.size(), 0.0f);
            f->held.assign(f->s->doors.size(), 0);
            f->texts.resize(f->s->doors.size());
            for (size_t i = 0; i < f->texts.size(); ++i) {
                const TowerDoor& d = f->s->doors[i];
                towerLeafText(d, dot(cross(Vec3(0, 1, 0), d.into), d.along) > 0 ? 1 : -1, f->texts[i]);
            }
        }
        hold.lock();
        m_made.push_back(std::move(f));
        m_done.notify_all();
    }
}

TowerFloor* TowerStore::get(int tower, int number) {
    for (auto& f : m_have) if (f->tower == tower && f->number == number) return f.get();
    return nullptr;
}
void TowerStore::want(int tower, int number) {
    if (tower < 0 || tower >= kTowers || !towers()[(size_t)tower].found || number < 0 || number > towers()[(size_t)tower].storeys()) return;
    const Key k{ tower, number };
    if (std::find(m_wants.begin(), m_wants.end(), k) == m_wants.end()) m_wants.push_back(k);
}
void TowerStore::collect(float dt, bool wait) {
    for (auto& f : m_have) f->unwanted += dt;
    std::vector<Key> ask;
    for (const Key& k : m_wants) {
        if (TowerFloor* f = get(k.tower, k.number)) f->unwanted = 0;
        else if (std::find(m_asked.begin(), m_asked.end(), k) == m_asked.end()) ask.push_back(k);
    }
    if (!ask.empty() || !m_asked.empty()) {
        if (!m_thread.joinable()) m_thread = std::thread([this] { run(); });
        std::vector<std::unique_ptr<TowerFloor>> made;
        {
            std::unique_lock<std::mutex> hold(m_lock);
            // What was asked for and is no longer wanted need not be made: a lift going past.
            for (size_t i = 0; i < m_queue.size();)
                if (std::find(m_wants.begin(), m_wants.end(), m_queue[i]) == m_wants.end()) {
                    m_asked.erase(std::remove(m_asked.begin(), m_asked.end(), m_queue[i]), m_asked.end());
                    m_queue.erase(m_queue.begin() + (std::ptrdiff_t)i);
                } else ++i;
            for (const Key& k : ask) { m_queue.push_back(k); m_asked.push_back(k); }
            if (!ask.empty()) m_wake.notify_all();
            if (wait) m_done.wait(hold, [&] { return m_queue.empty() && m_made.size() >= m_asked.size(); });
            made.swap(m_made);
        }
        for (auto& f : made) {
            m_asked.erase(std::remove(m_asked.begin(), m_asked.end(), Key{ f->tower, f->number }), m_asked.end());
            if (!f->s || get(f->tower, f->number)) continue;
            f->id = m_next++;
            m_have.push_back(std::move(f));
        }
    }
    m_have.erase(std::remove_if(m_have.begin(), m_have.end(), [](const std::unique_ptr<TowerFloor>& f) { return f->unwanted > 6.0f; }), m_have.end());
    m_wants.clear();
}
void TowerStore::forget() { m_have.clear(); }

} // namespace pm
