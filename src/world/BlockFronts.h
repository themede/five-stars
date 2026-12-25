#pragma once
#include "TowerPlan.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace pm {

// Atlas indices. Charts 5 and 11 are the clinker frieze and arched
// limestone respectively. Curtain uses the existing glass and enamel.
enum class Facing {
    Buff, Clinker, CastIron, TerraCotta, Sandstone,
    Ironspot=6, Factory, Limestone, Granite, Aluminium, Curtain=12
};

inline Facing originalFacing(TowerPlan::Style style,int variant) {
    if(style==TowerPlan::Curtain) return Facing::Curtain;
    if(style==TowerPlan::Deco) return Facing::TerraCotta;
    if(style==TowerPlan::Theatre) return Facing::Sandstone;
    return variant%3==1 ? Facing::Buff : variant%3==2 ? Facing::CastIron : Facing::Clinker;
}

// The district weathering bake and the actual window builder must agree.
inline float windowSpacing(TowerPlan::Style style,Facing facing) {
    if(style==TowerPlan::Curtain) return facing==Facing::Aluminium ? 2.23f : 1.8f;
    if(style==TowerPlan::Theatre) return facing==Facing::Limestone ? 3.58f : 3.25f;
    if(facing==Facing::Granite) return 2.36f;
    if(facing==Facing::Limestone) return 2.87f;
    if(facing==Facing::Factory) return 3.08f;
    if(facing==Facing::Ironspot) return 2.29f;
    return style==TowerPlan::Deco ? 2.65f : 2.51f;
}

// Sweep in street order, independent of mesh or lot insertion order. Avoid
// repeating a finish on the same frontage or directly across the street.
inline std::vector<Facing> blockFronts(const std::vector<CityFacade>& lots) {
    using F=Facing;
    std::vector<F> result(lots.size(),F::Curtain);
    std::vector<size_t> order;
    for(size_t i=0;i<lots.size();++i)
        if(lots[i].kind==CityFacade::Tower) order.push_back(i);
    std::sort(order.begin(),order.end(),[&](size_t a,size_t b){
        const auto &p=lots[a].center,&q=lots[b].center;
        return p.z==q.z ? p.x<q.x : p.z<q.z;
    });
    // Similar tones get a small penalty too. This keeps a pale brick
    // front from disappearing into a long row of pale terracotta.
    constexpr int tone[]={0,1,2,0,1,-1,3,2,4,3,4,-1,5};
    size_t blockStart=0;
    constexpr uint32_t districtSeed=39224;
    for(size_t pos=0;pos<order.size();++pos) {
        const auto& b=lots[order[pos]];
        if(pos>0) {
            const auto& left=lots[order[pos-1]];
            if(b.center.z!=left.center.z || b.center.x-left.center.x-left.half.x-b.half.x>=2)
                blockStart=pos;
        }
        const auto style=TowerPlan(b).style;
        const F original=originalFacing(style,std::abs(b.variant));
        const uint32_t key=uint32_t(b.variant)*107u+
            uint32_t(std::lround((b.center.x+216)*8))*19u+uint32_t(b.center.z+230)*11u+districtSeed;
        int best=1000000;
        auto tryFinish=[&](F material) {
            uint32_t hash=(key^(uint32_t(material)+1)*19937u)*0x45d9f3bu;
            hash=(hash^(hash>>16))*0x45d9f3bu;
            int cost=int(hash%100);
            if(material==original) cost+=18;
            else if(style==TowerPlan::Loft && int(material)<5) cost+=75;
            else if(material==F::Limestone) cost+=14;
            for(size_t j=pos;j>0;--j) {
                const size_t index=order[j-1];
                const auto& a=lots[index];
                const float dz=b.center.z-a.center.z;
                if(dz>72) break;
                const float dx=std::fabs(b.center.x-a.center.x);
                const float gap=dx-b.half.x-a.half.x;
                const bool sameRow=dz==0 && gap<25;
                const bool opposite=dz>0 && dz<=36 && gap < -1.8f;
                const F other=result[index];
                if(sameRow || opposite) {
                    if(other==material) cost+=sameRow?8000:3500;
                    else if(tone[int(other)]==tone[int(material)]) cost+=sameRow?84:49;
                } else if(j-1>=blockStart && other==material) cost+=1500;
                else if(dx<60 && other==material) cost+=26;
            }
            if(cost<best) { best=cost;result[order[pos]]=material; }
        };
        tryFinish(original);
        if(style==TowerPlan::Curtain) tryFinish(F::Aluminium);
        else if(style==TowerPlan::Loft) {
            for(F f:{F::Ironspot,F::Factory,F::Limestone,F::Buff,F::Clinker,F::CastIron})
                if(f!=original) tryFinish(f);
        } else if(style==TowerPlan::Theatre) {
            tryFinish(F::Limestone);
            tryFinish(F::Granite);
        } else {
            tryFinish(F::Granite);
            tryFinish(F::Limestone);
        }
    }
    return result;
}

} // namespace pm
