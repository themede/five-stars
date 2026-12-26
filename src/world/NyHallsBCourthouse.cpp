// The Vandermeer Court House from inside: three doors, a vestibule, a rotunda with a
// gallery and a painted dome; the courtroom south of it, clerk and jury north, the law
// library behind, cells between library and court.
#include "NyHallsB.h"
#include "NyHallsBParts.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyb {
using namespace nymesh;
using namespace justice;

namespace {
const Vec3 kGran(.55f, .53f, .49f), kGranDim(.46f, .44f, .41f), kPale(.66f, .63f, .55f), kGreenStone(.10f, .20f, .16f), kRedStone(.34f, .15f, .11f), kBlue(.07f, .11f, .24f);
const Vec3 kOakPanel(.26f, .14f, .07f), kOlive(.36f, .38f, .26f);

struct Bench {
    Inner& s;
    NySkin S = NySkin::Stone;
    const float y = kFloor;
    static float wOf(int i) { return kDoorPitch * (float)i; }

    void vestibule() {
        const float a0 = kInWest, a1 = 71.9f, w = 8.7f, top = 10.6f;
        s.tiles(NySkin::Terrazzo, a0 - .4f, a1 + .6f, -w, w, y + .013f, 1.45f, kGranDim, kGreenStone * 1.6f);
        std::vector<Open> doors, above;
        for (int i = -1; i <= 1; ++i) doors.push_back({ wOf(i), y, kDoorTop, kDoorHalf, -1 });
        const Wall west = s.alongW(a0, kEast);
        s.wall(S, west, -w, w, y, top, doors, .4f, kPale);
        for (const Open& o : doors) s.doorCase(S, west.face(o.u), Open{ 0, y, kDoorTop, kDoorHalf, -1 }, .3f, .12f, kGranDim);
        const Wall north = s.alongA(w, kSouth), south = s.alongA(-w, kNorth);
        const Open up{ 70.4f, y, 7.1f, .8f, -1 };
        s.partition(S, north, .6f, a0, a1, y, kGallery, { up }, kPale, kGranDim);
        s.doorCase(S, north.face(up.u), Open{ 0, y, 7.1f, .8f, -1 }, .2f, .1f, kGranDim);
        s.wall(S, south, a0, a1, y, top, {}, 0, kPale);
        s.solid(a0, a1, -w - .6f, -w, y, 17.0f);
        for (const Wall& side : { north, south }) for (float a : { 61.4f, 64.9f, 68.4f }) pilaster(s.midAt(side.on(a, y), S), side.face(a), 0, y, 9.9f, .38f, .18f, kGranDim, true);
        s.cornice(S, a0, a1, -w, w, 9.9f, { { .06f, 0 }, { .2f, .25f }, { .4f, .45f }, { .46f, .7f } }, kGranDim);
        s.coffers(NySkin::Moulded, a0, a1, -w, w, top, 4, 6, .3f, .12f, kPale, kBlue * 1.6f);
        s.solid(a0, a1, -w, w, top, kGallery);
        s.sign(north.face(70.4f), 0, 7.55f, .2f, "TO THE GALLERY", kBlack, kBrass);
        // The board of who sits where, and the man who has to be asked anyway.
        const Face b = south.face(66.7f, y);
        slab(s.midAt(b.o, NySkin::Varnished), b, -1.2f, 1.2f, 1.0f, 3.3f, 0, .08f, kWalnut);
        panel(s.midAt(b.o, NySkin::Moulded), b, -1.1f, 1.1f, 1.1f, 3.2f, .09f, kBlack);
        const char* const lines[] = { "PART I   JUDGE ORME", "CLERK    NORTH SIDE", "JURY     NORTH SIDE", "LIBRARY  EAST", "RECORDS  ASK" };
        for (int i = 0; i < 5; ++i) text(s.tinyAt(b.o, NySkin::Paper), b, 0, 2.75f - .36f * (float)i, .15f, lines[i], kPaper, .095f, .10f);
        s.desk(s.at(63.2f, -6.6f, y), kNorth, .8f, kWalnut); s.chair(s.at(63.2f, -7.6f, y), kNorth, kWalnut, kLeather, true);
        s.deskLamp(s.at(63.8f, -6.5f, y + .77f), kNorth, kLeatherGreen * 2.0f); s.telephone(s.at(62.7f, -6.6f, y + .77f), kSouth); s.papers(s.at(63.2f, -6.5f, y + .775f), .2f, 4);
        s.bench(s.at(63.2f, 7.9f, y), kSouth, 1.3f, kLeather); s.bench(s.at(66.7f, 7.9f, y), kSouth, 1.3f, kLeather);
        for (float q : { -1.0f, 1.0f }) { const Vec3 p = s.at(70.6f, q * 3.9f, y); s.plinth(p, .5f, 1.1f, kGreenStone); s.bust(p + kUpY * 1.1f, kWest, 1.0f, kPale, q > 0 ? 2 : 0); s.out.solid(p + kUpY * 1.0f, Vec3(.55f, 1.0f, .55f)); }
        for (float q : { -4.0f, 4.0f }) { s.pendant(s.at(66.0f, q, top - .3f), 2.2f, .42f, kBronze * 1.5f); s.lamp(s.at(66.0f, q, 7.0f), 130, 12); }
        s.look(s.at(66.7f, -7.1f, y), kSouth, "Who sits where");
        s.room("Court House, vestibule", a0, a1, -w, w, y, top, .34f, .7f);
    }

