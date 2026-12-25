// Light fingers: a bag snatched in passing, a hand in somebody's coat, a busker's guitar.
#include "IncidentsStage.h"

namespace pm {
namespace {

// A bag goes by. He is quick, but he smokes; whoever keeps after him gets it back.
class Snatcher : public IncidentPlay {
    enum { Before, Chase, Caught, Why, Freed, Home, Gone };
    int  m_her = 0, m_him = 0, m_bag = 0;
    bool m_thrown = false, m_helped = false, m_police = false;
    float m_breath = 0;

    void set() override {
        m_her = cast("Dolores", Woman, spot(0, .3f), m_at.yaw(), A::Phone);
        m_him = cast("Snatcher", Man, spot(-6, 0), m_at.yaw(), A::Pockets);
        m_bag = give(T::HandBag, m_her, H::Hip);
    }
    void dropped() override { if (prop(m_bag).on == YOU) { star(1); end("kept"); } else end("lost"); }
    void run() override {
        IncidentActor& him = who(m_him);
        switch (stage()) {
        case Before:
            if (first()) walk(m_him, spot(-1.3f, 0), .9f);
            if (!near_(m_her, 22) || !arrived(m_him)) return;
            pass(m_bag, m_him, H::Under);
            bark(m_her, "My bag! Stop him, he has my bag!", 5);
            noise(V::Clatter, who(m_her).pos, .5f, 1.0f);
            does(m_her, EventPose::Shout);
            flee(m_him, 6.1f, 260);
            return go(Chase);
        case Chase: {
            there(him.pos, 1, m_thrown ? "Leave him, or pick up what he threw away" : "Run down the bag snatcher");
            // He tires; every time he throws something away he gets a second wind, and there is only one thing to throw.
            m_breath += m_dt;
            him.pace = 6.1f - 1.9f * saturate((m_breath - 5) / 20);
            if (!him.walking() && !flee(m_him, him.pace, 200)) him.pace = 0;
            if (near_(m_him, 13) && clock() > 1.5f && lengthXZ(m_feed.velocity) > 2.2f) engage();
            if (clock() > 6 && every(7)) {
                static const char* const cry[] = { "Out of the way! Hot soup!", "Get off me! It is my sister's!", "Mind your own business!", "Taxi! No? Fine!", "I have... a stitch..." };
                bark(m_him, cry[std::min(4, (int)(clock() / 8))]);
            }
            if (press(m_him, "grab him by the collar", 2.1f)) return go(Caught);
            if (!m_thrown && m_breath > 21 && near_(m_him, 9)) {
                m_thrown = true; m_breath = 8;
                lay(m_bag, him.pos); prop(m_bag).pos.y = .12f;
                bark(m_him, "Have it! There is nothing in it but peppermints!", 4);
            }
            if (m_thrown && press(prop(m_bag).pos, 1.9f, "pick up the bag")) { pass(m_bag, YOU, H::Under); leave(m_him, 4.5f); return go(Home); }
            if (!near_(m_him, 50) && clock() > 4 && !(m_thrown && nearSpot(prop(m_bag).pos, 30))) { leave(m_him, 5); return go(Gone); }
            return;
        }
        case Caught:
            if (first()) {
                halt(m_him); face(m_him, YOU); does(m_him, A::Kneel);
                say(m_him, "All right! All right. You run like a landlord.");
                say(YOU, "The bag.");
                say(m_him, "Take it. My lungs are going to hand in their notice.");
                ask({ { "police", "You can tell it to the police." }, { "let", "Hand it over and get out of my sight." }, { "why", "A grown man, and an old lady's bag. Why?" } });
            }
            if (picked("why")) return go(Why);
            if (picked("police")) m_police = true;
            if (picked("police") || picked("let")) return go(Freed);
            return;
        case Why:
            if (first()) {
                say(m_him, "The bakery let me go on Friday. The rent did not let me go.");
                say(m_him, "It is my second day at this. You can tell, can you not?");
                ask({ { "help", "Here is twenty. Go and ask for work, not for bags." }, { "let", "Then go home and be ashamed of yourself." }, { "police", "The judge may like that story." } });
            }
            if (picked("help")) { m_helped = true; money(-20); say(m_him, "Twenty. From the one who caught me. I do not know where to look."); }
            if (picked("police")) m_police = true;
            if (picked("help") || picked("let") || picked("police")) return go(Freed);
            return;
        case Freed:
            if (first()) {
                if (!m_thrown) pass(m_bag, YOU, H::Under);
                if (m_police) { call(WagonKind::PoliceCar); say(m_him, "Fine. At least it is warm there, and somebody else cooks."); does(m_him, A::SitSteps); who(m_him).stays = true; who(m_him).fit.seat = .12f; }
            }
            if (talking()) return;
            if (!m_police) leave(m_him, 2.0f);
            if (m_thrown && !press(prop(m_bag).pos, 1.9f, "pick up the bag")) { there(prop(m_bag).pos, 1, "The bag is where he threw it"); return; }
            pass(m_bag, YOU, H::Under);
            return go(Home);
        case Home:
            if (first()) { engage(); does(m_her, A::Stand); halt(m_her); face(m_her, YOU); }
            there(who(m_her).pos, 2, "Take the bag back to its owner");
            if (clock() < 1 || !press(m_her, "give her the bag")) return;
            pass(m_bag, m_her, H::Hip);
            say(m_her, "You ran all that way? For me?");
            if (m_police) say(m_her, "They have him? Good. I have a few words for him, and I am sorry for him already.");
            else if (m_helped) say(m_her, "You gave him money? Well. Somebody had to do something odd today.");
            else say(m_her, "My keys, my glasses, my sister's letters. Money I can lose any day.");
            say(m_her, "Here. For shoe leather. Do not argue with an old schoolteacher.");
            return end(m_helped ? "mercy" : "back");
        case Gone:
            if (first()) { does(m_her, A::OnHips); walk(m_her, spot(0, .3f), 1); }
            if (!near_(m_her, 60)) return end(engaged() ? "lost" : "away");
            if (press(m_her, "tell her how it went")) {
                face(m_her, YOU);
                say(m_her, "Gone? Well. He will be disappointed. It is mostly peppermints.");
                say(YOU, "I am sorry. He had a head start.");
                say(m_her, "You are the only one who ran at all. I counted. Eleven people and a dog.");
                return end("lost");
            }
            if (clock() > 45) end(engaged() ? "lost" : "away");
            return;
        }
    }
};

// Somebody plays with his hat to the crowd, and somebody else plays with the crowd.
class Pickpocket : public IncidentPlay {
    enum { Work, Seen, Pinned, Wrong, Over };
    int  m_player = 0, m_dip = 0, m_wallet = 0;
    int  m_folk[4] = {};
    int  m_mark = 0, m_taken = 0;
    bool m_told = false;

