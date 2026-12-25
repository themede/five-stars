// Before the shops: a boy with a sausage under his coat, two men who sell protection, a
// cart that has had enough of its owner, a box with the wrong name, a mouthful too many.
#include "IncidentsStage.h"
#include "Shops.h"

namespace pm {
namespace {
constexpr uint32_t shop(ShopKind k) { return 1u << (int)k; }
constexpr uint32_t kFood = shop(ShopKind::Deli) | shop(ShopKind::Bakery) | shop(ShopKind::Pizza) | shop(ShopKind::Diner) | shop(ShopKind::Coffee);

// A thin boy, a fat grocer. He can be caught; the question is what for.
class Shoplifter : public IncidentPlay {
    enum { Quiet, Run, Held, Bargain, Hidden };
    int m_boss = 0, m_boy = 0, m_bag = 0;

    void set() override {
        m_boss = cast("Mr Oster", Man, wall(1.2f), m_at.yawOut(), A::ArmsFolded);
        who(m_boss).stays = true;
        m_boy = cast("Boy", Boy, wall(0), m_at.yawOut(), A::Stand);
        m_bag = give(T::PaperBag, m_boy, H::Chest);
        prop(m_bag).scale = .8f;
        put(T::CrateStack, m_at.p(-1.6f, m_at.toWall), m_at.yaw());
    }
    void run() override {
        switch (stage()) {
        case Quiet:
            if (!near_(m_boss, 20)) return;
            bark(m_boss, "Hey! You! That is not a library!", 4);
            does(m_boss, EventPose::Shout);
            flee(m_boy, 4.9f, 220);
            return go(Run);
        case Run:
            there(who(m_boy).pos, 1, "The boy took a bag from {shop}");
            who(m_boy).pace = 4.9f - 1.3f * saturate(clock() / 25);
            if (!who(m_boy).walking()) flee(m_boy, 4, 120);
            if (near_(m_boy, 12) && clock() > 1.5f && lengthXZ(m_feed.velocity) > 2.2f) engage();
            if (every(8) && !first()) bark(m_boy, clock() < 12 ? "It was falling anyway!" : "I will pay on Friday!", 3);
            if (press(m_boy, "take hold of his sleeve", 2)) return go(Held);
            if (!near_(m_boy, 45) && clock() > 5) { leave(m_boy, 3); return end(engaged() ? "lost" : "away"); }
            return;
        case Held:
            if (first()) {
                halt(m_boy); face(m_boy, YOU);
                say(m_boy, "Let go! I did not take anything. This is my bread. I know it from before.");
                say(YOU, "And the sausage?");
                say(m_boy, "The sausage is my grandmother's. She does not know it yet.");
                ask({ { "back", "Come on. We are going to take it back together." }, { "pay", "Stay here. I will pay Mr Oster for it." }, { "go", "Run. I was never here." } });
            }
            if (picked("back")) { say(m_boy, "Together? You will do the talking?"); follow(m_boy, 1.4f, 5); return go(Bargain); }
            if (picked("pay")) { say(m_boy, "Really? I will wait. I will wait and not eat it. Not much of it."); leave(m_boy, 1.6f); return go(Hidden); }
            if (picked("go")) { say(m_boy, "You are all right. If you ever need anything carried, I am always about."); leave(m_boy, 3.4f); return end("go"); }
            return;
        case Bargain:
            there(who(m_boss).pos, 1, "Take the boy back to Mr Oster");
            if (!asked() && press(m_boss, "speak for the boy")) {
                does(m_boss, A::ArmsFolded); face(m_boss, YOU); face(m_boy, m_boss);
                say(m_boss, "So. The philosopher comes back.");
                say(m_boy, "I am sorry about the sausage. And the bread. And Tuesday.");
                say(m_boss, "Tuesday? What was on Tuesday?");
                ask({ { "work", "He can carry. You have crates out here since morning." }, { "scold", "He gave it back. That should be the end of it." } });
            }
            if (picked("work")) {
                say(m_boss, "Those crates have been killing my back. You, philosopher: after school, one hour.");
                say(m_boy, "For money?");
                say(m_boss, "For sausage. And money. Go, before I become a nice man.");
                pass(m_bag, m_boss, H::Chest); who(m_boy).stays = true;
                return end("work");
            }
            if (picked("scold")) {
                say(m_boss, "The end is when I have counted. Fine. Go home, boy, and use the door like people.");
                pass(m_bag, m_boss, H::Chest); leave(m_boy, 2);
                return end("back");
            }
            return;
        case Hidden:
            there(who(m_boss).pos, 1, "Pay Mr Oster for the bread and the sausage");
            if (!press(m_boss, "pay eight dollars for the boy")) return;
            money(-8); does(m_boss, A::OnHips); face(m_boss, YOU);
            say(m_boss, "You pay? For him? Is he yours?");
            say(YOU, "Today he is.");
            say(m_boss, "Then you should know he likes the rye. Come in any time. For you I take the thumb off the scale.");
            return end("paid");
        }
    }
    void dropped() override { end(stage() == Hidden || stage() == Bargain ? "go" : "lost"); }
};

// Two men who worry about glass. They are polite; it is the glass that ought to be afraid.
class Racket : public IncidentPlay {
    enum { Talk, Face, Push, Bluff, After };
    int m_boss = 0, m_big = 0, m_small = 0, m_crates = 0;
    float m_nerve = 0;

