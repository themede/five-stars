// =============================================================================
//  city_games.cpp - what there is to play in New York.
//
//  Chess and draughts by counting positions; every ball by its energy and by never
//  being where it cannot be; the house at every strength; fish, darts, the cabinet
//  played blind; the book of records torn up and put together again; every screen at
//  six sizes of window and three of letters. `city_games.exe look` writes pictures to
//  build_ny/play.
//
//  Build (build_ny\t.bat, all on one line, with /I%VULKAN_SDK%\Include):
//    t.bat city_games.cpp and every src\game\CityGames*.cpp, src\world\StandTops.cpp src\world\Water.cpp
//      src\render\DevUI.cpp src\render\ShaderUtil.cpp src\gpu\Gfx.cpp src\gpu\Vk.cpp user32.lib gdi32.lib
// =============================================================================
#include "../src/game/CityGames.h"
#include "../src/world/NyPark.h"
#include "../src/world/StandTops.h"
#include "../src/world/Water.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
using namespace pm;

static int g_failed = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-74s %.6g\n", ok ? "ok  " : "FAIL", what, got);
    g_failed += !ok;
}
static uint32_t g_rng = 12345;
static float rnd() { g_rng = g_rng * 1664525u + 1013904223u; return (float)((g_rng >> 8) & 0xFFFF) / 65535.0f; }
static bool g_look = false;
static std::vector<JobMark> g_marks;

// ================================ chess, draughts ================================
static void boards() {
    std::printf("[chess]\n");
    const ChessBoard s = ChessBoard::start();
    auto count = [](const ChessBoard& p, int deep, uint64_t want, const char* what) { const uint64_t n = mindPerft(p, deep); check(n == want, what, (double)n); };
    count(s, 4, 197281, "positions four moves from the start");
    ChessBoard b;
    b.fen("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1"); count(b, 4, 4085603, "Kiwipete, four");
    b.fen("8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1"); count(b, 5, 674624, "the third test position, five");
    b.fen("r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1"); count(b, 3, 9467, "the fourth, with promotions, three");
    // Told apart by the way they are written, which finds a wrong name too.
    auto play = [](ChessBoard& p, const char* name) { std::vector<ChessBoard::Move> l; p.moves(l); for (const auto& m : l) if (p.name(m) == name) { p = p.after(m); return true; } return false; };
    b = s;
    bool all = true;
    for (const char* m : { "e4", "e5", "Nf3", "Nc6", "Bc4", "Nf6", "O-O", "Nxe4", "Re1", "d5", "Bxd5", "Qxd5", "Nc3" }) all = all && play(b, m);
    check(all, "a game by its written moves, castling in it", b.full);
    b.fen("8/P6k/8/8/8/8/7K/8 w - - 0 1");
    check(play(b, "a8=N") && b.at[56] == ChessBoard::Knight, "a pawn becomes a knight", b.at[56]);
    TableGame<ChessBoard> g;
    auto drive = [&](const char* fen, std::initializer_list<const char*> moves) {
        g.begin(true, 0, 1);
        g.board.fen(fen); g.past.assign(1, g.board.key()); g.board.moves(g.legal);
        for (const char* m : moves) for (const auto& l : std::vector<ChessBoard::Move>(g.legal)) if (g.board.name(l) == m) { g.play(l); break; }
        return g.end;
    };
    check(drive("rnbqkbnr/pppp1ppp/8/4p3/6P1/5P2/PPPPP2P/RNBQKBNR b KQkq - 0 2", { "Qh4#" }) == TableEnd::Mate && g.winner < 0, "mate", (int)g.end);
    check(drive("7k/8/5KQ1/8/8/8/8/8 w - - 0 1", { "Qf7" }) == TableEnd::Stalemate, "stalemate", (int)g.end);
    check(drive("7k/8/8/8/8/8/6pK/8 w - - 0 1", { "Kxg2" }) == TableEnd::Material, "nothing left to win with", (int)g.end);
    check(drive("7k/8/8/8/8/8/R7/K7 w - - 99 80", { "Ra3" }) == TableEnd::Quiet, "fifty moves", (int)g.end);
    check(drive("7k/8/8/8/8/8/R7/K7 w - - 0 1", { "Rb2", "Kg8", "Ra2", "Kh8", "Rb2", "Kg8", "Ra2", "Kh8" }) == TableEnd::Threefold, "the same three times", (int)g.end);
    GameMind<ChessBoard> mind;
    b.fen("6k1/5ppp/8/8/8/8/5PPP/3R2K1 w - - 0 1");
    check(b.name(mind.find(b, {}, { 4, 60000, 0 }, 1)) == "Rd8#", "finds a mate in one", 1);
    b.fen("r1bqkb1r/pppp1ppp/2n2n2/4p2Q/2B1P3/8/PPPP1PPP/RNB1K1NR w KQkq - 0 1");
    check(b.name(mind.find(b, {}, { 5, 60000, 12 }, 1)) == "Qxf7#", "and the scholar's", 1);
    b.fen("4k3/8/8/3q4/8/4N3/8/4K3 w - - 0 1");
    check(b.name(mind.find(b, {}, { 5, 60000, 0 }, 1)) == "Nxd5", "takes a queen left standing", 1);
    // Played against each other: the stronger does better. All the way to the end, or for eighty moves.
    auto match = [](int a, int c, uint32_t seed) {
        static const GameMind<ChessBoard>::Skill skill[3] = { { 2, 4000, 60 }, { 5, 12000, 12 }, { 12, 45000, 0 } };
        GameMind<ChessBoard> m;
        ChessBoard p = ChessBoard::start();
        std::vector<uint64_t> past{ p.key() };
        std::vector<ChessBoard::Move> l;
        for (int i = 0; i < 90; ++i) {
            p.moves(l);
            if (l.empty()) return p.check() ? (p.white ? -1 : 1) : 0;
            if (p.dead()) return 0;
            const auto mv = m.find(p, past, skill[p.white ? a : c], seed + (uint32_t)i);
            if (std::find(l.begin(), l.end(), mv) == l.end()) { std::printf("      an illegal move\n"); ++g_failed; return 0; }
            p = p.after(mv);
            past.push_back(p.key());
        }
        const int v = p.white ? p.value() : -p.value();
        return v > 250 ? 1 : v < -250 ? -1 : 0;
    };
    const int won = match(1, 0, 5) - match(0, 1, 6) + match(2, 0, 7) - match(0, 2, 8);
    check(won >= 3, "the stronger beats the weaker, of four", won);

    std::printf("[draughts]\n");
    const DraughtsBoard d = DraughtsBoard::start();
    check(mindPerft(d, 7) == 179740, "positions seven moves from the start", (double)mindPerft(d, 7));
    check(mindPerft(d, 8) == 845931, "and eight", (double)mindPerft(d, 8));
    TableGame<DraughtsBoard> h;
    int ends = 0, longest = 0;
    for (int i = 0; i < 60; ++i) {
        h.begin(false, 0, (uint32_t)i);
        while (h.end == TableEnd::None && h.notes.size() < 400) h.play(h.legal[(size_t)(rnd() * .999f * (float)h.legal.size())]);
        ends += h.end != TableEnd::None;
        longest = std::max(longest, (int)h.notes.size());
    }
    check(ends == 60, "sixty games at random all come to an end", longest);
    // The house itself, on its thread: a move comes, and leaving in the middle is safe.
    TableGame<ChessBoard> t;
    t.begin(false, 1, 9);
    int frames = 0;
    for (; frames < 4000 && !t.update(1 / 60.0f); ++frames) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    check(t.notes.size() == 1 && t.mine(), "the house moves by itself", frames);
    t.begin(false, 2, 9);
    t.update(1 / 60.0f);
    const auto t0 = std::chrono::steady_clock::now();
    t.mind.stop();
    const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    check(took < .3, "and stops at once when the player leaves", took);
}

