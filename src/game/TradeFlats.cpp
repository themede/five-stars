// TradeFlats.cpp - see TradeFlats.h.
#include "TradeFlats.h"
#include "TradeBank.h"
#include "TradeSites.h"
#include "TradeTax.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
const TenantInfo kTenant[kTenantKinds] = {
    { "clerk", "Files things at the gas company", "I am out by eight and back by six. I own one lamp.", .97f, .96f, .05f, .70f, 1.00f, "Irons a shirt every night at ten. You could set a clock by it." },
    { "student", "Studies the law, on tins of soup", "My uncle pays. He is very reliable, for an uncle.", .85f, .70f, .35f, .45f, .92f, "The uncle is not very reliable." },
    { "sax", "Plays the saxophone, nights", "I practise with a sock in it.", .88f, .60f, .95f, .60f, 1.02f, "There is no sock." },
    { "widow", "Has a pension and a canary", "I had the same flat for forty years, until they built a road through it.", 1.0f, .99f, .08f, .95f, .94f, "Scrubs the stairs on Saturdays, all of them. The house has never looked so well." },
    { "family", "Drives a tram; four children", "They are quieter than they look.", .95f, .85f, .70f, .50f, 1.08f, "They are exactly as loud as they look." },
    { "cook", "Cooks at a big hotel", "I am never at home, and when I am I sleep.", .93f, .88f, .20f, .60f, 1.03f, "Leaves soup outside the neighbours' doors." },
    { "painter", "Paints. Pictures, not walls", "The light! You have no idea what you have here.", .80f, .45f, .15f, .25f, .96f, "There is cobalt blue on the ceiling, and the floor will not come clean." },
    { "gambler", "In horses, he says", "Three months in advance, if Thursday goes well.", .70f, .30f, .30f, .55f, 1.15f, "Thursday did not go well." },
    { "nurse", "Night nurse at the General", "All I ask is that nobody hammers before noon.", .98f, .95f, .05f, .80f, .98f, "Set the arm of the boy downstairs, and would take nothing for it." },
    { "actor", "Between two plays", "You will have seen me. In the crowd, on the left.", .84f, .40f, .55f, .60f, 1.00f, "Dies loudly at eleven every evening. It is a rehearsal." },
    { "cats", "Retired; one cat", "One small cat. You will not know that it is there.", .96f, .94f, .25f, .35f, 1.05f, "Seven cats." },
    { "boxer", "Boxes, middleweight", "I hit people for a living, so at home I like it peaceful.", .90f, .65f, .20f, .65f, .97f, "Since he moved in nobody has broken into the house." },
    { "professor", "Teaches a language nobody speaks", "I have some books.", .94f, .92f, .04f, .75f, .99f, "Four thousand of them. The floor has begun to say so." },
    { "smuggler", "Import, export", "I pay in cash and I do not ask about the neighbours. You see?", .99f, .90f, .25f, .60f, 1.25f, "Men carry boxes up at three in the morning, and never any down." },
    { "baker", "Bakes at the corner, from two at night", "I go when others come. We shall never meet on the stairs.", .97f, .93f, .12f, .75f, .96f, "The whole house smells of rolls at six. Nobody has complained." },
};
const char* const kNames[] = { "Alder", "Bose", "Cattaneo", "Dufresne", "Ekholm", "Farrow", "Gutmann", "Hsu", "Iturbe", "Janssen", "Kaplow", "Lovat", "Mbeki", "Nardelli", "Oduya", "Pastor", "Quist", "Rosen", "Sandoval", "Tibbets", "Ueda", "Valcourt", "Wexler", "Yarrow", "Zielinski" };
const char* const kInit[] = { "Mr.", "Mrs.", "Miss", "Mr.", "Mrs." };
}

