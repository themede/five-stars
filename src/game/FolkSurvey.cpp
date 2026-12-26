// Going through the district once, hall by hall, and writing down where somebody
// could be. A place is only taken when there is floor under it, room round it and,
// for a seat, something drawn to sit on: a table of coordinates would be wrong the
// first time anybody moved a bench.
#include "FolkBody.h"
#include "FolkPlan.h"
#include "../audio/CitySound.h"
#include "../world/NyDetail.h"
#include "../world/NyElevated.h"
#include "../world/NyPark.h"
#include "../world/NyRelief.h"
#include "../world/NySubway.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <memory>
#include <thread>

namespace pm {
namespace {

using folk::unit;
Vec3 heading(float yaw) { return Vec3(std::sin(yaw), 0, std::cos(yaw)); }
Vec3 rightOf(const Vec3& d) { return Vec3(d.z, 0, -d.x); }
float yawOf(const Vec3& d) { return std::atan2(d.x, d.z); }

// What one hall comes to, on its own thread.
struct Found {
    std::vector<FolkSpot> spots;
    std::vector<FolkPath> paths;
    float area = 0.0f;
};

struct World {
    const NewYork& city;
    const NyDetail& detail;
    const StandTops& tops;
    const std::vector<FolkBusker>& buskers;
    uint32_t seed;
};

class Surveyor {
public:
    Surveyor(const World& w, const FolkRoom& room, int index, const std::vector<FolkTri>& tris) : m_w(w), m_r(room), m_index(index), m_tris(tris), m_seed(folk::mix(w.seed, (uint32_t)index)) {}

    void run(Found& out) {
        m_out = &out;
        const bool park = m_r.kind == FolkHall::Park, open = park || m_r.kind == FolkHall::Plaza;
        std::vector<NewYork::Solid> solids;
        const Vec3 mid = (m_r.lo + m_r.hi) * 0.5f;
        m_w.city.solidsNear(mid, 0.5f * lengthXZ(m_r.hi - m_r.lo) + 1.0f, solids);
        m_g.lay(m_r.lo, m_r.hi, m_r.floor, park ? 0.4f : open ? 0.25f : 0.2f, solids, m_tris, m_w.tops);
        // Out of doors stays out of doors.
        if (open) for (const NyRoom& r : m_w.detail.rooms) if (r.lo.y < 3.0f && r.hi.y > 0.5f) m_g.shut(r.lo - Vec3(0.5f, 0, 0.5f), r.hi + Vec3(0.5f, 0, 0.5f));
        for (const NyPlace& p : m_w.detail.places) if (p.use != NyUse::Seat && inside(p.pos, 0.0f)) m_g.flood(p.pos + Vec3(0, 0.02f, 0));
        for (const FolkBusker& b : m_w.buskers) if (inside(b.at, 0.0f)) m_g.flood(b.at + Vec3(0, 0.02f, 0));
        m_g.floodRest(open ? 60.0f : 5.0f);
        m_g.measure();
        out.area = m_g.area();
        if (out.area < 4.0f) return;

        for (const NyPlace& p : m_w.detail.places) if ((p.use == NyUse::Shop || p.use == NyUse::Work) && inside(p.pos, 0.3f) && !indoors(p.pos)) { keepOff(p); staff(p); }
        for (int i = 0; i < (int)m_w.buskers.size(); ++i) if (inside(m_w.buskers[(size_t)i].at, 0.0f)) busker(i);
        if (park) grounds();
        seats();
        for (const NyPlace& p : m_w.detail.places) if (p.use == NyUse::Look && inside(p.pos, 0.0f) && !indoors(p.pos)) sight(p);
        ways();
        if (m_r.kind == FolkHall::Subway || m_r.kind == FolkHall::Elevated) platform();
        if (m_r.kind == FolkHall::Shop || m_r.kind == FolkHall::Market) browsers();
        if (m_r.kind == FolkHall::Gym || (m_r.kind == FolkHall::Shop && m_r.shop == ShopKind::Gym)) gym();
        leaners();
        talkers();
        idlers();
    }

private:
    bool inside(const Vec3& p, float slack) const {
        return p.x > m_r.lo.x - slack && p.x < m_r.hi.x + slack && p.z > m_r.lo.z - slack && p.z < m_r.hi.z + slack && p.y > m_r.floor - 0.6f && p.y < m_r.floor + 2.6f;
    }
    bool indoors(const Vec3& p) const {
        if (m_r.kind != FolkHall::Park && m_r.kind != FolkHall::Plaza) return false;
        for (const NyRoom& r : m_w.detail.rooms) if (p.x > r.lo.x - 0.8f && p.x < r.hi.x + 0.8f && p.z > r.lo.z - 0.8f && p.z < r.hi.z + 0.8f && p.y > r.lo.y - 0.5f && p.y < r.hi.y) return true;
        return false;
    }
    uint32_t next() { return m_seed = folk::mix(m_seed, 77u); }
    float chance() { return (float)(next() >> 8) / 16777216.0f; }

    // Clear of everybody already there, of the counters' own ground and of the player's place at them.
    bool taken(const Vec3& p, float room) const {
        for (const FolkSpot& s : m_out->spots) if (lengthXZ(s.at - p) < room && std::fabs(s.at.y - p.y) < 1.5f) return true;
        for (const NyPlace* k : m_keep) {
            const Vec3 d = heading(k->yaw), o = p - k->pos;
            const float a = dot(o, d), b = dot(o, rightOf(d));
            if ((a > 0.55f && a < 3.2f && std::fabs(b) < 2.6f) || lengthXZ(o) < 0.75f) return true;
        }
        return indoors(p);
    }
    bool onWay(const Vec3& p, float room) const {
        for (const FolkPath& w : m_out->paths) for (const FolkNode& n : w.way.at) if (lengthXZ(n.p - p) < room) return true;
        return false;
    }
    FolkSpot& put(const Vec3& at, float yaw, FolkJob job, float busy = 1.0f) {
        FolkSpot s;
        s.at = at; s.yaw = wrapPi(yaw); s.job = job; s.busy = busy; s.hall = (int16_t)m_index; s.seed = next();
        m_out->spots.push_back(s);
        return m_out->spots.back();
    }

