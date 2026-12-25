// =============================================================================
//  CityGames.h - what there is to play in New York.
//
//  In the street, with the player on his own feet: basketball at the courts, handball
//  against the wall on Pier 19, a rod off any pier. The left button is the game's
//  then - held and let go - and the view is the aim.
//  At a table, with a screen: chess and draughts in the park, darts, pool and the
//  cabinet in the Slip Tavern. The player stands still and the pointer is his.
//
//      offer()    what F would do here         start()   does it
//      update()   every frame while playing    frame()   draws, and reads the screen
//      show()     the balls, the men, the darts and the rod for the world
//
//  Records are kept as text; a damaged one loses the lines that are damaged.
// =============================================================================
#pragma once
#include <memory>
#include <string>
#include <vector>
#include "../render/DevUI.h"
#include "../world/NyPlay.h"
#include "CityGamesArcade.h"
#include "CityGamesBall.h"
#include "CityGamesChess.h"
#include "CityGamesDarts.h"
#include "CityGamesFish.h"
#include "CityGamesPool.h"
#include "JobBoard.h"

namespace pm {
class StandTops;
class Water;

enum class CityGame : int { None = 0, Basketball, Handball, Fishing, Chess, Draughts, Darts, Pool, Arcade, Count };
const char* cityGameName(CityGame g);

struct GameRecords {
    enum Key : int { HoopStreak = 0, HoopRound, HoopMade, HoopThrown, WallRally, WallScore, FishCaught, FishHeaviest,        // heaviest in grams
                     ChessWon0, ChessWon1, ChessWon2, ChessDrawn, ChessLost, DraughtsWon0, DraughtsWon1, DraughtsWon2, DraughtsDrawn, DraughtsLost,
                     DartsWon, DartsLost, DartsVisit, DartsCheckout, DartsTons, DartsFewest, PoolWon, PoolLost, PoolRun, Switchyard, PigeonPost, kKeys };
    int value[kKeys] = {};
    struct Fish { int count = 0, grams = 0; } fish[kFish];
    bool best(Key k, int v) { if (v <= value[k]) return false; value[k] = v; return true; }
    int  kinds() const { int n = 0; for (const Fish& f : fish) n += f.count > 0; return n; }
    std::string save() const;
    bool load(const std::string& text);          // false when it is not such a text; what can be read is
};

struct GamesFeed {
    float dt = 0;
    Vec3  feet, aim;                             // the view's direction
    bool  button = false;                        // left, held
    float hour = 12, rain = 0, fog = 0;
};
struct GamesInput {
    DevUIInput ui;                               // the pointer, arrows, Enter; Shift (navFast) steadies a dart
    bool back = false;                           // Esc
    bool rules = false;                          // Tab
    bool again = false;                          // R: a round at the hoop, a new game at a table
};

class CityGames {
public:
    void init(const std::vector<NewYork::Solid>& solids, const Water* water, const StandTops* tops);

    bool offer(const Vec3& feet, const Vec3& aim, char* out, int n) const;
    bool start(const Vec3& feet, const Vec3& aim, uint32_t seed);
    void stop();
    CityGame playing() const { return m_game; }
    bool screen() const { return m_game >= CityGame::Chess; }     // give it the pointer; the player stands
    Vec3 face() const;                                            // which way he looks meanwhile

    void update(const GamesFeed& f);
    // `top`: the first free pixel at the right edge. The street games' small panel, or the whole screen.
    void frame(DevUI& ui, const GamesInput& in, float w, float h, float top, float dt);
    void show(PlayScene& s) const;

    GameRecords records;
    bool        fresh = false;                                    // records have changed: save them, and set it back
    GameSounds  sounds;                                           // of this frame; at() is in the world

    // For the tests, and for a look.
    HoopGame hoop;
    HandballGame wall;
    FishGame rod;
    TableGame<ChessBoard> chess;
    TableGame<DraughtsBoard> draughts;
    DartsGame darts;
    PoolGame pool;
    SwitchyardGame yard;
    PigeonGame pigeon;
    const std::vector<Hoop>& hoops() const { return m_hoops; }
    bool rules = false, menu = true;                              // the rules' page; the page before a game
    int  strength = 1, side = 0, cabinet = 0;                     // what is picked on it; side 1 is black, or second
    std::vector<JobMark>* trace = nullptr;

private:
    struct Page;                                                  // CityGamesDraw.h
    void begin();
    void menuPage(Page& p, const GamesInput& in);
    void rulesPage(Page& p);
    void street(JobPen& p, float top, const GamesInput& in);
    void board(Page& p, const GamesInput& in);
    void dartsPage(Page& p, const GamesInput& in, float dt);
    void poolPage(Page& p, const GamesInput& in, float dt);
    void arcadePage(Page& p, const GamesInput& in, float dt);
    template <class B> void boardGame(Page& p, const GamesInput& in, TableGame<B>& g);
    template <class B> void keep(TableGame<B>& g, int won0);
    bool waterAhead(const Vec3& feet, const Vec3& aim, float power) const;
    bool atRail(const Vec3& feet, const Vec3& aim) const;
    void sound(GameSound::What w, float hard = .5f) { if (sounds.size() < 64) sounds.push_back({ w, m_place, hard }); }

    CityGame m_game = CityGame::None;
    std::vector<Hoop> m_hoops;
    std::vector<Vec3> m_tables;                                   // the middles of the chess boards
    const Water* m_water = nullptr;
    const StandTops* m_tops = nullptr;
    Vec3  m_place;                                                // of what is being played on
    uint32_t m_seed = 1;
    int   m_from = -1, m_cursor = 12, m_promo = -1, m_row = 0;    // the square picked up, the keys' square, where a pawn is to be promoted
    bool  m_kept = false, m_held = false, m_keys = false;
    float m_power = 0, m_clock = 0, m_mx = -1, m_my = -1;
    float m_side = 0, m_high = 0, m_turn = 0;                     // pool: where the tip is; darts: how the keys push the aim
    Vec3  m_aim;
};

} // namespace pm
