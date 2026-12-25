// =============================================================================
//  SoulLegs.h - which of the nine thousand one sees, and why they are there.
//
//  Souls live by the clock: from door to door takes them ten minutes of the day, which
//  is ten seconds of the player's. Nobody can walk that fast. So somebody who sets out
//  within sight gets a body from Minds which walks the way at a walker's pace, and the
//  life goes on ahead of it by the clock. When the body has come to its bench or its
//  coffee it looks where its soul has got to by now, and goes there. A body is never
//  ahead of its soul, never in two places, and vanishes only through a door, down a
//  stair or far away.
//
//      legs.init(souls, minds);           minds.setLegs(&legs);
//      each frame, after souls.update:    legs.update(feed)          // who has just set out
//      Minds asks:                        cast, next, gone, knows
//
//  With a child or a grandfather along they are company, as everywhere in Minds.
// =============================================================================
#pragma once
#include <deque>
#include <unordered_map>
#include <vector>
#include "Minds.h"
#include "Soul.h"

namespace pm {

class SoulLegs {
public:
    static constexpr uint32_t kKeys = 0x53000000u;
    float strangers = 0.22f;                   // of those one sees, so many are from elsewhere and have no soul

    void init(Souls& souls, const MindsNet& net, const MindsPlaces& places);
    // `clock`: hours of the day that go by in a second; 0 when it stands still.
    void update(const MindFeed& f, float clock);

    static uint32_t keyOf(int soul) { return kKeys + (uint32_t)soul; }
    // -1: whoever it is has none.
    int      soulOf(uint32_t key) const { const uint32_t n = key - kKeys; return m_souls && n < (uint32_t)m_souls->all().size() ? (int)n : -1; }
    const Souls& souls() const { return *m_souls; }
    Souls&   souls() { return *m_souls; }
    bool     ready() const { return m_souls != nullptr; }

    // What the body is about, which may be an hour behind its soul.
    struct Errand { SoulAim aim = SoulAim::None; int from = -1, to = -1, who = kSoulNobody; double at = 0.0; bool late = false; };
    const Errand* errand(int soul) const { const auto i = m_out.find(soul); return i == m_out.end() ? nullptr : &i->second; }
    std::string says(int soul) const;          // "to work, and I am late"

    // ---- for Minds ----
    bool cast(Minds& m, uint32_t n, bool fresh);           // somebody new who has a soul, with whoever is with them
    bool next(Minds& m, MindPerson& p);                    // done with that: what now? false: nothing one could see
    void gone(const MindPerson& p);
    bool knows(uint32_t a, uint32_t b, float& warm) const; // would they stop for each other?
    void met(uint32_t a, uint32_t b, float seconds);       // they have
    // ... and how it went, the last few of them by a number that only grows: SoulTalk lets one hear it.
    struct Met { Souls::Chat how; double at = 0.0; float seconds = 0.0f; };
    static constexpr size_t kMets = 32;
    size_t mets() const { return m_metN; }
    const Met& metAt(size_t i) const { return m_met[i % kMets]; }

    struct Counts { long long cast = 0, doors = 0, stairs = 0, edge = 0, there = 0, refused = 0, next = 0, chats = 0, company = 0, strangers = 0; } counts;

private:
    struct Trip { int soul; int from, to; double at, t0; };
    bool give(Minds& m, int soul, int from, int to, bool fresh, SoulAim aim, int who);
    MindRole roleOf(const Soul& s, SoulAim aim, int kids) const;
    void dress(MindPerson& p, const Soul& s) const;
    bool lead(Minds& m, MindPerson& p, int soul, int to, bool there);
    bool edge(Minds& m, MindPerson& p, const Vec3& from, const Vec3& to, bool fresh) const;
    void company(Minds& m, MindPerson& boss, const std::vector<int>& who);
    void  onTheWay(Minds& m, MindPerson& p, const Soul& s, const Vec3& to) const;        // a coffee, a window, a bench for a minute
    float stays(const Soul& s) const;          // seconds of the player's until they are off again
    bool fits(int soul, float reach, float& ago) const;    // their last way leads past here, and nobody has seen it yet
    void gather(float reach);

    Souls* m_souls = nullptr;
    const MindsNet* m_net = nullptr;
    const MindsPlaces* m_places = nullptr;
    MindFeed m_f;
    float    m_clock = 0.025f;
    size_t   m_read = 0;                       // of the trips of Souls
    std::deque<Trip> m_trips;                  // near here, and not shown yet
    // When there are too few: whose way has led past here in the last hours. Looked for all
    // the time, a hundred people a frame.
    std::deque<int> m_pool;
    size_t   m_scan = 0;
    Met      m_met[kMets];
    size_t   m_metN = 0;
    uint32_t m_filled = 0;                     // the frame the street was last filled in
    Vec3     m_poolEye;
    std::unordered_map<int, Errand> m_out;     // whoever has a body
    std::unordered_map<int, double> m_shown;   // the step they have been shown for
    std::unordered_map<int, int> m_pramOf;     // who lies in whose pram
};

} // namespace pm
