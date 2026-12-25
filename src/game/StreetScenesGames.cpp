// Games that need no field: boards on tables, a rope, chalk, a ball against a wall, and
// three cards that nobody has ever won at.
#include "StreetScenesStage.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace streetscene {
void directChess(SceneStage& s) {
    // Two tables; at each a move every few seconds, a clock hit after it.
    const int tables = s.half > 2.4f && s.rnd(1) < .8f ? 2 : 1;
    for (int k = 0; k < tables; ++k) {
        const float cx = tables > 1 ? (k ? 1.15f : -1.25f) : 0.0f, z = .62f, T = 6.5f + 3.0f * s.rnd(5u + (uint32_t)k), u = wrap01(s.t / T);
        const int turn = (int)(s.t / T) % 2;
        s.thing(SceneThing::ChessTable, cx, 0, z);
        s.solid(cx, z, .36f, .36f, .75f);
        s.thing(SceneThing::ChessClock, cx, .74f, z + .31f);
        for (int i = 0; i < 2; ++i) {
            const float e = i ? 1.0f : -1.0f;
            s.thing(SceneThing::Stool, cx + e * .72f, 0, z);
            SceneCue c = s.man(2 * k + i, cx + e * .72f, z, -e * HALF_PI);
            const bool moves = i == turn && u > .55f;
            // The first half of the stroke is over the board, the second on the clock.
            const float v = (u - .55f) / .45f;
            c.pose(moves ? ScenePose::ChessMove : ScenePose::ChessThink, moves ? wrap01(v * 1.999f) : 0).seat(.46f, .74f).aim(cx + (v < .5f ? .10f * both(s.w.seed, (uint32_t)(s.t / T)) : .05f * e), .80f, v < .5f ? z + .05f : z + .28f);
        }
        s.noise(CityVoiceKind::Clatter, cx, .8f, z, u > .86f && u < .90f ? .3f : 0.0f, 3, (uint32_t)k);
    }
    s.ring(4, 3, tables > 1 ? -1.25f : 0, .45f, 1.18f, -.65f, .75f, FolkAct::ArmsFolded);
    s.say(0, { "You touched it. You move it.", "Mate in three. Four. Five.", "Time is money, my friend, my money.", "Never the bishop!" }, 10.0f);
    s.say(5, { "He should've castled.", "Nobody asked you.", "Knight! The knight!" }, 9.0f, 1);
    s.offer(0, "play a quick game, 5 dollars", tables > 1 ? 0.0f : 1.0f, 1.45f, -5, 0, "Nineteen moves. He shook your hand and kept your five.");
}

void directCardTrick(SceneStage& s) {
    // The dealer behind his box, the friend who wins, the one at the corner who looks out.
    const float T = 11.0f, u = wrap01(s.t / T), move = saturate(u / .55f);
    s.thing(SceneThing::CardTable, 0, 0, .78f);
    s.solid(0, .78f, .42f, .26f, .8f);
    // Three cards change places in half circles, two at a time.
    float at[3] = { 0, 1, 2 };
    const float swaps = move * 6;
    float order[3] = { 0, 1, 2 };
    for (int k = 0; k < 6 && (float)k < swaps; ++k) {
        const int a = s.dice(100u + (uint32_t)k, 3), b = (a + 1 + s.dice(120u + (uint32_t)k, 2)) % 3;
        const float w = smoothstep01(swaps - (float)k);
        for (int i = 0; i < 3; ++i) if (order[i] == (float)a || order[i] == (float)b) at[i] = order[i] + ((order[i] == (float)a ? (float)b : (float)a) - order[i]) * w;
        if (w >= 1) for (int i = 0; i < 3; ++i) order[i] = std::floor(at[i] + .5f);
    }
    const bool turned = u > .75f;
    for (int i = 0; i < 3; ++i) s.thing(SceneThing::Card, -.22f + .22f * at[i], turned && i == 0 ? .84f : .832f, .80f + .05f * std::sin(at[i] * PI), .05f * (float)i, turned && i == 0 ? PI : 0, 0, 1.35f);
    s.man(0, 0, .30f, 0).pose(ScenePose::Serve, u > .9f ? 1.0f : 0.0f, SceneThing::Note).aim(.05f, 1.05f, .95f);
    s.man(1, .72f, 1.18f, -2.4f).pose(turned && (int)(s.t / T) % 3 != 2 ? ScenePose::Cheer : ScenePose::Point).aim(-.22f + .22f * at[(int)(s.t / T) % 3 == 2 ? 1 : 0], .85f, .80f);
    // Look left, look right; now and then a whistle, and it is all in a pocket.
    const float look = s.cycle(6.5f, 2);
    s.man(2, -2.05f, 1.15f, look < .4f ? -HALF_PI : look < .8f ? .3f : HALF_PI).act(FolkAct::Pockets);
    s.ring(3, 4, 0, .45f, 1.15f, -.75f, .32f, FolkAct::Gaze);
    s.say(0, { "Find the lady, find the lady!", "Watch the queen, watch the queen.", "Money on the box, sir.", "Oh! So close. Again?" }, 5.0f);
    s.say(1, { "I won! Look at that, I won!", "Easy. It's the bent one.", "Lend him twenty, he knows it." }, 8.0f, 1);
    s.say(3, { "It was the left one. I swear it was.", "Keep your hands in your pockets." }, 13.0f, 2);
    s.offer(0, "find the lady, 10 dollars", .15f, 1.40f, -10, 0, "It was the middle one. It is never the middle one.");
}

