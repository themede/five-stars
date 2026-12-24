// =============================================================================
//  PhysEvents.h - what there was to hear: thuds, scrapes, rolling, splashes.
//
//  The solver has hundreds of contacts a step, and a crate that settles on its
//  four corners makes dozens of little ones. An ear hears three or four. So a
//  contact becomes an event only if there is energy in it, and only if it is
//  not drowned by a louder one the same thing made a moment ago: the ear
//  itself forgets a thud in about a fifth of a second.
//
//    Impact:   energy of the blow in joules (the two weights as they are at
//              that point, and their closing speed), where, and both materials.
//    Scrape, roll: a start, then a strength that goes on changing (rubs()),
//              then a stop. Strength is watts: friction times how fast it slips.
//    Splash:   from Buoyancy, with the energy the water got.
//
//  Read events() once a frame and clear() it. Nothing here plays a sound or
//  makes dust: energy and materials are what those need to choose.
// =============================================================================
#pragma once
#include <vector>
#include "Buoyancy.h"
#include "PhysMaterial.h"
#include "Prop.h"

namespace pm {

enum class PhysEventKind : uint8_t { Impact, ScrapeStart, ScrapeStop, RollStart, RollStop, Splash };

struct PhysEvent {
    PhysEventKind kind = PhysEventKind::Impact;
    PropHandle prop;                // whose sound it is
    PropHandle other;               // the prop it met, if it was one
    PhysMat mat = PhysMat::Default, otherMat = PhysMat::Default;
    Vec3  at, normal = Vec3(0, 1, 0);
    float energy = 0.0f;            // J (impact, splash)
    float speed = 0.0f;             // m/s they closed at, or slip at
};

// A scrape or a roll that is going on.
struct PhysRub {
    PropHandle prop;
    bool    rolling = false;
    PhysMat mat = PhysMat::Default, otherMat = PhysMat::Default;
    Vec3    at;
    float   speed = 0.0f;           // m/s
    float   power = 0.0f;           // W
};

// 0..1 the way an ear has it, by decades: 0 = a millijoule, 1 = a kilojoule.
// Good for watts too.
float physLoud(float joules);

class PhysEvents : public PhysStepHook {
public:
    ~PhysEvents() override { shutdown(); }
    // After PropWorld (and Buoyancy, whose splashes it takes over).
    void init(PropWorld& props, Buoyancy* water = nullptr);
    void shutdown();

    const std::vector<PhysEvent>& events() const { return m_events; }     // since the last clear()
    const std::vector<PhysRub>&   rubs() const { return m_rubs; }         // going on now
    void clear() { m_events.clear(); }

    // An impact below this is not worth a sound: a pencil dropped from 10 cm.
    float leastEnergy = 0.004f;     // J
    float leastSpeed = 0.12f;       // m/s

    void beforeStep(float) override {}
    void afterStep(float dt) override;

private:
    struct Channel {                // one of a prop's two: scraping, rolling
        float raw = 0.0f, rawV = 0.0f;      // this look's
        float power = 0.0f, speed = 0.0f;   // smoothed
        float held = 0.0f;                  // s over the threshold, or under it
        bool  on = false;
        PhysMat other = PhysMat::Default;
        Vec3  at;
    };
    struct Side {
        uint32_t gen = 0;
        float  loud = 0.0f;                 // J of its last event
        double when = -1.0;
        bool   listed = false;              // in m_busy
        Channel ch[2];
    };
    Side& side(PropHandle h);
    void impact(const RigidContact* c, int n);
    void rub(const RigidContact* c, int n, float dt);
    void settle(float dt);
    void push(const PhysEvent& e);
    PhysMat groundAt(const Vec3& p) const;
    PhysMat otherOf(const RigidContact& c, const Vec3& p) const;

    PropWorld* m_props = nullptr;
    Buoyancy*  m_water = nullptr;
    std::vector<PhysEvent> m_events;
    std::vector<PhysRub>   m_rubs;
    std::vector<Side>      m_sides;         // by prop slot
    std::vector<int>       m_busy;          // slots with a channel to look after
    int m_step = 0;
};

} // namespace pm
