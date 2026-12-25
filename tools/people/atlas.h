// atlas.h - ambient occlusion, packing, baking, block compression, files
#pragma once
#include "facepaint.h"
#include <chrono>
static double nowS() { using namespace std::chrono; return duration<double>(steady_clock::now().time_since_epoch()).count(); }

// ------------------------------------------------------------------- bvh ---
struct Tri { Vec3 a, e1, e2; int group; };
struct Node { Vec3 lo, hi; int l, r, s, n; };
struct Bvh {
    std::vector<Tri> T; std::vector<int> I; std::vector<Node> N;
    int build(int s, int n) {
        int id = (int)N.size(); N.push_back(Node()); Vec3 lo(1e9f,1e9f,1e9f), hi(-1e9f,-1e9f,-1e9f), cl = lo, ch = hi;
        for (int i = s; i < s+n; ++i) { const Tri& t = T[I[i]]; Vec3 b = t.a+t.e1, c = t.a+t.e2; lo = minV(lo,minV(t.a,minV(b,c))); hi = maxV(hi,maxV(t.a,maxV(b,c))); Vec3 m = (t.a+b+c)*(1/3.f); cl = minV(cl,m); ch = maxV(ch,m); }
        N[id].lo = lo; N[id].hi = hi; N[id].s = s; N[id].n = n; N[id].l = N[id].r = -1; if (n <= 6) return id;
        Vec3 d = ch-cl; int ax = d.x > d.y ? (d.x > d.z ? 0 : 2) : (d.y > d.z ? 1 : 2);
        auto key = [&](int i) { const Tri& t = T[i]; Vec3 m = t.a*3.f+t.e1+t.e2; return ax == 0 ? m.x : ax == 1 ? m.y : m.z; };
        int h = n/2; std::nth_element(I.begin()+s,I.begin()+s+h,I.begin()+s+n,[&](int a, int b) { return key(a) < key(b); });
        int l = build(s,h); int r = build(s+h,n-h); N[id].l = l; N[id].r = r; N[id].n = 0; return id;
    }
    void make() { I.resize(T.size()); for (size_t i = 0; i < I.size(); ++i) I[i] = (int)i; if (!T.empty()) build(0,(int)T.size()); }
    float trace(const Vec3& o, const Vec3& d, float tmax, int mask) const {
        if (N.empty()) return tmax;
        Vec3 inv(1/(std::fabs(d.x)<1e-9f?1e-9f:d.x),1/(std::fabs(d.y)<1e-9f?1e-9f:d.y),1/(std::fabs(d.z)<1e-9f?1e-9f:d.z)); int st[64], sp = 0; st[sp++] = 0; float best = tmax;
        while (sp) { const Node& n = N[st[--sp]];
            float t1=(n.lo.x-o.x)*inv.x,t2=(n.hi.x-o.x)*inv.x,a=std::min(t1,t2),b=std::max(t1,t2); t1=(n.lo.y-o.y)*inv.y;t2=(n.hi.y-o.y)*inv.y;a=std::max(a,std::min(t1,t2));b=std::min(b,std::max(t1,t2)); t1=(n.lo.z-o.z)*inv.z;t2=(n.hi.z-o.z)*inv.z;a=std::max(a,std::min(t1,t2));b=std::min(b,std::max(t1,t2));
            if (b < std::max(a,0.f) || a > best) continue;
            if (n.l >= 0) { st[sp++] = n.l; st[sp++] = n.r; continue; }
            for (int i = n.s; i < n.s+n.n; ++i) { const Tri& t = T[I[i]]; if (!(t.group & mask)) continue; Vec3 p = cross(d,t.e2); float det = dot(t.e1,p); if (std::fabs(det) < 1e-14f) continue; float iv = 1/det; Vec3 q = o-t.a; float u = dot(q,p)*iv; if (u < 0 || u > 1) continue; Vec3 r = cross(q,t.e1); float v = dot(d,r)*iv; if (v < 0 || u+v > 1) continue; float x = dot(t.e2,r)*iv; if (x > 1e-4f && x < best) best = x; } }
        return best;
    }
};
inline float aoAt(const Bvh& B, const Vec3& p, const Vec3& n0, float R, int mask, int Nr = 64) {
    Vec3 n = n0, t = normalize(std::fabs(n.y)<.9f?cross(n,Vec3(0,1,0)):cross(n,Vec3(1,0,0))), b = cross(n,t); Vec3 o = p+n*.0012f; float s = 0;
    for (int i = 0; i < Nr; ++i) { float u1 = (i+.5f)/Nr, u2 = fr(i*.61803399f); float r = std::sqrt(u1), a = 2*kPi*u2; Vec3 d = t*(r*std::cos(a))+b*(r*std::sin(a))+n*std::sqrt(1-u1); float h = B.trace(o,d,R,mask); s += h >= R ? 1.f : std::pow(h/R,.6f); }
    return std::pow(s/Nr,1.15f);
}