    void set() override {
        m_boss = cast("Mrs Halloran", Woman, wall(0), m_at.yawOut(), A::Stand);
        who(m_boss).stays = true;
        m_big = cast("Large man", Man, spot(.5f, -.2f), m_at.yawIn(), A::ArmsFolded);
        m_small = cast("Small man in a good coat", Man, spot(-.8f, -.1f), m_at.yawIn(), A::Pockets);
        who(m_big).scale = 1.08f; who(m_small).scale = .93f;
        m_crates = put(T::CrateStack, m_at.p(2.2f, m_at.toWall - .1f), m_at.yaw());
    }
    void run() override {
        switch (stage()) {
        case Talk:
            if (near_(m_boss, 13) && !talking() && clock() > 1) {
                if (first() || clock() < 2) {
                    say(m_small, "Such a pretty window, Mrs Halloran. We lie awake thinking about it.");
                    say(m_boss, "I sleep well, thank you.");
                    say(m_small, "Windows are delicate. Fruit is delicate. My friend here is not.");
                    say(m_big, "I am not.");
                    m_nerve = 3;
                } else m_nerve += m_dt;
            } else if (!near_(m_boss, 13)) go(Talk);
            if (press(m_small, "step in between")) return go(Face);
            if (m_nerve > 14) {
                bark(m_big, "Oops.", 3); prop(m_crates).what = T::CratesDown; noise(V::Clatter, prop(m_crates).pos, 1, 1.2f);
                say(m_boss, "Eleven dollars of oranges! All right. All right. Here. Take it.");
                say(m_small, "A pleasure to know that you are safe.");
                leave(m_small); leave(m_big);
                return go(After);
            }
            return;
        case Face:
            if (first()) {
                face(m_big, YOU); face(m_small, YOU);
                say(m_small, "And who might this be?");
                ask({ { "customer", "A customer. You are standing in front of the oranges." }, { "police", "The officer round the corner asked me the same about you." }, { "big", "Somebody about your friend's size, on the inside." }, { "sorry", "Nobody. I am lost." } });
            }
            if (picked("customer")) {
                say(m_small, "Then buy an orange.");
                say(YOU, "I will take all of them. Slowly. I count very slowly.");
                say(m_boss, "And I pack slowly. It may take until evening.");
                say(m_big, "Boss, I have to be at my sister's at five.");
                m_nerve = 0; return go(Bluff);
            }
            if (picked("police")) { say(m_small, "There is no officer round the corner. Is there?"); call(WagonKind::PoliceCar); return go(Bluff); }
            if (picked("big")) { say(m_big, "He is not my size."); say(m_small, "It is a manner of speaking, Walter. Show him yours."); return go(Push); }
            if (picked("sorry")) { say(m_small, "Then be lost further down. Mrs Halloran, where were we?"); say(m_boss, "At the till. Where else. Here is your envelope."); leave(m_small); leave(m_big); return go(After); }
            return;
        case Push: {
            // He leans, and whoever stands his ground for six seconds has won.
            aim("Stand your ground: hold F and do not step back");
            face(m_big, YOU); does(m_big, A::OnHips);
            if (!talking() && every(3)) bark(m_big, clock() < 4 ? "I am leaning on you." : "This usually works.", 2.6f);
            if (hold(who(m_big).pos, 2.6f, 6, "stand your ground")) {
                say(m_big, "He does not go anywhere, boss.");
                say(m_small, "I see that, Walter.");
                say(m_big, "Can we go? People are looking. That lady is my dentist.");
                leave(m_big); leave(m_small, 1.7f);
                return end("stood");
            }
            if (clock() > 25 || (clock() > 2 && !near_(m_big, 6))) {
                say(m_small, "There. The street is quiet again. The envelope, Mrs Halloran.");
                leave(m_big); leave(m_small);
                return go(After);
            }
            return;
        }
        case Bluff:
            if (talking()) return;
            say(m_small, "Walter, we are leaving. The air is bad here.");
            say(m_boss, "Mind the step! It is delicate!");
            leave(m_small, 1.8f); leave(m_big, 1.7f);
            return end("bluff");
        case After:
            if (talking()) return;
            if (!engaged()) return end("undone");
            if (press(m_boss, "say something to Mrs Halloran")) { say(m_boss, "Every month since spring. You at least opened your mouth. Most people study their shoes."); return end("sorry"); }
            if (clock() > 25 || !near_(m_boss, 25)) end("sorry");
            return;
        }
    }
};

// The brake is a stone, and somebody kicked the stone. All of it rolls towards the river.
class RunawayCart : public IncidentPlay {
    enum { Still, Rolls, Caught, Back, Crashed };
    int   m_man = 0, m_cart = 0;
    float m_speed = 0;
    size_t m_leg = 0;
    std::vector<Vec3> m_way;
    Vec3  m_home;

