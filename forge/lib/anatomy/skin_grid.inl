// skin_grid.inl - a field kept in a box of samples, and the three things fat
// needs from it: true distances, filled hollows, softened edges. Part of skin.h.
struct Grid {
    Vec3 lo; float h = 0; int nx = 0, ny = 0, nz = 0; int middle = 0; std::vector<float> d;      // middle: the column of samples that lies on x = 0, if the grid begins just beyond it; 0: none
    void size(const Vec3& a, const Vec3& b, float step) { lo = a; h = step; nx = (int)std::ceil((b.x-a.x)/h)+1; ny = (int)std::ceil((b.y-a.y)/h)+1; nz = (int)std::ceil((b.z-a.z)/h)+1; d.assign((size_t)nx*ny*nz, 1.f); }
    size_t id(int x, int y, int z) const { return ((size_t)z*ny + y)*nx + x; }
    Vec3 p(int x, int y, int z) const { return lo + Vec3(x*h, y*h, z*h); }
    // Metres from the nearest wall of the box, negative outside.
    float room(const Vec3& q) const { const Vec3 a = q - lo, b = lo + Vec3((nx-1)*h, (ny-1)*h, (nz-1)*h) - q; return std::min(std::min(std::min(a.x,a.y),a.z), std::min(std::min(b.x,b.y),b.z)); }
    float at(const Vec3& q) const {
        const float X = clampf((q.x-lo.x)/h, 0, nx-1.001f), Y = clampf((q.y-lo.y)/h, 0, ny-1.001f), Z = clampf((q.z-lo.z)/h, 0, nz-1.001f);
        const int x = (int)X, y = (int)Y, z = (int)Z; const float a = X-x, b = Y-y, c = Z-z; const float* g = &d[id(x,y,z)]; const size_t sy = nx, sz = (size_t)nx*ny;
        return lerpf(lerpf(lerpf(g[0],g[1],a), lerpf(g[sy],g[sy+1],a), b), lerpf(lerpf(g[sz],g[sz+1],a), lerpf(g[sz+sy],g[sz+sy+1],a), b), c);
    }
    void each(const std::function<void(size_t, const Vec3&)>& f) const { forge::parallelFor(nz, [&](int z) { for (int y = 0; y < ny; ++y) for (int x = 0; x < nx; ++x) f(id(x,y,z), p(x,y,z)); }); }
};
struct Item { Field f; Vec3 lo, hi; };                   // a form in the space of a grid, with its box

