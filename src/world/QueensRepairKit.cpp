// QueensRepairKit.cpp - walls, roofs, tyres, lorries: see the header.
#include "QueensRepairKit.h"

namespace pm { namespace queenspart { namespace works {
namespace {
const float kSize[Sheets::Levels] = { 130.0f, 80.0f, 48.0f, 26.0f }, kRange[Sheets::Levels] = { 0.0f, 150.0f, 80.0f, 40.0f };
const Vec3 kTyre(.035f, .035f, .037f);
}

NyPart& Sheets::at(Level l, const Vec3& p) {
    const int x = (int)std::floor(p.x / (kSize[l] * m_patch)), z = (int)std::floor(p.z / (kSize[l] * m_patch));
    for (Cell& c : m_cells[l]) if (c.x == x && c.z == z) return c.part;
    m_cells[l].push_back({ x, z, NyPart() });
    m_cells[l].back().part.range = kRange[l] * m_reach;
    return m_cells[l].back().part;
}
Sheets::~Sheets() {
    for (auto& level : m_cells) for (Cell& c : level) if (!c.part.empty()) out.parts.push_back(std::move(c.part));
}

void Hand::room(float x0, float x1, float y0, float y1, float z0, float z1, const char* name, float ambient, float muffle) const {
    const Vec3 a = at(x0, y0, z0), b = at(x1, y1, z1);
    queenspart::room(s.out, Vec3(std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)), Vec3(std::max(a.x, b.x), std::max(a.y, b.y),
        std::max(a.z, b.z)), name, ambient, muffle);
}

// ---- walls and roofs ---------------------------------------------------------
float archAt(int cut, float t) {
    t = std::min(std::fabs(t), 1.0f);
    const float round = std::sqrt(std::max(0.0f, 1 - t * t));
    if (cut == 1) return round;
    if (cut == 2) return std::sqrt(std::max(0.0f, 4 - sq(t + 1))) / 1.7320508f;
    return .70f * round + .30f * sq(1 - t);
}

void wallAt(Pen& p, float x0, float x1, float y0, float y1, float z0, float z1, const std::vector<Way>& ways, const Coat& front, const Coat& back,
            Surface k, bool solid, int ends) {
    SimpleMeshData &F = p.of(front.skin), &B = p.of(back.skin);
    auto piece = [&](float a, float b, float c, float d) {
        if (b - a < .004f || d - c < .004f) return;
        p.face(F, a, b, c, d, z1, front.col);
        p.face(B, a, b, c, d, z0, back.col, -1);
    };
    const Vec3 in = front.col * .82f;
    float x = x0;
    for (const Way& w : ways) {
        piece(x, w.a, y0, y1);
        piece(w.a, w.b, y0, w.y0);
        piece(w.a, w.b, w.y1, y1);
        const float spring = w.y1 - w.arch;
        p.sheet(F, Vec3(1, 0, 0), Vec3(w.a, w.y0, z0), Vec3(w.a, w.y0, z1), Vec3(w.a, spring, z1), Vec3(w.a, spring, z0), in);
        p.sheet(F, Vec3(-1, 0, 0), Vec3(w.b, w.y0, z0), Vec3(w.b, w.y0, z1), Vec3(w.b, spring, z1), Vec3(w.b, spring, z0), in);
        if (w.y0 > y0 + .01f) p.floor(front.skin, w.a, w.b, z0, z1, w.y0, front.col);
        if (w.arch <= 0) p.floor(front.skin, w.a, w.b, z0, z1, w.y1, in, true);
        else {
            const int n = w.b - w.a > 2.2f ? 12 : 8;
            const float mid = .5f * (w.a + w.b), half = .5f * (w.b - w.a);
            for (int i = 0; i < n; ++i) {
                const float s = -1 + 2 * (float)i / (float)n, e = -1 + 2 * (float)(i + 1) / (float)n;
                const float a = mid + half * s, b = mid + half * e, ya = spring + w.arch * archAt(w.cut, s),
                    yb = spring + w.arch * archAt(w.cut, e);
                if (w.y1 - std::min(ya, yb) > .002f) for (float q : { 1.0f, -1.0f }) {
                    const float z = q > 0 ? z1 : z0;
                    const Vec3 A(a, ya, z), C(b, yb, z), D(b, w.y1, z), E(a, w.y1, z);
                    SimpleMeshData& m = q > 0 ? F : B;
                    const Vec3& c = q > 0 ? front.col : back.col;
                    if (w.y1 - yb < .002f) nymesh::tri(m, p.f.z * q, p.at(A), p.at(C), p.at(E), c);
                    else if (w.y1 - ya < .002f) nymesh::tri(m, p.f.z * q, p.at(A), p.at(C), p.at(D), c);
                    else p.sheet(m, Vec3(0, 0, q), A, C, D, E, c);
                }
                p.sheet(F, Vec3(-s - e, -1.2f, 0), Vec3(a, ya, z0), Vec3(a, ya, z1), Vec3(b, yb, z1), Vec3(b, yb, z0), in);
            }
        }
        x = w.b;
    }
    piece(x, x1, y0, y1);
    p.slab(F, x0, x1, y0, y1, z0, z1, front.col, ends);
    if (!solid) return;
    x = x0;
    // Over doors of one height a single lintel does for all of them.
    float low = 1e9f, high = -1e9f;
    auto way = [&](const Way& w) { return (w.open || w.y0 <= y0 + .5f) && w.b - w.a >= .8f; };
    for (const Way& w : ways) if (way(w)) { low = std::min(low, w.y1); high = std::max(high, w.y1); }
    for (const Way& w : ways) {
        if (!way(w)) continue;
        if (w.a - x > .05f) p.solid(x, w.a, y0, y1, z0, z1, k);
        if (w.y0 > y0 + .05f) p.solid(w.a, w.b, y0, w.y0, z0, z1, k);
        if (high - low > .1f && y1 - w.y1 > .1f) p.solid(w.a, w.b, w.y1, y1, z0, z1, k);
        x = w.b;
    }
    if (x1 - x > .05f) p.solid(x, x1, y0, y1, z0, z1, k);
    if (x > x0 && high - low <= .1f && y1 - low > .1f) p.solid(x0, x1, high, y1, z0, z1, k);
}
Pen beside(const Pen& p, float side, float x) { return p.in(x, 0, 0, side > 0 ? 1 : 3); }
void flank(const Pen& p, float side, float x, float d0, float d1, float y0, float y1, float thick, std::vector<Way> ways, const Coat& outer,
    const Coat& inner,
           Surface k, bool solid, int ends) {
    Pen q = beside(p, side, x);
    if (side > 0) { wallAt(q, d0, d1, y0, y1, -thick, 0, ways, outer, inner, k, solid, ends); return; }
    std::reverse(ways.begin(), ways.end());
    for (Way& w : ways) { const float a = w.a; w.a = -w.b; w.b = -a; }
    const int e = (ends & ~(fR | fL)) | (ends & fR ? fL : 0) | (ends & fL ? fR : 0);
    wallAt(q, -d1, -d0, y0, y1, -thick, 0, ways, outer, inner, k, solid, e);
}
void gableEnd(Pen& p, float x0, float x1, float y, float rise, float z0, float z1, const Coat& front, const Coat& back) {
    const Vec3 mid(.5f * (x0 + x1), y + rise, 0);
    for (float q : { 1.0f, -1.0f }) {
        const Vec3 z(0, 0, q > 0 ? z1 : z0);
        nymesh::tri(p.of(q > 0 ? front.skin : back.skin), p.f.z * q, p.at(Vec3(x0, y, 0) + z), p.at(Vec3(x1, y, 0) + z), p.at(mid + z),
            q > 0 ? front.col : back.col);
    }
}
void slope(Pen& p, float x0, float y0, float x1, float y1, float z0, float z1, float thick, const Coat& tiles, const Coat& under) {
    Vec3 up(y0 - y1, x1 - x0, 0);
    if (up.y < 0) up = -up;
    const Vec3 a(x0, y0, z0), b(x1, y1, z0), c(x1, y1, z1), d(x0, y0, z1), t(0, thick, 0);
    p.sheet(p.of(tiles.skin), up, a + t, b + t, c + t, d + t, tiles.col);
    p.sheet(p.of(under.skin), -up, a, b, c, d, under.col);
    const float s = x1 > x0 ? 1.0f : -1.0f;
    SimpleMeshData& e = p.of(tiles.skin);
    p.sheet(e, Vec3(0, 0, 1), d, c, c + t, d + t, tiles.col * .7f);
    p.sheet(e, Vec3(0, 0, -1), a, b, b + t, a + t, tiles.col * .7f);
    p.sheet(e, Vec3(-s, 0, 0), a, d, d + t, a + t, tiles.col * .7f);
    p.sheet(e, Vec3(s, 0, 0), b, c, c + t, b + t, tiles.col * .7f);
}
void pitched(Pen& p, float x0, float x1, float z0, float z1, float y, float rise, float over, const Coat& tiles, const Coat& under, bool solid) {
    const float mid = .5f * (x0 + x1), half = .5f * (x1 - x0), drop = rise * over / half;
    slope(p, x0 - over, y - drop, mid, y + rise, z0 - over, z1 + over, .18f, tiles, under);
    slope(p, x1 + over, y - drop, mid, y + rise, z0 - over, z1 + over, .18f, tiles, under);
    p.slab(tiles.skin, mid - .14f, mid + .14f, y + rise + .12f, y + rise + .30f, z0 - over, z1 + over, tiles.col * .8f);
    if (!solid) return;
    for (int i = 0; i < 3; ++i) {
        const float in = half * (float)i / 3.0f, top = y + rise * (float)(i + 1) / 3.0f;
        p.solid(x0 + in, x1 - in, y + rise * (float)i / 3.0f + .1f, top, z0, z1, Surface::Stone);
    }
}
void barrel(Pen& p, float x0, float x1, float z0, float z1, float y, float rise, const Coat& tiles, const Coat& under, int parts) {
    const float mid = .5f * (x0 + x1), half = .5f * (x1 - x0);
    auto at = [&](int i, float z, float up) { const float a = PI * (float)i / (float)parts;
        return Vec3(mid - half * std::cos(a), y + up + rise * std::sin(a), z); };
    for (int i = 0; i < parts; ++i) {
        const Vec3 a = at(i, z0, .12f), b = at(i + 1, z0, .12f), c = at(i + 1, z1, .12f), d = at(i, z1, .12f),
            out(.5f * (a.x + b.x) - mid, .5f * (a.y + b.y) - y + .4f, 0);
        p.sheet(p.of(tiles.skin), out, a, b, c, d, tiles.col * (i & 1 ? .93f : 1.0f));
        p.sheet(p.of(under.skin), -out, at(i, z0, 0), at(i + 1, z0, 0), at(i + 1, z1, 0), at(i, z1, 0), under.col);
    }
    for (int i = 0; i < 3; ++i) {
        const float a = std::asin((float)i / 3.0f), w = half * std::cos(a);
        p.solid(mid - w, mid + w, y + rise * (float)i / 3.0f + .05f, y + rise * (float)(i + 1) / 3.0f, z0, z1, Surface::Metal);
    }
}
void chequer(Pen& p, K skin, float x0, float x1, float z0, float z1, float y, float size, const Vec3& a, const Vec3& b) {
    const int nx = std::max(1, (int)std::lround((x1 - x0) / size)), nz = std::max(1, (int)std::lround((z1 - z0) / size));
    const float sx = (x1 - x0) / (float)nx, sz = (z1 - z0) / (float)nz;
    for (int i = 0; i < nx; ++i) for (int k = 0; k < nz; ++k)
        p.floor(skin, x0 + sx * (float)i, x0 + sx * (float)(i + 1), z0 + sz * (float)k, z0 + sz * (float)(k + 1), y, (i + k) & 1 ? a : b);
}
void stepsIn(Hand& h, Pen& p, float x0, float x1, float z1, float y0, float rise, float going, int n, K skin, const Vec3& col, float base) {
    const float end = z1 - going * (float)n;
    for (int i = 0; i < n; ++i) {
        const float z = z1 - going * (float)i, top = y0 + rise * (float)(i + 1);
        p.slab(skin, x0, x1, base, top, z - going, z, col * (i & 1 ? .95f : 1.0f), fStand & ~fB);
        h.solid(x0, x1, base, top, end, z);
    }
}

void corrugated(Pen& p, float x0, float x1, float y0, float y1, float z, const Vec3& col, uint32_t seed, float side, float rust, float pitch) {
    const int n = std::max(2, (int)std::lround((x1 - x0) / (.5f * pitch)));
    const float w = (x1 - x0) / (float)n, deep = .035f;
    SimpleMeshData& m = p.of(K::Metal);
    Vec3 c = col;
    for (int i = 0; i < n; ++i) {
        // a sheet of it at a time
        if (i % 4 == 0) c = rnd(seed) < rust ? lerp(col, kRust, pick(seed, .4f, 1.0f)) : col * pick(seed, .86f, 1.10f);
        const float a = x0 + w * (float)i, za = z + side * (i & 1 ? 0 : deep), zb = z + side * (i & 1 ? deep : 0);
        p.sheet(m, Vec3((zb - za) * -side / w, 0, side), Vec3(a, y0, za), Vec3(a + w, y0, zb), Vec3(a + w, y1, zb), Vec3(a, y1, za),
            c * (i & 1 ? 1.0f : .9f));
    }
}
void roller(Pen& p, float x0, float x1, float y0, float y1, float z, const Vec3& col) {
    SimpleMeshData& m = p.of(K::Metal);
    const int n = std::max(1, (int)std::lround((y1 - y0) / .24f));
    const float s = (y1 - y0) / (float)n;
    for (int i = 0; i < n; ++i) {
        const float a = y0 + s * (float)i;
        p.sheet(m, Vec3(0, .15f, 1), Vec3(x0, a, z + .035f), Vec3(x1, a, z + .035f), Vec3(x1, a + s, z), Vec3(x0, a + s, z),
            col * (i & 1 ? .94f : 1.0f));
    }
    for (float x : { x0 - .06f, x1 + .06f }) p.slab(m, x - .06f, x + .06f, y0, y1, z - .02f, z + .07f, col * .6f, fR | fL | fF);
    p.slab(m, x0 - .12f, x1 + .12f, y1, y1 + .34f, z - .02f, z + .26f, col * .75f, fAll & ~fB);
}
void letters(Pen& p, const char* t, float x, float y, float z, float high, float wide, const Vec3& col, float weight, float side) {
    const nyshop::Type type{ weight };
    const float w = nyshop::textWidth(t, 1.0f, type);
    p.text(p.of(K::Plaster), t, x, y, z, std::min(high, wide / std::max(w, .1f)), col, type, side);
}
void board(Pen& p, const char* t, float x, float y, float z, float w, float h, const Vec3& ground, const Vec3& paint, const char* under) {
    p.slab(K::Wood, x - .5f * w, x + .5f * w, y - .5f * h, y + .5f * h, z, z + .06f, ground, fAll & ~fB);
    letters(p, t, x, under ? y + .14f * h : y, z + .075f, under ? .46f * h : .62f * h, .92f * w, paint);
    if (under) letters(p, under, x, y - .30f * h, z + .075f, .20f * h, .88f * w, paint * .9f);
}
void notice(Hand& h, float x, float z, const char* title, const Vec3& col) {
    Pen p = h.kit.in(x, 0, z);
    for (float s : { -.85f, .85f }) p.pipe(K::Metal, Vec3(s, 0, 0), Vec3(s, 2.15f, 0), .04f, col, 6);
    p.slab(K::Wood, -.95f, .95f, .85f, 2.10f, -.05f, .05f, col, fAll);
    p.face(p.of(K::Paper), -.85f, .85f, .93f, 1.78f, .056f, ink::paper * .8f);
    letters(p, title, 0, 1.93f, .062f, .16f, 1.7f, ink::cream);
    Dice g(seedAt(p.f.o.x, p.f.o.z, 5));
    static const Vec3 sheet[4] = { ink::white, Vec3(.70f, .62f, .30f), Vec3(.42f, .58f, .62f), Vec3(.66f, .46f, .42f) };
    for (int i = 0; i < 5; ++i) {
        const float a = -.68f + .32f * (float)i, b = 1.36f + g.in(-.08f, .08f), hh = g.in(.17f, .25f);
        p.face(p.of(K::Plaster), a - .13f, a + .13f, b - hh, b + hh, .062f, g.of(sheet));
        for (int k = 0; k < 4; ++k) p.face(p.of(K::Plaster), a - .09f, a + g.in(.02f, .09f), b + hh * (.6f - .38f * (float)k),
            b + hh * (.6f - .38f * (float)k) + .018f, .067f, ink::iron);
    }
    p.solid(-.95f, .95f, 0, 2.1f, -.06f, .06f, Surface::Wood);
}

void stained(Pen& p, const Way& w, float z, float room, uint32_t seed) {
    // Mirrored about the middle: a border, a ground, and a tall shape in the centre in warm colours.
    static const Vec3 ground[4] = { { .05f, .14f, .46f }, { .04f, .22f, .34f }, { .10f, .08f, .36f }, { .03f, .26f, .20f } };
    static const Vec3 warm[4] = { { .60f, .09f, .05f }, { .68f, .42f, .07f }, { .62f, .55f, .34f }, { .44f, .10f, .24f } };
    const int nx = std::max(3, (int)std::lround((w.b - w.a) / .36f) | 1), ny = std::max(4, (int)std::lround((w.y1 - w.y0) / .48f));
    const float sx = (w.b - w.a) / (float)nx, sy = (w.y1 - w.y0) / (float)ny, lead = .025f;
    p.face(p.of(K::Metal), w.a, w.b, w.y0, w.y1, z - room * .02f, Vec3(.05f, .055f, .08f), -room);
    p.face(p.of(K::Enamel), w.a, w.b, w.y0, w.y1, z, ink::black, room);
    const Vec3 base = ground[seed % 4];
    for (int k = 0; k < ny; ++k) {
        const float y = w.y0 + sy * (float)k;
        uint32_t row = seedAt((float)k, (float)(seed % 997), 3);
        for (int i = 0; i <= nx / 2; ++i) {
            const int in = nx / 2 - i;                       // 0: the middle column
            const bool border = i == 0 || k == 0, figure = in <= nx / 5 && k > ny / 6 && k < ny - ny / 5;
            const Vec3 c = (border ? warm[(size_t)((k + (int)seed) % 4)] * .8f : figure ? warm[(size_t)dice(row, 4)] : base) * pick(row, .7f,
                1.25f);
            for (int j : { i, nx - 1 - i }) {
                p.face(p.glow(), w.a + sx * (float)j + lead, w.a + sx * (float)(j + 1) - lead, y + lead, y + sy - lead, z + room * .012f, c, room);
                p.face(p.of(K::Metal), w.a + sx * (float)j + lead, w.a + sx * (float)(j + 1) - lead, y + lead, y + sy - lead, z - room * .032f,
                    c * .35f + Vec3(.02f, .02f, .03f), -room);
                if (in == 0) break;
            }
        }
    }
}

// ---- things ------------------------------------------------------------------
void tyre(Pen& p, const Vec3& c, const Vec3& axle, float r, float wide, bool rim) {
    const Vec3 h = axle * (.5f * wide);
    SimpleMeshData& m = p.of(K::Plaster);
    p.pipe(m, c - h, c + h, r, r, kTyre, 10);
    for (float s : { -1.0f, 1.0f }) {
        p.disc(m, c + h * s, axle * s, r, kTyre * 1.25f, 10);
        p.disc(rim ? p.of(K::Brushed) : m, c + h * (s * 1.03f), axle * s, r * .58f, rim ? ink::steel : kTyre * .35f, 8);
    }
}
void tyreStack(Pen& p, float x, float z, int n, float r, float y) {
    std::vector<nymesh::Ring> ring;
    const float w = .21f;
    for (int i = 0; i < n; ++i) for (const auto& q : { nymesh::Ring{ .90f, .01f }, { 1.0f, .105f }, { .90f, .20f } }) ring.push_back({ r * q.r,
            w * (float)i + q.y });
    ring.push_back({ .55f * r, w * (float)n - .01f });
    p.turnedOn(K::BlackRubber, x, y, z, ring, kTyre, 8);
    p.disc(p.of(K::BlackRubber), Vec3(x, y + w * (float)n - .10f, z), Vec3(0, 1, 0), .56f * r, kTyre * .3f, 8);
}
void tyreWall(Pen& p, float x0, float x1, float y0, int rows, float z, float r) {
    const int n = std::max(1, (int)((x1 - x0) / (2.04f * r)));
    const float step = (x1 - x0) / (float)n;
    SimpleMeshData& m = p.of(K::Plaster);
    for (int k = 0; k < rows; ++k) for (int i = 0; i < n; ++i) {
        const Vec3 c(x0 + step * ((float)i + .5f), y0 + r + (2.0f * r + .06f) * (float)k, z);
        p.disc(m, c + Vec3(0, 0, .19f), Vec3(0, 0, 1), r, kTyre * 1.3f, 10);
        p.disc(m, c + Vec3(0, 0, .197f), Vec3(0, 0, 1), .60f * r, kTyre * .35f, 8);
        if (k + 1 == rows) p.pipe(m, c, c + Vec3(0, 0, .19f), r, r, kTyre, 8);
    }
    p.face(m, x0, x1, y0, y0 + (2 * r + .06f) * (float)rows - r, z + .02f, kTyre * .3f);
}
void barrelDrum(Pen& p, float x, float y, float z, const Vec3& col) {
    p.turnedOn(K::Metal, x, y, z, { { .28f, 0 }, { .30f, .30f }, { .28f, .32f }, { .30f, .60f }, { .28f, .62f }, { .28f, .88f }, { 0, .86f } },
        col, 8);
}
void pallets(Pen& p, float x, float z, int n, float turn) {
    Pen q = turn == 0 ? p.in(x, 0, z) : p.turned(x, 0, z, turn);
    for (int i = 0; i < n; ++i) {
        const float y = .145f * (float)i;
        const Vec3 c = ink::pine * (.62f + .09f * (float)((i * 5) % 4));
        for (float a : { -.45f, 0.0f, .45f }) q.slab(K::Wood, -.6f, .6f, y, y + .10f, a - .05f, a + .05f, c * .6f, fSides);
        q.slab(K::Wood, -.6f, .6f, y + .10f, y + .14f, -.5f, .5f, c, i + 1 == n ? fStand : fSides);
    }
}
void cartons(Pen& p, Dice& g, float x, float y, float z, float hx, float hy, float hz) {
    const Vec3 c = ink::card * g.in(.8f, 1.2f);
    p.slab(K::Plaster, x - hx, x + hx, y, y + 2 * hy, z - hz, z + hz, c);
    const int rows = std::max(1, (int)(2 * hy / .4f));
    for (int i = 1; i < rows; ++i) for (float s : { -1.0f, 1.0f }) {
        const float a = y + 2 * hy * (float)i / (float)rows;
        p.face(p.of(K::Plaster), x - hx, x + hx, a - .012f, a + .012f, z + s * (hz + .006f), c * .45f, s);
    }
    for (float s : { -1.0f, 1.0f }) p.face(p.of(K::Plaster), x - .2f * hx, x + .5f * hx, y + .7f * hy, y + 1.3f * hy, z + s * (hz + .008f),
        g.chance(.5f) ? ink::white : ink::red * .8f, s);
}

namespace {
nystreet::Frame streetFrame(const Hand& h, float x, float y, float z, float yaw) {
    const Vec3 fwd = h.f.x * std::sin(yaw) + h.f.z * std::cos(yaw);
    return nystreet::Frame::facing(h.at(x, y, z), fwd);
}
// The box round something `len` long and `wide` that stands turned.
void turnedSolid(Hand& h, float x, float y, float z, float yaw, float wide, float high, float len) {
    const float s = std::fabs(std::sin(yaw)), c = std::fabs(std::cos(yaw));
    // Of one at an angle the box is a little less than what reaches round it: corners are air.
    const float hx = .5f * (s * len + c * wide) * (s * c > .2f ? .86f : 1.0f), hz = .5f * (c * len + s * wide) * (s * c > .2f ? .86f : 1.0f);
    h.solid(x - hx, x + hx, y, y + high, z - hz, z + hz, Surface::ThinMetal);
}
}
void parked(Hand& h, float x, float z, float yaw, nystreet::Car c, const Vec3& paint, float y, bool solid) {
    const Vec3 o = h.at(x, y, z);
    nystreet::Kit k(h.s.at(Sheets::Things, o), h.s.out, streetFrame(h, x, y, z, yaw));
    nystreet::car(k, c, paint);
    const nystreet::CarSize z3 = nystreet::carSize(c);
    if (solid) turnedSolid(h, x, y, z, yaw, z3.wide, z3.high, z3.len);
}
void wreck(Hand& h, float x, float y, float z, float yaw, float squash, const Vec3& paint, uint32_t seed) {
    NyPart one;
    NyDetail none;
    nystreet::Kit k(one, none, nystreet::Frame::turned(Vec3(), 0));
    static const nystreet::Car kinds[4] = { nystreet::Car::Saloon, nystreet::Car::Saloon, nystreet::Car::Estate, nystreet::Car::Van };
    const nystreet::Car c = kinds[dice(seed, 4)];
    nystreet::car(k, c, paint, 2);
    const float a = pick(seed, 0, 6), b = pick(seed, 0, 6), dent = .05f + .12f * (1 - squash);
    const Vec3 fwd = h.f.x * std::sin(yaw) + h.f.z * std::cos(yaw), right = cross(kUp, fwd), o = h.at(x, y, z);
    NyPart& to = h.s.at(Sheets::Things, o);
    for (int s = 0; s < (int)K::Count; ++s) {
        SimpleMeshData& m = one.skin[s];
        if (m.idx.empty()) continue;
        for (SimpleVertex& v : m.verts) {
            Vec3 q = v.pos;
            q.x += dent * std::sin(2.1f * q.z + a); q.z += dent * std::sin(2.6f * q.x + b);
            q.y = std::max(0.0f, q.y * squash + dent * .8f * std::sin(1.7f * q.z + 2.2f * q.x + b) * std::min(1.0f, q.y));
            v.pos = o + right * q.x + kUp * q.y + fwd * q.z;
            // Months in the rain: the paint goes from the bottom up.
            v.col = lerp(v.col, kRust * .8f, clampf(.65f - .45f * v.pos.y + .3f * std::sin(5 * q.z + a), 0.0f, .8f) *
                (s == (int)K::Plaster ? 1.0f : .3f));
            v.nrm = Vec3();
        }
        for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
            SimpleVertex &p = m.verts[m.idx[i]], &q = m.verts[m.idx[i + 1]], &r = m.verts[m.idx[i + 2]];
            const Vec3 n = cross(q.pos - p.pos, r.pos - p.pos);
            p.nrm += n; q.nrm += n; r.nrm += n;
        }
        const uint32_t base = (uint32_t)to.skin[s].verts.size();
        for (SimpleVertex& v : m.verts) { v.nrm = normalizeSafe(v.nrm, kUp); to.skin[s].verts.push_back(v); }
        for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
            const SimpleVertex t[3] = { m.verts[m.idx[i]], m.verts[m.idx[i + 1]], m.verts[m.idx[i + 2]] };
            const Vec3 n = cross(t[1].pos - t[0].pos, t[2].pos - t[0].pos);
            // over a sharp crease: a face of its own
            const bool folded = std::min({ dot(n, t[0].nrm), dot(n, t[1].nrm), dot(n, t[2].nrm) }) <= 0;
            for (size_t j = 0; j < 3; ++j) {
                if (!folded) { to.skin[s].idx.push_back(base + m.idx[i + j]); continue; }
                to.skin[s].idx.push_back((uint32_t)to.skin[s].verts.size());
                to.skin[s].verts.push_back(t[j]);
                to.skin[s].verts.back().nrm = normalizeSafe(n, kUp);
            }
        }
    }
}

