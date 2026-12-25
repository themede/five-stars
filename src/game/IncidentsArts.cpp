// People who need a stranger for their art: a photographer, a film, a painter with six
// cans and no permission, a radio with a question.
#include "IncidentsStage.h"

namespace pm {
namespace {

// He has photographed nine hundred strangers. The nine hundredth and first is late.
class StrangerPhoto : public IncidentPlay {
    enum { Waits, Ask, Pose_, Shot, Done };
    int m_man = 0; int m_shots = 0; float m_flash = 0, m_still = 0; const char* m_how = "";
    Vec3 m_mark_;
    void set() override {
        m_man = cast("Mr Lacey", Man, spot(-1.7f, 0), m_at.yaw(), A::Photo); put(T::Tripod, spot(-1.05f, 0, .25f), m_at.yaw());
        m_mark_ = spot(1.6f, .1f);
    }
    void dress(EventScene& s, float) const override { if (m_flash > 0) s.lights.push_back({ who(m_man).pos + Vec3(0, 1.8f, 0), Vec3(1, 1, .95f), 900 * m_flash, 16 }); s.things.push_back({ EventThing::Reflector, nykit::pose(m_mark_ + m_at.in * 1.0f + Vec3(0, .1f, 0), m_at.yawOut(), -.2f, 0, .8f) }); }
    void run() override {
        m_flash = std::max(0.0f, m_flash - 5 * m_dt);
        switch (stage()) {
        case Waits:
            if (near_(m_man, 13) && every(8)) bark(m_man, clock() < 8 ? "The light is perfect, and there is nobody in it!" : "You! No. You! Yes. That coat. That face. Do not improve it!", 4);
            if (press(m_man, "ask whether he means you")) return go(Ask);
            return;
        case Ask:
            if (first()) {
                face(m_man, YOU);
                say(m_man, "Nine hundred strangers, one from every street. I need one here. You need not smile. I beg you not to smile.");
                ask({ { "yes", "What do I do?" }, { "pay", "What do you pay?" }, { "no", "I do not like to be looked at." } });
            }
            if (picked("pay")) { say(m_man, "Eternity. And eight dollars."); money(8); return go(Pose_); }
            if (picked("yes")) return go(Pose_);
            if (picked("no")) { say(m_man, "THAT look! With the no in it! Oh, it has gone."); return end("no"); }
            return;
        case Pose_:
            if (!asked() && m_how[0] == 0) {
                there(m_mark_, 1, "Stand on the mark, in the light");
                if (nearSpot(m_mark_, 1.1f)) { turn(m_man, m_at.yaw()); say(m_man, m_shots ? "Again. Now think of..." : "There. Now think of something. What will it be?"); ask({ { "sea", "The sea." }, { "rent", "The rent." }, { "her", "Somebody I have not written to." } }); }
                return;
            }
            for (const char* k : { "sea", "rent", "her" }) if (picked(k)) { m_how = k; m_still = 0; go(Shot); return; }
            return;
        case Shot: {
            aim("Stand quite still");
            const float v = lengthXZ(m_feed.velocity);
            m_still = v < .25f && nearSpot(m_mark_, 1.6f) ? m_still + m_dt : 0;
            if (v > .6f && every(2)) bark(m_man, "Still! Like a house! Like a house that is thinking!", 2);
            if (m_still > 2.4f) {
                m_flash = 1; noise(V::Clatter, who(m_man).pos, .3f, .2f); ++m_shots;
                if (m_shots < 2) { say(m_man, m_how[0] == 's' ? "The sea! I can smell it! One more, with something else!" : m_how[0] == 'r' ? "The rent. Magnificent. Every face in this town has it. One more!" : "Oh. Yes. Do not say anything. One more."); m_how = ""; return go(Pose_); }
                return go(Done);
            }
            return;
        }
        case Done:
            if (first()) {
                face(m_man, YOU); say(m_man, "Nine hundred and one. {street}. A stranger, thinking.");
                say(m_man, m_how[0] == 'h' ? "Write to her. I say that to everybody who thinks of that. It is about every third one." : "One day somebody will look at it and ask who you were. And nobody will know, and that will be the picture.");
            }
            if (!talking()) end(m_how[0] == 'h' ? "letter" : "photo");
            return;
        }
    }
};

// The star has a cold. From behind, everybody is a star.
class FilmDouble : public IncidentPlay {
    enum { Wait_, Ask, Mark_, Walk_, Cut, Wrap };
    int m_dir = 0, m_cam = 0, m_star = 0, m_help = 0; int m_take = 0; Vec3 m_from, m_too; float m_t = 0; bool m_ran = false; bool m_good = false;
    void set() override {
        m_from = spot(-6, 0); m_too = spot(5.5f, 0);
        m_dir = cast("Director", Woman, m_at.p(0, -m_at.toKerb + .1f), m_at.yawIn(), A::Stand); does(m_dir, EventPose::Direct);
        m_cam = cast("Camera", Man, spot(1.6f, -m_at.toKerb), m_at.yawIn(), A::Stand); does(m_cam, EventPose::Film);
        m_star = cast("Leading man", Man, wall(-2.2f), m_at.yawOut(), A::Sit); who(m_star).fit.seat = .44f; m_help = cast("Clapper girl", Woman, spot(-1.6f, -m_at.toKerb), m_at.yawIn(), A::Paper);
    }
    void dress(EventScene& s, float) const override {
        s.things.push_back({ EventThing::FilmCamera, nykit::pose(who(m_cam).pos + m_at.in * .7f, m_at.yawIn()) }); s.things.push_back({ EventThing::FoldChair, nykit::pose(who(m_star).pos, m_at.yawOut()) });
        s.things.push_back({ EventThing::FilmLampLit, nykit::pose(m_at.p(-4.2f, -m_at.toKerb + .2f), m_at.yawIn()) }); s.lights.push_back({ m_at.p(-3.8f, 0) + Vec3(0, 2.4f, 0), Vec3(1, .93f, .8f), 260, 10 });
        if (stage() != Wrap) s.things.push_back({ EventThing::LandingMark, nykit::pose((stage() == Walk_ ? m_too : m_from) + Vec3(0, .01f, 0), 0, 0, 0, .28f) });
    }
    void run() override {
        switch (stage()) {
        case Wait_:
            if (near_(m_dir, 15) && every(8)) bark(clock() < 8 ? m_star : m_dir, clock() < 8 ? "I cad walk. Look, I cad walk perfectly. ACHOO." : "He sneezes on the beat! He has never been on the beat before!", 4);
            if (press(m_dir, "look on")) return go(Ask);
            return;
        case Ask:
            if (first()) {
                face(m_dir, YOU);
                say(m_dir, "You! Turn round. Keep turning. Stop. From behind you are Anthony Vail."); say(m_star, "Dobody is Adthody Vail but be.");
                say(m_dir, "A man walks down a street. He has lost everything. He does not run. He does not look at my camera. Twenty dollars.");
                ask({ { "yes", "I have practised that walk for years." }, { "line", "Do I get a line?" }, { "no", "I have not lost quite enough." } });
            }
            if (picked("line")) { say(m_dir, "You get a back! Greta Lund made a career out of a back!"); return go(Mark_); }
            if (picked("yes")) return go(Mark_);
            if (picked("no")) { say(m_dir, "Give it time, darling. Next!"); return end("no"); }
            return;
        case Mark_:
            there(m_from, 1, "Go to the cross on the pavement");
            if (nearSpot(m_from, 1.2f)) { bark(m_help, m_take ? "'The Last Umbrella', scene nine, take two!" : "'The Last Umbrella', scene nine, take one!", 3); noise(V::Clatter, who(m_help).pos, .6f, .2f); m_ran = false; m_t = 0; return go(Walk_); }
            return;
        case Walk_: {
            there(m_too, 1, "Walk to the other cross. Do not run, do not stop");
            if (first()) bark(m_dir, "And... walk!", 2);
            const float v = lengthXZ(m_feed.velocity);
            if (v > 3.2f) m_ran = true;
            if (clock() > 2 && v < .2f) m_t += m_dt;
            if (every(5) && !first()) bark(m_dir, "You have lost everything... and it begins to rain... beautiful...", 3);
            if (m_t > 2.5f || !nearSpot(m_too, 24)) { m_ran = true; return go(Cut); }
            if (nearSpot(m_too, 1.3f)) return go(Cut);
            return;
        }
        case Cut:
            if (first()) {
                ++m_take; m_good = !m_ran; face(m_dir, YOU); bark(m_dir, "CUT!", 2);
                if (m_good) say(m_dir, "That was it. That was a man with nothing left but a coat. I am crying. Is anybody else crying?");
                else say(m_dir, m_take < 2 ? "Darling, he has lost everything. He has not lost a bus. Once more!" : "No. No, it is me. I should have made musicals.");
            }
            if (talking()) return;
            if (m_good || m_take >= 2) return go(Wrap);
            return go(Mark_);
        case Wrap:
            if (first()) { does(m_dir, A::Stand); if (m_good) { say(m_star, "Dot bad. Frob behide."); say(m_help, "You are in the film! You are in it for four seconds! What is your name? No, how is it spelt?"); } else say(m_star, "Dow I will show you how it is dud. ACHOO."); }
            if (!talking()) end(m_good ? "star" : "cut");
            return;
        }
    }
};

// A grey wall, six cans, eleven minutes until the watchman comes round.
class WallPainter : public IncidentPlay {
    enum { Paints, Talk, Watch_, Guard_, Talk2, Done };
    int m_her = 0, m_wall = 0, m_guard = 0; float m_paint = 0; bool m_warned = false, m_help = false;
    void set() override {
        m_wall = put(T::MuralA, m_at.p(.6f, m_at.toWall + .30f), m_at.yawOut());
        m_her = cast("Juno", Woman, spot(.4f, m_at.toWall - .35f), m_at.yawIn(), A::Shelf); give(T::SprayCan, m_her, H::Hand);
        put(T::SprayCan, m_at.p(-.6f, m_at.toWall) + Vec3(0, .1f, 0)); put(T::SprayCan, m_at.p(-.8f, m_at.toWall - .1f) + Vec3(0, .1f, 0), 1);
        m_guard = cast("Watchman", Man, spot(-14, 0), m_at.yaw(), A::Pockets);
    }
    void run() override {
        if (stage() < Guard_) { m_paint += m_dt * (near_(m_her, 40) ? (m_help ? 1.2f : 1) : 0); prop(m_wall).what = m_paint > 42 ? T::MuralC : m_paint > 18 ? T::MuralB : T::MuralA; if (every(3)) noise(V::Steam, who(m_her).pos, .15f, .7f, 1); }
        switch (stage()) {
        case Paints:
            if (near_(m_her, 12) && every(9)) bark(m_her, clock() < 9 ? "Not a word. If you do not say anything, I am not here." : "Blue. More blue. There has never been a grey bird this blue.", 4);
            if (press(m_her, "ask what it will be")) return go(Talk);
            if (m_paint > 60) { bark(m_guard, "HEY! That wall is GREY! By ORDER!", 4); leave(m_her, 5); end("undone"); }
            return;
        case Talk:
            if (first()) {
                face(m_her, YOU);
                say(m_her, "A bird. My brother's window looks at this wall. He is in bed until spring. He has counted the bricks."); say(m_her, "The watchman comes round every ten minutes. I need three more. Whistle if you see him?");
                ask({ { "watch", "I will keep a look-out." }, { "tell", "You cannot just paint on somebody's house." }, { "no", "I have seen nothing." } });
            }
            if (picked("watch")) { m_help = true; does(m_her, A::Shelf); face(m_her, IncidentActor::kAhead); turn(m_her, m_at.yawIn()); return go(Watch_); }
            if (picked("tell")) { say(m_her, "Somebody could paint it grey. That was allowed. Nobody asked my brother about the grey."); does(m_her, A::Shelf); turn(m_her, m_at.yawIn()); return end("scold"); }
            if (picked("no")) { say(m_her, "That is the nicest thing anybody has said about my work."); does(m_her, A::Shelf); turn(m_her, m_at.yawIn()); return end("scold"); }
            return;
        case Watch_: {
            aim("Keep a look-out for the watchman");
            if (clock() > 4 && !who(m_guard).walking() && lengthXZ(who(m_guard).pos - who(m_her).pos) > 4) walk(m_guard, spot(-1.6f, -.2f), 1.4f);
            if (clock() > 4 && press(who(m_guard).pos, 3.0f, "stop the watchman and talk")) return go(Talk2);
            if (clock() > 4 && !m_warned && press(m_her, "whistle: he is coming", 3)) {
                m_warned = true; bark(YOU, "Fweet!", 1.5f); bark(m_her, "One minute! One wing!", 3);
            }
            if (lengthXZ(who(m_guard).pos - who(m_her).pos) < 4.5f && clock() > 6) return go(Guard_);
            if (m_paint > 90) return go(Guard_);
            return;
        }
        case Talk2:
            if (first()) {
                halt(m_guard); face(m_guard, YOU); say(m_guard, "What is that smell? Is that paint? Is somebody painting?");
                ask({ { "time", "Tell me, what time does the last ferry go?" }, { "truth", "There is a boy behind that window who has counted the bricks." }, { "bribe", "Here is ten dollars for a coffee. A long coffee." } });
            }
            if (picked("time")) { say(m_guard, "The ferry! Ah, now, that depends. In winter? In winter there is the 11:40, but my brother-in-law, who is on the ferry..."); say(m_guard, "...and that was in the year of the big ice. What was I about to do?"); m_paint = 99; prop(m_wall).what = T::MuralC; return go(Done); }
            if (picked("truth")) { say(m_guard, "Which window? That one? ... He waves at me. Every night. I thought that he had a night nurse."); say(m_guard, "I go round the other way now. I have a bad knee, I take the long way. It takes all night."); m_paint = 99; prop(m_wall).what = T::MuralC; m_friend = true; return go(Done); }
            if (picked("bribe")) { money(-10); say(m_guard, "With cake?"); say(YOU, "With cake."); m_paint = 99; prop(m_wall).what = T::MuralC; leave(m_guard, 1.2f); return go(Done); }
            return;
        case Guard_:
            if (first()) { face(m_guard, m_her); bark(m_guard, "HEY! That wall is GREY! By ORDER!", 4); if (m_warned || m_paint > 42) { prop(m_wall).what = T::MuralC; leave(m_her, 5.2f); } else leave(m_her, 5.2f); }
            if (clock() > 3) { say(m_guard, m_warned || m_paint > 42 ? "A bird. It is... it is quite a good bird. I shall have to write 'bird'." : "Half a bird. Who paints half a bird?"); m_leftDone = m_warned || m_paint > 42; end(m_leftDone ? "bird" : "half"); }
            return;
        case Done:
            if (first()) { face(m_her, YOU); does(m_her, A::OnHips); say(m_her, "It is done. Look up. Third window."); say(STRANGER, "It is BLUE! Juno, it is BLUE!"); if (m_friend) say(m_guard, "Tell him that the watchman says good night."); }
            if (!talking()) end(m_friend ? "watchman" : "bird");
            return;
        }
    }
    bool m_friend = false, m_leftDone = false;
};

// A man with a microphone, live, and nobody within reach who knows about rivers.
class RadioQuiz : public IncidentPlay {
    enum { Calls, Ask, Q1, Q2, Q3, Result };
    int m_man = 0, m_tech = 0; int m_right = 0; int m_set = 0;
    void set() override {
        m_man = cast("Bobby Dash", Man, spot(0, .2f), m_at.yawOut(), A::Talk); put(T::MicStand, spot(0, -.35f, .2f), m_at.yawOut()); put(T::Radio, m_at.p(1.1f, m_at.toWall - .2f), m_at.yawOut());
        m_tech = cast("Sound engineer", Woman, spot(1.4f, .5f), m_at.yaw() + PI, A::Paper); m_set = dice(3);
    }
    void run() override {
        // True things, so that whoever knows them wins and whoever does not learns them.
        struct Q { const char* ask; const char* good; const char* bad; const char* bad2; const char* so; };
        static const Q q[9] = {
            { "What has eight legs, three hearts and blue blood?", "An octopus.", "My landlord.", "Two horses.", "An octopus! Three hearts! And nobody to give them to!" },
            { "Which is heavier: a pound of feathers, or a pound of lead?", "They weigh the same.", "The lead.", "The feathers, when wet.", "The same! A pound is a pound, says my butcher, and he lies!" },
            { "How many keys has a piano, black and white together?", "Eighty-eight.", "A hundred.", "One, and I have lost it.", "Eighty-eight! And my neighbour's boy hits the same four!" },
            { "Which bird can fly backwards?", "The hummingbird.", "The goose.", "Any bird, in a gale.", "The hummingbird! Backwards! Like the crosstown bus!" },
            { "How long does light take from the sun to us?", "About eight minutes.", "It is there at once.", "A day. Two on Sundays.", "Eight minutes! So if it goes out, there is time for an egg!" },
            { "Which metal runs like water on a cool day?", "Mercury.", "Tin.", "My uncle's gold tooth.", "Mercury! Do not drink it, says our sponsor, who sells lemonade!" },
            { "What do bees do when they want to tell the others where the flowers are?", "They dance.", "They hum louder.", "They leave a note.", "They dance! Can you see it? A bee, dancing: left at the church!" },
            { "How many bones has a shark?", "None. It is all gristle.", "Two hundred.", "As many as it has eaten.", "None! Not one! And look what it has made of itself!" },
            { "Which side of the moon do we never see from here?", "The far side.", "The bottom.", "The inside.", "The far side! It is there every night, and nobody ever sends a card!" } };
        auto quiz = [&](int n, int next) {
            const Q& c = q[(size_t)(m_set * 3 + n)];
            if (first()) { say(m_man, c.ask); switch (dice(3)) { case 0: ask({ { "good", c.good }, { "bad", c.bad }, { "bad2", c.bad2 } }); break; case 1: ask({ { "bad", c.bad }, { "bad2", c.bad2 }, { "good", c.good } }); break; default: ask({ { "bad2", c.bad2 }, { "good", c.good }, { "bad", c.bad } }); } limit(40); }
            const bool good = picked("good"), bad = picked("bad") || picked("bad2");
            if (good || bad || late()) { m_right += good; if (late()) say(m_man, "Time! Time is a thing that passes, on the radio too!"); say(m_man, c.so); if (good) bark(m_tech, "Correct!", 2); noise(V::HourBell, who(m_man).pos, good ? .4f : .15f, .6f); go(next); }
        };
        switch (stage()) {
        case Calls:
            if (near_(m_man, 14) && every(8)) bark(m_man, clock() < 8 ? "This is Bobby Dash, live from {street}, and I am looking for a brain!" : "The gentleman said Tuesday. The question was: what is the capital of France.", 4);
            if (press(m_man, "step up to the microphone")) return go(Ask);
            return;
        case Ask:
            if (first()) { face(m_man, YOU); say(m_man, "We have somebody! Three questions, fifty dollars! Two right: a toaster! Listeners, he looks clever, he looks... nervous! Are you ready?"); ask({ { "yes", "Good evening to my mother." }, { "no", "I only wanted to get past." } }); }
            if (picked("yes")) { say(m_man, "Good evening to his mother! First question!"); return go(Q1); }
            if (picked("no")) { say(m_man, "He only wanted to get past! And is that not what we all want, listeners?"); return end("no"); }
            return;
        case Q1: quiz(0, Q2); return;
        case Q2: quiz(1, Q3); return;
        case Q3: quiz(2, Result); return;
        case Result:
            if (first()) {
                noLimit(); 
                if (m_right == 3) { does(m_tech, EventPose::Cheer); money(50); say(m_man, "THREE! Three out of three! Fifty dollars! Somebody hold me!"); say(m_tech, "Your mother has rung. She says stand up straight."); }
                else if (m_right == 2) { money(10); say(m_man, "Two! The toaster! We have no toaster! There has never been a toaster! Ten dollars, and buy some bread!"); }
                else { say(m_man, "Well! He was brave! Knowledge is a big house, listeners, and he has seen the hall!"); say(m_tech, "Nobody listens at this hour anyway. Except your mother. She has rung."); }
            }
            if (!talking()) end(m_right == 3 ? "three" : m_right == 2 ? "toaster" : "brave");
            return;
        }
    }
};
} // namespace

void incidentsArts(IncidentInfos& all) {
    using W = IncidentAfter;
    all.push_back({ "photo", "Nine hundred and one", IncidentSpot::Pavement, incidentzone::any, 9, 19, incidentsky::dry, 1, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "no", {
        { "undone", "A photographer on {street} was waiting for a stranger. I was one, but I walked on." },
        { "no", "Would not be photographed on {street}. He liked the no." },
        { "photo", "Am number nine hundred and one of Mr Lacey's strangers: {street}, thinking.", 5, W::Word, "Mr Lacey", "You hang between a bishop and a plumber. A lady stood before you for an hour. She bought you. This is your half.", 40 },
        { "letter", "Thought of somebody on {street}, and Mr Lacey took a picture of it.", 5, W::Word, "Mr Lacey", "The picture is good. Did you write to her? The enclosed is for a stamp. It is too much for a stamp. Write a long letter.", 15 } }, incidentMake<StrangerPhoto> });
    all.push_back({ "film", "The Last Umbrella", IncidentSpot::Pavement, incidentzone::any, 9, 21, incidentsky::dry, 1, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "no", {
        { "undone", "They were making a film on {street}, about a man with a cold." },
        { "no", "Did not want to be Anthony Vail's back on {street}." },
        { "cut", "Was Anthony Vail's back on {street}, twice. He has lost everything, not a bus.", 10 },
        { "star", "Am four seconds of 'The Last Umbrella': the back that walks down {street}.", 20, W::Word, "Director", "They clapped at your back! In Venice! Anthony is furious. He wants to know who does your walking. A little something from the festival.", 45 } }, incidentMake<FilmDouble> });
    all.push_back({ "painter", "More blue", IncidentSpot::Wall, incidentzone::yards | incidentzone::homes, 17, 23, incidentsky::dry, 1, true, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "scold", {
        { "undone", "Somebody was painting on {street} where it is grey by order." },
        { "scold", "Talked to a girl on {street} about whose wall it is.", 0 },
        { "half", "There is half a bird on a wall on {street}." },
        { "bird", "Kept a look-out on {street} for a girl with six cans. There is a blue bird now.", 0, W::Thanks, "Juno", "He has stopped counting bricks. He counts feathers. The house wants to keep it, imagine, they have asked me for a second. Your share.", 25 },
        { "watchman", "Told a watchman on {street} about a window. He goes the long way round now.", 0, W::Word, "Juno", "The watchman has brought him a lamp, and they do signals. My brother says to tell you: long, short, short, long. It means bird.", 15 } }, incidentMake<WallPainter> });
    all.push_back({ "radio", "Good evening to my mother", IncidentSpot::Wall, incidentzone::busy | incidentzone::homes, 11, 21, incidentsky::dry, 1, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "no", {
        { "undone", "Bobby Dash was on {street}, live, looking for a brain." },
        { "no", "Only wanted to get past on {street}. Now it has been broadcast." },
        { "brave", "Was brave on the radio, on {street}. My mother has rung." },
        { "toaster", "Two out of three on the radio, on {street}. There has never been a toaster.", 0, W::Word, "Bobby Dash", "Eleven listeners have sent you toasters. We have sold ten. Here is the money. The eleventh is on its way, it is from your mother.", 30 },
        { "three", "Three out of three with Bobby Dash on {street}. Fifty dollars.", 0, W::Rival, "The gentleman who said Tuesday", "You are the clever one from the radio. My wife plays me the recording. Every breakfast. I think you might buy me a breakfast.", 12 } }, incidentMake<RadioQuiz> });
}

} // namespace pm
