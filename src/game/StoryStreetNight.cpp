// StoryStreetNight.cpp - strangers of the evening and the night. See StoryStreet.cpp.
#include "Story.h"

namespace pm {
namespace {
using W = StoryWho;
constexpr W You = W::You, Guest = W::Guest, Guest2 = W::Guest2;
}

void storyStreetNight(std::vector<StoryMission>& all) {
    {
        StoryMission m;
        m.key = "s.sax"; m.title = "Something Slow"; m.chapter = 0; m.giver = Guest; m.place = "corner.first";
        m.hour0 = 21; m.hour1 = 3; m.reward = 20; m.guest = "Saxophonist"; m.guestLook = 16;
        m.known = { { You, "He plays the same eight bars every night, for a window on the third floor. Last night it was opened." } };
        m.talk(Guest, "corner.first", "Listen to the end, and then say something")
            .says({ { Guest, "That was not the end. There is no end. I only know eight bars of it. She used to hum the rest." }, { You, "Who?" },
                    { Guest, "Third floor. The one with the geranium. She moved in, in June. I have been working up to saying hello since July, in B flat." },
                    { Guest, "They would have it at the record shop. Everybody has heard it, and nobody knows what it is called. If I had the other half, I could play her the whole question." } });
        m.go("shop.records", "Ask for the tune at Needle & Groove").check()
            .says({ { You, "I hummed it. The man behind the counter hummed the rest. It is called 'I Beg Your Pardon'." } });
        m.talk(Guest, "corner.first", "Hum him the other half").check()
            .says({ { Guest, "It goes up! It goes up, there! All this time I have been going down." }, { Guest, "Stay a minute. If the window opens, I shall need somebody to hold the hat." } });
        all.push_back(m);
    }
    {
        StoryMission m;
        m.key = "s.couple"; m.title = "Nineteen Fifty-Eight, Again"; m.chapter = 0; m.giver = Guest; m.place = "sight.light";
        m.hour0 = 17; m.hour1 = 22; m.reward = 25; m.guest = "Mr Abelard"; m.guest2 = "Mrs Abelard"; m.guestLook = 20;
        m.known = { { You, "They met on this railing in 1958. The picture of it came out black, because she had left her thumb on the lens. They have kept it." } };
        m.talk(Guest, "sight.light", "See what the old couple want")
            .says({ { Guest, "Young person! You have got a camera, and two hands. We need somebody with both." },
                    { Guest2, "He dropped the last one in the river. In 1961. He says that it was the wind." }, { Guest, "It was the wind." },
                    { Guest2, "We want the light on the island behind us, like the first time. It has to be the light. Not the bridge. Everybody has got the bridge." } });
        m.add(StoryAct::Photo, "sight.light", "Photograph the light on Rock Island").wide(1400).check()
            .says({ { You, "Light, water, and two people who have stopped looking at the camera and are looking at each other." } });
        m.talk(Guest2, "sight.light", "Tell them that it has come out").check()
            .says({ { Guest2, "No thumb?" }, { You, "No thumb." }, { Guest2, "What a pity. I shall draw one on." } });
        all.push_back(m);
    }
    {
        StoryMission m;
        m.key = "s.cook"; m.title = "Two Hundred Eggs"; m.chapter = 0; m.giver = Guest; m.place = "shop.diner.n";
        m.hour0 = 2; m.hour1 = 8; m.reward = 40; m.guest = "Night cook"; m.guestLook = 23;
        m.known = { { You, "The night cook of the Lucky Penny can tell what somebody does for a living from how they want their eggs. Mine said: walks a lot, asks questions." } };
        m.talk(Guest, "shop.diner.n", "Ask the cook what is burning")
            .says({ { Guest, "Nothing is burning. That is the trouble. I have got the pan, I have got forty tram men coming at six, and I have got no eggs." },
                    { You, "None?" }, { Guest, "One. I am keeping it for morale. My cousin has two hundred at the market, packed, waiting, and a van with three wheels." },
                    { Guest, "It wants a car, and somebody who can go round a corner as if there was a sleeping child in the back." } });
        m.go("market.door", "Drive to the market and pick up the eggs").by(Travel::Car, "market.door").check()
            .says({ { You, "Two hundred eggs, and a cousin who has waved me off as if I was going to sea." } });
        m.carry("shop.diner.n", "two hundred eggs", "Drive the eggs to the Lucky Penny, whole").drive().check()
            .says({ { You, "One of them cracked. It was looking at me." } });
        m.talk(Guest, "shop.diner.n", "Tell the cook that breakfast is outside")
            .says({ { Guest, "A hundred and ninety-nine! I have had them come in worse from the chicken." }, { Guest, "Sit. How do you like them? No, do not tell me. I will tell you." } });
        all.push_back(m);
    }
    {
        StoryMission m;
        m.key = "s.ring"; m.title = "A Quarter to Sunset"; m.chapter = 0; m.giver = Guest; m.place = "spire.lobby";
        m.hour0 = 16; m.hour1 = 21; m.reward = 30; m.guest = "Nervous man"; m.guestLook = 22;
        m.known = { { You, "He was going to ask her at sunset. She had been going to ask him at a quarter to." } };
        m.talk(Guest, "spire.lobby", "Ask the nervous man whether he needs to sit down")
            .says({ { Guest, "Do I look calm? Say that I look calm. She is coming at sunset. I am going to ask her at the top. I have got the ring, I have got the words, and I have got nothing in my hand." },
                    { You, "Flowers?" }, { Guest, "Flowers! There! That is what it was! I knew that there was a thing!" },
                    { Guest, "I cannot leave the lift. If she comes and I am not here, she will think that I am not here." } });
        m.buy(14, 1, "shop.flowers", "tulips", "Buy tulips at a flower shop").pays(15).check()
            .says({ { You, "Tulips. The girl in the shop said: 'Oh, good luck to him.' I had not said a word." } });
        m.add(StoryAct::Reach, "deck", "Bring them up to the observatory before the sun goes down").within(2.2f).check()
            .way({ { Guest, "It is me. From the lobby. I am upstairs. She is early. She is looking at the view. I am looking at the door. Where are you?" } })
            .says({ { Guest, "Thank you. Go away. No, stay! No, go." }, { You, "She has got a ring in her hand as well." } });
        all.push_back(m);
    }
    {
        StoryMission m;
        m.key = "s.minutes"; m.title = "Back in Five Minutes"; m.chapter = 0; m.giver = Guest; m.place = "shop.laundry";
        m.hour0 = 18; m.hour1 = 24; m.reward = 25; m.guest = "Man in a dressing gown"; m.guestLook = 28;
        m.known = { { You, "The laundry clerk had gone out for five minutes in order to win a bet about how long people would believe in a sign. The answer is two hours." } };
        m.talk(Guest, "shop.laundry", "Ask the man in the dressing gown how he is")
            .says({ { Guest, "The sign says: 'Back in five minutes.' I have now read it for two hours. I am on quite close terms with it." },
                    { You, "And your clothes?" }, { Guest, "In there. Number four. Going round. They look happier than I am." },
                    { Guest, "He will be at the tavern. He is always at the tavern. I would fetch him, but I am not dressed for it." } });
        m.talk(Guest2, "shop.tavern", "Find the laundry clerk at the Kilbride Tavern").check()
            .says({ { Guest2, "Has it been five minutes?" }, { You, "It has been two hours." }, { Guest2, "Two hours! Barney, pay up! He said that nobody would last for more than one." } });
        m.guest2 = "Laundry clerk";
        m.talk(Guest, "shop.laundry", "Bring the good news back").check()
            .says({ { Guest, "He has a bet on it? How much?" }, { Guest, "And I held out for two hours, against a field? In a dressing gown?" }, { Guest, "Tell him that I want half. And my trousers." } });
        all.push_back(m);
    }
    {
        StoryMission m;
        m.key = "s.poet"; m.title = "Fares and Verses"; m.chapter = 0; m.giver = Guest; m.place = "corner.madison.n";
        m.hour0 = 19; m.hour1 = 4; m.reward = 25; m.guest = "Cab driver"; m.guestLook = 14;
        m.known = { { You, "She drives by night and writes at red lights. It is why her lines are so short." } };
        m.talk(Guest, "corner.madison.n", "Ask the cab driver what she is writing")
            .says({ { Guest, "I am off duty. I am looking for a word. 'The avenue at four, a long wet something, and every light on it is saying ...' What does it say?" } })
            .asks({ { "'Go.'", "poem.go", { { Guest, "'And every light on it is saying go.' Yes. That is what they do say, at four. All the way down, one after another." } } },
                    { "'Stay.'", "poem.stay", { { Guest, "'And every light on it is saying stay.' Oh, that is sad. That is much better. I will have to change the river." } } } });
        m.go("shop.books", "Leave the poem at Foxed Page Books").check()
            .says({ { You, "The bookseller keeps them in a shoe box. There are two hundred. He says that he is waiting for her to ask what he thinks." } });
        m.known.push_back({ You, "'The avenue at four, a long wet ribbon, and every light on it is saying go.'", "poem.go" });
        m.known.push_back({ You, "'The avenue at four, a long wet letter, and every light on it is saying stay.'", "poem.stay" });
        all.push_back(m);
    }
    {
        StoryMission m;
        m.key = "s.boat"; m.title = "Three Centimetres"; m.chapter = 0; m.giver = Guest; m.place = "basin";
        m.hour0 = 14; m.hour1 = 21; m.reward = 30; m.guest = "Man with a boat"; m.guestLook = 26;
        m.known = { { You, "He built a boat in his cellar for eleven years. It is three centimetres wider than the door. He has now begun to look at the house differently." } };
        m.talk(Guest, "basin", "Ask him which of the boats is his")
            .says({ { Guest, "None of them. Mine is at home. Eleven years I have been building her. She is finished. She is perfect. She is in the cellar." },
                    { You, "And the door?" }, { Guest, "The door is three centimetres too narrow. Or she is three centimetres too wide. My wife and I see it differently." },
                    { Guest, "I need a tape measure that is on my side. No. Get me some tape. The sticky kind. I have had an idea, and I do not want to be talked out of it." } });
        m.buy(15, 3, "shop.hardware", "tape", "Buy a roll of tape at a hardware shop").pays(10).check();
        m.talk(Guest, "basin", "Bring him the tape").check()
            .says({ { Guest, "Good. Strong. This will hold the letters on. I am going to call her 'Cellar Door', leave her where she is, and have the water come to me." },
                    { You, "Will it?" }, { Guest, "In that house? Give it one wet winter." } });
        all.push_back(m);
    }
}

} // namespace pm
