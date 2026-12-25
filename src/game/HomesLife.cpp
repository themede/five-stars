#include "Homes.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
HomesOut no(HomeWhy w) { HomesOut o; o.say = homeWhyText(w); return o; }

// What can be made with what is in the icebox. `gear` is how many things for the
// kitchen have to stand about before one bothers.
constexpr HomeMeal kMeals[] = {
    { "Toast and jam",        "The end of the loaf, held to its best.",              2,  10, 10, .20f, 0 },
    { "Fried eggs",           "Two, and a third that broke.",                        3,  15, 16, .20f, 0 },
    { "Soup from a tin",      "It says chicken. There is a picture of one.",          3,  15, 18, .10f, 0 },
    { "Coffee, very strong",  "Not a meal. Try telling it that.",                     2,  10,  4, .90f, 0 },
    { "Spaghetti",            "For four, eaten by one, standing up.",                  6,  35, 32, .30f, 1 },
    { "Pancakes",             "The first is for the cat.",                             5,  30, 28, .40f, 1 },
    { "Pot roast",            "Three hours. The whole stair knows.",                  14, 180, 60, .60f, 2 },
    { "Fish, off the pier",   "Lemon, butter, and the window open.",                   9,  40, 45, .50f, 2 },
    { "Sunday dinner",        "Everything on the stove at once, and all of it ready.", 22, 150, 80, .90f, 4 },
};
constexpr int kMealCount = (int)(sizeof kMeals / sizeof kMeals[0]);

// Named for the colours Soldier::drawPedestrian gives them.
struct Outfit { const char* name; Vec3 tint; };
const Outfit& outfitOf(int i) {
    static const Outfit own{ "What you came in", { .13f, .15f, .13f } };
    static const Outfit k[12] = {
        { "Fire-red shirt",     { .65f, .12f, .087f } }, { "Harbour blue shirt", { .11f, .32f, .59f } }, { "Straw jacket",     { .76f, .52f, .17f } },
        { "Bottle green coat",  { .11f, .33f, .24f } },  { "Plum black suit",    { .18f, .14f, .21f } }, { "Cream linen",      { .76f, .66f, .54f } },
        { "Red work jacket",    { .36f, .12f, .22f } },  { "Blue zip jacket",    { .08f, .16f, .23f } }, { "Teal overshirt", { .16f, .50f, .51f } },
        { "Olive field coat",   { .44f, .48f, .30f } },  { "Rust city coat",     { .78f, .35f, .19f } }, { "Slate sports coat", { .42f, .41f, .51f } } };
    return i >= 0 && i < 12 ? k[i] : own;
}
// Left on the hangers by whoever lived there before: one thing to a home.
constexpr int kLeft[kHomes] = { 0, 3, 4, 2, 1, 5, 3, 4 };

// Who comes to the door. `%` in what they say is the price or the name of the thing.
enum Deal : int { Pie, Landlord, Peddler, Collection, Noise, Parcel, Cards, Painter, Ball, Buyer, Friend, Super, Lost, Singers };
struct Visit { const char* who; const char* says; const char* yes; const char* no; };
constexpr Visit kVisits[] = {
    { "The neighbour from below", "I made two pies. Nobody needs two pies.",                                         "Take it, warmly",    "Say you have eaten" },
    { "The landlord",             "I was passing. So was the first of the month. It comes to %.",                      "Pay him",            "Be out, loudly" },
    { "A man with a van",         "Fell behind the van, not off it. % and it stays here: ",                          "Buy it",             "Not today" },
    { "Two ladies with a tin",    "It is for the settlement house. Five dollars buys a week of soup.",                "Give five dollars",  "Close the door gently" },
    { "The man through the wall", "I know every note of that by now. Every one. It is the same ones each time.",       "Play it lower",      "Turn it up" },
    { "A boy with a parcel",      "This is for the other door. They are never in. Will you take it?",                  "Take it in for them", "Open it yourself" },
    { "Three men in shirtsleeves", "We are a hand short downstairs. % to sit down, and it doubles or it does not.",    "Sit in",             "You know how that ends" },
    { "The painter upstairs",     "I must eat and you have walls. %, and you choose where it hangs.",                  "Buy the picture",    "Admire it, briefly" },
    { "A girl, out of breath",    "Our ball is on your roof. Or on your terrace. It is somewhere up.",                "Throw it down",      "What ball?" },
    { "A lady in a good hat",     "I saw it from the stair. I will give you % for it, and I have a cab waiting: ",    "Let it go",          "It stays" },
    { "Somebody you once helped", "You will not remember. I do. I owe you this since the winter before last.",         "Take it",            "Let it be, and shake hands" },
    { "The super",                "They sent me for a leak. There is no leak. I have the whole hour. Shall I look at the pipes?", "Let him in", "The pipes are fine" },
    { "A man with a suitcase",    "This was my door. Four years ago. Could I see the window once more?",              "Show him the window", "It is not a good time" },
    { "A choir, small",           "We know three songs. We are told that is two too many.",                            "Hear all three",     "One is plenty" },
};
constexpr int kVisitors = (int)(sizeof kVisits / sizeof kVisits[0]);
std::string filled(const char* text, const std::string& with) {
    std::string t = text;
    const size_t at = t.find('%');
    if (at != std::string::npos) t.replace(at, 1, with);
    return t;
}
}

