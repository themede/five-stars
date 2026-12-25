// NyTowerBelvoir.h - THE BELVOIR in three files: who lives there and how the storeys are
// divided (NyTowerBelvoir.cpp), what stands only in their rooms (NyTowerBelvoirRooms.cpp),
// and what all of them share downstairs (NyTowerBelvoirHouse.cpp).
#pragma once
#include "NyTowerFlat.h"

namespace pm { namespace nytower { namespace homes {

enum class Owner { Collector, Widow, Banker, Pianist, Away, Painter, Explorer, Doctor, Count };

// The rooms a flat of three hundred metres has and one of sixty has not. `name` says which:
// "Music room", "Library", "Gallery", "Studio", "Map room", "Card room", "Winter garden",
// "Wine store", "Dressing room", "Pantry", "Laundry". False: none of these.
bool grandRoom(Fit& f, const char* name, Owner who, const Taste& t, const People& p);
// A flat shut up for the season: everything under dust sheets.
void sheeted(Storey& k, const Flat& f, const Taste& t);
// Stripped to the brick and half put together again.
void stripped(Storey& k, const Flat& f, const Taste& t);

Storey::Services belvoirServices(Storey& k);
RoomLook belvoirHall();
void belvoirGround(Storey& k);
void belvoirClub(Storey& k);

} } } // namespace pm::nytower::homes
