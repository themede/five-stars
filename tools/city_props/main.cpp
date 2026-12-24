// city props generator: model, occlude, unwrap, paint, export. No D3D in here.
//   city_props_gen [-n 4096] [-only name] [-lib 0|1] [-out dir]
#include "landmarks.h"
#include <chrono>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static int NT = std::max(1u, std::thread::hardware_concurrency());
template <class F> void par(int n, F f) { std::atomic<int> k(0); std::vector<std::thread> t; for (int i = 0; i < NT; ++i) t.emplace_back([&] { for (;;) { int j = k++; if (j >= n) break; f(j); } }); for (auto& x : t) x.join(); }
static double now() { using namespace std::chrono; return duration<double>(steady_clock::now().time_since_epoch()).count(); }

// ------------------------------------------------------------------- bvh ---
struct Tri { Vec3 a, e1, e2; };
struct Node { Vec3 lo, hi; int l, r, s, n; };
struct Bvh {
    std::vector<Tri> T; std::vector<int> I; std::vector<Node> N;
    int build(int s, int n) {
        int id = (int)N.size(); N.push_back(Node()); Vec3 lo(1e9f,1e9f,1e9f), hi(-1e9f,-1e9f,-1e9f), cl = lo, ch = hi;
        for (int i = s; i < s+n; ++i) { const Tri& t = T[I[i]]; Vec3 b = t.a+t.e1, c = t.a+t.e2; lo = minV(lo,minV(t.a,minV(b,c))); hi = maxV(hi,maxV(t.a,maxV(b,c))); Vec3 m = (t.a+b+c)*(1/3.f); cl = minV(cl,m); ch = maxV(ch,m); }
        N[id].lo = lo; N[id].hi = hi; N[id].s = s; N[id].n = n; N[id].l = N[id].r = -1; if (n <= 6) return id;
        Vec3 d = ch-cl; int ax = d.x > d.y ? (d.x > d.z ? 0 : 2) : (d.y > d.z ? 1 : 2);
        auto key = [&](int i) { const Tri& t = T[i]; Vec3 m = t.a*3.f+t.e1+t.e2; return ax == 0 ? m.x : ax == 1 ? m.y : m.z; };
        int h = n/2; std::nth_element(I.begin()+s, I.begin()+s+h, I.begin()+s+n, [&](int a, int b) { return key(a) < key(b); });
        int l = build(s,h); int r = build(s+h,n-h); N[id].l = l; N[id].r = r; N[id].n = 0; return id;
    }
    void finish() { I.resize(T.size()); for (size_t i = 0; i < I.size(); ++i) I[i] = (int)i; N.clear(); if (!T.empty()) build(0,(int)I.size()); }
    float trace(const Vec3& o, const Vec3& d, float tmax) const {
        if (N.empty()) return tmax; Vec3 inv(1/(std::fabs(d.x)<1e-9f?1e-9f:d.x),1/(std::fabs(d.y)<1e-9f?1e-9f:d.y),1/(std::fabs(d.z)<1e-9f?1e-9f:d.z)); int st[64], sp = 0; st[sp++] = 0; float best = tmax;
        while (sp) { const Node& n = N[st[--sp]];
            float t1=(n.lo.x-o.x)*inv.x,t2=(n.hi.x-o.x)*inv.x,a=std::min(t1,t2),b=std::max(t1,t2); t1=(n.lo.y-o.y)*inv.y;t2=(n.hi.y-o.y)*inv.y;a=std::max(a,std::min(t1,t2));b=std::min(b,std::max(t1,t2)); t1=(n.lo.z-o.z)*inv.z;t2=(n.hi.z-o.z)*inv.z;a=std::max(a,std::min(t1,t2));b=std::min(b,std::max(t1,t2));
            if (b < std::max(a,0.f) || a > best) continue; if (n.l >= 0) { st[sp++] = n.l; st[sp++] = n.r; continue; }
            for (int i = n.s; i < n.s+n.n; ++i) { const Tri& t = T[I[i]]; Vec3 p = cross(d,t.e2); float det = dot(t.e1,p); if (std::fabs(det) < 1e-14f) continue; float iv = 1/det; Vec3 q = o-t.a; float u = dot(q,p)*iv; if (u < 0 || u > 1) continue; Vec3 r = cross(q,t.e1); float v = dot(d,r)*iv; if (v < 0 || u+v > 1) continue; float x = dot(t.e2,r)*iv; if (x > 1e-4f && x < best) best = x; } }
        return best;
    }
};
static void bakeAO(bool shelter) {
    std::vector<std::vector<int>> of(MODELS.size()); for (size_t i = 0; i < PCS.size(); ++i) of[PCS[i].model].push_back((int)i);
    std::vector<Bvh> bv(MODELS.size());
    par((int)MODELS.size(), [&](int m) { if (of[m].empty()) return; Bvh& B = bv[m];
        for (int k : of[m]) { Piece& P = PCS[k]; if (P.cut) continue; for (size_t i = 0; i+2 < P.ix.size(); i += 3) { Tri t; t.a = P.v[P.ix[i]].p; t.e1 = P.v[P.ix[i+1]].p-t.a; t.e2 = P.v[P.ix[i+2]].p-t.a; B.T.push_back(t); } }
        if (MODELS[m].ground) { Tri t; t.a = Vec3(-60,-.002f,-60); t.e1 = Vec3(120,0,0); t.e2 = Vec3(0,0,120); B.T.push_back(t); t.a = Vec3(60,-.002f,60); t.e1 = Vec3(-120,0,0); t.e2 = Vec3(0,0,-120); B.T.push_back(t); }
        B.finish(); });
    par((int)PCS.size(), [&](int k) { Piece& P = PCS[k]; const Bvh& B = bv[P.model]; float R = MODELS[P.model].aoR;
        for (Vtx& v : P.v) { if (P.cut) { v.ao = .9f; continue; } Vec3 n = v.n, t = normalize(std::fabs(n.y)<.9f?cross(n,Vec3(0,1,0)):cross(n,Vec3(1,0,0))), b = cross(n,t); Vec3 o = v.p+n*.0018f; float s = 0; const int N = 72;
            for (int i = 0; i < N; ++i) { float u1 = (i+.5f)/N, u2 = fr(i*.61803399f); float r = std::sqrt(u1), a = 2*kPi*u2; Vec3 d = t*(r*std::cos(a))+b*(r*std::sin(a))+n*std::sqrt(1-u1); float h = B.trace(o,d,R); s += h >= R ? 1.f : std::pow(h/R,.6f); }
            v.ao = clampf(std::pow(s/N,1.1f),.06f,1.f);
            if (shelter) { float q = 0; const int K = 20; Vec3 o2 = v.p+n*.01f; for (int i = 0; i < K; ++i) { float u1 = (i+.5f)/K, a = 2*kPi*fr(i*.61803399f); float r = std::sqrt(u1)*.72f; Vec3 d = normalize(Vec3(r*std::cos(a),1,r*std::sin(a))); q += B.trace(o2,d,2.6f) >= 2.6f ? 1.f : 0.f; } v.shel = q/K; } } });
}

