// Inside the Castellane Tower: a lobby of red marble whose walls lean in as they
// rise, a painted ceiling and an inlaid floor that both ray out from the desk; the
// lift hall with its marquetry; and at 163 m, under the crown, the Cumulus Club.
#include "NyHallsA.h"
#include "NyHallsAKit.h"
#include <algorithm>

namespace pm { namespace nya {
using namespace nymesh;
namespace {
const Vec3 kUp(0, 1, 0), kFlame(.38f, .105f, .055f), kFlameDark(.24f, .06f, .035f), kOnyx(.62f, .46f, .24f), kSiena(.60f, .42f, .17f), kNightBlue(.045f, .075f, .15f);
const float kMid = 31.5f, kClubY = 163.0f;
const Box3 kHall{ 20.0f, 43.0f, 0, 13.0f, 2.7f, 24.0f };
const Box3 kLiftHall{ 17.0f, 46.0f, 0, 4.8f, 25.0f, 45.0f };
const Box3 kClub{ 17.0f, 46.0f, kClubY, 175.4f, 16.5f, 45.5f }, kShaft{ 27.6f, 35.4f, kClubY, 166.6f, 24.2f, 29.0f };

// Rays from a point over a rectangle: each square of a fine grid takes the colour
// of the sector and the ring it is in, so the edges come out as cut stone does.
template <class Colour>
void rays(Inside& h, SimpleMeshData& m, const Box3& b, float y, bool up, float ou, float ov, int sectors, Colour colour) {
    // Sectors are true triangles from the origin, cut by the box side they meet.
    auto edge = [&](float t) {
        const float du = std::cos(t), dv = -std::sin(t);
        float r = 1e9f;
        if (du > 1e-5f) r = std::min(r, (b.u1 - ou) / du); else if (du < -1e-5f) r = std::min(r, (b.u0 - ou) / du);
        if (dv < -1e-5f) r = std::min(r, (b.v0 - ov) / dv);
        return r;
    };
    std::vector<float> cuts;
    for (int i = 0; i <= sectors; ++i) cuts.push_back(PI * (float)i / (float)sectors);
    for (float u : { b.u0, b.u1 }) cuts.push_back(std::atan2(ov - b.v0, u - ou));      // through the corners
    std::sort(cuts.begin(), cuts.end());
    for (size_t i = 1; i + 1 < cuts.size(); ++i) if (cuts[i] - cuts[i - 1] < .02f) cuts.erase(cuts.begin() + (ptrdiff_t)i--);
    for (size_t i = 0; i + 1 < cuts.size(); ++i) {
        const float t0 = cuts[i], t1 = cuts[i + 1], tm = .5f * (t0 + t1);
        if (t1 - t0 < 1e-4f) continue;
        const float e0 = edge(t0 + 1e-4f), e1 = edge(t1 - 1e-4f), reach = std::max(e0, e1);
        const int s = (int)(tm / PI * (float)sectors);
        float r = 0;
        for (int k = 0; r < reach - .01f; ++k) {
            const float n = r + 1.6f + .55f * (float)k;
            const Vec3 a = h.at(ou + std::cos(t0) * std::min(r, e0), y, ov - std::sin(t0) * std::min(r, e0)), c = h.at(ou + std::cos(t1) * std::min(r, e1), y, ov - std::sin(t1) * std::min(r, e1));
            const Vec3 d = h.at(ou + std::cos(t1) * std::min(n, e1), y, ov - std::sin(t1) * std::min(n, e1)), g = h.at(ou + std::cos(t0) * std::min(n, e0), y, ov - std::sin(t0) * std::min(n, e0));
            const Vec3 out = up ? kUp : -kUp, col = colour(s, k);
            if (r <= 0) tri(m, out, a, g, d, col);
            else if (r >= e0 - .001f) tri(m, out, a, c, d, col);
            else if (r >= e1 - .001f) tri(m, out, a, c, g, col);
            else sheet(m, out, a, c, d, g, col);
            r = n;
        }
    }
}

// ------------------------------------------------------------------- lobby ---
void lobby(Inside& h) {
    const Box3& b = kHall;
    NyPart& q = h.shell(kMid, 13);
    SimpleMeshData &stone = q.of(NySkin::Stone), &m = q.of(NySkin::Metal), &art = q.of(NySkin::Plaster);
    const float lean = 2.6f, top = 11.6f;                          // how far a wall has come in at the cornice
    // Doors, and the leaning window over them in its own zigzag.
    const Face f = inner(h.p, b, 0);
    const float c = .5f * f.len;
    std::vector<Gap> g;
    for (int i = 0; i < 3; ++i) { const float x = c + 3.2f * (float)(i - 1); g.push_back({ x - 1.55f, x + 1.55f, 0, 3.0f }); }
    holed(stone, f, 0, f.len, 0, 3.6f, g, 0, kFlame);
    for (const Gap& e : g) reveal(m, f, e, .5f, kSteel * .8f);
    flat(h, stone, kMid - 4.9f, kMid + 4.9f, 2.0f, b.v0, .03f, true, kBlack * 2.4f);
    auto half = [](float y) { return lerpf(5.6f, 3.5f, y / 12.4f); };
    for (float e : { -1.0f, 1.0f }) {
        facing(stone, f.n, f.at(c + e * half(3.6f), 3.6f, 0), f.at(e < 0 ? 0 : f.len, 3.6f, 0), f.at(e < 0 ? 0 : f.len, b.y1, 0), f.at(c + e * half(12.4f), b.y1, 0), kFlame);
        for (int i = 0; i < 3; ++i) beam(m, f.at(c + e * (half(3.6f) + .12f + .3f * (float)i), 3.6f, .02f), f.at(c + e * (half(12.4f) + .12f + .3f * (float)i), 12.4f, .02f), .05f, i & 1 ? kGold : kSteel);
    }
    for (int k = 0; k < 7; ++k) for (int i = 0; i < 6; ++i) {
        const float y = 3.9f + 1.2f * (float)k, w = half(y + 1.2f) - .1f, x0 = c - w + 2 * w * (float)i / 6.0f, x1 = c - w + 2 * w * (float)(i + 1) / 6.0f;
        beam(m, f.at(x0, y + (i & 1 ? 1.1f : 0), -.12f), f.at(x1, y + (i & 1 ? 0 : 1.1f), -.12f), .05f, k & 1 ? kGold : kSteel);
    }
    // The two long walls: sheets of flame marble between fins of light that follow
    // the lean, each sheet two mirrored halves.
    for (int w : { 1, 3 }) {
        const Face s = inner(h.p, b, w);
        auto at_ = [&](float x, float y, float d) { return s.at(x, y, d + lean * clampf((y - 1.2f) / (top - 1.2f), 0, 1)); };
        const Vec3 n = normalize(s.n - kUp * (lean / (top - 1.2f)));
        const int bays = 6;
        const float step = s.len / (float)bays;
        panel(stone, s, 0, s.len, 0, 1.2f, .02f, kBlack * 2.4f);
        bar(m, s, 0, s.len, 1.14f, 1.24f, 0, .07f, kSteel, kNoEnds);
        for (int i = 0; i < bays; ++i) {
            const float x0 = step * (float)i, x1 = x0 + step, xm = .5f * (x0 + x1);
            for (int k = 0; k < 4; ++k) {
                const float y0 = 1.2f + (top - 1.2f) * .25f * (float)k, y1 = y0 + (top - 1.2f) * .25f;
                for (float e : { -1.0f, 1.0f }) {
                    const float a = e < 0 ? x0 : xm, z = e < 0 ? xm : x1, in = xm + e * .5f * (k & 1 ? step * .36f : step * .14f);
                    facing(stone, n, at_(a, y0, 0), at_(z, y0, 0), at_(z, y1, 0), at_(a, y1, 0), kFlame * (k & 1 ? 1.0f : 1.12f));
                    // A flame in the stone, the same on both sides of the joint.
                    tri(stone, n, at_(xm, y0, .008f), at_(in, y0 + .45f * (y1 - y0), .008f), at_(xm, y1 - .1f, .008f), kFlame * 1.55f);
                    tri(stone, n, at_(xm + e * step * .40f, y0 + .1f, .008f), at_(xm + e * step * .30f, y0 + .1f, .008f), at_(xm + e * step * .35f, y1 - .2f, .008f), kFlameDark);
                }
            }
            if (!i) continue;
            // The fin: steel steps, and a lit slot up its nose.
            for (int k = 0; k < 3; ++k) { const float wd = .42f - .11f * (float)k, d = .16f * (float)(k + 1); for (float e : { -1.0f, 1.0f }) facing(m, s.r * e, at_(x0 + e * wd, 1.24f, 0), at_(x0 + e * wd, 1.24f, d), at_(x0 + e * wd, top, d), at_(x0 + e * wd, top, 0), kSteel * .8f); facing(m, n, at_(x0 - wd, 1.24f, d), at_(x0 + wd, 1.24f, d), at_(x0 + wd, top, d), at_(x0 - wd, top, d), k == 1 ? kGold * .8f : kSteel); }
            facing(q.glow, n, at_(x0 - .09f, 2.0f, .50f), at_(x0 + .09f, 2.0f, .50f), at_(x0 + .09f, top - .6f, .50f), at_(x0 - .09f, top - .6f, .50f), kWarm * .55f);
        }
        moulding(m, { s.at(0, 0, lean), s.r, s.n, 0 }, 0, s.len, top, { { 0, 0 }, { .3f, .1f }, { .3f, .3f }, { .6f, .4f }, { .6f, .6f }, { 0, .62f } }, kSteel);
    }
    // End wall: the way to the lifts, a clock in a steel sun over it.
    const Face e = inner(h.p, b, 2);
    holed(stone, e, 0, e.len, 0, b.y1, { { c - 5, c + 5, 0, 4.0f } }, 0, kFlameDark * 1.25f);
    reveal(stone, e, { c - 5, c + 5, 0, 4.0f }, 1.0f, kBlack * 2.4f);
    for (int i = 0; i < 3; ++i) casing(m, e, { c - 5 - .3f * (float)i, c + 5 + .3f * (float)i, 0, 4.0f + .3f * (float)i }, .2f, .30f - .08f * (float)i, i & 1 ? kGold : kSteel);
    const Vec3 hub = e.at(c, 7.6f, .1f);
    for (int i = 0; i < 24; ++i) { const float t = TWO_PI * (float)i / 24.0f; const Vec3 v = e.r * std::cos(t) + kUp * std::sin(t); const float l = i % 2 ? 1.2f : i % 4 ? 1.8f : 2.6f; const Vec3 p = cross(v, e.n) * .13f; tri(m, e.n, hub + v * 1.15f - p, hub + v * 1.15f + p, hub + v * (1.15f + l), i & 1 ? kGold : kSteel); }
    dial(m, q.glow, hub + e.n * .05f, e.r, e.n, 1.05f, kGold);
    for (float d : { -1.0f, 1.0f }) for (int i = 0; i < 5; ++i) bar(m, e, c + d * (6.4f + .5f * (float)i) - .16f, c + d * (6.4f + .5f * (float)i) + .16f, 5.4f, 9.8f - .7f * (float)i, 0, .16f, i & 1 ? kGold : kSteel, 0);
    // Floor and ceiling ray out from the desk toward the street.
    tiles(h, q.of(NySkin::Terrazzo), { b.u0, b.u1, 0, 0, 21.0f, b.v1 + 1 }, .03f, 1.15f, {}, [](int i, int k, int, int) { return (i + k) & 1 ? kSiena : kFlame; });
    rays(h, q.of(NySkin::Terrazzo), { b.u0, b.u1, 0, 0, b.v0, 21.0f }, .03f, true, kMid, 21.0f, 22, [](int s, int k) { return k == 1 ? kBlack * 2.6f : (s + k / 3) % 2 ? kSiena * (k & 1 ? 1.0f : .9f) : k % 3 == 0 ? kOnyx : kFlame * 1.15f; });
    const float cy = top + .62f;
    rays(h, art, { b.u0 + lean, b.u1 - lean, 0, 0, b.v0, b.v1 }, cy, false, kMid, b.v1 - .01f, 30, [](int s, int k) {
        const Vec3 warm = lerp(Vec3(.62f, .40f, .13f), Vec3(.26f, .10f, .05f), clampf((float)k / 8.0f, 0, 1));
        return s % 3 == 0 ? warm * 1.2f : s % 3 == 1 ? warm * .82f : lerp(warm, Vec3(.12f, .20f, .22f), .45f); });
    for (float d : { 0.0f, 1.0f }) flat(h, stone, d > 0 ? b.u1 - lean : b.u0, d > 0 ? b.u1 : b.u0 + lean, b.v0, b.v1, cy, false, kFlameDark);
    // On the ceiling the tower lies full length, and what flew in 1929 round it.
    SimpleMeshData& gm = h.form(kMid, 12).of(NySkin::Metal);
    const float half_[6] = { 1.9f, 1.55f, 1.2f, .85f, .5f, .16f }, upto[6] = { 20.4f, 17.2f, 13.6f, 9.4f, 7.2f, 4.6f };
    float from = 23.0f;
    for (int i = 0; i < 6; ++i) {
        h.s.box(gm, kMid - half_[i], kMid + half_[i], cy - .05f - .01f * (float)i, cy - .02f, upto[i], from, kSteel * (i & 1 ? .75f : 1.0f));
        const int n = 1 + 2 * (int)(half_[i] / .4f);
        for (int k = 0; k < n; ++k) { const float u = kMid - half_[i] + 2 * half_[i] * ((float)k + .5f) / (float)n; h.s.box(gm, u - .05f, u + .05f, cy - .09f - .01f * (float)i, cy - .04f, upto[i] + .15f, from - .15f, i & 1 ? kGold : kBronze); }
        from = upto[i];
    }
    for (int i = 0; i < 4; ++i) {
        const Vec3 o = h.at(kMid + (i & 1 ? 5.2f : -5.0f), cy - .07f, 7.5f + 3.6f * (float)i), d = normalize(-h.p.in + h.p.r * (i & 1 ? .5f : -.4f)), r = cross(kUp, d);
        block(gm, o, d * .95f, kUp * .03f, r * .10f, kSteel * 1.2f); block(gm, o + d * .30f, d * .20f, kUp * .025f, r * 1.25f, kGold); block(gm, o - d * .82f, d * .12f, kUp * .025f, r * .42f, kGold);
    }
    // The desk: a half round of black glass with steel bands.
    for (int i = 0; i < 9; ++i) {
        const float t0 = PI * (float)i / 9.0f, t1 = PI * (float)(i + 1) / 9.0f;
        auto pt = [&](float t, float r) { return h.at(kMid + r * std::cos(t), 0, 21.2f - r * std::sin(t)); };
        SimpleMeshData &s = h.thing(kMid, 21).of(NySkin::Stone), &k = h.thing(kMid, 21).of(NySkin::Metal);
        const Vec3 a = pt(t0, 2.3f), z = pt(t1, 2.3f), ai = pt(t0, 1.65f), zi = pt(t1, 1.65f), o = h.at(kMid, 0, 21.2f), out = (a + z) * .5f - o;
        facing(s, out, a, z, z + kUp * 1.08f, a + kUp * 1.08f, kBlack * 2.4f); facing(s, -out, ai, zi, zi + kUp * 1.08f, ai + kUp * 1.08f, kFlameDark);
        facing(s, kUp, a + kUp * 1.08f, z + kUp * 1.08f, zi + kUp * 1.08f, ai + kUp * 1.08f, kOnyx);
        for (float y : { .25f, .55f, .85f }) facing(k, out, a + out * .012f + kUp * y, z + out * .012f + kUp * y, z + out * .012f + kUp * (y + .07f), a + out * .012f + kUp * (y + .07f), kSteel);
    }
    h.s.solid(kMid - 2.2f, kMid + 2.2f, 0, 1.08f, 19.7f, 21.2f); h.s.solid(kMid - 1.4f, kMid + 1.4f, 0, 1.08f, 18.95f, 19.7f);
    h.place(NyUse::Look, kMid, 0, 17.6f, kToBack, "Lobby desk");
    h.place(NyUse::Look, kMid, 0, 9.5f, kToFront, "The painted ceiling");
    for (float d : { -1.0f, 1.0f }) for (float v : { 8.0f, 16.0f }) {
        const Face s = h.stand(kMid + d * 10.4f, 0, v, d < 0 ? kToRight : kToLeft);
        NyPart& t = h.thing(s.o);
        for (float x : { -.95f, 0.0f, .95f }) { Face u = s; u.o = s.at(x, .03f, 0); chair(t, u, Seat::Club, Vec3(.055f, .13f, .13f)); }
        solidOn(h.s, s, -1.4f, 1.4f, 0, .5f, -.4f, .42f);
        h.place(NyUse::Seat, kMid + d * 9.4f, 0, v, d < 0 ? kToRight : kToLeft, "Lobby chair");
    }
    for (float d : { -1.0f, 1.0f }) for (float v : { 7.5f, 16.5f }) pendant(h, h.at(kMid + d * 5.6f, cy, v), 3.6f, .85f, Light::Tiers, 240);
    h.room({ b.u0, b.u1, 0, cy, 2.0f, b.v1 + .5f }, .28f, .4f, "Castellane lobby");
}

void liftHall(Inside& h, std::vector<Box3>& voids) {
    const Box3& b = kLiftHall;
    NyPart& q = h.form(kMid, 35);
    const Face l = inner(h.p, b, 3), r = inner(h.p, b, 1), far_ = inner(h.p, b, 2);
    const Box3 car = lifts(h, l, 1.6f, 3.9f, 5, 2, 0, LiftArt::Fan);
    lifts(h, r, 1.6f, 3.9f, 5, -1, 0, LiftArt::Fan);
    voids.push_back(car);
    std::vector<Way> ways{ { 0, kMid - 5, kMid + 5, 0, 4.0f }, { 3, car.v0, car.v1, 0, 2.45f } };
    for (int e = 0; e < 2; ++e) for (int i = 0; i < 5; ++i) { if (!e && i == 2) continue; const Vec3 p = inPlan(h.p, (e ? r : l).at(1.6f + 3.9f * (float)i + .75f, 0, 0)); ways.push_back({ e ? 1 : 3, p.z - .75f, p.z + .75f, 0, 2.45f }); }
    Dress d; d.skin = NySkin::Stone; d.dadoSkin = NySkin::Stone; d.wall = kFlame * 1.1f; d.dadoCol = kBlack * 2.4f; d.dado = .5f; d.trim = kSteel; d.crown = .3f; d.skirt = 0;
    walls(h, q, b, ways, d);
    cove(h, q, b, 4.2f, 2, 1.6f, .28f, kOnyx * .9f, kOnyx * 1.1f, kSteel);
    rays(h, q.of(NySkin::Stone), b, .03f, true, kMid, b.v1 - .01f, 26, [](int s, int k) { return k % 4 == 1 ? kBlack * 2.6f : s & 1 ? kSiena : k & 1 ? kFlame * 1.15f : kOnyx; });
    for (const Face* f : { &l, &r }) for (int i = 0; i < 4; ++i) {   // between the doors, fans of glass
        const float x = 1.6f + 3.9f * (float)i + 2.7f;
        NyPart& p = h.thing(f->at(x, 0, 0));
        for (int k = 0; k < 7; ++k) { const float t = PI * (.12f + .76f * (float)k / 6.0f); const Vec3 v = f->r * std::cos(t) + kUp * std::sin(t); block(k & 1 ? p.of(NySkin::Brushed) : p.glow, f->at(x, 1.95f, .07f) + v * .36f, v * .27f, cross(v, f->n) * .06f, f->n * .035f, k & 1 ? kSteel : kWarm * .6f); }
        rod(p.of(NySkin::Brushed), f->at(x, 1.95f, 0), f->at(x, 1.95f, .14f), .13f, .11f, kSteel, 12);
    }
    // The end wall is one picture in fourteen woods: herons rising out of reeds.
    SimpleMeshData& w = q.of(NySkin::Wood);
    const float c = .5f * far_.len;
    panel(w, far_, c - 8, c + 8, .5f, 4.0f, .03f, Vec3(.20f, .09f, .04f));
    casing(q.of(NySkin::Brushed), far_, { c - 8, c + 8, .5f, 4.0f }, .14f, .08f, kSteel);
    for (int i = 0; i < 46; ++i) { const float x = c - 7.8f + 15.6f * h.s.rnd(), t = .5f + .9f + 1.3f * h.s.rnd(), lean = .5f * (h.s.rnd() - .5f); tri(w, far_.n, far_.at(x - .06f, .52f, .04f), far_.at(x + .06f, .52f, .04f), far_.at(clampf(x + lean, c - 7.9f, c + 7.9f), t, .04f), i % 3 ? Vec3(.46f, .28f, .11f) : Vec3(.58f, .42f, .20f)); }
    for (int i = 0; i < 5; ++i) {
        const float s = 1.0f - .1f * (float)(i % 3);
        const Vec3 o = far_.at(c - 5.8f + 2.9f * (float)i, 2.1f + .32f * (float)i - .5f * (float)(i % 2), .05f), x = far_.r, col = i & 1 ? Vec3(.62f, .52f, .34f) : kLinen;
        tri(w, far_.n, o - x * .55f * s, o + x * .6f * s + kUp * .10f, o + kUp * .16f * s, col);                                   // body, neck, two wings, legs
        tri(w, far_.n, o + x * .5f * s + kUp * .06f, o + x * 1.15f * s + kUp * .42f, o + x * .55f * s + kUp * .16f, col * .9f); tri(w, far_.n, o + x * 1.1f * s + kUp * .38f, o + x * 1.42f * s + kUp * .36f, o + x * 1.12f * s + kUp * .45f, Vec3(.60f, .36f, .10f));
        tri(w, far_.n, o - x * .25f * s, o + x * .30f * s + kUp * .05f, o - x * .55f * s + kUp * 1.25f * s, col * .85f); tri(w, far_.n, o - x * .05f * s + kUp * .06f, o + x * .38f * s + kUp * .08f, o + x * .25f * s + kUp * 1.35f * s, col);
        tri(w, far_.n, o - x * .5f * s, o - x * 1.35f * s - kUp * .20f, o - x * .5f * s + kUp * .03f, Vec3(.11f, .045f, .02f));
    }
    h.place(NyUse::Look, kMid, 0, b.v1 - 1.6f, kToBack, "Herons in fourteen woods");
    const Vec3 at_ = inPlan(h.p, l.at(1.6f + 7.8f + .75f, 0, -1.0f));
    h.lift(at_.x, 0, at_.z, kToRight, kMid, kClubY, kShaft.v0 + 1.0f, "Cumulus Club, 40th floor");
    print(q.of(NySkin::GoldLeaf), l, 1.6f + 7.8f + .75f - .5f * textWidth("CUMULUS CLUB", .20f), 3.3f, .20f, "CUMULUS CLUB", .05f, kGold);
    // One long bench in the middle, a post with the building's mail chute at its end.
    pew(h, kMid, 0, 35.5f, kToRight, 6.6f, kWalnut * 1.8f);
    for (float v : { 29.0f, 35.0f, 41.0f }) for (float e : { -1.0f, 1.0f }) pendant(h, h.at(kMid + e * 7.6f, 4.75f, v), .75f, .42f, Light::Dish, e * (v - 35) >= 0 ? 160.0f : 0.0f);
    h.room({ b.u0 - 2, b.u1, 0, b.y1, 24.5f, b.v1 }, .18f, .55f, "Castellane lifts");
}

// -------------------------------------------------------------------- club ---
void piano(Inside& h, const Face& f) {                              // the player sits on the near side, facing d
    NyPart& q = h.thing(f.o);
    SimpleMeshData &w = q.of(NySkin::Wood), &p = q.of(NySkin::Plaster), &m = q.of(NySkin::Metal);
    const Vec3 black(.022f, .021f, .022f);
    // The case in plan: straight on the bass side, the bent side on the other.
    const float line[10][2] = { { -.75f, 0 }, { .75f, 0 }, { .75f, .75f }, { .70f, 1.0f }, { .48f, 1.25f }, { .22f, 1.45f }, { .06f, 1.72f }, { -.10f, 2.0f }, { -.40f, 2.12f }, { -.75f, 2.0f } };
    for (int i = 0; i < 10; ++i) {
        const float *a = line[i], *b = line[(i + 1) % 10];
        facing(w, f.r * (b[1] - a[1]) - f.n * (b[0] - a[0]), f.at(a[0], .62f, a[1]), f.at(b[0], .62f, b[1]), f.at(b[0], .96f, b[1]), f.at(a[0], .96f, a[1]), black * 1.6f);
        tri(w, kUp, f.at(-.2f, .90f, .9f), f.at(a[0], .90f, a[1]), f.at(b[0], .90f, b[1]), kGold * .6f);
        tri(w, -kUp, f.at(-.2f, .62f, .9f), f.at(a[0], .62f, a[1]), f.at(b[0], .62f, b[1]), black);
        if (i == 0) continue;                                      // the lid stands up on its prop, hinged on the bass side
        auto lid = [&](const float* t) { const float d = t[0] + .75f; return f.at(-.75f + d * .82f, .97f + d * .57f, t[1]); };
        const Vec3 o = f.at(-.75f + .55f * .82f, .97f + .55f * .57f, .9f);
        tri(w, f.r * -.57f + kUp * .82f, o, lid(a), lid(b), black * 1.8f); tri(w, f.r * .57f - kUp * .82f, o, lid(a), lid(b), black * 2.4f);
    }
    beam(w, f.at(.60f, .92f, .8f), f.at(.32f, 1.58f, .8f), .012f, black);
    crate(w, f, -.75f, .75f, .60f, .74f, -.32f, .02f, black * 1.6f, 0);
    panel(p, { f.at(0, 0, 0), f.r, f.n, 0 }, -.62f, .62f, .741f, .741f + .001f, -.1f, kLinen);
    facing(p, kUp, f.at(-.62f, .745f, -.30f), f.at(.62f, .745f, -.30f), f.at(.62f, .745f, -.10f), f.at(-.62f, .745f, -.10f), kLinen);
    for (int i = 0; i < 25; ++i) if (i % 7 != 2 && i % 7 != 6) block(p, f.at(-.59f + .048f * (float)i, .752f, -.16f), f.r * .010f, kUp * .008f, f.n * .055f, black);
    block(w, f.at(0, 1.06f, .10f), f.r * .32f, kUp * .12f + f.n * .04f, f.n * .008f, black * 2); block(p, f.at(0, 1.07f, .075f), f.r * .14f, kUp * .10f + f.n * .033f, f.n * .003f, kLinen);
    for (const auto& t : { Pt{ -.6f, .1f }, Pt{ .6f, .1f }, Pt{ -.4f, 1.8f } }) { rod(w, f.at(t.d, .06f, t.y), f.at(t.d, .62f, t.y), .04f, .065f, black * 1.6f, 8); rod(m, f.at(t.d, 0, t.y), f.at(t.d, .06f, t.y), .035f, .035f, kBrass, 8); }
    crate(p, f, -.42f, .42f, .44f, .52f, -1.0f, -.66f, black * 2, 0);
    for (float x : { -.36f, .36f }) for (float d : { -.94f, -.72f }) beam(w, f.at(x, 0, d), f.at(x, .44f, d), .022f, black);
    solidOn(h.s, f, -.75f, .75f, 0, 1.0f, -.32f, 1.95f);
}
void club(Inside& h) {
    const Box3 &b = kClub, &c = kShaft;
    const float y = kClubY, cv = 31, ring = 4.9f, rim = y + .32f;
    NyPart& q = h.form(kMid, cv);
    SimpleMeshData &m = q.of(NySkin::Metal), &stone = q.of(NySkin::Stone), &pl = q.of(NySkin::Plaster);
    Grid g;
    g.bay = 2.9f; g.pier = .9f; g.panes = 1; g.sill = .95f; g.head = .5f;
    for (int w = 0; w < 4; ++w) {
        const Face f = inner(h.p, b, w);
        lining(pl, m, f, -.5f, f.len + .5f, y, 176.0f, 4, g, .1f, Vec3(.13f, .17f, .24f), kSteel);
        for (int i = 0; i <= 10; ++i) {                            // a steel reed up every pier to a sprung bracket
            const float x = -.5f + 2.91f * (float)i + .45f;
            if (i == 0 || i == 10) continue;
            bar(m, f, x - .12f, x + .12f, rim, b.y1 - 1.6f, 0, .12f, kSteel, kNoFoot | kNoTop);
            for (int k = 0; k < 4; ++k) block(i & 1 ? m : q.glow, f.at(x, b.y1 - 1.5f + .25f * (float)k, .16f + .13f * (float)k), f.r * (.16f + .10f * (float)k), kUp * .09f, f.n * (.10f + .10f * (float)k), i & 1 ? kSteel : kWarm * .4f);
        }
    }
    // A sky inside: bands of cloud climbing to a disc of light.
    cove(h, q, b, b.y1 - 1.3f, 4, 2.0f, .30f, Vec3(.20f, .28f, .38f), kNightBlue * 1.5f, kSteel);
    for (int i = 0; i < 14; ++i) { const float a = TWO_PI * h.s.rnd(), r = 1.6f + 4.0f * h.s.rnd(); const Vec3 o = h.at(kMid + r * std::cos(a), b.y1 - .16f, cv + r * std::sin(a)); const float s = .05f + .05f * h.s.rnd(); tri(q.glow, -kUp, o - h.p.r * s, o + h.p.r * s, o + h.p.in * (1.6f * s), Vec3(.75f, .74f, .62f)); }
    // The floor in the middle is for dancing; round it, two steps up, the tables.
    const Box3 in{ b.u0 + ring, b.u1 - ring, 0, 0, b.v0 + ring, b.v1 - ring };
    for (const NyRect& r : nyWithout({ b.u0, b.v0, b.u1, b.v1 }, { { in.u0, in.v0, in.u1, in.v1 } })) h.s.solid(r.x0, r.x1, y - .1f, rim, r.z0, r.z1, Surface::Wood);
    const Box3 stepped{ in.u0 + .36f, in.u1 - .36f, 0, 0, in.v0 + .36f, in.v1 - .36f };
    for (const NyRect& r : nyWithout({ in.u0, in.v0, in.u1, in.v1 }, { { stepped.u0, stepped.v0, stepped.u1, stepped.v1 } })) { h.s.solid(r.x0, r.x1, y - .1f, y + .16f, r.z0, r.z1, Surface::Wood); flat(h, stone, r.x0, r.x1, r.z0, r.z1, y + .165f, true, kBlack * 2.6f); }
    for (int w = 0; w < 4; ++w) { const Face a = inner(h.p, in, w), z = inner(h.p, stepped, w); panel(stone, a, 0, a.len, y + .16f, rim, 0, kOnyx); panel(stone, z, 0, z.len, y, y + .16f, 0, kOnyx); bar(m, a, 0, a.len, rim - .03f, rim + .01f, 0, .03f, kSteel, 0); panel(q.glow, a, 0, a.len, y + .20f, y + .26f, .006f, kWarm * .35f); }
    tiles(h, q.of(NySkin::Carpet), b, rim + .015f, 1.0f, { in }, [](int i, int k, int, int) { return (i + k) % 4 == 0 ? Vec3(.16f, .21f, .30f) : (i - k + 60) % 4 == 0 ? Vec3(.30f, .24f, .12f) : Vec3(.075f, .105f, .17f); });
    tiles(h, q.of(NySkin::Varnished), stepped, y + .03f, .84f, { { c.u0, c.u1, 0, 0, c.v0, c.v1 } }, [](int i, int k, int nu, int nv) { const float r = std::fabs((float)i - .5f * (float)(nu - 1)) + std::fabs((float)k - .5f * (float)(nv - 1)); return (int)(r + .5f) % 3 == 0 ? kWalnut * 1.6f : (int)(r + .5f) % 3 == 1 ? kOak * 1.3f : kOak * .8f; });
    // Lifts, and on the back of their shaft the bar.
    const Face f = h.p.front(c.u0, c.u1, c.v0);
    const Box3 car = lifts(h, f, 3.15f, 2.3f, 1, 0, y, LiftArt::Fan);
    mass(h.s, c, { car });
    holed(stone, f, 0, f.len, y, c.y1, { { 3.15f, 4.65f, y, y + 2.45f } }, 0, kFlame);
    for (float x : { 1.4f, 6.4f }) { sconce(h, f, x, y + 1.9f, 1.3f, Light::Tiers); for (float d : { -.75f, .75f }) bar(m, f, x + d - .05f, x + d + .05f, y, c.y1, 0, .07f, kSteel, kNoFoot | kNoTop); }
    for (int w = 1; w < 4; ++w) { const Face s = h.p.wall(w, c.u0, c.u1, c.v0, c.v1); panel(stone, s, 0, s.len, y, c.y1, 0, kFlame); if (w & 1) { painting(h, s, .5f * s.len, y + .9f, 3.4f, 1.9f, w == 1 ? Picture::Harbour : Picture::Discs, kSteel); for (float x : { .25f, s.len - .37f }) bar(m, s, x, x + .12f, y, c.y1 - .5f, 0, .07f, kSteel, kNoFoot | kNoTop); } }
    band(m, h.p, c.u0, c.u1, c.v0, c.v1, c.y1 - .5f, { { 0, 0 }, { .14f, .1f }, { .14f, .2f }, { .28f, .25f }, { .28f, .4f }, { .1f, .5f }, { -.4f, .5f } }, kSteel);
    h.s.box(stone, c.u0, c.u1, c.y1 - .02f, c.y1, c.v0, c.v1, kBlack * 2);
    Face back = h.p.back(c.u0, c.u1, c.v1); back.o.y = y;
    panel(q.glow, back, .5f, back.len - .5f, 1.15f, 2.9f, .012f, Vec3(.34f, .24f, .10f));
    for (int i = 0; i < 3; ++i) { bar(h.thing(back.o).of(NySkin::Brushed), back, .5f, back.len - .5f, 1.15f + .55f * (float)i, 1.18f + .55f * (float)i, .02f, .34f, kSteel, 0); for (int k = 0; k < 20; ++k) if (h.s.rnd() < .85f) lathe(h.thing(back.o).of(NySkin::Brushed), back.at(.75f + .33f * (float)k, 1.18f + .55f * (float)i, .19f), { { .045f, 0 }, { .045f, .18f + .06f * (float)(k % 3 == 0) }, { .014f, .26f }, { .014f, .33f } }, k % 4 == 0 ? Vec3(.32f, .16f, .04f) : k % 4 == 1 ? Vec3(.06f, .16f, .08f) : k % 4 == 2 ? Vec3(.42f, .44f, .42f) : Vec3(.30f, .05f, .03f), 5); }
    crate(h.thing(back.o).of(NySkin::Varnished), back, .3f, back.len - .3f, 0, .95f, .02f, .42f, kWalnut);
    sign(h, back.moved(0, .30f), .5f * back.len, 2.62f, .30f, "CUMULUS", kBlack * 1.6f, kGold, true);
    const Face t{ back.at(.5f * back.len, 0, 1.75f), back.r, back.n, 0 };
    counter(h, t, -4.2f, 4.2f, 1.1f, .6f, NySkin::Stone, kNightBlue * 1.6f, kOnyx, 0);
    for (int i = 0; i < 20; ++i) bar(i & 1 ? h.thing(t.o).of(NySkin::Brushed) : h.thing(t.o).glow, t, -4.1f + .42f * (float)i, -3.95f + .42f * (float)i, .16f, 1.0f, 0, .03f, i & 1 ? kSteel : kWarm * .25f, 0);
    for (int i = 0; i < 7; ++i) chair(h.thing(t.o), { t.at(-3.6f + 1.2f * (float)i, .03f, .6f), t.r, -t.n, 0 }, Seat::Stool, kFlame);
    till(h.thing(t.o), t, 3.4f, 1.1f, -.3f);
    // Tables for two and four by the glass, each with its lamp.
    for (int i = 0; i < 20; ++i) {
        const int side = i / 5;
        const Face w = inner(h.p, b, side);
        const float x = 3.0f + 5.75f * (float)(i % 5);
        if (side % 2 == 0 ? false : i % 5 == 0 || i % 5 == 4) continue;   // the corners belong to the other walls
        const Vec3 o = w.at(x, rim + .015f, 1.9f), uv = inPlan(h.p, o);
        NyPart& p = h.thing(o);
        roundTable(p, o, .46f, kLinen, true);
        lathe(p.of(NySkin::Brushed), o + kUp * .75f, { { .06f, 0 }, { .02f, .03f }, { .02f, .20f } }, kSteel, 6); lathe(p.glow, o + kUp * .93f, { { .10f, 0 }, { .05f, .12f } }, kWarm * .5f, 8);
        h.s.out.solid(o + kUp * .37f, Vec3(.40f, .38f, .40f), Surface::Wood);
        for (int k = 0; k < (i & 1 ? 2 : 3); ++k) { Face s = h.stand(uv.x, o.y, uv.z, std::atan2(dot(w.r, h.p.r), dot(w.r, -h.p.in)) + (k == 0 ? 0 : k == 1 ? PI : .5f * PI)); s.o = s.at(0, 0, -.95f); chair(p, s, Seat::Club, k & 1 ? Vec3(.28f, .055f, .05f) : Vec3(.07f, .13f, .16f)); }
    }
    // The band's corner: a grand piano, a microphone, two stands with the club's badge.
    piano(h, h.stand(in.u1 - 2.6f, y + .03f, in.v1 - 3.4f, kToBack + .5f * PI));
    const Vec3 mic = h.at(in.u1 - 6.2f, y + .03f, in.v1 - 2.2f);
    lathe(h.thing(mic).of(NySkin::Brushed), mic, { { .16f, 0 }, { .15f, .03f }, { .014f, .05f }, { .012f, 1.5f }, { .05f, 1.52f }, { .05f, 1.64f }, { 0, 1.67f } }, kSteel, 10);
    for (int i = 0; i < 2; ++i) { const Face s = h.stand(in.u1 - 8.0f - 1.5f * (float)i, y + .03f, in.v1 - 1.4f, kToFront); NyPart& p = h.thing(s.o); crate(p.of(NySkin::Plaster), s, -.45f, .45f, 0, .85f, -.05f, .05f, kNightBlue * 1.8f); rod(p.of(NySkin::Metal), s.at(0, .5f, .05f), s.at(0, .5f, .07f), .22f, .22f, kGold, 14); Face r = s; r.o = s.at(0, 0, -.7f); chair(p, r, Seat::Slat, kBlack * 3); solidOn(h.s, s, -.45f, .45f, 0, .85f, -.1f, .1f); }
    pendant(h, h.at(kMid, b.y1 - .1f, 34.6f), 4.4f, 1.5f, Light::Sputnik, 240);
    for (float e : { -1.0f, 1.0f }) { pendant(h, h.at(kMid + e * 9.4f, b.y1 - .8f, 25), 4.6f, .9f, Light::Tiers, 190); pendant(h, h.at(kMid + e * 9.4f, b.y1 - .8f, 38), 4.6f, .9f, Light::Tiers, 190); }
    for (float u : { b.u0 + .9f, b.u1 - .9f }) for (float v : { b.v0 + .9f, b.v1 - .9f }) palm(h, u, rim, v, 2.1f, kBlack * 3);
    const Vec3 to = inPlan(h.p, inner(h.p, kLiftHall, 3).at(1.6f + 7.8f + .75f, 0, -1.0f));
    h.lift(kMid, y, c.v0 + 1.0f, kToFront, to.x, 0, to.z, "Down to the street");
    h.place(NyUse::Shop, kMid, y, back.o.z * 0 + c.v1 + 2.95f, kToFront, "Cumulus bar", (int)ShopKind::Bar);
    h.place(NyUse::Look, kMid, rim, b.v0 + .8f, kToFront, "The river, from the club");
    h.place(NyUse::Seat, kMid + 4.4f, rim, b.v0 + 3.2f, kToFront, "Club table");
    h.room({ b.u0 - .4f, b.u1 + .4f, y, b.y1, b.v0 - .4f, b.v1 + .4f }, .20f, .65f, "Cumulus Club");
}
}

void crownHalls(Site& s) {
    Inside h(s, 45, 60), hall(s, 26, 36), top(s, 34, 40);
    std::vector<Box3> voids{ kHall, kLiftHall, { kMid - 5, kMid + 5, 0, 4.0f, 23.5f, 25.5f } };
    for (int i = 0; i < 3; ++i) { const float u = kMid + 3.2f * (float)(i - 1); voids.push_back({ u - 1.55f, u + 1.55f, 0, 3.0f, 1.5f, 3.0f }); }
    lobby(h);
    liftHall(hall, voids);
    mass(s, { .6f, 62.4f, 0, 27.5f, 2.2f, 62 }, voids);
    for (float u : { .6f, kMid + 5.6f }) s.solid(u, u + 25.3f, 0, 27.5f, .6f, 2.2f);
    mass(s, { 16.5f, 46.5f, kClubY, 176, 16, 46 }, { kClub });
    club(top);
}

} } // namespace pm::nya
