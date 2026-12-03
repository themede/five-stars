// soldier generator + bake + engine preview
#include "body.h"
#include "../../src/core/Window.h"
#include "../../src/render/Renderer.h"
#include "../../src/render/MeshBuilder.h"
#include <chrono>


static int NT = std::max(1u, std::thread::hardware_concurrency());
template <class F> void par(int n, F f) { std::atomic<int> k(0); std::vector<std::thread> t; for (int i = 0; i < NT; ++i) t.emplace_back([&] { for (;;) { int j = k++; if (j >= n) break; f(j); } }); for (auto& x : t) x.join(); }
static double now() { using namespace std::chrono; return duration<double>(steady_clock::now().time_since_epoch()).count(); }

// ------------------------------------------------------------------- bvh ---
struct Tri { Vec3 a, e1, e2; int group; };
struct Node { Vec3 lo, hi; int l, r, s, n; };
static std::vector<Tri> TR; static std::vector<int> TI; static std::vector<Node> BN;
static int buildBvh(int s, int n) {
    int id = (int)BN.size(); BN.push_back(Node()); Vec3 lo(1e9f,1e9f,1e9f), hi(-1e9f,-1e9f,-1e9f), cl = lo, ch = hi;
    for (int i = s; i < s+n; ++i) { const Tri& t = TR[TI[i]]; Vec3 b = t.a+t.e1, c = t.a+t.e2; lo = minV(lo,minV(t.a,minV(b,c))); hi = maxV(hi,maxV(t.a,maxV(b,c))); Vec3 m = (t.a+b+c)*(1/3.f); cl = minV(cl,m); ch = maxV(ch,m); }
    BN[id].lo = lo; BN[id].hi = hi; BN[id].s = s; BN[id].n = n; BN[id].l = BN[id].r = -1;
    if (n <= 6) return id;
    Vec3 d = ch-cl; int ax = d.x > d.y ? (d.x > d.z ? 0 : 2) : (d.y > d.z ? 1 : 2);
    auto key = [&](int i) { const Tri& t = TR[i]; Vec3 m = t.a*3.f+t.e1+t.e2; return ax == 0 ? m.x : ax == 1 ? m.y : m.z; };
    int h = n/2; std::nth_element(TI.begin()+s, TI.begin()+s+h, TI.begin()+s+n, [&](int a, int b) { return key(a) < key(b); });
    int l = buildBvh(s,h); int r = buildBvh(s+h,n-h); BN[id].l = l; BN[id].r = r; BN[id].n = 0; return id;
}
static float trace(const Vec3& o, const Vec3& d, float tmax, int mask) {
    Vec3 inv(1/(std::fabs(d.x)<1e-9f?1e-9f:d.x),1/(std::fabs(d.y)<1e-9f?1e-9f:d.y),1/(std::fabs(d.z)<1e-9f?1e-9f:d.z)); int st[64], sp = 0; st[sp++] = 0; float best = tmax;
    while (sp) { const Node& n = BN[st[--sp]];
        float t1=(n.lo.x-o.x)*inv.x,t2=(n.hi.x-o.x)*inv.x,a=std::min(t1,t2),b=std::max(t1,t2); t1=(n.lo.y-o.y)*inv.y;t2=(n.hi.y-o.y)*inv.y;a=std::max(a,std::min(t1,t2));b=std::min(b,std::max(t1,t2)); t1=(n.lo.z-o.z)*inv.z;t2=(n.hi.z-o.z)*inv.z;a=std::max(a,std::min(t1,t2));b=std::min(b,std::max(t1,t2));
        if (b < std::max(a,0.f) || a > best) continue;
        if (n.l >= 0) { st[sp++] = n.l; st[sp++] = n.r; continue; }
        for (int i = n.s; i < n.s+n.n; ++i) { const Tri& t = TR[TI[i]]; if (!(t.group & mask)) continue; Vec3 p = cross(d,t.e2); float det = dot(t.e1,p); if (std::fabs(det) < 1e-14f) continue; float iv = 1/det; Vec3 q = o-t.a; float u = dot(q,p)*iv; if (u < 0 || u > 1) continue; Vec3 r = cross(q,t.e1); float v = dot(d,r)*iv; if (v < 0 || u+v > 1) continue; float x = dot(t.e2,r)*iv; if (x > 1e-4f && x < best) best = x; } }
    return best;
}
static void bakeAO() {
    for (Piece& P : PCS) for (size_t i = 0; i+2 < P.ix.size(); i += 3) { Tri t; t.a = P.v[P.ix[i]].p; t.e1 = P.v[P.ix[i+1]].p-t.a; t.e2 = P.v[P.ix[i+2]].p-t.a; t.group = P.group; TR.push_back(t); }
    TI.resize(TR.size()); for (size_t i = 0; i < TI.size(); ++i) TI[i] = (int)i; buildBvh(0,(int)TI.size());
    auto see = [](int g) { switch (g) { case gT: return gT|gH; case gH: return gH|gT; case gAL: return (int)gAL; case gAR: return (int)gAR; case gLL: return gLL|gT|gBoot; case gLR: return gLR|gT|gBoot; case gBoot: return gBoot|gLL|gLR; default: return g; } };
    par((int)PCS.size(), [&](int k) { Piece& P = PCS[k]; int mask = see(P.group); float R = P.group == gGun ? .06f : .16f;
        for (Vtx& v : P.v) { Vec3 n = v.n, t = normalize(std::fabs(n.y)<.9f?cross(n,Vec3(0,1,0)):cross(n,Vec3(1,0,0))), b = cross(n,t); Vec3 o = v.p+n*.0012f; float s = 0; const int N = 96;
            for (int i = 0; i < N; ++i) { float u1 = (i+.5f)/N, u2 = fr(i*.61803399f); float r = std::sqrt(u1), a = 2*kPi*u2; Vec3 d = t*(r*std::cos(a))+b*(r*std::sin(a))+n*std::sqrt(1-u1); float h = trace(o,d,R,mask); s += h >= R ? 1.f : std::pow(h/R,.6f); }
            v.ao = std::pow(s/N,1.15f); } });
}

