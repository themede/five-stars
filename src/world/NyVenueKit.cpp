// NyVenueKit.cpp - glass fronts, escalators, steel, awnings, neon and tanks of fish.
#include "NyVenueKit.h"
#include "NyStreetKit.h"

namespace pm { namespace nyven {
namespace {
std::vector<NyVenueSpot>& noted() {
    static std::vector<NyVenueSpot> all;
    return all;
}
Vec3 level(const Vec3& v) { return Vec3(v.x, 0, v.z); }
}

std::vector<NyVenueSpot> takeSpots() {
    std::vector<NyVenueSpot> out;
    out.swap(noted());
    return out;
}
float spread(uint32_t i) {
    i = (i ^ (i >> 7)) * 0x9E3779B1u;
    i ^= i >> 15;
    i *= 0x85EBCA77u;
    return (float)((i ^ (i >> 13)) & 0xffffff) / 16777216.0f;
}

void VenueHouse::person(const Face& f, float x, float d, Act act, const char* what, bool back) {
    const Vec3 p = f.at(x, 0, d), n = back ? f.n * -1.0f : f.n;
    noted().push_back({ id, act, p.x, p.y, p.z, std::atan2(n.x, n.z), what });
}
void VenueHouse::glass(int sp, int wall, float a, float b, float y0, float y1, int cols, int rows, const Vec3& frame, bool shut) {
    const Box3 o = hatch(sp, wall, a, b, y0, y1, frame, 0);
    const Face f = wallOf(sp, wall);
    const float low = at(sp).b.y0, qa = x(sp, wall, a), qb = x(sp, wall, b), x0 = std::min(qa, qb), x1 = std::max(qa, qb);
    const float deep = wall & 1 ? o.u1 - o.u0 : o.v1 - o.v0, d = -.5f * deep, t = .035f;
    Mesh& m = s.fine.at(f.at(.5f * (x0 + x1), 0, 0)).of(K::Metal);
    for (int i = 0; i <= cols; ++i) {
        const float c = lerpf(x0 + t, x1 - t, (float)i / (float)cols);
        crate(m, f, c - t, c + t, y0 - low, y1 - low, d - .04f, d + .04f, frame, kNoTop | kNoFoot);
    }
    for (int i = 0; i <= rows; ++i) {
        const float y = lerpf(y0 - low + t, y1 - low - t, (float)i / (float)rows);
        crate(m, f, x0 + 2 * t, x1 - 2 * t, y - t, y + t, d - .03f, d + .03f, frame, kNoEnds);
    }
    if (shut) solidOn(s, f, x0, x1, y0 - low, y1 - low, d - .04f, d + .04f, Surface::Glass);
}
void VenueHouse::entrance(int volume, int sp, int wall, float a, float b, float high, const Vec3& frame) {
    const Box3 o = door(sp, wall, a, b, high, frame, .10f);
    const Face f = outer(volume, wall);
    const float p = on(volume, wall, a), q = on(volume, wall, b);
    openDoors(s, f, std::min(p, q), std::max(p, q), o.y0, o.y1, -.10f, frame);
}

void byStorey(NyDetail& out, size_t from, const std::vector<float>& floors) {
    std::vector<NyPart> cut;
    for (size_t i = from; i < out.parts.size(); ++i) {
        NyPart& p = out.parts[i];
        if (p.range <= 0 || p.range > 200) { cut.push_back(std::move(p)); continue; }
        std::vector<NyPart> level_(floors.size() + 1);
        for (NyPart& q : level_) { q.range = p.range; q.clean = p.clean; q.lit = p.lit; }
        auto share = [&](const Mesh& m, auto into) {
            std::vector<std::vector<int>> seen(level_.size(), std::vector<int>(m.verts.size(), -1));
            for (size_t k = 0; k + 2 < m.idx.size(); k += 3) {
                const float y = (m.verts[m.idx[k]].pos.y + m.verts[m.idx[k + 1]].pos.y + m.verts[m.idx[k + 2]].pos.y) / 3;
                size_t l = 0;
                while (l < floors.size() && y > floors[l]) ++l;
                Mesh& t = into(level_[l]);
                for (size_t c = 0; c < 3; ++c) {
                    int& v = seen[l][m.idx[k + c]];
                    if (v < 0) { v = (int)t.verts.size(); t.verts.push_back(m.verts[m.idx[k + c]]); }
                    t.idx.push_back((uint32_t)v);
                }
            }
        };
        for (int s = 0; s < (int)std::size(p.skin); ++s) share(p.skin[s], [s](NyPart& q) -> Mesh& { return q.skin[s]; });
        share(p.glow, [](NyPart& q) -> Mesh& { return q.glow; });
        for (NyPart& q : level_) if (q.tris()) cut.push_back(std::move(q));
    }
    out.parts.resize(from);
    for (NyPart& q : cut) out.parts.push_back(std::move(q));
}

// -------------------------------------------------------------- structure ---
void escalator(VenueHouse& w, const Face& f, const Escalator& e, const Vec3& side, const Vec3& pane) {
    const float rise = e.high / (float)e.steps, run = e.run(), h = .5f * e.wide, slope = e.high / run;
    for (int i = 0; i < e.steps; ++i) {
        const float d0 = e.tread * (float)i, b = rise * ((float)i + .5f);
        solidOn(w.s, f, -h, h, std::max(0.0f, b - .5f), b, d0, d0 + e.tread, Surface::Metal);
    }
    NyPart& q = w.h.form(inPlan(w.s.plan, f.at(0, 0, .5f * run)).x, inPlan(w.s.plan, f.at(0, 0, .5f * run)).z);
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    auto strip = [&](Mesh& to, const Vec3& out, float x, float lo, float hi, const Vec3& col) {            // a band along the slope
        facing(to, out, f.at(x, lo, 0), f.at(x, lo + e.high, run), f.at(x, hi + e.high, run), f.at(x, hi, 0), col);
    };
    for (float s : { -1.0f, 1.0f }) {
        const float in = s * h, out = s * (h + .16f), mid = s * (h + .08f), gl = s * (h + .03f);
        strip(m, f.r * -s, in, -.42f, .24f, side * 1.2f);
        strip(m, f.r * s, out, -.42f, .24f, side);
        facing(m, kUp, f.at(in, .24f, 0), f.at(out, .24f, 0), f.at(out, .24f + e.high, run), f.at(in, .24f + e.high, run), side * 1.4f);
        strip(p, f.r * -s, mid - s * .02f, .24f, .86f, pane);
        strip(p, f.r * s, mid + s * .02f, .24f, .86f, pane);
        for (int i = 1; i < 6; ++i) {                              // joints in the glass
            const float d = run * (float)i / 6.0f, y = slope * d;
            beam(m, f.at(gl, y + .26f, d), f.at(gl, y + .84f, d), .008f, kChrome);
        }
        // The belt, round the two ends and out level over the plates.
        const Vec3 a0 = f.at(mid, .92f, -.55f), a1 = f.at(mid, .92f, 0), b0 = f.at(mid, .92f + e.high, run),
                   b1 = f.at(mid, .92f + e.high, run + .55f);
        for (const auto& l : { std::pair<Vec3, Vec3>{ a0, a1 }, { a1, b0 }, { b0, b1 } }) beam(p, l.first, l.second, .04f, kRubber);
        for (int end = 0; end < 2; ++end) {
            const Face g{ end ? f.at(mid, e.high, run + .55f) : f.at(mid, 0, -.55f), end ? f.r * -1.0f : f.r, end ? f.n : f.n * -1.0f, 0 };
            const Vec3 o = g.at(0, .50f, 0);
            for (int i = 0; i < 6; ++i) {
                const float t0 = PI * (float)i / 6.0f, t1 = PI * (float)(i + 1) / 6.0f;
                beam(p, o + kUp * (.42f * std::cos(t0)) + g.n * (.42f * std::sin(t0)), o + kUp * (.42f * std::cos(t1)) + g.n * (.42f * std::sin(t1)),
                     .04f, kRubber);
            }
            crate(m, g, -.08f, .08f, 0, .24f, -.55f, .28f, side, kNoFoot);
            crate(p, g, -.02f, .02f, .24f, .88f, -.55f, 0, pane, 0);
            solidOn(w.s, g, -.08f, .08f, 0, .96f, -.55f, .35f, Surface::Glass);
        }
        for (float d0 = 0; d0 < run - .1f;) {                      // a wall to each side in lengths a body cannot step over
            const float d1 = std::min(run, d0 + 5 * e.tread), y = slope * d0;
            solidOn(w.s, f, std::min(in, out), std::max(in, out), std::max(0.0f, y - .4f), slope * d1 + .96f, d0, d1, Surface::Glass);
            d0 = d1;
        }
    }
    facing(m, -kUp, f.at(-h - .16f, -.42f, 0), f.at(h + .16f, -.42f, 0), f.at(h + .16f, e.high - .42f, run), f.at(-h - .16f, e.high - .42f, run),
           side * .8f);
    for (float d : { 1.0f, 3.2f, 5.4f })
        if (d < run - 1) bar(q.glow, { f.at(0, slope * d + .20f, d), f.n, f.r, 0 }, -.5f, .5f, 0, .02f, h - .02f, h - .005f, kCool * .7f, 0);
    for (int end = 0; end < 2; ++end) {                            // comb plates, a yellow edge to each
        const float d = end ? run : -.8f, y = end ? e.high : 0;
        facing(m, kUp, f.at(-h, y + .022f, d), f.at(h, y + .022f, d), f.at(h, y + .022f, d + .8f), f.at(-h, y + .022f, d + .8f), kSteel * .8f);
        const float g = end ? run + .02f : -.09f;
        facing(p, kUp, f.at(-h, y + .030f, g), f.at(h, y + .030f, g), f.at(h, y + .030f, g + .06f), f.at(-h, y + .030f, g + .06f),
               Vec3(.72f, .50f, .04f));
    }
}
void escalatorSteps(NyPart& q, const Escalator& e) {
    const float rise = e.high / (float)e.steps, h = .5f * e.wide - .01f;
    Mesh &m = q.of(K::Metal), &p = q.of(K::Plaster);
    for (int i = 0; i < e.steps; ++i) {
        const float y = rise * (float)i + .012f, z = e.tread * (float)i, z1 = z + e.tread;
        facing(m, kUp, Vec3(-h, y, z), Vec3(h, y, z), Vec3(h, y, z1), Vec3(-h, y, z1), kSteelDark * 1.3f);
        facing(m, Vec3(0, 0, -1), Vec3(-h, y - rise, z), Vec3(h, y - rise, z), Vec3(h, y, z), Vec3(-h, y, z), kSteel * .55f);
        for (int k = 0; k < 9; ++k) {                              // ribs along the tread
            const float x = lerpf(-h + .06f, h - .06f, (float)k / 8.0f);
            facing(m, kUp, Vec3(x - .012f, y + .006f, z + .03f), Vec3(x + .012f, y + .006f, z + .03f), Vec3(x + .012f, y + .006f, z1),
                   Vec3(x - .012f, y + .006f, z1), kSteel * .8f);
        }
        facing(p, kUp, Vec3(-h, y + .008f, z), Vec3(h, y + .008f, z), Vec3(h, y + .008f, z + .025f), Vec3(-h, y + .008f, z + .025f),
               Vec3(.72f, .50f, .04f));
    }
}
void steps(VenueHouse& w, const Face& f, float wide, float high, float tread, const Vec3& col, const Vec3& riser, int rails, nya::Rail kind) {
    const int n = std::max(1, (int)std::ceil(high / .182f));
    const Vec3 c = inPlan(w.s.plan, f.at(0, 0, .5f * tread * (float)n));
    flight(w.h, w.h.form(c.x, c.z).of(K::Stone), f, wide, high, n, tread, 0, col, riser);
    for (int s = 0; s < 2; ++s)
        if (rails >> s & 1) {
            const float x = (s ? -1.0f : 1.0f) * (.5f * wide - .05f), run = tread * (float)n;
            railing(w.h, f.at(x, .12f, .05f), f.at(x, high, run), .95f, kind);
        }
}
void post(VenueHouse& w, float u, float y0, float y1, float v, float r, Post kind, const Vec3& col) {
    const Vec3 o = w.h.at(u, y0, v);
    NyPart& q = w.h.form(u, v);
    const float h = y1 - y0;
    const Face f = w.stand(u, y0, v, kToFront);
    if (kind == Post::Iron) {
        lathe(q.of(K::Metal), o,
              { { 1.9f * r, 0 },
                { 1.9f * r, .12f },
                { 1.25f * r, .22f },
                { r, .30f },
                { .86f * r, h - .5f },
                { 1.2f * r, h - .42f },
                { 1.0f * r, h - .36f },
                { 1.9f * r, h - .10f },
                { 1.9f * r, h } },
              col, 12);
    } else if (kind == Post::Steel) {                              // an H section
        Mesh& m = q.of(K::Metal);
        for (float d : { -r, r - .03f }) crate(m, f, -r, r, 0, h, d, d + .03f, col, kNoTop | kNoFoot);
        crate(m, f, -.015f, .015f, 0, h, -r + .03f, r - .03f, col * .8f, kNoTop | kNoFoot | kNoFront);
        crate(m, f, -1.5f * r, 1.5f * r, 0, .03f, -1.5f * r, 1.5f * r, col * .9f, kNoFoot);
    } else if (kind == Post::Concrete) {
        lathe(q.of(K::Pavement), o, { { r, 0 }, { r, h - .75f }, { 2.6f * r, h } }, col, 14);
        lathe(q.of(K::Plaster), o, { { r + .006f, 0 }, { r + .006f, 1.2f } }, col * .55f, 14);
    } else {
        crate(q.of(K::Wood), f, -r, r, 0, h, -r, r, col, kNoTop | kNoFoot);
        for (float s : { -1.0f, 1.0f }) beam(q.of(K::Wood), f.at(s * r * .8f, h - .75f, 0), f.at(s * .75f, h - .05f, 0), .06f, col * .9f);
    }
    w.s.solid(u - r, u + r, y0, y1, v - r, v + r, kind == Post::Timber ? Surface::Wood : kind == Post::Concrete ? Surface::Stone : Surface::Metal);
}
void joist(VenueHouse& w, float u0, float v0, float u1, float v1, float y, float deep, const Vec3& col) {
    const Vec3 a = w.h.at(u0, y, v0), b = w.h.at(u1, y, v1);
    Mesh& m = w.h.form(.5f * (u0 + u1), .5f * (v0 + v1)).of(K::Metal);
    beam(m, a - kUp * .05f, b - kUp * .05f, .045f, col);
    beam(m, a - kUp * deep, b - kUp * deep, .04f, col);
    const int n = std::max(2, (int)std::lround(length(b - a) / (1.7f * deep)));
    for (int i = 0; i < n; ++i) {
        const Vec3 p = lerp(a, b, (float)i / (float)n), r = lerp(a, b, ((float)i + .5f) / (float)n), t = lerp(a, b, (float)(i + 1) / (float)n);
        beam(m, p - kUp * .06f, r - kUp * deep, .018f, col * .9f);
        beam(m, r - kUp * deep, t - kUp * .06f, .018f, col * .9f);
    }
}
void beamAlong(VenueHouse& w, float u0, float v0, float u1, float v1, float y, float wide, float deep, K skin, const Vec3& col) {
    const bool alongU = std::fabs(u1 - u0) > std::fabs(v1 - v0);
    const Face f = w.stand(.5f * (u0 + u1), 0, .5f * (v0 + v1), alongU ? kToFront : kToRight);
    const float h = .5f * (alongU ? std::fabs(u1 - u0) : std::fabs(v1 - v0));
    crate(w.h.form(.5f * (u0 + u1), .5f * (v0 + v1)).of(skin), f, -h, h, y - deep, y, -.5f * wide, .5f * wide, col, kNoTop | kNoEnds);
}
void duct(VenueHouse& w, const Vec3& a, const Vec3& b, float r, const Vec3& col) {
    const Vec3 c = (a + b) * .5f, d = normalize(b - a), pc = inPlan(w.s.plan, c);
    Mesh& m = w.h.form(pc.x, pc.z).of(K::Metal);
    rod(m, a, b, r, r, col, 14);
    const int n = std::max(1, (int)(length(b - a) / 1.6f));
    for (int i = 1; i < n; ++i)
        rod(m, lerp(a, b, (float)i / (float)n) - d * .025f, lerp(a, b, (float)i / (float)n) + d * .025f, r + .02f, r + .02f, col * 1.12f, 14);
    const Vec3 s = cross(kUp, d);
    for (int i = 0; i < n; ++i) {                                  // mouths along its lower flank
        const Vec3 o = lerp(a, b, ((float)i + .5f) / (float)n), e = normalize(s * (i & 1 ? 1.0f : -1.0f) - kUp * .8f), t = cross(d, e);
        block(m, o + e * (r + .01f), d * .28f, t * .07f, e * .03f, kSteelDark);
    }
}
void parapetWall(VenueHouse& w, float u0, float u1, float v0, float v1, float y, float high, K skin, const Vec3& col) {
    const float t = .25f;
    const Box3 side[4] = { { u0, u1, y, y + high, v0, v0 + t },
                           { u1 - t, u1, y, y + high, v0 + t, v1 - t },
                           { u0, u1, y, y + high, v1 - t, v1 },
                           { u0, u0 + t, y, y + high, v0 + t, v1 - t } };
    const Vec3 cap = kLime * .9f;
    for (const Box3& b : side) {
        w.s.box(w.s.of(skin), b.u0, b.u1, b.y0, b.y1, b.v0, b.v1, col, &cap);
        w.s.solid(b.u0, b.u1, b.y0, b.y1, b.v0, b.v1);
    }
}
void guard(VenueHouse& w, const Box3& h, float y, nya::Rail kind, int open) {
    const float e = .06f;
    const Vec3 c[4] = { w.h.at(h.u0 - e, y, h.v0 - e), w.h.at(h.u1 + e, y, h.v0 - e), w.h.at(h.u1 + e, y, h.v1 + e), w.h.at(h.u0 - e, y, h.v1 + e) };
    for (int i = 0; i < 4; ++i) if (i != open) railing(w.h, c[i], c[(i + 1) & 3], 1.05f, kind);
    // The edge of the slab, as it shows in the hole.
    Mesh& m = w.h.form(.5f * (h.u0 + h.u1), .5f * (h.v0 + h.v1)).of(K::Plaster);
    for (int i = 0; i < 4; ++i) { const Face f = inner(w.s.plan, h, i); panel(m, f, 0, f.len, h.y0, h.y1, 0, kWhitewash * .9f); }
}

// ------------------------------------------------------------------ fronts ---
void awning(VenueHouse& w, const Face& f, float x0, float x1, float y, float out, float drop, const Vec3& a, const Vec3& b, int n) {
    NyPart& q = w.s.fine.at(f.at(.5f * (x0 + x1), 0, 0));
    Mesh& m = q.of(K::Plaster);
    const Vec3 up = kUp * out + f.n * drop;
    for (int i = 0; i < n; ++i) {
        const float p = lerpf(x0, x1, (float)i / (float)n), r = lerpf(x0, x1, (float)(i + 1) / (float)n), c = .5f * (p + r);
        const Vec3 col = i & 1 ? b : a;
        for (float s : { 1.0f, -1.0f }) {
            facing(m, up * s, f.at(p, y, .02f), f.at(r, y, .02f), f.at(r, y - drop, out), f.at(p, y - drop, out), s > 0 ? col : col * .6f);
            facing(m, f.n * s, f.at(p, y - drop, out), f.at(r, y - drop, out), f.at(r, y - drop - .16f, out), f.at(p, y - drop - .16f, out),
                   s > 0 ? col : col * .6f);
            tri(m, f.n * s, f.at(p, y - drop - .16f, out), f.at(r, y - drop - .16f, out), f.at(c, y - drop - .26f, out), s > 0 ? col : col * .6f);
        }
    }
    for (float x : { x0 + .03f, x1 - .03f }) {
        beam(q.of(K::Ironwork), f.at(x, y - drop, .02f), f.at(x, y - drop - .02f, out), .012f, kIron);
        for (float s : { 1.0f, -1.0f }) tri(m, f.r * s, f.at(x, y, .02f), f.at(x, y - drop, .02f), f.at(x, y - drop, out), a * .8f);
    }
}
void neon(NyPart& q, const Face& f, float cx, float y, float size, const char* t, float d, const Vec3& col, float weight) {
    letters(q.glow, f, cx, y, size, t, d, col, weight);
}
void neonBox(NyPart& q, const Face& f, float x0, float x1, float y0, float y1, float d, const Vec3& col, float r) {
    const Vec3 c[4] = { f.at(x0, y0, d), f.at(x1, y0, d), f.at(x1, y1, d), f.at(x0, y1, d) };
    for (int i = 0; i < 4; ++i) rod(q.glow, c[i], c[(i + 1) & 3], r, r, col, 6);
}
void blade(VenueHouse& w, const Face& f, float x, float y0, float y1, float out, const char* t, const Vec3& body, const Vec3& ink) {
    NyPart& q = w.s.fine.at(f.at(x, 0, 0));
    Mesh& m = q.of(K::Metal);
    const float a = .35f, wide = out - a;
    crate(m, f, x - .13f, x + .13f, y0, y1, a, out, body, 0);
    for (float y : { y0 + .4f, y1 - .4f }) beam(m, f.at(x, y, 0), f.at(x, y, a), .035f, kIron);
    const int n = (int)std::strlen(t);
    const float step = (y1 - y0 - .3f) / (float)std::max(1, n), size = std::min(step * .78f, wide * .95f);
    for (float s : { -1.0f, 1.0f }) {
        const Face g{ f.at(x + s * .13f, 0, s < 0 ? a : out), s < 0 ? f.n : f.n * -1.0f, f.r * s, wide };
        for (int i = 0; i < n; ++i)
            neon(q, g, .5f * wide, y1 - .15f - step * (float)(i + 1) + .5f * (step - size), size, std::string(1, t[i]).c_str(), .05f, ink, .15f);
        neonBox(q, g, .05f, wide - .05f, y0 + .05f, y1 - .05f, .03f, ink * .8f);
    }
}
void bulbs(Mesh& glow, const Vec3& a, const Vec3& b, int n, float r, const Vec3& col) {
    for (int i = 0; i < n; ++i) ball(glow, lerp(a, b, ((float)i + .5f) / (float)n), Vec3(r, r, r), col, 3, 5);
}
void stringLights(VenueHouse& w, const Vec3& a, const Vec3& b, float sag, int n, const Vec3& col) {
    NyPart& q = w.h.things.at((a + b) * .5f);
    auto at = [&](float t) { return lerp(a, b, t) - kUp * (4 * sag * t * (1 - t)); };
    for (int i = 0; i < n; ++i) {
        const Vec3 p = at((float)i / (float)n), r = at((float)(i + 1) / (float)n);
        beam(q.of(K::Moulded), p, r, .007f, kBlack);
        if (i) {
            rod(q.of(K::Enamel), p - kUp * .06f, p, .016f, .016f, kBlack, 5);
            ball(q.glow, p - kUp * .10f, Vec3(.035f, .045f, .035f), col, 3, 6);
        }
    }
}

// --------------------------------------------------------------- furniture ---
void bottleAt(Mesh& m, const Vec3& o, float h, const Vec3& c) {
    lathe(m, o, { { .13f * h, 0 }, { .13f * h, .60f * h }, { .045f * h, .78f * h }, { .045f * h, h }, { 0, h } }, c, 6);
}
void glassAt(Mesh& m, const Vec3& o, float h, const Vec3& drink) {
    lathe(m, o, { { .24f * h, 0 }, { .30f * h, h }, { .27f * h, h }, { .26f * h, .82f * h }, { 0, .82f * h } }, drink, 7);
}
void plateAt(Mesh& m, const Vec3& o, float r, const Vec3& food) {
    lathe(m, o, { { .55f * r, 0 }, { r, .018f }, { .6f * r, .010f }, { 0, .010f } }, kTileWhite, 9);
    ball(m, o + kUp * .02f, Vec3(.5f * r, .03f, .42f * r), food, 3, 7);
}
void mugAt(Mesh& m, const Vec3& o, const Vec3& c) {
    lathe(m, o, { { .034f, 0 }, { .04f, .09f }, { .034f, .09f }, { .033f, .075f }, { 0, .075f } }, c, 7);
}
void stoolAt(VenueHouse& w, const Face& f, float x, float d, const Vec3& seat) {
    chair(w.h.things.at(f.at(x, 0, d)), { f.at(x, 0, d), f.r, f.n, 0 }, Seat::Stool, seat);
    w.person(f, x, d, Act::Sit, "at the bar", true);
}
void dinnerTable(VenueHouse& w, const Face& f, const TableLook& l) {
    NyPart& q = w.thing(f);
    Mesh &m = q.of(K::Wood), &c = q.of(K::Plaster), &g = q.of(K::Metal);
    crate(m, f, -l.hx, l.hx, .71f, .75f, -l.hz, l.hz, l.top, 0);
    for (float x : { -l.hx + .07f, l.hx - .07f })
        for (float d : { -l.hz + .07f, l.hz - .07f }) beam(m, f.at(x, 0, d), f.at(x, .71f, d), .028f, l.top * .8f);
    solidOn(w.s, f, -.92f * l.hx, .92f * l.hx, 0, .75f, -.85f * l.hz, .85f * l.hz);
    static const Vec3 food[5] = { { .46f, .24f, .08f }, { .60f, .42f, .12f }, { .20f, .34f, .08f }, { .58f, .16f, .06f }, { .66f, .60f, .48f } };
    for (int k = 0; k < 2; ++k)
        for (int i = 0; i < l.perSide; ++i) {
            const float s = k ? 1.0f : -1.0f, x = l.hx * (2 * ((float)i + .5f) / (float)l.perSide - 1), d = s * (l.hz + .27f);
            const Face h{ f.at(x, 0, d), f.r * -s, f.n * -s, 0 };
            chair(q, h, l.seat, l.chair);
            w.person(h, 0, 0, Act::Sit, l.who);
            if (!l.laid) continue;
            plateAt(c, f.at(x, .752f, s * (l.hz - .17f)), .12f, food[(int)(w.s.rnd() * 4.99f)]);
            glassAt(g, f.at(x + .17f, .752f, s * (l.hz - .26f)), .12f, w.s.rnd() < .5f ? Vec3(.40f, .20f, .05f) : Vec3(.35f, .42f, .44f));
        }
    if (l.laid)
        for (int i = 0; i < 2; ++i)
            rod(i ? c : g, f.at(-.05f + .10f * (float)i, .752f, 0), f.at(-.05f + .10f * (float)i, .86f + .04f * (float)i, 0), .024f, .018f,
                i ? kRed : kChrome, 6);
}
void barCounter(VenueHouse& w, const Face& f, float x0, float x1, const BarLook& l, const char* keeper) {
    const float len = x1 - x0;
    buffet(w, f, x0, x1, l.high, l.deep, K::Wood, l.body, l.top, std::max(2, (int)(len / .7f)));
    NyPart& q = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0));
    Mesh &m = q.of(K::Metal), &c = q.of(K::Plaster);
    rod(m, f.at(x0, .20f, .16f), f.at(x1, .20f, .16f), .02f, .02f, kBrass, 7);
    for (int i = 0; i <= (int)(len / 1.2f); ++i)
        beam(m, f.at(std::min(x1 - .02f, x0 + .02f + 1.2f * (float)i), .20f, .02f),
             f.at(std::min(x1 - .02f, x0 + .02f + 1.2f * (float)i), .20f, .16f), .012f, kBrass);
    for (int i = 0; i < l.stools; ++i) {
        const float x = lerpf(x0, x1, ((float)i + .5f) / (float)l.stools);
        stoolAt(w, f, x, .42f, l.seat);
        if (w.s.rnd() < .6f) glassAt(m, f.at(x + .12f, l.high, -.14f), .13f, w.s.rnd() < .5f ? Vec3(.55f, .30f, .04f) : Vec3(.30f, .05f, .05f));
        if (w.s.rnd() < .5f)
            lathe(c, f.at(x - .12f, l.high, -.12f), { { .05f, 0 }, { .07f, .03f }, { .05f, .012f }, { 0, .012f } }, Vec3(.60f, .44f, .20f), 7);
    }
    if (l.taps) {                                                  // a brass tower with its handles
        const Vec3 o = f.at(.5f * (x0 + x1), l.high, -.30f);
        const float half = .11f * (float)l.taps;
        for (float e : { -.6f * half, .6f * half }) rod(m, o + f.r * e, o + f.r * e + kUp * .30f, .025f, .025f, kBrass, 8);
        rod(m, o - f.r * half + kUp * .33f, o + f.r * half + kUp * .33f, .045f, .045f, kBrass, 9);
        static const Vec3 grip[4] = { { .52f, .05f, .03f }, { .05f, .16f, .40f }, { .06f, .28f, .10f }, { .60f, .42f, .08f } };
        for (int i = 0; i < l.taps; ++i) {
            const Vec3 t = o + f.r * (half * (2 * ((float)i + .5f) / (float)l.taps - 1)) + kUp * .33f;
            rod(m, t, t - f.n * .13f - kUp * .05f, .012f, .010f, kChrome, 6);
            rod(c, t + kUp * .04f, t + kUp * .24f, .014f, .026f, grip[i % 4], 7);
        }
    }
    if (l.back) {                                                  // bottles on lit shelves, a cupboard under them
        const float d = -l.deep - 1.38f;
        const Face b = shifted(f, 0, d);
        buffet(w, shifted(b, 0, .42f), x0, x1, .92f, .40f, K::Wood, l.body * .9f, l.top, std::max(2, (int)(len / .9f)));
        stock(w.h, b, x0 + .1f, x1 - .1f, 1.02f, 3, .40f * l.shelves, .30f, Goods::Bottles, l.body * 1.2f);
        for (int i = 0; i < 3; ++i)
            panel(q.glow, b, x0 + .16f, x1 - .16f, 1.06f + .4f * l.shelves * (float)i, 1.09f + .4f * l.shelves * (float)i, .03f, kWarm * .8f);
    }
    for (float t : { .25f, .75f }) w.person(f, lerpf(x0, x1, t), -l.deep - .45f, Act::Work, keeper);
}
void bankette(VenueHouse& w, const Face& f, float x0, float x1, const Vec3& cloth, float high) {
    Mesh& c = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0)).of(K::Plaster);
    const int n = std::max(1, (int)std::lround((x1 - x0) / .62f));
    bar(c, f, x0, x1, 0, .16f, .08f, .44f, kBlack * 1.4f, kNoFoot);
    bar(c, f, x0, x1, .16f, .38f, .03f, .52f, cloth * .8f, 0);
    for (int i = 0; i < n; ++i) {                                  // cushions, and a back buttoned in pleats
        const float a = lerpf(x0, x1, (float)i / (float)n), b = lerpf(x0, x1, (float)(i + 1) / (float)n);
        bar(c, f, a + .008f, b - .008f, .38f, .48f, .12f, .54f, cloth * 1.15f, kNoFoot);
        for (int k = 0; k < 3; ++k)
            bar(c, f, lerpf(a, b, (float)k / 3.0f) + .006f, lerpf(a, b, (float)(k + 1) / 3.0f) - .006f, .48f, high, .03f, .14f,
                cloth * (k & 1 ? 1.08f : .98f), kNoFoot);
    }
    solidOn(w.s, f, x0, x1, 0, .45f, 0, .50f);
}
void crates(VenueHouse& w, const Face& f, float x, float d, int wide, int high, const Vec3& col, uint32_t seed) {
    Dice g(seed);
    Mesh& m = w.h.things.at(f.at(x, 0, d)).of(K::Wood);
    const float a = .52f, h = .32f, z = .38f;
    for (int i = 0; i < wide; ++i) {
        const int up = std::max(1, high - g.n(2));
        for (int k = 0; k < up; ++k) {
            const float x0 = x + a * (float)i + g.in(0, .03f), y0 = h * (float)k, dd = d + g.in(-.02f, .02f);
            const Vec3 c = col * g.in(.8f, 1.15f);
            for (int s = 0; s < 3; ++s)
                crate(m, f, x0, x0 + a - .04f, y0 + .02f + .10f * (float)s, y0 + .10f + .10f * (float)s, dd, dd + .02f, c, kNoFoot);
            for (float e : { x0, x0 + a - .06f }) crate(m, f, e, e + .02f, y0 + .02f, y0 + .30f, dd - z, dd, c * .9f, kNoFoot);
            crate(m, f, x0 + .02f, x0 + a - .06f, y0 + .22f, y0 + .28f, dd - z + .01f, dd - .01f, c * .55f, 0);
        }
        solidOn(w.s, f, x + a * (float)i, x + a * (float)(i + 1), 0, h * (float)up, d - z, d + .02f);
    }
}
void barrel(NyPart& q, const Vec3& o, float r, float h, const Vec3& wood, const Vec3& hoop) {
    lathe(q.of(K::Wood), o,
          { { .82f * r, 0 },
            { .95f * r, .22f * h },
            { r, .5f * h },
            { .95f * r, .78f * h },
            { .82f * r, h },
            { .76f * r, h },
            { .76f * r, .96f * h },
            { 0, .96f * h } },
          wood, 14);
    for (float t : { .06f, .24f, .76f, .94f }) {
        const float rr = r * (.82f + .18f * std::sin(PI * clampf(t, .0f, 1.0f))) + .012f;
        lathe(q.of(K::Metal), o, { { rr, (t - .025f) * h }, { rr, (t + .025f) * h } }, hoop, 14);
    }
}
void shrub(VenueHouse& w, const Vec3& o, float h, float r, const Vec3& pot, const Vec3& leaf) {
    NyPart& q = w.h.things.at(o);
    lathe(q.of(K::Stone), o,
          { { .62f * r, 0 }, { .85f * r, .30f * h }, { .92f * r, .30f * h }, { .92f * r, .34f * h }, { .8f * r, .34f * h }, { 0, .32f * h } }, pot,
          11);
    Dice g((uint32_t)(std::fabs(o.x) * 91 + std::fabs(o.z) * 37) + 5);
    for (int i = 0; i < 16; ++i) {                                 // leaves out of the middle, each folded once
        const float a = 2.39996f * (float)i + g.in(-.3f, .3f), l = g.in(.6f, 1.0f), up = g.in(.45f, 1.0f);
        const Vec3 d(std::sin(a), 0, std::cos(a)), s = cross(kUp, d) * (.16f * r), p0 = o + kUp * (.33f * h),
                                                   p1 = p0 + d * (.6f * r * l) + kUp * (.5f * h * up),
                                                   p2 = p0 + d * (1.25f * r * l) + kUp * (.36f * h * up);
        const Vec3 c = leaf * g.in(.7f, 1.2f);
        for (float e : { 1.0f, -1.0f }) {
            facing(q.of(K::Grass), cross(p1 - p0, s) * e, p0 - s * .3f, p0 + s * .3f, p1 + s, p1 - s, c);
            tri(q.of(K::Grass), cross(p2 - p1, s) * e, p1 - s, p1 + s, p2, c);
        }
    }
    if (r > .28f) w.s.out.solid(o + kUp * (.17f * h), Vec3(.7f * r, .17f * h, .7f * r));
}
void pipeRun(VenueHouse& w, const std::vector<Vec3>& way, float r, const Vec3& col) {
    for (size_t i = 0; i + 1 < way.size(); ++i) {
        Mesh& m = w.h.things.at((way[i] + way[i + 1]) * .5f).of(K::Metal);
        rod(m, way[i], way[i + 1], r, r, col, 8);
        if (i) ball(m, way[i], Vec3(1.15f * r, 1.15f * r, 1.15f * r), col, 4, 8);
    }
}
void gauge(NyPart& q, const Face& f, float x, float y, float d, float r) {
    const Vec3 c = f.at(x, y, d);
    rod(q.of(K::Bronze), c - f.n * .05f, c, r, r, kBrass, 12);
    Mesh& p = q.of(K::Plaster);
    for (int i = 0; i < 12; ++i) {
        const float a = TWO_PI * (float)i / 12.0f, b = TWO_PI * (float)(i + 1) / 12.0f;
        tri(p, f.n, c + f.n * .006f, c + f.n * .006f + (f.r * std::cos(a) + kUp * std::sin(a)) * (.86f * r),
            c + f.n * .006f + (f.r * std::cos(b) + kUp * std::sin(b)) * (.86f * r), kPaper);
    }
    beam(p, c + f.n * .012f, c + f.n * .012f + (f.r * .5f + kUp * .8f) * (.7f * r), .05f * r, kRed);
}
void mirrorOn(VenueHouse& w, const Face& f, float x0, float x1, float y0, float y1, const Vec3& frame) {
    Mesh& m = w.h.things.at(f.at(.5f * (x0 + x1), 0, 0)).of(K::Metal);
    crate(m, f, x0, x1, y0, y1, 0, .03f, frame, 0);
    panel(m, f, x0 + .05f, x1 - .05f, y0 + .05f, y1 - .05f, .036f, Vec3(.34f, .40f, .43f));
    for (int i = 0; i < 2; ++i) {                                  // two slanting gleams say that it is glass
        const float h = y1 - y0 - .1f, a = lerpf(x0 + .05f, x1 - .05f, .25f + .35f * (float)i), e = std::min(.4f * h, .25f * (x1 - x0)),
                    t = .10f * (x1 - x0);
        facing(m, f.n, f.at(a, y0 + .05f, .042f), f.at(a + t, y0 + .05f, .042f), f.at(std::min(x1 - .05f, a + t + e), y1 - .05f, .042f),
               f.at(std::min(x1 - .06f, a + e), y1 - .05f, .042f), Vec3(.46f, .52f, .55f));
    }
}
void speaker(VenueHouse& w, const Face& f, float x, float y, float wide, float high, float deep, int cones) {
    NyPart& q = w.h.things.at(f.at(x, 0, 0));
    crate(q.of(K::SignBoard), f, x - .5f * wide, x + .5f * wide, y, y + high, 0, deep, kBlack * 1.3f, 0);
    for (int i = 0; i < cones; ++i) {
        const float r = std::min(.42f * wide, .42f * high / (float)cones), cy = y + high * ((float)i + .5f) / (float)cones;
        const Vec3 c = f.at(x, cy, deep);
        rod(q.of(K::Metal), c, c + f.n * .012f, r, r, kSteelDark, 14);
        rod(q.of(K::Moulded), c + f.n * .012f, c + f.n * .018f, .84f * r, .84f * r, kBlack * .7f, 14);
        ball(q.of(K::Metal), c + f.n * .02f, Vec3(.3f * r, .3f * r, .3f * r), kSteelDark * 1.4f, 4, 8);
    }
    if (y < .6f) solidOn(w.s, f, x - .5f * wide, x + .5f * wide, y, y + high, 0, deep);
}
void priceCard(Mesh& m, const Face& f, float x, float y, float d, float wide, const Vec3& card) {
    panel(m, f, x - .5f * wide, x + .5f * wide, y, y + .6f * wide, d, card);
    panel(m, f, x - .36f * wide, x + .36f * wide, y + .36f * wide, y + .48f * wide, d + .004f, kSlate);
    panel(m, f, x - .30f * wide, x + .16f * wide, y + .10f * wide, y + .28f * wide, d + .004f, kRed);
}
void parkedCar(VenueHouse& w, const Vec3& foot, const Vec3& ahead, int kind, const Vec3& paint, bool solid) {
    nystreet::Kit k(w.h.things.at(foot), w.s.out, nystreet::Frame::facing(foot, level(ahead)));
    nystreet::car(k, (nystreet::Car)kind, paint);
    if (solid) nystreet::carSolid(k, (nystreet::Car)kind);
}
void carInto(NyPart& q, int kind, const Vec3& paint) {
    static NyDetail none;
    nystreet::Kit k(q, none, nystreet::Frame::facing(Vec3(), Vec3(0, 0, 1)));
    nystreet::car(k, (nystreet::Car)kind, paint);
}
void tyre(NyPart& q, const Vec3& c, const Vec3& axis, float r, float wide) {
    const Vec3 a = normalize(axis) * (.5f * wide);
    rod(q.of(K::Moulded), c - a, c + a, r, r, kRubber, 14);
    for (float e : { -1.02f, 1.02f }) rod(q.of(K::Brushed), c + a * (e * .98f), c + a * e, .60f * r, .58f * r, kSteel, 10);
}

