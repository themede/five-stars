// QueensRepairRides.cpp - what moves in the working quarters: a car on a lift, a crane
// over the scrap, a wash that goes over a car and back, a film crane and a searchlight,
// a weathervane, two bells and a temple's flag.
//
// Every place is a function of the time alone.
#include "QueensRepairKit.h"

namespace pm { namespace queenspart {
using namespace works;
namespace {
// 0 to 1 and back in `period`, resting at each end for `rest` of the half period.
float there(double t, float period, float rest) {
    float u = (float)(std::fmod(t, (double)period) / period) * 2.0f;
    const bool back = u > 1;
    if (back) u -= 1;
    u = clampf((u - rest) / (1 - rest), 0.0f, 1.0f);
    u = u * u * u * (10 - 15 * u + 6 * u * u);
    return back ? 1 - u : u;
}
float wave(double t, float period, float phase = 0) {
    return (float)std::sin(std::fmod(t, (double)period) / period * 2.0 * (double)PI + (double)phase); }
Mat4 stretched(const Vec3& p, float yaw, float tall) { Mat4 m = pose(p, yaw); for (int i = 0; i < 3; ++i) m.m[1][i] *= tall; return m; }

struct Works_ : Ride {
    size_t first = 0;
    Spot lift = liftSpot(), crane = craneSpot(), wash = washSpot(), film = filmCrane(), beam_ = searchlight();
    Vec3 bell = churchBell(), vane = churchVane(), gong = templeBell(), flag = templeFlag();
    enum { Lift, CraneTop, Cable, Grab, Gantry, Upright, Across, Boom, Head, Lamp, Vane, Bell, Gong, Flag };

