// =============================================================================
//  Save.h - a snapshot of the bits that must survive a quit.
//
//  The rest of the engine already knew how to be in a state: a character has
//  feet and a facing, the weather has a kind and a clock, the car has a spot.
//  Nothing wrote any of that down. Closing the window threw the day away, and
//  `-shot` could not come back to the same frame tomorrow.
//
//  This is a TEXT snapshot, not a dump of every subsystem. The format is
//  versioned lines so a newer field can be added without breaking an older
//  file, and so a test can read what it wrote without opening D3D. Binary
//  would hide a bad write; a missing `feet` line is obvious.
//
//  Nothing here knows about Window, Renderer or files besides the path it is
//  handed. The game fills a WorldSave from live objects and writes it; on
//  load it applies the numbers back. That is the whole contract.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "../core/Math.h"

namespace pm {

struct WorldSave {
    static constexpr int kVersion = 1;

    Vec3  feet;
    float yaw = 0.0f;
    float clockHours = 12.0f;     // 0..24, the same clock the lighting reads
    int   weather = 0;            // WeatherKind as int, so this header stays thin
    float windDirDeg = 0.0f;
    int   carKind = 0;
    Vec3  carPos;
    float carYaw = 0.0f;
    bool  driving = false;
    int   weapon = 1;             // 0 unarmed, 1..6 the kit
    int   mag = 0;
    int   reserve = 0;
    float health = 100.0f;
    bool  woman = false;          // optional v1 field, older snapshots use the man
    bool  timesSquare = false;    // old snapshots were taken in the Village
    bool  newYork = false;        // optional too: a snapshot from the large district
    float tan[2][5] = { { -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1 } };   // man, woman: SkinState::tan by region; -1 in older snapshots
    std::string body[2];          // the man's and the woman's, FitLife::text(); empty in older snapshots
    std::vector<std::string> parts;  // "3  1 0 3 0 0 2  1 0 3 0 0 2": a CarKind and its TuneSet::text(); empty in older snapshots
    std::vector<std::string> wear;   // "man top tee_crew 3", see Wardrobe.h; empty in older snapshots
};

// Writes `s` to `path`. False on I/O failure; `error` says why.
bool saveWorld(const char* path, const WorldSave& s, std::string& error);

// Reads `path` into `out`. Unknown keys are ignored (forward compatible).
// A missing required field, a bad magic or a newer version is an error.
bool loadWorld(const char* path, WorldSave& out, std::string& error);

// Default on-disk name next to the executable.
const char* defaultSaveName();

} // namespace pm
