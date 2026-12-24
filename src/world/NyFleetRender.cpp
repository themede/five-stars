#include "NyFleetRender.h"
#include "NewYorkRender.h"
#include "NyBus.h"
#include <algorithm>
#include <cmath>

namespace pm {

bool NyFleetRender::create(Renderer& gfx, NewYorkRender& render, const CityFleet& fleet) {
    m_body   = render.addModel(gfx, makeBusBody());
    m_wheel  = render.addModel(gfx, makeBusWheel());
    m_leaf   = render.addModel(gfx, makeBusLeaf());
    m_lamps  = render.addModel(gfx, makeBusLights(false));
    m_brakes = render.addModel(gfx, makeBusLights(true));
    m_signs.clear();
    for (const BusLine& l : fleet.lines()) {
        // Where it is bound for: the first stop's street, as much of it as fits.
        std::string to = l.stops.empty() ? "" : l.stops[0].name.substr(0, l.stops[0].name.find(" and "));
        if (to.size() > 14) to.resize(14);
        m_signs.push_back(render.addModel(gfx, makeBusSign(l.name, to)));
    }
    m_open.assign(fleet.buses().size(), 0.0f);
    return m_body >= 0 && m_wheel >= 0 && m_leaf >= 0;
}

void NyFleetRender::update(float dt, NewYorkRender& render, const CityFleet& fleet) {
    using namespace nybus;
    std::vector<Mat4>&body = m_at[0], &wheel = m_at[1], &leaf = m_at[2], &brake = m_at[3], &sign = m_at[4];
    body.clear(); wheel.clear(); leaf.clear(); brake.clear();
    const std::vector<FleetPose>& poses = fleet.poses();
    for (size_t i = 0; i + 1 < poses.size() && i < m_open.size(); ++i) {
        const FleetPose& p = poses[i + 1];
        const Quat q = Quat::rotY(p.yaw) * Quat::rotX(-p.pitch);
        auto on = [&](const Vec3& at, const Quat& turn) { return matFromQuatPos(q * turn, p.pos + rotate(q, at)); };
        body.push_back(matFromQuatPos(q, p.pos));
        if (p.braking) brake.push_back(body.back());
        for (float z : { kFrontAxle, kRearAxle }) {
            wheel.push_back(on(Vec3(kWide - .10f, kWheel, z), Quat::rotX(p.spin)));
            wheel.push_back(on(Vec3(-kWide + .10f, kWheel, z), Quat::rotY(PI) * Quat::rotX(-p.spin)));
        }
        m_open[i] += clampf((p.doors ? 1.0f : 0.0f) - m_open[i], -dt / 0.9f, dt / 0.9f);
        const float a = smoothstep01(m_open[i]) * 1.5f;
        for (float z : { kDoorFront, kDoorRear }) {
            // Two leaves a doorway, folding inwards from its posts.
            leaf.push_back(on(Vec3(kWide - .03f, 0, z - kDoorHalf), Quat::rotY(-a)));
            leaf.push_back(on(Vec3(kWide - .03f, 0, z + kDoorHalf), Quat::rotY(PI + a)));
        }
    }
    render.place(m_body, body);
    render.place(m_lamps, body);
    render.place(m_wheel, wheel);
    render.place(m_leaf, leaf);
    render.place(m_brakes, brake);
    for (size_t l = 0; l < m_signs.size(); ++l) {
        sign.clear();
        for (size_t i = 0; i < fleet.buses().size() && i < body.size(); ++i)
            if (fleet.buses()[i].line == (int)l) sign.push_back(body[i]);
        render.place(m_signs[l], sign);
    }
}

} // namespace pm
