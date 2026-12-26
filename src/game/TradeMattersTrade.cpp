// TradeMattersTrade.cpp - rivals, those who deliver, regulars and critics. See TradeMatters.h.
#include "TradeMatters.h"
#include <algorithm>

namespace pm {
namespace {
constexpr unsigned bit(FirmKind k) { return 1u << (int)k; }
Cents daySales(const TradeFirm& f) { return std::max<Cents>(3000, (Cents)(f.trailSales.mean(7) * 100.0f)); }
const char* rivalName(MatterPlay& p) {
    static const char* const n[kFirmKinds][3] = { { "a cart with a bigger umbrella", "a man with pretzels", "two brothers with a taco stand" }, { "a boy who sells papers from a sledge", "a machine that sells papers", "the Morning Hut" }, { "the Night Owl Market", "a shop with a parrot", "Fresher & Sons" },
        { "a bar with a mechanical bull", "The Second Glass", "a cellar with jazz in it" }, { "a garage with a waiting room", "Quick & Nearly As Good", "a man who comes to your house" }, { "the Purple Cabs", "a firm with telephones in its cars", "Uncle Mo's Limousines" } };
    return n[(int)p.firm->kind][p.matter.seed % 3u];
}

// ================================ rivals =======================================
float worthRobbing(const TradeTown& t, const TradeMatters&, int f) { const TradeFirm* k = t.firm(f); return k && k->rival < .12f && k->since + 20 < t.day() ? .4f + 1.4f * k->fame : 0; }
void rivalOpens(MatterPlay& p) {
    const std::string who = rivalName(p);
    p.who("Everybody who comes in today");
    p.says("They all say the same thing: across the street there is " + who + " now, and it is a tenth cheaper. They say it kindly.");
    p.answer("Go a tenth under them", 0, [&] { for (float& x : p.firm->price) x = std::max(.5f, x * .85f); p.firm->rival = .10f; p.note("war", 1); p.later("rival_war", 9); p.ends("New cards on everything by evening. Across the street they are writing too."); });
    p.answer("Leaflets, and better goods", shareOf(daySales(*p.firm), .5), [&] { p.firm->advert = std::min(1.0f, p.firm->advert + .5f); p.firm->rival = .16f; p.fame(.03f); p.ends("Whoever wants cheap goes over there. The rest know why they come."); });
    p.answer("Go over and say hello", 0, [&] { if (p.luck(.55f)) { p.firm->rival = .08f; p.note("friends", 1); p.later("rival_deal", 6); p.ends("They were more afraid of you than you of them. You drink something terrible together."); } else { p.firm->rival = .24f; p.ends("\"Take a good look,\" they say, \"it is what you will look like without customers.\""); } });
    p.answer("Do nothing", 0, [&] { p.firm->rival = .28f; p.ends("Some go over. Some come back. Not all of them."); });
    p.silence([&] { p.firm->rival = .30f; p.ends("There is " + who + " across from " + p.place() + " now, and people have noticed."); });
}
void rivalWar(MatterPlay& p) {
    p.who("Your prices, and theirs");
    p.says("Nine days of it. They sell under cost, you sell under cost, and there is a queue on both sides of the street of people who have never been so happy.");
    p.answer("Hold on for another week", 0, [&] { if (p.luck(.60f)) { p.firm->rival = 0; p.sway(1.25f); p.ends("On Thursday their shutter stays down. You put the cards back up, one a day."); } else { p.firm->rival = .22f; p.ends("They have an uncle in shipping. They can do this for years."); } });
    p.answer("Make peace: old prices, both", 0, [&] { for (float& x : p.firm->price) x = std::min(1.1f, x / .85f); p.firm->rival = .16f; p.ends("You shake hands in the middle of the road. A bus has to wait for it."); });
    p.answer("Buy them out", p.about(shareOf(p.firm->value(p.town.market), .28)), [&] { p.firm->rival = 0; p.fame(.04f); for (int g = 0; g < kGoods; ++g) p.firm->pantry[g] += p.firm->needs((Good)g) * 1.5f; p.ends("They were tired too. You carry their stock across the street in one evening."); });
    p.silence([&] { p.firm->rival = .20f; });
}
void rivalDeal(MatterPlay& p) {
    p.who("The ones from across the street");
    p.says("\"We both buy from the same man, and he tells each of us that the other pays more. What if we go together?\"");
    p.answer("Buy together", 0, [&] { const std::vector<Ware>& w = firmWares(p.firm->kind); for (const Ware& k : w) for (int i = 0; i < k.of.parts(); ++i) { float& d = p.firm->deal[(int)k.of.part[i].good]; d = std::min(d, .92f); } p.ends("The man takes his hat off, and then eight per cent."); });
    p.answer("Better each for himself", 0, [&] { p.firm->rival = .12f; p.ends("They nod. It was a nice bottle, anyway."); });
    p.silence([&] {});
}
void stolenIdea(MatterPlay& p) {
    const std::vector<Ware>& w = firmWares(p.firm->kind);
    const Ware& k = w[(size_t)p.dice.dice((int)w.size())];
    p.who("A boy who runs errands for both sides");
    p.says(std::string("He leans on the counter and lets you wait for it. ") + "Over there they are going to copy your " + k.name + ", down to the way you write it. For something small he can bring you theirs.");
    p.answer("Something small", 500, [&] { p.firm->quality = std::min(1.0f, p.firm->quality + .05f); p.fame(.02f); p.ends("It is written on the back of a tram ticket. It is worse than yours, but there is one thing in it."); });
    p.answer("Send him over with a wrong one", 0, [&] { if (p.luck(.6f)) { p.firm->rival = std::max(0.0f, p.firm->rival - .12f); p.ends("They use twice the salt for a week. You can hear it across the street."); } else p.ends("He sells them the wrong one and tells them it is wrong. He will go far."); });
    p.answer("Send him home", 0, [&] { p.mood(.02f); p.ends("He shrugs and goes over to ask them the same."); });
    p.silence([&] {});
}

// ================================ those who deliver ===========================
Good staple(MatterPlay& p) {                           // what this place uses most money for
    Good b = Good::Papers; double most = -1;
    for (int g = 0; g < kGoods; ++g) { const double c = (double)p.firm->needs((Good)g) * goodInfo((Good)g).cents; if (c > most) { most = c; b = (Good)g; } }
    return b;
}
void supplier(MatterPlay& p) {
    const Good g = staple(p);
    const float off = p.dice.in(.10f, .18f);
    p.who("Mrs. Tamsin Oyelaran, wholesale");
    p.says(std::string("\"You buy ") + goodInfo(g).name + " like somebody who has never been told what it costs. Sign for the year and it is " + tradePercent(off) + " under the market, whatever the market does. Or do not, and we shall talk again when there is a strike.\"");
    p.answer("Sign", 0, [&, g, off] { p.firm->deal[(int)g] = 1.0f - off; p.ends("She has brought her own pen. The first crate is there before the ink is dry."); });
    p.answer("Ask for a fifth", 0, [&, g] { if (p.luck(.3f)) { p.firm->deal[(int)g] = .80f; p.ends("\"For that I should have to like you.\" A pause. \"Fine.\""); } else p.ends("She closes her bag. It has a very final clasp."); });
    p.answer("Stay free", 0, [&] { p.ends("\"Free,\" she says, looking round. \"Well. I have the number.\""); });
    p.silence([&] {});
}
void offTruck(MatterPlay& p) {
    const Good g = staple(p);
    const float n = std::max(4.0f, p.firm->needs(g) * 6.0f);
    const Cents c = std::max<Cents>(500, shareOf(p.town.market.price(g), n * .42) / 100 * 100);
    p.who("A man who keeps looking over his shoulder");
    p.says(std::string("Behind him is a van with its lights off, and in the van are ") + tradeCount(n) + " " + goodInfo(g).unit + " of " + goodInfo(g).name + ". \"It fell,\" he says. " + tradeMoney(c) + " for all of it.");
    p.answer("Help him unload", c, [&, g, n] { p.firm->pantry[(int)g] += n; p.note("hot", 1); if (p.luck(.3f)) p.later("detective", 2 + p.town.rand.dice(5)); p.ends("It is good stuff. Somebody has scratched the numbers off."); });
    p.answer("Not here", 0, [&] { p.mood(.02f); p.ends("He is gone before you have finished the sentence."); });
    p.answer("Remember the number plate", 0, [&] { p.gain(p.about(6000), "a reward"); p.ends("The wholesaler sends a man with an envelope and a fruit basket."); });
    p.silence([&] {});
}
void detective(MatterPlay& p) {
    const Cents c = p.about(28000);
    p.who("A detective who eats while he talks");
    p.says("\"Funny thing,\" he says, looking at your shelves. \"No numbers.\" He finishes his sandwich. \"You could tell me who. Or we can talk about you.\"");
    p.answer("Tell him who", 0, [&] { p.note("hot", 0); p.ends("He writes down \"nervous, van\". He says that it narrows it down."); });
    p.answer("I buy from everybody", c, [&] { p.note("hot", 0); p.ends("It is a fine for bad bookkeeping. You are both pleased with the word."); });
    p.answer("Say nothing at all", 0, [&] { if (p.luck(.5f)) p.ends("Half an hour of silence. He is good at it. You are better."); else { p.firm->sealed = p.town.day() + 2; p.fame(-.04f); p.ends("They take two days to count everything you have."); } });
    p.silence([&] { p.firm->sealed = p.town.day() + 3; p.fame(-.04f); p.ends("The police are counting the stock of " + p.place() + ". Three days."); });
}
void badBatch(MatterPlay& p) {
    p.who("The third customer to come back today");
    p.says("They do not shout. They put it down on the counter, all three of them, and look at it, and then at you. Something in this morning's delivery was off.");
    p.answer("Money back, and something on top", shareOf(daySales(*p.firm), .30), [&] { p.fame(.02f); p.ends("One of them says it was not so bad. He is told to be quiet by the other two."); });
    p.answer("Throw it all out", 0, [&] { for (int g = 0; g < kGoods; ++g) if (goodInfo((Good)g).keeps > 0 && goodInfo((Good)g).keeps < 8) p.firm->pantry[g] = 0; p.ends("Three bins of it. The cats of the whole street are told."); });
    p.answer("It is supposed to taste like that", 0, [&] { p.fame(-.06f); p.sway(.8f); p.ends("They repeat it, word for word, to everybody they know."); });
    p.silence([&] { p.fame(-.05f); p.sway(.8f); p.ends("People are talking about what they were given at " + p.place() + "."); });
}

// ================================ regulars =====================================
void slate(MatterPlay& p) {
    const Cents c = p.about(1800);
    p.who(p.one({ "Old Benedek, who comes every day", "Miss Ferreira from the third floor", "The man with the two dogs" }));
    p.says("\"I am a little short until Friday.\" It is " + tradeMoney(c) + ", and plainly it costs them something to ask.");
    p.answer("Put it on the slate", 0, [&, c] { p.lose(c, "the slate"); p.later("slate_back", 5 + p.town.rand.dice(9), c); p.ends("You write it down where nobody can read it."); });
    p.answer("It is on the house", 0, [&, c] { p.lose(c, "a regular"); p.fame(.015f); p.mood(.03f); p.ends("They nod and look out of the window for a while."); });
    p.answer("No credit", 0, [&] { p.fame(-.012f); p.ends("\"No,\" they say. \"Of course not.\" They leave a coin on the counter, for the cup."); });
    p.silence([&] {});
}
void slateBack(MatterPlay& p) {
    p.who("A regular");
    const Cents c = p.matter.sum;
    p.silence([&, c] { if (p.luck(.8f)) { p.gain(c + 100, "the slate"); p.fame(.01f); p.ends("Somebody paid what was on the slate at " + p.place() + ", in coins, and a dollar over."); } });
}
void birthday(MatterPlay& p) {
    const Cents c = p.about(shareOf(daySales(*p.firm), .7));
    p.who("A woman with a list");
    p.says("Her father has had his breakfast at your place every day since before you owned it. On Sunday he is eighty. Could it be there? All of them? There are, she says, some forty of them.");
    p.answer("Close for the afternoon", shareOf(c, .35), [&, c] { p.gain(shareOf(c, 1.5), "a birthday"); p.fame(.03f); p.mood(.04f); p.ends("Forty-six. He makes a speech, and in it there is a chair, a winter and you."); });
    p.answer("They can stand with the others", 0, [&, c] { p.gain(shareOf(c, .4), "a birthday"); p.ends("It is very full, and very loud, and he does not mind at all."); });
    p.answer("Sundays are busy", 0, [&] { p.fame(-.01f); p.ends("\"Of course,\" she says, and folds the list."); });
    p.silence([&] { p.fame(-.01f); });
}
void lostThing(MatterPlay& p) {
    const Cents c = p.about(38000);
    p.who("Whoever cleaned up last night");
    p.says("It was under a seat: a wallet, thick, with " + tradeMoney(c) + " in it and a card with an address across the river. Nobody else has seen it.");
    p.answer("Send somebody with it", 600, [&, c] { p.fame(.02f); p.mood(.05f); if (p.luck(.5f)) p.gain(shareOf(c, .15), "a finder's reward"); p.ends("It was a wedding, he says, it was the money for the band. The band was told your name."); });
    p.answer("Wait whether anybody asks", 0, [&, c] { if (p.luck(.6f)) { p.fame(.01f); p.ends("He asks on the second day. You have it out before he has finished describing it."); } else { p.gain(c, "found"); p.ends("Nobody asks. It goes in the box, and you do not write down where it came from."); } });
    p.answer("Keep it", 0, [&, c] { p.gain(c, "found"); p.mood(-.12f); if (p.luck(.35f)) p.fame(-.05f); p.ends("The one who found it says nothing. They say it in a particular way."); });
    p.silence([&] {});
}
void fight(MatterPlay& p) {
    p.who("Two men and a chair");
    p.says("It began about a horse. Now one of them has the chair, and the other has nothing to lose, and thirty people have stopped talking.");
    p.answer("Go between them", 0, [&] { if (p.luck(.65f)) { p.fame(.02f); p.mood(.05f); p.ends("You take the chair out of his hand and sit down on it. It turns out that nobody had a plan for that."); } else { p.lose(9000, "a doctor"); p.ends("The chair was for the other man. You have four stitches and a story."); } });
    p.answer("A round for everybody", p.about(7000), [&] { p.fame(.015f); p.ends("By the second glass they agree about the horse."); });
    p.answer("Ring the police", 0, [&] { p.sway(.85f); p.ends("They come in twelve minutes. The place is empty in one."); });
    p.silence([&] { p.lose(p.about(16000), "broken things"); p.fame(-.02f); p.ends("There was a fight at " + p.place() + ". Six chairs, two mirrors."); });
}
void music(MatterPlay& p) {
    p.who("A quartet that has been thrown out elsewhere");
    p.says("They have a double bass, no money, and nowhere to be on Fridays. They play eight bars, quietly, so that you know.");
    p.answer("Fridays, for a wage", p.about(9000), [&] { p.sway(1.35f); p.fame(.04f); p.ends("On the second Friday people stand outside in the rain and listen through the door."); });
    p.answer("For supper and the hat", 0, [&] { if (p.luck(.6f)) { p.sway(1.2f); p.fame(.015f); p.ends("The hat does well. The supper does better."); } else p.ends("They find somebody who pays. The bass leaves a scratch in the door."); });
    p.answer("We have a radio", 0, [&] { p.ends("\"So did the last one,\" says the drummer."); });
    p.silence([&] {});
}

// ================================ critics ======================================
float seen(const TradeTown& t, const TradeMatters&, int f) { const TradeFirm* k = t.firm(f); return k && k->fame > .30f ? k->fame : 0; }
void critic(MatterPlay& p) {
    p.who("Somebody who writes on a napkin");
    p.says("They have ordered one of everything and eaten a third of each. Nobody eats like that who has to pay for it themselves. It must be the critic of the Evening Lantern, the one who closed the Tivoli with an adjective.");
    auto verdict = [&](float add) {
        const float q = p.firm->quality * .5f + p.firm->clean * .3f + (p.best() ? p.best()->manner * .2f : .05f) + add + p.town.rand.in(-.14f, .14f);
        if (q > .72f) { p.fame(.12f); p.sway(1.5f); p.ends("Saturday's Lantern: \"I went there to be disappointed and was disappointed in that.\" There is a queue before you have read to the end."); }
        else if (q > .52f) { p.fame(.04f); p.ends("\"Honest,\" writes the Lantern. You read it eleven times. It is a compliment."); }
        else { p.fame(-.08f); p.sway(.7f); p.ends("\"I was served something,\" writes the Lantern. The whole piece is four lines long."); }
    };
    p.answer("Treat them like anybody", 0, [&, verdict] { verdict(0); });
    p.answer("Send out the very best", p.about(3500), [&, verdict] { verdict(.10f); });
    p.answer("Pay the bill for them", 0, [&, verdict] { if (p.luck(.5f)) verdict(-.22f); else verdict(.05f); });
    p.silence([&, verdict] { verdict(-.04f); });
}
void guide(MatterPlay& p) {
    p.who("A lady with a very small notebook");
    p.says("She is making a guide for visitors. For " + tradeMoney(p.about(12000)) + " there would be a picture. Without a picture there would be, she says, an entry.");
    p.answer("With the picture", p.about(12000), [&] { p.firm->advert = std::min(1.0f, p.firm->advert + .6f); p.fame(.04f); p.ends("In the picture somebody is blinking, but the place looks well."); });
    p.answer("An entry", 0, [&] { if (p.luck(.5f)) p.fame(.02f); p.ends("\"Open. Has a door.\" It could have been worse."); });
    p.silence([&] {});
}
void film(MatterPlay& p) {
    const Cents c = p.about(shareOf(daySales(*p.firm), 2.2));
    p.who("A young man with a megaphone he does not need");
    p.says("They are making a picture, and your place is exactly what they mean by \"shabby but warm\". Two days, closed to everybody. " + tradeMoney(c) + ".");
    p.answer("Shabby but warm it is", 0, [&, c] { p.gain(c, "a film"); p.firm->sealed = p.town.day() + 2; p.later("film_shown", 25); p.ends("Forty people, nine lamps, and a man whose work it is to make your steam."); });
    p.answer("Twice that", 0, [&, c] { if (p.luck(.4f)) { p.gain(c * 2, "a film"); p.firm->sealed = p.town.day() + 2; p.later("film_shown", 25); p.ends("He goes to telephone and comes back a different colour. Agreed."); } else p.ends("They build your place in a studio, from memory. They get the door wrong."); });
    p.answer("We are not shabby", 0, [&] { p.mood(.04f); p.ends("Your people have never stood so straight."); });
    p.silence([&] {});
}
void filmShown(MatterPlay& p) { p.who("The pictures"); p.silence([&] { p.sway(1.45f); p.fame(.05f); p.ends("The film is out. In the ninth minute somebody weeps in " + p.place() + ", and now everybody wants that seat."); }); }
void order(MatterPlay& p) {
    const Cents c = p.about(shareOf(daySales(*p.firm), 1.3)), cost = shareOf(c, .42);
    p.who("A secretary with a car waiting");
    p.says("A hundred and twenty people at four o'clock tomorrow, and the caterer has fallen into the canal. " + tradeMoney(c) + " if it is there in time. Nothing if it is not.");
    p.answer("It will be there", cost, [&, c] {
        const float s = std::min(.95f, .45f + .5f * (p.best() ? p.best()->hand : .2f) + (p.firm->staff.size() > 1 ? .1f : 0));
        if (p.luck(s)) { p.gain(c, "a big order"); p.fame(.03f); p.mood(.03f); p.ends("Three minutes to four. She looks at the clock, then at you, and signs."); }
        else { p.mood(-.05f); p.ends("Ten past four. They have begun on the flowers. Nothing, as agreed."); }
    });
    p.answer("Half of it, properly", cost / 2, [&, c] { p.gain(c / 2, "half a big order"); p.fame(.01f); p.ends("Sixty people eat well. The other sixty will remember that they did not."); });
    p.answer("It cannot be done", 0, [&] { p.ends("\"No,\" she says, \"that is what the canal said.\""); });
    p.silence([&] {});
}
void famous(MatterPlay& p) {
    p.who("A woman in very dark glasses");
    p.says("Everybody knows who she is, and everybody is pretending so hard not to that a cup has been dropped. She would like to sit where nobody looks.");
    p.answer("The seat by the back door", 0, [&] { p.fame(.05f); p.ends("She comes again on Thursday, and the one after. You never say her name. That is why."); });
    p.answer("Ask for a photograph", 0, [&] { p.sway(1.3f); p.fame(.02f); p.ends("It hangs over the till. She does not come again, but others do."); });
    p.answer("Tell the Lantern", 0, [&] { p.sway(1.6f); p.fame(-.02f); p.gain(5000, "the Evening Lantern"); p.ends("Twelve photographers. She climbs out through the kitchen, and the kitchen will never hear the end of it."); });
    p.silence([&] {});
}
void spy(MatterPlay& p) {
    const Cents c = p.about(shareOf(p.firm->value(p.town.market), 1.12));
    p.who("A gentleman from Consolidated Corners");
    p.says("They own nine hundred of these, all the same. They would like nine hundred and one. " + tradeMoney(c) + ", which is, he lets you know, more than it is worth.");
    p.answer("Sell", 0, [&, c] {
        const int id = p.matter.firm; const Cents debt = p.town.bank.owedOn(id), gained = c - p.firm->paidFor, box = std::max<Cents>(0, p.firm->box - p.firm->owed);
        const std::string n = p.place();
        p.town.bank.receive(c + box, n + " sold"); if (debt > 0) { p.town.bank.take(debt, "Loan on " + n); p.town.bank.forget(id); } if (gained > 0) p.town.tax.gained(gained);
        p.town.lose(id, ""); p.firm = nullptr;
        p.ends("By Monday " + n + " is beige. " + tradeMoney(c) + " is in the bank.");
    });
    p.answer("Not for sale", 0, [&] { p.mood(.08f); p.ends("He leaves his card. It is beige."); });
    p.silence([&] {});
}
void rush(MatterPlay& p) {
    p.who("A marathon runner, in a blanket");
    p.says("There are four hundred more behind him. None of them has any money on them; it was, he explains, that sort of day.");
    p.answer("Give them what there is", shareOf(daySales(*p.firm), .4), [&] { p.fame(.07f); p.mood(.04f); p.ends("For weeks people come in and put money down for something they had when they could not stand."); });
    p.answer("Write down their numbers", 0, [&] { p.gain(shareOf(daySales(*p.firm), .3), "runners"); p.ends("Number 212 pays. So does 1408. That is two."); });
    p.answer("Water only", 500, [&] { p.fame(.01f); p.ends("It is, at that moment, the best thing anybody has ever sold them."); });
    p.silence([&] {});
}
}

void mattersOfCustom(std::vector<MatterKind>& v) {
    const unsigned sits = bit(FirmKind::Bar) | bit(FirmKind::Bodega);
    v.push_back({ "slate", kMatterFood | bit(FirmKind::NewsStand), .8f, 2, 30, nullptr, slate });
    v.push_back({ "slate_back", kMatterAll, 0, 1, 0, nullptr, slateBack });
    v.push_back({ "birthday", sits, .4f, 4, 120, nullptr, birthday });
    v.push_back({ "wallet", kMatterAll, .45f, 3, 90, nullptr, lostThing });
    v.push_back({ "fight", bit(FirmKind::Bar), .8f, 1, 40, nullptr, fight });
    v.push_back({ "music", bit(FirmKind::Bar), .5f, 4, 110, nullptr, music });
    v.push_back({ "critic", kMatterFood, .7f, 1, 90, seen, critic });
    v.push_back({ "guide", kMatterAll, .4f, 4, 150, seen, guide });
    v.push_back({ "film", kMatterAll & ~bit(FirmKind::Cart), .3f, 3, 200, seen, film });
    v.push_back({ "film_shown", kMatterAll, 0, 1, 0, nullptr, filmShown });
    v.push_back({ "big_order", kMatterFood, .6f, 1, 50, nullptr, order });
    v.push_back({ "famous", sits | bit(FirmKind::NewsStand), .4f, 1, 130, seen, famous });
    v.push_back({ "runners", kMatterFood, .25f, 1, 180, nullptr, rush });
}
void mattersOfTrade(std::vector<MatterKind>& v) {
    v.push_back({ "rival", kMatterAll, .9f, 3, 80, worthRobbing, rivalOpens });
    v.push_back({ "rival_war", kMatterAll, 0, 3, 0, nullptr, rivalWar });
    v.push_back({ "rival_deal", kMatterAll, 0, 4, 0, nullptr, rivalDeal });
    v.push_back({ "recipe", kMatterFood, .4f, 2, 100, nullptr, stolenIdea });
    v.push_back({ "supplier", kMatterAll, .5f, 5, 120, nullptr, supplier });
    v.push_back({ "off_truck", kMatterAll, .5f, 1, 60, nullptr, offTruck });
    v.push_back({ "detective", kMatterAll, 0, 2, 0, nullptr, detective });
    v.push_back({ "bad_batch", kMatterFood, .4f, 1, 70, nullptr, badBatch });
    v.push_back({ "chain", kMatterHouse, .25f, 6, 200, seen, spy });
}

} // namespace pm