// ------------------------------------------------------------------ atlas ---
struct Atlas { int N = 0; std::vector<Vec3> c; std::vector<float> al, r, m, ao, nx, ny; std::vector<uint8_t> ok; float ppm = 0, fill = 0; };
static Atlas A;
static bool pack(int N, float ppm, bool commit) {
    std::vector<int> id; for (size_t i = 0; i < PCS.size(); ++i) if (PCS[i].owner < 0) id.push_back((int)i);
    auto sz = [&](int i, int& w, int& h) { w = std::max(4,(int)std::ceil(PCS[i].AW()*ppm*PCS[i].dens)); h = std::max(4,(int)std::ceil(PCS[i].AH()*ppm*PCS[i].dens)); if (w > N-16) w = N-16; };
    std::sort(id.begin(), id.end(), [&](int a, int b) { int wa,ha,wb,hb; sz(a,wa,ha); sz(b,wb,hb); return ha != hb ? ha > hb : a < b; });
    const int pad = 6; std::vector<int> sky(N,0);
    for (int i : id) { int w,h; sz(i,w,h); int W = w+2*pad, Hh = h+2*pad; if (W > N) return false; int bx = -1, by = 1<<30;
        for (int x = 0; x+W <= N; x += 4) { int y = 0; for (int k = 0; k < W; k += 4) { y = std::max(y,sky[x+k]); if (y >= by) break; } y = std::max(y,sky[x+W-1]); if (y < by) { by = y; bx = x; } }
        if (bx < 0 || by+Hh > N) return false; for (int k = 0; k < W; ++k) sky[bx+k] = by+Hh; if (commit) { PCS[i].px = bx+pad; PCS[i].py = by+pad; PCS[i].pw = w; PCS[i].ph = h; } }
    return true;
}
static void bake(int N) {
    A = Atlas(); A.N = N; float lo = 20, hi = 6000; for (int i = 0; i < 11; ++i) { float m = std::sqrt(lo*hi); if (pack(N,m,false)) lo = m; else hi = m; } pack(N,lo,true); A.ppm = lo;
    for (Piece& P : PCS) if (P.owner >= 0) { Piece& O = PCS[P.owner]; P.px = O.px; P.py = O.py; P.pw = O.pw; P.ph = O.ph; }
    size_t T = (size_t)N*N; A.c.assign(T,Vec3(.3f,.3f,.3f)); A.al.assign(T,1); A.r.assign(T,.8f); A.m.assign(T,0); A.ao.assign(T,1); A.nx.assign(T,0); A.ny.assign(T,0); A.ok.assign(T,0);
    std::vector<int> id; double area = 0; for (size_t i = 0; i < PCS.size(); ++i) if (PCS[i].owner < 0) { id.push_back((int)i); area += (double)PCS[i].pw*PCS[i].ph; } A.fill = (float)(area/T);
    std::sort(id.begin(), id.end(), [&](int a, int b) { return PCS[a].pw*PCS[a].ph > PCS[b].pw*PCS[b].ph; });
    par((int)id.size(), [&](int k) {
        Piece& P = PCS[id[k]]; int w = P.pw, h = P.ph; std::vector<float> H((size_t)w*h,0), SX((size_t)w*h,1), SY((size_t)w*h,1); std::vector<uint8_t> ok((size_t)w*h,0); float kx = w/P.AW(), ky = h/P.AH();
        for (size_t t = 0; t+2 < P.ix.size(); t += 3) {
            const Vtx &A0 = P.v[P.ix[t]], &A1 = P.v[P.ix[t+1]], &A2 = P.v[P.ix[t+2]];
            float x0 = P.ax(A0)*kx, y0 = P.ay(A0)*ky, x1 = P.ax(A1)*kx, y1 = P.ay(A1)*ky, x2 = P.ax(A2)*kx, y2 = P.ay(A2)*ky;
            float det = (x1-x0)*(y2-y0)-(x2-x0)*(y1-y0); if (std::fabs(det) < 1e-9f) continue;
            int ix0 = std::max(0,(int)std::floor(std::min(x0,std::min(x1,x2))-1)), ix1 = std::min(w-1,(int)std::ceil(std::max(x0,std::max(x1,x2))+1)), iy0 = std::max(0,(int)std::floor(std::min(y0,std::min(y1,y2))-1)), iy1 = std::min(h-1,(int)std::ceil(std::max(y0,std::max(y1,y2))+1));
            for (int y = iy0; y <= iy1; ++y) for (int x = ix0; x <= ix1; ++x) {
                size_t o = (size_t)y*w+x; if (ok[o] == 2) continue; float X = x+.5f, Y = y+.5f; float b1 = ((X-x0)*(y2-y0)-(x2-x0)*(Y-y0))/det, b2 = ((x1-x0)*(Y-y0)-(X-x0)*(y1-y0))/det, b0 = 1-b1-b2;
                float mn = std::min(b0,std::min(b1,b2)); bool inside = mn >= -1e-4f; if (!inside && (ok[o] || mn < -.6f)) continue;
                S s; s.seed = id[k]; s.P = A0.p*b0+A1.p*b1+A2.p*b2; s.N = normalizeSafe(A0.n*b0+A1.n*b1+A2.n*b2,A0.n); auto L = [&](float a, float b, float c) { return a*b0+b*b1+c*b2; };
                s.a = L(A0.a,A1.a,A2.a); s.b = L(A0.b,A1.b,A2.b); s.u = L(A0.u,A1.u,A2.u); s.v = L(A0.v,A1.v,A2.v); s.W = P.W; s.H = P.H; s.edge = saturate(L(A0.edge,A1.edge,A2.edge)); float di = L(A0.d,A1.d,A2.d); s.ao = saturate(L(A0.ao,A1.ao,A2.ao)); s.d = di;
                float extra = 0; if (P.disp) { float dt = P.disp(fr(s.u),saturate(s.v)); extra = dt-di; s.d = dt; }
                M m; if (P.paint) P.paint(s,m); m.h += extra; ok[o] = inside ? 2 : 1; H[o] = m.h; SX[o] = L(A0.sx,A1.sx,A2.sx); SY[o] = L(A0.sy,A1.sy,A2.sy);
                size_t q = (size_t)(P.py+y)*N+(P.px+x); float ao = saturate(m.ao); Vec3 c = m.c*lerpf(.82f,1.f,ao); c.x = clampf(c.x,.02f,.93f); c.y = clampf(c.y,.02f,.93f); c.z = clampf(c.z,.02f,.93f);
                A.c[q] = c; A.al[q] = P.cut ? saturate(m.alpha) : 1.f; A.r[q] = clampf(m.r,.05f,1); A.m[q] = saturate(m.m); A.ao[q] = ao; A.ok[q] = 1;
            } }
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) { size_t o = (size_t)y*w+x; if (!ok[o]) continue;
            auto g = [&](int X, int Y, float& v) { if (X < 0 || Y < 0 || X >= w || Y >= h) return false; size_t p = (size_t)Y*w+X; if (!ok[p]) return false; v = H[p]; return true; };
            float c = H[o], l = c, r = c, d = c, u = c; int nx = (g(x-1,y,l)?1:0)+(g(x+1,y,r)?1:0), ny = (g(x,y-1,d)?1:0)+(g(x,y+1,u)?1:0);
            float gx = nx ? (r-l)/(nx*SX[o]/kx) : 0, gy = ny ? (u-d)/(ny*SY[o]/ky) : 0; float cl = 1.6f; gx = clampf(gx,-cl,cl); gy = clampf(gy,-cl,cl); float il = 1/std::sqrt(1+gx*gx+gy*gy); size_t q = (size_t)(P.py+y)*N+(P.px+x); A.nx[q] = -gx*il; A.ny[q] = -gy*il; }
    });
    for (int it = 0; it < 20; ++it) { std::vector<uint8_t> ok2 = A.ok; par(N, [&](int y) { for (int x = 0; x < N; ++x) { size_t o = (size_t)y*N+x; if (A.ok[o]) continue; for (int k = 0; k < 8; ++k) { static const int dx[] = {1,-1,0,0,1,1,-1,-1}, dy[] = {0,0,1,-1,1,-1,1,-1}; int X = x+dx[k], Y = y+dy[k]; if (X<0||Y<0||X>=N||Y>=N) continue; size_t p = (size_t)Y*N+X; if (!A.ok[p]) continue; A.c[o]=A.c[p]; A.al[o]=A.al[p]; A.r[o]=A.r[p]; A.m[o]=A.m[p]; A.ao[o]=A.ao[p]; A.nx[o]=A.nx[p]; A.ny[o]=A.ny[p]; ok2[o] = 1; break; } } }); A.ok = ok2; }
}

