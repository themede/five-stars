// folk_town.cpp - the whole district with its folk in it: is everybody somewhere a
// person could be, at every hour, and what does it cost?
//   bash build_ny/part.sh folk_town $(bash build_ny/folk_list.sh)
//   build_ny/folk_town.exe list          every hall and what was found in it
//   build_ny/folk_town.exe look [name]   pictures: build_ny/folk_at_*.bmp
#include "folk_city.h"
#include "folk_draw.h"
#include "../src/game/Folk.h"
#include "../src/game/Townsfolk.h"
#include "../src/world/NyElevated.h"
#include "../src/world/NyPark.h"
#include "../src/world/NySubway.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <string>
using namespace pm;

static int g_failed = 0, g_checks = 0;
static void check(bool ok, const char* what, const std::string& got) {
    ++g_checks;
    if (!ok) ++g_failed;
    std::printf("  %s  %-58s %s\n", ok ? "ok  " : "FAIL", what, got.c_str());
}
static std::string fmt(const char* f, double a, double b = 0, double c = 0) { char t[160]; std::snprintf(t, sizeof(t), f, a, b, c); return t; }
static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static Vec3 heading(float w) { return Vec3(std::sin(w), 0, std::cos(w)); }

static FolkCity g_w;

// A post as thick as a chest, between two heights, against every solid.
// What is no higher than `own` does not count: the pew one sits in is a block to the ribs.
static bool stuck(const Vec3& p, float y0, float y1, float r, float own = 0.0f) {
    static std::vector<NewYork::Solid> near_;
    g_w.city.solidsNear(p, 1.5f, near_);
    for (const NewYork::Solid& s : near_) {
        if (s.center.y - s.half.y > p.y + y1 || s.center.y + s.half.y < p.y + y0) continue;
        if (s.center.y + s.half.y < p.y + own) continue;
        const float dx = std::max(std::fabs(p.x - s.center.x) - s.half.x, 0.0f), dz = std::max(std::fabs(p.z - s.center.z) - s.half.z, 0.0f);
        if (dx * dx + dz * dz < r * r) return true;
    }
    return false;
}
// How far the floor is from the feet, by the game's own rules.
static float gap(const Vec3& p) {
    float y = -99.0f, t;
    if (g_w.tops.below(p.x, p.z, p.y + 0.10f, t)) y = t;
    if (!g_w.tops.noGround(p.x, p.z, p.y)) y = std::max(y, p.y > -0.5f ? 0.0f : -99.0f);
    return std::fabs(p.y - y);
}
// What is wrong with somebody standing or sitting here, or null.
static const char* wrong(const Vec3& at, float yaw, bool sits, const FolkFit& fit) {
    if (gap(at) > 0.06f) return "in the air";
    if (!sits) return stuck(at, 0.30f, 1.65f, 0.10f) ? "in a solid" : nullptr;
    // Over the seat there is room for a back and a head, and before it for the knees.
    if (stuck(at + heading(yaw) * 0.08f, fit.seat + 0.12f, 1.25f, 0.07f, 1.30f)) return "sits in a solid";
    if (stuck(at + heading(yaw) * 0.42f, std::max(fit.table, fit.seat) + 0.12f, 1.2f, 0.05f, 1.30f)) return "faces a wall";
    return nullptr;
}

static void list() {
    static const char* kJob[] = { "sit", "work", "browse", "look", "stand", "wait", "talk", "busk", "listen", "sport", "pray" };
    for (const FolkRoom& r : g_w.plan.rooms) {
        std::map<int, int> n;
        for (int i = 0; i < r.spots; ++i) ++n[(int)g_w.plan.spots[(size_t)(r.spot0 + i)].job];
        std::printf("%-32s k%2d (%.0f %.1f %.0f) %5.0f m2 paths %d:", r.name.c_str(), (int)r.kind, 0.5f * (r.lo.x + r.hi.x), r.floor, 0.5f * (r.lo.z + r.hi.z), r.area, r.paths);
        for (auto& k : n) std::printf(" %s %d", kJob[k.first], k.second);
        std::printf("\n");
    }
}

