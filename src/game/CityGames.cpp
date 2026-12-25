// CityGames.cpp - where the games are, their running, and the book of records.
#include "CityGames.h"
#include "../world/NyPark.h"
#include "../world/StandTops.h"
#include "../world/Water.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace pm {
using namespace nyplay;

const char* cityGameName(CityGame g) {
    static const char* const n[] = { "", "Basketball", "Handball", "Fishing", "Chess", "Draughts", "Darts", "Pool", "Arcade" };
    return n[clampf((float)g, 0, 8) == (float)g ? (int)g : 0];
}

// =================================== the records =================================
namespace {
struct RecordRow { const char* key; int most; };
const RecordRow kRows[GameRecords::kKeys] = {
    { "hoop-streak", 9999 }, { "hoop-round", 999 }, { "hoop-made", 9999999 }, { "hoop-thrown", 9999999 }, { "wall-rally", 99999 }, { "wall-score", 99999 }, { "fish-caught", 999999 }, { "fish-heaviest", 60000 },
    { "chess-won-easy", 99999 }, { "chess-won-fair", 99999 }, { "chess-won-strong", 99999 }, { "chess-drawn", 99999 }, { "chess-lost", 99999 },
    { "draughts-won-easy", 99999 }, { "draughts-won-fair", 99999 }, { "draughts-won-strong", 99999 }, { "draughts-drawn", 99999 }, { "draughts-lost", 99999 },
    { "darts-won", 99999 }, { "darts-lost", 99999 }, { "darts-visit", 180 }, { "darts-checkout", 170 }, { "darts-180", 99999 }, { "darts-fewest", 9999 },
    { "pool-won", 99999 }, { "pool-lost", 99999 }, { "pool-run", 15 }, { "switchyard", 9999999 }, { "pigeon-post", 9999999 } };
// A whole number and nothing after it.
bool whole(const char* s, int most, int& v) {
    char* end = nullptr;
    const long long n = std::strtoll(s, &end, 10);
    if (end == s || *end || n < 0 || n > most) return false;
    v = (int)n;
    return true;
}
}
std::string GameRecords::save() const {
    std::string s = "person-games 1\n";
    for (int i = 0; i < kKeys; ++i) if (value[i]) s += std::string(kRows[i].key) + " " + std::to_string(value[i]) + "\n";
    for (int i = 0; i < kFish; ++i) if (pm::fishKind(i).name && fish[i].count) s += "fish " + std::to_string(i) + " " + std::to_string(fish[i].count) + " " + std::to_string(fish[i].grams) + "\n";
    return s + "end\n";
}
bool GameRecords::load(const std::string& text) {
    if (text.compare(0, 13, "person-games ") != 0) return false;
    *this = GameRecords();
    size_t at = text.find('\n');
    for (int lines = 0; at != std::string::npos && lines < 400; ++lines) {
        const size_t from = at + 1;
        at = text.find('\n', from);
        std::string l = text.substr(from, std::min(at == std::string::npos ? text.size() - from : at - from, (size_t)120));
        if (!l.empty() && l.back() == '\r') l.pop_back();
        if (l == "end") break;
        const size_t gap = l.find(' ');
        if (gap == std::string::npos) continue;
        const std::string key = l.substr(0, gap), rest = l.substr(gap + 1);
        if (key == "fish") {
            const size_t a = rest.find(' '), b = a == std::string::npos ? a : rest.find(' ', a + 1);
            int i = 0, n = 0, g = 0;
            if (b == std::string::npos || !whole(rest.substr(0, a).c_str(), kFish - 1, i) || !whole(rest.substr(a + 1, b - a - 1).c_str(), 999999, n) || !whole(rest.substr(b + 1).c_str(), 60000, g)) continue;
            // No fish of a kind weighs more than that kind does.
            fish[i].count = n;
            fish[i].grams = std::min(g, (int)(fishKind(i).heavy * 1000 + .5f));
            continue;
        }
        for (int i = 0; i < kKeys; ++i) { int v; if (key == kRows[i].key && whole(rest.c_str(), kRows[i].most, v)) value[i] = v; }
    }
    return true;
}

