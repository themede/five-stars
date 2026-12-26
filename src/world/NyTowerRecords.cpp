// NyTowerRecords.cpp - Beacon Studios, the floors one only hears: the radio station, the
// record studios with their glass and their silence, the tapes of everything ever sent out,
// and the rooms where it is sung wrong forty times first.
#include "NyTowerStudio.h"

namespace pm { namespace nytower {
using namespace nymesh;

void onAir(Storey& k, const Face& f, float x, float y, bool lit, const char* text) {
    NyPart& q = k.part(shifted(f, x));
    bar(q.of(K::Metal), f, x - .34f, x + .34f, y, y + .22f, 0, .10f, kStageBlack * 1.6f, 0);
    if (lit) {
        panel(q.glow, f, x - .31f, x + .31f, y + .03f, y + .19f, .102f, Vec3(.85f, .06f, .03f));
        written(q.glow, f, x, y + .065f, .095f, .56f, text, .106f, kPaper * 1.35f);
    } else {
        panel(q.of(K::Plaster), f, x - .31f, x + .31f, y + .03f, y + .19f, .102f, Vec3(.16f, .02f, .02f));
        written(q.of(K::Plaster), f, x, y + .065f, .095f, .56f, text, .106f, Vec3(.40f, .24f, .20f));
    }
}
void mixingDesk(Storey& k, const Face& f, float wide, int channels) {
    NyPart& q = k.part(f);
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster), &w = q.of(K::Wood);
    const float a = .5f * wide;
    for (float x : { -a, a - .08f }) crate(w, f, x, x + .08f, 0, .98f, -.82f, .02f, kWalnut * 1.6f, 0);
    crate(m, f, -a + .08f, a - .08f, .18f, .70f, -.70f, -.30f, kSlate, 0);
    crate(w, f, -a, a, .70f, .76f, -.04f, .08f, kWalnut * 1.6f, 0);                                   // where the elbows go
    // One leaning field: a fader at the bottom of every strip, dials in the middle, a lamp on top.
    const Vec3 up = normalize(kUp * .32f - f.n), out = normalize(kUp + f.n * .32f), o = f.at(0, .76f, -.04f);
    block(m, o + up * .36f, f.r * (a - .08f), up * .36f, out * .018f, kSlate * 1.7f);
    const float step = (wide - .24f) / (float)channels;
    Dice g((uint32_t)channels * 7u + (uint32_t)k.n);
    static const Vec3 cap[4] = { { .55f, .10f, .06f }, { .10f, .24f, .48f }, { .55f, .42f, .08f }, { .14f, .36f, .18f } };
    for (int i = 0; i < channels; ++i) {
        const Vec3 c = o + f.r * (-a + .12f + step * ((float)i + .5f)) + out * .019f;
        block(p, c + up * .13f, f.r * .004f, up * .095f, out * .002f, kStageBlack);
        block(p, c + up * g.in(.06f, .19f) + out * .008f, f.r * (.3f * step), up * .012f, out * .010f, i % 8 == 7 ? kPaper : kSteel * 1.3f);
        for (int j = 0; j < 4; ++j) {
            const Vec3 d = c + up * (.29f + .085f * (float)j);
            rod(m, d, d + out * .022f, .3f * step, .24f * step, cap[(j + i / 8) % 4], 6);
        }
        if (g.chance(.5f)) block(q.glow, c + up * .625f, f.r * .006f, up * .006f, out * .004f, g.chance(.3f) ? kNeonRed : kNeonGreen * .7f);
    }
    const Vec3 b = o + up * .70f;                                    // the bridge with its needles
    for (int i = 0; i < 8; ++i) {
        const Face v{ b + f.r * (-a + .3f + (wide - .6f) * (float)i / 7.0f), f.r, f.n, 0 };
        crate(m, v, -.09f, .09f, 0, .20f, -.10f, .02f, kSlate * 1.4f, 0);
        panel(q.glow, v, -.075f, .075f, .03f, .17f, .022f, Vec3(.70f, .58f, .32f));
        beam(p, v.at(0, .04f, .026f), v.at(g.in(-.05f, .04f), .145f, .026f), .003f, kStageBlack);
    }
    k.solid(f, -a, a, 0, 1.0f, -.86f, .06f, Surface::Metal);
}
void tapeMachine(Storey& k, const Face& f, float x) {
    NyPart& q = k.part(shifted(f, x));
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    bar(m, f, x - .33f, x + .33f, .06f, 1.62f, .02f, .56f, kSteel * .8f, kNoFoot);
    bar(m, f, x - .31f, x + .31f, .86f, 1.60f, .56f, .575f, kSlate * 1.8f, 0);
    for (float s : { -.155f, .155f }) {
        const Vec3 c = f.at(x + s, 1.38f, .576f);
        const float full = s < 0 ? .12f : .085f;                    // one side fills as the other empties
        rod(m, c, c + f.n * .02f, .145f, .145f, kChrome, 18);
        rod(p, c + f.n * .021f, c + f.n * .026f, full, full, Vec3(.10f, .055f, .03f), 18);
        rod(m, c + f.n * .026f, c + f.n * .04f, .04f, .035f, kChrome, 9);
        for (int i = 0; i < 3; ++i) {
            const float a = TWO_PI * (float)i / 3.0f + s;
            beam(m, c + f.n * .03f, c + f.n * .03f + (f.r * std::sin(a) + kUp * std::cos(a)) * .14f, .012f, kChrome);
        }
    }
    bar(m, f, x - .12f, x + .12f, 1.05f, 1.14f, .575f, .62f, kStageBlack * 2, 0);
    for (float s : { -.17f, .17f }) panel(q.glow, f, x + s - .06f, x + s + .06f, .90f, .98f, .579f, Vec3(.66f, .54f, .30f));
    for (int i = 0; i < 5; ++i) bar(p, f, x - .12f + .05f * (float)i, x - .085f + .05f * (float)i, .985f, 1.02f, .575f, .59f, i == 4 ? kRed * 1.4f : kPaper * .8f, 0);
    k.solid(f, x - .33f, x + .33f, 0, 1.62f, 0, .60f, Surface::Metal);
}
void gearRack(Storey& k, const Face& f, float x, uint32_t seed) {
    NyPart& q = k.part(shifted(f, x));
    Mesh& m = q.of(K::Metal);
    Dice g(seed + 3u);
    bar(m, f, x - .29f, x + .29f, 0, 2.0f, .02f, .60f, kStageBlack * 1.8f, kNoFoot);
    for (float y = .14f; y < 1.80f;) {
        const float h = .045f * (float)(1 + g.n(4)), c = y + .5f * h;
        const int kind = g.n(4);
        bar(m, f, x - .25f, x + .25f, y, y + h - .006f, .60f, .612f, kSlate * g.in(1.0f, 2.8f), 0);
        if (h > .08f && kind == 0) panel(q.glow, f, x - .20f, x - .02f, y + .02f, y + h - .03f, .615f, Vec3(.10f, .42f, .22f));
        else if (h > .08f && kind == 1) for (int i = 0; i < 3; ++i) rod(m, f.at(x - .18f + .09f * (float)i, c, .612f), f.at(x - .18f + .09f * (float)i, c, .635f), .022f, .018f, kChrome, 7);
        for (int i = 0; i < 3; ++i) if (g.chance(.5f)) bar(q.glow, f, x + .10f + .04f * (float)i, x + .115f + .04f * (float)i, c - .008f, c + .006f, .612f, .618f, g.chance(.3f) ? kNeonGold : kNeonGreen * .7f, 0);
        y += h;
    }
    k.solid(f, x - .29f, x + .29f, 0, 2.0f, 0, .63f, Surface::Metal);
}
void softWall(Storey& k, const Face& f, float x0, float x1, const Vec3& a, const Vec3& b) {
    const int n = std::max(1, (int)(x1 - x0));
    const float s = (x1 - x0) / (float)n;
    for (int i = 0; i < n; ++i) {
        const float x = x0 + s * (float)i;
        NyPart& q = k.part(shifted(f, x + .5f * s));
        if (i % 3 == 1) {                                            // slats of uneven depth throw it about instead
            const float t = (s - .06f) / 7.0f;
            for (int j = 0; j < 7; ++j) bar(q.of(K::Wood), f, x + .03f + t * (float)j, x + .02f + t * ((float)j + .8f), .25f, 2.5f, 0, .04f + .025f * (float)((j * 3) % 4), kOak * 1.2f, 0);
        } else for (int r = 0; r < 2; ++r) bar(q.of(K::Plaster), f, x + .03f, x + s - .03f, .25f + 1.14f * (float)r, 1.36f + 1.14f * (float)r, 0, .06f, (i + r) & 1 ? a : b, 0);
    }
}
void goldDiscs(Storey& k, const Face& f, float x0, float x1, float y) {
    const int n = std::max(1, (int)((x1 - x0) / .62f));
    for (int i = 0; i < n; ++i) {
        const float x = lerpf(x0, x1, ((float)i + .5f) / (float)n);
        NyPart& q = k.part(shifted(f, x));
        bar(q.of(K::Wood), f, x - .25f, x + .25f, y, y + .62f, 0, .025f, kStageBlack * 2, 0);
        panel(q.of(K::Linen), f, x - .22f, x + .22f, y + .03f, y + .59f, .028f, i % 3 == 2 ? kBeaconBlue * 2 : kLinen * .8f);
        rod(q.of(K::Metal), f.at(x, y + .36f, .028f), f.at(x, y + .36f, .036f), .19f, .19f, i % 4 == 1 ? kChrome : kGold * 1.5f, 22);
        rod(q.of(K::Plaster), f.at(x, y + .36f, .036f), f.at(x, y + .36f, .039f), .065f, .065f, kBeacon, 12);
        bar(q.of(K::Bronze), f, x - .08f, x + .08f, y + .07f, y + .12f, .028f, .034f, kBrass, 0);
    }
}
void barreMirror(Storey& k, const Face& f, float x0, float x1) {
    for (float x = x0; x < x1 - .4f; x += 1.6f) mirrorOn(k.w, f, x + .02f, std::min(x1, x + 1.6f) - .02f, .12f, 2.35f, kSteel);
    NyPart& q = k.part(shifted(f, .5f * (x0 + x1)));
    rod(q.of(K::Wood), f.at(x0, 1.05f, .22f), f.at(x1, 1.05f, .22f), .024f, .024f, kOak * 1.4f, 8);
    for (float x = x0 + .3f; x < x1; x += 1.6f) beam(q.of(K::Chrome), f.at(x, 1.02f, .02f), f.at(x, 1.05f, .22f), .012f, kChrome);
}

namespace {
void swing(NyPart& q, const Vec3& from, const Vec3& mid, const Vec3& to) {      // the arm a microphone hangs from
    Mesh& m = q.of(K::Metal);
    rod(m, from, from + kUp * .06f, .04f, .04f, kSlate * 2, 8);
    beam(m, from, mid, .010f, kChrome);
    beam(m, mid, to, .010f, kChrome);
    rod(q.of(K::Plaster), to, to - kUp * .15f, .035f, .032f, kSlate * 1.4f, 9);
    ball(m, to - kUp * .16f, Vec3(.036f, .03f, .036f), kChrome, 4, 8);
}
// A disc lying on something, with its label.
void disc(NyPart& q, const Vec3& c, float r, const Vec3& label) {
    rod(q.of(K::Plaster), c, c + kUp * .004f, r, r, kStageBlack, 18);
    rod(q.of(K::Plaster), c + kUp * .005f, c + kUp * .007f, .33f * r, .33f * r, label, 10);
}
// Two decks and a microphone: the face looks at who speaks to the city.
void deckDesk(const Den& e, const Face& f, bool guests) {
    NyPart& q = e.k.part(f);
    Mesh &w = q.of(K::Wood), &m = q.of(K::Metal);
    crate(w, f, -1.35f, 1.35f, .70f, .76f, -.95f, 0, kOak * 1.2f, 0);
    for (float x : { -1.30f, 1.24f }) crate(w, f, x, x + .06f, 0, .70f, -.90f, -.05f, kStageBlack * 2, kNoFoot);
    crate(w, f, -1.24f, 1.24f, .08f, .70f, -.90f, -.84f, kBeacon * .8f, 0);
    for (float s : { -.95f, .95f }) {
        crate(m, f, s - .24f, s + .24f, .76f, .84f, -.55f, -.10f, kSteel * .9f, 0);
        rod(m, f.at(s, .84f, -.33f), f.at(s, .865f, -.33f), .17f, .17f, kSlate, 18);
        disc(q, f.at(s, .866f, -.33f), .155f, s < 0 ? kRed : kBeacon * 1.4f);
        beam(m, f.at(s + .19f, .89f, -.50f), f.at(s + .09f, .885f, -.26f), .008f, kChrome);
    }
    crate(m, f, -.42f, .42f, .76f, .84f, -.42f, -.06f, kSlate * 1.6f, 0);
    for (int i = 0; i < 6; ++i) {
        const float x = -.33f + .13f * (float)i;
        rod(m, f.at(x, .84f, -.16f), f.at(x, .87f, -.16f), .035f, .03f, i == 2 ? kRed : kStageBlack * 2, 9);
        crate(q.glow, f, x - .02f, x + .02f, .84f, .846f, -.35f, -.31f, i & 1 ? kNeonGreen * .7f : kNeonGold, 0);
    }
    swing(q, f.at(-.55f, .76f, -.75f), f.at(-.70f, 1.45f, -.60f), f.at(-.12f, 1.28f, -.02f));
    if (guests) for (float s : { -.6f, .6f }) {
        swing(q, f.at(s + .2f, .76f, -.70f), f.at(s + .4f, 1.35f, -.90f), f.at(s, 1.22f, -1.02f));
        const Face g = shifted(f, s, -1.42f);
        chair(e.k.part(g), g, Seat::Slat, kBeacon);
        at(e.k.spot(g, 0, 0, FolkAct::SitTalk, TowerUse::Meet, "guest of the show"), 9, 23, .76f);
    }
    e.k.solid(f, -1.35f, 1.35f, 0, .82f, -.95f, 0);
}
void recordWall(Storey& k, const Face& f, float x0, float x1, int rows) {      // spines, a thousand to a yard
    NyPart& q = k.part(shifted(f, .5f * (x0 + x1)));
    static const Vec3 col[6] = { { .46f, .09f, .05f }, { .08f, .16f, .30f }, { .52f, .44f, .30f }, { .09f, .22f, .14f }, { .05f, .05f, .06f }, { .50f, .32f, .08f } };
    const float top = .125f + .36f * (float)rows;
    for (int r = 0; r <= rows; ++r) bar(q.of(K::Wood), f, x0, x1, .10f + .36f * (float)r, .125f + .36f * (float)r, 0, .34f, kOak, 0);
    const int bays = std::max(1, (int)((x1 - x0) / .9f));
    for (int i = 0; i <= bays; ++i) {
        const float x = lerpf(x0, x1, (float)i / (float)bays);
        bar(q.of(K::Wood), f, x - .012f, x + .012f, 0, top, 0, .345f, kOak, kNoFoot);
    }
    for (int r = 0; r < rows; ++r) for (float x = x0 + .03f; x < x1 - .05f;) {
        const float b = std::min(x + k.g.in(.03f, .13f), x1 - .03f);
        if (!k.g.chance(.05f)) panel(q.of(K::Plaster), f, x, b, .125f + .36f * (float)r, .44f + .36f * (float)r, .31f - k.g.in(0, .02f), k.g.of(col) * k.g.in(.8f, 1.2f));
        x = b;
    }
    k.solid(f, x0, x1, 0, top, 0, .34f);
}

// --------------------------------------------------------------- radio ---
// The glass between those who talk and those who watch the needles is in the wall this
// room shares with the one before it in the row.
void watchPane(const Den& e, const DoorSpec& s) {
    const Box3 b = e.k.box(e.room);
    const float a = b.v0 + 1.5f, c = b.v1 - 2.6f;
    if (c - a > 1) e.k.pane(e.room, (e.way + 1) & 3, a, c, 1.0f, 2.25f, s.casing, 2);
}
void broadcast(const Den& e) {
    softWall(e.k, e.left(), 1.3f, e.d - .3f, kBeaconBlue * 2.4f, kFelt * 1.6f);
    const Face f = e.at(.48f * e.w, .60f * e.d + .4f, ToDoor), s = turnedBack(shifted(f, 0, .55f));
    deckDesk(e, f, true);
    deskChair(e.k.w, s, kLeather);
    at(e.k.spot(s, 0, 0, FolkAct::SitTalk, TowerUse::Work, "announcer"), 6, 24, .76f);
    e.k.act(f, -1.75f, -.3f, TowerAct::OnAir, "Say something to the city", kShowRadio, .8f);
    clockOn(e.k.w, e.front(), .5f * e.w, 2.3f, .22f);
    onAir(e.k, e.front(), .5f * e.w + .9f, 2.2f, true);
    e.rug(.48f * e.w - 1.8f, .48f * e.w + 1.8f, .35f * e.d, .60f * e.d + 1.4f, kBeacon * .6f, kFelt);
    e.dish(.48f * e.w, .60f * e.d, 80, kBeacon, .6f);
    e.spots(2.6f, 45);
}
void engineer(const Den& e) {
    const float x = e.w - 1.2f, z = .52f * e.d + .2f;
    mixingDesk(e.k, e.at(x, z, ToLeft), clampf(e.d - 4.2f, 1.6f, 2.6f), 16);
    const Face s = e.at(x - .65f, z, ToRight), l = e.left(), f = e.farWall();
    deskChair(e.k.w, s, kSlate);
    at(e.k.spot(s, 0, 0, FolkAct::SitType, TowerUse::Work, "radio engineer"), 6, 24, .78f);
    for (int i = 0; i < 3 && 2.3f + .72f * (float)i < l.len; ++i) tapeMachine(e.k, l, 1.8f + .72f * (float)i);
    e.k.act(l, 1.8f, 1.1f, TowerAct::Record, "Put on a tape", 10, .8f);
    for (int i = 0; i < 2 && 2.7f + .62f * (float)i < f.len; ++i) gearRack(e.k, f, .5f + .62f * (float)i, (uint32_t)(i + e.room));
    onAir(e.k, e.right(), .5f * e.d, 2.4f, true);
    e.spots(2.4f, 50);
}
// The noise maker's corner: a door in a frame, a sheet of tin, a wind drum, gravel in trays.
void noises(const Den& e) {
    const Face d = e.at(e.w - 1.9f, e.d - 1.3f, ToDoor), t = e.at(e.w - 3.9f, e.d - 1.2f, ToDoor), h = e.at(.5f * e.w + .8f, e.d - 1.0f, ToDoor);
    NyPart& q = e.k.part(d);
    Mesh &w = q.of(K::Wood), &m = q.of(K::Metal);
    for (float x : { -.52f, .46f }) crate(w, d, x, x + .06f, 0, 2.05f, -.08f, .08f, kWalnut * 1.8f, kNoFoot);
    crate(w, d, -.52f, .52f, 2.05f, 2.12f, -.08f, .08f, kWalnut * 1.8f, 0);
    crate(w, d, -.46f, .46f, .02f, 2.05f, -.02f, .03f, kOak, 0);
    ball(m, d.at(.36f, 1.0f, .06f), Vec3(.035f, .035f, .035f), kBrass, 5, 8);
    rod(m, d.at(-.2f, 1.5f, .03f), d.at(-.2f, 1.42f, .06f), .02f, .02f, kBrass, 6);
    e.k.solid(d, -.52f, .52f, 0, 2.1f, -.10f, .10f);
    at(e.k.spot(d, -.1f, .7f, FolkAct::OnHips, TowerUse::Work, "maker of noises", true), 14, 22);

    Mesh& g = e.k.part(t).of(K::Metal);
    for (float x : { -.5f, .5f }) rod(g, t.at(x, 0, 0), t.at(x, 1.95f, 0), .02f, .02f, kSlate * 2, 6);
    rod(g, t.at(-.5f, 1.95f, 0), t.at(.5f, 1.95f, 0), .02f, .02f, kSlate * 2, 6);
    crate(g, t, -.40f, .40f, .75f, 1.88f, -.004f, .004f, kChrome, 0);
    e.k.solid(t, -.5f, .5f, 0, 1.95f, -.05f, .05f, Surface::ThinMetal);
    e.k.act(t, .1f, .7f, TowerAct::Record, "Shake the thunder", 11, .8f);

    NyPart& b = e.k.part(h);
    for (float x : { -.4f, .4f }) crate(b.of(K::Wood), h, x - .03f, x + .03f, 0, .8f, -.25f, .25f, kOak, kNoFoot);
    rod(b.of(K::Wood), h.at(-.36f, .78f, 0), h.at(.36f, .78f, 0), .26f, .26f, kLinen * .7f, 14);
    beam(b.of(K::Brushed), h.at(.43f, .78f, 0), h.at(.52f, .95f, 0), .014f, kSteel);
    e.k.solid(h, -.45f, .45f, 0, 1.0f, -.27f, .27f);
    for (int i = 0; i < 3; ++i) {
        const Face o = e.at(1.0f + .85f * (float)i, e.d - .9f, ToDoor);
        crate(e.k.part(o).of(K::Wood), o, -.36f, .36f, 0, .12f, -.3f, .3f, kOak * .9f, kNoFoot);
        crate(e.k.part(o).of(K::Plaster), o, -.33f, .33f, .10f, .124f, -.27f, .27f, i == 0 ? kConcrete : i == 1 ? Vec3(.50f, .40f, .27f) : Vec3(.20f, .28f, .10f), 0);
    }
}
void radioPlay(const Den& e) {                                  // a storm, a door, a horse: all in one room, by hand
    for (const Face& s : { e.left(), e.right() }) softWall(e.k, s, 1.4f, s.len - 1.4f, Vec3(.34f, .16f, .10f), kFelt * 1.6f);
    const float c = .40f * e.w;
    for (float s : { -1.2f, 1.2f }) {                           // four at two microphones, scripts in hand
        const Face m = e.at(c + s, .56f * e.d, ToDoor);
        microphone(e.k.w, m, 1.45f);
        for (float o : { -.45f, .45f }) at(e.k.spot(m, o, .75f, o < 0 ? FolkAct::Paper : FolkAct::Talk, TowerUse::Work, "actor", true), 14, 22);
    }
    e.k.act(e.at(c, .56f * e.d, ToDoor), 0, .9f, TowerAct::OnAir, "Read the villain's part", kShowPlay, .7f);
    noises(e);
    const Face p = e.at(1.3f, .52f * e.d, ToLeft);
    piano(e.k.w, p, false);
    e.k.act(p, 0, -.9f, TowerAct::Piano, "Play the sad bit", 3, .8f);
    onAir(e.k, e.front(), .5f * e.w, 2.35f, false);
    e.spots(2.4f, 65);
}
void recordLibrary(const Den& e) {
    const Face l = e.left(), r = e.right(), d = e.at(.5f * e.w, .60f * e.d, ToDoor);
    recordWall(e.k, l, 1.4f, l.len - .2f, 6);
    recordWall(e.k, r, .2f, r.len - 1.4f, 6);
    workplace(e.k, d, Desk::Clerk, false, "record librarian", 8, 18);
    disc(e.k.part(d), d.at(.38f, .77f, -.3f), .15f, kBeacon);
    e.k.act(l, .5f * l.len + .4f, .85f, TowerAct::Read, "Look for that song", 20, 1.0f);
    at(e.k.spot(r, .4f * r.len, .85f, FolkAct::Shelf, TowerUse::Work, "disc jockey", true), 10, 20);
    e.troughs(2.8f, 65);
}
void newsWriters(const Den& e) {
    const int n = std::max(1, (int)((e.w - 1.2f) / 1.9f));
    for (int i = 0; i < n; ++i) workplace(e.k, e.at(e.w * ((float)i + .5f) / (float)n, .66f * e.d, ToDoor), Desk::Steel, i & 1, "radio news writer", 5.0f + 4 * (float)(i % 2), 14.0f + 6 * (float)(i % 2));
    board(e.k.w, e.left(), .5f * e.d, 1.05f, std::min(2.6f, e.d - 2.6f), 1.0f, true);
    clockOn(e.k.w, e.front(), .5f * e.w, 2.35f, .2f);
    e.k.act(e.at(.5f * e.w / (float)n, .66f * e.d, ToDoor), 0, .75f, TowerAct::Write, "Write the four o'clock news", 31, .8f);
    e.troughs(2.8f, 75);
}
void clerks(const Den& e) {                                     // royalties, rights, copies of parts: paper that songs leave behind
    DeskField q;
    q.what = "rights clerk"; q.cloth = kBeacon * .7f; q.partitions = true;
    e.desks(.8f, e.w - .8f, 1.8f, e.d - .6f, ToDoor, q);
    cabinets(e.k.w, e.left(), 1.5f, std::max(1, std::min(6, (int)((e.d - 2.2f) / .47f))), kSage);
    e.troughs(3, 80);
}

// ------------------------------------------------------------- records ---
void gobo(const Den& e, float x, float z, int looks) {          // a screen on wheels, felt one side, wood the other
    const Face f = e.at(x, z, looks);
    NyPart& q = e.k.part(f);
    crate(q.of(K::Wood), f, -.62f, .62f, .10f, 1.45f, -.05f, 0, kOak * 1.1f, 0);
    crate(q.of(K::Plaster), f, -.58f, .58f, .14f, 1.41f, 0, .04f, Vec3(.40f, .16f, .08f), 0);
    for (float s : { -.55f, .55f }) crate(q.of(K::Metal), f, s - .03f, s + .03f, 0, .10f, -.25f, .25f, kSlate, kNoFoot);
    e.k.solid(f, -.62f, .62f, 0, 1.45f, -.06f, .05f);
}
void amplifier(const Den& e, float x, float z, int looks) {
    const Face f = e.at(x, z, looks);
    NyPart& q = e.k.part(f);
    crate(q.of(K::Wood), f, -.33f, .33f, .02f, .62f, -.14f, .14f, kStageBlack * 1.6f, 0);
    panel(q.of(K::Linen), f, -.29f, .29f, .05f, .47f, .143f, kLinen * .5f);
    crate(q.of(K::Chrome), f, -.29f, .29f, .50f, .59f, .14f, .15f, kChrome, 0);
    crate(q.glow, f, .22f, .245f, .53f, .56f, .15f, .156f, kNeonRed, 0);
    e.k.solid(f, -.33f, .33f, 0, .62f, -.14f, .15f);
}
void liveRoom(const Den& e) {
    softWall(e.k, e.left(), 1.4f, e.d - .4f, Vec3(.42f, .22f, .08f), kBeaconBlue * 2.2f);
    const float c = .5f * e.w;
    e.rug(c - 2.6f, c + 2.6f, .42f * e.d, e.d - 1.2f, Vec3(.34f, .07f, .05f), kGold * .7f);
    // The band stands as it will sound: drums at the back between screens, the rest round them.
    const Face d = e.at(c, e.d - 2.0f, ToDoor), p = e.at(2.0f, .55f * e.d + .3f, ToRight), v = e.at(c - .3f, .40f * e.d, ToDoor), g = e.at(c + 1.6f, .52f * e.d, ToDoor);
    drums(e.k.w, d, kBeacon * 1.2f);
    for (float s : { -1.55f, 1.55f }) gobo(e, c + s, e.d - 2.0f, s < 0 ? ToRight : ToLeft);
    at(e.k.spot(d, 0, -.72f, FolkAct::Sit, TowerUse::Work, "drummer"), 13, 24);
    piano(e.k.w, turnedBack(p), e.w > 8.5f);
    e.k.act(p, 0, .85f, TowerAct::Piano, "Sit down at the studio piano", 4, .8f);
    if (e.w > 8) {
        doubleBass(e.k.w, e.at(e.w - 1.9f, .66f * e.d, ToLeft));
        at(e.k.spot(e.at(e.w - 2.7f, .66f * e.d - .6f, ToLeft), 0, 0, FolkAct::Stand, TowerUse::Work, "bass player"), 13, 23);
    }
    for (float s : { -2.4f, 2.4f }) amplifier(e, c + s, e.d - .9f, ToDoor);
    at(e.k.spot(g, 0, 0, FolkAct::Guitar, TowerUse::Work, "guitar player"), 13, 23);
    microphone(e.k.w, shifted(g, 0, .65f), 1.1f);
    microphone(e.k.w, v, 1.5f);
    e.k.act(v, 0, .7f, TowerAct::Record, "Sing a take", 1, .8f);
    at(e.k.spot(e.at(c - 1.8f, .5f * e.d, ToDoor), 0, 0, FolkAct::Sax, TowerUse::Work, "saxophone player"), 14, 22);
    for (float x : { .7f, e.w - .7f }) speaker(e.k.w, e.at(x, e.d - .8f, ToDoor), 0, 0, .5f, 1.1f, .4f, 2);
    onAir(e.k, e.front(), .5f * e.w, 2.3f, true, "RECORDING");
    e.spots(2.6f, 60);
}
void controlRoom(const Den& e) {                                // everything a hand can reach without leaving the chair
    const float z = .52f * e.d + .1f, x = e.w - 1.5f, wide = clampf(e.d - 3.6f, 1.8f, 4.2f);
    mixingDesk(e.k, e.at(x, z, ToLeft), wide, (int)(wide * 8));
    for (float o : { -.24f, .24f }) {
        const Face s = e.at(x - .65f, z + o * wide, ToRight);
        deskChair(e.k.w, s, kLeather);
        at(e.k.spot(s, 0, 0, FolkAct::SitType, TowerUse::Work, o < 0 ? "producer" : "sound engineer"), 13, 24, .78f);
    }
    e.k.act(e.at(x, z, ToLeft), 0, .75f, TowerAct::Record, "Push the faders up", 2, .7f);
    const Face l = e.left(), f = e.farWall(), r = e.right();
    const float a = 1.6f, b = l.len - .5f;
    if (b - a > 2.2f) {
        const Face s = shifted(l, .5f * (a + b), .48f);
        sofa(e.k.w, s, std::min(2.4f, b - a), kLeather * 1.6f);
        for (float o : { -.6f, .6f }) at(e.k.spot(s, o, .1f, o < 0 ? FolkAct::SitDoze : FolkAct::SitTalk, TowerUse::Meet, "the band"), 13, 24);
    }
    for (int i = 0; i < 4 && 3.1f + .66f * (float)i < f.len; ++i) {
        const float q = .5f + .66f * (float)i;
        if (i < 2) tapeMachine(e.k, f, q); else gearRack(e.k, f, q, (uint32_t)(e.room + i));
    }
    for (float o : { .9f, r.len - 1.7f }) {                      // the two boxes everything is judged by
        NyPart& q = e.k.part(shifted(r, o));
        bar(q.of(K::Wood), r, o - .24f, o + .24f, 2.28f, 2.92f, .02f, .38f, kOak, 0);
        rod(q.of(K::Plaster), r.at(o, 2.49f, .38f), r.at(o, 2.49f, .39f), .17f, .16f, kStageBlack * 1.5f, 16);
        rod(q.of(K::Plaster), r.at(o, 2.79f, .38f), r.at(o, 2.79f, .39f), .08f, .07f, kStageBlack * 1.5f, 12);
    }
    e.spots(2.4f, 45);
}
void vocalBooth(const Den& e) {                                 // so quiet one hears one's own blood
    softWall(e.k, e.left(), 1.3f, e.d - .2f, kFelt * 1.7f, kBeacon * .7f);
    const Face v = e.at(.5f * e.w, .58f * e.d, ToRight), s = shifted(v, -1.1f);
    microphone(e.k.w, v, 1.5f);
    e.k.act(v, 0, .7f, TowerAct::Record, "Do the voice again, from the top", 3, .8f);
    chair(e.k.part(s), s, Seat::Stool, kBeacon);
    TowerSpot& t = at(e.k.spot(s, 0, 0, FolkAct::SitStool, TowerUse::Work, "singer"), 14, 23);
    t.seat = .74f;
    // A stand with the words on it.
    NyPart& q = e.k.part(v);
    const Vec3 up = normalize(kUp - v.n * .4f), out = normalize(v.n + kUp * .4f), c = v.at(.6f, 1.15f, .1f);
    lathe(q.of(K::Chrome), v.at(.6f, 0, .1f), { { .16f, 0 }, { .15f, .02f }, { .015f, .04f }, { .015f, 1.05f } }, kChrome, 9);
    block(q.of(K::Metal), c, v.r * .2f, up * .15f, out * .008f, kSlate);
    block(q.of(K::Paper), c + out * .012f, v.r * .14f, up * .12f, out * .003f, kPaper);
    e.rug(.5f * e.w - .9f, .5f * e.w + .9f, .3f * e.d, .85f * e.d, kBeaconBlue * 2, kFelt);
    e.dish(.5f * e.w, .58f * e.d, 55, kStageBlack * 2, .6f);
}
void pinball(const Den& e, const Face& p) {                     // the only instrument everyone in the house can play
    NyPart& q = e.k.part(p);
    Mesh &w = q.of(K::Wood), &m = q.of(K::Metal);
    crate(w, p, -.32f, .32f, .68f, .92f, .02f, 1.25f, kBeaconBlue * 2.4f, 0);
    crate(w, p, -.34f, .34f, .92f, 1.65f, .02f, .16f, kBeacon, 0);
    panel(q.glow, p, -.29f, .29f, 1.02f, 1.60f, .163f, Vec3(.55f, .30f, .12f));
    written(q.glow, p, 0, 1.42f, .10f, .54f, "MOONSHOT", .167f, kPaper * 1.35f);
    for (int i = 0; i < 5; ++i) panel(q.glow, p, -.22f + .1f * (float)i, -.17f + .1f * (float)i, 1.10f, 1.20f, .167f, kNeonRed * .7f);
    crate(q.of(K::Plaster), p, -.28f, .28f, .92f, .925f, .20f, 1.20f, Vec3(.10f, .26f, .22f), 0);
    for (int i = 0; i < 6; ++i) {
        const float x = -.18f + .18f * (float)(i % 3), d = .42f + .26f * (float)(i / 3);
        rod(q.glow, p.at(x, .925f, d), p.at(x, .955f, d), .045f, .04f, i & 1 ? kNeonGold * .9f : kNeonRed * .8f, 9);
    }
    for (float x : { -.28f, .28f }) for (float d : { .10f, 1.15f }) beam(m, p.at(x, 0, d), p.at(x, .70f, d), .02f, kChrome);
    e.k.solid(p, -.34f, .34f, 0, 1.6f, .02f, 1.25f);
    e.k.act(p, 0, 1.7f, TowerAct::Vend, "Put a coin in the pinball", 9, .8f);
}
void lounge(const Den& e) {                                     // where one waits for the drummer
    const Face l = e.left(), r = e.right();
    if (l.len > 4.2f) {
        const Face s = shifted(l, .5f * l.len + .4f, .48f);
        sofa(e.k.w, s, std::min(2.4f, l.len - 2.4f), kBeacon * .9f);
        for (float o : { -.5f, .5f }) e.k.spot(s, o, .1f, o < 0 ? FolkAct::SitPhone : FolkAct::SitDoze, TowerUse::Chat, "musician");
    }
    goldDiscs(e.k, l, 1.4f, l.len - .4f, 1.45f);
    pinball(e, shifted(r, .5f * r.len - .4f, .1f));
    e.spots(2.2f, 55);
}
void instruments(const Den& e) {
    const Face l = e.left(), r = e.right();
    // Guitars on hooks, cases under them, whatever is left on the shelves opposite.
    static const Vec3 body[4] = { { .55f, .26f, .06f }, { .05f, .05f, .05f }, { .46f, .06f, .04f }, { .60f, .50f, .30f } };
    for (int i = 0; 1.9f + .5f * (float)i < l.len; ++i) {
        const float x = 1.6f + .5f * (float)i;
        NyPart& q = e.k.part(shifted(l, x));
        rod(q.of(K::Wood), l.at(x, 1.02f, .05f), l.at(x, 1.02f, .13f), .18f, .18f, body[i % 4], 16);
        rod(q.of(K::Wood), l.at(x, 1.24f, .05f), l.at(x, 1.24f, .13f), .14f, .14f, body[i % 4], 16);
        rod(q.of(K::Plaster), l.at(x, 1.17f, .13f), l.at(x, 1.17f, .134f), .05f, .05f, kStageBlack, 12);
        bar(q.of(K::Varnished), l, x - .025f, x + .025f, 1.3f, 1.92f, .07f, .11f, kWalnut, 0);
        bar(q.of(K::Varnished), l, x - .045f, x + .045f, 1.90f, 2.06f, .02f, .09f, kWalnut * 1.4f, 0);
        bar(q.of(K::Plaster), l, x - .2f, x + .2f, .02f, .5f, .03f, .18f, kStageBlack * (i & 1 ? 1.2f : 2.2f), 0);
    }
    e.k.solid(l, 1.35f, l.len - .1f, 0, .5f, 0, .2f);
    stock(e.k.w.h, r, .3f, r.len - 1.5f, .3f, 4, .5f, .45f, Goods::Boxes, kOak);
    if (e.w > 5) drums(e.k.w, e.at(.5f * e.w, .55f * e.d, ToFar), kChrome);
    e.k.act(l, std::min(2.6f, .5f * l.len), .8f, TowerAct::Record, "Try the red guitar", 12, .8f);
    at(e.k.spot(r, .5f * r.len - .4f, .95f, FolkAct::Wipe, TowerUse::Work, "keeper of instruments", true), 11, 19, 1.0f);
    e.troughs(2.8f, 65);
}
void latheRoom(const Den& e) {                                  // the disc everything else is pressed from is cut here, once
    softWall(e.k, e.left(), 1.3f, e.d - .2f, kFelt * 1.6f, kBeaconBlue * 2.2f);
    const Face t = e.at(.55f * e.w, .55f * e.d, ToDoor), f = e.farWall();
    NyPart& q = e.k.part(t);
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    crate(m, t, -.75f, .75f, 0, .74f, -.6f, 0, kSteel * .7f, kNoFoot);
    crate(q.of(K::Granite), t, -.8f, .8f, .74f, .80f, -.64f, .04f, kGranite, 0);
    rod(m, t.at(-.15f, .80f, -.3f), t.at(-.15f, .90f, -.3f), .24f, .24f, kChrome, 24);
    rod(p, t.at(-.15f, .901f, -.3f), t.at(-.15f, .907f, -.3f), .22f, .22f, Vec3(.05f, .06f, .05f), 24);
    for (float c : { .12f, .16f, .20f }) for (int i = 0; i < 20; ++i) {      // the groove as far as it has got
        const float a = TWO_PI * (float)i / 20.0f, b = TWO_PI * (float)(i + 1) / 20.0f;
        beam(p, t.at(-.15f + c * std::sin(a), .908f, -.3f + c * std::cos(a)), t.at(-.15f + c * std::sin(b), .908f, -.3f + c * std::cos(b)), .002f, kSlate * 2);
    }
    rod(m, t.at(-.5f, 1.06f, -.3f), t.at(.6f, 1.06f, -.3f), .02f, .02f, kChrome, 8);
    crate(m, t, -.08f, .06f, .94f, 1.14f, -.38f, -.22f, kBeacon, 0);
    crate(m, t, .45f, .72f, .80f, 1.14f, -.45f, -.15f, kSlate * 1.7f, 0);
    rod(m, t.at(-.3f, .80f, -.55f), t.at(-.05f, 1.35f, -.45f), .02f, .02f, kStageBlack * 2, 7);          // a microscope to see it with
    rod(m, t.at(-.05f, 1.35f, -.45f), t.at(-.05f, 1.2f, -.36f), .035f, .03f, kStageBlack * 2, 8);
    e.k.solid(t, -.8f, .8f, 0, .95f, -.64f, .04f, Surface::Metal);
    at(e.k.spot(t, -.1f, .5f, FolkAct::Counter, TowerUse::Work, "cutter of discs", true), 11, 19, .8f);
    e.k.act(t, .6f, .55f, TowerAct::Record, "Cut a disc of your own", 4, .7f);
    for (int i = 0; i < 3 && 1.0f + .64f * (float)i < f.len; ++i) gearRack(e.k, f, .6f + .64f * (float)i, (uint32_t)(i * 5));
    e.dish(.55f * e.w, .55f * e.d, 70, kBeacon, .7f);
    e.spots(2.6f, 35);
}
void listening(const Den& e) {                                  // two very large boxes and one very good chair
    for (float x : { .22f, .78f }) speaker(e.k.w, e.at(x * e.w, e.d - .8f, ToDoor), 0, 0, .75f, 1.7f, .5f, 3);
    softWall(e.k, e.left(), 1.4f, e.d - .3f, kBeaconBlue * 2.2f, kFelt * 1.6f);
    goldDiscs(e.k, e.right(), .6f, e.d - 1.5f, 1.2f);
    const Face c = e.at(.5f * e.w, .36f * e.d + .2f, ToFar);
    chair(e.k.part(c), c, Seat::Club, kLeather * 1.5f);
    e.k.solid(c, -.38f, .38f, 0, .45f, -.38f, .38f);
    e.k.spot(c, 0, .05f, FolkAct::SitCrossed, TowerUse::Meet, "a man with golden ears");
    e.k.act(e.at(.5f * e.w, .62f * e.d, ToDoor), 0, 0, TowerAct::Record, "Hear it as it ought to be", 13, .9f);
    e.rug(.5f * e.w - 1.6f, .5f * e.w + 1.6f, .28f * e.d, e.d - 1.2f, Vec3(.22f, .08f, .06f), kFelt);
    e.spots(2.6f, 45);
}
void echo(const Den& e) {                                       // hard walls, one box shouting, one ear at the far end
    speaker(e.k.w, e.at(.5f * e.w, e.d - 1.0f, ToDoor), 0, 0, .7f, 1.2f, .45f, 2);
    microphone(e.k.w, e.at(.35f * e.w, .40f * e.d, ToFar), 1.6f);
    e.k.act(e.at(.6f * e.w, .5f * e.d, ToFar), 0, 0, TowerAct::Record, "Shout and wait", 15, 1.0f);
    e.spots(3, 40);
}
void machineRoom(const Den& e) {
    for (int i = 0; i < 5; ++i) {
        tapeMachine(e.k, e.left(), 1.7f + .74f * (float)i);
        gearRack(e.k, e.right(), .6f + .74f * (float)i, (uint32_t)i);
    }
    e.k.act(e.left(), 3.2f, 1.1f, TowerAct::Record, "Thread a tape", 16, .9f);
    e.troughs(3, 60);
}
void sleeves(const Den& e) {
    const Face t = e.at(.5f * e.w, .6f * e.d, ToDoor);
    const float a = .5f * e.w - 1.0f;
    static const Vec3 col[4] = { { .55f, .14f, .08f }, { .08f, .26f, .34f }, { .58f, .44f, .12f }, { .20f, .10f, .26f } };
    buffet(e.k.w, shifted(t, 0, .5f), -a, a, .9f, 1.0f, K::Wood, kBeaconBlue * 2, kPaper, 4);
    for (int i = 0; i < 8; ++i) {
        const Vec3 o = t.at(a * (-.85f + .24f * (float)i), .904f, i & 1 ? .22f : -.2f);
        block(e.k.part(t).of(K::Plaster), o, t.r * .15f, kUp * .003f, t.n * .15f, col[i % 4]);
        rod(e.k.part(t).of(K::Plaster), o + kUp * .003f, o + kUp * .006f, .09f, .09f, col[(i + 2) % 4], 14);
    }
    at(e.k.spot(t, 0, .95f, FolkAct::Counter, TowerUse::Work, "sleeve designer", true), 10, 18, .9f);
    goldDiscs(e.k, e.right(), .5f, e.d - 1.5f, 1.2f);
    e.troughs(3, 75);
}
void labelMeeting(const Den& e) {
    meetingRoom(e.k, e.room, e.way, kWalnut * 1.7f, kBeacon, true);
    goldDiscs(e.k, e.left(), 1.6f, e.d - .5f, 1.2f);
}
Furnish scout(const char* what) {
    OfficeLook o;
    o.desk = Desk::Boss; o.sofa = true; o.screen = false; o.what = what; o.from = 11; o.to = 20; o.cloth = kBeacon * .6f;
    return office(o);
}

// ---------------------------------------------------------- tapes, steps ---
void vault(const Den& e) {                                      // cans on edge, floor to ceiling, cold as a cellar
    e.racks(.1f, e.w - .1f, 1.3f, e.d - .1f, false, 1);
    e.troughs(3, 55);
}
void tapeHall(const Den& e) {
    const float side = .32f * e.w;
    e.racks(1.4f, side, 4.0f, e.d - 1.4f, false, 1);
    e.racks(e.w - side, e.w - 1.4f, 4.0f, e.d - 1.4f, false, 1);
    const Face c = e.at(.5f * e.w, 3.0f, ToDoor), w = e.front();
    buffet(e.k.w, c, -1.8f, 1.8f, 1.02f, .55f, K::Wood, kBeaconBlue * 2.2f, kOak, 5);
    at(e.k.spot(c, -.5f, -.95f, FolkAct::Counter, TowerUse::Work, "keeper of the tapes"), 8, 20, 1.02f);
    e.k.act(c, .5f, .75f, TowerAct::Read, "Ask for an old programme", 21, .9f);
    // Between the shelves, places to watch what nobody else remembers.
    const float room = e.w - 2 * side - 2.4f;
    const int n = std::max(2, (int)(room / 2.0f));
    for (int i = 0; i < n; ++i) {
        const Face t = e.at(side + 1.2f + room * ((float)i + .5f) / (float)n, e.d - 2.6f, ToDoor), s = turnedBack(shifted(t, 0, .5f));
        NyPart& q = e.k.part(t);
        crate(q.of(K::Wood), t, -.75f, .75f, .70f, .75f, -.75f, 0, kOak, 0);
        for (float x : { -.7f, .66f }) crate(q.of(K::Wood), t, x, x + .04f, 0, .70f, -.7f, -.05f, kSlate, kNoFoot);
        crate(q.of(K::Metal), t, -.32f, .32f, .75f, 1.22f, -.62f, -.24f, kStageBlack * 2, 0);
        monitorOn(e.k.w, t, 0, .82f, .56f, -.235f, (i * 2 + e.k.n) % 5);
        e.k.solid(t, -.75f, .75f, 0, 1.1f, -.75f, 0);
        chair(e.k.part(s), s, Seat::Slat, kBeacon);
        e.k.spot(s, 0, 0, FolkAct::SitType, TowerUse::Meet, i & 1 ? "researcher" : "tape editor").table = .75f;
        if (i == n / 2) e.k.act(t, .62f, .5f, TowerAct::Computer, "Watch the first broadcast", 60, .7f);
    }
    for (float s : { -2.6f, 2.6f }) for (int i = 0; i < 3; ++i) tapeMachine(e.k, w, .5f * w.len + s + .72f * (float)(i - 1));
    signOver(e.k.w, w, .5f * w.len, 2.5f, .17f, "NOTHING IS WIPED", kBeaconBlue, kPaper);
    e.troughs(3.2f, 75);
}
void tapeDoctor(const Den& e) {
    const Face s = e.left(), t = e.at(.6f * e.w, .55f * e.d, ToDoor);
    for (int i = 0; i < 4 && 2.1f + .72f * (float)i < s.len; ++i) tapeMachine(e.k, s, 1.7f + .72f * (float)i);
    buffet(e.k.w, shifted(t, 0, .4f), -1.1f, 1.1f, .88f, .8f, K::Wood, kOak, kPaper, 3);
    for (int i = 0; i < 4; ++i) {
        const Vec3 o = t.at(-.75f + .5f * (float)i, .88f, 0);
        rod(e.k.part(t).of(K::Metal), o, o + kUp * .03f, .14f, .14f, i & 1 ? kChrome : kSteel, 16);
        rod(e.k.part(t).of(K::Plaster), o + kUp * .03f, o + kUp * .034f, .11f, .11f, Vec3(.10f, .055f, .03f), 16);
    }
    at(e.k.spot(t, 0, .85f, FolkAct::Counter, TowerUse::Work, "tape doctor", true), 10, 18, .88f);
    e.troughs(3, 70);
}
void danceRoom(const Den& e) {
    const bool broad = e.w > e.d;
    const Face m = broad ? e.front() : e.left(), f = e.farWall();
    const float c = .5f * m.len, a = broad ? std::min(5.4f, c - 1.5f) : c - 1.4f;
    barreMirror(e.k, m, c - a, c + a);
    // Marks in tape where the set will stand.
    Mesh& p = e.k.part(e.at(.5f * e.w, .55f * e.d, ToDoor)).of(K::Plaster);
    const float x0 = .28f * e.w, x1 = .72f * e.w, z0 = .38f * e.d, z1 = .78f * e.d;
    const Vec3 mark[4] = { e.p(x0, .005f, z0), e.p(x1, .005f, z0), e.p(x1, .005f, z1), e.p(x0, .005f, z1) };
    for (int i = 0; i < 4; ++i) {
        const Vec3 q0 = mark[i], q1 = mark[(i + 1) % 4], t = normalize(cross(q1 - q0, kUp)) * .025f;
        facing(p, kUp, q0 - t, q1 - t, q1 + t, q0 + t, kNeonGold * .8f);
    }
    for (int i = 0; i < 6; ++i) {
        const Face s = e.at(lerpf(x0, x1, ((float)(i % 3) + .5f) / 3.0f), lerpf(z0, z1, i < 3 ? .3f : .75f), broad ? ToDoor : ToLeft);
        at(e.k.spot(s, 0, 0, i == 4 ? FolkAct::Stretch : FolkAct::Dance, TowerUse::Work, "dancer", true), 10.0f + (float)(i % 3), 17.0f + (float)(i % 3));
    }
    const Face pn = e.at(e.w - 1.7f, e.d - 2.0f, ToLeft);
    piano(e.k.w, turnedBack(pn), false);
    e.k.act(pn, 0, .85f, TowerAct::Piano, "Play for the dancers", 5, .8f);
    e.k.act(e.at(.5f * e.w, .5f * (z0 + z1), ToDoor), 0, 0, TowerAct::Exercise, "Learn the steps", 1, 1.2f);
    for (float x : { .25f, .5f }) bench(e.k.w, f, x * f.len - .9f, x * f.len + .9f, kOak, false);
    e.k.spot(f, .25f * f.len, .3f, FolkAct::SitDrink, TowerUse::Coffee, "dancer");
    at(e.k.spot(f, .4f * f.len, .8f, FolkAct::Clap, TowerUse::Work, "dance teacher", true), 10, 18);
    speaker(e.k.w, shifted(f, .6f, .1f), 0, 0, .5f, 1.1f, .4f, 2);
    e.troughs(3.2f, 80);
}
void tableRead(const Den& e) {                                  // the first time through: one table and a lot of coffee
    const float a = clampf(.5f * e.w - 1.8f, .8f, 3.4f), b = clampf(.5f * e.d - 2.2f, .7f, 1.6f);
    const Face c = e.at(.5f * e.w, .54f * e.d, ToDoor);
    NyPart& q = e.k.part(c);
    crate(q.of(K::Wood), c, -a, a, .71f, .75f, -b, b, kOak * 1.2f, 0);
    for (float x : { -a + .1f, a - .1f }) for (float d : { -b + .1f, b - .1f }) beam(q.of(K::Chrome), c.at(x, 0, d), c.at(x, .71f, d), .025f, kChrome);
    e.k.solid(c, -a, a, 0, .75f, -b, b);
    spotsAround(e.k, c, a, b, std::max(1, (int)(2 * a / .85f)), true, Seat::Slat, kBeacon, FolkAct::SitRead, TowerUse::Work, "actor");
    for (int i = 0; i < 8; ++i) {
        const float x = a * (2 * ((float)(i % 4) + .5f) / 4.0f - 1), s = i < 4 ? -1.0f : 1.0f;
        papers(q.of(K::Plaster), c, x, .752f, s * (b - .28f), 3, (uint32_t)i);
        mugAt(q.of(K::Paper), c.at(x + .22f, .752f, s * (b - .3f)), i & 1 ? kPaper : kBeacon);
    }
    e.k.act(c, 0, b + .75f, TowerAct::Read, "Read the part nobody wants", 22, .8f);
    e.spots(2.2f, 65);
}
void singing(const Den& e) {
    const Face b = e.at(.5f * e.w, .58f * e.d, ToFar), s = shifted(b, 0, -.5f);
    piano(e.k.w, b, false);
    chair(e.k.part(s), s, Seat::Slat, kStageBlack * 2);
    at(e.k.spot(s, 0, 0, FolkAct::SitType, TowerUse::Work, "singing teacher"), 9, 19, .73f);
    at(e.k.spot(e.at(.5f * e.w + 1.15f, .58f * e.d + .1f, ToLeft), 0, 0, FolkAct::Paper, TowerUse::Meet, "singer"), 9, 19);
    e.k.act(turnedBack(b), -1.1f, .1f, TowerAct::Record, "Sing a scale", 14, .8f);
    mirrorOn(e.k.w, e.left(), 1.5f, std::min(2.7f, e.d - .4f), .3f, 2.2f, kGold);
    softWall(e.k, e.right(), .3f, e.d - 1.4f, kFelt * 1.8f, kBeacon * .7f);
    e.spots(2.2f, 60);
}
void choir(const Den& e) {                                      // three steps of singers and someone with both arms up
    const float a = .5f * e.w - .8f;
    for (int j = 0; j < 3; ++j) {
        const float h = .18f * (float)j;
        const Face s = e.at(.5f * e.w, e.d - 2.7f + .75f * (float)j, ToDoor);
        if (j) {
            crate(e.k.part(s).of(K::Wood), s, -a, a, 0, h, -.375f, .375f, kOak * 1.1f, kNoFoot);
            e.k.solid(s, -a, a, 0, h, -.375f, .375f);
        }
        for (int i = 0; i < 4; ++i) at(e.k.spot(shifted(s, 0, 0, h), a * (-.75f + .5f * (float)i), 0, i % 3 ? FolkAct::Paper : FolkAct::Stand, TowerUse::Meet, "singer in the choir"), 17, 21);
    }
    at(e.k.spot(e.at(.5f * e.w, .42f * e.d, ToFar), 0, 0, FolkAct::Clap, TowerUse::Work, "choir master"), 16, 21);
    e.k.act(e.at(.5f * e.w, .5f * e.d, ToDoor), .8f, 0, TowerAct::Record, "Join the tenors", 17, .8f);
    e.troughs(3, 75);
}
void ankles(const Den& e) {
    const Face b = shifted(e.farWall(), .8f);
    bed(e.k.w, b, Bed::Ward, kBeacon);
    wallBars(e.k.w, e.right(), .4f, std::min(1.9f, e.d - 1.6f));
    workplace(e.k, e.at(.6f * e.w, .5f * e.d, ToDoor), Desk::Steel, false, "physiotherapist", 10, 19);
    e.k.act(b, .95f, 1.4f, TowerAct::Treat, "Have your ankle looked at", 0, .8f);
    e.troughs(3, 75);
}
}

// ------------------------------------------------------------------ floors ---
void radioFloor(Storey& k, const StudioLooks& l, const Ring& r) {
    const DoorSpec glass = l.heavy;
    const Furnish watch = [glass](const Den& e) { watchPane(e, glass); engineer(e); };
    strip(k, r, 0, l.heavy, { lined(edges({ 1.6f, "Radio Beacon  studio one", broadcast, &l.booth })), edges({ .9f, "Control one", watch, &l.booth }), edges({ 2.0f, "Radio plays", radioPlay, &l.live, 2 }), edges({ .9f, "Control two", watch, &l.booth }), { 1.1f, "Station manager", scout("station manager"), &l.office } });
    strip(k, r, 1, l.door, { { 1, "Record library", recordLibrary, &l.office } });
    strip(k, r, 2, l.door, { lined({ 1, "Radio news", newsWriters, &l.work }), edges({ 1.2f, "Studio two", broadcast, &l.booth }), { .8f, "Weather", newsWriters, &l.work }, edges({ 1, "Night programme", broadcast, &l.booth }), { 1, "Listeners' letters", plain(mailRoom), &l.plain }, { 1, "Programmes", meeting(kOak * 1.2f, kBeacon, true), &l.office } });
    strip(k, r, 3, l.door, { { 1, "Rare records", recordLibrary, &l.office } });
    inside(k, r, l.heavy, { 1, "Transmitter", plain(switchRoom), &l.plain, 1, true }, { 1, "Coffee", pantry(kBeacon), &l.plain });
}
void recordFloor(Storey& k, const StudioLooks& l, const Ring& r) {
    const DoorSpec glass = l.heavy;
    const Furnish control = [glass](const Den& e) { watchPane(e, glass); controlRoom(e); }, booth = [glass](const Den& e) { watchPane(e, glass); vocalBooth(e); };
    // One storey is built round an orchestra's room, the next is two bands wide.
    const bool great = !(k.n & 1);
    if (great) strip(k, r, 0, l.heavy, { edges({ 2.6f, "Studio A", liveRoom, &l.live, 2 }), edges({ 1.5f, "Control A", control, &l.booth }), edges({ .8f, "Booth A", booth, &l.booth }), lined({ 1.2f, "Lounge", lounge, &l.green }) });
    else strip(k, r, 0, l.heavy, { edges({ 1.5f, "Studio B", liveRoom, &l.live }), edges({ 1.2f, "Control B", control, &l.booth }), edges({ .7f, "Booth B", booth, &l.booth }), edges({ 1.5f, "Studio C", liveRoom, &l.live }), edges({ 1.2f, "Control C", control, &l.booth }) });
    strip(k, r, 1, l.door, { { 1, "Instruments", instruments, &l.live } });
    strip(k, r, 2, l.door, { lined({ 1, "Listening", listening, &l.booth }), bare({ 1, "Echo chamber", echo, &l.tiled }), { 1.1f, "Copyists", clerks, &l.work }, { 1, great ? "Contracts" : "Lounge", great ? scout("contracts man") : Furnish(lounge), &l.green }, { 1, "Tape", store(3), &l.plain } });
    strip(k, r, 3, l.door, { { 1, "Practice", great ? Furnish(singing) : Furnish(instruments), &l.live } });
    inside(k, r, l.heavy, { 1, "Machine room", machineRoom, &l.booth }, { 1, "Coffee", pantry(kBeaconBlue * 2.4f), &l.plain });
}
void masteringFloor(Storey& k, const StudioLooks& l, const Ring& r) {
    strip(k, r, 0, l.fine, { { 1, "Talent", scout("talent scout"), &l.green }, { 1.6f, "Listening room", listening, &l.booth }, { 1.5f, "The label", labelMeeting, &l.green }, { 1, "Promotion", scout("promotion man"), &l.green }, lined({ 1, "Sleeves", sleeves, &l.work }) });
    strip(k, r, 1, l.heavy, { { 1, "Cutting room", latheRoom, &l.booth } });
    strip(k, r, 2, l.door, { lined({ 1, "Royalties", clerks, &l.work }), { 1, "Lawyers", scout("lawyer"), &l.office }, { 1, "Song pluggers", singing, &l.live }, { 1, "Songwriters", singing, &l.live }, { 1, "Shipping", store(0), &l.plain } });
    strip(k, r, 3, l.heavy, { edges({ 1, "Master tapes", vault, &l.plain, 1, true }) });
    inside(k, r, l.heavy, { 1, "Cutting two", latheRoom, &l.booth }, { 1, "Coffee", pantry(kBeacon), &l.plain });
}
void rehearsalFloor(Storey& k, const StudioLooks& l, const Ring& r) {
    frontHall(k, r, l.door, bare({ 1, "Rehearsal", danceRoom, &l.live }), lined({ 1, "Table reading", tableRead, &l.office }), { 1, "Singing", singing, &l.live }, false);
    strip(k, r, 1, l.door, { bare({ 1, "Small stage", danceRoom, &l.live }) });
    strip(k, r, 2, l.door, { { 1, "Showers", changing(kBeacon), &l.plain }, { 1, "Singing two", singing, &l.live }, { 1.2f, "Second reading", tableRead, &l.office }, { 1, "Physiotherapist", ankles, &l.tiled }, lined({ 1, "Band room", instruments, &l.live }) });
    strip(k, r, 3, l.door, { { 1, "Casting", waiting(kBeacon, "Put your name down for a part"), &l.green } });
    inside(k, r, l.door, { 1, "Coffee", pantry(kBeacon), &l.plain }, { 1, "Practice costumes", store(1), &l.plain });
}
void tapeFloor(Storey& k, const StudioLooks& l, const Ring& r) {
    frontHall(k, r, l.heavy, { 1, "Tape archive", tapeHall, &l.work }, lined({ 1, "Restoring", tapeDoctor, &l.work }), { 1, "Archivist", scout("archivist"), &l.office }, false);
    strip(k, r, 1, l.heavy, { edges({ 1, "News film", vault, &l.plain }) });
    strip(k, r, 2, l.heavy, { lined(edges({ 1.2f, "Comedies", vault, &l.plain })), { 1, "Editing one", engineer, &l.booth }, { 1, "Editing two", engineer, &l.booth }, edges({ 1.2f, "Never shown", vault, &l.plain, 1, true }), lined({ 1, "Rights", clerks, &l.work }) });
    strip(k, r, 3, l.heavy, { edges({ 1, "Concerts", vault, &l.plain }) });
    inside(k, r, l.door, { 1, "Coffee", pantry(kBeaconBlue * 2.4f), &l.plain }, { 1, "Copies", plain(copyRoom), &l.plain });
}
void voiceFloor(Storey& k, const StudioLooks& l, const Ring& r) {
    strip(k, r, 0, l.door, { lined({ 1, "Madame Orsova", singing, &l.green }), bare({ 1.7f, "Stage class", danceRoom, &l.live }), { 1.2f, "Diction", tableRead, &l.office }, edges({ 1.2f, "Choir", choir, &l.live }), lined({ 1, "Violins", singing, &l.live }) });
    strip(k, r, 1, l.door, { { 1, "Instruments", instruments, &l.live } });
    strip(k, r, 2, l.door, { lined({ 1, "Singing one", singing, &l.live }), { 1, "Singing two", singing, &l.live }, { 1.2f, "Harmony", tableRead, &l.office }, { 1, "Sheet music", recordLibrary, &l.office }, { 1, "Principal", scout("principal"), &l.office } });
    strip(k, r, 3, l.door, { { 1, "Enrolment", waiting(kBeacon, "Ask for a trial lesson"), &l.green } });
    inside(k, r, l.door, { 1, "Tea", pantry(kBeacon), &l.plain }, { 1, "Lockers", changing(kBeaconBlue * 2.4f), &l.plain });
}

} } // namespace pm::nytower
