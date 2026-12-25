// CityGamesChess.cpp - see CityGamesChess.h.
#include "CityGamesChess.h"
#include <cctype>
#include <cstdlib>
#include <cstring>

namespace pm {
namespace {
int8_t kind(int8_t p) { return p < 0 ? (int8_t)-p : p; }
bool on(int f, int r) { return f >= 0 && r >= 0 && f < 8 && r < 8; }
const int8_t kLeap[8][2] = { { 1, 2 }, { 2, 1 }, { 2, -1 }, { 1, -2 }, { -1, -2 }, { -2, -1 }, { -2, 1 }, { -1, 2 } };
const int8_t kRay[8][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 1 }, { 1, -1 }, { -1, 1 }, { -1, -1 } };   // straight, then slanting
const int kWorth[7] = { 0, 100, 320, 335, 500, 940, 0 };
std::string square(int s) { return { (char)('a' + s % 8), (char)('1' + s / 8) }; }

// What a place is worth, for white, by how near the middle and how far up it is.
int place(int k, int f, int r, bool late) {
    const int mid = 3 - (std::max(std::abs(2 * f - 7), std::abs(2 * r - 7)) >> 1);          // 0 at the edge .. 3
    switch (k) {
    case ChessBoard::Pawn:   { static const int up[8] = { 0, 0, 4, 10, 18, 40, 80, 0 }, deep[8] = { 0, 0, 8, 20, 40, 75, 130, 0 }; return late ? deep[r] : up[r] + ((f == 3 || f == 4) && r > 2 ? 14 : 0) - (r == 1 && (f == 3 || f == 4) ? 12 : 0); }
    case ChessBoard::Knight: return 15 * mid - 28 + (r > 2 && r < 6 ? 6 : 0);
    case ChessBoard::Bishop: return 8 * mid - 10 - (r == 0 ? 8 : 0);
    case ChessBoard::Rook:   return r == 6 ? 22 : (f == 3 || f == 4) && r == 0 ? 8 : 0;
    case ChessBoard::Queen:  return 4 * mid - 4;
    default:                 return late ? 18 * mid - 24 : r > 1 ? -45 : r == 1 ? -20 : (f < 3 || f > 5) ? 28 : 0;
    }
}
}

