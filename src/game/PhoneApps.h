// =============================================================================
//  PhoneApps.h - a handset held up on the screen, and what is on it.
//
//  Phone (Phone.h) is the line: who rings, who refuses, how long they talk. This is the
//  thing in the hand: a home page and fourteen apps. It knows of the game what the feed
//  says and nothing else; what it wants done comes back as a list of PhoneEvents.
//
//  Facts are counted things with a name: "cab.done" 5, "story.rosa" 1, "busted" 2. The
//  handset compares them with what they were a moment ago: that is what the news
//  reports, what the bank gives as a reason, and what makes people write.
//  phoneFacts() in PhoneAppsFacts.cpp fills them from the career, the journal, the story.
//
//      phoneApps.update(feed);                        // always, also when it is in the pocket
//      if (phoneApps.isOpen()) phoneApps.frame(ui, feed, input, w, h, dt);
//      for (const PhoneEvent& e : phoneApps.take()) ...
//
//  Seconds of the clock run on over midnight and are the game's own.
// =============================================================================
#pragma once
#include <functional>
#include <map>
#include <string>
#include <vector>
#include "JobBoardPen.h"
#include "Phone.h"
#include "TradePhone.h"

namespace pm {
class PhotoAlbum;
class JobCareer; class Journal; class StoryBook;
struct StoryState;

enum class PhoneApp : int { Home = 0, Messages, Calls, Map, Cab, Trains, Weather, News, Bank, Shop, Notes, Clock, Camera, Ledge, Rounds, Settings, Count };
constexpr int kPhoneApps = (int)PhoneApp::Count;
const char* phoneAppName(PhoneApp a);

using PhoneFacts = std::map<std::string, int>;
int  phoneFact(const PhoneFacts& f, const std::string& name);
// "cab.done:5 !busted story.rosa|story.keys": all of them, at least so many, not, either.
bool phoneHolds(const PhoneFacts& f, const std::string& need);
void phoneFacts(PhoneFacts& out, const JobCareer* jobs, const Journal* journal, const StoryBook* story);

struct PhonePlace { std::string name; Vec3 pos; };
struct PhoneStop {
    std::string name, line;                                // "CATHEDRAL", "Fifth Avenue"
    Vec3 pos;
    struct Due { std::string to; float seconds; };
    std::vector<Due> due;                                  // the next first
};
// Both railways as they will run from `seconds` on; the platform clocks agree with it.
const std::vector<PhoneStop>& phoneTrains(double seconds);

struct PhoneGoods { int id = 0; std::string name, line; int price = 0; bool sold = false; };
struct PhoneShop  { std::string name, hours; bool open = true; std::vector<PhoneGoods> goods; };

struct PhoneFeed {
    float  dt = 1.0f / 60.0f;
    double clock = 0;                 // seconds, running on
    int    day = 1;
    float  hour = 12.0f;
    int    cash = 0, stars = 0;
    Phone* line = nullptr;            // the calls; null: no signal
    PhoneFacts facts;
    Vec3   pos;
    bool   marker = false; std::string markerName; Vec3 markerPos;
    const std::vector<PhonePlace>* places = nullptr;
    const std::vector<PhoneShop>*  shops = nullptr;       // those that deliver
    int    sky = 0;                   // WeatherKind, as a number
    float  degrees = 15.0f, rain = 0, wind = 1;
    int    coming = -1; float comingIn = 0;               // the next sky, if the game knows it, and in how many seconds
    const PhotoAlbum* album = nullptr;
    int    photoStars = 0, photoFound = 0;
    bool   cabNear = false;           // one could stop here
    bool   away = false;              // a menu, a film: nothing buzzes
    const PhoneMoney* money = nullptr;                    // the account at the bank and what the player runs; null: none of it
};

struct PhoneInput {
    DevUIInput ui;
    bool back = false;                // Esc or the right button: one step back, then away
    std::string typed;                // letters, if the game can tell them; the handset has keys of its own
    bool erase = false;
};

struct PhoneEvent {
    enum What : int { HailCab = 0, SetMarker, OpenMap, OpenCamera, Deliver, Alarm, Ring, Buzz, Radio } what = Buzz;
    int   id = 0, money = 0;          // Deliver: the goods and what they cost, to be taken from the cash
    Vec3  pos;
    std::string name;
    std::string shop;                 // Deliver: where it was bought
};

struct PhoneNote { std::string text; int day = 1; };
struct PhoneSettings { int paper = 0, volume = 2; bool banners = true, twelve = false, fahrenheit = false; };

class PhoneApps {
public:
    static constexpr int kVersion = 1;
    PhoneApps();
    void update(const PhoneFeed& f);
    void open(PhoneApp a = PhoneApp::Home);
    void close();
    bool isOpen() const { return m_open; }
    void frame(DevUI& ui, const PhoneFeed& f, const PhoneInput& in, float w, float h, float dt);
    // The strip that slides in while the handset is in the pocket.
    void banner(DevUI& ui, float x, float y, float w) const;
    std::vector<PhoneEvent> take();

