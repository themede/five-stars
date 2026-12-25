// head.h - a man's head made from anatomy alone: no earlier head, no face
// generator, no borrowed mesh. The skull, the face's bones and soft parts,
// the lids round real eyeballs, the nose from its cartilages, the lips and
// the ear's relief are signed distance fields in centimetres, measured from
// an adult man (head 22.8 cm from crown to chin, 15.2 cm wide, 19.6 cm
// long; eyes 6.4 cm apart; nose 5.4 cm long; mouth 5.3 cm wide).
//
// Head space: centimetres from H0 (world 0, 1.690, 0) - the height of the
// pupils, midway between them. x to the side (the head is mirrored in x),
// y up, z forward (the face looks along +z). field(q) < 0 inside.
#pragma once
#include "../../core/forge.h"
#include "../../core/field.h"

namespace hu {

static const Vec3 H0(0, 1.690f, 0);
inline Vec3 toHead(const Vec3& P) { return (P - H0)*100.f; }
inline Vec3 toWorld(const Vec3& q) { return H0 + q*.01f; }

// the eyes: centre, radius of the white, the cornea's sphere and how far it stands out
static const Vec3 kEyeC(3.2f, 0.f, 8.55f);
static const float kEyeR = 1.20f, kCorneaR = .78f, kCorneaOff = .66f;
inline Vec3 eyeCentre(int side) { return Vec3(side ? kEyeC.x : -kEyeC.x, kEyeC.y, kEyeC.z); }

// ------------------------------------------------------------ primitives ---
inline float sgnf(float x) { return x > 0 ? 1.f : x < 0 ? -1.f : 0.f; }
inline float sdEll(const Vec3& p, const Vec3& r) {
    float k0 = length(Vec3(p.x/r.x, p.y/r.y, p.z/r.z)), k1 = length(Vec3(p.x/(r.x*r.x), p.y/(r.y*r.y), p.z/(r.z*r.z)));
    return k1 > 1e-9f ? k0*(k0 - 1)/k1 : -std::min(r.x, std::min(r.y, r.z));
}
inline float sdRoundCone(const Vec3& p, const Vec3& a, const Vec3& b, float r1, float r2) {
    Vec3 ba = b - a; float l2 = dot(ba, ba), rr = r1 - r2, a2 = l2 - rr*rr, il2 = 1.f/l2;
    Vec3 pa = p - a; float y = dot(pa, ba), z = y - l2;
    Vec3 xv = pa*l2 - ba*y; float x2 = dot(xv, xv), y2 = y*y*l2, z2 = z*z*l2;
    float k = sgnf(rr)*rr*rr*x2;
    if (sgnf(z)*a2*z2 > k) return std::sqrt(x2 + z2)*il2 - r2;
    if (sgnf(y)*a2*y2 < k) return std::sqrt(x2 + y2)*il2 - r1;
    return (std::sqrt(x2*a2*il2) + y*rr)*il2 - r1;
}
// Catmull-Rom through control points, `per` samples a span, ends extended by reflection.
inline std::vector<Vec3> crPath(const std::vector<Vec3>& c, int per, bool closed = false) {
    std::vector<Vec3> o; int n = (int)c.size(); if (n < 2) return c;
    auto at = [&](int i) { if (closed) return c[((i % n) + n) % n]; if (i < 0) return c[0]*2.f - c[1]; if (i >= n) return c[n-1]*2.f - c[n-2]; return c[i]; };
    int spans = closed ? n : n - 1;
    for (int i = 0; i < spans; ++i) for (int k = 0; k < per; ++k) {
        float t = (float)k/per; Vec3 a = at(i-1), b = at(i), d = at(i+1), e = at(i+2);
        o.push_back(Vec3(Loft::cr(a.x,b.x,d.x,e.x,t), Loft::cr(a.y,b.y,d.y,e.y,t), Loft::cr(a.z,b.z,d.z,e.z,t)));
    }
    if (!closed) o.push_back(c[n-1]);
    return o;
}
// A tube of varying radius through control points; `sy` squashes it in y
// (a lip is taller than it is deep). Far from its box it returns a lower bound.
struct Tube {
    std::vector<Vec3> p; std::vector<float> r; Vec3 lo, hi; float sy = 1;
    void build(const std::vector<Vec3>& c, const std::vector<float>& rc, int per = 6, float squash = 1) {
        sy = squash; std::vector<Vec3> cc = c; for (Vec3& q : cc) q.y /= sy;
        p = crPath(cc, per); std::vector<Vec3> rv; for (float x : rc) rv.push_back(Vec3(x, 0, 0)); std::vector<Vec3> rs = crPath(rv, per);
        r.clear(); for (const Vec3& q : rs) r.push_back(std::max(.02f, q.x));
        lo = Vec3(1e9f,1e9f,1e9f); hi = lo*-1.f; float rm = 0; for (size_t i = 0; i < p.size(); ++i) { lo = minV(lo, p[i]); hi = maxV(hi, p[i]); rm = std::max(rm, r[i]); }
        lo = lo - Vec3(rm, rm, rm); hi = hi + Vec3(rm, rm, rm);
    }
    float d(Vec3 q) const {
        q.y /= sy;
        float bx = std::max(std::max(lo.x - q.x, q.x - hi.x), 0.f), by = std::max(std::max(lo.y - q.y, q.y - hi.y), 0.f), bz = std::max(std::max(lo.z - q.z, q.z - hi.z), 0.f);
        float bd = std::sqrt(bx*bx + by*by + bz*bz); if (bd > 2.5f) return bd*std::min(1.f, sy);
        float best = 1e9f;
        for (size_t i = 0; i + 1 < p.size(); ++i) {
            Vec3 a = p[i], ba = p[i+1] - a; float t = saturate(dot(q - a, ba)/std::max(1e-9f, dot(ba, ba)));
            float dd = length(q - a - ba*t) - lerpf(r[i], r[i+1], t); best = std::min(best, dd);
        }
        return best*std::min(1.f, sy);
    }
};
// Smooth table over y: values interpolated with Catmull-Rom between knots.
template <int N> struct Table {
    std::vector<float> y; std::vector<std::array<float, N>> v;
    std::array<float, N> at(float x) const {
        int n = (int)y.size(); if (x <= y[0]) return v[0]; if (x >= y[n-1]) return v[n-1];
        int i = 0; while (i < n - 2 && x > y[i+1]) ++i;
        float h = y[i+1] - y[i], t = (x - y[i])/h; std::array<float, N> o;
        for (int k = 0; k < N; ++k) {
            float m0 = i > 0 ? (v[i+1][k] - v[i-1][k])/(y[i+1] - y[i-1])*h : v[i+1][k] - v[i][k];
            float m1 = i + 2 < n ? (v[i+2][k] - v[i][k])/(y[i+2] - y[i])*h : v[i+1][k] - v[i][k];
            float t2 = t*t, t3 = t2*t;
            o[k] = (2*t3 - 3*t2 + 1)*v[i][k] + (t3 - 2*t2 + t)*m0 + (-2*t3 + 3*t2)*v[i+1][k] + (t3 - t2)*m1;
        }
        return o;
    }
};
// A horizontal superellipse slice: half width X, widest at z = c, front at zF,
// back at zB, powers nF (front half) and nB. Distance, gradient-normalised.
inline float sliceD(float ax, float z, float X, float c, float zF, float zB, float nF, float nB) {
    float dz = z - c; float A = std::max(.05f, dz > 0 ? zF - c : c - zB), n = dz > 0 ? nF : nB; X = std::max(X, .05f);
    float u = std::max(ax/X, 1e-5f), v = std::max(std::fabs(dz)/A, 1e-5f);
    float pu = std::pow(u, n), pv = std::pow(v, n), s = std::pow(pu + pv, 1.f/n);
    float g = std::pow(s, 1 - n)*std::sqrt(sq(pu/u/X) + sq(pv/v/A));
    return (s - 1)/std::max(g, 1e-4f);
}
// signed distance to a closed polygon in 2D
inline float sdPoly2(const std::vector<Vec3>& P, float x, float y) {
    float d = 1e9f; bool in = false; size_t n = P.size();
    for (size_t i = 0, j = n - 1; i < n; j = i++) {
        float ax = P[j].x, ay = P[j].y, bx = P[i].x, by = P[i].y, ex = bx - ax, ey = by - ay;
        float t = saturate(((x - ax)*ex + (y - ay)*ey)/std::max(1e-9f, ex*ex + ey*ey));
        d = std::min(d, sq(x - ax - ex*t) + sq(y - ay - ey*t));
        if (((ay > y) != (by > y)) && (x < ax + (y - ay)*ex/(by - ay))) in = !in;
    }
    return in ? -std::sqrt(d) : std::sqrt(d);
}
inline float distPath2(const std::vector<Vec3>& P, float x, float y) {
    float d = 1e9f; for (size_t i = 0; i + 1 < P.size(); ++i) { float ex = P[i+1].x - P[i].x, ey = P[i+1].y - P[i].y;
        float t = saturate(((x - P[i].x)*ex + (y - P[i].y)*ey)/std::max(1e-9f, ex*ex + ey*ey)); d = std::min(d, sq(x - P[i].x - ex*t) + sq(y - P[i].y - ey*t)); }
    return std::sqrt(d);
}

// ------------------------------------------------------------------- ear ---
// The ear is a relief over its own plane: a = forward, b = up, w = out from
// the side of the head, from the ear canal's mouth. Its outline, the lateral
// surface (helix, scapha, antihelix and its two crura, the bowl of the concha,
// tragus, antitragus, lobe) and the medial surface that leans off the skull.
struct Ear {
    Vec3 O, ea, eb, ew; std::vector<Vec3> outline, anti, crus;
    void init() {
        O = Vec3(6.85f, -1.0f, -0.9f);
        ew = normalize(Vec3(1, 0, -.12f)); Vec3 up = normalize(Vec3(0, std::cos(.21f), -std::sin(.21f)));
        eb = normalize(up - ew*dot(up, ew)); ea = cross(ew, eb);
        outline = crPath({ Vec3(.55f,2.15f,0), Vec3(.25f,3.15f,0), Vec3(-.55f,3.75f,0), Vec3(-1.55f,3.62f,0), Vec3(-2.3f,2.95f,0), Vec3(-2.72f,1.95f,0), Vec3(-2.85f,.85f,0),
                           Vec3(-2.68f,-.30f,0), Vec3(-2.28f,-1.35f,0), Vec3(-1.80f,-2.20f,0), Vec3(-1.15f,-2.85f,0), Vec3(-.45f,-3.0f,0), Vec3(.10f,-2.62f,0), Vec3(.45f,-1.90f,0),
                           Vec3(.75f,-.70f,0), Vec3(.85f,.75f,0) }, 5, true);
        anti = crPath({ Vec3(-.85f,-1.15f,0), Vec3(-1.45f,-.30f,0), Vec3(-1.80f,.75f,0), Vec3(-1.62f,1.75f,0), Vec3(-1.15f,2.55f,0) }, 5);
        crus = crPath({ Vec3(-1.75f,1.25f,0), Vec3(-1.05f,1.55f,0), Vec3(-.25f,1.62f,0) }, 5);
    }
    // lateral and medial heights at (a, b); cm out from the skull's side
    void heights(float a, float b, float& wL, float& wM, float& in) const {
        in = -sdPoly2(outline, a, b);                                         // depth inside the outline
        float base = .22f + .46f*std::max(0.f, -a) + .05f*std::max(0.f, b - 1.f);   // the ear leans off the head, most at the back rim
        float freeRim = sst(.55f, -.05f, a) * sst(-2.1f, -1.3f, b) + sst(1.9f, 2.6f, b)*sst(.9f, .3f, a)*(1 - sst(-2.1f, -1.3f, b));
        freeRim = saturate(freeRim);
        // helix: the rolled rim, then the scapha's groove inside it
        float hel = .30f*std::exp(-sq((in - .30f)/.22f)) - .22f*std::exp(-sq((in - .78f)/.22f));
        float h = base + hel*freeRim;
        // antihelix and its crura, the crus of the helix crossing into the concha
        float da = distPath2(anti, a, b), dc = distPath2(crus, a, b);
        h += .30f*std::exp(-sq(da/.30f)) + .20f*std::exp(-sq(dc/.24f))*sst(-.4f, .3f, b - 1.f);
        float dh = distPath2({ Vec3(.50f,1.95f,0), Vec3(.05f,1.25f,0), Vec3(-.55f,.85f,0) }, a, b);
        h += .22f*std::exp(-sq(dh/.22f));
        // the concha: a bowl down to the skull, round the canal
        float rc = std::sqrt(sq((a + .40f)/1.05f) + sq((b - .05f)/1.25f));
        h = lerpf(h, .06f + .12f*rc, sst(1.15f, .70f, rc));
        // tragus in front of the canal, antitragus below the antihelix, the lobe fleshy and plain
        h += .58f*std::exp(-sq((a - .55f)/.36f) - sq((b + .20f)/.52f));
        h += .34f*std::exp(-sq((a + .80f)/.38f) - sq((b + 1.05f)/.32f));
        float lobe = sst(-1.6f, -2.3f, b);
        h = lerpf(h, base + .18f + .10f*std::exp(-sq(in/.6f)), lobe*sst(-.3f, .4f, in));
        // the rim itself rounds off down to the medial face
        wL = h - .25f*sst(.25f, 0.f, in)*freeRim;
        float th = lerpf(.30f, .52f, lobe) + .14f*std::exp(-sq((in - .30f)/.25f))*freeRim;
        wM = std::max(0.f, wL - th) * sst(.75f, -.35f, a) + std::min(0.f, wL - th);
    }
    float d(const Vec3& q) const {
        Vec3 r = q - O; float a = dot(r, ea), b = dot(r, eb), w = dot(r, ew);
        if (a > 2.f || a < -4.f || b > 5.f || b < -4.5f || w > 3.5f || w < -1.5f) return std::max(std::max(std::max(a - 1.f, -a - 3.f), std::max(b - 4.f, -b - 3.2f)), std::max(w - 2.5f, -w - .5f));
        // a relief is a distance only once divided by its slope: steep walls of the helix would otherwise tear the mesh
        const float e = .05f; float wL, wM, in, l1, m1, i1, l2, m2, i2;
        heights(a, b, wL, wM, in); heights(a + e, b, l1, m1, i1); heights(a, b + e, l2, m2, i2);
        float gL = std::sqrt(1 + sq((l1 - wL)/e) + sq((l2 - wL)/e)), gM = std::sqrt(1 + sq((m1 - wM)/e) + sq((m2 - wM)/e));
        return std::max(std::max((w - wL)/gL, (wM - w)/gM), -in);
    }
};

// ------------------------------------------------------------------ head ---
struct Head {
    Table<6> low;            // jaw and cheeks: X, c, zF, zB, nF, nB by y
    Tube brow, lipU, lipL, slit, jaw; Ear ear;
    Table<2> slitT;          // the line where the lips meet: y, z by x
    float eyeOpen = 1;       // 1 relaxed, 0 shut

