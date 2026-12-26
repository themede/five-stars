// QueensMarketRide.cpp - what does not hold still in the market: lanterns in the draught of
// the bridge, meat on its spit, steam, a dragon, a cat's paw, a wheel, two signs that turn.
//
// Everything is a sum of sines of the time. Steam does not vanish and start again (a thing
// that jumps is a thing that flickers): each puff goes up growing and thinning, and comes
// back down too small to be seen.
#include "QueensMarketKit.h"

namespace pm { namespace queenspart { namespace {
using namespace lanterns;

struct Market : Ride {
    size_t m_string = 0, m_spit = 0, m_puff = 0, m_mast = 0, m_star = 0, m_wheel = 0, m_paw = 0, m_head = 0, m_body = 0, m_vane = 0;
    std::vector<Vec3> m_spits, m_pots, m_vanes;

    template <class F> size_t add(std::vector<NyModel>& all, float range, F&& make) {
        NyModel k;
        NyDetail none;                                   // a model has no lamps and no solids
        Pen p(k.part, none, nyshop::Frame::facing(Vec3(), Vec3(0, 0, 1)));
        make(p, k.part);
        k.part.range = range;
        all.push_back(std::move(k));
        return all.size() - 1;
    }

    void models(std::vector<NyModel>& all) override {
        for (int r = 0; r < 6; ++r) for (int i = 0; i < kStalls; ++i) {
            const Ware w = wareOf(r, i);
            const Vec3 fire(stallX(i) + kRows[r].look * kFireX, kCounter, frontZ(r) + kRows[r].look * kFireZ);
            if (w == Ware::Spit) m_spits.push_back(fire + kUp * .10f);
            else if (w == Ware::Dumplings || w == Ware::Momo) m_pots.push_back(fire + kUp * .72f);
            else if (w == Ware::Noodles || w == Ware::Skewers) m_pots.push_back(fire + kUp * .36f);
            else if (w == Ware::Toys) m_vanes.push_back(Vec3(stallX(i) + 1.55f, 2.75f, frontZ(r) + kRows[r].look * .62f));
        }
        // Nine lanterns on a wire, from one column of the bridge to the next.
        m_string = add(all, 130, [](Pen& p, NyPart& q) {
            const Vec3 a(-.5f * kBentStep, 0, 0), b(.5f * kBentStep, 0, 0);
            cable(q.of(S::Enamel), a, b, .8f, 12, ink::black);
            for (int i = 0; i < 9; ++i) { const Vec3 c = sagging(a, b, .8f, ((float)i + .5f) / 9);
                lantern(p, c.x, c.y - .02f, 0, i & 1 ? .21f : .28f, i % 3 == 0 ? Vec3(1.0f, .62f, .14f) : i % 3 == 1 ? kLampRed : Vec3(.95f, .40f,
                .55f)); }
        });
        m_spit = add(all, 45, [](Pen& p, NyPart&) {
            p.pipe(S::Chrome, Vec3(0, 0, 0), Vec3(0, .86f, 0), .015f, ink::chrome, 5);
            for (int i = 0; i < 9; ++i) { const float r = .10f + .012f * (float)i, a = 2.4f * (float)i; p.turnedOn(S::Plaster, .018f * std::sin(a),
                .06f + .075f * (float)i, .018f * std::cos(a), { { .85f * r, 0 }, { r, .03f }, { .9f * r, .075f }, { 0, .076f } },
                (i & 1 ? Vec3(.36f, .14f, .05f) : Vec3(.48f, .22f, .07f)), 7); }
            p.ball(S::Moulded, 0, .78f, 0, .06f, .05f, .06f, kLoud[1], 3, 6);
        });
        m_puff = add(all, 42, [](Pen& p, NyPart&) {
            for (int i = 0; i < 3; ++i) p.ball(S::Plaster, .11f * std::sin(2.1f * (float)i), .06f * (float)i, .11f * std::cos(2.1f * (float)i), .16f,
                .13f, .15f, Vec3(.70f, .70f, .69f), 3, 5);
        });
        m_mast = add(all, 0, [](Pen& p, NyPart&) {        // LANTERN MARKET, four ways, a pagoda's hat
            for (int k = 0; k < 4; ++k) {
                Pen q = p.in(0, 0, 0, k);
                q.slab(S::Metal, -1.0f, 1.0f, -1.1f, 1.1f, .92f, 1.0f, Vec3(.46f, .045f, .035f), OnWall | nyshop::Under);
                line(q, q.glow(), k & 1 ? "NIGHT" : "LANTERN", 0, .42f, 1.012f, .50f, 1.75f, Vec3(1.0f, .66f, .12f));
                line(q, q.glow(), "MARKET", 0, -.34f, 1.012f, .44f, 1.75f, Vec3(1.0f, .66f, .12f));
                for (float y : { -.98f, .98f }) for (int i = 0; i < 7; ++i) nymesh::ball(q.glow(), q.f.at(-.9f + .3f * (float)i, y, 1.02f),
                    Vec3(.045f, .045f, .045f), i & 1 ? ink::warm : kNeon[3], 2, 4);
            }
            hip(p.of(S::Metal), Vec3(0, 1.1f, 0), 1.0f, 1.0f, .85f, .45f, Vec3(.05f, .20f, .15f));
        });
        m_star = add(all, 0, [](Pen& p, NyPart&) {        // over the diner: a star with EAT on both its faces
            for (int s : { 0, 2 }) {
                Pen q = p.in(0, 0, 0, s);
                for (int i = 0; i < 16; ++i) { const float a = PI * (float)i / 8, b = PI * (float)(i + 1) / 8, ra = i & 1 ? .95f : 1.65f,
                    rb = i & 1 ? 1.65f : .95f; nymesh::tri(q.of(S::Metal), q.f.z, q.f.at(0, 0, .11f), q.f.at(ra * std::sin(a), ra * std::cos(a),
                    .10f), q.f.at(rb * std::sin(b), rb * std::cos(b), .10f), i / 2 % 2 ? Vec3(.05f, .20f, .36f) : Vec3(.60f, .07f, .05f)); }
                neon(q, "EAT", 0, 0, .13f, .72f, 1.7f, kNeon[4]);
                for (int i = 0; i < 8; ++i) nymesh::ball(q.glow(), q.f.at(1.52f * std::sin(PI * (float)i / 4), 1.52f * std::cos(PI * (float)i / 4),
                    .13f), Vec3(.07f, .07f, .05f), i & 1 ? ink::warm : kNeon[1], 3, 5);
            }
        });
        m_wheel = add(all, 170, [](Pen& p, NyPart& q) {   // sixteen spokes of bulbs, eight little gondolas of paper
            const float R = 4.5f;
            for (float z : { -.55f, .55f }) for (int i = 0; i < 16; ++i) {
                const float a = PI * (float)i / 8, b = PI * (float)(i + 1) / 8;
                const Vec3 u(R * std::sin(a), R * std::cos(a), z), v(R * std::sin(b), R * std::cos(b), z);
                beam(q.of(S::Enamel), u, v, .05f, ink::white);
                if (i % 2 == 0) beam(q.of(S::Metal), Vec3(0, 0, z), u, .04f, kLoud[1]);
                for (int k = 1; k < 6; ++k) if (i % 2 == 0) nymesh::ball(p.glow(), u * ((float)k / 6) + Vec3(0, 0, z * (1.12f - (float)k / 6)),
                    Vec3(.065f, .065f, .05f), kNeon[(k + i / 2) % 5], 2, 4);
                nymesh::ball(p.glow(), u + Vec3(0, 0, .1f * z), Vec3(.09f, .09f, .07f), i & 1 ? kNeon[3] : kNeon[4], 3, 5);
            }
            for (int i = 0; i < 8; ++i) { const float a = PI * (float)i / 4 + PI / 8; const Vec3 c(R * std::sin(a), R * std::cos(a), 0);
                beam(q.of(S::Brushed), c - Vec3(0, 0, .55f), c + Vec3(0, 0, .55f), .035f, ink::steel);
                nymesh::ball(q.of(S::Moulded), c, Vec3(.34f, .34f, .42f), kLoud[(i * 5) % 9], 5, 8); }
            p.pipe(p.of(S::Metal), Vec3(0, 0, -.7f), Vec3(0, 0, .7f), .34f, .34f, kLoud[0], 12);
            for (float s : { -1.0f, 1.0f }) p.disc(p.of(S::Metal), Vec3(0, 0, .7f * s), Vec3(0, 0, s), .34f, kGoldPaint, 12);
        });
        m_paw = add(all, 60, [](Pen& p, NyPart&) {        // the arm of the great cat, from its shoulder up
            const float h = kCatHigh;
            p.pipe(p.of(S::Moulded), Vec3(0, 0, 0), Vec3(.07f * h, .46f * h, .04f * h), .075f * h, .085f * h, ink::cream, 9);
            p.ball(S::Moulded, .075f * h, .50f * h, .05f * h, .095f * h, .09f * h, .085f * h, ink::cream, 6, 9);
        });
        m_head = add(all, 90, [](Pen& p, NyPart&) {       // paper and gilt: looks along +z
            p.ball(S::Moulded, 0, 0, .10f, .42f, .36f, .50f, kLoud[0], 6, 10);
            p.slab(S::Moulded, -.30f, .30f, -.10f, .06f, .40f, .95f, kLoud[1], Whole); p.slab(S::Moulded, -.27f, .27f, -.32f, -.22f, .35f, .85f,
                kLoud[1], Whole);
            for (int i = 0; i < 6; ++i) p.slab(S::Moulded, -.25f + .09f * (float)i, -.21f + .09f * (float)i, -.17f, -.10f, .86f, .94f, ink::white,
                Whole);
            for (float s : { -1.0f, 1.0f }) { p.ball(S::Moulded, s * .20f, .26f, .42f, .13f, .14f, .12f, ink::white, 4, 7);
                p.ball(S::Moulded, s * .21f, .27f, .53f, .055f, .065f, .04f, ink::black, 3, 6); p.pipe(p.of(S::Moulded), Vec3(s * .18f, .30f, 0),
                Vec3(s * .42f, .85f, -.35f), .06f, .015f, kGoldPaint, 5); p.pipe(p.of(S::Plaster), Vec3(s * .28f, .0f, .85f),
                Vec3(s * .75f, .15f, .55f), .025f, .008f, kLoud[1], 4); }
        });
        m_body = add(all, 90, [](Pen& p, NyPart&) {       // one hoop of its length, a fin, a fringe
            p.pipe(p.of(S::Moulded), Vec3(0, 0, -.46f), Vec3(0, 0, .46f), .30f, .33f, kLoud[0], 8);
            p.pipe(p.of(S::Metal), Vec3(0, 0, .30f), Vec3(0, 0, .44f), .345f, .345f, kGoldPaint, 8);
            for (float s : { -1.0f, 1.0f }) nymesh::tri(p.of(S::Plaster), Vec3(s, 0, 0), Vec3(s * .01f, .30f, -.40f), Vec3(s * .01f, .30f, .30f),
                Vec3(s * .01f, .62f, -.30f), kLoud[1]);
            nymesh::ball(p.glow(), Vec3(0, 0, 0), Vec3(.345f, .345f, .12f), Vec3(1.0f, .50f, .12f), 4, 8);
        });
        m_vane = add(all, 55, [](Pen& p, NyPart&) {       // a windmill on a stick, paper
            for (int i = 0; i < 6; ++i) { const float a = PI * (float)i / 3; for (float s : { -1.0f, 1.0f }) nymesh::tri(p.of(S::Plaster),
                Vec3(0, 0, s), Vec3(0, 0, .01f * s), Vec3(.27f * std::sin(a), .27f * std::cos(a), .01f * s), Vec3(.20f * std::sin(a + .6f),
                .20f * std::cos(a + .6f), .01f * s + .03f), kLoud[(i * 5) % 9]); }
        });
    }