    void models(std::vector<NyModel>& all) override {
        first = all.size();
        NyDetail none;
        auto make = [&](float range) { all.emplace_back(); all.back().part.range = range; return Pen(all.back().part, none, Frame{ Vec3() }); };
        const Vec3 brass(.50f, .34f, .10f);
        {   // The arms of the lift and the car on them.
            Pen p = make(90);
            nystreet::Kit k(all.back().part, none, nystreet::Frame::turned(Vec3(0, .10f, 0), 0));
            nystreet::car(k, nystreet::Car::Estate, Vec3(.05f, .20f, .13f));
            for (float s : { -1.0f, 1.0f }) { p.slab(K::Metal, s * 1.46f - .10f, s * 1.46f + .10f, .02f, .42f, -.24f, .24f, ink::blue, fAll);
                for (float z : { -1.15f, 1.15f }) p.pipe(K::Metal, Vec3(s * 1.42f, .20f, 0), Vec3(s * .6f, .20f, z), .05f, ink::blue, 5); }
        }
        {   // The crane: a cab, a counterweight, a lattice boom that ends kCraneReach out.
            Pen p = make(420);
            p.slab(K::Enamel, -1.3f, 1.3f, 0, 1.9f, -2.6f, .8f, ink::yellow * .85f, fAll);
            p.slab(K::Ironwork, -1.2f, 1.2f, .1f, 1.5f, -3.6f, -2.6f, ink::iron, fAll);
            p.slab(K::Enamel, -1.35f, -.15f, .4f, 2.4f, .8f, 1.9f, ink::yellow * .85f, fAll);
            p.face(p.of(K::Metal), -1.3f, -.2f, .9f, 2.3f, 1.91f, kPane);
            for (float s : { -1.0f, 1.0f }) p.sheet(p.of(K::Metal), Vec3(s, 0, 0), Vec3(s > 0 ? -.14f : -1.36f, .9f, .9f),
                Vec3(s > 0 ? -.14f : -1.36f, .9f, 1.8f), Vec3(s > 0 ? -.14f : -1.36f, 2.3f, 1.8f), Vec3(s > 0 ? -.14f : -1.36f, 2.3f, .9f), kPane);
            const Vec3 a(.55f, 1.0f, .6f), tip(0, kCraneHigh - 3.4f, kCraneReach);
            auto on = [&](float t, float x, float y) { const Vec3 c = lerp(a, tip, t); const float w = .45f * (1 - .7f * t);
                return c + Vec3(x * w, y * w, 0); };
            for (int i = 0; i < 12; ++i) {
                const float t = (float)i / 12.0f, u = (float)(i + 1) / 12.0f;
                for (float x : { -1.0f, 1.0f }) {
                    for (float y : { -1.0f, 1.0f }) p.pipe(K::Enamel, on(t, x, y), on(u, x, y), .05f, ink::yellow * .85f, 4);
                    p.pipe(K::Enamel, on(t, x, i & 1 ? 1.0f : -1.0f), on(u, x, i & 1 ? -1.0f : 1.0f), .028f, ink::yellow * .85f, 3); }
                p.pipe(K::Enamel, on(t, -1, 1), on(u, 1, 1), .028f, ink::yellow * .85f, 3);
            }
            p.pipe(K::Ironwork, tip - Vec3(.2f, 0, 0), tip + Vec3(.2f, 0, 0), .35f, ink::iron, 10);
            for (float s : { -1.0f, 1.0f }) p.disc(p.of(K::Ironwork), tip + Vec3(s * .2f, 0, 0), Vec3(s, 0, 0), .35f, ink::iron, 10);
            p.pipe(K::Ironwork, Vec3(0, 1.9f, -2.2f), Vec3(0, 4.6f, -1.2f), .08f, ink::iron, 5);
            p.pipe(K::Ironwork, Vec3(0, 4.6f, -1.2f), tip, .02f, ink::iron, 3);
        }
        { Pen p = make(300); for (float x : { -.06f, .06f }) p.pipe(K::Ironwork, Vec3(x, 0, 0), Vec3(x, 1, 0), .02f, ink::iron, 3); }
        {   // Half a grab: three fingers. The other half is this one turned round.
            Pen p = make(300);
            p.slab(K::Metal, -.3f, .3f, .55f, 1.1f, 0, .3f, kRust, fAll);
            for (float x : { -.55f, 0.0f, .55f }) { p.pipe(K::Ironwork, Vec3(.4f * x, .75f, .15f), Vec3(x, .35f, 1.05f), .11f, ink::iron, 5);
                p.pipe(p.of(K::Ironwork), Vec3(x, .35f, 1.05f), Vec3(.8f * x, -.65f, .65f), .11f, .03f, ink::iron, 5); }
        }
        {   // The wash's frame, on rails.
            Pen p = make(70);
            for (float s : { -1.0f, 1.0f }) { p.slab(K::Brushed, s * 2.1f - .14f, s * 2.1f + .14f, .1f, 2.9f, -.5f, .5f, ink::steel);
                p.slab(K::Moulded, s * 2.1f - .15f, s * 2.1f + .15f, 1.2f, 1.6f, -.51f, .51f, ink::blue * 1.4f); }
            p.slab(K::Brushed, -2.24f, 2.24f, 2.7f, 2.98f, -.5f, .5f, ink::steel, fAll);
            p.face(p.glow(), -.4f, .4f, 2.76f, 2.92f, .51f, ink::neonGreen);
        }
        auto brush = [&](Pen p, float r, float l) { for (int i = 0; i < 12; ++i) { const float a = TWO_PI * (float)i / 12.0f, y = -.5f * l;
                const Vec3 d(std::cos(a) * r, 0, std::sin(a) * r), e(-std::sin(a) * .10f, 0, std::cos(a) * .10f);
                p.sheet(p.of(K::Plaster), e, Vec3(0, y, 0), d + e + Vec3(0, y, 0), d + e + Vec3(0, -y, 0), Vec3(0, -y, 0),
                    i % 3 == 0 ? Vec3(.62f, .10f, .10f) : i % 3 == 1 ? Vec3(.06f, .20f, .52f) : ink::yellow, true);
            } p.pipe(K::Brushed, Vec3(0, -.52f * l, 0), Vec3(0, .52f * l, 0), .09f, ink::steel, 7); };
        brush(make(70), .52f, 2.1f); brush(make(70), .46f, 3.0f);
        {   // The arm of the film crane: the camera's end is forward, weights behind.
            Pen p = make(160);
            for (float x : { -.12f, .12f }) for (float y : { -.12f, .12f }) p.pipe(K::Brushed, Vec3(x, y, -2.4f), Vec3(x, y, 7.0f), .03f, ink::steel,
                4);
            for (int i = 0; i < 12; ++i) for (float x : { -.12f, .12f }) p.pipe(K::Metal, Vec3(x, i & 1 ? .12f : -.12f, -2.4f + .78f * (float)i),
                Vec3(x, i & 1 ? -.12f : .12f, -1.62f + .78f * (float)i), .016f, ink::steel, 3);
            p.slab(K::Ironwork, -.3f, .3f, -.35f, .35f, -2.9f, -2.3f, ink::iron, fAll);
            p.slab(K::Enamel, -.2f, .2f, -.2f, .2f, -.2f, .2f, ink::red, fAll);
        }
        {   // Camera, its platform, whoever sits behind it left as a coat on the seat.
            Pen p = make(120);
            p.slab(K::Ironwork, -.5f, .5f, -.62f, -.55f, -.9f, .7f, ink::iron, fAll);
            p.pipe(K::Ironwork, Vec3(0, -.55f, .3f), Vec3(0, .1f, .3f), .06f, ink::iron, 6);
            p.slab(K::Enamel, -.14f, .14f, .1f, .48f, -.15f, .55f, ink::black * 2, fAll);
            p.pipe(K::Ironwork, Vec3(0, .3f, .55f), Vec3(0, .3f, .85f), .10f, ink::iron, 9);
            p.disc(p.of(K::Metal), Vec3(0, .3f, .85f), Vec3(0, 0, 1), .10f, kPane * 2, 9);
            for (float z : { -.02f, .32f }) { p.pipe(K::Enamel, Vec3(-.05f, .66f, z), Vec3(.05f, .66f, z), .18f, ink::black * 2, 10);
                for (float s : { -1.0f, 1.0f }) p.disc(p.of(K::Ironwork), Vec3(s * .05f, .66f, z), Vec3(s, 0, 0), .18f, ink::iron, 10); }
            p.slab(K::Moulded, -.22f, .22f, -.15f, -.05f, -.75f, -.35f, ink::green, fAll);
            p.slab(K::Moulded, -.22f, .22f, -.05f, .4f, -.80f, -.70f, ink::green * .8f, fAll);
            p.pipe(K::Ironwork, Vec3(0, -.55f, -.55f), Vec3(0, -.15f, -.55f), .05f, ink::iron, 5);
        }
        {   // A searchlight; its beam is a long thin cone of its own light.
            Pen p = make(300);
            p.pipe(p.of(K::Brushed), Vec3(0, 0, -.5f), Vec3(0, 0, .55f), .42f, .62f, ink::steel, 14);
            p.disc(p.of(K::Ironwork), Vec3(0, 0, -.5f), Vec3(0, 0, -1), .42f, ink::iron, 14);
            p.disc(p.glow(), Vec3(0, 0, .52f), Vec3(0, 0, 1), .58f, Vec3(.85f, .92f, 1), 14);
            for (int i = 0; i < 4; ++i) p.pipe(K::Metal, Vec3(-.6f, -.45f + .3f * (float)i, .56f), Vec3(.6f, -.45f + .3f * (float)i, .56f), .012f,
                ink::iron, 3);
            for (float s : { -1.0f, 1.0f }) p.pipe(K::Ironwork, Vec3(s * .52f, 0, 0), Vec3(s * .72f, 0, 0), .07f, ink::iron, 6);
        }
        {   // A cock on an arrow.
            Pen p = make(500); const Vec3 g(.62f, .43f, .10f);
            p.pipe(K::Metal, Vec3(0, 0, -.9f), Vec3(0, 0, 1.0f), .035f, g, 5);
            for (float s : { 1.0f, -1.0f }) {
                nymesh::tri(p.of(K::Metal), Vec3(s, 0, 0), Vec3(s * .01f, -.18f, .95f), Vec3(s * .01f, .18f, .95f), Vec3(s * .01f, 0, 1.35f), g);
                for (float v : { -.2f, .2f }) nymesh::tri(p.of(K::Metal), Vec3(s, 0, 0), Vec3(s * .01f, v, -1.2f), Vec3(s * .01f, 0, -.8f),
                    Vec3(s * .01f, 0, -1.0f), g);
                nymesh::tri(p.of(K::Metal), Vec3(s, 0, 0), Vec3(s * .02f, .35f, -.05f), Vec3(s * .02f, .50f, -.25f), Vec3(s * .02f, 1.05f, -.75f),
                    g); }
            p.ball(K::Metal, 0, .38f, .05f, .10f, .22f, .34f, g, 5, 8); p.ball(K::Metal, 0, .74f, .32f, .07f, .12f, .10f, g, 4, 7);
            p.pipe(p.of(K::Metal), Vec3(0, .74f, .40f), Vec3(0, .72f, .55f), .04f, .005f, g, 4);
            p.pipe(K::Metal, Vec3(0, 0, 0), Vec3(0, .2f, 0), .03f, g, 5);
        }
        for (float big : { 1.0f, .52f }) {                        // hung from its origin
            Pen p = make(big > .9f ? 220.0f : 90.0f);
            const float r = .95f * big;
            std::vector<nymesh::Ring> ring{ { r, -1.75f * big }, { .93f * r, -1.6f * big }, { .66f * r, -1.1f * big }, { .55f * r, -.6f * big }, {
                    .40f * r, -.38f * big }, { 0, -.30f * big } };
            p.turnedOn(K::Metal, 0, 0, 0, ring, brass, 14); std::reverse(ring.begin(), ring.end()); for (auto& q : ring) q.r *= .93f;
            p.turnedOn(K::Metal, 0, -.03f * big, 0, ring, brass * .45f, 14);
            p.slab(K::Varnished, -.5f * big, .5f * big, -.35f * big, -.0f, -.10f * big, .10f * big, ink::walnut, fAll);
            p.ball(K::Ironwork, 0, -1.68f * big, 0, .13f * big, .16f * big, .13f * big, ink::iron, 4, 7);
            p.pipe(K::Ironwork, Vec3(0, -1.6f * big, 0), Vec3(0, -.4f * big, 0), .03f * big, ink::iron, 4);
            if (big < .9f) p.pipe(K::Moulded, Vec3(0, -1.75f * big, 0), Vec3(0, -3.2f * big, 0), .02f, ink::red, 4);
        }
        { Pen p = make(260);
            p.sheet(p.of(K::Plaster), Vec3(1, 0, 0), Vec3(0, 0, 0), Vec3(0, 0, .56f), Vec3(0, .9f, .56f), Vec3(0, .9f, 0), Vec3(.72f, .30f, .04f),
                true); }
    }