    void set() override {
        m_home = spot(0, -.3f, .75f);
        m_cart = put(T::HotDogCart, m_home, m_at.yaw() + HALF_PI);
        m_man = cast("Pete Kowal", Man, spot(-1.3f, .4f), m_at.yaw(), A::Phone);
        uint32_t s = 77 + (uint32_t)dice(9999);
        m_ground->flight(m_home, m_home - m_at.along * 20, 170, s, m_way);
    }
    void run() override {
        IncidentProp& c = prop(m_cart);
        switch (stage()) {
        case Still:
            if (near_(m_man, 20) && m_way.size() > 4) {
                bark(m_man, "The cart! The cart is going! Somebody stop the cart!", 5);
                does(m_man, EventPose::Shout); noise(V::Clatter, c.pos, .8f, 1.2f);
                return go(Rolls);
            }
            return;
        case Rolls: {
            there(c.pos, 1, "Catch the runaway cart");
            m_speed = std::min(5.2f, m_speed + .42f * m_dt);
            float left = m_speed * m_dt;
            while (left > 0 && m_leg < m_way.size()) {
                const Vec3 d = m_way[m_leg] - c.pos;
                const float l = lengthXZ(d);
                if (l > .05f) c.yaw = dampAngle(c.yaw, std::atan2(d.x, d.z) - HALF_PI, 5, m_dt);
                if (l > left) { c.pos += Vec3(d.x, 0, d.z) * (left / l); left = 0; } else { c.pos = Vec3(m_way[m_leg].x, 0, m_way[m_leg].z); left -= l; ++m_leg; }
            }
            c.roll = .03f * std::sin(clock() * 17);
            if (every(.7f)) noise(V::Clatter, c.pos, .35f, .5f);
            if (nearSpot(c.pos, 9) && clock() > 1 && lengthXZ(m_feed.velocity) > 2.2f) engage();
            if (every(6) && !first()) { bark(m_man, "Forty sausages! Forty sausages and my umbrella!", 4); if (arrived(m_man)) walk(m_man, c.pos, 2.2f); }
            if (hold(c.pos, 2.2f, 1.1f, "hang on to the cart")) { c.roll = 0; return go(Caught); }
            if (m_leg >= m_way.size() || clock() > 40) { c.roll = .22f; noise(V::Clatter, c.pos, 1.2f, 1.5f); return go(Crashed); }
            return;
        }
        case Caught:
            if (first()) { bark(YOU, "Got you.", 2); walk(m_man, c.pos + (m_way[0] - c.pos) * (.0f) - m_at.along * 1.3f, 3.2f); does(m_man, A::Stand); }
            if (near_(m_man, 4) || clock() > 25) {
                face(m_man, YOU);
                say(m_man, "Not one lost! You stopped her with your bare hands. Smell your hands. That is mustard, that is good luck.");
                return go(Back);
            }
            aim("Hold the cart until its owner comes");
            return;
        case Back:
            if (first()) ask({ { "push", "Come on, I will push her back with you." }, { "dog", "I think I have earned a hot dog." }, { "bye", "Get a real brake. Good day." } });
            if (picked("dog")) { say(m_man, "With everything. Onions, kraut, my wedding ring if you want it."); return end("dog"); }
            if (picked("bye")) { say(m_man, "The stone was a good brake for nine years! But yes. Yes."); return end("dog"); }
            if (picked("push")) { m_speed = 1; lay(m_cart, c.pos); return go(Back + 10); }
            return;
        case Back + 10:
            // It goes where he goes, a step ahead of him.
            there(m_home, 1, "Push the cart back to its corner");
            if (first()) say(m_man, "Left a little. She always pulls to the left. Like my brother.");
            {
                const Vec3 v(m_feed.velocity.x, 0, m_feed.velocity.z);
                if (lengthXZ(v) > .3f) c.yaw = dampAngle(c.yaw, std::atan2(v.x, v.z) - HALF_PI, 4, m_dt);
                const Vec3 want = m_feed.player + Vec3(std::sin(c.yaw + HALF_PI), 0, std::cos(c.yaw + HALF_PI)) * 1.35f;
                c.pos = dampV(c.pos, Vec3(want.x, 0, want.z), 7, m_dt);
            }
            follow(m_man, 2.4f, 4);
            if (nearSpot(m_home, 2.2f)) {
                halt(m_man); face(m_man, YOU);
                say(m_man, "Home. You know what, I am going to buy a brake. And you eat here for nothing. Well, for less.");
                return end("home");
            }
            return;
        case Crashed:
            if (first()) { walk(m_man, c.pos - (m_way.back() - m_way[m_way.size() - 2]) * 1.4f, 2.4f); does(m_man, A::OnHips); }
            if (!near_(m_man, 40) || clock() > 60) return end(engaged() ? "spilt" : "away");
            if (press(m_man, "say a kind word")) {
                face(m_man, YOU);
                say(m_man, "She has mustard in her wheels. Nine years, and she leaves me for a wall.");
                say(m_man, "A pigeon has had better business today than I have.");
                return end("spilt");
            }
            return;
        }
    }
};

// Two boxes of the same size went to each other's address. One is a wedding dress.
class MixUp : public IncidentPlay {
    enum { Upset, Carry, There, Return };
    int m_bride = 0, m_box = 0, m_chef = 0, m_other = 0;
    void set() override {
        m_bride = cast("Ines", Woman, wall(0), m_at.yawOut(), A::OnHips);
        m_box = put(T::Parcel, spot(.8f, .4f) + Vec3(0, .12f, 0), m_at.yaw());
        m_chef = cast("Master Fusco", Man, m_to.at + m_to.in * (m_to.toWall - .1f), m_to.yawOut(), A::ArmsFolded);
        m_other = put(T::Parcel, m_to.p(.8f, m_to.toWall - .3f) + Vec3(0, .12f, 0), m_to.yaw());
    }
    void run() override {
        switch (stage()) {
        case Upset:
            if (near_(m_bride, 13) && every(8)) bark(m_bride, clock() < 8 ? "Eels! It is full of eels!" : "I am to be married in smoked eels.", 4);
            if (press(m_bride, "ask about the box")) {
                face(m_bride, YOU);
                say(m_bride, "I was to get my dress today. I opened it and something looked at me.");
                say(m_bride, "The label says Fusco, fishmonger, {to}. So he has my dress. Among the fish.");
                say(m_bride, "The tailor is here in ten minutes and I cannot leave the door.");
                ask({ { "go", "Give me the eels. I will be back with the dress." }, { "phone", "Ring him up and let him come." }, { "no", "Eels are lucky in some countries." } });
            }
            if (picked("go")) { say(m_bride, "Run! But do not shake them. Do not shake either of them."); pass(m_box, YOU, H::Chest); limit(210); return go(Carry); }
            if (picked("phone")) { say(m_bride, "I did. He said: madam, I am holding something with sleeves, call later."); say(m_bride, "It will work out. It has to work out."); return end("phone"); }
            if (picked("no")) { say(m_bride, "Which ones? I will move there."); return end("phone"); }
            return;
        case Carry:
            there(who(m_chef).pos, 1, "Take the eels to Master Fusco, {to}");
            if (every(20) && !first()) bark(YOU, "It moved. No. It did not move.", 3);
            if (press(m_chef, "swap boxes")) return go(There);
            return;
        case There:
            if (first()) {
                face(m_chef, YOU); lay(m_box, m_to.p(-.8f, m_to.toWall - .3f) + Vec3(0, .12f, 0));
                say(m_chef, "My eels! I had already told the Admiral there would be none.");
                say(m_chef, "And this, take this away. I opened it and it was like walking in on somebody.");
                pass(m_other, YOU, H::Chest);
                ask({ { "straight", "Nobody has touched it, I hope?" }, { "peek", "Is it a nice one?" } });
            }
            if (picked("straight")) say(m_chef, "With these hands? I called my wife. She folded it. She cried on it a little.");
            if (picked("peek")) say(m_chef, "I have sold fish for thirty years, and I would have married it.");
            if (picked("straight") || picked("peek")) return go(Return);
            return;
        case Return:
            there(who(m_bride).pos, 1, "Bring Ines her dress");
            if (!press(m_bride, "give her the dress")) return;
            pass(m_other, m_bride, H::Chest); face(m_bride, YOU);
            if (late()) { say(m_bride, "You have it! The tailor has gone. He will pin it on the church steps, he said, if he must."); say(m_bride, "It smells a very little of the sea. I do not mind. He is a sailor."); return end("late"); }
            say(m_bride, "It is here, it is whole, and it does not smell of anything but paper.");
            say(m_bride, "Saturday at noon. You will stand on my side, I have more uncles than friends.");
            return end("dress");
        }
    }
};

// He laughed with his mouth full. There is about a minute.
class Choking : public IncidentPlay {
    enum { Lunch, Chokes, Breathes, Down };
    int  m_man = 0, m_wife = 0, m_waiter = 0, m_thrusts = 0;
    float m_beatAt = 0;
    void set() override {
        put(T::CafeTable, m_at.p(0, m_at.toWall - .1f));
        put(T::Stool, m_at.p(-.72f, m_at.toWall - .1f)); put(T::Stool, m_at.p(.72f, m_at.toWall - .1f));
        m_man = cast("Mr Lindholm", Man, m_at.p(-.72f, m_at.toWall - .1f), m_at.yaw(), A::SitEat);
        m_wife = cast("Mrs Lindholm", Woman, m_at.p(.72f, m_at.toWall - .1f), m_at.yaw() + PI, A::SitTalk);
        for (int i : { m_man, m_wife }) { who(i).fit.table = .745f; who(i).fit.tableAt = .3f; }
        m_waiter = cast("Waiter", Man, wall(2.6f), m_at.yawOut(), A::Tray);
        who(m_waiter).stays = true;
    }
    void run() override {
        switch (stage()) {
        case Lunch:
            if (near_(m_man, 12) && clock() > 2) {
                bark(m_wife, "Karl? Karl, stop it, that is not funny. Karl!", 5);
                does(m_man, A::Stand); does(m_wife, EventPose::Shout);
                straight(m_man, spot(-.5f, -.1f), 1.2f);
                limit(55); return go(Chokes);
            }
            return;
        case Chokes: {
            // Firm and in time: too quick does nothing, and every good one is felt.
            does(m_man, A::Kneel);
            if (arrived(m_man)) who(m_man).act = A::Bow;
            m_beatAt += m_dt;
            m_moment = m_beatAt > 1.1f && m_beatAt < 2.1f ? 1.0f : 0.0f;
            aim(m_thrusts ? "Again, firmly, when he has drawn himself up" : "He cannot breathe: get behind him");
            if (press(who(m_man).pos, 2.0f, m_moment > .5f ? "push up under his ribs  - now!" : "get your arms round him", 105)) {
                if (m_moment > .5f) { ++m_thrusts; bark(m_waiter, m_thrusts == 1 ? "It moved! Something moved!" : "Again! Again!", 2); }
                else bark(m_wife, "Not so fast, let him stand up!", 2);
                m_beatAt = 0;
            }
            if (m_thrusts >= 3) return go(Breathes);
            if (every(12) && !first()) bark(m_waiter, "Does anybody know how? I only know wine!", 3);
            if (late()) return go(Down);
            return;
        }
        case Breathes:
            if (first()) {
                noLimit(); does(m_man, A::Stand); does(m_wife, A::Clap); face(m_man, YOU);
                noise(V::Clatter, who(m_man).pos, .4f, .6f);
                say(m_man, "Hah. Hah. The olive. It was the olive.");
                say(m_wife, "Thirty years I tell him: laugh or eat!");
                say(m_man, "Sir, that is the best thing anybody has ever done to me from behind.");
                say(m_waiter, "The olive is on table four. They have not noticed. The lunch is on the house. For all of you.");
            }
            if (!talking()) end("saved");
            return;
        case Down:
            if (first()) {
                call(WagonKind::Ambulance); does(m_man, A::Sit); who(m_man).fit.seat = .1f; does(m_waiter, A::Call);
                say(m_waiter, "I have rung! They are two streets away!");
                say(m_wife, "He is breathing. A little. Like a kettle. Karl, keep being a kettle.");
                say(m_man, "Olive.");
                who(m_man).stays = who(m_wife).stays = true;
            }
            if (!talking()) end(engaged() ? "tried" : "undone");
            return;
        }
    }
};
} // namespace

void incidentsMarket(IncidentInfos& all) {
    using W = IncidentAfter;
    all.push_back({ "shoplifter", "The philosopher and the sausage", IncidentSpot::Shop, incidentzone::any, 8, 19, incidentsky::any, 1, false, false, 0, 0, IncidentSpot::Pavement, kFood, "away", "lost", {
        { "away", "A boy ran out of a shop on {street}. Lunch, by the look of it." },
        { "lost", "Chased a boy with a paper bag on {street}. He knows the corners better." },
        { "go", "Let a boy run with his grandmother's sausage.", 0, W::Thanks, "Boy", "It is me! Grandmother says this is for you. It is a jar. She will not say what is in it.", 5 },
        { "back", "Took a boy and a sausage back to Mr Oster.", 5, W::Thanks, "Mr Oster", "You brought the bread back that day. Honest people should not have to pay for coffee.", 10 },
        { "work", "Found a boy on {street} an hour's work a day, paid in sausage.", 5, W::Discount, "Mr Oster", "The philosopher stacks crates like a poet, but he stacks them. For you, a fifth off everything this week.", 20, (int)ShopKind::Deli },
        { "paid", "Paid eight dollars for somebody else's lunch.", 0, W::Discount, "Mr Oster", "For you the thumb stays off the scale. A quarter off this week.", 25, (int)ShopKind::Deli } }, incidentMake<Shoplifter> });
    all.push_back({ "racket", "Two men who worry about glass", IncidentSpot::Shop, incidentzone::any, 9, 20, incidentsky::any, 1, true, false, 0, 0, IncidentSpot::Pavement, kFood | shop(ShopKind::Hardware) | shop(ShopKind::Flowers), "undone", "sorry", {
        { "undone", "Two men had a talk with a shopkeeper on {street}. Oranges rolled." },
        { "sorry", "Mrs Halloran paid two men on {street} to be left alone. I did not stop it." },
        { "bluff", "Talked two collectors away from a shop door on {street}.", 0, W::Discount, "Mrs Halloran", "The envelope is still in my till. Come and spend it with me: a third off, all week.", 30, (int)ShopKind::Deli },
        { "stood", "A large man leaned on me on {street}. I stayed where I was.", 0, W::Rival, "Small man in a good coat", "You cost us a customer. Walter has been to the gymnasium since. There is a fee for that.", 40 } }, incidentMake<Racket> });
    all.push_back({ "cart", "Forty sausages", IncidentSpot::Pavement, incidentzone::any, 10, 20, incidentsky::any, 1.2f, false, false, 0, 0, IncidentSpot::Pavement, 0, "away", "spilt", {
        { "away", "A hot dog cart went down {street} without its owner." },
        { "spilt", "A hot dog cart ran into a wall on {street}. The pigeons were very happy.", 0, W::Thanks, "Pete Kowal", "She rolls again! You were kind when she was on her side. One with everything, and keep the change.", 4 },
        { "dog", "Stopped a runaway hot dog cart on {street}, by hand.", 12, W::Discount, "Pete Kowal", "I told them at every counter on my corner about you. A bit off, all week, wherever there is food.", 10, (int)ShopKind::Diner },
        { "home", "Stopped a runaway cart on {street} and pushed it home.", 20, W::Thanks, "Pete Kowal", "Look! A brake! With a handle! I named it after you, or I would, if I knew your name.", 15 } }, incidentMake<RunawayCart> });
    all.push_back({ "mixup", "Eels for the bride", IncidentSpot::Wall, incidentzone::homes | incidentzone::busy, 9, 18, incidentsky::any, 1, false, false, 90, 210, IncidentSpot::Wall, 0, "undone", "kept", {
        { "undone", "A woman on {street} was shouting about eels." },
        { "phone", "A bride on {street} got a box of eels. I left her to it." },
        { "kept", "Walked off with somebody's box. It was eels, or a wedding dress. I never dared look.", 0, W::Rival, "Uncle of the bride", "You! She married in a curtain. A nice curtain. You will help to pay for the curtain.", 30 },
        { "late", "Carried eels one way and a wedding dress the other. The tailor had gone.", 15, W::Word, "Ines", "We are married! It smelled of the sea, and he said that it smelled of home. Cake is in the post.", 10 },
        { "dress", "Swapped a box of eels for a wedding dress in time for the tailor.", 25, W::Word, "Ines", "The uncles danced on the table, and Master Fusco danced with the Admiral. This is from the plate they passed round.", 35 } }, incidentMake<MixUp> });
    all.push_back({ "choking", "The olive", IncidentSpot::Wall, incidentzone::busy | incidentzone::homes, 11.5f, 21, incidentsky::dry, 1, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "tried", {
        { "undone", "Somebody was taken ill at a table on {street}. An ambulance came." },
        { "tried", "Tried to help a man who was choking on {street}. The ambulance was quicker than I was good.", 0, W::Word, "Mr Lindholm", "I am home. I hear you tried. More than the waiter did. Yours, with soup only, K. Lindholm." },
        { "saved", "Got an olive out of Mr Lindholm on {street}. He is off olives.", 15, W::Thanks, "Mrs Lindholm", "He is alive and he is telling it at every dinner, and in every telling you get taller. Please take this.", 40 } }, incidentMake<Choking> });
}

} // namespace pm