namespace {
void wheelPair(Pen& p, float z, float r, float half, float wide) {
    for (float s : { -1.0f, 1.0f }) {
        const float x = s * (half - .5f * wide);
        SimpleMeshData& m = p.of(K::Plaster);
        p.pipe(m, Vec3(x - .5f * wide, r, z), Vec3(x + .5f * wide, r, z), r, r, kTyre, 12);
        p.disc(m, Vec3(s * half, r, z), Vec3(s, 0, 0), r, kTyre * 1.3f, 12);
        p.disc(p.of(K::Brushed), Vec3(s * (half + .008f), r, z), Vec3(s, 0, 0), .58f * r, ink::steel * .8f, 8);
    }
}
}
void lorry(Hand h, Load l, const Vec3& cab, const Vec3& body, const char* name) {
    Pen& p = h.kit;
    SimpleMeshData &m = p.of(K::Metal), &b = p.of(K::Plaster);
    const float w = 1.18f, r = .47f;
    p.slab(m, -.5f, .5f, .62f, .92f, -3.75f, 2.3f, ink::iron, fAll);
    for (float z : { 2.75f, -1.75f, -2.75f }) wheelPair(p, z, r, w, z > 0 ? .30f : .48f);
    // The cab: a chin, a raked screen, doors, a roof.
    p.slab(b, -w, w, 1.02f, 1.62f, 1.95f, 3.72f, cab, fAll);
    p.slab(b, -w + .06f, w - .06f, .52f, 1.02f, 3.30f, 3.76f, cab * .7f, fAll);
    p.sheet(m, Vec3(0, .25f, 1), Vec3(-w + .1f, 1.62f, 3.70f), Vec3(w - .1f, 1.62f, 3.70f), Vec3(w - .16f, 2.46f, 3.42f),
        Vec3(-w + .16f, 2.46f, 3.42f), ink::pane);
    for (float s : { -1.0f, 1.0f }) {
        p.sheet(b, Vec3(s, .05f, 0), Vec3(s * w, 1.62f, 1.95f), Vec3(s * w, 1.62f, 3.71f), Vec3(s * (w - .06f), 2.46f, 3.43f),
            Vec3(s * (w - .06f), 2.46f, 1.95f), cab);
        p.sheet(m, Vec3(s, .05f, 0), Vec3(s * (w + .012f), 1.68f, 2.25f), Vec3(s * (w + .012f), 1.68f, 3.45f), Vec3(s * (w - .045f), 2.34f, 3.28f),
            Vec3(s * (w - .045f), 2.34f, 2.25f), ink::pane);
        p.slab(m, s * (w + .16f) - .07f, s * (w + .16f) + .07f, 1.75f, 2.2f, 3.38f, 3.44f, ink::iron, fAll);
        p.face(p.glow(), s * .82f - .16f, s * .82f + .16f, .68f, .86f, 3.768f, Vec3(.7f, .7f, .62f));
        p.slab(m, s * w - .02f * s - .02f, s * w - .02f * s + .02f, .50f, .98f, -.9f, 1.4f, ink::iron, fAll);
    }
    p.slab(b, -w + .06f, w - .06f, 2.46f, 2.54f, 1.95f, 3.43f, cab * .9f, fAll);
    p.face(b, -w + .06f, w - .06f, 1.62f, 2.46f, 1.95f, cab * .8f, -1);
    p.slab(m, -.7f, .7f, 1.1f, 1.5f, 3.72f, 3.745f, ink::iron, fF);
    p.face(b, -.24f, .24f, .60f, .72f, 3.768f, Vec3(.62f, .52f, .22f));
    if (l == Load::Box) {
        p.slab(b, -w - .04f, w + .04f, .95f, 3.35f, -3.85f, 1.85f, body, fAll);
        for (float s : { -1.0f, 1.0f }) {
            Pen q = beside(p, s, s * (w + .04f));
            letters(q, name, s, 2.35f, .012f, .62f, 5.0f, cab, .2f);
            letters(q, "MOVED WITH CARE", s, 1.65f, .012f, .2f, 3.6f, cab * .8f);
            const float a = s > 0 ? -1.85f : -3.85f;
            q.slab(K::Brushed, a, a + 5.7f, .95f, 1.03f, 0, .02f, ink::steel, fF | fT);
        }
        Pen back = p.in(0, 0, -3.85f, 2);
        roller(back, -1.0f, 1.0f, 1.05f, 2.95f, .01f, ink::steel);
    } else if (l == Load::Tank) {
        const int n = 14;
        for (int i = 0; i < n; ++i) {
            const float a = TWO_PI * (float)i / (float)n, e = TWO_PI * (float)(i + 1) / (float)n, X = 1.12f, Y = .88f, y = 1.92f;
            const Vec3 A(X * std::sin(a), y + Y * std::cos(a), 0), B(X * std::sin(e), y + Y * std::cos(e), 0), z0(0, 0, -3.7f), z1(0, 0, 1.75f);
            p.sheet(m, Vec3(A.x + B.x, A.y + B.y - 2 * y, 0), A + z0, B + z0, B + z1, A + z1, body);
            for (float s : { 1.0f, -1.0f }) nymesh::tri(m, p.f.z * s, p.at(A + (s > 0 ? z1 : z0)), p.at(B + (s > 0 ? z1 : z0)),
                p.at(Vec3(0, y, 0) + (s > 0 ? z1 : z0)), body * .85f);
        }
        for (float z : { -2.4f, -.9f, .6f }) p.turnedOn(K::Brushed, 0, 2.74f, z, { { .26f, 0 }, { .26f, .16f }, { 0, .18f } }, ink::steel, 9);
        p.slab(m, -.38f, .38f, 2.80f, 2.84f, -3.3f, 1.3f, ink::iron, fAll);
        ladder(p, .6f, -3.82f, .7f, 2.8f, ink::steel, -1);
        for (float s : { -1.0f, 1.0f }) { Pen q = beside(p, s, s * 1.135f); letters(q, name, s, 1.92f, .012f, .5f, 4.4f, cab, .2f); }
    } else if (l == Load::Flat) {
        p.slab(K::Planks, -w, w, .95f, 1.08f, -3.85f, 1.85f, kPlank * .8f, fAll);
        p.slab(m, -w, w, 1.08f, 2.1f, 1.72f, 1.82f, body, fAll);
        for (int i = 0; i < 6; ++i) for (float s : { -1.0f, 1.0f }) p.slab(m, s * (w - .04f) - .03f, s * (w - .04f) + .03f, 1.08f, 1.75f,
            -3.7f + 1.02f * (float)i, -3.63f + 1.02f * (float)i, body * .7f);
    } else {
        const Vec3 a(0, 1.75f, 1.5f), c(0, 2.55f, -2.6f);
        const float ra[6] = { .45f, 1.0f, 1.18f, 1.15f, .75f, .42f };
        for (int i = 0; i < 5; ++i) p.pipe(m, lerp(a, c, (float)i / 5.0f), lerp(a, c, (float)(i + 1) / 5.0f), ra[i], ra[i + 1],
            i & 1 ? body : lerp(body, cab, .7f), 12);
        p.disc(m, a, Vec3(0, -.2f, 1), ra[0], body * .7f, 12);
        p.disc(m, c, Vec3(0, .2f, -1), ra[5], ink::iron, 12);
        p.sheet(m, Vec3(0, .5f, -1), Vec3(-.4f, 2.0f, -3.0f), Vec3(.4f, 2.0f, -3.0f), Vec3(.25f, 1.1f, -4.1f), Vec3(-.25f, 1.1f, -4.1f),
            ink::steel, true);
        for (float s : { -.7f, .7f }) { p.pipe(K::Ironwork, Vec3(s, .9f, -2.9f), Vec3(s * .5f, 2.4f, -2.7f), .05f, ink::iron, 4);
            p.pipe(K::Ironwork, Vec3(s, .9f, 1.6f), Vec3(s * .4f, 1.7f, 1.5f), .05f, ink::iron, 4); }
    }
    h.solid(-w, w, .3f, l == Load::Flat ? 1.1f : 3.3f, -3.85f, 1.9f, Surface::ThinMetal);
    h.solid(-w, w, .3f, 2.5f, 1.9f, 3.75f, Surface::ThinMetal);
}
void forklift(Hand h, const Vec3& paint, float lift) {
    Pen& p = h.kit;
    p.slab(K::Metal, -.55f, .55f, .28f, .95f, -1.05f, .55f, paint, fAll);
    p.slab(K::Metal, -.5f, .5f, .95f, 1.25f, -1.10f, -.55f, paint * .8f, fAll);
    p.slab(K::Moulded, -.25f, .25f, .95f, 1.08f, -.45f, .05f, ink::black, fAll);
    p.slab(K::Moulded, -.25f, .25f, 1.08f, 1.5f, -.52f, -.42f, ink::black, fAll);
    for (float x : { -.5f, .5f }) {
        p.pipe(K::Ironwork, Vec3(x, .95f, .5f), Vec3(x, 2.1f, .3f), .035f, ink::iron, 4);
        p.pipe(K::Ironwork, Vec3(x, 1.2f, -.95f), Vec3(x, 2.1f, -.7f), .035f, ink::iron, 4);
        p.slab(K::Ironwork, x * .7f - .05f, x * .7f + .05f, .08f, 2.5f, .72f, .84f, ink::iron);
        p.slab(K::Brushed, x * .7f - .06f, x * .7f + .06f, lift, lift + .05f, .84f, 1.95f, ink::steel, fAll);
        for (float z : { -.7f, .4f }) tyre(p, Vec3(x * 1.05f, .26f, z), Vec3(1, 0, 0), .26f, .2f, true);
    }
    p.slab(K::Ironwork, -.5f, .5f, 2.1f, 2.14f, -.72f, .32f, ink::iron, fAll);
    p.slab(K::Ironwork, -.45f, .45f, lift, lift + .7f, .84f, .88f, ink::iron, fAll);
    h.solid(-.6f, .6f, 0, 2.1f, -1.1f, .85f, Surface::Metal);
}
void ladder(Pen& p, float x, float z, float y0, float y1, const Vec3& col, float side, bool cage) {
    for (float s : { -.22f, .22f }) p.pipe(K::Metal, Vec3(x + s, y0, z), Vec3(x + s, y1, z), .02f, col, 3);
    for (float y = y0 + .3f; y < y1 - .05f; y += .34f) p.pipe(K::Metal, Vec3(x - .22f, y, z), Vec3(x + .22f, y, z), .013f, col, 3);
    if (!cage) return;
    for (float y = y0 + 2.4f; y < y1 + .8f; y += 1.1f)
        for (int i = 0; i < 5; ++i) {
            auto at = [&](int k) { const float a = PI * (float)k / 5.0f; return Vec3(x - .36f * std::cos(a), y, z + side * .72f * std::sin(a)); };
            p.pipe(K::Metal, at(i), at(i + 1), .014f, col, 3);
            if (y < y1 - .4f) p.pipe(K::Metal, at(i), at(i) + Vec3(0, 1.1f, 0), .010f, col, 3);
        }
}
void mesh(Hand& h, float x0, float x1, float z, float high, const Vec3& col, bool wire) {
    Pen& p = h.kit;
    const int n = std::max(1, (int)std::lround((x1 - x0) / 3.0f));
    SimpleMeshData& m = p.of(K::Metal);
    for (int i = 0; i <= n; ++i) {
        const float x = lerpf(x0, x1, (float)i / (float)n);
        p.pipe(m, Vec3(x, 0, z), Vec3(x, high, z), .035f, .035f, col, 4);
        if (wire) p.pipe(m, Vec3(x, high, z), Vec3(x, high + .4f, z + .3f), .02f, .02f, col, 3);
        if (i == n) break;
        // The netting: diagonals wide enough apart to be drawn.
        const float w = (x1 - x0) / (float)n;
        for (float d = -high; d < w; d += .55f) for (float s : { 1.0f, -1.0f }) {
            const float a = std::max(d, 0.0f), b = std::min(d + high, w), ya = a - d, yb = b - d;
            if (b - a < .1f) continue;
            const float u = s > 0 ? x + a : x + w - a, v = s > 0 ? x + b : x + w - b;
            const Vec3 t(0, .011f, 0);
            p.sheet(m, Vec3(0, 0, 1), Vec3(u, ya, z) - t, Vec3(u, ya, z) + t, Vec3(v, yb, z) + t, Vec3(v, yb, z) - t, col, true);
        }
    }
    for (float y : { .06f, high }) p.pipe(m, Vec3(x0, y, z), Vec3(x1, y, z), .022f, .022f, col, 4);
    if (wire) for (int k = 1; k < 4; ++k) p.pipe(m, Vec3(x0, high + .13f * (float)k, z + .1f * (float)k),
        Vec3(x1, high + .13f * (float)k, z + .1f * (float)k), .009f, .009f, col, 3);
    h.solid(x0, x1, 0, high, z - .04f, z + .04f, Surface::ThinMetal);
}
void railings(Hand& h, float x0, float x1, float z, float high, const Vec3& col, float gap) {
    Pen& p = h.kit;
    SimpleMeshData& m = p.of(K::Metal);
    const int n = std::max(1, (int)std::lround((x1 - x0) / gap));
    for (int i = 1; i < n; ++i) {
        const float x = lerpf(x0, x1, (float)i / (float)n);
        for (float s : { 1.0f, -1.0f }) p.face(m, x - .014f, x + .014f, .22f, high, z, col, s);
        nymesh::tri(m, p.f.z, p.at(Vec3(x - .03f, high, z + .001f)), p.at(Vec3(x + .03f, high, z + .001f)), p.at(Vec3(x, high + .11f, z + .001f)),
            col);
    }
    const int posts = std::max(1, (int)std::lround((x1 - x0) / 3.2f));
    for (int i = 0; i <= posts; ++i) {
        const float x = lerpf(x0, x1, (float)i / (float)posts);
        p.slab(m, x - .035f, x + .035f, .2f, high + .08f, z - .035f, z + .035f, col);
        p.turnedOn(K::Metal, x, high + .08f, z, { { .05f, 0 }, { .06f, .05f }, { 0, .12f } }, col, 5);
    }
    for (float y : { .30f, high - .16f }) p.slab(m, x0, x1, y, y + .035f, z - .018f, z + .018f, col, fAll);
    p.slab(K::Granite, x0, x1, 0, .2f, z - .11f, z + .11f, kGranite);
    h.solid(x0, x1, 0, high, z - .05f, z + .05f, Surface::Metal);
}
void bunting(Pen& p, const Vec3& a, const Vec3& b, float sag, uint32_t seed) {
    static const Vec3 cloths[5] = { ink::red, ink::yellow, ink::white, ink::sky, ink::green };
    const int n = std::max(3, (int)(length(b - a) / .55f));
    SimpleMeshData& m = p.of(K::Plaster);
    auto at = [&](float t) { return lerp(a, b, t) - Vec3(0, sag * 4 * t * (1 - t), 0); };
    const Vec3 side = normalizeSafe(cross(b - a, Vec3(0, 1, 0)), Vec3(0, 0, 1));
    for (int i = 0; i < n; ++i) {
        const Vec3 u = at((float)i / (float)n), v = at(((float)i + .8f) / (float)n), w = (u + v) * .5f - Vec3(0, pick(seed, .30f, .42f), 0) +
            side * pick(seed, -.12f, .12f);
        const Vec3 c = cloths[dice(seed, 5)];
        for (float s : { 1.0f, -1.0f }) nymesh::tri(m, p.f.dir(side.x, side.y, side.z) * s, p.at(u), p.at(v), p.at(w), c);
        p.pipe(p.of(K::Ironwork), u, at((float)(i + 1) / (float)n), .008f, .008f, ink::iron, 3);
    }
}
void bulbs(Pen& p, const Vec3& a, const Vec3& b, float sag, const Vec3& light) {
    const int n = std::max(3, (int)(length(b - a) / .9f));
    auto at = [&](int i) { const float t = (float)i / (float)n; return lerp(a, b, t) - Vec3(0, sag * 4 * t * (1 - t), 0); };
    for (int i = 0; i < n; ++i) {
        p.pipe(p.of(K::Ironwork), at(i), at(i + 1), .008f, .008f, ink::iron, 3);
        if (i) nymesh::ball(p.glow(), p.at(at(i) - Vec3(0, .07f, 0)), Vec3(.05f, .07f, .05f), light, 3, 5);
    }
}
void workLamp(Hand& h, float x, float y, float z, float power) {
    nyshop::pendant(h.kit, x, y, z, .5f, ink::green * .7f, kWarm, 0);
    if (power > 0) h.lamp(x, y - .8f, z, kWarm, power, 13);
}
void hangingTube(Hand& h, float x, float y, float z, float len, bool alongX, float power) {
    const float a = alongX ? .5f * len : .13f, b = alongX ? .13f : .5f * len;
    nyshop::tube(h.kit, x - a, x + a, z - b, z + b, y, kCool * .9f);
    if (power > 0) h.lamp(x, y - .3f, z, kCool, power, 14);
}
void puddle(Pen& p, float x, float z, float r, uint32_t seed, float y) {
    const int n = 11;
    std::vector<Vec3> o;
    const float turn = pick(seed, 0, 3), flat = pick(seed, .45f, .8f);
    for (int i = 0; i < n; ++i) {
        const float a = TWO_PI * (float)i / (float)n, q = r * pick(seed, .78f, 1.1f), u = q * std::cos(a), v = flat * q * std::sin(a);
        o.push_back(p.at(Vec3(x + u * std::cos(turn) - v * std::sin(turn), y, z + u * std::sin(turn) + v * std::cos(turn))));
    }
    const Vec3 mid = p.at(Vec3(x, y, z));
    for (int i = 0; i < n; ++i) nymesh::tri(p.of(K::Metal), kUp, mid, o[(size_t)i], o[(size_t)((i + 1) % n)], Vec3(.13f, .15f, .17f));
}
void flower(Pen& p, float x, float y, float z, float r, const Vec3& col) {
    p.turnedOn(K::Plaster, x, y, z, { { .3f * r, -.4f * r }, { r, .1f * r }, { 0, .5f * r } }, col, 5); }