// -------------------------------------------------------------------- png ---
static uint32_t crcT[256]; static void crcInit() { for (uint32_t n = 0; n < 256; ++n) { uint32_t c = n; for (int k = 0; k < 8; ++k) c = c&1 ? 0xedb88320u^(c>>1) : c>>1; crcT[n] = c; } }
static void pngOut(const std::string& path, int w, int h, int ch, const std::vector<uint8_t>& px) {
    FILE* f = fopen(path.c_str(),"wb"); if (!f) { printf("cannot write %s\n",path.c_str()); return; } crcInit();
    auto be = [](uint32_t v, uint8_t* b) { b[0]=v>>24; b[1]=v>>16; b[2]=v>>8; b[3]=v; };
    auto chunk = [&](const char* t, const std::vector<uint8_t>& d) { uint8_t b[4]; be((uint32_t)d.size(),b); fwrite(b,1,4,f); fwrite(t,1,4,f); if (!d.empty()) fwrite(d.data(),1,d.size(),f); uint32_t c = 0xffffffffu; for (int i = 0; i < 4; ++i) c = crcT[(c^(uint8_t)t[i])&255]^(c>>8); for (uint8_t x : d) c = crcT[(c^x)&255]^(c>>8); be(c^0xffffffffu,b); fwrite(b,1,4,f); };
    const uint8_t sig[8] = {137,80,78,71,13,10,26,10}; fwrite(sig,1,8,f); std::vector<uint8_t> hd(13); be(w,&hd[0]); be(h,&hd[4]); hd[8]=8; hd[9]= ch==4?6:ch==3?2:0; chunk("IHDR",hd);
    std::vector<uint8_t> raw; raw.reserve((size_t)h*((size_t)w*ch+1)); for (int y = 0; y < h; ++y) { raw.push_back(0); raw.insert(raw.end(), px.begin()+(size_t)y*w*ch, px.begin()+(size_t)(y+1)*w*ch); }
    std::vector<uint8_t> z; z.reserve(raw.size()+raw.size()/60000*5+64); z.push_back(0x78); z.push_back(1); uint32_t a = 1, b2 = 0;
    for (size_t o = 0; o < raw.size();) { size_t n = std::min<size_t>(65535,raw.size()-o); z.push_back(o+n >= raw.size()); z.push_back(n&255); z.push_back(n>>8); z.push_back(~n&255); z.push_back((~n>>8)&255); z.insert(z.end(),raw.begin()+o,raw.begin()+o+n); for (size_t i = 0; i < n; ++i) { a = (a+raw[o+i])%65521; b2 = (b2+a)%65521; } o += n; }
    z.resize(z.size()+4); be((b2<<16)|a,&z[z.size()-4]); chunk("IDAT",z); chunk("IEND",{}); fclose(f);
}
static void writeAtlas(const std::string& dir, const std::string& name) {
    CreateDirectoryA(dir.c_str(),nullptr); size_t T = (size_t)A.N*A.N; std::vector<uint8_t> c(T*4), n(T*3), r(T), m(T), o(T); auto u8 = [](float v) { return (uint8_t)clampf(v*255+.5f,0,255); };
    for (size_t i = 0; i < T; ++i) { c[i*4]=u8(A.c[i].x); c[i*4+1]=u8(A.c[i].y); c[i*4+2]=u8(A.c[i].z); c[i*4+3]=u8(A.al[i]); n[i*3]=u8(A.nx[i]*.5f+.5f); n[i*3+1]=u8(A.ny[i]*.5f+.5f); n[i*3+2]=u8(std::sqrt(saturate(1-A.nx[i]*A.nx[i]-A.ny[i]*A.ny[i]))*.5f+.5f); r[i]=u8(A.r[i]); m[i]=u8(A.m[i]); o[i]=u8(A.ao[i]); }
    std::vector<std::thread> th; std::string p = dir+"\\"+name; th.emplace_back([&] { pngOut(p+"_Color.png",A.N,A.N,4,c); }); th.emplace_back([&] { pngOut(p+"_NormalDX.png",A.N,A.N,3,n); }); th.emplace_back([&] { pngOut(p+"_Roughness.png",A.N,A.N,1,r); }); th.emplace_back([&] { pngOut(p+"_Metallic.png",A.N,A.N,1,m); }); th.emplace_back([&] { pngOut(p+"_AmbientOcclusion.png",A.N,A.N,1,o); }); for (auto& x : th) x.join();
}

