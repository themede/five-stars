#include "TradeStaff.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
float clamp1(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
const TraitInfo kTraits[kWorkTraits] = {
    { "none", "", "Nobody has anything to say about them, which is something." },
    { "early", "Up with the milk", "Half an hour early every morning, and cross with whoever is not." },
    { "owl", "Night owl", "Comes alive when the street lamps do. Before noon, do not speak to them." },
    { "careful", "Takes care", "Slow. Nothing they have wrapped has ever come undone." },
    { "charmer", "Knows everybody", "People come in for a paper and leave with a paper and a life story." },
    { "fingers", "Good with money", "Counts it very fast, and it is not always the same afterwards." },
    { "proud", "Proud", "Does the work of two, as long as nobody tells them how." },
    { "student", "Studying at night", "Reads under the counter. Will be somebody, but not on Tuesdays." },
    { "gossip", "Talks", "Knows what the shop over the road pays for its eggs." },
    { "clumsy", "Drops things", "Means well. The plates know it." },
    { "singer", "Sings", "In tune, mostly. Some come for it. Some do not." },
    { "gambler", "Plays the horses", "In a wonderful mood on Mondays or a dreadful one." },
    { "mother", "Four at home", "Never ill, never late, gone on the minute." },
    { "union", "Reads the small print", "Knows how long a break is. Tells the others." },
    { "honest", "Honest to a fault", "Once ran three streets after somebody with eleven cents." },
    { "dreamer", "Elsewhere", "Gives change for the bill they were thinking of." },
    { "strong", "Strong as a horse", "Carries two crates where others carry one, and hums." },
    { "cousin", "Has a cousin", "Whatever you need, there is a cousin. He is usually outside." },
};
const char* const kFirst[] = { "Rosa", "Milo", "Agnes", "Teodor", "Pearl", "Ishaan", "Lucia", "Desmond", "Hana", "Otis", "Marta", "Jun", "Bettina", "Curtis", "Noor", "Felix",
    "Odessa", "Pavel", "Winnie", "Amadou", "Greta", "Salvo", "Ines", "Rufus", "Mei", "Conrad", "Dolores", "Yusuf", "Harriet", "Leon", "Bruna", "Clyde", "Sunita", "Casimir", "Vera", "Malik" };
const char* const kLast[] = { "Imhof", "Okafor", "Brandt", "Castellano", "Rhee", "Dombrowski", "Whitlock", "Acosta", "Lindgren", "Haddad", "Moreau", "Pruitt", "Yamane", "Gallo", "Feeney",
    "Novak", "Sorensen", "Batista", "Quill", "Achterberg", "Diallo", "Marsh", "Petrakis", "Oyelaran", "Vance", "Kowal", "Bianchi", "Tran", "Mendes", "Hollis", "Zeller", "Crane" };
template <size_t N> const char* of(const char* const (&a)[N], uint32_t h) { return a[h % N]; }
}

const char* workRoleName(WorkRole r) {
    static const char* const n[kWorkRoles] = { "Counter", "Cook", "Barkeep", "Mechanic", "Driver", "Dispatcher", "Porter", "Watchman" };
    return (int)r >= 0 && r < WorkRole::Count ? n[(int)r] : "Hand";
}
Cents workRoleWage(WorkRole r) {
    static const Cents c[kWorkRoles] = { 2400, 3000, 3000, 4200, 2800, 3000, 2100, 2600 };
    return c[std::min(std::max((int)r, 0), kWorkRoles - 1)];
}
const TraitInfo& traitInfo(WorkTrait t) { return kTraits[std::min(std::max((int)t, 0), kWorkTraits - 1)]; }
const char* shiftName(Shift s) {
    static const char* const n[] = { "6 to 14", "14 to 22", "22 to 6" };
    return n[std::min(std::max((int)s, 0), 2)];
}

std::string Worker::first() const { return of(kFirst, tradeMix(seed + 3u)); }
std::string Worker::name() const { return first() + " " + of(kLast, tradeMix(seed + 11u)); }
bool Worker::works(int day, Shift s) const {
    return s == shift && TradeDate{ day }.weekday() != off && day > sickTill && day > awayTill;
}
float Worker::speed() const {
    float v = .55f + .75f * hand;
    switch (trait) {
    case WorkTrait::Careful:   v *= .86f; break;
    case WorkTrait::Proud:     v *= 1.14f; break;
    case WorkTrait::Strong:    v *= role == WorkRole::Porter || role == WorkRole::Mechanic ? 1.20f : 1.05f; break;
    case WorkTrait::EarlyBird: v *= shift == Shift::Morning ? 1.12f : .97f; break;
    case WorkTrait::NightOwl:  v *= shift == Shift::Morning ? .84f : 1.10f; break;
    case WorkTrait::Dreamer:   v *= .92f; break;
    case WorkTrait::Student:   v *= .95f; break;
    default: break;
    }
    return v * (.70f + .30f * clamp1(mood * 1.6f, 0, 1)) * (1.0f - .30f * tired);
}
float Worker::grace() const {
    float v = 1.7f * (manner - .5f) + .5f * (mood - .5f);
    if (trait == WorkTrait::Charmer) v += .30f;
    if (trait == WorkTrait::Singer) v += (seed & 3u) ? .16f : -.14f;
    if (trait == WorkTrait::Careful) v += .10f;
    if (trait == WorkTrait::Gossip) v += .06f;
    return clamp1(v, -1, 1);
}