// ------------------------------------------------------------------ atlas ---
struct Atlas { int N = 0; std::vector<Vec3> c; std::vector<float> r, m, ao; std::vector<float> nx, ny; std::vector<uint8_t> ok; float ppm = 0; float fill = 0; };
static Atlas AT[2];
static bool pack(int atlas, int N, float ppm, bool commit) {
    std::vector<int> id; for (size_t i = 0; i < PCS.size(); ++i) if (PCS[i].atlas == atlas) id.push_back((int)i);
    auto sz = [&](int i, int& w, int& h) { w = std::max(3,(int)std::ceil(PCS[i].AW()*ppm*PCS[i].dens)); h = std::max(3,(int)std::ceil(PCS[i].AH()*ppm*PCS[i].dens)); };
    std::sort(id.begin(), id.end(), [&](int a, int b) { return PCS[a].AH()*PCS[a].dens > PCS[b].AH()*PCS[b].dens; });
    const int pad = 5; // skyline packer
    std::vector<int> sky(N,0);
    for (int i : id) { int w,h; sz(i,w,h); int W = w+2*pad, Hh = h+2*pad; if (W > N) return false; int bx = -1, by = 1<<30;
        for (int x = 0; x+W <= N; x += 4) { int y = 0; for (int k = 0; k < W; k += 2) y = std::max(y,sky[x+k]); y = std::max(y,sky[x+W-1]); if (y < by) { by = y; bx = x; } }
        if (by+Hh > N) return false; for (int k = 0; k < W; ++k) sky[bx+k] = by+Hh; if (commit) { PCS[i].px = bx+pad; PCS[i].py = by+pad; PCS[i].pw = w; PCS[i].ph = h; } }
    return true;
}
static void bake(int atlas, int N) {
    Atlas& A = AT[atlas]; A.N = N; float lo = 50, hi = 12000; for (int i = 0; i < 12; ++i) { float m = std::sqrt(lo*hi); if (pack(atlas,N,m,false)) lo = m; else hi = m; } pack(atlas,N,lo,true); A.ppm = lo;
    size_t T = (size_t)N*N; A.c.assign(T,Vec3(.3f,.3f,.3f)); A.r.assign(T,.8f); A.m.assign(T,0); A.ao.assign(T,1); A.nx.assign(T,0); A.ny.assign(T,0); A.ok.assign(T,0);
    std::vector<int> id; double area = 0; for (size_t i = 0; i < PCS.size(); ++i) if (PCS[i].atlas == atlas) { id.push_back((int)i); area += (double)PCS[i].pw*PCS[i].ph; } A.fill = (float)(area/T);
    std::sort(id.begin(), id.end(), [&](int a, int b) { return PCS[a].pw*PCS[a].ph > PCS[b].pw*PCS[b].ph; });
    par((int)id.size(), [&](int k) {
        Piece& P = PCS[id[k]]; int w = P.pw, h = P.ph; std::vector<float> H((size_t)w*h,0), SX((size_t)w*h,1), SY((size_t)w*h,1); std::vector<uint8_t> ok((size_t)w*h,0);
        float kx = w/P.AW(), ky = h/P.AH();
        for (size_t t = 0; t+2 < P.ix.size(); t += 3) {
            const Vtx &A0 = P.v[P.ix[t]], &A1 = P.v[P.ix[t+1]], &A2 = P.v[P.ix[t+2]];
            float x0 = P.ax(A0)*kx, y0 = P.ay(A0)*ky, x1 = P.ax(A1)*kx, y1 = P.ay(A1)*ky, x2 = P.ax(A2)*kx, y2 = P.ay(A2)*ky;
            float det = (x1-x0)*(y2-y0)-(x2-x0)*(y1-y0); if (std::fabs(det) < 1e-9f) continue;
            int ix0 = std::max(0,(int)std::floor(std::min(x0,std::min(x1,x2))-1)), ix1 = std::min(w-1,(int)std::ceil(std::max(x0,std::max(x1,x2))+1)), iy0 = std::max(0,(int)std::floor(std::min(y0,std::min(y1,y2))-1)), iy1 = std::min(h-1,(int)std::ceil(std::max(y0,std::max(y1,y2))+1));
            for (int y = iy0; y <= iy1; ++y) for (int x = ix0; x <= ix1; ++x) {
                size_t o = (size_t)y*w+x; float X = x+.5f, Y = y+.5f; float b1 = ((X-x0)*(y2-y0)-(x2-x0)*(Y-y0))/det, b2 = ((x1-x0)*(Y-y0)-(X-x0)*(y1-y0))/det, b0 = 1-b1-b2;
                float mn = std::min(b0,std::min(b1,b2)); bool inside = mn >= -1e-4f; if (!inside && (ok[o] || mn < -.6f)) continue; if (ok[o] == 2) continue;
                S s; s.P = A0.p*b0+A1.p*b1+A2.p*b2; s.N = normalizeSafe(A0.n*b0+A1.n*b1+A2.n*b2,A0.n);
                auto L = [&](float a, float b, float c) { return a*b0+b*b1+c*b2; };
                s.a = L(A0.a,A1.a,A2.a); s.b = L(A0.b,A1.b,A2.b); s.u = L(A0.u,A1.u,A2.u); s.v = L(A0.v,A1.v,A2.v); s.W = P.W; s.H = P.H; s.edge = saturate(L(A0.edge,A1.edge,A2.edge)); float di = L(A0.d,A1.d,A2.d); s.ao = saturate(L(A0.ao,A1.ao,A2.ao)); s.d = di;
                float extra = 0; if (P.disp) { float dt = P.disp(fr(s.u),saturate(s.v)); extra = dt-di; s.d = dt; }
                M m; if (P.paint) P.paint(s,m); m.h += extra; ok[o] = inside ? 2 : 1; H[o] = m.h; SX[o] = L(A0.sx,A1.sx,A2.sx); SY[o] = L(A0.sy,A1.sy,A2.sy);
                size_t q = (size_t)(P.py+y)*N+(P.px+x); float ao = saturate(s.ao*m.ao); Vec3 c = m.c*lerpf(.80f,1.f,ao); c.x = clampf(c.x,.012f,.95f); c.y = clampf(c.y,.012f,.95f); c.z = clampf(c.z,.012f,.95f);
                A.c[q] = c; A.r[q] = clampf(m.r,.045f,1); A.m[q] = saturate(m.m); A.ao[q] = ao; A.ok[q] = 1;
            } }
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) { size_t o = (size_t)y*w+x; if (!ok[o]) continue;
            auto g = [&](int X, int Y, float& v) { if (X < 0 || Y < 0 || X >= w || Y >= h) return false; size_t p = (size_t)Y*w+X; if (!ok[p]) return false; v = H[p]; return true; };
            float c = H[o], l = c, r = c, d = c, u = c; int nx = (g(x-1,y,l)?1:0)+(g(x+1,y,r)?1:0), ny = (g(x,y-1,d)?1:0)+(g(x,y+1,u)?1:0);
            float gx = nx ? (r-l)/(nx*SX[o]/kx) : 0, gy = ny ? (u-d)/(ny*SY[o]/ky) : 0; float cl = 1.6f; gx = clampf(gx,-cl,cl); gy = clampf(gy,-cl,cl); float il = 1/std::sqrt(1+gx*gx+gy*gy); size_t q = (size_t)(P.py+y)*N+(P.px+x); A.nx[q] = -gx*il; A.ny[q] = -gy*il; }
    });
    for (int it = 0; it < 24; ++it) { std::vector<uint8_t> ok2 = A.ok; par(N, [&](int y) { for (int x = 0; x < N; ++x) { size_t o = (size_t)y*N+x; if (A.ok[o]) continue; for (int k = 0; k < 8; ++k) { static const int dx[] = {1,-1,0,0,1,1,-1,-1}, dy[] = {0,0,1,-1,1,-1,1,-1}; int X = x+dx[k], Y = y+dy[k]; if (X<0||Y<0||X>=N||Y>=N) continue; size_t p = (size_t)Y*N+X; if (!A.ok[p]) continue; A.c[o]=A.c[p]; A.r[o]=A.r[p]; A.m[o]=A.m[p]; A.ao[o]=A.ao[p]; A.nx[o]=A.nx[p]; A.ny[o]=A.ny[p]; ok2[o] = 1; break; } } }); A.ok = ok2; }
}