// ----------------------------------------------------------------- detail ---
// Nine tiles of 0.25 m, 512 texels: normal xy, brightness, roughness. All tile.
static float tn(float x, float y, int px, int py, int seed) {
    int ix = (int)std::floor(x), iy = (int)std::floor(y); float fx = x-ix, fy = y-iy; float u = fx*fx*fx*(fx*(fx*6-15)+10), v = fy*fy*fy*(fy*(fy*6-15)+10);
    auto g = [&](int i, int j) { int a = ((ix+i)%px+px)%px, b = ((iy+j)%py+py)%py; float an = hf(a,b,seed)*2*kPi; return std::cos(an)*(fx-i)+std::sin(an)*(fy-j); };
    return lerpf(lerpf(g(0,0),g(1,0),u),lerpf(g(0,1),g(1,1),u),v)*1.4f;
}
static Cell tcell(float x, float y, int p, int seed) { int ix = (int)std::floor(x), iy = (int)std::floor(y); Cell r = {9,9,0}; for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) { int a = ((ix+i)%p+p)%p, b = ((iy+j)%p+p)%p; float qx = ix+i+hf(a,b,seed), qy = iy+j+hf(a,b,seed+9); float d = std::sqrt(sq(qx-x)+sq(qy-y)); if (d < r.d1) { r.d2 = r.d1; r.d1 = d; r.id = (int)(hsh(a,b,seed)&0xffff); } else if (d < r.d2) r.d2 = d; } return r; }
static void writeDetail(const std::string& dir) {
    const int N = 512, K = 9; std::vector<uint8_t> px((size_t)N*N*K*4); const float tile = .25f;
    for (int s = 0; s < K; ++s) {
        std::vector<float> H((size_t)N*N), C((size_t)N*N,.5f), R((size_t)N*N,.5f);
        par(N, [&](int y) { for (int x = 0; x < N; ++x) { float u = (x+.5f)/N, v = (y+.5f)/N; size_t o = (size_t)y*N+x; float h = 0, c = .5f, r = .5f; auto T = [&](int f, int sd) { return tn(u*f,v*f,f,f,sd); };
            switch (s) {
                case 1: { float a = T(72,1), b = T(150,2), d = T(18,3); Cell q = tcell(u*40,v*40,40,5); float pit = hf(q.id,1,1) < .14f ? 1-sst(.10f,.26f,q.d1) : 0; h = .00010f*a+.00004f*b-.00022f*pit; c = .5f+.06f*d+.05f*b-.16f*pit; r = .5f+.10f*a+.12f*pit; break; }
                case 2: { float a = tn(u*5,v*150,5,150,1), b = tn(u*14,v*250,14,250,2), d = tn(u*3,v*40,3,40,3); float pore = sst(.30f,.55f,tn(u*22,v*210,22,210,7)); h = .00010f*a+.00006f*b-.00020f*pore; c = .5f+.12f*a+.08f*b+.06f*d-.20f*pore; r = .5f+.10f*a+.08f*pore; break; }
                case 3: { float a = T(130,1), b = T(250,2), d = T(34,3), e = T(10,4); Cell q = tcell(u*46,v*46,46,5); float pit = hf(q.id,1,1) < .12f ? 1-sst(.10f,.28f,q.d1) : 0; h = .00007f*a+.00004f*b+.00014f*d-.00035f*pit; c = .5f+.04f*a+.06f*d+.05f*e-.14f*pit; r = .5f+.10f*a+.08f*d; break; }
                case 4: { Cell q = tcell(u*90,v*90,90,1), q2 = tcell(u*170,v*170,170,7); float k = hf(q.id,2,2); h = .00010f*k+.00005f*(1-q2.d1)+.00012f*T(26,4); c = .5f+(k > .72f ? .16f : k < .16f ? -.26f : 0.f)+(hf(q2.id,3,3) < .10f ? -.22f : 0.f); r = .5f+(k > .72f ? -.16f : .04f); break; }
                case 5: { float a = T(110,1), b = T(240,2), d = T(22,3); Cell q = tcell(u*30,v*30,30,5), g2 = tcell(u*120,v*120,120,6); float pit = hf(q.id,1,1) < .20f ? 1-sst(.08f+.10f*hf(q.id,4,4),.22f+.12f*hf(q.id,4,4),q.d1) : 0; h = .00012f*a+.00008f*b+.00010f*(hf(g2.id,1,1)-.5f)-.00060f*pit; c = .5f+.08f*(hf(g2.id,2,2)-.5f)+.05f*b+.05f*d-.24f*pit; r = .5f+.06f*a; break; }
                case 6: { Cell q = tcell(u*110,v*110,110,1); h = .00006f*sst(0.f,.3f,q.d2-q.d1)+.00002f*T(220,2); c = .5f+.03f*T(60,3); float sc = sst(.52f,.62f,tn(u*3+tn(u*8,v*8,8,8,4)*.3f,v*240,3,240,9)); c += .05f*sc; r = .5f+.06f*T(40,5)+.08f*sc; break; }
                case 7: { float a = tn(u*90,v*24,90,24,1), b = tn(u*24,v*110,24,110,2), d = T(180,3); h = .00005f*a+.00005f*b+.00003f*d; c = .5f+.05f*a+.05f*b; r = .5f+.06f*d; break; }
                case 8: { float a = std::sin(u*2*kPi*110), b = std::sin(v*2*kPi*110); h = .00012f*a*b+.00006f*T(90,2); c = .5f+.07f*a*b+.05f*T(60,3); r = .5f; break; }
                default: break; }
            H[o] = h; C[o] = c; R[o] = r; } });
        const float mpt = tile/N; for (int y = 0; y < N; ++y) for (int x = 0; x < N; ++x) { auto at = [&](int X, int Y) { return H[(size_t)((Y+N)%N)*N+((X+N)%N)]; }; float gx = (at(x+1,y)-at(x-1,y))/(2*mpt), gy = (at(x,y+1)-at(x,y-1))/(2*mpt); gx = clampf(gx,-1.2f,1.2f); gy = clampf(gy,-1.2f,1.2f); float il = 1/std::sqrt(1+gx*gx+gy*gy); size_t q = ((size_t)(s*N+y)*N+x)*4, o = (size_t)y*N+x; px[q] = (uint8_t)clampf((-gx*il*.5f+.5f)*255+.5f,0,255); px[q+1] = (uint8_t)clampf((-gy*il*.5f+.5f)*255+.5f,0,255); px[q+2] = (uint8_t)clampf(C[o]*255+.5f,0,255); px[q+3] = (uint8_t)clampf(R[o]*255+.5f,0,255); }
    }
    pngOut(dir+"\\detail.png",N,N*K,4,px);
}

