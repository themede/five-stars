// Things and people on their way: a sofa into a house, boxes to a door, a hat down the
// street, a class in pairs, a dog's dinner of oranges.
#include "StreetScenesStage.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace streetscene {
namespace {
// Somebody whose place moves along a line: x now, going the way `dir` at `v`; stays behind it by feet.
SceneCue along(SceneStage& s, int i, float x, float z, float dir, float v) {
    SceneCue c = s.man(i, x, z, dir > 0 ? HALF_PI : -HALF_PI);
    c.hurry(v);
    return c;
}
// To a lamp post and back: -1..1 and which way, `there` seconds each way, `rest` at either end.
float shuttle(float t, float there, float rest, float& dir) {
    const float T = 2 * (there + rest), u = std::fmod(t, T);
    if (u < there) { dir = 1; return -1 + 2 * smoothstep01(u / there); }
    if (u < there + rest) { dir = 1; return 1; }
    if (u < 2 * there + rest) { dir = -1; return 1 - 2 * smoothstep01((u - there - rest) / there); }
    dir = -1;
    return -1;
}
}

void directMovers(SceneStage& s) {
    // Four loads, one after another: from the heap on the left, into the door.
    static const SceneThing loads[4] = { SceneThing::Sofa, SceneThing::Mattress, SceneThing::Mirror, SceneThing::Piano };
    static const float halves[4] = { .98f, .98f, .72f, .76f }, lifts[4] = { .42f, .12f, .10f, .14f };
    const float T = 46.0f, t = s.t + 60.0f * s.rnd(1);
    const int n = (int)(t / T) % 4;
    const float u = std::fmod(t, T) / T;
    s.thing(SceneThing::DoorHole, 0, 0, 0);                       // the leaf is off its hinges for the day
    s.thing(SceneThing::BoxStack, 2.55f, 0, .42f);
    s.thing(SceneThing::FloorLamp, 1.65f, 0, .36f);
    s.thing(SceneThing::Armchair, 2.75f, 0, 1.15f, -.4f);
    s.solid(2.65f, .72f, .78f, .75f, 1.0f);
    // A stands, is lifted, goes along the wall, turns end on at the door and is gone; then they come out again.
    const float half = halves[n], h = lifts[n];
    const Vec3 rest(-2.15f, 0, 1.05f), door_(-half * .2f, 0, 1.05f);
    const float up = smoothstep01((u - .22f) / .05f), go = smoothstep01((u - .28f) / .24f), turn = smoothstep01((u - .54f) / .10f), in = smoothstep01((u - .66f) / .12f);
    const bool inside = u > .79f;
    const Vec3 c = lerp(rest, door_, go);
    const float yaw = HALF_PI * turn, sway = .02f * std::sin(s.t * 5.0f) * up * (1 - in);
    // Its own x is its length: turned a quarter it points into the door, and the dark there swallows it.
    const Vec3 mid(c.x * (1 - turn), 0, c.z - .35f * turn - 1.75f * in);
    if (!inside) {
        s.thing(loads[n], mid.x, (h + sway) * up, mid.z, yaw, 0, .02f * std::sin(s.t * 2.3f) * up);
        s.solid(mid.x, mid.z, turn > .5f ? .45f : half, turn > .5f ? half : .42f, .9f);
    }
    const Vec3 end(std::cos(yaw), 0, -std::sin(yaw));
    const float grip = n == 0 ? .52f : .85f;
    for (int i = 0; i < 2; ++i) {
        const float e = i ? 1.0f : -1.0f;
        // Whoever is through the door is gone until they come out of it again.
        const bool within = !inside && (i ? turn > .92f : in > .80f);
        if (within) { if (s.in(i)) { s.who(i).here = false; s.who(i).step = -1; } continue; }
        if (inside && !s.in(i)) { s.man(i, .22f * e, .30f, 0); continue; }
        if (inside) { s.man(i, i ? .62f : -.62f, .95f + .2f * (float)i, i ? -.5f : .5f).act(u < .9f ? FolkAct::OnHips : FolkAct::Stretch); continue; }
        Vec3 p = mid + end * (e * (half + .34f));
        p.z = clampf(p.z, .30f, s.deep + .27f);
        SceneCue m = s.man(i, p.x, p.z, std::atan2(-e * end.x, -e * end.z));
        m.strafe().hurry(.9f);
        if (up > .02f) m.pose(ScenePose::CarryEnd, grip); else m.act(FolkAct::OnHips);
    }
    s.man(2, 1.00f, s.deep, -2.6f).pose(ScenePose::Point).aim(mid.x, .9f, mid.z);
    if (!(u > .5f && u < .66f)) s.man(2, 1.00f, s.deep, -2.6f).act(u > .8f ? FolkAct::Phone : FolkAct::Talk);
    if (s.rnd(5) < .7f) s.man(3, 1.70f, 1.20f, -1.4f).pose(ScenePose::Offering, 0, SceneThing::PotPlant);
    s.noise(CityVoiceKind::Clatter, mid.x, .5f, mid.z, u > .20f && u < .24f ? .5f : 0.0f);
    s.say(2, { "Pivot. Pivot!", "Mind the door frame.", "Up a bit. Up. Down.", "It went in the last flat!", "Third floor. No, no lift." }, 9.0f);
    s.say(0, { "I've got it. I haven't got it.", "Your end.", "What's in this, stones?", "One, two, and." }, 12.0f, 1);
    s.offer(0, "hold the door for the movers", .85f, 1.55f, 5, 0, "Here, five for you. You saved the varnish.");
}

