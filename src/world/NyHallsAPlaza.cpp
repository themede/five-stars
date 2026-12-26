// Inside Thorne Plaza: the glass lobby under a ceiling of light, with travertine
// lift walls and a mobile turning over the desk; an exhibition room in the foot of
// the green marble spine; and the Birch Room, the restaurant under the folded roof.
#include "NyHallsA.h"
#include "NyHallsAKit.h"
#include <algorithm>

namespace pm { namespace nya {
using namespace nymesh;
namespace {
const Vec3 kUp(0, 1, 0), kTrav(.60f, .54f, .43f), kTravDark(.47f, .41f, .32f), kFrame(.13f, .092f, .056f), kChalk(.72f, .71f, .68f), kLeather(.045f, .042f, .040f), kSignal(.62f, .055f, .025f);
const float kDeck = .45f, kMid = 30.25f;
const Box3 kLobby{ 12.35f, 48.15f, kDeck, 8.35f, 44.55f, 56.0f };
const Box3 kPass{ 28.25f, 32.25f, kDeck, 3.75f, 56.0f, 66.4f };
const Box3 kShow{ 16.4f, 44.1f, kDeck, 5.85f, 66.4f, 76.5f };
const Box3 kBirch{ 5.15f, 55.35f, 0, 5.2f, 82.15f, 99.85f };

// A picture by its left edge.
void hang(Inside& h, const Face& f, float x, float y, float w, float high, Picture kind, const Vec3& frame) { painting(h, f, x + .5f * w, y, w, high, kind, frame); }

// ------------------------------------------------------------------- lobby ---
// A low steel-legged couch, buttoned, wide enough for two; the owner of the
// building would not have anything else.
void daybed(Inside& h, const Face& f, float wide, const Vec3& hide) {
    NyPart& q = h.thing(f.o);
    SimpleMeshData &m = q.of(NySkin::Metal), &p = q.of(NySkin::Plaster);
    const int n = std::max(1, (int)std::lround(wide / .45f));
    for (int i = 0; i < n; ++i) for (int k = 0; k < 2; ++k) {
        const float x0 = -.5f * wide + wide * (float)i / (float)n, x1 = x0 + wide / (float)n, d0 = -.40f + .40f * (float)k;
        crate(p, f, x0 + .008f, x1 - .008f, .30f, .43f, d0 + .008f, d0 + .392f, hide * ((i + k) & 1 ? 1.0f : 1.25f), 0);
    }
    for (float e : { -1.0f, 1.0f }) {                              // crossed flat bars at each end
        const float x = e * (.5f * wide - .14f);
        beam(m, f.at(x, 0, -.38f), f.at(x, .29f, .36f), .022f, kSteel); beam(m, f.at(x, 0, .38f), f.at(x, .29f, -.36f), .022f, kSteel);
    }
    for (float d : { -.36f, .36f }) beam(m, f.at(-.5f * wide, .29f, d), f.at(.5f * wide, .29f, d), .018f, kSteel);
    solidOn(h.s, f, -.5f * wide, .5f * wide, 0, .43f, -.4f, .4f, Surface::Wood);
}

// Wires and leaves in balance: each arm carries a leaf at one end and the rest of
// the thing at the other.
void mobile(Inside& h, Vec3 c, float arm, int arms) {
    SimpleMeshData& m = h.forms.at(c).of(NySkin::Metal);
    float turn = .6f;
    rod(m, c, c - kUp * .9f, .012f, .012f, kBlack, 5);
    c -= kUp * .9f;
    for (int i = 0; i < arms; ++i) {
        const Vec3 d(std::sin(turn), 0, std::cos(turn)), side = cross(kUp, d), a = c + d * arm - kUp * (.10f * arm), b = c - d * (.62f * arm) - kUp * .05f;
        beam(m, c + kUp * .03f, a, .012f, kBlack); beam(m, c + kUp * .03f, b, .012f, kBlack);
        const Vec3 col = i % 3 == 0 ? kSignal : i % 3 == 1 ? kLeather * 1.4f : Vec3(.70f, .46f, .06f);
        const float s = .30f * arm + .15f;
        Vec3 rim[9];
        for (int k = 0; k < 9; ++k) { const float t = TWO_PI * (float)k / 9.0f; rim[k] = a + d * (s * (std::cos(t) + (k == 0 ? .55f : 0))) + side * (s * .62f * std::sin(t)) - kUp * (.10f * s * std::cos(t)); }
        for (int k = 0; k < 9; ++k) { tri(m, kUp, a, rim[k], rim[(k + 1) % 9], col); tri(m, -kUp, a - kUp * .015f, rim[k] - kUp * .015f, rim[(k + 1) % 9] - kUp * .015f, col * .8f); }
        beam(m, b, b - kUp * .42f, .008f, kBlack);
        c = b - kUp * .42f;
        arm *= .80f;
        turn += 2.1f;
    }
    rod(m, c - kUp * .01f, c + kUp * .01f, .22f, .22f, kSignal, 14);
}

// The block itself in brass and walnut, on a table under a glass lid.
void siteModel(Inside& h, float u, float v) {
    const Face f = h.stand(u, kDeck + .03f, v, kToFront);
    NyPart& q = h.thing(f.o);
    SimpleMeshData &w = q.of(NySkin::Wood), &m = q.of(NySkin::Metal), &p = q.of(NySkin::Plaster);
    crate(w, f, -1.5f, 1.5f, .72f, .84f, -.75f, .75f, kWalnut * 1.4f, 0);
    for (float x : { -1.35f, 1.35f }) for (float d : { -.6f, .6f }) crate(m, f, x - .03f, x + .03f, 0, .72f, d - .03f, d + .03f, kFrame);
    crate(p, f, -1.4f, 1.4f, .84f, .86f, -.65f, .65f, kChalk * .8f);
    crate(m, f, -.95f, -.20f, .94f, 1.62f, -.14f, .16f, kBronze * 1.6f);                        // the slab on its stilts
    for (int i = 0; i < 6; ++i) for (float d : { -.12f, .13f }) crate(m, f, -.94f + .145f * (float)i, -.925f + .145f * (float)i, .86f, .94f, d, d + .015f, kFrame);
    for (int i = 0; i < 12; ++i) bar(m, f, -.95f, -.20f, .97f + .055f * (float)i, .985f + .055f * (float)i, .16f, .166f, kFrame, 0);
    crate(p, f, -.80f, -.35f, .86f, 1.66f, -.27f, -.14f, Vec3(.17f, .23f, .20f));
    for (int i = 0; i < 9; ++i) { const float x = .15f + .42f * (float)(i % 3), d = -.62f + .43f * (float)(i / 3), t = .12f + .38f * h.s.rnd(); crate(w, f, x, x + .34f, .86f, .86f + t, d, d + .34f, kOak * (.8f + .4f * h.s.rnd())); }
    for (int i = 0; i < 8; ++i) lathe(p, f.at(-1.2f + .16f * (float)i, .86f, .36f + .12f * (float)(i % 2)), { { .045f, .03f }, { .05f, .07f }, { 0, .13f } }, Vec3(.14f, .22f, .08f), 6);
    for (float x : { -1.4f, 1.4f }) for (float d : { -.65f, .65f }) beam(m, f.at(x, .86f, d), f.at(x, 1.80f, d), .012f, kSteel);
    for (float d : { -.65f, .65f }) beam(m, f.at(-1.4f, 1.80f, d), f.at(1.4f, 1.80f, d), .012f, kSteel);
    for (float x : { -1.4f, 1.4f }) beam(m, f.at(x, 1.80f, -.65f), f.at(x, 1.80f, .65f), .012f, kSteel);
    solidOn(h.s, f, -1.5f, 1.5f, 0, .9f, -.75f, .75f, Surface::Wood);
    h.place(NyUse::Look, u, kDeck, v - 1.3f, kToBack, "Model of the plaza");
}

void lobby(Inside& h) {
    const Box3 &b = kLobby, &p = kPass;
    NyPart& q = h.form(kMid, 50);
    SimpleMeshData &m = q.of(NySkin::Metal), &stone = q.of(NySkin::Stone);
    // Glass on three sides: its bronze, seen from within, on the outside's spacing.
    for (int w : { 0, 1, 3 }) {
        const Face f = inner(h.p, b, w);
        const int n = w ? 7 : 12;
        const float whole = w ? 21.6f : 36.1f;
        for (int i = 0; i <= n; ++i) {
            const float s = whole * (float)i / (float)n;           // measured as the outer face does
            const float x = w == 0 ? s - .15f : w == 1 ? along(b, 1, 44.4f + s) : along(b, 3, 66.0f - s);
            if (x < -.2f || x > f.len + .2f) continue;
            const float a = clampf(x - .06f, 0, f.len - .12f);
            bar(m, f, a, a + .12f, w == 0 && (i == 5 || i == 7) ? 3.7f : kDeck, b.y1, 0, .12f, kFrame, kNoTop);
        }
        if (w) { bar(m, f, 0, f.len, kDeck, kDeck + .18f, 0, .10f, kFrame); bar(m, f, 0, f.len, 3.6f, 3.7f, 0, .08f, kFrame, kNoEnds); }
        else for (const Pt& g : { Pt{ 0, 14.65f }, Pt{ 16.55f, 19.25f }, Pt{ 21.15f, f.len } }) bar(m, f, g.d, g.y, kDeck, kDeck + .18f, 0, .10f, kFrame);
        if (!w) bar(m, f, 0, f.len, 3.7f, 4.1f, 0, .10f, kFrame, kNoEnds);
    }
    const Face l = inner(h.p, b, 3), fr = inner(h.p, b, 0);        // where the outside shows stone, stone within
    { const float a = along(b, 3, 53.66f), z = along(b, 3, 47.49f); panel(stone, l, std::min(a, z), std::max(a, z), kDeck, b.y1, .02f, kTrav); }
    for (float x : { 6.02f, 27.08f }) panel(stone, fr, x - .09f, x + 2.86f, kDeck, b.y1, .02f, kTrav);
    // Travertine across the back, coursed, with bronze-framed lifts either side of
    // the way through.
    const Face e = inner(h.p, b, 2);
    const float c = kMid - b.u0;
    std::vector<Gap> gaps{ { c - 2, c + 2, kDeck, p.y1 } };
    lifts(h, e, c - 11.3f, 2.9f, 3, -1, kDeck, LiftArt::Bronze);
    lifts(h, e, c + 4.0f, 2.9f, 3, -1, kDeck, LiftArt::Bronze);
    for (int k = 0; k < 3; ++k) for (float s : { c - 11.3f, c + 4.0f }) gaps.push_back({ s + 2.9f * (float)k, s + 2.9f * (float)k + 1.5f, kDeck, kDeck + 2.45f });
    std::sort(gaps.begin(), gaps.end(), [](const Gap& a, const Gap& z) { return a.x0 < z.x0; });
    holed(stone, e, 0, e.len, kDeck, 4.35f, gaps, 0, kTrav);
    for (int i = 0; i < 12; ++i) for (int k = 0; k < 2; ++k) panel(stone, e, e.len * (float)i / 12.0f, e.len * (float)(i + 1) / 12.0f, 4.35f + 2.0f * (float)k, 6.35f + 2.0f * (float)k, 0, kTrav * ((i * 5 + k * 3) % 4 == 0 ? .90f : (i + k) & 1 ? .96f : 1.0f));
    SimpleMeshData& joint = h.thing(kMid, 55).of(NySkin::Stone);
    for (float y : { 4.35f, 6.35f }) panel(joint, e, 0, e.len, y - .012f, y + .012f, .008f, kTravDark);
    for (int i = 1; i < 12; ++i) panel(joint, e, e.len * (float)i / 12.0f - .010f, e.len * (float)i / 12.0f + .010f, 4.35f, b.y1, .008f, kTravDark);
    casing(m, e, gaps[3], .12f, .10f, kBronze * 1.8f);
    print(m, e, c - .5f * textWidth("EXHIBITION", .30f), 4.0f, .26f, "EXHIBITION", .03f, kFrame);
    for (float s : { c - 11.3f, c + 4.0f }) print(m, e, s, 3.45f, .20f, s < c ? "FLOORS 2 TO 20" : "FLOORS 21 TO 40", .03f, kFrame);
    hang(h, e, .6f, 1.5f, 5.0f, 4.6f, Picture::Bars, kFrame);
    hang(h, e, e.len - 5.6f, 1.5f, 5.0f, 4.6f, Picture::Fields, kFrame);
    // The ceiling is one grid of light, white squares in a black web.
    flat(h, q.of(NySkin::Plaster), b.u0, b.u1, b.v0, b.v1, b.y1, false, kFrame * 1.4f);
    NyPart& up = h.form(kMid, 50.2f);
    for (int i = 0; i < 24; ++i) for (int k = 0; k < 7; ++k) {
        const float u = b.u0 + (b.u1 - b.u0) * ((float)i + .5f) / 24.0f, v = b.v0 + (b.v1 - b.v0) * ((float)k + .5f) / 7.0f;
        facing(up.glow, -kUp, h.at(u - .62f, b.y1 - .03f, v - .68f), h.at(u + .62f, b.y1 - .03f, v - .68f), h.at(u + .62f, b.y1 - .03f, v + .68f), h.at(u - .62f, b.y1 - .03f, v + .68f), Vec3(.60f, .57f, .50f) * ((i + k) % 5 == 0 ? .85f : 1.0f));
    }
    tiles(h, stone, b, kDeck + .03f, 1.5f, {}, [](int i, int k, int, int) { return Vec3(.40f, .36f, .33f) * ((i * 5 + k * 3) % 4 == 0 ? .90f : (i + k) & 1 ? 1.0f : .95f); });
    // Desk, couches, the mobile, the model.
    const Face d = h.stand(20.6f, kDeck, 52.3f, kToFront);
    counter(h, d, -2.8f, 2.8f, 1.08f, .7f, NySkin::Stone, kTravDark, kLeather * 1.5f, 0);
    bar(h.thing(d.o).of(NySkin::Bronze), d, -2.8f, 2.8f, .86f, .92f, 0, .02f, kBronze * 2, 0);
    { const Face k{ d.at(-1.6f, 1.08f, -.3f), d.r, d.n, 0 }; NyPart& t = h.thing(d.o); lathe(t.of(NySkin::Plaster), k.o, { { .10f, 0 }, { .16f, .18f }, { .07f, .34f }, { .09f, .40f } }, kChalk, 12); for (int i = 0; i < 9; ++i) { const float a = TWO_PI * (float)i / 9.0f; beam(t.of(NySkin::Plaster), k.at(0, .36f, 0), k.at(.26f * std::cos(a), .80f + .12f * (float)(i % 3), .26f * std::sin(a)), .010f, Vec3(.14f, .22f, .08f)); lathe(t.of(NySkin::Plaster), k.at(.26f * std::cos(a), .80f + .12f * (float)(i % 3), .26f * std::sin(a)), { { .05f, 0 }, { .06f, .04f }, { 0, .07f } }, i % 2 ? kSignal : kChalk, 6); } }
    h.place(NyUse::Look, 20.6f, kDeck, 51.0f, kToBack, "Building desk");
    for (float u : { 37.6f, 41.4f }) for (float v : { 47.6f, 51.0f }) daybed(h, h.stand(u, kDeck + .03f, v, v < 49 ? kToBack : kToFront), 1.8f, kLeather);
    { const Vec3 o = h.at(39.5f, kDeck + .03f, 49.3f); NyPart& t = h.thing(o); const Face g = h.stand(39.5f, kDeck + .03f, 49.3f, kToFront); crate(t.of(NySkin::Stone), g, -.9f, .9f, .36f, .40f, -.45f, .45f, kTrav, 0); for (float x : { -.8f, .8f }) crate(t.of(NySkin::Metal), g, x - .02f, x + .02f, 0, .36f, -.40f, .40f, kSteel); solidOn(h.s, g, -.9f, .9f, 0, .4f, -.45f, .45f); for (int i = 0; i < 3; ++i) crate(t.of(NySkin::Plaster), g, -.6f + .42f * (float)i, -.3f + .42f * (float)i, .40f, .42f, -.18f, .20f, i == 0 ? kSignal : i == 1 ? kChalk : Vec3(.08f, .16f, .30f)); }
    h.place(NyUse::Seat, 37.6f, kDeck, 48.3f, kToBack, "Lobby couch");
    mobile(h, h.at(23.0f, b.y1 - .02f, 49.2f), 2.3f, 6);
    siteModel(h, 45.0f, 52.6f);
    for (float u : { 13.7f, 46.8f }) palm(h, u, kDeck + .03f, 46.0f, 2.6f, kTravDark);
    for (int i = 0; i < 6; ++i) h.lamp(h.at(15.4f + 5.94f * (float)i, b.y1 - .5f, 50.0f), 210, 17);
    h.room({ b.u0, b.u1, kDeck, b.y1, 44.4f, b.v1 }, .36f, .35f, "Thorne Plaza lobby");
}

// -------------------------------------------------------------- exhibition ---
void plinth(Inside& h, float u, float v, float high, int kind) {
    const Vec3 o = h.at(u, kDeck + .03f, v);
    NyPart& q = h.thing(o);
    SimpleMeshData &m = q.of(NySkin::Metal), &p = q.of(NySkin::Plaster);
    const Face f = h.stand(u, kDeck + .03f, v, kToFront);
    crate(p, f, -.32f, .32f, 0, high, -.32f, .32f, kChalk);
    h.s.out.solid(o + kUp * (.5f * high + .3f), Vec3(.32f, .5f * high + .3f, .32f), Surface::Stone);
    const Vec3 t = o + kUp * high;
    if (kind == 0) {                                               // a figure eight of polished bronze
        const size_t from = m.verts.size();
        Vec3 last = t + kUp * .10f;
        for (int i = 1; i <= 28; ++i) { const float a = TWO_PI * (float)i / 28.0f; const Vec3 n = t + kUp * (.48f - .38f * std::cos(a)) + f.r * (.24f * std::sin(2 * a)) + f.n * (.14f * std::sin(a)); rod(m, last, n, .055f, .055f, kGold, 8); last = n; }
        smooth(m, from);
    } else if (kind == 1) {                                        // three stones, each on the one below
        const size_t from = p.verts.size();
        blob(p, t + kUp * .20f, f.r * .30f, kUp * .20f, f.n * .22f, Vec3(.20f, .21f, .22f), 8, 12); blob(p, t + kUp * .54f, f.r * .17f + kUp * .04f, kUp * .15f, f.n * .20f, kChalk, 8, 12); blob(p, t + kUp * .78f, f.r * .12f, kUp * .10f, f.n * .10f, kTravDark, 6, 10);
        smooth(p, from);
    } else if (kind == 2) {                                        // a cage of rods, wound a quarter turn
        for (int i = 0; i < 18; ++i) { const float a = TWO_PI * (float)i / 18.0f, z = a + 1.9f; beam(m, t + f.r * (.26f * std::cos(a)) + f.n * (.26f * std::sin(a)), t + f.r * (.26f * std::cos(z)) + f.n * (.26f * std::sin(z)) + kUp * .95f, .010f, i % 3 ? kSteel : kSignal); }
        for (float y : { .01f, .95f }) lathe(m, t + kUp * y, { { .29f, 0 }, { .29f, .02f }, { .24f, .02f } }, kSteel, 18);
    } else {                                                       // a standing plate with two holes to look through
        for (int i = 0; i < 12; ++i) { const float a = PI * (float)i / 12.0f, z = PI * (float)(i + 1) / 12.0f; for (float e : { -.03f, .03f }) { facing(m, f.n * e, t + f.r * (.30f * std::cos(a)) + kUp * (.85f * std::sin(a)) + f.n * e, t + f.r * (.30f * std::cos(z)) + kUp * (.85f * std::sin(z)) + f.n * e, t + f.r * (.14f * std::cos(z)) + kUp * (.55f * std::sin(z)) + f.n * e, t + f.r * (.14f * std::cos(a)) + kUp * (.55f * std::sin(a)) + f.n * e, kSignal); } facing(m, f.r * std::cos(.5f * (a + z)) + kUp * std::sin(.5f * (a + z)), t + f.r * (.30f * std::cos(a)) + kUp * (.85f * std::sin(a)) - f.n * .03f, t + f.r * (.30f * std::cos(a)) + kUp * (.85f * std::sin(a)) + f.n * .03f, t + f.r * (.30f * std::cos(z)) + kUp * (.85f * std::sin(z)) + f.n * .03f, t + f.r * (.30f * std::cos(z)) + kUp * (.85f * std::sin(z)) - f.n * .03f, kSignal * .8f); }
    }
}
void spot(Inside& h, float u, float v, const Vec3& to) {            // a can on the ceiling track, turned to a picture
    const Vec3 o = h.at(u, kShow.y1 - .30f, v), d = normalize(to - o);
    NyPart& q = h.thing(o);
    rod(q.of(NySkin::Enamel), o + kUp * .22f, o, .015f, .015f, kBlack, 5);
    rod(q.of(NySkin::Metal), o - d * .12f, o + d * .12f, .07f, .085f, kFrame, 10);
    const Vec3 x = normalize(cross(kUp, d)) * .055f, y = cross(d, x);
    facing(q.glow, d, o + d * .125f - x - y, o + d * .125f + x - y, o + d * .125f + x + y, o + d * .125f - x + y, kWarm * .9f);
}

void exhibition(Inside& h) {
    const Box3 &b = kShow, &p = kPass;
    NyPart& q = h.form(kMid, 71);
    SimpleMeshData &pl = q.of(NySkin::Plaster), &m = q.of(NySkin::Metal), &stone = q.of(NySkin::Stone);
    // The passage first: travertine, a strip of light along its ceiling.
    const Box3 way{ p.u0, p.u1, kDeck, p.y1, p.v0, p.v1 };
    for (int w : { 1, 3 }) { const Face f = inner(h.p, way, w); panel(stone, f, 0, f.len, kDeck, p.y1, 0, kTrav); for (int i = 1; i < 4; ++i) panel(h.thing(kMid, 61).of(NySkin::Stone), f, f.len * .25f * (float)i - .01f, f.len * .25f * (float)i + .01f, kDeck, p.y1, .008f, kTravDark); bar(h.thing(kMid, 61).glow, f, .2f, f.len - .2f, p.y1 - .16f, p.y1 - .10f, 0, .03f, kWarm * .5f, 0); }
    static const char* line[4] = { "PLATES AND WIRES", "FORTY YEARS OF", "WORK IN COLOUR", "AND STEEL" };
    const Face wl = inner(h.p, way, 3);
    print(h.thing(kMid, 61).of(NySkin::Metal), wl, 3.4f, 2.45f, .30f, line[0], .02f, kSignal);
    for (int i = 1; i < 4; ++i) print(h.thing(kMid, 61).of(NySkin::Metal), wl, 3.4f, 2.30f - .30f * (float)i, .17f, line[i], .02f, kFrame);
    flat(h, pl, p.u0, p.u1, p.v0, p.v1, p.y1, false, kChalk);
    tiles(h, stone, way, kDeck + .03f, 1.5f, {}, [](int i, int k, int, int) { return Vec3(.40f, .36f, .33f) * ((i + k) & 1 ? 1.0f : .93f); });
    // White walls held off the floor by a shadow, oak laid in long boards.
    const float back0 = along(b, 2, 32.9f), back1 = along(b, 2, 30.45f), in0 = p.u0 - b.u0, in1 = p.u1 - b.u0;
    for (int w = 0; w < 4; ++w) {
        const Face f = inner(h.p, b, w);
        std::vector<Gap> g;
        if (w == 0) g.push_back({ in0, in1, kDeck, p.y1 });
        if (w == 2) g.push_back({ std::min(back0, back1), std::max(back0, back1), kDeck, 3.1f });
        holed(pl, f, 0, f.len, kDeck, b.y1, g, 0, kChalk);
        for (const Gap& s : spans(0, f.len, kDeck + .05f, g)) panel(m, f, s.x0, s.x1, kDeck, kDeck + .09f, .01f, kBlack);
        if (w == 2) { reveal(m, f, g[0], .6f, kFrame); casing(m, f, g[0], .08f, .05f, kFrame); sign(h, f, .5f * (g[0].x0 + g[0].x1), 3.32f, .22f, "TO THE BIRCH ROOM", kChalk * .9f, kFrame, false); }
    }
    flat(h, pl, b.u0, b.u1, b.v0, b.v1, b.y1, false, kChalk * .75f);
    for (int k = 0; k < 24; ++k) { const float v = b.v0 + (b.v1 - b.v0) * (float)k / 24.0f, n = b.v0 + (b.v1 - b.v0) * (float)(k + 1) / 24.0f; for (int i = 0; i < 4; ++i) { const float s = k & 1 ? 3.4f : 0.0f, u0 = std::max(b.u0, b.u0 + 6.92f * (float)i - s), u1 = std::min(b.u1, b.u0 + 6.92f * (float)(i + 1) - s + (i == 3 ? s : 0)); flat(h, q.of(NySkin::Planks), u0, u1, v, n, kDeck + .03f, true, kOak * (.92f + .07f * (float)((i * 3 + k * 5) % 4))); } }
    for (float v : { 69.0f, 74.0f }) h.s.box(m, b.u0 + .8f, b.u1 - .8f, b.y1 - .10f, b.y1 - .05f, v - .03f, v + .03f, kFrame);
    // Two walls stand free in the room, so that it is walked round and not across.
    struct Work { float x, w, high; Picture kind; };
    for (int i = 0; i < 2; ++i) {
        const float u = i ? 38.2f : 22.2f;
        h.s.box(pl, u - .15f, u + .15f, kDeck + .09f, 4.1f, 69.4f, 73.6f, kChalk);
        h.s.box(m, u - .12f, u + .12f, kDeck, kDeck + .09f, 69.45f, 73.55f, kBlack);
        h.s.solid(u - .15f, u + .15f, kDeck, 4.1f, 69.4f, 73.6f);
        const Face a = h.p.right(u + .15f, 69.4f, 73.6f), z = h.p.left(u - .15f, 69.4f, 73.6f);
        hang(h, a, .75f, 1.25f, 2.7f, 2.2f, i ? Picture::Discs : Picture::Strokes, kFrame);
        hang(h, z, .95f, 1.25f, 2.3f, 2.3f, i ? Picture::Fields : Picture::Bars, kFrame);
        spot(h, u + 2.6f, 71.5f, h.at(u, 2.4f, 71.5f)); spot(h, u - 2.6f, 71.5f, h.at(u, 2.4f, 71.5f));
    }
    const Work front[4] = { { 1.0f, 3.6f, 2.4f, Picture::Strokes }, { 6.2f, 3.4f, 2.6f, Picture::Fields }, { 17.6f, 3.8f, 2.4f, Picture::Bars }, { 23.0f, 3.2f, 2.6f, Picture::Discs } };
    const Work rear[4] = { { 1.0f, 4.4f, 2.7f, Picture::Fields }, { 6.8f, 3.0f, 2.2f, Picture::Discs }, { 15.8f, 4.6f, 2.6f, Picture::Strokes }, { 22.2f, 3.8f, 2.6f, Picture::Bars } };
    for (int w = 0; w < 2; ++w) for (const Work& k : w ? rear : front) {
        const Face f = inner(h.p, b, w ? 2 : 0);
        hang(h, f, k.x, 1.25f, k.w, k.high, k.kind, w ? kFrame : kOak);
        const Vec3 c = f.at(k.x + .5f * k.w, 2.4f, 0), t = inPlan(h.p, f.at(k.x + .5f * k.w, 0, 2.55f));
        spot(h, t.x, w ? 74.0f : 69.0f, c);
        panel(h.thing(c).of(NySkin::Linen), f, k.x + k.w + .18f, k.x + k.w + .42f, 1.40f, 1.58f, .012f, kLinen);        // its label
    }
    for (int w : { 1, 3 }) { const Face f = inner(h.p, b, w); hang(h, f, 2.4f, 1.2f, 5.3f, 3.2f, w == 1 ? Picture::Discs : Picture::Fields, kFrame); }
    plinth(h, 18.7f, 68.6f, 1.0f, 0); plinth(h, 26.0f, 74.4f, .8f, 1); plinth(h, 34.8f, 69.0f, .7f, 2); plinth(h, 41.4f, 74.2f, .9f, 3);
    daybed(h, h.stand(30.2f, kDeck + .03f, 71.4f, kToFront), 2.7f, kTravDark * .8f);
    h.place(NyUse::Seat, 30.2f, kDeck, 70.6f, kToFront, "Gallery bench");
    // The keeper's table by the way in: a camera on it, prints wanted.
    const Face k = h.stand(33.9f, kDeck, 67.5f, kToLeft);
    counter(h, k, -.8f, .8f, .86f, .55f, NySkin::Wood, kOak, kChalk * .9f, 0);
    { NyPart& t = h.thing(k.o); block(t.of(NySkin::Metal), k.at(.35f, .95f, -.25f), k.r * .10f, kUp * .07f, k.n * .045f, kLeather * 1.5f); rod(t.of(NySkin::Metal), k.at(.35f, .94f, -.21f), k.at(.35f, .94f, -.13f), .045f, .045f, kSteel, 10); for (int i = 0; i < 4; ++i) crate(t.of(NySkin::Plaster), k, -.65f + .20f * (float)i, -.49f + .20f * (float)i, .86f, .866f, -.42f, -.20f, i & 1 ? kChalk : Vec3(.22f, .22f, .23f), 0); }
    h.place(NyUse::Work, 32.7f, kDeck, 67.5f, kToRight, "Photographs wanted", kPhoto);
    h.place(NyUse::Look, 24.4f, kDeck, 71.5f, kToLeft, "Strokes, black on white");
    for (int i = 0; i < 4; ++i) h.lamp(h.at(19.4f + 7.2f * (float)i, b.y1 - .7f, 71.5f), 230, 15);
    h.lamp(h.at(kMid, p.y1 - .5f, 61), 130, 12);
    h.room({ b.u0, b.u1, kDeck, b.y1, b.v0, b.v1 }, .34f, .5f, "Exhibition room");
    h.room({ p.u0, p.u1, kDeck, p.y1, p.v0, p.v1 - .05f }, .26f, .5f, "Exhibition room");
}

// -------------------------------------------------------------- Birch Room ---
void indoorBirch(Inside& h, float u, float v, float high) {
    const Vec3 o = h.at(u, .5f, v);
    NyPart& q = h.thing(o);
    SimpleMeshData &w = q.of(NySkin::Plaster), &g = q.of(NySkin::Plaster);
    Vec3 a = o;
    const float lx = .10f * (h.s.rnd() - .5f), lz = .10f * (h.s.rnd() - .5f);
    for (int i = 0; i < 6; ++i) {
        const Vec3 b = a + kUp * (high / 6.0f) + Vec3(lx + .06f * std::sin((float)i * 2.1f), 0, lz);
        rod(w, a, b, .085f - .011f * (float)i, .074f - .011f * (float)i, kChalk, 7);
        for (int k = 0; k < 2; ++k) { const float t = TWO_PI * h.s.rnd(); const Vec3 d(std::sin(t), 0, std::cos(t)); block(w, a + kUp * (high / 6.0f * h.s.rnd()) + d * (.078f - .011f * (float)i), cross(kUp, d) * .035f, kUp * .012f, d * .008f, kBlack * 2); }
        if (i >= 2) for (int k = 0; k < 4; ++k) {
            const float t = 2.4f * (float)(i * 4 + k), l = .55f + .45f * h.s.rnd();
            const Vec3 d(std::sin(t), 0, std::cos(t)), e = b + d * l + kUp * (.35f * l), s = cross(kUp, d);
            beam(w, b, e, .010f, kTravDark);
            for (int j = 0; j < 7; ++j) { const float z = .3f + .11f * (float)j; const Vec3 c = lerp(b, e, z) + s * (.16f * (h.s.rnd() - .5f)) + kUp * (.14f * (h.s.rnd() - .3f)), n = normalize(kUp + d * (h.s.rnd() - .5f) + s * (h.s.rnd() - .5f)), x = normalize(cross(n, d)) * .11f, y = cross(n, x) * .8f; const Vec3 col = lerp(Vec3(.20f, .32f, .09f), Vec3(.40f, .44f, .12f), h.s.rnd()); for (float side : { 1.0f, -1.0f }) facing(g, n * side, c - x, c - y, c + x, c + y, col * (side > 0 ? 1.0f : .75f)); }
        }
        a = b;
    }
}

void birchRoom(Inside& h) {
    const Box3& b = kBirch;
    const float len = 50.5f, step = len / 19.0f, y = .05f;
    NyPart& q = h.form(kMid, 91);
    SimpleMeshData &m = q.of(NySkin::Metal), &stone = q.of(NySkin::Stone);
    // The inside of the glass: sill, bronze, and swags of chain that never hang still.
    for (int w = 0; w < 4; ++w) {
        const Face f = inner(h.p, b, w);
        const bool door = w % 2 == 0;
        const int n = door ? 19 : 7;
        const float st = door ? step : 18.0f / 7.0f;
        const float d0 = 9 * step - .15f, d1 = 10 * step - .15f;
        for (const Pt& s : door ? std::vector<Pt>{ { 0, d0 }, { d1, f.len } } : std::vector<Pt>{ { 0, f.len } }) { panel(stone, f, s.d, s.y, 0, .5f, 0, kTrav); bar(stone, f, s.d, s.y, .44f, .52f, 0, .16f, kTravDark); bar(m, f, s.d, s.y, 2.1f, 2.2f, 0, .08f, kFrame, kNoEnds); }
        if (door) bar(m, f, d0, d1, 2.6f, 2.75f, 0, .10f, kFrame, kNoEnds);
        for (int i = 0; i <= n; ++i) { const float x = clampf(st * (float)i - .15f - .06f, 0, f.len - .12f); bar(m, f, x, x + .12f, .0f, b.y1, 0, .14f, kFrame, kNoTop | kNoFoot); }
        bar(m, f, 0, f.len, b.y1 - .16f, b.y1, 0, .20f, kFrame, kNoEnds);
        SimpleMeshData* chain = nullptr;
        for (int i = 0; i < n; ++i) {
            const float x0 = std::max(.05f, st * (float)i - .05f), x1 = std::min(f.len - .05f, st * (float)(i + 1) - .22f);
            chain = &h.thing(f.at(.5f * (x0 + x1), 0, 0)).of(NySkin::Metal);
            for (int r = 0; r < 6; ++r) {
                const float t = b.y1 - .20f - .36f * (float)r;
                Vec3 a = f.at(x0, t, .06f);
                for (int k = 1; k <= 5; ++k) { const float z = (float)k / 5.0f; const Vec3 e = f.at(lerpf(x0, x1, z), t - 1.0f * z * (1 - z), .06f); const Vec3 d = kUp * .016f; facing(*chain, f.n, a - d, e - d, e + d, a + d, r & 1 ? kGold : kBrass); a = e; }
            }
        }
    }
    tiles(h, q.of(NySkin::Carpet), b, y, 1.8f, {}, [](int i, int k, int, int) { return Vec3(.20f, .21f, .19f) * ((i + k) & 1 ? 1.0f : 1.12f); });
    // The folds of the roof from below: a bronze gutter in each valley, light in each
    // ridge, and thin ribs up the slopes to show how steep they are.
    for (int i = 0; i <= 9; ++i) {
        const float fold = 53.3f / 9.0f, u = 3.6f + fold * (float)i;
        if (i > 0 && i < 9) h.s.box(m, u - .10f, u + .10f, b.y1 - .16f, b.y1 + .04f, b.v0, b.v1, kFrame);
        if (i == 9) continue;
        const float r = u + .5f * fold;
        facing(q.glow, -kUp, h.at(r - .09f, 6.97f, b.v0 + .2f), h.at(r + .09f, 6.97f, b.v0 + .2f), h.at(r + .09f, 6.97f, b.v1 - .2f), h.at(r - .09f, 6.97f, b.v1 - .2f), kWarm * .55f);
        for (int k = 0; k < 6; ++k) for (float e : { -1.0f, 1.0f }) { const float v = b.v0 + 1.5f + 2.95f * (float)k; beam(m, h.at(r + e * .12f, 6.98f, v), h.at(clampf(r + e * (.5f * fold - .1f), b.u0, b.u1), 5.23f, v), .03f, kTrav); }
    }
    for (float v : { 82.0f, 99.85f }) flat(h, stone, kMid - 1.33f, kMid + 1.33f, v, v + .15f, y, true, kTravDark);
    // The pool in the middle, still and black, four beds of birch at its corners.
    const float p0 = kMid - 6, p1 = kMid + 6, v0 = 87.4f, v1 = 94.6f;
    for (const Box3& r : { Box3{ p0, p1, 0, .5f, v0, v0 + .45f }, Box3{ p0, p1, 0, .5f, v1 - .45f, v1 }, Box3{ p0, p0 + .45f, 0, .5f, v0 + .45f, v1 - .45f }, Box3{ p1 - .45f, p1, 0, .5f, v0 + .45f, v1 - .45f } }) h.s.box(stone, r.u0, r.u1, y, .5f, r.v0, r.v1, kTrav);
    flat(h, m, p0 + .45f, p1 - .45f, v0 + .45f, v1 - .45f, .40f, true, Vec3(.055f, .10f, .11f));
    h.s.solid(p0, p1, 0, .5f, v0, v1);
    for (float e : { -1.0f, 1.0f }) for (float d : { -1.0f, 1.0f }) {
        const float u = kMid + e * 4.6f, v = 91 + d * 2.2f;
        h.s.box(stone, u - .8f, u + .8f, .38f, .62f, v - .8f, v + .8f, kTravDark);
        flat(h, h.thing(u, v).of(NySkin::Plaster), u - .7f, u + .7f, v - .7f, v + .7f, .64f, true, Vec3(.10f, .15f, .06f));
        for (int i = 0; i < 3; ++i) indoorBirch(h, u - .4f + .4f * (float)i, v + (i == 1 ? .4f : -.3f), 4.2f + .5f * h.s.rnd());
        h.s.solid(u - .8f, u + .8f, 0, 3.5f, v - .8f, v + .8f, Surface::Wood);
    }
    for (int i = 0; i < 3; ++i) lathe(h.thing(kMid, 91).of(NySkin::Metal), h.at(kMid - 1.6f + 1.6f * (float)i, .405f, 91 + .7f * (float)(i % 2)), { { .5f, 0 }, { .46f, .012f }, { .30f, .004f }, { .27f, .012f }, { .10f, .002f } }, Vec3(.20f, .28f, .28f), 18);
    // The bar at the left end: a square of walnut, rods of brass hung over it.
    const Face k = h.stand(12.6f, 0, 91, kToRight);
    counter(h, k, -5.2f, 5.2f, 1.1f, .7f, NySkin::Varnished, kWalnut * 1.5f, kLeather * 1.6f, 0);
    for (int i = 0; i < 21; ++i) bar(h.thing(k.o).of(NySkin::Bronze), k, -5.05f + .50f * (float)i, -4.99f + .50f * (float)i, .14f, 1.0f, 0, .02f, kBrass, 0);
    for (int i = 0; i < 9; ++i) chair(h.thing(k.at(-4.6f + 1.15f * (float)i, 0, .6f)), { k.at(-4.6f + 1.15f * (float)i, y, .6f), k.r, -k.n, 0 }, Seat::Stool, kSignal * .7f);
    const Face w = h.stand(8.4f, 0, 91, kToRight);
    crate(q.of(NySkin::Varnished), w, -5.6f, 5.6f, 0, 3.3f, -.9f, 0, kWalnut * 1.4f, 0);
    solidOn(h.s, w, -5.6f, 5.6f, 0, 3.3f, -.9f, .45f, Surface::Wood);
    crate(h.thing(w.o).of(NySkin::Varnished), w, -5.5f, 5.5f, 0, .92f, 0, .45f, kWalnut * 1.2f, 0);
    panel(q.glow, w, -5.3f, 5.3f, 1.15f, 2.9f, .015f, Vec3(.36f, .25f, .10f));
    for (int i = 0; i < 4; ++i) stock(h, w, -5.3f + 2.68f * (float)i, -2.74f + 2.68f * (float)i, 1.15f, 3, .52f, .28f, i == 2 ? Goods::Tins : Goods::Bottles, kWalnut * 1.7f);
    till(h.thing(k.at(4.4f, 0, 0)), k, 4.4f, 1.1f, -.35f);
    { NyPart& t = h.thing(k.at(-3.8f, 0, 0)); const Face o{ w.at(-3.9f, .92f, .22f), w.r, w.n, 0 }; crate(t.of(NySkin::Metal), o, -.45f, .45f, .10f, .55f, -.20f, .20f, kSteel, 0); for (float x : { -.38f, .38f }) crate(t.of(NySkin::Metal), o, x - .03f, x + .03f, 0, .10f, -.15f, .15f, kBlack); for (float x : { -.22f, .22f }) { rod(t.of(NySkin::Metal), o.at(x, .28f, .20f), o.at(x, .28f, .32f), .04f, .04f, kSteel, 8); beam(t.of(NySkin::Metal), o.at(x, .27f, .32f), o.at(x + .02f, .24f, .48f), .014f, kLeather); beam(t.of(NySkin::Metal), o.at(x, .48f, .20f), o.at(x, .72f, .20f), .012f, kBrass); } }
    SimpleMeshData& rods = h.thing(12.6f, 91.2f).of(NySkin::Metal);
    for (int i = 0; i < 90; ++i) { const float u = 11.4f + .42f * (float)(i % 6), v = 86.2f + .66f * (float)(i / 6), l = .7f + .45f * std::sin(.9f * (float)(i % 6)) * std::cos(.55f * (float)(i / 6)) + .25f * h.s.rnd(); beam(rods, h.at(u, 5.15f, v), h.at(u, 5.05f - l * 1.4f, v), .014f, i % 4 ? kBrass : kGold); }
    // Tables: by the pool in white cloth, by the glass bare walnut, a red banquette
    // down the far end.
    const Vec3 shell[3] = { Vec3(.64f, .62f, .57f), Vec3(.06f, .14f, .13f), Vec3(.60f, .30f, .06f) };
    auto table = [&](float u, float v, float turn, int seats, bool cloth, int c) {
        const Vec3 o = h.at(u, y, v);
        NyPart& t = h.thing(o);
        roundTable(t, o, .52f, cloth ? kLinen : kWalnut * 1.6f, cloth);
        h.s.out.solid(o + kUp * .37f, Vec3(.42f, .37f, .42f), Surface::Wood);
        lathe(t.of(NySkin::Plaster), o + kUp * .75f, { { .04f, 0 }, { .05f, .10f }, { .02f, .16f }, { .025f, .20f } }, c ? kChalk : kSignal, 8);
        for (int i = 0; i < seats; ++i) { Face s = h.stand(u, y, v, turn + TWO_PI * (float)i / (float)seats); s.o = s.at(0, 0, -.85f); chair(t, s, Seat::Shell, shell[c]); lathe(t.of(NySkin::Plaster), o + kUp * .755f + s.n * -.32f, { { .13f, .006f }, { .12f, .014f }, { .05f, .004f } }, kChalk, 10); }
    };
    for (int i = 0; i < 6; ++i) for (float v : { 84.6f, 97.4f }) if (i != 2 && i != 3) table(kMid - 11.0f + 4.4f * (float)i, v, .4f * (float)i, 4, true, i % 2);
    for (int i = 0; i < 3; ++i) { table(39.8f, 87.4f + 3.6f * (float)i, .785f, 4, false, 2); table(44.6f, 86.0f + 3.4f * (float)i, .3f, 3, false, i % 2); }
    const Face r = inner(h.p, b, 1);
    crate(h.form(54, 91).of(NySkin::Plaster), r, 1.2f, r.len - 1.2f, 0, .46f, .22f, .85f, kSignal * .55f); crate(h.form(54, 91).of(NySkin::Plaster), r, 1.2f, r.len - 1.2f, .46f, 1.02f, .22f, .38f, kSignal * .62f);
    for (int i = 1; i < 20; ++i) panel(h.thing(54, 91).of(NySkin::Plaster), r, 1.2f + (r.len - 2.4f) * (float)i / 20.0f - .012f, 1.2f + (r.len - 2.4f) * (float)i / 20.0f + .012f, .48f, 1.0f, .386f, kSignal * .32f);
    solidOn(h.s, r, 1.2f, r.len - 1.2f, 0, .8f, .18f, .85f, Surface::Wood);
    for (int i = 0; i < 5; ++i) {
        const float x = 2.6f + 3.1f * (float)i;
        NyPart& t = h.thing(r.at(x, 0, 1.3f));
        crate(t.of(NySkin::Wood), r, x - .42f, x + .42f, .72f, .76f, .95f, 1.65f, kWalnut * 1.6f, 0); rod(t.of(NySkin::Metal), r.at(x, y, 1.3f), r.at(x, .72f, 1.3f), .035f, .035f, kSteel, 8); lathe(t.of(NySkin::Metal), r.at(x, y, 1.3f), { { .26f, 0 }, { .25f, .02f }, { .03f, .05f } }, kSteel, 12);
        solidOn(h.s, r, x - .42f, x + .42f, 0, .76f, .95f, 1.65f, Surface::Wood);
        Face s{ r.at(x, y, 2.05f), r.r, -r.n, 0 }; chair(t, s, Seat::Shell, shell[i % 2]);
    }
    for (float u : { 19.0f, kMid, 41.5f }) pendant(h, h.at(u, 7.0f, u == kMid ? 91.0f : 91.0f), u == kMid ? 2.6f : 3.0f, u == kMid ? 1.1f : .8f, Light::Sputnik, 300);
    for (float u : { 13.5f, 24.0f, 36.5f, 48.0f }) for (float v : { 84.8f, 97.2f }) pendant(h, h.at(u, 5.9f, v), 2.6f, .45f, Light::Dish, 170);
    const Face st = h.stand(34.2f, 0, 83.6f, kToFront);                  // the head waiter's desk
    crate(h.thing(st.o).of(NySkin::Wood), st, -.35f, .35f, 0, 1.12f, -.25f, .25f, kWalnut * 1.6f, 0); block(h.thing(st.o).of(NySkin::Plaster), st.at(0, 1.14f, 0), st.r * .22f, kUp * .015f, st.n * .15f, kLinen); solidOn(h.s, st, -.35f, .35f, 0, 1.12f, -.25f, .25f, Surface::Wood);
    h.place(NyUse::Shop, 14.0f, 0, 93.6f, kToLeft, "Birch Room bar", (int)ShopKind::Coffee);
    h.place(NyUse::Seat, 14.4f, 0, 88.0f, kToLeft, "Bar stool");
    h.place(NyUse::Look, kMid, 0, 86.4f, kToBack, "The pool");
    h.room({ b.u0, b.u1, 0, 7.0f, 82, 100 }, .32f, .5f, "The Birch Room");
}
}

void plazaHalls(Site& s) {
    Inside h(s, 34, 55), show(s, 22, 34), cafe(s, 30, 46);
    std::vector<Box3> v{ kLobby, kPass, kShow, { 30.45f, 32.9f, kDeck, 3.1f, 76.0f, 77.5f } };
    v[1].v0 -= .5f; v[1].v1 += .5f;
    for (float u : { kMid - 2.3f, kMid + 2.3f }) v.push_back({ u - .95f, u + .95f, kDeck, 3.7f, 44.0f, 45.0f });
    mass(s, { 12.2f, 48.3f, 0, 8.6f, 44.4f, 66 }, v);
    mass(s, { 16, 44.5f, 0, 9, 66, 77 }, v);
    s.solid(16, 44.5f, 9, 164, 66, 77);
    std::vector<Box3> c{ kBirch };
    for (float z : { 81.5f, 99.5f }) c.push_back({ kMid - 1.33f, kMid + 1.33f, 0, 2.6f, z, z + 1 });
    mass(s, { 5, 55.5f, 0, 5.4f, 82, 100 }, c);
    // Two steps from the terrace down to the restaurant's door.
    for (int i = 0; i < 2; ++i) { const float y = .30f - .15f * (float)i, z = 80 + .36f * (float)i; s.box(s.of(NySkin::Stone), 25, 35.5f, 0, y, z, z + .36f, Vec3(.40f, .36f, .33f)); s.solid(25, 35.5f, 0, y, z, z + .36f); }
    lobby(h);
    exhibition(show);
    birchRoom(cafe);
}

} } // namespace pm::nya
