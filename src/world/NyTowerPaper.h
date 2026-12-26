// NyTowerPaper.h - what the two files of the newspaper's tower share: NyTowerPaper.cpp
// (the rule, the newsrooms, the floors let to others, the owner) and NyTowerPress.cpp
// (where the paper is made: presses, type, pictures, drawings, clippings).
#pragma once
#include "NyTowerDen.h"

namespace pm { namespace nytower {

struct PaperLooks {
    RoomLook hall, lobby, stair, tiled;              // the ways and the core
    RoomLook news, office, works, plain, dark, rich, home;
    DoorSpec door, steel, fine;
};
const Vec3 kInkGreen(.10f, .19f, .15f), kNewsprint(.62f, .59f, .50f), kInk(.035f, .035f, .04f), kZinc(.40f, .42f, .43f);

// ---- things a newspaper is full of (NyTowerPress.cpp) ----
void typewriter(Storey& k, const Face& typist, float x, float y, float d);       // the face looks at who types
void teleprinter(Storey& k, const Face& f, float x);                            // against a wall
void proofs(Storey& k, const Face& f, float x0, float x1, float y, uint32_t seed);    // tomorrow's pages, pinned in a row
void frontPage(Mesh& m, const Face& f, float cx, float y, float wide, float d, const char* head, uint32_t seed);
void drawingBoard(Storey& k, const Face& f, const char* what, int sheet);       // who draws stands or sits at the face's front
void lightTable(Storey& k, const Face& f, float wide);
void proofPile(Storey& k, const Face& f, float x, float d, int thick);          // tied papers on the floor

// ---- the floors where it is made ----
void pressFloor(Storey& k, const PaperLooks& l, const Ring& r);
void composingFloor(Storey& k, const PaperLooks& l, const Ring& r);
void pictureFloor(Storey& k, const PaperLooks& l, const Ring& r);
void artFloor(Storey& k, const PaperLooks& l, const Ring& r);
void morgueFloor(Storey& k, const PaperLooks& l, const Ring& r);

// What the player's work is called by its number.
enum PaperStory { kStoryCity = 1, kStorySport, kStoryFeature, kStoryLetter, kStoryClue, kStoryLeader, kStoryMagazine, kStoryAd };

} } // namespace pm::nytower
