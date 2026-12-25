// PsychePlaysSolo.cpp - plays for one: nobody asked, and somebody is watching.
//
// A beat that asks a trait asks it of whoever plays, so the same coin on the pavement ends
// in a pocket or in front of a shop door. The counts in the comments are the beats' places.
#include "PsychePlays.h"

namespace pm {
using D = PsyDo;
using H = PsyHand;
using K = PsyKind;
using T = PsyTrait;
using At = PsyAt;
using namespace psywho;
using namespace psyplay;

const std::vector<PsyPlay>& psyPlaysSolo() {
    static const std::vector<PsyPlay> s = {
    { "has forgotten something", any, 0, false, {
        act(D::Stop, 1.6f, At::Ahead),
        say("Keys. Where are my keys?", H::Hips, At::Low),
        ask(act(D::Stop, 2.4f, At::Back, "Did I lock it?"), T::Nervy, 0.5f, 5),
        go(At::Back, 1.0f, "I didn't lock it. I know I didn't."),
        end(say("I did lock it. I remember the click.", H::Facepalm, At::Ahead)),
        end(say("Other pocket. Every single time.", H::Shrug, At::Ahead)) } },
    { "has found a coin", any, 0, false, {
        act(D::Stop, 1.2f, At::Low),
        act(D::Look, 1.8f, At::Side),                                   // is anybody looking?
        ask(act(D::HelpUp, 2.2f, At::Low), T::Honest, 0.55f, 4),
        end(say("Did anybody drop this? Anybody?", H::Wave, At::Side)),
        end(say("Well, hello. You're coming with me.", H::None, At::Low)) } },
    { "stands on a banknote", bit(K::Miser, K::Thief, K::Hustler), 0, false, {
        act(D::Stop, 1.0f, At::Low),
        act(D::Stop, 2.6f, At::Up, "Lovely clouds today.", H::Hips),
        act(D::Stop, 2.0f, At::Side, "Nothing to see. Just standing.", H::Shrug),
        act(D::HelpUp, 2.0f, At::Low),
        ask(say("A twenty! No. A leaflet.", H::Facepalm, At::Low), T::Hot, 0.30f, 6),
        end(say("They print them like that on purpose! It's fraud!", H::Fist, At::Up)),
        end(say("Good paper, though. One can write on the back.", H::None, At::Low)) } },
    { "loses an argument with a telephone", any, 0, true, {
        act(D::Call, 3.4f, At::Side, "No, I said Tuesday. TUESDAY."),
        act(D::Call, 3.4f, At::Side, "I'm not shouting. This is my normal voice."),
        ask(act(D::Call, 3.0f, At::Side, "Hello? Hello?"), T::Hot, 0.38f, 4),
        end(say("Hung up on me! ME!", H::Fist, At::Low)),
        end(say("...it was Tuesday. Oh no. It was Wednesday.", H::Facepalm, At::Low)) } },
    { "gets good news", any, 0, true, {
        act(D::Call, 2.6f, At::Ahead, "Yes, speaking."),
        act(D::Call, 2.6f, At::Ahead, "I see. ...say that again?"),
        act(D::Stop, 1.6f, At::Up, "", H::HandsToMouth),
        ask(say("I got it. I GOT it!", H::Clap, At::Up), T::Sociable, 0.45f, 5),
        end(say("I got the job! Everybody! I got the job!", H::Wave, At::Side)),
        end(say("Well. Good. That's good, then.", H::Clap, At::Low)) } },
    { "practises a proposal", bit(K::Romantic, K::Shy, K::Dreamer, K::Charmer), 0, true, {
        say("Will you... no. Would you ever...", H::Shrug, At::Ahead),
        act(D::HelpUp, 2.6f, At::Low, "And then I go down on one knee."),
        say("Ow. The other knee.", H::None, At::Low),
        ask(say("And she says...", H::HandsToMouth, At::Up), T::Bold, 0.45f, 5),
        end(say("Yes! She says yes. Tonight, then.", H::Fist, At::Ahead)),
        end(say("She says who are you. Another week. I need another week.", H::Facepalm, At::Low)) } },
    { "writes a line", bit(K::Poet), 0, false, {
        act(D::Stop, 2.2f, At::Up, "", H::Chin),
        say("The taxis, yellow as... as...", H::Chin, At::Ahead),
        say("As mustard. No. As regret.", H::Shrug, At::Up),
        act(D::Stop, 2.0f, At::Low, "", H::Chin),
        end(say("As taxis. The taxis, yellow as taxis. That's it!", H::Clap, At::Ahead)) } },
    { "follows a clue", bit(K::Sleuth), 0, false, {
        act(D::HelpUp, 2.4f, At::Low, "A button. Bone, four holes."),
        say("Left-handed. In a hurry. Owns a cat.", H::Chin, At::Low),
        go(At::Ahead, 3.5f, "And went... that way."),
        act(D::HelpUp, 2.0f, At::Low),
        end(say("It's from my own coat.", H::Facepalm, At::Low)) } },
    { "sees a sign in it", bit(K::Superstitious), 0, false, {
        act(D::Stop, 1.4f, At::Low, "A crack. Right across.", H::HandsToMouth),
        go(At::Side, 4.6f),
        say("Three steps back. Turn round once.", H::Pray, At::Back),
        end(say("There. Whatever it was, it's somebody else's now.", H::Clap, At::Ahead)) } },
    { "takes his own pulse", bit(K::Hypochondriac), 0, true, {
        act(D::Stop, 3.6f, At::Low, "Seventy-one. Seventy-two...", H::Watch),
        say("It skipped. It definitely skipped.", H::HandsToMouth, At::Low),
        act(D::Call, 3.6f, At::Side, "Doctor? It's me. Yes. Again."),
        act(D::Call, 3.0f, At::Side, "...from walking? You're sure?"),
        end(say("From walking. That's what they said about my uncle.", H::Shrug, At::Low)) } },
    { "films the street", bit(K::Filmer, K::Peacock, K::StarGazer), 0, true, {
        act(D::Film, 3.2f, At::Up, "Hello, everybody! Look where I am!"),
        act(D::Film, 3.4f, At::Side, "This is the best corner. Trust me."),
        ask(act(D::Film, 2.6f, At::Ahead, "And if you look here..."), T::Vain, 0.80f, 5),
        say("How did I look? Let me see. No. Again.", H::Cap, At::Low),
        end(act(D::Film, 3.2f, At::Up, "Hello, everybody! Look where I am!")),
        end(say("It wasn't recording.", H::Facepalm, At::Low)) } },
    { "tidies a corner", bit(K::Tidy), 0, false, {
        say("Who does this? Who?", H::Hips, At::Low),
        act(D::HelpUp, 2.0f, At::Low), go(At::Side, 4.4f), act(D::HelpUp, 2.0f, At::Low),
        end(say("There. A street. It was under there all the time.", H::Clap, At::Back)) } },
    { "marches, for old times' sake", bit(K::OldSoldier), 0, true, {
        act(D::Stop, 1.6f, At::Ahead, "Company!", H::Hips),
        say("Stomach in. The other stomach, too.", H::Scold, At::Low),
        act(D::Stop, 2.2f, At::Up, "Sir.", H::Salute),
        end(say("As you were, everybody.", H::None, At::Side)) } },
    { "dances a little", bit(K::NightBird, K::Joker, K::Dreamer), 0, true, {
        act(D::Look, 2.4f, At::Side, "Dum, da-dum..."),
        act(D::Stop, 2.4f, At::Ahead, "And turn...", H::Clap),
        act(D::Stop, 2.0f, At::Side, "...and hands...", H::Stretch),
        ask(act(D::Stop, 1.4f, At::Back), T::Bold, 0.5f, 5),             // somebody saw
        end(say("Thank you, thank you. Same time tomorrow.", H::Wave, At::Back)),
        end(say("Cramp. I had a cramp.", H::Stretch, At::Low)) } },
    { "tries the pavement game", kids, 0, false, {
        act(D::Stop, 1.4f, At::Low, "The grey ones are lava."),
        go(At::Side, 4.6f), go(At::Ahead, 5.4f, "Safe! Safe..."),
        ask(act(D::Stop, 1.4f, At::Low), T::Honest, 0.5f, 5),
        end(say("I touched it. I'm dead. Again!", H::Facepalm, At::Low)),
        end(say("That one doesn't count. It's light grey.", H::Shrug, At::Low)) } },
    { "talks himself out of a cake", bit(K::Weary, K::Generous, K::Lonely, K::MotherHen, K::Healer), 0, true, {
        act(D::Stop, 2.6f, At::Side, "No. I said no. I promised.", H::Scold),
        act(D::Stop, 2.0f, At::Ahead, "Walk on. Just walk on."),
        ask(act(D::Stop, 2.2f, At::Side, "It's got cherries.", H::Chin), T::Stubborn, 0.5f, 4),
        end(say("No. I'm made of iron. Iron!", H::Fist, At::Ahead)),
        end(say("Cherries are fruit.", H::Shrug, At::Side)) } },
    { "gives a speech to nobody", bit(K::Preacher, K::Patriot, K::Philosopher), 0, true, {
        say("Citizens! Neighbours! You, with the bag!", H::Beckon, At::Ahead),
        say("When did you last look up?", H::Point, At::Up),
        say("Or at each other?", H::Shrug, At::Side),
        ask(act(D::Stop, 2.2f, At::Side), T::Patient, 0.5f, 5),
        end(say("Take your time. I'm here every day.", H::Calm, At::Side)),
        end(say("Fine. Be late. Be late and miserable!", H::Fist, At::Back)) } },
    { "counts his money", bit(K::Miser, K::Hustler), 0, true, {
        act(D::Stop, 2.8f, At::Low, "Eleven, twelve, twelve fifty..."),
        act(D::Look, 1.4f, At::Back),
        act(D::Stop, 2.4f, At::Low, "Twelve fifty. It was thirteen."),
        act(D::HelpUp, 2.0f, At::Low),
        end(say("The coffee. I bought a coffee. What was I thinking?", H::Facepalm, At::Up)) } },
    { "cannot find the way", bit(K::WideEyed, K::Dreamer, K::Shy, K::StarGazer), 0, false, {
        act(D::Stop, 2.4f, At::Side, "So that's north.", H::Point),
        act(D::Stop, 2.0f, At::Back, "Unless that's north.", H::Point),
        go(At::Ahead, 3.4f),
        act(D::Stop, 2.0f, At::Up, "I've seen that roof before.", H::Chin),
        end(say("I'm back where I was. It's a nice spot, though.", H::Shrug, At::Side)) } },
    { "hears that song", any, 0, true, {
        act(D::Look, 1.8f, At::Side),
        say("That song. What WAS that song?", H::Chin, At::Up),
        act(D::Stop, 2.6f, At::Low, "Da-dee, da-dum... no.", H::Chin),
        end(say("I'll have it at three in the morning. You'll see.", H::Shrug, At::Ahead)) } },
    { "has something in the shoe", any, 0, false, {
        act(D::Stop, 1.2f, At::Low, "Ow. Ow."),
        act(D::HelpUp, 2.6f, At::Low),
        end(say("That? That little thing? I thought it was a brick.", H::None, At::Low)) } },
    { "hides from somebody he owes", bit(K::Hustler, K::Coward, K::Thief, K::Charmer), 0, false, {
        act(D::Stop, 1.2f, At::Ahead, "Oh no. Not him."),
        act(D::Stop, 2.4f, At::Back, "", H::Cap),
        act(D::Look, 1.8f, At::Ahead),
        ask(act(D::Stop, 1.4f, At::Low), T::Nervy, 0.5f, 5),
        end(go(At::Back, 1.0f, "I was never here.")),
        end(say("Wrong man. Same hat, wrong man.", H::Shrug, At::Ahead)) } },
    { "rehearses a complaint", bit(K::Grump, K::Busybody, K::Sceptic, K::Patriot), 0, true, {
        say("Dear Sir. No. Sir. He's not dear.", H::Chin, At::Ahead),
        say("Your pavement, sir, is a disgrace.", H::Scold, At::Low),
        say("In my day it was flat. FLAT.", H::Fist, At::Low),
        end(say("Yours, disappointed. Yes. That'll do it.", H::Hips, At::Up)) } },
    { "checks on the pigeons", bit(K::AnimalLover, K::Lonely), 0, true, {
        act(D::HelpUp, 2.8f, At::Low, "Who's limping? Show me."),
        say("That's only mud. You're fine, madam.", H::Calm, At::Low),
        end(say("Look both ways! Oh, they never do.", H::Scold, At::Ahead)) } },
    { "wonders whether to turn back", bit(K::Rusher, K::Weary, K::Sceptic), 0, false, {
        act(D::Stop, 1.8f, At::Ahead, "", H::Watch),
        act(D::Stop, 1.8f, At::Back, "If I go back I'm late."),
        act(D::Stop, 1.8f, At::Ahead, "If I go on I'm wrong."),
        ask(act(D::Stop, 1.0f, At::Low), T::Stubborn, 0.5f, 5),
        end(act(D::Hurry, 4.0f, At::Ahead, "Late AND wrong. Onward.")),
        end(go(At::Back, 1.0f, "Back, then. Quickly.")) } },
    { "is proud of a new hat", bit(K::Peacock, K::Charmer), 0, false, {
        act(D::Stop, 2.4f, At::Side, "", H::Cap),
        say("From this side? Yes. From this side.", H::Hips, At::Side),
        act(D::Look, 1.8f, At::Back),
        end(say("They're looking. Don't look. They're looking.", H::Cap, At::Ahead)) } },
    { "says goodbye to a tree", bit(K::Dreamer, K::Poet, K::Philosopher), 0, true, {
        act(D::Stop, 2.4f, At::Up, "Older than all of us, that one."),
        say("What have you seen? No, don't tell me.", H::Chin, At::Up),
        end(say("See you tomorrow. You'll be here.", H::Wave, At::Up)) } },
    };
    return s;
}

} // namespace pm
