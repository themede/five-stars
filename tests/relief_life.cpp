// relief_life.cpp - street life on Kiln Hill: everybody's feet are on their own ground, and the hill is as full as the flat city.
// tools/city/test.sh relief_life      (relief_life list: everybody who is not)
#include "../src/world/NySeasons.h"
#include "minds_run.h"
#include "../src/game/CityAnimals.h"
#include "../src/game/CityEvents.h"
#include "../src/game/CityPolice.h"
#include "../src/game/CityPoliceGround.h"
#include "../src/game/Incidents.h"
#include "../src/game/StreetScenes.h"
#include "../src/world/LandHeight.h"
#include "../src/world/NyRelief.h"
#include <cstdio>
#include <cstring>
#include <unordered_map>
using namespace pm;

static int g_checks = 0, g_failed = 0;
static bool g_list = false;
static void check(bool ok, const char* what, double v) { ++g_checks; g_failed += !ok; std::printf("%s  %s: %.3f\n", ok ? "ok  " : "FAIL", what, v); }

// Who stands how high over his own ground. Off the ground on purpose (a ladder, a cart, a bench) is up to `most` over it; nobody is under it.
struct Feet {
    const char* who; float most;
    long seen = 0, hill = 0, level = 0; float low = 0, high = 0; Vec3 lowAt, highAt; bool finite = true;
    void see(const Vec3& p, const char* what = "") {
        ++seen;
        if (!std::isfinite(p.x + p.y + p.z)) { finite = false; return; }
        const float ground = Land::floorAt(p.x, p.z), d = p.y - ground;
        if (Land::streetAt(p.x, p.z) < 0.3f && ground < 0.3f) return;
        if (d < -2.0f && p.y < -0.6f) return;                      // under the street
        ++hill; level += std::fabs(d) < 0.031f;
        if (d < low) { low = d; lowAt = p; }
        if (d > high) { high = d; highAt = p; }
        if (g_list && (d < -0.03f || d > most)) std::printf("    %s %s %+.2f at %.1f %.2f %.1f\n", who, what, d, p.x, p.y, p.z);
    }
    void say(bool wanted = true, float share = 0.5f) const {
        char b[160];
        std::printf("  %s: %ld seen, %ld on the hill, %.0f%% of them right on the ground, from %+.2f to %+.2f\n", who, seen, hill, 100.0 * (double)level / (double)std::max(hill, 1l), low, high);
        if (wanted) { std::snprintf(b, sizeof b, "%s are on the hill", who); check(hill > 0, b, (double)hill); }
        if (!hill) return;
        std::snprintf(b, sizeof b, "%s: nobody is in the ground", who); check(finite && low > -0.05f, b, low);
        if (low <= -0.05f) std::printf("      at %.2f %.2f %.2f\n", lowAt.x, lowAt.y, lowAt.z);
        std::snprintf(b, sizeof b, "%s: nobody hangs in the air", who); check(high < most, b, high);
        if (high >= most) std::printf("      at %.2f %.2f %.2f\n", highAt.x, highAt.y, highAt.z);
        std::snprintf(b, sizeof b, "%s: most are right on it", who); check((float)level >= share * (float)hill, b, (double)level / (double)hill);
    }
};

