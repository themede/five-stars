// TradeMattersCity.cpp - those who want a part of it, and those who want to see the papers.
// See TradeMatters.h for how a matter is written.
#include "TradeMatters.h"
#include <algorithm>

namespace pm {
namespace {
Cents weekSales(const TradeFirm& f) { return std::max<Cents>(20000, (Cents)(f.trailSales.mean(7) * 700.0f)); }

// ================================ the Street Association =======================
float freeOfDues(const TradeTown& t, const TradeMatters& m, int f) {
    if (m.note(f, "dues") || m.note(f, "free")) return 0;
    const TradeFirm* k = t.firm(f);
    return k && k->since + 14 < t.day() ? 1.0f + k->fame : 0;
}
void racketAsk(MatterPlay& p) {
    const Cents week = p.about(shareOf(weekSales(*p.firm), .045));
    p.who("Two men from the Street Association");
    p.says(p.one({ "\"Nice place. Lots of glass. The Association looks after glass.\" They put a card on the counter: ", "\"There was a fire two doors down. Before that they were not members.\" The younger one straightens a stack of cups. ", "\"We are not asking. We are inviting.\" They have brought a receipt book. " }) + "It is " + tradeMoney(week) + " a week.");
    p.answer("Join", 0, [&, week] { p.note("dues", (int)week); p.mood(-.03f); p.ends("You are a member. They come on Saturdays, and they are punctual."); });
    p.answer("Offer half", 0, [&, week] {
        if (p.luck(.45f)) { p.note("dues", (int)week / 2); p.ends("They look at each other. \"For a start,\" says the older one. Half it is."); }
        else { p.later("racket_window", 2); p.ends("\"He is haggling,\" says the younger one to the older one, as if it were a symptom."); }
    });
    p.answer("Say no", 0, [&] { p.note("defied", p.note("defied") + 1); p.later("racket_window", 1 + p.town.rand.dice(4)); p.mood(.05f); p.ends("\"Then you will want to keep an eye on the glass.\" They leave the card."); });
    p.answer("Go to the police", 0, [&] { p.note("police", 1); p.later("racket_police", 5); p.ends("A sergeant writes it all down. It takes him an hour. \"We will send somebody by.\""); });
    p.silence([&] { p.later("racket_window", 1); p.ends("The two men have been back at " + p.place() + ". Nobody had an answer for them."); });
}
void racketWindow(MatterPlay& p) {
    const Cents glass = p.about(p.firm->kind == FirmKind::Cart ? 4500 : 14000);
    const Cents week = p.about(shareOf(weekSales(*p.firm), .055));
    p.who("The one who swept up the glass");
    p.says(p.firm->kind == FirmKind::Cart ? "Somebody turned the cart over in the night. A card of the Street Association was tucked under the lid." : "The window is in, all of it, and a card of the Street Association lies among the pieces, quite clean.");
    p.answer("Mend it and pay them", glass, [&, week] { p.note("dues", (int)week); p.firm->fit = std::min(1.0f, p.firm->fit + .05f); p.ends("New glass by noon. On Saturday they admire it."); });
    p.answer("Mend it, pay nobody", glass, [&] {
        const int n = p.note("defied") + 1; p.note("defied", n); p.mood(.03f);
        if (n >= 3) { p.note("free", 1); p.later("racket_boss", 3); p.ends("The whole street has seen that you put in the same window three times. People stop to say good morning."); }
        else { p.later("racket_window", 4 + p.town.rand.dice(8)); p.ends("New glass by noon. The street is watching how this goes."); }
    });
    if (p.firm->insured) p.answer("Send it to the insurance", 0, [&] { p.later("racket_window", 6 + p.town.rand.dice(8)); p.ends("They pay for the glass and ask, in writing, whether it was fastened properly."); });
    p.answer("Leave it broken", 0, [&] { p.firm->clean = std::max(0.0f, p.firm->clean - .4f); p.sway(.7f); p.mood(-.08f); p.ends("Cardboard, then. Some people think you have closed."); });
    p.silence([&] { p.firm->clean = std::max(0.0f, p.firm->clean - .4f); p.sway(.7f); p.ends("The broken window at " + p.place() + " is still broken."); });
}
void racketPolice(MatterPlay& p) {
    p.who("Sergeant Odile Brandt");
    p.says("\"We know them. We need somebody who says it aloud, in front of a judge, with his name.\" She waits. \"I will not pretend that is a small thing.\"");
    p.answer("Say it in court", 0, [&] {
        if (p.luck(.72f)) { for (const TradeFirm& f : p.town.firms) { p.all.note(f.id, "dues", 0); p.all.note(f.id, "free", 1); } p.fame(.06f); p.mood(.10f); p.ends("Four of them get two years. Nobody comes on Saturdays any more, to any of your doors."); }
        else { p.note("defied", 2); p.later("racket_window", 2); p.ends("The judge finds it all very vague. They walk out in front of you and hold the door."); }
    });
    p.answer("I may have been mistaken", 0, [&] { p.later("racket_ask", 7); p.ends("She closes the notebook. \"You would not believe how often that happens.\""); });
    p.silence([&] { p.later("racket_ask", 9); });
}
void racketBoss(MatterPlay& p) {
    p.who("An old gentleman with a stick");
    p.says("He orders something small, pays for it and sits down. \"You have cost my nephews three evenings. They are not clever. I came to see who is so stubborn.\"");
    p.answer("Give him the good chair", 0, [&] { p.fame(.03f); for (const TradeFirm& f : p.town.firms) { p.all.note(f.id, "dues", 0); p.all.note(f.id, "free", 1); } p.ends("He stays an hour. \"Nobody will come again,\" he says at the door. Nobody does."); });
    p.answer("Ask what the glass cost him", 0, [&] { p.gain(p.about(30000), "for the glass"); p.ends("He laughs until he has to sit down again, and counts it out: three windows, at cost."); });
    p.silence([&] {});
}

// ================================ inspectors ===================================
float dirt(const TradeTown& t, const TradeMatters&, int f) { const TradeFirm* k = t.firm(f); return k ? .4f + 1.8f * (1.0f - k->clean) + k->known : 0; }
void inspector(MatterPlay& p) {
    const float bad = 1.0f - p.firm->clean + .5f * (1.0f - p.firm->fit);
    const Cents fine = p.about((Cents)(6000 + 26000 * bad) * (1 + p.note("fined")));
    p.who("Inspector Halloran, Department of Kitchens");
    p.says(bad < .25f ? "He runs a finger along the top of the door, where nobody ever wipes, and looks at it. It is clean. This seems to hurt him." : bad < .6f ? "He has written a page and a half. \"The drain. The cloth. The other cloth. That comes to " + tradeMoney(fine) + ", or I come again on Thursday.\"" : "\"Something moved,\" he says. \"I would like it to be a draught.\" " + tradeMoney(fine) + ", and that is if he can still go home for supper.");
    if (bad < .25f) {
        p.answer("Offer him coffee", 0, [&] { p.firm->known = 0; p.fame(.03f); p.ends("He may not accept it. He looks at it for a moment. The grade goes up in the window."); });
        p.answer("Ask for it in writing", 0, [&] { p.firm->known = 0; p.fame(.045f); p.note("grade", 1); p.ends("\"Exemplary.\" It is framed by evening."); });
        p.silence([&] { p.firm->known = 0; });
        return;
    }
    p.answer("Pay the fine", fine, [&] { p.note("fined", std::min(3, p.note("fined") + 1)); p.firm->known = std::min(1.0f, p.firm->known + .2f); p.ends("He tears it off along the dotted line. He has never torn one crooked."); });
    p.answer("Close for a day and scrub", 0, [&] { p.firm->sealed = p.town.day() + 1; p.firm->clean = 1; p.firm->known = 0; p.mood(-.05f); p.ends("Everybody scrubs. By evening the tiles turn out to have been white."); });
    p.answer("An envelope", fine / 3, [&] {
        if (p.luck(.62f)) { p.note("bribes", p.note("bribes") + 1); p.ends("He puts it in his hat, and the hat on his head."); }
        else { p.firm->sealed = p.town.day() + 4; p.firm->known = 1; p.fame(-.05f); p.city("bribed", 1); p.ends("\"I will pretend that this is a receipt,\" he says, and tapes the door shut for four days."); }
    });
    p.silence([&] { p.firm->sealed = p.town.day() + 3; p.firm->known = std::min(1.0f, p.firm->known + .4f); p.ends("Nobody spoke to the inspector. " + p.place() + " is taped shut for three days."); });
}
float machines(const TradeTown& t, const TradeMatters&, int f) { const TradeFirm* k = t.firm(f); return k ? .3f + 1.5f * (1.0f - k->fit) : 0; }
void yardCheck(MatterPlay& p) {
    const bool cab = p.firm->kind == FirmKind::CabFirm;
    const float bad = 1.0f - p.firm->fit;
    const Cents fix = p.about((Cents)(9000 + 60000 * bad));
    p.who(cab ? "A lady from the Cab Commission" : "A man from the Boiler Office");
    p.says(cab ? std::string("She gets into the back of a cab, bounces twice, and listens. ") + (bad < .3f ? "\"I have nothing,\" she says. \"I will say that I looked.\"" : "\"This one stops when it wants to. Two days, or it stops here.\"")
               : std::string("He taps the lift with a small hammer he has brought from home. ") + (bad < .3f ? "It rings. He is pleased for it." : "It does not ring. \"Would you stand under that?\" he asks. \"No, really.\""));
    if (bad < .3f) { p.answer("Show him the books of repairs", 0, [&] { p.fame(.02f); p.ends("A small round sticker for the window. It means something to those who know."); }); p.answer("Show them the door", 0, [&] { p.ends("Gone, and no harm done."); }); p.silence([&] {}); return; }
    p.answer("Have it all seen to", fix, [&] { p.firm->fit = 1; p.fame(.02f); p.ends("Two mechanics, one night, a great deal of tea. Everything rings."); });
    p.answer("Promise, and hope", 0, [&] {
        if (p.luck(.5f)) p.ends("The form goes to the bottom of a heap. It is a high heap.");
        else { p.later("accident", 2 + p.town.rand.dice(6)); p.ends("\"I shall write down that you promised.\""); }
    });
    p.silence([&] { p.firm->sealed = p.town.day() + 2; p.ends(p.place() + " may not work for two days: nobody answered the inspection."); });
}
void accident(MatterPlay& p) {
    const Cents bill = p.about(p.firm->kind == FirmKind::CabFirm ? 42000 : 36000);
    p.who("A lawyer with a damp handshake");
    p.says(p.firm->kind == FirmKind::CabFirm ? "One of your cabs has met a fruit stall. The fruit has a cousin, and the cousin has me. " + tradeMoney(bill) + ", and nobody has to remember the brakes." : "\"My client was standing under your lift when it decided to come down. Slowly, I grant you.\" He asks for " + tradeMoney(bill) + ".");
    if (p.firm->insured) p.answer("That is what insurance is for", 0, [&] { p.ends("The insurance and the lawyer turn out to be old friends. It costs you nothing but an afternoon."); });
    p.answer("Pay", bill, [&] { p.ends("Signed in three places. He leaves the pen."); });
    p.answer("See you in court", 0, [&, bill] { if (p.luck(.45f)) { p.fame(.02f); p.ends("The client is seen dancing at a wedding. Case closed."); } else { p.lose(bill * 3 / 2, "damages"); p.fame(-.03f); p.ends("The judge was once under a lift himself. It costs half as much again."); } });
    p.silence([&, bill] { p.lose(bill * 3 / 2, "damages"); p.ends("Nobody from " + p.place() + " came to court. " + tradeMoney(bill * 3 / 2) + ", with costs."); });
}
float runsOut(const TradeTown& t, const TradeMatters&, int f) { const TradeFirm* k = t.firm(f); return k && k->licenceTill - t.day() < 25 ? 2.0f : .25f; }
void permit(MatterPlay& p) {
    const Cents c = p.about(5500);
    p.who("A clerk from Window Nine");
    p.says("Your papers are in order, he says, except for the form that says that they are. It is given out at Window Four, on Tuesdays, against the form from Window Nine.");
    p.answer("Queue for it", 0, [&] { p.mood(-.02f); if (p.luck(.7f)) p.ends("Two hours, and a very good conversation with a man who sells eels."); else { p.lose(p.about(4000), "a day in the queue"); p.ends("Window Four shuts at noon. You do it again the next day, and it costs you a morning's trade."); } });
    p.answer("Pay the man who knows a man", c, [&] { p.ends("By four o'clock it has a stamp on it that you have never seen before, and neither has anybody else."); });
    p.answer("Write to the newspaper", 0, [&] { if (p.luck(.4f)) { p.fame(.03f); p.ends("They print it under WINDOW FOUR AGAIN. People come in to shake your hand."); } else { p.firm->known = std::min(1.0f, p.firm->known + .3f); p.ends("They print it. Window Nine reads the papers too."); } });
    p.silence([&] { p.lose(8000, "the city: a missing form"); p.ends("The missing form of " + p.place() + " has become a fine."); });
}
void roadworks(MatterPlay& p) {
    p.who("A foreman with a drill");
    p.says("\"We open the pavement tomorrow, right in front of you. A week. Two if we find a pipe.\" He thinks. \"We always find a pipe.\"");
    p.answer("Feed the men for a week", p.about(9000), [&] { p.sway(.85f); p.fame(.02f); p.ends("They leave you a plank to the door, with a handrail. The handrail is painted."); });
    p.answer("Ask for a board: OPEN AS USUAL", 0, [&] { p.sway(.72f); p.ends("The board is bigger than the door. It helps a little."); });
    p.answer("Send a bill to the city", 0, [&] { p.sway(.6f); if (p.luck(.35f)) { p.later("city_pays", 20 + p.town.rand.dice(20)); } p.ends("It is received, and given a number with nine digits."); });
    p.silence([&] { p.sway(.6f); p.ends("The pavement in front of " + p.place() + " is open."); });
}
void cityPays(MatterPlay& p) { p.who("The city"); p.silence([&] { const Cents c = p.about(24000); p.gain(c, "the city, for the pavement"); p.ends("A cheque from the city for the time the pavement was open: " + tradeMoney(c) + ". The clerk has drawn a small face in the margin."); }); }

// ================================ landlords ===================================
float housed(const TradeTown& t, const TradeMatters&, int f) { const TradeFirm* k = t.firm(f); return k && k->since + 30 < t.day() ? .6f + 1.2f * k->fame : 0; }
void landlord(MatterPlay& p) {
    const Cents was = p.firm->site.rent, up = p.about(shareOf(was, .16 + .22 * p.firm->fame));
    p.who("Mr. Achterberg, who owns the ground");
    p.says(p.one({ "\"I walked past at noon. There was a queue.\" He says it like a man who has found a wallet. ", "\"My daughter is getting married,\" he says. It is the third time this year. ", "\"Everything goes up. The lifts go up.\" He is alone in laughing. " }) + "He wants " + tradeMoney(up) + " more a week, on " + tradeMoney(was) + ".");
    p.answer("Agree", 0, [&, up] { p.firm->site.rent += up; p.ends("He shakes your hand with both of his."); });
    p.answer("Half, and two years fixed", 0, [&, up] {
        if (p.luck(.35f + .3f * (p.firm->rentLate == 0) + .15f * std::min(1.0f, (float)(p.town.day() - p.firm->since) / 200.0f))) { p.firm->site.rent += up / 2; p.note("on.landlord", p.town.day() + 700); p.ends("He walks to the door, comes back, walks to the door, and signs."); }
        else { p.firm->site.rent += up; p.ends("\"There is a shoe shop that would take it today,\" he says. There is always a shoe shop. The full sum."); }
    });
    p.answer("Pay half a year ahead", was * 26, [&, was] { p.firm->site.rent = shareOf(was, .55); p.note("ahead", (int)was); p.later("ahead_over", 182); p.ends("He counts it twice and goes away singing. For half a year he takes a little over half, and asks for nothing."); });
    p.answer("Refuse", 0, [&, up] { if (p.luck(.5f)) p.ends("He sighs like a bus. \"Next year, then.\""); else { p.sway(.8f); p.firm->site.rent += up * 3 / 2; p.fame(-.02f); p.ends("The heating fails, then the water, then his patience. In the end you sign for half as much again."); } });
    p.silence([&, up] { p.firm->site.rent += up; p.ends("The rent of " + p.place() + " is now " + tradeMoney(p.firm->site.rent) + " a week. A letter said so, some days ago."); });
}
void aheadOver(MatterPlay& p) { p.who("Mr. Achterberg"); p.silence([&] { if (const int was = p.note("ahead")) { p.firm->site.rent = was; p.note("ahead", 0); p.ends("The half year paid ahead at " + p.place() + " is over. The rent is " + tradeMoney(was) + " again."); } }); }
void buyGround(MatterPlay& p) {
    const Cents c = p.about(p.firm->site.rent * 88);
    p.who("Mr. Achterberg, in his good coat");
    p.says("\"I am going to live with my sister, by the sea. I would sell the ground, to somebody who has always paid.\" He names a sum: " + tradeMoney(c) + ". There would be no more rent, only the city's dues.");
    p.answer("Buy it", c, [&, c] { p.firm->site.rent = p.firm->site.rent / 8; p.firm->paidFor += c; p.firm->rentLate = 0; p.note("ground", 1); p.ends("He gives you the key to a cellar you never knew was there. It is full of umbrellas."); });
    p.answer("Wish him well", 0, [&] { p.ends("He sends a postcard. It rains there."); });
    p.silence([&] {});
}
float goodTenant(const TradeTown& t, const TradeMatters& m, int f) { const TradeFirm* k = t.firm(f); return k && !m.note(f, "ground") && k->rentLate == 0 && k->since + 60 < t.day() ? 1.0f : 0; }
}

void mattersOfRackets(std::vector<MatterKind>& v) {
    v.push_back({ "racket_ask", kMatterAll, .9f, 3, 45, freeOfDues, racketAsk });
    v.push_back({ "racket_window", kMatterAll, 0, 2, 0, nullptr, racketWindow });
    v.push_back({ "racket_police", kMatterAll, 0, 4, 0, nullptr, racketPolice });
    v.push_back({ "racket_boss", kMatterAll, 0, 3, 0, nullptr, racketBoss });
}
void mattersOfOffice(std::vector<MatterKind>& v) {
    const unsigned machine = 1u << (int)FirmKind::Garage | 1u << (int)FirmKind::CabFirm;
    v.push_back({ "inspector", kMatterFood, 1.1f, 3, 40, dirt, inspector });
    v.push_back({ "yard", machine, 1.0f, 3, 45, machines, yardCheck });
    v.push_back({ "accident", machine, 0, 5, 0, nullptr, accident });
    v.push_back({ "permit", kMatterAll, .5f, 4, 90, runsOut, permit });
    v.push_back({ "roadworks", kMatterAll, .35f, 2, 160, nullptr, roadworks });
    v.push_back({ "city_pays", kMatterAll, 0, 1, 0, nullptr, cityPays });
    v.push_back({ "landlord", kMatterAll, .7f, 5, 170, housed, landlord });
    v.push_back({ "ahead_over", kMatterAll, 0, 1, 0, nullptr, aheadOver });
    v.push_back({ "buy_ground", kMatterHouse, .16f, 7, 250, goodTenant, buyGround });
}

} // namespace pm
