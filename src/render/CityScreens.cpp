// CityScreens.cpp - the card's side of the screens.
#include "CityScreens.h"
#include "MeshBuilder.h"
#include <algorithm>
#include <cstdio>
#include <filesystem>

namespace pm {
namespace {

// SurfaceTexture reads files and nothing else. A black PNG of the right size gives it
// its texture; from then on the pictures are written over it.
bool blank(const std::string& path, int w, int h) {
    std::vector<uint8_t> out{ 0x89, 'P', 'N', 'G', 13, 10, 26, 10 };
    auto word = [](std::vector<uint8_t>& v, uint32_t n) { for (int i = 3; i >= 0; --i) v.push_back((uint8_t)(n >> (8 * i))); };
    auto chunk = [&](const char* name, const std::vector<uint8_t>& body) {
        word(out, (uint32_t)body.size());
        const size_t from = out.size();
        out.insert(out.end(), name, name + 4); out.insert(out.end(), body.begin(), body.end());
        uint32_t crc = 0xFFFFFFFFu;
        for (size_t i = from; i < out.size(); ++i) { crc ^= out[i]; for (int k = 0; k < 8; ++k) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1))); }
        word(out, ~crc);
    };
    std::vector<uint8_t> head; word(head, (uint32_t)w); word(head, (uint32_t)h); head.insert(head.end(), { 8, 6, 0, 0, 0 });
    chunk("IHDR", head);
    std::vector<uint8_t> raw((size_t)h * ((size_t)w * 4 + 1), 0), z{ 0x78, 0x01 };
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) raw[(size_t)y * ((size_t)w * 4 + 1) + 4 + (size_t)x * 4] = 255;
    uint32_t a = 1, b = 0;
    for (uint8_t v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
    for (size_t at = 0; at < raw.size();) {                         // stored blocks: nothing is worth packing
        const size_t n = std::min<size_t>(raw.size() - at, 65535);
        z.push_back(at + n == raw.size()); z.push_back((uint8_t)n); z.push_back((uint8_t)(n >> 8)); z.push_back((uint8_t)~n);
        z.push_back((uint8_t)(~n >> 8));
        z.insert(z.end(), raw.begin() + (ptrdiff_t)at, raw.begin() + (ptrdiff_t)(at + n)); at += n;
    }
    word(z, b << 16 | a);
    chunk("IDAT", z); chunk("IEND", {});
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "wb") || !f) return false;
    const bool ok = std::fwrite(out.data(), 1, out.size(), f) == out.size();
    return std::fclose(f) == 0 && ok;
}

void quad(SimpleMeshData& m, const Vec3& mid, const Vec3& right, const Vec3& up) {      // half sides
    const uint32_t i = (uint32_t)m.verts.size();
    const Vec3 r = normalize(right), n = normalize(cross(up, right));
    for (int k = 0; k < 4; ++k) {
        SimpleVertex v{};
        const float u = k == 1 || k == 2 ? 1.0f : 0.0f, t = k >= 2 ? 1.0f : 0.0f;
        v.pos = mid + right * (2 * u - 1) + up * (1 - 2 * t);
        v.nrm = n; v.col = Vec3(1);
        v.tan[0] = (int8_t)(r.x * 127); v.tan[1] = (int8_t)(r.y * 127); v.tan[2] = (int8_t)(r.z * 127); v.tan[3] = 127;
        v.uv[0] = u; v.uv[1] = t;
        m.verts.push_back(v);
    }
    m.idx.insert(m.idx.end(), { i, i + 1, i + 2, i, i + 2, i + 3 });
}
} // namespace

bool CityScreens::init(Renderer& gfx, const std::vector<CityScreenPanel>& panels, std::string& error) {
    release();
    m_panels = panels;
    SimpleMeshData batch[kChannels];
    for (const CityScreenPanel& p : m_panels) {
        const int c = CityScreensAir::channelOf(p);
        m_channel.push_back(c);
        quad(batch[c], p.mid, p.right * p.half, p.up * p.high);
    }
    std::error_code trouble;
    const std::filesystem::path dir = std::filesystem::temp_directory_path(trouble) / "person_screens";
    std::filesystem::create_directories(dir, trouble);
    for (int i = 0; i < kChannels; ++i) {
        const CityScreensAir::Channel& c = CityScreensAir::channel(i);
        SurfaceMaps maps;
        maps.tilesPerMetre = -1;                                    // the mesh's own coordinates
        maps.albedo = (dir / ("blank" + std::to_string(c.w) + "x" + std::to_string(c.h) + ".png")).string();
        if (!std::filesystem::exists(maps.albedo, trouble) && !blank(maps.albedo, c.w, c.h)) { release();
            error = "screens: cannot write " + maps.albedo; return false; }
        if (!m_tex[i].load(gfx.device(), gfx.context(), maps, error)) { release(); return false; }
        if (batch[i].idx.empty()) continue;
        m_quads[i] = gfx.createSimpleMesh(batch[i].verts, batch[i].idx);
        if (!m_quads[i].vb || !m_quads[i].ib) { release(); error = "screens: mesh allocation"; return false; }
    }
    // A cab carries a low wedge with a picture on either side, leaning in a little.
    SimpleMeshData cab;
    for (float s : { -1.0f, 1.0f }) quad(cab, Vec3(s * .10f, .22f, 0), Vec3(0, 0, -s * .53f), normalize(Vec3(-s * .16f, 1, 0)) * .20f);
    for (GpuMesh& m : m_cab) m = gfx.createSimpleMesh(cab.verts, cab.idx);
    m_air.start();
    return true;
}

