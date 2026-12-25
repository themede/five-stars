// =============================================================================
//  ChatterWords.h - everything the light people say, and the choice among it.
//
//  The words are sheets: a list of lines with one heading that says who may say them
//  and when. A line is chosen among all that fit the moment, those longest unheard
//  first; what was heard within the last `rest` seconds is not to be had at all.
//
//  In a line {here} is the name of the street or square one stands in, {time} the
//  hour as people say it. All text is ASCII, the font has nothing else.
//
//    ChatterSheetsShock    bumps, guns, crashes, sirens, somebody down
//    ChatterSheetsSelf     each type's own remarks, by themselves
//    ChatterSheetsTown     weather, hours, quarters, news, street cries
//    ChatterSheetsReply    answers to the player, and round about directions
//    ChatterPairs*         two who talk      ChatterCalls   half of a telephone call
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace pm {

enum class ChatType : uint8_t {
    Office = 0, Tourist, OldLady, OldMan, Student, Builder, Nurse, Hustler, Cabby, Parent, Artist, Waiter, Courier, Doorman, Count
};
constexpr int kChatTypes = (int)ChatType::Count;
namespace chatwho {
constexpr uint32_t bit(ChatType t) { return 1u << (int)t; }
constexpr uint32_t office = bit(ChatType::Office), tourist = bit(ChatType::Tourist), oldLady = bit(ChatType::OldLady), oldMan = bit(ChatType::OldMan),
    student = bit(ChatType::Student), builder = bit(ChatType::Builder), nurse = bit(ChatType::Nurse), hustler = bit(ChatType::Hustler),
        cabby = bit(ChatType::Cabby),
    parent = bit(ChatType::Parent), artist = bit(ChatType::Artist), waiter = bit(ChatType::Waiter), courier = bit(ChatType::Courier),
        doorman = bit(ChatType::Doorman);
constexpr uint32_t any = (1u << kChatTypes) - 1u;
constexpr uint32_t old = oldLady | oldMan;
constexpr uint32_t local = any & ~tourist;
constexpr uint32_t rough = builder | cabby | hustler | courier;
constexpr uint32_t mild = any & ~rough;
}

// What a line answers to.
enum class ChatOn : uint8_t {
    Bump = 0, BumpAgain, Stare, Rush, Block, Gun, HandsUp, Shot, ShotFar, Fist, Crash, CrashFar, Driver, Siren, Horn, Rain, PavementCar,
    Down, HelpUp, Ambulance, Music, Famous, Police, Film, CallPolice, HangUp, Safe,
    Self, Sky, Hour, Quarter, News, Cry,
    Hello, HelloSour, Praise, PraiseSour, Insult, InsultHard, Enough, Bye,
    WayStart, WayEnd, WayLost, WayRiver, WayHere, WayJoke, WayAlone, Count
};
constexpr int kChatOns = (int)ChatOn::Count;

namespace chatsky { enum : uint8_t { any = 0, fair = 1, rain = 2, snow = 4, cold = 8, hot = 16, wind = 32, dry = 64 }; }
// Where. The river's west bank first, then Kings.
namespace chatat {
enum : uint16_t { any = 0, village = 1, midtown = 2, east = 4, west = 8, uptown = 16, yards = 32, river = 64, park = 128,
                  cooperage = 256, heights = 512, plaza = 1024, breakwater = 2048, el = 4096,
                  city = village | midtown | east | west | uptown | yards | river | park, kings = cooperage | heights | plaza | breakwater };
}
uint16_t chatQuarter(float x, float z);

struct ChatWhen {
    uint8_t  sky = chatsky::any;       // any one of these
    float    from = 0.0f, to = 24.0f;  // may go over midnight
    uint16_t at = chatat::any;
    const char* news = nullptr;        // a fact that must be known, and is what the line is about
};
struct ChatSheet { ChatOn on; uint32_t who; ChatWhen when; std::vector<const char*> lines; };
// Two who talk: the first line is a's, the next b's, and so on. For a call, only the one here.
struct ChatScript { uint32_t a, b; ChatWhen when; std::vector<const char*> lines; };

const std::vector<ChatSheet>&  chatSheetsShock();
const std::vector<ChatSheet>&  chatSheetsSelf();
const std::vector<ChatSheet>&  chatSheetsTown();
const std::vector<ChatSheet>&  chatSheetsReply();
const std::vector<ChatScript>& chatPairsTown();
const std::vector<ChatScript>& chatPairsLife();
const std::vector<ChatScript>& chatPairsNews();
const std::vector<ChatScript>& chatCalls();

// The moment, as far as it matters for what one says.
struct ChatMoment {
    uint32_t who = chatwho::any;       // one bit
    uint8_t  sky = 0;                  // all that are true
    float    hour = 12.0f;
    uint16_t at = 0;
    double   seconds = 0.0;
};

class ChatterWords {
public:
    struct Line { const char* text; ChatOn on; uint32_t who; const ChatWhen* when; };
    struct Script { const ChatScript* s; bool phone; };

    ChatterWords();
    const std::vector<Line>&   lines() const { return m_lines; }
    const std::vector<Script>& scripts() const { return m_scripts; }

    // A number of lines() that fits, or -1 when all that fit have been heard lately.
    // `random` 0..1. It counts as heard from now on.
    int pick(ChatOn on, const ChatMoment& m, float random);
    // The same for a talk of two, or for a call.
    int pickScript(bool phone, uint32_t a, uint32_t b, const ChatMoment& m, float random);
    // The city has heard of something. `fresh`: just now, and everybody talks about it.
    void news(const std::string& fact, bool known, bool fresh, double seconds);
    // Every fact some line waits for.
    const std::vector<std::string>& facts() const { return m_facts; }

    double rest = 2700.0;              // seconds before a line is said again
    double restShort = 420.0;          // ... of the cries of somebody who is frightened, or sells pretzels

    std::string save(double seconds) const;
    bool load(const std::string& t, double seconds);

private:
    struct News { bool known = false; double fresh = -1e9; };
    bool fits(const ChatWhen& w, const ChatMoment& m, float& weight, int fact) const;
    std::vector<Line>   m_lines;
    std::vector<Script> m_scripts;
    std::vector<double> m_said, m_saidScript;          // when last
    std::vector<int>    m_fact, m_factScript;          // of m_facts, -1: none
    std::vector<int>    m_on[kChatOns];                // lines by what they answer to
    std::vector<std::string> m_facts;
    std::vector<News>   m_news;
    std::vector<std::pair<int, float>> m_fit;          // kept, to allocate nothing
};

} // namespace pm
