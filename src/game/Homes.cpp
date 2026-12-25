#include "Homes.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
// A day of the game is a quarter of an hour, and three or four jobs in it bring a
// hundred dollars or so. The room on the roof costs one good day a week; the
// penthouse is for whoever has nothing left to want.
constexpr HomeTerms kTerms[kHomes] = {
    {  90,  2400, 12 },     // Walkup
    { 120,  3400, 16 },     // Railroad
    { 360, 14500, 48 },     // Brownstone
    { 260,  9500, 40 },     // Loft: all that air to heat
    { 150,  4600, 22 },     // Houseboat
    { 170,  5200, 20 },     // OverShop
    { 210,  7200, 30 },     // Porch
    { 900, 38000, 95 },     // Penthouse
};
int part(int price, float share) { return (int)std::lround((float)price * share); }
std::string money(int n) {
    std::string t = std::to_string(std::abs(n));
    for (int i = (int)t.size() - 3; i > 0; i -= 3) t.insert((size_t)i, ",");
    return (n < 0 ? "-$" : "$") + t;
}
HomesOut no(HomeWhy w) { HomesOut o; o.say = homeWhyText(w); return o; }
HomesOut yes(const std::string& say, int cash = 0) { HomesOut o; o.good = true; o.say = say; o.cash = cash; return o; }
}

const HomeTerms& homeTerms(HomeKind k) { return kTerms[(int)k]; }

const char* homeWhyText(HomeWhy w) {
    switch (w) {
    case HomeWhy::Fine:       return "";
    case HomeWhy::NotYours:   return "You do not live here.";
    case HomeWhy::TooDear:    return "You have not got the money.";
    case HomeWhy::NoFit:      return "It does not fit there.";
    case HomeWhy::InTheWay:   return "You are standing where it goes.";
    case HomeWhy::NoRoom:     return "There is no room for more boxes.";
    case HomeWhy::NotForSale: return "That is not sold. It is won.";
    case HomeWhy::Owing:      return "Settle what you owe first.";
    case HomeWhy::NoPower:    return "The power is cut off. Pay the bill at the telephone.";
    case HomeWhy::NoBed:      return "There is no bed.";
    case HomeWhy::NotNow:     return "Not now. Listen to it out there.";
    default:                  return "Nothing to do.";
    }
}

void HomesOut::add(const HomesOut& o) {
    good = good || o.good;
    cash += o.cash; health += o.health; breath += o.breath; hours += o.hours; stars += o.stars;
    if (o.outfit != -2) outfit = o.outfit;
    moved = moved || o.moved; music = music || o.music;
    if (!o.say.empty()) say = say.empty() ? o.say : say + " " + o.say;
}

// ---- what it costs ------------------------------------------------------------------

int Homes::weekly(HomeKind k) const {
    const HomeTerms& t = homeTerms(k);
    int n = t.bills + (state(k).hold == HomeHold::Owned ? t.price / 400 : t.rent);
    // Light and pumps are on the meter.
    for (const HomeItem& i : m_items) {
        if (i.home != k || i.slot < 0) continue;
        const HomeThing& h = homeThing(i.thing);
        n += h.sort == HomeSort::Lamps ? 1 : h.sort == HomeSort::Curios && h.price > 400 ? 2 : 0;
    }
    return n;
}
int Homes::price(HomeKind k) const { return homeTerms(k).price - state(k).deposit; }
int Homes::resale(HomeKind k) const { return part(homeTerms(k).price, kHomeResale) - state(k).owed; }

HomesOut Homes::rent(HomeKind k, const HomesFeed& f) {
    if (lives(k)) return no(HomeWhy::Nothing);
    if (f.cash < entry(k)) return no(HomeWhy::TooDear);
    HomeState& h = m_home[(int)k];
    h = HomeState();
    h.hold = HomeHold::Rented;
    h.due = m_day + kHomeWeek;
    h.deposit = homeTerms(k).rent;
    return yes(std::string("The key to ") + homePlan(k).address + " is yours.", -entry(k));
}

HomesOut Homes::buy(HomeKind k, const HomesFeed& f) {
    HomeState& h = m_home[(int)k];
    if (h.hold == HomeHold::Owned) return no(HomeWhy::Nothing);
    if (h.owed > 0) return no(HomeWhy::Owing);
    const int asked = price(k);
    if (f.cash < asked) return no(HomeWhy::TooDear);
    if (h.hold == HomeHold::None) h.due = m_day + kHomeWeek;
    h.hold = HomeHold::Owned;
    h.deposit = 0;
    h.late = 0;
    return yes(std::string("Signed. ") + homePlan(k).address + " belongs to you.", -asked);
}

