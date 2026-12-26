// NySignsGoods.cpp - what shops put out in the morning and take in at night.
#include "NySignsFront.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nysign {
using S = NySkin;
namespace {
Vec3 one(Dice& g) { static const Vec3 all[8] = { hue::red, hue::orange, hue::yellow, hue::green, hue::teal, hue::blue, hue::pink, hue::violet };
    return all[g.n(8)]; }

struct Stall {
    const Inks& k; const Wall& w; Dice& g;
    SimpleMeshData& of(NySkin s) { return skin(k.fine, s); }
    void block(NySkin s, float x, float y, float z, float hx, float hy, float hz, const Vec3& c, unsigned f = Standing) {
        box(of(s), w, x, y, z, hx, hy, hz, c, f); }
    void leg(float x, float z, float top, const Vec3& c) { bar(of(S::Wood), w, { x, 0 }, z, { x, top }, z, .022f, c); }
    void ball(float x, float y, float z, float r, const Vec3& c, int n = 5) { nymesh::ball(of(S::Plaster), w.at(x, y, z), Vec3(r, r, r), c, 3, n); }
    void solid(float x, float y, float z, float hx, float hy, float hz) {
        if (k.solids) k.solids->push_back({ w.at(x, y, z), w.half(hx, hy, hz), Surface::Wood, false, false }); }
    // A card on a stick with a price on it.
    void price(float x, float y, float z, const char* s) { bar(of(S::Wood), w, { x, y }, z, { x, y + .12f }, z, .005f, hue::pine);
        sheet(of(S::Plaster), w, x, y + .17f, z + .008f, .075f, .05f, hue::white); Letters l; l.high = .05f; l.look = Look::Heavy; l.fine = 4;
        l.room = .13f; text(of(S::Plaster), w, s, x, y + .145f, z + .012f, l, hue::red); }
};

void crates(Stall& s, float half, bool fish) {                      // two steps of crates leaning to the customer
    const int n = std::max(1, (int)(half / .30f));
    const float step = 2 * half / (float)n;
    static const char* const cost[8] = { "99c", "2/$1", "$1.49", "$2", "3/$2", "79c", "$3.50", "$1" };
    for (int r = 0; r < 2; ++r) {
        const float y = r ? .74f : .44f, z = r ? .24f : .56f;
        s.block(S::Wood, 0, .5f * y - .05f, z, half, .5f * y - .05f, .15f, hue::green * .8f, FaceFront | FaceLeft | FaceRight);
        for (int i = 0; i < n; ++i) {
            const float x = -half + step * ((float)i + .5f), hx = .5f * step - .012f;
            const Vec3 side = fish ? hue::sky * .7f : hue::pine;
            s.block(S::Wood, x, y + .03f, z + .16f, hx, .05f, .010f, side, OnWall); s.block(S::Wood, x, y - .02f, z, hx, .02f, .15f, side);
            for (float e : { -1.0f, 1.0f }) s.block(S::Wood, x + e * hx, y + .03f, z, .008f, .05f, .15f, side);
            if (fish) {
                s.block(S::Plaster, x, y + .03f, z, hx - .01f, .02f, .14f, Vec3(.60f, .65f, .68f), FaceTop);
                for (int f = 0; f < 3; ++f) nymesh::ball(s.of(S::Metal), s.w.at(x + (float)(f - 1) * hx * .6f, y + .065f, z + .01f),
                    s.w.half(.035f, .025f, .11f), i % 3 == 2 ? Vec3(.55f, .22f, .14f) : Vec3(.34f, .40f, .44f), 4, 6);
            } else {
                const int kind = s.g.n(4); const Vec3 c = one(s.g);
                if (kind == 3) for (int f = 0; f < 5; ++f) nymesh::ball(s.of(S::Plaster),
                    s.w.at(x + s.g.in(-.7f, .7f) * hx, y + .075f, z + s.g.in(-.1f, .1f)), Vec3(.065f, .06f, .065f),
                    Vec3(.10f, .26f, .06f) * s.g.in(.7f, 1.3f), 3, 5);
                else for (int a = 0; a < 3; ++a) for (int b = 0; b < 3; ++b) s.ball(x + (float)(a - 1) * hx * .62f,
                    y + .055f + (b == 1 && a == 1 ? .04f : 0), z + (float)(b - 1) * .095f, kind == 2 ? .036f : .045f, c * s.g.in(.8f, 1.1f));
            }
            if (s.g.chance(.6f)) s.price(x, y + .06f, z + .12f, cost[s.g.n(8)]);
        }
    }
    s.solid(0, .4f, .40f, half, .4f, .34f);
}

void buckets(Stall& s, float half, bool plants) {
    const int n = std::max(2, (int)(half / .17f));
    for (int r = 0; r < 2; ++r) {
        const float y = r ? .36f : 0, z = r ? .22f : .52f;
        if (r) s.block(S::SignBoard, 0, .17f, z, half, .17f, .15f, hue::white, FaceFront | FaceTop | FaceLeft | FaceRight);
        for (int i = 0; i < n; ++i) {
            const float x = -half + 2 * half * ((float)i + .5f) / (float)n; const Vec3 c = one(s.g);
            nymesh::lathe(s.of(plants ? S::Stone : S::Metal), s.w.at(x, y, z), { { .085f, 0 }, { .115f, .24f } },
                plants ? hue::brick * 1.3f : i & 1 ? hue::green : hue::steel, 8);
            nymesh::ball(s.of(S::Plaster), s.w.at(x, y + .32f, z), Vec3(.14f, .13f, .14f), Vec3(.05f, .18f, .05f), 3, 6);
            if (plants) { for (int b = 0; b < 5; ++b) { const float a = TWO_PI * (float)b / 5 + (float)i, h = s.g.in(.22f, .48f);
                const Vec3 foot = s.w.at(x, y + .28f, z), tip = foot + s.w.u * (std::cos(a) * .17f) + s.w.n * (std::sin(a) * .15f) + kUpward * h,
                across = s.w.u * (std::sin(a) * .04f) - s.w.n * (std::cos(a) * .04f), mid = lerp(foot, tip, .55f) + kUpward * .06f,
                out = normalize(cross(across, tip - foot));
                for (float e : { -1.0f, 1.0f }) { nymesh::tri(s.of(S::Plaster), out * e, foot, mid - across, mid + across, Vec3(.07f, .24f, .06f));
                nymesh::tri(s.of(S::Plaster), out * e, mid - across, mid + across, tip, Vec3(.10f, .32f, .08f)); } } }
            else for (int b = 0; b < 7; ++b) { const float a = TWO_PI * (float)b / 6;
                s.ball(x + (b < 6 ? std::cos(a) * .10f : 0), y + (b < 6 ? .39f : .45f), z + (b < 6 ? std::sin(a) * .09f : 0), .045f,
                b & 1 ? c : lerp(c, hue::white, .35f), 5); }
        }
    }
    s.solid(0, .3f, .38f, half, .3f, .30f);
}

void bookTrough(Stall& s, float half, bool records) {
    const Vec3 c = records ? hue::black * 1.5f : hue::bottle;
    for (float e : { -1.0f, 1.0f }) for (float z : { .20f, .58f }) s.leg(e * (half - .06f), z, .62f, c);
    s.block(S::Wood, 0, .70f, .39f, half, .09f, .24f, c);
    float x = -half + .05f;
    while (x < half - .06f) {
        const float t = records ? .008f : s.g.in(.012f, .026f), h = records ? .155f : s.g.in(.09f, .13f);
        s.block(S::Moulded, x + t, .77f + h, .39f, t, h, records ? .15f : .10f, lerp(one(s.g), hue::black, s.g.f() * .5f));
        x += 2 * t + (records ? .012f : .003f);
    }
    s.price(half * .5f, 1.0f, .50f, records ? "$1" : "50c");
    s.solid(0, .5f, .39f, half, .5f, .24f);
}

void rail(Stall& s, float half) {                                   // coats on a wheeled rail, sale tickets on sleeves
    for (float e : { -1.0f, 1.0f }) { bar(s.of(S::Brushed), s.w, { e * half, .06f }, .40f, { e * half, 1.62f }, .40f, .016f, hue::steel);
        bar(s.of(S::Brushed), s.w, { e * half, .08f }, .16f, { e * half, .08f }, .64f, .016f, hue::steel); }
    bar(s.of(S::Brushed), s.w, { -half, 1.62f }, .40f, { half, 1.62f }, .40f, .016f, hue::steel);
    const int n = std::max(3, (int)(half / .055f));
    for (int i = 0; i < n; ++i) {
        const float x = -half + 2 * half * ((float)i + .5f) / (float)n, len = s.g.in(.35f, .56f);
        const Vec3 c = lerp(one(s.g), hue::black, s.g.f() * .55f);
        s.block(S::Plaster, x, 1.53f - len, .40f, .028f, len, .19f, c); s.block(S::Plaster, x, 1.56f, .40f, .022f, .03f, .10f, c * .9f);
        if (i % 4 == 1) s.block(S::Moulded, x, 1.02f, .60f, .030f, .035f, .004f, hue::yellow, FaceFront);
    }
    s.solid(0, .8f, .40f, half, .8f, .20f);
}

void bistro(Stall& s, float half) {
    const int n = std::max(1, (int)(half / .72f));
    for (int i = 0; i < n; ++i) {
        const float x = -half + 2 * half * ((float)i + .5f) / (float)n; const Vec3 c = i & 1 ? hue::green : hue::red;
        nymesh::drum(s.of(S::Ironwork), s.w.at(x, .36f, .40f), .02f, .36f, 0, hue::iron, 6);
        nymesh::drum(s.of(S::Ironwork), s.w.at(x, .015f, .40f), .17f, .015f, .01f, hue::iron, 10);
        nymesh::drum(s.of(S::Stone), s.w.at(x, .73f, .40f), .27f, .013f, 0, hue::white, 14);
        for (float e : { -1.0f, 1.0f }) {
            const float cx = x + e * .47f;
            nymesh::drum(s.of(S::Wood), s.w.at(cx, .45f, .40f), .17f, .012f, 0, c, 10);
            for (float a : { -1.0f, 1.0f }) {
                bar(s.of(S::Ironwork), s.w, { cx - .11f, 0 }, .40f + a * .11f, { cx - .08f, .44f }, .40f + a * .10f, .010f, hue::iron);
                bar(s.of(S::Ironwork), s.w, { cx + .11f, 0 }, .40f + a * .11f, { cx + .08f, .44f }, .40f + a * .10f, .010f, hue::iron);
                bar(s.of(S::Ironwork), s.w, { cx + e * .14f, .44f }, .40f + a * .11f, { cx + e * .19f, .84f }, .40f + a * .09f, .010f, hue::iron); }
            nymesh::block(s.of(S::Wood), s.w.at(cx + e * .185f, .80f, .40f), s.w.u * .010f, kUpward * .055f, s.w.n * .12f, c);
        }
        nymesh::lathe(s.of(S::Moulded), s.w.at(x + .08f, .745f, .36f), { { .03f, 0 }, { .042f, .07f } }, hue::white, 7);
        nymesh::lathe(s.of(S::Plaster), s.w.at(x - .10f, .745f, .45f), { { .025f, 0 }, { .03f, .09f }, { .012f, .13f } },
            i & 1 ? hue::red : hue::yellow, 6);
        s.solid(x, .4f, .40f, .30f, .4f, .28f);
    }
}

void barrels(Stall& s, float half, const Trade& t) {
    const int n = std::max(1, (int)(half / .34f));
    for (int i = 0; i < n; ++i) {
        const float x = -half + 2 * half * ((float)i + .5f) / (float)n; const Vec3 at = s.w.at(x, 0, .40f);
        nymesh::lathe(s.of(S::Planks), at, { { .19f, 0 }, { .235f, .25f }, { .235f, .42f }, { .195f, .68f } }, hue::timber * 1.3f, 12);
        for (float y : { .12f, .56f }) nymesh::lathe(s.of(S::Ironwork), s.w.at(x, y, .40f), { { .222f, 0 }, { .226f, .035f } }, hue::iron, 12);
        if (t.dress == Dress::Bottles) for (int b = 0; b < 5; ++b) { const float a = TWO_PI * (float)b / 5;
            nymesh::lathe(s.of(S::Plaster), at + s.w.u * (std::cos(a) * .11f) + s.w.n * (std::sin(a) * .11f) + kUpward * .66f,
            { { .035f, 0 }, { .035f, .16f }, { .012f, .21f }, { .012f, .27f } }, b & 1 ? hue::bottle * 2 : hue::wine, 6); }
        else if (t.dress == Dress::Rolls) for (int b = 0; b < 7; ++b) { const float a = TWO_PI * (float)b / 6, r = b < 6 ? .12f : 0;
            const Vec3 foot = at + s.w.u * (std::cos(a) * r) + s.w.n * (std::sin(a) * r) + kUpward * .5f;
            nymesh::rod(s.of(S::Plaster), foot, foot + kUpward * s.g.in(.45f, .7f) + s.w.u * (std::cos(a) * .06f), .045f, .045f, one(s.g), 6); }
        else for (int b = 0; b < 5; ++b) nymesh::rod(s.of(S::Metal), at + kUpward * .6f + s.w.u * (.05f * (float)(b - 2)),
            at + kUpward * 1.0f + s.w.u * (.09f * (float)(b - 2)) + s.w.n * .05f, .014f, .03f, b & 1 ? hue::steel : hue::timber, 5);
        if (i == 0) s.price(x, .66f, .60f, "$5");
        s.solid(x, .35f, .40f, .23f, .35f, .23f);
    }
}

void hardware(Stall& s, float half) {
    // Dustbins in each other, ladders, brooms in a bin, a stack of buckets, a spool.
    float x = -half + .25f;
    for (int i = 0; x < half - .2f; ++i, x += .48f) switch (i % 5) {
        case 0: for (int b = 0; b < 2; ++b) nymesh::lathe(s.of(S::Metal), s.w.at(x, .16f * (float)b, .38f),
            { { .17f, 0 }, { .21f, .52f }, { .22f, .54f } }, hue::steel * (b ? 1.1f : .9f), 12); s.solid(x, .35f, .38f, .21f, .35f, .21f); break;
        case 1: for (float e : { -.17f, .17f }) bar(s.of(S::Wood), s.w, { x + e, 0 }, .42f, { x + e * .8f, 2.0f }, .14f, .022f, hue::yellow);
            for (int r = 1; r < 7; ++r) bar(s.of(S::Wood), s.w, { x - .16f, .28f * (float)r }, .42f - .039f * (float)r,
            { x + .16f, .28f * (float)r }, .42f - .039f * (float)r, .014f, hue::pine); break;
        case 2: nymesh::lathe(s.of(S::Plaster), s.w.at(x, 0, .38f), { { .14f, 0 }, { .16f, .45f } }, hue::blue, 10);
            for (int b = 0; b < 5; ++b) { const Vec3 foot = s.w.at(x + .04f * (float)(b - 2), .1f, .38f),
            top = s.w.at(x + .10f * (float)(b - 2), 1.35f, .34f + .03f * (float)(b % 3));
            nymesh::beam(s.of(S::SignBoard), foot, top, .010f, b & 1 ? hue::red : hue::pine);
            if (b % 2 == 0) nymesh::ball(s.of(S::Plaster), top, Vec3(.05f, .10f, .05f), hue::pine, 3, 5);
            else nymesh::block(s.of(S::Brushed), top + kUpward * .10f, s.w.u * .08f, kUpward * .11f, s.w.n * .008f, hue::steel); }
            s.solid(x, .3f, .38f, .16f, .3f, .16f); break;
        case 3: for (int b = 0; b < 4; ++b) nymesh::lathe(s.of(S::Plaster), s.w.at(x, .09f * (float)b, .38f),
            { { .11f, 0 }, { .15f, .26f }, { .155f, .27f } }, b & 1 ? hue::red : hue::yellow, 10); break;
        default: for (float y : { .05f, .45f }) nymesh::drum(s.of(S::Wood), s.w.at(x, y, .38f), .20f, .02f, 0, hue::pine, 12);
            nymesh::drum(s.of(S::Plaster), s.w.at(x, .25f, .38f), .13f, .18f, 0, hue::orange, 12); s.solid(x, .25f, .38f, .20f, .25f, .20f); break;
    }
}

void toys(Stall& s, float half) {                                   // a rocking horse, a hoop of balls, a tricycle's cousin
    const float x = -half + .45f; const Vec3 c = hue::white;
    const std::vector<Pt> r = arc(0, .55f, .46f, .52f, -.80f * PI, -.20f * PI, 7);
    for (float z : { .28f, .52f }) for (size_t i = 0; i + 1 < r.size(); ++i) bar(s.of(S::Wood), s.w, { x + r[i].x, r[i].y }, z,
        { x + r[i + 1].x, r[i + 1].y }, z, .018f, hue::red);
    nymesh::ball(s.of(S::Plaster), s.w.at(x, .56f, .40f), s.w.half(.25f, .12f, .10f), c, 4, 8);
    nymesh::rod(s.of(S::Plaster), s.w.at(x - .17f, .60f, .40f), s.w.at(x - .29f, .88f, .40f), .08f, .05f, c, 7);
    nymesh::rod(s.of(S::Plaster), s.w.at(x - .27f, .88f, .40f), s.w.at(x - .43f, .78f, .40f), .055f, .035f, c, 7);
    for (float e : { -.17f, .17f }) for (float z : { -.07f, .07f }) nymesh::rod(s.of(S::Plaster), s.w.at(x + e, .50f, .40f + z),
        s.w.at(x + e * 1.4f, .09f, .40f + z * 1.6f), .035f, .022f, c, 5);
    s.block(S::Moulded, x + .02f, .685f, .40f, .10f, .02f, .09f, hue::red); s.solid(x, .4f, .40f, .42f, .4f, .16f);
    if (half > 1.0f) { const float q = half - .35f;
        for (float e : { -.25f, .25f }) for (float z : { .18f, .62f }) bar(s.of(S::Metal), s.w, { q + e, 0 }, z, { q + e, 1.0f }, z, .012f,
        hue::steel); for (int i = 0; i < 12; ++i) s.ball(q - .16f + .16f * (float)(i % 3), .16f + .24f * (float)(i / 3),
        .30f + .20f * (float)((i / 3) & 1), .105f, one(s.g), 7); s.solid(q, .5f, .4f, .27f, .5f, .24f); }
}

void papers(Stall& s, float half) {
    static const char* const title[6] = { "THE CITY EXAMINER", "HARBOR POST", "EL CORREO", "MORNING LEDGER", "EVENING BELL", "KINGS COURIER" };
    const float h = std::min(half, .85f);
    s.block(S::Metal, 0, .62f, .26f, h, .62f, .12f, hue::green * .7f);
    for (int r = 0; r < 3; ++r) for (int i = 0; i < std::max(2, (int)(h / .21f)); ++i) {
        const int n = std::max(2, (int)(h / .21f)); const float x = -h + 2 * h * ((float)i + .5f) / (float)n, y = .30f + .36f * (float)r;
        s.block(S::Paper, x, y, .395f, h / (float)n - .02f, .145f, .012f, hue::paper, OnWall); Letters l; l.high = .032f; l.look = Look::Roman;
        l.fine = 3; l.room = 2 * h / (float)n - .07f; text(s.of(S::Plaster), s.w, title[(i + r * 2) % 6], x, y + .095f, .411f, l, hue::black);
        sheet(s.of(S::Plaster), s.w, x, y - .02f, .410f, h / (float)n - .06f, .05f, hue::iron * 3);
        for (int q = 0; q < 3; ++q) sheet(s.of(S::Plaster), s.w, x, y - .09f - .018f * (float)q, .410f, h / (float)n - .05f, .004f, hue::iron * 2);
    }
    s.solid(0, .62f, .28f, h, .62f, .14f);
}

void gumball(Stall& s, float half) {
    const int n = std::min(3, std::max(1, (int)(half / .22f)));
    for (int i = 0; i < n; ++i) {
        const float x = .36f * ((float)i - .5f * (float)(n - 1)); const Vec3 c = i % 3 == 1 ? hue::blue : i ? hue::yellow : hue::red;
        nymesh::lathe(s.of(S::Metal), s.w.at(x, 0, .30f),
            { { .14f, 0 }, { .14f, .03f }, { .03f, .05f }, { .03f, .58f }, { .11f, .62f }, { .13f, .84f }, { .09f, .87f } }, c, 10);
        nymesh::ball(s.of(S::Plaster), s.w.at(x, 1.0f, .30f), Vec3(.145f, .145f, .145f), Vec3(.42f, .40f, .38f), 5, 10);
        for (int b = 0; b < 16; ++b) { const float a = 2.4f * (float)b, y = -.10f + .011f * (float)b, r = std::sqrt(std::max(0.0f, .0225f - y * y));
            s.ball(x + r * std::cos(a), 1.0f + y, .30f + r * std::sin(a), .022f, one(s.g), 4); }
        nymesh::lathe(s.of(S::Metal), s.w.at(x, 1.12f, .30f), { { .09f, 0 }, { .07f, .04f }, { .015f, .07f } }, c, 10);
        s.block(S::Brushed, x, .72f, .425f, .04f, .04f, .012f, hue::steel, OnWall);
    }
    s.solid(0, .55f, .30f, .18f * (float)n, .55f, .14f);
}

void rugs(Stall& s, float half) {
    const int n = std::max(2, (int)(half / .26f));
    for (int i = 0; i < n; ++i) { const float x = -half + 2 * half * ((float)i + .5f) / (float)n;
        const Vec3 c = i % 3 == 0 ? hue::wine * 1.6f : i % 3 == 1 ? hue::navy * 2 : hue::brick; const float h = s.g.in(1.1f, 1.7f);
        nymesh::rod(s.of(S::Plaster), s.w.at(x, 0, .42f), s.w.at(x + .03f, h, .22f), .095f, .095f, c, 9);
        for (float y : { .25f, .6f, .85f }) nymesh::rod(s.of(S::Plaster), s.w.at(x + .03f * y / h, y * h, .42f - .20f * y),
        s.w.at(x + .03f * y / h, y * h + .05f, .42f - .20f * y), .099f, .099f, hue::gold, 9); }
    s.solid(0, .6f, .32f, half, .6f, .16f);
}

void chairs(Stall& s, float half) {
    const int n = std::max(1, (int)(half / .33f));
    for (int i = 0; i < n; ++i) {
        const float x = -half + 2 * half * ((float)i + .5f) / (float)n;
        const Vec3 wood = i & 1 ? hue::timber * 1.4f : hue::pine, seat = one(s.g) * .8f;
        for (float e : { -.18f, .18f }) { s.leg(x + e, .24f, .92f, wood); s.leg(x + e, .60f, .42f, wood); }
            s.block(S::Wood, x, .44f, .42f, .21f, .025f, .20f, seat);
        for (float y : { .64f, .84f }) s.block(S::Wood, x, y, .24f, .18f, .045f, .012f, wood, OnWall);
        if (i % 3 == 1) { s.block(S::Planks, x, .60f, .42f, .19f, .13f, .16f, hue::timber); s.price(x, .72f, .50f, "$12"); }
        s.solid(x, .45f, .42f, .20f, .45f, .20f);
    }
}

void luggage(Stall& s, float half) {
    float x = -half + .28f;
    for (int i = 0; x < half - .2f; ++i, x += .58f) {
        float y = 0;
        for (int b = 0; b < 3; ++b) { const float hx = .26f - .035f * (float)b, hy = s.g.in(.08f, .13f);
            const Vec3 c = b == 1 ? hue::timber * 1.3f : lerp(one(s.g), hue::black, .35f);
            s.block(S::Wood, x + .02f * (float)(b % 2), y + hy, .40f, hx, hy, .18f, c);
            for (float e : { -.6f, .6f }) s.block(S::Metal, x + e * hx, y + hy, .585f, .012f, hy, .004f, hue::brass, FaceFront);
            s.block(S::Metal, x, y + hy, .595f, .05f, .010f, .012f, hue::brass, OnWall); y += 2 * hy; }
        s.solid(x, .5f * y, .40f, .26f, .5f * y, .18f);
    }
}

void cycles(Stall& s, float half) {
    const int n = std::max(1, (int)(half / .85f));
    for (int i = 0; i < n; ++i) {
        const float x = -half + 2 * half * ((float)i + .5f) / (float)n, z = .30f; const Vec3 c = one(s.g); SimpleMeshData& m = s.of(S::Metal);
        for (float e : { -.52f, .52f }) { const std::vector<Pt> r = arc(x + e, .34f, .325f, .325f, 0, TWO_PI, 12);
            for (size_t j = 0; j + 1 < r.size(); ++j) nymesh::beam(m, s.w.at(r[j].x, r[j].y, z), s.w.at(r[j + 1].x, r[j + 1].y, z), .014f,
            hue::black); for (int j = 0; j < 4; ++j) { const float a = PI * (float)j / 4;
            bar(m, s.w, { x + e - .32f * std::cos(a), .34f - .32f * std::sin(a) }, z, { x + e + .32f * std::cos(a), .34f + .32f * std::sin(a) }, z,
            .003f, hue::steel); } }
        const Pt rear{ x + .52f, .34f }, front{ x - .52f, .34f }, pedal{ x + .08f, .30f }, seat{ x + .20f, .80f }, head{ x - .36f, .82f };
        for (const auto& t : { std::pair<Pt, Pt>{ rear, pedal }, { rear, seat }, { pedal, seat }, { pedal, head }, { seat, head }, { head, front }
            }) bar(m, s.w, t.first, z, t.second, z, .014f, c);
        bar(m, s.w, { head.x, head.y }, z, { head.x + .02f, 1.0f }, z, .012f, hue::steel);
        bar(m, s.w, { head.x + .02f, 1.0f }, z - .24f, { head.x + .02f, 1.0f }, z + .24f, .012f, hue::black);
        s.block(S::Moulded, seat.x + .02f, .86f, z, .12f, .025f, .06f, hue::black); bar(m, s.w, seat, z, { seat.x, .85f }, z, .012f, hue::steel);
        s.solid(x, .5f, z, .80f, .5f, .10f);
    }
}
} // namespace

