// TalesWorld.cpp - where the tales happen: the story's places, and those of the tales,
// asked for by the names the district gives them. See Tales.h and StoryWorld.cpp.
#include "Tales.h"
#include "../world/LandHeight.h"
#include "../world/NewYork.h"
#include "../world/NyDetail.h"
#include "../world/NyPark.h"
#include "../world/NyPlay.h"
#include "../world/Sidewalks.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace pm {
namespace {
enum class How : int {
    Spot = 0,                     // an NyPlace whose name begins so, the nearest to x, z
    Room,                         // on the floor of a room of that name, as near its middle as there is space
    Corner,                       // the pavement nearest x, z
    Quay,                         // the river walk nearest z
    Lawn,                         // open ground near x, z: the park
    Pier                          // on the deck of Pier 19 at x, z
};
}
struct TaleWorld::Rule { const char* key; const char* name; How how; const char* what; float x = 0.0f, z = 0.0f; };

const std::vector<TaleWorld::Rule>& TaleWorld::rules() {
    static const std::vector<Rule> all = {
        // ---- music, plays and pictures ----
        { "low.bar",        "the bar at the Low Note, 24th Street", How::Spot, "The bar at the Low Note" },
        { "low.band",       "the stand at the Low Note", How::Spot, "The band on the stand" },
        { "low.room",       "the band room of the Low Note", How::Room, "Band room" },
        { "low.door",       "the door of the Low Note, 24th Street", How::Spot, "Pictures of the night" },
        { "stage",          "the stage of the Meridian Theatre", How::Spot, "The house, from the stage" },
        { "stage.prompt",   "the prompt corner of the Meridian Theatre", How::Spot, "The prompter's desk" },
        { "stage.bar",      "the interval bar of the Meridian Theatre", How::Spot, "Interval bar" },
        { "stage.foyer",    "the foyer of the Meridian Theatre, 25th Street", How::Spot, "Show a party of visitors" },
        { "stage.dressing", "dressing room one, Meridian Theatre", How::Room, "Dressing room one" },
        { "stage.wardrobe", "the wardrobe of the Meridian Theatre", How::Room, "Wardrobe" },
        { "tv.desk",        "the front desk of Channel Seventeen", How::Spot, "Pictures for the evening news" },
        { "tv.control",     "the control room of Channel Seventeen", How::Spot, "Six pictures, one goes out" },
        { "tv.sofa",        "the studio of Channel Seventeen", How::Spot, "The sofa everybody" },
        { "cinema",         "the Orbit Cinema", How::Spot, "One for the next showing" },
        { "cinema.film",    "the projection room of the Orbit Cinema", How::Spot, "The machines at work" },
        // ---- offices, and those who are always on duty ----
        { "cops.desk",      "the front desk of the 47th Precinct", How::Spot, "The sergeant's desk" },
        { "cops.lost",      "lost and found at the 47th Precinct", How::Spot, "Lost and found" },
        { "cops.mirror",    "behind the mirror at the 47th Precinct", How::Spot, "Through the mirror" },
        { "cops.evidence",  "the evidence room of the 47th Precinct", How::Spot, "Bagged, tagged" },
        { "cops.wall",      "the case on the wall, 47th Precinct", How::Spot, "The case on the wall" },
        { "fire.door",      "Engine Company 41, 25th Street", How::Spot, "Engine 41" },
        { "fire.kitchen",   "the kitchen of Engine 41", How::Room, "Fire house kitchen" },
        { "fire.bunks",     "the bunk room of Engine 41", How::Room, "Bunk room" },
        { "bank.window",    "the teller's window at Seaward Savings", How::Spot, "The teller's window" },
        { "bank.vault",     "the vault of Seaward Savings", How::Spot, "Gold on the vault table" },
        { "bank.coupons",   "the coupon room of Seaward Savings", How::Room, "Coupon room" },
        { "bank.round",     "the round door of Seaward Savings", How::Spot, "The round door" },
        { "post.window",    "the enquiry window of the Post Office", How::Spot, "The enquiry window" },
        { "post.boxes",     "the letter boxes of the Post Office", How::Spot, "Four hundred letter boxes" },
        { "post.sorting",   "the sorting room of the Post Office", How::Spot, "Sort a round" },
        { "ward.desk",      "the reception of Harbor Hill Hospital", How::Spot, "Blood and parcels" },
        { "ward.night",     "the night desk of Harbor Hill Hospital", How::Spot, "The nurse on nights" },
        { "ward.a",         "Ward A, Harbor Hill Hospital", How::Spot, "Get-well cards" },
        { "ward.chapel",    "the chapel of Harbor Hill Hospital", How::Spot, "Candles, one for each" },
        // ---- school, bath, hotel ----
        { "school.hall",    "the hall of Public School 117", How::Spot, "Cups for running" },
        { "school.music",   "the music room of Public School 117", How::Room, "Music room" },
        { "school.lunch",   "the lunch room of Public School 117", How::Spot, "The Thursday stew" },
        { "school.class",   "Classroom 1 of Public School 117", How::Spot, "An apple for the teacher", 610, 256 },
        { "school.beans",   "the beans in the window, Public School 117", How::Spot, "Beans, on their third week" },
        { "school.gym",     "the gymnasium of Public School 117", How::Spot, "The vaulting horse" },
        { "baths.desk",     "the desk of the Public Baths, 24th Street", How::Spot, "A towel and a key" },
        { "baths.pool",     "the swimming bath, 24th Street", How::Spot, "The water, warm as promised" },
        { "hotel.desk",     "the desk of the Hotel Grayling", How::Spot, "Guests who want" },
        { "hotel.coats",    "the cloakroom of the Hotel Grayling", How::Spot, "Coats, two hundred" },
        { "hotel.ball",     "the ballroom of the Hotel Grayling", How::Spot, "The band is on its break" },
        { "hotel.fourth",   "the fourth floor of the Hotel Grayling", How::Spot, "The street from the fourth" },
        // ---- shops ----
        { "pawn.globe",     "Three Globe Pawn, Third Avenue", How::Spot, "Three Globe" },
        { "pawn.max",       "Uncle Max Loans, Third Avenue", How::Spot, "Uncle Max" },
        { "pawn.shake",     "Fair Shake Pawn, on the far west side", How::Spot, "Fair Shake" },
        { "rec.bside",      "B-Side Records", How::Spot, "B-Side" },
        { "rec.flip",       "Flip It Records", How::Spot, "Flip It" },
        { "bar.brass",      "the Brass Lantern, Third Avenue", How::Spot, "The Brass Lantern" },
        { "bar.low",        "the Low Tide Bar", How::Spot, "Low Tide" },
        { "books.harrow",   "Harrow Street Books", How::Spot, "Harrow Street Books" },
        { "books.chapter",  "The Second Chapter, books", How::Spot, "The Second Chapter" },
        { "pizza.sal",      "Sal & Nina Pizza", How::Spot, "Sal & Nina" },
        { "pizza.peppe",    "Uncle Peppe Pizza", How::Spot, "Uncle Peppe" },
        { "pizza.stone",    "Old Stone Pizza", How::Spot, "Old Stone" },
        { "bake.adler",     "Mrs. Adler Bakery", How::Spot, "Mrs. Adler" },
        { "bake.flour",     "Flour & Salt, bakers", How::Spot, "Flour & Salt" },
        { "cafe.tall",      "Tall Order Coffee", How::Spot, "Tall Order" },
        { "cafe.crane",     "Kettle & Crane", How::Spot, "Kettle & Crane" },
        { "cafe.drip",      "the Slow Drip", How::Spot, "Slow Drip" },
        { "diner.spoon",    "the Silver Spoon Diner", How::Spot, "Silver Spoon" },
        { "gym.southpaw",   "the Southpaw Gym", How::Spot, "Southpaw" },
        { "hair.aldo",      "Aldo's Barber Shop", How::Spot, "Aldo's" },
        { "wash.sun",       "the Sunshine Coin Wash", How::Spot, "Sunshine" },
        { "wash.round",     "the Round & Round Laundry", How::Spot, "Round & Round" },
        { "radio.spark",    "Bright Spark Audio", How::Spot, "Bright Spark" },
        { "drugs.grand",    "Grand Drugs", How::Spot, "Grand Drugs" },
        { "green.hour",     "The Green Hour, plants", How::Spot, "The Green Hour" },
        { "green.rosen",    "Rosen Flowers", How::Spot, "Rosen" },
        { "deli.three",     "Three Brothers Deli", How::Spot, "Three Brothers" },
        { "deli.star",      "Corner Star Grocery", How::Spot, "Corner Star" },
        { "deli.olmo",      "Olmo Deli & Grocery", How::Spot, "Olmo Deli" },
        { "market.saffron", "Saffron and Co, Tannery Market", How::Spot, "Saffron" },
        { "market.roots",   "the greens stall, Tannery Market", How::Spot, "Roots and greens" },
        { "market.meat",    "Krantz and Daughter, Tannery Market", How::Spot, "Krantz" },
        { "market.eggs",    "Dell Farms, Tannery Market", How::Spot, "Dell Farms" },
        { "market.brine",   "Guss, anything in brine, Tannery Market", How::Spot, "Guss" },
        { "market.cheese",  "The Wheel, Tannery Market", How::Spot, "The Wheel" },
        // ---- high up, and far down ----
        { "roof.east",      "the east end of the Halloran roof", How::Spot, "The telescope: the park" },
        { "roof.west",      "the prow of the Halloran roof", How::Spot, "The telescope: up the avenue" },
        { "pump",           "Pump Room Nine, under Hamilton Green", How::Spot, "Pump no. 9" },
        { "hall.orchard",   "the ticket hall at Orchard Row", How::Spot, "The subway: five lines", -51, -867 },
        { "hall.church",    "the ticket hall at Cathedral", How::Spot, "The subway: five lines", -51, -496 },
        { "hall.green",     "the ticket hall at Hamilton Green", How::Spot, "The subway: five lines", -61, 544 },
        { "hall.uptown",    "the ticket hall at Uptown", How::Spot, "The subway: five lines", -51, 893 },
        // ---- the park ----
        { "park.chess",     "the chess tables in Hamilton Green", How::Lawn, "chess" },
        { "park.court",     "the ball court in Hamilton Green", How::Lawn, "", -126, 440 },
        { "park.glass",     "the glasshouse in Hamilton Green", How::Lawn, "", -214, 652 },
        { "park.pond",      "the pond in Hamilton Green", How::Lawn, "", -190, 610 },
        { "park.zoo",       "the menagerie in Hamilton Green", How::Lawn, "", -270, 500 },
        // ---- the river, and over it ----
        { "tour.pier",      "Pier 19, where the excursion boat lies", How::Quay, "", 752, -330 },
        { "pier.bar",       "the Slip Tavern, on Pier 19", How::Spot, "The Slip Tavern" },
        { "pier.darts",     "the dart board in the Slip Tavern", How::Pier, "", nyplay::kDarts.x + 2.7f, nyplay::kDarts.z },
        { "pier.pool",      "the pool table in the Slip Tavern", How::Pier, "", nyplay::kPool.x, nyplay::kPool.z - 1.4f },
        { "pier.wall",      "the handball wall on Pier 19", How::Pier, "", nyplay::kWallX - 6.0f, nyplay::kWallZ },
        { "walk.south",     "the river walk at 14th Street", How::Quay, "", 752, -630 },
        { "walk.mid",       "the river walk at 24th Street", How::Quay, "", 752, 180 },
        { "walk.bath",      "the river walk at the Floating Bath", How::Quay, "", 752, 660 },
        { "walk.light",     "the river walk opposite Kings Light", How::Quay, "", 752, 810 },
        { "kings.house",    "the Front Street Landing, in Kings", How::Spot, "Ferries to Riverfront" },
        { "kings.view",     "the quay in Kings", How::Spot, "The first borough, over" },
        // ---- pavements ----
        { "c.44",           "44 Harrow Row, 19th Street", How::Corner, "", -480, -248 },
        { "c.44.far",       "the other end of Harrow Row", How::Corner, "", -390, -248 },
        { "c.rank",         "the cab rank, Madison Avenue and 21st Street", How::Corner, "", 188, -120 },
        { "c.garage",       "the cab garage, First Avenue and 15th Street", How::Corner, "", 615, -520 },
        { "c.eighth.21",    "Eighth Avenue and 21st Street", How::Corner, "", -345, -70 },
        { "c.eighth.16",    "Eighth Avenue and 16th Street", How::Corner, "", -345, -470 },
        { "c.madison.13",   "Madison Avenue and 13th Street", How::Corner, "", 185, -700 },
        { "c.madison.31",   "Madison Avenue and 31st Street", How::Corner, "", 185, 700 },
        { "c.third.22",     "Third Avenue and 22nd Street", How::Corner, "", 415, 10 },
        { "c.third.29",     "Third Avenue and 29th Street", How::Corner, "", 415, 560 },
        { "c.second.19",    "First Avenue and 19th Street", How::Corner, "", 615, -230 },
        { "c.second.31",    "First Avenue and 31st Street", How::Corner, "", 615, 730 },
        { "c.west.17",      "Tenth Avenue and 17th Street", How::Corner, "", -585, -390 },
        { "c.west.28",      "Tenth Avenue and 28th Street", How::Corner, "", -585, 470 },
        { "c.fifth.31",     "Fifth Avenue and 31st Street", How::Corner, "", -45, 760 },
        { "c.stage.door",   "the stage door, 25th Street", How::Corner, "", 170, 330 },
    };
    return all;
}

