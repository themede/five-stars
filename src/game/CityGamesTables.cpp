// CityGamesTables.cpp - the screens of chess and draughts.
#include "CityGamesDraw.h"

namespace pm {
using namespace gamedraw;
namespace {
// The men from the side, cut into slices. A second and a third cut where one will not do.
const Edge kPawn[] = { { .20f, -.10f, .10f }, { .25f, -.20f, .20f }, { .34f, -.24f, .24f }, { .43f, -.16f, .16f }, { .45f, -.28f, .28f }, { .50f, -.28f, .28f }, { .52f, -.13f, .13f }, { .72f, -.22f, .22f }, { .76f, -.40f, .40f }, { .88f, -.44f, .44f } };
const Edge kKnight[] = { { .09f, .02f, .10f }, { .17f, -.12f, .20f }, { .26f, -.26f, .32f }, { .36f, -.50f, .40f }, { .44f, -.52f, .43f }, { .49f, -.30f, .44f }, { .58f, -.16f, .44f }, { .72f, -.34f, .42f }, { .76f, -.46f, .46f }, { .88f, -.48f, .48f } };
const Edge kBishop[] = { { .08f, -.05f, .05f }, { .13f, -.07f, .07f }, { .16f, -.05f, .05f }, { .24f, -.18f, .18f }, { .34f, -.26f, .26f }, { .44f, -.20f, .20f }, { .46f, -.30f, .30f }, { .50f, -.30f, .30f }, { .52f, -.14f, .14f }, { .72f, -.22f, .22f }, { .76f, -.42f, .42f }, { .88f, -.46f, .46f } };
const Edge kRook[] = { { .24f, -.38f, .38f }, { .34f, -.38f, .38f }, { .38f, -.24f, .24f }, { .68f, -.28f, .28f }, { .74f, -.44f, .44f }, { .88f, -.48f, .48f } };
const Edge kQueen[] = { { .26f, -.42f, .42f }, { .40f, -.28f, .28f }, { .44f, -.34f, .34f }, { .48f, -.34f, .34f }, { .50f, -.18f, .18f }, { .72f, -.26f, .26f }, { .76f, -.46f, .46f }, { .88f, -.50f, .50f } };
const Edge kKing[] = { { .22f, -.18f, .18f }, { .26f, -.36f, .36f }, { .40f, -.24f, .24f }, { .44f, -.34f, .34f }, { .48f, -.34f, .34f }, { .50f, -.18f, .18f }, { .72f, -.26f, .26f }, { .76f, -.46f, .46f }, { .88f, -.50f, .50f } };
struct Cut { const Edge* e; int n; };
const Cut kCut[7] = { { nullptr, 0 }, { kPawn, 10 }, { kKnight, 10 }, { kBishop, 12 }, { kRook, 6 }, { kQueen, 8 }, { kKing, 9 } };
const UiColor kLightMan(.93f, .90f, .82f), kDarkMan(.13f, .11f, .11f), kLightSquare(.62f, .57f, .46f), kDarkSquare(.27f, .30f, .32f), kCrown(.96f, .72f, .26f);

void man(JobPen& p, int code, float cx, float top, float size) {
    const bool white = code > 0;
    const int k = code < 0 ? -code : code;
    const UiColor in = white ? kLightMan : kDarkMan, rim = white ? UiColor(.10f, .09f, .08f) : UiColor(.70f, .67f, .60f);
    const float g = std::max(1.0f, size * .022f);
    if (k >= 7) {
        const float r = .37f * size, cy = top + .5f * size;
        disc(p, cx, cy, r + g, rim);
        disc(p, cx, cy, r, in);
        ring(p, cx, cy, .72f * r, alpha(rim, .55f), g);
        if (k == 8) for (int i = -1; i < 2; ++i) { p.fill(cx + (float)i * .26f * r - .08f * r, cy - (i ? .34f : .46f) * r, .16f * r, .5f * r, kCrown); if (i > 0) p.fill(cx - .36f * r, cy + .10f * r, .72f * r, .22f * r, kCrown); }
        return;
    }
    auto extra = [&](float grow, const UiColor& c) {
        auto bit = [&](float x0, float y0, float x1, float y1) { p.fill(cx + x0 * .5f * size - grow, top + y0 * size - grow, (x1 - x0) * .5f * size + 2 * grow, (y1 - y0) * size + 2 * grow, c); };
        if (k == ChessBoard::Rook) for (float x : { -.38f, -.11f, .16f }) bit(x, .15f, x + .22f, .26f);
        if (k == ChessBoard::Queen) for (float x : { -.42f, -.17f, .07f, .32f }) bit(x, .13f, x + .10f, .28f);
        if (k == ChessBoard::King) { bit(-.05f, .05f, .05f, .24f); bit(-.14f, .10f, .14f, .15f); }
    };
    extra(g, rim);
    shape(p, cx, top, size, kCut[k].e, kCut[k].n, rim, g);
    extra(0, in);
    shape(p, cx, top, size, kCut[k].e, kCut[k].n, in);
    if (k == ChessBoard::Bishop) p.fill(cx + .02f * size, top + .27f * size, .05f * size, .12f * size, rim);
    if (k == ChessBoard::Knight) p.fill(cx - .06f * size, top + .27f * size, .05f * size, .05f * size, rim);
}
int from_(const ChessBoard::Move& m) { return m.from; }
int from_(const DraughtsBoard::Move& m) { return m.from; }
bool promotes(const ChessBoard::Move& m) { return m.promo != 0; }
bool promotes(const DraughtsBoard::Move&) { return false; }
int promo(const ChessBoard::Move& m) { return m.promo; }
int promo(const DraughtsBoard::Move&) { return 0; }
}

void CityGames::board(Page& g, const GamesInput& in) {
    if (m_game == CityGame::Chess) boardGame(g, in, chess); else boardGame(g, in, draughts);
}

template <class B> void CityGames::boardGame(Page& g, const GamesInput& in, TableGame<B>& t) {
    JobPen& p = g.p;
    const bool chess_ = std::is_same<B, ChessBoard>::value, flip = !t.playerWhite;
    const float edge = 1.3f * p.line, size = std::floor(std::min(g.h - edge, g.w * .58f) / 8), x0 = g.x + edge, y0 = g.y;
    auto spot = [&](int sq, float& x, float& y) { const int f = sq % 8, r = sq / 8; x = x0 + size * (float)(flip ? 7 - f : f); y = y0 + size * (float)(flip ? r : 7 - r); };
    // The keys' square, moved as it looks from this side.
    const DevUIInput& u = in.ui;
    if (m_promo < 0) {
        int f = m_cursor % 8, r = m_cursor / 8;
        const int s = flip ? -1 : 1;
        f = std::min(std::max(f + s * ((int)u.navRight - (int)u.navLeft), 0), 7);
        r = std::min(std::max(r + s * ((int)u.navUp - (int)u.navDown), 0), 7);
        if (u.navUp || u.navDown || u.navLeft || u.navRight) m_keys = true;
        m_cursor = r * 8 + f;
    }
    int press = -1;
    if (u.navActivate && m_promo < 0) { press = m_cursor; m_keys = true; }
    int over = -1;
    if (jobInside(u, x0, y0, 8 * size, 8 * size)) {
        const int f = std::min((int)((u.mouseX - x0) / size), 7), r = std::min((int)((u.mouseY - y0) / size), 7);
        over = (flip ? r : 7 - r) * 8 + (flip ? 7 - f : f);
        if (g.click && m_promo < 0) { press = over; m_cursor = over; m_keys = false; }
    }
    const bool mine = t.mine();
    if (press >= 0 && mine) {
        // A second press on a square where the picked man may go is the move; anything else picks anew.
        const typename B::Move* go = nullptr;
        for (const auto& m : t.legal) if (m_from >= 0 && from_(m) == m_from && m.to == press && !go) go = &m;
        if (go && promotes(*go)) { m_promo = press; m_row = 0; }
        else if (go) { const typename B::Move m = *go; t.play(m); m_from = -1; sound(GameSound::Piece); }
        else { m_from = -1; for (const auto& m : t.legal) if (from_(m) == press) m_from = press; }
    }
    if (!mine) m_from = m_promo = -1;

    p.fill(x0 - 3 * p.s, y0 - 3 * p.s, 8 * size + 6 * p.s, 8 * size + 6 * p.s, kTrough);
    for (int sq = 0; sq < 64; ++sq) {
        float x, y;
        spot(sq, x, y);
        const bool dark = ((sq % 8 + sq / 8) & 1) == 0;
        p.fill(x, y, size, size, dark ? kDarkSquare : kLightSquare);
        if (t.moved && (sq == from_(t.last) || sq == t.last.to)) p.fill(x, y, size, size, alpha(kGold, .28f));
        if (sq == m_from) p.fill(x, y, size, size, alpha(kWay, .45f));
        if (sq == over && mine) p.fill(x, y, size, size, alpha(kInk, .10f));
        if (t.board.at[sq]) man(p, t.board.at[sq], x + .5f * size, y, size);
        if (m_keys && sq == m_cursor) p.edge(x + 1, y + 1, size - 2, size - 2, kGold, 2 * p.s);
    }
    if (mine) {
        bool shown[64] = {};
        for (const auto& m : t.legal) {
            // Before a man is picked, those that can take are marked, for they must.
            const int sq = m_from < 0 ? from_(m) : m.to;
            if (m_from < 0 ? chess_ || !t.board.restless() : from_(m) != m_from) continue;
            if (shown[sq]) continue;
            shown[sq] = true;
            float x, y;
            spot(sq, x, y);
            if (m_from < 0) p.edge(x + 2, y + 2, size - 4, size - 4, alpha(kGood, .8f), 2 * p.s);
            else if (t.board.at[sq]) p.edge(x + 2, y + 2, size - 4, size - 4, kBad, 3 * p.s);
            else disc(p, x + .5f * size, y + .5f * size, .13f * size, alpha(kGood, .85f));
        }
    }
    if (chess_ && t.board.stuck() && t.end != TableEnd::Agreed) for (int sq = 0; sq < 64; ++sq) if (t.board.at[sq] == (t.board.white ? 6 : -6)) { float x, y; spot(sq, x, y); p.edge(x + 1, y + 1, size - 2, size - 2, kBad, 3 * p.s); }
    for (int i = 0; i < 8; ++i) {
        const int k = flip ? 7 - i : i;
        p.text(g.x, y0 + size * ((float)(7 - i) + .5f) - .5f * p.line, std::string(1, (char)('1' + k)), kFaint);
        p.middle(x0 + size * ((float)i + .5f), y0 + 8 * size + .2f * p.line, std::string(1, (char)('a' + k)), kFaint);
    }

    // The side: who sits there, whose move, what was played.
    const float sx = x0 + 8 * size + 28 * p.s, sw = std::min(g.x + g.w - sx, 44 * p.cell);
    float y = y0;
    static const char* const skill[3] = { "an easy opponent", "a fair opponent", "a strong opponent" };
    p.text(sx, y, p.fit(std::string("Against ") + skill[t.strength], sw), kDim);
    y += 1.6f * p.line;
    const bool over_ = t.end != TableEnd::None;
    const std::string head = over_ ? (t.winner > 0 ? "You win" : t.winner < 0 ? "You lose" : "A draw") : mine ? (chess_ && t.board.stuck() ? "Check. Your move" : "Your move") : "Thinking";
    p.text(sx, y, head, over_ ? (t.winner > 0 ? kGood : t.winner < 0 ? kBad : kGold) : mine ? kInk : kDim);
    if (over_) { y += 1.3f * p.line; p.text(sx, y, p.fit(tableEndName(t.end), sw), kDim); }
    else if (!mine) { const int n = 1 + (int)(m_clock * 2.5f) % 3; for (int i = 0; i < n; ++i) p.fill(sx + p.width(head) + p.cell * (1.0f + .8f * (float)i), y + .62f * p.line, .3f * p.cell, .3f * p.cell, kDim); }
    m_clock += 1 / 60.0f;
    y += 2.0f * p.line;
    const float buttons = 3 * 2.0f * p.line, bottom = g.y + g.h - buttons;
    if (m_promo >= 0) {
        // What the pawn becomes: four men to choose from, by mouse or by the arrows.
        p.text(sx, y, "The pawn becomes", kGold);
        y += 1.5f * p.line;
        static const int kinds[4] = { ChessBoard::Queen, ChessBoard::Rook, ChessBoard::Bishop, ChessBoard::Knight };
        if (u.navRight || u.navDown) m_row = (m_row + 1) & 3;
        if (u.navLeft || u.navUp) m_row = (m_row + 3) & 3;
        const float each = std::min(size, (sw - 18 * p.s) / 4);
        int chosen = u.navActivate && press < 0 ? kinds[m_row & 3] : 0;
        for (int i = 0; i < 4; ++i) {
            const float x = sx + (each + 6 * p.s) * (float)i;
            const bool here = jobInside(u, x, y, each, each);
            p.fill(x, y, each, each, here || (m_row & 3) == i ? kPicked : kDarkSquare);
            man(p, t.playerWhite ? kinds[i] : -kinds[i], x + .5f * each, y, each);
            if (here && g.click) chosen = kinds[i];
        }
        if (chosen) for (const auto& m : t.legal) if (from_(m) == m_from && m.to == m_promo && promo(m) == chosen) { const typename B::Move go = m; t.play(go); m_from = m_promo = -1; sound(GameSound::Piece); break; }
        y += each + p.line;
    }
    const int lines = std::max(0, (int)((bottom - y) / (1.2f * p.line)) - 1), moves = ((int)t.notes.size() + 1) / 2;
    if (lines > 0 && moves) {
        const float num = 4 * p.cell, col = .5f * (sw - num);
        for (int i = std::max(0, moves - lines); i < moves; ++i) {
            p.text(sx, y, std::to_string(i + 1), kFaint);
            for (int k = 0; k < 2; ++k) if ((size_t)(2 * i + k) < t.notes.size()) p.text(sx + num + col * (float)k, y, t.notes[(size_t)(2 * i + k)], 2 * i + k + 1 == (int)t.notes.size() ? kInk : kDim, col - p.cell);
            y += 1.2f * p.line;
        }
    }
    y = bottom + .2f * p.line;
    const bool early = t.past.size() < 40;
    if (g.button(sx, y, sw, early ? "Offer a draw (after move 20)" : "Offer a draw", false, mine && !early)) { if (!t.offerDraw()) { sound(GameSound::Blip); } }
    if (g.button(sx, y + 2 * p.line, sw, "Resign", false, !over_)) t.resign();
    if (g.button(sx, y + 4 * p.line, sw, "New game  R", over_) || in.again) { t.mind.stop(); menu = true; m_row = 0; }
    g.hint("Mouse, or arrows and Enter     Tab  rules     Esc  leave the table");
}
} // namespace pm