    void pose(std::vector<NyModel>& all, double seconds, float) override {
        for (size_t i : { m_string, m_spit, m_puff, m_mast, m_star, m_wheel, m_paw, m_head, m_body, m_vane }) all[i].at.clear();
        // A turn, taken modulo itself in doubles: after a day the float is as fine as at noon.
        auto turned = [&](double period, float phase) { return (float)(std::fmod(seconds / period, 1.0) * 2.0 * 3.14159265358979) + phase; };
        for (int i = 0; i < 5; ++i) for (int s = 0; s < 2; ++s) {
            const float a = (float)i * 1.7f + (float)s * .9f, sway = .13f * std::sin(turned(4.3, a)) + .06f * std::sin(turned(2.7, 2 * a));
            all[m_string].at.push_back(pose_(Vec3(kBent0 + kBentStep * ((float)i + .5f), 6.0f, s ? 1244.4f : 1235.6f), 0, sway));
        }
        for (size_t i = 0; i < m_spits.size(); ++i) all[m_spit].at.push_back(nykit::pose(m_spits[i], turned(6.0, (float)i)));
        for (size_t i = 0; i < m_pots.size(); ++i) for (int k = 0; k < 3; ++k) {
            const float t = turned(5.0 + .3 * (double)(i % 5), TWO_PI * (float)k / 3 + 1.3f * (float)i), up = .5f - .5f * std::cos(t),
                s = std::sin(t);
            const float size = s > 0 ? .05f + 1.05f * s * s * (1.0f - .35f * up) : .05f;
            all[m_puff].at.push_back(nykit::pose(m_pots[i] + Vec3(.14f * std::sin(t + (float)k), 1.05f * up, .10f * std::cos(1.0f * t)), t, 0, 0,
                size));
        }
        all[m_mast].at.push_back(nykit::pose(kPylon + kUp * kPylonHigh, turned(14.0, 0)));
        all[m_star].at.push_back(nykit::pose(kDinerSign, turned(9.0, 0)));
        all[m_wheel].at.push_back(nykit::pose(kLightWheel, 0, 0, turned(22.0, 0)));
        // The paw swings from the shoulder: up, toward whoever comes, and up again.
        const nyshop::Frame cat = nyshop::Frame::facing(kBigCat + kUp * .62f, Vec3(1, 0, 0));
        all[m_paw].at.push_back(nykit::pose(cat.at(.27f * kCatHigh, .42f * kCatHigh, .10f * kCatHigh), HALF_PI,
            -.28f + .30f * std::sin(turned(2.4, 0))));
        // The dragon goes nowhere: its back runs in a wave over the tables, its head looks about.
        const int links = 17;
        auto spine = [&](float s) { return Vec3(2071.0f + .86f * s, 5.05f + .42f * std::sin(turned(5.5, .52f * s)),
            1240.0f + .65f * std::sin(turned(7.3, .40f * s))); };
        for (int i = 0; i < links; ++i) {
            const Vec3 a = spine((float)i), d = normalizeSafe(spine((float)i + .5f) - spine((float)i - .5f), Vec3(1, 0, 0));
            all[m_body].at.push_back(nykit::pose(a, std::atan2(d.x, d.z), std::asin(clampf(d.y, -1, 1)), 0, .62f + .38f * std::min(1.0f,
                (float)i / 7)));
        }
        const Vec3 e = spine((float)links), d = normalizeSafe(spine((float)links + .4f) - spine((float)links - .6f), Vec3(1, 0, 0));
        all[m_head].at.push_back(nykit::pose(e + d * .1f, std::atan2(d.x, d.z) + .25f * std::sin(turned(4.1, 0)), std::asin(clampf(d.y, -1, 1))));
        for (size_t i = 0; i < m_vanes.size(); ++i) all[m_vane].at.push_back(nykit::pose(m_vanes[i], 0, 0, turned(2.2 + .4 * (double)(i % 3),
            (float)i)));
    }
    // A wire along x, swung about itself by `a`.
    static Mat4 pose_(const Vec3& p, float, float a) {
        Mat4 m;
        const Vec3 row[4] = { Vec3(1, 0, 0), Vec3(0, std::cos(a), std::sin(a)), Vec3(0, -std::sin(a), std::cos(a)), p };
        for (int i = 0; i < 4; ++i) { m.m[i][0] = row[i].x; m.m[i][1] = row[i].y; m.m[i][2] = row[i].z; }
        return m;
    }
};
} // namespace

std::unique_ptr<Ride> marketRide() { return std::make_unique<Market>(); }
} } // namespace pm::queenspart