// The money under the brick comes along, and the furniture goes into boxes.
HomesOut Homes::leave(HomeKind k, const HomesFeed&) {
    HomeState& h = m_home[(int)k];
    if (h.hold == HomeHold::None) return no(HomeWhy::NotYours);
    const int back = h.hold == HomeHold::Owned ? resale(k) : h.deposit - h.owed;
    if (h.hold == HomeHold::Rented && back + h.stash < 0) return no(HomeWhy::Owing);
    HomesOut o = yes(h.hold == HomeHold::Owned ? "Sold. The keys are on the counter." : "Notice given. The deposit comes back, less what was owed.", back + h.stash);
    empty(k);
    h = HomeState();
    m_caller = HomeCaller(); m_who = -1;
    o.moved = true;
    return o;
}

HomesOut Homes::pay(HomeKind k, const HomesFeed& f) {
    HomeState& h = m_home[(int)k];
    if (h.owed <= 0) return no(HomeWhy::Nothing);
    if (f.cash <= 0) return no(HomeWhy::TooDear);
    const int paid = std::min(h.owed, f.cash);
    h.owed -= paid;
    if (h.owed == 0) h.late = 0;
    return yes(h.owed ? "Something on account. " + money(h.owed) + " still to pay." : "Paid. The lights stay on.", -paid);
}

// Once a week. What cannot be paid waits, with a little on top; a home that is owned
// goes dark and one that is rented is lost in the third week, with the deposit.
HomesOut Homes::bill(HomeKind k, int cash) {
    HomesOut o;
    HomeState& h = m_home[(int)k];
    if (h.owed > 0) { ++h.late; h.owed += std::max(1, part(h.owed, .05f)); }
    h.owed += weekly(k);
    if (h.standing) {
        const int hidden = std::min(h.owed, h.stash), pocket = std::min(h.owed - hidden, std::max(cash, 0));
        h.stash -= hidden;
        h.owed -= hidden + pocket;
        o.cash = -pocket;
        if (h.owed == 0) {
            h.late = 0;
            o.good = true;
            o.say = std::string(homePlan(k).name) + ": this week's " + money(hidden + pocket) + " is paid.";
            return o;
        }
    }
    if (h.hold == HomeHold::Rented && h.late >= 2) {
        const int left = std::max(0, h.stash - std::max(0, h.owed - h.deposit));
        o.cash += left;
        o.say = std::string(homePlan(k).name) + ": the lock has been changed. Your things are in boxes.";
        o.moved = true;
        empty(k);
        h = HomeState();
        if (m_door == k) { m_caller = HomeCaller(); m_who = -1; }
        return o;
    }
    // More than a year of a house cannot be owed on it: it would be worth less than nothing.
    h.owed = std::min(h.owed, part(homeTerms(k).price, .5f));
    o.say = std::string(homePlan(k).name) + ": " + money(h.owed) + (h.late ? " owed, and it is late." : " to pay.");
    return o;
}

// ---- every frame ----------------------------------------------------------------------

