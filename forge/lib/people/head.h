// From tools/people of the city sessions (wip/city-sessions, 1 December), our own code;
// moved into the forge in namespace pp. Changed: no vertex weights (the forge weights
// pieces from the recipe), the few helpers it took from its core.h are below, the
// scalp line stops at the jaw and the stubble has a knob.
// head.h - heads: a signed distance sculpt per face, sampled by one topology.
// Everything here is in centimetres with the origin between the eyes' centres
// (0, 1.678, 0 in the bind pose); `k` scales a skull to the sex.
#pragma once
#include "../../core/noise.h"

namespace pp {
enum : uint8_t { prSkin = 0, prHair, prEye, prMouth };
enum : uint8_t { pcSkin = 0, pcHairCard, pcHairSolid, pcEye, pcTeeth, pcMouth, pcLash };
inline float worleyD(const Vec3& p, float* id = nullptr) {  // distance to the cell centre
    int x = (int)std::floor(p.x), y = (int)std::floor(p.y), z = (int)std::floor(p.z);
    float d1 = 9; float best = 0;
    for (int k = -1; k <= 1; ++k) for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) {
        int a = x+i, b = y+j, c = z+k;
        Vec3 q(a + hf(a,b,c), b + hf(a+57,b,c), c + hf(a,b+91,c));
        float d = length(q - p); if (d < d1) { d1 = d; best = hf(a+13,b+7,c+3); }
    }
    if (id) *id = best;
    return d1;
}
struct Rng {
    uint32_t s;
    Rng(uint32_t x) : s(x*2654435761u + 12345u) { if (!s) s = 1; }
    uint32_t u() { s ^= s<<13; s ^= s>>17; s ^= s<<5; return s; }
    float f() { return (u()>>8)/16777216.f; }
    float n() { return (f()+f()+f()-1.5f)*1.1547f; }
};

struct FaceP {
    int   sex = 0, tone = 0;           // tone: 0 european, 1 east asian, 2 african, 3 south asian / latin / middle eastern
    float jawW = 1, jawY = 0, chinW = 1, chinZ = 0, chinY = 0, zygW = 1, zygZ = 0, fat = 0;
    float brow = 1, browY = 0, fore = 0;
    float noseL = 0, noseW = 1, noseZ = 0, bridge = 1, tipUp = 0, tipR = 1, hump = 0;
    float eyeX = 3.15f, eyeZ = 0, eyeW = 1, eyeO = 1, tilt = .04f, fold = 1, droop = 0, epi = 0;
    float lipU = 1, lipL = 1, mouthW = 1, mouthY = 0, muzzle = 0;
    float age = 0;
};

inline float ell(const Vec3& q, const Vec3& c, const Vec3& r) {
    Vec3 d = q-c; Vec3 a(d.x/r.x,d.y/r.y,d.z/r.z), b(a.x/r.x,a.y/r.y,a.z/r.z);
    float k0 = length(a), k1 = length(b); return k1 < 1e-5f ? -std::min(r.x,std::min(r.y,r.z)) : k0*(k0-1)/k1;
}
inline float cap(const Vec3& q, const Vec3& a, const Vec3& b, float ra, float rb) {
    Vec3 ba = b-a, pa = q-a; float t = saturate(dot(pa,ba)/dot(ba,ba)); return length(pa-ba*t) - lerpf(ra,rb,t);
}
inline float smn(float a, float b, float k) { float h = std::max(k-std::fabs(a-b),0.f)/k; return std::min(a,b)-h*h*k*.25f; }
inline float smx(float a, float b, float k) { float h = std::max(k-std::fabs(a-b),0.f)/k; return std::max(a,b)+h*h*k*.25f; }

struct Skull {
    FaceP f; float k = 1; Vec3 eC; float eR = 1.2f; float neckR = 1;
    Vec3 O = Vec3(0,1.678f,0);
    void init(const FaceP& p) {
        f = p; k = f.sex ? .955f : 1.f; eC = Vec3(f.eyeX, 0, 7.50f+f.eyeZ); neckR = f.sex ? .865f : 1.f;
    }
    Vec3 world(const Vec3& q) const { return O + q*(.01f*k); }
    Vec3 local(const Vec3& p) const { return (p-O)*(100.f/k); }

    // the mouth line and the two lip bodies, as functions of s = x / half width
    float mw() const { return 2.45f*f.mouthW; }
    float yl(float s) const { return -6.55f + f.mouthY + .10f*(1-s*s) - .06f*std::exp(-sq(s/.16f)) - .05f*s*s; }
    float zl(float s) const { return 9.62f + f.muzzle - 1.65f*std::pow(std::fabs(s),2.0f); }
    float lipTop(float s) const {   // upper vermilion border
        s = std::fabs(s); float env = std::pow(std::max(0.f,1-s*s),.75f);
        return yl(s) + f.lipU*(.74f*env*(1-.10f*s) - .10f*std::exp(-sq(s/.12f)) + .03f*std::exp(-sq((s-.24f)/.14f)));
    }
    float lipBot(float s) const { s = std::fabs(s); return yl(s) - f.lipL*.92f*std::pow(std::max(0.f,1-s*s),.62f); }

