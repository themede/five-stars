#pragma once
#include "BlockFronts.h"

namespace pm::duffy {

// NYC Open Data BUILDING (5zhs-2jue), BIN and HEIGHT_ROOF (ft * 0.3048).
// Street frame from Centerline (inkn-q76z). +X east, +Z north. The game
// has narrower blocks: each bank is fitted to its existing sidewalk lines.
// First ring of each lot = the surveyed footprint, clockwise, simplified
// to centimetres with a 44 mm party-wall clearance. Further rings are
// designed setbacks. The two plaza records are outside both banks.
struct Point {
    float x,z;
    Vec3 at(float y=0) const { return Vec3(x,y,z); }
};
struct Tier { float top; std::vector<Point> ring; };
struct Lot {
    int bin;
    Facing finish;
    std::vector<Tier> tiers;
};

inline const std::vector<Lot>& block() {
    static const std::vector<Lot> lots = {
        {1024736, Facing::Aluminium, {
            {20.f, {{-110.64f,-8.56f},{-110.62f,-10.f},{-121.75f,-10.14f},{-121.92f,1.25f},{-111.46f,1.38f},{-111.32f,-8.57f}}},
            {138.f, {{-121.42f,-9.91f},{-121.42f,0.96f},{-111.62f,0.96f},{-111.62f,-9.91f}}},
            {147.324f, {{-120.67f,-9.23f},{-120.67f,-0.06f},{-112.38f,-0.06f},{-112.38f,-9.23f}}}
        }},
        {1024748, Facing::Limestone, {
            {18.815f, {{-110.38f,10.37f},{-110.4f,2.28f},{-121.87f,2.3f},{-121.85f,10.39f}}}
        }},
        {1024747, Facing::Sandstone, {
            {20.044f, {{-98.97f,10.35f},{-98.99f,0.02f},{-110.32f,0.04f},{-110.29f,10.37f}}}
        }},
        {1024737, Facing::Factory, {
            {21.f, {{-90.3f,-0.08f},{-90.33f,-10.19f},{-107.2f,-10.16f},{-107.18f,-0.05f}}},
            {50.f, {{-106.72f,-9.91f},{-106.72f,-0.74f},{-90.89f,-0.74f},{-90.89f,-9.91f}}},
            {61.938f, {{-105.21f,-8.89f},{-105.21f,-1.08f},{-92.02f,-1.08f},{-92.02f,-8.89f}}}
        }},
        {1024746, Facing::Clinker, {
            {18.005f, {{-96.06f,10.35f},{-96.08f,0.02f},{-98.9f,0.02f},{-98.88f,10.35f}}}
        }},
        {1024745, Facing::CastIron, {
            {18.044f, {{-93.25f,10.34f},{-93.27f,3.07f},{-95.98f,3.07f},{-95.97f,10.35f}}}
        }},
        {1024744, Facing::Buff, {
            {18.032f, {{-90.28f,10.34f},{-90.3f,3.06f},{-93.18f,3.06f},{-93.16f,10.34f}}}
        }},
        {1024738, Facing::TerraCotta, {
            {26.591f, {{-78.73f,0.13f},{-78.75f,-10.2f},{-87.34f,-10.19f},{-87.32f,0.14f}}}
        }},
        {1076192, Facing::Granite, {
            {21.5f, {{-65.46f,10.3f},{-65.49f,0.2f},{-67.11f,0.2f},{-67.14f,-10.22f},{-72.76f,-10.21f},{-72.73f,0.21f},{-87.4f,0.23f},{-87.43f,-10.19f},{-90.24f,-10.19f},{-90.19f,10.34f}}},
            {53.f, {{-89.76f,0.62f},{-89.76f,10.13f},{-66.01f,10.13f},{-66.01f,0.62f}}},
            {63.24f, {{-88.25f,1.64f},{-88.25f,9.79f},{-67.52f,9.79f},{-67.52f,1.64f}}}
        }},
        {1024743, Facing::Ironspot, {
            {39.624f, {{-61.48f,10.29f},{-61.51f,0.19f},{-65.4f,0.2f},{-65.37f,10.3f}}}
        }},
        {1024739, Facing::Limestone, {
            {26.219f, {{-51.13f,0.09f},{-51.16f,-10.25f},{-65.97f,-10.22f},{-65.96f,-8.21f},{-67.05f,-8.21f},{-67.03f,0.11f}}}
        }},
        {1024742, Facing::Curtain, {
            {24.f, {{-44.18f,5.99f},{-51.12f,6.f},{-51.13f,0.18f},{-61.42f,0.19f},{-61.4f,10.29f},{-45.36f,10.27f}}},
            {151.f, {{-61.11f,0.62f},{-61.11f,10.13f},{-51.69f,10.13f},{-51.69f,0.62f}}},
            {160.63f, {{-60.36f,1.64f},{-60.36f,9.45f},{-52.82f,9.45f},{-52.82f,1.64f}}}
        }},
        {1024749, Facing::Sandstone, {
            {14.618f, {{-44.15f,5.9f},{-43.56f,3.74f},{-51.04f,3.76f},{-51.03f,5.91f}}}
        }},
        {1024741, Facing::Clinker, {
            {13.868f, {{-43.53f,3.66f},{-41.71f,-2.92f},{-51.05f,-2.91f},{-51.04f,3.67f}}}
        }},
        {1088568, Facing::CastIron, {
            {18.575f, {{-41.68f,-3.01f},{-41.02f,-5.41f},{-51.05f,-5.4f},{-51.05f,-3.f}}}
        }},
        {1083727, Facing::Ironspot, {
            {19.539f, {{-39.65f,-10.4f},{-51.07f,-10.12f},{-51.06f,-5.49f},{-41.f,-5.5f}}}
        }},
        {1022660, Facing::Granite, {
            {16.919f, {{22.61f,-10.39f},{12.07f,-10.39f},{10.61f,-8.46f},{11.52f,-6.43f},{22.61f,-6.42f}}}
        }},
        {1085493, Facing::Curtain, {
            {30.f, {{40.15f,1.11f},{28.65f,1.11f},{28.65f,-0.05f},{11.46f,-0.06f},{11.46f,6.53f},{11.38f,7.07f},{11.48f,7.85f},{11.69f,8.36f},{12.44f,9.26f},{13.55f,9.94f},{14.9f,10.32f},{16.34f,10.36f},{17.4f,10.16f},{40.15f,10.17f}}},
            {137.f, {{12.25f,0.51f},{12.25f,6.92f},{12.71f,8.27f},{14.08f,9.29f},{15.92f,9.96f},{39.31f,9.96f},{39.31f,1.53f},{27.84f,1.53f},{27.84f,0.51f}}},
            {145.993f, {{14.54f,1.86f},{14.54f,8.27f},{16.37f,9.29f},{36.55f,9.29f},{36.55f,1.86f}}}
        }},
        {1022661, Facing::TerraCotta, {
            {23.f, {{39.37f,-0.13f},{39.37f,-10.38f},{22.71f,-10.39f},{22.7f,-6.33f},{11.21f,-6.34f},{11.2f,-0.14f}}},
            {46.f, {{11.79f,-5.9f},{11.79f,-0.5f},{38.85f,-0.5f},{38.85f,-9.94f},{23.25f,-9.94f},{23.25f,-5.9f}}},
            {57.312f, {{16.83f,-5.22f},{16.83f,-1.17f},{37.47f,-1.17f},{37.47f,-8.59f},{24.63f,-8.59f},{24.63f,-5.22f}}}
        }},
        {1022663, Facing::Factory, {
            {34.f, {{46.11f,-0.12f},{46.12f,-10.37f},{39.45f,-10.38f},{39.45f,-0.13f}}},
            {54.696f, {{39.76f,-9.94f},{39.76f,-0.83f},{45.73f,-0.83f},{45.73f,-9.94f}}}
        }},
        {1022671, Facing::Limestone, {
            {26.f, {{51.4f,9.59f},{51.4f,1.12f},{49.85f,1.12f},{49.85f,-0.03f},{44.31f,-0.04f},{44.31f,1.12f},{41.7f,1.12f},{41.7f,9.59f}}},
            {46.576f, {{42.06f,1.86f},{42.06f,9.29f},{50.77f,9.29f},{50.77f,1.86f}}}
        }},
        {1022664, Facing::Clinker, {
            {13.106f, {{49.09f,-0.12f},{49.1f,-10.37f},{46.21f,-10.37f},{46.2f,-0.12f}}}
        }},
        {1022675, Facing::CastIron, {
            {13.112f, {{51.65f,-0.12f},{51.65f,-10.37f},{49.19f,-10.37f},{49.18f,-0.12f}}}
        }},
        {1022670, Facing::Ironspot, {
            {13.134f, {{54.25f,10.19f},{54.26f,-0.03f},{51.49f,-0.03f},{51.49f,10.18f}}}
        }},
        {1022665, Facing::Buff, {
            {34.269f, {{67.39f,10.f},{67.4f,-1.4f},{69.17f,-1.4f},{69.17f,-10.36f},{51.74f,-10.37f},{51.74f,-0.8f},{57.14f,-0.79f},{57.15f,-8.49f},{58.13f,-8.49f},{58.12f,4.62f},{54.34f,4.61f},{54.34f,10.19f},{62.39f,10.19f},{63.18f,9.53f},{64.03f,9.53f},{64.03f,10.f}}}
        }},
        {1022669, Facing::TerraCotta, {
            {35.524f, {{72.67f,10.2f},{72.67f,8.12f},{72.02f,8.12f},{72.03f,3.07f},{72.67f,3.07f},{72.67f,0.94f},{67.48f,0.93f},{67.48f,3.16f},{68.f,3.63f},{68.f,8.12f},{67.48f,8.12f},{67.48f,10.19f}}}
        }},
        {1022666, Facing::Sandstone, {
            {32.745f, {{74.37f,-7.85f},{74.37f,-10.36f},{69.26f,-10.36f},{69.26f,-8.44f},{69.82f,-7.94f},{69.82f,-3.82f},{69.26f,-3.51f},{69.25f,-1.4f},{74.36f,-1.4f},{74.37f,-3.86f},{73.99f,-4.31f},{73.99f,-7.44f}}}
        }},
        {1022668, Facing::Factory, {
            {24.997f, {{77.81f,10.2f},{77.82f,7.1f},{76.14f,7.1f},{76.14f,4.31f},{77.82f,4.31f},{77.82f,1.22f},{72.76f,1.22f},{72.75f,10.2f}}}
        }},
        {1022667, Facing::Granite, {
            {30.f, {{96.19f,-0.16f},{91.57f,-0.16f},{91.57f,-10.35f},{74.46f,-10.36f},{74.45f,-5.04f},{75.59f,-5.04f},{75.58f,1.13f},{77.91f,1.13f},{77.9f,10.2f},{96.18f,10.21f}}},
            {64.f, {{76.f,-9.94f},{76.f,0.51f},{78.29f,0.51f},{78.29f,9.96f},{95.26f,9.96f},{95.26f,0.18f},{91.13f,0.18f},{91.13f,-9.94f}}},
            {102.f, {{78.75f,-7.92f},{78.75f,8.61f},{90.21f,8.61f},{90.21f,-7.92f}}},
            {112.98f, {{79.21f,-6.23f},{79.21f,7.6f},{89.75f,7.6f},{89.75f,-6.23f}}}
        }},
        {1083716, Facing::Clinker, {
            {18.578f, {{96.19f,-0.25f},{96.19f,-10.34f},{91.66f,-10.35f},{91.65f,-0.25f}}}
        }},
        {1083717, Facing::Aluminium, {
            {18.f, {{96.28f,-5.62f},{96.27f,-0.56f},{103.32f,-0.56f},{103.32f,8.41f},{121.8f,8.42f},{121.81f,-8.79f},{103.32f,-8.8f},{103.32f,-5.62f}}},
            {156.f, {{103.51f,-8.26f},{103.51f,7.94f},{121.4f,7.94f},{121.4f,-8.26f}}},
            {167.774f, {{105.35f,-6.23f},{105.35f,6.25f},{120.02f,6.25f},{120.02f,-6.23f}}}
        }},
    };
    return lots;
}

// Even-odd scan conversion. A cut at each corner keeps setbacks, notches
// and light wells open. Roof triangles and collision strips use the same
// sorted intersections, even when a floor has two disjoint spans.
template<class Emit>
void strips(const Tier& t, Emit emit) {
    std::vector<float> cuts;
    for(auto p:t.ring) cuts.push_back(p.z);
    std::sort(cuts.begin(),cuts.end());
    struct Edge { float a,b; };
    std::vector<Edge> active;
    for(size_t i=1;i<cuts.size();++i) {
        const float z=cuts[i-1], end=cuts[i];
        if(end<=z) continue;
        active.clear();
        Point a=t.ring.back();
        for(auto b:t.ring) {
            if(std::min(a.z,b.z)<=z && std::max(a.z,b.z)>=end) {
                const float dx=(b.x-a.x)/(b.z-a.z);
                active.push_back({a.x+(z-a.z)*dx,a.x+(end-a.z)*dx});
            }
            a=b;
        }
        std::sort(active.begin(),active.end(),[](Edge l,Edge r){return l.a+l.b<r.a+r.b;});
        for(size_t j=1;j<active.size();j+=2) {
            const auto l=active[j-1],r=active[j];
            emit(z,end,l.a,l.b,r.a,r.b);
        }
    }
}

inline CityFacade facadeFor(int index) {
    const auto& lot=block()[index];
    Vec3 lo(1000),hi(-1000);
    for(Point p:lot.tiers.front().ring) {
        lo=minV(lo,p.at());
        hi=maxV(hi,p.at(lot.tiers.back().top));
    }
    Vec3 c=(lo+hi)*.5f;
    return {c,(hi-lo)*.5f,Vec3(0,0,c.z>0?1.f:-1.f),index,true,CityFacade::DuffyLot};
}

} // namespace pm::duffy
