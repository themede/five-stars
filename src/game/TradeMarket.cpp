#include "TradeMarket.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
constexpr float kLow = .38f, kHigh = 3.4f;             // of the usual price: no good is ever given away or beyond buying
constexpr float kSpread = 1.5f;                        // how sharply a price answers an empty warehouse
constexpr float kSent = .55f;                          // how much more is sent when it is dear
float lerp1(float a, float b, float t) { return a + (b - a) * t; }
float clamp1(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
bool inYear(int day, int first, int last) { return first <= last ? day >= first && day <= last : day >= first || day <= last; }
}

// Bread is baked for a day, tins are bought for a fortnight.
float TradeMarket::target(Good g) {
    const GoodInfo& i = goodInfo(g);
    const float days = i.keeps <= 0 ? 12.0f : clamp1(i.keeps * .45f, 1.1f, 12.0f);
    return i.daily * days;
}

void TradeMarket::reset(uint32_t seed) {
    m_rng = TradeRand(seed);
    m_causes.clear(); m_news.clear();
    m_day = -1; m_hot = m_cold = m_wet = 0; m_index = 1.0f; m_push = 0;
    for (int i = 0; i < kGoods; ++i) {
        Heap& h = m_g[i];
        h = Heap();
        h.price = (float)goodInfo((Good)i).cents;
        h.stock = target((Good)i);
        for (float& r : h.road) r = goodInfo((Good)i).daily;
        h.trail.add(h.price);
    }
}

void TradeMarket::begin(int kind, int days, float strength) {
    const CauseInfo& c = tradeCauses()[(size_t)kind];
    TradeCause t;
    t.kind = kind; t.from = m_day;
    t.until = m_day + std::max(1, days > 0 ? days : c.least + m_rng.dice(c.most - c.least + 1)) - 1;
    t.strength = clamp1(strength, .2f, 1.5f);
    m_causes.push_back(t);
    // What fills one street for a day is in the papers already, under another heading.
    if (c.most > 2) m_news.push_back({ m_day, c.head, c.body });
}
bool TradeMarket::begin(const char* key, int days, float strength) {
    const int k = causeByKey(key);
    if (k < 0) return false;
    for (const TradeCause& c : m_causes) if (c.kind == k) return false;
    begin(k, days, strength);
    return true;
}

static bool touches(const CauseInfo& c, Good g) {
    if (c.goods[0] == Good::Count) return c.from == (int)goodInfo(g).from;
    for (Good x : c.goods) if (x == g) return true;
    return false;
}
float TradeMarket::supplyOf(Good g) const {
    const GoodInfo& i = goodInfo(g);
    const float year = std::cos(((float)TradeDate{ m_day }.yearDay() - i.peak) * 6.2831853f / 365.0f);
    float s = 1.0f + i.swing * year;
    for (const TradeCause& c : m_causes) {
        const CauseInfo& k = tradeCauses()[(size_t)c.kind];
        if (touches(k, g)) s *= std::max(.05f, 1.0f + (k.supply - 1.0f) * c.strength);
    }
    return s;
}
float TradeMarket::demandOf(Good g, const TradeDay& d) const {
    const GoodInfo& i = goodInfo(g);
    float w = 1.0f + i.heat * clamp1((d.degrees - 13.0f) / 16.0f, -1.3f, 1.3f) + i.rain * d.rain;
    // Greens are wanted when there are greens: half the season's swing is on this side.
    w *= 1.0f + .5f * i.swing * std::cos(((float)TradeDate{ m_day }.yearDay() - i.peak) * 6.2831853f / 365.0f);
    for (const TradeCause& c : m_causes) {
        const CauseInfo& k = tradeCauses()[(size_t)c.kind];
        if (touches(k, g)) w *= std::max(.2f, 1.0f + (k.demand - 1.0f) * c.strength);
    }
    return std::max(.1f, w);
}

