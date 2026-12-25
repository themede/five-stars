// Work done on the pavement: holes made, windows washed, shutters rolled, rubbish put out.
#include "StreetScenesStage.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace streetscene {
void directRoadDrill(SceneStage& s) {
    // Three minutes of work, then everybody leans on something.
    const float shift = s.cycle(50.0f), burst = s.cycle(7.0f, 1);
    const bool works = shift < .78f;
    const float on = works ? smoothstep01(burst / .05f) * smoothstep01((.68f - burst) / .05f) : 0.0f;
    s.thing(SceneThing::BrokenSlab, .1f, 0, .95f);
    s.thing(SceneThing::Compressor, -2.35f, 0, .72f, .06f);
    s.solid(-2.45f, .72f, .95f, .50f, 1.1f);
    for (int i = 0; i < 4; ++i) s.thing(SceneThing::Cone, -1.15f + .98f * (float)i, 0, 1.86f);
    s.thing(SceneThing::Cone, 2.95f, 0, .55f);
    s.thing(SceneThing::Rail, 3.05f, 0, 1.15f, HALF_PI);
    s.solid(3.05f, 1.15f, .16f, .62f, .95f);
    // The air hose from the compressor to the hammer, in the dust between them.
    const Vec3 a(-1.75f, .55f, .75f), b(-1.15f, .05f, 1.15f), c(-.55f, .05f, .75f), d(-.30f, .80f, .95f);
    s.span(SceneThing::Cable, a, b, .035f); s.span(SceneThing::Cable, b, c, .035f); s.span(SceneThing::Cable, c, d, .035f);
    if (works) s.man(0, -.20f, 1.30f, 2.6f).pose(ScenePose::Drill, on);
    else { s.man(0, -.20f, 1.30f, .3f).act(FolkAct::Cup); s.thing(SceneThing::Hammer, -1.18f, .99f, .52f, .4f, -.18f); }
    if (works) s.man(1, 1.45f, 1.35f, -2.2f).pose(ScenePose::Shovel);
    else s.man(1, .75f, 1.45f, -1.3f).act(FolkAct::Talk).pair(s.w.seed, 1);
    // The flag is for whoever comes along the pavement.
    const float turn = s.cycle(19.0f, 4) < .5f ? 1.0f : 0.0f;
    s.man(2, 2.55f, 1.62f, HALF_PI - .4f).pose(ScenePose::Flag, turn);
    s.man(3, 2.15f, .45f, -1.2f).act(shift < .4f ? FolkAct::ArmsFolded : FolkAct::Phone);
    if (s.rnd(1) < .6f) s.man(4, -1.35f, 1.50f, 1.9f).act(works ? FolkAct::Lean : FolkAct::Cup);
    s.noise(CityVoiceKind::Drill, 0, .4f, .95f, .95f * on);
    s.noise(CityVoiceKind::Compressor, -2.35f, .8f, .72f, works ? .55f : .25f);
    if (on > .3f) s.smoke(-.05f, .08f, .75f, .30f, .22f, 5);
    s.say(3, { "Bit to the left.", "Who drew this plan?", "It says water. That's not water.", "We'll be gone by Friday." }, 12.0f);
    s.say(2, { "Mind yourself.", "This side, please, this side.", "Watch the hose." }, 9.0f, 1);
}

