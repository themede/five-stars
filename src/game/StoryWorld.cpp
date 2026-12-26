// StoryWorld.cpp - the story's names for places, found in the live district. See Story.h.
//
// Nothing here is a coordinate to go to: every row says what a place is called in the
// district and how to ask for it. What has no such name any more falls back on the
// street door of the building it was in, so that a mission can still be finished.
#include "Story.h"
#include "../world/LandHeight.h"
#include "../world/NewYork.h"
#include "../world/NyDetail.h"
#include "../world/NyElevated.h"
#include "../world/NySubway.h"
#include "../world/Roads.h"
#include "../world/Sidewalks.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace pm {
namespace {
constexpr float kCell = 8.0f;
constexpr float kBody = 0.30f, kHead = 1.80f, kStepUp = 0.45f;
}

enum class How : int {
    Spot = 0,        // an NyPlace whose name begins so
    Door,            // the pavement before a landmark
    Label,           // room to stand near a name on the map
    Quay,            // on the river walk
    Stop,            // a bus stop near x, z
    Mouth,           // the top of a subway stair
    Under,           // a subway platform
    Up,              // a platform of the elevated railway, by its number
    Sight,           // where to take a picture of it from
    Corner,          // the pavement nearest x, z
    Lane             // the road at x, y, z, for wheels only
};
struct StoryWorld::Rule {
    const char* key;
    const char* name;
    How how;
    const char* what;
    float x = 0.0f, z = 0.0f;     // near here, when there are several
    const char* door = nullptr;   // the landmark to fall back on
    float y = 0.0f;
};