int homeMeals() { return kMealCount; }
const HomeMeal& homeMeal(int i) { return kMeals[std::min(std::max(i, 0), kMealCount - 1)]; }
const char* homeOutfitName(int o) { return outfitOf(o).name; }
Vec3 homeOutfitTint(int o) { return outfitOf(o).tint; }

// ---- sleep ----------------------------------------------------------------------------

HomeSleep Homes::sleepTill(HomeKind k, float hour, const HomesFeed& f) const {
    HomeSleep s;
    s.hours = std::fmod(hour - f.hour + 48.0f, 24.0f);
    if (s.hours < .25f || s.hours > 23.5f) s.hours = s.hours < .25f ? s.hours + .5f : 23.5f;
    if (!lives(k)) s.why = HomeWhy::NotYours;
    else if (f.stars > 0 || f.fighting) s.why = HomeWhy::NotNow;
    // The best bed there is; a sofa bed counts for what it is.
    float bed = 0;
    for (const HomeItem& i : m_items)
        if (i.home == k && i.slot >= 0 && homeThing(i.thing).gift == HomeGift::Sleep) bed = std::max(bed, homeThing(i.thing).comfort);
    s.bed = bed > 0;
    if (!s.bed && s.why == HomeWhy::Fine) s.why = HomeWhy::NoBed;
    // Eight hours in a poor room on a mattress mend a half, in a good one everything.
    const float well = .45f + .035f * bed + .0045f * comfort(k);
    s.health = std::min(100.0f - std::min(f.health, 100.0f), s.hours * 13.0f * well);
    // Past nine hours one only lies there.
    s.fresh = std::min(1.0f, well) * std::min(1.0f, s.hours / 7.0f);
    return s;
}

HomesOut Homes::sleep(HomeKind k, float hour, const HomesFeed& f) {
    const HomeSleep s = sleepTill(k, hour, f);
    if (s.why != HomeWhy::Fine) return no(s.why);
    HomesOut o;
    o.good = true;
    o.hours = s.hours;
    o.health = s.health;
    o.breath = 1;
    if (s.hours >= 3) o.stars = 1;
    // A nap after a night does not undo the night. The clock will take these hours off again.
    if (s.fresh >= m_fresh || m_freshFor <= s.hours) { m_fresh = s.fresh; m_freshFor = 14.0f + s.hours; }
    else m_freshFor += s.hours;
    if (m_playing >= 0) { m_playing = -1; o.music = true; }
    o.say = s.hours < 3 ? "A nap. The street went on without you." : s.fresh > .85f ? "You slept like a stone, and got up like a person."
          : s.fresh > .6f ? "You slept. The radiator did not." : "Some sleep. Some of it on the floor.";
    return o;
}

float Homes::mending(const HomesFeed& f) const {
    const int k = homeAt(f.feet);
    if (k < 0 || !lives((HomeKind)k) || f.stars > 0) return 0;
    return .10f + .005f * comfort((HomeKind)k);
}

// ---- the stove, the hangers, the brick --------------------------------------------------

HomeWhy Homes::canCook(HomeKind k, int meal, const HomesFeed& f) const {
    if (!lives(k)) return HomeWhy::NotYours;
    if (!powered(k)) return HomeWhy::NoPower;
    if (meal < 0 || meal >= kMealCount) return HomeWhy::Nothing;
    if (f.stars > 0 || f.fighting) return HomeWhy::NotNow;
    if (f.cash < kMeals[meal].cost) return HomeWhy::TooDear;
    return HomeWhy::Fine;
}
HomesOut Homes::cook(HomeKind k, int meal, const HomesFeed& f) {
    if (const HomeWhy w = canCook(k, meal, f); w != HomeWhy::Fine) return no(w);
    const HomeMeal& m = kMeals[meal];
    HomesOut o;
    if (gifts(k, HomeGift::Cooking) < m.gear) { o.say = "Not with one pan. The kitchen wants more in it."; return o; }
    if (m_full > 0 && m.health > 5) { o.say = "You could not eat another thing."; return o; }
    o.good = true;
    o.cash = -m.cost;
    o.hours = (float)m.minutes / 60.0f;
    o.health = m.health;
    o.breath = m.breath;
    if (m.health > 5) m_full = 2.0f + o.hours + m.health * .03f;
    o.say = std::string(m.name) + ". " + m.line;
    return o;
}

