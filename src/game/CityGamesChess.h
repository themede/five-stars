// CityGamesChess.h - chess and draughts at the park tables: the rules, the count of a
// game until it ends, and who sits opposite. Squares go a1 = 0, b1 = 1 .. h8 = 63.
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "CityGamesMind.h"

namespace pm {

struct ChessBoard {
    enum : int8_t { Pawn = 1, Knight, Bishop, Rook, Queen, King };
    struct Move {
        int8_t from = 0, to = 0, promo = 0;
        bool operator==(const Move& o) const { return from == o.from && to == o.to && promo == o.promo; }
    };
    int8_t  at[64] = {};                         // black is negative
    bool    white = true;
    uint8_t castle = 0;                          // 1 K, 2 Q, 4 k, 8 q
    int8_t  ep = -1;                             // the square a pawn has just jumped over
    int     half = 0, full = 1;

    static ChessBoard start();
    bool     fen(const char* s);
    void     moves(std::vector<Move>& out) const;                  // legal ones
    ChessBoard after(const Move& m) const;
    bool     hit(int square, bool byWhite) const;                  // attacked
    bool     check() const;
    uint64_t key() const;
    int      value() const;
    int      loud(const Move& m) const;
    bool     stuck() const { return check(); }
    bool     restless() const { return check(); }
    bool     dead() const;                                         // neither side can ever mate, or fifty moves are up
    std::string name(const Move& m) const;                         // Nf3, exd5, O-O, e8=Q+
};

struct DraughtsBoard {
    enum : int8_t { Man = 7, King = 8 };                           // as PlayScene draws them
    struct Move {
        int8_t from = 0, to = 0, count = 0;
        int8_t way[10] = {}, took[10] = {};                        // where it lands and what it jumps, in turn
        bool operator==(const Move& o) const { if (from != o.from || count != o.count || to != o.to) return false; for (int i = 0; i < count; ++i) if (way[i] != o.way[i]) return false; return true; }
    };
    int8_t at[64] = {};                                            // the dark squares only; white starts below and moves second
    bool   white = false;
    int    quiet = 0;                                              // moves since a man moved or anything was taken

    static DraughtsBoard start();
    void     moves(std::vector<Move>& out) const;
    DraughtsBoard after(const Move& m) const;
    uint64_t key() const;
    int      value() const;
    int      loud(const Move& m) const { return m.count; }
    bool     stuck() const { return true; }                        // who cannot move has lost
    bool     restless() const;
    bool     dead() const { return quiet >= 80; }
    std::string name(const Move& m) const;                         // 11-15, 22x15x8
private:
    void jumps(int from, int at_, Move& m, int8_t* b, std::vector<Move>& out) const;
};

enum class TableEnd : int { None = 0, Mate, NoMoves, Stalemate, Threefold, Quiet, Material, Agreed, Resigned };
const char* tableEndName(TableEnd e);

// A game against the house, whichever it is.
template <class B> struct TableGame {
    using Move = typename B::Move;
    B     board = B::start();
    bool  playerWhite = true;
    int   strength = 1;                                            // 0..2
    std::vector<uint64_t> past;
    std::vector<std::string> notes;
    std::vector<Move> legal;
    Move  last;
    bool  moved = false;                                           // `last` holds one
    TableEnd end = TableEnd::None;
    int   winner = 0;                                              // 1 the player, -1 the house
    int   score = 0;                                               // the house's own opinion of itself
    GameMind<B> mind;

    void begin(bool white, int skill, uint32_t seed) {
        mind.stop();
        board = B::start(); playerWhite = white; strength = skill; m_seed = seed;
        past.assign(1, board.key()); notes.clear(); moved = false; end = TableEnd::None; winner = 0; score = 0; m_wait = 0;
        board.moves(legal);
    }
    bool mine() const { return end == TableEnd::None && board.white == playerWhite; }
    void play(const Move& m) {
        notes.push_back(board.name(m));
        const bool white = board.white;
        board = board.after(m);
        last = m; moved = true;
        past.push_back(board.key());
        board.moves(legal);
        m_wait = 0;
        if (legal.empty()) finish(board.stuck() ? (std::is_same<B, ChessBoard>::value ? TableEnd::Mate : TableEnd::NoMoves) : TableEnd::Stalemate, white == playerWhite ? 1 : -1);
        else if (std::count(past.begin(), past.end(), past.back()) >= 3) finish(TableEnd::Threefold, 0);
        else if (board.dead()) finish(quiet() ? TableEnd::Quiet : TableEnd::Material, 0);
    }
    // The house takes at least a moment over every move.
    bool update(float dt, float leastSeconds = .6f) {
        if (end != TableEnd::None || mine()) return false;
        static const typename GameMind<B>::Skill skill[3] = { { 2, 4000, 60 }, { 5, 60000, 12 }, { 12, 900000, 0 } };
        if (!mind.busy()) { mind.think(board, past, skill[strength], m_seed += 77); m_wait = 0; }
        m_wait += dt;
        if (!mind.done() || m_wait < leastSeconds) return false;
        const Move m = mind.take(&score);
        play(m);
        return true;
    }
    // It gives a draw when it is no better off and the game is no longer young.
    bool offerDraw() {
        if (!mine() || past.size() < 40 || score > 30) return false;
        finish(TableEnd::Agreed, 0);
        return true;
    }
    void resign() { if (end == TableEnd::None) { mind.stop(); finish(TableEnd::Resigned, -1); } }

private:
    void finish(TableEnd e, int who) { end = e; winner = e == TableEnd::Mate || e == TableEnd::NoMoves || e == TableEnd::Resigned ? who : 0; }
    bool quiet() const;
    uint32_t m_seed = 1;
    float m_wait = 0;
};
template <> inline bool TableGame<ChessBoard>::quiet() const { return board.half >= 100; }
template <> inline bool TableGame<DraughtsBoard>::quiet() const { return true; }

} // namespace pm