    void set() override {
        m_player = cast("Fiddler", Man, spot(0, 1.2f), m_at.yawOut(), A::Violin);
        static const char* const name[4] = { "Man in a hat", "Mrs Abelard", "Student", "Mr Pym" };
        for (int i = 0; i < 4; ++i) m_folk[i] = cast(name[i], i % 2 ? Woman : Man, spot(-1.8f + 1.15f * (float)i, -.9f), m_at.yawIn(), i == 2 ? A::Photo : A::Gaze);
        who(m_folk[3]).seed &= ~8u;                                          // Mr Pym is one, though his number is odd
        m_dip = cast("Man with a newspaper", Man, spot(3.2f, -.9f), m_at.yawIn(), A::Paper);
        m_wallet = give(T::Wallet, m_dip, H::Hand);
        prop(m_wallet).here = false;
        put(T::CoinHat, m_at.p(0, .2f));
    }
    void run() override {
        hum(V::Violin, who(m_player).pos, .8f);
        switch (stage()) {
        case Work: {
            // From one back to the next: he stands close, and then the paper goes up.
            const int turn_ = (int)(clock() / 7) % 4;
            const float in = clock() - 7 * std::floor(clock() / 7);
            m_moment = prop(m_wallet).here ? 1.0f : 0.0f;
            if (every(7) && !first()) { m_mark = turn_; walk(m_dip, m_ground->free(who(m_folk[turn_]).pos + m_at.in * -.62f) ? who(m_folk[turn_]).pos + m_at.in * -.62f : who(m_folk[turn_]).pos + m_at.along * .6f, .9f); }
            if (arrived(m_dip)) turn(m_dip, m_at.yawIn());
            prop(m_wallet).here = in > 3.6f && in < 5.2f && m_taken + 1 > 0 && clock() > 7;
            if (in > 5.2f && in < 5.2f + m_dt * 1.5f && clock() > 7) { ++m_taken; if (m_taken == 1) bark(m_folk[1], "He plays it better than the record.", 3); }
            if (!m_told && near_(m_dip, 9)) { m_told = true; engage(); tell("Something is odd about the man with the newspaper: he holds it upside down."); }
            // Caught with the wallet in his hand there is nothing to explain; a moment too soon there is.
            if (press(m_dip, "take him by the wrist", 1.8f)) return go(prop(m_wallet).here ? Pinned : Wrong);
            for (int i = 0; i < 4; ++i) if (press(who(m_folk[i]).pos + m_at.in * .2f, 1.1f, i == 1 ? "whisper: madam, your purse" : "whisper: sir, mind your pockets", i)) return go(Seen);
            if (m_taken > 7) { bark(m_folk[3], "My wallet. I had a wallet. Who has my wallet?", 4); leave(m_dip, 1.6f); end(engaged() ? "slow" : "undone"); }
            return;
        }
        case Seen:
            if (first()) {
                bark(m_folk[3], "My pockets? Good heavens, whose hand is this?", 4);
                say(m_folk[3], "This hand is not mine! It is in my coat and it is not mine!");
                say(m_dip, "A misunderstanding. I was cold.");
                does(m_folk[3], EventPose::Shout);
                flee(m_dip, 4.6f, 160);
            }
            if (!talking()) {
                say(m_folk[3], "You have good eyes. Fifty years on this street and I never felt a thing.");
                return end("warned");
            }
            return;
        case Pinned:
            if (first()) {
                halt(m_dip); face(m_dip, YOU); does(m_dip, A::Stand); pass(m_wallet, YOU, H::Hand);
                say(m_dip, "Careful with the fingers. They are my living.");
                say(m_folk[0], "That is my wallet! With my children in it! The pictures, I mean.");
                ask({ { "give", "Everything out of the coat. All of it." }, { "police", "Somebody call an officer." }, { "share", "Half, and I saw nothing." } });
            }
            if (picked("give")) {
                say(m_dip, "One, two, a lady's purse, a pocket watch, a sandwich. The sandwich is mine.");
                say(m_folk[1], "Give the poor man his sandwich, and now let him go hungry somewhere else.");
                pass(m_wallet, m_folk[0], H::Hand); leave(m_dip, 2);
                return end("back");
            }
            if (picked("police")) {
                call(WagonKind::PoliceCar);
                say(m_dip, "Twenty years without a mark on my name, and it ends at a violin.");
                pass(m_wallet, m_folk[0], H::Hand); does(m_dip, A::ArmsFolded); who(m_dip).stays = true;
                say(m_player, "Ladies and gentlemen: a march, for the gentleman who is leaving us.");
                return end("arrest");
            }
            if (picked("share")) {
                say(m_dip, "A colleague! Here. Not here, you fool. Behind the paper.");
                say(m_folk[2], "I filmed that. I filmed both of you.");
                star(1); flee(m_dip, 5, 180);
                return end("share");
            }
            return;
        case Wrong:
            if (first()) {
                halt(m_dip); face(m_dip, YOU); prop(m_wallet).here = false;
                say(m_dip, "Unhand me! May a man not read his newspaper to music?");
                say(m_folk[1], "Leave him be, he is a music lover!");
                say(m_dip, "Some people. Good day to you.");
            }
            if (!talking()) { leave(m_dip, 1.7f); end("early"); }
            return;
        default: return;
        }
    }
};

// His guitar has gone round the corner under somebody's arm, and he plays at eight.
class StolenGuitar : public IncidentPlay {
    enum { Sad, Ask, Hunt, Deal, Carry };
    int  m_busker = 0, m_thief = 0, m_case = 0, m_witness = 0;
    bool m_bought = false, m_hint = false;

