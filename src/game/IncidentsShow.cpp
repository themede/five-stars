// People who play to the pavement: a statue with an itch, a choir short of one, a puppet
// booth whose king has lost his hands, a tap dancer and a bet.
#include "IncidentsStage.h"

namespace pm {
namespace {

// He has not moved since noon. There is a fly.
class LivingStatue : public IncidentPlay {
    enum { Stands, Ask, Fly, Guard_, Bows };
    int m_man = 0, m_kid = 0, m_lout = 0, m_hat = 0; float m_still = 0;
    void set() override {
        put(T::Plinth, spot(0, .5f, .4f), m_at.yawOut());
        m_man = cast("Bronze gentleman", Man, prop(0).pos, m_at.yawOut(), A::Stand); who(m_man).up = .42f; does(m_man, EventPose::Signal);
        m_hat = put(T::CoinHat, spot(.1f, -.5f, .2f));
        m_kid = cast("Small critic", Girl, spot(-1.1f, -.7f), m_at.yawIn(), A::Gaze); m_lout = cast("Youth in a hurry", Man, spot(7, -.3f), m_at.yaw() + PI, A::Lean);
    }
    void run() override {
        switch (stage()) {
        case Stands:
            if (near_(m_man, 12) && every(8)) bark(clock() < 8 ? m_kid : m_man, clock() < 8 ? "He is not real. I have looked up his nose." : "...psst...", 3.5f);
            if (!m_paid && press(prop(m_hat).pos, 1.2f, "put a dollar into the hat")) { money(-1); m_paid = true; bark(m_man, "...God bless... do not look at me... go on looking...", 4); }
            if (press(who(m_man).pos, 2.2f, "listen: the statue is whispering", 9)) return go(Ask);
            return;
        case Ask:
            if (first()) {
                say(m_man, "Do not turn your head. There is a fly. On my nose. Since a quarter past three."); say(m_man, "If I move, I am a man in brown paint. If I do not, I shall go mad.");
                ask({ { "fan", "I will wave my hand about, as if I were talking." }, { "tell", "Ladies and gentlemen, the statue has a fly on its nose!" }, { "leave", "A real statue would not mind." } });
            }
            if (picked("fan")) return go(Fly);
            if (picked("tell")) { does(m_man, A::Stand); say(m_man, "Aaah! AAAH! At last! Traitor! Thank you! Traitor!"); say(m_kid, "I KNEW it. Statues do not say traitor."); return end("told"); }
            if (picked("leave")) { say(m_man, "...no... he would not... he has no nerves... he has no rent..."); return end("left"); }
            return;
        case Fly:
            aim("Wave your hand past his nose");
            if (hold(who(m_man).pos, 2.2f, 2.5f, "tell him a story with your hands")) { bark(YOU, "...and the fish was THIS big, and it went THAT way!", 3); return go(Guard_); }
            return;
        case Guard_: {
            // And somebody has seen the hat.
            const Vec3 hat = prop(m_hat).pos;
            if (first()) { walk(m_lout, hat + m_at.along * .7f, 1.3f); bark(m_man, "...better... oh, that is better... who is that...", 4); }
            aim("Somebody is looking at the hat");
            if (press(who(m_lout).pos, 2.6f, "stand between him and the hat")) { halt(m_lout); face(m_lout, YOU); say(m_lout, "What? I was counting it. For him."); say(m_man, "...BOO!"); flee(m_lout, 5, 120); say(m_kid, "He MOVED! He moved for the thief! That is the best statue in the world!"); return go(Bows); }
            if (arrived(m_lout) && clock() > 3) { prop(m_hat).here = false; bark(m_lout, "Ta, statue!", 2); flee(m_lout, 5.4f, 140); say(m_man, "...my hat... my HAT! Stop! Oh, what is the use, I am standing on a box."); return end("hat"); }
            return;
        }
        case Bows:
            if (first()) { does(m_man, A::Bow); face(m_man, YOU); say(m_man, "Six years on this box, and nobody has ever stood in front of my hat. In front of ME, yes, for the photograph."); say(m_man, "Take this. And now I must be bronze again. The five o'clock people are coming."); }
            if (!talking()) { does(m_man, EventPose::Signal); turn(m_man, m_at.yawOut()); end("saved"); }
            return;
        }
    }
    bool m_paid = false;
};

// Three of them. It is written for four, and the fourth has married.
class StreetChoir : public IncidentPlay {
    enum { Sings, Ask, Beat, End_ };
    int m_s[3] = {}; int m_hits = 0, m_beats = 0; float m_last = 0;
    void set() override {
        static const char* const n[3] = { "First tenor", "Second tenor", "Baritone" };
        for (int i = 0; i < 3; ++i) m_s[i] = cast(n[i], Man, spot(-.9f + .8f * (float)i, .7f - .12f * (float)(i % 2)), m_at.yawOut(), A::Talk);
        put(T::CoinHat, spot(0, -.5f, .2f));
    }
    void run() override {
        switch (stage()) {
        case Sings:
            if (near_(m_s[1], 18)) hum(V::Organ, who(m_s[1]).pos, .5f);
            if (near_(m_s[1], 14) && every(7)) { static const char* const v[] = { "Oh, the lamps come on in Orchard Street...", "...and nobody goes home...", "(There is a hole here. That was Eddie.)" }; const int i = (int)(clock() / 7) % 3; bark(m_s[i], v[i], 4); }
            if (press(m_s[1], "listen to the hole in the song", 2.6f)) return go(Ask);
            return;
        case Ask:
            if (first()) {
                for (int i : m_s) face(i, YOU);
                say(m_s[0], "You hear it, do you not? It is written for four."); say(m_s[2], "Eddie got married. She sings too. They sing at each other."); say(m_s[1], "We need a bass. He has one word. The word is 'doom'. Can you say 'doom'?");
                ask({ { "doom", "Doom." }, { "high", "Doom!" }, { "no", "Not in public." } });
            }
            if (picked("doom")) { say(m_s[0], "Did you hear that? That went into my shoes."); return go(Beat); }
            if (picked("high")) { say(m_s[2], "That was a doom with a hat on. Lower. You will find it on the way."); return go(Beat); }
            if (picked("no")) { say(m_s[1], "Everything is in public. That is what a street is."); return end("no"); }
            return;
        case Beat: {
            aim("Say 'doom' on the beat: F when they breathe in");
            // Eight of them, one every second and a half; they lean in just before.
            const float beat = 1.5f, u = std::fmod(clock(), beat) / beat;
            m_moment = u > .55f ? 1.0f : 0.0f;
            hum(V::Organ, who(m_s[1]).pos, .6f, 1);
            for (int i : m_s) does(i, m_moment > .5f ? A::Clap : A::Talk);
            if (press(who(m_s[1]).pos, 3.0f, m_moment > .5f ? "doom  - now!" : "doom", 105)) {
                if (clock() - m_last > .5f) { m_last = clock(); if (m_moment > .5f) { ++m_hits; bark(YOU, "Doom.", .9f); noise(V::Buckets, who(m_s[1]).pos, .6f, .4f); } else bark(m_s[2], "Early! A doom comes late!", 1.4f); }
            }
            if (every(beat)) ++m_beats;
            if (every(6)) { static const char* const v[] = { "Oh, the lamps come on in Orchard Street,", "and nobody goes home,", "for the moon has got the evening off", "and left us here alone." }; bark(m_s[(int)(clock() / 6) % 3], v[(int)(clock() / 6) % 4], 5); }
            if (m_hits >= 8 || m_beats > 22) return go(End_);
            return;
        }
        case End_:
            if (first()) {
                for (int i : m_s) does(i, m_hits >= 8 ? A::Clap : A::Stand);
                if (m_hits >= 8) { say(m_s[0], "Four! We were four! There were people! They stood in the rain that was not there!"); say(m_s[1], "Quarter of the hat. That is the rule. Eddie always bought pie with his."); }
                else { say(m_s[2], "It was a doom. It was several dooms. They were all by themselves."); say(m_s[1], "Practise. In the bath. Everything is a doom, in the bath."); }
            }
            if (!talking()) end(m_hits >= 8 ? "four" : "bath");
            return;
        }
    }
    void dropped() override { end(m_hits >= 4 ? "bath" : "no"); }
};

// The puppeteer has the king on one hand. The dragon needs a hand too.
class PuppetShow : public IncidentPlay {
    enum { Waits, Ask, Act1, Act2, Act3, Applause };
    int m_man = 0, m_kid[4] = {}; int m_laugh = 0;
    void set() override {
        put(T::PuppetBooth, m_at.p(0, m_at.toWall - .5f), m_at.yawOut());
        m_man = cast("Old Matteo", Man, m_at.p(1.5f, m_at.toWall - .4f), m_at.yawOut(), A::OnHips);
        for (int i = 0; i < 4; ++i) m_kid[i] = cast(i == 0 ? "Front row" : i == 1 ? "Girl with a lolly" : i == 2 ? "Boy who knows it all" : "The smallest", i % 2 ? Girl : Boy, spot(-1.2f + .75f * (float)i, -.45f), m_at.yawIn(), i == 3 ? A::Clap : A::Gaze);
    }
    void run() override {
        const Vec3 stand = m_at.p(-.2f, m_at.toWall - 1.35f);
        struct Act { const char* king; const char* q; const char* funny; const char* flat; const char* bold; const char* laugh; const char* yawn; };
        static const Act act[3] = {
            { "I am the King, and I am looking for a DRAGON!", "(What does the dragon say?)", "Have you tried under your crown?", "I am here.", "Roar.", "Under his CROWN! It is UNDER his CROWN!", "That is not a dragon. That is a man saying things." },
            { "Fight me, beast! Or I shall tell your mother!", "(And the dragon?)", "Not my mother! She is a DRAGON!", "All right, let us fight.", "I have no mother.", "His mother is a DRAGON! Of COURSE she is!", "Oh. Now it is sad." },
            { "I have won! Hm. What does one do with a dragon, when one has won?", "(Last line. Make it good.)", "One toasts cheese.", "One lets him go.", "One cries.", "CHEESE! CHEESE! CHEESE!", "They always let him go." } };
        auto play = [&](int n, int next) {
            const Act& a = act[n];
            if (first()) { say(m_man, a.king); bark(m_man, a.q, 4); if (dice(2)) ask({ { "funny", a.funny }, { "flat", a.flat }, { "bold", a.bold } }); else ask({ { "bold", a.bold }, { "flat", a.flat }, { "funny", a.funny } }); }
            if (picked("funny")) { ++m_laugh; say(YOU, a.funny); say(m_kid[n], a.laugh); for (int k : m_kid) does(k, EventPose::Cheer); noise(V::Playground, who(m_kid[1]).pos, .8f, 2); go(next); }
            else if (picked("flat") || picked("bold")) { say(YOU, picked("flat") ? a.flat : a.bold); say(m_kid[2], a.yawn); for (int k : m_kid) does(k, A::Gaze); go(next); }
        };
        switch (stage()) {
        case Waits:
            if (near_(m_man, 14) && every(8)) bark(clock() < 8 ? m_kid[0] : m_man, clock() < 8 ? "When does the dragon come? You said that the dragon was putting on his shoes!" : "One small moment! The dragon has... a dragon's troubles!", 4);
            if (press(m_man, "ask what is the matter")) return go(Ask);
            return;
        case Ask:
            if (first()) {
                face(m_man, YOU);
                say(m_man, "My wife is the dragon. My wife is at the dentist. I have two hands: the king, and the king's horse."); say(m_man, "You need not be good. You need only be green. Here, he goes over the fingers.");
                ask({ { "yes", "I was born to be a dragon." }, { "money", "Tell them that the dragon has gone on holiday." }, { "no", "Children frighten me." } });
            }
            if (picked("yes")) { give(T::Puppet, YOU, H::Hand); say(m_man, "Behind the cloth! Quickly! Knees bent! Think of fire!"); return go(Act1); }
            if (picked("money")) { say(m_man, "Children! The dragon has gone to the sea!"); say(m_kid[2], "Dragons cannot swim."); say(m_kid[3], "Then he will drown!"); return end("sea"); }
            if (picked("no")) { say(m_man, "They frighten me also. One gets used to it, as with the sea."); return end("sea"); }
            return;
        case Act1:
            if (!m_in) { there(stand, 1, "Go behind the booth's cloth"); if (nearSpot(stand, 1.7f)) { m_in = true; go(Act1); } return; }
            play(0, Act2); return;
        case Act2: play(1, Act3); return;
        case Act3: play(2, Applause); return;
        case Applause:
            if (first()) {
                for (int k : m_kid) does(k, m_laugh >= 2 ? EventPose::Cheer : EventPose::Folk);
                if (m_laugh >= 2) { say(m_kid[3], "AGAIN!"); say(m_man, "Again! They have never said 'again'! They say 'is it over'!"); say(m_man, "My wife will be jealous. She has never used the crown."); }
                else { say(m_kid[1], "Is it over?"); say(m_man, "It is over, my angels. Tell your mothers that it was educational."); say(m_man, "You were green. That was all that I asked for."); }
            }
            if (!talking()) end(m_laugh >= 2 ? "again" : "green");
            return;
        }
    }
    bool m_in = false;
};

// He says that nobody in the street can dance. He says it in very good shoes.
class TapDare : public IncidentPlay {
    enum { Taps, Ask, Copy, Result };
    int m_man = 0, m_crowd[3] = {}; int m_round = 0, m_score = 0; bool m_bet = false;
    void set() override {
        m_man = cast("Slim Willoughby", Man, spot(0, .5f), m_at.yawOut(), A::Dance); put(T::Radio, spot(1.5f, .8f, .2f), m_at.yawOut()); put(T::CoinHat, spot(-1.0f, .5f, .2f));
        for (int i = 0; i < 3; ++i) m_crowd[i] = cast(i == 0 ? "Man with a paper" : i == 1 ? "Lady with bags" : "Errand girl", i == 0 ? Man : i == 1 ? Woman : Girl, spot(-1.6f + 1.5f * (float)i, -.9f), m_at.yawIn(), i == 1 ? A::Bags : A::Clap);
    }
    void run() override {
        // Four steps, said by what they sound like; he who can repeat them can dance them.
        static const char* const step[4] = { "tick-a-tack", "shuffle-ball-stop", "slap, slap, turn", "heel, toe, heel" };
        if (stage() < Result && near_(m_man, 30)) hum(V::Buckets, who(m_man).pos, .5f);
        switch (stage()) {
        case Taps:
            if (near_(m_man, 14) && every(7)) bark(m_man, clock() < 7 ? "Nobody walks like that any more! Look at you all! You walk like luggage!" : "I have a ten-dollar bill here that says nobody in this street has feet!", 4);
            if (press(m_man, "show him that you have feet", 2.5f)) return go(Ask);
            return;
        case Ask:
            if (first()) { face(m_man, YOU); say(m_man, "Feet! I see two of them! Listen: I do it, you do it. Two out of three, and my ten is your ten."); ask({ { "bet", "And if not, my ten is your ten." }, { "fun", "No money. Only feet." }, { "no", "These are walking feet." } }); }
            if (picked("bet") || picked("fun")) { m_bet = picked("bet"); return go(Copy); }
            if (picked("no")) { say(m_man, "Walking feet! Somebody bury this man, he has the feet for it!"); return end("no"); }
            return;
        case Copy: {
            if (first()) {
                m_a = dice(4); do m_b = dice(4); while (m_b == m_a);
                char b[128]; std::snprintf(b, sizeof b, "Listen: %s, and then: %s! You!", step[m_a], step[m_b]);
                does(m_man, A::Dance); noise(V::Clatter, who(m_man).pos, .6f, 1.5f, 1); say(m_man, b);
                m_one = true;
                ask({ { "0", step[0] }, { "1", step[1] }, { "2", step[2] }, { "3", step[3] } });
            }
            for (int i = 0; i < 4; ++i) {
                static const char* const key[4] = { "0", "1", "2", "3" };
                if (!picked(key[i])) continue;
                noise(V::Clatter, m_feed.player, .7f, .8f, i);
                if (m_one) { m_one = false; m_ok = i == m_a; bark(YOU, step[i], 1.2f); ask({ { "0", step[0] }, { "1", step[1] }, { "2", step[2] }, { "3", step[3] } }); return; }
                m_ok = m_ok && i == m_b; m_score += m_ok; ++m_round; bark(YOU, step[i], 1.2f);
                say(m_man, m_ok ? (m_round == 1 ? "He has FEET! They are attached to EARS!" : "Again! Who taught you? Nobody? Nobody taught me either!") : "That was a man falling down stairs! But with feeling!");
                bark(m_crowd[m_round % 3], m_ok ? "Go on, coat! Show him!" : "Oh dear.", 3);
                return go(m_round >= 3 ? Result : Copy);
            }
            return;
        }
        case Result:
            if (first()) {
                for (int c : m_crowd) does(c, A::Clap);
                if (m_score >= 2) { if (m_bet) money(10); say(m_man, "Beaten! On my own pavement! By a pair of walking shoes!"); say(m_man, m_bet ? "Ten dollars. I have carried that bill for four years. I shall miss it." : "No money, he said. Then take my hand. It is worth less, but I have had it longer."); }
                else { if (m_bet) money(-10); say(m_man, "Do not be sad. You have a great future in standing."); say(m_crowd[2], "I liked the falling."); }
            }
            if (!talking()) end(m_score >= 2 ? "feet" : "stand");
            return;
        }
    }
    int m_a = 0, m_b = 0; bool m_one = true, m_ok = false;
};
} // namespace

void incidentsShow(IncidentInfos& all) {
    using W = IncidentAfter;
    all.push_back({ "statue", "The fly", IncidentSpot::Pavement, incidentzone::any, 10, 20, incidentsky::dry, 1, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "left", {
        { "undone", "There was a statue on {street} yesterday, and today there is not." },
        { "left", "Left a bronze gentleman on {street} alone with his fly." },
        { "told", "Told {street} about the fly on the statue's nose. Statues do not say traitor." },
        { "hat", "Helped a statue on {street} with his fly. Then somebody took his hat.", 0, W::Word, "Bronze gentleman", "A stoker brought the hat back. He said that a statue shouted at him in his dreams. All is well. I have a net now." },
        { "saved", "Stood between a thief and a statue's hat on {street}.", 8, W::Thanks, "Bronze gentleman", "It is I! In colour! You do not know me with a face. I have been given the museum steps, thanks to that BOO. Here.", 20 } }, incidentMake<LivingStatue> });
    all.push_back({ "choir", "Doom", IncidentSpot::Pavement, incidentzone::any, 15, 23, incidentsky::dry, 1, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "no", {
        { "undone", "Three men sang on {street}. There was a hole in the song." },
        { "no", "Would not say 'doom' in public on {street}." },
        { "bath", "Sang bass on {street}. I am to practise in the bath.", 2 },
        { "four", "Was the fourth man in the song on {street}. The word is 'doom'.", 12, W::Word, "Three tenors, one of them a baritone", "Eddie is back! She threw him out for humming! We are five now, and we have a wedding on Sunday: your part of it, in advance.", 20 } }, incidentMake<StreetChoir> });
    all.push_back({ "puppets", "The dragon is at the dentist", IncidentSpot::Wall, incidentzone::any, 10, 18, incidentsky::dry, 1.1f, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "sea", {
        { "undone", "Four children on {street} were waiting for a dragon." },
        { "sea", "The dragon of {street} has gone to the sea. He cannot swim." },
        { "green", "Was a dragon on {street}. I was green, and that was all that was asked.", 5 },
        { "again", "Was a dragon on {street}. They said 'again'.", 10, W::Thanks, "Old Matteo", "My wife has two teeth fewer and does your voice! She says 'one toasts cheese' to the baker! Sit in front next time, this is your wage.", 20 } }, incidentMake<PuppetShow> });
    all.push_back({ "tap", "You walk like luggage", IncidentSpot::Pavement, incidentzone::busy | incidentzone::homes, 12, 22, incidentsky::dry, 1, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "no", {
        { "undone", "A man on {street} said that we all walk like luggage. He may be right." },
        { "no", "Have walking feet. It was said aloud on {street}." },
        { "stand", "Danced on {street}, like a man falling down stairs, with feeling." },
        { "feet", "Beat Slim Willoughby at his own steps on {street}.", 0, W::Rival, "Slim Willoughby", "My knees heard about it. My KNEES. Everybody asks for the fellow in the coat. Buy an old man a new pair of heels.", 15 } }, incidentMake<TapDare> });
}

} // namespace pm