void CityScreens::update(Renderer& gfx, const CityScreensFeed& feed, const Vec3& eye) {
    float close[kChannels];
    for (float& f : close) f = -1;
    for (size_t i = 0; i < m_panels.size(); ++i) {
        const CityScreenPanel& p = m_panels[i];
        const Vec3 to = eye - p.mid;
        const float d2 = dot(to, to);
        if (d2 > p.range * p.range || dot(to, p.out()) < 0) continue;       // too far, or seen from behind
        const float d = std::sqrt(d2);
        float& c = close[m_channel[i]];
        if (c < 0 || d < c) c = d;
    }
    if (m_cabDrawn) { m_cabs = feed.seconds; m_cabDrawn = false; }
    if (std::fabs(feed.seconds - m_cabs) < 2) for (int i = 0; i < kChannels;
        ++i) if (CityScreensAir::channel(i).spot == cityscreen::Spot::Taxi) close[i] = 20;
    m_air.ask(feed, close);
    for (int room = 300000; room > 0;) {
        int c = 0;
        const std::vector<uint8_t>* px = m_air.take(c);
        if (!px) break;
        gpu::Texture* t = m_tex[c].albedo()->tex;
        gfx.device()->updateTexture(t, 0, px->data());
        gfx.device()->generateMips(t);
        m_painted[c] = true;
        room -= (int)(px->size() / 4);
    }
    for (int i = 0; i < kChannels; ++i) m_shown[i] = close[i] >= 0;
}

void CityScreens::ink(Renderer& gfx, int c, float night) const {
    Material m;
    m.roughness = .35f;
    m.emissive = lerpf(1.32f, .46f, night);
    gfx.setMaterial(m);
    gfx.setSurface(&m_tex[c]);
}

void CityScreens::draw(Renderer& gfx, bool depth, float night) const {
    if (depth && !gfx.inDepthPrepass()) return;                     // as thin as paper: no shadow worth a pass
    for (int i = 0; i < kChannels; ++i) {
        if (!m_shown[i] || !m_quads[i].vb) continue;
        if (!depth) ink(gfx, i, night);
        gfx.drawStatic(m_quads[i], Mat4::identity(), Vec3(1), depth);
    }
    if (!depth) gfx.setSurface(nullptr);
}

void CityScreens::drawTaxi(Renderer& gfx, const Mat4& world, int cab, bool depth, float night) const {
    m_cabDrawn = true;
    const int k = (cab % 2 + 2) % 2;
    if (!m_cab[k].vb || !m_painted[kChannels - 2 + k] || (depth && !gfx.inDepthPrepass())) return;
    if (!depth) ink(gfx, kChannels - 2 + k, night);
    gfx.drawStatic(m_cab[k], world, Vec3(1), depth);
    if (!depth) gfx.setSurface(nullptr);
}

int CityScreens::lights(Renderer& gfx, const Vec3& eye, float dark, int most) const {
    if (dark < .01f) return 0;
    struct Near { float d; size_t i; };
    std::vector<Near> all;
    for (size_t i = 0; i < m_panels.size(); ++i) {
        const CityScreenPanel& p = m_panels[i];
        const float d = length(eye - p.mid);
        if (p.half * p.high > 1.5f && m_painted[m_channel[i]] && d < 60 && p.mid.y < 26 && dot(eye - p.mid, p.out()) > -3) all.push_back({ d, i });
    }
    std::sort(all.begin(), all.end(), [](const Near& a, const Near& b) { return a.d < b.d; });
    int n = 0;
    for (const Near& k : all) {
        if (n == most) break;
        const CityScreenPanel& p = m_panels[k.i];
        PunctualLight l;
        l.position = p.mid + p.out() * .3f; l.direction = p.out();
        l.outerDeg = 89; l.innerDeg = 25; l.sourceRadius = std::sqrt(p.half * p.high);
        l.color = m_air.mean(m_channel[k.i]); l.range = 40;
        l.intensity = 10.4f * p.half * p.high * dark * saturate((60 - k.d) / 12);
        if (gfx.addLight(l)) ++n;
    }
    return n;
}

void CityScreens::release() {
    m_air.stop();
    for (GpuMesh& m : m_quads) m.release();
    for (GpuMesh& m : m_cab) m.release();
    for (SurfaceTexture& t : m_tex) t.release();
    for (bool& b : m_painted) b = false;
    m_panels.clear(); m_channel.clear();
}

} // namespace pm
