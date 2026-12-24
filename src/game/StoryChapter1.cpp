// StoryChapter1.cpp - "Ten Past Four": the clocks of the city stop, one at a time.
#include "Story.h"

namespace pm {
namespace {
using W = StoryWho;
constexpr W You = W::You, Peel = W::Peel, Tull = W::Tull, Jo = W::Abara, Nunn = W::Nunn, Rosa = W::Rosa, Hedda = W::Lindqvist, Banks = W::Banks, Grey = W::GreyHat, Guest = W::Guest;
}

void storyChapter1(std::vector<StoryMission>& all) {
    // ------------------------------------------------------------- the job
    {
        StoryMission m;
        m.key = "hole"; m.title = "A Hole in Page One"; m.chapter = 1;
        m.giver = Peel; m.place = "lantern"; m.reward = 60;
        m.brief = "The Evening Lantern has a card in its window: LEGS WANTED. The lift goes to the fifth floor.";
        m.known = { { You, "The Evening Lantern pays by the picture. Its editor keeps a hole in page one for a story that she cannot name yet: somebody is stopping the clocks." } };
        m.talk(Peel, "lantern", "Ask about the job")
            .says({ { Peel, "You are here about the card in the window. Legs wanted. Have you got two?" },
                    { You, "Both of them." },
                    { Peel, "Hired. Four words. I like it. Constance Peel, editor, proof-reader and, since Monday, plumber." },
                    { You, "There is a hole in your front page." },
                    { Peel, "Eleven nights now. I leave it open for the story that is coming. This city is up to something. I can smell it, and I have a cold." },
                    { Peel, "The clock in Harlan Terminal has stopped. Four hundred people an hour are meeting under it at the wrong time. Get me a picture." },
                    { You, "Of a stopped clock? How will anybody tell?" },
                    { Peel, "That, kid, is what captions are for." } });
        m.go("terminal.clock", "Go to the clock in Harlan Terminal").check()
            .way({ { Peel, "Peel, on the telephone. I forgot to say: over the street, past the avenue, big building, sounds like shoes." },
                   { Peel, "The kiosk is in the middle. Do not photograph the pigeon. Everybody photographs the pigeon." } });
        m.add(StoryAct::Photo, "terminal.clock", "Photograph the stopped clock").wide(14)
            .shows("ph.terminal").gives("tenpast")
            .says({ { You, "Ten past four. It is nowhere near ten past four." },
                    { Banks, "You with the camera. Is that your clock?" } });
        m.talk(Banks, "terminal.board", "Talk to the sergeant by the departures board").check()
            .says({ { Banks, "Sergeant Banks. I have had this shift since six, this bagel since eight, and that clock since nine. Guess which one I have got anywhere with." },
                    { You, "Has somebody reported it?" },
                    { Banks, "Everybody has reported it. A man reported it to me twice, because he was early the second time." },
                    { Banks, "Write this down, it will save me doing it. Not broken. No tool marks. Somebody opened the case with a key, stopped the hands at ten past four, and shut it again. Politely." },
                    { You, "Is that a crime?" },
                    { Banks, "It is on my list. My list has a page for things that are not crimes yet." } });
        m.add(StoryAct::Reach, "lantern", "Bring the film to the Lantern before it goes to press").within(1.7f).check()
            .way({ { Peel, "Peel. The presses roll in a few minutes, and they do not roll backwards. Where are you?" },
                   { Peel, "Lift. Fifth floor. Do not stop to read the directory. Nobody on it is interesting." } })
            .says({ { Peel, "In focus. The clock is in it. You have no idea how often I am sent one without the other." },
                    { You, "The sergeant says that it was done with a key." },
                    { Peel, "With a key. That is three words, and they are the best three I have had this month." },
                    { Peel, "The library clock stopped last week. I took it for the damp. Go and see a man called Nunn. He will annoy you. It is how you know that he is working." } });
        all.push_back(m);
    }
    // ------------------------------------------------------------- the library
    {
        StoryMission m;
        m.key = "nunn"; m.title = "Quiet, Please"; m.chapter = 1; m.need = "hole";
        m.giver = Nunn; m.place = "library.desk"; m.reward = 45; m.hour0 = 8; m.hour1 = 22;
        m.brief = "The clock of the Aldersey Library stopped last week. Peel says to ask for Percival Nunn, and to be patient.";
        m.known = { { You, "In the winter of 1931 the city paid a keeper to go round its clocks at night. The library remembers six of them. The list says seven." } };
        m.talk(Nunn, "library.desk", "Ask Mr Nunn about the library clock")
            .says({ { Nunn, "Is that a question, or are you only standing there?" },
                    { You, "Your clock stopped last week." },
                    { Nunn, "Did it stop? Or was it stopped? And which of those did you come up all those stairs to ask?" },
                    { You, "The second one." },
                    { Nunn, "Better. It showed ten past four for a day and a half. Then one morning it was going again, and right. Would you not call that the odder half of it?" },
                    { You, "Who mended it?" },
                    { Nunn, "Is there not a gallery of bound newspapers just behind you? And is it not remarkable what people will fail to look at?" } });
        m.find("library.papers", "The Lantern, January 1931", "Find the Lantern of January 1931 among the bound newspapers", 5.0f).check()
            .way({ { Nunn, "Would it help you to know that a wet winter was involved? It would have helped me." } })
            .gives("wound31").shows("keepers")
            .says({ { You, "'The round of the keeper, nightly.' Terminal, library, court house, cathedral, market, ferry house. And then: 'seven, as before.'" },
                    { You, "As before what?" } });
        m.talk(Nunn, "library.desk", "Show Mr Nunn what you have found").check()
            .says({ { Nunn, "You found it? In under an hour? Have you ever thought of doing something quieter?" },
                    { You, "There are seven clocks on the list, and it names six." },
                    { Nunn, "Does it?" },
                    { You, "You knew that." },
                    { Nunn, "Shall we say that I had counted? And shall we say, also, that I never found the seventh, and that it has cost me some sleep?" },
                    { Nunn, "Is there not a clock over Tannery Market? And does a woman called Delmar not sell flowers right under it, and miss nothing at all?" } });
        all.push_back(m);
    }
    // ------------------------------------------------------------- the market
    {
        StoryMission m;
        m.key = "rosa"; m.title = "Flowers Know Everything"; m.chapter = 1; m.need = "nunn";
        m.giver = Rosa; m.place = "market.flowers"; m.reward = 55; m.hour0 = 6; m.hour1 = 21;
        m.brief = "Rosa Delmar sells cut flowers in Tannery Market, under a clock that has stopped at ten past four.";
        m.known = { { You, "An old man in a brown coat, with a ring of keys, was at the market clock. He bought a carnation. Rosa thinks that it was for the clock." },
                    { You, "She has me down as a lily: reliable, and strong in a closed room.", "lily" },
                    { You, "She has me down as a thistle: honest, and hard to give away.", "thistle" } };
        m.talk(Rosa, "market.flowers", "Talk to Rosa about the market clock")
            .says({ { Rosa, "Do not tell me. You want something for a person you have only just met and already owe an apology." },
                    { You, "I want to ask about the clock." },
                    { Rosa, "Everybody wants something. Asking is free, my darling. Answers, I sell with greenery." },
                    { Rosa, "I have a basket for St Aldric's, for the candles of those at sea. My boy has twisted his ankle and my van has twisted everything. You walk it up there, you walk, you do not run, and then we talk." } });
        m.carry("church.sea", "a basket of white lilac", "Carry the lilac to St Aldric's, whole").check()
            .way({ { Rosa, "White lilac means: do you remember? So hold it up straight, or it means: who dropped this?" },
                   { Peel, "Peel. I hear you are delivering flowers. Is it for me? Do not answer. It costs by the minute." } })
            .says({ { You, "They have a whole wall of candles here for people at sea. One of them has a tag on it: 'for the late ferry'." } });
        m.go("church.notices", "Look at the notices by the door")
            .says({ { You, "Bells on Thursday, soup every day. 'If anyone has seen who mended our clock, the ringers would like to buy him a drink.'" },
                    { You, "Mended. Again." } });
        m.talk(Rosa, "market.flowers", "Go back to Rosa").check()
            .gives("restart")
            .says({ { Rosa, "It got there? Upright? Look at you. Sit, there is nowhere to sit, lean on something." },
                    { Rosa, "So. An old man, brown coat, ring of keys like this, like a dinner plate. He stood under my clock with his hat off." },
                    { Rosa, "He bought one carnation. Red. That is 'my heart aches for you'. And he said it. To the clock. 'I am so sorry, old friend. Thursday.'" },
                    { You, "And on Thursday it was going?" },
                    { Rosa, "On Thursday it was going. Now I ask you something. If a man is sorry for a thing, did he do it?" } })
            .asks({ { "People are mostly sorry for what they did.", "thistle", { { Rosa, "Ha! A thistle. You say what you think and nobody will ever put you in a vase. Good. I trust a thistle." } } },
                    { "He may be sorry for whoever did.", "lily", { { Rosa, "A lily, then. Kind, and it fills the room. Careful, my darling. People will lean on you." } } } });
        m.talk(Rosa, "market.flowers", "Ask her when he comes").gives("keys")
            .says({ { Rosa, "He goes home from here at the same time every evening, up Third Avenue to the elevated. He walks as if the pavement was asleep." },
                    { Rosa, "And take these. Forget-me-nots. No, you do not pay. You will remember that you did not pay. That is how it works." } });
        all.push_back(m);
    }
    // ------------------------------------------------------------- following the keys
    {
        StoryMission m;
        m.key = "keys"; m.title = "The Man With the Keys"; m.chapter = 1; m.need = "rosa";
        m.giver = Rosa; m.place = "market.door"; m.reward = 70; m.hour0 = 16; m.hour1 = 23;
        m.brief = "The old man with the keys goes home up Third Avenue in the evening. Rosa will point him out.";
        m.known = { { You, "The old man takes the elevated line, and pays no fare. The woman who drives it knows him, and will not talk about it." } };
        m.talk(Rosa, "market.door", "Let Rosa point him out")
            .says({ { Rosa, "There. No, do not look! Now look. Brown coat, by the steps. You see how he checks his watch and then checks the sky? He trusts neither." },
                    { You, "I only want to see where he goes." },
                    { Rosa, "Then keep back. He stops to listen. I never saw a man listen so much to a street." } });
        m.add(StoryAct::Follow, "corner.17th", "Follow the old man without being seen", Tull).start("corner.14th").check()
            .way({ { You, "He says good evening to the clock outside the pawnbroker's. By name, I think." },
                   { Peel, "Peel. Are you following him? Do not tell me. If you are breathing on the telephone, he can hear it too." },
                   { You, "He is counting something. His steps. Or the lamp posts." } })
            .says({ { You, "Up the stairs to the trains. He never touched the turnstile. It opened." } });
        m.talk(Jo, "el.17", "Ask the motorwoman on the platform").check()
            .says({ { Jo, "Good evening. This is an uptown platform. Please stand back from whatever it is that you are about to ask." },
                    { You, "The old man who just got on..." },
                    { Jo, "We thank all passengers for not discussing other passengers." },
                    { You, "He did not pay." },
                    { Jo, "This train is not aware of that." },
                    { You, "I write for the Lantern. Well. I carry for it." },
                    { Jo, "Then ride with me to 23rd Street and look out of the window like a normal person. The next service is good, and so is the one after that." } });
        m.go("el.23", "Ride the elevated line to 23rd Street").by(Travel::Train, "el.17").gives("freeride")
            .way({ { Jo, "This is a northbound train. The next stop is 20th Street. Change here for the shuttle, the subway, and your mind." },
                   { Jo, "On the left, the river. On the right, eleven people who never draw their curtains. We do not look." } })
            .says({ { You, "End of the line, and he is nowhere. There is one carnation on the seat." } });
        m.talk(Jo, "el.23", "Talk to Jo Abara at the end of the line").check()
            .says({ { Jo, "This train terminates here. So does this conversation, in about a minute." },
                    { You, "Where does he go?" },
                    { Jo, "Down. He goes to work. He has gone to work every night for as long as I have, and nobody has paid him for any of it." },
                    { You, "To stop the clocks?" },
                    { Jo, "Mind the gap between what you have seen and what you think. Good night. Take all your belongings with you." } });
        all.push_back(m);
    }
    // ------------------------------------------------------------- the river
    {
        StoryMission m;
        m.key = "ferry"; m.title = "We Will Probably Sink"; m.chapter = 1; m.need = "rosa";
        m.giver = Hedda; m.place = "ferry"; m.reward = 60;
        m.brief = "The clock on the Kings Ferry house has stopped as well. Its captain is taking it as a sign.";
        m.known = { { You, "Two men in grey hats have been counting stopped clocks on the river walk. Somebody sends them, and means to have the whole lot in one night." } };
        m.talk(Hedda, "ferry", "Ask the captain about the ferry clock")
            .says({ { Hedda, "If you are here for the crossing: the boat is sound, the crew is sober and the river is calm. So something is wrong." },
                    { You, "I came about your clock." },
                    { Hedda, "There. I knew it. Ten past four since yesterday. My grandfather's boat went down at ten past four." },
                    { You, "I am sorry." },
                    { Hedda, "He was not on it. He had stopped to look at the clock. That is why I am here at all, and why I do not like to see it stopped." },
                    { Hedda, "Two men came to look at it at dusk. Grey hats. They did not take the ferry. Nobody comes down here not to take the ferry." } });
        m.add(StoryAct::Wait, "ferry.south", "Wait on the river walk for the dusk").hours(18, 24).check()
            .way({ { Hedda, "Stand by the railing and look as if you had missed something. Everybody here has. You will not be noticed." } })
            .says({ { You, "Lamps coming on over the water. And two grey hats, coming along the railing." } });
        m.add(StoryAct::Listen, "ferry.south", "Listen to the men in the grey hats", Grey).check()
            .way({ { Grey, "That's four down. Terminal, library, market, and this wet thing." },
                   { Guest, "And every one of them is going again by the weekend. Somebody goes round after us." },
                   { Grey, "Let him go round. He's a hundred years old. When the day comes we do the whole lot in one night, and then he'll have to be in six places." },
                   { Guest, "What does the boss want with a lot of stopped clocks?" },
                   { Grey, "He says it's about property." },
                   { Guest, "It's always about property." } });
        m.guest = "Man in a newer hat"; m.guestLook = 24;
        m.add(StoryAct::Photo, "sight.bridge", "Get both of them in a picture of the bridge").wide(900).hours(5, 24)
            .shows("ph.bridge").gives("greyhats")
            .says({ { You, "Bridge, river, two hats. Tourists have taken worse." } });
        m.talk(Hedda, "ferry", "Tell the captain what you have heard").check()
            .says({ { Hedda, "Six clocks in one night. That is not vandalism. That is weather. Somebody has made a forecast." },
                    { You, "Would you tell me if you saw them again?" },
                    { Hedda, "I will ring the bell. If you hear it, come. If you do not hear it, we have sunk, and it was good to have met you." } });
        all.push_back(m);
    }
    // ------------------------------------------------------------- the closed station
    {
        StoryMission m;
        m.key = "the.doors"; m.title = "Mind the Doors"; m.chapter = 1; m.need = "keys";
        m.giver = Jo; m.place = "mouth.terminal"; m.reward = 50; m.hour0 = 20; m.hour1 = 6;
        m.brief = "Jo Abara has the first shift under Fifth Avenue tonight. She says there is something that one can only see from the left-hand window.";
        m.known = { { You, "There is a station between Terminal and Hamilton Green where no train stops. On its platform hangs a clock. It is lit, and it is right." } };
        m.talk(Jo, "mouth.terminal", "Meet Jo at the subway stair")
            .says({ { Jo, "Ladies and gentlemen, and you. This service has a delay between stations tonight, and I am about to cause it." },
                    { You, "Why are you telling me?" },
                    { Jo, "Because you left the carnation on the seat. Anybody else would have taken it, or thrown it away." },
                    { Jo, "Northbound, first car, left-hand side. Between here and Hamilton Green I will be going at a walking pace. It is leaves on the line." },
                    { You, "It is underground." },
                    { Jo, "They are very determined leaves." } });
        m.go("sub.green", "Take the subway from Terminal to Hamilton Green").by(Travel::Train, "sub.terminal").check().gives("light")
            .way({ { Jo, "This is a northbound local. Please do not lean on the doors. Please do look out of the window." },
                   { You, "Tiles. Dust. A sign: COOPER GATE. There is no such stop on the map." },
                   { You, "And there is a light. A clock, all by itself, and it is going." } })
            .says({ { You, "It said the same as my watch. To the minute." } });
        m.go("cooper.stair", "Look for a way down, at Fifth Avenue and 23rd Street").check()
            .says({ { You, "A stair with a gate across it. New padlock, old gate, and the hinges have been oiled." },
                    { You, "On the wall, in chalk, a row of small clock faces. All of them say ten past four." } });
        m.talk(Peel, "lantern", "Tell Peel what is under her own front door")
            .says({ { Peel, "Let me read that back. There is a station under my building. It has been shut for ninety years. And it has the right time." },
                    { You, "Yes." },
                    { Peel, "Seventeen words, and I would have paid for forty. Not a line of it goes in until we know who winds it." },
                    { Peel, "First, find me a grey hat. A man who stops clocks carries a list. They all carry lists. It is what gets them caught." } });
        all.push_back(m);
    }
    // ------------------------------------------------------------- the grey hat
    {
        StoryMission m;
        m.key = "grey.hat"; m.title = "One Hat, Dropped"; m.chapter = 1; m.need = "ferry the.doors";
        m.giver = Banks; m.place = "court.door"; m.reward = 90;
        m.brief = "Sergeant Banks has a grey hat asking the porter of the Court House about its side door. She also has a sandwich.";
        m.known = { { You, "The grey hats work from a printed list of clocks, with the hours when nobody watches them. It was printed for Crake and Vesper, property." } };
        m.talk(Banks, "court.door", "Meet the sergeant outside the Court House")
            .says({ { Banks, "There. Under the arch. Grey hat. He has asked the porter three times when the side door is locked, and he does not look like a man with a parking fine." },
                    { You, "Can you not arrest him?" },
                    { Banks, "For what? Asking? I would have to start with you. Also, I have unwrapped this." },
                    { Banks, "But if somebody from the newspapers were to walk up to him and say good morning, and he were to run, I would call that interesting. I would write it down." } });
        m.add(StoryAct::Chase, "corner.eighth", "Say good morning to the man in the grey hat, and catch him", Grey).start("court.door").check()
            .way({ { Grey, "No comment! I said no comment!" },
                   { You, "I have not asked anything yet!" },
                   { Banks, "He runs like my brother-in-law. Straight, but not for long." } })
            .shows("timetable").gives("timetable")
            .says({ { Grey, "All right! All right. I've got a knee. It's only clocks, isn't it? Nobody ever got hurt by a clock." },
                    { You, "You have dropped your book." },
                    { Grey, "That's not mine. I never saw it before. Can I have it back?" } });
        m.add(StoryAct::Reach, "lantern", "Get the book to Peel before the last edition").within(1.7f).check()
            .way({ { Peel, "Peel. A book with a list in it. Did I not say? I am holding the page. The printer is holding his head." } })
            .says({ { Peel, "'Crake and Vesper, property.' Well, well. He has bought half of Tenth Avenue, and sent every tenant a fruit basket with the notice." },
                    { You, "Why would a man who buys buildings want to stop clocks?" },
                    { Peel, "That is the headline, kid. All we need now is everything that goes under it." },
                    { Peel, "And this came for you, by hand, on very good paper. He would like you to have a drink with him. On the fortieth floor." } });
        all.push_back(m);
    }
}

} // namespace pm
