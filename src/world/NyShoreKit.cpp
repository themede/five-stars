// NyShoreKit.cpp - see NyShoreKit.h.
#include "NyShoreMove.h"

namespace pm {
namespace nyshore {
std::vector<Bulb>& bulbs() {
    static std::vector<Bulb> all;
    return all;
}

void pebble(SimpleMeshData& m, const Vec3& c, const Vec3& half, const Vec3& col, int rings, int sides) {
    SimpleMeshData one;
    ball(one, Vec3(), half, col, rings, sides);
    const float least = std::min({ half.x, half.y, half.z }), most = std::max({ half.x, half.y, half.z });
    if (least > .35f * most) {
        append(m, one, pose(c, 0));
        return;
    }
    // So flat that a corner's own normal can look away from its face: every face gets its own.
    for (size_t i = 0; i + 2 < one.idx.size(); i += 3) {
        const Vec3 a = one.verts[one.idx[i]].pos, b = one.verts[one.idx[i + 1]].pos, d = one.verts[one.idx[i + 2]].pos, n = cross(b - a, d - a);
        if (length(n) > 2e-7f) tri(m, n, c + a, c + b, c + d, col);
    }
}
void Hand::orb(S s, float x, float y, float z, float hx, float hy, float hz, const Vec3& c, int rings, int sides) {
    SimpleMeshData one;
    pebble(one, Vec3(), Vec3(hx, hy, hz), c, rings, sides);
    Mat4 m = Mat4::identity();
    const Vec3 row[4] = { f.r, kUp, f.f, f.p(x, y, z) };
    for (int i = 0; i < 4; ++i) {
        m.m[i][0] = row[i].x;
        m.m[i][1] = row[i].y;
        m.m[i][2] = row[i].z;
    }
    append(of(s), one, m);
}
void Hand::cloth(S s, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col) {
    const Vec3 A = f.p(a.x, a.y, a.z), B = f.p(b.x, b.y, b.z), C = f.p(c.x, c.y, c.z), D = f.p(d.x, d.y, d.z);
    const Vec3 n = normalizeSafe(cross(B - A, C - A), kUp);
    facing(of(s), n, A, B, C, D, col);
    facing(of(s), -n, A, B, C, D, col * .8f);
}
void Hand::string(const Vec3& a, const Vec3& b, float every, int tint, int from) {
    const int n = std::max(1, (int)std::lround(length(b - a) / every));
    for (int i = 0; i <= n; ++i) {
        const Vec3 p = lerp(a, b, (float)i / (float)n);
        bulb(p.x, p.y, p.z, from + i, tint);
    }
}
void Hand::lamp(float x, float y, float z, const Vec3& c, float power, float range, bool always, float outer) {
    CityLamp l;
    l.pos = f.p(x, y, z);
    l.color = c;
    l.intensity = power;
    l.range = range;
    l.outerDeg = outer;
    l.always = always;
    m_s->out.lamps.push_back(l);
}
void Hand::globe(float x, float y, float z, float r, const Vec3& c, float power, float range, bool always) {
    ball(glow(), f.p(x, y, z), Vec3(r, r, r), c * .85f, 5, 8);
    if (power > 0) lamp(x, y - r - .06f, z, c, power, range, always);
}
void Hand::place(NyUse use, float x, float y, float z, float radius, float turn, const char* name, int id) {
    NyPlace p;
    p.use = use;
    p.pos = f.p(x, y, z);
    p.radius = radius;
    p.yaw = std::remainder(f.yaw() + turn, TWO_PI);
    p.id = id;
    strncpy_s(p.name, name, sizeof(p.name) - 1);
    m_s->out.places.push_back(p);
}

void Hand::board(const char* s, float x, float y, float z, float hx, float hy, const Vec3& ground, const Vec3& letters, int tint, float high) {
    box(S::Metal, x, y, z, hx, hy, .06f, ground);
    for (float k : { -1.0f, 1.0f }) {
        box(S::GoldLeaf, x, y + k * (hy + .05f), z + .02f, hx + .10f, .05f, .10f, hue::gold);
        box(S::GoldLeaf, x + k * (hx + .05f), y, z + .02f, .05f, hy, .10f, hue::gold);
    }
    if (high <= 0) high = std::min(1.25f * hy, 1.75f * hx / std::max(textWidth(s, 1.0f), .2f));
    neon(s, x, y - .5f * high, z + .11f, high, letters);
    const float every = std::max(.24f, hx / 12);
    string(Vec3(x - hx, y + hy + .05f, z + .15f), Vec3(x + hx, y + hy + .05f, z + .15f), every, tint);
    string(Vec3(x + hx, y - hy - .05f, z + .15f), Vec3(x - hx, y - hy - .05f, z + .15f), every, tint);
}
void Hand::awning(float x0, float x1, float y0, float y1, float z, float deep, const Vec3& a, const Vec3& b) {
    const int n = std::max(3, (int)std::lround((x1 - x0) / .55f) | 1);
    for (int i = 0; i < n; ++i) {
        const float l = lerpf(x0, x1, (float)i / (float)n), r = lerpf(x0, x1, (float)(i + 1) / (float)n), m = .5f * (l + r);
        const Vec3 c = i & 1 ? b : a;
        cloth(S::Plaster, Vec3(l, y0, z), Vec3(r, y0, z), Vec3(r, y1, z + deep), Vec3(l, y1, z + deep), c);
        cloth(S::Plaster, Vec3(l, y1, z + deep), Vec3(r, y1, z + deep), Vec3(r - .06f, y1 - .17f, z + deep), Vec3(l + .06f, y1 - .17f, z + deep), c);
        pm::nymesh::tri(of(S::Plaster), f.f, f.p(l + .06f, y1 - .17f, z + deep), f.p(r - .06f, y1 - .17f, z + deep), f.p(m, y1 - .25f, z + deep), c);
    }
    for (float x : { x0, x1 }) bar(S::Brushed, Vec3(x, y1, z + deep), Vec3(x, y1 - .1f, z), .02f, hue::steel);
}
void Hand::fence(float x0, float z0, float x1, float z1, float high, const Vec3& c, int kind) {
    const Vec3 a(x0, 0, z0), b(x1, 0, z1), d = b - a;
    const float len = length(d);
    if (len < .1f) return;
    if (kind == 0) {    // pickets
        const Vec3 u = d * (1 / len);
        for (float y : { .25f * high, .75f * high }) bar(S::Wood, a + kUp * y, b + kUp * y, .03f, c * .85f);
        for (float s = .1f; s < len; s += .23f) {
            const Vec3 q = f.p(a.x + u.x * s, 0, a.z + u.z * s), w = f.d(u.x, 0, u.z) * .06f, n = cross(kUp, normalize(w));
            for (float k : { 1.0f, -1.0f }) {
                facing(of(S::Wood), n * k, q - w + n * (k * .035f), q + w + n * (k * .035f), q + w + n * (k * .035f) + kUp * (high - .1f),
                    q - w + n * (k * .035f) + kUp * (high - .1f), c * (k > 0 ? 1.0f : .88f));
                nymesh::tri(of(S::Wood), n * k, q - w + n * (k * .035f) + kUp * (high - .1f), q + w + n * (k * .035f) + kUp * (high - .1f),
                    q + n * (k * .035f) + kUp * high, c * (k > 0 ? 1.0f : .88f));
            }
        }
    } else if (kind == 1) railing(of(S::Metal), f.p(x0, 0, z0), f.p(x1, 0, z1), high, 1.9f, c, 2, .024f);    // pipe rail
    else {                                                                                                   // iron, close
        railing(of(S::Metal), f.p(x0, 0, z0), f.p(x1, 0, z1), high, 2.4f, c, 2, .03f);
        const int n = (int)(len / .16f);
        for (int i = 1; i < n; ++i) {
            const Vec3 q = lerp(a, b, (float)i / (float)n);
            bar(S::Metal, q + kUp * .1f, q + kUp * (high + .08f), .011f, c);
        }
    }
    solid(.5f * (x0 + x1), .5f * high, .5f * (z0 + z1), .5f * std::fabs(x1 - x0) + .05f, .5f * high, .5f * std::fabs(z1 - z0) + .05f,
        kind ? Surface::Metal : Surface::Wood);
}
void Hand::counter(float x, float z, float half, float deep, const Vec3& c, const Vec3& top) {
    box(S::Wood, x, .5f, z, half, .5f, deep, c);
    box(S::Wood, x, 1.03f, z, half + .06f, .035f, deep + .08f, top);
    const int n = std::max(1, (int)(half / .55f));
    for (int i = 0; i < n; ++i) {
        const float w = half / (float)n;
        box(S::Wood, x - half + w * (float)(2 * i + 1), .52f, z + deep + .012f, w * .8f, .34f, .014f, c * 1.18f);
    }
    solid(x, .53f, z, half + .04f, .53f, deep + .05f);
}
void Hand::gable(S s, float x, float y, float z, float hx, float hz, float rise, float over, const Vec3& c, S wallSkin, const Vec3& w) {
    const float slope = rise / hz, t = .12f;
    for (float k : { -1.0f, 1.0f }) {
        const float e = k * (hz + over), ey = y - slope * over, X = hx + over;
        facing(of(s), kUp + f.f * (k * slope), f.p(x - X, ey + t, z + e), f.p(x + X, ey + t, z + e), f.p(x + X, y + rise + t, z),
            f.p(x - X, y + rise + t, z), c);
        facing(of(S::Wood), -kUp - f.f * (k * slope), f.p(x - X, ey, z + e), f.p(x + X, ey, z + e), f.p(x + X, y + rise, z), f.p(x - X, y + rise, z),
            hue::white * .6f);
        facing(of(S::Wood), f.f * k, f.p(x - X, ey, z + e), f.p(x + X, ey, z + e), f.p(x + X, ey + t, z + e), f.p(x - X, ey + t, z + e),
            hue::white * .85f);
        for (float q : { -1.0f, 1.0f })
            facing(of(S::Wood), f.r * q, f.p(x + q * X, ey, z + e), f.p(x + q * X, y + rise, z), f.p(x + q * X, y + rise + t, z),
                f.p(x + q * X, ey + t, z + e), hue::white * .85f);
        nymesh::tri(of(wallSkin), f.r * k, f.p(x + k * hx, y, z - hz), f.p(x + k * hx, y, z + hz), f.p(x + k * hx, y + rise, z), w);
    }
}
void Hand::hip(S s, float x, float y, float z, float hx, float hz, float rise, float over, const Vec3& c) {
    const float X = hx + over, Z = hz + over, low = y - rise * over / std::min(hx, hz), run = std::fabs(X - Z);
    const bool wide = X >= Z;
    const Vec3 v[4] = { f.p(x - X, low, z - Z), f.p(x + X, low, z - Z), f.p(x + X, low, z + Z), f.p(x - X, low, z + Z) };
    const Vec3 a = wide ? f.p(x - run, y + rise, z) : f.p(x, y + rise, z - run), b = wide ? f.p(x + run, y + rise, z) : f.p(x, y + rise, z + run);
    auto side = [&](const Vec3& out, const Vec3& p, const Vec3& q, const Vec3& r, const Vec3& t) {
        if (length(r - t) < .05f) nymesh::tri(of(s), out, p, q, r, c);
        else facing(of(s), out, p, q, r, t, c);
    };
    side(kUp - f.f, v[0], v[1], wide ? b : a, a);
    side(kUp + f.f, v[3], v[2], b, wide ? a : b);
    side(kUp - f.r, v[0], v[3], wide ? a : b, a);
    side(kUp + f.r, v[1], v[2], b, wide ? b : a);
    facing(of(S::SignBoard), -kUp, v[0], v[1], v[2], v[3], hue::white * .55f);
}
void Hand::tent(float x, float y, float z, float r, float skirt, float rise, int n, const Vec3& a, const Vec3& b) {
    for (int i = 0; i < n; ++i) {
        const float p = TWO_PI * (float)i / (float)n, q = TWO_PI * (float)(i + 1) / (float)n;
        const Vec3 u(std::sin(p) * r, 0, std::cos(p) * r), v(std::sin(q) * r, 0, std::cos(q) * r), at(x, y, z), c = at + kUp * rise;
        const Vec3 col = i & 1 ? b : a;
        // Hung a little between rim and peak, as cloth is.
        const Vec3 um = at + u * .45f + kUp * (rise * .42f), vm = at + v * .45f + kUp * (rise * .42f);
        cloth(S::Plaster, at + u, at + v, vm, um, col);
        const Vec3 A = f.p(um.x, um.y, um.z), B = f.p(vm.x, vm.y, vm.z), C = f.p(c.x, c.y, c.z);
        nymesh::tri(of(S::Plaster), kUp, A, B, C, col);
        nymesh::tri(of(S::Plaster), -kUp, A, B, C, col * .7f);
        if (skirt > 0) cloth(S::Plaster, at + u, at + v, at + v - kUp * skirt, at + u - kUp * skirt, col);
    }
}
void Hand::flag(float x, float y, float z, float high, const Vec3& c, int kind) {
    pole(S::Metal, Vec3(x, y, z), Vec3(x, y + high, z), .025f, hue::white, 5);
    turned(S::GoldLeaf, x, y + high, z, { { .06f, 0 }, { .06f, .06f }, { 0, .12f } }, hue::gold, 6);
    const float w = kind ? .9f : 1.3f, h = .55f;
    for (int i = 0; i < 3; ++i) {
        const float a = (float)i / 3, b = (float)(i + 1) / 3, za = .16f * std::sin(a * 4.2f), zb = .16f * std::sin(b * 4.2f), ha = kind ? 1 - a : 1,
                    hb = kind ? 1 - b : 1;
        if (hb > .01f)
            cloth(S::Plaster, Vec3(x + w * a, y + high - .05f, z + za), Vec3(x + w * b, y + high - .05f, z + zb),
                Vec3(x + w * b, y + high - .05f - h * hb, z + zb), Vec3(x + w * a, y + high - .05f - h * ha, z + za), i & 1 ? hue::cream : c);
        else
            for (float k : { 1.0f, -1.0f })
                nymesh::tri(of(S::Plaster), f.f * k, f.p(x + w * a, y + high - .05f, z + za), f.p(x + w * a, y + high - .05f - h * ha, z + za),
                    f.p(x + w * b, y + high - .05f, z + zb), c);
    }
}
void Hand::stool(float x, float z, const Vec3& c, float y) {
    turned(S::Brushed, x, y, z, { { .19f, 0 }, { .19f, .03f }, { .04f, .06f }, { .035f, .66f }, { .17f, .70f } }, hue::steel, 8);
    turned(S::Plaster, x, y, z, { { .18f, .70f }, { .19f, .75f }, { .15f, .79f }, { 0, .79f } }, c, 8);
    solid(x, y + .38f, z, .15f, .38f, .15f, Surface::Metal);
}
void Hand::table(float x, float z, const Vec3& c, bool shade, const Vec3& cloth1, float y) {
    turned(S::Metal, x, y, z, { { .28f, 0 }, { .28f, .03f }, { .05f, .07f }, { .045f, .70f }, { .52f, .72f }, { .54f, .75f }, { 0, .75f } }, c, 10);
    solid(x, y + .37f, z, .42f, .37f, .42f, Surface::Metal);
    for (int i = 0; i < 3; ++i) {
        const float a = TWO_PI * (float)i / 3 + x;
        const Frame k = f.to(x + .82f * std::sin(a), y, z + .82f * std::cos(a), a + PI);
        Hand h(*m_s, *m_on, k);
        h.m_home = m_home;
        h.box(S::Wood, 0, .45f, 0, .20f, .02f, .20f, cloth1 * .9f);
        h.box(S::Wood, 0, .72f, -.20f, .19f, .10f, .015f, cloth1 * .9f);
        for (float u : { -.17f, .17f }) {
            h.bar(S::Brushed, Vec3(u, 0, .17f), Vec3(u, .45f, .17f), .011f, hue::steel);
            h.bar(S::Brushed, Vec3(u, 0, -.19f), Vec3(u, .84f, -.21f), .011f, hue::steel);
        }
    }
    if (!shade) return;
    pole(S::Metal, Vec3(x, y + .7f, z), Vec3(x, y + 2.5f, z), .02f, hue::white, 5);
    tent(x, y + 2.1f, z, 1.35f, .16f, .5f, 8, cloth1, hue::white);
}
void Hand::bin(float x, float z, const Vec3& c, float y) {
    turned(S::Metal, x, y, z,
        { { .25f, 0 }, { .29f, .08f }, { .29f, .82f }, { .31f, .86f }, { .22f, .96f }, { .13f, 1.0f }, { .13f, .9f }, { 0, .9f } }, c, 10);
    solid(x, y + .5f, z, .27f, .5f, .27f, Surface::Metal);
}
void Hand::tree(float x, float z, float high) {
    m_s->out.trees.push_back({ f.p(x, 0, z), high, .30f * high, (int)(f.p(x, 0, z).x * 7) & 1023 });
    turned(S::Stone, x, 0, z, { { .85f, 0 }, { .85f, .42f }, { .72f, .42f }, { .72f, .34f }, { 0, .34f } }, hue::stone, 8);
    solid(x, .21f, z, .7f, .21f, .7f, Surface::Stone);
}

void shell(Hand& h, const Shell& s) {
    NyDetail& d = h.sheets().out;
    SimpleMeshData& m = h.of(s.skin);
    const Frame& f = h.f;
    const Surface k = s.skin == S::Wood ? Surface::Wood : Surface::Stone;
    const float t = s.thick, H = s.high, w = s.half, D = s.deep;
    // Outside in one colour; a thin skin inside in the other, so that a room is not its street.
    nykit::wall(d, m, f.p(-w, 0, -.5f * t), f.r, 2 * w, H, t, s.front, s.out, k);
    nykit::wall(d, m, f.p(-w, 0, -D + .5f * t), f.r, 2 * w, H, t, s.back, s.out, k);
    nykit::wall(d, m, f.p(-w + .5f * t, 0, -t), -f.f, D - 2 * t, H, t, s.left, s.out, k);
    nykit::wall(d, m, f.p(w - .5f * t, 0, -t), -f.f, D - 2 * t, H, t, s.right, s.out, k);
    const float in = .012f;
    auto lining = [&](const Vec3& from, const Vec3& along, const Vec3& out, float len, const std::vector<Hole>& holes, float skip) {
        auto one = [&](float a, float b, float y0, float y1) {
            if (b - a > .02f && y1 - y0 > .02f)
                facing(
                    m, out, from + along * a + kUp * y0, from + along * b + kUp * y0, from + along * b + kUp * y1, from + along * a + kUp * y1, s.in);
        };
        float x = 0;
        for (const Hole& o : holes) {
            const float a = clampf(o.x0 - skip, 0, len), b = clampf(o.x1 - skip, 0, len);
            one(x, a, .01f, H - .02f);
            one(a, b, .01f, o.y0);
            one(a, b, o.y1, H - .02f);
            x = b;
        }
        one(x, len, .01f, H - .02f);
    };
    lining(f.p(-w + t, 0, -t - in), f.r, -f.f, 2 * (w - t), s.front, t);
    lining(f.p(-w + t, 0, -D + t + in), f.r, f.f, 2 * (w - t), s.back, t);
    lining(f.p(-w + t + in, 0, -t), -f.f, f.r, D - 2 * t, s.left, 0);
    lining(f.p(w - t - in, 0, -t), -f.f, -f.r, D - 2 * t, s.right, 0);
    h.floor(S::Pavement, -w + .5f * t, -D + .5f * t, w - .5f * t, -.5f * t, .02f, s.floor);
    if (s.lid) {
        h.floor(S::Asphalt, -w + .5f * t, -D + .5f * t, w - .5f * t, -.5f * t, H - .18f, s.roof * 4);
        h.ceiling(S::Plaster, -w + t, -D + t, w - t, -t, H - .42f, hue::white * .8f);
        d.solid(f.p(0, H - .3f, -.5f * D), f.half(w - .5f * t, .12f, .5f * D - .5f * t), Surface::Stone);
        for (float y : { H }) {    // a coping
            h.box(S::Stone, 0, y + .06f, -.5f * t, w + .08f, .06f, .5f * t + .08f, s.out * .8f);
            h.box(S::Stone, 0, y + .06f, -D + .5f * t, w + .08f, .06f, .5f * t + .08f, s.out * .8f);
            for (float q : { -1.0f, 1.0f })
                h.box(S::Stone, q * (w - .5f * t), y + .06f, -.5f * D, .5f * t + .08f, .06f, .5f * D - t - .08f, s.out * .8f);
        }
        const Vec3 a = f.p(-w + t, 0, -D + t), b = f.p(w - t, 0, -t);
        NyRoom r;
        r.lo = minV(a, b);
        r.hi = maxV(a, b) + kUp * (H - .4f);
        r.ambient = s.ambient;
        r.muffle = s.muffle;
        strncpy_s(r.name, s.name, sizeof(r.name) - 1);
        d.rooms.push_back(r);
    }
}

void doll(NyPart& p, const Mat4& at, const Vec3& shirt, const Vec3& legs, const Vec3& skin, const Vec3& hair, bool sits, float armsUp) {
    // The origin is between the hips.
    SimpleMeshData m;
    ball(m, Vec3(0, .33f, -.02f), Vec3(.20f, .30f, .13f), shirt, 4, 7);
    rod(m, Vec3(0, .55f, 0), Vec3(0, .68f, .01f), .055f, .05f, skin, 5);
    ball(m, Vec3(0, .77f, .02f), Vec3(.088f, .115f, .10f), skin, 4, 7);
    ball(m, Vec3(0, .815f, -.012f), Vec3(.098f, .095f, .105f), hair, 4, 7);
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 sh(s * .20f, .52f, -.01f), hand = lerp(Vec3(s * .17f, .22f, .40f), Vec3(s * .33f, 1.12f, .10f), armsUp),
                                              el = lerp(Vec3(s * .27f, .27f, .08f), Vec3(s * .32f, .80f, .10f), armsUp);
        rod(m, sh, el, .05f, .042f, shirt, 5);
        rod(m, el, hand, .038f, .032f, skin, 5);
        if (sits) {
            rod(m, Vec3(s * .09f, .02f, 0), Vec3(s * .11f, .04f, .44f), .085f, .062f, legs, 5);
            rod(m, Vec3(s * .11f, .04f, .42f), Vec3(s * .11f, -.40f, .46f), .058f, .045f, legs, 5);
        } else {
            rod(m, Vec3(s * .09f, .06f, 0), Vec3(s * .10f, -.42f, .02f), .085f, .062f, legs, 5);
            rod(m, Vec3(s * .10f, -.40f, .02f), Vec3(s * .11f, -.86f, -.01f), .06f, .045f, legs, 5);
        }
    }
    append(p.of(S::Plaster), m, at);
}
NyPart dolls(const std::vector<Vec3>& hips, uint32_t seed, float armsUp, bool faceBack) {
    static const Vec3 skins[4] = { { .58f, .40f, .30f }, { .44f, .29f, .21f }, { .28f, .17f, .12f }, { .62f, .46f, .36f } },
                      hairs[4] = { { .05f, .035f, .025f }, { .22f, .12f, .05f }, { .46f, .32f, .14f }, { .30f, .28f, .26f } };
    NyPart p;
    seed = seed * 7919u + 17u;
    for (int i = 0; i < 5; ++i) rnd(seed);
    for (const Vec3& h : hips) {
        const Vec3 s = paintOf(dice(seed, 10)), l = dice(seed, 2) ? hue::navy * 1.5f : hue::sand * .6f, k = skins[dice(seed, 4)],
                   o = hairs[dice(seed, 4)];
        doll(p, pose(h, faceBack ? PI : 0.0f, 0, 0, pick(seed, .90f, 1.02f)), s, l, k, o, true, clampf(armsUp + pick(seed, -.3f, .2f), 0, 1));
    }
    return p;
}

Mat4 turned(const Vec3& at, float yaw) { return pose(at, yaw); }
Mat4 nodded(const Vec3& at, float yaw, float pitch) { return pose(at, yaw, pitch); }
Mat4 rolled(const Vec3& at, float yaw, float roll) { return pose(at, yaw, 0, roll); }
Mat4 sized(Mat4 m, float x, float y, float z) {
    const float k[3] = { x, y, z };
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) m.m[i][j] *= k[i];
    return m;
}
}    // namespace nyshore
}    // namespace pm
