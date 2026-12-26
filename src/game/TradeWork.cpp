// TradeWork.cpp - see TradeWork.h.
#include "TradeWork.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
std::string cents(Cents c) { return tradeMoney(c, true); }
const char* const kWho[] = { "A man in a hurry", "A lady with a parcel", "A boy with exact ideas", "Two nurses", "A driver, engine running", "A student", "Somebody's uncle", "A woman in a red coat", "A policeman off duty", "A tourist with a map" };
// Four answers, the right one somewhere among them, none twice.
void deal(WorkTurn& t, TradeRand& r, const std::string& right, std::vector<std::string> wrong) {
    std::vector<std::string> w;
    for (const std::string& s : wrong) if (s != right && std::find(w.begin(), w.end(), s) == w.end()) w.push_back(s);
    while (w.size() > 3) w.erase(w.begin() + r.dice((int)w.size()));
    t.n = (int)w.size() + 1; t.right = r.dice(t.n);
    for (int i = 0, k = 0; i < t.n; ++i) t.answer[i] = i == t.right ? right : w[(size_t)k++];
}
std::string list(const std::vector<std::string>& v) { std::string s; for (size_t i = 0; i < v.size(); ++i) s += (i ? (i + 1 == v.size() ? " and " : ", ") : "") + v[i]; return s.empty() ? "plain" : s; }

