// See TowerPuzzles.h.
#include "TowerPuzzles.h"
#include "../world/NyTowerStorey.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm {

// ---- the safe ----
void TowerSafe::make(uint32_t seed) {
    TowerDice g(seed);
    for (int& c : code) c = g.n(6);
    tried = 0; open = false; log.clear();
}
bool TowerSafe::enter(const int d[3]) {
    if (open || tried >= kTries) return open;
    int right = 0, near_ = 0, a[6] = {}, b[6] = {};
    for (int i = 0; i < 3; ++i) if (d[i] == code[i]) ++right; else { ++a[code[i]]; ++b[std::min(5, std::max(0, d[i]))]; }
    for (int i = 0; i < 6; ++i) near_ += std::min(a[i], b[i]);
    ++tried;
    char line[64];
    std::snprintf(line, sizeof line, "%d %d %d   %d right, %d elsewhere\n", d[0], d[1], d[2], right, near_);
    log += line;
    open = right == 3;
    return open || tried < kTries;
}

// ---- the market ----
void TowerMarket::make(uint32_t seed) {
    m_g = TowerDice(seed);
    static const char* const names[] = { "OSTRANDER STEEL", "GULL & BAY SHIPPING", "NORTHERN WOOL", "VESTA LAMPS", "PLUMB OIL", "HUDSON TEA" };
    all.clear();
    for (const char* n : names) { Share s; s.name = n; s.price = 12.0f + 70 * m_g.f(); s.was = s.price; s.drift = 0; s.hold = 6 + 20 * m_g.f(); all.push_back(s); }
    tape = "THE BELL HAS RUNG";
    m_next = 4; spent = 0;
}
void TowerMarket::tick(float dt) {
    for (Share& s : all) {
        if ((s.hold -= dt) <= 0) { s.drift = 0; s.hold = 20 + 30 * m_g.f(); }
        s.was = s.price;
        s.price = std::max(2.0f, s.price * (1 + dt * s.drift + .007f * std::sqrt(dt) * (m_g.f() - .5f) * 2));
    }
    if ((m_next -= dt) > 0) return;
    // News first, the price after it: slowly, so that whoever reads is ahead of whoever watches.
    m_next = 14 + 16 * m_g.f();
    Share& s = all[(size_t)m_g.n((int)all.size())];
    const bool up = m_g.n(2) != 0, hoax = m_g.n(6) == 0;
    static const char* const good[] = { "WINS A LARGE ORDER", "TO PAY A DIVIDEND", "FINDS WHAT IT DUG FOR", "CHAIRMAN BUYS HIS OWN" };
    static const char* const poor[] = { "WAREHOUSE UNDER WATER", "ACCOUNTANT CANNOT BE FOUND", "MEN WALK OUT", "LOSES ITS CASE" };
    tape = std::string(s.name) + " " + (up ? good : poor)[m_g.n(4)];
    s.drift = (up ? 1.0f : -1.0f) * (hoax ? -.0015f : .0018f + .0020f * m_g.f());
    s.hold = 24 + 18 * m_g.f();
}
int TowerMarket::buy(int i, int cash) {
    if (i < 0 || i >= (int)all.size()) return 0;
    Share& s = all[(size_t)i];
    const int cost = (int)std::ceil(s.price * 10 * 1.01f);       // lots of ten, a hundredth for the house
    if (cost > cash) return 0;
    s.own += 10; s.paid += cost; spent += cost;
    return -cost;
}
int TowerMarket::sell(int i) {
    if (i < 0 || i >= (int)all.size() || all[(size_t)i].own <= 0) return 0;
    Share& s = all[(size_t)i];
    const int got = (int)(s.price * (float)s.own * .99f);
    spent -= s.paid; s.paid = 0; s.own = 0;
    return got;
}
int TowerMarket::worth() const {
    float w = 0;
    for (const Share& s : all) w += s.price * (float)s.own * .99f;
    return (int)w;
}

// ---- the mail ----
void TowerMail::make(int tower, uint32_t seed, int letters) {
    TowerDice g(seed);
    sack.clear(); at = 0; good = 0;
    const std::vector<TowerStoreyPlan>& all = towerPlans(tower);
    std::vector<int> known;
    for (int i = 1; i + 1 < (int)all.size(); ++i) {
        if (!all[(size_t)i].tenant[0]) continue;
        int same = 0;                                           // a name on two storeys would have two right answers
        for (const TowerStoreyPlan& p : all) same += std::string(p.tenant) == all[(size_t)i].tenant;
        if (same == 1) known.push_back(i);
    }
    if (known.size() < 4) { known.clear(); for (int i = 1; i + 1 < (int)all.size(); ++i) known.push_back(i); }
    if (known.size() < 4) return;
    const bool named = towerPlans(tower)[(size_t)known[0]].tenant[0] != 0;
    static const char* const who[] = { "MR. A. LUND", "MRS. PELL", "THE CASHIER", "MISS OKORO", "MR. J. SARTO", "THE SECRETARY", "DR. WEISS", "MR. T. QUAN", "WHOM IT CONCERNS" };
    for (int k = 0; k < letters; ++k) {
        Letter l;
        l.right = known[(size_t)g.n((int)known.size())];
        const TowerStoreyPlan& p = all[(size_t)l.right];
        l.to = std::string(who[g.n(9)]) + ",  " + (named && p.tenant[0] ? p.tenant : p.name);
        const int place = g.n(4);
        for (int i = 0; i < 4; ++i) {
            if (i == place) { l.offer[i] = l.right; continue; }
            for (int tries = 0; tries < 60; ++tries) {
                const int o = known[(size_t)g.n((int)known.size())];
                bool taken = o == l.right;
                for (int j = 0; j < i; ++j) taken = taken || l.offer[j] == o;
                if (!taken) { l.offer[i] = o; break; }
            }
        }
        sack.push_back(l);
    }
}
bool TowerMail::put(int which) {
    if (done() || which < 0 || which > 3) return false;
    const bool ok = sack[at].offer[which] == sack[at].right;
    good += ok; ++at;
    return ok;
}

