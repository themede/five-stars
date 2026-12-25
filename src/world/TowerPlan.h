// A single envelope for the street renderer and the city's solid boxes.
#pragma once
#include "City.h"
#include <algorithm>
#include <cmath>

namespace pm {

struct TowerPlan {
    enum Style { Loft, Deco, Curtain, Theatre };
    struct Tier { float bottom, top, hx, hz; int floors; };
    Style style;
    Tier tiers[3]{};
    int count = 0;
    static constexpr float lobby = 4.15f;
    static constexpr float parapet = .025f;
    float plantHeight = 0, lanternRise = 0;
    static constexpr int lanternSteps = 3;
    static float lanternScale(int i) { return .59f-.14f*i; }

    explicit TowerPlan(const CityFacade& b) {
        const int v = std::abs(b.variant);
        const float height = b.half.y * 2;
        const bool narrow = b.half.x < 6;
        if (height < 24 && b.detail) style = Theatre;
        else if (narrow || (height > 38 && (v%6==3 || v%6==5))) style = Deco;
        else if (height >= 36 && (v%6==2 || v%6==4)) style = Curtain;
        else style = Loft;
        if (height>32 && v%3!=0) plantHeight=3.f+2.f*(v%5);
        else if (style==Deco) lanternRise=1.82f+.25f*(v%4);

        const float pitch = style == Loft ? 3.15f : style == Curtain ? 3.62f : 3.45f;
        const int stories = std::max(1, int(std::round((height-lobby)/pitch)));
        const float step = (height-lobby)/stories;
        int first = 0;
        auto tier = [&](int end, float sx, float sz) {
            tiers[count++] = {first ? lobby+first*step : 0.f,
                              end == stories ? height : lobby+end*step,
                              b.half.x*sx, b.half.z*sz, end-first};
            first = end;
        };
        // The lowest terrace must clear the highest billboard on its lot.
        const float limit = !b.detail ? 0.f : narrow ? 53.f : 32.6f;
        const int minimum = std::max(3,int(std::ceil((limit-lobby)/step)));
        if (style==Deco && stories>=minimum+3) {
            const int podium = std::max(minimum,stories*(54+v%11)/100);
            tier(podium,1,1);
            if (stories-podium >= 5) tier(stories-2-v%2,.82f,.83f);
            tier(stories,.62f,.65f);
        } else if (style!=Theatre && stories>=minimum+4 && (style!=Curtain || v%3!=1)) {
            tier(std::max(minimum,stories-(style==Curtain ? 5 : 3)),1,1);
            tier(stories,style==Curtain ? .80f : .84f, .78f);
        } else tier(stories,1,1);
    }
};

} // namespace pm
