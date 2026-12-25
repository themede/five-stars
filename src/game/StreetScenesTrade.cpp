// Those who sell from a table, a rail or a bucket, shine a shoe, show the moon.
#include "StreetScenesStage.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace streetscene {
namespace {
// Somebody who stops at a stall, looks through it, buys or does not, and goes; then the next.
// `x` is where, `look` what the hands do. True while there is somebody.
bool shopper(SceneStage& s, int i, float x, float z, float face, ScenePose look, SceneThing in, const Vec3& aim, float time, FolkCarry away) {
    if (i < (int)s.w.cast.size() && !s.in(i)) { if (!(s.cycle(11.0f, 40u + (uint32_t)i) < .05f && s.enter(i))) return false; }
    SceneCue c = s.man(i, x, z, face);
    c.pose(look, 0, in).aim(aim.x, aim.y, aim.z);
    if (c.there()) c.a.clock += s.dt;
    if (c.a.clock > time * (.6f + .9f * unit(c.a.seed, 12)) && s.in(i)) { s.leave(i).carry(unit(c.a.seed, 13) < .5f ? away : FolkCarry::Free); return false; }
    return true;
}
}

void directShine(SceneStage& s) {
    s.thing(SceneThing::ShineStand, -.35f, 0, .55f);
    s.solid(-.35f, .50f, .44f, .48f, 1.2f);
    // The customer climbs up, reads, gets down and walks off shining.
    SceneCue c = s.man(0, -.35f, .42f, 0);
    if (s.in(0)) {
        c.glued(0).act(FolkAct::SitPaper).seat(1.02f).rest(.60f);
        c.a.clock += s.dt;
        if (c.a.clock > 48.0f) { SceneActor& a = s.who(0); a.pos = s.site.p(-.35f, 0, 1.35f); a.feet.place(a.pos, a.yaw, a.scale, a.seed); s.leave(0); }
    } else if (s.enter(0)) { SceneActor& a = s.who(0); a.step = 1; }
    if (s.in(0) && s.who(0).step == 1) {                       // still on the pavement: up to the steps first
        SceneActor& a = s.who(0);
        s.man(0, -.35f, 1.38f, PI).act(FolkAct::Stand);
        a.clock = 0;
        if (a.arrived()) a.step = 0;
    }
    const bool busy = s.in(0) && s.who(0).step == 0;
    s.thing(SceneThing::Stool, -.35f, 0, 1.36f, 0, 0, 0, .62f);
    if (busy) s.man(1, -.35f, 1.36f, PI).pose(ScenePose::ShineShoes).seat(.29f).aim(-.35f, .68f, .92f);
    else s.man(1, .45f, 1.15f, 0).act(FolkAct::OnHips);
    s.thing(SceneThing::ToolBag, .35f, 0, .35f, .4f);
    if (s.rnd(3) < .6f) s.man(2, 1.05f, .40f, -.2f).act(FolkAct::Paper);
    s.say(1, { "Shine! Get your shine!", "You're walking on a disgrace, sir.", "Other foot, please.", "Look at that. You could shave in it." }, 9.0f);
    s.offer(0, "have your shoes shined, 8 dollars", .30f, 1.45f, -8, 0, "They have not looked like this since the shop.");
}

void directNews(SceneStage& s) {
    s.thing(SceneThing::NewsStack, .55f, 0, .45f);
    s.solid(.55f, .45f, .42f, .26f, .7f);
    const float cry = s.cycle(7.0f);
    s.man(0, -.25f, .55f, .5f * std::sin(s.t * .25f)).pose(cry < .45f ? ScenePose::Hail : ScenePose::Offering, 0, SceneThing::FoldedPaper);
    for (int i = 1; i < 4; ++i) {
        if (i < (int)s.w.cast.size() && !s.in(i)) { if (!(s.cycle(9.0f, 20u + (uint32_t)i) < .04f && s.enter(i))) continue; }
        SceneCue c = s.man(i, .10f - .55f * (float)(i - 1), 1.02f, PI);
        if (c.a.step == 0) { c.act(FolkAct::Stand); if (c.there()) c.a.clock += s.dt; if (c.a.clock > 2.4f + (float)i) c.a.step = unit(c.a.seed, 3) < .4f ? 1 : 2; }
        // One in three cannot wait and reads it on the spot.
        else if (c.a.step == 1) { s.man(i, i == 1 ? -1.50f : i == 2 ? -.95f : 1.35f, i == 3 ? .55f : .36f, .3f).act(FolkAct::Paper); c.a.clock += s.dt; if (c.a.clock > 32) c.a.step = 2; }
        else if (s.in(i)) s.leave(i).carry(FolkCarry::Paper).hurry(1.4f);
    }
    s.say(0, { "Bell! Evening Bell!", "Mayor says no! Read all about it!", "Bridge toll goes up again!", "Late edition, late edition!", "Twins win in the ninth!" }, 7.0f);
    s.noise(CityVoiceKind::MarketCall, -.25f, 1.7f, .6f, cry < .4f ? .32f : .0f, 1);
    s.offer(0, "buy a paper, 1 dollar", -.2f, 1.15f, -1, 0, "\"Mayor says no.\" Page two: to what.");
}