void TradeMarket::day(const TradeDay& d) {
    m_day = d.day;
    // What is over is over, and says so.
    for (size_t i = 0; i < m_causes.size();) {
        if (m_day <= m_causes[i].until) { ++i; continue; }
        const CauseInfo& c = tradeCauses()[(size_t)m_causes[i].kind];
        if (c.most > 2) m_news.push_back({ m_day, c.over, "" });
        m_causes.erase(m_causes.begin() + (std::ptrdiff_t)i);
    }
    look(d);
    // About one thing a week happens by itself, and never more than three at a time.
    int own = 0;
    for (const TradeCause& c : m_causes) own += tradeCauses()[(size_t)c.kind].weight > 0;
    if (own < 3 && m_rng.chance(.14f)) {
        const std::vector<CauseInfo>& all = tradeCauses();
        const int y = TradeDate{ m_day }.yearDay();
        float whole = 0;
        for (const CauseInfo& c : all) if (inYear(y, c.first, c.last)) whole += c.weight;
        float at = m_rng.unit() * whole;
        for (size_t i = 0; i < all.size(); ++i) {
            if (!inYear(y, all[i].first, all[i].last) || all[i].weight <= 0) continue;
            if ((at -= all[i].weight) > 0) continue;
            begin(all[i].key, 0, m_rng.in(.7f, 1.15f));
            break;
        }
    }

    // A dollar buys a little less every year, unevenly, and never by much.
    m_push = clamp1(m_push * .97f + m_rng.bell() * .00006f, -.0005f, .0005f);
    m_index = clamp1(m_index * (1.0f + .00006f + m_push - .003f * (m_index - 1.03f)), .85f, 1.6f);

    for (int k = 0; k < kGoods; ++k) {
        const Good g = (Good)k;
        const GoodInfo& i = goodInfo(g);
        Heap& h = m_g[k];
        const float usual = (float)i.cents * m_index, now = h.price / usual;
        // What was sent three days ago is here; what is sent now follows today's price.
        const float here = h.road[0] * (.94f + .12f * m_rng.unit());
        for (int r = 1; r < kRoad; ++r) h.road[r - 1] = h.road[r];
        const float want = i.daily * demandOf(g, d) * std::pow(now, -i.bend) * (1.0f + .03f * m_rng.bell());
        const float full = target(g);
        // Dealers also look at the warehouse: they send what is used and a part of what is missing.
        // ... and what goes bad on the way through, which they know by heart.
        const float lost = i.keeps > 0 ? 1.0f - std::pow(.5f, 1.0f / std::max(1.5f, i.keeps * 2.0f)) : 0.0f;
        // Whoever deals in ice or chickens reads the sky before he orders; nobody does for tins.
        const float ask = lerp1(i.daily, want, i.keeps > 0 && i.keeps < 10 ? .92f : .6f) + lost * full / (1.0f - lost) + clamp1((full - h.stock) / 6.0f, -.5f * i.daily, .7f * i.daily);
        // What has been dear for months has been sent too seldom, and somebody has noticed.
        h.habit = clamp1(h.habit + .006f * (now - 1.0f), -.30f, .45f);
        h.road[kRoad - 1] = std::max(0.0f, ask * (1.0f + h.habit) * std::pow(now, kSent) * supplyOf(g));
        h.stock += here;
        h.stock -= std::min(h.stock * .96f, want);
        h.stock *= 1.0f - lost;                        // the dealers' cold stores are better than ours
        h.stock = clamp1(h.stock, .04f * full, 4.0f * full);
        // The price goes a third of the way every morning to where the heap says it belongs.
        h.drift = clamp1(h.drift * .85f + i.nerve * m_rng.bell(), -.25f, .25f);
        const float home = usual * std::pow(full / h.stock, 1.0f / kSpread * .75f) * (1.0f + h.drift);
        h.price = clamp1(h.price + .34f * (home - h.price), kLow * usual, kHigh * usual);
        h.trail.add(h.price);
    }
}

float TradeMarket::trend(Good g) const {
    const TradeTrail<kTrail>& t = m_g[(int)g].trail;
    const float was = t.back(7);
    return was > 0 ? t.last() / was - 1.0f : 0.0f;
}
PriceMood TradeMarket::mood(Good g) const {
    if (store(g) < .22f) return PriceMood::Scarce;
    const float l = level(g);
    return l > 1.18f ? PriceMood::Dear : l < .86f ? PriceMood::Cheap : PriceMood::Fair;
}
std::string TradeMarket::why(Good g) const {
    float most = .10f;
    const char* best = "";
    for (const TradeCause& c : m_causes) {
        const CauseInfo& k = tradeCauses()[(size_t)c.kind];
        if (!touches(k, g)) continue;
        const float w = (std::fabs(k.supply - 1.0f) + std::fabs(k.demand - 1.0f)) * c.strength;
        if (w > most) { most = w; best = k.why; }
    }
    return best;
}

