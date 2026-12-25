// What is eaten on the pavement: carts and their queues, fruit picked over, soup at night,
// bread before anybody is up.
#include "StreetScenesStage.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace streetscene {
namespace {
// Those who have been served: to a place of their own with it, eaten there, and away.
struct Table { const Vec3* spots; int count; SceneThing food; ScenePose how; float eats, stays; };

// First come, first served, at the front of a queue along x; then as Table says. Gives back how
// far the one at the front has got, 0..1, for whoever serves.
float trade(SceneStage& s, int first, int n, float x, float z, float dx, float serve, const Table& t) {
    const int done = s.queue(first, n, x, z, dx, 0, serve, PI);
    if (done >= 0) {
        SceneActor& a = s.who(done);
        // A free place to eat, or else it is eaten on the way.
        int spot = -1;
        for (int k = 0; k < t.count && spot < 0; ++k) {
            bool taken = false;
            for (int j = first; j < first + n; ++j) taken |= s.in(j) && s.who(j).step == 1 && s.who(j).spot == k;
            if (!taken) spot = k;
        }
        if (spot >= 0 && unit(a.seed, 60) < t.stays) { a.step = 1; a.spot = spot; a.clock = 0; }
        else s.leave(done).with(t.food).pose(ScenePose::Offering);
    }
    float front = 0;
    for (int i = first; i < first + n; ++i) if (s.in(i)) {
        SceneActor& a = s.who(i);
        if (a.step == 0) { front = std::max(front, a.clock); continue; }
        const Vec3 p = t.spots[a.spot];
        s.man(i, p.x, p.z, p.y).pose(t.how, 0, t.food);
        if (a.arrived()) a.clock += s.dt;
        if (a.clock > t.eats * (.7f + .6f * unit(a.seed, 61))) s.leave(i);
    }
    return saturate(front / serve);
}
// The hand that gives goes out in the last third of a serving.
float handOver(float front) { return smoothstep01((front - .62f) / .12f) * smoothstep01((1.02f - front) / .08f); }
}

void directHotDogs(SceneStage& s) {
    s.thing(SceneThing::HotDogCart, .1f, 0, .98f);
    s.solid(.1f, .98f, .98f, .34f, 1.0f);
    s.man(0, .25f, .33f, 0);
    static const Vec3 spots[4] = { { -1.55f, .6f, 1.30f }, { -2.35f, 1.3f, 1.05f }, { -2.20f, 2.0f, .42f }, { -2.75f, -1.2f, .75f } };
    const float f = trade(s, 1, 7, .15f, 1.62f, .62f, 6.5f, { spots, 4, SceneThing::HotDog, ScenePose::Eat, 17.0f, .72f });
    const float give = handOver(f);
    s.man(0, .25f, .33f, 0).pose(give > .02f || f > .5f ? ScenePose::Serve : ScenePose::Grill, give, SceneThing::HotDog).aim(give > .02f ? .15f : -.25f, 1.05f, .95f);
    s.smoke(-.30f, 1.15f, .95f, .22f, .16f, 4, true);
    s.noise(CityVoiceKind::Steam, 0, 1, 1, .20f);
    s.say(0, { "Mustard? Onions?", "Next!", "Two for five!", "Hot dogs, get them hot!", "Everything on it?" }, 9.0f);
    s.say(2, { "Is it always this slow?", "Extra onions for me.", "I have a train at ten past." }, 23.0f, 1);
    s.light(.1f, 2.1f, 1.0f, Vec3(1, .80f, .50f), 60, 7);
    s.offer(0, "buy a hot dog, 3 dollars", -.6f, 1.75f, -3, 12, "Mustard all over. Good, though.");
}

void directHalal(SceneStage& s) {
    s.thing(SceneThing::HalalCart, 0, 0, .80f);
    s.solid(0, .72f, 1.40f, .60f, 2.4f);
    s.man(0, .25f, .62f, 0).glued(.25f);
    static const Vec3 spots[5] = { { -2.0f, .9f, 1.55f }, { -2.75f, 1.2f, 1.1f }, { -2.05f, 1.9f, .55f }, { -2.95f, .4f, .45f }, { -2.9f, 1.6f, 1.75f } };
    const float f = trade(s, 1, 7, -.1f, 1.78f, .60f, 9.0f, { spots, 5, SceneThing::FoamBox, ScenePose::EatBox, 24.0f, .80f });
    const float give = handOver(f);
    s.man(0, .25f, .62f, 0).glued(.25f).pose(give > .02f ? ScenePose::Serve : ScenePose::Grill, give, SceneThing::FoamBox).aim(give > .02f ? .1f : .55f, 1.42f, 1.15f);
    s.smoke(.6f, 1.9f, .9f, .32f, .20f, 5, true);
    s.noise(CityVoiceKind::Steam, .4f, 1.3f, .8f, .30f);
    s.noise(CityVoiceKind::Murmur, -2.2f, 1.6f, 1.2f, .16f);
    s.say(0, { "White sauce? Red sauce?", "Hot sauce is hot, my friend.", "Lamb over rice, six!", "Who is next, please?" }, 10.0f);
    s.say(3, { "Best rice in town, I'm telling you.", "I come from uptown for this.", "The other corner is a fake." }, 21.0f, 1);
    s.light(0, 1.9f, 1.4f, Vec3(1, .92f, .72f), 130, 10);
    s.offer(0, "buy rice and lamb, 6 dollars", -.9f, 1.9f, -6, 30, "The white sauce. Nobody knows what is in it.");
}

