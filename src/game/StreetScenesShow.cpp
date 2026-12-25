// Those who do it to be looked at: artists, dancers, a statue, a lens, a choir.
#include "StreetScenesStage.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace streetscene {
namespace {
// A hat on the ground and what the player can do about it.
void hat(SceneStage& s, float x, float z, const char* thanks) {
    s.thing(SceneThing::CoinHat, x, 0, z);
    s.offer(0, "put a dollar in the hat", x, z, -1, 0, thanks, 1.7f);
    if (s.took(0) < 1.2f) s.thing(SceneThing::Note, x, .12f + .3f * (1 - saturate(s.took(0) * 2)), z);
}
}

void directPortrait(SceneStage& s) {
    // The sitter against the wall, the easel before him, those who look over a shoulder.
    const float done = s.cycle(150.0f);
    s.thing(SceneThing::Stool, 1.05f, 0, .65f);
    SceneCue sitter = s.man(0, 1.05f, .65f, -HALF_PI + .35f);
    sitter.act(FolkAct::Sit).seat(.46f);
    // The easel stands with its back to the sitter; the artist looks past it.
    s.thing(SceneThing::Easel, -.15f, 0, .95f, -HALF_PI + .25f);
    s.solid(-.15f, .95f, .28f, .30f, 1.6f);
    s.thing(SceneThing::Stool, -.88f, 0, .78f, 0, 0, 0, .95f);
    s.man(1, -.88f, .78f, HALF_PI).pose(ScenePose::Draw, .35f).seat(.44f).aim(-.24f, 1.20f, .92f);
    // It is there in strokes: the face grows on the sheet.
    const Quat board = Quat::rotY(-HALF_PI + .25f) * Quat::rotX(-.17f);
    Mat4 m = matFromQuatPos(board, Vec3(-.15f, 0, .95f) + rotate(Quat::rotY(-HALF_PI + .25f), Vec3(0, 1.22f, .062f)));
    const float grown = .35f + .65f * saturate(done * 1.2f);
    for (int c = 0; c < 3; ++c) { m.m[0][c] *= grown; m.m[1][c] *= grown; }
    s.thingAt(SceneThing::EaselFace, m);
    s.thing(SceneThing::EaselFace, -1.95f, .75f, .10f, 0, -.05f); s.thing(SceneThing::EaselFace, -1.55f, .75f, .10f, 0, -.05f);
    s.ring(2, 3, -.2f, .7f, 1.05f, -.95f, .30f, FolkAct::Gaze);
    s.say(1, { "Chin a little to the river.", "Don't smile. Now you've smiled.", "Five more minutes.", "The nose is always extra." }, 13.0f);
    s.say(2, { "The ears are perfect.", "Is that him?", "It's better than him." }, 12.0f, 1);
    s.offer(0, "have your portrait drawn, 15 dollars", -.45f, 1.70f, -15, 0, "Eleven strokes. It is you, and a little kinder.");
}

void directBreakers(SceneStage& s) {
    s.thing(SceneThing::Cardboard, 0, 0, .95f);
    s.thing(SceneThing::BoomBox, -2.35f, 0, .30f, .5f);
    // Each has ten seconds: steps, down, round, a freeze, and up.
    const float T = 12.0f, u = wrap01(s.t / T);
    const int who = (int)(s.t / T) % 3, move = s.dice(20u + (uint32_t)(s.t / T), 3);
    for (int i = 0; i < 3; ++i) {
        if (i != who) { const float x = -1.95f + 1.95f * (float)i, z = i == 1 ? .28f : .42f; s.man(i, x, z, SceneStage::face(x, z, 0, 1.0f)).act(FolkAct::Clap); continue; }
        SceneCue c = s.man(i, 0, .95f, 0);
        if (u < .32f) c.pose(ScenePose::TopRock);
        else if (u < .72f) c.pose(move == 2 ? ScenePose::HeadSpin : ScenePose::Windmill);
        else if (u < .88f) c.pose(ScenePose::Freeze);
        else c.pose(ScenePose::Cheer).aim(0, 1.7f, 3);
    }
    s.ring(3, 8, 0, .55f, 2.62f, -1.12f, 1.12f, FolkAct::Clap, .72f);
    // The bow is wider than the place is deep: the ends come in.
    for (int i = 3; i < 11; ++i) if (s.in(i)) { Vec3& p = s.who(i).to; p.x = clampf(p.x, -s.half + .3f, s.half - .3f); if (p.z > s.deep) p.z = s.deep; s.who(i).face = SceneStage::face(p.x, p.z, 0, .8f); }
    hat(s, 1.65f, 1.95f, "\"Respect.\" The next one goes twice as fast.");
    s.noise(CityVoiceKind::Buckets, -2.35f, .3f, .3f, .85f);
    s.noise(CityVoiceKind::Murmur, 0, 1.6f, 2.0f, u > .66f && u < .9f ? .5f : .2f);
    s.say(3 + (int)(s.t / T) % 5, { "Go! Go! Go!", "On his HEAD!", "How's he not sick?", "My back hurts watching." }, 6.0f);
}