void directCradle(SceneStage& s) {
    // It goes up and down the front, stops at each floor, and hangs from two cables.
    const float top = std::min(s.tall - 2.6f, 24.0f), u = s.cycle(120.0f), leg = u < .5f ? 2 * u : 2 - 2 * u, floors = std::max(2.0f, std::floor((top - 3.2f) / 3.3f));
    const float f = leg * floors, step = std::floor(f) + smoothstep01((f - std::floor(f) - .72f) / .28f), y = 3.4f + 3.3f * step;
    const float moving = std::fabs(f - std::floor(f) - .86f) < .12f ? 1.0f : 0.0f, swing = .03f * std::sin(s.t * .7f) + .05f * moving * std::sin(s.t * 2.2f);
    const float z = .62f + swing;
    s.thing(SceneThing::Cradle, 0, y, z);
    for (float x : { -1.5f, 1.5f }) s.span(SceneThing::Cable, Vec3(x, y + 1.7f, z), Vec3(x, s.tall, .55f), .022f);
    for (int i = 0; i < 2; ++i) {
        const float x = i ? .75f : -.75f, a = s.t * 1.6f + 2.0f * (float)i;
        const float wipe = .30f * std::sin(a), high = 1.35f + .28f * std::sin(a * .37f);
        SceneCue c = s.man(i, x, z, PI);
        c.glued(y + .06f);
        if (moving > 0) c.act(FolkAct::Gaze);
        else c.pose(ScenePose::Squeegee, 1).aim(x + wipe, y + high, z - .52f);
    }
    s.thing(SceneThing::Bucket, 0, y + .06f, z);
    // Below: cones, a rope, somebody who says so.
    s.thing(SceneThing::Cone, -2.0f, 0, 1.05f); s.thing(SceneThing::Cone, 2.0f, 0, 1.05f); s.thing(SceneThing::Cone, 0, 0, 1.15f);
    s.man(2, 1.25f, .95f, .5f * std::sin(s.t * .2f)).act(s.cycle(22.0f, 3) < .5f ? FolkAct::Gaze : FolkAct::ArmsFolded);
    if (moving < 1 && s.cycle(5.0f, 5) < .3f) s.puff(s.rnd(6) - .5f, y - .4f - 4.0f * s.cycle(5.0f, 5), .8f, Vec3(0, -3, 0), .05f, .4f, true, .5f);
    s.noise(CityVoiceKind::Compressor, 0, y, .6f, .30f * moving);
    s.say(2, { "Stand from under, please.", "He dropped a sponge yesterday.", "Twenty floors to go." }, 14.0f);
}

void directShopWindow(SceneStage& s) {
    // Down the glass in long strokes, then a step to the side, then into the bucket.
    const float u = s.cycle(22.0f), x0 = -1.0f + 2.0f * (float)((int)(s.t / 22.0f) % 2 ? 1 - saturate(u * 1.25f) : saturate(u * 1.25f));
    const float x = std::floor(x0 / .4f) * .4f, stroke = wrap01(u * 1.25f * 5);
    s.thing(SceneThing::Bucket, 1.35f, 0, .45f);
    if (u > .82f) s.man(0, 1.30f, .92f, PI).pose(ScenePose::Reach, 0, SceneThing::Squeegee).aim(1.35f, .25f, .45f);
    else s.man(0, x, 1.05f, PI).pose(ScenePose::PoleSqueegee).aim(x + .06f, lerpf(2.6f, .9f, smoothstep01(stroke)), .10f);
    if (u < .8f && stroke > .4f) s.puff(x, .9f, .12f, Vec3(0, -1, 0), .05f, .25f, true, stroke);
    s.say(0, { "Every morning, every morning the same dog.", "You can see yourself in it now.", "Mind the wet." }, 17.0f);
}

void directWarden(SceneStage& s) {
    // Writes; the owner comes running, pleads, is given it all the same, and goes.
    float& clock = s.w.value[0];
    clock += s.dt;
    const bool come = s.in(1) || clock > 9.0f;
    s.man(0, .35f, .48f, clock > 14.0f ? -HALF_PI + .2f : PI).pose(ScenePose::Ticket);
    if (clock > 26.0f) s.man(0, .35f, .48f, -HALF_PI + .2f).pose(ScenePose::Offering, 0, SceneThing::TicketPad);
    if (come && s.w.step == 0) {
        if (1 >= (int)s.w.cast.size()) { s.w.cast.resize(2); s.w.cast[1].seed = mix(s.w.seed, 77); }
        if (s.enter(1)) s.w.step = 1;
    }
    if (s.in(1)) {
        s.man(1, -.60f, .55f, HALF_PI).pose(clock > 24.0f ? ScenePose::Sulk : ScenePose::Quarrel).aim(.35f, 1.6f, .48f).hurry(3.2f).pair(s.w.seed, 0);
        if (clock > 32.0f) { s.leave(1).hurry(1.5f); s.w.step = 2; }
    }
    if (s.w.step == 2 && clock > 60.0f) { s.w.step = 0; clock = 0; }
    s.say(1, { "One minute! I was gone one minute!", "It's a fire hydrant? I thought it was art.", "My mother is ill. And my dog.", "You have a kind face." }, 5.0f);
    s.say(0, { "I only write them.", "The sign is behind you.", "Tell it to the judge, dear." }, 7.0f, 1);
}

