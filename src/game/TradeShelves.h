// =============================================================================
//  TradeShelves.h - the shops of the city as businesses: what lies on each shelf this
//  hour, when the van comes, and what the shopkeeper asks.
//
//  A shopkeeper does not follow the market by the hour. He writes a new price when
//  the van has come and what it brought cost him clearly more or less than what the
//  old one was made for, and he is quicker to put up than to take down. So a dock
//  strike is in the price of coffee some days after it is in the papers.
//
//  All day long the city buys too, so the shelf at six is not the shelf at nine; and
//  when a road is shut the van comes half empty.
//
//  On top of it, for the player: a favour done for somebody on the street (Incidents),
//  being known at the counter, and yesterday's bread towards closing time.
// =============================================================================
#pragma once
#include <unordered_map>
#include <vector>
#include "Shops.h"
#include "TradeMarket.h"

namespace pm {

class TradeShelves : public ShopQuotes {
public:
    explicit TradeShelves(const TradeMarket& m) : m_market(m) {}

    // Every counter in the city, once. The same name twice is the same shop.
    void add(ShopKind kind, const std::string& name);
    void clear() { m_shops.clear(); m_at.clear(); }
    int  count() const { return (int)m_shops.size(); }

    // The clock: whole hours that have gone by, in order. `busy` is how many people are about
    // against an ordinary day.
    void hour(int day, int hour, float busy);

    // ---- ShopQuotes ----
    int  price(const ShopAt& s, int id, int usual) const override;
    int  shelf(const ShopAt& s, int id, int usual) const override;
    std::string note(const ShopAt& s, int id) const override;
    void bought(const ShopAt& s, int id, int paid) override;
    float pawnShare(const ShopAt& s) const override;
    bool haggles() const override { return true; }
    Answer ask(const ShopAt& s, int id) override;      // three times a day in one shop, and once for one thing

    // ---- what the player has coming ----
    // Per cent off at every counter of a kind, from Incidents::discount; the caller keeps it up to date.
    int  favour[(int)ShopKind::Count] = {};
    int  now = 12;                                     // the hour it is, for closing time

    // How well one is known there: 0 a stranger, 1 a regular, 2 a friend of the house.
    int   known(const ShopAt& s) const;
    float regard(const ShopAt& s) const;               // 0..100
    void  regard(const ShopAt& s, float change);
    // A price agreed on by talking (TradeHaggle.h): per cent off one thing until midnight.
    void  agreed(const ShopAt& s, int id, int percent);
    // The next van: how many days from now, 0 is today and still to come.
    int   nextVan(const ShopAt& s, int day, int hour) const;
    // Somebody bought up the shelf, or a rival undersold: a push on all its prices, forgotten slowly.
    void  press(const ShopAt& s, float share);

    void save(TradeWriter& w) const;
    bool take(TradeReader& r);

private:
    static constexpr int kItems = 12;
    struct One {
        ShopAt at;
        float  mark[kItems];                           // the price on the card, against the usual
        float  left[kItems];                           // on the shelf; -1: a service
        float  regard = 0, press = 0;
        int    spent = 0;
        int    dealId = -1, dealOff = 0;
        int    asked[3] = { -1, -1, -1 };              // for what, today
    };
    One*       find(uint32_t key);
    const One* find(uint32_t key) const { return const_cast<TradeShelves*>(this)->find(key); }
    void van(One& s, float share);
    static bool comes(const ShopAt& s, int day);
    static int  comesAt(const ShopAt& s);
    float cost(int id) const;                          // the material now, against an ordinary week
    int   off(const One& s, int id) const;             // per cent, all reasons together

    const TradeMarket& m_market;
    std::vector<One> m_shops;
    std::unordered_map<uint32_t, int> m_at;
};

} // namespace pm