const TenantInfo& tenantInfo(TenantKind k) { return kTenant[std::min(std::max((int)k, 0), kTenantKinds - 1)]; }
std::string Tenant::name() const { return std::string(kInit[tradeMix(seed + 5u) % 5u]) + " " + kNames[tradeMix(seed + 9u) % 25u]; }
const char* flatFaultName(FlatFault f) {
    static const char* const n[] = { "", "a tap that never stops", "the boiler", "a broken window", "sparks in the wall", "a wet patch over the bed", "mice" };
    return n[std::min(std::max((int)f, 0), (int)FlatFault::Count - 1)];
}
Cents flatFaultCost(FlatFault f, int rooms) {
    static const Cents c[] = { 0, 2200, 14000, 3800, 9500, 17500, 4500 };
    return c[std::min(std::max((int)f, 0), (int)FlatFault::Count - 1)] * (3 + rooms) / 5;
}

Flat* TradeFlats::find(int id) { for (Flat& f : m_all) if (f.id == id) return &f; return nullptr; }
void TradeFlats::drop(int id) { for (size_t i = 0; i < m_all.size(); ++i) if (m_all[i].id == id) { m_all.erase(m_all.begin() + (std::ptrdiff_t)i); return; } }
void TradeFlats::buy(const FlatSite& s, int day, Cents paid, TradeRand& r) {
    if (find(s.id)) return;
    Flat f;
    f.id = s.id; f.since = day; f.paidFor = paid; f.rent = s.rent; f.fit = r.in(.55f, .85f);
    callers(f, s, day, 1.0f, r);
    m_all.push_back(f);
}
float TradeFlats::worth(const FlatSite& s, const Flat& f) { (void)s; return .60f + .55f * f.fit; }
Cents TradeFlats::value(const FlatSite& s, const Flat& f, float index) {
    Cents v = shareOf(s.price, (.72 + .33 * f.fit) * index);
    if (f.let()) v = shareOf(v, f.who.behind > 1 ? .88 : 1.04);       // a tenant who pays is worth something
    if (f.fault != FlatFault::None) v -= flatFaultCost(f.fault, s.rooms) * 3 / 2;
    return std::max(s.price / 4, v);
}
void TradeFlats::callers(Flat& f, const FlatSite& s, int day, float index, TradeRand& r) {
    f.looksDay = day;
    const Cents fair = shareOf(s.rent, worth(s, f) * index);
    for (Tenant& t : f.looks) {
        t = Tenant();
        // The dearer it is against what it is worth, the fewer climb the stairs.
        if (!r.chance(clampf(1.75f - 1.0f * (float)f.rent / (float)std::max<Cents>(100, fair), .04f, .95f))) continue;
        t.seed = r.next() | 1u;
        t.kind = (TenantKind)r.dice(kTenantKinds);
        for (const Tenant& o : f.looks) if (&o != &t && o.seed && o.kind == t.kind) t.kind = (TenantKind)((int)t.kind + 1 < kTenantKinds ? (int)t.kind + 1 : 0);
        t.offer = std::min(shareOf(f.rent, tenantInfo(t.kind).asks * r.in(.95f, 1.03f)), shareOf(fair, 1.35)) / 50 * 50;
        t.purse = r.in(.8f, 1.2f);
    }
}
bool TradeFlats::letTo(int id, int which, int day, TradeRand& r) {
    Flat* f = find(id);
    if (!f || f->let() || which < 0 || which > 2 || !f->looks[which].seed) return false;
    f->who = f->looks[which];
    f->who.since = day; f->who.behind = 0; f->who.mood = r.in(.65f, .85f);
    f->notice = -1;
    for (Tenant& t : f->looks) t = Tenant();
    return true;
}
bool TradeFlats::giveNotice(int id, int day) {
    Flat* f = find(id);
    if (!f || !f->let() || f->notice >= 0) return false;
    f->notice = day + (f->who.behind >= 3 ? 10 : 28);
    f->who.mood = std::min(f->who.mood, .25f);
    return true;
}
bool TradeFlats::mend(int id, TradeBank& bank, Cents& cost) {
    Flat* f = find(id);
    if (!f || f->fault == FlatFault::None) return false;
    cost = flatFaultCost(f->fault, 2);
    if (!bank.pay(cost, "Plumber and joiner")) return false;
    f->spent += cost; f->fault = FlatFault::None; f->who.mood = clampf(f->who.mood + .15f, 0, 1);
    return true;
}
bool TradeFlats::doUp(int id, TradeBank& bank, int rooms, Cents& cost) {
    Flat* f = find(id);
    if (!f || f->fit > .95f) return false;
    cost = 9000 + 7000 * (Cents)rooms;
    if (!bank.pay(cost, "Painters")) return false;
    f->spent += cost; f->fit = clampf(f->fit + .33f, 0, 1); f->who.mood = clampf(f->who.mood + .12f, 0, 1);
    return true;
}
void TradeFlats::forgive(int id) { if (Flat* f = find(id)) { f->who.behind = 0; f->who.mood = clampf(f->who.mood + .25f, 0, 1); f->who.purse = std::max(f->who.purse, .9f); } }
void TradeFlats::setRent(int id, Cents c) {
    Flat* f = find(id);
    if (!f) return;
    c = std::min<Cents>(std::max<Cents>(c, 1000), 200000);
    if (f->let() && c > f->who.offer) f->who.mood = clampf(f->who.mood - 1.6f * (float)(c - f->who.offer) / (float)std::max<Cents>(100, f->who.offer), 0, 1);
    if (f->let()) f->who.offer = c;
    f->rent = c;
}

