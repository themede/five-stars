// QueensParkKit.cpp - paths, trees and people for the third borough's green places.
#include "QueensParkKit.h"

namespace pm { namespace queenspart { namespace qpark {
float Grounds::toWalk(const Vec3& p) const {
    float best = 1e9f;
    for (const Walk& w : walks)
        for (size_t i = 0; i + 1 < w.line.size(); ++i) {
            const Vec3 a = w.line[i], u = w.line[i + 1] - a, o(p.x - a.x, 0, p.z - a.z);
            best = std::min(best, lengthXZ(o - u * clampf(dot(o, u) / std::max(dot(u, u), 1e-6f), 0, 1)) - w.half);
        }
    return best;
}
float Grounds::toTree(const Vec3& p) const {
    float best = 1e9f;
    for (size_t i = m_first; i < d.trees.size(); ++i) best = std::min(best, lengthXZ(d.trees[i].pos - p));
    return best;
}
void Grounds::walk(const std::vector<Vec3>& q, float half, const Vec3& col, bool loop) {
    const int n = (int)q.size(), legs = loop ? n : n - 1;
    auto at = [&](int i) { return loop ? q[(size_t)((i + n) % n)] : q[(size_t)std::clamp(i, 0, n - 1)]; };
    Walk w{ {}, half };
    for (int i = 0; i < legs; ++i) {
        const Vec3 a = at(i - 1), b = at(i), c = at(i + 1), e = at(i + 2);
        const int cut = std::max(1, (int)std::lround(lengthXZ(c - b) / 2.4f));
        for (int k = 0; k < cut; ++k) {
            const float t = (float)k / (float)cut;
            w.line.push_back((b * 2 + (c - a) * t + (a * 2 - b * 5 + c * 4 - e) * (t * t) + (b * 3 - a - c * 3 + e) * (t * t * t)) * .5f);
        }
    }
    w.line.push_back(loop ? w.line[0] : q.back());
    const std::vector<Vec3>& l = w.line;
    const size_t m = l.size();
    auto side = [&](size_t i, float s) {                                        // set out by the bisector, so the ribbon has no gaps
        const Vec3 u = normalizeSafe(l[i + 1 < m ? i + 1 : loop ? 1 : i] - l[i ? i - 1 : loop ? m - 2 : 0], Vec3(0, 0, 1));
        return cross(kUp, u) * s;
    };
    for (size_t i = 0; i + 1 < m; ++i) {
        const Vec3 y = kUp * .034f, r0 = side(i, 1), r1 = side(i + 1, 1);
        facing(far_(l[i], S::Pavement), kUp, l[i] - r0 * half + y, l[i] + r0 * half + y, l[i + 1] + r1 * half + y, l[i + 1] - r1 * half + y, col);
        // An edging of setts, left out where another path joins.
        for (float s : { -1.0f, 1.0f }) {
            const Vec3 a = l[i] + r0 * (s * half), b = l[i + 1] + r1 * (s * half), o = r0 * (s * .16f);
            if (toWalk((a + b) * .5f) < .1f || toWalk(a) < .1f || toWalk(b) < .1f || taken((a + b) * .5f, .1f)) continue;
            facing(fine(a, S::Granite), kUp, a + kUp * .052f, b + kUp * .052f, b + o + kUp * .052f, a + o + kUp * .052f, kGranite * .8f);
        }
    }
    walks.push_back(std::move(w));
}
void Grounds::furnish(float every, const Vec3& iron) {
    for (size_t k = 0; k < walks.size(); ++k) {
        const Walk& w = walks[k];
        float run = .5f * every;
        int go = (int)k;
        for (size_t i = 1; i + 1 < w.line.size(); ++i) {
            run += lengthXZ(w.line[i] - w.line[i - 1]);
            if (run < every) continue;
            const Vec3 u = normalizeSafe(w.line[i + 1] - w.line[i - 1], Vec3(0, 0, 1)), r = cross(kUp, u) * (go & 2 ? 1.0f : -1.0f);
            for (float s : { 1.0f, -1.0f }) {
                const bool lamp = go % 2 == 0;
                const Vec3 p = w.line[i] + r * (s * (w.half + (lamp ? .55f : .75f)));
                if (toWalk(p) < (lamp ? .4f : .6f) || taken(p, .6f) || toTree(p) < 1.6f) continue;
                if (lamp) lampPost(d, posts.at(p), p, 3.6f, iron);
                else {
                    const Vec3 in = r * -s;                                     // square to the world: its box is
                    const float yaw = std::fabs(in.x) > std::fabs(in.z) ? (in.x > 0 ? HALF_PI : -HALF_PI) : (in.z > 0 ? 0 : PI);
                    bench(d, small.at(p), p, yaw, kOak, iron);
                    const uint32_t id = seedAt(p.x, p.z, 7);
                    if (id % 3 == 0) sitter(*this, p + kUp * .46f + cross(kUp, heading(yaw)) * .4f, yaw, id);
                    if (id % 7 == 1) place(d, NyUse::Seat, p + heading(yaw) * .5f, "Bench", yaw);
                    const Vec3 q = p + u * 1.6f;
                    if (go % 4 == 1 && toWalk(q) > .3f && toTree(q) > .8f && !taken(q, .4f)) {
                        lathe(fine(q, S::Metal), q, { { .24f, .02f }, { .29f, .10f }, { .29f, .82f }, { .32f, .86f }, { .22f, .88f }, { .20f, .5f },
                            { 0, .5f } }, iron * 1.6f, 9);
                        d.solid(q + kUp * .44f, Vec3(.27f, .44f, .27f), Surface::Metal);
                    }
                }
                run = 0; ++go;
                break;
            }
        }
    }
}
bool Grounds::tree(const Vec3& p, float high, float radius, float gap) {
    if (d.trees.size() - m_first >= m_most || taken(p, 1.2f) || toWalk(p) < 1.3f || toTree(p) < gap) return false;
    d.trees.push_back({ p, high, radius, (int)(seedAt(p.x, p.z, 3) % 1000u) });
    return true;
}
void Grounds::grove(const NyRect& r, float every, float thick, int most, uint32_t salt) {
    int n = 0;
    for (float z = r.z0; z < r.z1; z += every)
        for (float x = r.x0; x < r.x1 && n < most; x += every) {
            uint32_t s = seedAt(x, z, salt);
            const Vec3 p(x + pick(s, 0, every), 0, z + pick(s, 0, every));
            const float wood = .5f + .5f * std::sin(p.x * .083f + 1.7f * std::sin(p.z * .061f)) * std::sin(p.z * .077f + 1.1f * std::sin(p.x * .047f));
            if (p.x > r.x1 || p.z > r.z1 || wood > thick || rnd(s) < .12f) continue;
            n += tree(p, pick(s, 8, 15), pick(s, 2.6f, 4.3f));
        }
}
void Grounds::slab(float x0, float z0, float x1, float z1, float y, const Vec3& col, bool flags) {
    const int nx = std::max(1, (int)((x1 - x0) / 20)), nz = std::max(1, (int)((z1 - z0) / 20));
    for (int i = 0; i < nx; ++i) for (int k = 0; k < nz; ++k) {
        const float a = lerpf(x0, x1, (float)i / (float)nx), b = lerpf(x0, x1, (float)(i + 1) / (float)nx), c = lerpf(z0, z1, (float)k / (float)nz),
            e = lerpf(z0, z1, (float)(k + 1) / (float)nz);
        Mesh& m = far_(Vec3(a, 0, c), S::Pavement);
        const size_t first = m.verts.size();
        mat(m, a, c, b, e, y, col);
        if (flags) nyFinish(m, first, NyFinish::Flagstone);
    }
}
void Grounds::disc(const Vec3& c, float r0, float r1, float y, const Vec3& col, S skin, NyFinish finish, int n) {
    Mesh& m = far_(c, skin);
    const size_t first = m.verts.size();
    for (int i = 0; i < n; ++i) {
        const Vec3 a = onRing(c, 1, (float)i, (float)n) - c, b = onRing(c, 1, (float)(i + 1), (float)n) - c, o = c + kUp * y;
        if (r0 < .01f) tri(m, kUp, o, o + a * r1, o + b * r1, col);
        else facing(m, kUp, o + a * r0, o + b * r0, o + b * r1, o + a * r1, col);
    }
    nyFinish(m, first, finish);
}

// =============================== things ========================================
void letters(Mesh& m, const Vec3& at, const Vec3& r, const Vec3& up, const Vec3& n, float high, const char* s, const Vec3& col, float weight,
    float deep) {
    const float u = high / 6.0f, w = high * weight;
    float x = -.5f * textWidth(s, high);
    for (; *s; ++s, x += high * .95f)
        for (const char* p = strokes(*s); p[0] && p[1]; p += 2) {
            if (p[0] == '/') { --p; continue; }
            if (!p[2] || p[2] == '/') continue;
            const Vec3 a = at + r * (x + u * (float)(p[0] - '0')) + up * (u * (float)(p[1] - '0')),
                b = at + r * (x + u * (float)(p[2] - '0')) + up * (u * (float)(p[3] - '0'));
            const Vec3 along = normalizeSafe(b - a, up), side = cross(n, along) * w, half = (b - a) * .5f + along * w, c = (a + b) * .5f;
            if (deep > 0) block(m, c, half, side, n * deep, col);
            else facing(m, n, c - half - side, c + half - side, c + half + side, c - half + side, col);
        }
}

// An arm or a leg: no caps, for there is always something at either end.
static void limb(Mesh& m, const Vec3& a, const Vec3& b, float ra, float rb, const Vec3& col) {
    const Vec3 d = normalizeSafe(b - a, kUp), x = normalizeSafe(cross(std::fabs(d.y) > .9f ? Vec3(1, 0, 0) : kUp, d), Vec3(1, 0, 0)), y = cross(d, x);
    for (int i = 0; i < 5; ++i) {
        const float s = TWO_PI * (float)i / 5, e = TWO_PI * (float)(i + 1) / 5;
        const Vec3 p = x * std::cos(s) + y * std::sin(s), q = x * std::cos(e) + y * std::sin(e);
        facing(m, p + q, a + p * ra, a + q * ra, b + q * rb, b + p * rb, col);
    }
}
NyPart figure(Pose pose, const Vec3& top, const Vec3& legs, const Vec3& skin, const Vec3& hair) {
    NyPart p;
    Mesh& m = p.of(S::Plaster);
    const bool sits = pose == Pose::Sit, lies = pose == Pose::Lie;
    const float hip = sits ? .10f : .90f;
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 h(s * .09f, hip, 0), knee = sits ? Vec3(s * .12f, .12f, .44f) : Vec3(s * .10f, .48f, .03f), foot = sits ? Vec3(s * .12f, -.38f,
            .50f) : Vec3(s * .11f, .07f, -.01f);
        limb(m, h, knee, .085f, .06f, legs);
        limb(m, knee, foot, .06f, .042f, legs);
        block(m, foot + Vec3(0, -.03f, .06f), Vec3(.045f, 0, 0), kUp * .04f, Vec3(0, 0, .13f), Vec3(.06f, .06f, .065f));
        const Vec3 sh(s * .19f, hip + .52f, 0);
        const Vec3 elbow = pose == Pose::Reach ? Vec3(s * .20f, hip + .62f, .24f) : pose == Pose::Hold || sits ? Vec3(s * .25f, hip + .27f,
            .05f) : Vec3(s * .25f, hip + .24f, -.03f);
        const Vec3 hand = pose == Pose::Reach ? Vec3(s * .10f, hip + .80f, .44f) : pose == Pose::Hold || sits ? Vec3(s * .12f, hip + .24f,
            .30f) : Vec3(s * .25f, hip - .02f, .05f);
        limb(m, sh, elbow, .055f, .043f, top);
        limb(m, elbow, hand, .04f, .032f, skin);
    }
    lathe(m, Vec3(0, hip, 0), { { .15f, -.06f }, { .145f, .14f }, { .185f, .42f }, { .15f, .54f }, { .06f, .58f }, { .055f, .65f } }, top, 8);
    ball(m, Vec3(0, hip + .74f, .01f), Vec3(.082f, .115f, .098f), skin, 5, 6);
    ball(m, Vec3(0, hip + .78f, -.02f), Vec3(.092f, .098f, .105f), hair, 4, 6);
    if (!lies) return p;
    NyPart q;                                                                   // on its back, head to -z
    append(q, p, nykit::pose(Vec3(0, .12f, .75f), 0, HALF_PI));
    return q;
}
NyPart anybody(Pose pose, uint32_t s) {
    static const Vec3 tops[8] = { { .55f, .10f, .08f }, { .12f, .22f, .42f }, { .64f, .62f, .56f }, { .14f, .32f, .18f }, { .60f, .42f, .10f },
        { .10f, .10f, .12f }, { .42f, .26f, .44f }, { .30f, .44f, .50f } };
    static const Vec3 legs[4] = { { .08f, .11f, .19f }, { .10f, .10f, .11f }, { .40f, .34f, .25f }, { .22f, .24f, .22f } },
        skins[4] = { { .55f, .36f, .27f }, { .36f, .21f, .14f }, { .19f, .11f, .07f }, { .60f, .43f, .33f } };
    static const Vec3 hair[4] = { { .04f, .03f, .03f }, { .16f, .09f, .05f }, { .44f, .33f, .16f }, { .40f, .39f, .38f } };
    s |= 1u;
    for (int i = 0; i < 3; ++i) rnd(s);
    const int a = dice(s, 8), b = dice(s, 4), c = dice(s, 4), e = dice(s, 4);
    return figure(pose, tops[a], legs[b], skins[c], hair[e]);
}
void sitter(Grounds& g, const Vec3& seat, float yaw, uint32_t seed) { append(g.small.at(seat), anybody(Pose::Sit, seed), nykit::pose(seat, yaw)); }

void parasol(Mesh& m, const Vec3& at, float r, float high, const Vec3& a, const Vec3& b) {
    rod(m, at, at + kUp * high, .025f, .025f, kWhite, 6);
    for (int i = 0; i < 8; ++i) {
        const Vec3 p = onRing(at, r, (float)i, 8, high - .42f), q = onRing(at, r, (float)i + 1, 8, high - .42f), t = at + kUp * (high + .04f),
            col = i & 1 ? a : b;
        tri(m, kUp, p, q, t, col);
        tri(m, -kUp, p, q, t - kUp * .02f, col * .6f);
        facing(m, p + q - at * 2 , p, q, q - kUp * .14f, p - kUp * .14f, col * .9f);
    }
}
void cart(Grounds& g, const Vec3& at, float yaw, const char* name, const Vec3& col) {
    const Side f(at, heading(yaw));
    Mesh& m = g.fine(at, S::Metal);
    f.box(m, 0, .78f, 0, 1.05f, .36f, .48f, col);
    f.box(m, 0, 1.17f, .1f, 1.15f, .03f, .66f, kStainless);
    f.sheet(m, -.95f, .95f, .55f, 1.05f, .49f, kWhite);
    text(m, f.p(0, .68f, .50f), f.out, std::min(.24f, 1.8f / ((float)std::strlen(name) * .95f)), name, col);
    for (float s : { -.72f, .72f }) for (float o : { -.36f, .36f }) {           // wheels, their axle along r
        for (int i = 0; i < 10; ++i) {
            const float a = TWO_PI * (float)i / 10, b = TWO_PI * (float)(i + 1) / 10;
            for (float e : { -1.0f, 1.0f }) tri(m, f.out * e, f.p(s, .21f, o + .04f * e), f.p(s + .21f * std::cos(a), .21f + .21f * std::sin(a),
                o + .04f * e), f.p(s + .21f * std::cos(b), .21f + .21f * std::sin(b), o + .04f * e), Vec3(.05f, .05f, .05f));
            facing(m, f.right * std::cos(a) + kUp * std::sin(a), f.p(s + .21f * std::cos(a), .21f + .21f * std::sin(a), o - .04f),
                f.p(s + .21f * std::cos(b), .21f + .21f * std::sin(b), o - .04f), f.p(s + .21f * std::cos(b), .21f + .21f * std::sin(b), o + .04f),
                f.p(s + .21f * std::cos(a), .21f + .21f * std::sin(a), o + .04f), Vec3(.05f, .05f, .05f));
        }
    }
    f.box(m, -.55f, 1.35f, 0, .38f, .15f, .3f, kStainless * .8f);               // the griddle's hood
    for (int i = 0; i < 5; ++i) lathe(m, f.p(.15f + .18f * (float)i, 1.2f, .25f), { { .035f, 0 }, { .035f, .16f }, { .012f, .22f }, { 0, .24f } },
        i % 2 ? kRed : kYellow, 6);
    parasol(m, f.p(.35f, 1.0f, -.1f), 1.35f, 1.65f, col, kWhite);
    append(g.small.at(at), anybody(Pose::Hold, seedAt(at.x, at.z, 5)), nykit::pose(f.p(0, 0, -.85f), yaw));
    solidAt(g.d, f, 0, .6f, 0, 1.1f, .6f, .6f, Surface::Metal);
    place(g.d, NyUse::Shop, f.p(0, 0, 1.15f), name, yaw + PI, 0);
}
void table(Grounds& g, const Vec3& at, bool alongX, uint32_t seed) {
    const Side f(at, alongX ? Vec3(0, 0, 1) : Vec3(1, 0, 0));
    Mesh& w = g.fine(at, S::Wood);
    for (int i = 0; i < 4; ++i) f.box(w, 0, .74f, -.3f + .2f * (float)i, .95f, .02f, .09f, kOak);
    for (float s : { -1.0f, 1.0f }) {
        f.box(w, 0, .44f, s * .72f, .95f, .02f, .13f, kOak * .9f);
        beam(w, f.p(s * .7f, 0, -.72f), f.p(s * .7f, .73f, .2f), .035f, kOak * .7f);
        beam(w, f.p(s * .7f, 0, .72f), f.p(s * .7f, .73f, -.2f), .035f, kOak * .7f);
    }
    solidAt(g.d, f, 0, .38f, 0, .95f, .38f, .42f, Surface::Wood);
    for (int i = 0; i < 4; ++i) if (seed >> (2 * i + 3) & 1) {
        const float s = i & 1 ? 1.0f : -1.0f;
        const Vec3 o = f.out * -s;
        sitter(g, f.p(i & 2 ? .42f : -.42f, .46f, s * .72f), std::atan2(o.x, o.z), seed + (uint32_t)i * 977u);
    }
    Mesh& m = g.fine(at, S::Plaster);
    for (int i = 0; i < 3; ++i) lathe(m, f.p(-.5f + .45f * (float)i, .762f, i & 1 ? .15f : -.14f), { { .05f, 0 }, { .11f, .025f }, { 0, .012f } },
        i & 1 ? kRed : kWhite, 8);
}
void tuft(Mesh& m, const Vec3& at, float high, float spread, const Vec3& col, uint32_t s, int blades) {
    s |= 1u; rnd(s);
    for (int k = 0; k < blades; ++k) {
        const Vec3 o = at + Vec3(pick(s, -spread, spread), 0, pick(s, -spread, spread)), lean(pick(s, -.3f, .3f) * high, high * pick(s, .7f, 1.1f),
            pick(s, -.3f, .3f) * high), side = heading(pick(s, 0, 6)) * (.02f + .025f * high);
        const Vec3 c = col * pick(s, .75f, 1.1f);
        for (float e : { -1.0f, 1.0f }) tri(m, cross(side, lean) * e, o - side, o + side, o + lean, c);
    }
}
void chain(Mesh& m, const Vec3& a, const Vec3& b, float high, const Vec3& col, float cell) {
    const float len = length(b - a);
    const Vec3 u = (b - a) * (1 / len);
    const int n = std::max(1, (int)std::lround(len / 3));
    for (int i = 0; i <= n; ++i) { const Vec3 q = lerp(a, b, (float)i / (float)n); beam(m, q, q + kUp * high, .03f, col); }
    beam(m, a + kUp * high, b + kUp * high, .02f, col);
    beam(m, a + kUp * .06f, b + kUp * .06f, .015f, col);
    const Vec3 out = cross(kUp, u);
    for (float t = -high; t < len; t += cell)
        for (int k = 0; k < 2; ++k) {                                           // wires both ways, clipped to the panel; flat, two faces
            const float t0 = std::max(t, 0.0f), t1 = std::min(t + high, len);
            if (t1 - t0 < .1f) continue;
            const Vec3 p = a + u * t0 + kUp * (k ? high - t0 + t : t0 - t), q = a + u * t1 + kUp * (k ? high - t1 + t : t1 - t), w = kUp * .008f;
            for (float e : { -1.0f, 1.0f }) facing(m, out * e, p - w, q - w, q + w, p + w, col * 1.3f);
        }
}
void fenceSolid(NyDetail& d, const Vec3& a, const Vec3& b, float high, float half) {
    d.solid((a + b) * .5f + kUp * (.5f * high), Vec3(.5f * std::fabs(b.x - a.x) + half, .5f * high, .5f * std::fabs(b.z - a.z) + half),
        Surface::Metal);
}
void ringSolid(NyDetail& d, const Vec3& c, float r, float half, float high, int n) {
    for (int i = 0; i < n; ++i) {
        const Vec3 a = onRing(c, r, (float)i, (float)n), b = onRing(c, r, (float)i + 1, (float)n);
        d.solid(Vec3(.5f * (a.x + b.x), .5f * high, .5f * (a.z + b.z)), Vec3(.5f * std::fabs(b.x - a.x) + half, .5f * high,
            .5f * std::fabs(b.z - a.z) + half));
    }
}
void poster(Grounds& g, const Vec3& at, const Vec3& out, const char* a, const char* b) {
    const Side f(at, out);
    Mesh& m = g.fine(at, S::Metal);
    for (float s : { -.72f, .72f }) f.box(m, s, .95f, 0, .04f, .95f, .04f, kIron);
    f.box(m, 0, 1.45f, 0, .85f, .42f, .03f, kParkGreen);
    f.sheet(m, -.80f, .80f, 1.08f, 1.82f, .034f, Vec3(.60f, .56f, .44f));
    for (int i = 0; i < 2; ++i) { const char* s = i ? b : a; text(m, f.p(0, i ? 1.20f : 1.52f, .040f), out, std::min(i ? .13f : .19f,
        1.45f / ((float)std::strlen(s) * .95f)), s, kParkGreen); }
    solidAt(g.d, f, 0, .95f, 0, .8f, .95f, .06f, Surface::Metal);
}
}}} // namespace pm::queenspart::qpark