    void init() {
        low.y = { -12.3f, -11.8f, -10.8f, -9.5f, -8.0f, -6.0f, -3.5f, -1.0f, 1.5f, 4.0f };
        low.v = { std::array<float,6>{ 1.8f, 6.4f, 9.0f, 4.6f, 2.0f, 2.0f },
                  std::array<float,6>{ 2.9f, 5.2f, 9.9f, 3.6f, 2.1f, 2.0f },
                  std::array<float,6>{ 4.1f, 3.0f, 10.8f, .9f, 2.2f, 2.0f },
                  std::array<float,6>{ 5.25f, 1.6f, 10.6f, -.7f, 2.3f, 2.1f },
                  std::array<float,6>{ 5.75f, 1.2f, 10.9f, -1.7f, 2.4f, 2.0f },
                  std::array<float,6>{ 6.2f, 1.4f, 11.1f, -2.6f, 2.45f, 2.0f },
                  std::array<float,6>{ 6.65f, 1.6f, 10.7f, -4.0f, 2.4f, 2.0f },
                  std::array<float,6>{ 6.95f, 1.5f, 10.2f, -5.0f, 2.3f, 2.0f },
                  std::array<float,6>{ 6.75f, 1.2f, 9.8f, -5.5f, 2.25f, 2.0f },
                  std::array<float,6>{ 6.35f, 1.0f, 8.8f, -5.0f, 2.2f, 2.0f } };
        brow.build({ Vec3(-1.3f,2.2f,10.25f), Vec3(0,2.05f,10.3f), Vec3(1.3f,2.2f,10.25f), Vec3(2.6f,2.2f,9.85f), Vec3(3.9f,1.95f,9.1f), Vec3(5.0f,1.5f,8.0f), Vec3(5.7f,.85f,6.8f) },
                   { .85f, .88f, .90f, .92f, .86f, .74f, .55f }, 6);
        lipU.build({ Vec3(-.8f,-6.24f,11.36f), Vec3(0,-6.34f,11.44f), Vec3(.8f,-6.24f,11.36f), Vec3(1.6f,-6.48f,10.92f), Vec3(2.25f,-6.74f,10.22f), Vec3(2.62f,-6.90f,9.62f) },
                   { .40f, .43f, .40f, .34f, .24f, .12f }, 6, 1.3f);
        lipL.build({ Vec3(-.9f,-7.60f,11.16f), Vec3(0,-7.64f,11.22f), Vec3(.9f,-7.60f,11.16f), Vec3(1.7f,-7.32f,10.72f), Vec3(2.3f,-7.07f,10.08f), Vec3(2.62f,-6.94f,9.62f) },
                   { .52f, .55f, .52f, .42f, .26f, .12f }, 6, 1.22f);
        slitT.y = { -.8f, 0.f, .8f, 1.7f, 2.4f, 2.8f };
        slitT.v = { std::array<float,2>{ -6.95f, 11.55f }, std::array<float,2>{ -6.97f, 11.6f }, std::array<float,2>{ -6.95f, 11.55f },
                    std::array<float,2>{ -6.92f, 11.05f }, std::array<float,2>{ -6.90f, 10.2f }, std::array<float,2>{ -6.92f, 9.45f } };
        jaw.build({ Vec3(-1.5f,-11.55f,8.3f), Vec3(0,-11.75f,8.5f), Vec3(1.5f,-11.55f,8.3f), Vec3(3.2f,-11.0f,6.6f), Vec3(4.6f,-10.2f,3.6f), Vec3(5.25f,-9.4f,.6f), Vec3(5.35f,-8.4f,-.9f) },
                  { .9f, .95f, .9f, .85f, .8f, .75f, .7f }, 6);
        ear.init();
    }
    float cranium(const Vec3& q) const {
        Vec3 p = q - Vec3(0, 2.0f, -.6f);
        float rz = p.z > 0 ? 10.0f : 8.9f;
        float d = sdEll(p, Vec3(7.2f, 9.0f, rz));
        d = smin(d, sdEll(q - Vec3(0, 4.6f, -2.6f), Vec3(7.65f, 6.2f, 6.6f)), 2.0f);       // the parietals: broadest above and behind the ears
        d = smin(d, sdEll(q - Vec3(0, 3.6f, 2.8f), Vec3(6.1f, 5.6f, 7.9f)), 2.0f);        // the frontal bone, more upright than an egg
        d = smin(d, sdEll(q - Vec3(0, .3f, -5.6f), Vec3(5.3f, 5.0f, 4.0f)), 2.0f);        // the occiput
        return d;
    }
    float lower(const Vec3& q, float ax) const {
        std::array<float,6> k = low.at(q.y);
        float d = sliceD(ax, q.z, k[0], k[1], k[2], k[3], k[4], k[5]);
        if (q.y < low.y[0]) d = std::sqrt(sq(std::max(d, 0.f)) + sq(low.y[0] - q.y)) + std::min(d, 0.f);
        if (q.y > low.y.back()) d = std::sqrt(sq(std::max(d, 0.f)) + sq(q.y - low.y.back())) + std::min(d, 0.f);
        return d;
    }
    float neck(const Vec3& q, float ax) const {
        float t = sst(-9.f, -22.f, q.y);
        float d = sliceD(ax, q.z, lerpf(5.35f, 5.9f, t), lerpf(-1.9f, -1.0f, t), lerpf(3.4f, 4.6f, t), lerpf(-7.2f, -6.4f, t), 2.1f, 2.0f);
        if (q.y > -4.f) d = std::sqrt(sq(std::max(d, 0.f)) + sq(q.y + 4.f)) + std::min(d, 0.f);
        // the sternocleidomastoids from behind the ears to the top of the breastbone, and the larynx
        d = smin(d, sdRoundCone(Vec3(ax, q.y, q.z), Vec3(5.4f, -4.8f, -3.0f), Vec3(1.35f, -20.5f, 4.2f), 1.35f, .95f), 1.3f);
        d = smin(d, sdEll(q - Vec3(0, -14.6f, 3.35f), Vec3(1.2f, 1.8f, 1.0f)), 1.3f);
        return d;
    }
    float nose(const Vec3& q, float ax) const {
        Vec3 m(ax, q.y, q.z);
        { float bx = std::max(ax - 2.9f, 0.f), by = std::max(std::max(q.y - 2.9f, -6.6f - q.y), 0.f), bz = std::max(std::max(8.0f - q.z, q.z - 14.6f), 0.f);
          float bd = std::sqrt(bx*bx + by*by + bz*bz); if (bd > 0) return bd + .8f; }   // the nose lies .8 cm inside this box: a lower bound that cannot reach the face
        float d = sdRoundCone(q, Vec3(0, .95f, 10.05f), Vec3(0, -2.6f, 12.35f), .50f, .70f);                 // the dorsum, bone then cartilage
        d = smin(d, sdRoundCone(q, Vec3(0, .5f, 9.55f), Vec3(0, -2.95f, 10.95f), .70f, 1.45f), .8f);           // its sides down to the cheeks
        d = smin(d, sdEll(m - Vec3(.38f, -3.30f, 12.42f), Vec3(.56f, .60f, .66f)), .5f);                       // the two domes of the tip
        d = smin(d, sdEll(q - Vec3(0, -3.22f, 12.38f), Vec3(.60f, .64f, .70f)), .45f);
        d = smin(d, sdEll(m - Vec3(1.10f, -3.95f, 10.75f), Vec3(.56f, .64f, 1.0f)), .42f);                      // the alae
        d = smin(d, sdRoundCone(q, Vec3(0, -3.80f, 12.30f), Vec3(0, -4.42f, 11.30f), .34f, .38f), .35f);      // columella
        // nostrils: long ovals turned out and back, opening downward
        Vec3 n = m - Vec3(.60f, -4.36f, 11.45f); float ca = std::cos(.42f), sa = std::sin(.42f); Vec3 nr(n.x*ca - n.z*sa, n.y, n.x*sa + n.z*ca);
        d = smax(d, -sdEll(nr, Vec3(.25f, .17f, .48f)), .10f);
        return d;
    }
    // The opening between the lids, in angles round the eye's centre: u toward
    // the temple, v up. Negative inside the opening (in cm on the lid's sphere).
    float aperture(const Vec3& d, float r) const {
        float u = std::atan2(d.x, d.z), v = std::atan2(d.y, std::sqrt(d.x*d.x + d.z*d.z));
        float t = (u - .05f)/1.0f, tt = saturate(1 - t*t);
        float vc = .005f + .03f*t;
        float vu = vc + (.355f*eyeOpen + .02f)*std::pow(tt, .6f)*(1 - .18f*t), vl = vc - (.27f*eyeOpen + .02f)*std::pow(tt, .75f)*(1 + .15f*t);
        return std::max(std::max(v - vu, vl - v), std::fabs(t) - 1.f)*1.38f;
    }
    // The lids: skin over the white, a shell from 1.25 to 1.47 cm round the
    // eye's centre over its front, cut by the opening. Returned with the cone
    // through the opening (`cone`), which the face must leave empty.
    float lids(const Vec3& q, float ax, float& cone) const {
        Vec3 d(ax - kEyeC.x, q.y - kEyeC.y, q.z - kEyeC.z); float r = length(d);
        if (r > 3.2f || d.z < -1.f) { cone = std::max(r - 2.9f, .5f); return std::max(r - 1.6f, .6f); }
        float ap = aperture(d, r);
        cone = std::max(std::max(ap, 1.24f - r), r - 2.9f);
        float shell = std::fabs(r - 1.36f) - .11f;
        float keep = (std::acos(clampf(d.z/std::max(r, 1e-4f), -1, 1)) - 1.40f)*1.36f;
        return smax(smax(shell, -ap, .07f), keep, .25f);
    }
    float field(const Vec3& q) const {
        float ax = std::fabs(q.x);
        Vec3 m(ax, q.y, q.z);
        float d = smin(cranium(q), lower(q, ax), 2.2f);
        d = smin(d, neck(q, ax), 2.0f);
        d = smin(d, brow.d(m), 1.6f);
        d = smin(d, sdEll(m - Vec3(4.5f, -1.9f, 6.9f), Vec3(2.9f, 1.9f, 2.5f)), 2.4f);                        // cheekbones
        d = smin(d, sdRoundCone(m, Vec3(5.5f, -1.45f, 5.2f), Vec3(6.6f, -1.1f, .4f), .9f, .7f), 1.2f);        // zygomatic arch
        d = smin(d, sdEll(m - Vec3(3.3f, -4.6f, 7.9f), Vec3(2.1f, 2.3f, 2.1f)), 1.8f);                       // the cheek's fat over the nasolabial fold
        d = smin(d, sdEll(q - Vec3(0, -10.45f, 9.35f), Vec3(2.2f, 1.55f, 1.75f)), 1.0f);                       // chin
        d = smin(d, jaw.d(m), 1.6f);                                                                          // the jaw's lower border
        // philtrum: two ridges and the groove between
        d = smin(d, sdRoundCone(m, Vec3(.42f, -4.92f, 11.25f), Vec3(.47f, -5.92f, 11.48f), .22f, .26f), .35f);
        d = smax(d, -sdEll(q - Vec3(0, -5.47f, 11.75f), Vec3(.28f, .62f, .22f)), .2f);
        // the lips and the line where they meet
        d = smin(d, lipU.d(m), .45f);
        d = smin(d, lipL.d(m), .45f);
        if (ax < 3.2f && q.y < -6.0f && q.y > -7.9f) {
            std::array<float,2> s = slitT.at(ax); float ds = std::max(std::max(std::fabs(q.y - s[0]) - .025f, (s[1] - .85f) - q.z), ax - 2.50f);
            d = smax(d, -ds, .05f);
        }
        // the nose on the face, crisp where the alae meet the cheek
        d = smin(d, nose(q, ax), .45f);
        // the lids round each eyeball, then the opening between them kept clear
        float cone; d = smin(d, lids(q, ax, cone), .32f);
        d = smax(d, -cone, .05f);
        // the ears, and the canal into each
        Vec3 qe(ax, q.y, q.z);
        d = smin(d, ear.d(qe), .30f);
        Vec3 c0 = ear.O + ear.ea*.0f + ear.eb*(-.15f) + ear.ew*.15f;
        d = smax(d, -sdCapsule(qe, c0, c0 - ear.ew*1.3f, .30f), .15f);
        return d;
    }
};

} // namespace hu