const std::vector<StoryWorld::Rule>& StoryWorld::rules() {
    static const std::vector<Rule> all = {
        // ---- the Halloran Building, and the paper in it ----
        { "lantern",         "the Evening Lantern, fifth floor of the Halloran Building", How::Spot, "Tomorrow's front page", 0, 0, "Halloran" },
        { "lantern.files",   "the picture files of the Evening Lantern", How::Spot, "Fires, 1901", 0, 0, "Halloran" },
        { "halloran.door",   "the door of the Halloran Building", How::Door, "Halloran" },
        { "halloran.roof",   "the Crow's Nest, on the roof of the Halloran Building", How::Spot, "The Crow's Nest", 0, 0, "Halloran" },
        // ---- the terminal ----
        { "terminal.clock",  "the clock in Harlan Terminal", How::Spot, "Meet me under", 0, 0, "Harlan" },
        { "terminal.board",  "the departures board in Harlan Terminal", How::Spot, "Departures", 0, 0, "Harlan" },
        { "terminal.oyster", "the Oyster Rooms under Harlan Terminal", How::Spot, "Oyster bar", 0, 0, "Harlan" },
        { "terminal.bags",   "the baggage office in Harlan Terminal", How::Spot, "Baggage office", 0, 0, "Harlan" },
        // ---- the library ----
        { "library.desk",    "the issue desk of the Aldersey Library", How::Spot, "Issue desk", 0, 0, "Aldersey" },
        { "library.papers",  "the bound newspapers in the Aldersey Library", How::Spot, "Bound newspapers", 0, 0, "Aldersey" },
        { "library.maps",    "the map room of the Aldersey Library", How::Spot, "The great globe", 0, 0, "Aldersey" },
        { "library.returns", "the returns desk of the Aldersey Library", How::Spot, "Returns", 0, 0, "Aldersey" },
        // ---- the court house ----
        { "court.door",      "the steps of the Vandermeer Court House", How::Door, "Vandermeer Court" },
        { "court.rotunda",   "the rotunda of the Court House", How::Spot, "Look up.", 0, 0, "Vandermeer Court" },
        { "court.gallery",   "the gallery over the rotunda", How::Spot, "The rotunda from", 0, 0, "Vandermeer Court" },
        { "court.law",       "the law library of the Court House", How::Spot, "County reports", 0, 0, "Vandermeer Court" },
        { "court.clerk",     "the clerk's office in the Court House", How::Spot, "Clerk of the court", 0, 0, "Vandermeer Court" },
        { "court.bench",     "Part I of the Court House", How::Spot, "Judge Orme will", 0, 0, "Vandermeer Court" },
        // ---- the cathedral ----
        { "church.door",     "the steps of St Aldric's", How::Door, "St Aldric" },
        { "church.sea",      "the candles for those at sea, St Aldric's", How::Spot, "Light a candle for those", 0, 0, "St Aldric" },
        { "church.choir",    "the choir stalls of St Aldric's", How::Spot, "The choir stalls", 0, 0, "St Aldric" },
        { "church.bells",    "the ringers' floor of St Aldric's", How::Spot, "Eight bells", 0, 0, "St Aldric" },
        { "church.notices",  "the notices by the door of St Aldric's", How::Spot, "Notices: bells", 0, 0, "St Aldric" },
        // ---- the market ----
        { "market.flowers",  "Rosa's flower stall in Tannery Market", How::Spot, "Rosa, cut flowers", 537, -523, "Tannery" },
        { "market.gallery",  "the gallery over Tannery Market", How::Spot, "The whole market", 0, 0, "Tannery" },
        { "market.soup",     "the Upstairs Kitchen in Tannery Market", How::Spot, "Upstairs Kitchen", 0, 0, "Tannery" },
        { "market.tuns",     "the cellar of Tannery Market", How::Spot, "Six tuns", 0, 0, "Tannery" },
        { "market.fish",     "Hale's fish stall in Tannery Market", How::Spot, "Hale, fish", 0, 0, "Tannery" },
        { "market.coffee",   "the coffee stall in Tannery Market", How::Spot, "Burnt Bean", 0, 0, "Tannery" },
        { "market.door",     "the front of Tannery Market", How::Door, "Tannery" },
        // ---- the towers ----
        { "club",            "the Cumulus Club, fortieth floor of Castellane Tower", How::Spot, "The river, from the club", 0, 0, "Castellane" },
        { "club.lobby",      "the lobby of Castellane Tower", How::Spot, "The painted ceiling", 0, 0, "Castellane" },
        { "club.door",       "the door of Castellane Tower", How::Door, "Castellane" },
        { "deck",            "the observatory of the Vandermeer Building", How::Spot, "Telescope", 27.5f, -28.0f, "Vandermeer Building" },
        { "deck.west",       "the west side of the observatory, Vandermeer Building", How::Spot, "Telescope", 0, -40, "Vandermeer Building" },
        { "spire.lobby",     "the lobby of the Vandermeer Building", How::Spot, "The tower in steel", 0, 0, "Vandermeer Building" },
        { "plaza.model",     "the model in the lobby of Thorne Plaza", How::Spot, "Model of the plaza", 0, 0, "Thorne" },
        { "plaza.pool",      "the Birch Room, under Thorne Plaza", How::Spot, "The pool", 0, 0, "Thorne" },
        { "plaza.door",      "the front of Thorne Plaza", How::Door, "Thorne" },
        // ---- the museum ----
        { "museum.hall",     "the great hall of the Ashgrove Museum", How::Spot, "Plan of the museum", 0, 0, "Ashgrove" },
        { "museum.sea",      "the sea pictures in the Ashgrove Museum", How::Spot, "Harbour, evening", 0, 0, "Ashgrove" },
        { "museum.wax",      "the still lifes in the Ashgrove Museum", How::Spot, "Seven fruits", 0, 0, "Ashgrove" },
        { "museum.door",     "the steps of the Ashgrove Museum", How::Door, "Ashgrove" },
        // ---- the river ----
        { "ferry",           "the Kings Ferry house, on the river walk", How::Quay, "Kings Ferry" },
        { "ferry.south",     "the river walk south of the ferry house", How::Quay, "", 752, -90 },
        { "meridian",        "the barque Meridian, on the river walk", How::Quay, "Barque Meridian", 752, -210 },
        { "pier17",          "Pier 17", How::Quay, "Pier 17", 752, -240 },
        { "stevens",         "Stevens Dock", How::Quay, "Stevens Dock", 752, -780 },
        { "basin",           "Kings Basin Marina", How::Quay, "Kings Basin", 752, 480 },
        // ---- the railways ----
        { "cooper.stair",    "the gated stair of Cooper Gate, Fifth Avenue and 23rd Street", How::Mouth, "COOPER GATE", 0, 0, "Halloran" },
        { "cooper.hall",     "the ticket hall of Cooper Gate", How::Spot, "The clerk went home", 0, 0, "Halloran" },
        { "cooper",          "the closed platform of Cooper Gate", How::Spot, "Cooper Gate, closed", 0, 0, "Halloran" },
        { "cooper.marks",    "the night gang's room, north of Cooper Gate", How::Spot, "Four hundred nights", 0, 0, "Halloran" },
        { "sub.terminal",    "the subway platform under Harlan Terminal", How::Under, "TERMINAL", 0, 0, "Harlan" },
        { "sub.green",       "the subway platform at Hamilton Green", How::Under, "HAMILTON GREEN", 0, 0, "Ashgrove" },
        { "sub.church",      "the subway platform at Cathedral", How::Under, "CATHEDRAL", 0, 0, "St Aldric" },
        { "mouth.terminal",  "the subway stair at Fifth Avenue and 20th Street", How::Mouth, "TERMINAL", 0, 0, "Harlan" },
        { "mouth.uptown",    "the subway stair at Fifth Avenue and 33rd Street", How::Mouth, "UPTOWN", 0, 0, "Ashgrove" },
        { "el.11",           "the elevated platform at 11th Street", How::Up, "0", 0, 0, "Tannery" },
        { "el.17",           "the elevated platform at 17th Street", How::Up, "2", 0, 0, "Tannery" },
        { "el.20",           "the elevated platform at 20th Street", How::Up, "3", 0, 0, "Castellane" },
        { "el.23",           "the elevated platform at 23rd Street", How::Up, "4", 0, 0, "Castellane" },
        { "stop.madison",    "the bus stop on Madison Avenue", How::Stop, "", 200, -300 },
        { "stop.uptown",     "the bus stop near the museum", How::Stop, "", 100, 560 },
        // ---- the park ----
        { "park.bandstand",  "the bandstand in Hamilton Green", How::Label, "Bandstand" },
        { "park.boathouse",  "the boathouse in Hamilton Green", How::Label, "Boathouse" },
        { "park.carousel",   "the carousel in Hamilton Green", How::Label, "Carousel" },
        { "park.gate",       "the gate of Hamilton Green", How::Door, "Hamilton Green" },
        // ---- corners ----
        { "corner.14th",     "Third Avenue and 14th Street", How::Corner, "", 415, -625 },
        { "corner.17th",     "Third Avenue and 17th Street", How::Corner, "", 415, -385 },
        { "corner.eighth",   "Eighth Avenue and 12th Street", How::Corner, "", -345, -785 },
        { "corner.eighth.n", "Eighth Avenue and 30th Street", How::Corner, "", -345, 655 },
        { "corner.first",    "First Avenue and 24th Street", How::Corner, "", 615, 175 },
        { "corner.first.s",  "First Avenue and 12th Street", How::Corner, "", 615, -785 },
        { "corner.madison.n","Madison Avenue and 28th Street", How::Corner, "", 185, 495 },
        { "corner.fifth",    "Fifth Avenue and 22nd Street", How::Corner, "", -75, 15 },
        { "corner.fifth.s",  "Fifth Avenue and 14th Street", How::Corner, "", -75, -625 },
        // ---- shops, by their own names ----
        { "shop.hardware",   "Mertz & Son Hardware", How::Spot, "Mertz" },
        { "shop.wire",       "Loose Wire Electronics", How::Spot, "Loose Wire" },
        { "shop.pastry",     "Gold Crust Bakery", How::Spot, "Gold Crust" },
        { "shop.diner",      "the Moonrise Diner", How::Spot, "Moonrise" },
        { "shop.diner.n",    "the Lucky Penny Diner", How::Spot, "Lucky Penny" },
        { "shop.deli",       "Three Brothers Deli", How::Spot, "Three Brothers" },
        { "shop.books",      "Foxed Page Books", How::Spot, "Foxed Page" },
        { "shop.flowers",    "Petal & Stem", How::Spot, "Petal" },
        { "shop.records",    "Needle & Groove", How::Spot, "Needle" },
        { "shop.tavern",     "the Kilbride Tavern", How::Spot, "Kilbride" },
        { "shop.laundry",    "the Bubble & Fold", How::Spot, "Bubble" },
        // ---- things to look at ----
        { "sight.bridge",    "a place to see the Kings Bridge from", How::Sight, "the west tower", 752, 100 },
        { "sight.light",     "a place to see the light on Rock Island from", How::Sight, "the light on Rock", 752, 300 },
        // ---- for wheels only ----
        { "island",          "Rock Island, over the Kings Bridge", How::Lane, "", 1480, 240, nullptr, 10 },
    };
    return all;
}

