// =============================================================================
//  CityPoliceWords.h - what the services say, to each other, to the town, on the air.
//
//  Six tempers of officer say the same thing six ways: one is kind, one is tired, one
//  cannot leave a joke alone. A line is a text, the moment it answers to and the tempers
//  it suits; the choice prefers what has been longest unsaid. Talk between two is a
//  PoliceChat, a handful of lines in turn.
//
//  In a line {name} is who is spoken to or of, {street} and {corner} where, {way} a
//  heading, {what} an offence, {look} a description, {unit} who speaks on the radio,
//  {n} a number, {cash} an amount. ASCII only: the font has nothing else.
//
//      WordsMan     an officer on the street: to the player, to whoever runs
//      WordsHouse   the desk, the cell, the papers          WordsPairs   two on a beat
//      WordsRadio   dispatch and answers                    WordsTown    everybody else
// =============================================================================
#pragma once
#include <cstdint>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

namespace pm {

enum class PoliceTemper : uint8_t { Kind = 0, Tired, Funny, Strict, Keen, Dry, Count };
constexpr int kPoliceTempers = (int)PoliceTemper::Count;
namespace policetemper {
constexpr uint8_t bit(PoliceTemper t) { return (uint8_t)(1u << (int)t); }
constexpr uint8_t kind = 1, tired = 2, funny = 4, strict = 8, keen = 16, dry = 32, any = 63, soft = kind | funny | tired, hard = strict | keen | dry;
}

enum class PoliceSay : uint8_t {
    // an officer to the player
    Hello = 0, HelloKnown, HelloLate, HelloRain, Directions, NotNow,
    WordStop, WordStopAgain, WordCar, WordWhat, Warn, WarnLast, Fine, FineBroke, WordBye, Excuse, BackTalk, BribeNo,
    PocketGun, DropGun, DropGunLast, StunWarn, StunHit,
    // after him
    Spotted, Stop, ChaseOn, Puff, GiveOut, Lost, Flank, Block, Behind, Stairs, Crowd, CarRun, Gotcha, Cuff, Loose, LeadOff,
    Comb, CombDoor, CombAsk, CombJoke, CombNothing, SameMan, NotHim, GiveUp, Hurt, ManDown,
    // the house
    DeskHello, DeskAgain, DeskCharge, DeskPay, DeskPoor, DeskCell, DeskFriend, DeskBribe, DeskBye, CellTalk, CellWake,
    // on a beat, to the town
    BeatMorning, BeatNight, BeatShop, BeatChild, BeatTourist, BeatDoor, PostBored, RideHorse, RideHello,
    TicketWrite, TicketSorry, TowSay, StopDriver, StopLicence, StopLet, StopFine,
    ThiefCatch, ThiefCuff, DrunkTalk, BrawlStop, PaintTalk, LostTalk, HustleOff, SleepTalk, NoiseTalk, VendorTalk,
    // others
    CallerHello, CallerSees, CallerWhere, CallerEnd, CallerScared,
    MedicHere, MedicAsk, MedicWork, MedicLift, MedicGood, MedicJoke, HurtSay, HurtThanks,
    FireArrive, FireHydrant, FireCheck, FireAlarm, FireFalse, FireDone, FireHose,
    DriverSorry, DriverAngry, DriverLate, ThiefSay, ThiefRun, VictimSay, DrunkSay, BrawlSay, PaintSay, ChildSay, ParentSay, HustleSay, SleepSay, NoiseSay, VendorSay, TouristAsk, TouristThanks,
    // the air
    AirCall, AirCallFar, AirLook, AirAnswer, AirSee, AirChase, AirDown, AirCar, AirCarSee, AirLost, AirArea, AirSearch, AirNothing, AirCopterUp, AirCopterSee, AirCopterLost,
    AirBlock, AirBlockSet, AirArrest, AirOff, AirManDown, AirMedic, AirFire, AirIdle, AirIdleAnswer, AirArmed, AirSubway, AirShop, AirPark, AirKnown,
    Count
};
constexpr int kPoliceSays = (int)PoliceSay::Count;

struct PoliceLine { PoliceSay on; uint8_t who; const char* text; };
struct PoliceChat { uint8_t a, b; uint8_t when; std::vector<const char*> says; };     // a speaks first
namespace policewhen { enum : uint8_t { any = 0, day = 1, night = 2, wet = 4, cold = 8, medics = 16, firemen = 32, riders = 64 }; }

typedef std::vector<std::pair<const char*, std::string>> PoliceSlots;

class PoliceWords {
public:
    PoliceWords();
    // Empty when nobody of this temper has a word for it.
    std::string say(PoliceSay on, PoliceTemper who, uint32_t& rng, const PoliceSlots& slots = {});
    const PoliceChat* chat(PoliceTemper a, PoliceTemper b, uint8_t now, uint32_t& rng);
    static std::string fill(const char* text, const PoliceSlots& slots);

    const std::vector<PoliceLine>& lines() const { return m_lines; }
    const std::vector<PoliceChat>& chats() const { return m_chats; }
    int unsaid(PoliceSay on, PoliceTemper who) const;                       // how many lines there are to choose among
    static const char* surname(uint32_t seed);                                // of an officer
    static float lasts(const std::string& text);                              // seconds it takes to read

private:
    std::vector<PoliceLine> m_lines;
    std::vector<PoliceChat> m_chats;
    std::vector<uint32_t> m_said, m_chatted;                                 // when each was last heard, counting lines
    std::vector<std::vector<int>> m_by;                                      // by PoliceSay
    uint32_t m_count = 1;
};

// Each file of words adds its own.
void policeWordsMan(std::vector<PoliceLine>& all);
void policeWordsChase(std::vector<PoliceLine>& all);
void policeWordsHouse(std::vector<PoliceLine>& all);
void policeWordsBeat(std::vector<PoliceLine>& all);
void policeWordsTown(std::vector<PoliceLine>& all);
void policeWordsCare(std::vector<PoliceLine>& all);
void policeWordsRadio(std::vector<PoliceLine>& all);
void policeWordsPairs(std::vector<PoliceChat>& all);

} // namespace pm
