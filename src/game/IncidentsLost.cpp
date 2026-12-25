// People who are not where they ought to be: a child, a tourist, an old man on the wrong
// side of an avenue, a lady on her way to a house that has gone.
#include "IncidentsStage.h"
#include "../world/Sidewalks.h"

namespace pm {
namespace {

// She is six, she knows her name, her teacher's name and the name of her bear.
class LostChild : public IncidentPlay {
    enum { Cries, Ask, Walk, Tired, Mother, Officer };
    int m_girl = 0, m_mother = 0, m_bear = 0;
    float m_song = 0;
    bool m_named = false;
    void set() override {
        m_girl = cast("Pia", Girl, wall(0), m_at.yawOut(), A::SitSteps);
        who(m_girl).fit.seat = .14f;
        m_bear = put(T::Teddy, spot(.45f, m_at.toWall) + Vec3(0, .11f, 0), m_at.yawOut());
        m_mother = cast("Pia's mother", Woman, m_to.at, m_to.yaw(), A::Call);
    }
    void run() override {
        switch (stage()) {
        case Cries:
            if (near_(m_girl, 14) && every(8)) bark(m_girl, clock() < 9 ? "Mama? Mama!" : "We are not crying. Bruno is crying.", 4);
            if (press(m_girl, "crouch down and ask her name")) return go(Ask);
            return;
        case Ask:
            if (first()) {
                face(m_girl, YOU);
                say(m_girl, "I am Pia and I am six and I may not talk to strangers.");
                ask({ { "bear", "Then may I talk to your bear?" }, { "name", "That is right. I will only stand here until somebody comes." }, { "leave", "Good girl. Do not move." } });
            }
            if (picked("bear")) {
                m_named = true;
                say(m_girl, "Bruno may. Bruno says there was a window with a clock with a bird, and then there was no Mama.");
                say(YOU, "Does Bruno remember where the clock was?");
                say(m_girl, "Bruno says by {to}. He can read. A bit.");
                say(m_girl, "He says he will go with you if you hold his other hand.");
                pass(m_bear, m_girl, H::Hand);
                return go(Walk);
            }
            if (picked("name")) { say(m_girl, "All right. You can stand there. A bit further."); return go(Officer); }
            if (picked("leave")) { say(m_girl, "Bruno says goodbye. He says it quietly."); return end("left"); }
            return;
        case Walk: {
            if (first()) { does(m_girl, A::Stand); follow(m_girl, 1.2f, 2.6f); }
            there(who(m_mother).pos, 1, "Walk with Pia to {to}. She has short legs");
            static const char* const talk[] = { "Bruno does not step on the lines. If you step on a line it is a crocodile.", "Why is that man's dog wearing a coat?", "I can count to a hundred. One. Two. Three. Then it goes on.",
                                                "When I am big I will drive the train. Bruno will sell the tickets.", "Are you a stranger still?", "My shoe has opinions today. That is what Papa says." };
            m_song += m_dt;
            if (m_song > 9 && !talking() && near_(m_girl, 5)) { m_song = 0; say(m_girl, talk[dice(6)]); }
            // Whoever runs ahead loses her: she sits down.
            if (!near_(m_girl, 13)) return go(Tired);
            if (near_(m_mother, 9)) return go(Mother);
            return;
        }
        case Tired:
            if (first()) { halt(m_girl); does(m_girl, A::SitSteps); bark(m_girl, "Wait! Bruno cannot run!", 4); }
            aim("Go back for Pia");
            if (press(m_girl, "hold out your hand")) { say(m_girl, "Slowly now. Promise it to Bruno."); return go(Walk); }
            return;
        case Mother:
            if (first()) {
                does(m_mother, A::Stand); bark(m_mother, "PIA!", 3);
                straight(m_girl, who(m_mother).pos + (who(m_girl).pos - who(m_mother).pos) * (.6f / std::max(.6f, lengthXZ(who(m_girl).pos - who(m_mother).pos))), 2.6f);
                face(m_mother, m_girl); face(m_girl, m_mother);
                say(m_girl, "Mama, you were lost! We found you!");
                say(m_mother, "I looked in one window. One! And then there was only air at the end of my arm.");
                say(m_mother, "Did she tell you about the crocodiles? She only tells people she likes.");
                say(m_girl, "He is not a stranger. He held Bruno.");
            }
            if (!talking()) end("home");
            return;
        case Officer:
            // To stand by is something too. Mothers come back to where they last were.
            aim("Keep Pia company until somebody comes");
            if (first()) { walk(m_mother, who(m_girl).pos + m_at.along * .9f, 3.0f); does(m_mother, A::Stand); }
            if (every(14) && !first()) bark(m_girl, "You are standing very well.", 3);
            if (lengthXZ(who(m_mother).pos - who(m_girl).pos) < 3 || (arrived(m_mother) && clock() > 5)) {
                face(m_mother, m_girl); does(m_girl, A::Stand);
                say(m_mother, "Pia! There you are! Exactly where I left you, and I looked everywhere else.");
                say(m_mother, "You waited with her? The whole time? Thank you. My knees are still running.");
                return end("waited");
            }
            return;
        }
    }
    void dropped() override { end("left"); }
};

// His telephone has died, and with it the town, his hotel and his wife's instructions.
class Tourist : public IncidentPlay {
    enum { Lost, Ask, Tell, Lead, There };
    int m_man = 0, m_case = 0, m_wife = 0;
    void set() override {
        m_man = cast("Mr Tamm", Man, spot(0, 0), m_at.yaw(), A::Phone);
        m_case = put(T::Suitcase, spot(.6f, 0) + Vec3(0, .22f, 0), m_at.yaw());
        m_wife = cast("Mrs Tamm", Woman, m_to.at + m_to.in * (m_to.toWall - .1f), m_to.yawOut(), A::ArmsFolded);
    }
    void run() override {
        switch (stage()) {
        case Lost:
            if (near_(m_man, 12) && every(9)) bark(m_man, clock() < 9 ? "Not now. Not now, please. Two per cent!" : "It is black. Everybody I know is in there.", 4);
            if (press(m_man, "ask if he needs help")) return go(Ask);
            return;
        case Ask:
            if (first()) {
                face(m_man, YOU); does(m_man, A::Stand);
                say(m_man, "It is dead. The map is in it, and the hotel, and my wife.");
                say(m_man, "I know only this: the hotel is {to}. But where is here?");
                ask({ { "lead", "I am going that way. Come along." }, { "tell", "I can tell you the way. Listen." }, { "phone", "Use mine. Call your wife." }, { "joke", "Here? This is Chicago." } });
            }
            if (picked("lead")) { say(m_man, "You are walking me? In our town people point. Usually at the wrong thing."); pass(m_case, m_man, H::Hand); return go(Lead); }
            if (picked("tell")) return go(Tell);
            if (picked("phone")) {
                say(m_man, "Her number? It is in the telephone. Everything I love is a picture with a name under it.");
                say(m_man, "Wait. Our own number at home. My brother is feeding the cat!");
                say(m_man, "He says: go to the hotel, you donkey, she has rung him three times. Thank you. He is very clear.");
                pass(m_case, m_man, H::Hand); return end("phone");
            }
            if (picked("joke")) { does(m_man, A::Gaze); say(m_man, "Chicago! We changed trains and I slept. She will kill me in Chicago."); pass(m_case, m_man, H::Hand); return end("joke"); }
            return;
        case Tell: {
            // The right answer is a matter of looking: which way is it really?
            const bool ahead = dot(m_to.at - m_at.at, m_at.along) > 0;
            if (first()) {
                turn(m_man, m_at.yaw());
                say(m_man, "Slowly, please. I am facing down this street now. So?");
                ask({ { "ahead", "Straight on, the way you are looking." }, { "back", "Turn round. It is behind you." } });
            }
            if (picked("ahead") || picked("back")) {
                const bool right = picked("ahead") == ahead;
                pass(m_case, m_man, H::Hand);
                say(m_man, "Then I go. Thank you. I will tell everybody that people here stop.");
                walk(m_man, right ? m_to.at : m_at.at + (m_at.at - m_to.at) * .3f, 1.5f);
                return end(right ? "told" : "wrong");
            }
            return;
        }
        case Lead: {
            if (first()) follow(m_man, 1.8f, 3.2f);
            there(who(m_wife).pos, 1, "Take Mr Tamm to his hotel, {to}");
            static const char* const talk[] = { "Is it true that nobody lives here, that they only work and shout?", "At home a building this high would be on a stamp.", "That steam. Is the street cooking something?", "My wife says I walk like a man reading. I am. I read the signs.",
                                                "How many people? And each has a favourite sandwich. It makes one dizzy." };
            if (every(11) && !first() && !talking() && near_(m_man, 6)) say(m_man, talk[(int)(clock() / 11) % 5]);
            if (near_(m_wife, 8) && near_(m_man, 12)) return go(There);
            return;
        }
        case There:
            if (first()) {
                walk(m_man, who(m_wife).pos + m_to.along * .8f, 1.6f); face(m_wife, m_man); face(m_man, m_wife);
                say(m_wife, "One hour! For a newspaper!");
                say(m_man, "Leida, this is my friend. He has walked me home like a dog.");
                say(m_wife, "He needs it. Come in for coffee. No? Then take this, it is chocolate from home. It has survived three airports.");
            }
            if (!talking()) end("home");
            return;
        }
    }
};

// Four lanes, and a light made for younger knees.
class OldMan : public IncidentPlay {
    enum { Stands, Ask, Wait, Over, Safe };
    int m_man = 0;
    bool m_brave = false;
    void set() override { m_man = cast("Mr Feld", Man, m_at.at + m_at.in * .5f, m_at.yawOut(), A::Wait); m_leash = 40; }
    void run() override {
        const Vec3 side = m_at.along;
        switch (stage()) {
        case Stands:
            if (near_(m_man, 11) && every(9)) bark(m_man, clock() < 9 ? "Green. Red. Green. Red. I have seen the whole programme." : "In my day an avenue waited for people.", 4);
            if (press(m_man, "offer him your arm")) return go(Ask);
            return;
        case Ask:
            if (first()) {
                face(m_man, YOU);
                say(m_man, "Do I look as if I needed help?");
                ask({ { "no", "No. But I do. That avenue frightens me." }, { "yes", "Yes. You have been standing here for three lights." }, { "bye", "Not at all. Good day." } });
            }
            if (picked("no")) say(m_man, "Ha. A liar with manners. Give me your arm, coward.");
            if (picked("yes")) say(m_man, "Four. And I will thank you not to count.");
            if (picked("bye")) { say(m_man, "Good day. I will just stand here. It is a fine corner."); return end("bye"); }
            if (picked("no") || picked("yes")) return go(Wait);
            return;
        case Wait: {
            const bool safe = m_ground->safeToCross(m_at.crossing);
            aim(safe ? "The cars have stopped. Go, and stay beside him" : "Wait for the cars to stop");
            if (press(m_man, "step off the kerb together")) {
                m_brave = !safe;
                if (m_brave) { bark(m_man, "Now? With all those... well, you have the younger eyes!", 3); noise(V::Horn, m_at.road, .9f, 1.2f, 1); }
                return go(Over);
            }
            return;
        }
        case Over:
            // He goes by himself as long as there is an arm beside him, and stands where he is when there is none.
            if (first()) straight(m_man, m_at.over, .95f);
            there(who(m_man).pos, 1, "Keep beside him until the far kerb");
            who(m_man).pace = near_(m_man, 2.6f) ? .95f : 0.0f;
            if (!near_(m_man, 2.6f) && every(4)) { bark(m_man, "Hello? Your arm has gone off without me!", 3); noise(V::Horn, m_at.road, .7f, .9f, 0); }
            if (near_(m_man, 2.6f) && every(6) && !first() && clock() < 13) bark(m_man, clock() < 7 ? "Sixty-one years with one woman. She is on the other side, buying fish." : "Do not drag. I am not a sledge.", 3.5f);
            if (arrived(m_man)) return go(Safe);
            (void)side;
            return;
        case Safe:
            if (first()) {
                walk(m_man, m_at.over - m_at.in * 1.2f, .9f);
                face(m_man, YOU);
                if (m_brave) say(m_man, "Against the light! I have not done that since the armistice. My heart is going like a band.");
                else say(m_man, "There. The far side of the moon.");
                say(m_man, "Here is a peppermint. No, take it. I carry them for people who can lie politely.");
            }
            if (!talking()) end(m_brave ? "brave" : "over");
            return;
        }
    }
    void undone() override { end("undone"); }
};

// She is on her way to a dance hall that was pulled down before the player was born.
class OldAddress : public IncidentPlay {
    enum { Stands, Ask, Walk, Door };
    int m_lady = 0, m_son = 0;
    void set() override {
        m_lady = cast("Mrs Amory", Woman, spot(0, .2f), m_at.yaw(), A::Gaze);
        m_son = cast("Mr Amory", Man, m_to.at + m_to.in * (m_to.toWall - .2f), m_to.yawOut(), A::Call);
    }
    void run() override {
        switch (stage()) {
        case Stands:
            if (near_(m_lady, 11) && every(10)) bark(m_lady, clock() < 10 ? "It was here. It had a blue door and a band." : "They have moved the whole corner.", 4);
            if (press(m_lady, "ask what she is looking for")) return go(Ask);
            return;
        case Ask:
            if (first()) {
                face(m_lady, YOU);
                say(m_lady, "The Palace, dear. I am late, and Edgar hates to stand about with two glasses.");
                say(YOU, "There has been no Palace here for a long time, I think.");
                say(m_lady, "No? Then why have I got my good shoes on?");
                ask({ { "where", "Where do you live, Mrs...?" }, { "dance", "Perhaps Edgar is waiting at home." }, { "call", "I will call somebody to help you." } });
            }
            if (picked("where")) say(m_lady, "Amory. With my son, {to}. I sewed it into my coat. No, he sewed it. He sews badly.");
            if (picked("dance")) say(m_lady, "At home! That would be like him. {to}. You will have to give me your arm, I am in heels.");
            if (picked("where") || picked("dance")) return go(Walk);
            if (picked("call")) {
                call(WagonKind::PoliceCar); say(m_lady, "An officer? How exciting. We were raided once. I was under the piano.");
                who(m_lady).stays = true; return end("called");
            }
            return;
        case Walk: {
            if (first()) follow(m_lady, 1.3f, 1.8f);
            there(who(m_son).pos, 1, "Walk Mrs Amory home, {to}");
            static const char* const talk[] = { "Edgar led with the wrong foot. All his life. I never told him.", "There was a girl who sold cigarettes, and she knew every name and every wife's name.", "You are a good walker. Are you spoken for?",
                                                "The buildings were lower and the hats were higher.", "I know that he is dead, dear. I only sometimes know it later in the day." };
            if (every(10) && !first() && !talking() && near_(m_lady, 5)) say(m_lady, talk[(int)(clock() / 10) % 5]);
            if (!near_(m_lady, 14) && every(5)) bark(m_lady, "Not so fast! This is a waltz!", 3);
            if (near_(m_son, 8) && near_(m_lady, 10)) return go(Door);
            return;
        }
        case Door:
            if (first()) {
                walk(m_lady, who(m_son).pos + m_to.along * .9f, 1.3f); does(m_son, A::Stand); face(m_son, m_lady); face(m_lady, m_son);
                say(m_son, "Mother! I have had half the precinct out!");
                say(m_lady, "Do not shout, Edgar. This gentleman walked me home. He counts very well.");
                say(m_son, "I am not... Yes, Mother. Thank you for bringing her. She does it when the evenings are fine.");
                say(m_lady, "He will come again. They always do, if you save them the last one.");
            }
            if (!talking()) end("home");
            return;
        }
    }
};
} // namespace

void incidentsLost(IncidentInfos& all) {
    using W = IncidentAfter;
    all.push_back({ "child", "Pia and Bruno", IncidentSpot::Wall, incidentzone::any, 9, 19, incidentsky::any, 1.2f, false, false, 70, 200, IncidentSpot::Pavement, 0, "undone", "left", {
        { "undone", "A child sat on a step on {street}. I hope somebody stopped." },
        { "left", "Left a small girl and a bear on {street}. It has not left me." },
        { "waited", "Stood beside a lost girl on {street} until her mother came back.", 0, W::Word, "Pia's mother", "She has drawn you. You have eleven fingers and a very big hat. It is on our icebox." },
        { "home", "Walked Pia, six, and Bruno, a bear, back to their mother. Nobody was eaten by crocodiles.", 20, W::Thanks, "Pia's mother", "Pia, look who it is! She saved this for you. It has been in her pocket for days, I would not eat it.", 10 } }, incidentMake<LostChild> });
    all.push_back({ "tourist", "Two per cent", IncidentSpot::Pavement, incidentzone::busy | incidentzone::homes, 9, 21, incidentsky::any, 1, false, false, 90, 230, IncidentSpot::Wall, 0, "undone", "phone", {
        { "undone", "A man with a suitcase stood on {street} and shook his telephone." },
        { "phone", "Helped a tourist on {street} to reach his brother, his cat and in the end his wife.", 0, W::Word, "Mr Tamm", "I am home. I have written your number on paper. Paper does not die. The cat is well." },
        { "joke", "Told a tourist on {street} that he was in Chicago.", 0, W::Rival, "Mrs Tamm", "You are Chicago! He bought a train ticket home from there! From here! You will pay for that ticket.", 25 },
        { "told", "Told a tourist the way from {street}, and it was the right one.", 0, W::Word, "Mr Tamm", "Straight on, you said, and there it was. We have sent you a card with our lake on it, and ten for a coffee.", 10 },
        { "wrong", "Sent a tourist the wrong way from {street}. I noticed when he had gone.", 0, W::Thanks, "Mr Tamm", "You sent me wrong and I found a park, a chess player and the best soup of my life! Leida wants to thank you.", 10 },
        { "home", "Walked Mr Tamm to his hotel and his wife.", 20, W::Word, "Mrs Tamm", "He tells everybody about his friend in New York. Come and see the lake. The enclosed is for the boat.", 20 } }, incidentMake<Tourist> });
    all.push_back({ "oldman", "The far side of the moon", IncidentSpot::Broad, incidentzone::any, 8, 20, incidentsky::any, 1.1f, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "bye", {
        { "undone", "An old man stood at a corner on {street} and let the lights go by." },
        { "bye", "Mr Feld is still on his own side of {street}, for all I know." },
        { "over", "Took Mr Feld across the avenue at {street}. It took one light and a lifetime.", 0, W::Thanks, "Mr Feld", "The coward! My wife says I must give you this. She says anybody who puts up with me for four lanes has earned it.", 15 },
        { "brave", "Took Mr Feld across the avenue against the light. He enjoyed it more than I did.", 0, W::Thanks, "Mr Feld", "Do it again some time! My doctor heard about it and he has forbidden you. Here, before he sees.", 20 } }, incidentMake<OldMan> });
    all.push_back({ "address", "The last waltz", IncidentSpot::Pavement, incidentzone::homes | incidentzone::busy, 15, 22, incidentsky::dry, .9f, false, false, 60, 170, IncidentSpot::Wall, 0, "undone", "left", {
        { "undone", "A lady in good shoes was looking for a door on {street}." },
        { "left", "Left Mrs Amory on {street}, in heels, on her way to 1950." },
        { "called", "An officer took Mrs Amory home from {street}. She asked whether he danced." },
        { "home", "Walked Mrs Amory home from a dance hall that is not there.", 0, W::Word, "Mr Amory", "She slept through the night for the first time in weeks. She says you were a good dancer. I put something in for you.", 25 } }, incidentMake<OldAddress> });
}

} // namespace pm
