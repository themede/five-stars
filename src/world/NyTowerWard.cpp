// NyTowerWard.cpp - St Brannoc's, the storeys where people lie: wards in bays with their
// curtains, intensive care behind glass, children, mothers, those who pay; and the gymnasium
// where they learn to walk again. What is done to them is in NyTowerClinic.cpp.
#include "NyTowerWard.h"
#include <cstdio>

namespace pm { namespace nytower { namespace wing {
using namespace nymesh;
using namespace towercore;

namespace {
const Vec3 kKid[5] = { { .66f, .22f, .08f }, { .12f, .32f, .60f }, { .66f, .52f, .10f }, { .14f, .44f, .20f }, { .44f, .18f, .46f } };
void lit(const Den& d, float power = 75) { d.k.troughs(d.room, 3.0f, power, !(d.way & 1)); }
void nurse(TowerSpot& s) { s.from = 0; s.to = 24; }
}

Care care(const Storey& k) {
    static const Vec3 tones[6] = { { .28f, .46f, .44f }, { .34f, .44f, .56f }, { .56f, .44f, .26f }, { .36f, .48f, .30f }, { .50f, .34f, .36f }, { .40f, .38f, .54f } };
    Care c;
    c.tone = tones[k.n % 6];
    c.blanket = lerp(c.tone, kLinen, .25f);
    c.wood = lerp(kOak, kPaper, .28f);
    c.hall = look(kWhitewash, Ground::Tiles, Vec3(.50f, .53f, .51f), Vec3(), k.plan.zone);
    c.hall.f.grain = .8f; c.hall.f.dress.dado = 1.05f; c.hall.f.dress.dadoCol = c.tone; c.hall.f.dress.dadoSkin = K::Plaster; c.hall.ambient = .34f;
    c.lobby = c.hall; c.lobby.f.dress.dado = 0; c.lobby.f.dress.wall = lerp(c.tone, kWhitewash, .6f);
    c.stair = look(kWhitewash * .9f, Ground::Plain, kSlate, kSlate); c.stair.f.dress.dadoCol = c.tone * .9f;
    c.tiled = look(kTileWhite, Ground::Checks, kTileWhite * .85f, c.tone); c.tiled.f.grain = .3f; c.tiled.f.dress.dadoCol = c.tone;
    c.ward = look(kCream * 1.02f, Ground::Tiles, Vec3(.56f, .57f, .52f), Vec3(), TowerZone::Visitors);
    c.ward.f.grain = .9f; c.ward.f.dress.dado = .95f; c.ward.f.dress.dadoCol = lerp(c.tone, kWhitewash, .25f); c.ward.f.dress.dadoSkin = K::Plaster;
    c.ward.blind = Blind::Venetian; c.ward.cloth = kWhitewash; c.ward.frame = kSteel; c.ward.ambient = .36f;
    c.room = c.ward; c.room.blind = Blind::Roller; c.room.cloth = lerp(c.tone, kPaper, .5f); c.room.zone = TowerZone::Staff;
    c.clean = look(kTileWhite, Ground::Plain, Vec3(.34f, .46f, .43f), Vec3());
    c.clean.f.dress.skin = K::Stone; c.clean.f.dress.dado = 1.5f; c.clean.f.dress.dadoCol = kMint * 1.1f; c.clean.f.dress.dadoSkin = K::Stone; c.clean.blind = Blind::Roller; c.clean.cloth = kWhitewash;
    c.plain = look(kWhitewash * .85f, Ground::Plain, kConcrete, kConcrete);
    c.soft = look(lerp(c.tone, kPaper, .72f), Ground::Carpet, c.tone * .5f, c.tone, TowerZone::Visitors);
    c.soft.blind = Blind::Drapes; c.soft.cloth = lerp(c.tone, kPaper, .3f); c.soft.f.dress.crown = .12f; c.soft.f.dress.crownOut = .08f;
    return c;
}
DoorSpec wardDoor(const Care& c, const char* label, bool locked, float wide) {
    DoorSpec d;
    d.look = TowerDoorLook::Ward; d.wide = wide; d.casing = lerp(c.tone, kSteel, .4f); d.label = label; d.locked = locked;
    return d;
}

// ------------------------------------------------------------- round a bed ---
void bedCurtain(Storey& k, const Face& f, float half, float deep, float open, float side, const Vec3& col) {
    NyPart& q = k.part(shifted(f, 0, 1.0f));
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    const float y = 2.12f, up = k.top - k.y;
    beam(m, f.at(side * half, y, .06f), f.at(side * half, y, deep), .013f, kChrome);
    beam(m, f.at(-half, y, deep), f.at(half, y, deep), .013f, kChrome);
    for (float e : { -half, half }) beam(m, f.at(e, y, deep), f.at(e, up, deep), .009f, kChrome);
    // Drawn back to the head of the bed, or round its foot when somebody wants to be alone.
    const Face along_{ f.at(side * half, 0, 0), f.n, f.r * -side, deep };
    curtain(p, along_, .08f, .10f + (deep - .15f) * (1 - open), .34f, y, 0, .035f, .17f, col, true);
    if (open < .7f) curtain(p, shifted(f, 0, deep), side > 0 ? half * (2 * open - 1) : -half + .04f, side > 0 ? half - .04f : half * (1 - 2 * open), .34f, y, 0, .035f, .17f, col, true);
}
// Over the head of every bed: a rail with sockets, a call button, a light to read by.
static void bedHead(Storey& k, const Face& f) {
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Metal);
    bar(m, f, -.72f, .72f, 1.32f, 1.48f, 0, .07f, kWhitewash, 0);
    for (int i = 0; i < 6; ++i) {
        const float x = -.60f + .24f * (float)i;
        if (i < 2) rod(m, f.at(x, 1.40f, .07f), f.at(x, 1.40f, .11f), .028f, .028f, i ? kMint : kRed, 7);
        else bar(m, f, x - .035f, x + .035f, 1.36f, 1.44f, .07f, .08f, kSteel, 0);
    }
    bar(q.of(K::Plaster), f, -.42f, .42f, 1.80f, 1.89f, 0, .12f, kWhitewash, 0);
    bar(q.glow, f, -.38f, .38f, 1.892f, 1.905f, .02f, .10f, kWarm * .8f, 0);
}
void sickBed(Storey& k, const Face& f, const Patient& p) {
    NyPart& q = k.part(f);
    Mesh &c = q.of(K::Plaster), &m = q.of(K::Metal), &o = q.of(K::Wood);
    bed(k.w, f, p.cot ? Bed::Cot : Bed::Ward, p.blanket);
    bedHead(k, f);
    const float y = p.cot ? .60f : .76f;
    if (!p.empty) {
        // Somebody sits up against the raised head; what covers the knees hangs to the frame.
        const size_t from = c.verts.size();
        blob(c, f.at(0, y + .03f, 1.36f), f.r * .43f, kUp * .19f, f.n * .60f, p.blanket * 1.05f, 6, 10);
        smooth(c, from, .2f);
        for (float e : { -.505f, .485f }) crate(c, f, e, e + .02f, y - .46f, y + .02f, .84f, 2.03f, p.blanket * .95f, 0);
        block(c, f.at(0, y + .22f, .19f), f.r * .40f, kUp * .26f - f.n * .10f, f.n * .055f + kUp * .021f, kLinen);
        TowerSpot& b = k.spot(f, 0, .55f, FolkAct::SitDoze, TowerUse::Bed, p.who);
        b.seat = y + .03f; b.from = 21; b.to = 8;
        TowerSpot& h = k.spot(f, 0, .55f, k.g.chance(.4f) ? FolkAct::SitRead : k.g.chance(.5f) ? FolkAct::SitDoze : FolkAct::SitTalk, TowerUse::Home, p.who);
        h.seat = y + .03f; h.from = 8; h.to = 21;
    }
    // The locker with a jug, a glass, what people bring; a chair on the other side.
    const float x = p.side * .78f;
    crate(o, f, x - .20f, x + .20f, .06f, .72f, .05f, .45f, lerp(kOak, kPaper, .3f), 0);
    bar(o, f, x - .17f, x + .17f, .42f, .66f, .45f, .465f, lerp(kOak, kPaper, .45f), 0);
    k.solid(f, x - .2f, x + .2f, 0, .72f, .0f, .45f);
    glassAt(c, f.at(x - .10f, .72f, .33f), .11f, Vec3(.46f, .56f, .58f));
    if (k.g.chance(.45f)) {
        const Vec3 v = f.at(x + .07f, .72f, .20f), bloom = kKid[k.g.n(5)];
        lathe(c, v, { { .04f, 0 }, { .05f, .10f }, { .03f, .15f }, { .045f, .19f } }, kMint * 1.3f, 7);
        for (int i = 0; i < 6; ++i) {
            const float a = 1.05f * (float)i;
            beam(c, v + kUp * .15f, v + Vec3(std::sin(a) * .07f, .32f + .02f * (float)(i % 3), std::cos(a) * .07f), .004f, kSage);
            ball(c, v + Vec3(std::sin(a) * .07f, .33f + .02f * (float)(i % 3), std::cos(a) * .07f), Vec3(.036f, .030f, .036f), i & 1 ? bloom : kLinen, 3, 5);
        }
    } else crate(c, f, x - .02f, x + .14f, .72f, .745f, .12f, .34f, kKid[k.g.n(5)] * .8f, 0);
    if (p.drip) drip(k.w, f, p.side * .66f, .72f);
    if (p.screen) vitals(k.w, f, p.side * -.76f, .30f);
    if (p.visited && !p.empty) {
        const Face s = sideways(f, p.side * -.98f, 1.12f, p.side);
        chair(k.part(s), s, Seat::Shell, p.blanket * .8f);
        TowerSpot& v = k.spot(s, 0, 0, FolkAct::SitTalk, TowerUse::Wait, "visitor");
        v.from = 14; v.to = 18.5f;
        k.act(sideways(f, 0, p.ask, -p.side), 0, .82f, TowerAct::Visit, p.cot ? "Sit with the child for a while" : "Keep them company for a while", p.id, .8f);
    }
    (void)m;
}
void station(Storey& k, const Face& f, float wide, const Care& c, const char* ask, const char* who, int id) {
    const float a = .5f * wide;
    const Vec3 body = lerp(c.tone, kWhitewash, .2f);
    buffet(k.w, f, -a, a, 1.08f, .38f, K::SignBoard, body, kWhitewash, std::max(3, (int)(wide / .8f)));
    for (float e : { -1.0f, 1.0f }) buffet(k.w, sideways(f, e * a, -1.12f, e), -.74f, .74f, 1.08f, .34f, K::SignBoard, body, kWhitewash, 2);
    NyPart& q = k.part(f);
    const float in = a - .36f;
    crate(q.of(K::Wood), f, -in, in, .71f, .75f, -.98f, -.38f, c.wood, 0);
    k.solid(f, -in, in, 0, .75f, -.98f, -.38f);
    const Face back = turnedBack(shifted(f, 0, -.52f, .75f));
    const int seats = wide > 3.6f ? 2 : 1;
    for (int i = 0; i < seats; ++i) {
        const float x = seats > 1 ? (i ? .5f : -.5f) * in : 0.0f;
        monitorOn(k.w, back, -x - .22f, .04f, .44f, .05f, i ? 0 : 2);
        papers(q.of(K::Plaster), f, x + .22f, .752f, -.72f, 3, (uint32_t)(41 + i + id));
        const Face s = shifted(f, x, -1.42f);
        deskChair(k.w, s, c.tone * .7f);
        TowerSpot& p = k.spot(s, 0, 0, i ? FolkAct::SitTable : FolkAct::SitType, TowerUse::Post, who);
        p.table = .75f; p.seat = .48f; nurse(p);
    }
    // Folders of everybody's charts in a rack on the counter, a telephone, a lamp left on at night.
    for (int i = 0; i < 9; ++i) crate(q.of(K::Moulded), f, a - .60f + .045f * (float)i, a - .565f + .045f * (float)i, 1.08f, 1.36f, -.32f, -.06f, i % 3 ? body * .8f : kRed * .8f, kNoFoot);
    deskLamp(q, f.at(-a + .35f, 1.08f, -.20f), f.r, c.tone);
    k.lamp(k.t.inPlan(f.o).x, 1.75f, k.t.inPlan(f.at(0, 0, -.8f)).z, 45, 6);
    k.act(f, 0, .75f, TowerAct::Desk, ask, id, 1.1f);
    nurse(k.spot(f, .62f * a, .55f, FolkAct::Paper, TowerUse::Post, who));
}
void seatRow(Storey& k, const Face& f, float x0, float x1, const Vec3& a, const Vec3& b, const char* who, float from, float to) {
    const int n = std::max(1, (int)((x1 - x0) / .62f));
    NyPart& q = k.part(shifted(f, .5f * (x0 + x1)));
    Mesh &p = q.of(K::Plaster), &m = q.of(K::Metal);
    static const FolkAct acts[5] = { FolkAct::SitPaper, FolkAct::Sit, FolkAct::SitPhone, FolkAct::SitCrossed, FolkAct::SitDoze };
    for (int i = 0; i < n; ++i) {
        const float x = lerpf(x0, x1, ((float)i + .5f) / (float)n);
        const Vec3 col = (i * 3 + n) % 4 ? a : b;
        blob(p, f.at(x, .43f, 0), f.r * .26f, kUp * .035f, f.n * .24f, col, 4, 8);
        block(p, f.at(x, .69f, -.25f), f.r * .24f, kUp * .20f - f.n * .05f, f.n * .017f + kUp * .004f, col);
        if (i % 2 == 0) { TowerSpot& s = k.spot(f, x, 0, acts[k.g.n(5)], TowerUse::Wait, who); s.from = from; s.to = to; }
    }
    crate(m, f, x0 + .08f, x1 - .08f, .33f, .38f, -.04f, .04f, kSteel, 0);
    for (float x : { x0 + .3f, x1 - .3f }) crate(m, f, x - .03f, x + .03f, 0, .34f, -.2f, .2f, kSteel, kNoFoot);
    k.solid(f, x0, x1, 0, .46f, -.26f, .20f);
}
void couch(Storey& k, const Face& f, const Vec3& cloth) {
    NyPart& q = k.part(f);
    Mesh &m = q.of(K::Metal), &c = q.of(K::Plaster);
    for (float x : { -.85f, .85f }) for (float d : { .12f, .62f }) rod(m, f.at(x, 0, d), f.at(x, .66f, d), .018f, .018f, kChrome, 6);
    crate(m, f, -.92f, .92f, .22f, .25f, .10f, .64f, kSteel, 0);
    crate(c, f, -.95f, .50f, .66f, .74f, .06f, .68f, cloth, 0);
    block(c, f.at(.72f, .80f, .37f), f.r * .23f + kUp * .10f, kUp * .036f - f.r * .016f, f.n * .31f, cloth);
    crate(c, f, -.93f, .48f, .742f, .747f, .16f, .58f, kPaper, 0);                       // paper off a roll
    rod(c, f.at(.98f, .74f, .16f), f.at(.98f, .74f, .58f), .05f, .05f, kPaper, 8);
    k.solid(f, -.95f, 1.0f, 0, .78f, .04f, .68f);
}
void lightBox(Storey& k, const Face& f, float x, float y, int bone) {
    NyPart& q = k.part(shifted(f, x));
    bar(q.of(K::Brushed), f, x - .27f, x + .27f, y, y + .66f, 0, .07f, kSteel, 0);
    panel(q.glow, f, x - .24f, x + .24f, y + .03f, y + .63f, .076f, Vec3(.06f, .10f, .15f));
    auto s = [&](float a, float b, float a1, float b1, float t) { beam(q.glow, f.at(x + a, y + b, .084f), f.at(x + a1, y + b1, .084f), t, Vec3(.62f, .72f, .80f)); };
    if (bone % 3 == 0) {                                          // a chest
        s(0, .08f, 0, .58f, .012f);
        for (int i = 0; i < 6; ++i) for (float e : { -1.0f, 1.0f }) {
            const float h = .20f + .06f * (float)i, r = .17f - .012f * (float)i;
            s(.01f * e, h + .02f, r * e, h, .006f); s(r * e, h, .8f * r * e, h - .06f, .006f);
        }
    } else if (bone % 3 == 1) {                                   // a leg with a plate and four screws in it
        s(-.03f, .05f, -.02f, .58f, .022f); s(.05f, .05f, .04f, .55f, .012f); s(-.055f, .22f, -.05f, .44f, .006f);
        for (int i = 0; i < 4; ++i) s(-.06f, .25f + .05f * (float)i, .005f, .25f + .05f * (float)i, .004f);
    } else for (int i = 0; i < 5; ++i) {                          // a hand
        const float a = -.5f + .25f * (float)i, c0 = std::cos(a), s0 = std::sin(a);
        s(.05f * s0, .20f, .11f * s0, .20f + .15f * c0, .009f); s(.12f * s0, .21f + .15f * c0, .19f * s0, .21f + .25f * c0, .008f); s(.20f * s0, .22f + .25f * c0, .24f * s0, .22f + .31f * c0, .007f);
    }
}
void cupboard(Storey& k, const Face& f, float a, float b, const Vec3& col, uint32_t seed) {
    if (b - a < .5f) return;
    NyPart& q = k.part(shifted(f, .5f * (a + b)));
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    bar(m, f, a, b, 0, .86f, 0, .42f, col, kNoFoot);
    bar(m, f, a - .02f, b + .02f, .86f, .90f, 0, .45f, kSteel, 0);
    panel(m, f, a, b, .90f, 2.02f, .01f, col * .7f);
    for (float x : { a, b - .03f }) bar(m, f, x, x + .03f, .90f, 2.02f, 0, .30f, col, 0);
    Dice g(seed + 7u);
    for (int r = 0; r < 4; ++r) {
        const float y = .90f + .37f * (float)r;
        bar(m, f, a, b, y, y + .02f, 0, .30f, col, 0);
        for (float x = a + .10f; r < 3 && x < b - .08f; x += g.in(.09f, .19f)) {
            if (g.chance(.5f)) bottleAt(p, f.at(x, y + .02f, .15f), g.in(.14f, .26f), g.chance(.5f) ? Vec3(.26f, .12f, .04f) : kMint);
            else bar(p, f, x - .04f, x + .05f, y + .02f, y + g.in(.08f, .20f), .06f, .22f, g.chance(.6f) ? kPaper : col * .8f, 0);
        }
    }
    const int doors = std::max(1, (int)std::lround((b - a) / .6f));
    for (int i = 0; i < doors; ++i) {
        const float x0 = lerpf(a, b, (float)i / (float)doors), x1 = lerpf(a, b, (float)(i + 1) / (float)doors);
        bar(m, f, x0 + .015f, x1 - .015f, .10f, .82f, .42f, .435f, col * 1.15f, 0);
        bar(m, f, x1 - .09f, x1 - .07f, .40f, .54f, .435f, .455f, kChrome, 0);
    }
    k.solid(f, a, b, 0, 2.02f, 0, .42f, Surface::ThinMetal);
}
void skeleton(Storey& k, const Face& f) {
    NyPart& q = k.part(f);
    Mesh &m = q.of(K::Metal), &b = q.of(K::Plaster);
    const Vec3 bone(.62f, .57f, .44f);
    lathe(m, f.o, { { .26f, 0 }, { .24f, .04f }, { .02f, .06f }, { .018f, 1.78f } }, kBlack, 8);
    const Face g = shifted(f, 0, .10f);
    ball(b, g.at(0, 1.66f, 0), Vec3(.085f, .11f, .095f), bone, 6, 9);
    crate(b, g, -.045f, .045f, 1.53f, 1.58f, .02f, .08f, bone, 0);
    for (float e : { -.03f, .03f }) ball(b, g.at(e, 1.67f, .078f), Vec3(.020f, .022f, .016f), kBlack, 3, 5);
    rod(b, g.at(0, .98f, -.02f), g.at(0, 1.56f, -.02f), .018f, .014f, bone, 6);
    for (int i = 0; i < 7; ++i) {
        const float y = 1.44f - .045f * (float)i, r = .10f + .055f * std::sin(.35f * (float)i + .5f);
        Vec3 last = g.at(-.01f, y, -.03f), other = g.at(.01f, y, -.03f);
        for (int s = 1; s <= 4; ++s) {
            const float t = PI * .22f * (float)s;
            const Vec3 l = g.at(-r * std::sin(t), y - .012f * (float)s, .02f - .07f * std::cos(t)), o = g.at(r * std::sin(t), y - .012f * (float)s, .02f - .07f * std::cos(t));
            beam(b, last, l, .006f, bone); beam(b, other, o, .006f, bone);
            last = l; other = o;
        }
    }
    blob(b, g.at(0, .95f, 0), f.r * .14f, kUp * .07f, f.n * .07f, bone, 5, 8);
    for (float e : { -1.0f, 1.0f }) {
        beam(b, g.at(0, 1.48f, 0), g.at(e * .17f, 1.47f, 0), .010f, bone);
        rod(b, g.at(e * .18f, 1.46f, 0), g.at(e * .21f, 1.17f, 0), .014f, .012f, bone, 5);
        rod(b, g.at(e * .21f, 1.16f, 0), g.at(e * .22f, .90f, .04f), .011f, .009f, bone, 5);
        ball(b, g.at(e * .22f, .83f, .05f), Vec3(.02f, .07f, .03f), bone, 3, 6);
        rod(b, g.at(e * .09f, .92f, 0), g.at(e * .10f, .50f, .02f), .018f, .016f, bone, 6);
        rod(b, g.at(e * .10f, .48f, .02f), g.at(e * .10f, .10f, 0), .015f, .012f, bone, 6);
        crate(b, g, e * .10f - .03f, e * .10f + .03f, .06f, .10f, -.05f, .15f, bone, 0);
    }
    k.solid(f, -.24f, .24f, 0, 1.75f, -.18f, .24f, Surface::Wood);
}
void fridge(Storey& k, const Face& f, float x, const Vec3& inside) {
    NyPart& q = k.part(shifted(f, x));
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    bar(m, f, x - .40f, x + .40f, .06f, 1.98f, .02f, .68f, kWhitewash, kNoFoot);
    bar(q.glow, f, x - .33f, x + .33f, .30f, 1.72f, .68f, .684f, Vec3(.30f, .36f, .38f), 0);
    for (int r = 0; r < 5; ++r) for (int i = 0; i < 6; ++i)
        bar(p, f, x - .31f + .105f * (float)i, x - .225f + .105f * (float)i, .34f + .27f * (float)r, .50f + .27f * (float)r, .684f, .70f, inside * (.8f + .07f * (float)((i * 5 + r * 3) % 5)), 0);
    bar(m, f, x + .30f, x + .33f, .8f, 1.3f, .69f, .73f, kChrome, 0);
    bar(q.glow, f, x - .08f, x + .08f, 1.80f, 1.86f, .68f, .69f, Vec3(.9f, .2f, .08f), 0);
    k.solid(f, x - .4f, x + .4f, 0, 1.98f, 0, .7f, Surface::Metal);
}

// ------------------------------------------------------------------ layout ---
void bedBays(const Den& h, const Care& c, int wall, const std::vector<Bay>& cuts, const BedLook& l) {
    Storey& k = h.k;
    const float lo = k.box(h.room).u0, deep = .30f + l.pitch * (float)l.perSide;
    for (size_t i = 0; i < cuts.size(); ++i) {
        const float s0 = cuts[i].a - lo, s1 = cuts[i].b - lo;
        for (int side = 0; side < (l.oneSide || s1 - s0 < 5.4f ? 1 : 2); ++side)
            for (int j = 0; j < l.perSide; ++j) {
                const float d = h.deep - .30f - .5f * l.pitch - l.pitch * (float)j;
                const Face f = side ? h.at(s1 - .02f, d, Side::Lo) : h.at(s0 + .02f, d, Side::Hi);
                Patient p;
                p.who = l.who; p.cot = l.cot;
                if (l.infants) p.ask = 2.25f;
                p.side = h.toward(f, Side::Back);
                p.empty = !k.g.chance(l.full);
                p.visited = k.g.chance(.30f);
                p.drip = l.wired || k.g.chance(.30f); p.screen = l.wired || k.g.chance(.12f);
                p.id = k.n * 100 + (int)i * 10 + side * 4 + j;
                p.blanket = l.cot ? kKid[(i * 2 + (size_t)j + (size_t)side * 3) % 5] : (j + side) & 1 ? c.blanket : lerp(c.blanket, kLinen, .45f);
                sickBed(k, f, p);
                if (!l.glass) bedCurtain(k, f, .5f * l.pitch - .04f, 2.28f, p.empty ? .92f : k.g.chance(.15f) ? .1f : l.open, -p.side, lerp(c.tone, kLinen, .5f));
                if (l.infants && !p.empty) {
                    // The child next to its mother, in a clear box on wheels.
                    const Face b = sideways(f, -p.side * .92f, 1.42f, p.side);
                    NyPart& q = k.part(b);
                    crate(q.of(K::Brushed), b, -.20f, .20f, .30f, .34f, -.20f, .20f, kSteel, 0);
                    for (float x : { -.28f, .28f }) beam(q.of(K::Chrome), b.at(x, .05f, 0), b.at(x, .80f, 0), .014f, kChrome);
                    crate(q.of(K::Linen), b, -.36f, .36f, .72f, .80f, -.20f, .20f, kLinen, 0);
                    blob(q.of(K::Plaster), b.at(-.04f, .84f, 0), b.r * .22f, kUp * .07f, b.n * .10f, (i + (size_t)j) & 1 ? Vec3(.66f, .46f, .48f) : Vec3(.42f, .54f, .66f), 5, 8);
                    ball(q.of(K::Plaster), b.at(.23f, .86f, 0), Vec3(.055f, .055f, .055f), kSkinTone, 5, 8);
                    k.solid(b, -.36f, .36f, 0, .9f, -.2f, .2f, Surface::ThinMetal);
                }
            }
        if (i + 1 == cuts.size()) break;
        const float m = .5f * (cuts[i].b + cuts[i + 1].a) - lo;
        const Face g = h.at(m, h.deep - .5f * deep, Side::Hi);
        NyPart& q = k.w.h.form(h.u(m, h.deep - .5f * deep), h.v(m, h.deep - .5f * deep));
        const float a = .5f * deep, t = .5f * kPart;
        crate(q.of(K::Plaster), g, -a, a, 0, l.glass ? 1.0f : 2.05f, -t, t, lerp(c.tone, kWhitewash, .55f), kNoFoot);
        if (l.glass) for (int n = 0; n <= 4; ++n) beam(q.of(K::Brushed), g.at(lerpf(-a + .03f, a - .03f, (float)n / 4.0f), 1.0f, 0), g.at(lerpf(-a + .03f, a - .03f, (float)n / 4.0f), 2.4f, 0), .025f, kSteel);
        crate(q.of(K::Brushed), g, -a, a, l.glass ? 2.4f : 2.05f, l.glass ? 2.46f : 2.09f, -t - .01f, t + .01f, kSteel, 0);
        k.solid(g, -a, a, 0, 2.4f, -t, t, l.glass ? Surface::Glass : Surface::Stone);
    }
    (void)wall;
}
Track track(Storey& k, const Ring& r, const Care& c, int wall, float a, float b, float sun, float hall, float want, const RoomLook& l, const char* name, const std::vector<Cell>& list, float doorWide) {
    const float D = depthOf(k, r, wall);
    Track t{ Den(k, stretch(k, wall, a, b, sun + kPart, sun + kPart + hall, c.hall, "Ward corridor"), across(wall)), {}, {} };
    t.inner = cells(k, wall, a, b, sun + 2 * kPart + hall, D, list, c.room, c.hall, wardDoor(c, ""));
    for (const Bay& q : k.bays(wall, want, a, b)) {
        const Den d(k, k.roomOn(q, wall == 0 ? k.V0 + sun : k.V1 - sun, l, name), across(wall));
        d.door(.80f, wardDoor(c, name, false, doorWide));
        t.sun.push_back(d);
    }
    const Box3 h = k.box(t.hall.room);
    const int n = std::max(1, (int)((h.u1 - h.u0) / 5.0f));
    for (int i = 0; i < n; ++i) tubes(k.w, lerpf(h.u0, h.u1, ((float)i + .5f) / (float)n), h.y1, .5f * (h.v0 + h.v1), 1.3f, true, 70);
    k.spot(k.at(lerpf(h.u0, h.u1, .4f), .5f * (h.v0 + h.v1), kToRight), 0, 0, FolkAct::Sweep, TowerUse::Clean, "cleaner");
    return t;
}

// -------------------------------------------------------------- small rooms ---
static void sluice(const Den& d, const Care& c) {
    Storey& k = d.k;
    const Run b = d.run(Side::Back, .1f, d.wide - .1f), s = d.run(Side::Hi, .2f, std::max(1.0f, d.deep - .8f));
    buffet(k.w, shifted(b.f, 0, .62f), b.a, b.b, .90f, .60f, K::Brushed, kSteel, kSteel * 1.1f, std::max(2, (int)(b.len() / .7f)));
    NyPart& q = k.part(shifted(b.f, b.mid()));
    Mesh& m = q.of(K::Metal);
    for (float t : { .3f, .7f }) {
        const float x = lerpf(b.a, b.b, t);
        bar(m, b.f, x - .30f, x + .30f, .901f, .908f, .10f, .54f, kSlate, 0);
        rod(m, b.f.at(x, .9f, .07f), b.f.at(x, 1.25f, .07f), .016f, .016f, kChrome, 6);
        rod(m, b.f.at(x, 1.25f, .07f), b.f.at(x, 1.18f, .30f), .014f, .014f, kChrome, 6);
    }
    for (int i = 0; i < 6; ++i) {                              // pans upside down on their pegs
        const float x = lerpf(b.a + .3f, b.b - .3f, (float)i / 5.0f);
        rod(m, b.f.at(x, 1.72f, .0f), b.f.at(x, 1.72f, .07f), .13f, .15f, i % 3 ? kSteel : c.tone, 10);
    }
    if (d.wide > 2.6f && s.len() > .9f) for (int i = 0; i < 2 && .5f * (float)i < s.len() - .5f; ++i) sack(k.w, s.f, s.a + .3f + .52f * (float)i, .30f, .22f, i ? kLinen : kRed * .7f, i ? "LINEN" : "BURN");
    k.act(b.f, lerpf(b.a, b.b, .3f), 1.0f, TowerAct::Wash, "Scrub your hands", 2, .6f);
    TowerSpot& p = k.spot(b.f, lerpf(b.a, b.b, .7f), 1.0f, FolkAct::Counter, TowerUse::Work, "ward maid", true);
    p.from = 7; p.to = 15; p.table = .9f;
    lit(d);
}
static void drugRoom(const Den& d, const Care& c) {
    Storey& k = d.k;
    const Run b = d.run(Side::Back, .1f, d.wide - .1f), s = d.run(Side::Hi, .75f, d.deep - .75f);
    cupboard(k, b.f, b.a, b.b, lerp(c.tone, kWhitewash, .6f), (uint32_t)(k.n * 5 + d.room));
    if (d.wide > 2.5f && s.len() > .85f) fridge(k, s.f, s.mid(), kPaper);
    TowerSpot& p = k.spot(b.f, b.mid(), .80f, FolkAct::Shelf, TowerUse::Work, "nurse", true);
    p.from = 7; p.to = 19;
    lit(d, 60);
}
void closets(Storey& k, const Celled& all, const Care& c) {
    for (size_t i = 0; i < all.rooms.size(); ++i) {
        const Den& d = all.rooms[i];
        switch (all.kinds[i]) {
        case Linen:    storeRoom(k, d.room, d.way, 1); break;
        case Sluice:   sluice(d, c); break;
        case Drugs:    drugRoom(d, c); break;
        case Pantry:   kitchenette(k, d.room, d.way, lerp(c.tone, kWhitewash, .3f)); break;
        case BathRoom: bathroom(k, d.room, d.way, kTileWhite); break;
        case Stores:   storeRoom(k, d.room, d.way, 0); break;
        case Notes:    storeRoom(k, d.room, d.way, 2); break;
        case Cleaner:  storeRoom(k, d.room, d.way, 3); break;
        default: {
            OfficeLook o;
            o.wood = c.wood; o.chair = c.tone * .7f; o.what = "ward sister"; o.from = 7; o.to = 16; o.books = true;
            privateOffice(k, d.room, across(d.way), d.way, o);
        }
        }
    }
}

// A doctor at a desk by the window, and what the trade needs along the far wall.
void treatment(const Den& d, const Care& c, int kind) {
    Storey& k = d.k;
    NyPart& q = k.part(d.room);
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    const Side g = d.shut(), o = d.other();
    static const char* const who[6] = { "doctor", "oculist", "plaster nurse", "dentist", "nurse", "nurse" };
    static const char* const ask[6] = { "Let the doctor look you over", "Have your eyes tested", "Have it set in plaster", "Sit back in the dentist's chair", "Give a pint of blood", "Have the cut dressed" };
    const float back = d.deep - .50f;
    const Face desk_ = d.at(d.off(o, 1.20f), back - 1.22f, Side::Door);
    desk(k.w, desk_, 1.3f, Desk::Clerk, kind != 2);
    const Face seat = shifted(desk_, 0, -1.22f);
    deskChair(k.w, seat, c.tone * .7f);
    TowerSpot& w = k.spot(seat, 0, 0, FolkAct::SitTalk, TowerUse::Work, who[kind]);
    w.table = .76f; w.seat = .48f; w.from = 8.5f; w.to = 17;
    if (d.deep > 4.2f) {
        const Face v = turnedBack(shifted(desk_, 0, .60f));
        chair(k.part(v), v, Seat::Shell, c.tone);
        TowerSpot& s = k.spot(v, 0, 0, FolkAct::SitTalk, TowerUse::Wait, "patient"); s.from = 9; s.to = 16.5f;
    }
    const Run cup = d.run(Side::Door, 1.75f, d.wide - .60f);
    cupboard(k, cup.f, cup.a, std::min(cup.b, cup.a + 1.8f), lerp(c.tone, kWhitewash, .55f), (uint32_t)(k.n * 17 + d.room));
    basin(k.w, d.hang(g, d.past(g, .95f)), 0, true);
    const float bedAt = d.deep - 1.45f;
    const Face f = d.hang(g, bedAt);
    if (kind == 3) {                                           // the chair, the lamp over it, the little bowl
        const Face t = d.at(d.off(g, 1.10f), bedAt - .1f, Side::Door);
        const Vec3 cloth = c.tone * .8f;
        lathe(m, t.o, { { .30f, 0 }, { .28f, .05f }, { .12f, .10f }, { .10f, .42f } }, kWhitewash, 12);
        block(p, t.at(0, .50f, .10f), t.r * .27f, kUp * .06f, t.n * .34f, cloth);
        block(p, t.at(0, .84f, -.42f), t.r * .25f, kUp * .30f - t.n * .20f, (t.n * .30f + kUp * .20f) * .18f, cloth);
        block(p, t.at(0, .40f, .66f), t.r * .22f, kUp * .10f - t.n * .24f, (t.n * .10f + kUp * .24f) * .20f, cloth);
        rod(m, t.at(.52f, 0, -.35f), t.at(.52f, 1.75f, -.35f), .03f, .025f, kWhitewash, 8);
        beam(m, t.at(.52f, 1.75f, -.35f), t.at(.10f, 1.95f, .15f), .02f, kWhitewash);
        lathe(m, t.at(.10f, 1.80f, .15f), { { .17f, 0 }, { .13f, .10f }, { .03f, .15f } }, kWhitewash, 12);
        ball(q.glow, t.at(.10f, 1.80f, .15f), Vec3(.13f, .02f, .13f), kDay, 3, 9);
        lathe(q.of(K::Stone), t.at(.52f, .82f, -.02f), { { .03f, 0 }, { .13f, .06f }, { .14f, .09f }, { .06f, .04f }, { 0, .03f } }, kTileWhite, 10);
        k.solid(t, -.30f, .60f, 0, 1.0f, -.62f, .85f, Surface::Metal);
        TowerSpot& s = k.spot(t, 0, .05f, FolkAct::Sit, TowerUse::Wait, "patient"); s.seat = .56f; s.from = 9.5f; s.to = 16;
        k.act(sideways(t, -.30f, .10f, -1), 0, .55f, TowerAct::Treat, ask[3], 3, .9f);
        k.lamp(d.u(d.off(g, 1.1f), bedAt), 1.7f, d.v(d.off(g, 1.1f), bedAt), 60, 5, kDay);
    } else if (kind == 4) {                                    // two deep chairs with a rest for the arm, bags that fill
        for (int i = 0; i < 2; ++i) {
            const float at_ = bedAt + .55f - 1.25f * (float)i;
            if (at_ < 1.9f) continue;
            const Face t = shifted(d.hang(g, at_), 0, .52f);
            chair(k.part(t), t, Seat::Club, i ? c.tone : kRed * .7f);
            k.solid(t, -.42f, .42f, 0, .46f, -.45f, .40f);
            drip(k.w, t, .52f, -.1f);
            TowerSpot& s = k.spot(t, 0, .05f, FolkAct::SitDoze, TowerUse::Wait, "donor"); s.from = 10; s.to = 16;
            if (!i) k.act(t, 0, .95f, TowerAct::Treat, ask[4], 4, .8f);
        }
    } else {
        couch(k, f, c.tone * .8f);
        k.act(f, .1f, 1.15f, TowerAct::Treat, ask[kind], kind, .9f);
        TowerSpot& n = k.spot(f, -.75f, 1.05f, FolkAct::Counter, TowerUse::Work, "nurse", true); n.from = 8.5f; n.to = 17; n.table = .76f;
    }
    if (kind == 1) {                                           // letters that get smaller
        const Face t = d.hang(g, bedAt);
        NyPart& e = k.part(t);
        bar(e.of(K::Brushed), t, -.34f, .34f, 1.12f, 2.16f, 0, .06f, kSteel, 0);
        panel(e.glow, t, -.31f, .31f, 1.15f, 2.13f, .065f, Vec3(.42f, .42f, .38f));
        static const char* const rows[5] = { "E", "F P", "T O Z", "L P E D", "P E C F D" };
        const float size[5] = { .22f, .15f, .11f, .075f, .05f };
        float y = 1.86f;
        for (int i = 0; i < 5; ++i) { letters(e.of(K::Enamel), t, 0, y, size[i], rows[i], .068f, kBlack); y -= size[i] * .9f + .06f; }
    } else if (kind == 2) {                                    // buckets, rolls, and legs somebody has walked out of
        const Run s = d.run(o, d.past(o, 1.5f), std::max(d.past(o, 1.5f) + .7f, back - 1.6f));
        NyPart& e = k.part(shifted(s.f, s.mid()));
        for (int i = 0; i < 3 && s.a + .5f * (float)i < s.b; ++i) lathe(e.of(K::Metal), s.f.at(s.a + .2f + .42f * (float)i, 0, .24f), { { .13f, 0 }, { .17f, .30f }, { .15f, .30f }, { .15f, .22f }, { 0, .22f } }, i ? kSteel : kWhitewash, 10);
        for (int i = 0; i < 3; ++i) {
            const float x = -.55f + .5f * (float)i;
            rod(k.part(f).of(K::Paper), f.at(x, 1.95f, .10f), f.at(x, 1.55f, .10f), .075f, .055f, kPaper, 9);
            rod(k.part(f).of(K::Paper), f.at(x, 1.57f, .08f), f.at(x, 1.53f, .24f), .055f, .045f, kPaper, 9);
        }
    } else if (kind == 0) {
        if (k.g.chance(.35f)) skeleton(k, d.at(d.off(o, .36f), std::max(1.6f, std::min(2.0f, back - 1.6f)), g));
        lightBox(k, d.hang(g, bedAt), -.2f, 1.25f, k.g.n(3));
    } else if (kind == 5) trolley(k.w, d.at(d.off(g, .40f), d.past(g, 1.75f) + 1.0f, o), c.blanket, 2);
    if (d.wide > 8 && d.deep > 9) {                              // a corner has room for more than one at a time
        for (int i = 0; i < 2; ++i) { const Face bed_ = d.at(.5f * d.wide, 3.0f + 3.2f * (float)i, Side::Door); couch(k, bed_, i ? c.tone : c.blanket); bedCurtain(k, bed_, 1.25f, 1.9f, .5f, 1, c.blanket); }
        seatRow(k, d.at(d.off(o, .5f), 5.0f, g), -1.9f, 1.9f, c.tone, c.tone * .6f, "patient", 9, 16.5f);
    }
    k.troughs(d.room, 2.6f, 78, !(d.way & 1));
}
// Where those who may get up spend the day.
void dayRoom(const Den& d, const Care& c, bool children) {
    Storey& k = d.k;
    const Side g = d.shut(), o = d.other();
    const Face lo = d.wall(Side::Lo);
    monitorOn(k.w, d.wall(g), d.on(g, .5f * d.deep), 1.30f, 1.25f, .10f, 3);
    // Two rows of soft chairs before the set.
    for (int r = 0; r < 2; ++r) for (int i = 0; i < 4; ++i) {
        const float s = d.off(g, 2.6f + 1.3f * (float)r), at_ = .5f * d.deep + 1.0f * ((float)i - 1.5f);
        if (s < 1.9f || s > d.wide - .8f || at_ < 1.0f || at_ > d.deep - .6f) continue;
        const Face t = d.at(s, at_, g);
        chair(k.part(t), t, Seat::Club, (i + r) & 1 ? c.tone : lerp(c.tone, kLeather, .5f));
        k.solid(t, -.40f, .40f, 0, .46f, -.42f, .38f);
        TowerSpot& s_ = k.spot(t, 0, .06f, i % 2 ? FolkAct::SitDoze : FolkAct::SitCrossed, TowerUse::Home, children ? "child" : "patient"); s_.from = 9; s_.to = 20.5f;
    }
    // Cards and a jigsaw that has been there since the summer.
    for (int i = 0; i < 3; ++i) {
        const float at_ = i == 0 ? 2.3f : i == 1 ? d.deep - 1.4f : .5f * (d.deep + .9f);
        if (d.wide < 6.5f || (i && at_ < 4.8f) || (i == 2 && d.deep < 9)) continue;
        const Face t = d.at(d.off(o, i == 2 ? 2.8f : 2.0f), at_, Side::Door);
        NyPart& q = k.part(t);
        roundTable(q, t.o, .50f, c.wood, false);
        k.solid(t, -.42f, .42f, 0, .75f, -.42f, .42f);
        for (int j = 0; j < 14; ++j) crate(q.of(K::Plaster), t, k.g.in(-.32f, .26f), k.g.in(-.24f, .34f), .752f, .757f, -.05f + .06f * (float)(j % 5) - .1f, -.01f + .06f * (float)(j % 5) - .1f, kKid[j % 5] * .8f, 0);
        spotsAround(k, t, .50f, .50f, 1, true, Seat::Slat, c.wood, i ? FolkAct::SitTalk : FolkAct::SitTable, TowerUse::Meet, "patient");
    }
    const Run s = g == Side::Lo ? d.run(Side::Door, 2.6f, std::min(d.wide - 1.5f, 7.0f)) : d.run(Side::Lo, 3.2f, d.deep - 2.6f);
    if (s.len() > 1.2f) books(k.w.h, s.f, s.a, s.b, 0, 4, .34f, .035f, c.wood);
    painting(k.w.h, lo, d.on(Side::Lo, d.deep - 1.3f), 1.25f, 1.1f, .7f, Picture::Fields, c.wood);
    palm(k.w.h, d.u(d.off(o, .6f), d.deep - .6f), k.y, d.v(d.off(o, .6f), d.deep - .6f), 1.7f, kWhitewash);
    k.act(s.f, s.mid(), .95f, TowerAct::Read, "Borrow something to read", 720 + k.n, 1.0f);
    lit(d, 70);
}

// ------------------------------------------------------------------- wards ---
namespace {
void single(const Den& d, const Care& c, const char* who, int id) {
    Storey& k = d.k;
    const Face f = d.hang(Side::Hi, d.deep - 1.75f);
    Patient p;
    p.who = who; p.side = d.toward(f, Side::Back); p.visited = d.wide > 3.9f && k.g.chance(.6f); p.drip = k.g.chance(.4f); p.empty = k.g.chance(.15f);
    p.id = id; p.blanket = c.blanket;
    sickBed(k, f, p);
    const Face lo = d.wall(Side::Lo);
    monitorOn(k.w, lo, d.on(Side::Lo, d.deep - 1.75f), 1.75f, .60f, .12f, k.g.n(6));
    const Face a = shifted(d.hang(Side::Lo, d.deep - .75f), 0, .50f);
    chair(k.part(a), a, Seat::Club, c.tone);
    k.solid(a, -.40f, .40f, 0, .46f, -.44f, .38f);
    TowerSpot& s = k.spot(a, 0, .06f, FolkAct::SitBook, TowerUse::Home, who); s.from = 11; s.to = 17;
    basin(k.w, d.hang(Side::Hi, .55f), 0, true);
    painting(k.w.h, lo, d.on(Side::Lo, 2.0f), 1.35f, .7f, .5f, (Picture)k.g.n(8), c.wood);
    k.spots(d.room, 2.2f, 65);
}
// A row of basins, linen on wheels, a chair somebody has been pushed in: along the wall by the corridor.
void strip(const Den& h, const Care& c, float s0, float s1) {
    Storey& k = h.k;
    trolley(k.w, h.at(s0, .55f, Side::Back), c.blanket, 0);
    wheelchair(k.w, h.at(s1, .75f, Side::Back));
    k.solid(h.at(s1, .75f, Side::Back), -.3f, .3f, 0, .9f, -.35f, .45f, Surface::ThinMetal);
}
}

void wardFloor(Storey& k, const Care& c, const Ring& r) {
    const int sort = (k.n / 2 + 2) % 3;                         // medical, surgical, those who stay
    static const char* const who[3] = { "patient", "patient after an operation", "old patient" };
    DoorSpec in = wardDoor(c, "WARD", false, 1.5f);
    BedLook l;
    l.who = who[sort];
    // The front: four or five bays, the desk in the middle where all of them can be seen.
    const Ends e = endsOf(k, r, 0);
    const float D = depthOf(k, r, 0), util = 3.1f;
    const Den h(k, stretch(k, 0, e.a, e.b, 0, D - util - kPart, c.ward, "Ward"), 2);
    closets(k, cells(k, 0, e.a, e.b, D - util, D, sort == 1 ? std::vector<Cell>{ { "Bathroom", .8f, BathRoom }, { "Linen", 1, Linen }, { "", 0, Way }, { "Sluice", 1, Sluice }, { "Drugs", 1, Drugs }, { "Sister", 1.2f, Sister }, { "", 0, Way }, { "Pantry", 1, Pantry } }
                                                              : std::vector<Cell>{ { "Linen", 1, Linen }, { "", 0, Way }, { "Drugs", 1, Drugs }, { "Pantry", 1.2f, Pantry }, { "Sluice", 1.1f, Sluice }, { "", 0, Way }, { "Bathroom", .8f, BathRoom } }, c.room, c.hall, wardDoor(c, "")), c);
    bedBays(h, c, 0, k.bays(0, 6.7f, e.a, e.b), l);
    station(k, h.at(.5f * h.wide, h.deep - 6.35f, Side::Back), sort == 2 ? 3.4f : 4.6f, c, "Ask the nurse who lies where", "nurse", 10 + k.n);
    lit(h, 80);
    // The corners: where one sits up, and where the doctors' round begins.
    dayRoom(corner(k, r, 0, true, c.soft, "Day room", wardDoor(c, "DAY ROOM")), c, false);
    {
        const Den d = corner(k, r, 0, false, c.room, sort == 1 ? "Dressings" : "Seminar room", wardDoor(c, sort == 1 ? "DRESSINGS" : "SEMINAR"));
        if (sort != 1) { meetingRoom(k, d.room, d.way, c.wood, c.tone); skeleton(k, d.at(d.wide - .5f, d.deep - .5f, Side::Door)); }
        else {
            treatment(d, c, 5);
        }
    }
    // The back: rooms for one along their own passage, or a second hall for the other sex.
    const Ends g = endsOf(k, r, 2);
    const float B = depthOf(k, r, 2);
    if (sort == 1) {
        const Den o(k, stretch(k, 2, g.a, g.b, 0, B, c.ward, "Ward"), 0);
        for (float t : { .12f, .84f }) { in.label = t < .5f ? "WARD" : "WARD"; o.door(t * o.wide, in); }
        l.perSide = 3; l.pitch = 2.35f;
        bedBays(o, c, 2, k.bays(2, 6.7f, g.a, g.b), l);
        station(k, o.at(.48f * o.wide, 3.6f, Side::Back), 3.6f, c, "Ask the nurse who lies where", "nurse", 40 + k.n);
        strip(o, c, .30f * o.wide, .68f * o.wide);
        lit(o, 80);
    } else {
        const Track t = track(k, r, c, 2, g.a, g.b, 5.1f, 1.95f, 4.5f, c.ward, "Single room",
                              { { "Doctor", 1.2f, Sister }, { "Bathroom", .7f, BathRoom }, { "", 0, Way }, { "Notes", 1, Notes }, { "Pantry", 1, Pantry }, { "", 0, Way }, { "Bathroom", .7f, BathRoom }, { "Stores", 1.2f, Stores } });
        int id = k.n * 100 + 70;
        for (const Den& d : t.sun) single(d, c, who[sort], id++);
        closets(k, t.inner, c);
    }
    for (bool low : { true, false }) {
        const Den d = corner(k, r, 2, low, low ? c.soft : c.room, low ? "Relatives" : "Doctors", wardDoor(c, low ? "RELATIVES" : "DOCTORS"));
        if (low) {
            waitingRoom(k, d.room, d.way, c.tone);
            k.act(d.at(.5f * d.wide, .5f * d.deep, Side::Door), 0, .75f, TowerAct::Read, "Read a leaflet on what comes next", 740 + k.n, 1.0f);
        } else {
            DeskField q; q.what = "doctor"; q.from = 7.5f; q.to = 19; q.most = 8; q.chair = c.tone * .6f; q.aisle = 1.3f; q.between = 1.5f;
            const Box3 b = k.box(d.room);
            deskField(k, b.u0 + 1.0f, b.u1 - 1.0f, b.v0 + 2.0f, b.v1 - .8f, kToFront, q);
            for (int i = 0; i < 4; ++i) lightBox(k, d.wall(d.shut()), d.on(d.shut(), 2.4f + .75f * (float)i), 1.3f, i);
            lit(d, 80);
        }
    }
    const Den a = sideRoom(k, r, 3, c.ward, "Six beds", wardDoor(c, "SIX BEDS")), b = sideRoom(k, r, 1, c.room, sort == 2 ? "Exercises" : "Treatment", wardDoor(c, "TREATMENT"));
    for (int i = 0; i < 3; ++i) {                              // three against each of two walls would not leave a way: one row, wide apart
        const Face f = a.hang(Side::Back, 2.6f + 3.1f * (float)i);
        Patient p; p.who = who[sort]; p.side = 1; p.visited = i == 1; p.id = k.n * 100 + 90 + i; p.blanket = c.blanket; p.drip = i == 2;
        sickBed(k, f, p);
        bedCurtain(k, f, 1.5f, 2.3f, i == 2 ? .3f : .85f, -1, lerp(c.tone, kLinen, .5f));
    }
    lit(a);
    treatment(b, c, sort == 1 ? 4 : 5);
    couch(k, b.hang(Side::Hi, 1.0f + .5f * b.deep), c.tone);
}

// ------------------------------------------------------------ intensive care ---
void intensiveFloor(Storey& k, const Care& c, const Ring& r) {
    RoomLook l = c.ward;
    l.zone = TowerZone::Staff; l.f.fa = Vec3(.40f, .47f, .50f); l.blind = Blind::Roller;
    const Ends e = endsOf(k, r, 0);
    const float D = depthOf(k, r, 0);
    const Den h(k, stretch(k, 0, e.a, e.b, 0, D, l, "Intensive care"), 2);
    for (float t : { .10f, .90f }) h.door(t * h.wide, wardDoor(c, "INTENSIVE CARE", false, 1.5f));
    BedLook b;
    b.who = "patient, very ill"; b.perSide = 1; b.pitch = 4.2f; b.glass = b.oneSide = b.wired = true; b.full = .9f;
    const std::vector<Bay> cuts = k.bays(0, 4.5f, e.a, e.b);
    bedBays(h, c, 0, cuts, b);
    // By every bed the machine that breathes, and pumps on a pole.
    for (const Bay& q : cuts) {
        const Face f = h.at(q.a - k.box(h.room).u0 + .45f, h.deep - 4.15f, Side::Hi);
        NyPart& p = k.part(f);
        Mesh& m = p.of(K::Metal);
        crate(m, f, -.26f, .26f, .10f, .95f, -.24f, .24f, c.tone, 0);
        crate(m, f, -.26f, .26f, .95f, 1.42f, -.24f, .10f, kWhitewash, 0);
        monitorOn(k.w, f, 0, 1.0f, .42f, .16f, 2);
        lathe(p.of(K::Moulded), f.at(.12f, .95f, .17f), { { .07f, 0 }, { .08f, .04f }, { .06f, .07f }, { .08f, .11f }, { .06f, .14f }, { .08f, .18f }, { .04f, .22f } }, kBlack * 1.6f, 9);
        k.solid(f, -.26f, .26f, 0, 1.4f, -.24f, .24f, Surface::Metal);
    }
    for (int i = 0; i < 2; ++i) {
        const float s = h.wide * (i ? .72f : .28f);
        station(k, h.at(s, 5.9f, Side::Back), 3.8f, c, i ? "Ask if you may go in" : "Ask how the night was", "nurse", 60 + i);
    }
    // Between the desks a table where the doctors stand, and the wall where everything is written up.
    {
        const Face t = h.at(.5f * h.wide, 5.0f, Side::Back);
        crate(k.part(t).of(K::Wood), t, -.9f, .9f, .98f, 1.03f, -.45f, .45f, c.wood, 0);
        crate(k.part(t).of(K::Wood), t, -.8f, .8f, 0, .98f, -.35f, .35f, c.wood * .8f, kNoFoot);
        papers(k.part(t).of(K::Plaster), t, .2f, 1.03f, 0, 5, 3);
        k.solid(t, -.9f, .9f, 0, 1.03f, -.45f, .45f);
        for (float x : { -.5f, .5f }) { TowerSpot& s = k.spot(t, x, .72f, x < 0 ? FolkAct::Talk : FolkAct::Paper, TowerUse::Work, "doctor", true); s.from = 7; s.to = 21; s.table = 1.03f; }
        const Run w = h.run(Side::Door, .34f * h.wide, .66f * h.wide);
        NyPart& q = k.part(shifted(w.f, w.mid()));
        bar(q.of(K::Brushed), w.f, w.a, w.b, 1.0f, 2.3f, 0, .03f, kSteel, 0);
        panel(q.of(K::Plaster), w.f, w.a + .04f, w.b - .04f, 1.04f, 2.26f, .035f, Vec3(.74f, .75f, .74f));
        for (int i = 0; i < 7; ++i) for (int j = 0; j < 9; ++j) {
            const float x = lerpf(w.a + .15f, w.b - .9f, (float)j / 8.0f), y = 1.14f + .15f * (float)i;
            if (k.g.chance(.8f)) panel(q.of(K::Moulded), w.f, x, x + k.g.in(.15f, .60f), y, y + .035f, .038f, j == 0 ? kBlack : k.g.chance(.2f) ? kRed : kNavy * 2.5f);
        }
        k.act(w.f, w.mid(), .9f, TowerAct::Read, "Read the board of beds", 750, 1.2f);
        cupboard(k, h.wall(Side::Door), h.run(Side::Door, .20f * h.wide, .31f * h.wide).a, h.run(Side::Door, .20f * h.wide, .31f * h.wide).b, c.blanket, 5);
        cupboard(k, h.wall(Side::Door), h.run(Side::Door, .69f * h.wide, .80f * h.wide).a, h.run(Side::Door, .69f * h.wide, .80f * h.wide).b, c.blanket, 9);
    }
    lit(h, 85);
    // The back: four rooms with a glass wall for those nobody may catch it from.
    const Ends g = endsOf(k, r, 2);
    const Track t = track(k, r, c, 2, g.a, g.b, 5.3f, 2.1f, 6.7f, l, "Isolation",
                          { { "Drugs", 1, Drugs }, { "Sluice", 1, Sluice }, { "", 0, Way }, { "Blood gases", 1.4f, -1 }, { "Pantry", 1, Pantry }, { "", 0, Way }, { "Stores", 1.2f, Stores } });
    int id = k.n * 100 + 70;
    for (const Den& d : t.sun) {
        k.pane(d.room, d.way, k.box(d.room).u0 + 1.8f, k.box(d.room).u1 - .3f, .95f, 2.3f, kSteel, 4);
        const Face f = d.at(.5f * d.wide + .5f, d.deep - .16f, Side::Door);
        const Run w = d.run(Side::Back, .5f * d.wide - .3f, .5f * d.wide + 1.3f);
        bar(k.part(f).of(K::Plaster), w.f, w.a, w.b, 0, 2.1f, 0, .15f, c.blanket, kNoFoot);
        k.solid(w.f, w.a, w.b, 0, 2.1f, 0, .15f);
        Patient p; p.who = "patient, very ill"; p.drip = p.screen = true; p.id = id++; p.blanket = kLinen; p.side = d.toward(f, Side::Hi);
        sickBed(k, f, p);
        basin(k.w, d.hang(Side::Hi, .7f), 0, true);
        TowerSpot& s = k.spot(f, -p.side * .95f, 1.6f, FolkAct::Paper, TowerUse::Work, "nurse", true); s.from = 7; s.to = 23;
        lit(d, 65);
    }
    for (size_t i = 0; i < t.inner.rooms.size(); ++i) if (t.inner.kinds[i] == -1) {
        const Den& d = t.inner.rooms[i];
        const Run b2 = d.run(Side::Back, .1f, d.wide - .1f);
        buffet(k.w, shifted(b2.f, 0, .66f), b2.a, b2.b, .92f, .64f, K::Enamel, c.blanket, kWhitewash, 4);
        for (float q : { .25f, .55f }) {
            const float x = lerpf(b2.a, b2.b, q);
            crate(k.part(b2.f).of(K::Enamel), b2.f, x - .28f, x + .28f, .92f, 1.36f, .10f, .52f, kWhitewash, 0);
            monitorOn(k.w, b2.f, x, 1.02f, .36f, .53f, 2);
        }
        TowerSpot& s = k.spot(b2.f, lerpf(b2.a, b2.b, .5f), 1.05f, FolkAct::Counter, TowerUse::Work, "technician", true); s.from = 7; s.to = 21; s.table = .92f;
        lit(d);
    }
    Celled rest;
    for (size_t i = 0; i < t.inner.rooms.size(); ++i) if (t.inner.kinds[i] != -1) { rest.rooms.push_back(t.inner.rooms[i]); rest.kinds.push_back(t.inner.kinds[i]); }
    closets(k, rest, c);
    const Den w = corner(k, r, 2, true, c.soft, "Relatives", wardDoor(c, "RELATIVES")), m = corner(k, r, 2, false, c.room, "Equipment", wardDoor(c, "EQUIPMENT", true));
    waitingRoom(k, w.room, w.way, c.tone);
    storeRoom(k, m.room, m.way, 0);
    const Den q = corner(k, r, 0, true, c.soft, "Quiet room", wardDoor(c, "QUIET ROOM")), s = corner(k, r, 0, false, c.room, "Night doctor", wardDoor(c, "NIGHT DOCTOR"));
    dayRoom(q, c, false);
    OfficeLook o; o.wood = c.wood; o.sofa = o.books = true; o.what = "doctor on nights"; o.from = 20; o.to = 8; o.desk = Desk::Boss;
    privateOffice(k, s.room, 0, s.way, o);
    for (int i = 0; i < 2; ++i) {
        const Face f = s.hang(Side::Hi, 1.2f + 1.5f * (float)i);
        if (i) break;
        bed(k.w, f, Bed::Bunk, c.blanket);
        TowerSpot& z = k.spot(f, 0, .6f, FolkAct::SitDoze, TowerUse::Bed, "doctor"); z.from = 1; z.to = 6;
    }
    const Den a = sideRoom(k, r, 3, c.room, "Procedures", wardDoor(c, "PROCEDURES")), b3 = sideRoom(k, r, 1, l, "Step down", wardDoor(c, "STEP DOWN"));
    treatment(a, c, 5);
    for (int i = 0; i < 3; ++i) {
        const Face f = b3.hang(Side::Back, 2.6f + 3.1f * (float)i);
        Patient p; p.side = 1; p.visited = i == 1; p.screen = true; p.id = k.n * 100 + 90 + i; p.blanket = c.blanket;
        sickBed(k, f, p);
        bedCurtain(k, f, 1.5f, 2.3f, .8f, -1, c.blanket);
    }
    lit(b3);
}

// ---------------------------------------------------------------- children ---
namespace {
void rainbow(Storey& k, const Face& f, float x, float y, float size) {
    static const Vec3 bow[6] = { { .66f, .10f, .08f }, { .76f, .38f, .06f }, { .76f, .66f, .12f }, { .12f, .46f, .20f }, { .10f, .30f, .66f }, { .36f, .14f, .52f } };
    Mesh& p = k.part(shifted(f, x)).of(K::Plaster);
    for (int i = 0; i < 6; ++i) {
        const float r0 = size * (1 - .09f * (float)i), r1 = r0 - .09f * size;
        for (int s = 0; s < 12; ++s) {
            const float a = PI * (float)s / 12.0f, b = PI * (float)(s + 1) / 12.0f;
            facing(p, f.n, f.at(x + r0 * std::cos(a), y + r0 * std::sin(a), .012f), f.at(x + r0 * std::cos(b), y + r0 * std::sin(b), .012f), f.at(x + r1 * std::cos(b), y + r1 * std::sin(b), .012f), f.at(x + r1 * std::cos(a), y + r1 * std::sin(a), .012f), bow[i]);
        }
    }
}
void fish(Storey& k, const Face& f, float x, float y, float size, const Vec3& col) {
    Mesh& p = k.part(shifted(f, x)).of(K::Plaster);
    for (int i = 0; i < 10; ++i) {
        const float a = TWO_PI * (float)i / 10.0f, b = TWO_PI * (float)(i + 1) / 10.0f;
        tri(p, f.n, f.at(x, y, .012f), f.at(x + size * std::cos(a), y + .55f * size * std::sin(a), .012f), f.at(x + size * std::cos(b), y + .55f * size * std::sin(b), .012f), col * (1 - .05f * (float)(i % 4)));
    }
    tri(p, f.n, f.at(x - .8f * size, y, .014f), f.at(x - 1.5f * size, y + .5f * size, .014f), f.at(x - 1.5f * size, y - .5f * size, .014f), col * .8f);
    panel(p, f, x + .45f * size, x + .57f * size, y + .10f * size, y + .22f * size, .016f, kBlack);
}
void bear(Storey& k, const Face& f, float x, float d, const Vec3& fur) {
    Mesh& p = k.part(shifted(f, x, d)).of(K::Plaster);
    const Vec3 o = f.at(x, .012f, d);
    ball(p, o + kUp * .24f, Vec3(.20f, .24f, .20f), fur, 6, 10);
    ball(p, o + kUp * .56f, Vec3(.15f, .15f, .15f), fur, 6, 10);
    ball(p, o + kUp * .53f + f.n * .13f, Vec3(.055f, .045f, .055f), lerp(fur, kPaper, .45f), 4, 7);
    for (float e : { -1.0f, 1.0f }) {
        ball(p, o + f.r * (.12f * e) + kUp * .68f, Vec3(.05f, .05f, .05f), fur * .8f, 4, 7);
        ball(p, o + f.r * (.18f * e) + kUp * .30f + f.n * .08f, Vec3(.06f, .12f, .06f), fur, 4, 7);
        ball(p, o + f.r * (.12f * e) + kUp * .07f + f.n * .18f, Vec3(.09f, .07f, .09f), fur, 4, 7);
        ball(p, o + f.r * (.05f * e) + kUp * .60f + f.n * .135f, Vec3(.014f, .016f, .014f), kBlack, 3, 5);
    }
}
void rockingHorse(Storey& k, const Face& f, const Vec3& paint) {
    NyPart& q = k.part(f);
    Mesh &o = q.of(K::Wood), &p = q.of(K::Plaster);
    for (float e : { -.17f, .17f }) {
        Vec3 last = f.at(-.58f, .16f, e);
        for (int i = 1; i <= 8; ++i) { const float t = -1 + .25f * (float)i; const Vec3 n = f.at(.58f * t, .02f + .14f * t * t, e); beam(o, last, n, .022f, kRed); last = n; }
        for (float x : { -.26f, .26f }) rod(o, f.at(x * 1.2f, .06f, e), f.at(x * .8f, .46f, .55f * e), .022f, .032f, paint, 6);
    }
    blob(o, f.at(0, .54f, 0), f.r * .34f, kUp * .13f, f.n * .12f, paint, 6, 10);
    rod(o, f.at(.24f, .58f, 0), f.at(.42f, .88f, 0), .085f, .06f, paint, 8);
    blob(o, f.at(.50f, .90f, 0), f.r * .14f - kUp * .05f, kUp * .065f, f.n * .055f, paint, 5, 8);
    for (int i = 0; i < 5; ++i) crate(p, f, .20f + .05f * (float)i, .25f + .05f * (float)i, .64f + .06f * (float)i, .76f + .06f * (float)i, -.02f, .02f, kWalnut, 0);
    block(p, f.at(-.02f, .67f, 0), f.r * .13f, kUp * .02f, f.n * .11f, kRed);
    rod(p, f.at(-.32f, .56f, 0), f.at(-.46f, .28f, 0), .03f, .015f, kWalnut, 6);
    k.solid(f, -.55f, .55f, 0, .72f, -.2f, .2f);
}
void playroom(const Den& d, const Care& c) {
    Storey& k = d.k;
    const float cs = .55f * d.wide, cd = .55f * d.deep;
    const Box3 b = k.box(d.room);
    const float cu = d.u(cs, cd), cv = d.v(cs, cd);
    rug(k.w, cu - 2.3f, cu + 2.3f, cv - 1.8f, cv + 1.8f, k.y, Vec3(.14f, .34f, .20f), Vec3(.62f, .50f, .16f));
    const Face f = d.at(cs, cd, Side::Door);
    // A tower of blocks with a train going round it.
    Mesh& o = k.part(f).of(K::Wood);
    for (int i = 0; i < 12; ++i) { const float x = i < 7 ? -.4f + .22f * (float)(i % 4) : k.g.in(-1.5f, 1.5f), z = i < 7 ? 0.0f : k.g.in(-.9f, .9f), y = i < 7 ? .04f + .19f * (float)(i / 4) : .04f; crate(o, f, x, x + .18f, y, y + .18f, z, z + .18f, kKid[i % 5], 0); }
    for (int i = 0; i < 4; ++i) {
        const float x = -.7f + .34f * (float)i;
        crate(o, f, x, x + .28f, .07f, .20f, .75f, .90f, kKid[(i + 1) % 5], 0);
        if (!i) rod(o, f.at(x + .08f, .20f, .825f), f.at(x + .08f, .30f, .825f), .03f, .04f, kBlack, 7);
        for (float e : { .06f, .22f }) for (float z : { .74f, .91f }) rod(o, f.at(x + e, .07f, z - .01f), f.at(x + e, .07f, z + .01f), .035f, .035f, kBlack, 8);
    }
    bear(k, f, 1.35f, -.2f, Vec3(.42f, .26f, .12f));
    bear(k, f, -1.55f, -.7f, Vec3(.56f, .50f, .42f));
    rockingHorse(k, d.at(.72f * d.wide, d.deep - 1.1f, Side::Door), kPaper);
    rockingHorse(k, d.at(.72f * d.wide - 1.6f, d.deep - 1.1f, Side::Door), Vec3(.34f, .20f, .10f));
    // Small tables with paint on them.
    for (int i = 0; i < 2; ++i) {
        const Face t = d.at(d.wide - 1.35f, 2.0f + 2.1f * (float)i, Side::Lo);
        NyPart& q = k.part(t);
        crate(q.of(K::Wood), t, -.55f, .55f, .50f, .53f, -.36f, .36f, i ? kKid[2] : kKid[1], 0);
        for (float x : { -.46f, .46f }) for (float z : { -.28f, .28f }) beam(q.of(K::Wood), t.at(x, 0, z), t.at(x, .5f, z), .022f, c.wood);
        for (int j = 0; j < 3; ++j) { panel(q.of(K::Paper), { t.at(0, .532f, 0), t.r, kUp, 0 }, -.45f + .32f * (float)j, -.2f + .32f * (float)j, 0, .001f, .002f, kPaper); mugAt(q.of(K::Paper), t.at(-.3f + .3f * (float)j, .53f, .15f), kKid[(i + j) % 5]); }
        k.solid(t, -.55f, .55f, 0, .53f, -.36f, .36f);
        for (float s : { -1.0f, 1.0f }) for (float x : { -.28f, .28f }) {
            const Face h{ t.at(x, 0, s * .62f), t.r * -s, t.n * -s, 0 };
            crate(k.part(h).of(K::Wood), h, -.15f, .15f, 0, .29f, -.14f, .14f, kKid[(x > 0) + 2 * (s > 0)], kNoFoot);
            crate(k.part(h).of(K::Wood), h, -.15f, .15f, .29f, .58f, -.14f, -.11f, kKid[(x > 0) + 2 * (s > 0)], kNoFoot);
            TowerSpot& p = k.spot(h, 0, 0, FolkAct::SitTable, TowerUse::Meet, "child"); p.seat = .30f; p.table = .53f; p.from = 9; p.to = 18;
        }
    }
    const Run lo = d.run(Side::Lo, 2.4f, .5f * d.deep);
    if (lo.len() > 1.0f) {
        books(k.w.h, lo.f, lo.a, std::min(lo.b, lo.a + 2.4f), 0, 2, .32f, .045f, kKid[3]);
        for (int i = 0; i < 6; ++i) fish(k, lo.f, lo.a + .4f + k.g.f() * (lo.len() - .8f), 1.2f + .22f * (float)i, k.g.in(.10f, .24f), kKid[i % 5]);
    }
    rainbow(k, d.wall(d.shut()), d.on(d.shut(), .74f * d.deep), 1.05f, 1.2f);
    TowerSpot& n = k.spot(d.at(cs - 1.9f, cd - .2f, Side::Hi), 0, 0, FolkAct::Kneel, TowerUse::Work, "play nurse"); n.from = 9; n.to = 17;
    k.act(d.at(cs, cd, Side::Door), 0, 1.5f, TowerAct::Visit, "Build a tower with the children", 1000, 1.3f);
    (void)b;
    lit(d, 85);
}
void schoolroom(const Den& d) {
    Storey& k = d.k;
    const Side g = d.shut();
    const Face f = d.wall(g);
    blackboard(k.w, f, d.on(g, .5f * d.deep), 3.0f, 1);
    for (int i = 0; i < 4; ++i) for (int j = 0; j < 4; ++j) {
        const float s = d.off(g, 2.9f + 1.4f * (float)i), at_ = .5f * d.deep + 1.5f * ((float)j - 1.5f);
        if (s < 1.6f || s > d.wide - 1.0f || at_ < 1.3f || at_ > d.deep - .7f) continue;
        const Face t = d.at(s, at_, g);
        pupilDesk(k.w, t, (uint32_t)(i * 7 + j + 1));
        TowerSpot& p = k.spot(t, 0, -.30f, FolkAct::SitRead, TowerUse::Meet, "child"); p.seat = .42f; p.table = .68f; p.from = 9.5f; p.to = 12.5f;
    }
    const Run w = d.run(Side::Door, 2.6f, std::min(6.0f, d.wide - 1.0f));
    books(k.w.h, w.f, w.a, w.b, 0, 3, .34f, .04f, kKid[1]);
    k.act(w.f, w.mid(), .9f, TowerAct::Read, "Read a story out loud", 722, 1.0f);
    TowerSpot& t = k.spot(f, d.on(g, .5f * d.deep) + 1.0f, .8f, FolkAct::Talk, TowerUse::Work, "teacher"); t.from = 9; t.to = 14;
    lit(d, 80);
}
}

void childrenFloor(Storey& k, const Care& c, const Ring& r) {
    RoomLook l = c.ward;
    l.f.dress.dadoCol = Vec3(.62f, .50f, .22f); l.f.fa = Vec3(.52f, .56f, .60f); l.blind = Blind::Drapes; l.cloth = Vec3(.62f, .36f, .14f);
    const Ends e = endsOf(k, r, 0);
    const float D = depthOf(k, r, 0), util = 3.1f;
    const Den h(k, stretch(k, 0, e.a, e.b, 0, D - util - kPart, l, "Children's ward"), 2);
    closets(k, cells(k, 0, e.a, e.b, D - util, D, { { "Milk kitchen", 1.1f, Pantry }, { "", 0, Way }, { "Bathroom", .8f, BathRoom }, { "Drugs", .9f, Drugs }, { "Linen", 1, Linen }, { "", 0, Way }, { "Sister", 1.3f, Sister } }, c.room, c.hall, wardDoor(c, "")), c);
    BedLook b;
    b.who = "child"; b.cot = true; b.open = .88f; b.full = .75f;
    const std::vector<Bay> cuts = k.bays(0, 6.7f, e.a, e.b);
    bedBays(h, c, 0, cuts, b);
    for (size_t i = 0; i + 1 < cuts.size(); ++i) {             // a painted sign at the mouth of every bay
        const Face f = h.at(.5f * (cuts[i].b + cuts[i + 1].a) - k.box(h.room).u0, h.deep - 5.21f, Side::Door);
        static const char* const names[4] = { "WHALES", "OWLS", "FOXES", "FROGS" };
        crate(k.part(f).of(K::Wood), f, -.06f, .06f, 2.0f, 2.3f, -.02f, .02f, kKid[i % 5], 0);
        written(k.part(f).of(K::Metal), f, 0, 2.38f, .13f, 1.2f, names[i % 4], .03f, kKid[(i + 1) % 5]);
    }
    station(k, h.at(.5f * h.wide, h.deep - 6.35f, Side::Back), 4.2f, c, "Ask when visiting is over", "children's nurse", 80);
    lit(h, 85);
    playroom(corner(k, r, 0, true, l, "Playroom", wardDoor(c, "PLAYROOM")), c);
    schoolroom(corner(k, r, 0, false, l, "Schoolroom", wardDoor(c, "SCHOOL")));
    const Ends g = endsOf(k, r, 2);
    const Track t = track(k, r, c, 2, g.a, g.b, 5.1f, 1.95f, 4.5f, l, "Mother and child",
                          { { "Pantry", 1, Pantry }, { "", 0, Way }, { "Bathroom", .8f, BathRoom }, { "Doctor", 1.2f, Sister }, { "Toys", 1, Stores }, { "", 0, Way }, { "Sluice", 1, Sluice } });
    int id = k.n * 100 + 70;
    for (const Den& d : t.sun) {                               // the child's cot, and a sofa its mother sleeps on
        const Face f = d.hang(Side::Hi, d.deep - 1.5f);
        Patient p; p.cot = true; p.who = "child"; p.side = d.toward(f, Side::Back); p.id = id; p.visited = d.wide > 3.9f; p.blanket = kKid[id % 5]; p.drip = id % 3 == 0;
        sickBed(k, f, p);
        const Face s = shifted(d.hang(Side::Lo, d.deep - 1.25f), 0, .48f);
        if (d.wide > 4.2f) { sofa(k.w, s, 1.7f, c.tone); TowerSpot& m = k.spot(s, .2f, .1f, FolkAct::SitDoze, TowerUse::Home, "mother"); m.from = 18; m.to = 9; }
        fish(k, d.wall(Side::Lo), d.on(Side::Lo, d.deep - 1.25f), 1.55f, .26f, kKid[(id + 2) % 5]);
        bear(k, d.at(d.wide - .45f, .55f, Side::Door), 0, 0, lerp(kKid[id % 5], kLinen, .5f));
        k.spots(d.room, 2.2f, 65);
        ++id;
    }
    closets(k, t.inner, c);
    const Den w = corner(k, r, 2, true, c.soft, "Parents", wardDoor(c, "PARENTS")), q = corner(k, r, 2, false, l, "Older children", wardDoor(c, "DAY ROOM"));
    waitingRoom(k, w.room, w.way, kKid[1]);
    dayRoom(q, c, true);
    treatment(sideRoom(k, r, 3, l, "Treatment", wardDoor(c, "TREATMENT")), c, 0);
    treatment(sideRoom(k, r, 1, l, "Children's dentist", wardDoor(c, "DENTIST")), c, 3);
}

// --------------------------------------------------------------- maternity ---
namespace {
void nursery(Storey& k, const Den& d, const Ring& r, int hall, const Care& c) {
    // Behind the glass, in rows, everybody who is less than a week old.
    const Box3 b = k.box(d.room);
    k.pane(d.room, across(d.way), b.u0 + .4f, b.u1 - .4f, .85f, 2.3f, kSteel, 5);
    const float s0 = .9f, s1 = d.wide - .9f, first = d.deep - .85f;
    const int n = std::max(2, (int)((s1 - s0) / .85f));
    int born = 0;
    for (int row_ = 0; row_ < 2; ++row_) for (int i = 0; i < n; ++i) {
        const float at_ = first - 1.35f * (float)row_;
        if (at_ < 1.7f) continue;
        const Face f = d.at(lerpf(s0, s1, ((float)i + .5f) / (float)n), at_, Side::Back);
        NyPart& q = k.part(f);
        Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
        for (float x : { -.20f, .20f }) beam(m, f.at(x, .05f, -.25f), f.at(x, .74f, -.25f), .012f, kChrome);
        for (float x : { -.20f, .20f }) beam(m, f.at(x, .05f, .25f), f.at(x, .74f, .25f), .012f, kChrome);
        crate(m, f, -.22f, .22f, .30f, .33f, -.30f, .30f, kWhitewash, 0);
        crate(p, f, -.23f, .23f, .74f, .80f, -.34f, .34f, kLinen, 0);
        for (float x : { -.24f, .23f }) crate(m, f, x, x + .01f, .74f, .96f, -.34f, .34f, Vec3(.52f, .60f, .62f), 0);
        crate(p, f, -.10f, .10f, .98f, 1.08f, .345f, .355f, born % 2 ? Vec3(.66f, .46f, .48f) : Vec3(.42f, .54f, .66f), 0);
        k.solid(f, -.24f, .24f, 0, .96f, -.35f, .35f, Surface::ThinMetal);
        if (k.g.chance(.8f)) {
            blob(p, f.at(0, .84f, .04f), f.r * .10f, kUp * .07f, f.n * .20f, born % 2 ? Vec3(.66f, .46f, .48f) : Vec3(.42f, .54f, .66f), 5, 8);
            ball(p, f.at(0, .86f, -.22f), Vec3(.055f, .055f, .055f), kSkinTone * k.g.in(.6f, 1.1f), 5, 8);
        }
        ++born;
    }
    const Run w = d.run(Side::Hi, .5f, 1.5f);
    basin(k.w, w.f, w.mid(), true);
    const Face s = d.at(1.9f, .62f, Side::Back);
    chair(k.part(s), s, Seat::Club, c.tone);
    k.solid(s, -.40f, .40f, 0, .46f, -.42f, .38f);
    TowerSpot& a = k.spot(s, 0, .05f, FolkAct::Sit, TowerUse::Post, "midwife"); a.from = 0; a.to = 24;
    k.lamp(.5f * (b.u0 + b.u1), 2.6f, .5f * (b.v0 + b.v1), 120, 9);
    tubes(k.w, .5f * (b.u0 + b.u1), b.y1, .5f * (b.v0 + b.v1), 1.3f, true, 0);
    // Where the fathers stand.
    const int side = across(d.way) == 0 ? 2 : 0;
    const Face g = k.wall(hall, side);
    const float x = k.x(hall, side, .5f * (b.u0 + b.u1));
    k.act(g, x, .62f, TowerAct::Visit, "Look at the newborn through the glass", 1100, 1.4f);
    for (float o : { -1.3f, 1.2f }) { TowerSpot& p = k.spot(g, x + o, .55f, FolkAct::Gaze, TowerUse::Gaze, "father", true); p.from = 10; p.to = 20; }
    (void)r;
}
void delivery(const Den& d, const Care& c, int id) {
    Storey& k = d.k;
    const Face f = d.hang(Side::Hi, d.deep - 1.9f);
    Patient p; p.who = "mother to be"; p.screen = true; p.side = d.toward(f, Side::Back); p.id = id; p.visited = d.wide > 4.2f; p.blanket = c.blanket; p.empty = id & 1;
    sickBed(k, f, p);
    const Face o = f;
    NyPart& q = k.part(o);
    rod(q.of(K::Enamel), o.at(0, k.top - k.y, 1.5f), o.at(0, 2.2f, 1.5f), .025f, .025f, kWhitewash, 7);
    lathe(q.of(K::Enamel), o.at(0, 2.12f, 1.5f), { { .26f, 0 }, { .24f, .06f }, { .05f, .12f } }, kWhitewash, 12);
    ball(q.glow, o.at(0, 2.12f, 1.5f), Vec3(.20f, .02f, .20f), kDay, 3, 9);
    k.lamp(k.t.inPlan(o.at(0, 0, 1.5f)).x, 1.9f, k.t.inPlan(o.at(0, 0, 1.5f)).z, 70, 6, kDay);
    // A warm shelf for whoever arrives, a rubber ball, a clock to look at.
    const Run l = d.run(Side::Lo, d.deep - 1.6f, d.deep - .5f);
    buffet(k.w, shifted(l.f, 0, .56f), l.a, l.b, .90f, .54f, K::Enamel, c.blanket, kWhitewash, 2);
    crate(k.part(shifted(l.f, l.mid())).of(K::Linen), l.f, l.mid() - .34f, l.mid() + .34f, .90f, .95f, .10f, .50f, kLinen, 0);
    bar(k.part(shifted(l.f, l.mid())).glow, l.f, l.mid() - .30f, l.mid() + .30f, 1.70f, 1.74f, .20f, .40f, Vec3(.9f, .25f, .06f), 0);
    ball(k.part(l.f).of(K::Plaster), d.at(.55f, 2.05f, Side::Hi).at(0, .33f, 0), Vec3(.33f, .33f, .33f), kKid[(size_t)(id % 5)], 8, 14);
    clockOn(k.w, d.wall(Side::Lo), d.on(Side::Lo, 1.9f), 2.2f, .17f);
    basin(k.w, d.hang(Side::Hi, .55f), 0, true);
    TowerSpot& m = k.spot(l.f, l.mid(), 1.0f, FolkAct::Counter, TowerUse::Work, "midwife", true); m.from = 0; m.to = 24; m.table = .9f;
    tubes(k.w, d.u(.5f * d.wide, 1.6f), k.box(d.room).y1, d.v(.5f * d.wide, 1.6f), 1.2f, true, 50);
}
}

void maternityFloor(Storey& k, const Care& c, const Ring& r) {
    RoomLook l = c.ward;
    l.f.dress.dadoCol = Vec3(.60f, .46f, .42f); l.blind = Blind::Drapes; l.cloth = Vec3(.64f, .50f, .44f);
    const Ends e = endsOf(k, r, 0);
    const float D = depthOf(k, r, 0), util = 3.1f;
    const Den h(k, stretch(k, 0, e.a, e.b, 0, D - util - kPart, l, "Lying-in ward"), 2);
    closets(k, cells(k, 0, e.a, e.b, D - util, D, { { "Pantry", 1.1f, Pantry }, { "", 0, Way }, { "Linen", 1, Linen }, { "Bathroom", .8f, BathRoom }, { "Bathroom", .8f, BathRoom }, { "", 0, Way }, { "Drugs", 1, Drugs } }, c.room, c.hall, wardDoor(c, "")), c);
    BedLook b;
    b.who = "mother"; b.infants = true; b.pitch = 2.55f; b.open = .8f; b.full = .75f;
    bedBays(h, c, 0, k.bays(0, 6.7f, e.a, e.b), b);
    station(k, h.at(.5f * h.wide, h.deep - 6.45f, Side::Back), 4.2f, c, "Ask for a mother by name", "midwife", 90);
    lit(h, 80);
    const Ends g = endsOf(k, r, 2);
    const Track t = track(k, r, c, 2, g.a, g.b, 5.1f, 1.95f, 4.5f, c.clean, "Delivery",
                          { { "Sluice", .8f, Sluice }, { "", 0, Way }, { "Nursery", 3.0f, -1 }, { "", 0, Way }, { "Midwives", 1.0f, Sister } });
    int id = k.n * 100 + 70;
    for (const Den& d : t.sun) delivery(d, c, id++);
    Celled rest;
    for (size_t i = 0; i < t.inner.rooms.size(); ++i) {
        if (t.inner.kinds[i] == -1) nursery(k, t.inner.rooms[i], r, r.back, c);
        else { rest.rooms.push_back(t.inner.rooms[i]); rest.kinds.push_back(t.inner.kinds[i]); }
    }
    closets(k, rest, c);
    waitingRoom(k, corner(k, r, 2, true, c.soft, "Fathers", wardDoor(c, "FATHERS")).room, 0, c.tone);
    {   // classes for those who have it before them: mats in a ring
        const Den d = corner(k, r, 2, false, c.soft, "Classes", wardDoor(c, "CLASSES"));
        for (int i = 0; i < 6; ++i) {
            const float s = .5f * d.wide + (i % 3 - 1) * 2.0f, at_ = .5f * d.deep + (i / 3 ? 1.5f : -1.3f);
            const Face f = d.at(s, at_, i / 3 ? Side::Door : Side::Back);
            crate(k.part(f).of(K::Linen), f, -.32f, .32f, .01f, .05f, -.9f, .9f, i & 1 ? c.tone : lerp(c.tone, kLinen, .5f), kNoFoot);
            TowerSpot& p = k.spot(f, 0, .1f, FolkAct::Stretch, TowerUse::Meet, "mother to be"); p.from = 10; p.to = 15;
        }
        k.act(d.at(.5f * d.wide, .5f * d.deep, Side::Door), 0, 0, TowerAct::Exercise, "Breathe with the class", 20, 1.2f);
        k.spots(d.room, 2.4f, 70);
    }
    dayRoom(corner(k, r, 0, true, c.soft, "Day room", wardDoor(c, "DAY ROOM")), c, false);
    treatment(corner(k, r, 0, false, c.room, "Midwives' clinic", wardDoor(c, "CLINIC")), c, 0);
    treatment(sideRoom(k, r, 3, c.room, "Scans", wardDoor(c, "SCANS")), c, 0);
    const Den n = sideRoom(k, r, 1, c.clean, "Early babies", wardDoor(c, "EARLY BABIES"));
    for (int i = 0; i < 4; ++i) {                              // warm boxes with a light in them
        const Face f = n.hang(Side::Back, 1.6f + 2.3f * (float)i);
        NyPart& q = k.part(f);
        Mesh& m = q.of(K::Metal);
        bar(m, f, -.45f, .45f, .08f, .92f, .10f, .68f, kWhitewash, 0);
        for (float x : { -.44f, .42f }) for (float d : { .12f, .64f }) beam(m, f.at(x, .92f, d), f.at(x, 1.34f, d), .012f, kChrome);
        bar(m, f, -.45f, .45f, 1.34f, 1.40f, .10f, .68f, kWhitewash, 0);
        panel(q.glow, f, -.40f, .40f, .95f, 1.32f, .13f, Vec3(.50f, .30f, .12f));
        blob(q.of(K::Linen), f.at(0, .97f, .40f), f.r * .16f, kUp * .05f, f.n * .07f, kLinen, 5, 8);
        ball(q.of(K::Plaster), f.at(.19f, .98f, .40f), Vec3(.04f, .04f, .04f), kSkinTone, 4, 7);
        k.solid(f, -.45f, .45f, 0, 1.4f, .08f, .68f, Surface::Metal);
        vitals(k.w, f, .72f, .35f);
        if (i % 2 == 0) { TowerSpot& s = k.spot(f, 0, 1.05f, FolkAct::Counter, TowerUse::Work, "nurse", true); s.from = 0; s.to = 24; s.table = 1.0f; }
    }
    lit(n, 60);
}

// ----------------------------------------------------------------- private ---
void privateFloor(Storey& k, const Care& c, const Ring& r) {
    RoomLook l = c.soft;
    l.zone = TowerZone::Private; l.f.ground = Ground::Boards; l.f.grain = .16f; l.f.fa = kOak * 1.2f; l.f.fb = kOak * .95f;
    RoomLook lounge = c.soft;
    int id = k.n * 100;
    for (int wall : { 0, 2 }) {
        const Ends e = endsOf(k, r, wall);
        const float D = depthOf(k, r, wall), sun = 5.4f, wet = 2.5f;
        // A gallery between the corridor and the suites, with sofas and flowers.
        const Den h(k, stretch(k, wall, e.a, e.b, sun + wet + 2 * kPart, D, lounge, "Gallery"), across(wall));
        for (float t : { .12f, .5f, .88f }) h.door(t * h.wide, wardDoor(c, "SUITES", false, 1.5f));
        for (const Bay& q : k.bays(wall, 6.7f, e.a, e.b)) {
            const float inner_ = wall == 0 ? k.V0 + sun : k.V1 - sun;
            const Den d(k, k.roomOn(q, inner_, l, "Suite"), across(wall));
            // Through a little hall past the bathroom.
            const float v0 = wall == 0 ? k.V0 + sun + kPart : k.V1 - sun - kPart - wet, v1 = v0 + wet, cut = q.a + 1.75f;
            const Den in(k, k.room(q.a, cut, v0, v1, l, "Entry"), across(wall));
            in.door(.85f, wardDoor(c, "SUITE", k.g.chance(.3f)));
            k.opening(in.room, wall, q.a + .1f, cut - .1f, 2.6f, c.wood);
            const int bath = k.room(cut + kPart, std::min(q.b, cut + 2.6f), v0, v1, c.tiled, "Bathroom");
            k.door(bath, 3, v0 + .5f * wet, wardDoor(c, "", false, .9f));
            {
                const Den b(k, bath, 3);
                shower(k.w, b.hang(Side::Back, .75f), 0);
                k.act(b.hang(Side::Back, .75f), 0, .55f, TowerAct::Bath, "Take a shower", 11, .6f);
                toilet(k.w, b.hang(Side::Hi, 1.0f), 0);
                basin(k.w, b.hang(Side::Lo, 1.0f), 0, true);
                globe(k.w, b.u(1.2f, 1.2f), k.box(bath).y1, b.v(1.2f, 1.2f), .12f, 55, .12f);
            }
            const Face f = d.hang(Side::Hi, d.deep - 2.1f);
            Patient p; p.who = "private patient"; p.side = d.toward(f, Side::Back); p.id = id; p.visited = true; p.blanket = lerp(c.tone, kLinen, .4f); p.empty = k.g.chance(.25f); p.drip = k.g.chance(.3f);
            sickBed(k, f, p);
            monitorOn(k.w, d.wall(Side::Lo), d.on(Side::Lo, d.deep - 2.1f), 1.2f, .95f, .12f, 3 + (id & 1) * 2);
            const Face s = shifted(d.hang(Side::Lo, d.deep - 1.35f), 0, .48f);
            sofa(k.w, s, 1.9f, c.tone * .9f);
            k.spot(s, .4f, .1f, FolkAct::SitTalk, TowerUse::Wait, "visitor");
            lowTable(k, d.u(1.75f, d.deep - 1.35f), d.v(1.75f, d.deep - 1.35f), wall & 1 ? .5f : .28f, wall & 1 ? .28f : .5f, c.wood);
            shrub(k.w, d.at(d.wide - .4f, d.deep - .4f, Side::Door).o, 1.1f, .26f, kBrass, kLeafCol);
            const Run w = d.run(Side::Door, 2.3f, d.wide - .5f);
            bar(k.part(shifted(w.f, w.mid())).of(K::Wood), w.f, w.a, w.b, 0, 2.2f, 0, .55f, c.wood, kNoFoot);       // a wardrobe
            for (float x = w.a + .55f; x < w.b - .2f; x += .55f) bar(k.part(shifted(w.f, w.mid())).of(K::Wood), w.f, x - .006f, x + .006f, .05f, 2.15f, .55f, .556f, c.wood * .4f, 0);
            k.solid(w.f, w.a, w.b, 0, 2.2f, 0, .55f);
            k.spots(d.room, 2.2f, 70);
            k.lamp(in.u(.8f, 1.2f), 2.5f, in.v(.8f, 1.2f), 45, 5);
            ++id;
        }
        const float m = .5f * h.wide;
        for (float s : { .30f, .70f }) {
            const Face f = h.at(s * h.wide, .62f, Side::Back);
            sofa(k.w, f, 2.0f, lerp(c.tone, kLeather, .4f));
            k.spot(f, -.4f, .1f, FolkAct::SitPaper, TowerUse::Wait, "visitor");
            painting(k.w.h, h.wall(Side::Door), h.on(Side::Door, s * h.wide), 1.35f, 1.2f, .75f, s < .5f ? Picture::Hills : Picture::Strokes, kGold);
        }
        if (wall == 0) station(k, h.at(.27f * h.wide + 3.6f, 2.55f, Side::Back), 2.6f, c, "Ask to be announced", "private nurse", 100);
        (void)m;
        k.spots(h.room, 2.6f, 75);
    }
    dayRoom(corner(k, r, 0, true, l, "Winter garden", wardDoor(c, "GARDEN ROOM")), c, false);
    { const Den d = corner(k, r, 0, false, l, "Dining room", wardDoor(c, "DINING")); canteen(k, d.room, d.way, false); }
    { const Den d = corner(k, r, 2, true, c.soft, "Consultant", wardDoor(c, "CONSULTANT", true)); OfficeLook o; o.desk = Desk::Boss; o.rug = o.sofa = o.books = true; o.screen = false; o.what = "consultant"; o.from = 10; o.to = 16; privateOffice(k, d.room, 2, d.way, o); }
    { const Den d = corner(k, r, 2, false, c.room, "Diet kitchen", wardDoor(c, "KITCHEN")); kitchenette(k, d.room, d.way, c.tone); }
    treatment(sideRoom(k, r, 3, c.room, "Treatment", wardDoor(c, "TREATMENT")), c, 0);
    waitingRoom(k, sideRoom(k, r, 1, c.soft, "Visitors", wardDoor(c, "VISITORS")).room, 3, c.tone);
}

// ------------------------------------------------------------ physiotherapy ---
namespace {
void parallelBars(Storey& k, const Face& f, float len) {
    Mesh& m = k.part(f).of(K::Metal);
    const float a = .5f * len;
    crate(k.part(f).of(K::Moulded), f, -a, a, .01f, .04f, -.55f, .55f, kNavy * 2.5f, kNoFoot);
    for (float d : { -.36f, .36f }) {
        rod(m, f.at(-a, .92f, d), f.at(a, .92f, d), .024f, .024f, kOak * 1.6f, 8);
        for (int i = 0; i < 3; ++i) { const float x = lerpf(-a + .2f, a - .2f, .5f * (float)i); rod(m, f.at(x, .04f, d), f.at(x, .91f, d), .022f, .022f, kSteel, 7); }
        k.solid(f, -a, a, 0, .94f, d - .04f, d + .04f, Surface::Metal);
    }
}
void treadmill(Storey& k, const Face& f) {                      // looks where the runner looks
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Metal);
    crate(m, f, -.40f, .40f, 0, .16f, -.85f, .80f, kSlate, kNoFoot);
    crate(q.of(K::Moulded), f, -.26f, .26f, .16f, .17f, -.80f, .60f, kBlack, 0);
    for (float x : { -.36f, .36f }) { beam(m, f.at(x, .16f, .62f), f.at(x, 1.15f, .78f), .03f, kSteel); beam(m, f.at(x, .95f, .74f), f.at(x, .90f, .05f), .022f, kBlack); }
    crate(m, f, -.38f, .38f, 1.10f, 1.32f, .72f, .80f, kBlack, 0);
    monitorOn(k.w, turnedBack(shifted(f, 0, .72f)), 0, 1.12f, .30f, .02f, 2);
    k.solid(f, -.42f, .42f, 0, .16f, -.85f, .80f, Surface::Metal);
    k.solid(f, -.42f, .42f, .16f, 1.3f, .66f, .84f, Surface::Metal);
}
void bicycle(Storey& k, const Face& f, const Vec3& col) {
    NyPart& q = k.part(f);
    Mesh& m = q.of(K::Metal);
    for (float d : { -.45f, .50f }) crate(m, f, -.26f, .26f, 0, .06f, d - .04f, d + .04f, kSlate, kNoFoot);
    beam(m, f.at(0, .06f, -.45f), f.at(0, .30f, 0), .035f, col); beam(m, f.at(0, .06f, .50f), f.at(0, .30f, 0), .035f, col);
    rod(m, f.at(0, .28f, -.12f), f.at(0, .92f, -.26f), .03f, .025f, col, 8);
    rod(m, f.at(0, .28f, .20f), f.at(0, 1.12f, .36f), .03f, .025f, col, 8);
    blob(q.of(K::Moulded), f.at(0, .95f, -.26f), f.r * .11f, kUp * .045f, f.n * .15f, kBlack, 5, 9);
    beam(m, f.at(-.24f, 1.14f, .30f), f.at(.24f, 1.14f, .30f), .018f, kBlack);
    annulus(m, f.at(0, .38f, .42f), f.r, .10f, .24f, .03f, kSteel, 14);
    for (float s : { -1.0f, 1.0f }) { beam(m, f.at(s * .08f, .30f, .08f), f.at(s * .08f, .30f + s * .13f, .08f + s * .06f), .014f, kChrome); crate(m, f, s * .13f - .05f, s * .13f + .05f, .29f + s * .13f, .31f + s * .13f, .09f + s * .06f, .19f + s * .06f, kBlack, 0); }
    k.solid(f, -.26f, .26f, 0, 1.0f, -.48f, .54f, Surface::Metal);
}
// Up three steps and down the other side: the first stairs after the operation.
void walkingSteps(Storey& k, const Face& f, const Vec3& wood) {
    Mesh &o = k.part(f).of(K::Wood), &m = k.part(f).of(K::Metal);
    for (int i = 0; i < 3; ++i) {
        const float a = 1.05f - .30f * (float)i, y = .16f * (float)(i + 1);
        crate(o, f, -a, a, .16f * (float)i, y, -.40f, .40f, wood * (1 + .06f * (float)i), kNoFoot);
        k.solid(f, -a, a, .16f * (float)i, y, -.40f, .40f);
    }
    for (float d : { -.44f, .44f }) {
        for (float x : { -1.0f, -.4f, .4f, 1.0f }) rod(m, f.at(x, 0, d), f.at(x, std::fabs(x) < .5f ? 1.36f : .95f, d), .018f, .018f, kSteel, 6);
        beam(m, f.at(-1.0f, .95f, d), f.at(-.4f, 1.36f, d), .022f, wood); beam(m, f.at(-.4f, 1.36f, d), f.at(.4f, 1.36f, d), .022f, wood); beam(m, f.at(.4f, 1.36f, d), f.at(1.0f, .95f, d), .022f, wood);
        k.solid(f, -1.05f, 1.05f, .5f, 1.38f, d - .03f, d + .03f, Surface::Metal);
    }
}
void warmPool(const Den& d, const Care& c) {
    Storey& k = d.k;
    const float hs = std::min(2.6f, .5f * d.wide - 1.3f), hd = std::min(1.7f, .5f * d.deep - 1.6f);
    const Face f = d.at(.5f * d.wide + .3f, .58f * d.deep, Side::Door);
    NyPart& q = k.part(f);
    Mesh &s = q.of(K::Stone), &m = q.of(K::Metal);
    const float y = .92f, t = .22f;
    crate(s, f, -hs, hs, 0, y, hd - t, hd, c.tone, kNoFoot); crate(s, f, -hs, hs, 0, y, -hd, -hd + t, c.tone, kNoFoot);
    crate(s, f, -hs, -hs + t, 0, y, -hd + t, hd - t, c.tone, kNoFoot); crate(s, f, hs - t, hs, 0, y, -hd + t, hd - t, c.tone, kNoFoot);
    facing(m, kUp, f.at(-hs + t, y - .12f, -hd + t), f.at(hs - t, y - .12f, -hd + t), f.at(hs - t, y - .12f, hd - t), f.at(-hs + t, y - .12f, hd - t), Vec3(.10f, .34f, .38f));
    for (int i = 0; i < 5; ++i) ball(q.glow, f.at(lerpf(-hs + .6f, hs - .6f, .25f * (float)i), y - .13f, hd - t - .05f), Vec3(.09f, .02f, .09f), Vec3(.35f, .8f, .8f), 3, 7);
    k.solid(f, -hs, hs, 0, y, -hd, hd, Surface::Stone);
    for (int i = 0; i < 3; ++i) { const float z = hd + .30f * (float)(3 - i); crate(s, f, -.5f, .5f, 0, .23f * (float)(i + 1), hd, z, kTileWhite * .9f, kNoFoot); }
    k.solid(f, -.5f, .5f, 0, .69f, hd, hd + .9f);
    for (float x : { -.54f, .54f }) { rod(m, f.at(x, 0, hd + .85f), f.at(x, 1.0f, hd + .85f), .02f, .02f, kChrome, 7); beam(m, f.at(x, 1.0f, hd + .85f), f.at(x, 1.6f, hd - .1f), .02f, kChrome); beam(m, f.at(x, 1.6f, hd - .1f), f.at(x, .9f, hd - .15f), .02f, kChrome); }
    // A sling on an arm, for those who cannot climb.
    rod(m, f.at(hs + .35f, 0, 0), f.at(hs + .35f, 2.2f, 0), .06f, .05f, kWhitewash, 10);
    beam(m, f.at(hs + .35f, 2.2f, 0), f.at(hs - 1.1f, 2.2f, 0), .04f, kWhitewash);
    for (float e : { -.25f, .25f }) beam(m, f.at(hs - 1.1f, 2.2f, 0), f.at(hs - 1.1f + e, 1.45f, 0), .008f, kBlack);
    block(q.of(K::Moulded), f.at(hs - 1.1f, 1.36f, 0), f.r * .25f, kUp * .03f, f.n * .22f, kNavy * 2.5f);
    k.solid(f, hs + .28f, hs + .42f, 0, 2.2f, -.07f, .07f, Surface::Metal);
    k.act(f, 1.0f, hd + .55f, TowerAct::Bath, "Get into the warm pool", 10, .9f);
    TowerSpot& p = k.spot(f, -1.2f, hd + .5f, FolkAct::OnHips, TowerUse::Work, "physiotherapist", true); p.from = 8.5f; p.to = 17;
    lit(d, 80);
}
void limbShop(const Den& d, const Care& c) {                    // where legs are made
    Storey& k = d.k;
    const Run b = d.run(Side::Back, .4f, d.wide - .4f);
    buffet(k.w, shifted(b.f, 0, .75f), b.a, b.b, .90f, .72f, K::Wood, c.wood, kOak, 5);
    NyPart& q = k.part(shifted(b.f, b.mid()));
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    bar(m, b.f, b.b - .5f, b.b - .3f, .90f, 1.10f, .52f, .80f, kIron * 3, 0);            // a vice
    const Run h = d.run(d.shut(), d.past(d.shut(), 1.0f), d.deep - 1.2f);
    beam(q.of(K::Wood), h.f.at(h.a, 2.05f, .14f), h.f.at(h.b, 2.05f, .14f), .03f, kOak);
    Mesh &hm = k.part(shifted(h.f, h.mid())).of(K::Metal), &hp = k.part(shifted(h.f, h.mid())).of(K::Plaster);
    for (int i = 0; i < 12; ++i) {
        const float x = lerpf(h.a + .2f, h.b - .2f, (float)i / 11.0f), up = i % 3 == 1 ? 1.35f : 1.05f;
        const Vec3 skin = kSkinTone * (i & 1 ? 1.1f : .7f);
        rod(hp, h.f.at(x, 2.0f, .16f), h.f.at(x, 2.0f - .5f * (up - .55f), .16f), .085f, .06f, skin, 9);
        rod(hm, h.f.at(x, 2.0f - .5f * (up - .55f), .16f), h.f.at(x, up - .05f, .16f), .018f, .018f, kChrome, 7);
        blob(hp, h.f.at(x, up - .08f, .22f), h.f.r * .045f, kUp * .045f, h.f.n * .13f, skin, 5, 8);
    }
    for (int i = 0; i < 3; ++i) { const float x = lerpf(b.a + .5f, b.b - 1.2f, .5f * (float)i); rod(p, b.f.at(x, .98f, .22f), b.f.at(x + .45f, .98f, .30f), .07f, .055f, kPaper, 9); }
    TowerSpot& s = k.spot(b.f, b.mid(), 1.15f, FolkAct::Counter, TowerUse::Work, "limb maker", true); s.from = 8; s.to = 16.5f; s.table = .9f;
    k.act(h.f, h.mid(), .85f, TowerAct::Read, "Read the label on the smallest leg", 760, 1.0f);
    // Two benches in the middle with somebody's leg in a clamp on each.
    for (int i = 0; i < 2; ++i) {
        const Face q2 = d.at(.5f * d.wide, (i ? .62f : .34f) * d.deep, Side::Door);
        crate(k.part(q2).of(K::Wood), q2, -1.3f, 1.3f, .80f, .88f, -.45f, .45f, kOak, 0);
        for (float x : { -1.1f, 1.1f }) crate(k.part(q2).of(K::Wood), q2, x - .06f, x + .06f, 0, .80f, -.38f, .38f, c.wood * .7f, kNoFoot);
        rod(k.part(q2).of(K::Plaster), q2.at(-.5f, .98f, 0), q2.at(.1f, .98f, .05f), .085f, .06f, kSkinTone, 9); crate(k.part(q2).of(K::Ironwork), q2, -.62f, -.46f, .88f, 1.10f, -.12f, .12f, kIron * 3, 0);
        k.solid(q2, -1.3f, 1.3f, 0, .9f, -.45f, .45f);
        TowerSpot& w = k.spot(q2, .2f, .80f, FolkAct::Counter, TowerUse::Work, "limb maker", true); w.from = 8; w.to = 16.5f; w.table = .88f;
    }
    lit(d, 80);
}
}

void physioFloor(Storey& k, const Care& c, const Ring& r) {
    RoomLook g = c.ward;
    g.f.ground = Ground::Boards; g.f.grain = .14f; g.f.fa = kOak * 1.5f; g.f.fb = kOak * 1.25f; g.f.dress.dado = 0; g.blind = Blind::None;
    const Ends e = endsOf(k, r, 0);
    const Den h(k, stretch(k, 0, e.a, e.b, 0, depthOf(k, r, 0), g, "Gymnasium"), 2);
    for (float t : { .10f, .88f }) h.door(t * h.wide, wardDoor(c, "GYMNASIUM", false, 1.5f));
    for (int i = 0; i < 2; ++i) {
        const Face f = h.at(.30f * h.wide, 4.2f + 2.3f * (float)i, Side::Door);
        parallelBars(k, f, 5.0f);
        TowerSpot& s = k.spot(f, .8f, 0, FolkAct::OnHips, TowerUse::Meet, "patient on new legs"); s.from = 9; s.to = 16;
        s.yaw = std::atan2(f.r.x, f.r.z);
        TowerSpot& n = k.spot(f, 1.4f, .85f, FolkAct::Stand, TowerUse::Work, "physiotherapist", true); n.from = 8.5f; n.to = 17;
        if (!i) k.act(sideways(f, -2.6f, 0, -1), 0, .25f, TowerAct::Exercise, "Walk the bars without touching them", 21, .8f);
    }
    for (int i = 0; i < 4; ++i) {
        const Face f = h.at((.10f + .085f * (float)i) * h.wide + .6f, h.deep - 1.35f, Side::Back);
        if (i < 2) treadmill(k, f); else bicycle(k, f, i & 1 ? kRed : kNavy * 2.5f);
        if (i == 0) k.act(turnedBack(f), 0, 1.15f, TowerAct::Exercise, "Run on the belt", 22, .7f);
        if (i == 2) k.act(sideways(f, .26f, 0, 1), 0, .5f, TowerAct::Exercise, "Ride nowhere for ten minutes", 23, .7f);
        if (i == 1) { TowerSpot& s = k.spot(f, 0, -.1f, FolkAct::Stand, TowerUse::Meet, "patient"); s.from = 9; s.to = 17; }
    }
    walkingSteps(k, h.at(.62f * h.wide, 4.2f, Side::Door), c.wood);
    const Run w = h.run(Side::Hi, 1.2f, h.deep - 1.0f);
    wallBars(k.w, w.f, w.a, w.b);
    { TowerSpot& s = k.spot(w.f, w.mid(), .62f, FolkAct::Stretch, TowerUse::Meet, "patient", true); s.from = 9; s.to = 16; }
    // Mats, and balls of every size on a rack.
    for (int i = 0; i < 4; ++i) {
        const Face f = h.at(.58f * h.wide + 2.2f * (float)(i % 2), h.deep - 2.0f - 2.4f * (float)(i / 2), Side::Door);
        crate(k.part(f).of(K::Moulded), f, -.7f, .7f, .01f, .08f, -1.0f, 1.0f, i % 3 ? kNavy * 2.5f : c.tone, kNoFoot);
        if (i % 3 == 0) { TowerSpot& s = k.spot(f, 0, .3f, i ? FolkAct::Kneel : FolkAct::Stretch, TowerUse::Meet, "patient"); s.from = 10; s.to = 16; }
    }
    k.act(h.at(.58f * h.wide + 1.1f, h.deep - 3.2f, Side::Door), 0, 0, TowerAct::Exercise, "Do what the wall chart shows", 24, .9f);
    const Run d0 = h.run(Side::Door, .22f * h.wide, .22f * h.wide + 2.6f);
    for (int i = 0; i < 5; ++i) { const float x = lerpf(d0.a, d0.b, ((float)i + .5f) / 5.0f), y = .16f + .06f * (float)(i % 3); ball(k.part(shifted(d0.f, x)).of(K::Plaster), d0.f.at(x, .55f + y, .30f), Vec3(y, y, y), kKid[i], 7, 12); ball(k.part(shifted(d0.f, x)).of(K::Plaster), d0.f.at(x, 1.25f + .8f * y, .28f), Vec3(.8f * y, .8f * y, .8f * y), kKid[(i + 2) % 5], 7, 12); }
    for (float y : { .52f, 1.22f }) for (float z : { .14f, .44f }) beam(k.part(shifted(d0.f, d0.mid())).of(K::Brushed), d0.f.at(d0.a, y, z), d0.f.at(d0.b, y, z), .018f, kSteel);
    for (float x : { d0.a, d0.b }) for (float z : { .14f, .44f }) beam(k.part(shifted(d0.f, d0.mid())).of(K::Brushed), d0.f.at(x, 0, z), d0.f.at(x, 1.5f, z), .02f, kSteel);
    k.solid(d0.f, d0.a, d0.b, 0, 1.5f, 0, .5f, Surface::ThinMetal);
    const Run mir = h.run(Side::Door, .50f * h.wide, .50f * h.wide + 4.2f);
    mirrorOn(k.w, mir.f, mir.a, mir.b, .3f, 2.2f, c.wood);
    clockOn(k.w, h.wall(Side::Door), h.on(Side::Door, .44f * h.wide), 2.3f, .24f);
    lit(h, 90);
    warmPool(corner(k, r, 0, true, c.tiled, "Warm pool", wardDoor(c, "WARM POOL")), c);
    limbShop(corner(k, r, 0, false, c.room, "Limb workshop", wardDoor(c, "WORKSHOP")), c);
    const Ends q = endsOf(k, r, 2);
    const Track t = track(k, r, c, 2, q.a, q.b, 5.0f, 2.4f, 4.5f, c.room, "Treatment",
                          { { "Linen", 1, Linen }, { "Changing", 1.3f, -1 }, { "", 0, Way }, { "Office", 1.2f, Sister }, { "Notes", 1, Notes }, { "", 0, Way }, { "Changing", 1.3f, -1 } });
    int i = 0;
    for (const Den& d : t.sun) {                               // couches under heat lamps, one after the other; every third a doctor
        if (i++ % 3 == 2) { treatment(d, c, 0); continue; }
        for (int s = 0; s < 2; ++s) {
            const Face f = s ? d.hang(Side::Hi, d.deep - 1.4f) : d.at(.05f, d.deep - 1.4f, Side::Hi);
            couch(k, f, s ? c.tone : c.blanket);
            NyPart& p = k.part(f);
            lathe(p.of(K::Brushed), f.at(-.4f, 1.62f, .40f), { { .20f, 0 }, { .16f, .12f }, { .05f, .20f } }, kSteel, 11);
            ball(p.glow, f.at(-.4f, 1.62f, .40f), Vec3(.14f, .02f, .14f), Vec3(1.0f, .22f, .06f), 3, 9);
            beam(p.of(K::Brushed), f.at(-.4f, 1.82f, .40f), f.at(-.4f, 1.95f, .02f), .015f, kSteel);
            if (s) { k.act(f, 0, 1.0f, TowerAct::Treat, "Lie down under the heat lamp", 6, .8f); TowerSpot& w2 = k.spot(f, -.7f, 1.0f, FolkAct::Counter, TowerUse::Work, "masseur", true); w2.from = 9; w2.to = 17; w2.table = .78f; }
        }
        basin(k.w, d.hang(Side::Hi, .7f), 0, true);
        lit(d, 60);
    }
    Celled rest;
    for (size_t n = 0; n < t.inner.rooms.size(); ++n) {
        if (t.inner.kinds[n] == -1) lockerRoom(k, t.inner.rooms[n].room, t.inner.rooms[n].way, c.blanket);
        else { rest.rooms.push_back(t.inner.rooms[n]); rest.kinds.push_back(t.inner.kinds[n]); }
    }
    closets(k, rest, c);
    waitingRoom(k, corner(k, r, 2, true, c.soft, "Waiting room", wardDoor(c, "WAITING")).room, 0, c.tone, "Give your name");
    { // A kitchen to practise in: can you reach the cup, can you lift the pan
        const Den d = corner(k, r, 2, false, c.soft, "Practice flat", wardDoor(c, "PRACTICE FLAT"));
        kitchenette(k, d.room, d.way, c.tone);
        const Face f = d.hang(Side::Hi, 2.2f);
        bed(k.w, f, Bed::Hotel, c.blanket);
    }
    treatment(sideRoom(k, r, 3, c.room, "Assessment", wardDoor(c, "ASSESSMENT")), c, 0);
    treatment(sideRoom(k, r, 1, c.room, "Plaster room", wardDoor(c, "PLASTER")), c, 2);
}

} } } // namespace pm::nytower::wing
