// Words between strangers and friends, those who stand outside a door, and what rain and
// heat make people do.
#include "StreetScenesStage.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace streetscene {
void directTourists(SceneStage& s) {
    // They have the map; he has lived here all his life and is wrong by two streets.
    const float u = s.cycle(26.0f);
    const bool turn = u > .82f;                                 // upside down, perhaps?
    s.man(0, -.32f, .62f, .25f).pose(ScenePose::MapOpen, turn ? 1.0f : 0.0f);
    s.man(1, .28f, .55f, -.15f).act(u < .4f ? FolkAct::Gaze : FolkAct::Photo);
    const float point = u > .35f && u < .8f ? 1.0f : 0.0f;
    if (point > 0) s.man(2, .12f, 1.22f, PI + (u < .55f ? .5f : -.6f)).pose(ScenePose::Point).aim(u < .55f ? 6.0f : -7.0f, 1.4f, 1.5f);
    else s.man(2, .12f, 1.22f, PI).act(FolkAct::Talk).pair(s.w.seed, 1);
    if (s.in(0)) { const Vec3 p = s.at(0); s.thing(SceneThing::Suitcase, p.x - .62f, 0, p.z - .15f, .3f); }
    s.say(0, { "Excuse me. Where is the river?", "So this is north?", "We walked past it twice.", turn ? "Other way up, dear." : "And on foot?" }, 7.0f);
    s.say(2, { "Two blocks and a half. Three.", "You see that water tower? Not that one.", "Take the train. Not that train.", "I've lived here forty years." }, 6.0f, 1);
    if (!point) s.offer(0, "show them the way", .75f, 1.30f, 0, 0, "They thanked you in two languages and went the other way.");
}

void directPreacher(SceneStage& s) {
    s.thing(SceneThing::PreachBox, 0, 0, .52f);
    s.solid(0, .52f, .27f, .21f, .33f);
    s.thing(SceneThing::PreachSign, -.85f, 0, .38f, .15f);
    s.man(0, 0, .52f, 0).glued(.335f).pose(ScenePose::Preach);
    s.ring(1, 4, 0, .35f, 1.36f, -.85f, .85f, FolkAct::Gaze);
    s.man(5, .95f, .55f, .5f).pose(ScenePose::Offering, 0, SceneThing::FoldedPaper);
    s.noise(CityVoiceKind::MarketCall, 0, 2.0f, .5f, .30f, 2);
    s.say(0, { "The hour is late, brothers and sisters!", "You there! With the sandwich!", "I too was in finance!", "Be kind! It costs you nothing!", "The river was here before you!" }, 6.0f);
    s.say(2, { "He was at the station yesterday.", "He's not wrong, you know.", "Amen to the sandwich." }, 14.0f, 1);
    s.offer(0, "listen for a while", 1.35f, 1.20f, 0, 3, "Something in it was true. You cannot say which part.");
}

