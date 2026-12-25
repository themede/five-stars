// Things on the ground: a wallet, a ring under bars, a novel in the wind, a bunch of keys.
#include "IncidentsStage.h"

namespace pm {
namespace {

// Sixty dollars and a face on a card. Nobody saw.
class DroppedWallet : public IncidentPlay {
    enum { Lies, Look, Owner, Talk };
    int  m_wallet = 0, m_owner = 0;
    void set() override {
        m_wallet = put(T::Wallet, spot(0, -.1f), rnd(0, 6));
        prop(m_wallet).scale = 1.35f;
        m_owner = cast("Nils Aker", Man, m_to.at, m_to.yaw(), A::Pockets);
        m_leash = 400;
    }
    void undone() override { end("undone"); }
    void dropped() override { end("kept"); }
    void run() override {
        switch (stage()) {
        case Lies:
            if (nearSpot(prop(m_wallet).pos, 7) && every(30)) tell("Something brown is lying on the pavement.");
            if (press(prop(m_wallet).pos, 1.7f, "pick it up")) { pass(m_wallet, YOU, H::Hand); return go(Look); }
            if (!nearSpot(prop(m_wallet).pos, 90) && clock() > 4) return end("undone");
            return;
        case Look:
            if (first()) {
                say(YOU, "Sixty dollars. A library card. Nils Aker. A picture of a dog.");
                ask({ { "find", "The card says where he works. I could walk over." }, { "keep", "Sixty dollars is sixty dollars." }, { "post", "Into the post box with it, as it is." } });
            }
            if (picked("find")) return go(Owner);
            if (picked("keep")) { lose(m_wallet); say(YOU, "The dog in the picture looks at me."); return end("kept"); }
            if (picked("post")) { lose(m_wallet); say(YOU, "It is somebody else's worry now, and somebody else's honesty."); return end("post"); }
            return;
        case Owner:
            there(who(m_owner).pos, 1, "Look for Nils Aker, {to}");
            if (near_(m_owner, 13) && every(8)) bark(m_owner, "Left pocket. Right pocket. Coat. Left pocket.", 4);
            if (press(m_owner, "ask him what his dog is called")) return go(Talk);
            return;
        case Talk:
            if (first()) {
                face(m_owner, YOU); does(m_owner, A::Stand);
                say(m_owner, "My dog? Biscuit. Why? Has something happened to Biscuit?");
                say(YOU, "Biscuit is fine. He is in here, next to sixty dollars.");
                say(m_owner, "You brought it? With the money? All the way?");
                ask({ { "all", "Count it, if you like." }, { "half", "There were forty when I found it." } });
            }
            if (picked("all")) { pass(m_wallet, m_owner, H::Hand); say(m_owner, "I will not count it. I want to be able to say that I did not count it."); say(m_owner, "Take the twenty. Biscuit insists."); return end("back"); }
            if (picked("half")) { pass(m_wallet, m_owner, H::Hand); say(m_owner, "Forty? I was sure... Well. Forty is wonderful. Thank you."); say(m_owner, "I had written the number down this morning. It does not matter. Really."); return end("short"); }
            return;
        }
    }
};

// Bars, dark, something that shines. She has chewing gum, he has string.
class RingInGrate : public IncidentPlay {
    enum { Kneels, Ask, Fish, Got, Fell };
    int m_her = 0, m_him = 0, m_grate = 0, m_misses = 0;
    float m_swing = 0;
    void set() override {
        m_grate = put(T::Grate, spot(0, -.2f, .4f), m_at.yaw());
        m_her = cast("Lotte", Woman, prop(m_grate).pos + m_at.along * .75f, m_at.yaw() + PI, A::Kneel);
        m_him = cast("Emil", Man, prop(m_grate).pos + m_at.in * .85f + m_at.along * .3f, m_at.yawOut(), A::OnHips);
    }
    void run() override {
        const Vec3 at = prop(m_grate).pos;
        switch (stage()) {
        case Kneels:
            if (near_(m_her, 11) && every(9)) bark(clock() < 9 ? m_her : m_him, clock() < 9 ? "I can see it. I can see it and I cannot reach it." : "I said wear it on the chain. I did not say anything.", 4);
            if (press(m_her, "ask what is down there")) return go(Ask);
            return;
        case Ask:
            if (first()) {
                face(m_her, YOU); face(m_him, YOU);
                say(m_her, "My ring. My hands were cold and it went, tick, tick, like that, through the bars.");
                say(m_him, "It was my grandmother's. She swam the Danube with it in her cheek.");
                say(m_him, "I have string and a hairpin and no patience.");
                ask({ { "fish", "Give me the string. My patience is excellent." }, { "city", "The city has a man with a key for these." }, { "no", "It is only a ring. You still have each other." } });
            }
            if (picked("fish")) { say(m_her, "When it stops swinging, then down. Not before. I have done it nine times wrong."); return go(Fish); }
            if (picked("city")) { say(m_him, "He came. He said Thursday. He did not say which."); return end("city"); }
            if (picked("no")) { say(m_her, "At the moment I would rather have the ring."); return end("city"); }
            return;
        case Fish:
            // The hook swings, a little less each time; every miss sets it off again.
            m_swing += m_dt;
            m_moment = std::fabs(std::sin(m_swing * 1.7f)) < .30f ? 1.0f : 0.0f;
            aim(m_misses ? "Let it hang still, then lower it. Not too quickly" : "The hook swings. Drop it as it passes the middle");
            if (press(at, 1.9f, m_moment > .5f ? "lower the hook  - now!" : "lower the hook", 101)) {
                if (m_moment > .5f && m_swing > 1.2f) return go(Got);
                ++m_misses; m_swing = 0;
                static const char* const miss[] = { "So close! I heard it ring!", "Now it is behind the leaf.", "It is all right. It is all right. Emil, tell him it is all right." };
                bark(m_misses % 2 ? m_her : m_him, miss[std::min(2, m_misses - 1)], 3);
                if (m_misses >= 4) return go(Fell);
            }
            return;
        case Got:
            if (first()) {
                does(m_her, A::Clap); const int ring = give(T::RingBox, m_her, H::Hand); prop(ring).scale = .8f;
                say(YOU, "Something is on it. It is heavy for a hairpin.");
                say(m_her, "Slowly, slowly, slowly. Yes! Emil, he has it!");
                say(m_him, "The Danube and now the drains. What a life for a small ring.");
                say(m_her, "It goes on the chain. Do not say anything, Emil.");
            }
            if (!talking()) end("got");
            return;
        case Fell:
            if (first()) {
                does(m_her, A::Stand);
                say(m_him, "It slipped off the ledge. I heard the water.");
                say(m_her, "Then it is going to the sea. She would have liked that, your grandmother.");
                say(m_him, "She would have jumped in after it. Come. Thank you, sir. You were very patient. Up to a point.");
            }
            if (!talking()) end("sea");
            return;
        }
    }
    void dropped() override { end("city"); }
};

// Three hundred pages and one gust of wind. Chapter nine is the furthest.
class Manuscript : public IncidentPlay {
    enum { Waits, Gust, Gather, Give };
    static constexpr int kPages = 8;
    int  m_poet = 0, m_page[kPages] = {}, m_got = 0;
    Vec3 m_from[kPages], m_goes[kPages];
    void set() override {
        m_poet = cast("Agnes Loew", Woman, spot(0, .3f), m_at.yaw(), A::Bags);
        for (int i = 0; i < kPages; ++i) {
            m_from[i] = who(m_poet).pos + Vec3(0, 1.0f, 0);
            m_page[i] = give(T::PaperSheet, m_poet, H::Chest); prop(m_page[i]).pitch = -.9f; prop(m_page[i]).scale = 1.25f;
            // Down the street, each a bit further, against walls and kerbs.
            m_goes[i] = spot(-9.0f + 2.7f * (float)i + rnd(-.8f, .8f), rnd(-1, 1) * 1.4f, .2f);
        }
    }
    void run() override {
        switch (stage()) {
        case Waits:
            if (near_(m_poet, 15)) {
                bark(m_poet, "No! No no no! Chapter four! CHAPTER NINE!", 5); does(m_poet, EventPose::Shout);
                for (int i = 0; i < kPages; ++i) { IncidentProp& p = prop(m_page[i]); lay(m_page[i], m_from[i]); p.pitch = 0; }
                limit(45); return go(Gust);
            }
            return;
        case Gust:
        case Gather: {
            // They sail, land, and shift a little whenever the wind comes again.
            const float t = stage() == Gust ? clock() : 9.0f;
            for (int i = 0; i < kPages; ++i) {
                IncidentProp& p = prop(m_page[i]);
                if (!p.here) continue;
                const float a = saturate(t / (1.6f + .35f * (float)i));
                p.pos = lerp(m_from[i], m_goes[i], a) + Vec3(0, a < 1 ? 1.3f * std::sin(PI * a) : .012f, 0);
                if (a < 1) { p.yaw += 5 * m_dt; p.pitch = .7f * std::sin(clock() * 7 + (float)i); p.roll = .6f * std::sin(clock() * 5 + (float)i * 2); } else { p.pitch = .05f; p.roll = 0; }
            }
            if (stage() == Gust) { if (clock() > 5) go(Gather); }
            char line[80];
            std::snprintf(line, sizeof line, "Gather the pages: %d of %d", m_got, kPages);
            aim(line);
            for (int i = 0; i < kPages; ++i) {
                IncidentProp& p = prop(m_page[i]);
                if (!p.here || !press(p.pos, 1.8f, "pick up a page", i)) continue;
                p.here = false; ++m_got;
                static const char* const read[] = { "'He had never trusted soup.' That is a good page.", "'Chapter nine, in which the uncle returns.'", "This one is only the word 'however', crossed out eleven times.", "'The rain had opinions.'" };
                if (i % 2) bark(YOU, read[i / 2], 3);
            }
            if (m_got == kPages) return go(Give);
            if (late()) {
                if (!engaged()) { bark(m_poet, "Go, then! Be literature!", 3); return end("undone"); }
                for (int i = 0; i < kPages; ++i) prop(m_page[i]).here = false;
                say(m_poet, "The wind has the rest. Give me what you have."); return go(Give);
            }
            return;
        }
        case Give:
            if (first()) { noLimit(); does(m_poet, A::Stand); }
            there(who(m_poet).pos, 1, "Bring Agnes Loew her pages");
            if (!press(m_poet, "give her the pages")) return;
            face(m_poet, YOU);
            if (m_got == kPages) {
                say(m_poet, "All of them? You have read them! I can see it on your face. You stopped at the uncle.");
                say(YOU, "Does he come back for the money?");
                say(m_poet, "He comes back for the soup. You will be in the front of it, in small letters. They will ask me who you are.");
                return end("all");
            }
            say(m_poet, "Some are missing. Do you know, I think it is better. It was too long. Everybody said that it was too long.");
            return end("some");
        }
    }
    void dropped() override { end(m_got ? "some" : "undone"); }
};

// They fell from the fourth floor in a sock. The man up there cannot come down.
class KeysFromWindow : public IncidentPlay {
    enum { Shouts, Has, Who, Done };
    int m_up = 0, m_keys = 0, m_a = 0, m_b = 0;
    void set() override {
        m_keys = put(T::KeyRing, spot(0, .1f, .3f), 1);
        prop(m_keys).scale = 1.8f;
        m_a = cast("Woman with a doctor's bag", Woman, spot(3.4f, .2f), m_at.yaw() + PI, A::Bags);
        m_b = cast("Smiling man", Man, spot(-3.0f, .4f), m_at.yaw(), A::Pockets);
        m_up = put(T::Blanket, m_at.p(0, m_at.toWall + .15f) + Vec3(0, 9.4f, 0), m_at.yaw());
    }
    void run() override {
        const Vec3 keys = prop(m_keys).pos;
        switch (stage()) {
        case Shouts:
            if (first() || (nearSpot(keys, 13) && every(9))) if (nearSpot(keys, 16)) say(STRANGER, clock() < 9 ? "You there! Down there! The keys! In front of your feet!" : "Fourth floor! I have a leg in plaster! The keys are for my nurse!");
            if (press(keys, 1.7f, "pick up the keys")) { pass(m_keys, YOU, H::Hand); return go(Has); }
            return;
        case Has:
            if (first()) {
                say(STRANGER, "Give them to my nurse! She is coming! A small angry person!");
                say(m_b, "That is me. I am the nurse. Small, angry. Give them here.");
                say(m_a, "I beg your pardon? I am the nurse.");
                face(m_a, YOU); face(m_b, YOU);
                walk(m_a, spot(1.2f, .1f), 1.6f); walk(m_b, spot(-1.2f, .1f), 1.6f);
                ask({ { "leg", "Which leg is it that is in plaster?" }, { "her", "Here, madam. You look angry enough." }, { "him", "Here you are, sir." }, { "up", "I will bring them up myself." } });
            }
            if (picked("leg")) return go(Who);
            if (picked("her")) { pass(m_keys, m_a, H::Hand); return go(Done); }
            if (picked("up")) { say(STRANGER, "Up here? With my kitchen in this state? No! Give them to the nurse!"); return go(Who); }
            if (picked("him")) {
                pass(m_keys, m_b, H::Hand); say(m_b, "Thank you, friend. Fourth floor, did he say? And he cannot run. Good."); say(m_a, "He is not a nurse! Look at his shoes!");
                walk(m_b, spot(.2f, m_at.toWall), 1.8f);
                return end("him");
            }
            return;
        case Who:
            if (first()) {
                say(m_b, "The... broken one.");
                say(m_a, "The left, below the knee, and he has been scratching it with my knitting needle.");
                say(STRANGER, "I have not!");
                ask({ { "her", "That is a nurse." }, { "him", "I believe the gentleman." } });
            }
            if (picked("her")) { pass(m_keys, m_a, H::Hand); return go(Done); }
            if (picked("him")) { pass(m_keys, m_b, H::Hand); say(m_a, "You believe the... I am going to fetch an officer, and then I am going to fetch your mother."); return end("him"); }
            return;
        case Done:
            if (first()) {
                leave(m_b, 2.2f); face(m_a, YOU);
                say(m_a, "Thank you. You are the first person in this street with a head on.");
                say(m_a, "He throws them in a sock, usually. Today he forgot the sock. He is a professor.");
                say(STRANGER, "I heard that! Tell him there is a dollar in it! Tell him five!");
            }
            if (!talking()) end("her");
            return;
        }
    }
    void dropped() override { if (prop(m_keys).on == YOU) { star(1); end("kept"); } else end("undone"); }
};
} // namespace

void incidentsFound(IncidentInfos& all) {
    using W = IncidentAfter;
    all.push_back({ "wallet", "Biscuit's picture", IncidentSpot::Pavement, incidentzone::any, 7, 23, incidentsky::any, 1.1f, false, false, 80, 240, IncidentSpot::Pavement, 0, "undone", "kept", {
        { "undone", "There was something brown on the pavement of {street}. I did not bend down." },
        { "kept", "Found a wallet on {street} and kept it. There was a dog in it.", 60, W::Rival, "Nils Aker", "You bought coffee with my library card in your hand. The girl at the counter remembered. I would like it back, please.", 60 },
        { "post", "Found a wallet on {street} and put it in a post box.", 0, W::Word, "Nils Aker", "The post brought it! With the money! I do not know who you are, so I have put up this notice everywhere, with five dollars for a coffee.", 5 },
        { "back", "Walked a wallet back to Nils Aker, all sixty dollars of it.", 20, W::Thanks, "Nils Aker", "Biscuit, this is the one! Look, he knows you. We bought you something. It is not a bone.", 15 },
        { "short", "Gave Nils Aker his wallet back, with forty of his sixty dollars.", 20, W::Rival, "Nils Aker", "It was sixty. I had written it down. I have thought about it for days, and I would like the twenty.", 20 } }, incidentMake<DroppedWallet> });
    all.push_back({ "ring", "Across the Danube", IncidentSpot::Pavement, incidentzone::any, 10, 21, incidentsky::dry, 1, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "city", {
        { "undone", "Two people knelt over a grating on {street}." },
        { "city", "A ring lay under a grating on {street}. The man with the key comes on Thursday." },
        { "sea", "Fished for a ring on {street}. It has gone to sea.", 0, W::Word, "Emil", "She says it does not matter about the ring. She has said yes to a brass one. You are invited to throw rice." },
        { "got", "Got Lotte's ring out of a grating on {street} with a hairpin.", 15, W::Thanks, "Lotte", "It is on the chain, look! Emil wanted you to have this. He pretends it was my idea.", 25 } }, incidentMake<RingInGrate> });
    all.push_back({ "pages", "Chapter nine", IncidentSpot::Pavement, incidentzone::any, 9, 20, incidentsky::dry, 1, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "undone", {
        { "undone", "A novel blew down {street}, page by page." },
        { "some", "Saved some of Agnes Loew's novel on {street}. She says that it is better now.", 5, W::Word, "Agnes Loew", "They have taken it! They praise how much I leave out. I have left your name in.", 20 },
        { "all", "Caught all the loose pages of Agnes Loew's novel on {street}. I know about the uncle.", 10, W::Word, "Agnes Loew", "It is being printed. You are on the first page, in small letters. The publisher's first cheque was larger than I am, and here is a corner of it.", 45 } }, incidentMake<Manuscript> });
    all.push_back({ "keys", "The fourth floor", IncidentSpot::Wall, incidentzone::homes, 9, 21, incidentsky::any, 1, false, false, 0, 0, IncidentSpot::Pavement, 0, "undone", "undone", {
        { "undone", "Somebody shouted about keys from a window on {street}." },
        { "her", "Gave the professor's keys to the right nurse on {street}.", 5, W::Thanks, "The nurse", "He walks! He walked into the door, but he walked. This is from both of us, and the knitting needle is confiscated.", 15 },
        { "him", "Gave a sick man's keys to the wrong nurse on {street}.", 0, W::Word, "The professor", "He took the radio and was polite about it. The real nurse threw a pan at him. The pan was mine too. I forgive you, by and by." },
        { "kept", "Walked off with a professor's keys. The whole of {street} heard what he called me.", 0, W::Rival, "The nurse", "There you are. I had to climb a fire ladder in my good shoes. The locksmith was twenty dollars.", 20 } }, incidentMake<KeysFromWindow> });
}

} // namespace pm
