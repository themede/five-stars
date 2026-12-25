// The town coming apart in small ways: a hydrant with its head off, a plank over a
// pavement, two men and a sofa, a cradle that has stopped half way up a house.
#include "IncidentsStage.h"

namespace pm {
namespace {

// A lorry took its cap off in passing. The street has a fountain now.
class BurstHydrant : public IncidentPlay {
    enum { Spouts, Key, Turn_, Dry };
    int m_pipe = 0, m_key = 0, m_man = 0, m_kid[3] = {};
    float m_jet = 1;
    bool m_longer = false;
    void set() override {
        m_pipe = put(T::BrokenHydrant, m_at.p(0, -m_at.toKerb + .25f), m_at.yawOut());
        m_man = cast("Shoe seller", Man, wall(-2), m_at.yawOut(), A::OnHips);
        m_key = put(T::HydrantKey, spot(-6, m_at.toWall), m_at.yaw());
        for (int i = 0; i < 3; ++i) m_kid[i] = cast(i ? (i == 1 ? "Boy in a vest" : "Small brother") : "Girl in rubber boots", i ? Boy : Girl, spot(1.4f + .9f * (float)i, i % 2 ? .2f : -.4f), m_at.yaw() + PI, A::Dance);
    }
    void dress(EventScene& s, float) const override {
        if (m_jet < .03f) return;
        const Vec3 at = prop(m_pipe).pos + Vec3(0, .35f, 0);
        const float t = (float)std::fmod(m_feed.seconds, 1000.0), h = 3.6f * m_jet;
        s.things.push_back({ EventThing::Jet, eventSpan(at, at + Vec3(.1f * std::sin(t * 9), h, .1f * std::cos(t * 7)), .30f) });
        for (int i = 0; i < 3; ++i) s.things.push_back({ EventThing::SplashRing, nykit::pose(Vec3(at.x + .9f * std::sin((float)i * 2.1f), .03f, at.z + .9f * std::cos((float)i * 2.1f)), t * .7f + (float)i, 0, 0, (.7f + .3f * std::sin(t * 6 + (float)i * 2)) * m_jet) });
        for (int i = 0; i < 6; ++i) { const float u = wrap01(t * .9f + (float)i / 6), a = (float)i * 2.4f; s.puffs.push_back({ at + Vec3(std::sin(a) * u * 1.5f, h * (1 - .8f * u * u), std::cos(a) * u * 1.5f), Vec3(std::sin(a), -2 * u, std::cos(a)), .5f + .5f * u, .26f * (1 - u) * m_jet, true, (float)i * .16f }); }
    }
    void run() override {
        const Vec3 pipe = prop(m_pipe).pos;
        if (m_jet > .05f) hum(V::Steam, pipe, .8f * m_jet, 1);
        switch (stage()) {
        case Spouts:
            if (near_(m_man, 20) && every(8)) { bark(m_man, clock() < 8 ? "My cellar! I have four hundred left shoes in that cellar!" : "The right ones are upstairs! Of all the shoes!", 4); bark(m_kid[0], clock() < 8 ? "It is the SEA!" : "Again! Again!", 3); }
            if (press(prop(m_key).pos, 1.8f, "pick up the big key")) { pass(m_key, YOU, H::Hand); return go(Key); }
            if (press(m_kid[0], "ask who did this", 1.8f)) { face(m_kid[0], YOU); say(m_kid[0], "A lorry did. We only thanked it."); say(m_kid[1], "The water man left his key by the wall and went to find a telephone. Do not tell him where it is!"); }
            return;
        case Key:
            if (first()) { bark(m_kid[1], "No! Not the key!", 3); ask({ { "off", "The shoes are drowning. Off it goes." }, { "five", "Five more minutes. Then I turn it off." } }); }
            if (picked("five")) {
                for (int k : m_kid) does(k, EventPose::Cheer);
                bark(m_man, "Five MINUTES? They are left shoes, but they have FEELINGS!", 4); return go(Key + 10);
            }
            if (picked("off")) return go(Turn_);
            return;
        case Key + 10:
            aim("Let them have their sea a little longer");
            if (every(5) && !first()) bark(m_kid[dice(3)], dice(2) ? "I am a whale!" : "I am a fish! No, I am a wet dog!", 3);
            if (clock() > 14) { m_longer = true; return go(Turn_); }
            return;
        case Turn_:
            aim("Turn off the water: hold F at the hydrant");
            if (nearSpot(pipe, 2.6f) && m_feed.held) m_jet = std::max(0.0f, m_jet - .22f * m_dt);
            hold(pipe, 2.6f, 1000, "turn the key");
            if (every(1) && m_feed.held && nearSpot(pipe, 2.6f)) noise(V::Clatter, pipe, .3f, .4f);
            if (m_jet <= .01f) { m_jet = 0; return go(Dry); }
            return;
        case Dry:
            if (first()) {
                for (int k : m_kid) { does(k, A::ArmsFolded); face(k, YOU); }
                does(m_man, A::Stand); face(m_man, YOU);
                say(m_man, "Dry! Three hundred and ninety saved! Do you know anybody with two left feet? For that person I have a price.");
                say(m_kid[0], m_longer ? "You gave us five minutes. Grown-ups say five minutes and then it is one." : "We had a sea and now we have a puddle.");
                say(m_kid[2], "I like the puddle.");
            }
            if (!talking()) end(m_longer ? "sea" : "dry");
            return;
        }
    }
};

// It is over his head. He is reading, and the plank has been thinking about it since noon.
class LoosePlank : public IncidentPlay {
    enum { Creaks, Falls, Dust, Foreman };
    int m_reader = 0, m_plank = 0, m_boss = 0, m_scaffold = 0; bool m_pulled = false, m_shout = false; float m_fall = 0;
    void set() override {
        m_scaffold = put(T::Scaffold, m_at.p(0, m_at.toWall - .15f), m_at.yaw());
        m_plank = put(T::Plank, m_at.p(0, m_at.toWall - .75f) + Vec3(0, 3.95f, 0), m_at.yaw());
        m_reader = cast("Reader", Man, spot(.2f, m_at.toWall - 1.35f), m_at.yawOut(), A::Paper);
        m_boss = cast("Foreman", Man, spot(5.5f, .2f), m_at.yaw() + PI, A::Cup);
    }
    void run() override {
        IncidentProp& p = prop(m_plank);
        switch (stage()) {
        case Creaks:
            if (near_(m_reader, 16)) {
                m_fall += m_dt;
                p.roll = .05f * std::sin(m_fall * 3) * saturate(m_fall / 8) + .10f * saturate((m_fall - 6) / 8);
                if (every(4)) { noise(V::Hammer, p.pos, .35f, .5f); if (m_fall > 3) tell("Something creaks up there. A plank has come loose, and somebody is reading right under it."); }
            }
            if (press(m_reader, "pull him away", 2.5f)) { m_pulled = true; straight(m_reader, spot(-2.6f, -.4f), 4.5f); bark(m_reader, "Sir! I am on the last page!", 3); return go(Falls); }
            if (!m_shout && press(who(m_reader).pos - m_at.in * 3.2f, 1.6f, "shout: look out above!")) {
                m_shout = true; engage(); bark(YOU, "Look out! Above you!", 3); bark(m_reader, "Above me? There is only a plank above m...", 3); straight(m_reader, spot(1.9f, -.6f), 3.6f); return go(Falls);
            }
            if (m_fall > 26) return go(Falls);
            return;
        case Falls: {
            const float t = std::max(0.0f, clock() - (m_pulled || m_shout ? .9f : 0));
            p.pos.y = std::max(.06f, 3.95f - 4.9f * t * t); p.roll = .15f + std::min(t, .87f) * 1.2f;
            if (p.pos.y <= .07f) { p.roll = .0f; p.yaw += .35f; noise(V::Clatter, p.pos, 1.5f, 1.2f); return go(Dust); }
            return;
        }
        case Dust:
            if (first()) {
                if (m_pulled || m_shout) {
                    does(m_reader, A::Stand); face(m_reader, YOU); walk(m_boss, spot(2.6f, -.2f), 2.6f);
                    say(m_reader, "That was... That is where I was."); say(m_reader, "I was on the last page. I would never have known that it was the gardener.");
                    return go(Foreman);
                }
                // It takes his hat and leaves him the rest.
                bark(m_reader, "MY HAT!", 3); straight(m_reader, spot(-2.2f, -.4f), 3); does(m_reader, A::OnHips); walk(m_boss, spot(2.6f, -.2f), 2.6f);
            }
            if (clock() > 3) { say(m_boss, "Is it only the hat? Tell me that it is only the hat!"); say(m_reader, "It was a good hat!"); end(engaged() ? "hat" : "undone"); }
            return;
        case Foreman:
            if (talking() || !arrived(m_boss)) { if (clock() < 20) return; }
            if (!asked()) {
                face(m_boss, YOU);
                say(m_boss, "I said tie it. I said it at seven. I wrote it on the plank! Look, it says TIE ME.");
                ask({ { "stop", "Nobody walks under this until it is all tied. Nobody." }, { "money", "And what is it worth to you that I saw nothing?" }, { "coffee", "Sit down. Finish your coffee. Then tie it." } });
            }
            if (picked("stop")) { say(m_boss, "You are right. JOE! Close the pavement! And bring string! All the string!"); return end("tied"); }
            if (picked("money")) { say(m_boss, "Thirty. And I feel sick, and it is not the coffee."); money(30); return end("hush"); }
            if (picked("coffee")) { say(m_boss, "My hands shake. I have four children. How many do you have, reader?"); say(m_reader, "A cat. She would have read on without me."); return end("coffee"); }
            return;
        }
    }
};

// It went in when the house was built. It does not mean to come out.
class WedgedSofa : public IncidentPlay {
    enum { Stuck, Talk, Turn1, Turn2, Turn3, Free_ };
    int m_a = 0, m_b = 0, m_sofa = 0, m_wrong = 0;
    void set() override {
        m_sofa = put(T::Sofa, m_at.p(0, m_at.toWall - .5f) + Vec3(0, .25f, 0), m_at.yaw() + HALF_PI); prop(m_sofa).roll = .35f;
        m_a = cast("Gus", Man, spot(1.25f, m_at.toWall - .6f), m_at.yaw() + PI, A::Lean); who(m_a).fit.wall = .3f;
        m_b = cast("Other Gus", Man, spot(-1.25f, m_at.toWall - .6f), m_at.yaw(), A::OnHips);
    }
    void run() override {
        IncidentProp& s = prop(m_sofa);
        auto turn_ = [&](const char* says, const char* q, const char* good, const char* bad, const char* bad2, const char* yes, const char* no, int next) {
            if (first()) { say(m_a, says); say(m_b, q); if (dice(2)) ask({ { "bad", bad }, { "good", good }, { "bad2", bad2 } }); else ask({ { "good", good }, { "bad2", bad2 }, { "bad", bad } }); }
            if (picked("good")) { say(m_a, yes); noise(V::Clatter, s.pos, .5f, .6f); s.yaw += .28f; s.pos -= m_at.in * .22f; go(next); }
            else if (picked("bad") || picked("bad2")) { ++m_wrong; say(m_b, no); noise(V::Hammer, s.pos, .8f, .6f); s.roll += .12f; go(next); }
        };
        switch (stage()) {
        case Stuck:
            if (near_(m_a, 13) && every(6)) { static const char* const q[] = { "To me!", "To you!", "To whom?", "Not my thumb! Not my THUMB!" }; const int i = (int)(clock() / 6) % 4; bark(i % 2 ? m_b : m_a, q[i], 3); if (i == 3) noise(V::Hammer, s.pos, .5f, .5f); }
            if (press(s.pos, 2.4f, "offer advice")) return go(Talk);
            return;
        case Talk:
            if (first()) {
                face(m_a, YOU); face(m_b, YOU);
                say(m_a, "Advice! Good! We have been in this door since ten o'clock."); say(m_b, "I am Gus. He is Gus. It is Gus and Gus Removals. That is not the problem.");
                say(m_a, "The problem is that it went in. So it must go out. It is geometry."); 
                ask({ { "help", "Let me look at it. You take that end." }, { "saw", "Have you got a saw?" }, { "window", "Try the window." } });
            }
            if (picked("help")) return go(Turn1);
            if (picked("saw")) { say(m_b, "A saw. He says a saw. Gus, he says a saw."); say(m_a, "It is a widow's sofa. Her husband proposed on it. We do not saw."); say(m_a, "...How big a saw?"); return end("saw"); }
            if (picked("window")) { say(m_a, "The window! Third floor! Out, down, a pavement, a policeman! No. We did that once."); return end("no"); }
            return;
        case Turn1: turn_("The back is against the frame.", "So which way up does it go?", "On its end. Stand it up like a clock.", "Flat, and push harder.", "Upside down.", "On its end! Like a clock! It ticks! It is moving!", "That was the door frame. The door frame was fine before.", Turn2); return;
        case Turn2: turn_("Now the arm is caught.", "The left arm. Its left, not my left.", "Hook the arm round the frame first, then swing the back.", "Take off your jacket.", "Pull. Both of you. Towards each other.", "Round... the corner... like a dancer! I am dancing, Gus!", "I am now wearing this sofa.", Turn3); return;
        case Turn3: turn_("One leg. One leg is still in the house.", "It wants to stay. I understand it.", "Legs unscrew.", "Kick it.", "Ask the widow if she needs the leg.", "They UNSCREW? Fourteen years, Gus! Fourteen years, and they unscrew!", "It has come off. So legs do come off.", Free_); return;
        case Free_:
            if (first() || (s.pos.y > .01f)) { s.pos.y = std::max(0.0f, s.pos.y - .5f * m_dt); s.roll = moveTowards(s.roll, 0, 1.2f * m_dt); }
            if (clock() > 1.5f && !asked()) {
                does(m_a, A::Clap); does(m_b, A::Clap);
                say(m_a, m_wrong > 1 ? "It is out. So is most of the door, but it is out." : "It is out! And the door is still a door!");
                say(m_b, "Sit down. Go on. Whoever gets it out sits first. That is the law of the trade.");
                ask({ { "sit", "Only for a moment." }, { "bye", "The widow first. Good luck with the stairs at the other end." } });
            }
            if (picked("sit")) { say(YOU, "It is a very good sofa. I see how one could propose on it."); return end(m_wrong > 1 ? "door" : "sofa"); }
            if (picked("bye")) { say(m_a, "Stairs? At the other end? Gus, did you ask about the other end?"); return end(m_wrong > 1 ? "door" : "sofa"); }
            return;
        }
    }
};

// Up there the sun is shining, he says, and the pigeons are kind, but it is past lunch.
class StuckWasher : public IncidentPlay {
    enum { Hangs, Talk, Winch_, Down };
    int m_man = 0, m_cradle = 0, m_winch = 0, m_porter = 0; float m_high = 7.2f; int m_slips = 0; bool m_bun = false;
    void set() override {
        const float out = m_at.toWall - .55f;
        m_cradle = put(T::Cradle, m_at.p(0, out) + Vec3(0, m_high, 0), m_at.yaw());
        m_man = cast("Window washer", Man, m_at.p(0, out), m_at.yawOut(), A::Wipe); who(m_man).up = m_high + .1f; who(m_man).stays = true;
        m_winch = put(T::Winch, m_at.p(-2.6f, m_at.toWall - .2f), m_at.yawOut());
        m_porter = cast("Porter", Man, wall(-3.8f), m_at.yawOut(), A::OnHips);
    }
    void dress(EventScene& s, float) const override {
        const Vec3 c = prop(m_cradle).pos;
        for (float x : { -1.1f, 1.1f }) s.things.push_back({ EventThing::Rope, eventSpan(c + m_at.along * x + Vec3(0, 1.0f, 0), Vec3(0, m_high + 7, 0) + m_at.p(x, m_at.toWall - .1f), .03f) });
        s.things.push_back({ EventThing::Rope, eventSpan(prop(m_winch).pos + Vec3(0, .8f, 0), Vec3(0, m_high + 7, 0) + m_at.p(-1.1f, m_at.toWall - .1f), .03f) });
    }
    void run() override {
        prop(m_cradle).pos.y = m_high; who(m_man).up = m_high + .1f;
        const Vec3 winch = prop(m_winch).pos;
        switch (stage()) {
        case Hangs:
            if (near_(m_porter, 18) && every(8)) { bark(m_man, clock() < 8 ? "Hello! Down there! Has anybody noticed that I am still up here?" : "I have now washed this window nine times!", 4); if (clock() > 8) bark(m_porter, "The motor is dead. The hand winch is for two. I have one back.", 4); }
            if (press(m_porter, "ask about the man up there")) return go(Talk);
            return;
        case Talk:
            if (first()) {
                face(m_porter, YOU);
                say(m_porter, "Since eleven. The motor said 'tock' and that was that."); say(m_porter, "By hand it goes, but the pawl skips. One has to let it down on the click. I have the brake, you have the crank.");
                say(m_man, "Tell him about the bun!"); say(m_porter, "He would also like a bun.");
                ask({ { "crank", "You brake, I crank." }, { "brigade", "Call the brigade. They have a ladder." }, { "view", "How is the view?" } });
            }
            if (picked("crank")) return go(Winch_);
            if (picked("brigade")) { call(WagonKind::FireEngine); say(m_man, "The big ladder? I have always wanted to come down the big ladder!"); return end("ladder"); }
            if (picked("view")) { say(m_man, "Magnificent! There is a woman on the fourth floor who waters plastic flowers!"); m_bun = true; return go(Talk + 10); }
            return;
        case Talk + 10:
            if (first()) ask({ { "crank", "Come down and tell me about it. You brake, I crank." }, { "brigade", "Enjoy it. I will ring the brigade." } });
            if (picked("crank")) return go(Winch_);
            if (picked("brigade")) { call(WagonKind::FireEngine); say(m_porter, "They will be a while. There is a cat somewhere. There is always a cat."); return end("ladder"); }
            return;
        case Winch_: {
            m_moment = std::fmod(clock(), 1.9f) > .8f ? 1.0f : 0.0f;
            char line[96];
            std::snprintf(line, sizeof line, "Let him down on the click: %.0f m to go", (double)std::max(0.0f, m_high - .3f));
            aim(line);
            if (every(1.9f)) noise(V::Clatter, winch, .35f, .3f);
            m_best_ = std::max(.25f, m_best_);
            if (press(winch, 2.2f, m_moment > .5f ? "crank  - now!" : "crank", 103)) {
                if (m_moment > .5f) m_best_ = std::max(.25f, m_best_ - 1.0f);
                else { ++m_slips; m_best_ = std::max(.25f, m_best_ - .4f); noise(V::Clatter, winch, 1, .6f); bark(m_man, m_slips % 2 ? "Whoa! WHOA! I have a bucket up here!" : "That was one floor! I counted one floor!", 3); }
            }
            m_high = moveTowards(m_high, m_best_, (m_slips && m_moment < .5f ? 1.8f : 1.1f) * m_dt);
            if (m_high <= .26f) return go(Down);
            return;
        }
        case Down:
            if (first()) {
                does(m_man, A::Stretch); face(m_man, YOU);
                say(m_man, "The ground! It is so wide! Hello, ground."); 
                if (m_bun) say(m_man, "She waters them every day at noon. I waved. She waved. With the can.");
                say(m_porter, "Go up by the stairs and ask her whether she has a bun."); say(m_man, "You know, I believe that I shall.");
            }
            if (!talking()) end(m_bun ? "flowers" : m_slips > 1 ? "bumpy" : "down");
            return;
        }
    }
    float m_best_ = 7.2f;
    void dropped() override { call(WagonKind::FireEngine); end("ladder"); }
};
} // namespace

void incidentsWorks(IncidentInfos& all) {
    using W = IncidentAfter;
    all.push_back({ "hydrant", "Four hundred left shoes", IncidentSpot::Kerb, incidentzone::homes | incidentzone::busy, 10, 20, incidentsky::hot, 1.4f, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "undone", {
        { "undone", "There was a fountain on {street} that nobody had ordered." },
        { "dry", "Turned off a hydrant on {street}. There is a puddle left, and one child who likes it.", 10, W::Word, "Shoe seller", "I have found him! A man with two left feet! A dancer! He bought eleven! This is your part of it.", 25 },
        { "sea", "Gave three children five more minutes of the sea on {street}, then turned it off.", 10, W::Thanks, "Girl in rubber boots", "It is the five minutes man! We drew you a whale. You are the whale. And the shoe man says to give you this.", 15 } }, incidentMake<BurstHydrant> });
    all.push_back({ "plank", "The last page", IncidentSpot::Wall, incidentzone::any, 8, 17, incidentsky::any, 1, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "hat", {
        { "undone", "Something heavy fell off a scaffold on {street}. It hit a hat." },
        { "hat", "A plank came down on {street}. It got the hat, and only the hat." },
        { "tied", "Pulled a reader from under a plank on {street}, and had the pavement closed.", 0, W::Word, "Reader", "It was not the gardener! There was a page stuck to the last page! I would like you to have the book, and the price of another.", 20 },
        { "hush", "Took thirty dollars on {street} for not having seen a plank.", 0, W::Rival, "Foreman", "I told them myself. I could not sleep. So now I have paid the fine, and I would like the thirty.", 30 },
        { "coffee", "Pulled a reader from under a plank on {street}. The foreman needed to sit down.", 0, W::Thanks, "Foreman", "All tied. Every one. I check them twice, and then I hear you say: sit down. My wife packed this for you.", 20 } }, incidentMake<LoosePlank> });
    all.push_back({ "sofa", "Gus and Gus", IncidentSpot::Wall, incidentzone::homes, 9, 19, incidentsky::dry, 1, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "no", {
        { "undone", "Two men and a sofa stood in a doorway on {street}. The sofa was winning." },
        { "no", "Two men called Gus are still in a doorway on {street} with a sofa." },
        { "saw", "Said the word saw on {street}. I am not proud of it.", 0, W::Word, "The widow", "I heard it from the stairs. You are quite right, young man. I have had enough of that sofa for forty years. I sat on the floor and laughed." },
        { "door", "Helped Gus and Gus get a sofa out of a house on {street}. The door went with it.", 5, W::Rival, "The caretaker", "That was my door. It had a brass thing. You were the one with the advice, they say. Fifteen, for the brass thing.", 15 },
        { "sofa", "Taught Gus and Gus on {street} that legs unscrew.", 20, W::Thanks, "Gus", "It is the leg man! We have done nine sofas since Monday! NINE! Gus cried! This is from the ninth.", 25 } }, incidentMake<WedgedSofa> });
    all.push_back({ "washer", "Plastic flowers", IncidentSpot::Wall, incidentzone::busy, 9, 18, incidentsky::dry, 1, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "ladder", {
        { "undone", "A man hung over {street} and washed the same window again and again." },
        { "ladder", "A window washer on {street} came down by the big ladder. He had always wanted to." },
        { "down", "Wound a window washer down to {street}, click by click.", 15, W::Word, "Window washer", "I had my bun. I had four. The house has a new motor, and I have something for the old one: you.", 20 },
        { "bumpy", "Let a window washer down to {street}, some of it rather quickly.", 5, W::Word, "Window washer", "My stomach arrived on Tuesday. All is well. I tell everybody that it was an express.", 10 },
        { "flowers", "Wound a window washer down to {street}. He has gone up again by the stairs, about some flowers.", 15, W::Thanks, "Window washer", "She has real ones now! I bring them! We both wash the window, one from each side! Here, she says, and she is right.", 25 } }, incidentMake<StuckWasher> });
}

} // namespace pm