Worker makeWorker(uint32_t seed, WorkRole role, int day, float quality) {
    TradeRand r(seed);
    Worker w;
    w.seed = seed; w.role = role; w.since = day;
    w.trait = r.chance(.12f) ? WorkTrait::None : (WorkTrait)(1 + r.dice(kWorkTraits - 1));
    auto num = [&](float mid) { return clamp1(mid + .17f * r.bell(), .05f, .97f); };
    w.hand = num(.30f + .40f * quality);
    w.manner = num(.35f + .30f * quality);
    w.honest = num(.80f);
    w.stamina = num(.60f);
    if (w.trait == WorkTrait::Fingers) { w.honest = r.in(.10f, .40f); w.hand = std::min(.97f, w.hand + .12f); }
    if (w.trait == WorkTrait::Honest) w.honest = 1.0f;
    if (w.trait == WorkTrait::Mother) { w.stamina = .95f; w.honest = std::max(w.honest, .8f); }
    if (w.trait == WorkTrait::Charmer) w.manner = std::max(w.manner, .75f);
    w.mood = r.in(.55f, .80f);
    w.off = r.chance(.6f) ? 6 : r.dice(7);
    w.shift = w.trait == WorkTrait::NightOwl ? Shift::Evening : Shift::Morning;
    w.wage = fairWage(w, 1.0f);
    w.claims = r.chance(.55f) ? r.dice(30) : -r.dice(8);          // most think well of themselves
    w.wage = shareOf(w.wage, 1.0 + .006 * w.claims) / 50 * 50;
    return w;
}
Cents fairWage(const Worker& w, float index) {
    return shareOf(workRoleWage(w.role), (.62 + .60 * w.hand + .16 * w.manner) * index) / 50 * 50;
}

void staffDay(Worker& w, int day, Cents fair, float best, bool busy, TradeRand& r, std::vector<StaffWord>& out) {
    const bool there = TradeDate{ day }.weekday() != w.off && day > w.sickTill && day > w.awayTill;
    auto word = [&](StaffDid d, const std::string& t, Cents c = 0) { out.push_back({ d, w.id, c, t }); };
    // ---- how it goes with them
    const float pay = (float)w.wage / (float)std::max<Cents>(100, fair);
    float to = .62f + .9f * clamp1(pay - 1.0f, -.4f, .3f) - .25f * w.tired - .12f * (float)std::min(w.unpaid, 5);
    if (w.trait == WorkTrait::Gambler) to += TradeDate{ day }.weekday() == 0 ? r.in(-.35f, .35f) : 0.0f;
    if (w.trait == WorkTrait::Union) to -= busy ? .10f : 0.0f;
    if (w.trait == WorkTrait::Mother && w.shift != Shift::Morning) to -= .18f;
    if (w.trait == WorkTrait::NightOwl && w.shift == Shift::Morning) to -= .15f;
    if (w.trait == WorkTrait::EarlyBird && w.shift == Shift::Night) to -= .20f;
    w.mood = clamp1(w.mood + .07f * (to - w.mood) + .012f * r.bell(), 0, 1);
    w.tired = clamp1(w.tired + (there ? (busy ? .10f : .045f) * (1.25f - w.stamina) - .035f : -.45f), 0, 1);
    if (!there) return;
    // ---- learning: fast at the beginning, and from others
    const float was = w.hand;
    w.hand = std::min(.98f, w.hand + .0022f * (1.0f - w.hand) + .006f * std::max(0.0f, best - w.hand));
    if ((int)(was * 5) != (int)(w.hand * 5)) word(StaffDid::Learned, w.first() + (w.hand > .8f ? " could run the place alone by now." : " is getting the hang of it."));
    // ---- falling ill
    float ill = .008f + .03f * w.tired + (w.mood < .3f ? .02f : 0.0f);
    if (w.trait == WorkTrait::Mother) ill = 0;
    if (r.chance(ill)) {
        w.sickTill = day + 1 + r.dice(3);
        word(StaffDid::Sick, w.first() + (w.mood < .3f ? " has telephoned. A cough, with a radio on behind it." : " has telephoned. You could hear it was true."));
        return;
    }
    if (w.trait == WorkTrait::Clumsy && r.chance(.03f)) word(StaffDid::Broke, w.first() + " has dropped a tray. It took a while to finish.", 600 + r.dice(1800));
    if (w.trait == WorkTrait::Singer && r.chance(.015f)) word(StaffDid::Brilliant, "People stood in the door today to hear " + w.first() + ".");
    // ---- wanting more, and going
    if (w.unpaid >= 4 || (w.mood < .14f && r.chance(.22f))) {
        word(StaffDid::Quits, w.unpaid >= 4 ? w.first() + " cannot eat promises, and has gone." : w.first() + " has hung up the apron. It was not thrown, but it was not folded.");
        return;
    }
    if (pay < .93f && day - w.asked > 24 && w.days(day) > 14 && r.chance(w.trait == WorkTrait::Proud || w.trait == WorkTrait::Union ? .16f : .06f)) {
        w.asked = day;
        const Cents more = std::max(fair, shareOf(w.wage, 1.08)) / 50 * 50;
        word(StaffDid::WantsMore, w.first() + " would like a word about money. " + tradeMoney(more, true) + " a day, not " + tradeMoney(w.wage, true) + ".", more);
    }
}