void directCoffee(SceneStage& s) {
    s.thing(SceneThing::CoffeeCart, -.2f, 0, .72f);
    s.solid(-.2f, .64f, 1.20f, .52f, 2.4f);
    s.man(0, .05f, .56f, 0).glued(.25f);
    const int done = s.queue(1, 7, -.25f, 1.60f, .56f, 0, 3.4f, PI);
    // Nobody stays: a cup, a bag, off at a trot.
    if (done >= 0) { const int side = unit(s.who(done).seed, 5) < .5f ? -1 : 1; SceneCue c = s.leave(done, side); c.carry(FolkCarry::Cup).hurry(1.55f); c.a.pose = ScenePose::Act; }
    float f = 0;
    for (int i = 1; i < 8; ++i) if (s.in(i) && s.who(i).step == 0) f = std::max(f, s.who(i).clock / 3.4f);
    s.man(0, .05f, .56f, 0).glued(.25f).pose(ScenePose::Serve, handOver(f), SceneThing::Bread).aim(-.2f, 1.4f, 1.1f);
    s.smoke(.35f, 1.6f, .7f, .16f, .18f, 3, true);
    s.noise(CityVoiceKind::Steam, .3f, 1.3f, .6f, .22f);
    s.say(0, { "Light and sweet?", "Same as always?", "Milk, no sugar. Next!", "One dollar, thank you, next!" }, 5.5f);
    s.say(2, { "Black, two sugars, and hurry.", "Large. Larger than that." }, 14.0f, 1);
    s.light(-.2f, 1.9f, 1.2f, Vec3(1, .93f, .78f), 110, 9);
    s.offer(0, "buy a coffee, 1 dollar", -.9f, 1.75f, -1, 6, "Hot, strong and mostly in the cup.");
}

void directChestnuts(SceneStage& s) {
    s.thing(SceneThing::ChestnutCart, 0, 0, .85f);
    s.solid(0, .85f, .50f, .36f, 1.0f);
    s.man(0, -.05f, .28f, 0);
    static const Vec3 spots[2] = { { -1.15f, .7f, 1.15f }, { 1.35f, -.8f, .70f } };
    const float f = trade(s, 1, 3, .0f, 1.47f, .62f, 8.0f, { spots, 2, SceneThing::PaperCone, ScenePose::Eat, 16.0f, .55f });
    // Somebody who buys nothing and only warms his hands.
    s.man(4, -.82f, .72f, HALF_PI).pose(ScenePose::WarmHands).aim(-.1f, .95f, .85f);
    const float give = handOver(f);
    s.man(0, -.05f, .28f, 0).pose(give > .02f ? ScenePose::Serve : ScenePose::Grill, give, SceneThing::PaperCone).aim(give > .02f ? 0 : .22f, 1.0f, .82f);
    s.smoke(.2f, 1.1f, .85f, .26f, .22f, 5);
    s.say(0, { "Chestnuts! Hot chestnuts!", "Mind, they are hot.", "A bag for four." }, 8.0f);
    s.light(.2f, 1.0f, .9f, Vec3(1, .45f, .14f), 26, 5);
    s.offer(0, "buy a bag of chestnuts, 4 dollars", .55f, 1.5f, -4, 9, "Your fingers are warm again.");
}