void cart(WorkTurn& t, float level, TradeRand& r) {
    static const char* const top[] = { "onions", "mustard", "kraut", "ketchup", "relish", "chilli" };
    std::vector<int> on;
    const int n = 2 + (level > .4f) + (level > .75f && r.chance(.6f));
    while ((int)on.size() < n) { const int k = r.dice(6); if (std::find(on.begin(), on.end(), k) == on.end()) on.push_back(k); }
    int no = r.dice(6); while (std::find(on.begin(), on.end(), no) != on.end()) no = (no + 1) % 6;
    auto name = [&](std::vector<int> v) { std::sort(v.begin(), v.end()); std::vector<std::string> s; for (int k : v) s.push_back(top[k]); return list(s); };
    std::vector<std::string> said; for (int k : on) said.push_back(top[k]);
    t.says = r.chance(.5f) ? "\"One, with " + list(said) + ". And no " + top[no] + ".\"" : "\"No " + std::string(top[no]) + "! " + list(said) + ".\"";
    std::vector<std::string> bad;
    for (int i = 0; i < 6; ++i) { std::vector<int> v = on; const int at = r.dice((int)v.size()); int to = i % 2 ? no : r.dice(6); while (std::find(v.begin(), v.end(), to) != v.end()) to = (to + 1) % 6; v[(size_t)at] = to; bad.push_back(name(v)); }
    { std::vector<int> v = on; v.pop_back(); bad.push_back(name(v)); }
    deal(t, r, name(on), bad);
    t.ask = "What goes on it?"; t.worth = 450;
}
void news(WorkTurn& t, float level, TradeRand& r) {
    static const char* const what[] = { "The Lantern", "A Lantern and matches", "The racing paper", "A magazine about boats", "Two Lanterns", "Chewing gum and a map" };
    const Cents price = level < .35f ? 25 * (1 + r.dice(15)) : 5 * (5 + r.dice(90)), gave = price < 100 && r.chance(.5f) ? 100 : price < 500 ? 500 : 1000;
    const Cents back = gave - price;
    t.says = "\"" + std::string(what[r.dice(6)]) + ".\" " + cents(price) + ". The hand holds out " + tradeMoney(gave) + ".";
    deal(t, r, cents(back), { cents(back + 10), cents(std::max<Cents>(5, back - 10)), cents(back + 100), cents(std::max<Cents>(5, back - 25)), cents(back + 50), cents(back + 5) });
    t.ask = "What do you give back?"; t.worth = price;
}
void bodega(WorkTurn& t, float level, TradeRand& r) {
    static const struct { const char* n; int c; } item[] = { { "milk", 135 }, { "bread", 110 }, { "coffee", 125 }, { "a dozen eggs", 215 }, { "cat food", 85 }, { "a light bulb", 95 }, { "soap", 120 }, { "a sandwich", 475 }, { "beer", 180 }, { "aspirin", 240 }, { "bananas", 90 }, { "batteries", 310 } };
    const int n = 2 + (level > .5f);
    std::vector<int> v; Cents sum = 0; std::vector<std::string> s;
    while ((int)v.size() < n) { const int k = r.dice(12); if (std::find(v.begin(), v.end(), k) == v.end()) { v.push_back(k); sum += item[k].c; s.push_back(std::string(item[k].n) + " " + cents(item[k].c)); } }
    t.says = "On the counter: " + list(s) + ".";
    deal(t, r, cents(sum), { cents(sum + 10), cents(sum - 10), cents(sum + 100), cents(sum - 100 > 0 ? sum - 100 : sum + 20), cents(sum + 5), cents(sum - 5) });
    t.ask = "What does it come to?"; t.worth = sum;
}
void bar(WorkTurn& t, float level, TradeRand& r) {
    if (r.chance(.22f)) {                              // not everybody should have another
        static const struct { const char* says; int right; } c[] = { { "He holds on to the counter as if it were moving. \"Same again.\"", 1 }, { "She has car keys in her hand, and has missed the pocket twice. \"One for the road.\"", 2 }, { "He looks fifteen, in his father's jacket. \"Whisky,\" he says, an octave too low.", 1 }, { "She puts her book down. It is her first tonight. \"A glass of red, please.\"", 0 } };
        const auto& k = c[r.dice(4)];
        t.says = k.says; t.answer[0] = "Pour it"; t.answer[1] = "Water, and a kind word"; t.answer[2] = "Call a cab, keep the keys"; t.n = 3; t.right = k.right; t.ask = "And now?"; t.worth = 600;
        return;
    }
    static const char* const d[] = { "a pale ale", "a stout", "a gin and tonic", "an old-fashioned", "a glass of red", "a ginger beer", "a rye, no ice", "a rye with ice" };
    const int n = level > .55f ? 3 : 2;
    std::vector<int> v; while ((int)v.size() < n) { const int k = r.dice(8); if (std::find(v.begin(), v.end(), k) == v.end()) v.push_back(k); }
    auto name = [&](const std::vector<int>& q) { std::vector<std::string> s; for (int k : q) s.push_back(d[k]); return list(s); };
    t.says = "\"" + name(v) + ". No, wait. ";
    const int at = r.dice(n); int to = r.dice(8); while (std::find(v.begin(), v.end(), to) != v.end()) to = (to + 1) % 8;
    const std::vector<int> was = v;
    if (r.chance(.6f)) { t.says += std::string("Not ") + d[v[(size_t)at]] + ". Make that " + d[to] + ".\""; v[(size_t)at] = to; } else t.says += "No. That is right.\"";
    std::vector<int> a = v; a[(size_t)((at + 1) % n)] = (to + 3) % 8; std::vector<int> b = was; b[(size_t)((at + 1) % n)] = to;
    std::vector<int> c = v; c[(size_t)at] = (to + 5) % 8;
    deal(t, r, name(v), { name(was), name(a), name(b), name(c) });
    if (t.n < 2) { t.n = 2; t.right = 0; t.answer[1] = "a glass of water"; }
    t.ask = "What do you pour?"; t.worth = 650 * n;
}
void garage(WorkTurn& t, float level, TradeRand& r) {
    static const struct { const char* says; const char* right; } c[] = {
        { "\"It whistles when I start, and then it stops.\"", "The fan belt" }, { "\"It pulls to the left when I brake. Only when I brake.\"", "A brake that sticks" }, { "\"There is steam, and it smells sweet.\"", "The radiator" }, { "\"In the mornings it only clicks.\"", "The battery" },
        { "\"Blue smoke, and I buy more oil than petrol.\"", "Piston rings" }, { "\"It hums above forty. The faster, the higher.\"", "A wheel bearing" }, { "\"The engine races, but the car thinks about it.\"", "The clutch" }, { "\"The wheel shakes in my hands at fifty.\"", "Wheels out of balance" },
        { "\"It clanks when I go over the tram lines.\"", "A shock absorber" }, { "\"It is so loud now that people wave.\"", "The exhaust" }, { "\"It coughs, but only when it rains.\"", "The ignition leads" }, { "\"The tyres are bald, but only on the inside.\"", "The tracking" } };
    const int n = level < .4f ? 8 : 12, k = r.dice(n);
    t.says = c[k].says;
    std::vector<std::string> bad; for (int i = 0; i < n; ++i) if (i != k) bad.push_back(c[i].right);
    deal(t, r, c[k].right, bad);
    t.ask = "What is it?"; t.worth = 7500;
}
void cabs(WorkTurn& t, float level, TradeRand& r) {
    static const char* const at[] = { "the terminal", "the hospital", "the bridge", "the park gate", "the ferry", "the opera", "the market" };
    static const char* const who[] = { "Lou", "Mrs. Petrakis", "Young Sam", "Dov", "Ines" };
    const int n = level > .5f ? 4 : 3; const int rush = r.dice(3);
    t.says = std::string("\"A cab to ") + at[r.dice(7)] + (rush == 0 ? ", and quickly, she is having it now!\"" : rush == 1 ? ". There are five of us, and a cello.\"" : ". I will not get in with somebody who smokes.\"");
    int best = -1; float bestV = 1e9f; std::vector<std::string> a; int start = r.dice(5);
    for (int i = 0; i < n; ++i) {
        const int m = 2 + r.dice(9); const bool big = i == (int)(t.says.size() % (size_t)n) || r.chance(.25f), smokes = !big ? r.chance(.5f) : r.chance(.3f);
        a.push_back(std::string(who[(start + i) % 5]) + ": " + std::to_string(m) + " min" + (big ? ", the big car" : "") + (smokes ? ", smokes" : ""));
        const float v = (float)m + .01f * (float)i + (rush == 1 && !big ? 100.0f : 0) + (rush == 2 && smokes ? 100.0f : 0);
        if (v < bestV) { bestV = v; best = i; }
    }
    t.n = n; for (int i = 0; i < n; ++i) t.answer[i] = a[(size_t)i];
    t.right = best; t.ask = "Whom do you send?"; t.worth = 1350;
}
}