// ================================= buying =====================================
int TradeMarket::offered(Good g) const { return std::max(0, (int)(m_g[(int)g].stock * .10f)); }
Cents TradeMarket::quote(Good g, float units) const {
    if (!(units > 0)) return 0;
    const Heap& h = m_g[(int)g];
    // One who takes a hundredth of the heap pays two per cent more; it goes on rising from there.
    const float push = clamp1(2.0f * units / std::max(1.0f, h.stock), 0.0f, 1.5f);
    return (Cents)std::ceil((double)h.price * units * (1.0 + push));
}
Cents TradeMarket::buy(Good g, float units) {
    Heap& h = m_g[(int)g];
    units = std::min(units, (float)offered(g));
    if (!(units > 0)) return 0;
    const Cents c = quote(g, units);
    h.stock = std::max(.04f * target(g), h.stock - units);
    return c;
}
Cents TradeMarket::sell(Good g, float units) {
    if (!(units > 0)) return 0;
    Heap& h = m_g[(int)g];
    const Cents c = (Cents)std::floor((double)h.price * units * .66 * (1.0 - clamp1(units / std::max(1.0f, h.stock), 0.0f, .5f)));
    h.stock = std::min(4.0f * target(g), h.stock + units);
    return c;
}
Cents TradeMarket::cost(const Recipe& r) const {
    double c = 0;
    for (int i = 0; i < r.parts(); ++i) c += (double)m_g[(int)r.part[i].good].price * r.part[i].amount;
    return (Cents)(c + .5);
}

std::string TradeMarket::tip(TradeRand& r) const {
    // Of all goods the one that has furthest to go, said by somebody who is wrong one time in five.
    int best = -1;
    float most = 0;
    for (int k = 0; k < kGoods; ++k) {
        const Heap& h = m_g[k];
        float coming = 0;
        for (float x : h.road) coming += x;
        const float to = (h.stock + coming) / (target((Good)k) + kRoad * goodInfo((Good)k).daily);
        const float pull = std::fabs(1.0f - to) * (.8f + .4f * r.unit());
        if (pull > most) { most = pull; best = to < 1 ? k : -2 - k; }
    }
    if (best == -1 || most < .06f) return "Nothing to say. Buy what you need and go home.";
    bool up = best >= 0;
    const Good g = (Good)(best >= 0 ? best : -2 - best);
    if (r.chance(.2f)) up = !up;
    static const char* const ups[] = { "Buy %s now. Next week you will wish you had.", "There is not much %s on the road. I would fill the cellar.", "If I had a cousin with a bar or a shop, I would tell him: %s, today." };
    static const char* const downs[] = { "Wait with %s. It is coming down.", "They cannot give %s away by Friday. Let them try.", "Whoever buys %s today has too much money." };
    std::string t = (up ? ups : downs)[r.dice(3)];
    t.replace(t.find("%s"), 2, goodInfo(g).name);
    return t;
}

// ================================= keeping ====================================
void TradeMarket::save(TradeWriter& w) const {
    w.line("market").num(m_day).real(m_index, 6).real(m_push, 8).num(m_rng.s).num(m_hot).num(m_cold).num(m_wet);
    for (int k = 0; k < kGoods; ++k) {
        const Heap& h = m_g[k];
        w.line("good").word(goodInfo((Good)k).key).real(h.price, 3).real(h.stock, 1).real(h.drift, 5);
        for (float r : h.road) w.real(r, 1);
        h.trail.put(w);
        w.real(h.habit, 5);
    }
    for (const TradeCause& c : m_causes) w.line("cause").word(tradeCauses()[(size_t)c.kind].key).num(c.from).num(c.until).real(c.strength, 3);
}
bool TradeMarket::take(TradeReader& r) {
    if (r.is("market")) {
        m_causes.clear();
        m_day = (int)r.num(-1, 1000000, -1);
        m_index = (float)r.real(.85, 1.6, 1.0); m_push = (float)r.real(-.0009, .0009);
        m_rng.s = (uint32_t)r.num(1, 0xffffffffll, 1);
        m_hot = (int)r.num(0, 1000); m_cold = (int)r.num(0, 1000); m_wet = (int)r.num(0, 1000);
        return true;
    }
    if (r.is("good")) {
        const Good g = goodByKey(r.token());
        if (g == Good::Count) return true;
        const float usual = (float)goodInfo(g).cents * m_index, full = target(g);
        Heap& h = m_g[(int)g];
        h.price = (float)r.real(kLow * usual, kHigh * usual, usual);
        h.stock = (float)r.real(.04 * full, 4.0 * full, full);
        h.drift = (float)r.real(-.25, .25);
        for (float& x : h.road) x = (float)r.real(0, 8.0 * goodInfo(g).daily, goodInfo(g).daily);
        h.trail.get(r, 0, 8.0 * (double)goodInfo(g).cents);
        h.habit = (float)r.real(-.30, .45);
        return true;
    }
    if (r.is("cause")) {
        TradeCause c;
        c.kind = causeByKey(r.token());
        c.from = (int)r.num(-1, 1000000); c.until = (int)r.num(c.from, (int64_t)c.from + 60, c.from);
        c.strength = (float)r.real(.2, 1.5, 1.0);
        if (c.kind >= 0 && m_causes.size() < 24) m_causes.push_back(c);
        return true;
    }
    return false;
}

} // namespace pm
