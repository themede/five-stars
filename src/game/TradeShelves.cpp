#include "TradeShelves.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
float clamp1(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
float unit(uint32_t h) { return (float)(tradeMix(h) >> 8) * (1.0f / 16777216.0f); }
bool fresh(ShopKind k) { return k == ShopKind::Bakery || k == ShopKind::Deli || k == ShopKind::Coffee || k == ShopKind::Pizza || k == ShopKind::Flowers || k == ShopKind::Diner; }
}

void TradeShelves::add(ShopKind kind, const std::string& name) {
    One s;
    s.at = shopAt(kind, name.c_str());
    if (m_at.count(s.at.key)) return;
    for (int i = 0; i < kItems; ++i) {
        s.mark[i] = 1.0f;
        const int n = i < (int)shopGoods(kind).size() ? shopShelf(s.at, (int)kind * 100 + i) : 0;
        s.left[i] = (float)n;
    }
    m_at[s.at.key] = (int)m_shops.size();
    m_shops.push_back(s);
}
TradeShelves::One* TradeShelves::find(uint32_t key) {
    const auto it = m_at.find(key);
    return it == m_at.end() ? nullptr : &m_shops[(size_t)it->second];
}

// ================================ the van =====================================
// What goes stale comes every morning but Sunday; the rest twice a week.
bool TradeShelves::comes(const ShopAt& s, int day) {
    const int wd = TradeDate{ day }.weekday();
    if (fresh(s.kind)) return wd != 6;
    const int a = (int)(tradeMix(s.key + 41u) % 3u);           // Mon, Tue or Wed, and three days on
    return wd == a || wd == a + 3;
}
int TradeShelves::comesAt(const ShopAt& s) { return fresh(s.kind) ? 5 + (int)(tradeMix(s.key + 43u) % 3u) : 9 + (int)(tradeMix(s.key + 43u) % 5u); }
int TradeShelves::nextVan(const ShopAt& s, int day, int hour) const {
    for (int d = 0; d < 8; ++d) if (comes(s, day + d) && (d > 0 || hour < comesAt(s))) return d;
    return 7;
}
float TradeShelves::cost(int id) const {
    const ShopMake& m = shopMake(id);
    const Cents usual = recipeCost(m.of);
    return usual > 0 ? (float)m_market.cost(m.of) / (float)usual : 1.0f;
}

void TradeShelves::van(One& s, float share) {
    const std::vector<ShopItem>& all = shopGoods(s.at.kind);
    for (int i = 0; i < (int)all.size() && i < kItems; ++i) {
        const int id = (int)s.at.kind * 100 + i;
        const ShopMake& m = shopMake(id);
        if (s.left[i] >= 0) {
            // As full as the scarcest thing in it allows. A shop is not first in the queue, nor last.
            float can = 1.0f;
            for (int k = 0; k < m.of.parts(); ++k) can = std::min(can, clamp1(1.7f * m_market.store(m.of.part[k].good), .1f, 1.0f));
            const float full = (float)std::max(0, shopShelf(s.at, id));
            s.left[i] = std::max(s.left[i], std::floor(full * can * share + .5f));
        }
        // The card: up at once when it hurts, down only when somebody might notice.
        const float right = (1.0f - m.share) * m_market.index() + m.share * cost(id);
        if (right > s.mark[i] * 1.04f || right < s.mark[i] * .93f) s.mark[i] = clamp1(s.mark[i] + .8f * (right - s.mark[i]), .5f, 2.8f);
    }
}

void TradeShelves::hour(int day, int hour, float busy) {
    for (One& s : m_shops) {
        if (hour == 0) { s.dealId = s.asked[0] = s.asked[1] = s.asked[2] = -1; s.regard = std::max(0.0f, s.regard - .12f); s.press *= .86f; }
        if (comes(s.at, day) && hour == comesAt(s.at)) van(s, 1.0f);
        if (!shopHours(s.at).open((float)hour + .5f)) continue;
        // A shelf is laid out for one delivery to the next; nobody is surprised by an empty hook at the end of it.
        const float days = fresh(s.at.kind) ? 1.0f : 3.2f, open = 13.0f;
        const std::vector<ShopItem>& all = shopGoods(s.at.kind);
        for (int i = 0; i < (int)all.size() && i < kItems; ++i) {
            if (s.left[i] <= 0) continue;
            const int id = (int)s.at.kind * 100 + i;
            const float full = (float)std::max(1, shopShelf(s.at, id));
            const float go = full * .82f / (days * open) * busy * std::pow(s.mark[i], -.8f) * (.4f + 1.2f * unit(s.at.key + (uint32_t)(day * 24 + hour) * 131u + (uint32_t)i * 7919u));
            s.left[i] = std::max(0.0f, s.left[i] - go);
        }
    }
}

