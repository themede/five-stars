// CurbCarsRender.cpp - see the header.
#include "CurbCarsRender.h"
#include "../render/Renderer.h"
#include <chrono>

namespace pm {

void CurbCarsRender::release() {
    for (auto& s : m_streets) s.second.release();
    m_streets.clear();
}

void CurbCarsRender::order(const CurbCars& curb, const CurbItem& i, Street& s, uint32_t version) {
    m_cars.clear();
    auto row = [&](int gi) {
        const CurbCars::Group& g = curb.groups()[(size_t)gi];
        for (int k = g.first; k < g.first + g.count; ++k) {
            const CurbCar c = curb.carAt(k);
            if (c.here && !curb.isLoose(k)) m_cars.push_back(curb.pose(k, c));
        }
    };
    if (i.show == CurbShow::Square) for (int gi : curb.cells()[(size_t)i.index].groups) row(gi);
    else row(i.index);
    s.asked = version;
    s.ticket = m_stock->merge(m_cars, (i.lo + i.hi) * .5f, i.lod == 2);
}

void CurbCarsRender::update(Renderer& gfx, const CurbCars& curb, const Vec3& eye, float dt) {
    if (!m_stock) return;
    const auto t0 = std::chrono::steady_clock::now();
    m_last = m_now;
    m_now = Stats();
    m_stock->pump(gfx);
    // One street a frame: the copy to the card is what costs here.
    CurbCarStock::Merged in;
    if (m_stock->fetch(in))
        for (auto& k : m_streets) if (k.second.ticket == in.ticket) {
            Street& s = k.second;
            s.release();
            if (!in.paint.idx.empty()) s.paint = gfx.createSimpleMesh(in.paint.verts, in.paint.idx);
            if (!in.trim.idx.empty())  s.trim = gfx.createSimpleMesh(in.trim.verts, in.trim.idx);
            if (!in.gloss.idx.empty()) s.gloss = gfx.createSimpleMesh(in.gloss.verts, in.gloss.idx);
            s.origin = in.origin;
            s.version = s.asked;
            s.ticket = 0;
            s.there = true;
            break;
        }
    m_plan.make(curb, eye);
    for (auto& s : m_streets) s.second.idle += dt;
    int orders = 0;
    for (const CurbItem& i : m_plan.items()) {
        if (i.show < CurbShow::Row) continue;
        const uint32_t version = i.show == CurbShow::Square ? curb.cells()[(size_t)i.index].version : curb.groups()[(size_t)i.index].version;
        Street& s = m_streets[keyOf(i)];
        s.idle = 0;
        if (s.ticket == 0 && (!s.there || s.version != version) && orders < 6) { order(curb, i, s, version); ++orders; }
    }
    for (auto it = m_streets.begin(); it != m_streets.end();) {
        if (it->second.idle < 4) { ++it; continue; }
        it->second.release();
        it = m_streets.erase(it);
    }
    m_last.meshes = (int)m_streets.size();
    m_last.microseconds = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count();
}

void CurbCarsRender::draw(Renderer& gfx, const CurbCars& curb, bool depthOnly) {
    if (!m_stock) return;
    const CurbPass pass = !depthOnly ? CurbPass::Scene : gfx.inDepthPrepass() ? CurbPass::Prepass : CurbPass::Shadow;
    float planes[6][4];
    CurbCarsPlan::planes(gfx.passViewProj(), planes);
    int& n = m_now.draws[(int)pass];
    const Vec3 white(1, 1, 1);
    for (const CurbItem& i : m_plan.items()) {
        if (CurbCarsPlan::draws(curb, i, pass) == 0 || !CurbCarsPlan::sees(planes, i.lo, i.hi)) continue;
        if (i.show == CurbShow::Loose) { n += m_stock->draw(gfx, curb.loose()[(size_t)i.index], i.lod, i.away, pass); continue; }
        if (i.show == CurbShow::Single) { n += m_stock->draw(gfx, curb.pose(i.index, curb.carAt(i.index)), i.lod, i.away, pass); continue; }
        const auto k = m_streets.find(keyOf(i));
        const bool square = i.show == CurbShow::Square;
        const uint32_t version = square ? curb.cells()[(size_t)i.index].version : curb.groups()[(size_t)i.index].version;
        // Down the block an old picture will do till the new one is there; close by whoever has just pulled out would be seen twice.
        const bool good = k != m_streets.end() && k->second.there && (square || k->second.version == version);
        if (!good) {
            if (square) continue;
            const CurbCars::Group& g = curb.groups()[(size_t)i.index];
            for (int c = g.first; c < g.first + g.count; ++c) if (curb.carAt(c).here && !curb.isLoose(c)) n += m_stock->draw(gfx, curb.pose(c, curb.carAt(c)), i.lod, i.away, pass);
            continue;
        }
        const Street& s = k->second;
        const Mat4 at = matFromQuatPos(Quat::identity(), s.origin);
        if (pass == CurbPass::Scene) { gfx.setSurface(nullptr); gfx.setMaterial(i.lod == 2 ? CurbCarStock::farOff() : CurbCarStock::paintwork()); }
        if (s.paint.vb) { gfx.drawStatic(s.paint, at, white, depthOnly); ++n; }
        if (s.trim.vb) { if (pass == CurbPass::Scene) gfx.setMaterial(CurbCarStock::plastics()); gfx.drawStatic(s.trim, at, white, depthOnly); ++n; }
        if (s.gloss.vb && pass != CurbPass::Shadow) { if (pass == CurbPass::Scene) gfx.setMaterial(CurbCarStock::chrome()); gfx.drawStatic(s.gloss, at, white, depthOnly); ++n; }
    }
}

} // namespace pm
