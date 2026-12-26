// Who sells what in Tannery Market, and the two places one goes with what one has
// bought: the tables upstairs and, for those with a key, the cellar.
#include "NyHallsBParts.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyb {
using namespace nymesh;
using namespace hall;

namespace {
const Vec3 kPaint(.07f, .20f, .15f), kCream(.66f, .62f, .52f), kDeal(.42f, .29f, .17f), kGold(.62f, .48f, .18f), kZinc(.40f, .43f, .45f), kIce(.62f, .70f, .74f), kMarble(.66f, .65f, .62f), kBrick(.36f, .16f, .11f), kLeaf(.12f, .30f, .08f);
constexpr float kInA = kAisle - .5f;

struct Trade {
    Inner& s;

    // Counter on three sides of whoever serves, four posts, a board with the name and a
    // short striped awning. The face returned is the counter's front at the ground.
    Face booth(const Vec3& p, const Vec3& dir, float hw, float deep, const char* name, const Vec3& cloth, const Vec3& front, const Vec3& top, const char* offer) {
        const Face f(p, dir);
        s.counter(f, -hw, hw, .92f, .8f, front, top);
        for (float q : { -1.0f, 1.0f }) {
            const Face side(f.at(q * hw, 0), f.u * q);
            const float k = dot(side.u, f.n), u0 = std::min(-k * deep, -k * .8f), u1 = std::max(-k * deep, -k * .8f);
            slab(s.midAt(side.o, NySkin::Wood), side, u0, u1, 0, .87f, -.5f, 0, front * .9f); panel(s.midAt(side.o, NySkin::Wood), Face(side.at(0, 0, -.5f), -side.n), -u1, -u0, 0, .87f, 0, front * .6f);
            bit(s.midAt(side.o, NySkin::Stone), side, .5f * (u0 + u1), .895f, -.25f, .5f * (u1 - u0), .025f, .28f, top);
            s.solid(side, u0, u1, 0, .92f, -.5f, 0, Surface::Wood);
            for (float d : { -.04f, -deep + .04f }) rod(s.midAt(p, NySkin::Enamel), f.at(q * (hw - .04f), .92f, d), f.at(q * (hw - .04f), 2.75f, d), .028f, .028f, kPaint, 6);
        }
        Mesh& m = s.midAt(p, NySkin::Plaster);
        const int n = 7;
        for (int i = 0; i < n; ++i) {
            const float u0 = lerpf(-hw - .1f, hw + .1f, (float)i / (float)n), u1 = lerpf(-hw - .1f, hw + .1f, (float)(i + 1) / (float)n);
            const Vec3 c = i % 2 ? kCream : cloth, a = f.at(u0, 2.32f, .75f), b = f.at(u1, 2.32f, .75f), d = f.at(u1, 2.72f, -.1f), e = f.at(u0, 2.72f, -.1f);
            facing(m, kUpY, a, b, d, e, c); facing(m, -kUpY, a, b, d, e, c * .65f); facing(m, f.n, a, b, b - kUpY * .18f, a - kUpY * .18f, c); facing(m, -f.n, a, b, b - kUpY * .18f, a - kUpY * .18f, c * .65f);
        }
        for (float d : { -.04f, -deep + .04f }) beam(s.midAt(p, NySkin::Enamel), f.at(-hw, 2.75f, d), f.at(hw, 2.75f, d), .035f, kPaint);
        const float w = .5f * textWidth(name, .3f) + .25f;
        slab(s.midAt(p, NySkin::SignBoard), f, -w, w, 2.78f, 3.32f, -.1f, -.04f, kPaint * .7f); panel(s.midAt(p, NySkin::SignBoard), Face(f.at(0, 0, -.1f), -f.n), -w, w, 2.78f, 3.32f, 0, kPaint * .6f);
        text(s.midAt(p, NySkin::Plaster), f, 0, 2.9f, .3f, name, kGold, -.04f, -.02f);
        s.place(NyUse::Shop, f.at(0, 0, .55f), -f.n, offer);
        return f;
    }
    // Something handed over, weighed: hangs on every good stall.
    void scales(const Face& f, float u) {
        Mesh& m = s.tinyAt(f.o, NySkin::Metal);
        rod(m, f.at(u, 2.7f, -.45f), f.at(u, 1.95f, -.45f), .006f, .006f, kIron, 4); disc(m, f, u, 1.8f, .13f, -.38f, kCream, 10); ring(m, f, u, 1.8f, .12f, .15f, -.48f, -.36f, kGold, 10);
        for (float q : { -.14f, .14f }) rod(m, f.at(u + q, 1.42f, -.45f), f.at(u, 1.68f, -.45f), .004f, .004f, kIron, 3);
        lathe(m, f.at(u, 1.36f, -.45f), { { .05f, 0 }, { .17f, .05f }, { .17f, .07f }, { 0, .03f } }, kZinc, 9);
    }
    void tag(const Vec3& p, const Vec3& dir, const char* t) { const Face f(p, dir); slab(s.tinyAt(p, NySkin::Paper), f, -.09f, .09f, 0, .12f, 0, .008f, kPaper); text(s.tinyAt(p, NySkin::Paper), f, 0, .03f, .055f, t, kBlack, .009f, .012f); }