HomesOut Homes::wear(int outfit, const HomesFeed& f) {
    unsigned have = m_clothes;
    for (int k = 0; k < kHomes; ++k) if (lives((HomeKind)k)) have |= 1u << kLeft[k];
    if (outfit < -1 || outfit > 11 || (outfit >= 0 && !(have >> outfit & 1u)) || outfit == f.outfit) return no(HomeWhy::Nothing);
    HomesOut o;
    o.good = true;
    o.outfit = outfit;
    o.stars = 1;                                             // they are looking for the other jacket
    m_clothes = have;                                        // what was left there is his, once worn
    o.say = std::string(homeOutfitName(outfit)) + ". It will do.";
    return o;
}

int Homes::stashMost(HomeKind k) const {
    return lives(k) ? (state(k).hold == HomeHold::Owned ? 10000 : 2500) + 2500 * std::min(gifts(k, HomeGift::Hiding), 4) : 0;
}
HomesOut Homes::putBy(HomeKind k, int dollars, const HomesFeed& f) {
    if (!lives(k)) return no(HomeWhy::NotYours);
    HomeState& h = m_home[(int)k];
    const int room = std::max(0, stashMost(k) - h.stash);
    const int n = dollars > 0 ? std::min({ dollars, std::max(f.cash, 0), room }) : std::max(dollars, -h.stash);
    HomesOut o;
    if (n == 0) { o.say = dollars > 0 ? (f.cash <= 0 ? "You have nothing to put there." : "The brick will not go back in. It wants more places to hide things.") : "There is nothing behind it but dust."; return o; }
    h.stash += n;
    o.good = true;
    o.cash = -n;
    o.say = n > 0 ? "Behind the brick. Nobody saw." : "In your pocket again.";
    return o;
}

// ---- the door ------------------------------------------------------------------------------

void Homes::schedule(float atLeast, float upTo) { m_knock = atLeast + (upTo - atLeast) * chance(); }

bool Homes::mayVisit(int who, HomeKind k) const {
    switch (who) {
    case Landlord: return state(k).owed > 0;
    case Noise:    return m_playing >= 0 || (gifts(k, HomeGift::Music) > 0 && !m_quiet);
    case Peddler: case Painter: return boxed() + 4 < kHomeBoxes;
    case Buyer:
        for (const HomeItem& i : m_items) if (i.home == k && i.slot >= 0 && homeThing(i.thing).price >= 100) return true;
        return false;
    case Friend:   return m_day > 5;
    default:       return who >= 0 && who < kVisitors;
    }
}

void Homes::knock(const HomesFeed& f, int who) {
    const int here = homeAt(f.feet);
    if (here < 0 || !lives((HomeKind)here) || who < 0 || who >= kVisitors) return;
    m_door = (HomeKind)here;
    if (!mayVisit(who, m_door)) return;
    if (m_owedPie && who != Landlord) { who = Pie; m_owedPie = false; }       // the other door says thank you
    m_who = m_last = who;
    m_about = -1;
    m_wait = 100.0f;
    const Visit& v = kVisits[who];
    int price = 0;
    std::string about;
    if (who == Landlord) price = state(m_door).owed;
    if (who == Collection) price = 5;
    if (who == Cards) price = 10 + 10 * (int)(dice() % 4u);
    if (who == Peddler || who == Painter) {
        // Something with a price, and under it: a van is not a shop.
        for (int tries = 0; tries < 60; ++tries) {
            const int t = (int)(dice() % (unsigned)homeThings());
            const HomeThing& h = homeThing(t);
            if (h.price < 40 || h.price > 700 || (who == Painter) != (h.sort == HomeSort::Pictures)) continue;
            m_about = t;
            price = (int)std::lround((float)h.price * (who == Painter ? .75f : .65f));
            about = h.name;
            break;
        }
        if (m_about < 0) { m_about = homeFind("Water towers"); price = 80; about = homeThing(m_about).name; }
    }
    if (who == Buyer) {
        int best = -1;
        for (size_t i = 0; i < m_items.size(); ++i)
            if (m_items[i].home == m_door && m_items[i].slot >= 0 && homeThing(m_items[i].thing).price >= 100 && (best < 0 || dice() % 3u == 0)) best = (int)i;
        m_about = best;
        price = (int)std::lround((float)homeThing(m_items[(size_t)best].thing).price * (.8f + .1f * (float)(dice() % 4u)));   // never above what it costs new, by much
        price = std::min(price, homeThing(m_items[(size_t)best].thing).price);
        about = homeThing(m_items[(size_t)best].thing).name;
    }
    m_caller.here = true;
    m_caller.who = v.who;
    m_caller.says = filled(v.says, "$" + std::to_string(price)) + (about.empty() ? "" : about + ".");
    m_caller.answer[0] = v.yes;
    m_caller.answer[1] = v.no;
    m_caller.price = price;
}

