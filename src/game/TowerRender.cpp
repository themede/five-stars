// See TowerRender.h.
#include "TowerRender.h"
#include "../render/Renderer.h"
#include <algorithm>
#include <cmath>

namespace pm {
using namespace towercore;
namespace {
// Axes and a place as a matrix; x and y may be stretched.
Mat4 frame(const Vec3& x, const Vec3& y, const Vec3& z, const Vec3& p) {
    Mat4 m;
    const Vec3* const r[4] = { &x, &y, &z, &p };
    for (int i = 0; i < 4; ++i) { m.m[i][0] = r[i]->x; m.m[i][1] = r[i]->y; m.m[i][2] = r[i]->z; }
    return m;
}
}

size_t TowerRender::send(Renderer& gfx, Up& u, const NyPart& p) {
    size_t n = 0;
    auto up = [&](int slot, const SimpleMeshData& m) {
        if (m.idx.empty()) return;
        u.mesh[slot] = gfx.createSimpleMesh(m.verts, m.idx);
        n += m.idx.size() / 3;
        u.bytes += m.verts.size() * sizeof(PackedVertex) + m.idx.size() * sizeof(m.idx[0]);
    };
    for (int i = 0; i < (int)NySkin::Count; ++i) up(i, p.skin[i]);
    up(kPaint, p.paint); up(kGlass, p.glass); up(kGlow, p.glow);
    m_stats.bytes += u.bytes;
    return n;
}
void TowerRender::drop(Floor& f) {
    for (Up& u : f.up) { m_stats.bytes -= std::min(m_stats.bytes, u.bytes); for (GpuMesh& m : u.mesh) m.release(); }
    for (GpuMesh& m : f.text) m.release();
    f.up.clear(); f.text.clear();
}
void TowerRender::release() {
    for (Floor& f : m_floors) drop(f);
    m_floors.clear();
    auto one = [&](Up& u) { m_stats.bytes -= std::min(m_stats.bytes, u.bytes); u.bytes = 0; for (GpuMesh& m : u.mesh) m.release(); };
    for (auto& l : m_leaf) for (Up& u : l) one(u);
    one(m_cab); one(m_slide[0]); one(m_slide[1]); one(m_shut); one(m_flame); one(m_cradle);
    m_leaves = false; m_cabKind = m_shutOf = -1;
    m_ones.clear();
}
bool TowerRender::ready(int tower, int storey) const {
    for (const Floor& f : m_floors) if (f.tower == tower && f.number == storey) return f.whole;
    return false;
}
void TowerRender::put(const Up& u, const Mat4& at) {
    for (int i = 0; i < kMeshes; ++i) if (u.mesh[i].vb) m_ones.push_back({ &u.mesh[i], at, i });
}

void TowerRender::update(Renderer& gfx, const TowerDraw& d, const Vec3& eye, bool all) {
    m_show = d;
    m_ones.clear();
    for (Floor& f : m_floors) f.kept = false;
    size_t budget = all ? (size_t)-1 : 45000;                   // triangles a frame: half a megabyte or so
    if (!d.store) return;
    for (const auto& have : d.store->all()) {
        auto it = std::find_if(m_floors.begin(), m_floors.end(), [&](const Floor& f) { return f.id == have->id; });
        if (it == m_floors.end()) {
            m_floors.emplace_back();
            it = m_floors.end() - 1;
            it->id = have->id; it->tower = have->tower; it->number = have->number;
        }
        it->kept = true;
        // The storey one is on whole; of those over and under it the stairs, and only from the stairs.
        const bool full = d.tower != have->tower ? have->number == 0 : have->number == d.storey || have->number == d.next;
        if (it->done.empty()) it->done.assign(have->chunks.size(), 0);
        for (size_t i = 0; i < have->chunks.size() && budget; ++i) {
            TowerChunk& c = have->chunks[i];
            if (it->done[i] || !(full || (d.stair && c.well))) continue;
            it->done[i] = 1;
            it->up.emplace_back();
            Up& u = it->up.back();
            u.lo = c.lo; u.hi = c.hi; u.well = c.well;
            const size_t n = send(gfx, u, c.part);
            c.part = NyPart();                                  // the card has it: nobody else needs it
            budget -= std::min(budget, n);
            ++it->sent;
        }
        if (it->sent == have->chunks.size() && !it->whole) {
            for (const SimpleMeshData& t : have->texts) it->text.push_back(t.idx.empty() ? GpuMesh() : gfx.createSimpleMesh(t.verts, t.idx));
            it->whole = true;
        }
    }
    for (size_t i = 0; i < m_floors.size();) {
        if (m_floors[i].kept) { ++i; continue; }
        drop(m_floors[i]);
        std::swap(m_floors[i], m_floors.back());
        m_floors.pop_back();
    }
    m_stats.storeys = (int)m_floors.size();

    // The front of the tower one stands before, while there is nothing behind it.
    m_shutOn = false;
    int close = -1;
    for (int t = 0; t < kTowers; ++t) if (towers()[(size_t)t].inside(eye, 130.0f) && !ready(t, 0)) { if (close < 0 || towers()[(size_t)t].inside(eye, 60.0f)) close = t; }
    if (close >= 0) {
        if (m_shutOf != close) {
            for (GpuMesh& m : m_shut.mesh) m.release();
            NyPart p;
            buildNyTowerShut(close, p);
            send(gfx, m_shut, p);
            m_shutOf = close;
        }
        m_shutOn = true;
    }

    if (!m_leaves) {
        for (int l = 0; l < (int)TowerDoorLook::Count; ++l) for (int s = 0; s < 2; ++s) { NyPart p; towerLeaf((TowerDoorLook)l, s ? 1 : -1, p); send(gfx, m_leaf[l][s], p); }
        NyPart p, q;
        towerFlame(p); send(gfx, m_flame, p);
        towerCradleModel(q); send(gfx, m_cradle, q);
        m_leaves = true;
    }
    for (const TowerDraw::Cradle& c : d.cradles) put(m_cradle, frame(cross(Vec3(0, 1, 0), c.out), Vec3(0, 1, 0), c.out, c.at));
    for (size_t i = 0; i < d.flames.size(); ++i) {
        const TowerDraw::Flame& q = d.flames[i];
        if (lengthSq(q.pos - eye) > sq(45.0f)) continue;
        // A fire is a handful of tongues, each leaping in its own time.
        const int n = 6 + (int)(16 * q.size);
        for (int k = 0; k < n; ++k) {
            const float t = (float)std::fmod(d.seconds, 900.0) * (3.1f + .37f * (float)k) + (float)(i * 5 + k) * 1.9f;
            const float a = 2.4f * (float)k + (float)i, r = (.12f + .42f * q.size) * std::sqrt((float)k / (float)n);
            const float high = (.35f + 1.5f * q.size) * (.72f + .28f * std::sin(t) * std::sin(1.7f * t + 1)) * (1 - .62f * (float)k / (float)n), wide = (.7f + .9f * q.size) * (.9f + .1f * std::sin(2.3f * t));
            const float turn = a + .4f * std::sin(.7f * t), lean = .16f * std::sin(1.3f * t + (float)k);
            put(m_flame, frame(Vec3(std::cos(turn), 0, std::sin(turn)) * wide, Vec3(lean, 1, .7f * lean) * high, Vec3(-std::sin(turn), 0, std::cos(turn)) * wide, q.pos + Vec3(r * std::cos(a), 0, r * std::sin(a))));
        }
    }
    if (!d.lifts || d.lifts->tower() < 0) return;
    const TowerAt& t = towers()[(size_t)d.lifts->tower()];
    if (m_cabKind != (int)t.kind) {
        for (GpuMesh& m : m_cab.mesh) m.release();
        m_stats.bytes -= std::min(m_stats.bytes, m_cab.bytes); m_cab.bytes = 0;
        for (Up& u : m_slide) for (GpuMesh& m : u.mesh) m.release();
        NyPart p, a, b;
        towerCab(t.kind, p); send(gfx, m_cab, p);
        towerSlide(t.kind, -1, a); send(gfx, m_slide[0], a);
        towerSlide(t.kind, 1, b); send(gfx, m_slide[1], b);
        m_cabKind = (int)t.kind;
    }
    const int storey = d.storey >= 0 ? d.storey : 0;
    if (!t.inside(eye, d.storey >= 0 ? 2.0f : 40.0f)) return;
    const Vec3 up(0, 1, 0);
    // A car, its own doors, and the doors on this storey: those of the shaft stay when it leaves.
    for (int i = 0; i < kCars; ++i) {
        const LiftCar& c = d.lifts->car(i);
        float looks;
        const float jolt = .012f * c.jolt * std::sin(c.jolt * 60.0f);
        Vec3 p = towerCar(t, i, c.y + jolt, &looks);
        const Vec3 z = t.plan.dir(looks, 0, 0), x = cross(up, z);
        const bool here = std::fabs(c.y - eye.y) < 3.2f;
        if (here) {
            put(m_cab, frame(x, up, z, p));
            for (int s = 0; s < 2; ++s) put(m_slide[s], frame(x, up, z, p + z * (kCarU + .035f) + x * ((s ? .55f : -.55f) * kDoorWide * .5f * 1.8f * c.door)));
        }
        if (storey >= d.lifts->storeys()) continue;
        const float open = c.at == storey && std::fabs(c.y - d.lifts->landing(storey)) < .45f ? c.door : 0.0f;
        p.y = d.lifts->landing(storey);
        const float wall = i < 3 ? kLobby0 - .11f - .5f * (kShaftL0 + kShaftL1) : .5f * (kShaftR0 + kShaftR1) - kLobby1 - .11f;
        for (int s = 0; s < 2; ++s) put(m_slide[s], frame(x, up, z, p + z * wall + x * ((s ? .55f : -.55f) * kDoorWide * .5f * 1.8f * open)));
    }
}

void TowerRender::draw(Renderer& gfx, bool depthOnly, const Vec3& eye) {
    if (m_floors.empty() && !m_shutOn && m_ones.empty()) return;
    const bool shadow = depthOnly && !gfx.inDepthPrepass();
    const Frustum view(gfx.passViewProj());
    static thread_local std::vector<const Up*> seen;
    static thread_local std::vector<One> ones;
    seen.clear(); ones.clear();
    int draws = 0;
    size_t tris = 0;
    for (const Floor& f : m_floors) {
        const bool mine = m_show.storey >= 0 ? f.tower == m_show.tower : true;
        if (!mine) continue;
        const int gap = m_show.storey >= 0 ? f.number - m_show.storey : f.number;
        for (const Up& u : f.up) {
            if (u.well ? !(gap == 0 || (m_show.stair && std::abs(gap) <= 2)) : gap != 0) continue;
            if (view.sees(u.lo, u.hi)) seen.push_back(&u);
        }
        if (gap != 0) continue;
        // Its doors.
        const TowerFloor* have = nullptr;
        if (m_show.store) for (const auto& q : m_show.store->all()) if (q->id == f.id) have = q.get();
        if (!have) continue;
        for (size_t i = 0; i < have->s->doors.size(); ++i) {
            const TowerDoor& q = have->s->doors[i];
            const Vec3 mid = q.middle();
            const float away = lengthSq(mid - eye);
            if (away > sq(shadow ? 9.0f : 38.0f) || !view.sees(mid - Vec3(q.wide, 0, q.wide), mid + Vec3(q.wide, q.high, q.wide))) continue;
            const float a = 1.62f * have->open[i];
            // The leaf turns from `along` to `into`; its z is the way it opens.
            const Vec3 lies = q.along * std::cos(a) + q.into * std::sin(a), z = q.into * std::cos(a) - q.along * std::sin(a), x = cross(Vec3(0, 1, 0), z);
            const int s = dot(x, lies) > 0 ? 1 : 0;
            const Up& leaf = m_leaf[(int)q.look][s];
            const Mat4 m = frame(x * (q.wide - .02f), Vec3(0, q.high - .015f, 0), z, q.hinge + Vec3(0, .008f, 0));
            for (int k = 0; k < kMeshes; ++k) if (leaf.mesh[k].vb) ones.push_back({ &leaf.mesh[k], m, k });
            if (!depthOnly && away < sq(14.0f) && i < f.text.size() && f.text[i].vb) ones.push_back({ &f.text[i], frame(x, Vec3(0, 1, 0), z, q.hinge + Vec3(0, .008f, 0)), (int)NySkin::Metal });
        }
    }
    if (m_shutOn && m_show.storey < 0) seen.push_back(&m_shut);
    ones.insert(ones.end(), m_ones.begin(), m_ones.end());
    auto each = [&](int slot) {
        for (const Up* u : seen) if (u->mesh[slot].vb) { gfx.drawStatic(u->mesh[slot], Mat4::identity(), Vec3(1), depthOnly); tris += u->mesh[slot].indexCount / 3; ++draws; }
        for (const One& o : ones) if (o.slot == slot) { gfx.drawStatic(*o.mesh, o.at, Vec3(1), depthOnly); tris += o.mesh->indexCount / 3; ++draws; }
    };
    static const Material kinds[(int)NySkin::Count] = { Materials::stone(), Materials::stone(), Materials::stone(), Materials::gunmetal(), Materials::wood(), Materials::concrete(), Materials::concrete(), Materials::dirt() };
    if (!depthOnly) gfx.setClean(true);                         // no rain has run down these walls
    for (int s = 0; s < (int)NySkin::Count; ++s) {
        if (!depthOnly) {
            Material m = kinds[s];
            if (s == (int)NySkin::Metal) { m.metallic = .35f; m.roughness = .46f; }
            // The photograph of iron has rust on it: right for a building site, not for a desk or a door.
            const bool enamel = s == (int)NySkin::Metal && !m_show.rough;
            if (s == (int)NySkin::Stone) m.roughness = .55f;       // polished floors, not a pavement
            const bool paint = s == (int)NySkin::Plaster;            // painted smooth: the photograph of plaster is of a house front
            if (paint) { m = Material(); m.roughness = .82f; }
            gfx.setMaterial(m);
            gfx.setSurface(paint || enamel ? nullptr : m_tiles.skin[s]);
        }
        each(s);
    }
    if (!shadow) {
        auto stuff = [&](float roughness, float emissive) {
            if (depthOnly) return;
            Material m;
            m.roughness = roughness; m.emissive = emissive;
            gfx.setMaterial(m);
            gfx.setSurface(nullptr);
        };
        gfx.setDecal(true);
        stuff(.14f, 0);
        each(kGlass);
        stuff(.62f, 0);
        each(kPaint);
        gfx.setDecal(false);
        stuff(.35f, m_show.lit ? 5.5f : .10f);
        each(kGlow);
    }
    if (!depthOnly) { m_stats.draws = draws; m_stats.tris = tris; gfx.setSurface(nullptr); gfx.setClean(false); }
}

} // namespace pm