void directParcels(SceneStage& s) {
    // Up with a trolley, ring, wait, sign, and down the street to the next one.
    float& t = s.w.value[0];
    t += s.dt;
    SceneActor* a = nullptr;
    const bool gone = s.w.cast.size() > 0 && !s.in(0);
    if (gone) { if (t > 25 && s.enter(0)) t = 0; s.door(0, 0); if (s.in(1)) s.leave(1); return; }
    const float open = smoothstep01((t - 9) / 1.2f) * smoothstep01((27 - t) / 1.2f);
    s.door(0, open);
    SceneCue c = s.man(0, .55f, t < 10 ? .72f : .95f, t < 10 ? PI + .3f : -2.2f);
    c.hurry(1.0f);
    a = &c.a;
    const bool rolls = !c.there() && t < 6;
    if (t < 6) c.pose(ScenePose::Push, 1.02f);
    else if (t < 9.5f) c.pose(ScenePose::Knock).aim(.45f, 1.35f, .12f);
    else if (t < 14) c.pose(ScenePose::CarryBox);
    else if (t < 24) c.pose(ScenePose::Board, 0);
    else c.act(FolkAct::Stand);
    if (t > 29) { s.leave(0).pose(ScenePose::Push, 1.02f); t = 0; return; }
    // The trolley leans on whoever pushes it, or stands beside the door.
    if (rolls || (s.in(0) && t < 6)) {
        const float f = wrapPi(a->yaw - s.site.yaw);
        const Vec3 p = s.at(0) + Vec3(std::sin(f), 0, std::cos(f)) * .62f;
        s.thing(SceneThing::Trolley, p.x, 0, p.z, f, -.30f); s.thing(SceneThing::Parcels, p.x, 0, p.z, f, -.30f);
    } else { s.thing(SceneThing::Trolley, 1.25f, 0, .55f, .3f); s.thing(SceneThing::Parcels, 1.25f, 0, .55f, .3f); s.solid(1.25f, .70f, .30f, .28f, 1.2f); }
    if (t > 9.8f && t < 26.5f) {
        if (s.w.cast.size() < 2) s.w.cast.resize(2);
        if (!s.in(1)) { SceneActor& o = s.who(1); o = SceneActor(); o.seed = mix(s.w.seed, (uint32_t)s.w.step++ + 60u); o.here = true; o.pos = s.site.p(-.05f, 0, .38f); o.yaw = wrapPi(s.site.yaw + .3f); o.feet.place(o.pos, o.yaw, 1, o.seed); }
        SceneCue o = s.man(1, -.05f, .38f, .45f);
        if (t > 14 && t < 23) o.pose(ScenePose::Sign).aim(.35f, 1.22f, .68f); else o.act(FolkAct::Stand);
    } else if (s.in(1)) s.who(1).here = false;                    // behind the closed door
    s.noise(CityVoiceKind::ShopDoor, 0, 1.2f, .1f, t > 9 && t < 9.6f ? .5f : 0.0f);
    s.say(0, { "Parcel for the third floor.", "Sign here. And here.", "Nobody's ever home but you.", "Is this number twelve?" }, 8.0f);
    s.say(1, { "He's out. I'll take it.", "Another one?", "What is it this time?" }, 10.0f, 1);
}