// =================================== standing ===================================
// relief: places are where they are in the game, what stands round them is as in the plan.
static float ground(const Vec3& p) { return Land::floorAt(p.x, p.z); }
static Vec3 raised(const Vec3& p) { return Vec3(p.x, p.y + ground(p), p.z); }
static Vec3 planned(const Vec3& p) { return Vec3(p.x, p.y - ground(p), p.z); }

bool StoryWorld::stands(const Vec3& where, float r, float& floor) const {
    const Vec3 p = planned(where);
    std::vector<NewYork::Solid> all;
    m_city->solidsNear(p, r + 0.3f, all);
    bool hole = p.x > ny::kShoreX - 0.5f;
    for (const NyRect& c : m_city->cuts()) hole = hole || c.has(p.x, p.z);
    floor = hole || p.y < -0.6f ? -1e9f : 0.0f;
    auto over = [&](const NewYork::Solid& s, float by) {
        return std::fabs(p.x - s.center.x) < s.half.x + by && std::fabs(p.z - s.center.z) < s.half.z + by;
    };
    for (const NewYork::Solid& s : all) {
        const float top = s.center.y + s.half.y;
        if (over(s, 0.0f) && top <= p.y + kStepUp) floor = std::max(floor, top);
    }
    if (std::fabs(floor - p.y) > 0.6f) return false;
    for (const NewYork::Solid& s : all)
        if (over(s, r) && s.center.y + s.half.y > floor + kStepUp && s.center.y - s.half.y < floor + kHead) return false;
    floor += ground(p);
    return true;
}

