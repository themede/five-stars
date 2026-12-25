// CityGamesMind.h - a small player for two-sided board games: alpha-beta with a
// table of what it has seen, run on a thread of its own so that no frame waits.
//
// A board B gives: Move (with ==), moves(list), after(m), key(), value() for the side
// to move, stuck() - what having no moves is worth to it: a loss or a draw -,
// loud(m) - above nought for a move that must be looked past - and restless(),
// true where one may not stand still (in check, or with a capture to make).
#pragma once
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <thread>
#include <unordered_map>
#include <vector>

namespace pm {
constexpr int kMindWon = 30000;

template <class B> class GameMind {
public:
    using Move = typename B::Move;
    struct Skill { int depth; long nodes; int blur; };        // blur: how far off its judgement of a move may be

    ~GameMind() { stop(); }
    // Starts to think; done() some time later, and then move(). `past` are the keys of the game so far.
    void think(const B& b, const std::vector<uint64_t>& past, const Skill& s, uint32_t seed) {
        stop();
        m_done = false; m_stop = false;
        m_thread = std::thread([this, b, past, s, seed] { m_move = find(b, past, s, seed, &m_score); m_done = true; });
    }
    bool busy() const { return m_thread.joinable(); }
    bool done() const { return m_thread.joinable() && m_done; }
    Move take(int* score = nullptr) {
        if (m_thread.joinable()) m_thread.join();
        if (score) *score = m_score;
        return m_move;
    }
    void stop() { m_stop = true; if (m_thread.joinable()) m_thread.join(); }

    // The same, at once. The board must have a move.
    Move find(const B& b, const std::vector<uint64_t>& past, const Skill& s, uint32_t seed, int* score = nullptr) {
        m_line = past;
        if (m_line.empty() || m_line.back() != b.key()) m_line.push_back(b.key());
        m_seen.clear();
        m_nodes = 0;
        m_most = s.nodes;
        std::vector<Move> list;
        b.moves(list);
        if (list.empty()) return Move();
        order(b, list, nullptr);
        std::vector<int> off(list.size());
        for (int& o : off) { seed = seed * 1664525u + 1013904223u; o = s.blur ? (int)((seed >> 8) % (uint32_t)(2 * s.blur + 1)) - s.blur : 0; }
        Move best = list[0];
        int bestValue = 0;
        for (int depth = 1; depth <= s.depth && !spent(); ++depth) {
            int top = -2 * kMindWon, pick = -1;
            for (size_t i = 0; i < list.size() && !spent(); ++i) {
                // Nobody misjudges a mate: the blur is for the rest. It widens the window too.
                const B next = b.after(list[i]);
                m_line.push_back(next.key());
                int v = -search(next, depth - 1, -2 * kMindWon, -(top - 2 * s.blur), 1);
                m_line.pop_back();
                if (spent() && depth > 1) break;
                if (std::abs(v) < kMindWon - 500) v += off[i];
                if (v > top) { top = v; pick = (int)i; }
            }
            if (pick < 0 || (spent() && depth > 1)) break;
            best = list[(size_t)pick];
            bestValue = top;
            // The best goes first next time, with its own misjudgement.
            std::rotate(list.begin(), list.begin() + pick, list.begin() + pick + 1);
            std::rotate(off.begin(), off.begin() + pick, off.begin() + pick + 1);
            if (std::abs(top) > kMindWon - 500) break;
        }
        if (score) *score = bestValue;
        return best;
    }
    long nodes() const { return m_nodes; }

private:
    struct Seen { int value; int8_t depth, bound; Move move; };
    bool spent() const { return m_stop || (m_nodes > m_most); }
    void order(const B& b, std::vector<Move>& l, const Move* first) const {
        std::vector<std::pair<int, Move>> k;
        k.reserve(l.size());
        for (const Move& m : l) k.push_back({ first && m == *first ? 1000000 : b.loud(m), m });
        std::stable_sort(k.begin(), k.end(), [](const auto& x, const auto& y) { return x.first > y.first; });
        for (size_t i = 0; i < l.size(); ++i) l[i] = k[i].second;
    }
    int search(const B& b, int depth, int lo, int hi, int ply) {
        ++m_nodes;
        if (spent()) return 0;
        const uint64_t key = b.key();
        for (size_t i = 0; i + 1 < m_line.size(); ++i) if (m_line[i] == key) return 0;       // been here: they can always do it again
        const bool restless = b.restless();
        if (restless && ply < 24 && depth < 1) depth = depth < -5 ? depth : 1;
        std::vector<Move> list;
        b.moves(list);
        if (list.empty()) return b.stuck() ? -kMindWon + ply : 0;
        if (b.dead()) return 0;
        const bool calm = depth <= 0;
        if (calm) {                                                                          // only what is loud from here on
            const int still = b.value();
            if (still >= hi || ply > 40) return still;
            lo = std::max(lo, still);
            list.erase(std::remove_if(list.begin(), list.end(), [&](const Move& m) { return b.loud(m) <= 0; }), list.end());
            if (list.empty()) return still;
        }
        const int from = lo;
        const auto known = m_seen.find(key);
        const Move* first = nullptr;
        Move was;
        if (known != m_seen.end()) {
            const Seen& e = known->second;
            if (!calm && e.depth >= depth && std::abs(e.value) < kMindWon - 500 && (e.bound == 0 || (e.bound > 0 ? e.value >= hi : e.value <= lo))) return e.value;
            was = e.move;
            first = &was;
        }
        order(b, list, first);
        int best = calm ? lo : -2 * kMindWon;
        Move bestMove = list[0];
        for (const Move& m : list) {
            const B next = b.after(m);
            m_line.push_back(next.key());
            const int v = -search(next, depth - 1, -hi, -lo, ply + 1);
            m_line.pop_back();
            if (spent()) return 0;
            if (v > best) { best = v; bestMove = m; }
            lo = std::max(lo, v);
            if (lo >= hi) break;
        }
        if (!calm && m_seen.size() < 400000) m_seen[key] = { best, (int8_t)depth, (int8_t)(best >= hi ? 1 : best <= from ? -1 : 0), bestMove };
        return best;
    }
    std::thread m_thread;
    std::atomic<bool> m_done{ false }, m_stop{ false };
    std::vector<uint64_t> m_line;
    std::unordered_map<uint64_t, Seen> m_seen;
    long m_nodes = 0, m_most = 0;
    Move m_move{};
    int  m_score = 0;
};

// A number for each piece on each square, the same every run.
inline uint64_t mindKey(uint32_t n) {
    uint64_t z = (uint64_t)n * 0x9E3779B97F4A7C15ull + 0x632BE59BD9B4E019ull;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}
template <class B> uint64_t mindPerft(const B& b, int depth) {
    std::vector<typename B::Move> l;
    b.moves(l);
    if (depth <= 1) return depth < 1 ? 1 : l.size();
    uint64_t n = 0;
    for (const auto& m : l) n += mindPerft(b.after(m), depth - 1);
    return n;
}
} // namespace pm
