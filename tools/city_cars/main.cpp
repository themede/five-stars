// city car generator. Writes <name>.car for every design, and the shared atlas.
//   city_cars.exe <outdir> [-only name[,name]] [-atlas] [-noatlas] [-fast] [-size N]
#include "cars.h"
#include "parts.h"
#include "atlas.h"
#include "roster.h"
#include <chrono>
#define NOMINMAX
#include <windows.h>

static double now() { using namespace std::chrono; return duration<double>(steady_clock::now().time_since_epoch()).count(); }

// ------------------------------------------------------------------- bvh ---
struct Bvh {
    struct Tri { Vec3 a, e1, e2; }; struct Node { Vec3 lo, hi; int l, r, s, n; };
    std::vector<Tri> T; std::vector<int> I; std::vector<Node> N;
    void add(const Mesh& m) { for (size_t k = 0; k+2 < m.i.size(); k += 3) { Tri t; t.a = m.v[m.i[k]].p; t.e1 = m.v[m.i[k+1]].p-t.a; t.e2 = m.v[m.i[k+2]].p-t.a; T.push_back(t); } }
    int rec(int s, int n) {
        int id = (int)N.size(); N.push_back(Node()); Vec3 lo(1e9f,1e9f,1e9f), hi = lo*-1.f, cl = lo, ch = hi;
        for (int i = s; i < s+n; ++i) { const Tri& t = T[I[i]]; Vec3 b = t.a+t.e1, c = t.a+t.e2; lo = minV(lo,minV(t.a,minV(b,c))); hi = maxV(hi,maxV(t.a,maxV(b,c))); Vec3 m = (t.a+b+c)*(1/3.f); cl = minV(cl,m); ch = maxV(ch,m); }
        N[id].lo = lo; N[id].hi = hi; N[id].s = s; N[id].n = n; N[id].l = N[id].r = -1; if (n <= 6) return id;
        Vec3 d = ch-cl; int ax = d.x > d.y ? (d.x > d.z ? 0 : 2) : (d.y > d.z ? 1 : 2);
        auto key = [&](int i) { const Tri& t = T[i]; Vec3 m = t.a*3.f+t.e1+t.e2; return ax == 0 ? m.x : ax == 1 ? m.y : m.z; };
        int h = n/2; std::nth_element(I.begin()+s,I.begin()+s+h,I.begin()+s+n,[&](int a, int b) { return key(a) < key(b); });
        int l = rec(s,h); int r = rec(s+h,n-h); N[id].l = l; N[id].r = r; N[id].n = 0; return id;
    }
    void build() { I.resize(T.size()); for (size_t k = 0; k < I.size(); ++k) I[k] = (int)k; N.clear(); if (!T.empty()) rec(0,(int)T.size()); }
    float trace(const Vec3& o, const Vec3& d, float tmax) const {
        if (N.empty()) return tmax; float best = tmax; Vec3 inv(1/(std::fabs(d.x) > 1e-9f ? d.x : 1e-9f),1/(std::fabs(d.y) > 1e-9f ? d.y : 1e-9f),1/(std::fabs(d.z) > 1e-9f ? d.z : 1e-9f)); int st[64], sp = 0; st[sp++] = 0;
        while (sp) { const Node& n = N[st[--sp]]; float t1=(n.lo.x-o.x)*inv.x,t2=(n.hi.x-o.x)*inv.x,a=std::min(t1,t2),b=std::max(t1,t2); t1=(n.lo.y-o.y)*inv.y;t2=(n.hi.y-o.y)*inv.y;a=std::max(a,std::min(t1,t2));b=std::min(b,std::max(t1,t2)); t1=(n.lo.z-o.z)*inv.z;t2=(n.hi.z-o.z)*inv.z;a=std::max(a,std::min(t1,t2));b=std::min(b,std::max(t1,t2));
            if (b < std::max(a,0.f) || a > best) continue; if (n.l >= 0) { st[sp++] = n.l; st[sp++] = n.r; continue; }
            for (int i = n.s; i < n.s+n.n; ++i) { const Tri& t = T[I[i]]; Vec3 p = cross(d,t.e2); float det = dot(t.e1,p); if (std::fabs(det) < 1e-14f) continue; float iv = 1/det; Vec3 q = o-t.a; float u = dot(q,p)*iv; if (u < 0 || u > 1) continue; Vec3 r = cross(q,t.e1); float v = dot(d,r)*iv; if (v < 0 || u+v > 1) continue; float x = dot(t.e2,r)*iv; if (x > 2e-4f && x < best) best = x; } }
        return best;
    }
};
static void ao(Mesh& m, const Bvh& B, float R, bool ground, int rays) {
    par((int)((m.v.size()+511)/512), [&](int k) { for (size_t q = (size_t)k*512; q < std::min(m.v.size(),(size_t)(k+1)*512); ++q) {
        MV& v = m.v[q]; Vec3 n = v.n, t = normalize(std::fabs(n.y) < .9f ? cross(n,Vec3(0,1,0)) : cross(n,Vec3(1,0,0))), b = cross(n,t); Vec3 o = v.p+n*.003f; float s = 0;
        for (int i = 0; i < rays; ++i) { float u1 = (i+.5f)/rays, u2 = fr(i*.61803399f+hf((int)q,3,7)*.2f), r = std::sqrt(u1), a = 2*kPi*u2; Vec3 d = t*(r*std::cos(a))+b*(r*std::sin(a))+n*std::sqrt(1-u1); float lim = R; if (ground && d.y < -.01f) lim = std::min(R,std::max(.02f,o.y/-d.y)); float h = B.trace(o,d,lim); s += h >= R*.999f ? 1.f : std::pow(h/R,.7f)*(d.y < -.01f && h >= lim*.999f ? .9f : 1.f); }
        v.ao *= std::pow(saturate(s/rays),1.1f); } });
}