void directPetition(SceneStage& s) {
    s.thing(SceneThing::PetitionStand, -.35f, 0, .45f);
    s.solid(-.35f, .45f, .45f, .27f, .8f);
    s.man(0, -1.10f, .52f, .4f).act(s.cycle(18.0f, 5) < .6f ? FolkAct::Stand : FolkAct::Cup);
    for (int k = 0; k < 2; ++k) {
        const int i = 1 + k, guest = 3 + k;
        const float x = k ? 1.35f : .55f, z = k ? .75f : 1.25f;
        // Whoever stops signs, is thanked too long, and goes.
        const bool here = guest >= (int)s.w.cast.size() ? true : s.in(guest);
        if (!here && s.cycle(13.0f, 9u + (uint32_t)k) < .05f) s.enter(guest);
        const bool signs = s.there(guest);
        SceneCue c = s.man(i, x, z, signs || here ? .15f : 1.1f * std::sin(s.t * .35f + (float)k));
        c.pose(signs ? ScenePose::Board : s.cycle(5.0f, 20u + (uint32_t)k) < .4f ? ScenePose::WaveHand : ScenePose::Board, 0).aim(x + 1, 1.5f, z + 2);
        if (guest < (int)s.w.cast.size() ? s.in(guest) : true) {
            const float gx = x + .12f, gz = std::min(z + .72f, s.deep);
            const float gxx = gz - z < .5f ? x + .62f : gx, f = SceneStage::face(gxx, gz, x, z);
            SceneCue g = s.man(guest, gxx, gz, f);
            g.pose(ScenePose::Sign).aim(lerpf(x, gxx, .45f), 1.22f, lerpf(z, gz, .45f));
            s.man(i, x, z, wrapPi(f + PI)).pose(ScenePose::Board);
            if (g.there()) g.a.clock += s.dt;
            if (g.a.clock > 12 + 8 * unit(g.a.seed, 2) && s.in(guest)) s.leave(guest);
        }
    }
    s.say(1, { "One minute for the library?", "Do you read? Sign here.", "They want to close it by June!", "Have a nice day anyway!" }, 6.0f);
    s.say(2, { "Four hundred names already!", "Not a donation, just a name.", "Sir? Sir. Sir!" }, 8.0f, 1);
    s.offer(0, "sign for the library", -.35f, 1.10f, 0, 0, "You are number four hundred and twelve.");
}

void directQuarrel(SceneStage& s) {
    // All of it out loud; then one goes three steps, comes back, and it is over.
    const float T = 70.0f, u = s.cycle(T);
    const Vec3 b(.42f, 0, .75f);
    float ax = -.42f;
    if (u > .62f && u < .80f) ax = -1.35f;
    if (u > .85f) {
        s.man(0, -.17f, .75f, HALF_PI).pose(ScenePose::Hug).pair(s.w.seed, 0);
        s.man(1, .17f, .75f, -HALF_PI).pose(ScenePose::Hug).pair(s.w.seed, 1);
    } else {
        s.man(0, ax, .75f, ax < -1 ? -HALF_PI : HALF_PI).pose(ax < -1 ? ScenePose::Sulk : ScenePose::Quarrel).aim(b.x, 1.6f, b.z).pair(s.w.seed, 0);
        s.man(1, b.x, b.z, -HALF_PI).pose(ax < -1 ? ScenePose::Offering : ScenePose::Quarrel).aim(ax, 1.6f, .75f).pair(s.w.seed, 1);
        if (u > .55f && u < .62f) s.man(1, b.x, b.z, HALF_PI * .8f).pose(ScenePose::Sulk).pair(s.w.seed, 1);
    }
    if (s.rnd(2) < .6f) s.man(2, 1.40f, .42f, -.8f).act(u < .6f ? FolkAct::Phone : FolkAct::Gaze);
    if (u < .62f) { s.say(0, { "Your mother called it a palace!", "Who throws away a lamp?", "Tuesday! You said Tuesday!", "I'm not shouting!" }, 5.0f); s.say(1, { "You weren't listening!", "It was MY lamp!", "Now everybody knows!", "Fine. Fine!" }, 5.0f, 1); }
    else if (u > .85f) s.say(1, { "We'll buy another lamp.", "Your nose is cold." }, 6.0f, 2);
    s.noise(CityVoiceKind::Murmur, 0, 1.6f, .75f, u < .62f ? .45f : 0.0f);
}