void bed(Pen& p, Dice& g, float x0, float x1, float z0, float z1, const Vec3& bloom) {
    p.slab(K::Granite, x0, x1, 0, .16f, z0, z1, kGranite);
    p.floor(K::Grass, x0 + .1f, x1 - .1f, z0 + .1f, z1 - .1f, .175f, Vec3(.45f, .36f, .26f));
    const int n = std::min(60, (int)((x1 - x0) * (z1 - z0) * 2.6f));
    for (int i = 0; i < n; ++i) {
        const float x = g.in(x0 + .25f, x1 - .25f), z = g.in(z0 + .25f, z1 - .25f), s = g.in(.16f, .30f);
        p.turnedOn(K::Grass, x, .17f, z, { { .6f * s, 0 }, { s, .5f * s }, { 0, 1.1f * s } }, kHedge * g.in(.7f, 1.1f), 5);
        if (g.chance(.75f)) flower(p, x + g.in(-.1f, .1f), .22f + 1.0f * s, z, .07f, bloom * g.in(.75f, 1.1f));
    }
}
void cypress(Hand& h, float x, float z, float high) {
    const float r = .13f * high;
    h.trim.turnedOn(K::Wood, x, 0, z, { { .11f, 0 }, { .09f, .7f } }, Vec3(.20f, .14f, .09f), 6);
    h.trim.turnedOn(K::Grass, x, .5f, z, { { .35f * r, 0 }, { r, .16f * high }, { .92f * r, .38f * high }, { .55f * r, .72f * high }, { 0,
                high - .5f } }, Vec3(.26f, .42f, .22f), 9);
    h.solid(x - .15f, x + .15f, 0, 2, z - .15f, z + .15f, Surface::Wood);
}
}}} // namespace pm::queenspart::works
