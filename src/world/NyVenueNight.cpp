// NyVenueNight.cpp - Satellite: a night club with a floor of lit glass that changes on the
// beat, a gallery over the tables, a booth like the bridge of a ship and forty coats in care.
#include "NyVenueKit.h"

namespace pm { namespace nyven {
namespace {
const float kHigh = 7.6f, kGallery = 3.75f, kFl0 = 14.0f, kFl1 = 22.0f, kFv0 = 7.5f, kFv1 = 15.5f, kGlassY = kFoot + .10f;
const Vec3 kVoid(.045f, .04f, .06f), kVelvet(.26f, .03f, .11f), kSilver(.42f, .43f, .47f);
const Vec3 kBooth(18.0f, kFoot + .8f, 19.5f);                      // the middle of the console, on the stage

// The sign: a planet with its ring and one small moon, taller than the door is.
void planet(VenueHouse& w, const Face& o) {
    NyPart& q = w.s.fine.at(o.at(16, 0, 0));
    const Vec3 c = o.at(16.0f, 5.9f, .5f);
    const float r = 1.55f;
    for (int k = 0; k < 7; ++k) {                                  // the disc drawn in bands of tube
        const float y = r * (-.86f + .287f * (float)k), h = std::sqrt(std::max(0.0f, r * r - y * y));
        rod(q.glow, c + kUp * y - o.r * h, c + kUp * y + o.r * h, .035f, .035f, k % 3 == 0 ? kNeonPink : k % 3 == 1 ? kNeonBlue : kNeonCyan, 6);
    }
    for (int i = 0; i < 28; ++i) {
        const float a = TWO_PI * (float)i / 28.0f, b = TWO_PI * (float)(i + 1) / 28.0f;
        rod(q.glow, c + o.r * (r * std::cos(a)) + kUp * (r * std::sin(a)), c + o.r * (r * std::cos(b)) + kUp * (r * std::sin(b)), .045f, .045f,
            kNeonPink, 6);
        auto ring = [&](float t) {
            return c + o.r * (2.9f * std::cos(t)) + kUp * (.62f * std::sin(t) + .55f * std::cos(t)) + o.n * (.35f * -std::sin(t) + .1f);
        };
        rod(q.glow, ring(a), ring(b), .05f, .05f, kNeonGold, 6);
    }
    for (int i = 0; i < 4; ++i)
        beam(q.of(K::Metal), c + o.r * (i & 1 ? .8f : -.8f) + kUp * (i & 2 ? .8f : -.8f),
             c + o.r * (i & 1 ? .8f : -.8f) + kUp * (i & 2 ? .8f : -.8f) - o.n * .5f, .03f, kIron);
    named(q.glow, o, 16.0f, 3.45f, .85f, 8.4f, "SATELLITE", .12f, kNeonCyan);
}
void truss(VenueHouse& w, const Vec3& a, const Vec3& b) {
    const Vec3 pc = inPlan(w.s.plan, (a + b) * .5f), d = normalize(b - a), s = cross(kUp, d) * .16f;
    Mesh& m = w.h.form(pc.x, pc.z).of(K::Metal);
    const Vec3 c[4] = { s, s * -1.0f, s + kUp * .32f, s * -1.0f + kUp * .32f };
    for (const Vec3& e : c) rod(m, a + e, b + e, .024f, .024f, kSilver, 6);
    const int n = (int)(length(b - a) / .45f);
    for (int i = 0; i < n; ++i) {
        const Vec3 p = lerp(a, b, (float)i / (float)n), q = lerp(a, b, (float)(i + 1) / (float)n);
        beam(m, p + c[i & 1 ? 0 : 2], q + c[i & 1 ? 2 : 0], .010f, kSilver);
        beam(m, p + c[i & 1 ? 1 : 3], q + c[i & 1 ? 3 : 1], .010f, kSilver);
    }
    for (float t : { .08f, .92f }) rod(m, lerp(a, b, t) + kUp * .32f, Vec3(lerp(a, b, t).x, kHigh, lerp(a, b, t).z), .012f, .012f, kSteelDark, 5);
}
void lowTable(VenueHouse& w, const Face& f, float r, const Vec3& light) {
    NyPart& q = w.thing(f);
    lathe(q.of(K::Metal), f.o, { { .6f * r, 0 }, { .6f * r, .02f }, { .06f, .04f }, { .06f, .40f }, { r, .42f }, { r, .45f }, { 0, .45f } },
          kBlack * 2.2f, 14);
    lathe(q.glow, f.o, { { r + .004f, .425f }, { r + .004f, .445f } }, light, 14);
    solidOn(w.s, f, -.8f * r, .8f * r, 0, .45f, -.8f * r, .8f * r);
    Mesh& m = q.of(K::Metal);
    lathe(m, f.at(0, .45f, 0), { { .09f, 0 }, { .11f, .18f }, { .10f, .18f }, { 0, .06f } }, kChrome, 10);      // a bucket and its bottle
    bottleAt(q.of(K::Plaster), f.at(.02f, .50f, 0), .32f, Vec3(.05f, .22f, .08f));
    for (int i = 0; i < 4; ++i) {
        const float a = 1.57f * (float)i + .5f;
        glassAt(m, f.at(.6f * r * std::sin(a), .45f, .6f * r * std::cos(a)), .13f, i & 1 ? Vec3(.55f, .32f, .08f) : Vec3(.50f, .10f, .20f));
    }
}
// An alcove under the gallery: a couch on three sides, a table with a rim of light.
void alcove(VenueHouse& w, const Face& f, float cx, const Vec3& cloth, const Vec3& light) {
    bankette(w, f, cx - 1.7f, cx + 1.7f, cloth, 1.25f);
    for (float s : { -1.0f, 1.0f }) {
        const Face a{ f.at(cx + s * 1.98f, 0, 1.15f), f.n * s, f.r * -s, 0 };
        bankette(w, a, -.62f, .62f, cloth, 1.25f);
        w.person(a, 0, .34f, Act::Sit, "shouting into an ear");
        crate(w.thing(a).of(K::SignBoard), a, -.70f, .70f, 0, 1.5f, -.05f, .02f, kBlack * 1.6f, kNoFoot);
        solidOn(w.s, a, -.7f, .7f, 0, 1.5f, -.06f, .02f);
    }
    lowTable(w, shifted(f, cx, 1.35f), .42f, light);
    for (float x : { -.9f, .1f, 1.0f }) w.person(f, cx + x, .34f, Act::Sit, x > .5f ? "looking for his friends" : "leaning back with a drink");
    sit(w, f, cx + .55f, .72f, "A seat out of the noise");
    neonBox(w.h.things.at(f.at(cx, 0, 0)), f, cx - 1.7f, cx + 1.7f, 1.45f, 2.55f, .04f, light, .02f);
    w.h.lamp(f.at(cx, 2.3f, 1.3f), 32, 5, light * .7f + Vec3(.3f, .3f, .3f));
}
void coatRoom(VenueHouse& w, int room, int foyer) {
    const Face f = w.wallOf(room, 0), b = w.wallOf(room, 2), o = w.wallOf(foyer, 2);
    buffet(w, shifted(turnedBack(f), 0, -.05f), -w.x(room, 0, 1.2f), -w.x(room, 0, 5.8f), .92f, .5f, K::SignBoard, kVelvet, kBlack * 2, 6);
    for (int k = 0; k < 3; ++k) {
        rail(w, w.stand(3.3f, kFoot, 9.8f + 1.15f * (float)k, kToFront), -2.4f, 2.4f, 26, 31u + (uint32_t)k);
        for (int i = 0; i < 9; ++i)
            priceCard(w.of3(w.h.at(3.3f, 0, 9.8f), K::Plaster), w.stand(3.3f, kFoot, 9.62f + 1.15f * (float)k, kToFront), -2.2f + .55f * (float)i,
                      1.55f, 0, .09f, kPaper);
    }
    for (int i = 0; i < 10; ++i) {
        Pen p = w.pen(shifted(b, w.x(room, 2, 6.2f - .56f * (float)i), .16f));
        p.slab(K::Varnished, -.2f, .2f, 1.95f, 1.98f, -.1f, .16f, kWalnut * 1.4f, 63);
        lathe(p.of(K::Plaster), p.at(Vec3(0, 1.98f, .02f)), { { .17f, 0 }, { .16f, .015f }, { .10f, .02f }, { .09f, .12f }, { 0, .13f } },
              i % 3 ? kBlack * 2.4f : kOak, 10);
    }
    for (int i = 0; i < 6; ++i)
        beam(w.of3(b.at(1, 0, 0), K::Metal), b.at(w.x(room, 2, 7.4f) + .05f * (float)i, .0f, .12f),
             b.at(w.x(room, 2, 7.4f) + .05f * (float)i + .06f, .95f, .05f), .012f, i & 1 ? kRed : kBlack * 2);    // umbrellas
    w.person(w.stand(3.5f, kFoot, 8.72f, kToFront), .6f, 0, Act::Work, "handing out number 41");
    serve(w, shifted(o, w.x(foyer, 2, 3.5f)), 0, .65f, NyUse::Work, kFinds, "Cloakroom: somebody lost a glove");
    signOver(w, o, w.x(foyer, 2, 3.5f), 2.65f, .3f, "COATS", kBlack * 1.5f, kNeonPink, true);
    globe(w, 3.4f, 3.4f, 9.2f, .14f, 60, .4f);
    globe(w, 3.4f, 3.4f, 11.6f, .14f, 50, .4f);
}
void washRoom(VenueHouse& w, int room) {
    const Face l = w.wallOf(room, 3), b = w.wallOf(room, 2), f = w.wallOf(room, 0);
    stall(w, b, w.x(room, 2, 3.0f), 4, 1.05f, kVelvet);
    for (int i = 0; i < 4; ++i) basin(w, l, w.x(room, 3, 14.6f + 1.15f * (float)i), true);
    neonBox(w.h.things.at(l.at(3, 0, 0)), l, w.x(room, 3, 18.7f), w.x(room, 3, 14.0f), 1.15f, 2.25f, .07f, kNeonPink, .016f);
    neon(w.h.things.at(f.at(w.x(room, 0, 4.0f), 0, 0)), f, w.x(room, 0, 4.0f), 2.2f, .5f, "OH YOU", .05f, kNeonPink);
    mirrorOn(w, f, w.x(room, 0, 6.6f), w.x(room, 0, 1.4f), .5f, 2.0f, kSilver);
    sofa(w, w.stand(6.9f, kFoot, 18.4f, kToLeft), 1.9f, kVelvet * 1.8f);
    w.person(w.stand(6.9f, kFoot, 18.4f, kToLeft), .3f, .1f, Act::Sit, "sitting one out");
    for (int i = 0; i < 2; ++i) w.person(l, w.x(room, 3, 14.6f + 2.3f * (float)i), .8f, Act::Look, "putting on lipstick", true);
    w.person(f, w.x(room, 0, 3.0f), .8f, Act::Look, "fixing his hair", true);
    globe(w, 4.0f, 3.6f, 16.0f, .15f, 70, .5f);
    globe(w, 4.0f, 3.6f, 20.0f, .15f, 60, .5f);
}
void dancers(VenueHouse& w) {
    static const char* const how[5] = { "dancing alone", "dancing with her", "dancing badly and glad of it", "spinning", "clapping over his head" };
    for (int i = 0; i < 26; ++i) {
        const float u = kFl0 + .7f + 1.32f * (float)(i % 6) + .35f * spread(200u + (uint32_t)i),
                    v = kFv0 + .7f + 1.45f * (float)(i / 6) + .3f * spread(300u + (uint32_t)i);
        w.person(u, kFoot + .09f, v, TWO_PI * spread(400u + (uint32_t)i), Act::Dance, how[i % 5]);
    }
}
void stage(VenueHouse& w, int hall) {
    const Face b = w.stand(18, kFoot, 18.0f, kToFront);
    NyPart& q = w.h.form(18, 19);
    crate(q.of(K::Wood), b, -4.5f, 4.5f, 0, .8f, -4.6f, 0, kVoid * 2, kNoFoot);
    w.s.solid(13.5f, 22.5f, kFoot, kFoot + .8f, 18.0f, 22.6f, Surface::Wood);
    for (int i = 0; i < 15; ++i)
        panel(q.glow, b, -4.4f + .6f * (float)i, -3.95f + .6f * (float)i, .14f, .66f, .012f,
              i % 3 == 0   ? kNeonPink * .7f
              : i % 3 == 1 ? kNeonBlue * .7f
                           : kNeonCyan * .6f);
    for (float s : { -1.0f, 1.0f })
        steps(w, w.stand(18 + s * 5.7f, kFoot, 18.95f, s < 0 ? kToRight : kToLeft), 1.3f, .8f, .24f, kVoid * 3, kVoid * 2, 0);
    // The console: two turntables, a mixer, meters; the cabinet glows from within.
    const Face c = w.stand(kBooth.x, kBooth.y, kBooth.z - .35f, kToFront);
    NyPart& t = w.thing(c);
    crate(t.of(K::Metal), c, -1.5f, 1.5f, 0, .98f, -.72f, 0, kSteelDark * 1.4f, kNoFoot);
    crate(t.of(K::Metal), c, -1.6f, 1.6f, .98f, 1.02f, -.76f, .04f, kSilver, 0);
    for (int i = 0; i < 24; ++i)
        for (int k = 0; k < 5; ++k)
            if ((i * 5 + k * 3) % 7 < 4)
                panel(t.glow, c, -1.42f + .12f * (float)i, -1.34f + .12f * (float)i, .14f + .16f * (float)k, .24f + .16f * (float)k, .008f,
                      (i + k) % 3 ? kNeonCyan * .7f : kNeonPink * .8f);
    for (float x : { -.85f, .85f }) {
        crate(t.of(K::Enamel), c, x - .28f, x + .28f, 1.02f, 1.09f, -.62f, -.12f, kBlack * 2, 0);
        beam(t.of(K::Chrome), c.at(x + .22f, 1.13f, -.55f), c.at(x + .08f, 1.125f, -.30f), .008f, kChrome);
    }
    crate(t.of(K::Enamel), c, -.40f, .40f, 1.02f, 1.10f, -.62f, -.12f, kBlack * 2.4f, 0);
    for (int i = 0; i < 8; ++i)
        for (int k = 0; k < 3; ++k)
            rod(k ? t.of(K::Plaster) : t.glow, c.at(-.33f + .095f * (float)i, 1.10f, -.55f + .15f * (float)k),
                c.at(-.33f + .095f * (float)i, 1.12f, -.55f + .15f * (float)k), .018f, .015f,
                k       ? kPaper
                : i > 5 ? kNeonRed
                        : kNeonGreen,
                6);
    solidOn(w.s, c, -1.6f, 1.6f, 0, 1.02f, -.76f, .04f, Surface::Metal);
    for (int k = 0; k < 2; ++k)
        for (int i = 0; i < 12; ++i)
            bar(t.of(K::Plaster), turnedBack(shifted(c, 0, -.72f)), -1.3f + .10f * (float)i + (k ? 1.4f : 0),
                -1.24f + .10f * (float)i + (k ? 1.4f : 0), .32f, .62f, .02f, .06f,
                i % 4 == 0   ? kRed
                : i % 4 == 1 ? kNavy * 3
                : i % 4 == 2 ? kPaper
                             : kNeonGold * .5f,
                0);
    w.person(c, -.4f, -1.25f, Act::Work, "mixing the next record in");
    w.person(c, 1.2f, -1.4f, Act::Stand, "nodding behind the booth");
    look(w, turnedBack(c), 0, 1.5f, "From here one sees everybody at once");
    const Face k = w.wallOf(hall, 2);
    for (float s : { -1.0f, 1.0f }) {
        const Face sp = w.stand(18 + s * 3.75f, kFoot + .8f, 21.2f, kToFront);
        for (int i = 0; i < 3; ++i) speaker(w, shifted(sp, 0, 0, .95f * (float)i), 0, 0, 1.15f, .92f, .8f, i == 2 ? 2 : 1);
    }
    bar(q.of(K::Metal), k, w.x(hall, 2, 21.2f), w.x(hall, 2, 14.8f), .95f, 1.02f, .1f, .3f, kSilver,
        0);    // the shelf the bars of light stand on (moves)
}
}

void nightClub(const Plan& plan, NyDetail& out) {
    VenueHouse w(NyVenue::NightClub, out, plan, 631, 30, 60);
    const float W = plan.w, D = plan.deep, R = W - .4f;
    const int house = w.volume({ 0, W, 0, 9.4f, .4f, D }, K::Metal, kVoid * 1.8f, .9f);
    w.base(house, K::Stone, kBlack * 1.6f, .7f);
    Finish dark = finish(kVoid * 2.4f, 0, kVoid, Ground::Boards, Vec3(.10f, .08f, .10f), Vec3(.075f, .06f, .08f));
    dark.ceiling = kVoid; dark.dress.crown = 0; dark.dress.trim = kSteelDark;
    Finish lobby = finish(kVelvet * 1.6f, 1.2f, kBlack * 2, Ground::Checks, kVelvet * 1.3f, kBlack * 2);
    lobby.ceiling = kVoid * 1.5f; lobby.grain = .7f;
    Finish wash = finish(Vec3(.20f, .10f, .24f), 1.2f, kSilver * .5f, Ground::Tiles, kSilver * .5f, kBlack * 3);
    wash.grain = .35f;
    const int foyer = w.space({ .4f, 8.0f, kFoot, 3.6f, .8f, 7.0f }, lobby, "Satellite", .16f, .65f);
    const int coats = w.space({ .4f, 8.0f, kFoot, 3.4f, 7.35f, 13.0f }, lobby, "Satellite cloakroom", .15f, .85f);
    const int wash_ = w.space({ .4f, 8.0f, kFoot, 3.6f, 13.35f, D - .4f }, wash, "Satellite powder room", .2f, .45f);
    const int hall = w.space({ 8.4f, R, kFoot, kHigh, .8f, D - .4f }, dark, "Satellite dance floor", .08f, .4f);
    w.entrance(house, foyer, 0, 2.6f, 4.6f, 2.7f, kSilver);
    w.door(foyer, 1, 1.4f, 3.4f, 2.6f, kBlack * 2);
    w.hatch(foyer, 2, 1.2f, 5.8f, 1.05f, 2.45f, kSilver);
    w.leafed(foyer, 2, 6.5f, 7.7f, kVelvet * 1.8f);
    w.door(wash_, 1, 14.6f, 15.9f, 2.4f, kSilver);
    w.door(hall, 0, 28.6f, 30.2f, 2.5f, kSilver);
    w.raise();

    // ---- the street: a planet, a rope, the man at the door
    const Face o = w.outer(house, 0);
    NyPart& s = w.s.fine.at(o.at(8, 0, 0));
    for (int i = 0; i < 21; ++i)
        bar(s.of(K::Metal), o, 1.5f * (float)i + .02f, 1.5f * (float)i + 1.48f, .75f, 9.2f, 0, i & 1 ? .05f : .08f, kVoid * (i & 1 ? 2.6f : 2.1f), 0);
    planet(w, o);
    canopy(w.s, o, 2.0f, 5.2f, 3.1f, 2.4f, kSilver * .8f);
    bulbs(s.glow, o.at(2.1f, 3.02f, 2.3f), o.at(5.1f, 3.02f, 2.3f), 12, .035f, kNeonGold);
    bar(s.of(K::Plaster), o, 2.6f, 4.6f, .0f, .015f, .1f, 3.0f, kVelvet * 1.6f, 0);
    ropeLine(w, { o.at(5.6f, 0, .9f), o.at(7.6f, 0, .9f), o.at(9.6f, 0, .9f), o.at(11.6f, 0, .9f) }, kRed);
    w.person(o, 5.2f, 1.5f, Act::Work, "deciding who gets in");
    for (int i = 0; i < 8; ++i)
        w.person({ o.at(6.3f + .8f * (float)i, 0, 1.55f), o.n, o.r * -1.0f, 0 }, 0, .1f * (float)(i % 3), Act::Stand, "in the line for Satellite");
    for (float u : { 9.5f, 22.5f, 27.0f }) {
        neonBox(s, o, u - .7f, u + .7f, 1.0f, 2.6f, .10f, kNeonPink, .015f);
        bill(w, shifted(o, 0, .08f), u, 1.1f, 1.2f, 1.4f, (uint32_t)(u * 9));
    }
    w.s.lamp(o.at(3.6f, 2.7f, 1.5f), 100, 9);
    w.h.lamp(o.at(16, 4.6f, 2.0f), 160, 14, Vec3(1.0f, .45f, .75f));

    // ---- the lobby: a desk for the entrance money, pictures of nights gone by
    {
        const Face l = w.wallOf(foyer, 3), d = shifted(l, w.x(foyer, 3, 4.0f), 1.5f);
        buffet(w, d, -1.1f, 1.1f, 1.08f, .55f, K::SignBoard, kBlack * 2, kSilver, 3);
        till(w.thing(d), turnedBack(d), .6f, 1.08f, .28f);
        w.person(d, -.3f, -.92f, Act::Work, "stamping wrists");
        serve(w, d, 0, .75f, NyUse::Work, kPhoto, "Pictures of the night for the papers");
        for (int i = 0; i < 3; ++i)
            painting(w.h, l, w.x(foyer, 3, 2.2f + 1.7f * (float)i), 1.6f, 1.1f, .8f, i & 1 ? Picture::Discs : Picture::Bars, kSilver);
        pendant(w.h, w.h.at(4.2f, 3.6f, 3.9f), .7f, .5f, nya::Light::Rings, 90);
        rug(w, 2.4f, 5.0f, 1.2f, 6.4f, kFoot, kBlack * 2, kSilver * .6f);
        for (int i = 0; i < 3; ++i)
            w.person(3.2f + .3f * (float)(i % 2), kFoot, 5.8f - .9f * (float)i, kToBack, Act::Stand, "waiting to hand in a coat");
    }
    coatRoom(w, coats, foyer);
    washRoom(w, wash_);

    // ---- the floor of glass: here its frame, in the dark; the light on it is moved
    {
        NyPart& q = w.h.form(18, 11.5f);
        w.s.box(q.of(K::Metal), kFl0 - .15f, kFl1 + .15f, kFoot, kFoot + .09f, kFv0 - .15f, kFv1 + .15f, kSilver * .6f);
        w.s.solid(kFl0 - .15f, kFl1 + .15f, kFoot, kFoot + .09f, kFv0 - .15f, kFv1 + .15f, Surface::Glass);
        for (int i = 0; i < 64; ++i) {
            const float u = kFl0 + (float)(i % 8), v = kFv0 + (float)(i / 8);
            flat(w.h, q.of(K::Plaster), u + .04f, u + .96f, v + .04f, v + .96f, kGlassY - .004f, true, Vec3(.10f, .09f, .14f));
        }
        dancers(w);
        for (float e : { -1.0f, 1.0f }) {                          // a pedestal each side for those who are paid to dance
            const float u = 18 + 5.6f * e;
            lathe(w.h.form(u, 12).of(K::Metal), w.h.at(u, kFoot, 12.0f), { { .75f, 0 }, { .75f, .5f }, { .70f, .55f }, { 0, .55f } }, kVoid * 3, 18);
            for (float y : { .12f, .30f })
                lathe(w.h.form(u, 12).glow, w.h.at(u, kFoot, 12.0f), { { .768f, y }, { .768f, y + .05f } }, e < 0 ? kNeonPink : kNeonCyan, 18);
            w.s.solid(u - .62f, u + .62f, kFoot, kFoot + .55f, 11.38f, 12.62f, Surface::Metal);
        }
        for (float v : { 8.0f, 15.0f }) truss(w, w.h.at(12.0f, 6.3f, v), w.h.at(24.0f, 6.3f, v));
        for (float u : { 13.0f, 23.0f }) truss(w, w.h.at(u, 6.3f, 8.3f), w.h.at(u, 6.3f, 14.7f));
        rod(q.of(K::Metal), w.h.at(18, 5.75f, 11.5f), w.h.at(18, kHigh, 11.5f), .02f, .02f, kSilver, 6);
        static const Vec3 gel[4] = { { 1.0f, .30f, .60f }, { .30f, .55f, 1.0f }, { 1.0f, .65f, .25f }, { .45f, .35f, 1.0f } };
        for (int i = 0; i < 4; ++i) w.h.lamp(w.h.at(i & 1 ? 20.5f : 15.5f, 5.6f, i & 2 ? 13.8f : 9.2f), 110, 11, gel[i]);
        w.h.lamp(w.h.at(18.0f, 1.0f, 11.5f), 60, 7, Vec3(.8f, .5f, 1.0f));
        for (int i = 0; i < 8; ++i)
            w.person(i < 4 ? 12.6f : 23.6f, kFoot, 7.6f + 2.2f * (float)(i % 4) + (i % 4 > 1 ? 1.0f : 0), i < 4 ? kToRight : kToLeft, Act::Look,
                     i & 1 ? "watching the floor" : "working up his courage");
    }
    stage(w, hall);

    // ---- the gallery along the front, alcoves in its shade
    {
        NyPart& q = w.h.form(20, 3);
        w.s.box(q.of(K::Wood), 8.4f, R, kGallery - .25f, kGallery, .82f, 4.6f, kVoid * 3);
        w.s.solid(8.4f, R, kGallery - .25f, kGallery, .8f, 4.6f, Surface::Wood);
        flat(w.h, q.of(K::Plaster), 8.42f, R - .02f, .84f, 4.58f, kGallery + .006f, true, kVelvet * 1.1f);
        railing(w.h, w.h.at(9.75f, kGallery, 4.5f), w.h.at(R - .06f, kGallery, 4.5f), 1.05f, nya::Rail::Cable);
        rod(q.glow, w.h.at(8.5f, kGallery - .12f, 4.64f), w.h.at(R, kGallery - .12f, 4.64f), .03f, .03f, kNeonPink, 6);
        for (float u : { 12.4f, 17.2f, 22.0f, 26.8f }) post(w, u, kFoot, kGallery - .25f, 4.35f, .11f, Post::Steel, kSilver * .6f);
        steps(w, w.stand(9.05f, kFoot, 10.2f, kToFront), 1.2f, kGallery - kFoot, .28f, kVoid * 3, kVoid * 2, 1, nya::Rail::Cable);
        const Face f = w.wallOf(hall, 0);
        const Vec3 cloth[3] = { kVelvet * 1.7f, Vec3(.12f, .10f, .34f), Vec3(.05f, .22f, .26f) }, glow_[3] = { kNeonPink, kNeonBlue, kNeonCyan };
        for (int i = 0; i < 3; ++i) alcove(w, shifted(f, 0, .04f), w.x(hall, 0, 14.8f + 4.8f * (float)i), cloth[i], glow_[i]);
        for (int i = 0; i < 4; ++i) {                              // above: couches that look over the rail
            const Face g = w.stand(12.8f + 5.2f * (float)i, kGallery, 1.6f, kToBack);
            sofa(w, g, 2.2f, i & 1 ? Vec3(.12f, .10f, .34f) : kVelvet * 1.7f);
            lowTable(w, shifted(g, 0, 1.45f), .38f, i & 1 ? kNeonBlue : kNeonPink);
            for (float x : { -.6f, .5f }) w.person(g, x, .1f, Act::Sit, "looking down on the dancing");
            w.person(12.0f + 5.2f * (float)i + 2.4f, kGallery, 4.0f, kToBack, Act::Look, "leaning on the rail");
            if (i % 2 == 0) w.h.lamp(g.at(0, 2.4f, 1.6f), 40, 6, Vec3(1.0f, .55f, .75f));
        }
        sit(w, w.stand(18.0f, kGallery, 1.6f, kToBack), .9f, .75f, "The gallery at Satellite");
    }
    // ---- the long bar
    {
        const Face r = shifted(w.wallOf(hall, 1), w.x(hall, 1, 12.6f), 2.05f);
        BarLook b;
        b.body = kVoid * 3; b.top = kSilver; b.seat = kVelvet * 1.6f; b.stools = 9; b.taps = 4; b.shelves = 1.25f;
        barCounter(w, r, -4.6f, 4.6f, b, "shaking three drinks at once");
        NyPart& q = w.thing(r);
        rod(q.glow, r.at(-4.6f, 1.0f, .05f), r.at(4.6f, 1.0f, .05f), .022f, .022f, kNeonCyan, 6);
        neon(q, w.wallOf(hall, 1), w.x(hall, 1, 12.6f), 3.1f, .8f, "ORBIT BAR", .08f, kNeonCyan, .12f);
        for (float x : { -3.0f, 0.0f, 3.0f }) {
            pendant(w.h, r.at(x, kHigh - r.o.y, -.3f), 4.3f, .22f, nya::Light::Globe, x == 0 ? 0.0f : 60.0f);
            serve(w, r, x + .3f, .95f, NyUse::Shop, (int)ShopKind::Bar, "The Orbit Bar");
        }
        for (int i = 0; i < 5; ++i)
            w.person(r, -3.8f + 1.9f * (float)i, 1.15f + .3f * (float)(i % 2), Act::Stand, "waving a note at the barman", true);
    }
    extinguisher(w, w.wallOf(hall, 3), w.x(hall, 3, 16.8f));
    for (int i = 0; i < 4; ++i)
        neonBox(w.h.form(8.5f, 18), w.wallOf(hall, 3), w.x(hall, 3, 22.0f - .8f * (float)i), w.x(hall, 3, 17.4f + .6f * (float)i),
                3.2f + .3f * (float)i, 6.4f - .3f * (float)i, .06f, i & 1 ? kNeonBlue : kNeonPink, .025f);
    w.label("Satellite", .5f * W, 14);
}

void nightClubMoves(VenueMoves& m) {
    static const Vec3 hue[6] = { kNeonPink, kNeonBlue, kNeonCyan, kNeonGold, kNeonGreen, kNeonRed };
    int tiles_[4], mirror, dots, head, disc, level, laser[2];
    for (int k = 0; k < 4; ++k) {    // patterns about the middle of the floor, so that a quarter turn makes four of each
        NyPart q;
        for (int i = 0; i < 64; ++i) {
            const int a = i % 8, b = i / 8, ring = std::max(std::abs(2 * a - 7), std::abs(2 * b - 7)) / 2;
            const bool on = k == 0 ? (a + b) % 2 == 0 : k == 1 ? ring % 2 == 0 : k == 2 ? a % 3 != b % 3 && b > 1 : (a * 3 + b * 5) % 7 < 3;
            if (!on) continue;
            const float x = (float)a - 4, z = (float)b - 4;
            facing(q.glow, kUp, Vec3(x + .05f, 0, z + .05f), Vec3(x + .95f, 0, z + .05f), Vec3(x + .95f, 0, z + .95f), Vec3(x + .05f, 0, z + .95f),
                   hue[k == 1   ? ring + 1
                       : k == 0 ? (a / 2 + b / 2) % 3
                                : (a + 2 * b + k) % 6] *
                       .85f);
        }
        tiles_[k] = m.add(std::move(q), 45, true);
    }
    {
        NyPart q;                                                  // the ball: three hundred small mirrors, a few of them caught by the light
        const int rows = 12;
        for (int i = 0; i < rows; ++i) {
            const float t0 = PI * (float)i / (float)rows, t1 = PI * (float)(i + 1) / (float)rows;
            const int n = std::max(5, (int)(24 * std::sin(.5f * (t0 + t1))));
            for (int j = 0; j < n; ++j) {
                const float a = TWO_PI * (float)j / (float)n, b = TWO_PI * (float)(j + 1) / (float)n, r = .52f;
                auto at = [&](float t, float g) { return Vec3(r * std::sin(t) * std::cos(g), r * std::cos(t), r * std::sin(t) * std::sin(g)); };
                const float s = spread((uint32_t)(i * 40 + j));
                Mesh& t = s > .9f ? q.glow : q.of(K::Metal);
                const Vec3 face = at(.5f * (t0 + t1), .5f * (a + b)), col = s > .9f ? hue[(i + j) % 4] : Vec3(.4f, .42f, .46f) * (.6f + s);
                if (i == 0) tri(t, face, at(t0, a), at(t1, a), at(t1, b), col);
                else if (i == rows - 1) tri(t, face, at(t1, a), at(t0, a), at(t0, b), col);
                else facing(t, face, at(t0, a), at(t0, b), at(t1, b), at(t1, a), col);
            }
        }
        mirror = m.add(std::move(q), 45, true);
    }
    {
        NyPart q;                                                  // what the ball throws on the floor
        for (int i = 0; i < 44; ++i) {
            const float a = 2.39996f * (float)i, r = .6f + 3.2f * std::sqrt(spread((uint32_t)i + 60)), s = .05f + .05f * spread((uint32_t)i);
            const Vec3 c(r * std::cos(a), 0, r * std::sin(a)), x = Vec3(std::cos(a), 0, std::sin(a)) * (2.2f * s),
                                                               z = Vec3(-std::sin(a), 0, std::cos(a)) * s;
            facing(q.glow, kUp, c - x, c + z, c + x, c - z, Vec3(1, .95f, .85f));
        }
        dots = m.add(std::move(q), 30, true);
    }
    {
        NyPart q;                                                  // a lamp that turns its head, its beam to the floor
        rod(q.of(K::Enamel), Vec3(0, .16f, 0), Vec3(0, -.18f, 0), .11f, .14f, kBlack * 2.4f, 10);
        rod(q.glow, Vec3(0, -.18f, 0), Vec3(0, -.19f, 0), .12f, .12f, Vec3(1, .9f, .8f), 10);
        for (int i = 0; i < 3; ++i) {
            const float a = 2.094f * (float)i;
            beam(q.glow, Vec3(.10f * std::cos(a), -.2f, .10f * std::sin(a)), Vec3(.42f * std::cos(a), -5.3f, .42f * std::sin(a)), .003f,
                 Vec3(.8f, .55f, .9f));
        }
        head = m.add(std::move(q), 45, true);
    }
    {
        NyPart q;                                                  // a record, its label off centre enough to show it turns
        rod(q.of(K::Moulded), Vec3(0, 0, 0), Vec3(0, .008f, 0), .17f, .17f, kBlack * 1.2f, 18);
        rod(q.of(K::Moulded), Vec3(0, .008f, 0), Vec3(0, .011f, 0), .055f, .055f, kRed, 12);
        facing(q.of(K::Paper), kUp, Vec3(-.05f, .013f, .01f), Vec3(.0f, .013f, .01f), Vec3(.0f, .013f, .03f), Vec3(-.05f, .013f, .03f), kPaper);
        for (float r : { .08f, .12f })
            facing(q.of(K::Metal), kUp, Vec3(r, .0095f, -.012f), Vec3(r + .03f, .0095f, -.02f), Vec3(r + .03f, .0095f, .02f), Vec3(r, .0095f, .012f),
                   kSilver * .6f);
        disc = m.add(std::move(q), 14);
    }
    {
        NyPart q;
        const Face f{ Vec3(), Vec3(1, 0, 0), Vec3(0, 0, -1), 0 };
        crate(q.glow, f, -.15f, .15f, 0, 1, -.03f, .03f, Vec3(.35f, .8f, 1.0f), kNoFoot);
        level = m.add(std::move(q), 45, true);
    }
    for (int i = 0; i < 2; ++i) {
        NyPart q;
        rod(q.glow, Vec3(), Vec3(0, 0, 11), .010f, .010f, i ? kNeonGreen : kNeonRed, 5);
        laser[i] = m.add(std::move(q), 45, true);
    }
    m.each([=](VenueNow& n) {
        const float beat = n.t * 2.05f, b = frac(beat);            // a hundred and twenty-three to the minute
        const uint32_t k = (uint32_t)beat, bar_ = k / 16;
        const float quarter = HALF_PI * (float)(k % 4);
        n.at(tiles_[(k / 2 + bar_) % 4], 18, kGlassY, 11.5f, quarter);
        n.at(mirror, 18, 5.25f, 11.5f, .7f * n.t);
        n.at(dots, 18, kGlassY + .006f, 11.5f, -.35f * n.t);
        for (int i = 0; i < 6; ++i) {
            const float u = i < 3 ? 14.0f + 4.0f * (float)i : 14.0f + 4.0f * (float)(i - 3), ph = .9f * (float)i;
            n.spun(head, u, 6.05f, i < 3 ? 8.0f : 15.0f, 0, .40f * std::sin(.8f * n.t + ph) * (i < 3 ? -1.0f : 1.0f),
                   .9f * std::sin(.55f * n.t + ph));
        }
        for (float s : { -1.0f, 1.0f }) n.at(disc, kBooth.x + .85f * s, kBooth.y + 1.095f, kBooth.z + .02f, 3.49f * n.t);
        for (int i = 0; i < 16; ++i) {                             // the bars jump on the beat and sink back
            const float w = spread(k * 16 + (uint32_t)i), last = spread((k + 1) * 16 + (uint32_t)i),
                        h = .15f + 2.6f * lerpf(w, last * .6f, b) * (1 - .5f * b);
            n.frame(level, Vec3(1, 0, 0), Vec3(0, h, 0), Vec3(0, 0, 1), Vec3(14.98f + .403f * (float)i, kFoot + 1.02f, 22.4f));
        }
        if (bar_ % 3 == 1) for (int i = 0; i < 8; ++i) {           // one passage in three has the lasers, over everybody's head
            const float a = PI + (float)(i - 3) * .16f + .25f * std::sin(.9f * n.t), up = .10f + .07f * std::sin(1.3f * n.t + (float)i);
            const Vec3 d(std::sin(a) * std::cos(up), std::sin(up), std::cos(a) * std::cos(up)), x = normalize(cross(kUp, d));
            n.frame(laser[i & 1], x, cross(d, x), d, Vec3(18.0f, 3.4f, 17.6f));
        }
    });
}

} } // namespace pm::nyven