void directStatue(SceneStage& s) {
    // For a coin he bows; for children he does it unasked, once, to see them jump.
    float& bow = s.w.value[0];
    if (s.took(0) < .2f || (bow <= 0 && s.cycle(23.0f) < .02f)) bow = .001f;
    if (bow > 0) { bow += s.dt / 4.5f; if (bow >= 1) bow = 0; }
    s.thing(SceneThing::Plinth, 0, 0, .55f);
    s.solid(0, .55f, .38f, .38f, .4f);
    s.man(0, 0, .55f, .15f).glued(.40f).pose(ScenePose::Statue, bow);
    s.ring(1, 4, 0, .5f, 1.12f, -1.0f, 1.05f, FolkAct::Photo);
    for (int i = 1; i < 5; ++i) if (s.in(i)) { if (i == 2) SceneCue(s.who(i)).scale(.68f); if (bow > .05f && bow < .5f && i % 2 == 0) { s.who(i).pose = ScenePose::Startle; s.who(i).aim = Vec3(0, 1.6f, .55f); } }
    hat(s, .72f, .95f, "He bows, so slowly that you wonder whether he did.");
    s.say(2, { "Is he real?", "He blinked! He blinked!", "I'm not scared." }, 10.0f);
}

void directMagician(SceneStage& s) {
    const float T = 14.0f, u = wrap01(s.t / T);
    s.thing(SceneThing::CardTable, .85f, 0, .60f);
    s.solid(.85f, .60f, .40f, .26f, .8f);
    for (int i = 0; i < 5; ++i) s.thing(SceneThing::Card, .65f + .09f * (float)i, .832f, .60f + .02f * (float)(i % 2), .2f * (float)i - .3f);
    // The one from the crowd stands beside him and has a coin, it turns out, in his ear.
    const float k = saturate((u - .15f) / .75f);
    s.man(1, .22f, 1.12f, -2.2f).act(u > .75f ? FolkAct::Clap : FolkAct::Stand);
    s.man(0, -.42f, .62f, .75f).pose(ScenePose::Trick, k).aim(.16f, 1.62f, 1.05f);
    if (k > .72f) s.thing(SceneThing::Confetti, -.2f, 1.75f - 1.6f * (k - .72f) * 3, .95f, s.t, 0, 0, .45f + .5f * (k - .72f) * 3);
    s.ring(2, 6, 0, .30f, 1.42f, -1.25f, .92f, FolkAct::Gaze, u > .78f ? .8f : .1f);
    hat(s, -1.25f, .55f, "The dollar is gone before it lands. He shows you both hands.");
    s.say(0, { "Nothing here. Nothing here.", "Sir, you should wash more often.", "Is this your card? It is now.", "Watch the other hand." }, 8.0f);
    s.say(3, { "It's up his sleeve.", "He has no sleeves!", "How?" }, 9.0f, 1);
}