// Somebody waits a step and a half from where the player will be, on the same floor,
// out of the road, and off to the side of whatever there is to look at.
void StoryWorld::putPerson(StoryPlace& p) const {
    static const float kTurn[] = { 1.3f, -1.3f, 1.9f, -1.9f, 0.7f, -0.7f, 2.6f, -2.6f, 0.0f, PI };
    const float face = std::atan2(p.look.x - p.stand.x, p.look.z - p.stand.z);
    for (float away : { 1.5f, 1.2f, 1.8f, 1.0f })
        for (float t : kTurn) {
            const Vec3 q = p.stand + Vec3(std::sin(face + t), 0, std::cos(face + t)) * away;
            float y;
            if (!stands(q, kBody, y) || std::fabs(y - p.stand.y) > 0.25f || (p.street && m_walk->onRoadway(q))) continue;
            p.person = Vec3(q.x, y, q.z);
            p.yaw = std::atan2(p.stand.x - q.x, p.stand.z - q.z);
            return;
        }
    p.person = p.stand;
    p.yaw = face;
    p.ok = false;
}

bool StoryWorld::resolve(const Rule& r, StoryPlace& out) const {
    const Vec3 hint(r.x, 0, r.z);
    const bool anywhere = r.x == 0.0f && r.z == 0.0f;
    const std::string what = r.what;
    // Shifts the spot about until a body fits, near where the name is.
    auto settle = [&](const Vec3& p, float most) {
        float y;
        for (float d = 0.0f; d <= most; d += 0.4f)
            for (int i = 0; i < (d > 0.0f ? 12 : 1); ++i) {
                const float a = TWO_PI * (float)i / 12.0f;
                const Vec3 q = p + Vec3(std::sin(a), 0, std::cos(a)) * d;
                if (!stands(q, kBody, y) || std::fabs(y - p.y) > 0.5f || (std::fabs(y - ground(q)) < 0.3f && m_walk->onRoadway(q))) continue;
                out.stand = Vec3(q.x, y, q.z);
                return true;
            }
        return false;
    };
    switch (r.how) {
    case How::Spot: {
        const NyPlace* best = nullptr;
        for (const NyPlace& p : m_parts->places)
            if (std::strncmp(p.name, r.what, what.size()) == 0 && (!best || (!anywhere && lengthXZ(p.pos - hint) < lengthXZ(best->pos - hint)))) best = &p;
        if (!best || !settle(raised(best->pos), 0.8f)) return false;
        out.look = raised(best->pos) + Vec3(std::sin(best->yaw), 0, std::cos(best->yaw)) * 1.8f + Vec3(0, 1.5f, 0);
        break;
    }
    case How::Door:
        for (const JobSpot& s : m_jobs->named())
            if (s.name.rfind(what, 0) == 0) { out.look = s.look; return settle(s.walk, 1.2f); }
        return false;
    case How::Label:
        for (const NyLabel& l : m_city->labels()) {
            if (what != l.text) continue;
            // From the outside in: a bandstand has a floor of its own.
            for (float d : { 9.0f, 11.0f, 13.0f, 16.0f, 20.0f })
                for (int i = 0; i < 16; ++i) {
                    const float a = TWO_PI * (float)i / 16.0f;
                    const Vec3 q = l.pos + Vec3(std::sin(a), 0, std::cos(a)) * d;
                    float y;
                    if (!stands(q, 0.9f, y) || std::fabs(y) > 0.05f || !m_jobs->clear(q, 0.6f)) continue;
                    out.stand = Vec3(q.x, y, q.z);
                    out.look = l.pos + Vec3(0, 2.0f, 0);
                    return true;
                }
        }
        return false;
    case How::Quay: {
        const JobSpot* best = nullptr;
        for (const JobSpot& s : m_jobs->quays()) {
            if (!what.empty() && s.name.rfind(what, 0) == 0) { best = &s; break; }
            if (!anywhere && (!best || lengthXZ(s.walk - hint) < lengthXZ(best->walk - hint))) best = &s;
        }
        if (!best) return false;
        out.look = best->look;
        return settle(best->walk, 1.2f);
    }
    case How::Stop: {
        const JobSpot* best = nullptr;
        for (const JobWorld::Line& l : m_jobs->lines())
            for (const JobSpot& s : l.stops) if (!best || lengthXZ(s.walk - hint) < lengthXZ(best->walk - hint)) best = &s;
        if (!best) return false;
        out.look = best->at + Vec3(0, 1.5f, 0);
        return settle(best->walk, 1.6f);
    }
    case How::Mouth:
        for (const nysub::Stair& s : nysub::stairs())
            if (what == nysub::kStation[s.station].name && !s.shuttle) {
                out.look = s.mouth + s.down * 3.0f;
                if (settle(s.mouth - s.down * 1.2f, 1.6f)) return true;
            }
        return false;
    case How::Under:
        for (const nysub::Station& s : nysub::kStation) {
            if (what != s.name || s.shuttle) continue;
            for (float along : { 0.0f, 6.0f, -6.0f, 12.0f, -12.0f, 20.0f, -20.0f, 30.0f, -30.0f })
                for (float in = 1.4f; in <= s.wall; in += 0.4f)
                    for (float side : { 1.0f, -1.0f }) {
                        const Vec3 q(nysub::kX + side * (s.wall - in), s.platformY(), s.mid + along);
                        float y;
                        if (!stands(q, 0.5f, y) || std::fabs(y - s.platformY()) > 0.1f) continue;
                        out.stand = Vec3(q.x, y, q.z);
                        out.look = Vec3(nysub::kX, y + 1.5f, q.z);
                        return true;
                    }
        }
        return false;
    case How::Up: {
        const float z = nyel::kStation[std::atoi(r.what) % nyel::kStations].z;
        for (float along : { 0.0f, 5.0f, -5.0f, 10.0f, -10.0f, 18.0f, -18.0f, 26.0f, -26.0f })
            for (float o = 4.6f; o < 8.0f; o += 0.3f)
                for (float side : { -1.0f, 1.0f }) {
                    const Vec3 q(nyel::kX + side * o, nyel::kFloorY, z + along);
                    float y;
                    if (!stands(q, 0.4f, y) || std::fabs(y - nyel::kFloorY) > 0.15f) continue;
                    out.stand = Vec3(q.x, y, q.z);
                    out.look = Vec3(nyel::kX, y + 1.5f, q.z);
                    return true;
                }
        return false;
    }
    case How::Sight:
        for (const JobWorld::Sight& s : m_jobs->sights()) {
            if (s.name.rfind(what, 0) != 0) continue;
            const JobSpot* best = nullptr;
            for (const JobSpot& v : s.views) if (!best || lengthXZ(v.walk - hint) < lengthXZ(best->walk - hint)) best = &v;
            if (!best || !settle(best->walk, 0.8f)) return false;
            out.look = s.at;
            // A building hides its own middle: that much of the way does not count.
            const Vec3 eye = out.stand + Vec3(0, 1.65f, 0);
            out.spare = 2.0f;
            while (out.spare < 140.0f && !m_jobs->sees(eye, s.at, out.spare)) out.spare += 4.0f;
            out.spare += 8.0f;
            return true;
        }
        return false;
    case How::Corner: {
        const JobSpot& s = m_jobs->nearest(hint);
        out.look = s.look;
        return settle(s.walk, 1.0f);
    }
    case How::Lane: {
        const RoadNet& net = m_jobs->roads();
        float best = 1e9f;
        for (int li = 0; li < net.linkCount(); ++li)
            for (int d = 0; d < 2; ++d) {
                const RoadLink& L = net.link(li);
                if (L.lanes[d] <= 0) continue;
                const LaneRef lane{ li, d, L.lanes[d] - 1 };
                const float len = net.laneLength(lane);
                for (float s = 0.3f * len; s < 0.9f * len; s += 6.0f) {
                    const Vec3 p = net.lanePoint(lane, s);
                    const float off = length(p - Vec3(r.x, r.y, r.z));
                    if (off >= best) continue;
                    best = off;
                    const Vec3 f = net.laneDir(lane);
                    out.stand = out.at = p;
                    out.atYaw = std::atan2(f.x, f.z);
                    out.look = p + f * 10.0f;
                }
            }
        out.road = true;
        return best < 90.0f;
    }
    }
    return true;
}