// ------------------------------------------------------------------ parts ---
struct HeadSet { std::vector<HMesh> shape[3]; std::vector<PersonFaceRig> rig; };
struct Part {
    PersonPartHeader h; std::function<void()> build; std::vector<Piece> lod[3]; std::vector<uint8_t> rot0; HeadSet head;
};
static std::vector<Part> PARTS;
inline void buildPart(Part& P, int lod) {
    LOD = lod; PCS.clear(); G = Ctx(); ROT0 = P.rot0; P.build(); P.lod[lod] = std::move(PCS); PCS.clear(); if (lod == 0) P.rot0 = ROT0; LOD = 0;
}
inline void bakePartAO(Part& P) {
    Bvh B; for (Piece& p : P.lod[0]) if (!p.card) for (size_t i = 0; i+2 < p.ix.size(); i += 3) { Tri t; t.a = p.v[p.ix[i]].p; t.e1 = p.v[p.ix[i+1]].p-t.a; t.e2 = p.v[p.ix[i+2]].p-t.a; t.group = p.group; B.T.push_back(t); }
    B.make();
    for (int l = 0; l < 3; ++l) par((int)P.lod[l].size(), [&](int k) { Piece& p = P.lod[l][k]; if (p.card) return; for (Vtx& v : p.v) v.ao = aoAt(B,v.p,v.n,p.aoDist,p.group,48); });
}

