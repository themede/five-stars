// The plan of the seasons, the calendar, and what the player may and may not see change.
// ny_seasons.exe [list] : prints how often every thing stands somewhere
#include "city_events_town.h"
#include "../src/world/NySeasons.h"
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
using namespace pm;
#include "ny_seasons_cars.h"

static int g_bad = 0;
static void check(bool ok, const char* what) { printf("  %s  %s\n", ok ? "ok " : "BAD", what); if (!ok) ++g_bad; }

static void calendar() {
    printf("calendar\n");
    bool range = true, ends = true, order = true;
    for (int s = 0; s < kSeasonSets; ++s) {
        int days = 0;
        for (int d = 0; d < 365; ++d) { const float v = seasonShare((SeasonSet)s, d); range = range && v >= 0 && v <= 1; days += v > 0; }
        ends = ends && days > 0 && days < 330;
        // A thing goes up once in a year and comes down once.
        for (uint32_t seed = 1; seed < 60; ++seed) {
            int flips = 0;
            for (int d = 0; d < 365; ++d) flips += seasonUp((SeasonSet)s, seed, d) != seasonUp((SeasonSet)s, seed, d + 1 == 365 ? 0 : d + 1);
            order = order && flips <= 2;
        }
    }
    check(range, "shares lie between nothing and all");
    check(ends, "every set has its days, and none lasts the year");
    check(order, "a thing goes up once and comes down once");
    check(seasonShare(SeasonSet::Holiday, 358) == 1.0f && seasonShare(SeasonSet::Holiday, 200) == 0.0f, "lights in December, none in July");
    check(seasonShare(SeasonSet::National, 184) > .9f && seasonShare(SeasonSet::Pumpkins, 303) == 1.0f &&
              seasonShare(SeasonSet::YearEnd, 364) == 1.0f,
          "Founding Day, pumpkin night, the last night");
    float full[4] = {};
    for (uint32_t t = 1; t < 200; ++t) {
        full[0] += seasonCrown(20, t).full;
        full[1] += seasonCrown(190, t).full;
        full[2] += seasonCrown(318, t).full;
        full[3] += seasonCrown(118, t).full;
    }
    check(full[0] < 1 && full[1] > 198 && full[2] > 20 && full[2] < 160 && full[3] > 20,
          "trees bare in January, full in July, thin in November and April");
    check(seasonChill(15) < -15 && seasonChill(200) > 2 && seasonSnowWish(200) == 0 && seasonSnowWish(20) > .2f, "cold when it is cold");
}