void directBooks(SceneStage& s) {
    s.thing(SceneThing::BookTable, -.4f, 0, .55f);
    s.solid(-.4f, .55f, 1.30f, .36f, .8f);
    s.thing(SceneThing::FoldChair, 1.45f, 0, .45f, .15f);
    s.man(0, 1.45f, .42f, .15f).act(s.cycle(40.0f, 2) < .7f ? FolkAct::SitBook : FolkAct::SitDrink).seat(.45f);
    for (int k = 0; k < 4; ++k) {
        const float x = -1.45f + .72f * (float)k;
        const bool reads = unit(mix(s.w.seed, (uint32_t)k), (uint32_t)(s.t / 15.0f) + 3u * (uint32_t)k) < .55f;
        shopper(s, 1 + k, x, 1.28f, PI, reads ? ScenePose::Browse : ScenePose::Pick, SceneThing::Count, Vec3(x + .05f, .95f, .72f), 40.0f, FolkCarry::Bag);
    }
    s.say(0, { "Three for five.", "That one has no last page. I tell everybody.", "I've read them all. Twice.", "It's raining on page forty, you'll like it." }, 13.0f);
    s.say(2, { "I had this as a child.", "Somebody wrote in it: to Rose, forever." }, 24.0f, 1);
    s.offer(0, "buy a book, 2 dollars", .55f, 1.42f, -2, 0, "\"Tides of the Upper Bay\". Somebody underlined half of it.");
}

void directFlowers(SceneStage& s) {
    s.thing(SceneThing::FlowerStand, -.3f, 0, .50f);
    s.solid(-.3f, .50f, 1.05f, .40f, .9f);
    const float wrap = s.cycle(16.0f);
    s.man(0, 1.30f, .55f, -.9f).pose(wrap < .5f ? ScenePose::Pick : ScenePose::Offering, 0, wrap < .5f ? SceneThing::Count : SceneThing::Bouquet).aim(.65f, .70f, .85f);
    // He cannot choose; she tells him which.
    shopper(s, 1, .55f, 1.28f, PI, ScenePose::Pick, SceneThing::Bouquet, Vec3(.4f, .75f, .75f), 26.0f, FolkCarry::Paper);
    shopper(s, 2, -.55f, 1.30f, PI, ScenePose::Pick, SceneThing::Count, Vec3(-.6f, .70f, .75f), 30.0f, FolkCarry::Free);
    if (s.rnd(4) < .5f) shopper(s, 3, -1.55f, 1.15f, 2.2f, ScenePose::Offering, SceneThing::Bouquet, Vec3(-1, 1, .5f), 22.0f, FolkCarry::Free);
    s.puff(1.25f, .75f, .8f, Vec3(0, -.4f, 0), .10f, wrap > .9f ? .25f : 0.0f, true, .3f);
    s.say(0, { "Roses ten, carnations five.", "Is it an apology or a birthday?", "Cut the ends, sugar in the water.", "For her? Not the yellow ones." }, 10.0f);
    s.say(1, { "How many says sorry?", "Do lilies last?" }, 18.0f, 1);
    s.light(0, 1.9f, 1.0f, Vec3(1, .86f, .62f), 60, 7);
    s.offer(0, "buy a rose, 3 dollars", .05f, 1.45f, -3, 0, "One rose. Now you need somebody to give it to.");
}