// -------------------------------------------------------------------- png ---
static uint32_t crcT[256]; static void crcInit() { for (uint32_t n = 0; n < 256; ++n) { uint32_t c = n; for (int k = 0; k < 8; ++k) c = c&1 ? 0xedb88320u^(c>>1) : c>>1; crcT[n] = c; } }
static void pngOut(const std::string& path, int w, int h, int ch, const std::vector<uint8_t>& px) {
    FILE* f = fopen(path.c_str(),"wb"); if (!f) { printf("cannot write %s\n",path.c_str()); return; } crcInit();
    auto be = [](uint32_t v, uint8_t* b) { b[0]=v>>24; b[1]=v>>16; b[2]=v>>8; b[3]=v; };
    auto chunk = [&](const char* t, const std::vector<uint8_t>& d) { uint8_t b[4]; be((uint32_t)d.size(),b); fwrite(b,1,4,f); fwrite(t,1,4,f); if (!d.empty()) fwrite(d.data(),1,d.size(),f); uint32_t c = 0xffffffffu; for (int i = 0; i < 4; ++i) c = crcT[(c^(uint8_t)t[i])&255]^(c>>8); for (uint8_t x : d) c = crcT[(c^x)&255]^(c>>8); be(c^0xffffffffu,b); fwrite(b,1,4,f); };
    const uint8_t sig[8] = {137,80,78,71,13,10,26,10}; fwrite(sig,1,8,f); std::vector<uint8_t> hd(13); be(w,&hd[0]); be(h,&hd[4]); hd[8]=8; hd[9]= ch==3?2:0; chunk("IHDR",hd);
    std::vector<uint8_t> raw; raw.reserve((size_t)h*(w*ch+1)); for (int y = 0; y < h; ++y) { raw.push_back(0); raw.insert(raw.end(), px.begin()+(size_t)y*w*ch, px.begin()+(size_t)(y+1)*w*ch); }
    std::vector<uint8_t> z; z.reserve(raw.size()+raw.size()/60000*5+64); z.push_back(0x78); z.push_back(1); uint32_t a = 1, b2 = 0;
    for (size_t o = 0; o < raw.size();) { size_t n = std::min<size_t>(65535,raw.size()-o); z.push_back(o+n >= raw.size()); z.push_back(n&255); z.push_back(n>>8); z.push_back(~n&255); z.push_back((~n>>8)&255); z.insert(z.end(),raw.begin()+o,raw.begin()+o+n); for (size_t i = 0; i < n; ++i) { a = (a+raw[o+i])%65521; b2 = (b2+a)%65521; } o += n; }
    z.resize(z.size()+4); be((b2<<16)|a,&z[z.size()-4]); chunk("IDAT",z); chunk("IEND",{}); fclose(f);
}
static void writeAtlas(int k, const std::string& dir) {
    Atlas& A = AT[k]; CreateDirectoryA(dir.c_str(),nullptr); size_t T = (size_t)A.N*A.N; std::vector<uint8_t> c(T*3), n(T*3), r(T), m(T), o(T); auto u8 = [](float v) { return (uint8_t)clampf(v*255+.5f,0,255); };
    for (size_t i = 0; i < T; ++i) { c[i*3]=u8(A.c[i].x); c[i*3+1]=u8(A.c[i].y); c[i*3+2]=u8(A.c[i].z); n[i*3]=u8(A.nx[i]*.5f+.5f); n[i*3+1]=u8(A.ny[i]*.5f+.5f); n[i*3+2]=u8(std::sqrt(saturate(1-A.nx[i]*A.nx[i]-A.ny[i]*A.ny[i]))*.5f+.5f); r[i]=u8(A.r[i]); m[i]=u8(A.m[i]); o[i]=u8(A.ao[i]); }
    pngOut(dir+"\\soldier_Color.png",A.N,A.N,3,c); pngOut(dir+"\\soldier_NormalDX.png",A.N,A.N,3,n); pngOut(dir+"\\soldier_Roughness.png",A.N,A.N,1,r); pngOut(dir+"\\soldier_Metallic.png",A.N,A.N,1,m); pngOut(dir+"\\soldier_AmbientOcclusion.png",A.N,A.N,1,o);
}

