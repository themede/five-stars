// =============================================================================
//  SoulYou.h - what they make of the player: who knows him, by what, and what they hold
//  for or against him.
//
//  There is no fame here that everybody shares. The baker knows his face because he comes
//  every morning; the woman at number nine has heard of a man in a red jacket, and it is a
//  red jacket that is coming up the street; her neighbour was there. Somebody who has only
//  a description loses him when he changes his coat.
//
//      SoulFace      one soul's own record of him: face, name, clothes, and five feelings
//      knows()       would they know him now, as he looks and in this light, and by what
//      regard()      what they hold of him: what he did to them, and what they believe he did
//      deed()        he has done something to one of them, or for them
//
//  Trust, thanks, fear and grudge are not one number. A man who has been robbed and then
//  been given his money back is grateful, and crosses the street.
// =============================================================================
#pragma once
#include <string>
#include <unordered_map>
#include "SoulKnow.h"

namespace pm {

// How he looks now.
struct SoulSeen {
    int   coat = -1, paint = -1;         // paint: of the car he sits in; -1 on foot
    bool  driving = false, armed = false, hidden = false;            // hidden: a hood, a helmet: no face
    int   stars = 0;
};

struct SoulFace {
    float face = 0.0f;                   // 0 never seen .. 1 like a brother's
    float like = 0.0f, trust = 0.2f;
    float thanks = 0.0f, grudge = 0.0f, fear = 0.0f;                 // 0..1
    int8_t coat = -2, paint = -1;        // what he wore last time
    bool  name = false;                  // they have been told his name
    uint8_t met = 0;                     // on how many days
    int16_t day = -100;
    double at = -1e6;
    int   debt = 0;                      // dollars he owes them; less than nothing: they owe him
    int   why = -1;                      // the last deed: SoulDeed
};

enum class SoulDeed : uint8_t {
    Bump = 0, Knocked, Struck, Threatened, ShotAt, Robbed, Insulted, Greeted, Praised, Helped, HelpedMine, HurtMine, Paid, Overpaid, Gift, Listened, Waited, WayGiven, Saved, DroveAt, Splashed,
    Frightened, Stared, Returned, Cheated, Kept, Broke, Count
};
constexpr int kSoulDeeds = (int)SoulDeed::Count;
struct SoulDeedInfo { const char* did; float like, trust, thanks, grudge, fear, face; };   // "he knocked me down"; to them: "you ..."
const SoulDeedInfo& soulDeedInfo(SoulDeed d);

enum class SoulKnowsBy : uint8_t { Not = 0, Looks, Car, Face, Name };

class SoulYou {
public:
    void init(Souls& souls, SoulKnow& know);
    void update();                       // what has come to their ears since

    void deed(int soul, SoulDeed d, float size = 1.0f, const SoulSeen* seen = nullptr);
    void sees(int soul, const SoulSeen& seen, float away, float seconds);                  // he is in front of them: a face is learnt by looking
    void learnsName(int soul) { m_of[soul].name = true; }
    void repaid(int soul) { m_of[soul].thanks *= 0.45f; }
    void forgives(int soul, float share) { SoulFace& f = m_of[soul]; f.grudge *= 1.0f - share; f.fear *= 1.0f - 0.7f * share; f.like += share * 0.15f * (1.0f - f.like); }

    struct Who { SoulKnowsBy by = SoulKnowsBy::Not; float sure = 0.0f; int fact = -1; };    // fact: what they have heard, if that is what they know him by
    Who   knows(int soul, const SoulSeen& seen, float away, float light = 1.0f) const;
    struct Regard { float good = 0.0f, fear = 0.0f, thanks = 0.0f, grudge = 0.0f, trust = 0.2f; int fact = -1; };   // good: -1 .. 1 all in all; fact: the heaviest thing they believe of him
    Regard regard(int soul) const;       // ... of whom they take him to be
    const SoulFace* face(int soul) const { const auto i = m_of.find(soul); return i == m_of.end() ? nullptr : &i->second; }
    size_t known() const { return m_of.size(); }

    // Round a place: what is thought of him there, by those who live there.
    float  quarter(const Vec3& at, float radius = 250.0f) const;
    void   day();                        // once in the small hours: what fades

    std::string save() const;
    bool  load(const std::string& text, double shift = 0.0);

    struct Counts { long long deeds = 0, faces = 0, heard = 0; } counts;

private:
    SoulFace& of(int soul);
    Souls* m_souls = nullptr;
    SoulKnow* m_know = nullptr;
    std::unordered_map<int, SoulFace> m_of;
    int m_day = -1000;
};

} // namespace pm