void directDominoes(SceneStage& s) {
    const float T = 4.2f, u = wrap01(s.t / T), z = .85f;
    const int turn = (int)(s.t / T), played = turn % 22;
    s.thing(SceneThing::DominoTable, 0, 0, z);
    s.solid(0, z, .44f, .42f, .75f);
    const float shakes = u > .5f && u < .62f ? .006f * std::sin(s.t * 60) : 0;
    // The chain runs over the table and turns at its edges.
    float x = -.28f, y = -.20f;
    int dir = 1;
    for (int i = 0; i < played + (u > .52f ? 1 : 0); ++i) {
        s.thing(SceneThing::Domino, x, .739f + shakes * (float)(i % 3), z + y, HALF_PI + (i % 6 == 5 ? HALF_PI : 0));
        x += .072f * (float)dir;
        if (std::fabs(x) > .30f) { dir = -dir; y += .10f; x += .036f * (float)dir; }
    }
    static const Vec3 seats[4] = { { -.80f, 0, .85f }, { 0, 0, .28f }, { .80f, 0, .85f }, { 0, 0, 1.50f } };
    for (int i = 0; i < 4; ++i) {
        const Vec3 p = seats[i];
        const float f = SceneStage::face(p.x, p.z, 0, z);
        if (i == 1 || i == 3) s.thing(SceneThing::Crate, p.x, 0, p.z, f, 0, 0, 1.25f); else s.thing(SceneThing::FoldChair, p.x, 0, p.z, f);
        s.man(i, p.x, p.z, f).pose(ScenePose::Slam, turn % 4 == i ? u : 0).seat(.44f, .74f).aim(x, .75f, z + y);
    }
    if (s.rnd(3) < .7f) s.man(4, 1.30f, .42f, -.9f).act(FolkAct::ArmsFolded);
    if (s.rnd(4) < .6f) s.thing(SceneThing::Radio, -1.30f, .0f, .22f, .3f);
    s.noise(CityVoiceKind::Hammer, 0, .8f, z, u > .49f && u < .54f ? .55f : 0.0f, 2);
    s.say(turn % 4, { "Ha!", "Double six! Where were you with that?", "Pass. PASS.", "You're playing for them, are you?", "Count them and weep." }, 6.0f);
    s.say(4, { "I had that hand in '71.", "My turn after this one." }, 17.0f, 1);
    s.offer(0, "sit in for one round", 1.05f, 1.40f, 2, 0, "Your partner did not speak to you, but you won two dollars.");
}

