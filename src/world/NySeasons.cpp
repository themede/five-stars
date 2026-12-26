// What is up, where, now. See NySeasons.h; the plan is made in NySeasonsPlan/Places/Squares.
#include "NySeasonsPlan.h"
#include "LandHeight.h"
#include "NyRelief.h"
#include <algorithm>
#include <chrono>
#include <cmath>

namespace pm {
namespace {
constexpr float kSolidReach = 90.0f;
// Nearer than this a cell of a layer has everything, and it keeps it a little further out: the smaller
// the things the sooner nobody can tell.
constexpr float kFine[kSeasonLayers] = { 42, 30, 28, 18, 24, 20, 20, 24 }, kKeep = 9.0f;
constexpr float kCell[kSeasonLayers] = { 200, 80, 60, 40, 60, 50, 40, 50 };
int64_t cellKey(int layer, int x, int z) { return ((int64_t)layer << 56) ^ ((int64_t)(x + 4096) << 28) ^ (int64_t)(z + 4096); }

// ---- relief: what a place goes up with ----
enum class Holds : uint8_t { Ground, Across, Foot, House };      // Foot: by the ground at its foot, in one piece
Holds holds(const SeasonPlace& p) {
    using I = SeasonItem;
    switch (p.item) {
    case I::LightString: case I::LightMotif: case I::LanternString: case I::ColourAcross: case I::BuntingAcross: case I::BannerAcross: case I::PennantAcross:
    case I::WashLine: return Holds::Across;
    case I::CrownLights: case I::TrunkLights: case I::CrownSnow: case I::CrownBlossom: case I::CrownLeaves: case I::TreeGhosts: case I::NestBox:
    case I::PostGarland: case I::PostFigure: case I::PostFlags: case I::ColourPost: case I::TeamPost: return Holds::Foot;
    case I::DoorWreath: case I::WallWreath: case I::LeafWreath: case I::WindowScene: case I::PaneBulbs: case I::ShopSwag: case I::ColourSwag:
    case I::WindowCandles: case I::SillSnow: case I::AwningSnow: case I::Icicles: case I::LanternPair: case I::KnotBanner: case I::FlowerBox:
    case I::OpenWindow: case I::WindowFan: case I::WindowFanCloth: case I::ColourSheet: case I::TeamSheet: case I::Web: case I::WallSpider:
    case I::WallBats: case I::PosterRow: return Holds::House;
    default: return p.pos.y > 1.4f ? Holds::House : Holds::Ground;                     // the rest up there is on a roof
    }
}
bool onHill(const SeasonPlace& p) {
    return Land::street && p.pos.x > Land::x0 - 40 && p.pos.x < Land::x1 + 40 && p.pos.z > Land::z0 - 40 && p.pos.z < Land::z1 + 40;
}
float houseAt(const Vec3& p) { const NyRelief::Lot* l = NyRelief::lotAt(p.x, p.z, 2.5f); return l ? l->y : Land::streetAt(p.x, p.z); }
// What the two ends of a string are fixed to, -x and +x.
void endsOf(const SeasonPlace& p, float& a, float& b) { a = NyRelief::datum(p.p(-p.size.x, 0, 0)); b = NyRelief::datum(p.p(p.size.x, 0, 0)); }
// How much its `pos` is lifted.
float liftOf(const SeasonPlace& p) {
    if (!onHill(p)) return 0.0f;
    const Holds h = holds(p);
    if (h == Holds::House) return houseAt(p.pos);
    if (h != Holds::Across) return Land::streetAt(p.pos.x, p.pos.z);
    float a, b;
    endsOf(p, a, b);
    return .5f * (a + b);
}
void add(SimpleMeshData& to, const SimpleMeshData& from) {
    const uint32_t base = (uint32_t)to.verts.size();
    to.verts.insert(to.verts.end(), from.verts.begin(), from.verts.end());
    for (uint32_t i : from.idx) to.idx.push_back(base + i);
}
// As seasonBuild, but standing on the hill and hanging between its houses.
void buildLifted(const SeasonPlace& p, NyPart& part, NyDetail& extra, int day, bool rough) {
    NyPart one;
    NyDetail its;
    seasonBuild(p, one, its, day, rough);
    const Holds h = holds(p);
    const float by = liftOf(p);
    float a = by, b = by;
    if (h == Holds::Across) endsOf(p, a, b);
    // A cloth between two houses leans from one to the other as a whole: nothing in it is torn.
    const float tilt = (b - a) / std::max(2.0f * p.size.x, .1f);
    const Vec3 r = p.right();
    auto high = [&](const Vec3& v) { return by + tilt * dot(v - p.pos, r); };
    auto put = [&](SimpleMeshData& m, SimpleMeshData& to) {
        if (m.verts.empty()) return;
        if (h == Holds::Ground) NyRelief::lift(m, true);
        else for (SimpleVertex& v : m.verts) {
            v.pos.y += high(v.pos);
            if (tilt != 0.0f) v.nrm = normalizeSafe(v.nrm - r * (tilt * v.nrm.y), v.nrm);
        }
        add(to, m);
    };
    for (int i = 0; i < (int)NySkin::Count; ++i) put(one.skin[i], part.skin[i]);
    put(one.glass, part.glass); put(one.paint, part.paint); put(one.glow, part.glow);
    const uint32_t base = (uint32_t)part.leaves.verts.size();                // fallen leaves lie as the ground does
    for (FallenVert v : one.leaves.verts) {
        v.pos[1] += h == Holds::Ground ? Land::streetAt(v.pos[0], v.pos[2]) : high(Vec3(v.pos[0], v.pos[1], v.pos[2]));
        part.leaves.verts.push_back(v);
    }
    for (uint32_t i : one.leaves.idx) part.leaves.idx.push_back(base + i);
    for (NewYork::Solid s : its.solids) {
        if (h == Holds::Ground) { NyRelief::lift(s, extra.solids); continue; }
        s.center.y += high(s.center);
        extra.solids.push_back(s);
    }
    for (CityLamp l : its.lamps) {
        l.pos.y += h == Holds::Ground ? Land::streetAt(l.pos.x, l.pos.z) : high(l.pos);
        extra.lamps.push_back(l);
    }
}
double msNow() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
}

struct NySeasons::Near {
    int cell = 0, layer = 0;
    bool rough = false;
    std::vector<uint8_t> up;                                    // as the triangles show it, by place in the cell's list
    std::unique_ptr<SeasonPatch> patch;                         // null: nothing up
    std::vector<NewYork::Solid> solids;
    std::vector<CityLamp> lamps;
    uint32_t id = 0;
    int  day = 0;                                               // the day its daily things were made on
    bool ready = false, asked = false, pushed = false;          // pushed: change it whoever looks
};
struct NySeasons::Job {
    uint32_t id = 0;
    int cell = 0, layer = 0, day = 0;
    std::vector<uint8_t> up;
    bool rough = false;
    NyPart part;
    NyDetail extra;
    float ms = 0;
};

NySeasons::NySeasons() = default;
NySeasons::~NySeasons() {
    { std::lock_guard<std::mutex> g(m_lock); m_quit = true; }
    m_wake.notify_all();
    if (m_thread.joinable()) m_thread.join();
}

void NySeasons::init(const NewYork& city, const RoadNet&, const NyDetail& detail, const StandTops& tops, uint32_t seed) {
    const double t = msNow();
    nyseason::Survey s;
    s.read(city, detail);
    for (const SeasonPlace& k : m_kerbs) s.cars.push_back({ k.pos, k.yaw, k.size.y, k.size.x, k.size.z, k.seed });
    nyseason::Planner p(city);
    nyseason::squareRules(s, p, detail, m_squares, seed);
    nyseason::streetRules(s, p, m_squares, seed);
    m_places.clear();
    p.grant(s, detail, m_places);
    // The planner knows walls, kerbs and doors by rule. What the town has put up since then it is
    // asked here, thing by thing: a hut in the way, a place where the player has business, a corner.
    std::unordered_map<int64_t, std::vector<Vec3>> business;
    for (const NyPlace& q : detail.places)
        if (q.pos.y < 1.0f) business[cellKey(0, (int)std::floor(q.pos.x / 16), (int)std::floor(q.pos.z / 16))].push_back(q.pos);
    auto wrong = [&](const SeasonPlace& q) {
        const SeasonMake& make = seasonMake(q.item);
        if (!make.stands || q.pos.y > .5f || (make.layer != SeasonLayer::Stand && make.layer != SeasonLayer::Small)) return false;
        const SeasonRoom r = make.room(q.size);
        const Vec3 a = q.p(r.x0 + .1f, 0, r.z0 + .1f), b = q.p(r.x1 - .1f, 0, r.z1 - .1f), lo(std::min(a.x, b.x), 0, std::min(a.z, b.z)),
                   hi(std::max(a.x, b.x), 0, std::max(a.z, b.z)), mid = (lo + hi) * .5f;
        if (!make.onRoad)
            for (const NyBlock* k : city.allBlocks())
                if (mid.x > k->px0 && mid.x < k->px1 && mid.z > k->pz0 && mid.z < k->pz1) {
                    if (lo.x < k->px0 || hi.x > k->px1 || lo.z < k->pz0 || hi.z > k->pz1) return true;
                    break;
                }
        if (q.item == SeasonItem::StoopPumpkins || q.item == SeasonItem::StoopFirs || q.item == SeasonItem::StoopFlags)
            return false; // on the door's own steps
        for (float x : { lo.x, mid.x, hi.x }) for (float z : { lo.z, mid.z, hi.z }) if (tops.wallBetween(x, z, x, z, 1.0f)) return true;
        const int cx = (int)std::floor(mid.x / 16), cz = (int)std::floor(mid.z / 16);
        for (int i = -1; i <= 1; ++i) for (int j = -1; j <= 1; ++j) {
            const auto at = business.find(cellKey(0, cx + i, cz + j));
            if (at != business.end())
                for (const Vec3& w : at->second)
                    if (w.x > lo.x - .4f && w.x < hi.x + .4f && w.z > lo.z - .4f && w.z < hi.z + .4f) return true;
        }
        return false;
    };
    m_places.erase(std::remove_if(m_places.begin(), m_places.end(), wrong), m_places.end());
    for (size_t i = 0; i < m_places.size(); ++i) if (m_places[i].item == SeasonItem::BallMast) {
        // The figures of the year stand on the same roof, before the mast; their room was asked for with it.
        const SeasonPlace mast = m_places[i];
        m_squares.ball = mast.pos;
        m_places.push_back(nyseason::placeOf(SeasonItem::YearFigures, SeasonSet::YearEnd, mast.p(0, 0, 4.0f), mast.yaw, Vec3(2.8f, 1.8f, 0), 272));
        break;
    }
    m_forced.assign(m_places.size(), -1);
    sort();
    m_stats.places = (int)m_places.size();
    m_stats.cells = (int)m_cells.size();
    m_stats.planMs = (float)(msNow() - t);
}

void NySeasons::sort() {
    m_cells.clear();
    m_cellAt.clear();
    for (size_t i = 0; i < m_places.size(); ++i) {
        const SeasonPlace& p = m_places[i];
        const int l = (int)seasonMake(p.item).layer, x = (int)std::floor(p.pos.x / kCell[l]), z = (int)std::floor(p.pos.z / kCell[l]);
        const auto it = m_cellAt.emplace(cellKey(l, x, z), (int)m_cells.size());
        if (it.second) { m_cells.emplace_back(); m_cells.back().x = x; m_cells.back().z = z; m_cells.back().layer = l; }
        m_cells[(size_t)it.first->second].in.push_back((int)i);
    }
}
int NySeasons::cellOf(const SeasonPlace& p) const {
    const int l = (int)seasonMake(p.item).layer;
    const auto it = m_cellAt.find(cellKey(l, (int)std::floor(p.pos.x / kCell[l]), (int)std::floor(p.pos.z / kCell[l])));
    return it == m_cellAt.end() ? -1 : it->second;
}
float NySeasons::away(const Cell& c) const {
    const float s = kCell[c.layer], x = std::max(0.0f, std::fabs(m_eye.x - ((float)c.x + .5f) * s) - .5f * s),
                z = std::max(0.0f, std::fabs(m_eye.z - ((float)c.z + .5f) * s) - .5f * s);
    return std::sqrt(x * x + z * z);
}

// ---- what the date and the weather ask for ------------------------------------------------------
bool NySeasons::wants(int i) const {
    if (m_forced[(size_t)i] >= 0) return m_forced[(size_t)i] == 1;
    const SeasonPlace& p = m_places[(size_t)i];
    const SeasonLayer l = seasonMake(p.item).layer;
    if (p.set == SeasonSet::Snow) {
        if (l == SeasonLayer::Ridge) return m_ridge > .02f;
        if (l == SeasonLayer::Cap || l == SeasonLayer::Frost) return m_cap > .02f;
        // A snowman takes an afternoon and a good fall; each has its own idea of enough.
        return m_ridge > .30f + .45f * nyseason::chance(p.seed, 61);
    }
    // The squares are dressed first and all at once: the first quarter of the season is enough.
    const bool square = p.item == SeasonItem::GreatTree || p.item == SeasonItem::GreatLights || p.item == SeasonItem::Rink ||
                        p.item == SeasonItem::SkateHut || p.item == SeasonItem::SingersSteps;
    if (square ? seasonShare(p.set, m_day) < .2f : !seasonUp(p.set, p.seed, m_day)) return false;
    if (p.item == SeasonItem::GreatLights) {
        const int y = seasonYearDay(m_day);
        return y >= 340 || y < 60;
    } // before that somebody has to throw the switch
    return true;
}
bool NySeasons::isUp(int i) const {
    const int cell = cellOf(m_places[(size_t)i]);
    for (const auto& n : m_near) if (n->cell == cell && n->ready) {
        const std::vector<int>& in = m_cells[(size_t)cell].in;
        const auto at = std::lower_bound(in.begin(), in.end(), i);
        return at != in.end() && *at == i && n->up[(size_t)(at - in.begin())] != 0;
    }
    return wants(i);
}
void NySeasons::force(int i, bool up) {
    if (i < 0 || i >= (int)m_places.size()) return;
    m_forced[(size_t)i] = up ? 1 : 0;
    const int cell = cellOf(m_places[(size_t)i]);
    for (auto& n : m_near) if (n->cell == cell) n->pushed = true;
}
void NySeasons::release(int i) {
    if (i < 0 || i >= (int)m_places.size() || m_forced[(size_t)i] < 0) return;
    m_forced[(size_t)i] = -1;
    const int cell = cellOf(m_places[(size_t)i]);
    for (auto& n : m_near) if (n->cell == cell) n->pushed = true;
}
bool NySeasons::seen(const SeasonFeed& f, const SeasonPlace& p, SeasonLayer l) const {
    const SeasonRoom r = seasonMake(p.item).room(p.size);
    const float big = .5f * std::sqrt((r.x1 - r.x0) * (r.x1 - r.x0) + (r.y1 - r.y0) * (r.y1 - r.y0) + (r.z1 - r.z0) * (r.z1 - r.z0));
    const Vec3 to = p.p(.5f * (r.x0 + r.x1), .5f * (r.y0 + r.y1) + liftOf(p), .5f * (r.z0 + r.z1)) - f.eye;
    const float d = length(to);
    if (d > seasonRange(l) + kCell[(int)l] * 1.5f) return false;
    if (d < big + 3.0f) return true;                            // near enough to see its shadow
    const float wide = std::acos(clampf(f.cosView, -1, 1)) + std::asin(std::min(big / d, 1.0f)) + .08f;
    return wide >= PI || dot(to, f.fwd) > d * std::cos(wide);
}

// ---- coming near and going away --------------------------------------------------------------------
void NySeasons::load(const SeasonFeed& f) {
    m_eye = f.eye;
    for (size_t i = 0; i < m_near.size();) {
        const Near& n = *m_near[i];
        if (away(m_cells[(size_t)n.cell]) > seasonRange((SeasonLayer)n.layer) * 1.12f + 6.0f) {
            m_near[i] = std::move(m_near.back());
            m_near.pop_back();
            m_dirty = true;
        } else ++i;
    }
    std::unordered_map<int, bool> have;
    for (const auto& n : m_near) have[n->cell] = true;
    for (int l = 0; l < kSeasonLayers; ++l) {
        const float r = seasonRange((SeasonLayer)l), s = kCell[l];
        const int x0 = (int)std::floor((f.eye.x - r) / s), x1 = (int)std::floor((f.eye.x + r) / s), z0 = (int)std::floor((f.eye.z - r) / s),
                  z1 = (int)std::floor((f.eye.z + r) / s);
        for (int x = x0; x <= x1; ++x) for (int z = z0; z <= z1; ++z) {
            const auto it = m_cellAt.find(cellKey(l, x, z));
            if (it == m_cellAt.end()) continue;
            const Cell& c = m_cells[(size_t)it->second];
            const float d = away(c);
            if (d > r || have.count(it->second)) continue;
            auto n = std::make_unique<Near>();
            n->cell = it->second; n->layer = l; n->id = m_nextId++; n->rough = d > kFine[l];
            n->up.resize(c.in.size());
            for (size_t i = 0; i < c.in.size(); ++i) n->up[i] = wants(c.in[i]);
            ask(*n);
            m_near.push_back(std::move(n));
        }
    }
}

void NySeasons::ask(Near& n) {
    const bool any = std::any_of(n.up.begin(), n.up.end(), [](uint8_t u) { return u != 0; });
    if (!any && !n.patch) { n.ready = true; n.day = m_day; return; }                           // nothing up and nothing to take away
    auto j = std::make_shared<Job>();
    j->id = n.id; j->cell = n.cell; j->layer = n.layer; j->day = m_day; j->up = n.up; j->rough = n.rough;
    n.asked = true;
    n.pushed = false;
    ++m_stats.jobs;
    if (!threaded) { bake(*j); std::lock_guard<std::mutex> g(m_lock); m_ready.push_back(j); return; }
    { std::lock_guard<std::mutex> g(m_lock); m_jobs.push_back(j); }
    if (!m_thread.joinable()) m_thread = std::thread([this] { worker(); });
    m_wake.notify_one();
}
void NySeasons::bake(Job& j) const {
    const double t = msNow();
    const std::vector<int>& in = m_cells[(size_t)j.cell].in;
    for (size_t i = 0; i < in.size(); ++i) if (j.up[i]) {
        const SeasonPlace& p = m_places[(size_t)in[i]];
        if (onHill(p)) buildLifted(p, j.part, j.extra, j.day, j.rough);
        else seasonBuild(p, j.part, j.extra, j.day, j.rough);
    }
    j.ms = (float)(msNow() - t);
}
void NySeasons::worker() {
    for (;;) {
        std::shared_ptr<Job> j;
        {
            std::unique_lock<std::mutex> g(m_lock);
            m_wake.wait(g, [&] { return m_quit || !m_jobs.empty(); });
            if (m_quit) return;
            j = m_jobs.front(); m_jobs.pop_front();
        }
        bake(*j);
        std::lock_guard<std::mutex> g(m_lock);
        m_ready.push_back(j);
    }
}

// Not every patch in one frame: each is a dozen uploads for whoever draws it.
void NySeasons::take(bool wait) {
    for (int count = 0; wait || count < 2; ++count) {
        std::shared_ptr<Job> j;
        for (;;) {
            { std::lock_guard<std::mutex> g(m_lock); if (!m_ready.empty()) { j = m_ready.front(); m_ready.pop_front(); } }
            if (j || !wait) break;
            if (std::none_of(m_near.begin(), m_near.end(), [](const std::unique_ptr<Near>& n) { return n->asked; })) return;
            std::this_thread::sleep_for(std::chrono::microseconds(200));
        }
        if (!j) return;
        m_stats.bakeMs = std::max(m_stats.bakeMs, j->ms);
        for (auto& n : m_near) if (n->id == j->id) {
            n->asked = false; n->ready = true; n->day = j->day; n->up = j->up;
            if (j->part.tris() == 0) n->patch.reset();
            else {
                if (!n->patch) {
                    n->patch = std::make_unique<SeasonPatch>();
                    n->patch->id = n->id;
                    n->patch->layer = (SeasonLayer)n->layer;
                    n->patch->range = seasonRange((SeasonLayer)n->layer);
                }
                n->patch->part = std::move(j->part);
                n->patch->part.bounds(n->patch->lo, n->patch->hi);
                ++n->patch->version;
            }
            n->solids = std::move(j->extra.solids);
            n->lamps = std::move(j->extra.lamps);
            m_dirty = true;
            break;
        }
    }
}

// ---- changing ------------------------------------------------------------------------------------------
namespace {
bool byLadder(SeasonItem i) {
    using I = SeasonItem;
    return i == I::PostGarland || i == I::PostFigure || i == I::PostFlags || i == I::ColourPost || i == I::TeamPost || i == I::ShopSwag ||
           i == I::ColourSwag || i == I::PaneBulbs;
}
Vec3 ladderFoot(const SeasonPlace& p) {
    using I = SeasonItem;
    const bool post =
        p.item == I::PostGarland || p.item == I::PostFigure || p.item == I::PostFlags || p.item == I::ColourPost || p.item == I::TeamPost;
    Vec3 q = post ? p.p(.85f, 0, 0) : p.p(0, 0, 1.55f);
    q.y = 0;
    return q;
}
}

void NySeasons::turn(const SeasonFeed& f, float dt) {
    // A few patches a frame; all of them within half a second.
    const size_t n = m_near.size(), some = std::min(n, std::max<size_t>(1, (size_t)((float)n * dt * 2.2f) + 1));
    const bool work = f.hour > 7.0f && f.hour < 21.0f;
    for (size_t e = 0; e < some; ++e) {
        Near& p = *m_near[m_round++ % n];
        if (p.asked || !p.ready) continue;
        const SeasonLayer l = (SeasonLayer)p.layer;
        const std::vector<int>& in = m_cells[(size_t)p.cell].in;
        const bool lies = l == SeasonLayer::Ridge || l == SeasonLayer::Cap || l == SeasonLayer::Frost;
        std::vector<uint8_t> next = p.up;
        bool any = p.pushed;
        const float far_ = away(m_cells[(size_t)p.cell]);
        const bool rough = far_ > kFine[p.layer] + (p.rough ? 0.0f : kKeep);
        if (rough != p.rough) { any = true; p.rough = rough; }
        for (size_t i = 0; i < in.size(); ++i) {
            const int id = in[i];
            const SeasonPlace& q = m_places[(size_t)id];
            const bool w = wants(id), daily = p.day != m_day && p.up[i] && seasonDaily(q.item);
            if (w == (p.up[i] != 0) && !daily) continue;
            if (id == m_crew.place && !p.pushed) continue;                     // they are at it
            if (!p.pushed && !lies && seen(f, q, l)) continue;                 // lying snow is under the ground at the moment it changes
            // One the player might like to see done, if he turns round. The date changes at midnight and
            // nobody is on a ladder then: near him it waits for the day, and what the day leaves over is done late.
            if (!p.pushed && !daily && byLadder(q.item)) {
                const float d = length(ladderFoot(q) - Vec3(f.eye.x, 0, f.eye.z));
                if (d < 42 && f.hour < 21.0f) {
                    SeasonPlace man; man.pos = ladderFoot(q); man.item = SeasonItem::Snowman; man.size = Vec3(0, 2, 0);
                    if (work && d > 14 && m_crew.place < 0 && m_rest <= 0 && !seen(f, man, SeasonLayer::Stand)) {
                        m_crew = SeasonCrew{};
                        m_crew.place = id; m_crew.up = w; m_crew.at = q.pos; m_crew.stand = ladderFoot(q);
                        m_crew.yaw = std::atan2(q.pos.x - m_crew.stand.x, q.pos.z - m_crew.stand.z);
                    }
                    continue;
                }
            }
            next[i] = w;
            any = true;
        }
        if (!any) { p.day = m_day; continue; }
        const std::vector<uint8_t> was = p.up;
        p.up = next;
        ask(p);
        if (p.asked) p.up = was;                                              // until the triangles are there
    }

    // ---- the crew ----
    m_rest = std::max(0.0f, m_rest - dt);
    if (m_crew.place < 0) return;
    if (m_crew.walking) {
        const Vec3 to = ladderFoot(m_places[(size_t)m_crew.place]) - m_crew.stand;
        const float d = length(to);
        if (d > .05f) { m_crew.yaw = std::atan2(to.x, to.z); m_crew.stand = m_crew.stand + to * (std::min(d, 1.1f * dt) / d); return; }
        const Vec3 at = m_crew.at - m_crew.stand;
        m_crew.yaw = std::atan2(at.x, at.z);
        m_crew.walking = false;
    }
    m_crew.done = std::min(1.0f, m_crew.done + dt / 38.0f);
    if (m_crew.done < 1.0f) return;
    // Done: it is up, whoever looks. The next one is on the same pavement, or they pack up.
    const int did = m_crew.place;
    const SeasonPlace& a = m_places[(size_t)did];
    if (isUp(did) != m_crew.up) {
        const int cell = cellOf(a);
        for (auto& p : m_near) if (p->cell == cell) {
            if (p->asked) return;
            const std::vector<int>& in = m_cells[(size_t)p->cell].in;
            const size_t i = (size_t)(std::lower_bound(in.begin(), in.end(), did) - in.begin());
            const std::vector<uint8_t> was = p->up;
            p->up[i] = m_crew.up;
            ask(*p);
            if (p->asked) p->up = was;
            return;
        }
    }
    int next = -1;
    float best = 30.0f;
    if (work) for (const auto& p : m_near) for (int id : m_cells[(size_t)p->cell].in) {
        const SeasonPlace& b = m_places[(size_t)id];
        if (!byLadder(b.item) || b.set != a.set || id == did) continue;
        const Vec3 to = ladderFoot(b) - m_crew.stand;
        const float d = length(to);
        // Straight along the street, or it would be across a road or through a stoop.
        if (d < best && std::min(std::fabs(to.x), std::fabs(to.z)) < .5f && d > 1 && wants(id) != isUp(id)) { best = d; next = id; }
    }
    if (next >= 0) {
        const SeasonPlace& b = m_places[(size_t)next];
        m_crew.place = next; m_crew.up = wants(next); m_crew.done = 0; m_crew.at = b.pos; m_crew.walking = true;
    } else {
        SeasonPlace man; man.pos = m_crew.stand; man.item = SeasonItem::Snowman; man.size = Vec3(0, 2, 0);
        if (!seen(f, man, SeasonLayer::Stand) || length(m_crew.stand + Vec3(0, liftOf(man), 0) - f.eye) > 90) { m_crew = SeasonCrew{}; m_rest = 25.0f; }
    }
}

void NySeasons::gather() {
    m_dirty = false;
    m_solids.clear();
    m_lamps.clear();
    m_stats.tris = 0;
    for (const auto& n : m_near) {
        if (n->patch) m_stats.tris += n->patch->part.tris();
        for (const CityLamp& l : n->lamps) m_lamps.push_back(l);
        for (const NewYork::Solid& s : n->solids) if (length(s.center - m_eye) < kSolidReach) m_solids.push_back(s);
    }
    m_stats.patches = (int)std::count_if(m_near.begin(), m_near.end(), [](const std::unique_ptr<Near>& n) { return n->patch != nullptr; });
    ++m_solidsVersion;
}
void NySeasons::each(const std::function<void(const SeasonPatch&)>& f) const { for (const auto& n : m_near) if (n->patch) f(*n->patch); }

void NySeasons::update(const SeasonFeed& f, float dt) {
    const float clock = f.hour + 24.0f * (float)(f.day - m_day), hours = clock - m_hour;
    if (m_day < -999999 || hours > 5.0f || hours < -.1f || length(f.eye - m_eye) > 300.0f) { settle(f); return; }
    m_day = f.day; m_hour = f.hour;
    // The plough comes within the hour; what it leaves lasts for days, unless it thaws.
    const float up = std::max(hours * .6f, dt * .012f), thaw = std::max(hours, 0.0f) * (.006f + .012f * std::max(f.warm - 1.0f, 0.0f));
    m_ridge = f.snow > m_ridge ? std::min(f.snow, m_ridge + up) : std::max(f.snow, m_ridge - thaw);
    m_cap = f.snow > m_cap ? std::min(f.snow, m_cap + up * 1.4f) : std::max(f.snow, m_cap - thaw * 4.0f - std::max(hours, 0.0f) * .02f);
    m_since += dt;
    if (m_since > .25f) { m_since = 0; load(f); }
    if (!m_near.empty()) turn(f, dt);
    take(false);
    if (m_dirty) gather();
    lower();
}
void NySeasons::lower() {
    for (const auto& n : m_near) if (n->patch) {
        const SeasonLayer l = (SeasonLayer)n->layer;
        n->patch->drop = l == SeasonLayer::Ridge   ? (1 - m_ridge) * .62f
                         : l == SeasonLayer::Cap   ? (1 - m_cap) * .16f
                         : l == SeasonLayer::Frost ? (m_cap - 1) * .42f
                                                   : 0.0f;
    }
}
void NySeasons::settle(const SeasonFeed& f) {
    m_day = f.day; m_hour = f.hour;
    m_ridge = m_cap = f.snow;
    m_crew = SeasonCrew{};
    m_rest = 8.0f;
    take(true);
    m_near.clear();
    load(f);
    take(true);
    gather();
    lower();
}

} // namespace pm