HomesOut Homes::update(float dt, const HomesFeed& f) {
    HomesOut o;
    // Clothes and trophies come from elsewhere; here they are only kept.
    m_clothes |= f.clothes & 0xfffu;
    const unsigned fresh = f.awards & ~m_awards & ((1u << (int)HomeAward::Count) - 1u);
    if (fresh)
        for (int i = 0; i < homeThings(); ++i) {
            const HomeThing& t = homeThing(i);
            if (t.award == HomeAward::None || !(fresh >> (int)t.award & 1u)) continue;
            m_awards |= 1u << (int)t.award;
            bool have = false;
            for (const HomeItem& q : m_items) have = have || q.thing == i;
            if (have) continue;
            HomeItem it;
            it.thing = i;
            m_items.push_back(it);
            o.good = true;
            o.say = std::string("For the shelf at home: ") + t.name + ".";
        }

    float passed = 0;
    if (m_hour >= 0) {
        passed = f.hour - m_hour;
        if (passed < -1e-3f) {                               // midnight, or a sleep across it
            passed += 24.0f;
            ++m_day;
            int cash = f.cash;
            for (int k = 0; k < kHomes; ++k)
                if (m_home[k].hold != HomeHold::None && m_day >= m_home[k].due) {
                    m_home[k].due = m_day + kHomeWeek;
                    const HomesOut b = bill((HomeKind)k, cash);
                    cash += b.cash;
                    o.add(b);
                }
        }
        passed = std::max(passed, 0.0f);
    }
    m_hour = f.hour;
    m_freshFor = std::max(0.0f, m_freshFor - passed);
    m_full = std::max(0.0f, m_full - passed);

    // The door. The hours only count while there is somebody to open.
    const int here = homeAt(f.feet);
    const bool in = here >= 0 && lives((HomeKind)here);
    if (m_caller.here) {
        m_wait -= dt;
        if (!in || here != (int)m_door || m_wait <= 0 || f.stars > 0) {
            m_caller = HomeCaller(); m_who = -1;
            schedule(4, 9);
        }
    } else if (in) {
        m_knock = std::max(0.0f, m_knock - passed);
        if (m_knock <= 0 && f.hour > 9.0f && f.hour < 22.0f && f.stars == 0 && !f.fighting) {
            m_door = (HomeKind)here;
            int who = -1;
            for (int tries = 0; tries < 12 && who < 0; ++tries) { const int w = (int)(dice() % 14u); if (w != m_last && mayVisit(w, m_door)) who = w; }
            if (who >= 0) { knock(f, who); HomesOut k; k.say = "Somebody is at the door."; o.add(k); }
            else schedule(3, 6);
        }
    }
    return o;
}

int Homes::homeAt(const Vec3& feet) const {
    for (int k = 0; k < kHomes; ++k) if (homePlan((HomeKind)k).holds(feet, .3f)) return k;
    return -1;
}

HomeReach Homes::reach(const HomesFeed& f) const {
    HomeReach r;
    for (int k = 0; k < kHomes; ++k) {                       // the board on the pavement
        const HomePlan& p = homePlan((HomeKind)k);
        if (!lives((HomeKind)k) && !p.lift && length(f.feet - p.street) < 1.6f) { r.page = HomePage::Offer; r.home = (HomeKind)k; r.text = std::string("To let: ") + p.name; return r; }
    }
    const int k = homeAt(f.feet);
    if (k < 0) return r;
    r.home = (HomeKind)k;
    const HomePlan& p = homePlan(r.home);
    if (m_caller.here && m_door == r.home && length(f.feet - p.spot(HomeSpotKind::Door).at) < 2.2f) { r.page = HomePage::Caller; r.text = "Open the door"; return r; }
    float best = 1.15f;
    auto take = [&](HomePage page, const Vec3& at, float more, const char* text, int item = -1) {
        const float d = length(f.feet - at) - more;
        if (d < best) { best = d; r.page = page; r.item = item; r.text = text; }
    };
    if (!lives(r.home)) {
        for (const HomeSpot& s : p.spots) if (s.kind != HomeSpotKind::Bath) take(HomePage::Offer, s.at, 0, "To let: ask about this place");
        return r;
    }
    take(HomePage::Desk, p.spot(HomeSpotKind::Desk).at, 0, "Telephone: bills and furniture");
    take(HomePage::Kitchen, p.spot(HomeSpotKind::Kitchen).at, 0, "Cook something");
    take(HomePage::Wardrobe, p.spot(HomeSpotKind::Wardrobe).at, 0, "Open the wardrobe");
    take(HomePage::Stash, p.spot(HomeSpotKind::Stash).at, 0, "The loose brick");
    for (size_t i = 0; i < m_items.size(); ++i) {
        const HomeItem& it = m_items[i];
        if (it.home != r.home || it.slot < 0) continue;
        const HomeThing& t = homeThing(it.thing);
        if (t.gift != HomeGift::Sleep && t.gift != HomeGift::Music) continue;
        Vec3 lo, hi;
        p.slots[(size_t)it.slot].box(lo, hi);
        // To its edge, not its middle: a bed is two metres long.
        const Vec3 edge(clampf(f.feet.x, lo.x, hi.x), p.slots[(size_t)it.slot].at.y, clampf(f.feet.z, lo.z, hi.z));
        const Vec3 to(edge.x, std::fabs(edge.y - f.feet.y) < 1.7f ? f.feet.y : edge.y, edge.z);
        if (t.gift == HomeGift::Sleep) take(HomePage::Sleep, to, -.1f, "Sleep");
        else take(HomePage::Play, to, -.1f, m_playing == (int)i ? "Stop the music" : t.slots >> (int)HomeSlotKind::Top & 1u ? "Put something on" : "Play a little", (int)i);
    }
    return r;
}

