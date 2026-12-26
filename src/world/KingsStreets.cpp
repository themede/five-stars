// Between the houses: the strip of trees down the parkway, setts and old tram rails
// by the river, poles and wires in the wooden streets, a square with a bandstand,
// and the courts under the road where it comes down.
#include "KingsKit.h"
#include "Roads.h"

namespace pm {
namespace kingspart {
namespace {
using kings::kStreetZ;

void mall(const NewYork& city, NyDetail& out) {
    NyPatches p(80.0f, 200.0f), base(160.0f, 0.0f);
    uint32_t rng = 0x3A11u;
    const float X = kings::kAvenueX[kings::kParkway], half = .5f * kings::kMall - .25f;
    std::vector<Vec3> stops;                                           // z and the half width of what crosses there
    for (int k = 0; k < kings::kStreets; ++k) {
        stops.push_back(Vec3(kStreetZ[k], kings::streetKerb(k), 0));
        if (k == kings::kAbove) stops.push_back(Vec3(kings::kPlazaZ, 9.0f, 0));
    }
    for (size_t i = 0; i + 1 < stops.size(); ++i) {
        const float z1 = stops[i].x - stops[i].y - 5.5f, z0 = stops[i + 1].x + stops[i + 1].y + 5.5f, len = z1 - z0;
        if (len < 20) continue;
        const float c = .5f * (z0 + z1), h = .5f * len;
        NyPart& b = base.at(Vec3(X, 0, c));
        for (float s : { -1.0f, 1.0f }) {
            box(b.of(NySkin::Granite), Vec3(X + s * (half - .1f), .08f, c), Vec3(.12f, .08f, h), kGranite);
            mat(b.of(NySkin::Grass), X + (s > 0 ? 1.3f : -half + .2f), z0 + .3f, X + (s > 0 ? half - .2f : -1.3f), z1 - .3f, .12f, Vec3(1, 1, 1));
            for (float z = z0; z < z1; z += 2 * h) box(b.of(NySkin::Granite), Vec3(X, .08f, s > 0 ? z1 : z0), Vec3(half, .08f, .12f), kGranite);
        }
        mat(b.of(NySkin::Stone), X - 1.3f, z0, X + 1.3f, z1, .125f, kLime * .55f);
        int n = 0;
        for (float z = z0 + 5; z < z1 - 3; z += 8.6f, ++n) {
            if (std::fabs(z - 194) < 7) continue;                      // the memorial arch
            for (float s : { -1.0f, 1.0f }) {
                const Vec3 t(X + s * 2.75f, 0, z + (s > 0 ? 0 : 4.3f));
                if (t.z > z1 - 3 || std::fabs(t.z - 194) < 7 || city.decks().ceiling(t.x, t.z, -2.0f) < 50) continue;
                out.trees.push_back({ t, pick(rng, 9.5f, 13.5f), pick(rng, 2.6f, 3.5f), dice(rng, 1000) });
                out.solid(t + kUp * 1.5f, Vec3(.2f, 1.5f, .2f), Surface::Wood);
                const Vec3 o(X + s * 1.75f, .12f, t.z + 4.3f);
                if (o.z < z1 - 3 && n % 2 == (s > 0)) bench(out, p.at(o), o, -s * HALF_PI, kPlank, kIron);
            }
            if (n % 3 == 1) lampPost(out, p.at(Vec3(X, 0, z)), Vec3(X + (n % 2 ? 1.55f : -1.55f), .1f, z + 2.0f), 4.0f, kIron);
            if (n % 5 == 2) for (int k = 0; k < 14; ++k) {             // a bed of bulbs
                const Vec3 q(X + 2.75f + pick(rng, -.7f, .7f), .12f, z + 4 + pick(rng, -1.6f, 1.6f));
                ball(p.at(q).of(NySkin::Plaster), q + kUp * .22f, Vec3(.07f, .09f, .07f), kPaint[(n + i) % 8], 3, 5);
                beam(p.at(q).of(NySkin::Grass), q, q + kUp * .2f, .012f, kHedge);
            }
        }
    }
    base.into(out);
    p.into(out);
}

void setts(const RoadNet& net, NyDetail& out) {
    // Laid over the tarmac clear of the junctions, in courses, crowned and patched.
    NyPatches p(80.0f, 230.0f);
    uint32_t rng = 0x5E775u;
    for (int i = 0; i < net.linkCount(); ++i) {
        const RoadLink& L = net.link(i);
        const Vec3 a = net.node(L.a).pos, b = net.node(L.b).pos;
        if (L.fast() || a.x < ny::kIslandX || length(b - a) < 45) continue;
        const bool water = std::fabs(a.x - b.x) < 1 && a.x < kings::kAvenueX[0] + 1;
        const bool under = std::fabs(a.z - b.z) < 1 && std::max(a.x, b.x) < kings::kAvenueX[1] + 1 && a.z > 100 && a.z < 460;
        if (!water && !under) continue;
        const Vec3 d = normalize(b - a), r = cross(kUp, d);
        const float len = length(b - a), w = 4.4f;
        for (float s = 13.5f; s < len - 13.5f; s += .62f) {
            const Vec3 c = a + d * (s + .31f);
            SimpleMeshData& m = p.at(c).of(NySkin::Stone);
            const float tone = pick(rng, .50f, .72f);
            // One course: two halves falling to the gutters, a dark joint before the next.
            for (float k : { -1.0f, 1.0f })
                facing(m, kUp, c - d * .275f + kUp * .062f, c + d * .275f + kUp * .062f, c + d * .275f + r * (k * w) + kUp * .048f, c - d * .275f + r * (k * w) + kUp * .048f, kGranite * (tone * pick(rng, .93f, 1.07f)));
        }
        const int parts = (int)((len - 27.0f) / 60.0f) + 1;
        for (int j = 0; j < parts; ++j) {                              // the bed they lie in, and the rails
            const Vec3 u = a + d * lerpf(13.5f, len - 13.5f, (float)j / (float)parts), v = a + d * lerpf(13.5f, len - 13.5f, (float)(j + 1) / (float)parts);
            NyPart& q = p.at((u + v) * .5f);
            auto strip = [&](NySkin skin, float r0, float r1, float y, const Vec3& col) { facing(q.of(skin), kUp, u + r * r0 + kUp * y, u + r * r1 + kUp * y, v + r * r1 + kUp * y, v + r * r0 + kUp * y, col); };
            strip(NySkin::Granite, -w, w, .042f, kGranite * .28f);
            if (water) for (float k : { .8f, 2.24f }) strip(NySkin::Metal, k - .035f, k + .035f, .070f, Vec3(.40f, .38f, .36f));
        }
    }
    p.into(out);
}

void wires(const NewYork& city, NyDetail& out) {
    // Poles down one side of the wooden streets, transformers on some, a service drop to every house.
    NyPatches p(90.0f, 200.0f);
    const Vec3 pole(.20f, .15f, .11f), wire(.03f, .03f, .035f);
    auto sag = [&](SimpleMeshData& m, const Vec3& a, const Vec3& b, float drop, float half) {
        Vec3 last = a;
        for (int i = 1; i <= 6; ++i) { const float t = (float)i / 6; const Vec3 q = lerp(a, b, t) - kUp * (drop * 4 * t * (1 - t)); beam(m, last, q, half, wire); last = q; }
    };
    for (int k = 0; k < kings::kStreets - 1; ++k) {
        const float x0 = (k >= 9 ? kings::kAvenueX[1] : kings::kAvenueX[3]) + 16, x1 = kings::kAvenueX[4] - 9;
        const float z = kStreetZ[k] - kings::streetKerb(k) - .45f;
        Vec3 last;
        int n = 0;
        for (float x = x0; x < x1; x += 28.5f) {
            for (int a = 1; a < 5; ++a)
                if (std::fabs(x - kings::kAvenueX[a]) < kings::avenueKerb(a) + 4) x = kings::kAvenueX[a] + kings::avenueKerb(a) + 4;
            const Vec3 f(x, 0, z), t = f + kUp * 9.2f;
            NyPart& q = p.at(f);
            rod(q.of(NySkin::Wood), f, t, .15f, .10f, pole, 7);
            box(q.of(NySkin::Wood), t - kUp * .5f, Vec3(.05f, .06f, 1.1f), pole);
            box(q.of(NySkin::Wood), t - kUp * 1.3f, Vec3(.05f, .06f, .8f), pole);
            out.solid(f + kUp * 4.5f, Vec3(.15f, 4.5f, .15f), Surface::Wood);
            for (float s : { -1.0f, -.4f, .4f, 1.0f }) lathe(q.of(NySkin::Metal), t + Vec3(0, -.44f, s), { { .05f, 0 }, { .06f, .08f }, { 0, .14f } }, Vec3(.25f, .38f, .36f), 6);
            if (n % 3 == 1) lathe(q.of(NySkin::Metal), t + Vec3(.36f, -2.7f, 0), { { .26f, 0 }, { .26f, .9f }, { .1f, .95f }, { 0, 1.0f } }, Vec3(.36f, .37f, .36f), 10);
            if (n) {
                for (float s : { -1.0f, -.4f, .4f, 1.0f }) sag(q.of(NySkin::Metal), last + Vec3(0, -.32f, s), t + Vec3(0, -.32f, s), .55f, .011f);
                sag(q.of(NySkin::Metal), last - kUp * 1.25f, t - kUp * 1.25f, .7f, .03f);
            }
            last = t;
            ++n;
        }
        for (const KingsHouse& h : city.kingsHouses()) {
            if (h.kind != NyZone::Frame || h.out.z >= 0 || std::fabs(h.at.z0 - h.front - kings::streetLine(k) - kStreetZ[k]) > 1) continue;
            const float hx = .5f * (h.at.x0 + h.at.x1);
            if (hx < x0 || hx > x1) continue;
            const Vec3 a(hx, 7.9f, z);
            sag(p.at(a).of(NySkin::Metal), a, Vec3(hx + 2, h.high - .2f, h.at.z0), .4f, .012f);
        }
    }
    p.into(out);
}

void square(const NewYork& city, NyDetail& out) {
    const NyBlock* park = nullptr;
    for (const NyBlock& b : city.kings()) if (b.zone == NyZone::Park && b.z1 < 905.0f) park = &b;
    if (!park) return;
    NyPart p, fine;
    fine.range = 200.0f;
    uint32_t rng = 0x197u;
    const Vec3 c = park->centre();
    const float hx = .5f * (park->x1 - park->x0), hz = .5f * (park->z1 - park->z0);
    // Paths corner to corner and across, a round in the middle.
    SimpleMeshData& s = p.of(NySkin::Stone);
    auto path = [&](const Vec3& a, const Vec3& b, float w, float y) {
        const Vec3 r = cross(kUp, normalize(b - a)) * w;
        facing(s, kUp, a - r + kUp * y, a + r + kUp * y, b + r + kUp * y, b - r + kUp * y, kLime * .62f);
    };
    path(c + Vec3(-hx, 0, -hz), c + Vec3(hx, 0, hz), 1.7f, .045f);
    path(c + Vec3(-hx, 0, hz), c + Vec3(hx, 0, -hz), 1.7f, .055f);
    path(c + Vec3(-hx, 0, 0), c + Vec3(hx, 0, 0), 1.5f, .065f);
    lathe(s, c, { { 13.0f, .02f }, { 13.0f, .075f }, { 0, .076f } }, kLime * .66f, 32);
    // The bandstand: eight posts, a floor up five steps, an onion of a roof.
    lathe(p.of(NySkin::Granite), c, { { 5.0f, 0 }, { 5.0f, .8f }, { 5.15f, .82f }, { 5.15f, .9f }, { 0, .901f } }, kGranite, 8);
    out.solid(c + kUp * .45f, Vec3(4.6f, .45f, 3.4f)); out.solid(c + kUp * .45f, Vec3(3.4f, .45f, 4.6f));
    stairs(out, p.of(NySkin::Stone), c + Vec3(0, 0, -6.3f), Vec3(0, 0, 1), 2.6f, .9f, 1.75f, 5, kLime, 0.0f);
    for (int i = 0; i < 8; ++i) {
        const Vec3 a = heading(TWO_PI * ((float)i + .5f) / 8) * 4.6f, b = heading(TWO_PI * ((float)i + 1.5f) / 8) * 4.6f;
        lathe(fine.of(NySkin::Metal), c + a + kUp * .9f, { { .16f, 0 }, { .16f, .2f }, { .08f, .3f }, { .07f, 2.9f }, { .2f, 3.2f }, { .2f, 3.3f } }, kPaint[3] * .7f, 8);
        out.solid(c + a + kUp * 2.4f, Vec3(.1f, 1.5f, .1f), Surface::Metal);
        block(p.of(NySkin::Wood), c + (a + b) * .5f + kUp * 4.3f, (b - a) * .52f, kUp * .22f, normalize(a + b) * .06f, kWhite);
        if (i != 3) railing(fine.of(NySkin::Metal), c + a + kUp * .9f, c + b + kUp * .9f, .95f, .35f, kPaint[3] * .7f, 2, .015f);
        for (int k = 0; k < 3; ++k) ball(p.glow, c + lerp(a, b, ((float)k + .5f) / 3) + kUp * 4.0f, Vec3(.06f, .06f, .06f), Vec3(.8f, .65f, .4f), 3, 5);
    }
    lathe(p.of(NySkin::Metal), c + kUp * 4.5f, { { 5.4f, 0 }, { 4.7f, .5f }, { 2.4f, 1.3f }, { 1.6f, 2.0f }, { 1.5f, 2.6f }, { .7f, 3.3f }, { .1f, 3.7f }, { .06f, 5.0f }, { 0, 5.1f } }, Vec3(.20f, .33f, .28f), 8);
    facing(p.of(NySkin::Wood), -kUp, c + Vec3(-3.8f, 4.5f, -3.8f), c + Vec3(3.8f, 4.5f, -3.8f), c + Vec3(3.8f, 4.5f, 3.8f), c + Vec3(-3.8f, 4.5f, 3.8f), kWhite * .8f);
    out.lamps.push_back({ c + kUp * 3.9f, kWarm, 210, 13, 66, 28 });
    // Trees where no path is, benches round the ring, lamps at the corners, beds.
    for (float x = -hx + 5; x < hx - 3; x += 10.5f) for (float z = -hz + 5; z < hz - 3; z += 10.0f) {
        const Vec3 q(x + pick(rng, -1.5f, 1.5f), 0, z + pick(rng, -1.5f, 1.5f));
        const float d1 = std::fabs(q.z * hx - q.x * hz) / std::sqrt(hx * hx + hz * hz), d2 = std::fabs(q.z * hx + q.x * hz) / std::sqrt(hx * hx + hz * hz);
        if (d1 < 3.4f || d2 < 3.4f || std::fabs(q.z) < 3.2f || length(q) < 16) continue;
        out.trees.push_back({ c + q, pick(rng, 9, 14), pick(rng, 2.8f, 4.2f), dice(rng, 1000) });
        out.solid(c + q + kUp * 1.5f, Vec3(.22f, 1.5f, .22f), Surface::Wood);
    }
    for (int i = 0; i < 12; ++i) {
        const float a = TWO_PI * ((float)i + .5f) / 12;
        const Vec3 q = c + heading(a) * 11.6f;
        if (i % 3 != 1) bench(out, fine, q, a + PI, kPlank, kIron);
        else for (int k = 0; k < 12; ++k) { const Vec3 o = c + heading(a + pick(rng, -.18f, .18f)) * pick(rng, 14.0f, 16.5f); ball(fine.of(NySkin::Plaster), o + kUp * .22f, Vec3(.11f, .10f, .11f), kPaint[(i + k) % 8], 3, 5); ball(fine.of(NySkin::Grass), o + kUp * .1f, Vec3(.2f, .12f, .2f), kHedge, 3, 6); }
    }
    for (float x : { -1.0f, 1.0f }) for (float z : { -1.0f, 1.0f }) lampPost(out, fine, c + Vec3(x * .48f * hx, 0, z * .62f * hz), 4.2f, kIron);
    out.places.push_back({ NyUse::Look, c + Vec3(0, 0, -8), 1.4f, 0, 0, Vec3(), "Ivy Square bandstand" });
    out.parts.push_back(std::move(p));
    out.parts.push_back(std::move(fine));
}

void courts(const NewYork& city, NyDetail& out) {
    // Two basketball courts and a boules pitch either side of the descending road.
    NyPart p;
    p.range = 230.0f;
    uint32_t rng = 0xC0u;
    auto line = [&](float x0, float z0, float x1, float z1) { mat(p.of(NySkin::Plaster), std::min(x0, x1) - .04f, std::min(z0, z1) - .04f, std::max(x0, x1) + .04f, std::max(z0, z1) + .04f, .07f, kWhite); };
    int n = 0;
    for (const Vec3& c : { Vec3(2214, 0, 289), Vec3(2252, 0, 289), Vec3(2214, 0, 191) }) {
        const float hx = 14.0f, hz = 7.5f;
        mat(p.of(NySkin::Stone), c.x - hx - 2, c.z - hz - 2, c.x + hx + 2, c.z + hz + 2, .05f, n == 1 ? Vec3(.12f, .26f, .20f) : Vec3(.30f, .13f, .10f));
        for (float s : { -1.0f, 1.0f }) {
            line(c.x - hx, c.z + s * hz, c.x + hx, c.z + s * hz); line(c.x + s * hx, c.z - hz, c.x + s * hx, c.z + hz);
            line(c.x + s * hx, c.z - 1.8f, c.x + s * (hx - 5.8f), c.z - 1.8f); line(c.x + s * hx, c.z + 1.8f, c.x + s * (hx - 5.8f), c.z + 1.8f); line(c.x + s * (hx - 5.8f), c.z - 1.8f, c.x + s * (hx - 5.8f), c.z + 1.8f);
            const Vec3 b(c.x + s * (hx + 1.0f), 0, c.z), in(-s, 0, 0);
            beam(p.of(NySkin::Ironwork), b, b + kUp * 3.2f, .07f, kIron * 2); beam(p.of(NySkin::Ironwork), b + kUp * 3.1f, b + in * 1.9f + kUp * 3.3f, .05f, kIron * 2);
            block(p.of(NySkin::Wood), b + in * 2.0f + kUp * 3.45f, Vec3(0, 0, .9f), kUp * .53f, in * .025f, kWhite);
            for (int k = 0; k < 10; ++k) { const Vec3 o = b + in * 2.4f + kUp * 3.05f; beam(p.of(NySkin::Metal), o + heading(TWO_PI * (float)k / 10) * .23f, o + heading(TWO_PI * (float)(k + 1) / 10) * .23f, .012f, kPaint[4]); beam(p.of(NySkin::Plaster), o + heading(TWO_PI * (float)k / 10) * .23f, o + heading(TWO_PI * ((float)k + .5f) / 10) * .14f - kUp * .4f, .006f, kWhite); }
            out.solid(b + kUp * 1.6f, Vec3(.1f, 1.6f, .1f), Surface::Metal);
        }
        line(c.x, c.z - hz, c.x, c.z + hz);
        for (int k = 0; k < 18; ++k) { const Vec3 o = c + kUp * .07f, a = heading(TWO_PI * (float)k / 18), b = heading(TWO_PI * (float)(k + 1) / 18); facing(p.of(NySkin::Plaster), kUp, o + a * 1.76f, o + b * 1.76f, o + b * 1.84f, o + a * 1.84f, kWhite); }
        ++n;
    }
    for (int i = 0; i < 7; ++i) {
        const Vec3 q(2196.0f + 13.0f * (float)i, 0, 276.0f + (i % 2 ? 0 : 27.0f));
        if (i % 2 == 0 && city.decks().ceiling(q.x, q.z, -2.0f) > 50) { out.trees.push_back({ q, pick(rng, 8, 11), 3.0f, i * 77 }); }
    }
    for (int i = 0; i < 5; ++i) bench(out, p, Vec3(2202.0f + 12.0f * (float)i, 0, 277.5f), 0, kPlank, kIron);
    out.parts.push_back(std::move(p));
}
}

void streets(const NewYork& city, const RoadNet& net, NyDetail& out) {
    mall(city, out);
    setts(net, out);
    wires(city, out);
    square(city, out);
    courts(city, out);
}
}
} // namespace pm