// ------------------------------------------------------------------ atlas ---
static const int kSlices = 8;
struct Atlas { int N = 0; std::vector<Vec3> c; std::vector<float> k, r, ao, nx, ny; std::vector<uint8_t> ok; float ppm = 0, fill = 0; };
static Atlas AT[kSlices];
inline void initAtlas(Atlas& A, int N) { A.N = N; size_t T = (size_t)N*N; A.c.assign(T,Vec3(1,1,1)); A.k.assign(T,0); A.r.assign(T,.8f); A.ao.assign(T,1); A.nx.assign(T,0); A.ny.assign(T,0); A.ok.assign(T,0); }
struct PRef { int part, idx; };
inline bool packTry(const std::vector<PRef>& id, int N, int y0, float ppm, bool commit) {
    const int pad = 4; std::vector<int> sky(N,y0);
    for (const PRef& q : id) {
        Piece& P = PARTS[q.part].lod[0][q.idx]; int w = std::max(3,(int)std::ceil(P.AW()*ppm*P.dens)), h = std::max(3,(int)std::ceil(P.AH()*ppm*P.dens));
        int W = w+2*pad, Hh = h+2*pad; if (W > N) return false; int bx = -1, by = 1<<30;
        for (int x = 0; x+W <= N; x += 4) { int y = 0; for (int k = 0; k < W; k += 2) y = std::max(y,sky[x+k]); y = std::max(y,sky[x+W-1]); if (y < by) { by = y; bx = x; } }
        if (by+Hh > N) return false; for (int k = 0; k < W; ++k) sky[bx+k] = by+Hh; if (commit) { P.px = bx+pad; P.py = by+pad; P.pw = w; P.ph = h; }
    }
    return true;
}
inline float packSlice(int slice, int N, int y0 = 0, float maxPpm = 3000) {
    std::vector<PRef> id; for (size_t p = 0; p < PARTS.size(); ++p) for (size_t i = 0; i < PARTS[p].lod[0].size(); ++i) { Piece& q = PARTS[p].lod[0][i]; if (q.slice == slice && q.share < 0) id.push_back({(int)p,(int)i}); }
    if (id.empty()) return 0;
    auto hOf = [&](const PRef& a) { Piece& P = PARTS[a.part].lod[0][a.idx]; return P.AH()*P.dens; };
    std::sort(id.begin(),id.end(),[&](const PRef& a, const PRef& b) { return hOf(a) > hOf(b); });
    float lo = 20, hi = maxPpm; for (int i = 0; i < 13; ++i) { float m = std::sqrt(lo*hi); if (packTry(id,N,y0,m,false)) lo = m; else hi = m; } packTry(id,N,y0,lo,true);
    double area = 0; for (PRef& q : id) { Piece& P = PARTS[q.part].lod[0][q.idx]; area += (double)P.pw*P.ph; } AT[slice].fill = (float)(area/((double)N*N)); AT[slice].ppm = lo; return lo;
}
inline void shareRects() {
    for (Part& P : PARTS) { for (Piece& q : P.lod[0]) if (q.share >= 0) { Piece& s = P.lod[0][q.share]; q.px = s.px; q.py = s.py; q.pw = s.pw; q.ph = s.ph; q.rot = s.rot; }
        for (int l = 1; l < 3; ++l) { if (P.lod[l].size() != P.lod[0].size()) { printf("LOD %d of %s: %zu pieces, not %zu\n",l,P.h.name,P.lod[l].size(),P.lod[0].size()); exit(1); }
            for (size_t i = 0; i < P.lod[l].size(); ++i) { Piece &q = P.lod[l][i], &s = P.lod[0][i]; q.px = s.px; q.py = s.py; q.pw = s.pw; q.ph = s.ph; q.rot = s.rot; q.W = q.W; } } }
}
inline void bakePiece(Atlas& A, Piece& P) {
    int N = A.N, w = P.pw, h = P.ph; std::vector<float> H((size_t)w*h,0), SX((size_t)w*h,1), SY((size_t)w*h,1); std::vector<uint8_t> ok((size_t)w*h,0); float kx = w/P.AW(), ky = h/P.AH();
    for (size_t t = 0; t+2 < P.ix.size(); t += 3) {
        const Vtx &A0 = P.v[P.ix[t]], &A1 = P.v[P.ix[t+1]], &A2 = P.v[P.ix[t+2]]; float x0 = P.ax(A0)*kx, y0 = P.ay(A0)*ky, x1 = P.ax(A1)*kx, y1 = P.ay(A1)*ky, x2 = P.ax(A2)*kx, y2 = P.ay(A2)*ky;
        float det = (x1-x0)*(y2-y0)-(x2-x0)*(y1-y0); if (std::fabs(det) < 1e-9f) continue;
        int ix0 = std::max(0,(int)std::floor(std::min(x0,std::min(x1,x2))-1)), ix1 = std::min(w-1,(int)std::ceil(std::max(x0,std::max(x1,x2))+1)), iy0 = std::max(0,(int)std::floor(std::min(y0,std::min(y1,y2))-1)), iy1 = std::min(h-1,(int)std::ceil(std::max(y0,std::max(y1,y2))+1));
        for (int y = iy0; y <= iy1; ++y) for (int x = ix0; x <= ix1; ++x) {
            size_t o = (size_t)y*w+x; if (ok[o] == 2) continue; float X = x+.5f, Y = y+.5f; float b1 = ((X-x0)*(y2-y0)-(x2-x0)*(Y-y0))/det, b2 = ((x1-x0)*(Y-y0)-(X-x0)*(y1-y0))/det, b0 = 1-b1-b2;
            float mn = std::min(b0,std::min(b1,b2)); bool inside = mn >= -1e-4f; if (!inside && (ok[o] || mn < -.6f)) continue;
            auto L = [&](float a, float b, float c) { return a*b0+b*b1+c*b2; };
            S s; s.P = A0.p*b0+A1.p*b1+A2.p*b2; s.N = normalizeSafe(A0.n*b0+A1.n*b1+A2.n*b2,A0.n); s.a = L(A0.a,A1.a,A2.a); s.b = L(A0.b,A1.b,A2.b); s.u = L(A0.u,A1.u,A2.u); s.v = L(A0.v,A1.v,A2.v); s.W = P.W; s.H = P.H; s.edge = saturate(L(A0.edge,A1.edge,A2.edge)); float di = L(A0.d,A1.d,A2.d); s.ao = saturate(L(A0.ao,A1.ao,A2.ao)); s.d = di;
            float extra = 0; if (P.disp) { float dt = P.disp(fr(s.u),saturate(s.v)); extra = dt-di; s.d = dt; }
            M m; if (P.paint) P.paint(s,m); m.h += extra; ok[o] = inside ? 2 : 1; H[o] = m.h; SX[o] = L(A0.sx,A1.sx,A2.sx); SY[o] = L(A0.sy,A1.sy,A2.sy);
            size_t q = (size_t)(P.py+y)*N+(P.px+x); float ao = saturate(s.ao*m.ao); Vec3 c = m.c*lerpf(.86f,1.f,ao); A.c[q] = c; A.k[q] = saturate(m.mask); A.r[q] = clampf(m.r,.05f,1); A.ao[q] = ao; A.ok[q] = 1;
        } }
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) { size_t o = (size_t)y*w+x; if (!ok[o]) continue;
        auto g = [&](int X, int Y, float& v) { if (X < 0 || Y < 0 || X >= w || Y >= h) return false; size_t p = (size_t)Y*w+X; if (!ok[p]) return false; v = H[p]; return true; };
        float c = H[o], l = c, r = c, d = c, u = c; int nx = (g(x-1,y,l)?1:0)+(g(x+1,y,r)?1:0), ny = (g(x,y-1,d)?1:0)+(g(x,y+1,u)?1:0);
        float gx = nx ? (r-l)/(nx*SX[o]/kx) : 0, gy = ny ? (u-d)/(ny*SY[o]/ky) : 0; float cl = 1.5f; gx = clampf(gx,-cl,cl); gy = clampf(gy,-cl,cl); float il = 1/std::sqrt(1+gx*gx+gy*gy); size_t q = (size_t)(P.py+y)*N+(P.px+x); A.nx[q] = -gx*il; A.ny[q] = -gy*il; }
}
inline void bakeSlice(int slice, int N) {
    Atlas& A = AT[slice]; std::vector<PRef> id; for (size_t p = 0; p < PARTS.size(); ++p) for (size_t i = 0; i < PARTS[p].lod[0].size(); ++i) { Piece& q = PARTS[p].lod[0][i]; if (q.slice == slice && q.share < 0) id.push_back({(int)p,(int)i}); }
    (void)N; auto ar = [&](const PRef& a) { Piece& P = PARTS[a.part].lod[0][a.idx]; return P.pw*P.ph; }; std::sort(id.begin(),id.end(),[&](const PRef& a, const PRef& b) { return ar(a) > ar(b); });
    par((int)id.size(),[&](int k) { bakePiece(A,PARTS[id[k].part].lod[0][id[k].idx]); });
}
inline void dilate(Atlas& A, int its) {
    int N = A.N; for (int it = 0; it < its; ++it) { std::vector<uint8_t> ok2 = A.ok; par(N,[&](int y) { for (int x = 0; x < N; ++x) { size_t o = (size_t)y*N+x; if (A.ok[o]) continue; for (int k = 0; k < 8; ++k) { static const int dx[] = {1,-1,0,0,1,1,-1,-1}, dy[] = {0,0,1,-1,1,-1,1,-1}; int X = x+dx[k], Y = y+dy[k]; if (X<0||Y<0||X>=N||Y>=N) continue; size_t p = (size_t)Y*N+X; if (!A.ok[p]) continue; A.c[o]=A.c[p]; A.k[o]=A.k[p]; A.r[o]=A.r[p]; A.ao[o]=A.ao[p]; A.nx[o]=A.nx[p]; A.ny[o]=A.ny[p]; ok2[o] = 1; break; } } }); A.ok = ok2; }
}