// ===================================== balls =====================================
static Hoop someHoop() {
    std::vector<NewYork::Solid> s;
    for (float x : { -11.0f, 11.0f }) { NewYork::Solid p{}; p.center = Vec3(-126 + x, 1.4f, 462); p.half = Vec3(.10f, 1.4f, .10f); s.push_back(p); }
    for (float x : { -9.0f, 9.0f }) { NewYork::Solid p{}; p.center = Vec3(300 + x, 1.45f, 40); p.half = Vec3(.08f, 1.45f, .08f); s.push_back(p); }
    const std::vector<Hoop> h = Hoop::find(s);
    check(h.size() == 4, "hoops found by their poles", (double)h.size());
    return h[0];
}
static void balls() {
    std::printf("[basketball]\n");
    const Hoop hoop = someHoop();
    check(std::fabs(hoop.ring.x - (-137 + 1.85f)) < .01f && hoop.out.x > .9f, "the ring where it is drawn", hoop.ring.x);
    int in = 0, near_ = 0, wild = 0, thrown = 0;
    float closest = 1;
    int bad = 0;
    double worst = -1;
    for (int i = 0; i < 600; ++i) {
        const float a = (rnd() - .5f) * 2.4f, d = 1.6f + 6.0f * rnd();
        const Vec3 feet = Vec3(hoop.ring.x, 0, hoop.ring.z) + (hoop.out * std::cos(a) + Vec3(0, 0, 1) * std::sin(a)) * d;
        HoopGame g;
        g.begin(hoop, feet);
        const Vec3 to = normalize(Vec3(hoop.ring.x - feet.x, 0, hoop.ring.z - feet.z));
        const int how = i % 3;                                      // dead on; a little off; anyhow
        const float turn = how == 0 ? 0 : how == 1 ? (rnd() - .5f) * .12f : (rnd() - .5f) * 1.0f, off = how == 0 ? 0 : how == 1 ? (rnd() - .5f) * .05f : rnd() - .5f;
        const Vec3 aim(to.x * std::cos(turn) + to.z * std::sin(turn), .3f, to.z * std::cos(turn) - to.x * std::sin(turn));
        const float dt = 1 / (15 + 225 * rnd());
        g.update(dt, feet, aim, true, nullptr);
        for (int k = 0; k < 4000 && g.power < clampf(g.notch() + off, .03f, .98f); ++k) g.update(std::min(dt, .004f), feet, aim, true, nullptr);
        g.update(.0001f, feet, aim, false, nullptr);
        if (g.hold != HoopGame::Hold::Flying) { ++bad; continue; }
        ++thrown;
        const Vec3 away = feet + hoop.out * 30.0f;
        double e = 1e9;
        for (float t = 0; t < 6.5f && g.hold != HoopGame::Hold::Hand; t += HoopGame::kStep) {
            // One step at a time, so that nothing is missed.
            const bool alive = g.hold == HoopGame::Hold::Flying;
            g.step(nullptr);
            const Vec3& p = g.ball.pos;
            (void)alive;
            const double now = .5 * lengthSq(g.ball.vel) + 9.81 * p.y + lengthSq(g.ball.spin) * g.ball.r * g.ball.r / 3;
            worst = std::max(worst, now - e);
            e = now;
            if (!std::isfinite(lengthSq(p))) ++bad;
            if (p.y < hoop.floor + g.ball.r - .02f || lengthXZ(p - hoop.ring) > 40) ++bad;
            // Never in the board, nor nearer to the ring's iron than it is thick.
            const Vec3 q(std::max(std::fabs(p.x - hoop.board.x) - .025f, 0.0f), std::max(std::fabs(p.y - hoop.board.y) - hoop.halfHigh, 0.0f), std::max(std::fabs(p.z - hoop.board.z) - hoop.halfWide, 0.0f));
            const Vec3 on = hoop.ring + normalizeSafe(Vec3(p.x - hoop.ring.x, 0, p.z - hoop.ring.z), hoop.out) * hoop.r;
            closest = std::min({ closest, length(q) / g.ball.r, length(p - on) / g.ball.r });
        }
        (void)away;
        (how == 0 ? in : how == 1 ? near_ : wild) += g.made;
    }
    check(thrown == 600 && bad == 0, "six hundred throws, all of them come down in the court", bad);
    check(in > 185, "dead on goes in, of two hundred", in);
    check(near_ > 60 && near_ < 190, "a little off, sometimes", near_);
    check(wild < 60, "anyhow, hardly ever", wild);
    check(closest > .86f, "never through the board or the ring: nearest, in radii", closest);
    check(worst < .05, "no blow gives it energy, J/kg", worst);
    {   // A round of a minute, and the streak.
        HoopGame g;
        const Vec3 feet = Vec3(hoop.ring.x, 0, hoop.ring.z) + hoop.out * 4.0f;
        g.begin(hoop, feet);
        g.startRound();
        int top = 0, points = -1;
        for (int i = 0; i < 60 * 75 && points < 0; ++i) { g.update(1 / 60.0f, feet, -hoop.out, g.hold == HoopGame::Hold::Hand && g.power < g.notch() - .008f, nullptr); top = std::max(top, g.streak); points = g.ended; }
        check(points > 10 && top > 5, "a minute's round played well: points", points);
    }
    std::printf("[handball]\n");
    int hits = 0, longest = 0, through = 0, still = 0;
    for (int i = 0; i < 40; ++i) {
        HandballGame g;
        Vec3 feet(nyplay::kWallX - 6, nyplay::kDeckY, nyplay::kWallZ);
        g.begin(feet);
        const float dt = i % 4 == 0 ? 1 / 15.0f : i % 4 == 1 ? 1 / 240.0f : 1 / 60.0f;
        float idle = 0;
        for (float t = 0; t < 60; t += dt) {
            // He runs to where the ball is going to be, and mostly gets there.
            const Vec3 want(clampf(g.ball.pos.x - .3f, nyplay::kWallX - 10, nyplay::kWallX - 2), feet.y, clampf(g.ball.pos.z - .3f, nyplay::kWallZ - 3.4f, nyplay::kWallZ + 3.4f));
            if (g.hold == HandballGame::Hold::Rally) feet += clampLength(want - feet, 6.0f * dt);
            const Vec3 aim = normalize(Vec3(nyplay::kWallX - feet.x, .2f + 2 * rnd() - 1.0f, (nyplay::kWallZ + 3 * (rnd() - .5f)) - feet.z));
            idle = g.hold == HandballGame::Hold::Rally ? 0 : idle + dt;
            const bool strike = g.reach && (g.hold == HandballGame::Hold::Hand ? idle > .4f : g.ball.pos.y > feet.y + .5f && std::fmod(t, .1f) < .05f);
            const float x = g.ball.pos.x;
            g.update(dt, feet, aim, strike, nullptr);
            if (!std::isfinite(lengthSq(g.ball.pos))) ++through;
            if (g.hold == HandballGame::Hold::Rally && x < nyplay::kWallX - .15f && g.ball.pos.x > nyplay::kWallX + .1f && g.ball.pos.y < nyplay::kDeckY + nyplay::kWallHigh - .3f && std::fabs(g.ball.pos.z - nyplay::kWallZ) < nyplay::kWallHalf - .3f) ++through;
            longest = std::max(longest, g.rally);
            if (idle > 5) ++still;
        }
        hits += g.best;
    }
    check(through == 0, "the ball never goes through the wall", through);
    check(longest >= 4 && still == 0, "rallies: the longest", longest);
}

