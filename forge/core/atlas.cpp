// atlas.cpp - see atlas.h. Packing and bake as the soldier generator had them (tools/soldier until stage 1).
#include "atlas.h"
#include "image.h"
#include <windows.h>

Atlas AT[kMaxAtlases];

bool packAtlas(int atlas, int N, float ppm, bool commit) {
    std::vector<int> id; for (size_t i = 0; i < PCS.size(); ++i) if (PCS[i].atlas == atlas && PCS[i].inst < 0) id.push_back((int)i);
    auto sz = [&](int i, int& w, int& h) { w = std::max(3,(int)std::ceil(PCS[i].AW()*ppm*PCS[i].dens)); h = std::max(3,(int)std::ceil(PCS[i].AH()*ppm*PCS[i].dens)); };
    std::sort(id.begin(), id.end(), [&](int a, int b) { return PCS[a].AH()*PCS[a].dens > PCS[b].AH()*PCS[b].dens; });
    const int pad = 5; // skyline packer
    std::vector<int> sky(N,0);
    for (int i : id) { int w,h; sz(i,w,h); int W = w+2*pad, Hh = h+2*pad; if (W > N) return false; int bx = -1, by = 1<<30;
        for (int x = 0; x+W <= N; x += 4) { int y = 0; for (int k = 0; k < W; k += 2) y = std::max(y,sky[x+k]); y = std::max(y,sky[x+W-1]); if (y < by) { by = y; bx = x; } }
        if (by+Hh > N) return false; for (int k = 0; k < W; ++k) sky[bx+k] = by+Hh; if (commit) { PCS[i].px = bx+pad; PCS[i].py = by+pad; PCS[i].pw = w; PCS[i].ph = h; } }
    if (commit) for (Piece& P : PCS) if (P.atlas == atlas && P.inst >= 0) { const Piece& S = PCS[(size_t)P.inst]; P.px = S.px; P.py = S.py; P.pw = S.pw; P.ph = S.ph; P.rot = S.rot; }
    return true;
}

void bakeAtlas(int atlas, int N) {
    Atlas& A = AT[atlas]; A.N = N; float lo = 50, hi = 12000; for (int i = 0; i < 12; ++i) { float m = std::sqrt(lo*hi); if (packAtlas(atlas,N,m,false)) lo = m; else hi = m; } packAtlas(atlas,N,lo,true); A.ppm = lo;
    size_t T = (size_t)N*N; A.c.assign(T,Vec3(.3f,.3f,.3f)); A.r.assign(T,.8f); A.m.assign(T,0); A.ao.assign(T,1); A.nx.assign(T,0); A.ny.assign(T,0); A.ok.assign(T,0);
    std::vector<int> id; double area = 0; for (size_t i = 0; i < PCS.size(); ++i) if (PCS[i].atlas == atlas && PCS[i].inst < 0) { id.push_back((int)i); area += (double)PCS[i].pw*PCS[i].ph; } A.fill = (float)(area/T);
    std::sort(id.begin(), id.end(), [&](int a, int b) { return PCS[a].pw*PCS[a].ph > PCS[b].pw*PCS[b].ph; });
    forge::parallelFor((int)id.size(), [&](int k) {
        Piece& P = PCS[id[k]]; int w = P.pw, h = P.ph; std::vector<float> H((size_t)w*h,0), SX((size_t)w*h,1), SY((size_t)w*h,1); std::vector<uint8_t> ok((size_t)w*h,0);
        float kx = w/P.AW(), ky = h/P.AH();
        const size_t drawn = P.ix.size()/3*3;
        for (size_t t = 0; t+2 < drawn+P.ghost.size(); t += 3) {
            const bool ghost = t >= drawn; const uint32_t* I = ghost ? &P.ghost[t-drawn] : &P.ix[t];
            const Vtx &A0 = P.v[I[0]], &A1 = P.v[I[1]], &A2 = P.v[I[2]];
            float x0 = P.ax(A0)*kx, y0 = P.ay(A0)*ky, x1 = P.ax(A1)*kx, y1 = P.ay(A1)*ky, x2 = P.ax(A2)*kx, y2 = P.ay(A2)*ky;
            float det = (x1-x0)*(y2-y0)-(x2-x0)*(y1-y0); if (std::fabs(det) < 1e-9f) continue;
            int ix0 = std::max(0,(int)std::floor(std::min(x0,std::min(x1,x2))-1)), ix1 = std::min(w-1,(int)std::ceil(std::max(x0,std::max(x1,x2))+1)), iy0 = std::max(0,(int)std::floor(std::min(y0,std::min(y1,y2))-1)), iy1 = std::min(h-1,(int)std::ceil(std::max(y0,std::max(y1,y2))+1));
            for (int y = iy0; y <= iy1; ++y) for (int x = ix0; x <= ix1; ++x) {
                size_t o = (size_t)y*w+x; float X = x+.5f, Y = y+.5f; float b1 = ((X-x0)*(y2-y0)-(x2-x0)*(Y-y0))/det, b2 = ((x1-x0)*(Y-y0)-(X-x0)*(y1-y0))/det, b0 = 1-b1-b2;
                float mn = std::min(b0,std::min(b1,b2)); bool inside = mn >= -1e-4f; if (!inside && (ok[o] || mn < -.6f)) continue; if (ok[o] == 2) continue;
                S s; s.P = A0.p*b0+A1.p*b1+A2.p*b2; s.N = normalizeSafe(A0.n*b0+A1.n*b1+A2.n*b2,A0.n); s.fw = 1.f/std::sqrt(kx*ky);
                auto L = [&](float a, float b, float c) { return a*b0+b*b1+c*b2; };
                s.a = L(A0.a,A1.a,A2.a); s.b = L(A0.b,A1.b,A2.b); s.u = L(A0.u,A1.u,A2.u); s.v = L(A0.v,A1.v,A2.v); s.W = P.W; s.H = P.H; s.edge = saturate(L(A0.edge,A1.edge,A2.edge)); float di = L(A0.d,A1.d,A2.d); s.ao = ghost ? .92f : saturate(L(A0.ao,A1.ao,A2.ao)); s.d = di;
                float extra = 0; if (P.disp) { float dt = P.disp(fr(s.u),saturate(s.v)); extra = dt-di; s.d = dt; }
                M m; if (P.paint) P.paint(s,m); m.h += extra; ok[o] = inside ? 2 : 1; H[o] = m.h; SX[o] = L(A0.sx,A1.sx,A2.sx); SY[o] = L(A0.sy,A1.sy,A2.sy);
                size_t q = (size_t)(P.py+y)*N+(P.px+x); float ao = saturate(std::max(s.ao*m.ao, m.open)); Vec3 c = m.c*lerpf(.80f,1.f,ao); c.x = clampf(c.x,.012f,.95f); c.y = clampf(c.y,.012f,.95f); c.z = clampf(c.z,.012f,.95f);
                A.c[q] = c; A.r[q] = clampf(m.r,.045f,1); A.m[q] = saturate(m.m); A.ao[q] = ao; A.ok[q] = 1;
            } }
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) { size_t o = (size_t)y*w+x; if (!ok[o]) continue;
            auto g = [&](int X, int Y, float& v) { if (X < 0 || Y < 0 || X >= w || Y >= h) return false; size_t p = (size_t)Y*w+X; if (!ok[p]) return false; v = H[p]; return true; };
            float c = H[o], l = c, r = c, d = c, u = c; int nx = (g(x-1,y,l)?1:0)+(g(x+1,y,r)?1:0), ny = (g(x,y-1,d)?1:0)+(g(x,y+1,u)?1:0);
            float gx = nx ? (r-l)/(nx*SX[o]/kx) : 0, gy = ny ? (u-d)/(ny*SY[o]/ky) : 0; float cl = 1.6f; gx = clampf(gx,-cl,cl); gy = clampf(gy,-cl,cl); float il = 1/std::sqrt(1+gx*gx+gy*gy); size_t q = (size_t)(P.py+y)*N+(P.px+x); A.nx[q] = -gx*il; A.ny[q] = -gy*il; }
    });
    for (int it = 0; it < 24; ++it) { std::vector<uint8_t> ok2 = A.ok; forge::parallelFor(N, [&](int y) { for (int x = 0; x < N; ++x) { size_t o = (size_t)y*N+x; if (A.ok[o]) continue; for (int k = 0; k < 8; ++k) { static const int dx[] = {1,-1,0,0,1,1,-1,-1}, dy[] = {0,0,1,-1,1,-1,1,-1}; int X = x+dx[k], Y = y+dy[k]; if (X<0||Y<0||X>=N||Y>=N) continue; size_t p = (size_t)Y*N+X; if (!A.ok[p]) continue; A.c[o]=A.c[p]; A.r[o]=A.r[p]; A.m[o]=A.m[p]; A.ao[o]=A.ao[p]; A.nx[o]=A.nx[p]; A.ny[o]=A.ny[p]; ok2[o] = 1; break; } } }); A.ok = ok2; }
}

