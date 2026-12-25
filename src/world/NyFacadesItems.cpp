#include "NyFacadesItems.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace pm {
namespace nyfront {
using namespace nymesh;

// ================================ the wall ===================================
// A bracket: deep at the top, gone at the bottom. There are thousands: 4 triangles.
void console(SimpleMeshData& m, const Frame& f, float x, float top, float drop, float out, float half, const Vec3& col) {
    const float low = top - drop;
    facing(m, f.n - kUp, f.at(x - half, low, .03f), f.at(x + half, low, .03f), f.at(x + half, top, out), f.at(x - half, top, out), col * 1.1f);
    for (float s : { -1.0f, 1.0f })
        tri(m, f.r * s, f.at(x + s * half, top, 0), f.at(x + s * half, top, out), f.at(x + s * half, low, .03f), col * .8f);
}

void dentils(SimpleMeshData& m, const Frame& f, float x0, float x1, float y, float pitch, const Vec3& col) {
    const int n = std::max(1, (int)((x1 - x0) / pitch));
    for (int i = 0; i < n; ++i)
        crate(m, f, lerpf(x0, x1, ((float)i + .5f) / (float)n), y, .10f, pitch * .27f, .04f, .11f, col, Cheeks);
}

void cornice(Pen& bulk, Pen& fine, const Frame& f, float half, float e0, float e1, float y,
             const Bays& b, int each, const Vec3& col, NySkin skin) {
    SimpleMeshData& m = bulk.of(skin);
    const float x0 = -half + .01f - e0, x1 = half - .01f + e1, x = .5f * (x0 + x1), w = .5f * (x1 - x0);
    crate(m, f, x, y + .46f, .30f, w, .12f, .42f, col, Front | Top | Bottom | Left | Right);
    crate(m, f, x, y + .67f, .25f, w, .09f, .33f, col * 1.06f, Front | Top | Left | Right);
    SimpleMeshData& s = fine.of(skin);
    crate(s, f, x, y + .02f, .10f, w - (e0 + e1 > 0 ? .3f : 0.0f), .07f, .16f, col * .92f, Front | Top | Bottom);
    for (int i = 0; i <= b.cols; i += each) console(s, f, b.pier(i) * .995f, y + .34f, .32f, .62f, .13f, col * .96f);
}

// The other way to end a wall: a raised panel with fins, stepping up to the middle.
void decoCrest(Pen& p, const Frame& f, float half, float y, const Vec3& col, NySkin skin, Dice& g) {
    SimpleMeshData& m = p.of(skin);
    const float w = std::min(half * .55f, 5.0f), h = g.in(1.5f, 2.3f);
    crate(m, f, 0, y + .5f * h, -.10f, w, .5f * h, .17f, col, All & ~Bottom);
    crate(m, f, 0, y + .5f * h + .35f, -.10f, w * .6f, .5f * h + .35f, .21f, col * 1.06f, All & ~Bottom);
    const int n = 3;
    for (int i = 0; i < n; ++i) {
        const float t = (float)(i - 1), up = h + .95f - .45f * std::fabs(t);
        crate(m, f, t * w * .48f, y + .5f * up - .05f, .10f, .10f, .5f * up, .14f, col * .85f, Cheeks | Top);
    }
    for (float s : { -1.0f, 1.0f }) star(p.metal(), f, s * w * .8f, y + h * .55f, .10f, .28f, Vec3(.45f, .33f, .10f));
}

void quoins(SimpleMeshData& m, const Frame& f, float half, float y0, float y1, const Vec3& col) {
    int k = 0;
    for (float y = y0 + .3f; y < y1 - .3f; y += 1.30f, ++k)
        for (float s : { -1.0f, 1.0f }) {
            const float w = (k & 1) ? .15f : .21f;
            crate(m, f, s * (half - w), y, .07f, w, .36f, .06f, col, Front | (s > 0 ? Left : Right));
        }
}

void belt(SimpleMeshData& m, const Frame& f, float half, float y, const Vec3& col) {
    crate(m, f, 0, y, .05f, half - .01f, .10f, .07f, col, Front | Top | Bottom);
}

void downpipe(SimpleMeshData& m, const Frame& f, float x, float y0, float y1, const Vec3& col) {
    crate(m, f, x, .5f * (y0 + y1), .17f, .05f, .5f * (y1 - y0), .05f, col, Cheeks);
    // The hopper it hangs from, and the shoe that spits on the pavement.
    const float t = y1 + .30f, w = .17f, d = .30f;
    facing(m, f.n, f.at(x - .06f, y1 - .05f, .23f), f.at(x + .06f, y1 - .05f, .23f), f.at(x + w, t, d), f.at(x - w, t, d), col);
    for (float s : { -1.0f, 1.0f })
        facing(m, f.r * s, f.at(x + s * .06f, y1 - .05f, .02f), f.at(x + s * .06f, y1 - .05f, .23f), f.at(x + s * w, t, d), f.at(x + s * w, t, .02f), col);
    facing(m, f.n + kUp, f.at(x - .05f, y0 + .02f, .22f), f.at(x + .05f, y0 + .02f, .22f), f.at(x + .05f, y0 - .10f, .36f), f.at(x - .05f, y0 - .10f, .36f), col);
}

// =============================== on the wall =================================
void cooler(SimpleMeshData& m, const Frame& f, float x, float sill, float half, const Vec3& col) {
    const float w = std::min(half * .86f, .36f);
    crate(m, f, x, sill + .20f, .22f, w, .19f, .22f, col, Hung);
    sheet(m, f, x, sill + .20f, .452f, w * .84f, .13f, kLouvre);
}

// Stairs from one iron balcony to the next, and the drop ladder under the lowest.
void escape(SimpleMeshData& m, const Frame& f, const Bays& b, int lift) {
    for (int r = 0; r + 1 < b.floors; ++r) {
        const float s = ((r + lift) & 1) ? -1.0f : 1.0f;
        const Vec3 a = f.at(b.balcony - s * .85f, b.y(r) - b.h, .78f), c = f.at(b.balcony + s * .75f, b.y(r + 1) - b.h - .10f, .78f);
        // The outer string, treads seen from the pavement below, and a handrail.
        facing(m, f.n, a + f.n * .25f, c + f.n * .25f, c + f.n * .25f - kUp * .15f, a + f.n * .25f - kUp * .15f, kIron);
        for (int i = 1; i <= 4; ++i) {
            const Vec3 q = lerp(a, c, (float)i / 5.0f) - kUp * .05f;
            facing(m, -kUp, q - f.r * .12f - f.n * .25f, q + f.r * .12f - f.n * .25f, q + f.r * .12f + f.n * .25f, q - f.r * .12f + f.n * .25f, kIron);
        }
        facing(m, f.n, a + f.n * .25f + kUp * .8f, c + f.n * .25f + kUp * .8f, c + f.n * .25f + kUp * .75f, a + f.n * .25f + kUp * .75f, kIron);
    }
    const float y = b.y(0) - b.h - .10f;
    ladder(m, f.at(b.balcony + .6f, y - 1.0f, 1.13f), f.at(b.balcony + .6f, y + 1.0f, 1.13f), f.n, kIron, .4f);
}

void flagpole(Pen& p, const Frame& f, float x, float y, int look) {
    SimpleMeshData& m = p.metal();
    const Vec3 a = f.at(x, y, .02f), b = f.at(x, y + 1.7f, 2.1f);
    crate(m, f, x, y, .10f, .10f, .16f, .10f, kIron, Hung);
    pipe(m, a, b, .045f, .03f, kPale, 4);
    cloth(m, f.at(x, y + 1.35f, .06f), lerp(a, b, .55f), Vec3(0, .03f, 0), kIron);
    nyroof::flag(p.of(NySkin::Plaster), lerp(a, b, .97f), lerp(a, b, .30f), 1.15f, look);
}

// The fire department's siamese: a plate, two capped brass mouths.
void standpipe(Pen& p, const Frame& f, float x) {
    SimpleMeshData& m = p.metal();
    const Vec3 brass(.48f, .30f, .07f), red(.45f, .035f, .025f);
    sheet(m, f, x, .78f, .03f, .15f, .19f, brass);
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 a = f.at(x + s * .05f, .75f, .03f), b = f.at(x + s * .11f, .71f, .25f);
        pipe(m, a, b, .05f, .055f, brass, 5);
        disc(m, b, normalize(b - a), .056f, red, 5);
    }
}