Cents staffTakes(Worker& w, Cents takings, float watch, TradeRand& r, bool& caught) {
    caught = false;
    // Most would never. Some would when they feel it is owed to them.
    const float want = clamp1(.62f - w.honest - .35f * (w.mood - .5f) + .05f * (float)w.unpaid, 0, .6f);
    if (want <= 0 || takings < 2000 || !r.chance(want * 1.3f)) return 0;
    const Cents c = std::min(shareOf(takings, r.in(.02f, .07f) * (1.0f - .65f * watch)), (Cents)9000);
    if (c < 100) return 0;
    w.taken += c;
    caught = r.chance(.015f + .22f * watch);
    return c;
}

// ============================ looking for work ================================
void TradeHands::day(int day, const float need[kWorkRoles], TradeRand& r) {
    // They find something else, or give up on the city.
    for (size_t i = 0; i < m_all.size();) {
        if (day - m_all[i].since > 3 && r.chance(.22f)) m_all.erase(m_all.begin() + (std::ptrdiff_t)i);
        else ++i;
    }
    float whole = 0;
    for (int k = 0; k < kWorkRoles; ++k) whole += .25f + need[k];
    while ((int)m_all.size() < 5 || ((int)m_all.size() < kMost && r.chance(.35f))) {
        float at = r.unit() * whole;
        int role = 0;
        while (role + 1 < kWorkRoles && (at -= .25f + need[role]) > 0) ++role;
        Worker w = makeWorker(r.next(), (WorkRole)role, day, r.unit());
        w.id = m_next++;
        m_all.push_back(w);
    }
}
bool TradeHands::take(int id, Worker& out) {
    for (size_t i = 0; i < m_all.size(); ++i) {
        if (m_all[i].id != id) continue;
        out = m_all[i];
        m_all.erase(m_all.begin() + (std::ptrdiff_t)i);
        return true;
    }
    return false;
}

void putWorker(TradeWriter& w, const Worker& k) {
    w.num(k.id).num(k.seed).num((int)k.role).word(traitInfo(k.trait).key).real(k.hand).real(k.manner).real(k.honest).real(k.stamina).num(k.wage).real(k.mood).real(k.tired)
        .num((int)k.shift).num(k.off).num(k.since).num(k.sickTill).num(k.awayTill).num(k.asked).num(k.unpaid).num(k.claims).num(k.taken);
}
bool getWorker(TradeReader& r, Worker& k) {
    k.id = (int)r.num(0, 1000000000); k.seed = (uint32_t)r.num(0, 0xffffffffll, 1); k.role = (WorkRole)r.num(0, kWorkRoles - 1);
    const std::string t = r.token();
    for (int i = 0; i < kWorkTraits; ++i) if (t == kTraits[i].key) k.trait = (WorkTrait)i;
    k.hand = (float)r.real(.05, .98, .5); k.manner = (float)r.real(.05, .98, .5); k.honest = (float)r.real(0, 1, .8); k.stamina = (float)r.real(.05, .98, .6);
    k.wage = r.num(100, 100000, 3000); k.mood = (float)r.real(0, 1, .6); k.tired = (float)r.real(0, 1);
    k.shift = (Shift)r.num(0, 2); k.off = (int)r.num(0, 6, 6); k.since = (int)r.num(-1000, 1000000); k.sickTill = (int)r.num(-1, 1000000, -1); k.awayTill = (int)r.num(-1, 1000000, -1);
    k.asked = (int)r.num(-100, 1000000, -100); k.unpaid = (int)r.num(0, 100); k.claims = (int)r.num(-50, 50); k.taken = r.num(0, kMostCents);
    return k.id > 0;
}
void TradeHands::save(TradeWriter& w) const {
    w.line("hands").num(m_next);
    for (const Worker& k : m_all) { w.line("hand"); putWorker(w, k); }
}
bool TradeHands::load(TradeReader& r) {
    if (r.is("hands")) { m_all.clear(); m_next = (int)r.num(1, 1000000000, 1); return true; }
    if (r.is("hand")) {
        Worker k;
        if (getWorker(r, k) && (int)m_all.size() < kMost) { atLeast(k.id); m_all.push_back(k); }
        return true;
    }
    return false;
}

} // namespace pm
