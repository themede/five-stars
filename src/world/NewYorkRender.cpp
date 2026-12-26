#include "NewYorkRender.h"
#include "NyRelief.h"
#include "LandHeight.h"
#include "Roads.h"
#include <algorithm>
#include <cmath>

namespace pm {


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
    for (const SimpleMeshData& m : skin) grow(m);
    grow(glass);
    grow(paint);
    grow(glow);
}

// ================================= baking ====================================
static float levelOf(const CityFacade& f) {
    const NyRelief::Lot* l = NyRelief::lotAt(f.center.x, f.center.z);
    return l ? l->y : 0.0f;
}

void NewYorkRender::bakeFar(const NyBlock& b, const std::vector<NyRect>& cuts, int id, Chunk& out) {
    const Vec3 roof(.115f, .115f, .12f);
    std::vector<const NyRelief::Lot*> lots;                  // on a hill: its houses
    for (const NyRelief::Lot& l : NyRelief::lots())
        if (l.at.x0 >= b.px0 && l.at.x1 <= b.px1 && l.at.z0 >= b.pz0 && l.at.z1 <= b.pz1) lots.push_back(&l);
    if (b.zone != NyZone::Shore) {
        const Vec3 c(0.5f * (b.px0 + b.px1), 0.012f, 0.5f * (b.pz0 + b.pz1));
        SimpleMeshData& pave = out.skin[(int)NySkin::Pavement];
        std::vector<NyRect> holes;
        for (const NyRect& r : cuts)
            if (r.x1 > b.px0 && r.x0 < b.px1 && r.z1 > b.pz0 && r.z0 < b.pz1) holes.push_back(r);
        for (const NyBox& x : b.boxes)
            if ((x.skin == NySkin::Grass || x.skin == NySkin::Asphalt) && x.half.y < 0.05f && x.half.x > 20.0f && x.half.z > 5.0f) {
                holes.push_back({ x.center.x - x.half.x, x.center.z - x.half.z, x.center.x + x.half.x, x.center.z + x.half.z });
            }
        std::vector<NyRect> houses;
        for (const NyRelief::Lot* l : lots) houses.push_back(l->at);
        // In pieces, so the vertex colour can carry a little dirt.
        const int nx = std::max(1, (int)((b.px1 - b.px0) / 12.0f)), nz = std::max(1, (int)((b.pz1 - b.pz0) / 12.0f));
        for (int i = 0; i < nx; ++i)
            for (int k = 0; k < nz; ++k) {
                const float x0 = lerpf(b.px0, b.px1, (float)i / nx), x1 = lerpf(b.px0, b.px1, (float)(i + 1) / nx);
                const float z0 = lerpf(b.pz0, b.pz1, (float)k / nz), z1 = lerpf(b.pz0, b.pz1, (float)(k + 1) / nz);
                // None under a lawn or the tarmac of the strip: sheets a centimetre
                // apart flicker from across the district.
                const float s = 0.30f + 0.03f * (float)(((i * 7 + k * 13 + id * 3) % 5) - 2);
                auto lay = [&](const NyRect& p, float y) {
                    quad(pave, Vec3(p.x0, y, p.z1), Vec3(p.x1, y, p.z1), Vec3(p.x1, y, p.z0), Vec3(p.x0, y, p.z0), Vec3(s, s, s * 0.97f));
                };
                for (const NyRect& p : nyWithout({ x0, z0, x1, z1 }, holes)) {
                    if (houses.empty()) { lay(p, c.y); continue; }
                    // On a hill the sheet follows the street, and lies level inside a house.
                    for (const NyRect& q : nyWithout(p, houses)) lay(q, c.y);
                }
            }
        if (!houses.empty()) {
            NyRelief::lift(pave, true);
            for (const NyRelief::Lot* l : lots) {
                const NyRect& r = l->at;
                const float y = l->y + c.y;
                quad(pave, Vec3(r.x0, y, r.z1), Vec3(r.x1, y, r.z1), Vec3(r.x1, y, r.z0), Vec3(r.x0, y, r.z0), Vec3(.30f, .30f, .29f));
            }
        }
    }
    SimpleMeshData loose[(int)NySkin::Count];                // on a hill: what stands in no house, lifted at the end
    for (const NyBox& x : b.boxes) {
        if (!x.drawn) continue;
        const NyRelief::Lot* lot = lots.empty() ? nullptr : NyRelief::holds(x.center - Vec3(0, x.half.y, 0));
        SimpleMeshData& m = lots.empty() || lot ? out.skin[(int)x.skin] : loose[(int)x.skin];
        struct Lifter { SimpleMeshData& m; size_t from; float by; ~Lifter() { NyRelief::raise(m, from, by); } } lifter{ m, m.verts.size(), lot ? lot->y : 0.0f };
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
        SimpleMeshData& m = out.skin[(int)NySkin::Metal];
        const Vec3 col(.10f, .12f, .12f), foot(l.pos.x, 0, l.pos.z);
        const float land = Land::streetAt(l.pos.x, l.pos.z);
        const size_t metalFrom = m.verts.size();
        box(out.glow, l.pos + Vec3(0, land, 0), Vec3(0.16f, 0.10f, 0.16f), l.color);
        if (l.pos.y < 5.0f) continue;                    // the short ones are lanterns, in the near half
        beam(m, foot, foot + Vec3(0, l.pos.y + 0.5f, 0), 0.075f, col);
        box(m, foot + Vec3(0, 0.35f, 0), Vec3(0.17f, 0.35f, 0.17f), col);
        NyRelief::raise(m, metalFrom, land);
    }
    for (int i = 0; i < (int)NySkin::Count; ++i)
        if (!loose[i].idx.empty()) {
            NyRelief::lift(loose[i]);
            SimpleMeshData& to = out.skin[i];
            const uint32_t base = (uint32_t)to.verts.size();
            to.verts.insert(to.verts.end(), loose[i].verts.begin(), loose[i].verts.end());
            for (uint32_t v : loose[i].idx) to.idx.push_back(v + base);
        }
    // The foot of a house whose pavement falls away from its door.
    for (const NyRelief::Lot* l : lots) {
        const float deep = l->y - l->low + 0.12f;
        if (deep < 0.14f) continue;
        const NyRect& r = l->at;
        box(out.skin[(int)NySkin::Stone], Vec3(0.5f * (r.x0 + r.x1), l->y - 0.5f * deep + 0.01f, 0.5f * (r.z0 + r.z1)),
            Vec3(0.5f * (r.x1 - r.x0) + 0.02f, 0.5f * deep, 0.5f * (r.z1 - r.z0) + 0.02f), Vec3(.24f, .235f, .22f));
    }
    CityBatches panes;
    int n = id * 64;
    for (const CityFacade& f : b.facades) {
        const size_t from = panes.glass.verts.size();
        CityRender::bakeFacade(panes, f, ++n, CityRender::Part::Glass);
        NyRelief::raise(panes.glass, from, levelOf(f));
    }
    out.glass = std::move(panes.glass);
    out.bound();
}

