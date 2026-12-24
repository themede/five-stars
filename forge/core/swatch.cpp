// swatch.cpp - see swatch.h.
#include "swatch.h"
#include "image.h"
#include <emmintrin.h>

static int pow2up(int n) { int p = 4; while (p < n && p < 4096) p <<= 1; return p; }

void Swatch::begin(float lx, float ly, float t, Vec3 c, float h, float r) {
    Lx = lx; Ly = ly; Nx = pow2up((int)std::ceil(lx/t)); Ny = pow2up((int)std::ceil(ly/t));
    lv.assign(1, Level()); Level& L = lv[0]; L.nx = Nx; L.ny = Ny; size_t T = (size_t)Nx*Ny;
    L.c.assign(T, c); L.h.assign(T, h); L.r.assign(T, r); L.k.assign(T, 0); L.ao.assign(T, 1); L.sv.assign(T, 0); L.var.assign(T, 0); L.m.assign(T, 0);
}

// Catmull-Rom through the points, sampled every `step` metres.
static std::vector<Vec3> resample(const std::vector<Vec3>& p, float step) {
    std::vector<Vec3> out; if (p.size() < 2) return p;
    for (size_t i = 0; i + 1 < p.size(); ++i) {
        Vec3 a = p[i ? i-1 : 0], b = p[i], c = p[i+1], d = p[i+2 < p.size() ? i+2 : i+1];
        int n = std::max(1, (int)std::ceil(length(c - b)/step));
        for (int k = 0; k < n; ++k) { float t = (float)k/n;
            out.push_back(Vec3(Loft::cr(a.x,b.x,c.x,d.x,t), Loft::cr(a.y,b.y,c.y,d.y,t), Loft::cr(a.z,b.z,c.z,d.z,t))); }
    }
    out.push_back(p.back()); return out;
}

void Swatch::tube(const std::vector<Vec3>& pts, float rad, float flat, const TubeShade& shade, int id) {
    (void)id; Level& L = lv[0]; float tx = Lx/Nx, ty = Ly/Ny;
    std::vector<Vec3> P = resample(pts, std::max(rad*.25f, std::min(tx, ty)));
    float s = 0;
    for (size_t i = 0; i + 1 < P.size(); ++i) {
        Vec3 a = P[i], b = P[i+1]; float dx = b.x - a.x, dy = b.y - a.y, l2 = dx*dx + dy*dy, len = std::sqrt(l2);
        int x0 = (int)std::floor((std::min(a.x,b.x) - rad)/tx), x1 = (int)std::ceil((std::max(a.x,b.x) + rad)/tx);
        int y0 = (int)std::floor((std::min(a.y,b.y) - rad)/ty), y1 = (int)std::ceil((std::max(a.y,b.y) + rad)/ty);
        for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) {
            float px = (x + .5f)*tx, py = (y + .5f)*ty;
            float t = l2 > 0 ? clampf(((px - a.x)*dx + (py - a.y)*dy)/l2, 0, 1) : 0;
            float cx = a.x + dx*t, cy = a.y + dy*t, ex = px - cx, ey = py - cy, d2 = ex*ex + ey*ey;
            if (d2 >= rad*rad) continue;
            float d = std::sqrt(d2), across = (dx*ey - dy*ex) < 0 ? -d/rad : d/rad;
            float hz = a.z + (b.z - a.z)*t + rad*flat*std::sqrt(std::max(0.f, 1 - across*across));
            int o = idx(x, y); if (hz <= L.h[o]) continue;
            Px q; q.c = L.c[o]; q.r = L.r[o]; q.k = L.k[o]; float dh = 0;
            if (shade) shade(s + len*t, across, q, dh);
            if (hz + dh <= L.h[o]) continue;
            L.h[o] = hz + dh; L.c[o] = q.c; L.r[o] = q.r; L.k[o] = q.k;
        }
        s += len;
    }
}

void Swatch::field(const std::function<void(float, float, Px&)>& fn) {
    Level& L = lv[0]; float tx = Lx/Nx, ty = Ly/Ny;
    forge::parallelFor(Ny, [&](int y) { for (int x = 0; x < Nx; ++x) { size_t o = (size_t)y*Nx + x;
        Px q; q.c = L.c[o]; q.h = L.h[o]; q.r = L.r[o]; q.k = L.k[o]; q.m = L.m[o]; fn((x + .5f)*tx, (y + .5f)*ty, q);
        L.c[o] = q.c; L.h[o] = q.h; L.r[o] = q.r; L.k[o] = q.k; L.m[o] = q.m; } });
}

