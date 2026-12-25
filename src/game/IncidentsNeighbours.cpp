// Those who live here: a gate and a boy who has not paid, two who share a bench and not a
// word, a lady with an umbrella shop of one, a landlord with a letter.
#include "IncidentsStage.h"

namespace pm {
namespace {

// Over the gate is quicker. The inspector is eleven days from his pension.
class FareDodger : public IncidentPlay {
    enum { Stands, Row, Chase, Caught, Back };
    int m_insp = 0, m_boy = 0; bool m_ran = false;
    void set() override { m_insp = cast("Inspector Dunn", Man, spot(.8f, 0), m_at.yaw() + PI, A::OnHips); m_boy = cast("Boy with a trombone case", Boy, spot(-.5f, 0), m_at.yaw(), A::Stand); give(T::GuitarCase, m_boy, H::Back); }
    void run() override {
        switch (stage()) {
        case Stands:
            if (near_(m_insp, 14)) { if (first() || every(7)) bark(m_insp, clock() < 7 ? "Halt! Over the gate, like a goat! Name!" : "I have a pencil, my lad, and I have eleven days left to use it!", 4); if (clock() > 3 && clock() - m_dt <= 3) bark(m_boy, "Goat, sir. Billy.", 3); }
            if (press(m_insp, "step up to them")) return go(Row);
            if (clock() > 25 && near_(m_insp, 40)) { flee(m_boy, 5, 150); m_ran = true; bark(m_insp, "STOP! In the name of the... oh, my hip!", 4); return go(Chase); }
            return;
        case Row:
            if (first()) {
                face(m_insp, YOU); face(m_boy, YOU);
                say(m_insp, "Fifteen cents! It is not the fifteen cents! It is the GATE! It is there for a REASON!"); say(m_boy, "I have an audition, sir. I had fifteen cents. I had them this morning. There was a hole, and then there was only the hole.");
                ask({ { "pay", "Here are his fifteen cents. And yours, for the next one." }, { "play", "An audition? Then let us hear it." }, { "law", "The gate is there for a reason." }, { "run", "Look! A goat!" } });
            }
            if (picked("pay")) { money(-1); say(m_insp, "One cannot simply... hm. Is there a rule against it? Thirty-four years, and nobody has ever tried."); say(m_boy, "Thank you! I will play it for you! I will play it so loudly!"); leave(m_boy, 3.6f); return end("paid"); }
            if (picked("play")) return go(Back);
            if (picked("law")) { say(m_insp, "You see? A citizen!"); say(m_boy, "Then I will be late, and I will be a goat for ever."); does(m_boy, A::SitSteps); who(m_boy).fit.seat = .14f; return end("law"); }
            if (picked("run")) { turn(m_insp, m_at.yaw()); say(m_insp, "Where? WHERE?"); flee(m_boy, 5, 160); say(m_insp, "There was no goat. That was you. You and the goat are one and the same."); return end("goat"); }
            return;
        case Chase:
            there(who(m_boy).pos, 1, "The boy with the case has run for it");
            if (near_(m_boy, 10) && lengthXZ(m_feed.velocity) > 2.2f) engage();
            who(m_boy).pace = 5 - 1.6f * saturate(clock() / 18);
            if (!who(m_boy).walking()) flee(m_boy, 3.4f, 90);
            if (press(m_boy, "tap the case", 2)) return go(Caught);
            if (!near_(m_boy, 45) && clock() > 4) { leave(m_boy, 3); end(engaged() ? "goat" : "undone"); }
            return;
        case Caught:
            if (first()) { halt(m_boy); face(m_boy, YOU); say(m_boy, "Please. I play in twenty minutes. If I go back, I play in the cell."); ask({ { "coin", "Fifteen cents. Go down the other stairs, and through the gate." }, { "back", "Come back with me. He is a man, not a gate." } }); }
            if (picked("coin")) { money(-1); say(m_boy, "THROUGH the gate. Like people. I promise. Thank you, sir."); leave(m_boy, 3.6f); return end("paid"); }
            if (picked("back")) { say(m_boy, "He looked like a gate."); follow(m_boy, 1.3f, 4); return go(Back); }
            return;
        case Back:
            if (m_ran) { there(who(m_insp).pos, 1, "Bring the boy back to Inspector Dunn"); if (!(near_(m_insp, 3.5f) && near_(m_boy, 8))) return; m_ran = false; halt(m_boy); face(m_boy, m_insp); return go(Back); }
            if (first()) { does(m_boy, EventPose::Trombone); who(m_boy).prop = EventThing::Trombone; face(m_insp, m_boy); say(m_insp, "An audition. On my platform. Well? Go on. The next train is in four minutes."); }
            hum(V::Sax, who(m_boy).pos, .8f);
            if (clock() > 9 && clock() - m_dt <= 9) { does(m_boy, A::Stand); say(m_insp, "My father played that. In the band of the Fourth Line. He had one lung and he played that."); say(m_insp, "I see no goat here. Do you see a goat? I see a musician, travelling on official business."); say(m_boy, "Is that a real thing?"); say(m_insp, "It is now. I am writing it down. Run, boy. THROUGH the gate."); leave(m_boy, 3.8f); }
            if (clock() > 11 && !talking()) end("music");
            return;
        }
    }
};

// One bench, two newspapers, nineteen years. Neither remembers what it was about.
class BenchFeud : public IncidentPlay {
    enum { Silence, Carry, Story, End_ };
    int m_a = 0, m_b = 0; int m_trips = 0, m_kind = 0; bool m_atB = false;
    void set() override {
        put(T::Bench, m_at.p(0, m_at.toWall - .4f), m_at.yawOut());
        m_a = cast("Mr Salter", Man, m_at.p(-.62f, m_at.toWall - .42f), m_at.yawOut(), A::SitRead); m_b = cast("Mr Pepper", Man, m_at.p(.62f, m_at.toWall - .42f), m_at.yawOut(), A::SitRead);
        for (int i : { m_a, m_b }) { who(i).fit.seat = .45f; who(i).stays = true; }
    }
    void run() override {
        // Each says something to the other through him; he may pass it on as it is, or as it was meant.
        struct Word { const char* says; const char* true_; const char* kind; };
        static const Word w[4] = {
            { "Tell the gentleman on my left that he is sitting on my newspaper.", "He says that you are sitting on his newspaper.", "He asks whether you have seen the news." },
            { "Tell the gentleman on my right that I sat here first. In nineteen hundred and something.", "He says that he was here first.", "He says that he has always liked it that you sit here." },
            { "Tell him that his bread is too dry for the pigeons.", "Your bread is too dry, he says.", "He wonders where you buy your bread. For the pigeons." },
            { "Tell him that he snores.", "He says that you snore.", "He says that he is glad when he hears you breathing." } };
        switch (stage()) {
        case Silence:
            if (nearSpot(m_at.p(0, m_at.toWall - .4f), 11) && every(9)) bark((int)(clock() / 9) % 2 ? m_b : m_a, (int)(clock() / 9) % 2 ? "Hmpf." : "Hm.", 2.5f);
            if (press(m_at.p(0, m_at.toWall - 1.2f), 1.9f, "ask whether there is room between them")) return go(Carry);
            return;
        case Carry: {
            const int from = m_trips % 2 ? m_b : m_a, to = m_trips % 2 ? m_a : m_b;
            if (first()) {
                if (!m_trips) { say(m_a, "There has been room there for nineteen years."); say(m_b, "Hmpf."); }
                face(from, YOU); say(from, w[m_trips].says);
                ask({ { "true", w[m_trips].true_ }, { "kind", w[m_trips].kind }, { "stop", "He is sitting eighty centimetres away from you." } });
            }
            if (picked("true")) { say(to, m_trips < 2 ? "He would say that." : "Then he can tell me so himself."); ++m_trips; if (m_trips == 4) return go(End_); return go(Carry); }
            if (picked("kind")) { ++m_kind; static const char* const a[4] = { "The news? He wants... Tell him that it is bad. Tell him that it is on page two.", "Has he? He never... Hm. Well. One gets used to a coat.", "At Baum's. It IS dry. I know that it is dry. Baum has died.", "...He said that?" }; say(to, a[m_trips]); ++m_trips; if (m_trips == 4) return go(End_); return go(Carry); }
            if (picked("stop")) { say(m_a, "Is he?"); say(m_b, "So that is what that is."); return go(Story); }
            return;
        }
        case Story:
            if (first()) { say(m_a, "It was about a goose, I believe."); say(m_b, "It was NOT about a goose. It was about what you SAID about the goose."); ask({ { "what", "And what did he say about the goose?" }, { "go", "I will leave you to it." } }); }
            if (picked("what")) { say(m_b, "He said... he said that it... I do not know any more."); say(m_a, "I do not know it either. I have been trying to remember since the spring."); m_kind = 4; return go(End_); }
            if (picked("go")) { say(m_a, "Hm."); say(m_b, "Hmpf."); return end("hmpf"); }
            return;
        case End_:
            if (first()) {
                if (m_kind >= 3) { face(m_a, m_b); face(m_b, m_a); does(m_a, A::SitTalk); does(m_b, A::SitTalk); say(m_a, "You are not a good liar, young man. I have never in my life asked where he buys his bread."); say(m_b, "Where do YOU buy yours?"); say(m_a, "At Klein's. It is soft. I could bring you one."); say(m_b, "Hmpf. ... With seeds."); }
                else { say(m_b, "There. Now I have heard it. Now I know why I do not talk to him."); say(m_a, "Tell him that I heard that."); }
            }
            if (!talking()) end(m_kind >= 3 ? "seeds" : "hmpf");
            return;
        }
    }
};

// It rains, she has one umbrella too many, and it is not for sale.
class UmbrellaLady : public IncidentPlay {
    enum { Stands, Ask, Walk_, Door };
    int m_her = 0; Vec3 m_home;
    void set() override { m_her = cast("Mrs Lindqvist", Woman, spot(0, .4f), m_at.yaw(), A::Wait); who(m_her).carry = FolkCarry::Umbrella; }
    void run() override {
        switch (stage()) {
        case Stands:
            if (near_(m_her, 12) && every(8)) bark(m_her, clock() < 8 ? "You are getting wet, and I have two." : "It was his. He always forgot it. Now I carry it for him, and he always forgets it.", 4);
            if (press(m_her, "stop under her umbrella")) return go(Ask);
            return;
        case Ask:
            if (first()) {
                face(m_her, YOU);
                say(m_her, "I go this way when it rains. We did, you see. He was tall, one could walk under him."); say(m_her, "Walk with me to {to}? You need not talk. You need only be on that side.");
                ask({ { "yes", "I am going that way anyway." }, { "umb", "What was he like?" }, { "no", "I like the rain." } });
            }
            if (picked("umb")) { say(m_her, "He was a tram driver. He rang the bell when he passed our window. For thirty years people looked round, and nobody knew that it was me."); return go(Walk_); }
            if (picked("yes")) { say(m_her, "Nobody is going that way anyway. Thank you."); return go(Walk_); }
            if (picked("no")) { say(m_her, "So did he. He caught cold every time."); return end("no"); }
            return;
        case Walk_: {
            if (first()) { walk(m_her, m_to.at, 1.25f, true); }
            there(m_to.at, 1, "Walk with Mrs Lindqvist to {to}");
            static const char* const t[] = { "Here he once found a glove. We looked for the other one for a year.", "He could not dance. He could stand very well to music.", "That was the bakery. It smelled round the corner. Now it is a place where one is given money.", "You are on the right side. He was on that side.", "One should ring a bell sometimes. For no reason." };
            if (every(9) && !first() && !talking() && near_(m_her, 7)) say(m_her, t[(int)(clock() / 9) % 5]);
            if (!near_(m_her, 12) && every(8)) bark(m_her, "I am waiting. I am good at that.", 3);
            if (arrived(m_her) && near_(m_her, 6) && clock() > 3) return go(Door);
            return;
        }
        case Door:
            if (first()) {
                face(m_her, YOU); say(m_her, "Here. This is where the tram stopped."); say(m_her, "Take it. The umbrella. No, do. I do not want it to forget somebody."); say(m_her, "When it rains, and you see somebody who is getting wet, you will know what to do."); noise(V::HourBell, m_to.road, .5f, 1.5f);
            }
            if (!talking()) end("umbrella");
            return;
        }
    }
};

// 'To the tenants', it says. He would so much like somebody else to read it out.
class Eviction : public IncidentPlay {
    enum { Dithers, Ask, Read, End_ };
    int m_lord = 0, m_t[3] = {}; int m_side = 0;
    void set() override {
        m_lord = cast("Mr Krull", Man, spot(1.2f, -.1f), m_at.yawIn(), A::Paper);
        static const char* const n[3] = { "Mrs Bellini, second floor", "The student, attic", "Mr Otis, ground floor" };
        for (int i = 0; i < 3; ++i) m_t[i] = cast(n[i], i == 0 ? Woman : Man, wall(-1.6f + 1.0f * (float)i), m_at.yawOut(), i == 1 ? A::SitSteps : A::ArmsFolded);
        who(m_t[1]).fit.seat = .16f; for (int t : m_t) who(t).stays = true;
    }
    void run() override {
        switch (stage()) {
        case Dithers:
            if (near_(m_lord, 13) && every(7)) { static const char* const s[] = { "'To the tenants...' No. 'Dear tenants...' No.", "Well? Read it, Krull! We are all here!", "He has lost his glasses. Again. They are on his head." }; const int i = (int)(clock() / 7) % 3; bark(i == 0 ? m_lord : i == 1 ? m_t[0] : m_t[2], s[i], 4); }
            if (press(m_lord, "ask what is in the letter")) return go(Ask);
            return;
        case Ask:
            if (first()) {
                face(m_lord, YOU);
                say(m_lord, "It is from my brother. He owns half the house. The other half is mine. He lives in Florida. It is easy to write letters in Florida."); say(m_lord, "I am to read it out. Twenty dollars more, from the first. I cannot. Mrs Bellini has brought me soup for eleven years.");
                ask({ { "read", "Give it here. I will read it as it stands." }, { "change", "Give it here. I will read it... freely." }, { "half", "If half is yours, then half the letter is yours." }, { "no", "Read your own letters." } });
            }
            if (picked("read")) { m_side = 0; return go(Read); }
            if (picked("change")) { m_side = 1; return go(Read); }
            if (picked("half")) { m_side = 2; return go(Read); }
            if (picked("no")) { say(m_lord, "Yes. Yes. 'To the tenants.' Mrs Bellini, do not look at me like that, you will make me hungry."); return end("no"); }
            return;
        case Read:
            if (first()) {
                for (int t : m_t) face(t, YOU);
                if (m_side == 0) { say(YOU, "'From the first: twenty dollars more. No exceptions. The student may leave.'"); say(m_t[1], "The student is sitting here."); say(m_t[0], "Eleven years of soup, Krull. Every Friday. With the little stars in it."); say(m_lord, "I know. I know about the little stars."); }
                else if (m_side == 1) { say(YOU, "'From the first: the roof is mended, the boiler is mended, and Mr Krull is invited to soup.'"); say(m_t[2], "It says that? From Florida?"); say(m_lord, "It... he has a terrible hand. But yes. I believe that it says that."); say(m_t[0], "Then it is about time that the sun shone on him down there."); }
                else { say(m_lord, "Half? You mean..."); say(YOU, "Ten dollars, not twenty. And ten dollars' worth of roof."); say(m_t[2], "I am a roofer. I have been a roofer for thirty years, on the GROUND floor. Nobody has ever asked."); say(m_lord, "You are a roofer?"); say(m_t[1], "I live under that roof. I can tell you where the holes are. I have named them."); }
            }
            if (!talking()) end(m_side == 0 ? "read" : m_side == 1 ? "free" : "half");
            return;
        }
    }
};
} // namespace

void incidentsNeighbours(IncidentInfos& all) {
    using W = IncidentAfter;
    all.push_back({ "fare", "Goat, sir. Billy", IncidentSpot::Station, incidentzone::any, 7, 22, incidentsky::any, 1.2f, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "law", {
        { "undone", "An inspector and a boy with a big case were having words by the stairs on {street}." },
        { "law", "Said on {street} that a gate is there for a reason. It is. I do not feel well about it." },
        { "goat", "There was no goat on {street}. Inspector Dunn has my description.", 0, W::Rival, "Inspector Dunn", "Ah. The goat man. I have two days left. I have a form for you, it is called 'obstruction by means of a goat'. Fifteen dollars.", 15 },
        { "paid", "Paid fifteen cents for a boy with a trombone on {street}.", 0, W::Word, "A trombonist", "They took me! Third chair! There are three chairs! Here are your fifteen cents, and something from my mother.", 10 },
        { "music", "A boy played for his fare on {street}. Inspector Dunn saw no goat.", 0, W::Thanks, "Inspector Dunn", "My last day was yesterday. The boy came. With the whole band. On the platform! Four trains were late. FOUR. It was wonderful. Take this.", 20 } }, incidentMake<FareDodger> });
    all.push_back({ "bench", "It was not about a goose", IncidentSpot::Wall, incidentzone::any, 9, 19, incidentsky::dry, 1, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "hmpf", {
        { "undone", "Two old men sat on one bench on {street} and read two newspapers at each other." },
        { "hmpf", "Mr Salter and Mr Pepper of {street} still do not talk. Hmpf." },
        { "seeds", "Mr Salter and Mr Pepper of {street} have exchanged a word. The word was 'seeds'.", 0, W::Thanks, "Mr Pepper", "He brings bread. He talks ALL DAY. Nineteen years of it. I cannot get to my newspaper. It is wonderful. He wants you to have this, he is shy.", 20 } }, incidentMake<BenchFeud> });
    all.push_back({ "umbrella", "The other side", IncidentSpot::Pavement, incidentzone::any, 9, 21, incidentsky::wet, 2.2f, false, false, 70, 180, IncidentSpot::Pavement, 0, "undone", "no", {
        { "undone", "A lady with two umbrellas stood in the rain on {street}." },
        { "no", "Said on {street} that I like the rain. It heard me." },
        { "umbrella", "Walked beside Mrs Lindqvist in the rain, on the side where he used to walk. I have his umbrella.", 0, W::Word, "Mrs Lindqvist", "A tram bell rang on Sunday under my window. There has been no tram since the war. I do not ask. Thank you for walking. Buy yourself something warm.", 15 } }, incidentMake<UmbrellaLady> });
    all.push_back({ "letter", "To the tenants", IncidentSpot::Wall, incidentzone::homes, 9, 20, incidentsky::dry, 1, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "no", {
        { "undone", "A man on {street} was not reading out a letter." },
        { "no", "Mr Krull of {street} had to read his own letter." },
        { "read", "Read a letter aloud on {street}, as it stood. The student may leave.", 5, W::Rival, "The student", "You have a clear voice. I heard it in the attic, and I hear it in the cellar where I live now. I am collecting for a door.", 15 },
        { "free", "Read a letter aloud on {street}, rather freely. The roof is to be mended.", 5, W::Thanks, "Mr Krull", "My brother came. From Florida. Angry. He ate the soup. He has mended the boiler HIMSELF. He is staying until Easter. This is from us both.", 25 },
        { "half", "Halved a letter on {street}. Mr Otis turns out to be a roofer.", 10, W::Word, "Mrs Bellini", "The roof is whole! The student misses the holes, he had given them names. We have voted, and you are allowed to sit on our steps.", 15 } }, incidentMake<Eviction> });
}

} // namespace pm