WorkTurn workTurn(FirmKind k, float level, TradeRand& r) {
    WorkTurn t;
    t.who = kWho[r.dice(10)];
    switch (k) {
    case FirmKind::Cart: cart(t, level, r); break;
    case FirmKind::NewsStand: news(t, level, r); break;
    case FirmKind::Bodega: bodega(t, level, r); break;
    case FirmKind::Bar: bar(t, level, r); break;
    case FirmKind::Garage: garage(t, level, r); break;
    default: cabs(t, level, r); t.who = "The telephone"; break;
    }
    t.time = 13.0f - 5.0f * level;
    return t;
}

void TradeWork::begin(int site, FirmKind k, bool own, float skill, uint32_t seed) {
    *this = TradeWork();
    m_on = true; m_own = own; m_site = site; m_kind = k; m_skill = skill; m_r = TradeRand(seed);
    m_done.site = site; m_done.kind = k; m_done.own = own;
    m_wait = 1.2f; m_said = own ? "You tie the apron on. It is yours." : "\"There is the apron. Do not lean on that.\"";
}
void TradeWork::next() {
    if (m_n >= kTurns) { m_on = false; m_done.over = true; m_done.quick = m_done.right ? m_quick / (float)m_done.right : 0; return; }
    ++m_n;
    m_turn = workTurn(m_kind, std::min(1.0f, m_skill * .8f + .035f * (float)m_n), m_r);
    m_left = m_turn.time; m_key = -1; m_said.clear();
}
void TradeWork::stop() { if (!m_on) return; m_on = false; m_done.over = true; m_done.quick = m_done.right ? m_quick / (float)m_done.right : 0; }
void TradeWork::update(float dt, int key) {
    if (!m_on) return;
    if (m_wait > 0) { m_wait -= dt; if (m_wait <= 0) next(); return; }
    m_left -= dt;
    if (key < 0 || key >= m_turn.n) { if (m_left > 0) return; key = -2; }
    m_key = key; m_ok = key == m_turn.right;
    if (key == -2) { m_said = m_r.chance(.5f) ? "They look at the clock, and go." : "\"Never mind,\" they say. They do mind."; ++m_done.wrong; }
    else if (m_ok) {
        const float q = m_left / m_turn.time;
        ++m_done.right; ++m_done.served; m_quick += q; m_done.sales += m_turn.worth;
        if (q > .35f) { const Cents tip = std::max<Cents>(10, shareOf(std::min<Cents>(m_turn.worth, 2500), .22 * q)); m_done.tips += tip; m_said = q > .65f ? "\"That was quick.\" " + tradeMoney(tip, true) + " in the jar." : "A nod, and " + tradeMoney(tip, true) + " in the jar."; } else m_said = "\"Thank you.\"";
    } else { ++m_done.wrong; m_done.sales += m_turn.worth / 3; m_said = "\"That is not what I said.\" It was: " + m_turn.answer[m_turn.right] + "."; }
    m_wait = m_ok ? 1.1f : 2.2f;
}
bool TradeWork::take(Done& d) { if (!m_done.over) return false; d = m_done; m_done = Done(); return true; }