// ================================ the price ===================================
int TradeShelves::known(const ShopAt& s) const { const float r = regard(s); return r >= 60 ? 2 : r >= 20 ? 1 : 0; }
float TradeShelves::regard(const ShopAt& s) const { const One* o = find(s.key); return o ? o->regard : 0.0f; }
void TradeShelves::regard(const ShopAt& s, float change) { if (One* o = find(s.key)) o->regard = clamp1(o->regard + change, 0, 100); }
void TradeShelves::agreed(const ShopAt& s, int id, int percent) { if (One* o = find(s.key)) { o->dealId = id; o->dealOff = std::min(std::max(percent, 0), 45); } }
void TradeShelves::press(const ShopAt& s, float share) { if (One* o = find(s.key)) o->press = clamp1(o->press + share, -.35f, .35f); }

ShopQuotes::Answer TradeShelves::ask(const ShopAt& at, int id) {
    Answer a;
    One* s = find(at.key);
    const int i = id % 100;
    if (!s || i >= kItems || id / 100 != (int)at.kind) { a.say = "\"The price is the price.\""; return a; }
    int n = 0;
    for (int k : s->asked) { if (k == id) { a.say = "\"You have asked me that already. It has not become cheaper.\""; return a; } n += k >= 0; }
    if (n >= 3) { a.say = "\"Three times is a hobby. Tomorrow.\""; return a; }
    s->asked[n] = id;
    // Whoever is known is listened to; whoever wants the last one is not. A chemist's scales and a bookmaker's odds do not talk.
    const uint32_t luck = tradeMix(at.key + (uint32_t)id * 977u + (uint32_t)(s->spent * 7 + n));
    float p = .28f + .006f * s->regard - .10f * (float)n;
    if (s->left[i] >= 0) { const float full = (float)std::max(1, shopShelf(at, id)); p += s->left[i] < .5f ? -1.0f : s->left[i] < .25f * full ? -.18f : s->left[i] > .7f * full ? .10f : 0; }
    if (s->mark[i] > 1.12f) p -= .10f;                 // he paid it himself
    if (at.kind == ShopKind::Pawn) p += .22f;
    if (shopItem(id) && shopItem(id)->odds > 0) p = 0;
    if (unit(luck) < p) {
        const int off_ = at.kind == ShopKind::Pawn ? 14 + (int)(luck % 12u) : 7 + (int)(luck % 9u) + (int)(s->regard * .05f);
        agreed(at, id, off_);
        s->regard = std::max(0.0f, s->regard - .6f);
        static const char* const yes[] = { "\"For you. Do not tell the one behind you.\"", "\"My wife is not here today. All right.\"", "\"Take it, before I count.\"", "\"You have an honest coat. All right.\"" };
        a.yes = true; a.say = yes[(luck >> 8) % 4u];
        return a;
    }
    s->regard = std::max(0.0f, s->regard - 1.5f);
    static const char* const no[] = { "\"Do I look like the city?\"", "\"The van costs me what it costs me.\"", "\"There is a shop two streets down that would say yes. It shut in April.\"", "He looks at the card, and then at you. The card stays as it is.", "\"If I start with you I never stop.\"" };
    a.say = no[(luck >> 8) % 5u];
    return a;
}