void Swatch::finish(float radius) {
    reach = radius;
    Level& L = lv[0]; float tx = Lx/Nx, ty = Ly/Ny; L.ao.assign(L.h.size(), 1); L.sv.assign(L.h.size(), 0); L.var.assign(L.h.size(), 0);
    // occlusion: the horizon in 8 directions, 6 steps out to `radius`. Where
    // each step lands is the same for a whole row or column, so it is looked up.
    static const float dxs[8] = { 1, .7071f, 0, -.7071f, -1, -.7071f, 0, .7071f }, dys[8] = { 0, .7071f, 1, .7071f, 0, -.7071f, -1, -.7071f };
    float rk[6]; std::vector<int> atX((size_t)48*Nx), atY((size_t)48*Ny);
    for (int k = 1; k <= 6; ++k) rk[k-1] = radius*std::pow(k/6.f, 1.6f);
    const float rmin = 1e-6f; const __m128 r03 = _mm_setr_ps(std::max(rk[0],rmin), std::max(rk[1],rmin), std::max(rk[2],rmin), std::max(rk[3],rmin)), r45 = _mm_setr_ps(std::max(rk[4],rmin), std::max(rk[5],rmin), 1, 1);
    for (int d = 0; d < 8; ++d) for (int k = 0; k < 6; ++k) {
        for (int x = 0; x < Nx; ++x) atX[(size_t)x*48 + d*6 + k] = wrapi((int)std::lround(x + dxs[d]*rk[k]/tx), Nx);
        for (int y = 0; y < Ny; ++y) atY[(size_t)y*48 + d*6 + k] = wrapi((int)std::lround(y + dys[d]*rk[k]/ty), Ny); }
    forge::parallelFor(Ny, [&](int y) {
        const float* row[48]; for (int q = 0; q < 48; ++q) row[q] = &L.h[(size_t)atY[(size_t)y*48 + q]*Nx];
        for (int x = 0; x < Nx; ++x) { int o = idx(x, y); float h0 = L.h[o], occ = 0; const int* X = &atX[(size_t)x*48];
            for (int d = 0; d < 8; ++d) { float best = 0;
                const float* const* R = row + d*6; const int* A = X + d*6;   // divided by hand: /fp:fast would multiply by 1/r and round differently
                __m128 lo = _mm_sub_ps(_mm_setr_ps(R[0][A[0]], R[1][A[1]], R[2][A[2]], R[3][A[3]]), _mm_set1_ps(h0)), hi = _mm_sub_ps(_mm_setr_ps(R[4][A[4]], R[5][A[5]], h0, h0), _mm_set1_ps(h0));
                __m128 b = _mm_max_ps(_mm_max_ps(_mm_div_ps(lo, r03), _mm_div_ps(hi, r45)), _mm_setzero_ps());
                b = _mm_max_ps(b, _mm_movehl_ps(b, b)); b = _mm_max_ss(b, _mm_shuffle_ps(b, b, 1)); best = _mm_cvtss_f32(b);
                occ += best/std::sqrt(1 + best*best); }
            L.ao[o] = clampf(1 - occ/8, 0, 1);
            float gx = clampf((L.h[idx(x+1,y)] - L.h[idx(x-1,y)])/(2*tx), -3, 3), gy = clampf((L.h[idx(x,y+1)] - L.h[idx(x,y-1)])/(2*ty), -3, 3);
            L.sv[o] = gx*gx + gy*gy; } });
    // the pyramid: a 2x2 box per level; var = slopes the level can no longer resolve
    while (lv.back().nx > 1 || lv.back().ny > 1) {
        const Level& A = lv.back(); Level B; B.nx = std::max(1, A.nx/2); B.ny = std::max(1, A.ny/2); size_t T = (size_t)B.nx*B.ny;
        B.c.assign(T, Vec3(0,0,0)); B.h.assign(T, 0); B.r.assign(T, 0); B.k.assign(T, 0); B.ao.assign(T, 0); B.sv.assign(T, 0); B.var.assign(T, 0); B.m.assign(T, 0);
        int fx = A.nx/B.nx, fy = A.ny/B.ny; float inv = 1.f/(fx*fy);
        auto rows = [&](const std::function<void(int)>& f) { if (B.ny >= 128) forge::parallelFor(B.ny, f); else for (int y = 0; y < B.ny; ++y) f(y); };
        rows([&](int y) { for (int x = 0; x < B.nx; ++x) { size_t o = (size_t)y*B.nx + x;
            for (int j = 0; j < fy; ++j) for (int i = 0; i < fx; ++i) { size_t p = (size_t)(y*fy + j)*A.nx + (x*fx + i);
                B.c[o] = B.c[o] + A.c[p]*inv; B.h[o] += A.h[p]*inv; B.r[o] += A.r[p]*inv; B.k[o] += A.k[p]*inv; B.ao[o] += A.ao[p]*inv; B.sv[o] += A.sv[p]*inv; B.m[o] += A.m[p]*inv; } } });
        float bx = Lx/B.nx, by = Ly/B.ny;
        rows([&](int y) { for (int x = 0; x < B.nx; ++x) { size_t o = (size_t)y*B.nx + x;
            auto H = [&](int X, int Y) { X = (X % B.nx + B.nx) % B.nx; Y = (Y % B.ny + B.ny) % B.ny; return B.h[(size_t)Y*B.nx + X]; };
            float gx = B.nx > 2 ? (H(x+1,y) - H(x-1,y))/(2*bx) : 0, gy = B.ny > 2 ? (H(x,y+1) - H(x,y-1))/(2*by) : 0;
            B.var[o] = std::max(0.f, B.sv[o] - (gx*gx + gy*gy)); } });
        lv.push_back(std::move(B));
    }
}