void directPuncture(SceneStage& s) {
    // Upside down on its saddle, the wheel out, a tube round the neck of the evening.
    const float u = s.cycle(60.0f);
    Mat4 m = matFromQuatPos(Quat::rotY(HALF_PI) * Quat::rotZ(PI), Vec3(.35f, .98f, .55f));
    s.thingAt(SceneThing::BikeFrame, m);
    s.solid(.35f, .55f, .75f, .22f, .9f);
    if (u < .75f) s.thing(SceneThing::BikeWheel, -.72f, .36f, .52f, .3f, 0, .25f);
    else s.thing(SceneThing::BikeWheel, -.17f, .64f, .55f, HALF_PI, s.t * 6.0f);
    s.thing(SceneThing::ToolBag, .10f, 0, .95f, .7f);
    if (u < .75f) s.man(0, -.72f, 1.05f, PI).pose(ScenePose::Mend).aim(-.72f, .45f, .60f);
    else s.man(0, -.45f, 1.02f, PI - .5f).act(FolkAct::OnHips);
    if (s.rnd(2) < .6f) s.man(1, 1.35f, .85f, -1.2f).act(s.cycle(16.0f, 4) < .5f ? FolkAct::Talk : FolkAct::Gaze).pair(s.w.seed, 1);
    s.say(0, { "The noodles. The noodles are getting cold.", "A nail. Of course a nail.", "Third one this week.", "Hello? Yes. Five minutes. Ten." }, 11.0f);
    s.say(1, { "My cousin fixes those.", "You want a patch on that.", "Smells good, though." }, 15.0f, 1);
    s.offer(0, "hold the wheel for him", -.55f, 1.25f, 4, 0, "You have a gift. Here, four dollars and a fortune cookie.");
}

void directOranges(SceneStage& s) {
    // The bag gives way; oranges run; everybody near picks them up; then it is told again elsewhere.
    float& t = s.w.value[0];
    t += s.dt;
    if (t > 58) { t = 0; for (int i = 0; i < 4; ++i) if (s.in(i)) s.leave(i).pose(i ? ScenePose::Act : ScenePose::HugBag); }
    if (s.w.cast.size() == 4 && t < 1) for (int i = 0; i < 4; ++i) if (!s.in(i)) { if (!s.enter(i)) t = 0; }
    const float helped = s.took(0) < 40 ? 14.0f : 0.0f;
    constexpr int kOranges = 9;
    const Vec3 from(-.1f, .95f, .80f);
    int left = 0;
    for (int i = 0; i < kOranges; ++i) {
        const float drop = 3.0f + .16f * (float)i, picked = 13.0f + 3.6f * (float)i - helped, e = t - drop;
        if (e < 0 || t > picked) continue;
        ++left;
        const float a = 2.4f * (float)i, far_ = .55f + .15f * (float)(i % 5), roll = 1 - std::exp(-1.1f * std::max(0.0f, e - .4f));
        const float fall = std::max(0.0f, .95f - 4.9f * e * e), hop = e > .44f ? .14f * std::exp(-2.0f * (e - .44f)) * std::fabs(std::sin((e - .44f) * 9)) : 0;
        const Vec3 p = from + Vec3(std::sin(a) * far_ * 2.0f * roll, fall + hop - .95f, std::cos(a) * far_ * .62f * roll);
        s.thing(SceneThing::Orange, clampf(p.x, -2.3f, 2.3f), std::max(p.y, 0.0f), clampf(p.z, .15f, 1.45f), a, 5.0f * roll);
    }
    SceneCue c = s.man(0, -.1f, .55f, .1f);
    if (t < 3) c.pose(ScenePose::HugBag); else if (t < 6) c.pose(ScenePose::Startle).aim(0, .2f, 1); else if (left) c.pose(ScenePose::Reach, 0, SceneThing::Orange).aim(.12f, .05f, .95f); else c.pose(ScenePose::HugBag);
    // Each goes to the one that lies nearest to where they stood.
    static const Vec3 post[3] = { { -1.35f, 0, .75f }, { 1.20f, 0, .70f }, { 1.75f, 0, 1.25f } };
    for (int i = 1; i < 4; ++i) {
        const float look = 5.0f + 1.4f * (float)i;
        const Vec3 at = post[i - 1];
        SceneCue o = s.man(i, at.x, at.z, SceneStage::face(at.x, at.z, 0, .9f));
        if (t < 3) o.act(i == 2 ? FolkAct::Phone : FolkAct::Wait);
        else if (t < look) o.pose(ScenePose::Startle).aim(0, .3f, .9f);
        else if (left) {
            const int turn = (int)((t - look) / 5.5f);
            const float x = at.x * .72f + .25f * both(s.w.seed, (uint32_t)(turn * 5 + i)), z = clampf(at.z + .2f * both(s.w.seed, (uint32_t)(turn * 7 + i)), .4f, 1.4f);
            o = s.man(i, x, z, SceneStage::face(x, z, 0, .9f));
            o.pose(ScenePose::Reach, 0, SceneThing::Orange).aim(x - .28f * signf(at.x), .05f, z + .12f);
        } else o.pose(ScenePose::Laugh).aim(-.1f, 1.6f, .55f);
    }
    if (t > 3 && t < 6) s.say(0, { "No. No, no, no!", "Oh, for heaven's sake!" }, 4.0f);
    if (t > 10) s.say(1, { "Got one!", "There's one under the car.", "They were on sale, weren't they." }, 6.0f, 1);
    if (t > 45) s.say(0, { "Thank you. All of you. Have one.", "People say this town is rude." }, 9.0f, 2);
    s.noise(CityVoiceKind::Clatter, 0, .1f, .8f, t > 3 && t < 3.6f ? .4f : 0.0f);
    if (left > 1 && t > 6) s.offer(0, "help pick up the oranges", .35f, 1.40f, 0, 4, "\"Keep that one, dear.\" It is a good orange.");
}