    // ---- behind the counter ------------------------------------------------------------
    void keepOff(const NyPlace& p) { m_keep.push_back(&p); }
    void staff(const NyPlace& p) {
        const Vec3 d = heading(p.yaw);
        Vec3 at;
        bool ok = false;
        // Behind it, as near to the middle as there is room.
        for (int k = 0; k < 40 && !ok; ++k) {
            const float need = k < 20 ? 0.20f : 0.09f;                  // some have to breathe in back there
            for (float u = 1.0f; u < 2.4f && !ok; u += 0.1f) {
                const int j = k % 20;
                at = p.pos + d * u + rightOf(d) * (0.15f * (float)((j + 1) / 2) * (j & 1 ? 1.0f : -1.0f));
                ok = m_g.clear(at.x, at.z) >= need && m_g.floorAt(at.x, at.z, at.y) && std::fabs(at.y - p.pos.y) < 0.5f;
            }
        }
        if (!ok) return;
        FolkSpot& s = put(at, p.yaw + PI, FolkJob::Work);
        float high = 0, off = 0;
        if (m_g.counter(at, s.yaw, high, off)) {
            s.fit.table = high; s.fit.tableAt = off;
            const ShopKind k = p.use == NyUse::Shop && m_r.kind == FolkHall::Shop ? (ShopKind)p.id : ShopKind::Count;
            s.does(FolkAct::Counter).does(FolkAct::Till);
            if (k == ShopKind::Bar || k == ShopKind::Diner || k == ShopKind::Coffee || m_r.kind == FolkHall::Bar || m_r.kind == FolkHall::Eatery || m_r.kind == FolkHall::Market) s.does(FolkAct::Wipe);
        } else s.does(FolkAct::ArmsFolded).does(FolkAct::Stand).does(FolkAct::OnHips);
        second(at, p, d);
    }
    // A second pair of hands where food is made: at whatever stove or worktop is behind.
    void second(const Vec3& first, const NyPlace& p, const Vec3& d) {
        const bool food = p.use == NyUse::Shop && (m_r.kind == FolkHall::Eatery || m_r.kind == FolkHall::Bar || (m_r.kind == FolkHall::Shop && (p.id == (int)ShopKind::Diner || p.id == (int)ShopKind::Pizza || p.id == (int)ShopKind::Coffee || p.id == (int)ShopKind::Bakery)));
        if (!food) return;
        for (int k = 0; k < 14; ++k) {
            const float v = (1.0f + 0.35f * (float)(k / 2)) * (k & 1 ? 1.0f : -1.0f);
            const Vec3 at = first + rightOf(d) * v;
            float y, high = 0, off = 0;
            if (m_g.clear(at.x, at.z) < 0.20f || !m_g.floorAt(at.x, at.z, y) || std::fabs(y - first.y) > 0.1f) continue;
            if (!m_g.counter(at, p.yaw, high, off)) continue;
            FolkSpot& s = put(Vec3(at.x, y, at.z), p.yaw, FolkJob::Work, 0.9f);
            s.fit.table = high; s.fit.tableAt = off;
            s.does(high < 1.02f && p.id != (int)ShopKind::Coffee ? FolkAct::Cook : FolkAct::Wipe);
            return;
        }
    }

