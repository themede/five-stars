// The district stops; the city does not. Rows of buildings in depth on all four
// sides, the other bank of the river, two more bridges and a line of hills. None of
// it is ever nearer than about 60 m on foot and most is past 500, so relief is a metre deep
// - it has to survive the depth buffer at a mile - and faces turned away from the
// district are not made at all.
#include "NyHarbourFar.h"
#include "NyHarbourKit.h"
#include "Queens.h"

namespace pm {
namespace nyharbour {
using namespace nykit;
namespace {
const Vec3 kPane(.055f, .065f, .08f), kRoof(.12f, .12f, .125f), kSteel(.17f, .22f, .25f), kIron(.07f, .075f, .08f),
           kStone(.48f, .45f, .39f);
const Vec3 kMasonry[8] = { { .34f, .20f, .15f }, { .42f, .28f, .20f }, { .50f, .43f, .34f }, { .28f, .18f, .15f },
                           { .56f, .52f, .44f }, { .38f, .33f, .28f }, { .46f, .24f, .17f }, { .33f, .32f, .31f } };

constexpr float kNorthEnd = 945.0f, kBehind = 2782.0f;       // of the borough: past its last street, past its last avenue

struct Far {
    NyPatches land{ 600.0f, 0.0f };
    uint32_t rng = 0x7A31u;
    Vec3 back;                                 // the way nobody ever looks from
    float relief = 1.0f;

    // The third borough stands where some of this was drawn. It is still drawn, on a
    // sheet nobody sees, so that the random numbers after it do not move.
    bool   borough = false;
    NyPart nowhere;
    NyPart& at(const Vec3& p) { return borough && queens::covers(p.x, p.z) ? nowhere : land.at(p); }