    void pose(std::vector<NyModel>& all, double t, float hour) override {
        for (size_t i = first; i <= first + Flag; ++i) all[i].at.clear();
        auto put = [&](int m, const Mat4& a) { all[first + (size_t)m].at.push_back(a); };
        const bool work = hour > 7.5f && hour < 19.0f;            // who works here sleeps somewhere else
        put(Lift, nykit::pose(lift.at + Vec3(0, work ? 1.72f * there(t, 64, .45f) : 0, 0), lift.yaw));
        // Down into the heap, up, over to the lorry, down, open, back.
        const double cycle = 48; const float u = work ? (float)std::fmod(t, cycle) : 0.0f;
        auto ease = [](float x) { x = clampf(x, 0.0f, 1.0f); return x * x * x * (10 - 15 * x + 6 * x * x); };
        const float swing = ease((u - 12) / 12) - ease((u - 36) / 12), yaw = lerpf(kCraneHeap, kCraneLorry, swing);
        const float dip = ease(u / 5) - ease((u - 7) / 5) + .82f * (ease((u - 24) / 5) - ease((u - 31) / 5)),
            open = u < 29 ? 1 - ease((u - 5) / 2) : ease((u - 29) / 1.5f);
        const Vec3 foot = crane.at + Vec3(0, 3.5f, 0), tip = foot + heading(yaw) * kCraneReach + Vec3(0, kCraneHigh - 3.4f, 0);
        const float drop = work ? 2.6f + 2.9f * dip : 1.6f;
        put(CraneTop, nykit::pose(foot, yaw));
        put(Cable, stretched(tip - Vec3(0, drop, 0), yaw, drop));
        const float jaw = .75f * clampf(open, 0.0f, 1.0f);
        for (float s : { 0.0f, PI }) put(Grab, nykit::pose(tip - Vec3(0, drop + 1.1f, 0), yaw + s, jaw));
        // The wash: one pass over the car and one back; the top brush climbs over the cabin.
        const float g = there(t, 40, .1f), z = lerpf(-9.2f, -16.8f, g), off = z + 13.0f;
        const Vec3 out = heading(wash.yaw), right = cross(kUp, out), mid = wash.at + out * z;
        const float spin = (float)std::fmod(t * 5.2, 2.0 * (double)PI);
        put(Gantry, nykit::pose(mid, wash.yaw));
        for (float s : { -1.0f, 1.0f }) put(Upright, nykit::pose(mid + right * (s * 1.46f) + kUp * 1.3f, s * spin));
        const float roof = 1.24f + .52f / (1 + std::pow(off * .55f, 4.0f)), over = std::fabs(off) > 2.0f ? std::max(.95f, roof) : roof;
        Mat4 a; const Vec3 top = mid + kUp * (over + .48f), x = kUp * std::cos(spin) + out * std::sin(spin), zz = cross(x, right);
        for (int i = 0; i < 3; ++i) { a.m[0][i] = (&x.x)[i]; a.m[1][i] = (&right.x)[i]; a.m[2][i] = (&zz.x)[i]; a.m[3][i] = (&top.x)[i]; }
        put(Across, a);
        // The film crane rises over the false street and looks down on it; the camera stays level.
        const float lift_ = .10f + .52f * there(t + 11, 70, .25f), turn_ = film.yaw + .55f * wave(t, 70);
        const Vec3 arm = heading(turn_) * std::cos(lift_) + kUp * std::sin(lift_);
        put(Boom, nykit::pose(film.at, turn_, lift_));
        put(Head, nykit::pose(film.at + arm * 7.2f, turn_ + .3f * wave(t, 23), 0));
        put(Lamp, nykit::pose(beam_.at, beam_.yaw + .7f * wave(t, 26), .95f + .18f * wave(t, 17, 1)));
        put(Vane, nykit::pose(vane, 4.1f + .5f * wave(t, 31) + .22f * wave(t, 7.3f)));
        // The church's bell rings at the hour of every service, the temple's whenever somebody comes.
        const float ring = hour > 8 && hour < 21 ? std::pow(.5f + .5f * wave(t, 120), 2.0f) : 0.0f,
            touch = (float)std::exp(-std::fmod(t, 47.0) * .16) * clampf((float)std::fmod(t, 47.0) * .8f, 0.0f, 1.0f) *
            clampf((47.0f - (float)std::fmod(t, 47.0)) * .5f, 0.0f, 1.0f);
        put(Bell, nykit::pose(bell, HALF_PI, .75f * ring * wave(t, 2.6f)));
        put(Gong, nykit::pose(gong, HALF_PI, .30f * touch * wave(t, 1.9f)));
        // The flag: five widths of cloth, each following the one before it.
        Vec3 at = flag;
        const float wind = 2.2f + .35f * wave(t, 37);
        for (int i = 0; i < 5; ++i) { const float w = wind + .15f * (float)(i + 1) * wave(t, 1.7f, -.95f * (float)i);
            put(Flag, nykit::pose(at, w)); at += heading(w) * .555f - kUp * .015f; }
    }
};
} // namespace

std::unique_ptr<Ride> workRides() { return std::make_unique<Works_>(); }
}} // namespace pm::queenspart
