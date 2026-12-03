// draft.cpp - see draft.h.
#include "draft.h"
#include <direct.h>

namespace {
const uint32_t kMagic = 0x46524446u, kVersion = 1u;    // 'FDRF'
struct Out {
    std::vector<uint8_t> b;
    void raw(const void* p, size_t n) { const uint8_t* c = (const uint8_t*)p; b.insert(b.end(), c, c + n); }
    void u32(uint32_t v) { raw(&v, 4); }
    void f32(float v) { raw(&v, 4); }
    void str(const std::string& s) { u32((uint32_t)s.size()); raw(s.data(), s.size()); }
    void v3(const Vec3& v) { f32(v.x); f32(v.y); f32(v.z); }
    void mesh(const DMesh& m) { u32((uint32_t)m.v.size()); u32((uint32_t)m.ix.size()); raw(m.v.data(), m.v.size()*sizeof(DVtx)); raw(m.ix.data(), m.ix.size()*4); }
};
struct In {
    const std::vector<uint8_t>& b; size_t o = 0; bool ok = true;
    explicit In(const std::vector<uint8_t>& d) : b(d) {}
    bool raw(void* p, size_t n) { if (!ok || o + n > b.size()) { ok = false; return false; } memcpy(p, b.data() + o, n); o += n; return true; }
    uint32_t u32() { uint32_t v = 0; raw(&v, 4); return v; }
    float f32() { float v = 0; raw(&v, 4); return v; }
    uint32_t count(uint32_t mx) { uint32_t n = u32(); if (n > mx) ok = false; return ok ? n : 0; }
    std::string str() { uint32_t n = count(1u << 24); std::string s(n, '\0'); if (n) raw(&s[0], n); return s; }
    Vec3 v3() { float x = f32(), y = f32(), z = f32(); return Vec3(x, y, z); }
    DMesh mesh() { DMesh m; uint32_t nv = count(8000000u), ni = count(48000000u); m.v.resize(nv); m.ix.resize(ni);
        if (nv) raw(m.v.data(), nv*sizeof(DVtx)); if (ni) raw(m.ix.data(), ni*4); for (uint32_t i : m.ix) if (i >= nv) { ok = false; break; } return m; }
};
}

bool writeDraft(const std::string& dir, const Draft& d) {
    _mkdir(dir.c_str());
    Out o; o.u32(kMagic); o.u32(kVersion); o.u32((uint32_t)sizeof(DVtx));
    o.str(d.name); o.u32((uint32_t)d.atlases); o.u32((uint32_t)d.mapDirs.size()); for (const std::string& s : d.mapDirs) o.str(s);
    o.f32(d.stage); o.v3(d.lo); o.v3(d.hi);
    o.u32((uint32_t)d.pose.size()); for (auto& p : d.pose) { o.u32((uint32_t)p.size()); for (const DMesh& m : p) o.mesh(m); }
    o.u32((uint32_t)d.lod.size()); for (auto& p : d.lod) { o.u32((uint32_t)p.size()); for (const DMesh& m : p) o.mesh(m); }
    for (float x : d.lodDist) o.f32(x);
    o.u32((uint32_t)d.shots.size());
    for (const ViewShot& s : d.shots) { o.str(s.name); o.u32((uint32_t)s.pose); o.f32(s.yaw); o.f32(s.pitch); o.f32(s.dist); o.f32(s.fy); o.f32(s.fov); o.f32(s.fx); o.f32(s.fz); o.u32(s.overlay); o.u32((uint32_t)s.light); o.u32((uint32_t)s.lod); }
    o.u32(d.hasFocus); o.v3(d.focus); o.u32(d.hasThing);
    o.u32((uint32_t)d.notes.size()); for (const std::string& s : d.notes) o.str(s);
    o.u32((uint32_t)d.report.lines.size()); for (const CheckLine& l : d.report.lines) { o.str(l.name); o.u32((uint32_t)(l.level + 1)); o.str(l.text); }
    o.u32((uint32_t)d.params.size()); for (const Param& p : d.params) { o.str(p.key); o.str(p.label); o.f32(p.value); o.f32(p.def); o.f32(p.lo); o.f32(p.hi); o.u32(p.integer); o.u32(p.set); }
    o.u32((uint32_t)d.tiles.size()); for (const DTile& t : d.tiles) { o.str(t.name); o.u32((uint32_t)t.im.w); o.u32((uint32_t)t.im.h); o.u32((uint32_t)t.im.ch); o.raw(t.im.px.data(), t.im.px.size()); }
    o.raw(&d.seconds, 8);
    if (d.hasThing && !writeThing(dir + "\\thing.txt", d.thing, {})) return false;
    // written under another name and renamed, so a reader never sees half a file
    std::string tmp = dir + "\\draft.tmp", fin = dir + "\\draft.bin";
    FILE* f = nullptr; if (fopen_s(&f, tmp.c_str(), "wb") || !f) return false;
    bool ok = fwrite(o.b.data(), 1, o.b.size(), f) == o.b.size(); ok = fclose(f) == 0 && ok;
    if (!ok) return false;
    remove(fin.c_str()); return rename(tmp.c_str(), fin.c_str()) == 0;
}