// ----------------------------------------------------------------- export ---
#pragma pack(push, 4)
struct OutV { float p[3]; int16_t n[4]; int8_t t[4]; float uv[2]; uint8_t mat, lamp, ao, extra; };
struct OutLayout {
    struct Panel { float pivot[3], center[3], half[3], axis[3]; float hingeMax; int hinged, present, pad; };
    struct Pane { float center[3], u[3], v[3], normal[3]; int present, door, pad[2]; };
    struct LampG { float pos[3], dir[3], half[3], pad; };
    float wheelbase, frontOverhang, rearOverhang, width, height, clearance, tyreRadius, tyreWidth[2], track[2], steerRadius;
    Panel panel[10]; Pane pane[6]; LampG lamp[4];
    float hip[3], steerHub[3], steerAxis[3], pedal[2][3], plateF[3], plateR[3], exhaust[2][3]; float seatRear; uint32_t flags; float reserved[16];
};
#pragma pack(pop)
static void v3(float* d, const Vec3& v) { d[0] = v.x; d[1] = v.y; d[2] = v.z; }
static void box(const Mesh& m, Vec3& c, Vec3& h) { Vec3 lo, hi; m.bounds(lo,hi); c = (lo+hi)*.5f; h = (hi-lo)*.5f; }

static OutLayout layoutOf(Builder& b, const Parts& P) {
    Design& d = b.d; OutLayout L; memset(&L,0,sizeof L);
    L.wheelbase = d.wb; L.frontOverhang = d.FO; L.rearOverhang = d.RO; L.width = d.W; L.height = d.H; L.clearance = d.clr; L.tyreRadius = d.R; L.tyreWidth[0] = d.tw; L.tyreWidth[1] = d.twR; L.track[0] = d.tF; L.track[1] = d.tR; L.steerRadius = .185f;
    for (int k = 0; k < PA_COUNT; ++k) {
        const Mesh& m = P.m[P_PANEL+k]; auto& o = L.panel[k]; o.hingeMax = 1.2f; if (m.empty()) continue; Vec3 c, h; box(m,c,h); o.present = 1; v3(o.center,c); v3(o.half,h); Vec3 pv = c, ax(0,1,0);
        switch (k) {
        case PA_HOOD: if (d.clamshell) { pv = Vec3(0,c.y,c.z+h.z*.95f); ax = Vec3(1,0,0); } else { pv = Vec3(0,c.y+h.y*.8f,c.z-h.z*.97f); ax = Vec3(-1,0,0); } o.hinged = 1; o.hingeMax = 1.05f; break;
        case PA_TRUNK: if (d.bootKind == 3) { pv = Vec3(0,c.y-h.y,c.z); ax = Vec3(-1,0,0); o.hingeMax = 1.5f; } else if (d.bootKind == 4) { pv = Vec3(c.x-h.x,c.y,c.z); ax = Vec3(0,1,0); } else { pv = Vec3(0,c.y+h.y*.92f,c.z+h.z*.95f); ax = Vec3(1,0,0); } o.hinged = 1; o.hingeMax = 1.25f; break;
        case PA_DOORL: case PA_DOORR: case PA_RDOORL: case PA_RDOORR: { float s = (k == PA_DOORR || k == PA_RDOORR) ? 1.f : -1.f; Vec3 lo, hi; m.bounds(lo,hi); float z = hi.z-.03f; float x = b.outX(.6f,z-.02f)-.05f; pv = Vec3(s*x,c.y,z); ax = Vec3(0,s > 0 ? -1.f : 1.f,0); o.hinged = 1; o.hingeMax = 1.15f; } break;
        default: break;
        }
        v3(o.pivot,pv); v3(o.axis,ax);
    }
    for (int k = 0; k < 6; ++k) {
        const Mesh& m = P.m[P_PANE+k]; auto& o = L.pane[k]; o.door = -1; if (m.empty()) continue; o.present = 1; Vec3 c(0,0,0), n(0,0,0); double A = 0; for (size_t q = 0; q+2 < m.i.size(); q += 3) { Vec3 a = m.v[m.i[q]].p, e1 = m.v[m.i[q+1]].p-a, e2 = m.v[m.i[q+2]].p-a; Vec3 g = cross(e1,e2); float ar = length(g); c = c+(a+(e1+e2)*(1/3.f))*ar; n = n+g; A += ar; }
        c = c*(float)(1/std::max(1e-9,A)); n = normalizeSafe(n,Vec3(0,1,0)); Vec3 u = k < 2 ? Vec3(1,0,0) : Vec3(0,0,1); u = normalizeSafe(u-n*dot(u,n),u); Vec3 w = cross(n,u); float mu = 0, mw = 0; for (const MV& q : m.v) { mu = std::max(mu,std::fabs(dot(q.p-c,u))); mw = std::max(mw,std::fabs(dot(q.p-c,w))); } v3(o.center,c); v3(o.u,u*(mu*.9f)); v3(o.v,w*(mw*.9f)); v3(o.normal,n);
        if (k == 2) o.door = PA_DOORL; if (k == 3) o.door = PA_DOORR; if (k == 4) o.door = d.rearDoors ? PA_RDOORL : -1; if (k == 5) o.door = d.rearDoors ? PA_RDOORR : -1; if (k == 1) o.door = d.bootKind == 1 ? PA_TRUNK : -1;
    }
    for (int k = 0; k < 4; ++k) { const Mesh& m = P.m[P_LENS+k]; auto& o = L.lamp[k]; Vec3 c(0,.6f,0), h(.1f,.05f,.05f); if (!m.empty()) box(m,c,h); v3(o.pos,c); v3(o.half,h); Vec3 dir = k < 2 ? normalize(Vec3((k ? 1.f : -1.f)*.06f,-.13f,1)) : Vec3(0,0,-1); v3(o.dir,dir); }
    v3(L.hip,d.hip); Vec3 hub, axis, pb, pg; cockpitOf(d,hub,axis,pb,pg); v3(L.steerHub,hub); v3(L.steerAxis,axis); v3(L.pedal[0],pb); v3(L.pedal[1],pg); L.seatRear = d.hipRear; L.flags = d.flags; v3(L.plateF,d.plateF); v3(L.plateR,d.plateR); v3(L.exhaust[0],d.exhaust[0]); v3(L.exhaust[1],d.exhaust[1]);
    return L;
}