static void poolTable() {
    std::printf("[pool]\n");
    int out = 0, overlap = 0, unfinished = 0, potted = 0;
    double gain = -1;
    float longest = 0;
    for (int i = 0; i < 160; ++i) {
        PoolTable t;
        t.rack((uint32_t)i);
        if (i % 2) for (int b = 0; b < 16; ++b) { Vec3 p; do p = Vec3((rnd() - .5f) * 1.9f, 0, (rnd() - .5f) * .92f); while (!t.free(p, b)); t.ball[b].pos = p; }
        const float a = i % 2 ? rnd() * TWO_PI : HALF_PI + (rnd() - .5f) * .05f;
        t.strike({ Vec3(std::sin(a), 0, std::cos(a)), i % 3 ? rnd() : 1.0f, 2 * rnd() - 1, 2 * rnd() - 1 });
        double e = t.energy();
        int n = 0;
        for (; n < 1600 * 40 && t.step(); ++n) {
            const double now = t.energy();
            gain = std::max(gain, now - e);
            e = now;
            for (int b = 0; b < 16; ++b) {
                if (!t.ball[b].in) continue;
                const Vec3& p = t.ball[b].pos;
                if (!std::isfinite(lengthSq(p) + lengthSq(t.ball[b].vel)) || std::fabs(p.x) > PoolTable::kHalfX + .031f || std::fabs(p.z) > PoolTable::kHalfZ + .031f) ++out;
                // Beyond the noses only in front of a pocket.
                if (std::fabs(p.x) > PoolTable::kHalfX - PoolTable::kR + .008f || std::fabs(p.z) > PoolTable::kHalfZ - PoolTable::kR + .008f) {
                    float d = 9;
                    for (int k = 0; k < 6; ++k) d = std::min(d, lengthXZ(p - PoolTable::pocket(k)));
                    if (d > .15f) ++out;
                }
            }
        }
        if (n >= 1600 * 40) ++unfinished;
        longest = std::max(longest, (float)n / 1600);
        potted += (int)t.potted.size();
        for (int b = 0; b < 16; ++b) for (int c = b + 1; c < 16; ++c) if (t.ball[b].in && t.ball[c].in && lengthXZ(t.ball[b].pos - t.ball[c].pos) < 1.97f * PoolTable::kR) ++overlap;
    }
    check(out == 0, "never through a cushion, over a hundred and sixty strokes", out);
    check(overlap == 0, "no two lie in one another", overlap);
    check(gain < 1e-3, "nothing gains energy", gain);
    check(unfinished == 0, "all of it comes to rest: the longest, s", longest);
    check(potted > 20, "and some go down", potted);
    {
        PoolTable t;
        for (int b = 1; b < 16; ++b) t.ball[b].in = false;
        t.ball[1] = PoolBall(); t.ball[1].pos = Vec3(.3f, 0, 0);
        t.ball[0].pos = Vec3(-.3f, 0, 0);
        PoolTable u = t, v = t;
        t.strike({ Vec3(1, 0, 0), .5f, 0, 0 }); u.strike({ Vec3(1, 0, 0), .5f, 0, -1 }); v.strike({ Vec3(1, 0, 0), .5f, 0, 1 });
        // Half a second after they meet: held, drawn back, followed on.
        float at[3];
        int i = 0;
        for (PoolTable* w : { &t, &u, &v }) { while (!w->first) w->step(); for (int k = 0; k < 900; ++k) w->step(); at[i++] = w->ball[0].pos.x; }
        check(at[1] < at[0] - .05f && at[2] > at[0] + .05f, "low comes back, high runs on, m between them", at[2] - at[1]);
    }
    // The house against itself at each strength, by the rules.
    int games = 0, sunk[3] = {}, visits[3] = {}, fouls = 0;
    for (int skill = 0; skill < 3; ++skill) {
        for (int n = 0; n < 2; ++n) {
            PoolGame g;
            g.begin(skill, true, 50u + (uint32_t)(n + 7 * skill));
            int turns = 0;
            for (; turns < 220 && g.turn != PoolGame::Turn::Over; ++turns) {
                Vec3 put(-.5f, 0, 0);
                const bool hand = g.turn == PoolGame::Turn::Place;
                const PoolShot s = PoolGame::choose(g.table, g.groupOf(g.mine), g.open, skill, (uint32_t)(turns * 31 + n), hand, &put);
                if (hand && !g.place(put)) for (int k = 0; k < 900 && !g.place(Vec3((rnd() - .5f) * 1.8f, 0, (rnd() - .5f) * .85f)); ++k) {}
                g.strike(s, nullptr);
                for (int k = 0; k < 4000 && g.turn == PoolGame::Turn::Rolling; ++k) {
                    // As if the house's thread were never asked: only the balls.
                    const bool m = g.mine;
                    g.update(.02f, nullptr);
                    if (g.turn != PoolGame::Turn::Rolling) { fouls += g.turn == PoolGame::Turn::Place; (void)m; }
                }
                sunk[skill] += (int)g.table.potted.size();
                ++visits[skill];
            }
            games += g.turn == PoolGame::Turn::Over;
        }
    }
    check(games >= 5, "six games to the end", games);
    check((float)sunk[2] / (float)visits[2] > (float)sunk[0] / (float)visits[0], "the strong one sinks more a stroke", (float)sunk[2] / (float)visits[2]);
    PoolGame g;
    g.begin(1, false, 3);
    int frames = 0;
    for (; frames < 6000 && g.turn != PoolGame::Turn::Rolling; ++frames) { g.update(1 / 60.0f, nullptr); std::this_thread::sleep_for(std::chrono::milliseconds(1)); }
    check(g.turn == PoolGame::Turn::Rolling, "the house breaks by itself", frames);
}