void StoryWorld::build(const JobWorld& jobs, const WalkNet& walk, const NewYork& city, const NyDetail& parts) {
    m_jobs = nullptr;
    m_places.clear();
    if (!jobs.ready()) return;
    m_jobs = &jobs;
    m_walk = &walk;
    m_city = &city;
    m_parts = &parts;
    for (const Rule& r : rules()) {
        StoryPlace p;
        p.key = r.key;
        p.name = r.name;
        p.ok = resolve(r, p);
        if (!p.ok && r.door) {
            p.second = true;
            const Rule door{ r.key, r.name, How::Door, r.door };
            p.ok = resolve(door, p);
        }
        if (!p.ok) {              // not even that: the pavement where the player starts
            const JobSpot& s = jobs.nearest(NewYork::spawn());
            p.second = p.ok = true;
            p.stand = s.walk;
            p.look = s.look;
        }
        p.street = !p.road && std::fabs(planned(p.stand).y) < 0.6f;
        p.indoors = nyIndoors(parts.rooms, planned(p.stand));
        if (!p.road) {
            const JobSpot& s = jobs.nearest(planned(p.stand));
            p.at = s.at;
            p.atYaw = s.yaw;
            putPerson(p);
        } else { p.person = p.stand; }
        m_places.push_back(std::move(p));
    }
}