void directBubbles(SceneStage& s) {
    const float T = 7.0f, u = wrap01(s.t / T);
    s.thing(SceneThing::Bucket, -1.15f, 0, .95f);
    s.man(0, -1.55f, .62f, HALF_PI - .4f).pose(ScenePose::Bubble, u);
    // Three of them in the air at once, wobbling down the wind until they burst.
    for (int i = 0; i < 3; ++i) {
        const float born = u - .55f + (float)i, a = born * T;
        if (a < 0 || a > 17) continue;
        const float grow = smoothstep01(a / 1.6f), life = 9.0f + 3.0f * unit(s.w.seed, (uint32_t)(s.t / T) - (uint32_t)i + 90u);
        if (a > life) { if (a < life + .25f) for (int q = 0; q < 5; ++q) s.puff(-.7f + .30f * life + .2f * std::sin(2.0f * (float)q), 1.6f + .10f * life, 1.0f + .2f * std::cos(2.0f * (float)q), Vec3(), .05f, .4f, true, (float)q * .2f); continue; }
        const float r = (.22f + .14f * unit(s.w.seed, (uint32_t)i)) * grow, wob = .08f * std::sin(a * 5) / (1 + a * .3f);
        Mat4 m = matFromQuatPos(Quat::rotY(a * .7f) * Quat::rotX(.3f * a), Vec3(-.7f + .30f * a, 1.55f + .10f * a + .12f * std::sin(a * .9f), 1.0f + .10f * std::sin(a)));
        for (int c = 0; c < 3; ++c) { m.m[0][c] *= r * (1 + wob); m.m[1][c] *= r * (1 - wob); m.m[2][c] *= r; }
        s.thingAt(SceneThing::Bubble, m);
    }
    // Children under them, jumping; parents who hold the coats.
    for (int i = 1; i < 5; ++i) {
        const float x = -.45f + .68f * (float)(i - 1) + .22f * std::sin(s.t * .5f + (float)i), z = i % 2 ? 1.35f : .75f, h = s.t * 2.3f + 1.7f * (float)i;
        const float jump = std::max(0.0f, std::sin(h)) * .22f;
        SceneCue c = s.man(i, std::floor(x / .3f + .5f) * .3f, z, -HALF_PI * .5f + .5f * (float)(i % 3));
        c.scale(.60f + .12f * unit(c.a.seed, 8));
        if (std::sin(h * .25f) > -.2f) c.pose(ScenePose::Skip, jump); else c.pose(ScenePose::Cheer).aim(0, 2, 1);
    }
    s.man(5, 2.10f, .45f, -1.1f).act(FolkAct::Bags); s.man(6, 2.15f, 1.20f, -1.5f).act(FolkAct::Photo);
    hat(s, -1.95f, 1.35f, "He makes one for you alone. It goes over the roofs.");
    s.noise(CityVoiceKind::Playground, .3f, 1, 1, .5f);
    s.say(2, { "Mine! That one's mine!", "Bigger! Make it bigger!", "It's got a rainbow in it!" }, 6.0f);
}

void directReporter(SceneStage& s) {
    // The same sentence until nobody waves behind it.
    const float T = 21.0f, u = wrap01(s.t / T);
    const bool on = u < .62f, asks = s.dice(2u + (uint32_t)(s.t / T / 3), 3) == 1;
    s.man(0, 0, .48f, 0).pose(ScenePose::HoldMic, asks && on && wrap01(u * 6) > .5f ? 1.0f : 0.0f).aim(.62f, 1.55f, .62f);
    s.man(1, .10f, 1.92f, PI).pose(ScenePose::FilmCamera).aim(0, 1.6f, .48f);
    s.man(2, -1.35f, 1.35f, HALF_PI + .55f).pose(ScenePose::BoomPole).aim(-.05f, 2.45f, .62f);
    s.man(3, 1.35f, 1.55f, -HALF_PI - .75f).pose(ScenePose::HoldLight).aim(0, 1.6f, .48f);
    s.thing(SceneThing::SoftLight, -1.75f, 0, .62f, 1.2f);
    s.solid(-1.75f, .62f, .30f, .30f, 2.2f);
    if (asks) s.man(4, .68f, .50f, -HALF_PI + .7f).act(FolkAct::Talk).pair(s.w.seed, 1);
    // And there is always one who waves.
    if (s.rnd(5) < .7f) s.man(5, -.85f, .30f, .1f).pose(on ? ScenePose::WaveHand : ScenePose::Laugh).aim(.1f, 1.6f, 2.0f);
    s.light(-1.5f, 2.1f, .8f, Vec3(1, .95f, .86f), 160, 9);
    if (on) s.say(0, { "...live from the avenue, where nobody knows anything yet.", "The mayor says no. The street says it louder.", "Behind me you can see... could you stop that?", "Back to you in the studio." }, 7.0f);
    else s.say(0, { "Again. There was a bus.", "Was that better?", "My ear is dead. Is my ear dead?" }, 7.0f, 3);
    s.say(5, { "Hi, Mum!", "Are we on? Is this on?" }, 8.0f, 1);
    s.offer(0, "tell the camera what you think", .75f, 1.15f, 0, 0, "They will cut it. But the lamp was warm.");
}