// ------------------------------------------------------------------- pose ---
static Vec3 gunO, gunX, gunY, gunZ;
static void setPose(Pose& p, int kind) {
    const Skeleton& sk = RIG.skel; p.init(sk); p.resetToBind(sk); p.computeWorld(sk);
    bool walk = kind == 0;
    p.localPos[RIG.pelvis] = sk.bones[RIG.pelvis].bindLocalPos + Vec3(0, walk ? -.045f : -.012f, 0);
    p.localRot[RIG.pelvis] = Quat::rotY(walk ? -.10f : -.18f) * Quat::rotX(.04f);
    p.localRot[RIG.spine1] = Quat::rotX(.05f); p.localRot[RIG.spine2] = Quat::rotY(walk ? .06f : .04f) * Quat::rotX(.05f); p.localRot[RIG.chest] = Quat::rotY(walk ? .08f : .10f) * Quat::rotX(.02f);
    p.localRot[RIG.neck] = Quat::rotX(-.06f) * Quat::rotY(walk ? -.12f : -.05f); p.localRot[RIG.head] = Quat::rotY(walk ? -.22f : -.06f) * Quat::rotX(-.02f); p.computeWorld(sk);
    auto leg = [&](int i, Vec3 ankle, float pitch, float yaw, float toe) {
        solveTwoBoneIK(p, sk, RIG.thigh[i], RIG.calf[i], ankle, Vec3(i ? .18f : -.18f,0,1), RIG.thighLen, RIG.calfLen, 1); p.computeWorld(sk);
        p.setWorldRot(sk, RIG.foot[i], Quat::rotY(yaw)*Quat::rotX(pitch)); p.localRot[RIG.toe[i]] = Quat::rotX(toe); p.computeWorld(sk); };
    if (walk) { leg(0, Vec3(-.085f,.104f,.330f), -.20f, -.12f, .0f); leg(1, Vec3(.095f,.195f,-.330f), .72f, .16f, -.50f); }
    else      { leg(0, Vec3(-.150f,.088f,.130f), 0, -.22f, 0); leg(1, Vec3(.150f,.088f,-.130f), 0, .42f, 0); }
    // low ready, muzzle to the left and a little down
    gunZ = normalize(walk ? Vec3(-.42f,-.20f,1.f) : Vec3(-.62f,-.30f,1.f)); Vec3 up = normalize(Vec3(-.10f,1,0)); gunX = normalize(cross(up,gunZ)); gunY = cross(gunZ,gunX);
    gunO = walk ? Vec3(.120f,1.195f,.270f) : Vec3(.135f,1.150f,.255f);
    auto G2 = [&](Vec3 l) { return gunO + gunX*l.x + gunY*l.y + gunZ*l.z; };
    auto arm = [&](int i, Vec3 grip, Vec3 hx, Vec3 hy, Vec3 hz, Vec3 pole) {      // hand axes: x right-of-bind, y up the hand, z thumb side
        float s = i ? 1.f : -1.f; Vec3 off(-s*.036f,-.083f,0); Vec3 wrist = grip - (hx*off.x + hy*off.y + hz*off.z);
        Vec3 sh = p.worldPos[RIG.upperarm[i]]; float L1 = .28f, L2 = .25f; Vec3 d = wrist-sh; float dl = std::min(length(d),(L1+L2)*.995f); Vec3 u = normalize(d); Vec3 v = normalize(pole-u*dot(pole,u));
        float ca = clampf((L1*L1+dl*dl-L2*L2)/(2*L1*dl),-1,1), sa = std::sqrt(1-ca*ca); Vec3 mid = sh+u*(L1*ca)+v*(L1*sa), end = sh+u*dl;
        p.setWorldRot(sk, RIG.upperarm[i], boneLook(normalize(mid-sh), v*-1.f)); p.computeWorld(sk);
        Vec3 fd = normalize(end-mid); Vec3 f1 = normalize(v*-1.f - fd*dot(v*-1.f,fd)), f2 = normalize(hz-fd*dot(hz,fd)); p.setWorldRot(sk, RIG.lowerarm[i], boneLook(fd, normalize(f1*.55f+f2*.45f))); p.computeWorld(sk);
        p.setWorldRot(sk, RIG.hand[i], quatFromBasis(hx,hy,hz)); p.computeWorld(sk);
    };
    { // right hand on the pistol grip; the grip leans back
        Vec3 ax = normalize(gunY*1.f + gunZ*.28f), fx = gunX; Vec3 hy = normalize(cross(ax,fx)); fx = cross(hy,ax); arm(1, G2(Vec3(0,-.048f,-.030f)), fx, hy, ax, Vec3(.75f,-.75f,-.45f)); }
    { // left hand under the handguard
        Vec3 hz = gunZ, hx = normalize(gunY*.85f + gunX*.5f); Vec3 hy = cross(hz,hx); arm(0, G2(Vec3(0,.036f,.225f)), hx, hy, hz, Vec3(-.65f,-.85f,-.1f)); }
}