// Union of the items. Bricks no item comes near stay "far outside".
inline void fill(Grid& g, const std::vector<Item>& items, float k) {
    const int B = g.h > .003f ? 4 : 8, bz = (g.nz+B-1)/B, by = (g.ny+B-1)/B, bx = (g.nx+B-1)/B; const float far_ = g.h*8, half = .5f*std::sqrt(3.f)*g.h*(B-1);
    forge::parallelFor(bz*by, [&](int job) {
        const int Z = job/by*B, Y = job%by*B; std::vector<const Item*> near_;
        for (int X = 0; X < bx*B; X += B) {
            const Vec3 a = g.p(X,Y,Z), b = a + Vec3(1,1,1)*(g.h*(B-1)); near_.clear();
            for (const Item& i : items) if (length(maxV(maxV(i.lo-b, a-i.hi), Vec3(0,0,0))) < 2*g.h + k) near_.push_back(&i);
            // what lies much farther from the middle of the brick than the nearest form cannot be felt in it; half as much again, for the forms are not true distances
            if (near_.size() > 2) { const Vec3 m = (a+b)*.5f; float D = 1e9f; std::vector<float> v(near_.size()); for (size_t i = 0; i < near_.size(); ++i) { const Item& q = *near_[i]; const float o = length(maxV(maxV(q.lo-m, m-q.hi), Vec3(0,0,0))); v[i] = std::max(o, q.f(m)); if (v[i] != v[i]) v[i] = -1; D = std::min(D, v[i]); } size_t n = 0; for (size_t i = 0; i < near_.size(); ++i) if (v[i] <= D + 3*half + 2*k) near_[n++] = near_[i]; near_.resize(n);
                if (D < -1.8f*half - k) { for (int z = Z; z < std::min(Z+B, g.nz); ++z) for (int y = Y; y < std::min(Y+B, g.ny); ++y) for (int x = X; x < std::min(X+B, g.nx); ++x) g.d[g.id(x,y,z)] = D; continue; } }
            for (int z = Z; z < std::min(Z+B, g.nz); ++z) for (int y = Y; y < std::min(Y+B, g.ny); ++y) for (int x = X; x < std::min(X+B, g.nx); ++x) {
                const Vec3 p = g.p(x,y,z); float d = far_;
                for (const Item* i : near_) { const float o = length(maxV(maxV(i->lo-p, p-i->hi), Vec3(0,0,0))); if (o > d + k || o > far_) continue; const float v = i->f(p); if (v == v) d = smin(d, v, k); }
                g.d[g.id(x,y,z)] = d;
            }
        } });
}
// Replaces the samples by the true distance to their own zero surface (fast
// sweeping: the crossing cells are fixed, eight passes carry it outwards).
inline void redistance(Grid& g, int reach = 2) {
    const float h = g.h, big = 1e3f; const int nx = g.nx, ny = g.ny, nz = g.nz; const size_t S[3] = { 1, (size_t)nx, (size_t)nx*ny };
    std::vector<float> o(g.d.size(), big); std::vector<uint8_t> fix(g.d.size(), 0);
    forge::parallelFor(nz, [&](int z) { for (int y = 0; y < ny; ++y) for (int x = 0; x < nx; ++x) {
        const size_t i = g.id(x,y,z); const float f = g.d[i]; const int c[3] = {x,y,z}, n[3] = {nx,ny,nz}; float s = 0;
        for (int a = 0; a < 3; ++a) { float t = 2; if (c[a] > 0) { const float q = g.d[i-S[a]]; if ((q < 0) != (f < 0)) t = std::min(t, f/(f-q)); } if (c[a]+1 < n[a]) { const float q = g.d[i+S[a]]; if ((q < 0) != (f < 0)) t = std::min(t, f/(f-q)); } if (t < 1.5f) s += 1/sq(std::max(t, 1e-3f)); }
        if (s > 0) { o[i] = h/std::sqrt(s); fix[i] = 1; } } });
    // only bricks within two of the surface are worth a sweep; the rest stay "far"
    const int B = 8, nn[3] = { (nx+B-1)/B, (ny+B-1)/B, (nz+B-1)/B }; auto at = [&](int x, int y, int z) { return ((size_t)z*nn[1]+y)*nn[0]+x; }; std::vector<uint8_t> on(at(0,0,nn[2]), 0), use = on;
    for (int z = 0; z < nz; ++z) for (int y = 0; y < ny; ++y) for (int x = 0; x < nx; ++x) if (fix[g.id(x,y,z)]) on[at(x/B,y/B,z/B)] = 1;
    for (int z = 0; z < nn[2]; ++z) for (int y = 0; y < nn[1]; ++y) for (int x = 0; x < nn[0]; ++x) if (on[at(x,y,z)]) for (int k = std::max(0,z-reach); k <= std::min(nn[2]-1,z+reach); ++k) for (int j = std::max(0,y-reach); j <= std::min(nn[1]-1,y+reach); ++j) for (int i = std::max(0,x-reach); i <= std::min(nn[0]-1,x+reach); ++i) use[at(i,j,k)] = 1;
    std::vector<std::vector<std::array<int,3>>> plane;
    for (int pass = 0; pass < 8; ++pass) {
        const int sx = pass&1 ? -1 : 1, sy = pass&2 ? -1 : 1, sz = pass&4 ? -1 : 1; plane.assign(nn[0]+nn[1]+nn[2], {});
        for (int z = 0; z < nn[2]; ++z) for (int y = 0; y < nn[1]; ++y) for (int x = 0; x < nn[0]; ++x) if (use[at(x,y,z)]) plane[(sx > 0 ? x : nn[0]-1-x) + (sy > 0 ? y : nn[1]-1-y) + (sz > 0 ? z : nn[2]-1-z)].push_back({x,y,z});
        auto brick = [&](const std::array<int,3>& q) {
            const int x0 = q[0]*B, y0 = q[1]*B, z0 = q[2]*B, x1 = std::min(nx,x0+B)-1, y1 = std::min(ny,y0+B)-1, z1 = std::min(nz,z0+B)-1;
            for (int z = sz > 0 ? z0 : z1; z >= z0 && z <= z1; z += sz) for (int y = sy > 0 ? y0 : y1; y >= y0 && y <= y1; y += sy) for (int x = sx > 0 ? x0 : x1; x >= x0 && x <= x1; x += sx) {
                const size_t i = g.id(x,y,z); if (fix[i]) continue;
                float a = std::min(x ? o[i-1] : big, x+1 < nx ? o[i+1] : big), b = std::min(y ? o[i-S[1]] : big, y+1 < ny ? o[i+S[1]] : big), c = std::min(z ? o[i-S[2]] : big, z+1 < nz ? o[i+S[2]] : big);
                if (a > b) std::swap(a,b); if (b > c) std::swap(b,c); if (a > b) std::swap(a,b); if (a >= o[i]) continue;
                float u = a + h; if (u > b) { u = .5f*(a+b+std::sqrt(std::max(0.f, 2*h*h - sq(a-b)))); if (u > c) { const float q = a+b+c; u = (q + std::sqrt(std::max(0.f, q*q - 3*(a*a+b*b+c*c-h*h))))/3; } }
                if (u < o[i]) o[i] = u;
            } };
        for (auto& l : plane) if (!l.empty()) for (auto& q : l) brick(q);
    }
    const float far_ = reach*B*h; for (float& q : o) q = std::min(q, far_);
    for (size_t i = 0; i < o.size(); ++i) g.d[i] = g.d[i] < 0 ? -o[i] : o[i];
}
// Everything the outside air cannot reach becomes inside. Air enters by the
// walls of the box, but not by those named in `shut` (1 -x, 2 +x, 4 -y, 8 +y,
// 16 -z, 32 +z), where a limb is cut and its hollow core lies open.
inline void solid(Grid& g, int shut) {
    std::vector<uint8_t> air(g.d.size(), 0); std::vector<size_t> q; const int nx = g.nx, ny = g.ny, nz = g.nz; const size_t S[3] = { 1, (size_t)nx, (size_t)nx*ny };
    auto go = [&](size_t i) { if (!air[i] && g.d[i] >= 0) { air[i] = 1; q.push_back(i); } };
    for (int z = 0; z < nz; ++z) for (int y = 0; y < ny; ++y) for (int x = 0; x < nx; ++x) if ((!x && !(shut&1)) || (x == nx-1 && !(shut&2)) || (!y && !(shut&4)) || (y == ny-1 && !(shut&8)) || (!z && !(shut&16)) || (z == nz-1 && !(shut&32))) go(g.id(x,y,z));
    while (!q.empty()) { const size_t i = q.back(); q.pop_back(); const int x = (int)(i%nx), y = (int)(i/nx%ny), z = (int)(i/S[2]); if (x) go(i-1); if (x+1 < nx) go(i+1); if (y) go(i-S[1]); if (y+1 < ny) go(i+S[1]); if (z) go(i-S[2]); if (z+1 < nz) go(i+S[2]); }
    for (size_t i = 0; i < air.size(); ++i) if (!air[i] && g.d[i] >= 0) g.d[i] = -g.h*2;
}
// Fills every hollow narrower than twice `c`: what loose tissue does between
// two muscles. `keep`: the share of the old groove that stays to be seen.
inline void closeUp(Grid& g, const std::function<float(const Vec3&)>& c, const std::function<float(const Vec3&)>& keep, int shut, int reach = 2) {
    const float most = .9f*reach*8*g.h;                                  // farther than this the grid knows nothing
    redistance(g, reach); Grid a = g; a.each([&](size_t i, const Vec3& p) { a.d[i] -= std::min(most, c(p)); });
    solid(a, shut); redistance(a, reach);
    g.each([&](size_t i, const Vec3& p) { const float r = std::min(most, c(p)), full = a.d[i] + r; g.d[i] = full + keep(p)*clampf(g.d[i]-full, 0, std::min(r, .006f)); });
}
// One, two, one along every axis, `times` over: a blur of .7 cells times the root of `times`.
inline void soften(Grid& g, int times);
// The same without the shrinking of what is round: twice the soft one less the twice softened.
inline Grid veilOf(const Grid& g, int times) { Grid a = g; soften(a, times); Grid b = a; soften(b, times); for (size_t i = 0; i < a.d.size(); ++i) a.d[i] = 2*a.d[i]-b.d[i]; return a; }
inline void soften(Grid& g, int times) {
    const int nx = g.nx, ny = g.ny, nz = g.nz, mid = g.middle; const size_t sz = (size_t)nx*ny;
    auto line = [times,nx](float* q, size_t step, int n) {              // rows of nx samples, blurred along `step`
        std::vector<float> was(nx), now(nx);
        for (int t = 0; t < times; ++t) { std::copy(q, q+nx, was.begin()); for (int k = 1; k+1 < n; ++k) { float* r = q + k*step, *up = r + step; for (int x = 0; x < nx; ++x) { now[x] = r[x]; r[x] = .25f*was[x] + .5f*r[x] + .25f*up[x]; } was.swap(now); } } };
    forge::parallelFor(nz, [&](int z) { float* q = &g.d[z*sz];
        for (int y = 0; y < ny; ++y) for (int t = 0; t < times; ++t) { float* r = q + y*nx; float was = r[0]; for (int x = 1; x+1 < nx; ++x) { const float now = r[x]; r[x] = .25f*was + .5f*now + .25f*r[x+1]; was = now; } for (int k = 1; k <= mid; ++k) r[mid-k] = r[mid+k]; }      // the other half is the mirror image: no crease down the middle
        line(q, nx, ny); });
    forge::parallelFor(ny, [&](int y) { line(&g.d[(size_t)y*nx], sz, nz); });
}