// ================================= where they are ================================
void CityGames::init(const std::vector<NewYork::Solid>& solids, const Water* water, const StandTops* tops) {
    m_hoops = Hoop::find(solids);
    m_water = water;
    m_tops = tops;
    // The odd ones of the six: on the others somebody has left a game standing.
    m_tables = { nypark::kChess + Vec3(-2.9f, .772f, 2.3f), nypark::kChess + Vec3(3.9f, .772f, 2.3f), nypark::kChess + Vec3(.5f, .772f, -2.3f) };
}
bool CityGames::waterAhead(const Vec3& feet, const Vec3& aim, float power) const {
    const Vec3 p = FishGame::reach(feet, aim, power);
    float y;
    if (!m_water || m_water->stillDepth(p.x, p.z) < .8f) return false;
    return !m_tops || !m_tops->below(p.x, p.z, feet.y + 1.0f, y) || y < m_water->settings.level;
}
bool CityGames::atRail(const Vec3& feet, const Vec3& aim) const {
    return feet.y > .05f && feet.y < 3.2f && (feet.x > 740.0f) && waterAhead(feet, aim, 0) && waterAhead(feet, aim, .3f);
}
bool CityGames::offer(const Vec3& p, const Vec3& aim, char* out, int n) const {
    if (m_game != CityGame::None) return false;
    CityGames& self = const_cast<CityGames&>(*this);
    const Vec3 was = m_place;
    const CityGame g = [&] {
        auto near_ = [&](const Vec3& c, float r) { return lengthXZ(p - c) < r && std::fabs(p.y - c.y) < 1.4f; };
        for (size_t i = 0; i < m_tables.size(); ++i) if (near_(m_tables[i], 1.7f)) { self.m_place = m_tables[i]; return i < 2 ? CityGame::Chess : CityGame::Draughts; }
        if (near_(kArcade, 1.35f)) { self.m_place = kArcade; return CityGame::Arcade; }
        if (near_(Vec3(kDarts.x + 2.4f, kDeckY, kDarts.z), 1.1f)) { self.m_place = kDarts; return CityGame::Darts; }
        if (std::fabs(p.x - kPool.x) < kPoolL * .5f + 1.25f && std::fabs(p.z - kPool.z) < kPoolW * .5f + 1.25f && std::fabs(p.y - kDeckY) < .6f) { self.m_place = kPool; return CityGame::Pool; }
        if (p.x > kWallX - kWallCourt && p.x < kWallX - 1 && std::fabs(p.z - kWallZ) < kWallHalf && std::fabs(p.y - kDeckY) < .6f) { self.m_place = Vec3(kWallX, kDeckY, kWallZ); return CityGame::Handball; }
        float best = 7.5f;
        CityGame found = CityGame::None;
        for (const Hoop& h : m_hoops) {
            const Vec3 d = p - h.ring;
            // On its own half of the court, under it or before it.
            if (lengthXZ(d) < best && dot(d, h.out) > -.6f && std::fabs(p.y - h.floor) < .8f) { best = lengthXZ(d); self.m_place = h.ring; found = CityGame::Basketball; }
        }
        if (found == CityGame::None && atRail(p, aim)) { self.m_place = p; found = CityGame::Fishing; }
        return found;
    }();
    if (g == CityGame::None) { self.m_place = was; return false; }
    static const char* const say[] = { "", "F  shoot some hoops", "F  play against the wall", "F  cast a line", "F  sit down to chess", "F  sit down to draughts", "F  throw some darts", "F  a game of pool", "F  put a coin in" };
    if (out && n > 0) std::snprintf(out, (size_t)n, "%s", say[(int)g]);
    return true;
}
bool CityGames::start(const Vec3& p, const Vec3& aim, uint32_t seed) {
    char line[64];
    if (!offer(p, aim, line, 64)) return false;
    for (int g = 1; g < (int)CityGame::Count; ++g) {
        // offer() has set the place; the line says which of them it is.
        static const char* const word[] = { "", "hoops", "wall", "line", "chess", "draughts", "darts", "pool", "coin" };
        if (std::strstr(line, word[g])) m_game = (CityGame)g;
    }
    m_seed = seed | 1u;
    m_kept = false;
    m_held = true;                               // the button that is down now started it, and is not a throw
    menu = screen();
    rules = false;
    m_row = 0;
    m_power = 0;
    if (m_game == CityGame::Basketball) { for (const Hoop& h : m_hoops) if (lengthSq(h.ring - m_place) < .01f) hoop.begin(h, p); hoop.best = 0; }
    if (m_game == CityGame::Handball) wall.begin(p);
    if (m_game == CityGame::Fishing) rod.begin(m_seed);
    return true;
}
void CityGames::stop() {
    chess.mind.stop();
    draughts.mind.stop();
    m_game = CityGame::None;
    menu = true; rules = false;
}
Vec3 CityGames::face() const {
    switch (m_game) {
    case CityGame::Darts:  return Vec3(-1, 0, 0);
    case CityGame::Arcade: return Vec3(0, 0, 1);
    case CityGame::Chess:
    case CityGame::Draughts: return Vec3(0, 0, 1);
    default:               return Vec3(1, 0, 0);
    }
}
void CityGames::begin() {
    m_seed = m_seed * 1664525u + 1013904223u;
    menu = false; m_kept = false; m_from = -1; m_promo = -1; m_cursor = side ? 52 : 12; m_power = 0; m_held = true; m_side = m_high = m_clock = 0;
    m_aim = Vec3();
    if (m_game == CityGame::Chess) chess.begin(side == 0, strength, m_seed);
    if (m_game == CityGame::Draughts) { draughts.begin(side == 1, strength, m_seed); m_cursor = side ? 18 : 41; }
    if (m_game == CityGame::Darts) darts.begin(strength, side == 1, true, m_seed);
    if (m_game == CityGame::Pool) pool.begin(strength, side == 0, m_seed);
    if (m_game == CityGame::Arcade) { yard.begin(m_seed); pigeon.begin(m_seed); }
}