    // ---- sitting down --------------------------------------------------------------------
    void seats() {
        std::vector<FolkChair> all;
        const bool rows = m_r.kind == FolkHall::Church || m_r.kind == FolkHall::Library || m_r.kind == FolkHall::Terminal || m_r.kind == FolkHall::Court;
        for (const NyPlace& p : m_w.detail.places) {
            if (p.use != NyUse::Seat || !inside(p.pos, 0.2f) || indoors(p.pos)) continue;
            const size_t had = all.size();
            m_g.chairs(p.pos, p.yaw, all, rows ? 16 : 5);
            const bool barber = std::strstr(p.name, "arber") != nullptr, music = std::strstr(p.name, "iano") || std::strstr(p.name, "organ");
            for (size_t i = had; i < all.size(); ++i) sitter(all[i], barber, music, i - had);
        }
        // The benches the streets' own furniture stands on.
        for (const NyBlock& b : m_w.city.blocks()) {
            if (b.px1 < m_r.lo.x || b.px0 > m_r.hi.x || b.pz1 < m_r.lo.z || b.pz0 > m_r.hi.z) continue;
            for (const CityFixture& f : b.fixtures) {
                if (f.kind != FixtureKind::Bench || !inside(f.base, -0.5f)) continue;
                for (float x : { -0.62f, 0.62f, 0.0f }) {
                    FolkChair c;
                    c.at = f.base + f.out * 0.03f + rightOf(f.out) * x; c.yaw = yawOf(f.out); c.seat = 0.476f; c.back = true;
                    all.push_back(c);
                    if (x != 0.0f) sitter(c, false, false, x > 0 ? 1 : 0);
                }
            }
        }
        const size_t had = all.size();
        m_g.strays(all, rows || m_r.kind == FolkHall::Park ? 90 : 40);
        // Among counters and desks a low box is a shelf, unless it has a back or a table to it.
        const bool desks = m_r.kind == FolkHall::Library || m_r.kind == FolkHall::Office || m_r.kind == FolkHall::Court;
        const bool goods = m_r.kind == FolkHall::Shop || m_r.kind == FolkHall::Market || m_r.kind == FolkHall::Eatery || m_r.kind == FolkHall::Bar;
        for (size_t i = had; i < all.size(); ++i) if (all[i].back || !(desks || (goods && !(all[i].table > 0)))) sitter(all[i], false, false, i - had);
        // Neighbours on a bench know each other, now and then.
        std::vector<FolkSpot>& s = m_out->spots;
        for (size_t a = 0; a < s.size(); ++a)
            for (size_t b = 0; b < s.size(); ++b) {
                if (a == b || s[a].job != FolkJob::Sit || s[b].job != FolkJob::Sit || s[a].mate >= 0 || s[b].mate >= 0 || s[a].fit.table > 0) continue;
                const Vec3 d = s[b].at - s[a].at;
                if (std::fabs(wrapPi(s[a].yaw - s[b].yaw)) > 0.2f || lengthXZ(d) > 0.95f || dot(d, rightOf(heading(s[a].yaw))) < 0.5f || m_r.kind == FolkHall::Church || m_r.kind == FolkHall::Library) continue;
                if (unit(s[a].seed, 5) > 0.35f) continue;
                s[a].mate = (int)b; s[b].mate = (int)a;                  // the first has the other on the right
                s[a].role = 0; s[b].role = 1;
            }
    }
    void sitter(const FolkChair& c, bool barber, bool music, size_t n) {
        if (indoors(c.at) || (c.seat > 0.58f && !(c.table > 0) && !music)) return;       // a high stool by itself is for something else
        FolkSpot& s = put(c.at, c.yaw, FolkJob::Sit, n < 2 ? 1.0f : 0.75f);
        s.fit.seat = c.seat; s.fit.table = c.table; s.fit.tableAt = c.tableAt;
        s.fit.rest = c.seat > 0.55f ? c.seat - 0.47f : 0.0f;
        const bool food = m_r.kind == FolkHall::Eatery || m_r.kind == FolkHall::Market || m_r.kind == FolkHall::Museum ||
                          (m_r.kind == FolkHall::Shop && (m_r.shop == ShopKind::Diner || m_r.shop == ShopKind::Pizza || m_r.shop == ShopKind::Coffee || m_r.shop == ShopKind::Bakery || m_r.shop == ShopKind::Deli));
        const bool bar = m_r.kind == FolkHall::Bar || (m_r.kind == FolkHall::Shop && m_r.shop == ShopKind::Bar);
        if (music) { s.fit.table = std::max(s.fit.table, s.fit.seat + 0.24f); s.fit.tableAt = 0.32f; s.does(FolkAct::SitType); s.busy = 0.6f; return; }
        if (barber) { s.does(FolkAct::Sit); barberAt(c); return; }
        if (c.table > 0) {
            if (c.seat > 0.55f) s.does(FolkAct::SitStool).does(food && c.table - c.seat < 0.36f ? FolkAct::SitEat : FolkAct::SitDrink).does(FolkAct::SitDrink);
            else if (food) s.does(FolkAct::SitEat).does(FolkAct::SitDrink).does(FolkAct::SitEat).does(FolkAct::SitTable);
            else if (bar) s.does(FolkAct::SitDrink).does(FolkAct::SitTable);
            else if (m_r.kind == FolkHall::Library || m_r.kind == FolkHall::Court) s.does(FolkAct::SitRead);
            else if (m_r.kind == FolkHall::Office) s.does(FolkAct::SitType).does(FolkAct::SitType).does(FolkAct::SitRead);
            else s.does(FolkAct::SitTable).does(FolkAct::SitRead).does(FolkAct::SitDrink);
            return;
        }
        if (m_r.kind == FolkHall::Church) { s.does(FolkAct::Sit); return; }
        s.does(FolkAct::Sit);
        if (c.seat > 0.40f) s.does(FolkAct::SitCrossed);
        const bool wait = m_r.kind == FolkHall::Terminal || m_r.kind == FolkHall::Subway || m_r.kind == FolkHall::Park || m_r.kind == FolkHall::Elevated;
        s.does(FolkAct::SitPhone).does(chance() < (wait ? 0.6f : 0.3f) ? FolkAct::SitPaper : chance() < 0.4f ? FolkAct::SitBook : wait ? FolkAct::SitDoze : FolkAct::SitPhone);
    }
    void barberAt(const FolkChair& c) {
        const Vec3 at = c.at - heading(c.yaw) * 0.62f;
        float y;
        if (m_g.clear(at.x, at.z) < 0.12f || !m_g.floorAt(at.x, at.z, y)) return;
        const int customer = (int)m_out->spots.size() - 1;
        FolkSpot& s = put(Vec3(at.x, y, at.z), c.yaw, FolkJob::Work);
        s.fit.table = c.seat + 0.80f; s.fit.tableAt = 0.40f;
        s.does(FolkAct::Barber);
        s.mate = customer;                                                 // nobody cuts the air
    }

    // ---- things to look at ------------------------------------------------------------------
    void sight(const NyPlace& p) {
        if (m_r.kind == FolkHall::Subway || m_r.kind == FolkHall::Shop) return;
        const Vec3 d = heading(p.yaw), r = rightOf(d);
        const bool candles = std::strstr(p.name, "candle") != nullptr, booth = std::strstr(p.name, "icket") || std::strstr(p.name, "desk") || std::strstr(p.name, "elescope");
        // The place itself is the player's. To one side, a step back, turned towards it.
        for (int k = 0; k < 2; ++k) {
            const float e = k ? -1.0f : 1.0f;
            Vec3 at = p.pos + r * (e * (0.95f + 0.25f * chance())) - d * (0.35f + 0.5f * chance());
            if (booth) at = p.pos - d * (1.0f + 0.9f * (float)k) + r * (0.15f * e);           // in line behind whoever is next
            if (!m_g.settle(at, 0.32f, 0.5f) || taken(at, 0.75f)) continue;
            const Vec3 to = p.pos + d * 1.1f - at;
            FolkSpot& s = put(at, booth ? p.yaw : yawOf(to), candles ? FolkJob::Pray : FolkJob::Look, k ? 0.6f : 1.0f);
            if (candles) { s.fit.seat = 0.0f; s.does(FolkAct::Bow).does(FolkAct::Kneel); }
            else if (booth) s.does(FolkAct::Stand).does(FolkAct::Phone).does(FolkAct::ArmsFolded).does(FolkAct::Bags);
            else s.does(FolkAct::Gaze).does(FolkAct::Photo).does(FolkAct::Gaze).does(FolkAct::ArmsFolded);
        }
    }

