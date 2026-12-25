// PsycheWordsPlayer.cpp - to him: about his elbows, his staring, what he did last week.
#include "PsycheWords.h"

namespace pm {
using W = PsyWhat;
using A = PsyAct;
using K = PsyKind;
using namespace psywho;

const std::vector<PsySheet>& psySheetsPlayer() {
    static const std::vector<PsySheet> s = {
    // ---- a shove ----
    { psyOn(W::Bump), A::Scold, 0, any, { "Hey! Watch it!", "Excuse me?!", "Mind where you're going!", "Do you see me? I'm standing here!", "What's the rush?", "Eyes front, friend!" } },
    { psyOn(W::Bump), A::Scold, 0, rough, { "Do that again. I dare you.", "Are you blind or just stupid?", "Walk much?", "The pavement's that wide! THAT wide!", "Learn to steer!" } },
    { psyOn(W::Bump), A::Scold, 0, bit(K::Rusher), { "I'm in a hurry too, but I look!", "That's four seconds you owe me!" } },
    { psyOn(W::Bump), A::Scold, 0, bit(K::Busybody), { "There are rules for pavements, young man. Keep right!", "I saw that. We all saw that. Didn't we?" } },
    { psyOn(W::Bump), A::Scold, 0, bit(K::Peacock), { "The coat! Do you know what this coat is?", "You creased me!" } },
    { psyOn(W::Bump), A::Scold, 0, bit(K::Grump), { "Go on, knock me over, save me the stairs.", "No manners. None. Not one of you." } },
    { psyOn(W::Bump), A::Scold, 0, bit(K::Patriot), { "Not from here, are you? We say sorry here!", "Forty years I've walked this street without that!" } },
    { psyOn(W::Bump, W::Stare, W::Block), A::Scold, 1, any, { "Hm!", "Honestly.", "Some people.", "Not even a sorry.", "I'm waiting.", "Well?" } },
    { psyOn(W::Bump, W::Stare, W::Block), A::Scold, 1, rough, { "Yeah, keep walking.", "That's right. Walk.", "Idiot." } },
    { psyOn(W::Bump), A::Forgive, 0, any, { "No harm done.", "It's all right.", "My fault, probably.", "Don't worry about it.", "Oops. Both of us.", "Happens." } },
    { psyOn(W::Bump), A::Forgive, 0, soft, { "Oh! Sorry! I'm always in the way.", "No, no, I was dreaming.", "Are you all right? That was my elbow.", "Sorry. Sorry! Sorry." } },
    { psyOn(W::Bump), A::Forgive, 0, bit(K::Samaritan, K::MotherHen), { "Are you hurt? No? Then nothing's happened.", "Slow down, dear. It'll still be there." } },
    { psyOn(W::Bump), A::Forgive, 0, bit(K::Philosopher), { "Two bodies in motion. It had to happen to somebody.", "We've met, then. In a manner of speaking." } },
    { psyOn(W::Bump), A::Forgive, 0, bit(K::Lonely), { "It's all right. Nobody's touched my arm since March.", "Don't apologise. Stay a minute, if you like." } },
    { psyOn(W::Bump), A::Forgive, 0, kids, { "Ow. It's okay.", "You're really big." } },
    { psyOn(W::Bump), A::Avoid, 0, any, { "Please, just go.", "I don't want any trouble.", "Leave me alone.", "I'm going, I'm going." } },
    { psyOn(W::Bump), A::Joke, 0, any, { "Buy me dinner first.", "I didn't know we were dancing.", "And who has the right of way? Exactly.", "Was that a hug? I'll count it as a hug." } },
    { psyOn(W::Bump), A::Joke, 0, bit(K::Joker), { "Same time tomorrow? I'll bring padding.", "You've got lovely shoulders. Both of them, I've met both.", "Honk next time!" } },
    { psyOn(W::Bump), A::Joke, 0, bit(K::Prankster), { "Do it again! I'll get a run-up!", "Boing!" } },
    { psyOn(W::Bump), A::Fret, 0, any, { "Look at my sleeve.", "That'll never come out.", "Is it torn? Is there a tear?", "Where's my earring? No. Here. Good." } },
    { psyOn(W::Bump), A::Fret, 0, bit(K::Hypochondriac), { "That's the shoulder with the thing.", "It'll be blue by tonight. It'll be green by Friday." } },
    { psyOn(W::Bump), A::Fret, 0, bit(K::Miser), { "Wallet. Wallet... here. Good.", "Count it. Always count it." } },
    { psyOn(W::Bump, W::Insulted), A::Resist, 0, any, { "You want to do something about it?", "Come here and say that!", "You push me, I push you!", "Go on, one more. One more!" } },
    { psyOn(W::Bump, W::Insulted), A::Resist, 0, bit(K::Brawler), { "Finally! Come on, then!", "I was having such a boring day!", "Take your hands out of your pockets. I want this to be fair." } },
    { psyOn(W::Bump, W::Insulted), A::Resist, 1, any, { "That's what I thought.", "Next time you go round me.", "You're lucky I'm working." } },
    // ---- he runs past, stares, stands in the way ----
    { psyOn(W::Rush), A::Shout, 0, any, { "Walk! This isn't a race!", "Where's the fire?", "You'll knock somebody over!", "Slow down, for heaven's sake!" } },
    { psyOn(W::Rush), A::Joke, 0, any, { "It's gone, that bus!", "Run, run! She won't wait!", "What did you steal?", "Third place! Not bad!" } },
    { psyOn(W::Rush), A::Joke, 0, bit(K::Prankster), { "I'm faster! I'm way faster!", "Tag! You're it!" } },
    { psyOn(W::Stare), A::Ask, 0, any, { "Can I help you?", "Do we know each other?", "Have I got something on my face?", "Are you lost?", "Yes?", "Is there something you want?" } },
    { psyOn(W::Stare), A::Ask, 0, bit(K::Lonely), { "Oh, hello! Do sit down. Well, stand, then.", "You have a kind face. Has anybody told you?" } },
    { psyOn(W::Stare), A::Ask, 0, bit(K::Hustler), { "You look like a man who needs a watch.", "Buying or selling?" } },
    { psyOn(W::Stare), A::Ask, 0, bit(K::Gossip), { "You're the one who's moved in over the bakery, aren't you?", "Don't tell me. I never forget a face. Don't tell me." } },
    { psyOn(W::Stare), A::Avoid, 0, any, { "Why's he looking at me?", "Don't look back. Just go.", "I don't like this one.", "Is it my hat?" } },
    { psyOn(W::Stare), A::Scold, 0, any, { "What are you looking at?", "Take a picture, it lasts longer.", "Didn't anybody teach you not to stare?", "Are you done?" } },
    { psyOn(W::Stare), A::Admire, 0, any, { "I know. I turn heads.", "Left side's better. There.", "Go on, look. It's free today." } },
    { psyOn(W::Stare), A::Admire, 0, bit(K::Peacock), { "It's the collar, isn't it? Everybody says so.", "You have taste. I can tell by what you're looking at." } },
    { psyOn(W::Stare), A::Admire, 1, any, { "Have a lovely day. I will.", "You're welcome." } },
    { psyOn(W::Block), A::Scold, 0, any, { "Do you mind? People walk here.", "Could you stand somewhere else?", "You make a better door than a window.", "Left or right? Choose one!", "Move, please!" } },
    { psyOn(W::Block), A::Scold, 0, bit(K::Rusher), { "Today! Please! Today!", "I have a train, a meeting and no patience!" } },
    { psyOn(W::Block), A::Forgive, 0, any, { "Sorry, may I?", "After you. No, after you.", "I'll go round. No trouble.", "Shall we dance, or may I pass?" } },
    { psyOn(W::Block), A::Joke, 0, any, { "Is this the queue? What's it for?", "Password?", "Do I have to pay a toll?" } },
    // ---- a known face ----
    { psyOn(W::Famous), A::Admire, 0, any, { "It's you! From the news!", "I've seen you on television!", "My sister won't believe this!", "Are you who I think you are?", "Can I shake your hand?" } },
    { psyOn(W::Famous), A::Admire, 0, bit(K::StarGazer), { "It's him! It's HIM! Oh, I'm going to faint!", "I said it! I said it from the walk!", "Sign my sleeve! Sign my arm! Sign anything!" } },
    { psyOn(W::Famous), A::Admire, 1, any, { "He looked at me!", "Shorter than I thought.", "Such a normal person, really." } },
    { psyOn(W::Famous), A::Film, 0, any, { "Just one. Just one picture. Don't move.", "He's right behind me. Look. Right behind me." } },
    { psyOn(W::Famous), A::Stare, 0, any, { "Isn't that...?", "No. It can't be. Is it?", "That's him from the papers.", "Don't stare. All right, stare a bit." } },
    // ---- good turns, and hellos ----
    { psyOn(W::Helped), A::Thank, 0, any, { "Thank you. Really. Thank you.", "You're the first who stopped.", "I won't forget that.", "There are still people like you, then.", "God bless you!" } },
    { psyOn(W::Helped), A::Thank, 0, rough, { "Well. Thanks. Don't make a thing of it.", "Didn't expect that. Not from anybody.", "I owe you one. I pay those." } },
    { psyOn(W::Paid), A::Thank, 0, any, { "That's too much! No? Well, thank you!", "You're a gentleman.", "That's dinner, that is. Thank you.", "For me? What for?" } },
    { psyOn(W::Paid), A::Thank, 0, bit(K::Hustler, K::Miser), { "A pleasure. A real pleasure. Any time.", "Is it real? It's real. Bless you." } },
    { psyOn(W::Helped, W::Paid), A::Thank, 1, any, { "Take care of yourself!", "Have a good one!", "If you ever need anything: I'm always on this corner.", "I'll tell everybody!" } },
    { psyOn(W::Helped, W::Paid), A::Joke, 0, any, { "Are you ill? People don't do that here.", "I'm telling my husband I found you.", "What's the catch? There's a catch." } },
    { psyOn(W::Greeted), A::Greet, 0, any, { "Good day!", "Morning! Or whatever it is.", "Hello there.", "And to you!", "How are you?", "Hi!" } },
    { psyOn(W::Greeted), A::Greet, 0, soft, { "Oh! Hello.", "Hello. Yes. Hello." } },
    { psyOn(W::Greeted), A::Greet, 0, bit(K::Charmer), { "Well, hello! The street just got better.", "At your service, whatever the service is." } },
    { psyOn(W::Greeted), A::Greet, 0, bit(K::Patriot), { "Welcome to the best street in the best city!", "Hello, neighbour!" } },
    { psyOn(W::Greeted), A::Greet, 0, kids, { "Hi, mister!", "Hello! Guess how old I am!" } },
    { psyOn(W::Greeted), A::Greet, 1, any, { "There he is! Good to see you!", "Hey! I was telling my wife about you!", "I haven't forgotten the other day!", "You! You're all right, you know that?", "Good to see a friendly face!", "If it isn't my favourite stranger!" } },
    { psyOn(W::Greeted), A::Greet, 1, kids, { "It's him! It's the nice one!", "Hello again, mister!" } },
    { psyOn(W::Greeted), A::Greet, 1, rough, { "You again. Good. I mean it, good.", "Hey. You ever need a hand, you say so." } },
    { psyOn(W::Greeted), A::Snub, 0, any, { "Hmpf.", "Not today.", "I'm busy.", "Oh, look, a cloud." } },
    { psyOn(W::Insulted), A::Avoid, 0, any, { "That's him. That's the one.", "Don't let him see us.", "Not him again. Cross over.", "I know that face. I wish I didn't.", "Please don't let him recognise me." } },
    { psyOn(W::Insulted), A::Avoid, 0, kids, { "That's the bad man!", "Don't look, he'll see!" } },
    { psyOn(W::Insulted), A::Snub, 0, any, { "I've got nothing to say to you.", "I remember you.", "Oh. You.", "Some faces you don't forget." } },
    { psyOn(W::Insulted), A::Scold, 0, any, { "You! I remember you!", "You've got a nerve, showing your face here!", "I know what you did. Everybody here knows!", "Back again? Nobody asked you back!" } },
    { psyOn(W::Insulted), A::Scold, 0, bit(K::Gossip), { "It's him! The one I told you all about!", "I've told the whole street about you. Twice!" } },
    { psyOn(W::Insulted), A::Scold, 1, any, { "We don't want you round here.", "Go on. Everybody's looking.", "I'm not finished with you.", "Think about it tonight, when you can't sleep." } },
    { psyOn(W::Helped), A::Tell, 0, any, { "See him? He helped me, the other day. Just like that.", "That one there. Good man. Take my word.", "He didn't have to stop. He stopped." } },
    { psyOn(W::Threat), A::Tell, 0, any, { "See that one? Stay away from him.", "That's him. The one I told you about.", "He's trouble. Don't look now. DON'T look.", "I've seen what he's like." } },
    { psyOn(W::Threat), A::Tell, 0, bit(K::Gossip), { "Prison, I heard. Twice! Or it was his brother.", "They say he's got a cellar. I'm not saying what for." } },
    };
    return s;
}

} // namespace pm