static void dartsAndFish() {
    std::printf("[darts]\n");
    int wrong = 0;
    for (int v = 1; v <= 20; ++v) for (int m = 1; m <= 3; ++m) { const Vec3 p = DartsGame::middle(v, m); const DartHit h = DartsGame::at(p.x, p.y); wrong += h.value != v || h.times != m; }
    wrong += DartsGame::at(0, 0).score() != 50 || DartsGame::at(.011f, 0).score() != 25 || DartsGame::at(.18f, 0).score() != 0 || DartsGame::at(0, .103f).score() != 60;
    check(wrong == 0, "every bed counts what is written on it", wrong);
    int ways = 0;
    for (int n = 2; n <= 170; ++n) {
        const std::string w = DartsGame::way(n, 3);
        if (w.empty()) continue;
        ++ways;
        int sum = 0, darts = 0;
        std::string last;
        for (size_t at = 0; at < w.size();) { const size_t e = std::min(w.find(' ', at), w.size()); last = w.substr(at, e - at); at = e + 1; ++darts; sum += last == "BULL" ? 50 : last[0] == 'T' ? 3 * std::atoi(&last[1]) : last[0] == 'D' ? 2 * std::atoi(&last[1]) : std::atoi(last.c_str()); }
        if (sum != n || darts > 3 || (last[0] != 'D' && last != "BULL")) { ++wrong; std::printf("      %d: %s\n", n, w.c_str()); }
    }
    check(wrong == 0 && ways > 155, "every way out adds up and ends on a double", ways);
    int need[3] = {};
    for (int k = 0; k < 3; ++k) for (int n = 0; n < 6; ++n) {
        DartsGame g;
        g.begin(k, false, false, (uint32_t)(n * 97 + k));
        int thrown = 0;
        // Only the house throws: the player gives his visits away.
        for (int i = 0; i < 400000 && !g.over; ++i) { if (g.throwing()) g.land(Vec3(.3f, 0, 0), nullptr); g.update(.1f, Vec3(), false, nullptr); }
        for (int q : g.visits[1]) { thrown += 3; (void)q; }
        need[k] += g.over ? thrown / 6 : 100000;
    }
    std::printf("      darts to get out: %d %d %d\n", need[0], need[1], need[2]);
    check(need[0] > need[1] && need[1] > need[2] && need[2] < 36 && need[0] < 400, "the house gets out, sooner the better it is", need[2]);
    DartsGame b;
    b.begin(1, true, true, 1);
    b.left[0] = 20;
    b.land(DartsGame::middle(19, 1), nullptr);
    check(b.left[0] == 20 && b.word == "Bust", "one left is no way to finish", b.left[0]);
    for (int i = 0; i < 40; ++i) b.update(.1f, Vec3(), false, nullptr);
    b.land(DartsGame::middle(10, 2), nullptr);
    check(b.over && b.winner == 1 && b.checkout == 20, "a double is", b.checkout);

    std::printf("[fishing]\n");
    int empty = 0, seen = 0;
    for (int h = 0; h < 96; ++h) for (int sky = 0; sky < 3; ++sky) empty += FishGame::taker((float)h / 4, sky == 1 ? 1.0f : 0, sky == 2 ? 1.0f : 0, .5f) < 0;
    check(empty == 0, "something bites at every hour under every sky", empty);
    for (int i = 0; i < kFish; ++i) { bool any = false; for (int h = 0; h < 24; ++h) for (int sky = 0; sky < 3; ++sky) any = any || FishGame::appetite(i, (float)h, sky == 1 ? 1.0f : 0, sky == 2 ? 1.0f : 0) > 0; seen += any; }
    check(seen == kFish && FishGame::appetite(6, 12, 0, 0) == 0 && FishGame::appetite(6, 1, 0, 0) > 0 && FishGame::appetite(8, 12, 0, 0) == 0, "each has its time, the eel at night, the rainback in rain", seen);
    int landed[2] = {}, lost[2] = {}, nan = 0;
    for (int how = 0; how < 2; ++how) for (int n = 0; n < 60; ++n) {
        FishGame g;
        g.begin((uint32_t)(n * 7 + how));
        FishFeed f;
        f.dt = 1 / (15 + 200 * rnd()); f.feet = Vec3(890, 1.2f, -355); f.aim = Vec3(1, -.1f, .2f); f.hour = 24 * rnd(); f.rain = n % 3 == 1 ? 1.0f : 0; f.fog = n % 3 == 2 ? .9f : 0;
        for (float t = 0; t < 150; t += f.dt) {
            using S = FishGame::State;
            // One who knows how, and one who only holds on.
            if (g.state == S::Ready) f.hold = false;
            f.hold = g.state == S::Ready ? true : g.state == S::Charging ? g.power < .6f : g.state == S::Bite ? true : g.state == S::Fight ? (how ? true : g.tension < .82f && !(g.running && g.tension > .6f)) : false;
            const S was = g.state;
            g.update(f, nullptr);
            if (g.state == S::Bite && was != S::Bite) f.hold = false;
            if (!std::isfinite(lengthSq(g.tip) + lengthSq(g.floatAt) + g.tension)) ++nan;
            if (g.state != was && g.state == S::Lost) ++lost[how];
            if (g.caught >= 0) { ++landed[how]; g.caught = -1; break; }
        }
    }
    std::printf("      landed %d and %d, lost %d and %d\n", landed[0], landed[1], lost[0], lost[1]);
    check(landed[0] > 50 && nan == 0, "with patience almost every one is landed, of sixty", landed[0]);
    check(lost[1] > lost[0] + 5, "holding on for dear life loses more", lost[1]);
}

