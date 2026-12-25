// minds_town.cpp - minutes of street life at many places and hours: does anybody walk
// through a wall or into the road, stand in somebody, appear from nowhere, freeze?
// Do they get where they were going?
//   minds_town.exe [seconds] [place, -1 for all] [tell]      and build_ny/minds/town_N.bmp, where they went
#include "minds_run.h"
#include "minds_paint.h"
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <unordered_map>
using namespace pm;

static int g_failed = 0, g_checks = 0;
static void check(bool ok, const char* what, const std::string& got) {
    ++g_checks;
    if (!ok) ++g_failed;
    std::printf("  %s  %-58s %s\n", ok ? "ok  " : "FAIL", what, got.c_str());
}
static std::string fmt(const char* f, double a, double b = 0, double c = 0, double d = 0) { char t[200]; std::snprintf(t, sizeof(t), f, a, b, c, d); return t; }

struct Seen { Vec3 pos; bool in = false; };
struct Tally {
    double man = 0, solid = 0, road = 0, close_ = 0, frozen = 0, hit = 0, secs = 0, think = 0, move = 0, people = 0, worst = 0;
    int jumps = 0, pops = 0, gone = 0, frames = 0, longest = 0, least = 9999, most = 0;
    double longClose = 0;
};
static bool g_tell = false;