static const FolkRoom* room(const char* name) {
    for (const FolkRoom& r : g_w.plan.rooms) if (r.name.find(name) != std::string::npos) return &r;
    return nullptr;
}

struct Look { const char* tag; const char* hall; Vec3 from, to; float hour; float rain = 0; };   // offsets from the hall's middle and floor

static void picture(const Look& l, const FolkMesh* mesh, const FolkProps& props) {
    const FolkRoom* r = room(l.hall);
    if (!r) { std::printf("no hall %s\n", l.hall); return; }
    const Vec3 mid(0.5f * (r->lo.x + r->hi.x), r->floor, 0.5f * (r->lo.z + r->hi.z));
    static Folk f;
    f.survey(g_w.city, g_w.detail, g_w.tops);
    HumanRig rig;
    rig.build();
    static Townsfolk town;                       // dressed, as in the game: children and short people too
    if (!town.built()) town.build(rig);
    f.town = &town;
    f.init(rig);
    FolkFeed e;
    e.eye = mid + l.from; e.fwd = normalize(l.to - l.from); e.hour = l.hour; e.rain = l.rain; e.player = e.eye + Vec3(0, -1.6f, 0); e.afoot = false;
    // In a train: the camera at the end of a car.
    const bool under = !std::strcmp(l.tag, "subway"), over = !std::strcmp(l.tag, "train");
    const Mat4 car = under ? matFromQuatPos(Quat::rotY(nysub::car(1004, 1, 3).yaw), nysub::car(1004, 1, 3).pos) : matFromQuatPos(Quat::rotY(nyel::car(1004, 1, 1).yaw), nyel::car(1004, 1, 1).pos);
    Vec3 target = mid + l.to;
    if (under || over) { e.eye = transformPoint(car, Vec3(0.15f, 2.85f, -6.9f)); target = transformPoint(car, Vec3(0, 1.8f, 0)); e.fwd = normalize(target - e.eye); }
    for (int k = 0; k < 240; ++k) { e.seconds = 1000.0 + (k + 1) / 60.0; f.update(e, 1.0f / 60.0f); }
    std::vector<NyPart> parts;
    for (const NyPart& p : g_w.detail.parts) {
        Vec3 lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
        p.bounds(lo, hi);
        if (p.empty() || lo.x > e.eye.x + 90 || hi.x < e.eye.x - 90 || lo.z > e.eye.z + 90 || hi.z < e.eye.z - 90) continue;
        parts.push_back(p);
    }
    parts.emplace_back();
    if (under || over) {
        auto train = under ? makeNySubway() : makeNyElevated();
        train->update(e.seconds, l.hour, e.eye);
        for (const NyModel& m : train->models) for (const Mat4& at : m.at) if (length(transformPoint(at, Vec3()) - e.eye) < 20) FolkMesh::append(parts.back(), m.part, at);
    }
    static const Vec3 kShirt[6] = { Vec3(.45f, .12f, .10f), Vec3(.12f, .22f, .42f), Vec3(.50f, .42f, .18f), Vec3(.16f, .34f, .20f), Vec3(.55f, .55f, .52f), Vec3(.30f, .16f, .34f) };
    for (const auto& p : f.people()) {
        if (p->rides && !under && !over) continue;                       // the trains are not in the picture
        mesh[p->look & 1].draw(parts.back(), p->pose, p->place, kShirt[p->look % 6]);
        mesh[0].things(parts.back(), p->pose, p->place, props);
    }
    // The street has a ground the parts do not.
    if (r->floor > -0.5f && r->floor < 0.5f) nymesh::box(parts.back().of(NySkin::Pavement), Vec3(mid.x, -0.06f, mid.z), Vec3(120, 0.05f, 120), Vec3(.35f, .36f, .33f));
    const std::string file = std::string("build_ny/folk_at_") + l.tag + ".bmp";
    nyPicture(parts, e.eye, target, 62.0f, file.c_str());
    std::printf("%s: %d people\n", file.c_str(), f.count());
}