static void cabinet() {
    std::printf("[the cabinet]\n");
    int good = 0, blind = 0;
    for (int n = 0; n < 6; ++n) for (int how = 0; how < 2; ++how) {
        SwitchyardGame g;
        g.begin((uint32_t)n);
        for (int i = 0; i < 60 * 240 && !g.over; ++i) {
            ArcadeKeys k;
            if (how) { k.fire = rnd() < .02f; k.up = rnd() < .02f; k.down = rnd() < .02f; k.left = rnd() < .02f; }
            else {
                // Each wagon in turn, the one nearest to its points.
                float soon = -1;
                int want = -1;
                bool to = false;
                for (const auto& w : g.wagon) if (w.leg < 2) {
                    const int p = w.leg == 0 ? 0 : w.to < 2 ? 1 : 2;
                    const bool down = p == 0 ? w.colour > 1 : (w.colour & 1) != 0;
                    if (g.point[p] != down && w.at > soon) { bool first = true; for (const auto& o : g.wagon) if (o.leg == w.leg && o.at > w.at && (o.leg == 0 || o.to == w.to)) first = false; if (first) { soon = w.at; want = p; to = down; } }
                }
                (void)to;
                if (want >= 0) { if (g.chosen != want) { k.left = want == 0; k.up = want == 1; k.down = want == 2; } else k.fire = i % 4 == 0; }
            }
            g.step(k);
        }
        (how ? blind : good) += g.score;
    }
    check(good > 10 * std::max(blind, 1) && good > 6000, "Switchyard: who looks scores more than who does not", good);
    int post = 0, none = 0, flown = 0;
    for (int n = 0; n < 6; ++n) for (int how = 0; how < 2; ++how) {
        PigeonGame g;
        g.begin((uint32_t)n + 20);
        int i = 0;
        for (; i < 60 * 120 && !g.over; ++i) {
            ArcadeKeys k;
            if (!how) {
                float want = 96;
                for (const auto& r : g.roof) {
                    const float cx = r.x + .5f * r.wide;
                    if (cx > 50 && cx < 200) want = std::min(want, r.top - (r.kind == 1 ? 58.0f : 26.0f));
                    // Lets go so that it falls in: the time to fall, and the way the town makes in it.
                    const float fall = std::sqrt(2 * std::max(r.top - g.y - 6, 1.0f) / 210.0f), at = cx - .45f * 0 - PigeonGame::kX;
                    if (r.kind == 2 && !r.served && std::fabs(at - g.speed() * fall * .78f) < 5) k.down = true;
                }
                k.fire = g.y > want && g.vy > -20;
            } else k.fire = rnd() < .03f;
            g.step(k);
            if (!std::isfinite(g.y + g.lx + g.ly) || g.y < 0 || g.y > 200) { ++g_failed; break; }
        }
        flown += how ? 0 : i / 60;
        (how ? none : post) += g.score;
    }
    std::printf("      Switchyard %d and %d, Pigeon Post %d and %d, %d s flown\n", good, blind, post, none, flown);
    check(post > 3 * std::max(none, 1), "Pigeon Post: so does who flies", post);
}

static void book() {
    std::printf("[the book of records]\n");
    GameRecords a, b;
    for (int i = 0; i < GameRecords::kKeys; ++i) a.value[i] = i < GameRecords::kKeys ? 1 + i % 14 : 0;
    for (int i = 0; i < kFish; i += 2) { a.fish[i].count = i + 1; a.fish[i].grams = (int)(fishKind(i).light * 1000) + 1; }
    const std::string text = a.save();
    check(b.load(text) && b.save() == text, "there and back", (double)text.size());
    check(!b.load("") && !b.load("person-jobs 1\nend\n") && b.save() == text, "another text is refused and spoils nothing", 0);
    int odd = 0;
    for (int n = 0; n < 40000; ++n) {
        std::string t = text;
        for (int k = 0; k < 1 + n % 9; ++k) {
            const size_t at = (size_t)(rnd() * .999f * (float)t.size());
            switch ((int)(rnd() * 5)) {
            case 0: t[at] = (char)(rnd() * 255); break;
            case 1: t.erase(at, (size_t)(rnd() * 20)); break;
            case 2: t.insert(at, std::string((size_t)(rnd() * 30), '9')); break;
            case 3: t.insert(at, "\n-5 fish 99 1 1\nfish 3 -1 2\nhoop-streak 1e9\n"); break;
            default: t.resize(at); break;
            }
            if (t.empty()) t = "p";
        }
        GameRecords c;
        c.load(t);
        for (int v : c.value) odd += v < 0;
        for (int i = 0; i < kFish; ++i) odd += c.fish[i].count < 0 || c.fish[i].grams < 0 || c.fish[i].grams > (int)(fishKind(i).heavy * 1000 + 1);
        odd += c.value[GameRecords::DartsVisit] > 180 || c.value[GameRecords::DartsCheckout] > 170 || c.value[GameRecords::PoolRun] > 15;
        GameRecords d;
        if (!d.load(c.save()) || d.save() != c.save()) ++odd;
    }
    check(odd == 0, "forty thousand torn copies, nothing impossible in any", odd);
}

