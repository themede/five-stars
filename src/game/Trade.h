// =============================================================================
//  Trade.h - money in the city, as the game holds it: one object over everything else.
//
//      trade.init(&incidents.ground(), &detail, seed);     once the city stands
//      shops.quotes = &trade.town.shelves;
//      each frame: trade.update(feed);
//                  fate.setCash(cash + trade.takeCash());
//                  for (const TradeNotice& n : trade.takeNotices()) ...
//                  trade.scene.addTo(all);   trade.scene.things()/cars() for the movers
//      F at a place:  trade.offer() says what for, feed.press does it;
//                  when trade.wants(which, site) says so, TradeDesk is opened on it
//      trade.save() / trade.load(text)       an old save has none of it and gets a new economy
//
//  The desks of the bank and of the auction house are places the city already has.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "TradeDeals.h"
#include "TradeMatters.h"
#include "TradePhone.h"
#include "TradeScene.h"
#include "TradeTown.h"
#include "TradeWork.h"

namespace pm {

struct TradeFeed {
    float  dt = 1.0f / 60.0f;
    double seconds = 0;
    int    day = 0; float hour = 12;                   // day 0 is a Monday
    Vec3   eye, player;
    int    cash = 0;
    bool   press = false; int choice = -1;             // F, and a number key 0..3, went down this frame
    bool   driving = false, away = false, busy = false;            // away: a page is open; busy: a job, a mission, a fight
    float  degrees = 14, rain = 0, snow = 0;
    uint32_t events = 0;                               // a bit for each CityEventKind that is on
};
struct TradeNotice { bool bad = false; std::string text; };
enum class TradePlace : int { None = 0, Site, Bank, Auction };

class Trade : private TradeTown::Listener, private TradeTown::Keeper {
public:
    TradeTown      town;
    TradeMatters   matters;
    TradeAuction   auction;
    TradeContracts contracts;
    TradeWork      work;
    TradeCareer    career;
    TradeScene     scene;
    std::vector<Curio> curios;

    void init(IncidentGround* ground, const NyDetail* detail, uint32_t seed = 0x57EE7u);
    void reset(uint32_t seed = 0x57EE7u);              // a new game in the same city
    void update(const TradeFeed& f);

    // ---- at a place
    TradePlace here(int& site) const { site = m_hereSite; return m_here; }
    bool  offer(char* out, int n) const;               // "F  the ledger of The onion cart"
    bool  wants(TradePlace& what, int& site);          // F was pressed: open the page, once
    void  open(TradePlace what, int site) { m_open = what; m_openSite = site; }
    const std::vector<std::string>& choices() const { return m_choices; }
    const std::string& task() const { return m_task; }
    float taskLeft() const { return m_taskLeft; }
    // A shop's own counter (ShopMenu): the owner stands behind it when the place can be had or is the player's.
    const TradeSpot* counter(const std::string& shop) const { return town.sites.shop(shop); }

    // Somebody who has walked out of a talk is not to be had again today.
    void  walkedOut(int site) { m_out.push_back({ site, town.day() }); }
    bool  isOut(int site) const { for (const auto& o : m_out) if (o.first == site && o.second == town.day()) return true; return false; }
    PhoneMoney phone() const;

    // For a picture or a try-out: "1,21,1003" is bought and has people in it, with money to spare.
    void  demo(const std::string& sites);
    // ---- a shift
    const char* startWork(int site);                   // nullptr: it has begun
    // ---- things without a use
    bool  appraise(int which);                         // twenty dollars, and one knows
    bool  consign(int which, Cents& got);              // sold on through the house, less its part
    static constexpr Cents kLook = 2000;

    // ---- out, once
    int   takeCash() { return town.takeCash(); }
    std::vector<TradeNotice> takeNotices() { std::vector<TradeNotice> n; n.swap(m_notices); return n; }
    std::vector<TradeNews>   takeNews() { std::vector<TradeNews> n; n.swap(m_news); return n; }
    const Vec3& bankAt() const { return m_bank; }
    const Vec3& auctionAt() const { return m_house; }

    std::string save();
    bool load(const std::string& text);                // empty, or none of ours: a new economy
    uint32_t seed() const { return m_seed; }
    void note(bool bad, const std::string& t) { if (m_notices.size() < 12) m_notices.push_back({ bad, t }); }
private:
    void hour(int day, int h) override;
    void midnight(int day) override;
    void save(TradeWriter& w) override;
    bool take(TradeReader& r) override;
    void words();
    TradePlace m_here = TradePlace::None, m_open = TradePlace::None;
    int   m_hereSite = 0, m_openSite = 0;
    Vec3  m_bank, m_house, m_enquiry; bool m_hasBank = false, m_hasHouse = false, m_hasEnquiry = false;
    std::vector<std::pair<int, int>> m_out;            // site, day
    std::vector<std::string> m_choices;
    std::string m_task; float m_taskLeft = -1;
    std::vector<TradeNotice> m_notices;
    std::vector<TradeNews> m_news;
    int    m_papers = -1;                               // the day of the last that was given out
    float m_hour = 12; bool m_known = false;
    int   m_lastTurn = -1;
    uint32_t m_seed = 0;
};

} // namespace pm