    void rotunda() {
        const float r = kRound, a0 = kMidA - r, a1 = kMidA + r, in = 8.6f, ring = 9.2f, g = kGallery, sky = 20.0f;
        const Vec3 c = s.at(kMidA, 0, y);
        s.tiles(NySkin::Terrazzo, a0, a1, -r, r, y + .013f, 1.15f, kPale, kPale * .85f);
        // The floor: a star of sixteen points in green and red, a scale of brass on it.
        Mesh& f = s.midAt(c, S);
        annulus(f, c + kUpY * .025f, 7.0f, 7.7f, kGreenStone * 1.5f, kGreenStone * 1.5f, 40); annulus(f, c + kUpY * .025f, 6.6f, 6.85f, kRedStone, kRedStone, 40);
        for (int i = 0; i < 16; ++i) {
            const Vec3 d = turned(TWO_PI * (float)i / 16.0f), e = rightOfDir(d);
            const float len = i % 2 ? 4.2f : 6.4f, h = i % 2 ? .035f : .045f;
            for (float q : { -1.0f, 1.0f }) tri(f, kUpY, c + kUpY * h, c + d * len + kUpY * h, c + d * 1.9f + e * (q * .62f) + kUpY * h, q > 0 ? (i % 2 ? kRedStone : kGreenStone * 1.4f) : (i % 2 ? kRedStone * 1.6f : kGranDim));
        }
        annulus(f, c + kUpY * .06f, 0, 1.25f, kGilt * .8f, kGilt * .8f, 24);
        Mesh& br = s.midAt(c, NySkin::Metal);
       
        beam(br, c + Vec3(-.8f, .07f, .25f), c + Vec3(.8f, .07f, .25f), .03f, kBlack); beam(br, c + Vec3(0, .07f, -.75f), c + Vec3(0, .07f, .6f), .03f, kBlack);
        for (float q : { -.8f, .8f }) annulus(br, c + Vec3(q, .08f, -.2f), .1f, .24f, kBlack, kBlack, 12);
        // Four walls, two storeys, a door in each and more to the north.
        const Wall west = s.alongW(a0, kEast), east = s.alongW(a1, kWest), south = s.alongA(-r, kNorth), north = s.alongA(r, kSouth);
        const Vec3 plain = kPale * .97f, back = kGranDim;
        struct Side { const Wall* w; float t0, t1; std::vector<Open> low, high; };
        const Side sides[4] = {
            { &west, -r - .6f, r + .6f, { { 0, y, 7.7f, 1.7f, 0 } }, { { 0, g, 13.5f, .9f, -1 }, { 10.45f, g, 13.3f, .75f, -1 } } },
            { &east, -r - .6f, r + .6f, { { 0, y, 7.7f, 1.7f, 0 } }, {} },
            { &south, a0, a1, { { 78.2f, y, 7.6f, 1.1f, -1 } }, {} },
            { &north, a0, a1, { { 79.0f, y, 7.6f, 1.1f, -1 }, { 90.4f, y, 7.6f, .8f, -1 } }, {} } };
        for (const Side& d : sides) {
            s.partition(S, *d.w, .6f, d.t0, d.t1, y, g, d.low, plain, back, 6);
            s.partition(S, *d.w, .6f, d.t0, d.t1, g, sky, d.high, plain, back);
            for (const Open& o : d.low) { Open n = o; n.u = 0; s.doorCase(S, d.w->face(o.u), n, .26f, .14f, kGranDim); }
            for (const Open& o : d.high) { Open n = o; n.u = 0; s.doorCase(S, d.w->face(o.u), n, .18f, .1f, kGranDim); }
            s.strip(S, *d.w, d.t0 + .6f, d.t1 - .6f, y, y + .35f, .08f, kGreenStone, d.low, .3f);
        }
        s.sign(south.face(78.2f), 0, 8.2f, .24f, "PART I", kBlack, kBrass); s.sign(north.face(79.0f), 0, 8.2f, .24f, "CLERK OF THE COURT", kBlack, kBrass); s.sign(north.face(90.4f), 0, 8.2f, .17f, "JURY", kBlack, kBrass); s.sign(east.face(0), 0, 9.75f, .22f, "LAW LIBRARY", kBlack, kBrass);
        mural(south.face(kMidA + 3.6f, g), 0); mural(north.face(kMidA, g), 1); mural(east.face(0, g), 2); mural(west.face(-5.6f, g), 3);
        // Twelve columns under the gallery, twelve above; the gallery between them and the walls.
        s.roundHole(S, a0, a1, -r, r, g - .45f, in, kPale * .9f, 24, false);
        s.roundHole(S, a0, a1, -r, r, g + .012f, in, kGranDim * 1.1f, 24, true);
        hollow(s.fineAt(c, S), s.at(kMidA, 0), { { in, g - .45f }, { in - .12f, g - .4f }, { in - .12f, g - .1f }, { in, g + .012f } }, kPale, 24);
        for (int i = 0; i < 12; ++i) {
            const Vec3 d = turned(TWO_PI * ((float)i + .5f) / 12.0f), p = c + d * ring;
            column(s.fineAt(p, S), p, .42f, g - .45f - y, Order::Doric, kGreenStone * 1.7f, 0);
            s.out.solid(p + kUpY * 3.0f, Vec3(.42f, 3.0f, .42f));
            const Vec3 q = s.at(kMidA, 0, g) + d * ring;
            column(s.fineAt(q, S), q, .36f, sky - .8f - g, Order::Corinthian, kPale, 0);
            s.out.solid(q + kUpY * 2.0f, Vec3(.38f, 2.0f, .38f));
        }
        const int n = 24;
        for (int i = 0; i < n; ++i) {
            const float t0 = TWO_PI * (float)i / (float)n, t1 = TWO_PI * (float)(i + 1) / (float)n;
            const Vec3 o = s.at(kMidA, 0, g), p = o + turned(t0) * (in + .1f), q = o + turned(t1) * (in + .1f), m = (p + q) * .5f;
            rod(s.midAt(m, NySkin::Bronze), p + kUpY * 1.05f, q + kUpY * 1.05f, .035f, .035f, kBrass, 5);
            for (int k = 0; k < 4; ++k) { const Vec3 b = lerp(p, q, (float)k / 4.0f); beam(s.tinyAt(m, NySkin::Metal), b, b + kUpY * 1.03f, k ? .012f : .03f, k ? kIron * 1.5f : kBrass); }
            for (float h : { .12f, .8f }) beam(s.tinyAt(m, NySkin::Ironwork), p + kUpY * h, q + kUpY * h, .014f, kIron * 1.5f);
            s.out.solid(m + kUpY * .53f, Vec3(.5f * std::fabs(q.x - p.x) + .05f, .53f, .5f * std::fabs(q.z - p.z) + .05f), Surface::Metal);
        }
        for (int i = 0; i < 10; ++i) {                       // the gallery to stand on
            const float x0 = -r + 2 * r * (float)i / 10.0f, x1 = x0 + 2 * r / 10.0f, off = std::max(std::fabs(x0), std::fabs(x1)), w = off < in ? std::sqrt(in * in - off * off) : 0.0f;
            if (w <= 0) { s.solid(kMidA + x0, kMidA + x1, -r, r, g - .45f, g); continue; }
            for (float q : { -1.0f, 1.0f }) s.solid(kMidA + x0, kMidA + x1, std::min(q * w, q * r), std::max(q * w, q * r), g - .45f, g);
        }
        // The ring they carry, with the words round it, and the drum.
        Mesh& big = s.fineAt(c, S);
        const Vec3 o = s.at(kMidA, 0);
        hollow(big, o, { { 8.75f, sky - .8f }, { 8.75f, sky - .45f }, { 8.65f, sky - .4f }, { 8.65f, sky }, { 8.4f, sky + .15f }, { 8.4f, sky + .3f } }, kPale, 36);
        annulus(big, o + kUpY * (sky - .8f), 8.75f, 9.7f, kPale, kPale, 36, false);
        lathe(big, o, { { 9.7f, sky - .8f }, { 9.7f, sky } }, kPale, 24);
        annulus(big, o + kUpY * (sky + .3f), 8.4f, 11.3f, kPale, kPale, 36);
        s.roundHole(NySkin::Plaster, a0, a1, -r, r, sky, 9.7f, kPale * .95f, 24, false);
        const char* const words = "NO ONE SO SMALL THAT THE LAW DOES NOT SEE HIM - NO ONE SO GREAT THAT IT LOOKS AWAY - ";
        const int count = 86;
        for (int i = 0; i < count; ++i) { const char one[2] = { words[i % 86], 0 }; if (one[0] == ' ' || !one[0]) continue; const Vec3 d = turned(-TWO_PI * (float)i / (float)count); text(s.midAt(o + d * 8.6f + kUpY * sky, NySkin::GoldLeaf), Face(o + d * 8.63f, -d), 0, sky - .32f, .27f, one, kGilt, .0f, .03f); }
        const float R = 11.3f, spring = 33.4f;
        for (int i = 0; i < 24; ++i) {
            const float a = TWO_PI * (float)i / 24.0f, b = TWO_PI * (float)(i + 1) / 24.0f;
            const Vec3 p = o + Vec3(std::cos(a), 0, std::sin(a)) * R, q = o + Vec3(std::cos(b), 0, std::sin(b)) * R, m = (p + q) * .5f;
            const Face k(m, normalize(o - m));
            const float hw = .5f * length(q - p);
            pierced(big, k, -hw, hw, 28.6f, spring, Open{ 0, 30.1f, 32.3f, .8f, 0 }, 1.1f, kPale, 4);
            panel(big, k, -hw, hw, sky + .3f, 28.6f, 0, i % 2 ? kBlue * 1.8f : kRedStone * 1.3f);
            surround(s.midAt(m, S), k, Open{ 0, 21.6f, 25.6f, .95f, 0 }, 0, .14f, 0, .06f, kGilt, 5);
            pilaster(big, Face(p, normalize(o - p)), 0, sky + .4f, 28.4f, .24f, .16f, kPale, false);
        }
        hollow(big, o, { { R, 28.4f }, { R - .4f, 28.5f }, { R - .5f, 28.9f }, { R - .1f, 29.0f }, { R, 29.1f } }, kPale, 36);
        std::vector<nymesh::Ring> dome{ { R, spring }, { R - .3f, spring + .1f }, { R - .3f, spring + .4f } };
        for (int i = 1; i <= 7; ++i) { const float t = 1.39f * (float)i / 7.0f; dome.push_back({ 11.0f * std::cos(t), spring + .4f + 6.0f * std::sin(t) }); }
        hollow(big, o, dome, kBlue * 1.5f, 36);
        for (int k = 0; k < 12; ++k) {
            const Vec3 d = turned(TWO_PI * (float)k / 12.0f);
            Vec3 last = o + d * 10.9f + kUpY * (spring + .5f);
            for (int i = 1; i <= 7; ++i) { const float t = 1.39f * (float)i / 7.0f; const Vec3 p = o + d * (10.9f * std::cos(t)) + kUpY * (spring + .4f + 5.93f * std::sin(t)); beam(big, last, p, .13f, kGilt); last = p; }
            for (int i = 0; i < 8; ++i) {                    // stars, thicker towards the crown
                const float t = .18f + .125f * (float)i, a = TWO_PI * ((float)k + .22f + .56f * s.rnd()) / 12.0f;
                const Vec3 e = turned(a), q = o + e * (10.85f * std::cos(t)) + kUpY * (spring + .4f + 5.86f * std::sin(t)), n2 = normalize(o + kUpY * (spring - 2.0f) - q), u = normalize(cross(n2, kUpY)), v = cross(n2, u);
                const float z = .12f + .1f * s.rnd();
                for (int h = 0; h < 2; ++h) { const Vec3 x = h ? u : v, w2 = h ? v : u; facing(s.fine.at(c).glow, n2, q + x * z * 2.0f, q + w2 * z * .45f, q - x * z * 2.0f, q - w2 * z * .45f, Vec3(.85f, .68f, .32f)); }
            }
        }
        const float eye = 11.0f * std::cos(1.39f), et = spring + .4f + 6.0f * std::sin(1.39f);
        annulus(s.fine.at(c).glow, o + kUpY * (et + .05f), 0, eye, Vec3(.9f, .85f, .7f), Vec3(.9f, .85f, .7f), 20, false);
        // A bronze crown of lights on a long chain.
        const Vec3 hook = o + kUpY * et;
        s.chandelier(hook, et - 15.4f, 2.6f, 16, kBronze * 1.8f, false);
        s.chandelier(hook - kUpY * (et - 17.3f), .2f, 1.3f, 8, kBronze * 1.8f, false);
        s.lamp(s.at(kMidA, 0, 14.2f), 340, 18); s.lamp(s.at(kMidA, 0, 27.5f), 300, 18);
        for (float q : { -1.0f, 1.0f }) for (float e : { -1.0f, 1.0f }) {
            const Vec3 p = s.at(kMidA + e * 9.9f, q * 9.9f, y);
            s.lamp(p + Vec3(-e * 1.6f, 4.6f, -q * 1.6f), 90, 10); s.lamp(p + Vec3(-e * .6f, 12.0f, -q * .6f), 90, 10);
            s.plinth(p, .7f, 1.0f, kGreenStone * 1.4f); s.out.solid(p + kUpY * 1.4f, Vec3(.75f, 1.4f, .75f));
            figure(s.midAt(p, S), p + kUpY * 1.0f, Vec3(-e * .7071f, 0, -q * .7071f), 2.6f, kPale, q > 0 ? (e > 0 ? Pose::Scales : Pose::Reading) : (e > 0 ? Pose::Still : Pose::Blessing));
        }
        for (float q : { -1.0f, 1.0f }) { s.bench(s.at(kMidA + 1.0f, q * 10.7f, y), q > 0 ? kSouth : kNorth, 1.6f, kLeather); s.bench(s.at(kMidA + q * 5.0f, 10.9f, g), kSouth, 1.2f, kLeather); }
        s.seat(s.at(kMidA + 1.0f, 9.9f, y), kSouth, "A bench under the dome");
        s.look(s.at(kMidA, 1.6f, y), kEast, "Look up. The stars are those of the opening night.");
        s.look(s.at(kMidA, -9.6f, g), kNorth, "The rotunda from the gallery");
        s.room("Court House, rotunda", a0, a1, -r, r, y, 39.0f, .4f, .7f);
    }
    // Four walls of the county: the ford, the harvest, the works, the bridge.
    void mural(const Face& f, int what) {
        Mesh& m = s.midAt(f.at(0, 4), NySkin::Plaster);
        const float w = 3.3f, y0 = 3.0f, y1 = 7.4f;
        slab(m, f, -w - .2f, w + .2f, y0 - .2f, y1 + .2f, 0, .06f, kGilt);
        const Vec3 skyTop[4] = { { .28f, .38f, .44f }, { .55f, .36f, .16f }, { .30f, .22f, .22f }, { .16f, .26f, .40f } }, skyLow[4] = { { .58f, .56f, .44f }, { .66f, .54f, .28f }, { .58f, .34f, .20f }, { .60f, .50f, .42f } };
        for (int i = 0; i < 6; ++i) panel(m, f, -w, w, lerpf(y0 + 1.4f, y1, (float)i / 6.0f), lerpf(y0 + 1.4f, y1, (float)(i + 1) / 6.0f), .07f, lerp(skyLow[what], skyTop[what], (float)i / 5.0f));
        const Vec3 ground[4] = { { .20f, .30f, .30f }, { .56f, .42f, .14f }, { .16f, .13f, .12f }, { .10f, .22f, .30f } };
        panel(m, f, -w, w, y0, y0 + 1.4f, .07f, ground[what]);
        for (int i = 0; i < 6; ++i) { const float u = -w + .4f + 1.1f * (float)i, h = .5f + .5f * std::fabs(std::sin(2.1f * (float)(i + what))); patch(m, f, .08f, { { std::max(-w, u - .9f), y0 + 1.4f }, { std::min(w, u + .9f), y0 + 1.4f }, { u, y0 + 1.4f + h } }, lerp(ground[what], skyLow[what], .45f)); }
        if (what == 0) { for (int i = 0; i < 3; ++i) panel(m, f, -2.6f + 1.7f * (float)i, -1.5f + 1.7f * (float)i, y0 + .3f + .2f * (float)i, y0 + .37f + .2f * (float)i, .085f, skyLow[0]); }
        if (what == 1) for (int i = 0; i < 9; ++i) { const float u = -3.0f + .72f * (float)i; patch(m, f, .09f, { { u - .2f, y0 + .25f }, { u + .2f, y0 + .25f }, { u + .05f, y0 + .65f }, { u + .28f, y0 + 1.0f }, { u - .28f, y0 + 1.0f }, { u - .05f, y0 + .65f } }, Vec3(.66f, .50f, .18f)); }
        if (what == 2) for (int i = 0; i < 4; ++i) { const float u = -2.5f + 1.5f * (float)i; panel(m, f, u - .5f, u + .6f, y0 + .9f, y0 + 2.0f, .09f, kRedStone); panel(m, f, u - .1f, u + .1f, y0 + 2.0f, y0 + 3.4f, .09f, kRedStone * .7f); ellipse(m, f, u + .35f, y0 + 3.6f, .5f, .22f, .095f, Vec3(.42f, .38f, .36f), 10); for (int k = 0; k < 3; ++k) panel(m, f, u - .35f + .3f * (float)k, u - .2f + .3f * (float)k, y0 + 1.3f, y0 + 1.6f, .10f, Vec3(.80f, .58f, .20f)); }
        if (what == 3) { for (float u : { -1.7f, 1.7f }) panel(m, f, u - .16f, u + .16f, y0 + .5f, y0 + 3.5f, .10f, kGranDim); panel(m, f, -w, w, y0 + 1.6f, y0 + 1.74f, .105f, kIron * 2); for (int i = 0; i < 13; ++i) { const float u = -1.7f + 3.4f * (float)i / 12.0f, h = y0 + 1.9f + 1.5f * (u / 1.7f) * (u / 1.7f), u2 = -1.7f + 3.4f * (float)(i + 1) / 12.0f, h2 = y0 + 1.9f + 1.5f * (u2 / 1.7f) * (u2 / 1.7f); if (i < 12) bar(m, f, u, h, u2, h2, .03f, .10f, .11f, kIron * 2); bar(m, f, u, y0 + 1.7f, u, h, .012f, .10f, .11f, kIron * 2); } }
        // People in the front of each, going about it.
        for (int i = 0; i < 6; ++i) {
            const float u = -2.7f + 1.05f * (float)i + .15f * (float)((i * 3 + what) % 3), h = 1.35f + .12f * (float)(i % 3), b = y0 + .12f;
            const Vec3 coat[5] = { { .34f, .10f, .08f }, { .10f, .18f, .30f }, { .50f, .44f, .34f }, { .14f, .24f, .15f }, { .30f, .20f, .12f } }, col = coat[(i + what * 2) % 5];
            patch(m, f, .115f, { { u - .20f * h, b }, { u + .20f * h, b }, { u + .15f * h, b + .55f * h }, { u + .17f * h, b + .78f * h }, { u - .17f * h, b + .78f * h }, { u - .15f * h, b + .55f * h } }, col);
            ellipse(m, f, u, b + .89f * h, .07f * h, .09f * h, .12f, Vec3(.50f, .32f, .22f), 8);
            bar(m, f, u + .14f * h, b + .72f * h, u + .36f * h, b + (.5f + .3f * (float)((i + what) % 2)) * h, .035f * h, .11f, .12f, col * 1.2f);
            if (i % 2 == what % 2) bar(m, f, u + .36f * h, b, u + .36f * h, b + 1.15f * h, .02f * h, .11f, .125f, kOakPanel);
        }
    }