template <class B> void CityGames::keep(TableGame<B>& g, int won0) {
    if (g.end == TableEnd::None || m_kept) return;
    m_kept = fresh = true;
    ++records.value[g.winner > 0 ? won0 + g.strength : g.winner < 0 ? won0 + 4 : won0 + 3];
    sound(g.winner > 0 ? GameSound::Win : g.winner < 0 ? GameSound::Lose : GameSound::Blip);
}

void CityGames::update(const GamesFeed& f) {
    sounds.clear();
    if (m_game == CityGame::None || !(f.dt > 0)) return;
    using R = GameRecords;
    const float dt = std::min(f.dt, .1f);
    if (!f.button) m_held = false;
    const bool button = f.button && !m_held;
    switch (m_game) {
    case CityGame::Basketball: {
        const int made = hoop.made, thrown = hoop.thrown;
        hoop.update(dt, f.feet, f.aim, button, &sounds);
        records.value[R::HoopMade] = std::min(records.value[R::HoopMade] + hoop.made - made, kRows[R::HoopMade].most);
        records.value[R::HoopThrown] = std::min(records.value[R::HoopThrown] + hoop.thrown - thrown, kRows[R::HoopThrown].most);
        fresh |= hoop.made != made;
        if (records.best(R::HoopStreak, hoop.streak)) fresh = true;
        if (hoop.ended >= 0) {
            if (records.best(R::HoopRound, hoop.ended)) { fresh = true; hoop.word = "The best round yet"; hoop.said = 3; }
            sound(GameSound::Win);
            hoop.round = hoop.ended;
            hoop.ended = -1;
        }
        break;
    }
    case CityGame::Handball:
        wall.update(dt, f.feet, f.aim, button, &sounds);
        if (wall.hold != HandballGame::Hold::Rally) { const bool a = records.best(R::WallRally, wall.rally), b = records.best(R::WallScore, wall.score); fresh |= a || b; }
        break;
    case CityGame::Fishing: {
        FishFeed g;
        g.dt = dt; g.feet = f.feet; g.aim = f.aim; g.hold = button; g.hour = f.hour; g.rain = f.rain; g.fog = f.fog;
        g.open = waterAhead(f.feet, f.aim, rod.power);
        g.water = m_water ? m_water->heightAt(rod.floatAt.x, rod.floatAt.z) : -.35f;
        rod.update(g, &sounds);
        if (rod.caught >= 0) {
            GameRecords::Fish& k = records.fish[rod.caught];
            const int grams = (int)(rod.kilos * 1000);
            k.count = std::min(k.count + 1, 999999);
            k.grams = std::max(k.grams, grams);
            records.value[R::FishCaught] = std::min(records.value[R::FishCaught] + 1, kRows[R::FishCaught].most);
            records.best(R::FishHeaviest, grams);
            fresh = true;
            rod.caught = -1;
        }
        break;
    }
    case CityGame::Chess:
        if (!menu && !rules && chess.update(dt)) sound(GameSound::Piece);
        if (!menu) keep(chess, R::ChessWon0);
        break;
    case CityGame::Draughts:
        if (!menu && !rules && draughts.update(dt)) sound(GameSound::Piece);
        if (!menu) keep(draughts, R::DraughtsWon0);
        break;
    case CityGame::Darts:
        if (menu || rules) break;
        darts.update(dt, m_aim, m_keys, &sounds);
        for (GameSound& s : sounds) if (s.what == GameSound::Dart) s.at = kDarts;
        if (records.best(R::DartsVisit, darts.bestVisit)) fresh = true;
        if (darts.over && !m_kept) {
            m_kept = fresh = true;
            records.best(R::DartsCheckout, darts.checkout);
            records.value[R::DartsTons] = std::min(records.value[R::DartsTons] + darts.tons, kRows[R::DartsTons].most);
            if (darts.winner > 0 && (!records.value[R::DartsFewest] || darts.darts < records.value[R::DartsFewest])) records.value[R::DartsFewest] = darts.darts;
            if (!darts.alone) ++records.value[darts.winner > 0 ? R::DartsWon : R::DartsLost];
            sound(darts.winner > 0 ? GameSound::Win : GameSound::Lose);
        }
        break;
    case CityGame::Pool:
        if (menu || rules) break;
        pool.update(dt, &sounds);
        for (GameSound& s : sounds) s.at += kPool;
        if (records.best(R::PoolRun, pool.bestRun)) fresh = true;
        if (pool.turn == PoolGame::Turn::Over && !m_kept) { m_kept = fresh = true; ++records.value[pool.winner > 0 ? R::PoolWon : R::PoolLost]; sound(pool.winner > 0 ? GameSound::Win : GameSound::Lose); }
        break;
    default: break;                              // the cabinet runs in frame(), where its keys are
    }
    for (int i = 0; i < R::kKeys; ++i) records.value[i] = std::min(records.value[i], kRows[i].most);
}