// ------------------------------------------------------- the face quadrant ---
// map 0..3 -> quadrant (map&1, map>>1) of slice 0, M = N/2 texels on a side
inline void bakeFace(int map, int N, const FaceP& ref, bool old, float freckles, float makeup) {
    Atlas& A = AT[0]; int Mq = N/2, ox = (map&1)*Mq, oy = (map>>1)*Mq; Skull sk; sk.init(ref); sk.R = sk.rows(); HMesh H; buildHead(sk,0,H);
    int hT = (int)(Mq*kFaceTop); std::vector<Vec3> MN((size_t)Mq*Mq), MT((size_t)Mq*Mq); std::vector<float> MW((size_t)Mq*Mq,1), MAO((size_t)Mq*Mq,1); std::vector<uint8_t> cov((size_t)Mq*Mq,0);
    Bvh B; for (size_t i = 0; i+2 < H.opaque; i += 3) { if (H.v[H.ix[i]].cls == pcEye) continue; Tri t; t.a = H.v[H.ix[i]].p; t.e1 = H.v[H.ix[i+1]].p-t.a; t.e2 = H.v[H.ix[i+2]].p-t.a; t.group = 1; B.T.push_back(t); } B.make();
    std::vector<float> vao(H.v.size(),1); par((int)H.v.size(),[&](int i) { vao[i] = aoAt(B,H.v[i].p,H.v[i].n,.07f,1,64)*H.v[i].ao; });
    std::vector<Vec3> EP((size_t)Mq*Mq);
    for (size_t i = 0; i+2 < H.opaque; i += 3) {
        const HV &a = H.v[H.ix[i]], &b = H.v[H.ix[i+1]], &c = H.v[H.ix[i+2]]; if (a.cls == pcEye) continue; float x0=a.u*Mq,y0=a.v*Mq,x1=b.u*Mq,y1=b.v*Mq,x2=c.u*Mq,y2=c.v*Mq, det=(x1-x0)*(y2-y0)-(x2-x0)*(y1-y0); if (std::fabs(det)<1e-9f) continue;
        for (int y = std::max(0,(int)std::min(y0,std::min(y1,y2))-1); y <= std::min(Mq-1,(int)std::max(y0,std::max(y1,y2))+1); ++y) for (int x = std::max(0,(int)std::min(x0,std::min(x1,x2))-1); x <= std::min(Mq-1,(int)std::max(x0,std::max(x1,x2))+1); ++x) {
            float X=x+.5f,Y=y+.5f,b1=((X-x0)*(y2-y0)-(x2-x0)*(Y-y0))/det,b2=((x1-x0)*(Y-y0)-(X-x0)*(y1-y0))/det,b0=1-b1-b2; size_t o=(size_t)y*Mq+x; float mn = std::min(b0,std::min(b1,b2)); if (mn < -.01f && (cov[o] || mn < -.8f)) continue;
            MN[o]=normalizeSafe(a.n*b0+b.n*b1+c.n*b2,a.n); MT[o]=a.t*b0+b.t*b1+c.t*b2; MW[o]=a.tw; MAO[o]=vao[H.ix[i]]*b0+vao[H.ix[i+1]]*b1+vao[H.ix[i+2]]*b2; EP[o]=a.p*b0+b.p*b1+c.p*b2; cov[o]=1; } }
    std::vector<float> HH((size_t)Mq*Mq,0); std::vector<Vec3> QQ((size_t)Mq*Mq), QN((size_t)Mq*Mq);
    par(hT,[&](int y) { for (int x = 0; x < Mq; ++x) { size_t o=(size_t)y*Mq+x; float u=(x+.5f)/Mq, v=std::min(.9995f,(y+.5f)/(Mq*kFaceTop)); Vec3 q = sk.F(u,v); Vec3 n = sk.grad(q,.018f); QQ[o]=q; QN[o]=n; FaceTex t = paintFace(sk,q,old,freckles,makeup); HH[o]=t.h; float ao = saturate(std::min(1.f,.15f+MAO[o])*lerpf(.45f,1.f,sdfAO(sk,q,n))); size_t d=(size_t)(oy+y)*N+ox+x; A.c[d]=t.c*lerpf(.80f,1.f,ao); A.k[d]=saturate(t.mask); A.r[d]=t.r; A.ao[d]=ao; A.ok[d]=1; } });
    par(hT,[&](int y) { for (int x = 0; x < Mq; ++x) { size_t o=(size_t)y*Mq+x; int xl=(x+Mq-1)%Mq, xr=(x+1)%Mq, yd=std::max(0,y-1), yu=std::min(hT-1,y+1);
        Vec3 Pu=QQ[(size_t)y*Mq+xr]-QQ[(size_t)y*Mq+xl], Pv=QQ[(size_t)yu*Mq+x]-QQ[(size_t)yd*Mq+x]; float hu=HH[(size_t)y*Mq+xr]-HH[(size_t)y*Mq+xl], hv=HH[(size_t)yu*Mq+x]-HH[(size_t)yd*Mq+x]; float lu=std::max(.01f,length(Pu)), lv=std::max(.01f,length(Pv)); hu=clampf(hu/lu,-.9f,.9f); hv=clampf(hv/lv,-.9f,.9f);
        Vec3 n=QN[o]; n=normalizeSafe(n-Pu*(hu/lu)-Pv*(hv/lv),n); if (!cov[o]) continue; Vec3 N0=MN[o], T=normalizeSafe(MT[o]-N0*dot(MT[o],N0),Vec3(1,0,0)), Bt=cross(N0,T)*MW[o]; size_t d=(size_t)(oy+y)*N+ox+x; float nx=dot(n,T), ny=dot(n,Bt), nz=dot(n,N0); if (nz<.25f) { float l=std::sqrt(nx*nx+ny*ny); nx*=.968f/std::max(.01f,l); ny*=.968f/std::max(.01f,l); } A.nx[d]=nx; A.ny[d]=ny; } });
    // the strip above: ears, lashes, teeth, the dark of the mouth
    par(Mq-hT,[&](int yy) { int y=hT+yy; for (int x=0;x<Mq;++x) { float s=(x+.5f)/Mq, t=(y+.5f)/Mq; size_t d=(size_t)(oy+y)*N+ox+x, o=(size_t)y*Mq+x; Vec3 c(1,1,1); float mask=0,r=.5f,ao=1,nx=0,ny=0;
        if (s<.19f) { Vec3 q = cov[o] ? sk.local(EP[o]) : Vec3(0,0,0); FaceTex ft; paintSkinBase(q,ft); c=mulv(ft.c,Vec3(1.05f,.90f,.88f)); ao=cov[o]?std::min(1.f,MAO[o]):.8f; c=c*lerpf(.62f,1.f,ao); r=.46f; float e=.02f; nx=.10f*noise(q*6.f)*e; }
        else if (s<.41f) { float u=(s-.20f)/.20f; bool lo=t>=.93f; float v=lo?(t-.935f)/.055f:(t-.865f)/.055f; float n=lo?34.f:46.f; float x0=u*n, id=std::floor(x0), best=0; for (int k=-1;k<=1;++k) { float h1=hf((int)id+k,lo?3:1,5), h2=hf((int)id+k,9,lo?2:7); float cx=id+k+.5f+(h1-.5f)*.7f+(h2-.5f)*1.1f*v; float w=.26f*(1-.75f*v); float len=.62f+.38f*h2; if (v<len) best=std::max(best,sst(w+.12f,w-.06f,std::fabs(x0-cx))); } mask=best*(v>=0&&v<=1?1.f:0.f); c=Vec3(.30f,.28f,.27f); r=.45f; }
        else if (s<.625f) { float u=(s-.42f)/.20f; bool lo=t>=.92f; float v=lo?(t-.925f)/.04f:(t-.875f)/.04f; float tooth=std::fabs(fr(u*10.f+.5f)-.5f); float gap=sst(.46f,.50f,tooth); c=Vec3(.92f,.87f,.78f)*(1-.55f*gap); if (v>1.02f&&!lo) c=Vec3(.75f,.36f,.34f); r=.22f; ao=1-.4f*gap; }
        else { c=Vec3(.30f,.075f,.07f); r=.35f; ao=.5f; }
        A.c[d]=c; A.k[d]=mask; A.r[d]=r; A.ao[d]=ao; A.nx[d]=nx; A.ny[d]=ny; A.ok[d]=1; } });
}

