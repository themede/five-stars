// TalesFeed.h - what the tales want to know from the games and the ferry. By itself, so
// that Tales.h knows of neither. Used once, where the feed is filled.
#pragma once
#include "CityGames.h"
#include "CityRides.h"
#include "Tales.h"

namespace pm {

// All that was ever played and won: the tales only look at how much it grows.
inline void taleGames(TaleFeed& f, const GameRecords& r) {
    using K = GameRecords;
    auto set = [&](TaleGame g, int won, int lost) { f.won[(int)g] = won; f.played[(int)g] = won + lost; };
    set(TaleGame::Chess, r.value[K::ChessWon0] + r.value[K::ChessWon1] + r.value[K::ChessWon2], r.value[K::ChessLost] + r.value[K::ChessDrawn]);
    set(TaleGame::Draughts, r.value[K::DraughtsWon0] + r.value[K::DraughtsWon1] + r.value[K::DraughtsWon2], r.value[K::DraughtsLost] + r.value[K::DraughtsDrawn]);
    set(TaleGame::Darts, r.value[K::DartsWon], r.value[K::DartsLost]);
    set(TaleGame::Pool, r.value[K::PoolWon], r.value[K::PoolLost]);
    set(TaleGame::Hoops, r.value[K::HoopMade], 0);        // every ball that went in
    set(TaleGame::Fishing, r.value[K::FishCaught], 0);
}
inline void taleRide(TaleFeed& f, const CityRide& r) { f.ferry = r.aboard() && r.kind == CityRide::Kind::Ferry; }

} // namespace pm