void directHatChase(SceneStage& s) {
    // It waits until he bends, and goes on. At last it lies still, or somebody steps on it.
    float dir;
    const float T = 9.5f, n = std::floor(s.t / T), u = s.t / T - n, run = s.half - .8f;
    const float x0 = -run + 2 * run * std::fabs(wrap01(n * .27f + .1f) * 2 - 1), x1 = -run + 2 * run * std::fabs(wrap01((n + 1) * .27f + .1f) * 2 - 1);
    (void)shuttle(s.t, T, 0, dir);
    const bool got = std::fmod(n, 5.0f) == 4.0f && u > .30f;
    const float hop = smoothstep01((u - .52f) / .40f), x = lerpf(x0, x1, hop), z = 1.0f + .35f * std::sin(n * 2.4f + hop * 3);
    const float roll = hop > 0 && hop < 1 ? 1.0f : 0.0f;
    if (!got) s.thing(SceneThing::Hat, x, .02f + .16f * std::fabs(std::sin(hop * 16)) * roll, z, 7 * hop, 1.35f * roll, 0);
    SceneCue c = s.man(0, x - .42f * signf(x1 - x0), .85f, x1 > x0 ? HALF_PI : -HALF_PI);
    c.hurry(3.0f);
    if (got) c.pose(ScenePose::HatOn); else if (u > .25f && u < .56f) c.pose(ScenePose::Reach).aim(x, .08f, z); else c.act(FolkAct::Stand);
    s.man(1, run * .55f, .45f, SceneStage::face(run * .55f, .45f, x, z)).pose(ScenePose::Laugh).aim(x, .8f, z);
    if (s.rnd(4) < .6f) s.man(2, -run * .7f, .42f, SceneStage::face(-run * .7f, .42f, x, z)).act(FolkAct::Gaze);
    s.say(0, { "Stop it! Stop that hat!", "Ha! No.", "It was my father's!", "Come here. Good hat. Come here." }, 6.0f);
    s.say(1, { "Run, uncle!", "It likes the avenue better.", "Left! Your other left!" }, 9.0f, 1);
    if (!got) s.offer(0, "step on the hat before it flies", 0, 1.15f, 2, 0, "\"You have flattened it. Thank you. I think.\"");
}