bool readDraft(const std::string& dir, Draft& d, std::string& err) {
    std::string path = dir + "\\draft.bin"; FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "rb") || !f) { err = path + " is missing"; return false; }
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); std::vector<uint8_t> b(n > 0 ? (size_t)n : 0);
    size_t got = b.empty() ? 0 : fread(b.data(), 1, b.size(), f); fclose(f); if (got != b.size()) { err = path + " cannot be read"; return false; }
    In in(b); d = Draft();
    if (in.u32() != kMagic || in.u32() != kVersion || in.u32() != sizeof(DVtx)) { err = path + ": not a version 1 draft"; return false; }
    d.name = in.str(); d.atlases = (int)in.count(kMaxAtlases); uint32_t nd = in.count(kMaxAtlases); for (uint32_t i = 0; i < nd; ++i) d.mapDirs.push_back(in.str());
    d.stage = in.f32(); d.lo = in.v3(); d.hi = in.v3();
    uint32_t np = in.count(64); d.pose.resize(np); for (auto& p : d.pose) { uint32_t na = in.count(kMaxAtlases); for (uint32_t a = 0; a < na; ++a) p.push_back(in.mesh()); }
    uint32_t nl = in.count(8); d.lod.resize(nl); for (auto& p : d.lod) { uint32_t na = in.count(kMaxAtlases); for (uint32_t a = 0; a < na; ++a) p.push_back(in.mesh()); }
    for (float& x : d.lodDist) x = in.f32();
    uint32_t ns = in.count(256);
    for (uint32_t i = 0; i < ns && in.ok; ++i) { ViewShot s; s.name = in.str(); s.pose = (int)in.u32(); s.yaw = in.f32(); s.pitch = in.f32(); s.dist = in.f32(); s.fy = in.f32(); s.fov = in.f32(); s.fx = in.f32(); s.fz = in.f32(); s.overlay = in.u32() != 0; s.light = (int)in.u32(); s.lod = (int)in.u32(); d.shots.push_back(s); }
    d.hasFocus = in.u32() != 0; d.focus = in.v3(); d.hasThing = in.u32() != 0;
    uint32_t nn = in.count(4096); for (uint32_t i = 0; i < nn; ++i) d.notes.push_back(in.str());
    uint32_t nr = in.count(4096); for (uint32_t i = 0; i < nr && in.ok; ++i) { CheckLine l; l.name = in.str(); l.level = (int)in.u32() - 1; l.text = in.str(); d.report.lines.push_back(l); }
    uint32_t nq = in.count(4096); for (uint32_t i = 0; i < nq && in.ok; ++i) { Param p; p.key = in.str(); p.label = in.str(); p.value = in.f32(); p.def = in.f32(); p.lo = in.f32(); p.hi = in.f32(); p.integer = in.u32() != 0; p.set = in.u32() != 0; d.params.push_back(p); }
    uint32_t nt = in.count(64);
    for (uint32_t i = 0; i < nt && in.ok; ++i) { DTile t; t.name = in.str(); int w = (int)in.count(16384), h = (int)in.count(16384), ch = (int)in.count(4); t.im = Image(w, h, std::max(1, ch)); if (!t.im.px.empty()) in.raw(t.im.px.data(), t.im.px.size()); d.tiles.push_back(std::move(t)); }
    in.raw(&d.seconds, 8);
    if (!in.ok) { err = path + " is truncated or damaged"; return false; }
    if (d.pose.empty() || (int)d.mapDirs.size() != d.atlases) { err = path + ": no meshes or no maps"; return false; }
    if (d.hasThing) { std::vector<std::string> extra; if (!readThing(dir + "\\thing.txt", d.thing, extra, err)) return false; }
    return true;
}