void canopy(Pen& p, const Frame& f, int number, Dice& g) {
    static const Vec3 kCanvas[4] = { { .03f, .12f, .08f }, { .26f, .03f, .035f }, { .03f, .05f, .16f }, { .07f, .07f, .07f } };
    const Vec3 col = kCanvas[g.n(4)], brass(.50f, .36f, .12f);
    SimpleMeshData& m = p.of(NySkin::Plaster);
    const float w = 1.0f, eave = 2.50f, z0 = .20f, z1 = 2.85f;
    // Under the iron marquee of the door: a shallow barrel in four strips.
    const float px[5] = { -w, -.55f * w, 0, .55f * w, w }, py[5] = { eave, eave + .29f, eave + .38f, eave + .29f, eave };
    for (int i = 0; i < 4; ++i)
        for (float s : { 1.0f, -1.0f }) {
            const Vec3 o = (kUp + f.r * (.35f * (px[i] + px[i + 1]))) * s, lift = kUp * (s > 0 ? 0.0f : -.015f);
            facing(m, o, f.at(px[i], py[i], z0) + lift, f.at(px[i + 1], py[i + 1], z0) + lift, f.at(px[i + 1], py[i + 1], z1) + lift, f.at(px[i], py[i], z1) + lift, s > 0 ? col : col * .7f);
        }
    for (int i = 1; i < 4; ++i)
        tri(m, f.n, f.at(-w, eave, z1), f.at(px[i], py[i], z1), f.at(px[i + 1], py[i + 1], z1), col);
    for (float s : { -1.0f, 1.0f }) cloth(m, f.at(s * w, eave, z0), f.at(s * w, eave, z1), Vec3(0, -.20f, 0), col);
    cloth(m, f.at(-w, eave, z1), f.at(w, eave, z1), Vec3(0, -.20f, 0), col);
    char text[8];
    std::snprintf(text, sizeof text, "%d", number);
    letters(m, f, 0, eave - .16f, z1 + .012f, .24f, text, Vec3(.68f, .64f, .52f), Letters::Flat, .17f);
    for (float s : { -1.0f, 1.0f }) {
        pipe(p.metal(), f.at(s * (w - .05f), 0, z1 - .06f), f.at(s * (w - .05f), eave, z1 - .06f), .03f, .03f, brass, 4);
        p.solid(f, s * (w - .05f), 1.2f, z1 - .06f, .04f, 1.2f, .04f);
    }
    crate(p.p.glow, f, 0, eave + .30f, 1.5f, .10f, .03f, .5f, kWarm, Bottom | Left | Right);
}