void CityGames::show(PlayScene& s) const {
    switch (m_game) {
    case CityGame::Basketball:
        s.ball = true; s.ballKind = PlayScene::Ball::Basket; s.ballAt = hoop.ball.pos; s.ballAxis = hoop.ball.spin; s.ballTurn = hoop.spinTurn;
        s.net = true; s.netAt = hoop.hoop.ring; s.netSwing = hoop.netSwing;
        break;
    case CityGame::Handball:
        s.ball = true; s.ballKind = PlayScene::Ball::Hand; s.ballAt = wall.ball.pos; s.ballAxis = wall.ball.spin; s.ballTurn = wall.spinTurn;
        break;
    case CityGame::Fishing:
        s.rod = true; s.rodAt = rod.grip; s.rodTip = rod.tip; s.floatAt = rod.floatAt;
        break;
    case CityGame::Chess:
    case CityGame::Draughts: {
        s.board = true;
        s.boardAt = matTranslate(m_place);
        const bool c = m_game == CityGame::Chess, empty = menu;
        for (int i = 0; i < 64; ++i) s.men[i] = empty ? (int8_t)0 : c ? chess.board.at[i] : draughts.board.at[i];
        break;
    }
    case CityGame::Darts: s.dart = menu ? std::vector<Vec3>() : darts.stuck; break;
    case CityGame::Pool:
        s.pool = true;
        if (menu) break;
        for (int i = 0; i < 16; ++i) if (pool.table.ball[i].in) s.poolBall.push_back(Vec3(pool.table.ball[i].pos.x, (float)i, pool.table.ball[i].pos.z));
        if (pool.turn == PoolGame::Turn::Aim && pool.mine) { s.cueDir = pool.shot.dir; s.cueTip = pool.table.ball[0].pos - pool.shot.dir * (PoolTable::kR + .02f + .22f * m_power); }
        break;
    default: break;
    }
}
} // namespace pm