void directSunglasses(SceneStage& s) {
    s.thing(SceneThing::GlassesRack, .1f, 0, .42f);
    s.solid(.1f, .42f, .68f, .30f, 1.6f);
    s.man(0, 1.20f, .50f, -.5f).act(s.cycle(17.0f) < .5f ? FolkAct::ArmsFolded : FolkAct::Talk).pair(s.w.seed, 0);
    shopper(s, 1, .15f, 1.08f, PI, ScenePose::TryGlasses, SceneThing::Count, Vec3(.1f, 1.6f, .4f), 20.0f, FolkCarry::Free);
    if (shopper(s, 2, -.55f, 1.02f, 2.6f, ScenePose::Pick, SceneThing::Glasses, Vec3(-.25f, 1.15f, .55f), 24.0f, FolkCarry::Free) && s.cycle(9.0f, 6) < .35f) s.man(2, -.55f, 1.02f, 1.75f).pose(ScenePose::Laugh).aim(.15f, 1.6f, 1.0f);
    if (s.rnd(5) < .5f) s.man(3, -1.30f, .75f, 1.2f).act(FolkAct::Phone);
    s.say(0, { "Ten dollars. For you, eight.", "Real glass! Almost!", "You look like a film star.", "Police stop here for these." }, 9.0f);
    s.say(2, { "No. Oh no.", "You look like my aunt.", "Those ones. Definitely those." }, 12.0f, 1);
    s.offer(0, "buy sunglasses, 8 dollars", .75f, 1.15f, -8, 0, "The whole city is brown now. It suits it.");
}

void directScarves(SceneStage& s) {
    s.thing(SceneThing::ScarfRail, -.1f, 0, .40f);
    s.solid(-.1f, .40f, .90f, .28f, 1.6f);
    s.man(0, 1.25f, .55f, -.4f).pose(ScenePose::Stamp);
    shopper(s, 1, -.55f, 1.05f, PI, ScenePose::Pick, SceneThing::Count, Vec3(-.5f, 1.2f, .5f), 24.0f, FolkCarry::Bag);
    shopper(s, 2, .35f, 1.05f, PI, ScenePose::Pick, SceneThing::Count, Vec3(.4f, 1.3f, .5f), 28.0f, FolkCarry::Bag);
    if (s.rnd(6) < .6f) s.man(3, -1.35f, .60f, 1.0f).act(FolkAct::Wait);
    s.smoke(1.25f, 1.55f, .75f, .10f, .12f, 1);
    s.say(0, { "Five each, wool, wool!", "Hats, gloves, scarves!", "Colder tomorrow, they say.", "Feel it. Go on, feel it." }, 8.0f);
    s.offer(0, "buy a scarf, 5 dollars", -.1f, 1.18f, -5, 3, "It scratches. It is warm.");
}

void directUmbrellas(SceneStage& s) {
    s.thing(SceneThing::UmbrellaBin, .45f, 0, .40f);
    s.solid(.45f, .40f, .22f, .22f, .6f);
    s.man(0, -.10f, .45f, .25f * std::sin(s.t * .3f)).pose(ScenePose::UmbrellaUp, 0, SceneThing::UmbrellaB);
    // Running in from the wet, out again dry.
    for (int i = 1; i < 5; ++i) {
        if (i < (int)s.w.cast.size() && !s.in(i)) { if (!(s.cycle(8.0f, 30u + (uint32_t)i) < .06f && s.enter(i))) continue; }
        SceneCue c = s.man(i, i % 2 ? .35f : -.40f, 1.0f, PI);
        c.pose(ScenePose::Shelter, 0, i % 2 ? SceneThing::FoldedPaper : SceneThing::Count).hurry(1.8f);
        if (i > 2) { c = s.man(i, i == 3 ? 1.25f : -1.25f, .75f, i == 3 ? -1.8f : 1.8f); c.pose(ScenePose::Shelter).hurry(1.8f); }
        if (c.there()) c.a.clock += s.dt;
        if (c.a.clock > 3.0f * (float)i && s.in(i)) s.leave(i).pose(ScenePose::UmbrellaUp, 0, i == 2 ? SceneThing::UmbrellaA : i % 2 ? SceneThing::UmbrellaC : SceneThing::UmbrellaB).hurry(1.3f);
    }
    s.say(0, { "Umbrella, umbrella, umbrella!", "Five dollars! Six if it gets worse!", "Very strong. One storm, guaranteed." }, 6.0f);
    s.offer(0, "buy an umbrella, 5 dollars", .3f, 1.15f, -5, 0, "It opens on the third try.");
}

void directMoon(SceneStage& s) {
    // The tube looks over the road and up; its eyepiece is on the side of the pavement.
    s.thing(SceneThing::Telescope, .2f, 0, .58f, PI, 0, 0, 1.25f);
    s.solid(.2f, .55f, .40f, .36f, 1.4f);
    s.thing(SceneThing::MoonBoard, -1.15f, 0, .50f, .35f);
    s.man(0, 1.10f, .85f, -1.1f).act(s.cycle(19.0f) < .6f ? FolkAct::Talk : FolkAct::Gaze).pair(s.w.seed, 0);
    const int done = s.queue(1, 4, .2f, 1.42f, -.62f, 0, 9.0f, PI);
    for (int i = 1; i < 5; ++i) if (s.in(i) && s.who(i).clock > .1f) { s.who(i).pose = ScenePose::LookUp; s.who(i).aim = Vec3(.2f, .92f, 1.16f); }
    if (done >= 0) s.leave(done);
    if (s.rnd(7) < .7f) s.man(5, 1.35f, .30f, -.6f).act(FolkAct::Gaze);
    s.say(0, { "The sharp edge is a mountain.", "That bright one? A planet, not a star.", "One dollar to leave the planet.", "Don't touch the tube, please." }, 9.0f);
    s.say(1, { "Oh.", "It's moving!", "Is that dust or a crater?" }, 11.0f, 1);
    s.light(-1.1f, .8f, .7f, Vec3(1, .85f, .55f), 10, 3);
    s.offer(0, "look at the moon, 1 dollar", -.35f, 1.10f, -1, 0, "Grey seas, a white rim, and it slides out of the glass while you look.");
}

