// maps_scan.inl - a flat picture laid over a body without an unwrap, seams or a visible repeat.
// Part of maps.h. The picture is thrown from three sides and mixed by the normal; on each side the
// plane is cut into triangles, every corner takes its own piece of the picture, turned its own way.
struct Plane { Vec3 a, b; };                                 // directions of the two axes of the picture in space
template <class T, class Read> inline T scattered(const Vec3& p, const Vec3& n, float cell, int salt, Read read) {
    T sum{}; float all = 0; const Vec3 w(std::pow(std::fabs(n.x), 6.f), std::pow(std::fabs(n.y), 6.f), std::pow(std::fabs(n.z), 6.f)); const float ws = w.x + w.y + w.z;
    for (int side = 0; side < 3; ++side) {
        const float ww = (side == 0 ? w.x : side == 1 ? w.y : w.z)/ws; if (ww < .03f) continue;
        const Plane k = side == 0 ? Plane{ Vec3(0,0,1), Vec3(0,1,0) } : side == 1 ? Plane{ Vec3(1,0,0), Vec3(0,0,1) } : Plane{ Vec3(1,0,0), Vec3(0,1,0) };
        const float u = dot(p, k.a), v = dot(p, k.b), s = (u - v*.57735f)/cell, t = v*1.1547f/cell; const int i = (int)std::floor(s), j = (int)std::floor(t); const float fs = s - i, ft = t - j; const bool up = fs + ft > 1;
        const int ci[3] = { up ? i+1 : i, i+1, i }, cj[3] = { up ? j+1 : j, j, j+1 }; const float bw[3] = { up ? fs+ft-1 : 1-fs-ft, up ? 1-ft : fs, up ? 1-fs : ft };
        float bs = 0; for (float b : bw) bs += b*b*b*b;
        for (int c = 0; c < 3; ++c) {
            const float g = ww*bw[c]*bw[c]*bw[c]*bw[c]/bs; if (g < .004f) continue; const uint32_t h = hsh(ci[c] + 1000*side, cj[c], salt); const float turn = rnd(h,0)*2*kPi, co = std::cos(turn), si = std::sin(turn);
            const float cv = cj[c]*cell/1.1547f, cu = ci[c]*cell + cv*.57735f, du = u - cu, dv = v - cv; const Plane q{ k.a*co + k.b*si, k.b*co - k.a*si };
            sum = sum + read(du*co + dv*si, dv*co - du*si, h, q)*g; all += g; }
    }
    return sum*(1/std::max(all, 1e-6f));
}
inline Vec3 pick(const pm::PngImage& m, float u, float v) {      // u, v in pixels, wraps
    u -= .5f; v -= .5f; const int i = (int)std::floor(u), j = (int)std::floor(v); const float fu = u - i, fv = v - j;
    auto g = [&](int a, int b) { a = ((a % m.width) + m.width) % m.width; b = ((b % m.height) + m.height) % m.height; const uint8_t* q = &m.rgba[((size_t)b*m.width + a)*4]; return Vec3(q[0]/255.f, q[1]/255.f, q[2]/255.f); };
    return lerp(lerp(g(i,j), g(i+1,j), fu), lerp(g(i,j+1), g(i+1,j+1), fu), fv);
}
// The scanned piece of skin of assets/character/skin. Its size in life is not written anywhere;
// 46 mm was chosen by comparing its net of lines with the .5 to 1 mm net of a forearm.
struct Scan {
    pm::PngImage colour, normal; Vec3 mean; static constexpr float kSize = 46*mm;
    bool load() {
        std::string e; const std::string d = root() + "assets/character/skin/human_skin_5_"; if (!pm::loadPng(d + "diffuse.png", colour, e) || !pm::loadPng(d + "normalgl.png", normal, e)) { printf("[maps] scan: %s\n", e.c_str()); return false; }
        double s[3] = {}; const size_t n = colour.rgba.size()/4; for (size_t i = 0; i < n; ++i) for (int k = 0; k < 3; ++k) s[k] += colour.rgba[i*4+k]; mean = Vec3((float)(s[0]/n/255), (float)(s[1]/n/255), (float)(s[2]/n/255)); return true;
    }
    // Slope of the relief in space, and how the colour departs from its mean (a factor).
    Vec3 slope(const Vec3& p, const Vec3& n, float size) const { const float k = normal.width/size; return scattered<Vec3>(p, n, size*.22f, 5, [&](float u, float v, uint32_t h, const Plane& q) { const Vec3 t = pick(normal, u*k + rnd(h,1)*normal.width, rnd(h,2)*normal.height - v*k); const float z = std::max(.2f, t.z*2-1); return q.a*(-(t.x*2-1)/z) + q.b*(-(t.y*2-1)/z); }); }
    Vec3 tint(const Vec3& p, const Vec3& n, float size) const { const float k = colour.width/size; const Vec3 c = scattered<Vec3>(p, n, size*.22f, 5, [&](float u, float v, uint32_t h, const Plane&) { return pick(colour, u*k + rnd(h,1)*colour.width, rnd(h,2)*colour.height - v*k); }); return Vec3(c.x/mean.x, c.y/mean.y, c.z/mean.z); }
};
