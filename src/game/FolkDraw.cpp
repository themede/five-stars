// The one file of the folk that knows there is a graphics card.
#include "Folk.h"
#include "Townsfolk.h"
#include "Soldier.h"
#include "../render/Renderer.h"
#include <cmath>

namespace pm {

void Folk::draw(Renderer& gfx, const Soldier* people, const FolkFrustum& v, bool shadowPass, bool shadowMap) const {
    const float sideX = std::sqrt(1.0f + sq(v.tanHalf * v.aspect)), sideY = std::sqrt(1.0f + sq(v.tanHalf));
    for (const auto& one : m_people) {
        const Person& p = *one;
        if (!p.seen || p.bones.empty()) continue;
        const Vec3 d = p.place.m[3][0] == 0.0f && p.place.m[3][2] == 0.0f ? Vec3() : Vec3(p.place.m[3][0], p.place.m[3][1] + 0.9f, p.place.m[3][2]) - v.eye;
        const float away = length(d);
        if (shadowMap) { if (away > 13.0f) continue; }
        else {
            // A ball round the body against the four sides of the picture.
            const float z = dot(d, v.fwd), r = 1.15f;
            if (z < -r || std::fabs(dot(d, v.right)) > z * v.tanHalf * v.aspect + r * sideX || std::fabs(dot(d, v.up)) > z * v.tanHalf + r * sideY) continue;
        }
        if (town && p.town >= 0) { gfx.setBones(p.bones.data(), (int)p.bones.size()); town->draw(gfx, p.town, away, shadowPass); continue; }
        const Soldier& body = people[p.look & 1];
        if (!body.valid()) continue;
        gfx.setBones(p.bones.data(), (int)p.bones.size());
        body.drawPedestrian(gfx, away, shadowPass, (p.look * 7 + 3) % Soldier::kPedestrianLooks, (p.look * 5 + 1) % Soldier::kPedestrianLooks, 0.0f);
    }
}

} // namespace pm
