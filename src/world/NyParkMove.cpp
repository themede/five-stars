// What moves in the park: the carousel, the swings, boats, birds and sea lions.
// Every place is a function of the time, and every circle keeps clear of the next.
#include "NyParkPlan.h"

namespace pm {
namespace nypark {
NyPart rowboat(const Vec3& paint, bool rower) {
    NyPart p;
    SimpleMeshData& w = p.of(NySkin::Wood);
    // Ribs from stern to bow: half beam, sheer.
    const int n = 9;
    auto rib = [&](int i, int k, float s, float in) {                 // k 0 keel, 1 bilge, 2 gunwale
        const float t = (float)i / (n - 1), z = -1.75f + 3.55f * t, b = (.62f * std::pow(std::sin(PI * (.18f + .80f * t)), .7f) + .02f) - in, y = .40f + .16f * sq(2 * t - .9f);
        return k == 2 ? Vec3(s * b, y, z) : k == 1 ? Vec3(s * b * .82f, .10f + in, z) : Vec3(0, -.06f + in, z);
    };
    for (float s : { -1.0f, 1.0f })
        for (int i = 0; i + 1 < n; ++i) {
            for (int k = 0; k < 2; ++k) {
                facing(w, Vec3(s, k ? .1f : -1.5f, 0), rib(i, k, s, 0), rib(i + 1, k, s, 0), rib(i + 1, k + 1, s, 0), rib(i, k + 1, s, 0), k ? paint : paint * .7f);
                facing(w, Vec3(-s, k ? .1f : 1.5f, 0), rib(i, k, s, .03f), rib(i + 1, k, s, .03f), rib(i + 1, k + 1, s, .03f), rib(i, k + 1, s, .03f), kOak * (k ? 1.0f : .8f));
            }
            beam(w, rib(i, 2, s, 0), rib(i + 1, 2, s, 0), .025f, kWhite);
        }
    for (int side = 0; side < 2; ++side) {                             // the transom
        const float in = side ? .03f : 0.0f;
        facing(w, Vec3(0, 0, side ? 1.0f : -1.0f), rib(0, 1, -1, in), rib(0, 1, 1, in), rib(0, 2, 1, in), rib(0, 2, -1, in), paint);
        tri(w, Vec3(0, 0, side ? 1.0f : -1.0f), rib(0, 1, -1, in), rib(0, 1, 1, in), rib(0, 0, 1, in), paint);
    }
    for (float z : { -1.15f, -.05f, .95f }) box(w, Vec3(0, .27f, z), Vec3(z > .5f ? .46f : .53f, .02f, .12f), kOak * 1.2f);
    for (float s : { -1.0f, 1.0f }) rod(p.of(NySkin::Ironwork), Vec3(s * .60f, .40f, .32f), Vec3(s * .60f, .52f, .32f), .02f, .02f, kIron, 5);
    if (rower) {
        SimpleMeshData& m = p.of(NySkin::Plaster);
        const Vec3 skin(.52f, .34f, .25f), shirt(.62f, .60f, .55f), cloth(.10f, .13f, .20f);
        // The one who rows sits facing the stern; the one who does not faces him.
        for (int k = 0; k < 2; ++k) {
            const float f = k ? 1.0f : -1.0f, z = k ? -1.15f : -.05f;
            const Vec3 top = k ? Vec3(.50f, .14f, .16f) : shirt;
            lathe(m, Vec3(0, .28f, z), { { .17f, 0 }, { .15f, .22f }, { .19f, .44f }, { .15f, .56f }, { .06f, .60f }, { .055f, .67f } }, top, 10);
            ball(m, Vec3(0, 1.05f, z + .01f * f), Vec3(.085f, .12f, .10f), skin, 6, 9);
            ball(m, Vec3(0, 1.10f, z - .02f * f), Vec3(.095f, .10f, .11f), k ? Vec3(.20f, .10f, .05f) : Vec3(.60f, .50f, .28f), 5, 9);
            for (float s : { -1.0f, 1.0f }) {
                rod(m, Vec3(s * .09f, .34f, z), Vec3(s * .12f, .46f, z + f * .40f), .085f, .06f, cloth, 7);
                rod(m, Vec3(s * .12f, .46f, z + f * .40f), Vec3(s * .12f, .08f, z + f * .50f), .06f, .04f, cloth, 7);
                rod(m, Vec3(s * .19f, .80f, z), Vec3(s * .27f, .60f, z + f * .20f), .05f, .04f, top, 6);
                rod(m, Vec3(s * .27f, .60f, z + f * .20f), Vec3(s * .16f, .55f, z + f * .42f), .04f, .032f, skin, 6);
            }
        }
    }
    return p;
}

namespace {
float turns(double t, double period, double phase = 0.0) { const double u = t / period + phase; return (float)(u - std::floor(u)); }

NyPart duck(bool drake, bool swan) {
    NyPart p;
    SimpleMeshData& m = p.of(NySkin::Plaster);
    const float s = swan ? 2.1f : 1.0f;
    const Vec3 body = swan ? Vec3(.70f, .70f, .67f) : drake ? Vec3(.42f, .40f, .37f) : Vec3(.27f, .18f, .11f), head = swan ? body : drake ? Vec3(.04f, .20f, .11f) : body, bill = swan ? Vec3(.62f, .26f, .05f) : Vec3(.58f, .42f, .08f);
    ball(m, Vec3(0, .06f, 0) * s, Vec3(.095f, .08f, .19f) * s, body, 5, 9);
    ball(m, Vec3(0, .09f, -.17f) * s, Vec3(.04f, .03f, .08f) * s, body * .8f, 3, 6);
    const Vec3 a = Vec3(0, .10f, .13f) * s, b = Vec3(0, swan ? .34f : .20f, swan ? .12f : .18f) * s;
    rod(m, a, b, .042f * s, .028f * s, head, 7);
    ball(m, b + Vec3(0, .02f, .02f) * s, Vec3(.035f, .036f, .046f) * s, head, 5, 7);
    rod(m, b + Vec3(0, .015f, .05f) * s, b + Vec3(0, 0, .11f) * s, .018f * s, .010f * s, bill, 5);
    return p;
}

struct ParkMover : NyMover {
    int platform, coat[4], swing, boat[2], oar, mother, drake, young, swan, lion;
    int add(NyPart&& p, float range) {
        models.emplace_back();
        models.back().part = std::move(p);
        models.back().part.range = range;
        return (int)models.size() - 1;
    }
    void put(int model, const Mat4& m) { models[(size_t)model].at.push_back(m); }