static void watch(MindsRun& r, float secs, float dt, Tally& t, MindsMap* map) {
    std::unordered_map<uint32_t, Seen> was;
    std::unordered_map<uint64_t, float> near_;
    std::unordered_map<uint32_t, const char*> did;
    const int n = (int)(secs / dt);
    for (int k = 0; k < n; ++k) {
        r.step(dt);
        const Minds& m = r.minds;
        ++t.frames;
        t.secs += dt;
        t.think += m.cost.think; t.move += m.cost.move; t.people += m.cost.people;
        t.worst = std::max(t.worst, m.cost.think + m.cost.move + m.cost.people);
        const int here = (int)m.bodies().size();
        if (k > 30) { t.least = std::min(t.least, here); t.most = std::max(t.most, here); }
        std::unordered_map<uint32_t, Seen> now;
        std::unordered_map<uint32_t, const char*> does;
        for (const auto& q : m.people()) {
            const MindPerson& p = *q;
            if (p.hidden || !p.seen) continue;
            now[p.key] = { p.pos, true };
            does[p.key] = p.doing;
            t.man += dt;
            if (!p.loose && !r.minds.net().free(p.pos, 0.12f)) { t.solid += dt; if (g_tell && k % 60 == 0) std::printf("      in a wall %.1f %.1f %s rest %d to %.1f %.1f v %.2f\n", p.pos.x, p.pos.z, p.doing, p.posed, p.target.x, p.target.z, lengthXZ(p.vel)); }
            const bool paved = r.minds.net().paved(p.pos, -0.05f);
            if (!paved && p.cross < 0 && !p.loose) { t.road += dt; if (g_tell && k % 60 == 0 && t.road < 3) std::printf("      in the road %.1f %.1f %s\n", p.pos.x, p.pos.z, p.doing); }
            if (!paved && !p.loose)
                for (const MindCar& c : r.cars) {
                    const Vec3 d = p.pos - c.pos, s(c.fwd.z, 0, -c.fwd.x);
                    if (lengthXZ(c.vel) > 1.5f && std::fabs(dot(d, c.fwd)) < c.halfLength && std::fabs(dot(d, s)) < c.halfWidth) { t.hit += dt; if (g_tell) std::printf("      run over %.1f %.1f %s %.1f m/s cross %d leg %d still %.1f v %.2f %.2f\n", p.pos.x, p.pos.z, p.doing, lengthXZ(c.vel), p.cross, p.leg < (int)p.way.size() ? p.way[p.leg].strip : -1, p.still, p.vel.x, p.vel.z); }
                }
            if (p.stuck > 5.0f) { t.frozen += dt; if (g_tell && p.stuck < 5.0f + 1.01f * dt) std::printf("      stuck %.1f %.1f %s %s boss %d to %.1f %.1f, leg %d/%d cross %d block %d want %.2f = %.1f %.1f vel %.1f %.1f strip %d s %.1f\n", p.pos.x, p.pos.z, p.doing, p.task() ? mindDoName(p.task()->what) : "-", p.boss != 0, p.straight ? p.target.x : p.goal.good() ? r.minds.net().strip(p.goal.strip).at(p.goal.s).x : 0, p.straight ? p.target.z : p.goal.good() ? r.minds.net().strip(p.goal.strip).at(p.goal.s).z : 0, p.leg, (int)p.way.size(), p.cross, p.block, lengthXZ(p.want), p.want.x, p.want.z, p.vel.x, p.vel.z, p.leg < (int)p.way.size() ? p.way[(size_t)p.leg].strip : -1, p.s); }
            const auto w = was.find(p.key);
            if (w != was.end()) { if (lengthXZ(p.pos - w->second.pos) > 3.2f * std::max(dt, 0.05f) + (p.away > 55.0f ? 0.20f : 0.10f)) { ++t.jumps; if (g_tell) std::printf("      jump %.2f m %s at %.0f %.0f away %.0f\n", lengthXZ(p.pos - w->second.pos), p.doing, p.pos.x, p.pos.z, p.away); } if (map) map->line(w->second.pos, p.pos, 0x30ffff, 0.35f); }
            else if (k > 0 && p.away < 84.0f) {
                // Out of thin air? Not if it is a door, a stair, a bus; not if nobody looks.
                const Vec3 d = p.pos + Vec3(0, 0.9f, 0) - r.f.eye;
                if (dot(d, r.f.fwd) > length(d) * r.f.cosView && !p.loose) { ++t.pops; if (g_tell) std::printf("      pops up %.1f %.1f %s\n", p.pos.x, p.pos.z, p.doing); }
            }
        }
        for (const auto& w : was) if (!now.count(w.first)) {
            const Vec3 d = w.second.pos + Vec3(0, 0.9f, 0) - r.f.eye;
            const char* what = did[w.first];
            const bool fine = !std::strcmp(what, "inside") || !std::strcmp(what, "to a door") || !std::strcmp(what, "stairs") || !std::strcmp(what, "boards");
            if (!fine && lengthXZ(d) < 84.0f && dot(d, r.f.fwd) > length(d) * r.f.cosView) { ++t.gone; if (g_tell) std::printf("      vanishes %.1f %.1f %s\n", w.second.pos.x, w.second.pos.z, what); }
        }
        // Who stands in whom.
        std::vector<const MindPerson*> all;
        for (const auto& q : m.people()) if (!q->hidden && q->seen && !q->loose) all.push_back(q.get());
        std::sort(all.begin(), all.end(), [](const MindPerson* a, const MindPerson* b) { return a->pos.x < b->pos.x; });
        std::unordered_map<uint64_t, float> still;
        for (size_t i = 0; i < all.size(); ++i)
            for (size_t j = i + 1; j < all.size() && all[j]->pos.x - all[i]->pos.x < 0.30f; ++j)
                if (lengthXZ(all[i]->pos - all[j]->pos) < 0.30f && all[i]->hand != all[j]->key) {
                    t.close_ += dt;
                    const uint64_t id = (uint64_t)std::min(all[i]->key, all[j]->key) << 32 | std::max(all[i]->key, all[j]->key);
                    const float l = (near_.count(id) ? near_[id] : 0.0f) + dt;
                    still[id] = l;
                    if (l > t.longClose) t.longClose = l;
                    if (g_tell && l > 1.5f && l < 1.5f + 1.01f * dt) std::printf("      close %.1f %.1f  %s / %s\n", all[i]->pos.x, all[i]->pos.z, all[i]->doing, all[j]->doing);
                }
        near_.swap(still);
        was.swap(now); did.swap(does);
    }
}

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const float secs = argc > 1 ? (float)std::atof(argv[1]) : 60.0f;
    const int only = argc > 2 ? std::atoi(argv[2]) : -1;
    g_tell = argc > 3;
    static MindsRun r;
    r.withSouls = !std::getenv("NOSOULS");
    if (r.withSouls) r.clockSpeed = 0.025f;
    r.build();
    std::printf("%d places, %d regulars\n", (int)r.minds.places().all().size(), (int)r.minds.regulars().all().size());
    struct Spot { const char* name; Vec3 eye; float hour, rain; } spots[] = {
        { "Fifth and 18th, morning", Vec3(-60, 1.7f, -247), 8.4f, 0 }, { "Harlan Terminal, lunch", Vec3(60, 1.7f, 90), 12.8f, 0 }, { "the park gate, afternoon", Vec3(-70, 1.7f, 560), 15.3f, 0 },
        { "Orchard Row, evening", Vec3(430, 1.7f, -330), 19.8f, 0 }, { "Orchard Row, half past three", Vec3(430, 1.7f, -330), 3.5f, 0 }, { "the brownstones, morning", Vec3(300, 1.7f, 300), 7.8f, 0 },
        { "Kings, the shops, noon", Vec3(2372, 1.7f, -100), 12.2f, 0 }, { "Kings, the brownstones, five", Vec3(2540, 1.7f, 200), 17.2f, 0 }, { "downtown in the rain, five", Vec3(-60, 1.7f, -40), 17.5f, 0.7f },
        { "the river walk, Sunday", Vec3(745, 1.7f, 60), 15.0f, 0 } };
    Tally all;
    int i = 0;
    for (const Spot& s : spots) {
        if (only >= 0 && i++ != only) continue;
        r.f.day = s.name[0] == 't' && std::strstr(s.name, "Sunday") ? 6 : 1;
        r.go(s.eye, s.hour, s.rain);
        Tally t;
        const Minds::Counts c0 = r.minds.counts;
        MindsMap map(s.eye, 230.0f);
        map.ground(r.minds.net());
        watch(r, secs, 1.0f / 60.0f, t, &map);
        for (const auto& p : r.minds.people()) if (!p->hidden) map.disc(p->pos, 2.0f, p->boss ? 0xffa040 : 0x4060ff);
        static int file = 0;
        char name[80];
        std::snprintf(name, sizeof(name), "build_ny/minds/town_%d.bmp", only >= 0 ? only : file++);
        map.save(name);
        const Minds::Counts& c = r.minds.counts;
        std::printf("%s: %d..%d people (%d wanted, %.0f m), %.3f ms a frame (people %.3f, steering %.3f, the rest %.3f), worst %.1f\n", s.name, t.least, t.most, r.minds.wanted(), r.minds.ground(), 1e3 * (t.think + t.move + t.people) / t.frames, 1e3 * t.people / t.frames, 1e3 * t.think / t.frames, 1e3 * t.move / t.frames, 1e3 * t.worst);
        std::printf("    doors in %lld out %lld, stairs in %lld out %lld, buses on %lld off %lld, bought %lld, sat %lld, greeted %lld, asked %lld, held %lld, helped %lld, cabs %lld, crossed %lld (%lld against the light), windows %lld, photos %lld, smokes %lld, shelters %lld, regulars %lld, lost %lld\n",
                    c.doorsIn - c0.doorsIn, c.doorsOut - c0.doorsOut, c.stairsIn - c0.stairsIn, c.stairsOut - c0.stairsOut, c.rides - c0.rides, c.alights - c0.alights, c.bought - c0.bought, c.sat - c0.sat, c.greets - c0.greets, c.asks - c0.asks, c.holds - c0.holds, c.helps - c0.helps, c.quarrels - c0.quarrels,
                    c.crossings - c0.crossings, c.jaywalks - c0.jaywalks, c.windows - c0.windows, c.photos - c0.photos, c.smokes - c0.smokes, c.shelters - c0.shelters, c.regulars - c0.regulars, c.lost - c0.lost);
        if (r.withSouls) {
            const SoulLegs::Counts& l = r.legs.counts;
            int mine = 0;
            for (const auto& b : r.minds.bodies()) mine += b.soul >= 0;
            std::printf("    residents %d of %d now; so far cast %lld: doors %lld, stairs %lld, on the way %lld, there %lld, company %lld; refused %lld, strangers %lld, went on %lld, stopped to talk %lld; souls %.3f ms\n", mine, (int)r.minds.bodies().size(), l.cast, l.doors, l.stairs, l.edge, l.there, l.company, l.refused, l.strangers, l.next, l.chats, 1e3 * r.souls.cost.last);
            int told = 0;
            for (const auto& b : r.minds.bodies()) if (b.soul >= 0 && b.away < 60.0f && told++ < 6) { const Soul& s = r.souls.at(b.soul); std::printf("        %s, %d, %s: %s\n", s.name().c_str(), (int)s.age, soulTradeName(s.trade), r.legs.says(b.soul).c_str()); }
        }
        std::printf("    of %.0f person-seconds: in walls %.1f, in the road %.1f, run over %.2f, too close %.1f (longest %.1f s), stuck %.1f; jumps %d, pops %d, vanished %d\n", t.man, t.solid, t.road, t.hit, t.close_, t.longClose, t.frozen, t.jumps, t.pops, t.gone);
        if (g_tell) { std::map<std::string, int> does; std::map<std::string, int> roles; for (const auto& p : r.minds.people()) if (!p->hidden && p->seen) { ++does[p->doing]; ++roles[mindRoleName(p->role)]; } for (auto& d : does) std::printf(" %s %d,", d.first.c_str(), d.second); std::printf("\n"); for (auto& d : roles) std::printf(" %s %d,", d.first.c_str(), d.second); std::printf("\n"); }
        all.man += t.man; all.solid += t.solid; all.road += t.road; all.hit += t.hit; all.close_ += t.close_; all.frozen += t.frozen; all.jumps += t.jumps; all.pops += t.pops; all.gone += t.gone; all.longClose = std::max(all.longClose, t.longClose);
        all.think += t.think; all.move += t.move; all.people += t.people; all.frames += t.frames;
    }
    check(all.solid < 0.001 * all.man, "nobody is in a wall", fmt("%.2f of a thousand person-seconds", 1000 * all.solid / all.man));
    check(all.road < 0.0005 * all.man, "nobody is in the road but on a crossing", fmt("%.2f of a thousand", 1000 * all.road / all.man));
    check(all.hit < 0.0002 * all.man, "nobody is run over", fmt("%.1f s of %.0f", all.hit, all.man));
    check(all.close_ < 0.01 * all.man, "they do not stand in each other", fmt("%.2f of a hundred, the longest %.1f s", 100 * all.close_ / all.man, all.longClose));
    check(all.frozen < 0.01 * all.man, "they are not stuck", fmt("%.2f of a hundred", 100 * all.frozen / all.man));
    check(all.jumps == 0, "nobody jumps", fmt("%.0f", all.jumps));
    check(all.pops == 0 && all.gone == 0, "nobody comes from nowhere or goes there", fmt("%.0f and %.0f", all.pops, all.gone));
    check((all.think + all.move + all.people) / all.frames < 0.0005, "it is cheap", fmt("%.3f ms a frame", 1e3 * (all.think + all.move + all.people) / all.frames));
    std::printf("minds_town: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