void TradeFlats::day(int day, const std::vector<const FlatSite*>& sites, TradeBank& bank, TradeTax& tax, float index, TradeRand& r, std::vector<FlatWord>& out) {
    for (Flat& f : m_all) {
        const FlatSite* s = nullptr;
        for (const FlatSite* k : sites) if (k->id == f.id) s = k;
        if (!s) continue;
        auto say = [&](bool bad, const std::string& t) { out.push_back({ f.id, bad, t }); };
        const TenantInfo& k = tenantInfo(f.who.kind);
        // Rooms wear by being lived in, and by standing empty.
        f.fit = clampf(f.fit - (f.let() ? .0011f + .0022f * (1.0f - k.care) : .0010f), .05f, 1);
        if (f.fault == FlatFault::None && r.chance(.004f + .016f * (1.0f - f.fit))) {
            f.fault = (FlatFault)(1 + r.dice((int)FlatFault::Count - 1)); f.faultDay = day;
            say(true, s->name + ": " + flatFaultName(f.fault) + ".");
        }
        if (f.fault != FlatFault::None) f.fit = clampf(f.fit - (f.fault == FlatFault::Roof || f.fault == FlatFault::Tap ? .006f : .002f), .05f, 1);
        // Taxes of the house, heat, the man who sweeps: a part of it whether anybody lives there or not.
        if (TradeDate{ day }.weekday() == 0) { const Cents c = shareOf(s->rent, .16 * index); bank.take(c, s->name + ": dues"); tax.cost(c); f.spent += c; }
        if (!f.let()) {
            if (day - f.looksDay >= 3) callers(f, *s, day, index, r);
            continue;
        }
        Tenant& t = f.who;
        t.purse = clampf(t.purse + (1.0f - t.purse) * .02f + (1.0f - k.steady) * .16f * r.bell(), 0, 2);
        const float dear = (float)t.offer / (float)std::max<Cents>(100, shareOf(s->rent, worth(*s, f) * index));
        float to = .78f - .9f * std::max(0.0f, dear - 1.05f) - (f.fault != FlatFault::None ? .10f + .02f * (float)std::min(day - f.faultDay, 20) : 0.0f) - (f.fit < .4f ? .15f : 0.0f);
        t.mood = clampf(t.mood + (to - t.mood) * .05f, 0, 1);
        if (day - t.since == 25) say(k.pays < .86f || k.noise > .8f || k.care < .4f, s->name + ", " + t.name() + ": " + k.known);
        // Those who are far too loud lose the house its other tenants' patience, and the owner a day of his.
        if (k.noise > .6f && r.chance(.008f)) { const Cents c = 1500 + 100 * (Cents)r.dice(25); bank.take(c, "Settled with the neighbours"); f.spent += c; say(true, "The neighbours of " + t.name() + " have sent a bill for a night's sleep: " + tradeMoney(c) + "."); }
        if (TradeDate{ day }.weekday() == 6) {
            const bool can = t.purse > .55f + .15f * (dear - 1.0f), will = r.chance(k.pays * (.80f + .25f * std::min(1.0f, t.mood * 1.6f)));
            if (can && will) {
                const int weeks = std::min(t.behind + 1, t.purse > 1.05f ? 3 : 1);
                const Cents c = t.offer * weeks;
                t.behind -= weeks - 1;
                bank.receive(c, s->name + ": rent"); tax.rent(c); f.got += c;
                t.purse = clampf(t.purse - .05f * (float)(weeks - 1), 0, 2);
            } else {
                ++t.behind;
                say(true, t.name() + (can ? " was not at home on rent day, and the light was on." : " cannot pay this week.") + (t.behind > 1 ? " That makes " + std::to_string(t.behind) + "." : ""));
            }
        }
        const bool out_ = f.notice >= 0 && day >= f.notice, goes = f.notice < 0 && t.mood < .22f && r.chance(.05f), flees = t.behind >= 5 && r.chance(.12f);
        if (out_ || goes || flees) {
            say(out_ ? false : true, flees ? t.name() + " has gone in the night, by the fire stairs, and taken the lamp." : t.name() + " has moved out of " + s->name + (goes ? ": \"I have asked about it often enough.\"" : "."));
            if (flees || (out_ && t.behind > 2)) f.fit = clampf(f.fit - .15f, .05f, 1);
            t = Tenant(); f.notice = -1;
            callers(f, *s, day, index, r);
        }
    }
}