// Whatever stands on the ground: not in a house, not on a roadway it has no business on, not
// before a door, not at a corner where people wait, not in another of its own season.
static void standing(const Town& t, const NySeasons& s) {
    printf("standing\n");
    const auto& all = s.places();
    int in = 0, road = 0, door = 0, corner = 0, twice = 0, narrow = 0, n = 0;
    struct Foot { Vec3 lo, hi; int id; };
    std::map<std::pair<int, int>, std::vector<Foot>> grid;
    std::map<std::pair<int, int>, std::vector<Vec3>> doors;
    for (const NyPlace& p : t.d.places) doors[{ (int)std::floor(p.pos.x / 16), (int)std::floor(p.pos.z / 16) }].push_back(p.pos);
    std::map<int, int> who;
    for (size_t i = 0; i < all.size(); ++i) {
        const SeasonPlace& p = all[i];
        const SeasonMake& m = seasonMake(p.item);
        if (!m.stands || p.pos.y > .5f || m.layer == SeasonLayer::Ridge || m.layer == SeasonLayer::Tall) continue;
        ++n;
        const SeasonRoom r = m.room(p.size);
        Vec3 lo(1e9f, 0, 1e9f), hi(-1e9f, 0, -1e9f);
        for (float x : { r.x0 + .12f, r.x1 - .12f })
            for (float z : { r.z0 + .12f, r.z1 - .12f }) {
                const Vec3 q = p.p(x, 0, z);
                lo = minV(lo, q);
                hi = maxV(hi, q);
            }
        const Vec3 mid = (lo + hi) * .5f;
        bool wall = false;
        // Steps belong to a door's own stoop; the rest has a floor to itself.
        const bool steps = p.item == SeasonItem::StoopPumpkins || p.item == SeasonItem::StoopFirs || p.item == SeasonItem::StoopFlags;
        if (!steps) for (float x : { lo.x, mid.x, hi.x }) for (float z : { lo.z, mid.z, hi.z }) wall = wall || t.tops.wallBetween(x, z, x, z, 1.0f);
        if (wall) { ++in; ++who[(int)p.item]; printf("     in a wall: %s at %.1f %.1f\n", m.name, p.pos.x, p.pos.z); }
        const NyBlock* b = nullptr;
        for (const NyBlock* k : t.city.allBlocks()) if (mid.x > k->px0 && mid.x < k->px1 && mid.z > k->pz0 && mid.z < k->pz1) { b = k; break; }
        if (!m.onRoad && (!b || lo.x < b->px0 - .02f || hi.x > b->px1 + .02f || lo.z < b->pz0 - .02f || hi.z > b->pz1 + .02f)) {
            ++road;
            printf("     over a kerb: %s at %.1f %.1f\n", m.name, p.pos.x, p.pos.z);
        }
        if (b && !m.onRoad && r.y1 > .9f)
            for (float cx : { b->px0, b->px1 })
                for (float cz : { b->pz0, b->pz1 })
                    if (lo.x < cx + 2.6f && hi.x > cx - 2.6f && lo.z < cz + 2.6f && hi.z > cz - 2.6f) {
                        ++corner;
                        printf("     at a corner: %s at %.1f %.1f\n", m.name, p.pos.x, p.pos.z);
                        break;
                    }
        // Past it there is a metre to walk: from its back to the wall, or from its front to the kerb.
        if (b && !steps) {
            const float wx = mid.x < b->x0   ? b->x0 - b->px0
                             : mid.x > b->x1 ? b->px1 - b->x1
                                             : 0,
                        wz = mid.z < b->z0   ? b->z0 - b->pz0
                             : mid.z > b->z1 ? b->pz1 - b->z1
                                             : 0;
            if (wx > 0 && wz <= 0 && wx - (hi.x - lo.x) < .95f) ++narrow;
            if (wz > 0 && wx <= 0 && wz - (hi.z - lo.z) < .95f) ++narrow;
        }
        const int gx = (int)std::floor(mid.x / 16), gz = (int)std::floor(mid.z / 16);
        if (!steps) for (int dx = -1; dx <= 1; ++dx) for (int dz = -1; dz <= 1; ++dz) {
                    for (const Vec3& q : doors[{ gx + dx, gz + dz }])
                        if (q.y < 1 && q.x > lo.x - .35f && q.x < hi.x + .35f && q.z > lo.z - .35f && q.z < hi.z + .35f) {
                            ++door;
                            printf("     at a door: %s at %.1f %.1f\n", m.name, p.pos.x, p.pos.z);
                        }
                    for (const Foot& o : grid[{ gx + dx, gz + dz }])
                        if (all[(size_t)o.id].set == p.set && lo.x < o.hi.x && hi.x > o.lo.x && lo.z < o.hi.z && hi.z > o.lo.z) ++twice;
        }
        if (!steps) grid[{ gx, gz }].push_back({ lo, hi, (int)i });
    }
    printf("  %d things on the ground: %d in a wall, %d over a kerb, %d at a door, %d at a corner, %d on another, %d with no way past\n", n, in, road,
           door, corner, twice, narrow);
    for (const auto& w : who) printf("     in a wall: %d of %s\n", w.second, seasonMake((SeasonItem)w.first).name);
    check(n > 3000 && in == 0, "none in a house");
    check(road == 0, "none over a kerb"); check(door == 0, "none before a door"); check(corner == 0, "corners free for those who cross");
    check(twice == 0, "none on another of its season"); check(narrow == 0, "a way past each of them");
}