void sidewalkGoods(const Inks& k, const Wall& w, Goods what, const Trade& t, float half, Dice& g) {
    Stall s{ k, w, g };
    switch (what) {
    case Goods::Fruit: crates(s, half, false); break;
    case Goods::Fish: crates(s, half, true); break;
    case Goods::Flowers: buckets(s, half, false); break;
    case Goods::Plants: buckets(s, half, true); break;
    case Goods::Books: bookTrough(s, std::min(half, 1.6f), false); break;
    case Goods::Records: bookTrough(s, std::min(half, 1.4f), true); break;
    case Goods::Rack: rail(s, std::min(half, 1.0f)); break;
    case Goods::Barrels: barrels(s, std::min(half, 1.3f), t); break;
    case Goods::Tables: bistro(s, half); break;
    case Goods::Hardware: hardware(s, half); break;
    case Goods::Toys: toys(s, std::min(half, 1.6f)); break;
    case Goods::Papers: papers(s, half); break;
    case Goods::Gum: gumball(s, half); break;
    case Goods::Rugs: rugs(s, std::min(half, 1.4f)); break;
    case Goods::Chairs: chairs(s, half); break;
    case Goods::Luggage: luggage(s, std::min(half, 1.5f)); break;
    case Goods::Cycles: cycles(s, half); break;
    default: break;
    }
}

