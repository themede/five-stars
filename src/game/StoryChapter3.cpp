// StoryChapter3.cpp - "Short Notice": two ways through the same few days, by what went
// into the hole on page one, and one way out of them.
#include "Story.h"

namespace pm {
namespace {
using W = StoryWho;
constexpr W You = W::You, Peel = W::Peel, Tull = W::Tull, Jo = W::Abara, Nunn = W::Nunn, Rosa = W::Rosa, Hedda = W::Lindqvist, Crake = W::Crake, Banks = W::Banks, Grey = W::GreyHat, Guest = W::Guest, Guest2 = W::Guest2;

// ===================== the story is out: everybody is looking at him =====================
void printed(std::vector<StoryMission>& all) {
    {
        StoryMission m;
        m.key = "extra"; m.title = "Extra! Extra!"; m.chapter = 3; m.need = "front.page print";
        m.giver = Jo; m.place = "el.20"; m.reward = 80;
        m.brief = "All of the city wants to shake Ambrose Tull by the hand. He is on the elevated platform at 20th Street and cannot get off it.";
        m.known = { { You, "People want buttons off his coat. Ambrose has given away three, and apologised for running out." } };
        m.talk(Jo, "el.20", "Find Jo and Ambrose on the platform")
            .says({ { Jo, "This platform is experiencing a high volume of goodwill. Passengers are advised that the gentleman has only two hands." },
                    { You, "Is he all right?" },
                    { Jo, "He has signed eleven newspapers and a baby's bonnet. He keeps telling them the time, and they keep cheering." } });
        m.add(StoryAct::Protect, "el.20", "Keep the crowd off Ambrose until the train comes", Tull).wide(45).check()
            .way({ { Tull, "That is very kind of you, madam. It is {now}. Oh dear. Please do not clap." },
                   { Tull, "I do not think that I have ever been this late for anything." } })
            .says({ { Tull, "I am so sorry about all this. I read it. It was very well put. I did not know that I was brave." },
                    { You, "Did we do wrong by you?" },
                    { Tull, "My mother would have cut it out, and then told me off for being in it. I shall have to think about it. I will let you know." } });
        m.go("el.11", "See him down the line to 11th Street").by(Travel::Train, "el.20").check()
            .way({ { Jo, "This is a southbound train. It is running express, because I say so. Anybody wishing for an autograph may wish." } })
            .says({ { Tull, "Thank you. I can manage from here. I would only ask you to come as far as the corner, in case of autographs." } });
        m.go("corner.14th", "Walk up to 14th Street with him")
            .says({ { You, "No crowd here. Only a man in a grey hat, reading the Lantern. He is reading it very slowly." } });
        m.add(StoryAct::Escape, "corner.14th", "Draw the man in the grey hat away from Ambrose", Grey).check()
            .way({ { Grey, "Hey! You! You're the one with the camera! Where does the old man live?" },
                   { You, "Everywhere, once a night!" } });
        m.talk(Peel, "lantern", "Report to Peel").check().shows("letter.edie")
            .says({ { Peel, "Two thousand letters since breakfast. A woman has knitted him a cover for his key. One man wants to know whether he does wristwatches." },
                    { Peel, "And one is from somebody who can spell. Read it. She was the last ticket clerk at Cooper Gate, and she says: look at the picture, not at the frame." } });
        all.push_back(m);
    }
    {
        StoryMission m;
        m.key = "famous"; m.title = "Famous Before Lunch"; m.chapter = 3; m.need = "extra";
        m.giver = Banks; m.place = "court.clerk"; m.reward = 70; m.hour0 = 8; m.hour1 = 20;
        m.brief = "Somebody with beautiful manners has complained about Ambrose Tull. Sergeant Banks has been handed a warrant and does not like it.";
        m.known = { { You, "There is a warrant out for Ambrose, for interfering with public clocks. Sergeant Banks is looking for him in all the places where he is not." } };
        m.talk(Banks, "court.clerk", "Ask the sergeant what she is so cross about").shows("warrant")
            .says({ { Banks, "Item one: my feet. Item two: this soup. Item three: a warrant for an old man with a bunch of keys, signed before I had my coat off." },
                    { You, "He mends them!" },
                    { Banks, "I can read. I read it on the front page, with everybody else, along with what he looks like and when he goes out. Thank you for that." },
                    { Banks, "I have to look for him. Nobody has said that I have to be good at it. I am going to start at the zoo." } });
        m.add(StoryAct::Reach, "church.sea", "Reach Ambrose at St Aldric's before the police do").within(1.7f).check()
            .way({ { Banks, "This is Sergeant Banks, with a message for nobody in particular. The zoo was a disappointment. I am now on my way to the cathedral." },
                   { Banks, "I may stop for a pretzel. I may not. It depends on the mustard." } });
        m.talk(Tull, "church.sea", "Get Ambrose out of there")
            .says({ { Tull, "Good evening. Or is it? It is {now}. I was lighting one for the lightship." },
                    { You, "The police are coming. They have got a warrant." },
                    { Tull, "Oh dear. Should I not wait for them? It seems rude." },
                    { You, "Can you wait for them somewhere else?" },
                    { Tull, "Well, I have always wanted to see the picture that my mother used to talk about. It is in the museum. And nobody ever looks at the visitors in a museum." } });
        m.go("stop.uptown", "Take the bus uptown, to the museum").by(Travel::Bus, "stop.madison").check()
            .way({ { Tull, "It is Ambrose. I am on the bus in front of yours. I have been given a seat. I have been given four." } });
        m.go("museum.door", "Meet him on the steps of the museum")
            .says({ { Tull, "They have a very good clock over the cloakroom. Somebody here loves it." },
                    { You, "Go in, and look like a man who paints on Sundays." } });
        all.push_back(m);
    }
    {
        StoryMission m;
        m.key = "letters"; m.title = "Not at the Frame"; m.chapter = 3; m.need = "famous";
        m.giver = Tull; m.place = "museum.hall"; m.reward = 75; m.hour0 = 9; m.hour1 = 21;
        m.brief = "Miss Voss, last ticket clerk of Cooper Gate, wrote: look at the picture, not at the frame. Ambrose thinks that he knows which picture.";
        m.known = { { You, "The charter had a second copy, with the seal on it. It was at the ferry in 1881. Hedda's grandfather gave it to Edith Tull, who said that it would be 'with D'." } };
        m.talk(Tull, "museum.hall", "Find Ambrose in the great hall")
            .says({ { Tull, "It is {now}, and I have been round twice. There is a statue here with no arms, and I felt better about my knee." },
                    { You, "Which one did she talk about?" },
                    { Tull, "The one with the ferry in it. 'Late as usual,' she would say. I always thought that she meant the boat." } });
        m.go("museum.sea", "Look at the sea pictures")
            .says({ { You, "'Harbour, evening, the ferry late.' The boat, the lamps, the ferry house. There is somebody in the window. He is holding something up." } });
        m.add(StoryAct::Photo, "museum.sea", "Photograph the window of the ferry house in the picture").wide(9).check().shows("ph.painting").gives("painting")
            .says({ { You, "A sheet of paper, with a red spot at the bottom. That is a seal. The charter that they cut out of the reports was only a copy of this." } });
        m.talk(Hedda, "ferry", "Ask the captain about the man in the window").check()
            .says({ { Hedda, "That is my grandfather. Look how cheerful he is. He had it coming." },
                    { You, "What is he holding?" },
                    { Hedda, "The city's paper. He was a witness. He kept it in the flour, until the sweeper from Cooper Gate came and said that the flour was the first place anybody would look." },
                    { You, "Edith Tull. Where did she put it?" },
                    { Hedda, "'With D,' she said. 'He is always empty.' We have wondered about D for sixty years. We think that he was a sailor." } });
        all.push_back(m);
    }
}

// ========================= it was damp: nobody is looking at anything =========================
void held(std::vector<StoryMission>& all) {
    {
        StoryMission m;
        m.key = "damp"; m.title = "Nothing to Report"; m.chapter = 3; m.need = "front.page hold";
        m.giver = Crake; m.place = "plaza.pool"; m.reward = 80; m.hour0 = 17; m.hour1 = 1;
        m.brief = "Everett Crake enjoyed the piece about the damp so much that he would like to thank you for it, over dinner, under Thorne Plaza.";
        m.known = { { You, "Crake believes that the Lantern has lost interest. He has stopped having us followed, and started being careless with his paper." } };
        m.talk(Crake, "plaza.pool", "Let Mr Crake thank you")
            .says({ { Crake, "Damp! I laughed out loud. Then I thanked my cook, because I was in the kitchen at the time. How very sensible of you all." },
                    { You, "It is a wet city." },
                    { Crake, "It is, it is. And soon a much drier one. You kept my card, I believe. How wise.", "card.kept" },
                    { Crake, "It is, it is. I heard that you tore up my card. Please have another. I have them made in hundreds.", "card.torn" },
                    { Crake, "I must run. I have a thing to look at with my surveyors. Do have the fish. It is mine; the restaurant, I mean. So, I suppose, is the fish." } });
        m.add(StoryAct::Follow, "corner.eighth.n", "Follow Mr Crake's car, not too near", Crake).start("plaza.door").drive().check()
            .way({ { Peel, "Peel. You are doing what? In whose car? Do not answer. If I do not know, then I do not have to insure it." },
                   { You, "He stops for every light. He even waves people across." } })
            .says({ { You, "He has got out by a hoarding, with a rolled-up plan as long as he is. He is thanking the men for digging." } });
        m.add(StoryAct::Listen, "corner.eighth.n", "Hear what he tells his surveyor", Crake).check()
            .way({ { Crake, "Thank you all for staying up. Is the old tunnel going to be in our way?" },
                   { Guest, "It's right where your tower wants its feet. We'd have to fill in the lot, station and all." },
                   { Crake, "By all means fill it in. Nobody has used it for ninety years. Nobody will so much as notice." },
                   { Guest, "There's a light on down there, Mr Crake." },
                   { Crake, "Is there? How charming. Then do turn it off." } });
        m.guest = "Surveyor"; m.guestLook = 30;
        m.talk(Peel, "lantern", "Bring that to Peel").check()
            .says({ { Peel, "A light. He knows that there is a light down there. He does not know what it is a light on." },
                    { You, "And when he finds out?" },
                    { Peel, "Then he has got seven. We have been quiet for three days, kid. It is making my teeth hurt. How long can we stay quiet?" },
                    { You, "Ambrose says: one more round." } });
        all.push_back(m);
    }
    {
        StoryMission m;
        m.key = "night.shift"; m.title = "Night Shift"; m.chapter = 3; m.need = "damp";
        m.giver = Tull; m.place = "cooper.hall"; m.reward = 75; m.hour0 = 20; m.hour1 = 5;
        m.brief = "Nobody knows Ambrose, so nobody stops him. He wants to show you the whole round once, in case of stairs.";
        m.known = { { You, "I have done the round. The whole city looks different when one goes through it being expected by clocks." } };
        m.talk(Tull, "cooper.hall", "Meet Ambrose in the ticket hall of Cooper Gate")
            .says({ { Tull, "It is {now}. You are very punctual. I thought that you might be. I have put it all down on a card, but the card does not have the stairs on it." },
                    { You, "Why are you showing me?" },
                    { Tull, "I am seventy-four, and there are forty-one steps at the market alone. It would be impolite to the clocks not to think of it." } });
        m.go("sub.church", "Take the first train south, to Cathedral").by(Travel::Train, "sub.green").check()
            .way({ { Jo, "This is a southbound local. Lost property tonight: one glove, one trombone, and the editor's patience." },
                   { Tull, "I always sit on the left here. One can see her go by. There. Good night, old girl." } });
        m.carry("terminal.clock", "a can of clock oil, very full", "Bring the oil to the terminal clock, and do not run").check()
            .way({ { Tull, "It is only a drop that she needs. But she likes to see that there is plenty." } })
            .says({ { Tull, "There. One drop on the left. She is sixty this year, and she has never been late when it was up to her." } });
        m.add(StoryAct::Wait, "market.gallery", "Be on the market gallery before the fish comes in").hours(3, 5).check()
            .way({ { Tull, "They come at half past three to stop this one. If one is here at three with a broom, they go away again. Nobody argues with a broom." } })
            .says({ { Grey, "Oh. Morning. Is this... are you the cleaner?" }, { You, "Mind the wet floor." }, { Grey, "Right. Right. Sorry." },
                    { Tull, "That was very well done. I have only got one more thing to show you, and it is a cat." } });
        all.push_back(m);
    }
    {
        StoryMission m;
        m.key = "cat"; m.title = "Sixty Saints and One Cat"; m.chapter = 3; m.need = "night.shift";
        m.giver = Tull; m.place = "church.notices"; m.reward = 70;
        m.brief = "The keepers used to leave each other notes in St Aldric's, behind a carved cat. Ambrose can no longer bend down that far.";
        m.known = { { You, "The keepers' letter box is a wooden cat. The last note in it is from Edith Tull. The page with the seal is 'with D, who is always empty'." } };
        m.talk(Tull, "church.notices", "Meet Ambrose by the notices")
            .says({ { Tull, "It is {now}. The canon does not mind us, as long as we do not sing." },
                    { Tull, "There are sixty saints in the choir, and one cat. The carver had been promised lunch, and did not get it. We left each other notes behind her." },
                    { You, "And nobody has looked since?" },
                    { Tull, "I could not reach it when I was small, and now I cannot reach it again. In the middle, I must have been busy." } });
        m.find("church.choir", "the carved cat", "Find the cat among the choir stalls", 5.0f).like(StoryThing::Cat).check().shows("catnote").gives("catnote")
            .says({ { You, "Saint, saint, saint with a wheel, saint with a fish, cat. She looks as if she had just been asked to move." },
                    { You, "There is something behind her. It is folded very small." } });
        m.talk(Tull, "church.notices", "Show it to Ambrose").check()
            .says({ { Tull, "That is her hand. She made her A's like that. A is for me, you see." },
                    { You, "Who is D?" },
                    { Tull, "I have no idea. She did not know many people. She knew a great many places." },
                    { You, "The page is with D. Then there is a real one, with a seal, and not just the one that was cut out of a book." },
                    { Tull, "Oh, yes. She always said: a copy is what one shows to people. It is {now}. Forgive me. I need to sit down for a minute." } });
        m.go("church.sea", "Light a candle for Edith Tull")
            .says({ { You, "For Edith. Who came down every night." } });
        all.push_back(m);
    }
}
}

void storyChapter3(std::vector<StoryMission>& all) {
    printed(all);
    held(all);
    // ------------------------------------------------------------- the third line
    {
        StoryMission m;
        m.key = "third.line"; m.title = "A Rumour of a Third"; m.chapter = 3; m.need = "letters|cat";
        m.giver = Peel; m.place = "lantern"; m.reward = 85;
        m.brief = "In the lobby of Thorne Plaza stands a model of what Crake means to build. Peel wants a picture before somebody puts a cloth over it.";
        m.known = { { You, "Harbeck's money dug a third line, four hundred metres of it, from Cooper Gate. Crake's tower would stand right on top. If the station goes, the last clock goes with it." } };
        m.talk(Peel, "lantern", "See what Peel wants")
            .says({ { Peel, "He has had a model made. Men who have a model made cannot help showing it to people. Lobby of Thorne Plaza. Ask nicely, then do it anyway." },
                    { Peel, "And be quick. Since we printed, he has two men on every door.", "print" },
                    { Peel, "And be dull. As far as he knows we are the paper of the damp.", "hold" } });
        m.add(StoryAct::Photo, "plaza.model", "Photograph the model in the lobby of Thorne Plaza").wide(9).check().gives("office")
            .says({ { You, "Here is the river, here is the avenue. No market. No ferry house. And where Peel's desk ought to be there is a tower, and a very small tree." },
                    { Guest, "Excuse me! No photographs! Mr Crake is most particular!" } });
        m.guest = "Lobby guard"; m.guestLook = 32;
        m.add(StoryAct::Escape, "plaza.model", "Get away from the lobby guard", Guest).check()
            .way({ { Guest, "Stop, please! I have to ask you to stop! Thank you!" },
                   { You, "They have even been taught to say thank you." } });
        m.go("library.maps", "Look for the tunnel in the map room of the library").check().shows("tunnelmap").gives("thirdline")
            .says({ { You, "Harbeck Improvement Company, sheet seven of seven. So it was true: there is a third line. It goes from Cooper Gate to nowhere at all." },
                    { You, "'To follow.' He really meant to build it." } });
        m.talk(Jo, "mouth.uptown", "Tell Jo that there is a third line").check()
            .says({ { Jo, "Attention please. Say that again, slowly, for passengers at the back." },
                    { You, "Four hundred metres. Tiled. It starts behind the wall at the south end of Cooper Gate." },
                    { Jo, "I have been driving past a railway for eleven years. We apologise for any inconvenience. To me." },
                    { Jo, "If he fills that in, I will take it personally. This is not a recorded announcement." } });
        all.push_back(m);
    }
    // ------------------------------------------------------------- the librarian
    {
        StoryMission m;
        m.key = "librarian"; m.title = "Eleven Buckets"; m.chapter = 3; m.need = "third.line";
        m.giver = Nunn; m.place = "library.returns"; m.reward = 60; m.hour0 = 9; m.hour1 = 22;
        m.brief = "Paper tape on a cut page, a set of keys that a library was asked to look after. Percival Nunn has asked whether you have a moment.";
        m.known = { { You, "Nunn sold the wording of the charter, and lent the keys, for a roof that was never mended." },
                    { You, "I told him that it could be put right. He asked: by whom? Then he put his coat on.", "nunn.kind" },
                    { You, "I told him what I thought of it. He agreed with every word, and thanked me, which was worse.", "nunn.cold" } };
        m.talk(Nunn, "library.returns", "Hear what Mr Nunn has to say").gives("nunn")
            .says({ { Nunn, "Would you say that a man who mends the edge of a cut page is a careful man? Or only a man with a bad conscience and some tape?" },
                    { You, "It was you." },
                    { Nunn, "Do you know that there were eleven buckets in the reading room that winter? Do you know what water does to an atlas?" },
                    { Nunn, "He asked what the page said. He asked so politely. And then he asked whether he might borrow some old keys, to have them restored. Why did I not ask him what for?" },
                    { You, "Did he mend the roof?" },
                    { Nunn, "Is it raining on you?" }, { You, "A little." }, { Nunn, "Well, then." } })
            .asks({ { "You can still put it right.", "nunn.kind", { { Nunn, "Can one? Is that a thing that people do, at my age?" }, { Nunn, "Would you wait while I find my coat?" } } },
                    { "Ambrose trusted this place.", "nunn.cold", { { Nunn, "He did, did he not? And is that not exactly the word for it?" }, { Nunn, "Would you leave me alone with that for a while?" } } } });
        m.find("library.maps", "the page from volume ninety-three", "Find the cut page, near the globe, where he hid it", 5.0f).check().shows("nunn.letter")
            .says({ { You, "Folded into the drawer under the globe, in tissue paper, with a note. He has looked after it better than after himself." },
                    { You, "'Witnessed by a ferryman, a florist and a sweeper. The original, sealed, is in the sweeper's keeping.'" } });
        m.talk(Rosa, "market.flowers", "Ask Rosa who the florist was").check()
            .says({ { Rosa, "A florist, in 1881? In this market? My darling, that is my great-grandmother, and she never signed a thing in her life that she did not read twice." },
                    { You, "The sweeper hid it. 'With D, who is always empty.'" },
                    { Rosa, "With D?" }, { Rosa, "Ha! Ha ha! Sixty years I have been walking past him! Come to the cellar. No, not now, there are people. Come when the stalls are shut." } });
        all.push_back(m);
    }
    // ------------------------------------------------------------- the barrel
    {
        StoryMission m;
        m.key = "six.tuns"; m.title = "D Is Always Empty"; m.chapter = 3; m.need = "librarian";
        m.giver = Rosa; m.place = "market.soup"; m.reward = 90; m.hour0 = 19; m.hour1 = 4;
        m.brief = "There are six great barrels in the cellar of Tannery Market, A to F. When the stalls are shut Rosa will wait at the Upstairs Kitchen.";
        m.known = { { You, "The Hour Charter was in barrel D, under a false bottom, dry as a biscuit. Seal, three signatures, and a crumb of rye." } };
        m.talk(Rosa, "market.soup", "Meet Rosa when the stalls are shut")
            .says({ { Rosa, "Eat something. Nobody ever found anything on an empty stomach." },
                    { Rosa, "Six barrels down there. A, B, C, E, F: vinegar, cider, vinegar, wine that became vinegar, and one that we do not discuss. And D. D is always empty. Every child in this market has asked why." },
                    { You, "What did they tell you?" },
                    { Rosa, "That he leaks. But nobody ever saw him wet." } });
        m.buy(15, 0, "shop.hardware", "a hammer", "Buy a hammer: the bottom of a barrel does not open for a smile").pays(30).check()
            .way({ { Rosa, "A good one! With a handle! My cousin has a hammer, but it is really more of a spoon." } });
        m.find("market.tuns", "barrel D", "Find barrel D in the cellar", 4.0f).like(StoryThing::Barrel).check().shows("charter").gives("tun")
            .says({ { You, "Tap. Tap. Tock. That is not the bottom." }, { You, "Oilcloth, and string, and inside it: paper, with a seal as big as a biscuit." },
                    { Rosa, "Read it to me. No. Read me the names." }, { You, "Lindqvist, ferryman. Delmar, florist. Tull, sweeper." },
                    { Rosa, "I have got something in my eye. It is the vinegar. Do not write that down." } });
        m.carry("lantern", "the Hour Charter, 1881", "Carry the charter to the Lantern. It is older than the street").within(1.8f).check()
            .way({ { Peel, "Peel. Is it true? No, do not wave it about. Is it dry? Walk. I have never said that to anybody in my life. Walk." } })
            .says({ { Peel, "'For a city that cannot tell the time has no business with my land.' I would give ten years off my life to have written that. They would be your ten years, but still." },
                    { Nunn, "Is it not beautiful? And would you mind if I only looked at it? From here?", "nunn.kind" },
                    { Peel, "Your librarian has sent a note over. It says: 'I should like to help, and I do not expect to be asked.' Four words too long. It is not bad, though.", "nunn.cold" },
                    { Peel, "It goes into my safe. And now, kid, I will tell you what is wrong. It is too quiet. Go home. Sleep in your shoes." } });
        all.push_back(m);
    }
}

} // namespace pm
