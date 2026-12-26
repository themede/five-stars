#include "NyWagonRender.h"
#include "NewYorkRender.h"
#include "../game/CityService.h"
#include <algorithm>

namespace pm {

bool NyWagonRender::create(Renderer& gfx, NewYorkRender& render) {
    m_models.clear();
    m_models.resize((size_t)(kWagonKinds * wagon::kLooks));
    bool ok = true;
    for (int k = 0; k < kWagonKinds; ++k)
        for (int look = 0; look < wagon::kLooks; ++look) {
            Model& to = m_models[(size_t)(k * wagon::kLooks + look)];
            WagonModel from = makeWagon((WagonKind)k, look);
            for (WagonPiece& p : from.pieces) {
                Piece q;
                q.model = render.addModel(gfx, std::move(p.part));
                p.part = NyPart();
                q.how = p;
                ok &= q.model >= 0;
                to.pieces.push_back(std::move(q));
            }
            const bool hitched = !from.farTrailer.empty();
            to.whole = render.addModel(gfx, std::move(from.whole));
            if (hitched) to.trailer = render.addModel(gfx, std::move(from.farTrailer));
            ok &= to.whole >= 0;
        }
    for (int i = 0; i < 3; ++i) m_piles[i] = render.addModel(gfx, makeBagPile(i));
    return ok;
}

void NyWagonRender::update(NewYorkRender& render, const CityService& service, const Vec3& eye, const WagonSomeone& someone) {
    for (Model& m : m_models) {
        m.wholeAt.clear();
        m.trailerAt.clear();
        for (Piece& p : m.pieces) p.at.clear();
    }
    const std::vector<ServiceUnit>& units = service.units();
    m_near.resize(units.size(), 0);
    m_drawn = 0;
    for (size_t i = 0; i < units.size(); ++i) {
        const ServiceUnit& u = units[i];
        if (!u.out()) { m_near[i] = 0; continue; }
        const float d = lengthXZ(u.state.pos - eye);
        if (d > farSight) continue;
        // A bicycle is small enough to change nearer by.
        const float turn = nearSight * (wagon::light(u.kind) ? 0.6f : 1.0f);
        m_near[i] = d < turn * (m_near[i] ? 1.08f : 1.0f);
        Model& m = m_models[(size_t)((int)u.kind * wagon::kLooks + u.look % wagon::kLooks)];
        ++m_drawn;
        if (!m_near[i]) {
            m.wholeAt.push_back(wagonAt(u.state));
            if (m.trailer >= 0 && u.towing()) m.trailerAt.push_back(wagonTrailerAt(u.state));
        }
        if (m_near[i]) {
            m_of.clear();
            for (const Piece& p : m.pieces) m_of.push_back(&p.how);
            poseWagonWith(m_of, u.state, u.kind, u.look, (uint32_t)i * 2654435761u + 17u, length(u.state.pos - eye), someone,
                          [&](size_t k, const std::vector<Mat4>& at) { std::vector<Mat4>& to = m.pieces[k].at; to.insert(to.end(), at.begin(), at.end()); });
        } else for (Piece& p : m.pieces) if (p.how.always) poseWagon(p.how, u.state, p.at);
    }
    // Everything is placed every frame, so whoever has gone is not left standing.
    for (Model& m : m_models) {
        render.place(m.whole, m.wholeAt);
        if (m.trailer >= 0) render.place(m.trailer, m.trailerAt);
        for (Piece& p : m.pieces) render.place(p.model, p.at);
    }
    for (std::vector<Mat4>& at : m_pileAt) at.clear();
    for (const ServicePile& p : service.piles())
        if (!p.gone) m_pileAt[p.which % 3].push_back(matFromQuatPos(Quat::rotY(p.yaw), p.pos));
    for (int i = 0; i < 3; ++i) render.place(m_piles[i], m_pileAt[i]);
}

} // namespace pm