static void writeCar(const std::string& path, Builder& b, Parts* P, FILE* lg) {
    std::vector<OutV> V; std::vector<uint32_t> I; uint32_t table[3][P_COUNT][2] = {}; float bx[3][P_COUNT][6] = {};
    for (int l = 0; l < 3; ++l) for (int pass = 0; pass < 3; ++pass) for (int p = 0; p < P_COUNT; ++p) {
        bool turn = p >= P_WHEEL && p <= P_STEER, gl = partIsGlass(p); int want = turn ? 2 : gl ? 1 : 0; if (want != pass) continue;
        const Mesh& m = P[l].m[p]; table[l][p][0] = (uint32_t)I.size(); table[l][p][1] = (uint32_t)m.i.size(); if (m.empty()) continue;
        Vec3 lo, hi; m.bounds(lo,hi); float q[6] = { lo.x,lo.y,lo.z,hi.x,hi.y,hi.z }; memcpy(bx[l][p],q,sizeof q); uint32_t base = (uint32_t)V.size();
        for (const MV& w : m.v) { OutV o; memset(&o,0,sizeof o); v3(o.p,w.p); Vec3 n = normalizeSafe(w.n,Vec3(0,1,0)); auto s16 = [](float x) { return (int16_t)clampf(x*32767.f+(x < 0 ? -.5f : .5f),-32767.f,32767.f); }; o.n[0] = s16(n.x); o.n[1] = s16(n.y); o.n[2] = s16(n.z); o.n[3] = w.tw < 0 ? -32767 : 32767; Vec3 t = w.t-n*dot(w.t,n); t = normalizeSafe(t,normalizeSafe(cross(n,Vec3(.31f,.2f,1)),Vec3(1,0,0))); o.t[0] = (int8_t)(t.x*127); o.t[1] = (int8_t)(t.y*127); o.t[2] = (int8_t)(t.z*127); o.uv[0] = w.u; o.uv[1] = w.v; o.mat = w.mat; o.lamp = w.lamp; o.ao = (uint8_t)clampf(w.ao*255.f+.5f,0,255); V.push_back(o); }
        for (uint32_t k : m.i) I.push_back(base+k);
    }
    OutLayout L = layoutOf(b,P[0]);
    FILE* f = fopen(path.c_str(),"wb"); if (!f) { fprintf(lg,"cannot write %s\n",path.c_str()); return; }
    uint32_t head[8] = { 0x52434D50u, 3u, (uint32_t)sizeof(OutV), 3u, (uint32_t)P_COUNT, (uint32_t)sizeof(OutLayout), (uint32_t)V.size(), (uint32_t)I.size() };
    fwrite(head,4,8,f); fwrite(&L,sizeof L,1,f); fwrite(table,sizeof table,1,f); fwrite(bx,sizeof bx,1,f); fwrite(V.data(),sizeof(OutV),V.size(),f); fwrite(I.data(),4,I.size(),f); fclose(f);
    fprintf(lg,"  %s: %.1f MB, layout %u\n",path.c_str(),(V.size()*sizeof(OutV)+I.size()*4)/1048576.0,(unsigned)sizeof(OutLayout));
}