    // ---- where to go ---------------------------------------------------------------------------
    void ways() {
        const float area = m_g.area();
        if (area < 26.0f) return;
        const bool big = area > 400.0f;
        // Ends as far from each other as they come.
        std::vector<Vec3> ends;
        const int want = std::min(4 + (int)(area / 90.0f), m_r.kind == FolkHall::Park ? 26 : 14);
        for (int n = 0; n < want; ++n) {
            Vec3 best;
            float far_ = 0;
            for (int k = 0; k < 24; ++k) {
                Vec3 p;
                if (!m_g.pick(next(), big ? 0.6f : 0.36f, 99.0f, p) || indoors(p) || taken(p, 0.8f)) continue;
                if (m_g.anyPaved() && !m_g.paved(p.x, p.z)) continue;
                float d = 60.0f;
                for (const Vec3& e : ends) d = std::min(d, lengthXZ(e - p));
                d *= 0.7f + 0.3f * chance();
                if (d > far_) { far_ = d; best = p; }
            }
            if (far_ > 2.2f) ends.push_back(best);
        }
        const int most = m_r.kind == FolkHall::Park ? 26 : m_r.kind == FolkHall::Shop ? 2 : std::min(12, 2 + (int)(area / 110.0f));
        const float least = area > 120.0f ? 9.0f : 3.5f, longest = m_r.kind == FolkHall::Park ? 120.0f : 85.0f;
        for (int k = 0; k < most * 4 && (int)m_out->paths.size() < most && ends.size() > 1; ++k) {
            const size_t a = next() % ends.size(), b = next() % ends.size();
            if (a == b || lengthXZ(ends[a] - ends[b]) < least * 0.6f || lengthXZ(ends[a] - ends[b]) > longest) continue;
            bool had = false;
            for (const auto& u : m_used) had |= (u.first == a && u.second == b) || (u.first == b && u.second == a);
            FolkPath p;
            if (had || !m_g.way(ends[a], ends[b], p.way) || p.way.long_ < least || p.way.long_ > 1.6f * longest) continue;
            bool bad = false;
            for (const FolkNode& n : p.way.at) {
                bad |= indoors(n.p);
                for (const FolkSpot& s : m_out->spots) bad |= s.job != FolkJob::Sit && lengthXZ(s.at - n.p) < 0.5f && std::fabs(s.at.y - n.p.y) < 1.0f;
            }
            if (bad) continue;
            m_used.push_back({ a, b });
            p.hall = m_index; p.seed = next();
            p.busy = 1.0f;
            m_out->paths.push_back(std::move(p));
        }
    }

    // ---- a platform -------------------------------------------------------------------------------
    void platform() {
        const int want = m_r.kind == FolkHall::Subway ? 46 : 40;
        int n = 0;
        for (int k = 0; k < want * 12 && n < want; ++k) {
            Vec3 p, d;
            float dist;
            if (!m_g.pick(next(), 0.40f, 99.0f, p) || !m_g.towards(p, 4.0f, true, d, dist) || dist < 0.85f || taken(p, 0.95f)) continue;
            // Square to the edge: trains come from the side, and that is where they look.
            d = std::fabs(d.x) > std::fabs(d.z) ? Vec3(d.x > 0 ? 1.0f : -1.0f, 0, 0) : Vec3(0, 0, d.z > 0 ? 1.0f : -1.0f);
            FolkSpot& s = put(p, yawOf(d) + 0.5f * (chance() - 0.5f), FolkJob::Wait, dist < 1.9f ? 1.2f : 0.8f);
            switch (next() % 4u) {
            case 0:  s.does(FolkAct::Wait).does(FolkAct::Phone).does(FolkAct::Stand).does(FolkAct::Pockets); break;
            case 1:  s.does(FolkAct::Phone).does(FolkAct::Bags).does(FolkAct::Cup).does(FolkAct::Wait); break;
            case 2:  s.does(FolkAct::Paper).does(FolkAct::Phone).does(FolkAct::ArmsFolded).does(FolkAct::Call); break;
            default: s.does(FolkAct::Bags).does(FolkAct::Pockets).does(FolkAct::Phone).does(FolkAct::Stand); break;
            }
            ++n;
        }
    }

    // ---- customers -------------------------------------------------------------------------------------
    void browsers() {
        const int want = std::min(m_r.kind == FolkHall::Market ? 34 : 5, 1 + (int)(m_g.area() / 9.0f));
        int n = 0;
        for (int k = 0; k < want * 20 && n < want; ++k) {
            Vec3 p, d;
            float dist;
            if (!m_g.pick(next(), 0.27f, 0.62f, p) || !m_g.towards(p, 0.9f, false, d, dist) || taken(p, 0.8f) || onWay(p, 0.45f)) continue;
            FolkSpot& s = put(p, yawOf(d), FolkJob::Browse, n < 2 ? 1.0f : 0.7f);
            s.does(FolkAct::Stand).does(FolkAct::Gaze).does(FolkAct::Bags).does(m_r.shop == ShopKind::Books || m_r.shop == ShopKind::Pharmacy ? FolkAct::Phone : FolkAct::ArmsFolded);
            ++n;
        }
        // Somebody fills the shelves, where there is one at the height of a hand.
        if (m_r.kind != FolkHall::Shop || (m_r.shop != ShopKind::Deli && m_r.shop != ShopKind::Pharmacy && m_r.shop != ShopKind::Hardware && m_r.shop != ShopKind::Books && m_r.shop != ShopKind::Surplus)) return;
        for (int k = 0; k < 60; ++k) {
            Vec3 p, d;
            float dist;
            if (!m_g.pick(next(), 0.27f, 0.45f, p) || !m_g.towards(p, 0.7f, false, d, dist) || dist < 0.36f || taken(p, 0.9f) || onWay(p, 0.45f)) continue;
            d = std::fabs(d.x) > std::fabs(d.z) ? Vec3(d.x > 0 ? 1.0f : -1.0f, 0, 0) : Vec3(0, 0, d.z > 0 ? 1.0f : -1.0f);
            FolkSpot& s = put(p, yawOf(d), FolkJob::Work, 0.5f);
            s.fit.table = 1.42f; s.fit.tableAt = dist + 0.06f;
            s.does(FolkAct::Shelf);
            break;
        }
    }
    void gym() {
        for (int k = 0, n = 0; k < 120 && n < 5; ++k) {
            Vec3 p;
            if (!m_g.pick(next(), 0.62f, 99.0f, p) || taken(p, 1.5f) || onWay(p, 0.7f)) continue;
            FolkSpot& s = put(p, TWO_PI * chance(), FolkJob::Sport);
            if (n % 2) s.does(FolkAct::Stretch); else s.does(FolkAct::Box).does(FolkAct::Box).does(FolkAct::Stretch);
            ++n;
        }
    }