    float sdf(const Vec3& q0) const {
        Vec3 q(std::fabs(q0.x),q0.y,q0.z); const float age = f.age;
        // ---- skull
        float d = ell(q,Vec3(0,3.5f,-.95f),Vec3(7.45f,7.65f,8.95f));
        d = smn(d, ell(q,Vec3(0,3.5f,1.7f+f.fore*.4f),Vec3(6.35f,5.7f,7.75f)), 2.f);
        d = smn(d, ell(q,Vec3(0,-3.2f,3.2f),Vec3(5.15f,6.2f,5.75f)), 2.2f);
        d = smn(d, ell(q,Vec3(4.55f*f.zygW,-1.95f,4.9f+f.zygZ),Vec3(1.95f,1.5f,2.75f)), 1.9f);
        d = smn(d, cap(q,Vec3(5.5f*f.zygW,-1.5f,4.0f),Vec3(6.75f,-.9f,.4f),.75f,.6f), 1.5f);
        // ---- jaw
        d = smn(d, cap(q,Vec3(4.75f*f.jawW,-6.7f+f.jawY,1.1f),Vec3(1.5f*f.chinW,-9.35f+f.chinY,7.2f+f.chinZ),1.35f,1.4f), 2.0f);
        d = smn(d, cap(q,Vec3(5.6f,-1.6f,.3f),Vec3(4.85f*f.jawW,-6.4f+f.jawY,.9f),1.25f,1.35f), 1.7f);
        d = smn(d, ell(q,Vec3(0,-9.55f+f.chinY,7.55f+f.chinZ),Vec3(2.15f*f.chinW,1.6f,1.75f)), 1.5f);
        d = smn(d, ell(q,Vec3(3.35f+f.fat*.35f,-5.0f-age*.5f,4.75f),Vec3(2.3f+.5f*f.fat,3.1f,3.1f+.6f*f.fat)), 2.2f);
        if (f.fat > 0) d = smn(d, ell(q,Vec3(0,-10.4f,4.5f),Vec3(3.6f,1.5f*f.fat+.4f,3.4f)), 2.f);
        if (age > 0) d = smn(d, ell(q,Vec3(3.9f,-8.2f,4.9f),Vec3(1.3f,1.2f*age+.2f,1.8f)), 1.4f);          // jowl
        // ---- muzzle
        d = smn(d, ell(q,Vec3(0,-6.45f,5.35f+f.muzzle),Vec3(3.45f,2.75f,4.25f)), 1.7f);
        // ---- brow
        d = smn(d, cap(q,Vec3(1.0f,1.75f+f.browY,8.45f),Vec3(4.6f,1.75f+f.browY,6.2f),.55f+.32f*f.brow,.50f+.2f*f.brow), 1.3f);
        d = smn(d, ell(q,Vec3(0,1.6f,8.55f),Vec3(1.4f,1.1f,.75f+.25f*f.brow)), 1.1f);
        // ---- neck
        {
            const float n = neckR;
            d = smn(d, cap(q,Vec3(0,-5.5f,-2.6f),Vec3(0,-14.f,-2.2f),5.5f*n,5.35f*n), 2.6f);
            d = smn(d, cap(q,Vec3(0,-14.f,-2.2f),Vec3(0,-20.f,-1.6f),5.35f*n,6.2f*n), 1.5f);
            d = smn(d, cap(q,Vec3(5.0f*n,-3.6f,-1.6f),Vec3(1.5f,-17.6f,3.2f*n),1.05f,.9f), 1.9f);
            d = smn(d, cap(q,Vec3(2.6f*n,-8.f,-6.f),Vec3(8.2f,-17.6f,-4.4f),1.9f*n,2.2f), 3.4f);
            if (!f.sex) d = smn(d, ell(q,Vec3(0,-12.0f,3.15f),Vec3(1.0f,1.5f,.95f)), 1.5f);
            else d = smn(d, ell(q,Vec3(0,-12.0f,2.5f),Vec3(1.2f,1.5f,.6f)), 1.5f);
            if (age > .5f) d -= .05f*(age-.5f)*std::exp(-sq((q.y+12.2f)/2.2f))*std::sin(q.y*5.f + q.x*.6f)*sst(0,2,q.z);
        }
        // ---- eye sockets, then the closed lids over the balls
        d = smx(d, -ell(q,Vec3(f.eyeX+.05f,.25f,10.15f+f.eyeZ*.5f),Vec3(2.35f,1.42f,2.15f)), 1.1f);
        d = smx(d, -ell(q,Vec3(f.eyeX-1.45f,.45f,9.35f),Vec3(.62f,.95f,.85f)), .8f);
        {
            Vec3 e = q-eC; float l = length(e);
            float ball = l - (1.365f);
            float el = std::atan2(e.y, std::sqrt(e.z*e.z+e.x*e.x)+1e-4f), az = std::atan2(e.x, e.z);
            if (e.z > -.4f && l < 2.6f) {
                // crease above the upper lid, with the fold hanging over it
                float ce = .50f - .34f*sq(az/1.0f) + f.tilt*az*1.4f, m = std::exp(-sq(az/.95f));
                ball += f.fold*.105f*std::exp(-sq((el-ce)/.085f))*m;
                ball -= (.10f+.12f*f.droop+.10f*age)*std::exp(-sq((el-ce-.24f)/.17f))*m;
                ball += .05f*std::exp(-sq((el+.62f)/.10f))*m*(1+age);                    // below the lower lid
                ball -= (.04f+.13f*age)*std::exp(-sq((el+.48f)/.13f))*std::exp(-sq(az/.8f));
            }
            d = smn(d, ball, .42f);
        }
        if (f.epi > 0) d = smn(d, cap(q,Vec3(f.eyeX-1.62f,.55f,8.35f),Vec3(f.eyeX-1.55f,-.35f,8.35f),.28f*f.epi,.2f*f.epi), .7f);
        // ---- nose
        {
            float ny = -f.noseL, nz = f.noseZ;
            d = smn(d, cap(q,Vec3(0,.55f,8.55f+.35f*(f.bridge-1)),Vec3(0,-2.9f+ny,10.45f+nz),.58f,.74f*f.tipR), .95f);
            if (f.hump != 0) d = smn(d, ell(q,Vec3(0,-1.0f+ny*.4f,9.45f+nz*.5f),Vec3(.62f,1.2f,.62f+.35f*f.hump)), .6f);
            d = smn(d, length(q-Vec3(0,-3.75f+ny+f.tipUp,10.95f+nz))-.80f*f.tipR, .75f);
            d = smn(d, length(q-Vec3(.42f,-3.85f+ny+f.tipUp,10.80f+nz))-.60f*f.tipR, .55f);
            d = smn(d, ell(q,Vec3(1.18f*f.noseW,-4.10f+ny,9.75f+nz*.6f),Vec3(.66f*f.noseW,.66f,.92f)), .45f);
            d = smn(d, cap(q,Vec3(0,-4.50f+ny+f.tipUp*.6f,10.75f+nz*.8f),Vec3(0,-4.85f+ny,9.85f),.30f,.36f), .40f);
            d = smx(d, -ell(q,Vec3(.62f*f.noseW,-4.80f+ny+f.tipUp*.5f,10.35f+nz*.7f),Vec3(.33f*f.noseW,.36f,.56f)), .22f);
            // the crease the wing sits in
            d = smx(d, -(cap(q,Vec3(1.95f*f.noseW,-3.6f+ny,9.35f),Vec3(1.98f*f.noseW,-4.6f+ny,9.35f),.14f,.16f)), .40f);
        }
        // ---- philtrum, folds, under the lip
        d = smn(d, cap(q,Vec3(.34f,-5.0f-f.noseL*.8f,9.65f+f.muzzle),Vec3(.48f,-5.75f+f.mouthY,9.68f+f.muzzle),.12f,.16f), .55f);
        d = smx(d, -cap(q,Vec3(0,-5.0f-f.noseL*.8f,10.25f+f.muzzle),Vec3(0,-5.75f+f.mouthY,10.22f+f.muzzle),.22f,.26f), .42f);
        d = smx(d, -cap(q,Vec3(2.05f*f.noseW,-4.6f-f.noseL,9.05f),Vec3(3.15f,-6.9f,8.10f),.10f+.16f*age,.06f+.12f*age), .55f+.25f*age);
        d = smx(d, -ell(q,Vec3(0,-8.05f+f.mouthY*.6f+f.chinY*.4f,10.15f+f.muzzle*.5f),Vec3(1.7f,.55f,.75f)), .85f);
        // ---- lips
        {
            float W = mw(), s = q.x/W;
            if (s < 1.35f) {
                float ss = std::min(s,1.f), y0 = yl(ss), z0 = zl(ss), env = std::sqrt(std::max(0.f,1-ss*ss));
                float ov = std::max(0.f,s-1.f)*W;
                float ru = (.16f+.30f*f.lipU)*std::pow(env,.8f)+.015f, rl = (.18f+.34f*f.lipL)*std::pow(env,.7f)+.015f;
                float hu = .34f*f.lipU*env, hl = .40f*f.lipL*env;
                float du = std::sqrt(sq(q.y-(y0+hu))*.92f+sq(q.z-(z0-.02f-ru*.35f))+ov*ov)-ru;
                float dl = std::sqrt(sq(q.y-(y0-hl))*.95f+sq(q.z-(z0-.16f-rl*.30f))+ov*ov)-rl;
                d = smn(d, du, .30f); d = smn(d, dl, .34f);
                float g = std::sqrt(sq(q.y-y0)+sq((q.z-(z0+.30f))*.55f)+ov*ov);
                d = smx(d, -(g-.10f), .16f);
                // corners tuck in
                d = smx(d, -(length(q-Vec3(W*1.03f,yl(1),zl(1)+.55f))-.22f), .45f);
            }
        }
        return d;
    }
    Vec3 grad(const Vec3& q, float e = .03f) const {
        float a = sdf(Vec3(q.x+e,q.y-e,q.z-e)), b = sdf(Vec3(q.x-e,q.y-e,q.z+e)), c = sdf(Vec3(q.x-e,q.y+e,q.z-e)), d = sdf(Vec3(q.x+e,q.y+e,q.z+e));
        return normalizeSafe(Vec3(a-b-c+d,-a-b+c+d,-a+b-c+d),Vec3(0,1,0));
    }

