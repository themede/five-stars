// NyTowerStudio.h - what the two files of Beacon Studios share: NyTowerStudio.cpp (the rule,
// everything with a camera in it, who makes and sells it) and NyTowerRecords.cpp
// (everything one only hears: radio, records, tape, rehearsal).
#pragma once
#include "NyTowerDen.h"

namespace pm { namespace nytower {

struct StudioLooks {
    RoomLook hall, lobby, stair, tiled;
    RoomLook stage, booth, live, office, work, plain, rich, green;
    DoorSpec door, heavy, fine;
};
const Vec3 kBeacon(.62f, .27f, .05f), kBeaconBlue(.05f, .12f, .20f), kStageBlack(.035f, .036f, .042f), kFelt(.17f, .15f, .14f);

enum StudioShow { kShowTalk = 1, kShowKitchen, kShowQuiz, kShowNews, kShowRadio, kShowPlay };

// ---- machines with small lamps on them (NyTowerRecords.cpp) ----
void onAir(Storey& k, const Face& f, float x, float y, bool lit, const char* text = "ON AIR");
void mixingDesk(Storey& k, const Face& f, float wide, int channels);             // the face looks at who mixes
void tapeMachine(Storey& k, const Face& f, float x);                            // two reels, against a wall
void gearRack(Storey& k, const Face& f, float x, uint32_t seed);
void softWall(Storey& k, const Face& f, float x0, float x1, const Vec3& a, const Vec3& b);     // panels that drink the sound
void goldDiscs(Storey& k, const Face& f, float x0, float x1, float y);
void barreMirror(Storey& k, const Face& f, float x0, float x1);

void radioFloor(Storey& k, const StudioLooks& l, const Ring& r);
void recordFloor(Storey& k, const StudioLooks& l, const Ring& r);
void masteringFloor(Storey& k, const StudioLooks& l, const Ring& r);
void rehearsalFloor(Storey& k, const StudioLooks& l, const Ring& r);
void tapeFloor(Storey& k, const StudioLooks& l, const Ring& r);
void voiceFloor(Storey& k, const StudioLooks& l, const Ring& r);

} } // namespace pm::nytower
