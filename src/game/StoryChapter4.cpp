// StoryChapter4.cpp - "The Seventh Clock": one day, from midnight to midnight, and
// two ways of winning it.
#include "Story.h"

namespace pm {
namespace {
using W = StoryWho;
constexpr W You = W::You, Peel = W::Peel, Tull = W::Tull, Jo = W::Abara, Nunn = W::Nunn, Rosa = W::Rosa, Hedda = W::Lindqvist, Crake = W::Crake, Banks = W::Banks, Grey = W::GreyHat, Orme = W::Orme, Guest = W::Guest;

// =============================== the page before the judge ===============================
void inCourt(std::vector<StoryMission>& all) {
    {
        StoryMission m;
        m.key = "summons"; m.title = "After Lunch"; m.chapter = 4; m.need = "last.offer court";
        m.giver = Orme; m.place = "court.bench"; m.reward = 100; m.hour0 = 8; m.hour1 = 20;
        m.brief = "Judge Orme will hear the city against Crake and Vesper today. After lunch.";
        m.known = { { You, "The judge wants the paper, a witness who can swear that a clock was going, and a fresh pair of eyes to say that they saw it." } };
        m.talk(Orme, "court.bench", "Ask Judge Orme for a hearing")
            .says({ { Orme, "I have a card on this bench that says that I am at lunch. It has saved me from eleven hundred cases." },
                    { You, "We have found the page. The real one, with the seal." },
                    { Orme, "Have you?" }, { Orme, "Bailiff, take the card away." },
                    { Orme, "I shall want the paper itself, unfolded. I shall want the keeper. And I shall want him here before the other side has finished clearing its throat." } });
        m.carry("court.clerk", "the charter, in its oilcloth", "Lodge the charter with the clerk of the court").check()
            .way({ { Peel, "Peel. The safe is empty, my hands are empty, and I have got nothing to read. Do not run. Do not trip. Do not breathe on it." } })
            .says({ { Guest, "One charter, one seal, one crumb. Is the crumb in evidence?" }, { You, "I suppose so." }, { Guest, "Exhibit A, and exhibit A, crumb." } });
        m.guest = "Clerk of the court"; m.guestLook = 21;
        m.talk(Tull, "park.gate", "Fetch Ambrose. He has gone to the park, to be nervous").check()
            .says({ { Tull, "It is {now}. I am quite all right. I have been telling the ducks what I am going to say. They have heard it three times." },
                    { You, "You only have to say what you know." },
                    { Tull, "I have never been listened to by a whole room. Clocks take it in turns.", "hold" },
                    { Tull, "After that front page I ought to be used to it. But a crowd is easier than a judge. A crowd does not write it down.", "print" } });
        m.go("court.door", "Drive to the Court House").by(Travel::Car, "park.gate").check()
            .way({ { Tull, "This is a very fast car. I am sorry. I am not complaining. It is only that there was a clock back there, and I did not say good evening." } })
            .says({ { Banks, "I have a warrant for this man somewhere. I have put it with my sandwiches. It may be some time before I find it.", "print" },
                    { Banks, "I do not know who this gentleman is, and I would like it noted that I did not ask.", "hold" } });
        all.push_back(m);
    }
    {
        StoryMission m;
        m.key = "city.crake"; m.title = "The City Against Crake"; m.chapter = 4; m.need = "summons";
        m.giver = Banks; m.place = "court.rotunda"; m.reward = 150; m.hour0 = 9; m.hour1 = 21;
        m.brief = "The hearing is about to begin. Somebody has been seen on Fifth Avenue with bolt cutters, all the same.";
        m.known = { { You, "The judge found for the city. It took her nine minutes. She said that she would have been quicker, but that she had enjoyed the reading." } };
        m.talk(Banks, "court.rotunda", "Hear what the sergeant has seen")
            .says({ { Banks, "They start in there in a minute. Item one: every lawyer he owns. Item two: a grey hat has just walked out of the back with a pair of bolt cutters." },
                    { You, "Cooper Gate. If he stops the seventh now, there is nothing left to swear to." },
                    { Banks, "I am on duty in this rotunda. I cannot leave it. I can hold the door for you, and I can look at my watch. Go." } });
        m.add(StoryAct::Chase, "corner.fifth", "Stop the man with the bolt cutters", Grey).start("corner.fifth.s").drive().check()
            .way({ { Grey, "It's only a clock! It's only one more clock!" }, { Jo, "Attention please. All traffic on Fifth Avenue. I cannot do anything about it from down here, but I am with you in spirit." } })
            .says({ { Grey, "All right, take them. I never wanted to do this one. It's got a face, that one. It looks at you." } });
        m.add(StoryAct::Reach, "court.bench", "Be back in Part I before the judge has read to the end").within(1.8f).check()
            .says({ { Orme, "You are late, you are out of breath, and you are holding bolt cutters. I like you as a witness already." } });
        m.add(StoryAct::Choose, "court.bench", "Tell the court what you saw").check()
            .says({ { Crake, "I am so grateful to the court. All six clocks are silent, your honour. All of them. I believe that this is the word in the document." },
                    { Orme, "The witness will tell me one thing. How many public clocks has this city got?" } })
            .asks({ { "Six.", nullptr, { { Orme, "Mr Crake can count to six by himself. Think again. Take your time; it seems to be what this is about." } } },
                    { "Seven, and one of them is going.", "seven", { { Orme, "And who says so?" }, { Tull, "I do, your honour. It is {now}. I wound her this morning. I am so sorry to interrupt." } } },
                    { "I would have to look at my watch.", nullptr, { { Orme, "This is a court, not a railway. Once more." } } } });
        m.talk(Orme, "court.bench", "Hear what the judge has to say")
            .says({ { Orme, "'Should they all be silent.' One of them is not. All is a short word, Mr Crake. I suggest that you look it up.", "seven" },
                    { Nunn, "Might it be of help to the court to know who cut out the page? And might I be the one to say it?", "nunn.kind" },
                    { Orme, "I have here a letter from a librarian, admitting to a great deal, and enclosing the tape.", "nunn.cold" },
                    { Orme, "The ground is the city's. So are the clocks. The city will kindly start winding them. I am going to lunch." },
                    { Crake, "Thank you, your honour. Most instructive. Thank you all so much." } });
        all.push_back(m);
    }
}

// ================================== the station is opened ==================================
void opened(std::vector<StoryMission>& all) {
    {
        StoryMission m;
        m.key = "lights"; m.title = "Turn On the Lights"; m.chapter = 4; m.need = "last.offer open";
        m.giver = Jo; m.place = "cooper.hall"; m.reward = 100;
        m.brief = "If the whole city is going to hear the seventh clock strike, it has to be able to find the platform. Jo Abara has a list.";
        m.known = { { You, "The lights at Cooper Gate work. They only wanted a fuse, ninety years of dusting, and somebody who was not supposed to touch them." } };
        m.talk(Jo, "cooper.hall", "Meet Jo in the ticket hall")
            .says({ { Jo, "Attention please. This station will open at one minute to midnight, for the first time in ninety years, for one stop. Mine." },
                    { You, "Are you allowed to do that?" },
                    { Jo, "I have asked. I asked very quietly, in an empty room, at four in the morning. Nobody objected." },
                    { Jo, "I need batteries for the lamps. The electricity down here is older than the clock, and in a worse temper." } });
        m.buy(18, 5, "shop.wire", "batteries", "Buy batteries at an electronics shop").pays(40).check()
            .way({ { Jo, "Passengers are reminded that torches with a handle are not batteries. The last person I sent came back with a radio." } });
        m.carry("cooper", "a crate of railway lamps, glass", "Bring the lamps down to the platform, whole").check()
            .way({ { Tull, "It is Ambrose. It is {now}. I have swept twice. I have not told her yet. I would not like her to be nervous." } })
            .says({ { Jo, "Lamp one. Lamp two. Lamp three. Would you look at that?" }, { You, "It is green. The whole place is green." },
                    { Tull, "My mother always said that it was green. I had only ever seen it with a candle." } });
        m.talk(Rosa, "market.flowers", "Ask Rosa to spread the word").check()
            .says({ { Rosa, "How many people? The whole city? By midnight? What do you take me for? I will have them there by eleven, and they will have eaten." },
                    { Rosa, "I have nine hundred names on a list, and every one of them has a cousin." },
                    { Rosa, "And you, my lily, stand up straight. You are somebody's idea of a good day's work.", "lily" },
                    { Rosa, "And you, my thistle, go and be difficult to somebody. It suits you.", "thistle" } });
        all.push_back(m);
    }
    {
        StoryMission m;
        m.key = "ten.to"; m.title = "Ten to Midnight"; m.chapter = 4; m.need = "lights";
        m.giver = Tull; m.place = "cooper"; m.reward = 150; m.hour0 = 20; m.hour1 = 24;
        m.brief = "Two thousand people are on their way down to a platform that is on no map. So are the grey hats.";
        m.known = { { You, "She struck twelve, and everybody counted with her. Then a train came in and opened its doors, as if it had never done anything else." } };
        m.talk(Tull, "cooper", "Find Ambrose on the platform")
            .says({ { Tull, "It is {now}. There are so many of them. They have all wiped their feet." },
                    { You, "How is she?" },
                    { Tull, "She is a little fast. She has never had company. I wonder if you would stand here with me, in case somebody wants to be unkind." } });
        m.add(StoryAct::Protect, "cooper", "Stand by Ambrose and the clock until midnight", Tull).wide(55).check()
            .way({ { Tull, "Good evening, sir. No, I should not stand there, if I were you. That is where the train goes." },
                   { Hedda, "This is the captain. We are all under the ground, in the dark, with water on three sides. I feel quite at home." },
                   { Rosa, "Make room! He is with the clock! If you are not with the clock, stand behind somebody who is!" } });
        m.add(StoryAct::Wait, "cooper", "Wait for midnight", Tull).hours(23.95f, 0.6f).check()
            .way({ { Jo, "Ladies and gentlemen, the next train is approaching Cooper Gate. I have waited eleven years to say that." } })
            .says({ { Tull, "Now. If you would all be so kind." }, { You, "Ten! Eleven! Twelve!" },
                    { Jo, "This is Cooper Gate. This is Cooper Gate. Change here for the third line, when they build it. We are, for your information, on time." } });
        m.talk(Crake, "halloran.door", "Somebody very polite is waiting in the street").check()
            .says({ { Crake, "I heard it from up here. The pavement hummed. I do want to thank you: I have never been beaten by a clock before." },
                    { You, "It was seven clocks." },
                    { Crake, "It was, was it not? I had it from an expert that there were six." },
                    { Nunn, "Did you ever think of asking the expert whether he was sure?", "nunn.kind" },
                    { You, "He told us how sorry he was. In writing.", "nunn.cold" },
                    { Crake, "Well. I believe that the ground is yours. It is a little damp, I understand." } });
        all.push_back(m);
    }
}
}

void storyChapter4(std::vector<StoryMission>& all) {
    // ------------------------------------------------------------- all six
    {
        StoryMission m;
        m.key = "all.stops"; m.title = "Everything Stops"; m.chapter = 4; m.need = "six.tuns";
        m.giver = Hedda; m.place = "ferry"; m.reward = 90;
        m.brief = "The captain is ringing the ferry bell, and she is not stopping.";
        m.known = { { You, "All six known clocks were stopped between midnight and one, and this time the hands were taken off. They must not go again before the next midnight. Crake thinks that is the end of it." } };
        m.talk(Hedda, "ferry", "Ask the captain what has happened")
            .says({ { Hedda, "All of them. The ferry, the market, the church, the court, the library, the terminal. One after another, like lamps. I counted. I always knew that I should live to count it." },
                    { You, "Then we wind them up again." },
                    { Hedda, "With what? They have taken the hands off. All twelve. Without hands it is only a box that worries." },
                    { Hedda, "One of them drove by here, very pleased with himself, with something rattling in the back. He will come past again. They always do, the pleased ones." } });
        m.add(StoryAct::Chase, "corner.first.s", "Catch the car with the clock hands in it", Grey).start("corner.first").drive().check().gives("wholelot")
            .way({ { Hedda, "After him! And drive carefully! It makes no sense to say both, but I have said it!" }, { You, "Something keeps ringing in his boot. It sounds like cutlery." } })
            .says({ { Grey, "Have them. They've been poking me in the back since Tenth Avenue. It's too late, anyway. You'd need a week to put them on, he says." },
                    { You, "Who says?" }, { Grey, "Mr Crake. He sent us all a hamper." } });
        m.talk(Tull, "terminal.bags", "Bring the hands to Ambrose in the baggage office").check()
            .says({ { Tull, "It is {now}. Oh, look at you all. Look what they have done to you. I am so sorry. No, I was talking to the hands." },
                    { You, "Can you put them back on?" },
                    { Tull, "Given a week. They have to be set true, you see, or they catch. And there is only until midnight." },
                    { You, "But the seventh..." },
                    { Tull, "Is going. I looked in at her first. They do not know about her. As long as she goes, it is not all of them. It is only nearly all." } });
        all.push_back(m);
    }
    // ------------------------------------------------------------- everybody
    {
        StoryMission m;
        m.key = "all.hands"; m.title = "All Hands"; m.chapter = 4; m.need = "all.stops";
        m.giver = Peel; m.place = "lantern.files"; m.reward = 110;
        m.brief = "Peel has called everybody who owes her something, and everybody who owes you something. It comes to about the same people.";
        m.known = { { You, "The sergeant on the stair, the captain on the river, Rosa everywhere, Jo underneath. Nobody was asked twice." } };
        m.talk(Peel, "lantern.files", "Hear what Peel has in mind")
            .says({ { Peel, "One clock. Until midnight. He has got forty men in hats, and we have got a florist. I have seen worse odds, and I printed them." },
                    { Peel, "They will find it. There was a light on, and the surveyor saw it. So we need friends by that stair, and we need them now." },
                    { Peel, "The telephone is down in half the city. You are the telephone." } });
        m.talk(Banks, "shop.diner", "Ask the sergeant. She is at the Moonrise Diner").check()
            .says({ { Banks, "I have just ordered. I want you to know that. It is on its way. I can see it." },
                    { You, "They are going to break into Cooper Gate." },
                    { Banks, "Breaking and entering. Finally something with a number on it. Wrap that up for me, would you? No, the pie as well." } });
        m.add(StoryAct::Reach, "island", "Fetch Hedda's spare chain from Rock Island, over the bridge").drive().within(1.8f).check()
            .way({ { Hedda, "The captain here. There is a chain on Rock Island that has held a lighthouse ship. It will hold a gate. The bridge will probably hold as well." } })
            .says({ { You, "They threw it into the back, and the car sat down like a dog." } });
        m.go("cooper.stair", "Bring the chain to the gate of Cooper Gate").check()
            .says({ { Hedda, "So. That is on. If it breaks, it breaks. I have seen everything break. This one, though, I have not." },
                    { Nunn, "Is there anything that a man could do who is not strong, but is extremely good at saying 'shh'?", "nunn.kind" },
                    { Banks, "There is a librarian across the street, standing there in the rain, with nobody having asked him to. I put it on the list. The good one.", "nunn.cold" } });
        m.add(StoryAct::Protect, "cooper.stair", "Hold the stair with the sergeant", Banks).wide(50).check()
            .way({ { Banks, "Good day. Closed. Good day. Also closed. Sir, that is a very large pair of scissors for a man with no garden." },
                   { Banks, "Is that pie getting cold? Do not tell me." } })
            .says({ { Banks, "They have gone to ask somebody what to do. That gives us an hour. And this is for you, from a man with very clean gloves." },
                    { You, "'Do come up. One sees so far today. The observatory. E.C.'" } });
        all.push_back(m);
    }
    // ------------------------------------------------------------- the offer: the second parting of the ways
    {
        StoryMission m;
        m.key = "last.offer"; m.title = "The View From the Top"; m.chapter = 4; m.need = "all.hands";
        m.giver = Crake; m.place = "deck"; m.reward = 100;
        m.brief = "Everett Crake is waiting at the top of the Vandermeer Building. He says that one sees things more clearly from there.";
        m.known = { { You, "We took the charter to court.", "court" }, { You, "We opened the station and let the city hear for itself.", "open" } };
        m.talk(Crake, "deck", "Hear Mr Crake's last offer")
            .says({ { Crake, "Thank you for coming up. I always come here before I buy a thing. From this height it all looks as if somebody had already agreed." },
                    { You, "You have not bought it yet." },
                    { Crake, "Six clocks are dark. At midnight it goes to the heirs, and I am the heirs. And I gather that you have found a seventh. How clever. I should like to buy it." },
                    { You, "It is not for sale. It does not belong to anybody." },
                    { Crake, "Then nobody will mind. A new roof for the library. A new boat for the captain. A pension for Mr Tull, with a garden. All of it in writing. You need only be late once, today, by about a minute." },
                    { Crake, "You kept my card all this time. I did think that it meant something.", "card.kept" },
                    { Crake, "You did tear up my card. I ought to have taken it for an answer.", "card.torn" } })
            .asks({ { "You promised the library a roof before.", "refused.roof", { { Crake, "Did I? So I did. How embarrassing. One makes so many promises, and they do so look alike." } } },
                    { "Ambrose has got a garden. It ticks.", "refused.garden", { { Crake, "How charming. I shall never understand it. I do want to thank you for trying." } } } });
        m.add(StoryAct::Photo, "deck.west", "Take one picture of the city with its clocks dark").wide(60).check().shows("ph.deck")
            .says({ { You, "Six dark spots. If one knows where they are, one cannot stop seeing them." } });
        m.talk(Peel, "spire.lobby", "Peel is waiting in the lobby").check()
            .says({ { Peel, "I would have come up, but I do not hold with lifts that have a view. Did he offer you a boat?" },
                    { You, "He offered everybody everything. I told him about the roof.", "refused.roof" },
                    { You, "He offered everybody everything. I told him about the garden.", "refused.garden" },
                    { Peel, "Good. Then there are two ways to finish this, and we have only got the legs for one." },
                    { Peel, "We take the charter to Judge Orme, today, with Tull to swear to it. Law. Slow, dry, and it stays done." },
                    { Peel, "Or we throw open Cooper Gate, and let the whole city stand there at midnight and hear it strike. Then let anybody say that it was silent." } })
            .asks({ { "To the judge. Let it be written down.", "court", { { Peel, "Paper, then. I have always liked paper. Get the judge the moment that she is back from lunch. It is the only moment there is." } } },
                    { "Open the station. Let them hear it.", "open", { { Peel, "Out loud, then. God help us. I will need a bigger headline. Go and find your motorwoman." } } } });
        all.push_back(m);
    }
    inCourt(all);
    opened(all);
    // ------------------------------------------------------------- the end, four ways
    {
        StoryMission m;
        m.key = "last.page"; m.title = "Tomorrow's Paper"; m.chapter = 4; m.need = "city.crake|ten.to";
        m.giver = Peel; m.place = "lantern"; m.reward = 300;
        m.brief = "There is no hole in page one. Peel would like you to see it before anybody else does.";
        m.known = { { You, "The judge wrote it down, and the city had already read about him. There is a line in the budget now: Bureau of Public Time, one keeper, one assistant.", "court print" },
                    { You, "The judge wrote it down, and Ambrose signed his name under it, for the first time in thirty-one years. Hardly anybody has worked out who he is. He likes that.", "court hold" },
                    { You, "Two thousand people heard her strike. Half of them had come for him. He took his hat off, and they all took theirs off back.", "open print" },
                    { You, "Two thousand people heard her strike. They cheered the clock, and nobody noticed the old man with the broom. He says that this was the best part.", "open hold" } };
        m.talk(Peel, "lantern", "See the front page").shows("front.court").when("court")
            .says({ { Peel, "Look at that. Edge to edge. I keep reaching for the hole." },
                    { Peel, "'All is a short word.' She gave us that for nothing. I have offered her a column. She says: after lunch." },
                    { Peel, "And under it, page two: 'Keeper Gets His Wages.' Thirty-one years of them. He asked if he might have it in small coins, for the turnstiles.", "print" },
                    { Peel, "And no name. 'The keeper, who asked not to be named.' The best story of my life, and I have left out the best of it. You have ruined me, kid. Well done.", "hold" } });
        m.talk(Peel, "lantern", "See the front page").shows("front.open").when("open")
            .says({ { Peel, "Look at that. Edge to edge. I keep reaching for the hole." },
                    { Peel, "Two thousand people, and not one of them pushed. The railway has discovered that it always meant to open that station. There is going to be a ribbon." },
                    { Peel, "They have asked Tull to cut it. The whole city knows his face, so he may as well use it.", "print" },
                    { Peel, "They asked me who the old man with the broom was. I said: what old man?", "hold" } });
        m.go("market.gallery", "Go and see whether the market clock is going").check().shows("crake.note")
            .way({ { Hedda, "The captain. The ferry clock is going. The weather is fine, the boat is dry and I have sold every ticket. I am extremely worried." },
                   { Banks, "Sergeant Banks. No complaints. I am only telephoning because I have never had the chance to say that." } })
            .says({ { Rosa, "He is going! Listen to him! And look, a letter came for you, on that paper of his. It smells of nothing at all." },
                    { Rosa, "The library is getting its roof. The city is paying. Your Mr Nunn came to tell me himself, and asked whether I thought that he deserved it. I gave him a carnation.", "nunn.kind" },
                    { Rosa, "The library is getting its roof. The city is paying. Nobody has seen Mr Nunn, but there is a new sign on his desk. It says: 'Please ask.'", "nunn.cold" } });
        m.add(StoryAct::Wait, "cooper", "Go down to Cooper Gate for the last winding of the day", Tull).hours(20, 24).check()
            .way({ { Jo, "This is a northbound local, calling at Terminal, Cooper Gate and Hamilton Green. I just like to say it." } });
        m.talk(Tull, "cooper", "Say good evening")
            .says({ { Tull, "Good evening. It is {now}. You are exactly on time." },
                    { Tull, "I have been thinking about it, as I said that I would. About the newspaper. I have decided that I did not mind it. One ought to be told, once, that one was seen.", "print" },
                    { Tull, "Nobody has asked me anything at all today. It was a lovely day. Thank you for that. I know what it cost her.", "hold" },
                    { You, "Shall I hold the lamp?" },
                    { Tull, "If you would not mind, I will hold the lamp. My knee, you see. Eleven turns. She will tell you when." },
                    { You, "Good evening, old girl." },
                    { Tull, "There. Do you hear? She answered." } });
        all.push_back(m);
    }
}

} // namespace pm