const StoryPlace& StoryWorld::place(const char* key) const {
    for (const StoryPlace& p : m_places) if (p.key == key) return p;
    static const StoryPlace none;
    return m_places.empty() ? none : m_places[0];
}

StoryPlace StoryWorld::shopNear(int kind, const Vec3& from, const StoryPlace& other) const {
    StoryPlace p = other;
    float best = 1e9f;
    for (const NyPlace& q : m_parts->places) {
        float y;
        if (q.use != NyUse::Shop || q.id != kind || std::fabs(planned(q.pos).y) > 0.6f || lengthXZ(q.pos - from) >= best || !stands(q.pos, kBody, y)) continue;
        best = lengthXZ(q.pos - from);
        p.name = q.name;
        p.stand = Vec3(q.pos.x, y, q.pos.z);
    }
    const JobSpot& s = m_jobs->nearest(planned(p.stand));
    p.at = s.at;
    p.atYaw = s.yaw;
    return p;
}

// =================================== the way ====================================
float StoryWorld::ordinary(const Vec3& from, const StoryPlace& to, bool driving) const {
    // Lifts and stairs cost the same whichever they are, near enough.
    const float levels = (std::fabs(planned(from).y) > 2.0f ? 25.0f : 0.0f) + (std::fabs(planned(to.stand).y) > 2.0f && !to.road ? 25.0f : 0.0f) + (to.indoors ? 12.0f : 0.0f);
    const float straight = 1.35f * lengthXZ(to.stand - from);
    if (driving) {
        JobSpot a = m_jobs->nearest(planned(from)), b;
        b.at = to.at;
        b.walk = to.stand;
        const JobWorld::Trip t = m_jobs->drive(a, b);
        return t.ok ? t.seconds : straight / 9.0f + 10.0f;
    }
    const JobWorld::Trip t = m_jobs->walk(Vec3(from.x, 0, from.z), Vec3(to.stand.x, 0, to.stand.z));
    return std::max(t.ok ? t.seconds : 0.0f, straight / jobtune::kFootPace) + levels;
}

