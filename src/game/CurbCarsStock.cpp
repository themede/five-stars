// CurbCarsStock.cpp - see the header.
#include "CurbCarsStock.h"
#include "../render/Renderer.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
void append(SimpleMeshData& to, const SimpleMeshData& from) {
    const uint32_t base = (uint32_t)to.verts.size();
    to.verts.insert(to.verts.end(), from.verts.begin(), from.verts.end());
    for (uint32_t i : from.idx) to.idx.push_back(base + i);
}
void append(SimpleMeshData& to, const SimpleMeshData& from, const Mat4& at, const Vec3& tint) {
    const Vec3 o = transformPoint(at, Vec3());
    const uint32_t base = (uint32_t)to.verts.size();
    to.verts.reserve(to.verts.size() + from.verts.size());
    for (SimpleVertex v : from.verts) {
        v.pos = transformPoint(at, v.pos);
        v.nrm = transformPoint(at, v.nrm) - o;
        v.col = Vec3(v.col.x * tint.x, v.col.y * tint.y, v.col.z * tint.z);
        to.verts.push_back(v);
    }
    for (uint32_t i : from.idx) to.idx.push_back(base + i);
}
GpuMesh put(Renderer& gfx, const SimpleMeshData& m) { return m.idx.empty() ? GpuMesh() : gfx.createSimpleMesh(m.verts, m.idx); }
} // namespace

// ================================ materials ==================================
// The same numbers as the player's car and the old traffic: they stand side by side.
// The game's own cars name their finishes in the mesh (PSVehicle), the invented ones do not.
static bool ours() { return !nyCarsTheirOwn(); }
Material CurbCarStock::paintwork(float damage) {
    Material m;
    m.vehicleFinish = ours();
    m.roughness = lerpf(ours() ? .24f : .38f, .72f, damage);
    if (ours()) m.metallic = .19f;
    m.clearCoat = damage < .45f;
    m.reflectance = .52f;
    return m;
}
Material CurbCarStock::plastics() { Material m; m.vehicleFinish = ours(); m.roughness = ours() ? .78f : .66f; m.reflectance = .38f; return m; }
Material CurbCarStock::chrome() {
    Material m;
    m.vehicleFinish = ours();
    m.roughness = ours() ? .30f : .16f; m.metallic = ours() ? .35f : 1.0f; m.reflectance = ours() ? .6f : .90f;
    return m;
}
Material CurbCarStock::farOff() { Material m; m.vehicleFinish = ours(); m.metallic = ours() ? .10f : 0.0f; m.roughness = ours() ? .32f : .45f; m.reflectance = .5f; return m; }

// ================================ the thread =================================
void CurbCarStock::create() {
    if (m_thread.joinable()) return;
    m_gpu = std::vector<Gpu>((size_t)(kNyCars * kNyCarLods * kNyCarLooks));
    m_models.assign(m_gpu.size(), nullptr);
    m_stop = false;
    m_thread = std::thread([this] { work(); });
}
void CurbCarStock::release() {
    if (m_thread.joinable()) {
        { std::lock_guard<std::mutex> hold(m_lock); m_stop = true; }
        m_wake.notify_all();
        m_thread.join();
    }
    for (Gpu& g : m_gpu) {
        for (GpuMesh* m : { &g.paint, &g.trim, &g.still, &g.gloss, &g.wheel, &g.glass }) m->release();
        for (int i = 0; i < kNyCarPanes; ++i) { g.pane[i].release(); g.shard[i].release(); }
        for (GpuMesh& m : g.lit) m.release();
    }
    m_gpu.clear(); m_models.clear(); m_jobs.clear(); m_made.clear(); m_done.clear();
    m_clamp.release(); m_ticket.release(); m_crumbs.release();
    m_there = 0;
}

std::shared_ptr<const NyCarModel> CurbCarStock::model(int k) {
    std::shared_ptr<const NyCarModel>& m = m_models[(size_t)k];
    if (m) return m;
    const int look = k % kNyCarLooks, lod = k / kNyCarLooks % kNyCarLods;
    auto made = std::make_shared<const NyCarModel>(makeNyCar((NyCarId)(k / kNyCarLooks / kNyCarLods), lod, look));
    if (lod > 0) m = made;                               // the finest is never merged: it goes to the card and is forgotten
    Made out;
    out.key = k;
    out.model = made;
    out.still = made->trim;
    append(out.still, made->wheels);
    if (lod == 2) append(out.still, made->gloss);
    if (lod == 0) out.room = carRoom(*made);
    for (const SimpleMeshData& p : made->pane) append(out.glass, p);
    { std::lock_guard<std::mutex> hold(m_lock); m_made.push_back(std::move(out)); }
    return made;
}