    // ---- against a wall ------------------------------------------------------------------------------------
    void leaners() {
        if (m_r.kind == FolkHall::Church || m_r.kind == FolkHall::Museum || m_r.kind == FolkHall::Library || m_r.kind == FolkHall::Eatery || (m_r.kind == FolkHall::Shop && m_r.shop != ShopKind::Bar)) return;
        const int want = std::min(8, 1 + (int)(m_g.area() / 120.0f));
        for (int k = 0, n = 0; k < want * 40 && n < want; ++k) {
            Vec3 p;
            if (!m_g.pick(next(), 0.27f, 0.85f, p)) continue;
            const Vec3 back = heading(HALF_PI * (float)(next() % 4u));
            const float face = m_g.wall(p, back);
            if (face > 1.0f) continue;
            const Vec3 at = p + back * (face - 0.30f);
            float y;
            if (!m_g.floorAt(at.x, at.z, y) || std::fabs(y - p.y) > 0.02f || m_g.clear(at.x, at.z) < 0.08f || taken(at, 1.0f) || onWay(at, 0.6f)) continue;
            // Nothing before the knees.
            const Vec3 ahead = at - back * 0.5f;
            if (m_g.clear(ahead.x, ahead.z) < 0.3f) continue;
            FolkSpot& s = put(Vec3(at.x, y, at.z), yawOf(-back), FolkJob::Stand, 0.9f);
            s.fit.wall = 0.30f;
            s.does(FolkAct::Lean);
            ++n;
        }
    }

    // ---- two and their conversation --------------------------------------------------------------------------
    void talkers() {
        const int want = m_r.kind == FolkHall::Shop ? (m_g.area() > 60.0f ? 1 : 0) : std::min(m_r.kind == FolkHall::Park ? 12 : 7, (int)(m_g.area() / 60.0f));
        for (int k = 0, n = 0; k < want * 30 && n < want; ++k) {
            Vec3 a, b;
            if (!m_g.pick(next(), 0.45f, 99.0f, a) || taken(a, 1.1f) || onWay(a, 0.75f)) continue;
            const float w = TWO_PI * chance();
            b = a + heading(w) * (0.95f + 0.2f * chance());
            if (m_g.clear(b.x, b.z) < 0.40f || !m_g.floorAt(b.x, b.z, b.y) || std::fabs(b.y - a.y) > 0.02f || taken(b, 1.1f) || onWay(b, 0.75f)) continue;
            const int i = (int)m_out->spots.size();
            const float busy = m_r.kind == FolkHall::Library || m_r.kind == FolkHall::Church ? 0.4f : 0.9f;
            FolkSpot& s = put(a, w, FolkJob::Talk, busy);
            s.mate = i + 1; s.role = 0; s.does(FolkAct::Talk);
            FolkSpot& o = put(b, w + PI, FolkJob::Talk, busy);
            o.mate = i; o.role = 1; o.does(FolkAct::Talk);
            ++n;
        }
    }

    void idlers() {
        if (m_r.kind == FolkHall::Shop || m_r.kind == FolkHall::Subway || m_r.kind == FolkHall::Elevated) return;
        const int want = std::min(m_r.kind == FolkHall::Terminal ? 26 : m_r.kind == FolkHall::Park ? 16 : 10, 1 + (int)(m_g.area() / 45.0f));
        for (int k = 0, n = 0; k < want * 20 && n < want; ++k) {
            Vec3 p;
            if (!m_g.pick(next(), 0.45f, 3.0f, p) || taken(p, 1.2f) || onWay(p, 0.7f)) continue;
            FolkSpot& s = put(p, TWO_PI * chance(), FolkJob::Stand, 0.7f);
            const bool drink = m_r.kind == FolkHall::Bar || m_r.kind == FolkHall::Lounge;
            const bool quiet = m_r.kind == FolkHall::Church || m_r.kind == FolkHall::Museum || m_r.kind == FolkHall::Library;
            if (quiet) s.does(FolkAct::Gaze).does(FolkAct::Stand).does(m_r.kind == FolkHall::Church ? FolkAct::Bow : FolkAct::Photo);
            else if (drink) s.does(FolkAct::Cup).does(FolkAct::Stand).does(FolkAct::Cup);
            else s.does(FolkAct::Phone).does(FolkAct::Call).does(n % 2 ? FolkAct::Cup : FolkAct::Bags).does(n % 3 ? FolkAct::Pockets : FolkAct::OnHips);
            ++n;
        }
        // One with a broom, and in a bar one with a tray.
        if (m_r.kind == FolkHall::Park || m_r.kind == FolkHall::Plaza || m_r.kind == FolkHall::Church || m_r.kind == FolkHall::Library) return;
        for (int k = 0; k < 60; ++k) {
            Vec3 p;
            if (!m_g.pick(next(), 0.75f, 9.0f, p) || taken(p, 1.4f) || onWay(p, 0.8f)) continue;
            const bool waits = m_r.kind == FolkHall::Bar || m_r.kind == FolkHall::Eatery || m_r.kind == FolkHall::Lounge;
            put(p, TWO_PI * chance(), FolkJob::Work, 0.7f).does(waits ? FolkAct::Tray : FolkAct::Sweep);
            break;
        }
    }