void directIces(SceneStage& s) {
    s.thing(SceneThing::IceTrike, .1f, 0, .90f);
    s.solid(.1f, .88f, .80f, .32f, 1.0f);
    s.man(0, .35f, .34f, 0);
    static const Vec3 spots[3] = { { -1.25f, .6f, 1.25f }, { -1.35f, 1.6f, .45f }, { 1.45f, -1.0f, .8f } };
    const float f = trade(s, 1, 5, .1f, 1.46f, .52f, 5.5f, { spots, 3, SceneThing::IceCone, ScenePose::Eat, 15.0f, .75f });
    // Mostly children; every third is somebody's grandfather.
    for (int i = 1; i < 6; ++i) if (s.in(i) && unit(s.who(i).seed, 4) < .66f) SceneCue(s.who(i)).scale(.66f + .14f * unit(s.who(i).seed, 8));
    s.man(0, .35f, .34f, 0).pose(ScenePose::Serve, handOver(f), SceneThing::IceCone).aim(.1f, 1.15f, 1.3f);
    s.noise(CityVoiceKind::Playground, 0, 1.2f, 1.4f, .14f);
    s.say(0, { "Lemon, cherry, coconut!", "Ices! Cold ices!", "One scoop or two?" }, 8.0f);
    s.say(1, { "Cherry! No, lemon! No, cherry!", "Can I have two?" }, 13.0f, 1);
    s.offer(0, "buy an ice, 2 dollars", -.5f, 1.55f, -2, 6, "Lemon. It hurts behind the eyes, as it should.");
}

void directFruit(SceneStage& s) {
    s.thing(SceneThing::FruitStand, 0, 0, .02f);
    s.solid(0, .56f, 1.95f, .52f, 1.2f);
    // The owner beside his fruit, his boy with the crates.
    const float weigh = s.cycle(13.0f);
    s.man(0, 2.22f, .72f, weigh < .6f ? 0.0f : -HALF_PI).act(weigh < .35f ? FolkAct::ArmsFolded : FolkAct::OnHips);
    const float carry = s.cycle(26.0f, 1);
    const bool full = carry < .42f;
    s.man(1, full ? -2.25f : -2.30f, full ? .55f : 1.35f, full ? HALF_PI : 0.0f).pose(ScenePose::CarryBox, 0, SceneThing::Carton).hurry(.8f);
    if (carry > .5f && carry < .96f) s.man(1, -2.25f, .60f, HALF_PI).pose(ScenePose::Pick, 0, SceneThing::Orange).aim(-1.7f, .75f, .60f);
    for (int k = 0; k < 4; ++k) {
        const int i = 2 + k;
        if (i < (int)s.w.cast.size() && !s.in(i) && !(s.cycle(17.0f, 5u + (uint32_t)k) < .03f && s.enter(i))) continue;
        // Along the stand, from one heap to the next.
        const float x0 = -1.35f + .90f * (float)k;
        SceneCue c = s.man(i, x0, 1.45f, PI);
        const float at = clampf(x0 + .26f * (float)(c.a.step % 3 - 1), -1.6f, 1.6f);
        c = s.man(i, at, 1.45f, PI);
        c.pose(ScenePose::Pick, 0, (c.a.step + k) % 2 ? SceneThing::Orange : SceneThing::Count).aim(at + .1f, .72f, .90f);
        c.a.clock += s.dt;
        if (c.a.clock > 9.0f) { c.a.clock = 0; ++c.a.step; }
        if (c.a.step > 4 + (int)(4 * unit(c.a.seed, 9)) && s.in(i)) s.leave(i).pose(ScenePose::HugBag);
    }
    s.say(0, { "Don't squeeze them, please.", "Mangoes, three for two!", "Sweet as sugar, try one.", "Peaches from this morning!" }, 9.0f);
    s.say(3, { "Are these ripe?", "Yesterday they were cheaper." }, 19.0f, 1);
    s.noise(CityVoiceKind::MarketCall, 2.2f, 1.6f, .7f, .30f);
    s.light(0, 2.3f, 1.0f, Vec3(1, .88f, .62f), 80, 8);
    s.offer(0, "buy an apple, 1 dollar", 1.55f, 1.75f, -1, 5, "Sour, and cold from the night.");
}

void directTamales(SceneStage& s) {
    s.thing(SceneThing::TamaleCart, -.25f, 0, .72f);
    s.solid(-.25f, .72f, .30f, .26f, .9f);
    s.man(0, -1.0f, .65f, HALF_PI);
    const int done = s.queue(1, 4, .40f, .78f, .60f, 0, 7.0f, -HALF_PI);
    if (done >= 0) s.leave(done).with(SceneThing::HotDog).pose(ScenePose::Offering);
    float f = 0;
    for (int i = 1; i < 5; ++i) if (s.in(i) && s.who(i).step == 0) f = std::max(f, s.who(i).clock / 7.0f);
    s.man(0, -1.0f, .65f, HALF_PI).pose(ScenePose::Serve, handOver(f), SceneThing::PaperCone).aim(.3f, 1.2f, .75f).scale(.90f);
    s.smoke(-.25f, 1.0f, .72f, .24f, .22f, 5, true);
    s.say(0, { "Pork, cheese, sweet corn!", "Good morning, my love. Two?", "Careful, it's hot." }, 8.0f);
    s.say(2, { "One for me, five for the boys upstairs.", "I smelled it from the station." }, 17.0f, 1);
    s.offer(0, "buy a tamale, 2 dollars", .3f, 1.30f, -2, 14, "Corn and steam. It holds until noon.");
}