// ----------------------------------------------------------------- export ---
struct PV { float p[3]; int16_t n[4]; int8_t t[4]; float uv[2], duv[2]; uint8_t c0[4], c1[4]; };
struct LodOut { uint32_t first, opaque, cut, base; };
struct ModelOut { char name[32]; float half[3], pivot[3], lo[3], hi[3]; LodOut lod[3]; };
static std::vector<PV> VB; static std::vector<uint32_t> IB; static std::vector<ModelOut> MO;
static int8_t s8(float x) { return (int8_t)clampf(x*127+(x<0?-.5f:.5f),-127,127); }
static int16_t s16(float x) { return (int16_t)clampf(x*32767+(x<0?-.5f:.5f),-32767,32767); }
static uint8_t u8(float x) { return (uint8_t)clampf(x*255+.5f,0,255); }
struct Rect { int px, py, pw, ph; };
static void collect(int model, const std::vector<int>& ids, const std::vector<Rect>& rc, float minArea, LodOut& L, ModelOut& mo, bool first) {
    L.base = (uint32_t)VB.size(); L.first = (uint32_t)IB.size(); L.opaque = L.cut = 0; float N = (float)A.N; (void)model;
    for (int pass = 0; pass < 2; ++pass) for (int k : ids) {
        Piece& P = PCS[k]; if ((int)P.cut != pass || LOD > P.maxLod) continue; if (minArea > 0 && P.W*P.H < minArea && !P.cut) continue;
        const Rect& r = rc[k]; uint32_t base = (uint32_t)VB.size()-L.base;
        for (Vtx& q : P.v) { PV v; v.p[0]=q.p.x; v.p[1]=q.p.y; v.p[2]=q.p.z; Vec3 n = normalizeSafe(q.n,Vec3(0,1,0)), t = normalizeSafe(q.t,Vec3(1,0,0)); v.n[0]=s16(n.x); v.n[1]=s16(n.y); v.n[2]=s16(n.z); v.n[3]=0; v.t[0]=s8(t.x); v.t[1]=s8(t.y); v.t[2]=s8(t.z); v.t[3]=q.tw<0?-127:127;
            v.uv[0]=(r.px+P.ax(q)/P.AW()*r.pw)/N; v.uv[1]=(r.py+P.ay(q)/P.AH()*r.ph)/N; v.duv[0]=P.ax(q); v.duv[1]=P.ay(q); v.c0[0]=u8(q.ao); v.c0[1]=u8(P.emis); v.c0[2]=u8(P.tint); v.c0[3]=(uint8_t)P.detail; v.c1[0]=u8(P.mul.x*.5f); v.c1[1]=u8(P.mul.y*.5f); v.c1[2]=u8(P.mul.z*.5f); v.c1[3]=u8(q.shel); VB.push_back(v);
            if (first) { mo.lo[0]=std::min(mo.lo[0],q.p.x); mo.lo[1]=std::min(mo.lo[1],q.p.y); mo.lo[2]=std::min(mo.lo[2],q.p.z); mo.hi[0]=std::max(mo.hi[0],q.p.x); mo.hi[1]=std::max(mo.hi[1],q.p.y); mo.hi[2]=std::max(mo.hi[2],q.p.z); } }
        for (uint32_t i : P.ix) IB.push_back(base+i); if (pass) L.cut += (uint32_t)P.ix.size(); else L.opaque += (uint32_t)P.ix.size();
    }
}
static std::string ONLY;
static void buildAll(int lib) { PCS.clear(); SHARE.clear(); for (size_t m = 0; m < MODELS.size(); ++m) { Model& M0 = MODELS[m]; if (M0.atlas != lib || (!ONLY.empty() && M0.name.find(ONLY) == std::string::npos)) continue; G = Ctx(); G.model = (int)m; G.dens = M0.dens; G.gstep = M0.gstep; M0.build(); } }