    ParkMover() {
        const Vec3 cream(.66f, .60f, .44f), red(.46f, .06f, .05f), blue(.08f, .18f, .36f);
        {
            // Floor, drum, canopy: everything of the carousel that turns as one.
            NyPart p;
            SimpleMeshData& w = p.of(NySkin::Wood);
            SimpleMeshData& m = p.of(NySkin::Metal);
            const float R = kCarouselR, y = kCarouselY, eave = 4.1f;
            lathe(w, Vec3(), { { R, y - .05f }, { R, y } }, red, 40);
            for (int i = 0; i < 40; ++i) tri(w, kUp, heading(TWO_PI * (float)i / 40) * R + kUp * y, heading(TWO_PI * (float)(i + 1) / 40) * R + kUp * y, kUp * y, kOak * (i & 1 ? 1.15f : .9f));
            for (int i = 0; i < 12; ++i) {
                const Vec3 a = heading(TWO_PI * (float)i / 12), b = heading(TWO_PI * (float)(i + 1) / 12), o = normalize(a + b);
                // The drum's panels: a mirror in a gilt frame, a painted one above.
                facing(w, o, a * 1.75f + kUp * y, b * 1.75f + kUp * y, b * 1.75f + kUp * eave, a * 1.75f + kUp * eave, i & 1 ? cream : red);
                facing(m, o, a * 1.70f + b * .08f + kUp * 1.0f, b * 1.70f + a * .08f + kUp * 1.0f, b * 1.70f + a * .08f + kUp * 2.6f, a * 1.70f + b * .08f + kUp * 2.6f, Vec3(.30f, .38f, .42f));
                beam(m, a * 1.79f + kUp * y, a * 1.79f + kUp * eave, .045f, kGilt);
                for (float h : { .9f, 2.75f }) beam(m, a * 1.79f + kUp * h, b * 1.79f + kUp * h, .035f, kGilt);
            }
            const int n = 20;
            for (int i = 0; i < n; ++i) {
                const Vec3 a = heading(TWO_PI * (float)i / n), b = heading(TWO_PI * (float)(i + 1) / n), o = normalize(a + b), e = o * (R + .35f);
                const Vec3 col = i & 1 ? cream : red;
                const float r = R + .35f;
                facing(m, kUp + o * .2f, a * r + kUp * (eave + .55f), b * r + kUp * (eave + .55f), b * 1.6f + kUp * 6.5f, a * 1.6f + kUp * 6.5f, col);
                tri(m, kUp + o, a * 1.6f + kUp * 6.5f, b * 1.6f + kUp * 6.5f, kUp * 7.3f, col);
                facing(m, -kUp, a * r + kUp * eave, b * r + kUp * eave, b * 1.7f + kUp * eave, a * 1.7f + kUp * eave, blue * 1.4f);
                // The rounding board, its scallop and a lamp on each.
                facing(m, o, a * r + kUp * eave, b * r + kUp * eave, b * r + kUp * (eave + .55f), a * r + kUp * (eave + .55f), i & 1 ? blue : cream);
                for (float k : { 1.0f, -1.0f }) tri(m, o * k, a * r + kUp * eave, b * r + kUp * eave, e * .99f + kUp * (eave - .32f), i & 1 ? red : kGilt);
                beam(m, a * (r + .02f) + kUp * (eave + .57f), b * (r + .02f) + kUp * (eave + .57f), .05f, kGilt);
                ball(p.glow, a * (r + .05f) + kUp * (eave + .28f), Vec3(.07f, .07f, .07f), Vec3(.85f, .66f, .36f), 4, 6);
                ball(p.glow, lerp(a, b, .5f) * (R * .55f) + kUp * (eave - .06f), Vec3(.06f, .05f, .06f), Vec3(.85f, .66f, .36f), 3, 6);
                if (i % 2 == 0) beam(m, a * 1.75f + kUp * (eave - .05f), a * r + kUp * (eave - .05f), .035f, kGilt);
            }
            lathe(m, kUp * 7.25f, { { .16f, 0 }, { .06f, .2f }, { .18f, .45f }, { .03f, .75f }, { .02f, 1.5f }, { 0, 1.5f } }, kGilt, 10);
            for (float s : { 0.0f, 1.0f }) { const Vec3 a(0, 7.95f + .35f * s, 0); tri(m, Vec3(1, 0, 0), a, a + kUp * .35f, a + Vec3(0, .17f, .8f), red); tri(m, Vec3(-1, 0, 0), a, a + kUp * .35f, a + Vec3(0, .17f, .8f), red); }
            // Two chariots for those who will not ride: a bench between swan-necked sides.
            for (float s : { -1.0f, 1.0f }) {
                NyPart c;
                SimpleMeshData& t = c.of(NySkin::Wood);
                for (float x : { -.55f, .55f }) {
                    block(t, Vec3(x, .42f, 0), Vec3(.04f, 0, 0), kUp * .36f, Vec3(0, 0, .8f), s > 0 ? blue * 1.3f : red);
                    Vec3 at(x, .7f, .75f);
                    for (int k = 1; k <= 6; ++k) { const float q = (float)k / 6; const Vec3 to(x, .7f + .75f * q, .75f + .30f * std::sin(PI * q)); beam(t, at, to, .06f, kGilt); at = to; }
                    ball(t, at + Vec3(0, .02f, .08f), Vec3(.07f, .07f, .14f), kGilt, 4, 7);
                }
                box(t, Vec3(0, .42f, -.35f), Vec3(.5f, .05f, .25f), kOak);
                block(t, Vec3(0, .75f, -.68f), Vec3(.51f, 0, 0), Vec3(0, .32f, -.05f), Vec3(0, 0, .04f), kOak);
                append(p, c, pose(Vec3(s * 4.6f, y, 0), s > 0 ? PI : 0));
            }
            platform = add(std::move(p), 0);
        }
        const Vec3 coats[4] = { Vec3(.66f, .64f, .58f), Vec3(.15f, .09f, .06f), Vec3(.42f, .27f, .15f), Vec3(.36f, .36f, .38f) }, tacks[4] = { red, kGilt, blue, Vec3(.08f, .28f, .14f) }, manes[4] = { Vec3(.52f, .40f, .20f), Vec3(.05f, .04f, .04f), Vec3(.64f, .60f, .50f), Vec3(.12f, .12f, .13f) };
        for (int i = 0; i < 4; ++i) {
            NyPart h = horse(coats[i], manes[i], tacks[i], true);
            // Its brass pole goes with it, through the floor and into the canopy.
            rod(h.of(NySkin::GoldLeaf), Vec3(0, -.5f, .02f), Vec3(0, 3.95f, .02f), .025f, .025f, kGilt, 6);
            coat[i] = add(std::move(h), 130);
        }
        {
            NyPart p;                                                 // hung from its own origin
            for (float x : { -.24f, .24f }) beam(p.of(NySkin::Ironwork), Vec3(x, 0, 0), Vec3(x, -1.92f, 0), .012f, kIron * 2);
            box(p.of(NySkin::Wood), Vec3(0, -1.94f, 0), Vec3(.27f, .025f, .11f), Vec3(.10f, .10f, .11f));
            swing = add(std::move(p), 110);
        }
        boat[0] = add(rowboat(Vec3(.46f, .10f, .06f), true), 170);
        boat[1] = add(rowboat(Vec3(.12f, .32f, .20f), true), 170);
        {
            NyPart p;                                                 // +x from the rowlock, a little inboard
            rod(p.of(NySkin::Wood), Vec3(-.42f, .10f, 0), Vec3(1.25f, -.30f, 0), .022f, .022f, kOak * 1.5f, 6);
            block(p.of(NySkin::Wood), Vec3(1.47f, -.353f, 0), Vec3(.24f, -.0576f, 0), Vec3(.015f, .0625f, 0), Vec3(0, 0, .012f), kOak * 1.5f);
            oar = add(std::move(p), 120);
        }
        mother = add(duck(false, false), 90);
        drake = add(duck(true, false), 90);
        young = add([] { NyPart q; append(q, duck(false, false), pose(Vec3(), 0, 0, 0, .5f)); for (SimpleVertex& v : q.of(NySkin::Plaster).verts) v.col = v.col * .4f + Vec3(.36f, .28f, .07f); return q; }(), 60);
        swan = add(duck(false, true), 130);
        lion = add(seaLion(true), 110);
    }