// ---- the furniture ----------------------------------------------------------------------

int Homes::at(HomeKind k, int slot) const {
    for (size_t i = 0; i < m_items.size(); ++i) if (m_items[i].home == k && m_items[i].slot == slot && slot >= 0) return (int)i;
    return -1;
}
int Homes::boxed() const {
    int n = 0;
    for (const HomeItem& i : m_items) n += i.slot < 0;
    return n;
}
int Homes::gifts(HomeKind k, HomeGift g) const {
    int n = 0;
    for (const HomeItem& i : m_items) n += i.home == k && i.slot >= 0 && homeThing(i.thing).gift == g;
    return n;
}
void Homes::empty(HomeKind k) {
    for (size_t i = 0; i < m_items.size(); ++i) if (m_items[i].home == k) { m_items[i].slot = -1; if (m_playing == (int)i) m_playing = -1; }
}
void Homes::drop(int item) {
    m_items.erase(m_items.begin() + item);
    if (m_playing == item) m_playing = -1; else if (m_playing > item) --m_playing;
    if (m_about == item) m_about = -1; else if (m_about > item) --m_about;
}
int Homes::worth(int item) const { return part(homeThing(m_items[(size_t)item].thing).price, kThingResale); }
int Homes::paintCost(int thing) const { return std::max(4, part(homeThing(thing).price, kThingPaint)); }

HomeWhy Homes::fits(int thing, HomeKind k, int slot, const HomesFeed& f) const {
    if (!lives(k)) return HomeWhy::NotYours;
    const HomePlan& p = homePlan(k);
    if (!homeThingValid(thing) || slot < 0 || slot >= (int)p.slots.size() || !homeThing(thing).fits(p.slots[(size_t)slot])) return HomeWhy::NoFit;
    HomeSlot s = p.slots[(size_t)slot];
    const HomeThing& t = homeThing(thing);
    if (t.sort == HomeSort::Rugs || t.h < .10f || s.at.y > f.feet.y + 1.0f) return HomeWhy::Fine;
    s.w = t.w; s.d = t.d; s.h = t.h;
    Vec3 lo, hi;
    s.box(lo, hi);
    const float r = .30f;
    const bool in = f.feet.x > lo.x - r && f.feet.x < hi.x + r && f.feet.z > lo.z - r && f.feet.z < hi.z + r && f.feet.y < hi.y && f.feet.y + 1.8f > lo.y;
    return in ? HomeWhy::InTheWay : HomeWhy::Fine;
}

HomesOut Homes::buyThing(int thing, int look, HomeKind k, int slot, const HomesFeed& f) {
    if (!homeThingValid(thing)) return no(HomeWhy::Nothing);
    const HomeThing& t = homeThing(thing);
    if (t.price <= 0) return no(HomeWhy::NotForSale);
    if (f.cash < t.price) return no(HomeWhy::TooDear);
    if (const HomeWhy w = fits(thing, k, slot, f); w != HomeWhy::Fine) return no(w);
    if (boxed() + 2 >= kHomeBoxes) return no(HomeWhy::NoRoom);
    HomeItem it;
    it.thing = thing;
    it.look = std::min(std::max(look, 0), t.looks() - 1);
    m_items.push_back(it);
    HomesOut o = place((int)m_items.size() - 1, k, slot, f);
    o.cash = -t.price;
    o.say = std::string(t.name) + ", carried up and unpacked." + (o.say.empty() ? "" : " " + o.say);
    return o;
}

HomesOut Homes::place(int item, HomeKind k, int slot, const HomesFeed& f) {
    if (item < 0 || item >= (int)m_items.size()) return no(HomeWhy::Nothing);
    HomeItem& it = m_items[(size_t)item];
    if (const HomeWhy w = fits(it.thing, k, slot, f); w != HomeWhy::Fine) return no(w);
    const HomePlaced me{ k, slot, it.thing, it.look };
    HomesOut o;
    o.good = o.moved = true;
    for (size_t i = 0; i < m_items.size(); ++i) {
        HomeItem& q = m_items[i];
        if ((int)i == item || q.home != k || q.slot < 0 || !(q.slot == slot || homeClash(me, { k, q.slot, q.thing, q.look }))) continue;
        q.slot = -1;
        if (m_playing == (int)i) { m_playing = -1; o.music = true; }
        o.say = std::string(homeThing(q.thing).name) + " went into a box.";
    }
    it.home = k;
    it.slot = slot;
    return o;
}