// relief: as in StoryWorld
static float ground(const Vec3& p) { return Land::floorAt(p.x, p.z); }
static Vec3 raised(const Vec3& p) { return Vec3(p.x, p.y + ground(p), p.z); }
static Vec3 planned(const Vec3& p) { return Vec3(p.x, p.y - ground(p), p.z); }

void TaleWorld::build(const StoryWorld& story, const NewYork& city, const NyDetail& parts) {
    m_all = story;
    m_city = &city;
    m_own = 0;
    if (!m_all.ready()) return;
    // StoryWorld has no way to be given more places; m_all is our own copy and not
    // const, so its list may be written to. An add() there would be the better door.
    std::vector<StoryPlace>& list = const_cast<std::vector<StoryPlace>&>(m_all.places());
    const JobWorld& jobs = m_all.jobs();
    const WalkNet& walk = m_all.walks();
    // As StoryWorld does it: shifts the spot about until a body fits.
    auto settle = [&](const Vec3& p, float most, float body, Vec3& out) {
        for (float d = 0.0f; d <= most; d += 0.4f)
            for (int i = 0; i < (d > 0.0f ? 12 : 1); ++i) {
                const float a = TWO_PI * (float)i / 12.0f;
                const Vec3 q = p + Vec3(std::sin(a), 0, std::cos(a)) * d;
                float y;
                if (!stands(q, body, y) || std::fabs(y - p.y) > 0.5f || (std::fabs(y - ground(q)) < 0.3f && walk.onRoadway(q))) continue;
                out = Vec3(q.x, y, q.z);
                return true;
            }
        return false;
    };
    // Whoever waits there: a step and a half away, on the same floor.
    auto person = [&](StoryPlace& p) {
        const float face = std::atan2(p.look.x - p.stand.x, p.look.z - p.stand.z);
        for (float away : { 1.5f, 1.2f, 1.8f, 1.0f })
            for (float t : { 1.3f, -1.3f, 1.9f, -1.9f, 0.7f, -0.7f, 2.6f, -2.6f, 0.0f, PI }) {
                const Vec3 q = p.stand + Vec3(std::sin(face + t), 0, std::cos(face + t)) * away;
                float y;
                if (!stands(q, 0.30f, y) || std::fabs(y - p.stand.y) > 0.25f || (p.street && walk.onRoadway(q))) continue;
                p.person = Vec3(q.x, y, q.z);
                p.yaw = std::atan2(p.stand.x - q.x, p.stand.z - q.z);
                return true;
            }
        p.person = p.stand;
        return false;
    };
    for (const Rule& r : rules()) {
        StoryPlace p;
        p.key = r.key;
        p.name = r.name;
        const Vec3 hint(r.x, 0, r.z);
        const size_t n = std::strlen(r.what);
        switch (r.how) {
        case How::Spot: {
            const NyPlace* best = nullptr;
            for (const NyPlace& q : parts.places)
                if (!std::strncmp(q.name, r.what, n) && (!best || lengthXZ(q.pos - hint) < lengthXZ(best->pos - hint))) best = &q;
            if (!best) break;
            p.look = raised(best->pos) + Vec3(std::sin(best->yaw), 0, std::cos(best->yaw)) * 1.8f + Vec3(0, 1.5f, 0);
            p.ok = settle(raised(best->pos), 0.8f, 0.30f, p.stand);
            break;
        }
        case How::Room:
            for (const NyRoom& q : parts.rooms) {
                if (std::strcmp(q.name, r.what)) continue;
                // Its floor is a step above or below what the room says of itself.
                for (float up : { 0.0f, 0.2f, -0.2f, 0.4f }) {
                    const Vec3 mid = raised(Vec3(0.5f * (q.lo.x + q.hi.x), q.lo.y + up, 0.5f * (q.lo.z + q.hi.z)));
                    if (p.ok) break;
                    p.ok = settle(mid, 0.45f * std::min(q.hi.x - q.lo.x, q.hi.z - q.lo.z), 0.35f, p.stand);
                    p.look = mid + Vec3(1.5f, 1.5f, 0);
                }
                break;
            }
            break;
        case How::Corner: {
            const JobSpot& s = jobs.nearest(hint);
            p.look = s.look;
            p.ok = settle(s.walk, 1.0f, 0.30f, p.stand);
            break;
        }
        case How::Quay: {
            const JobSpot* best = nullptr;
            for (const JobSpot& s : jobs.quays()) if (!best || std::fabs(s.walk.z - r.z) < std::fabs(best->walk.z - r.z)) best = &s;
            if (!best) break;
            p.look = best->look;
            p.ok = settle(best->walk, 1.2f, 0.30f, p.stand);
            break;
        }
        case How::Pier:
            p.look = Vec3(r.x - 2.0f, nyplay::kDeckY + 1.6f, r.z);
            p.ok = settle(Vec3(r.x, nyplay::kDeckY, r.z), 1.2f, 0.30f, p.stand);
            break;
        case How::Lawn: {
            const Vec3 c = r.x == 0.0f ? nypark::kChess : hint;
            for (float d = 3.4f; d < 24.0f && !p.ok; d += 1.2f)
                for (int i = 0; i < 16 && !p.ok; ++i) {
                    const float a = TWO_PI * (float)i / 16.0f;
                    const Vec3 q(c.x + d * std::sin(a), 0, c.z + d * std::cos(a));
                    float y;
                    if (!stands(q, 0.9f, y) || std::fabs(y) > 0.05f || !jobs.clear(q, 0.6f)) continue;
                    p.stand = Vec3(q.x, y, q.z);
                    p.look = Vec3(c.x, 1.2f, c.z);
                    p.ok = true;
                }
            break;
        }
        }
        if (!p.ok) {                             // the pavement where the player starts: a mission can still be finished
            const JobSpot& s = jobs.nearest(NewYork::spawn());
            p.second = true;
            p.stand = s.walk;
            p.look = s.look;
        }
        p.street = std::fabs(planned(p.stand).y) < 0.6f;
        p.indoors = nyIndoors(parts.rooms, planned(p.stand));
        const JobSpot& s = jobs.nearest(planned(p.stand));
        p.at = s.at;
        p.atYaw = s.yaw;
        p.ok = person(p);
        list.push_back(std::move(p));
        ++m_own;
    }
}