int TradeShelves::off(const One& s, int id) const {
    // The best of them counts, and a third of the rest: nobody adds up favours for you.
    const int kind = (int)s.at.kind;
    int part[4] = { std::min(std::max(favour[kind], 0), 60), s.regard >= 60 ? 10 : s.regard >= 20 ? 5 : 0, id == s.dealId ? s.dealOff : 0, 0 };
    const ShopHours h = shopHours(s.at);
    if ((s.at.kind == ShopKind::Bakery || s.at.kind == ShopKind::Flowers) && !h.always()) {
        const float to = h.to < h.from ? h.to + 24.0f : h.to, at = (float)now < h.from ? (float)now + 24.0f : (float)now;
        if (at >= to - 2.0f && at < to) part[3] = 30;
    }
    std::sort(part, part + 4);
    return std::min(65, part[3] + (part[0] + part[1] + part[2]) / 3);
}
int TradeShelves::price(const ShopAt& at, int id, int usual) const {
    const One* s = find(at.key);
    const int i = id % 100;
    if (!s || i >= kItems || id / 100 != (int)at.kind) return usual;
    const float p = (float)usual * s->mark[i] * (1.0f + s->press) * (1.0f - .01f * (float)off(*s, id));
    return std::max(1, (int)std::lround(p));
}
int TradeShelves::shelf(const ShopAt& at, int id, int usual) const {
    const One* s = find(at.key);
    const int i = id % 100;
    if (!s || i >= kItems || s->left[i] < 0) return usual;
    // bought() has already taken the player's own off this one.
    return (int)std::ceil(s->left[i] - .001f);
}
std::string TradeShelves::note(const ShopAt& at, int id) const {
    const One* s = find(at.key);
    const int i = id % 100;
    if (!s || i >= kItems) return "";
    if (const int o = off(*s, id); o >= 5) return std::to_string(o) + "% off";
    if (s->mark[i] > 1.12f || (s->left[i] >= 0 && s->left[i] < .5f)) {
        const ShopMake& m = shopMake(id);
        for (int k = 0; k < m.of.parts(); ++k) if (const std::string w = m_market.why(m.of.part[k].good); !w.empty()) return w;
        if (s->mark[i] > 1.12f) return "dear today";
    }
    return s->mark[i] < .90f ? "cheap today" : "";
}
void TradeShelves::bought(const ShopAt& at, int id, int paid) {
    One* s = find(at.key);
    if (!s) return;
    const int i = id % 100;
    if (i < kItems && s->left[i] > 0) s->left[i] = std::max(0.0f, s->left[i] - 1.0f);
    s->spent = std::min(s->spent + paid, 1000000000);
    s->regard = clamp1(s->regard + 1.2f + .06f * (float)std::min(paid, 60), 0, 100);
}
float TradeShelves::pawnShare(const ShopAt& at) const {
    // A man who knows you gives a little more; so does one whose window is empty.
    const One* s = find(at.key);
    return s ? 1.0f + .0022f * s->regard : 1.0f;
}

// ================================= keeping ====================================
void TradeShelves::save(TradeWriter& w) const {
    for (const One& s : m_shops) {
        w.line("shop").num(s.at.key).real(s.regard, 2).real(s.press, 6).num(s.spent).num(s.dealId).num(s.dealOff);
        const int n = std::min(kItems, (int)shopGoods(s.at.kind).size());
        w.num(n);
        for (int i = 0; i < n; ++i) w.real(s.mark[i], 6).real(s.left[i], 4);
        for (int k : s.asked) w.num(k);
    }
}
bool TradeShelves::take(TradeReader& r) {
    if (!r.is("shop")) return false;
    One* s = find((uint32_t)r.num(0, 0xffffffffll));
    if (!s) return true;                               // a shop that is gone, or not built yet
    s->regard = (float)r.real(0, 100); s->press = (float)r.real(-.35, .35); s->spent = (int)r.num(0, 1000000000);
    s->dealId = (int)r.num(-1, 100000, -1); s->dealOff = (int)r.num(0, 45);
    const int n = (int)r.num(0, kItems);
    for (int i = 0; i < n; ++i) {
        const float usual = s->left[i];
        s->mark[i] = (float)r.real(.5, 2.8, 1.0);
        const float left = (float)r.real(-1, 1000, usual);
        if (usual >= 0 && left >= 0) s->left[i] = left;       // a service stays one
    }
    for (int& k : s->asked) k = (int)r.num(-1, 100000, -1);
    return true;
}

} // namespace pm