void directSoup(SceneStage& s) {
    s.thing(SceneThing::SoupTable, -.6f, 0, .92f);
    s.solid(-.6f, .92f, .92f, .34f, .9f);
    // Two behind the table against the wall; the line passes in front of it.
    s.man(0, -.95f, .34f, 0).pose(ScenePose::Ladle).aim(-.62f, .95f, .85f);
    s.man(1, -.15f, .34f, 0);
    const int done = s.queue(2, 7, -.55f, 1.55f, .60f, 0, 7.5f, PI);
    static const Vec3 spots[3] = { { -2.2f, 1.2f, .42f }, { -2.9f, .9f, .45f }, { -3.1f, 1.4f, 1.35f } };
    if (done >= 0) {
        bool taken[3] = {};
        for (int j = 2; j < 9; ++j) if (s.in(j) && s.who(j).step == 1) taken[s.who(j).spot] = true;
        int free_ = -1;
        for (int k = 0; k < 3; ++k) if (!taken[k]) free_ = k;
        if (free_ >= 0) { s.who(done).step = 1; s.who(done).spot = free_; s.who(done).clock = 0; } else s.leave(done).pose(ScenePose::Offering, 0, SceneThing::Bowl);
    }
    float f = 0;
    for (int i = 2; i < 9; ++i) if (s.in(i)) {
        SceneActor& a = s.who(i);
        if (a.step == 0) { f = std::max(f, a.clock / 7.5f); continue; }
        s.man(i, spots[a.spot].x, spots[a.spot].z, spots[a.spot].y).pose(ScenePose::Eat, 0, SceneThing::Bread);
        a.clock += s.dt;
        if (a.clock > 26) s.leave(i);
    }
    s.man(1, -.15f, .34f, 0).pose(ScenePose::Serve, handOver(f), SceneThing::Bowl).aim(-.45f, 1.1f, 1.3f);
    s.man(9, 1.15f, .55f, .5f).pose(ScenePose::CarryBox, 0, SceneThing::Carton);
    s.smoke(-.9f, 1.15f, .9f, .25f, .22f, 4, true);
    s.say(0, { "Careful, it's hot.", "There's enough for everybody.", "Bread as well?" }, 9.0f);
    s.say(4, { "God bless you.", "Cold tonight.", "Is that barley?" }, 16.0f, 1);
    s.light(-.6f, 1.5f, .9f, Vec3(1, .70f, .38f), 45, 7);
    s.offer(0, "help carry the bread, for nothing", .75f, 1.60f, 0, 0, "Thank you. Come again tomorrow, we never have enough hands.");
    s.offer(1, "give 5 dollars for the soup", .10f, 1.70f, -5, 0, "That is twenty bowls. Thank you.");
}

void directBakery(SceneStage& s) {
    // A rack rolls up to the door; the baker's man takes it in an armful at a time.
    const float u = s.cycle(22.0f);
    const bool inside = u > .62f && u < .82f;
    s.door(0, 1.0f);
    s.thing(SceneThing::BreadRack, 1.05f, 0, .62f, .25f);
    s.solid(1.05f, .62f, .30f, .27f, 1.6f);
    if (inside) s.man(0, 0, .45f, PI).pose(ScenePose::CarryBox, 0, SceneThing::Carton);
    else if (u >= .82f) s.man(0, .35f, 1.10f, HALF_PI * .8f).pose(ScenePose::Pick, 0, SceneThing::Bread).aim(.85f, 1.1f, .8f);
    else s.man(0, .45f, .95f, HALF_PI * .8f).pose(ScenePose::Pick, 0, SceneThing::Bread).aim(.95f, u < .3f ? 1.35f : .85f, .75f);
    s.man(1, -1.15f, .65f, .9f).act(s.cycle(31.0f, 3) < .5f ? FolkAct::Cup : FolkAct::Talk).pair(mix(s.w.seed, 9), 0);
    if (s.rnd(12) < .6f) s.man(2, -.72f, 1.10f, -2.25f).act(FolkAct::Talk).pair(mix(s.w.seed, 9), 1);
    s.noise(CityVoiceKind::Clatter, 1.0f, .8f, .6f, u > .62f && u < .66f ? .4f : 0.0f);
    s.say(1, { "Forty white, twenty rye.", "You're early.", "Leave the rolls by the oven." }, 11.0f);
    s.light(0, 1.9f, .5f, Vec3(1, .80f, .50f), 70, 7);
    s.offer(0, "buy a warm roll, 1 dollar", 1.05f, 1.25f, -1, 8, "Still warm. The whole street smells of it.");
}
}
} // namespace pm