// ==================================== chess =====================================
ChessBoard ChessBoard::start() { ChessBoard b; b.fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"); return b; }

bool ChessBoard::fen(const char* s) {
    *this = ChessBoard();
    static const char letters[] = " pnbrqk";
    int f = 0, r = 7;
    for (; *s && *s != ' '; ++s) {
        if (*s == '/') { if (f != 8 || r == 0) return false; f = 0; --r; continue; }
        if (*s >= '1' && *s <= '8') { f += *s - '0'; if (f > 8) return false; continue; }
        const char* k = std::strchr(letters + 1, std::tolower((unsigned char)*s));
        if (!k || f > 7) return false;
        at[r * 8 + f++] = (int8_t)((k - letters) * (std::isupper((unsigned char)*s) ? 1 : -1));
    }
    if (r != 0 || f != 8 || std::strlen(s) < 4) return false;
    white = s[1] == 'w';
    s += 3;
    for (; *s && *s != ' '; ++s) castle |= *s == 'K' ? 1 : *s == 'Q' ? 2 : *s == 'k' ? 4 : *s == 'q' ? 8 : 0;
    if (*s && s[1] >= 'a' && s[1] <= 'h' && (s[2] == '3' || s[2] == '6')) ep = (int8_t)((s[2] - '1') * 8 + s[1] - 'a');
    if (*s) for (++s; *s && *s != ' '; ++s) {}
    if (*s) { half = std::atoi(s + 1); for (++s; *s && *s != ' '; ++s) {} }
    if (*s) full = std::max(1, std::atoi(s + 1));
    return std::count(at, at + 64, (int8_t)King) == 1 && std::count(at, at + 64, (int8_t)-King) == 1;
}
bool ChessBoard::hit(int s, bool by) const {
    const int f = s % 8, r = s / 8, sign = by ? 1 : -1;
    for (int side : { -1, 1 }) if (on(f + side, r - sign) && at[(r - sign) * 8 + f + side] == Pawn * sign) return true;
    for (const auto& l : kLeap) if (on(f + l[0], r + l[1]) && at[(r + l[1]) * 8 + f + l[0]] == Knight * sign) return true;
    for (int i = 0; i < 8; ++i)
        for (int n = 1, x = f + kRay[i][0], y = r + kRay[i][1]; on(x, y); ++n, x += kRay[i][0], y += kRay[i][1]) {
            const int p = at[y * 8 + x] * sign;
            if (!at[y * 8 + x]) continue;
            if (p == Queen || p == (i < 4 ? Rook : Bishop) || (n == 1 && p == King)) return true;
            break;
        }
    return false;
}
bool ChessBoard::check() const {
    const int8_t* k = std::find(at, at + 64, (int8_t)(white ? King : -King));
    return k != at + 64 && hit((int)(k - at), !white);
}
ChessBoard ChessBoard::after(const Move& m) const {
    ChessBoard b = *this;
    const int8_t p = at[m.from];
    const int k = kind(p), step = white ? 8 : -8;
    b.half = k == Pawn || at[m.to] ? 0 : half + 1;
    b.full = full + !white;
    b.ep = -1;
    b.at[m.from] = 0;
    b.at[m.to] = m.promo ? (int8_t)(white ? m.promo : -m.promo) : p;
    if (k == Pawn) {
        if (m.to == ep && ep >= 0) b.at[m.to - step] = 0;
        if (std::abs(m.to - m.from) == 16) b.ep = (int8_t)(m.from + step);
    }
    if (k == King && std::abs(m.to - m.from) == 2) {
        const int rook = m.to > m.from ? m.from + 3 : m.from - 4;
        b.at[(m.from + m.to) / 2] = at[rook];
        b.at[rook] = 0;
    }
    // Whoever leaves or is taken on these squares takes a right with him.
    for (int s : { (int)m.from, (int)m.to })
        b.castle &= (uint8_t)~(s == 0 ? 2 : s == 7 ? 1 : s == 4 ? 3 : s == 56 ? 8 : s == 63 ? 4 : s == 60 ? 12 : 0);
    b.white = !white;
    return b;
}
void ChessBoard::moves(std::vector<Move>& out) const {
    out.clear();
    const int sign = white ? 1 : -1;
    int king = 0;
    for (int s = 0; s < 64; ++s) if (at[s] == King * sign) king = s;
    auto add = [&](int from, int to, int promo = 0) {
        const Move m{ (int8_t)from, (int8_t)to, (int8_t)promo };
        // Tried on the board itself: whoever would leave his king to be taken may not.
        const ChessBoard b = after(m);
        if (!b.hit(from == king ? to : king, !white)) out.push_back(m);
    };
    for (int s = 0; s < 64; ++s) {
        if (at[s] * sign <= 0) continue;
        const int f = s % 8, r = s / 8, k = kind(at[s]);
        if (k == Pawn) {
            const int up = s + 8 * sign, last = white ? 7 : 0;
            auto pawn = [&](int to) { if (to / 8 == last) for (int q : { Queen, Knight, Rook, Bishop }) add(s, to, q); else add(s, to); };
            if (!at[up]) {
                pawn(up);
                if (r == (white ? 1 : 6) && !at[up + 8 * sign]) add(s, up + 8 * sign);
            }
            for (int side : { -1, 1 }) if (on(f + side, 0) && (at[up + side] * sign < 0 || (up + side == ep && !at[up + side]))) pawn(up + side);
        } else if (k == Knight) {
            for (const auto& l : kLeap) if (on(f + l[0], r + l[1])) { const int to = s + l[0] + 8 * l[1]; if (at[to] * sign <= 0) add(s, to); }
        } else {
            for (int i = k == Bishop ? 4 : 0; i < (k == Rook ? 4 : 8); ++i)
                for (int x = f + kRay[i][0], y = r + kRay[i][1]; on(x, y); x += kRay[i][0], y += kRay[i][1]) {
                    const int to = y * 8 + x;
                    if (at[to] * sign > 0) break;
                    add(s, to);
                    if (at[to] || k == King) break;
                }
            if (k == King && s == (white ? 4 : 60) && (castle & (white ? 3 : 12)) && !hit(s, !white)) {
                if ((castle & (white ? 1 : 4)) && at[s + 3] == Rook * sign && !at[s + 1] && !at[s + 2] && !hit(s + 1, !white)) add(s, s + 2);
                if ((castle & (white ? 2 : 8)) && at[s - 4] == Rook * sign && !at[s - 1] && !at[s - 2] && !at[s - 3] && !hit(s - 1, !white)) add(s, s - 2);
            }
        }
    }
}
uint64_t ChessBoard::key() const {
    uint64_t k = white ? mindKey(1) : 0;
    for (int s = 0; s < 64; ++s) if (at[s]) k ^= mindKey((uint32_t)(100 + s * 16 + at[s] + 6));
    k ^= mindKey(2000u + castle);
    // The jumped square counts only when a pawn stands there to use it: else it is the same position.
    if (ep >= 0) for (int side : { -1, 1 }) { const int f = ep % 8 + side, s = ep + side - (white ? 8 : -8); if (on(f, 0) && at[s] == (white ? Pawn : -Pawn)) { k ^= mindKey(2100u + (uint32_t)ep); break; } }
    return k;
}
int ChessBoard::value() const {
    int men = 0;
    for (int8_t p : at) if (kind(p) > Pawn && kind(p) < King) men += kWorth[kind(p)];
    const bool late = men < 2800;
    int v = 0, bishops[2] = { 0, 0 }, pawns[2][8] = {};
    for (int s = 0; s < 64; ++s) {
        if (!at[s]) continue;
        const bool w = at[s] > 0;
        const int k = kind(at[s]), f = s % 8, r = w ? s / 8 : 7 - s / 8;
        v += (w ? 1 : -1) * (kWorth[k] + place(k, f, r, late));
        if (k == Bishop) ++bishops[w];
        if (k == Pawn) ++pawns[w][f];
    }
    for (int w = 0; w < 2; ++w) {
        int x = bishops[w] > 1 ? 30 : 0;
        for (int f = 0; f < 8; ++f) {
            if (pawns[w][f] > 1) x -= 14 * (pawns[w][f] - 1);
            if (pawns[w][f] && !(f > 0 && pawns[w][f - 1]) && !(f < 7 && pawns[w][f + 1])) x -= 12;
        }
        v += w ? x : -x;
    }
    // With nothing but a rook or a queen to mate with, the bare king is driven to the edge and the other comes near.
    if (late && std::abs(v) > 400) {
        int king[2] = { 0, 0 };
        for (int s = 0; s < 64; ++s) if (kind(at[s]) == King) king[at[s] > 0] = s;
        const int lost = king[v < 0], f = lost % 8, r = lost / 8, won = king[v > 0];
        const int push = 6 * (std::max(3 - f, f - 4) + std::max(3 - r, r - 4)) + 4 * (14 - std::abs(f - won % 8) - std::abs(r - won / 8));
        v += v > 0 ? push : -push;
    }
    return (white ? v : -v) + 8;
}
int ChessBoard::loud(const Move& m) const {
    int v = m.promo == Queen ? 900 : 0;
    if (at[m.to]) v += 10 * kWorth[kind(at[m.to])] - kWorth[kind(at[m.from])] / 10 + 1;
    else if (kind(at[m.from]) == Pawn && m.to == ep) v += 1000;
    return v;
}
bool ChessBoard::dead() const {
    if (half >= 100) return true;
    int minor = 0, colour = 0, bishops = 0;
    for (int s = 0; s < 64; ++s) {
        const int k = kind(at[s]);
        if (k == Pawn || k == Rook || k == Queen) return false;
        if (k == Knight || k == Bishop) ++minor;
        if (k == Bishop) { ++bishops; colour |= 1 << ((s % 8 + s / 8) & 1); }
    }
    return minor < 2 || (minor == bishops && colour != 3);
}
std::string ChessBoard::name(const Move& m) const {
    static const char letters[] = "  NBRQK";
    const int k = kind(at[m.from]);
    std::string s;
    std::vector<Move> l;
    if (k == King && std::abs(m.to - m.from) == 2) s = m.to > m.from ? "O-O" : "O-O-O";
    else {
        const bool takes = at[m.to] || (k == Pawn && m.to % 8 != m.from % 8);
        if (k == Pawn) { if (takes) s += (char)('a' + m.from % 8); }
        else {
            s += letters[k];
            // Another of the kind that could go there too: by the file, else by the rank, else by both.
            moves(l);
            bool two = false, file = false, rank = false;
            for (const Move& o : l) if (o.to == m.to && o.from != m.from && at[o.from] == at[m.from]) { two = true; file |= o.from % 8 == m.from % 8; rank |= o.from / 8 == m.from / 8; }
            if (two && (!file || rank)) s += (char)('a' + m.from % 8);
            if (two && file) s += (char)('1' + m.from / 8);
        }
        if (takes) s += 'x';
        s += square(m.to);
        if (m.promo) { s += '='; s += letters[m.promo]; }
    }
    const ChessBoard b = after(m);
    if (b.check()) { b.moves(l); s += l.empty() ? '#' : '+'; }
    return s;
}

// =================================== draughts ===================================
DraughtsBoard DraughtsBoard::start() {
    DraughtsBoard b;
    for (int s = 0; s < 64; ++s) if (((s % 8 + s / 8) & 1) == 0) b.at[s] = s / 8 < 3 ? (int8_t)Man : s / 8 > 4 ? (int8_t)-Man : (int8_t)0;
    return b;
}
void DraughtsBoard::jumps(int from, int s, Move& m, int8_t* b, std::vector<Move>& out) const {
    const int8_t p = at[from];
    const int sign = white ? 1 : -1, f = s % 8, r = s / 8;
    bool more = false;
    for (int up : { 1, -1 }) {
        if (kind(p) == Man && up != sign) continue;
        for (int side : { -1, 1 }) {
            if (!on(f + 2 * side, r + 2 * up)) continue;
            const int over = s + 8 * up + side, to = over + 8 * up + side;
            if (b[over] * sign >= 0 || (b[to] && to != from) || m.count >= 10) continue;
            more = true;
            const int8_t taken = b[over];
            b[over] = 0;
            m.way[m.count] = (int8_t)to; m.took[m.count] = (int8_t)over; ++m.count;
            // A man that reaches the far row is crowned there and stops.
            if (kind(p) == Man && to / 8 == (white ? 7 : 0)) { m.to = (int8_t)to; out.push_back(m); }
            else jumps(from, to, m, b, out);
            --m.count;
            m.way[m.count] = m.took[m.count] = 0;
            b[over] = taken;
        }
    }
    if (!more && m.count) { m.to = (int8_t)s; out.push_back(m); }
}
bool DraughtsBoard::restless() const {
    const int sign = white ? 1 : -1;
    for (int s = 0; s < 64; ++s) {
        if (at[s] * sign <= 0) continue;
        for (int up : { 1, -1 }) for (int side : { -1, 1 })
            if ((kind(at[s]) == King || up == sign) && on(s % 8 + 2 * side, s / 8 + 2 * up) && at[s + 8 * up + side] * sign < 0 && !at[s + 16 * up + 2 * side]) return true;
    }
    return false;
}
void DraughtsBoard::moves(std::vector<Move>& out) const {
    out.clear();
    const int sign = white ? 1 : -1;
    int8_t b[64];
    std::copy(at, at + 64, b);
    for (int s = 0; s < 64; ++s) if (at[s] * sign > 0) { Move m; m.from = (int8_t)s; b[s] = 0; jumps(s, s, m, b, out); b[s] = at[s]; }
    if (!out.empty()) return;                                      // what can be taken must be
    for (int s = 0; s < 64; ++s) {
        if (at[s] * sign <= 0) continue;
        for (int up : { 1, -1 }) for (int side : { -1, 1 })
            if ((kind(at[s]) == King || up == sign) && on(s % 8 + side, s / 8 + up) && !at[s + 8 * up + side]) { Move m; m.from = (int8_t)s; m.to = (int8_t)(s + 8 * up + side); out.push_back(m); }
    }
}
DraughtsBoard DraughtsBoard::after(const Move& m) const {
    DraughtsBoard b = *this;
    int8_t p = at[m.from];
    b.quiet = m.count || kind(p) == Man ? 0 : quiet + 1;
    b.at[m.from] = 0;
    for (int i = 0; i < m.count; ++i) b.at[m.took[i]] = 0;
    if (m.to / 8 == (white ? 7 : 0)) p = white ? (int8_t)King : (int8_t)-King;
    b.at[m.to] = p;
    b.white = !white;
    return b;
}
uint64_t DraughtsBoard::key() const {
    uint64_t k = white ? mindKey(3) : 0;
    for (int s = 0; s < 64; ++s) if (at[s]) k ^= mindKey((uint32_t)(4000 + s * 20 + at[s] + 8));
    return k;
}
int DraughtsBoard::value() const {
    int v = 0, men = 0;
    for (int s = 0; s < 64; ++s) {
        if (!at[s]) continue;
        const bool w = at[s] > 0;
        const int f = s % 8, r = w ? s / 8 : 7 - s / 8;
        ++men;
        int x;
        if (kind(at[s]) == King) x = 160 + (f > 0 && f < 7 && r > 0 && r < 7 ? 12 : 0);
        else x = 100 + 3 * r + (r == 0 ? 10 : 0) + (f > 1 && f < 6 && r > 2 && r < 5 ? 6 : 0) - (f == 0 || f == 7 ? 2 : 0);
        v += w ? x : -x;
    }
    // Whoever is ahead does well to swap men off.
    if (men) v += v * (24 - men) / 100;
    return white ? v : -v;
}
std::string DraughtsBoard::name(const Move& m) const {
    // The players' numbers: 1..32 along the dark squares from the side that moves first.
    auto number = [](int s) { return std::to_string((7 - s / 8) * 4 + (7 - s % 8) / 2 + 1); };
    std::string t = number(m.from);
    if (!m.count) return t + "-" + number(m.to);
    for (int i = 0; i < m.count; ++i) t += "x" + number(m.way[i]);
    return t;
}

const char* tableEndName(TableEnd e) {
    static const char* const n[] = { "", "checkmate", "no move left", "stalemate", "the same position three times", "too long without a change", "nothing left to win with", "agreed", "resigned" };
    return n[(int)e];
}
} // namespace pm
