// =============================================================================
//  Shops.h - what money is for.
//
//  The rooms are the city's business (world/NyShops): a counter somewhere says
//  "shop of this kind, called that". This file knows what lies on the shelf, what
//  it costs there today, whether the door is open at this hour, and what a thing
//  does once it is paid for. It has no window, no player and no wallet: it is told
//  how much cash there is and answers with a ShopResult, which the game applies.
//
//  A shop is known by its name alone. Prices, hours and how full its shelves are
//  come out of that name, so the same deli is dear today and dear after a load,
//  and nothing has to be stored but what the player changed.
//
//  Units: whole dollars, hours of the day 0..24, seconds for how long things last.
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace pm {

// NyPlace::id of a counter.
enum class ShopKind : int {
    Deli = 0, Diner, Pizza, Coffee, Bakery, Bar, Barber, Laundry, Gym, Betting,
    Books, Records, Clothes, Shoes, Flowers, Hardware, Pawn, Pharmacy, Electronics, Surplus, Count
};
const char* shopKindName(ShopKind k);

// What sort of thing it is: the picture beside it, and the words after buying it.
enum class ShopSort : int { Food = 0, Drink, Wear, Medicine, Rounds, Service, Sport, Bet, Music, Read, Tool, Gift, Gadget, Count };

struct ShopItem {
    const char* name = "";
    const char* line = "";
    int      price = 1;
    int      stock = 0;            // on the shelf in the morning; 0: a service, never runs out
    ShopSort sort = ShopSort::Food;
    bool     keep = false;         // goes into the bag, and a pawnshop will look at it

    float health = 0;              // at once, of 100
    float mend = 0, mendFor = 0;   // health a second, and for how long
    float breath = 0;              // strain taken off at once, 0..1
    float legs = 0, legsFor = 0;   // strain comes slower by this share, for so long
    float core = 0;                // degrees into the body, a hot soup or an ice cream
    float clo = 0;                 // insulation while owned (a coat, socks)
    int   outfit = -1;             // Soldier::drawPedestrian's outfit 0..11
    int   hair = -1;               // a look of hair, when the game has more than one
    int   ammo = 0;                // rounds for whatever gun is carried
    int   stars = 0;               // off the wanted level: nobody knows you
    float fit = 0;                 // for good: a trained body
    int   song = -1;               // for the jukebox or a record player at home
    int   odds = 0;                // a bet: pays so many times the stake
    bool  map = false, radio = false, dry = false;   // shops on the map; music on foot; an umbrella

    ShopItem& heals(float now) { health = now; return *this; }
    ShopItem& mends(float rate, float secs) { mend = rate; mendFor = secs; return *this; }
    ShopItem& rests(float now) { breath = now; return *this; }
    ShopItem& carries(float share, float secs) { legs = share; legsFor = secs; return *this; }
    ShopItem& warms(float deg) { core = deg; return *this; }
    ShopItem& kept(float insulation = 0) { keep = true; clo = insulation; return *this; }
    ShopItem& dresses(int look, int off = 1) { outfit = look; stars = off; return *this; }
    ShopItem& hides(int off) { stars = off; return *this; }
};
// Everything a kind may sell. An item's id is kind * 100 + its place here.
const std::vector<ShopItem>& shopGoods(ShopKind k);
const ShopItem* shopItem(int id);

struct ShopHours {
    float from = 8, to = 20;                         // to < from: past midnight; equal: never shuts
    bool  always() const { return from == to; }
    bool  open(float hour) const;
};

// One shop: its kind, its name and what follows from the name.
struct ShopAt {
    ShopKind kind = ShopKind::Deli;
    std::string name;
    uint32_t key = 0;
};
ShopAt    shopAt(ShopKind k, const char* name);
ShopHours shopHours(const ShopAt& s);
int       shopPrice(const ShopAt& s, int id);        // never changes for a shop
int       shopShelf(const ShopAt& s, int id);        // how many a morning; 0: not sold here
std::string shopHoursText(const ShopHours& h);       // "8:00 - 21:30", "open all night"

enum class ShopWhy : int { Fine = 0, Closed, SoldOut, TooDear, HaveIt, NotSold, NotYours };
const char* shopWhyText(ShopWhy w);

struct ShopOffer {
    int  id = 0;
    int  price = 0;
    int  left = 0;                                   // -1: no end of them
    int  have = 0;                                   // in the player's bag
    bool pledge = false;                             // the player's own, pawned here
    int  usual = 0;                                  // what it costs in an ordinary week
    std::string note;                                // why it is not that today
    ShopWhy why = ShopWhy::Fine;
    const ShopItem& item() const { return *shopItem(id); }
};

// What the game has to do about it. Everything is a difference, except what is -1
// for "leave it".
struct ShopResult {
    bool    ok = false;
    ShopWhy why = ShopWhy::NotSold;
    int     id = 0;
    int     cash = 0;                                // dollars, minus when spent
    float   health = 0, breath = 0, core = 0;
    int     ammo = 0, stars = 0;
    int     outfit = -1, hair = -1, song = -1;
    bool    map = false;                             // put the city's shops on the map now
    bool    won = false;
    std::string say;                                 // one line for the screen
};

// Who knows better than the name over the door what a thing costs today: the city's
// economy (TradeShelves.h). Without one a shop charges what it always did.
struct ShopQuotes {
    virtual ~ShopQuotes() = default;
    // `usual` is shopPrice(). Never less than a dollar comes back.
    virtual int  price(const ShopAt& s, int id, int usual) const = 0;
    // What lies on the shelf now; `usual` is shopShelf() less what the player took since midnight.
    virtual int  shelf(const ShopAt& s, int id, int usual) const = 0;
    // A few words beside the price: "dock strike", "a quarter off". Empty: nothing to say.
    virtual std::string note(const ShopAt& s, int id) const = 0;
    virtual void bought(const ShopAt& s, int id, int paid) = 0;
    // The customer asks for less. The words that come back are the shopkeeper's; what he agrees to is in price() from then on.
    struct Answer { bool yes = false; std::string say; };
    virtual bool   haggles() const { return false; }
    virtual Answer ask(const ShopAt& s, int id) { (void)s; (void)id; return {}; }
    // Of what a pawnbroker usually gives.
    virtual float pawnShare(const ShopAt& s) const { (void)s; return 1.0f; }
};

class Shops {
public:
    ShopQuotes* quotes = nullptr;                    // outlives this; reset() and load() leave it
    void reset();
    // Every frame: how long things last, and midnight, when shelves are filled.
    void update(float dt, float hour);
    int  day() const { return m_day; }

    std::vector<ShopOffer> offers(const ShopAt& s, float hour, int cash) const;
    std::vector<ShopOffer> wanted(const ShopAt& s, float hour) const;     // what a pawnbroker gives for the bag
    ShopResult buy(const ShopAt& s, int id, float hour, int cash, bool pledge = false);
    ShopResult sell(const ShopAt& s, int id, float hour);

    // ---- what the player has of it all ------------------------------------
    int   have(int id) const;
    int   outfit() const { return m_outfit; }        // -1: what he came in
    void  wear(int o) { m_outfit = o; }              // out of a wardrobe
    int   hair() const { return m_hair; }
    float clo() const;                               // on top of the street clothes
    bool  mapped() const { return m_map; }
    bool  radio() const { return owns(&ShopItem::radio); }
    bool  umbrella() const { return owns(&ShopItem::dry); }
    float fitness() const { return m_fit; }          // 0..1
    // Health a second right now, and what strain is multiplied by.
    float mending() const { return m_mendFor > 0 ? m_mend : 0.0f; }
    float strainScale() const;

    // One line of text, no line feed in it. load() leaves everything as it was
    // when the line is not one of ours.
    std::string save() const;
    bool load(const std::string& line);

private:
    struct Sold   { uint32_t shop; int id, n; };
    struct Pledge { uint32_t shop; int id, n; };
    struct Own    { int id, n; };
    int  sold(uint32_t shop, int id) const;
    int  pledged(uint32_t shop, int id) const;
    bool owns(bool ShopItem::* what) const;
    void add(int id, int n);
    void race(const ShopAt& s, const ShopItem& item, int stake, ShopResult& r);

    std::vector<Sold>   m_sold;                      // since midnight
    std::vector<Pledge> m_pledged;
    std::vector<Own>    m_bag;
    int   m_day = 0, m_outfit = -1, m_hair = -1;
    bool  m_map = false;
    float m_fit = 0, m_hour = -1;
    float m_mend = 0, m_mendFor = 0, m_legs = 0, m_legsFor = 0;
    uint32_t m_luck = 0x51E7A9u;
};

} // namespace pm
