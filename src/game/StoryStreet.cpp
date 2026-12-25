// StoryStreet.cpp - strangers by day. Each stands at one place for a few hours and
// wants one thing; none of them has anything to do with the clocks. Those of the
// night are in StoryStreetNight.cpp.
#include "Story.h"

namespace pm {
namespace {
using W = StoryWho;
constexpr W You = W::You, Guest = W::Guest, Guest2 = W::Guest2;
}

void storyStreet(std::vector<StoryMission>& all) {
    {
        StoryMission m;
        m.key = "s.commuter"; m.title = "The 5:42"; m.chapter = 0; m.giver = Guest; m.place = "terminal.board";
        m.hour0 = 16; m.hour1 = 20; m.reward = 20; m.guest = "Man with a briefcase"; m.guestLook = 6;
        m.known = { { You, "He has missed the 5:42 every day since May. It is the only half hour of the day that nobody has asked him for." } };
        m.talk(Guest, "terminal.board", "Talk to the man with the briefcase")
            .says({ { Guest, "Excuse me. Has the 5:42 gone yet?" }, { You, "I think that it is just leaving." }, { Guest, "Good. Good. I do not want to catch it." },
                    { Guest, "I miss it every evening. I ring home, and I say: I have missed it, I will be half an hour. And then I have half an hour. Would you do me a kindness?" },
                    { Guest, "The oysters downstairs. I have always wanted to know whether they are any good, and I have never dared to spend the half hour finding out. Would you go and look?" } });
        m.go("terminal.oyster", "See whether the Oyster Rooms are any good")
            .says({ { You, "Tiled vaults, a counter as long as a train, and an old couple eating without a word, extremely happy." } });
        m.talk(Guest, "terminal.board", "Tell him about the oysters").check()
            .says({ { Guest, "Well?" } })
            .asks({ { "Go. It takes exactly half an hour.", "oysters.go", { { Guest, "Exactly half an hour. Yes. I see. I am going to miss the 6:12 as well, I think." } } },
                    { "Take somebody with you.", "oysters.two", { { Guest, "Do you know, she has never been to town in the evening? I shall ring and say that I have missed it. And that she should catch the other one." } } } });
        m.known.push_back({ You, "He was seen at the oyster counter, alone, with his hat on the next stool and his eyes shut.", "oysters.go" });
        m.known.push_back({ You, "There were two of them at the oyster counter in the end. She was explaining the timetable to him.", "oysters.two" });
        all.push_back(m);
    }
    {
        StoryMission m;
        m.key = "s.umbrella"; m.title = "One Umbrella, Sentimental"; m.chapter = 0; m.giver = Guest; m.place = "stop.madison";
        m.hour0 = 8; m.hour1 = 19; m.reward = 25; m.guest = "Woman with no umbrella"; m.guestLook = 7;
        m.known = { { You, "The umbrella has a duck for a handle. It has been lost nineteen times and has always come home." } };
        m.talk(Guest, "stop.madison", "Ask her what she is looking for")
            .says({ { Guest, "You have not seen a duck, have you?" }, { You, "What kind of a duck?" },
                    { Guest, "A wooden one, on the end of an umbrella. I left it on the bus, or at the terminal, or in 1987. The conductor says that everything goes to the baggage office in the end. He made it sound like a sermon." },
                    { Guest, "I would go myself, but if I leave the stop, the bus will come. You know how they are." } });
        m.find("terminal.bags", "an umbrella with a duck", "Find the umbrella in the baggage office", 4.0f).like(StoryThing::Umbrella).check()
            .says({ { You, "Forty-one umbrellas, a tuba, and a duck, looking as if none of this had anything to do with it." } });
        m.talk(Guest, "stop.madison", "Take the duck back to her").check()
            .says({ { Guest, "There you are! Do not say a word. Not you, dear. Him." },
                    { Guest, "It has not rained once while he was gone. It will now. You had better stand under here with us." } });
        all.push_back(m);
    }
    {
        StoryMission m;
        m.key = "s.fish"; m.title = "The One in the River"; m.chapter = 0; m.giver = Guest; m.place = "pier17";
        m.hour0 = 5; m.hour1 = 13; m.reward = 30; m.guest = "Angler"; m.guestLook = 8;
        m.known = { { You, "He has been after one particular fish for six years. He calls it Leonard. He would not know what to do if he caught it." } };
        m.talk(Guest, "pier17", "Ask him whether they are biting")
            .says({ { Guest, "Shh. Leonard can hear you." }, { You, "Who is Leonard?" },
                    { Guest, "Big. Grey. One eye. Six years I have been after him. He knows my boots. My wife says: bring home a fish today, or sleep on the pier with Leonard." },
                    { Guest, "There's a man called Hale, up in the market. Sells fish. If one of his happened to be the right size, who would have to know?" } });
        m.go("market.fish", "Get a fish of the right size from Hale").check()
            .says({ { You, "Hale has asked how big. I held out my hands. He said that nobody ever tells the truth about that, and gave me a smaller one." } });
        m.carry("pier17", "a bream, wrapped in the Lantern", "Bring him the fish before it is noticed").check()
            .says({ { Guest, "Look at that. Beautiful. She'll never..." }, { Guest, "It's got a price on it." }, { You, "I would take that off." },
                    { Guest, "Do you know, I could swear that Leonard just laughed." } });
        all.push_back(m);
    }
    {
        StoryMission m;
        m.key = "s.chess"; m.title = "White to Move"; m.chapter = 0; m.giver = Guest; m.place = "park.bandstand";
        m.hour0 = 10; m.hour1 = 19; m.reward = 25; m.guest = "Chess player"; m.guestLook = 28;
        m.known = { { You, "He plays against a friend who moved away in 1974. One move a month, by post. He is winning, and playing slowly on purpose." } };
        m.talk(Guest, "park.bandstand", "Look at the board")
            .says({ { Guest, "Sit. No, that is his chair. Stand. You see it? White to move. My friend has written to me to ask which piece I am afraid of." },
                    { Guest, "I will put it to you as a riddle. It goes straight on and never back; it is the smallest here; and if one leaves it alone for long enough, it wears a crown. Who is it?" } })
            .asks({ { "The king.", nullptr, { { Guest, "He has a crown already, and he goes backwards the whole time. It is all that he ever does. Look again." } } },
                    { "The pawn.", "chess.pawn", { { Guest, "The pawn. Yes. Everybody looks at the queen. Nobody asks where she came from." } } },
                    { "The knight.", nullptr, { { Guest, "He goes round corners. He would never forgive you for 'straight on'. Again." } } } });
        m.go("park.boathouse", "Post his answer at the boathouse, on the other side of the lake").check()
            .says({ { You, "'Dear Emil. The small one. Take your time. J.' One stamp, for a long way." } });
        m.known.push_back({ You, "It was the pawn. It is always the pawn.", "chess.pawn" });
        all.push_back(m);
    }
    {
        StoryMission m;
        m.key = "s.overdue"; m.title = "Twenty-Two Years Overdue"; m.chapter = 0; m.giver = Guest; m.place = "corner.fifth";
        m.hour0 = 9; m.hour1 = 18; m.reward = 30; m.guest = "Woman with a parcel"; m.guestLook = 15;
        m.known = { { You, "The book was 'How to Be on Time'. The library has let her off the fine, on condition that she reads it." } };
        m.talk(Guest, "corner.fifth", "Ask if she is all right")
            .says({ { Guest, "I have walked past that library every day for twenty-two years. On the other side of the street. In a hat." },
                    { You, "Why?" }, { Guest, "I owe them a book. I have worked it out. At two cents a day it is a hundred and sixty dollars and sixty cents. And I still have not finished it." },
                    { Guest, "Would you take it in? You have a face with no fines on it." } });
        m.carry("library.returns", "a book in brown paper", "Take the book to the returns desk").check()
            .says({ { You, "The clerk stamped it, looked at the date, looked at me, and stamped it again, more gently." } });
        m.talk(Guest, "corner.fifth", "Tell her what they said").check()
            .says({ { Guest, "What did they say? Were they terrible?" } })
            .asks({ { "They said: thank you for bringing it back.", "book.kind", { { Guest, "That is all? Twenty-two years! I could have had a card. I am going to go in there and get a card." } } },
                    { "They said that you may as well read the end.", "book.end", { { Guest, "But I gave it back! Now I shall have to go in and borrow it." }, { Guest, "Oh. Oh, that is clever of them." } } } });
        m.known.push_back({ You, "She crosses the street now. She still wears the hat.", "book.kind" });
        m.known.push_back({ You, "She has borrowed it again. It is due back on the fourteenth. She has written it on her hand.", "book.end" });
        all.push_back(m);
    }
    {
        StoryMission m;
        m.key = "s.dog"; m.title = "Six Leads, Five Dogs"; m.chapter = 0; m.giver = Guest; m.place = "park.gate";
        m.hour0 = 7; m.hour1 = 17; m.reward = 30; m.guest = "Dog walker"; m.guestLook = 19;
        m.known = { { You, "The smallest dog is called Senator. He was found where he always is, listening to the carousel." } };
        m.talk(Guest, "park.gate", "Ask why one lead has nothing on it")
            .says({ { Guest, "Do not panic. That is what I am telling them. Five, and they have all noticed that it ought to be six." },
                    { Guest, "Senator. He is so high, brown, and thinks that he is in charge. He slipped his collar by the lake. If I go after him with these five, we shall be a parade." },
                    { Guest, "He likes music. He has terrible taste." } });
        m.find("park.carousel", "Senator", "Look for the smallest dog near the carousel", 14.0f).like(StoryThing::Dog).check()
            .says({ { You, "There. Sitting in front of the carousel with his head on one side. It is playing a waltz. He is not leaving until it is over." } });
        m.talk(Guest, "park.gate", "Bring Senator back").check()
            .says({ { Guest, "Senator! Where have you been? No, do not look at them for support." },
                    { Guest, "Six. Count them with me. Six! You are a saint. He does not say so, but he has sat on your foot. That is as good as a vote." } });
        all.push_back(m);
    }
    {
        StoryMission m;
        m.key = "s.guard"; m.title = "Room Nine"; m.chapter = 0; m.giver = Guest; m.place = "museum.wax";
        m.hour0 = 10; m.hour1 = 18; m.reward = 25; m.guest = "Museum guard"; m.guestLook = 18;
        m.known = { { You, "The guard has painted for thirty years. One of the pears in room nine is his. The museum has not noticed, and it is the best pear." } };
        m.talk(Guest, "museum.wax", "Talk to the guard")
            .says({ { Guest, "Not too near, please. How many fruits do you see in this one?" }, { You, "Seven?" },
                    { Guest, "Seven is on the label. I have stood in front of it for thirty years. I would like to have an opinion on it from somebody who has not." },
                    { Guest, "Take a photograph of it, and tell me which one looks alive." } });
        m.add(StoryAct::Photo, "museum.wax", "Photograph the seven fruits").wide(9).check()
            .says({ { You, "Six of them look like wax. One pear looks as if it had just said something." } });
        m.talk(Guest, "museum.wax", "Tell the guard which one").check()
            .asks({ { "The pear on the left.", "pear.said", { { Guest, "The pear." }, { Guest, "They had it in for cleaning in 1994, and the pear came off. I had a small brush with me. I have never told anybody. Good afternoon." } } },
                    { "They are all very good.", "pear.unsaid", { { Guest, "Yes. That is what everybody says." }, { Guest, "The pear is good, though. Is it not?" } } } });
        m.known.push_back({ You, "I told him. He stood up straighter for the rest of the afternoon.", "pear.said" });
        m.known.push_back({ You, "I ought to have mentioned the pear. I think that he wanted me to.", "pear.unsaid" });
        all.push_back(m);
    }
    {
        StoryMission m;
        m.key = "s.juror"; m.title = "Juror Number Nine"; m.chapter = 0; m.giver = Guest; m.place = "court.door";
        m.hour0 = 11; m.hour1 = 16; m.reward = 25; m.guest = "Juror number nine"; m.guestLook = 25;
        m.need = "grey.hat";      // until then Sergeant Banks has the steps to herself
        m.known = { { You, "Eleven of them agreed at once. Number nine wanted to know what was in the sandwich." } };
        m.talk(Guest, "court.door", "Ask her why she is not at lunch")
            .says({ { Guest, "I am not allowed to talk about it. It is about a sandwich. I am not allowed to say whose." },
                    { Guest, "It turns on whether it was egg. Eleven of them are certain, and none of them has ever had one from there. You see my difficulty. I am not allowed to go near the place. You are." } });
        m.buy(0, 0, "shop.deli", "an egg roll", "Buy an egg roll in a deli").pays(8).check()
            .says({ { You, "It is certainly egg. There is no reasonable doubt about it." } });
        m.talk(Guest, "court.door", "Bring the evidence to juror number nine").check()
            .says({ { Guest, "Egg." }, { Guest, "And pepper. He never mentioned any pepper." }, { Guest, "I am going to be very unpopular this afternoon. Thank you. I was hungry as well." } });
        all.push_back(m);
    }
}

} // namespace pm
