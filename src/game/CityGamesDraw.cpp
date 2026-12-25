// CityGamesDraw.cpp - the page round a game, its rules, and the small panel in the street.
#include "CityGamesDraw.h"
#include <cstring>

namespace pm {
using namespace gamedraw;
using R = GameRecords;
namespace {
const char* const kSkill[3] = { "easy", "fair", "strong" };

const std::vector<std::string>& rulesOf(CityGame g, int cabinet) {
    static const std::vector<std::string> none, all[] = {
        {},
        { "Hold the left button to put strength into the throw and let go. The meter's gold notch is what this spot wants; the arrow over it says which way your aim is off.",
          "Two points from near, three from behind six metres and a quarter. Every basket in a row adds to the streak.", "R starts a round of one minute. Walk to the ball to pick it up, or wait and it comes back." },
        { "Strike the ball against the wall with the left button, looking where it should hit.", "It has to come back over the ground in front of the wall, and may bounce once before you strike it again.",
          "The lower on the wall, the more it counts: one, two, and three for a killer right over the ground." },
        { "Hold the left button and let go to cast: the longer, the further.", "Leave the float alone when it only trembles. When it goes under, press at once.",
          "Then hold to reel in. While the fish runs, ease off before the line parts; while it rests, take in, and never let the line hang slack.", "What bites depends on the hour and on the weather." },
        { "Click a man and then where he goes, or use the arrows and Enter.", "Castling: move the king two squares. A pawn that has just gone two squares may be taken as if it had gone one.",
          "Drawn by stalemate, by the same position three times, by fifty moves with nothing taken and no pawn moved, or when nobody has enough left to mate.", "After twenty moves you may offer a draw; it is taken by one who is no better off." },
        { "Men go forward along the dark squares, one at a time; black begins.", "What can be taken must be taken, and a man goes on jumping while he can. You may choose which way.",
          "A man who reaches the far side is crowned and goes both ways. Who cannot move has lost." },
        { "From 501 down to nothing, three darts a visit. The last one must be a double, or the bull.", "Fall below two, or miss the double at the end, and the visit does not count.",
          "Point and click. Shift holds the breath and steadies the hand, but not for long." },
        { "One of you has the solids, 1 to 7, the other the stripes, 9 to 15; the first ball down after the break decides. Clear yours, then sink the black.",
          "Point where the cue ball should go. Hold the button for strength, let go to play; the arrows move the tip on the ball for spin.",
          "A foul gives the other the cue ball in hand: it goes down, the wrong ball is hit first, or nothing touches a cushion or drops." },
        { "SWITCHYARD: send each wagon to the siding of its colour. Left picks the first points, up and down the other two, Enter throws them. Three in the buffers and the shift is over.",
          "PIGEON POST: Enter flaps. Down lets the letter fall: into a lit window it brings two more. Mind the roofs, the water towers and the kites." } };
    (void)cabinet;
    return (int)g > 0 && g < CityGame::Count ? all[(int)g] : none;
}
}

void CityGames::frame(DevUI& ui, const GamesInput& in, float w, float h, float top, float dt) {
    if (m_game == CityGame::None) return;
    JobPen p(ui, w, h, trace);
    if (in.rules) rules = !rules;
    if (!screen()) {
        if (in.back) { if (rules) rules = false; else { stop(); return; } }
        if (in.again && m_game == CityGame::Basketball && hoop.left <= 0) hoop.startRound();
        street(p, top, in);
        return;
    }
    if (in.back) {
        if (rules) rules = false;
        else if (menu || m_game != CityGame::Arcade) { stop(); return; }
        else menu = true;
    }
    const float s = p.s, bar = 1.9f * p.line, pad = 24 * s;
    p.fill(0, 0, w, h, kBack);
    p.fill(0, 0, w, bar, kBar);
    p.fill(0, h - bar, w, bar, kBar);
    p.text(pad, .45f * p.line, cityGameName(m_game), kInk);
    static const char* const where_[] = { "", "", "", "", "Hamilton Green, the stone tables", "Hamilton Green, the stone tables", "The Slip Tavern, Pier 19", "The Slip Tavern, Pier 19", "The Slip Tavern, Pier 19" };
    if (w - 2 * pad > p.width(where_[(int)m_game]) + 16 * p.cell) p.right(w - pad, .45f * p.line, where_[(int)m_game], kDim);
    Page page{ p, in, pad, bar + .8f * p.line, w - 2 * pad, h - 2 * bar - 1.6f * p.line, in.ui.mouseClicked };
    if (rules) rulesPage(page);
    else if (menu) menuPage(page, in);
    else switch (m_game) {
    case CityGame::Chess:
    case CityGame::Draughts: board(page, in); break;
    case CityGame::Darts:    dartsPage(page, in, dt); break;
    case CityGame::Pool:     poolPage(page, in, dt); break;
    default:                 arcadePage(page, in, dt); break;
    }
    m_mx = in.ui.mouseX; m_my = in.ui.mouseY;
}

void CityGames::rulesPage(Page& g) {
    JobPen& p = g.p;
    const float wide = std::min(g.w, 86 * p.cell), x = g.x + .5f * (g.w - wide);
    float y = g.y + .06f * g.h;
    p.text(x, y, "How it is played", kGold);
    y += 2 * p.line;
    for (const std::string& t : rulesOf(m_game, cabinet)) {
        const int room = (int)((g.y + g.h - y) / (1.15f * p.line));
        if (room < 1) break;
        y += p.block(x, y, wide, room, t, kInk) + .7f * p.line;
    }
    g.hint("Tab or Esc  back to the game");
}

void CityGames::menuPage(Page& g, const GamesInput& in) {
    JobPen& p = g.p;
    const int* v = records.value;
    struct Row { std::string name; std::vector<std::string> pick; int* value; };
    std::vector<Row> rows;
    const std::vector<std::string> skills = { "Easy", "Fair", "Strong" };
    switch (m_game) {
    case CityGame::Chess:    rows = { { "Opponent", skills, &strength }, { "You play", { "White", "Black" }, &side } }; break;
    case CityGame::Draughts: rows = { { "Opponent", skills, &strength }, { "You play", { "Black", "White" }, &side } }; break;
    case CityGame::Darts:    rows = { { "Against", { "The house", "Nobody" }, &side }, { "Who is", skills, &strength } }; break;
    case CityGame::Pool:     rows = { { "Opponent", skills, &strength }, { "The break", { "Yours", "Theirs" }, &side } }; break;
    default:                 rows = { { "Game", { "Switchyard", "Pigeon Post" }, &cabinet } }; break;
    }
    const int n = (int)rows.size();
    if (in.ui.navDown) m_row = std::min(m_row + 1, n);
    if (in.ui.navUp) m_row = std::max(m_row - 1, 0);
    const float gap = 28 * p.s, left = std::min(.52f * (g.w - gap), 60 * p.cell), x = g.x, wide = left;
    float y = g.y + .4f * p.line;
    const float label = 11 * p.cell;
    for (int i = 0; i < n; ++i) {
        Row& r = rows[(size_t)i];
        const int m = (int)r.pick.size();
        if (m_row == i && in.ui.navRight) *r.value = (*r.value + 1) % m;
        if (m_row == i && in.ui.navLeft) *r.value = (*r.value + m - 1) % m;
        p.text(x, y + .35f * p.line, r.name, m_row == i ? kInk : kDim);
        const float each = (wide - label - 6 * p.s * (float)(m - 1)) / (float)m;
        for (int k = 0; k < m; ++k) if (g.button(x + label + (each + 6 * p.s) * (float)k, y, each, r.pick[(size_t)k], *r.value == k)) { *r.value = k; m_row = i; }
        y += 2.1f * p.line;
    }
    y += .5f * p.line;
    const bool go = g.button(x, y, wide, m_game == CityGame::Arcade ? "Insert a coin" : "Begin", m_row == n) || in.ui.navActivate;
    y += 2.6f * p.line;
    for (const std::string& t : rulesOf(m_game, cabinet)) {
        const int room = (int)((g.y + g.h - y) / (1.15f * p.line));
        if (room < 2) break;
        y += p.block(x, y, wide, std::min(room, 6), t, kDim) + .5f * p.line;
    }
    // The book, at the right.
    std::vector<std::pair<std::string, std::string>> book;
    auto put = [&](const char* k, const std::string& t) { book.push_back({ k, t }); };
    auto num = [](int q) { return q ? std::to_string(q) : std::string("-"); };
    if (m_game == CityGame::Chess || m_game == CityGame::Draughts) {
        const int a = m_game == CityGame::Chess ? R::ChessWon0 : R::DraughtsWon0;
        for (int i = 0; i < 3; ++i) put(i == 0 ? "Won, easy" : i == 1 ? "Won, fair" : "Won, strong", num(v[a + i]));
        put("Drawn", num(v[a + 3]));
        put("Lost", num(v[a + 4]));
    } else if (m_game == CityGame::Darts) {
        put("Won", num(v[R::DartsWon])); put("Lost", num(v[R::DartsLost])); put("Best visit", num(v[R::DartsVisit])); put("Highest checkout", num(v[R::DartsCheckout]));
        put("Fewest darts", num(v[R::DartsFewest])); put("One hundred and eighties", num(v[R::DartsTons]));
    } else if (m_game == CityGame::Pool) { put("Won", num(v[R::PoolWon])); put("Lost", num(v[R::PoolLost])); put("Longest run", num(v[R::PoolRun])); }
    else { put("Switchyard", num(v[R::Switchyard])); put("Pigeon Post", num(v[R::PigeonPost])); }
    const float bx = g.x + left + gap, bw = std::min(g.w - left - gap, 44 * p.cell);
    y = g.y + .4f * p.line;
    p.fill(bx, y, bw, (1.6f * (float)book.size() + 2.6f) * p.line, kPlate);
    p.text(bx + 12 * p.s, y + .5f * p.line, "Your records", kGold);
    y += 2.1f * p.line;
    for (const auto& b : book) {
        p.text(bx + 12 * p.s, y, b.first, kDim, bw - 24 * p.s - p.width(b.second) - p.cell);
        p.right(bx + bw - 12 * p.s, y, b.second, kInk);
        y += 1.6f * p.line;
    }
    g.hint("Arrows and Enter, or the mouse     Esc  leave");
    if (go) begin();
}

// ================================== in the street ================================
void CityGames::street(JobPen& p, float top, const GamesInput&) {
    const float s = p.s, wide = std::min(38 * p.cell + 24 * s, .42f * p.w), x = p.w - wide - 16 * s, in_ = wide - 24 * s;
    std::vector<std::pair<std::string, std::string>> row;
    std::string word, hint;
    float said = 0;
    UiColor tone = kGood;
    // The meter under the crosshair: a trough, how far, a notch where it should be.
    const float mw = std::min(24 * p.cell, .3f * p.w), mx = .5f * (p.w - mw), my = .64f * p.h, mh = std::max(8.0f, .5f * p.line);
    auto meter = [&](float share, const UiColor& c) { p.fill(mx - 2 * s, my - 2 * s, mw + 4 * s, mh + 4 * s, kPlate); p.bar(mx, my, mw, mh, share, c); };
    if (m_game == CityGame::Basketball) {
        row = { { "Streak", std::to_string(hoop.streak) }, { "Best streak", std::to_string(records.value[R::HoopStreak]) } };
        row.push_back({ "Thrown / in", std::to_string(hoop.thrown) + " / " + std::to_string(hoop.made) });
        if (hoop.left > 0) { row.push_back({ "Round", jobText("%d s", (int)std::ceil(hoop.left)) }); row.push_back({ "Points", std::to_string(hoop.round) }); }
        else row.push_back({ "Best round", std::to_string(records.value[R::HoopRound]) });
        word = hoop.word; said = hoop.said;
        if (hoop.streak == 0 && hoop.said > 0 && std::strcmp(hoop.word, "Streak over") == 0) tone = kBad;
        hint = hoop.left > 0 ? "Esc leave   Tab rules" : "R one-minute round   Esc leave   Tab rules";
        if (hoop.hold == HoopGame::Hold::Hand) {
            const float n = hoop.notch(), off = std::fabs(hoop.power - n);
            meter(hoop.power, off < .022f ? kGood : hoop.power > n ? kBad : kWay);
            p.fill(mx + mw * clampf(n - .022f, 0.0f, .96f), my - 3 * s, std::max(3.0f, .044f * mw), 3 * s, kGold);
            p.fill(mx + mw * clampf(n - .022f, 0.0f, .96f), my + mh, std::max(3.0f, .044f * mw), 3 * s, kGold);
            // Which way to turn: the mark slides off the middle as the aim does.
            const float a = clampf(hoop.onLine() / .35f, -1.0f, 1.0f), ax = mx + .5f * mw * (1 + a);
            p.fill(mx + .5f * mw - s, my - 13 * s, 2 * s, 7 * s, kDim);
            p.fill(clampf(ax - 4 * s, mx, mx + mw - 8 * s), my - 12 * s, 8 * s, 5 * s, std::fabs(hoop.onLine()) < .10f ? kGood : kGold);
            p.middle(.5f * p.w, my + mh + .5f * p.line, jobText("%d points from here", hoop.shotWorth()), kDim);
        }
    } else if (m_game == CityGame::Handball) {
        row = { { "Rally", std::to_string(wall.rally) }, { "Points", std::to_string(wall.score) }, { "Best rally", std::to_string(records.value[R::WallRally]) }, { "Best points", std::to_string(records.value[R::WallScore]) } };
        word = wall.word; said = wall.said;
        if (wall.hold == HandballGame::Hold::Dead) tone = kBad;
        hint = "Left button strikes   Esc leave   Tab rules";
        if (wall.reach) { const float r = 9 * s; p.edge(.5f * p.w - r, .5f * p.h - r, 2 * r, 2 * r, wall.bounces ? kBad : kGood, 2); }
    } else {
        using S = FishGame::State;
        row = { { "Caught", std::to_string(records.value[R::FishCaught]) }, { "Kinds", jobText("%d of %d", records.kinds(), kFish) }, { "Heaviest", jobText("%.1f kg", records.value[R::FishHeaviest] * .001) } };
        word = rod.word; said = rod.said;
        if (rod.state == S::Lost) tone = kBad;
        static const char* const tell[] = { "Hold and let go to cast", "Let go to cast", "", "Wait for it to go under", "Now!", "Hold to reel, ease off when it runs", "Press to cast again", "" };
        hint = "Esc leave   Tab rules";
        const std::string t = tell[(int)rod.state];
        if (!t.empty()) p.middle(.5f * p.w, my + mh + .5f * p.line, t, rod.state == S::Bite ? kGold : kInk);
        if (rod.state == S::Charging) meter(rod.power, kWay);
        if (rod.state == S::Fight) {
            meter(rod.tension / 1.2f, rod.tension > 1 ? kBad : rod.tension > .8f ? kGold : kGood);
            p.fill(mx + mw / 1.2f, my - 3 * s, 2 * s, mh + 6 * s, kBad);
            p.middle(.5f * p.w, my - 1.5f * p.line, jobText("%.0f m of line%s", rod.line, rod.slack > .35f ? ", slack!" : rod.running ? ", it runs" : ""), rod.slack > .35f ? kBad : kDim);
        }
        if (rod.state == S::Landed && rod.fish >= 0) {
            const FishKind& k = fishKind(rod.fish);
            const float cw = std::max(std::min(46 * p.cell, 2 * (x - .5f * p.w) - 2 * p.cell), 24 * p.cell), cx = .5f * (p.w - cw), cy = .25f * p.h;
            const std::vector<std::string> note = p.wrap(k.note, cw - 28 * s, 4);
            p.fill(cx, cy, cw, (4.3f + 1.15f * (float)note.size()) * p.line, kBack);
            p.middle(.5f * p.w, cy + .7f * p.line, p.fit(k.name, cw - 28 * s), kGold);
            std::string weight = rod.kilos < 1 ? jobText("%d grams", (int)(rod.kilos * 1000)) : jobText("%.2f kg", rod.kilos);
            const std::string first = ", the first of its kind";
            if (records.fish[rod.fish].count < 2 && p.width(weight + first) < cw - 20 * s) weight += first;
            p.middle(.5f * p.w, cy + 2.1f * p.line, weight, kInk);
            for (size_t i = 0; i < note.size(); ++i) p.middle(.5f * p.w, cy + (3.6f + 1.15f * (float)i) * p.line, note[i], kDim);
        }
    }
    if (said > 0 && !word.empty()) p.middle(.5f * p.w, my - 3.2f * p.line, word, tone);
    // The panel at the right, under whatever is there already.
    const std::vector<std::string> foot = p.wrap(hint, in_, 3);
    const float high = (2.0f + 1.3f * (float)row.size() + 1.15f * (float)foot.size() + .6f) * p.line;
    float y = top;
    p.fill(x, y, wide, high, kPlate);
    p.fill(x, y, 3 * s, high, kGold);
    p.text(x + 12 * s, y + .4f * p.line, cityGameName(m_game), kInk);
    y += 1.9f * p.line;
    for (const auto& r : row) { p.text(x + 12 * s, y, r.first, kDim); p.right(x + wide - 12 * s, y, r.second, kInk); y += 1.3f * p.line; }
    y += .1f * p.line;
    for (const std::string& t : foot) { p.text(x + 12 * s, y, t, kFaint); y += 1.15f * p.line; }
    if (!rules) return;
    y = top + high + 8 * s;
    float need = .9f * p.line;
    std::vector<std::vector<std::string>> text;
    for (const std::string& t : rulesOf(m_game, 0)) { text.push_back(p.wrap(t, in_, 9)); need += (1.15f * (float)text.back().size() + .4f) * p.line; }
    const float room = p.h - 140 - y;                             // clear of the speed at the lower right
    p.fill(x, y, wide, std::min(need, room), kPlate);
    y += .5f * p.line;
    for (const auto& block : text) {
        for (const std::string& t : block) { if (y + 1.5f * p.line > p.h - 140) return; p.text(x + 12 * s, y, t, kInk); y += 1.15f * p.line; }
        y += .4f * p.line;
    }
}
} // namespace pm