void directSmokers(SceneStage& s) {
    const int n = 2 + s.dice(1, 3);
    static const Vec3 at[4] = { { 1.05f, .45f, .35f }, { 1.45f, .92f, -1.9f }, { -1.10f, .42f, .20f }, { -1.45f, .85f, 1.6f } };
    for (int i = 0; i < n; ++i) {
        if (i < (int)s.w.cast.size() && !s.in(i)) { if (!(s.cycle(16.0f, 3u + (uint32_t)i) < .05f && s.enter(i))) continue; }
        SceneCue c = s.man(i, at[i].x, at[i].y, at[i].z);
        c.pose(ScenePose::Smoke);
        if (!s.in(i)) continue;
        c.a.clock += s.dt;
        // The smoke leaves with the breath, once every draw.
        if (c.there() && !s.warming) {
            const float a = wrap01(((float)std::fmod(s.feed.seconds, 7200.0) + 10.0f * unit(c.a.seed, 77)) / 7.5f + unit(c.a.seed + 71, 13));
            if (a > .24f && a < .52f) { const Vec3 p = s.at(i); const float k = (a - .24f) / .28f, f = at[i].z; s.puff(p.x + std::sin(f) * (.2f + .5f * k), 1.60f * c.a.scale + .35f * k, p.z + std::cos(f) * (.2f + .5f * k), Vec3(0, .2f, 0), .12f + .30f * k, .20f * (1 - k), false, unit(c.a.seed, 2)); }
        }
        if (c.a.clock > 60 + 80 * unit(c.a.seed, 4)) s.leave(i);
    }
    s.say(0, { "Did you see the email?", "Five more minutes.", "I'm stopping on Monday.", "He's in till seven, they say." }, 12.0f);
    s.say(1, { "Which one?", "You said that last Monday.", "Don't look up. He's at the window." }, 14.0f, 1);
}

void directOldFriends(SceneStage& s) {
    // A look, another look, a shout; the hand, then never mind the hand; then all of eleven years.
    const float t = std::fmod(s.t, 75.0f);
    // One of them got off a bicycle for this.
    s.thing(SceneThing::Bicycle, .75f, 0, .24f, HALF_PI, 0, .10f);
    s.solid(.75f, .24f, .85f, .14f, .9f);
    if (t < 4) { s.man(0, -.80f, .75f, HALF_PI).pose(ScenePose::WaveHand).aim(.8f, 1.6f, .75f); s.man(1, .80f, .75f, -HALF_PI).pose(ScenePose::Startle).aim(-.8f, 1.6f, .75f); }
    else if (t < 9) for (int i = 0; i < 2; ++i) s.man(i, i ? .44f : -.44f, .75f, i ? -HALF_PI : HALF_PI).pose(ScenePose::Handshake).aim(0, 1.1f, .75f).pair(s.w.seed, i);
    else if (t < 15) for (int i = 0; i < 2; ++i) s.man(i, i ? .17f : -.17f, .75f, i ? -HALF_PI : HALF_PI).pose(ScenePose::Hug).pair(s.w.seed, i);
    else if (s.cycle(12.0f, 2) < .25f) for (int i = 0; i < 2; ++i) s.man(i, i ? .46f : -.46f, .75f, i ? -HALF_PI : HALF_PI).pose(ScenePose::Laugh).aim(i ? -.46f : .46f, 1.6f, .75f);
    else s.talkers(0, 1, 0, .75f, HALF_PI);
    s.say(0, { "It can't be.", "You haven't changed. That's a lie.", "Do you still have the boat?", "And your brother?" }, 8.0f);
    s.say(1, { "Eleven years!", "Twins. Both of them loud.", "He sank it. Twice.", "You owe me six dollars." }, 8.0f, 1);
}

void directLostKeys(SceneStage& s) {
    s.thing(SceneThing::GrateHole, 0, 0, .55f);
    s.man(0, 0, 1.02f, PI).pose(ScenePose::Fish).aim(0, 0, .55f);
    const float u = s.cycle(33.0f);
    // The light from a telephone, and advice.
    s.man(1, .85f, .62f, -HALF_PI + .1f).act(FolkAct::Phone);
    if (s.rnd(1) < .7f) s.man(2, -.90f, .72f, HALF_PI - .1f).act(u < .5f ? FolkAct::ArmsFolded : FolkAct::Gaze);
    s.light(.3f, .7f, .6f, Vec3(.9f, .95f, 1), 6, 2.5f);
    s.say(0, { "I can see them. I can see them.", "Nearly. Nearly! No.", "Has anybody got more gum?", "The blue one's the flat." }, 8.0f);
    s.say(1, { "Left a bit.", "My uncle uses a magnet.", "Is that a rat?" }, 10.0f, 1);
    s.offer(0, "try your luck with the string", .45f, 1.35f, 5, 0, "Third try. \"I could kiss you. Here, take five, please.\"");
}