void sandwichBoard(const Inks& k, const Wall& w, const Trade& t, const std::string& name, Dice& g) {
    static const char* const wit[14] = { "COME IN.|IT IS WARM", "SOUP OF|THE DAY:|YES", "YOU LOOK|GREAT.|BUY SOMETHING", "TODAY|ONLY|(TOMORROW TOO)", "NO WIFI.|TALK TO|EACH OTHER", "FIRST ONE|FREE.|JOKING", "WE ARE|OPEN.|SURPRISE", "ASK FOR|ROSIE",
                                         "BEST IN|THE WORLD|(ON 4TH ST)", "DOGS|WELCOME.|OWNERS OK", "HALF PRICE|WHEN|IT SNOWS",
                                             "YES|WE HAVE|SOME LEFT", "STEP IN.|MIND|THE CAT", "SMILE.|IT IS|FRIDAY SOMEWHERE" };
    const bool chalk = g.chance(.65f);
    const Vec3 board = chalk ? Vec3(.045f, .055f, .05f) : t.board;
    const std::vector<std::string> said = wordsOf(g.chance(.55f) ? wit[g.n(14)] : t.says);
    static const Vec3 chalks[4] = { hue::white, hue::pink, hue::yellow, hue::sky };
    // It stands across the pavement, so both ways along the street can read it.
    for (float e : { -1.0f, 1.0f }) {
        const Vec3 n = w.u * e, lean = normalize(n + kUpward * .22f);
        const Vec3 up = normalize(kUpward - n * .22f), r = cross(n, kUpward), c = w.at(0, .50f, 0) + n * .13f;
        SimpleMeshData& m = skin(k.fine, S::Wood);
        nymesh::block(m, c, r * .30f, up * .48f, lean * .012f, hue::pine);
        auto flat = [&](NySkin s, float x, float y, float hx, float hy, float z, const Vec3& col) { const Vec3 q = c + r * x + up * y + lean * z;
            nymesh::facing(skin(k.fine, s), lean, q - r * hx - up * hy, q + r * hx - up * hy, q + r * hx + up * hy, q - r * hx + up * hy, col); };
        flat(S::Plaster, 0, .02f, .265f, .42f, .016f, board);
        // Lettering is made on an upright wall and tipped back with the board.
        SimpleMeshData set;
        const Wall face(Vec3(0, 0, 0), Vec3(0, 0, 1));
        Letters l; l.fine = 4; l.room = .48f; l.high = .060f; l.look = chalk ? Look::Script : t.look;
        text(set, face, name, 0, .335f, .020f, l, chalk ? chalks[g.n(4)] : t.ink);
        stroke(set, face, { { -.2f, 0 }, { .2f, 0 } }, 0, .30f, .020f, 1, .006f, chalk ? hue::white : t.ink);
        l.high = .088f; l.look = chalk ? Look::Brush : t.look;
        for (size_t i = 0; i < said.size() && i < 4; ++i) text(set, face, said[i], 0, .16f - .135f * (float)i, .020f, l,
            chalk ? chalks[(i + 1) % 4] : t.ink);
        if (t.tube != Tube::None && said.size() < 3) paintedPicture(set, face, t.tube, 0, -.27f, .020f, .20f, .009f, chalk ? hue::white : t.ink);
        SimpleMeshData& to = skin(k.fine, S::Plaster);
        const uint32_t base = (uint32_t)to.verts.size();
        for (SimpleVertex v : set.verts) { v.pos = c - r * v.pos.x + up * v.pos.y + lean * v.pos.z; v.nrm = lean; v.tan[0] = (int8_t)(r.x * -127);
            v.tan[1] = 0; v.tan[2] = (int8_t)(r.z * -127); to.verts.push_back(v); }
        for (uint32_t i : set.idx) to.idx.push_back(base + i);
    }
    if (k.solids) k.solids->push_back({ w.at(0, .5f, 0), w.half(.24f, .5f, .30f), Surface::Wood, false, false });
}

void barberPole(const Inks& k, const Wall& w, float x, float y) {
    SimpleMeshData& m = skin(k.fine, S::Metal);
    const Vec3 c = w.at(x, y, .28f);
    nymesh::lathe(m, c + kUpward * .36f, { { .085f, 0 }, { .10f, .04f }, { .06f, .10f }, { .03f, .16f } }, hue::steel * 1.2f, 10);
    nymesh::lathe(m, c - kUpward * .50f, { { .03f, 0 }, { .06f, .05f }, { .10f, .10f }, { .085f, .14f } }, hue::steel * 1.2f, 10);
    for (float e : { -.42f, .42f }) bar(m, w, { x, y + e }, .05f, { x, y + e }, .22f, .018f, hue::steel);
}

} // namespace nysign
} // namespace pm
