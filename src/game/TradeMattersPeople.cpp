// TradeMattersPeople.cpp - those who work there, and those who live there. See TradeMatters.h.
#include "TradeMatters.h"
#include "TradeSites.h"
#include <algorithm>

namespace pm {
namespace {
float hasStaff(const TradeTown& t, const TradeMatters&, int f) { const TradeFirm* k = t.firm(f); return k && !k->staff.empty() ? 1.0f : 0; }
float hasTwo(const TradeTown& t, const TradeMatters&, int f) { const TradeFirm* k = t.firm(f); return k && k->staff.size() > 1 ? 1.0f : 0; }
// Somebody of the house, the same one in every run of the matter.
Worker* any(MatterPlay& p) { return p.firm->staff.empty() ? nullptr : &p.firm->staff[p.matter.seed % p.firm->staff.size()]; }
void moodOf(Worker* w, float d) { if (w) w->mood = std::min(1.0f, std::max(0.0f, w->mood + d)); }
void leaves(MatterPlay& p, int id) { std::vector<Worker>& s = p.firm->staff; for (size_t i = 0; i < s.size(); ++i) if (s[i].id == id) { s.erase(s.begin() + (std::ptrdiff_t)i); return; } }

// The two that TradeStaff calls for: a wage asked for, a hand in the till.
void wage(MatterPlay& p) {
    Worker* w = p.worker();
    if (!w) return;
    const Cents to = p.matter.sum, was = w->wage;
    p.who(w->name());
    p.says("\"I have been meaning to say.\" " + w->first() + " gets " + tradeMoney(was, true) + " a day and would like " + tradeMoney(to, true) + ". " + (w->hand > .65f ? "Nobody here is better at it." : w->hand > .4f ? "The work is good enough, and never late." : "You try to remember what it is " + w->first() + " does."));
    p.answer("Yes", 0, [&, w, to] { w->wage = to; moodOf(w, .25f); w->asked = p.town.day(); p.ends(w->first() + " goes back to work and pretends that nothing has happened, whistling."); });
    p.answer("Half of it", 0, [&, w, to, was] { w->wage = (to + was) / 2; moodOf(w, .05f); w->asked = p.town.day(); p.ends("\"It is a start,\" says " + w->first() + "."); });
    p.answer("Ask me in a month", 0, [&, w] { moodOf(w, -.18f); w->asked = p.town.day(); p.ends("\"I shall write it down,\" says " + w->first() + ". You hear the pencil."); });
    p.silence([&, w] { moodOf(w, -.22f); w->asked = p.town.day(); });
}
void caught(MatterPlay& p) {
    Worker* w = p.worker();
    if (!w) return;
    const Cents c = std::max<Cents>(w->taken, 500);
    p.who(w->name());
    p.says("The till has been short, and now you know why. It comes to about " + tradeMoney(c) + " in all. " + p.one({ "\"I was going to put it back,\" says " + w->first() + ". You can see that it is even true.", w->first() + " says nothing and takes the apron off.", "\"There was the rent,\" says " + w->first() + ", \"and then there was the rent again.\"" }));
    p.answer("Go", 0, [&, w] { const std::string n = w->first(); p.town.fire(p.matter.firm, w->id); p.mood(-.02f); p.ends(n + " puts the key on the counter, very carefully."); });
    p.answer("Pay it back, and stay", 0, [&, w, c] { w->taken = 0; if (p.luck(.35f + .5f * w->honest)) { w->honest = std::min(1.0f, w->honest + .3f); moodOf(w, .15f); p.gain(c / 2, "paid back"); p.ends(w->first() + " pays it back, a little every Friday, and would now go through a wall for you."); } else { moodOf(w, .05f); p.ends(w->first() + " promises. You decide to count it yourself for a while."); } });
    p.answer("Call the police", 0, [&, w] { const int id = w->id; const std::string n = w->first(); leaves(p, id); p.mood(-.12f); p.ends("They come and take " + n + " away. Nobody in the place looks at you until closing time."); });
    p.silence([&, w] { w->honest = std::max(0.0f, w->honest - .15f); });
}
void quarrel(MatterPlay& p) {
    Worker* a = any(p);
    if (!a || p.firm->staff.size() < 2) return;
    Worker* b = &p.firm->staff[(p.matter.seed + 1u) % p.firm->staff.size()];
    p.who(a->first() + " and " + b->first());
    p.says("They have not spoken to each other for a week, except through customers. " + p.one({ "It is about a radio.", "It is about whose turn it was to mop.", "It is about something one of them said about the other one's mother, or possibly soup." }));
    p.answer(a->first() + " is right", 0, [&, a, b] { moodOf(a, .12f); moodOf(b, -.18f); p.ends("You could not say about what. But it is quiet now."); });
    p.answer(b->first() + " is right", 0, [&, a, b] { moodOf(b, .12f); moodOf(a, -.18f); p.ends(a->first() + " mops, and mops, and mops."); });
    p.answer("Supper for both, with me", 3200, [&, a, b] { moodOf(a, .12f); moodOf(b, .12f); p.ends("By the dessert they have agreed that it was you."); });
    p.silence([&] { p.mood(-.06f); });
}
void nephew(MatterPlay& p) {
    p.who("Somebody's aunt");
    p.says("She has a nephew. He is sixteen, he eats everything, and if he spends another summer on her sofa there will be a murder. He need not be paid much.");
    p.answer("Send him round", 0, [&] {
        Worker w = makeWorker(p.town.rand.next(), p.firm->info().role, p.town.day(), .12f);
        w.id = p.town.hands.nextId(); w.wage = shareOf(workRoleWage(w.role), .55); w.since = p.town.day(); w.shift = Shift::Evening; w.mood = .85f; w.trait = WorkTrait::Dreamer;
        if (p.firm->staff.size() < 18) p.firm->staff.push_back(w);
        p.ends("His name is " + w.name() + ". He has already eaten something.");
    });
    p.answer("We are full", 0, [&] { p.ends("\"So was the last place,\" she says, \"until he came.\""); });
    p.silence([&] {});
}
void wedding(MatterPlay& p) {
    Worker* w = any(p);
    if (!w) return;
    p.who(w->name());
    p.says("\"I am getting married,\" says " + w->first() + ". \"On Saturday. I should have said. I should have said to several people.\"");
    p.answer("Three days off, and a present", p.about(6000), [&, w] { w->awayTill = p.town.day() + 3; moodOf(w, .35f); p.mood(.05f); p.ends("You get a piece of the cake in the post. It has been sat on, but it is the thought."); });
    p.answer("Three days off", 0, [&, w] { w->awayTill = p.town.day() + 3; moodOf(w, .12f); p.ends(w->first() + " kisses you on both cheeks, and then the cook."); });
    p.answer("Saturday is busy", 0, [&, w] { moodOf(w, -.4f); p.mood(-.05f); p.ends("The wedding is held in the back, between two and four. It is lovely, and nobody forgives you."); });
    p.silence([&, w] { w->awayTill = p.town.day() + 4; moodOf(w, -.1f); p.ends(w->first() + " has gone to be married, and left a note."); });
}
float grumble(const TradeTown& t, const TradeMatters&, int f) { const TradeFirm* k = t.firm(f); if (!k || k->staff.size() < 3) return 0; float m = 0; for (const Worker& w : k->staff) m += w.mood; m /= (float)k->staff.size(); return m < .55f ? 3.0f * (.75f - m) : .1f; }
void strike(MatterPlay& p) {
    const Cents more = p.about(shareOf(p.firm->wagesADay(), .10));
    p.who("All of them, with a sheet of paper");
    p.says("They have written it down so that nobody has to say it: a tenth more for everybody, which is " + tradeMoney(more) + " a day, and a chair in the back. Otherwise, from tomorrow, nobody. They look at their shoes, but they do not move.");
    p.answer("The tenth, and the chair", 1500, [&] { for (Worker& w : p.firm->staff) { w.wage = shareOf(w.wage, 1.10); w.asked = p.town.day(); } p.mood(.22f); p.ends("They had not thought what to do if you said yes. Somebody starts to clap and stops."); });
    p.answer("The chair", 1500, [&] { if (p.luck(.5f)) { p.mood(.06f); p.ends("It is a good chair. It has arms. They take it."); } else { p.firm->sealed = p.town.day() + 3; p.mood(-.05f); p.ends("Three days they stand outside, in turns, on the chair."); } });
    p.answer("Then nobody", 0, [&] { p.firm->sealed = p.town.day() + 5; p.mood(-.15f); p.fame(-.03f); p.ends("Five days. The customers bring them coffee. In the end everybody comes back, and nobody has won."); });
    p.silence([&] { p.firm->sealed = p.town.day() + 4; p.mood(-.12f); p.ends("Nobody has come to work at " + p.place() + "."); });
}
void poached(MatterPlay& p) {
    Worker* w = p.best();
    if (!w) return;
    const Cents to = shareOf(w->wage, 1.25);
    const int id = w->id;
    p.who(w->name());
    p.says("They have been offered " + tradeMoney(to, true) + " a day, across the river, with a hat. \"I do not want the hat,\" says " + w->first() + ". \"I thought you should know.\"");
    p.answer("Match it", 0, [&, w, to] { w->wage = to; moodOf(w, .2f); p.ends("\"And no hat,\" says " + w->first() + ". No hat."); });
    p.answer("Say what they mean to you", 0, [&, w, id] { if (p.luck(.25f + .6f * w->mood)) { moodOf(w, .15f); p.ends(w->first() + " has to go and look at something in the back for a while. And stays."); } else { const std::string n = w->first(); leaves(p, id); p.ends("It was a good speech. " + n + " cries, and goes."); } });
    p.answer("Wish them luck", 0, [&, w, id] { const std::string n = w->first(); leaves(p, id); p.mood(-.03f); p.ends(n + " comes by a month later. The hat is worse than anybody had imagined."); });
    p.silence([&, w, id] { const std::string n = w->first(); leaves(p, id); p.ends(n + " has left " + p.place() + " for a better wage."); });
}
void school(MatterPlay& p) {
    Worker* w = any(p);
    if (!w) return;
    const Cents c = p.about(16000);
    p.who(w->name());
    p.says("There is an evening course, says " + w->first() + ", eight weeks. It costs " + tradeMoney(c) + ". \"I would be better at it. I would be here in the mornings all the same.\"");
    p.answer("Pay for it", c, [&, w] { w->hand = std::min(1.0f, w->hand + .22f); w->manner = std::min(1.0f, w->manner + .06f); moodOf(w, .3f); p.ends("By the third week " + w->first() + " corrects you, and is right."); });
    p.answer("Pay half", c / 2, [&, w] { w->hand = std::min(1.0f, w->hand + .18f); moodOf(w, .10f); p.ends("The other half is paid in small coins. The course is told a number of things about you."); });
    p.answer("Better at what?", 0, [&, w] { moodOf(w, -.15f); p.ends("\"No,\" says " + w->first() + ", \"you are right,\" and wipes something that was clean."); });
    p.silence([&, w] { moodOf(w, -.05f); });
}
void idea(MatterPlay& p) {
    Worker* w = any(p);
    if (!w) return;
    const std::vector<Ware>& ws = firmWares(p.firm->kind);
    const int k = p.dice.dice((int)ws.size());
    p.who(w->name());
    p.says(w->first() + " has been thinking, which is new. \"What if we did the " + ws[(size_t)k].name + " differently? My grandmother did them differently. People came from other villages.\"");
    p.answer("Try it", p.about(2500), [&, w] { if (p.luck(.35f + .45f * w->hand)) { p.fame(.05f); moodOf(w, .25f); p.ends("People come from other boroughs."); } else { p.fame(-.015f); moodOf(w, .05f); p.ends("It becomes clear why the villages were so far apart."); } });
    p.answer("People like what they know", 0, [&, w] { moodOf(w, -.06f); p.ends(w->first() + " goes on thinking, but more quietly."); });
    p.silence([&] {});
}

// ================================ tenants ======================================
float noisy(const TradeTown& t, const TradeMatters&, int f) { const Flat* k = t.flats.find(f); return k ? tenantInfo(k->who.kind).noise : 0; }
float poor(const TradeTown& t, const TradeMatters&, int f) { const Flat* k = t.flats.find(f); return k && k->who.behind ? 1.0f + (float)k->who.behind : 0; }
float happy(const TradeTown& t, const TradeMatters&, int f) { const Flat* k = t.flats.find(f); return k && k->who.mood > .6f && k->who.behind == 0 ? .7f : 0; }
float broken(const TradeTown& t, const TradeMatters&, int f) { const Flat* k = t.flats.find(f); return k && k->fault != FlatFault::None ? 3.0f : 0; }
void feel(MatterPlay& p, float d) { p.flat->who.mood = std::min(1.0f, std::max(0.0f, p.flat->who.mood + d)); }
void lateRent(MatterPlay& p) {
    p.who(p.flat->who.name());
    p.says(p.one({ "\"I have half of it. I have half of it here, in this envelope, and it is not a thick envelope.\"", "\"If you could see your way to next month,\" says a voice through the door. The door does not open.", "\"I know what day it is,\" they say, before you have said anything." }));
    p.answer("Take half and call it even", 0, [&] { const Cents c = p.flat->owes() / 2; p.town.bank.receive(c, "Half the rent"); p.town.tax.rent(c); p.flat->got += c; p.flat->who.behind = 0; feel(p, .2f); p.ends("You can hear them breathe out, right down to the street door."); });
    p.answer("Give it time", 0, [&] { feel(p, .08f); p.flat->who.purse = std::min(1.2f, p.flat->who.purse + .15f); p.ends("\"You will have it,\" they say. They seem to be telling themselves."); });
    p.answer("Four weeks, then out", 0, [&] { p.town.flats.giveNotice(p.flat->id, p.town.day()); p.ends("They nod for rather a long time."); });
    p.silence([&] {});
}
void neighbours(MatterPlay& p) {
    p.who("The neighbours, all in dressing gowns");
    p.says("It is about " + p.flat->who.name() + ". It is about last night. It is also, once they have begun, about March.");
    p.answer("Carpets, and felt on the door", p.about(8500), [&] { p.flat->spent += 8500; p.flat->fit = std::min(1.0f, p.flat->fit + .06f); p.ends("It helps. Now they can hear each other."); });
    p.answer("Have a word with the tenant", 0, [&] { feel(p, -.12f); p.ends(p.luck(.5f) ? "There is a great deal of tiptoeing. You can hear the tiptoeing." : "\"I was asleep!\" says the tenant, loudly, at midnight."); });
    p.answer("It is a lively house", 0, [&] { if (p.luck(.4f)) { p.lose(p.about(12000), "a fine for noise"); p.ends("They have a lawyer among them, it turns out. In a dressing gown."); } else p.ends("They go back up, one stair at a time, saying \"lively\"."); });
    p.silence([&] { p.lose(6000, "a fine for noise"); p.ends("There was a fine for noise at " + p.place() + "."); });
}
void mendIt(MatterPlay& p) {
    const Cents c = flatFaultCost(p.flat->fault, 2);
    p.who(p.flat->who.name());
    if (p.flat->fault == FlatFault::None) { p.silence([&] {}); return; }
    p.says(std::string("It is about ") + flatFaultName(p.flat->fault) + ". It was about that last time as well. They have brought a drawing.");
    p.answer("Send the plumber", c, [&, c] { p.flat->fault = FlatFault::None; p.flat->spent += c; feel(p, .22f); p.ends("He is there all day, and is given soup."); });
    p.answer("Do it yourself, on Sunday", 1200, [&] { if (p.luck(.6f)) { p.flat->fault = FlatFault::None; feel(p, .25f); p.ends("It holds. You go on looking at it for a while, both of you."); } else { p.flat->fit = std::max(.05f, p.flat->fit - .08f); feel(p, -.05f); p.ends("Now it is two things."); } });
    p.answer("Soon", 0, [&] { feel(p, -.15f); p.ends("\"Soon,\" they repeat, and write it on the drawing."); });
    p.silence([&] { feel(p, -.18f); });
}
void gift(MatterPlay& p) {
    p.who(p.flat->who.name());
    p.silence([&] { const char* const what[] = { "a jar of plums", "a cake with your name on it, nearly", "a drawing of the house with everybody in the windows", "a scarf, very long", "a bottle without a label" }; p.fame(0); feel(p, .05f); p.ends(p.flat->who.name() + " has left you " + what[p.matter.seed % 5u] + ", with thanks."); });
}
void buyFlat(MatterPlay& p) {
    const TradeSpot* s = p.town.sites.find(p.matter.firm);
    if (!s) return;
    const Cents c = p.about(shareOf(TradeFlats::value(s->flat, *p.flat, p.town.market.index()), 1.08));
    p.who(p.flat->who.name());
    p.says("They have been saving, it turns out, in a tin. They would like to buy it, and stay. " + tradeMoney(c) + ". They have counted it on the bed.");
    p.answer("Sell it to them", 0, [&, c] { const int id = p.flat->id; const std::string n = p.place(); const Cents debt = p.town.bank.owedOn(id), more = c - p.flat->paidFor; p.town.bank.receive(c, n + " sold"); if (debt > 0) { p.town.bank.take(debt, "Loan on " + n); p.town.bank.forget(id); } if (more > 0) p.town.tax.gained(more); p.town.lose(id, ""); p.flat = nullptr; p.ends("They paint the door the same afternoon."); });
    p.answer("I would rather keep it", 0, [&] { feel(p, -.08f); p.ends("They put the lid back on the tin."); });
    p.silence([&] {});
}
void sublet(MatterPlay& p) {
    p.who("The man who sweeps the stairs");
    p.says("He counts names on his fingers and runs out of hand. \"In your flat,\" he says, \"there are nine of them. They sleep in turns. They are very polite.\"");
    p.answer("Half as much rent again", 0, [&] { p.town.flats.setRent(p.flat->id, shareOf(p.flat->who.offer, 1.5)); p.flat->who.mood = std::max(p.flat->who.mood, .35f); p.note("nine", 1); p.ends("Divided by nine it is not so much. They bring it together, all nine of them."); });
    p.answer("Two may stay", 0, [&] { feel(p, -.1f); p.ends("Seven people move out with one suitcase."); });
    p.answer("Beds for them, proper ones", p.about(15000), [&] { feel(p, .3f); p.flat->fit = std::min(1.0f, p.flat->fit + .05f); p.ends("One of them is a joiner. By Sunday there is a shelf for everybody."); });
    p.silence([&] { p.flat->fit = std::max(.05f, p.flat->fit - .06f); });
}
}

void mattersOfHands(std::vector<MatterKind>& v) {
    v.push_back({ "wage", kMatterAll, 0, 4, 0, nullptr, wage });
    v.push_back({ "caught", kMatterAll, 0, 3, 0, nullptr, caught });
    v.push_back({ "quarrel", kMatterAll, .6f, 3, 60, hasTwo, quarrel });
    v.push_back({ "nephew", kMatterAll & ~(1u << (int)FirmKind::CabFirm), .3f, 5, 200, nullptr, nephew });
    v.push_back({ "wedding", kMatterAll, .35f, 2, 150, hasStaff, wedding });
    v.push_back({ "strike", kMatterHouse, .5f, 2, 90, grumble, strike });
    v.push_back({ "poached", kMatterAll, .4f, 2, 90, hasStaff, poached });
    v.push_back({ "school", kMatterAll, .4f, 5, 90, hasStaff, school });
    v.push_back({ "idea", kMatterFood, .4f, 4, 80, hasStaff, idea });
}
void mattersOfRooms(std::vector<MatterKind>& v) {
    v.push_back({ "late_rent", kMatterFlat, 1.2f, 3, 20, poor, lateRent });
    v.push_back({ "neighbours", kMatterFlat, .9f, 3, 50, noisy, neighbours });
    v.push_back({ "mend_it", kMatterFlat, 1.4f, 3, 12, broken, mendIt });
    v.push_back({ "gift", kMatterFlat, .4f, 1, 60, happy, gift });
    v.push_back({ "buy_flat", kMatterFlat, .15f, 6, 200, happy, buyFlat });
    v.push_back({ "nine", kMatterFlat, .3f, 4, 150, nullptr, sublet });
}

} // namespace pm