    // Four walls less the back one, and a roof.
    void shell(SimpleMeshData& m, const Vec3& c, const Vec3& h, const Vec3& col) {
        for (int i = 0; i < 4; ++i) {
            const Vec3 o = heading(HALF_PI * (float)i), r = cross(kUp, o);
            if (dot(o, back) > 0.5f) continue;
            const Vec3 f = c + o * std::fabs(dot(o, h)), a = r * std::fabs(dot(r, h)), b = kUp * h.y;
            facing(m, o, f - a - b, f + a - b, f + a + b, f - a + b, col);
        }
        const Vec3 t = c + kUp * h.y, x(h.x, 0, 0), z(0, 0, h.z);
        facing(at(c).of(NySkin::Roofing), kUp, t - x - z, t + x - z, t + x + z, t - x + z, kRoof);
    }
    // Upright strips of glass, and the floors laid over them: a grid of windows for two
    // triangles a line. A few of them are lit.
    void windows(NyPart& p, const Vec3& c, const Vec3& h, const Vec3& wallCol, NySkin skin, float bay, float storey, bool ribbon) {
        for (int i = 0; i < 4; ++i) {
            const Vec3 o = heading(HALF_PI * (float)i), r = cross(kUp, o);
            if (dot(o, back) > 0.5f) continue;
            const float run = std::fabs(dot(r, h)) - 1.2f, dist = std::fabs(dot(o, h));
            if (run < 2.0f) continue;
            const int n = std::min(9, std::max(1, (int)(2 * run / bay))), floors = std::min(13, std::max(1, (int)((2 * h.y - 3.0f) / storey)));
            const float step = 2 * run / (float)n, rise = (2 * h.y - 3.0f) / (float)floors;
            const Vec3 g = c + o * (dist + .5f * relief), b = c + o * (dist + relief) - kUp * (h.y - 1.0f);
            auto sheet = [&](SimpleMeshData& m, const Vec3& q, float w, float t, const Vec3& col) {
                facing(m, o, q - r * w - kUp * t, q + r * w - kUp * t, q + r * w + kUp * t, q - r * w + kUp * t, col);
            };
            if (ribbon) sheet(p.of(NySkin::Metal), g, run, h.y - 1.5f, kPane);
            else for (int k = 0; k < n; ++k) sheet(p.of(NySkin::Metal), g + r * (-run + step * ((float)k + .5f)), step * .28f, h.y - 1.5f, kPane);
            for (int k = 1; k < floors; ++k) sheet(p.of(skin), b + kUp * (rise * (float)k), run + .3f, rise * (ribbon ? .20f : .23f), wallCol);
            for (int k = 0; k < 4; ++k) {
                const Vec3 q = b + r * (-run + step * ((float)dice(rng, n) + .5f)) + kUp * (rise * ((float)dice(rng, floors) + .5f));
                sheet(p.glow, q, step * .22f, rise * .2f, rnd(rng) < .7f ? Vec3(.75f, .56f, .30f) : Vec3(.55f, .62f, .68f));
            }
        }
    }
    void building(const Vec3& foot, float hx, float hz, float high) {
        NyPart& p = at(foot);
        const int kind = high > 75 ? dice(rng, 4) : high > 34 ? 5 + dice(rng, 3) : 8;
        const Vec3 col = kMasonry[dice(rng, 8)] * pick(rng, .85f, 1.1f);
        const NySkin skin = high < 40 && rnd(rng) < .5f ? NySkin::Brick : NySkin::Stone;
        const float bay = pick(rng, 4.2f, 6.5f), storey = std::max(3.6f, high / 13.0f);
        auto tier = [&](float y0, float y1, float k, NySkin s, const Vec3& tint, bool ribbon) {
            const Vec3 c = foot + kUp * (.5f * (y0 + y1)), h(hx * k, .5f * (y1 - y0), hz * k);
            shell(p.of(s), c, h, tint);
            windows(p, c, h, tint, s, bay, storey, ribbon);
        };
        if (kind <= 1) {                                               // stepped back, with a crown
            const float a = high * pick(rng, .35f, .5f), b = high * pick(rng, .68f, .8f);
            tier(0, a, 1, skin, col, false);
            tier(a, b, .76f, skin, col, false);
            tier(b, high, .5f, skin, col, false);
            const float r = std::min(hx, hz) * .5f;
            if (kind == 0) rod(p.of(NySkin::Metal), foot + kUp * high, foot + kUp * (high + r * 3.2f), r * .9f, .5f, Vec3(.20f, .30f, .26f), 8);
            else { rod(p.of(NySkin::Brushed), foot + kUp * high, foot + kUp * (high * 1.16f), 1.1f, .5f, kSteel, 5); }
        } else if (kind <= 3) {                                        // a glass slab, floors as bands
            const Vec3 t = kind == 2 ? Vec3(.20f, .24f, .28f) : Vec3(.36f, .37f, .36f);
            tier(0, high, 1, NySkin::Metal, t, true);
            shell(p.of(NySkin::Metal), foot + kUp * (high + 2.5f), Vec3(hx * .6f, 2.5f, hz * .6f), t * .6f);
        } else if (kind == 5 || kind == 4) {                           // public housing: a cross of two slabs
            const Vec3 c = foot + kUp * (.5f * high);
            for (int i = 0; i < 2; ++i) {
                const Vec3 h = i ? Vec3(hx * .42f, .5f * high - .3f, hz) : Vec3(hx, .5f * high, hz * .42f);
                shell(p.of(NySkin::Brick), c, h, col);
                windows(p, c, h, col, NySkin::Brick, bay, storey, false);
            }
            shell(p.of(NySkin::Brick), foot + kUp * (high + 2), Vec3(4, 2, 3), col * .8f);
        } else {
            tier(0, high, 1, skin, col, false);
            const Vec3 t = foot + Vec3(pick(rng, -.4f, .4f) * hx, high, pick(rng, -.4f, .4f) * hz);
            if (rnd(rng) < .6f) {                                      // a water tank on its legs
                for (float s : { -1.3f, 1.3f }) rod(p.of(NySkin::Ironwork), t + Vec3(s, 0, 0), t + Vec3(s, 3, 0), .35f, .35f, kIron, 4);
                lathe(p.of(NySkin::Wood), t + kUp * 3, { { 2.2f, 0 }, { 2.0f, 4.0f }, { 0, 5.6f } }, Vec3(.24f, .16f, .11f), 8);
            } else shell(p.of(skin), t + kUp * 1.8f, Vec3(3, 1.8f, 3), col * .8f);
        }
    }
    // A row along x or z at depth `v`, taller round the places in `peaks` (position, height, spread).
    struct Peak { float u, high, wide; };
    void row(bool alongX, float v, float depth, float u0, float u1, float lo, float hi, float gap, const std::vector<Peak>& peaks) {
        for (float u = u0; u < u1; ) {
            const float w = pick(rng, 17, 34), d = pick(rng, .5f, .85f) * depth;
            float high = pick(rng, lo, hi);
            for (const Peak& k : peaks) high += k.high * std::exp(-sq((u - k.u) / k.wide)) * pick(rng, .35f, 1.0f);
            const float off = v + pick(rng, -.15f, .15f) * depth;
            building(alongX ? Vec3(u + .5f * w, 0, off) : Vec3(off, 0, u + .5f * w), alongX ? .5f * w : .5f * d, alongX ? .5f * d : .5f * w, high);
            u += w + pick(rng, .15f, 1.0f) * gap;
        }
    }
    // Wooded hills: a crest that wanders, a slope to the front of it.
    void hills(const Vec3& a, const Vec3& b, const Vec3& front, float high, float deep, int n) {
        const float s0 = pick(rng, 0, 6), s1 = pick(rng, 0, 6);
        auto crest = [&](float t) { return high * (.55f + .25f * std::sin(t * 9 + s0) + .16f * std::sin(t * 23 + s1) + .06f * std::sin(t * 61)); };
        for (int i = 0; i < n; ++i) {
            const float t0 = (float)i / (float)n, t1 = (float)(i + 1) / (float)n;
            const Vec3 p = lerp(a, b, t0), q = lerp(a, b, t1);
            const float share[4] = { 0, .30f, .72f, 1 }, rise[4] = { 0, .22f, .80f, 1 };
            for (int k = 0; k < 3; ++k) {
                auto v = [&](const Vec3& o, float t, int j) { return o + front * (deep * (1 - share[j])) + kUp * (crest(t) * rise[j] * (1 + .12f * std::sin(t * 90 + (float)j * 2))); };
                const Vec3 col = Vec3(.105f, .098f, .052f) * (.86f + .12f * (float)k);
                facing(at(p).of(NySkin::Woods), front + kUp, v(p, t0, k), v(q, t1, k), v(q, t1, k + 1), v(p, t0, k + 1), col);
            }
        }
    }
};

void warehouses(Far& f) {
    // Up the river from the borough's last street: sheds end on to the water, chimneys, a power house.
    uint32_t& rng = f.rng;
    int i = 0;
    for (float z = kNorthEnd; z < 1860; ++i) {
        const float w = pick(rng, 26, 52);
        const float mid = z + .5f * w;
        z += w + pick(rng, 4, 16);
        NyPart& p = f.at(Vec3(kBankX + 30, 0, mid));
        const float hx = pick(rng, 9, 15), high = pick(rng, 8, 19), x = kBankX + 9.0f + hx;
        const Vec3 col = kMasonry[dice(rng, 8)], c(x, .5f * high + 1, mid), h(hx, .5f * high, .5f * w);
        f.shell(p.of(NySkin::Brick), c, h, col);
        f.windows(p, c, h, col, NySkin::Brick, 5.0f, 4.2f, false);
        if (i % 3 == 0)                                                // a saw-tooth roof, its glass to the north
            for (float t = -.5f * w; t < .5f * w - 5; t += 6.5f) {
                const Vec3 a(x - hx, high + 1, mid + t), b(x + hx, high + 1, mid + t), u(0, 3.2f, 6.2f), e(0, 0, 6.2f);
                facing(p.of(NySkin::Metal), Vec3(0, 1, -.5f), a, b, b + u, a + u, kRoof);
                facing(p.of(NySkin::Metal), Vec3(0, 0, 1), a + e, b + e, b + u, a + u, kPane * 1.6f);
                tri(p.of(NySkin::Brick), Vec3(-1, 0, 0), a, a + e, a + u, col);
            }
        else if (i % 3 == 1)
            for (float s : { -1.0f, 1.0f }) {
                facing(p.of(NySkin::Metal), Vec3(0, 1, s), Vec3(x - hx, high + 1, mid + s * .5f * w), Vec3(x + hx, high + 1, mid + s * .5f * w), Vec3(x + hx, high + 6, mid), Vec3(x - hx, high + 6, mid), Vec3(.20f, .13f, .10f));
                tri(p.of(NySkin::Brick), Vec3(-1, 0, 0), Vec3(x - hx, high + 1, mid - .5f * w), Vec3(x - hx, high + 1, mid + .5f * w), Vec3(x - hx, high + 6, mid), col);
            }
        if (i % 5 == 2) {
            const float t = pick(rng, 34, 58);
            const Vec3 b(x + hx + 5, 0, mid);
            lathe(p.of(NySkin::Brick), b, { { 2.6f, 0 }, { 1.7f, t }, { 2.1f, t + .3f }, { 2.1f, t + 1.6f }, { 0, t + 1.4f } }, col * .9f, 10);
        }
        if (i % 4 == 1) {                                              // a finger of a pier in front
            const Vec3 q(kBankX - 13, .1f, mid);
            box(p.of(NySkin::Wood), q, Vec3(13, .8f, 5), Vec3(.24f, .19f, .14f));
            for (float s : { -4.6f, 4.6f }) for (float k = -12; k < 13; k += 6) rod(p.of(NySkin::Wood), Vec3(q.x + k, -3, mid + s), Vec3(q.x + k, 1.6f, mid + s), .45f, .45f, Vec3(.13f, .10f, .08f), 5);
        }
    }
    // The power house: four stacks in a line, hooped in white.
    {
        const Vec3 c(kBankX + 84, 0, 1290);
        NyPart& p = f.at(c);
        const Vec3 h(22, 17, 46), col(.36f, .21f, .15f);
        f.shell(p.of(NySkin::Brick), c + kUp * h.y, h, col);
        f.windows(p, c + kUp * h.y, h, col, NySkin::Brick, 9, 11, false);
        for (int k = 0; k < 4; ++k) {
            const Vec3 b = c + Vec3(2, 34, -33 + 22.0f * (float)k);
            lathe(p.of(NySkin::Brick), b, { { 3.6f, 0 }, { 2.7f, 62 } }, Vec3(.50f, .46f, .40f), 12);
            for (float y : { 46.0f, 54.0f }) lathe(p.of(NySkin::Metal), b, { { 3.9f, y }, { 3.8f, y + 4 } }, Vec3(.42f, .08f, .06f), 12);
            lathe(p.glow, b, { { .9f, 62 }, { .9f, 63.2f }, { 0, 63.5f } }, Vec3(.85f, .05f, .03f), 6);
        }
    }
    // Churches, their spires over the roofs behind the borough.
    for (float z : { -560.0f, -120.0f, 410.0f, 1015.0f }) {
        const Vec3 c(z > kNorthEnd ? kBankX + 118 : kBehind + 62, 0, z);
        NyPart& p = f.at(c);
        SimpleMeshData& m = p.of(NySkin::Stone);
        f.shell(m, c + Vec3(17, 9, 0), Vec3(15, 9, 7), kStone);
        for (float s : { -1.0f, 1.0f }) facing(p.of(NySkin::Metal), Vec3(0, 1, s), c + Vec3(2, 18, s * 7.6f), c + Vec3(32, 18, s * 7.6f), c + Vec3(32, 27, 0), c + Vec3(2, 27, 0), Vec3(.17f, .24f, .22f));
        f.shell(m, c + kUp * 18, Vec3(4.2f, 18, 4.2f), kStone);
        rod(p.of(NySkin::Metal), c + kUp * 36, c + kUp * 68, 5.4f, .2f, Vec3(.20f, .33f, .28f), 8);
        for (float a : { -3.6f, 3.6f }) for (float b : { -3.6f, 3.6f }) rod(m, c + Vec3(a, 36, b), c + Vec3(a, 43, b), 1.0f, .1f, kStone, 5);
        facing(p.of(NySkin::Metal), Vec3(-1, 0, 0), c + Vec3(-4.9f, 22, -1.6f), c + Vec3(-4.9f, 22, 1.6f), c + Vec3(-4.9f, 31, 1.2f), c + Vec3(-4.9f, 31, -1.2f), kPane);
    }
}

void otherBank(Far& f) {
    // The bulkhead, with a gap for the dock, and the pontoons the ferry puts in at.
    NyPart& p = f.at(Vec3(kBankX, 0, 0));
    auto quay = [&](const Vec3& c, const Vec3& h) { box(f.at(c).of(NySkin::Stone), c, h, Vec3(.36f, .35f, .33f)); };
    for (float z = kings::kDockZ1; z < 1990; z += 280) quay(Vec3(kBankX - .4f, -5.75f, z + 140), Vec3(.6f, 5.7f, 140));
    for (float z = kings::kBeachZ; z < kings::kDockZ0; z += 230) quay(Vec3(kBankX - .4f, -5.75f, z + 115), Vec3(.6f, 5.7f, 115));
    const float in = .5f * (kings::kDockX - kBankX);
    for (float s : { -1.0f, 1.0f }) quay(Vec3(kBankX + in, -5.75f, s > 0 ? kings::kDockZ1 - .4f : kings::kDockZ0 + .4f), Vec3(in, 5.7f, .6f));
    quay(Vec3(kings::kDockX - .4f, -5.75f, .5f * (kings::kDockZ0 + kings::kDockZ1)), Vec3(.6f, 5.7f, .5f * (kings::kDockZ1 - kings::kDockZ0)));
    SimpleMeshData& m = p.of(NySkin::Metal);
    SimpleMeshData& w = p.of(NySkin::Wood);
    for (float s : { -1.0f, 1.0f }) {
        box(m, Vec3(kBankX + 5, 1.4f, s * kSlipZ), Vec3(5.5f, .35f, 3.6f), kIron);
        for (float k : { -4.0f, 4.0f }) beam(m, Vec3(kBankX + 5, 1, s * kSlipZ + k), Vec3(kBankX + 5, 11, s * kSlipZ + k), .35f, kSteel);
        beam(m, Vec3(kBankX + 5, 11, s * kSlipZ - 4.3f), Vec3(kBankX + 5, 11, s * kSlipZ + 4.3f), .45f, kSteel);
        for (float k : { 4.0f, 24.2f })
            for (float x = kBankX - 66; x < kBankX; x += 5.5f) rod(w, Vec3(x, kBed, s * k), Vec3(x, 2.6f, s * k), .42f, .38f, Vec3(.14f, .11f, .085f), 6);
        for (float k : { 4.0f, 24.2f }) box(w, Vec3(kBankX - 35, .5f, s * k), Vec3(33, .8f, .3f), Vec3(.20f, .16f, .12f));
    }
}

// Two planes of girder from x0 to x1: chords given by height, panels braced both ways.
template <class Low, class High>
void truss(Far& f, float z, float half, float x0, float x1, int panels, float thick, const Vec3& col, Low low, High high) {
    for (int i = 0; i < panels; ++i) {
        const float a = lerpf(x0, x1, (float)i / (float)panels), b = lerpf(x0, x1, (float)(i + 1) / (float)panels);
        SimpleMeshData& m = f.at(Vec3(a, 0, z)).of(NySkin::RivetPlate);
        for (float s : { -half, half }) {
            const Vec3 la(a, low(a), z + s), lb(b, low(b), z + s), ha(a, high(a), z + s), hb(b, high(b), z + s);
            beam(m, la, lb, thick, col); beam(m, ha, hb, thick, col);
            if (ha.y - la.y > 2) beam(m, la, ha, thick * .7f, col);
            if (i & 1) beam(m, ha, lb, thick * .7f, col); else beam(m, la, hb, thick * .7f, col);
        }
    }
}

void suspensionBridge(Far& f, float z) {
    const float x0 = 880, x1 = 1600, deck = 42, top = 104, half = 13;
    const Vec3 grey(.25f, .30f, .33f);
    for (float x : { x0, x1 }) {
        SimpleMeshData& m = f.at(Vec3(x, 0, z)).of(NySkin::RivetPlate);
        box(f.at(Vec3(x, 0, z)).of(NySkin::Stone), Vec3(x, -2, z), Vec3(10, 10, 24), kStone);
        for (float s : { -half, half }) for (float e : { -3.2f, 3.2f }) beam(m, Vec3(x + e, 8, z + s), Vec3(x + e * .6f, top, z + s), 1.1f, grey);
        for (float y : { 34.0f, 58.0f, 80.0f, top - 1 }) box(m, Vec3(x, y, z), Vec3(3.6f, 1.4f, half), grey);
        for (float y : { 8.0f, 58.0f, 80.0f })
            for (float s : { -1.0f, 1.0f }) beam(m, Vec3(x, y, z - s * half), Vec3(x, y + 22, z + s * half), .8f, grey);
        lathe(f.at(Vec3(x, 0, z)).glow, Vec3(x, top + 1, z), { { 1.2f, 0 }, { 1.2f, 2 }, { 0, 2.6f } }, Vec3(.85f, .05f, .03f), 6);
    }
    auto cable = [&](float x) {
        if (x < x0) return lerpf(deck + 1, top, (x - 560) / (x0 - 560));
        if (x > x1) return lerpf(top, deck + 1, (x - x1) / 320);
        return deck + 6 + (top - deck - 6) * sq((x - .5f * (x0 + x1)) / (.5f * (x1 - x0)));
    };
    for (float x = 560; x < 1919; x += 20)
        for (float s : { -half, half }) {
            SimpleMeshData& m = f.at(Vec3(x, 0, z)).of(NySkin::RivetPlate);
            beam(m, Vec3(x, cable(x), z + s), Vec3(x + 20, cable(x + 20), z + s), .7f, grey);
            if (cable(x) > deck + 5) beam(m, Vec3(x, deck, z + s), Vec3(x, cable(x), z + s), .22f, grey);
            if (((int)x / 20) % 4 == 0) lathe(f.at(Vec3(x, 0, z)).glow, Vec3(x, cable(x) + .8f, z + s), { { .7f, 0 }, { .7f, 1.0f }, { 0, 1.4f } }, Vec3(.60f, .66f, .72f), 5);
        }
    truss(f, z, half, 300, 2160, 62, .65f, grey, [&](float) { return deck - 7; }, [&](float) { return deck; });
    for (float x = 300; x < 2160; x += 310) box(f.at(Vec3(x, 0, z)).of(NySkin::RivetPlate), Vec3(x + 155, deck + .3f, z), Vec3(155, .5f, half + .6f), Vec3(.15f, .15f, .16f));
    for (float x = 320; x < 2170; x += 60) {
        if (x > 760 && x < kBankX - 5) continue;
        for (float s : { -9.0f, 9.0f }) box(f.at(Vec3(x, 0, z)).of(NySkin::Stone), Vec3(x, 17, z + s), Vec3(2.2f, 17.6f, 2.6f), kStone);
    }
}

void cantileverBridge(Far& f, float z) {
    const float a = 910, b = 1600, deck = 38, half = 12;
    const Vec3 brown(.29f, .23f, .18f);
    // Heavy over the two piers, thin at the ends and where the arms meet.
    auto depth = [&](float x) {
        const float d = std::min(std::fabs(x - a), std::fabs(x - b));
        return 11 + 48 * sq(std::max(0.0f, 1 - d / 285));
    };
    truss(f, z, half, 580, 1930, 48, 1.0f, brown, [&](float x) { return deck - .22f * depth(x); }, [&](float x) { return deck + .78f * depth(x); });
    for (float x : { 748.0f, 1086.0f, 1424.0f, 1762.0f }) box(f.at(Vec3(x, 0, z)).of(NySkin::RivetPlate), Vec3(x, deck, z), Vec3(169, .8f, half), Vec3(.15f, .15f, .16f));
    for (float x : { a, b }) {
        NyPart& p = f.at(Vec3(x, 0, z));
        for (float s : { -half, half }) {
            box(p.of(NySkin::Stone), Vec3(x, 7, z + s), Vec3(8, 19, 5), kStone);
            for (float e : { -5.0f, 5.0f }) {
                beam(p.of(NySkin::RivetPlate), Vec3(x + e, 26, z + s), Vec3(x, 86, z + s), 1.3f, brown);
            }
            rod(p.of(NySkin::RivetPlate), Vec3(x, 85, z + s), Vec3(x, 101, z + s), 1.5f, .15f, brown, 6);
        }
        for (float y : { 60.0f, 82.0f }) beam(p.of(NySkin::RivetPlate), Vec3(x, y, z - half), Vec3(x, y, z + half), 1.3f, brown);
    }
    for (float x : { 590.0f, 670.0f, 745.0f, 1906.0f })
        for (float s : { -9.0f, 9.0f }) box(f.at(Vec3(x, 0, z)).of(NySkin::Stone), Vec3(x, 17, z + s), Vec3(2.4f, 17.5f, 2.8f), kStone);
}
}

void buildFarShore(NyDetail& out) {
    Far f;
    using P = Far::Peak;
    // Beyond the north and south rows: brownstone country, then towers behind.
    for (float s : { 1.0f, -1.0f }) {
        f.back = Vec3(0, 0, s);
        f.relief = .8f;
        f.row(true, s * 1045, 26, -900, 735, 18, 40, 14, {});
        f.relief = 1.2f;
        f.row(true, s * 1160, 34, -980, 720, 26, 62, 26, { P{ 120, 70, 260 } });
        f.relief = 1.6f;
        f.row(true, s * 1350, 40, -1000, 700, 45, 95, 60, { P{ s > 0 ? -350.0f : 250.0f, 130, 300 } });
        f.relief = 2.2f;
        f.row(true, s * 1700, 50, -1000, 690, 60, 130, 120, { P{ s > 0 ? 250.0f : -200.0f, 120, 380 } });
        // The bulkhead goes on past the last street.
        for (float z = 960; z < 2000; z += 260) {
            const Vec3 c(764.8f, -5.7f, s * (z + 130));
            box(f.at(c).of(NySkin::RockFace), c, Vec3(.6f, 5.7f, 130), Vec3(.36f, .35f, .33f));
        }
    }
    f.back = Vec3(-1, 0, 0);
    f.relief = .8f;
    f.row(false, -672, 26, -1000, 1000, 16, 38, 14, {});
    f.relief = 1.2f;
    f.row(false, -790, 34, -1040, 1040, 24, 60, 26, { P{ -240, 70, 300 } });
    f.relief = 1.6f;
    f.row(false, -980, 40, -1100, 1100, 45, 90, 70, { P{ 330, 120, 260 }, P{ -520, 90, 200 } });
    f.relief = 2.2f;
    f.row(false, -1260, 50, -1100, 1100, 60, 120, 150, { P{ -50, 120, 400 } });

    // The other bank.
    f.back = Vec3(1, 0, 0);
    f.borough = true;
    f.relief = 1.1f;
    warehouses(f);
    otherBank(f);
    f.relief = 1.0f;
    f.row(false, kBankX + 84, 26, kNorthEnd, 1236, 14, 34, 18, {});
    f.row(false, kBankX + 84, 26, 1345, 1860, 14, 34, 18, {});
    // Behind the borough's last street: low, then lower still the nearer the sea, with
    // one knot of towers inland of the bridge.
    f.row(false, kBehind, 24, -560, 930, 8, 15, 8, {});
    f.relief = 1.4f;
    f.row(false, kBehind + 120, 34, -560, 1500, 12, 30, 24, { P{ 300, 50, 120 } });
    f.relief = 2.4f;
    f.row(false, kBehind + 330, 50, -560, 1700, 24, 62, 60, { P{ 330, 150, 170 }, P{ 1100, 70, 240 } });
    f.back = Vec3(0, 0, 1);
    f.relief = .9f;
    f.row(true, kNorthEnd + 60, 28, kBankX + 150, kBehind, 14, 34, 16, {});
    f.row(true, kNorthEnd + 200, 34, kBankX + 150, kBehind + 60, 22, 60, 30, { P{ 2350, 40, 160 } });
    f.back = Vec3(1, 0, 0);

    f.borough = false;
    suspensionBridge(f, 1500);
    cantileverBridge(f, 1850);

    // Where the river bends out of sight, and the ridge past the west side.
    f.hills(Vec3(700, -1, 2230), Vec3(3300, -1, 2230), Vec3(0, 0, -1), 62, 170, 42);
    f.hills(Vec3(700, -1, -1960), Vec3(1900, -1, -1990), Vec3(0, 0, 1), 40, 150, 20);
    f.rng = 0x31F482F4u;                                  // a stream of its own: the far bank may change, this ridge not
    f.hills(Vec3(-1640, -1, -1900), Vec3(-1640, -1, 1900), Vec3(1, 0, 0), 105, 150, 44);
    f.back = Vec3(0, 0, -1);
    f.relief = 2.4f;
    f.row(true, -1790, 34, 820, 1660, 20, 70, 60, { P{ 1100, 60, 160 } });
    f.back = Vec3(0, 0, 1);
    f.row(true, 2050, 34, 820, 1660, 20, 70, 60, { P{ 1350, 60, 160 } });
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 c(1240, -4, s > 0 ? 2130.0f : -1880.0f);
        box(f.at(c).of(NySkin::Stone), c, Vec3(480, 5, s > 0 ? 100.0f : 110.0f), Vec3(.36f, .35f, .33f), &kMasonry[7]);
    }
    f.land.into(out);
}
}
} // namespace pm
