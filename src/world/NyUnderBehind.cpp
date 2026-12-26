// NyUnderBehind.cpp - what the passengers do not see: the shed at the southern end of
// Eighth Avenue where cars are mended, down the steps at the end of FOUNDRY's eastern
// platform and past the scissors; and the signal room behind a door in the hall of
// TERMINAL, with every train there is as a lamp on the wall.
#include "NyUnder.h"
#include "NySubwayKit.h"
#include <algorithm>
#include <cmath>

namespace pm { namespace nysub {
using namespace nymesh;

namespace {
// ---- the shed: across from the middle of the line, along it ----
constexpr Rect2 kShed{ 8.2f, -806.0f, 21.8f, -736.0f };
constexpr Rect2 kThroat{ 4.6f, -804.0f, 7.9f, -782.0f };
constexpr float kTrackA = 11.0f, kTrackB = 17.2f, kShedHigh = 4.43f;
constexpr Rect2 kPit{ kTrackA - 0.56f, -762.0f, kTrackA + 0.56f, -746.0f };
constexpr float kPitDeep = 1.32f;
constexpr int   kPitSteps = 7;
constexpr float kPitFoot = kPit.s0 + 0.30f * (float)kPitSteps;
float spurA(float s) { return lerpf(2.2f, kTrackA, smoothstep01((s + 808.0f) / 32.0f)); }
float spurB(float s) { return lerpf(kTrackA, kTrackB, smoothstep01((s + 784.0f) / 24.0f)); }
Vec3 arcAt() { return wayOf(kEighth).p(19.6f, -8.28f, -770.0f); }

template <class F> void rails(Kit& k, const Way& w, float s0, float s1, F&& centre, float y, bool ties) {
    for (float s = s0; s < s1 - 0.01f; s += 2.0f) {
        const float e = std::min(s + 2.0f, s1);
        for (float o : { -0.72f, 0.72f }) {
            const Vec3 p = w.p(centre(s) + o, y, s), q = w.p(centre(e) + o, y, e), X = w.across() * 0.036f, down(0, 0.15f, 0);
            SimpleMeshData& m = k.mesh(Base, S::Metal, p);
            facing(m, Vec3(0, 1, 0), p - X, q - X, q + X, p + X, ink::rail * 0.8f);
            for (float f : { -1.0f, 1.0f }) facing(m, X * f, p + X * f, q + X * f, q + X * f - down, p + X * f - down, ink::rust);
        }
        if (ties) for (float t = s + 0.4f; t < e; t += 0.8f) k.box(Fine, S::Wood, w, centre(t) - 1.2f, y - 0.17f, t - 0.12f, centre(t) + 1.2f, y - 0.10f, t + 0.12f, Vec3(.13f, .10f, .075f), Top | S0 | S1 | A0 | A1);
    }
}

// A pair of wheels on their axle, lying where the crane has put them.
void wheels(Kit& k, const Way& w, float a, float y, float s) {
    const Vec3 at = w.p(a, y + 0.43f, s), A = w.across();
    SimpleMeshData& m = k.mesh(Fine, S::Metal, at);
    rod(m, at - A * 0.95f, at + A * 0.95f, 0.075f, 0.075f, ink::steel * 0.7f, 10);
    for (float e : { -0.72f, 0.72f }) {
        rod(m, at + A * (e - 0.06f), at + A * (e + 0.06f), 0.42f, 0.42f, ink::rust * 1.4f, 20);
        rod(m, at + A * (e > 0 ? e - 0.09f : e + 0.05f), at + A * (e > 0 ? e - 0.05f : e + 0.09f), 0.46f, 0.46f, ink::steel * 0.6f, 20);
    }
    k.solid(w, a - 0.95f, y, s - 0.42f, a + 0.95f, y + 0.86f, s + 0.42f, Surface::Metal);
}

void shed(Kit& k) {
    const Way w = wayOf(kEighth);
    const float rail = -9.0f, y = rail - kBed, top = rail + kShedHigh;
    const Vec3 wall(.33f, .34f, .31f), up(0, 1, 0);
    // The throat: from the tunnel's opening to the shed's.
    Chamber c{ kThroat, y, rail + 4.15f, ink::grime, ink::soot, ink::soot };
    c.gaps[0] = { { -804.0f, -792.0f, y, rail + 4.1f } };
    c.gaps[1] = { { -794.0f, -782.0f, y, rail + 4.1f } };
    c.bare = A0 | A1;
    chamber(k, w, c);
    k.solid(w, kThroat.a0, y, -792.0f, kThroat.a0 + 0.06f, rail + 4.1f, -782.0f, Surface::Concrete);
    k.room(w, kThroat, y, rail + 4.1f, 0.06f, 0.9f, "Yard throat");
    // The shed, its floor in pieces round the pit.
    Chamber h{ kShed, y, top, wall, ink::concrete * 0.55f, ink::soot * 1.3f };
    h.gaps[0] = { { -794.0f, -782.0f, y, rail + 4.1f } };
    h.base = false;
    chamber(k, w, h);
    k.deck(w, kShed, y - 0.3f, y, { kPit }, ink::concrete * 0.55f, ink::concrete * 0.55f, Top);
    k.room(w, kShed, y - kPitDeep, top, 0.12f, 0.75f, "Foundry shed");
    // The pit: brick sides, a floor, steps at its southern end.
    const float low = y - kPitDeep;
    k.box(Base, S::Stone, w, kPit.a0, low - 0.1f, kPit.s0, kPit.a1, low, kPit.s1, ink::soot, Top);
    k.solid(w, kPit.a0 - 0.3f, low - 0.4f, kPit.s0 - 0.3f, kPit.a1 + 0.3f, low, kPit.s1 + 0.3f);
    for (int e = 0; e < 2; ++e) {
        const float a = e ? kPit.a1 : kPit.a0, f = e ? 1.0f : -1.0f;
        facing(k.mesh(Base, S::Brick, w.p(a, low, -754.0f)), w.across() * -f, w.p(a, low, kPit.s0), w.p(a, low, kPit.s1), w.p(a, y, kPit.s1), w.p(a, y, kPit.s0), Vec3(.24f, .22f, .19f));
        k.solid(w, e ? a : a - 0.3f, low, kPit.s0 - 0.3f, e ? a + 0.3f : a, y, kPit.s1 + 0.3f);
        for (int i = 0; i < 4; ++i) {                    // lamps in its walls, behind wire
            const Vec3 p = w.p(a - f * 0.03f, low + 0.75f, kPitFoot + 1.8f + 3.4f * (float)i);
            block(k.glow(Fine, p), p, w.across() * 0.02f, up * 0.05f, w.along() * 0.16f, ink::warm);
            if (e == (i & 1)) k.lamp(p - w.across() * (f * 0.3f), ink::warm, 22.0f, 5.0f);
        }
    }
    for (int e = 0; e < 2; ++e) {
        const float s = e ? kPit.s1 : kPit.s0, f = e ? 1.0f : -1.0f;
        facing(k.mesh(Base, S::Brick, w.p(kTrackA, low, s)), w.along() * -f, w.p(kPit.a0, low, s), w.p(kPit.a1, low, s), w.p(kPit.a1, y, s), w.p(kPit.a0, y, s), Vec3(.24f, .22f, .19f));
        k.solid(w, kPit.a0, low, e ? s : s - 0.3f, kPit.a1, y, e ? s + 0.3f : s);
    }
    for (int i = 0; i < kPitSteps; ++i) {
        const float s = kPit.s0 + 0.30f * (float)i, t = y - kPitDeep * (float)(i + 1) / (float)(kPitSteps + 1);
        k.box(Fine, S::Brushed, w, kPit.a0, t - 0.05f, s, kPit.a1, t, s + 0.30f, ink::steel * 0.6f, Top | S1 | Low);
        k.solid(w, kPit.a0, low, s, kPit.a1, t, s + 0.30f, Surface::Metal);
    }
    // Rails: off the main line, over the throat, and from there to the second road.
    rails(k, w, -808.0f, -776.0f, spurA, rail, true);
    rails(k, w, -776.0f, -738.6f, [](float) { return kTrackA; }, rail, false);
    rails(k, w, -784.0f, -760.0f, spurB, rail, true);
    rails(k, w, -760.0f, -738.6f, [](float) { return kTrackB; }, rail, true);
    for (float a : { kTrackA, kTrackB }) {               // where they end
        k.box(Fine, S::Wood, w, a - 1.0f, rail + 0.55f, -738.4f, a + 1.0f, rail + 1.05f, -738.0f, Vec3(.42f, .05f, .03f), Whole);
        for (float e : { -0.72f, 0.72f }) k.box(Fine, S::Metal, w, a + e - 0.09f, y, -738.0f, a + e + 0.09f, rail + 1.05f, -737.7f, ink::rust, Whole);
        k.solid(w, a - 1.0f, y, -738.4f, a + 1.0f, rail + 1.1f, -737.7f, Surface::Wood);
    }
    // The cars that stand here are the railway's own (NySubwayTrain.cpp draws them): solid
    // from the floor of the car up, so one can walk in the pit below.
    for (const Parked& p : parked()) {
        const float a = dot(p.pos - w.o, w.across()), s = dot(p.pos - w.o, w.along());
        k.solid(w, a - kCarWide, rail + 1.0f, s - kCarHalf, a + kCarWide, rail + 3.6f, s + kCarHalf, Surface::Metal);
        for (float e : { -5.2f, 5.2f }) for (float q : { -1.0f, 1.0f }) k.solid(w, a + (q > 0 ? 0.62f : -1.25f), y, s + e - 1.2f, a + (q > 0 ? 1.25f : -0.62f), rail + 1.0f, s + e + 1.2f, Surface::Metal);
    }
    // Columns down the middle, and a crane's beam along the ceiling between them.
    for (float s = -800.0f; s < -740.0f; s += 7.5f) {
        if (s > -783.0f && s < -758.0f) continue;        // the second road crosses there
        k.box(Fine, S::Metal, w, 13.95f, y, s - 0.14f, 14.25f, top, s + 0.14f, Vec3(.40f, .31f, .05f), Round);
        for (int i = 0; i < 3; ++i) k.box(Fine, S::Enamel, w, 13.94f, y + 0.2f + 0.4f * (float)i, s - 0.15f, 14.26f, y + 0.4f + 0.4f * (float)i, s + 0.15f, ink::black, Round);
        k.solid(w, 13.95f, y, s - 0.14f, 14.25f, top, s + 0.14f, Surface::Metal);
    }
    k.box(Fine, S::Metal, w, 8.4f, top - 0.36f, -768.2f, 21.6f, top - 0.04f, -767.9f, Vec3(.42f, .32f, .05f), Round | Low);
    const Vec3 hook = w.p(14.0f, top - 1.5f, -768.05f);
    rod(k.mesh(Fine, S::Brushed, hook), hook, hook + up * 1.2f, 0.02f, 0.02f, ink::steel * 0.5f, 6);
    k.box(Fine, S::Metal, w, 13.6f, top - 0.62f, -768.35f, 14.4f, top - 0.34f, -767.75f, Vec3(.40f, .06f, .04f), Whole);
    rod(k.mesh(Fine, S::Brushed, hook), hook - up * 0.22f, hook, 0.10f, 0.05f, ink::steel * 0.6f, 8);
    // Wheels in a row by the wall; the bench; what is on it.
    for (int i = 0; i < 4; ++i) wheels(k, w, 12.4f + 2.3f * (float)i, y, -803.9f);
    const float b0 = -774.6f, b1 = -765.4f, ba = kShed.a1 - 0.95f;
    k.box(Fine, S::Wood, w, ba, y + 0.86f, b0, kShed.a1, y + 0.93f, b1, ink::wood * 0.8f, Whole);
    for (float s = b0 + 0.2f; s < b1; s += 2.9f) k.box(Fine, S::Brushed, w, ba + 0.06f, y, s - 0.05f, kShed.a1 - 0.05f, y + 0.86f, s + 0.05f, ink::steel * 0.5f, Round);
    k.solid(w, ba, y, b0, kShed.a1, y + 0.93f, b1, Surface::Wood);
    const Panel tools = panelOn(w, true, kShed.a1, -1, 0.5f * (b0 + b1), y);
    plate(k.mesh(Fine, S::Wood, tools.o), tools, -4.4f, 1.15f, 4.4f, 2.25f, 0.02f, Vec3(.16f, .20f, .17f));
    SimpleMeshData& t = k.mesh(Close, S::Metal, tools.o);
    for (int i = 0; i < 22; ++i) {                       // spanners by their size, and the outline of the one somebody has
        const float x = -4.1f + 0.38f * (float)i, l = 0.55f - 0.017f * (float)i;
        const Vec3 col = i == 9 ? ink::white : ink::steel;
        line(t, tools, x, 2.12f, x, 2.12f - l, i == 9 ? 0.004f : 0.016f, 0.035f, col);
        if (i != 9) { disc(t, tools, x, 2.12f, 0.042f, 0.036f, col, 8); disc(t, tools, x, 2.12f - l, 0.032f, 0.036f, col, 8); }
    }
    paintWord(t, tools, "WHO HAS THE 1 1/4?", 0.4f, 1.28f, 0.10f, 0.03f, ink::white * 0.8f, 0.4f);
    for (int i = 0; i < 9; ++i) {                        // on the bench: a vice, tins, a motor with its lid off
        const Vec3 p = w.p(ba + 0.25f + 0.45f * hash01((uint32_t)i * 19u), y + 0.93f, b0 + 0.6f + 0.98f * (float)i);
        if (i == 4) { rod(k.mesh(Fine, S::Metal, p), p + up * 0.20f - w.along() * 0.3f, p + up * 0.20f + w.along() * 0.3f, 0.19f, 0.19f, Vec3(.10f, .20f, .16f), 14); continue; }
        lathe(k.mesh(Close, S::Metal, p), p, { { 0.07f, 0 }, { 0.075f, 0.16f }, { 0.05f, 0.18f }, { 0.0f, 0.18f } }, i & 1 ? Vec3(.44f, .10f, .04f) : Vec3(.08f, .16f, .28f), 10);
    }
    const Panel sign = panelOn(w, false, kShed.s1, -1, 14.8f, y);
    plate(k.mesh(Fine, S::Enamel, sign.o), sign, -2.3f, 2.65f, 2.3f, 3.45f, 0.02f, ink::black);
    paintWord(k.mesh(Close, S::Enamel, sign.o), sign, "DAYS WITHOUT AN ACCIDENT", 0, 3.24f, 0.17f, 0.03f, ink::white);
    paintWord(k.mesh(Close, S::Enamel, sign.o), sign, "3", 0, 2.90f, 0.30f, 0.03f, ink::yellow);
    for (int i = 0; i < 5; ++i) {                        // lockers
        const Panel p = panelOn(w, true, kShed.a0, 1, -778.0f + 0.66f * (float)i, y);
        board(k.mesh(Fine, S::Metal, p.o), p, -0.32f, 0.05f, 0.32f, 1.95f, 0, 0.45f, Vec3(.13f, .20f, .22f) * (0.8f + 0.1f * (float)i));
    }
    k.solid(w, kShed.a0, y, -778.35f, kShed.a0 + 0.45f, y + 1.95f, -775.0f, Surface::Metal);
    for (int i = 0; i < 4; ++i) for (float a : { 14.1f, 20.0f }) {
        const Vec3 p = w.p(a, top - 0.35f, -798.0f + 17.5f * (float)i);
        tubeLight(k, p, w.along(), 0.9f, ink::tube);
        k.lamp(p - up * 0.25f, ink::tube, 105.0f, 14.0f);
    }
    k.place(NyUse::Look, w.p(ba - 0.6f, y, -770.6f), HALF_PI, "The bench: everything has its place, except one", 1.2f);
    k.place(NyUse::Look, w.p(13.0f, y, -741.0f), PI, "Three days. It was nine once", 1.4f);
    k.place(NyUse::Look, w.p(kTrackA, low, -750.0f), 0.0f, "A car from below: brakes, dust, and one lost glove", 1.0f);
}

// ---- the signal room ----
constexpr float kBoardHalf = 2.55f, kRowHigh = 0.335f;
Panel diagram() {
    const SignalRoom q = signalRoom();
    return panelOn(hallWay(q.station), true, q.r.a0, 1, 0.5f * (q.r.s0 + q.r.s1), kHallY);
}
float rowY(int line) { return 2.13f - kRowHigh * (float)line; }
float onBoard(int line, float s) { const LineLook& l = lineOf(line); return lerpf(-kBoardHalf + 0.42f, kBoardHalf - 0.14f, clampf((s - l.s0) / (l.s1 - l.s0), 0.0f, 1.0f)); }

void signals_(Kit& k) {
    const SignalRoom q = signalRoom();
    if (!q.any) return;
    const Way w = hallWay(q.station);
    const Rect2& r = q.r;
    const float y = kHallY, top = kHallTop - 0.05f;
    const Vec3 up(0, 1, 0);
    Chamber c{ r, y, top, Vec3(.40f, .43f, .38f), Vec3(.11f, .13f, .12f), Vec3(.42f, .42f, .39f) };
    c.gaps[1] = { { q.door0, q.door1, y, y + 2.2f } };
    c.bare = A1;                                         // the hall's own wall is the solid one
    chamber(k, w, c);
    k.room(w, r, y, top, 0.16f, 0.9f, "Signal room");
    const Panel p = diagram();
    board(k.mesh(Fine, S::Brushed, p.o), p, -kBoardHalf - 0.08f, 0.52f, kBoardHalf + 0.08f, 2.42f, 0, 0.10f, ink::steel * 0.5f);
    plate(k.mesh(Fine, S::Metal, p.o), p, -kBoardHalf, 0.58f, kBoardHalf, 2.36f, 0.104f, Vec3(.022f, .045f, .036f));
    SimpleMeshData& m = k.mesh(Close, S::Metal, p.o);
    for (int ln = 0; ln < kLines; ++ln) {
        const float h = rowY(ln);
        int first = 0;
        for (size_t i = 0; i < services().size(); ++i) if (services()[i].line == ln && !services()[i].inner) first = (int)i;
        bullet(m, p, first, -kBoardHalf + 0.17f, h, 0.075f, 0.108f);
        const float a = onBoard(ln, lineOf(ln).s0), b = onBoard(ln, lineOf(ln).s1);
        for (float o : { -0.038f, 0.038f }) if (ln != kShuttleLine || o > 0) line(m, p, a, h + (ln == kShuttleLine ? 0.0f : o), b, h + (ln == kShuttleLine ? 0.0f : o), 0.008f, 0.107f, lineOf(ln).col * 1.3f + Vec3(.06f, .06f, .06f));
        const std::vector<int> on = onLine(ln);
        for (size_t i = 0; i < on.size(); ++i) {
            const Station& t = stationAt(on[i]);
            const float x = onBoard(ln, t.mid), wide = 0.46f, high = std::min(0.034f, 0.034f * wide / wordWide(t.name, 0.034f));
            line(m, p, x, h - 0.075f, x, h + 0.075f, 0.006f, 0.109f, t.stops() ? ink::white : ink::red);
            paintWord(m, p, t.name, clampf(x, -kBoardHalf + 0.52f, kBoardHalf - 0.24f), h + (i & 1 ? -0.125f : 0.115f), high, 0.108f, ink::white * 0.85f);
        }
    }
    // The desk before it: levers with coloured handles, telephones, tea.
    const float d0 = r.a0 + 1.35f, d1 = d0 + 0.75f, s0 = r.s0 + 0.55f, s1 = r.s1 - 1.35f;
    k.box(Fine, S::Metal, w, d0, y, s0, d1, y + 0.74f, s1, Vec3(.16f, .20f, .18f), Round);
    k.box(Fine, S::Wood, w, d0 - 0.05f, y + 0.74f, s0 - 0.05f, d1 + 0.05f, y + 0.78f, s1 + 0.05f, ink::wood * 0.7f, Whole);
    k.solid(w, d0 - 0.05f, y, s0 - 0.05f, d1 + 0.05f, y + 0.78f, s1 + 0.05f, Surface::Metal);
    for (int i = 0; i < 14; ++i) {
        const float s = lerpf(s0 + 0.25f, s1 - 0.95f, (float)i / 13.0f);
        const bool thrown = hash01((uint32_t)i * 31u) < 0.4f;
        const Vec3 b = w.p(d0 + 0.18f, y + 0.78f, s), e = b + up * 0.24f + w.across() * (thrown ? -0.10f : 0.08f);
        bar(k.mesh(Close, S::Brushed, b), b, e, 0.010f, ink::steel);
        ball(k.mesh(Close, S::Enamel, b), e, Vec3(0.022f, 0.03f, 0.022f), i % 3 == 0 ? ink::red : i % 3 == 1 ? ink::black * 2.0f : ink::yellow, 4, 8);
    }
    for (int i = 0; i < 2; ++i) {
        const Vec3 t = w.p(d0 + 0.45f, y + 0.78f, s1 - 0.62f + 0.32f * (float)i);
        block(k.mesh(Close, S::Enamel, t), t + up * 0.045f, w.across() * 0.09f, up * 0.045f, w.along() * 0.09f, i ? ink::red : ink::black);
        bar(k.mesh(Close, S::Enamel, t), t + up * 0.12f - w.along() * 0.10f, t + up * 0.12f + w.along() * 0.10f, 0.022f, i ? ink::red : ink::black);
    }
    const Vec3 tea = w.p(d0 + 0.55f, y + 0.78f, 0.5f * (s0 + s1) - 0.3f);
    lathe(k.mesh(Close, S::Moulded, tea), tea, { { 0.03f, 0 }, { 0.042f, 0.09f }, { 0.038f, 0.09f }, { 0.0f, 0.075f } }, ink::white, 10);
    // His chair; a calendar; a rule of the house.
    const float cs = 0.5f * (s0 + s1), ca = d1 + 0.45f;
    k.box(Fine, S::Metal, w, ca - 0.21f, y + 0.41f, cs - 0.21f, ca + 0.21f, y + 0.445f, cs + 0.21f, Vec3(.10f, .10f, .11f), Whole);
    k.box(Fine, S::Metal, w, ca + 0.19f, y + 0.62f, cs - 0.19f, ca + 0.22f, y + 0.95f, cs + 0.19f, Vec3(.10f, .10f, .11f), Whole);
    for (float e : { -0.16f, 0.16f }) for (float f : { -0.16f, 0.16f }) bar(k.mesh(Fine, S::Brushed, w.p(ca, y, cs)), w.p(ca + e, y, cs + f), w.p(ca + e, y + (e > 0 ? 0.95f : 0.42f), cs + f), 0.012f, ink::steel);
    const Panel n = panelOn(w, false, r.s0, 1, 0.5f * (r.a0 + r.a1) + 0.3f, y);
    plate(k.mesh(Fine, S::Moulded, n.o), n, -0.55f, 1.25f, 0.55f, 1.95f, 0.012f, ink::white);
    paintWord(k.mesh(Close, S::Moulded, n.o), n, "IF IT IS RED", 0, 1.74f, 0.11f, 0.018f, ink::red);
    paintWord(k.mesh(Close, S::Moulded, n.o), n, "IT IS NOT MY FAULT", 0, 1.48f, 0.075f, 0.018f, ink::black);
    const Vec3 l = w.p(0.5f * (r.a0 + r.a1) + 0.5f, top - 0.12f, 0.5f * (r.s0 + r.s1));
    tubeLight(k, l, w.along(), 0.9f, ink::tube);
    k.lamp(l - up * 0.2f, ink::tube, 34.0f, 6.0f);
    k.place(NyUse::Look, w.p(d1 + 0.55f, y, cs + 1.0f), w.ns ? -HALF_PI : 0.0f, "Every lamp is a train. White runs, yellow stands at a platform, red is in trouble", 1.3f);
    // On its door, from the hall: it stands open, the lock went years ago.
    const Panel sign = panelOn(w, true, -hallOf(q.station).half, 1, 0.5f * (q.door0 + q.door1), y);
    plate(k.mesh(Fine, S::Enamel, sign.o), sign, -0.42f, 2.27f, 0.42f, 2.47f, 0.02f, ink::red);
    paintWord(k.mesh(Close, S::Enamel, sign.o), sign, "SIGNALS", 0, 2.37f, 0.11f, 0.026f, ink::white);
}

// ---- what moves there ----
struct Behind_ final : NyMover {
    enum { Runs = 0, Stands_, Held, Arc, Count };
    Behind_() {
        models.resize(Count);
        const Vec3 col[3] = { Vec3(.95f, .95f, .85f), Vec3(1.0f, .62f, .08f), Vec3(1.0f, .06f, .04f) };
        for (int i = 0; i < 3; ++i) rod(models[(size_t)i].part.glow, Vec3(0, 0, 0), Vec3(0, 0, 0.012f), 0.021f, 0.017f, col[i], 10);
        ball(models[Arc].part.glow, Vec3(), Vec3(0.05f, 0.05f, 0.05f), Vec3(.75f, .85f, 1.0f), 5, 8);
    }
    void update(double seconds, float, const Vec3& eye) override {
        for (NyModel& m : models) m.at.clear();
        if (eye.y > -1.5f) return;
        const float arc = weldingAt(seconds);
        if (arc > 0.0f && length(arcAt() - eye) < 60.0f) models[Arc].at.push_back(matFromQuatPos(Quat(), arcAt()));
        const SignalRoom q = signalRoom();
        if (!q.any) return;
        const Panel p = diagram();
        if (length(p.o - eye) > 12.0f) return;
        const Quat turn = quatFromBasis(cross(Vec3(0, 1, 0), p.n), Vec3(0, 1, 0), p.n);
        for (int t = 0; t < trainCount(); ++t) {
            const int k = serviceOf(t), ln = services()[(size_t)k].line;
            if (!running(k)) continue;
            const Car c = car(seconds, t, carsOf(t) / 2);
            const Way w = wayOf(ln);
            const bool up = dot(c.dir, w.along()) > 0.0f;
            const float o = ln == kShuttleLine ? 0.0f : up ? -0.038f : 0.038f;
            models[held(seconds, k) ? Held : c.station >= 0 ? Stands_ : Runs].at.push_back(matFromQuatPos(turn, p.at(onBoard(ln, dot(c.pos - w.o, w.along())), rowY(ln) + o, 0.110f)));
        }
    }
};
}

const std::vector<Parked>& parked() {
    static const std::vector<Parked> all = [] {
        const Way w = wayOf(kEighth);
        return std::vector<Parked>{ { w.p(kTrackA, -9.0f, -753.0f), 0.0f, kEighth }, { w.p(kTrackB, -9.0f, -749.0f), PI, kFifth } };
    }();
    return all;
}
float weldingAt(double seconds) {                        // a minute's work, a minute's looking at it; in bursts, and never steady
    const double m = std::fmod(seconds, 74.0), b = std::fmod(m, 6.5);
    if (m > 40.0 || b > 4.2) return 0.0f;
    const float h = hash01((uint32_t)(int64_t)(seconds * 24.0));
    return h < 0.12f ? 0.0f : 0.45f + 0.55f * h;
}
Vec3 weldingPlace() { return arcAt(); }
SignalRoom signalRoom() {
    static const SignalRoom r = [] {
        SignalRoom q;
        q.station = 2;
        const Hall h = hallOf(2);
        const float thick = 0.3f, a1 = -h.half - thick;
        q.r = { a1 - 4.1f, h.s1 - 6.6f, a1, h.s1 - 0.9f };
        q.door0 = q.r.s1 - 1.55f; q.door1 = q.r.s1 - 0.30f;
        q.any = true;
        return q;
    }();
    return r;
}
Vec3 signalSeat(float& yaw) {                            // facing his wall, over the desk
    const SignalRoom q = signalRoom();
    yaw = -HALF_PI;
    return hallWay(q.station).p(q.r.a0 + 1.35f + 0.75f + 0.45f, kHallY, 0.5f * (q.r.s0 + 0.55f + q.r.s1 - 1.35f));
}
const std::vector<NyRect>& behindGround() {
    static const std::vector<NyRect> all = [] {
        const SignalRoom q = signalRoom();
        return std::vector<NyRect>{ wayOf(kEighth).rect(12.0f, kShed.s0 - 0.4f, kShed.a1 + 0.4f, kShed.s1 + 0.4f), hallWay(q.station).rect(q.r.a0 - 0.4f, q.r.s0 - 0.4f, q.r.a1 + 0.4f, q.r.s1 + 0.4f) };
    }();
    return all;
}
bool shedOpening(int line, float s) { return line == kEighth && s > kThroat.s0 - 4.0f && s < kShed.s1 + 4.0f; }
void layBehind(Kit& k) { shed(k); signals_(k); }
std::unique_ptr<NyMover> makeNyUnderBehind() { return std::make_unique<Behind_>(); }

}} // namespace pm::nysub