namespace {
struct SignTint { Vec3 board, ink; };
const SignTint kSigns[] = {
    { { .42f, .035f, .03f }, { .70f, .66f, .54f } }, { { .03f, .10f, .22f }, { .70f, .70f, .66f } }, { { .62f, .56f, .42f }, { .06f, .04f, .03f } },
    { { .04f, .16f, .09f }, { .66f, .54f, .22f } },  { { .58f, .38f, .04f }, { .05f, .04f, .04f } }, { { .05f, .05f, .055f }, { .66f, .64f, .60f } } };
}

// A board on an iron arm, read from both ways along the pavement. Its foot is over 3 m.
void hangingSign(Pen& p, const Frame& f, float x, float y, const char* word, Dice& g) {
    SimpleMeshData& m = p.metal();
    const SignTint& t = kSigns[g.n(6)];
    const float w = std::max(.42f, std::min(.62f, .085f * (float)std::strlen(word) + .06f)), h = g.in(.26f, .36f), zc = .30f + w;
    crate(m, f, x, y + h + .16f, .5f * (zc + w), .025f, .025f, .5f * (zc + w), kIron, Front | Left | Right);
    cloth(m, f.at(x, y + h + .62f, .05f), f.at(x, y + h + .16f, zc + w * .6f), Vec3(0, -.03f, 0), kIron);
    crate(m, f, x, y, zc, .04f, h, w, t.board, All);
    for (float s : { -.7f, .7f }) cloth(m, f.at(x, y + h + .15f, zc + s * w), f.at(x, y + h + .15f, zc + s * w + .03f), Vec3(0, -.16f, 0), kIron);
    for (float s : { -1.0f, 1.0f }) {
        const Frame q(f.at(x, y, zc), f.r * s);
        const float lh = lettersFit(word, 1.8f * w, h * 1.1f);
        letters(p.of(NySkin::Metal), q, 0, -.5f * lh, .048f, lh, word, t.ink);
    }
}

