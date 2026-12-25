// =============================================================================
//  ChatterWay.h - the way to a place, as somebody in the street would tell it.
//
//  The places are the district's own labels: stations, buildings, piers, the park.
//  The way is CityMap's, over the streets that are there; here it becomes legs - which
//  street, which way, how many blocks, which hand one turns to - and the legs become
//  sentences short enough to stand over a head.
//
//  Whoever is joking sends one the wrong way at the first corner. That is a choice of
//  whoever asks for the words, never of this.
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "../core/Math.h"

namespace pm {

class CityMap;
class NewYork;
class RoadNet;

struct ChatPlace {
    enum Kind : int { Sight = 0, Subway, El, Pier } kind = Sight;
    std::string name;                  // "Tannery Market"
    std::string say;                   // "the subway at Cathedral"
    Vec3 pos;
};
struct ChatLeg {
    std::string street;                // as the sign has it
    Vec3  dir;                         // unit, along an axis of the grid mostly
    int   blocks = 0;                  // junctions passed or reached
    int   turn = 0;                    // into it: -1 left, 1 right, 0 the first one or straight on
    float metres = 0.0f;
};
struct ChatRoute {
    std::vector<ChatLeg> legs;
    float metres = 0.0f;
    int   side = 0;                    // the place is then on this hand; 0: ahead
    float off = 0.0f;                  // and so many metres from the last street: parks and beaches have none
    bool  found = false, here = false, river = false;       // river: it is on the other bank
    bool  kings = false;               // in the second borough, where uptown means nothing
};

class ChatterWay {
public:
    // `labels`: NewYork::labels() has them all once the parts are in. The map needs its roads set.
    void init(const NewYork& city, const RoadNet& net, const CityMap& map);
    const std::vector<ChatPlace>& places() const { return m_places; }
    // What one would ask for here: the nearest station of each railway, then sights,
    // `most` numbers of places(), nobody's own doorstep among them.
    std::vector<int> suggest(const Vec3& from, int most) const;
    // The marker of the map, as a place too: the number to ask with, after all others.
    void setMarker(bool on, const Vec3& pos);
    int  marker() const { return m_marked ? (int)m_places.size() - 1 : -1; }

    ChatRoute find(const Vec3& from, const Vec3& to) const;
    // The street somebody stands in, "Fifth Avenue"; empty when in none.
    std::string street(const Vec3& p) const;
    // `look`: where the asker faces, for "behind you". `wrong`: the first turn goes the
    // other way, or, with no turn in it, the first leg does.
    std::vector<std::string> words(const ChatRoute& r, const std::string& what, const Vec3& look, bool wrong, uint32_t seed) const;
    // The legs that `wrong` describes, for whoever wants to follow them.
    static ChatRoute twisted(ChatRoute r);

private:
    const RoadNet* m_net = nullptr;
    const CityMap* m_map = nullptr;
    std::vector<ChatPlace> m_places;
    bool m_marked = false;
};

} // namespace pm