// -------------------------------------------------------- block compression ---
inline uint16_t to565(const Vec3& c) { int r=(int)clampf(c.x*31+.5f,0,31), g=(int)clampf(c.y*63+.5f,0,63), b=(int)clampf(c.z*31+.5f,0,31); return (uint16_t)((r<<11)|(g<<5)|b); }
inline Vec3 from565(uint16_t v) { return Vec3(((v>>11)&31)/31.f,((v>>5)&63)/63.f,(v&31)/31.f); }
inline void encBC1(const Vec3 px[16], uint8_t* out) {
    Vec3 mean(0,0,0); for (int i=0;i<16;++i) mean=mean+px[i]; mean=mean*(1/16.f); float xx=0,xy=0,xz=0,yy=0,yz=0,zz=0; for (int i=0;i<16;++i) { Vec3 d=px[i]-mean; xx+=d.x*d.x; xy+=d.x*d.y; xz+=d.x*d.z; yy+=d.y*d.y; yz+=d.y*d.z; zz+=d.z*d.z; }
    Vec3 a(.5f,.7f,.4f); for (int i=0;i<6;++i) { a=Vec3(xx*a.x+xy*a.y+xz*a.z,xy*a.x+yy*a.y+yz*a.z,xz*a.x+yz*a.y+zz*a.z); float l=length(a); if (l<1e-9f) { a=Vec3(.577f,.577f,.577f); break; } a=a*(1/l); }
    float lo=1e9f,hi=-1e9f; for (int i=0;i<16;++i) { float t=dot(px[i]-mean,a); lo=std::min(lo,t); hi=std::max(hi,t); } float in=(hi-lo)/24; uint16_t c0=to565(mean+a*(hi-in)), c1=to565(mean+a*(lo+in));
    for (int pass=0;pass<2;++pass) {
        if (c0<c1) std::swap(c0,c1); if (c0==c1) break; Vec3 e0=from565(c0), e1=from565(c1); float AtA=0,AtB=0,BtB=0; Vec3 X(0,0,0),Y(0,0,0); Vec3 d=e1-e0; float dd=dot(d,d);
        for (int i=0;i<16;++i) { float t=clampf(dot(px[i]-e0,d)/dd,0,1); t=std::floor(t*3+.5f)/3; float u=1-t; AtA+=u*u; AtB+=u*t; BtB+=t*t; X=X+px[i]*u; Y=Y+px[i]*t; } float det=AtA*BtB-AtB*AtB; if (std::fabs(det)<1e-6f) break; c0=to565((X*BtB-Y*AtB)*(1/det)); c1=to565((Y*AtA-X*AtB)*(1/det)); }
    if (c0<c1) std::swap(c0,c1); uint32_t bits=0; Vec3 e0=from565(c0),e1=from565(c1); if (c0!=c1) { Vec3 d=e1-e0; float dd=dot(d,d); static const uint32_t map[4]={0,2,3,1}; for (int i=0;i<16;++i) { float t=clampf(dot(px[i]-e0,d)/dd,0,1); bits|=map[(int)(t*3+.5f)]<<(2*i); } }
    out[0]=c0&255; out[1]=c0>>8; out[2]=c1&255; out[3]=c1>>8; out[4]=bits&255; out[5]=(bits>>8)&255; out[6]=(bits>>16)&255; out[7]=bits>>24;
}
inline void encBC4(const uint8_t px[16], uint8_t* out) {
    int lo=255,hi=0; for (int i=0;i<16;++i) { lo=std::min(lo,(int)px[i]); hi=std::max(hi,(int)px[i]); } out[0]=(uint8_t)hi; out[1]=(uint8_t)lo; uint64_t bits=0; if (hi>lo) for (int i=0;i<16;++i) { int t=((px[i]-lo)*14+(hi-lo))/(2*(hi-lo)); static const int map[8]={1,7,6,5,4,3,2,0}; bits|=(uint64_t)map[t]<<(3*i); }
    for (int i=0;i<6;++i) out[2+i]=(uint8_t)(bits>>(8*i));
}
struct Mip { int n; std::vector<Vec3> c; std::vector<float> k,r,ao,nx,ny; };
inline float toS(float x) { x=clampf(x,0,1); return x<=.0031308f?x*12.92f:1.055f*std::pow(x,1/2.4f)-.055f; }
// three files in one: BC3 sRGB colour+mask, BC5 normal, BC5 roughness+occlusion
inline void writeTex(const char* path, int N) {
    FILE* f=fopen(path,"wb"); if (!f) { printf("cannot write %s\n",path); return; } int mips=0; for (int n=N;n>=4;n>>=1) ++mips; uint32_t head[6]={0x54504D50u,kPeopleVersion,(uint32_t)N,(uint32_t)kSlices,(uint32_t)mips,0}; fwrite(head,4,6,f);
    std::vector<std::vector<uint8_t>> out[3]; for (int a=0;a<3;++a) out[a].resize(kSlices*mips);
    for (int s=0;s<kSlices;++s) {
        Mip m; m.n=N; m.c.resize((size_t)N*N); Atlas& A=AT[s]; for (size_t i=0;i<m.c.size();++i) { Vec3 c=A.c[i]*.5f; m.c[i]=Vec3(std::max(0.f,c.x),std::max(0.f,c.y),std::max(0.f,c.z)); } m.k=A.k; m.r=A.r; m.ao=A.ao; m.nx=A.nx; m.ny=A.ny;
        for (int l=0;l<mips;++l) {
            int n=m.n, bw=n/4; for (int a=0;a<3;++a) out[a][s*mips+l].resize((size_t)bw*bw*16);
            par(bw,[&](int by) { for (int bx=0;bx<bw;++bx) { Vec3 px[16]; uint8_t ak[16],ar[16],aa[16],ax[16],ay[16]; for (int j=0;j<4;++j) for (int i=0;i<4;++i) { size_t o=(size_t)(by*4+j)*n+bx*4+i; int q=j*4+i; px[q]=Vec3(toS(m.c[o].x),toS(m.c[o].y),toS(m.c[o].z)); auto u8=[](float v){return (uint8_t)clampf(v*255+.5f,0,255);}; ak[q]=u8(m.k[o]); ar[q]=u8(m.r[o]); aa[q]=u8(m.ao[o]); ax[q]=u8(m.nx[o]*.5f+.5f); ay[q]=u8(m.ny[o]*.5f+.5f); }
                size_t b=((size_t)by*bw+bx)*16; encBC4(ak,&out[0][s*mips+l][b]); encBC1(px,&out[0][s*mips+l][b+8]); encBC4(ax,&out[1][s*mips+l][b]); encBC4(ay,&out[1][s*mips+l][b+8]); encBC4(ar,&out[2][s*mips+l][b]); encBC4(aa,&out[2][s*mips+l][b+8]); } });
            if (l+1<mips) { Mip d; d.n=n/2; size_t T=(size_t)d.n*d.n; d.c.resize(T); d.k.resize(T); d.r.resize(T); d.ao.resize(T); d.nx.resize(T); d.ny.resize(T); par(d.n,[&](int y) { for (int x=0;x<d.n;++x) { size_t o=(size_t)y*d.n+x, p=(size_t)y*2*n+x*2; size_t q[4]={p,p+1,p+n,p+n+1}; Vec3 c(0,0,0); float k=0,r=0,ao=0,nx=0,ny=0; for (size_t z:q) { c=c+m.c[z]; k+=m.k[z]; r+=m.r[z]; ao+=m.ao[z]; nx+=m.nx[z]; ny+=m.ny[z]; } d.c[o]=c*.25f; d.k[o]=k*.25f; d.r[o]=r*.25f; d.ao[o]=ao*.25f; d.nx[o]=nx*.25f; d.ny[o]=ny*.25f; } }); m=std::move(d); }
        }
    }
    for (int a=0;a<3;++a) for (auto& b:out[a]) fwrite(b.data(),1,b.size(),f); fclose(f);
}
inline void writeBmp(const char* path, int w, int h, const std::vector<uint8_t>& bgr) {
    FILE* f=fopen(path,"wb"); if (!f) return; uint32_t sz=54+(uint32_t)bgr.size(); uint8_t hd[54]={'B','M'}; auto p32=[&](int o, uint32_t v){for(int i=0;i<4;++i)hd[o+i]=(uint8_t)(v>>(8*i));}; p32(2,sz); p32(10,54); p32(14,40); p32(18,w); p32(22,h); hd[26]=1; hd[28]=24; fwrite(hd,1,54,f); fwrite(bgr.data(),1,bgr.size(),f); fclose(f);
}
inline void previewSlice(const char* path, int s) {     // colour, flipped so that v runs up
    Atlas& A=AT[s]; int n=A.N/2; std::vector<uint8_t> px((size_t)n*n*3); for (int y=0;y<n;++y) for (int x=0;x<n;++x) { size_t o=(size_t)y*2*A.N+x*2; Vec3 c=A.c[o]*.5f; c=c*lerpf(1,.35f,A.k[o]); size_t d=((size_t)(n-1-y)*n+x)*3; d=((size_t)y*n+x)*3; px[d]=(uint8_t)(toS(c.z)*255); px[d+1]=(uint8_t)(toS(c.y)*255); px[d+2]=(uint8_t)(toS(c.x)*255); } writeBmp(path,n,n,px);
}

