// NySubwayTrain.cpp - the cars, and the thing that puts them where the timetable
// says. A car is built like a small station: walls with openings, a floor, a roof,
// from the same kit, and then taken out of the ground and given wheels.
//
// Two kinds. The avenue has ribbed steel cars with a stripe in the line's green;
// the shuttle got the old ones, olive and cream, with cane seats and bare bulbs.
// The three later lines took the ribbed car and had it painted and upholstered by
// whoever was in office that year.
#include "NySubwayKit.h"
#include <algorithm>
#include <cmath>

namespace pm { namespace nysub {
using namespace nymesh;
namespace {
const Vec3 X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);
const Way kOwn{ Vec3(0, 0, 0), true };                   // a car's own axes: across it, along it
constexpr float kSill = 1.98f, kHead = 2.78f, kEave = 3.12f, kRoof = 3.55f, kSkirt = 0.94f, kSkin = 0.08f, kDoorTop = 2.98f;
constexpr float kIn = kCarWide - kSkin;

struct Livery { Vec3 body, stripe, roof, door, lining, seatA, seatB, floor; bool old; };
const Livery kLivery[kLines] = {
    { Vec3(.50f, .52f, .53f), ink::lineCol, Vec3(.33f, .34f, .34f), Vec3(.46f, .48f, .49f), Vec3(.62f, .61f, .56f), Vec3(.62f, .22f, .03f), Vec3(.66f, .46f, .06f), Vec3(.10f, .10f, .105f), false },
    { Vec3(.085f, .11f, .06f), Vec3(.58f, .50f, .32f), Vec3(.075f, .08f, .06f), Vec3(.07f, .09f, .05f), Vec3(.56f, .52f, .40f), Vec3(.48f, .34f, .15f), Vec3(.44f, .30f, .13f), Vec3(.16f, .10f, .065f), true },
    { Vec3(.47f, .49f, .52f), Vec3(.03f, .10f, .40f), Vec3(.30f, .31f, .33f), Vec3(.42f, .44f, .48f), Vec3(.58f, .60f, .62f), Vec3(.04f, .14f, .42f), Vec3(.16f, .30f, .50f), Vec3(.12f, .12f, .14f), false },
    { Vec3(.60f, .57f, .50f), Vec3(.62f, .20f, .02f), Vec3(.40f, .38f, .34f), Vec3(.56f, .18f, .03f), Vec3(.66f, .63f, .55f), Vec3(.40f, .10f, .03f), Vec3(.50f, .24f, .06f), Vec3(.14f, .10f, .085f), false },
    { Vec3(.52f, .53f, .56f), Vec3(.28f, .04f, .30f), Vec3(.35f, .35f, .38f), Vec3(.24f, .05f, .27f), Vec3(.60f, .60f, .60f), Vec3(.26f, .08f, .30f), Vec3(.40f, .20f, .44f), Vec3(.09f, .09f, .11f), false } };
const Vec3 kUnder(.05f, .05f, .052f), kPole(.60f, .61f, .62f), kPane(.05f, .07f, .09f);
// Windows between the doors, south to north.
constexpr float kWindow[6][2] = { { -7.0f, -5.95f }, { -3.95f, -2.60f }, { -2.30f, -0.95f }, { 0.95f, 2.30f }, { 2.60f, 3.95f }, { 5.95f, 7.0f } };

// Everything a kit made, as one part: a car is always drawn whole.
void append(SimpleMeshData& to, const SimpleMeshData& from) {
    const uint32_t at = (uint32_t)to.verts.size();
    to.verts.insert(to.verts.end(), from.verts.begin(), from.verts.end());
    for (uint32_t i : from.idx) to.idx.push_back(at + i);
}
enum Which { All = 0, Body, Small };                    // Small: what is only seen by somebody in the car or beside it
template <class F> NyPart madeBy(Which which, F&& make) {
    NyDetail d;
    Kit k(d);
    make(k);
    k.finish();
    NyPart one;
    for (const NyPart& p : d.parts) { if (which && (p.range < 30.0f) != (which == Small)) continue; for (int s = 0; s < (int)NySkin::Count; ++s) append(one.skin[s], p.skin[s]); append(one.glow, p.glow); }
    return one;
}

void sides(Kit& k, const Livery& L) {
    for (int e : { -1, 1 }) {
        const float f = (float)e;
        Wall q{ true, e > 0 ? kIn : -kCarWide, kSkin, -kCarHalf, kCarHalf, kSkirt, kEave, e > 0 ? L.lining : L.body, e > 0 ? L.body : L.lining, 3, S::Metal, {} };
        for (float d : kDoorAt) q.gaps.push_back({ d - kDoorHalf, d + kDoorHalf, kFloorUp, kDoorTop });
        for (const auto& v : kWindow) q.gaps.push_back({ v[0], v[1], kSill, kHead });
        q.solid = false; q.shell = false;
        k.wall(kOwn, q);
        const float out = f * (kCarWide + 0.012f);
        for (int i = 0; i <= 3; ++i) {                   // from door to door
            const float a = i ? kDoorAt[i - 1] + kDoorHalf + 0.03f : -kCarHalf, b = i < 3 ? kDoorAt[i] - kDoorHalf - 0.03f : kCarHalf;
            k.box(Fine, S::Metal, kOwn, f * kCarWide, 1.72f, a, out, 1.90f, b, L.stripe, e > 0 ? A1 : A1);
            if (!L.old) for (int r = 0; r < 5; ++r) k.box(Close, S::Metal, kOwn, f * kCarWide, 1.02f + 0.13f * (float)r, a, f * (kCarWide + 0.02f), 1.08f + 0.13f * (float)r, b, L.body * 1.18f, A1 | Top | Low);
            else for (float h : { 1.02f, 1.62f, 2.90f }) for (float s = a + 0.1f; s < b; s += 0.22f) k.box(Close, S::Metal, kOwn, f * kCarWide, h, s - 0.012f, f * (kCarWide + 0.008f), h + 0.024f, s + 0.012f, L.body * 1.5f, A1);
        }
        k.box(Fine, S::Metal, kOwn, f * kCarWide, 2.99f, -kCarHalf, out, 3.10f, kCarHalf, L.old ? L.stripe : L.body * 0.8f, A1);
        for (const auto& v : kWindow) {                  // a sash across, and a rail under the glass
            for (float h : { 2.52f }) k.box(Close, S::Metal, kOwn, f * (kIn + 0.02f), h, v[0], f * (kIn + 0.05f), h + 0.035f, v[1], kPole * 0.7f, Whole);
            k.box(Close, S::Metal, kOwn, f * (kIn - 0.02f), kSill - 0.05f, v[0] - 0.03f, f * kIn, kSill, v[1] + 0.03f, kPole * 0.7f, Whole);
        }
        for (float d : kDoorAt) k.box(Fine, S::Metal, kOwn, f * (kIn - 0.02f), kFloorUp, d - kDoorHalf, f * (kCarWide + 0.05f), kFloorUp + 0.012f, d + kDoorHalf, kPole * 0.6f, A1 | Top | S0 | S1);
    }
}

void roof(Kit& k, const Livery& L, bool inside_) {
    const int n = inside_ ? 10 : 6;
    auto at = [&](int i, float z) { const float a = PI * (float)i / (float)n; return Vec3(-kCarWide * std::cos(a), kEave + (kRoof - kEave) * std::pow(std::max(std::sin(a), 0.0f), 0.7f), z); };
    SimpleMeshData& m = k.mesh(Base, S::Metal, Vec3());
    for (int i = 0; i < n; ++i) {
        facing(m, at(i, 0) + at(i + 1, 0) - Y * 5.0f, at(i, -kCarHalf), at(i + 1, -kCarHalf), at(i + 1, kCarHalf), at(i, kCarHalf), L.roof);
        for (float e : { -1.0f, 1.0f }) tri(m, Z * e, Vec3(0, kEave, kCarHalf * e), at(i, kCarHalf * e), at(i + 1, kCarHalf * e), L.body);
    }
    if (!inside_) return;
    for (float z : { -5.6f, 5.6f }) k.box(Fine, S::Metal, kOwn, -0.75f, kRoof - 0.06f, z - 1.1f, 0.75f, kRoof + 0.09f, z + 1.1f, L.roof * 0.8f, Stands);
    // Inside: a ceiling coved to the walls, and light.
    SimpleMeshData& c = k.mesh(Base, S::Plaster, Vec3());
    const float y = kEave - 0.02f;
    facing(c, -Y, Vec3(-0.9f, y, -kCarHalf), Vec3(0.9f, y, -kCarHalf), Vec3(0.9f, y, kCarHalf), Vec3(-0.9f, y, kCarHalf), L.lining * 1.15f);
    for (float e : { -1.0f, 1.0f }) facing(c, Vec3(-e, -1, 0), Vec3(e * 0.9f, y, -kCarHalf), Vec3(e * kIn, y - 0.13f, -kCarHalf), Vec3(e * kIn, y - 0.13f, kCarHalf), Vec3(e * 0.9f, y, kCarHalf), L.lining);
    if (L.old) {
        for (int i = 0; i < 6; ++i) for (float x : { -0.45f, 0.45f }) { const Vec3 b(x, y - 0.06f, -6.25f + 2.5f * (float)i); ball(k.glow(Fine, b), b, Vec3(0.05f, 0.06f, 0.05f), ink::warm, 4, 7); }
        for (float z : { -4.9f, 0.0f, 4.9f }) for (int i = 0; i < 4; ++i) {      // the fans
            const float a = HALF_PI * (float)i + z; const Vec3 h(0, y - 0.22f, z), d(std::cos(a), 0, std::sin(a)), v(-d.z, 0, d.x);
            if (!i) bar(k.mesh(Close, S::Bronze, h), h, Vec3(0, y, z), 0.02f, ink::brass);
            const Vec3 p = h + d * 0.05f - v * 0.05f, q = h + d * 0.40f - v * 0.07f, r = h + d * 0.40f + v * 0.07f, s = h + d * 0.05f + v * 0.05f;
            facing(k.mesh(Close, S::Bronze, h), -Y, p, q, r, s, ink::brass); facing(k.mesh(Close, S::Bronze, h), Y, p, q, r, s, ink::brass);
        }
    } else for (float x : { -0.62f, 0.62f }) for (int i = 0; i < 6; ++i) k.mesh(Base, S::Plaster, Vec3()), block(k.glow(Fine, Vec3(x, y, 0)), Vec3(x, y - 0.03f, -6.2f + 2.48f * (float)i), X * 0.07f, Y * 0.022f, Z * 1.15f, ink::tube);
}

void ends(Kit& k, const Livery& L, bool cab) {
    for (int e : { -1, 1 }) {
        const float f = (float)e, z = f * kCarHalf;
        const bool front = cab && e > 0;
        Wall q{ false, e > 0 ? kCarHalf - 0.06f : -kCarHalf, 0.06f, -kIn - 0.01f, kIn + 0.01f, kSkirt, kEave, e > 0 ? L.lining : L.body, e > 0 ? L.body : L.lining, 3, S::Metal, {} };
        q.gaps = { { -0.27f, 0.27f, kSill, kHead } };    // the glass of the door in the middle
        if (front) { q.gaps.push_back({ -1.14f, -0.50f, kSill, kHead }); q.gaps.push_back({ 0.50f, 1.14f, kSill, kHead }); }
        q.solid = false; q.shell = false;
        k.wall(kOwn, q);
        const Panel p = panelOn(kOwn, false, z, e, 0, 0);
        frame(k.mesh(Fine, S::Metal, p.o), p, -0.39f, kFloorUp - 0.02f, 0.39f, 2.96f, 0.035f, 0.014f, kPole * 0.6f);
        board(k.mesh(Close, S::Bronze, p.o), p, 0.27f, 1.92f, 0.33f, 2.08f, 0, 0.05f, ink::brass);
        // Coupler, buffer beam, chains, and a step.
        SimpleMeshData& m = k.mesh(Fine, S::Metal, p.o);
        block(m, Vec3(0, 0.74f, z + f * 0.05f), X * 0.08f, Y * 0.07f, Z * 0.24f, kUnder); block(m, Vec3(0, 0.74f, z + f * 0.25f), X * 0.16f, Y * 0.12f, Z * 0.05f, kUnder * 2.0f);
        block(m, Vec3(0, 0.90f, z - f * 0.04f), X * 1.2f, Y * 0.07f, Z * 0.09f, kUnder * 1.4f);
        if (!front) { for (float x : { -0.62f, 0.62f }) for (float h : { 1.55f, 1.95f }) bar(k.mesh(Close, S::Metal, p.o), Vec3(x, h, z), Vec3(x * 0.9f, h - 0.12f, z + f * 0.26f), 0.012f, kPole * 0.6f); continue; }
        // The front: a coloured face, two lamps low, two markers high, where it goes.
        const Vec3 face = L.old ? L.body * 1.1f : L.stripe;
        plate(m, p, -kIn, 1.16f, -0.42f, 1.92f, 0.008f, face); plate(m, p, 0.42f, 1.16f, kIn, 1.92f, 0.008f, face);
        for (float x : { -0.86f, 0.86f }) { rod(m, p.at(x, 1.38f, 0), p.at(x, 1.38f, 0.045f), 0.16f, 0.15f, kPole * 0.8f, 12); rod(m, p.at(x, 3.0f, 0), p.at(x, 3.0f, 0.04f), 0.07f, 0.06f, kPole * 0.7f, 8); }
        plate(k.glow(Fine, p.o), p, -0.60f, 2.86f, 0.60f, 3.07f, 0.020f, Vec3(.05f, .06f, .05f));
        paintWord(m, p, L.old ? "SHUTTLE" : "FIFTH AVENUE", 0, 2.965f, 0.115f, 0.026f, Vec3(.80f, .66f, .22f));
        bullet(m, p, L.old, -0.80f, 1.74f, 0.13f, 0.014f);
        for (float x : { -0.95f, 0.95f }) bar(k.mesh(Close, S::Metal, p.o), p.at(x * 1.25f, 1.2f, 0.03f), p.at(x * 1.25f, 2.4f, 0.03f), 0.013f, kPole);
    }
    if (!cab) return;
    // Behind the front window: the motorman's cab, half the width of the car.
    Wall q{ false, 5.95f, 0.04f, 0.42f, kIn, kFloorUp, kEave, L.lining * 0.8f, L.lining * 0.8f, 3, S::Metal, { { 0.62f, 1.0f, 2.1f, 2.6f } } };
    q.solid = false; q.shell = false;
    k.wall(kOwn, q);
    Wall side{ true, 0.40f, 0.04f, 5.95f, kCarHalf - 0.06f, kFloorUp, kEave, L.lining * 0.8f, L.lining * 0.7f, 3, S::Metal, {} };
    side.solid = false; side.shell = false;
    k.wall(kOwn, side);
    k.box(Fine, S::Metal, kOwn, 0.5f, kFloorUp + 0.7f, 7.0f, 1.2f, kFloorUp + 0.95f, 7.4f, kUnder * 3.0f, Whole);
}

void inside(Kit& k, const Livery& L, bool cab, int seed) {
    k.box(Base, S::Plaster, kOwn, -kIn, kFloorUp - 0.05f, -kCarHalf, kIn, kFloorUp, 0, L.floor, Top); k.box(Base, S::Plaster, kOwn, -kIn, kFloorUp - 0.05f, 0, kIn, kFloorUp, kCarHalf, L.floor, Top);
    for (float d : kDoorAt) k.box(Close, S::Plaster, kOwn, -kIn, kFloorUp, d - 0.6f, kIn, kFloorUp + 0.006f, d + 0.6f, L.floor * 1.7f, Top);
    static const float row[4][2] = { { -7.2f, -5.75f }, { -4.05f, -0.85f }, { 0.85f, 4.05f }, { 5.75f, 7.2f } };
    for (int e : { -1, 1 }) for (int r = 0; r < 4; ++r) {
        if (cab && e > 0 && r == 3) continue;
        const float f = (float)e, a = row[r][0], b = row[r][1];
        const int n = (int)std::lround((b - a) / 0.5f);
        k.box(Fine, S::Metal, kOwn, f * (kIn - 0.34f), kFloorUp, a, f * kIn, kFloorUp + 0.36f, b, L.lining * 0.55f, (e > 0 ? A0 : A1) | S0 | S1 | A0);
        for (int i = 0; i < n; ++i) {                    // a bucket each, or a length of cane
            const float s0 = lerpf(a, b, (float)i / (float)n) + (L.old ? 0.0f : 0.018f), s1 = lerpf(a, b, (float)(i + 1) / (float)n) - (L.old ? 0.0f : 0.018f), mid = 0.5f * (s0 + s1), h = 0.5f * (s1 - s0);
            const Vec3 col = L.old ? L.seatA * (i & 1 ? 1.0f : 0.92f) : (i + r + e) % 3 ? L.seatA : L.seatB;
            SimpleMeshData& m = k.mesh(Fine, S::Plaster, Vec3(f, 1, mid));
            block(m, Vec3(f * (kIn - 0.25f), kFloorUp + 0.41f, mid), X * 0.22f, Y * 0.035f, Z * h, col);
            block(m, Vec3(f * (kIn - 0.045f), kFloorUp + 0.67f, mid), Vec3(0.025f, 0, 0), Vec3(0.03f * f, 0.21f, 0), Z * h, col);
            if (!L.old) facing(k.mesh(Close, S::Plaster, Vec3(f, 1, mid)), Y, Vec3(f * (kIn - 0.42f), kFloorUp + 0.448f, mid - h * 0.7f), Vec3(f * (kIn - 0.42f), kFloorUp + 0.448f, mid + h * 0.7f), Vec3(f * (kIn - 0.14f), kFloorUp + 0.448f, mid + h * 0.7f), Vec3(f * (kIn - 0.14f), kFloorUp + 0.448f, mid - h * 0.7f), col * 0.75f);
        }
        SimpleMeshData& pole = k.mesh(Fine, S::Metal, Vec3(f, 1, a));
        for (float s : { a, b }) if (std::fabs(s) < 7.0f) {      // the panel by the door that one leans on
            rod(pole, Vec3(f * (kIn - 0.47f), kFloorUp, s), Vec3(f * (kIn - 0.47f), kEave - 0.04f, s), 0.018f, 0.018f, kPole, 6);
            k.box(Fine, S::Metal, kOwn, f * (kIn - 0.47f), kFloorUp + 0.5f, s - 0.012f, f * kIn, kFloorUp + 1.0f, s + 0.012f, L.lining * 0.7f, S0 | S1 | Top);
        }
        rod(pole, Vec3(f * (kIn - 0.47f), 2.92f, a), Vec3(f * (kIn - 0.47f), 2.92f, b), 0.016f, 0.016f, kPole, 6);
        if (L.old) for (float s = a + 0.3f; s < b; s += 0.45f) { bar(k.mesh(Close, S::Metal, Vec3(f, 1, s)), Vec3(f * (kIn - 0.47f), 2.92f, s), Vec3(f * (kIn - 0.47f), 2.70f, s), 0.008f, kPole); bar(k.mesh(Close, S::Metal, Vec3(f, 1, s)), Vec3(f * (kIn - 0.47f), 2.70f, s - 0.07f), Vec3(f * (kIn - 0.47f), 2.70f, s + 0.07f), 0.014f, ink::white * 0.8f); }
        // Cards over the windows: a word on a colour is all that anybody reads.
        static const char* const word[6] = { "DORSEY RYE", "LEARN TO TYPE", "MIND THE DOORS", "SORE FEET?", "PINE SOAP", "NIGHT SCHOOL" };
        static const Vec3 ground[6] = { { .58f, .42f, .14f }, { .10f, .22f, .42f }, { .60f, .58f, .52f }, { .48f, .10f, .08f }, { .10f, .34f, .30f }, { .28f, .12f, .32f } };
        const Panel p = panelOn(kOwn, true, f * kIn, -e, 0.5f * (a + b), 2.885f);
        const int cards = std::max(1, (int)((b - a) / 1.05f));
        for (int i = 0; i < cards; ++i) {
            const float x = (b - a) * (((float)i + 0.5f) / (float)cards - 0.5f), hw = 0.46f * (b - a) / (float)cards;
            const int w = (i + r * 2 + (e > 0) * 3 + seed) % 6;
            plate(k.mesh(Fine, S::Plaster, p.o), p, x - hw, -0.075f, x + hw, 0.085f, 0.006f, ground[w]);
            paintWord(k.mesh(Close, S::Plaster, p.o), p, word[w], x, 0.005f, 0.075f, 0.010f, w == 2 ? ink::black : ink::white);
        }
    }
    for (float d : kDoorAt) for (float z : { d - 0.35f, d + 0.35f }) if (L.old ? z < d : true) rod(k.mesh(Fine, S::Metal, Vec3(0, 1, z)), Vec3(0, kFloorUp, z), Vec3(0, kEave - 0.02f, z), 0.019f, 0.019f, kPole, 6);
    // The line's own map over the middle doors: a bar, a dot to a stop.
    for (int e : { -1, 1 }) for (float d : { -4.9f, 4.9f }) {
        const Panel p = panelOn(kOwn, true, (float)e * kIn, -e, d, 3.045f);
        plate(k.mesh(Fine, S::Plaster, p.o), p, -0.62f, -0.055f, 0.62f, 0.055f, 0.006f, ink::white);
        SimpleMeshData& m = k.mesh(Close, S::Plaster, p.o);
        line(m, p, -0.52f, -0.015f, 0.52f, -0.015f, 0.009f, 0.009f, L.stripe * (L.old ? 0.5f : 1.0f));
        const std::vector<int>& all = services()[(size_t)(&L - kLivery)].stops;      // a line's first service calls everywhere
        const int stops = (int)all.size();
        for (int i = 0; i < stops; ++i) {
            const float x = -0.5f + 1.0f * (float)i / (float)(stops - 1);
            const char* name = stationAt(all[(size_t)i]).name;
            disc(m, p, x, -0.015f, 0.018f, 0.012f, ink::black, 8);
            paintWord(m, p, name, clampf(x, -0.60f + 0.5f * wordWide(name, 0.026f), 0.60f - 0.5f * wordWide(name, 0.026f)), stops > 5 && (i & 1) ? -0.044f : 0.030f, stops > 5 ? 0.020f : 0.026f, 0.012f, ink::black);
        }
    }
}

void running(Kit& k, bool whole) {                       // what is under the floor
    SimpleMeshData& m = k.mesh(Fine, S::Metal, Vec3());
    facing(m, -Y, Vec3(-kCarWide, kSkirt, -kCarHalf), Vec3(kCarWide, kSkirt, -kCarHalf), Vec3(kCarWide, kSkirt, kCarHalf), Vec3(-kCarWide, kSkirt, kCarHalf), kUnder);
    for (float z : { -5.2f, 5.2f }) {
        if (!whole) { block(m, Vec3(0, 0.45f, z), X * 1.0f, Y * 0.38f, Z * 1.4f, kUnder); continue; }
        for (float a : { -1.0f, 1.0f }) {
            for (float s : { -1.0f, 1.0f }) { rod(m, Vec3(0.68f * s, 0.41f, z + a), Vec3(0.80f * s, 0.41f, z + a), 0.42f, 0.40f, ink::rail * 0.7f, 14); block(m, Vec3(1.0f * s, 0.41f, z + a), X * 0.08f, Y * 0.12f, Z * 0.13f, kUnder * 2.0f); }
            rod(m, Vec3(-0.68f, 0.41f, z + a), Vec3(0.68f, 0.41f, z + a), 0.065f, 0.065f, kUnder, 6);
        }
        for (float s : { -1.0f, 1.0f }) {
            block(m, Vec3(0.98f * s, 0.62f, z), X * 0.055f, Y * 0.075f, Z * 1.3f, kUnder * 1.4f);
            block(m, Vec3(0.98f * s, 0.36f, z), X * 0.055f, Y * 0.06f, Z * 0.5f, kUnder * 1.4f);
            block(m, Vec3(1.38f * s, 0.13f, z), X * 0.10f, Y * 0.02f, Z * 0.10f, ink::rust);          // the shoe on the third rail
            for (float d : { -0.2f, 0.2f }) lathe(m, Vec3(0.98f * s, 0.42f, z + d), { { 0.08f, 0 }, { 0.06f, 0.05f }, { 0.08f, 0.10f }, { 0.06f, 0.15f } }, Vec3(.22f, .16f, .06f), 8);
        }
    }
    if (!whole) { block(m, Vec3(0, 0.66f, 0), X * 1.05f, Y * 0.24f, Z * 2.6f, kUnder * 1.3f); return; }
    block(m, Vec3(-0.78f, 0.64f, 1.3f), X * 0.38f, Y * 0.26f, Z * 1.4f, kUnder * 1.6f); block(m, Vec3(0.80f, 0.66f, -1.7f), X * 0.36f, Y * 0.24f, Z * 1.0f, kUnder * 1.9f);
    rod(m, Vec3(0.82f, 0.66f, 0.1f), Vec3(0.82f, 0.66f, 2.5f), 0.21f, 0.21f, kUnder * 1.7f, 10); block(m, Vec3(-0.80f, 0.68f, -1.8f), X * 0.30f, Y * 0.20f, Z * 0.8f, kUnder * 1.4f);
}

void farCar(Kit& k, const Livery& L, bool cab) {         // from down the tunnel: a lit box
    SimpleMeshData& m = k.mesh(Base, S::Metal, Vec3());
    for (float e : { -1.0f, 1.0f }) {
        auto sheet = [&](SimpleMeshData& to, float out, float a, float b, float y0, float y1, const Vec3& col) { facing(to, X * e, Vec3(e * (kCarWide + out), y0, a), Vec3(e * (kCarWide + out), y0, b), Vec3(e * (kCarWide + out), y1, b), Vec3(e * (kCarWide + out), y1, a), col); };
        sheet(m, 0, -kCarHalf, kCarHalf, kSkirt, kEave, L.body);
        sheet(m, 0.015f, -kCarHalf, kCarHalf, 1.72f, 1.90f, L.stripe);
        for (const auto& v : kWindow) sheet(k.glow(Base, Vec3()), 0.02f, v[0], v[1], kSill, kHead, Vec3(.62f, .60f, .50f));
        for (float d : kDoorAt) for (float q : { -0.33f, 0.33f }) sheet(k.glow(Base, Vec3()), 0.02f, d + q - 0.2f, d + q + 0.2f, 1.95f, 2.76f, Vec3(.55f, .53f, .45f));
        const Panel p = panelOn(kOwn, false, e * kCarHalf, (int)e, 0, 0);
        plate(m, p, -kCarWide, kSkirt, kCarWide, kEave, 0, L.body);
        for (float x : { -0.82f, 0.0f, 0.82f }) if (x == 0.0f || (cab && e > 0)) plate(m, p, x - 0.3f, kSill, x + 0.3f, kHead, 0.01f, kPane);
        if (cab && e > 0) { plate(m, p, -kIn, 1.16f, -0.42f, 1.92f, 0.01f, L.old ? L.body : L.stripe); plate(m, p, 0.42f, 1.16f, kIn, 1.92f, 0.01f, L.old ? L.body : L.stripe); }
    }
    roof(k, L, false);
    running(k, false);
}

// The leaves of the +x side. `way` +1: those that slide to the front, -1 to the back, 0 all.
void leaves(Kit& k, const Livery& L, int way) {
    for (float c : kDoorAt) for (int e : { -1, 1 }) {
        if (way && e != way) continue;
        const float a = e < 0 ? c - kDoorHalf : c, b = a + kDoorHalf, x = kCarWide - 0.055f;
        Wall q{ true, x, 0.03f, a, b, kFloorUp + 0.015f, kDoorTop, L.old ? L.door * 1.6f : L.door, L.door, 3, S::Metal, { { a + 0.12f, b - 0.12f, 1.95f, 2.76f } } };
        q.solid = false; q.shell = false;
        k.wall(kOwn, q);
        k.box(Fine, S::Metal, kOwn, x, kFloorUp + 0.015f, e < 0 ? b - 0.012f : a, x + 0.03f, kDoorTop, e < 0 ? b : a + 0.012f, ink::black, S0 | S1);
        k.box(Close, S::Metal, kOwn, x - 0.008f, 1.5f, a + 0.14f, x, 1.62f, b - 0.14f, ink::yellow * 0.8f, A0);
    }
}

constexpr float kNearCar = 33.0f, kBeside = 17.0f, kSeen = 260.0f;

struct Trains final : NyMover {
    // For each livery: a cab car, a trailer, both from afar, doors shut, and leaves by
    // the way they slide. Then the lamps of a train and the lights of the signals.
    enum { Cab = 0, Trailer, CabFar, TrailerFar, CabSmall, TrailerSmall, Shut, Ahead, Behind_, Each, Head = kLines * Each, Tail, Lens0, Count = Lens0 + 3 };
    Trains() {
        models.resize(Count);
        for (int i = 0; i < kLines; ++i) {
            const Livery& L = kLivery[i];
            auto at = [&](int m) -> NyPart& { return models[(size_t)(i * Each + m)].part; };
            for (int c = 0; c < 2; ++c) {
                const bool cab = c == 0;
                for (Which part : { Body, Small }) at((part == Body ? Cab : CabSmall) + c) = madeBy(part, [&](Kit& k) { sides(k, L); roof(k, L, true); ends(k, L, cab); inside(k, L, cab, i + 2 * c); running(k, true); });
                at(CabFar + c) = madeBy(All, [&](Kit& k) { farCar(k, L, cab); });
            }
            for (int w = 0; w < 3; ++w) at(Shut + w) = madeBy(All, [&](Kit& k) { leaves(k, L, w == 0 ? 0 : w == 1 ? 1 : -1); });
        }
        const Panel p = panelOn(kOwn, false, kCarHalf, 1, 0, 0);
        for (float x : { -0.86f, 0.86f }) {
            rod(models[Head].part.glow, p.at(x, 1.38f, 0.045f), p.at(x, 1.38f, 0.065f), 0.13f, 0.12f, Vec3(1.0f, .95f, .82f), 12);
            for (float h : { 1.38f, 3.0f }) rod(models[Tail].part.glow, p.at(x, h, 0.04f), p.at(x, h, 0.062f), 0.075f, 0.07f, Vec3(1.0f, .04f, .03f), 8);
        }
        const Vec3 aspect[3] = { { 1.0f, .05f, .03f }, { 1.0f, .62f, .06f }, { .08f, 1.0f, .45f } };
        for (int i = 0; i < 3; ++i) rod(models[(size_t)(Lens0 + i)].part.glow, Vec3(0, 0, -0.02f), Vec3(0, 0, 0.02f), 0.075f, 0.07f, aspect[i], 10);
    }