void directPapers(SceneStage& s) {
    // Twenty pages in the wind; three people after them, one who counts.
    float& t = s.w.value[0];
    t += s.dt;
    if (t > 75) t = 0;
    const float run = s.half - .6f;
    for (int i = 0; i < 16; ++i) {
        const float picked = 10.0f + 3.6f * (float)i - (s.took(0) < 60 ? 16.0f : 0.0f);
        if (t > picked) continue;
        // Up and along in puffs, lying still between them.
        const float gust = wrap01(s.t / 6.5f + .07f * (float)(i % 5)), fly = smoothstep01(gust / .35f) * (1 - smoothstep01((gust - .35f) / .1f));
        const float n = std::floor(s.t / 6.5f + .07f * (float)(i % 5)), a = unit(mix(s.w.seed, (uint32_t)i), (uint32_t)n), b = unit(mix(s.w.seed, (uint32_t)i), (uint32_t)n + 1u), k = smoothstep01(gust / .45f);
        const float x = lerpf(-run + 2 * run * a, -run + 2 * run * b, k), z = .35f + 1.15f * wrap01(.37f * (float)i + .3f * lerpf(a, b, k));
        s.thing(i & 1 ? SceneThing::SheetA : SceneThing::SheetB, x, .01f + .75f * fly * (.4f + .6f * a), z, 9 * k + (float)i, 1.2f * fly * std::sin(s.t * 6 + (float)i), .8f * fly);
    }
    for (int i = 0; i < 3; ++i) {
        const float n = std::floor(s.t / 5.2f + .33f * (float)i), x = -run + 2 * run * (((float)i + .15f + .7f * unit(s.w.seed, (uint32_t)(n * 3) + (uint32_t)i)) / 3.0f), z = .5f + .8f * unit(s.w.seed, (uint32_t)(n * 5) + (uint32_t)i);
        const float u = wrap01(s.t / 5.2f + .33f * (float)i);
        SceneCue c = s.man(i, x, z, (i & 1 ? 1.0f : -1.0f) * HALF_PI + .5f);
        c.hurry(i ? 1.7f : 2.8f);
        if (t > 68) c.pose(ScenePose::Laugh).aim(0, 1.5f, 1); else if (u > .4f) c.pose(ScenePose::Reach, 0, SceneThing::SheetA).aim(x + (i & 1 ? .3f : -.3f), .04f, z + .1f);
    }
    s.man(3, run, .42f, -HALF_PI + .3f).pose(ScenePose::CarryBox);
    s.say(0, { "Page nine! Has anybody got page nine?", "It's signed! That one's signed!", "The meeting's at three." }, 7.0f);
    s.say(3, { "You should have used a clip.", "Eleven, twelve, fourteen." }, 11.0f, 1);
    if (t > 6 && t < 60) s.offer(0, "catch a few of the papers", .2f, 1.35f, 3, 0, "\"Page nine! You are an angel. For a coffee.\"");
}

void directSchool(SceneStage& s) {
    // Fourteen at most: two grown up, the rest in pairs, hand in hand. They come, wait at a word, and go on.
    float& walk = s.w.value[0];
    const float run = s.half - .3f;
    const float u = s.cycle(38.0f), goes = u < .30f || (u > .55f && u < .85f) ? 1.0f : 0.0f;
    walk += s.dt * .85f * goes;
    const int pairs = 5;
    // Up and down between the ends of the place, turning in file like a class does round a lamp post.
    const float lap = 2 * (2 * run - 2.0f);
    for (int i = 0; i < 2 + 2 * pairs; ++i) {
        const bool grown = i < 2;
        const float behind = grown ? (i ? .82f * (float)pairs + .9f : 0.0f) : .85f + .82f * (float)((i - 2) / 2);
        float at = wrap01((walk - behind) / lap) * lap, dir = 1;
        const float half = .5f * lap;
        if (at > half) { at = lap - at; dir = -1; }
        const float x = -run + 1.0f + at, lane = dir > 0 ? .48f : 1.30f, side = grown ? 0.0f : (i & 1 ? .18f : -.18f);
        SceneCue c = along(s, i, x, lane + side * dir, dir, goes > 0 ? 1.15f : .9f);
        c.scale(grown ? c.a.scale : .62f + .08f * unit(c.a.seed, 8));
        if (grown && i == 0) c.pose(ScenePose::Flag, 0, SceneThing::SchoolSign);
        // The inner hands meet between the two.
        else if (!grown) c.pose(ScenePose::HoldHands).aim(x, .50f, lane);
        else if (goes < 1) c.pose(ScenePose::Point).aim(x + dir * 2, 1.0f, lane);
    }
    s.noise(CityVoiceKind::Playground, 0, 1.0f, .9f, .42f);
    s.say(0, { "Hands! I want to see hands!", "We wait. We all wait.", "Who had the red mitten?", "Two by two, not three by one." }, 8.0f);
    s.say(4, { "He pulled my hood.", "I can see the river!", "Are we there?", "I need to go." }, 7.0f, 1);
}