int main(int argc, char** argv) {
    const double begin = now();
    g_w.build();
    std::printf("the district and its survey: %.1f s, of it the folk %.2f s; %zu halls, %zu places, %zu ways, %zu buskers\n", now() - begin, g_w.seconds, g_w.plan.rooms.size(), g_w.plan.spots.size(), g_w.plan.paths.size(), g_w.plan.buskers.size());
    if (argc > 1 && !std::strcmp(argv[1], "list")) { list(); return 0; }
    if (argc > 1 && !std::strcmp(argv[1], "look")) {
        static FolkMesh mesh[2];
        if (!mesh[0].load("assets/character/ped_man/resident.mesh") || !mesh[1].load("assets/character/ped_woman/resident.mesh")) { std::printf("no mesh\n"); return 1; }
        static FolkProps props;
        const Look looks[] = {
            { "platform", "UPTOWN", Vec3(-1, 1.7f, -30), Vec3(1, 1.0f, 0), 8.4f },
            { "terminal", "Harlan Terminal", Vec3(-38, 3.0f, 22), Vec3(-10, 0.5f, 14), 17.7f },
            { "diner", "Silver Spoon", Vec3(-4.5f, 2.3f, -4.2f), Vec3(2, 0.8f, 2), 12.8f },
            { "library", "Catalogue room", Vec3(-16, 3.2f, -12), Vec3(6, 0.5f, 4), 15 },
            { "church", "St Aldric's, nave", Vec3(-20, 3.0f, 0), Vec3(20, 0.5f, 0), 18 },
            { "market", "great nave", Vec3(-20, 3.4f, 0), Vec3(10, 0.5f, 2), 12 },
            { "bar", "Kilbride", Vec3(-5, 2.3f, -4), Vec3(3, 0.8f, 3), 22 },
            { "chess", "Hamilton Green", nypark::kChess - Vec3(-195, 0, 560) + Vec3(-9, 3.2f, -8), nypark::kChess - Vec3(-195, 0, 560), 15 },
            { "news", "Evening Lantern", Vec3(-20, 2.6f, -8), Vec3(5, 0.5f, 4), 15 },
            { "el", "Third Avenue platforms", Vec3(-6.5f, 1.9f, -38), Vec3(-6, 0.9f, 0), 17.7f },
            { "barber", "Aldo's", Vec3(-3.6f, 2.2f, -3.6f), Vec3(-1, 0.8f, 2), 17.8f },
            { "nave", "St Aldric's, nave", Vec3(34, 4.0f, 0), Vec3(-6, 0, -3), 18 },
            { "hall", "HAMILTON GREEN hall", Vec3(-7, 2.4f, -13), Vec3(2, 0.8f, 2), 8.5f },
            { "stage", "Hamilton Green", nypark::kBandstand - Vec3(-195, 0, 560) + Vec3(4, 2.8f, -9), nypark::kBandstand - Vec3(-195, -0.8f, 560), 15 },
            { "subway", "UPTOWN", Vec3(), Vec3(), 8.4f }, { "train", "Third Avenue platforms", Vec3(), Vec3(), 8.4f },
            { "gym", "Southpaw", Vec3(-7, 2.6f, -5), Vec3(2, 0.8f, 1), 18.5f } };
        for (const Look& l : looks) if (argc < 3 || !std::strcmp(argv[2], l.tag)) picture(l, mesh, props);
        return 0;
    }
    const FolkPlan& plan = g_w.plan;

    std::printf("places\n");
    {
        std::map<std::string, int> bad;
        std::map<std::string, std::string> which;
        int seats = 0, wall = 0;
        for (const FolkSpot& s : plan.spots) {
            const bool sits = folkSits(s.act[0]) && s.job != FolkJob::Busk;
            seats += sits;
            if (const char* w = wrong(s.at, s.yaw, sits, s.fit)) {
                ++bad[w];
                char t[120]; std::snprintf(t, sizeof(t), " %s/%s(%.1f %.1f %.1f)", plan.rooms[(size_t)s.hall].name.c_str(), folkActName(s.act[0]), s.at.x, s.at.y, s.at.z);
                if (which[w].size() < 700) which[w] += t;
            }
            if (s.job == FolkJob::Stand && s.act[0] == FolkAct::Lean && !stuck(s.at - heading(s.yaw) * 0.36f, 1.0f, 1.4f, 0.05f)) ++wall;
        }
        int all = 0;
        for (auto& b : bad) { all += b.second; std::printf("      %s %d:%s\n", b.first.c_str(), b.second, which[b.first].c_str()); }
        check(all == 0, "every place has a floor, and nothing solid in it", fmt("%.0f of %.0f", all, (double)plan.spots.size()));
        check(wall == 0, "who leans has a wall behind", fmt("%.0f without", wall));
        check(seats > 700, "seats found", fmt("%.0f", seats));
        int none = 0, still = 0;
        for (const FolkSpot& s : plan.spots) { none += !s.acts; still += s.mate >= 0 && (s.mate >= (int)plan.spots.size() || (s.act[0] != FolkAct::Barber && plan.spots[(size_t)s.mate].mate < 0)); }
        check(!none && !still, "everybody knows what to do and with whom", fmt("%.0f %.0f", none, still));
        // The streets' benches have a front: whoever sits there looks out of it.
        int back = 0, on = 0;
        for (const NyBlock& b : g_w.city.blocks()) for (const CityFixture& x : b.fixtures) if (x.kind == FixtureKind::Bench)
            for (const FolkSpot& s : plan.spots) if (s.job == FolkJob::Sit && lengthXZ(s.at - x.base) < 0.8f) { ++on; back += dot(heading(s.yaw), x.out) < 0.9f; }
        check(on > 20 && !back, "on a bench one faces out of it", fmt("%.0f sitters, %.0f backwards", on, back));
    }
    std::printf("ways\n");
    {
        int hit = 0, air = 0, step = 0, nodes = 0;
        double metres = 0;
        std::string where;
        for (const FolkPath& p : plan.paths) {
            metres += p.way.long_;
            for (size_t i = 0; i < p.way.at.size(); ++i) {
                const FolkNode& n = p.way.at[i];
                ++nodes;
                const bool h = stuck(n.p, 0.42f, 1.7f, 0.12f), a = gap(n.p) > 0.22f;
                if ((h || a) && where.size() < 500) { char t[100]; std::snprintf(t, sizeof(t), " %s %s(%.1f %.1f %.1f)", h ? "hit" : "air", plan.rooms[(size_t)p.hall].name.c_str(), n.p.x, n.p.y, n.p.z); where += t; }
                hit += h; air += a;
                if (i && std::fabs(n.p.y - p.way.at[i - 1].p.y) > 0.45f) ++step;
                // and the edges of the room beside it
                const Vec3 d = normalizeSafe(p.way.at[std::min(i + 1, p.way.at.size() - 1)].p - p.way.at[i ? i - 1 : 0].p, Vec3(0, 0, 1)), r(d.z, 0, -d.x);
                if (stuck(n.p + r * n.right, 0.42f, 1.7f, 0.08f) || stuck(n.p - r * n.left, 0.42f, 1.7f, 0.08f)) ++hit;
            }
        }
        if (hit + air) std::printf("     %s\n", where.c_str());
        check(hit == 0 && air == 0 && step == 0, "every way is free, with floor under it", fmt("%.0f hits, %.0f gaps, %.0f steps too high", hit, air, step));
        check(metres > 3000, "ways", fmt("%.0f m, %.0f nodes", metres, nodes));
    }

    // Who sits at a bar looks at it.
    {
        int at = 0, away = 0;
        for (const FolkSpot& s : plan.spots) if (s.job == FolkJob::Sit && s.fit.seat > 0.58f) { ++at; away += !(s.fit.table > 0); }
        check(at > 50 && !away, "on a bar stool one faces the bar", fmt("%.0f stools, %.0f with nothing before them", at, away));
    }
    // Eyes in different halls, all round the clock, everybody walking about.
    HumanRig rig;
    rig.build();
    static Folk folk;
    folk.survey(g_w.city, g_w.detail, g_w.tops);
    static Townsfolk town;
    town.build(rig);
    folk.town = &town;
    folk.init(rig);
    folk.cap = 90;                                       // the most anybody should ask for
    auto propsMover = folk.makeProps();
    std::printf("a day\n");
    {
        const char* halls[] = { "UPTOWN", "CATHEDRAL hall", "Harlan Terminal", "Catalogue room", "great hall", "St Aldric's, nave", "great nave", "Silver Spoon", "Kilbride", "Southpaw", "Evening Lantern", "Third Avenue platforms", "Hamilton Green", "Terminal front", "Cumulus" };
        const float hours[] = { 4.0f, 8.4f, 12.8f, 17.7f, 21.5f };
        std::map<std::string, int> bad;
        int most = 0, pop = 0, seen = 0, slid = 0, steps = 0, night = 0, nightPlaces = 0, hurt = 0, tight = 0;
        float worst = 0, apart = 1e9f;
        double cost = 0, peak = 0, costAt = 0;
        std::vector<float> all_;
        int frames = 0, framesAt = 0, crowdAt = 0;
        double seconds = 5000;
        std::string where;
        for (const char* h : halls) {
            const FolkRoom* r = room(h);
            if (!r) { check(false, "a hall of that name", h); continue; }
            std::printf("      %-24s", h);
            const Vec3 mid(0.5f * (r->lo.x + r->hi.x), r->floor + 1.65f, 0.5f * (r->lo.z + r->hi.z));
            for (float hour : hours) {
                folk.refill();
                seconds += 500;
                std::map<uint32_t, std::pair<Vec3, uint32_t>> was;
                std::map<uint32_t, std::array<std::pair<bool, Vec3>, 2>> foot;
                double sum = 0;
                const int n = 150;
                for (int k = 0; k < n; ++k) {
                    seconds += 1.0 / 30.0;
                    FolkFeed f;
                    const float turnTo = 0.6f * std::sin((float)k * 0.02f);
                    f.eye = mid + Vec3(0, 0, 0.015f * (float)k); f.fwd = heading(turnTo); f.hour = hour; f.seconds = seconds; f.player = f.eye - Vec3(0, 1.65f, 0);
                    const double t = now();
                    folk.update(f, 1.0f / 30.0f);
                    const double ms = (now() - t) * 1000;
                    if (k > 0) { sum += ms; cost += ms; ++frames; if (folk.count() >= 70) { costAt += ms; ++framesAt; crowdAt += folk.count(); peak = std::max(peak, ms); } }
                    most = std::max(most, folk.count());
                    if (folk.count() >= 70 && k > 0) all_.push_back((float)ms);
                    std::map<uint32_t, std::pair<Vec3, uint32_t>> is;
                    for (const auto& p : folk.people()) {
                        is[p->key] = { p->pos, p->life };
                        const auto o = was.find(p->key);
                        if (k > 0 && (o == was.end() || o->second.second != p->life)) {                  // new, in full view?
                            const Vec3 d = p->pos + Vec3(0, 0.9f, 0) - f.eye;
                            if (length(d) < 45 && dot(normalize(d), f.fwd) > 0.52f) { ++pop; std::printf(" [new %s key %x walks %d %.1f m]", o == was.end() ? "one" : "life", p->key, p->walks, length(d)); }
                        }
                        if (p->walks) {
                            for (int side = 0; side < 2; ++side) {
                                Vec3 c;
                                const bool on = p->feet.contact(side, c);
                                auto& last = foot[p->key][(size_t)side];
                                if (on && last.first && o != was.end() && o->second.second == p->life) { float s = lengthXZ(c - last.second); if (s > 0.10f && s < 0.22f) s = 0; /* from the heel to the ball: a roll */ worst = std::max(worst, s); slid += s > 0.01f; ++steps; }
                                last = { on, c };
                            }
                            if (o != was.end() && o->second.second == p->life && lengthXZ(p->pos - o->second.first) > 2.2f / 30.0f) ++hurt;
                        }
                        if (k % 15 == 14) {
                            ++seen;
                            if (p->rides) { continue; }
                            const bool sits = folkSits(p->act) && p->job != FolkJob::Busk && !p->walks;
                            const char* w = p->walks ? (stuck(p->pos, 0.42f, 1.65f, 0.08f) ? "walks in a solid" : gap(p->pos) > 0.24f ? "walks on air" : nullptr) : wrong(p->pos, p->yaw, sits, p->fit);
                            if (w) { ++bad[w]; if (where.size() < 900 && where.find(w + ("@" + plan.rooms[(size_t)p->hall].name)) == std::string::npos) { char b[120]; std::snprintf(b, sizeof(b), " %s@%s %.2f(%.1f %.1f %.1f)", w, plan.rooms[(size_t)p->hall].name.c_str(), gap(p->pos), p->pos.x, p->pos.y, p->pos.z); where += b; } }
                            for (const auto& q : folk.people()) if (q->key < p->key && !q->rides && (p->walks || q->walks) && std::fabs(q->pos.y - p->pos.y) < 1) { const float a = lengthXZ(q->pos - p->pos); apart = std::min(apart, a); tight += a < 0.33f; }
                        }
                    }
                    was = is;
                }
                std::printf(" %4.1fh %2d (%.2f ms)", hour, folk.count(), sum / (n - 1));
                if (hour == 4.0f) for (const auto& p : folk.people()) { ++nightPlaces; night += p->job != FolkJob::Work && !p->rides; }
            }
            std::printf("\n");
        }
        for (auto& b : bad) std::printf("      %s: %d\n", b.first.c_str(), b.second);
        if (!bad.empty()) std::printf("     %s\n", where.c_str());
        check(bad.empty(), "nobody in a wall or in the air at any hour", fmt("%.0f looked at", seen));
        check(most <= folk.cap && folk.cap <= 90, "never more than the cap", fmt("%.0f of %.0f", most, folk.cap));
        check(pop == 0, "nobody comes out of nowhere before one's eyes", fmt("%.0f times", pop));
        check(slid == 0, "feet stay where they are put", fmt("%.1f mm at worst, %.0f frames", worst * 1000, steps));
        check(hurt == 0, "nobody jumps", fmt("%.0f times", hurt));
        check(tight * 200 < seen, "walkers keep off the others", fmt("%.0f of %.0f closer than 33 cm, least %.2f m", tight, seen, apart));
        check(night <= 25, "at four in the morning there is hardly anybody", fmt("%.0f in fifteen halls, and %.0f at work", night, nightPlaces - night));
        std::sort(all_.begin(), all_.end());
        const double p99 = all_.empty() ? 9 : all_[all_.size() * 99 / 100];
        check(framesAt > 300 && costAt / std::max(framesAt, 1) < 0.5 && p99 < 0.5, "cost of a frame", fmt("%.3f ms with %.0f people, %.2f ms in the slowest hundredth", costAt / std::max(framesAt, 1), (double)crowdAt / std::max(framesAt, 1), p99));
        (void)cost; (void)frames;
    }
    std::printf("round the player\n");
    {
        // He stands on the way itself, and later in its narrowest reach.
        float least = 1e9f;
        int passed = 0, met = 0;
        double s = 90000;
        for (size_t i = 0; i < plan.paths.size(); i += 9) {
            const FolkPath& p = plan.paths[i];
            if (p.way.long_ < 12) continue;
            const Vec3 at = p.way.spot(p.way.long_ * 0.5f).p;
            folk.refill();
            for (int k = 0; k < 420; ++k) {
                s += 1.0 / 30.0;
                FolkFeed f;
                f.eye = at + Vec3(0, 1.65f, 0); f.player = at; f.hour = 17.7f; f.seconds = s; f.fwd = heading((float)i);
                folk.update(f, 1.0f / 30.0f);
                if (k < 90) continue;                                       // whoever was started on top of him has left
                for (const auto& q : folk.people()) if (q->walks && std::fabs(q->pos.y - at.y) < 1) { const float d = lengthXZ(q->pos - at); least = std::min(least, d); met += d < 1.5f; passed += d < 0.38f; }
            }
        }
        check(met > 50 && passed == 0, "they go round him", fmt("%.0f came by, nearest %.2f m, %.0f too near", met, least, passed));
    }
    std::printf("music, trains, the same again\n");
    {
        int right = 0, all = 0, silent = 0;
        for (const FolkBusker& b : plan.buskers) {
            for (int k = 0; k < 12; ++k) {
                FolkFeed f;
                f.eye = b.at + Vec3(0, 1.6f, -6); f.hour = 14; f.seconds = 2000 + 37.0 * k; f.afoot = false;
                folk.refill();
                folk.update(f, 1.0f / 60.0f);
                bool there = false;
                for (const auto& p : folk.people()) there |= p->job == FolkJob::Busk && lengthXZ(p->pos - b.at) < 2.0f && p->act == b.act;
                const bool plays = b.playing(f.seconds, f.hour, 0, b.at.y < -1.5f);
                if (there != plays) std::printf("      %.1f %.1f %.1f there %d plays %d\n", b.at.x, b.at.y, b.at.z, there, plays);
                ++all; right += there == plays; silent += !plays;
            }
        }
        check(right == all && silent > 0 && silent < all, "a player where CitySound plays, while it does", fmt("%.0f of %.0f, silent in %.0f", right, all, silent));

        int riders = 0, out = 0, late = 0;
        for (int el = 0; el < 2; ++el) for (int k = 0; k < 40; ++k) for (float hour : { 8.4f, 4.0f }) {
            FolkFeed f;
            f.seconds = 3000 + 11.0 * k; f.hour = hour; f.afoot = false;
            const nyel::Car e = nyel::car(f.seconds, k % nyel::kTrains, 1);
            const nysub::Car c = nysub::car(f.seconds, k % nysub::kTrains, 1);
            f.eye = el ? e.pos + Vec3(0, 2.7f, 0) : c.pos + Vec3(0, 2.7f, 0);
            folk.refill();
            folk.update(f, 1.0f / 60.0f);
            for (const auto& p : folk.people()) if (p->rides) {
                (hour == 4.0f ? late : riders)++;
                const Vec3 m = p->el ? nyel::car(f.seconds, p->train, p->car).pos : nysub::car(f.seconds, p->train, p->car).pos;
                const float grade = p->el ? 0.0f : std::fabs(nysub::car(f.seconds, p->train, p->car).pitch);
                const Vec3 d = p->pos - m;
                out += std::max(std::fabs(d.x), std::fabs(d.z)) > 7.5f || lengthXZ(d) > 7.6f || std::fabs(d.y - 1.1f) > 0.05f + 8.0f * grade;
            }
        }
        check(riders > 400 && out == 0 && late * 6 < riders, "passengers, in the cars, by the hour", fmt("%.0f at rush, %.0f at four, %.0f outside", riders, late, out));

        static Folk twin;
        twin.survey(g_w.city, g_w.detail, g_w.tops);
        twin.town = &town;
        twin.init(rig);
        static Folk again;
        again.survey(g_w.city, g_w.detail, g_w.tops);
        again.town = &town;
        again.init(rig);
        int differ = 0, n = 0;
        for (int k = 0; k < 600; ++k) {
            FolkFeed f;
            const FolkRoom* r = room("Harlan Terminal");
            f.eye = Vec3(0.5f * (r->lo.x + r->hi.x) + 0.03f * (float)k, r->floor + 1.6f, 0.5f * (r->lo.z + r->hi.z)); f.player = f.eye - Vec3(0, 1.6f, 0); f.hour = 12; f.seconds = 100 + k / 60.0; f.fwd = heading(0.01f * (float)k);
            twin.update(f, 1.0f / 60.0f);
            again.update(f, 1.0f / 60.0f);
            if (twin.count() != again.count()) { ++differ; continue; }
            for (int i = 0; i < twin.count(); ++i, ++n) differ += std::memcmp(&twin.people()[(size_t)i]->place, &again.people()[(size_t)i]->place, sizeof(Mat4)) != 0 || std::memcmp(twin.people()[(size_t)i]->bones.data(), again.people()[(size_t)i]->bones.data(), 26 * sizeof(Mat4)) != 0;
        }
        check(differ == 0 && n > 1000, "the same evening twice", fmt("%.0f differ of %.0f", differ, n));
    }
    std::printf("%d checks, %d failed, %.1f s\n", g_checks, g_failed, now() - begin);
    return g_failed != 0;
}