    // ---- music ------------------------------------------------------------------------------------------------
    void busker(int i) {
        const FolkBusker& b = m_w.buskers[(size_t)i];
        Vec3 at = b.at;
        if (!m_g.settle(at, b.act == FolkAct::Buckets ? 0.7f : 0.45f, 1.8f)) return;
        // With the wall behind: towards whichever side has the most floor.
        Vec3 out(0, 0, 1);
        float most = -1;
        for (int k = 0; k < 8; ++k) {
            const Vec3 d = heading(TWO_PI * (float)k / 8.0f);
            float run = 0;
            while (run < 7.0f && m_g.clear(at.x + d.x * run, at.z + d.z * run) > 0.2f) run += 0.25f;
            if (run > most) { most = run; out = d; }
        }
        FolkSpot& s = put(at, yawOf(out), FolkJob::Busk);
        s.busker = i; s.fit.seat = 0.375f; s.does(b.act);
        // A half ring of people, some in time with it.
        for (int k = 0; k < 9; ++k) {
            const float w = yawOf(out) + (-1.05f + 2.1f * (float)k / 8.0f) + 0.1f * (chance() - 0.5f), far_ = 2.7f + 1.3f * chance();
            Vec3 p = at + heading(w) * far_;
            if (!m_g.settle(p, 0.35f, 0.5f) || taken(p, 0.8f)) continue;
            const bool dances = b.act != FolkAct::Violin && k % 4 == 2;
            FolkSpot& l = put(p, yawOf(at - p), FolkJob::Listen, 0.75f - 0.06f * std::fabs((float)k - 4.0f));
            l.busker = i;
            if (dances) l.does(FolkAct::Dance);
            else l.does(FolkAct::Clap).does(FolkAct::Stand).does(k & 1 ? FolkAct::ArmsFolded : FolkAct::Photo).does(FolkAct::Cup);
        }
    }

    // ---- the park's own games -----------------------------------------------------------------------------------
    void grounds() {
        auto stand = [&](const Vec3& c, float dx, float dz, float yaw, FolkJob job, FolkAct a, float busy) {
            Vec3 p = c + Vec3(dx, 0, dz);
            if (m_g.settle(p, 0.45f, 1.6f) && !taken(p, 1.2f)) put(p, yaw, job, busy).does(a);
        };
        stand(nypark::kCourt, -3.0f, 1.0f, 0.6f, FolkJob::Sport, FolkAct::Dribble, 1.3f);
        stand(nypark::kCourt, 2.5f, -2.5f, -1.2f, FolkJob::Sport, FolkAct::Dribble, 0.9f);
        stand(nypark::kCourt, 0.5f, 4.0f, PI, FolkJob::Sport, FolkAct::OnHips, 1.0f);
        stand(nypark::kCourt, -1.0f, -4.5f, 0.3f, FolkJob::Sport, FolkAct::Stretch, 0.9f);
        stand(nypark::kPond, 0.0f, -21.0f, 0.0f, FolkJob::Look, FolkAct::Gaze, 1.0f);
        stand(nypark::kPond, 9.0f, -20.0f, 0.2f, FolkJob::Look, FolkAct::Photo, 0.9f);
        stand(nypark::kPlay, 5.0f, -7.0f, 0.3f, FolkJob::Stand, FolkAct::ArmsFolded, 1.0f);
        stand(nypark::kPlay, -4.0f, -6.0f, 0.5f, FolkJob::Stand, FolkAct::Phone, 1.0f);
        for (int k = 0; k < 6; ++k) {                                     // on the grass, away from it all
            Vec3 p;
            for (int t = 0; t < 30; ++t)
                if (m_g.pick(next(), 1.2f, 99.0f, p) && !m_g.paved(p.x, p.z) && !taken(p, 3.0f) && !indoors(p)) { put(p, TWO_PI * chance(), FolkJob::Sport, 0.8f).does(k & 1 ? FolkAct::Stretch : k == 2 ? FolkAct::Box : FolkAct::Dance); break; }
        }
    }

