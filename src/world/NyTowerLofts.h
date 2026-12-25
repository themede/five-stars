// NyTowerLofts.h - NEEDLE TRADES HALL in two files: the storeys and who rents them
// (NyTowerLofts.cpp), and the rooms where things are cut, sewn, pressed, trimmed and shown
// (NyTowerNeedle.cpp). A room is filled by a function that is given its floor.
#pragma once
#include "NyTowerFlat.h"

namespace pm { namespace nytower { namespace homes {

using Fill = void (*)(Fit& f);
void cuttingRoom(Fit& f);
void clothStore(Fit& f);
void sewingRoom(Fit& f);          // what is sewn changes with the storey
void threadStore(Fit& f);
void foreman(Fit& f);
void pressingRoom(Fit& f);
void finishing(Fit& f);
void packing(Fit& f);
void trimmingsShop(Fit& f);
void buttonStore(Fit& f);
void furSalon(Fit& f);
void furWorkshop(Fit& f);
void coldVault(Fit& f);
void hatBlocking(Fit& f);
void hatTrimming(Fit& f);
void hatShop(Fit& f);
void patternRoom(Fit& f);
void draughting(Fit& f);
void showroom(Fit& f);
void fittingRoom(Fit& f);
void sampleRoom(Fit& f);
void unionHall(Fit& f);
void unionOffice(Fit& f);
void duesWindow(Fit& f);
void danceStudio(Fit& f);
void smallStudio(Fit& f);
void changingRoom(Fit& f);
void vacant(Fit& f);

// Pieces the ground floor and the designer's loft borrow.
void coatRail(Storey& k, const Face& f, float half, uint32_t seed);
void mannequin(Storey& k, const Vec3& foot, float turn, const Vec3& cloth, int kind);              // 0 a coat, 1 a gown, 2 a suit

} } } // namespace pm::nytower::homes