void directPosters(SceneStage& s) {
    // One after another along the wall; each is there for good once it is up.
    const float each = 16.0f;
    const int n = (int)(s.t / each) % 4;
    const float u = wrap01(s.t / each);
    static const SceneThing kinds[3] = { SceneThing::PosterA, SceneThing::PosterB, SceneThing::PosterC };
    const int look = s.dice(1, 3);
    for (int i = 0; i <= 3; ++i) if (i < n || (i == n && u > .35f) || s.t > 4 * each) s.thing(kinds[(look + i / 2) % 3], -1.05f + .70f * (float)i, 1.55f, .012f, 0, 0, .02f * both(s.w.seed, (uint32_t)i));
    const float x = -1.05f + .70f * (float)n;
    s.thing(SceneThing::Bucket, x + .42f, 0, .40f);
    s.man(0, x, .92f, PI).pose(ScenePose::Paste).aim(x, 1.50f, .06f);
    const float look_ = s.cycle(9.0f, 3);
    s.man(1, 1.62f, 1.10f, look_ < .5f ? HALF_PI : -HALF_PI * .8f).act(look_ < .5f ? FolkAct::Pockets : FolkAct::Wait);
    s.say(1, { "Quicker.", "Somebody's coming. No. Dog.", "That one's crooked.", "Forty more after this." }, 11.0f);
}

void directSignLadder(SceneStage& s) {
    // A board with bulbs over a shop; one after another they are changed, and burn.
    const float u = s.t / 9.0f, y = 3.25f;
    const int now = 2 + (int)u % 5;                               // those one can reach from where the ladder stands
    for (int i = 0; i < 9; ++i) {
        const float x = -1.2f + .3f * (float)i;
        if (i < now || i > 6) s.thing(SceneThing::Bulb, x, y + .08f * std::sin((float)i), .10f);
    }
    const float x = -1.2f + .3f * (float)now, at = 0;
    s.thing(SceneThing::Ladder, at, 0, .62f);
    s.solid(at, .62f, .30f, .48f, 2.2f);
    // Up near the top, the face to the wall.
    s.man(0, at, 1.02f, PI).glued(1.40f).pose(ScenePose::OnLadder).aim(x, y, .20f);
    s.man(1, at + .10f, 1.42f, PI).pose(ScenePose::HoldLadder).aim(at, 2.6f, .7f);
    if (s.rnd(2) < .6f) s.man(2, -1.35f, 1.10f, 2.4f).pose(ScenePose::Point).aim(x, y, .1f);
    s.light(0, y, .5f, Vec3(1, .82f, .5f), 8.0f * (float)now, 6);
    s.say(1, { "Got it?", "Don't look down. Or do, I'm here.", "Left one's still dead.", "Lunch after the E." }, 12.0f);
}

void directSweeping(SceneStage& s) {
    // To and fro before his own door, to the last inch of it and no further.
    const float u = s.cycle(36.0f), x = u < .5f ? lerpf(-1.3f, 1.0f, 2 * u) : lerpf(1.0f, -1.3f, 2 * u - 1);
    const bool talk = s.cycle(47.0f, 2) > .72f;
    const float at = std::floor(x / .45f + .5f) * .45f;
    if (talk) s.man(0, .35f, .80f, HALF_PI).pose(ScenePose::Laugh).aim(1.3f, 1.6f, .8f);
    else s.man(0, at, .60f, .35f * std::sin(s.t * .4f)).act(FolkAct::Sweep);
    if (!talk && s.cycle(1.4f) < .5f) s.smoke(at + .1f, .02f, .95f, .22f, .10f, 2);
    if (s.rnd(4) < .7f) s.man(1, 1.35f, .78f, talk ? -HALF_PI : .2f).act(talk ? FolkAct::Talk : FolkAct::Cup).pair(s.w.seed, 1);
    s.say(0, { "Morning!", "From his side it blows to mine.", "Wet by noon, my knee says.", "How's your sister?" }, 13.0f);
    s.say(1, { "They're digging again on the avenue.", "Rent's up. Did you hear?" }, 19.0f, 1);
}

namespace {
constexpr float kFront = 2.34f;                      // from the pavement to the box
// The shutter over a shop's front, `open` 0 down .. 1 rolled up.
void shutter(SceneStage& s, float open) {
    s.thing(SceneThing::ShutterBox, 0, 2.37f, .03f);
    const float len = kFront * (1 - open);
    if (len < .03f) return;
    Mat4 m = matFromQuatPos(Quat::identity(), Vec3(0, kFront, .055f));
    for (int k = 0; k < 3; ++k) m.m[1][k] *= len;
    s.thingAt(SceneThing::Shutter, m);
}
}

