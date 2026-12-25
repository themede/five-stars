// People who live by the interest of others: three cards, a tin with a slot, a chess
// board in the sun, a case full of watches that all say ten past two.
#include "IncidentsStage.h"

namespace pm {
namespace {

// Find the lady. She is under his thumb until he is told that she is.
class ThreeCards : public IncidentPlay {
    enum { Plays, Bet, Watch, Choose_, Exposed, Fled };
    int  m_man = 0, m_shill = 0, m_look = 0, m_lady = 0, m_rounds = 0;
    bool m_won = false;
    float m_shuffle = 0;
    void set() override {
        put(T::CardBox, spot(0, 0, .5f), m_at.yaw());
        m_man = cast("Three-Card Benno", Man, spot(0, .85f), m_at.yawOut(), A::Counter);
        m_shill = cast("Lucky gentleman", Man, spot(-.9f, -.5f), m_at.yawIn(), A::Clap);
        m_look = cast("Lookout", Boy, spot(5.0f, -.4f), m_at.yaw(), A::Pockets);
    }
    void run() override {
        switch (stage()) {
        case Plays:
            if (near_(m_man, 13) && every(5)) {
                static const char* const spiel[] = { "Three little cards, ladies and gentlemen, one of them is a lady!", "Where is she? Is she shy? She is under your nose!", "The gentleman wins again! I am ruined! Who will ruin me further?", "Black you lose, red you lose, the lady you win!" };
                const int i = (int)(clock() / 5) % 4;
                bark(m_man, spiel[i], 4); if (i == 2) bark(m_shill, "Ten dollars! My wife will not believe it!", 4);
            }
            if (press(m_at.p(.2f, -.6f), 1.9f, "stop at the card box")) return go(Bet);
            return;
        case Bet:
            if (first()) {
                face(m_man, YOU); does(m_man, A::Counter);
                if (!m_rounds) say(m_man, "A new face! An honest face! Ten dollars finds the lady and takes twenty home!");
                else say(m_man, m_won ? "He has eyes! Eyes like a hawk! Another ten, hawk?" : "So close! She winked at you! Once more?");
                ask({ { "bet", "Ten dollars. Show me the lady first." }, { "shill", "That gentleman wins a lot, for a man who arrived with you." }, { "police", "Boy! Is that an officer at the corner?" }, { "go", "No, thank you." } });
            }
            if (picked("bet")) { money(-10); m_lady = dice(3); return go(Watch); }
            if (picked("shill")) return go(Exposed);
            if (picked("police")) return go(Fled);
            if (picked("go")) { say(m_man, "Wise! Wise and poor! Next!"); return end(m_rounds ? (m_won ? "won" : "lost") : "no"); }
            return;
        case Watch: {
            // The cards go round: whoever keeps his eyes on the lady can still tell. The swaps are said aloud, quickly.
            aim("Watch the lady");
            if (first()) { static const char* const at[] = { "Here she is, on the left! Look at her!", "Here she is, in the middle! Look at her!", "Here she is, on the right! Look at her!" }; bark(m_man, at[m_lady], 2.2f); m_shuffle = 0; }
            does(m_man, A::Till);
            const int n = (int)((clock() - 2.4f) / 1.5f);
            if (clock() > 2.4f && every(1.5f) && n < 3 + m_rounds) {
                const int kind = dice(3);
                static const char* const swap[] = { "Left to the middle!", "Middle to the right!", "Left to the right!" };
                static const int a[] = { 0, 1, 0 }, b[] = { 1, 2, 2 };
                bark(m_man, swap[kind], 1.4f);
                if (m_lady == a[kind]) m_lady = b[kind]; else if (m_lady == b[kind]) m_lady = a[kind];
            }
            if (n >= 3 + m_rounds) return go(Choose_);
            return;
        }
        case Choose_:
            if (first()) { does(m_man, A::ArmsFolded); say(m_man, "Now! Where is the lady?"); ask({ { "0", "Left." }, { "1", "The middle one." }, { "2", "Right." }, { "hand", "In your sleeve." } }); }
            if (picked("hand")) { say(m_man, "In my... who told you? I mean: how dare you!"); return go(Exposed); }
            for (int i = 0; i < 3; ++i) if (picked(i == 0 ? "0" : i == 1 ? "1" : "2")) {
                ++m_rounds;
                // The first time he lets the lady lie where she is. The second time she has gone on a journey.
                m_won = i == m_lady && m_rounds < 2;
                if (m_won) { money(20); say(m_man, "The lady! He has found her! Twenty dollars! My children will eat paper!"); }
                else say(m_man, i == m_lady ? "The seven of clubs! She must have moved! They do that!" : "Black! Oh, black! She was next door, waving!");
                if (m_rounds >= 3) { say(m_shill, "Go home, friend. I tell you that as a colleague of your wallet."); return end("lost"); }
                return go(Bet);
            }
            return;
        case Exposed:
            if (first()) {
                does(m_shill, A::Stand); face(m_shill, YOU);
                say(m_shill, "Me? With him? I have never seen this man in my life. Have I, Benno?");
                say(m_man, "Never! Not even at Christmas, at Mother's!");
                say(m_man, "Go on. How much for a quiet mouth?");
                ask({ { "back", "Everybody who lost gets his money back." }, { "take", "Twenty. And I never saw your mother." }, { "learn", "Show me how it is done." } });
            }
            if (picked("back")) { say(m_man, "Everybody? There was a sailor from Norway! Fine! Fine. Here. Who lost? Not you, you always lose!"); money(m_rounds * 10); leave(m_man, 2); leave(m_shill, 2); leave(m_look, 2.4f); return end("fair"); }
            if (picked("take")) { money(20); say(m_man, "A businessman. Twenty. Mother would like you."); return end("hush"); }
            if (picked("learn")) {
                say(m_man, "You do not throw the bottom card. You throw the top one. Everybody looks at the bottom one.");
                say(m_man, "And you never do it for money, or you end up behind a box in the wind. Now go, you are blocking my sailor.");
                return end("learn");
            }
            return;
        case Fled:
            if (first()) {
                bark(m_look, "Blue! Blue at the corner! BLUE!", 3); noise(V::Clatter, who(m_man).pos, .8f, .8f);
                flee(m_man, 4.5f, 160); flee(m_shill, 4.2f, 160); flee(m_look, 5, 160);
                say(m_man, "This never happens at the opera!");
                say(YOU, "There is no officer. There is a box, and three queens under it. Three.");
            }
            if (!talking()) end("fled");
            return;
        }
    }
};

// A tin for the widows of lamplighters. There have been no lamplighters since the war.
class FalseCharity : public IncidentPlay {
    enum { Rattles, Talk, Doubt, Truth };
    int m_man = 0, m_nun = 0, m_table = 0;
    void set() override {
        m_table = put(T::CollectTable, spot(0, .3f, .6f), m_at.yawOut());
        m_man = cast("Brother Ambrose", Man, spot(0, 1.0f), m_at.yawOut(), A::Counter);
        m_nun = cast("Lady with a purse", Woman, spot(1.2f, -.6f), m_at.yawIn(), A::Gaze);
    }
    void run() override {
        switch (stage()) {
        case Rattles:
            if (near_(m_man, 12) && every(7)) { bark(m_man, clock() < 7 ? "For the widows of the lamplighters! They sit in the dark, friends!" : "Give till it hurts! It hurts less than you think!", 4); noise(V::Clatter, who(m_man).pos, .3f, .5f); }
            if (press(m_at.p(-.4f, -.4f), 1.8f, "stop at the collecting table")) return go(Talk);
            return;
        case Talk:
            if (first()) {
                face(m_man, YOU);
                say(m_man, "Bless you for stopping! The widows bless you! A small coin? A large note?");
                say(m_nun, "I gave five. My uncle was a lamplighter. He was never married, though.");
                ask({ { "give", "Here are five dollars for the widows." }, { "doubt", "Which widows? Name me one." }, { "no", "Not today." } });
            }
            if (picked("give")) { money(-5); say(m_man, "It will be a bright night for somebody! For me, I mean for them!"); return end("gave"); }
            if (picked("no")) { say(m_man, "Tomorrow, then! They will still be sitting there!"); return end("no"); }
            if (picked("doubt")) return go(Doubt);
            return;
        case Doubt:
            if (first()) {
                say(m_man, "Mrs... Lampton. Of Lamp Street.");
                say(m_nun, "There is no Lamp Street.");
                say(m_man, "It was too dark to find! That is the tragedy!");
                ask({ { "lid", "Open the tin and let us count for Mrs Lampton." }, { "soft", "When did you last have a proper meal, Brother?" }, { "police", "Tell it to the precinct. In the light." } });
            }
            if (picked("lid")) {
                say(m_man, "The key is with the bishop. Ah. No. The key is in my hand. How it shines.");
                say(m_nun, "My five! And here is somebody's tooth!");
                say(YOU, "Everything goes to the soup kitchen on the corner. You may carry it.");
                say(m_man, "Carry it. Yes. I suppose that is what charity feels like. It is heavy.");
                pass(m_table, m_man, H::Chest); prop(m_table).here = true; leave(m_man, 1.1f);
                return end("kitchen");
            }
            if (picked("police")) { call(WagonKind::PoliceCar); say(m_man, "Then I shall bring light to the cells. Do they have a collection there?"); does(m_man, A::Bow); who(m_man).stays = true; return end("police"); }
            if (picked("soft")) return go(Truth);
            return;
        case Truth:
            if (first()) {
                does(m_man, A::Stand);
                say(m_man, "Wednesday. A lady gave me half a pie, for the widows. I ate it for the widows.");
                say(m_nun, "Oh, you ridiculous man.");
                say(m_man, "I was a lamplighter's boy. There was a widow. There was one. She gave me her husband's cap.");
                say(m_nun, "There is goulash at my house. There is always too much. You will give me back my five dollars, and you will wash your hands.");
                say(m_man, "Madam. I will wash everything.");
            }
            if (!talking()) { walk(m_man, spot(4, 0), 1.2f); leave(m_nun, 1.2f); leave(m_man, 1.2f); end("goulash"); }
            return;
        }
    }
};

// He has a queen fewer than you, and he has had that for forty years.
class ChessHustler : public IncidentPlay {
    enum { Sits, Bet, Move1, Move2, Move3, Won, Lost_ };
    int m_man = 0, m_kid = 0, m_score = 0, m_puzzle = 0;
    void set() override {
        put(T::ChessTable, m_at.p(0, m_at.toWall - .6f), m_at.yaw());
        put(T::Stool, m_at.p(-.75f, m_at.toWall - .6f)); put(T::Stool, m_at.p(.75f, m_at.toWall - .6f));
        m_man = cast("The Doctor", Man, m_at.p(-.75f, m_at.toWall - .6f), m_at.yaw(), A::SitTalk);
        who(m_man).fit.seat = .46f;
        m_kid = cast("Girl with a braid", Girl, spot(.3f, -.4f), m_at.yawIn(), A::Gaze);
        m_puzzle = dice(3);
    }
    void run() override {
        // Small riddles of the board that need no diagram: what one says, and what the old hand does about it.
        struct Riddle { const char* says; const char* good; const char* bad1; const char* bad2; const char* bravo; const char* pity; };
        static const Riddle r[9] = {
            { "I give you my queen. There. She stands before your pawn. She is free.", "What does she leave open behind her? I look at that first.", "I take her at once.", "I take her and say thank you.", "Hm. He does not eat from the hand.", "And my bishop thanks you. He has been waiting for that door since breakfast." },
            { "Your king has not moved. It is the tenth move. He likes it there?", "He goes into his corner, behind his pawns.", "He goes out to meet yours.", "He stays. He has a good view.", "So. Somebody has taught you manners.", "A king who goes for a walk meets people." },
            { "I offer a draw. It is hot, I am old, you are nice.", "You only offer when you are losing. I play on.", "A draw is fine.", "I accept, if you buy the lemonade.", "Forty years, and he sees through me in ten minutes.", "Thank you! I was two moves from drowning." },
            { "My knight forks you: king and rook. You weep?", "The king steps aside, and my own knight looks at your queen.", "I save the rook.", "I tip the board a little, by accident.", "A counter-blow! The child is laughing at me!", "One cannot save the rook. One saves the king, or one goes home." },
            { "I have two bishops, you have two knights. Who is happy?", "You, if it opens. So I keep it shut.", "I am. Horses are nicer.", "Nobody. It is chess.", "Shut. He keeps it shut. My bishops are going to write to their mother.", "And now it opens, like a flower. With teeth." },
            { "I touch my rook, and I let it go again. You saw nothing?", "You touched it. You move it.", "I saw nothing.", "I touch one of yours too.", "He is right. The girl nods. Everybody is against me.", "Bless you! It was a very bad rook move." },
            { "Three pawns against my one. But I have all the time in the world.", "The one furthest from your king runs first.", "All three, together, slowly.", "The nicest one.", "It runs. I cannot catch it. My knees are in my king.", "They hold hands, and my king eats them like grapes." },
            { "Mate in two. For me. Or did I say that only to frighten you?", "Only to frighten me: your rook is pinned.", "I believe you. I resign.", "I move quickly, before you can.", "Pinned! Since when? Since when is it pinned?", "Never believe an old man on a stool!" },
            { "Last question. A pawn arrives. What does it become?", "A knight. A queen would leave you stalemated.", "A queen. What else?", "Tired.", "A knight! He sees it! Forty years I have waited for somebody to see it!", "And I cannot move, and nobody has won, and you have thrown away the prettiest thing you had." } };
        auto riddle = [&](int step, int next) {
            const Riddle& q = r[(size_t)(m_puzzle + 3 * step)];
            if (first()) {
                face(m_man, YOU); say(m_man, q.says);
                switch (dice(3)) {
                case 0: ask({ { "good", q.good }, { "bad", q.bad1 }, { "worse", q.bad2 } }); break;
                case 1: ask({ { "bad", q.bad1 }, { "good", q.good }, { "worse", q.bad2 } }); break;
                default: ask({ { "worse", q.bad2 }, { "bad", q.bad1 }, { "good", q.good } });
                }
            }
            if (picked("good")) { ++m_score; say(m_man, q.bravo); if (m_score == 2) bark(m_kid, "He is good, Doctor!", 3); go(next); }
            else if (picked("bad") || picked("worse")) { say(m_man, q.pity); go(next); }
        };
        switch (stage()) {
        case Sits:
            if (near_(m_man, 11) && every(8)) bark(m_man, clock() < 8 ? "A game? I am old, I am half blind, I hardly know the horses." : "Ten dollars says that you are in a hurry. Everybody is. That is why I eat well.", 4);
            if (press(m_at.p(.55f, m_at.toWall - 1.2f), 1.9f, "sit down to a game")) return go(Bet);
            return;
        case Bet:
            if (first()) { face(m_kid, YOU); say(m_kid, "He says that to everybody. He sees like an owl."); say(m_man, "Quiet, Zelda. Fifteen dollars? For the lemonade?"); ask({ { "play", "Fifteen. I have white?" }, { "kid", "I bet on her instead." }, { "no", "Another day, Doctor." } }); }
            if (picked("play")) { say(m_man, "You have white. I have patience."); return go(Move1); }
            if (picked("kid")) {
                money(15); say(m_man, "On Zelda? She is nine! That is... that is cheating!"); say(m_kid, "Knight takes, bishop takes, mate. Sorry, Doctor.");
                say(m_man, "Every week. Every week she does this. I taught her. I have only myself to blame, and I am very proud."); does(m_kid, EventPose::Cheer);
                return end("zelda");
            }
            if (picked("no")) { say(m_man, "It is always another day. Then suddenly it is not."); return end("no"); }
            return;
        case Move1: riddle(0, Move2); return;
        case Move2: riddle(1, Move3); return;
        case Move3: riddle(2, Won); return;
        case Won:
            if (talking()) return;
            if (m_score >= 2) { money(15); say(m_man, "Fifteen dollars, and my hat, if I had one."); say(m_man, "Come back. I will be older, and you will be careless."); return end("won"); }
            money(-15); say(m_man, "Fifteen. It is not a loss, it is a lesson. The university takes more."); say(m_kid, "You should have looked at the door behind the queen.");
            return end("lost");
        }
    }
};

// Every one of them says ten past two. Twice a day he is an honest man.
class WatchSeller : public IncidentPlay {
    enum { Hisses, Look, Haggle, Own };
    int m_man = 0; int m_price = 35;
    void set() override {
        m_man = cast("Mr Tick", Man, wall(0), m_at.yawOut(), A::Pockets);
        put(T::WatchCase, m_at.p(.75f, m_at.toWall - .1f), m_at.yawOut());
    }
    void run() override {
        switch (stage()) {
        case Hisses:
            if (near_(m_man, 9) && every(7)) bark(m_man, clock() < 7 ? "Psst. You. Do you know how late it is? You could know." : "Swiss. Nearly Swiss. He had a Swiss uncle.", 4);
            if (press(m_man, "look into the case")) return go(Look);
            return;
        case Look:
            if (first()) {
                face(m_man, YOU);
                say(m_man, "Gold. Waterproof. This one was worn by an admiral. He is thinner now, he does not need it.");
                ask({ { "price", "How much is the admiral's?" }, { "two", "They all say ten past two." }, { "mine", "That one there is mine. It was stolen in June." }, { "no", "I have the sun." } });
            }
            if (picked("price")) return go(Haggle);
            if (picked("two")) { say(m_man, "It is a very good time! Lunch is over, nobody has died yet!"); m_price = 15; return go(Haggle); }
            if (picked("mine")) return go(Own);
            if (picked("no")) { say(m_man, "And at night? What do you have at night? A feeling!"); return end("no"); }
            return;
        case Haggle:
            if (first()) {
                say(m_man, m_price == 35 ? "Thirty-five, because you have a face I like." : "Fifteen. You have an eye. It hurts, an eye like that.");
                ask({ { "buy", "All right. Wrap it up." }, { "eight", "Eight dollars, and it does not have to go." }, { "no", "I will wait for ten past two." } });
            }
            if (picked("buy")) { money(-m_price); say(m_man, "Wear it on the left! It is shy on the right!"); return end("bought"); }
            if (picked("eight")) { money(-8); say(m_man, "Eight! For an admiral! Take him, take him, before I start to cry."); say(m_man, "Between us: shake him on Sundays. Sometimes he remembers."); return end("bargain"); }
            if (picked("no")) { say(m_man, "Then I will see you tomorrow. Or tonight. It comes round so quickly."); return end("no"); }
            return;
        case Own:
            if (first()) {
                say(m_man, "Yours? How do you know that it is yours?");
                ask({ { "scratch", "There is a scratch on the back, like a fish." }, { "loud", "THIEF! He has my watch!" } });
            }
            if (picked("scratch")) {
                say(m_man, "There is. Like a fish. A small pike. Listen: I bought it. From a boy. I do buy them, you know.");
                say(m_man, "Take it. I have a grandfather's clock of my own at home, and somebody is going to steal that one day, and I want to be able to be angry.");
                return end("own");
            }
            if (picked("loud")) { does(m_man, EventPose::Signal); say(m_man, "Shhh! Shhh! Here! Ten dollars and we have never met, neither of us, nor the pike!"); money(10); leave(m_man, 2.6f); return end("loud"); }
            return;
        }
    }
};
} // namespace

void incidentsCons(IncidentInfos& all) {
    using W = IncidentAfter;
    all.push_back({ "cards", "Find the lady", IncidentSpot::Pavement, incidentzone::busy | incidentzone::homes, 11, 21, incidentsky::dry, 1.1f, true, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "no", {
        { "undone", "A man with three cards had a very lucky friend on {street}." },
        { "no", "Did not look for the lady on {street}." },
        { "won", "Won twenty dollars from a man with three cards on {street}, and walked away. That is the trick." },
        { "lost", "Looked for the lady on {street}. She was in his sleeve." },
        { "fair", "Made Three-Card Benno pay everybody back on {street}.", 0, W::Rival, "Three-Card Benno", "The sailor from Norway wrote me a letter. A thank-you letter! Do you know what that does to a man? You owe me for that.", 30 },
        { "hush", "Took twenty dollars to know nothing about Benno's mother.", 0, W::Rival, "Lucky gentleman", "Benno says that you are family now. Mother has a birthday. We are all putting in.", 25 },
        { "learn", "Benno showed me on {street} how it is done. One throws the top card." },
        { "fled", "Shouted for an officer on {street}. Three queens lay under the box.", 5, W::Word, "The precinct", "We hear that somebody has been doing our work with his voice. The shopkeepers have passed the hat.", 20 } }, incidentMake<ThreeCards> });
    all.push_back({ "charity", "The widows of the lamplighters", IncidentSpot::Pavement, incidentzone::any, 10, 19, incidentsky::dry, 1, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "no", {
        { "undone", "Somebody rattled a tin on {street}, for lamplighters." },
        { "no", "Gave nothing to the widows of the lamplighters on {street}." },
        { "gave", "Gave five dollars to the widows of the lamplighters on {street}. There are no lamplighters." },
        { "police", "Had Brother Ambrose of {street} taken in.", 0, W::Word, "The precinct", "He has started a collection in the cells. It is for us, he says. We have eleven dollars. This is your share." },
        { "kitchen", "Brother Ambrose carried his tin to the soup kitchen himself.", 0, W::Word, "The soup kitchen", "He came back. He washes up on Fridays, and sings. We do not know whether that is a gain, but thank you." },
        { "goulash", "Brother Ambrose of {street} has been invited to goulash.", 0, W::Thanks, "Lady with a purse", "He has stayed! He has mended all my lamps! He knows lamps, you know. Take this, he collected it. From me.", 20 } }, incidentMake<FalseCharity> });
    all.push_back({ "chess", "The Doctor hardly knows the horses", IncidentSpot::Wall, incidentzone::any, 10, 20, incidentsky::dry, 1.1f, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "no", {
        { "undone", "An old man sat behind a chess board on {street} and looked harmless." },
        { "no", "Told the Doctor on {street}: another day." },
        { "lost", "Lost fifteen dollars to the Doctor on {street}. The university takes more." },
        { "won", "Beat the Doctor at chess on {street}. He is pretending it was the sun.", 0, W::Thanks, "The Doctor", "I have thought about your last move for three nights. It was correct. Here, for the lemonade. Do not come back too soon.", 15 },
        { "zelda", "Bet on Zelda, nine, against the Doctor. She sees like two owls.", 0, W::Word, "Zelda", "I won the school. I wrote down that you were the first person who bet on me. The prize was thirty dollars, and Mama says half.", 15 } }, incidentMake<ChessHustler> });
    all.push_back({ "watches", "Ten past two", IncidentSpot::Wall, incidentzone::any, 9, 22, incidentsky::any, .9f, true, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "no", {
        { "undone", "Somebody hissed at me from a wall on {street}." },
        { "no", "Bought no watch on {street}. I have the sun." },
        { "bought", "Bought an admiral's watch on {street}. It is ten past two." },
        { "bargain", "Bought an admiral's watch on {street} for eight dollars. On Sundays he remembers.", 0, W::Word, "A watchmaker", "The one you left with me for a strap is real. The movement, I mean. The admiral was not. I would give you fifty. Here it is.", 50 },
        { "own", "Got my own watch back on {street}, with the pike on it." },
        { "loud", "Shouted for my watch on {street} and got ten dollars. I never had one like that.", 0, W::Rival, "Mr Tick", "I have asked about. You never had a watch with a fish on it. That was my ten dollars, and I had a rash for a week.", 15 } }, incidentMake<WatchSeller> });
}

} // namespace pm