Swatch::Px Swatch::at(float x, float y, float fw) const {
    Px out; if (lv.empty()) return out;
    float t0 = std::sqrt((Lx/Nx)*(Ly/Ny)), lod = std::log2(std::max(fw/t0, 1.f));
    int top = (int)lv.size() - 1; lod = std::min(lod, (float)top); int l0 = (int)std::floor(lod), l1 = std::min(l0 + 1, top); float wl = lod - l0;
    auto bil = [&](int l, Px& p) {
        const Level& L = lv[(size_t)l]; float u = x/Lx*L.nx - .5f, v = y/Ly*L.ny - .5f; int i0 = (int)std::floor(u), j0 = (int)std::floor(v); float fu = u - i0, fv = v - j0;
        int ia = (i0 % L.nx + L.nx) % L.nx, ib = (ia + 1) % L.nx, ja = (j0 % L.ny + L.ny) % L.ny, jb = (ja + 1) % L.ny;
        size_t o00 = (size_t)ja*L.nx + ia, o10 = (size_t)ja*L.nx + ib, o01 = (size_t)jb*L.nx + ia, o11 = (size_t)jb*L.nx + ib;
        float w00 = (1-fu)*(1-fv), w10 = fu*(1-fv), w01 = (1-fu)*fv, w11 = fu*fv;
        p.c = L.c[o00]*w00 + L.c[o10]*w10 + L.c[o01]*w01 + L.c[o11]*w11;
        p.h = L.h[o00]*w00 + L.h[o10]*w10 + L.h[o01]*w01 + L.h[o11]*w11;
        p.r = L.r[o00]*w00 + L.r[o10]*w10 + L.r[o01]*w01 + L.r[o11]*w11;
        p.k = L.k[o00]*w00 + L.k[o10]*w10 + L.k[o01]*w01 + L.k[o11]*w11;
        p.ao = L.ao[o00]*w00 + L.ao[o10]*w10 + L.ao[o01]*w01 + L.ao[o11]*w11;
        p.var = L.var[o00]*w00 + L.var[o10]*w10 + L.var[o01]*w01 + L.var[o11]*w11;
        p.m = L.m[o00]*w00 + L.m[o10]*w10 + L.m[o01]*w01 + L.m[o11]*w11;
    };
    bil(l0, out); if (l1 == l0 || wl <= 0) return out;
    Px b; bil(l1, b); float a = 1 - wl;
    out.c = out.c*a + b.c*wl; out.h = out.h*a + b.h*wl; out.r = out.r*a + b.r*wl; out.k = out.k*a + b.k*wl; out.ao = out.ao*a + b.ao*wl; out.var = out.var*a + b.var*wl; out.m = out.m*a + b.m*wl;
    return out;
}