    // Something happened that no fact counts: a robbery seen, a street fair.
    void report(const std::string& head, const std::string& body);
    PhoneApp app() const { return m_app; }
    int  depth() const { return m_depth; }                 // 0: the app's first page
    int  unread() const;
    PhoneSettings settings;

    std::string save() const;
    bool load(const std::string& text, std::string& error);        // text of something else changes nothing
    std::vector<JobMark>* trace = nullptr;

private:
    friend class PhonePage;
    // ---- what is kept
    struct Said { int line; int answer = -1; double at = 0; int day = 1; float hour = 0; };     // of phoneScript()
    struct Pending { int line; double at; };
    struct Entry { int money = 0, after = 0, day = 1; float hour = 0; std::string why; };
    struct Story { std::string head, body; int day = 1; float hour = 0; };
    struct Call { std::string who; int day = 1; float hour = 0; int how = 0; };       // 0 out, 1 in, 2 missed, 3 refused
    struct Order { int id = 0, price = 0; std::string name, shop; double at = 0; };
    std::vector<Said>    m_said;
    std::vector<Pending> m_pending;
    std::vector<int>     m_read;                           // for each of the people: lines read
    std::vector<Entry>   m_bank;
    std::vector<Story>   m_news;
    std::vector<Call>    m_calls;
    std::vector<Order>   m_orders;
    std::vector<PhoneNote> m_notes;
    bool  m_alarm = false; int m_alarmAt = 7 * 60;         // minutes
    int   m_ledgeBest = 0, m_roundsBest = 0;
    int   m_seenNews = 0;
    // ---- what is not
    PhoneFacts m_was; bool m_known = false; int m_cash = 0;
    std::vector<std::pair<std::string, double>> m_recent;  // what has just been done, and when
    double m_vague = -1;                                   // when money last moved without a reason
    double m_now = 0, m_look = -1; int m_day = 1; float m_hour = 12;
    PhonePhase m_phase = PhonePhase::Closed; int m_other = -1;
    std::vector<PhoneEvent> m_events;
    struct Banner { std::string head, body; float left; PhoneApp app; };
    std::vector<Banner> m_banners;
    bool  m_open = false;
    float m_rise = 0;
    PhoneApp m_app = PhoneApp::Home;
    int   m_depth = 0, m_id = 0, m_pick = 0;               // the page within the app and what it is about
    int   m_scroll = 0; bool m_toEnd = false;
    int   m_homePick = 0;
    float m_mx = -1, m_my = -1;
    double m_watchFrom = -1, m_watchHeld = 0, m_timerAt = -1;
    int   m_timerSet = 3;
    int   m_keyX = 0, m_keyY = 0;
    // ---- the games
    struct Falling { float x, y, v; int kind; };
    struct Ledge { bool on = false, over = false; float x = 3, t = 0, next = 0, gust = 0; int points = 0, lives = 3, wind = 0; std::vector<Falling> f; uint32_t r = 1; } m_ledge;
    struct Rounds { bool on = false, over = false; int x = 2, y = 2, turn = 0; int left[25] = {}; uint32_t r = 1; } m_rounds;

    void go(PhoneApp a, int depth = 0, int id = 0);
    bool back();
    void buzz(PhoneApp a, const std::string& head, const std::string& body);
    void notice(const PhoneFeed& f);                       // facts against facts
    void book(int money, int after, const std::string& why);
    void deliver(const PhoneFeed& f);
    int  unreadOf(int who) const;
    std::string clockText(float hour) const;
    void home(class PhonePage& p, const PhoneFeed& f);
    void messages(class PhonePage& p, const PhoneFeed& f);
    void calls(class PhonePage& p, const PhoneFeed& f);
    void map(class PhonePage& p, const PhoneFeed& f);
    void cab(class PhonePage& p, const PhoneFeed& f);
    void trains(class PhonePage& p, const PhoneFeed& f);
    void weather(class PhonePage& p, const PhoneFeed& f);
    void news(class PhonePage& p, const PhoneFeed& f);
    void bank(class PhonePage& p, const PhoneFeed& f);
    void shop(class PhonePage& p, const PhoneFeed& f);
    void notes(class PhonePage& p, const PhoneFeed& f);
    void clock(class PhonePage& p, const PhoneFeed& f);
    void camera(class PhonePage& p, const PhoneFeed& f);
    void ledge(class PhonePage& p, float dt);
    void rounds(class PhonePage& p);
    void setup(class PhonePage& p);
    void roundsTurn(int dx, int dy);
};

} // namespace pm