// Weeks go by in minutes while the player stands, looks about and walks: does anything change that he sees?
static void changes(const Town& t, NySeasons& s) {
    printf("changes\n");
    (void)t;
    struct Walk {
        Vec3 a, b;
        int day;
    } walks[] = { { Vec3(-150, 0, 794), Vec3(-250, 0, 794), 322 },
                  { Vec3(-334, 0, -58), Vec3(-334, 0, 60), 168 },
                  { Vec3(330, 0, -716), Vec3(260, 0, -716), 26 },
                  { Vec3(-150, 0, 794), Vec3(-250, 0, 794), 280 } };
    int seenOnes = 0, made = 0, worked = 0, crews = 0, could = 0;
    double worst = 0, sum = 0; int frames = 0;
    for (const Walk& w : walks) {
        SeasonFeed f; f.day = w.day; f.hour = 9; f.eye = w.a + Vec3(0, 1.7f, 0); f.fwd = normalize(w.b - w.a); f.cosView = .72f;
        s.settle(f);
        std::vector<int> about;
        for (size_t i = 0; i < s.places().size(); ++i) {
            const SeasonLayer l = seasonMake(s.places()[i].item).layer;
            if (lengthXZ(s.places()[i].pos - f.eye) < 60 && l != SeasonLayer::Ridge && l != SeasonLayer::Cap && l != SeasonLayer::Frost)
                about.push_back((int)i);
        }
        std::vector<char> was;
        for (int i : about) {
            was.push_back(s.isUp(i));
            const SeasonItem k = s.places()[(size_t)i].item;
            could += k == SeasonItem::PostGarland || k == SeasonItem::ShopSwag || k == SeasonItem::ColourPost;
        }
        for (int k = 0; k < 9000; ++k) {
            f.hour += 14 * 24.0f / 9000.0f; if (f.hour >= 24) { f.hour -= 24; ++f.day; }
            const float along = .5f - .5f * std::cos((float)k * .0014f), a = (float)k * .004f;
            const Vec3 d = normalize(w.b - w.a), look = normalize(d + Vec3(d.z, 0, -d.x) * (1.4f * std::sin(a)));
            f.eye = lerp(w.a, w.b, along) + Vec3(0, 1.7f, 0); f.fwd = (k / 1500) % 2 ? look * -1.0f : look;
            const int crew = s.crew().place;
            const double t0 = nowMs();
            s.update(f, 1 / 30.0f);
            crews += s.crew().place >= 0 && s.crew().place != crew;
            const double ms = nowMs() - t0; sum += ms; ++frames; worst = std::max(worst, ms);
            for (size_t i = 0; i < about.size(); ++i) {
                const char now = s.isUp(about[i]);
                if (now == was[i]) continue;
                was[i] = now; ++made;
                if (about[i] == crew) { ++worked; continue; }
                const SeasonPlace& p = s.places()[(size_t)about[i]];
                const SeasonRoom r = seasonMake(p.item).room(p.size);
                const Vec3 to = p.p(.5f * (r.x0 + r.x1), .5f * (r.y0 + r.y1), .5f * (r.z0 + r.z1)) - f.eye;
                if (length(to) < seasonRange(seasonMake(p.item).layer) && dot(to, f.fwd) > f.cosView * length(to)) {
                    ++seenOnes;
                    if (seenOnes < 8)
                        printf("     seen to change: %s at %.0f %.0f, %.0f m off\n", seasonMake(p.item).name, p.pos.x, p.pos.z, length(to));
                }
            }
        }
    }
    printf("  %d changes in eight weeks, %d by the crew, %d seen; a frame %.3f ms, the worst %.2f with building in it\n", made, worked, seenOnes,
           sum / frames, worst);
    printf("  %d jobs begun on ladders, %d things for them near\n", crews, could);
    check(made > 150 && worked > 0, "streets are dressed and undressed");
    check(seenOnes == 0, "nothing changes in sight unless somebody does it");

    // ---- snow rises ----
    SeasonFeed f; f.day = 12; f.hour = 12; f.eye = Vec3(330, 1.7f, -716); f.fwd = Vec3(-1, 0, 0); f.warm = -5;
    s.settle(f);
    float step = 0, from = 0; std::map<uint32_t, float> drop;
    f.snow = 1;
    for (int k = 0; k < 3000; ++k) {
        s.update(f, .1f);
        s.each([&](const SeasonPatch& p) {
            if (p.layer != SeasonLayer::Ridge && p.layer != SeasonLayer::Cap) return;
            const auto o = drop.find(p.id);
            if (o != drop.end()) step = std::max(step, std::fabs(o->second - p.drop));
            drop[p.id] = p.drop;
            from = std::max(from, p.drop);
        });
    }
    float left = 0; for (const auto& d : drop) left = std::max(left, d.second);
    printf("  snow: from %.2f m below to %.2f, never more than %.3f m in a tenth of a second; ridge %.2f cap %.2f\n", from, left, step, s.ridge(),
           s.cap());
    check(!drop.empty() && step < .03f && s.ridge() > .9f, "snow comes by degrees");
    f.snow = 0; f.warm = 12;
    for (int k = 0; k < 2400; ++k) { f.hour += .05f; if (f.hour >= 24) { f.hour -= 24; ++f.day; } s.update(f, .2f); }           // five days of thaw
    check(s.ridge() < .3f, "and goes when it is warm");

    // ---- by hand ----
    int fir = -1; for (size_t i = 0; i < s.places().size() && fir < 0; ++i) if (s.places()[i].item == SeasonItem::StoopFirs) fir = (int)i;
    f.day = 200; f.eye = s.places()[(size_t)fir].p(0, 1.7f, 8); s.settle(f);
    const bool before = s.isUp(fir); s.force(fir, true); for (int k = 0; k < 40; ++k) s.update(f, .1f);
    const bool put = s.isUp(fir); s.release(fir); for (int k = 0; k < 40; ++k) s.update(f, .1f);
    check(!before && put && !s.isUp(fir), "what is forced stands at once, and goes when released");
}