// ==================================== screens ====================================
static void picture(const std::string& name, int w, int h, float cw, float ch, uint32_t back = 0x5A6470) {
    if (!g_look) return;
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -h; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HDC dc = CreateCompatibleDC(nullptr);
    HBITMAP bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    HGDIOBJ was = SelectObject(dc, bmp);
    uint32_t* px = (uint32_t*)bits;
    for (int i = 0; i < w * h; ++i) px[i] = back;
    HFONT font = CreateFontW(-(int)(ch * .82f), (int)cw, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");
    SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    // By how much of each pixel a bar covers, so that round things come out round.
    auto fill = [&](float x0, float y0, float x1, float y1, const UiColor& c) {
        for (int y = std::max(0, (int)std::floor(y0)); y < std::min(h, (int)std::ceil(y1)); ++y)
            for (int x = std::max(0, (int)std::floor(x0)); x < std::min(w, (int)std::ceil(x1)); ++x) {
                const float a = saturate(c.a) * saturate(std::min(x1, (float)x + 1) - std::max(x0, (float)x)) * saturate(std::min(y1, (float)y + 1) - std::max(y0, (float)y));
                uint32_t& q = px[y * w + x];
                auto mix = [&](int shift, float v) { return (uint32_t)((float)(q >> shift & 255) * (1 - a) + 255.0f * saturate(v) * a + .5f) << shift; };
                q = mix(16, c.r) | mix(8, c.g) | mix(0, c.b);
            }
    };
    for (const JobMark& m : g_marks) {
        if (m.what == JobMark::Fill) fill(m.x0, m.y0, m.x1, m.y1, m.color);
        else if (m.what == JobMark::Edge) {
            fill(m.x0, m.y0, m.x1, m.y0 + m.thick, m.color); fill(m.x0, m.y1 - m.thick, m.x1, m.y1, m.color);
            fill(m.x0, m.y0, m.x0 + m.thick, m.y1, m.color); fill(m.x1 - m.thick, m.y0, m.x1, m.y1, m.color);
        } else if (m.what == JobMark::Line) {
            // Square ends, as DevUI draws them.
            const float dx = m.x1 - m.x0, dy = m.y1 - m.y0, l = std::max(std::sqrt(dx * dx + dy * dy), .001f), t = .5f * m.thick;
            for (int y = std::max(0, (int)(std::min(m.y0, m.y1) - t - 1)); y < std::min(h, (int)(std::max(m.y0, m.y1) + t + 2)); ++y)
                for (int x = std::max(0, (int)(std::min(m.x0, m.x1) - t - 1)); x < std::min(w, (int)(std::max(m.x0, m.x1) + t + 2)); ++x) {
                    const float qx = (float)x + .5f - m.x0, qy = (float)y + .5f - m.y0, a = (qx * dx + qy * dy) / l, o = std::fabs(qx * dy - qy * dx) / l;
                    if (a < 0 || a > l || o > t + .5f) continue;
                    UiColor c = m.color;
                    c.a *= saturate(t + .5f - o);
                    fill((float)x, (float)y, (float)x + 1, (float)y + 1, c);
                }
        } else {
            SetTextColor(dc, RGB((int)(255 * saturate(m.color.r)), (int)(255 * saturate(m.color.g)), (int)(255 * saturate(m.color.b))));
            for (size_t i = 0; i < m.s.size(); ++i) TextOutW(dc, (int)(m.x0 + cw * (float)i), (int)m.y0, &m.s[i], 1);
            GdiFlush();
        }
    }
    BITMAPFILEHEADER fh = {};
    fh.bfType = 0x4D42; fh.bfOffBits = sizeof fh + sizeof bi.bmiHeader; fh.bfSize = fh.bfOffBits + (DWORD)(w * h * 4);
    FILE* f = nullptr;
    if (fopen_s(&f, ("build_ny/play/" + name + ".bmp").c_str(), "wb") == 0 && f) {
        fwrite(&fh, sizeof fh, 1, f); fwrite(&bi.bmiHeader, sizeof bi.bmiHeader, 1, f); fwrite(bits, 4, (size_t)(w * h), f);
        fclose(f);
    }
    SelectObject(dc, was);
    DeleteObject(font); DeleteObject(bmp); DeleteDC(dc);
}
struct Faults { int off = 0, over = 0, corner = 0, odd = 0, screens = 0, most = 0; };
static std::string narrow(const std::wstring& w) { std::string s; for (wchar_t c : w) s += (char)c; return s; }
static void inspect(Faults& f, const std::string& name, float w, float h, bool street) {
    ++f.screens;
    f.most = std::max(f.most, (int)g_marks.size());
    std::vector<const JobMark*> texts;
    for (const JobMark& m : g_marks) {
        const float x0 = std::min(m.x0, m.x1), x1 = std::max(m.x0, m.x1), y0 = std::min(m.y0, m.y1), y1 = std::max(m.y0, m.y1);
        if (!std::isfinite(x0 + x1 + y0 + y1) || x0 < -.6f || y0 < -.6f || x1 > w + .6f || y1 > h + .6f)
            if (f.off++ < 6) std::printf("      off: %s %d %.0f,%.0f..%.0f,%.0f '%s'\n", name.c_str(), (int)m.what, x0, y0, x1, y1, narrow(m.s).c_str());
        if (m.what == JobMark::Text) { texts.push_back(&m); for (wchar_t c : m.s) if (c < 32 || c > 126) ++f.odd; }
        if (street && ((x0 < 230 && y1 > h - 260) || (x1 > w - 260 && y1 > h - 130)))
            if (f.corner++ < 6) std::printf("      corner: %s %.0f,%.0f..%.0f,%.0f '%s'\n", name.c_str(), x0, y0, x1, y1, narrow(m.s).c_str());
    }
    for (size_t i = 0; i < texts.size(); ++i) for (size_t k = 0; k < i; ++k) {
        const JobMark &a = *texts[i], &b = *texts[k];
        if (a.x0 < b.x1 - .5f && b.x0 < a.x1 - .5f && a.y0 < b.y1 - 1 && b.y0 < a.y1 - 1)
            if (f.over++ < 10) std::printf("      over: %s '%s' on '%s'\n", name.c_str(), narrow(a.s).c_str(), narrow(b.s).c_str());
    }
}
struct Size { int w, h; float cw, ch; };
static const Size kSizes[] = { { 1280, 720, 8, 17 }, { 1280, 720, 11, 23 }, { 1920, 1080, 9, 18 }, { 1920, 1080, 14, 28 }, { 2560, 1080, 9, 18 }, { 2560, 1440, 16, 32 }, { 3440, 1440, 9, 18 }, { 3440, 1440, 18, 36 } };

static void screens() {
    std::printf("[the screens]\n");
    using namespace nyplay;
    std::vector<NewYork::Solid> solids;
    for (float x : { -11.0f, 11.0f }) { NewYork::Solid p{}; p.center = Vec3(-126 + x, 1.4f, 462); p.half = Vec3(.10f, 1.4f, .10f); solids.push_back(p); }
    Water water;
    water.init();
    Shore shore;
    shore.normal = Vec3(1, 0, 0); shore.distance = ny::kShoreX; shore.wobbleAmp = shore.ripple = 0; shore.slopeLen = 1;      // the bulkhead, as NewYork::setShore has it
    water.setShore(shore);
    StandTops tops;
    Faults f;
    int started = 0, worked = 0;
    const Vec3 spot[] = { Vec3(), Vec3(-131, 0, 462.4f), Vec3(kWallX - 6, kDeckY, kWallZ), Vec3(901, kDeckY, kPierZ + 6), nypark::kChess + Vec3(-2.9f, 0, 1.0f), nypark::kChess + Vec3(.5f, 0, -3.5f),
                          Vec3(kDarts.x + 2.4f, kDeckY, kDarts.z), kPool + Vec3(-1.5f, -.8f, 0), kArcade - Vec3(0, 0, .9f) };
    for (const Size& z : kSizes) for (int game = 1; game < (int)CityGame::Count; ++game) {
        DevUI ui;
        ui.initHeadless(z.cw, z.ch);
        CityGames g;
        g.init(solids, &water, &tops);
        g.trace = &g_marks;
        const Vec3 aim(1, -.1f, 0);
        char say[80];
        if (!g.offer(spot[game], aim, say, 80) || !g.start(spot[game], aim, (uint32_t)game) || (int)g.playing() != game) { std::printf("      no start: %s\n", cityGameName((CityGame)game)); continue; }
        ++started;
        for (int i = 0; i < GameRecords::kKeys; ++i) g.records.value[i] = 12345;
        const bool shoot = (z.w == 1280 && z.cw == 11) || (z.w == 1920 && z.cw == 9) || (z.w == 3440 && z.cw == 9);
        const std::string tag = std::string("g_") + cityGameName((CityGame)game) + "_" + std::to_string(z.w) + "x" + std::to_string((int)z.cw);
        GamesInput in;
        in.ui.mouseX = .4f * (float)z.w; in.ui.mouseY = .45f * (float)z.h;
        auto draw = [&](const std::string& name, bool keep_, float dt = 1 / 60.0f) {
            g_marks.clear();
            ui.begin(z.w, z.h, in.ui);
            g.frame(ui, in, (float)z.w, (float)z.h, 60 + 2 * z.ch, dt);
            inspect(f, name, (float)z.w, (float)z.h, !g.screen());
            if (keep_ && shoot) picture(name, z.w, z.h, z.cw, z.ch);
        };
        draw(tag + "_menu", true);
        in.rules = true; draw(tag + "_rules", game == 4 || game == 1); in.rules = false;
        in.rules = true; draw(tag, false); in.rules = false;
        if (g.screen()) { in.ui.navActivate = true; draw(tag, false); in.ui.navActivate = false; worked += !g.menu; }
        // Then some time at it: pressing about, with the pointer going everywhere.
        GamesFeed feed;
        feed.dt = 1 / 30.0f; feed.feet = spot[game]; feed.aim = game == 1 ? Vec3(-1, .3f, 0) : aim;
        PlayScene scene;
        for (int i = 0; i < 260 && g.playing() != CityGame::None; ++i) {
            in.ui.mouseClicked = i % 7 == 0; in.ui.mouseDown = i % 40 < 14;
            in.ui.navDown = i % 11 == 3; in.ui.navLeft = i % 13 == 5; in.ui.navUp = i % 17 == 2; in.ui.navRight = i % 19 == 7; in.ui.navActivate = i % 5 == 0; in.ui.navFast = i % 60 > 40;
            in.again = i == 200;
            if (i % 3 == 0) { in.ui.mouseX = rnd() * (float)z.w; in.ui.mouseY = rnd() * (float)z.h; }
            feed.button = game == 3 ? (g.rod.state == FishGame::State::Charging ? g.rod.power < .5f : i % 50 > 30 || g.rod.state == FishGame::State::Bite) : i % 45 > 20;
            g.update(feed);
            g.show(scene);
            draw(tag + "_" + std::to_string(i), false, 1 / 30.0f);
        }
        if (g.playing() == CityGame::None || game == 3) { if (game != 3) std::printf("      stopped by itself: %s\n", tag.c_str()); }
        in = GamesInput();
        in.ui.mouseX = .4f * (float)z.w; in.ui.mouseY = .45f * (float)z.h;
        // The states worth a look, set up by hand.
        g.menu = false; g.rules = false;
        if (game == 1) { g.hoop.begin(g.hoops()[0], spot[1]); g.hoop.update(.01f, feed.feet, Vec3(-1, 0, .1f), true, nullptr); g.hoop.power = .4f; g.hoop.word = "Nothing but net"; g.hoop.said = 1; g.hoop.streak = 12; draw(tag + "_play", true); }
        if (game == 2) { g.wall.word = "Twice on the ground"; g.wall.said = 1; g.wall.reach = true; draw(tag + "_play", true); }
        if (game == 3) { g.rod.state = FishGame::State::Fight; g.rod.tension = .9f; g.rod.line = 14; g.rod.running = true; draw(tag + "_play", true); for (int k = 0; k < kFish; ++k) { g.rod.state = FishGame::State::Landed; g.rod.fish = k; g.rod.kilos = fishKind(k).heavy; draw(tag + "_landed", k == 13); } }
        if (game == 4) {
            g.chess.begin(true, 1, 3);
            for (const char* m : { "e4", "c5", "Nf3", "d6", "d4", "cxd4", "Nxd4", "Nf6", "Nc3", "a6", "Be2", "e5", "Nb3", "Be7", "O-O", "O-O" }) for (const auto& l : std::vector<ChessBoard::Move>(g.chess.legal)) if (g.chess.board.name(l) == m) { g.chess.play(l); break; }
            draw(tag + "_play", true);
            const float edge = 1.3f * z.ch, bar = 1.9f * z.ch;
            (void)edge; (void)bar;
            g.chess.board.fen("8/P6k/8/8/3q4/8/7K/8 w - - 0 1"); g.chess.board.moves(g.chess.legal);
            for (int k = 0; k < 2; ++k) { in.ui.navUp = false; }
            // By the keys: to the pawn, picked up, one square on, put down.
            for (int k = 0; k < 8; ++k) { in.ui.navLeft = in.ui.navUp = true; draw(tag, false); }
            in.ui = DevUIInput();
            in.ui.navDown = true; draw(tag, false); in.ui.navDown = false;
            in.ui.navActivate = true; draw(tag, false); in.ui.navActivate = false;
            in.ui.navUp = true; draw(tag, false); in.ui.navUp = false;
            in.ui.navActivate = true; draw(tag, false); in.ui.navActivate = false;
            draw(tag + "_promote", true);
            const size_t before = g.chess.notes.size();
            in.ui.navActivate = true; draw(tag, false); in.ui.navActivate = false;
            worked += g.chess.notes.size() == before + 1 && g.chess.board.at[56] == ChessBoard::Queen;
            for (int e = 1; e < 9; ++e) { g.chess.end = (TableEnd)e; g.chess.winner = e % 3 - 1; draw(tag + "_end", e == 1); }
        }
        if (game == 5) { g.draughts.begin(true, 1, 3); for (int k = 0; k < 24 && !g.draughts.legal.empty(); ++k) g.draughts.play(g.draughts.legal[(size_t)k * 5 % g.draughts.legal.size()]); g.draughts.board.at[0] = DraughtsBoard::King; draw(tag + "_play", true); }
        if (game == 6) { g.darts.begin(1, false, true, 4); g.darts.left[0] = 121; g.darts.left[1] = 40; for (int k = 0; k < 12; ++k) { g.darts.visits[0].push_back(60 + k); g.darts.visits[1].push_back(41 + k); } g.darts.land(DartsGame::middle(20, 3), nullptr); g.darts.land(DartsGame::middle(7, 1), nullptr); for (int k = 0; k < 60; ++k) g.darts.update(.02f, Vec3(.03f, .08f, 0), false, nullptr); draw(tag + "_play", true); }
        if (game == 7) {
            g.pool.begin(1, true, 4);
            in.ui.mouseX = .72f * (float)z.w; in.ui.mouseY = .5f * (float)z.h;
            draw(tag + "_break", true);
            g.pool.strike({ Vec3(1, 0, .02f), .95f, 0, 0 }, nullptr);
            for (int k = 0; k < 900 && g.pool.turn == PoolGame::Turn::Rolling; ++k) g.pool.update(.02f, nullptr);
            if (g.pool.table.ball[0].in) { g.pool.mine = true; g.pool.turn = PoolGame::Turn::Aim; g.pool.open = false; g.pool.group = 1; }
            draw(tag + "_play", true);
            g.pool.mine = true; g.pool.turn = PoolGame::Turn::Place; g.pool.table.ball[0].in = false; draw(tag + "_place", false);
            g.pool.turn = PoolGame::Turn::Over; g.pool.winner = -1; draw(tag + "_end", false);
        }
        if (game == 8) for (int c = 0; c < 2; ++c) {
            g.cabinet = c;
            g.yard.begin(3); g.pigeon.begin(5);
            for (int k = 0; k < 700; ++k) { ArcadeKeys a; a.fire = c ? g.pigeon.y > 70 && g.pigeon.vy > 0 : k % 90 == 0; a.down = k == 690; if (c) g.pigeon.step(a); else g.yard.step(a); }
            draw(tag + (c ? "_pigeon" : "_yard"), true);
            g.yard.over = g.pigeon.over = true;
            draw(tag + "_over", c == 0);
        }
        in = GamesInput();
        in.back = true;
        for (int k = 0; k < 3 && g.playing() != CityGame::None; ++k) draw(tag, false);
        worked += g.playing() == CityGame::None;
    }
    const int n = (int)(sizeof kSizes / sizeof *kSizes);
    check(started == 8 * n, "every game begins from where it is", started);
    check(worked == n * (5 + 1 + 8), "Enter begins, a pawn is promoted, Esc leaves", worked);
    check(f.off == 0, "marks off the screen", f.off);
    check(f.over == 0, "texts on top of one another", f.over);
    check(f.corner == 0, "in the corners the play overlay uses", f.corner);
    check(f.odd == 0, "letters the font does not have", f.odd);
    check(f.most < 9000, "marks on the fullest of them", f.most);
    check(f.screens > 5000, "screens looked at", f.screens);
}

int main(int argc, char** argv) {
    g_look = argc > 1 && !std::strcmp(argv[1], "look");
    const auto start = std::chrono::steady_clock::now();
    auto lap = [&] { std::printf("  -- %.1f s\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count()); };
    boards(); lap(); balls(); lap(); poolTable(); lap(); dartsAndFish(); cabinet(); book(); lap(); screens(); lap();
    std::printf("%d failed\n", g_failed);
    return g_failed ? 1 : 0;
}