void directShutterUp(SceneStage& s) {
    // Unlocks it on his knees, heaves it to his waist, and the pole does the rest.
    const float t = std::fmod(s.t, 70.0f);
    float open = 0;
    if (t < 6) s.man(0, .3f, .72f, PI).pose(ScenePose::Mend).aim(.3f, .12f, .12f);
    else if (t < 10) { open = .38f * smoothstep01((t - 6) / 3.5f); s.man(0, .1f, .60f, PI).pose(ScenePose::CarryEnd, std::max(.35f, kFront * open)); }
    else if (t < 19) { open = lerpf(.38f, .97f, smoothstep01((t - 11) / 7)); s.man(0, .1f, 1.05f, PI).pose(ScenePose::HookShutter).aim(.1f, kFront * open + .03f, .16f); }
    else { open = .97f; if (t < 40) s.man(0, .4f, .85f, .2f).act(t < 26 ? FolkAct::Stretch : FolkAct::Cup); else s.man(0, .35f * std::sin(s.t * .3f), .65f, 0).act(FolkAct::Sweep); }
    shutter(s, open);
    s.noise(CityVoiceKind::Clatter, 0, 1.8f, .1f, (t > 6 && t < 10) || (t > 11 && t < 18) ? .8f : 0.0f);
    if (t > 26) s.light(0, 1.9f, .4f, Vec3(1, .88f, .65f), 40, 6);
    s.say(0, { "Up you go.", "Every day heavier.", "Open! Nearly.", "Morning!" }, 14.0f);
}
void directShutterDown(SceneStage& s) {
    const float t = std::fmod(s.t, 80.0f);
    float open = .97f;
    if (t < 14) s.man(0, -.8f, .70f, .2f).act(FolkAct::Sweep);
    else if (t < 23) { open = lerpf(.97f, .40f, smoothstep01((t - 15) / 7)); s.man(0, .1f, 1.05f, PI).pose(ScenePose::HookShutter).aim(.1f, kFront * open + .03f, .16f); }
    else if (t < 28) { open = lerpf(.40f, 0, smoothstep01((t - 23.5f) / 2.5f)); s.man(0, .1f, .60f, PI).pose(ScenePose::CarryEnd, std::max(.35f, kFront * open)); }
    else if (t < 38) { open = 0; s.man(0, .3f, .72f, PI).pose(ScenePose::Mend).aim(.3f, .12f, .12f); }
    else { open = 0; s.man(0, .3f, .75f, .4f).act(t < 46 ? FolkAct::OnHips : FolkAct::Phone); if (t > 64) s.end(); }
    shutter(s, open);
    s.noise(CityVoiceKind::Clatter, 0, 1.8f, .1f, (t > 15 && t < 22) || (t > 23.5f && t < 26) ? .8f : 0.0f);
    if (t < 20) s.light(0, 1.9f, .4f, Vec3(1, .88f, .65f), 40, 6);
    s.say(0, { "That's that.", "Closed! Tomorrow at seven!", "Fourteen hours. And for what?" }, 16.0f);
}

void directRubbish(SceneStage& s) {
    // Bag after bag from the house to the kerb; the heap grows and stays until the lorry.
    const float each = 17.0f, u = wrap01(s.t / each);
    const int n = std::min((int)(s.t / each), 5);
    if (n > 0) s.thing(SceneThing::TrashPile, -.55f, 0, .42f, .1f, 0, 0, std::min(1.0f, .62f + .1f * (float)n));
    if (n > 2) s.thing(SceneThing::TrashBag, .45f, 0, .38f, 1.0f);
    if (n > 3) s.thing(SceneThing::TrashBag, 1.0f, 0, .42f, 2.4f);
    if (n > 0) s.solid(n > 2 ? -.1f : -.55f, .42f, n > 2 ? 1.15f : .68f, .30f, .7f);
    const bool brings = u < .45f && n < 5;
    // The house is across the pavement: only the kerb end of it is played in his own place.
    SceneCue c = s.man(0, brings ? .75f : 1.30f, brings ? .92f : .80f, brings ? PI : .5f);
    if (brings) { c.pose(ScenePose::CarryEnd, .62f); if (s.in(0)) s.thing(SceneThing::TrashBag, s.at(0).x, .12f, s.at(0).z - .30f, u * 2); }
    else c.act(n >= 5 ? FolkAct::OnHips : u < .7f ? FolkAct::Stretch : FolkAct::Phone);
    s.noise(CityVoiceKind::Clatter, .5f, .3f, .4f, u > .42f && u < .47f ? .35f : 0.0f);
    s.say(0, { "What do they eat up there?", "This one leaks. Of course it does.", "Bottles go on Thursday!" }, 15.0f);
}

