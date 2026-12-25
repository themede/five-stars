// StoryChapter2.cpp - "The Keeper": who winds the clocks, and what they are worth.
#include "Story.h"

namespace pm {
namespace {
using W = StoryWho;
constexpr W You = W::You, Peel = W::Peel, Tull = W::Tull, Jo = W::Abara, Nunn = W::Nunn, Rosa = W::Rosa, Hedda = W::Lindqvist, Crake = W::Crake, Banks = W::Banks, Grey = W::GreyHat, Guest = W::Guest;
}

void storyChapter2(std::vector<StoryMission>& all) {
    // ------------------------------------------------------------- the fortieth floor
    {
        StoryMission m;
        m.key = "fortieth"; m.title = "A Desk With a View"; m.chapter = 2; m.need = "grey.hat";
        m.giver = Crake; m.place = "club"; m.reward = 40; m.hour0 = 17; m.hour1 = 2;
        m.brief = "Mr Everett Crake requests the pleasure. Castellane Tower, the Cumulus Club, by the window.";
        m.known = { { You, "Crake was charming for a quarter of an hour, and at the end of it I had been offered a job, a desk and a reason to stop asking." },
                    { You, "I kept his card. One never knows.", "card.kept" }, { You, "I tore up his card. It was very good card. It took two goes.", "card.torn" } };
        m.talk(Crake, "club", "Have a drink with Mr Crake")
            .says({ { Crake, "You came. Thank you. And you walked in past the doorman as if you owned the place. I do own it, and I still cannot do that." },
                    { You, "Your man dropped his book." },
                    { Crake, "He did, and you picked it up, and I am grateful. Do sit. That is the river. I think of it as underused." },
                    { You, "Why are you stopping the clocks?" },
                    { Crake, "What a good, short question. Thank you for it. I restore old things. One has to stop a clock in order to restore it. Ask anybody." },
                    { You, "They were working." },
                    { Crake, "So was my grandfather. Now, I have a desk downstairs with nobody at it. Your editor pays by the picture. I pay by the month, and I pay for the pictures not to be taken." } })
            .asks({ { "Keep his card. It might be useful.", "card.kept", { { Crake, "Thank you. I do so admire people who leave a door open. It lets in the most interesting draughts." } } },
                    { "Tear it up, slowly.", "card.torn", { { Crake, "Thank you for being clear. It saves such a lot of lunches." }, { Crake, "Do mind the step on your way down. It is forty floors." } } } });
        m.go("club.lobby", "Go down to the lobby").shows("card").gives("offer").when("card.kept");
        m.go("club.lobby", "Go down to the lobby").gives("offer").when("card.torn");
        m.talk(Banks, "club.door", "The sergeant is waiting outside").check()
            .says({ { Banks, "I was passing. I pass a lot of places. This one never offers me anything." },
                    { You, "He offered me a desk." },
                    { Banks, "He offered my captain a boat. Item nine on my list: people who say thank you before you have done anything." },
                    { Banks, "Watch your back going home. If a man like that has asked nicely, that was the first half." } });
        m.add(StoryAct::Escape, "club.door", "Somebody has followed you out. Lose him", Grey).check()
            .way({ { You, "Grey hat, on the other side of the street. He stops when I stop." },
                   { Peel, "Peel. Why are you out of breath? Never mind. Do not bring him here. We have only just had the carpet cleaned." } });
        m.talk(Peel, "lantern", "Tell Peel about the desk with the view").check()
            .says({ { Peel, "He offered you what? By the month?" }, { Peel, "I am not going to match it. I am going to tell you that it is flattering, and then I am going to hand you a flashlight." },
                    { Peel, "You kept the card, I see. Good. Never throw away an address.", "card.kept" },
                    { Peel, "You tore it up. I would have framed the pieces.", "card.torn" },
                    { Peel, "The motorwoman rang. She has got the key to a padlock. She said, and I quote: 'This is a special service. It will not be repeated.'" } });
        all.push_back(m);
    }
    // ------------------------------------------------------------- Cooper Gate
    {
        StoryMission m;
        m.key = "four.hundred"; m.title = "Four Hundred Nights"; m.chapter = 2; m.need = "fortieth";
        m.giver = Jo; m.place = "cooper.stair"; m.reward = 80; m.hour0 = 19; m.hour1 = 5;
        m.brief = "Jo Abara has the key to the padlock on Fifth Avenue and 23rd Street. She will be there after dark.";
        m.known = { { You, "Ambrose Tull winds the seventh clock, as his mother Edith did for four hundred nights when the city stopped paying for it. Ten past four is the keepers' own sign for: being seen to." } };
        m.talk(Jo, "cooper.stair", "Meet Jo at the gated stair")
            .says({ { Jo, "Attention please. This station is closed. It has been closed since the trains grew longer than the platform. Mind your head." },
                    { You, "Are we allowed down there?" },
                    { Jo, "Passengers are not. Staff are. Welcome to the staff. The pay is the same." } });
        m.buy(15, 2, "shop.hardware", "a flashlight", "Buy a flashlight in a hardware shop").pays(45).check()
            .way({ { Jo, "It is dark down there, and I only have the one lamp, and it is the property of the railway. As am I." } })
            .says({ { You, "Four big batteries, and it could stop a door. Right. Down we go." } });
        m.go("cooper", "Go down to the platform of Cooper Gate").check()
            .says({ { You, "The clock. Going. Somebody has polished the glass, and swept in a circle under it." } });
        m.find("cooper.marks", "the wall of tally marks", "Follow the footprints in the dust along the platform", 4.0f).like(StoryThing::Marks).gives("marks")
            .says({ { You, "Tally marks, in fives. Four hundred of them. And under the last one, in another hand: 'Four hundred. Ambrose can do it now.'" },
                    { Tull, "Good evening. It is {now}. I am so sorry, I was not expecting anybody." } });
        m.talk(Tull, "cooper", "Talk to the old man under the clock").check().shows("ph.platform").gives("seventh")
            .says({ { Tull, "Ambrose Tull. I hope that you did not trip. I sweep, but it is a long platform, and one gets to be a short man." },
                    { You, "You wind it. Every night." },
                    { Tull, "My mother swept here. When the station shut they stopped paying for the clock, and she said that nobody had told the clock. So she came down. Four hundred nights, until I was tall enough." },
                    { You, "And the others? You were seen at every clock that stopped." },
                    { Tull, "Afterwards, yes. I do try to be quick. I set the hands at ten past four, so that people know that it is being seen to. It is the keepers' sign. I suppose that there is nobody left who can read it." },
                    { You, "So somebody else stops them, and you start them again." },
                    { Tull, "He is young, whoever he is, and there are several of him. I am seventy-four and I have got one bad knee. It is {now}, by the way." } });
        m.talk(Tull, "cooper", "Ask him what ten past four was").gives("mark410")
            .says({ { Tull, "The last train out of here. Ten past four in the morning, a Sunday. My mother waved it off with a broom." },
                    { Tull, "Would you mind not putting it in the newspaper that I come here? I do not mind for myself. But the clock is rather shy." },
                    { You, "It is not my newspaper. But I will ask." },
                    { Tull, "That is very fair. It is {now}. You will want to be getting on." } });
        all.push_back(m);
    }
    // ------------------------------------------------------------- winding day
    {
        StoryMission m;
        m.key = "winding"; m.title = "Winding Day"; m.chapter = 2; m.need = "four.hundred";
        m.giver = Tull; m.place = "church.door"; m.reward = 75;
        m.brief = "Two clocks went down last night, and Ambrose Tull has one bad knee. He has asked, with many apologies, whether you have two good ones.";
        m.known = { { You, "It takes eleven turns to wind the bells of St Aldric's, and nine for the Court House. Ambrose counts them under his breath. So do I, now." } };
        m.talk(Tull, "church.door", "Meet Ambrose on the steps of St Aldric's")
            .says({ { Tull, "It is {now}. I am so sorry to ask. They did this one and the Court House, both in one night." },
                    { You, "What do I have to do?" },
                    { Tull, "Up to the ringers' floor. There is a square key behind the third bell. Eleven turns, never twelve. She will tell you when." },
                    { Tull, "And if you would say good evening to her first. It costs nothing, and she has been stopped all day." } });
        m.go("church.bells", "Climb to the ringers' floor").check()
            .says({ { You, "Good evening." }, { You, "Nine. Ten. Eleven." }, { You, "She is going." } });
        m.add(StoryAct::Reach, "court.gallery", "Reach the Court House clock before it is locked up").within(1.7f).check()
            .way({ { Tull, "I hope that this is the right end of the telephone. Hello? It is Ambrose. The porter locks the gallery soon. He is a kind man, but he is a punctual one." },
                   { Tull, "Nine turns for that one. He was made in a hurry." } })
            .says({ { You, "Good evening. Yes. Nine." }, { You, "There is a new scratch round the keyhole. Somebody has had a key cut, and cut it badly." } });
        m.talk(Tull, "church.door", "Tell Ambrose that both of them are going").check()
            .says({ { Tull, "I heard her strike. Thank you. You did not go to twelve." },
                    { You, "The key they used is a bad copy. Where would they have copied it from?" },
                    { Tull, "There are only two sets. Mine, and one that my mother gave to a library, a long time ago, to be looked after." },
                    { You, "Which library?" },
                    { Tull, "Oh, it would be the Aldersey. But they would never lend them. It is a very serious place." } });
        all.push_back(m);
    }
    // ------------------------------------------------------------- the petition
    {
        StoryMission m;
        m.key = "petition"; m.title = "Nine Hundred Names"; m.chapter = 2; m.need = "four.hundred";
        m.giver = Rosa; m.place = "market.coffee"; m.reward = 70; m.hour0 = 7; m.hour1 = 20;
        m.brief = "Every stall in Tannery Market has had a fruit basket. Rosa has had one, too, and she is furious.";
        m.known = { { You, "The market has been given notice to quit, in advance, by a man who does not own it yet. Nine hundred people have put their names down against him." } };
        m.talk(Rosa, "market.coffee", "Ask Rosa about the fruit basket")
            .says({ { Rosa, "Pears! He sends pears, in this market, forty steps from my cousin who has sold pears for thirty years. And under the pears, a letter. Notice to quit." },
                    { You, "Does he own the market?" },
                    { Rosa, "He says: 'in the event that he should'. In the event! I have an event for him." },
                    { Rosa, "Sit with me at the table, thistle, and say to people what you think of it.", "thistle" },
                    { Rosa, "Stand by me at the table, lily. You have a face that people sign for.", "lily" },
                    { Rosa, "The grey hats come and lean over people while they are writing. If you stand in front of them, they lean on you instead." } });
        m.add(StoryAct::Protect, "market.coffee", "Stand by Rosa's table and keep the grey hats off", Rosa).wide(48).check()
            .way({ { Rosa, "Here, my darling, and your address. No, he cannot read it from there. He cannot read." },
                   { Rosa, "Two hundred and eleven! And that one owes me for a wreath." } })
            .says({ { Rosa, "Nine hundred and four. In one afternoon. My grandmother only got six hundred, and that was against the plague of rats." } });
        m.buy(4, 4, "shop.pastry", "cannoli", "Rosa has earned something sweet: buy her cannoli").pays(12).check()
            .says({ { You, "Filled while I watched. She will still say that her cousin does them better." } });
        m.talk(Rosa, "market.flowers", "Bring them to Rosa").check()
            .says({ { Rosa, "For me? My cousin does them better. Give me the other one." },
                    { Rosa, "Listen. The letter has a line in it. 'Pursuant to the Hour Charter.' I asked the lawyer who buys tulips on Fridays. He went the colour of the tulips. The white ones." },
                    { Rosa, "He said: county reports, in the law library. And then he said that he had never said it." } });
        all.push_back(m);
    }
    // ------------------------------------------------------------- the law library
    {
        StoryMission m;
        m.key = "reports"; m.title = "1788 to Last Tuesday"; m.chapter = 2; m.need = "winding petition";
        m.giver = W::Orme; m.place = "court.law"; m.reward = 65; m.hour0 = 13; m.hour1 = 19;
        m.brief = "The Hour Charter should be in the county reports, in the law library of the Court House. It is open after lunch.";
        m.known = { { You, "The ground under the market, the ferry house and Cooper Gate is the city's for only as long as it keeps the hour. If every clock is silent for a whole day, it goes to whoever holds the heirs' rights. Crake holds them." } };
        m.talk(W::Orme, "court.law", "Ask leave to use the law library")
            .says({ { W::Orme, "I am at lunch." }, { You, "It is the afternoon, Judge." },
                    { W::Orme, "I am at lunch until I say that I am back. What do you want?" },
                    { You, "The Hour Charter." },
                    { W::Orme, "Do you know, you are the third this month? The first took notes. The second took a taxi. Volume ninety-three. Wash your hands." } });
        m.find("court.law", "volume ninety-three", "Find volume ninety-three of the county reports", 5.0f).like(StoryThing::Book).check().gives("reporter")
            .says({ { You, "Ninety-one, ninety-two, ninety-three. 'Gifts of land to the City, 1881.' Page four hundred and nine, and then page four hundred and twelve." },
                    { You, "It has been cut out. A clean cut, and somebody has mended the edge with paper tape so that the rest would not come loose. Who steals a page and then looks after the book?" } });
        m.add(StoryAct::Listen, "court.rotunda", "Two people under the dome are talking about the charter", Guest).check().gives("midnight")
            .way({ { Guest, "The wording is quite clear. 'Should they all be silent from one midnight to the next.' All. From. To." },
                   { Crake, "Thank you. And then the land goes back to the heirs?" },
                   { Guest, "To whoever has the heirs' rights. That is you. It cost you less than your hat." },
                   { Crake, "I am so grateful to that dentist. And you are sure that there are six?" },
                   { Guest, "The document says seven, but our man at the library could only ever count six." },
                   { Crake, "Then thank him for me, and let us have the six. What a very pleasant dome." } });
        m.guest = "Counsel for Crake"; m.guestLook = 26;
        m.talk(W::Orme, "court.law", "Tell the judge that a page is missing").check().gives("heirs")
            .says({ { W::Orme, "Cut out? With tape on it? That is a librarian. Nobody else would bother." },
                    { You, "If the clocks stop for a day, he gets the market." },
                    { W::Orme, "If. I have built a career on that word. Bring me the page itself, not the talk of the page. A judge cannot read what somebody remembers." },
                    { W::Orme, "Now I am back from lunch. Go away." } });
        all.push_back(m);
    }
    // ------------------------------------------------------------- the spare part
    {
        StoryMission m;
        m.key = "spare"; m.title = "Handle Like an Egg"; m.chapter = 2; m.need = "reports";
        m.giver = Hedda; m.place = "stevens"; m.reward = 95;
        m.brief = "The captain rang the bell: somebody has been at the ferry clock with a hammer. She knows where there is a spare movement. She expects it to break.";
        m.known = { { You, "The ferry clock has a new heart, out of a lightship that went down in 1902. Hedda says that this explains its character." } };
        m.talk(Hedda, "stevens", "Meet the captain at Stevens Dock")
            .says({ { Hedda, "They used a hammer this time. My clock has had its last sunset, I said, and then I remembered the lightship." },
                    { You, "What lightship?" },
                    { Hedda, "The one on the bottom of the harbour. We got the clock out. The movement is in this box. It is made like an egg, so carry it like an egg, and drive like somebody who has eggs." },
                    { You, "I will do my best." },
                    { Hedda, "Everybody did their best on the lightship, too." } });
        m.carry("ferry", "the movement of the lightship's clock", "Drive the movement to the ferry house, whole").drive().check()
            .way({ { Hedda, "This is the captain. I can hear every bump from here. I cannot, but I can imagine them, and that is worse." },
                   { Tull, "Hello? It is Ambrose. It is only that they do not like to be tilted. I am so sorry. Carry on." } })
            .says({ { Tull, "Oh, she is lovely. She is from 1870. Look at her teeth." }, { You, "Is she all right?" }, { Tull, "She is a little seasick. It is {now}. There: she is going." } });
        m.add(StoryAct::Escape, "ferry", "The grey hats have come back in a car. Lead them away from the clock", Grey).drive().check()
            .way({ { Hedda, "The hats! Take your car and be a nuisance. I shall stay with the clock, and go down with it if I have to." },
                   { Peel, "Peel. I am told that you are being chased by a car. Left, kid. When in doubt, always left. It is how I run this newspaper." } })
            .says({ { You, "They have gone the wrong way round the block. Twice." } });
        m.talk(Tull, "meridian", "Meet Ambrose at the Meridian, where it is quiet")
            .says({ { Tull, "I have been thinking. It is {now}, and I have been thinking since breakfast. They used a hammer. They have never used a hammer." },
                    { Tull, "They are in a hurry now. And they know about the clocks in the order of the list. There is only one other person who has ever had the list." },
                    { You, "Mr Nunn?" },
                    { Tull, "Oh, no. No, no. It is only that I do not like to think it, and I have now thought it for half an hour." } });
        all.push_back(m);
    }
    // ------------------------------------------------------------- the front page: the first parting of the ways
    {
        StoryMission m;
        m.key = "front.page"; m.title = "The Hole Gets Filled"; m.chapter = 2; m.need = "spare";
        m.giver = Peel; m.place = "lantern"; m.reward = 100;
        m.brief = "Peel has the grey hats, the charter, the dentist and the station. What she needs is a name. She would like Ambrose Tull's.";
        m.known = { { You, "We printed it: his name, his face and his round. The whole city knows who Ambrose Tull is. So does everybody else.", "print" },
                    { You, "We printed that it was damp. Crake thinks that the Lantern has gone to sleep. Ambrose is still nobody, and nobody can find him.", "hold" } };
        m.talk(Peel, "lantern", "See what Peel wants to do with the hole")
            .says({ { Peel, "Sit. Read. That is page one. 'The Man Who Keeps the Hour.' Forty lines, his face, his mother, the keys. It will make people cry on the elevated." },
                    { You, "He asked us not to." },
                    { Peel, "He did. If I print it, the whole city is watching those clocks by breakfast. Crake cannot touch one of them without an audience." },
                    { Peel, "And everybody who can read will know the face of the one old man who stands in Crake's way. I can count that high, too." },
                    { Peel, "The other page one says that it was damp. Dull. Safe. It buys us a few quiet nights, and Crake thinks that I have lost my nose." },
                    { Peel, "I have been staring at both of them for an hour. You found him. You say. That is three words, and I do not say them often." } });
        m.add(StoryAct::Go, "lantern.files", "Think it over by the picture files")
            .says({ { You, "Fires, 1901 to 1919. Everybody in these pictures is looking at the camera as if it could help." } });
        m.talk(Peel, "lantern", "Tell Peel what goes into the hole").check()
            .says({ { Peel, "The printer has got his hand on the lever. He is a patient man, but he has got a heavy hand. Well?" } })
            .asks({ { "Print it. Let the city look after him.", "print", { { Peel, "Then we print, and we print it large. I will ring him myself. I shall probably apologise. Do not tell anybody that I know how." } } },
                    { "Hold it. He asked for one thing.", "hold", { { Peel, "Damp it is. The most boring front page of my career, and I shall sign it." }, { Peel, "You are going to cost me a prize, kid. Go on. Get out, before I think about it." } } } });
        m.go("halloran.roof", "Watch the evening edition go out, from the roof").shows("front.print").when("print").check()
            .says({ { You, "Vans, boys, bundles. From up here you can watch the news go up the avenue. First one lamp, and then all of them." },
                    { Tull, "Hello? It is Ambrose. It is {now}. There are some people outside my door, and one of them has brought a cake. Is this something that you did?" } });
        m.go("halloran.roof", "Watch the evening edition go out, from the roof").shows("front.hold").when("hold").check()
            .says({ { You, "Vans, boys, bundles. Four people buy one, and read about the damp, and turn straight to the racing." },
                    { Tull, "Hello? It is Ambrose. It is {now}. I have read it. Damp! That was very kind of you. She would have laughed." } });
        all.push_back(m);
    }
}

} // namespace pm