void writeAtlas(int k, const std::string& dir, const std::string& prefix) {
    Atlas& A = AT[k]; CreateDirectoryA(dir.c_str(),nullptr); size_t T = (size_t)A.N*A.N; std::vector<uint8_t> c(T*3), n(T*3), r(T), m(T), o(T); auto u8 = [](float v) { return (uint8_t)clampf(v*255+.5f,0,255); };
    for (size_t i = 0; i < T; ++i) { c[i*3]=u8(A.c[i].x); c[i*3+1]=u8(A.c[i].y); c[i*3+2]=u8(A.c[i].z); n[i*3]=u8(A.nx[i]*.5f+.5f); n[i*3+1]=u8(A.ny[i]*.5f+.5f); n[i*3+2]=u8(std::sqrt(saturate(1-A.nx[i]*A.nx[i]-A.ny[i]*A.ny[i]))*.5f+.5f); r[i]=u8(A.r[i]); m[i]=u8(A.m[i]); o[i]=u8(A.ao[i]); }
    std::string b = dir + "\\" + prefix;
    writePng(b+"_Color.png",A.N,A.N,3,c); writePng(b+"_NormalDX.png",A.N,A.N,3,n); writePng(b+"_Roughness.png",A.N,A.N,1,r); writePng(b+"_Metallic.png",A.N,A.N,1,m); writePng(b+"_AmbientOcclusion.png",A.N,A.N,1,o);
}

std::vector<PieceRect> pieceRects() {
    std::vector<PieceRect> out;
    for (Piece& P : PCS) {
        PieceRect r; r.px = P.px; r.py = P.py; r.pw = P.pw; r.ph = P.ph; r.rot = P.rot; r.rough = 0; r.metal = 0;
        Atlas& A = AT[P.atlas]; int n = 0;
        for (int y = P.py; y < P.py+P.ph; y += 3) for (int x = P.px; x < P.px+P.pw; x += 3) { size_t o = (size_t)y*A.N+x; r.rough += A.r[o]; r.metal += A.m[o]; ++n; }
        if (n) { r.rough /= n; r.metal /= n; }
        out.push_back(r);
    }
    return out;
}
