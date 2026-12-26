// QueensHomesShapes.cpp - what a house of the third borough is dressed with: roofs of
// every section, dormers, sashes, doors, awnings, and the seven kinds of front fence.
#include "QueensHomesKit.h"

namespace pm { namespace queenspart { namespace qhomes {

void Runs::add(const Vec3& a, const Vec3& b, float high, float thick) {
    const bool ew = std::fabs(a.x - b.x) > std::fabs(a.z - b.z);
    const float p = ew ? a.x : a.z, q = ew ? b.x : b.z;
    if (std::fabs(p - q) > .12f) m_all.push_back({ ew, ew ? .5f * (a.z + b.z) : .5f * (a.x + b.x), std::min(p, q), std::max(p, q), high, thick });
}
void Runs::into(NyDetail& out) {
    std::sort(m_all.begin(), m_all.end(), [](const Run& a, const Run& b) {
        return a.ew != b.ew ? a.ew : std::fabs(a.line - b.line) > .02f ? a.line < b.line : a.lo < b.lo; });
    for (size_t i = 0; i < m_all.size(); ) {
        Run r = m_all[i++];
        while (i < m_all.size() && m_all[i].ew == r.ew && std::fabs(m_all[i].line - r.line) < .09f && m_all[i].lo < r.hi + .16f && m_all[i].hi - r.lo < 60.0f) {
            r.hi = std::max(r.hi, m_all[i].hi); r.high = std::max(r.high, m_all[i].high); r.thick = std::max(r.thick, m_all[i].thick);
            ++i;
        }
        const float c = .5f * (r.lo + r.hi), h = .5f * (r.hi - r.lo);
        out.solid(r.ew ? Vec3(c, .5f * r.high, r.line) : Vec3(r.line, .5f * r.high, c), r.ew ? Vec3(h, .5f * r.high, r.thick) : Vec3(r.thick,
            .5f * r.high, h), Surface::Wood);
    }
    m_all.clear();
}

// ================================= plain =====================================
void slab(Kit& k, Mesh& m, float x0, float x1, float y0, float y1, float z0, float z1, const Vec3& col, int faces) {
    k.box(m, .5f * (x0 + x1), .5f * (y0 + y1), .5f * (z0 + z1), .5f * std::fabs(x1 - x0), .5f * (y1 - y0), .5f * std::fabs(z1 - z0), col, faces);
}
void face(Kit& k, Mesh& m, float x0, float x1, float y0, float y1, float z, const Vec3& col, bool back) {
    k.sheet(m, Vec3(0, 0, back ? -1.0f : 1.0f), Vec3(x0, y0, z), Vec3(x1, y0, z), Vec3(x1, y1, z), Vec3(x0, y1, z), col);
}
void slat(Kit& k, Mesh& m, float x, float y0, float y1, float z, float hx, const Vec3& col) {
    k.sheet(m, Vec3(0, 0, 1), Vec3(x - hx, y0, z), Vec3(x + hx, y0, z), Vec3(x + hx, y1, z), Vec3(x - hx, y1, z), col, true);
}

// ================================= roofs =====================================
void folded(Kit& k, bool alongX, float cx, float y, float cz, float run, const std::vector<Fold>& p, float over, const Vec3& tiles, S wall,
    const Vec3& tint, const Vec3& trim) {
    auto P = [&](float u, float d, float h) { return alongX ? Vec3(cx + u, y + h, cz + d) : Vec3(cx + d, y + h, cz + u); };
    auto D = [&](float u, float d, float h) { return alongX ? Vec3(u, h, d) : Vec3(d, h, u); };
    const size_t n = p.size();
    std::vector<Fold> e = p;
    // The outer slopes run on past the walls.
    auto on = [&](Fold& a, const Fold& b) { const float dx = a.d - b.d, dy = a.y - b.y, l = std::max(.01f, std::sqrt(dx * dx + dy * dy));
        a.d += dx / l * over; a.y += dy / l * over; };
    on(e[0], p[1]);
    on(e[n - 1], p[n - 2]);
    const float U = run + over * .8f, t = .10f;
    const bool big = over > .18f;                                        // a hand of eave has no underside worth drawing
    Mesh &m = k[S::RoofShingle], &w = k[S::SignBoard];
    for (size_t i = 0; i + 1 < n; ++i) {
        const Fold a = e[i], b = e[i + 1];
        const Vec3 up = D(0, a.y - b.y, b.d - a.d);
        k.sheet(m, up, P(-U, a.d, a.y + t), P(U, a.d, a.y + t), P(U, b.d, b.y + t), P(-U, b.d, b.y + t), tiles * (i & 1 ? 1.0f : 1.06f));
        for (float s : { -1.0f, 1.0f }) {
            k.sheet(w, D(s, 0, 0), P(s * U, a.d, a.y - .07f), P(s * U, b.d, b.y - .07f), P(s * U, b.d, b.y + t), P(s * U, a.d, a.y + t), trim);
            if (big) k.sheet(w, up * -1.0f, P(s * run, a.d, a.y), P(s * U, a.d, a.y), P(s * U, b.d, b.y), P(s * run, b.d, b.y), trim * .72f);
            k.tri(k[wall], D(s, 0, 0), P(s * run, 0, 0), P(s * run, p[i].d, p[i].y), P(s * run, p[i + 1].d, p[i + 1].y), tint);
        }
    }
    for (int s : { 0, 1 }) {                                            // gutter board and soffit
        const Fold a = s ? e[n - 1] : e[0], b = s ? p[n - 1] : p[0];
        k.sheet(w, D(0, s ? 1.0f : -1.0f, 0), P(-U, a.d, a.y - .07f), P(U, a.d, a.y - .07f), P(U, a.d, a.y + t), P(-U, a.d, a.y + t), trim);
        if (big) k.sheet(w, Vec3(0, -1, 0), P(-run, a.d, a.y - .02f), P(run, a.d, a.y - .02f), P(run, b.d, b.y - .02f), P(-run, b.d, b.y - .02f),
            trim * .72f);
    }
}
void sash(Kit& k, float x, float y, float z, float hw, float hh, const Vec3& frame, int cols) {
    face(k, k[S::Wood], x - hw - .08f, x + hw + .08f, y - hh - .08f, y + hh + .08f, z, frame);
    for (int i = 0; i < cols; ++i)
        for (int j = 0; j < 2; ++j) {
            const float a = x - hw + 2 * hw * (float)i / (float)cols, b = x - hw + 2 * hw * (float)(i + 1) / (float)cols;
            face(k, k[S::Metal], a + .025f, b - .025f, y + hh * (float)(j - 1) + .025f, y + hh * (float)j - .025f, z + .02f,
                kPane * (j ? 1.0f : 1.25f));
        }
}
void dormer(Kit& k, float x, float y, float z, float half, float high, float back, const Vec3& tiles, S wall, const Vec3& tint) {
    slab(k, k[wall], x - half, x + half, y, y + high, z - back, z, tint, kFace3);
    folded(k, false, x, y + high, z - .5f * back, .5f * back, { { -half, 0 }, { 0, .62f * half }, { half, 0 } }, .14f, tiles, wall, tint,
        kWhite * .9f);
    sash(k, x, y + .5f * high + .06f, z + .02f, half * .58f, .36f * high, kWhite * .9f, 1);
}
void chimney(Kit& k, float x, float z, float y0, float y1, const Vec3& brick, int pots) {
    slab(k, k[S::Brick], x - .30f * (float)pots - .12f, x + .30f * (float)pots + .12f, y0, y1, z - .32f, z + .32f, brick, Sides);
    slab(k, k[S::Stone], x - .30f * (float)pots - .19f, x + .30f * (float)pots + .19f, y1, y1 + .12f, z - .39f, z + .39f, kLime * .65f, Whole);
    for (int i = 0; i < pots; ++i) k.pipe(k[S::Plaster], Vec3(x + .6f * ((float)i - .5f * (float)(pots - 1)), y1 + .1f, z),
        Vec3(x + .6f * ((float)i - .5f * (float)(pots - 1)), y1 + .52f, z), .13f, Vec3(.42f, .22f, .14f), 6);
}

// ================================= fronts ====================================
void awning(Kit& k, float x0, float x1, float y, float z, float out, float drop, const Vec3& a, const Vec3& b, int stripes) {
    Mesh& c = k[S::AwningCloth];
    const float w = (x1 - x0) / (float)stripes, z1 = z + out, y1 = y - drop;
    for (int i = 0; i < stripes; ++i) {
        const float p = x0 + w * (float)i, q = p + w;
        const Vec3 col = i & 1 ? b : a;
        k.sheet(c, Vec3(0, out, drop), Vec3(p, y, z), Vec3(q, y, z), Vec3(q, y1, z1), Vec3(p, y1, z1), col);
        face(k, c, p, q, y1 - (i & 1 ? .13f : .18f), y1, z1, col * .95f);
    }
    k.sheet(c, Vec3(0, -out, -drop), Vec3(x0, y - .01f, z), Vec3(x1, y - .01f, z), Vec3(x1, y1 - .01f, z1), Vec3(x0, y1 - .01f, z1), a * .6f);
    for (float s : { -1.0f, 1.0f }) {
        const float x = s < 0 ? x0 : x1;
        k.tri(c, Vec3(s, 0, 0), Vec3(x, y, z), Vec3(x, y1, z), Vec3(x, y1, z1), a * .85f);
    }
}
void number(Kit& k, float x, float y, float z, float high, int street, int house, const Vec3& col) {
    char t[12];                                                         // the borough's own way: the cross street, a dash, the house
    std::snprintf(t, sizeof t, "%d-%02d", street, house);
    k.text(k[S::Metal], t, Vec3(x, y, z), Vec3(-1, 0, 0), Vec3(0, 1, 0), high, col);
}
void doorway(Kit& far_, Kit& k, float x, float y, float z, float out, const Vec3& leaf, const Vec3& trim, int look, float head, float cap) {
    // The frame is deep enough to hide the pane and the sill it is set over.
    const float hw = .74f, top = y + head + cap, f = z + out;
    slab(far_, far_[look % 3 ? S::Plaster : S::Stone], x - hw, x + hw, 0, top, z, f, trim, kFace3 | Top);
    face(far_, far_[S::Wood], x - .48f, x + .48f, y, y + head, f + .015f, leaf);
    Mesh &w = k[S::Wood], &m = k[S::Metal];
    // Over it: a fan of glass, or a plain light with a bar.
    if (cap > .4f && look % 2) {
        for (int i = 0; i < 3; ++i) {
            const float a = PI * (float)i / 3 + .05f, b = PI * (float)(i + 1) / 3 - .05f;
            k.tri(m, Vec3(0, 0, 1), Vec3(x, y + head + .06f, f + .02f), Vec3(x - .46f * std::cos(a), y + head + .06f + .36f * std::sin(a), f + .02f),
                Vec3(x - .46f * std::cos(b), y + head + .06f + .36f * std::sin(b), f + .02f), kPane * 1.7f);
        }
    } else if (cap > .4f) face(k, m, x - .44f, x + .44f, y + head + .07f, y + head + .36f, f + .02f, kPane * 1.7f);
    switch (look % 5) {
    case 0: case 1: {                                                   // an aluminium storm door: glass with a scroll and an initial's bird
        const Vec3 al = look % 5 ? kVinyl : kZinc;
        for (float s : { -1.0f, 1.0f }) face(k, w, x + s * .44f - .045f, x + s * .44f + .045f, y, y + head, f + .045f, al);
        face(k, w, x - .4f, x + .4f, y, y + .48f, f + .035f, al);
        face(k, w, x - .4f, x + .4f, y + 1.02f, y + 1.10f, f + .035f, al);
        face(k, m, x - .4f, x + .4f, y + .48f, y + 1.02f, f + .025f, kPane * 1.4f);
        face(k, m, x - .4f, x + .4f, y + 1.10f, y + head - .04f, f + .025f, kPane * 1.4f);
        break;
    }
    case 2:                                                             // six panels
        for (int i = 0; i < 6; ++i) { const float px = x + (i & 1 ? .21f : -.21f), py = y + .32f + .62f * (float)(i / 2);
            face(k, w, px - .15f, px + .15f, py - .22f, py + .22f, f + .028f, leaf * 1.35f); }
        break;
    case 3:                                                             // a tall oval of cut glass
        k.disc(k[S::Plaster], Vec3(x, y + 1.25f, f + .03f), Vec3(0, 0, 1), .30f, trim, 8);
        k.disc(m, Vec3(x, y + 1.25f, f + .04f), Vec3(0, 0, 1), .25f, kPane * 2.2f, 8);
        break;
    default:                                                            // a small light behind an iron grille
        face(k, m, x - .2f, x + .2f, y + 1.25f, y + 1.75f, f + .03f, kPane * 1.6f);
        for (float s : { -.12f, 0.0f, .12f }) slat(k, m, x + s, y + 1.23f, y + 1.77f, f + .05f, .012f, kIron);
    }
    face(k, m, x + .33f, x + .40f, y + .94f, y + 1.02f, f + .06f, kGilt);
    k.box(k.glow(), x + .62f, y + 1.72f, f + .07f, .055f, .10f, .06f, kWarm * .8f, kFace3);
    k.box(m, x + .62f, y + 1.85f, f + .07f, .075f, .03f, .08f, kIron, Front);
    k.box(m, x - .61f, y + 1.18f, f + .05f, .085f, .16f, .05f, look % 4 ? kIron : kZinc, Front | Left);      // the mail
}

// ================================= fences ====================================
void fence(Kit& b, Kit& k, float x0, float x1, float z, Fence kind, const Vec3& col, int posts) {
    if (x0 > x1) std::swap(x0, x1);
    const float len = x1 - x0, mid = .5f * (x0 + x1);
    if (len < .2f) return;
    auto bars = [&](Mesh& m, float gap, float y0, float y1, float half, const Vec3& c) {
        const int n = std::max(1, (int)(len / gap));
        for (int i = 0; i < n; ++i) { const float x = x0 + len * ((float)i + .5f) / (float)n; face(k, m, x - half, x + half, y0, y1, z, c); }
    };
    switch (kind) {
    case Fence::Iron:                                                   // painted bars on a brick kerb
        slab(b, b[S::Brick], x0, x1, 0, .24f, z - .10f, z + .10f, col, kSides3);
        for (float y : { .32f, .88f }) b.box(b[S::Ironwork], mid, y, z, .5f * len, .02f, .02f, kIron, Front | Back);
        bars(k[S::Ironwork], .30f, .24f, .98f, .016f, kIron);
        break;
    case Fence::Steel:                                                  // the shining kind: tube, hoops, gilt balls
        for (float y : { .52f, .92f }) b.box(b[S::ZincSheet], mid, y, z, .5f * len, .022f, .022f, kZinc * 1.25f, Front | Back);
        bars(k[S::ZincSheet], .30f, .10f, .92f, .016f, kZinc * 1.3f);
        for (float x = x0 + .4f; x < x1 - .1f; x += 1.35f) k.hoop(k[S::GoldLeaf], Vec3(x, .72f, z), Vec3(0, 0, 1), .10f, .13f, kGilt, 4);
        break;
    case Fence::Wall:                                                   // brick, a coping, every other brick left out near the top
        slab(b, b[S::Brick], x0, x1, 0, .56f, z - .09f, z + .09f, col, Front | Back);
        slab(b, b[S::Stone], x0, x1, .56f, .63f, z - .13f, z + .13f, kLime * .85f, kSides3);
        for (float x = x0 + .22f; x < x1 - .1f; x += 1.2f) face(k, k[S::Ironwork], x - .09f, x + .09f, .38f, .46f, z + .095f, kIron);
        break;
    case Fence::Links: {
        b.box(b[S::ZincSheet], mid, .98f, z, .5f * len, .022f, .022f, kZinc, Front | Back);
        const int n = std::max(1, (int)std::lround(len / .6f));
        for (int i = 0; i < n; ++i) {
            const float a = x0 + len * (float)i / (float)n, c = x0 + len * (float)(i + 1) / (float)n;
            k.sheet(k[S::Metal], Vec3(0, 0, 1), Vec3(a - .01f, .04f, z), Vec3(a + .01f, .04f, z), Vec3(c + .01f, .97f, z), Vec3(c - .01f, .97f, z),
                kZinc);
            k.sheet(k[S::Metal], Vec3(0, 0, 1), Vec3(c - .01f, .04f, z), Vec3(c + .01f, .04f, z), Vec3(a + .01f, .97f, z), Vec3(a - .01f, .97f, z),
                kZinc);
        }
        break;
    }
    case Fence::Pickets:
        for (float y : { .24f, .66f }) b.box(b[S::SignBoard], mid, y, z - .03f, .5f * len, .04f, .018f, kWhite * .95f, Front | Back);
        bars(k[S::SignBoard], .22f, .05f, .88f, .07f, kWhite);
        break;
    case Fence::Hedge: {
        const int n = std::max(1, (int)std::lround(len / 2.0f));
        for (int i = 0; i < n; ++i) {                                   // clipped by hand: no two lengths quite level
            const float a = x0 + len * (float)i / (float)n, c = x0 + len * (float)(i + 1) / (float)n,
                h = .84f + .05f * (float)((i * 5 + (int)(mid * 3)) % 4);
            slab(b, b[S::Grass], a, c, 0, h, z - .24f - .02f * (float)(i & 1), z + .20f + .02f * (float)(i & 1),
                kHedge * (.90f + .07f * (float)(i % 3)));
        }
        break;
    }
    default: {                                                          // turned balusters of cast stone
        slab(b, b[S::Stone], x0, x1, 0, .16f, z - .12f, z + .12f, kLime * .95f, kSides3);
        slab(b, b[S::Stone], x0, x1, .72f, .82f, z - .13f, z + .13f, kLime, kSides3);
        for (float x = x0 + .17f; x < x1 - .1f; x += .62f) k.lathe(k[S::Stone], x, .16f, z, { { .06f, 0 }, { .11f, .18f }, { .05f, .56f } }, kLime,
            4);
    }
    }
    if (kind != Fence::Hedge)
        for (int end = 1; end < 3; ++end) {
            if (!(posts & end)) continue;
            const float x = end == 1 ? x0 + .06f : x1 - .06f;
            const bool heavy = kind == Fence::Wall || kind == Fence::Balusters;
            const float h = heavy ? .15f : .035f, y = heavy ? .92f : 1.06f;
            slab(b, b[heavy ? kind == Fence::Wall ? S::Brick : S::Stone : kind == Fence::Pickets ? S::Wood : S::Metal], x - h, x + h, 0, y, z - h,
                z + h, heavy ? kind == Fence::Wall ? col : kLime * .95f : kind == Fence::Pickets ? kWhite : kind == Fence::Iron ? kIron : kZinc,
                heavy ? kFace3 | Top : kFace3);
            if (kind == Fence::Steel) k.ball(k[S::GoldLeaf], x, 1.12f, z, .07f, .07f, .07f, kGilt, 2, 5);
        }
}
void sideFence(Kit& k, float x, float z0, float z1, int kind, const Vec3& col, float high) {
    if (z0 > z1) std::swap(z0, z1);
    const float len = z1 - z0;
    if (len < .3f) return;
    auto sheet = [&](Mesh& m, float a, float b, float y0, float y1, float off, const Vec3& c) {
        k.sheet(m, Vec3(1, 0, 0), Vec3(x + off, y0, a), Vec3(x + off, y0, b), Vec3(x + off, y1, b), Vec3(x + off, y1, a), c, true);
    };
    const int n = std::min(3, std::max(1, (int)std::lround(len / (kind == 2 ? 9.0f : kind == 3 ? 3.0f : 3.4f))));
    for (int i = 0; i < n; ++i) {
        const float a = z0 + len * (float)i / (float)n, b = z0 + len * (float)(i + 1) / (float)n;
        const float shade = .88f + .06f * (float)((i * 3 + (int)z0) & 3);
        if (kind == 0) { sheet(k[S::Wood], a, b, .05f, high - .04f * (float)(i & 1), 0, col * shade); k.box(k[S::Wood], x, .5f * high + .04f, a,
            .05f, .5f * high + .04f, .05f, col * .7f, Right | Left); }
        else if (kind == 1) {
            k.pipe(k[S::ZincSheet], Vec3(x, 0, a), Vec3(x, high, a), .028f, kZinc, 3);
            k.sheet(k[S::ZincSheet], Vec3(1, 0, 0), Vec3(x, .05f, a), Vec3(x, .08f, a), Vec3(x, high, b), Vec3(x, high - .03f, b), kZinc, true);
            k.sheet(k[S::ZincSheet], Vec3(1, 0, 0), Vec3(x, .05f, b), Vec3(x, .08f, b), Vec3(x, high, a), Vec3(x, high - .03f, a), kZinc, true);
        } else if (kind == 2) { sheet(k[S::Plaster], a, b, .06f, high, 0, kVinyl * shade * 1.05f); sheet(k[S::Plaster], a, b, high, high + .10f,
            .012f, kVinyl * 1.05f); }
        else slab(k, k[S::Grass], x - .17f, x + .17f, 0, high * (.92f + .05f * (float)(i % 3)), a, b, kHedge * shade * 1.05f);
    }
    if (kind == 1) k.pipe(k[S::ZincSheet], Vec3(x, high, z0), Vec3(x, high, z1), .024f, kZinc, 3);
}
}}} // namespace pm::queenspart::qhomes