// Streets first, whoever waits for one; between them the models, the coarsest first.
void CurbCarStock::work() {
    int next = 0;
    std::vector<int> order;
    for (int lod = kNyCarLods - 1; lod >= 0; --lod) for (int i = 0; i < kNyCars; ++i) for (int look = 0; look < kNyCarLooks; ++look) order.push_back(key((NyCarId)i, lod, look));
    for (;;) {
        Job job{};
        bool street = false;
        {
            std::unique_lock<std::mutex> hold(m_lock);
            // Not further ahead than the card can take: forty of the finest are ten megabytes.
            auto idle = [&] { return next >= (int)order.size() || m_made.size() > 40; };
            m_wake.wait(hold, [&] { return m_stop || !m_jobs.empty() || !idle(); });
            if (m_stop) return;
            if (!m_jobs.empty()) { job = std::move(m_jobs.front()); m_jobs.pop_front(); street = true; }
        }
        if (!street) {
            const int k = order[(size_t)next++];
            if (!m_models[(size_t)k]) model(k);
            continue;
        }
        Merged out;
        out.ticket = job.ticket;
        out.origin = job.origin;
        for (const CurbPose& c : job.cars) {
            const std::shared_ptr<const NyCarModel> m = model(key(c.model, job.coarse ? 2 : 1, c.look));
            CurbPose p = c;
            p.pos = c.pos - job.origin;
            const Mat4 at = p.world();
            if (job.coarse) { appendNyCar(out.paint, *m, at, c.paint); continue; }
            append(out.paint, m->paint, at, c.paint);
            append(out.trim, m->trim, at, Vec3(1));
            append(out.trim, m->wheels, at, Vec3(1));
            append(out.gloss, m->gloss, at, Vec3(1));
        }
        std::lock_guard<std::mutex> hold(m_lock);
        m_done.push_back(std::move(out));
    }
}
uint64_t CurbCarStock::merge(const std::vector<CurbPose>& cars, const Vec3& origin, bool coarse) {
    uint64_t n;
    {
        std::lock_guard<std::mutex> hold(m_lock);
        n = ++m_ticketNo;
        m_jobs.push_back({ n, origin, coarse, cars });
    }
    m_wake.notify_one();
    return n;
}
bool CurbCarStock::fetch(Merged& out) {
    std::lock_guard<std::mutex> hold(m_lock);
    if (m_done.empty()) return false;
    out = std::move(m_done.front());
    m_done.pop_front();
    return true;
}

void CurbCarStock::pump(Renderer& gfx) {
    if (m_gpu.empty()) return;
    if (!m_clamp.vb) {
        m_clamp = put(gfx, makeNyCarClamp());
        m_ticket = put(gfx, makeNyCarTicket());
        m_crumbs = put(gfx, makeNyCarCrumbs());
    }
    if (m_there == (int)m_gpu.size()) return;
    for (int n = 0; n < perFrame; ++n) {
        Made in;
        {
            std::lock_guard<std::mutex> hold(m_lock);
            if (m_made.empty()) return;
            in = std::move(m_made.front());
            m_made.pop_front();
        }
        m_wake.notify_one();
        const NyCarModel& m = *in.model;
        Gpu& g = m_gpu[(size_t)in.key];
        g.paint = put(gfx, m.paint);
        g.still = put(gfx, in.still);
        if (m.lod < 2) {
            g.trim = put(gfx, m.trim);
            g.gloss = put(gfx, m.gloss);
            g.wheel = put(gfx, m.wheel);
            g.glass = put(gfx, in.glass);
            for (int i = 0; i < kNyCarPanes; ++i) { g.pane[i] = put(gfx, m.pane[i]); g.shard[i] = put(gfx, m.shard[i]); }
            for (int i = 0; i < kNyCarLamps; ++i) g.lit[i] = put(gfx, m.lit[i]);
        }
        for (int i = 0; i < 4; ++i) g.wheelAt[i] = m.wheelAt[i];
        g.room = std::move(in.room);
        g.ticketAt = m.ticketAt;
        g.ticketUp = m.ticketUp;
        g.there = true;
        ++m_there;
    }
}
const CurbCarStock::Gpu* CurbCarStock::at(NyCarId id, int lod, int look) const {
    if (m_gpu.empty()) return nullptr;
    for (int l = lod; l < kNyCarLods; ++l) if (m_gpu[(size_t)key(id, l, look)].there) return &m_gpu[(size_t)key(id, l, look)];
    return nullptr;
}