// The tall ones, letters one under another, tubes alight.
void bladeSign(Pen& p, const Frame& f, float x, float y, float room, const char* word, Dice& g) {
    SimpleMeshData& m = p.metal();
    const int n = (int)std::strlen(word);
    const float cell = std::min(1.05f, room / ((float)n + .5f)), h = .5f * ((float)n + .5f) * cell, w = std::min(.52f, cell * .55f), zc = .34f + w;
    const SignTint& t = kSigns[g.n(6)];
    static const Vec3 night[4] = { { 1.0f, .16f, .08f }, { 1.0f, .60f, .16f }, { .30f, .75f, 1.0f }, { 1.0f, .25f, .55f } };
    const Vec3 tube = night[g.n(4)];
    crate(m, f, x, y + h, zc, .13f, h, w, t.board, All);
    crate(m, f, x, y + 2 * h + .10f, zc, .16f, .10f, w + .08f, t.ink * .8f, All);
    for (float q : { .12f, .5f, .88f }) crate(m, f, x, y + 2 * h * q, .17f, .05f, .05f, .18f, kIron, Top | Bottom | Left | Right);
    for (float s : { -1.0f, 1.0f }) {
        const Frame q(f.at(x, y, zc), f.r * s);
        for (int i = 0; i < n; ++i) {
            const char one[2] = { word[i], 0 };
            const float at = 2 * h - cell * ((float)i + 1.15f);
            letters(m, q, 0, at, .14f, cell * .80f, one, t.ink, Letters::Flat, .20f);
            letters(p.p.glow, q, 0, at, .165f, cell * .80f, one, tube, Letters::Flat, .06f);
        }
        for (float e : { -1.0f, 1.0f }) sheet(p.p.glow, q, e * (w - .05f), h, .142f, .018f, h - .08f, tube);
    }
}

void star(SimpleMeshData& m, const Frame& f, float x, float y, float z, float r, const Vec3& col) {
    for (int i = 0; i < 4; ++i) {                               // four points round a boss
        const float a = HALF_PI * (float)i, w = .24f;
        auto at = [&](float t, float q) { return f.at(x + std::cos(t) * q, y + std::sin(t) * q, z); };
        const Vec3 tip = at(a, r), l = at(a - w * 3.0f, r * .36f), k = at(a + w * 3.0f, r * .36f);
        tri(m, f.n, tip, l, k, col);
        tri(m, f.n, f.at(x, y, z + .02f), l, k, col * 1.2f);
    }
}

void hoist(Pen& p, const Frame& f, float x, float y) {
    SimpleMeshData& m = p.metal();
    crate(m, f, x, y, .70f, .07f, .11f, .72f, kIron, Hung);
    pipe(m, f.at(x - .05f, y - .28f, 1.15f), f.at(x + .05f, y - .28f, 1.15f), .15f, .15f, kZinc * .7f, 8);
    for (float s : { -.055f, .055f }) disc(m, f.at(x + s, y - .28f, 1.15f), f.r * s, .15f, kZinc * .6f, 8);
    cloth(m, f.at(x, y - .10f, 1.08f), f.at(x, y - .10f, 1.22f), Vec3(0, -.32f, 0), kIron);
    cloth(m, f.at(x, y - .28f, 1.28f), f.at(x, y - .28f, 1.31f), Vec3(0, -1.5f, 0), kTimber);
}