    // ------------------------------------------------ the surface F(u, v) ---
    struct Row { float v, yF, zF, yB, zB, oz; };
    std::vector<Row> rows() const {
        float ny = f.noseL, m = f.mouthY, cy = f.chinY;
        return { {0.f,-17.2f,4.2f,-15.2f,-8.2f,-1.8f},{.05f,-14.2f,3.6f,-12.8f,-7.6f,-1.8f},{.10f,-12.2f+cy*.5f,4.0f,-10.9f,-7.6f,-1.6f},{.14f,-11.25f+cy,7.0f,-9.4f,-7.9f,-1.0f},
                 {.18f,-10.4f+cy,8.9f,-8.3f,-8.2f,-.6f},{.215f,-9.5f+cy,9.4f,-7.3f,-8.5f,-.4f},{.265f,-8.1f+cy*.5f+m*.4f,9.0f,-6.2f,-8.8f,-.3f},{.335f,-6.55f+m,9.9f,-5.0f,-9.2f,-.2f},
                 {.42f,-4.75f-ny,10.0f,-3.5f,-9.5f,-.2f},{.475f,-3.6f-ny,11.7f,-2.5f,-9.7f,-.2f},{.625f,0.f,9.0f,.3f,-9.9f,-.2f},{.705f,1.9f+f.browY,9.5f,2.0f,-9.8f,-.2f},
                 {.80f,5.f,9.3f,5.f,-9.0f,-.2f},{.87f,7.6f,7.4f,7.6f,-7.8f,-.4f},{.93f,9.6f,5.0f,9.6f,-5.8f,-.6f},{1.0f,11.1f,0,11.1f,-1.2f,-.6f} };
    }
    std::vector<Row> R;
    Row row(float v) const {
        size_t i = 0; while (i+2 < R.size() && R[i+1].v < v) ++i;
        auto g = [&](float Row::*m) {
            const Row &a = R[i?i-1:0], &b = R[i], &c = R[i+1], &d = R[std::min(i+2,R.size()-1)];
            float h = c.v-b.v, t = (v-b.v)/h;
            float m1 = (c.*m-a.*m)/std::max(1e-5f,c.v-a.v)*h, m2 = (d.*m-b.*m)/std::max(1e-5f,d.v-b.v)*h, t2 = t*t, t3 = t2*t;
            return (2*t3-3*t2+1)*(b.*m)+(t3-2*t2+t)*m1+(-2*t3+3*t2)*(c.*m)+(t3-t2)*m2;
        };
        Row r; r.v = v; r.yF = g(&Row::yF); r.zF = g(&Row::zF); r.yB = g(&Row::yB); r.zB = g(&Row::zB); r.oz = g(&Row::oz); return r;
    }
    static float theta(float u) {      // 0 back, pi front; three times denser in front
        float uu = u <= .5f ? u : 1-u, t = 2*uu, th = kPi*(t+.18f*std::sin(kPi*t)); return u <= .5f ? th : 2*kPi-th;
    }
    static float uOfTheta(float th) { float lo = 0, hi = .5f; for (int i = 0; i < 30; ++i) { float m = (lo+hi)*.5f; if (theta(m) < th) lo = m; else hi = m; } return (lo+hi)*.5f; }
    bool trace(const Vec3& o, const Vec3& d, float far_, Vec3& hit) const {
        float t = far_;
        for (int i = 0; i < 90; ++i) { float s = sdf(o+d*t); if (s < .0012f) break; t -= s*.72f; if (t < 0) { t = 0; break; } }
        // polish
        float s = sdf(o+d*t); for (int i = 0; i < 5; ++i) { float s2 = sdf(o+d*(t-.02f)); float g = (s-s2)/.02f; if (std::fabs(g) < .15f) break; t -= clampf(s/g,-.1f,.1f); s = sdf(o+d*t); }
        hit = o+d*t; return true;
    }
    Vec3 F(float u, float v) const {
        float th = theta(fr(u)), sx = std::sin(th), cz = -std::cos(th); Vec3 h;
        if (v <= .93f) {
            Row r = row(v); float m = (r.yF-r.yB)/(r.zF-r.zB), yo = r.yF+m*(r.oz-r.zF);
            Vec3 o(0,yo,r.oz), d = normalize(Vec3(sx,m*cz,cz)); trace(o,d,16,h); return h;
        }
        Vec3 c(0,6.f,-.6f); Vec3 e = F(u,.93f)-c; float el0 = std::atan2(e.y,std::sqrt(e.x*e.x+e.z*e.z));
        float el = lerpf(el0,kPi*.5f,(v-.93f)/.07f); Vec3 d(sx*std::cos(el),std::sin(el),cz*std::cos(el)); trace(c,d,12,h); return h;
    }
    bool uvAt(float x, float y, float& u, float& v) const {   // on the front of the face
        for (int it = 0; it < 14; ++it) {
            Vec3 p = F(u,v); float ex = x-p.x, ey = y-p.y; if (ex*ex+ey*ey < 1e-7f) return true;
            const float e = .0012f; Vec3 pu = F(u+e,v), pv = F(u,v+e);
            float a = (pu.x-p.x)/e, b = (pv.x-p.x)/e, c = (pu.y-p.y)/e, d = (pv.y-p.y)/e, det = a*d-b*c; if (std::fabs(det) < 1e-6f) return false;
            float du = (ex*d-b*ey)/det, dv = (a*ey-c*ex)/det; u += clampf(du,-.02f,.02f); v += clampf(dv,-.03f,.03f);
        }
        return false;
    }
    // ---- the eye opening, in xy round the eye centre (x grows outwards)
    float lidUp(float t) const { float p = t+.12f; return f.eyeO*(.49f-.13f*f.droop)*std::pow(std::max(0.f,1-std::pow(std::fabs(t),2.1f)),.78f)*(1-.16f*p) ; }
    float lidLo(float t) const { float p = t-.15f; return -f.eyeO*.56f*std::pow(std::max(0.f,1-std::pow(std::fabs(t),2.2f)),.80f)*(1+.10f*p); }
    Vec3 almond(float phi) const {      // local x,y; phi 0 = outer corner, pi/2 = top
        float c = std::cos(phi), s = std::sin(phi); float a = c > 0 ? 1.36f : 1.46f; a *= f.eyeW;
        float t = c, y = s >= 0 ? lidUp(t)*std::pow(std::fabs(s),.08f) : lidLo(t)*std::pow(std::fabs(s),.08f);
        float x = t*a - .06f; y += x*f.tilt*1.1f - (c < -.75f ? .04f*(-c-.75f)/.25f : 0); return Vec3(x,y,0);
    }
};

