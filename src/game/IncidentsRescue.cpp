// When somebody had better do something: a bin that burns, a runner who has overdone it,
// a man in a lift made for the dishes, eleven dozen eggs.
#include "IncidentsStage.h"
#include "Shops.h"

namespace pm {
namespace {

// It began with a cigar. It will end with the awning, if nobody does anything.
class BinFire : public IncidentPlay {
    enum { Burns, Fight, Out, Big };
    int   m_bin = 0, m_ext = 0, m_cook = 0, m_smoker = 0;
    float m_fire = .35f;
    void set() override {
        m_bin = put(T::Bin, spot(0, m_at.toWall - .5f, .4f));
        m_ext = put(T::Extinguisher, m_at.p(3.2f, m_at.toWall - .05f), m_at.yawOut());
        m_cook = cast("Cook", Man, wall(4.2f), m_at.yawOut(), A::Gaze);
        m_smoker = cast("Man with a cigar", Man, spot(-2.4f, .2f), m_at.yaw(), A::Pockets);
    }
    void dress(EventScene& s, float) const override {
        if (m_fire <= .02f) return;
        const Vec3 at = prop(m_bin).pos + Vec3(0, .85f, 0);
        const float t = (float)std::fmod(m_feed.seconds, 1000.0), f = .55f + .9f * m_fire;
        for (int i = 0; i < 2; ++i) s.things.push_back({ (int)(t * 9) + i & 1 ? EventThing::FlameA : EventThing::FlameB, nykit::pose(at + Vec3(.08f * std::sin(t * 7 + (float)i * 2), 0, .06f * (float)i), t * 2 + (float)i * 1.7f, 0, 0, f * (.85f + .15f * std::sin(t * 13 + (float)i))) });
        for (int i = 0; i < 3; ++i) { const float u = wrap01(t * .3f + (float)i / 3); s.puffs.push_back({ at + Vec3(u * .6f, .7f + 2.6f * u, 0), Vec3(.3f, 1.1f, 0), .5f + 1.3f * u, .32f * (1 - u) * m_fire, false, (float)i * .3f }); }
        s.lights.push_back({ at + Vec3(0, .6f, 0), Vec3(1, .55f, .2f), 90 * m_fire * (.85f + .15f * std::sin(t * 17)), 9 });
    }
    void run() override {
        const Vec3 bin = prop(m_bin).pos;
        if (m_fire > .02f) hum(V::Vent, bin, .6f * m_fire);
        if (stage() <= Fight) m_fire = std::min(1.0f, m_fire + .012f * m_dt * (nearSpot(bin, 40) ? 1.0f : 0.0f));
        switch (stage()) {
        case Burns:
            if (nearSpot(bin, 22) && every(7)) { bark(m_cook, clock() < 7 ? "Fire! It is a small one! It is getting less small!" : "The awning! My awning is made of... what is it made of?", 4); if (clock() > 6) bark(m_smoker, "I only put it down for a moment.", 3); }
            if (press(prop(m_ext).pos, 1.9f, "take the extinguisher off the wall")) { pass(m_ext, YOU, H::Hand); return go(Fight); }
            if (press(m_smoker, "ask him for his coffee", 1.7f)) { bark(m_smoker, "My coffee? It is hot. Oh. On the... yes. Good idea.", 3); m_fire = std::max(.15f, m_fire - .25f); noise(V::Steam, bin, .8f, 1.5f); engage(); }
            if (m_fire >= .95f) return go(Big);
            return;
        case Fight:
            aim("Aim low: hold F by the bin");
            if (m_feed.held && nearSpot(bin, 3.4f)) { m_fire = std::max(0.0f, m_fire - .30f * m_dt); if (every(.8f)) noise(V::Steam, bin, .8f, 1); }
            hold(bin, 3.4f, 1000, "spray at the foot of the fire");
            if (m_fire <= .02f) { m_fire = 0; prop(m_bin).what = T::BinDoused; return go(Out); }
            if (m_fire >= .99f) return go(Big);
            return;
        case Out:
            if (first()) {
                lay(m_ext, m_at.p(1.2f, m_at.toWall - .1f)); face(m_cook, YOU); does(m_cook, A::Clap); face(m_smoker, YOU);
                say(m_cook, "Out! You have done that before!");
                say(m_smoker, "It was a very good cigar. It was a gift from my doctor. He does not like me.");
                say(m_cook, "You: out of my street. And you: in, sit, eat.");
            }
            if (!talking()) end("out");
            return;
        case Big:
            if (first()) {
                call(WagonKind::FireEngine); does(m_cook, A::Call);
                bark(m_cook, "Yes, the whole bin! And the awning is thinking about it!", 5);
                walk(m_smoker, spot(-9, 0), 3.5f);
            }
            m_fire = clock() < 14 ? 1.0f : std::max(0.0f, 1 - (clock() - 14) / 8);
            if (clock() > 22) { prop(m_bin).what = T::BinDoused; who(m_cook).stays = true; end(engaged() ? "engine" : "undone"); }
            return;
        }
    }
    void dropped() override { call(WagonKind::FireEngine); m_fire = 0; prop(m_bin).what = T::BinDoused; end("engine"); }
};

// Twelve miles before breakfast, and no breakfast.
class FaintRunner : public IncidentPlay {
    enum { Runs, Down, Legs, Sugar, Up };
    int m_her = 0, m_vendor = 0; bool m_ice = false;
    void set() override {
        m_her = cast("Runner", Woman, spot(-7, 0), m_at.yaw(), A::Stretch);
        m_vendor = cast("Ices", Man, spot(9, .8f), m_at.yawOut(), A::Counter);
        put(T::CardBox, spot(9, .1f), m_at.yaw());
    }
    void run() override {
        switch (stage()) {
        case Runs:
            if (near_(m_her, 24)) { if (!who(m_her).walking() && clock() > .5f && lengthXZ(who(m_her).pos - spot(0, 0)) > 1) walk(m_her, spot(0, 0), 3.0f); if (lengthXZ(who(m_her).pos - spot(0, 0)) < .6f) return go(Down); }
            return;
        case Down:
            if (first()) { halt(m_her); does(m_her, A::SitDoze); who(m_her).fit.seat = .1f; bark(m_her, "Oh. The street is... very soft.", 4); limit(80); }
            if (every(12) && !first()) bark(m_vendor, "Somebody! She has gone down like an ice in the sun!", 4);
            aim(engaged() ? "Get her out of the sun" : "");
            if (hold(who(m_her).pos, 2.0f, 2, "help her sit up")) return go(Legs);
            if (late()) { call(WagonKind::Ambulance); who(m_her).stays = true; return end(engaged() ? "ambulance" : "undone"); }
            return;
        case Legs:
            if (first()) {
                noLimit(); does(m_her, A::SitSteps); who(m_her).fit.seat = .12f; face(m_her, YOU);
                say(m_her, "Am I first?");
                say(YOU, "You are the only one. When did you last eat?");
                say(m_her, "Eat? Yesterday. There was a cracker.");
                ask({ { "ice", "Stay there. I will get you something cold and sweet." }, { "call", "I am calling an ambulance." }, { "fine", "You are first. Congratulations." } });
            }
            if (picked("ice")) return go(Sugar);
            if (picked("call")) { call(WagonKind::Ambulance); say(m_her, "With the siren? Then I did win something."); who(m_her).stays = true; return end("ambulance"); }
            if (picked("fine")) { say(m_her, "I knew it. Tell my trainer. He is a book."); return end("first"); }
            return;
        case Sugar:
            if (!m_ice) {
                there(who(m_vendor).pos, 1, "Get a lemon ice from the man at the box");
                if (press(m_vendor, "two dollars for a lemon ice", 2.8f)) { m_ice = true; money(-2); bark(m_vendor, "For her? Take the large one. I saw it all, I nearly dropped a cherry.", 4); }
                return;
            }
            there(who(m_her).pos, 1, "Bring her the ice before it is lemonade");
            if (press(m_her, "give her the ice")) return go(Up);
            return;
        case Up:
            if (first()) {
                say(m_her, "Oh. Oh, that is the best thing that has ever happened to a mouth.");
                say(m_her, "I have been training for the bridge run. Nobody told me that one may eat.");
                say(m_vendor, "Lemon on Mondays, cherry before a race! I will write it down for you!");
                say(m_her, "I will run for the two of you, then. Look for a red shirt. Near the back.");
            }
            if (!talking()) { does(m_her, A::Stretch); end("ice"); }
            return;
        }
    }
};

// The kitchen lift carries forty plates. He weighs a good deal more than forty plates.
class DumbWaiter : public IncidentPlay {
    enum { Knocks, Talk, Rope, Out_, Shaft };
    int m_wife = 0; float m_up = 0; int m_slips = 0;
    void set() override {
        m_wife = cast("Mrs Pavone", Woman, wall(.9f), m_at.yawOut(), A::OnHips);
        put(T::Winch, m_at.p(0, m_at.toWall - .1f), m_at.yawOut());
    }
    void run() override {
        const Vec3 winch = prop(0).pos;
        switch (stage()) {
        case Knocks:
            if (near_(m_wife, 13) && every(7)) { bark(clock() < 7 ? STRANGER : m_wife, clock() < 7 ? "Hello? Is it still today?" : "He is in the wall. My husband is in the wall. With a ham.", 4); noise(V::Hammer, winch, .4f, .8f); }
            if (press(m_wife, "ask who is knocking")) return go(Talk);
            return;
        case Talk:
            if (first()) {
                face(m_wife, YOU);
                say(m_wife, "He got into the kitchen lift. To save the stairs. With the ham, to save a second trip.");
                say(STRANGER, "I am between the cellar and my pride!");
                say(m_wife, "There is the winch. It takes two hands and no hurry. If it slips, he sings.");
                ask({ { "wind", "Hold on, Mr Pavone. I am winding." }, { "fire", "This is work for the fire brigade." }, { "ham", "Perhaps he should eat the ham first." } });
            }
            if (picked("wind")) return go(Rope);
            if (picked("fire")) { call(WagonKind::FireEngine); say(STRANGER, "Not the brigade! My cousin is in the brigade!"); say(m_wife, "Good. He will want to see it."); return end("brigade"); }
            if (picked("ham")) { say(STRANGER, "I have begun!"); say(m_wife, "Then he will be thinner by Thursday. Good evening."); return end("ham"); }
            return;
        case Rope: {
            // Wind while the pawl holds: a click, a pull, a click.
            m_moment = std::fmod(clock(), 2.2f) > .9f ? 1.0f : 0.0f;
            char line[96];
            std::snprintf(line, sizeof line, "Wind when the winch clicks: %d of 6", (int)(m_up * 6 + .5f));
            aim(line);
            if (every(2.2f)) noise(V::Clatter, winch, .35f, .3f);
            if (press(winch, 2.1f, m_moment > .5f ? "wind  - now!" : "wind", 102)) {
                if (m_moment > .5f) { m_up += 1 / 6.0f; noise(V::Hammer, winch, .5f, .5f); if ((int)(m_up * 6 + .5f) == 3) bark(STRANGER, "I see light! It is the light of the larder!", 3); }
                else { ++m_slips; m_up = std::max(0.0f, m_up - 1 / 6.0f); bark(STRANGER, m_slips % 2 ? "O SOLE... wind! Wind!" : "I have dropped the ham on my foot!", 3); noise(V::Clatter, winch, .9f, .6f); }
            }
            if (m_up > .98f) return go(Out_);
            if (clock() > 170) { say(m_wife, "Enough. You have good hands for something else. I am ringing for my cousin's ladder."); return dropped(); }
            return;
        }
        case Out_:
            if (first()) {
                const int him = cast("Mr Pavone", Man, wall(-.7f), m_at.yawOut(), A::Bow);
                who(him).was = who(him).pos; face(him, YOU);
                say(m_wife, "There he is. Look at him. He looks like something from the back of the oven.");
                say(him, "Friend! Whatever you eat for the rest of your life, you eat here. Not the ham. The ham is over.");
                say(m_wife, "Tomorrow you take the stairs, Gino. Both ways.");
            }
            if (!talking()) end(m_slips ? "sang" : "smooth");
            return;
        }
    }
    void dropped() override { call(WagonKind::FireEngine); end("brigade"); }
};

// He put it down for one comic. A sack barrow with eleven dozen eggs, going downhill.
class RunawayEggs : public IncidentPlay {
    enum { Stands, Rolls, Safe, Wall_ };
    int m_boy = 0, m_barrow = 0; float m_v = 0; size_t m_leg = 0; std::vector<Vec3> m_way;
    void set() override {
        const Vec3 home = spot(0, -.2f, .5f);
        m_barrow = put(T::CrateStack, home, m_at.yaw()); prop(m_barrow).scale = .62f;
        m_boy = cast("Grocer's boy", Boy, spot(-1, .3f), m_at.yaw(), A::Paper);
        uint32_t s = 5 + (uint32_t)dice(9999);
        m_ground->flight(home, home - m_at.along * 20, 90, s, m_way);
    }
    void run() override {
        IncidentProp& c = prop(m_barrow);
        switch (stage()) {
        case Stands:
            if (near_(m_boy, 17) && m_way.size() > 3) { bark(m_boy, "The barrow! The eggs! ELEVEN DOZEN EGGS!", 5); does(m_boy, EventPose::Shout); return go(Rolls); }
            return;
        case Rolls: {
            there(c.pos, 1, "Stop the barrow with the eggs");
            m_v = std::min(4.4f, m_v + .5f * m_dt);
            float left = m_v * m_dt;
            while (left > 0 && m_leg < m_way.size()) {
                const Vec3 d = m_way[m_leg] - c.pos; const float l = lengthXZ(d);
                if (l > .05f) c.yaw = dampAngle(c.yaw, std::atan2(d.x, d.z), 5, m_dt);
                if (l > left) { c.pos += Vec3(d.x, 0, d.z) * (left / l); left = 0; } else { c.pos = Vec3(m_way[m_leg].x, 0, m_way[m_leg].z); left -= l; ++m_leg; }
            }
            c.roll = .05f * std::sin(clock() * 15);
            if (nearSpot(c.pos, 8) && clock() > 1 && lengthXZ(m_feed.velocity) > 2.2f) engage();
            if (every(6) && !first()) bark(m_boy, clock() < 9 ? "They are for a wedding! They are for a very big wedding!" : "I only looked away for one comic!", 4);
            if (hold(c.pos, 2.1f, .7f, "throw yourself in front of the eggs")) return go(Safe);
            if (m_leg >= m_way.size()) return go(Wall_);
            return;
        }
        case Safe:
            if (first()) { c.roll = 0; walk(m_boy, c.pos - m_at.along * 1.1f, 3.4f); does(m_boy, A::Stand); }
            aim("Hold the barrow until the boy is here");
            if (!asked() && (near_(m_boy, 3.5f) || clock() > 15)) {
                face(m_boy, YOU); say(m_boy, "Are they... are they all...?"); say(YOU, "One. One has a crack. It is a very small one.");
                say(m_boy, "Mr Oster counts them. He counts them out loud.");
                ask({ { "cover", "Tell him that I bought one. Here is a dollar." }, { "truth", "Then tell him what happened. He was a boy once." } });
            }
            if (picked("cover")) { money(-1); say(m_boy, "You bought an egg. For a dollar. On the street. He will believe that, he thinks that all people are mad."); return end("cover"); }
            if (picked("truth")) { say(m_boy, "Mr Oster? A boy? I will try to think of that while he counts."); return end("truth"); }
            return;
        case Wall_:
            if (first()) { c.what = T::CratesDown; c.scale = 1; noise(V::Clatter, c.pos, 1.3f, 1.6f); walk(m_boy, c.pos - m_at.along, 2.4f); does(m_boy, A::Kneel); }
            if (press(m_boy, "help him pick up what is whole")) { face(m_boy, YOU); say(m_boy, "Nineteen. Nineteen are whole. The rest are... a kind of road."); say(m_boy, "I am going to be the grocer's boy who made the largest omelette in the city."); return end("omelette"); }
            if (clock() > 45 || (clock() > 4 && !near_(m_boy, 40))) end(engaged() ? "omelette" : "undone");
            return;
        }
    }
};
} // namespace

void incidentsRescue(IncidentInfos& all) {
    using W = IncidentAfter;
    all.push_back({ "binfire", "A gift from my doctor", IncidentSpot::Wall, incidentzone::any, 8, 24, incidentsky::dry, 1, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "engine", {
        { "undone", "A bin burned on {street}. The engine came for it." },
        { "engine", "A bin burned on {street}. I was not quick enough, the brigade was." },
        { "out", "Put out a bin on {street} that was started by a cigar.", 10, W::Discount, "Cook", "The awning is alive because of you. It is made of canvas, I have looked. A quarter off, all week, wherever my cousins cook.", 25, (int)ShopKind::Diner } }, incidentMake<BinFire> });
    all.push_back({ "runner", "Am I first?", IncidentSpot::Pavement, incidentzone::any, 8, 20, incidentsky::dry, .9f, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "first", {
        { "undone", "A runner sat down rather suddenly on {street}." },
        { "first", "Told a runner on {street} that she had won. She was the only one." },
        { "ambulance", "Had an ambulance come for a runner on {street}.", 0, W::Word, "Runner", "They gave me porridge and a lecture. I am allowed to run again, if I eat. My trainer the book has been thrown away." },
        { "ice", "Got a runner on {street} back on her feet with a lemon ice.", 0, W::Thanks, "Runner", "Four hundred and twelfth! Out of nine hundred! I ate three times on the way! This is the medal. No, I keep the medal. This is the prize.", 20 } }, incidentMake<FaintRunner> });
    all.push_back({ "lift", "Between the cellar and my pride", IncidentSpot::Wall, incidentzone::homes | incidentzone::busy, 9, 22, incidentsky::any, 1, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "brigade", {
        { "undone", "Somebody was knocking inside a wall on {street}." },
        { "ham", "Mr Pavone of {street} sits in a kitchen lift with a ham. He is not in a hurry." },
        { "brigade", "The brigade got Mr Pavone of {street} out of his kitchen lift. His cousin took a picture." },
        { "sang", "Wound Mr Pavone of {street} up out of the wall. He sang every time it slipped.", 10, W::Word, "Mrs Pavone", "He sings in the shaft now, on purpose. The guests like it. Enclosed is what they threw.", 20 },
        { "smooth", "Wound Mr Pavone of {street} out of his kitchen lift as smoothly as a plate of soup.", 15, W::Discount, "Mr Pavone", "Tell them at any table that Gino sent you, a third off, all week. Not the ham.", 30, (int)ShopKind::Diner } }, incidentMake<DumbWaiter> });
    all.push_back({ "eggs", "Eleven dozen", IncidentSpot::Pavement, incidentzone::any, 8, 19, incidentsky::any, 1, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "omelette", {
        { "undone", "A barrow of eggs went down {street} by itself." },
        { "omelette", "Eleven dozen eggs met a wall on {street}. Nineteen were spoken to and answered." },
        { "truth", "Stopped a barrow with eleven dozen eggs on {street}. One had a crack.", 5, W::Word, "Grocer's boy", "I told him. He laughed! He once dropped a piano! He gave me this for you, and says you can hold his barrow any time.", 15 },
        { "cover", "Bought one egg for a dollar on {street}, after stopping the other hundred and thirty-one.", 0, W::Thanks, "Grocer's boy", "He believed it! He has put up the price! He sells eggs for a dollar now! This is yours, it is only fair.", 20 } }, incidentMake<RunawayEggs> });
}

} // namespace pm