// ================================ a career ====================================
const char* workRankName(WorkRank r) { static const char* const n[] = { "Nobody yet", "Helper", "Hand", "First hand", "Shift leader", "Manager" }; return n[std::min(std::max((int)r, 0), 5)]; }
namespace { const float kNeed[] = { 0, 3, 14, 32, 56, 84 }; }
WorkRank TradeCareer::rank() const { int k = 0; while (k < 5 && name >= kNeed[k + 1]) ++k; return (WorkRank)k; }
float TradeCareer::toNext() const { const int k = (int)rank(); return k >= 5 ? 1.0f : (name - kNeed[k]) / (kNeed[k + 1] - kNeed[k]); }
Cents TradeCareer::wage(FirmKind k) const { return shareOf(workRoleWage(firmInfo(k).role), .55 + .16 * (double)(int)rank() + .3 * skill[(int)k]) / 100 * 100; }
const char* TradeCareer::refuses(int day, float hour, const TradeSite& s) const {
    const FirmInfo& f = firmInfo(s.kind);
    const bool open = f.shut > f.open ? hour >= (float)f.open && hour < (float)f.shut : f.shut == f.open || hour >= (float)f.open || hour < (float)f.shut;
    if (!open) return "They are shut. Come when there is something to do.";
    if (last == day && today >= 3) return "\"Three shifts in one day? Go home.\"";
    return nullptr;
}
Cents TradeCareer::finish(const TradeWork::Done& d, int day, std::string& said) {
    const float share = (float)d.right / (float)std::max(1, TradeWork::kTurns);
    float& s = skill[(int)d.kind];
    s = std::min(1.0f, s + .012f * (float)d.right * (1.15f - s) * (.6f + .8f * d.quick));
    best = std::max(best, d.right);
    if (d.own) { said = d.right >= 9 ? "You have still got it. Your people pretend not to have watched." : d.right >= 5 ? "A good shift. The jar is heavier." : "They are very polite about it, since it is yours."; return d.tips; }
    if (last != day) { last = day; today = 0; }
    ++today; ++shifts;
    const WorkRank was = rank();
    name = std::min(100.0f, std::max(0.0f, name + (share - .45f) * 3.6f + (d.right == TradeWork::kTurns ? 1.0f : 0)));
    const Cents pay = shareOf(wage(d.kind), std::min(1.0, .25 + .9 * share)) + d.tips;
    earned += pay;
    if ((int)rank() > (int)was) said = std::string("\"From tomorrow you are ") + (rank() == WorkRank::Manager ? "the manager" : rank() == WorkRank::Helper ? "one of us: a helper" : rank() == WorkRank::Hand ? "a proper hand" : rank() == WorkRank::FirstHand ? "first hand" : "shift leader") + ".\" It is said between two crates.";
    else said = d.right >= 9 ? "\"Where have you been all my life,\" says the foreman." : d.right >= 6 ? "\"You will do.\" It is praise, here." : d.right >= 4 ? "\"Well,\" says the foreman." : "\"It is not for everybody,\" says the foreman, kindly.";
    return pay;
}
void TradeCareer::save(TradeWriter& w) const { w.line("career").num(shifts).num(best).real(name).num(last).num(today).num(earned); for (float s : skill) w.real(s); }
bool TradeCareer::take(TradeReader& r) {
    if (!r.is("career")) return false;
    shifts = (int)r.num(0, 1000000); best = (int)r.num(0, TradeWork::kTurns); name = (float)r.real(0, 100); last = (int)r.num(-1, 1000000, -1); today = (int)r.num(0, 100); earned = r.num(0, kMostCents);
    for (float& s : skill) s = (float)r.real(0, 1);
    return true;
}

} // namespace pm
