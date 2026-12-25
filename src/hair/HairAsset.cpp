#include "HairAsset.h"
#include <atomic>
#include <cstdio>
#include <thread>

namespace pm {

namespace {
constexpr uint32_t kMagic = 0x52494148u, kVersion = 1;       // "HAIR"

struct File {
    FILE* f = nullptr; bool ok = true;
    File(const std::string& p, const char* mode) { if (fopen_s(&f, p.c_str(), mode)) f = nullptr; ok = f != nullptr; }
    ~File() { if (f) fclose(f); }
    template <class T> void put(const std::vector<T>& v) { const uint32_t n = (uint32_t)v.size(); ok = ok && fwrite(&n, 4, 1, f) == 1 && (!n || fwrite(v.data(), sizeof(T), n, f) == n); }
    template <class T> void get(std::vector<T>& v, uint32_t most) { uint32_t n = 0; ok = ok && fread(&n, 4, 1, f) == 1 && n <= most; if (!ok) return; v.resize(n); ok = !n || fread(v.data(), sizeof(T), n, f) == n; }
    void put(const void* p, size_t n) { ok = ok && fwrite(p, 1, n, f) == n; }
    void get(void* p, size_t n) { ok = ok && fread(p, 1, n, f) == n; }
};

// Nearest point of a triangle (Ericson, Real-Time Collision Detection), as shares.
Vec3 nearest(const Vec3& p, const Vec3& a, const Vec3& b, const Vec3& c, float& v, float& w) {
    const Vec3 ab = b - a, ac = c - a, ap = p - a; const float d1 = dot(ab, ap), d2 = dot(ac, ap);
    v = w = 0; if (d1 <= 0 && d2 <= 0) return a;
    const Vec3 bp = p - b; const float d3 = dot(ab, bp), d4 = dot(ac, bp); if (d3 >= 0 && d4 <= d3) { v = 1; return b; }
    const float vc = d1*d4 - d3*d2; if (vc <= 0 && d1 >= 0 && d3 <= 0) { v = d1/std::max(d1 - d3, 1e-20f); return a + ab*v; }
    const Vec3 cp = p - c; const float d5 = dot(ab, cp), d6 = dot(ac, cp); if (d6 >= 0 && d5 <= d6) { w = 1; return c; }
    const float vb = d5*d2 - d1*d6; if (vb <= 0 && d2 >= 0 && d6 <= 0) { w = d2/std::max(d2 - d6, 1e-20f); return a + ac*w; }
    const float va = d3*d6 - d5*d4; if (va <= 0 && d4 - d3 >= 0 && d5 - d6 >= 0) { w = (d4 - d3)/std::max((d4 - d3) + (d5 - d6), 1e-20f); v = 1 - w; return b + (c - b)*w; }
    const float s = 1/std::max(va + vb + vc, 1e-20f); v = vb*s; w = vc*s; return a + ab*v + ac*w;
}
} // namespace

float HairSolid::at(const Vec3& p) const {
    const Vec3 q = (p - lo)*(1/cell);
    if (d.empty() || q.x < 0 || q.y < 0 || q.z < 0 || q.x >= n[0] - 1.001f || q.y >= n[1] - 1.001f || q.z >= n[2] - 1.001f) return 1;
    const int x = (int)q.x, y = (int)q.y, z = (int)q.z; const float fx = q.x - x, fy = q.y - y, fz = q.z - z;
    auto g = [&](int a, int b, int c) { return d[(size_t)(x + a) + (size_t)n[0]*((size_t)(y + b) + (size_t)n[1]*(size_t)(z + c))]; };
    auto row = [&](int b, int c) { return lerpf(g(0, b, c), g(1, b, c), fx); };
    return lerpf(lerpf(row(0, 0), row(1, 0), fy), lerpf(row(0, 1), row(1, 1), fy), fz);
}
Vec3 HairSolid::out(const Vec3& p) const {
    const float e = cell*.5f;
    const Vec3 g(at(p + Vec3(e,0,0)) - at(p - Vec3(e,0,0)), at(p + Vec3(0,e,0)) - at(p - Vec3(0,e,0)), at(p + Vec3(0,0,e)) - at(p - Vec3(0,0,e)));
    const float l = length(g); return l > 1e-9f ? g*(1/l) : Vec3(0,1,0);
}

HairSolid makeHairSolid(const HairSkin& s, const Vec3& o, const Vec3& lo, const Vec3& hi, float cell, float yLow, float yHigh) {
    HairSolid g; g.lo = lo - o; g.cell = cell;
    const Vec3 e = hi - lo; g.n[0] = (int)std::ceil(e.x/cell) + 1; g.n[1] = (int)std::ceil(e.y/cell) + 1; g.n[2] = (int)std::ceil(e.z/cell) + 1;
    g.d.assign((size_t)g.n[0]*g.n[1]*g.n[2], 1.f);
    struct T { Vec3 c; float r; uint32_t i; }; std::vector<T> near_;
    for (uint32_t t = 0; t*3 + 2 < s.tri.size(); ++t) {
        const Vec3 &a = s.p[s.tri[t*3]], &b = s.p[s.tri[t*3 + 1]], &c = s.p[s.tri[t*3 + 2]]; const Vec3 m = (a + b + c)*(1/3.f);
        if (m.y < yLow || m.y > yHigh) continue;
        near_.push_back({ m, std::sqrt(std::max(lengthSq(a - m), std::max(lengthSq(b - m), lengthSq(c - m)))), t });
    }
    std::atomic<int> next{ 0 }; std::vector<std::thread> pool; const unsigned many = std::max(1u, std::min(11u, std::thread::hardware_concurrency()/2));
    for (unsigned k = 0; k < many; ++k) pool.emplace_back([&] {
        for (int z; (z = next++) < g.n[2];) for (int y = 0; y < g.n[1]; ++y) { float last = 1;
            for (int x = 0; x < g.n[0]; ++x) {
                const Vec3 p = lo + Vec3((float)x, (float)y, (float)z)*cell; float best = std::min(1.f, last + cell*1.01f), sign = 1;
                for (const T& t : near_) {
                    const Vec3 q = p - t.c; const float reach = best + t.r; if (lengthSq(q) > reach*reach) continue;
                    const uint32_t *i = &s.tri[t.i*3]; float v, w; const Vec3 c = nearest(p, s.p[i[0]], s.p[i[1]], s.p[i[2]], v, w); const float l = length(p - c);
                    if (l <= best) { best = l; const Vec3 n = s.n[i[0]]*(1 - v - w) + s.n[i[1]]*v + s.n[i[2]]*w; sign = dot(p - c, n) < 0 ? -1.f : 1.f; }
                }
                last = best; g.d[(size_t)x + (size_t)g.n[0]*((size_t)y + (size_t)g.n[1]*(size_t)z)] = best*sign;
            } }
    });
    for (auto& t : pool) t.join();
    return g;
}

void HairAsset::layOn(const HairSkin& s) {
    const Vec3 h = s.head, c = s.chest;
    head  = makeHairSolid(s, h, h + Vec3(-.125f, -.165f, -.155f), h + Vec3(.125f, .245f, .165f), .006f, h.y - .20f, 9);
    trunk = makeHairSolid(s, c, Vec3(-.27f, c.y - .16f, -.17f), Vec3(.27f, h.y - .03f, .18f), .009f, c.y - .20f, h.y + .03f);
    for (size_t i = 0; i < strand.size(); ++i) { const Vec3 p = s.at(strandRoot[i]) - h; strand[i].root[0] = p.x; strand[i].root[1] = p.y; strand[i].root[2] = p.z; }
    for (size_t g = 0; g < seg.size(); ++g) {
        HairF4* r = &rest[g*kHairPoints]; const Vec3 go = s.at(guideRoot[g]) - h - Vec3(r[0].x, r[0].y, r[0].z);
        if (lengthSq(go) < 1e-10f) continue;
        for (int i = 0; i < kHairPoints; ++i) {
            Vec3 p = Vec3(r[i].x, r[i].y, r[i].z) + go;
            if (i > 0) { const float d = head.at(p), want = std::max(.0015f, r[i].w*.8f); if (d < want) p = p + head.out(p)*(want - d); }
            r[i].x = p.x; r[i].y = p.y; r[i].z = p.z;
        }
    }
}

bool HairAsset::save(const std::string& path) const {
    File f(path, "wb"); if (!f.ok) return false;
    const uint32_t h[3] = { kMagic, kVersion, (uint32_t)kHairPoints }; f.put(h, sizeof h);
    f.put(std::vector<char>(name.begin(), name.end())); f.put(guideRoot); f.put(strandRoot); f.put(rest); f.put(aim); f.put(seg); f.put(phase); f.put(strand);
    for (const HairSolid* s : { &head, &trunk }) { f.put(&s->lo, 12); f.put(&s->cell, 4); f.put(s->n, 12); f.put(s->d); }
    return f.ok;
}
bool HairAsset::load(const std::string& path, std::string& error) {
    *this = HairAsset(); File f(path, "rb"); if (!f.ok) { error = "hair: " + path + " is missing"; return false; }
    uint32_t h[3] = {}; f.get(h, sizeof h); if (!f.ok || h[0] != kMagic || h[1] != kVersion || h[2] != (uint32_t)kHairPoints) { error = "hair: " + path + " is from another build"; return false; }
    std::vector<char> nm; f.get(nm, 256); name.assign(nm.begin(), nm.end());
    f.get(guideRoot, 60000); f.get(strandRoot, 1000000); f.get(rest, 1000000); f.get(aim, 1000000); f.get(seg, 60000); f.get(phase, 60000); f.get(strand, 1000000);
    for (HairSolid* s : { &head, &trunk }) { f.get(&s->lo, 12); f.get(&s->cell, 4); f.get(s->n, 12); f.get(s->d, 4000000); if (f.ok && s->d.size() != (size_t)s->n[0]*s->n[1]*s->n[2]) f.ok = false; }
    const size_t g = seg.size();
    bool ok = f.ok && guideRoot.size() == g && phase.size() == g && rest.size() == g*kHairPoints && aim.size() == rest.size() && strandRoot.size() == strand.size();
    for (const HairStrand& s : strand) for (uint16_t k : s.guide) if (k >= g) ok = false;
    if (!ok) { error = "hair: " + path + " is damaged"; *this = HairAsset(); }
    return ok;
}

} // namespace pm
