// Those who do not read signs: a dog with nine metres of lead behind him, a cat in a tree,
// a starling who knows things, and a kite, which is nearly an animal.
#include "IncidentsStage.h"

namespace pm {
namespace {

// Running after him is what he wants. Whoever runs away from him has him at once.
class LooseDog : public IncidentPlay {
    enum { Off, Play_, Got, Home };
    int m_dog = 0, m_owner = 0; float m_trust = 0;
    void set() override {
        m_owner = cast("Mr Vandermeer", Man, spot(-2, 0), m_at.yaw(), A::OnHips);
        m_dog = beast("Admiral", AnimalKind::Dog, dice(3), spot(3, 0), m_at.yaw()); who(m_dog).scale = 1.1f;
    }
    void run() override {
        IncidentActor& d = who(m_dog);
        switch (stage()) {
        case Off:
            if (near_(m_owner, 22)) { bark(m_owner, "Admiral! ADMIRAL! Sit! Stay! Be a good... oh, what is the use.", 5); noise(V::Dog, d.pos, 1, 1.5f); flee(m_dog, 5.6f, 40); return go(Play_); }
            return;
        case Play_: {
            there(d.pos, 1, "Admiral is off his lead. Dogs do not like to be chased, they love it");
            if (near_(m_dog, 14) && clock() > 1 && lengthXZ(m_feed.velocity) > 2.2f) engage();
            const float v = lengthXZ(m_feed.velocity), away = lengthXZ(d.pos - m_feed.player);
            // He bolts from a run and comes to look at whoever stands still.
            if (v > 3.2f && away < 7 && !d.walking()) { flee(m_dog, 6.2f, 32); m_trust = 0; if (rnd() < .5f) noise(V::Dog, d.pos, .9f, .8f, 1); bark(m_owner, "He thinks that it is a game! He thinks that everything is a game!", 3); }
            else if (v < 1.9f && away < 16) {
                m_trust += m_dt;
                if (m_trust > 1.5f && away > 1.9f && !d.walking()) { const Vec3 to = m_feed.player + (d.pos - m_feed.player) * (1.3f / std::max(1.3f, away)); walk(m_dog, to, 1.6f); }
            } else if (away > 24 && !d.walking()) d.yaw = dampAngle(d.yaw, yawTo(d.pos, m_feed.player), 3, m_dt);
            d.sits = m_trust > 3 && !d.walking();
            if (every(9) && !first()) noise(V::Dog, d.pos, .7f, .7f, dice(3));
            if (press(m_dog, m_trust > 1 ? "take hold of his collar" : "grab at him", 2.0f)) {
                if (m_trust > 1 || !d.walking()) return go(Got);
                flee(m_dog, 6.2f, 32); m_trust = 0;
            }
            if (clock() > 150) { leave(m_dog, 4); return end(engaged() ? "ran" : "undone"); }
            return;
        }
        case Got:
            if (first()) { d.sits = true; halt(m_dog); face(m_dog, YOU); say(YOU, "Got you, sailor. What does it say here? 'If found, I am not lost.'"); follow(m_dog, 1.2f, 6); d.sits = false; return go(Home); }
            return;
        case Home:
            there(who(m_owner).pos, 1, "Take Admiral back to his master");
            if (first()) halt(m_owner);
            if (!press(m_owner, "hand over the dog")) return;
            follow(m_dog, 1.2f, 3); halt(m_dog); straight(m_dog, who(m_owner).pos + m_at.along * .9f, 1.5f); d.sits = true;
            face(m_owner, m_dog); say(m_owner, "Nine years I have had him, and he has never once come when I called."); face(m_owner, YOU);
            say(YOU, "I stood still."); say(m_owner, "You stood... In nine years nobody told me that. My wife told me that. I thought that she meant me.");
            return end("back");
        }
    }
    void dropped() override { end("ran"); }
};

// He went up after a leaf. The leaf has come down.
class CatInTree : public IncidentPlay {
    enum { Mews, Talk, Climb, Fish, Down };
    int m_girl = 0, m_cat = 0, m_man = 0, m_ladder = 0; float m_nerve = 0; float m_top = 3; bool m_fish = false; Vec3 m_foot;
    void set() override {
        const Vec3 trunk = m_at.post; m_top = clampf(m_at.high * .55f, 2.6f, 4.4f);
        m_cat = beast("Pudding", AnimalKind::Cat, 0, trunk + m_at.in * .30f, m_at.yawIn()); who(m_cat).up = m_top; who(m_cat).stays = true;
        m_foot = trunk + m_at.in * .95f; m_foot.y = 0; m_ground->settle(m_foot, .3f, 2);
        m_girl = cast("Nora", Girl, spot(1.4f, .2f), m_at.yawOut(), A::Gaze);
        m_man = cast("Fishmonger", Man, wall(-4.5f), m_at.yawOut(), A::ArmsFolded);
        m_ladder = put(T::Ladder, m_at.p(-3.2f, m_at.toWall - .1f), m_at.yawOut()); prop(m_ladder).pitch = -.12f;
    }
    void run() override {
        IncidentActor& c = who(m_cat);
        switch (stage()) {
        case Mews:
            if (near_(m_girl, 15) && every(8)) bark(m_girl, clock() < 8 ? "Pudding! Come down! I will never say 'fat' again!" : "He looks at me. He has never been so high. He has never been so anything.", 4);
            if (press(m_girl, "ask about the cat")) return go(Talk);
            return;
        case Talk:
            if (first()) {
                face(m_girl, YOU);
                say(m_girl, "He went up after a leaf. He is an indoor cat. He did not know that trees go on.");
                say(m_man, "The painter left his ladder. And cats like my herring, if anybody asks me. Nobody asks me.");
                ask({ { "ladder", "I will fetch the ladder." }, { "herring", "One herring, please, sir." }, { "wait", "He will come down when he is hungry." } });
            }
            if (picked("ladder")) return go(Climb);
            if (picked("herring")) return go(Fish);
            if (picked("wait")) { say(m_girl, "He is always hungry. He has been hungry since he was born. That is not what is keeping him."); who(m_girl).stays = true; return end("wait"); }
            return;
        case Climb: {
            const Vec3 trunk = m_at.post;
            if (prop(m_ladder).on == -9 && m_nerve == 0) {
                there(prop(m_ladder).pos, 1, "Fetch the painter's ladder");
                if (press(prop(m_ladder).pos, 1.9f, "take the ladder")) { pass(m_ladder, YOU, H::Back); m_nerve = .001f; }
                return;
            }
            if (prop(m_ladder).on == YOU) {
                there(m_foot, 1, "Set the ladder against the tree");
                if (press(m_foot, 2.0f, "set it up")) { lay(m_ladder, trunk + m_at.in * .75f); prop(m_ladder).pitch = -.18f; prop(m_ladder).yaw = prop(m_ladder).yawWas = m_at.yawIn(); noise(V::Clatter, trunk, .5f, .5f); }
                return;
            }
            // On the ladder: stretch out a hand, and leave it there. He decides.
            aim("Hold out your hand and keep it still");
            if (every(5)) bark(m_girl, clock() < 30 ? "He is sniffing! He is sniffing at you!" : "He likes your sleeve! He is going to like your whole arm!", 3);
            if (hold(m_foot, 2.0f, 4.5f, "hold out a hand to Pudding")) { return go(Down); }
            return;
        }
        case Fish:
            if (!m_fish) {
                there(who(m_man).pos, 1, "Buy a herring for Pudding");
                if (press(m_man, "one herring, two dollars")) { m_fish = true; money(-2); face(m_man, YOU); say(m_man, "The silver one. For a cat one takes the silver one. They look at the clothes."); }
                return;
            }
            there(m_foot, 1, "Put the herring at the foot of the tree");
            if (press(m_foot, 2.0f, "put the herring down")) return go(Down);
            return;
        case Down:
            // Down the trunk, hind end first and grumbling, then on her two feet to the girl.
            if (c.up > 0) { c.up = std::max(0.0f, c.up - 1.1f * m_dt); if (c.up <= 0) { c.up = 0; straight(m_cat, who(m_girl).pos + normalizeSafe(c.pos - who(m_girl).pos, m_at.along) * .55f, 1.4f); } return; }
            if (!arrived(m_cat)) return;
            if (!asked() && !m_done_) {
                m_done_ = true; c.sits = true; does(m_girl, A::Kneel); face(m_girl, m_cat);
                if (m_fish) say(m_man, "Backwards, for a herring! Write that down! Backwards!"); else say(YOU, "He has left me one ear and most of a sleeve.");
                say(m_girl, "Pudding! You are the bravest cat and you are never going out again until Saturday.");
                say(m_girl, "He says thank you. He says it with his back."); return;
            }
            if (!talking()) end(m_fish ? "herring" : "ladder");
            return;
        }
    }
    bool m_done_ = false;
    void dropped() override { who(m_girl).stays = true; end("wait"); }
};

// Torn at Portugal, and caught on somebody's cornice.
class KiteOnWire : public IncidentPlay {
    enum { Stuck, Talk, Pull, Flies, Torn };
    int m_boy = 0, m_kite = 0, m_grand = 0; int m_tugs = 0; Vec3 m_hook;
    void set() override {
        m_boy = cast("Tobias", Boy, spot(0, -.2f), m_at.yawIn(), A::Gaze);
        m_grand = cast("Grandfather", Man, spot(-1.3f, .3f), m_at.yaw(), A::Gaze);
        m_hook = m_at.p(.5f, m_at.toWall - .2f) + Vec3(0, 4.6f, 0);
        m_kite = put(T::Kite, m_hook, m_at.yawOut()); prop(m_kite).roll = .5f;
    }
    void dress(EventScene& s, float) const override {
        const Vec3 hand = who(m_boy).pos + Vec3(0, 1.1f, 0);
        if (prop(m_kite).here && stage() != Torn) s.things.push_back({ EventThing::Rope, eventSpan(hand, prop(m_kite).pos, .012f) });
    }
    void run() override {
        IncidentProp& k = prop(m_kite);
        const float gust = .5f + .5f * std::sin((float)std::fmod(m_feed.seconds, 1000.0) * 1.25f);
        if (stage() < Flies) { k.roll = .5f + .12f * std::sin(clock() * 5) * gust; }
        switch (stage()) {
        case Stuck:
            if (near_(m_boy, 14) && every(8)) bark(clock() < 8 ? m_boy : m_grand, clock() < 8 ? "It is stuck, Opa. It is stuck, and it is looking at me." : "In my day kites came down when they were told.", 4);
            if (press(m_boy, "look at the kite with him")) return go(Talk);
            return;
        case Talk:
            if (first()) {
                face(m_boy, YOU); say(m_boy, "Opa made it. Out of a map. That is why it is torn at Portugal.");
                say(m_grand, "One pull when the wind lifts it, and it is free. One pull when it does not, and it is two maps."); say(m_grand, "I would do it myself, but my eyes are for close things now.");
                ask({ { "pull", "Give me the string. Tell me when." }, { "buy", "Here are five dollars for a new one." }, { "no", "It looks nice up there." } });
            }
            if (picked("pull")) { say(m_boy, "When it goes fat. You will see. When it goes fat, pull!"); return go(Pull); }
            if (picked("buy")) { money(-5); say(m_boy, "Thank you. Do they have them with Portugal?"); return end("bought"); }
            if (picked("no")) { say(m_boy, "It is not nice for the kite."); return end("no"); }
            return;
        case Pull:
            aim("Pull when the wind lifts the kite");
            m_moment = gust > .72f ? 1.0f : 0.0f;
            k.scale = 1 + .08f * gust;
            if (press(who(m_boy).pos, 2.4f, m_moment > .5f ? "pull  - now!" : "pull the string", 104)) {
                if (m_moment > .5f) { if (++m_tugs >= 2) return go(Flies); bark(m_boy, "It moved! Once more! When it is fat!", 3); }
                else { m_tugs -= 1; noise(V::Clatter, k.pos, .3f, .3f); bark(m_grand, "Patience! That was Spain!", 3); if (m_tugs <= -3) return go(Torn); }
            }
            return;
        case Flies: {
            const float u = saturate(clock() / 6), t = clock();
            k.pos = lerp(m_hook, m_at.at - m_at.in * 4 + Vec3(0, 17, 0), smoothstep01(u)) + Vec3(std::sin(t * .9f), .6f * std::sin(t * 1.7f), std::cos(t * .7f)) * u;
            k.roll = lerpf(.5f, .15f * std::sin(t * 1.4f), u); k.scale = 1;
            if (first()) { does(m_boy, EventPose::Cheer); does(m_grand, EventPose::Wave); bark(m_boy, "It flies! Portugal flies!", 4); }
            if (clock() > 4 && clock() - m_dt <= 4) { say(m_boy, "Can you see the street from up there, do you think? If you are a kite?"); say(m_grand, "You can see everything, and nothing is urgent."); say(m_grand, "Here. It is a peach. One does not free a map and go home without a peach."); }
            if (clock() > 6 && !talking()) end("flies");
            return;
        }
        case Torn:
            if (first()) { does(m_boy, A::Stand); say(m_boy, "Now it is two maps."); say(m_grand, "One with the sea, one with the land. Come, we have glue. We have a great deal of glue."); say(m_boy, "Do not be sad. You pulled very strongly."); }
            k.pos.y = std::max(.05f, k.pos.y - 1.6f * m_dt); k.roll += m_dt; if (k.pos.y <= .06f) { k.pitch = HALF_PI; k.roll = 0; }
            if (!talking() && k.pos.y <= .06f) end("torn");
            return;
        }
    }
};

// It sits on a lamp and says what it has heard at home.
class Parrot : public IncidentPlay {
    enum { Sits_, Talk, Whistle, Shoulder };
    int m_lady = 0, m_bird = 0, m_neigh = 0; int m_right = 0; float m_high = 3.1f;
    void set() override {
        m_lady = cast("Madame Orlov", Woman, spot(-1, 0), m_at.yaw(), A::Gaze);
        m_neigh = cast("Neighbour", Man, spot(2.6f, .3f), m_at.yaw() + PI, A::ArmsFolded);
        m_bird = beast("Baron", AnimalKind::Pigeon, 2, m_at.p(.6f, m_at.toWall - .1f), m_at.yawOut()); who(m_bird).up = m_high; who(m_bird).scale = 1.25f; who(m_bird).stays = true;
        put(T::CrateStack, m_at.p(.6f, m_at.toWall - .1f), m_at.yaw()); m_high = 1.18f; who(m_bird).up = m_high;
    }
    void run() override {
        switch (stage()) {
        case Sits_:
            if (near_(m_lady, 14) && every(6)) { static const char* const q[] = { "THE NEIGHBOUR IS AN ONION!", "WHERE IS THE RENT? WHERE IS THE RENT?", "KISS ME, BORIS!" }; const int i = (int)(clock() / 6) % 4; if (i < 3) bark(m_bird, q[i], 4); else bark(m_lady, "He has never said that! I do not know where he has it from!", 4); if (i == 0) bark(m_neigh, "An onion? Who says that? Who says that at home?", 4); }
            if (press(m_lady, "ask about the bird")) return go(Talk);
            return;
        case Talk:
            if (first()) {
                face(m_lady, YOU); say(m_lady, "Baron! My starling! He speaks four languages and has manners in none!"); say(m_neigh, "He called me an onion, madam."); say(m_lady, "He means it botanically!");
                say(m_lady, "He comes to his own tune, but I am too upset to whistle. Can you whistle?");
                ask({ { "yes", "What is the tune?" }, { "grab", "I will just grab him." }, { "who", "Who is Boris?" } });
            }
            if (picked("yes")) return go(Whistle);
            if (picked("grab")) { bark(m_bird, "HANDS OFF, SAILOR!", 3); m_gone_ = true; return go(Shoulder); }
            if (picked("who")) { does(m_neigh, A::Bow); say(m_lady, "Boris is... nobody. Boris is a brand of tea."); say(m_neigh, "My name is Boris."); say(m_lady, "Oh."); say(m_neigh, "Oh."); return go(Whistle + 10); }
            return;
        case Whistle + 10:
            if (first()) ask({ { "yes", "Perhaps I had better whistle for the bird." }, { "leave", "I think that you two can manage." } });
            if (picked("yes")) { m_boris_ = true; return go(Whistle); }
            if (picked("leave")) { say(m_neigh, "I whistle a little, madam."); say(m_bird, "KISS ME, BORIS!"); return end("boris"); }
            return;
        case Whistle: {
            struct Bar { const char* says; const char* good; const char* bad; };
            static const Bar b[3] = { { "It begins low, then up: like a question.", "Doo, doo, DEE?", "DEE, doo, doo." }, { "Then he answers himself, falling.", "DEE, da, doo.", "Doo, da, DEE!" }, { "And at the end, short, like a door bell.", "Dit-dit!", "Dooooooo." } };
            if (first()) { say(m_lady, b[m_bar_].says); if (dice(2)) ask({ { "good", b[m_bar_].good }, { "bad", b[m_bar_].bad } }); else ask({ { "bad", b[m_bar_].bad }, { "good", b[m_bar_].good } }); }
            if (picked("good") || picked("bad")) {
                if (picked("good")) { ++m_right; bark(m_bird, "Hm? HM?", 2); } else bark(m_bird, "FLAT! FLAT!", 2);
                if (++m_bar_ == 3) { m_gone_ = m_right < 2; return go(Shoulder); }
                return go(Whistle);
            }
            return;
        }
        case Shoulder: {
            IncidentActor& bird = who(m_bird);
            if (m_gone_) {
                bird.up += 3 * m_dt; bird.pos += (m_at.along * 3 - m_at.in * 2) * m_dt; bird.was = bird.pos - (m_at.along * 3 - m_at.in * 2) * m_dt;
                if (first()) { say(m_lady, "Baron! There he goes! With all my secrets!"); say(m_neigh, "He will be back, madam. Where else would they listen to him?"); }
                if (bird.up > 28) bird.here = false;
                if (!talking() && !bird.here) end("flown");
                return;
            }
            if (first()) { m_from_ = bird.pos; m_fromUp_ = bird.up; noise(V::Pigeons, bird.pos, .6f, 1); }
            const float u = smoothstep01(saturate(clock() / 1.2f));
            const Vec3 to = who(m_lady).pos + Vec3(.17f, 0, .05f);
            bird.pos = lerp(m_from_, to, u); bird.up = lerpf(m_fromUp_, 1.36f, u) + .5f * std::sin(PI * u);
            if (clock() > 1.3f && clock() - m_dt <= 1.3f) { say(m_bird, "DIT-DIT! WHO IS A GOOD BOY? BARON IS."); say(m_lady, "You bandit! You philosopher! We are going home, and you are going to forget everything you know."); say(m_neigh, m_boris_ ? "I will carry the cage, madam. I am told that I am a brand of tea." : "He might apologise about the onion."); say(m_bird, "SORRY, ONION."); }
            if (clock() > 2 && !talking()) end("whistle");
            return;
        }
        }
    }
    int m_bar_ = 0; bool m_gone_ = false, m_boris_ = false; Vec3 m_from_; float m_fromUp_ = 0;
};
} // namespace

void incidentsBeasts(IncidentInfos& all) {
    using W = IncidentAfter;
    all.push_back({ "dog", "Admiral", IncidentSpot::Pavement, incidentzone::any, 7, 22, incidentsky::any, 1.1f, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "ran", {
        { "undone", "A dog ran past me on {street}, very pleased with himself." },
        { "ran", "Ran after a dog called Admiral on {street}. He enjoyed it very much.", 0, W::Word, "Mr Vandermeer", "He came home at supper. He always does. He looked out of the window all evening, for you, I think." },
        { "back", "Caught Admiral on {street} by standing still.", 10, W::Thanks, "Mr Vandermeer", "He comes! He comes when I stand still! My wife says that it works with me as well. This is from her.", 20 } }, incidentMake<LooseDog> });
    all.push_back({ "cat", "Trees go on", IncidentSpot::Tree, incidentzone::any, 9, 20, incidentsky::dry, 1.1f, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "wait", {
        { "undone", "A girl on {street} was talking to a tree." },
        { "wait", "Pudding is still in his tree on {street}. So is the leaf's cousin.", 0, W::Word, "Nora", "He came down by himself. At four in the morning. On to Papa." },
        { "ladder", "Got Pudding out of a tree on {street}. He kept part of my sleeve.", 0, W::Thanks, "Nora", "Pudding has a harness now. He walks like a policeman. This is for your sleeve, it is all my money and some of Papa's.", 15 },
        { "herring", "Got Pudding out of a tree on {street} with one silver herring.", 0, W::Discount, "Fishmonger", "People ask for 'the cat's herring' now! I have told my brother at the deli to look after you. A fifth off, all week.", 20, 0 } }, incidentMake<CatInTree> });
    all.push_back({ "kite", "Torn at Portugal", IncidentSpot::Wall, incidentzone::any, 9, 19, incidentsky::dry, 1, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "no", {
        { "undone", "A kite hung on a house on {street}, and a boy hung on the kite." },
        { "no", "Told a boy on {street} that his kite looked nice up there." },
        { "bought", "Gave a boy on {street} five dollars for another kite. It had to have Portugal." },
        { "torn", "Pulled a kite in half on {street}. We were very polite about it.", 0, W::Word, "Tobias", "We glued it. It has two Portugals now, and flies in circles. Opa says that most things do." },
        { "flies", "Freed a kite on {street}. Portugal flies.", 0, W::Thanks, "Grandfather", "He wants to be a kite when he is grown up. I said that it pays badly. Take this, I sold the other half of the atlas.", 20 } }, incidentMake<KiteOnWire> });
    all.push_back({ "parrot", "A brand of tea", IncidentSpot::Wall, incidentzone::homes | incidentzone::busy, 9, 20, incidentsky::dry, 1, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "flown", {
        { "undone", "A bird on {street} called somebody an onion." },
        { "flown", "Baron has flown from {street}, with all of Madame Orlov's secrets.", 0, W::Word, "Madame Orlov", "He is back. He has learned to say 'taxi'. I have had nine taxis since Thursday." },
        { "whistle", "Whistled Baron the starling off a crate on {street}. He has apologised to the onion.", 10, W::Thanks, "Madame Orlov", "He whistles YOU now! All day! The neighbour has moved to the other room. Please take this, and come and be whistled at.", 20 },
        { "boris", "Left Madame Orlov and Boris on {street} to a starling who knows more than he should.", 0, W::Word, "Boris", "We are to be married. The bird is best man. Nobody could stop him. There is something in here for you to buy a hat with.", 30 } }, incidentMake<Parrot> });
}

} // namespace pm