// ----------------------------------------------------------------- mesh ----
struct HV { Vec3 p, n, t; float tw = 1; float u = 0, v = 0; float jaw = 0, lu = 0, ll = 0, zone = 0, ao = 1; uint8_t region = prSkin, cls = pcSkin; };
struct HMesh { std::vector<HV> v; std::vector<uint32_t> ix; size_t opaque = 0; };
static const float kFaceTop = .86f;      // the wrap takes this much of the face map

// where the beard, the scalp and the brows are, in feature space (cm)
inline float scalpLine(const Skull& sk, const Vec3& q) {   // > 0 inside the hair
    float ax = std::fabs(q.x); bool m = !sk.f.sex;
    float front = 6.15f + (m ? .75f*std::exp(-sq((ax-4.3f)/1.3f)) : .0f) - .16f*std::max(0.f,ax-4.f)*(m ? .9f : 1.3f) + .0f;
    front -= 2.2f*sst(5.2f,6.6f,ax);
    // in front of the ear the line runs down, behind it along the nape
    float side = sst(4.9f,6.6f,ax);
    float d1 = q.y-front;
    float zline = 3.6f - .30f*(q.y-2.f) - .5f*sst(3.5f,5.5f,q.y);    // hair is behind this z at the temple
    float dt = zline-q.z;
    float burn = std::min(q.y+2.2f, dt-1.3f+.2f*q.y);                // sideburn
    float nape = q.y + 8.4f + .25f*ax + (q.z > -2.f ? 2.2f*(q.z+2.f) : 0);
    float top = d1; if (q.z < 3.2f) top = std::max(top, std::min(std::min(dt,1.f)*1.0f, nape));
    if (side > 0 && q.y < front+1.f) { float s2 = std::max(std::min(dt, q.y-.6f+1.6f), burn); s2 = std::min(s2, dt); top = std::max(d1, std::min(s2, nape)); }
    if (q.z < 1.f) top = std::max(top, nape);
    // round the ear
    float ear = length(Vec3(0,(q.y+1.4f)*.82f,q.z+1.1f))-2.75f; if (ax > 4.5f) top = std::min(top, ear);
    // the city face map only met the head: on the throat and under the jaw it is never hair
    if (q.y < -7.2f || (q.z > -2.5f && q.y < -4.4f) || (q.z > 1.f && q.y < -2.6f)) top = std::min(top, -1.f);
    return top;
}
inline float beardMask(const Skull& sk, const Vec3& q) {
    float ax = std::fabs(q.x); float s = ax/sk.mw();
    float cheek = -2.9f - 1.9f*sst(6.8f,2.6f,ax);                    // upper line of the beard
    if (q.z < 1.6f) return 0;
    float m = sst(cheek+.25f,cheek-1.1f,q.y)*sst(-12.6f,-10.6f,q.y)*sst(1.6f,3.4f,q.z);
    float mu = sst(-4.75f-sk.f.noseL,-5.05f-sk.f.noseL,q.y)*sst(3.0f,2.4f,ax)*(q.y > sk.yl(std::min(1.f,s)) ? 1.f : 0.f);
    m = std::max(m*sst(1.0f,1.35f,s+ (q.y < sk.yl(1) ? .6f*sst(-7.4f,-8.2f,q.y) : 0)), mu);
    if (ax < 2.6f && q.y < sk.lipBot(std::min(s,1.f))-.1f) m = std::max(m, sst(-10.9f,-10.2f,q.y)*sst(.0f,.5f,sk.lipBot(std::min(s,1.f))-.1f-q.y)*(ax < .9f || q.y < -8.0f ? 1.f : .25f));
    if (s < 1.02f && q.y < sk.lipTop(s)+.08f && q.y > sk.lipBot(s)-.08f) m = 0;
    return saturate(m)*sst(0,.18f,1.f);
}
inline float browMask(const Skull& sk, const Vec3& q, float& along) {
    float ax = std::fabs(q.x), t = (ax-1.25f)/3.95f; along = t; if (t < -.08f || t > 1.08f || q.z < 4) return 0;
    bool w = sk.f.sex; float yb = 1.62f+sk.f.browY + (w ? .62f : .34f)*std::sin(std::pow(saturate(t),1.25f)*kPi*.86f) - (w ? .10f : .25f)*sst(.6f,1.f,t)+ (w ? .22f : .0f);
    float h = (w ? .27f : .42f)*(sst(-.05f,.18f,t)*.8f+.2f)*(1-.72f*sst(.45f,1.05f,t))+.04f;
    float d = std::fabs(q.y-yb)/h; return sst(1.12f,.55f,d)*sst(-.08f,.06f,t)*sst(1.08f,.9f,t);
}