// The street front of a warehouse has no windows in the middle of its first two
// floors. Steel shutters, a door, a canopy on rods, and the firm in paint above.
void loadingFront(Pen& p, const Frame& f, float half, float high, int firm, Dice& g) {
    SimpleMeshData& m = p.metal();
    const float room = std::min(4.95f, half - .55f);
    if (room < 1.8f) return;
    static const Vec3 kPaint[5] = { { .30f, .31f, .31f }, { .10f, .17f, .15f }, { .28f, .07f, .045f }, { .10f, .13f, .20f }, { .36f, .33f, .25f } };
    const Vec3 paint = kPaint[g.n(5)];
    const bool two = room > 4.0f;
    const float sw = two ? 1.62f : std::min(1.7f, room - 1.1f), side = g.chance(.5f) ? 1.0f : -1.0f;
    auto shutter = [&](float x) {
        const float h = 1.50f, open = g.chance(.2f) ? g.in(.5f, 1.1f) : 0.0f;
        sheet(m, f, x, h, .04f, sw + .12f, h, kIron);
        if (open > 0.0f) sheet(m, f, x, .5f * open + .02f, .055f, sw, .5f * open, Vec3(.02f, .02f, .022f));
        sheet(m, f, x, .5f * (2 * h + open), .075f, sw, .5f * (2 * h - open), paint);
        for (float y = open + .08f; y < 2.0f * h; y += .95f) sheet(m, f, x, y, .095f, sw, .05f, paint * .66f);
        crate(m, f, x, 2 * h + .16f, .15f, sw + .14f, .18f, .16f, paint * .8f, Front | Bottom | Left | Right);
        crate(p.of(NySkin::Plaster), f, x, .12f, .22f, sw + .05f, .12f, .20f, Vec3(.30f, .29f, .27f), Front | Top);
    };
    float door;
    if (two) { shutter(-3.05f); shutter(3.05f); door = 0.0f; }
    else { const float x = side * (room - sw - .12f); shutter(x); door = -side * (room - .52f); }
    sheet(m, f, door, 1.12f, .05f, .56f, 1.12f, kIron);
    sheet(m, f, door, 1.04f, .075f, .45f, 1.02f, paint * .6f);
    crate(m, f, door, 2.62f, .22f, .10f, .05f, .18f, kIron, Front | Top | Bottom);
    sheet(p.p.glow, f, door, 2.62f, .405f, .08f, .035f, kWarm);
    // The canopy, above the band at 3.54.
    if (g.chance(.25f)) {
        const float cw = room, deep = 1.0f;
        crate(m, f, 0, 3.80f, deep + .02f, cw, .07f, deep, kZinc * .7f, Hung);
        crate(m, f, 0, 3.78f, 2 * deep + .04f, cw + .02f, .14f, .03f, kIron, Front | Back | Left | Right);
        for (float x : { -cw + .25f, cw - .25f }) {
            cloth(m, f.at(x, 5.0f, .05f), f.at(x, 3.92f, 2 * deep - .1f), Vec3(0, -.04f, 0), kIron);
        }
    }
    // Paint on brick: a band of colour and the name of a firm.
    if (high > 7.4f && g.chance(.15f)) {
        const SignTint& t = kSigns[g.n(6)];
        const char* name = nyroof::brand(firm);
        SimpleMeshData& w = p.of(NySkin::Plaster);
        const float lh = lettersFit(name, 2.0f * room - .5f, 1.05f), y = 5.85f;
        sheet(w, f, 0, y, .035f, room, .5f * lh + .22f, t.board * .9f);
        letters(w, f, 0, y - .5f * lh, .055f, lh, name, t.ink * .92f, Letters::Flat, .18f);
    }
}

