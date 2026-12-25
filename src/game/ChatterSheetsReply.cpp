// ChatterSheetsReply.cpp - what people answer when the player speaks to them: a good
// day, a kind word, a rude one, and what goes round about directions. The way itself
// is put together in ChatterWay.cpp. See ChatterWords.h.
#include "ChatterWords.h"

namespace pm {
using namespace chatwho;

const std::vector<ChatSheet>& chatSheetsReply() {
    static const std::vector<ChatSheet> all = {
        // ================================ good day ================================
        { ChatOn::Hello, any, {}, {
            "Hello yourself. Lovely to be asked.",
            "Good to see a friendly face. I was starting to collect the other kind.",
            "Hi! Do I know you? No? Well, now I do.",
            "Oh! Hello. You made me jump, but nicely.",
            "And a good one to you.",
            "Hey there. Mind the puddle.",
            "Well, hello. You are the first today.",
            "Hello! Not from here, are you? It shows. Keep it.",
            "I am fine, thank you. Nobody ever waits for that part." } },
        { ChatOn::Hello, office, {}, {
            "Hello. Sorry, I say per my last message to everybody by now. Hello.",
            "Hi. If this is a survey, I am very satisfied." } },
        { ChatOn::Hello, tourist, {}, {
            "Oh, hello! See, Harold, they do speak!",
            "Hello! We are from far away! Is it that obvious?" } },
        { ChatOn::Hello, oldLady, {}, {
            "Good day, dear. You are too thin. Good day.",
            "Hello! My nephew has a coat like that. It does not suit him either." } },
        { ChatOn::Hello, oldMan, {}, {
            "Hello, hello. Pull up a kerb.",
            "Afternoon. Or morning. I have stopped keeping the score." } },
        { ChatOn::Hello, student, {}, { "Oh, hey. You are not my landlord. Great. Hey." } },
        { ChatOn::Hello, builder, {}, {
            "All right? Mind that cable.",
            "Morning, chief. Whatever time it is, it is morning." } },
        { ChatOn::Hello, nurse, {}, { "Hello. You look well. I only say that when it is true." } },
        { ChatOn::Hello, hustler, {}, {
            "My friend! My old friend! What was the name?",
            "Hello is free. Everything after that we can discuss." } },
        { ChatOn::Hello, cabby, {}, { "How are you doing? Do not answer, I hear it all day. But how are you?" } },
        { ChatOn::Hello, parent, {}, { "Hello! An adult! Say something with long words in it!" } },
        { ChatOn::Hello, artist, {}, { "Hello. You have an interesting left side." } },
        { ChatOn::Hello, waiter, {}, { "Good day, and welcome to. Sorry. Habit. Hello." } },
        { ChatOn::Hello, courier, {}, { "Hi, bye, nice talking to you!" } },
        { ChatOn::Hello, doorman, {}, { "Good day to you. I would lift the cap, but it is pinned." } },
        { ChatOn::HelloSour, any, {}, {
            "Yeah. Hi.",
            "What do you want?",
            "I am not buying, I am not signing, and I am not stopping.",
            "Do we have to?",
            "Hello. That is all you get.",
            "Is there something behind this, or is it just hello?",
            "It was a good day. We shall see.",
            "Mm.",
            "If you want money, get in line behind the phone company." } },
        { ChatOn::HelloSour, office, {}, { "Send me a message. I will not read it, but send it." } },
        { ChatOn::HelloSour, old, {}, { "I do not hear so well. I choose not to." } },
        { ChatOn::HelloSour, rough, {}, { "You lost, or lonely? I cannot help with either." } },
        { ChatOn::HelloSour, artist, {}, { "I am thinking. You are standing in it." } },
        { ChatOn::HelloSour, doorman, {}, { "Good day. That was the whole of it." } },

        // ================================ a kind word ================================
        { ChatOn::Praise, any, {}, {
            "Oh, stop. No, go on.",
            "This? It is ancient. Thank you!",
            "You have made my whole week, and it was a poor one.",
            "Really? I nearly wore the other one.",
            "I am going to walk past more windows now.",
            "Are you not sweet? What do you want? Nothing? Well!",
            "Can I have that in writing?",
            "Say it again, slowly, and in the direction of my husband.",
            "Thank you. I will be unbearable until Sunday." } },
        { ChatOn::Praise, office, {}, { "That is better feedback than I have had in eleven years." } },
        { ChatOn::Praise, tourist, {}, { "Did you hear that, Harold? And you wanted to go to the lake!" } },
        { ChatOn::Praise, oldLady, {}, {
            "Flatterer. I shall tell everybody at the bingo.",
            "At my age, dear, one takes it with both hands." } },
        { ChatOn::Praise, oldMan, {}, { "Careful, I may ask you to come and say that to my mirror." } },
        { ChatOn::Praise, student, {}, { "Wow. Okay. I slept in this." } },
        { ChatOn::Praise, builder, {}, { "Get away. Hey, Tony! Did you hear? I have got nice eyes!" } },
        { ChatOn::Praise, nurse, {}, { "I have had this on for fourteen hours, and you are a saint." } },
        { ChatOn::Praise, hustler, {}, { "You have taste. A person with taste needs a watch." } },
        { ChatOn::Praise, cabby, {}, { "Now that is a tip." } },
        { ChatOn::Praise, parent, {}, { "It is jam. But thank you. It is mostly jam." } },
        { ChatOn::Praise, artist, {}, { "Finally, a critic I can live with." } },
        { ChatOn::Praise, waiter, {}, { "For that you get bread. I have some in my pocket." } },
        { ChatOn::Praise, courier, {}, { "I will take that with me. No signature needed." } },
        { ChatOn::Praise, doorman, {}, { "It is the buttons. It is always the buttons." } },
        { ChatOn::PraiseSour, any, {}, {
            "Sure. And what does it cost me?",
            "Try that on somebody who has slept.",
            "I heard that one before, from somebody better at it.",
            "Uh-huh. Hands where I can see them.",
            "My mirror says different, and I trust the mirror.",
            "Do you say that to everybody in this queue?" } },
        { ChatOn::PraiseSour, oldLady, {}, { "The last man who told me that sold me a carpet." } },
        { ChatOn::PraiseSour, rough, {}, { "I am working. Go and be nice to a tree." } },

        // ================================ a rude one ================================
        { ChatOn::Insult, any, {}, {
            "Excuse me? My mother is alive and could hear that.",
            "Wow. Did you practise that?",
            "And you kiss somebody with that mouth? Poor somebody.",
            "I have had worse from parking meters.",
            "That is it? I came all this way for that?",
            "You must be fun at funerals.",
            "I hope your umbrella turns inside out.",
            "I would answer, but I was brought up.",
            "Somebody needs a sandwich and a nap." } },
        { ChatOn::Insult, office, {}, { "I will be raising that. With somebody. I will be raising it." } },
        { ChatOn::Insult, tourist, {}, { "Harold! Write it down! That was a real one!" } },
        { ChatOn::Insult, oldLady, {}, {
            "I have been insulted by three mayors, dear. You are not even close.",
            "May all your soups have hair in them." } },
        { ChatOn::Insult, oldMan, {}, { "In my day that took wit. You people just open the mouth." } },
        { ChatOn::Insult, student, {}, { "That is what my tutor said, but with footnotes." } },
        { ChatOn::Insult, builder, {}, { "Say it louder, the drill was on. No? Thought so." } },
        { ChatOn::Insult, nurse, {}, { "I get that from people coming out of anaesthetic. What is your excuse?" } },
        { ChatOn::Insult, hustler, {}, { "Sticks and stones. I have both, by the way. Four dollars." } },
        { ChatOn::Insult, cabby, {}, { "You call that an insult? I crossed the bridge at five. Come on. Again." } },
        { ChatOn::Insult, parent, {}, { "One. Two. Do not make me get to three." } },
        { ChatOn::Insult, artist, {}, { "The Lantern said that about me in one word less." } },
        { ChatOn::Insult, waiter, {}, { "Of course. And would you like something to go with that?" } },
        { ChatOn::Insult, courier, {}, { "Return to sender, pal." } },
        { ChatOn::Insult, doorman, {}, { "I shall forget you said that. I shall not forget your face." } },
        { ChatOn::InsultHard, any, {}, {
            "Right. That is twice. There will not be a third.",
            "I am walking away now, and that makes me the better one of us.",
            "What is wrong with you? No, do not tell me. I have a train.",
            "Somebody should ring somebody about you.",
            "Get lost. I mean it kindly, but get lost." } },
        { ChatOn::InsultHard, rough, {}, {
            "Take one step back. That was free advice.",
            "You want to say that a third time with your own teeth?" } },
        { ChatOn::InsultHard, oldLady, {}, { "I have a hatpin and nothing to lose." } },
        { ChatOn::Enough, any, {}, {
            "I have to go now. I have just decided that.",
            "Nice talking to you. Mostly. Goodbye.",
            "This is the longest talk I have had since my wedding.",
            "All right, my ice cream has a limit, and so do I.",
            "You are good company, but I am late for everything." } },
        { ChatOn::Bye, any, {}, {
            "So long. Mind how you go.",
            "See you around. It is a small town, once you know it.",
            "Take care. The third step of any stair is the bad one.",
            "Bye now. Eat something.",
            "Off you go, then. Be good, or be quick." } },
        { ChatOn::Bye, oldLady, {}, { "Goodbye, dear. Button up." } },
        { ChatOn::Bye, cabby, {}, { "Drive safe. Walk safe. Whatever it is that you do." } },
        { ChatOn::Bye, hustler, {}, { "Tell your friends. Do not tell them my name." } },

        // ================================ the way ================================
        { ChatOn::WayStart, any, {}, {
            "Easy. Listen.",
            "Let me think. Yes.",
            "I go by there every day. Here is what you do.",
            "Ah, now that I do know.",
            "It is not hard, only long.",
            "Everybody asks me that. I must have the face for it.",
            "Right. Are you listening? Here we go.",
            "Sure. You are nearly on it." } },
        { ChatOn::WayStart, office, {}, { "Two minutes, and I have one. So." } },
        { ChatOn::WayStart, oldLady, {}, {
            "Come here, dear, I will tell you, and you will nod.",
            "My late husband proposed on that corner. So I remember it." } },
        { ChatOn::WayStart, oldMan, {}, { "I walked there every day for forty years, when there was a hill." } },
        { ChatOn::WayStart, student, {}, { "Okay, so, I walk everywhere, because, money. Okay." } },
        { ChatOn::WayStart, builder, {}, { "We dug that street up twice. I could do it blind." } },
        { ChatOn::WayStart, hustler, {}, { "For you, no charge. This once." } },
        { ChatOn::WayStart, cabby, {}, { "On foot? On FOOT? All right. On foot." } },
        { ChatOn::WayStart, courier, {}, { "Four minutes for me. Eleven for you." } },
        { ChatOn::WayStart, doorman, {}, { "Certainly. If you would follow my glove." } },
        { ChatOn::WayStart, nurse, {}, { "I can do that one asleep. I often do." } },
        { ChatOn::WayStart, waiter, {}, { "May I recommend the following." } },
        { ChatOn::WayStart, artist, {}, { "I shall draw it for you. In the air. Watch the hand." } },
        { ChatOn::WayStart, parent, {}, { "I have pushed a pram there. With a flat wheel. So." } },
        { ChatOn::WayEnd, any, {}, {
            "You cannot miss it. People do, but you cannot.",
            "If you smell the river, you have gone too far. Or it is Tuesday.",
            "And do not let anybody tell you a shorter way.",
            "Got it? Say it back to me. No, go, go.",
            "If you get lost, ask somebody else. Not him.",
            "Tell them I sent you. They will not know who I am.",
            "Good luck, and look both ways.",
            "Twenty minutes, or thirty if you look at things." } },
        { ChatOn::WayEnd, cabby, {}, { "Or you could take a cab like a human being." } },
        { ChatOn::WayEnd, oldLady, {}, { "And button your coat, it is worse round the corner." } },
        { ChatOn::WayEnd, builder, {}, { "Mind the hole. There will be a hole. There always is." } },
        { ChatOn::WayEnd, hustler, {}, { "Now, a person with a long walk needs a hat." } },
        { ChatOn::WayEnd, nurse, {}, { "And drink some water when you are there. I mean it." } },
        { ChatOn::WayLost, any, {}, {
            "No idea. I have lived here for nine years. No idea.",
            "That one I do not know. I know where the pretzels are.",
            "You are asking the wrong person, and I am the only one who stopped.",
            "I could make something up, but you have a nice face." } },
        { ChatOn::WayLost, tourist, {}, {
            "We were about to ask you!",
            "One moment, I have a map. It is of another city.",
            "Harold knows. Harold? He does not know." } },
        { ChatOn::WayRiver, any, {}, {
            "That is across the river. You will not walk there. Take the ferry, or a cab.",
            "Wrong side of the water. The Kings Ferry goes over. It has not sunk yet.",
            "You would need a boat, a cab, or very good lungs. It is over the river." } },
        { ChatOn::WayHere, any, {}, {
            "You are standing at it.",
            "Turn round. There. That is it.",
            "Here! This! I love giving that answer." } },
        { ChatOn::WayJoke, any, {}, {
            "Hey! Hey, come back! I am kidding! It is the other way!",
            "Ha! No. Listen, no. I made that up. Start again, but the other way round.",
            "Your face! It is all wrong, what I said. The first turn goes the other way." } },
        { ChatOn::WayAlone, any, {}, {
            "Why would you walk away in the middle of my sentence?",
            "And then you turn. Hello? Fine. Get lost, then. You will.",
            "They ask, and then they go. They ask, and then they go." } } };
    return all;
}

} // namespace pm