bool Swatch::dumpPng(const std::string& path, int tiles, int px) const {
    if (lv.empty()) return false; const Level& L = lv[0];
    int w = px*tiles, h = (int)std::lround(px*tiles*(Ly/Lx)); std::vector<uint8_t> img((size_t)w*3*h*3, 0); int W = w*3;
    float hmin = 1e9f, hmax = -1e9f; for (float v : L.h) { hmin = std::min(hmin, v); hmax = std::max(hmax, v); }
    float tx = Lx/Nx, ty = Ly/Ny;
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
        float sx = (x + .5f)/px*Lx, sy = (y + .5f)/px*Lx; int ix = (int)std::floor(sx/tx), iy = (int)std::floor(sy/ty); int o = idx(ix, iy);
        float gx = (L.h[idx(ix+1,iy)] - L.h[idx(ix-1,iy)])/(2*tx), gy = (L.h[idx(ix,iy+1)] - L.h[idx(ix,iy-1)])/(2*ty);
        Vec3 n = normalize(Vec3(-gx, -gy, 1)), l = normalize(Vec3(-.5f, -.6f, .62f)); float lit = std::max(0.f, dot(n, l))*.85f + .25f;
        Vec3 c = L.c[o]*lit*L.ao[o]; float hv = (L.h[o] - hmin)/std::max(hmax - hmin, 1e-9f);
        auto put = [&](int col, float r, float g, float b) { size_t p = ((size_t)y*W + col*w + x)*3; img[p] = (uint8_t)clampf(r*255, 0, 255); img[p+1] = (uint8_t)clampf(g*255, 0, 255); img[p+2] = (uint8_t)clampf(b*255, 0, 255); };
        put(0, c.x, c.y, c.z); put(1, hv, hv, hv); put(2, L.k[o], L.ao[o], L.r[o]);
    }
    img.resize((size_t)W*h*3); return writePng(path, W, h, 3, img);
}

// ------------------------------------------------------------ helpers ---
// A smooth periodic wobble along a thread: integer frequencies over `len`, so it tiles.
static float wobble(float s, float len, int seed) {
    float v = 0; for (int k = 0; k < 5; ++k) { float f = (float)(2 + k*2 + (int)(hf(seed, k, 3)*3)); v += std::sin(2*kPi*f*s/len + 6.283f*hf(seed, k, 9))/(1 + k*.6f); }
    return v*.45f;
}
// Cells that tile every `cells` cells: nearest and second distances (cell units) and the nearest cell's id.
static void cellTile(float u, float v, int cells, int seed, float& d1, float& d2, float& id) {
    float px = u*cells, py = v*cells; int x = (int)std::floor(px), y = (int)std::floor(py); d1 = d2 = 9; id = 0;
    for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) {
        int a = x + i, b = y + j, wa = wrapi(a, cells), wb = wrapi(b, cells);
        float qx = a + hf(wa, wb, seed), qy = b + hf(wa + 57, wb, seed);
        float d = std::sqrt(sq(qx - px) + sq(qy - py)); if (d < d1) { d2 = d1; d1 = d; id = hf(wa, wb, seed + 101); } else if (d < d2) d2 = d;
    }
}
// One strand of yarn: plies twisted round it, fibres of the yarn's colours.
static void yarnShade(const Yarn& y, int strand, float rad, float s, float across, Swatch::Px& q, float& dh) {
    float ph = (float)y.plies*(s*y.twist/(2*rad)) + across*.95f;            // the grooves between plies run as a helix
    float g = 1 - sst(0.f, .24f, std::min(fr(ph), 1 - fr(ph)));
    dh -= g*rad*.16f;
    const int nf = 9; int band = (int)std::floor((across*.5f + .5f)*nf);   // a fibre per band across, a new one every few diameters
    float along = s/(rad*2.6f) + hf(strand, band, y.seed)*7.f; int seg = (int)std::floor(along);
    float pick = hf(strand*31 + seg, band, y.seed + 7), acc = 0, tot = y.mix[0] + y.mix[1] + y.mix[2] + y.mix[3]; int ci = 0;
    for (int i = 0; i < 4; ++i) { acc += y.mix[i]/std::max(tot, 1e-6f); if (pick <= acc) { ci = i; break; } ci = i; }
    float tone = .93f + .14f*hf(strand, seg + 977, band);
    q.c = y.col[ci]*tone*(1 - .16f*g); q.r = y.rough + .05f*(hf(strand, seg, band + 3) - .5f);
}
// Loose fibres lying over a knit: thin, light, short, every which way.
static void fuzzOver(Swatch& sw, const Yarn& y, float rad, int count) {
    for (int f = 0; f < count; ++f) {
        float x = hf(f, 1, y.seed + 50)*sw.Lx, yy = hf(f, 2, y.seed + 50)*sw.Ly, a = hf(f, 3, y.seed + 50)*kPi*2, l = rad*(1.0f + 1.6f*hf(f, 4, y.seed + 50));
        float z = rad*(.55f + .5f*hf(f, 5, y.seed + 50)), bend = (hf(f, 6, y.seed + 50) - .5f)*rad;
        Vec3 d(std::cos(a), std::sin(a), 0), n(-d.y, d.x, 0);
        int ci = hf(f, 7, y.seed + 50) < .7f ? 0 : 1;
        Swatch::TubeShade sh = [&](float, float, Swatch::Px& q, float&) { q.c = y.col[ci]*1.08f; q.r = std::min(1.f, y.rough + .06f); };
        sw.tube({ Vec3(x, yy, z) - d*l*.5f, Vec3(x, yy, z + rad*.12f) + n*bend, Vec3(x, yy, z) + d*l*.5f }, std::max(sw.texel()*.8f, rad*.05f), .5f, sh);
    }
}

