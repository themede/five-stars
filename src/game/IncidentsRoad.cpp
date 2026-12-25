// At the kerb and on the roadway: a car that will not start, a space two people saw first,
// a man who should not be standing there, and a family with its own idea of right of way.
#include "IncidentsStage.h"

namespace pm {
namespace {

// It starts when it is pushed. It has always started when it was pushed.
class Stalled : public IncidentPlay {
    enum { Stands, Ask, Push, Runs, Coughs };
    int   m_her = 0, m_car = 0;
    Vec3  m_dir, m_begin;
    float m_v = 0, m_gone = 0, m_way = 0;
    void set() override {
        m_dir = nykit::heading(m_at.roadYaw);
        m_begin = m_at.road; m_begin.y = 0;
        m_car = put(T::Saloon, m_begin, m_at.roadYaw);
        m_her = cast("Rosa Pell", Woman, kerb(0), m_at.yawOut(), A::OnHips);
        // As far as the lane stays a lane, and no more than it needs.
        for (m_way = 0; m_way < 26 && !m_ground->paved(m_begin + m_dir * (m_way + 5)); m_way += 1) {}
    }
    void run() override {
        IncidentProp& car = prop(m_car);
        switch (stage()) {
        case Stands:
            if (near_(m_her, 14) && every(9)) bark(m_her, clock() < 9 ? "Not here. Not today. Not in front of all these people." : "She heard me say the word scrapyard. She has ears.", 4);
            if (press(m_her, "ask about the car")) return go(Ask);
            return;
        case Ask:
            if (first()) {
                face(m_her, YOU);
                say(m_her, "She is only sulking. She needs a push and a kind word.");
                say(m_her, "I steer and say the word. Would you be the push?");
                ask({ { "push", "Get in. I will push." }, { "tow", "Let me call you a tow truck." }, { "look", "Have you looked at the petrol?" }, { "no", "I have a bad back." } });
            }
            if (picked("push")) { say(m_her, "When she coughs, once more, and then jump aside. She leaves without saying goodbye."); return go(Push); }
            if (picked("tow")) { call(WagonKind::Tow); say(m_her, "Oh, not the hook. She hates the hook. But yes. You are right. Thank you."); return end("tow"); }
            if (picked("look")) { say(m_her, "The petrol! The needle has been on half since... since spring. Oh, no."); say(m_her, "There is a can in the boot. My father put it there. He said: one day, Rosa."); m_gone = -1; return go(Runs); }
            if (picked("no")) { say(m_her, "Everybody has a back. Never mind."); return end("no"); }
            return;
        case Push: {
            if (first()) { straight(m_her, m_begin - m_at.in * -1.35f + m_dir * .3f, 1.4f); noise(V::ShopDoor, car.pos, .5f, .8f); }
            if (arrived(m_her) && who(m_her).here && clock() > .5f) who(m_her).here = false;         // behind the wheel
            const Vec3 back = car.pos - m_dir * 2.75f;
            aim("Push from behind: hold F and walk with her");
            // Weight does the rest: it takes a while to get going, and rolls on.
            const bool leaning = m_feed.held && !m_feed.driving && nearSpot(back, 2.3f) && clock() > 1.5f;
            hold(back, 2.3f, 1000, "push");
            m_v = clampf(m_v + (leaning ? .55f : -.35f) * m_dt, 0, 2.3f);
            const float step = std::min(m_v * m_dt, m_way - m_gone);
            car.pos += m_dir * step; m_gone += step;
            if (leaning && every(1.1f)) noise(V::Clatter, car.pos, .25f, .3f);
            if (every(7) && !first()) bark(STRANGER, clock() < 9 ? "Come on, old girl! Come on, my beauty!" : "I did not mean it about the scrapyard!", 3);
            if (m_v > 1.7f && m_gone > 5) return go(Runs);
            if (m_gone >= m_way - .1f) return go(m_v > 1.2f ? Runs : Coughs);
            if (clock() > 90) return go(Coughs);
            return;
        }
        case Runs:
            if (first()) {
                noise(V::Vehicle, car.pos, 1, 6); noise(V::Horn, car.pos + m_dir, .7f, .6f);
                say(m_gone < 0 ? m_her : STRANGER, m_gone < 0 ? "Listen to her! She purrs! It was only hunger!" : "She runs! She runs! Do you hear that? That is a contralto!");
                say(m_gone < 0 ? m_her : STRANGER, "I bake on Thursdays. I will find you. I always find people.");
            }
            if (!talking()) end(m_gone < 0 ? "petrol" : "runs");
            return;
        case Coughs:
            if (first()) {
                car.pitch = 0;
                say(STRANGER, "She coughed! That was a cough! No. That was goodbye.");
                say(STRANGER, "You pushed like a horse. I will ring my brother, he has a rope and no manners.");
            }
            if (!talking()) end("cough");
            return;
        }
    }
    void dropped() override { end(m_gone > 2 ? "cough" : "no"); }
};

// One space, two bumpers. Both have been driving round the block since lunch.
class Parking : public IncidentPlay {
    enum { Shout, Between, Coin, Peace };
    int m_a = 0, m_b = 0;
    void set() override {
        const Vec3 d = nykit::heading(m_at.roadYaw);
        Vec3 r = m_at.road; r.y = 0;
        put(T::SaloonRed, r - d * 4.1f, m_at.roadYaw); put(T::Taxi, r + d * 4.1f, m_at.roadYaw);
        m_a = cast("Mr Brandt", Man, kerb(-.8f), m_at.yaw(), A::OnHips);
        m_b = cast("Cab driver", Man, kerb(.8f), m_at.yaw() + PI, A::ArmsFolded);
        face(m_a, m_b); face(m_b, m_a);
    }
    void run() override {
        switch (stage()) {
        case Shout: {
            static const char* const row[] = { "I had my signal on!", "I had my nose in!", "I have been round this block eleven times!", "I was born on this block!", "Your car is an insult!", "Your hat is an insult!",
                                               "I will stand here until Christmas!", "Then I will bring you a tree!" };
            if (near_(m_a, 20) && every(3.4f)) {
                const int i = (int)(clock() / 3.4f) % 8;
                bark(i % 2 ? m_b : m_a, row[i], 3); does(i % 2 ? m_b : m_a, EventPose::Shout); does(i % 2 ? m_a : m_b, i % 4 < 2 ? A::OnHips : A::ArmsFolded);
                if (i % 4 == 3) noise(V::Horn, m_at.road, .5f, .6f, 1);
            }
            if (press(m_a, "step between them", 2.6f)) return go(Between);
            return;
        }
        case Between:
            if (first()) {
                does(m_a, A::OnHips); does(m_b, A::ArmsFolded); face(m_a, YOU); face(m_b, YOU);
                say(m_b, "Good, a witness! Who was here first?");
                say(m_a, "He was not even here! He came out of a drainpipe!");
                ask({ { "coin", "A coin. Heads or tails." }, { "red", "The red car had the nose in. I saw it." }, { "cab", "A cabbie works for his living. Give it to him." }, { "why", "Why do you both need it so badly?" } });
            }
            if (picked("coin")) return go(Coin);
            if (picked("red")) { say(m_a, "Ha! Justice! In this town!"); say(m_b, "You are his cousin. You have the same ears. I know your face now, cousin."); return end("red"); }
            if (picked("cab")) { say(m_b, "A person who thinks! For you the meter starts at the second corner. Any time."); say(m_a, "Unbelievable. I am going to move to the country. I am going to park on a cow."); return end("cab"); }
            if (picked("why")) return go(Peace);
            return;
        case Coin:
            if (first()) {
                const bool heads = dice(2) == 0;
                say(m_a, "Heads! I am always heads!");
                say(m_b, "Then I am tails, and I hope it bites you.");
                say(YOU, heads ? "Heads." : "Tails.");
                say(heads ? m_b : m_a, "Show me the other side. No. Fine. A coin is a coin.");
                say(heads ? m_a : m_b, "I will tell you something. It feels less good than I thought.");
            }
            if (!talking()) end("coin");
            return;
        case Peace:
            if (first()) {
                say(m_a, "My wife is in the hospital. Up there. A gallstone. She says it looks like me.");
                say(m_b, "Up there? Mine too. Nurse. Third floor. I bring her soup at seven.");
                say(m_a, "The tall one? With the voice? She is the only one who makes my wife laugh!");
                say(m_b, "That is her. That is my Tilda.");
                ask({ { "both", "If the cab goes back a yard, there is room for both of you." }, { "sad", "Then one of you had better get up there." } });
            }
            if (picked("both")) { say(m_b, "A yard? For Tilda's gallstone? I will go back two."); say(m_a, "I have a thermos. It is a large thermos. Come."); return end("both"); }
            if (picked("sad")) { say(m_a, "Take it. She is asleep until seven anyway."); say(m_b, "No, you take it. Take it! Do not be so stubborn! What did I tell you, he is stubborn!"); return end("coin"); }
            return;
        }
    }
};

// He is very happy, and the kerb is very high.
class DrunkAtKerb : public IncidentPlay {
    enum { Sways, Holds, Walk, Door, Falls };
    int m_man = 0, m_wife = 0;
    float m_lean = 0;
    void set() override {
        m_man = cast("Mr Finch", Man, kerb(0), m_at.yawOut(), A::Dance);
        m_wife = cast("Mrs Finch", Woman, m_to.at + m_to.in * (m_to.toWall - .2f), m_to.yawOut(), A::ArmsFolded);
    }
    void run() override {
        switch (stage()) {
        case Sways:
            if (near_(m_man, 18)) {
                m_lean += m_dt;
                if (every(6)) { bark(m_man, m_lean < 7 ? "Good evening, avenue! You are looking wide tonight!" : m_lean < 14 ? "I shall cross it. Like the prophet. It will part." : "One foot. The other foot. Who has the third?", 4); noise(V::Horn, m_at.road, .7f, .8f, (int)m_lean % 3); }
            }
            if (press(m_man, "take him by the elbow", 2.4f)) return go(Holds);
            if (m_lean > 30) return go(Falls);
            return;
        case Falls:
            // It is a low road for tall falls: he sits down in the gutter, and somebody else picks him up.
            if (first()) { does(m_man, A::SitSteps); who(m_man).fit.seat = .13f; bark(m_man, "It has come up to meet me. How civil.", 4); }
            if (press(m_man, "help him up")) return go(Holds);
            if (clock() > 20) { who(m_man).stays = true; end(engaged() ? "sat" : "undone"); }
            return;
        case Holds:
            if (first()) {
                walk(m_man, spot(0, .4f), .8f); does(m_man, A::Stand); face(m_man, YOU);
                say(m_man, "You have hold of my elbow. Or I have hold of yours. We shall never know.");
                say(m_man, "They have pensioned me off! Thirty-eight years of ledgers! They gave me a clock!");
                ask({ { "home", "Where do you live? I will walk with you." }, { "cab", "I will put you in a cab. Here is the fare." }, { "sit", "Sit down here on the wall until the street stops." } });
            }
            if (picked("home")) { say(m_man, "By {to}. A green door. Or it is a door with a green feeling."); return go(Walk); }
            if (picked("cab")) { money(-12); call(WagonKind::Pedicab); say(m_man, "A carriage! For me! And I have no speech prepared!"); who(m_man).stays = true; walk(m_man, spot(1, .2f), .7f); return end("cab"); }
            if (picked("sit")) { walk(m_man, wall(0), .8f); does(m_man, A::SitDoze); who(m_man).fit.seat = .3f; who(m_man).stays = true; say(m_man, "It is a good wall. I will tell it about the clock."); return end("sat"); }
            return;
        case Walk: {
            if (first()) follow(m_man, 1.1f, 1.7f);
            there(who(m_wife).pos, 1, "Bring Mr Finch home, {to}");
            static const char* const song[] = { "Thirty-eight years, and never a blot! One blot. In March.", "Sing with me! You do not know it? Nobody does, I am making it up!", "She will be cross. She is beautiful when she is cross. She is beautiful very often.",
                                                "Do you see one moon? Good. I had to be sure.", "What does one do on a Monday? Tell me, honestly. What do people do?" };
            if (every(9) && !first() && !talking() && near_(m_man, 6)) say(m_man, song[(int)(clock() / 9) % 5]);
            if (near_(m_wife, 8) && near_(m_man, 9)) return go(Door);
            return;
        }
        case Door:
            if (first()) {
                walk(m_man, who(m_wife).pos + m_to.along * .8f, .9f); face(m_wife, m_man); face(m_man, m_wife);
                say(m_wife, "Look at you. Thirty-eight years, and you come home on somebody's arm.");
                say(m_man, "Martha, they gave me a clock.");
                say(m_wife, "Of course they did. Now you will be able to see how late you are.");
                say(m_wife, "Thank you. I had his supper warm since six. It is a cake. He does not know it yet.");
            }
            if (!talking()) end("home");
            return;
        }
    }
    void dropped() override { who(m_man).stays = true; does(m_man, A::SitSteps); who(m_man).fit.seat = .13f; end("sat"); }
};

// Seven of them, and the last one stops to look at things.
class Ducklings : public IncidentPlay {
    enum { Wait, Stop, Cross, Lost, Far_ };
    static constexpr int kSmall = 6;
    int   m_lady = 0, m_duck = 0, m_small[kSmall] = {};
    bool  m_stopped = false;
    std::vector<Vec3> m_line;
    void set() override {
        const Vec3 from = m_at.at - m_at.in * (m_at.toKerb - .3f);
        m_lady = cast("Miss Quill", Woman, spot(1.6f, .3f), m_at.yawOut(), A::Gaze);
        m_duck = beast("Duck", AnimalKind::Duck, 0, from, m_at.yawOut());
        for (int i = 0; i < kSmall; ++i) { m_small[i] = beast("Duckling", AnimalKind::Duck, 1, from + m_at.in * (.42f + .24f * (float)i) + m_at.along * (i % 2 ? .06f : -.06f), m_at.yawOut()); who(m_small[i]).scale = .42f; }
        m_patient = false;
    }
    // The procession: each goes where the one before it went.
    void lead(float speed) {
        IncidentActor& d = who(m_duck);
        d.pace = speed;
        if (m_line.empty() || lengthXZ(m_line.back() - d.pos) > .08f) m_line.push_back(d.pos);
        for (int i = 0; i < kSmall; ++i) {
            IncidentActor& s = who(m_small[i]);
            if (i == kSmall - 1 && stage() == Lost) continue;
            const float back = .34f + .24f * (float)i;
            float left = back; Vec3 at = d.pos;
            for (size_t k = m_line.size(); k-- > 0 && left > 0;) { const float l = lengthXZ(m_line[k] - at); if (l >= left) { at = lerp(at, m_line[k], left / std::max(l, 1e-4f)); left = 0; } else { left -= l; at = m_line[k]; } }
            if (left > 0) continue;
            if (lengthXZ(at - s.pos) > .03f) straight(m_small[i], at, std::min(1.4f, .3f + 3 * lengthXZ(at - s.pos)));
        }
    }
    void run() override {
        switch (stage()) {
        case Wait:
            if (near_(m_lady, 16) && every(8)) bark(m_lady, clock() < 8 ? "They have come from the pond and they mean to go on. And nobody stops!" : "She has looked left. She has looked right. She is better than most of us.", 4);
            if (press(m_at.at - m_at.in * (m_at.toKerb - .2f) + m_at.along * .9f, 2.0f, "step out and stop the traffic")) return go(Stop);
            if (press(m_lady, "ask what she is looking at", 1.6f)) { face(m_lady, YOU); say(m_lady, "Seven of them. Six and a half. The last one is a dreamer."); say(m_lady, "I am seventy-eight and nobody brakes for me either. You are large. Perhaps for you."); }
            return;
        case Stop:
            aim("Stand in the lane with your hand up");
            if (first()) { bark(YOU, "Hold it! Ducks!", 3); noise(V::Horn, m_at.road, 1, 1.2f, 2); }
            if (hold(m_at.road, 2.8f, 2.2f, "hold up your hand")) { m_stopped = true; bark(m_lady, "Now, my dears, now!", 3); return go(Cross); }
            return;
        case Cross:
            if (first()) straight(m_duck, m_at.over, .62f);
            aim("Keep the cars back until the last duckling is over");
            lead(.62f);
            if (every(5)) noise(V::Horn, m_at.road + m_at.along * 9, .5f, .7f, dice(3));
            if (clock() > 9 && clock() - m_dt <= 9 && !arrived(m_duck)) return go(Lost);
            if (arrived(m_duck)) return go(Far_);
            return;
        case Lost: {
            // The dreamer has found a chewing gum.
            if (first()) { halt(m_small[kSmall - 1]); bark(m_lady, "The little one! It has stopped! It is looking at a chewing gum!", 4); }
            lead(.62f);
            aim("Fetch the dreamer");
            if (press(who(m_small[kSmall - 1]).pos, 1.6f, "shoo the last duckling along") || clock() > 25) { straight(m_small[kSmall - 1], m_at.over + m_at.along * .2f, 1.1f); if (clock() < 25) bark(YOU, "Come on, professor.", 2); return go(Far_); }
            return;
        }
        case Far_:
            lead(.62f);
            aim("See them over");
            if (arrived(m_duck) && arrived(m_small[kSmall - 1]) && clock() > 2) {
                say(m_lady, "All seven! I counted twice. I am going to write to somebody about you.");
                say(STRANGER, "Hey, duck man! Can I drive now?");
                for (int i = 0; i < kSmall; ++i) who(m_small[i]).stays = true;
                who(m_duck).stays = true;
                return end("over");
            }
            return;
        }
    }
    void undone() override { end("undone"); }
};
} // namespace

void incidentsRoad(IncidentInfos& all) {
    using W = IncidentAfter;
    all.push_back({ "stalled", "The contralto", IncidentSpot::Kerb, incidentzone::any, 7, 22, incidentsky::any, 1.1f, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "no", {
        { "undone", "A car stood on {street} with its lid up and its owner with her arms on her hips." },
        { "no", "Rosa Pell's car would not start on {street}, and my back would not push." },
        { "tow", "Called a tow truck for Rosa Pell on {street}.", 0, W::Word, "Rosa Pell", "The man with the hook was gentle with her. She is in a warm garage and has never been so spoilt. Thank you for ringing." },
        { "cough", "Pushed a car along {street} until it had no more to say.", 5, W::Thanks, "Rosa Pell", "My brother came with the rope. She started as soon as she saw him. You had pushed her awake! It is Thursday: plum.", 10 },
        { "runs", "Pushed a car down {street} until it sang.", 10, W::Thanks, "Rosa Pell", "I said that I find people. It is Thursday, it is plum cake, and there is something under the cake.", 20 },
        { "petrol", "Rosa Pell's car on {street} was not sulking. It was hungry.", 5, W::Word, "Rosa Pell", "My father laughed for ten minutes. He says you may marry into the family. He also sends this.", 15 } }, incidentMake<Stalled> });
    all.push_back({ "parking", "One space on the block", IncidentSpot::Kerb, incidentzone::any, 8, 21, incidentsky::any, 1.1f, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "coin", {
        { "undone", "Two men on {street} discussed a parking space. The street heard all of it." },
        { "coin", "A coin and a gallstone settled a parking space on {street}, more or less." },
        { "red", "Gave a parking space on {street} to the red car.", 0, W::Rival, "Cab driver", "Hello, cousin. I had to park nine streets away that day and I got a ticket there. You owe me half a ticket.", 20 },
        { "cab", "Gave a parking space on {street} to a cabbie.", 0, W::Word, "Cab driver", "It is the cabbie. A lady left a tip for good people in my cab, and I only know one.", 15 },
        { "both", "Two men, one space on {street}, a nurse called Tilda and a gallstone. Both cars fit.", 10, W::Thanks, "Cab driver", "She is out! The gallstone sits in a glass and looks like Brandt! We drink soup every Sunday now. Here, from both of us.", 25 } }, incidentMake<Parking> });
    all.push_back({ "drunk", "Thirty-eight years of ledgers", IncidentSpot::Pavement, incidentzone::any, 19, 2, incidentsky::dry, 1, false, false, 60, 180, IncidentSpot::Wall, 0, "undone", "sat", {
        { "undone", "A man was singing to the traffic on {street}. I hope the traffic was kind." },
        { "sat", "Sat Mr Finch down on {street}, away from the wheels." },
        { "cab", "Paid for Mr Finch's way home from {street}.", 0, W::Word, "Mrs Finch", "The rider sang along, I am told. Here is the fare back, and a slice, which I hope has survived the post.", 18 },
        { "home", "Walked Mr Finch home on his last day at work.", 0, W::Thanks, "Mr Finch", "It is you! I remember your elbow! I have found out what one does on Mondays. One paints. This one is of you, and this is for the frame.", 25 } }, incidentMake<DrunkAtKerb> });
    all.push_back({ "ducks", "Six and a half", IncidentSpot::Corner, incidentzone::any, 7, 19, incidentsky::any, .9f, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "left", {
        { "undone", "A family of ducks was waiting at a kerb on {street}." },
        { "left", "Stopped the cars on {street} for some ducks and did not wait for the last one." },
        { "over", "Stopped {street} for a duck and her family. The last one is a dreamer.", 0, W::Word, "Miss Quill", "The paper has printed my letter! They call you the duck man. An old general has sent ten dollars for you.", 10 } }, incidentMake<Ducklings> });
}

} // namespace pm