void directFirs(SceneStage& s) {
    s.thing(SceneThing::TreeRow, -.45f, 0, .05f);
    s.solid(-.45f, .55f, 1.85f, .50f, 1.7f);
    // One tree goes into its net while two of them hold it.
    const float u = s.cycle(24.0f);
    s.thing(SceneThing::NetTree, 1.95f, .55f + .02f * std::sin(s.t * 3.0f) * (u < .5f ? 1.0f : 0.0f), .95f, .1f);
    s.man(0, 1.62f, .28f, .30f).pose(ScenePose::Mend).aim(1.92f, .70f, .55f);
    s.man(1, 2.02f, 1.70f, PI + .1f).pose(u < .6f ? ScenePose::CarryEnd : ScenePose::Pick, .75f).aim(1.95f, .72f, 1.4f);
    // The couple goes along the row and back.
    const int which = (int)(s.t / 9.0f) % 4;
    const float x = -1.75f + .75f * (float)(which == 3 ? 1 : which);
    s.man(2, x - .28f, 1.52f, PI + .15f).pose(ScenePose::Point).aim(x, 1.4f, .6f);
    s.man(3, x + .40f, 1.55f, PI - .35f).act(which % 2 ? FolkAct::ArmsFolded : FolkAct::Talk).pair(s.w.seed, 1);
    if (s.rnd(8) < .5f) s.man(4, x + .95f, 1.45f, PI).act(FolkAct::Gaze).scale(.68f);
    s.light(-.45f, 2.0f, .8f, Vec3(1, .82f, .52f), 90, 9);
    s.say(0, { "Forty-five, net included.", "Smell that. That's the mountains.", "How high is your ceiling? Really?" }, 11.0f);
    s.say(2, { "This one. It has a bald side for the wall.", "Bigger!", "Smaller." }, 9.0f, 1);
    s.say(3, { "It won't fit in the lift.", "You said that last year.", "That one leans." }, 9.0f, 2);
    s.offer(0, "buy a sprig of fir, 2 dollars", 1.05f, 1.55f, -2, 0, "Resin on your fingers until tomorrow.");
}

void directPalms(SceneStage& s) {
    s.thing(SceneThing::PalmTable, 0, 0, .55f);
    s.solid(0, .55f, .36f, .34f, .75f);
    s.thing(SceneThing::FoldChair, -.62f, 0, .52f, HALF_PI);
    s.thing(SceneThing::FoldChair, .62f, 0, .52f, -HALF_PI);
    s.man(0, -.62f, .52f, HALF_PI).pose(ScenePose::PalmRead).seat(.45f).aim(-.02f, .90f, .52f).pair(s.w.seed, 0);
    SceneCue c = s.man(1, .62f, .52f, -HALF_PI);
    if (s.in(1)) {
        c.pose(ScenePose::PalmRead).seat(.45f).aim(.02f, .92f, .54f).pair(s.w.seed, 1);
        c.a.clock += s.dt;
        if (c.a.clock > 60) s.leave(1);
    } else { s.enter(1); s.man(0, -.62f, .52f, .6f).act(FolkAct::Sit).seat(.45f); }
    if (s.rnd(9) < .6f) s.man(2, 1.15f, .95f, -2.2f).act(FolkAct::ArmsFolded);
    s.say(0, { "A long line. Long, and then a bend.", "You will cross water. The ferry counts.", "Somebody with a B. Or a D.", "Don't sign anything on a Thursday." }, 9.0f);
    s.say(1, { "How do you know that?", "And money?", "My mother said the same." }, 14.0f, 1);
    s.light(0, .95f, .6f, Vec3(1, .55f, .22f), 14, 4);
    s.offer(0, "have your palm read, 5 dollars", .15f, 1.20f, -5, 0, "You came from far away and you do not wait at crossings.");
}
}
} // namespace pm