    const World& m_w;
    const FolkRoom& m_r;
    int m_index;
    const std::vector<FolkTri>& m_tris;
    uint32_t m_seed;
    FolkGround m_g;
    Found* m_out = nullptr;
    std::vector<const NyPlace*> m_keep;
    std::vector<std::pair<size_t, size_t>> m_used;
};

// ---- which halls there are --------------------------------------------------------------------------------------
void hallsOf(const NewYork& city, const NyDetail& d, const std::vector<FolkBusker>& buskers, std::vector<FolkRoom>& out) {
    auto hours = [](FolkRoom& r, float a, float b) { r.from = a; r.to = b; };
    for (const NyRoom& r : d.rooms) {
        if (r.home) continue;
        FolkRoom o;
        o.lo = r.lo; o.hi = r.hi; o.floor = r.lo.y + 0.02f; o.name = r.name; o.kind = folkHallOf(r.name);
        if (o.kind == FolkHall::None) continue;
        if (r.lo.y < -0.7f && r.lo.y > -2.0f) o.floor = 0.02f;             // tracks between the platforms
        switch (o.kind) {
        case FolkHall::Library: hours(o, 9, 20.5f); break;
        case FolkHall::Museum:  hours(o, 10, 18); break;
        case FolkHall::Court:   hours(o, 8.5f, 17.5f); break;
        case FolkHall::Church:  hours(o, 6.5f, 21); break;
        case FolkHall::Market:  hours(o, 7, 20); break;
        case FolkHall::Eatery:  hours(o, 7, 23.5f); break;
        case FolkHall::Bar:     hours(o, 15, 2); break;
        case FolkHall::Lounge:  hours(o, 9, 24); break;
        case FolkHall::Lobby:   hours(o, 6.5f, 22); break;
        case FolkHall::Office:  hours(o, 7.5f, 1); break;
        case FolkHall::Subway:
            for (const nysub::Station& s : nysub::kStation) {
                const Vec3 mid = (r.lo + r.hi) * 0.5f;
                const Vec3 at = s.shuttle ? Vec3(s.mid, 0, nysub::kShuttleZ) : Vec3(nysub::kX, 0, s.mid);
                if (lengthXZ(mid - at) < 6.0f && !std::strcmp(s.name, r.name)) o.floor = s.platformY();
            }
            break;
        case FolkHall::Shop:
            for (const NyPlace& p : d.places) {
                if (p.use != NyUse::Shop || p.pos.x < r.lo.x - 0.3f || p.pos.x > r.hi.x + 0.3f || p.pos.z < r.lo.z - 0.3f || p.pos.z > r.hi.z + 0.3f || std::fabs(p.pos.y - r.lo.y) > 1.0f) continue;
                o.shop = (ShopKind)p.id;
                const ShopHours h = shopHours(shopAt(o.shop, p.name));
                hours(o, h.from, h.to);
            }
            if (o.shop == ShopKind::Count) o.kind = FolkHall::Lobby;
            break;
        default: break;
        }
        out.push_back(o);
    }
    // Rooms that open into each other and are of a kind are one: a nave and its aisles.
    for (bool again = true; again;) {
        again = false;
        for (size_t a = 0; a < out.size() && !again; ++a)
            for (size_t b = a + 1; b < out.size() && !again; ++b) {
                FolkRoom &p = out[a], &q = out[b];
                if (p.kind != q.kind || p.kind == FolkHall::Shop || p.kind == FolkHall::Subway || p.kind == FolkHall::Tickets || std::fabs(p.floor - q.floor) > 0.1f) continue;
                if (p.lo.x > q.hi.x + 1.0f || q.lo.x > p.hi.x + 1.0f || p.lo.z > q.hi.z + 1.0f || q.lo.z > p.hi.z + 1.0f) continue;
                const Vec3 lo(std::min(p.lo.x, q.lo.x), std::min(p.lo.y, q.lo.y), std::min(p.lo.z, q.lo.z)), hi(std::max(p.hi.x, q.hi.x), std::max(p.hi.y, q.hi.y), std::max(p.hi.z, q.hi.z));
                auto plan = [](const Vec3& l, const Vec3& h) { return (h.x - l.x) * (h.z - l.z); };
                if (plan(lo, hi) > 1.7f * (plan(p.lo, p.hi) + plan(q.lo, q.hi))) continue;
                p.lo = lo; p.hi = hi;
                out.erase(out.begin() + (long long)b);
                again = true;
            }
    }
    for (const nyel::Station& s : nyel::kStation) {
        FolkRoom o;
        o.kind = FolkHall::Elevated; o.name = "Third Avenue platforms"; o.floor = nyel::kFloorY;
        o.lo = Vec3(nyel::kX - 10.5f, nyel::kFloorY - 0.4f, s.z - nyel::kPlatformHalf); o.hi = Vec3(nyel::kX + 10.5f, nyel::kFloorY + 4.0f, s.z + nyel::kPlatformHalf);
        out.push_back(o);
    }
    FolkRoom park;
    park.kind = FolkHall::Park; park.name = "Hamilton Green";
    park.lo = Vec3(ny::kParkX0 + 1.0f, -0.2f, ny::kParkZ0 + 1.0f); park.hi = Vec3(ny::kParkX1 - 1.0f, 6.0f, ny::kParkZ1 - 1.0f);
    out.push_back(park);
    // The paved ground round the great buildings, and wherever somebody plays.
    auto square = [&](const NyBlock& b, const char* name) {
        for (const FolkRoom& r : out) if (r.kind == FolkHall::Plaza && lengthXZ((r.lo + r.hi) * 0.5f - Vec3(0.5f * (b.px0 + b.px1), 0, 0.5f * (b.pz0 + b.pz1))) < 5.0f) return;
        FolkRoom o;
        o.kind = FolkHall::Plaza; o.name = name;
        o.lo = Vec3(b.px0 + 0.9f, -0.2f, b.pz0 + 0.9f); o.hi = Vec3(b.px1 - 0.9f, 6.0f, b.pz1 - 0.9f);
        out.push_back(o);
    };
    square(city.site(NySite::GlassPlaza), "Thorne Plaza"); square(city.site(NySite::Library), "Library steps"); square(city.site(NySite::Museum), "Museum steps");
    square(city.site(NySite::Courthouse), "Court square"); square(city.site(NySite::Terminal), "Terminal front"); square(city.site(NySite::Wedge), "Wedge square");
    for (const FolkBusker& b : buskers) {
        bool in = false;
        for (const FolkRoom& r : out) in |= b.at.x > r.lo.x && b.at.x < r.hi.x && b.at.z > r.lo.z && b.at.z < r.hi.z && b.at.y > r.floor - 0.6f && b.at.y < r.floor + 2.6f;
        if (in) continue;
        FolkRoom o;
        o.kind = FolkHall::Plaza; o.name = "By the water";
        o.lo = b.at - Vec3(7, 0, 9); o.hi = b.at + Vec3(7, 0, 9); o.lo.y = -0.2f; o.hi.y = 6.0f;
        out.push_back(o);
    }
}

} // namespace

void FolkPlan::survey(const NewYork& city, const NyDetail& detail, const StandTops& tops, uint32_t seed) {
    rooms.clear(); spots.clear(); paths.clear(); buskers.clear();
    std::vector<CityPlace> sounds;
    cityPlaces(city, sounds);
    for (const CityPlace& p : sounds) {
        if (p.when != CityWhen::Buskers) continue;
        FolkBusker b;
        b.at = p.a; b.on = p.on; b.off = p.off; b.seed = p.seed;
        b.act = p.kind == CityVoiceKind::Buckets ? FolkAct::Buckets : p.kind == CityVoiceKind::Violin ? FolkAct::Violin : FolkAct::Sax;
        float y = 0.0f, t;                                                // the sound comes from the hands, the feet are lower
        if (tops.below(b.at.x, b.at.z, b.at.y + 0.1f, t)) y = std::max(t, tops.noGround(b.at.x, b.at.z, b.at.y) ? t : 0.0f);
        b.at.y = y;
        buskers.push_back(b);
    }
    hallsOf(city, detail, buskers, rooms);

    // Every triangle to the halls it is in, by way of a coarse map.
    constexpr float kMap = 16.0f, kOff = 4096.0f;
    constexpr int kSide = (int)(2.0f * kOff / kMap);
    std::vector<std::vector<int>> map((size_t)(kSide * kSide));
    auto cell = [&](float v) { return std::max(0, std::min(kSide - 1, (int)((v + kOff) / kMap))); };
    for (int i = 0; i < (int)rooms.size(); ++i)
        for (int z = cell(rooms[(size_t)i].lo.z); z <= cell(rooms[(size_t)i].hi.z); ++z)
            for (int x = cell(rooms[(size_t)i].lo.x); x <= cell(rooms[(size_t)i].hi.x); ++x) map[(size_t)(z * kSide + x)].push_back(i);
    std::vector<std::vector<FolkTri>> tris(rooms.size());
    auto give = [&](const SimpleMeshData& m, bool paved) {
        for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
            const SimpleVertex &a = m.verts[m.idx[i]], &b = m.verts[m.idx[i + 1]], &c = m.verts[m.idx[i + 2]];
            const Vec3 mid = (a.pos + b.pos + c.pos) * (1.0f / 3.0f);
            const std::vector<int>& here = map[(size_t)(cell(mid.z) * kSide + cell(mid.x))];
            for (int k : here) {
                const FolkRoom& r = rooms[(size_t)k];
                if (mid.x < r.lo.x - 0.2f || mid.x > r.hi.x + 0.2f || mid.z < r.lo.z - 0.2f || mid.z > r.hi.z + 0.2f || mid.y < r.floor - 0.7f || mid.y > r.floor + 4.2f) continue;
                tris[(size_t)k].push_back({ a.pos, b.pos, c.pos, a.nrm.y, paved });
            }
        }
    };
    for (const NyPart& p : detail.parts) for (int s = 0; s < (int)NySkin::Count; ++s) give(p.skin[s], nyBase((NySkin)s) == NySkin::Pavement);
    // The park's straight paths belong to the layout.
    for (const NyBlock& b : city.blocks()) {
        if (b.zone != NyZone::Park) continue;
        for (const NyBox& x : b.boxes) {
            if (nyBase(x.skin) != NySkin::Pavement || x.center.y + x.half.y > 0.3f) continue;
            const float y = x.center.y + x.half.y;
            const Vec3 p[4] = { Vec3(x.center.x - x.half.x, y, x.center.z - x.half.z), Vec3(x.center.x + x.half.x, y, x.center.z - x.half.z), Vec3(x.center.x + x.half.x, y, x.center.z + x.half.z), Vec3(x.center.x - x.half.x, y, x.center.z + x.half.z) };
            for (size_t k = 0; k < rooms.size(); ++k) if (rooms[k].kind == FolkHall::Park) { tris[k].push_back({ p[0], p[1], p[2], 1.0f, true }); tris[k].push_back({ p[0], p[2], p[3], 1.0f, true }); }
        }
    }