void directDoubleDutch(SceneStage& s) {
    // Two ropes half a turn apart, a hop for each.
    const float hz = 1.15f, turn = s.t * hz, z = .92f;
    for (int i = 0; i < 2; ++i) s.man(i, i ? 1.98f : -1.98f, z, i ? -HALF_PI : HALF_PI).pose(ScenePose::TurnRope, wrap01(i ? turn : -turn)).scale(.86f);
    for (int k = 0; k < 2; ++k) {
        const float a = TWO_PI * (turn + .5f * (float)k) * (k ? -1.0f : 1.0f);
        // An arc from hand to hand; at its lowest it just clears the ground.
        s.thing(SceneThing::DutchRope, 0, .98f, z + (k ? .10f : -.10f), 0, a, 0, .95f);
    }
    // The jumper's feet leave the ground when a rope is under them, twice a turn.
    const float phase = wrap01(2 * turn + .5f), jump = .13f * std::max(0.0f, std::sin(TWO_PI * phase));
    const int n = 3, who = 2 + (int)(s.t / 14.0f) % n;
    for (int i = 2; i < 2 + n; ++i) {
        if (i == who) s.man(i, 0, z, wrap01(s.t / 6) < .5f ? 0.0f : HALF_PI).pose(ScenePose::Skip, jump).scale(.80f);
        else { const float x = -1.0f + .95f * (float)(i - 2) + (i > who ? .0f : .55f); s.man(i, x, .28f, SceneStage::face(x, .28f, 0, z)).act(FolkAct::Clap).scale(.80f); }
    }
    s.man(5, 2.85f, .40f, -1.2f).act(s.cycle(20.0f, 3) < .6f ? FolkAct::Clap : FolkAct::ArmsFolded);
    s.noise(CityVoiceKind::Playground, 0, 1, z, .55f);
    s.noise(CityVoiceKind::Hammer, 0, 0, z, wrap01(2 * turn) < .15f ? .16f : 0.0f, 1);
    s.say(3, { "Eighteen, nineteen, TWENTY!", "Faster! Turn it faster!", "In! Now! Jump in!", "Miss Lucy had a ferry, the ferry had a bell!" }, 5.0f);
    s.offer(0, "jump in", -1.1f, 1.60f, 0, 0, "Seven. They counted out loud, and laughed, and counted again.");
}

void directHopscotch(SceneStage& s) {
    s.thing(SceneThing::Chalk, .15f, 0, .75f);
    // One, two, three and four together, five; a stone on one of them, stepped over.
    static const float cells[6] = { -1.35f, -.85f, -.35f, .15f, .65f, 1.15f };
    const float T = 11.0f, u = wrap01(s.t / T);
    const int who = (int)(s.t / T) % 3, stone = (int)(s.t / T) % 6;
    s.thing(SceneThing::Orange, cells[stone], -.02f, .88f, 0, 0, 0, .7f);
    for (int i = 0; i < 3; ++i) {
        if (i == who) {
            const float k = std::max(0.0f, u * 1.14f - .14f) * 13.0f, back = k > 6 ? 12 - k : k;
            const int c = clampf(back, 0, 5.999f) >= 0 ? (int)clampf(back, 0, 5.999f) : 0;
            const float f = clampf(back, 0, 5.999f) - (float)c, x = lerpf(cells[c], cells[std::min(c + 1, 5)], smoothstep01((f - .45f) / .5f)), jump = f > .45f && k < 12 ? .20f * std::sin(PI * (f - .45f) / .55f) : 0;
            const bool two = c == 2 || c == 4;
            if (k <= 0 || k > 12) { s.man(i, cells[0], .75f, k > 6 ? -HALF_PI : HALF_PI).hurry(1.6f).scale(.70f); continue; }
            s.man(i, x, .75f, k > 6 ? -HALF_PI : HALF_PI).glued(0).pose(two ? ScenePose::Skip : ScenePose::Hop, jump).scale(.70f);
            continue;
        }
        const float x = -2.05f + (i == (who + 1) % 3 ? 0.0f : .55f), z = i == (who + 1) % 3 ? .75f : .28f;
        s.man(i, x, z, HALF_PI).act(i == (who + 1) % 3 ? FolkAct::OnHips : FolkAct::Clap).scale(.68f + .05f * (float)i).hurry(1.8f);
    }
    s.man(3, 2.15f, .42f, -1.1f).act(FolkAct::SitPhone);
    s.thing(SceneThing::Crate, 2.15f, 0, .42f, .2f, 0, 0, 1.3f);
    s.who(3).fit.seat = .44f;
    s.noise(CityVoiceKind::Playground, 0, .8f, .8f, .30f);
    s.say(who, { "On the line! No I wasn't!", "Watch, watch, one foot.", "I'm on six." }, 7.0f);
    s.say((who + 1) % 3, { "On the line! You were!", "My go!", "You have to say it backwards." }, 6.0f, 1);
}