    void fish(const Vec3& p, const Vec3& dir) {
        const Face f = booth(p, dir, 2.2f, 2.6f, "HALE - FISH", { .08f, .22f, .40f }, kMarble * .8f, kZinc, "Hale, fish off the morning boat");
        Mesh& m = s.tinyAt(p, NySkin::Metal);
        facing(s.midAt(p, NySkin::Stone), kUpY, f.at(-2.1f, .95f, .02f), f.at(2.1f, .95f, .02f), f.at(2.1f, 1.18f, -.75f), f.at(-2.1f, 1.18f, -.75f), kIce);
        for (int i = 0; i < 40; ++i) { const float u = -2.05f + 4.1f * s.rnd(), d = -.72f * s.rnd(); ball(s.tinyAt(p, NySkin::Stone), f.at(u, .96f - .3f * d, d), Vec3(.05f, .035f, .05f), kIce * (1.0f + .15f * s.rnd()), 2, 4); }
        const Vec3 skin[4] = { { .42f, .46f, .50f }, { .55f, .24f, .18f }, { .22f, .28f, .32f }, { .50f, .46f, .34f } };
        for (int i = 0; i < 15; ++i) {
            const int kind = (i / 4) % 4; const float u = -1.9f + .27f * (float)i, d = i % 2 ? -.25f : -.55f, L = .2f + .05f * (float)kind;
            const Vec3 c = f.at(u, 1.04f - .3f * d, d), a = normalize(f.n * .95f - kUpY * .29f + f.u * .25f);
            rod(m, c - a * L, c, .015f, .06f, skin[kind], 6); rod(m, c, c + a * L, .06f, .012f, skin[kind], 6);
            const Vec3 t = c - a * L, up = normalize(cross(a, f.u)) * .02f; tri(m, kUpY, t, t - a * .1f + f.u * .06f + up, t - a * .1f - f.u * .06f + up, skin[kind] * .8f); ball(m, c + a * (L * .75f) + kUpY * .03f, Vec3(.012f, .012f, .012f), kBlack, 2, 4);
        }
        for (int i = 0; i < 3; ++i) tag(f.at(-1.5f + 1.5f * (float)i, 1.0f, .0f), f.n, i == 0 ? "18" : i == 1 ? "25" : "9");
        for (int i = 0; i < 2; ++i) { const Vec3 b = f.at(2.75f, 0, -.5f - .85f * (float)i); lathe(s.tinyAt(b, NySkin::Wood), b, { { .3f, 0 }, { .34f, .55f }, { .31f, .55f }, { 0, .45f } }, kDeal, 9); for (int k = 0; k < 9; ++k) lathe(s.tinyAt(b, NySkin::Stone), b + turned(.7f * (float)k) * (.09f + .02f * (float)(k % 3)) + kUpY * .47f, { { .07f, 0 }, { .05f, .04f }, { 0, .06f } }, i ? Vec3(.12f, .12f, .16f) : Vec3(.46f, .40f, .32f), 5); }
        s.solid(f, 2.45f, 3.05f, 0, .55f, -1.65f, -.2f, Surface::Wood);
        scales(f, 1.5f);
    }
    void oysters(const Vec3& p) {                            // round, with stools: one eats here
        const float r = 2.0f;
        lathe(s.midAt(p, NySkin::SignBoard), p, { { r - .12f, 0 }, { r - .12f, .15f }, { r, .17f }, { r, 1.02f } }, kPaint * 1.4f, 14); hollow(s.midAt(p, NySkin::SignBoard), p, { { r - .6f, 0 }, { r - .6f, 1.02f } }, kPaint, 14);
        annulus(s.midAt(p, NySkin::Stone), p + kUpY * 1.07f, r - .65f, r + .12f, kMarble, kMarble, 14); lathe(s.midAt(p, NySkin::Stone), p, { { r + .12f, 1.01f }, { r + .12f, 1.07f } }, kMarble, 14);
        lathe(s.midAt(p, NySkin::Bronze), p, { { r + .2f, .2f }, { r + .23f, .22f }, { r + .2f, .24f } }, kBrass, 14);
        for (int i = 0; i < 4; ++i) { const Vec3 d = turned(.25f * PI + .5f * PI * (float)i); s.out.solid(p + d * 1.45f + kUpY * .53f, Vec3(.68f, .53f, .68f), Surface::Wood); }
        s.solid(p.x - s.b.x0 - .5f, p.x - s.b.x0 + .5f, p.z - s.zc - 2.05f, p.z - s.zc + 2.05f, 0, 1.06f, Surface::Wood); s.solid(p.x - s.b.x0 - 2.05f, p.x - s.b.x0 + 2.05f, p.z - s.zc - .5f, p.z - s.zc + .5f, 0, 1.06f, Surface::Wood);
        lathe(s.midAt(p, NySkin::Enamel), p, { { .1f, 0 }, { .06f, .2f }, { .06f, 3.1f }, { 1.6f, 3.35f }, { 1.7f, 3.3f }, { 1.7f, 3.75f }, { .1f, 4.3f }, { 0, 4.8f } }, kPaint, 12);
        for (int i = 0; i < 2; ++i) { const Vec3 d = i ? kWest : kEast; text(s.midAt(p, NySkin::Plaster), Face(p + d * 1.68f, d), 0, 3.4f, .24f, "OYSTERS", kGold, .03f, .05f); }
        for (int i = 0; i < 9; ++i) {
            const Vec3 d = turned(TWO_PI * (float)i / 9.0f), q = p + d * (r + .55f); s.stool(q, .72f, kLeather);
            const Vec3 plate = p + d * (r - .22f) + kUpY * 1.075f; if (i % 3 == 0) { lathe(s.tinyAt(p, NySkin::Paper), plate, { { .1f, 0 }, { .06f, .02f }, { .13f, .13f }, { .12f, .13f }, { 0, .05f } }, kPaper, 8); continue; }
            lathe(s.tinyAt(p, NySkin::ZincSheet), plate, { { .15f, 0 }, { .19f, .02f }, { .17f, .025f }, { 0, .015f } }, kZinc * 1.2f, 10); for (int k = 0; k < 6; ++k) { const Vec3 o = plate + turned(TWO_PI * (float)k / 6.0f) * .11f + kUpY * .03f; ball(s.tinyAt(p, NySkin::Stone), o, Vec3(.04f, .012f, .04f), Vec3(.36f, .35f, .34f), 2, 5); ball(s.tinyAt(p, NySkin::Stone), o + kUpY * .01f, Vec3(.026f, .01f, .026f), Vec3(.70f, .68f, .62f), 2, 5); }
        }
        s.place(NyUse::Shop, p + Vec3(.95f, 0, 2.85f), kSouth, "A dozen oysters at the round bar"); s.seat(p + Vec3(0, 0, 3.1f), kSouth, "A stool at the oyster bar");
    }
    void butcher(const Vec3& p, const Vec3& dir) {
        const Face f = booth(p, dir, 2.3f, 2.6f, "KRANTZ AND DAUGHTER", { .50f, .07f, .06f }, kCream * .9f, kMarble, "Krantz and Daughter, butchers");
        Mesh& m = s.tinyAt(p, NySkin::Plaster);
        const Vec3 red(.42f, .07f, .06f), fat(.66f, .56f, .46f), smoked(.30f, .11f, .06f);
        beam(s.midAt(p, NySkin::ZincSheet), f.at(-2.2f, 2.45f, -1.7f), f.at(2.2f, 2.45f, -1.7f), .03f, kZinc);
        for (int i = 0; i < 7; ++i) {                        // hams, a side, a string of sausages
            const float u = -1.95f + .62f * (float)i; const Vec3 h = f.at(u, 2.4f, -1.7f);
            rod(m, h, h - kUpY * .25f, .008f, .008f, kIron, 3);
            if (i % 3 == 0) { lathe(m, h - kUpY * 1.0f, { { 0, 0 }, { .16f, .12f }, { .18f, .3f }, { .07f, .62f }, { .05f, .78f } }, smoked, 7); lathe(m, h - kUpY * 1.0f, { { .165f, .10f }, { .19f, .2f }, { .19f, .27f } }, fat, 7); }
            else if (i % 3 == 1) { block(m, h - kUpY * .75f, f.u * .17f, kUpY * .5f, f.n * .07f, red); for (int k = 0; k < 6; ++k) slab(m, f, u - .15f, u + .15f, 1.22f + .15f * (float)k, 1.26f + .15f * (float)k, -1.64f, -1.62f, fat); }
            else for (int k = 0; k < 8; ++k) ball(m, h - kUpY * (.3f + .11f * (float)k) + f.u * (.05f * (float)(k % 2 * 2 - 1)), Vec3(.04f, .07f, .04f), smoked * 1.3f, 3, 5);
        }
        for (int i = 0; i < 4; ++i) {
            const float u = -1.7f + 1.05f * (float)i; slab(s.tinyAt(p, NySkin::ZincSheet), f, u - .45f, u + .45f, .95f, .98f, -.7f, -.12f, kZinc * 1.3f);
            for (int k = 0; k < 6; ++k) { const Vec3 c = f.at(u - .28f + .28f * (float)(k % 3), 1.01f, k < 3 ? -.28f : -.52f); if (i == 0) { ball(m, c, Vec3(.12f, .035f, .09f), red, 3, 7); ball(m, c + kUpY * .012f + f.u * .05f, Vec3(.04f, .028f, .03f), fat, 2, 5); } else if (i == 1) rod(m, c - f.u * .1f, c + f.u * .1f, .04f, .04f, smoked * 1.5f, 6); else if (i == 2) ball(m, c + kUpY * .04f, Vec3(.11f, .08f, .13f), Vec3(.62f, .44f, .30f), 4, 6); else { slab(m, f.by(0, 0), u - .4f + .28f * (float)(k % 3), u - .18f + .28f * (float)(k % 3), .99f, 1.06f, k < 3 ? -.36f : -.62f, k < 3 ? -.2f : -.44f, k % 2 ? red : fat); } }
            tag(f.at(u, .98f, -.1f), f.n, i == 0 ? "RUMP" : i == 1 ? "PORK" : i == 2 ? "HEN" : "BACON");
        }
        lathe(s.midAt(p, NySkin::Softwood), f.at(1.1f, 0, -1.6f), { { .32f, 0 }, { .34f, .8f }, { 0, .8f } }, kDeal * 1.1f, 10); block(m, f.at(1.1f, .87f, -1.6f), f.u * .13f, kUpY * .06f, f.n * .006f, kZinc * 1.3f);
        scales(f, .4f);
    }
    void cheese(const Vec3& p, const Vec3& dir) {
        const Face f = booth(p, dir, 2.1f, 2.5f, "THE WHEEL", { .62f, .42f, .08f }, kDeal, kDeal * 1.3f, "The Wheel, cheese by the ounce");
        Mesh& m = s.tinyAt(p, NySkin::Plaster);
        const Vec3 rind[5] = { { .60f, .40f, .10f }, { .56f, .50f, .36f }, { .46f, .10f, .06f }, { .30f, .24f, .16f }, { .66f, .60f, .48f } };
        for (int i = 0; i < 7; ++i) {
            const float u = -1.8f + .58f * (float)i, r = .17f + .05f * (float)((i * 2) % 3), h = .12f + .05f * (float)(i % 3); const Vec3 c = f.at(u, .95f, -.42f);
            for (int k = 0; k < 1 + (i % 3); ++k) lathe(m, c + kUpY * (h * (float)k), { { r, 0 }, { r + .012f, .5f * h }, { r, h - .005f }, { 0, h - .005f } }, rind[(i + k) % 5], 11);
            if (i % 2) { const float y = h * (float)(1 + i % 3); const Vec3 o = c + kUpY * y, a = turned(.6f) * r, b = turned(1.4f) * r, up = kUpY * .1f; tri(m, kUpY, o + up, o + a + up, o + b + up, rind[4]); facing(m, a - b, o, o + a, o + a + up, o + up, rind[(i + 1) % 5] * 1.2f); facing(m, b - a, o, o + b, o + b + up, o + up, rind[(i + 1) % 5] * 1.2f); facing(m, a + b, o + a, o + b, o + b + up, o + a + up, rind[2]); }
        }
        const Face b = f.by(0, 0, -2.4f);                    // the wall of wheels behind
        for (int r = 0; r < 3; ++r) { slab(s.midAt(p, NySkin::Softwood), b, -1.9f, 1.9f, .75f + .55f * (float)r, .8f + .55f * (float)r, -.2f, .3f, kDeal * .8f); for (int i = 0; i < 8; ++i) lathe(m, b.at(-1.65f + .47f * (float)i, .8f + .55f * (float)r, .05f), { { .2f, 0 }, { .21f, .08f }, { .2f, .17f }, { 0, .17f } }, rind[(i * 3 + r) % 5], 9); }
        s.solid(b, -1.9f, 1.9f, 0, 2.1f, -.2f, .3f, Surface::Wood); scales(f, -1.2f);
    }
    void bread(const Vec3& p, const Vec3& dir) {
        const Face f = booth(p, dir, 2.2f, 2.6f, "OVEN STREET BREAD", { .46f, .24f, .10f }, kDeal * .9f, kDeal * 1.4f, "Oven Street, bread and rolls");
        Mesh& m = s.tinyAt(p, NySkin::Plaster);
        const Vec3 crust(.50f, .28f, .10f), dark(.28f, .14f, .06f), pale(.66f, .48f, .24f);
        for (int i = 0; i < 6; ++i) { const Vec3 c = f.at(-1.8f + .5f * (float)i, 1.0f, -.35f); ball(m, c + kUpY * .06f, Vec3(.19f, .12f, .19f), i % 2 ? crust : dark, 4, 9); for (int k = -1; k <= 1; ++k) block(m, c + kUpY * .175f + f.u * (.06f * (float)k), f.u * .01f, kUpY * .006f, f.n * .08f, pale); }
        for (int i = 0; i < 12; ++i) { const Vec3 c = f.at(1.25f + .13f * (float)(i % 5), .98f + .09f * (float)(i / 5), -.3f - .1f * (float)(i % 2)); rod(m, c - f.n * .28f, c + f.n * .2f, .045f, .045f, i % 3 ? crust : pale, 6); }
        const Face b = f.by(0, 0, -2.5f);
        for (int r = 0; r < 4; ++r) {
            facing(s.midAt(p, NySkin::Softwood), kUpY + f.n, b.at(-2.0f, .75f + .45f * (float)r, .35f), b.at(2.0f, .75f + .45f * (float)r, .35f), b.at(2.0f, .93f + .45f * (float)r, 0), b.at(-2.0f, .93f + .45f * (float)r, 0), kDeal * .8f); slab(s.midAt(p, NySkin::Softwood), b, -2, 2, .75f + .45f * (float)r, .83f + .45f * (float)r, .33f, .36f, kDeal);
            for (int i = 0; i < 9; ++i) { const Vec3 c = b.at(-1.75f + .44f * (float)i, .93f + .45f * (float)r, .2f); if (r % 2) ball(m, c, Vec3(.17f, .09f, .12f), i % 3 ? crust : dark, 3, 7); else { ball(m, c - f.u * .09f, Vec3(.075f, .06f, .075f), pale, 3, 6); ball(m, c + f.u * .09f, Vec3(.075f, .06f, .075f), crust, 3, 6); } }
        }
        for (float q : { -2.0f, 2.0f }) slab(s.midAt(p, NySkin::Softwood), b, q - .04f, q + .04f, 0, 2.6f, -.05f, .36f, kDeal);
        s.solid(b, -2.04f, 2.04f, 0, 2.5f, -.05f, .36f, Surface::Wood);
    }
    void spices(const Vec3& p, const Vec3& dir) {
        const Face f = booth(p, dir, 2.1f, 2.5f, "SAFFRON AND CO", { .56f, .24f, .05f }, kBrick * 1.2f, kDeal, "Saffron and Co, spices");
        const Vec3 heap[10] = { { .62f, .40f, .03f }, { .48f, .10f, .04f }, { .34f, .20f, .08f }, { .22f, .26f, .08f }, { .58f, .24f, .04f }, { .12f, .09f, .07f }, { .60f, .54f, .38f }, { .40f, .28f, .12f }, { .50f, .06f, .08f }, { .28f, .34f, .16f } };
        for (int i = 0; i < 18; ++i) {                       // sacks with cones of colour
            const Vec3 c = f.at(-1.84f + .46f * (float)(i % 9), .95f + .1f * (float)(i / 9), i < 9 ? -.2f : -.58f); const Vec3 col = heap[(i * 3) % 10];
            lathe(s.tinyAt(p, NySkin::Plaster), c, { { .15f, 0 }, { .19f, .06f }, { .19f, .1f }, { .17f, .11f } }, Vec3(.46f, .38f, .25f), 8); lathe(s.tinyAt(p, NySkin::Plaster), c + kUpY * .09f, { { .17f, 0 }, { .06f, .16f }, { 0, .2f } }, col, 8);
        }
        const Face b = f.by(0, 0, -2.4f);                    // drawers, every one with a brass pull, half of them labelled wrong
        slab(s.midAt(p, NySkin::Varnished), b, -1.9f, 1.9f, 0, 2.3f, -.3f, 0, kWalnut * 1.2f); panel(s.midAt(p, NySkin::Varnished), Face(b.at(0, 0, -.3f), -b.n), -1.9f, 1.9f, 0, 2.3f, 0, kWalnut);
        for (int i = 0; i < 10; ++i) for (int r = 0; r < 5; ++r) { const float u = -1.7f + .378f * (float)i, y = .85f + .28f * (float)r; panel(s.tinyAt(p, NySkin::Wood), b, u - .17f, u + .17f, y, y + .24f, .015f, kWalnut * (1.7f + .2f * (float)((i + r) % 2))); panel(s.tinyAt(p, NySkin::Bronze), b, u - .03f, u + .03f, y + .05f, y + .08f, .03f, kBrass); }
        for (int i = 0; i < 9; ++i) { const Vec3 h = f.at(-1.8f + .45f * (float)i, 2.7f, -.9f); for (int k = 0; k < 5; ++k) lathe(s.tinyAt(p, NySkin::Plaster), h - kUpY * (.12f + .1f * (float)k) + f.u * (.04f * (float)(k % 2 * 2 - 1)), { { 0, -.12f }, { .025f, -.03f }, { 0, .01f } }, i % 2 ? Vec3(.52f, .05f, .04f) : Vec3(.62f, .58f, .46f), 5); }
        s.solid(b, -1.9f, 1.9f, 0, 2.3f, -.3f, 0, Surface::Wood); scales(f, 1.3f);
    }
    void sweets(const Vec3& p, const Vec3& dir) {
        const Face f = booth(p, dir, 2.0f, 2.3f, "PENNYWORTH", { .60f, .22f, .34f }, Vec3(.60f, .42f, .44f), kMarble, "Pennyworth, sweets");
        const Vec3 c[7] = { { .66f, .10f, .16f }, { .70f, .54f, .08f }, { .14f, .42f, .26f }, { .66f, .60f, .54f }, { .20f, .28f, .56f }, { .68f, .34f, .06f }, { .30f, .13f, .06f } };
        for (int r = 0; r < 3; ++r) {
            const float y = .95f + .3f * (float)r, d = -.18f - .24f * (float)r; if (r) slab(s.midAt(p, NySkin::Wood), f, -1.9f, 1.9f, y - .04f, y, d - .12f, d + .12f, kMarble);
            for (int i = 0; i < 10; ++i) { const Vec3 j = f.at(-1.75f + .388f * (float)i, y, d); const Vec3 col = c[(i * 2 + r * 3) % 7]; lathe(s.tinyAt(p, NySkin::Plaster), j, { { .09f, 0 }, { .095f, .17f }, { .06f, .2f }, { .06f, .21f } }, col, 7); lathe(s.tinyAt(p, NySkin::Bronze), j + kUpY * .21f, { { .07f, 0 }, { .07f, .03f }, { .02f, .04f }, { 0, .06f } }, kBrass, 7); }
        }
        for (int i = 0; i < 5; ++i) {                        // walking sticks and lollies as big as plates
            const Vec3 a = f.at(-1.6f + .8f * (float)i, 1.75f, -.75f); rod(s.tinyAt(p, NySkin::Wood), a, a + kUpY * .4f, .012f, .012f, kPaper, 4);
            const Face l(a + kUpY * .56f, f.n); for (int k = 0; k < 4; ++k) disc(s.tinyAt(p, NySkin::Paper), l, 0, 0, .18f - .045f * (float)k, .02f + .006f * (float)k, k % 2 ? kPaper : c[(i * 3) % 7], 12); disc(s.tinyAt(p, NySkin::Paper), Face(l.o, -f.n), 0, 0, .18f, .02f, c[(i * 3) % 7], 12);
        }
    }
    void flowers(const Vec3& p, const Vec3& dir) {
        const Face f(p, dir);
        const Vec3 bloom[7] = { { .66f, .08f, .14f }, { .72f, .56f, .08f }, { .50f, .26f, .56f }, { .74f, .70f, .62f }, { .72f, .32f, .08f }, { .70f, .40f, .50f }, { .16f, .24f, .58f } };
        for (int r = 0; r < 3; ++r) {
            const float y = .3f * (float)r, d = -.35f - .65f * (float)r; bit(s.midAt(p, NySkin::SignBoard), f, 0, .5f * (y + .02f), d, 2.2f, .5f * (y + .02f), .25f, kPaint * 1.6f);
            for (int i = 0; i < 7; ++i) {
                const Vec3 c = f.at(-1.92f + .64f * (float)i, y + .02f, d); const int k = (i * 3 + r * 2) % 7; const float tall = k % 3 == 0 ? .75f : .5f;
                lathe(s.tinyAt(p, NySkin::Metal), c, { { .12f, 0 }, { .17f, .34f }, { .15f, .34f }, { 0, .3f } }, i % 3 ? kZinc : kPaint * 2, 7); ball(s.tinyAt(p, NySkin::Grass), c + kUpY * (.2f + .5f * tall), Vec3(.17f, .3f * tall + .05f, .17f), kLeaf * (.9f + .4f * s.rnd()), 3, 6);
                for (int j = 0; j < 6; ++j) { const Vec3 q = c + turned(1.05f * (float)j) * (j ? .15f : 0) + kUpY * (.3f + tall * .75f + .07f * s.rnd()); if (k % 2) ball(s.tinyAt(p, NySkin::Plaster), q, Vec3(.055f, .05f, .055f), bloom[k], 2, 5); else lathe(s.tinyAt(p, NySkin::Plaster), q, { { .01f, -.03f }, { .06f, .04f }, { 0, .02f } }, bloom[k], 5); }
            }
        }
        s.solid(f, -2.2f, 2.2f, 0, 1.0f, -2.1f, -.05f, Surface::Wood);
        const Vec3 a = f.at(-2.15f, 0, -2.0f), b = f.at(2.15f, 0, -2.0f), h = kUpY * 2.9f;
        for (const Vec3& q : { a, b }) rod(s.midAt(p, NySkin::Enamel), q, q + h, .03f, .03f, kPaint, 6);
        slab(s.midAt(p, NySkin::Wood), f, -2.15f, 2.15f, 2.4f, 2.95f, -2.04f, -1.96f, kPaint * .7f); panel(s.midAt(p, NySkin::Wood), Face(f.at(0, 0, -2.04f), -f.n), -2.15f, 2.15f, 2.4f, 2.95f, 0, kPaint * .7f); text(s.midAt(p, NySkin::Plaster), f, 0, 2.53f, .3f, "ROSA CUTS FLOWERS", kGold, -1.96f, -1.94f);
        s.place(NyUse::Shop, f.at(0, 0, .75f), -f.n, "Rosa, cut flowers");
    }
    // Boxes on a slope: what is in them depends on `kind`.
    void greens(const Vec3& p, const Vec3& dir, int kind, const char* name, const char* offer, const Vec3& cloth) {
        const Face f = booth(p, dir, 2.2f, 2.5f, name, cloth, kDeal * .8f, kDeal, offer);
        const Vec3 fruit[8] = { { .56f, .07f, .05f }, { .64f, .32f, .03f }, { .26f, .42f, .08f }, { .66f, .54f, .08f }, { .22f, .06f, .18f }, { .50f, .16f, .10f }, { .60f, .56f, .20f }, { .40f, .06f, .10f } }, root[8] = { { .60f, .28f, .05f }, { .16f, .32f, .10f }, { .46f, .34f, .20f }, { .62f, .58f, .50f }, { .20f, .07f, .16f }, { .52f, .08f, .05f }, { .28f, .40f, .14f }, { .56f, .40f, .10f } };
        Mesh& w = s.tinyAt(p, NySkin::Wood);
        for (int r = 0; r < 3; ++r) for (int i = 0; i < 6; ++i) {
            const float u = -1.78f + .71f * (float)i, d = .12f - .42f * (float)r, y = .86f + .2f * (float)r; const int k = (i * 3 + r * 5 + kind) % 8; const Vec3 col = kind ? root[k] : fruit[k];
            block(w, f.at(u, y + .09f, d), f.u * .33f, kUpY * .08f + f.n * .02f, f.n * .2f - kUpY * .05f, kDeal * 1.2f);
            for (int j = 0; j < 5; ++j) {
                const Vec3 c = f.at(u - .2f + .2f * (float)(j % 3) + (j > 2 ? .1f : 0), y + .21f + (j < 3 ? -.03f : .03f), d + (j < 3 ? .09f : -.09f)); const Vec3 t = col * (.85f + .3f * s.rnd());
                if (kind && k % 4 == 0) { rod(s.tinyAt(p, NySkin::Plaster), c - f.n * .1f, c + f.n * .1f, .012f, .045f, t, 5); tri(s.tinyAt(p, NySkin::Grass), kUpY, c + f.n * .09f, c + f.n * .22f + f.u * .06f + kUpY * .05f, c + f.n * .22f - f.u * .06f + kUpY * .05f, kLeaf); }
                else if (kind && k == 1) { ball(s.tinyAt(p, NySkin::Grass), c, Vec3(.11f, .09f, .11f), t, 3, 6); ball(s.tinyAt(p, NySkin::Grass), c + kUpY * .03f, Vec3(.07f, .075f, .07f), t * 1.6f, 3, 5); }
                else ball(s.tinyAt(p, NySkin::Plaster), c, k == 3 ? Vec3(.09f, .06f, .07f) : Vec3(.088f, .08f, .088f), t, 3, 5);
            }
            if (r == 0 && i % 2 == 0) tag(f.at(u, .86f, .34f), f.n, i == 0 ? "3" : i == 2 ? "5" : "12");
        }
        const Vec3 h = f.at(1.7f, 2.65f, -1.4f);
        if (!kind) for (int j = 0; j < 3; ++j) for (int k = 0; k < 7; ++k) { const Vec3 d = turned(.9f * (float)k), c = h - kUpY * (.25f + .22f * (float)j) - f.u * (1.1f * (float)(j % 2)); bent(s.tinyAt(p, NySkin::Plaster), { c + kUpY * .1f, c + d * .08f, c + d * .11f - kUpY * .12f }, .022f, fruit[3], 4); }       // bananas
        else for (int j = 0; j < 4; ++j) for (int k = 0; k < 7; ++k) ball(s.tinyAt(p, NySkin::Plaster), h - f.u * (.8f * (float)j) - kUpY * (.15f + .1f * (float)k) + turned(2.0f * (float)k) * .05f, Vec3(.05f, .05f, .05f), j % 2 ? kCream : Vec3(.50f, .26f, .10f), 3, 5);         // onions, garlic
        scales(f, -1.0f);
    }
    void coffee(const Vec3& p, const Vec3& dir) {
        const Face f = booth(p, dir, 2.1f, 2.5f, "BURNT BEAN", { .24f, .13f, .07f }, kWalnut * 1.2f, kMahogany, "Burnt Bean, a cup and a paper of beans");
        Mesh& m = s.tinyAt(p, NySkin::Metal);
        const Vec3 r = f.at(-1.1f, .0f, -1.75f);             // the roaster turns all morning
        for (float q : { -.35f, .35f }) for (float e : { -.2f, .2f }) beam(m, r + f.u * q + f.n * e, r + f.u * q + f.n * e + kUpY * .8f, .025f, kIron * 1.5f);
        rod(s.midAt(p, NySkin::Metal), r + kUpY * 1.1f - f.u * .45f, r + kUpY * 1.1f + f.u * .45f, .36f, .36f, kBrass * .8f, 12); for (float q : { -.3f, .3f }) rod(m, r + kUpY * 1.1f + f.u * (q - .03f), r + kUpY * 1.1f + f.u * (q + .03f), .375f, .375f, kIron * 1.5f, 12);
        lathe(m, r + f.u * .1f, { { .1f, 1.4f }, { .24f, 1.75f }, { .22f, 1.75f }, { 0, 1.5f } }, kBrass, 9); rod(m, r + kUpY * 1.35f - f.u * .35f, r + kUpY * 2.75f - f.u * .35f, .07f, .07f, kIron * 1.5f, 7); ball(s.tiny.at(p).glow, r + kUpY * .62f, Vec3(.25f, .05f, .12f), Vec3(.95f, .42f, .08f), 3, 7);
        s.solid(f, -1.6f, -.6f, 0, 1.6f, -2.1f, -1.4f, Surface::Metal);
        for (int i = 0; i < 6; ++i) { const Vec3 c = f.at(-1.7f + .5f * (float)i, .95f, -.45f); lathe(s.tinyAt(p, NySkin::Plaster), c, { { .17f, 0 }, { .2f, .1f }, { .19f, .24f }, { .22f, .28f }, { .17f, .27f } }, Vec3(.46f, .37f, .24f), 8); lathe(s.tinyAt(p, NySkin::Plaster), c + kUpY * .24f, { { .175f, 0 }, { .1f, .06f }, { 0, .08f } }, Vec3(.17f, .085f, .04f) * (1.0f + .25f * (float)(i % 4)), 8); }
        const Vec3 u = f.at(1.55f, .95f, -.4f); lathe(m, u, { { .16f, 0 }, { .13f, .08f }, { .2f, .2f }, { .2f, .55f }, { .08f, .7f }, { .04f, .78f }, { 0, .84f } }, kBrass, 10); rod(m, u + f.n * .18f + kUpY * .2f, u + f.n * .3f + kUpY * .17f, .015f, .015f, kBrass, 5);
        for (int i = 0; i < 6; ++i) lathe(s.tinyAt(p, NySkin::Paper), f.at(1.0f - .13f * (float)(i % 3), .95f + .07f * (float)(i / 3), -.15f), { { .035f, 0 }, { .05f, .07f }, { .045f, .07f }, { 0, .02f } }, kPaper, 6);
    }
    void pickles(const Vec3& p, const Vec3& dir) {           // no counter: barrels, and a plank over two
        const Face f(p, dir);
        for (int i = 0; i < 6; ++i) {
            const Vec3 c = f.at(-1.75f + .7f * (float)i, 0, i % 2 ? -.5f : -.38f);
            barrel(c, .33f, .95f, kDeal * (.8f + .1f * (float)(i % 3))); const Vec3 brine[3] = { { .20f, .28f, .08f }, { .42f, .10f, .16f }, { .50f, .46f, .16f } }; annulus(s.tinyAt(p, NySkin::Metal), c + kUpY * .88f, 0, .27f, brine[i % 3], brine[i % 3], 10);
            for (int k = 0; k < 5; ++k) { const Vec3 q = c + turned(2.3f * (float)k) * (.07f + .02f * (float)k) + kUpY * .89f, a = turned(1.7f * (float)k); if (i % 3) ball(s.tinyAt(p, NySkin::Plaster), q, Vec3(.045f, .035f, .045f), brine[i % 3] * 1.4f, 2, 5); else rod(s.tinyAt(p, NySkin::Plaster), q - a * .07f, q + a * .07f, .025f, .025f, brine[0] * 1.3f, 5); }
        }
        s.solid(f, -2.1f, 2.1f, 0, .95f, -.85f, -.05f, Surface::Wood);
        const Face b = f.by(0, 0, -2.2f); slab(s.midAt(p, NySkin::Wood), b, -2, 2, 0, .9f, -.5f, 0, kPaint * 1.4f); panel(s.midAt(p, NySkin::Wood), Face(b.at(0, 0, -.5f), -b.n), -2, 2, 0, .9f, 0, kPaint); bit(s.midAt(p, NySkin::Wood), b, 0, .92f, -.25f, 2.05f, .03f, .3f, kDeal * 1.2f); s.solid(b, -2, 2, 0, .95f, -.5f, 0, Surface::Wood);
        for (int i = 0; i < 16; ++i) { const Vec3 c = b.at(-1.8f + .24f * (float)i, .95f, -.25f); lathe(s.tinyAt(p, NySkin::Plaster), c, { { .085f, 0 }, { .085f, .22f }, { .06f, .26f } }, i % 3 == 0 ? Vec3(.46f, .08f, .14f) : i % 3 == 1 ? Vec3(.30f, .36f, .10f) : Vec3(.62f, .44f, .10f), 7); lathe(s.tinyAt(p, NySkin::Metal), c + kUpY * .26f, { { .065f, 0 }, { .065f, .03f }, { 0, .03f } }, kGold, 7); }
        for (float q : { -1.95f, 1.95f }) rod(s.midAt(p, NySkin::Enamel), b.at(q, .9f, -.25f), b.at(q, 2.6f, -.25f), .03f, .03f, kPaint, 6);
        slab(s.midAt(p, NySkin::Wood), b, -1.95f, 1.95f, 2.1f, 2.65f, -.28f, -.22f, kPaint * .7f); panel(s.midAt(p, NySkin::Wood), Face(b.at(0, 0, -.28f), -b.n), -1.95f, 1.95f, 2.1f, 2.65f, 0, kPaint * .7f); text(s.midAt(p, NySkin::Plaster), b, 0, 2.23f, .28f, "GUSS IN BRINE", kGold, -.22f, -.20f);
        s.place(NyUse::Shop, f.at(0, 0, .55f), -f.n, "Guss, anything in brine");
    }
    void barrel(const Vec3& c, float r, float h, const Vec3& col) {
        lathe(s.tinyAt(c, NySkin::Wood), c, { { .8f * r, 0 }, { r, .35f * h }, { r, .65f * h }, { .8f * r, h }, { .74f * r, h }, { .74f * r, .92f * h } }, col, 10);
        for (float y : { .12f, .38f, .62f, .88f }) { const float x = (y < .2f || y > .8f ? .89f : 1.02f) * r; lathe(s.tinyAt(c, NySkin::Ironwork), c, { { x, (y - .025f) * h }, { x + .01f, y * h }, { x, (y + .025f) * h } }, kIron * 1.4f, 10); }
    }
    void eggs(const Vec3& p, const Vec3& dir) {
        const Face f = booth(p, dir, 2.0f, 2.4f, "DELL FARMS", { .60f, .50f, .22f }, kDeal, kDeal * 1.2f, "Dell Farms, eggs and butter");
        for (int i = 0; i < 4; ++i) {
            const Vec3 c = f.at(-1.5f + .72f * (float)i, .95f, -.4f); lathe(s.tinyAt(p, NySkin::Wood), c, { { .22f, 0 }, { .3f, .16f }, { .28f, .16f }, { 0, .1f } }, Vec3(.46f, .34f, .16f), 10); bent(s.tinyAt(p, NySkin::Wood), { c + f.u * .29f + kUpY * .15f, c + f.u * .2f + kUpY * .4f, c - f.u * .2f + kUpY * .4f, c - f.u * .29f + kUpY * .15f }, .014f, Vec3(.46f, .34f, .16f), 4);
            for (int k = 0; k < 13; ++k) ball(s.tinyAt(p, NySkin::Paper), c + turned(2.4f * (float)k) * (.055f * std::sqrt((float)k)) + kUpY * (.17f - .003f * (float)k), Vec3(.034f, .042f, .034f), i % 2 ? Vec3(.56f, .36f, .22f) : kPaper, 3, 5);
        }
        slab(s.tinyAt(p, NySkin::Marble), f, 1.15f, 1.85f, .95f, .98f, -.65f, -.15f, kMarble); for (int i = 0; i < 6; ++i) slab(s.tinyAt(p, NySkin::Plaster), f, 1.2f + .21f * (float)(i % 3), 1.38f + .21f * (float)(i % 3), .98f + .1f * (float)(i / 3), 1.07f + .1f * (float)(i / 3), -.5f, -.25f, Vec3(.70f, .60f, .26f));
        for (int i = 0; i < 4; ++i) { const Vec3 c = f.at(-1.4f + .55f * (float)i, 0, -2.0f); lathe(s.tinyAt(p, NySkin::ZincSheet), c, { { .19f, 0 }, { .19f, .55f }, { .1f, .68f }, { .13f, .8f }, { 0, .84f } }, kZinc * 1.1f, 9); }
        for (int i = 0; i < 2; ++i) {                        // two hens that are not for sale, they say
            const Vec3 c = f.at(1.0f + .6f * (float)i, .0f, -1.9f); Mesh& w = s.tinyAt(p, NySkin::Wood); for (float q : { -.25f, .25f }) for (float e : { -.2f, .2f }) rod(w, c + f.u * q + f.n * e, c + f.u * q + f.n * e + kUpY * .5f, .012f, .012f, kDeal, 4); for (float y : { .02f, .5f }) bit(w, Face(c, f.n), 0, y, 0, .27f, .015f, .22f, kDeal); for (int k = 0; k < 6; ++k) rod(w, c + f.u * (-.2f + .08f * (float)k) + f.n * .2f, c + f.u * (-.2f + .08f * (float)k) + f.n * .2f + kUpY * .5f, .006f, .006f, kDeal, 3);
            const Vec3 hen = i ? Vec3(.46f, .22f, .09f) : kPaper; ball(s.tinyAt(p, NySkin::Paper), c + kUpY * .2f, Vec3(.14f, .11f, .12f), hen, 4, 7); ball(s.tinyAt(p, NySkin::Paper), c + kUpY * .34f + f.u * .1f, Vec3(.05f, .06f, .05f), hen, 3, 6); lathe(s.tinyAt(p, NySkin::Paper), c + kUpY * .38f + f.u * .1f, { { .03f, 0 }, { 0, .05f } }, Vec3(.56f, .05f, .04f), 4);
        }
        scales(f, 1.5f);
    }
    void pots(const Vec3& p, const Vec3& dir) {
        const Face f = booth(p, dir, 2.1f, 2.5f, "TIN AND COPPER", { .30f, .32f, .34f }, kPaint * 1.5f, kDeal, "Tin and Copper, pans and knives");
        const Vec3 cu(.50f, .22f, .10f); Mesh& m = s.tinyAt(p, NySkin::Metal);
        for (int i = 0; i < 9; ++i) { const float r = .1f + .02f * (float)(i % 5); const Vec3 h = f.at(-1.8f + .45f * (float)i, 2.68f, -.6f); rod(m, h, h - kUpY * .15f, .005f, .005f, kIron, 3); block(m, h - kUpY * .3f, f.u * .012f, kUpY * .15f, f.n * .005f, kIron * 2); const Face d(h - kUpY * (.45f + r), f.n); disc(m, d, 0, 0, r, .05f, i % 2 ? cu : kZinc, 10); disc(m, Face(d.o, -f.n), 0, 0, r, .0f, (i % 2 ? cu : kZinc) * .7f, 10); }
        for (int i = 0; i < 7; ++i) { const float r = .12f + .03f * (float)(i % 3); const Vec3 c = f.at(-1.75f + .5f * (float)i, .95f, -.4f); lathe(m, c, { { r, 0 }, { r, 1.1f * r }, { r + .02f, 1.15f * r }, { .3f * r, 1.5f * r }, { .06f, 1.6f * r }, { 0, 1.75f * r } }, i % 3 == 0 ? cu : i % 3 == 1 ? kZinc : Vec3(.10f, .20f, .36f), 10); for (float q : { -1.0f, 1.0f }) block(m, c + f.u * (q * (r + .03f)) + kUpY * (.8f * r), f.u * .04f, kUpY * .01f, f.n * .035f, kIron * 1.5f); }
        for (int i = 0; i < 8; ++i) { const Vec3 k = f.at(1.0f + .12f * (float)i, .955f, -.12f); block(m, k - f.n * .1f, f.u * .015f, kUpY * .003f, f.n * .11f, kZinc * 1.4f); block(m, k + f.n * .06f, f.u * .012f, kUpY * .01f, f.n * .05f, kWalnut); }
    }
    void bookStall(const Vec3& p, const Vec3& dir) {
        const Face f(p, dir);
        for (float q : { -1.15f, 1.15f }) { s.table(f.at(q, 0, -.45f), dir, 1.05f, .42f, .78f, kDeal); for (int i = 0; i < 6; ++i) s.books(f.at(q - .8f + .32f * (float)i, .785f, -.45f + .12f * (float)(i % 2)), dir, 2 + (i * 3) % 5); }
        const Face b = f.by(0, 0, -2.3f); s.bookcase(b, -2.1f, 2.1f, 0, 2.2f, kDeal); s.solid(b, -2.1f, 2.1f, 0, 2.2f, 0, .36f, Surface::Wood); panel(s.midAt(p, NySkin::Softwood), Face(b.at(0, 0, 0), -b.n), -2.1f, 2.1f, 0, 2.2f, 0, kDeal * .6f);
        s.sign(b.by(0, 2.4f, .1f), 0, 0, .26f, "BOOKS READ ONCE", kPaint * .7f, kGold); s.stool(f.at(0, 0, -1.4f), .5f, kLeather);
        s.place(NyUse::Shop, f.at(0, 0, .6f), -f.n, "Books read once"); const Vec3 l = f.at(1.8f, .785f, -.6f); s.deskLamp(l, dir, kPaint * 2);
    }
    void crates(const Vec3& p, int n) {
        float y = 0; for (int i = 0; i < n; ++i) { const float t = .4f * (s.rnd() - .5f), h = .16f; const Vec3 x(std::cos(t), 0, std::sin(t)), z(-x.z, 0, x.x), c = p + kUpY * (y + h); Mesh& m = s.tinyAt(p, NySkin::Wood); block(m, c, x * .4f, kUpY * (h - .02f), z * .28f, kDeal * (.8f + .3f * s.rnd())); for (float e : { -1.0f, 1.0f }) for (float q : { -.5f, .5f }) block(m, c + z * (e * .285f) + kUpY * (q * h), x * .42f, kUpY * .05f, z * .01f, kDeal * 1.3f); y += 2 * h; }
        s.out.solid(p + kUpY * (.5f * y), Vec3(.44f, .5f * y, .36f), Surface::Wood);
    }
    void barrow(const Vec3& p, const Vec3& dir) {            // a porter's, with sacks
        const Face f(p, dir); Mesh& w = s.tinyAt(p, NySkin::Wood);
        for (float q : { -.22f, .22f }) { rod(w, f.at(q, .12f, .5f), f.at(q, .62f, -.75f), .025f, .025f, kDeal, 5); rod(s.tinyAt(p, NySkin::Ironwork), f.at(q * 1.3f - .02f, .16f, .45f), f.at(q * 1.3f + .02f, .16f, .45f), .16f, .16f, kIron * 1.4f, 10); }
        for (int i = 0; i < 3; ++i) { rod(w, f.at(-.22f, .22f + .13f * (float)i, .25f - .33f * (float)i), f.at(.22f, .22f + .13f * (float)i, .25f - .33f * (float)i), .02f, .02f, kDeal, 4); ball(s.tinyAt(p, NySkin::Plaster), f.at(0, .4f + .14f * (float)i, .22f - .28f * (float)i), Vec3(.27f, .13f, .24f), Vec3(.46f, .38f, .25f) * (.9f + .1f * (float)i), 4, 7); }
        s.solid(f, -.3f, .3f, 0, .8f, -.75f, .6f, Surface::Wood);
    }
};

struct Loft {
    Inner& s;
    void gallery() {
        const float a0 = 28.24f, a1 = 94.16f, w0 = 9.4f, w1 = 17.5f, y = kMezz, t = .3f;
        s.boards(a0, a1, w0, w1, y + .014f, .4f, kDeal * 1.1f, true); s.ceiling(NySkin::Softwood, a0, a1, w0, w1, y - t, kDeal * .75f); s.solid(a0, a1, w0, w1, y - t, y);
        for (int i = 0; i < 11; ++i) {                       // edges, joists, and the posts at the back
            const float x0 = lerpf(a0, a1, (float)i / 11.0f), x1 = lerpf(a0, a1, (float)(i + 1) / 11.0f);
            for (float w : { w0, w1 }) { const Face f(s.at(0, w), w == w0 ? kSouth : kNorth); const float u = f.u.x; slab(s.fineAt(s.at(x0 + 3, w, y), NySkin::Enamel), f, std::min(u * x0, u * x1), std::max(u * x0, u * x1), y - t - .1f, y + .06f, 0, .07f, kPaint); s.rail(s.at(x0, w + (w == w0 ? .08f : -.08f), y), s.at(x1, w + (w == w0 ? .08f : -.08f), y), 1.05f, w == w0 ? Inner::Rail::Iron : Inner::Rail::Brass, false); }
            beam(s.midAt(s.at(x0, 13, y), NySkin::Enamel), s.at(x0 + .1f, w0, y - t - .08f), s.at(x0 + .1f, w1, y - t - .08f), .08f, kPaint);
            if (i) { const Vec3 p = s.at(x0, w1 - .15f, 0); lathe(s.midAt(p, NySkin::Enamel), p, { { .2f, 0 }, { .2f, .1f }, { .1f, .2f }, { .085f, 4.1f }, { .2f, 4.45f }, { .2f, 4.6f } }, kPaint, 8); s.out.solid(p + kUpY * 1.5f, Vec3(.12f, 1.5f, .12f), Surface::Metal); }
        }
        s.solid(a0, a1, w0 + .03f, w0 + .13f, y, y + 1.05f, Surface::Metal); s.solid(a0, a1, w1 - .13f, w1 - .03f, y, y + 1.05f, Surface::Metal);
        for (int k = 0; k < 2; ++k) {                        // a stair at each end
            const float foot = k ? 102.0f : 20.4f, end = k ? a1 : a0, c = 10.5f, hw = .95f; const Vec3 d = k ? kWest : kEast;
            s.flight(s.at(foot, c, 0), d, hw, 28, y / 28.0f, .28f, kDeal * 1.2f, NySkin::Softwood, .25f);
            for (float q : { -1.0f, 1.0f }) {
                s.rail(s.at(foot + d.x * .15f, c + q * hw, .1f), s.at(end, c + q * hw, y), 1.0f, Inner::Rail::Iron, false);
                for (int j = 0; j < 2; ++j) { const float x0 = lerpf(foot, end, (float)j / 2.0f), x1 = lerpf(foot, end, (float)(j + 1) / 2.0f), h = y * (float)(j + 1) / 2.0f; s.solid(std::min(x0, x1), std::max(x0, x1), c + q * (hw + .02f) - .04f, c + q * (hw + .02f) + .04f, std::max(0.0f, h - 2.6f), h + .3f, Surface::Metal); }
            }
            s.rail(s.at(end + (k ? -.08f : .08f), c + hw + .05f, y), s.at(end + (k ? -.08f : .08f), w1, y), 1.05f, Inner::Rail::Iron, true);
            s.sign(Face(s.at(foot - d.x * .1f, 10.5f, 2.9f), -d), 0, 0, .22f, "TABLES UPSTAIRS", kPaint * .7f, kGold); for (float q : { -.9f, .9f }) rod(s.midAt(s.at(foot, 10.5f, 2), NySkin::Metal), s.at(foot, c + q, 0), s.at(foot, c + q, 3.3f), .03f, .03f, kPaint, 6);
        }
        // Kitchen in the middle, back to the windows: a long bar, a range, plates.
        const Face bar_(s.at(61.0f, 15.0f, y), kSouth);
        s.counter(bar_, -4.2f, 4.2f, 1.05f, .65f, kPaint * 1.5f, kMarble); s.till(bar_.at(3.6f, 1.08f, -.3f), kNorth);
        s.sign(bar_.by(0, 2.75f, -1.6f), 0, 0, .34f, "UPSTAIRS KITCHEN", kPaint * .7f, kGold);
        const Face rg(s.at(61.0f, 17.25f, y), kSouth); Mesh& m = s.midAt(rg.o, NySkin::Metal);
        slab(m, rg, -2.0f, 1.0f, 0, .9f, 0, .7f, kIron * 1.6f); for (int i = 0; i < 3; ++i) { slab(s.tinyAt(rg.o, NySkin::Metal), rg, -1.85f + .95f * (float)i, -1.05f + .95f * (float)i, .15f, .65f, .7f, .73f, kIron * 2.4f); const Vec3 pt = rg.at(-1.45f + .95f * (float)i, .9f, .35f); lathe(s.tinyAt(rg.o, NySkin::Metal), pt, { { .2f, 0 }, { .2f, .3f }, { .18f, .3f }, { 0, .25f } }, i == 1 ? Vec3(.50f, .22f, .10f) : kZinc, 10); }
        slab(m, rg, -2.1f, 1.1f, 1.85f, 2.2f, 0, .8f, kZinc); slab(s.midAt(rg.o, NySkin::Wood), rg, 1.3f, 4.1f, 0, 2.0f, 0, .4f, kDeal); for (int r = 0; r < 3; ++r) for (int i = 0; i < 6; ++i) lathe(s.tinyAt(rg.o, NySkin::Plaster), rg.at(1.55f + .45f * (float)i, .95f + .38f * (float)r, .42f), { { .07f, 0 }, { .12f, .02f }, { .12f, .12f }, { 0, .12f } }, kPaper, 8);
        s.solid(rg, -2.1f, 4.1f, 0, 2.0f, 0, .7f, Surface::Metal);
        for (int i = 0; i < 6; ++i) { s.stool(bar_.at(-3.6f + 1.2f * (float)i, 0, .5f), .74f, kLeather); if (i % 2) plate(bar_.at(-3.6f + 1.2f * (float)i, 1.075f, -.12f), i); }
        s.place(NyUse::Shop, bar_.at(3.1f, 0, .6f), kNorth, "Upstairs Kitchen, soup and pie");
        // Tables: round for two, long ones to share, each with something left on it.
        int k = 0;
        for (float a : { 31.5f, 35.8f, 40.1f, 44.4f, 48.7f, 72.5f, 76.8f, 81.1f, 85.4f, 89.7f }) {
            const bool shared = k % 3 == 1; const Vec3 p = s.at(a, shared ? 13.6f : 15.4f, y);
            if (shared) { s.table(p, kEast, 2.0f, .42f, .76f, kDeal); for (int j = 0; j < 6; ++j) { const float q = j % 2 ? 1.0f : -1.0f; s.chair(p + Vec3(q * .78f, 0, -1.3f + 1.3f * (float)(j / 2)), kEast * -q, kPaint * 1.8f, kDeal); if (j % 4 != 3) plate(p + Vec3(q * .22f, .77f, -1.3f + 1.3f * (float)(j / 2)), j + k); } }
            else for (float w : { 15.6f, 12.6f }) { const Vec3 c = s.at(a, w, y); s.roundTable(c, .42f, kMarble); const Vec3 d = turned(.7f * (float)k + (w > 14 ? 0 : 1.1f)); s.chair(c + d * .74f, -d, kPaint * 1.8f, kLeather); s.chair(c - d * .74f, d, kPaint * 1.8f, kLeather); plate(c + kUpY * .78f + d * .15f, k); lathe(s.tinyAt(c, NySkin::Hide), c + kUpY * .78f - d * .12f, { { .04f, 0 }, { .06f, .1f }, { .03f, .16f } }, Vec3(.16f, .28f, .34f), 7); ball(s.tinyAt(c, NySkin::Hide), c + kUpY * 1.0f - d * .12f, Vec3(.06f, .06f, .06f), k % 2 ? Vec3(.66f, .14f, .12f) : Vec3(.70f, .56f, .12f), 3, 6); }
            ++k;
        }
        for (int i = 0; i < 7; ++i) { const Vec3 p = s.at(32.0f + 9.7f * (float)i, 13.2f, 9.9f); s.pendant(p, 2.1f, .2f, kPaint * 2); s.lamp(p - kUpY * 2.5f, 95, 11); }
        for (int i = 0; i < 6; ++i) { const float a = 33.6f + 11.4f * (float)i; if (std::fabs(a - 61) < 6) continue; s.lamp(s.at(a, 14.0f, kMezz - .9f), 85, 11); s.pendant(s.at(a, 14.0f, kMezz - .3f), .35f, .16f, kPaint * 2); }
        for (float a : { 29.3f, 68.4f, 93.2f }) s.palm(s.at(a, 16.6f, y), 2.1f, kBrick * 1.4f);
        s.seat(s.at(44.4f, 11.6f, y), kNorth, "A table over the market"); s.look(s.at(52.6f, 10.0f, y), kSouth, "The whole market at once");
        s.room("Tannery Market, gallery", a0, a1, w0, w1, y, 8.6f, .4f, .5f);
    }
    void plate(const Vec3& p, int what) {
        Mesh& m = s.tinyAt(p, NySkin::Plaster); lathe(m, p, { { .07f, 0 }, { .13f, .015f }, { .11f, .018f }, { 0, .01f } }, kPaper, 10);
        if (what % 3 == 0) { lathe(m, p + kUpY * .012f, { { .08f, 0 }, { .085f, .04f }, { 0, .05f } }, Vec3(.54f, .32f, .10f), 9); } else if (what % 3 == 1) { ball(m, p + kUpY * .03f, Vec3(.05f, .03f, .05f), Vec3(.34f, .14f, .06f), 3, 6); ball(m, p + kUpY * .025f + Vec3(.05f, 0, .04f), Vec3(.03f, .02f, .03f), kLeaf * 1.4f, 2, 5); }
        lathe(m, p + Vec3(.2f, 0, .06f), { { .03f, 0 }, { .036f, .11f }, { .03f, .11f }, { 0, .07f } }, what % 2 ? Vec3(.46f, .26f, .08f) : kPaper, 7);
    }

