// look.h - a picture of a finished tree without the game: a man's eye view, sun with a
// shadow map, light through the leaves, the turn of the year as tree.hlsl does it.
//   city_trees_gen <dir> -look [plane|elm|locust|oak|pear|ginkgo|all] [-turn t] [-bare b] [-lod n]
// Slow and simple; it is for judging shape while a species is being changed.
#pragma once
#include "impostor.h"

struct LookAt { Vec3 eye, at; float fov = 50; int w = 640, h = 860; float turn = 0, bare = 0; int lod = 0; };

// The same rule as leafTurn()/leafGone() of tree.hlsl.
static Vec3 leafPaint(const float* c, TreeKind kind, float id, float card, float crown, float turn) {
    Vec3 green(toLin(c[0]), toLin(c[1]), toLin(c[2])); if (id < .03f || turn <= 0) return green;
    const float lum = dot(green, Vec3(.30f, .59f, .11f)) / treeFall(kind).green, p = 3 * turn + sst(0, .2f, turn) * ((id - .5f) * 1.5f + (card - .5f) * 1.9f + (crown - .7f) * 1.1f); const TreeFall& f = treeFall(kind);
    Vec3 q = mixv(mixv(f.early, f.main, saturate(p - 1)), f.late, saturate(p - 2)); return mixv(green, q * clampf(lum, .35f, 1.8f), saturate(p));
}
static bool leafGone(float id, float card, float bare) { return bare > 0 && id > .03f && fr(id * 7.31f + card) < 1 - (1 - bare) / (1 - .6f * bare * bare); }