int main(int argc, char** argv) {
    std::string out = argc > 1 ? argv[1] : "."; std::string only; bool wantAtlas = false, fast = false, cars = true; int size = 2048; float res = .0125f;
    for (int k = 2; k < argc; ++k) { std::string a = argv[k]; if (a == "-only" && k+1 < argc) only = ","+std::string(argv[++k])+","; else if (a == "-atlas") wantAtlas = true; else if (a == "-nocars") cars = false; else if (a == "-fast") fast = true; else if (a == "-size" && k+1 < argc) size = atoi(argv[++k]); else if (a == "-res" && k+1 < argc) res = (float)atof(argv[++k]); }
    FILE* lg = stdout; double t0 = now();
    CreateDirectoryA(out.c_str(),nullptr);
    if (wantAtlas) { writeAtlas(out,size); fprintf(lg,"atlas %d  %.1fs\n",size,now()-t0); }
    if (cars) for (auto& c : roster()) {
        if (!only.empty() && only.find(","+c.name+",") == std::string::npos) continue;
        double t1 = now(); Builder b; c.sheet(b.d); b.d.name = c.name; if (b.d.tw > b.d.twR) b.d.twR = b.d.tw; b.makeField();
        Skin s(b); s.buildBase(fast ? .020f : res); s.standard(); s.panels(); Mesh base = s.base; Parts P[3];
        double t2 = now();
        for (int l = 0; l < 3; ++l) { b.out = Parts(); LOD = l; s.base = base; s.run(l); LOD = l; addParts(b,s); P[l] = b.out; }
        double t3 = now();
        for (int l = 0; l < 3; ++l) {
            Bvh B; for (int p = 0; p < P_COUNT; ++p) if (!partIsGlass(p) && p != P_WHEEL && p != P_WHEELR && p != P_HUB && p != P_HUBR && p != P_STEER && p != P_DRIVER) B.add(P[l].m[p]);
            for (size_t w = 0; w < 4; ++w) { float zc = w < 2 ? b.d.wb*.5f : -b.d.wb*.5f, x = (w&1 ? .5f : -.5f)*(w < 2 ? b.d.tF : b.d.tR); Mesh t = lathe({ {-b.d.tw*.5f,b.d.R*.6f},{-b.d.tw*.5f,b.d.R*.97f},{b.d.tw*.5f,b.d.R*.97f},{b.d.tw*.5f,b.d.R*.6f} },24,0); t.move(Vec3(x,b.d.R,zc)); B.add(t); }
            B.build(); int rays = fast ? 24 : l == 0 ? 80 : 64;
            for (int p = 0; p < P_COUNT; ++p) { bool turn = p >= P_WHEEL && p <= P_STEER; if (turn) { Bvh W; W.add(P[l].m[p]); if (p == P_WHEEL) W.add(P[l].m[P_HUB]); W.build(); ao(P[l].m[p],W,.10f,false,rays); } else if (!partIsGlass(p)) ao(P[l].m[p],B,.45f,true,rays); }
        }
        size_t tri[3] = {}, vt[3] = {}; for (int l = 0; l < 3; ++l) for (int p = 0; p < P_COUNT; ++p) { tri[l] += P[l].m[p].i.size()/3; vt[l] += P[l].m[p].v.size(); }
        int nan = 0; for (int l = 0; l < 3; ++l) for (int p = 0; p < P_COUNT; ++p) for (MV& q : P[l].m[p].v) if (!(q.p.x == q.p.x) || !(q.n.x == q.n.x) || std::fabs(q.p.x) > 20) { ++nan; q.p = Vec3(0,.5f,0); q.n = Vec3(0,1,0); q.t = Vec3(1,0,0); }
        fprintf(lg,"%-10s base %zu  lod0 %zuk tri %zuk v (wheel %zu)  lod1 %.1fk  lod2 %.1fk  nan %d   field %.1fs parts %.1fs ao %.1fs\n",c.name.c_str(),base.i.size()/3,tri[0]/1000,vt[0]/1000,P[0].m[P_WHEEL].i.size()/3,tri[1]/1000.0,tri[2]/1000.0,nan,t2-t1,t3-t2,now()-t3);
        if (argc > 2 && std::string(argv[argc-1]) == "-parts") for (int p = 0; p < P_COUNT; ++p) if (!P[0].m[p].empty()) fprintf(lg,"    part %2d  %6zu %6zu %6zu\n",p,P[0].m[p].i.size()/3,P[1].m[p].i.size()/3,P[2].m[p].i.size()/3);
        writeCar(out+"\\"+c.name+".car",b,P,lg); fflush(lg);
    }
    fprintf(lg,"done %.1fs\n",now()-t0); return 0;
}
