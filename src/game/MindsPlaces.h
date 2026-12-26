// =============================================================================
//  MindsPlaces.h - what there is to go to.
//
//  Doors above all. Where a room of the district has an opening on the pavement, the
//  door is that opening, felt out from the street; the other houses have theirs in the
//  middle of the front, where Facades draws it, some with a stoop before it. Then the
//  subway's stairs, the buses' stops, benches, stalls, shop windows, corners by a
//  door to smoke in, and the places a thing is best looked at from.
//
//  Each place is tied to the stretch of pavement it is reached from, and like it lies on
//  the flat plan: y is the height over the ground there (MindsNet.h).
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include "MindsNet.h"
#include "Shops.h"

namespace pm {

struct NyDetail;
class CityFleet;

enum class MindPlace : uint8_t {
    House = 0, Office, Works, Shop, Eatery, Bar, School, Hall, Church,      // doors
    Stairs, Stop, Bench, Stall, Window, Nook, Sight, Count                  // Nook: by a wall. Sight: a place to look from
};
constexpr int kMindPlaces = (int)MindPlace::Count;
constexpr bool mindDoor(MindPlace p) { return p <= MindPlace::Church; }
const char* mindPlaceName(MindPlace p);

struct MindSpot {
    MindPlace kind = MindPlace::House;
    Vec3  at;                      // where one stands before it: on the pavement
    Vec3  face;                    // the way one looks there, unit; for a door: in
    Vec3  in;                      // a door: behind it. Stairs: down where nobody sees one any more. Bench: under the hips
    float high = 0.0f;             // how high the sill is,
    float rise0 = 0.0f, rise1 = 0.0f;       // and between how many metres from `at` one climbs to it
    bool  room = false;            // somewhere one can be seen inside
    float from = 0.0f, to = 0.0f;  // open; the same: always
    int   shop = -1;               // ShopKind, for a shop, an eatery, a bar
    int   owner = -1;              // a window's or a nook's door; a stop's line
    float weight = 1.0f;
    uint32_t seed = 1;
    MindSpotOn on;
    std::string name;
    std::vector<Vec3> line;        // where those stand who wait their turn, the first behind `at`
    bool  open(float hour) const { ShopHours h; h.from = from; h.to = to; return h.open(hour); }
    float climb(float metres) const { return high * saturate((metres - rise0) / (rise1 - rise0 + 1e-3f)); }
    float yaw() const { return std::atan2(face.x, face.z); }
};

class MindsPlaces {
public:
    // `fleet` may be null: no stops then.
    void build(const NewYork& city, const NyDetail& detail, const MindsNet& net, const CityFleet* fleet, uint32_t seed);

    const std::vector<MindSpot>& all() const { return m_all; }
    const MindSpot& at(int i) const { return m_all[(size_t)i]; }
    int  count(MindPlace p) const { return (int)m_of[(int)p].size(); }
    const std::vector<int>& of(MindPlace p) const { return m_of[(int)p]; }

    // Numbers of places within `radius` of p, of any kind.
    void around(const Vec3& p, float radius, std::vector<int>& out) const;
    // One of a kind between two distances, open at `hour`, on the same piece of ground; by a
    // number. Nearer ones are likelier. -1: none.
    int  pick(MindPlace kind, const Vec3& p, float least, float most, float hour, uint32_t n, int piece = -1) const;
    int  pickShop(int shop, const Vec3& p, float least, float most, float hour, uint32_t n) const;
    int  nearest(MindPlace kind, const Vec3& p, float most, float hour = -1.0f) const;

private:
    void doors(const NewYork& city, const NyDetail& detail, uint32_t seed);
    void openings(const NyDetail& detail, uint32_t seed);
    void street(const NewYork& city, const CityFleet* fleet, uint32_t seed);
    void sights(const NewYork& city, uint32_t seed);
    void beside(uint32_t seed);
    void queue(MindSpot& s, const Vec3& along, int most) const;
    bool tie(MindSpot& s, float within) const;
    int  put(MindSpot s);
    void tread(MindSpot& s) const;             // where its steps really are
    bool doorNear(const Vec3& p, float within) const;

    const MindsNet* m_net = nullptr;
    std::vector<MindSpot> m_all;
    std::vector<int> m_of[kMindPlaces];
    std::vector<std::vector<int>> m_cells;                    // by 32 m squares, hashed
};

} // namespace pm