// ----------------------------------------------------------------- export ---
// One file the engine maps straight onto its own vertex types. Level 0 is the
// full mesh, 1 the mid one, 2 what the shadow maps see. Every piece of every
// level keeps the rectangle level 0 was packed into.
struct Rect { int px, py, pw, ph; bool rot; float rough, metal; };
static std::vector<Rect> RECTS;
static void rememberRects() {
    RECTS.clear();
    for (Piece& P : PCS) {
        Rect r; r.px = P.px; r.py = P.py; r.pw = P.pw; r.ph = P.ph; r.rot = P.rot; r.rough = 0; r.metal = 0;
        Atlas& A = AT[P.atlas]; int n = 0;
        for (int y = P.py; y < P.py+P.ph; y += 3) for (int x = P.px; x < P.px+P.pw; x += 3) { size_t o = (size_t)y*A.N+x; r.rough += A.r[o]; r.metal += A.m[o]; ++n; }
        if (n) { r.rough /= n; r.metal /= n; }
        RECTS.push_back(r);
    }
}
static int8_t s8(float x) { return (int8_t)clampf(x*127+(x<0?-.5f:.5f),-127,127); }
static void buildAll() { PCS.clear(); G = Ctx(); uniform(); boots(); gloves(); carrier(); belt(); scarf(); head(); rifle(); }
template <class T> static void wr(FILE* f, const std::vector<T>& v) { fwrite(v.data(), sizeof(T), v.size(), f); }
static void collect(int atlas, std::vector<SkinVertex>& V, std::vector<uint32_t>& I, float minArea) {
    float N = (float)AT[atlas].N; size_t skipped = 0; (void)skipped;
    for (size_t k = 0; k < PCS.size(); ++k) {
        Piece& P = PCS[k]; if (P.atlas != atlas) continue;
        if (minArea > 0 && P.W*P.H < minArea) continue;
        const Rect& r = RECTS[k]; uint32_t base = (uint32_t)V.size();
        for (Vtx& q : P.v) {
            SkinVertex s; s.pos = q.p; s.nrm = normalizeSafe(q.n,Vec3(0,1,0)); s.col = Vec3(1,1,1);
            float sum = 0; int w[4], tot = 0; for (int i = 0; i < 4; ++i) sum += q.w.w[i];
            for (int i = 0; i < 4; ++i) { w[i] = (int)(q.w.w[i]/std::max(1e-6f,sum)*255+.5f); tot += w[i]; }
            int big = 0; for (int i = 1; i < 4; ++i) if (w[i] > w[big]) big = i; w[big] += 255-tot;
            for (int i = 0; i < 4; ++i) { s.bone[i] = (uint8_t)(w[i] ? q.w.b[i] : 0); s.weight[i] = (uint8_t)w[i]; }
            s.mat[0] = (uint8_t)clampf(r.rough*255+.5f,0,255); s.mat[1] = (uint8_t)clampf(r.metal*255+.5f,0,255); s.mat[2] = 255; s.mat[3] = 100;
            s.uv[0] = (r.px+P.ax(q)/P.AW()*r.pw)/N; s.uv[1] = (r.py+P.ay(q)/P.AH()*r.ph)/N;
            Vec3 t = normalizeSafe(q.t,Vec3(1,0,0)); s.tan[0] = s8(t.x); s.tan[1] = s8(t.y); s.tan[2] = s8(t.z); s.tan[3] = q.tw < 0 ? -127 : 127;
            V.push_back(s);
        }
        for (uint32_t i : P.ix) I.push_back(base+i);
    }
}
static void exportMesh(const char* path, FILE* lg) {
    rememberRects(); size_t pieces = PCS.size();
    FILE* f = fopen(path,"wb"); if (!f) { fprintf(lg,"cannot write %s\n",path); return; }
    uint32_t head[4] = { 0x4B534D50u /* PMSK */, 1u, (uint32_t)sizeof(SkinVertex), 3u }; fwrite(head,4,4,f);
    for (int l = 0; l < 3; ++l) {
        LOD = l; if (l) buildAll();
        if (PCS.size() != pieces) fprintf(lg,"LOD %d piece mismatch: %zu vs %zu\n",l,PCS.size(),pieces);
        for (int a = 0; a < 2; ++a) {
            std::vector<SkinVertex> V; std::vector<uint32_t> I; collect(a,V,I,l == 2 ? 4.0e-4f : l == 1 ? 6.0e-5f : 0.f);
            uint32_t n[2] = { (uint32_t)V.size(), (uint32_t)I.size() }; fwrite(n,4,2,f); wr(f,V); wr(f,I);
            fprintf(lg,"lod %d %s: %u verts %u tris\n",l,a?"rifle":"body",n[0],n[1]/3);
        }
    }
    fclose(f); LOD = 0;
}