    // Each hall by itself, so on every core there is; put together in their order.
    const World world{ city, detail, tops, buskers, seed };
    std::vector<Found> found(rooms.size());
    std::atomic<int> turn{ 0 };
    auto work = [&] {
        for (int i; (i = turn.fetch_add(1)) < (int)rooms.size();) {
            const auto s = std::make_unique<Surveyor>(world, rooms[(size_t)i], i, tris[(size_t)i]);
            s->run(found[(size_t)i]);
        }
    };
    std::vector<std::thread> hands;
    const int cores = (int)std::thread::hardware_concurrency();
    for (int i = 1; i < std::min(12, cores - 1); ++i) hands.emplace_back(work);
    work();
    for (std::thread& h : hands) h.join();
    for (size_t i = 0; i < rooms.size(); ++i) {
        FolkRoom& r = rooms[i];
        r.area = found[i].area;
        r.spot0 = (int)spots.size(); r.spots = (int)found[i].spots.size();
        r.path0 = (int)paths.size(); r.paths = (int)found[i].paths.size();
        for (FolkSpot& s : found[i].spots) { if (s.mate >= 0) s.mate += r.spot0; spots.push_back(s); }
        for (FolkPath& p : found[i].paths) paths.push_back(std::move(p));
    }
    lift();
}

// relief: a hall goes up with its house, a pavement with the hill. Tunnels stay.
void FolkPlan::lift() {
    if (!NyRelief::on()) return;
    for (FolkSpot& s : spots) s.at = NyRelief::lifted(s.at);
    for (FolkBusker& b : buskers) b.at = NyRelief::lifted(b.at);
    for (FolkPath& p : paths)
        for (const FolkNode& n : p.way.at) if (n.p.y > -0.6f && Land::floorAt(n.p.x, n.p.z) > 0.0f) { p.hill = true; break; }
    for (FolkRoom& r : rooms) {
        if (r.floor < -0.6f || r.hi.x < NyRelief::kX0 || r.lo.x > NyRelief::kX1 || r.hi.z < NyRelief::kZ0 || r.lo.z > NyRelief::kZ1) continue;
        if (r.kind != FolkHall::Street && r.kind != FolkHall::Plaza && r.kind != FolkHall::Park) {
            const float up = NyRelief::datum(Vec3(0.5f * (r.lo.x + r.hi.x), std::max(1.0f, r.floor + 1.0f), 0.5f * (r.lo.z + r.hi.z)));
            r.lo.y += up; r.hi.y += up; r.floor += up;
            continue;
        }
        // Out of doors it reaches from its lowest ground to over its highest.
        float low = 1e9f, high = 0.0f;
        const int nx = 1 + (int)((r.hi.x - r.lo.x) / 4.0f), nz = 1 + (int)((r.hi.z - r.lo.z) / 4.0f);
        for (int i = 0; i <= nx; ++i) for (int k = 0; k <= nz; ++k) {
            const float y = Land::streetAt(lerpf(r.lo.x, r.hi.x, (float)i / (float)nx), lerpf(r.lo.z, r.hi.z, (float)k / (float)nz));
            low = std::min(low, y); high = std::max(high, y);
        }
        r.lo.y += low; r.hi.y += high; r.floor += low;
    }
}

} // namespace pm