void directJoggers(SceneStage& s) {
    // Against the wall for the calves, off down the pavement and back, hands on the knees.
    const int n = 2 + s.dice(1, 3);
    for (int i = 0; i < n; ++i) {
        const float t = s.t + 11.0f * (float)i, u = std::fmod(t, 46.0f), x = -1.8f + 1.1f * (float)i, z = i % 2 ? .95f : .55f;
        const float far_ = i % 2 ? std::min(s.site.right, 20.0f) : -std::min(s.site.left, 20.0f);
        if (u < 16) s.man(i, x, z, .3f * both(s.w.seed, (uint32_t)i)).act(u < 11 ? FolkAct::Stretch : FolkAct::OnHips).hurry(3.0f);
        else if (u < 20) s.man(i, x, z, far_ > 0 ? HALF_PI : -HALF_PI).pose(ScenePose::Skip, .05f + .05f * std::sin(t * 14));
        else if (u < 28) s.man(i, far_, s.lane + .22f * (i % 2 ? 1.0f : -1.0f), far_ > 0 ? HALF_PI : -HALF_PI).hurry(2.9f + .3f * s.rnd((uint32_t)i));
        else s.man(i, x, z, .2f).act(u > 40 ? FolkAct::OnHips : FolkAct::Stand).hurry(3.0f);
    }
    s.say(0, { "One more round.", "My watch says I'm dead.", "Easy pace, you said.", "Hill next time." }, 10.0f);
}

void directSkaters(SceneStage& s) {
    // One goes at a time; the others stand on their boards' tails and have opinions.
    const float run = s.half - .9f, T = 9.0f;
    const int n = 3 + s.dice(2, 2), who = (int)(s.t / T) % n;
    const float dir = (int)(s.t / T) % 2 ? -1.0f : 1.0f;            // to and fro: where one stops the next one starts
    for (int i = 0; i < n; ++i) {
        if (i == who) {
            // First over to the start, on foot.
            const float u = wrap01(s.t / T), k = saturate((u - .16f) / .74f), go = lerpf(-run, run, smoothstep01(k)) * dir, near_ = 1 - saturate(std::fabs(k - .52f) / .07f), jump = .42f * smoothstep01(near_);
            const bool falls = unit(mix(s.w.seed, (uint32_t)(s.t / T)), 1) < .3f && k > .60f;
            SceneCue c = s.man(i, falls ? .55f * dir : go, 1.25f, dir > 0 ? HALF_PI : -HALF_PI);
            if (falls) { c.act(k < .8f ? FolkAct::OnHips : FolkAct::Stretch); s.thing(SceneThing::Skateboard, lerpf(.55f, run, smoothstep01((k - .6f) / .35f)) * dir, 0, 1.45f, HALF_PI * 1.1f); }
            else if (u > .12f) c.glued(0).pose(ScenePose::Skate, jump);
            s.noise(CityVoiceKind::Clatter, go, .1f, 1.25f, k > .57f && k < .60f ? .6f : 0.0f, 1);
            continue;
        }
        if (i == (who + 1) % n) { s.man(i, run * dir, .45f, -dir * HALF_PI).act(FolkAct::Stand); s.thing(SceneThing::Skateboard, run * dir + .34f, .36f, .30f, .1f, -1.32f); continue; }
        const float x = lerpf(-.55f, .55f, ((float)i + .5f) / (float)n) * run;
        SceneCue c = s.man(i, x, .42f, SceneStage::face(x, .42f, .3f * x, 1.25f));
        const float w = s.cycle(13.0f, 9u + (uint32_t)i);
        c.act(w < .4f ? FolkAct::ArmsFolded : FolkAct::Phone);
        if (w > .8f) c.pose(ScenePose::Cheer).aim(0, .5f, 1.25f);
        s.thing(SceneThing::Skateboard, x + .34f, .36f, .30f, .1f, -1.32f);
    }
    s.say((who + 1) % n, { "So close!", "Tail. More tail.", "He never lands it.", "Again!", "That counts. That does not count." }, 6.0f);
    s.noise(CityVoiceKind::Basketball, 0, .1f, 1.25f, .18f);
}