    static bool openTo(const Vec3& eye) {                // near enough to a stair to see down it
        for (const Stair& q : allStairs()) if (lengthSq(q.mouth - eye) < 40.0f * 40.0f) return true;
        return false;
    }
    void update(double seconds, float, const Vec3& eye) override {
        for (NyModel& m : models) m.at.clear();
        if (eye.y > 0.5f && !openTo(eye)) return;        // from the street one hears them and that is all
        for (int t = 0; t < trainCount(); ++t) {
            if (!nysub::running(serviceOf(t))) continue;
            const int line = services()[(size_t)serviceOf(t)].line, base = line * Each, n = carsOf(t);
            // A whole train is on one side of a tunnel's length or the other.
            if (length(car(seconds, t, n / 2).pos - eye) > kSeen + 0.5f * (float)n * kCarPitch) continue;
            for (int i = 0; i < n; ++i) {
                const Car c = car(seconds, t, i);
                const float away = length(c.pos - eye);
                if (away > kSeen) continue;              // there is a bend in every tunnel shorter than that
                const bool cab = i == 0 || i == n - 1, close = away < kNearCar;
                const Vec3 f = normalize(nysub::inside(c, 0, 0, 1) - nysub::inside(c, 0, 0, 0)), r = normalize(cross(Y, f)), u = cross(f, r);
                const Quat q = quatFromBasis(r, u, f), back = quatFromBasis(-r, u, -f);
                models[(size_t)(base + (close ? 0 : (int)CabFar) + (cab ? 0 : 1))].at.push_back(matFromQuatPos(q, c.pos));
                if (cab) models[(size_t)(dot(f, c.dir) > 0.0f ? Head : Tail)].at.push_back(matFromQuatPos(q, c.pos));
                if (!close) continue;
                if (away < kBeside) models[(size_t)(base + CabSmall + (cab ? 0 : 1))].at.push_back(matFromQuatPos(q, c.pos));
                for (float s : { -1.0f, 1.0f }) {
                    const Quat side = s > 0 ? q : back;
                    if (c.door <= 0.0f || dot(c.out, r) * s <= 0.0f) { models[(size_t)(base + Shut)].at.push_back(matFromQuatPos(side, c.pos)); continue; }
                    const Vec3 slide = f * (s * 0.62f * c.door);
                    models[(size_t)(base + Ahead)].at.push_back(matFromQuatPos(side, c.pos + slide));
                    models[(size_t)(base + Behind_)].at.push_back(matFromQuatPos(side, c.pos - slide));
                }
            }
        }
        for (const Parked& p : parked()) {               // in the shed, doors shut
            const float away = length(p.pos - eye);
            if (away > 90.0f) continue;
            const size_t base = (size_t)(p.line * Each);
            const Quat q = Quat::rotY(p.yaw), back = Quat::rotY(p.yaw + PI);
            const bool close = away < kNearCar;
            models[base + (close ? 0 : (size_t)CabFar)].at.push_back(matFromQuatPos(q, p.pos));
            if (!close) continue;
            if (away < kBeside) models[base + (size_t)CabSmall].at.push_back(matFromQuatPos(q, p.pos));
            for (const Quat& d : { q, back }) models[base + (size_t)Shut].at.push_back(matFromQuatPos(d, p.pos));
        }
        for (const Signal& g : signals()) {
            const Way w = wayOf(g.line);
            if (length(w.p(0, 0, g.s) - eye) > kSeen) continue;
            const int a = aspectOf(g, seconds);
            const Vec3 f = w.along() * (float)-g.way;
            models[(size_t)(Lens0 + a)].at.push_back(matFromQuatPos(quatFromBasis(cross(Y, f), Y, f), lens(g, a)));
        }
    }
};
}
}} // namespace pm::nysub

namespace pm {
std::unique_ptr<NyMover> makeNySubway() { return std::make_unique<nysub::Trains>(); }
}
