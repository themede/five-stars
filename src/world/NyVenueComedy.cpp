// NyVenueComedy.cpp - The Banana Skin: a ticket window on the street, a stair between posters,
// and under the pavement eighty seats, one microphone and a brick wall.
#include "NyVenueKit.h"

namespace pm { namespace nyven {
namespace {
const float kDown = -4.1f, kTopY = -.85f, kStageV = 26.4f;         // the cellar's floor and ceiling, the edge of the stage
const Vec3 kStageMid(6.0f, kDown + .36f, 27.8f), kLacquer(.05f, .035f, .03f), kGreenCloth(.05f, .16f, .11f), kPeel(.72f, .56f, .08f);

struct Seatings { float u, v, r; int chairs; };
const Seatings kTables[13] = { { 2.6f, 24.6f, .42f, 3 }, { 6.0f, 24.3f, .42f, 3 },  { 9.4f, 24.6f, .42f, 3 }, { 4.2f, 22.3f, .42f, 4 },
                               { 7.8f, 22.3f, .42f, 4 }, { 10.7f, 22.2f, .38f, 2 }, { 2.4f, 20.4f, .42f, 4 }, { 5.9f, 20.1f, .42f, 4 },
                               { 9.3f, 20.0f, .42f, 4 }, { 4.2f, 18.0f, .42f, 3 },  { 7.6f, 17.8f, .42f, 4 }, { 10.7f, 17.8f, .38f, 2 },
                               { 5.9f, 15.7f, .42f, 3 } };

void candleTable(VenueHouse& w, const Seatings& s, int i) {
    const Face f = w.stand(s.u, kDown, s.v, kToBack);
    NyPart& q = w.thing(f);
    Mesh &m = q.of(K::Metal), &c = q.of(K::Plaster);
    lathe(m, f.o, { { .26f, 0 }, { .24f, .03f }, { .03f, .05f }, { .03f, .70f } }, kBlack * 2.4f, 10);
    lathe(q.of(K::Wood), f.at(0, .70f, 0), { { s.r, 0 }, { s.r, .035f }, { 0, .035f } }, kLacquer * 2.4f, 14);
    lathe(m, f.at(0, .735f, 0), { { .05f, 0 }, { .06f, .05f }, { .045f, .09f }, { .04f, .09f }, { 0, .02f } }, kRed * 1.2f,
          9);    // a candle in red glass: its flame is moved
    solidOn(w.s, f, -.7f * s.r, .7f * s.r, 0, .73f, -.7f * s.r, .7f * s.r);
    for (int k = 0; k < s.chairs; ++k) {                           // all on the side away from the stage, or nearly
        const float a = PI + (s.chairs == 2 ? .9f : 1.75f) * ((float)k / (float)(s.chairs - 1) - .5f) * 2;
        const Vec3 d = f.r * std::sin(a) + f.n * std::cos(a),
                   look_ = normalize(w.h.at(kStageMid.x, 0, kStageMid.z) - Vec3(f.o.x + d.x * .78f, 0, f.o.z + d.z * .78f));
        const Face ch{ f.o + d * .78f, cross(look_, kUp), look_, 0 };
        chair(q, ch, Seat::Slat, kLacquer * 3);
        w.person(ch, 0, 0, Act::Sit, (i + k) % 5 == 0 ? "wiping his eyes" : (i + k) % 5 == 1 ? "arms crossed, not amused" : "laughing");
        glassAt(m, f.at(.62f * s.r * std::sin(a), .735f, .62f * s.r * std::cos(a)), .12f,
                (i + k) & 1 ? Vec3(.55f, .30f, .05f) : Vec3(.38f, .44f, .44f));
    }
    lathe(c, f.at(.5f * s.r, .735f, .2f), { { .05f, 0 }, { .08f, .035f }, { .06f, .01f }, { 0, .01f } }, kPaper, 8);
    if (i % 4 == 1)
        facing(c, kUp, f.at(-.3f, .738f, .05f), f.at(-.12f, .738f, .05f), f.at(-.12f, .738f, .28f), f.at(-.3f, .738f, .28f),
               kPaper);    // the bill, face down
}
void theStage(VenueHouse& w, int club) {
    const Face b = w.stand(6.0f, kDown, kStageV, kToFront);
    NyPart& q = w.h.form(6, 28);
    crate(q.of(K::Varnished), b, -3.6f, 3.6f, 0, .36f, -3.0f, 0, kWalnut * 1.5f, kNoFoot);
    w.s.solid(2.4f, 9.6f, kDown, kDown + .18f, kStageV - .3f, 29.4f, Surface::Wood);
    w.s.solid(2.4f, 9.6f, kDown + .18f, kDown + .36f, kStageV, 29.4f, Surface::Wood);
    crate(q.of(K::Varnished), b, -3.6f, 3.6f, 0, .18f, 0, .3f, kWalnut * 1.2f, kNoFoot);
    bar(q.of(K::Bronze), b, -3.6f, 3.6f, .30f, .36f, 0, .02f, kBrass, 0);
    // The wall every joke is told against: loose bricks standing out of it.
    const Face k = w.wallOf(club, 2);
    Mesh& br = w.h.form(6, 29).of(K::Brick);
    Dice g(19);
    for (int r = 0; r < 34; ++r) for (int i = 0; i < 26; ++i) if (g.chance(.34f)) {
        const float x = w.x(club, 2, 9.4f) - .27f * (float)i - (r & 1 ? .13f : 0), y = .40f + .082f * (float)r;
        if (y < 3.1f) bar(br, k, x - .25f, x - .01f, y, y + .07f, 0, g.in(.008f, .03f), kBrick * g.in(.7f, 1.3f), kNoFoot);
    }
    neon(w.h.things.at(k.at(5.5f, 0, 0)), k, w.x(club, 2, 6.0f), 2.05f, .52f, "BANANA SKIN", .07f, kNeonGold, .12f);
    {   // the peel under the name
        const Vec3 c = k.at(w.x(club, 2, 6.0f), 1.80f, .08f);
        for (int s = -1; s <= 1; ++s) for (int i = 0; i < 6; ++i) {
            auto at = [&](float t) { return c + k.r * ((float)s * (.10f + .75f * t)) + kUp * (s ? .12f - .55f * t * t + .1f * t : .15f - .45f * t); };
            rod(w.h.things.at(c).glow, at((float)i / 6), at((float)(i + 1) / 6), .02f, .02f, kNeonGold, 6);
        }
    }
    microphone(w, w.stand(kStageMid.x, kStageMid.y, kStageMid.z - .5f, kToFront), 1.45f);
    const Face st = w.stand(kStageMid.x + .75f, kStageMid.y, kStageMid.z - .2f, kToFront);
    chair(w.thing(st), st, Seat::Stool, kLacquer * 3);
    glassAt(w.thing(st).of(K::Metal), st.at(.05f, .76f, .04f), .13f, Vec3(.40f, .46f, .48f));
    w.person(kStageMid.x, kStageMid.y, kStageMid.z, kToFront, Act::Stand, "telling the one about his mother");
    look(w, w.stand(kStageMid.x - 1.0f, kStageMid.y, kStageMid.z - .3f, kToBack), 0, 0, "Everybody is waiting for you to be funny");
    for (float s : { -1.0f, 1.0f }) {
        const Face p = w.stand(6 + 4.5f * s, kDown, 27.0f, kToFront);
        speaker(w, shifted(p, 0, 0, 1.5f), 0, 0, .55f, .9f, .5f, 2);
        crate(w.thing(p).of(K::Wood), p, -.3f, .3f, 0, 1.5f, 0, .5f, kLacquer * 2.4f, kNoFoot);
        solidOn(w.s, p, -.3f, .3f, 0, 1.5f, 0, .5f);
        curtain(w.h.form(6, 28).of(K::Velvet), w.stand(6 + 3.55f * s, kDown, 29.2f, s < 0 ? kToRight : kToLeft), -.1f, 1.4f, .36f, 3.1f, .02f, .08f,
                .22f, kRed * .8f, true);
    }
    spotlight(w, w.h.at(6.0f, kTopY - .25f, 19.6f), w.h.at(kStageMid.x, kDown + 1.6f, kStageMid.z), Vec3(1.0f, .90f, .70f), 1.2f);
    for (float u : { 3.4f, 8.6f })
        spotlight(w, w.h.at(u, kTopY - .25f, 23.0f), w.h.at(kStageMid.x, kDown + 1.4f, kStageMid.z),
                  u < 5 ? Vec3(1.0f, .55f, .4f) : Vec3(.5f, .65f, 1.0f), .9f);
    {   // the clock only he can see: the light over it goes red (moves)
        const Face c = w.stand(6.0f, kDown, 15.0f, kToBack);
        crate(w.h.form(6, 15).of(K::Enamel), c, -.35f, .35f, 2.72f, 3.0f, -.06f, 0, kBlack * 1.6f, 0);
        for (float x : { -.25f, .25f })
            rod(w.h.form(6, 15).of(K::Metal), c.at(x, 3.0f, -.03f), c.at(x, kTopY - kDown, -.03f), .012f, .012f, kSteelDark, 5);
        written(w.h.form(6, 15).glow, c, -.08f, 2.79f, .14f, .4f, "0 45", .008f, kNeonRed);
    }
}
void cellarBar(VenueHouse& w, int club) {
    const Face l = shifted(w.wallOf(club, 3), w.x(club, 3, 15.6f), 2.0f);
    BarLook b;
    b.body = kGreenCloth * 1.6f; b.top = kLacquer * 2; b.seat = kLeather * 1.4f; b.stools = 4; b.taps = 4;
    barCounter(w, l, -2.0f, 2.0f, b, "drying a glass, listening");
    serve(w, l, .6f, .85f, NyUse::Shop, (int)ShopKind::Bar, "The Banana Skin bar");
    NyPart& q = w.thing(l);
    crate(q.of(K::Wood), l, -2.0f, 2.0f, 2.55f, 2.62f, -.7f, .1f, kLacquer * 3, 0);
    for (int i = 0; i < 14; ++i) {
        const Vec3 o = l.at(-1.85f + .285f * (float)i, 2.55f, -.3f);
        lathe(q.of(K::Chrome), o, { { .035f, 0 }, { .035f, -.01f }, { .006f, -.02f }, { .006f, -.10f }, { .045f, -.16f }, { .035f, -.24f } }, kChrome,
              7);
    }
    for (float x : { -1.3f, 0.0f, 1.3f })
        dish(w, inPlan(w.s.plan, l.at(x, 0, -.2f)).x, kTopY, inPlan(w.s.plan, l.at(x, 0, -.2f)).z, x == 0 ? 60.0f : 0.0f, kGreenCloth, .55f);
}
void faces(VenueHouse& w, int club) {
    // Everybody who ever got a laugh here, in a frame on the wall.
    for (int side = 0; side < 2; ++side) {
        const Face f = w.wallOf(club, side ? 1 : 3);
        NyPart& q = w.h.things.at(f.at(w.x(club, side ? 1 : 3, 21), 0, 0));
        Dice g(41u + (uint32_t)side);
        for (int i = 0; i < 18; ++i) {
            const float v = 18.6f + .82f * (float)(i / 2), x = w.x(club, side ? 1 : 3, v), y = 1.25f + .66f * (float)(i % 2), h = .24f;
            crate(q.of(K::Wood), f, x - .21f, x + .21f, y, y + .54f, 0, .025f, kLacquer * (i % 3 ? 2.0f : 5.0f), 0);
            panel(q.of(K::Paper), f, x - .17f, x + .17f, y + .04f, y + .50f, .028f, kPaper * g.in(.5f, .85f));
            blob(q.of(K::Plaster), f.at(x, y + h + .06f, .03f), f.r * .07f, kUp * .09f, f.n * .012f, kSkinTone * g.in(.5f, 1.2f), 4, 8);
            blob(q.of(K::Plaster), f.at(x, y + .10f, .03f), f.r * .12f, kUp * .07f, f.n * .010f, kSlate * g.in(.8f, 2.2f), 3, 8);
            if (g.chance(.5f))
                blob(q.of(K::Plaster), f.at(x, y + h + .13f, .032f), f.r * .08f, kUp * .035f, f.n * .012f, kWalnut * g.in(.4f, 2.0f), 3, 7);
            beam(q.of(K::Moulded), f.at(x - .03f, y + h + .02f, .044f), f.at(x + .03f, y + h + .02f, .044f), .006f, kRed * .7f);
        }
        for (int i = 0; i < 3; ++i) sconce(w.h, f, w.x(club, side ? 1 : 3, 18.2f + 2.5f * (float)i), 2.45f, .22f, nya::Light::Lantern);
        for (int i = 0; i < 3; ++i) w.h.lamp(f.at(w.x(club, side ? 1 : 3, 18.2f + 2.5f * (float)i), 2.2f, .6f), 26, 5, Vec3(1.0f, .6f, .35f));
    }
}
}

void comedy(const Plan& plan, NyDetail& out) {
    VenueHouse w(NyVenue::Comedy, out, plan, 641, 26, 45);
    const float W = plan.w;
    const int house = w.volume({ 0, W, 0, 10.4f, .4f, 20.0f }, K::Brick, kBrickBuff * .8f, .9f);
    w.volume({ 0, W, -4.7f, 0, .5f, 30.2f }, K::Brick, kBrickDark, 0, false);
    Finish top = finish(kGreenCloth * 2.6f, 1.2f, kWalnut, Ground::Checks, kBlack * 2, kPeel * .8f);
    top.grain = .4f; top.ceiling = Vec3(.30f, .10f, .07f);
    Finish vault = finish(kBrick * .8f, 0, kWalnut, Ground::Boards, Vec3(.14f, .085f, .05f), Vec3(.10f, .06f, .035f));
    vault.dress.skin = K::Brick; vault.dress.crown = 0; vault.ceiling = Vec3(.07f, .06f, .07f);
    Finish back = finish(kInstitute * .8f, 1.1f, kSage, Ground::Plain, kConcrete * .7f, kConcrete * .7f);
    const int entry = w.space({ .4f, 6.9f, kFoot, 3.4f, .8f, 9.0f }, top, "The Banana Skin", .2f, .6f);
    const int shaft = w.space({ 7.25f, W - .4f, kDown, 3.4f, .8f, 12.0f }, vault, "Banana Skin stair", .14f, .6f);
    const int club = w.space({ .4f, W - .4f, kDown, kTopY, 12.35f, 29.6f }, vault, "The Banana Skin cellar", .09f, .85f);
    const int green = w.space({ .4f, 6.9f, kDown, -1.1f, 5.0f, 12.0f }, back, "Banana Skin green room", .16f, .85f);
    w.entrance(house, entry, 0, 3.4f, 5.0f, 2.6f, kWalnut);
    w.glass(entry, 0, .9f, 2.8f, .9f, 2.8f, 2, 1, kWalnut);
    w.door(entry, 1, 1.3f, 2.7f, 2.3f, kWalnut);
    w.door(shaft, 2, 8.6f, 10.2f, 2.3f, kWalnut);
    w.leafed(green, 2, .8f, 2.0f, kSage * 1.4f);
    w.windows(house, 0, .4f, W - .4f, 5, 1.1f, 4.6f, 6.5f, 2, 2, kIron, kLimeDark);
    w.windows(house, 0, .4f, W - .4f, 5, 1.1f, 7.5f, 9.3f, 2, 2, kIron, kLimeDark);
    w.raise();
    cutGround(w.s, 7.25f, W - .4f, 2.9f, 12.0f);
    vaultGround(w.s, 0, W, .5f, 30.2f);

    // ---- the street: a mouth that laughs round the door, HA in three sizes (moves)
    const Face o = w.outer(house, 0);
    NyPart& s = w.s.fine.at(o.at(6, 0, 0));
    course(w, o, 0, W, 3.8f, .35f, .3f, kLimeDark);
    course(w, o, 0, W, 9.8f, .55f, .55f, kLimeDark);
    bar(s.of(K::Wood), o, 0, 7.1f, 2.95f, 3.75f, 0, .12f, kGreenCloth * 1.8f, 0);
    named(s.of(K::Metal), o, 3.55f, 3.12f, .46f, 6.4f, "THE BANANA SKIN", .15f, kPeel);
    awning(w, o, 3.0f, 5.4f, 2.95f, 1.5f, .45f, kPeel, kGreenCloth * 1.6f, 5);
    blade(w, o, 9.6f, 4.4f, 9.2f, 1.35f, "COMEDY", kGreenCloth, kNeonGold);
    for (int i = 0; i < 4; ++i) bill(w, o, 7.75f + 1.1f * (float)i, 1.0f, .9f, 1.35f, 700u + (uint32_t)i);
    for (int i = 0; i < 7; ++i)
        w.person({ o.at(5.9f + .75f * (float)i, 0, 1.15f), o.n, o.r * -1.0f, 0 }, 0, .12f * (float)(i % 2), Act::Stand,
                 i ? "queueing for the late show" : "next in the queue");
    w.person(o, 2.4f, 1.6f, Act::Work, "handing out half-price tickets");
    w.s.lamp(o.at(4.2f, 2.5f, 1.2f), 80, 8);

    // ---- the box office
    {
        const Face l = w.wallOf(entry, 3), c = shifted(l, w.x(entry, 3, 5.6f), 2.2f);
        guichet(w, c, -1.6f, 1.6f, 2, kWalnut * 1.4f, kBrass, kBlack * 2, 2.35f);
        serve(w, c, -.7f, .65f, NyUse::Work, kPhoto, "A picture of tonight's act for the paper");
        w.person(c, .7f, -.8f, Act::Work, "selling a table for two");
        w.person(c, .7f, .65f, Act::Stand, "asking whether it is funny", true);
        papers(w.thing(c).of(K::Plaster), c, .1f, 1.1f, -.3f, 5, 6);
        Dice g(3);
        for (int i = 0; i < 2; ++i)
            for (int k = 0; k < 4; ++k)
                bill(w, i ? w.wallOf(entry, 2) : w.wallOf(entry, 1),
                     i ? w.x(entry, 2, 2.4f + 1.1f * (float)k) : w.x(entry, 1, 4.0f + 1.15f * (float)k), 1.35f, .85f, 1.2f,
                     720u + (uint32_t)(i * 4 + k));
        pendant(w.h, w.h.at(4.2f, 3.4f, 3.0f), .7f, .22f, nya::Light::Globe, 80);
        pendant(w.h, w.h.at(4.2f, 3.4f, 7.0f), .7f, .22f, nya::Light::Globe, 60);
        bench(w, shifted(w.wallOf(entry, 1), 0, .08f), w.x(entry, 1, 8.4f), w.x(entry, 1, 6.2f), kWalnut * 1.6f, true);
        w.person(w.wallOf(entry, 1), w.x(entry, 1, 7.2f), .35f, Act::Sit, "waiting for a friend who is late");
        signOver(w, w.wallOf(entry, 1), w.x(entry, 1, 2.0f), 2.55f, .2f, "MIND THE STEP", kPeel, kBlack);
    }
    // ---- down
    {
        const float um = .5f * (7.25f + W - .4f), wd = W - .4f - 7.25f;
        w.s.solid(7.25f, W - .4f, -.6f, kFoot, .8f, 2.9f);
        flat(w.h, w.h.form(9.5f, 6).of(K::Varnished), 7.25f, W - .4f, .8f, 2.9f, kFoot, true, kWalnut * 1.6f);
        flight(w.h, w.h.form(9.5f, 6).of(K::Varnished), w.stand(um, kDown, 2.9f + 24 * .30f, kToFront), wd, kFoot - kDown, 24, .30f, 0, kWalnut * 1.6f,
               kPeel * .7f);
        Mesh& m = w.h.form(9.5f, 6).of(K::Metal);
        for (float u : { 7.33f, W - .48f }) rod(m, w.h.at(u, kDown + 1.0f, 9.9f), w.h.at(u, kFoot + .95f, 3.0f), .022f, .022f, kBrass, 7);
        for (int i = 0; i < 4; ++i)
            for (int k = 0; k < 2; ++k)
                bill(w, w.stand(k ? W - .42f : 7.27f, kDown + 4.6f - 1.1f * (float)i, 4.0f + 1.7f * (float)i, k ? kToLeft : kToRight), 0, 0, .85f,
                     1.2f, 740u + (uint32_t)(i * 2 + k));
        neon(w.h.things.at(w.h.at(9.5f, 0, 11.9f)), w.wallOf(shaft, 2), w.x(shaft, 2, 9.4f), 2.75f, .55f, "HA HA", .06f, kNeonRed);
        globe(w, um, 3.4f, 2.4f, .15f, 60, .5f);
        globe(w, um, 3.4f, 7.6f, .15f, 60, 2.4f);
        w.h.lamp(w.h.at(9.4f, kDown + 2.6f, 11.2f), 45, 6, Vec3(1, .5f, .4f));
    }
    theStage(w, club);
    for (int i = 0; i < 13; ++i) candleTable(w, kTables[i], i);
    sit(w, w.stand(kTables[12].u, kDown, kTables[12].v - 1.15f, kToBack), 0, 0, "A table near the back");
    cellarBar(w, club);
    faces(w, club);
    {
        for (float v : { 14.0f, 17.2f, 20.4f, 23.6f }) beamAlong(w, .4f, v, W - .4f, v, kTopY, .22f, .20f, K::Wood, kLacquer * 2);
        for (float u : { 1.0f, 11.2f })
            for (float v : { 14.0f, 20.4f })
                if (u > 2 || v > 15) post(w, u, kDown, kTopY - .2f, v, .10f, Post::Iron, kLacquer * 3);
        pipeRun(w, { w.h.at(11.6f, kTopY - .35f, 12.8f), w.h.at(11.6f, kTopY - .35f, 26.0f), w.h.at(11.6f, kDown + .4f, 26.0f) }, .06f,
                kSteelDark * 2);
        const Face d = w.stand(10.4f, kDown, 14.4f, kToBack);     // the man with the light and the sound
        buffet(w, d, -1.0f, 1.0f, 1.0f, .6f, K::SignBoard, kLacquer * 2.4f, kBlack * 2, 3);
        NyPart& q = w.thing(d);
        crate(q.of(K::Metal), d, -.7f, .5f, 1.0f, 1.12f, -.5f, -.1f, kSteelDark, 0);
        for (int i = 0; i < 12; ++i) {
            bar(q.of(K::Plaster), { d.at(0, 1.125f, 0), d.r, d.n, 0 }, -.64f + .095f * (float)i, -.61f + .095f * (float)i, 0, .03f,
                -.40f + .02f * (float)(i * 3 % 7), -.36f + .02f * (float)(i * 3 % 7), i % 4 ? kPaper : kRed, 0);
            rod(q.glow, d.at(-.625f + .095f * (float)i, 1.12f, -.16f), d.at(-.625f + .095f * (float)i, 1.13f, -.16f), .01f, .01f,
                i % 3 ? kNeonGreen : kNeonRed, 5);
        }
        w.person(d, 0, -1.0f, Act::Work, "waiting to cut the light");
        for (int i = 0; i < 3; ++i) w.person(5.0f + 1.4f * (float)i, kDown, 13.1f, kToBack, Act::Look, "standing at the back");
    }
    // ---- where they wait and are sick with fright
    {
        const Face l = w.wallOf(green, 3), f = w.wallOf(green, 0), r = w.wallOf(green, 1);
        sofa(w, shifted(l, w.x(green, 3, 7.4f), .55f), 2.0f, kLeather * 1.5f);
        w.person(shifted(l, w.x(green, 3, 7.4f), .55f), .4f, .1f, Act::Sit, "saying it over under his breath");
        buffet(w, shifted(r, w.x(green, 1, 7.6f), .5f), -1.5f, 1.5f, .78f, .42f, K::Wood, kOak, kOak * 1.3f, 5);
        mirrorOn(w, r, w.x(green, 1, 9.0f), w.x(green, 1, 6.2f), .95f, 1.95f, kPaper);
        for (int i = 0; i < 12; ++i)
            ball(w.h.things.at(r.at(3, 0, 0)).glow,
                 r.at(std::min(w.x(green, 1, 9.0f), w.x(green, 1, 6.2f)) + 2.8f * ((float)(i / 2) + .5f) / 6.0f, i & 1 ? 2.02f : .90f, .06f),
                 Vec3(.04f, .04f, .04f), kWarm, 3, 7);
        w.h.lamp(r.at(w.x(green, 1, 7.6f), 1.8f, .9f), 45, 5);
        w.person(r, w.x(green, 1, 7.6f), 1.05f, Act::Look, "making a face at the glass", true);
        rail(w, shifted(f, w.x(green, 0, 5.0f), .5f), -.9f, .9f, 9, 5);
        written(w.of3(f.at(2, 0, 0), K::Moulded), f, w.x(green, 0, 2.2f), 1.7f, .22f, 2.2f, "BE BRIEF", .012f, kRed * .8f);
        serve(w, shifted(l, w.x(green, 3, 10.0f), .1f), 0, .7f, NyUse::Work, kFinds, "Lost: a notebook of jokes");
        tubes(w, 3.6f, -1.1f, 8.4f, 1.4f, true, 70);
        for (int i = 0; i < 5; ++i) bill(w, l, w.x(green, 3, 9.3f + .52f * (float)i), 1.3f + .1f * (float)(i % 2), .44f, .6f, 760u + (uint32_t)i);
    }
    w.label("The Banana Skin", .5f * W, 14);
}

void comedyMoves(VenueMoves& m) {
    int flame, ha[3], red, smile[2];
    {
        NyPart q;
        lathe(q.glow, Vec3(), { { 0, 0 }, { .011f, .014f }, { .007f, .032f }, { 0, .055f } }, Vec3(1.0f, .62f, .18f), 6);
        flame = m.add(std::move(q), 16, true);
    }
    for (int i = 0; i < 3; ++i) {
        NyPart q;
        const Face f{ Vec3(), Vec3(1, 0, 0), Vec3(0, 0, -1), 0 };
        letters(q.glow, f, 0, 0, .55f + .22f * (float)i, "HA", 0, i == 0 ? kNeonRed : i == 1 ? kNeonPink : kNeonGold, .15f);
        ha[i] = m.add(std::move(q), 70, true);
    }
    { NyPart q; ball(q.glow, Vec3(), Vec3(.05f, .05f, .05f), kNeonRed, 4, 8); red = m.add(std::move(q), 25, true); }
    for (int k = 0; k < 2; ++k) {                                  // lips in tube, shut a little and wide open
        NyPart q;
        const float open = k ? .52f : .26f;
        auto at = [&](float t, float lip) { return Vec3(1.15f * t, lip * open * (1 - t * t) + .32f * t * t, 0); };
        for (int i = 0; i < 12; ++i)
            for (float lip : { -1.6f, -.95f, .35f, .85f })
                rod(q.glow, at(-1 + (float)i / 6, lip), at(-1 + (float)(i + 1) / 6, lip), .025f, .025f, lip < -1 || lip > .8f ? kNeonRed : kNeonPink,
                    6);
        for (int i = 1; i < 8; ++i) { const float t = -1 + (float)i / 4; rod(q.glow, at(t, .35f), at(t, -.1f), .014f, .014f, kTileWhite, 5); }
        smile[k] = m.add(std::move(q), 70, true);
    }
    m.each([=, &m](VenueNow& n) {
        const int beat = (int)(n.t * 2.4f) % 8;
        for (int i = 0; i < 3; ++i) if (beat > i && beat < 7) n.at(ha[i], 1.4f + 1.35f * (float)i, 4.25f + .22f * (float)i, .22f);
        n.at(smile[beat & 1], 6.15f, 7.05f, .10f);
        if (n.eye.y > 1.0f) return;
        for (int i = 0; i < 13; ++i) {
            const float s = .85f + .22f * std::sin(11 * n.t + 2.3f * (float)i) + .12f * std::sin(17.3f * n.t + (float)i);
            n.frame(flame, Vec3(1, 0, 0), Vec3(.12f * std::sin(5 * n.t + (float)i), s, 0), Vec3(0, 0, 1),
                    Vec3(kTables[i].u, kDown + .80f, kTables[i].v));
        }
        if (std::fmod(n.t, 40.0f) > 30.0f && frac(2 * n.t) < .6f) n.at(red, 6.28f, kDown + 2.86f, 15.02f);
        for (float v : { 16.0f, 21.8f }) fanAt(m, n, 8.0f, kTopY, v, 1.5f);
    });
}

} } // namespace pm::nyven