// ---- the case ----
void TowerCase::make(uint32_t seed) {
    TowerDice g(seed);
    static const char* const people[] = { "the porter", "the nephew", "the bookkeeper", "the widow", "the pianist", "the chauffeur", "the tailor", "the lodger" };
    static const char* const places[] = { "the bar", "the garage", "the lobby", "the kitchen", "the roof" };
    static const char* const what[] = { "a missing ring", "a forged will", "a burnt ledger", "a stolen violin", "a broken window worth nine thousand dollars", "a horse sold twice" };
    int who[4];
    for (int i = 0; i < 4; ++i) { bool again; do { who[i] = g.n(8); again = false; for (int j = 0; j < i; ++j) again = again || who[j] == who[i]; } while (again); }
    // Where they truly were at ten: two together in one place, the others in two others.
    const int a = g.n(5), b = (a + 1 + g.n(4)) % 5;
    int c;
    do c = g.n(5); while (c == a || c == b);
    int order[4] = { 0, 1, 2, 3 };
    for (int i = 3; i > 0; --i) std::swap(order[i], order[g.n(i + 1)]);
    int at[4];
    at[order[0]] = at[order[1]] = a; at[order[2]] = b; at[order[3]] = c;
    liar = order[3];                                            // alone, and says he was with somebody
    title = std::string("The matter of ") + what[g.n(6)];
    about = "Four people were in the house at ten that evening. Three tell the truth. Who does not?";
    said.assign(4, "");
    auto cap = [](std::string s) { s[0] = (char)(s[0] - 'a' + 'A'); return s; };
    const std::string A = people[who[order[0]]], B = people[who[order[1]]], C = people[who[order[2]]], D = people[who[order[3]]];
    said[(size_t)order[0]] = cap(A) + ": \"I was in " + places[a] + " at ten. " + cap(B) + " was there too. Nobody else.\"";
    said[(size_t)order[1]] = g.n(2) ? cap(B) + ": \"" + cap(A) + " and I were alone in " + places[a] + ".\"" : cap(B) + ": \"At ten I was with " + A + ". There were two of us.\"";
    said[(size_t)order[2]] = cap(C) + ": \"I sat in " + places[b] + " by myself until eleven. Not a soul came in.\"";
    // The lie goes against two of them: against one it would be word against word.
    if (g.n(2)) { said[(size_t)order[3]] = cap(D) + ": \"I looked into " + places[a] + " at ten. It was dark and there was nobody there.\""; why = cap(A) + " and " + B + " were both in " + places[a] + " at ten."; }
    else { said[(size_t)order[3]] = cap(D) + ": \"I looked into " + places[a] + " at ten and stayed. There were three of us.\""; why = cap(A) + " and " + B + " were alone in " + places[a] + "."; }
}

// ---- the order ----
const char* TowerOrder::dish(int i) {
    static const char* const names[kDishes] = { "Soup", "Hash", "Two eggs", "Pie", "Liver and onions", "Toast" };
    return names[std::min(kDishes - 1, std::max(0, i))];
}
void TowerOrder::make(uint32_t seed, int length) {
    TowerDice g(seed);
    want.clear(); at = 0;
    for (int i = 0; i < length; ++i) { int d; do d = g.n(kDishes); while (i > 0 && d == want.back()); want.push_back(d); }
}
std::string TowerOrder::called() const {
    std::string s;
    for (size_t i = 0; i < want.size(); ++i) s += std::string(i ? ",  then " : "") + dish(want[i]);
    return s + "!";
}
bool TowerOrder::send(int d) {
    if (done()) return true;
    if (want[at] == d) { ++at; return true; }
    at = 0;
    return false;
}

// ---- the story ----
void TowerStory::make(uint32_t seed, const std::vector<std::string>& today) {
    TowerDice g(seed);
    notes.clear(); used = value = wrong = 0;
    // What happens in the streets today is true; whoever has been outside knows it.
    for (size_t i = 0; i < today.size() && i < 3; ++i) notes.push_back({ today[i], true, 3 });
    static const Note plain[] = {
        { "The bridge is still standing, says an engineer", true, 1 }, { "Trains run at night, and are cold", true, 1 }, { "A cab may be hailed at the kerb", true, 1 }, { "Pigeons remain", true, 1 },
        { "The ferry crosses all day", true, 1 }, { "Lunch is served above the second floor", true, 1 },
    };
    static const Note wild[] = {
        { "The river to be closed on Sunday", false, 0 }, { "The mayor seen to be a twin", false, 0 }, { "All bridges sold to a man in a hat", false, 0 }, { "Whale takes the subway", false, 0 },
        { "The moon postponed", false, 0 }, { "The park to be moved uptown", false, 0 }, { "Every clock in the city is right", false, 0 }, { "Lifts will go sideways from Monday", false, 0 },
    };
    int p = g.n(6), w = g.n(8);
    while (notes.size() < 4) notes.push_back(plain[(p++) % 6]);
    for (int i = 0; i < 3; ++i) notes.push_back(wild[(w += 3) % 8]);
    for (int i = (int)notes.size() - 1; i > 0; --i) std::swap(notes[(size_t)i], notes[(size_t)g.n(i + 1)]);
}
void TowerStory::use(int i) {
    if (done() || i < 0 || i >= (int)notes.size() || notes[(size_t)i].used) return;
    Note& n = notes[(size_t)i];
    n.used = true; ++used;
    value += n.weight; wrong += !n.truth;
}

} // namespace pm