// -------------------------------------------------------------------- fish ---
void aquarium(VenueHouse& w, const Face& f, const Tank& t, uint32_t seed, const Vec3& water, bool stand) {
    NyPart& q = w.h.things.at(f.at(.5f * (t.x0 + t.x1), 0, 0));
    Mesh &m = q.of(K::Metal), &c = q.of(K::Plaster), &g = q.of(K::Grass);
    Dice r(seed);
    const float d0 = .03f, d1 = t.deep;
    panel(q.glow, f, t.x0, t.x1, t.y0, t.y1, d0, water);
    for (float s : { -1.0f, 1.0f }) {                              // the ends, seen from within and from beside
        const float x = s < 0 ? t.x0 : t.x1;
        facing(q.glow, f.r * -s, f.at(x, t.y0, d0), f.at(x, t.y0, d1), f.at(x, t.y1, d1), f.at(x, t.y1, d0), water * .8f);
        facing(q.glow, f.r * s, f.at(x + .008f * s, t.y0, d0), f.at(x + .008f * s, t.y0, d1), f.at(x + .008f * s, t.y1, d1),
               f.at(x + .008f * s, t.y1, d0), water * .6f);
        for (float d : { d0, d1 }) beam(m, f.at(x, t.y0 - .02f, d), f.at(x, t.y1 + .02f, d), .017f, kBlack * 1.5f);
    }
    facing(c, kUp, f.at(t.x0, t.y0 + .03f, d0), f.at(t.x1, t.y0 + .03f, d0), f.at(t.x1, t.y0 + .05f, d1), f.at(t.x0, t.y0 + .05f, d1),
           Vec3(.58f, .46f, .28f));
    crate(m, f, t.x0 - .02f, t.x1 + .02f, t.y0 - .05f, t.y0 + .04f, d0 - .02f, d1 + .02f, kBlack * 1.5f, 0);
    crate(m, f, t.x0 - .02f, t.x1 + .02f, t.y1, t.y1 + .09f, d0 - .02f, d1 + .02f, kBlack * 1.5f, 0);
    const float wide = t.x1 - t.x0, high = t.y1 - t.y0;
    for (int i = 0; i < (int)(wide * 5); ++i) {                    // weed in blades, swaying one way
        const Vec3 o = f.at(r.in(t.x0 + .06f, t.x1 - .06f), t.y0 + .04f, r.in(d0 + .04f, d1 - .06f));
        const float h = high * r.in(.25f, .8f), l = r.in(-.06f, .06f);
        const Vec3 col = r.chance(.75f) ? Vec3(.25f, .85f, .35f) * r.in(.5f, 1.0f) : Vec3(.80f, .25f, .30f);
        for (float e : { 1.0f, -1.0f })
            facing(g, f.n * e, o - f.r * .02f, o + f.r * .02f, o + f.r * (l + .006f) + kUp * h, o + f.r * (l - .006f) + kUp * h, col);
    }
    for (int i = 0; i < (int)(wide * 2) + 1; ++i)
        ball(c, f.at(r.in(t.x0 + .1f, t.x1 - .1f), t.y0 + .06f, r.in(d0 + .06f, d1 - .08f)),
             Vec3(r.in(.04f, .10f), r.in(.03f, .08f), r.in(.04f, .07f)), kGranite * r.in(.7f, 1.5f), 4, 7);
    if (stand && t.y0 > .3f) {
        crate(q.of(K::Varnished), f, t.x0, t.x1, .05f, t.y0 - .05f, d0, d1, kWalnut * 1.4f, kNoTop | kNoFoot);
        for (float x : { t.x0 + .25f * wide, t.x0 + .75f * wide })
            bar(q.of(K::Varnished), f, x - .23f * wide, x + .23f * wide, .12f, t.y0 - .12f, d1, d1 + .015f, kWalnut * 1.8f, 0);
    }
    solidOn(w.s, f, t.x0, t.x1, stand ? 0.0f : t.y0, t.y1 + .09f, 0, d1, Surface::Glass);
}

} } // namespace pm::nyven