struct HeadTopo { int nc; std::vector<float> us, vs; int eo, ei, er0, er1, mc, mr0, mr1; };
inline HeadTopo headTopo(int lod) {
    HeadTopo T; int a, b, c, d, r0, r1, r2, r3, r4;
    if (lod == 0) { a = 19; b = 4; c = 3; d = 3; r0 = 13; r1 = 6; r2 = 8; r3 = 6; r4 = 14; }
    else if (lod == 1) { a = 9; b = 2; c = 2; d = 1; r0 = 7; r1 = 3; r2 = 4; r3 = 3; r4 = 6; }
    else { a = 5; b = 1; c = 1; d = 1; r0 = 4; r1 = 2; r2 = 2; r3 = 1; r4 = 4; }
    float u1 = Skull::uOfTheta(147.5f*kPi/180), u2 = Skull::uOfTheta(162.f*kPi/180), u3 = Skull::uOfTheta(171.8f*kPi/180);
    auto seg = [](std::vector<float>& o, float x0, float x1, int n) { for (int i = 0; i < n; ++i) o.push_back(x0+(x1-x0)*i/n); };
    std::vector<float> h; seg(h,0,u1,a); seg(h,u1,u2,b); seg(h,u2,u3,c); seg(h,u3,.5f,d); h.push_back(.5f);
    for (float x : h) T.us.push_back(x); for (int i = (int)h.size()-2; i >= 0; --i) T.us.push_back(1-h[i]);
    T.nc = (int)T.us.size()-1; T.eo = a; T.ei = a+b+c; T.mc = a+b;
    float vMb = .262f, vMt = .395f, vEb = .556f, vEt = .690f;
    seg(T.vs,0,vMb,r0); T.mr0 = (int)T.vs.size(); seg(T.vs,vMb,vMt,r1); T.mr1 = (int)T.vs.size(); seg(T.vs,vMt,vEb,r2); T.er0 = (int)T.vs.size(); seg(T.vs,vEb,vEt,r3); T.er1 = (int)T.vs.size(); seg(T.vs,vEt,1.f,r4); T.vs.push_back(1);
    if (lod == 2) { T.eo = T.ei = T.mc = -1; }
    return T;
}
inline float jawField(const Skull& sk, const Vec3& q) {
    // below the line from the mouth corner to the hinge, in front of the hinge
    float line = lerpf(sk.yl(1), -2.6f, saturate((7.6f-q.z)/6.6f));
    float w = sst(line+1.1f, line-1.5f, q.y)*sst(.2f,4.2f,q.z);
    w *= sst(-12.4f,-10.6f,q.y); return w;
}

inline void headTangents(HMesh& H) {
    std::vector<Vec3> T(H.v.size()), B(H.v.size());
    for (size_t i = 0; i+2 < H.ix.size(); i += 3) {
        uint32_t &i0 = H.ix[i], &i1 = H.ix[i+1], &i2 = H.ix[i+2]; HV &a = H.v[i0], &b = H.v[i1], &c = H.v[i2];
        Vec3 e1 = b.p-a.p, e2 = c.p-a.p; float x1 = b.u-a.u, x2 = c.u-a.u, y1 = b.v-a.v, y2 = c.v-a.v, det = x1*y2-x2*y1; if (std::fabs(det) < 1e-12f) continue;
        Vec3 t = (e1*y2-e2*y1)*(1/det), bb = (e2*x1-e1*x2)*(1/det); for (uint32_t q : {i0,i1,i2}) { T[q] = T[q]+t; B[q] = B[q]+bb; }
    }
    for (size_t i = 0; i < H.v.size(); ++i) { HV& q = H.v[i]; Vec3 t = T[i]-q.n*dot(T[i],q.n); q.t = normalizeSafe(t,normalizeSafe(cross(Vec3(0,1,0.1f),q.n),Vec3(1,0,0))); q.tw = dot(cross(q.n,q.t),B[i]) < 0 ? -1.f : 1.f; }
}

