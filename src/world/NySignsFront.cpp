// NySignsFront.cpp - the name over a shop, its window, the lettering on both.
#include "NySignsFront.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nysign {
using S = NySkin;

SimpleMeshData& skin(NyPart* p, NySkin s) { return p->of(s); }
float bright(const Vec3& c) { return .3f * c.x + .6f * c.y + .1f * c.z; }
Vec3 inkOn(const Vec3& board) { return bright(board) > .25f ? hue::black : hue::cream; }

namespace {
// Lettering in two parts when a name is too long for its board: the first words small above.
struct Halves { std::string small, large; };
Halves halve(const std::string& s, Look look, float room, float high) {
    if (signtype::fit(s.c_str(), signtype::face(look), room, high) > high * .62f) return { "", s };
    const size_t mid = s.find(' ', s.size() / 3);
    if (mid == std::string::npos || mid + 2 >= s.size()) return { "", s };
    return { s.substr(0, mid), s.substr(mid + 1) };
}

// A goose neck over a painted board, its light only on the board.
void gooseneck(const Inks& k, const Wall& w, float x, float y, float z) {
    const std::vector<Pt> arm = arc(0, 0, .20f, .16f, PI, .15f * PI, 3);
    SimpleMeshData& m = skin(k.fine, S::Metal);
    for (size_t i = 0; i + 1 < arm.size(); ++i) nymesh::beam(m, w.at(x, y + arm[i].y, z + .20f + arm[i].x),
        w.at(x, y + arm[i + 1].y, z + .20f + arm[i + 1].x), .011f, hue::iron);
    const Vec3 c = w.at(x, y + .04f, z + .38f);
    nymesh::lathe(m, c, { { .085f, -.045f }, { .018f, .04f } }, hue::bottle * 1.6f, 6);
    nymesh::facing(k.fine->glow, Vec3(0, -1, 0), c + w.u * .06f + w.n * .06f - kUpward * .044f, c - w.u * .06f + w.n * .06f - kUpward * .044f,
        c - w.u * .06f - w.n * .06f - kUpward * .044f, c + w.u * .06f - w.n * .06f - kUpward * .044f, Vec3(.60f, .44f, .24f));
}

void name(const Inks& k, const Span& s, const Shop& shop, const Trade& t, Dice& g) {
    const Make make = !s.lit || t.make == Make::Channel || t.make == Make::Box || t.make == Make::Neon ? t.make : shop.seed & 2 ? Make::Neon
        : Make::Box;
    const Wall& w = s.wall;
    const float hx = s.half + .06f, mid = .5f * (s.name0 + s.name1), hy = .5f * (s.name1 - s.name0), z0 = s.nameZ,
        deep = std::max(make == Make::Box ? .10f : .045f, s.tower ? .085f : 0), face = z0 + 2 * deep;
    Vec3 board = t.board, ink = t.ink;
    if (g.chance(.3f)) std::swap(board, ink);                       // the same trade, the other way round
    if (std::max(bright(board), bright(ink)) < 2.6f * std::min(bright(board), bright(ink))) ink = inkOn(board);
    const bool lone = hx > 3.2f && t.tube != Tube::None && make != Make::Enamel;       // room for a picture beside the name
    const float left = lone ? 2 * hy : 0, room = 2 * hx - .30f - 1.6f * left, x = .5f * left;
    Letters l;
    l.look = t.look; l.room = room; l.high = hy * 1.02f;
    const Halves h = halve(shop.name, t.look, room, l.high);
    const float base = h.small.empty() ? mid - .5f * l.high : mid - hy * .72f;
    if (!h.small.empty()) l.high = hy * .86f;
    Letters q = l;
    q.high = hy * .34f; q.fine = 4;
    SimpleMeshData& back = skin(k.mid,
        make == Make::Painted || make == Make::Gilt ? S::SignBoard : make == Make::Enamel ? S::Enamel : S::Metal);
    SimpleMeshData& paint = skin(k.mid, S::Plaster);
    SimpleMeshData& glow = k.mid->glow;
    const Vec3 ground = make == Make::Neon || make == Make::Channel ? lerp(hue::black, board, .22f) : board;
    box(back, w, 0, mid, z0 + deep, hx, hy, deep, ground, FaceTop | FaceBottom | FaceFront | FaceLeft | FaceRight);
    switch (make) {
    case Make::Painted: {
        for (float e : { -1.0f, 1.0f }) box(back, w, 0, mid + e * (hy - .025f), face + .012f, hx, .028f, .012f, ink * .8f);
        Letters d = l; d.fine = 4;                                  // a dropped shadow, as sign painters do it
        const float drop = .035f * l.high;
        if (s.rich) text(paint, w, h.large, x + drop, base - drop, face + .004f, d, lerp(ground, hue::black, .6f));
        text(paint, w, h.large, x, base, face + .013f, l, ink);
        if (!h.small.empty()) text(paint, w, h.small, x, mid + hy * .42f, face + .006f, q, ink);
        break; }
    case Make::Gilt:
        frame(paint, w, 0, mid, face + .006f, hx - .05f, hy - .05f, .018f, hue::gold);
        text(paint, w, h.large, x, base, face + .006f, l, bright(board) > .3f ? hue::brass : hue::gold);
        if (!h.small.empty()) text(paint, w, h.small, x, mid + hy * .42f, face + .006f, q, hue::gold);
        break;
    case Make::Enamel:
        frame(paint, w, 0, mid, face + .006f, hx - .04f, hy - .04f, .035f, ink);
        for (float e : { -1.0f, 1.0f }) for (float f : { -1.0f, 1.0f }) round(back, w, e * (hx - .13f), mid + f * (hy - .13f), face + .008f, .022f,
            .022f, hue::steel, 6);
        text(paint, w, h.large, x, base, face + .006f, l, ink);
        if (!h.small.empty()) text(paint, w, h.small, x, mid + hy * .42f, face + .006f, q, ink);
        break;
    case Make::Channel: {                                           // letters like shallow tins, lit inside
        Letters d = l;
        d.deep = s.rich ? .06f : .012f;
        const Vec3 lit = bright(ink) < .1f ? hue::white : ink;
        text(glow, w, h.large, x, base, face, d, lit * .75f);
        if (!h.small.empty()) text(paint, w, h.small, x, mid + hy * .42f, face + .006f, q, hue::white);
        box(skin(k.mid, S::Brushed), w, 0, mid - hy + .02f, face + .015f, hx, .015f, .015f, hue::steel);
        break; }
    case Make::Box: {                                               // a sheet of opal plastic with tubes behind it
        const bool pale = bright(board) > .25f;
        sheet(glow, w, 0, mid, face + .004f, hx - .035f, hy - .035f, board * (pale ? .13f : .45f));
        frame(skin(k.mid, S::Brushed), w, 0, mid, face + .008f, hx, hy, .038f, hue::steel);
        text(pale ? paint : glow, w, h.large, x, base, face + .012f, l, pale ? inkOn(board) : lerp(ink, hue::white, .5f));
        if (!h.small.empty()) text(pale ? paint : glow, w, h.small, x, mid + hy * .42f, face + .012f, q, pale ? inkOn(board) : hue::white);
        break; }
    default: {
        const int c = g.n(8);
        Letters d = l;
        d.high *= .92f;
        neonText(glow, w, h.large, x, base + .02f, face + .03f, d, .014f + .012f * hy, tube::of(c));
        if (!h.small.empty()) neonText(glow, w, h.small, x, mid + hy * .42f, face + .03f, q, .010f, tube::of(c + 3));
        std::vector<Pt> rim{ { -hx + .06f, mid - hy + .06f }, { hx - .06f, mid - hy + .06f }, { hx - .06f, mid + hy - .06f },
            { -hx + .06f, mid + hy - .06f } };
        neon(glow, w, rim, 0, 0, face + .02f, 1, .012f, tube::of(c + 4), true);
        break; }
    }
    if (lone) {
        const float px = -hx + .15f + hy;
        if (make == Make::Neon) tubePicture(glow, w, t.tube, px, mid, face + .03f, 1.55f * hy, .013f);
        else { round(paint, w, px, mid, face + .007f, hy * .86f, hy * .86f, ink, 16);
            paintedPicture(paint, w, t.tube, px, mid, face + .012f, 1.25f * hy, .022f, ground); }
    }
    if (s.rich && (make == Make::Painted || make == Make::Gilt || make == Make::Enamel)) {
        const int n = std::max(1, (int)std::lround(hx * .75f));
        for (int i = 0; i < n; ++i) gooseneck(k, w, hx * (2 * ((float)i + .5f) / (float)n - 1), s.name1 - .02f, z0 + deep);
    }
}

// ---- in the window ----------------------------------------------------------
// The glass is a picture of a room, so all of this stands on it in low relief:
// nothing comes further out than the bars between the panes.
bool tallSet(Dress d) { return d == Dress::Hams || d == Dress::Pots || d == Dress::Dolls || d == Dress::Frames || d == Dress::Blinds; }
constexpr float kSill = .47f, kZ = .060f, kDeep = .020f;

struct Pane {
    const Inks& k; const Wall& w; Dice& g; float x, half;                  // the middle of the pane, half its width
    SimpleMeshData& of(NySkin s) { return skin(k.fine, s); }
    void block(NySkin s, float dx, float y, float hx, float hy, const Vec3& c, float out = 0) {
        box(of(s), w, x + dx, y, kZ + kDeep + out, hx, hy, kDeep, c, FaceFront | FaceTop | FaceLeft | FaceRight); }
    void shelf(float y) { block(S::Planks, 0, y, half - .05f, .014f, hue::timber * 1.4f); }
    void disc(float dx, float y, float r, const Vec3& c, float out = 0, int n = 9) {
        round(of(S::Plaster), w, x + dx, y, kZ + .010f + out, r, r, c, n); }
    void shape(const std::vector<Pt>& p, float dx, float y, float size, const Vec3& c, float out = 0, NySkin s = S::Plaster) {
        cut(of(s), w, p, x + dx, y, kZ + .010f + out, size, c); }
};

Vec3 gay(Dice& g) {                                                 // one of the colours things come in
    static const Vec3 all[10] = { hue::red, hue::orange, hue::yellow, hue::green, hue::teal, hue::blue, hue::pink, hue::cream, hue::violet,
        hue::sky };
    return all[g.n(10)];
}

void bottleAt(Pane& p, float dx, float y, float h, const Vec3& c) {
    static const std::vector<Pt> body{ { -.13f, 0 }, { .13f, 0 }, { .13f, .55f }, { .05f, .72f }, { .05f, 1 }, { -.05f, 1 }, { -.05f, .72f },
        { -.13f, .55f } };
    p.shape(body, dx, y, h, c); sheet(p.of(S::Plaster), p.w, p.x + dx, y + .32f * h, kZ + .016f, .12f * h, .12f * h,
        p.g.chance(.6f) ? hue::paper : hue::gold);
}

void dressPane(Pane& p, Dress d, int index) {
    Dice& g = p.g;
    const float H = p.half - .06f;
    auto row = [&](float step, auto&& f) { const int n = std::max(1, (int)(2 * H / step));
        for (int i = 0; i < n; ++i) f(-H + 2 * H * ((float)i + .5f) / (float)n, i); };
    switch (d) {
    case Dress::Shelves: case Dress::Jars:
        for (float y : { kSill, .86f, 1.25f }) { if (y > kSill) p.shelf(y - .014f);
            row(.17f, [&](float x, int) { const float h = g.in(.09f, .15f);
            if (d == Dress::Jars) { p.block(S::Plaster, x, y + h, .055f, h, gay(g));
            p.block(S::Brushed, x, y + 2 * h + .015f, .045f, .015f, hue::steel); }
            else { p.block(S::Plaster, x, y + h, .065f, h, gay(g));
            sheet(p.of(S::Paper), p.w, p.x + x, y + h, kZ + 2 * kDeep + .004f, .045f, h * .4f, hue::paper); } }); }
        break;
    case Dress::Bottles:
        for (float y : { kSill, .92f, 1.37f }) { if (y > kSill) p.shelf(y - .014f);
            row(.12f, [&](float x, int) {
            static const Vec3 glass[4] = { hue::bottle * 2, hue::wine * 1.3f, Vec3(.40f, .20f, .05f), hue::cream * .8f };
            bottleAt(p, x, y, g.in(.30f, .40f), glass[g.n(4)]); }); }
        break;
    case Dress::Bread:
        for (float y : { kSill, .84f, 1.20f }) { if (y > kSill) p.shelf(y - .014f); const int kind = g.n(3);
            row(kind == 2 ? .09f : .23f, [&](float x, int) { const Vec3 crust = lerp(Vec3(.42f, .22f, .08f), Vec3(.58f, .38f, .17f), g.f());
            if (kind == 2) p.shape({ { -.03f, 0 }, { .03f, 0 }, { .035f, .30f }, { 0, .33f }, { -.035f, .30f } }, x, y, 1, crust);
                else { p.shape(smooth({ { -.10f, 0 }, { .10f, 0 }, { .115f, .06f }, { .05f, .115f }, { -.05f, .115f }, { -.115f, .06f } }, true, 2),
                x, y, 1, crust); for (int i = -1; i <= 1; ++i) stroke(p.of(S::Plaster), p.w, { { -.015f, .04f }, { .015f, .09f } },
                p.x + x + .045f * (float)i, y, kZ + .015f, 1, .010f, hue::cream); } }); }
        break;
    case Dress::Cakes: {
        p.shelf(1.02f);
        const Vec3 icing = g.chance(.5f) ? hue::pink : hue::white;
        for (int i = 0; i < 3; ++i) { p.block(S::Plaster, 0, kSill + .07f + .13f * (float)i, H * (.72f - .2f * (float)i), .065f,
            i & 1 ? icing : hue::white);
            for (float x = -H * (.66f - .2f * (float)i); x < H * (.70f - .2f * (float)i); x += .07f) p.disc(x, kSill + .125f + .13f * (float)i,
            .022f, i & 1 ? hue::white : icing, .036f, 6); }
        row(.16f, [&](float x, int) { p.shape({ { -.05f, 0 }, { .05f, 0 }, { .06f, .06f }, { -.06f, .06f } }, x, 1.035f, 1, hue::timber);
            p.disc(x, 1.12f, .055f, gay(g), .002f); p.disc(x, 1.18f, .015f, hue::red, .006f, 6); });
        break; }
    case Dress::Hats:
        for (float y : { .72f, 1.18f }) row(.34f,
            [&](float x, int i) { const Vec3 felt = lerp(gay(g), hue::black, .45f); p.block(S::Planks, x, y - .12f, .010f, .12f, hue::timber);
            p.shape(smooth({ { -.15f, .02f }, { 0, -.012f }, { .15f, .02f }, { .09f, .035f }, { .075f, i & 1 ? .15f : .12f },
            { 0, i & 1 ? .165f : .125f }, { -.075f, .15f }, { -.09f, .035f } }, true, 2), x, y, 1, felt);
            sheet(p.of(S::Plaster), p.w, p.x + x, y + .045f, kZ + .016f, .078f, .012f, gay(g)); });
        break;
    case Dress::Shoes:
        for (float y : { kSill, .80f, 1.10f, 1.40f }) { if (y > kSill) p.shelf(y - .014f); const Vec3 c = gay(g); const bool heel = g.chance(.5f);
            row(.27f, [&](float x, int) {
            p.shape(heel ? std::vector<Pt>{ { -.09f, 0 }, { -.075f, 0 }, { -.065f, .06f }, { .03f, 0 }, { .10f, 0 }, { .10f, .02f }, { .03f, .045f },
            { -.05f, .12f }, { -.095f, .12f } }
            : std::vector<Pt>{ { -.09f, 0 }, { .10f, 0 }, { .10f, .035f }, { .02f, .07f }, { -.02f, .13f }, { -.09f, .13f } }, x, y, 1,
            lerp(c, hue::black, .3f)); }); }
        break;
    case Dress::Books:
        for (float y : { kSill, .84f, 1.21f }) { if (y > kSill) p.shelf(y - .014f); float x = -H;
            while (x < H - .05f) { const float w = g.in(.014f, .032f), h = g.in(.10f, .15f);
            if (g.chance(.12f)) { p.block(S::Plaster, x + .07f, y + .11f, .065f, .10f, gay(g));
            sheet(p.of(S::Paper), p.w, p.x + x + .07f, y + .13f, kZ + 2 * kDeep + .004f, .04f, .022f, hue::paper); x += .15f; continue; }
            p.block(S::Moulded, x + w, y + h, w, h, lerp(gay(g), hue::black, .3f)); x += 2 * w + .003f; } }
        break;
    case Dress::Hams:
        bar(p.of(S::Brushed), p.w, { p.x - H, 2.02f }, kZ + .02f, { p.x + H, 2.02f }, kZ + .02f, .012f, hue::steel);
        row(.19f, [&](float x, int i) { const float h = g.in(.26f, .46f);
            stroke(p.of(S::Plaster), p.w, { { x, 2.02f }, { x, 1.95f } }, p.x, 0, kZ + .008f, 1, .008f, hue::cream);
            if (i % 3 == 2) p.shape(smooth({ { -.02f, 0 }, { .02f, 0 }, { .09f, -.22f }, { .05f, -.36f }, { -.05f, -.36f }, { -.09f, -.22f } }, true,
            2), x, 1.95f, 1, Vec3(.42f, .15f, .10f));
            else p.block(S::Plaster, x, 1.95f - .5f * h, .035f, .5f * h, i & 1 ? Vec3(.36f, .09f, .06f) : Vec3(.44f, .22f, .13f)); });
        row(.30f, [&](float x, int) { p.shape(smooth({ { -.12f, 0 }, { .12f, 0 }, { .13f, .06f }, { .02f, .11f }, { -.12f, .08f } }, true, 2), x,
            kSill, 1, Vec3(.48f, .10f, .08f));
            stroke(p.of(S::Plaster), p.w, { { -.08f, .05f }, { .02f, .075f }, { .10f, .04f } }, p.x + x, kSill, kZ + .016f, 1, .014f, hue::cream); });
        break;
    case Dress::Fish:
        p.shape({ { -H, 0 }, { H, 0 }, { H, .16f }, { -H, .30f } }, 0, kSill, 1, Vec3(.56f, .62f, .66f), -.004f);
        for (float y : { kSill + .07f, kSill + .20f }) row(.34f,
            [&](float x, int) { const Vec3 c = g.chance(.3f) ? Vec3(.60f, .25f, .16f) : Vec3(.36f, .42f, .46f);
            p.shape(smooth({ { -.12f, 0 }, { -.05f, .04f }, { .06f, .03f }, { .10f, .005f }, { .145f, .04f }, { .145f, -.035f }, { .10f, -.005f },
            { .06f, -.03f }, { -.05f, -.04f } }, true, 2), x, y, 1, c); p.disc(x - .09f, y + .008f, .008f, hue::black, .006f, 6); });
        break;
    case Dress::Fruit:
        for (int r = 0; r < 4; ++r) { const Vec3 c = gay(g);
            row(.11f, [&](float x, int) {
            p.disc(x + (r & 1 ? .03f : -.03f), kSill + .05f + .09f * (float)r, .052f, c * g.in(.8f, 1.05f), .002f * (float)r, 8); }); }
        break;
    case Dress::Jewels:
        p.block(S::Plaster, 0, kSill + .10f, H, .10f, hue::navy); p.block(S::Plaster, 0, kSill + .27f, H * .8f, .07f, hue::navy);
        row(.20f, [&](float x, int i) { const float y = i & 1 ? kSill + .27f : kSill + .11f;
            stroke(p.of(S::Plaster), p.w, arc(0, 0, .05f, .06f, PI, TWO_PI, 8), p.x + x, y + .02f, kZ + 2 * kDeep + .004f, 1, .008f, hue::gold);
            p.disc(x, y - .045f, .014f, i % 3 ? hue::sky : hue::red, .040f, 6); });
        for (float x : { -.5f, .5f }) {
            p.shape(smooth({ { -.05f, 0 }, { .05f, 0 }, { .10f, .10f }, { .035f, .16f }, { .03f, .24f }, { -.03f, .24f }, { -.035f, .16f },
            { -.10f, .10f } }, true, 2), x * H, kSill + .36f, 1, hue::black * 1.6f);
            stroke(p.of(S::Plaster), p.w, arc(0, .16f, .06f, .07f, PI, TWO_PI, 8), p.x + x * H, kSill + .36f, kZ + .018f, 1, .009f, hue::gold); }
        break;
    case Dress::Dolls: {                                            // figures without heads, dressed
        const int n = H > .55f ? 2 : 1;
        for (int i = 0; i < n; ++i) {
            const float x = n == 1 ? 0 : H * ((float)i - .5f); const Vec3 c = gay(g), c2 = gay(g); const bool skirt = g.chance(.6f);
            p.block(S::Brushed, x, kSill + .24f, .012f, .24f, hue::steel); p.disc(x, kSill + .02f, .09f, hue::steel);
            p.shape(skirt ? smooth({ { -.24f, 0 }, { .24f, 0 }, { .09f, .52f }, { -.09f, .52f } }, false, 2)
                : std::vector<Pt>{ { -.13f, -.06f }, { -.02f, -.06f }, { 0, .40f }, { .02f, -.06f }, { .13f, -.06f }, { .11f, .52f }, { -.11f, .52f }
                }, x, kSill + .30f, 1, c2);
            p.shape({ { -.09f, 0 }, { .09f, 0 }, { .15f, .30f }, { .26f, .06f }, { .30f, .10f }, { .20f, .46f }, { .06f, .54f }, { 0, .47f },
                { -.06f, .54f }, { -.20f, .46f }, { -.30f, .10f }, { -.26f, .06f }, { -.15f, .30f } }, x, kSill + .80f, 1, c, .003f);
            p.shape(smooth({ { -.03f, 0 }, { .03f, 0 }, { .03f, .07f }, { 0, .09f }, { -.03f, .07f } }, true, 2), x, kSill + 1.30f, 1, hue::cream);
            sheet(p.of(S::Moulded), p.w, p.x + x, kSill + .82f, kZ + .020f, .092f, .018f, hue::black);
        }
        break; }
    case Dress::Toys:
        p.shelf(1.00f);
        if (index & 1) { p.block(S::Moulded, -.12f, kSill + .09f, .16f, .05f, hue::red);
            p.block(S::Plaster, .02f, kSill + .19f, .06f, .06f, hue::red); p.block(S::Metal, -.22f, kSill + .18f, .02f, .05f, hue::black);
            for (float x : { -.22f, -.08f, .04f }) p.disc(x, kSill + .04f, .04f, hue::black, .04f);
            p.block(S::Moulded, .26f, kSill + .10f, .12f, .06f, hue::blue);
            for (float x : { .19f, .33f }) p.disc(x, kSill + .04f, .04f, hue::black, .04f); }
        else { const Vec3 fur = lerp(hue::timber, hue::pine, g.f()); p.disc(0, kSill + .13f, .13f, fur, 0, 12);
            p.disc(0, kSill + .32f, .095f, fur, .004f, 12);
            for (float e : { -1.0f, 1.0f }) { p.disc(e * .075f, kSill + .40f, .035f, fur, .002f);
            p.disc(e * .035f, kSill + .335f, .011f, hue::black, .010f, 6); p.disc(e * .12f, kSill + .19f, .042f, fur, .006f);
            p.disc(e * .08f, kSill + .03f, .05f, fur, .008f); } p.disc(0, kSill + .295f, .04f, hue::cream, .008f);
            p.disc(0, kSill + .31f, .013f, hue::black, .012f, 6); }
        row(.20f, [&](float x, int i) { if (i % 3 == 0) p.disc(x, 1.09f, .07f, gay(g), 0, 12);
            else if (i % 3 == 1) for (int b = 0; b < 3; ++b) p.block(S::Plaster, x + .015f * (float)(b % 2), 1.05f + .072f * (float)b, .035f, .035f,
            gay(g)); else { p.shape({ { 0, .22f }, { .08f, .11f }, { 0, 0 }, { -.08f, .11f } }, x, 1.03f, 1, gay(g)); } });
        break;
    case Dress::Phones:
        for (float y : { kSill + .02f, .92f, 1.32f }) { if (y > .6f) p.shelf(y - .014f);
            row(.19f, [&](float x, int) { p.block(S::Metal, x, y + .11f, .052f, .10f, hue::black);
            sheet(p.k.fine->glow, p.w, p.x + x, y + .115f, kZ + 2 * kDeep + .004f, .044f, .082f, lerp(gay(g), hue::sky, .4f) * .5f); }); }
        break;
    case Dress::Flowers:
        row(.24f, [&](float x, int) { p.shape({ { -.06f, 0 }, { .06f, 0 }, { .085f, .20f }, { -.085f, .20f } }, x, kSill, 1,
            g.chance(.5f) ? hue::steel : hue::brick, .004f); const Vec3 c = gay(g);
            for (int i = 0; i < 6; ++i) { const float a = g.in(-.7f, .7f), r = g.in(.14f, .32f), fx = std::sin(a) * r, fy = .20f + std::cos(a) * r;
            stroke(p.of(S::Plaster), p.w, { { 0, .18f }, { fx, fy } }, p.x + x, kSill, kZ + .006f, 1, .009f, hue::green);
            p.disc(x + fx, kSill + fy, .034f, c, .004f + .003f * (float)(i % 3), 7); p.disc(x + fx, kSill + fy, .012f, hue::yellow, .015f, 5); } });
        break;
    case Dress::Records:
        for (float y : { kSill + .02f, .86f, 1.25f }) row(.34f,
            [&](float x, int) { p.block(S::Moulded, x, y + .15f, .15f, .15f, lerp(gay(g), hue::black, g.f() * .4f)); const Vec3 c = gay(g);
            if (g.chance(.5f)) round(p.of(S::Plaster), p.w, p.x + x, y + .15f, kZ + 2 * kDeep + .004f, .09f, .09f, c, 12);
            else cut(p.of(S::Plaster), p.w, { { -.11f, -.11f }, { .11f, -.11f }, { .11f, .02f }, { -.11f, .10f } }, p.x + x, y + .15f,
            kZ + 2 * kDeep + .004f, 1, c); });
        break;
    case Dress::Frames:
        for (int i = 0; i < 4; ++i) { const float hx = g.in(.12f, .22f), hy = g.in(.12f, .20f), x = H * (i & 1 ? .5f : -.5f),
            y = i < 2 ? .78f : 1.35f; p.block(S::Wood, x, y, hx, hy, g.chance(.5f) ? hue::gold : hue::black);
            sheet(p.of(S::Plaster), p.w, p.x + x, y, kZ + 2 * kDeep + .004f, hx - .03f, hy - .03f, gay(g));
            cut(p.of(S::Plaster), p.w, { { -1, -.8f }, { 1, -.8f }, { 1, 0 }, { .3f, .5f }, { -.3f, -.1f }, { -1, .3f } }, p.x + x, y,
            kZ + 2 * kDeep + .008f, std::min(hx, hy) - .035f, gay(g)); }
        break;
    case Dress::Lamps: {
        const float x = H * .45f; p.disc(x, kSill + .012f, .10f, hue::iron); p.block(S::Ironwork, x, kSill + .42f, .010f, .42f, hue::brass);
        p.shape({ { -.17f, 0 }, { .17f, 0 }, { .09f, .24f }, { -.09f, .24f } }, x, kSill + .82f, 1, hue::cream);
        sheet(p.k.fine->glow, p.w, p.x + x, kSill + .93f, kZ + .018f, .085f, .09f, Vec3(.34f, .24f, .12f));
        p.shape(smooth({ { -.26f, 0 }, { .26f, 0 }, { .28f, .20f }, { .20f, .22f }, { .18f, .48f }, { -.18f, .48f }, { -.20f, .22f }, { -.28f, .20f }
            }, true, 2), -H * .35f, kSill + .08f, 1, gay(g));
            for (float e : { -.18f, .18f }) p.block(S::Planks, -H * .35f + e, kSill + .04f, .014f, .04f, hue::timber);
        break; }
    case Dress::Music: {
        const Vec3 c = g.chance(.5f) ? hue::timber * 1.6f : hue::red;
        for (float x : { -.45f, .45f }) {
            p.shape(smooth({ { -.12f, 0 }, { .12f, 0 }, { .15f, .14f }, { .09f, .25f }, { .12f, .38f }, { .05f, .44f }, { -.05f, .44f },
            { -.12f, .38f }, { -.09f, .25f }, { -.15f, .14f } }, true, 2), x * H, kSill + .05f, 1, x < 0 ? c : hue::pine);
            p.disc(x * H, kSill + .27f, .045f, hue::black, .004f); p.block(S::Wood, x * H, kSill + .72f, .018f, .26f, hue::black * 1.5f);
            p.block(S::Planks, x * H, kSill + 1.02f, .030f, .055f, hue::timber); }
        break; }
    case Dress::Tools:
        p.block(S::Wood, 0, 1.02f, H, .42f, hue::pine * .8f, -.016f);
        row(.17f, [&](float x, int i) { const int what = (i + index) % 4;
            if (what == 0) { p.block(S::Wood, x, .98f, .012f, .15f, hue::pine, .012f); p.block(S::Metal, x, 1.15f, .06f, .025f, hue::steel, .012f); }
            else if (what == 1) { p.shape({ { -.02f, -.18f }, { .02f, -.18f }, { .02f, .08f }, { .05f, .14f }, { .02f, .19f }, { .012f, .13f },
            { -.012f, .13f }, { -.02f, .19f }, { -.05f, .14f }, { -.02f, .08f } }, x, 1.02f, 1, hue::steel, .030f, S::Brushed); }
            else if (what == 2) { p.shape({ { -.03f, .06f }, { .03f, .06f }, { .06f, -.22f }, { -.06f, -.16f } }, x, 1.10f, 1, hue::steel, .030f,
            S::Metal); p.block(S::Wood, x, 1.21f, .035f, .045f, hue::red, .012f); } else p.disc(x, 1.05f, .07f, gay(g), .030f, 10); });
        row(.22f, [&](float x, int) { p.block(S::Metal, x, kSill + .09f, .085f, .09f, gay(g)); });
        break;
    case Dress::Curtain: {                                          // a rail and half a curtain: one is being looked at while eating
        const Vec3 c = lerp(gay(g), hue::white, .25f);
        bar(p.of(S::Metal), p.w, { p.x - H, 1.18f }, kZ + .025f, { p.x + H, 1.18f }, kZ + .025f, .010f, hue::brass);
        row(.075f, [&](float x, int i) {
            sheet(p.of(S::Plaster), p.w, p.x + x, .82f, kZ + (i & 1 ? .010f : .018f), H / (float)std::max(1, (int)(2 * H / .075f)), .35f,
            i & 1 ? c : c * .82f); });
        break; }
    case Dress::Heads:
        for (int i = 0; i < 4; ++i) { const float x = H * (i & 1 ? .5f : -.5f), y = i < 2 ? .74f : 1.26f;
            static const Vec3 face[4] = { { .52f, .36f, .27f }, { .30f, .18f, .12f }, { .44f, .28f, .19f }, { .58f, .42f, .33f } };
            static const Vec3 hair[4] = { { .05f, .03f, .02f }, { .20f, .10f, .04f }, { .46f, .33f, .12f }, { .30f, .06f, .03f } };
            p.block(S::Moulded, x, y, .17f, .22f, lerp(gay(g), hue::white, .5f), -.014f); const int k = g.n(4);
            p.shape(smooth({ { -.11f, -.10f }, { -.12f, .06f }, { 0, .15f }, { .12f, .06f }, { .11f, -.10f }, { .06f, -.12f }, { -.06f, -.12f } },
                true, 2), x, y, 1, hair[g.n(4)], .012f);
                p.shape(smooth({ { 0, -.13f }, { .065f, -.04f }, { .055f, .08f }, { -.055f, .08f }, { -.065f, -.04f } }, true, 2), x, y, 1, face[k],
                .020f); p.shape(smooth({ { -.075f, .05f }, { .075f, .02f }, { .06f, .11f }, { -.05f, .12f } }, true, 2), x, y, 1, hair[k], .026f); }
        break;
    case Dress::Blinds:
        for (float y = 1.15f; y < 2.0f; y += .062f) p.block(S::Paper, 0, y, H, .021f, hue::paper, -.010f);
        break;
    case Dress::Rolls:
        row(.15f, [&](float x, int) { const float h = g.in(.35f, .55f); const Vec3 c = gay(g); p.block(S::Plaster, x, kSill + h, .055f, h, c);
            for (float y = kSill + .10f; y < kSill + 2 * h - .06f; y += .19f) sheet(p.of(S::Plaster), p.w, p.x + x, y, kZ + 2 * kDeep + .004f, .055f,
            .018f, lerp(c, hue::cream, .6f)); });
        break;
    case Dress::Pots:
        bar(p.of(S::Brushed), p.w, { p.x - H, 1.95f }, kZ + .02f, { p.x + H, 1.95f }, kZ + .02f, .012f, hue::steel);
        row(.26f, [&](float x, int i) { const Vec3 c = i & 1 ? Vec3(.52f, .24f, .10f) : hue::steel; p.block(S::Brushed, x, 1.82f, .010f, .12f, c);
            p.disc(x, 1.58f, .115f, c, 0, 14); p.disc(x, 1.58f, .085f, c * .6f, .005f, 14); });
        row(.32f, [&](float x, int) { p.block(S::Brushed, x, kSill + .12f, .13f, .12f, hue::steel);
            p.block(S::Brushed, x, kSill + .26f, .14f, .015f, hue::steel * 1.1f); p.block(S::Brushed, x, kSill + .29f, .025f, .015f, hue::black); });
        break;
    default: break;
    }
}

void glass(const Inks& k, const Span& s, const Trade& t, Dice& g) {
    const float pw = s.half / (float)s.panes;
    const std::vector<std::string> says = wordsOf(t.says);
    const bool gilt = g.chance(.55f);                               // gold leaf, or white paint
    const Vec3 leaf = gilt ? hue::gold * 1.1f : hue::white;
    const int middle = (s.panes - 1) / 2;
    int word = g.n((int)says.size());
    const int first = g.n(3);
    SimpleMeshData& paint = skin(k.fine, S::Plaster);
    for (int i = 0; i < s.panes; ++i) {
        const float x = -s.half + pw * (2 * (float)i + 1);
        if (i == s.screenPane) continue;
        const bool filled = s.panes < 3 || t.dress == Dress::Curtain || (i + first) % 3 != 2;
        if (filled) {
            Pane p{ k, s.wall, g, x, pw };
            dressPane(p, t.dress, i);
            if (tallSet(t.dress)) continue;                         // no wall left above it
        }
        // Letters stand above what is shown, on the inside of the bars.
        const float high = 1.74f;
        Letters l;
        l.look = t.look == Look::Heavy ? Look::Grotesk : t.look; l.room = 2 * pw - .20f; l.fine = 4;
        if (i == middle && s.panes % 2) {
            l.high = .17f; l.bend = 1.1f * pw;
            text(paint, s.wall, t.what, x, high + .06f, kZ + .003f, l, leaf);
            l.bend = 0; l.high = .062f; l.look = Look::Grotesk;
            text(paint, s.wall, says[(size_t)(word++) % says.size()], x, high - .06f, kZ + .003f, l, leaf);
            stroke(paint, s.wall, { { -.16f, 0 }, { .16f, 0 } }, x, high - .09f, kZ + .003f, 1, .008f, leaf);
            continue;
        }
        switch (g.n(5)) {
        case 0: case 1: {
            const std::string& say = says[(size_t)(word++) % says.size()];
            l.high = .15f;
            std::vector<std::string> two;
            do { l.high *= .85f; two = signtype::wrap(say.c_str(), signtype::face(l.look), l.high, l.room); } while (two.size() > 3 && l.high > .06f);
            for (size_t j = 0; j < two.size() && j < 3; ++j) text(paint, s.wall, two[j], x, high + .10f - .18f * (float)j, kZ + .003f, l, leaf);
            break; }
        case 2:                                                     // OPEN, in tube, a cord up to the ceiling
            if (t.night > .25f) {
                l.high = .13f; l.look = Look::Deco;
                neonText(k.fine->glow, s.wall, g.chance(.8f) ? "OPEN" : "YES", x, high - .02f, kZ + .012f, l, .008f, tube::red);
                neon(k.fine->glow, s.wall, arc(0, .045f, std::min(.30f, pw - .10f), .13f, 0, TWO_PI, 16), x, high, kZ + .012f, 1, .007f, tube::blue,
                    true);
            } else { sheet(paint, s.wall, x, high, kZ + .003f, .13f, .085f, hue::white); l.high = .05f; l.look = Look::Heavy;
            text(paint, s.wall, "OPEN", x, high + .005f, kZ + .007f, l, hue::red); l.high = .022f;
            text(paint, s.wall, "9 TO 6", x, high - .045f, kZ + .007f, l, hue::black); }
            break;
        case 3:
            if (t.tube != Tube::None) tubePicture(k.fine->glow, s.wall, t.tube, x, high, kZ + .012f, std::min(.55f, 1.5f * pw), .008f,
                g.n(3) ? 0 : g.n(8));
            break;
        default: {                                                  // bills stuck on: a dance, a lost dog, a card for cards
            const Vec3 paper = lerp(gay(g), hue::white, g.f() * .6f);
            const float px = x + g.in(-.2f, .2f) * pw, py = high + g.in(-.08f, .10f);
            sheet(paint, s.wall, px, py, kZ + .003f, .11f, .15f, paper); l.high = .035f; l.room = .19f; l.look = Look::Heavy;
            static const char* const bill[6][3] = { { "DANCE", "FRIDAY", "ST. ANNE'S HALL" }, { "LOST", "ONE GLOVE", "LEFT" }, { "ROOM", "TO LET", "4TH FLOOR" }, { "BLOCK", "PARTY", "SATURDAY" }, { "PIANO", "LESSONS", "PATIENT" }, { "CATS", "FREE", "TO A HOME" } };
            const int b = g.n(6);
            for (int j = 0; j < 3; ++j) { l.high = j == 2 ? .018f : .040f;
                text(paint, s.wall, bill[b][j], px, py + .065f - .065f * (float)j, kZ + .007f, l, inkOn(paper)); }
            break; }
        }
    }
}

void valance(const Inks& k, const Span& s, const Shop& shop, const Trade& t, Dice& g) {
    const Vec3 cloth = bright(t.board) > .35f ? t.ink : t.board,
        ink = std::max(bright(cloth), bright(t.ink)) < 2.6f * std::min(bright(cloth), bright(t.ink)) ? inkOn(cloth) : t.ink;
    SimpleMeshData& m = skin(k.mid, S::Plaster);
    sheet(m, s.wall, 0, 2.24f, 1.046f, s.half + .10f, .080f, cloth);
    Letters l;
    l.look = t.look == Look::Script || t.look == Look::Light ? Look::Grotesk : t.look; l.high = .095f; l.fine = 4;
    std::string line = t.what;
    const float all = 2 * s.half - .3f, gap = .55f;
    if (widthOf(line, l.look, l.high) > all) l.room = all;
    const std::vector<std::string> says = wordsOf(t.says);
    // The word for the trade, then what else they do, as far as the cloth goes.
    for (int i = g.n((int)says.size()), n = 0; s.rich && n < (int)says.size(); ++n, ++i) {
        const std::string more = line + "   \xC2\xB7   " + says[(size_t)i % says.size()];
        if (widthOf(more, l.look, l.high) + gap > all) break;
        line = more;
    }
    text(m, s.wall, line, 0, 2.193f, 1.054f, l, ink);
    if (s.rich && s.half > 2.2f && widthOf(line, l.look, l.high) < all - 1.6f) for (float e : { -1.0f, 1.0f }) {
        l.lie = e < 0 ? Lie::Left : Lie::Right; l.high = .075f;
        text(m, s.wall, std::to_string(10 + shop.seed % 880), e * (s.half - .05f), 2.203f, 1.054f, l, ink); }
}
} // namespace

void windowGlass(const Inks& k, const Wall& w, const Trade& t, int panes, bool screen, Dice& g) {
    Span s{ w, kPane * (float)panes, panes, false, 0, 0, 0 };
    s.screenPane = screen ? panes - 1 : -1;
    glass(k, s, t, g);
}

void shopFront(const Inks& k, const Span& s, const Shop& shop, unsigned parts) {
    const Trade& t = trades()[(size_t)shop.trade];
    Dice g(shop.seed | 1u);
    if (parts & (unsigned)FrontPart::Name) name(k, s, shop, t, g);
    if (parts & (unsigned)FrontPart::Valance) valance(k, s, shop, t, g);
}

} // namespace nysign
} // namespace pm