void NewYorkRender::bakeNear(const NyBlock& b, int id, CityBatches& out) {
    int n = id * 64;
    // Whatever one call adds goes up with the ground under what it was made for.
    SimpleMeshData* const all[] = { &out.masonry, &out.glass, &out.oak, &out.iron, &out.fabric, &out.timber, &out.hardware, &out.signs, &out.directions, &out.lenses };
    auto raised = [&](float by, auto&& bake) {
        size_t from[10], front = out.shopfronts.size();
        for (int i = 0; i < 10; ++i) from[i] = all[i]->verts.size();
        bake();
        for (int i = 0; i < 10; ++i) NyRelief::raise(*all[i], from[i], by);
        for (; front < out.shopfronts.size(); ++front) out.shopfronts[front].y += by;
    };
    for (const CityFacade& f : b.facades) raised(levelOf(f), [&] { CityRender::bakeFacade(out, f, ++n, CityRender::Part::Relief); });
    for (const CityFixture& f : b.fixtures) raised(NyRelief::datum(f.base), [&] { CityRender::bakeFixture(out, f); });
    for (const CityLamp& l : b.lamps) if (l.pos.y < 5.0f) raised(Land::streetAt(l.pos.x, l.pos.z), [&] { CityRender::bakeLantern(out, l); });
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
    auto drop = [](Chunk& c) {
        for (GpuMesh& m : c.mesh) m.release();
        c.panes.release();
        c.lines.release();
        c.lenses.release();
    };
    for (Chunk& c : m_chunks) drop(c);
    for (Moving& m : m_moving) drop(m.mesh);
    m_moving.clear();
    m_chunks.clear();
}

