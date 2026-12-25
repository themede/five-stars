// Something has to be somewhere, and whoever should bring it cannot: a parcel, two rings,
// a pot of soup, a cake with five storeys.
#include "IncidentsStage.h"

namespace pm {
namespace {

// Nine minutes, eleven blocks, and a nail.
class PuncturedCourier : public IncidentPlay {
    enum { Kneels, Ask, Run_, Sign, Mend };
    int m_her = 0, m_box = 0, m_clerk = 0, m_pumped = 0;
    void set() override {
        put(T::Bicycle, m_at.p(.9f, m_at.toWall - .3f), m_at.yaw());
        m_her = cast("Kit", Woman, spot(.1f, m_at.toWall - .5f), m_at.yaw(), A::Kneel);
        m_box = put(T::Parcel, m_at.p(-.8f, m_at.toWall - .2f) + Vec3(0, .12f, 0), m_at.yaw());
        m_clerk = cast("Mr Ives", Man, m_to.at + m_to.in * (m_to.toWall - .1f), m_to.yawOut(), A::ArmsFolded);
    }
    void run() override {
        switch (stage()) {
        case Kneels:
            if (near_(m_her, 13) && every(8)) bark(m_her, clock() < 8 ? "A nail. One nail in the whole street, and I found it." : "Six hundred deliveries and never late. Six hundred!", 4);
            if (press(m_her, "ask what is wrong")) return go(Ask);
            return;
        case Ask:
            if (first()) {
                face(m_her, YOU);
                say(m_her, "This has to be {to} in four minutes. If it is late, it is my last."); say(m_her, "It is a violin bow. He plays tonight. The other bow broke. There is always another bow, except when there is not.");
                ask({ { "run", "I have two good legs. Give it to me." }, { "mend", "Have you a patch? I can hold the wheel." }, { "no", "I hope that he can hum." } });
            }
            if (picked("run")) { pass(m_box, YOU, H::Under); say(m_her, "You are a wonderful, wonderful stranger. Do not shake it, do not sit on it, do not stop."); limit(clampf(lengthXZ(m_to.at - m_at.at) / 2.6f + 25, 60, 170)); return go(Run_); }
            if (picked("mend")) return go(Mend);
            if (picked("no")) { say(m_her, "I will tell him that you said so."); return end("no"); }
            return;
        case Run_: {
            there(who(m_clerk).pos, 1, "The bow has to be with Mr Ives, {to}, in time");
            if (press(m_clerk, "hand over the parcel")) return go(Sign);
            return;
        }
        case Sign:
            if (first()) {
                pass(m_box, m_clerk, H::Chest); face(m_clerk, YOU);
                if (!late()) { say(m_clerk, "You are not Kit. You are on time, though, so you are nearly Kit."); say(m_clerk, "Sign here. No, I sign. You see how nervous I am? I do not play for another hour!"); say(m_clerk, "This is for you, and this is for her. Tell her: six hundred and one."); }
                else { say(m_clerk, "Too late for the rehearsal. Not too late for the concert. I have been playing with a borrowed bow, and it has asthma."); say(m_clerk, "I will not write to her firm. Look, I am writing nothing. Here is a blank sheet."); }
            }
            if (!talking()) end(late() ? "late" : "time");
            return;
        case Mend: {
            aim("Hold the wheel and pump");
            if (first()) say(m_her, "You hold, I glue. Now pump. Not like a fire engine! Like a person!");
            m_moment = std::fmod(clock(), 1.6f) > .7f ? 1.0f : 0.0f;
            if (press(m_her, "pump", 2.4f)) { if (m_moment > .5f || m_pumped < 3) ++m_pumped; noise(V::Steam, who(m_her).pos, .3f, .4f, 1); if (m_pumped == 4) bark(m_her, "It holds! It holds! Nobody breathe near it!", 3); }
            if (m_pumped >= 8) { does(m_her, A::Stand); say(m_her, "Two and a half minutes! I can do it, if the lights love me!"); say(m_her, "I owe you a tyre!"); pass(m_box, m_her, H::Back); leave(m_her, 4.8f); prop(0).here = false; return end("mended"); }
            return;
        }
        }
    }
    void dropped() override { if (prop(m_box).on == YOU) { end("kept"); } else end("no"); }
};

// He was to bring them. He is sitting here with a foot like a melon.
class WeddingRings : public IncidentPlay {
    enum { Sits_, Ask, Run_, Church };
    int m_best = 0, m_rings = 0, m_groom = 0, m_bride = 0, m_aunt = 0;
    void set() override {
        m_best = cast("Best man", Man, wall(0), m_at.yawOut(), A::SitSteps); who(m_best).fit.seat = .16f;
        m_rings = give(T::RingBox, m_best, H::Hand);
        m_groom = cast("Groom", Man, m_to.p(-.6f, .4f), m_to.yawOut(), A::Wait); m_bride = cast("Bride", Woman, m_to.p(.6f, .5f), m_to.yawOut(), A::ArmsFolded); m_aunt = cast("Aunt of the groom", Woman, m_to.p(2.0f, .3f), m_to.yaw() + PI, A::Gaze);
        give(T::Bouquet, m_bride, H::Hand);
    }
    void run() override {
        switch (stage()) {
        case Sits_:
            if (near_(m_best, 13) && every(8)) bark(m_best, clock() < 8 ? "They are standing there. They are standing there, and I am sitting here." : "I practised the speech. I did not practise the stairs.", 4);
            if (press(m_best, "ask why he is dressed like that")) return go(Ask);
            return;
        case Ask:
            if (first()) {
                face(m_best, YOU);
                say(m_best, "I fell down eleven steps with the rings in my hand. I saved the rings. Look at my foot. It looks like a melon.");
                say(m_best, "They are {to}. The pastor has a second wedding at the half hour, and he is a Swiss.");
                ask({ { "run", "Give me the box." }, { "carry", "Lean on me. You will bring them yourself." }, { "call", "Shall I call an ambulance?" } });
            }
            if (picked("run")) { pass(m_rings, YOU, H::Hand); limit(clampf(lengthXZ(m_to.at - m_at.at) / 2.7f + 25, 60, 170)); say(m_best, "Run! If they ask for a speech: he once ate a candle! That is the whole speech!"); return go(Run_); }
            if (picked("carry")) { does(m_best, A::Stand); follow(m_best, 1.0f, 1.9f); limit(clampf(lengthXZ(m_to.at - m_at.at) / 1.2f + 40, 90, 300)); say(m_best, "Ow. Ow. Yes. Ow. You are a good... ow... person."); m_with = true; return go(Run_); }
            if (picked("call")) { call(WagonKind::Ambulance); who(m_best).stays = true; say(m_best, "Tell them to go by the church on the way!"); return end("call"); }
            return;
        case Run_:
            there(who(m_groom).pos, 1, m_with ? "Walk the best man to the wedding, {to}" : "Run the rings to the wedding, {to}");
            if (m_with && every(9) && !first() && !talking()) { static const char* const t[] = { "She is too good for him. I say so in the speech. He asked me to.", "We were in school together. He copied from me. That is why he became a clown.", "Is that the church? No. That is a bank. They look so alike." }; say(m_best, t[(int)(clock() / 9) % 3]); }
            if (near_(m_groom, 12) && every(6)) bark(m_aunt, "Somebody is coming! Somebody in the wrong clothes!", 3);
            if (m_with ? near_(m_groom, 5) && near_(m_best, 9) : press(m_groom, "give him the rings")) return go(Church);
            return;
        case Church:
            if (first()) {
                pass(m_rings, m_groom, H::Hand); face(m_groom, m_bride); face(m_bride, m_groom);
                const bool late_ = late();
                if (late_) { say(m_aunt, "The pastor has gone in with the next ones."); say(m_bride, "Then we do it out here. You. You have an honest face. Say something solemn."); say(YOU, "He once ate a candle."); say(m_groom, "That is the speech! That is the whole speech!"); }
                else { say(m_groom, "The rings! They are here! They have come with a stranger!"); say(m_bride, "The stranger is here, the rings are here, the pastor is looking at his watch. Do you, or do you not?"); say(m_groom, "I do! I did not even hear the question, but I do!"); if (m_with) say(m_best, "I have a speech! He once ate a candle!"); }
                does(m_aunt, EventPose::Throw);
            }
            if (!talking()) end(late() ? "street" : m_with ? "both" : "rings");
            return;
        }
    }
    bool m_with = false;
    void dress(EventScene& s, float) const override {
        if (stage() != Church || clock() < 6) return;
        const Vec3 at = m_to.at; const float t = clock() - 6;
        for (int i = 0; i < 3; ++i) s.things.push_back({ i % 2 ? EventThing::Rice : EventThing::ConfettiA, nykit::pose(at + Vec3(.5f * std::sin((float)i * 2 + t), 2.4f - .55f * std::fmod(t + (float)i * .8f, 3.6f), .5f * std::cos((float)i * 3)), t + (float)i, 0, 0, .9f) });
    }
    void dropped() override { if (prop(m_rings).on == YOU) { star(1); end("kept"); } else end("call"); }
};

// It must stay hot, it must stay upright, and it is for somebody who will not say thank you.
class SoupRun : public IncidentPlay {
    enum { Stands, Ask, Carry, Door };
    int m_her = 0, m_pot = 0, m_old = 0; float m_spilt = 0;
    void set() override {
        m_her = cast("Mrs Okafor", Woman, wall(0), m_at.yawOut(), A::Stand); m_pot = give(T::SoupPot, m_her, H::Chest);
        m_old = cast("Mr Grieg", Man, m_to.at + m_to.in * (m_to.toWall - .1f), m_to.yawOut(), A::ArmsFolded); who(m_old).stays = true;
    }
    void run() override {
        switch (stage()) {
        case Stands:
            if (near_(m_her, 12) && every(8)) bark(m_her, clock() < 8 ? "It is getting cold. I am getting cold. Only he is warm, he is in a temper." : "Somebody with steady hands! Is there nobody with steady hands?", 4);
            if (press(m_her, "ask about the pot")) return go(Ask);
            return;
        case Ask:
            if (first()) {
                face(m_her, YOU);
                say(m_her, "For Mr Grieg, {to}. He has been ill. He says that he hates my soup. He eats it all."); say(m_her, "I have my shift in five minutes. You carry it, you do not run, you do not swing. It is pepper soup. It remembers.");
                ask({ { "yes", "I will carry it like a baby." }, { "taste", "May I taste it first?" }, { "no", "I spill things." } });
            }
            if (picked("taste")) { say(m_her, "One spoon. ... Well?"); say(YOU, "I can hear colours."); say(m_her, "Good. Then you know what you are carrying. Go."); pass(m_pot, YOU, H::Chest); return go(Carry); }
            if (picked("yes")) { pass(m_pot, YOU, H::Chest); say(m_her, "Babies you may swing. Go."); return go(Carry); }
            if (picked("no")) { say(m_her, "Everybody spills. The question is on whom."); return end("no"); }
            return;
        case Carry: {
            there(who(m_old).pos, 1, "Carry the soup to Mr Grieg, {to}. Walk, do not run");
            const float v = lengthXZ(m_feed.velocity);
            m_spilt = std::min(1.0f, m_spilt + m_dt * (v > 4.2f ? .05f : 0.0f));
            if (every(4) && v > 4.2f) { bark(YOU, m_spilt < .3f ? "Ow. That is hot." : "There is more soup on me than in it.", 2.5f); }
            if (press(m_old, "give him the soup")) return go(Door);
            return;
        }
        case Door:
            if (first()) {
                pass(m_pot, m_old, H::Chest); face(m_old, YOU);
                say(m_old, "Soup. Again. Tell her that it is too hot.");
                if (m_spilt > .45f) { say(m_old, "And that it is too little. What have you done, bathed in it?"); say(YOU, "It remembers."); }
                else { say(m_old, "Tell her that it is too much. ... It is still warm. She has never sent anybody who brought it warm."); say(m_old, "Tell her... no. I will tell her myself. When I can do the stairs."); }
            }
            if (!talking()) end(m_spilt > .45f ? "half" : "hot");
            return;
        }
    }
    void dropped() override { if (prop(m_pot).on == YOU) end("ate"); else end("no"); }
};

// Five storeys, a hundred candles, one hand short.
class CakeCarry : public IncidentPlay {
    enum { Stands, Ask, Together, Party };
    int m_a = 0, m_cake = 0, m_old = 0, m_kid = 0; float m_tilt = 0; bool m_dent = false;
    void set() override {
        m_a = cast("Baker's girl", Woman, wall(.3f), m_at.yawOut(), A::Stand); m_cake = give(T::CakeBox, m_a, H::Chest);
        m_old = cast("Great-grandmother", Woman, m_to.p(0, m_to.toWall - .2f), m_to.yawOut(), A::Stand); m_kid = cast("Great-grandson", Boy, m_to.p(1.0f, m_to.toWall - .5f), m_to.yawOut(), A::Clap);
        who(m_old).scale = .84f;
    }
    void run() override {
        switch (stage()) {
        case Stands:
            if (near_(m_a, 12) && every(8)) bark(m_a, clock() < 8 ? "Do not touch me. Nobody touch me. I am holding a hundred years." : "My arms are asleep. My arms are asleep and the rest of me is not.", 4);
            if (press(m_a, "offer to help")) return go(Ask);
            return;
        case Ask:
            if (first()) {
                face(m_a, YOU);
                say(m_a, "She is a hundred today, {to}, and my partner has seen a mouse and gone home."); say(m_a, "I carry. You go in front, slowly, and clear the way. If you run, I run, and then we are all wearing it.");
                ask({ { "lead", "I will go first. Tell me if I am too quick." }, { "carry", "Give it to me, you go first." }, { "no", "I am on a diet." } });
            }
            if (picked("lead")) { follow(m_a, 1.6f, 2.6f); return go(Together); }
            if (picked("carry")) { m_mine = true; pass(m_cake, YOU, H::Chest); say(m_a, "Oh. Oh, my arms. They are waking up. They are furious."); follow(m_a, 1.4f, 3); return go(Together); }
            if (picked("no")) { say(m_a, "It is not for you! It is for a century!"); return end("no"); }
            return;
        case Together: {
            there(who(m_old).pos, 1, m_mine ? "Carry the cake to the birthday, {to}. Gently" : "Lead the cake to the birthday, {to}. Not too quickly");
            const float v = lengthXZ(m_feed.velocity);
            m_tilt = std::max(0.0f, m_tilt + (v > (m_mine ? 3.0f : 3.6f) ? .16f : -.05f) * m_dt);
            if (m_tilt > .5f && every(3)) bark(m_a, "Slower! It is leaning! It is the Tower of Pisa with cherries!", 2.6f);
            if (m_tilt > 1 && !m_dent) { m_dent = true; bark(m_a, "We have lost a storey. We have lost the marzipan storey.", 4); }
            if (every(12) && !first() && m_tilt < .3f && !talking()) say(m_a, clock() < 14 ? "She was a pilot. A hundred years ago one could simply be a pilot." : "The candles alone weigh a pound.");
            if (near_(m_old, 4) && near_(m_a, 10)) return go(Party);
            return;
        }
        case Party:
            if (first()) {
                if (!m_mine) { halt(m_a); } pass(m_cake, m_kid, H::Chest); face(m_old, YOU);
                say(m_kid, "Oma! Oma! It has FIVE floors!"); 
                if (m_dent) say(m_kid, "Four! It has four, and a cellar!");
                say(m_old, "A hundred candles? By the time the last one is lit I shall be a hundred and one."); say(m_old, "You. You walk like somebody who has flown. Come here. I am going to give you a kiss, and there is nothing that you can do about it.");
                say(m_a, "I am going to sit down now. For about a year.");
            }
            if (!talking()) end(m_dent ? "dent" : "whole");
            return;
        }
    }
    bool m_mine = false;
    void dropped() override { if (prop(m_cake).on == YOU) end("ate"); else end("no"); }
};
} // namespace

void incidentsErrands(IncidentInfos& all) {
    using W = IncidentAfter;
    all.push_back({ "courier", "Six hundred and one", IncidentSpot::Wall, incidentzone::any, 9, 20, incidentsky::any, 1.2f, false, false, 110, 280, IncidentSpot::Wall, 0, "undone", "no", {
        { "undone", "A courier knelt on {street} and looked at a nail." },
        { "no", "Kit the courier was late on {street}, for the first time." },
        { "time", "Ran a violin bow across town for a courier called Kit. In time.", 30, W::Word, "Kit", "Six hundred and one! They have given me a bell! And he played, I stood at the back. This is half of the bonus.", 25 },
        { "late", "Ran a violin bow across town for a courier called Kit. Nearly in time.", 15, W::Word, "Kit", "He wrote to the firm after all. He wrote: 'the bow came with a gentleman'. They think that I have staff now." },
        { "mended", "Mended Kit's tyre on {street} with glue and hurry.", 5, W::Thanks, "Kit", "The lights loved me! All eleven! I owed you a tyre. Here is the price of a tyre. I have rubbed the nail for luck.", 20 },
        { "kept", "Still have a parcel that belonged to a courier called Kit. It is a violin bow.", 0, W::Rival, "Kit", "Six hundred, and then you. They took it out of my pay. I have come for my pay.", 40 } }, incidentMake<PuncturedCourier> });
    all.push_back({ "rings", "A foot like a melon", IncidentSpot::Wall, incidentzone::homes | incidentzone::busy, 10, 17, incidentsky::dry, 1.1f, false, false, 90, 220, IncidentSpot::Pavement, 0, "undone", "call", {
        { "undone", "A man in a morning coat sat on a step on {street} and swore quietly." },
        { "call", "Called an ambulance for a best man on {street}. The wedding waited, I hope." },
        { "rings", "Ran two rings to a wedding. The groom said yes before the question.", 20, W::Word, "Groom", "We are back! There was a lake! There is a chair for you at our table, and this is what was left in the hat.", 30 },
        { "both", "Walked a best man with a foot like a melon to a wedding, rings and speech and all.", 20, W::Thanks, "Best man", "The foot is a foot again! I have told the story eleven times. In the story you carry me. Here, that is from the aunt.", 35 },
        { "street", "Married two people on a pavement with one sentence. The sentence was about a candle.", 20, W::Word, "Bride", "The pastor says that it counts. My aunt says that it counts double. We have framed your sentence. This is for a candle.", 25 },
        { "kept", "Kept two wedding rings that a man on a step had trusted me with.", 40, W::Rival, "Best man", "I can walk again. I have been walking about, looking for one face. They married with two curtain rings. You will pay for the real ones.", 60 } }, incidentMake<WeddingRings> });
    all.push_back({ "soup", "It remembers", IncidentSpot::Wall, incidentzone::homes, 10, 20, incidentsky::any, 1.1f, false, false, 80, 200, IncidentSpot::Wall, 0, "undone", "no", {
        { "undone", "A woman on {street} was holding a pot and looking at the time." },
        { "no", "Would not carry Mrs Okafor's soup on {street}. I spill things." },
        { "ate", "Mrs Okafor's soup never got to Mr Grieg. It got to me.", 0, W::Rival, "Mrs Okafor", "He waited at the window with a spoon. With a SPOON. You will pay for the pot, and you will be ashamed. The second is free.", 20 },
        { "half", "Carried a pot of soup to Mr Grieg. He got half. My coat got the rest.", 5, W::Word, "Mrs Okafor", "He says that you came like a fountain. He laughed. He has not laughed since March. Here is something for the cleaning.", 12 },
        { "hot", "Carried a pot of soup to Mr Grieg, warm and nearly full.", 10, W::Thanks, "Mrs Okafor", "He came down the stairs! All of them! To complain! We talked until eleven. Sit, there is some for you, and take this.", 20 } }, incidentMake<SoupRun> });
    all.push_back({ "cake", "A hundred years, five storeys", IncidentSpot::Wall, incidentzone::homes | incidentzone::busy, 11, 18, incidentsky::dry, 1, false, false, 70, 180, IncidentSpot::Wall, 0, "undone", "no", {
        { "undone", "A girl on {street} was holding a very large box very still." },
        { "no", "Did not help with a cake on {street}. It was for a century." },
        { "ate", "Walked off with a birthday cake for a hundred-year-old. It had cherries.", 0, W::Rival, "Great-grandson", "Oma blew out one match. On a bun. She said it was a lovely bun. You owe my Oma a cake.", 35 },
        { "dent", "Brought a cake to a hundredth birthday. It had lost a storey on the way.", 10, W::Word, "Great-grandmother", "At my age one is glad of four storeys, dear. I flew under a bridge once, and lost more than that. Buy yourself something." , 15 },
        { "whole", "Brought a five-storey cake to a hundredth birthday without losing a cherry.", 20, W::Thanks, "Great-grandmother", "There is my pilot. I kept you a slice, and then I ate it. So here is money instead, one must be practical.", 30 } }, incidentMake<CakeCarry> });
}

} // namespace pm
