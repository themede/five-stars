// What begins at the wheel: a hand at the kerb and somebody who must get somewhere.
#include "IncidentsStage.h"

namespace pm {
namespace {

// Between Second Avenue and the hospital. The contractions keep better time than the lights.
class Labour : public IncidentPlay {
    enum { Waves, Aboard_, Drive_, Arrive };
    int m_her = 0, m_him = 0, m_nurse = 0;
    float m_shaken = 0; bool m_bumped = false;
    void set() override {
        m_her = cast("Anna", Woman, kerb(.4f), m_at.yawOut(), A::OnHips);
        m_him = cast("Theo", Man, kerb(-.5f), m_at.yawOut(), A::Stand);
        does(m_him, EventPose::Signal);
        m_nurse = cast("Porter", Man, m_to.at, m_to.yawOut(), A::ArmsFolded);
        m_leash = 80;
    }
    void run() override {
        switch (stage()) {
        case Waves:
            if (nearSpot(who(m_her).pos, 45) && every(5)) bark(m_him, clock() < 5 ? "STOP! Please! A baby! Not me! Her!" : "Four cabs! Four! One of them waved!", 4);
            if (there(m_at.road, 9, "Somebody at the kerb needs a car", true)) {
                engage();
                say(m_him, "Thank you! Thank you! She is having it! We are having it! She more than I!");
                return go(Aboard_);
            }
            return;
        case Aboard_: {
            aim("Wait until they are both in");
            const bool a = board(m_her), b = board(m_him);
            if (a && b) {
                limit(clampf(lengthXZ(m_to.road - m_at.road) / 5.5f + 45, 70, 200));
                say(m_her, "The hospital. {to}. And if he says breathe once more, put him out.");
                return go(Drive_);
            }
            return;
        }
        case Drive_: {
            const bool arrived_ = there(m_to.road, 11, "To the hospital, {to}. Quickly and gently", true);
            // She notices every kerb.
            const float v = lengthXZ(m_feed.velocity);
            if (first()) m_shaken = v;
            m_shaken = damp(m_shaken, v, 6, m_dt);                       // hard braking leaves it a metre a second behind, a kerb two and more
            if (std::fabs(v - m_shaken) > 2.1f) { if (!m_bumped) bark(m_her, "THAT was a kerb! I felt his HEAD!", 3); m_bumped = true; }
            static const char* const talk[] = { "Breathe, Anna!", "I AM breathing, Theo! What do you think I have been doing for thirty years?", "If it is a boy, we will call him after you. What is your name? No, do not tell us, drive!", "I have packed the bag. I have packed... I have packed the cat's bag.",
                                                "They are three minutes apart. Or my watch has stopped.", "It is an impatient child. It has that from your mother.", "Is that red? Is that a red? Anna, do not look, it is a red." };
            if (every(7.5f) && !first() && !talking()) { const int i = (int)(clock() / 7.5f) % 7; say(i == 1 || i == 5 ? m_her : m_him, talk[i]); }
            if (arrived_) return go(Arrive);
            if (late()) {
                noLimit();
                say(m_her, "Stop the car. No. Do not stop the car. It is here. IT IS HERE.");
                say(m_him, "It is a girl! She is purple! Is she supposed to be purple?");
                say(m_her, "She is perfect. Turn the heating up, and get to {to}, there is no hurry any more.");
                return go(Drive_ + 10);
            }
            return;
        }
        case Drive_ + 10:
            if (there(m_to.road, 11, "To the hospital with all three, {to}", true)) return go(Arrive + 10);
            return;
        case Arrive:
        case Arrive + 10:
            if (first()) {
                noLimit(); { Vec3 a = m_to.at + m_to.along * .7f, b = m_to.at - m_to.along * .7f; m_ground->settle(a, .3f, 2); m_ground->settle(b, .3f, 2); alight(m_her, a); alight(m_him, b); } face(m_nurse, m_her);
                if (stage() == Arrive) { bark(m_nurse, "I have the chair! Which of you is it?", 3); say(m_him, "We are here! In time! I am going to faint in time!"); say(m_her, "Thank him, Theo, then faint."); say(m_him, "Take this. It was for the cab. All four cabs."); }
                else { bark(m_nurse, "Three? The telephone said two!", 3); say(m_him, "She was born in your car! I will pay for the seat! I will pay for the car!"); say(m_her, "Her name is Avenue. No, it is not, Theo. It is not."); }
            }
            aim("");
            if (!talking()) end(stage() == Arrive ? (m_bumped ? "bumpy" : "time") : "born");
            return;
        }
    }
    void dropped() override {
        for (int i : { m_her, m_him }) if (who(i).aboard) { who(i).aboard = false; who(i).here = false; }
        end("left");
    }
};

// A low car, a high laugh. First to the next quarter.
class RaceDare : public IncidentPlay {
    enum { Dare, Count_, Race, Result };
    int   m_kid = 0, m_car = 0;
    float m_v = 0, m_his = 0, m_need = 0;
    bool  m_won = false, m_gone = false;
    void set() override {
        Vec3 r = m_at.road; r.y = 0;
        m_car = put(T::SportCar, r, m_at.roadYaw);
        m_kid = cast("Dezi", Man, kerb(-.4f), m_at.yawOut(), A::ArmsFolded);
        m_leash = 90;
    }
    void run() override {
        IncidentProp& car = prop(m_car);
        const Vec3 d = nykit::heading(m_at.roadYaw);
        switch (stage()) {
        case Dare:
            if (nearSpot(car.pos, 40) && every(8)) bark(m_kid, clock() < 8 ? "Nice car! Does it also go forwards?" : "My grandmother has that one. Hers is faster. She is ninety.", 4);
            if (there(car.pos - d * 7, 9, "Somebody by a low car is laughing at yours", true)) {
                engage(); face(m_kid, YOU);
                say(m_kid, "Forty dollars says I am {to} before you have found second gear.");
                return go(Dare + 10);
            }
            return;
        case Dare + 10:
            if (first()) ask({ { "race", "Forty. Get in." }, { "wise", "Forty says you get there at all with those tyres." }, { "no", "I like my licence." } });
            if (picked("race")) return go(Count_);
            if (picked("no")) { say(m_kid, "It is a nice licence. Frame it."); return end("no"); }
            if (picked("wise")) {
                say(m_kid, "What is wrong with my... oh. Oh, that is the wire. I can see the wire.");
                say(m_kid, "I was going to take the bridge tonight. With my sister in it.");
                say(m_kid, "All right. You win. No race. Do not tell anybody that you were right."); return end("wise");
            }
            return;
        case Count_:
            aim("Ready...");
            if (first()) { straight(m_kid, car.pos + m_at.in * 1.2f, 2.4f); noise(V::Vehicle, car.pos, 1, 5); }
            if (arrived(m_kid)) who(m_kid).here = false;
            if (clock() > 1.5f && clock() - m_dt <= 1.5f) bark(STRANGER, "Three!", 1);
            if (clock() > 2.6f && clock() - m_dt <= 2.6f) bark(STRANGER, "Two!", 1);
            if (clock() > 3.7f) {
                bark(STRANGER, "I never liked one!", 2); noise(V::Horn, car.pos, 1, .7f);
                m_patient = true;                                                    // from here on the clock decides
                m_need = lengthXZ(m_to.road - m_at.road) * 1.35f;                     // round the corners, not through them
                return go(Race);
            }
            return;
        case Race: {
            // Out of sight he drives in the head only: about as well as people do who have to stop for lorries.
            m_v = std::min(17.0f, m_v + 6 * m_dt);
            m_his += 9.2f * m_dt;
            if (!m_gone) {
                const Vec3 next = car.pos + d * (m_v * m_dt);
                if (m_ground->paved(next + d * 3)) m_gone = true; else car.pos = next;
            }
            if (!nearSpot(car.pos, 110)) car.here = false;
            if (every(11) && !first()) { static const char* const taunt[] = { "I see you in my mirror! You look small!", "They have closed a lane! They cannot close a lane!", "A milk van! Get out of the way, milk!", "I can smell the forty dollars!" }; bark(STRANGER, taunt[(int)(clock() / 11) % 4], 3); }
            limit(std::max(.1f, (m_need - m_his) / 9.2f));
            if (there(m_to.road, 13, "Be there before Dezi: {to}", true)) { m_won = m_his < m_need; return go(Result); }
            if (m_his >= m_need && !m_won) { bark(STRANGER, "Here! I am here! Where are you? Hello?", 4); noLimit(); m_his = m_need = 1e9f; return go(Result); }
            return;
        }
        case Result:
            if (first()) {
                noLimit();
                if (m_won) { money(40); say(STRANGER, "You were parked already? You were sitting there? Reading?"); say(STRANGER, "Take the forty. I am going to say that I had a flat. Two flats."); }
                else { money(-40); say(STRANGER, "Forty, please. Do not be sad. Somebody has to come second, and there were only two of us."); }
            }
            if (!talking()) end(m_won ? "won" : "beaten");
            return;
        }
    }
    void dropped() override { end("no"); }
};

// The fare got out at the light and ran. The cabbie has bad knees and a good memory.
class UnpaidTaxi : public IncidentPlay {
    enum { Chance, Chase, Caught, Back };
    int m_cabbie = 0, m_man = 0;
    float m_breath = 0; int m_paid = 0;
    void set() override {
        Vec3 r = m_at.road; r.y = 0;
        put(T::Taxi, r, m_at.roadYaw);
        m_cabbie = cast("Osman", Man, kerb(-.7f), m_at.yaw(), A::OnHips);
        m_man = cast("Man in a dinner jacket", Man, kerb(.9f), m_at.yaw(), A::Stand);
    }
    void run() override {
        switch (stage()) {
        case Chance:
            if (!near_(m_cabbie, 20)) return;
            bark(m_cabbie, "Twenty-six dollars! From the airport! With the singing! Come back!", 5);
            does(m_cabbie, EventPose::Shout); flee(m_man, 4.7f, 220);
            return go(Chase);
        case Chase:
            there(who(m_man).pos, 1, "The man in the dinner jacket has not paid his cab");
            m_breath += m_dt; who(m_man).pace = 4.7f - 1.5f * saturate(m_breath / 26);
            if (!who(m_man).walking()) flee(m_man, 3.6f, 120);
            if (near_(m_man, 12) && clock() > 1.5f && lengthXZ(m_feed.velocity) > 2.2f) engage();
            if (every(8) && !first()) bark(m_man, clock() < 10 ? "I have a train! I have a wedding!" : "These are rented shoes!", 3);
            if (press(m_man, "tap him on the shoulder", 2)) return go(Caught);
            if (!near_(m_man, 48) && clock() > 5) { leave(m_man, 3); end(engaged() ? "lost" : "undone"); }
            return;
        case Caught:
            if (first()) {
                halt(m_man); face(m_man, YOU);
                say(m_man, "You have caught me. I sing at weddings. I was to sing at one an hour ago.");
                say(m_man, "They pay afterwards. I have two dollars and a carnation.");
                ask({ { "pay", "I will lend you the fare. Go and sing." }, { "back", "Then you will tell him that yourself." }, { "sing", "Sing. Now. If you are good, I pay." } });
            }
            if (picked("pay")) { m_paid = 1; money(-26); say(m_man, "You are a prince. What do you like? Waltzes? I will put your name into a waltz."); leave(m_man, 3.6f); return go(Back); }
            if (picked("sing")) { m_paid = 2; money(-26); does(m_man, A::Bow); say(m_man, "Oh, the moon came down to Delancey, and it asked me for a light..."); say(YOU, "Stop. That is good. That is really good. Go."); does(m_man, A::Stand); leave(m_man, 3.6f); return go(Back); }
            if (picked("back")) { m_paid = 3; say(m_man, "He will shout. He has a tenor's shout, have you noticed?"); follow(m_man, 1.5f, 4); return go(Back); }
            return;
        case Back:
            there(who(m_cabbie).pos, 1, m_paid == 3 ? "Take the singer back to the cab" : "Take Osman his fare");
            if (first()) does(m_cabbie, A::ArmsFolded);
            if (!asked() && press(m_cabbie, m_paid == 3 ? "let them talk it over" : "pay the fare")) {
                face(m_cabbie, YOU);
                if (m_paid != 3) { say(m_cabbie, "From your own pocket? For that nightingale?"); say(m_cabbie, "He sang all the way from the airport. I will be honest: I drove slowly."); return end(m_paid == 2 ? "song" : "lent"); }
                face(m_cabbie, m_man); face(m_man, m_cabbie);
                say(m_cabbie, "You! With the high C on the bridge!");
                say(m_man, "You noticed the C? Nobody ever notices the C.");
                say(m_cabbie, "I sing in the baths' choir. We have no tenor. We have a plumber who shouts.");
                say(m_man, "When do you practise?");
                say(m_cabbie, "Tuesdays. Get in. I will take you to your wedding. The meter is off. It was never on. Get in!");
                return end("choir");
            }
            return;
        }
    }
};

// The doors open at eight, his trumpet is inside, and so is the only key.
class LockedOut : public IncidentPlay {
    enum { Stands, Ask, Fetch, Window_, Back, Play };
    int m_man = 0, m_aunt = 0, m_key = 0;
    bool m_have = false;
    void set() override {
        m_man = cast("Lyle Banner", Man, wall(0), m_at.yawOut(), A::Phone);
        m_aunt = cast("Aunt Cordelia", Woman, m_to.at + m_to.in * (m_to.toWall - .1f), m_to.yawOut(), A::Sweep);
        put(T::MusicStand, m_at.p(1.0f, m_at.toWall - .1f), m_at.yawOut());
    }
    void run() override {
        switch (stage()) {
        case Stands:
            if (near_(m_man, 13) && every(8)) bark(m_man, clock() < 8 ? "She is in there. I can hear her not being played." : "Forty people are coming to hear a man hum.", 4);
            if (press(m_man, "ask what is wrong")) return go(Ask);
            return;
        case Ask:
            if (first()) {
                face(m_man, YOU);
                say(m_man, "My trumpet is behind this door, my key is behind this door, and at eight I am in front of it.");
                say(m_man, "Aunt Cordelia has the other key. {to}. She does not hold with telephones.");
                ask({ { "run", "I will get the key. What do I say to her?" }, { "kick", "Shall we lean on the door together?" }, { "hum", "Hum, then. People love an artist in trouble." } });
            }
            if (picked("run")) { say(m_man, "Say that Lyle sent you, and that the plum jam was excellent. It is important about the jam."); limit(230); return go(Fetch); }
            if (picked("kick")) return go(Window_);
            if (picked("hum")) { say(m_man, "They will throw things. Soft things, if I am lucky. Well. Mi, mi, mi."); return end("hum"); }
            return;
        case Window_:
            aim("Lean on the door together, on three");
            if (first()) { bark(m_man, "On three. One. Two...", 3); face(m_man, YOU); }
            if (hold(m_at.p(.4f, m_at.toWall), 2.0f, 2.5f, "push with your shoulder")) {
                noise(V::Clatter, m_at.p(0, m_at.toWall), 1.2f, 1.4f);
                say(m_man, "It is open! And it is off! It is lying in the hall like a carpet!");
                say(STRANGER, "LYLE BANNER! WHAT WAS THAT?");
                say(m_man, "That is the landlady. Go. I will tell her that it was art. Go!");
                return end("door");
            }
            return;
        case Fetch:
            there(who(m_aunt).pos, 1, "Get the key from Aunt Cordelia, {to}");
            if (!asked() && press(m_aunt, "say that Lyle sent you")) {
                does(m_aunt, A::ArmsFolded); face(m_aunt, YOU);
                say(m_aunt, "Lyle! He sends people. And what did he say about the jam?");
                ask({ { "good", "That the plum jam was excellent." }, { "truth", "He told me to say it was excellent." }, { "what", "What jam?" } });
            }
            if (picked("good")) { say(m_aunt, "It was quince. He has not opened it. Here is the key, and here is another jar, and tell him I will ask questions."); m_have = true; }
            if (picked("truth")) { say(m_aunt, "Ha! An honest one, in a family of trumpets. Here is the key. Keep some of the jam yourself."); m_have = true; }
            if (picked("what")) { say(m_aunt, "I see. I see how it is. Here is the key. It was a very good jam."); m_have = true; }
            if (m_have) { m_key = give(T::KeyRing, YOU, H::Hand); return go(Back); }
            return;
        case Back:
            there(who(m_man).pos, 1, "Take Lyle the key before eight");
            if (!press(m_man, "give him the key")) return;
            pass(m_key, m_man, H::Hand); face(m_man, YOU);
            if (late()) { say(m_man, "They have gone home. One stayed. She says that she likes to hear a man open a door."); say(m_man, "So I will play for one. It is the right number, sometimes."); return end("one"); }
            say(m_man, "You have it! And jam! It was quince, was it not? It was quince.");
            return go(Play);
        case Play:
            if (first()) { does(m_man, EventPose::Trumpet); who(m_man).prop = EventThing::Trumpet; face(m_man, IncidentActor::kAhead); turn(m_man, m_at.yawOut()); }
            hum(V::Sax, who(m_man).pos, .9f, 1);
            if (clock() > 3 && clock() - m_dt <= 3) { say(YOU, "He plays eight bars on the doorstep, for the key."); }
            if (clock() > 7) { say(m_man, "That one is called 'Quince'. It is new. It is as old as you are here."); end("show"); }
            return;
        }
    }
    void dropped() override { end("hum"); }
};
} // namespace

void incidentsRides(IncidentInfos& all) {
    using W = IncidentAfter;
    all.push_back({ "labour", "Four cabs, and one of them waved", IncidentSpot::Kerb, incidentzone::any, 0, 24, incidentsky::any, 1.6f, false, true, 170, 330, IncidentSpot::Kerb, 0, "undone", "left", {
        { "undone", "Two people waved at me on {street}. I thought that they were waving at somebody else.", 0 },
        { "left", "Did not get Anna and Theo to the hospital. Somebody else will have.", 0, W::Word, "Theo", "It is a boy. A baker brought us, in his van. She smelled of rolls for a week, he still does." },
        { "time", "Drove Anna to the hospital in time and without a bump.", 45, W::Word, "Anna and Theo", "A girl! Seven pounds! She sleeps only in cars. It is your fault. Her grandfather sends this for the driver.", 40 },
        { "bumpy", "Drove Anna to the hospital in time. She mentioned the kerbs.", 30, W::Word, "Anna and Theo", "A boy! Seven pounds, and he hiccups. We say: that was the kerb. This is from his grandfather.", 25 },
        { "born", "A girl was born on my back seat on the way to the hospital.", 40, W::Thanks, "Theo", "There you are! She is a week old. We call her by her real name, and in the evenings Avenue. This is for the seat.", 45 } }, incidentMake<Labour> });
    all.push_back({ "race", "Does it also go forwards?", IncidentSpot::Kerb, incidentzone::any, 18, 4, incidentsky::dry, 1.2f, true, true, 200, 340, IncidentSpot::Kerb, 0, "undone", "no", {
        { "undone", "A young man by a low car on {street} laughed at my car." },
        { "no", "Would not race a boy called Dezi." },
        { "wise", "Showed Dezi the wire in his tyres on {street}.", 0, W::Thanks, "Dezi", "New ones! All four! The man said another week and... well. My sister made me promise to find you. She chose the card.", 30 },
        { "won", "Beat Dezi to the next quarter. He says that he had two flats.", 0, W::Rival, "Dezi", "Two flats! I had two flats! Give me my forty back, or at least a coffee and half of it.", 20 },
        { "beaten", "Dezi beat me across town. There were only two of us." } }, incidentMake<RaceDare> });
    all.push_back({ "taxi", "The high C on the bridge", IncidentSpot::Kerb, incidentzone::any, 11, 24, incidentsky::any, 1, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "lost", {
        { "undone", "A cabbie on {street} shouted after a dinner jacket." },
        { "lost", "Lost a man in a dinner jacket on {street}. He ran well, for rented shoes." },
        { "lent", "Paid a singer's fare on {street} so that he could get to a wedding.", 0, W::Word, "A singer", "They danced until four. Your twenty-six, and a piece of the cake money. The waltz has your name in it, nearly.", 40 },
        { "song", "Paid twenty-six dollars for one line of a song on {street}. It was worth it.", 0, W::Word, "A singer", "I finished it. 'The moon came down to Delancey' is on a record! This is the first cheque. Well, a corner of the first cheque.", 45 },
        { "choir", "Brought a singer back to his cabbie on {street}. The baths' choir has a tenor.", 15, W::Thanks, "Osman", "We have won a cup! A small cup! The plumber turns the pages now. Take this, from all fourteen of us.", 25 } }, incidentMake<UnpaidTaxi> });
    all.push_back({ "lockedout", "Aunt Cordelia's jam", IncidentSpot::Wall, incidentzone::homes | incidentzone::busy, 17, 21, incidentsky::dry, 1.1f, false, false, 90, 200, IncidentSpot::Wall, 0, "undone", "hum", {
        { "undone", "A man was listening at his own door on {street}." },
        { "hum", "Lyle Banner had to hum his concert on {street}." },
        { "door", "Took a door off its hinges on {street}, for music.", 0, W::Rival, "The landlady", "So you are the shoulder! That door was older than the mayor. Twenty dollars and I will say no more. I will say a little more.", 20 },
        { "one", "Brought Lyle Banner his key too late. He played for one.", 0, W::Word, "Lyle Banner", "We are engaged. The one who stayed. She says that she liked how I opened the door. You did that.", 10 },
        { "show", "Got Lyle Banner's key from Aunt Cordelia, and heard a tune called 'Quince'.", 20, W::Word, "Lyle Banner", "Forty came, sixty stayed. Aunt Cordelia sat in front and told everybody about the jam. This is your share.", 25 } }, incidentMake<LockedOut> });
}

} // namespace pm
