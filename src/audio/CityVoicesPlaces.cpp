// CityVoicesPlaces.cpp - where in New York the things that stay put make their noise.
// Read off the layout wherever the layout knows; the rest hangs on what the parts of
// the district publish (the park's places) or were seen to build (the yards).
#include "CitySound.h"
#include "../world/NewYork.h"
#include "../world/NyPark.h"

namespace pm {
namespace {

using K = CityVoiceKind;
using W = CityWhen;

struct Layer {
    std::vector<CityPlace>& out;
    uint32_t no = 0;
    CityPlace& line(K kind, const Vec3& a, const Vec3& b, W when, float gain = 1.0f, int variant = 0) {
        CityPlace p;
        p.kind = kind; p.variant = variant; p.a = a; p.b = b; p.gain = gain; p.when = when;
        p.seed = (++no * 2654435761u) | 1u;
        out.push_back(p);
        return out.back();
    }
    CityPlace& at(K kind, const Vec3& p, W when, float gain = 1.0f, int variant = 0) { return line(kind, p, p, when, gain, variant); }
    // It goes on for a while and rests for a while.
    void turns(CityPlace& p, float on, float off) { p.on = on; p.off = off; }
};

// The plots beside the expressway, middle of each, as NyStreetYards gives them out.
struct Yard { float x, z; };
constexpr Yard kSiteYard = { -565.0f, 212.7f };
constexpr Yard kCourts[] = { { -504.4f, 208.7f }, { -150.1f, 208.7f }, { 21.7f, 208.7f }, { 157.7f, 208.7f }, { -30.0f, 271.3f } };
constexpr Yard kSwings[] = { { -413.4f, 208.7f }, { -157.4f, 271.3f }, { 66.6f, 208.7f } };
constexpr Yard kScrap[]  = { { -368.5f, 209.7f }, { -110.6f, 270.3f } };
constexpr Yard kTrucks[] = { { -572.0f, 271.8f }, { -194.0f, 208.2f } };

void landmarks(const NewYork& city, Layer& l) {
    auto front = [&](NySite s, float up) {                     // before the west door, on the avenue
        const NyBlock& b = city.site(s);
        return Vec3(b.x0 - 2.0f, up, 0.5f * (b.z0 + b.z1));
    };
    const NyBlock& church = city.site(NySite::Cathedral);
    l.at(K::HourBell, Vec3(church.x0 + 30.0f, 48.0f, 0.5f * (church.z0 + church.z1)), W::Always);

    // Players stand where people pass or wait.
    l.turns(l.at(K::Buckets, front(NySite::Terminal, 0.8f) + Vec3(0, 0, -14.0f), W::Buskers), 210.0f, 60.0f);
    l.turns(l.at(K::Sax, front(NySite::GlassPlaza, 1.4f) + Vec3(0, 0, 18.0f), W::Buskers), 240.0f, 75.0f);
    l.turns(l.at(K::Violin, front(NySite::Library, 1.4f) + Vec3(0, 0, -16.0f), W::Buskers), 260.0f, 60.0f);
    l.turns(l.at(K::Violin, nypark::kBandstand + Vec3(0, 1.6f, 0), W::Buskers), 230.0f, 90.0f);
    l.turns(l.at(K::Sax, Vec3(ny::kShoreX - 9.0f, 1.4f, -30.0f), W::Buskers), 220.0f, 80.0f);

    for (NySite s : { NySite::Terminal, NySite::GlassPlaza, NySite::Museum, NySite::Library }) l.at(K::Murmur, front(s, 1.6f), W::People, 0.8f);
    l.at(K::Murmur, city.site(NySite::Terminal).centre() + Vec3(0, 2.0f, 0), W::People);
    for (NySite s : { NySite::Cathedral, NySite::Library, NySite::Museum, NySite::Courthouse }) l.turns(l.at(K::Pigeons, front(s, 0.3f) + Vec3(0, 0, 11.0f), W::Birds), 90.0f, 40.0f);

    // The market: two who shout across each other, one at the far end, and the crowd.
    const NyBlock& m = city.site(NySite::Market);
    const float z = 0.5f * (m.z0 + m.z1);
    for (int i = 0; i < 3; ++i) l.at(K::MarketCall, Vec3(lerpf(m.x0, m.x1, 0.2f + 0.3f * (float)i), 1.6f, z + (i & 1 ? 9.0f : -9.0f)), W::Shops);
    l.line(K::Murmur, Vec3(m.x0 + 20.0f, 1.6f, z), Vec3(m.x1 - 20.0f, 1.6f, z), W::Shops);
    l.at(K::Clatter, Vec3(0.5f * (m.x0 + m.x1) + 16.0f, 1.2f, z - 6.0f), W::Shops);
}

void park(const NewYork& city, Layer& l) {
    using namespace nypark;
    const Vec3 up(0, 1.2f, 0);
    l.at(K::Organ, kCarousel + Vec3(0, 2.5f, 0), W::Carousel);
    l.at(K::Playground, kPlay + up, W::Play);
    l.at(K::Basketball, kCourt + up, W::Play);
    l.at(K::Murmur, kChess + up, W::Play, 0.6f);
    l.at(K::Murmur, kCarousel + Vec3(9.0f, 1.4f, 0), W::Play, 0.7f);
    l.at(K::Lapping, kPond, W::Always, 0.35f);
    l.at(K::Lapping, kBoathouse, W::Always, 0.4f);
    l.at(K::Dog, kZoo + up, W::Play, 1.0f, (int)CityDog::SeaLion);
    l.at(K::Pigeons, city.blocks().empty() ? kChess : Vec3(0.5f * (ny::kParkX0 + ny::kParkX1), 0.3f, 0.5f * (ny::kParkZ0 + ny::kParkZ1)), W::Birds);
    l.at(K::Pigeons, kChess, W::Birds, 0.8f);
    l.at(K::Dog, kFolly + up, W::Play, 0.9f, (int)CityDog::Hound);
    l.at(K::Dog, kPlay + Vec3(24.0f, 0.5f, 20.0f), W::Play, 0.9f, (int)CityDog::Terrier);
}

void yards(Layer& l) {
    const Vec3 s(kSiteYard.x, 0, kSiteYard.z);
    l.turns(l.at(K::Hammer, s + Vec3(6, 3.0f, -4), W::Work), 45.0f, 20.0f);
    l.turns(l.at(K::Hammer, s + Vec3(-10, 6.0f, -6), W::Work, 0.8f, 1), 30.0f, 50.0f);
    l.turns(l.at(K::Drill, s + Vec3(-4, 3.5f, -5), W::Work), 40.0f, 35.0f);
    l.turns(l.at(K::Drill, s + Vec3(12, 0.3f, 6), W::Work, 0.9f, 1), 35.0f, 55.0f);
    l.at(K::Compressor, s + Vec3(14, 0.8f, 8), W::Work);
    l.turns(l.at(K::ReverseBeep, s + Vec3(0, 1.0f, 11), W::Work), 9.0f, 80.0f);
    for (const Yard& y : kCourts) l.turns(l.at(K::Basketball, Vec3(y.x, 1.0f, y.z), W::Play), 180.0f, 70.0f);
    for (const Yard& y : kSwings) l.at(K::Playground, Vec3(y.x, 1.2f, y.z), W::Play);
    for (const Yard& y : kScrap) {
        l.turns(l.at(K::Hammer, Vec3(y.x, 1.0f, y.z), W::Work, 0.8f, 1), 25.0f, 60.0f);
        l.at(K::Dog, Vec3(y.x + 6.0f, 0.6f, y.z), W::Always, 1.0f, (int)CityDog::Mastiff);
    }
    for (const Yard& y : kTrucks) {
        l.at(K::Clatter, Vec3(y.x, 1.4f, y.z), W::Shops);
        l.at(K::Murmur, Vec3(y.x + 5.0f, 1.5f, y.z), W::Shops, 0.7f);
        l.at(K::MarketCall, Vec3(y.x - 6.0f, 1.8f, y.z), W::Shops, 0.6f);
    }
}

void river(Layer& l) {
    l.line(K::Lapping, Vec3(ny::kShoreX + 1.0f, -0.3f, -940.0f), Vec3(ny::kShoreX + 1.0f, -0.3f, 940.0f), W::Always);
    l.line(K::Lapping, Vec3(ny::kIslandX - ny::kIslandR, 0, -30.0f), Vec3(ny::kIslandX - ny::kIslandR, 0, 30.0f), W::Always);
    int i = 0;
    for (float z = -900.0f; z < 950.0f; z += 205.0f, ++i)
        l.turns(l.at(K::Gulls, Vec3(ny::kShoreX + 14.0f + 9.0f * (float)(i % 3), 7.0f, z), W::Birds), 50.0f, 35.0f);
    // The bridge's suspenders, between the towers and out to the shore.
    l.line(K::CableWind, Vec3(ny::kTowerX0, 38.0f, ny::kCrossZ), Vec3(ny::kTowerX1, 38.0f, ny::kCrossZ), W::Windy);
    // The two expressways never stop, wherever the cars that can be seen are.
    l.line(K::TrafficWash, Vec3(-600.0f, 8.0f, ny::kCrossZ), Vec3(760.0f, 8.0f, ny::kCrossZ), W::Traffic);
    l.line(K::TrafficWash, Vec3(ny::kDriveX, 8.0f, -960.0f), Vec3(ny::kDriveX, 8.0f, 960.0f), W::Traffic);
}

// Grates breathe, some of them steam. Doors and kitchens go with the shops.
void streets(const NewYork& city, Layer& l) {
    int n = 0;
    for (const NyBlock& b : city.blocks()) {
        for (const CityFixture& f : b.fixtures) {
            if (f.kind != FixtureKind::Grate) continue;
            ++n;
            if (n % 9 == 0) l.at(K::Steam, f.base, W::Always, 0.9f);
            else if (n % 5 == 0) l.at(K::Vent, f.base, W::Always);
        }
        // Somebody on this block keeps a dog, and it has the front window.
        const uint32_t h = (uint32_t)((int)b.x0 * 73 + (int)b.z0 * 151);
        if ((b.zone == NyZone::Brownstone || b.zone == NyZone::Tenement) && h % 3u == 0)
            l.at(K::Dog, Vec3(lerpf(b.x0, b.x1, 0.3f), 5.0f, h & 8u ? b.z0 : b.z1), W::Always, 0.7f, (int)(h / 3u % 3u));
    }
    int i = 0;
    for (const NyShopLot& s : city.shopLots()) {
        const Vec3 mid(0.5f * (s.at.x0 + s.at.x1), 1.2f, 0.5f * (s.at.z0 + s.at.z1));
        const Vec3 half(0.5f * (s.at.x1 - s.at.x0), 0, 0.5f * (s.at.z1 - s.at.z0));
        l.at(K::ShopDoor, mid + half * s.out, W::Shops);
        if (++i % 5 < 2) {                                      // two in five feed people
            l.at(K::Clatter, mid - half * s.out * 0.4f, W::Shops);
            l.at(K::Murmur, mid, W::Shops, 0.55f);
        }
    }
}

} // namespace

void cityPlaces(const NewYork& city, std::vector<CityPlace>& out) {
    Layer l{ out };
    landmarks(city, l);
    park(city, l);
    yards(l);
    river(l);
    streets(city, l);
}

} // namespace pm