// ================================ one car ====================================
int CurbCarStock::draw(Renderer& gfx, const CurbPose& p, int lod, float away, CurbPass pass, float damage) const {
    const bool scene = pass == CurbPass::Scene, shadow = pass == CurbPass::Shadow;
    const Gpu* g = at(p.model, shadow ? std::max(lod, 1) : lod, p.look);
    if (!g) return 0;
    const Mat4 world = p.world();
    int n = 0;
    auto one = [&](const GpuMesh& m, const Mat4& at, const Vec3& tint) { if (m.vb) { gfx.drawStatic(m, at, tint, !scene); ++n; } };
    auto as = [&](const Material& m) { if (scene) gfx.setMaterial(m); };
    if (scene) gfx.setSurface(nullptr);
    const Vec3 one3(1, 1, 1);
    const bool roll = p.moving && away < 45 && g->wheel.vb;                         // further off nobody sees them turn
    if (!p.merged) {
        as(paintwork(damage));
        one(g->paint, world, p.paint * (1 - .3f * damage));
        as(plastics());
        one(roll ? g->trim : g->still, world, one3);
        if (roll) for (int i = 0; i < 4; ++i) {
            const Quat q = Quat::rotY(i < 2 ? p.steer : 0.0f) * Quat::rotX(p.spin) * Quat::rotY(i & 1 ? 0.0f : PI);
            one(g->wheel, matFromQuatPos(q, g->wheelAt[i]) * world, one3);
        }
        if (!shadow && g->gloss.vb) { as(chrome()); one(g->gloss, world, one3 * (1 - .2f * damage)); }
    }
    if (shadow) return n;
    if (p.clamp >= 0 && away < 32) {
        as(paintwork());
        one(m_clamp, matFromQuatPos(p.clamp & 1 ? Quat::identity() : Quat::rotY(PI), g->wheelAt[p.clamp & 3]) * world, one3);
    }
    if (!scene) return n;
    if (p.ticket && away < 32) {
        // Under the wiper: its y up the glass, its z out of it.
        const Vec3 up = normalizeSafe(g->ticketUp, Vec3(0, 1, 0)), out = normalizeSafe(cross(Vec3(1, 0, 0), up), Vec3(0, 0, 1));
        Mat4 at = Mat4::identity();
        at.m[1][0] = up.x; at.m[1][1] = up.y; at.m[1][2] = up.z;
        at.m[2][0] = out.x; at.m[2][1] = out.y; at.m[2][2] = out.z;
        at.m[3][0] = g->ticketAt.x; at.m[3][1] = g->ticketAt.y; at.m[3][2] = g->ticketAt.z;
        as(plastics());
        one(m_ticket, at * world, one3);
    }
    if (p.merged) return n;
    static const Vec3 kLamp[kNyCarLamps] = { Vec3(1, .96f, .88f), Vec3(1, .13f, .07f), Vec3(1, .13f, .07f), Vec3(1, .55f, .06f), Vec3(1, .55f, .06f) };
    static const float kTheirs[kNyCarLamps] = { 34, 4.5f, 20, 26, 26 }, kOurs[kNyCarLamps] = { 22, 2.6f, 8.5f, 13, 13 };
    const float* kGlow = ours() ? kOurs : kTheirs;
    for (int i = 0; i < kNyCarLamps; ++i) if (p.lit >> i & 1) {
        Material m;
        m.roughness = .16f; m.reflectance = .6f; m.emissive = kGlow[i]; m.vehicleFinish = ours();
        gfx.setMaterial(m);
        one(g->lit[i], world, kLamp[i]);
    }
    if (!g->glass.vb) return n;
    if (!p.broken) { gfx.queueGlass(g->glass, world); return n + 1; }
    as(plastics());
    if (!p.moving) one(m_crumbs, matFromQuatPos(Quat::identity(), Vec3((p.broken >> (int)NyCarPane::Left & 1 ? -1.0f : 1.0f) * (nyCarInfo(p.model).track + .35f), .012f, .3f)) * world, one3);
    for (int i = 0; i < kNyCarPanes; ++i) {
        const GpuMesh& m = p.broken >> i & 1 ? g->shard[i] : g->pane[i];
        if (m.vb) { gfx.queueGlass(m, world); ++n; }
    }
    return n;
}

} // namespace pm