void TradeFlats::save(TradeWriter& w) const {
    auto ten = [&](const Tenant& t) { w.num(t.seed).word(tenantInfo(t.kind).key).num(t.offer).real(t.purse).real(t.mood).num(t.since).num(t.behind); };
    for (const Flat& f : m_all) {
        w.line("flat").num(f.id).num(f.since).num(f.paidFor).num(f.rent).num(f.got).num(f.spent).real(f.fit).num(f.looksDay).num(f.notice).num((int)f.fault).num(f.faultDay);
        ten(f.who);
        for (const Tenant& t : f.looks) ten(t);
    }
}
bool TradeFlats::take(TradeReader& r) {
    if (!r.is("flat")) return false;
    auto ten = [&](Tenant& t) {
        t.seed = (uint32_t)r.num(0, 0xffffffffll); const std::string k = r.token();
        for (int i = 0; i < kTenantKinds; ++i) if (k == kTenant[i].key) t.kind = (TenantKind)i;
        t.offer = r.num(0, 400000); t.purse = (float)r.real(0, 2, 1); t.mood = (float)r.real(0, 1, .6); t.since = (int)r.num(0, 1000000); t.behind = (int)r.num(0, 60);
    };
    Flat f;
    f.id = (int)r.num(0, 100000); f.since = (int)r.num(0, 1000000); f.paidFor = r.num(0, kMostCents); f.rent = r.num(0, 400000); f.got = r.num(0, kMostCents); f.spent = r.num(0, kMostCents);
    f.fit = (float)r.real(.05, 1, .7); f.looksDay = (int)r.num(-10, 1000000, -10); f.notice = (int)r.num(-1, 1000000, -1); f.fault = (FlatFault)r.num(0, (int)FlatFault::Count - 1); f.faultDay = (int)r.num(0, 1000000);
    ten(f.who);
    for (Tenant& t : f.looks) ten(t);
    if (f.id >= 1000 && !find(f.id) && m_all.size() < 32) m_all.push_back(f);
    return true;
}

} // namespace pm
