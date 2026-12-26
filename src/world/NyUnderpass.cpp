// NyUnderpass.cpp - the elevated highways as one sees them from below.
//
// HighwayRender bakes what is seen from far away: deck, girders, columns, caps. Here is
// what makes a place of it for somebody who walks through: the bracing between the
// girders, the rain pipes, stripes on the columns so that nobody drives into them, a lamp
// behind bars under every other cap, and on the ground the bays of the parking lot that
// every city keeps under its highways. Nothing here is solid; it all lies on or hangs
// from what already is.
#include "NyShapes.h"
#include "NyStreetKit.h"
#include <algorithm>

namespace pm {
namespace nystreet {
namespace {

const Vec3 kSteel(.16f, .24f, .22f), kStripe(.72f, .50f, .03f), kPaint(.58f, .57f, .53f);

float chance(const Vec3& p, float salt) {
    const float s = std::sin(p.x * 12.9898f + p.z * 78.233f + salt * 37.719f) * 43758.5453f;
    return s - std::floor(s);
}

// A band of the ground, y over it, from a to b.
void stroke(Kit& k, const Vec3& a, const Vec3& b, float half, const Vec3& col) {
    const Vec3 d = normalizeSafe(b - a, Vec3(1, 0, 0)), e = Vec3(d.z, 0, -d.x) * half;
    k.sheet(k[S::Plaster], Vec3(0, 1, 0), a - e, a + e, b + e, b - e, col);
}

// Slanting black and yellow round the foot of a column, to the height of a bonnet, and a
// number for whoever has to find his car again.
void stripes(Kit& k, float x, float half, float cut, int number) {
    const float y0 = .62f, y1 = 1.72f, off = half + .006f, w = half - cut;
    SimpleMeshData& p = k[S::Plaster];
    for (int s = 0; s < 4; ++s) {
        const Vec3 n = s == 0 ? Vec3(0, 0, 1) : s == 1 ? Vec3(1, 0, 0) : s == 2 ? Vec3(0, 0, -1) : Vec3(-1, 0, 0), r = cross(Vec3(0, 1, 0), n);
        auto at = [&](float u, float y) { return Vec3(x, y, 0) + n * off + r * u; };
        k.sheet(p, n, at(-w, y0), at(w, y0), at(w, y1), at(-w, y1), kStripe);
        // The black bands go over the edge of the yellow field and are cut off at it.
        const float slant = 2 * w * .75f, step = .36f;
        for (float y = y0 - slant; y < y1; y += step) {
            const float a = y, b = y + step * .5f;                        // at the left edge; at the right one it is `slant` higher
            const Vec3 q[4] = { Vec3(-w, clampf(a, y0, y1), 0), Vec3(w, clampf(a + slant, y0, y1), 0), Vec3(w, clampf(b + slant, y0, y1), 0), Vec3(-w, clampf(b, y0, y1), 0) };
            if (q[2].y - q[1].y < .02f && q[3].y - q[0].y < .02f) continue;
            // Where the field's edge cuts a band, along the edge too.
            auto u = [&](float line, float yy) { return clampf(-w + 2 * w * (yy - line) / slant, -w, w); };
            const Vec3 o = n * .003f;
            const float ua = a < y0 ? u(a, y0) : -w, ub = b + slant > y1 ? u(b, y1) : w;
            const float uc = a + slant > y1 ? u(a, y1) : w, ud = b < y0 ? u(b, y0) : -w;
            auto on = [&](float uu, float yy) { return at(uu, clampf(yy, y0, y1)) + o; };
            auto line = [&](float base, float uu) { return base + slant * (uu + w) / (2 * w); };
            k.sheet(p, n, on(ua, line(a, ua)), on(uc, line(a, uc)), on(ub, line(b, ub)), on(ud, line(b, ud)), ink::black);
        }
        if (s & 1) continue;
        char text[8];
        text[0] = (char)('A' + number / 26 % 26); text[1] = (char)('A' + number % 26); text[2] = 0;
        k.text(p, text, at(0, 2.25f) + n * .001f, r, Vec3(0, 1, 0), .34f, ink::black);
    }
}

} // namespace

void buildUnderpass(const NewYork& city, Plan& plan, Sheets& sheets, NyDetail& out) {
    const Decks& decks = city.decks();
    const Vec3 up(0, 1, 0);
    auto land = [&](const Vec3& p) { return p.x < ny::kShoreX - 2.0f || p.x > 1900.0f; };
    int number = 0;
    for (const Decks::Bent& b : decks.bents()) {
        if (b.foot != 0.0f || !land(b.top) || b.top.y < 4.0f) continue;
        const Frame f = Frame::facing(Vec3(b.top.x, 0, b.top.z), Vec3(-b.right.z, 0, b.right.x));
        Kit k(sheets.middle.at(f.o), out, f);
        const float side = dot(f.x, b.right) > 0 ? 1.0f : -1.0f, half = b.half > 0 ? .50f : .62f, head = b.top.y - 1.52f;
        ++number;
        // Where one highway crosses over the other its columns stand through the lower deck.
        const bool crossed = decks.ceiling(b.top.x, b.top.z, 1.0f) < b.top.y - 2.5f;
        for (int s = b.half > 0 ? -1 : 0; s <= 1; s += 2) {
            const float x = b.half * (float)s * side;
            if (std::fabs(b.right.x * b.right.z) > .003f) break;            // the box round a slanting column of a ramp is wider than the column
            stripes(k, x, half, .11f, number);
            // Rain from the gutter above, down the back of the column and out over the ground.
            const float out1 = s < 0 ? -1.0f : 1.0f, px = x + out1 * side * (half + .11f);
            if (((number + s) & 1) == 0 && !crossed) {
                SimpleMeshData& z = k[S::ZincSheet];
                k.pipe(z, Vec3(px, .34f, 0), Vec3(px, head - .01f, 0), .075f, ink::zinc * .8f, 9);
                k.pipe(z, Vec3(px, .36f, 0), Vec3(px + out1 * side * .20f, .16f, 0), .078f, ink::zinc * .8f, 9);
                for (float y : { 1.0f, 2.9f, head - .3f }) k.box(z, px - out1 * side * .02f, y, 0, .105f, .025f, .095f, ink::zinc * .6f, Whole);
            }
            if (b.half <= 0) break;
        }
        // A tube behind bars under the cap; every other one still works.
        if ((number & 1) && b.half > 0 && !crossed) {
            const float y = head - .10f;
            k.dressed(k[S::Metal], 0, y + .03f, 0, .62f, .05f, .11f, .02f, ink::steel, true);
            k.box(k.glow(), 0, y - .045f, 0, .55f, .028f, .045f, Vec3(.82f, .88f, .78f), Whole);
            for (int i = -3; i <= 3; ++i) {
                const float x = .17f * (float)i;
                k.pipe(k[S::Metal], Vec3(x, y, -.09f), Vec3(x, y - .10f, -.06f), .005f, ink::steel, 3);
                k.pipe(k[S::Metal], Vec3(x, y - .10f, -.06f), Vec3(x, y - .10f, .06f), .005f, ink::steel, 3);
                k.pipe(k[S::Metal], Vec3(x, y - .10f, .06f), Vec3(x, y, .09f), .005f, ink::steel, 3);
            }
            k.lamp(0, y - .20f, 0, Vec3(.86f, .95f, .82f), 190.0f, 17.0f);
        }
    }
    // Bracing: a frame between each two girders, so that they stand upright.
    for (const Decks::Strip& s : decks.strips()) {
        if (!s.median) continue;                                          // a ramp has two girders and a box between them
        float run = 0.0f;
        for (size_t i = 0; i + 1 < s.p.size(); ++i) {
            const Vec3 mid = (s.p[i] + s.p[i + 1]) * .5f, r = s.right[i];
            run += length(s.p[i + 1] - s.p[i]);
            bool atBent = false;                                          // the cap of a row of columns holds them there
            for (const Decks::Bent& b : decks.bents()) atBent = atBent || (std::fabs(b.top.x - mid.x) + std::fabs(b.top.z - mid.z) < 16.0f && std::fabs(dot(b.top - mid, Vec3(-r.z, 0, r.x))) < 1.4f);
            DeckHit lower;
            if (run < 7.0f || atBent || mid.z > 960.0f || std::min(s.p[i].y, s.p[i + 1].y) < 4.6f || !land(mid) || decks.below(mid.x, mid.z, mid.y - 2.5f, lower)) continue;
            run = 0.0f;
            const Frame f = Frame::facing(Vec3(mid.x, 0, mid.z), Vec3(-r.z, 0, r.x));
            Kit k(sheets.middle.at(f.o), out, f);
            const float side = dot(f.x, r) > 0 ? 1.0f : -1.0f, L = .5f * (s.l[i] + s.l[i + 1]), R = .5f * (s.r[i] + s.r[i + 1]), y0 = std::min(s.p[i].y, s.p[i + 1].y) - Decks::kThick - .01f;
            const float low = std::max(y0 - .60f, std::min(y0 - .42f, 5.56f));            // lorries pass below: 5.5 m stay clear
            SimpleMeshData& m = k[S::Metal];
            for (int g = 0; g < 4; ++g) {
                const float a = (-L + (L + R) * ((float)g + .5f) / 5.0f) * side, b = (-L + (L + R) * ((float)g + 1.5f) / 5.0f) * side, c = .5f * (a + b);
                k.pipe(m, Vec3(a, low, 0), Vec3(b, low, 0), .034f, kSteel, 4);
                k.pipe(m, Vec3(a, low, 0), Vec3(c, y0 - .20f, 0), .034f, kSteel, 4);
                k.pipe(m, Vec3(c, y0 - .20f, 0), Vec3(b, low, 0), .034f, kSteel, 4);
                k.box(m, c, y0 - .22f, 0, .16f, .10f, .008f, kSteel, Front | Back | Under);
            }
        }
    }
    // The parking lot. Under the crosstown the bays are where the yards already put their
    // cars; under the drive along the river they lie the same way across it.
    auto lot = [&](const Vec3& from, const Vec3& along, float len, const Vec3& across, float first) {
        for (float s : { -1.0f, 1.0f }) {
            bool open = false;
            for (float d = first; d < len - first; d += 2.9f) {
                const Vec3 c = from + along * d + across * (5.2f * s);
                const Vec3 h = Vec3(std::fabs(along.x), 0, std::fabs(along.z)) * 1.35f + Vec3(std::fabs(across.x), 0, std::fabs(across.z)) * 2.7f;
                const Rect r{ c.x - h.x, c.z - h.z, c.x + h.x, c.z + h.z };
                // Our own cars stand in these bays: only what others put there closes one.
                const bool street = along.z != 0 && std::fabs(std::remainder(c.z, 80.0f)) < 9.0f;      // a cross street runs in here
                const bool fits = !street && plan.ceiling(r) > 3.6f && plan.ceiling(r) < 40.0f && plan.clear(r, 0, 3, Plan::Old, .05f);
                if (fits) {
                    const Frame f = Frame::facing(c, across * s);
                    Kit k(sheets.middle.at(c), out, f);
                    const float y = .019f, w = 1.45f;
                    if (!open) stroke(k, Vec3(-w, y, -2.6f), Vec3(-w, y, 2.6f), .05f, kPaint * (.75f + .25f * chance(c, 1)));
                    stroke(k, Vec3(w, y, -2.6f), Vec3(w, y, 2.6f), .05f, kPaint * (.75f + .25f * chance(c, 2)));
                    // Every so often one is hatched: the hydrant, the ladder up to the deck.
                    if (chance(c, 3) < .05f) for (int i = 0; i < 6; ++i) stroke(k, Vec3(-w, y, -2.5f + .8f * (float)i), Vec3(w, y, -1.7f + .8f * (float)i), .045f, kStripe * .9f);
                    else if (plan.clear(r, 0, 3, Plan::Own, .05f)) {
                        const float lean = .05f * (chance(c, 4) - .5f), z = 2.22f + .12f * (chance(c, 5) - .5f);
                        nymesh::dressed(k[S::BoardConcrete], f.at(0, .062f, z), f.dir(.86f, 0, lean), Vec3(0, .062f, 0), f.dir(-lean * .1f, 0, .085f), .022f, ink::concrete);
                        for (float x : { -.62f, .62f }) k.disc(k[S::Ironwork], Vec3(x, .1255f, z + lean * x), up, .018f, ink::iron, 6);
                    }
                }
                open = fits;
            }
        }
    };
    for (const NyBlock& b : city.blocks()) {
        if (b.zone == NyZone::Strip) lot(Vec3(b.x0, 0, ny::kCrossZ), Vec3(1, 0, 0), b.x1 - b.x0, Vec3(0, 0, 1), 8.0f);
        else if (b.zone == NyZone::Shore) lot(Vec3(ny::kDriveX, 0, b.z0), Vec3(0, 0, 1), b.z1 - b.z0, Vec3(1, 0, 0), 3.0f);
    }
}

} // namespace nystreet
} // namespace pm
