// =============================================================================
//  SoulCity.h - all of the souls' things in one, as the game holds them.
//
//      city.init(minds);                                 made on a thread of its own, half a minute of nobody waiting
//      each frame, before minds.update:  city.update(feed, dt)
//      city.did(PoliceAct::Shot, where);                 the player has done something: who saw it, and what
//      city.seen(SoulTale::Crash, where, 0.6f);          something else has happened in the street
//      city.deed(key, SoulDeed::Helped);                 he has done it to, or for, one of those one sees
//
//  Until it is ready the street is peopled by strangers, as it was before.
//
//  The game counts its days from its own beginning and may be at the hundredth; the souls
//  begin in the week they are made in. The difference is kept here, in whole weeks.
// =============================================================================
#pragma once
#include <atomic>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include "CityPoliceLaw.h"
#include "Minds.h"
#include "SoulKnow.h"
#include "SoulLegs.h"
#include "SoulWitness.h"
#include "SoulYou.h"

namespace pm {
class Psyche;
struct PsyPerson;

struct SoulCityFeed {
    const MindFeed* mind = nullptr;
    float  clock = 0.0f;                 // hours of the day a second; 0 when it stands still
    int    year = 290;                   // day of the year of day 0
    float  snow = 0.0f, fog = 0.0f;
    SoulSeen him;
    bool   aiming = false, quiet = false;
    uint32_t plate = 0;
    std::vector<Vec3> officers;          // who may ask a question
};

// One of those who can be seen and who live here.
struct SoulNear {
    int      soul = -1;
    uint32_t key = 0, life = 0;
    Vec3     pos;
    float    yaw = 0.0f, high = 1.75f, away = 0.0f, speed = 0.0f;       // away: from the player
    bool     busy = false, walks = true, phone = false, sits = false;
    int      nook = -1;                  // under the same awning
    uint32_t pair = 0, mate = 0;         // two who stand or sit together share a pair; mate: whoever goes with them
};

class SoulCity {
public:
    SoulCity() = default;
    ~SoulCity();
    SoulCity(const SoulCity&) = delete;
    SoulCity& operator=(const SoulCity&) = delete;

    void init(Minds& minds, int day = 0, float hour = 8.0f, uint32_t seed = 0x50A15u);
    bool ready() const { return m_ready; }
    void wait();                         // for tests, and for a save that is loaded at once
    void update(const SoulCityFeed& f, float dt);
    // Whether one sees the other: walls are none of our business. May be left out.
    std::function<bool(const Vec3& eye, const Vec3& at)> clear;

    // ---- what happens in the street ----
    int  did(PoliceAct a, const Vec3& where, float severity = 1.0f, uint32_t victim = 0);
    int  seen(SoulTale t, const Vec3& where, float size, float amount = 0.0f);
    void deed(uint32_t key, SoulDeed d, float size = 1.0f);
    void fromPsyche(Psyche& p);          // what he has done to them, as Psyche found it out
    void toPsyche(std::vector<PsyPerson>& people) const;             // who they are, so that nobody has two characters

    // ---- the police ----
    // Does this one ring? `look` and `where` become what he says.
    bool testify(int soul, PoliceAct a, PoliceLook& look, Vec3& where);
    struct Statement { PoliceAct act; PoliceLook look; Vec3 where; int soul; };
    bool take(Statement& s);

    const std::vector<SoulNear>& near_() const { return m_near; }
    const SoulNear* nearOf(int soul) const { for (const SoulNear& n : m_near) if (n.soul == soul) return &n; return nullptr; }
    std::string page(int soul) const;    // all there is to say about one
    const SoulSeen& him() const { return m_f.him; }
    const std::vector<Vec3>& officers() const { return m_f.officers; }

    std::string save() const;
    bool  load(const std::string& text);

    Souls souls;
    SoulLegs legs;
    SoulKnow know;
    SoulYou you;
    SoulWitness witness;
    struct Cost { double last = 0.0, mean = 0.0, worst = 0.0; } cost;

private:
    void make(SoulGround ground, std::vector<SoulKnown> known, uint32_t seed, double until);
    void attach();
    int  placeAt(const Vec3& p) const;
    void listen();
    double soulTime() const { return 24.0 * (m_day - m_off) + m_hour; }

    Minds* m_minds = nullptr;
    std::thread m_thread;
    std::atomic<bool> m_made{ false };
    bool   m_ready = false;
    int    m_day = 0, m_off = 0;
    float  m_hour = 8.0f;
    double m_askAt = 0.0;
    SoulCityFeed m_f;
    MindFeed m_mind;
    std::vector<SoulNear> m_near;
    std::vector<Statement> m_said;
    struct Lately { SoulTale tale; Vec3 where; int fact; double seconds; };
    std::vector<Lately> m_lately;
    struct Later { double at; int fact; float share; };
    std::vector<Later> m_later;          // the radio takes an hour
    std::string m_pending;
};

} // namespace pm