// ================================ blind walls ================================
// The flues of a party wall, standing out of it and going on up past the parapet.
void breast(Pen& p, const Frame& f, float x, float y0, float y1, float half, const Vec3& brick, Dice& g) {
    const float d = .19f;
    crate(p.of(NySkin::Brick), f, x, .5f * (y0 + y1), d - .02f, half, .5f * (y1 - y0), d + .02f, brick, Cheeks | Back);
    crate(p.of(NySkin::Plaster), f, x, y1 + .06f, d, half + .08f, .07f, d + .09f, Vec3(.30f, .28f, .26f));
    const int pots = 1 + g.n(2);
    for (int i = 0; i < pots; ++i) {
        const float px = x + (pots == 1 ? 0.0f : lerpf(-half + .15f, half - .15f, (float)i / (float)(pots - 1)));
        pipe(p.of(NySkin::Plaster), f.at(px, y1 + .10f, d), f.at(px, y1 + g.in(.45f, .7f), d), .14f, .09f, Vec3(.40f, .19f, .11f), 4);
    }
}
void patch(SimpleMeshData& m, const Frame& f, float x, float y, float w, float h, float lift, const Vec3& col) {
    sheet(m, f, x, y, lift, w, h, col);
}
void grille(SimpleMeshData& m, const Frame& f, float x, float y, float w, float h) {
    sheet(m, f, x, y, .075f, w, h, kZinc * .8f);
    sheet(m, f, x, y, .090f, w * .8f, h * .75f, kLouvre);
}
// A kitchen's exhaust: a square duct up the wall and a cowl over the roof.
void flue(SimpleMeshData& m, const Frame& f, float x, float y0, float y1) {
    crate(m, f, x, .5f * (y0 + y1), .20f, .20f, .5f * (y1 - y0), .16f, kZinc, Cheeks | Back);
    for (float y = y0 + 1.0f; y < y1 - .3f; y += 2.6f) crate(m, f, x, y, .19f, .23f, .03f, .19f, kIron, Cheeks | Top);
    crate(m, f, x, y1 + .16f, .20f, .30f, .05f, .26f, kZinc * .8f, All);
    crate(m, f, x, y1 + .05f, .20f, .12f, .07f, .10f, kIron, Cheeks | Back);
}

// Sixty years in the weather: the paint is halfway back to the brick.
void ghostSign(Pen& p, const Frame& f, float x, float y, float w, float h, const Vec3& wall, int ad, Dice& g) {
    SimpleMeshData& m = p.of(NySkin::Brick);
    static const Vec3 kOld[4] = { { .60f, .57f, .50f }, { .16f, .22f, .30f }, { .48f, .36f, .12f }, { .10f, .10f, .10f } };
    const int k = g.n(4);
    const Vec3 ground = lerp(wall, kOld[k], .55f), ink = lerp(wall, k == 0 || k == 2 ? Vec3(.05f, .06f, .09f) : Vec3(.72f, .68f, .58f), .70f);
    sheet(m, f, x, y, .030f, w, h, ground);
    const char* a = nyroof::brand(ad);
    const char* b = nyroof::brandLine(ad);
    const bool lines = h > .85f;
    const float ha = lettersFit(a, 1.86f * w, lines ? h * 1.0f : h * 1.45f), hb = lines ? lettersFit(b, 1.75f * w, h * .42f) : 0.0f;
    const float gap = lines ? .16f * h : 0.0f, all = ha + gap + hb;
    letters(m, f, x, y + .5f * all - ha, .045f, ha, a, ink, Letters::Flat, .18f);
    if (lines) letters(m, f, x, y - .5f * all, .045f, hb, b, ink, Letters::Flat, .16f);
    // Bricks that lost it altogether.
    for (int i = 0; i < 2; ++i) sheet(m, f, x + g.in(-.8f, .8f) * w, y + g.in(-.8f, .8f) * h, .060f, g.in(.08f, .16f) * w, g.in(.05f, .10f) * h, wall * g.in(.9f, 1.1f));
}

} // namespace nyfront
} // namespace pm