// --------------------------------------------------------- knit stitch ---
// One V of stockinette: two legs from the bottom of the stitch up and out to
// the column's edges, where they pass under the next row's loops.
static void knitV(Swatch& sw, const Yarn& y, float xc, float y0, float w, float h, float rad, float lift, int strand, float k) {
    for (int side = 0; side < 2; ++side) {
        float s = side ? 1.f : -1.f, j = (hf(strand, side, 5) - .5f)*.06f;
        Vec3 B(xc + s*.08f*w, y0 - .10f*h, -.40f*rad + lift), Mi(xc + s*(.26f + j)*w, y0 + .50f*h, .22f*rad + lift), T(xc + s*(.40f + j)*w, y0 + 1.12f*h, -.30f*rad + lift);
        int id = strand*2 + side;
        Swatch::TubeShade sh = [&](float sl, float ac, Swatch::Px& q, float& dh) { yarnShade(y, id, rad, sl, ac, q, dh); q.k = k; };
        sw.tube({ B, Mi, T }, rad, .78f, sh, id);
    }
}
Swatch knitSwatch(int cols, int rows, float w, float h, float rad, const Yarn& y, float texel) {
    Swatch sw; sw.begin(cols*w, rows*h, texel, y.col[0]*.45f, -1.2f*rad, .95f);
    for (int j = 0; j < rows; ++j) for (int i = 0; i < cols; ++i) {
        int st = j*cols + i + 1; float jx = (hf(i, j, y.seed) - .5f)*.05f*w, jy = (hf(i, j, y.seed + 1) - .5f)*.05f*h;
        knitV(sw, y, (i + .5f)*w + jx, j*h + jy, w*(.97f + .06f*hf(i, j, y.seed + 2)), h, rad, 0, st, 0);
    }
    fuzzOver(sw, y, rad, (int)(cols*rows*y.fuzz*2.2f));
    sw.finish(rad*1.6f); return sw;
}
Swatch ribSwatch(int repeats, int knit, int purl, int rows, float w, float h, float rad, const Yarn& y, float texel) {
    const float pw = .48f*w; float rep = knit*w + purl*pw;          // relaxed rib: the purl wales sink and close up between the knit ones
    Swatch sw; sw.begin(repeats*rep, rows*h, texel, y.col[0]*.40f, -1.5f*rad, .95f);
    for (int r = 0; r < repeats; ++r) {
        float x = r*rep;
        for (int c = 0; c < knit + purl; ++c) {
            bool isK = c < knit; float cw = isK ? w : pw, xc = x + cw*.5f;
            for (int j = 0; j < rows; ++j) {
                int st = (r*(knit + purl) + c)*rows + j + 1;
                if (isK) knitV(sw, y, xc, j*h, cw, h, rad, .35f*rad, st, 0);
                else {   // a purl bump: the head of the loop, across the column, sunk between the knit wales
                    Swatch::TubeShade sh = [&](float sl, float ac, Swatch::Px& q, float& dh) { yarnShade(y, st + 50000, rad, sl, ac, q, dh); q.k = 1; };
                    float yc = j*h + .5f*h;
                    sw.tube({ Vec3(xc - .62f*cw, yc + .16f*h, -.95f*rad), Vec3(xc, yc - .10f*h, -.55f*rad), Vec3(xc + .62f*cw, yc + .16f*h, -.95f*rad) }, rad*.92f, .8f, sh);
                }
            }
            x += cw;
        }
    }
    fuzzOver(sw, y, rad, (int)(repeats*(knit + purl)*rows*y.fuzz*2.f));
    sw.finish(rad*1.8f); return sw;
}