// ------------------------------------------------------------------ view ---
static void packTan(SimpleVertex& v, const Vec3& t, float w) { auto b = [](float x) { return (int8_t)clampf(x*127+(x<0?-.5f:.5f),-127,127); }; v.tan[0]=b(t.x); v.tan[1]=b(t.y); v.tan[2]=b(t.z); v.tan[3]=w<0?-127:127; }
static void posed(int atlas, const std::vector<Mat4>& B, SimpleMeshData& md) {
    md.verts.clear(); md.idx.clear(); float N = (float)AT[atlas].N;
    for (Piece& P : PCS) { if (P.atlas != atlas) continue; uint32_t base = (uint32_t)md.verts.size();
        for (Vtx& q : P.v) { SimpleVertex s; Vec3 p = q.p, n = q.n, t = q.t;
            if (atlas == 0) { p = n = t = Vec3(0,0,0); for (int k = 0; k < 4; ++k) { if (q.w.w[k] <= 0) continue; const Mat4& m = B[q.w.b[k]]; p = p+transformPoint(m,q.p)*q.w.w[k]; Vec3 o = transformPoint(m,Vec3(0,0,0)); n = n+(transformPoint(m,q.n)-o)*q.w.w[k]; t = t+(transformPoint(m,q.t)-o)*q.w.w[k]; } }
            else { p = gunO+gunX*q.p.x+gunY*q.p.y+gunZ*q.p.z; n = gunX*q.n.x+gunY*q.n.y+gunZ*q.n.z; t = gunX*q.t.x+gunY*q.t.y+gunZ*q.t.z; }
            s.pos = p; s.nrm = normalizeSafe(n,Vec3(0,1,0)); s.col = Vec3(1,1,1); s.uv[0] = (P.px+P.ax(q)/P.AW()*P.pw)/N; s.uv[1] = (P.py+P.ay(q)/P.AH()*P.ph)/N; packTan(s,normalizeSafe(t,Vec3(1,0,0)),q.tw); md.verts.push_back(s); }
        for (uint32_t i : P.ix) md.idx.push_back(base+i); }
}
struct Shot { const char* name; int pose; float yaw, pitch, dist, fy, fov; float fx = 0, fz = 0; };

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR cmd, int) {
    char args[1024]; WideCharToMultiByte(CP_UTF8,0,cmd,-1,args,1024,nullptr,nullptr); std::string a = args; int N0 = 2048, N1 = 1024; bool quick = a.find("-hi") == std::string::npos; if (!quick) { N0 = 4096; N1 = 2048; }
    bool wrTex = true; int only = -1; { size_t p = a.find("-only "); if (p != std::string::npos) only = atoi(a.c_str()+p+6); }
    FILE* lg = fopen("gen.log","w"); double t0 = now(); RIG.build(); makeLofts();
    buildAll();
    size_t tri[2] = {0,0}, vc = 0; int bad = 0; for (Piece& P : PCS) { tri[P.atlas] += P.ix.size()/3; vc += P.v.size(); for (Vtx& v : P.v) if (!(v.p.x == v.p.x) || !(v.n.x == v.n.x)) { ++bad; v.p = Vec3(0,0,0); v.n = Vec3(0,1,0); v.t = Vec3(1,0,0); } }
    fprintf(lg,"pieces %zu tris soldier %zu rifle %zu verts %zu nan %d  %.2fs\n",PCS.size(),tri[0],tri[1],vc,bad,now()-t0); fflush(lg);
    bakeAO(); fprintf(lg,"ao %.2fs\n",now()-t0); fflush(lg);
    bake(0,N0); bake(1,N1); fprintf(lg,"bake %.2fs  ppm %.0f / %.0f  fill %.2f / %.2f\n",now()-t0,AT[0].ppm,AT[1].ppm,AT[0].fill,AT[1].fill); fflush(lg);
    if (a.find("-nowrite") != std::string::npos) wrTex = false; if (wrTex) { writeAtlas(0,"tex_soldier"); writeAtlas(1,"tex_rifle"); } fprintf(lg,"written %.2fs\n",now()-t0); fflush(lg);
    if (a.find("-export") != std::string::npos) { exportMesh("soldier.mesh",lg); fprintf(lg,"exported %.2fs\n",now()-t0); fclose(lg); return 0; }

    Window win; int WW = 1000, WH = 1250; if (!win.create(L"soldier preview",WW,WH)) return 1; Renderer gfx; if (!gfx.init(win.hwnd(),win.width(),win.height())) { fprintf(lg,"init: %s\n",gfx.lastError().c_str()); fclose(lg); return 1; }
    fprintf(lg,"window %dx%d\n",win.width(),win.height()); fflush(lg);
    SurfaceTexture st[2]; for (int k = 0; k < 2; ++k) { SurfaceMaps m; std::string e; if (!findSurfaceMaps(k ? "tex_rifle" : "tex_soldier",m,e) || (m.tilesPerMetre = -1, !st[k].load(gfx.device(),gfx.context(),m,e))) { fprintf(lg,"surface: %s\n",e.c_str()); fclose(lg); return 1; } }
    SimpleMeshData gm; { const int n = 8; for (int z = 0; z <= n; ++z) for (int x = 0; x <= n; ++x) { SimpleVertex v; v.pos = Vec3(lerpf(-12.5f,12.5f,x/(float)n),0,lerpf(-12.5f,12.5f,z/(float)n)); v.nrm = Vec3(0,1,0); v.col = Vec3(.30f,.315f,.345f); v.uv[0]=v.pos.x; v.uv[1]=v.pos.z; v.tan[0]=127; v.tan[1]=v.tan[2]=0; v.tan[3]=127; gm.verts.push_back(v); }
        for (int z = 0; z < n; ++z) for (int x = 0; x < n; ++x) { uint32_t A = z*(n+1)+x,B = A+1,C = A+n+2,D = A+n+1; for (uint32_t k : {A,D,C,A,C,B}) gm.idx.push_back(k); } }
    GpuMesh ground = gfx.createSimpleMesh(gm.verts,gm.idx); SimpleMeshData cy; { const int n = 96, m = 24; for (int j = 0; j <= m; ++j) for (int i = 0; i <= n; ++i) { float a = 2*kPi*i/n, t = j/(float)m; float r0 = 11.f, R = 3.2f; float an = std::min(1.f,t*1.8f)*kPi*.5f; float y = -.02f + (t < .5556f ? R-R*std::cos(an) : R+(t-.5556f)*30.f), rr = r0 + R*std::sin(an); SimpleVertex v; v.pos = Vec3(std::sin(a)*rr,y+.002f,std::cos(a)*rr); v.nrm = Vec3(-std::sin(a)*std::sin(an),std::cos(an),-std::cos(a)*std::sin(an)); v.col = Vec3(.30f,.315f,.345f); v.tan[0]=127; v.tan[1]=v.tan[2]=0; v.tan[3]=127; cy.verts.push_back(v); } for (int j = 0; j < m; ++j) for (int i = 0; i < n; ++i) { uint32_t A = j*(n+1)+i,B = A+1,C = A+n+1,D = C+1; uint32_t tt[2][3] = {{A,B,D},{A,D,C}}; for (auto& q : tt) { Vec3 g = cross(cy.verts[q[1]].pos-cy.verts[q[0]].pos,cy.verts[q[2]].pos-cy.verts[q[0]].pos); bool f = dot(g,cy.verts[q[0]].nrm) < 0; cy.idx.push_back(q[0]); cy.idx.push_back(f?q[2]:q[1]); cy.idx.push_back(f?q[1]:q[2]); } } } GpuMesh cyc = gfx.createSimpleMesh(cy.verts,cy.idx); GpuMesh body[2], gun[2];
    for (int k = 0; k < 2; ++k) { Pose p; setPose(p,k); std::vector<Mat4> B; p.skinningMatrices(RIG.skel,B); SimpleMeshData md; posed(0,B,md); body[k] = gfx.createSimpleMesh(md.verts,md.idx); posed(1,B,md); gun[k] = gfx.createSimpleMesh(md.verts,md.idx); }
    gfx.post().motionBlur = false; gfx.post().dof = false; gfx.post().grain = 0; gfx.post().autoExposure = true; gfx.post().exposureComp = .35f; gfx.post().contrast = 1.0f; gfx.post().saturation = 1.0f; gfx.ao().radius = .25f; gfx.ao().intensity = 1.4f; gfx.ao().contactLen = .08f;
    std::vector<Shot> shots = { {"s0_front.bmp",0,-.62f,.05f,5.25f,.915f,22}, {"s1_side.bmp",0,.75f,.05f,5.25f,.915f,22,.06f,.10f}, {"s2_back.bmp",0,2.60f,.06f,5.25f,.915f,22}, {"s3_torso.bmp",0,-.45f,.06f,2.7f,1.33f,20}, {"s4_head.bmp",0,-.55f,.02f,1.35f,1.625f,20}, {"s5_rifle.bmp",0,.55f,.10f,2.0f,1.22f,20,-.05f,.30f}, {"s6_boots.bmp",0,-.75f,.12f,2.4f,.28f,20}, {"s7_stand.bmp",1,-.50f,.05f,5.25f,.915f,22}, {"s8_back2.bmp",1,2.75f,.05f,2.9f,1.30f,20}, {"s9_legs.bmp",0,.65f,.05f,2.5f,.74f,20} };
    const float step = 1/60.f; float t = 0; Vec3 ld = normalize(Vec3(-.50f,.80f,.62f));
    for (size_t si = 0; si < shots.size(); ++si) {
        if (only >= 0 && (int)si != only) continue; const Shot& s = shots[si];
        for (int f = 0; f < (si == 0 || only >= 0 ? 110 : 70); ++f) {
            if (!win.pumpMessages()) return 0; win.beginFrame(); t += step;
            Vec3 foc(s.fx,s.fy,s.fz); { float ka = s.yaw+(s.yaw > 0 ? .65f : -.55f)*.9f; if (std::fabs(s.yaw) > 1.8f) ka = s.yaw-.6f; ld = normalize(Vec3(std::sin(ka)*.80f,.78f,std::cos(ka)*.80f)); } Vec3 dir(std::sin(s.yaw)*std::cos(s.pitch),std::sin(s.pitch),std::cos(s.yaw)*std::cos(s.pitch)); Vec3 eye = foc+dir*s.dist; float asp = (float)win.width()/win.height();
            Mat4 V = matLookAtLH(eye,foc,Vec3(0,1,0)), PJ = matPerspectiveLH(s.fov*DEG2RAD,asp,.1f,300); Vec3 fw = normalize(foc-eye), rg = normalize(cross(Vec3(0,1,0),fw)), upv = cross(fw,rg);
            CascadeView cv; cv.camPos = eye; cv.camFwd = fw; cv.camRight = rg; cv.camUp = upv; cv.tanHalfFovY = std::tan(s.fov*.5f*DEG2RAD); cv.aspect = asp; cv.nearZ = .3f; cv.farZ = 14; cv.lightDir = ld; gfx.fitShadowCascades(cv);
            FrameConstants fc; fc.viewProj = V*PJ; fc.camPos[0]=eye.x; fc.camPos[1]=eye.y; fc.camPos[2]=eye.z; fc.camPos[3]=0; fc.lightDir[0]=ld.x; fc.lightDir[1]=ld.y; fc.lightDir[2]=ld.z; fc.lightDir[3]=1.0f; fc.lightColor[0]=1.55f; fc.lightColor[1]=1.47f; fc.lightColor[2]=1.34f; fc.lightColor[3]=.85f; fc.fog[0]=200; fc.fog[1]=900; fc.sky[0]=.46f; fc.sky[1]=.50f; fc.sky[2]=.56f;
            fc.camRight[0]=rg.x; fc.camRight[1]=rg.y; fc.camRight[2]=rg.z; fc.camRight[3]=cv.tanHalfFovY*asp; fc.camUp[0]=upv.x; fc.camUp[1]=upv.y; fc.camUp[2]=upv.z; fc.camUp[3]=cv.tanHalfFovY; fc.camFwd[0]=fw.x; fc.camFwd[1]=fw.y; fc.camFwd[2]=fw.z; gfx.setFrameConstants(fc);
            gfx.clearLights();
            { PunctualLight L; L.position = Vec3(1.9f,2.4f,-1.9f); L.range = 9; L.color = Vec3(1,.93f,.82f); L.intensity = 16; gfx.addLight(L); L.position = Vec3(-2.6f,1.7f,-1.2f); L.color = Vec3(.72f,.84f,1); L.intensity = 10; gfx.addLight(L); }
            auto chars = [&](bool sh) { Material m; m.roughness = .8f; gfx.setMaterial(m); gfx.setSurface(&st[0]); gfx.drawStatic(body[s.pose],Mat4::identity(),Vec3(1,1,1),sh); gfx.setSurface(&st[1]); gfx.drawStatic(gun[s.pose],Mat4::identity(),Vec3(1,1,1),sh); gfx.setSurface(nullptr); };
            auto floorD = [&](bool sh) { Material m; m.roughness = .7f; m.detailStrength = 0; gfx.setMaterial(m); gfx.drawStatic(ground,Mat4::identity(),Vec3(.55f,.55f,.55f),sh); if (!sh) gfx.drawStatic(cyc,Mat4::identity(),Vec3(.55f,.55f,.55f),sh); };
            for (int c = 0; c < kShadowCascades; ++c) { gfx.beginShadowPass(c); chars(true); } gfx.prepareSpotShadows(eye);
            gfx.beginDepthPrepass(); floorD(true); chars(true); gfx.endDepthPrepass(); gfx.beginScenePass(); gfx.drawSky(); floorD(false); chars(false); gfx.present(false,step);
        }
        std::wstring nm; for (const char* c = s.name; *c; ++c) nm += (wchar_t)*c; gfx.saveScreenshot(nm.c_str());
    }
    fprintf(lg,"done %.2fs\n",now()-t0); fclose(lg); win.destroy(); return 0;
}
