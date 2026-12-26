// Inside Harlan Terminal. A hall under a painted sky, galleries on both long
// sides at the height the street windows start, a pair of stairs up to them at
// the far end and the gates between the stairs. Behind: the gate concourse, the
// waiting room, three tracks with two trains in. Below the hall: the Oyster Rooms.
#include "NyHallsA.h"
#include "NyHallsAKit.h"
#include <algorithm>

namespace pm { namespace nya {
using namespace nymesh;
namespace {
const Vec3 kUp(0, 1, 0), kPinkStone(.50f, .40f, .33f), kBuff(.58f, .50f, .37f), kNight(.045f, .125f, .135f), kTile(.56f, .47f, .32f);

// The hall: its middle, the arcades either side, the outer walls, the floors.
struct Lay {
    float mid, l, r, a, b;
    float v0 = 16.5f, vault = 24.6f, bal = 77.0f, v1 = 84.0f;
    float slab = 5.0f, up = 5.6f, spring = 19.6f, rise = 14.0f;
    float bay(int i) const { return 14.8f + 13.867f * ((float)i + .5f); }     // the street windows' middles
};
const float kReach = 5.2f;                         // half an arcade arch
const float kStairU = 15.2f, kStairW = 7.0f;       // from the middle, and how wide
const Box3 kDown{ 2.6f, 5.8f, -5.2f, 0, 58.0f, 67.6f };              // the stair to the Oyster Rooms
const Box3 kAnte{ 2.6f, 7.6f, -5.2f, -2.2f, 50.0f, 58.0f }, kOyster{ 8.6f, 39.6f, -5.2f, -.7f, 30.4f, 55.2f };
const float kTrack[3] = { 29.6f, 41.1f, 52.6f }, kPit = 3.5f, kRail = -1.15f;    // left edges of the track pits

Vec3 sky(const Inside& h, const Lay& k, float t, float v, float in = 0) {
    const float half = k.r - k.mid;
    return h.at(k.mid - std::cos(PI * t) * (half - in), k.spring + std::sin(PI * t) * (k.rise - in), v);
}

// ------------------------------------------------------------- the ceiling ---
void ceiling(Inside& h, const Lay& k) {
    const int seg = 24, run = 9;
    const float dv = (k.v1 - k.vault) / (float)run;
    for (int j = 0; j < run; ++j) {
        const float v = k.vault + dv * (float)j;
        SimpleMeshData& m = h.shell(k.mid, v).of(NySkin::Plaster);
        for (int i = 0; i < seg; ++i) {
            const float a = (float)i / seg, b = (float)(i + 1) / seg, high = std::sin(PI * .5f * (a + b));
            const Vec3 c = lerp(Vec3(.10f, .20f, .18f), kNight, high);
            facing(m, h.at(k.mid, k.spring + 1, v) - sky(h, k, .5f * (a + b), v), sky(h, k, a, v), sky(h, k, b, v), sky(h, k, b, v + dv), sky(h, k, a, v + dv), c);
        }
    }
    // Two gold circles across the sky and one along it, as on a globe.
    for (float t : { .30f, .50f, .70f }) for (int j = 0; j < 30; ++j) {
        const float v = lerpf(k.vault, k.v1, (float)j / 30.0f), e = lerpf(k.vault, k.v1, (float)(j + 1) / 30.0f);
        beam(h.form(k.mid, v).of(NySkin::GoldLeaf), sky(h, k, t, v, .06f), sky(h, k, t, e, .06f), t == .5f ? .05f : .025f, kGold);
    }
    for (float f : { .25f, .5f, .75f }) for (int i = 1; i < seg - 1; ++i) {
        const float v = lerpf(k.vault, k.v1, f);
        beam(h.form(k.mid, v).of(NySkin::GoldLeaf), sky(h, k, (float)i / seg, v, .06f), sky(h, k, (float)(i + 1) / seg, v, .06f), .025f, kGold);
    }
    auto star = [&](float t, float v, float size, bool lit) {
        const Vec3 c = sky(h, k, t, v, .10f), n = normalize(h.at(k.mid, k.spring - 4, v) - c), x = h.p.in, y = cross(n, x);
        NyPart& q = h.form(k.mid, v);
        SimpleMeshData& m = lit ? q.glow : q.of(NySkin::Metal);
        for (int e = 0; e < 4; ++e) {
            const Vec3 d = e == 0 ? x : e == 1 ? y : e == 2 ? -x : -y, w = e & 1 ? x : y;
            tri(m, n, c + d * size, c + w * (.24f * size), c - w * (.24f * size), lit ? Vec3(.75f, .72f, .60f) : kGold * 1.3f);
        }
    };
    // Constellations of the city's own: a heron, a ferry, a lantern, a ladder, a key.
    static const char* figure_[5] = { "0412223544 2241 3557 2214", "0131415171 2133534231", "1030313313103 2324 1333", "00066066 0262 0464", "0040 4051504140 1012 2023" };
    for (int f = 0; f < 5; ++f) {
        const float t0 = f & 1 ? .54f : .20f, v0 = k.vault + 4.5f + 10.6f * (float)f;
        Vec3 last;
        bool pen = false;
        for (const char* c = figure_[f]; *c; ) {
            if (*c == ' ' || !c[1]) { pen = false; ++c; continue; }
            const float t = t0 + .040f * (float)(c[1] - '0'), v = v0 + 1.55f * (float)(c[0] - '0');
            const Vec3 q = sky(h, k, t, v, .09f);
            if (v < k.v1 - .5f && t < .95f) {
                if (pen) beam(h.form(k.mid, v).of(NySkin::GoldLeaf), last, q, .028f, kGold * 1.15f);
                star(t, v, .42f, true);
                last = q; pen = true;
            }
            c += 2;
        }
    }
    for (int i = 0; i < 170; ++i) star(.05f + .90f * h.s.rnd(), k.vault + .6f + (k.v1 - k.vault - 1.2f) * h.s.rnd(), .10f + .16f * h.s.rnd() * h.s.rnd(), i % 6 == 0);
    // Over the entrance the ceiling is level, and the end of the vault stands on it.
    const Box3 porch{ k.l, k.r, 0, 0, k.v0, k.vault };
    coffers(h, h.shell(k.mid, k.v0), porch, k.spring, 12, 3, .5f, .6f, kBuff, kNight * 1.6f, true);
    const Face end = h.p.back(0, 2 * k.mid, k.vault);
    const Arch a{ k.mid, k.r - k.mid, k.spring, k.spring, k.rise };
    archSheet(h.shell(k.mid, k.vault).of(NySkin::Plaster), end, a, 0, kBuff, seg);
    archRing(h.form(k.mid, k.vault).of(NySkin::Plaster), end, { a.cx, a.half - 1.0f, a.foot, a.spring, a.rise - 1.0f }, 1.0f, 0, .35f, kBuff * 1.1f, seg);
    archRing(h.form(k.mid, k.vault).of(NySkin::GoldLeaf), end, { a.cx, a.half - 1.3f, a.foot, a.spring, a.rise - 1.3f }, .16f, 0, .12f, kGold, seg);
    // On it a great wheel with wings: the railway's badge.
    SimpleMeshData& gold = h.form(k.mid, k.vault).of(NySkin::Metal);
    const Vec3 hub = end.at(k.mid, k.spring + 5.6f, .12f);
    for (int i = 0; i < 24; ++i) {
        const float t0 = TWO_PI * (float)i / 24.0f, t1 = TWO_PI * (float)(i + 1) / 24.0f;
        auto d = [&](float t) { return end.r * std::cos(t) + kUp * std::sin(t); };
        beam(gold, hub + d(t0) * 2.3f, hub + d(t1) * 2.3f, .16f, kGold);
        if (i % 3 == 0) beam(gold, hub + d(t0) * .4f, hub + d(t0) * 2.2f, .08f, kGold);
    }
    rod(gold, hub - end.n * .1f, hub + end.n * .2f, .5f, .4f, kGold, 16);
    for (float e : { -1.0f, 1.0f }) for (int i = 0; i < 7; ++i) {
        const Vec3 d = normalize(end.r * e + kUp * (.10f + .13f * (float)i));
        block(gold, hub + d * (2.6f + 2.6f - .16f * (float)i) + kUp * (.12f * (float)i), d * (2.7f - .22f * (float)i), cross(d, end.n) * .13f, end.n * .04f, kGold * (i & 1 ? .85f : 1.05f));
    }
}

// Ways the company runs, painted on the wall over the gates.
void map(Inside& h, const Lay& k) {
    const Face f = h.p.front(0, 2 * k.mid, k.v1);
    const Arch a{ k.mid, k.r - k.mid, 13.6f, k.spring, k.rise };
    const Vec3 land(.50f, .43f, .28f), water(.12f, .24f, .26f);
    archSheet(h.shell(k.mid, k.v1 - 1).of(NySkin::Plaster), f, a, 0, land, 26);
    NyPart& q = h.form(k.mid, k.v1 - 1);
    SimpleMeshData &c = q.of(NySkin::Plaster), &g = q.of(NySkin::Metal);
    // The river widening to the sound, the island between.
    auto inside = [&](float x, float y) { const float lim = y < a.spring ? 1.0f : std::sqrt(std::max(0.0f, 1.0f - sq((y - a.spring) / a.rise))); return clampf(x, a.cx - a.half * lim + .1f, a.cx + a.half * lim - .1f); };
    const int n = 26;
    for (int i = 0; i < n; ++i) {
        const float y0 = 13.7f + 19.3f * (float)i / n, y1 = 13.7f + 19.3f * (float)(i + 1) / n;
        auto bank = [&](float y, float side) { const float w = 1.0f + .16f * (33.0f - y); return a.cx + 2.6f * std::sin(.33f * y) + .5f * std::sin(1.3f * y) + side * w; };
        facing(c, f.n, f.at(inside(bank(y0, -1), y0), y0, .03f), f.at(inside(bank(y0, 1.6f), y0), y0, .03f), f.at(inside(bank(y1, 1.6f), y1), y1, .03f), f.at(inside(bank(y1, -1), y1), y1, .03f), water);
        for (float s : { -1.0f, 1.6f }) beam(g, f.at(inside(bank(y0, s), y0), y0, .05f), f.at(inside(bank(y1, s), y1), y1, .05f), .03f, kGold * .8f);
    }
    // Lines fan out from one town; each is a walk of short straight runs.
    static const Vec3 ink[6] = { { .42f, .06f, .04f }, { .06f, .10f, .26f }, { .10f, .22f, .10f }, { .42f, .06f, .04f }, { .35f, .20f, .04f }, { .06f, .10f, .26f } };
    const Vec3 home = f.at(a.cx + 1.2f, 15.6f, .07f);
    for (int l = 0; l < 6; ++l) {
        float t = PI * (.08f + .168f * (float)l), x = a.cx + 1.2f, y = 15.6f;
        Vec3 last = home;
        for (int i = 0; i < 9; ++i) {
            t += .30f * (h.s.rnd() - .5f);
            const float nx = x + 2.1f * std::cos(t), ny = y + 2.1f * std::sin(t);
            if (std::fabs(inside(nx, ny) - nx) > .01f || ny > 32.0f || ny < 14.2f) break;
            x = nx; y = ny;
            const Vec3 at_ = f.at(x, y, .07f);
            beam(c, last, at_, .055f, ink[l]);
            rod(g, at_, at_ + f.n * .05f, .17f, .17f, kGold * 1.2f, 8);
            last = at_;
        }
    }
    rod(g, home, home + f.n * .10f, .5f, .42f, kGold * 1.3f, 16);
    print(g, f, a.cx - .5f * textWidth("HARLAN AND NORTHERN LINES", .62f), 14.2f, .62f, "HARLAN AND NORTHERN LINES", .06f, kGold * .9f);
}

// Departures: a black board of eight rows and five columns in white and amber.
void board(Inside& h, const Lay& k) {
    const Face f = h.p.front(0, 2 * k.mid, k.v1);
    NyPart& q = h.form(k.mid, k.v1 - 1);
    const float x0 = k.mid - 10.4f, x1 = k.mid + 10.4f, y0 = 8.6f, y1 = 13.1f;
    bar(q.of(NySkin::Bronze), f, x0 - .3f, x1 + .3f, y0 - .3f, y1 + .3f, 0, .30f, kBronze, 0);
    bar(q.of(NySkin::Enamel), f, x0, x1, y0, y1, .30f, .34f, kBlack, 0);
    print(q.glow, f, x0 + .3f, y1 - .62f, .40f, "TIME", .35f, Vec3(.62f, .60f, .52f));
    print(q.glow, f, x0 + 4.0f, y1 - .62f, .40f, "TO", .35f, Vec3(.62f, .60f, .52f));
    print(q.glow, f, x0 + 13.6f, y1 - .62f, .40f, "TRACK", .35f, Vec3(.62f, .60f, .52f));
    print(q.glow, f, x0 + 16.6f, y1 - .62f, .40f, "REMARKS", .35f, Vec3(.62f, .60f, .52f));
    static const char* rows[7][4] = {
        { "10 15", "HAVERFORD LOCAL", "1", "BOARDING" }, { "10 22", "PELL RIVER", "3", "ON TIME" }, { "10 40", "ALDERSEY JUNCTION", "2", "LATE 5" }, { "10 48", "NORTH SOUND", "1", "ON TIME" },
        { "11 05", "MERIDIAN EXPRESS", "3", "ON TIME" }, { "11 20", "WICKHAM FALLS", "2", "ON TIME" }, { "11 32", "LAKE MARCY", "1", "ON TIME" } };
    for (int i = 0; i < 7; ++i) {
        const float y = y1 - 1.18f - .53f * (float)i;
        panel(q.of(NySkin::Metal), f, x0 + .15f, x1 - .15f, y - .09f, y + .39f, .345f, i & 1 ? Vec3(.05f, .05f, .055f) : Vec3(.075f, .075f, .08f));
        const Vec3 amber(.80f, .50f, .10f);
        for (int c = 0; c < 4; ++c) print(q.glow, f, x0 + (c == 0 ? .3f : c == 1 ? 4.0f : c == 2 ? 14.3f : 16.6f), y, .31f, rows[i][c], .355f, c == 3 && i ? Vec3(.45f, .60f, .35f) : amber);
    }
    dial(q.of(NySkin::Bronze), q.glow, f.at(x0 - 2.2f, .5f * (y0 + y1), .1f), f.r, f.n, 1.25f, kBrass);
    dial(q.of(NySkin::Bronze), q.glow, f.at(x1 + 2.2f, .5f * (y0 + y1), .1f), f.r, f.n, 1.25f, kBrass);
}

// ------------------------------------------------------------ hall's walls ---
void arcades(Inside& h, const Lay& k) {
    const float V = 200, wall = .9f;
    for (float e : { -1.0f, 1.0f }) {
        const float u = e < 0 ? k.l : k.r;
        // f looks into the hall, g into the gallery, o is the street wall's inner face.
        const Face f = e < 0 ? h.p.right(u, 0, V) : h.p.left(u, 0, V), g = e < 0 ? h.p.left(u - wall, 0, V) : h.p.right(u + wall, 0, V);
        const Face o = e < 0 ? h.p.right(k.a, 0, V) : h.p.left(k.b, 0, V);
        auto along_ = [&](float v, bool left) { return left ? v : V - v; };
        for (int i = 0; i < 5; ++i) {
            const float c = k.bay(i), v0 = i ? c - 6.9335f : k.v0, v1 = i < 4 ? c + 6.9335f : k.v1;
            NyPart& q = h.form(u, c);
            SimpleMeshData& stone = q.of(NySkin::Stone);
            for (int side = 0; side < 3; ++side) {
                const Face& w = side == 0 ? f : side == 1 ? g : o;
                const bool left = (e < 0) == (side != 1);
                const float x = along_(c, left), a = std::min(along_(v0, left), along_(v1, left)), b = std::max(along_(v0, left), along_(v1, left));
                if (side == 2) {                                   // to the street: the window, its sill at 1.4 m
                    const Arch win{ x, 4.0f, 7.0f, 13.2f, 4.0f };
                    panel(q.of(NySkin::Plaster), w, a, b, k.up, win.foot, 0, kBuff);
                    archWall(q.of(NySkin::Plaster), w, a, b, 18.6f, win, 0, .3f, kBuff, 12);
                    archBars(q.of(NySkin::Bronze), w, win, 4, 3.4f, .09f, -.3f, -.12f, kBronze);
                    archBars(h.thing(u, c).of(NySkin::Bronze), w, win, 8, 1.7f, .03f, -.3f, -.2f, kBronze);
                    archRing(stone, w, win, .4f, 0, .12f, kLime, 12);
                    continue;
                }
                const Arch big{ x, kReach, k.up, 12.6f, kReach };
                archWall(stone, w, a, b, k.spring, big, 0, side ? .02f : wall, kLime, 16);
                holed(stone, w, a, b, 0, k.up, { { x - kReach, x + kReach, 0, k.slab } }, 0, kLime);
                archRing(stone, w, { x, kReach, k.up, 12.6f, kReach }, .5f, 0, side ? .1f : .22f, kLime * 1.06f, 16);
                if (side) continue;
                reveal(stone, w, { x - kReach, x + kReach, 0, k.slab }, wall, kLime * .94f);
                block(stone, w.at(x, 17.9f, .25f), w.r * .5f, kUp * .85f, w.n * .32f, kLime * 1.05f);
                bar(stone, w, x - kReach, x + kReach, k.slab, k.up, 0, .20f, kLime * 1.03f);
                for (int j = 0; j < 9; ++j) bar(q.of(NySkin::GoldLeaf), w, x - kReach + 1.18f * (float)j + .3f, x - kReach + 1.18f * (float)j + .7f, k.slab + .14f, k.up - .14f, .20f, .24f, kGold * .8f);
            }
        }
        // Between arches: a flat pilaster, a medallion, a pair of globes low down.
        for (int i = 0; i <= 5; ++i) {
            const float v = i == 0 ? k.v0 + .0f : i == 5 ? k.v1 - .8f : k.bay(i) - 6.9335f, x = along_(v, e < 0);
            if (i == 0) continue;
            NyPart& q = h.form(u, v);
            const float w = i == 5 ? .7f : 1.15f;
            bar(q.of(NySkin::Stone), f, x - w, x + w, 0, k.spring - 1.2f, 0, .28f, kLime * 1.04f, kNoFoot);
            bar(q.of(NySkin::Granite), f, x - w - .12f, x + w + .12f, 0, 1.3f, 0, .42f, kGranite * 1.3f, kNoFoot);
            moulding(q.of(NySkin::Stone), f, x - w, x + w, k.spring - 2.3f, { { .28f, 0 }, { .42f, .1f }, { .34f, .25f }, { .60f, .9f }, { .64f, 1.1f }, { .2f, 1.1f } }, kLime * 1.05f);
            if (i == 5) continue;
            rod(q.of(NySkin::Bronze), f.at(x, 14.4f, .28f), f.at(x, 14.4f, .40f), .72f, .66f, kBronze, 18);
            rod(q.of(NySkin::GoldLeaf), f.at(x, 14.4f, .40f), f.at(x, 14.4f, .46f), .40f, .36f, kGold, 14);
            for (float d : { -.6f, .6f }) sconce(h, f.moved(0, .28f), x + d, 3.5f, 1.3f, Light::Globe);
            h.s.solid(std::min(u, u - e * -wall), std::max(u, u - e * -wall), 0, k.spring, v - 1.73f, v + 1.73f);
        }
        h.s.solid(std::min(u, u + e * wall), std::max(u, u + e * wall), 0, k.spring, k.bay(4) + kReach, k.v1);
        // One cornice the length of the hall, with lamps lying behind it.
        const float a0 = std::min(along_(k.v0, e < 0), along_(k.v1, e < 0)), a1 = std::max(along_(k.v0, e < 0), along_(k.v1, e < 0));
        for (int i = 0; i < 2; ++i) {
            const float x0 = lerpf(a0, a1, .5f * (float)i), x1 = lerpf(a0, a1, .5f * (float)(i + 1));
            moulding(h.form(u, k.v0 + 30 * (float)i).of(NySkin::Stone), f, x0, x1, k.spring - 1.2f, cornice(1.2f, .9f), kLime * 1.05f, i ? 0 : -1, i ? -1 : 0);
            dentils(h.thing(u, k.v0 + 30 * (float)i).of(NySkin::Stone), f, x0, x1, k.spring - 1.0f, .3f, .34f, .5f, 0, .40f, kLime);
        }
    }
}

void street(Inside& h, const Lay& k) {
    // The inner face of the front: three doorways below, the great arches over them.
    const Face f = h.p.back(0, 2 * k.mid, k.v0);
    NyPart& q = h.shell(k.mid, k.v0);
    SimpleMeshData& stone = q.of(NySkin::Stone);
    std::vector<Gap> gaps;
    for (int i = 0; i < 3; ++i) {
        const float c = k.mid + 16.0f * (float)(1 - i), x[6] = { -4.35f, -1.8f, -1.1f, 1.1f, 1.8f, 4.35f };
        for (int j = 0; j < 3; ++j) { gaps.push_back({ c + x[2 * j], c + x[2 * j + 1], 0, 4.4f }); reveal(stone, f, gaps.back(), .2f, kLime * .94f); casing(q.of(NySkin::Bronze), f, gaps.back(), .16f, .06f, kBronze); }
        const Arch a{ c, 4.35f, 6.1f, 13.6f, 4.35f };
        const float x0 = i == 2 ? 2 * k.mid - k.b : c - 8, x1 = i == 0 ? 2 * k.mid - k.a : c + 8;
        archWall(stone, f, x0, x1, k.spring, a, 0, .2f, kLime, 24);
        archRing(stone, f, a, .6f, 0, .2f, kLime * 1.06f, 24);
        archBars(h.form(k.mid, k.v0).of(NySkin::Bronze), f, a, 4, 100, .14f, -.2f, 0, kBronze);
        archBars(h.form(k.mid, k.v0).of(NySkin::Bronze), f, a, 8, 1.35f, .035f, -.2f, -.1f, kBronze);
    }
    holed(stone, f, 2 * k.mid - k.b, 2 * k.mid - k.a, 0, 6.1f, gaps, 0, kLime);
    for (int i = 0; i < 3; ++i) { const float c = k.mid + 16.0f * (float)(i - 1); flat(h, stone, c - 4.35f, c + 4.35f, 14.8f, k.v0, .03f, true, kGranite * 1.2f); }
    // Posts that carry the front gallery, in pairs.
    for (float e : { -1.0f, 1.0f }) for (float d : { 7.1f, 9.0f }) {
        column(h.form(k.mid, 22).of(NySkin::Stone), h.at(k.mid + e * d, 0, 22.3f), k.slab, .34f, Capital::Ionic, kPinkStone * 1.1f, 10);
        h.s.solid(k.mid + e * d - .36f, k.mid + e * d + .36f, 0, k.slab, 21.94f, 22.66f);
    }
    for (int i = 0; i < 3; ++i) pendant(h, h.at(k.mid + 16.0f * (float)(i - 1), k.slab, 19.6f), 1.0f, .42f, Light::Dish, 150);
}

void galleries(Inside& h, Inside& cafe, const Lay& k) {
    SimpleMeshData* m = nullptr;
    // Four slabs in a ring; their undersides are the ceilings of the passages.
    struct S { float u0, u1, v0, v1; };
    const S ring[4] = { { k.a, k.b, k.v0, 23.2f }, { k.a, k.b, k.bal, k.v1 }, { k.a, k.l, 23.2f, k.bal }, { k.r, k.b, 23.2f, k.bal } };
    for (const S& q : ring) {
        h.s.solid(q.u0, q.u1, k.slab, k.up, q.v0, q.v1);
        const Box3 b{ q.u0, q.u1, 0, 0, q.v0, q.v1 };
        m = &h.form(.5f * (q.u0 + q.u1), .5f * (q.v0 + q.v1)).of(NySkin::Terrazzo);
        tiles(h, *m, b, k.up + .02f, 1.25f, {}, [](int i, int j, int, int) { return (i + j) & 1 ? kMarble * .78f : kPinkStone; });
        const int nu = std::max(2, (int)((q.u1 - q.u0) / 3.4f)), nv = std::max(2, (int)((q.v1 - q.v0) / 3.4f));
        coffers(h, h.form(.5f * (q.u0 + q.u1), .5f * (q.v0 + q.v1)), b, k.slab - .30f, nu, nv, .4f, .26f, kBuff, kBuff * .75f, false);
    }
    for (int i = 0; i < 2; ++i) {                                  // the edges of the two that cross the hall
        const Face f = i ? h.p.front(k.l, k.r, k.bal) : h.p.back(k.l, k.r, 23.2f);
        bar(h.form(k.mid, i ? k.bal : 23.0f).of(NySkin::Stone), f, 0, f.len, k.slab - .30f, k.up + .02f, 0, .12f, kLime * 1.03f);
        for (int j = 0; j < 30; ++j) bar(h.form(k.mid, i ? k.bal : 23.0f).of(NySkin::GoldLeaf), f, .4f + 1.3f * (float)j, .85f + 1.3f * (float)j, k.slab - .02f, k.up - .14f, .12f, .16f, kGold * .8f);
    }
    // Ceilings of the galleries themselves, level, under the side roofs.
    for (float e : { -1.0f, 1.0f }) {
        const Box3 b{ e < 0 ? k.a : k.r + .9f, e < 0 ? k.l - .9f : k.b, 0, 0, k.v0, k.v1 };
        coffers(h, h.shell(e < 0 ? k.a : k.b, .5f * (k.v0 + k.v1)), b, 18.6f, 3, 20, .5f, .4f, kBuff, kBuff * .8f, false);
        const Face end = inner(h.p, b, 2);
        panel(h.shell(b.u0, k.v1).of(NySkin::Plaster), end, 0, end.len, 13.6f, 18.6f, 0, kBuff);
        const float rail = e < 0 ? k.l - .30f : k.r + .30f;
        for (int i = 0; i < 5; ++i) railing(h, h.at(rail, k.up, i ? k.bay(i) - kReach : 23.1f), h.at(rail, k.up, i < 4 ? k.bay(i) + kReach : k.bal), 1.05f, Rail::Marble);
        for (int i = 0; i < 5; i += 2) pendant(h, h.at(.5f * (b.u0 + b.u1), 18.6f, k.bay(i)), 7.4f, .85f, Light::Rings, 190);
    }
    railing(h, h.at(k.l, k.up, 23.1f), h.at(k.r, k.up, 23.1f), 1.05f, Rail::Marble);
    const float in = kStairU - .5f * kStairW, out = kStairU + .5f * kStairW;
    railing(h, h.at(k.mid - in, k.up, k.bal + .1f), h.at(k.mid + in, k.up, k.bal + .1f), 1.05f, Rail::Marble);
    for (float e : { -1.0f, 1.0f }) railing(h, h.at(k.mid + e * out, k.up, k.bal + .1f), h.at(k.mid + e * (kStairU + 4.65f), k.up, k.bal + .1f), 1.05f, Rail::Marble);
    // The two stairs, broad and slow, a newel with a lamp at each foot.
    for (float e : { -1.0f, 1.0f }) {
        const float u = k.mid + e * kStairU, tread = .352f, foot = k.bal - 33 * tread;
        flight(h, h.form(u, 70).of(NySkin::Marble), h.stand(u, 0, foot, kToBack), kStairW, k.up, 33, tread, 0, kMarble * .95f, kMarble * .75f);
        for (float d : { -1.0f, 1.0f }) {
            const float x = u + d * (.5f * kStairW - .22f);
            railing(h, h.at(x, .1f, foot + .3f), h.at(x, k.up, k.bal), .95f, Rail::Marble);
            SimpleMeshData& post = h.thing(x, foot).of(NySkin::Stone);
            h.s.box(post, x - .32f, x + .32f, 0, 1.35f, foot - .32f, foot + .32f, kMarble);
            h.s.box(post, x - .40f, x + .40f, 1.35f, 1.47f, foot - .40f, foot + .40f, kMarble * 1.08f);
            h.s.solid(x - .32f, x + .32f, 0, 1.47f, foot - .32f, foot + .32f);
            rod(h.thing(x, foot).of(NySkin::Bronze), h.at(x, 1.47f, foot), h.at(x, 2.5f, foot), .07f, .05f, kBronze, 8);
            ball(h.thing(x, foot).glow, h.at(x, 2.75f, foot), Vec3(.27f, .27f, .27f), kWarm * .8f, 7, 12);
        }
    }
    // Tables along the west side; a bar on the other.
    for (int i = 0; i < 9; ++i) {
        const float v = 27.0f + 5.6f * (float)i;
        if (std::fabs(std::fmod(v - 14.8f, 13.867f)) < 1.0f) continue;
        for (float u : { k.a + 1.5f, k.a + 4.2f }) {
            const Vec3 o = h.at(u, k.up + .02f, v + (u > k.a + 2 ? 2.4f : 0));
            NyPart& q = cafe.thing(o);
            roundTable(q, o, .42f, kMarble, false);
            for (int j = 0; j < 3; ++j) { const float t = 2.1f * (float)j + (float)i; Face f = h.stand(u, k.up + .02f, v + (u > k.a + 2 ? 2.4f : 0), t); f.o = f.at(0, 0, -.72f); chair(q, f, Seat::Slat, kOak); }
            h.s.out.solid(o + kUp * .37f, Vec3(.34f, .36f, .34f), Surface::Stone);
        }
    }
    const Face bar_ = h.p.left(k.b - 1.7f, 0, 60);                  // its front looks at the hall
    counter(cafe, bar_, 4, 24, 1.1f, .6f, NySkin::Varnished, kWalnut * 1.5f, kGranite, 14);
    const Face raised = [&] { Face f = bar_; f.o.y = k.up; return f; }();
    h.s.out.solids.pop_back();
    solidOn(h.s, raised, 4, 24, 0, 1.1f, -.6f, 0);
}

// ---------------------------------------------------------- under galleries ---
void kiosk(Inside& h, float u, float v) {
    const Vec3 o = h.at(u, 0, v);
    NyPart& q = h.thing(o);
    SimpleMeshData &stone = q.of(NySkin::Stone), &m = q.of(NySkin::Metal);
    size_t from = stone.verts.size();
    lathe(stone, o, { { 2.75f, 0 }, { 2.75f, .16f }, { 2.45f, .16f }, { 2.45f, .3f }, { 2.36f, .36f }, { 2.36f, .95f }, { 2.5f, 1.05f }, { 2.62f, 1.08f }, { 2.62f, 1.16f }, { 1.95f, 1.16f }, { 1.95f, .3f } }, kMarble, 28);
    smooth(stone, from, .8f);
    for (int i = 0; i < 14; ++i) { const float a = TWO_PI * (float)i / 14.0f; const Vec3 d(std::sin(a), 0, std::cos(a)); block(m, o + d * 2.39f + kUp * .65f, cross(kUp, d) * .34f, kUp * .22f, d * .02f, kBronze); }
    for (int i = 0; i < 8; ++i) {
        const float a = TWO_PI * ((float)i + .5f) / 8.0f;
        const Vec3 d(std::sin(a), 0, std::cos(a)), c = o + d * 2.05f;
        rod(m, c + kUp * 1.16f, c + kUp * 2.75f, .055f, .05f, kBrass, 8);
        // Grilles between them, but where the clerks lean out.
        const float b = TWO_PI * ((float)i + 1.5f) / 8.0f;
        const Vec3 e = o + Vec3(std::sin(b), 0, std::cos(b)) * 2.05f;
        if (i & 1) for (int j = 1; j < 7; ++j) beam(m, lerp(c, e, (float)j / 7.0f) + kUp * 1.18f, lerp(c, e, (float)j / 7.0f) + kUp * 2.3f, .010f, kBrass);
        beam(m, c + kUp * 2.3f, e + kUp * 2.3f, .02f, kBrass);
    }
    from = m.verts.size();
    lathe(m, o, { { 2.05f, 2.72f }, { 2.35f, 2.80f }, { 2.35f, 2.95f }, { 1.9f, 3.15f }, { .7f, 3.45f }, { .45f, 3.6f }, { .32f, 3.95f }, { .55f, 4.1f } }, kBrass, 24);
    smooth(m, from, .8f);
    lathe(q.glow, o, { { 0, 2.70f }, { 1.6f, 2.715f } }, kWarm * .01f, 16);
    for (int i = 0; i < 10; ++i) { const float a = TWO_PI * (float)i / 10.0f; ball(q.glow, o + Vec3(std::sin(a) * 2.2f, 2.68f, std::cos(a) * 2.2f), Vec3(.07f, .07f, .07f), kWarm * .8f, 4, 6); }
    // The clock: four opal faces round a ball of brass.
    ball(m, o + kUp * 4.75f, Vec3(.62f, .62f, .62f), kBrass, 10, 16);
    for (int i = 0; i < 4; ++i) { const float a = .5f * PI * (float)i; const Vec3 n(std::sin(a), 0, std::cos(a)); dial(m, q.glow, o + n * .52f + kUp * 4.75f, cross(n, kUp), n, .50f, kGold); }
    lathe(m, o, { { .30f, 5.28f }, { .12f, 5.42f }, { .16f, 5.55f }, { .05f, 5.7f }, { 0, 6.0f } }, kGold, 12);
    h.s.solid(u - 2.4f, u + 2.4f, 0, 1.16f, v - 1.7f, v + 1.7f);
    h.s.solid(u - 1.7f, u + 1.7f, 0, 1.16f, v - 2.4f, v + 2.4f);
    h.s.solid(u - 1.5f, u + 1.5f, 2.7f, 3.6f, v - 1.5f, v + 1.5f, Surface::Metal);
    h.lamp(o + kUp * 2.5f + h.p.in * -2.6f, 120, 11);
    h.place(NyUse::Look, u, 0, v - 3.2f, kToBack, "Meet me under the clock");
}

void ticketOffice(Inside& h, const Lay& k) {
    const float V = 100, front = k.r + .5f;
    const Face f = h.p.left(front, 0, V);
    h.s.solid(front, k.b, 0, k.slab, k.bay(1) - 6.93f, k.bay(3) + 6.93f);
    for (int i = 1; i < 4; ++i) {
        const float c = V - k.bay(i);
        NyPart& q = h.thing(front, k.bay(i));
        SimpleMeshData &stone = q.of(NySkin::Stone), &m = q.of(NySkin::Metal);
        std::vector<Gap> win;
        for (int j = 0; j < 4; ++j) { const float x = c - 3.9f + 2.6f * (float)j; win.push_back({ x - .75f, x + .75f, 1.1f, 2.9f }); }
        holed(stone, f, c - kReach - .1f, c + kReach + .1f, 0, k.slab, win, 0, kMarble * .92f);
        bar(stone, f, c - kReach, c + kReach, 0, .5f, 0, .10f, kGranite * 1.4f, kNoFoot | kNoEnds);
        letters(m, f, c, 3.75f, .52f, i == 1 ? "LOCAL TICKETS" : i == 2 ? "ALL STATIONS" : "SLEEPING CARS", .03f, kGold);
        for (int j = 0; j < 4; ++j) {
            const Gap& g = win[(size_t)j];
            const float x = .5f * (g.x0 + g.x1);
            reveal(stone, f, g, .5f, kMarble * .85f, true);
            panel(q.glow, f, g.x0, g.x1, g.y0, g.y1, -.5f, kRoom * 4.0f);
            casing(m, f, g, .10f, .06f, kBronze);
            bar(stone, f, g.x0 - .1f, g.x1 + .1f, 1.02f, 1.10f, 0, .34f, kBlack * 3.0f, 0);
            for (int b = 1; b < 10; ++b) { const float bx = lerpf(g.x0, g.x1, (float)b / 10.0f); if (b == 4 || b == 5 || b == 6) { beam(m, f.at(bx, 1.5f, -.05f), f.at(bx, 2.9f, -.05f), .009f, kBrass); continue; } beam(m, f.at(bx, 1.1f, -.05f), f.at(bx, 2.9f, -.05f), .009f, kBrass); }
            for (float y : { 1.5f, 2.3f }) beam(m, f.at(g.x0, y, -.05f), f.at(g.x1, y, -.05f), .014f, kBrass);
            panel(q.of(NySkin::Plaster), f, x - .42f, x + .42f, 1.5f, 2.25f, -.38f, j % 2 ? Vec3(.10f, .10f, .14f) : Vec3(.35f, .31f, .24f));       // someone at work in there
            panel(q.of(NySkin::Plaster), f, x - .13f, x + .13f, 2.25f, 2.56f, -.37f, Vec3(.45f, .30f, .21f));
            sign(h, f.moved(0, .06f), x, 3.12f, .20f, std::to_string((i - 1) * 4 + j + 1), kBlack, Vec3(.75f, .50f, .15f), true);
        }
        const float v = k.bay(i);
        for (float d : { -3.9f, 1.3f }) h.place(NyUse::Look, k.r - .7f, 0, v + d, kToRight, "Ticket window");
        std::vector<Vec3> line;
        for (int j = 0; j < 4; ++j) line.push_back(h.at(k.r - 3.4f, 0, v - 4 + 2.6f * (float)j));
        stanchions(h, line, Vec3(.32f, .04f, .04f));
    }
    // By the doors on that side, telephones; by the gates, left baggage.
    const float vb = k.bay(0) + 1.6f;
    for (int i = 0; i < 5; ++i) {
        const Face b = h.stand(k.b, 0, vb - 4.8f + 1.15f * (float)i, kToLeft);
        NyPart& q = h.thing(b.o);
        SimpleMeshData& w = q.of(NySkin::Wood);
        for (float x : { -.56f, .52f }) crate(w, b, x, x + .04f, 0, 2.3f, 0, .95f, kOak * 1.1f);
        crate(w, b, -.56f, .56f, 2.3f, 2.52f, 0, 1.0f, kOak * 1.2f, 0);
        panel(w, b, -.52f, .52f, 0, 2.3f, .02f, kOak * .7f);
        crate(q.of(NySkin::Enamel), b, -.17f, .17f, 1.15f, 1.75f, .02f, .16f, kBlack * 1.5f, 0);
        rod(q.of(NySkin::Enamel), b.at(-.26f, 1.3f, .12f), b.at(-.26f, 1.55f, .12f), .035f, .035f, kBlack, 6);
        crate(w, b, -.52f, .52f, .86f, .92f, .02f, .32f, kOak * 1.2f, 0);
        panel(q.glow, b, -.36f, .36f, 2.36f, 2.47f, 1.01f, kWarm * .35f);
    }
    h.s.solid(k.b - 1.0f, k.b, 0, 2.5f, vb - 5.4f, vb + .4f, Surface::Wood);
    const Face bag = h.p.left(k.b - 2.3f, 0, 100);
    counter(h, bag, 100 - 83.4f, 100 - 74.0f, 1.0f, .7f, NySkin::Wood, kOak, kOak * 1.4f, 7);
    const Face behind = h.p.left(k.b, 0, 100);
    for (int i = 0; i < 4; ++i) stock(h, behind, 100 - 83.4f + 2.35f * (float)i, 100 - 81.05f + 2.35f * (float)i, .1f, 4, .72f, .7f, Goods::Boxes, kWalnut);
    sign(h, bag, 100 - 78.7f, 3.4f, .42f, "BAGGAGE", kBlack, kGold, false);
    h.place(NyUse::Work, k.b - 3.2f, 0, 78.7f, kToRight, "Baggage office", kParcels);
}

void arcadeShops(Inside& hall, Inside& h, const Lay& k) {
    const float front = 5.6f, v0 = 29.4f, wide = 6.6f;
    struct Shop { const char* name; Goods goods; Vec3 board; ShopKind kind; };
    const Shop shop[4] = { { "BLOOMS", Goods::Flowers, { .06f, .14f, .09f }, ShopKind::Flowers }, { "THE LATE EDITION", Goods::Papers, { .20f, .035f, .03f }, ShopKind::Books }, { "MARCHETTI CHOCOLATES", Goods::Sweets, { .10f, .055f, .03f }, ShopKind::Bakery }, { "HATTER", Goods::Hats, { .04f, .06f, .13f }, ShopKind::Clothes } };
    const Face f = h.p.right(front, 0, 100), back = h.p.right(k.a + .06f, 0, 100);
    for (int i = 0; i < 4; ++i) {
        const float a = v0 + wide * (float)i, b = a + wide;
        NyPart& q = h.thing(front, .5f * (a + b));
        shopfront(hall, f, a + .1f, b - .1f, 3.6f, shop[i].name, kBrass, shop[i].board, i & 1);
        panel(hall.form(front, a).of(NySkin::Plaster), f, a, b, 3.6f, k.slab, .0f, kBuff);
        const Box3 room{ k.a + .06f, front - .12f, 0, 3.5f, a + .1f, b - .1f };
        Dress d; d.wall = shop[i].board * 2.0f + Vec3(.25f, .23f, .19f); d.crown = .2f; d.crownOut = .15f; d.wallsDrawn = 1 | 4 | 8;
        walls(h, q, room, {}, d);
        flat(h, q.of(NySkin::Plaster), room.u0, room.u1, room.v0, room.v1, 3.5f, false, kCream);
        tiles(h, q.of(NySkin::Lino), room, .045f, .55f, {}, [&](int x, int y, int, int) { return (x + y) & 1 ? kMarble * .8f : shop[i].board * 1.8f + Vec3(.03f, .03f, .03f); });
        for (int j = 0; j < 3; ++j) stock(h, back, a + .3f + 2.02f * (float)j, a + 2.26f + 2.02f * (float)j, .55f, 4, .58f, .42f, shop[i].goods, kWalnut);
        // The till at the end away from the door; goods in the window.
        const float cv = i & 1 ? b - 1.9f : a + 1.9f;
        const Face c = h.stand(3.7f, 0, cv, i & 1 ? kToFront : kToBack);
        counter(h, c, -.95f, .95f, 1.0f, .5f, NySkin::Wood, shop[i].board * 1.6f, kMarble, 2);
        till(q, c, .5f, 1.0f, -.25f);
        for (int j = 0; j < 5; ++j) { const float x = (i & 1 ? a + 1.9f : a + .7f) + .95f * (float)j; if (shop[i].goods == Goods::Flowers) palm(h, front - .42f, .30f, std::min(x, b - .5f), .5f, kSteel * .5f); else blob(q.of(NySkin::Plaster), h.at(front - .3f, .80f, std::min(x, b - .4f)), Vec3(.14f, 0, 0), kUp * .11f, Vec3(0, 0, .14f), shop[i].board * (3.0f + (float)(j & 1)) + Vec3(.08f, .06f, .04f), 5, 8); }
        pendant(h, h.at(3.9f, 3.5f, .5f * (a + b)), .7f, .2f, Light::Globe, 90);
        h.place(NyUse::Shop, 3.7f, 0, cv + (i & 1 ? -1.0f : 1.0f), i & 1 ? kToBack : kToFront, shop[i].name, (int)shop[i].kind);
        if (i) h.s.solid(k.a, front, 0, k.slab, a - .1f, a + .1f);
        h.room({ k.a, front, 0, 3.5f, a, b }, .22f, .5f, shop[i].name);
    }
    for (float v : { v0, v0 + 4 * wide }) {
        h.s.solid(k.a, front, 0, k.slab, v - .1f, v + .1f);
        const Face w = v > v0 ? h.p.back(k.a, front, v + .1f) : h.p.front(k.a, front, v - .1f);
        panel(hall.form(front, v).of(NySkin::Plaster), w, 0, w.len, 0, k.slab, 0, kBuff);
    }
    // The passage's own lights, and the street wall where no shop hides it.
    for (int i = 0; i < 5; ++i) pendant(hall, h.at(7.6f, 4.7f, k.bay(i)), .9f, .34f, Light::Lantern, i % 2 ? 0.0f : 130.0f);
    for (float e : { -1.0f, 1.0f }) {
        const Box3 b{ k.a, k.b, 0, k.slab, k.v0, k.v1 };
        Dress d; d.skin = NySkin::Stone; d.wall = kLime; d.dado = 1.3f; d.dadoSkin = NySkin::Stone; d.dadoCol = kPinkStone * .8f; d.crown = 0; d.wallsDrawn = e < 0 ? 8 : 2;
        walls(hall, hall.form(e < 0 ? k.a : k.b, 50), b, {}, d);
    }
}

// The bottom of the balcony wall: five gates, a frame of iron and a number each.
void gates(Inside& h, const Lay& k) {
    NyPart& q = h.shell(k.mid, k.v1);
    const Face f = h.p.front(0, 2 * k.mid, k.v1), g = h.p.back(0, 2 * k.mid, k.v1 + 1.2f);
    std::vector<Gap> gaps, rear;
    for (int i = 0; i < 5; ++i) { const float c = k.mid + 4.9f * (float)(i - 2); gaps.push_back({ c - 1.6f, c + 1.6f, 0, 3.4f }); rear.push_back({ 2 * k.mid - c - 1.6f, 2 * k.mid - c + 1.6f, 0, 3.4f }); }
    holed(q.of(NySkin::Stone), f, k.a, k.b, 0, 13.6f, gaps, 0, kLime);
    holed(q.of(NySkin::Stone), g, 2 * k.mid - k.b, 2 * k.mid - k.a, 0, k.slab, rear, 0, kLime * .95f);
    SimpleMeshData& m = h.form(k.mid, k.v1).of(NySkin::Metal);
    for (int i = 0; i < 5; ++i) {
        reveal(q.of(NySkin::Stone), f, gaps[(size_t)i], 1.2f, kPinkStone * .9f);
        flat(h, q.of(NySkin::Granite), gaps[(size_t)i].x0, gaps[(size_t)i].x1, k.v1, k.v1 + 1.2f, .03f, true, kGranite * 1.2f);
        casing(q.of(NySkin::Stone), f, gaps[(size_t)i], .30f, .10f, kPinkStone);
        const float c = .5f * (gaps[(size_t)i].x0 + gaps[(size_t)i].x1);
        for (float e : { -1.0f, 1.0f }) for (int j = 0; j < 7; ++j) beam(m, f.at(c + e * (1.55f - .02f * (float)j), .05f, -.25f - .13f * (float)j), f.at(c + e * (1.55f - .02f * (float)j), 3.2f, -.25f - .13f * (float)j), .018f, kIron);        // the gate, folded back
        sign(h, f.moved(0, .10f), c, 3.95f, .34f, i == 0 ? "WAITING ROOM" : i == 4 ? "TRACK 3" : i == 1 ? "TRACK 1" : i == 2 ? "TRACK 2" : "TRACK 3", kBlack, Vec3(.75f, .72f, .60f), true);
    }
    bar(q.of(NySkin::Stone), f, k.a, k.b, 13.1f + .45f, 13.75f + .2f, 0, .3f, kLime * 1.05f, kNoEnds);
}

void concourse(Inside& h, Inside& cafe, const Lay& k) {
    ceiling(h, k);
    map(h, k);
    board(h, k);
    arcades(h, k);
    street(h, k);
    galleries(h, cafe, k);
    gates(h, k);
    kiosk(h, k.mid, 46);
    ticketOffice(h, k);
    // One floor through hall and passages: pink squares in grey bands.
    const Box3 all{ k.a, k.b, 0, 0, k.v0, k.v1 };
    for (int half = 0; half < 2; ++half) {
        Box3 b = all;
        (half ? b.v0 : b.v1) = .5f * (all.v0 + all.v1);
        tiles(h, h.shell(k.mid, .5f * (b.v0 + b.v1)).of(NySkin::Terrazzo), b, .03f, 1.55f, { kDown }, [](int i, int j, int, int) { return i % 4 == 0 || j % 4 == 0 ? kGranite * 1.25f : (i + j) & 1 ? kPinkStone : kPinkStone * 1.16f; });
    }
    // Luggage people have put down, and a porter's barrow.
    for (int i = 0; i < 7; ++i) {
        const float u = k.mid + (i % 2 ? 9.5f : -9.0f) + 1.3f * h.s.rnd(), v = 33.0f + 4.4f * (float)i;
        const Face f = h.stand(u, .03f, v, 6.0f * h.s.rnd());
        NyPart& q = h.thing(f.o);
        const Vec3 c = i % 3 == 0 ? Vec3(.24f, .13f, .06f) : i % 3 == 1 ? Vec3(.10f, .13f, .09f) : Vec3(.30f, .23f, .14f);
        const float hh = .42f + .18f * h.s.rnd();
        crate(q.of(NySkin::Wood), f, -.32f, .32f, 0, hh, -.10f, .10f, c);
        for (float x : { -.2f, .2f }) crate(q.of(NySkin::Wood), f, x - .02f, x + .02f, 0, hh + .008f, -.108f, .108f, c * .5f);
        crate(q.of(NySkin::Bronze), f, -.07f, .07f, hh, hh + .06f, -.015f, .015f, kBrass, 0);
    }
    for (float v : { 34.0f, 56.0f, 73.0f }) h.glowLamp(h.at(k.mid, 15.5f, v), 520, 34);
    h.place(NyUse::Look, k.mid, 0, 60, kToBack, "Departures");
    h.room({ k.a, k.b, 0, k.spring + k.rise, k.v0, k.v1 }, .38f, .35f, "Harlan Terminal");
}

// -------------------------------------------------------- the gate concourse ---
const Box3 kGates{ 2.2f, 58.3f, 0, 5.0f, 85.2f, 97.2f };
const Box3 kWait{ 3.2f, 22.0f, 0, 10.0f, 99.4f, 139.0f };
const Box3 kShed{ 23.4f, 57.4f, 0, 13.0f, 99.4f, 176.6f };
const Box3 kWaitDoor{ 10.0f, 14.6f, 0, 3.4f, 97.0f, 99.6f };
Box3 platformDoor(int i) { const float c = i == 0 ? 27.0f : i == 1 ? 37.1f : 48.6f; return { c - 1.9f, c + 1.9f, 0, 3.4f, 97.0f, 99.6f }; }

void gateConcourse(Inside& h) {
    const Box3& b = kGates;
    NyPart& q = h.form(30, 91);
    std::vector<Way> ways{ { 2, kWaitDoor.u0, kWaitDoor.u1, 0, 3.4f } };
    for (int i = 0; i < 3; ++i) { const Box3 d = platformDoor(i); ways.push_back({ 2, d.u0, d.u1, 0, 3.4f }); }
    Dress d; d.skin = NySkin::Stone; d.wall = kBuff; d.dadoSkin = NySkin::Stone; d.dadoCol = Vec3(.10f, .20f, .16f); d.dado = 1.5f; d.trim = kLime; d.wallsDrawn = 2 | 4 | 8;
    walls(h, q, b, ways, d);
    coffers(h, q, b, 4.98f, 14, 3, .5f, .22f, kBuff, kBuff * .8f, false);
    tiles(h, q.of(NySkin::Terrazzo), b, .03f, 1.2f, {}, [](int i, int j, int, int) { return (i + 2 * j) % 5 == 0 ? Vec3(.10f, .20f, .16f) : (i + j) & 1 ? kMarble * .8f : kMarble * .68f; });
    const Face f = inner(h.p, b, 2);
    for (size_t i = 0; i < ways.size(); ++i) {
        const Gap g{ ways[i].a - b.u0, ways[i].b - b.u0, 0, 3.4f };
        reveal(q.of(NySkin::Stone), f, g, 2.2f, kLime);
        flat(h, q.of(NySkin::Granite), ways[i].a, ways[i].b, b.v1, b.v1 + 2.2f, .03f, true, kGranite * 1.2f);
        casing(q.of(NySkin::Bronze), f, g, .22f, .10f, kBronze);
        const float c = .5f * (g.x0 + g.x1);
        static const char* name[4] = { "WAITING ROOM", "TRACK 1", "TRACKS 1 2", "TRACKS 2 3" };
        sign(h, f.moved(0, .02f), c, 4.12f, .34f, name[i], kBlack, Vec3(.80f, .52f, .12f), true);
        if (!i) continue;
        // A list of stops by the gate, and the ticket collector's box.
        const Face w = f.moved(g.x1 + 1.3f, 0);
        SimpleMeshData& wood = h.thing(w.o).of(NySkin::Wood);
        crate(wood, w, -.65f, .65f, 1.1f, 2.9f, .02f, .10f, kWalnut, 0);
        for (int j = 0; j < 8; ++j) panel(h.thing(w.o).of(NySkin::Linen), w, -.52f, -.52f + 1.04f * (.55f + .4f * h.s.rnd()), 2.62f - .19f * (float)j, 2.72f - .19f * (float)j, .11f, j ? kLinen * .8f : kGold);
        crate(wood, f.moved(g.x0 - 1.1f, 0), -.4f, .4f, 0, 1.15f, .1f, .8f, kOak);
        solidOn(h.s, f.moved(g.x0 - 1.1f, 0), -.4f, .4f, 0, 1.15f, 0, .8f);
    }
    for (int i = 0; i < 4; ++i) {
        const float u = 9.5f + 13.8f * (float)i;
        column(q.of(NySkin::Stone), h.at(u, 0, 91.2f), 4.9f, .42f, Capital::Plain, Vec3(.14f, .26f, .21f), 10);
        h.s.solid(u - .45f, u + .45f, 0, 4.9f, 90.75f, 91.65f);
    }
    for (int i = 0; i < 4; ++i) pendant(h, h.at(16.4f + 13.8f * (float)(i % 3) + (i == 3 ? -13.8f : 0), 4.9f, i == 3 ? 91.2f : 91.2f), .8f, .40f, Light::Dish, i == 3 ? 0.0f : 170.0f);
    // The newsstand, round the second column.
    const Face n = h.stand(9.5f, 0, 91.2f, kToRight);
    for (float t : { 0.0f, PI }) {
        const Face g = h.stand(9.5f, 0, 91.2f, kToRight + t);
        for (int j = 0; j < 2; ++j) stock(h, { g.at(0, 0, .5f), g.r, g.n, 0 }, -1.7f + 1.75f * (float)j, -.05f + 1.75f * (float)j, .75f, 3, .5f, .34f, Goods::Papers, kOak);
        crate(h.thing(g.o).of(NySkin::Wood), g, -1.7f, 1.7f, 0, .75f, .5f, 1.05f, Vec3(.05f, .12f, .09f));
        for (int j = 0; j < 9; ++j) { const float x = -1.5f + .37f * (float)j; block(h.thing(g.o).of(NySkin::Linen), g.at(x, .79f, .93f), g.r * .15f, kUp * .03f, g.n * .10f, j % 3 ? kLinen * .8f : Vec3(.5f, .12f, .08f)); }
        sign(h, { g.at(0, 0, .86f), g.r, g.n, 0 }, 0, 2.5f, .30f, "NEWS", Vec3(.05f, .12f, .09f), kGold, false);
    }
    solidOn(h.s, n, -1.7f, 1.7f, 0, 2.3f, -1.05f, 1.05f);
    h.place(NyUse::Shop, 11.4f, 0, 91.2f, kToLeft, "News and papers", (int)ShopKind::Books);
    // Lockers along the far wall.
    const Face l = inner(h.p, b, 1);
    SimpleMeshData& m = h.thing(b.u1, 91).of(NySkin::Metal);
    crate(m, l, 1.2f, 10.8f, 0, 2.1f, .02f, .55f, Vec3(.17f, .21f, .20f));
    for (int i = 0; i < 16; ++i) for (int j = 0; j < 3; ++j) { const float x = 1.25f + .595f * (float)i, y = .12f + .65f * (float)j; bar(m, l, x + .02f, x + .575f, y, y + .60f, .55f, .565f, (i * 3 + j) % 7 == 0 ? Vec3(.40f, .16f, .05f) : Vec3(.24f, .29f, .27f), 0); bar(m, l, x + .46f, x + .52f, y + .28f, y + .36f, .565f, .59f, kBrass, 0); }
    solidOn(h.s, l, 1.2f, 10.8f, 0, 2.1f, 0, .55f, Surface::Metal);
    h.room({ b.u0, b.u1, 0, 5, 84.0f, 98.0f }, .24f, .45f, "Gate concourse");
}

// ---------------------------------------------------------- the waiting room ---
void waitingRoom(Inside& h) {
    const Box3& b = kWait;
    const float mid = .5f * (b.u0 + b.u1);
    NyPart& q = h.form(mid, 119);
    Dress d; d.wall = Vec3(.34f, .40f, .34f); d.dado = 2.7f; d.dadoCol = kWalnut * 1.5f; d.trim = kCream; d.crown = 1.0f; d.crownOut = .8f;
    walls(h, q, b, { { 0, kWaitDoor.u0, kWaitDoor.u1, 0, 3.4f } }, d);
    coffers(h, q, b, 9.98f, 5, 10, .55f, .8f, kCream, Vec3(.30f, .15f, .06f), true);
    // A floor of small tiles with a key border.
    tiles(h, q.of(NySkin::Terrazzo), b, .03f, .94f, {}, [](int i, int j, int nu, int nv) { const int e = std::min(std::min(i, nu - 1 - i), std::min(j, nv - 1 - j)); return e == 1 ? Vec3(.26f, .08f, .05f) : e == 0 ? kGranite : (i + j) & 1 ? kBuff * .95f : kBuff * .8f; });
    // Pilasters, with a painting of the line in every bay.
    for (int side = 0; side < 2; ++side) {
        const Face f = inner(h.p, b, side ? 1 : 3);
        for (int i = 0; i <= 5; ++i) {
            const float x = .7f + (f.len - 1.4f) * (float)i / 5.0f;
            bar(q.of(NySkin::Varnished), f, x - .42f, x + .42f, 0, 8.4f, 0, .20f, kWalnut * 1.7f, kNoFoot);
            moulding(q.of(NySkin::GoldLeaf), f, x - .42f, x + .42f, 8.0f, { { .20f, 0 }, { .26f, .08f }, { .22f, .16f }, { .40f, .6f }, { .44f, .8f }, { .1f, 1.0f } }, kGold * .8f);
            sconce(h, f.moved(0, .20f), x, 3.7f, 1.5f, Light::Globe);
            if (i < 5) painting(h, f, x + .5f * (f.len - 1.4f) / 5.0f, 3.5f, 5.0f, 3.2f, Picture::Harbour, kGold * .9f);
        }
    }
    for (int i = 0; i < 3; ++i) pendant(h, h.at(mid, 9.9f, b.v0 + 7.5f + 12.0f * (float)i), 3.6f, 1.25f, Light::Rings, 230);
    for (int i = 0; i < 6; ++i) for (float e : { -1.0f, 1.0f }) {
        const float v = b.v0 + 6.0f + 4.3f * (float)i;
        pew(h, mid + e * 5.0f, 0, v, kToFront, 5.6f, kOak * 1.2f);
        if (i < 3) h.place(NyUse::Seat, mid + e * 5.0f, 0, v - .95f, kToFront, "Bench");
    }
    // The far end: a hearth nobody lights, a clock over it, a tea counter beside.
    const Face f = inner(h.p, b, 2);
    const float c = .5f * f.len;
    SimpleMeshData& s = q.of(NySkin::Stone);
    bar(s, f, c - 2.3f, c - 1.3f, 0, 2.2f, 0, .7f, kPinkStone, kNoFoot); bar(s, f, c + 1.3f, c + 2.3f, 0, 2.2f, 0, .7f, kPinkStone, kNoFoot);
    bar(s, f, c - 2.3f, c + 2.3f, 2.2f, 2.9f, 0, .75f, kPinkStone, 0); bar(s, f, c - 2.55f, c + 2.55f, 2.9f, 3.1f, 0, .95f, kPinkStone * 1.15f, 0);
    panel(s, f, c - 1.3f, c + 1.3f, 0, 2.2f, .04f, kBlack);
    for (int i = 0; i < 3; ++i) rod(h.thing(mid, 138).of(NySkin::Wood), f.at(c - .7f, .22f + .13f * (float)(i / 2), .28f + .2f * (float)(i % 2)), f.at(c + .7f, .22f + .13f * (float)(i / 2), .30f + .2f * (float)(i % 2)), .09f, .08f, kOak * .8f, 7);
    letters(q.of(NySkin::GoldLeaf), f, c, 2.4f, .30f, "REST A WHILE", .77f, kGold);
    dial(q.of(NySkin::GoldLeaf), q.glow, f.at(c, 5.6f, .12f), f.r, f.n, 1.15f, kGold);
    for (float e : { -1.0f, 1.0f }) figure(q.of(NySkin::Bronze), f.at(c + e * 1.9f, 3.1f, .5f), 1.7f, f.n, kBronze * 2.0f, e < 0 ? .8f : .3f);
    solidOn(h.s, f, c - 2.3f, c + 2.3f, 0, 3.1f, 0, .75f, Surface::Stone);
    const Face t = h.stand(b.u1 - 2.4f, 0, b.v1 - 2.2f, kToFront);
    counter(h, t, -2.1f, 2.1f, 1.05f, .65f, NySkin::Wood, Vec3(.07f, .17f, .13f), kMarble, 5);
    till(h.thing(t.o), t, 1.4f, 1.05f, -.3f);
    lathe(h.thing(t.o).of(NySkin::Brushed), t.at(-1.2f, 1.05f, -.32f), { { .16f, 0 }, { .20f, .10f }, { .20f, .45f }, { .10f, .58f }, { .03f, .62f }, { .04f, .70f }, { 0, .72f } }, kSteel * 1.2f, 14);
    for (int i = 0; i < 6; ++i) lathe(h.thing(t.o).of(NySkin::Linen), t.at(-.7f + .22f * (float)i, 1.05f, -.2f - .16f * (float)(i & 1)), { { .03f, 0 }, { .055f, .07f }, { .048f, .07f }, { .025f, .01f } }, kLinen, 8);
    const Face w = inner(h.p, b, 2);
    stock(h, w, b.u1 - b.u0 - 4.5f, b.u1 - b.u0 - .4f, 1.1f, 3, .45f, .34f, Goods::Tins, kOak);
    h.place(NyUse::Shop, b.u1 - 2.4f, 0, b.v1 - 3.1f, kToBack, "Tea counter", (int)ShopKind::Coffee);
    for (float e : { -1.0f, 1.0f }) palm(h, mid + e * 3.6f, .03f, b.v1 - 1.1f, 1.7f, kPinkStone);
    palm(h, b.u0 + 1.2f, .03f, b.v0 + 1.2f, 1.8f, kPinkStone); palm(h, b.u1 - 1.2f, .03f, b.v0 + 1.2f, 1.8f, kPinkStone);
    h.room({ b.u0, b.u1, 0, b.y1, 98.5f, b.v1 }, .26f, .5f, "Waiting room");
}

// ------------------------------------------------------------------ trains ---
// A coach 19.6 m long standing in a pit whose left edge is u; its floor is level
// with the platform. `open`: the doors toward the left platform are, and one can
// walk in.
void coach(Inside& h, float u, float v0, bool open, bool cab) {
    const float a = u + .16f, b = u + kPit - .16f, len = 19.6f, v1 = v0 + len, sill = 1.05f, head = 1.95f, eave = 2.45f;
    NyPart& q = h.thing(u, v0 + 10);
    SimpleMeshData& m = q.of(NySkin::Metal);
    const Vec3 body(.09f, .15f, .11f), band_(.44f, .33f, .11f), under(.05f, .05f, .05f);
    const float door[2] = { v0 + 3.2f, v0 + len - 4.6f };          // 1.4 m wide each
    const Face side[2] = { h.p.left(a, 0, v1), h.p.right(b, 0, v1) }, in[2] = { h.p.right(a + .10f, 0, v1), h.p.left(b - .10f, 0, v1) };
    for (int e = 0; e < 2; ++e) {
        auto x = [&](float v, bool flip) { return (e == 0) == flip ? v1 - v : v; };       // position along either face
        std::vector<Gap> out, inside;
        const bool ways = open && e == 0;
        for (float d : door) {
            const float x0 = x(d, true), x1 = x(d + 1.4f, true);
            const Gap g{ std::min(x0, x1), std::max(x0, x1), .02f, 2.15f };
            if (ways) { out.push_back(g); const float y0 = x(d, false), y1 = x(d + 1.4f, false); inside.push_back({ std::min(y0, y1), std::max(y0, y1), .02f, 2.15f }); reveal(m, side[e], g, .10f, kSteel); continue; }
            bar(m, side[e], g.x0, g.x1, .02f, 2.15f, 0, .02f, body * 1.4f, 0);
            panel(q.glow, side[e], g.x0 + .35f, g.x1 - .35f, sill, head, .03f, kRoom * 3.0f);
        }
        std::vector<Gap> panes;
        for (float v = door[0] + 1.75f; v + 1.15f < door[1]; v += 1.32f) panes.push_back({ std::min(x(v, true), x(v + 1.1f, true)), std::max(x(v, true), x(v + 1.1f, true)), sill, head });
        std::vector<Gap> all = out; all.insert(all.end(), panes.begin(), panes.end());
        const float s0 = std::min(x(v0, true), x(v1, true)), s1 = s0 + len;
        holed(m, side[e], s0, s1, -.35f, eave, all, 0, body);
        for (const Gap& g : panes) { panel(q.glow, side[e], g.x0, g.x1, g.y0, g.y1, -.05f, kRoom * 3.2f); reveal(m, side[e], g, .05f, kSteel * .7f, true); }
        for (const Gap& g : spans(s0, s1, .9f, out)) { bar(m, side[e], g.x0, g.x1, .80f, .90f, 0, .012f, band_, kNoEnds); bar(m, side[e], g.x0, g.x1, 2.06f, 2.12f, 0, .012f, band_, kNoEnds); }
        print(m, side[e], s0 + .5f * (len - textWidth("HARLAN AND NORTHERN", .17f)), 2.19f, .17f, "HARLAN AND NORTHERN", .012f, band_ * 1.2f);
        if (!open) continue;
        std::vector<Gap> holes = inside;
        for (float v = door[0] + 1.75f; v + 1.15f < door[1]; v += 1.32f) holes.push_back({ std::min(x(v, false), x(v + 1.1f, false)), std::max(x(v, false), x(v + 1.1f, false)), sill, head });
        const float i0 = std::min(x(v0, false), x(v1, false));
        holed(m, in[e], i0 + .1f, i0 + len - .1f, .05f, 2.5f, holes, 0, Vec3(.40f, .43f, .34f));
    }
    // Ends, with the way through between cars; a cab end has lamps and a number.
    for (int e = 0; e < 2; ++e) {
        const Face f = e ? h.p.back(a, b, v1) : h.p.front(a, b, v0);
        panel(m, f, 0, f.len, -.35f, eave, 0, body * .9f);
        const float c = .5f * f.len;
        bar(m, f, c - .42f, c + .42f, .05f, 2.1f, 0, .07f, body * .6f, 0);
        panel(q.glow, f, c - .24f, c + .24f, 1.15f, 1.9f, .08f, kRoom * 3.0f);
        if (cab && !e) {
            for (float x : { -1.05f, 1.05f }) { panel(q.glow, f, c + x - .34f, c + x + .34f, 1.2f, 1.95f, .02f, kRoom * 2.5f); rod(q.glow, f.at(c + x, .35f, 0), f.at(c + x, .35f, .08f), .13f, .13f, Vec3(.75f, .06f, .04f), 12); }
            panel(m, f, .05f, f.len - .05f, .55f, .85f, .015f, band_);
            letters(m, f, c - .95f, .60f, .19f, "4107", .03f, kBlack);
        }
        if (open) panel(m, { f.at(f.len, 0, -.1f), -f.r, -f.n, 0 }, .1f, f.len - .1f, .05f, 2.5f, 0, Vec3(.40f, .43f, .34f));
    }
    // Roof, clerestory, running gear.
    const Face r = h.p.front(a, b, v0);
    const Arch curve{ .5f * r.len, .5f * r.len, eave, eave, .42f };
    for (int i = 0; i < 10; ++i) { const Vec3 p0 = archPoint(r, curve, (float)i / 10, 0, 0), p1 = archPoint(r, curve, (float)(i + 1) / 10, 0, 0), run = h.p.in * len; facing(m, (p0 + p1) * .5f - r.at(curve.cx, eave - 2, 0), p0, p1, p1 + run, p0 + run, Vec3(.16f, .17f, .17f)); }
    for (const Face& f : { r, h.p.back(a, b, v1) }) archSheet(m, f, curve, 0, body * .9f, 10);
    for (int i = 0; i < 6; ++i) h.s.box(m, .5f * (a + b) - .3f, .5f * (a + b) + .3f, eave + .36f, eave + .52f, v0 + 1.6f + 3.1f * (float)i, v0 + 2.4f + 3.1f * (float)i, Vec3(.13f, .14f, .14f));
    h.s.box(m, a + .25f, b - .25f, -.75f, -.36f, v0 + 6.2f, v1 - 6.2f, under);
    for (float v : { v0 + 2.8f, v1 - 2.8f }) for (float d : { -1.05f, 1.05f }) for (float w : { u + .55f, u + kPit - .55f })
        rod(m, h.at(w - .06f, kRail + .55f, v + d), h.at(w + .06f, kRail + .55f, v + d), .42f, .42f, under * 1.6f, 14);
    if (!open) { h.s.solid(a, b, -1.0f, eave + .3f, v0, v1, Surface::Metal); return; }
    // Its floor reaches the platform's edge, so nobody falls between.
    // Seats in pairs either side of the aisle, poles, straps, lit ceiling.
    h.s.solid(u, b, -1.0f, .05f, v0, v1, Surface::Metal);
    for (float v : door) { bar(m, side[0], v1 - v - 1.4f, v1 - v, -.04f, .06f, 0, .15f, kSteel, 0); }
    h.s.solid(b - .12f, b, .05f, 2.8f, v0, v1, Surface::Metal);
    for (float v : { v0, v1 - .12f }) h.s.solid(a, b, .05f, 2.8f, v, v + .12f, Surface::Metal);
    const float cut[4] = { v0, door[0], door[1], v1 };
    for (int i = 0; i < 3; ++i) h.s.solid(a, a + .12f, .05f, 2.8f, i ? cut[i] + 1.4f : cut[i], i == 1 ? cut[2] : i ? cut[3] : cut[1], Surface::Metal);
    flat(h, q.of(NySkin::Wood), a, b, v0, v1, .06f, true, Vec3(.16f, .10f, .08f));
    flat(h, q.of(NySkin::Plaster), a, b, v0, v1, 2.42f, false, kCream);
    for (int i = 0; i < 7; ++i) flat(h, q.glow, .5f * (a + b) - .12f, .5f * (a + b) + .12f, v0 + 1.3f + 2.7f * (float)i, v0 + 2.1f + 2.7f * (float)i, 2.40f, false, kWarm * .7f);
    for (float v = door[0] + 2.0f; v + .6f < door[1]; v += 1.32f) for (int e = 0; e < 2; ++e) {
        const Face f = h.stand(e ? b - .62f : a + .62f, .06f, v + .3f, kToFront);
        SimpleMeshData& c = q.of(NySkin::Plaster);
        crate(c, f, -.45f, .45f, .34f, .46f, -.24f, .24f, Vec3(.30f, .10f, .05f), 0);
        block(c, f.at(0, .76f, -.26f), f.r * .45f, kUp * .32f - f.n * .04f, f.n * .05f, Vec3(.30f, .10f, .05f));
        crate(m, f, -.40f, .40f, 0, .34f, -.12f, .12f, kSteel * .5f);
        solidOn(h.s, f, -.45f, .45f, 0, .95f, -.3f, .2f, Surface::Metal);
    }
    for (float v : { door[0] + 1.6f, door[1] - .2f }) rod(m, h.at(a + .5f, .06f, v), h.at(a + .5f, 2.4f, v), .02f, .02f, kSteel, 8);
    h.lamp(h.at(.5f * (a + b), 2.3f, v0 + 10), 80, 10);
    h.place(NyUse::Seat, .5f * (a + b), .05f, v0 + 9.2f, kToFront, "Coach seat");
    h.room({ a, b, 0, 2.5f, v0, v1 }, .3f, .6f, "Coach 4107");
}

void platforms(Inside& h) {
    const Box3& b = kShed;
    const float pit0 = 104.0f;
    std::vector<Box3> pits;
    for (float u : kTrack) pits.push_back({ u, u + kPit, 0, 0, pit0, b.v1 });
    // The shell: white tile to head height, brick above, a dark roof on trusses.
    for (int half = 0; half < 2; ++half) {
        Box3 c = b;
        (half ? c.v0 : c.v1) = 138;
        NyPart& q = h.form(40, .5f * (c.v0 + c.v1));
        std::vector<Way> ways;
        if (!half) for (int i = 0; i < 3; ++i) { const Box3 d = platformDoor(i); ways.push_back({ 0, d.u0, d.u1, 0, 3.4f }); }
        else for (float u : kTrack) ways.push_back({ 2, u - .2f, u + kPit + .2f, 0, 4.0f });
        Dress d; d.skin = NySkin::Brick; d.wall = Vec3(.40f, .22f, .14f); d.dado = 3.4f; d.dadoSkin = NySkin::Stone; d.dadoCol = Vec3(.58f, .57f, .50f); d.skirt = .4f; d.trim = kIron; d.crown = .3f; d.wallsDrawn = half ? 2 | 4 | 8 : 1 | 2 | 8;
        walls(h, q, c, ways, d);
        tiles(h, q.of(NySkin::Pavement), c, .03f, 1.9f, pits, [](int i, int j, int, int) { return Vec3(.40f, .39f, .36f) * ((i * 3 + j) % 4 ? 1.0f : .88f); });
    }
    // Skylights: long slots straight up through the roof.
    const float glass[3][2] = { { 26.4f, 32.0f }, { 36.4f, 44.0f }, { 48.0f, 54.6f } }, top = 20.2f;
    std::vector<NyRect> slot;
    for (const auto& g : glass) for (int i = 0; i < 4; ++i) slot.push_back({ g[0], 105.0f + 17.4f * (float)i, g[1], 118.0f + 17.4f * (float)i });
    for (const NyRect& r : nyWithout({ b.u0, b.v0, b.u1, b.v1 }, slot)) flat(h, h.form(40, .5f * (r.z0 + r.z1)).of(NySkin::Wood), r.x0, r.x1, r.z0, r.z1, b.y1, false, Vec3(.13f, .10f, .07f));
    for (const NyRect& r : slot) {
        const Box3 c{ r.x0, r.x1, b.y1, top, r.z0, r.z1 };
        SimpleMeshData& m = h.form(40, .5f * (r.z0 + r.z1)).of(NySkin::Metal);
        for (int w = 0; w < 4; ++w) { const Face f = inner(h.p, c, w); panel(m, f, 0, f.len, c.y0, c.y1, 0, Vec3(.42f, .43f, .41f)); }
        for (int i = 1; i < 6; ++i) { const float v = lerpf(r.z0, r.z1, (float)i / 6.0f); beam(m, h.at(r.x0, b.y1 + .3f, v), h.at(r.x1, b.y1 + .3f, v), .05f, kIron); }
        beam(m, h.at(.5f * (r.x0 + r.x1), b.y1 + .3f, r.z0), h.at(.5f * (r.x0 + r.x1), b.y1 + .3f, r.z1), .05f, kIron);
    }
    for (int i = 0; i < 9; ++i) {                                  // trusses, between the slots and across them
        const float v = 104.2f + 8.7f * (float)i;
        SimpleMeshData& m = h.form(40, v).of(NySkin::Metal);
        const Vec3 iron(.13f, .19f, .17f);
        beam(m, h.at(b.u0, 10.6f, v), h.at(b.u1, 10.6f, v), .09f, iron); beam(m, h.at(b.u0, 12.7f, v), h.at(b.u1, 12.7f, v), .11f, iron);
        const int n = 14;
        for (int j = 0; j < n; ++j) { const float u0 = lerpf(b.u0, b.u1, (float)j / n), u1 = lerpf(b.u0, b.u1, (float)(j + 1) / n); beam(m, h.at(u0, j & 1 ? 12.7f : 10.6f, v), h.at(u1, j & 1 ? 10.6f : 12.7f, v), .05f, iron); }
        for (float u : { 37.1f, 48.6f }) {                         // posts on the platforms, with brackets
            lathe(m, h.at(u, .03f, v), { { .34f, 0 }, { .34f, .5f }, { .20f, .7f }, { .16f, 4.6f }, { .24f, 4.8f }, { .15f, 5.0f }, { .13f, 10.6f } }, iron, 10);
            for (float e : { -1.0f, 1.0f }) { Vec3 last = h.at(u + e * .15f, 8.4f, v); for (int j = 1; j <= 5; ++j) { const float t = .5f * PI * (float)j / 5.0f; const Vec3 p = h.at(u + e * (.15f + 2.2f * (1 - std::cos(t))), 8.4f + 2.2f * std::sin(t), v); beam(m, last, p, .06f, iron); last = p; } }
            if (i) h.s.solid(u - .3f, u + .3f, 0, 5, v - .3f, v + .3f, Surface::Metal);
        }
    }
    // Pits: ballast, sleepers, rails; a mouth in the far wall.
    for (int i = 0; i < 3; ++i) {
        const float u0 = kTrack[i], u1 = u0 + kPit;
        const Box3 c{ u0, u1, kRail, 0, pit0, b.v1 };
        cutGround(h.s, u0, u1, pit0, b.v1);
        h.s.solid(u0, u1, kRail - .3f, kRail, pit0, b.v1);
        h.s.solid(u0 - .2f, u0, kRail - .3f, -.02f, pit0, b.v1); h.s.solid(u1, u1 + .2f, kRail - .3f, -.02f, pit0, b.v1);
        h.s.solid(u0 - .2f, u1 + .2f, kRail - .3f, -.02f, pit0 - .2f, pit0);
        for (int half = 0; half < 2; ++half) {
            Box3 e = c;
            (half ? e.v0 : e.v1) = 140;
            NyPart& q = h.form(40, .5f * (e.v0 + e.v1));
            flat(h, q.of(NySkin::Asphalt), e.u0, e.u1, e.v0, e.v1, kRail, true, Vec3(.9f, .85f, .8f));
            for (int w = 0; w < 4; ++w) { if (w == (half ? 0 : 2)) continue; const Face f = inner(h.p, e, w); panel(q.of(NySkin::Stone), f, 0, f.len, kRail, .03f, 0, w == 2 ? kBlack : kGranite * .8f); if (w & 1) { bar(q.of(NySkin::Pavement), f, 0, f.len, -.16f, .035f, 0, .07f, Vec3(.6f, .58f, .5f), 0); } }
            for (float d : { .95f, kPit - .95f }) h.s.box(q.of(NySkin::Brushed), u0 + d - .035f, u0 + d + .035f, kRail + .06f, kRail + .22f, e.v0, e.v1, kSteel * .8f);
            for (float v = e.v0 + .4f; v < e.v1 && i == 1; v += .75f) h.s.box(q.of(NySkin::Wood), u0 + .45f, u1 - .45f, kRail, kRail + .08f, v - .12f, v + .12f, Vec3(.13f, .10f, .08f));
        }
        // Yellow line, and the tunnel.
        for (float u : { u0 - .55f, u1 + .35f }) if (u > b.u0 && u < b.u1 - .2f) flat(h, h.form(40, 140).of(NySkin::Pavement), u, u + .2f, pit0 - .5f, b.v1, .045f, true, Vec3(.62f, .46f, .06f));
        const Face f = h.p.front(0, 60, b.v1);
        reveal(h.form(40, b.v1).of(NySkin::Stone), f, { u0 - .2f, u1 + .2f, 0, 4.0f }, 2.0f, kBlack * 1.2f);
        panel(h.form(40, b.v1).of(NySkin::Stone), f, u0 - .2f, u1 + .2f, kRail, 4.0f, -2.0f, kBlack * .5f);
        casing(h.form(40, b.v1).of(NySkin::Granite), f, { u0 - .2f, u1 + .2f, 0, 4.0f }, .4f, .12f, kGranite * 1.3f);
        rod(h.thing(u0, b.v1).glow, f.at(u1 - .3f, 3.4f, .02f), f.at(u1 - .3f, 3.4f, .06f), .14f, .14f, i == 1 ? Vec3(.75f, .05f, .03f) : Vec3(.05f, .7f, .2f), 12);
        if (i != 1) {                                              // the stop block, and the train up against it
            h.s.box(h.thing(u0, pit0).of(NySkin::Pavement), u0, u1, kRail, .5f, pit0, pit0 + 1.5f, Vec3(.42f, .40f, .37f));
            for (float d : { 1.0f, kPit - 1.0f }) { const Vec3 o = h.at(u0 + d, .1f, pit0 + 1.5f); rod(h.thing(u0, pit0).of(NySkin::Brushed), o, o + h.p.in * .5f, .1f, .1f, kSteel, 8); rod(h.thing(u0, pit0).of(NySkin::Brushed), o + h.p.in * .5f, o + h.p.in * .58f, .24f, .24f, Vec3(.45f, .06f, .04f), 12); }
            h.s.solid(u0, u1, kRail, .5f, pit0, pit0 + 2.2f);
            for (int j = 0; j < 3; ++j) coach(h, u0, pit0 + 2.3f + 20.2f * (float)j, i == 0 && j == 0, j == 0);
        } else {                                                   // the empty one can be climbed out of
            const int steps = 6;
            for (int j = 0; j < steps; ++j) { const float v = pit0 + .3f * (float)j, y = kRail * (float)(j + 1) / (float)(steps + 1); h.s.box(h.thing(u0, pit0).of(NySkin::Pavement), u0, u1, kRail, y, v, v + .3f, Vec3(.45f, .44f, .41f)); h.s.solid(u0, u1, kRail, y, v, v + .3f); }
        }
    }
    // What stands on the platforms.
    static const char* bill[6] = { "LAKE MARCY", "PELL RIVER", "NORTH SOUND", "WICKHAM FALLS", "GO BY RAIL", "HAVERFORD" };
    const Face wall = inner(h.p, b, 3);
    for (int i = 0; i < 6; ++i) {
        const float x = 9.0f + 11.0f * (float)i;
        NyPart& q = h.thing(wall.at(x, 0, 0));
        crate(q.of(NySkin::Varnished), wall, x - 1.5f, x + 1.5f, .9f, 3.1f, .03f, .09f, kWalnut, 0);
        panel(q.of(NySkin::Plaster), wall, x - 1.4f, x + 1.4f, 1.0f, 3.0f, .10f, i & 1 ? Vec3(.55f, .40f, .18f) : Vec3(.14f, .28f, .36f));
        const float y = 1.45f;                                      // hills, water, a sun, and the name of the place
        for (int j = 0; j < 7; ++j) { const float x0 = x - 1.4f + .4f * (float)j; tri(q.of(NySkin::Plaster), wall.n, wall.at(x0 - .0f, y, .108f), wall.at(x0 + .4f, y, .108f), wall.at(x0 + .2f, y + .35f + .5f * h.s.rnd(), .108f), i & 1 ? Vec3(.22f, .10f, .07f) : Vec3(.07f, .16f, .10f)); }
        rod(q.of(NySkin::Plaster), wall.at(x + .7f, 2.55f, .10f), wall.at(x + .7f, 2.55f, .112f), .24f, .24f, Vec3(.70f, .52f, .16f), 16);
        print(q.of(NySkin::Linen), wall, x - .5f * textWidth(bill[i], .26f), 1.1f, .26f, bill[i], .115f, kLinen, .2f);
    }
    for (int i = 0; i < 5; ++i) for (float u : { 37.1f, 48.6f }) {
        const float v = 108.6f + 17.4f * (float)i;
        if (v > 172) break;
        bench(h.s, h.at(u, .03f, v + 2), h.p.in, kOak, kIron, false);
        const Face f = h.stand(u, 0, v - 2.2f, kToFront), g = h.stand(u, 0, v - 2.2f, kToBack);
        for (const Face& w : { f, g }) sign(h, w, 0, 3.3f, .32f, u < 40 ? "1  2" : "2  3", Vec3(.04f, .07f, .16f), kLinen, false);
        rod(h.thing(f.o).of(NySkin::Ironwork), f.at(0, 3.75f, 0), f.at(0, 10.6f, 0), .025f, .025f, kIron, 5);
    }
    for (int i = 0; i < 4; ++i) for (float u : { 26.6f, 37.1f, 48.6f }) pendant(h, h.at(u + (u < 30 ? 0.0f : .9f), 10.4f, 109.0f + 17.4f * (float)i), 5.4f, .42f, Light::Dish, u < 30 || (u > 40) == ((i & 1) == 0) ? 190.0f : 0.0f);
    h.room({ b.u0, b.u1, -1.4f, b.y1, 98.5f, b.v1 }, .34f, .4f, "Platforms");
}

// ------------------------------------------------------------ Oyster Rooms ---
// Shallow domes of tan tile on square piers, a string of bulbs along every edge.
void vaults(Inside& h, const Box3& b, int nu, int nv, float crown, float rise) {
    const float su = (b.u1 - b.u0) / (float)nu, sv = (b.v1 - b.v0) / (float)nv, dd = .25f * (su * su + sv * sv), R = (dd + rise * rise) / (2 * rise);
    auto high = [&](float x, float y) { return crown - R + std::sqrt(std::max(0.0f, R * R - x * x - y * y)); };
    const int n = 6;
    for (int i = 0; i < nu; ++i) for (int k = 0; k < nv; ++k) {
        const float cu = b.u0 + su * ((float)i + .5f), cv = b.v0 + sv * ((float)k + .5f);
        SimpleMeshData& m = h.form(cu, cv).of(NySkin::Stone);
        const size_t from = m.verts.size();
        for (int a = 0; a < n; ++a) for (int c = 0; c < n; ++c) {
            auto pt = [&](int x, int y) { const float du = su * ((float)x / n - .5f), dv = sv * ((float)y / n - .5f); return h.at(cu + du, high(du, dv), cv + dv); };
            const Vec3 mid = pt(a, c) + pt(a + 1, c + 1), col = kTile * (((a / 2 + c / 2) & 1) ? 1.06f : .90f);
            const Vec3 in = h.at(cu, crown - R, cv) * 2.0f - mid;
            tri(m, in, pt(a, c), pt(a + 1, c), pt(a + 1, c + 1), col);
            tri(m, in, pt(a, c), pt(a + 1, c + 1), pt(a, c + 1), col * .97f);
        }
        smooth(m, from);
    }
    for (int i = 0; i <= nu; ++i) for (int k = 0; k <= nv; ++k) {
        const float u = b.u0 + su * (float)i, v = b.v0 + sv * (float)k;
        for (int way = 0; way < 2; ++way) {
            if (way ? k == nv : i == nu) continue;
            for (int j = 0; j < 5; ++j) {
                const float t = ((float)j + .5f) / 5.0f - .5f, y = way ? high(.5f * su, sv * t) : high(su * t, .5f * sv);
                const float inu = i == 0 ? .10f : i == nu ? -.10f : 0.0f, inv = k == 0 ? .10f : k == nv ? -.10f : 0.0f;
                const Vec3 c = way ? h.at(u + inu, y - .10f, v + sv * (t + .5f)) : h.at(u + su * (t + .5f), y - .10f, v + inv);
                ball(h.thing(c).glow, c, Vec3(.055f, .07f, .055f), kWarm * .8f, 2, 5);
            }
        }
        if (i == 0 || k == 0 || i == nu || k == nv) continue;
        SimpleMeshData& m = h.thing(u, v).of(NySkin::Stone);
        const float s = crown - rise;                              // the pier, on a foot of dark marble
        h.s.box(m, u - .46f, u + .46f, b.y0, s, v - .46f, v + .46f, kTile * .95f);
        h.s.box(m, u - .52f, u + .52f, b.y0, b.y0 + .9f, v - .52f, v + .52f, Vec3(.12f, .20f, .16f));
        band(m, h.p, u - .46f, u + .46f, v - .46f, v + .46f, s - .35f, { { 0, 0 }, { .12f, .12f }, { .12f, .25f }, { 0, .35f } }, kTile * 1.15f);
        h.s.solid(u - .48f, u + .48f, b.y0, b.y1, v - .48f, v + .48f);
    }
}

void oysterRooms(Inside& h, Inside& down) {
    const Box3 &b = kOyster, &a = kAnte, &d = kDown;
    const float y = b.y0;
    cutGround(h.s, d.u0, d.u1, d.v0, d.v1);
    vaultGround(h.s, 2.0f, 40.2f, 29.8f, 68.2f);
    const Box3 link{ a.u1 - .1f, b.u0 + .1f, y, y + 2.8f, 50.4f, 54.0f };
    mass(h.s, { 2.0f, 40.2f, y - .4f, -.03f, 29.8f, 68.2f }, { b, a, { d.u0, d.u1, y, 0, d.v0, d.v1 }, link });
    // The stair down, tiled, with a brass rail in the middle of nothing.
    NyPart& q = down.thing(4, 60);
    SimpleMeshData& stone = q.of(NySkin::Stone);
    flight(down, stone, h.stand(.5f * (d.u0 + d.u1), y, d.v0, kToBack), d.u1 - d.u0, -y, 30, .32f, 0, kMarble * .8f, kMarble * .6f);
    const Box3 shaft{ d.u0, d.u1, y, 0, d.v0, d.v1 };
    Dress t; t.skin = NySkin::Stone; t.wall = kTile; t.dado = 0; t.skirt = 0; t.crown = 0; t.wallsDrawn = 2 | 8;
    walls(h, q, shaft, {}, t);
    panel(stone, h.p.back(d.u0, d.u1, d.v0), 0, d.u1 - d.u0, a.y1, .03f, 0, kTile);
    for (float u : { d.u0 + .1f, d.u1 - .1f }) rod(q.of(NySkin::Bronze), h.at(u, y + .95f, d.v0), h.at(u, .95f, d.v1), .025f, .025f, kBrass, 8);
    railing(down, h.at(d.u1 + .12f, 0, d.v0 - .1f), h.at(d.u1 + .12f, 0, d.v1), 1.05f, Rail::Iron);
    railing(down, h.at(d.u0 - .3f, 0, d.v0 - .15f), h.at(d.u1 + .1f, 0, d.v0 - .15f), 1.05f, Rail::Iron);
    const Face over = h.p.back(0, 60, d.v1);
    sign(down, over.moved(0, -.15f), 60 - .5f * (d.u0 + d.u1), 2.75f, .36f, "OYSTER ROOMS", Vec3(.05f, .12f, .10f), kWarm * .8f, true);
    for (float u : { d.u0 + .1f, d.u1 - .1f }) rod(q.of(NySkin::Ironwork), h.at(u, 0, d.v1 + .06f), h.at(u, 3.2f, d.v1 + .06f), .05f, .05f, kIron, 8);
    // The lobby at its foot: a coat rack, a tank with something in it, a menu.
    Dress l = t; l.dado = 1.2f; l.dadoSkin = NySkin::Stone; l.dadoCol = Vec3(.12f, .20f, .16f); l.wallsDrawn = 15;
    walls(h, q, a, { { 2, d.u0, d.u1, y, a.y1 }, { 1, link.v0, link.v1, y, y + 2.8f } }, l);
    flat(h, stone, a.u0, a.u1, a.v0, a.v1, a.y1, false, kTile * .9f);
    tiles(h, q.of(NySkin::Terrazzo), a, y + .02f, .6f, {}, [](int i, int k, int, int) { return (i + k) & 1 ? kMarble * .75f : kBlack * 2.0f; });
    const Face lw = inner(h.p, a, 1);
    reveal(stone, lw, { a.v1 - link.v1, a.v1 - link.v0, y, y + 2.8f }, 1.0f, kTile);
    pendant(down, h.at(5, a.y1, 54), .5f, .26f, Light::Globe, 130);
    const Face mw = inner(h.p, a, 0);
    SimpleMeshData& wood = q.of(NySkin::Wood);
    crate(wood, mw, 1.0f, 4.0f, y + 1.0f, y + 2.6f, .02f, .08f, kWalnut, 0);
    print(q.of(NySkin::Linen), mw, 1.3f, y + 2.2f, .22f, "TODAY", .09f, kLinen);
    static const char* dish[4] = { "BLUE POINT 12", "PAN ROAST 9", "CHOWDER 6", "HALF SHELL 14" };
    for (int i = 0; i < 4; ++i) print(q.of(NySkin::Linen), mw, 1.3f, y + 1.85f - .24f * (float)i, .13f, dish[i], .09f, kLinen * .9f);
    // The hall itself.
    walls(h, h.form(24, 43), b, { { 3, link.v0, link.v1, y, y + 2.8f } }, l);
    tiles(h, h.form(24, 43).of(NySkin::Terrazzo), b, y + .02f, .775f, {}, [](int i, int k, int, int) { return i % 8 == 0 || k % 8 == 0 ? Vec3(.30f, .10f, .06f) : (i + k) & 1 ? kMarble * .72f : Vec3(.12f, .20f, .16f); });
    vaults(h, b, 5, 4, -.95f, 2.25f);
    // Counters where one eats on a stool: two hairpins, a cook's aisle in each.
    for (int i = 0; i < 2; ++i) {
        const float u = b.u0 + 21.7f + 6.2f * (float)i - .0f, v = b.v0 + 9.3f;
        for (float e : { -1.0f, 1.0f }) {
            Face f = h.stand(u + e * 1.35f, y, v, e < 0 ? kToLeft : kToRight);
            counter(h, f, -5.0f, 5.0f, 1.0f, .6f, NySkin::Marble, kMarble * .85f, kMarble, 0);
            h.s.out.solids.pop_back();
            solidOn(h.s, f, -5.0f, 5.0f, 0, 1.0f, -.6f, 0, Surface::Stone);
            for (int j = 0; j < 9; ++j) chair(h.thing(f.o), { f.at(-4.6f + 1.15f * (float)j, .02f, .55f), f.r, -f.n, 0 }, Seat::Stool, Vec3(.34f, .05f, .04f));
            for (int j = 0; j < 5; ++j) {                           // plates of shells on ice
                const Vec3 o = f.at(-4.1f + 2.0f * (float)j, 1.0f, -.22f);
                lathe(h.thing(o).of(NySkin::Brushed), o, { { .10f, 0 }, { .19f, .03f }, { .17f, .035f }, { 0, .02f } }, kSteel * 1.3f, 12);
                for (int w = 0; w < 5; ++w) { const float r = TWO_PI * (float)w / 5.0f; blob(h.thing(o).of(NySkin::Plaster), o + Vec3(std::sin(r) * .11f, .045f, std::cos(r) * .11f), Vec3(.04f, 0, 0), kUp * .014f, Vec3(0, 0, .03f), Vec3(.42f, .40f, .37f), 2, 6); }
            }
        }
        h.place(NyUse::Seat, u - 2.55f, y, v, kToRight, "Counter stool");
    }
    // The bar along the far wall, bottles behind it and a mirror's frame.
    const Face w = inner(h.p, b, 2);
    const Face c = [&] { Face f = w.moved(0, 1.75f); f.o.y = y; return f; }(), low = [&] { Face f = w; f.o.y = y; return f; }();
    counter(h, c, 13.0f, 29.0f, 1.12f, .6f, NySkin::Varnished, kWalnut * 1.6f, Vec3(.20f, .05f, .035f), 11);
    for (int i = 0; i < 5; i += 2) stock(h, low, 13.2f + 3.1f * (float)i, 16.1f + 3.1f * (float)i, 1.0f, 3, .42f, .30f, Goods::Bottles, kWalnut * 1.4f);
    for (int i = 1; i < 5; i += 2) { const float x = 14.65f + 3.1f * (float)i; panel(h.thing(30, 54).of(NySkin::Bronze), low, x - 1.4f, x + 1.4f, 1.05f, 2.4f, .05f, Vec3(.34f, .37f, .36f)); casing(h.thing(30, 54).of(NySkin::Wood), low, { x - 1.4f, x + 1.4f, 1.0f, 2.4f }, .12f, .08f, kWalnut * 1.8f); figure(h.thing(30, 54).of(NySkin::Bronze), low.at(x, .95f, .25f), .8f, low.n, kBrass, .5f); }     // mirrors between
    crate(h.thing(30, 54).of(NySkin::Varnished), low, 13.0f, 29.0f, 0, .95f, .02f, .45f, kWalnut);
    for (int i = 0; i < 10; ++i) chair(h.thing(30, 53), { c.at(13.8f + 1.6f * (float)i, .02f, .6f), c.r, -c.n, 0 }, Seat::Stool, Vec3(.34f, .05f, .04f));
    till(h.thing(30, 54), c, 21.0f, 1.12f, -.3f);
    h.place(NyUse::Shop, b.u0 + 17.0f, y, b.v1 - 2.9f, kToBack, "Oyster bar", (int)ShopKind::Bar);
    // Tables under red check by the door end.
    for (int i = 0; i < 3; ++i) for (int k = 0; k < 4; ++k) {
        if (i == 0 && k == 3) continue;
        const float u = b.u0 + 3.1f + 6.2f * (float)i, v = b.v0 + 3.1f + 6.2f * (float)k;
        if (u > b.u0 + 18 || (i == 2 && k == 3)) continue;
        for (float e : { -1.35f, 1.35f }) {
            const Vec3 o = h.at(u + e, y + .02f, v);
            NyPart& t0 = h.thing(o);
            roundTable(t0, o, .48f, i + k & 1 ? Vec3(.55f, .10f, .07f) : kLinen, true);
            for (int j = 0; j < 4; ++j) { Face f = h.stand(u + e, y + .02f, v, .5f * PI * (float)j + .3f); f.o = f.at(0, 0, -.80f); chair(t0, f, Seat::Slat, kWalnut * 1.8f); }
            h.s.out.solid(o + kUp * .37f, Vec3(.42f, .37f, .42f), Surface::Wood);
            rod(t0.glow, o + kUp * .78f, o + kUp * .87f, .035f, .035f, kWarm * .7f, 7);
        }
    }
    for (int i = 0; i < 3; ++i) for (int k = 0; k < 2; ++k) h.lamp(h.at(b.u0 + 3.1f + 12.4f * (float)i, -1.35f, b.v0 + 9.3f + 12.4f * (float)k), 170, 13);
    h.room({ b.u0, b.u1, y - .1f, -.6f, b.v0, b.v1 }, .12f, .8f, "Oyster Rooms");
    h.room({ d.u0, a.u1 + 1, y - .1f, -.6f, a.v0, d.v1 }, .14f, .7f, "Oyster Rooms stair");
}
}

void terminalHalls(Site& s) {
    Inside h(s, 60, 80), gate(s, 26, 44), wait(s, 26, 34), shed(s, 40, 70), under(s, 16, 24), shop(s, 9, 20), cafe(s, 18, 30), down(s, 34, 40);
    const float w = s.plan.w;
    Lay k;
    k.mid = .5f * w; k.l = 10.4f; k.r = w - 10.4f; k.a = 2.2f; k.b = w - 2.2f;
    std::vector<Box3> rooms{ { k.a, k.b, 0, 22.4f, k.v0, k.v1 }, kGates };
    for (int i = 0; i < 3; ++i) {                                  // the street doors, and the gates
        const float c = k.mid + 16.0f * (float)(i - 1);
        rooms.push_back({ c - 4.35f, c - 1.8f, 0, 4.4f, 14.0f, 17.0f }); rooms.push_back({ c - 1.1f, c + 1.1f, 0, 4.4f, 14.0f, 17.0f }); rooms.push_back({ c + 1.8f, c + 4.35f, 0, 4.4f, 14.0f, 17.0f });
    }
    for (int i = 0; i < 5; ++i) { const float c = k.mid + 4.9f * (float)(i - 2); rooms.push_back({ c - 1.6f, c + 1.6f, 0, 3.4f, 83.5f, 86.0f }); }
    std::vector<Box3> links{ kWaitDoor };
    for (int i = 0; i < 3; ++i) links.push_back(platformDoor(i));
    rooms.insert(rooms.end(), links.begin(), links.end());
    mass(s, { 1, w - 1, 0, 22.4f, 14.8f, 98 }, rooms);
    std::vector<Box3> back{ kWait, kShed };
    back.insert(back.end(), links.begin(), links.end());
    mass(s, { 2, w - 2, 0, 20, 98, 178 }, back);
    concourse(h, cafe, k);
    arcadeShops(h, shop, k);
    gateConcourse(gate);
    waitingRoom(wait);
    platforms(shed);
    oysterRooms(under, down);
}

} } // namespace pm::nya