    void cellar() {
        const float a0 = 84.0f, a1 = 112.0f, w0 = -20.0f, w1 = -10.0f, y = kCellar, top = kCellarTop, h0 = 101.0f, h1 = 107.0f, g0 = -12.1f, g1 = -10.2f;
        const Vec3 damp(.30f, .15f, .11f), lime(.52f, .49f, .42f);
        const Vec3 lo = s.at(a0, w0), hi = s.at(a1, w1), c0 = s.at(h0, g0), c1 = s.at(h1, g1);
        s.out.vaults.push_back({ lo.x, lo.z, hi.x, hi.z }); s.out.cuts.push_back({ c0.x, c0.z, c1.x, c1.z });
        s.tiles(NySkin::Pavement, a0, a1, w0, w1, y + .012f, 1.0f, Vec3(.24f, .22f, .20f), Vec3(.20f, .185f, .17f)); s.solid(a0 - .4f, a1 + .4f, w0 - .4f, w1 + .4f, y - .4f, y);
        const Wall north = s.alongA(w1, kSouth), south = s.alongA(w0, kNorth), west = s.alongW(a0, kEast), east = s.alongW(a1, kWest);
        s.wall(NySkin::Brick, north, a0, a1, y, top, {}, 0, damp); s.wall(NySkin::Brick, south, a0, a1, y, top, {}, 0, damp); s.wall(NySkin::Brick, west, w0, w1, y, top, {}, 0, damp); s.wall(NySkin::Brick, east, w0, w1, y, top, {}, 0, damp);
        for (float w : { w0 - .4f, w1 }) s.solid(a0 - .4f, a1 + .4f, w, w + .4f, y, top); s.solid(a0 - .4f, a0, w0, w1, y, top); s.solid(a1, a1 + .4f, w0, w1, y, top);
        s.solid(a0, h0, w0, w1, top, 0); s.solid(h1, a1, w0, w1, top, 0); s.solid(h0, h1, w0, g0, top, 0); s.solid(h0, h1, g1, w1, top, 0);
        // Groined vaults on square piers; flat beams where the stair comes through.
        const float sp = -2.05f, rise = top - sp - .03f;
        for (int i = 0; i < 4; ++i) for (int r = 0; r < 2; ++r) { if (r && i >= 2) continue; const float x0 = a0 + 7.0f * (float)i, z0 = r ? -15.0f : w0; const Vec3 v[4] = { s.at(x0, z0), s.at(x0 + 7, z0), s.at(x0 + 7, z0 + 5), s.at(x0, z0 + 5) }; s.vault(NySkin::Brick, v, sp, rise, 0, lime, lime * .8f, .07f, 5); }
        // Where the vaults stop, brick from their edge up to the beams.
        auto spandrel = [&](const Vec3& from, const Vec3& to, const Vec3& looks) {
            for (int i = 0; i < 10; ++i) {
                const float t0 = (float)i / 10.0f, t1 = (float)(i + 1) / 10.0f; auto h = [&](float t) { const float k = 2 * t - 1; return sp - .04f + rise * std::sqrt(std::max(0.0f, 1 - k * k)); };
                const Vec3 a = lerp(from, to, t0), b = lerp(from, to, t1); facing(s.fineAt(lerp(from, to, .5f), NySkin::Brick), looks, a + kUpY * h(t0), b + kUpY * h(t1), b + kUpY * top, a + kUpY * top, damp);
            }
        };
        for (float a : { 98.0f, 105.0f }) spandrel(s.at(a, -14.99f), s.at(a + 7.0f, -14.99f), kNorth);
        spandrel(s.at(98.01f, -15.0f), s.at(98.01f, w1), kEast);
        for (int i = 0; i < 4; ++i) { const float x0 = i == 0 ? 98.0f : i == 1 ? h1 : h0, x1 = i == 0 ? h0 : i == 1 ? a1 : h1, z0 = i == 3 ? g1 : -15.0f, z1 = i == 2 ? g0 : w1; s.ceiling(NySkin::Softwood, x0, x1, z0, z1, top, kDeal * .6f); }
        for (float a : { 99.4f, 100.8f, 107.2f, 108.8f, 110.4f }) beam(s.midAt(s.at(a, -12.5f, top), NySkin::Softwood), s.at(a, -15, top - .1f), s.at(a, w1, top - .1f), .09f, kDeal * .5f);
        for (float a : { 91.0f, 98.0f, 105.0f }) { const Vec3 p = s.at(a, -15.0f, y); sweep(s.midAt(p, NySkin::Brick), rect(p - Vec3(.3f, 0, .3f), p + Vec3(.3f, 0, .3f)), true, y, { { .12f, 0 }, { .12f, .3f }, { 0, .4f }, { 0, 1.4f }, { .1f, 1.5f }, { .1f, 1.75f } }, damp * 1.2f); s.out.solid(p + kUpY * 1.4f, Vec3(.32f, 1.4f, .32f)); }
        // The stair, and iron round the hole above it.
        s.flight(s.at(h1 - 21 * .28f, .5f * (g0 + g1), y), kEast, .5f * (g1 - g0) - .02f, 21, -y / 21.0f, .28f, Vec3(.36f, .34f, .31f), NySkin::Stone);
        for (int k = 0; k < 4; ++k) { const bool al = k < 2; const Face f(s.at(al ? 0 : (k == 2 ? h0 : h1), al ? (k ? g1 : g0) : 0), k == 0 ? kNorth : k == 1 ? kSouth : k == 2 ? kEast : kWest); const float p = al ? h0 : g0, q = al ? h1 : g1, u = al ? f.u.x : f.u.z; panel(s.midAt(s.at(104, -11, 0), NySkin::Stone), f, std::min(u * p, u * q), std::max(u * p, u * q), top, .035f, 0, Vec3(.36f, .34f, .31f)); }
        s.rail(s.at(h0 - .06f, g0 - .06f, 0), s.at(h1, g0 - .06f, 0), 1.05f, Inner::Rail::Iron, true); s.rail(s.at(h0 - .06f, g1 + .06f, 0), s.at(h1, g1 + .06f, 0), 1.05f, Inner::Rail::Iron, true); s.rail(s.at(h0 - .06f, g0 - .06f, 0), s.at(h0 - .06f, g1 + .06f, 0), 1.05f, Inner::Rail::Iron, true);
        s.rail(s.at(h1 - 21 * .28f, g0 + .08f, y + .1f), s.at(h1, g0 + .08f, 0), .95f, Inner::Rail::Iron, false);
        s.sign(Face(s.at(h1 + .02f, -11.15f, 2.5f), kEast), 0, 0, .2f, "CELLARS", kPaint * .7f, kGold); for (float w : { g0 - .06f, g1 + .06f }) rod(s.midAt(s.at(h1, w), NySkin::Metal), s.at(h1, w, 0), s.at(h1, w, 2.85f), .03f, .03f, kPaint, 6);
        // Tuns on their sides along the south wall, chalk marks on the heads.
        Trade t{ s };
        for (int i = 0; i < 6; ++i) {
            const Vec3 c = s.at(85.6f + 2.2f * (float)i, w0 + 1.2f, y + 1.05f), a(0, 0, 1); Mesh& m = s.midAt(c, NySkin::Wood); const Vec3 col = kDeal * (.7f + .08f * (float)(i % 3));
            rod(m, c - a * .95f, c, .72f, .88f, col, 14); rod(m, c, c + a * .95f, .88f, .72f, col, 14);
            for (float z : { -.75f, -.3f, .3f, .75f }) rod(s.midAt(c, NySkin::Ironwork), c + a * (z - .04f), c + a * (z + .04f), .9f - .16f * std::fabs(z), .9f - .16f * std::fabs(z), kIron * 1.4f, 14);
            const Face f(c + a * .955f, kNorth); disc(m, f, 0, 0, .66f, .0f, col * 1.15f, 14); slab(s.tinyAt(c, NySkin::Wood), f, -.08f, .08f, -.62f, .62f, 0, .04f, col * .8f); rod(s.tinyAt(c, NySkin::Bronze), f.at(0, -.45f, 0), f.at(0, -.45f, .16f), .025f, .025f, kBrass, 6); const char mark[2] = { (char)('A' + i), 0 }; text(s.tinyAt(c, NySkin::Plaster), f, .3f, .1f, .2f, mark, kPaper, .005f, .008f);
            for (float z : { -.55f, .55f }) block(m, s.at(85.6f + 2.2f * (float)i, w0 + 1.2f + z, y + .12f), Vec3(.75f, 0, 0), kUpY * .12f, Vec3(0, 0, .12f), kDeal * .5f);
        }
        s.solid(84.6f, 97.6f, w0 + .2f, w0 + 2.2f, y, y + 1.95f, Surface::Wood);
        const Vec3 rind[4] = { { .58f, .42f, .16f }, { .46f, .36f, .24f }, { .62f, .54f, .38f }, { .38f, .16f, .08f } };
        for (int k = 0; k < 2; ++k) {                        // cheese on planks, turned every day by somebody
            const Face f(s.at(k ? 107.6f : 101.6f, w0 + .1f, y), kNorth); for (float u : { -2.4f, 0.0f, 2.4f }) slab(s.midAt(f.o, NySkin::Softwood), f, u - .05f, u + .05f, 0, 1.95f, 0, .5f, kDeal * .7f);
            for (int r = 0; r < 4; ++r) { slab(s.midAt(f.o, NySkin::Wood), f, -2.4f, 2.4f, .25f + .45f * (float)r, .29f + .45f * (float)r, 0, .5f, kDeal * .9f); for (int i = 0; i < 9; ++i) if (s.rnd() < .88f) lathe(s.tinyAt(f.o, NySkin::Plaster), f.at(-2.12f + .53f * (float)i, .29f + .45f * (float)r, .25f), { { .2f, 0 }, { .215f, .08f }, { .2f, .16f }, { 0, .16f } }, rind[(r + (i > 4 ? 1 : 0) + k) % 4] * (.9f + .2f * s.rnd()), 9); }
            s.solid(f, -2.45f, 2.45f, 0, 1.95f, 0, .5f, Surface::Wood);
        }
        const Face bins = north.face(89.4f, y);              // bottles, necks out
        for (int i = 0; i < 6; ++i) for (int r = 0; r < 3; ++r) { const float u = -3.4f + 1.36f * (float)i, v = .1f + .62f * (float)r; for (int j = 0; j < 9; ++j) rod(s.tinyAt(bins.o, NySkin::Metal), bins.at(u - .4f + .2f * (float)(j % 5) + (j > 4 ? .1f : 0), v + .1f + (j > 4 ? .18f : 0), .38f), bins.at(u - .4f + .2f * (float)(j % 5) + (j > 4 ? .1f : 0), v + .1f + (j > 4 ? .18f : 0), .52f), .075f, .03f, j % 3 ? Vec3(.05f, .12f, .06f) : Vec3(.16f, .05f, .05f), 6); }
        for (int r = 0; r < 4; ++r) slab(s.midAt(bins.o, NySkin::Softwood), bins, -4.1f, 4.1f, .02f + .62f * (float)r, .08f + .62f * (float)r, 0, .5f, kDeal * .7f); for (int i = 0; i < 7; ++i) slab(s.midAt(bins.o, NySkin::Softwood), bins, -4.1f + 1.36f * (float)i, -4.04f + 1.36f * (float)i, 0, 1.94f, 0, .5f, kDeal * .7f); s.solid(bins, -4.1f, 4.1f, 0, 1.95f, 0, .55f, Surface::Wood);
        const Vec3 tb = s.at(95.0f, -13.2f, y); s.table(tb, kNorth, .7f, .45f, .76f, kDeal); s.candle(tb + Vec3(.3f, .77f, 0), .16f); s.papers(tb + Vec3(-.2f, .765f, 0), .3f, 3); lathe(s.tinyAt(tb, NySkin::ZincSheet), tb + Vec3(.1f, .77f, .2f), { { .04f, 0 }, { .04f, .17f }, { .014f, .23f }, { .014f, .3f } }, Vec3(.05f, .12f, .06f), 7); for (float q : { -.4f, .35f }) lathe(s.tinyAt(tb, NySkin::Plaster), tb + Vec3(q, .77f, -.2f), { { .03f, 0 }, { .035f, .08f }, { .03f, .08f }, { 0, .02f } }, kZinc, 7); s.stool(tb + Vec3(-.3f, 0, .85f), .46f, kDeal); s.stool(tb + Vec3(.3f, 0, -.85f), .46f, kDeal);
        for (int i = 0; i < 4; ++i) { const Vec3 p = s.at(109.6f + .72f * (float)(i % 3), -14.1f + .7f * (float)(i / 3), y); t.barrel(p, .32f, .9f, kDeal * .8f); } s.solid(109.2f, 111.5f, -14.5f, -13.0f, y, y + .9f, Surface::Wood); t.crates(s.at(98.9f, -10.6f, y), 4);
        for (int i = 0; i < 4; ++i) { const float a = 87.5f + 7.0f * (float)i, w = i % 2 ? -17.6f : -14.6f; s.pendant(s.at(a, w, top - .04f), .3f, .12f, kIron * 2, kLampWarm); s.lamp(s.at(a, w, top - .75f), 62, 9); } s.lamp(s.at(100.2f, -11.2f, top - .5f), 45, 8);
        s.look(s.at(92.2f, w0 + 2.7f, y), kSouth, "Six tuns, and D is always empty"); s.seat(tb + Vec3(.95f, 0, -.85f), kNorth, "The cellarman's table");
        s.room("Tannery Market, cellar", a0, a1, w0, w1, y, top, .1f, .95f);
    }
};
} // namespace