void bakeNyGround(const std::vector<NyRect>& cuts, SimpleMeshData& sheet) {
    const Vec3 grey(0.30f, 0.30f, 0.29f);
    auto lay = [&](const NyRect& r, float y) {
        nymesh::quad(sheet, Vec3(r.x0, y, r.z1), Vec3(r.x1, y, r.z1), Vec3(r.x1, y, r.z0), Vec3(r.x0, y, r.z0), grey);
    };
    auto squares = [&](const NyRect& all, auto&& each) {
        for (float x = all.x0; x < all.x1; x += 400.0f)
            for (float z = all.z0; z < all.z1; z += 400.0f)
                each(NyRect{ x, z, std::min(x + 400.0f, all.x1), std::min(z + 400.0f, all.z1) });
    };
    const std::vector<NyRect> land = NewYork::land();
    for (const NyRect& l : land)
        squares(l, [&](const NyRect& q) { for (const NyRect& r : nyWithout(q, cuts)) lay(r, -0.03f); });
    squares({ ny::kShoreX, -2000.0f, kings::kEastX, 2000.0f }, [&](const NyRect& q) { for (const NyRect& r : nyWithout(q, land)) lay(r, -11.3f); });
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
    for (int i = 0; i < (int)NySkin::Count; ++i) send(c.mesh[i], c.skin[i]);
    send(c.panes, c.glass);
    send(c.lines, c.paint);
    send(c.lenses, c.glow);
    return ok;
}

bool NewYorkRender::create(Renderer& gfx, const NewYork& city, const RoadNet& net, const NyTiles& tiles, NyDetail& detail) {
    release();
    m_city = &city;
    m_tiles = tiles;
    m_blocks = city.allBlocks();
    const std::vector<const NyBlock*>& blocks = m_blocks;
    m_chunks.resize(blocks.size());
    {
        std::atomic<int> next{ 0 };
        std::vector<std::thread> pool;
        const unsigned n = std::min(6u, std::max(1u, std::thread::hardware_concurrency() / 2));
        for (unsigned t = 0; t < n; ++t)
            pool.emplace_back([&] {
                for (int i; (i = next.fetch_add(1)) < (int)blocks.size(); ) bakeFar(*blocks[(size_t)i], city.cuts(), i, m_chunks[(size_t)i]);
            });
        for (std::thread& t : pool) t.join();
    }
    bakeHighways(city.decks(), net, m_chunks);
    bakeBridge(city, m_chunks);
    // The rooms are still where the plan has them, the meshes no longer.
    auto inRoom = [&](const Vec3& p) { return nyIndoors(detail.rooms, p - Vec3(0, NyRelief::datum(p), 0)); };
    for (NyPart& p : detail.parts) {
        Chunk c;
        static_cast<NyPart&>(c) = std::move(p);
        if (NyRelief::on()) {
            for (SimpleMeshData& m : c.skin) NyRelief::lift(m);
            for (SimpleMeshData* m : { &c.glass, &c.paint, &c.glow }) NyRelief::lift(*m);
        }
        c.bound();
        if (!c.glow.verts.empty() && !c.lit) {
            Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
            for (const auto& v : c.glow.verts) {
                const Vec3 q = v.pos;
                lo = Vec3(std::min(lo.x, q.x), std::min(lo.y, q.y), std::min(lo.z, q.z));
                hi = Vec3(std::max(hi.x, q.x), std::max(hi.y, q.y), std::max(hi.z, q.z));
            }
            c.lit = inRoom(lo) && inRoom(hi);
        }
        size_t in = 0, asked = 0;
        for (const SimpleMeshData& m : c.skin)
            for (size_t i = 0; i < m.verts.size(); i += 5) { ++asked; in += inRoom(m.verts[i].pos); }
        c.clean = asked && in * 10 > asked * 6;
        m_chunks.push_back(std::move(c));
    }
    detail.parts.clear();
    m_stats = Stats{};
    m_stats.chunks = (int)m_chunks.size();
    for (Chunk& c : m_chunks) {
        m_stats.farTris += c.tris();
        if (!uploadChunk(gfx, c)) { release(); return false; }
    }
    for (int i = 0; i < 2; ++i) m_threads.emplace_back([this] { worker(); });
    return true;
}

int NewYorkRender::addModel(Renderer& gfx, NyPart&& part) {
    Moving m;
    static_cast<NyPart&>(m.mesh) = std::move(part);
    m.mesh.bound();
    if (!uploadChunk(gfx, m.mesh)) return -1;
    m_moving.push_back(std::move(m));
    return (int)m_moving.size() - 1;
}
void NewYorkRender::place(int model, const std::vector<Mat4>& at, bool plan) {
    if (model < 0 || model >= (int)m_moving.size()) return;
    Moving& m = m_moving[(size_t)model];
    m.at = at;
    if (!plan || !NyRelief::on()) return;
    const Vec3 mid = (m.mesh.lo + m.mesh.hi) * 0.5f;       // some are made where they stand, their matrix says nothing
    for (Mat4& a : m.at) a.m[3][1] += NyRelief::datum(transformPoint(a, mid));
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
        bakeNear(*m_blocks[(size_t)job->block], job->block, job->data);
        job->state = 1;
    }
}