void directCouple(SceneStage& s) {
    // He bends, kneels, steps back; they turn, laugh, freeze.
    const float T = 8.0f, u = wrap01(s.t / T);
    const int shot = (int)(s.t / T) % 4;
    const Vec3 lens(.35f * (float)(shot - 1), 1.45f, 1.88f);
    if (shot == 3) { s.man(0, -.16f, .55f, HALF_PI).pose(ScenePose::Hug).pair(s.w.seed, 0); s.man(1, .16f, .55f, -HALF_PI).pose(ScenePose::Hug).pair(s.w.seed, 1); s.thing(SceneThing::Bouquet, .55f, .10f, .40f, 0, 1.3f); }
    else {
        s.man(0, -.24f, .55f, .12f).pose(ScenePose::ArmRound).aim(.26f, 1.38f, .52f);
        s.man(1, .24f, .55f, -.12f).pose(ScenePose::Bride, 0, SceneThing::Bouquet).aim(lens.x, lens.y, lens.z).scale(.95f);
    }
    if (shot == 3 || u < .72f) s.man(2, lens.x, lens.z, PI).pose(ScenePose::PhotoLow, shot == 1 ? 1.0f : .2f).aim(0, 1.45f, .5f); else s.man(2, lens.x, lens.z, PI).pose(ScenePose::WaveHand).aim(0, 1.4f, .5f);
    s.man(3, 1.45f, 1.35f, -2.2f).pose(ScenePose::HoldLight).aim(0, 1.4f, .5f);
    if (u > .30f && u < .33f) s.light(lens.x, 1.5f, lens.z - .2f, Vec3(1, 1, 1), 400, 9);
    if (shot == 3) s.thing(SceneThing::Confetti, 0, .3f + 2.0f * (1 - u), .6f, s.t * .4f, 0, 0, .8f);
    s.say(2, { "Look at each other. Not like that.", "One more. One more. One more.", "Chin down. Whose chin? His chin.", "Imagine you've just met." }, 8.0f);
    s.say(1, { "My feet.", "Is my hair up?", "Say something funny." }, 13.0f, 1);
    s.offer(0, "be photographed with them", -.95f, 1.15f, 0, 2, "\"A stranger, for luck!\" You are in their album for ever.");
}

void directJuggler(SceneStage& s) {
    // Three, four, five; then one falls, which is part of it.
    const float u = s.cycle(48.0f);
    const float balls = u < .3f ? 3.0f : u < .6f ? 4.0f : u < .9f ? 5.0f : 3.0f;
    if (u > .93f) s.man(0, 0, .75f, 0).pose(ScenePose::Reach, 0, SceneThing::JuggleBall).aim(.3f, .05f, 1.2f);
    else if (u > .90f) s.man(0, 0, .75f, 0).pose(ScenePose::Laugh).aim(0, 1.6f, 2);
    else s.man(0, 0, .75f, 0).pose(ScenePose::Juggle, balls);
    s.ring(1, 7, 0, .15f, 1.95f, -1.10f, 1.10f, FolkAct::Gaze, u > .55f && u < .62f ? .9f : .15f);
    for (int i = 1; i < 8; ++i) if (s.in(i)) s.who(i).to.z = std::min(s.who(i).to.z, s.deep);
    hat(s, -1.05f, .60f, "\"Another dollar, another ball!\" There are five as it is.");
    s.say(0, { "Four! Any fool can do three.", "Don't clap yet. Now clap.", "This is the hard one.", "Meant to do that." }, 9.0f);
    s.say(3, { "Six! Do six!", "Throw him your keys." }, 14.0f, 1);
}

void directCarols(SceneStage& s) {
    for (int i = 0; i < 5; ++i) { const float x = -1.1f + .55f * (float)i, z = i % 2 ? .42f : .68f; s.man(i, x, z, SceneStage::face(x, z, 0, 3.0f)).pose(ScenePose::Sing).scale(i == 2 ? .72f : .94f + .03f * (float)i); }
    s.thing(SceneThing::Lantern, 1.75f, 1.30f, .55f); s.span(SceneThing::Cable, Vec3(1.75f, 0, .55f), Vec3(1.75f, 1.42f, .55f), .02f);
    s.light(1.75f, 1.2f, .6f, Vec3(1, .66f, .28f), 30, 6);
    s.ring(5, 4, 0, -.6f, 2.05f, -.75f, .85f, FolkAct::Gaze, .2f);
    s.noise(CityVoiceKind::Organ, 0, 1.5f, .6f, .45f, 2);
    s.say(1, { "Snow on the river, snow on the stone...", "...and every window a small gold star...", "...sing, you bells of the harbor, sing..." }, 7.0f);
    s.say(6, { "I don't know the words.", "Nobody knows the third verse." }, 17.0f, 1);
    hat(s, -1.75f, .95f, "The whole row nods to you without missing a note.");
}
}
} // namespace pm
