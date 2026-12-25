// Affairs of the heart, as far as they take place on a pavement: a question on a board, a
// letter for the third floor, a waltz that has to be learned by eight.
#include "IncidentsStage.h"

namespace pm {
namespace {

// She will come round that corner. He will be standing there. Something will be held up.
class Proposal : public IncidentPlay {
    enum { Nervous, Ask, Stand_, Comes, Answer };
    int m_him = 0, m_her = 0, m_sign = 0; bool m_up = false; bool m_early = false;
    void set() override {
        m_him = cast("Walt", Man, spot(0, .2f), m_at.yaw(), A::Wait); m_sign = put(T::SignYes, m_at.p(-1.0f, m_at.toWall - .05f), m_at.yawOut()); prop(m_sign).pitch = -.15f;
        m_her = cast("Edie", Woman, spot(16, 0), m_at.yaw() + PI, A::Bags); give(T::Bouquet, m_him, H::Hand);
    }
    void run() override {
        switch (stage()) {
        case Nervous:
            if (near_(m_him, 13) && every(8)) bark(m_him, clock() < 8 ? "Edie, we have known each other... no. Edie, the weather... NO." : "She comes past here at this time. She has come past here at this time for a hundred and four days.", 4);
            if (press(m_him, "ask why he is talking to his flowers")) return go(Ask);
            return;
        case Ask:
            if (first()) {
                face(m_him, YOU);
                say(m_him, "I was going to say it. But I have lost my voice, about half of it, the half with the words in."); say(m_him, "So I have painted it on a board. But if I hold the board, I cannot hold the flowers. And if I hold neither, I will run away.");
                ask({ { "hold", "I will hold the board. Tell me when." }, { "say", "Throw the board away and say it." }, { "no", "Have you thought about running away?" } });
            }
            if (picked("hold")) { pass(m_sign, YOU, H::Head); say(m_him, "Not before she looks! If she sees it before she sees me, she will think it is an advertisement!"); return go(Stand_); }
            if (picked("say")) { m_voice = true; say(m_him, "Say it. With my mouth. All right. All right. Is it a big word? It is quite a small word."); return go(Comes); }
            if (picked("no")) { say(m_him, "Every evening! For a hundred and four evenings!"); return end("ran"); }
            return;
        case Stand_: {
            const Vec3 behind = spot(-2.4f, .1f);
            there(behind, 1, "Stand behind Walt with the board");
            if (nearSpot(behind, 1.4f)) return go(Comes);
            return;
        }
        case Comes:
            if (first()) { bark(m_him, "There she is. There she is. Is my hat straight? I have no hat.", 4); walk(m_her, spot(1.5f, .1f), 1.2f); face(m_him, m_her); }
            if (!m_voice) {
                aim("Hold the board up when she looks at him");
                const bool looks = lengthXZ(who(m_her).pos - who(m_him).pos) < 5;
                m_moment = looks ? 1.0f : 0.0f;
                if (!m_up && press(m_feed.player, 1, looks ? "hold up the board  - now!" : "hold up the board", 106)) { m_up = true; m_early = !looks; does(m_him, A::Kneel); if (m_early) bark(m_her, "'Will you...' Is that for soap?", 3); return go(Answer); }
            } else aim("Stay where you are. He will manage");
            if (arrived(m_her) && clock() > (m_voice ? 2 : 14)) return go(Answer);
            return;
        case Answer:
            if (first()) {
                halt(m_her); if (lengthXZ(who(m_her).pos - who(m_him).pos) > 2.5f) walk(m_her, spot(1.4f, .1f), 1.5f); face(m_her, m_him); does(m_him, A::Kneel);
                if (m_voice) { say(m_him, "Edie. I. You. The two. I mean: always. If you like."); say(m_her, "Walt Tillman, that is the longest speech you have ever made."); }
                else if (!m_up) { say(m_her, "Walt? Why are you kneeling? Have you lost something? Who is that with the board? Why is it upside down?"); say(m_him, "It is... it says... Edie. It says Edie."); }
                else if (m_early) { say(m_her, "I read it from over there. I thought that it was soap. Then I thought: what if it is not soap?"); }
                else say(m_her, "Oh. Oh, Walt. You have spelt it right. You asked somebody how it is spelt.");
                say(m_her, "Yes. Naturally yes. I have been walking past here for a hundred and four days. I live in the other direction."); say(m_him, "You live in the...?"); does(m_her, A::Clap);
            }
            if (!talking()) { does(m_him, A::Stand); end(m_voice ? "said" : m_up && !m_early ? "board" : "soap"); }
            return;
        }
    }
    bool m_voice = false;
    void dress(EventScene& s, float) const override {
        if (stage() != Answer || clock() < 9) return;
        const float t = clock() - 9;
        for (int i = 0; i < 2; ++i) s.things.push_back({ i ? EventThing::ConfettiA : EventThing::ConfettiB, nykit::pose(who(m_him).pos + Vec3(.4f * (float)i, 2.6f - .5f * std::fmod(t + (float)i, 4.0f), .3f), t + (float)i, 0, 0, .8f) });
    }
};

// The fourth letter this week. The first three went to the dentist on the second floor.
class LoveLetter : public IncidentPlay {
    enum { Hides, Ask, Bring, Reads, Back };
    int m_boy = 0, m_girl = 0, m_paper = 0; int m_ans = 0;
    void set() override {
        m_boy = cast("Milo", Man, wall(0), m_at.yawOut(), A::Pockets); m_paper = give(T::PaperSheet, m_boy, H::Hand);
        m_girl = cast("Celia", Woman, m_to.at + m_to.in * (m_to.toWall - .1f), m_to.yawOut(), A::Sweep);
    }
    void run() override {
        switch (stage()) {
        case Hides:
            if (near_(m_boy, 12) && every(8)) bark(m_boy, clock() < 8 ? "I am not hiding. I am standing behind something." : "Do I look like somebody who can spell 'incomparable'?", 4);
            if (press(m_boy, "ask what he is standing behind")) return go(Ask);
            return;
        case Ask:
            if (first()) {
                face(m_boy, YOU); say(m_boy, "There is somebody, {to}, who sweeps her step in the evening. I have written to her three times. The post brought all three to a dentist."); say(m_boy, "He has answered. He thinks that I should come in.");
                ask({ { "yes", "Give it to me. No dentist." }, { "read", "Read it to me first." }, { "no", "Go to the dentist. He sounds nice." } });
            }
            if (picked("read")) { say(m_boy, "'Dear step-sweeper. The street is cleaner where you have been. I am not. Yours, somebody from the corner.'"); say(YOU, "Do not change a word."); pass(m_paper, YOU, H::Hand); return go(Bring); }
            if (picked("yes")) { pass(m_paper, YOU, H::Hand); say(m_boy, "Do not say that I am tall. I am not tall. She will notice."); return go(Bring); }
            if (picked("no")) { say(m_boy, "He is. That is the terrible thing."); return end("no"); }
            return;
        case Bring:
            there(who(m_girl).pos, 1, "Take the letter to the girl with the broom, {to}");
            if (press(m_girl, "give her the letter")) return go(Reads);
            return;
        case Reads:
            if (first()) {
                pass(m_paper, m_girl, H::Hand); does(m_girl, A::Paper); face(m_girl, YOU);
                say(m_girl, "For me? ... 'The street is cleaner where you have been.' Who writes a thing like that?"); say(m_girl, "Is he the one at the corner who stands behind the lamp post? He is wider than the lamp post, one should tell him.");
                ask({ { "good", "He is kind, and he cannot spell 'incomparable'." }, { "joke", "He is seven feet tall and an admiral." }, { "none", "I am only the post." } });
            }
            if (picked("good")) { m_ans = 1; say(m_girl, "Nobody can spell 'incomparable'. Tell him: I sweep until seven. After that I eat. I do not like to eat alone."); return go(Back); }
            if (picked("joke")) { m_ans = 2; say(m_girl, "Then he can clean the gutter. Tell the admiral that I am expecting him, with a ladder."); return go(Back); }
            if (picked("none")) { m_ans = 3; say(m_girl, "The post does not usually blush. Tell him... tell him that I have kept the broom out."); return go(Back); }
            return;
        case Back:
            if (first()) { does(m_girl, A::Sweep); }
            there(who(m_boy).pos, 1, "Bring Milo the answer");
            if (!press(m_boy, "tell him what she said")) return;
            face(m_boy, YOU); say(m_boy, "Well? Is it the dentist again?");
            if (m_ans == 2) { say(YOU, "She expects an admiral. With a ladder. For the gutter."); say(m_boy, "An ADM... what have you told her? I get dizzy on a kerb! ... Where can one get a ladder?"); walk(m_boy, m_to.at, 2.4f); return end("admiral"); }
            say(YOU, m_ans == 1 ? "She sweeps until seven. Then she eats, and not gladly alone." : "She has left the broom out."); say(m_boy, "What time is it? It is ten to! Is my collar... no, do not say anything. I am going. I am going! Look at me, I am going!"); walk(m_boy, m_to.at, 2.4f);
            return end("seven");
        }
    }
    void dropped() override { end("no"); }
};

// At eight he has to dance with her. It is a quarter to, and he has two left feet and a fish shop.
class DanceLesson : public IncidentPlay {
    enum { Counts, Ask, Lesson, End_ };
    int m_man = 0, m_radio = 0; int m_step = 0, m_miss = 0; int m_want = 0;
    void set() override { m_man = cast("Mr Bruno Haddock", Man, spot(0, .2f), m_at.yawOut(), A::Dance); m_radio = put(T::Radio, m_at.p(1.2f, m_at.toWall - .1f), m_at.yawOut()); }
    void run() override {
        if (near_(m_man, 25)) hum(V::Violin, prop(m_radio).pos, .5f, 1);
        switch (stage()) {
        case Counts:
            if (near_(m_man, 12) && every(8)) bark(m_man, clock() < 8 ? "One, two, three. One, two... four? No." : "I can fillet a sole in nine seconds. Why can I not do THIS?", 4);
            if (press(m_man, "ask what he is counting")) return go(Ask);
            return;
        case Ask:
            if (first()) {
                face(m_man, YOU); say(m_man, "My wife's birthday. Thirty years she has wanted to dance, and I always said: my knee. There is nothing wrong with my knee."); say(m_man, "It is a waltz. It has three. I always have four left over. Show me?");
                ask({ { "yes", "Give me your hand. I am her." }, { "no", "Buy her a fish." } });
            }
            if (picked("yes")) { say(m_man, "You are taller than she is. And you smell less of violets. All right. Lead me."); return go(Lesson); }
            if (picked("no")) { say(m_man, "I have bought her a fish for thirty years."); return end("no"); }
            return;
        case Lesson: {
            // One, two, three: the one is the strong one, and it is the one that he has to be given.
            aim("Press F on every 'one'");
            const float beat = .8f; const int n = (int)(clock() / beat) % 3; const float u = std::fmod(clock(), beat) / beat;
            m_moment = n == 0 && u < .85f ? 1.0f : 0.0f;
            if (every(beat)) { static const char* const c[3] = { "ONE!", "two,", "three," }; bark(m_man, c[n], .75f); if (n == 0) { if (m_want && !m_hit) ++m_miss; m_want = 1; m_hit = false; } }
            does(m_man, A::Dance);
            if (press(who(m_man).pos, 2.6f, m_moment > .5f ? "lead  - now!" : "wait", 107)) { if (m_moment > .5f && !m_hit) { m_hit = true; ++m_step; noise(V::Clatter, who(m_man).pos, .3f, .15f); } else ++m_miss; }
            if (m_step == 5 && m_hit && m_moment > .5f && !m_said) { m_said = true; tell("He has stopped looking at his feet."); }
            if (m_step >= 9 || m_miss >= 14) return go(End_);
            return;
        }
        case End_:
            if (first()) {
                does(m_man, A::Bow);
                if (m_step >= 9) { say(m_man, "Three! There were always three! It goes round! It goes ROUND, why did nobody tell me that it goes ROUND?"); say(m_man, "It is five to eight. I have to go before I forget it. ONE, two, three. ONE, two, three..."); leave(m_man, 1.9f); }
                else { say(m_man, "It is no use. I dance like a crate."); say(YOU, "Tell her that. And then do it anyway."); say(m_man, "Like a crate. For her. ... Yes. She has never seen a crate try."); }
            }
            if (!talking()) end(m_step >= 9 ? "round" : "crate");
            return;
        }
    }
    bool m_hit = false, m_said = false;
};
} // namespace

void incidentsHearts(IncidentInfos& all) {
    using W = IncidentAfter;
    all.push_back({ "proposal", "A hundred and four days", IncidentSpot::Pavement, incidentzone::any, 14, 21, incidentsky::dry, 1.1f, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "ran", {
        { "undone", "A man on {street} was talking to a bunch of flowers." },
        { "ran", "Walt has run away again, for the hundred and fourth time.", 0, W::Word, "Walt", "She asked ME! On day a hundred and five! She said that somebody has to! I said yes, with my mouth!" },
        { "soap", "Held up a board on {street} at the wrong moment. She said yes all the same.", 5, W::Word, "Edie", "We have the board over the sofa. Visitors ask about the soap. Come to supper. There is something here for your trouble.", 15 },
        { "said", "Walt of {street} said it himself. It was a small word.", 0, W::Thanks, "Walt", "I talk all the time now! She says that I should stop! I have a list of things to say, and you are number three on it. Here.", 20 },
        { "board", "Held up a question on {street} at the right moment. She lives in the other direction.", 10, W::Word, "Walt and Edie", "It is in June. You are to hold the board again, we have painted 'I do' on the back. In the envelope is what is needed for a tie.", 30 } }, incidentMake<Proposal> });
    all.push_back({ "loveletter", "The dentist has answered", IncidentSpot::Wall, incidentzone::homes, 15, 19, incidentsky::dry, 1, false, false, 60, 160, IncidentSpot::Wall, 0, "undone", "no", {
        { "undone", "Somebody on {street} was standing behind a lamp post that was narrower than he was." },
        { "no", "Milo's letter did not get there. The dentist sounds nice.", 0, W::Word, "Milo", "I went. He WAS nice. I had two holes. She was in the waiting room. SHE WAS IN THE WAITING ROOM." },
        { "admiral", "Told a girl with a broom that Milo is an admiral. He has gone to find a ladder.", 0, W::Rival, "Milo", "I fell off. Into the azaleas. She laughed so much that she had to sit down next to me. But the trousers, my friend. The trousers were new.", 15 },
        { "seven", "Carried a letter past the dentist. She sweeps until seven.", 0, W::Thanks, "Celia", "He is wider than a lamp post and a great deal warmer. He spelt it at last. It is on the door. This is from us, for the post.", 20 } }, incidentMake<LoveLetter> });
    all.push_back({ "waltz", "It always had three", IncidentSpot::Wall, incidentzone::homes | incidentzone::yards, 16, 21, incidentsky::dry, 1, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "no", {
        { "undone", "A big man was counting to three on {street}, and getting to four." },
        { "no", "Told a fishmonger on {street} to buy his wife a fish." },
        { "crate", "Tried to teach a fishmonger to waltz on {street}. He dances like a crate.", 0, W::Word, "Mrs Haddock", "He danced like a crate. I have never been so happy. We broke a lamp. Please have some smoked eel, and this, for the lesson.", 15 },
        { "round", "Taught a fishmonger to waltz on {street}. It goes round.", 0, W::Thanks, "Mr Bruno Haddock", "ONE, two, three! She cried! I thought that I was standing on her foot! I WAS standing on her foot! She did not care! Take this.", 25 } }, incidentMake<DanceLesson> });
}

} // namespace pm
