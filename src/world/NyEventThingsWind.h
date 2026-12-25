// =============================================================================
//  NyEventThingsWind.h - what the wind has got hold of.
//
//  Newspapers, leaves and bags about the feet, steam out of the grates in the road,
//  washing on the roofs, the town's flag on its poles. The wind and the rain are the
//  weather's; the gusts in between are made here, and they travel: a street's litter
//  gets up at one end and settles at the other.
//
//  Flags and washing are pieces hung edge to edge, each a function of the time. The
//  litter is thrown about in fixed steps and shown between two of them.
// =============================================================================
#pragma once
#include <vector>
#include "NyDetail.h"
#include "StandTops.h"

namespace pm {

class WindBlown : public NyMover {
public:
    enum Model { Paper = 0, PaperBall, LeafA, LeafB, Bag, Grate, Pole, Flag0, Flag5 = Flag0 + 5, LinePost, Line, Cloth0, Cloth7 = Cloth0 + 7, Models };

    WindBlown();
    void init(const NewYork& city, const StandTops& tops, uint32_t seed = 0x11FFu);
    // Every frame before update(): metres a second, and 0..1.
    void weather(const Vec3& wind, float rain) { m_wind = wind; m_rain = rain; }
    // A car goes by, somebody runs through: what lies there flies up behind them.
    void wake(const Vec3& pos, const Vec3& vel, float radius);
    void update(double seconds, float hour, const Vec3& eye) override;

    struct Puff { Vec3 pos, vel; float size, alpha, rnd; };
    const std::vector<Puff>& steam() const { return m_steam; }                  // for Renderer::drawParticles, kind 3
    // The wind at a place and a time, gusts and all.
    Vec3 at(const Vec3& p, double seconds) const;

    struct Scrap {
        Vec3  pos, was, vel;
        float yaw = 0, pitch = 0, roll = 0, yawWas = 0, pitchWas = 0, rollWas = 0;
        float spin = 0, wet = 0;
        int   kind = 0;
        uint32_t rng = 1;
        bool  rests = true;
    };
    const std::vector<Scrap>& scraps() const { return m_scraps; }
    struct Mast { Vec3 at; float high; };
    struct Washing { Vec3 a, b; uint32_t seed; };       // the line's two ends, at the top of its posts
    const std::vector<Vec3>& grates() const { return m_grates; }
    const std::vector<Mast>& masts() const { return m_masts; }
    const std::vector<Washing>& washing() const { return m_washing; }

    int   most = 70;                     // scraps about
    float reach = 38.0f;                 // ... and how far from the eye

private:
    bool solid(const Vec3& p) const { return m_tops->wallBetween(p.x, p.z, p.x, p.z, p.y); }
    float floor(const Vec3& p) const;
    void drop(Scrap& s, const Vec3& eye, bool anywhere);
    void step(Scrap& s, double seconds);
    void flags(double seconds, const Vec3& eye);
    void clothes(double seconds, const Vec3& eye);
    void vents(double seconds, const Vec3& eye);

    const StandTops* m_tops = nullptr;
    const NewYork* m_city = nullptr;
    std::vector<Scrap> m_scraps;
    std::vector<Vec3> m_grates;
    std::vector<Mast> m_masts;
    std::vector<Washing> m_washing;
    std::vector<Puff> m_steam;
    struct Wake { Vec3 pos, vel; float radius; };
    std::vector<Wake> m_wakes;
    Vec3   m_wind = Vec3(2, 0, 1);
    float  m_rain = 0.0f;
    double m_then = -1.0, m_left = 0.0;
    uint32_t m_rng = 1;
};

} // namespace pm