void directWallBall(SceneStage& s) {
    // Off the hand, off the wall, a bounce, the other one's hand.
    const float T = 1.9f, u = wrap01(s.t / T);
    const int hit = (int)(s.t / T) % 2;
    const float x[2] = { -.80f, .80f }, z = 1.55f, wx = 0;
    Vec3 p;
    if (u < .38f) p = lerp(Vec3(x[hit], 1.25f, z - .35f), Vec3(wx, 1.55f, .10f), u / .38f) + Vec3(0, .25f * std::sin(PI * u / .38f), 0);
    else if (u < .70f) { const float v = (u - .38f) / .32f; p = lerp(Vec3(wx, 1.55f, .10f), Vec3(.55f * x[1 - hit], .06f, .95f), v); p.y = lerpf(1.55f, .06f, v * v); }
    else { const float v = (u - .70f) / .30f; p = lerp(Vec3(.55f * x[1 - hit], .06f, .95f), Vec3(x[1 - hit], 1.25f, z - .35f), v); p.y += .35f * std::sin(PI * v) * .8f; }
    s.thing(SceneThing::RubberBall, p.x, p.y, p.z);
    for (int i = 0; i < 2; ++i) {
        const float mine = i == hit ? .72f + .28f * saturate(u / .3f) : u > .55f ? .7f * (u - .55f) / .45f : 0;
        SceneCue c = s.man(i, x[i], z, PI - .25f * signf(x[i]));
        c.scale(.80f);
        if (mine > .02f) c.pose(ScenePose::Throw, mine).aim(p.x, p.y, p.z); else c.pose(ScenePose::Throw, 0).aim(p.x, p.y, p.z);
    }
    if (s.rnd(1) < .7f) s.man(2, -1.40f, .42f, .9f).act(FolkAct::Lean);
    s.noise(CityVoiceKind::Basketball, 0, 1.2f, .3f, (u > .36f && u < .42f) || (u > .68f && u < .74f) ? .4f : 0.0f);
    s.say(0, { "Out!", "In! It was in!", "Eleven nine.", "Not off the drainpipe!" }, 8.0f);
}

void directChairs(SceneStage& s) {
    // Every evening the same chairs. Nothing passes that is not discussed.
    static const Vec3 seat[3] = { { -1.15f, .55f, .35f }, { -.25f, .45f, 0 }, { .70f, .55f, -.35f } };
    static const FolkAct acts[4] = { FolkAct::SitTalk, FolkAct::SitDrink, FolkAct::SitCrossed, FolkAct::Sit };
    for (int i = 0; i < 3; ++i) {
        s.thing(SceneThing::FoldChair, seat[i].x, 0, seat[i].y, seat[i].z);
        s.solid(seat[i].x, seat[i].y, .22f, .22f, .5f);
        const float u = s.cycle(29.0f, (uint32_t)i);
        s.man(i, seat[i].x, seat[i].y, seat[i].z).act(i < 2 && u < .7f ? FolkAct::SitTalk : acts[(int)(u * 4) % 4]).seat(.45f).pair(mix(s.w.seed, 4), i % 2);
    }
    s.thing(SceneThing::Crate, .22f, 0, .95f); s.thing(SceneThing::Radio, .20f, .335f, .95f, .1f);
    s.solid(.22f, .95f, .17f, .17f, .5f);
    const float u = s.cycle(44.0f, 7);
    SceneCue c = s.man(3, 1.65f, u < .5f ? .60f : .95f, u < .5f ? -.4f : -1.3f);
    c.act(u < .5f ? FolkAct::Lean : FolkAct::Talk).pair(mix(s.w.seed, 4), 1);
    if (s.rnd(2) < .5f) s.man(4, -1.95f, .70f, .4f).act(FolkAct::Sweep);
    s.noise(CityVoiceKind::Sax, .2f, .5f, .95f, .16f, 1);
    s.say(0, { "That's her third boyfriend since Easter.", "He was never a plumber.", "In my day this was a cinema.", "Look who's carrying his own bags." }, 10.0f);
    s.say(1, { "Fourth.", "Don't point.", "Hot. It was hotter in '77.", "He'll be back by nine." }, 10.0f, 1);
    s.offer(0, "say good evening", -.2f, 1.45f, 0, 2, "By tomorrow the whole street will know what you had on.");
}
}
} // namespace pm