HomesOut Homes::answer(int which, const HomesFeed& f) {
    if (!m_caller.here || m_who < 0) return no(HomeWhy::Nothing);
    const int who = m_who, price = m_caller.price;
    const bool yes = which == 0;
    HomesOut o;
    o.good = true;
    if (yes && (who == Peddler || who == Painter || who == Collection || who == Cards) && f.cash < price) { o.good = false; o.say = homeWhyText(HomeWhy::TooDear); return o; }
    auto cheer = [&](float hours) { m_fresh = std::max(m_fresh, .5f); m_freshFor = std::min(m_freshFor + hours, 30.0f); };
    switch (who) {
    case Pie:        if (yes) { o.health = 30; o.say = "Apple. Still too hot."; cheer(2); } else o.say = "She leaves it on the mat anyway."; break;
    case Landlord:
        if (yes) { o = pay(m_door, f); if (!o.good) return o; }
        else { o.good = false; o.say = "He writes something down. He has a small book for it."; }
        break;
    case Peddler: case Painter:
        if (yes) {
            HomeItem it;
            it.thing = m_about;
            it.look = (int)(dice() % (unsigned)homeThing(m_about).looks());
            m_items.push_back(it);
            o.cash = -price;
            o.say = std::string(homeThing(m_about).name) + " is in a box in the hall.";
        } else o.say = who == Painter ? "He looks at your walls with pity." : "The van is still running.";
        break;
    case Collection: if (yes) { o.cash = -5; cheer(4); o.say = "They write your name in the book. It feels all right."; } else o.say = "The tin rattles away down the stair."; break;
    case Noise:
        if (yes) { m_quiet = true; if (m_playing >= 0) { m_playing = -1; o.music = true; } cheer(1); o.say = "He nods. He even hums it, going back."; }
        else o.say = "He has a broom, it turns out.";
        break;
    case Parcel:
        if (yes) { m_owedPie = true; o.say = "It ticks. No, that is the clock."; }
        else { o.cash = 8 + (int)(dice() % 15u); o.good = false; o.say = "Socks, and a little money in an envelope. You feel like the envelope."; m_freshFor *= .5f; }
        break;
    case Cards:
        if (yes) { const bool win = dice() % 2u == 0; o.cash = win ? price : -price; o.good = win; o.hours = 1; o.say = win ? "Two pair, and nobody believed it." : "He had it all along."; }
        else o.say = "They find a fourth. There is always a fourth.";
        break;
    case Ball:       if (yes) { cheer(3); o.say = "A good throw. There is applause from the street."; } else o.say = "By evening it is on the landing. Flat."; break;
    case Buyer:
        if (yes && m_about >= 0) { o.cash = price; o.say = std::string(homeThing(m_items[(size_t)m_about].thing).name) + " goes down the stair in a good hat's cab."; o.moved = true; o.music = m_playing == m_about; drop(m_about); }
        else o.say = "She will ask again. That sort does.";
        break;
    case Friend:     if (yes) { o.cash = 20 + 5 * (int)(dice() % 9u); o.say = "Folded very small, and carried a long time."; } else { cheer(6); o.say = "A good handshake."; } break;
    case Super:
        if (yes) { m_home[(int)m_door].owed = std::max(0, m_home[(int)m_door].owed - 5); cheer(2); o.say = "He finds a leak. He looks very happy."; }
        else o.say = "He listens at the wall a while and goes.";
        break;
    case Lost:       if (yes) { cheer(5); o.say = "He looks for a minute. Then he says: they moved the tree."; } else { o.good = false; o.say = "The suitcase goes down one step at a time."; } break;
    default:         if (yes) { cheer(3); o.health = 5; o.say = "The third one is about a goat."; } else o.say = "It was the goat one."; break;
    }
    m_caller = HomeCaller();
    m_who = m_about = -1;
    schedule(6, 16);
    return o;
}

} // namespace pm
