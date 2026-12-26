#include "NyLandmarksAKit.h"
#include <algorithm>
#include <unordered_map>

namespace pm { namespace nya {
using namespace nymesh;

Plan::Plan(const NyBlock& b, Side front) {
    w = b.z1 - b.z0; deep = b.x1 - b.x0;
    if (front == West) { o = Vec3(b.x0, 0, b.z1); r = Vec3(0, 0, -1); in = Vec3(1, 0, 0); }
    else               { o = Vec3(b.x1, 0, b.z0); r = Vec3(0, 0, 1);  in = Vec3(-1, 0, 0); }
}

Site::~Site() {
    if (!body.empty()) out.parts.push_back(std::move(body));
    fine.into(out);
    small.into(out);
}
float Site::rnd() {
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return (float)(rng & 0xFFFFFF) / (float)0x1000000;
}
void Site::box(SimpleMeshData& m, float u0, float u1, float y0, float y1, float v0, float v1, const Vec3& col, const Vec3* top) {
    nymesh::box(m, plan.at(0.5f * (u0 + u1), 0.5f * (y0 + y1), 0.5f * (v0 + v1)),
                plan.half(0.5f * (u1 - u0), 0.5f * (y1 - y0), 0.5f * (v1 - v0)), col, top);
}
void Site::solid(float u0, float u1, float y0, float y1, float v0, float v1, Surface s) {
    out.solid(plan.at(0.5f * (u0 + u1), 0.5f * (y0 + y1), 0.5f * (v0 + v1)),
              plan.half(0.5f * (u1 - u0), 0.5f * (y1 - y0), 0.5f * std::fabs(v1 - v0)), s);
}
void Site::lamp(const Vec3& p, float intensity, float range) {
    out.lamps.push_back({ p, Vec3(1.0f, .80f, .56f), intensity, range, 66, 26 });
}

// ------------------------------------------------------------- flat pieces ---
void sheet(SimpleMeshData& m, const Vec3& out, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col) {
    const Vec3* p[4] = { &a, &b, &c, &d };
    const Vec3* k[4];
    int n = 0;
    for (int i = 0; i < 4; ++i)
        if (lengthSq(*p[i] - *p[(i + 1) % 4]) > 1e-8f) k[n++] = p[i];
    if (n == 4) facing(m, out, a, b, c, d, col);
    else if (n == 3) tri(m, out, *k[0], *k[1], *k[2], col);
}

void panel(SimpleMeshData& m, const Face& f, float x0, float x1, float y0, float y1, float d, const Vec3& col) {
    if (x1 - x0 < 1e-3f || y1 - y0 < 1e-3f) return;
    quad(m, f.at(x1, y0, d), f.at(x0, y0, d), f.at(x0, y1, d), f.at(x1, y1, d), col);
}

void bar(SimpleMeshData& m, const Face& f, float x0, float x1, float y0, float y1, float d0, float d1, const Vec3& col, unsigned skip) {
    if (x1 - x0 < 1e-3f || y1 - y0 < 1e-3f || d1 - d0 < 1e-4f) return;
    const Vec3 up(0, 1, 0);
    if (!(skip & kNoFront)) panel(m, f, x0, x1, y0, y1, d1, col);
    if (!(skip & (kNoEnds | kNoLeft)))  facing(m, -f.r, f.at(x0, y0, d0), f.at(x0, y0, d1), f.at(x0, y1, d1), f.at(x0, y1, d0), col);
    if (!(skip & (kNoEnds | kNoRight))) facing(m, f.r, f.at(x1, y0, d0), f.at(x1, y0, d1), f.at(x1, y1, d1), f.at(x1, y1, d0), col);
    if (!(skip & kNoTop))  facing(m, up, f.at(x0, y1, d0), f.at(x1, y1, d0), f.at(x1, y1, d1), f.at(x0, y1, d1), col);
    if (!(skip & kNoFoot)) facing(m, -up, f.at(x0, y0, d0), f.at(x1, y0, d0), f.at(x1, y0, d1), f.at(x0, y0, d1), col);
}

void moulding(SimpleMeshData& m, const Face& f, float x0, float x1, float y, const std::vector<Pt>& p, const Vec3& col, int end0, int end1) {
    auto at = [&](size_t i, bool right) { return f.at(right ? x1 + (float)end1 * p[i].d : x0 - (float)end0 * p[i].d, y + p[i].y, p[i].d); };
    for (size_t i = 0; i + 1 < p.size(); ++i) {
        const Vec3 out = f.n * (p[i + 1].y - p[i].y) - Vec3(0, p[i + 1].d - p[i].d, 0);
        sheet(m, out, at(i, false), at(i, true), at(i + 1, true), at(i + 1, false), col);
        for (int e = 0; e < 2; ++e) {
            if ((e ? end1 : end0) != 0 || p[i + 1].y - p[i].y < 1e-4f) continue;
            const float x = e ? x1 : x0;
            sheet(m, e ? f.r : -f.r, f.at(x, y + p[i].y, 0), at(i, e != 0), at(i + 1, e != 0), f.at(x, y + p[i + 1].y, 0), col);
        }
    }
}

void band(SimpleMeshData& m, const Plan& p, float u0, float u1, float v0, float v1, float y, const std::vector<Pt>& s, const Vec3& col) {
    for (int i = 0; i < 4; ++i) { const Face f = p.wall(i, u0, u1, v0, v1); moulding(m, f, 0, f.len, y, s, col, 1, 1); }
}

std::vector<Pt> cornice(float h, float o) {
    return { { 0, 0 }, { .10f * o, .02f * h }, { .16f * o, .18f * h }, { .34f * o, .30f * h }, { .38f * o, .42f * h }, { .84f * o, .44f * h },
             { .84f * o, .66f * h }, { .90f * o, .70f * h }, { .97f * o, .84f * h }, { o, .92f * h }, { o, h }, { 0, h + .12f * o } };
}

void dentils(SimpleMeshData& m, const Face& f, float x0, float x1, float y, float high, float wide, float gap, float d0, float d1, const Vec3& col) {
    const int n = std::max(1, (int)((x1 - x0 + gap) / (wide + gap)));
    const float step = (x1 - x0) / (float)n;
    for (int i = 0; i < n; ++i) {
        const float c = x0 + ((float)i + 0.5f) * step;
        bar(m, f, c - 0.5f * wide, c + 0.5f * wide, y, y + high, d0, d1, col, kNoTop);
    }
}

// ------------------------------------------------------------------ arches ---
Vec3 archPoint(const Face& f, const Arch& a, float t, float grow, float d) {
    return f.at(a.cx - std::cos(PI * t) * (a.half + grow), a.spring + std::sin(PI * t) * (a.rise + grow), d);
}

void archWall(SimpleMeshData& m, const Face& f, float x0, float x1, float y1, const Arch& a, float d, float deep, const Vec3& col, int seg) {
    panel(m, f, x0, a.cx - a.half, a.foot, y1, d, col);
    panel(m, f, a.cx + a.half, x1, a.foot, y1, d, col);
    for (int i = 0; i < seg; ++i) {
        const Vec3 p = archPoint(f, a, (float)i / seg, 0, d), q = archPoint(f, a, (float)(i + 1) / seg, 0, d);
        sheet(m, f.n, p, q, Vec3(q.x, y1, q.z), Vec3(p.x, y1, p.z), col);
        const Vec3 in = f.n * -deep, mid = f.at(a.cx, a.spring, d);
        facing(m, mid - (p + q) * 0.5f, p, q, q + in, p + in, col * 0.94f);
    }
    if (a.spring > a.foot)
        for (float s : { -1.0f, 1.0f }) {
            const float x = a.cx + s * a.half;
            facing(m, f.r * -s, f.at(x, a.foot, d), f.at(x, a.foot, d - deep), f.at(x, a.spring, d - deep), f.at(x, a.spring, d), col * 0.94f);
        }
    if (a.foot > 0.05f)
        facing(m, Vec3(0, 1, 0), f.at(a.cx - a.half, a.foot, d), f.at(a.cx + a.half, a.foot, d), f.at(a.cx + a.half, a.foot, d - deep), f.at(a.cx - a.half, a.foot, d - deep), col);
}

void archSheet(SimpleMeshData& m, const Face& f, const Arch& a, float d, const Vec3& col, int seg) {
    panel(m, f, a.cx - a.half, a.cx + a.half, a.foot, a.spring, d, col);
    for (int i = 0; i < seg; ++i)
        tri(m, f.n, f.at(a.cx, a.spring, d), archPoint(f, a, (float)i / seg, 0, d), archPoint(f, a, (float)(i + 1) / seg, 0, d), col);
}

void archRing(SimpleMeshData& m, const Face& f, const Arch& a, float wide, float d0, float d1, const Vec3& col, int seg) {
    const Vec3 mid = f.at(a.cx, a.spring, d0);
    for (int i = 0; i < seg; ++i) {
        const float s = (float)i / seg, e = (float)(i + 1) / seg;
        facing(m, f.n, archPoint(f, a, s, 0, d1), archPoint(f, a, e, 0, d1), archPoint(f, a, e, wide, d1), archPoint(f, a, s, wide, d1), col);
        const Vec3 p = archPoint(f, a, s, wide, d1), q = archPoint(f, a, e, wide, d1);
        facing(m, (p + q) * 0.5f - mid, p, q, archPoint(f, a, e, wide, d0), archPoint(f, a, s, wide, d0), col);
        const Vec3 u = archPoint(f, a, s, 0, d1), v = archPoint(f, a, e, 0, d1);
        facing(m, mid - (u + v) * 0.5f, u, v, archPoint(f, a, e, 0, d0), archPoint(f, a, s, 0, d0), col);
    }
}

void archBars(SimpleMeshData& m, const Face& f, const Arch& a, int across, float rows, float w, float d0, float d1, const Vec3& col) {
    for (int i = 1; i < across; ++i) {
        const float x = -a.half + 2.0f * a.half * (float)i / (float)across;
        const float top = a.spring + a.rise * std::sqrt(std::max(0.0f, 1.0f - x * x / (a.half * a.half)));
        bar(m, f, a.cx + x - w, a.cx + x + w, a.foot, top, d0, d1, col, kNoTop | kNoFoot);
    }
    for (float y = a.foot + rows; y < a.spring + a.rise - 0.4f * rows; y += rows) {
        const float k = std::max(0.0f, (y - a.spring) / a.rise), x = a.half * std::sqrt(std::max(0.0f, 1.0f - k * k));
        bar(m, f, a.cx - x, a.cx + x, y - w, y + w, d0, d1 - 0.02f, col, kNoEnds);
    }
}

// ------------------------------------------------------------ window walls ---
int windowWall(Site& s, const Face& f, float x0, float x1, float y0, float y1, int floors, const Grid& g, int end0, int end1) {
    const int n = std::max(1, (int)std::lround((x1 - x0 - g.pier) / g.bay));
    const float step = (x1 - x0 - g.pier) / (float)n, clear = step - g.pier, pane = clear / (float)g.panes;
    const float fh = (y1 - y0) / (float)floors, back = -g.glassIn;
    SimpleMeshData &piers = s.of(g.pierSkin), &spans = s.of(g.spanSkin), &metal = s.of(NySkin::Metal);
    const unsigned level = kNoTop | kNoFoot;
    for (int i = 0; i <= n; ++i) {
        const float x = x0 + (float)i * step;
        const bool first = i == 0, last = i == n;
        // Round an outside corner two end piers meet edge to edge.
        bar(piers, f, x - (first && end0 > 0 ? g.pierOut : 0.0f), x + g.pier + (last && end1 > 0 ? g.pierOut : 0.0f), y0, y1, back, g.pierOut, g.pierCol,
            level | (first && end0 ? (unsigned)kNoLeft : 0u) | (last && end1 ? (unsigned)kNoRight : 0u));
        if (last) break;
        const float a = x + g.pier, b = a + clear;
        for (int k = 0; k <= floors; ++k) {
            const float lo = k == 0 ? y0 : y0 + (float)k * fh - g.head, hi = k == floors ? y1 : y0 + (float)k * fh + g.sill;
            bar(spans, f, a, b, lo, hi, back, g.spanOut, g.spanCol, kNoEnds | (k == 0 ? (unsigned)kNoFoot : 0u) | (k == floors ? (unsigned)kNoTop : 0u));
            if (k == floors) break;
            const float w0 = hi, w1 = y0 + (float)(k + 1) * fh - g.head;
            const bool on = s.rnd() < g.lit;
            const Vec3 room = (s.rnd() < 0.3f ? kRoomCool : kRoom) * (0.6f + 0.8f * s.rnd());
            for (int p = 0; p < g.panes; ++p)
                panel(on ? s.body.glow : metal, f, a + (float)p * pane, a + (float)(p + 1) * pane, w0, w1, back, on ? room : kGlassTint * (0.85f + 0.4f * s.rnd()));
            if (k >= g.sash) continue;
            SimpleMeshData& near_ = s.fine.at(f.at(a, 0, 0)).of(NySkin::Metal);
            const float bd = back + 0.05f, y = w0 + 0.55f * (w1 - w0);
            for (int p = 0; p < g.panes; ++p) {
                const float l = a + (float)p * pane, e = l + pane, c = 0.07f;
                panel(near_, f, l, l + c, w0, w1, bd, kIron);
                panel(near_, f, e - c, e, w0, w1, bd, kIron);
                panel(near_, f, l + c, e - c, y - 0.04f, y + 0.04f, bd, kIron);
                panel(near_, f, l + c, e - c, w1 - c, w1, bd, kIron);
            }
            if (g.sills) bar(s.fine.at(f.at(a, 0, 0)).of(g.pierSkin), f, a - 0.08f, b + 0.08f, w0 - 0.16f, w0 + 0.02f, back, std::max(g.spanOut, g.pierOut) + 0.10f, g.pierCol * 1.06f);
            for (int q = 0; q < g.ribs && k > 0; ++q) {
                const float c = a + clear * ((float)q + 0.5f) / (float)g.ribs, r = 0.16f * clear / (float)g.ribs, t = q == g.ribs / 2 ? 0.0f : 0.16f;
                bar(s.fine.at(f.at(a, 0, 0)).of(g.spanSkin), f, c - r, c + r, lo + 0.10f, hi - 0.12f - t, g.spanOut, g.spanOut + 0.09f, g.spanCol * 1.7f, kNoFoot);
            }
        }
        for (int p = 1; p < g.panes; ++p)
            bar(metal, f, a + (float)p * pane - 0.5f * g.mullion, a + (float)p * pane + 0.5f * g.mullion, y0, y1, back, g.mullionOut, g.mullionCol, level);
    }
    return n;
}

void windowBox(Site& s, float u0, float u1, float v0, float v1, float y0, float y1, int floors, const Grid& g) {
    for (int i = 0; i < 4; ++i) { const Face f = s.plan.wall(i, u0, u1, v0, v1); windowWall(s, f, 0, f.len, y0, y1, floors, g); }
}

void roof(Site& s, float u0, float u1, float v0, float v1, float y, float parapet, const Vec3& col, NySkin skin) {
    const Vec3 up(0, 1, 0);
    facing(s.of(NySkin::Stone), up, s.plan.at(u0, y, v0), s.plan.at(u1, y, v0), s.plan.at(u1, y, v1), s.plan.at(u0, y, v1), kRoof);
    if (parapet <= 0.0f) return;
    SimpleMeshData& m = s.of(skin);
    const float t = 0.4f;
    s.box(m, u0, u1, y, y + parapet, v0, v0 + t, col);
    s.box(m, u0, u1, y, y + parapet, v1 - t, v1, col);
    s.box(m, u0, u0 + t, y, y + parapet, v0 + t, v1 - t, col);
    s.box(m, u1 - t, u1, y, y + parapet, v0 + t, v1 - t, col);
}

void roofPlant(Site& s, float u0, float u1, float v0, float v1, float y, int units, bool tank) {
    const Vec3 grey(.33f, .34f, .35f), dark(.10f, .10f, .11f);
    auto spot = [&](float a, float b) { return a + (b - a) * (0.12f + 0.76f * s.rnd()); };
    const float um = 0.5f * (u0 + u1), vm = 0.5f * (v0 + v1);
    NyPart& part = s.fine.at(s.plan.at(um, 0, vm));
    SimpleMeshData &metal = part.of(NySkin::Metal), &brick = part.of(NySkin::Brick);
    // The stair and lift head.
    s.box(brick, um - 2.2f, um + 2.2f, y, y + 3.2f, vm - 1.7f, vm + 1.7f, Vec3(.42f, .17f, .12f), &kRoof);
    bar(metal, s.plan.front(um - 2.2f, um + 2.2f, vm - 1.7f), 0.6f, 1.6f, y, y + 2.1f, 0, 0.05f, dark);
    for (int i = 0; i < units; ++i) {
        const float u = spot(u0, u1), v = spot(v0, v1);
        if (std::fabs(u - um) < 4.2f && std::fabs(v - vm) < 3.6f) continue;
        s.box(metal, u - 1.3f, u + 1.3f, y + 0.25f, y + 1.7f, v - 0.9f, v + 0.9f, grey);
        for (float a : { -1.0f, 1.0f }) s.box(metal, u + a - 0.1f, u + a + 0.1f, y, y + 0.25f, v - 0.8f, v + 0.8f, dark);
        for (float a : { -0.6f, 0.6f }) lathe(metal, s.plan.at(u + a, y + 1.7f, v), { { 0.48f, 0 }, { 0.48f, 0.2f }, { 0.40f, 0.2f }, { 0, 0.12f } }, dark, 12);
        for (int k = 0; k < 6; ++k) s.box(metal, u - 1.2f, u + 1.2f, y + 0.4f + 0.2f * (float)k, y + 0.48f + 0.2f * (float)k, v - 0.94f, v - 0.9f, dark);
    }
    if (tank) {
        const float u = u0 + 0.24f * (u1 - u0), v = v0 + 0.76f * (v1 - v0);
        SimpleMeshData& wood = part.of(NySkin::Wood);
        const Vec3 c = s.plan.at(u, y + 3.2f, v), plank(.30f, .20f, .12f);
        lathe(wood, c, { { 1.9f, 0 }, { 1.85f, 3.6f }, { 2.1f, 3.6f }, { 0, 4.9f } }, plank, 18);
        for (int k = 0; k < 5; ++k) lathe(metal, c, { { 1.93f, 0.3f + 0.7f * (float)k }, { 1.93f, 0.38f + 0.7f * (float)k } }, dark, 18);
        s.box(metal, u - 2.0f, u + 2.0f, y + 2.95f, y + 3.2f, v - 2.0f, v + 2.0f, dark);
        for (float a : { -1.5f, 1.5f }) for (float b : { -1.5f, 1.5f }) beam(metal, s.plan.at(u + a, y, v + b), s.plan.at(u + a, y + 3.0f, v + b), 0.12f, dark);
        for (float a : { -1.5f, 1.5f }) { beam(metal, s.plan.at(u + a, y, v - 1.5f), s.plan.at(u + a, y + 3, v + 1.5f), .05f, dark); beam(metal, s.plan.at(u - 1.5f, y, v + a), s.plan.at(u + 1.5f, y + 3, v + a), .05f, dark); }
    }
}

// ------------------------------------------------------------------- round ---
void smooth(SimpleMeshData& m, size_t from, float cosLimit) {
    std::unordered_map<uint64_t, std::vector<uint32_t>> at;
    auto key = [](const Vec3& p) {
        auto q = [](float a) { return (uint64_t)((int64_t)std::llround((double)a * 1000.0) & 0x1FFFFF); };
        return q(p.x) | (q(p.y) << 21) | (q(p.z) << 42);
    };
    for (size_t i = from; i < m.verts.size(); ++i) at[key(m.verts[i].pos)].push_back((uint32_t)i);
    std::vector<Vec3> made(m.verts.size() - from);
    for (const auto& cell : at)
        for (uint32_t i : cell.second) {
            Vec3 sum;
            for (uint32_t j : cell.second) if (dot(m.verts[i].nrm, m.verts[j].nrm) > cosLimit) sum += m.verts[j].nrm;
            made[i - from] = normalizeSafe(sum, m.verts[i].nrm);
        }
    for (size_t i = from; i < m.verts.size(); ++i) m.verts[i].nrm = made[i - from];
}

void blob(SimpleMeshData& m, const Vec3& c, const Vec3& x, const Vec3& y, const Vec3& z, const Vec3& col, int rings, int sides) {
    auto at = [&](int i, int k) {
        const float a = PI * (float)i / (float)rings, b = TWO_PI * (float)(k % sides) / (float)sides;
        const float q = i == 0 || i == rings ? 0.0f : std::sin(a);
        return x * (q * std::sin(b)) - y * std::cos(a) + z * (q * std::cos(b));
    };
    for (int i = 0; i < rings; ++i)
        for (int k = 0; k < sides; ++k) {
            const Vec3 p = at(i, k), q = at(i, k + 1), r = at(i + 1, k + 1), s = at(i + 1, k);
            sheet(m, p + q + r + s, c + p, c + q, c + r, c + s, col);
        }
}

void column(SimpleMeshData& m, const Vec3& foot, float h, float r, Capital cap, const Vec3& col, int flutes) {
    const size_t from = m.verts.size();
    const float base = 0.9f * r, head = cap == Capital::Leaves ? 2.3f * r : cap == Capital::Ionic ? 1.0f * r : 0.8f * r;
    box(m, foot + Vec3(0, 0.15f * r, 0), Vec3(1.38f * r, 0.15f * r, 1.38f * r), col);
    lathe(m, foot, { { 1.32f * r, .30f * r }, { 1.38f * r, .42f * r }, { 1.30f * r, .54f * r }, { 1.14f * r, .60f * r }, { 1.22f * r, .74f * r }, { 1.0f * r, base } }, col, 20);
    const float y0 = base, y1 = h - head;
    // Entasis: the shaft is straight for a third, then narrows to five sixths.
    const float ys[4] = { y0, y0 + (y1 - y0) * 0.33f, y0 + (y1 - y0) * 0.7f, y1 }, rs[4] = { r, r, 0.94f * r, 0.84f * r };
    const int n = flutes * 2;
    for (int k = 0; k < 3; ++k)
        for (int i = 0; i < n; ++i) {
            auto p = [&](int j, int q) {
                const float a = TWO_PI * (float)j / (float)n, rr = rs[q] * (j & 1 ? 0.90f : 1.0f);
                return foot + Vec3(std::sin(a) * rr, ys[q], std::cos(a) * rr);
            };
            const Vec3 out = p(i, k) + p(i + 1, k) - foot * 2.0f;
            facing(m, Vec3(out.x, 0, out.z), p(i, k), p(i + 1, k), p(i + 1, k + 1), p(i, k + 1), col);
        }
    const float t = 0.84f * r;
    const Vec3 top = foot + Vec3(0, y1, 0);
    if (cap == Capital::Leaves) {
        lathe(m, top, { { 1.1f * t, 0 }, { 1.1f * t, .1f * r }, { t, .14f * r }, { 1.02f * t, 1.3f * r }, { 1.35f * t, 1.95f * r }, { 1.3f * t, 2.0f * r } }, col * 0.92f, 16);
        // Two rows of leaves curling out, and a scroll under each corner.
        for (int row = 0; row < 2; ++row)
            for (int i = 0; i < 8; ++i) {
                const float a = TWO_PI * ((float)i + 0.5f * (float)row) / 8.0f, lo = .12f * r, hi = (row ? 1.45f : .85f) * r;
                const Vec3 d(std::sin(a), 0, std::cos(a)), sd(std::cos(a), 0, -std::sin(a)), up(0, 1, 0);
                const Vec3 a0 = top + d * (1.06f * t) + up * lo, a1 = top + d * (1.16f * t) + up * (0.72f * hi), a2 = top + d * (1.42f * t) + up * hi, a3 = top + d * (1.46f * t) + up * (hi - .16f * r);
                const float w = .30f * r;
                facing(m, d, a0 - sd * w, a0 + sd * w, a1 + sd * w, a1 - sd * w, col);
                facing(m, d - up * 0.5f, a1 - sd * w, a1 + sd * w, a2 + sd * (.7f * w), a2 - sd * (.7f * w), col);
                facing(m, d, a2 - sd * (.7f * w), a2 + sd * (.7f * w), a3 + sd * (.3f * w), a3 - sd * (.3f * w), col);
                for (float s : { -1.0f, 1.0f }) {
                    const Vec3 b0 = a0 + sd * (s * w), b2 = a2 + sd * (s * .7f * w);
                    tri(m, sd * s, b0, a1 + sd * (s * w), b2, col);
                    tri(m, sd * s, b0, b2, top + d * t + sd * (s * w * .8f) + up * hi, col);
                }
            }
        for (int i = 0; i < 4; ++i) {
            const float a = PI * (0.25f + 0.5f * (float)i);
            const Vec3 d(std::sin(a), 0, std::cos(a)), sd(std::cos(a), 0, -std::sin(a)), c = top + d * (1.62f * t) + Vec3(0, 1.72f * r, 0);
            rod(m, c - sd * (.12f * r), c + sd * (.12f * r), .27f * r, .27f * r, col, 10);
        }
        box(m, top + Vec3(0, 2.15f * r, 0), Vec3(1.32f * r, .15f * r, 1.32f * r), col);
    } else {
        lathe(m, top, { { 1.08f * t, 0 }, { 1.08f * t, .12f * r }, { t, .16f * r }, { t, .3f * r }, { 1.3f * t, .58f * r }, { 1.2f * t, .6f * r } }, col, 20);
        if (cap == Capital::Ionic)
            for (float x : { -1.0f, 1.0f }) for (float z : { -1.0f, 1.0f }) {
                const Vec3 c = top + Vec3(x * 1.1f * r, .48f * r, 0);
                rod(m, c, c + Vec3(0, 0, z * 1.05f * r), .34f * r, .34f * r, col, 12);
            }
        box(m, foot + Vec3(0, h - .1f * r, 0), Vec3(1.3f * r, .1f * r, 1.3f * r), col);
    }
    smooth(m, from, 0.75f);
}

void balustrade(Site& s, const Vec3& a, const Vec3& b, float h, const Vec3& col, bool solid) {
    const Vec3 way = b - a, d = normalizeSafe(way, Vec3(1, 0, 0)), n(d.z, 0, -d.x), mid = (a + b) * 0.5f;
    const float len = length(way);
    const int bays = std::max(1, (int)std::lround(len / 4.0f));
    for (int i = 0; i <= bays; ++i) {
        const Vec3 p = a + way * ((float)i / (float)bays);
        SimpleMeshData& m = s.small.at(p).of(NySkin::Stone);
        box(m, p + Vec3(0, 0.5f * h, 0), Vec3(.24f, 0.5f * h, .24f), col);
        box(m, p + Vec3(0, h + 0.05f, 0), Vec3(.30f, .05f, .30f), col);
        if (i == bays) break;
        const Vec3 q = a + way * ((float)(i + 1) / (float)bays);
        const float run = length(q - p) - .48f;
        const Vec3 c = (p + q) * 0.5f, half = d * (0.5f * run);
        block(m, c + Vec3(0, .09f, 0), half, Vec3(0, .09f, 0), n * .19f, col);
        block(m, c + Vec3(0, h - .10f, 0), half, Vec3(0, .09f, 0), n * .19f, col);
        const int k = std::max(1, (int)(run / 0.34f));
        for (int j = 0; j < k; ++j) {
            const Vec3 e = c + d * (run * (((float)j + 0.5f) / (float)k - 0.5f)) + Vec3(0, .18f, 0);
            const float t = h - .37f;
            const size_t from = m.verts.size();
            lathe(m, e, { { .06f, 0 }, { .10f, .28f * t }, { .045f, .72f * t }, { .075f, t } }, col, 6);
            smooth(m, from, 0.3f);
        }
    }
    if (solid) s.out.solid(mid + Vec3(0, 0.5f * h, 0), Vec3(0.5f * std::fabs(way.x) + .2f, 0.5f * h, 0.5f * std::fabs(way.z) + .2f));
}

void urn(SimpleMeshData& m, const Vec3& foot, float h, const Vec3& col) {
    const size_t from = m.verts.size();
    box(m, foot + Vec3(0, .06f * h, 0), Vec3(.20f * h, .06f * h, .20f * h), col);
    lathe(m, foot, { { .17f * h, .12f * h }, { .08f * h, .22f * h }, { .08f * h, .30f * h }, { .22f * h, .42f * h }, { .29f * h, .60f * h }, { .27f * h, .74f * h },
                     { .22f * h, .82f * h }, { .34f * h, .96f * h }, { .34f * h, h }, { .28f * h, h }, { 0, .90f * h } }, col, 16);
    smooth(m, from);
    for (float s : { -1.0f, 1.0f }) {
        rod(m, foot + Vec3(s * .27f * h, .52f * h, 0), foot + Vec3(s * .40f * h, .66f * h, 0), .025f * h, .025f * h, col, 6);
        rod(m, foot + Vec3(s * .40f * h, .66f * h, 0), foot + Vec3(s * .30f * h, .92f * h, 0), .025f * h, .025f * h, col, 6);
    }
}

void figure(SimpleMeshData& m, const Vec3& foot, float h, const Vec3& ahead, const Vec3& col, float armUp, bool wings) {
    const size_t from = m.verts.size();
    const Vec3 up(0, 1, 0), side = cross(up, ahead);
    auto at = [&](float x, float y, float z) { return foot + side * (x * h) + up * (y * h) + ahead * (z * h); };
    // The robe in folds: a profile whose radius ripples round it.
    const float ys[7] = { 0, .06f, .30f, .52f, .62f, .74f, .82f }, wide[7] = { .17f, .16f, .135f, .115f, .10f, .125f, .06f };
    const int n = 20;
    for (int k = 0; k < 6; ++k)
        for (int i = 0; i < n; ++i) {
            auto p = [&](int j, int q) {
                const float a = TWO_PI * (float)(j % n) / (float)n, fold = 1.0f + (q < 4 ? 0.09f * (1.0f - 0.2f * (float)q) : 0.02f) * (j & 1 ? -1.0f : 1.0f);
                return at(std::sin(a) * wide[q] * fold, ys[q], std::cos(a) * wide[q] * 0.72f * fold + (q < 3 ? 0.02f : 0.0f));
            };
            const Vec3 out = (p(i, k) + p(i + 1, k)) * 0.5f - at(0, ys[k], 0);
            facing(m, out, p(i, k), p(i + 1, k), p(i + 1, k + 1), p(i, k + 1), col);
        }
    rod(m, at(0, .81f, 0), at(0, .87f, .01f), .035f * h, .032f * h, col, 8);
    blob(m, at(0, .925f, .012f), side * (.052f * h), up * (.068f * h), ahead * (.06f * h), col, 6, 10);
    for (float s : { -1.0f, 1.0f }) {
        const float lift = s > 0 ? armUp : 0.0f;
        const Vec3 sh = at(s * .115f, .78f, 0), el = at(s * (.18f + .03f * lift), .63f + .24f * lift, .05f), ha = at(s * (.13f + .10f * lift), .54f + .50f * lift, .16f - .04f * lift);
        rod(m, sh, el, .036f * h, .030f * h, col, 8);
        rod(m, el, ha, .030f * h, .020f * h, col, 8);
        blob(m, sh, side * (.045f * h), up * (.045f * h), ahead * (.045f * h), col, 5, 8);
        blob(m, ha, side * (.024f * h), up * (.03f * h), ahead * (.024f * h), col, 4, 6);
        if (!wings) continue;
        // Three rows of feathers fanning up and back.
        for (int row = 0; row < 3; ++row)
            for (int i = 0; i < 5; ++i) {
                const float a = 0.25f + 0.24f * (float)i, l = (.30f + .13f * (float)row) * (1.0f - .07f * (float)i);
                const Vec3 root = at(s * .06f, .70f + .02f * (float)row, -.10f - .012f * (float)row);
                const Vec3 dir = side * (s * std::sin(a + .35f)) + up * std::cos(a + .35f), wd = normalize(cross(dir, ahead)) * (.040f * h);
                const Vec3 e = root + dir * (l * h);
                block(m, (root + e) * 0.5f, dir * (0.5f * l * h), wd, ahead * (.006f * h), col);
            }
    }
    smooth(m, from, 0.55f);
}

// ----------------------------------------------------------- street things ---
void stairs(Site& s, float u0, float u1, float y0, float y1, float vFoot, float vHead, int steps, const Vec3& col) {
    const Vec3 up(0, 1, 0);
    const float tread = (vHead - vFoot) / (float)steps, rise = (y1 - y0) / (float)steps, dirV = tread > 0 ? 1.0f : -1.0f;
    SimpleMeshData& m = s.fine.at(s.plan.at(0.5f * (u0 + u1), 0, vFoot)).of(NySkin::Stone);
    for (int i = 0; i < steps; ++i) {
        const float v = vFoot + (float)i * tread, a = y0 + (float)i * rise, b = a + rise;
        facing(m, s.plan.in * -dirV, s.plan.at(u0, a, v), s.plan.at(u1, a, v), s.plan.at(u1, b, v), s.plan.at(u0, b, v), col * 0.86f);
        facing(m, up, s.plan.at(u0, b, v), s.plan.at(u1, b, v), s.plan.at(u1, b, v + tread), s.plan.at(u0, b, v + tread), col);
        for (float u : { u0, u1 })
            facing(m, s.plan.r * (u == u0 ? -1.0f : 1.0f), s.plan.at(u, 0, v), s.plan.at(u, 0, v + tread), s.plan.at(u, b, v + tread), s.plan.at(u, b, v), col * 0.9f);
        s.solid(u0, u1, 0, b, std::min(v, v + tread), std::max(v, v + tread));
    }
}

void doors(Site& s, const Face& f, float x0, float x1, float y0, float y1, int leaves, float d, const Vec3& frame) {
    NyPart& p = s.small.at(f.at(0.5f * (x0 + x1), 0, d));
    SimpleMeshData& m = p.of(NySkin::Metal);
    const float w = (x1 - x0) / (float)leaves, head = std::min(y1, y0 + 2.35f);
    for (int i = 0; i < leaves; ++i) {
        const float a = x0 + (float)i * w, b = a + w, c = 0.09f;
        bar(m, f, a, a + c, y0, y1, d, d + .10f, frame, kNoTop | kNoFoot);
        bar(m, f, b - c, b, y0, y1, d, d + .10f, frame, kNoTop | kNoFoot);
        bar(m, f, a + c, b - c, y0 + .02f, y0 + .32f, d, d + .07f, frame);
        bar(m, f, a + c, b - c, head - .1f, head + .06f, d, d + .10f, frame);
        panel(p.glow, f, a + c, b - c, y0 + .32f, head - .1f, d + .02f, kRoom * 2.2f);
        if (y1 > head + .3f) { panel(p.glow, f, a + c, b - c, head + .06f, y1 - .08f, d + .02f, kRoom * 2.8f); bar(m, f, a + c, b - c, y1 - .08f, y1, d, d + .10f, frame); }
        const float hx = i & 1 ? a + .2f : b - .2f;            // pull bars, hinged in pairs
        rod(m, f.at(hx, y0 + .85f, d + .17f), f.at(hx, y0 + 1.55f, d + .17f), .018f, .018f, kSteel, 6);
        for (float y : { y0 + .9f, y0 + 1.5f }) rod(m, f.at(hx, y, d + .03f), f.at(hx, y, d + .17f), .012f, .012f, kSteel, 5);
    }
}

void canopy(Site& s, const Face& f, float x0, float x1, float y, float out, const Vec3& col) {
    NyPart& p = s.fine.at(f.at(0.5f * (x0 + x1), 0, 0));
    SimpleMeshData& m = p.of(NySkin::Metal);
    bar(m, f, x0, x1, y, y + .16f, 0, out - .12f, col * 0.8f);
    bar(m, f, x0, x1, y - .10f, y + .42f, out - .12f, out, col);
    facing(m, -f.n, f.at(x0, y - .1f, out - .12f), f.at(x1, y - .1f, out - .12f), f.at(x1, y + .42f, out - .12f), f.at(x0, y + .42f, out - .12f), col);
    for (int e = 0; e < 2; ++e) { const float x = e ? x1 - .12f : x0; bar(m, f, x, x + .12f, y + .16f, y + .42f, 0, out - .12f, col, kNoFoot | kNoFront); }
    const int n = std::max(2, (int)((x1 - x0) / 1.6f));
    for (int i = 0; i < n; ++i) {
        const float x = x0 + (x1 - x0) * ((float)i + 0.5f) / (float)n;
        facing(p.glow, Vec3(0, -1, 0), f.at(x - .22f, y - .02f, .5f * out - .22f), f.at(x + .22f, y - .02f, .5f * out - .22f), f.at(x + .22f, y - .02f, .5f * out + .22f), f.at(x - .22f, y - .02f, .5f * out + .22f), kWarm * .6f);
        rod(m, f.at(x - .06f, y + .45f, out - .4f), f.at(x - .06f, y + .16f + out * .8f, 0), .03f, .03f, col, 6);
        bar(m, f, x - .45f, x + .45f, y + .02f, y + .30f, out, out + .04f, col * 1.8f);
    }
    s.lamp(f.at(0.5f * (x0 + x1), y - .2f, .5f * out), 260.0f, 18.0f);
}

void lampPost(Site& s, const Vec3& foot, float h, int globes, const Vec3& col) {
    NyPart& p = s.small.at(foot);
    SimpleMeshData& m = p.of(NySkin::Metal);
    const size_t from = m.verts.size();
    lathe(m, foot, { { .26f, 0 }, { .26f, .18f }, { .16f, .30f }, { .13f, .7f }, { .16f, .76f }, { .07f, .86f }, { .05f, h - .5f }, { .09f, h - .42f }, { .05f, h - .3f }, { .05f, h - .05f } }, col, 10);
    smooth(m, from);
    auto globe = [&](const Vec3& c, float r) {
        lathe(m, c, { { .04f, -r - .1f }, { .7f * r, -r + .03f } }, col, 10);
        ball(p.glow, c, Vec3(r, r, r), kWarm * .8f, 6, 10);
        lathe(m, c, { { .4f * r, .9f * r }, { .3f * r, r + .06f }, { 0, r + .2f } }, col, 8);
    };
    globe(foot + Vec3(0, h + .16f, 0), .2f);
    for (int i = 1; i < globes; ++i) {
        const float a = TWO_PI * (float)i / (float)(globes - 1);
        const Vec3 d(std::sin(a), 0, std::cos(a)), e = foot + d * .55f + Vec3(0, h - .62f, 0);
        rod(m, foot + Vec3(0, h - .9f, 0), e, .03f, .025f, col, 6);
        globe(e + Vec3(0, .28f, 0), .16f);
    }
    s.lamp(foot + Vec3(0, h, 0));
    s.out.solid(foot + Vec3(0, .5f * h, 0), Vec3(.1f, .5f * h, .1f), Surface::Metal);
}

void lantern(Site& s, const Face& f, float x, float y, float z, const Vec3& col, bool light) {
    NyPart& p = s.small.at(f.at(x, y, 0));
    SimpleMeshData& m = p.of(NySkin::Metal);
    const Vec3 c = f.at(x, y, .75f * z);
    bar(m, f, x - .18f * z, x + .18f * z, y - .55f * z, y + .1f * z, 0, .08f * z, col);
    rod(m, f.at(x, y - .45f * z, 0), c - Vec3(0, .55f * z, 0), .05f * z, .05f * z, col, 6);
    lathe(p.glow, c, { { .16f * z, -.42f * z }, { .27f * z, .30f * z } }, kWarm * .8f, 6);
    lathe(m, c, { { 0, -.62f * z }, { .2f * z, -.46f * z }, { .2f * z, -.42f * z }, { 0, -.42f * z } }, col, 6);
    lathe(m, c, { { .32f * z, .30f * z }, { .32f * z, .36f * z }, { .12f * z, .56f * z }, { .05f * z, .74f * z }, { 0, .80f * z } }, col, 6);
    for (int i = 0; i < 6; ++i) {
        const float a = TWO_PI * (float)i / 6.0f;
        const Vec3 d(std::sin(a), 0, std::cos(a));
        beam(m, c + d * (.17f * z) - Vec3(0, .42f * z, 0), c + d * (.28f * z) + Vec3(0, .3f * z, 0), .018f * z, col);
    }
    if (light) s.lamp(c - Vec3(0, .5f * z, 0), 170.0f, 15.0f);
}

void flagpole(Site& s, const Vec3& foot, float h, const Vec3& cloth, const Vec3& stripe) {
    SimpleMeshData& m = s.fine.at(foot).of(NySkin::Metal);
    const Vec3 up(0, 1, 0), d = normalize(Vec3(.8f, 0, -.6f)), n(d.z, 0, -d.x);
    lathe(m, foot, { { .34f, 0 }, { .34f, .25f }, { .16f, .55f }, { .09f, .8f }, { .05f, h } }, kSteel, 10);
    ball(m, foot + up * (h + .1f), Vec3(.12f, .12f, .12f), kGold, 6, 8);
    const float len = .26f * h, high = .15f * h;
    SimpleMeshData& c = s.fine.at(foot).of(NySkin::Plaster);
    for (int i = 0; i < 8; ++i)
        for (int k = 0; k < 3; ++k) {
            auto p = [&](int a, int b) {
                const float t = (float)a / 8.0f;
                return foot + d * (.06f + len * t) + up * (h - .15f - high * (float)b / 3.0f - .35f * high * t * t) + n * (.10f * len * t * std::sin(6.0f * t + .5f * (float)b));
            };
            for (float q : { 1.0f, -1.0f }) facing(c, n * q, p(i, k), p(i + 1, k), p(i + 1, k + 1), p(i, k + 1), k == 1 ? stripe : cloth);
        }
    s.out.solid(foot + up * 2.0f, Vec3(.12f, 2.0f, .12f), Surface::Metal);
}

void bench(Site& s, const Vec3& c, const Vec3& along, const Vec3& seat, const Vec3& leg, bool back) {
    NyPart& p = s.small.at(c);
    const Vec3 up(0, 1, 0), n = cross(up, along);
    for (int i = 0; i < 4; ++i) block(p.of(NySkin::Wood), c + n * (-.21f + .14f * (float)i) + up * .45f, along * .95f, up * .02f, n * .058f, seat);
    if (back) for (int i = 0; i < 3; ++i) block(p.of(NySkin::Wood), c + n * (-.31f - .025f * (float)i) + up * (.60f + .13f * (float)i), along * .95f, up * .05f, n * .016f, seat);
    for (float x : { -.75f, .75f }) {
        block(p.of(NySkin::Metal), c + along * x + up * .215f, along * .03f, up * .215f, n * .24f, leg);
        if (back) beam(p.of(NySkin::Metal), c + along * x + n * -.27f + up * .4f, c + along * x + n * -.40f + up * .93f, .025f, leg);
    }
    s.out.solid(c + up * .23f, Vec3(std::fabs(along.x) * .95f + std::fabs(n.x) * .25f, .23f, std::fabs(along.z) * .95f + std::fabs(n.z) * .25f), Surface::Wood);
}

void planter(Site& s, float u0, float u1, float v0, float v1, float h, const Vec3& col, int shrubs) {
    NyPart& p = s.small.at(s.plan.at(0.5f * (u0 + u1), 0, 0.5f * (v0 + v1)));
    SimpleMeshData& m = p.of(NySkin::Stone);
    const float t = .22f;
    s.box(m, u0, u1, 0, h, v0, v0 + t, col); s.box(m, u0, u1, 0, h, v1 - t, v1, col);
    s.box(m, u0, u0 + t, 0, h, v0 + t, v1 - t, col); s.box(m, u1 - t, u1, 0, h, v0 + t, v1 - t, col);
    facing(p.of(NySkin::Grass), Vec3(0, 1, 0), s.plan.at(u0 + t, h - .08f, v0 + t), s.plan.at(u1 - t, h - .08f, v0 + t), s.plan.at(u1 - t, h - .08f, v1 - t), s.plan.at(u0 + t, h - .08f, v1 - t), Vec3(.75f, .75f, .75f));
    for (int i = 0; i < shrubs; ++i) {
        const float u = u0 + (u1 - u0) * (.1f + .8f * s.rnd()), v = v0 + (v1 - v0) * (.2f + .6f * s.rnd()), r = .28f + .22f * s.rnd();
        SimpleMeshData& g = p.of(NySkin::Grass);
        const size_t from = g.verts.size();
        blob(g, s.plan.at(u, h + .5f * r, v), Vec3(r, 0, .1f * r), Vec3(0, r, 0), Vec3(-.1f * r, 0, r), Vec3(.6f + .2f * s.rnd(), .75f, .55f), 5, 8);
        smooth(g, from, 0.0f);
    }
    if (h >= .25f) s.solid(u0, u1, 0, h, v0, v1);
}

void tree(Site& s, const Vec3& foot, float h, float radius, bool grate) {
    s.out.trees.push_back({ foot, h, radius, (int)(s.rnd() * 1000.0f) });
    if (!grate) return;
    SimpleMeshData& m = s.small.at(foot).of(NySkin::Metal);
    for (int i = 0; i < 5; ++i) {
        const float r = .28f + .14f * (float)i;
        for (float q : { -1.0f, 1.0f }) {
            box(m, foot + Vec3(q * r, .035f, 0), Vec3(.04f, .015f, r + .04f), kIron);
            box(m, foot + Vec3(0, .035f, q * r), Vec3(r - .04f, .015f, .04f), kIron);
        }
    }
}

void bollards(Site& s, const Vec3& a, const Vec3& b, int n) {
    for (int i = 0; i < n; ++i) {
        const Vec3 p = lerp(a, b, n > 1 ? (float)i / (float)(n - 1) : 0.5f);
        SimpleMeshData& m = s.small.at(p).of(NySkin::Metal);
        const size_t from = m.verts.size();
        lathe(m, p, { { .15f, 0 }, { .15f, .12f }, { .10f, .18f }, { .10f, .72f }, { .13f, .76f }, { .13f, .82f }, { .08f, .92f }, { 0, .95f } }, kIron, 10);
        smooth(m, from);
        s.out.solid(p + Vec3(0, .47f, 0), Vec3(.12f, .47f, .12f), Surface::Metal);
    }
}

void shops(Site& s, const Face& f, float x0, float x1, float y1, const std::vector<const char*>& names, const Vec3& frame) {
    const int n = (int)names.size();
    const float w = (x1 - x0) / (float)n, stall = .55f, head = y1 - 1.15f;
    static const Vec3 paint[5] = { { .05f, .13f, .10f }, { .20f, .035f, .03f }, { .04f, .07f, .16f }, { .10f, .07f, .045f }, { .06f, .06f, .065f } };
    for (int i = 0; i <= n; ++i) {
        const float x = x0 + (float)i * w;
        bar(s.of(NySkin::Granite), f, std::max(x0, x - .2f), std::min(x1, x + .2f), 0, y1, -.30f, .04f, kGranite, kNoTop | kNoFoot);
    }
    for (int i = 0; i < n; ++i) {
        const float a = x0 + (float)i * w + .2f, b = a + w - .4f, dw = 1.25f, dx = i & 1 ? a + .3f : b - .3f - dw;
        NyPart& p = s.fine.at(f.at(a, 0, 0));
        SimpleMeshData& m = p.of(NySkin::Metal);
        const Vec3 board = paint[(i * 3 + (int)(s.rnd() * 5)) % 5];
        // The hole behind the glass: a lit room by night.
        panel(s.body.glow, f, a, b, 0, y1, -.30f, kRoom * 2.0f);
        bar(m, f, a, b, head, y1, -.30f, .14f, board);
        letters(m, f, .5f * (a + b), head + .32f, std::min(.5f, .5f * (b - a - .6f) / std::max(.1f, textWidth(names[(size_t)i], .5f))), names[(size_t)i], .17f, Vec3(.68f, .60f, .42f));
        for (int e = 0; e < 2; ++e) {
            const float l = e ? dx + dw : a, r = e ? b : dx;
            if (r - l < .3f) continue;
            bar(p.of(NySkin::Stone), f, l, r, 0, stall, -.30f, 0, kBlack * 2.0f);
            const int k = std::max(1, (int)std::lround((r - l) / 1.9f));
            for (int q = 0; q <= k; ++q) { const float x = l + (r - l - .08f) * (float)q / (float)k; bar(m, f, x, x + .08f, stall, head, -.30f, -.05f, frame, kNoTop | kNoFoot); }
            bar(m, f, l, r, head - .75f, head - .67f, -.30f, -.07f, frame, kNoEnds);
        }
        doors(s, f, dx, dx + dw, 0, head, 1, -.29f, frame);
        if (i % 3 != 1) {
            // An awning: cloth both sides, a hanging edge.
            SimpleMeshData& c = p.of(NySkin::Plaster);
            const int stripes = std::max(4, (int)((b - a) / .45f));
            for (int q = 0; q < stripes; ++q) {
                const float l = lerpf(a, b, (float)q / stripes), r = lerpf(a, b, (float)(q + 1) / stripes);
                const Vec3 t = q & 1 ? Vec3(.62f, .58f, .50f) : board * 1.8f;
                for (float v : { 1.0f, -1.0f }) {
                    facing(c, (f.n + Vec3(0, 1.5f, 0)) * v, f.at(l, head - .02f, .15f), f.at(r, head - .02f, .15f), f.at(r, head - .72f, 1.35f), f.at(l, head - .72f, 1.35f), t);
                    facing(c, f.n * v, f.at(l, head - .72f, 1.35f), f.at(r, head - .72f, 1.35f), f.at(r, head - .95f, 1.35f), f.at(l, head - .95f, 1.35f), t);
                }
            }
        }
    }
}

void rollDoor(Site& s, const Face& f, float x0, float x1, float y1) {
    SimpleMeshData& m = s.fine.at(f.at(x0, 0, 0)).of(NySkin::Metal);
    const int n = (int)(y1 / .22f);
    for (int i = 0; i < n; ++i)
        moulding(m, f, x0, x1, y1 * (float)i / (float)n, { { .03f, 0 }, { .09f, .05f }, { .09f, .15f }, { .03f, y1 / (float)n } }, Vec3(.20f, .22f, .22f), 1, 1);
    bar(m, f, x0 - .15f, x0, 0, y1 + .2f, 0, .16f, kIron, kNoFoot);
    bar(m, f, x1, x1 + .15f, 0, y1 + .2f, 0, .16f, kIron, kNoFoot);
    bar(m, f, x0, x1, y1, y1 + .45f, 0, .30f, Vec3(.16f, .17f, .17f));
    for (float x : { x0 - .5f, x1 + .5f }) bar(m, f, x - .12f, x + .12f, 0, 1.0f, 0, .24f, Vec3(.55f, .42f, .05f));
}

// Strokes on a grid 4 wide and 6 high: pairs of digits are points of a line.
static const char* strokes(char c) {
    static const char* az[26] = { "002640 1232", "00063645443303 3342413000", "4536160501103041", "00062644422000", "46060040 0333", "460600 0333",
        "45361605011030414323", "0006 4046 0343", "2026", "4641301001", "0006 4603 1440", "060040", "0006234640", "00064046", "100105163645413010",
        "00063645443303", "100105163645413010 2240", "00063645443303 2340", "453616050413334241301001", "0646 2620", "060110304146", "062046", "0610243046",
        "0046 0640", "0623 4623 2320", "06460040" };
    static const char* num[10] = { "100105163645413010", "152620", "0516364544 440040", "0516364544331333 3342413010", "30360242", "4606034241301001", "3605011030414233 3303", "064620",
        "1605041333444536 1613 1302011030414233", "104145361605041343" };
    return c >= 'A' && c <= 'Z' ? az[c - 'A'] : c >= '0' && c <= '9' ? num[c - '0'] : "";
}
static float advance(char c) { return c == 'I' ? 2.6f : c == ' ' ? 3.6f : 5.8f; }

float textWidth(const std::string& t, float size) {
    float w = 0;
    for (char c : t) w += advance(c);
    return (w - 1.8f) * size / 6.0f;
}
void letters(SimpleMeshData& m, const Face& f, float cx, float y, float size, const std::string& t, float d, const Vec3& col, float weight) {
    const float k = size / 6.0f, w = weight * size * 0.5f, deep = 0.10f * size;
    float x = cx - 0.5f * textWidth(t, size);
    for (char c : t) {
        const float left = c == 'I' ? x - 1.6f * k : x;
        const char* s = strokes(c);
        for (; *s; ++s) {
            if (*s == ' ') continue;
            if (!s[1] || !s[2] || s[2] == ' ') { ++s; continue; }          // the last point of a line
            const Vec3 p = f.at(left + k * (float)(s[0] - '0'), y + k * (float)(s[1] - '0'), d), q = f.at(left + k * (float)(s[2] - '0'), y + k * (float)(s[3] - '0'), d);
            const Vec3 dir = normalizeSafe(q - p, f.r), out = f.n * (0.5f * deep);
            block(m, (p + q) * 0.5f, dir * (0.5f * length(q - p) + w), out, cross(dir, f.n) * w, col);
            ++s;
        }
        x += advance(c) * k;
    }
}

void print(SimpleMeshData& m, const Face& f, float x, float y, float size, const std::string& t, float d, const Vec3& col, float weight) {
    const float k = size / 6.0f, w = weight * size * .5f;
    for (char c : t) {
        const float left = c == 'I' ? x - 1.6f * k : x;
        for (const char* s = strokes(c); *s; ++s) {
            if (*s == ' ') continue;
            if (!s[1] || !s[2] || s[2] == ' ') { ++s; continue; }
            const Vec3 p = f.at(left + k * (float)(s[0] - '0'), y + k * (float)(s[1] - '0'), d), q = f.at(left + k * (float)(s[2] - '0'), y + k * (float)(s[3] - '0'), d);
            const Vec3 dir = normalizeSafe(q - p, f.r), a = dir * w, b = cross(dir, f.n) * w;
            facing(m, f.n, p - a - b, q + a - b, q + a + b, p - a + b, col);
            ++s;
        }
        x += advance(c) * k;
    }
}

} } // namespace pm::nya
