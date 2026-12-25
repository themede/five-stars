// =============================================================================
//  SoulSay.h - how it is put into words.
//
//  Nobody here has a line to say. There is something to be said - that Tony has lost his
//  job, that it was on Tuesday, that Ann says so and that it serves him right - and a voice
//  to say it in, short or long-winded, sour or kind, of twelve or of eighty. A phrase is a
//  mould:
//
//      "{You heard|Did you hear}? <Who> [have] {lost the job|been let go}<at>. <src>"
//
//      {a|b|c}   one of them, and they may lie one in another; a side may be empty
//      <slot>    filled from the thing that is spoken of: SoulCtx
//      [verb]    made to agree with <who>: be, was, have, do, or any other in its plain form
//
//  What has been used lately is used last. A whole line that has been heard is not heard
//  again while anybody could remember it.
// =============================================================================
#pragma once
#include <cstdint>
#include <deque>
#include <string>
#include <unordered_map>
#include <vector>
#include "SoulYou.h"

namespace pm {

namespace soulvoice {
constexpr uint32_t any = 0, kid = 1, young = 2, old = 4, curt = 8, chatty = 16, sour = 32, warm = 64, slang = 128, formal = 256, funny = 512, nervy = 1024;
// ... and what they do all day
constexpr uint32_t office = 1u << 12, hands = 1u << 13, shop = 1u << 14, food = 1u << 15, care = 1u << 16, teach = 1u << 17, street = 1u << 18, art = 1u << 19, trades = 0xFFu << 12;
}

enum class SoulOn : uint8_t {
    // to begin and to end
    Hello = 0, HelloLate, HelloKin, HelloCool, HowAre, FineGood, FineSo, FineBad, FineIll, FineTired, FineHungry, FineBroke, FineAngry, FineAfraid, FineSad, FineLove, Off, OffLate, Bye, ByeCool,
    // news
    Ask, Lead, Nothing, Src, SrcSaw, SrcAir, Judge, JudgeGood, JudgeMine, Wow, WowGood, Pity, Doubt, Knew, NoLike, NoNotMe, Sorry, Swear, Advice, Shun,
    // what else there is
    Rain, Hot, Cold, Snow, Fair, Money, Work, WorkBad, Kids, Memory, Plan, Late, Dinner,
    // between two
    DateAsk, DateYes, DateNo, DateRemind, OweAsk, OweSorry, Thanks, Love, LoveBack,
    Row, RowDebt, RowStood, RowTold, RowJealous, RowHome, RowBack, RowEnd, MakeUp, MakeUpYes, MakeUpNo,
    // alone, under the breath
    MutterLate, MutterShut, MutterMoney, MutterHappy, MutterSad, MutterAngry, MutterCold, MutterHungry, MutterPlan,
    // on the telephone
    PhoneHello, PhoneWhere, PhoneBye,
    // to the player
    YouHello, YouHelloKnown, YouHelloFond, YouHelloAfraid, YouHelloGrudge, YouHelloSour, YouWho, YouFine, YouOff, YouNews, YouNoNews, YouNotTell, YouThanks, YouGrudge, YouAfraid, YouSorryYes, YouSorryNo, YouSorryWhat, YouPraise, YouPraiseSour,
    YouInsult, YouName, YouNameAgain, YouRumour, YouLooks, YouSaw, YouSawNot, YouSawFraid, YouAsked, YouBye, YouEnough, YouKnow, YouKnowNot, YouLocal, YouJob, YouAdvice, YouLetGo,
    // about him, to somebody else
    ThereHeIs, ThereGood, ThereBad,
    // the tales themselves, in the order of SoulTale
    Tale,
    Count = Tale + kSoulTales
};
constexpr int kSoulOns = (int)SoulOn::Count;

struct SoulPhrase { const char* text; uint32_t who = 0; };             // who: any of these voices; 0: everybody
struct SoulSheet { SoulOn on; std::vector<SoulPhrase> lines; };
const std::vector<SoulSheet>& soulSheetsTales();                       // SoulSayTales.cpp
const std::vector<SoulSheet>& soulSheetsTalk();                        // SoulSayTalk.cpp
const std::vector<SoulSheet>& soulSheetsRow();                         // SoulSayRow.cpp
const std::vector<SoulSheet>& soulSheetsYou();                         // SoulSayYou.cpp
const std::vector<SoulSheet>& soulSheetsLife();                        // SoulSayLife.cpp

struct SoulCtx {
    int  me = kSoulNobody, you = kSoulNobody;
    int  who = kSoulNobody, whom = kSoulNobody, place = -1;
    double at = -1e9;                    // when it was
    float  sum = 0.0f;
    int    from = kSoulNobody;           // who has said so
    SoulLooks looks;
    SoulAim aim = SoulAim::None;
    std::string extra;                   // <x>
    bool named = false;                  // <who> has just been spoken of: "he" will do
    bool plain = false;                  // the place by its name, not "work" or "our place"
    bool heard = false;                  // has it from somebody: did not eat there himself
    bool bare = false;                   // <whom> by the name alone: "my girlfriend" is what is being told
};

class SoulSay {
public:
    void init(const Souls& souls, const SoulYou* you, uint32_t seed = 0x5A7u);
    void clock(double seconds) { m_now = seconds; }

    std::string line(SoulOn on, const SoulCtx& c);                     // "" when there is nothing to say on it
    std::string tale(const SoulFact& f, const SoulBelief& b, int me, int you);        // the news and nothing else
    static SoulCtx of(const SoulFact& f, const SoulBelief& b, int me, int you);

    // ---- the parts, for whoever wants them ----
    uint32_t voice(int soul) const;
    std::string person(int who, int me, int you, const SoulLooks& l, bool object, uint32_t n) const;       // "my sister", "Ann from the bakery", "some fellow in a red jacket"
    std::string placeName(int place, int me, int you) const;           // "Rosa's", "the church": with "the", without "at"
    std::string when(double at) const;                                 // "this morning", "on Tuesday"
    std::string expand(const char* text, const SoulCtx& c, uint32_t& rng) const;
    static const char* verb(const std::string& plain, int person_, std::string& keep);                     // person_: 0 I, 1 you, 2 he

    size_t phrases() const { return m_phrases; }
    double lasts(const std::string& t) const { return 1.3 + 0.055 * (double)t.size(); }                    // to read it
    struct Counts { long long lines = 0, again = 0, none = 0; } counts;

private:
    const Souls* m_souls = nullptr;
    const SoulYou* m_you = nullptr;
    uint32_t m_rng = 1;
    double   m_now = 0.0;
    size_t   m_phrases = 0;
    std::vector<std::vector<SoulPhrase>> m_on;
    std::unordered_map<const char*, double> m_used;
    std::deque<uint64_t> m_said;                                       // the last few hundred whole lines
    std::unordered_map<uint64_t, int> m_saidSet;
};

const char* soulCoatName(int coat);      // "red jacket"
const char* soulPaintName(int paint);
std::string soulMoney(float dollars);    // "forty dollars"

} // namespace pm