int main(int argc, char** argv) {
    g_list = argc > 1 && !std::strcmp(argv[1], "list");
    static MindsRun r;
    // as MindsRun::build, but on the hill
    NyRelief::on(true);
    NewYork::layRoads(r.roads);
    r.city.build(r.roads);
    buildNyParts(r.city, r.roads, r.detail);
    NyRelief::settle(r.city, r.detail);
    r.city.addSolids(r.detail.solids);
    r.city.addUnder(r.detail.cuts, r.detail.vaults);
    r.city.standTops(r.tops);
    r.walk.build(r.roads);
    r.map.setRoads(&r.roads);
    r.fleet.build(r.roads, r.map);
    r.minds.init(r.city, r.roads, r.walk, r.tops, r.detail, &r.fleet);
    r.f.seconds = 1000.0;
    r.withCars = false;
    static StreetScenes scenes; scenes.init(r.city, r.roads, &r.detail);
    static Incidents incidents; incidents.init(r.city, r.roads, r.tops, &r.detail, r.walk, 99);
    static CityPolice police; police.init(r.city, r.roads, r.tops, &r.detail, r.walk, 5);
    static CityEvents events; events.init(r.city, r.roads, r.tops, &r.detail);
    static CityAnimals animals; animals.init(r.city, r.roads, r.tops, &r.detail);
    static FolkPlan plan; plan.survey(r.city, r.detail, r.tops);

    const Vec3 spots[] = { { 436, 0, 440 }, { 424, 0, 540 }, { 436, 0, 610 }, { 424, 0, 700 }, { 340, 0, 556 }, { 520, 0, 636 } };
    // Window cleaners hang in a cradle, a crane has its man on the roof: for those the share on the ground is what counts.
    Feet walkers{ "walkers", 1.2f }, actors{ "scenes", 16.0f }, inTrouble{ "incidents", 1.6f }, officers{ "police", 1.6f }, folk{ "keepers and guests", 1.3f }, event{ "events", 40.0f }, beasts{ "animals", 30.0f };
    for (const FolkSpot& s : plan.spots) folk.see(s.at);
    long hillWalkers = 0;
    float jump = 0;
    for (size_t at = 0; at < 6; ++at) {
        const Vec3 up(spots[at].x, Land::floorAt(spots[at].x, spots[at].z), spots[at].z);
        r.go(up + Vec3(0, 1.7f, 0), 13.0f); r.f.player = up;
        std::unordered_map<uint32_t, Vec3> was;
        for (int i = 0; i < 20 * 14; ++i) {
            r.step(.05f);
            for (const MindBody& b : r.minds.bodies()) {
                if (i % 10 == 0) walkers.see(b.pos);
                const auto w = was.find(b.key);
                if (w != was.end() && b.walks && lengthXZ(b.pos - w->second) < .4f) jump = std::max(jump, std::fabs(b.pos.y - w->second.y - (Land::floorAt(b.pos.x, b.pos.z) - Land::floorAt(w->second.x, w->second.z))));
                was[b.key] = b.pos;
            }
        }
        hillWalkers += (long)r.minds.bodies().size();

        scenes.clear();
        SceneFeed sf; sf.eye = up + Vec3(0, 1.7f, 0); sf.fwd = Vec3(0, 0, 1); sf.player = up; sf.afoot = false; sf.hour = 13;
        for (int i = 0; i < 30 * 8; ++i) {
            sf.seconds += 1 / 30.0; scenes.update(sf, 1 / 30.0f);
            if (i % 15 == 0) for (const auto& s : scenes.shows()) for (const SceneActor& a : s->cast) if (a.here) actors.see(a.pos, "");
        }

        IncidentFeed nf; nf.eye = up + Vec3(0, 1.7f, 0); nf.player = up; nf.hour = 13;
        for (int k = 0; k < (int)incidentKinds().size(); k += 3) {
            if (!incidents.begin(k, up, 4.0f)) continue;
            for (int i = 0; i < 20 * 5; ++i) { nf.seconds += .05; incidents.update(nf, .05f); if (i % 10 == 0) for (const EventPerson& p : incidents.scene().people) inTrouble.see(p.pos, incidentKinds()[(size_t)k].key); }
        }

        PoliceFeed pf; pf.hour = 13; pf.cash = 100; pf.player = up; pf.eye = up + Vec3(0, 1.9f, -3); pf.look = Vec3(0, -.1f, 1);
        police.forget();
        police.act(PoliceAct::Assault, up, 2.0f);
        for (int k = 0; k < police.sceneKinds(); k += 2) police.begin(k, up, 6.0f);
        for (int i = 0; i < 20 * 15; ++i) {
            pf.seconds += .05; police.update(pf, .05f);
            PoliceOrder o; while (police.take(o)) {}
            if (i % 10 == 0) for (const PoliceFigure& p : police.figures()) officers.see(p.body.pos);
        }

        AnimalFeed af; af.hour = 13; af.eye = up + Vec3(0, 1.7f, 0); af.player = up + Vec3(0, 0, 30); af.afoot = false;
        for (int i = 0; i < 30 * 6; ++i) { af.seconds += 1 / 30.0; animals.update(af, 1 / 30.0f); if (i % 15 == 0) for (const auto& g : animals.awake()) for (const Animal& a : g->all) beasts.see(animals.shown(a).pos); }
    }
    long sites = 0;
    for (const EventSite& s : events.sites()) if (NyRelief::raised(s.at)) ++sites;
    for (int k = 0; k < kCityEventKinds; ++k)
        for (int n = 0, w = 0; n < (int)events.sites().size() && w < 2; ++n) {
            const EventSite& s = events.sites()[(size_t)n];
            if ((int)s.kind != k || !NyRelief::raised(s.at)) continue;
            ++w;
            EventPlan p; p.kind = s.kind; p.site = n; p.from = 11; p.build = 12; p.run = 13; p.clear = 16; p.over = 17;
            EventFeed f; f.hour = 13.5f; f.seconds = 900; f.eye = s.at + Vec3(0, 2, 5); f.player = s.at;
            EventScene out; EventPlayState play;
            events.stage(p, f, play, out);
            for (const EventPerson& e : out.people) event.see(e.pos, cityEventInfo(s.kind).name);
        }
    {   // Over the crest, not through it. In the middle of the avenue, where no house is in the way.
        auto at = [](float z, float up) { return Vec3(430, Land::streetAt(430, z) + up, z); };
        const PoliceGround& g = police.ground();
        check(!g.sees(at(440, 1.7f), at(760, 1.2f)), "an officer does not see through the hill", g.sees(at(440, 1.7f), at(760, 1.2f)));
        check(g.sees(at(600, 1.7f), at(560, 1.2f)), "he does see down it", g.sees(at(600, 1.7f), at(560, 1.2f)));
    }
    walkers.say(true, .9f); check(jump < .06f, "a walker goes with the ground, not in steps", jump);
    actors.say(true, .95f); folk.say(true, .5f); inTrouble.say(true, .6f); officers.say(true, .8f); beasts.say(true, .2f);
    std::printf("  %ld event places on the hill\n", sites);
    event.say(sites > 0, .95f);

    {   // Fallen leaves, at the end of October: they lie on the slope.
        static NySeasons seasons; seasons.threaded = false;
        seasons.init(r.city, r.roads, r.detail, r.tops);
        long leaves = 0, off = 0;
        for (const Vec3& s : spots) {
            SeasonFeed f; f.day = 300; f.hour = 12; f.eye = Vec3(s.x, Land::streetAt(s.x, s.z) + 1.7f, s.z);
            seasons.settle(f);
            seasons.each([&](const SeasonPatch& p) {
                for (const FallenVert& v : p.part.leaves.verts) {
                    const Vec3 at(v.pos[0], v.pos[1], v.pos[2]);
                    if (!NyRelief::raised(at)) continue;
                    const float up = at.y - Land::streetAt(at.x, at.z);
                    ++leaves; off += up < -.15f || up > 1.5f;                // a bank's rim is under the ground, a sack is waist high
                }
            });
        }
        check(leaves > 1000, "leaves lie on the hill", (double)leaves);
        check(off * 100 < leaves, "and on its slope, not in it or over it", (double)off);
    }

    std::printf("  %.0f walkers in sight on the average spot\n", (double)hillWalkers / 6.0);
    check(hillWalkers > 6 * 60, "the hill is full of people", (double)hillWalkers / 6.0);
    std::printf("%d of %d failed\n", g_failed, g_checks);
    return g_failed != 0;
}