    void courtroom() {
        const float a0 = kCourtA0, a1 = kCourtA1, w0 = -kInWide, w1 = -kRound - .6f, top = 13.4f, wm = .5f * (w0 + w1);
        s.boards(a0, a1, w0, w1, y + .014f, .4f, kPine * .7f, true);
        const Wall north = s.alongA(w1 - .012f, kSouth), south = s.alongA(w0, kNorth), west = s.alongW(a0, kEast), east = s.alongW(a1, kWest);
        const Open in{ 78.2f, y, 7.6f, 1.1f, -1 }, cell{ -13.3f, y, 6.8f, .7f, -1 };
        std::vector<Open> tall;
        for (float a : { 78.6f, 84.0f, 89.4f }) tall.push_back({ a, 8.3f, 11.0f, 1.15f, 0 });
        s.wall(NySkin::Plaster, north, a0, a1, y, top, { in }, 0, kOlive);
        s.wall(NySkin::Plaster, south, a0, a1, y, top, tall, .3f, kOlive, 6);
        s.wall(NySkin::Plaster, west, w0, w1, y, top, {}, 0, kOlive);
        s.partition(NySkin::Plaster, east, .6f, w0, w1, y, top, { cell }, kOlive, kGranDim);
        s.solid(a0 - .6f, a0, w0, w1, y, top); s.solid(a0 - .6f, a1 + .6f, w0, w1, top, top + .4f);
        for (const Open& o : tall) { Open n = o; n.u = 0; const Face f = south.face(o.u); infill(s.fine.at(f.o).glow, f, n, -.28f, Vec3(.62f, .62f, .50f), 6); for (float u : { -.4f, .4f }) slab(s.midAt(f.at(0, 9), NySkin::Ironwork), f, u - .03f, u + .03f, 8.3f, 11.9f, -.27f, -.2f, kIron); for (float h : { 9.2f, 10.1f, 11.0f }) slab(s.midAt(f.at(0, 9), NySkin::Ironwork), f, -1.15f, 1.15f, h - .03f, h + .03f, -.27f, -.21f, kIron); surround(s.midAt(f.at(0, 9), NySkin::Wood), f, n, 0, .2f, 0, .1f, kOakPanel, 6); }
        const Wall* const walls[4] = { &north, &south, &west, &east };
        for (int i = 0; i < 4; ++i) { const bool alongA_ = i < 2; s.dado(NySkin::Wood, *walls[i], alongA_ ? a0 : w0, alongA_ ? a1 : w1, y, y + 3.4f, 1.5f, kOakPanel, i == 0 ? std::vector<Open>{ in } : i == 3 ? std::vector<Open>{ cell } : std::vector<Open>{}); }
        s.doorCase(NySkin::Wood, north.face(in.u), Open{ 0, y, 7.6f, 1.1f, -1 }, .24f, .14f, kOakPanel * 1.3f);
        s.doorCase(NySkin::Wood, east.face(cell.u), Open{ 0, y, 6.8f, .7f, -1 }, .16f, .1f, kOakPanel * 1.3f);
        s.cornice(NySkin::Plaster, a0, a1, w0, w1, top - .8f, { { .05f, 0 }, { .15f, .3f }, { .45f, .55f }, { .5f, .8f } }, kPale);
        s.coffers(NySkin::Plaster, a0, a1, w0, w1, top, 6, 4, .4f, .16f, kPale, kOlive * 1.3f);
        for (int i = 0; i < 2; ++i) { const Vec3 p = s.at(80.5f + 7.0f * (float)i, wm, top - .3f); s.chandelier(p, 3.2f, 1.25f, 10, kBrass, false); s.lamp(p - kUpY * 4.2f, 210, 15); }
        // The public: three rows either side of the aisle, and a bar they may not pass.
        for (int i = 0; i < 3; ++i) for (float w : { -15.0f, -20.3f }) s.pew(s.at(79.9f + 1.05f * (float)i, w, y), kEast, w < -18 ? 2.1f : 1.7f, kOakPanel * 1.4f);
        for (float q : { 0.0f, 1.0f }) { const Vec3 p = s.at(83.3f, q > 0 ? -16.8f : w0 + .05f, y), e = s.at(83.3f, q > 0 ? w1 - .05f : -18.3f, y); s.rail(p, e, .95f, Inner::Rail::Wood, true); }
        for (float w : { -15.0f, -19.3f }) {                 // counsel
            s.table(s.at(85.4f, w, y), kEast, 1.0f, .5f, .76f, kMahogany);
            for (float q : { -.5f, .5f }) s.chair(s.at(84.5f, w + q, y), kEast, kOakPanel, kLeather, true);
            s.papers(s.at(85.4f, w + .3f, y + .765f), .4f, 6); s.books(s.at(85.5f, w - .5f, y + .765f), kEast, 4);
            lathe(s.tinyAt(s.at(85, w), NySkin::Metal), s.at(85.5f, w + .8f, y + .765f), { { .07f, 0 }, { .09f, .05f }, { .06f, .2f }, { .07f, .24f }, { 0, .2f } }, kMilkGlass * .7f, 8);
        }
        judge(east, wm);
        jury();
        // The dock: spikes on three sides, the fourth is the way to the cells.
        const Vec3 d0 = s.at(86.6f, -12.25f, y), d1 = s.at(86.6f, -14.3f, y), d2 = s.at(89.0f, -14.3f, y);
        for (int k = 0; k < 2; ++k) {
            const Vec3 p = k ? d1 : d0, q = k ? d2 : d1, mid = (p + q) * .5f;
            const Face f = Face::between(p, q);
            const float len = length(q - p);
            slab(s.midAt(mid, NySkin::Wood), f, 0, len, 0, 1.1f, -.04f, .04f, kOakPanel * 1.2f); panel(s.midAt(mid, NySkin::Wood), Face(f.at(0, 0, -.04f), -f.n), -len, 0, 0, 1.1f, 0, kOakPanel);
            for (float u = .08f; u < len; u += .16f) lathe(s.tinyAt(mid, NySkin::Ironwork), f.at(u, 1.1f), { { .012f, 0 }, { .012f, .38f }, { .03f, .42f }, { 0, .55f } }, kIron * 1.5f, 4);
            bar(s.tinyAt(mid, NySkin::Ironwork), f, 0, 1.4f, len, 1.4f, .015f, -.015f, .015f, kIron * 1.5f);
            s.solid(f, 0, len, 0, 1.6f, -.08f, .08f, Surface::Wood);
        }
        s.chair(s.at(87.4f, -13.1f, y), kSouth, kOakPanel, kOakPanel);
        s.wallClock(west.face(wm, y), 0, 6.4f, .5f, 10.2f, kOakPanel);
        s.framed(west.face(-14.4f, y), 0, 5.6f, .8f, 1.1f, 2); s.framed(west.face(-20.7f, y), 0, 5.6f, .8f, 1.1f, 2);
        s.seat(s.at(79.05f, -15.0f, y), kEast, "The public benches");
        s.look(s.at(87.6f, -13.3f, y), kSouth, "The dock");
        s.look(s.at(86.6f, -17.2f, y), kEast, "Judge Orme will be back after lunch");
        s.room("Court House, Part I", a0, a1, w0, w1, y, top, .26f, .8f);
    }
    void judge(const Wall& east, float wm) {
        const float a0 = 90.5f, a1 = kCourtA1, hw = 2.8f, up = .51f;
        Mesh& wood = s.midAt(s.at(91.5f, wm, y), NySkin::Wood);
        const Vec3 c = s.at(.5f * (a0 + a1), wm, y);
        bit(wood, Face(c, kWest), 0, .5f * up, 0, hw, .5f * up, .5f * (a1 - a0), kOakPanel);
        s.solid(a0, a1, wm - hw, wm + hw, y, y + up);
        for (int i = 0; i < 2; ++i) { const float h = .17f * (float)(2 - i), w = wm + hw + .3f * (float)i; bit(wood, Face(s.at(92.2f, w + .15f, y), kNorth), 0, .5f * h, 0, .8f, .5f * h, .15f, kOakPanel * 1.2f); s.solid(91.4f, a1, w, w + .3f, y, y + h); }
        const Face f(s.at(a0, wm, y), kWest);                // its front, seen from the floor
        slab(wood, f, -hw, hw, 0, 1.55f, -.6f, 0, kOakPanel * 1.15f); panel(wood, Face(f.at(0, 0, -.6f), kEast), -hw, hw, up, 1.55f, 0, kOakPanel);
        slab(wood, f, -hw - .1f, hw + .1f, 1.55f, 1.66f, -.75f, .14f, kMahogany); slab(wood, f, -hw - .05f, hw + .05f, 0, .2f, 0, .08f, kOakPanel * .7f);
        for (int i = 0; i < 5; ++i) { const float u = -2.2f + 1.1f * (float)i; slab(wood, f, u - .42f, u + .42f, .35f, 1.35f, 0, .04f, kOakPanel * 1.5f); if (i == 2) { disc(s.midAt(f.o, NySkin::GoldLeaf), f, u, .85f, .33f, .08f, kGilt, 16); figure(s.tinyAt(f.o, NySkin::GoldLeaf), f.at(u, .6f, .1f), kWest, .5f, kGilt * .8f, Pose::Scales, 0); } }
        for (float q : { -1.0f, 1.0f }) { slab(wood, f, q * (hw - .15f) - .15f, q * (hw - .15f) + .15f, 0, 1.75f, 0, .1f, kMahogany); }
        s.solid(f, -hw, hw, 0, 1.66f, -.6f, .1f, Surface::Wood);
        // His chair, taller than he is; the wall behind with a canopy and the seal.
        const Vec3 ch = s.at(92.0f, wm, y + up);
        s.chair(ch, kWest, kMahogany, kLeather, true);
        slab(wood, Face(ch + kEast * .26f, kWest), -.36f, .36f, .4f, 1.75f, -.05f, .02f, kLeather); slab(wood, Face(ch + kEast * .26f, kWest), -.42f, .42f, 1.75f, 1.9f, -.07f, .05f, kMahogany);
        s.deskLamp(f.at(1.5f, 1.67f, -.3f), kEast, kLeatherGreen * 2.0f); s.papers(f.at(.2f, 1.67f, -.3f), .1f, 4); s.books(f.at(-1.6f, 1.67f, -.3f), kEast, 4);
        block(s.tinyAt(f.o, NySkin::Wood), f.at(.75f, 1.71f, -.2f), Vec3(.09f, 0, 0), kUpY * .04f, Vec3(0, 0, .05f), kMahogany * 2.0f); rod(s.tinyAt(f.o, NySkin::Wood), f.at(.72f, 1.71f, -.35f), f.at(1.0f, 1.71f, -.35f), .012f, .012f, kPine, 5);
        const Face b = east.face(wm, y);
        Mesh& back = s.midAt(b.at(0, 4), NySkin::Wood);
        for (float q : { -1.0f, 1.0f }) pilaster(back, b, q * 2.1f, .5f, 5.6f, .3f, .24f, kOakPanel * 1.4f, true);
        slab(back, b, -1.75f, 1.75f, .5f, 5.6f, 0, .08f, kLeather * .9f);
        slab(back, b, -2.6f, 2.6f, 5.6f, 6.15f, 0, .55f, kOakPanel * 1.4f); raking(back, b, -2.7f, 2.7f, 6.15f, 7.4f, .22f, 0, .6f, kOakPanel * 1.4f); gable(back, b, -2.5f, 2.5f, 6.15f, 7.3f, .1f, kOakPanel);
        disc(s.midAt(b.o, NySkin::GoldLeaf), b, 0, 3.9f, .75f, .16f, kGilt, 20); ring(s.midAt(b.o, NySkin::GoldLeaf), b, 0, 3.9f, .55f, .62f, .16f, .2f, kBrass * .6f, 20);
        figure(s.midAt(b.o, NySkin::Bronze), b.at(0, 3.4f, .2f), kWest, 1.0f, kBrass * .7f, Pose::Scales, 0);
        text(s.midAt(b.o, NySkin::GoldLeaf), b, 0, 5.74f, .26f, "HEAR THE OTHER SIDE", kGilt, .55f, .58f);
        for (float q : { -1.0f, 1.0f }) {                    // flags of city and state, neither of them real
            const Vec3 p = b.at(q * 3.4f, 0, .5f);
            rod(s.midAt(p, NySkin::Wood), p, p + kUpY * 3.0f, .022f, .02f, kPine, 6); ball(s.midAt(p, NySkin::Metal), p + kUpY * 3.05f, Vec3(.06f, .08f, .06f), kGilt, 4, 7); lathe(s.midAt(p, NySkin::Metal), p, { { .2f, 0 }, { .16f, .06f }, { .03f, .1f } }, kBrass, 10);
            for (int i = 0; i < 5; ++i) for (const Vec3& n : { kWest, kEast }) { const Vec3 u(.04f * (float)(i % 2), 0, q * .1f), a = p + kUpY * 2.8f + Vec3(0, 0, -q * .1f * (float)i), l = p + kUpY * (1.0f + .12f * (float)i) + Vec3(.03f, 0, -q * .085f * (float)i); facing(s.midAt(p, NySkin::Moulded), n, a, a - Vec3(u.x, 0, u.z), l - Vec3(u.x, 0, u.z) - kUpY * -.12f, l, i % 2 ? (q > 0 ? kBlue * 2.0f : kLeatherGreen * 2.2f) : kGilt * .9f); }
        }
        // The clerk under the bench, and the stand for whoever swears.
        s.table(s.at(89.6f, wm + 1.6f, y), kWest, .8f, .4f, .76f, kMahogany); s.typewriter(s.at(89.6f, wm + 1.6f, y + .77f), kEast);
        const Vec3 w = s.at(89.4f, wm - 1.5f, y);
        for (int i = 0; i < 3; ++i) { const Vec3 n = i == 0 ? kWest : i == 1 ? kNorth : kSouth; const Face g(w + n * .55f, n); slab(s.midAt(w, NySkin::Varnished), g, -.55f, .55f, 0, 1.0f, -.05f, 0, kOakPanel * 1.3f); panel(s.midAt(w, NySkin::Varnished), Face(g.at(0, 0, -.05f), -n), -.55f, .55f, 0, 1.0f, 0, kOakPanel); slab(s.midAt(w, NySkin::Varnished), g, -.6f, .6f, 1.0f, 1.07f, -.12f, .05f, kMahogany); s.solid(g, -.55f, .55f, 0, 1.07f, -.08f, .02f, Surface::Wood); }
    }
    void jury() {
        const float a0 = 84.4f, a1 = 88.4f, w0 = -kInWide;
        const Vec3 c = s.at(.5f * (a0 + a1), w0 + .55f, y);
        bit(s.midAt(c, NySkin::Wood), Face(c, kNorth), 0, .1f, 0, 2.0f, .1f, .55f, kOakPanel); s.solid(a0, a1, w0, w0 + 1.1f, y, y + .2f);
        for (int r = 0; r < 2; ++r) for (int i = 0; i < 6; ++i) s.chair(s.at(a0 + .35f + .66f * (float)i, w0 + .45f + 1.0f * (float)r, y + (r ? 0 : .2f)), kNorth, kOakPanel * 1.3f, kLeather);
        const Face f(s.at(.5f * (a0 + a1), w0 + 2.35f, y), kNorth);
        slab(s.midAt(f.o, NySkin::Wood), f, -2.0f, 2.0f, 0, .9f, -.08f, 0, kOakPanel * 1.2f); panel(s.midAt(f.o, NySkin::Wood), Face(f.at(0, 0, -.08f), kSouth), -2, 2, 0, .9f, 0, kOakPanel);
        slab(s.midAt(f.o, NySkin::Varnished), f, -2.05f, 2.05f, .9f, .98f, -.16f, .06f, kMahogany);
        for (int i = 0; i < 4; ++i) slab(s.tinyAt(f.o, NySkin::Wood), f, -1.9f + .98f * (float)i, -1.04f + .98f * (float)i, .15f, .78f, 0, .03f, kOakPanel * 1.6f);
        s.solid(f, -2, 2, 0, .98f, -.08f, 0, Surface::Wood);
        s.seat(s.at(87.0f, w0 + 1.95f, y), kNorth, "Juror number nine");
    }