int main(int argc, char** argv) {
    calendar();
    const double t0 = nowMs();
    static Town t; t.build();
    const double t1 = nowMs();
    static NySeasons s; s.threaded = false;
    static KerbCars kerb; kerb.survey(t, s);
    s.init(t.city, t.net, t.d, t.tops);
    printf("plan: %d places in %d cells, %.0f ms (town %.0f ms)\n", s.stats().places, s.stats().cells, s.stats().planMs, t1 - t0);
    int n[kSeasonItems] = {}, kings[kSeasonItems] = {};
    for (const SeasonPlace& p : s.places()) { ++n[(int)p.item]; kings[(int)p.item] += p.pos.x > 1000; }
    if (argc > 1 && !strcmp(argv[1], "list"))
        for (int i = 0; i < kSeasonItems; ++i) printf("%-22s %6d  of them Kings %5d\n", seasonMake((SeasonItem)i).name, n[i], kings[i]);
    const SeasonSquares& q = s.squares();
    for (const SeasonSquare* a : { &q.rink[0], &q.rink[1], &q.firs, &q.mast, &q.lunar })
        printf("square %d %-26s %.0f %.0f yaw %.2f  %.1f x %.1f\n", a->good, a->name, a->at.x, a->at.z, a->yaw, a->hx, a->hz);
    printf("ball %.0f %.0f %.0f\n", q.ball.x, q.ball.y, q.ball.z);
    int none = 0; for (int i = 0; i < kSeasonItems; ++i) if (!n[i]) { ++none; printf("   nowhere: %s\n", seasonMake((SeasonItem)i).name); }
    check(none == 0, "every thing stands somewhere");
    if (argc < 2 || !strcmp(argv[1], "standing")) standing(t, s);
    if (argc < 2 || !strcmp(argv[1], "changes")) changes(t, s);
    printf("%s, %d bad\n", g_bad ? "FAILED" : "all passed", g_bad);
    return g_bad != 0;
}