void directProposal(SceneStage& s) {
    // Everybody has seen it but her. Then she has.
    const float t = std::fmod(s.t, 90.0f);
    if (t < 14) { s.talkers(0, 1, 0, .62f, HALF_PI); }
    else if (t < 34) {
        s.man(0, -.42f, .62f, HALF_PI).pose(ScenePose::KneelRing).aim(.42f, 1.6f, .62f);
        s.man(1, .46f, .62f, -HALF_PI).pose(ScenePose::Startle).aim(-.42f, 1.1f, .62f);
    } else if (t < 60) for (int i = 0; i < 2; ++i) s.man(i, i ? .17f : -.17f, .62f, i ? -HALF_PI : HALF_PI).pose(ScenePose::Hug).pair(s.w.seed, i);
    else { s.man(0, -.24f, .62f, .15f).pose(ScenePose::ArmRound).aim(.24f, 1.36f, .60f); s.man(1, .24f, .62f, -.15f).act(FolkAct::Gaze); }
    s.ring(2, 5, 0, .30f, 1.52f, -1.05f, 1.05f, t > 14 && t < 34 ? FolkAct::Photo : FolkAct::Gaze, t > 34 && t < 58 ? .85f : 0.0f);
    if (t > 35 && t < 48) for (int k = 0; k < 2; ++k) s.thing(SceneThing::Confetti, .3f * (float)k - .15f, 2.4f - .19f * (t - 35) - .3f * (float)k, .75f, s.t * .5f + (float)k, 0, 0, .9f);
    if (t > 14 && t < 34) s.say(0, { "I had a speech. I've forgotten the speech.", "Will you?" }, 7.0f);
    if (t > 28 && t < 50) s.say(1, { "Yes! Get up, yes!", "Your knee! It's wet!" }, 8.0f, 1);
    s.say(3, { "Say yes!", "Oh, I can't look.", "I cried at mine as well." }, 11.0f, 2);
    s.noise(CityVoiceKind::Murmur, 0, 1.6f, 1.4f, t > 34 && t < 52 ? .55f : .12f);
}

void directBellRinger(SceneStage& s) {
    s.thing(SceneThing::Kettle, .45f, 0, .45f);
    s.solid(.45f, .45f, .30f, .28f, 1.6f);
    const float ring_ = s.cycle(6.0f);
    s.man(0, -.35f, .50f, .1f).pose(ring_ < .7f ? ScenePose::Bell : ScenePose::Stamp);
    for (int i = 1; i < 3; ++i) {
        if (i < (int)s.w.cast.size() && !s.in(i)) { if (!(s.cycle(14.0f, 2u + (uint32_t)i) < .05f && s.enter(i))) continue; }
        SceneCue c = s.man(i, i == 1 ? .45f : -1.20f, i == 1 ? 1.08f : .75f, i == 1 ? PI : 1.2f);
        if (i == 1) c.pose(ScenePose::Pick, 0, SceneThing::Note).aim(.45f, 1.0f, .52f); else c.act(FolkAct::Phone);
        if (c.there()) c.a.clock += s.dt;
        if (c.a.clock > (i == 1 ? 6.0f : 50.0f) && s.in(i)) s.leave(i);
    }
    s.noise(CityVoiceKind::HourBell, -.3f, 1.2f, .8f, ring_ < .7f ? .30f : 0.0f, 3);
    s.say(0, { "For a warm winter! Thank you, miss.", "God bless. Mind the ice.", "Every cent stays in the ward." }, 9.0f);
    s.offer(0, "give 2 dollars for a warm winter", .15f, 1.25f, -2, 0, "The bell rings a little harder.");
}

