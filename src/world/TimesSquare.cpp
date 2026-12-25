// Theatre District, scaled for walking. North is +Z. The avenue spacing
// and street spacing are compressed independently. Plaza footprints follow
// https://www.nyc.gov/assets/cecm/downloads/plaza-maps/mn-times-square.pdf
// Buildings, marquees and screen layouts are original game scenery.
#include "City.h"
#include "Roads.h"
#include "Sidewalks.h"

namespace pm {
namespace {

constexpr float kAvenue = 132.0f;
constexpr float kBlock = 36.0f;
// Match the boundaries of the ground mesh so lawn and paths have straight edges.
constexpr float cell = 640.f/360;
constexpr float gardenX = -21.5f*cell, gardenZ = -20.f*cell;
constexpr float streetZ(int n) { return (n - 46.5f) * kBlock; }
constexpr float broadwayX(int n) { return (44.5f - n) * 11.0f; }

void timesRoads(RoadNet& roads) {
    int prevWest = -1, prevMid = -1, prevEast = -1, prevBroad = -1;
    for (int n = 40; n <= 53; ++n) {
        const float z = streetZ(n);
        const int west = roads.addNode(Vec3(-kAvenue, 0, z));
        const int mid  = roads.addNode(Vec3(0, 0, z));
        const int east = roads.addNode(Vec3(kAvenue, 0, z));
        // Broadway stops for the five pedestrian plazas. Seventh stays open.
        const int broad = (n <= 42 || n >= 47)
            ? roads.addNode(Vec3(broadwayX(n), 0, z)) : -1;
        if (prevMid >= 0) {
            roads.addLink(prevWest, west, 3, 0, 3.35f, 12.0f);
            roads.addLink(prevMid, mid, 0, 3, 3.35f, 10.0f);
            roads.addLink(prevEast, east, 3, 0, 3.35f, 12.0f);
            if (broad >= 0 && prevBroad >= 0)
                roads.addLink(prevBroad, broad, 0, 2, 3.25f, 9.0f);
        }
        // Two-way streets at both ends keep the finite map connected.
        auto crossStreet = [&](int a, int b) {
            const bool both = n == 40 || n == 42 || n == 47 || n == 53;
            roads.addLink(a, b, both ? 1 : (n % 2 ? 0 : 2),
                                both ? 1 : (n % 2 ? 2 : 0), 3.2f, 9.0f);
        };
        if (n >= 47) { crossStreet(west, broad); crossStreet(broad, mid); }
        else crossStreet(west, mid);
        if (n <= 42) { crossStreet(mid, broad); crossStreet(broad, east); }
        else crossStreet(mid, east);
        prevWest = west; prevMid = mid; prevEast = east; prevBroad = broad;
    }
    roads.finish(0x42D0FFu);
}

const char* timesPlace(const Vec3& p) {
    if (std::fabs(p.x-gardenX)<=5.5f*cell && std::fabs(p.z-gardenZ)<=6*cell)
        return "Broadway Gardens";
    if (p.x < -5 && p.x >= -34 && p.z > streetZ(46) + 3 && p.z < streetZ(47) - 3)
        return "Duffy Square";
    const float bx = -(p.z - streetZ(44) - kBlock * 0.5f) * (11.0f / kBlock);
    if (p.z > streetZ(42) && p.z < streetZ(47) &&
        p.x >= std::min(-8.0f, bx - 12.0f) && p.x <= std::max(8.0f, bx + 12.0f))
        return "Times Square";
    const char* const streets[] = {
        "W 40th Street", "W 41st Street", "W 42nd Street", "W 43rd Street",
        "W 44th Street", "W 45th Street", "W 46th Street", "W 47th Street",
        "W 48th Street", "W 49th Street", "W 50th Street", "W 51st Street",
        "W 52nd Street", "W 53rd Street"
    };
    for (int n = 40; n <= 53; ++n)
        if (std::fabs(p.z - streetZ(n)) < 7.0f) return streets[n - 40];
    if (std::fabs(p.x - bx) < 9.0f) return "Broadway";
    if (std::fabs(p.x + kAvenue) < 10.0f) return "8th Avenue";
    if (std::fabs(p.x) < 10.0f) return "7th Avenue";
    if (std::fabs(p.x - kAvenue) < 10.0f) return "6th Avenue";
    return "Theatre District";
}

} // namespace

void City::connectPlazas(WalkNet& walk) const {
    if (m_plan.roads != timesRoads) return;
    // Corridors in each Broadway plaza, threading between the planters,
    // the southern tower and the western edge of the red stairs. The
    // adjoining cross streets still require an ordinary marked crossing.
    struct Route { int street; float southX, northX; };
    const Route paths[] = {
        {42, 25, 23}, {42, 30, 27}, {43, 18, 12}, {43, 20, 16},
        {44, 14, 10}, {44, -9, -9}, {45, -13, -16}, {45, -16, -20},
        {45, -24.9f, -25.5f}, {46, -20, -22}, {46, -24, -24}, {46, -28, -31},
        {45, gardenX, gardenX}, {46, -36.5f, -36.5f}, {42, 37, 37}
    };
    for (const Route& path : paths) {
        const float z = streetZ(path.street);
        walk.addPlazaLink(Vec3(path.southX, 0, z + 4.9f),
                          Vec3(path.northX, 0, z + kBlock - 4.9f));
    }
    walk.addPlazaLink(Vec3(gardenX,0,gardenZ),Vec3(-25.2f,0,gardenZ),WalkKind::Plaza);
}

void City::buildTimesSquare() {
    *this = City{};
    m_plan = {"Theatre District", "Duffy Square", timesRoads, timesPlace};
    m_spawn = Vec3(-20.0f, 0, -39.0f);
    m_spawnYaw = 0.14f;
    m_fountain = Vec3(-15, 0, -4);      // second minimap reveal on the plaza
    m_hospital = Vec3(8, 0, -31);
    m_car = {Vec3(-7.4f, 0, -44.0f), PI};
    m_lawnX0 = -27*cell; m_lawnX1 = -16*cell;
    m_lawnZ0 = -26*cell; m_lawnZ1 = -14*cell;
    addPathRect(-181,-269,181,m_lawnZ0);
    addPathRect(-181,m_lawnZ1,181,269);
    addPathRect(-181,m_lawnZ0,m_lawnX0,m_lawnZ1);
    addPathRect(m_lawnX1,m_lawnZ0,181,m_lawnZ1);
    addPathRect(-23*cell,m_lawnZ0,-20*cell,m_lawnZ1);
    addPathRect(m_lawnX0,gardenZ-cell,m_lawnX1,gardenZ+cell);

    const Vec3 iron(0.13f, 0.17f, 0.22f);
    const Vec3 palette[] = {
        {0.44f, 0.51f, 0.57f}, {0.67f, 0.62f, 0.52f}, {0.33f, 0.40f, 0.49f},
        {0.56f, 0.39f, 0.31f}, {0.48f, 0.45f, 0.43f}, {0.65f, 0.67f, 0.66f}
    };
    const Vec3 north(0, 0, 1), south(0, 0, -1), east(1, 0, 0), west(-1, 0, 0);
    using K = FixtureKind;
    auto fixture = [&](K kind, Vec3 base, Vec3 out, float w, float height, float d, int variant = 0) {
        m_fixtures.push_back({kind,base,out,variant});
        if (height <= 0) return; // Flush covers and grates
        const Vec3 half = out.x ? Vec3(d,height*.5f,w) : Vec3(w,height*.5f,d);
        addBox(base+Vec3(0,half.y,0),half,iron,kind==K::Bench ? Surface::Wood : Surface::Metal);
        m_boxes.back().batched = true;
    };
    auto screen = [&](Vec3 wall, Vec3 out, float w, float h, float bottom) {
        const Vec3 centre = wall + out * 0.60f + Vec3(0, bottom + h * 0.5f, 0);
        const bool side = out.x != 0.0f;
        const float hw = w * 0.5f + 0.14f, hh = h * 0.5f + 0.14f;
        addBox(centre - out * 0.33f, side ? Vec3(0.30f, hh, hw) : Vec3(hw, hh, 0.30f),
               iron, Surface::Metal);
        m_screens.push_back({centre, out, w, h, int(m_screens.size()%CityScreen::posters)});
    };
    auto building = [&](float x, float z, float hx, float hz, float height,
                        Vec3 out, int seed, bool detailed) {
        const Vec3 c(x, height * 0.5f, z), h(hx, height * 0.5f, hz);
        addBox(c, h, palette[seed % 6], Surface::Stone);
        m_facades.push_back({c, h, out, seed, detailed, CityFacade::Tower});
        if (height > 32 && (seed % 3) != 0) {
            // Setbacks and mechanical penthouses break up the roof line.
            const float lift = 1.5f + (float)(seed % 5);
            addBox(Vec3(x, height + lift, z), Vec3(hx * 0.66f, lift, hz * 0.68f),
                   palette[(seed + 1) % 6], Surface::Concrete);
            if (seed % 4 == 0)
                addBox(Vec3(x, height + 2 * lift + 4, z), Vec3(0.21f, 4, 0.21f),
                       iron, Surface::Metal);
            if (seed%5==1 && hx>8 && seed%4!=0)
                fixture(K::WaterTower, {x,height+2*lift,z},out,2.05f,8.1f,2.05f);
        } else if (height<33 && hx>8 && seed%3==1) {
            fixture(K::WaterTower, {x,height,z},out,2.05f,8.1f,2.05f);
        }
    };
    // A lot touches a numbered street at each end. The corners turn their
    // main entrance onto the avenue. Broadway leaves tapered plaza space.
    auto frontage = [&](int n, float lo, float hi, bool westSide, bool plaza) {
        if (hi - lo < 9.0f) return;
        const float z = streetZ(n) + 18;
        const int lots = std::max(1, (int)std::round((hi - lo) / 26.0f));
        const float pitch = (hi - lo) / (float)lots;
        for (int j = 0; j < lots; ++j) {
            const int seed = 31 * n + 7 * j + (westSide ? 0 : 17);
            const float x = lo + (j + 0.5f) * pitch;
            const float hx = pitch * 0.5f - 0.15f;
            const bool corner = westSide ? j == lots - 1 : j == 0;
            const bool signs = plaza && corner;
            const bool theatre = !corner && westSide && n >= 42 && n <= 51 && j == 1;
            const Vec3 out = corner ? (westSide ? east : west) : ((seed & 1) ? north : south);
            const float height = theatre ? 16.0f + (seed % 6)
                               : signs ? 45.0f + (seed * 13 % 47)
                                       : 20.0f + (seed * 23 % 59);
            building(x, z, hx, 10.5f, height, out, seed, signs || theatre);
            if (signs) {
                const Vec3 front = Vec3(x, 0, z) + out * hx;
                screen(front, out, 20.0f, 9.5f, 5.0f);
                screen(front + north * 5.0f, out, 9.8f, 17.0f, 15.0f);
                screen(front - north * 5.15f, out, 9.3f, 12.5f, 15.0f);
                const Vec3 turn = (n >= 45) ? south : north;
                screen(Vec3(x, 0, z) + turn * 10.5f + out * (hx - 5.5f),
                       turn, 10.0f, 14.0f, 5.0f);
                // The corner is adjacent to the second half of the wide
                // display, whose offset is already +3 in TimesScreens.
                CityScreen& cornerPanel=m_screens.back();
                cornerPanel.variant=(cornerPanel.variant+6)%CityScreen::posters;
            }
            if (theatre) {
                const Vec3 front = Vec3(x, 0, z) + out * 10.5f;
                addBox(front + out * 1.3f + Vec3(0, 3.8f, 0), Vec3(hx * 0.70f, 0.4f, 1.35f),
                       Vec3(0.72f, 0.18f, 0.10f), Surface::Metal);
                screen(front, out, hx * 1.30f, 3.6f, 4.4f);
                const Vec3 blade = front + east * (hx - 1.7f) + out * 1.25f;
                addBox(blade + Vec3(0, 8, 0), Vec3(0.3f, 4.6f, 1.3f), iron, Surface::Metal);
                screen(blade, east, 2.3f, 8.9f, 3.55f);
                screen(blade, west, 2.3f, 8.9f, 3.55f);
            }
        }
    };
    for (int n = 40; n < 53; ++n) {
        const bool plaza = n >= 42 && n < 47;
        const float bx0 = broadwayX(n), bx1 = broadwayX(n + 1);
        const float gap = plaza ? 12.0f : 8.0f;
        // Set back the theatre frontage by one lot for the pocket park.
        frontage(n, -122, n==45 ? -52.f : std::min(-10.5f, bx1 - gap), true, plaza);
        frontage(n, std::max(10.5f, bx0 + gap), 122, false, plaza);
        if (n >= 48) frontage(n, bx0 + gap, -10.5f, false, false);
        if (n < 42) frontage(n, 10.5f, bx1 - gap, true, false);
        for (int side : {-1, 1})
            building(154.0f * side, streetZ(n) + 18, 12, 10.5f, 24.0f + (n * 11 % 39),
                     side < 0 ? east : west, n + side, false);
    }
    // Slender landmark at the south end and a taller screen wall behind
    // Duffy Square, visible on approach along the pedestrian section.
    building(15, -144, 5, 10.5f, 73, north, 42, true);
    building(-15.5f, 36, 5.4f, 10.5f, 64, south, 47, true);
    for (int i = 0; i < 3; ++i) {
        screen(Vec3(15, 0, -133.5f), north, 9.6f, 16, 4.8f + 16.5f * i);
        screen(Vec3(-15.5f, 0, 25.5f), south, 10.4f, 13.5f, 4.8f + 14.0f * i);
        // The landmark looks down Broadway between two angled screen walls.
        const int features[] = {8,1,10};
        m_screens.back().variant=features[i];
    }
    screen(Vec3(20, 0, -144), east, 20, 16, 5);
    screen(Vec3(-20.9f, 0, 36), west, 20, 16, 5);

    // Each red tread is also the height query for feet and inverse kinematics.
    // Side panels keep pedestrians from walking straight onto a high riser.
    for (int i = 0; i < 16; ++i) {
        const float half = (i + 1) * 0.085f;
        const float z = i * 0.5f + 0.25f;
        addBox(Vec3(-15, half, z), Vec3(4.7f, half, 0.25f),
               Vec3(1.0f, 0.048f, 0.065f), Surface::Metal);
        m_boxes.back().tread = true;
        if ((i & 1) == 0) {
            for (int side : {-1, 1}) {
                const float y = half + 0.5f;
                addBox(Vec3(-15 + side * 4.8f, y, z + 0.25f), Vec3(0.1f, y, 0.50f),
                       Vec3(0.50f, 0.62f, 0.69f), Surface::Glass);
            }
        }
    }
    addBox(Vec3(-15, 1.85f, 8.75f), Vec3(4.9f, 1.85f, 0.75f), iron, Surface::Metal);
    // Low seating and planters border the diagonal. Leave a continuous
    // through route for the walk from 42nd Street to the red steps.
    for (int n = 42; n <= 46; ++n) {
        const float x = (broadwayX(n) + broadwayX(n + 1)) * 0.5f;
        const float z = streetZ(n) + 18;
        const int side = n < 44 ? 1 : -1;
        for (int end : {-1, 1}) {
            const Vec3 base(x + side * 12.0f, 0, z + end * 6.0f);
            fixture(K::TreeBed,base,north,.78f,.57f,.78f,n+end);
            m_plants.push_back({CityPlantKind::Sapling, base + Vec3(0, .52f, 0),
                                n*.4f+end,4.75f,1.62f,true});
            fixture(K::Bench,base+Vec3(-side*1.19f,0,0),east*float(-side),1.27f,.87f,.35f);
        }
    }

    // Four lawns flank a north-south promenade and the cut through to Broadway.
    for (int sx : {-1,1}) for (int sz : {-1,1}) {
        auto at = [&](float x, float z) { return Vec3(gardenX+sx*x,0,gardenZ+sz*z); };
        for (int i=0;i<2;++i) {
            Vec3 p = i ? at(3.8f,8.5f) : at(7.55f,6.0f);
            addBox(p+Vec3(0,.95f,0),Vec3(.20f,.95f,.20f),iron,Surface::Wood);
            m_boxes.back().batched = true; // trunk
            m_plants.push_back({CityPlantKind::Sapling,p,float(sx+sz*2+i),6.1f+i,2.1f+.19f*sz,true});
        }
        for (int i=0;i<6;++i)
            m_plants.push_back({CityPlantKind::Hedge,at(5.3f+i*.72f,9.85f),i*.8f,.7f+.11f*(i%3),.51f});
        for (int i=0;i<9;++i)
            m_plants.push_back({CityPlantKind::Grass,at(4.4f+(i%3)*.49f,5.3f+(i/3)*.52f),float(i),.31f,.22f});
        fixture(K::Bench,at(5.1f,2.3f),north*float(-sz),1.27f,.87f,.35f);
        fixture(K::Flowers,at(8.15f,2.42f),north,1.12f,.49f,.4f,sz+sx+2);
        const Vec3 post=at(2.17f,5.5f);
        addLampPost(post,Vec3(1,.72f,.39f));
        m_lamps.push_back({post+Vec3(0,3.42f,0),Vec3(1,.72f,.39f),165,13,68,21});
    }

    // Vendors face the foot traffic. Small tables leave the centre of each
    // plaza and the approach to the stairs open.
    fixture(K::Cart, {-11.2f,0,-31},west,1.20f,1.58f,.62f,3);
    fixture(K::Cart, {-32.8f,0,-1},east,1.20f,1.58f,.62f,0);
    fixture(K::Cart, {21.2f,0,-108},west,1.20f,1.58f,.62f,3);
    fixture(K::Cart, {33.8f,0,-144},west,1.20f,1.58f,.62f,0);
    fixture(K::Newsstand, {-27.2f,0,-42},east,1.57f,2.64f,.85f);
    fixture(K::Newsstand, {-8.65f,0,-6},west,1.57f,2.64f,.85f);
    fixture(K::Newsstand, {21.5f,0,-147.2f},east,1.57f,2.64f,.85f);
    fixture(K::Subway, {8.42f,0,-149},south,1.32f,1.22f,2.1f);
    fixture(K::Subway, {31.6f,0,-144},north,1.32f,1.22f,2.1f);
    for (int i=0;i<3;++i) {
        fixture(K::Cafe,{-11.f,0,-44.f+i*4.2f},east,1.19f,.84f,.52f,i);
        fixture(K::Cafe,{-26.f,0,-6.f+i*5.5f},north,1.19f,.84f,.52f,2-i);
        fixture(K::Cafe,{10.f,0,-114.f+i*5.7f},east,1.19f,.84f,.52f,i+1);
    }
    for (float z : {-45.f,-27.f, 9.f})
        fixture(K::BikeRack,{z>0 ? -27.1f : -27.65f,0,z},north,1.12f,1.08f,.74f);
    for (int i=0;i<4;++i) {
        const int streets[] = {42,45,46,47};
        const int n = streets[i];
        const float z=streetZ(n)+(n==47 ? -6.5f : 6.5f);
        fixture(K::Signpost, {n==42?32.f:n==47?-26.f:-22.f,0,z},north,.095f,3.45f,.095f,i+2);
        fixture(K::Signpost, {n==42?7.9f:-8.45f,0,z},east,.095f,3.45f,.095f,i+2);
    }
    for (int n=42;n<=46;++n) {
        const float x = n<44 ? 6.05f : -6.05f;
        for (int j=-4;j<=4;++j) {
            const float z = streetZ(n)+18+j*2.6f;
            if (n==45 && z<-40.f) continue; // parked car
            fixture(K::Bollard,{x,0,z},north,.12f,.89f,.12f);
        }
    }
    // Repeat only the utilities, keeping off all diagonal and marked crossings.
    for (int n=40;n<53;++n) for (int s : {-1,1}) {
        const float z=streetZ(n)+18;
        const Vec3 out=east*float(-s);
        fixture(K::Grate,{s*4.62f,.025f,z-5},out,0,0,0);
        fixture(K::Manhole,{s*1.63f,.025f,z+2.2f*s},north,0,0,0);
        if (!(n==45 && s<0))
            fixture(K::Hydrant,{s*5.55f,0,z-7},out,.22f,.85f,.24f);
        fixture(K::Bin,{s*7.85f,0,z+2.8f},out,.31f,.98f,.31f);
        if ((n+s)%3==0)
            fixture(K::Mailbox,{s*8.2f,0,z-2.8f},out,.35f,1.18f,.31f);
    }
    for (int n = 40; n < 53; ++n) {
        for (float x : {-124.5f, -7.8f, 7.8f, 124.5f}) {
            if (n==42 && x==7.8f) continue; // lit subway entrance
            const float z = streetZ(n) + (x < 0 ? 24.0f : 12.0f);
            const Vec3 color = x < 0 ? Vec3(1, 0.78f, 0.55f) : Vec3(0.74f, 0.85f, 1);
            addLampPost(Vec3(x, 0, z), color);
            m_lamps.push_back({Vec3(x, 4.5f, z), color, 240, 22, 64, 26});
        }
    }
}

} // namespace pm
