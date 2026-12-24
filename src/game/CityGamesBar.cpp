// CityGamesBar.cpp - the screens of the Slip Tavern: darts, pool, the cabinet.
#include "CityGamesDraw.h"

namespace pm {
using namespace gamedraw;
using R = GameRecords;
namespace {
const UiColor kCloth(.055f, .32f, .22f), kClothEdge(.045f, .24f, .17f), kWoodRail(.30f, .17f, .09f), kHole(.015f, .015f, .02f);
const UiColor kPaint[9] = { { .93f, .91f, .85f }, { .93f, .72f, .12f }, { .16f, .30f, .74f }, { .82f, .16f, .12f }, { .42f, .20f, .58f }, { .93f, .45f, .10f }, { .10f, .50f, .24f }, { .50f, .12f, .12f }, { .08f, .08f, .09f } };
const UiColor kSiding[4] = { { .92f, .30f, .24f }, { .96f, .74f, .22f }, { .30f, .76f, .42f }, { .32f, .62f, .96f } };

void poolBallAt(JobPen& p, float x, float y, float r, int n, bool number) {
    disc(p, x, y, r + 1, UiColor(0, 0, 0, .35f));
    disc(p, x, y, r, n > 8 ? kPaint[0] : kPaint[n]);
    if (n > 8) {
        const int rows = std::max(3, (int)(1.1f * r));
        for (int i = 0; i < rows; ++i) { const float q = 1.1f * r * (((float)i + .5f) / (float)rows - .5f), a = std::sqrt(r * r - q * q); p.fill(x - a, y + q - .55f * r / (float)rows, 2 * a, 1.1f * r / (float)rows, kPaint[n - 8]); }
    }
    if (n && number && r > .75f * p.line) {
        disc(p, x, y, .62f * r, kPaint[0]);
        const std::string t = std::to_string(n);
        p.ui.textAt(x - .5f * p.width(t), y - .5f * p.line, std::wstring(t.begin(), t.end()).c_str(), UiColor(.05f, .05f, .06f));
    }
}
}

// ===================================== darts ====================================
void CityGames::dartsPage(Page& g, const GamesInput& in, float dt) {
    JobPen& p = g.p;
    const float r = .5f * std::min(g.h - .4f * p.line, g.w * .56f), cx = g.x + r, cy = g.y + r, scale = r / .225f;
    static const int order[20] = { 20, 1, 18, 4, 13, 6, 10, 15, 2, 17, 3, 19, 7, 16, 8, 11, 14, 9, 12, 5 };
    disc(p, cx, cy, r, UiColor(.07f, .065f, .06f));
    const UiColor dark(.10f, .095f, .09f), light(.80f, .74f, .58f), red(.72f, .13f, .11f), green(.07f, .44f, .24f);
    // Each bed by short bars across it: two to its width, and as many deep as keep the gaps shut.
    auto bed = [&](int i, float r0, float r1, int deep, const UiColor& c) {
        for (int k = 0; k < deep; ++k) {
            const float a = lerpf(r0, r1, ((float)k + .5f) / (float)deep) * scale, t = (r1 - r0) / (float)deep * scale * (deep > 1 ? 1.12f : 1.0f) + 1.5f;
            for (int j = 0; j < 2; ++j) {
                const float b = TWO_PI * ((float)i - .5f + .5f * (float)j) / 20, e = b + TWO_PI / 40 + (j ? 0.0f : .012f);
                p.stroke(cx + a * std::sin(b), cy - a * std::cos(b), cx + a * std::sin(e), cy - a * std::cos(e), c, t);
            }
        }
    };
    for (int i = 0; i < 20; ++i) {
        const bool d = (i & 1) == 0;
        bed(i, .0159f, .099f, 7, d ? dark : light);
        bed(i, .107f, .162f, 5, d ? dark : light);
        bed(i, .099f, .107f, 1, d ? red : green);
        bed(i, .162f, .170f, 1, d ? red : green);
        const float a = TWO_PI * (float)i / 20;
        p.middle(cx + .197f * scale * std::sin(a), cy - .197f * scale * std::cos(a) - .5f * p.line, std::to_string(order[i]), kInk);
    }
    disc(p, cx, cy, .0159f * scale, green);
    disc(p, cx, cy, .00635f * scale, red);
    for (const Vec3& q : darts.stuck) {
        const float x = cx + clampf(q.x, -.22f, .22f) * scale, y = cy - clampf(q.y, -.22f, .22f) * scale, l = .028f * scale;
        p.stroke(x, y, x + .5f * l, y + .8f * l, UiColor(.86f, .86f, .88f), std::max(2.0f, 2 * p.s));
        p.fill(x + .5f * l - 3 * p.s, y + .8f * l - 2 * p.s, 7 * p.s, 7 * p.s, kGold);
        disc(p, x, y, 2.5f * p.s, kInk);
    }
    // Where he points: the pointer when it moves, the arrows else.
    const DevUIInput& u = in.ui;
    if (u.mouseX != m_mx || u.mouseY != m_my) m_aim = clampLength(Vec3((u.mouseX - cx) / scale, (cy - u.mouseY) / scale, 0), .22f);
    const float go = (u.navFast ? .010f : .004f) + 0 * dt;
    m_aim += Vec3((float)((int)u.navRight - (int)u.navLeft), (float)((int)u.navUp - (int)u.navDown), 0) * go;
    m_aim = clampLength(m_aim, .22f);
    m_keys = u.navFast;
    if (darts.throwing()) {
        const Vec3 a = clampLength(darts.hand(), .222f);
        const float x = cx + a.x * scale, y = cy - a.y * scale, l = 9 * p.s;
        for (float k : { -1.0f, 1.0f }) { p.fill(x + (k > 0 ? 3 * p.s : -l), y - p.s, l - 3 * p.s, 2 * p.s, kWay); p.fill(x - p.s, y + (k > 0 ? 3 * p.s : -l), 2 * p.s, l - 3 * p.s, kWay); }
        if ((g.click && u.mouseX < cx + r) || u.navActivate) darts.release(&sounds);
    }
    // The slate.
    const float sx = cx + r + 32 * p.s, sw = std::min(g.x + g.w - sx, 46 * p.cell), half = .5f * (sw - 10 * p.s);
    float y = g.y;
    for (int i = 0; i < (darts.alone ? 1 : 2); ++i) {
        const float x = sx + (half + 10 * p.s) * (float)i;
        const bool now = darts.mine == (i == 0) && !darts.over;
        p.fill(x, y, half, 3.3f * p.line, now ? kPicked : kRow);
        if (now) p.fill(x, y, 3 * p.s, 3.3f * p.line, kGold);
        p.text(x + 12 * p.s, y + .4f * p.line, i ? "The house" : "You", kDim, half - 16 * p.s);
        p.text(x + 12 * p.s, y + 1.8f * p.line, std::to_string(darts.left[i]), kInk);
    }
    y += 4.0f * p.line;
    std::string t;
    for (const DartHit& h : darts.hits) t += (t.empty() ? "" : "  ") + h.name();
    p.text(sx, y, darts.mine || darts.over ? "This visit" : "Their visit", kDim);
    p.text(sx + 13 * p.cell, y, t, kInk, sw - 13 * p.cell);
    y += 1.4f * p.line;
    p.text(sx, y, "Scored", kDim);
    p.text(sx + 13 * p.cell, y, std::to_string(darts.visit), kInk);
    y += 1.4f * p.line;
    const std::string way = darts.over ? "" : DartsGame::way(darts.left[darts.mine ? 0 : 1], 3 - std::min((int)darts.stuck.size(), 2));
    p.text(sx, y, "Way out", kDim);
    p.text(sx + 13 * p.cell, y, way.empty() ? "-" : way, way.empty() ? kFaint : kGold, sw - 13 * p.cell);
    y += 1.6f * p.line;
    p.text(sx, y, "Breath", kDim);
    p.bar(sx + 13 * p.cell, y + .3f * p.line, sw - 13 * p.cell, .4f * p.line, darts.breath(), darts.breath() < .25f ? kBad : kWay);
    y += 1.8f * p.line;
    if (darts.said > 0) p.text(sx, y, darts.word, darts.winner < 0 || darts.word == "Bust" ? kBad : kGood, sw);
    y += 1.8f * p.line;
    const float bottom = g.y + g.h - 2.2f * p.line;
    const int room = (int)((bottom - y) / (1.2f * p.line)) - 1, n = (int)std::max(darts.visits[0].size(), darts.visits[1].size());
    for (int i = std::max(0, n - room); i < n && room > 0; ++i) {
        p.text(sx, y, std::to_string(i + 1), kFaint);
        for (int k = 0; k < 2; ++k) if ((size_t)i < darts.visits[k].size()) p.right(sx + (k ? 24 : 14) * p.cell, y, std::to_string(darts.visits[k][(size_t)i]), kDim);
        y += 1.2f * p.line;
    }
    if (g.button(sx, bottom, sw, "New game  R", darts.over) || in.again) { menu = true; m_row = 0; }
    g.hint("Point and click to throw     Shift  hold the breath     Tab  rules     Esc  leave");
}

// ===================================== pool =====================================
void CityGames::poolPage(Page& g, const GamesInput& in, float dt) {
    JobPen& p = g.p;
    using T = PoolTable;
    const float head = 3.4f * p.line, rail = .075f;
    const float scale = std::min(g.w / (2 * (T::kHalfX + rail)), (g.h - head - 2.2f * p.line) / (2 * (T::kHalfZ + rail)));
    const float cx = g.x + .5f * g.w, cy = g.y + head + (T::kHalfZ + rail) * scale;
    auto X = [&](float x) { return cx + x * scale; };
    auto Y = [&](float z) { return cy - z * scale; };
    const float r = T::kR * scale, hx = T::kHalfX * scale, hz = T::kHalfZ * scale, q = rail * scale;
    p.fill(cx - hx - q, cy - hz - q, 2 * (hx + q), 2 * (hz + q), kWoodRail);
    p.fill(cx - hx - .3f * q, cy - hz - .3f * q, 2 * hx + .6f * q, 2 * hz + .6f * q, kClothEdge);
    p.fill(cx - hx, cy - hz, 2 * hx, 2 * hz, kCloth);
    for (int i = 0; i < 6; ++i) disc(p, X(T::pocket(i).x), Y(T::pocket(i).z), (T::mouth(i) + .004f) * scale, kHole);
    p.fill(X(-.5f * T::kHalfX) - .5f, cy - hz, 1, 2 * hz, alpha(kInk, .12f));
    PoolGame& k = pool;
    const DevUIInput& u = in.ui;
    const Vec3 at((u.mouseX - cx) / scale, 0, (cy - u.mouseY) / scale);
    const bool mine = k.mine && k.turn != PoolGame::Turn::Over;
    const float step = 1.4f * dt;
    if (mine && k.turn == PoolGame::Turn::Aim) {
        m_side = clampf(m_side + step * (float)((int)u.navRight - (int)u.navLeft) * (u.navFast ? 3.0f : 6.0f), -1.0f, 1.0f);
        m_high = clampf(m_high + step * (float)((int)u.navUp - (int)u.navDown) * (u.navFast ? 3.0f : 6.0f), -1.0f, 1.0f);
        const Vec3 from = k.table.ball[0].pos;
        if (m_power <= 0 && lengthXZ(at - from) > .01f) k.shot.dir = normalizeSafe(at - from, k.shot.dir);
        k.shot.side = m_side; k.shot.high = m_high;
        if (!u.mouseDown) m_held = false;
        if (u.mouseDown && !m_held) m_power = std::min(1.0f, m_power + .65f * dt);
        else if (m_power > .03f) { k.shot.power = m_power; k.strike(k.shot, &sounds); m_power = m_side = m_high = 0; }
        else m_power = 0;
        // Where it would go: to the first ball, and how that one leaves.
        float run = 3, edge = 3;
        int hit = 0;
        const Vec3 d = k.shot.dir;
        for (int i = 1; i < 16; ++i) {
            if (!k.table.ball[i].in) continue;
            const Vec3 o = k.table.ball[i].pos - from;
            const float along = dot(o, d), off2 = dot(o, o) - along * along;
            if (along <= 0 || off2 >= sq(2 * T::kR)) continue;
            const float l = along - std::sqrt(sq(2 * T::kR) - off2);
            if (l < run) { run = l; hit = i; }
        }
        if (std::fabs(d.x) > 1e-4f) edge = std::min(edge, (signf(d.x) * (T::kHalfX - T::kR) - from.x) / d.x);
        if (std::fabs(d.z) > 1e-4f) edge = std::min(edge, (signf(d.z) * (T::kHalfZ - T::kR) - from.z) / d.z);
        edge = std::max(edge, 0.0f);
        if (edge < run) { run = edge; hit = 0; }
        const Vec3 end = from + d * run;
        if (k.turn == PoolGame::Turn::Aim) {
            p.stroke(X(from.x), Y(from.z), X(end.x), Y(end.z), alpha(kInk, .55f), std::max(1.0f, 1.5f * p.s));
            ring(p, X(end.x), Y(end.z), r, alpha(kInk, .7f), 1);
            if (hit) {
                const Vec3 n = normalizeSafe(k.table.ball[hit].pos - end, d), o = k.table.ball[hit].pos;
                p.stroke(X(o.x), Y(o.z), X(o.x + n.x * .16f), Y(o.z + n.z * .16f), k.legalFirst(hit, true) ? kGood : kBad, std::max(1.0f, 2 * p.s));
            }
        }
    }
    if (mine && k.turn == PoolGame::Turn::Place) {
        const bool ok = k.table.free(at);
        const Vec3 c(clampf(at.x, -T::kHalfX, T::kHalfX), 0, clampf(at.z, -T::kHalfZ, T::kHalfZ));
        ring(p, X(c.x), Y(c.z), r, ok ? kGood : kBad, 2 * p.s);
        if (g.click && ok && k.place(at)) { m_held = true; sound(GameSound::Piece); }
    }
    for (int i = 0; i < 16; ++i) if (k.table.ball[i].in) poolBallAt(p, X(k.table.ball[i].pos.x), Y(k.table.ball[i].pos.z), r, i, true);
    if (mine && k.turn == PoolGame::Turn::Aim) {
        // The cue, drawn back as the strength grows; kept on the table's picture.
        const Vec3 d = k.shot.dir, a = k.table.ball[0].pos - d * (T::kR + .012f + .20f * m_power);
        float l = .55f;
        if (std::fabs(d.x) > 1e-4f) l = std::min(l, std::max(0.0f, (a.x + signf(d.x) * (T::kHalfX + rail)) / d.x));
        if (std::fabs(d.z) > 1e-4f) l = std::min(l, std::max(0.0f, (a.z + signf(d.z) * (T::kHalfZ + rail)) / d.z));
        const Vec3 b = a - d * l;
        if (std::fabs(a.x) < T::kHalfX + rail && std::fabs(a.z) < T::kHalfZ + rail) p.stroke(X(a.x), Y(a.z), X(b.x), Y(b.z), UiColor(.80f, .62f, .38f), std::max(2.0f, .011f * scale));
    }

    // Over the table: both sides and what they still have to sink.
    const float half = .5f * (g.w - 12 * p.s);
    for (int i = 0; i < 2; ++i) {
        const float x = g.x + (half + 12 * p.s) * (float)i, y = g.y;
        const bool now = k.mine == (i == 0) && k.turn != PoolGame::Turn::Over;
        p.fill(x, y, half, 2.6f * p.line, now ? kPicked : kRow);
        if (now) p.fill(x, y, 3 * p.s, 2.6f * p.line, kGold);
        p.text(x + 12 * p.s, y + .8f * p.line, i ? "The house" : "You", kInk);
        const int group = k.groupOf(i == 0);
        float bx = x + 12 * p.s + 11 * p.cell;
        const float br = std::min(.5f * p.line, (half - 11 * p.cell - 24 * p.s) / 19);
        for (int b = 1; b < 16 && group; ++b) {
            const bool own = b == 8 ? k.leftOf(group) == 0 : (b < 8) == (group == 1);
            if (!own || !k.table.ball[b].in) continue;
            poolBallAt(p, bx + br, y + 1.3f * p.line, br, b, false);
            bx += 2.5f * br;
        }
        if (!group) p.text(bx, y + .8f * p.line, "any ball", kFaint, x + half - bx);
    }
    // Under it: strength, the tip on the ball, what has just been said.
    const float y = cy + hz + q + .5f * p.line, bw = std::min(26 * p.cell, .3f * g.w);
    p.text(g.x, y, "Strength", kDim);
    p.bar(g.x + 10 * p.cell, y + .25f * p.line, bw, .5f * p.line, m_power, m_power > .85f ? kBad : kGold);
    const float tx = g.x + 10 * p.cell + bw + 2.5f * p.cell, tr = .62f * p.line;
    disc(p, tx + tr, y + .5f * p.line, tr, kPaint[0]);
    disc(p, tx + tr + .62f * tr * m_side, y + .5f * p.line - .62f * tr * m_high, .22f * tr, kBad);
    const float wx = tx + 2 * tr + 2 * p.cell, bwid = 15 * p.cell, room = g.x + g.w - bwid - p.cell - wx;
    const std::string word = k.said > 0 || k.turn == PoolGame::Turn::Over ? k.word : k.turn == PoolGame::Turn::Place && k.mine ? "Cue ball in hand: put it down" : k.turn == PoolGame::Turn::Rolling ? "" : k.mine ? "Your shot" : "The house is looking at the table";
    p.text(wx, y, word, k.turn == PoolGame::Turn::Over ? (k.winner > 0 ? kGood : kBad) : kInk, room);
    if (g.button(g.x + g.w - bwid, y - .2f * p.line, bwid, "New game  R", k.turn == PoolGame::Turn::Over) || in.again) { menu = true; m_row = 0; }
    g.hint("Hold the button for strength, let go     Arrows  spin     Tab  rules     Esc  leave");
}

// ==================================== the cabinet ================================
void CityGames::arcadePage(Page& g, const GamesInput& in, float dt) {
    JobPen& p = g.p;
    const float scale = std::min((g.w - 24 * p.s) / 320, (g.h - 1.8f * p.line - 24 * p.s) / 200), x0 = g.x + .5f * (g.w - 320 * scale), y0 = g.y + 1.8f * p.line + 6 * p.s;
    const bool yard_ = cabinet == 0;
    const int before = yard_ ? yard.score : pigeon.score, lives = yard_ ? yard.lives : pigeon.lives;
    ArcadeKeys k{ in.ui.navUp, in.ui.navDown, in.ui.navLeft, in.ui.navRight, in.ui.navActivate || in.ui.mouseClicked };
    bool over = yard_ ? yard.over : pigeon.over;
    m_clock = std::min(m_clock + dt, .1f);
    for (; m_clock >= SwitchyardGame::kStep; m_clock -= SwitchyardGame::kStep) { if (yard_) yard.step(k); else pigeon.step(k); k = ArcadeKeys(); }
    // A key pressed on a frame too short for a step is not lost.
    if (k.up || k.down || k.left || k.right || k.fire) { if (yard_) yard.step(k); else pigeon.step(k); m_clock -= SwitchyardGame::kStep; }
    const int score = yard_ ? yard.score : pigeon.score;
    if (score > before + 1) sound(GameSound::Blip);
    if ((yard_ ? yard.lives : pigeon.lives) < lives) sound(GameSound::Snap);
    over = yard_ ? yard.over : pigeon.over;
    const R::Key key = yard_ ? R::Switchyard : R::PigeonPost;
    if (over && !m_kept) { m_kept = true; if (records.best(key, score)) { fresh = true; m_turn = 1; sound(GameSound::Win); } else m_turn = 0; }

    p.fill(x0 - 10 * p.s, y0 - 10 * p.s, 320 * scale + 20 * p.s, 200 * scale + 20 * p.s, UiColor(.22f, .10f, .26f));
    p.fill(x0, y0, 320 * scale, 200 * scale, yard_ ? UiColor(.055f, .065f, .085f) : UiColor(.10f, .11f, .24f));
    // Everything on the glass is cut at its edge.
    auto box = [&](float x, float y, float w, float h, const UiColor& c) {
        const float a = clampf(x, 0.0f, 320.0f), b = clampf(x + w, 0.0f, 320.0f), t = clampf(y, 0.0f, 200.0f), u = clampf(y + h, 0.0f, 200.0f);
        if (b > a && u > t) p.fill(x0 + a * scale, y0 + t * scale, (b - a) * scale, (u - t) * scale, c);
    };
    auto rail = [&](float xa, float ya, float xb, float yb, const UiColor& c, float t) { p.stroke(x0 + xa * scale, y0 + ya * scale, x0 + xb * scale, y0 + yb * scale, c, std::max(1.0f, t * scale)); };
    if (yard_) {
        // The tracks by the same way the wagons go, the thrown branch bright.
        auto track = [&](int leg, int to, const UiColor& c, float t) {
            SwitchyardGame::Wagon w;
            w.leg = leg; w.to = to;
            float xa, ya, xb, yb;
            SwitchyardGame::place(w, xa, ya);
            for (int i = 1; i <= 12; ++i) { w.at = (float)i / 12; SwitchyardGame::place(w, xb, yb); rail(xa, ya, xb, yb, c, t); xa = xb; ya = yb; }
        };
        const UiColor off(.20f, .22f, .27f), on(.62f, .66f, .72f);
        for (int pass = 0; pass < 2; ++pass) {
            const UiColor c = pass ? on : off;
            if (pass) track(0, 0, c, 2);
            for (int up = 0; up < 2; ++up) if ((yard.point[0] == (up == 1)) == (pass == 1)) track(1, up * 2, c, 2);
            for (int s = 0; s < 4; ++s) if ((yard.point[1 + s / 2] == ((s & 1) == 1)) == (pass == 1)) track(2, s, c, 2);
        }
        for (int s = 0; s < 4; ++s) {
            const float y = SwitchyardGame::row(s);
            box(300, y - 14, 14, 28, yard.flash[s] < 0 && std::fmod(-yard.flash[s], .2f) > .1f ? UiColor(.95f, .95f, .95f) : kSiding[s]);
            if (yard.flash[s] > 0) box(296, y - 17, 22, 34, alpha(kInk, .5f));
            box(294, y - 6, 4, 12, kDim);
        }
        const float px[3] = { 100, 190, 190 }, py[3] = { 100, 56, 144 };
        for (int i = 0; i < 3; ++i) {
            const bool lit = yard.chosen == i;
            box(px[i] - 7, py[i] - 7, 14, 14, lit ? kGold : UiColor(.34f, .37f, .43f));
            box(px[i] - 5, py[i] - 5, 10, 10, UiColor(.08f, .09f, .11f));
            box(px[i] - 3, py[i] + (yard.point[i] ? 0.0f : -4.0f), 6, 4, lit ? kInk : kDim);
        }
        for (const SwitchyardGame::Wagon& w : yard.wagon) {
            float x, y;
            SwitchyardGame::place(w, x, y);
            box(x - 9, y - 7, 18, 11, kSiding[w.colour]);
            box(x - 7, y - 5, 14, 3, UiColor(1, 1, 1, .35f));
            for (float q : { -6.0f, 3.0f }) box(x + q, y + 4, 4, 3, UiColor(.75f, .77f, .80f));
        }
    } else {
        const PigeonGame& b = pigeon;
        // Dusk in bands, a moon, a far row of roofs going by more slowly.
        for (int i = 0; i < 5; ++i) box(0, 60 + 28 * (float)i, 320, 28, UiColor(.12f + .07f * (float)i, .11f + .035f * (float)i, .26f + .012f * (float)i));
        disc(p, x0 + 262 * scale, y0 + 32 * scale, 11 * scale, UiColor(.92f, .90f, .78f));
        for (int i = 0; i < 14; ++i) { const float w = 26, x = (float)i * w - std::fmod(b.run * .25f, w), q = std::floor(b.run * .25f / w) + (float)i, hgt = 34 + 22 * std::fabs(std::sin(q * 12.9898f)); box(x, 186 - hgt, w - 2, hgt, UiColor(.15f, .13f, .25f)); }
        for (const PigeonGame::Roof& f : b.roof) {
            const float cxr = f.x + .5f * f.wide;
            box(f.x, f.top, f.wide, 200 - f.top, UiColor(.24f, .13f, .13f));
            box(f.x - 1, f.top, f.wide + 2, 3, UiColor(.42f, .26f, .22f));
            for (float wy = f.top + 14; wy < 190; wy += 14) for (float wx = f.x + 6; wx < f.x + f.wide - 8; wx += 11) box(wx, wy, 5, 7, UiColor(.13f, .10f, .14f));
            if (f.kind == 1) {
                box(cxr - 9, f.top - 34, 18, 19, UiColor(.34f, .23f, .16f));
                box(cxr - 6, f.top - 39, 12, 5, UiColor(.26f, .17f, .12f));
                for (float q : { -8.0f, 6.0f }) box(cxr + q, f.top - 15, 2, 15, UiColor(.26f, .17f, .12f));
            }
            if (f.kind == 2) {
                // A dormer: lit until its letter has come.
                box(cxr - 13, f.top - 4, 26, 18, UiColor(.36f, .22f, .20f));
                box(cxr - 10, f.top - 1, 20, 12, f.served ? UiColor(.20f, .45f, .28f) : UiColor(.98f, .82f, .36f));
                box(cxr - 1, f.top - 1, 2, 12, UiColor(.36f, .22f, .20f));
            }
        }
        for (const PigeonGame::Kite& t : b.kite) { for (int i = 0; i < 7; ++i) { const float a = 7 - 2.3f * std::fabs((float)i - 3); box(t.x - a, t.y - 8 + 2.3f * (float)i, 2 * a, 2.4f, i < 3 ? kSiding[0] : kSiding[1]); } for (int i = 0; i < 4; ++i) box(t.x + 1.5f * std::sin(t.phase + (float)i), t.y + 9 + 5 * (float)i, 1.5f, 4, kDim); }
        if (b.falling) { box(b.lx - 4, b.ly - 3, 8, 6, kInk); box(b.lx - 1, b.ly - 2, 2, 2, kSiding[0]); }
        if (b.hurt <= 0 || std::fmod(b.hurt, .2f) > .1f) {
            const float x = PigeonGame::kX, y = b.y;
            box(x - 7, y - 3, 13, 6, UiColor(.64f, .68f, .76f));
            box(x + 4, y - 6, 5, 5, UiColor(.44f, .50f, .62f));
            box(x + 9, y - 4, 3, 2, kGold);
            box(x - 11, y - 2, 4, 3, UiColor(.44f, .50f, .62f));
            box(x - 4, b.vy < -20 ? y + 1 : y - 9, 7, 8, UiColor(.80f, .83f, .90f));
            if (b.letters > 0 && !b.falling) box(x - 2, y + 4, 7, 4, kInk);
        }
    }
    // The line over the glass.
    p.text(x0, g.y, jobText("%s %d", yard_ ? "Score" : "Post", score), kInk);
    const std::string mid = yard_ ? jobText("Level %d", yard.level) : jobText("Letters %d", pigeon.letters);
    p.middle(x0 + 160 * scale, g.y, mid, kDim);
    p.right(x0 + 320 * scale, g.y, jobText("Best %d", records.value[key]), kGold);
    for (int i = 0; i < 3; ++i) box(6 + 9 * (float)i, 6, 6, 6, i < (yard_ ? yard.lives : pigeon.lives) ? kBad : kTrough);
    m_power = over ? m_power + dt : 0.0f;
    if (over) {
        const float bw = 34 * p.cell, bx = x0 + 160 * scale - .5f * bw, by = y0 + 100 * scale - 2.4f * p.line;
        p.fill(bx, by, bw, 4.8f * p.line, kBack);
        p.middle(bx + .5f * bw, by + .7f * p.line, m_turn > 0 ? "A new record" : yard_ ? "The shift is over" : "No more post today", m_turn > 0 ? kGood : kInk);
        if (g.button(bx + 2 * p.cell, by + 2.4f * p.line, bw - 4 * p.cell, "Another coin  R", true) || in.again || (in.ui.navActivate && m_power > .8f)) begin();
    }
    g.hint(yard_ ? "Arrows  pick the points     Enter  throw them     Esc  back" : "Enter  flap     Down  let the letter fall     Esc  back");
}
} // namespace pm