HomesOut Homes::box(int item) {
    if (item < 0 || item >= (int)m_items.size() || m_items[(size_t)item].slot < 0) return no(HomeWhy::Nothing);
    if (boxed() >= kHomeBoxes) return no(HomeWhy::NoRoom);
    m_items[(size_t)item].slot = -1;
    HomesOut o = yes(std::string(homeThing(m_items[(size_t)item].thing).name) + " is in a box.");
    if (m_playing == item) { m_playing = -1; o.music = true; }
    o.moved = true;
    return o;
}

HomesOut Homes::paint(int item, int look, const HomesFeed& f) {
    if (item < 0 || item >= (int)m_items.size()) return no(HomeWhy::Nothing);
    HomeItem& it = m_items[(size_t)item];
    const HomeThing& t = homeThing(it.thing);
    if (look < 0 || look >= t.looks() || look == it.look) return no(HomeWhy::Nothing);
    if (f.cash < paintCost(it.thing)) return no(HomeWhy::TooDear);
    it.look = look;
    HomesOut o = yes(std::string(t.name) + ": " + homeLook(t.coat, look).name + " now.", -paintCost(it.thing));
    o.moved = true;
    return o;
}

HomesOut Homes::sell(int item) {
    if (item < 0 || item >= (int)m_items.size()) return no(HomeWhy::Nothing);
    const HomeThing& t = homeThing(m_items[(size_t)item].thing);
    if (t.price <= 0) { HomesOut o; o.say = "Not that. You won it."; return o; }
    HomesOut o = yes(std::string(t.name) + " is gone for " + money(worth(item)) + ".", worth(item));
    o.moved = m_items[(size_t)item].slot >= 0;
    o.music = m_playing == item;
    drop(item);
    return o;
}

void Homes::standing(std::vector<HomePlaced>& out) const {
    out.clear();
    for (const HomeItem& i : m_items) if (i.slot >= 0) out.push_back({ i.home, i.slot, i.thing, i.look });
}
void Homes::tried(const HomePlaced& piece, int moving, std::vector<HomePlaced>& out) const {
    out.clear();
    for (size_t i = 0; i < m_items.size(); ++i) {
        const HomeItem& q = m_items[i];
        if (q.slot < 0 || (int)i == moving) continue;
        const HomePlaced p{ q.home, q.slot, q.thing, q.look };
        if (q.home == piece.home && (q.slot == piece.slot || homeClash(piece, p))) continue;
        out.push_back(p);
    }
    out.push_back(piece);
}
int Homes::playingAt() const {
    if (m_playing < 0 || m_items[(size_t)m_playing].slot < 0) return -1;
    int n = 0;
    for (int i = 0; i < m_playing; ++i) n += m_items[(size_t)i].slot >= 0;
    return n;
}
HomesOut Homes::play(int item) {
    if (item < 0 || item >= (int)m_items.size() || m_items[(size_t)item].slot < 0 || homeThing(m_items[(size_t)item].thing).gift != HomeGift::Music) return no(HomeWhy::Nothing);
    HomesOut o;
    o.good = o.music = true;
    m_playing = m_playing == item ? -1 : item;
    return o;
}

// The second lamp of a room is worth less than the first and the seventh is a shop, so
// each sort counts by thirds less; and a big home wants more than a small one.
float Homes::comfort(HomeKind k) const {
    std::vector<HomePlaced> all;
    standing(all);
    return comfortOf(k, all);
}
float Homes::comfortOf(HomeKind k, const std::vector<HomePlaced>& all) const {
    if (!lives(k)) return 0;
    static const float house[kHomes] = { 6, 8, 16, 12, 12, 10, 14, 22 };
    std::vector<float> of[(int)HomeSort::Count];
    for (const HomePlaced& i : all) if (i.home == k) of[(int)homeThing(i.thing).sort].push_back(homeThing(i.thing).comfort);
    float sum = 0;
    for (std::vector<float>& v : of) {
        std::sort(v.rbegin(), v.rend());
        float share = 1;
        for (float c : v) { sum += c * share; share *= .67f; }
    }
    const float wants = 34.0f + .9f * (float)homePlan(k).slots.size();
    const float c = house[(int)k] + (100.0f - house[(int)k]) * (1.0f - std::exp(-1.35f * sum / wants));
    return state(k).late > 0 ? .6f * c : c;
}

} // namespace pm