int main(int argc, char** argv) {
    int N = 4096, lib = -1; std::string out = "."; for (int i = 1; i < argc; ++i) { std::string a = argv[i]; if (a == "-n" && i+1 < argc) N = atoi(argv[++i]); else if (a == "-only" && i+1 < argc) ONLY = argv[++i]; else if (a == "-lib" && i+1 < argc) lib = atoi(argv[++i]); else if (a == "-out" && i+1 < argc) out = argv[++i]; }
    fontInit(); registerStreet(); registerLandmarks(); double t0 = now();
    for (int L = 0; L < 2; ++L) {
        if (lib >= 0 && lib != L) continue; VB.clear(); IB.clear(); MO.clear(); ROT0.clear(); LOD = 0; buildAll(L); if (PCS.empty()) continue;
        int bad = 0; size_t own = 0; for (Piece& P : PCS) { own += P.owner < 0; for (Vtx& v : P.v) if (!(v.p.x == v.p.x) || !(v.n.x == v.n.x)) { ++bad; v.p = Vec3(0,0,0); v.n = Vec3(0,1,0); v.t = Vec3(1,0,0); } }
        size_t pieces = PCS.size(); bakeAO(L == 1); printf("lib %d: %zu pieces, %zu charts, nan %d, ao %.1fs\n",L,pieces,own,bad,now()-t0);
        bake(N); printf("  bake %.1fs  %.0f px/m  fill %.2f\n",now()-t0,A.ppm,A.fill);
        std::vector<Rect> rc; for (Piece& P : PCS) rc.push_back({P.px,P.py,P.pw,P.ph});
        std::vector<int> mids; for (size_t m = 0; m < MODELS.size(); ++m) { if (MODELS[m].atlas != L) continue; bool any = false; for (Piece& P : PCS) if (P.model == (int)m) { any = true; break; } if (!any) continue; ModelOut mo = {}; strncpy(mo.name,MODELS[m].name.c_str(),31); Model& q = MODELS[m]; mo.half[0]=q.half.x; mo.half[1]=q.half.y; mo.half[2]=q.half.z; mo.pivot[0]=q.pivot.x; mo.pivot[1]=q.pivot.y; mo.pivot[2]=q.pivot.z; for (int i = 0; i < 3; ++i) { mo.lo[i] = 1e9f; mo.hi[i] = -1e9f; } MO.push_back(mo); mids.push_back((int)m); }
        for (int l = 0; l < 3; ++l) { LOD = l; if (l) { buildAll(L); bakeAO(L == 1); if (PCS.size() != pieces) printf("  LOD %d piece mismatch %zu\n",l,PCS.size()); }
            std::vector<std::vector<int>> of(MODELS.size()); for (size_t i = 0; i < PCS.size(); ++i) of[PCS[i].model].push_back((int)i);
            for (size_t k = 0; k < mids.size(); ++k) collect(mids[k],of[mids[k]],rc,l == 2 ? 2.5e-3f : l == 1 ? 2.0e-4f : 0.f,MO[k].lod[l],MO[k],l == 0); }
        LOD = 0; buildAll(L); std::vector<double> share(MODELS.size(),0); double sum = 0; for (Piece& P : PCS) if (P.owner < 0) { double a = (double)P.W*P.H*P.dens*P.dens; share[P.model] += a; sum += a; } size_t tot[3] = {0,0,0}; for (size_t mi = 0; mi < MO.size(); ++mi) { ModelOut& m = MO[mi]; printf("  %-18s %4.1f%% tris %6u %6u %6u   x %.2f..%.2f y %.2f..%.2f z %.2f..%.2f\n",m.name,100*share[mids[mi]]/sum,(m.lod[0].opaque+m.lod[0].cut)/3,(m.lod[1].opaque+m.lod[1].cut)/3,(m.lod[2].opaque+m.lod[2].cut)/3,m.lo[0],m.hi[0],m.lo[1],m.hi[1],m.lo[2],m.hi[2]); for (int l = 0; l < 3; ++l) tot[l] += (m.lod[l].opaque+m.lod[l].cut)/3; }
        printf("  total tris %zu %zu %zu, verts %zu (%.1f MB)\n",tot[0],tot[1],tot[2],VB.size(),VB.size()*sizeof(PV)/1048576.0);
        std::string name = L ? "landmarks" : "props", dir = out+"\\"+name; CreateDirectoryA(dir.c_str(),nullptr);
        FILE* f = fopen((dir+"\\"+name+".mesh").c_str(),"wb"); uint32_t hd[6] = {0x4C504D50u /* PMPL */,1u,(uint32_t)sizeof(PV),(uint32_t)MO.size(),(uint32_t)VB.size(),(uint32_t)IB.size()}; fwrite(hd,4,6,f); fwrite(MO.data(),sizeof(ModelOut),MO.size(),f); fwrite(VB.data(),sizeof(PV),VB.size(),f); fwrite(IB.data(),4,IB.size(),f); fclose(f);
        writeAtlas(dir,name); if (L == 0) writeDetail(dir); printf("  written %.1fs\n",now()-t0);
    }
    return 0;
}