void directClubQueue(SceneStage& s) {
    // A sign, a door, a man as wide as it. The line does not move, and then one goes in.
    s.thing(SceneThing::ClubSign, -1.9f, 2.95f, .02f);
    s.door(-1.9f, .15f);
    s.light(-1.9f, 2.5f, .7f, Vec3(.30f, .50f, 1.0f), 90, 8);
    s.light(-.9f, 2.5f, .7f, Vec3(1, .25f, .55f), 45, 6);
    static const float posts[4] = { -.75f, .65f, 2.05f, 3.35f };
    for (int i = 0; i < 4; ++i) { s.thing(SceneThing::RopePost, posts[i], 0, 1.22f); if (i) s.span(SceneThing::VelvetRope, Vec3(posts[i - 1], .90f, 1.22f), Vec3(posts[i], .90f, 1.22f), 1.0f); }
    s.solid(1.30f, 1.22f, 2.05f, .05f, .9f);
    const int in = s.queue(1, 8, -.55f, .62f, .52f, 0, 13.0f, -HALF_PI);
    const bool lets = in >= 0;
    if (lets) { SceneActor& a = s.who(in); if (unit(a.seed, 70) < .3f) s.leave(in, 1).hurry(1.6f); else { a.step = 2; a.clock = 0; } }
    for (int i = 1; i < 9; ++i) if (s.in(i) && s.who(i).step == 2) {                // past him and through the door
        s.man(i, -1.9f, .42f, PI).act(FolkAct::Stand);
        s.who(i).clock += s.dt;
        if (s.who(i).clock > 1.0f && lengthXZ(s.at(i) - Vec3(-1.9f, 0, .42f)) < .40f) { SceneActor& a = s.who(i); a.here = false; a.step = 0; a.clock = 0; }
    }
    s.man(0, -1.12f, 1.05f, HALF_PI - .4f).act(s.cycle(9.0f) < .7f ? FolkAct::ArmsFolded : FolkAct::OnHips).scale(1.09f);
    s.man(9, -2.85f, .75f, .9f).pose(ScenePose::Smoke);
    s.noise(CityVoiceKind::Buckets, -1.9f, 1.2f, .1f, .38f, 1);
    s.noise(CityVoiceKind::Murmur, 1.5f, 1.6f, .6f, .35f);
    s.say(0, { "Not in those shoes.", "One out, one in.", "Everybody's on the list.", "Back of the line, chief." }, 8.0f);
    s.say(2, { "I know the owner.", "We were here before them!", "My feet are ice.", "Is it even good in there?" }, 9.0f, 1);
    s.offer(0, "slip the bouncer 20 dollars", -1.25f, 1.60f, -20, 0, "\"Never seen you before in my life. In you go. Later.\"");
}

void directNightSingers(SceneStage& s) {
    // Three abreast, four steps and a verse. None of them lives here.
    const float run = s.half - 1.1f, T = 13.0f, n = std::floor(s.t / T), u = s.t / T - n;
    const float x0 = run * std::sin(2.4f * n), x1 = run * std::sin(2.4f * (n + 1)), x = lerpf(x0, x1, smoothstep01(u / .5f)), weave = .10f * std::sin(s.t * 1.1f);
    for (int i = 0; i < 3; ++i) s.man(i, x + .50f * (float)(i - 1), .80f + weave * (float)(i == 1 ? 1 : -1) * .5f, .15f * std::sin(s.t * .7f)).pose(ScenePose::ArmInArm).pair(s.w.seed, i).strafe().hurry(.8f);
    s.noise(CityVoiceKind::MarketCall, x, 1.6f, .8f, .28f, 3);
    s.say(1, { "And the ferry went dooown...", "...with my heaaart aboard...", "...and the captain was druuunk too...", "Second verse! There's no second verse!" }, 6.0f);
    s.say(0, { "Shhh. People live here.", "I love you, man. And you. Who are you?", "Where did we leave Dave?" }, 8.0f, 1);
    s.offer(0, "sing one verse with them", x, 1.40f, 0, 2, "You did not know the words either.");
}

