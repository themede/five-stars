// QueensStudio.cpp - Silverline Pictures from the street in: the wall with this year's
// posters, the gate, the offices with their tower, the water tower everybody steers by,
// four sound stages, and what stands about between them on a shooting day.
#include "QueensStudioKit.h"

namespace pm { namespace queenspart {
namespace works {
Spot filmCrane() { return { Vec3(2112, 1.9f, 1620), -HALF_PI }; }
Spot searchlight() { return { Vec3(kTowerX, 19.0f, kTowerZ), HALF_PI }; }

void lightStand(Pen& p, float x, float z, float high, float yaw, bool lit) {
    Pen q = p.turned(x, 0, z, yaw);
    for (int i = 0; i < 3; ++i) { const float a = TWO_PI * (float)i / 3.0f;
        q.pipe(K::Ironwork, Vec3(.45f * std::cos(a), .02f, .45f * std::sin(a)), Vec3(0, .7f, 0), .016f, ink::iron, 3); }
    q.pipe(K::Brushed, Vec3(0, .3f, 0), Vec3(0, high, 0), .02f, ink::steel, 4);
    q.pipe(q.of(K::Enamel), Vec3(0, high + .16f, -.16f), Vec3(0, high + .06f, .14f), .13f, .19f, ink::black * 2, 8);
    q.disc(lit ? q.glow() : q.of(K::Metal), Vec3(0, high + .055f, .15f), Vec3(0, -.3f, 1), .17f, lit ? Vec3(1, .9f, .7f) : ink::pane, 8);
    for (float s : { -1.0f, 1.0f }) q.sheet(q.of(K::Metal), Vec3(s, 0, .4f), Vec3(s * .17f, high - .12f, .14f), Vec3(s * .34f, high - .16f, .34f),
        Vec3(s * .34f, high + .24f, .34f), Vec3(s * .17f, high + .24f, .14f), ink::black * 2, true);
}
void filmCamera(Pen p, bool dolly) {
    const float y = 1.25f;
    if (dolly) { p.slab(K::Ironwork, -.45f, .45f, .16f, .26f, -.9f, .6f, ink::iron, fAll);
        for (float x : { -.45f, .45f }) for (float z : { -.7f, .4f }) p.pipe(K::Plaster, Vec3(x - .04f, .1f, z), Vec3(x + .04f, .1f, z), .10f,
            ink::black, 8); p.pipe(K::Metal, Vec3(0, .26f, 0), Vec3(0, y, 0), .09f, ink::steel, 8);
        p.slab(K::Moulded, -.2f, .2f, .7f, .78f, -.8f, -.42f, ink::black * 2, fAll);
        p.pipe(K::Brushed, Vec3(0, .26f, -.6f), Vec3(0, .7f, -.6f), .04f, ink::steel, 5); }
    else for (int i = 0; i < 3; ++i) { const float a = TWO_PI * (float)i / 3.0f + .5f;
        p.pipe(K::Wood, Vec3(.55f * std::cos(a), 0, .55f * std::sin(a)), Vec3(.05f * std::cos(a), y, .05f * std::sin(a)), .03f, ink::oak, 4); }
    p.slab(K::Enamel, -.12f, .12f, y, y + .32f, -.35f, .28f, ink::black * 2.4f, fAll);
    p.pipe(K::Ironwork, Vec3(0, y + .17f, .28f), Vec3(0, y + .17f, .52f), .075f, ink::iron, 9);
    p.disc(p.of(K::Metal), Vec3(0, y + .17f, .52f), Vec3(0, 0, 1), .07f, ink::sky * .7f, 9);
    p.slab(K::Enamel, -.16f, .16f, y + .06f, y + .30f, .52f, .54f, ink::black * 2, fAll);
    for (float z : { -.22f, .10f }) { p.pipe(K::Enamel, Vec3(-.045f, y + .47f, z), Vec3(.045f, y + .47f, z), .16f, ink::black * 3, 11);
        for (float s : { -1.0f, 1.0f }) p.disc(p.of(K::Ironwork), Vec3(s * .045f, y + .47f, z), Vec3(s, 0, 0), .16f, ink::iron, 11); }
    p.pipe(K::Ironwork, Vec3(-.12f, y + .02f, -.3f), Vec3(-.3f, y - .2f, -.8f), .015f, ink::iron, 3);
    p.slab(K::Moulded, .12f, .30f, y + .12f, y + .26f, -.3f, -.1f, ink::black * 2, fAll);
}
void directorsChair(Hand& h, float x, float z, int quarters, const char* name, const Vec3& c, const char* sit) {
    Pen p = h.kit.in(x, 0, z, quarters);
    for (float s : { -.27f, .27f }) { p.pipe(K::Wood, Vec3(s, .02f, -.22f), Vec3(-s, .5f, -.22f), .02f, ink::oak, 4);
        p.pipe(K::Wood, Vec3(s, .02f, .2f), Vec3(-s, .5f, .2f), .02f, ink::oak, 4);
        p.slab(K::Wood, s - .03f, s + .03f, .70f, .74f, -.28f, .26f, ink::oak, fAll);
        for (float q : { -.24f, .2f }) p.pipe(K::Wood, Vec3(s, .48f, q), Vec3(s, q < 0 ? 1.0f : .7f, q), .018f, ink::oak, 4); }
    p.sheet(p.of(K::Plaster), Vec3(0, 1, 0), Vec3(-.27f, .5f, -.24f), Vec3(.27f, .5f, -.24f), Vec3(.27f, .5f, .22f), Vec3(-.27f, .5f, .22f), c,
        true); p.sheet(p.of(K::Plaster), Vec3(0, 0, 1), Vec3(-.27f, .76f, -.24f), Vec3(.27f, .76f, -.24f), Vec3(.27f, 1.0f, -.24f),
        Vec3(-.27f, 1.0f, -.24f), c, true);
    letters(p, name, 0, .88f, -.25f, .10f, .46f, ink::cream, .2f, -1);
    if (sit) { const Hand q = h.in(x, 0, z, quarters); q.seat(0, 0, .1f, 0, 1, sit); }
}
void flatBack(Pen& p, float x0, float x1, float high, float z, float side) {
    const int n = std::max(1, (int)((x1 - x0) / 2.6f));
    for (int i = 0; i <= n; ++i) {
        const float x = lerpf(x0 + .1f, x1 - .1f, (float)i / (float)n);
        p.slab(K::Planks, x - .05f, x + .05f, 0, high - .1f, z + (side > 0 ? 0 : -.1f), z + (side > 0 ? .1f : 0), kPlank * .9f, fSides);
        p.pipe(K::Planks, Vec3(x, high * .72f, z + side * .1f), Vec3(x, .05f, z + side * (.1f + high * .36f)), .055f, kPlank, 4);
        p.pipe(K::Planks, Vec3(x, .1f, z + side * .1f), Vec3(x, .1f, z + side * (.1f + high * .36f)), .05f, kPlank * .8f, 4);
        if (i % 2 == 0) sandbags(p, x, z + side * high * .36f, 2);
    }
    for (float y = 1.2f; y < high; y += 2.4f) p.slab(K::Wood, x0, x1, y - .05f, y + .05f, z + (side > 0 ? .1f : -.18f),
        z + (side > 0 ? .18f : -.1f), kPlank * .8f, fAll);
}
void sandbags(Pen& p, float x, float z, int n) {
    for (int i = 0; i < n; ++i) p.ball(K::Plaster, x + .1f * (float)(i & 1), .09f + .13f * (float)i, z, .28f, .09f, .16f,
        ink::card * (1 - .1f * (float)i), 3, 7); }
} // namespace works
using namespace works;

namespace {
const Vec3 kStucco(.60f, .55f, .43f), kTrim(.10f, .30f, .32f), kGold(.58f, .42f, .13f), kTarmac(.20f, .20f, .21f);
struct Film { const char *name, *line; Vec3 sky, ground, light; int art; };
const Film kFilms[] = {
    { "THE LAST FERRY", "SOME CROSSINGS ARE ONE WAY", { .05f, .09f, .20f }, { .02f, .04f, .07f }, { .70f, .60f, .34f }, 0 }, {
        "DUST ON SUNDAY", "HE RODE IN LATE", { .68f, .34f, .10f }, { .30f, .13f, .06f }, { .74f, .62f, .30f }, 1 },
    { "ORBIT OF TWO", "DO NOT OPEN THE DOOR", { .03f, .03f, .08f }, { .10f, .12f, .30f }, { .60f, .66f, .72f }, 2 }, {
        "MOTHER OF PIGEONS", "SHE FEEDS THEM ALL", { .36f, .46f, .50f }, { .22f, .24f, .26f }, { .72f, .68f, .60f }, 3 },
    { "THE BAKER'S ALIBI", "RISING TENSION", { .52f, .08f, .07f }, { .18f, .03f, .03f }, { .74f, .66f, .46f }, 0 }, {
        "WYRM", "IT WAS HERE FIRST", { .06f, .16f, .12f }, { .02f, .05f, .04f }, { .70f, .28f, .06f }, 2 } };

// A film's poster in its frame, 2 by 3: a sky, a ground, one bold shape, the title.
void onesheet(Pen& p, float x, float y, float z, float w, const Film& f, uint32_t seed) {
    const float h = 1.5f * w; SimpleMeshData& m = p.of(K::Plaster);
    p.slab(K::GoldLeaf, x - .5f * w - .08f, x + .5f * w + .08f, y - .08f, y + h + .08f, z, z + .06f, kGold, fAll & ~fB);
    p.face(m, x - .5f * w, x + .5f * w, y, y + h, z + .065f, f.sky); p.face(m, x - .5f * w, x + .5f * w, y, y + .36f * h, z + .070f, f.ground);
    if (f.art == 0) { for (int i = 0; i < 6; ++i) { const float u = x - .42f * w + .15f * w * (float)i;
            p.face(m, u, u + .11f * w, y + .36f * h, y + (.44f + .05f * (float)((i * 5) % 4)) * h, z + .075f, f.ground * .6f);
        } p.disc(m, Vec3(x + .22f * w, y + .78f * h, z + .075f), Vec3(0, 0, 1), .11f * w, f.light, 14); }
    if (f.art == 1) { p.disc(m, Vec3(x, y + .52f * h, z + .075f), Vec3(0, 0, 1), .30f * w, f.light, 18);
        p.face(m, x - .04f * w, x + .04f * w, y + .20f * h, y + .60f * h, z + .080f, f.ground * .5f);
        p.face(m, x - .14f * w, x + .14f * w, y + .58f * h, y + .61f * h, z + .085f, f.ground * .5f);
        p.disc(m, Vec3(x, y + .62f * h, z + .082f), Vec3(0, 0, 1), .06f * w, f.ground * .5f, 9); }
    if (f.art == 2) { for (int i = 0; i < 18; ++i) { const float u = pick(seed, -.46f, .44f) * w, v = pick(seed, .42f, .96f) * h;
            p.face(m, x + u, x + u + .012f * w, y + v, y + v + .012f * w, z + .075f, f.light);
        } nymesh::tri(m, p.f.z, p.at(Vec3(x - .2f * w, y + .3f * h, z + .08f)), p.at(Vec3(x + .2f * w, y + .3f * h, z + .08f)),
            p.at(Vec3(x + .06f * w, y + .86f * h, z + .08f)), f.light); }
    if (f.art == 3) for (int i = 0; i < 7; ++i) {
        const float u = x + pick(seed, -.34f, .34f) * w, v = y + pick(seed, .42f, .88f) * h, k = .05f * w;
        for (float s : { -1.0f, 1.0f }) nymesh::tri(m, p.f.z, p.at(Vec3(u, v, z + .08f)), p.at(Vec3(u + s * 2 * k, v + k, z + .08f)),
            p.at(Vec3(u + s * k, v - .2f * k, z + .08f)), f.light); }
    letters(p, f.name, x, y + .22f * h, z + .09f, .11f * h, .88f * w, f.light, .2f);
    letters(p, f.line, x, y + .10f * h, z + .09f, .045f * h, .80f * w, f.light * .8f);
}

// A length of the lot's wall along x, its outer face at z = 0 looking +z.
void outerWall(Hand h, float x0, float x1, bool posters, uint32_t seed) {
    h.bulk.slab(K::Plaster, x0, x1, 0, 3.0f, -.3f, 0, kStucco, fF | fB | fR | fL);
    h.trim.slab(K::Stone, x0, x1, 3.0f, 3.18f, -.38f, .08f, kTrim, fAll); h.trim.face(h.trim.of(K::Plaster), x0, x1, 0, .5f, .012f, kTrim);
    h.solid(x0, x1, 0, 3.18f, -.3f, 0);
    const int n = (int)((x1 - x0) / 7.5f);
    for (int i = 0; i <= n && n > 0; ++i) { const float x = lerpf(x0 + .3f, x1 - .3f, (float)i / (float)n);
        h.trim.slab(K::Plaster, x - .22f, x + .22f, 0, 3.0f, 0, .12f, kStucco * .93f, fSides);
        if (posters && i < n) onesheet(h.kit, x + .5f * (x1 - x0) / (float)n, .55f, .02f, 1.45f, kFilms[dice(seed, 6)], seed); }
}

void gate(Sheets& s) {
    // Looking east over Halfmoon Street; a pylon each side, the name between them, a booth in the middle.
    Hand h = lot(s, 2306.5f, 1657, 1); Pen &b = h.bulk, &t = h.trim, &k = h.kit;
    for (float q : { -1.0f, 1.0f }) {
        const float x = q * 8.9f; b.slab(K::Plaster, x - 1.6f, x + 1.6f, 0, 10.5f, -3.0f, .4f, kStucco);
        h.solid(x - 1.6f, x + 1.6f, 0, 10.5f, -3.0f, .4f);
        for (int i = 0; i < 3; ++i) { const float w = 1.35f - .35f * (float)i;
            b.slab(K::Plaster, x - w, x + w, 10.5f + .7f * (float)i, 11.2f + .7f * (float)i, -2.7f + .35f * (float)i, .1f - .35f * (float)i,
                kStucco * (1.05f - .05f * (float)i), fStand); }
        for (float u : { -.9f, 0.0f, .9f }) t.slab(K::Stone, x + u - .16f, x + u + .16f, .6f, 9.6f, .4f, .62f, kTrim, fAll & ~fB);
        t.slab(K::GoldLeaf, x - 1.7f, x + 1.7f, 9.7f, 9.95f, .3f, .55f, kGold, fAll);
        k.ball(K::GoldLeaf, x, 13.0f, -1.3f, .45f, .45f, .45f, kGold, 6, 10); t.slab(t.glow(), x - .8f, x + .8f, .62f, .68f, .66f, .74f, kWarm, fAll);
        h.street(x, 5, 2.2f, kWarm, 120, 12);
        onesheet(k, x, 1.2f, .64f, 1.7f, kFilms[q > 0 ? 0 : 5], 77);
    }
    // The arch: a flat curve of steps, the letters standing on it, lit from behind.
    for (int i = 0; i < 12; ++i) {
        const float a = -7.3f + 14.6f * (float)i / 12.0f, c = a + 14.6f / 12.0f, u = (a + c) / 14.6f, y = 7.6f + 1.5f * (1 - u * u);
        b.slab(K::Plaster, a, c, y - 1.1f, y, -1.6f, -.6f, kStucco, fAll); t.slab(K::Metal, a, c, y, y + .12f, -1.7f, -.5f, kGold, fAll); }
    h.solid(-7.3f, 7.3f, 6.5f, 9.2f, -1.6f, -.6f); letters(t, "SILVERLINE", 0, 9.95f, -1.0f, 1.55f, 11.5f, kTrim, .22f);
    for (float x = -5.4f; x < 5.6f; x += 1.2f) t.pipe(K::Ironwork, Vec3(x, 8.4f, -1.1f), Vec3(x, 10.6f, -1.1f), .035f, ink::iron, 3);
    letters(t, "PICTURES", 0, 8.2f, -.585f, .62f, 5, kGold, .2f); t.slab(t.glow(), -4.6f, 4.6f, 8.62f, 8.67f, -.58f, -.55f, kWarm, fAll);
    // The booth: windows all round, a stool, a clipboard, a telephone that rings all day.
    const Coat out{ K::Moulded, kTrim * 1.3f }, in{ K::Moulded, ink::cream }; Hand o = h.in(0, 0, -5.0f);
    wallAt(o.trim, -1.1f, 1.1f, 0, 2.7f, 1.35f, 1.5f, { { -.9f, .9f, 1.05f, 2.3f } }, out, in);
    wallAt(o.trim, -1.1f, 1.1f, 0, 2.7f, -1.5f, -1.35f, { { -.45f, .45f, .02f, 2.2f } }, in, out);
    for (float q : { -1.0f, 1.0f }) flank(o.trim, q, q * 1.1f, -1.35f, 1.35f, 0, 2.7f, .13f, { { -1.0f, 1.0f, 1.05f, 2.3f } }, out, in,
        Surface::Stone, true, fT); o.trim.slab(K::GoldLeaf, -1.6f, 1.6f, 2.7f, 2.9f, -2.0f, 2.0f, kGold * .9f, fAll);
    o.solid(-1.6f, 1.6f, 2.7f, 2.9f, -2.0f, 2.0f, Surface::Metal);
    o.kit.slab(K::Wood, -.95f, .95f, .82f, .88f, .85f, 1.34f, ink::oak, fAll); nyshop::stool(o.kit, -.3f, .3f, .6f, ink::wine);
    o.bits.slab(K::Moulded, .1f, .4f, .88f, .9f, .95f, 1.3f, ink::white);
    o.bits.slab(K::Moulded, .55f, .75f, .88f, .98f, 1.0f, 1.2f, ink::red, fAll);
    letters(o.kit, "ALL VISITORS", 0, 2.52f, 1.515f, .2f, 1.9f, ink::cream); h.lamp(0, 2.4f, -5, kWarm, 28, 5);
    h.look(2.4f, 0, -2.2f, "Silverline Pictures. Extras by the side door, stars by the front"); 
    for (float q : { -1.0f, 1.0f }) { k.slab(K::Enamel, q * 1.9f - .15f, q * 1.9f + .15f, 0, 1.05f, -4.0f, -3.7f, ink::yellow);
        h.solid(q * 1.9f - .15f, q * 1.9f + .15f, 0, 1.05f, -4.0f, -3.7f, Surface::Metal);
        for (int i = 0; i < 8; ++i) { const float a = (float)i / 8, c = (float)(i + 1) / 8, up = q > 0 ? 4.6f : .3f, l = q > 0 ? 1.0f : 4.6f;
            k.pipe(K::Metal, Vec3(q * (1.9f + l * a), .95f + up * a, -3.85f), Vec3(q * (1.9f + l * c), .95f + up * c, -3.85f), .05f,
                i & 1 ? ink::red : ink::white, 5); } }
    k.floor(K::Pavement, -7.3f, 7.3f, .2f, .6f, .035f, ink::yellow * .8f);
}

// Offices along Halfmoon Street, 1935: long bands of window, a round corner at each end,
// a tower stepped back towards the top with fins of glass that light up.
void offices(Sheets& s) {
    Hand h = lot(s, 2303, kTowerZ, 1); Pen &b = h.bulk, &t = h.trim, &k = h.kit; const float w = 27, d = 20, high = 8.8f, r = 3.2f;
    b.slab(K::Plaster, -w + r, w - r, 0, high, -d, 0, kStucco, fF | fB | fT);
    b.slab(K::Plaster, -w, -w + r, 0, high, -d, -r, kStucco, fL | fB | fT); b.slab(K::Plaster, w - r, w, 0, high, -d, -r, kStucco, fR | fB | fT);
    h.solid(-w + r, w - r, 0, high + .6f, -d, 0);
    for (float q : { -1.0f, 1.0f }) { h.solid(q > 0 ? w - r : -w, q > 0 ? w : -w + r, 0, high + .6f, -d, -r);
        h.solid(q > 0 ? w - r : -w + .9f, q > 0 ? w - .9f : -w + r, 0, high + .6f, -r, -.9f); }
    // One storey's bands run round the corners: walls, glass and trim by the same path.
    auto band = [&](Pen& p, K skin, float o, float y0, float y1, const Vec3& col, bool top) {
        std::vector<Vec3> path{ Vec3(-w - o, 0, -d) }; for (int i = 0; i <= 6; ++i) { const float a = HALF_PI * (float)i / 6;
            path.push_back(Vec3(-w + r - (r + o) * std::cos(a), 0, -r + (r + o) * std::sin(a)));
        } for (int i = 0; i <= 6; ++i) { const float a = HALF_PI * (float)i / 6;
            path.push_back(Vec3(w - r + (r + o) * std::sin(a), 0, -r + (r + o) * std::cos(a))); } path.push_back(Vec3(w + o, 0, -d));
        for (size_t i = 0; i + 1 < path.size(); ++i) {
            const Vec3 u = path[i], v = path[i + 1], n = cross(v - u, kUp) * -1.0f, out((u.x + v.x) * .5f, 0, (u.z + v.z) * .5f + .5f * d);
            if (length(v - u) < .01f) continue; const Vec3 face = dot(n, out) > 0 ? n : -n;
            p.sheet(p.of(skin), face, u + kUp * y0, v + kUp * y0, v + kUp * y1, u + kUp * y1, col);
            if (top) { const Vec3 c = normalizeSafe(face, kUp) * o;
                p.sheet(p.of(skin), kUp, u + kUp * y1, v + kUp * y1, v - c + kUp * y1, u - c + kUp * y1, col);
                p.sheet(p.of(skin), -kUp, u + kUp * y0, v + kUp * y0, v - c + kUp * y0, u - c + kUp * y0, col * .7f); } }
    };
    for (float q : { -1.0f, 1.0f }) { for (int i = 0; i < 6; ++i) { const float a = HALF_PI * (float)i / 6, c = HALF_PI * (float)(i + 1) / 6;
            auto at = [&](float u, float y) { return Vec3(q * (w - r + r * std::cos(u)), y, -r + r * std::sin(u)); };
            b.sheet(b.of(K::Plaster), Vec3(q * std::cos(a), 0, std::sin(a)), at(a, 0), at(c, 0), at(c, high), at(a, high), kStucco);
            nymesh::tri(b.of(K::Plaster), kUp, b.at(Vec3(q * (w - r), high, -r)), b.at(at(a, high)), b.at(at(c, high)), kStucco); } }
    band(t, K::Stone, .03f, 0, .9f, kTrim, false); for (float y : { 1.3f, 5.2f }) { band(t, K::Metal, .02f, y, y + 1.9f, kPane, false);
        band(t, K::Stone, .16f, y - .16f, y, ink::cream, true); band(t, K::Stone, .22f, y + 1.9f, y + 2.1f, ink::cream, true);
        for (float x = -w + r; x < w - r + .1f; x += 1.55f) k.slab(K::Enamel, x - .03f, x + .03f, y, y + 1.9f, 0, .05f, ink::cream, fAll & ~fB); }
    band(t, K::Stone, .24f, 8.15f, 8.35f, kTrim, true); band(t, K::Metal, .10f, 8.62f, 8.8f, kGold, true);
    // The tower.
    b.slab(K::Plaster, -5.2f, 5.2f, 0, 14.5f, -11, 1.0f, kStucco * 1.04f);
    b.slab(K::Plaster, -4.2f, 4.2f, 14.5f, 16.2f, -10.4f, .4f, kStucco * 1.04f, fStand);
    b.slab(K::Plaster, -3.0f, 3.0f, 16.2f, 17.4f, -9.6f, -.4f, kStucco * 1.08f, fStand); h.solid(-5.2f, 5.2f, 0, 14.5f, -11, 1.0f);
    h.solid(-4.2f, 4.2f, 14.5f, 17.4f, -10.4f, .4f);
    for (int i = 0; i < 5; ++i) { const float x = -3.6f + 1.8f * (float)i, top = 13.6f - .9f * std::fabs((float)i - 2);
        t.slab(K::Stone, x - .28f, x + .28f, 4.6f, top, 1.0f, 1.5f, ink::cream, fAll & ~fB);
        if (i < 4) { t.face(t.glow(), x + .5f, x + 1.3f, 5.0f, 11.4f, 1.02f, Vec3(.30f, .40f, .40f));
            for (float y = 5.8f; y < 11.4f; y += .8f) k.slab(K::GoldLeaf, x + .5f, x + 1.3f, y, y + .05f, 1.0f, 1.06f, kGold, fAll & ~fB); } }
    for (int i = 0; i < 3; ++i) t.slab(K::Stone, -5.3f - .06f * (float)i, 5.3f + .06f * (float)i, 14.0f + .25f * (float)i,
        14.12f + .25f * (float)i, 1.0f, 1.2f, kTrim, fAll & ~fB);
    letters(t, "SILVERLINE", 0, 15.4f, .42f, .95f, 7.8f, kTrim, .22f);
    t.turnedOn(K::Ironwork, 0, 17.4f, kTowerX - 2303, { { 1.3f, 0 }, { 1.3f, .3f }, { .5f, .5f }, { .45f, 1.0f }, { 0, 1.0f } }, ink::iron, 12);
    for (float s_ : { -.82f, .82f }) t.pipe(K::Metal, Vec3(0, 18.3f, kTowerX - 2303) + Vec3(.0f, 0, 0), Vec3(s_ * .9f, 19.0f, kTowerX - 2303),
        .07f, ink::iron, 5);
    // The door under its round canopy; steps, a carpet, planters, two flags.
    t.slab(K::Metal, -1.6f, 1.6f, .02f, 2.9f, 1.0f, 1.06f, kPane, fAll & ~fB);
    for (float x : { -1.6f, 0.0f, 1.6f }) t.slab(K::GoldLeaf, x - .06f, x + .06f, .02f, 2.9f, 1.06f, 1.14f, kGold, fAll & ~fB);
    for (float x : { -.25f, .25f }) k.pipe(K::GoldLeaf, Vec3(x, .9f, 1.2f), Vec3(x, 1.6f, 1.2f), .03f, kGold, 5);
    { std::vector<Vec3> o; for (int i = 0; i <= 14; ++i) { const float a = PI * (float)i / 14;
            o.push_back(Vec3(-3.2f * std::cos(a), 0, 1.0f + 2.5f * std::sin(a)));
        } for (int i = 0; i < 14; ++i) { const Vec3 u = o[(size_t)i], v = o[(size_t)i + 1], c(0, 0, 1.0f);
            nymesh::tri(t.of(K::Plaster), kUp, t.at(c + kUp * 3.6f), t.at(u + kUp * 3.6f), t.at(v + kUp * 3.6f), kTrim);
            nymesh::tri(t.of(K::Moulded), -kUp, t.at(c + kUp * 3.2f), t.at(u + kUp * 3.2f), t.at(v + kUp * 3.2f), ink::cream);
            t.sheet(t.of(K::GoldLeaf), (u + v) * .5f - c, u + kUp * 3.2f, v + kUp * 3.2f, v + kUp * 3.6f, u + kUp * 3.6f, kGold); } }
    k.floor(K::Plaster, -1.3f, 1.3f, 1.06f, 3.6f, .045f, ink::wine * 1.4f); h.street(0, 3.0f, 2.2f, kWarm, 130, 10); Dice g(35);
    for (float q : { -1.0f, 1.0f }) { bed(k, g, q > 0 ? 6.5f : -22.0f, q > 0 ? 22.0f : -6.5f, .35f, 1.5f, q > 0 ? ink::red : ink::yellow);
        k.pipe(K::Enamel, Vec3(q * 4.7f, 9, 1.2f), Vec3(q * 5.6f, 11.6f, 3.4f), .035f, ink::white, 5);
        k.sheet(k.of(K::Plaster), Vec3(1, 0, 0), Vec3(q * 5.5f, 11.4f, 3.2f), Vec3(q * 5.0f, 10.0f, 2.0f), Vec3(q * 5.0f, 8.4f, 2.0f),
            Vec3(q * 5.5f, 9.8f, 3.2f), q > 0 ? kTrim * 1.4f : ink::red, true); }
    h.look(0, 0, 2.6f, "Silverline Pictures, main office. Scripts are returned unread");
    // Behind: a fire stair, plain windows, parked cars of people who matter.
    for (float y : { 1.4f, 5.2f }) for (int i = 0; i < 12; ++i) t.face(t.of(K::Metal), -25.0f + 4.3f * (float)i, -23.0f + 4.3f * (float)i, y,
        y + 1.6f, -d - .02f, kPane, -1);
    static const nystreet::Car car[4] = { nystreet::Car::Saloon, nystreet::Car::Saloon, nystreet::Car::Estate, nystreet::Car::Saloon };
    const Vec3 paint[4] = { ink::red * .9f, ink::black * 2, ink::cream, Vec3(.10f, .26f, .20f) };
    for (int i = 0; i < 4; ++i) { parked(h, -19.0f + 9.5f * (float)i, -d - 3.6f, i & 1 ? 0 : PI, car[i], paint[i]);
        k.floor(K::Plaster, -21.0f + 9.5f * (float)i, -20.9f + 9.5f * (float)i, -d - 6.2f, -d - 1.2f, .04f, ink::white);
        letters(k, i == 0 ? "MR LOCKE" : i == 1 ? "MISS ARDEN" : i == 2 ? "THE BANK" : "WRITER", -19.0f + 9.5f * (float)i, 1.0f, -d - .03f, .3f, 2,
            ink::black * 2, .17f, -1); }
}

// A big drum on four legs, the name round it: seen from the river.
void waterTower(Hand h) {
    Pen &b = h.bulk, &t = h.trim; const Vec3 iron(.30f, .33f, .34f), white(.62f, .62f, .58f); const float y = 22;
    for (float x : { -1.0f, 1.0f }) for (float z : { -1.0f, 1.0f }) {
        b.pipe(K::Metal, Vec3(x * 5.4f, 0, z * 5.4f), Vec3(x * 3.7f, y, z * 3.7f), .24f, iron, 7);
        t.slab(K::Pavement, x * 5.4f - .8f, x * 5.4f + .8f, 0, .6f, z * 5.4f - .8f, z * 5.4f + .8f, kConcrete);
        h.solid(x * 5.1f - .55f, x * 5.1f + .55f, 0, y * .5f, z * 5.1f - .55f, z * 5.1f + .55f, Surface::Metal); }
    for (int j = 0; j < 3; ++j) for (int q = 0; q < 4; ++q) { Pen f = b.in(0, 0, 0, q), g = t.in(0, 0, 0, q);
        const float u = (float)j / 3, v = (float)(j + 1) / 3, a = lerpf(5.4f, 3.7f, u), c = lerpf(5.4f, 3.7f, v);
        if (j) f.pipe(K::Metal, Vec3(-a, y * u, a), Vec3(a, y * u, a), .13f, iron, 5);
        g.pipe(K::Metal, Vec3(-a, y * u, a), Vec3(c, y * v, c), .045f, iron, 4);
        g.pipe(K::Metal, Vec3(a, y * u, a), Vec3(-c, y * v, c), .045f, iron, 4); }
    b.turnedOn(K::Metal, 0, y - 1.6f, 0, { { .6f, 0 }, { 3.6f, .9f }, { 5.2f, 2.0f }, { 5.2f, 8.2f }, { 5.6f, 8.2f }, { 2.6f, 10.3f }, { 0,
                11.0f } }, white, 24); t.turnedOn(K::Metal, 0, y + .6f, 0, { { 5.24f, 0 }, { 5.24f, .9f } }, kTrim, 24);
    b.pipe(K::Metal, Vec3(0, 0, 0), Vec3(0, y - 1.6f, 0), .45f, iron, 9); h.solid(-.5f, .5f, 0, y, -.5f, .5f, Surface::Metal);
    h.solid(-4.2f, 4.2f, y, y + 7, -4.2f, 4.2f, Surface::Metal);
    t.turnedOn(K::Metal, 0, y - .1f, 0, { { 6.2f, 0 }, { 6.2f, .12f }, { 5.1f, .12f } }, iron, 24);
    for (int i = 0; i < 24; ++i) { const float a = TWO_PI * (float)i / 24, c = TWO_PI * (float)(i + 1) / 24;
        const Vec3 u(6.1f * std::cos(a), y, 6.1f * std::sin(a)), v(6.1f * std::cos(c), y, 6.1f * std::sin(c));
        t.pipe(K::Metal, u, u + kUp * 1.1f, .03f, iron, 3); t.pipe(K::Metal, u + kUp * 1.1f, v + kUp * 1.1f, .03f, iron, 3); }
    // Letters each on its own bit of the curve, twice round.
    for (int q = 0; q < 2; ++q) { const char* n = "SILVERLINE"; for (int i = 0; n[i]; ++i) { const char one[2] = { n[i], 0 };
            const float a = PI * (float)q + HALF_PI - ((float)i - 4.5f) * .235f; Pen g = b.turned(std::sin(a) * 5.24f, 0, std::cos(a) * 5.24f, a);
            letters(g, one, 0, y + 4.0f, .02f, 1.9f, 1.2f, kTrim, .22f); } }
    ladder(t, 0, 5.9f, 3, y, iron, 1, true); t.slab(t.glow(), -.2f, .2f, y + 9.4f, y + 9.8f, -.2f, .2f, ink::red * 1.6f, fAll);
}

// A sound stage, seen from outside. h: the middle of its front. `open`: hollow, its big door drawn aside.
void stage(Hand h, int number, bool barrelled, bool open) {
    Pen &b = h.bulk, &t = h.trim, &k = h.kit; const float w = kStageHalf, d = kStageDeep, high = kStageHigh;
    const Vec3 wall = number % 2 ? Vec3(.52f, .46f, .35f) : Vec3(.40f, .44f, .43f); uint32_t seed = 400u + (uint32_t)number;
    const Coat out{ K::Plaster, wall }, in{ K::Plaster, Vec3(.10f, .10f, .11f) };
    const std::vector<Way> ways = open ? std::vector<Way>{ { -4.0f, 4.0f, .02f, 7.4f }, { 12.0f, 13.3f, .02f, 2.4f } } : std::vector<Way>{};
    wallAt(b, -w, w, 0, high, -.4f, 0, ways, out, in, Surface::Concrete, open);
    wallAt(b, -w, w, 0, high, -d, -d + .4f, open ? std::vector<Way>{ { -13.3f, -12.0f, .02f, 2.4f } } : std::vector<Way>{}, in, out,
        Surface::Concrete, open);
    for (float q : { -1.0f, 1.0f }) flank(b, q, q * w, .4f, d - .4f, 0, high, .4f, {}, out, in, Surface::Concrete, open, fT);
    if (!open) h.solid(-w, w, 0, high, -d, 0, Surface::Concrete);
    if (barrelled) { barrel(b, -w, w, -d, 0, high, 5.2f, { K::Brushed, kSteel * 1.5f }, { K::Brushed, Vec3(.11f, .11f, .12f) }, 12);
        for (float z : { -d, 0.0f }) for (int i = 0; i < 12; ++i) {
            const float a = PI * (float)i / 12, c = PI * (float)(i + 1) / 12, o = z < -1 ? -1.0f : 1.0f;
            nymesh::tri(b.of(K::Plaster), b.f.z * o, b.at(Vec3(0, high, z)), b.at(Vec3(-w * std::cos(a), high + 5.3f * std::sin(a), z)),
                b.at(Vec3(-w * std::cos(c), high + 5.3f * std::sin(c), z)), wall * .93f);
            if (open) nymesh::tri(b.of(K::Plaster), b.f.z * -o, b.at(Vec3(0, high, z - .3f * o)),
                b.at(Vec3(-w * std::cos(a), high + 5.2f * std::sin(a), z - .3f * o)),
                b.at(Vec3(-w * std::cos(c), high + 5.2f * std::sin(c), z - .3f * o)), in.col); } }
    else { const int n = 6; for (int i = 0; i < n; ++i) { const float z0 = -d + d * (float)i / n, z1 = z0 + d / n;
            b.sheet(b.of(K::Metal), Vec3(0, 1, .4f), Vec3(-w, high, z1), Vec3(w, high, z1), Vec3(w, high + 3.4f, z0 + .02f),
                Vec3(-w, high + 3.4f, z0 + .02f), kSteel * 1.4f);
            b.sheet(b.of(K::Metal), Vec3(0, 0, -1), Vec3(-w, high, z0 + .02f), Vec3(w, high, z0 + .02f), Vec3(w, high + 3.4f, z0 + .02f),
                Vec3(-w, high + 3.4f, z0 + .02f), kPane * 1.7f);
            for (int j = 1; j < 14; ++j) t.slab(K::Metal, -w + 3 * (float)j - .05f, -w + 3 * (float)j + .05f, high, high + 3.3f, z0 - .04f,
                z0 + .02f, ink::white, fF | fB | fR | fL);
            for (float q : { -1.0f, 1.0f }) nymesh::tri(b.of(K::Plaster), b.f.x * q, b.at(Vec3(q * w, high, z0 + .02f)),
                b.at(Vec3(q * w, high, z1)), b.at(Vec3(q * w, high + 3.4f, z0 + .02f)), wall * .93f);
        } h.solid(-w, w, high, high + 1.7f, -d, 0, Surface::Metal); }
    // Buttresses, a gutter; the number; the big door on its rail.
    for (int i = 0; i <= 6; ++i) { const float x = -w + .5f + (2 * w - 1) * (float)i / 6;
        if (std::fabs(x) > 10 || i == 3) { if (i == 3 || i == 1) continue;
            t.slab(K::Plaster, x - .35f, x + .35f, 0, high, 0, .35f, wall * .9f, fSides);
        } } for (float q : { -1.0f, 1.0f }) { Pen f = beside(t, q, q * w);
        for (int i = 0; i <= 7; ++i) { const float x = q * (.5f + (d - 1) * (float)i / 7);
            f.slab(K::Plaster, x - .35f, x + .35f, 0, high, 0, .4f, wall * .9f, fSides | fT); } }
    t.slab(K::Metal, -w - .1f, w + .1f, high - .2f, high + .02f, 0, .4f, kTrim, fAll & ~fB);
    t.disc(t.of(K::Plaster), Vec3(-15.5f, 8.6f, .02f), Vec3(0, 0, 1), 3.0f, kTrim, 28); char n[4]; std::snprintf(n, sizeof n, "%d", number);
    letters(t, n, -15.5f, 8.6f, .04f, 3.8f, 3.4f, ink::cream, .2f); letters(t, "STAGE", -15.5f, 4.9f, .03f, .9f, 4.6f, kTrim, .2f);
    const float x0 = open ? 4.3f : -4.2f, x1 = x0 + 8.4f; t.slab(K::Ironwork, -4.6f, 13.2f, 7.8f, 8.05f, .02f, .42f, ink::iron, fAll & ~fB);
    t.slab(K::Metal, x0, x1, .1f, 7.8f, .10f, .36f, kTrim * 1.2f, fAll);
    for (int i = 0; i < 7; ++i) t.slab(K::Metal, x0 + .3f + 1.2f * (float)i, x0 + .42f + 1.2f * (float)i, .3f, 7.6f, .36f, .42f, kTrim,
        fAll & ~fB); if (open) h.solid(x0, x1, 0, 7.8f, .1f, .36f, Surface::Metal);
    // The small door people use, with a red lamp over it that means it.
    const float dx = 12.65f; if (!open) t.slab(K::Ironwork, dx - .65f, dx + .65f, .02f, 2.4f, .36f, .42f, ink::iron, fAll & ~fB);
    k.slab(k.glow(), dx - .22f, dx + .22f, 2.75f, 3.05f, open ? .04f : .42f, open ? .24f : .6f, number == 2 || open ? ink::neonRed : ink::red *
        .3f, fAll & ~fB); board(k, "SILENCE", dx, 3.45f, open ? .03f : .42f, 1.9f, .5f, ink::white, ink::red, "WHEN LAMP IS LIT");
    h.street(dx, 3.9f, 1.4f, kWarm, 90, 9); h.street(-15.5f, 11.5f, 2.0f, kWarm, 160, 14);
    // Ducts and a chiller at the side, a ladder to the roof, vents on it.
    Pen f = beside(t, 1, w); f.slab(K::Brushed, 8.0f, 9.4f, 4.5f, 5.9f, .4f, 1.7f, ink::steel, fAll);
    f.slab(K::Brushed, 9.4f, 26, 4.6f, 5.8f, .5f, 1.6f, ink::steel * 1.1f, fAll); f.slab(K::Brushed, 18, 23, 0, 2.6f, .5f, 2.6f, ink::steel * .9f);
    f.slab(K::Brushed, 8.1f, 9.3f, 0, 4.5f, .5f, 1.6f, ink::steel * .9f, fSides);
    for (int i = 0; i < 3; ++i) f.disc(f.of(K::Ironwork), Vec3(19.0f + 1.5f * (float)i, 2.62f, 1.5f), Vec3(0, 1, 0), .6f, ink::iron, 12);
    h.solid(w + .4f, w + 2.6f, 0, 2.6f, -23, -18, Surface::Metal); ladder(f, 30, .55f, 0, high + .6f, ink::iron, 1, true);
    if (barrelled) for (int i = 0; i < 4; ++i) t.turnedOn(K::Metal, 0, high + 5.2f, -7.0f - 13.0f * (float)i, { { .7f, 0 }, { .7f, .9f }, { 1.2f,
                1.0f }, { .2f, 1.6f }, { 0, 1.6f } }, ink::steel, 10);
    // Outside the door: carts, cases, a coil of cable, a rack of clothes.
    if (!open) { for (int i = 0; i < 4; ++i) { const float x = 5.5f + 1.1f * (float)(i % 2);
            k.slab(K::Moulded, x - .5f, x + .5f, i < 2 ? .15f : .97f, i < 2 ? .95f : 1.7f, .7f, 1.4f, i & 1 ? ink::black * 3 : ink::blue * .8f,
                fAll); } h.solid(5.0f, 7.1f, 0, 1.7f, .7f, 1.4f, Surface::Metal);
        for (int i = 0; i < 6; ++i) nyshop::shirt(k, 8.6f + .32f * (float)i, 1.75f, 1.1f, .5f, .9f, nystreet::carPaint(seed) * 1.3f, i & 1);
        k.pipe(K::Chrome, Vec3(8.3f, 1.85f, 1.1f), Vec3(10.5f, 1.85f, 1.1f), .02f, ink::chrome, 4);
        for (float x : { 8.3f, 10.5f }) k.pipe(K::Chrome, Vec3(x, .05f, 1.1f), Vec3(x, 1.85f, 1.1f), .02f, ink::chrome, 4); }
}

// The star's caravan: rounded, aluminium, steps, an awning, a name in a star.
void trailer(Hand h, const char* who, const Vec3& stripe) {
    Pen &t = h.trim, &k = h.kit; const float l = 3.6f, w = 1.25f;
    t.slab(K::Brushed, -l, l, .5f, 2.6f, -w, w, ink::steel * 1.2f, fF | fB | fU);
    t.slab(K::Brushed, -l + .3f, l - .3f, 2.6f, 2.85f, -w + .25f, w - .25f, ink::steel * 1.25f, fStand);
    for (float q : { -1.0f, 1.0f }) {
        t.sheet(t.of(K::Metal), Vec3(q, 0, 0), Vec3(q * l, .5f, -w), Vec3(q * l, .5f, w), Vec3(q * l, 2.6f, w), Vec3(q * l, 2.6f, -w),
            ink::steel * 1.1f); t.sheet(t.of(K::Brushed), Vec3(0, 1, q), Vec3(-l, 2.6f, q * w), Vec3(l, 2.6f, q * w),
            Vec3(l - .3f, 2.85f, q * (w - .25f)), Vec3(-l + .3f, 2.85f, q * (w - .25f)), ink::steel * 1.2f);
        t.sheet(t.of(K::Metal), Vec3(q, 1, 0), Vec3(q * l, 2.6f, -w), Vec3(q * l, 2.6f, w), Vec3(q * (l - .3f), 2.85f, w - .25f),
            Vec3(q * (l - .3f), 2.85f, -w + .25f), ink::steel * 1.2f); t.face(t.of(K::Plaster), -l, l, 1.05f, 1.25f, q * (w + .01f), stripe, q); }
    for (float x : { -.9f, .1f }) for (float q : { -1.0f, 1.0f }) tyre(k, Vec3(x, .36f, q * (w - .12f)), Vec3(1, 0, 0) * 0 + Vec3(0, 0, 1), .36f,
        .22f, true); k.pipe(K::Ironwork, Vec3(l, .55f, 0), Vec3(l + 1.0f, .5f, 0), .05f, ink::iron, 4);
    k.pipe(K::Ironwork, Vec3(l + .9f, 0, 0), Vec3(l + .9f, .5f, 0), .04f, ink::iron, 4);
    k.slab(K::Brushed, 1.2f, 2.0f, .55f, 2.35f, w, w + .04f, ink::steel, fAll & ~fB);
    for (int i = 0; i < 5; ++i) { const float a = TWO_PI * (float)i / 5 + HALF_PI;
        nymesh::tri(k.of(K::Metal), k.f.z, k.at(Vec3(1.6f + .10f * std::cos(a - .63f), 1.8f + .10f * std::sin(a - .63f), w + .05f)),
            k.at(Vec3(1.6f + .10f * std::cos(a + .63f), 1.8f + .10f * std::sin(a + .63f), w + .05f)),
            k.at(Vec3(1.6f + .25f * std::cos(a), 1.8f + .25f * std::sin(a), w + .05f)), kGold);
    } k.disc(k.of(K::GoldLeaf), Vec3(1.6f, 1.8f, w + .05f), Vec3(0, 0, 1), .11f, kGold, 5);
    letters(k, who, 1.6f, 1.35f, w + .05f, .14f, .72f, ink::black);
    for (float x : { -2.4f, -.6f }) { k.slab(K::Metal, x - .6f, x + .6f, 1.45f, 2.2f, w, w + .03f, kPane, fAll & ~fB);
        k.face(k.of(K::Plaster), x - .56f, x - .2f, 1.5f, 2.15f, w + .035f, stripe * 1.2f); }
    for (int i = 0; i < 2; ++i) k.slab(K::Metal, 1.2f, 2.0f, 0, .42f - .2f * (float)i, w + .04f + .3f * (float)i, w + .34f + .3f * (float)i,
        ink::iron); k.sheet(k.of(K::Plaster), Vec3(0, 1, .3f), Vec3(-3.2f, 2.5f, w), Vec3(.9f, 2.5f, w), Vec3(.9f, 2.15f, w + 1.9f),
        Vec3(-3.2f, 2.15f, w + 1.9f), stripe, true);
    for (float x : { -3.15f, .85f }) k.pipe(K::Brushed, Vec3(x, 0, w + 1.85f), Vec3(x, 2.15f, w + 1.85f), .02f, ink::steel, 4);
    h.solid(-l, l, 0, 2.85f, -w, w, Surface::Metal);
}
} // namespace

void studios(const Here&, NyDetail& out) {
    Sheets s(out, .56f, .45f);
    const NyRect& r = kStudios;
    // Tarmac, the wall round it all (its posters on Halfmoon Street), the ways in.
    for (float x = 2168; x < 2305; x += 27.4f) { Hand h = lot(s, x + 13.7f, 1657);
        h.trim.floor(K::Pavement, -13.7f, 13.7f, -10, 10, .03f, kTarmac);
        for (int i = 0; i < 4; ++i) h.kit.floor(K::Pavement, -12.5f + 6.8f * (float)i, -9.5f + 6.8f * (float)i, -.08f, .08f, .042f,
            ink::white * .9f); }
    for (int i = 0; i < 6; ++i) { const float a = r.x0 + 1 + 52.0f * (float)i; outerWall(lot(s, a + 26, r.z1 - .5f), -26, 26, false, 5u);
        outerWall(lot(s, a + 26, r.z0 + .5f, 2), -26, 26, false, 6u); }
    for (int i = 0; i < 3; ++i) { const float a = r.z0 + 1 + 51.3f * (float)i;
        outerWall(lot(s, r.x0 + 1, a + 25.65f, 3), -25.65f, 25.65f, false, 7u); }
    outerWall(lot(s, r.x1 - .8f, 1645.4f, 1), -1.2f, 1.2f, false, 8u); outerWall(lot(s, r.x1 - .8f, 1702.5f, 1), -34.5f, 34.5f, true, 9u);
    outerWall(lot(s, r.x1 - .8f, 1585.6f, 1), -2.8f, 2.8f, false, 10u);
    gate(s); offices(s); waterTower(lot(s, 2291, 1718));
    stage(lot(s, 2249, kAveS), 1, true, false); stage(lot(s, 2199, kAveS), 2, false, false); stage(lot(s, 2249, kAveN, 2), 3, true, true);
    stage(lot(s, 2199, kAveN, 2), 4, false, false);
    stageInside(lot(s, 2249, kAveN, 2)); propStore(lot(s, 2291, kAveN + 3, 2));
    // On the avenue: a lorry of lamps, a generator, a trolley, stars' trailers beyond.
    lorry(lot(s, 2222, 1651.6f, 3), Load::Box, ink::white, ink::black * 4, "SILVERLINE LIGHTING"); { Hand g = lot(s, 2234.5f, 1651.2f, 3);
        g.trim.slab(K::Enamel, -1.0f, 1.0f, .5f, 2.2f, -1.9f, 1.9f, ink::green * 1.5f, fAll);
        for (float x : { -1.0f, 1.0f }) tyre(g.kit, Vec3(x, .36f, 0), Vec3(1, 0, 0), .36f, .22f, true);
        letters(g.kit, "HUSH", 0, 1.4f, 1.92f, .5f, 1.6f, ink::cream); g.solid(-1.1f, 1.1f, 0, 2.2f, -1.9f, 1.9f, Surface::Metal); }
    static const struct { const char* who; Vec3 c;
    } stars[5] = { { "V. ARDEN", ink::red }, { "R. LOCKE", ink::blue }, { "THE TWINS", ink::mint }, { "DR GOAT", ink::orange }, {
            "STUNTS", ink::black * 3 } };
    for (int i = 0; i < 5; ++i) { Hand h = lot(s, 2112 + 11.0f * (float)i, 1662, 2); trailer(h, stars[i].who, stars[i].c);
        if (i == 1) directorsChair(h, -1.5f, 2.6f, 0, "LOCKE", ink::blue, "Sit in Mr Locke's chair"); if (i % 2 == 0) { Dice g(90u + (uint32_t)i);
            nyshop::plant(h.kit, g, 2.9f, 0, 2.0f, .7f, ink::cream); } }
    place(out, NyUse::Look, Vec3(2145, 0, 1658), "Dr Goat. Seven pictures, no complaints");
    place(out, NyUse::Work, Vec3(2300.5f, 0, 1660.5f), "Silverline gate: stills to be taken", HALF_PI, (int)JobKind::Photo);
    westernStreet(s); parisCorner(s); propsYard(s); seaTank(lot(s, 1998, 1657, 1));

}
}} // namespace pm::queenspart