void directHosing(SceneStage& s) {
    // Left, right, and away from whoever has decent shoes on.
    const float sweep = 1.3f * std::sin(s.t * .5f), x = -1.6f;
    const Vec3 from(-1.42f, 1.0f, .92f), to(.55f + sweep * .5f, .02f, .85f + .30f * std::cos(s.t * .5f));
    s.man(0, x, .62f, HALF_PI - .25f + .25f * std::sin(s.t * .5f)).pose(ScenePose::Hosing).aim(to.x, to.y, to.z);
    Vec3 nozzle = from;
    if (s.there(0)) { const SceneActor& a = s.who(0); const float f = wrapPi(a.yaw - s.site.yaw); nozzle = s.at(0) + Vec3(std::cos(f) * .16f + std::sin(f) * .42f, 1.0f * a.scale, -std::sin(f) * .16f + std::cos(f) * .42f); }
    // The jet falls in an arc; four lengths of it are enough for the eye.
    Vec3 was = nozzle;
    for (int i = 1; i <= 4; ++i) { const float k = (float)i / 4; Vec3 p = lerp(nozzle, to, k); p.y += .30f * 4 * k * (1 - k) * .5f; s.span(SceneThing::Jet, was, p, .018f + .012f * (float)i); was = p; }
    for (int i = 0; i < 5; ++i) { const float k = wrap01(s.t * 2.2f + .2f * (float)i); s.puff(to.x + .3f * k * std::cos((float)i * 2.1f), .05f + .22f * k * (1 - k) * 4, to.z + .25f * k * std::sin((float)i * 2.1f), Vec3(0, .5f, 0), .12f, .3f * (1 - k), true, k); }
    const Vec3 tap(-2.25f, .5f, .06f), low(-2.1f, .03f, .5f);
    s.span(SceneThing::Hose, tap, low, .03f); s.span(SceneThing::Hose, low, Vec3(x - .15f, .03f, .85f), .03f); s.span(SceneThing::Hose, Vec3(x - .15f, .03f, .85f), nozzle - Vec3(.05f, 0, 0), .03f);
    s.thing(SceneThing::Puddle, .6f, 0, .72f, 0, 0, 0, 1.0f);
    if (s.rnd(3) < .6f) s.man(1, 2.10f, .60f, -HALF_PI).act(s.cycle(13.0f, 1) < .5f ? FolkAct::OnHips : FolkAct::Cup);
    s.noise(CityVoiceKind::Vent, .5f, .2f, .8f, .35f);
    s.say(0, { "Careful, wet!", "Sorry, sorry.", "Five in the morning, every day but Sunday." }, 12.0f);
}

void directPainter(SceneStage& s) {
    for (float x : { -1.15f, 1.12f }) s.thing(SceneThing::Fence, x, 0, .32f);
    s.solid(0, .32f, 2.25f, .05f, 1.0f);
    const float along = s.cycle(90.0f), x = std::floor((-1.9f + 3.0f * along) / .2f) * .2f, up = .5f + .5f * std::sin(s.t * .55f);
    s.man(0, x, .88f, PI).pose(ScenePose::Paint).aim(x, lerpf(.35f, .95f, up), .36f);
    s.thing(SceneThing::WetPaint, 2.05f, 0, .75f, .2f);
    // Somebody has to touch it, to see whether it is.
    if (s.rnd(5) < .7f) {
        const float u = s.cycle(21.0f, 2);
        SceneCue c = s.man(1, 1.55f, .92f, PI);
        if (u < .3f) c.act(FolkAct::Gaze);
        else if (u < .45f) c.pose(ScenePose::Knock).aim(1.52f, .98f, .36f);
        else if (u < .7f) c.pose(ScenePose::Board, 0, SceneThing::Count).act(FolkAct::Phone);
        else c.act(FolkAct::OnHips);
    }
    s.say(0, { "It says wet. In yellow.", "Third coat since spring.", "Everybody touches it. Everybody." }, 15.0f);
    s.say(1, { "It's wet.", "Who'd have thought." }, 17.0f, 1);
}
}
} // namespace pm