void NewYorkRender::update(Renderer& gfx, const Vec3& eye, bool wait) {
    if (!m_city) return;
    const NewYorkSettings& cfg = m_city->cfg;
    const std::vector<const NyBlock*>& blocks = m_blocks;
    for (size_t i = 0; i < m_near.size(); ) {
        Near& n = *m_near[i];
        if (n.state != 0 && blocks[(size_t)n.block]->away(eye) > cfg.nearDrop) {
            n.render.release();
            m_near.erase(m_near.begin() + (std::ptrdiff_t)i);
        } else ++i;
    }
    std::vector<std::pair<float, int>> want;
    for (int i = 0; i < (int)blocks.size(); ++i) {
        const float d = blocks[(size_t)i]->away(eye);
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
    const std::vector<const NyBlock*>& blocks = m_blocks;
    struct Seen { const Chunk* c; const Mat4* at; };
    static thread_local std::vector<Seen> seen;
    static const Mat4 still = Mat4::identity();
    seen.clear();
    for (int i = 0; i < (int)m_chunks.size(); ++i) {
        const Chunk& c = m_chunks[(size_t)i];
        if (shadow || c.range > 0.0f) {
            const float dx = std::max(std::max(c.lo.x - eye.x, eye.x - c.hi.x), 0.0f);
            const float dz = std::max(std::max(c.lo.z - eye.z, eye.z - c.hi.z), 0.0f);
            float far_ = c.range > 0.0f ? c.range : 1e9f;
            if (shadow) far_ = std::min(c.range > 0.0f ? 0.6f * c.range : far_, m_city->cfg.shadowFar);
            if (dx * dx + dz * dz > far_ * far_) continue;
        }
        if (view.sees(c.lo, c.hi)) seen.push_back({ &c, &still });
    }
    for (const Moving& m : m_moving) {
        const Vec3 mid = (m.mesh.lo + m.mesh.hi) * 0.5f;
        const float r = 0.5f * length(m.mesh.hi - m.mesh.lo);
        for (const Mat4& at : m.at) {
            const Vec3 c = transformPoint(at, mid);
            const float away = std::max(lengthXZ(c - eye) - r, 0.0f);
            if (m.mesh.range > 0.0f && away > m.mesh.range) continue;
            if (shadow && away > 0.6f * m_city->cfg.shadowFar) continue;
            if (view.sees(c - Vec3(r, r, r), c + Vec3(r, r, r))) seen.push_back({ &m.mesh, &at });
        }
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
        for (const Seen& i : seen) {
            const GpuMesh& m = i.c->mesh[s];
            if (!m.vb) continue;
            gfx.setClean(i.c->clean);
            gfx.drawStatic(m, *i.at, Vec3(1), depthOnly);
            ++draws;
        }
    }
    gfx.setClean(false);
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
        for (const Seen& i : seen) {
            const GpuMesh& m = i.c->panes;
            if (m.vb) { gfx.drawStatic(m, *i.at, Vec3(1), depthOnly); ++draws; }
        }
        if (!depthOnly) {
            Material p;
            p.roughness = 0.62f;
            p.detail = Detail::Concrete;
            p.detailStrength = 0.15f;
            gfx.setMaterial(p);
            gfx.setSurface(m_tiles.skin[(int)NySkin::Asphalt]);
        }
        for (const Seen& i : seen) {
            const GpuMesh& m = i.c->lines;
            if (m.vb) { gfx.drawStatic(m, *i.at, Vec3(1), depthOnly); ++draws; }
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
        bool bright = false;
        for (const Seen& i : seen) {
            const GpuMesh& m = i.c->lenses;
            if (!m.vb) continue;
            if (!depthOnly && i.c->lit != bright) {
                bright = i.c->lit;
                Material l;
                l.roughness = 0.35f;
                l.emissive = 0.2f + (bright ? 7.0f : 26.0f * lampDim);        // seen from a metre off, not across a street
                gfx.setMaterial(l);
            }
            gfx.drawStatic(m, *i.at, Vec3(1), depthOnly);
            ++draws;
        }
    }
    int nearDrawn = 0;
    size_t nearTris = 0;
    for (const auto& n : m_near) {
        if (n->state != 2) continue;
        const NyBlock& b = *blocks[(size_t)n->block];
        if (shadow && b.away(eye) > 0.5f * m_city->cfg.shadowFar) continue;
        if (!view.sees(Vec3(b.px0 - 2, -1, b.pz0 - 2), Vec3(b.px1 + 2, b.top + 3 + (NyRelief::raised(b.centre(), 60.0f) ? 10.0f : 0.0f), b.pz1 + 2))) continue;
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
        const float a = m_blocks[(size_t)n->block]->away(eye);
        if (n->state == 2 && a < d) { d = a; best = n.get(); }
    }
    if (best) best->render.addShopLight(gfx, eye, lampDim);
}

} // namespace pm
