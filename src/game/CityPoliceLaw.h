// =============================================================================
//  CityPoliceLaw.h - what is forbidden, how much they mind, what it costs.
//
//  Every act has a grade, the stars it is worth when it is known: 1 a word and a fine,
//  2 a run and the cells, 3 cars, 4 a helicopter, 5 everybody. Charges are kept until he
//  has paid or sat for them; acts that are only an officer's business (a red light, a
//  bottle thrown in the gutter) are nothing when no officer looks.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "../core/Math.h"

namespace pm {

enum class PoliceAct : uint8_t {
    Jaywalk = 0, Litter, FareDodge, Nuisance, Trespass,
    RedLight, Speeding, WrongWay, PavementDrive, Bump, HitAndRun,
    Brandish, Shot, Assault, Robbery, CarTheft, Damage, Blast, Murder,
    HitOfficer, KillOfficer, Resist, Flight, Bribe,
    Count
};
constexpr int kPoliceActs = (int)PoliceAct::Count;

struct PoliceActInfo {
    const char* key;             // for the save
    const char* name;            // on a charge sheet: "driving on the pavement"
    const char* said;            // on the radio and the telephone: "somebody driving on the pavement"
    int   grade;                 // 1..5
    float weight;                // how much several of them add up to
    int   fine;                  // dollars
    float hours;                 // in the cell, when he does not pay
    int   bail;                  // 0: a fine is enough
    float heard;                 // metres it is heard, whether seen or not
    float call;                  // how likely somebody who saw it rings up, 0..1; 0: only officers mind
    bool  wheels;                // done with a car: the car is described first
    const char* warned;          // what an officer says about it when it is the first time
};
const PoliceActInfo& policeAct(PoliceAct a);
PoliceAct policeActByKey(const std::string& key);           // Count: no such act

struct PoliceCharge { PoliceAct act = PoliceAct::Nuisance; int times = 1; float worst = 1.0f; };

// What they have on him.
class PoliceFile {
public:
    std::vector<PoliceCharge> charges;
    int  arrests = 0, warnings = 0, fines = 0;              // of old, and they remember
    int  owed = 0;                                          // dollars fined and not paid
    int  lastDay = -100;                                    // when he was last let go

    void add(PoliceAct a, float severity);
    int  grade() const;                                     // 0..5: the worst, and one more when there is a lot of it
    int  fine() const;                                      // dollars for all of it
    int  bail() const;                                      // 0: none needed
    float hours() const;                                    // when he sits it out
    bool worse(PoliceAct a) const;                          // than anything there yet
    std::string words(int most = 3) const;                  // "assault, two shots fired and a stolen car"
    void clear() { charges.clear(); }
};

// What somebody has seen of him, and what an officer knows him by.
struct PoliceLook {
    int  coat = -2;                                         // -2: not known; -1: what he came in; 0..11
    bool car = false;
    int  paint = 0;
    uint32_t plate = 0;
    bool face = false;                                      // somebody was near enough
    float sure = 0.0f;                                      // 0..1: how good the description is
    bool any() const { return coat > -2 || car || face; }
    void learn(const PoliceLook& o);
};
std::string policeDescribe(const PoliceLook& l);            // "a man in a red jacket, in a white car"

} // namespace pm
