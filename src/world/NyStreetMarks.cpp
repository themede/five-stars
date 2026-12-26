// NyStreetMarks.cpp - paint, covers and names.
//
// RoadNet already draws the centre line, the lane dashes, the crossings, the stop
// lines and a working light at the end of every approach, so none of that is here.
// What it does not say is which lane goes where, which one is for buses, what the
// streets are called: that is.
#include "NyStreetKit.h"
#include "LandHeight.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>

namespace pm {
namespace nystreet {
namespace {

// The road is at 0.020 and its own paint at 0.034 and 0.039. A pavement is at 0.012.
constexpr float kOnRoad = .031f, kOver = .044f;

Vec3 painted(const Vec3& c) { return c + Vec3(200, 200, 200); }

// A lane as something to paint on: x to the right of travel, z along it, from the
// stop line back.
struct Lane {
    Vec3 end, dir;                    // middle of the lane at the stop line
    float len, wide;
    Frame at(float back, float side = 0.0f) const { const Vec3 r = cross(Vec3(0, 1, 0), dir); return { end - dir * back + r * side, r, dir }; }
};

void bar(Kit& k, float x0, float z0, float x1, float z1, float half, float y, const Vec3& c) {
    const Vec3 a(x0, y, z0), b(x1, y, z1), d = normalize(b - a), e = Vec3(d.z, 0, -d.x) * half;
    k.sheet(k.paint(), Vec3(0, 1, 0), a - e, a + e, b + e, b - e, painted(c));
}
void head(Kit& k, float x, float z, float dx, float dz, float y, const Vec3& c) {
    const Vec3 d(dx, 0, dz), e(dz, 0, -dx), t(x, y, z);
    k.tri(k.paint(), Vec3(0, 1, 0), t + d * .95f, t - e * .42f, t + e * .42f, painted(c));
}
// Turns a driver may make from this lane, as one arrow with up to three heads.
void arrow(Kit& k, bool left, bool ahead, bool right, float y) {
    const Vec3 c = ink::white;
    bar(k, 0, -1.6f, 0, ahead ? 1.1f : .55f, .075f, y, c);
    if (ahead) head(k, 0, 1.1f, 0, 1, y, c);
    for (float s : { -1.0f, 1.0f }) {
        if (!(s < 0 ? left : right)) continue;
        bar(k, s * .075f, -.35f, s * .52f, .15f, .075f, y, c);
        head(k, s * .47f, .15f, s * .80f, .60f, y, c);
    }
}
void word(Kit& k, const char* s, float x, float z, float high, float squeeze, float y, const Vec3& c) {
    // Letters on a road are drawn out along it, so they look right from a seat.
    Kit w = k;
    w.f.z = k.f.z * squeeze;
    w.text(k.paint(), s, Vec3(x, y, z / squeeze), Vec3(1, 0, 0), Vec3(0, 0, 1), high, painted(c), .16f);
}
void cyclist(Kit& k, float y) {
    const Vec3 c = ink::white;
    for (float z : { -.42f, .42f })
        for (int i = 0; i < 8; ++i) {
            const float a = TWO_PI * (float)i / 8.0f, b = TWO_PI * (float)(i + 1) / 8.0f;
            bar(k, .26f * std::cos(a) - .05f, z + .26f * std::sin(a), .26f * std::cos(b) - .05f, z + .26f * std::sin(b), .028f, y, c);
        }
    bar(k, -.05f, -.42f, .22f, -.12f, .025f, y, c); bar(k, .22f, -.12f, .20f, .30f, .025f, y, c);
    bar(k, -.05f, .42f, .32f, .28f, .025f, y, c);   bar(k, -.05f, -.02f, .22f, -.12f, .025f, y, c);
}
// Two chevrons above it say which way.
void chevrons(Kit& k, float z, float y) {
    for (int i = 0; i < 2; ++i)
        for (float s : { -1.0f, 1.0f }) bar(k, s * .36f, z + .38f * (float)i, 0, z + .30f + .38f * (float)i, .05f, y, ink::white);
}

void cover(Kit& k, uint32_t& rng) {
    SimpleMeshData& m = k[S::Metal];
    const int kind = dice(rng, 4);
    if (kind == 3) {                                      // a valve box, square
        k.flat(m, -.22f, -.16f, .22f, .16f, kOnRoad, Vec3(.06f, .06f, .065f));
        k.flat(m, -.18f, -.12f, .18f, .12f, kOver, Vec3(.13f, .13f, .13f));
        return;
    }
    const float r = kind ? .40f : .48f;
    k.disc(m, Vec3(0, kOnRoad, 0), Vec3(0, 1, 0), r, Vec3(.05f, .05f, .055f), 10);
    k.disc(m, Vec3(0, kOver, 0), Vec3(0, 1, 0), r * .84f, Vec3(.15f, .15f, .15f), 10);
    for (int i = -1; i <= 1; ++i) {
        const float q = r * .62f * (i ? .75f : 1.0f);
        k.flat(m, -q, .22f * r * 2.0f * (float)i - .02f, q, .22f * r * 2.0f * (float)i + .02f, kOver + .010f, Vec3(.05f, .05f, .055f));
    }
}
void plate(Kit& k, uint32_t& rng) {
    // Steel over a trench, with the cold tar they feather its edges with.
    const float w = pick(rng, .75f, 1.05f), l = pick(rng, 1.1f, 1.6f);
    k.flat(k[S::Asphalt], -w - .22f, -l - .22f, w + .22f, l + .22f, kOnRoad, Vec3(.16f, .16f, .17f));
    k.flat(k[S::Metal], -w, -l, w, l, kOver, Vec3(.17f, .13f, .11f));
}

struct Turns { bool left = false, ahead = false, right = false; };
Turns turnsAt(const RoadNet& net, const LaneRef& r) {
    Turns t;
    const int n = net.nodeAhead(r);
    const RoadNode& N = net.node(n);
    for (int i = 0; i < N.legs; ++i) {
        if (N.leg[i] == r.link) continue;
        const RoadLink& L = net.link(N.leg[i]);
        const int dir = L.a == n ? 0 : 1;
        if (L.lanes[dir] <= 0) continue;                    // it only comes in
        const LaneRef out{ N.leg[i], dir, 0 };
        const Vec3 to = net.laneDirAt(out, 0.0f), d = net.laneDir(r);
        const float side = dot(to, cross(Vec3(0, 1, 0), d));
        if (dot(to, d) > .7f) t.ahead = true;
        else (side < 0 ? t.left : t.right) = true;
    }
    return t;
}

// The name of a road as its blade has it: "MADISON AV", "E 34 ST".
void bladeName(const char* full, bool west, char* out, size_t n) {
    char tidy[48];
    std::snprintf(tidy, sizeof tidy, "%s", full);
    if (tidy[0] >= '0' && tidy[0] <= '9') {
        std::snprintf(out, n, "%c %d ST", west ? 'W' : 'E', std::atoi(tidy));
        return;
    }
    for (char* p = tidy; *p; ++p) {
        if (*p >= 'a' && *p <= 'z') *p = (char)(*p - 32);
        if (*p == ' ' && p[1] == 'A' && p[2] == 'v') { std::snprintf(p, 4, " AV"); break; }
    }
    std::snprintf(out, n, "%s", tidy);
}

void blade(Kit& k, const char* name, float y, float yaw) {
    Kit b = k.in(0, y, 0, yaw);
    const Vec3 green(.015f, .16f, .085f);
    const float high = .125f, w = .5f * b.text(b[S::Plaster], name, Vec3(), Vec3(1, 0, 0), Vec3(0, 1, 0), high, green, .17f, true) + .09f;
    b.box(b[S::Metal], w + .05f, 0, 0, w, .115f, .010f, green, Whole);
    b.sign(name, w + .05f, 0, .016f, high, ink::white);
    b.sign(name, w + .05f, 0, -.016f, high, ink::white, true);
}

} // namespace

void buildMarks(const NewYork& city, const RoadNet& net, Plan& plan, Sheets& sheets, NyDetail& out) {
    uint32_t rng = 0x3A9C51u;
    auto open = [&](const Vec3& p) { return city.decks().ceiling(p.x, p.z, -5.0f) > 4.5f; };
    // Books a piece of road for something flat, so nothing is painted over a cover.
    auto book = [&](const Frame& f, float x0, float z0, float x1, float z1) {
        const Rect r = Rect::of(f.at(x0, 0, z0), f.at(x1, 0, z1));
        for (float x : { x0, x1 }) for (float z : { z0, z1 }) if (!open(f.at(x, 0, z))) return false;
        if (!plan.clear(r, 0, 1, Plan::Flat, .05f)) return false;
        plan.add(r, 0, .05f, Plan::Flat);
        return true;
    };
    auto kit = [&](const Frame& f) { return Kit(sheets.road.at(f.o), out, f); };

    for (int li = 0; li < net.linkCount(); ++li) {
        const RoadLink& L = net.link(li);
        if (L.fast()) continue;
        const Vec3 mid = (net.node(L.a).pos + net.node(L.b).pos) * .5f;
        const bool northSouth = std::fabs(L.dir.z) > .5f, oneWay = !L.lanes[0] || !L.lanes[1];
        int road = 0;
        if (northSouth) { for (int i = 0; i < ny::kAvenues; ++i) if (std::fabs(mid.x - ny::kAvenueX[i]) < 20) road = i; }
        else road = (int)std::lround((mid.z + 960.0f) / 80.0f);
        const bool buses = L.cls == RoadClass::Avenue && (road == 2 || road == 3);
        const bool cycles = !northSouth && L.lanes[0] == 1 && L.lanes[1] == 1 && road % 5 == 2;

        for (int dir = 0; dir < 2; ++dir)
            for (int i = 0; i < L.lanes[dir]; ++i) {
                const LaneRef r{ li, dir, i };
                const float len = net.laneLength(r);
                if (len < 22.0f) continue;
                const Lane lane{ Land::plan(net.lanePoint(r, len)), net.laneDir(r), len, L.laneWidth };
                const bool kerb = i == L.lanes[dir] - 1;
                const Turns t = turnsAt(net, r);
                const bool choice = L.lanes[dir] > 1 && net.node(net.nodeAhead(r)).legs >= 3;

                // Which way from here. The inside lane turns left, the kerb lane right.
                bool a = t.ahead, l = t.left && !kerb, rt = t.right && kerb;
                if (!a && !l && !rt) { l = t.left; rt = t.right; }
                if ((choice || oneWay) && (a || l || rt) && len > 30.0f)
                    for (float back : { 7.0f, 21.0f }) {
                        if (back > 10.0f && L.cls != RoadClass::Avenue && !oneWay) continue;
                        const Frame f = lane.at(back);
                        if (book(f, -1.0f, -1.7f, 1.0f, 2.1f)) { Kit k = kit(f); arrow(k, l && !oneWay, a || oneWay, rt && !oneWay, kOver); }
                    }
                if (buses && kerb && len > 45.0f) {
                    // Terracotta from junction to junction, in pieces no wider than a patch.
                    const float from = 24.0f, to = len - 6.0f;
                    const int n = std::max(1, (int)((to - from) / 14.0f));
                    for (int j = 0; j < n; ++j) {
                        const float z0 = lerpf(from, to, (float)j / (float)n), z1 = lerpf(from, to, (float)(j + 1) / (float)n);
                        const Frame f = lane.at(.5f * (z0 + z1));
                        if (!open(f.o)) continue;
                        Kit k = kit(f);
                        const float h = .5f * (z1 - z0);
                        k.flat(k.paint(), -.5f * lane.wide + .30f, -h, .5f * lane.wide - .35f, h, kOnRoad, painted(Vec3(.36f, .085f, .055f)));
                        bar(k, -.5f * lane.wide + .20f, -h, -.5f * lane.wide + .20f, h, .055f, kOver, ink::white);
                        if (j == n - 1) {
                            word(k, "ONLY", 0, 1.6f, .72f, 3.0f, kOver, ink::white);
                            word(k, "BUS", 0, -1.6f, .72f, 3.0f, kOver, ink::white);
                            plan.add(Rect::of(f.at(-1.2f, 0, -3.0f), f.at(1.2f, 0, 3.0f)), 0, .05f, Plan::Flat);
                        }
                    }
                }
                if (cycles) {
                    const float x0 = .5f * lane.wide - 1.12f, x1 = .5f * lane.wide - .12f, from = 3.2f, to = len - 3.5f;
                    const int n = std::max(1, (int)((to - from) / 18.0f));
                    for (int j = 0; j < n; ++j) {
                        const float z0 = lerpf(from, to, (float)j / (float)n), z1 = lerpf(from, to, (float)(j + 1) / (float)n);
                        const Frame f = lane.at(.5f * (z0 + z1));
                        if (!open(f.o)) continue;
                        Kit k = kit(f);
                        const float h = .5f * (z1 - z0);
                        k.flat(k.paint(), x0, -h, x1, h, kOnRoad, painted(Vec3(.10f, .25f, .13f)));
                        bar(k, x0 - .07f, -h, x0 - .07f, h, .05f, kOver, ink::white);
                        if (j % 4 == 1) { Kit c = k.in(.5f * (x0 + x1), 0, -.6f); cyclist(c, kOver); chevrons(c, .95f, kOver); }
                    }
                }
                // Covers and plates: where the pipes are, a little off the middle of a lane.
                for (float back = pick(rng, 11.0f, 34.0f); back < len - 5.0f; back += pick(rng, 55.0f, 125.0f)) {
                    const Frame f = lane.at(back, pick(rng, -.55f, .55f));
                    const bool big = rnd(rng) < .10f;
                    if (!book(f, big ? -1.1f : -.5f, big ? -1.7f : -.5f, big ? 1.1f : .5f, big ? 1.7f : .5f)) continue;
                    if (buses && kerb) continue;                      // they lie under the red
                    Kit k = kit(f);
                    if (big) plate(k, rng); else cover(k, rng);
                }
            }

        if (oneWay) {
            // A black arrow on white at each kerb, and nobody has an excuse.
            const int dir = L.lanes[0] ? 0 : 1;
            const LaneRef r{ li, dir, 0 };
            const Vec3 d = net.laneDir(r), side = cross(Vec3(0, 1, 0), d);
            const Vec3 at = mid + side * (L.halfWidth() + .55f);
            if (plan.clear(Rect::of(at, at).grown(.12f), 0, 3, Plan::Old | Plan::Own | Plan::Keep, .2f)) {
                Kit k(sheets.middle.at(at), out, Frame::facing(at, side));
                k.pipe(k[S::Brushed], Vec3(), Vec3(0, 2.75f, 0), .03f, ink::steel);
                k.solid(0, 1.35f, 0, .06f, 1.35f, .06f);
                k.box(k[S::Moulded], 0, 2.5f, 0, .46f, .16f, .012f, ink::black, Whole);
                plan.add(Rect::of(at, at).grown(.12f), 0, 3, Plan::Own);
                for (int b = 0; b < 2; ++b) {
                    k.sign("ONE WAY", 0, 2.53f, b ? -.018f : .018f, .10f, ink::white, b == 1);
                    // This frame has its x against the traffic, so the arrow points down it.
                    const float z = b ? -.018f : .018f;
                    const Vec3 to(0, 0, b ? -1.0f : 1.0f);
                    k.sheet(k[S::Moulded], to, Vec3(-.30f, 2.385f, z), Vec3(.40f, 2.385f, z), Vec3(.40f, 2.405f, z), Vec3(-.30f, 2.405f, z), ink::white);
                    k.tri(k[S::Moulded], to, Vec3(-.41f, 2.395f, z), Vec3(-.30f, 2.355f, z), Vec3(-.30f, 2.435f, z), ink::white);
                }
            }
        }
    }

    // ---- names on the corners -----------------------------------------------
    for (int n = 0; n < net.nodeCount(); ++n) {
        const RoadNode& N = net.node(n);
        if (N.freeFlow || N.legs < 3) continue;
        int ave = -1, street = -1;                         // a link of each
        float hx = 0, hz = 0;
        bool leg[2][2] = {};
        for (int i = 0; i < N.legs; ++i) {
            const RoadLink& L = net.link(N.leg[i]);
            if (L.fast()) continue;
            const Vec3 away = L.a == n ? L.dir : -L.dir;
            if (std::fabs(away.z) > .5f) { ave = N.leg[i]; hx = std::max(hx, L.halfWidth()); leg[1][away.z > 0] = true; }
            else { street = N.leg[i]; hz = std::max(hz, L.halfWidth()); leg[0][away.x > 0] = true; }
        }
        if (ave < 0 || street < 0) continue;
        char an[40], sn[40];
        bladeName(net.streetName(ave), false, an, sizeof an);
        bladeName(net.streetName(street), N.pos.x < ny::kAvenueX[2] - 1.0f, sn, sizeof sn);
        const bool railway = std::fabs(N.pos.x - ny::kAvenueX[4]) < 1.0f && N.pos.z < 170.0f;
        const bool wide = hz > 5.0f;                        // the big crossings get an arm as well
        bool put = false;
        for (int c = 0; c < 4 && !put; ++c) {
            // The first free corner, starting from the north east one.
            const float sx = (c == 0 || c == 3) ? 1.0f : -1.0f, sz = (c == 0 || c == 2) ? 1.0f : -1.0f;
            if (!leg[0][sx > 0] || !leg[1][sz > 0]) continue;
            const Vec3 at = N.pos + Vec3(sx * (hx + 2.65f), 0, sz * (hz + .42f));
            const Rect foot = Rect::of(at, at).grown(.16f);
            if (!open(at) || !plan.clear(foot, 0, 4, Plan::Old | Plan::Own, .15f)) continue;
            plan.add(foot, 0, 7, Plan::Own);
            Kit k(sheets.middle.at(at), out, Frame{ at, Vec3(1, 0, 0), Vec3(0, 0, 1) });
            const bool arm = wide && !railway && plan.ceiling(Rect::of(at, at - Vec3(sx * 6.5f, 0, 0))) > 9.0f;
            const float high = arm ? 6.2f : 3.55f;
            SimpleMeshData& m = k[S::Metal];
            const Vec3 iron(.05f, .09f, .07f);
            k.lathe(m, 0, 0, 0, { { .16f, 0 }, { .16f, .28f }, { .085f, .42f }, { arm ? .06f : .045f, high }, { 0, high + .08f } }, iron, arm ? 8 : 6);
            k.solid(0, .5f * high, 0, .09f, .5f * high, .09f);
            // The avenue's blade lies along the avenue, the street's along the street,
            // both pointing away from the junction and over the pavement.
            blade(k, an, 3.36f, sz > 0 ? -HALF_PI : HALF_PI);
            blade(k, sn, 3.08f, sx > 0 ? 0.0f : PI);
            if (arm) {
                // Guyed arm over the near lanes. No lamps on it: RoadNet's own lights work
                // and a dead one beside them would be read as broken. It says what the lanes do.
                k.pipe(m, Vec3(0, 6.0f, 0), Vec3(-sx * 6.2f, 6.25f, 0), .05f, iron, 5);
                k.pipe(m, Vec3(0, 6.75f, 0), Vec3(-sx * 4.0f, 6.22f, 0), .014f, iron, 3);
                k.pipe(m, Vec3(0, 6.2f, 0), Vec3(0, 6.8f, 0), .05f, iron, 5);
                const char* const say[3] = { "NO TURN ON RED", "BUSES RIGHT LANE", "STAY IN LANE" };
                const int w = city.site(NySite::SpireTower).x0 > N.pos.x ? 0 : (std::fabs(N.pos.x + 60.0f) < 1 || std::fabs(N.pos.x - 200.0f) < 1) ? 1 : 2;
                const float x = -sx * 3.9f, half = .95f;
                k.box(k[S::Moulded], x, 5.92f, 0, half, .17f, .014f, ink::white, Whole);
                k.sign(say[w], x, 5.92f, sz * .021f, .125f, ink::black, sz < 0);    // to those still coming
                k.box(m, -sx * 5.9f, 6.42f, 0, .07f, .11f, .10f, ink::zinc, Whole);     // a camera, watching
            }
            put = true;
        }
    }
}

} // namespace nystreet
} // namespace pm