// All shapes come out with the same vertices in the same order.
inline void buildHead(const Skull& sk, int lod, HMesh& H) {
    HeadTopo T = headTopo(lod); H = HMesh(); const float k = .01f*sk.k;
    auto tri = [&](uint32_t a, uint32_t b, uint32_t c) {          // wound outwards by the normals
        Vec3 g = cross(H.v[b].p-H.v[a].p,H.v[c].p-H.v[a].p); (void)g; H.ix.push_back(a); H.ix.push_back(b); H.ix.push_back(c); };
    int nc = T.nc, nr = (int)T.vs.size()-1; std::vector<Vec3> Q((nc+1)*(nr+1));
    auto mk = [&](const Vec3& q, const Vec3& n, float u, float v) { HV h; h.p = sk.world(q); h.n = n; h.u = u; h.v = v*kFaceTop; h.jaw = jawField(sk,q); return h; };
    auto zoneOf = [&](const Vec3& q) { float al; float s = scalpLine(sk,q), b = beardMask(sk,q), br = browMask(sk,q,al); if (br > .02f || (q.y > 1 && s < -.4f)) return 0.f; if (s > -.6f && (s > -.2f || b < .1f)) return 1.f; return b > .0f || q.y < -2.f ? .5f : (s > -1.2f ? 1.f : 0.f); };
    std::vector<HV> gv((nc+1)*(nr+1));
    for (int j = 0; j <= nr; ++j) for (int i = 0; i <= nc; ++i) {
        float u = T.us[i], v = T.vs[j]; Vec3 q = j == nr ? sk.F(.5f,1.f) : sk.F(i == nc ? 0.f : u,v); Vec3 n = j == nr ? Vec3(0,1,0) : sk.grad(q,lod == 0 ? .05f : lod == 1 ? .15f : .3f);
        HV h = mk(q,n,u,v); h.zone = zoneOf(q); gv[j*(nc+1)+i] = h; Q[j*(nc+1)+i] = q;
    }
    H.v = gv;
    auto inHole = [&](int i, int j) {
        if (T.eo < 0) return false;
        if (j >= T.er0 && j < T.er1 && ((i >= T.eo && i < T.ei) || (i >= nc-T.ei && i < nc-T.eo))) return true;
        if (j >= T.mr0 && j < T.mr1 && i >= T.mc && i < nc-T.mc) return true; return false; };
    for (int j = 0; j < nr; ++j) for (int i = 0; i < nc; ++i) {
        if (inHole(i,j)) continue; uint32_t a = j*(nc+1)+i, b = a+1, c = a+nc+1, d = c+1;
        tri(a,b,d); if (j < nr-1) tri(a,d,c);
        if (j == nr-1) { H.ix.resize(H.ix.size()-3); tri(a,b,d); }
    }
    // ---- patches
    auto loop = [&](int c0, int c1, int r0, int r1) {      // counter-clockwise seen with u to the right, v up
        std::vector<uint32_t> L; auto id = [&](int i, int j) { return (uint32_t)(j*(nc+1)+i); };
        for (int i = c0; i < c1; ++i) L.push_back(id(i,r0)); for (int j = r0; j < r1; ++j) L.push_back(id(c1,j));
        for (int i = c1; i > c0; --i) L.push_back(id(i,r1)); for (int j = r1; j > r0; --j) L.push_back(id(c0,j)); return L; };
    struct Ring { std::vector<uint32_t> id; };
    auto strip = [&](const std::vector<uint32_t>& A, const std::vector<uint32_t>& B) { int n = (int)A.size(); for (int i = 0; i < n; ++i) { int j = (i+1)%n; tri(A[i],A[j],B[j]); tri(A[i],B[j],B[i]); } };
    if (T.eo >= 0) for (int side = 0; side < 2; ++side) {
        // side 0: u < .5 is +x (sin theta > 0)
        int c0 = side ? nc-T.ei : T.eo, c1 = side ? nc-T.eo : T.ei; auto L = loop(c0,c1,T.er0,T.er1); int n = (int)L.size();
        float uc = (T.us[c0]+T.us[c1])*.5f, vc = (T.vs[T.er0]+T.vs[T.er1])*.5f, hu = (T.us[c1]-T.us[c0])*.5f, hv = (T.vs[T.er1]-T.vs[T.er0])*.5f;
        float sg = side ? -1.f : 1.f; Vec3 eC(sk.eC.x*sg,sk.eC.y,sk.eC.z);
        std::vector<float> cu(n), cv(n), ph(n); std::vector<Vec3> al(n);
        float maxOpen = 0; for (int i = 0; i < 16; ++i) { float t = -1+2*i/15.f; maxOpen = std::max(maxOpen,sk.lidUp(t)-sk.lidLo(t)); }
        for (int i = 0; i < n; ++i) {
            const HV& h = H.v[L[i]]; float a = (h.u-uc)/hu, b = (h.v/kFaceTop-vc)/hv;
            // u grows front-wards on the +x side, so outer is at small u there
            float ox = side ? a : -a; float phi = std::atan2(b*.75f,ox); Vec3 A = sk.almond(phi); ph[i] = phi; al[i] = A;
            float u = uc, v = vc; sk.uvAt(eC.x+sg*A.x,A.y,u,v); cu[i] = u; cv[i] = v;
        }
        int rn = lod == 0 ? 6 : 3; std::vector<uint32_t> prev = L;
        for (int r = 1; r <= rn; ++r) {
            float s = (float)r/rn; s = lod == 0 ? s*(.75f+.25f*s)+0*s : s; if (r == rn) s = 1; std::vector<uint32_t> cur;
            for (int i = 0; i < n; ++i) {
                const HV b = H.v[L[i]]; float u = lerpf(b.u,cu[i],s), v = lerpf(b.v/kFaceTop,cv[i],s); Vec3 q = sk.F(u,v); HV h = mk(q,sk.grad(q,.04f),u,v);
                float up = std::sin(ph[i]); float op = al[i].x; (void)op; float t = std::cos(ph[i]); float open = (sk.lidUp(t)-sk.lidLo(t))/maxOpen;
                float wr = sst(.18f,1.f,s); if (up > 0) h.lu = wr*open*std::min(1.f,up*3.f); else h.ll = wr*open*std::min(1.f,-up*3.f);
                h.jaw = 0; cur.push_back((uint32_t)H.v.size()); H.v.push_back(h);
            }
            strip(prev,cur); prev = cur;
        }
        // the margin: across the lid's thickness to just inside the ball
        {
            std::vector<uint32_t> cur;
            for (int i = 0; i < n; ++i) {
                HV h = H.v[prev[i]]; Vec3 A = al[i]; float rr = std::sqrt(A.x*A.x+A.y*A.y); float lim = 1.12f; if (rr > lim) A = A*(lim/rr); A = A*.985f;
                float z = std::sqrt(std::max(.01f,sq(1.185f)-A.x*A.x-A.y*A.y)); Vec3 q = eC+Vec3(sg*A.x,A.y,z); Vec3 in = normalize(Vec3(-sg*A.x*.6f,-A.y*1.2f,.75f));
                // keep the margin's own slot in the map: a hair inside the contour
                float u = lerpf(cu[i],uc,.10f), v = lerpf(cv[i],vc,.16f); HV m = h; m.p = sk.world(q); m.n = in; m.u = u; m.v = v*kFaceTop; m.ao = .75f;
                cur.push_back((uint32_t)H.v.size()); H.v.push_back(m);
            }
            strip(prev,cur);
        }
    }
    if (T.eo >= 0) {      // mouth
        auto L = loop(T.mc,nc-T.mc,T.mr0,T.mr1); int n = (int)L.size(); float uc = .5f, vc = (T.vs[T.mr0]+T.vs[T.mr1])*.5f, hu = T.us[nc-T.mc]-.5f, hv = (T.vs[T.mr1]-T.vs[T.mr0])*.5f;
        std::vector<float> cu(n), cv(n), ph(n); float W = sk.mw();
        for (int i = 0; i < n; ++i) {
            const HV& h = H.v[L[i]]; float a = (h.u-uc)/hu, b = (h.v/kFaceTop-vc)/hv; float phi = std::atan2(b,-a); ph[i] = phi;     // -a: u grows to -x past the middle
            float s = std::cos(phi), y = sk.yl(std::fabs(s)) + .035f*std::sin(phi); float u = .5f-.02f*s, v = .335f; sk.uvAt(W*1.0f*s,y,u,v); cu[i] = u; cv[i] = v;
        }
        int rn = lod == 0 ? 6 : 3; std::vector<uint32_t> prev = L;
        auto lower = [&](int i) { return sst(.10f,-.10f,std::sin(ph[i])); };
        for (int r = 1; r <= rn; ++r) {
            float s = (float)r/rn; std::vector<uint32_t> cur;
            for (int i = 0; i < n; ++i) { const HV b = H.v[L[i]]; float u = lerpf(b.u,cu[i],s), v = lerpf(b.v/kFaceTop,cv[i],s); Vec3 q = sk.F(u,v); HV h = mk(q,sk.grad(q,.04f),u,v); h.jaw = lerpf(b.jaw,lower(i),sst(0,.55f,s)); h.zone = .5f; cur.push_back((uint32_t)H.v.size()); H.v.push_back(h); }
            strip(prev,cur); prev = cur;
        }
        for (int r = 0; r < 2; ++r) {
            std::vector<uint32_t> cur;
            for (int i = 0; i < n; ++i) { HV h = H.v[prev[i]]; float sp = std::sin(ph[i]); float s = std::cos(ph[i]); Vec3 q = sk.local(h.p); q.z -= r ? 2.2f : .45f; q.x *= r ? .8f : .95f; q.y += r ? sp*.9f : sp*.04f; h.p = sk.world(q); h.n = normalize(Vec3(-s*.3f,-sp,.4f)); h.region = r ? prMouth : prSkin; h.cls = r ? pcMouth : pcSkin; h.ao = r ? .15f : .45f; if (r) { h.u = .66f; h.v = .95f; } cur.push_back((uint32_t)H.v.size()); H.v.push_back(h); }
            // the second ring changes class: give it its own copy of the seam
            if (r == 1) { std::vector<uint32_t> dup; for (int i = 0; i < n; ++i) { HV h = H.v[prev[i]]; h.region = prMouth; h.cls = pcMouth; h.ao = .4f; h.u = .64f; h.v = .95f; dup.push_back((uint32_t)H.v.size()); H.v.push_back(h); } prev = dup; }
            strip(prev,cur); prev = cur;
        }
    }
    // ---- ears
    for (int side = 0; side < 2; ++side) {
        float sg = side ? -1.f : 1.f; int ns = lod == 0 ? 30 : lod == 1 ? 14 : 8, nrg = lod == 0 ? 9 : lod == 1 ? 4 : 2;
        Vec3 hit; sk.trace(Vec3(0,-1.5f,.35f),Vec3(1,0,0),12,hit); Vec3 at0(hit.x-.12f,-1.55f,.75f); float fl = .46f;
        Vec3 af(-std::sin(fl),.0f,std::cos(fl)), oh(std::cos(fl),0,std::sin(fl)), up = normalize(Vec3(.06f,1,-.16f)); af = normalize(af-up*dot(af,up)); oh = normalize(oh-up*dot(oh,up));
        auto ep = [&](float rho, float ph, bool backF, float& hOut) {
            float c = std::cos(ph), s = std::sin(ph); float a = 1.62f*c, b = 3.10f*s; if (s < 0) a *= 1-.36f*(-s); else a *= 1+.10f*s; if (c < 0) a *= 1.08f; if (s < -.3f && c > 0) a *= .85f;
            Vec3 cc(.30f,-.45f,0); float A = lerpf(cc.x,a,rho), Bb = lerpf(cc.y,b,rho);
            float deg = std::atan2(s,c)*180/kPi; if (deg < -90) deg += 360;         // -90 .. 270
            float rim = sst(12,48,deg)*sst(262,215,deg), anti = sst(60,120,deg)*sst(262,235,deg);
            float h = .16f*rho; h += .40f*rim*std::exp(-sq((rho-.93f)/.085f)); h -= .12f*rim*std::exp(-sq((rho-.76f)/.08f)); h += .34f*anti*std::exp(-sq((rho-.58f)/.115f));
            h -= .62f*std::exp(-sq(rho/.40f)); float dt = (deg+8)/26; h += .42f*std::exp(-dt*dt)*std::exp(-sq((rho-.62f)/.20f)); float da = (deg+62)/22; h += .24f*std::exp(-da*da)*std::exp(-sq((rho-.60f)/.16f));
            float lobe = sst(-40,-75,deg)+sst(225,262,deg); h += .05f*lobe*rho - .18f*saturate(lobe)*sst(.8f,1.f,rho); float front = sst(40,0,std::fabs(deg))*sst(.75f,1.f,rho); h -= .35f*front;
            hOut = h; (void)backF;
            return at0 + af*(A-1.45f) + up*Bb + oh*h;
        };
        std::vector<std::vector<uint32_t>> rg;
        for (int r = 0; r <= nrg; ++r) {
            std::vector<uint32_t> cur; float rho = (float)r/nrg; rho = std::pow(rho,.85f);
            for (int i = 0; i <= ns; ++i) {
                float ph = -.5f*kPi+2*kPi*i/ns, h; Vec3 q = ep(std::max(rho,.02f),ph,false,h); const float e = .05f; float h2;
                Vec3 qa = ep(std::min(1.f,rho+.04f),ph,false,h2), qb = ep(std::max(.02f,rho-.04f),ph,false,h2), qc = ep(std::max(rho,.05f),ph+e,false,h2), qd = ep(std::max(rho,.05f),ph-e,false,h2);
                Vec3 n = normalizeSafe(cross(qa-qb,qc-qd),oh); if (dot(n,oh) < 0) n = n*-1.f; if (rho > .97f) n = normalize(n*.5f+normalize(q-(at0+af*(-1.45f)))*.9f);
                HV hv; Vec3 qq = q; if (side) { qq.x = -qq.x; n.x = -n.x; } hv.p = sk.world(qq); hv.n = n; float la = dot(q-at0,af)+1.45f, lb = dot(q-at0,up); hv.u = .055f+la/3.9f*.10f*.95f; hv.v = kFaceTop+.07f+lb/7.0f*.135f; hv.ao = saturate(.55f+.75f*(h+.35f)); hv.zone = 0;
                cur.push_back((uint32_t)H.v.size()); H.v.push_back(hv);
            }
            rg.push_back(cur);
        }
        // the back of the shell, rim to skull
        for (int r = 0; r < (lod == 2 ? 1 : 2); ++r) {
            std::vector<uint32_t> cur;
            for (int i = 0; i <= ns; ++i) { float ph = -.5f*kPi+2*kPi*i/ns, h; Vec3 q = ep(1.f,ph,false,h); Vec3 c0 = at0+af*(-.9f); Vec3 q2 = r ? lerp(q,c0,.52f)-oh*1.25f : lerp(q,c0,.12f)-oh*(.30f); if (dot(q-at0,af) > -.4f) q2 = lerp(q,c0,.2f)-oh*.8f; Vec3 n = normalize((q-c0)*.6f-oh*(r ? 1.5f : 1.f)); HV hv; Vec3 qq = q2; if (side) { qq.x = -qq.x; n.x = -n.x; } hv.p = sk.world(qq); hv.n = n; hv.u = .12f+.03f*std::cos(ph); hv.v = kFaceTop+.07f+.04f*std::sin(ph); hv.ao = .6f; cur.push_back((uint32_t)H.v.size()); H.v.push_back(hv); }
            rg.push_back(cur);
        }
        for (size_t r = 0; r+1 < rg.size(); ++r) for (int i = 0; i < ns; ++i) { tri(rg[r][i],rg[r][i+1],rg[r+1][i+1]); tri(rg[r][i],rg[r+1][i+1],rg[r+1][i]); }
    }
    // ---- eyeballs: uv is the front view of the ball, the shader draws the rest
    if (lod < 2) for (int side = 0; side < 2; ++side) {
        float sg = side ? -1.f : 1.f; Vec3 eC(sk.eC.x*sg,sk.eC.y,sk.eC.z); int ns = lod ? 10 : 20, nrr = lod ? 4 : 9; uint32_t base = (uint32_t)H.v.size();
        for (int r = 0; r <= nrr; ++r) for (int i = 0; i <= ns; ++i) {
            float a = std::pow((float)r/nrr,.9f)*1.72f, ph = 2*kPi*i/ns; Vec3 d(std::sin(a)*std::cos(ph),std::sin(a)*std::sin(ph),std::cos(a)); float bulge = .055f*std::exp(-sq(a/.40f)); HV h; h.p = sk.world(eC+d*(sk.eR+bulge)); h.n = d; h.region = prEye; h.cls = pcEye; h.u = .5f+.5f*d.x; h.v = .5f+.5f*d.y; h.zone = side ? 1.f : 0.f; h.ao = 1; h.jaw = a > 1.3f ? 1.f : 0.f; h.jaw = 0; H.v.push_back(h); }
        for (int r = 0; r < nrr; ++r) for (int i = 0; i < ns; ++i) { uint32_t a = base+r*(ns+1)+i, b = a+1, c = a+ns+1, d = c+1; tri(a,c,d); tri(a,d,b); }
    }
    // ---- teeth
    if (lod == 0) for (int up = 0; up < 2; ++up) {
        uint32_t base = (uint32_t)H.v.size(); int ns = 12;
        for (int j = 0; j < 3; ++j) for (int i = 0; i <= ns; ++i) { float s = -1+2.f*i/ns; float z = 8.95f+sk.f.muzzle-2.1f*s*s*std::fabs(s)-.5f*s*s-(up ? 0 : .18f); float y = up ? -5.75f-.5f*j : -6.95f-.42f*j+.1f; y += sk.f.mouthY; float bow = j == 1 ? .08f : 0; HV h; h.p = sk.world(Vec3(s*2.15f,y+(up ? -.05f : .12f),z+bow)); h.n = normalize(Vec3(s*1.2f,0,1)); h.region = prMouth; h.cls = pcTeeth; h.u = .42f+.20f*i/ns; h.v = up ? .875f+.02f*(2-j) : .925f+.02f*(2-j); h.jaw = up ? 0.f : 1.f; h.ao = .55f; H.v.push_back(h); }
        for (int j = 0; j < 2; ++j) for (int i = 0; i < ns; ++i) { uint32_t a = base+j*(ns+1)+i, b = a+1, c = a+ns+1, d = c+1; tri(a,b,d); tri(a,d,c); }
    }
    // wind everything by its normals
    for (size_t i = 0; i+2 < H.ix.size(); i += 3) { HV &a = H.v[H.ix[i]], &b = H.v[H.ix[i+1]], &c = H.v[H.ix[i+2]]; if (dot(cross(b.p-a.p,c.p-a.p),a.n+b.n+c.n) < 0) std::swap(H.ix[i+1],H.ix[i+2]); }
    H.opaque = H.ix.size();
    // ---- lashes (cards)
    if (lod < 2) for (int side = 0; side < 2; ++side) for (int low = 0; low < (lod ? 1 : 2); ++low) {
        float sg = side ? -1.f : 1.f; Vec3 eC(sk.eC.x*sg,sk.eC.y,sk.eC.z); int ns = lod ? 8 : 16; uint32_t base = (uint32_t)H.v.size(); float maxOpen = 0; for (int i = 0; i < 16; ++i) { float t = -1+2*i/15.f; maxOpen = std::max(maxOpen,sk.lidUp(t)-sk.lidLo(t)); }
        for (int i = 0; i <= ns; ++i) {
            float t = -.90f+1.86f*i/ns; float phi = std::acos(clampf(t,-1,1))*(low ? -1.f : 1.f); Vec3 A = sk.almond(phi); Vec3 q; float u = side ? .5f+.05f : .5f-.05f, v = .62f; q = Vec3(eC.x+sg*A.x,A.y,0);
            float rr = A.x*A.x+A.y*A.y; float zz = eC.z+std::sqrt(std::max(.05f,sq(1.36f)-rr)); if (rr > sq(1.15f)) { (void)u; (void)v; } q.z = zz+.01f;
            Vec3 outv = normalize(Vec3(sg*(A.x*.55f+.12f),low ? -.75f : .42f,1.0f)); float len = (low ? .28f : (sk.f.sex ? .78f : .58f))*(.55f+.45f*sst(-.9f,.3f,t))*(1-.25f*sst(.8f,1.f,t)); Vec3 curl(0,low ? -.5f : .9f,0); float open = (sk.lidUp(t)-sk.lidLo(t))/maxOpen;
            for (int j = 0; j < 3; ++j) { float s = j*.5f; Vec3 p = q+outv*(len*s)+curl*(len*.55f*s*s); HV h; h.p = sk.world(p); h.n = normalize(Vec3(sg*A.x*.4f,.6f,.7f)); h.region = prHair; h.cls = pcLash; h.u = .20f+.20f*i/ns; h.v = (low ? .935f : .865f)+.055f*s; if (low) h.ll = open; else h.lu = open; h.ao = 1; H.v.push_back(h); }
        }
        for (int i = 0; i < ns; ++i) for (int j = 0; j < 2; ++j) { uint32_t a = base+i*3+j, b = a+1, c = a+3, d = c+1; for (uint32_t q : {a,b,d,a,d,c}) H.ix.push_back(q); }
    }
    (void)k;
    headTangents(H);
}