void directAwningHuddle(SceneStage& s) {
    s.thing(SceneThing::Awning, 0, 0, .0f);
    const int n = 5 + s.dice(1, 2);
    static const FolkAct acts[5] = { FolkAct::Wait, FolkAct::Phone, FolkAct::ArmsFolded, FolkAct::Bags, FolkAct::Gaze };
    for (int i = 0; i < n; ++i) {
        if (i < (int)s.w.cast.size() && !s.in(i)) { if (!(s.cycle(12.0f, 3u + (uint32_t)i) < .05f && s.enter(i))) continue; s.who(i).hurry = 3.0f; }
        const float x = -1.75f + 3.5f * (float)i / (float)(n - 1), z = i % 2 ? .42f : .85f;
        SceneCue c = s.man(i, x, z, .35f * both(s.w.seed, (uint32_t)i));
        c.hurry(3.0f);
        if (c.a.settle <= 0) c.pose(ScenePose::Shelter, 0, i % 3 == 0 ? SceneThing::FoldedPaper : SceneThing::Count); else c.act(acts[mix(c.a.seed, 3) % 5u]);
        if (!s.in(i)) continue;
        c.a.clock += s.dt;
        // One after another they have had enough of it, and run for it.
        if (c.a.clock > 45 + 110 * unit(c.a.seed, 5)) s.leave(i).pose(ScenePose::Shelter).hurry(3.2f);
    }
    for (int i = 0; i < 7; ++i) { const float k = s.cycle(.9f, 60u + (uint32_t)i); s.puff(-2.1f + .7f * (float)i, 2.35f * (1 - k * k), 1.55f, Vec3(0, -3, 0), .035f, .5f, true, k); }
    s.noise(CityVoiceKind::Murmur, 0, 1.6f, .7f, .20f);
    s.say(1, { "It's only a shower.", "They said sunshine. Sunshine!", "I'll give it two more minutes.", "After you." }, 9.0f);
    s.say(3, { "It's been a shower since Monday.", "Is there room for one more?", "My shoes are paper." }, 12.0f, 1);
}

void directBlownUmbrella(SceneStage& s) {
    // A fight in three rounds. The umbrella always wins.
    const float T = 24.0f, u = s.cycle(T);
    const float x = .35f * std::sin(s.t * .5f);
    SceneCue c = s.man(0, u < .7f ? std::floor(x / .3f + .5f) * .3f : 0, .75f, .5f * std::sin(s.t * .33f));
    if (u < .30f) c.pose(ScenePose::UmbrellaUp, 0, SceneThing::UmbrellaC);
    else if (u < .70f) c.pose(ScenePose::UmbrellaUp, 0, SceneThing::UmbrellaBroken).strafe();
    else { c.pose(ScenePose::Shelter); s.thing(SceneThing::UmbrellaBroken, .95f, .30f, .55f, s.rnd(1) * 6, 1.9f); }
    if (s.rnd(2) < .7f) s.man(1, -1.10f, .50f, .9f).pose(ScenePose::UmbrellaUp, 0, s.rnd(3) < .5f ? SceneThing::UmbrellaA : SceneThing::UmbrellaB);
    s.say(0, { "Not again!", "Close! CLOSE!", "Six dollars! Six!", "Fine. I'll be wet, then." }, 6.0f);
    s.say(1, { "You have to hold it into the wind.", "I'd let go of it." }, 13.0f, 1);
}