struct LookBuf { int w, h; std::vector<float> z; Img c; LookBuf(int W, int H) : w(W), h(H), z((size_t)W * H, 1e9f), c(W, H, 3) {} };
template <class Proj, class Shade> static void lookRaster(const Part& P, bool leaf, const ImpTex& T, LookBuf& B, const LookAt& L, Proj proj, Shade shade) {
    const int bands = 16; par(bands, [&](int band) {
        const int yb0 = B.h * band / bands, yb1 = B.h * (band + 1) / bands;
        for (size_t t = 0; t + 2 < P.i.size(); t += 3) {
            const GV* v[3] = { &P.v[P.i[t]], &P.v[P.i[t + 1]], &P.v[P.i[t + 2]] }; Vec3 s[3]; bool in = true; for (int k = 0; k < 3; ++k) { s[k] = proj(Vec3(v[k]->pos[0], v[k]->pos[1], v[k]->pos[2])); if (s[k].z < .05f) in = false; } if (!in) continue;
            if (leaf && v[0]->b[2] != 255 && L.bare > 0 && v[0]->b[0] / 255.f < .6f * L.bare * L.bare) continue;
            const float det = (s[1].x - s[0].x) * (s[2].y - s[0].y) - (s[2].x - s[0].x) * (s[1].y - s[0].y); if (std::fabs(det) < 1e-9f) continue;
            const int x0 = std::max(0, (int)std::floor(std::min(s[0].x, std::min(s[1].x, s[2].x)))), x1 = std::min(B.w - 1, (int)std::ceil(std::max(s[0].x, std::max(s[1].x, s[2].x)))), y0 = std::max(yb0, (int)std::floor(std::min(s[0].y, std::min(s[1].y, s[2].y)))), y1 = std::min(yb1 - 1, (int)std::ceil(std::max(s[0].y, std::max(s[1].y, s[2].y))));
            for (int py = y0; py <= y1; ++py) for (int px = x0; px <= x1; ++px) {
                const float X = px + .5f, Y = py + .5f; float b1 = ((X - s[0].x) * (s[2].y - s[0].y) - (s[2].x - s[0].x) * (Y - s[0].y)) / det, b2 = ((s[1].x - s[0].x) * (Y - s[0].y) - (X - s[0].x) * (s[1].y - s[0].y)) / det, b0 = 1 - b1 - b2; if (b0 < 0 || b1 < 0 || b2 < 0) continue;
                const float zz = 1 / (b0 / s[0].z + b1 / s[1].z + b2 / s[2].z); const size_t o = (size_t)py * B.w + px; if (zz >= B.z[o]) continue; b0 *= zz / s[0].z; b1 *= zz / s[1].z; b2 *= zz / s[2].z;
                const float u = v[0]->uv[0] * b0 + v[1]->uv[0] * b1 + v[2]->uv[0] * b2, w = v[0]->uv[1] * b0 + v[1]->uv[1] * b1 + v[2]->uv[1] * b2; const int sl = v[0]->a[0]; const Img& tc = leaf ? (*T.lc)[sl] : (*T.bc)[sl]; const Img& td = leaf ? (*T.ld)[sl] : (*T.bd)[sl];
                const int tx = leaf ? (int)clampf(u * tc.w, 0, tc.w - 1.f) : wrapi((int)std::floor(u * tc.w), tc.w), ty = leaf ? (int)clampf(w * tc.h, 0, tc.h - 1.f) : wrapi((int)std::floor(w * tc.h), tc.h); const float* c = tc.px(tx, ty); if (leaf && c[3] < .5f) continue; const float* d = td.px(tx, ty);
                if (leaf && v[0]->b[2] != 255 && leafGone(d[3], v[0]->b[0] / 255.f, L.bare)) continue;
                B.z[o] = zz; shade(o, *v[0], *v[1], *v[2], b0, b1, b2, c, d);
            }
        }
    });
}
static Img lookTree(const MeshB& M, const ImpTex& T, const LookAt& L, const Vec3& toSun = normalize(Vec3(.62f, .66f, .42f))) {
    const int SS = 2; LookBuf B(L.w * SS, L.h * SS), S(1400, 1400); const Vec3 f = normalize(L.at - L.eye), r = normalize(cross(Vec3(0, 1, 0), f)), up = cross(f, r); const float k = B.h * .5f / std::tan(L.fov * kPi / 360); const TreeKind kind = kindOfGroup(M.group);
    const Vec3 sr = normalize(cross(Vec3(0, 1, 0), toSun)), su = cross(toSun, sr); const float R = std::max(M.height * .62f, M.radius) * 1.15f; const Vec3 mid(0, M.height * .5f, 0); const float ks = S.w * .5f / R;
    auto sunView = [&](const Vec3& p) { const Vec3 q = p - mid; return Vec3(S.w * .5f + dot(q, sr) * ks, S.h * .5f - dot(q, su) * ks, 40 - dot(q, toSun)); };
    auto none = [](size_t, const GV&, const GV&, const GV&, float, float, float, const float*, const float*) {};
    lookRaster(M.bark[L.lod], false, T, S, L, sunView, none); lookRaster(M.leaf[L.lod], true, T, S, L, sunView, none);
    auto lit = [&](const Vec3& p) { const Vec3 q = sunView(p); float s = 0; for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) { const int x = (int)q.x + i * 2, y = (int)q.y + j * 2; s += x < 0 || y < 0 || x >= S.w || y >= S.h || S.z[(size_t)y * S.w + x] > q.z - .10f ? 1.f : 0.f; } return s / 9; };
    const Vec3 sun(3.1f, 2.85f, 2.4f), skyC(.42f, .55f, .80f), earth(.20f, .18f, .15f);
    for (int y = 0; y < B.h; ++y) for (int x = 0; x < B.w; ++x) {        // sky and ground
        Vec3 d = normalize(f * k + r * (x + .5f - B.w * .5f) - up * (y + .5f - B.h * .5f)); float* o = B.c.px(x, y); Vec3 c = mixv(Vec3(.80f, .86f, .95f), Vec3(.28f, .46f, .85f), saturate(d.y * 1.4f));
        if (d.y < -.001f) { const Vec3 p = L.eye - d * (L.eye.y / d.y); c = Vec3(.23f, .225f, .22f) * (.35f + .9f * lit(p + Vec3(0, .02f, 0))); B.z[(size_t)y * B.w + x] = std::min(400.f, dot(p - L.eye, f)); } o[0] = c.x; o[1] = c.y; o[2] = c.z;
    }
    auto view = [&](const Vec3& p) { const Vec3 q = p - L.eye; const float z = dot(q, f); return Vec3(B.w * .5f + dot(q, r) * k / std::max(z, .01f), B.h * .5f - dot(q, up) * k / std::max(z, .01f), z); };
    for (int pass = 0; pass < 2; ++pass) lookRaster(pass ? M.leaf[L.lod] : M.bark[L.lod], pass == 1, T, B, L, view, [&](size_t o, const GV& a, const GV& b, const GV& c, float w0, float w1, float w2, const float* tex, const float* dat) {
        auto n8 = [&](int q) { return (a.nrm[q] * w0 + b.nrm[q] * w1 + c.nrm[q] * w2) / 127.f; }; Vec3 n = normalizeSafe(Vec3(n8(0), n8(1), n8(2)), Vec3(0, 1, 0)); const float ao = saturate(n8(3)); const Vec3 p(a.pos[0] * w0 + b.pos[0] * w1 + c.pos[0] * w2, a.pos[1] * w0 + b.pos[1] * w1 + c.pos[1] * w2, a.pos[2] * w0 + b.pos[2] * w1 + c.pos[2] * w2), eye = normalize(L.eye - p);
        const bool still = a.b[2] == 255; Vec3 col = pass && !still ? leafPaint(tex, kind, dat[3], a.b[0] / 255.f, a.b[3] / 255.f, L.turn) : Vec3(toLin(tex[0]), toLin(tex[1]), toLin(tex[2])); if (pass && still && a.a[0] == sLitter) { const TreeFall& q = treeFall(kind); col = col * mixv(q.main, q.late, a.b[1] / 255.f) * 3.6f; }
        const float sh = lit(p + n * .04f), nl = dot(n, toSun); Vec3 light = (skyC * (.5f + .5f * n.y) + earth * (.5f - .5f * n.y)) * ao; float through = 0; if (pass) through = dat[1] * .75f * saturate(.35f - .65f * dot(eye, toSun)) + dat[1] * .30f; light += sun * (sh * (pass ? saturate(.15f + .85f * nl) * .8f : saturate(nl)));
        Vec3 res = col * light; if (pass) res += Vec3(col.x * 1.25f, col.y * 1.15f, col.z * .5f) * sun * (through * sh); float* q = &B.c.d[o * 3]; q[0] = res.x; q[1] = res.y; q[2] = res.z;
    });
    Img out(L.w, L.h, 3); for (int y = 0; y < L.h; ++y) for (int x = 0; x < L.w; ++x) for (int c = 0; c < 3; ++c) { float s = 0; for (int j = 0; j < SS; ++j) for (int i = 0; i < SS; ++i) s += B.c.px(x * SS + i, y * SS + j)[c]; s = s / (SS * SS) * .95f; out.px(x, y)[c] = toSrgb(saturate(s * (2.51f * s + .03f) / (s * (2.43f * s + .59f) + .14f))); } return out;
}
// Pictures side by side.
static Img lookSheet(const std::vector<Img>& v) { int w = 0, h = 0; for (const Img& i : v) { w += i.w; h = std::max(h, i.h); } Img o(w, h, 3); int x0 = 0; for (const Img& i : v) { for (int y = 0; y < i.h; ++y) for (int x = 0; x < i.w; ++x) for (int c = 0; c < 3; ++c) o.px(x0 + x, y)[c] = i.px(x, y)[c]; x0 += i.w; } return o; }
