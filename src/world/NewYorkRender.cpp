#include "NewYorkRender.h"
#include "Roads.h"
#include <algorithm>
#include <cmath>

namespace pm {

// ================================ triangles ==================================
namespace nymesh {

// Corners anticlockwise from outside; texture coordinates in metres.
void quad(SimpleMeshData& m, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& col) {
    const uint32_t at = (uint32_t)m.verts.size();
    const Vec3 t = normalizeSafe(b - a, Vec3(1, 0, 0));
    const Vec3 n = normalizeSafe(cross(t, d - a), Vec3(0, 1, 0));
    const Vec3 bt = cross(n, t);
    SimpleVertex v;
    v.nrm = n;
    v.col = col;
    v.tan[0] = (int8_t)std::lround(t.x * 127); v.tan[1] = (int8_t)std::lround(t.y * 127);
    v.tan[2] = (int8_t)std::lround(t.z * 127); v.tan[3] = 127;
    for (const Vec3* p : { &a, &b, &c, &d }) {
        v.pos = *p;
        v.uv[0] = dot(*p, t);
        v.uv[1] = dot(*p, bt);
        m.verts.push_back(v);
    }
    m.idx.insert(m.idx.end(), { at, at + 1, at + 2, at, at + 2, at + 3 });
}

static void face(SimpleMeshData& m, const Vec3& p, const Vec3& x, const Vec3& y, const Vec3& col) {
    quad(m, p - x - y, p + x - y, p + x + y, p - x + y, col);
}

void box(SimpleMeshData& m, const Vec3& c, const Vec3& h, const Vec3& col, const Vec3* roof) {
    const Vec3 x(h.x, 0, 0), y(0, h.y, 0), z(0, 0, h.z);
    face(m, c + z, x, y, col);
    face(m, c - z, -x, y, col);
    face(m, c + x, -z, y, col);
    face(m, c - x, z, y, col);
    face(m, c + y, x, -z, roof ? *roof : col);
    if (c.y - h.y > 0.05f) face(m, c - y, x, z, col);
}

void beam(SimpleMeshData& m, const Vec3& a, const Vec3& b, float half, const Vec3& col) {
    const Vec3 d = normalizeSafe(b - a, Vec3(0, 1, 0));
    const Vec3 x = normalizeSafe(cross(std::fabs(d.y) > 0.9f ? Vec3(1, 0, 0) : Vec3(0, 1, 0), d), Vec3(1, 0, 0)) * half;
    const Vec3 y = cross(d, x), c = (a + b) * 0.5f, z = (b - a) * 0.5f;
    face(m, c + x, -z, y, col);
    face(m, c - x, z, y, col);
    face(m, c + y, x, -z, col);
    face(m, c - y, x, z, col);
}

void drum(SimpleMeshData& m, const Vec3& c, float radius, float halfHigh, float cone, const Vec3& col, int sides) {
    auto rim = [&](int i, float r) {
        const float a = TWO_PI * (float)(i % sides) / (float)sides;
        return Vec3(std::sin(a) * r, 0, std::cos(a) * r);
    };
    const Vec3 up(0, halfHigh, 0);
    for (int i = 0; i < sides; ++i) {
        const Vec3 a = rim(i, radius), b = rim(i + 1, radius);
        quad(m, c + a - up, c + b - up, c + b + up, c + a + up, col * ((i & 1) ? 0.92f : 1.0f));
        const Vec3 e = a * 1.12f, f = b * 1.12f;
        const Vec3 tip = c + up + Vec3(0, cone, 0);
        quad(m, c + up + e, c + up + f, tip + b * 0.02f, tip + a * 0.02f, col * 0.55f);
    }
}
} // namespace nymesh

using namespace nymesh;

// ================================= views =====================================
Frustum::Frustum(const Mat4& m) {
    // Row vectors: clip = p * M, so the planes come out of the columns.
    auto col = [&](int c, int r) { return m.m[r][c]; };
    for (int r = 0; r < 4; ++r) {
        p[0][r] = col(3, r) + col(0, r);
        p[1][r] = col(3, r) - col(0, r);
        p[2][r] = col(3, r) + col(1, r);
        p[3][r] = col(3, r) - col(1, r);
        p[4][r] = col(2, r);
        p[5][r] = col(3, r) - col(2, r);
    }
}
bool Frustum::sees(const Vec3& lo, const Vec3& hi) const {
    for (const float* q : p) {
        const float d = q[0] * (q[0] > 0 ? hi.x : lo.x) + q[1] * (q[1] > 0 ? hi.y : lo.y) +
                        q[2] * (q[2] > 0 ? hi.z : lo.z) + q[3];
        if (d < 0) return false;
    }
    return true;
}

void NewYorkRender::Chunk::bound() {
    auto grow = [&](const SimpleMeshData& m) {
        for (const SimpleVertex& v : m.verts) { lo = minV(lo, v.pos); hi = maxV(hi, v.pos); }
    };
    for (const SimpleMeshData& m : data) grow(m);
    grow(glass);
    grow(paint);
    grow(glow);
}
size_t NewYorkRender::Chunk::tris() const {
    size_t n = glass.idx.size() + paint.idx.size();
    for (const SimpleMeshData& m : data) n += m.idx.size();
    return n / 3;
}

// ================================= baking ====================================
void NewYorkRender::bakeFar(const NyBlock& b, int id, Chunk& out) {
    const Vec3 roof(.115f, .115f, .12f);
    if (b.zone != NyZone::Shore) {
        const Vec3 c(0.5f * (b.px0 + b.px1), 0.012f, 0.5f * (b.pz0 + b.pz1));
        SimpleMeshData& pave = out.data[(int)NySkin::Pavement];
        // In pieces, so the vertex colour can carry a little dirt.
        const int nx = std::max(1, (int)((b.px1 - b.px0) / 12.0f)), nz = std::max(1, (int)((b.pz1 - b.pz0) / 12.0f));
        for (int i = 0; i < nx; ++i)
            for (int k = 0; k < nz; ++k) {
                const float x0 = lerpf(b.px0, b.px1, (float)i / nx), x1 = lerpf(b.px0, b.px1, (float)(i + 1) / nx);
                const float z0 = lerpf(b.pz0, b.pz1, (float)k / nz), z1 = lerpf(b.pz0, b.pz1, (float)(k + 1) / nz);
                const float s = 0.30f + 0.03f * (float)(((i * 7 + k * 13 + id * 3) % 5) - 2);
                quad(pave, Vec3(x0, c.y, z1), Vec3(x1, c.y, z1), Vec3(x1, c.y, z0), Vec3(x0, c.y, z0), Vec3(s, s, s * 0.97f));
            }
    }
    for (const NyBox& x : b.boxes) {
        if (!x.drawn) continue;
        SimpleMeshData& m = out.data[(int)x.skin];
        if (x.round) { drum(m, x.center, x.half.x, x.half.y, 1.1f, x.tint); continue; }
        if (x.fence) {
            const bool alongX = x.half.x > x.half.z;
            const float len = alongX ? x.half.x : x.half.z, y0 = x.center.y - x.half.y, y1 = x.center.y + x.half.y;
            const Vec3 along = alongX ? Vec3(1, 0, 0) : Vec3(0, 0, 1);
            const Vec3 c(x.center.x, 0, x.center.z);
            for (float y : { y0 + 0.14f, y1 - 0.05f })
                box(m, c + Vec3(0, y, 0), along * len + Vec3(0.02f, 0.022f, 0.02f), x.tint);
            for (float s = -len; s <= len; s += 2.4f)
                box(m, c + along * s + Vec3(0, 0.5f * (y0 + y1), 0), Vec3(0.04f, 0.5f * (y1 - y0) + 0.04f, 0.04f), x.tint);
            for (float s = -len + 0.2f; s < len; s += 0.2f)
                box(m, c + along * s + Vec3(0, 0.5f * (y0 + y1), 0), Vec3(0.009f, 0.5f * (y1 - y0) - 0.06f, 0.009f), x.tint);
            continue;
        }
        const bool flat = x.skin == NySkin::Pavement || x.skin == NySkin::Asphalt || x.skin == NySkin::Grass;
        if (flat) {
            const float y = x.center.y + x.half.y;
            const float X0 = x.center.x - x.half.x, X1 = x.center.x + x.half.x;
            const float Z0 = x.center.z - x.half.z, Z1 = x.center.z + x.half.z;
            quad(m, Vec3(X0, y, Z1), Vec3(X1, y, Z1), Vec3(X1, y, Z0), Vec3(X0, y, Z0),
                 x.skin == NySkin::Pavement ? x.tint * 0.38f : x.tint);
            continue;
        }
        box(m, x.center, x.half, x.tint, x.roof && x.half.x > 1.0f && x.half.z > 1.0f ? &roof : nullptr);
    }
    // Lamp posts: a tapering mast and the arm that reaches over the road.
    for (const CityLamp& l : b.lamps) {
        SimpleMeshData& m = out.data[(int)NySkin::Metal];
        const Vec3 col(.10f, .12f, .12f), foot(l.pos.x, 0, l.pos.z);
        box(out.glow, l.pos, Vec3(0.16f, 0.10f, 0.16f), l.color);
        if (l.pos.y < 5.0f) continue;                    // the short ones are lanterns, in the near half
        beam(m, foot, foot + Vec3(0, l.pos.y + 0.5f, 0), 0.075f, col);
        box(m, foot + Vec3(0, 0.35f, 0), Vec3(0.17f, 0.35f, 0.17f), col);
    }
    CityBatches panes;
    int n = id * 64;
    for (const CityFacade& f : b.facades) CityRender::bakeFacade(panes, f, ++n, CityRender::Part::Glass);
    out.glass = std::move(panes.glass);
    out.bound();
}

void NewYorkRender::bakeNear(const NyBlock& b, int id, CityBatches& out) {
    int n = id * 64;
    for (const CityFacade& f : b.facades) CityRender::bakeFacade(out, f, ++n, CityRender::Part::Relief);
    for (const CityFixture& f : b.fixtures) CityRender::bakeFixture(out, f);
    for (const CityLamp& l : b.lamps) if (l.pos.y < 5.0f) CityRender::bakeLantern(out, l);
}

// ================================ loading ====================================
NewYorkRender::~NewYorkRender() { release(); }

void NewYorkRender::release() {
    {
        std::lock_guard<std::mutex> g(m_lock);
        m_quit = true;
        m_queue.clear();
    }
    m_wake.notify_all();
    for (std::thread& t : m_threads) t.join();
    m_threads.clear();
    m_quit = false;
    for (auto& n : m_near) n->render.release();
    m_near.clear();
    for (Chunk& c : m_chunks) {
        for (GpuMesh& m : c.mesh) m.release();
        c.panes.release();
        c.lines.release();
        c.lenses.release();
    }
    m_chunks.clear();
}

bool NewYorkRender::uploadChunk(Renderer& gfx, Chunk& c) {
    bool ok = true;
    auto send = [&](GpuMesh& to, SimpleMeshData& from) {
        if (!from.idx.empty()) {
            to = gfx.createSimpleMesh(from.verts, from.idx);
            ok = ok && to.vb && to.ib;
        }
        SimpleMeshData().verts.swap(from.verts);
        SimpleMeshData().idx.swap(from.idx);
    };
    for (int i = 0; i < (int)NySkin::Count; ++i) send(c.mesh[i], c.data[i]);
    send(c.panes, c.glass);
    send(c.lines, c.paint);
    send(c.lenses, c.glow);
    return ok;
}

bool NewYorkRender::create(Renderer& gfx, const NewYork& city, const RoadNet& net, const NyTiles& tiles) {
    release();
    m_city = &city;
    m_tiles = tiles;
    const std::vector<NyBlock>& blocks = city.blocks();
    m_chunks.resize(blocks.size());
    {
        std::atomic<int> next{ 0 };
        std::vector<std::thread> pool;
        const unsigned n = std::min(6u, std::max(1u, std::thread::hardware_concurrency() / 2));
        for (unsigned t = 0; t < n; ++t)
            pool.emplace_back([&] {
                for (int i; (i = next.fetch_add(1)) < (int)blocks.size(); ) bakeFar(blocks[(size_t)i], i, m_chunks[(size_t)i]);
            });
        for (std::thread& t : pool) t.join();
    }
    bakeHighways(city.decks(), net, m_chunks);
    bakeBridge(city, m_chunks);
    m_stats = Stats{};
    m_stats.chunks = (int)m_chunks.size();
    for (Chunk& c : m_chunks) {
        m_stats.farTris += c.tris();
        if (!uploadChunk(gfx, c)) { release(); return false; }
    }
    for (int i = 0; i < 2; ++i) m_threads.emplace_back([this] { worker(); });
    return true;
}

void NewYorkRender::worker() {
    for (;;) {
        std::shared_ptr<Near> job;
        {
            std::unique_lock<std::mutex> g(m_lock);
            m_wake.wait(g, [this] { return m_quit || !m_queue.empty(); });
            if (m_quit) return;
            job = m_queue.front();
            m_queue.erase(m_queue.begin());
        }
        bakeNear(m_city->blocks()[(size_t)job->block], job->block, job->data);
        job->state = 1;
    }
}

void NewYorkRender::update(Renderer& gfx, const Vec3& eye, bool wait) {
    if (!m_city) return;
    const NewYorkSettings& cfg = m_city->cfg;
    const std::vector<NyBlock>& blocks = m_city->blocks();
    for (size_t i = 0; i < m_near.size(); ) {
        Near& n = *m_near[i];
        if (n.state != 0 && blocks[(size_t)n.block].away(eye) > cfg.nearDrop) {
            n.render.release();
            m_near.erase(m_near.begin() + (std::ptrdiff_t)i);
        } else ++i;
    }
    std::vector<std::pair<float, int>> want;
    for (int i = 0; i < (int)blocks.size(); ++i) {
        const float d = blocks[(size_t)i].away(eye);
        if (d > cfg.nearLoad) continue;
        bool have = false;
        for (const auto& n : m_near) have = have || n->block == i;
        if (!have) want.push_back({ d, i });
    }
    if (!want.empty()) {
        std::sort(want.begin(), want.end());
        {
            std::lock_guard<std::mutex> g(m_lock);
            for (const auto& w : want) {
                auto n = std::make_shared<Near>();
                n->block = w.second;
                m_near.push_back(n);
                m_queue.push_back(n);
            }
        }
        m_wake.notify_all();
    }
    for (const auto& n : m_near) {
        while (wait && n->state == 0) std::this_thread::yield();
        if (n->state != 1) continue;
        CityBatches& d = n->data;
        for (const SimpleMeshData* m : { &d.masonry, &d.oak, &d.iron, &d.fabric, &d.timber, &d.hardware, &d.signs, &d.directions, &d.lenses })
            n->tris += m->idx.size() / 3;
        n->render.upload(gfx, d, m_tiles.city);
        n->data = CityBatches{};
        n->state = 2;
        if (!wait) break;                 // one a frame
    }
}

void NewYorkRender::draw(Renderer& gfx, bool depthOnly, const Vec3& eye, float lampDim) {
    if (!m_city) return;
    const bool shadow = depthOnly && !gfx.inDepthPrepass();
    const Frustum view(gfx.passViewProj());
    const std::vector<NyBlock>& blocks = m_city->blocks();
    static thread_local std::vector<int> seen;
    seen.clear();
    for (int i = 0; i < (int)m_chunks.size(); ++i) {
        const Chunk& c = m_chunks[(size_t)i];
        if (shadow) {
            const float dx = std::max(std::max(c.lo.x - eye.x, eye.x - c.hi.x), 0.0f);
            const float dz = std::max(std::max(c.lo.z - eye.z, eye.z - c.hi.z), 0.0f);
            if (dx * dx + dz * dz > sq(m_city->cfg.shadowFar)) continue;
        }
        if (view.sees(c.lo, c.hi)) seen.push_back(i);
    }
    static const Material kinds[(int)NySkin::Count] = {
        Materials::stone(), Materials::stone(), Materials::stone(), Materials::gunmetal(),
        Materials::wood(), Materials::concrete(), Materials::concrete(), Materials::dirt() };
    int draws = 0;
    // By material, so a surface is bound once for the whole city.
    for (int s = 0; s < (int)NySkin::Count; ++s) {
        const bool flat = s == (int)NySkin::Pavement || s == (int)NySkin::Grass;
        if (shadow && flat) continue;
        if (!depthOnly) {
            Material m = kinds[s];
            if (s == (int)NySkin::Metal) { m.metallic = 0.35f; m.roughness = 0.55f; }
            gfx.setMaterial(m);
            gfx.setSurface(m_tiles.skin[s]);
        }
        for (int i : seen) {
            const GpuMesh& m = m_chunks[(size_t)i].mesh[s];
            if (!m.vb) continue;
            gfx.drawStatic(m, Mat4::identity(), Vec3(1), depthOnly);
            ++draws;
        }
    }
    if (!shadow) {
        if (!depthOnly) {
            Material glazing;
            glazing.roughness = .14f;
            glazing.reflectance = .72f;
            glazing.emissive = m_tiles.city.windows && m_tiles.city.windows->valid() ? lampDim : 0.0f;
            gfx.setMaterial(glazing);
            gfx.setSurface(m_tiles.city.windows && m_tiles.city.windows->valid() ? m_tiles.city.windows : nullptr);
        }
        gfx.setDecal(true);
        for (int i : seen) {
            const GpuMesh& m = m_chunks[(size_t)i].panes;
            if (m.vb) { gfx.drawStatic(m, Mat4::identity(), Vec3(1), depthOnly); ++draws; }
        }
        if (!depthOnly) {
            Material p;
            p.roughness = 0.62f;
            p.detail = Detail::Concrete;
            p.detailStrength = 0.15f;
            gfx.setMaterial(p);
            gfx.setSurface(m_tiles.skin[(int)NySkin::Asphalt]);
        }
        for (int i : seen) {
            const GpuMesh& m = m_chunks[(size_t)i].lines;
            if (m.vb) { gfx.drawStatic(m, Mat4::identity(), Vec3(1), depthOnly); ++draws; }
        }
        gfx.setDecal(false);
    }
    if (!shadow) {
        if (!depthOnly) {
            Material m;
            m.roughness = 0.35f;
            m.emissive = 0.2f + 26.0f * lampDim;
            gfx.setMaterial(m);
            gfx.setSurface(nullptr);
        }
        for (int i : seen) {
            const GpuMesh& m = m_chunks[(size_t)i].lenses;
            if (m.vb) { gfx.drawStatic(m, Mat4::identity(), Vec3(1), depthOnly); ++draws; }
        }
    }
    int nearDrawn = 0;
    size_t nearTris = 0;
    for (const auto& n : m_near) {
        if (n->state != 2) continue;
        const NyBlock& b = blocks[(size_t)n->block];
        if (shadow && b.away(eye) > 0.5f * m_city->cfg.shadowFar) continue;
        if (!view.sees(Vec3(b.px0 - 2, -1, b.pz0 - 2), Vec3(b.px1 + 2, b.top + 3, b.pz1 + 2))) continue;
        n->render.draw(gfx, depthOnly, lampDim);
        ++nearDrawn;
        nearTris += n->tris;
    }
    if (!depthOnly) {
        gfx.setSurface(nullptr);
        m_stats.drawn = (int)seen.size();
        m_stats.nearBlocks = nearDrawn;
        m_stats.nearTris = nearTris;
        m_stats.draws = draws;
    }
}

void NewYorkRender::addShopLight(Renderer& gfx, const Vec3& eye, float lampDim) const {
    const Near* best = nullptr;
    float d = 20.0f;
    for (const auto& n : m_near) {
        const float a = m_city->blocks()[(size_t)n->block].away(eye);
        if (n->state == 2 && a < d) { d = a; best = n.get(); }
    }
    if (best) best->render.addShopLight(gfx, eye, lampDim);
}

} // namespace pm