void directFirCarriers(SceneStage& s) {
    // Ten steps, a rest, ten steps: home is further than it looked.
    float dir;
    const float x = (s.half - 1.35f) * shuttle(s.t, 9.0f, 8.0f, dir), u = std::fmod(s.t, 17.0f);
    const bool rests = u > 9.4f && u < 16.2f;
    const float up = rests ? smoothstep01((u - 16.0f) / .3f) + 1 - smoothstep01((u - 9.4f) / .4f) : 1.0f;
    for (int i = 0; i < 2; ++i) {
        const float e = i ? 1.0f : -1.0f, px = x + e * .95f;
        SceneCue c = s.man(i, px, rests ? 1.05f : .85f, rests ? PI + e * .5f : dir > 0 ? HALF_PI : -HALF_PI);
        c.hurry(1.0f);
        if (rests) c.act(i ? FolkAct::OnHips : FolkAct::Stretch); else c.pose(ScenePose::ShoulderPole);
    }
    if (s.in(0) && s.in(1)) {
        // It lies on what the two shoulders are doing now, not on where they should be.
        const Vec3 a = s.at(0), b = s.at(1), m = (a + b) * .5f;
        const float side = dir > 0 ? -.17f : .17f;
        s.thing(SceneThing::NetTree, m.x, lerpf(.22f, 1.52f, up), lerpf(.55f, m.z + side, up), std::atan2(b.x - a.x, b.z - a.z), 0, 0, .95f);
        s.puff(m.x, .2f, m.z, Vec3(0, -.2f, 0), .04f, s.cycle(1.1f) < .2f ? .4f : 0.0f, false, .4f);
    }
    s.say(0, { "Whose idea was eight feet?", "It's in my collar.", "Two more blocks.", "Put it down. Put it down." }, 9.0f);
    s.say(1, { "You're on the light end.", "It'll look lovely.", "Lift with your legs." }, 11.0f, 1);
    if (rests) s.offer(0, "help with the tree for a while", x, 1.35f, 3, 0, "\"One block, and not a word from him. Here, take this.\"");
}

void directDoorman(SceneStage& s) {
    // The guest, the cart of luggage, the whistle and the arm. A cab comes or it does not.
    float& t = s.w.value[0];
    t += s.dt;
    if (t > 55) { t = 0; if (s.in(1)) s.leave(1).pose(ScenePose::PullCase, 0, SceneThing::Suitcase); }
    const bool calls = t > 6 && t < 40 && s.cycle(6.0f) < .6f;
    s.thing(SceneThing::RopePost, -1.62f, 0, .95f); s.thing(SceneThing::RopePost, 1.62f, 0, .95f);
    SceneCue c = s.man(0, calls ? 1.05f : 1.20f, calls ? 1.10f : .55f, calls ? .5f * std::sin(s.t * .4f) : -.1f);
    c.act(FolkAct::Wait);
    if (calls) c.pose(ScenePose::Hail);
    if (s.w.cast.size() < 2 || s.in(1) || (t > 3 && t < 5 && s.enter(1))) {
        s.man(1, -.55f, 1.12f, .3f).act(s.cycle(14.0f, 2) < .5f ? FolkAct::Phone : FolkAct::Wait);
        if (s.in(1)) s.thing(SceneThing::LuggageCart, -1.25f, 0, .42f, .1f);
    }
    s.solid(-1.25f, .42f, .52f, .30f, 1.7f);
    if (s.rnd(4) < .5f) s.man(2, 1.85f, .42f, -.4f).act(FolkAct::Stand);
    s.noise(CityVoiceKind::Horn, 1, 1.7f, 1.4f, calls && s.cycle(6.0f) < .12f ? .35f : 0.0f, 2);
    s.say(0, { "Taxi! Taxi!", "Good evening, madam.", "One minute, sir. Rain or no rain.", "Airport? You'll want the tunnel." }, 9.0f);
    s.say(1, { "I had a car ordered.", "Is it far?", "Eleven bags. It's a weekend." }, 14.0f, 1);
    s.light(0, 2.7f, .9f, Vec3(1, .84f, .55f), 80, 7);
    s.offer(0, "tip the doorman, 2 dollars", 1.05f, 1.45f, -2, 0, "\"If you ever need a cab in the rain, sir.\"");
}
}
} // namespace pm