void marketStalls(Inner& s) {
    Trade t{ s };
    auto at = [&](float a, float w) { return s.at(a, w, 0); };
    // Nave: two rows that face each other across the middle.
    t.fish(at(27, -3.6f), kNorth); t.oysters(at(37, -5.0f)); t.butcher(at(48, -3.6f), kNorth); t.cheese(at(57.5f, -3.6f), kNorth); t.bread(at(67, -3.6f), kNorth); t.spices(at(76.5f, -3.6f), kNorth); t.sweets(at(86, -3.6f), kNorth); t.flowers(at(95.5f, -3.6f), kNorth);
    t.greens(at(27, 3.6f), kSouth, 0, "MOORE AND SON FRUIT", "Moore and Son, fruit", { .10f, .30f, .12f }); t.coffee(at(37, 3.6f), kSouth); t.greens(at(47, 3.6f), kSouth, 1, "ROOTS AND GREENS", "Roots and greens", { .30f, .36f, .08f }); t.pickles(at(57.5f, 3.6f), kSouth); t.eggs(at(67, 3.6f), kSouth); t.pots(at(76.5f, 3.6f), kSouth); t.bookStall(at(86, 3.6f), kSouth);
    // South aisle, between the gates; under the gallery, between the docks.
    t.greens(at(43, -15.4f), kNorth, 0, "ORCHARD LANE", "Orchard Lane, apples and pears", { .50f, .10f, .08f }); t.flowers(at(91.0f, -15.6f), kNorth);
    t.pots(at(40, 12.6f), kSouth); t.greens(at(84.5f, 12.6f), kSouth, 1, "BIN AND SACK", "Bin and Sack, roots by weight", { .34f, .24f, .12f });
    // What porters leave about.
    for (int i = 0; i < 6; ++i) t.crates(at(24.4f + 16.4f * (float)i, i % 2 ? -19.6f : 16.2f), 2 + i % 3);
    t.barrow(at(52.6f, 17.0f), kEast); t.barrow(at(66.0f, -14.0f), kWest);
    for (int i = 0; i < 5; ++i) t.barrel(at(108.5f + .75f * (float)(i % 3), 14.0f + .75f * (float)(i / 3)), .33f, .95f, kDeal * .9f);
    s.solid(108.1f, 110.4f, 13.6f, 15.1f, 0, .95f, Surface::Wood);
    for (float w : { -1.0f, 1.0f }) s.bench(s.at(105.0f, w * 2.4f, 0), w > 0 ? kSouth : kNorth, 1.4f, kDeal);
    s.seat(s.at(105.0f, 1.6f, 0), kSouth, "A bench by the back door");
}

void marketGallery(Inner& s) {
    Loft l{ s };
    l.gallery();
    l.cellar();
}

} // namespace nyb
} // namespace pm