// ------------------------------------------------------------- weaves ---
Swatch twillSwatch(int ends, int picks, float wp, float fp, int over, int under, float slub, int seed, float texel) {
    const int per = over + under; ends = std::max(per, ends/per*per); picks = std::max(per, picks/per*per);
    Swatch sw; float Lx = ends*wp, Ly = picks*fp; sw.begin(Lx, Ly, texel, Vec3(.30f,.30f,.30f), -.9f*fp, .95f);
    auto warpOver = [&](int i, int j) { return wrapi(j - i, per) < over; };
    const float rw = .56f*wp, rf = .52f*fp, za = .42f*std::min(rw, rf);
    // weft (the filling): along x, over where the warp goes under
    for (int j = 0; j < picks; ++j) {
        std::vector<Vec3> p; float yc = (j + .5f)*fp + (hf(j, 0, seed + 3) - .5f)*.08f*fp;
        for (int i = -1; i <= ends + 1; ++i) p.push_back(Vec3((i + .5f)*wp, yc, warpOver(i, j) ? -za : za*.85f));
        int id = 100000 + j;
        Swatch::TubeShade sh = [&](float s, float ac, Swatch::Px& q, float& dh) {
            float tone = .92f + .10f*hf(id, (int)std::floor(s/(fp*3.f)), seed) + .04f*std::cos(ac*3.f); q.c = Vec3(1,1,1)*tone; q.r = .80f; q.k = 0;
            float tw = std::fabs(fr(s/(fp*.9f) - ac*.35f) - .5f); dh -= .10f*rf*sst(.18f, .05f, tw); };
        sw.tube(p, rf, .55f, sh, id);
    }
    // warp (the ends): along y, slubby - each end swells and thins along its length
    for (int i = 0; i < ends; ++i) {
        std::vector<Vec3> p; float xc = (i + .5f)*wp + (hf(i, 1, seed + 4) - .5f)*.06f*wp;
        for (int j = -1; j <= picks + 1; ++j) p.push_back(Vec3(xc, (j + .5f)*fp, warpOver(i, j) ? za : -za));
        int id = i + 1; float tone0 = .90f + .16f*hf(i, 2, seed);
        Swatch::TubeShade sh = [&](float s, float ac, Swatch::Px& q, float& dh) {
            float sw_ = wobble(s, Ly, seed*977 + i);                      // slub: thicker and paler in places
            float tone = tone0 + slub*.10f*sw_ + .05f*hf(id, (int)std::floor(s/(wp*2.5f)), seed + 9);
            q.c = Vec3(1,1,1)*tone; q.r = .78f; q.k = 1; dh += slub*.18f*rw*sw_;
            float tw = std::fabs(fr(s/(wp*1.1f) + ac*.40f) - .5f); dh -= .10f*rw*sst(.18f, .05f, tw); };
        sw.tube(p, rw, .58f, sh, id);
    }
    sw.finish(1.2f*std::max(wp, fp)); return sw;
}
Swatch plainSwatch(int ends, int picks, float wp, float fp, float slub, int seed, float texel) { return twillSwatch(ends, picks, wp, fp, 1, 1, slub, seed, texel); }