    void library() {
        const float a0 = kMidA + kRound + .6f, a1 = kLibraryA1, w = kRound, top = 10.6f;
        s.boards(a0, a1, -w, w, y + .014f, .5f, kPine * .6f, false);
        s.floor(NySkin::Granite, a0 - .6f, a0, -1.7f, 1.7f, y + .014f, kGranDim);
        const Wall west = s.alongW(a0 + .012f, kEast), east = s.alongW(a1, kWest), north = s.alongA(w, kSouth), south = s.alongA(-w, kNorth);
        const Open in{ 0, y, 7.7f, 1.7f, 0 }, cells{ 98.6f, y, 6.8f, .7f, -1 };
        const Vec3 paper(.16f, .22f, .17f);
        s.wall(NySkin::Plaster, west, -w, w, y, top, { in }, 0, paper, 6); s.wall(NySkin::Plaster, east, -w, w, y, top, {}, 0, paper); s.wall(NySkin::Plaster, north, a0, a1, y, top, {}, 0, paper);
        s.partition(NySkin::Plaster, south, .6f, a0, a1, y, top, { cells }, paper, kGranDim);
        s.doorCase(NySkin::Varnished, west.face(0), in, .3f, .14f, kWalnut * 1.4f); s.doorCase(NySkin::Varnished, south.face(cells.u), Open{ 0, y, 6.8f, .7f, -1 }, .16f, .1f, kWalnut * 1.4f);
        s.coffers(NySkin::Varnished, a0, a1, -w, w, top, 3, 5, .3f, .13f, kWalnut * 1.3f, kPale * .8f);
        s.cornice(NySkin::Varnished, a0, a1, -w, w, top - .6f, { { .05f, 0 }, { .2f, .3f }, { .3f, .6f } }, kWalnut * 1.3f);
        // Books to twice a man's height, a brass rail and the ladder that runs on it.
        auto shelf = [&](const Wall& wl, float t, float hw, float h) { const Face f = wl.face(t, y); s.bookcase(f, -hw, hw, 0, h, kWalnut * 1.5f); s.solid(f, -hw, hw, 0, h, 0, .36f, Surface::Wood); };
        shelf(north, 101.8f, 5.2f, 4.2f);
        shelf(south, 103.6f, 3.6f, 4.2f);
        for (float q : { -1.0f, 1.0f }) { shelf(west, q * 6.9f, 3.6f, 3.3f); shelf(east, q * 7.4f, 3.4f, 3.8f); }
        const Vec3 l0 = north.on(103.2f, y, 1.25f), l1 = north.on(103.2f, y + 3.7f, .45f), x(.24f, 0, 0);
        for (float q : { -1.0f, 1.0f }) rod(s.midAt(l0, NySkin::Softwood), l0 + x * q, l1 + x * q, .03f, .03f, kPine, 5);
        for (int i = 1; i < 11; ++i) { const Vec3 c = lerp(l0, l1, (float)i / 11.0f); rod(s.tinyAt(l0, NySkin::Softwood), c - x, c + x, .018f, .018f, kPine, 4); }
        rod(s.midAt(l0, NySkin::Bronze), north.on(96.8f, y + 3.55f, .48f), north.on(106.8f, y + 3.55f, .48f), .02f, .02f, kBrass, 5);
        // The fire, with the founder over it.
        const Face f = east.face(0, y);
        Mesh& st = s.midAt(f.o, S);
        for (float q : { -1.0f, 1.0f }) { slab(st, f, q * 1.25f - .3f, q * 1.25f + .3f, 0, 1.5f, 0, .5f, kGreenStone * 1.6f); lathe(st, f.at(q * 1.25f, 0, .62f), { { .16f, 0 }, { .16f, .1f }, { .1f, .15f }, { .1f, 1.3f }, { .17f, 1.5f } }, kPale, 8); }
        slab(st, f, -1.75f, 1.75f, 1.5f, 1.8f, 0, .8f, kPale); slab(st, f, -.95f, .95f, 1.2f, 1.5f, 0, .5f, kGreenStone * 1.6f); panel(st, f, -.95f, .95f, 0, 1.2f, .03f, Vec3(.03f, .025f, .02f)); slab(st, f, -1.7f, 1.7f, 0, .06f, .5f, 1.3f, kGranDim);
        for (int i = 0; i < 3; ++i) rod(s.tinyAt(f.o, NySkin::Varnished), f.at(-.5f + .1f * (float)i, .16f + .1f * (float)i, .2f + .08f * (float)i), f.at(.5f - .12f * (float)i, .18f + .08f * (float)i, .3f - .06f * (float)i), .07f, .06f, kWalnut * .6f, 6);
        for (int i = 0; i < 5; ++i) lathe(s.mid.at(f.o).glow, f.at(-.36f + .18f * (float)i, .25f, .26f), { { .07f, 0 }, { .09f, .1f }, { 0, .3f + .12f * (float)(i % 3) } }, Vec3(.95f, .45f, .10f), 5);
        s.solid(f, -1.6f, 1.6f, 0, 1.8f, 0, .75f);
        s.lamp(f.at(0, .8f, 1.6f), 60, 7, Vec3(1.0f, .55f, .25f));
        s.framed(f, 0, 3.5f, 1.0f, 1.3f, 2); s.wallClock(f, 0, 5.35f, .3f, 4.4f, kWalnut);
        for (float q : { -1.0f, 1.0f }) {
            const Vec3 t = s.at(101.8f, q * 5.4f, y);
            s.table(t, kNorth, 2.6f, .65f, .78f, kMahogany);
            for (int i = 0; i < 3; ++i) { const float u = -1.7f + 1.7f * (float)i; for (float e : { -1.0f, 1.0f }) if (i != 1 || e * q > 0) s.chair(t + Vec3(u, 0, e * 1.05f), kSouth * e, kWalnut * 1.4f, kLeatherGreen, true); }
            for (float u : { -1.2f, 1.2f }) s.deskLamp(t + Vec3(u, .79f, 0), kNorth, kLeatherGreen * 2.0f);
            s.books(t + Vec3(.2f, .79f, .2f), kNorth, 5); s.papers(t + Vec3(-.4f, .785f, -.2f), .5f, 4); s.books(t + Vec3(1.9f, .79f, -.25f), kSouth, 3);
            const Vec3 p = s.at(101.8f, q * 5.4f, top - .3f); s.chandelier(p, 2.3f, .9f, 8, kBrass, false); s.lamp(p - kUpY * 3.2f, 130, 12);
        }
        s.sofa(s.at(104.6f, 2.3f, y), kSouth, .85f, kLeather); s.sofa(s.at(104.6f, -2.3f, y), kNorth, .85f, kLeather);
        s.seat(s.at(104.6f, 1.5f, y), kSouth, "The sofa by the fire"); s.carpet(102.2f, 105.9f, -1.6f, 1.6f, y + .03f, kLeather * 1.4f, kGilt * .7f);
        const Vec3 gl = s.at(97.6f, 3.2f, y);
        lathe(s.midAt(gl, NySkin::Wood), gl, { { .3f, 0 }, { .06f, .1f }, { .06f, .6f }, { .42f, .74f }, { .42f, .8f } }, kWalnut * 1.4f, 10); ball(s.midAt(gl, NySkin::Plaster), gl + kUpY * 1.0f, Vec3(.36f, .36f, .36f), Vec3(.40f, .36f, .24f), 8, 12); s.out.solid(gl + kUpY * .7f, Vec3(.42f, .7f, .42f), Surface::Wood);
        s.look(s.at(103.2f, 9.2f, y), kNorth, "County reports, 1788 to last Tuesday");
        s.room("Court House, law library", a0, a1, -w, w, y, top, .24f, .85f);
    }
};
} // namespace

void courthouseRooms(const NewYork& city, NyDetail& out) {
    {
        Inner s(city, NySite::Courthouse, out, 60, 16, 12);
        s.mid = NyPatches(12, 16);
        Bench b{ s };
        b.vestibule();
        b.rotunda();
        s.done();
    }
    {
        Inner s(city, NySite::Courthouse, out, 40, 14, 12);
        s.mid = NyPatches(9, 14);
        s.tiny = NyPatches(8, 12);           // books and papers: a patch to a desk or two
        Bench b{ s };
        b.courtroom();
        b.library();
        courtOffices(s);
        courtUpstairs(s);
        s.done();
    }
}

} // namespace nyb
} // namespace pm