// ------------------------------------------------------------------ export ---
static int8_t s8(float x) { return (int8_t)clampf(x*127+(x<0?-.5f:.5f),-127,127); }
static uint8_t b8(float x) { return (uint8_t)clampf(x*255+.5f,0,255); }
static uint16_t u16n(float x) { return (uint16_t)clampf(x*65535+.5f,0,65535); }
inline void packW(PersonVertex& s, const BW& q) {
    float sum=0; int w[4],tot=0; for (int i=0;i<4;++i) sum+=q.w[i]; for (int i=0;i<4;++i) { w[i]=(int)(q.w[i]/std::max(1e-6f,sum)*255+.5f); tot+=w[i]; } int big=0; for (int i=1;i<4;++i) if (w[i]>w[big]) big=i; w[big]+=255-tot; for (int i=0;i<4;++i) { s.bone[i]=(uint8_t)(w[i]?q.b[i]:0); s.weight[i]=(uint8_t)w[i]; }
}
template <class T> static void wr(FILE* f, const std::vector<T>& v) { if (!v.empty()) fwrite(v.data(),sizeof(T),v.size(),f); }
// shapes of a level: PersonVertex[n] for the first, then (pos, nrm, tan) for the rest
struct ShapeV { Vec3 pos; int8_t nrm[4]; int8_t tan[4]; };
inline void writeLevel(FILE* f, const std::vector<PersonVertex>& V, const std::vector<uint32_t>& I, uint32_t opaque) { uint32_t n[3]={(uint32_t)V.size(),(uint32_t)I.size(),opaque}; fwrite(n,4,3,f); wr(f,V); wr(f,I); }
inline void exportPart(FILE* f, Part& P, FILE* lg) {
    fwrite(&P.h,sizeof(P.h),1,f); uint32_t tris[3]={0,0,0};
    for (int l=0;l<3;++l) {
        if (P.head.shape[l].size()) {
            HMesh& H=P.head.shape[l][0]; std::vector<PersonVertex> V(H.v.size());
            for (size_t i=0;i<H.v.size();++i) { HV& q=H.v[i]; PersonVertex& s=V[i]; s.pos=q.p; s.nrm[0]=s8(q.n.x); s.nrm[1]=s8(q.n.y); s.nrm[2]=s8(q.n.z); s.nrm[3]=0; s.tan[0]=s8(q.t.x); s.tan[1]=s8(q.t.y); s.tan[2]=s8(q.t.z); s.tan[3]=q.tw<0?-127:127; float qs = q.cls==pcEye?1.f:.5f; s.uv[0]=u16n(q.u*qs); s.uv[1]=u16n(q.v*qs); packW(s,q.w); s.mat[0]=q.region; s.mat[1]=0; s.mat[2]=b8(q.ao); s.mat[3]=q.cls; s.anim[0]=b8(q.jaw); s.anim[1]=b8(q.lu); s.anim[2]=b8(q.ll); s.anim[3]=b8(q.zone); }
            writeLevel(f,V,H.ix,(uint32_t)H.opaque); tris[l]=(uint32_t)H.ix.size()/3;
            for (size_t k=1;k<P.head.shape[l].size();++k) { HMesh& Hk=P.head.shape[l][k]; std::vector<ShapeV> sv(Hk.v.size()); for (size_t i=0;i<Hk.v.size();++i) { HV& q=Hk.v[i]; sv[i].pos=q.p; sv[i].nrm[0]=s8(q.n.x); sv[i].nrm[1]=s8(q.n.y); sv[i].nrm[2]=s8(q.n.z); sv[i].nrm[3]=0; sv[i].tan[0]=s8(q.t.x); sv[i].tan[1]=s8(q.t.y); sv[i].tan[2]=s8(q.t.z); sv[i].tan[3]=q.tw<0?-127:127; } if (sv.size()!=H.v.size()) { printf("shape mismatch\n"); exit(1); } wr(f,sv); }
        } else {
            std::vector<PersonVertex> V; std::vector<uint32_t> I; uint32_t opaque=0; float minA = l==2?3.0e-4f:l==1?4.0e-5f:0.f;
            for (int pass=0;pass<2;++pass) { for (Piece& p:P.lod[l]) { if (p.card!=(pass==1)) continue; if (!p.card && p.W*p.H<minA) continue; if (p.card && l==2) continue; uint32_t base=(uint32_t)V.size(); float N=(float)AT[p.slice].N; if (N<1) N=2048;
                for (Vtx& q:p.v) { PersonVertex s; s.pos=q.p; Vec3 n=normalizeSafe(q.n,Vec3(0,1,0)), t=normalizeSafe(q.t,Vec3(1,0,0)); s.nrm[0]=s8(n.x); s.nrm[1]=s8(n.y); s.nrm[2]=s8(n.z); s.nrm[3]=0; s.tan[0]=s8(t.x); s.tan[1]=s8(t.y); s.tan[2]=s8(t.z); s.tan[3]=q.tw<0?-127:127; s.uv[0]=u16n((p.px+p.ax(q)/p.AW()*p.pw)/N); s.uv[1]=u16n((p.py+p.ay(q)/p.AH()*p.ph)/N); packW(s,q.w); s.mat[0]=(uint8_t)p.region; s.mat[1]=(uint8_t)p.slice; s.mat[2]=p.card?b8(q.ao):255; s.mat[3]=(uint8_t)p.cls; for (int k=0;k<4;++k) s.anim[k]=q.an[k]; V.push_back(s); }
                for (uint32_t i:p.ix) I.push_back(base+i); } if (pass==0) opaque=(uint32_t)I.size(); }
            writeLevel(f,V,I,opaque); tris[l]=(uint32_t)I.size()/3;
        }
    }
    uint32_t rigs=(uint32_t)P.head.rig.size(); fwrite(&rigs,4,1,f); wr(f,P.head.rig); fprintf(lg,"%-18s tris %6u %6u %6u\n",P.h.name,tris[0],tris[1],tris[2]);
}