// ---------------------------------------------------- leather and skin ---
Swatch leatherSwatch(float L, float cell, float depth, int seed, float texel) {
    Swatch sw; sw.begin(L, L, texel, Vec3(1,1,1), 0, .5f);
    int cells = std::max(4, (int)std::lround(L/cell)), big = std::max(2, cells/4);
    sw.field([&](float x, float y, Swatch::Px& q) {
        float u = x/L, v = y/L, d1, d2, id, e1, e2, eid;
        cellTile(u + .015f*fbmTile(u, v, 6, 2, (float)seed), v + .015f*fbmTile(u, v, 6, 2, seed + 4.f), cells, seed, d1, d2, id);
        cellTile(u, v, big, seed + 3, e1, e2, eid);
        float groove = 1 - sst(0.f, .16f, d2 - d1), pebble = sst(0.f, .5f, e2 - e1);
        float wr = 1 - sst(0.f, .035f, std::fabs(fbmTile(u, v, 5, 3, seed + 9.f)));     // the hide's fine wrinkles
        float pore = 0; { float p1, p2, pid; cellTile(u, v, cells*2, seed + 17, p1, p2, pid); pore = pid > .55f ? 1 - sst(.05f, .13f, p1) : 0; }
        q.h = depth*(-.55f*groove + .35f*pebble*(1 - groove) - .65f*wr - .45f*pore + .12f*(id - .5f));
        q.c = Vec3(1,1,1)*(1 - .10f*groove - .12f*pore - .08f*wr + .04f*(id - .5f)); q.r = .50f + .16f*groove + .12f*pore; q.k = saturate(groove + wr*.8f + pore);
    });
    sw.finish(cell*1.2f); return sw;
}
Swatch suedeSwatch(float L, float fibre, float depth, int seed, float texel) {
    Swatch sw; sw.begin(L, L, texel, Vec3(1,1,1), 0, .95f);
    int cells = std::max(8, (int)std::lround(L/fibre)), patch = std::max(2, (int)std::lround(L/.004f));
    sw.field([&](float x, float y, Swatch::Px& q) {
        float u = x/L, v = y/L;
        float nap = fbmTile(u, v, cells, 3, (float)seed), tuft = worleyTile(u, v, cells/2, seed + 3.f), brush = fbmTile(u, v, patch, 3, seed + 7.f);
        q.h = depth*(.55f*nap + .45f*sst(0.f, .4f, tuft));
        q.c = Vec3(1,1,1)*(1 + .10f*brush + .06f*nap); q.r = .92f + .05f*nap; q.k = saturate(.5f + brush);
    });
    sw.finish(fibre*2.f); return sw;
}
Swatch skinSwatch(float L, float pore, float depth, int seed, float texel) {
    Swatch sw; sw.begin(L, L, texel, Vec3(1,1,1), 0, .5f);
    int cells = std::max(4, (int)std::lround(L/(pore*1.4f))), pc = std::max(4, (int)std::lround(L/pore));
    sw.field([&](float x, float y, Swatch::Px& q) {
        float u = x/L, v = y/L, d1, d2, id, p1, p2, pid;
        float wu = .02f*fbmTile(u, v, 5, 2, (float)seed), wv = .02f*fbmTile(u, v, 5, 2, seed + 3.f);
        cellTile(u + wu, v + wv, cells, seed, d1, d2, id);
        cellTile(u, v, pc, seed + 11, p1, p2, pid);
        float furrow = 1 - sst(0.f, .10f, d2 - d1);                                       // the polygons of the skin's surface
        float hole = pid > .25f ? 1 - sst(.04f, .11f, p1) : 0;                             // a pore at most cell centres
        float fine = fbmTile(u, v, cells*2, 2, seed + 7.f);
        q.h = depth*(-.55f*furrow - 1.0f*hole + .25f*fine + .15f*(id - .5f));
        q.c = Vec3(1,1,1)*(1 - .05f*furrow - .10f*hole); q.r = .42f + .10f*furrow + .08f*hole; q.k = hole;
    });
    sw.finish(pore*.8f); return sw;
}