    void set() override {
        m_busker = cast("Jonah Reed", Man, wall(0), m_at.yawOut(), A::SitSteps);
        who(m_busker).fit.seat = .16f;
        put(T::Stool, spot(1.1f, .8f)); put(T::CoinHat, spot(.9f, -.2f));
        m_witness = cast("Shoeshine man", Man, wall(5), m_at.yawOut(), A::ArmsFolded);
        m_thief = cast("Lanky fellow", Man, m_to.at, m_to.yawOut(), A::Lean);
        who(m_thief).fit.wall = .3f;
        m_case = give(T::GuitarCase, m_thief, H::Back);
    }
    void run() override {
        switch (stage()) {
        case Sad:
            if (near_(m_busker, 16) && every(9)) bark(m_busker, clock() < 9 ? "Eleven years I had her. Eleven years." : "Who steals a guitar with a cracked neck?", 4);
            if (press(m_busker, "ask what is the matter")) return go(Ask);
            return;
        case Ask:
            if (first()) {
                face(m_busker, YOU);
                say(m_busker, "I put her down to tie my shoe. One shoe. And she was gone.");
                say(m_busker, "I open for somebody at the Blue Lantern tonight. Without her I am a man on a stool.");
                ask({ { "yes", "Which way did he go?" }, { "money", "Here is ten dollars. Get something to eat." }, { "no", "Bad luck. I hope it turns up." } });
            }
            if (picked("yes")) { say(m_busker, "I was looking at my shoe! Ask the shoeshine man, he sees every pair of feet that passes."); return go(Hunt); }
            if (picked("money")) { money(-10); say(m_busker, "That is kind. It does not have strings, but it is kind."); return end("coins"); }
            if (picked("no")) { say(m_busker, "Things here turn up in pawnshops. Good evening."); return end("no"); }
            return;
        case Hunt:
            if (!m_hint) {
                there(who(m_witness).pos, 1, "Ask the shoeshine man");
                if (press(m_witness, "ask who went by with a guitar")) {
                    m_hint = true; face(m_witness, YOU);
                    say(m_witness, "Brown brogues, never seen a brush. Long legs. A case on his back.");
                    say(m_witness, "He went towards {to}. Walks on the outside of his heels.");
                }
                return;
            }
            there(who(m_thief).pos, 1, "Find the lanky fellow with the guitar case, {to}");
            if (near_(m_thief, 12) && every(8)) bark(m_thief, "Guitar, lady? Almost new. One owner.", 3);
            if (press(m_thief, "talk to him about the guitar")) return go(Deal);
            return;
        case Deal:
            if (first()) {
                face(m_thief, YOU);
                say(m_thief, "You play? Forty dollars. She sings, this one.");
                ask({ { "buy", "Forty. Give me the case." }, { "name", "There is a name inside the lid. Jonah Reed. Is that you?" }, { "grab", "That is stolen. I am taking it." } });
            }
            if (picked("buy")) { m_bought = true; money(-40); say(m_thief, "A pleasure. No receipts."); pass(m_case, YOU, H::Back); leave(m_thief, 1.8f); return go(Carry); }
            if (picked("name")) {
                say(m_thief, "Jonah. Yes. That is what my mother calls me.");
                say(YOU, "And what does it say under the name?");
                say(m_thief, "It says... Look, take it. My arm hurts anyway.");
                pass(m_case, YOU, H::Back); leave(m_thief, 2.4f);
                return go(Carry);
            }
            if (picked("grab")) {
                bark(m_thief, "Help! A robber! Well, another one!", 3);
                flee(m_thief, 4.2f, 90);
                lay(m_case, who(m_thief).pos + Vec3(0, .1f, 0)); prop(m_case).pitch = -HALF_PI;
                pass(m_case, YOU, H::Back); prop(m_case).pitch = 0;
                return go(Carry);
            }
            return;
        case Carry:
            there(who(m_busker).pos, 1, "Bring the guitar back to Jonah");
            if (!press(m_busker, "give him the guitar")) return;
            pass(m_case, m_busker, H::Back); does(m_busker, A::Stand); face(m_busker, YOU);
            say(m_busker, "There you are, girl. Did he put you out of tune? He did.");
            if (m_bought) say(m_busker, "You paid for her? Then half of tonight's hat is yours, and tonight is going to be a good hat.");
            else say(m_busker, "I will not ask how. I will write it down some day and call it something else.");
            say(m_busker, "Come by the Lantern. Tell them at the door you are with the guitar.");
            return end(m_bought ? "bought" : "back");
        }
    }
    void dropped() override { if (prop(m_case).on == YOU) { say(STRANGER, "The guitar is yours now, and it does not sound right."); star(1); end("kept"); } else end("no"); }
};
} // namespace

void incidentsThieves(IncidentInfos& all) {
    using W = IncidentAfter;
    all.push_back({ "snatcher", "The bag snatcher", IncidentSpot::Pavement, incidentzone::any, 8, 22, incidentsky::any, 1.3f, true, false, 0, 0, IncidentSpot::Pavement, 0, "away", "lost", {
        { "away", "A bag was snatched on {street}. I watched it go." },
        { "lost", "I ran after a bag snatcher on {street}, and he ran better.", 0, W::Thanks, "Dolores", "You are the one who ran! The bag turned up in a flower bed, peppermints and all.", 5 },
        { "back", "Ran down a bag snatcher on {street}. Dolores has her letters again.", 25, W::Thanks, "Dolores", "I told my whole reading circle about you. They have knitted something. It is a scarf, I believe.", 20 },
        { "mercy", "Caught a bag snatcher on {street}, a baker out of work, and gave him twenty dollars.", 25, W::Word, "A baker", "I have work. Nights, at the ovens on Ropewalk. The twenty is in the envelope, and five for the running.", 25 },
        { "kept", "Took a snatched bag from a thief on {street} and kept it. There were letters in it.", 14, W::Rival, "Snatcher", "That bag was my work, friend, and you walked off with it. Now I would like my share.", 30 } }, incidentMake<Snatcher> });
    all.push_back({ "pickpocket", "A hand in the crowd", IncidentSpot::Pavement, incidentzone::busy | incidentzone::homes, 10, 21, incidentsky::dry, 1, true, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "slow", {
        { "undone", "A fiddler played on {street}, and somebody made a good living among his listeners." },
        { "slow", "Saw a pickpocket at work on {street} and could not make up my mind." },
        { "early", "Took a man by the wrist on {street} a moment too soon. He had nothing in it.", 0, W::Rival, "Man with a newspaper", "We have met. You cost me a very good violin concerto. I would like that evening paid for.", 25 },
        { "warned", "Warned a listener on {street} about his pockets, just in time.", 10, W::Thanks, "Mr Pym", "It is you! I have sewn my pocket shut since. I cannot get at my handkerchief, but nobody else can either.", 15 },
        { "back", "Made a pickpocket on {street} turn out his coat. He kept the sandwich.", 20, W::Thanks, "Mrs Abelard", "The purse was my mother's. I have been hoping to meet you with something in my hand.", 20 },
        { "arrest", "Held a pickpocket on {street} until the car came. The fiddler played him off.", 20, W::Word, "The precinct", "Your man had eleven wallets at home. One owner left a reward for whoever it was.", 40 },
        { "share", "Took half of a stolen wallet on {street}. A student has it on film.", 30, W::Rival, "Student", "I still have that film of you and the newspaper man. I do not want much. I have fees to pay.", 35 } }, incidentMake<Pickpocket> });
    all.push_back({ "guitar", "Eleven years on six strings", IncidentSpot::Wall, incidentzone::busy | incidentzone::homes, 12, 21, incidentsky::dry, 1, false, false, 70, 190, IncidentSpot::Wall, 0, "undone", "no", {
        { "undone", "A man sat on {street} beside an empty stool." },
        { "no", "A busker on {street} lost his guitar. I had somewhere to be." },
        { "coins", "Gave ten dollars to a busker on {street} whose guitar was stolen." },
        { "back", "Talked Jonah Reed's guitar out of a thief's hands.", 15, W::Word, "Jonah Reed", "Played the Lantern. They asked for one more, twice. There is a song about brown brogues now, and this is your cut.", 30 },
        { "bought", "Bought Jonah Reed's own guitar back for forty dollars.", 15, W::Word, "Jonah Reed", "Best hat I ever had. Here is your forty, and something for the walk.", 55 },
        { "kept", "Went after a stolen guitar and kept it. I cannot play.", 0, W::Rival, "A friend of Jonah's", "You are the one with the guitar. He cried, you know. He would take money for it now.", 40 } }, incidentMake<StolenGuitar> });
}

} // namespace pm
