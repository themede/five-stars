// Thorne Plaza: 1958. Forty floors of bronze and glass on stilts, set back from
// the avenue behind a granite terrace with a pool, honey locusts and a steel
// sculpture painted red. Behind the slab a restaurant pavilion, a sunk-in court
// of birches, a lower block of the same firm and its loading bays.
// Front (u) on the avenue, 60 m, looking east.
#include "NyLandmarksA.h"
#include "NyLandmarksAKit.h"
#include "NyHallsA.h"
#include "NyHallsAKit.h"
#include <algorithm>
#include <functional>

namespace pm { namespace nya {
using namespace nymesh;
namespace {

const float kDeck = .45f;                           // the terrace, three steps up
const Vec3 kPink(.40f, .36f, .33f), kDarkBronze(.10f, .070f, .042f), kTravertine(.60f, .54f, .43f), kRed(.62f, .055f, .025f);

// Glass from floor to floor with bronze I-beams outside it. Rooms are lit in
// runs, as open offices are.
void curtain(Site& s, const Face& f, float x0, float x1, float y0, float y1, int floors, float bay, const Vec3& frame, float lit) {
    const int n = std::max(1, (int)std::lround((x1 - x0) / bay));
    const float step = (x1 - x0) / (float)n, fh = (y1 - y0) / (float)floors, band_ = .95f;
    SimpleMeshData& metal = s.of(NySkin::Metal);
    for (int k = 0; k < floors; ++k) {
        const float y = y0 + fh * (float)k;
        bar(metal, f, x0, x1, y, y + band_, -.10f, 0, frame * .8f, kNoEnds | (k ? 0u : (unsigned)kNoFoot));
        bool on = s.rnd() < lit;
        for (int i = 0; i < n; ++i) {
            if (s.rnd() < .22f) on = s.rnd() < lit;
            const float a = x0 + step * (float)i, w = .8f + .5f * s.rnd();
            // A blind drawn part of the way down some of them.
            const float blind = !on && s.rnd() < .25f ? (.2f + .5f * s.rnd()) * (fh - band_) : 0.0f;
            panel(on ? s.body.glow : metal, f, a, a + step, y + band_, y + fh - blind, -.10f, on ? kRoomCool * (1.3f * w) : Vec3(.055f, .052f, .046f) * w);
            if (blind > 0) panel(metal, f, a, a + step, y + fh - blind, y + fh, -.10f, Vec3(.24f, .22f, .18f) * w);
        }
    }
    for (int i = 0; i <= n; ++i) {
        const float x = x0 + step * (float)i;
        bar(metal, f, x - .035f, x + .035f, y0, y1, -.10f, .16f, frame, kNoTop | kNoFoot);
        // The outer flange, which is what catches the sun.
        bar(metal, f, x - .085f, x + .085f, y0 - .12f, y1 + .12f, .16f, .20f, frame * 1.35f, kNoTop | kNoFoot);
    }
    for (int i = 0; i < n; ++i) {                    // window heads and sills, for those who stand under them
        const float x = x0 + step * (float)i;
        SimpleMeshData& m = s.fine.at(f.at(x, 0, 0)).of(NySkin::Metal);
        for (int k = 0; k < std::min(floors, 12); ++k) {
            const float y = y0 + fh * (float)k;
            bar(m, f, x + .035f, x + step - .035f, y + band_, y + band_ + .06f, -.10f, .05f, frame, kNoEnds);
            panel(m, f, x + .30f, x + step - .30f, y + .12f, y + .30f, .012f, kBlack);
        }
    }
}

// Glass that turns: a drum with four wings in it.
void revolving(Site& s, const Vec3& c, float r, float y, float high, const Vec3& frame) {
    NyPart& q = s.small.at(c);
    SimpleMeshData& m = q.of(NySkin::Metal);
    const Vec3 up(0, 1, 0), b = c + up * y;
    lathe(m, b, { { r, high }, { r + .06f, high + .02f }, { r + .06f, high + .32f }, { 0, high + .32f } }, frame, 24);
    facing(q.glow, -up, b + Vec3(-.3f, high - .01f, -.3f), b + Vec3(.3f, high - .01f, -.3f), b + Vec3(.3f, high - .01f, .3f), b + Vec3(-.3f, high - .01f, .3f), kWarm * .4f);
    for (int i = 0; i < 4; ++i) {
        const float a = PI * (.12f + .5f * (float)i);
        const Vec3 d(std::sin(a), 0, std::cos(a)), n = cross(up, d), o = b + d * (r - .1f);
        beam(m, o, o + up * high, .035f, frame);
        for (float h : { .15f, 1.05f, high - .1f }) beam(m, b + up * h, o + up * h, .03f, h > 1 && h < 1.2f ? kSteel : frame);
        for (float e : { -1.0f, 1.0f }) facing(q.glow, n * e, b + d * .05f + up * .2f + n * (.01f * e), o + up * .2f + n * (.01f * e), o + up * (high - .15f) + n * (.01f * e), b + d * .05f + up * (high - .15f) + n * (.01f * e), kRoom * 1.8f);
        const Vec3 p0(std::sin(a + .5f), 0, std::cos(a + .5f));
        beam(m, b + p0 * r, b + p0 * r + up * high, .05f, frame);
    }
    rod(m, b, b + up * high, .05f, .05f, frame, 8);
}

void slab(Site& s, float w) {
    const Plan& p = s.plan;
    const Vec3 up(0, 1, 0);
    SimpleMeshData &metal = s.of(NySkin::Metal), &stone = s.of(NySkin::Stone);
    const float u0 = 8, u1 = w - 8, v0 = 40, v1 = 66, first = 8.6f, last = 154.6f, top = 160.4f;
    for (int i = 0; i < 4; ++i) {
        const Face f = p.wall(i, u0, u1, v0, v1);
        curtain(s, f, .45f, f.len - .45f, first + .9f, last, 40, 1.52f, kBronze, .34f);
        for (float x : { 0.0f, f.len - .45f }) bar(metal, f, x, x + .45f, first, top, -.3f, .06f, kDarkBronze, kNoTop | kNoFoot);
        bar(metal, f, .45f, f.len - .45f, first, first + .9f, -.3f, .10f, kDarkBronze, kNoEnds);
        // Machines at the top behind louvres.
        panel(metal, f, .45f, f.len - .45f, last, top, -.35f, kBlack);
        for (int k = 0; k < 14; ++k) bar(metal, f, .45f, f.len - .45f, last + .1f + .41f * (float)k, last + .30f + .41f * (float)k, -.35f, -.02f, kDarkBronze * 1.3f, kNoEnds);
        const int n = (int)std::lround(f.len / 1.52f);
        for (int k = 0; k <= n; ++k) { const float x = .45f + (f.len - .9f) * (float)k / (float)n; bar(metal, f, x - .06f, x + .06f, last, top, -.02f, .18f, kBronze, kNoTop | kNoFoot); }
        bar(metal, f, 0, f.len, top, top + .7f, -.3f, .12f, kDarkBronze);
    }
    roof(s, u0, u1, v0, v1, top + .1f, 0, kDarkBronze);
    roofPlant(s, u0 + 3, u1 - 3, v0 + 2, v1 - 2, top + .1f, 8, false);
    // The spine with the lifts and stairs in it, marble without a window.
    const float a = 16, b = w - 16, v2 = 77;
    for (const Face& f : { p.right(b, v1, v2), p.back(a, b, v2), p.left(a, v1, v2) }) {
        const int n = (int)std::lround(f.len / 3.0f);
        for (int i = 0; i < n; ++i) {
            const float x = f.len * (float)i / (float)n, e = f.len * (float)(i + 1) / (float)n;
            for (int k = 0; k < 20; ++k) {
                const Vec3 col = Vec3(.17f, .23f, .20f) * (.85f + .3f * s.rnd());
                if (k || i != 4 || f.len < 20) { panel(stone, f, x, e, 8.2f * (float)k, 8.2f * (float)(k + 1), 0, col); continue; }
                // The back door of the exhibition room.
                holed(stone, f, x, e, 0, 8.2f, { { x + .2f, e - .2f, kDeck, 3.1f } }, 0, col);
                openDoors(s, f, x + .2f, e - .2f, kDeck, 3.1f, -.2f, kBronze);
            }
            bar(metal, f, x - .05f, x + .05f, 0, 164, 0, .10f, kDarkBronze, kNoTop | kNoFoot);
        }
    }
    roof(s, a, b, v1, v2, 163.4f, .6f, kDarkBronze, NySkin::Metal);
    s.box(stone, a, b, top, 163.4f, v1 - .3f, v1, Vec3(.17f, .23f, .20f));
    s.solid(u0, u1, first, top, v0, v1);
    // Stilts, the soffit over them with its grid of lights, the lobby set in.
    const float lift = kDeck;
    for (int i = 0; i < 6; ++i) for (int k = 0; k < 4; ++k) {
        if (k == 1 || k == 2) { if (i > 0 && i < 5) continue; }
        const float u = u0 + .7f + (u1 - u0 - 1.4f) * (float)i / 5.0f, v = v0 + .7f + (v1 - v0 - 1.4f) * (float)k / 3.0f;
        s.box(metal, u - .5f, u + .5f, lift, first, v - .5f, v + .5f, kBronze);
        for (float e : { -.52f, .52f }) { s.box(s.fine.at(p.at(u, 0, v)).of(NySkin::Metal), u - .06f, u + .06f, lift, first, v + e - .03f, v + e + .03f, kDarkBronze); s.box(s.fine.at(p.at(u, 0, v)).of(NySkin::Metal), u + e - .03f, u + e + .03f, lift, first, v - .06f, v + .06f, kDarkBronze); }
        s.solid(u - .5f, u + .5f, 0, first, v - .5f, v + .5f, Surface::Metal);
    }
    facing(stone, -up, p.at(u0, first, v0), p.at(u1, first, v0), p.at(u1, first, v1), p.at(u0, first, v1), kTravertine);
    for (int i = 0; i < 18; ++i) for (int k = 0; k < 11; ++k) {
        const float u = u0 + (u1 - u0) * ((float)i + .5f) / 18.0f, v = v0 + (v1 - v0) * ((float)k + .5f) / 11.0f;
        if (u > u0 + 4 && u < u1 - 4 && v > v0 + 4 && v < v1 - 4) continue;
        facing(s.fine.at(p.at(u, 0, v)).glow, -up, p.at(u - .22f, first - .02f, v - .22f), p.at(u + .22f, first - .02f, v - .22f), p.at(u + .22f, first - .02f, v + .22f), p.at(u - .22f, first - .02f, v + .22f), kWarm * .5f);
    }
    const float l0 = u0 + 4.2f, l1 = u1 - 4.2f, m0 = v0 + 4.4f, m1 = v1;
    const float way0 = .5f * w - l0;
    const std::vector<Gap> ways{ { way0 - 3.25f, way0 - 1.35f, lift, 3.7f }, { way0 + 1.35f, way0 + 3.25f, lift, 3.7f } };
    for (int i = 0; i < 4; ++i) {
        if (i == 2) continue;
        const Face f = p.wall(i, l0, l1, m0, m1);
        const int n = (int)std::lround(f.len / 3.0f);
        for (int k = 0; k < n; ++k) {
            const float x = f.len * (float)k / (float)n, e = f.len * (float)(k + 1) / (float)n;
            // Between the sheets of glass, the travertine of the lift halls inside.
            const bool solid_ = i == 0 ? k == 2 || k == n - 3 : k == n - 2 || k == n - 3;
            if (solid_) panel(stone, f, x + .06f, e - .06f, lift, first, 0, kTravertine);
            else holed(s.body.glow, f, x + .06f, e - .06f, lift, first, i ? std::vector<Gap>{} : ways, 0, kRoom * 2.4f);
            bar(metal, f, x - .06f, x + .06f, !i && (k == 5 || k == 7) ? 3.7f : lift, first, 0, .14f, kBronze, kNoTop | kNoFoot);
        }
        for (const Gap& q : spans(0, f.len, lift + .1f, i ? std::vector<Gap>{} : ways)) bar(metal, f, q.x0, q.x1, lift, lift + .18f, 0, .12f, kBronze);
        if (i) bar(metal, f, 0, f.len, 3.6f, 3.7f, 0, .10f, kBronze, kNoEnds);
    }
    // The way in: three revolving doors under a thin sheet of bronze.
    const float mid = .5f * w;
    const Face f = p.front(l0, l1, m0);
    const float c = mid - l0;
    bar(metal, f, c - 8.4f, c + 8.4f, 3.7f, 4.1f, 0, 11.5f, kDarkBronze);
    bar(s.fine.at(f.at(c, 0, 0)).of(NySkin::Bronze), f, c - 8.5f, c + 8.5f, 4.1f, 4.18f, 0, 11.6f, kBronze);
    for (int i = 0; i < 6; ++i) for (int k = 0; k < 4; ++k) {
        const float x = c - 7 + 2.8f * (float)i, d = 1.5f + 2.7f * (float)k;
        facing(s.small.at(f.at(x, 0, d)).glow, -up, f.at(x - .15f, 3.68f, d - .15f), f.at(x + .15f, 3.68f, d - .15f), f.at(x + .15f, 3.68f, d + .15f), f.at(x - .15f, 3.68f, d + .15f), kWarm * .8f);
    }
    for (float x : { c - 7.4f, c + 7.4f }) { bar(metal, f, x - .14f, x + .14f, lift, 3.7f, 10.0f, 10.28f, kBronze, kNoTop | kNoFoot); facing(metal, -f.n, f.at(x - .14f, lift, 10), f.at(x + .14f, lift, 10), f.at(x + .14f, 3.7f, 10), f.at(x - .14f, 3.7f, 10), kBronze); s.solid(l0 + x - .14f, l0 + x + .14f, 0, 3.7f, m0 - 10.28f, m0 - 10, Surface::Metal); }
    for (float x : { c - 4.6f, c, c + 4.6f }) { revolving(s, f.at(x, 0, 1.0f), 1.05f, lift, 2.35f, kBronze); s.solid(l0 + x - .8f, l0 + x + .8f, 0, 2.8f, m0 - 1.8f, m0); }
    for (float x : { c - 2.3f, c + 2.3f }) openDoors(s, f, x - .95f, x + .95f, lift, 3.7f, .06f, kBronze);
    letters(s.fine.at(f.at(c, 0, 11)).of(NySkin::Enamel), f, c, 4.3f, .75f, "THORNE PLAZA", 11.45f, kBlack);
    for (float x : { c - 4.6f, c + 4.6f }) s.lamp(f.at(x, 3.5f, 5.0f), 280, 18);
    for (float u : { u0 + 2.2f, u1 - 2.2f }) for (float v : { v0 + 5, v1 - 5 }) s.lamp(p.at(u, first - .3f, v), 330, 20);
}

// A bent steel plate: a strip that follows a curve, `wide` across, tapering.
void ribbon(SimpleMeshData& m, const std::function<Vec3(float)>& path, const std::function<Vec3(float)>& across, float thick, const Vec3& col, int seg) {
    const size_t from = m.verts.size();
    Vec3 last[4];
    for (int i = 0; i <= seg; ++i) {
        const float t = (float)i / (float)seg, h = .5f / (float)seg;
        const Vec3 c = path(t), dir = normalize(path(std::min(1.0f, t + h)) - path(std::max(0.0f, t - h))), a = across(t), n = normalizeSafe(cross(dir, a), Vec3(0, 1, 0)) * thick;
        const Vec3 now[4] = { c - a - n, c + a - n, c + a + n, c - a + n };
        if (i)
            for (int k = 0; k < 4; ++k) {                       // two triangles a side: the strip twists
                const int j = (k + 1) % 4;
                const Vec3 mid = (last[0] + last[1] + last[2] + last[3] + now[0] + now[1] + now[2] + now[3]) * .125f, out = (last[k] + last[j] + now[k] + now[j]) * .25f - mid;
                tri(m, out, last[k], last[j], now[j], col);
                tri(m, out, last[k], now[j], now[k], col);
            }
        else facing(m, -dir, now[0], now[1], now[2], now[3], col);
        if (i == seg) facing(m, dir, now[0], now[1], now[2], now[3], col);
        for (int k = 0; k < 4; ++k) last[k] = now[k];
    }
    smooth(m, from, .8f);
}

// "Tidewrack": three plates that spring from the ground, cross and lean out.
void sculpture(Site& s, float u, float v) {
    const Plan& p = s.plan;
    const Vec3 up(0, 1, 0), c = p.at(u, kDeck, v);
    SimpleMeshData& m = s.of(NySkin::Metal);
    const float turn[3] = { .2f, 2.35f, 4.4f }, high[3] = { 9.2f, 7.0f, 5.4f }, out[3] = { 4.4f, 4.0f, 3.4f };
    for (int i = 0; i < 3; ++i) {
        const Vec3 d = p.r * std::cos(turn[i]) + p.in * std::sin(turn[i]), side = cross(up, d);
        // Up from one foot, over the top, and hanging on the other side.
        auto path = [=](float t) { const float a = PI * (1.32f * t); return c + d * (-out[i] * std::cos(a) * (1.0f - .25f * t)) + up * (high[i] * std::sin(a) * (t < .38f ? 1.0f : 1.0f - .12f * (t - .38f)) + (t > .75f ? 12.0f * (t - .75f) * (t - .75f) : 0.0f) + 0.02f) + side * (.9f * std::sin(3.0f * t)); };
        auto keep = [=](float t) { Vec3 q = path(t); q.y = std::max(q.y, kDeck + (t > .5f ? 2.4f + 3.0f * (t - .7f) : 0.0f)); return q; };
        auto across = [=](float t) { const float k = 1.25f * std::sin(PI * std::min(1.0f, .22f + .80f * t)) + .10f, a = .5f + 1.5f * t; return (side * std::cos(a) + d * (.45f * std::sin(a)) + up * (.55f * std::sin(a))) * k; };
        ribbon(m, keep, across, .06f, kRed * (1.0f - .08f * (float)i), 44);
        const Vec3 f = keep(0);                                    // bolted to a plate in the paving
        SimpleMeshData& q = s.small.at(f).of(NySkin::Metal);
        block(q, f + up * .03f, d * .5f, up * .025f, side * 1.3f, kRed * .8f);
        for (float x : { -1.1f, 1.1f }) for (float z : { -.35f, .35f }) rod(q, f + side * x + d * z + up * .05f, f + side * x + d * z + up * .11f, .05f, .05f, kIron, 6);
        s.out.solid(f + up * 1.1f, Vec3(.7f, 1.1f, .7f), Surface::Metal);
    }
    s.box(s.small.at(c).of(NySkin::Bronze), u - 5.6f, u - 4.9f, kDeck, kDeck + .62f, v - 6.4f, v - 5.9f, kBronze);
    letters(s.small.at(c).of(NySkin::GoldLeaf), p.front(u - 5.6f, u - 4.9f, v - 6.4f), .35f, kDeck + .36f, .09f, "TIDEWRACK", .012f, kGold);
}

// A square post with a glass head: the only lamp in a modern square.
void column_(Site& s, float u, float v, float y, float h) {
    const Vec3 c = s.plan.at(u, y, v);
    NyPart& q = s.small.at(c);
    box(q.of(NySkin::Metal), c + Vec3(0, .5f * h, 0), Vec3(.07f, .5f * h, .07f), kDarkBronze);
    box(q.glow, c + Vec3(0, h + .3f, 0), Vec3(.16f, .28f, .16f), kWarm * .7f);
    box(q.of(NySkin::Metal), c + Vec3(0, h + .62f, 0), Vec3(.2f, .04f, .2f), kDarkBronze);
    s.lamp(c + Vec3(0, h, 0), 210, 17);
    s.out.solid(c + Vec3(0, .45f * h, 0), Vec3(.08f, .45f * h, .08f), Surface::Metal);
}

void pool(Site& s, float u0, float u1, float v0, float v1, float y, int jets) {
    const Plan& p = s.plan;
    const Vec3 up(0, 1, 0), water(.055f, .085f, .09f);
    SimpleMeshData& stone = s.of(NySkin::Stone);
    const float rim = .5f, h = y + .38f;
    s.box(stone, u0, u1, y, h, v0, v0 + rim, kPink * 1.15f); s.box(stone, u0, u1, y, h, v1 - rim, v1, kPink * 1.15f);
    s.box(stone, u0, u0 + rim, y, h, v0 + rim, v1 - rim, kPink * 1.15f); s.box(stone, u1 - rim, u1, y, h, v0 + rim, v1 - rim, kPink * 1.15f);
    facing(s.of(NySkin::Metal), up, p.at(u0 + rim, h - .1f, v0 + rim), p.at(u1 - rim, h - .1f, v0 + rim), p.at(u1 - rim, h - .1f, v1 - rim), p.at(u0 + rim, h - .1f, v1 - rim), water);
    s.solid(u0, u1, 0, h, v0, v1);
    for (int i = 0; i < jets; ++i) {
        const float u = u0 + 2 + (u1 - u0 - 4) * ((float)(i % 5) + .5f) / 5.0f, v = v0 + 2 + (v1 - v0 - 4) * ((float)(i / 5) + .5f) / std::max(1.0f, (float)(jets / 5)), t = 1.3f + .5f * std::sin((float)i * 1.7f);
        const Vec3 c = p.at(u, h - .1f, v);
        SimpleMeshData& m = s.small.at(c).of(NySkin::Metal);
        // Up in a thread, falling back in a loose bell; rings where it lands.
        const Vec3 foam(.60f, .66f, .68f);
        rod(m, c, c + up * t, .035f, .018f, foam, 5);
        for (int k = 0; k < 7; ++k) {
            const float a = TWO_PI * (float)k / 7.0f + (float)i;
            const Vec3 d(std::sin(a), 0, std::cos(a));
            beam(m, c + up * t, c + d * .10f + up * (t + .05f), .012f, foam);
            beam(m, c + d * .10f + up * (t + .05f), c + d * .24f + up * (.6f * t), .010f, foam);
            beam(m, c + d * .24f + up * (.6f * t), c + d * .33f, .008f, foam);
        }
        for (float r : { .4f, .75f }) lathe(m, c, { { r, .006f }, { r - .05f, .014f } }, water * 2.6f, 16);
    }
}

void plaza(Site& s, float w) {
    const Plan& p = s.plan;
    const Vec3 up(0, 1, 0);
    SimpleMeshData& stone = s.of(NySkin::Stone);
    const float a = 1, b = w - 1, end = 80;
    stairs(s, a, b, 0, kDeck, 1.0f, 2.2f, 3, kPink);
    // Granite in squares, a darker line between every fourth.
    const int nu = 18, nv = 24;
    for (int i = 0; i < nu; ++i) for (int k = 0; k < nv; ++k) {
        const float u0 = a + (b - a) * (float)i / nu, u1 = a + (b - a) * (float)(i + 1) / nu, v0 = 2.2f + (end - 2.2f) * (float)k / nv, v1 = 2.2f + (end - 2.2f) * (float)(k + 1) / nv;
        facing(stone, up, p.at(u0, kDeck, v0), p.at(u1, kDeck, v0), p.at(u1, kDeck, v1), p.at(u0, kDeck, v1), kPink * (((i * 5 + k * 3) % 7) * .025f + .92f));
    }
    SimpleMeshData& lines = s.fine.at(p.at(.5f * w, 0, 20)).of(NySkin::Stone);
    for (int i = 1; i < nu; i += 2) { const float u = a + (b - a) * (float)i / nu; facing(lines, up, p.at(u - .05f, kDeck + .012f, 2.3f), p.at(u + .05f, kDeck + .012f, 2.3f), p.at(u + .05f, kDeck + .012f, 40), p.at(u - .05f, kDeck + .012f, 40), kPink * .55f); }
    s.solid(a, b, 0, kDeck, 2.2f, end);
    for (const Face& f : { p.left(a, 1.0f, end), p.right(b, 1.0f, end) }) panel(stone, f, 0, f.len, 0, kDeck, 0, kPink * .8f);
    panel(stone, p.back(a, b, end), 0, b - a, 0, kDeck, 0, kPink * .8f);
    // The wall along each side street, wide enough to sit on; everybody does.
    for (float u : { a, b - .7f }) {
        s.box(stone, u, u + .7f, kDeck, kDeck + .55f, 6, 38, Vec3(.16f, .23f, .19f));
        s.solid(u, u + .7f, 0, kDeck + .55f, 6, 38);
    }
    pool(s, 6, 25, 9, 30, kDeck, 20);
    sculpture(s, 45, 19);
    // Locusts in two files down the sides, in squares of planting.
    for (int i = 0; i < 5; ++i) for (float u : { 3.6f, w - 3.6f }) {
        const float v = 9 + 6.4f * (float)i;
        tree(s, p.at(u, kDeck, v), 8.4f + s.rnd(), 2.1f, true);
    }
    for (int i = 0; i < 4; ++i) {
        const float v = 10.5f + 5.6f * (float)i;
        // Blocks of travertine to sit on, by the water and facing the steel.
        for (float u : { 27.2f, 36.2f }) {
            SimpleMeshData& m = s.small.at(p.at(u, 0, v)).of(NySkin::Stone);
            s.box(m, u - .45f, u + .45f, kDeck + .12f, kDeck + .45f, v - 1.5f, v + 1.5f, kTravertine);
            s.box(m, u - .3f, u + .3f, kDeck, kDeck + .12f, v - 1.3f, v + 1.3f, kBlack);
            s.solid(u - .45f, u + .45f, 0, kDeck + .45f, v - 1.5f, v + 1.5f);
        }
    }
    for (float u : { 5.0f, 26.4f, 37.4f, w - 6 }) column_(s, u, 6.2f, kDeck, 3.6f);
    for (float u : { 26.4f, 37.4f }) column_(s, u, 32.5f, kDeck, 3.6f);
    for (int i = 0; i < 3; ++i) flagpole(s, p.at(8.5f + 2.6f * (float)i, kDeck, 4.6f), 15, i == 1 ? Vec3(.10f, .16f, .34f) : i ? Vec3(.55f, .50f, .40f) : Vec3(.36f, .05f, .04f), i == 1 ? Vec3(.62f, .60f, .55f) : kDarkBronze);
    // The name, cut in a block at the corner.
    SimpleMeshData& sign = s.fine.at(p.at(w - 8, 0, 4)).of(NySkin::Stone);
    s.box(sign, w - 12, w - 6.4f, kDeck, kDeck + 1.0f, 4.0f, 4.7f, Vec3(.16f, .23f, .19f));
    letters(s.fine.at(p.at(w - 8, 0, 4)).of(NySkin::GoldLeaf), p.front(w - 12, w - 6.4f, 4.0f), 2.8f, kDeck + .36f, .42f, "THORNE PLAZA", .03f, kGold);
    s.solid(w - 12, w - 6.4f, 0, kDeck + 1.0f, 4.0f, 4.7f);
}

// Behind the slab: the restaurant, all glass under a folded roof, and its court.
void court(Site& s, float w, float v0, float v1) {
    const Plan& p = s.plan;
    const Vec3 up(0, 1, 0);
    SimpleMeshData &metal = s.of(NySkin::Metal), &stone = s.of(NySkin::Stone);
    const float a = 5, b = w - 5, r1 = v0 + 20, eave = 5.2f;
    for (int i = 0; i < 4; ++i) {
        const Face f = p.wall(i, a, b, v0 + 2, r1);
        const int n = (int)std::lround(f.len / 2.6f);
        for (int k = 0; k < n; ++k) {
            const float x = f.len * (float)k / (float)n, e = f.len * (float)(k + 1) / (float)n;
            const bool way = i % 2 == 0 && k == n / 2;        // the middle sheet, front and back, is a door
            panel(s.body.glow, f, x, e, way ? 2.6f : .5f, eave, 0, kRoom * (1.8f + .5f * s.rnd()));
            if (way) { openDoors(s, f, x + .06f, e - .06f, 0, 2.6f, .04f, kBronze); bar(metal, f, x, e, 2.6f, 2.75f, 0, .14f, kDarkBronze, kNoEnds); }
            bar(metal, f, x - .06f, x + .06f, 0, eave, 0, .18f, kDarkBronze, kNoTop | kNoFoot);
            // Curtains of beads: fine upright lines behind each sheet.
            SimpleMeshData& q = s.fine.at(f.at(x, 0, 0)).of(NySkin::Metal);
            for (int j = 1; j < 6; ++j) panel(q, f, lerpf(x, e, (float)j / 6.0f) - .012f, lerpf(x, e, (float)j / 6.0f) + .012f, 2.2f, eave, .012f, kGold);
        }
        const float half = .5f * f.len / (float)n;
        for (const Pt& q : i % 2 ? std::vector<Pt>{ { 0, f.len } } : std::vector<Pt>{ { 0, .5f * f.len - half }, { .5f * f.len + half, f.len } }) {
            bar(stone, f, q.d, q.y, 0, .5f, -.1f, .10f, kPink);
            bar(metal, f, q.d, q.y, 2.1f, 2.2f, 0, .12f, kDarkBronze, kNoEnds);
        }
    }
    // Folds: nine ridges running front to back, their gables glazed.
    const int folds = 9;
    const float over = 1.4f, f0 = v0 + 2 - over, f1 = r1 + over;
    for (int i = 0; i < folds; ++i) {
        const float x0 = a - over + (b - a + 2 * over) * (float)i / folds, x1 = a - over + (b - a + 2 * over) * (float)(i + 1) / folds, c = .5f * (x0 + x1), h = eave + 1.9f;
        for (float e : { -1.0f, 1.0f }) {
            const float x = e < 0 ? x0 : x1;
            facing(stone, up + p.r * e, p.at(x, eave + .15f, f0), p.at(c, h + .15f, f0), p.at(c, h + .15f, f1), p.at(x, eave + .15f, f1), kMarble);
            facing(stone, -up - p.r * e, p.at(x, eave, f0), p.at(c, h, f0), p.at(c, h, f1), p.at(x, eave, f1), kMarble * .8f);
            for (float q : { f0, f1 }) facing(stone, p.in * (q == f0 ? -1.0f : 1.0f), p.at(x, eave, q), p.at(c, h, q), p.at(c, h + .15f, q), p.at(x, eave + .15f, q), kMarble);
        }
        for (float q : { v0 + 2, r1 }) tri(s.body.glow, p.in * (q < r1 ? -1.0f : 1.0f), p.at(x0 + .1f, eave, q), p.at(x1 - .1f, eave, q), p.at(c, h - .05f, q), kRoom * 2.2f);
    }
    const Face back = p.back(a, b, r1);
    letters(s.fine.at(back.at(20, 0, 0)).of(NySkin::GoldLeaf), back, .5f * back.len, 2.95f, .6f, "THE BIRCH ROOM", .22f, kGold);
    s.lamp(back.at(.5f * back.len, 4.4f, 1.2f), 240, 18);
    // The court: slate, birches in gravel beds, a long basin, tables outside.
    for (int i = 0; i < 14; ++i) for (int k = 0; k < 8; ++k) {
        const float u0 = 1 + (w - 2) * (float)i / 14.0f, u1 = 1 + (w - 2) * (float)(i + 1) / 14.0f, c0 = v0 + (v1 - v0) * (float)k / 8.0f, c1 = v0 + (v1 - v0) * (float)(k + 1) / 8.0f;
        facing(stone, up, p.at(u0, .035f, c0), p.at(u1, .035f, c0), p.at(u1, .035f, c1), p.at(u0, .035f, c1), Vec3(.17f, .18f, .19f) * (.9f + .06f * (float)((i * 3 + k * 5) % 4)));
    }
    pool(s, 20, w - 20, r1 + 14, r1 + 19, 0, 5);
    for (float e : { -1.0f, 1.0f }) {
        const float u = .5f * w + e * 18.5f;
        planter(s, u - 6, u + 6, r1 + 11, r1 + 22, .45f, kPink, 16);
        for (int i = 0; i < 7; ++i) tree(s, p.at(u - 4.5f + 9.0f * s.rnd(), .36f, r1 + 12.4f + 1.25f * (float)i), 7.5f + 1.5f * s.rnd(), 1.4f, false);
        column_(s, .5f * w + e * 8.5f, r1 + 11.5f, 0, 3.4f);
        column_(s, .5f * w + e * 27, r1 + 7, 0, 3.4f);
        bench(s, p.at(.5f * w + e * 5, .03f, r1 + 21.4f), p.r, kTravertine * .6f, kDarkBronze, false);
        for (int i = 0; i < 4; ++i) {                                  // tables of the restaurant under parasols
            const Vec3 c = p.at(.5f * w + e * (6.5f + 5.0f * (float)i), .035f, r1 + 5.2f + (i & 1 ? 1.6f : 0));
            NyPart& q = s.small.at(c);
            SimpleMeshData& m = q.of(NySkin::Metal);
            lathe(m, c, { { .3f, 0 }, { .04f, .06f }, { .04f, .72f }, { .5f, .72f }, { .5f, .76f }, { .03f, .76f }, { .03f, 2.5f } }, kDarkBronze, 14);
            const Vec3 cloth = i & 1 ? kRed * .9f : Vec3(.66f, .60f, .48f);
            lathe(q.of(NySkin::Plaster), c, { { 1.45f, 2.05f }, { 0, 2.65f } }, cloth, 8);
            lathe(q.of(NySkin::Plaster), c, { { 0, 2.62f }, { 1.45f, 2.02f } }, cloth * .7f, 8);
            for (int k = 0; k < 3; ++k) {                              // shell chairs
                const float t = TWO_PI * ((float)k + .3f * (float)i) / 3.0f;
                const Vec3 d(std::sin(t), 0, std::cos(t)), r = cross(up, d), o = c + d * .95f;
                block(m, o + up * .44f, r * .22f, up * .02f, d * .21f, kMarble);
                block(m, o + d * .24f + up * .66f, r * .22f, up * .21f + d * .04f, (d - up * .19f) * .015f, kMarble);
                for (float x : { -.16f, .16f }) for (float z : { -.16f, .16f }) beam(m, o + r * (x * 1.2f) + d * (z * 1.2f), o + r * x + d * z + up * .43f, .011f, kSteel);
            }
            s.out.solid(c + up * .38f, Vec3(.45f, .38f, .45f), Surface::Metal);
        }
    }
    for (float u : { 1.6f, w - 1.6f }) bollards(s, p.at(u, 0, r1 + 3), p.at(u, 0, v1 - 2), 9);
}

// The lower block: eight floors of ribbon window over shops, then the bays.
void annex(Site& s, float w, float v0, float v1) {
    const Plan& p = s.plan;
    const Vec3 up(0, 1, 0), concrete(.42f, .41f, .39f);
    SimpleMeshData &stone = s.of(NySkin::Stone), &metal = s.of(NySkin::Metal);
    const float a = .6f, b = w - .6f, end = v1 - 24, shop = 5.4f, top = 35.4f;
    const Face walls[4] = { p.front(a, b, v0), p.right(b, v0, end), p.back(a, b, end), p.left(a, v0, end) };
    for (int i = 0; i < 4; ++i) {
        const Face& f = walls[i];
        const float fh = (top - shop) / 8.0f;
        for (int k = 0; k < 8; ++k) {
            const float y = shop + fh * (float)k, lo = y + 1.35f;
            bar(stone, f, 0, f.len, y, lo, -.5f, 0, concrete, kNoEnds);
            const int n = (int)std::lround(f.len / 2.1f);
            bool on = false;
            for (int q = 0; q < n; ++q) {
                if (q % 3 == 0) on = s.rnd() < .36f;
                const float x = f.len * (float)q / (float)n, e = f.len * (float)(q + 1) / (float)n;
                panel(on ? s.body.glow : metal, f, x, e, lo, y + fh, -.5f, on ? kRoomCool * 1.4f : kGlassTint * (.8f + .4f * s.rnd()));
                bar(metal, f, x - .04f, x + .04f, lo, y + fh, -.5f, -.32f, kSteel, kNoTop | kNoFoot);
            }
            // Joints of the cast panels, and a sill of steel.
            for (int q = 1; q < n / 3; ++q) panel(s.fine.at(f.at(6.3f * (float)q, 0, 0)).of(NySkin::Stone), f, f.len * 3 * (float)q / (float)n - .03f, f.len * 3 * (float)q / (float)n + .03f, y, lo, .012f, concrete * .5f);
            bar(metal, f, 0, f.len, lo - .02f, lo + .05f, -.5f, .06f, kSteel);
        }
        for (float x : { 0.0f, f.len - .9f }) bar(stone, f, x, x + .9f, 0, top, -.5f, .08f, concrete, kNoTop | kNoFoot);
        bar(stone, f, 0, f.len, top, top + 1.4f, -.5f, .20f, concrete, 0);
    }
    shops(s, walls[0], .9f, walls[0].len - .9f, shop, { "GALLERY", "FURNITURE", "AIR TRAVEL", "BOOKS", "ESPRESSO", "PHOTOGRAPHS" }, kDarkBronze);
    shops(s, walls[1], .9f, walls[1].len - .9f, shop, { "TYPEWRITERS", "RECORDS", "BARBER", "LUNCHEONETTE", "TOYS", "FABRICS", "OPTICIAN" }, kDarkBronze);
    shops(s, walls[3], .9f, walls[3].len - .9f, shop, { "DRY CLEANER", "FLOWERS", "DELI", "LAMPS", "SHOES", "STATIONERY", "CLOCKS" }, kDarkBronze);
    roof(s, a, b, v0, end, top + .8f, 0, concrete);
    roofPlant(s, a + 3, b - 3, v0 + 3, end - 3, top + .8f, 12, true);
    s.solid(a, b, 0, top + 1.4f, v0, end);
    // Loading bays: a deck a lorry's bed high, four doors, a slab on brackets over it.
    const Face& f = walls[2];
    panel(stone, f, .9f, f.len - .9f, 0, shop, -.02f, concrete * .9f);
    bar(stone, f, 6, f.len - 6, 0, 1.15f, -.02f, 2.6f, concrete, kNoFoot);
    s.solid(a + 6, b - 6, 0, 1.15f, end, end + 2.6f);
    for (int i = 0; i < 5; ++i) {
        const float x = 9 + 9.6f * (float)i;
        Face d = f;
        d.o.y = 1.15f;
        rollDoor(s, d, x, x + 4.2f, 3.3f);
        SimpleMeshData& m = s.small.at(f.at(x, 0, 2)).of(NySkin::Metal);
        for (float q : { x + .3f, x + 3.9f }) bar(m, f, q - .15f, q + .15f, .35f, 1.05f, 2.6f, 2.78f, kBlack);
        for (float q : { 0.0f, 4.2f }) facing(s.body.paint, up, f.at(x + q - .06f, .055f, 3.2f), f.at(x + q + .06f, .055f, 3.2f), f.at(x + q + .06f, .055f, 13), f.at(x + q - .06f, .055f, 13), Vec3(200.7f, 200.55f, 200.1f));
    }
    bar(stone, f, 5, f.len - 5, 5.5f, 5.8f, 0, 4.2f, concrete, 0);
    for (float x : { 15.0f, 44.0f }) { facing(s.fine.at(f.at(x, 0, 2)).glow, -up, f.at(x - .8f, 5.48f, 2), f.at(x + .8f, 5.48f, 2), f.at(x + .8f, 5.48f, 2.3f), f.at(x - .8f, 5.48f, 2.3f), kWarm * .7f); s.lamp(f.at(x, 5.3f, 2.2f), 260, 18); }
    facing(s.of(NySkin::Asphalt), up, p.at(1, .035f, end + .1f), p.at(w - 1, .035f, end + .1f), p.at(w - 1, .035f, v1 - 4.2f), p.at(1, .035f, v1 - 4.2f), Vec3(1, 1, 1));
    // An air shaft for the garage below, three steel hoods on it, and hedges to
    // keep all this from the avenue.
    s.box(stone, 24, 36, 0, 2.4f, v1 - 9.4f, v1 - 5.4f, concrete, &kRoof);
    for (int k = 0; k < 8; ++k) s.box(s.fine.at(p.at(30, 0, v1 - 7)).of(NySkin::Metal), 24.4f, 35.6f, .35f + .24f * (float)k, .47f + .24f * (float)k, v1 - 9.47f, v1 - 9.4f, kDarkBronze);
    for (float u : { 26.0f, 30.0f, 34.0f }) {
        SimpleMeshData& m = s.fine.at(p.at(u, 0, v1 - 7)).of(NySkin::Metal);
        const Vec3 o = p.at(u, 2.4f, v1 - 7.4f);
        const size_t from = m.verts.size();
        lathe(m, o, { { .75f, 0 }, { .75f, 2.2f } }, kMarble, 18);
        Vec3 l = o + up * 2.2f;
        for (int i = 1; i <= 6; ++i) { const float t = .5f * PI * (float)i / 6.0f; const Vec3 q = o + up * (2.2f + .9f * std::sin(t)) + p.in * (.9f * (1 - std::cos(t))); rod(m, l, q, .75f + .04f * (float)(i - 1), .75f + .04f * (float)i, kMarble, 18); l = q; }
        smooth(m, from);
        rod(m, l + p.in * .01f, l + p.in * .03f, .88f, .88f, kBlack, 18);
    }
    s.solid(24, 36, 0, 4.6f, v1 - 9.4f, v1 - 5.4f);
    for (int i = 0; i < 5; ++i) {
        const float u0 = 2 + 11.6f * (float)i;
        planter(s, u0, u0 + 10.2f, v1 - 3.4f, v1 - 1.0f, .6f, concrete, 0);
        SimpleMeshData& g = s.small.at(p.at(u0 + 5, 0, v1 - 2)).of(NySkin::Grass);
        for (int k = 0; k < 11; ++k) blob(g, p.at(u0 + .9f + .85f * (float)k, 1.15f + .1f * s.rnd(), v1 - 2.2f), p.r * .62f, up * (.68f + .12f * s.rnd()), p.in * .72f, Vec3(.6f, .72f, .5f), 5, 8);
        tree(s, p.at(u0 + 5.1f, .5f, v1 - 2.2f), 7.0f, 1.8f, false);
    }
}
}

void glassPlaza(const NyBlock& b, NyDetail& out) {
    const Plan plan(b, Plan::East);
    Site s(out, plan, 0x71A2Au);
    plaza(s, plan.w);
    slab(s, plan.w);
    court(s, plan.w, 80, 126);
    annex(s, plan.w, 126, plan.deep);
    plazaHalls(s);                                 // the rooms, and the solids of lobby, spine and pavilion
    out.labels.push_back({ "Thorne Plaza", plan.at(.5f * plan.w, 0, 40), 1 });
}

} } // namespace pm::nya
