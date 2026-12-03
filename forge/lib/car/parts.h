// From tools/city_cars of the city sessions (wip/city-sessions, 1 December), our own code;
// moved into the forge unchanged except for namespace cc.
// parts.h - everything that is not skin: lamps, mirrors, handles, wipers, plates,
// wheel wells, the cabin and whoever sits in it.
#pragma once
#include "wheels.h"
namespace cc {

inline Mesh place(Mesh m, const Vec3& p, const Vec3& x, const Vec3& y, const Vec3& z) { for (MV& q : m.v) { q.p = p+x*q.p.x+y*q.p.y+z*q.p.z; q.n = normalizeSafe(x*q.n.x+y*q.n.y+z*q.n.z,y); q.t = x*q.t.x+y*q.t.y+z*q.t.z; } m.orient(); return m; }
inline void cockpitOf(const Design& d, Vec3& hub, Vec3& axis, Vec3& pb, Vec3& pg) {
    // the same offsets the seated pose is solved with (vehicle/Locators.h)
    hub = d.hip+Vec3(0,.34f,.40f); axis = normalize(Vec3(0,.42f,-.91f)); pb = d.hip+Vec3(-.13f,-.20f,.60f); pg = d.hip+Vec3(.10f,-.19f,.62f);
}

// ------------------------------------------------------------------ lamps ---
// the point of the skin at height y and corner coordinate u
inline Vec3 cornerPoint(const Builder& b, float u, float y, bool front) {
    const Design& d = b.d; float lo = 0, hi = d.W*.5f; Vec3 best;
    auto uAt = [&](const Vec3& p) { return front ? b.uFront(p) : b.uRear(p); };
    float xm = d.W*.5f-.02f; Vec3 pe; for (int k = 0; k < 40; ++k) { float z = front ? b.frontZ(xm,y) : b.rearZ(xm,y); pe = Vec3(xm,y,z); if (z != 0 && std::fabs(z) > d.wb*.5f-.3f) break; xm -= .01f; }
    if (u <= uAt(pe)) { hi = xm; for (int k = 0; k < 26; ++k) { float x = (lo+hi)*.5f; Vec3 p(x,y,front ? b.frontZ(x,y) : b.rearZ(x,y)); if (uAt(p) < u) lo = x; else hi = x; best = p; } return best; }
    float za = pe.z, zb = front ? d.wb*.5f-.3f : -d.wb*.5f+.3f; for (int k = 0; k < 26; ++k) { float z = (za+zb)*.5f; Vec3 p(b.outX(y,z),y,z); if (uAt(p) < u) za = z; else zb = z; best = p; } return best;
}
struct LampPlan { std::vector<V2> mod; float modR = .034f; std::vector<V2> bar; std::vector<V2> ind; std::vector<V2> rev; bool ring = false; float depth = .05f; };

inline void lampBowl(Builder& b, Skin& s, bool front, uint8_t mat, float depth) {
    if (LOD == 2) depth = .006f;
    for (auto& r : s.regs) { if (r.n != (front ? "head" : "tail")) continue; Field f = r.s; Mesh m = clip(b.F, s.base, [=](const Vec3& p) { return f(p)-.004f; }); DecOpt o; o.err = LOD == 0 ? 8e-4f : 3e-3f; o.maxEdge = .12f; o.spread = .6f; o.border = 100; decimate(&b.F,m,o); if (m.empty()) continue;
        // pushed in, and the rim of it carried back out to the skin
        auto L = loops(m); std::vector<uint32_t> rim; Mesh w; for (auto& l : L) { uint32_t n = (uint32_t)l.size(); uint32_t b0 = (uint32_t)w.v.size(); for (int q = 0; q < 2; ++q) for (uint32_t k : l) { MV v = m.v[k]; v.p = v.p-v.n*(q ? depth : .002f); v.mat = mat; v.ao = q ? .6f : .9f; w.v.push_back(v); } Vec3 c(0,0,0); for (uint32_t k : l) c = c+m.v[k].p; c = c*(1.f/n);
            for (uint32_t k = 0; k < n; ++k) { for (int q = 0; q < 2; ++q) { MV& v = w.v[b0+q*n+k]; Vec3 in = c-v.p; in = in-v.n*dot(in,v.n); v.n = normalizeSafe(in,v.n); } uint32_t k2 = (k+1)%n; for (uint32_t t : {b0+k,b0+k2,b0+n+k2,b0+k,b0+n+k2,b0+n+k}) w.i.push_back(t); } }
        w.orient(); for (MV& v : m.v) { v.p = v.p-v.n*depth; v.mat = mat; v.ao = .55f; } int side = r.lamp&L_RIGHT ? 1 : 0; b.out.add(P_LAMP+(front ? 0 : 2)+side,m); b.out.add(P_LAMP+(front ? 0 : 2)+side,w); }
}
inline void addLampUnits(Builder& b, const LampPlan& p, bool front) {
    Design& d = b.d; int part = P_LAMP+(front ? 0 : 2); uint8_t sd = L_RIGHT|(front ? 0 : L_REAR); if (LOD == 2) {
        if (!p.mod.empty() || !p.bar.empty()) { V2 q = !p.mod.empty() ? p.mod[0] : p.bar[p.bar.size()/2]; Vec3 c = cornerPoint(b,q.x,q.y,front); Vec3 n = b.nAt(c); Mesh m = rbox(Vec3(.06f,.030f,.008f),0,front ? M_HEADBULB : M_TAILBULB); m = place(m,c-n*.004f,normalizeSafe(cross(Vec3(0,1,0),n),Vec3(1,0,0)),Vec3(0,1,0),n); m.lamp((front ? L_HEAD : L_TAILBRAKE)|sd); b.out.addLR(part,part+1,m); }
        return; }
    for (V2 q : p.mod) {
        Vec3 c = cornerPoint(b,q.x,q.y,front), n = b.nAt(c); Vec3 ax = normalize(front ? Vec3(n.x*.35f,0,1) : Vec3(n.x*.35f,0,-1)); Vec3 base = c-n*(p.depth*.62f); Vec3 yx = Vec3(0,1,0), zx = cross(ax,yx); float R = p.modR; Mesh m;
        if (front) { // a projector: bright bowl, dark shroud, glass ball
            Mesh bowl = lathe({ {-.020f,R*.30f},{-.010f,R*.75f},{.006f,R*.98f},{.012f,R*1.06f,true},{.010f,R*1.14f},{-.012f,R*1.16f} },28,M_CHROME); m.add(bowl); Mesh lens = lathe({ {.020f,.0004f},{.0185f,R*.28f},{.014f,R*.54f},{.006f,R*.74f},{-.006f,R*.84f} },28,M_HEADBULB); lens.lamp(L_HEAD|sd); m.add(lens); Mesh ring = lathe({ {.004f,R*.86f},{.0075f,R*.90f},{.004f,R*.96f} },28,M_GLOSS); m.add(ring);
        } else { Mesh lens = lathe({ {.010f,.0004f},{.009f,R*.5f},{.005f,R*.86f},{0,R} },24,M_TAILBULB); lens.lamp(L_BRAKE|sd); m.add(lens); Mesh ring = lathe({ {.002f,R*1.02f},{.008f,R*1.06f},{.002f,R*1.14f} },28,M_TAILBULB); ring.lamp(L_TAIL|sd); m.add(ring); }
        b.out.addLR(part,part+1,place(m,base,ax,yx,zx));
    }
    auto strip = [&](const std::vector<V2>& k, float hw, float ht, uint8_t mat, uint8_t lamp, float in) { if (k.size() < 2) return; std::vector<Vec3> pts, up; for (size_t i = 0; i+1 < k.size(); ++i) for (int j = 0; j < 6; ++j) { V2 q = k[i]+(k[i+1]-k[i])*(j/6.f); Vec3 c = cornerPoint(b,q.x,q.y,front); pts.push_back(c-b.nAt(c)*in); } { Vec3 c = cornerPoint(b,k.back().x,k.back().y,front); pts.push_back(c-b.nAt(c)*in); } Vec3 n = b.nAt(pts[pts.size()/2]); Mesh m = sweep(pts,hw,ht,mat,false,n,8,.6f); m.lamp(lamp|sd); b.out.addLR(part,part+1,m); };
    strip(p.bar,.0065f,.0045f,front ? M_HEADBULB : M_TAILBULB,front ? L_DRL : L_TAILBRAKE,p.depth*.42f);
    strip(p.ind,.0060f,.0040f,M_INDBULB,L_IND,p.depth*.50f);
    strip(p.rev,.0075f,.0050f,M_REVBULB,L_REV,p.depth*.45f);
    if (front && LOD == 0) for (size_t k = 0; k < p.mod.size(); ++k) { V2 q = p.mod[k]; Vec3 c = cornerPoint(b,q.x+p.modR*1.9f,q.y,front); Vec3 n = b.nAt(c); Mesh f = rbox(Vec3(.006f,p.modR*.95f,.012f),.003f,M_CHROME); b.out.addLR(part,part+1,place(f,c-n*(p.depth*.7f),cross(Vec3(0,1,0),n),Vec3(0,1,0),n)); }
}
// three evenly spread points of a lamp outline band: helper for plans
inline std::vector<V2> bandOf(const Builder& b, const std::vector<Design::LP2>& k, bool front, float lo, float u0, float u1, int n) {
    Shape s = b.lampShape(k,front); std::vector<V2> o; for (int i = 0; i < n; ++i) { float u = lerpf(s.lo.x,s.hi.x,lerpf(u0,u1,(float)i/(n-1))); float y0 = 1e9f, y1 = -1e9f; for (int j = 0; j <= 60; ++j) { float y = lerpf(s.lo.y,s.hi.y,j/60.f); if (s(u,y) < -.004f) { y0 = std::min(y0,y); y1 = std::max(y1,y); } } if (y0 > y1) continue; o.push_back(V2(u,lerpf(y0,y1,lo))); } return o;
}

// --------------------------------------------------------------- exterior ---
inline void addMirror(Builder& b, float y, float z, float w, float h, float dp, bool tall = false) {
    Design& d = b.d; float x = b.outX(y-.01f,z); Vec3 c(x+w*.62f+.035f,y+h*.40f,z-.02f); Mesh m; int nu = 24, nv = 14; float pw = tall ? .45f : .62f;
    Mesh shell = gridOf(nu,nv,M_PAINT,[&](float u, float v) { float a = 2*kPi*u, t = kPi*(v*.5f); float cs = std::cos(a), sn = std::sin(a); float rx = signf(cs)*std::pow(std::fabs(cs),pw)*w*.5f, ry = signf(sn)*std::pow(std::fabs(sn),pw)*h*.5f; float k = std::pow(std::sin(t),.75f); return c+Vec3(rx*k,ry*k,dp*.62f*std::cos(t)-dp*.1f); },true);
    for (MV& q : shell.v) if (q.p.y < c.y-h*.26f) q.mat = M_PLASTIC; { std::vector<uint32_t> ni = shell.i; for (size_t t = 0; t+2 < ni.size(); t += 3) { uint8_t a = shell.v[ni[t]].mat, e = shell.v[ni[t+1]].mat, g = shell.v[ni[t+2]].mat; uint8_t wn = (a == e || a == g) ? a : e; for (int k = 0; k < 3; ++k) if (shell.v[ni[t+k]].mat != wn) { MV q = shell.v[ni[t+k]]; q.mat = wn; ni[t+k] = (uint32_t)shell.v.size(); shell.v.push_back(q); } } shell.i = ni; }
    { Vec3 n0(0,0,1); for (MV& q : shell.v) { (void)q; } Vec3 g = cross(shell.v[shell.i[1]].p-shell.v[shell.i[0]].p,shell.v[shell.i[2]].p-shell.v[shell.i[0]].p); (void)g; (void)n0; for (MV& q : shell.v) { Vec3 o = q.p-c; o.z += dp*.1f; if (dot(o,q.n) < 0) q.n = q.n*-1.f; } shell.orient(); }
    m.add(shell);
    std::vector<V2> o; for (int k = 0; k < 28; ++k) { float a = 2*kPi*k/28, cs = std::cos(a), sn = std::sin(a); o.push_back(V2(signf(cs)*std::pow(std::fabs(cs),pw)*w*.5f,signf(sn)*std::pow(std::fabs(sn),pw)*h*.5f)); } Shape so; so.p = o; so.finish();
    { Mesh back = extrude(so,.006f,.004f,M_PLASTIC); back = place(back,c+Vec3(0,0,-dp*.1f-.004f),Vec3(1,0,0),Vec3(0,1,0),Vec3(0,0,1)); m.add(back); Mesh gl = extrude(so.grown(-.009f),.002f,.001f,M_MIRROR); gl = place(gl,c+Vec3(0,0,-dp*.1f-.0115f),Vec3(1,0,0),Vec3(0,1,0),Vec3(0,0,1)); m.add(gl); }
    if (LOD < 2) { std::vector<Vec3> p = smoothPath({ Vec3(x-.03f,y-.004f,z),Vec3(x+.02f,y+.002f,z),Vec3(x+w*.25f+.02f,y+h*.06f,z-.005f) },4); m.add(sweep(p,.022f,.013f,M_PLASTIC,false,Vec3(0,1,0),10,.7f)); Mesh foot = rbox(Vec3(.010f,.028f,.050f),.008f,M_PLASTIC); foot.move(Vec3(x-.004f,y-.004f,z)); m.add(foot);
        std::vector<Vec3> q; for (int k = 0; k <= 8; ++k) { float a = lerpf(-.1f,.95f,k/8.f); q.push_back(c+Vec3(std::sin(a*1.5f)*w*.49f,-h*.10f,std::cos(a*1.5f)*dp*.50f-dp*.1f)); } Mesh ind = sweep(q,.0035f,.0025f,M_INDBULB,false,Vec3(0,1,0),6); ind.lamp(L_IND|L_RIGHT); m.add(ind); }
    b.out.addLR(P_PANEL+PA_MIRL,P_PANEL+PA_MIRR,m); (void)d;
}
inline void addHandle(Builder& b, int partL, int partR, float y, float z, float len = .105f, int kind = 0) {
    if (LOD == 2) return; float x = b.outX(y,z); Vec3 p(x,y,z), n = b.nAt(p); Vec3 f = normalize(Vec3(0,0,1)-n*n.z), up = cross(n,f)*1.f; if (up.y < 0) up = up*-1.f;
    Mesh m; Mesh cup = lathe({ {-.012f,.0004f},{-.011f,.022f},{.0006f,.040f},{.0010f,.041f} },20,M_PLASTIC); cup.scale(Vec3(1,.62f,1.15f)); Mesh cm = place(cup,p-n*.0003f,n,up,f); for (MV& q : cm.v) q.mat = M_PAINT; m.add(cm);
    uint8_t mat = kind == 2 ? M_CHROME : kind == 1 ? M_PLASTIC : M_PAINT;
    std::vector<Vec3> k; for (int i = 0; i <= 10; ++i) { float t = i/10.f, s = t*2-1; float out = .030f*(1-std::pow(std::fabs(s),4.f))+.002f; Vec3 q(0,0,0); float zz = z+s*len; float xx = b.outX(y+.004f,zz); q = Vec3(xx,y+.004f,zz)+n*out; k.push_back(q); }
    m.add(sweep(k,.0125f,.0075f,mat,false,n,10,.6f)); b.out.addLR(partL,partR,m);
}
inline void addWiper(Builder& b, Vec3 pivot, float len, float ang, float side) {
    if (LOD == 2) return; Design& d = b.d; auto onGlass = [&](float x, float y, float off) { float z = d.wsBase.x+.35f; for (int k = 0; k < 120; ++k) { float v = b.house(Vec3(x,y,z)); if (v < 2e-5f) break; z -= std::max(v*.8f,1e-4f); } Vec3 p(x,y,z); Vec3 n = normalOf(b.house,p); return p+n*off; };
    std::vector<Vec3> arm, blade; float ca = std::cos(ang), sa = std::sin(ang); for (int k = 0; k <= 8; ++k) { float t = k/8.f; arm.push_back(onGlass(pivot.x+side*ca*len*.62f*t,pivot.y+sa*len*.62f*t,.020f+.016f*std::sin(kPi*t))); } for (int k = 0; k <= 12; ++k) { float t = k/12.f; blade.push_back(onGlass(pivot.x+side*ca*len*(.16f+.84f*t),pivot.y+sa*len*(.16f+.84f*t)+.012f,.010f)); }
    b.out.add(P_SHELL,sweep(arm,.011f,.005f,M_PLASTIC,false,Vec3(0,1,0),8,.6f,true,[](float t) { return 1.f-.45f*t; })); b.out.add(P_SHELL,sweep(blade,.0065f,.0085f,M_RUBBER,false,Vec3(0,1,0),6)); Mesh c = lathe({ {.020f,.0004f},{.018f,.014f},{0,.018f} },14,M_PLASTIC); b.out.add(P_SHELL,place(c,onGlass(pivot.x,pivot.y,.0f),normalize(Vec3(0,.8f,.6f)),Vec3(1,0,0),normalize(cross(Vec3(0,.8f,.6f),Vec3(1,0,0)))));
}
inline void addPlate(Builder& b, int part, const Vec3& p, float tilt, bool rear) {
    if (LOD == 2) return; Mesh pl = rbox(Vec3(.152f,.076f,.0016f),.0014f,M_PLATE,1); for (MV& q : pl.v) { bool face = q.n.z > .5f; float u = q.p.x/.304f+.5f, v = .5f-q.p.y/.152f; if (rear) u = u; q.u = (A_PLATES.x0+(face ? lerpf(2,126,u) : 4))/2048.f; q.v = (A_PLATES.y0+(face ? lerpf(1,63,v) : 4))/2048.f; q.t = Vec3(1,0,0); q.tw = -1; }
    Mesh fr = rbox(Vec3(.160f,.084f,.004f),.003f,M_PLASTIC,1); fr.move(Vec3(0,0,-.005f)); pl.add(fr); Quat r = Quat::rotY(rear ? kPi : 0); for (int k = 0; k < 2; ++k) { Mesh s = lathe({ {.0025f,.0004f},{.002f,.005f},{0,.006f} },8,M_STEEL); s.rot(Quat::rotY(-kPi*.5f)); s.move(Vec3(k ? .10f : -.10f,.058f,.0018f)); pl.add(s); }
    pl.rot(Quat::rotX(rear ? -tilt : tilt)); pl.rot(r); pl.move(p); b.out.add(part,pl);
}
inline void addWells(Builder& b) {
    Design& d = b.d; for (int f = 0; f < 2; ++f) { float zc = f ? d.wb*.5f : -d.wb*.5f, Ra = b.archRadius(f != 0)+.012f, tr = (f ? d.tF : d.tR)*.5f, x0 = tr-.33f; float yc = d.R+d.archY; int n = seg(28,8);
        Mesh m; for (int k = 0; k <= n; ++k) { float t = (float)k/n, a = lerpf(-.28f,kPi+.28f,t); float y = yc+std::sin(a)*Ra, z = zc+std::cos(a)*Ra; y = std::max(y,d.clr-.01f); float x1 = std::max(x0+.05f,b.outX(std::max(y,.30f),z)-.020f); for (int j = 0; j < 3; ++j) { MV v; float x = j == 0 ? x0 : j == 1 ? lerpf(x0,x1,.6f) : x1; v.p = Vec3(x,y,z); v.n = normalizeSafe(Vec3(0,yc-y,zc-z),Vec3(0,-1,0)); v.mat = M_UNDER; v.ao = .5f; m.v.push_back(v); } }
        for (int k = 0; k < n; ++k) for (int j = 0; j < 2; ++j) { uint32_t a = k*3+j; for (uint32_t q : {a,a+1,a+4,a,a+4,a+3}) m.i.push_back(q); } m.orient();
        uint32_t c = (uint32_t)m.v.size(); MV v; v.p = Vec3(x0,yc,zc); v.n = Vec3(1,0,0); v.mat = M_UNDER; v.ao = .4f; m.v.push_back(v); uint32_t s = (uint32_t)m.v.size(); for (int k = 0; k <= n; ++k) { MV w = m.v[k*3]; w.n = Vec3(1,0,0); m.v.push_back(w); } for (int k = 0; k < n; ++k) for (uint32_t q : {c,s+k,s+k+1}) m.i.push_back(q); m.orient(); b.out.both(P_SHELL,m); }
    // the floor between the wells, so there is never a hole to look through
    Mesh fl = rbox(Vec3(std::min(d.tF,d.tR)*.5f-.30f,.012f,(d.zF()-d.zT())*.5f-.30f),0,M_UNDER); fl.move(Vec3(0,d.clr+.035f,(d.zF()+d.zT())*.5f)); b.out.add(P_SHELL,fl);
    Mesh f2 = rbox(Vec3(d.W*.5f-.16f,.012f,d.wb*.5f-d.R-.14f),0,M_UNDER); f2.move(Vec3(0,d.clr+.050f,0)); b.out.add(P_SHELL,f2);
}
inline void addExhaust(Builder& b, float x, float y, float r, float rx = 1.f, int n = 1, float z = 0) {
    if (LOD == 2) return; Design& d = b.d; float zt = z != 0 ? z : b.rearZ(x,std::max(y,.30f)); for (int k = 0; k < n; ++k) { Mesh m = lathe({ {-.16f,r*.94f},{.010f,r},{.016f,r*.97f},{.014f,r*.88f,true},{-.02f,r*.84f},{-.14f,r*.80f},{-.15f,.0005f} },24,M_CHROME); for (MV& q : m.v) if (q.p.x < -.015f && std::sqrt(q.p.y*q.p.y+q.p.z*q.p.z) < r*.87f) q.mat = M_BLACKHOLE; m.rot(Quat::rotY(kPi*.5f)); m.rot(Quat::rotY(kPi)); m.scale(Vec3(rx,1,1)); m.rot(Quat::rotY(0)); float off = (k-(n-1)*.5f)*r*2.25f*rx; m.move(Vec3(x+off,y,zt+.005f)); Vec3 lo, hi; m.bounds(lo,hi); m.orient(); b.out.both(P_SHELL,m); } d.exhaust[0] = Vec3(-x,y,zt); d.exhaust[1] = Vec3(x,y,zt);
}
inline void addFin(Builder& b, float z) { if (LOD == 2) return; float y = b.topYat(0,z); Mesh m = gridOf(10,10,M_PAINT,[&](float u, float v) { float a = 2*kPi*u; float h = v; float L = lerpf(.085f,.022f,h), w = lerpf(.024f,.004f,std::pow(h,.8f)); return Vec3(std::cos(a)*w,y-.004f+.052f*std::sin(h*kPi*.5f),z-.020f*h*2.2f+std::sin(a)*L); },false); m.orient(); Vec3 c(0,y,z); for (MV& q : m.v) if (dot(q.n,Vec3(q.p.x,.02f,0)) < 0 && std::fabs(q.p.x) > .002f) q.n = q.n*-1.f; m.orient(); b.out.add(P_SHELL,m); }
// a patch of skin with a decal on it, lying a hair proud
inline void decal(Builder& b, Skin& s, int part, const Field& where, const std::function<V2(const Vec3&)>& uv, const AR& r, const Vec3& ux) {
    if (LOD == 2) return; Mesh m = clip(b.F,s.base,where); if (m.empty()) return; DecOpt o; o.err = 6e-4f; o.maxEdge = .25f; o.spread = .5f; o.border = 200; decimate(&b.F,m,o); for (MV& q : m.v) { V2 t = uv(q.p); q.p = q.p+q.n*.0008f; q.u = lerpf(r.u0(),r.u1(),saturate(t.x)); q.v = lerpf(r.v0(),r.v1(),saturate(t.y)); q.mat = M_DECAL; q.t = normalizeSafe(ux-q.n*dot(ux,q.n),ux); q.tw = dot(cross(q.n,q.t),Vec3(0,-1,0)) < 0 ? -1.f : 1.f; } b.out.add(part,m);
}
inline void badge(Builder& b, int part, const Vec3& p, const Vec3& n, float r) { if (LOD == 2) return; Vec3 up = normalizeSafe(Vec3(0,1,0)-n*n.y,Vec3(0,1,0)), x = cross(up,n); Mesh m = lathe({ {.0045f,.0004f},{.0042f,r*.80f},{.0050f,r*.88f},{.0045f,r*.97f},{0,r} },28,M_CHROME); m.add(lathe({ {.0050f,.0004f},{.0048f,r*.80f} },28,M_GLOSS)); m = place(m,p,n,up,x); Shape w; w.p = { V2(-.62f,.30f),V2(0,.02f),V2(.62f,.30f),V2(.42f,-.08f),V2(0,-.48f),V2(-.42f,-.08f) }; for (V2& q : w.p) q = q*r; w.finish(); Mesh k = extrude(w,.0012f,.0006f,M_CHROME,false); k = place(k,p+n*.0056f,x*-1.f,up,n); m.add(k); b.out.add(part,m); }
// a grille of horizontal bars in a front opening
inline void bars(Builder& b, int part, float x0, float x1, float y0, float y1, int n, float depth, uint8_t mat, float ht = .006f, bool vert = false, float back = .03f) {
    if (LOD == 2) return; for (int k = 0; k < n; ++k) { float t = n > 1 ? (k+.5f)/n : .5f; std::vector<Vec3> p; int m = 14; for (int i = 0; i <= m; ++i) { float s = (float)i/m; float x = vert ? lerpf(x0,x1,t) : lerpf(x0,x1,s), y = vert ? lerpf(y0,y1,s) : lerpf(y0,y1,t); float ax = std::fabs(x); const Design& d = b.d; float z = d.noseZ(y)-d.bowF*std::pow(ax/(d.W*.5f),d.powF); p.push_back(Vec3(x,y,z-back)); } b.out.add(part,sweep(p,vert ? ht : depth,vert ? depth : ht,mat,false,Vec3(0,1,0),8,.5f)); }
}
inline void meshPanel(Builder& b, int part, float x0, float x1, float y0, float y1, float back, const AR& r, float rep = .12f) {
    if (LOD == 2) return; const Design& d = b.d; int nx = std::max(1,(int)((x1-x0)/rep+.5f)), ny = std::max(1,(int)((y1-y0)/rep+.5f)); for (int j = 0; j < ny; ++j) for (int i = 0; i < nx; ++i) { float xa = lerpf(x0,x1,(float)i/nx), xb = lerpf(x0,x1,(float)(i+1)/nx), ya = lerpf(y0,y1,(float)j/ny), yb = lerpf(y0,y1,(float)(j+1)/ny); Mesh m = gridOf(3,1,M_ATLAS,[&](float u, float v) { float x = lerpf(xa,xb,u), y = lerpf(ya,yb,v); return Vec3(x,y,d.noseZ(y)-d.bowF*std::pow(std::fabs(x)/(d.W*.5f),d.powF)-back); },false,false); for (MV& q : m.v) { if (q.n.z < 0) q.n = q.n*-1.f; q.v = 1-q.v; q.t = Vec3(1,0,0); q.tw = -1; } m.orient(); toRect(m,r); b.out.add(part,m); }
}

// ---------------------------------------------------------------- the cabin ---
inline float rboxSdf(const Vec3& p, const Vec3& h, float r) { Vec3 q(std::fabs(p.x)-h.x+r,std::fabs(p.y)-h.y+r,std::fabs(p.z)-h.z+r); Vec3 o(std::max(q.x,0.f),std::max(q.y,0.f),std::max(q.z,0.f)); return length(o)+std::min(std::max(q.x,std::max(q.y,q.z)),0.f)-r; }
inline float capSdf(const Vec3& p, const Vec3& a, const Vec3& b, float r0, float r1) { Vec3 d = b-a, w = p-a; float t = saturate(dot(w,d)/std::max(1e-9f,dot(d,d))); return length(w-d*t)-lerpf(r0,r1,t); }
// origin: the hip point of whoever sits here
inline Mesh seatMesh(int kind, float width, int lod) {   // 0 normal, 1 sport, 2 bench (width), 3 van
    float hw = width*.5f, rec = kind == 3 ? .22f : kind == 1 ? .42f : .36f; float bolster = kind == 1 ? .060f : kind == 2 ? .012f : .030f; float bh = kind == 1 ? .60f : .58f;
    Vec3 pv(0,-.115f,-.115f); Quat q = Quat::rotX(-rec);
    Field f = [=](const Vec3& p) {
        Vec3 c = p-Vec3(0,-.165f,.12f); c = rotate(Quat::rotX(.10f),c); float ax = std::fabs(p.x);
        float s = rboxSdf(c,Vec3(hw,.062f,.255f),.050f)-bolster*sst(hw-.11f,hw-.03f,ax)*(1-sst(.16f,.26f,std::fabs(c.z)))+.010f*(1-sst(0,hw-.10f,ax));
        Vec3 k = rotate(conjugate(q),p-pv); float t = k.y/bh; float w = hw*(kind == 2 ? 1.f : lerpf(1.f,.86f,sst(.4f,1.f,t))); float b2 = rboxSdf(k-Vec3(0,bh*.5f,-.055f),Vec3(w,bh*.5f,.060f),.052f)-bolster*1.15f*sst(hw-.11f,hw-.03f,ax)*sst(.05f,.2f,t)*(1-sst(.62f,.95f,t))*(k.z > -.08f ? 1.f : 0.f)-.012f*bump(t,.30f,.18f)*(k.z > -.06f ? 1.f : 0.f);
        s = smin(s,b2,.030f);
        if (kind != 2) { Vec3 h = k-Vec3(0,bh+.115f,-.045f); s = std::min(s,rboxSdf(h,Vec3(.125f,.085f,.048f),.044f)); s = std::min(s,std::min(capSdf(Vec3(std::fabs(k.x),k.y,k.z),Vec3(.065f,bh-.04f,-.055f),Vec3(.065f,bh+.06f,-.05f),.0065f,.0065f),9.f)); }
        else for (int e = -1; e <= 1; e += 2) { Vec3 h = k-Vec3(e*hw*.52f,bh+.085f,-.05f); s = std::min(s,rboxSdf(h,Vec3(.12f,.065f,.040f),.036f)); }
        return s; };
    Mesh m; surfaceNets(f,Vec3(-hw-.1f,-.30f,-.55f),Vec3(hw+.1f,.80f,.45f),lod == 0 ? .016f : .024f,m); DecOpt o; o.err = lod == 0 ? 1.6e-3f : lod == 1 ? 5e-3f : 1.5e-2f; o.maxEdge = .3f; o.spread = lod == 0 ? .55f : lod == 1 ? .9f : 1.3f; decimate(&f,m,o);
    for (MV& v : m.v) { Vec3 k = rotate(conjugate(q),v.p-pv); bool back = k.y > .02f && v.p.y > -.10f; float ax = std::fabs(v.p.x); bool bol = kind == 2 ? (ax > hw-.06f) : (ax > hw-.105f); bool rear = back && k.z < -.07f; bool under = v.p.y < -.24f; float vv = back ? 1-saturate(k.y/(bh+.2f)) : saturate((.40f-v.p.z)/.52f); float uu = saturate(v.p.x/width+.5f); if (kind == 2) uu = fr(uu*2.f*.999f); const AR& r = bol ? A_SEATB : A_SEAT; v.mat = (bol || rear || under) ? M_SEAT2 : M_SEAT; v.u = lerpf(r.u0(),r.u1(),.02f+.96f*uu); v.v = lerpf(r.v0(),r.v1(),.02f+.96f*vv); v.t = normalizeSafe(Vec3(1,0,0)-v.n*v.n.x,Vec3(0,0,1)); Vec3 dn = back ? rotate(q,Vec3(0,-1,0)) : Vec3(0,0,-1); v.tw = dot(cross(v.n,v.t),dn) < 0 ? -1.f : 1.f; }
    // one material and one atlas rectangle per triangle
    std::vector<uint32_t> ni = m.i; for (size_t t = 0; t+2 < ni.size(); t += 3) { uint8_t a = m.v[ni[t]].mat, e = m.v[ni[t+1]].mat, g = m.v[ni[t+2]].mat; float umx = std::max(m.v[ni[t]].u,std::max(m.v[ni[t+1]].u,m.v[ni[t+2]].u)), umn = std::min(m.v[ni[t]].u,std::min(m.v[ni[t+1]].u,m.v[ni[t+2]].u)); bool mix = !(a == e && e == g) || umx-umn > .12f; if (!mix) continue; uint32_t r0 = ni[t]; if (a != e && e == g) r0 = ni[t+1]; for (int k = 0; k < 3; ++k) { MV q2 = m.v[ni[t+k]]; q2.mat = m.v[r0].mat; q2.u = m.v[r0].u+(k-1)*.004f; q2.v = m.v[r0].v+(k&1)*.004f; ni[t+k] = (uint32_t)m.v.size(); m.v.push_back(q2); } } m.i = ni; return m;
}
inline const Mesh& seatCached(int kind, float w, int lod) { static std::vector<std::pair<std::string,Mesh>> c; std::string k = std::to_string(kind)+"_"+std::to_string((int)(w*1000))+"_"+std::to_string(lod); for (auto& e : c) if (e.first == k) return e.second; c.push_back({k,seatMesh(kind,w,lod)}); return c.back().second; }

inline Mesh driverMesh(int lod) {       // origin at the hip; a seated person, hands at ten to two
    auto f = [](const Vec3& p) { float s = 9; Vec3 a(std::fabs(p.x),p.y,p.z);
        s = std::min(s,capSdf(p,Vec3(0,.02f,-.02f),Vec3(0,.20f,-.07f),.150f,.145f)); s = smin(s,capSdf(p,Vec3(0,.22f,-.07f),Vec3(0,.42f,-.12f),.150f,.130f),.06f); s = smin(s,capSdf(a,Vec3(.06f,.43f,-.12f),Vec3(.165f,.42f,-.11f),.070f,.060f),.05f);
        s = smin(s,capSdf(p,Vec3(0,.46f,-.12f),Vec3(0,.56f,-.09f),.052f,.052f),.03f); Vec3 h = p-Vec3(0,.655f,-.065f); s = smin(s,length(Vec3(h.x/.078f,h.y/.115f,h.z/.098f))*.085f-.085f,.02f);
        s = smin(s,capSdf(a,Vec3(.185f,.40f,-.10f),Vec3(.235f,.18f,.06f),.052f,.044f),.04f); s = smin(s,capSdf(a,Vec3(.235f,.18f,.06f),Vec3(.150f,.36f,.30f),.042f,.033f),.02f); s = smin(s,capSdf(a,Vec3(.150f,.36f,.30f),Vec3(.125f,.42f,.36f),.042f,.034f),.02f);
        s = smin(s,capSdf(a,Vec3(.09f,-.02f,.0f),Vec3(.13f,.06f,.36f),.095f,.070f),.05f); s = smin(s,capSdf(a,Vec3(.13f,.06f,.36f),Vec3(.11f,-.20f,.56f),.062f,.048f),.03f); return s; };
    Field F = f; Mesh m; surfaceNets(F,Vec3(-.4f,-.32f,-.35f),Vec3(.4f,.86f,.75f),lod == 0 ? .018f : .028f,m); DecOpt o; o.err = lod == 0 ? 2.5e-3f : 7e-3f; o.maxEdge = .3f; o.spread = lod == 0 ? .6f : 1.f; decimate(&F,m,o);
    for (MV& v : m.v) { int cell; Vec3 h = v.p-Vec3(0,.655f,-.065f); bool hand = v.p.z > .27f && v.p.y > .30f; if (v.p.y > .52f) cell = (h.y > .045f || h.z < -.035f || (h.y > -.03f && std::fabs(h.x) > .066f && h.z < .02f)) ? 1 : 0; else cell = hand ? 0 : v.p.y > .015f && v.p.z < .40f && !(v.p.z > .08f && v.p.y < .16f) ? 3 : 2; float cx = (cell&1) ? .75f : .25f, cy = (cell>>1) ? .75f : .25f; v.u = lerpf(A_PERSON.u0(),A_PERSON.u1(),cx+clampf(v.p.x*.3f,-.18f,.18f)); v.v = lerpf(A_PERSON.v0(),A_PERSON.v1(),cy+clampf((.3f-v.p.y)*.25f,-.18f,.18f)); v.mat = M_PERSON; v.t = Vec3(1,0,0); }
    for (size_t t = 0; t+2 < m.i.size(); t += 3) { uint32_t a = m.i[t]; auto c = [&](uint32_t k) { return (int)((m.v[k].u-A_PERSON.u0())/(A_PERSON.u1()-A_PERSON.u0())*2)+2*(int)((m.v[k].v-A_PERSON.v0())/(A_PERSON.v1()-A_PERSON.v0())*2); }; for (int k = 1; k < 3; ++k) if (c(m.i[t+k]) != c(a)) { MV w = m.v[m.i[t+k]]; w.u = m.v[a].u; w.v = m.v[a].v; m.i[t+k] = (uint32_t)m.v.size(); m.v.push_back(w); } }
    return m;
}
inline Mesh steering(float R) {
    Mesh m; std::vector<Vec3> p; int n = LOD == 0 ? 44 : 20; for (int k = 0; k < n; ++k) { float a = 2*kPi*k/n; float fl = std::sin(a) < -.80f ? (-.80f-std::sin(a))*.25f : 0; p.push_back(Vec3(std::cos(a)*R,(std::sin(a)+fl)*R,0)); } m.add(sweep(p,.0155f,.0175f,M_SOFT,true,Vec3(0,0,1),10));
    for (int s = 0; s < 3; ++s) { float a = s == 0 ? kPi*1.5f : s == 1 ? .08f : kPi-.08f; std::vector<Vec3> q; for (int k = 0; k <= 6; ++k) { float t = k/6.f, r = lerpf(.045f,R-.006f,t); q.push_back(Vec3(std::cos(a)*r,std::sin(a)*r,lerpf(.018f,.004f,t))); } m.add(sweep(q,s == 0 ? .016f : .022f,.009f,M_SOFT,false,Vec3(0,0,1),8,.6f)); std::vector<Vec3> g; for (int k = 1; k <= 4; ++k) { float t = lerpf(.35f,.75f,k/4.f), r = lerpf(.045f,R-.006f,t); g.push_back(Vec3(std::cos(a)*r,std::sin(a)*r,lerpf(.018f,.004f,t)+.0075f)); } m.add(sweep(g,.010f,.003f,s == 0 ? M_CHROME : M_GLOSS,false,Vec3(0,0,1),8,.5f)); }
    Mesh boss = rbox(Vec3(.062f,.052f,.026f),.024f,M_SOFT,3); boss.move(Vec3(0,0,.014f)); m.add(boss); Mesh e = lathe({ {.0025f,.0004f},{.002f,.014f},{0,.016f} },20,M_CHROME); e.rot(Quat::rotY(-kPi*.5f)); e.move(Vec3(0,0,.041f)); for (MV& v : e.v) { if (v.p.z < .04f) v.p.z = .0402f; } m.add(e); return m;
}

inline void addCabin(Builder& b, Skin&) {
    Design& d = b.d; if (d.interior < 0) return; Mesh m; float fl = d.hip.y-.28f; float zw = d.dashZ+.34f; bool lo = LOD == 2;
    auto inner = [&](float y, float z) { return std::max(.35f,b.half(y,z)-.085f); };
    float zBack = d.cabinBack; float beltF = d.beltY(d.dashZ);
    if (!lo) { // floor, tunnel
        Mesh f = gridOf(6,10,M_ATLAS,[&](float u, float v) { float z = lerpf(zBack,zw,v); float w = inner(fl+.15f,z); float x = lerpf(-w,w,u); return Vec3(x,fl+.02f*sst(.30f,.0f,std::fabs(x)),z); }); for (MV& q : f.v) { if (q.n.y < 0) q.n = q.n*-1.f; q.u = fr(q.p.x*1.7f+10.5f)*.96f+.02f; q.v = fr(q.p.z*1.7f+10.f)*.96f+.02f; } f.orient(); toRect(f,A_CARPET); m.add(f);
        // kick panels, quarter trim: only where there is no door to swing away
        auto wall = [&](float z0, float z1, float yTopOff) { if (z1-z0 < .03f) return; Mesh w = gridOf(6,5,M_SOFT,[&](float u, float v) { float z = lerpf(z0,z1,u); float y = lerpf(fl,d.beltY(z)+yTopOff,v); return Vec3(inner(y,z),y,z); }); for (MV& q : w.v) if (q.n.x > 0) q.n = q.n*-1.f; w.orient(); m.add(w); m.add(w.mirrored()); };
        wall(d.zD0-.02f,zw,-.03f); float zr = d.rearDoors ? d.zDr+.02f : (d.zDoorBack > -8 ? d.zDoorBack : d.zB); wall(zBack,zr,.0f);
        Mesh fw = gridOf(6,4,M_SOFT,[&](float u, float v) { float y = lerpf(fl,d.dashY-.02f,v); float w = inner(y,zw-.02f); return Vec3(lerpf(-w,w,u),y,zw-.02f-.10f*(1-v)*(1-v)); }); for (MV& q : fw.v) if (q.n.z > 0) q.n = q.n*-1.f; fw.orient(); m.add(fw);
        Mesh bk = gridOf(6,4,M_SOFT,[&](float u, float v) { float y = lerpf(fl,d.backTop > 0 ? d.backTop : d.beltY(zBack)-.02f,v); float w = inner(std::min(y,d.beltY(zBack)),zBack); return Vec3(lerpf(-w,w,u),y,zBack); }); for (MV& q : bk.v) if (q.n.z < 0) q.n = q.n*-1.f; bk.orient(); m.add(bk);
        if (d.shelf) { Mesh sh = rbox(Vec3(inner(d.beltY(zBack)-.05f,zBack)-.02f,.012f,.22f),.008f,M_SOFT); sh.move(Vec3(0,d.beltY(zBack)-.045f,zBack-.16f)); m.add(sh); }
    }
    float w2 = inner(d.dashY-.08f,d.dashZ+.1f);
    { // dashboard: one profile across the car, with a hood over the instruments
        float y0 = d.dashY; float zF = std::min(d.wsBase.x-.02f,d.dashZ+.55f);
        Mesh ds = gridOf(18,14,M_SOFT,[&](float u, float v) { float x = lerpf(-w2,w2,u); static const float pz[] = { 1.f,.60f,.25f,.06f,0.f,-.005f,.02f,.05f,.10f,.22f }; static const float py[] = { .035f,.030f,.020f,.005f,-.03f,-.08f,-.13f,-.20f,-.27f,-.34f }; float t = v*9, k = std::floor(std::min(t,8.f)), fr_ = t-k; int i = (int)k; float z = lerpf(pz[i],pz[i+1],fr_), y = lerpf(py[i],py[i+1],fr_); float drv = bump(x,d.hip.x,.19f), hood = .045f*drv*sst(.0f,.20f,z)*(1-sst(.30f,.62f,z))+.018f*drv*(z < .25f ? 1.f : 0.f)*sst(-.06f,.0f,y); float yy = y0+y+hood; float zz = z > .30f ? lerpf(d.dashZ+.10f,zF,(z-.10f)/.9f) : d.dashZ+z*.40f; return Vec3(x,yy,zz-.03f*(1-std::fabs(x)/w2)*(v > .4f ? 1.f : 0.f)); });
        for (MV& q : ds.v) if (dot(q.n,Vec3(0,.6f,-1)) < 0) q.n = q.n*-1.f; ds.orient(); m.add(ds);
        if (!lo) {
            auto panel = [&](float cx, float cy, float cz, float hw2, float hh, const AR& r, float tilt) { Mesh s = rbox(Vec3(hw2+.006f,hh+.006f,.008f),.005f,M_GLOSS); Mesh g = gridOf(1,1,M_ATLAS,[&](float u, float v) { return Vec3(lerpf(hw2,-hw2,u),lerpf(hh,-hh,v),-.0085f); },false,false); for (MV& q : g.v) { q.n = Vec3(0,0,-1); q.t = Vec3(-1,0,0); q.tw = 1; } g.orient(); toRect(g,r); s.add(g); s.rot(Quat::rotX(tilt)); s.move(Vec3(cx,cy,cz)); m.add(s); };
            AR cl = A_DASH; cl.x1 = lerpf(A_DASH.x0,A_DASH.x1,.5f); AR sc = A_DASH; sc.x0 = cl.x1; panel(d.hip.x,y0-.005f,d.dashZ+.030f,.125f,.048f,cl,-.35f); panel(0,y0-.010f,d.dashZ-.012f,.125f,.072f,sc,-.22f); AR vt = A_SWITCH; panel(0,y0-.155f,d.dashZ+.012f,.110f,.050f,vt,-.15f);
            for (int k = 0; k < 4; ++k) { float x = k == 0 ? -w2+.07f : k == 1 ? w2-.07f : k == 2 ? -.17f : .17f; Mesh v = rbox(Vec3(.048f,.026f,.010f),.008f,M_GLOSS); v.move(Vec3(x,y0-.055f,d.dashZ-.018f+.028f*(std::fabs(x)/w2))); m.add(v); for (int j = 0; j < 4; ++j) { Mesh l = rbox(Vec3(.044f,.0022f,.006f),.001f,M_PLASTIC); l.move(Vec3(x,y0-.072f+j*.0115f,d.dashZ-.026f+.028f*(std::fabs(x)/w2))); m.add(l); } }
            std::vector<Vec3> tr; for (int k = 0; k <= 10; ++k) { float x = lerpf(-w2+.02f,w2-.02f,k/10.f); tr.push_back(Vec3(x,y0-.105f,d.dashZ-.012f-.03f*(1-std::fabs(x)/w2))); } m.add(sweep(tr,.004f,.005f,M_CHROME,false,Vec3(0,0,1),6));
        }
    }
    if (!lo) { // console, lever, column, pedals, mirror
        Mesh c = rbox(Vec3(.105f,.10f,.38f),.035f,M_SOFT,3); c.move(Vec3(0,fl+.16f,d.dashZ-.36f)); if (d.interior == 0) { m.add(c); Mesh ar = rbox(Vec3(.085f,.030f,.14f),.022f,M_SEAT2,3); ar.move(Vec3(0,fl+.285f,d.dashZ-.62f)); for (MV& q : ar.v) { q.u = lerpf(A_SEATB.u0(),A_SEATB.u1(),.2f+q.u*.3f); q.v = lerpf(A_SEATB.v0(),A_SEATB.v1(),.2f+q.v*.3f); } m.add(ar); Mesh k = lathe({ {.115f,.0005f},{.112f,.020f},{.085f,.024f},{.070f,.014f},{0,.012f} },16,M_GLOSS); k.rot(Quat::axisAngle(Vec3(0,0,1),kPi*.5f)); k.move(Vec3(0,fl+.25f,d.dashZ-.30f)); m.add(k); Mesh tp = rbox(Vec3(.070f,.004f,.16f),.004f,M_GLOSS); tp.move(Vec3(0,fl+.262f,d.dashZ-.32f)); m.add(tp); }
        Vec3 hub, ax, pb, pg; cockpitOf(d,hub,ax,pb,pg); std::vector<Vec3> cp = { hub-ax*.02f,hub-ax*.14f,hub-ax*.30f }; m.add(sweep(cp,.042f,.040f,M_SOFT,false,Vec3(0,1,0),12)); for (int s = -1; s <= 1; s += 2) { std::vector<Vec3> st = { hub-ax*.055f+Vec3(s*.03f,0,0),hub-ax*.045f+Vec3(s*.15f,.012f,0) }; m.add(sweep(st,.007f,.006f,M_SOFT,false,Vec3(0,1,0),8)); }
        for (int k = 0; k < 2; ++k) { Mesh p = rbox(Vec3(k ? .025f : .035f,.045f,.008f),.006f,M_RUBBER); p.rot(Quat::rotX(-.5f)); p.move((k ? pg : pb)+Vec3(0,.05f,.03f)); m.add(p); std::vector<Vec3> s = { (k ? pg : pb)+Vec3(0,.07f,.035f),(k ? pg : pb)+Vec3(0,.26f,.08f) }; m.add(sweep(s,.008f,.008f,M_STEEL,false,Vec3(1,0,0),6)); }
        if (d.glassHouse) { float yr = d.wsTop.y-.075f, zr = d.wsTop.x+.06f; Mesh mr = rbox(Vec3(.115f,.032f,.012f),.012f,M_SOFT,3); mr.move(Vec3(0,yr,zr)); m.add(mr); Mesh g = rbox(Vec3(.105f,.025f,.002f),.002f,M_MIRROR); g.move(Vec3(0,yr,zr-.0125f)); m.add(g); for (int s = -1; s <= 1; s += 2) { Mesh v = rbox(Vec3(.17f,.008f,.075f),.007f,M_LINING); v.rot(Quat::rotX(-.35f)); v.move(Vec3(s*.34f,d.wsTop.y-.055f,d.wsTop.x-.02f)); m.add(v); } }
    }
    { // seats
        int sk = d.interior == 2 ? 3 : d.sportSeats ? 1 : 0; float sw = d.sportSeats ? .52f : .52f; Mesh s = seatCached(sk,sw,LOD); s.move(d.hip); m.add(s); Mesh s2 = seatCached(sk,sw,LOD); s2.move(Vec3(-d.hip.x,d.hip.y,d.hip.z)); m.add(s2);
        if (!lo) for (int k = -1; k <= 1; k += 2) { Mesh r = rbox(Vec3(.20f,.03f,.22f),.01f,M_PLASTIC); r.move(Vec3(k*std::fabs(d.hip.x),fl+.03f,d.hip.z+.08f)); m.add(r); }
        for (int r = 1; r < d.rows; ++r) { float z = d.hip.z+(d.hipRear-d.hip.z)*r; float bw = 2*inner(d.hip.y,z)-.06f; Mesh q = seatCached(2,bw,LOD); q.move(Vec3(0,d.hip.y+(d.rows > 2 ? .04f : .02f),z)); m.add(q); }
    }
    b.out.add(P_CABIN,m);
    { Mesh s = steering(.185f); b.out.add(P_STEER,s); }
    { Mesh p = driverMesh(LOD == 0 ? 0 : 1); if (LOD < 2) { p.move(d.hip); b.out.add(P_DRIVER,p); } else { p.move(d.hip); DecOpt o; o.err = .03f; o.maxEdge = 1; o.spread = 2; decimate(nullptr,p,o); b.out.add(P_DRIVER,p); } }
    // the engine bay: what is under a bonnet that has gone
    if (LOD == 0 && d.bay) { Mesh e; float z0 = d.hoodBack+.02f, z1 = d.hoodFront-.12f, yb = d.clr+.22f, hw2 = std::min(.60f,d.hoodHalf((z0+z1)*.5f)-.03f); Mesh tub = rbox(Vec3(hw2,.02f,(z1-z0)*.5f),.01f,M_UNDER); tub.move(Vec3(0,yb,(z0+z1)*.5f)); e.add(tub); for (int s = -1; s <= 1; s += 2) { Mesh sw = rbox(Vec3(.02f,.16f,(z1-z0)*.5f),.01f,M_UNDER); sw.move(Vec3(s*hw2,yb+.16f,(z0+z1)*.5f)); e.add(sw); } float yt = d.topY((z0+z1)*.5f)-.14f; Mesh blk = rbox(Vec3(.27f,.13f,.22f),.03f,M_UNDER); blk.move(Vec3(.02f,yt-.16f,(z0+z1)*.5f)); e.add(blk); Mesh cv = rbox(Vec3(.23f,.030f,.20f),.018f,M_PLASTIC); cv.move(Vec3(.02f,yt-.02f,(z0+z1)*.5f)); e.add(cv); for (int k = 0; k < 4; ++k) { Mesh rb = rbox(Vec3(.016f,.010f,.17f),.006f,M_GLOSS); rb.move(Vec3(-.10f+k*.08f,yt+.012f,(z0+z1)*.5f)); e.add(rb); } Mesh bt = rbox(Vec3(.085f,.09f,.12f),.008f,M_PLASTIC); bt.move(Vec3(hw2-.12f,yt-.10f,z0+.20f)); e.add(bt); Mesh fb = rbox(Vec3(.11f,.06f,.10f),.015f,M_PLASTIC); fb.move(Vec3(-hw2+.14f,yt-.06f,z1-.18f)); e.add(fb); Mesh rs = lathe({ {.07f,.0005f},{.07f,.022f},{.045f,.03f},{.0f,.055f},{-.07f,.055f} },16,M_LINING); rs.rot(Quat::axisAngle(Vec3(0,0,1),kPi*.5f)); rs.move(Vec3(hw2-.12f,yt-.08f,z1-.16f)); e.add(rs); Mesh rd = rbox(Vec3(hw2-.04f,.16f,.02f),.01f,M_UNDER); rd.move(Vec3(0,yt-.14f,z1)); e.add(rd); for (int k = 0; k < 2; ++k) { std::vector<Vec3> h = smoothPath({ Vec3(k ? .22f : -.2f,yt-.05f,z1-.03f),Vec3(k ? .30f : -.26f,yt-.01f,z1-.18f),Vec3(k ? .16f : -.12f,yt-.06f,(z0+z1)*.5f+.2f) },8); e.add(sweep(h,.022f,.022f,M_RUBBER,false,Vec3(0,1,0),8)); } b.out.add(P_SHELL,e); }
}

void addParts(Builder& b, Skin& s) {
    addWheels(b); addWells(b);
    Design& d = b.d; addCabin(b,s);
    if (d.more) d.more(b);
    if (d.more2) d.more2(b,s);
}
} // namespace cc