// -------------------------------------------------------------- the faces ---
inline FaceP archetype(int sex, int i) {
    FaceP p; p.sex = sex; Rng r(977u*(i+1)+(sex ? 50021u : 17u)); p.tone = i%4; auto n = [&](float s) { return clampf(r.n(),-1.6f,1.6f)*s; };
    if (sex) { p.brow = .15f+n(.12f); p.jawW = .905f+n(.03f); p.chinW = .84f+n(.06f); p.jawY = .35f+n(.15f); p.chinZ = -.25f+n(.15f); p.chinY = .28f+n(.18f); p.zygW = 1.0f+n(.025f); p.lipU = 1.12f+n(.16f); p.lipL = 1.10f+n(.14f); p.noseW = .88f+n(.05f); p.noseZ = -.18f+n(.14f); p.tipR = .92f+n(.06f); p.tipUp = .16f+n(.10f); p.eyeO = 1.06f+n(.05f); p.eyeW = 1.02f+n(.03f); p.browY = .10f+n(.12f); p.muzzle = -.05f; p.mouthW = .97f+n(.04f); p.fat = .15f+n(.18f); p.tilt = .06f+n(.03f); }
    else     { p.brow = .95f+n(.25f); p.jawW = 1.0f+n(.045f); p.chinW = 1.0f+n(.09f); p.jawY = n(.25f); p.chinZ = n(.22f); p.chinY = n(.28f); p.zygW = 1+n(.03f); p.lipU = .92f+n(.16f); p.lipL = .95f+n(.15f); p.noseW = 1+n(.06f); p.noseZ = .10f+n(.20f); p.tipR = 1+n(.08f); p.tipUp = n(.14f); p.eyeO = .98f+n(.06f); p.eyeW = 1+n(.03f); p.browY = -.05f+n(.12f); p.mouthW = 1.03f+n(.05f); p.fat = n(.22f); p.tilt = .03f+n(.03f); p.hump = std::max(0.f,n(.4f)); }
    p.noseL = n(.25f); p.mouthY = n(.15f); p.eyeX = 3.15f+n(.07f); p.eyeZ = n(.12f); p.fold = 1+n(.25f); p.droop = std::max(0.f,n(.4f)); p.fore = n(.35f);
    switch (p.tone) {
        case 1: p.epi = .75f+.2f*r.f(); p.fold = .45f+.35f*r.f(); p.bridge = .5f; p.noseZ -= .28f; p.noseW *= 1.07f; p.brow *= .7f; p.zygW += .03f; p.zygZ = .25f; p.eyeZ += .28f; p.tilt += .05f; p.eyeO *= .92f; p.hump = 0; p.fat += .15f; break;
        case 2: p.noseW *= 1.26f; p.tipR *= 1.12f; p.bridge = .55f; p.noseZ -= .25f; p.lipU *= 1.42f; p.lipL *= 1.32f; p.muzzle += .38f; p.zygZ = .12f; p.hump = 0; p.eyeZ += .10f; break;
        case 3: p.noseW *= 1.06f; p.noseL += .12f; p.bridge = 1.15f; p.hump += sex ? .15f : .4f; p.lipU *= 1.08f; p.eyeO *= 1.03f; p.eyeW *= 1.03f; break;
        default: p.bridge = 1.1f; p.noseZ += .05f; break;
    }
    if (i >= 8) { p.age = .55f+.45f*r.f(); p.droop += .35f; p.fat += .25f*r.f(); p.lipU *= .85f; p.lipL *= .88f; p.noseL += .18f; p.jawY -= .1f; }
    return p;
}
static const int kShapes = 12;
} // namespace pp