// StoryWorld knows of no ground beyond the bulkhead: Kings gets its own here, at nought
// like ours, and the boxes on it are asked of the city.
bool TaleWorld::stands(const Vec3& p, float r, float& floor) const {
    if (m_all.stands(p, r, floor)) return true;
    if (p.x < ny::kShoreX || std::fabs(p.y) > 0.6f) return false;
    bool land = false;
    for (const NyRect& c : NewYork::land()) land = land || (c.x0 >= ny::kShoreX && c.has(p.x, p.z));
    for (const NyRect& c : m_city->cuts()) land = land && !c.has(p.x, p.z);
    if (!land) return false;
    std::vector<NewYork::Solid> all;
    m_city->solidsNear(p, r + 0.3f, all);
    floor = 0.0f;
    for (const NewYork::Solid& s : all) {
        const float top = s.center.y + s.half.y;
        if (std::fabs(p.x - s.center.x) < s.half.x && std::fabs(p.z - s.center.z) < s.half.z && top <= p.y + 0.45f) floor = std::max(floor, top);
    }
    if (std::fabs(floor - p.y) > 0.6f) return false;
    for (const NewYork::Solid& s : all)
        if (std::fabs(p.x - s.center.x) < s.half.x + r && std::fabs(p.z - s.center.z) < s.half.z + r && s.center.y + s.half.y > floor + 0.45f && s.center.y - s.half.y < floor + 1.8f) return false;
    return true;
}

Vec3 TaleWorld::beside(const std::string& key, int n) const {
    const StoryPlace& p = place(key);
    if (p.road) return p.person;
    const Vec3 at[2] = { p.person, p.stand };
    for (int k = 0; k < 64; ++k) {
        const float a = p.yaw + TWO_PI * (float)((k * 7) % 16) / 16.0f, r = k < 32 ? 0.95f : 1.4f;
        const Vec3 q = at[k / 16 % 2] + Vec3(std::sin(a), 0, std::cos(a)) * r;
        float y;
        if (!stands(q, 0.26f, y) || std::fabs(y - p.stand.y) > 0.25f || lengthXZ(q - p.person) < 0.8f || lengthXZ(q - p.stand) < 0.8f || (p.street && m_all.walks().onRoadway(q))) continue;
        if (n-- <= 0) return Vec3(q.x, y, q.z);
    }
    return p.person;
}

bool TaleWorld::knows(const std::string& key) const {
    for (const StoryPlace& p : m_all.places()) if (p.key == key) return true;
    return false;
}

} // namespace pm
