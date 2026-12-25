// NyFleetRender.h - puts the models of the buses where CityFleet says they are.
#pragma once
#include <vector>
#include "../game/CityFleet.h"

namespace pm {
class Renderer;
class NewYorkRender;

class NyFleetRender {
public:
    bool create(Renderer& gfx, NewYorkRender& render, const CityFleet& fleet);
    void update(float dt, NewYorkRender& render, const CityFleet& fleet);
private:
    int m_body = -1, m_wheel = -1, m_leaf = -1, m_lamps = -1, m_brakes = -1;
    std::vector<int>   m_signs;            // one per line
    std::vector<float> m_open;             // 0..1, each bus's doors
    std::vector<Mat4>  m_at[5];
};
} // namespace pm