    void update(double seconds, float, const Vec3&) override {
        for (NyModel& m : models) m.at.clear();
        // The ride: five turns in a hundred seconds, up to speed and down again, then
        // forty at rest. Whole turns, so it ends as it began.
        const float ride = 100, ease = 10, s = (float)std::fmod(seconds, 140.0), q = std::min(s, ride);
        const float top = 5 * TWO_PI / (ride - ease);
        const float a = q < ease ? .5f * top * q * q / ease : q > ride - ease ? 5 * TWO_PI - .5f * top * sq(ride - q) / ease : top * (q - .5f * ease);
        put(platform, pose(kCarousel, a));
        const struct { int count; float r, lift; } ring[3] = { { 14, 6.35f, .22f }, { 10, 4.65f, .26f }, { 6, 3.05f, .18f } };
        for (int k = 0; k < 3; ++k)
            for (int i = 0; i < ring[k].count; ++i) {
                if (k == 1 && i % 5 == 0) continue;                    // the chariots are here
                const float at = TWO_PI * ((float)i + (k == 1 ? 2.5f : .5f * (float)(k & 1))) / (float)ring[k].count + a;
                // The crank turns four times to the platform's one; neighbours are half a stroke apart.
                const float up = ring[k].lift * std::sin(4 * a + PI * (float)i + .7f * (float)k) + .34f;
                put(coat[(i * 3 + k) % 4], pose(kCarousel + heading(at) * ring[k].r + kUp * (kCarouselY - .10f + up), at + HALF_PI));
            }
        for (int i = 0; i < 4; ++i) {
            // Some swing high, one hardly moves.
            static const float x[4] = { -2.45f, -1.0f, 1.0f, 2.45f }, high[4] = { .62f, .09f, .48f, .70f };
            put(swing, pose(Vec3(kSwingX + x[i], 2.42f, kSwingZ), 0, high[i] * std::sin((float)(TWO_PI * turns(seconds, 2.83, .21 * i)))));
        }
        for (int i = 0; i < 2; ++i) {
            // Round an oval each side of the bridge, a stroke every 2.4 s.
            const Vec3 c = kPond + Vec3(i ? 12.6f : -13.6f, 0, i ? .3f : 0);
            const float rx = i ? 5.4f : 6.2f, rz = 4.4f, th = TWO_PI * (i ? 1 - turns(seconds, 84, .3) : turns(seconds, 90)), dir = i ? -1.0f : 1.0f;
            const Vec3 v(dir * rx * std::cos(th), 0, -dir * rz * std::sin(th));
            const float stroke = TWO_PI * turns(seconds, i ? 2.6 : 2.4);
            const Mat4 at = pose(c + Vec3(rx * std::sin(th), kPondY + .008f * std::sin(stroke), rz * std::cos(th)), std::atan2(v.x, v.z), .012f * std::sin(stroke));
            put(boat[i], at);
            for (float e : { 0.0f, PI })
                put(oar, pose(Vec3(e > 0 ? -.60f : .60f, .52f, .32f), e + (e > 0 ? 1.0f : -1.0f) * .55f * std::sin(stroke), 0, -.16f * std::max(0.0f, std::cos(stroke))) * at);
        }
        // Ducks keep to the middle of the boats' rounds, swans go to and fro under the bridge.
        for (int i = 0; i < 7; ++i) {
            const bool west = i < 5;
            const Vec3 c = kPond + Vec3(west ? -13.6f : 12.6f, kPondY, west ? 0 : .3f);
            const float th = TWO_PI * turns(seconds, west ? 55 : 48, west ? -.052 * i - (i ? .02 : 0) : .5 * i), bob = .006f * std::sin((float)(TWO_PI * turns(seconds, 1.9, .31 * i)));
            put(west ? (i ? young : mother) : (i == 5 ? drake : mother), pose(c + heading(th) * 1.35f + kUp * bob, th + HALF_PI));
        }
        for (int i = 0; i < 2; ++i) {
            const float th = TWO_PI * turns(seconds, 76, .12 * i);
            const Vec3 v(1.0f * std::cos(th), 0, -5.0f * std::sin(th));
            put(swan, pose(kPond + Vec3(1.0f * std::sin(th), kPondY, 5.0f * std::cos(th)), std::atan2(v.x, v.z)));
        }
        for (int i = 0; i < 3; ++i) {
            // Round the rock, under for a while and up again.
            const float th = TWO_PI * turns(seconds, 19, i / 3.0), dive = std::sin((float)(TWO_PI * turns(seconds, 7.5, .37 * i)));
            put(lion, pose(kZoo + heading(th) * 3.5f + kUp * (kSealY - .06f - .22f * (1 - smootherstep01(.5f + .9f * dive))), th + HALF_PI, .12f * std::cos((float)(TWO_PI * turns(seconds, 7.5, .37 * i)))));
        }
    }
};
}
}

std::unique_ptr<NyMover> makeNyPark() { return std::make_unique<nypark::ParkMover>(); }
} // namespace pm
