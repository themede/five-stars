// NyStreetCars.cpp - vehicles that are parked and stay parked.
//
// Cars, estates, vans, pickups and cabs are the models of NyCars, the middle one of their
// three distances: what stands in a yard is the same make as what drives past it. Only the
// moving van is made here. Its body is lofted: its outline from the side is a list of
// heights, its sides are two bands that lean in above and below the widest line, and the
// lower band has real wheel arches cut out of it.
#include "NyStreetKit.h"
#include "NyCars.h"
#include "NyShapes.h"
#include <algorithm>
#include <map>
#include <mutex>

namespace pm {
namespace nystreet {
namespace {

struct Shape {
    float len, wide, high;
    float sill, belt;                    // bottom of the body, line the doors' widest part runs along
    float axleF, axleR, wheel;           // z of the axles, wheel radius
    int   n;
    struct P { float z, y; } top[8];     // bonnet, scuttle, boot: front to back
    float z0, z1, z2, z3;                // cabin: foot and head of the windscreen, head and foot of the rear one
    int   panes;                         // side windows, front to back; the rest is sheet metal
};
const Shape kShape[(int)Car::Count] = {
    { 4.75f, 1.84f, 1.45f, .22f, .62f, 1.42f, -1.38f, .33f, 6, { { 2.37f, .60f }, { 2.20f, .74f }, { .98f, .93f }, { -1.62f, .97f }, { -2.25f, .93f }, { -2.37f, .70f } }, 1.02f, .25f, -.95f, -1.68f, 2 },
    { 4.70f, 1.84f, 1.56f, .24f, .64f, 1.42f, -1.36f, .34f, 6, { { 2.35f, .62f }, { 2.18f, .78f }, { 1.02f, .96f }, { -1.90f, 1.00f }, { -2.28f, .98f }, { -2.35f, .70f } }, 1.06f, .32f, -1.90f, -2.27f, 3 },
    { 5.40f, 2.00f, 2.30f, .28f, .85f, 1.78f, -1.70f, .35f, 6, { { 2.70f, .66f }, { 2.52f, .95f }, { 1.90f, 1.16f }, { -2.60f, 1.20f }, { -2.68f, 1.18f }, { -2.70f, .80f } }, 1.94f, 1.12f, -2.58f, -2.68f, 1 },
    { 5.60f, 1.98f, 1.82f, .36f, .80f, 1.78f, -1.62f, .39f, 8, { { 2.80f, .78f }, { 2.66f, 1.02f }, { 1.30f, 1.14f }, { -.72f, 1.16f }, { -.74f, 1.16f }, { -2.70f, 1.16f }, { -2.78f, 1.14f }, { -2.80f, .85f } }, 1.34f, .72f, -.42f, -.70f, 2 },
    { 7.00f, 2.20f, 3.20f, .48f, .95f, 2.45f, -1.95f, .42f, 6, { { 3.48f, .80f }, { 3.34f, 1.14f }, { 2.95f, 1.30f }, { 1.55f, 1.32f }, { 1.40f, 1.32f }, { 1.38f, .90f } }, 2.98f, 2.45f, 1.55f, 1.42f, 1 },
    { 4.85f, 1.86f, 1.50f, .22f, .62f, 1.45f, -1.42f, .33f, 6, { { 2.42f, .60f }, { 2.25f, .74f }, { 1.00f, .93f }, { -1.66f, .97f }, { -2.30f, .93f }, { -2.42f, .70f } }, 1.04f, .27f, -.98f, -1.72f, 2 } };

void wheel(Kit& k, float x, float z, float r, float side) {
    // A tyre with shoulders, a dished rim in it, a hub.
    SimpleMeshData& m = k[S::Moulded];
    k.tyre(m, Vec3(x - side * .10f, r, z), Vec3(1, 0, 0), r * .62f, r, .23f, ink::black, 18);
    k.disc(m, Vec3(x - side * .02f, r, z), Vec3(side, 0, 0), r * .72f, ink::black, 14);
    k.disc(k[S::Brushed], Vec3(x - side * .012f, r, z), Vec3(side, 0, 0), r * .60f, ink::steel, 14);
    k.disc(m, Vec3(x - side * .006f, r, z), Vec3(side, 0, 0), r * .40f, ink::steel * .5f, 12);
    k.disc(k[S::Brushed], Vec3(x + side * .004f, r, z), Vec3(side, 0, 0), r * .20f, ink::zinc, 9);
}

// A car that never drives off shows nobody its underside.
void unseen(SimpleMeshData& m) {
    size_t to = 0;
    for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
        const Vec3 &a = m.verts[m.idx[i]].pos, &b = m.verts[m.idx[i + 1]].pos, &c = m.verts[m.idx[i + 2]].pos;
        const Vec3 n = cross(b - a, c - a);
        if (length(n) < 1e-7f) continue;                                 // two of its corners are one
        if (normalizeSafe(n, Vec3(0, 1, 0)).y < -.8f && std::max(a.y, std::max(b.y, c.y)) < .55f) continue;
        for (size_t k = 0; k < 3; ++k) m.idx[to++] = m.idx[i + k];
    }
    m.idx.resize(to);
    std::vector<uint32_t> at(m.verts.size(), ~0u);
    std::vector<SimpleVertex> kept;
    for (uint32_t& i : m.idx) {
        if (at[i] == ~0u) { at[i] = (uint32_t)kept.size(); kept.push_back(m.verts[i]); }
        i = at[i];
    }
    m.verts = std::move(kept);
}

// The model for what somebody asked for. Made once, kept: a dozen of them serve every yard.
const NyCarModel& modelOf(Car c, uint32_t h, int model) {
    static const NyCarId fit[5][3] = { { NyCarId::Halden, NyCarId::Civility, NyCarId::Baronet }, { NyCarId::Outfield, NyCarId::Tamarack, NyCarId::Drover },
                                       { NyCarId::Packhorse, NyCarId::Packhorse, NyCarId::Packhorse }, { NyCarId::Haymaker, NyCarId::Stevedore, NyCarId::Haymaker },
                                       { NyCarId::Fareway, NyCarId::Fareway, NyCarId::Fareway } };
    static std::mutex lock;
    static std::map<int, NyCarModel> made;
    const NyCarId id = fit[c == Car::Taxi ? 4 : (int)c][h % 3];
    const int look = (h >> 4) & 1;
    const std::lock_guard<std::mutex> hold(lock);
    const int key = ((int)id * 2 + look) * 4 + model;
    auto it = made.find(key);
    if (it == made.end()) {
        it = made.emplace(key, makeNyCar(id, model, look)).first;
        for (SimpleMeshData* m : { &it->second.paint, &it->second.trim, &it->second.gloss }) unseen(*m);
        for (SimpleMeshData* m : { &it->second.trim, &it->second.gloss }) for (SimpleVertex& v : m->verts) v.pos += v.nrm * .003f;     // rubber and glass lie on the paint, not in it
    }
    return it->second;
}

void stand(Kit& k, SimpleMeshData& to, const SimpleMeshData& from, const Vec3& tint) {
    const uint32_t base = (uint32_t)to.verts.size();
    for (SimpleVertex v : from.verts) {
        v.pos = k.at(v.pos);
        v.nrm = k.f.dir(v.nrm.x, v.nrm.y, v.nrm.z);
        const Vec3 t = k.f.dir((float)v.tan[0], (float)v.tan[1], (float)v.tan[2]);
        v.tan[0] = (int8_t)t.x; v.tan[1] = (int8_t)t.y; v.tan[2] = (int8_t)t.z;
        v.col = v.col * tint;
        to.verts.push_back(v);
    }
    for (uint32_t i : from.idx) to.idx.push_back(base + i);
}

} // namespace

CarSize carSize(Car c) { const Shape& s = kShape[(int)c]; return { s.len, s.wide, s.high }; }

Vec3 carPaint(uint32_t& rng) {
    // What people buy: four in five are white, black, silver or grey.
    static const Vec3 paint[10] = { { .62f, .62f, .60f }, { .60f, .60f, .59f }, { .018f, .018f, .021f }, { .022f, .023f, .027f }, { .34f, .35f, .37f },
                                    { .11f, .12f, .13f }, { .16f, .17f, .185f }, { .23f, .022f, .020f }, { .025f, .05f, .16f }, { .08f, .10f, .07f } };
    return paint[dice(rng, 10)];
}

void carSolid(Kit& k, Car c) {
    const Shape& s = kShape[(int)c];
    k.solid(0, .5f * s.high, 0, .5f * s.wide, .5f * s.high, .5f * s.len);
}

void car(Kit& k, Car c, const Vec3& paint, int model) {
    if (c != Car::BoxTruck) {
        const Vec3 o = k.at(Vec3());
        const uint32_t h = ((uint32_t)(int)std::lround(o.x * 7.0f) * 73856093u ^ (uint32_t)(int)std::lround(o.z * 11.0f) * 19349663u) * 2654435761u >> 11;
        const NyCarModel& m = modelOf(c, h, model);
        stand(k, k[S::SteelPaint], m.paint, paint);
        for (const SimpleMeshData* p : { &m.trim, &m.wheels }) stand(k, k[S::Moulded], *p, Vec3(1, 1, 1));
        stand(k, k[S::Chrome], m.gloss, Vec3(1, 1, 1));
        return;
    }
    Shape s = kShape[(int)c];
    for (int i = 0; i < s.n; ++i) s.top[i].y = std::max(s.top[i].y, s.belt + .035f);
    SimpleMeshData& p = k[S::Plaster];
    SimpleMeshData& m = k[S::Metal];
    const float w = .5f * s.wide, foot = w * .95f, shoulder = w * .92f;
    const float front = s.top[0].z, back = s.top[s.n - 1].z;

    // Upper band and lid.
    for (int i = 0; i + 1 < s.n; ++i) {
        const Shape::P a = s.top[i], b = s.top[i + 1];
        for (float e : { -1.0f, 1.0f })
            k.sheet(p, Vec3(e, .1f, 0), Vec3(e * w, s.belt, a.z), Vec3(e * w, s.belt, b.z), Vec3(e * shoulder, b.y, b.z), Vec3(e * shoulder, a.y, a.z), paint);
        k.sheet(p, Vec3(0, 1, i == 0 ? .5f : 0), Vec3(-shoulder, a.y, a.z), Vec3(shoulder, a.y, a.z), Vec3(shoulder, b.y, b.z), Vec3(-shoulder, b.y, b.z), paint);
    }
    // Lower band: along the sill, up over each wheel and down again.
    struct Cut { float z, y; } cut[16];
    int n = 0;
    cut[n++] = { front, s.sill + .06f };
    const float r = s.wheel + .055f;
    for (float axle : { s.axleF, s.axleR }) {
        cut[n++] = { axle + r, s.sill };
        for (float t : { 1.0f, .5f, -.5f, -1.0f }) cut[n++] = { axle + r * t * (t * t < .9f ? 1.0f : .985f), std::max(s.wheel + r * (t * t < .9f ? .80f : .10f), s.sill + .01f) };
        cut[n++] = { axle - r, s.sill };
    }
    cut[n++] = { back, s.sill + .06f };
    for (int i = 0; i + 1 < n; ++i)
        for (float e : { -1.0f, 1.0f }) {
            auto edge = [&](const Cut& q) { return Vec3(e * lerpf(foot, w, (q.y - s.sill) / (s.belt - s.sill)), std::min(q.y, s.belt - .01f), q.z); };
            k.sheet(p, Vec3(e, 0, 0), edge(cut[i]), edge(cut[i + 1]), Vec3(e * w, s.belt, cut[i + 1].z), Vec3(e * w, s.belt, cut[i].z), paint);
        }
    // Ends, bumpers, and what is dark under and inside.
    for (float e : { 1.0f, -1.0f }) {
        const Shape::P t = e > 0 ? s.top[0] : s.top[s.n - 1];
        k.sheet(p, Vec3(0, 0, e), Vec3(-w, s.belt, t.z), Vec3(w, s.belt, t.z), Vec3(shoulder, t.y, t.z), Vec3(-shoulder, t.y, t.z), paint);
        k.sheet(p, Vec3(0, 0, e), Vec3(-foot, s.sill + .06f, t.z), Vec3(foot, s.sill + .06f, t.z), Vec3(w, s.belt, t.z), Vec3(-w, s.belt, t.z), paint);
        if (c == Car::BoxTruck && e < 0) continue;
        k.box(p, 0, s.sill + .17f, t.z + e * .04f, w * .97f, .09f, .05f, c == Car::Pickup ? ink::steel : ink::black * 1.6f, Whole & ~(e > 0 ? Back : Front));
        for (float x : { -1.0f, 1.0f })
            k.box(e > 0 ? k.glow() : p, x * (w - .24f), s.belt + .015f, t.z + e * .012f, .17f, .07f, .014f, e > 0 ? Vec3(.70f, .70f, .64f) : Vec3(.40f, .015f, .012f), Sides & ~(e > 0 ? Back : Front));
        k.sheet(p, Vec3(0, 0, e), Vec3(-.16f, s.sill + .13f, t.z + e * .094f), Vec3(.16f, s.sill + .13f, t.z + e * .094f), Vec3(.16f, s.sill + .22f, t.z + e * .094f), Vec3(-.16f, s.sill + .22f, t.z + e * .094f), Vec3(.62f, .52f, .22f));
    }
    k.sheet(m, Vec3(0, 0, 1), Vec3(-w * .55f, s.belt - .10f, front + .008f), Vec3(w * .55f, s.belt - .10f, front + .008f), Vec3(w * .55f, s.belt + .05f, front + .008f), Vec3(-w * .55f, s.belt + .05f, front + .008f), ink::black);
    for (float axle : { s.axleF, s.axleR })
        for (float e : { -1.0f, 1.0f }) {
            const float x = e * (w - .26f);
            k.sheet(p, Vec3(e, 0, 0), Vec3(x, s.sill, axle - r), Vec3(x, s.sill, axle + r), Vec3(x, s.wheel + r, axle + r), Vec3(x, s.wheel + r, axle - r), ink::black);
            wheel(k, e * (w - .035f), axle, s.wheel, e);
        }

    // The cabin.
    const float y0 = s.top[2].y - .02f, y1 = c == Car::BoxTruck ? 2.12f : s.high, a0 = shoulder * .985f, a1 = c == Car::Van || c == Car::BoxTruck ? w * .84f : w * .72f;
    struct Side4 { Vec3 a, b, c, d; };                    // foot front, foot rear, head rear, head front
    auto cheek = [&](float e) { return Side4{ Vec3(e * a0, y0, s.z0), Vec3(e * a0, y0, s.z3), Vec3(e * a1, y1, s.z2), Vec3(e * a1, y1, s.z1) }; };
    const Side4 L = cheek(-1), R = cheek(1);
    k.sheet(p, Vec3(-1, .2f, 0), L.a, L.b, L.c, L.d, paint);
    k.sheet(p, Vec3(1, .2f, 0), R.a, R.b, R.c, R.d, paint);
    k.sheet(p, Vec3(0, .5f, 1), L.a, R.a, R.d, L.d, paint);
    k.sheet(p, Vec3(0, .5f, -1), L.b, R.b, R.c, L.c, paint);
    k.sheet(p, Vec3(0, 1, 0), L.d, R.d, R.c, L.c, paint);
    // Panes: a piece of a slope, by how far along and how far up it they reach.
    auto pane = [&](const Vec3& out, const Vec3& a, const Vec3& b, const Vec3& c2, const Vec3& d, float u0, float u1, float v0, float v1) {
        auto on = [&](float u, float v) { return lerp(lerp(a, b, u), lerp(d, c2, u), v) + out * .008f; };
        k.sheet(m, out, on(u0, v0), on(u1, v0), on(u1, v1), on(u0, v1), ink::pane);
    };
    const Vec3 nf = normalize(Vec3(0, s.z0 - s.z1, y1 - y0)), nr = normalize(Vec3(0, s.z2 - s.z3, -(y1 - y0)));
    pane(nf, L.a, R.a, R.d, L.d, .07f, .93f, .06f, .92f);
    if (c != Car::BoxTruck) pane(nr, L.b, R.b, R.c, L.c, .08f, .92f, c == Car::Van ? .45f : .10f, .90f);
    for (float e : { -1.0f, 1.0f }) {
        const Side4& q = e < 0 ? L : R;
        const Vec3 out = normalize(Vec3(e * (y1 - y0), a0 - a1, 0));
        if (c == Car::Van) pane(out, q.a, q.b, q.c, q.d, .035f, .235f, .10f, .72f);
        else if (c == Car::BoxTruck) pane(out, q.a, q.b, q.c, q.d, .10f, .88f, .14f, .86f);
        else for (int i = 0; i < s.panes; ++i) pane(out, q.a, q.b, q.c, q.d, .06f + .90f * (float)i / (float)s.panes, .02f + .90f * (float)(i + 1) / (float)s.panes, .10f, .88f);
        k.box(p, e * (w + .05f), y0 + .09f, s.z0 - .22f, .075f, .06f, .045f, paint * .6f, Whole);
    }
    if (c == Car::Pickup) k.box(p, 0, 1.165f, -1.74f, w * .80f, .012f, .93f, ink::black, Top);
    if (c == Car::Taxi) {
        k.box(k.glow(), 0, s.high + .09f, -.30f, .26f, .08f, .10f, Vec3(.80f, .74f, .55f));
        for (float e : { -1.0f, 1.0f }) k.text(p, "CAB", Vec3(e * (w + .006f), .72f, -.1f), Vec3(0, 0, e), Vec3(0, 1, 0), .17f, ink::black);
    }
    if (c == Car::BoxTruck) {
        k.box(p, 0, 1.99f, -1.07f, w, 1.21f, 2.42f, Vec3(.60f, .60f, .57f), Whole);
        k.box(m, 0, .66f, -1.07f, .42f, .12f, 2.40f, ink::black, Sides | Under);
        for (float e : { -1.0f, 1.0f }) {
            k.sheet(p, Vec3(e, 0, 0), Vec3(e * (w + .008f), 1.15f, -3.30f), Vec3(e * (w + .008f), 1.15f, 1.20f), Vec3(e * (w + .008f), 1.55f, 1.20f), Vec3(e * (w + .008f), 1.55f, -3.30f), paint);
            k.text(p, "MOVERS", Vec3(e * (w + .008f), 2.35f, -1.07f), Vec3(0, 0, e), Vec3(0, 1, 0), .55f, paint);
        }
        for (int i = 0; i < 5; ++i) k.box(p, 0, .95f + .45f * (float)i, -3.50f, w * .90f, .02f, .008f, Vec3(.40f, .40f, .39f), Back);
        k.box(m, 0, .52f, -3.40f, w * .95f, .07f, .08f, ink::black, Whole);
    }
}

// A bread van with a kitchen in it: the hatch and the awning are on its right.
void foodTruck(Kit& k, uint32_t& rng) {
    static const char* const name[4] = { "TACOS", "NOODLES", "GYROS", "WAFFLES" };
    static const Vec3 coat[4] = { ink::orange, ink::red, ink::sky, Vec3(.62f, .28f, .36f) };
    const int c = dice(rng, 4);
    SimpleMeshData& p = k[S::Plaster];
    SimpleMeshData& m = k[S::Metal];
    const float w = 1.10f, half = 3.0f;
    k.box(p, 0, 1.72f, -.25f, w, 1.22f, half - .25f, coat[c], Whole);
    k.box(p, 0, 2.97f, -.25f, w + .03f, .035f, half - .22f, ink::white, Whole);
    // The snub nose: a low bonnet and a tall windscreen.
    k.box(p, 0, .86f, half - .02f, w * .92f, .36f, .24f, coat[c] * .9f, Whole & ~Back);
    k.sheet(m, Vec3(0, .1f, 1), Vec3(-.92f, 1.40f, 2.51f), Vec3(.92f, 1.40f, 2.51f), Vec3(.92f, 2.45f, 2.51f), Vec3(-.92f, 2.45f, 2.51f), ink::pane);
    for (float e : { -1.0f, 1.0f }) {
        k.box(k.glow(), e * .74f, .92f, half + .225f, .12f, .10f, .012f, Vec3(.70f, .70f, .64f), Sides & ~Back);
        k.sheet(m, Vec3(e, 0, 0), Vec3(e * (w + .008f), 1.40f, 1.55f), Vec3(e * (w + .008f), 1.40f, 2.35f), Vec3(e * (w + .008f), 2.40f, 2.35f), Vec3(e * (w + .008f), 2.40f, 1.55f), ink::pane);
        for (float z : { 1.95f, -1.75f }) wheel(k, e * (w - .02f), z, .40f, e);
    }
    k.box(m, 0, .46f, 0, w * .8f, .10f, half - .3f, ink::black, Whole);
    // The hatch: a lit galley, a counter, the flap held up on two stays.
    const float x = w + .010f;
    k.sheet(k.glow(), Vec3(1, 0, 0), Vec3(x, 1.35f, -1.9f), Vec3(x, 1.35f, .9f), Vec3(x, 2.30f, .9f), Vec3(x, 2.30f, -1.9f), Vec3(.80f, .62f, .36f));
    for (int i = 0; i < 4; ++i) k.box(m, x + .012f, 1.62f + .10f * (float)(i & 1), -1.55f + .62f * (float)i, .010f, .27f, .13f, ink::steel * .5f, Right | Front | Back | Top);
    k.box(m, x + .17f, 1.30f, -.5f, .18f, .025f, 1.45f, ink::zinc, Whole);
    k.sheet(p, Vec3(.3f, 1, 0), Vec3(x, 2.36f, -1.95f), Vec3(x, 2.36f, .95f), Vec3(x + .95f, 2.62f, .95f), Vec3(x + .95f, 2.62f, -1.95f), ink::white, true);
    for (float z : { -1.9f, .9f }) k.pipe(m, Vec3(x, 1.75f, z), Vec3(x + .85f, 2.59f, z), .014f, ink::zinc, 3);
    k.text(p, name[c], Vec3(x, .98f, -.5f), Vec3(0, 0, 1), Vec3(0, 1, 0), .34f, ink::white);
    k.text(p, name[c], Vec3(-x, 1.85f, -.5f), Vec3(0, 0, -1), Vec3(0, 1, 0), .55f, ink::white);
    k.solid(0, 1.5f, .1f, w, 1.5f, half + .05f);
}

} // namespace nystreet
} // namespace pm