std::vector<Vec3> StoryWorld::path(const Vec3& from, const Vec3& to) const {
    std::vector<Vec3> line{ from };
    std::vector<WalkStep> legs;
    if (lengthXZ(to - from) > 12.0f && m_walk->route(planned(from), planned(to), legs))
        for (const WalkStep& s : legs) if (lengthXZ(s.pos - line.back()) > 0.3f) line.push_back(Vec3(s.pos.x, from.y, s.pos.z));
    if (lengthXZ(to - line.back()) > 0.3f || line.size() < 2) line.push_back(to);
    if (!Land::floor || std::fabs(planned(from).y) > 1.0f) return line;
    // Up and down with the pavement.
    std::vector<Vec3> climb{ from };
    for (size_t i = 1; i < line.size(); ++i) {
        const Vec3 a = line[i - 1], b = line[i];
        const bool end = i + 1 == line.size() && std::fabs(to.y - from.y) > 0.01f && std::fabs(planned(to).y) > 1.0f;       // stairs, at the end
        const int n = 1 + (int)(lengthXZ(b - a) / 3.0f);
        for (int k = 1; k <= n; ++k) {
            const Vec3 q = lerp(a, b, (float)k / (float)n);
            climb.push_back(end && k == n ? to : Vec3(q.x, ground(q), q.z));
        }
    }
    return climb;
}

} // namespace pm
