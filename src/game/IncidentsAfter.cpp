// Those who come back: somebody who has been looking for him to say thank you, and
// somebody who has been looking for him.
#include "IncidentsStage.h"

namespace pm {
namespace {
const IncidentEnding* owedFor(const IncidentDebt& d) {
    const std::vector<IncidentInfo>& all = incidentKinds();
    if (d.kind < 0 || d.kind >= (int)all.size() || d.ending < 0 || d.ending >= (int)all[(size_t)d.kind].endings.size()) return nullptr;
    return &all[(size_t)d.kind].endings[(size_t)d.ending];
}
IncidentSex sexOf(const char* name) { return incidentPart(name, IncidentSex::Man, 1).sex; }

class Comes : public IncidentPlay {
protected:
    int m_who = 0;
    const IncidentEnding* m_end = nullptr;
    void set() override {
        m_end = owedFor(m_owed);
        const char* name = m_end ? m_end->who : "Somebody";
        m_who = cast(name, (Sort)sexOf(name), spot(0, .2f), m_at.yaw(), A::Wait);
        m_leash = 45;
    }
};

class Thanks : public Comes {
    enum { Looks, Tells, Talk };
    void run() override {
        const char* text = m_end ? m_end->text : "It is you! I have been looking for you.";
        switch (stage()) {
        case Looks:
            if (near_(m_who, 24)) { if (first() || every(9)) { static const char* const hey[] = { "Hello! Hello, you there! Wait!", "It is! It is you! Do not run away!", "Excuse me! I know you! You will not remember me!" }; bark(m_who, hey[dice(3)], 4); does(m_who, EventPose::Wave); } if (!who(m_who).walking() && !near_(m_who, 3.2f) && near_(m_who, 14)) walk(m_who, m_feed.player + normalizeSafe(who(m_who).pos - m_feed.player, m_at.along) * 2.0f, 1.9f); }
            if (near_(m_who, 3.2f)) halt(m_who);
            if (press(m_who, "stop and listen", 2.8f)) return go(Tells);
            return;
        case Tells:
            if (first()) {
                halt(m_who); does(m_who, A::Talk); face(m_who, YOU); say(m_who, text);
                if (m_end && m_end->worth > 0) ask({ { "take", "That is very kind. Thank you." }, { "keep", "Keep it. It was a pleasure." }, { "ask", "And how are you?" } }); else ask({ { "keep", "It was a pleasure." }, { "ask", "And how are you?" } });
            }
            if (picked("ask")) return go(Talk);
            if (picked("take")) { money(m_end->worth); static const char* const t[] = { "No, thank YOU. Now we are even. Well, nearly.", "Spend it on something silly.", "And if you ever need anything, you know. Anything but money." }; say(m_who, t[dice(3)]); return end("took"); }
            if (picked("keep")) { static const char* const k[] = { "You see? I said to them: he will not take it. Then I shall tell everybody instead.", "Then I am going to have to find something heavier next time.", "One does not meet that every day. One meets it here, apparently." }; say(m_who, k[dice(3)]); return end("kept"); }
            return;
        case Talk:
            if (first()) {
                static const char* const h[] = { "How am I? Nobody has asked me that since. I am well. I think that I am well. Yes!", "Better than on that day! On that day I was a disaster with a hat on.", "I sleep, I eat, and I look at strangers differently. One of them might be you.", "I tell the story at dinner. You have become rather handsome in it." };
                say(m_who, h[dice(4)]);
                if (m_end && m_end->worth > 0) ask({ { "take", "Then I will take it gladly." }, { "keep", "That is thanks enough. Keep it." } }); else ask({ { "keep", "I am glad." } });
            }
            if (picked("take")) { money(m_end->worth); say(m_who, "Good. Good! Until the next disaster, then!"); return end("took"); }
            if (picked("keep")) { say(m_who, "Then let me at least shake your hand. There. That is a hand that does something."); return end("kept"); }
            return;
        }
    }
    void undone() override { leave(m_who); end("missed"); }
};

class Rival : public Comes {
    enum { Waits, Tells, Bargain, Angry, Stare };
    int m_pal = -1; float m_step = 0;
    void set() override { Comes::set(); does(m_who, A::ArmsFolded); m_pal = cast("His friend", Man, spot(-1.4f, .4f), m_at.yaw(), A::Lean); who(m_pal).fit.wall = 0; does(m_pal, A::Pockets); }
    void run() override {
        const int worth = m_end ? std::max(5, m_end->worth) : 10;
        switch (stage()) {
        case Waits:
            if (near_(m_who, 18) && (first() || every(9))) bark(m_who, clock() < 9 ? "There. That is the one. I would know that coat anywhere." : "You. A word.", 4);
            if (near_(m_who, 6)) face(m_who, YOU);
            if (press(m_who, "ask what he wants", 2.8f)) return go(Tells);
            return;
        case Tells:
            if (first()) {
                face(m_who, YOU); face(m_pal, YOU); does(m_who, A::OnHips); say(m_who, m_end ? m_end->text : "You owe me something.");
                m_pay = "Fair enough. Here are " + std::to_string(worth) + " dollars.";
                ask({ { "pay", m_pay.c_str() }, { "talk", "Can we talk about it?" }, { "laugh", "You have waited here for days, for that?" }, { "sorry", "I am sorry. That was not right of me." } });
            }
            if (picked("pay")) { money(-worth); say(m_who, "Oh. Just like that? I had prepared a much longer speech."); say(m_pal, "He practised it. In front of the mirror. I was you."); return end("paid"); }
            if (picked("talk")) return go(Bargain);
            if (picked("laugh")) return go(Angry);
            if (picked("sorry")) { say(m_who, "Sorry? You are sorry?"); say(m_pal, "He said that he is sorry."); say(m_who, "I heard him. ... Nobody says that. I do not know what comes next. We have not practised that."); return end("sorry"); }
            return;
        case Bargain:
            if (first()) { say(m_who, "Talk. Go on. My friend here likes to listen. It is his only talent."); ask({ { "half", "Half, and a coffee, and we shake hands." }, { "work", "I will owe you a favour instead." }, { "no", "On second thoughts: no." } }); }
            if (picked("half")) { money(-(worth + 1) / 2); say(m_pal, "He is offering coffee, boss. You like coffee."); say(m_who, "I do like coffee. Half. But a large one."); return end("half"); }
            if (picked("work")) { say(m_who, "A favour. A favour is worth more than money. Do you know how many people owe me money? And how many a favour? You are the first."); return end("favour"); }
            if (picked("no")) return go(Angry);
            return;
        case Angry:
            // Nobody hits anybody. He shoves, and it is a question of standing still longer than he does.
            if (first()) { say(m_who, "Is he laughing? Is he laughing at me?"); say(m_pal, "A little, boss."); }
            aim("Look him in the eye: hold F and stay where you are");
            if (!talking() && every(4)) bark(m_who, clock() < 6 ? "I can stand here all day." : "...I cannot stand here all day. I have an appointment.", 3);
            if (hold(who(m_who).pos, 3.0f, 5, "hold his eye")) { say(m_who, "Fine. FINE. You have a way of looking. Has anybody ever told you that?"); say(m_pal, "Are we going, boss? My feet are cold."); leave(m_who); leave(m_pal); return end("stared"); }
            if (clock() > 30 || (clock() > 3 && !near_(m_who, 7))) { bark(m_who, "Yes, go! Go! And tell them who... tell them that I was here!", 4); return end("walked"); }
            return;
        }
    }
    std::string m_pay;
    void undone() override { end("missed"); }
};
} // namespace

void incidentsAfter(IncidentInfos& all) {
    all.push_back({ "thanks", "Somebody who remembers you", IncidentSpot::Pavement, incidentzone::any, 8, 23, incidentsky::any, 0, false, false, 0, 0, IncidentSpot::Pavement, 0, "missed", "kept", {
        { "missed", "Somebody waved to me on {street}. I did not stop." },
        { "took", "Was thanked on {street}, in words and in dollars." },
        { "kept", "Was thanked on {street}. It was a pleasure." } }, incidentMake<Thanks> });
    all.push_back({ "rival", "Somebody who remembers you too", IncidentSpot::Pavement, incidentzone::any, 8, 23, incidentsky::any, 0, false, false, 0, 0, IncidentSpot::Pavement, 0, "missed", "walked", {
        { "missed", "Two men were waiting for somebody on {street}. I went the other way." },
        { "walked", "Somebody had something to say to me on {street}. I did not hear him out." },
        { "paid", "Paid an old debt on {street}. He had practised the speech." },
        { "half", "Settled an old matter on {street} for half and a coffee." },
        { "favour", "Owe somebody on {street} a favour. I am the first." },
        { "sorry", "Said on {street} that I was sorry. Nobody had practised what comes next." },
        { "stared", "Looked somebody in the eye on {street} until he had an appointment." } }, incidentMake<Rival> });
}

} // namespace pm