void directHydrantOpen(SceneStage& s) {
    // Somebody had a wrench. The street has a fountain until the firemen come.
    s.thing(SceneThing::Hydrant, -2.55f, 0, .50f, HALF_PI);
    s.solid(-2.55f, .50f, .16f, .16f, .7f);
    // Two copies of the fan, a little apart and out of step, so that the water runs.
    for (int k = 0; k < 2; ++k) { const float a = wrap01(s.t * 2.4f + .5f * (float)k); s.thing(SceneThing::Spray, -2.40f + .18f * a, .02f, .62f, HALF_PI + .06f * (float)(2 * k - 1), 0, 0, .82f + .16f * a); }
    for (int i = 0; i < 9; ++i) { const float k = wrap01(s.t * 1.4f + .111f * (float)i); s.puff(-2.3f + 3.3f * k, .45f + 1.1f * k * (1 - k) * 2, .65f + .5f * (k * std::sin(2.2f * (float)i)), Vec3(2, 0, 0), .22f + .35f * k, .28f * (1 - k), true, k); }
    s.thing(SceneThing::Puddle, .2f, 0, .85f, .1f, 0, 0, 1.25f);
    for (int i = 0; i < 6; ++i) {
        const float n = std::floor(s.t / 4.0f + .3f * (float)i), h = unit(mix(s.w.seed, (uint32_t)i), (uint32_t)n), jump = std::max(0.0f, std::sin(s.t * 5.0f + 1.3f * (float)i));
        // Through it, out of it, back into it.
        const float x = -1.3f + 1.2f * ((float)(i % 3) + .8f * h), z = (i < 3 ? .48f : 1.18f) + .25f * h;
        SceneCue c = s.man(i, x, z, TWO_PI * h);
        c.scale(.58f + .18f * unit(s.w.seed, (uint32_t)i)).hurry(2.7f);
        if (h < .45f) c.pose(ScenePose::Cheer).aim(-2, 1, .6f); else if (h < .75f) c.pose(ScenePose::Skip, .20f * jump); else c.pose(ScenePose::Laugh).aim(0, 1, .8f);
    }
    s.man(6, 2.95f, .55f, -1.4f).act(FolkAct::OnHips); s.man(7, 3.05f, 1.35f, -1.7f).act(FolkAct::Bags);
    s.noise(CityVoiceKind::Vent, -2.2f, .5f, .6f, .8f, 1);
    s.noise(CityVoiceKind::Playground, 0, 1, .9f, .8f);
    s.say(2, { "It's FREEZING!", "Get him! Get him!", "Again! Through the middle!" }, 5.0f);
    s.say(6, { "Shoes! Not in your shoes!", "They'll be here with the wrench by five.", "Let them. It's ninety-four degrees." }, 10.0f, 1);
    s.offer(0, "stand in the water", .4f, 1.70f, 0, 5, "Cold as the reservoir. The children cheer.");
}

void directPuddleJump(SceneStage& s) {
    // Not in those boots. Oh, go on, then. And then both of them.
    s.thing(SceneThing::Puddle, 0, 0, .72f);
    const float u = s.cycle(40.0f), h = s.t * 3.6f, jump = .22f * std::max(0.0f, std::sin(h));
    const bool both_ = u > .72f;
    s.man(0, -.10f, .72f, .6f * std::sin(s.t * .4f)).pose(ScenePose::Skip, jump).scale(.60f);
    if (both_) s.man(1, .52f, .78f, -.6f).pose(ScenePose::Skip, .16f * std::max(0.0f, std::sin(h + 1.5f)));
    else s.man(1, 1.10f, .75f, -HALF_PI).pose(ScenePose::UmbrellaUp, 0, SceneThing::UmbrellaA);
    const float land = wrap01(h / TWO_PI - .5f);
    if (land < .35f) for (int i = 0; i < 6; ++i) { const float a = 1.05f * (float)i, k = land / .35f; s.puff(-.1f + .55f * k * std::sin(a), .05f + .9f * k * (1 - k), .72f + .4f * k * std::cos(a), Vec3(0, 1, 0), .07f, .55f * (1 - k), true, k); }
    s.noise(CityVoiceKind::Clatter, 0, .1f, .7f, land < .08f ? .25f : 0.0f, 4);
    s.say(0, { "Watch! WATCH!", "Bigger one! There's a bigger one!", "You do it!" }, 7.0f);
    s.say(1, { "Those are your school shoes.", "One more. That was one more.", "Your father washes those." }, 9.0f, 1);
}
}
} // namespace pm
