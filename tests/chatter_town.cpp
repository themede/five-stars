// chatter_town.cpp - Chatter and the real pavements: the whole district, Folk walking it,
// orders carried out by ChatterBody. Nobody through a wall or into the road, everybody
// back where they were; and the way to every place, followed leg by leg as it was told.
//   bash build_ny/chatter/t.sh chatter_town src/game/Chatter{Mind,Talk,Way,Body}.cpp src/game/CityMap.cpp <words> <the world>
//   -pictures: the three poses and a street in fright, painted into build_ny/chatter/
#include "folk_draw.h"
#include "../src/game/ChatterBody.h"
#include "../src/game/ChatterWay.h"
#include "../src/game/CityMap.h"
#include "../src/world/NyParts.h"
#include "../src/world/Roads.h"
#include "../src/world/Sidewalks.h"
#include "../src/world/StandTops.h"
#include <algorithm>
#include <chrono>
#include <cstring>
#include <map>
#include <memory>
using namespace pm;
using namespace pm::nymesh;

static int g_failed = 0, g_checks = 0;
static void check(bool ok, const char* what, const std::string& got) {
    ++g_checks;
    if (!ok) ++g_failed;
    std::printf("  %s  %-62s %s\n", ok ? "ok  " : "FAIL", what, got.c_str());
}
static std::string fmt(const char* f, double a, double b = 0, double c = 0) { char t[160]; std::snprintf(t, sizeof(t), f, a, b, c); return t; }
static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

static RoadNet g_net; static NewYork g_city; static NyDetail g_detail; static StandTops g_tops; static WalkNet g_walk; static CityMap g_map;
    static ChatterWay g_way;

// Somebody who does what they are told and knows nothing but street signs. Returns how
// far the place is from the last stretch they walk, and on which hand; 1e9 when a corner was not there.
static float follow(const Vec3& from, const ChatRoute& r, const Vec3& to, int& hand, std::string& why) {
    auto named = [&](int l, const std::string& s) { const char* n = g_net.streetName(l); return !g_net.link(l).fast() && s == (n ? n : ""); };
    auto step = [&](int node, const std::string& street, const Vec3& dir, int& link) {        // the next node down that street
        const RoadNode& n = g_net.node(node);
        for (int k = 0; k < n.legs; ++k) {
            const RoadLink& l = g_net.link(n.leg[k]);
            const Vec3 d = l.a == node ? l.dir : l.dir * -1.0f;
            if (named(n.leg[k], street) && dot(d, dir) > 0.7f) { link = n.leg[k]; return l.a == node ? l.b : l.a; }
        }
        return -1;
    };
    auto corner = [&](int node, const std::string& street) { const RoadNode& n = g_net.node(node); for (int k = 0; k < n.legs;
        ++k) if (!g_net.link(n.leg[k]).fast() && !named(n.leg[k], street)) return true; return false; };
    // Onto the first street, wherever that is nearest.
    int link = -1, node = -1; float best = 1e9f;
    for (int i = 0; i < g_net.linkCount(); ++i) {
        const RoadLink& l = g_net.link(i);
        if (!named(i, r.legs[0].street) || std::fabs(dot(l.dir, r.legs[0].dir)) < 0.7f) continue;
        const Vec3 a = g_net.node(l.a).pos; const float s = clampf(dot(from - a, l.dir), 0.0f, l.length), d = lengthXZ(from - (a + l.dir * s));
        if (d < best) { best = d; link = i; node = dot(l.dir, r.legs[0].dir) > 0 ? l.b : l.a; }
    }
    if (link < 0) { why = "no " + r.legs[0].street; return 1e9f; }
    Vec3 dir = r.legs[0].dir, a = from, b = g_net.node(node).pos;
    for (size_t i = 0; i < r.legs.size(); ++i) {
        const ChatLeg& g = r.legs[i];
        if (i) {
            // The hand they were told, never the compass.
            if (g.turn) { const Vec3 t = dir; dir = g.turn > 0 ? Vec3(t.z, 0, -t.x) : Vec3(-t.z, 0, t.x); }
            a = g_net.node(node).pos;
            const int at = node; node = step(at, g.street, dir, link);
            if (node < 0) { why = "no " + g.street + " to that hand"; return 1e9f; }
            b = g_net.node(node).pos;
        }
        const bool last = i + 1 == r.legs.size();
        int blocks = 0, guard = 0;
        // Whoever stands at a corner already does not count it.
        bool here = i == 0 && lengthXZ(g_net.node(node).pos - from) < 17.0f;
        while (guard++ < 60) {
            if (corner(node, g.street) && !here) ++blocks;
            here = false;
            if (blocks >= g.blocks) break;
            const int n = step(node, g.street, dir, link);
            if (n < 0) { if (!last) { why = g.street + " ends"; return 1e9f; } break; }
            a = g_net.node(node).pos; node = n; b = g_net.node(n).pos;
        }
        if (last) {
            // On from there to the next corner, looking about.
            int n = step(node, g.street, dir, link);
            const Vec3 e = n >= 0 ? g_net.node(n).pos : b, ab = e - a;
            const float t = clampf(dot(to - a, ab) / std::max(dot(ab, ab), 1.0f), 0.0f, 1.0f);
            const Vec3 p = a + ab * t;
            const float side = dir.z * (to.x - p.x) - dir.x * (to.z - p.z);
            hand = side > 0 ? 1 : -1;
            return lengthXZ(to - p);
        }
    }
    return 1e9f;
}

static void ways() {
    const auto& pl = g_way.places();
    int kinds[4] = {}; for (const ChatPlace& p : pl) ++kinds[p.kind];
    std::printf("%d places: %d sights, %d stations below, %d above, %d piers\n", (int)pl.size(), kinds[0], kinds[1], kinds[2], kinds[3]);
    check(pl.size() > 40 && kinds[1] > 6 && kinds[2] > 3, "places to ask for", fmt("%.0f", (double)pl.size()));
    int asked = 0, found = 0, good = 0, handOk = 0, handAll = 0, wrongGood = 0, wrongAll = 0, longest = 0, most = 0, printed = 0, odd = 0;
        double cost = 0;
    std::map<std::string, int> trouble;
    uint32_t rng = 5; auto roll = [&] { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (float)(rng >> 8) / 16777216.0f; };
    for (int i = 0; i < 1500; ++i) {
        // From a pavement somewhere, to what the menu would offer or to anywhere.
        const auto& bs = i % 5 == 0 ? g_city.kings() : g_city.blocks();
        const NyBlock& b = bs[(size_t)(roll() * (float)bs.size())];
        const float u = roll();
        const Vec3 from = i & 1 ? Vec3(roll() < 0.5f ? b.px0 + 1.5f : b.px1 - 1.5f, 0, b.pz0 + (b.pz1 - b.pz0) * u)
            : Vec3(b.px0 + (b.px1 - b.px0) * u, 0, roll() < 0.5f ? b.pz0 + 1.5f : b.pz1 - 1.5f);
        const std::vector<int> offer = g_way.suggest(from, 6);
        if (offer.empty()) { ++trouble["nothing offered"]; continue; }
        const ChatPlace& to = pl[(size_t)(i % 3 ? offer[(size_t)(roll() * (float)offer.size())] : (int)(roll() * (float)pl.size()))];
        const double t0 = now(); const ChatRoute r = g_way.find(from, to.pos); cost += now() - t0;
        if (r.river || r.here) continue;
        ++asked;
        if (!r.found) { ++trouble["not found: " + to.name]; continue; }
        ++found;
        for (const ChatLeg& g : r.legs) odd += g.street.empty();
        int hand = 0; std::string why;
        const float d = follow(from, r, to.pos, hand, why);
        const bool ok = d < r.off + 60.0f;
        good += ok;
        if (!ok) ++trouble[d > 1e8f ? why : "too far from " + to.name];
        if (ok && r.side && d > 6.0f) { ++handAll; handOk += hand == r.side; }
        if (r.legs.size() > 1 || r.legs[0].blocks > 1) { ++wrongAll; std::string w; int h; const ChatRoute t = ChatterWay::twisted(r);
            wrongGood += follow(from, t, to.pos, h, w) < 40.0f; }
        const auto said = g_way.words(r, to.say, Vec3(0, 0, 1), false, (uint32_t)i);
        most = std::max(most, (int)said.size());
        for (const std::string& s : said) longest = std::max(longest, (int)s.size());
        if (printed++ < 9) { std::printf("    %s, from %.0f %.0f (%.0f m):\n", to.name.c_str(), from.x, from.z, r.metres);
            for (const std::string& s : said) std::printf("        %s\n", s.c_str()); }
    }
    for (const auto& t : trouble) if (t.second > 2) std::printf("    %4d %s\n", t.second, t.first.c_str());
    check(found > 0.97f * asked, "a way is found", fmt("%.0f of %.0f", found, asked));
    check(good > 0.97f * found, "who follows it arrives", fmt("%.0f of %.0f", good, found));
    check(handOk > 0.97f * handAll && handAll > 200, "and it is on the hand they were told", fmt("%.0f of %.0f", handOk, handAll));
    check(wrongGood < 0.06f * wrongAll, "a joker's way does not lead there", fmt("%.0f of %.0f", wrongGood, wrongAll));
    check(odd == 0, "every street has its name", fmt("%.0f without", odd));
    check(longest <= 100 && most <= 5, "short enough to be told", fmt("%.0f letters, %.0f sentences", longest, most));
    std::printf("    %.3f ms to think of a way\n", 1000.0 * cost / 1500);
}

static bool painting = false;
static FolkMesh g_mesh[2];
static void paint(const std::vector<NyPart>& parts, const Vec3& eye, const Vec3& at, float fov, const char* name) {
    nyPicture(parts, eye, at, fov, (std::string("build_ny/chatter/") + name + ".bmp").c_str()); }

static void poses() {
    std::vector<NyPart> parts(1);
    box(parts[0].of(NySkin::Plaster), Vec3(0, -0.05f, 1), Vec3(8, 0.05f, 5), Vec3(.30f, .30f, .30f));
    for (int k = 0; k < 10; ++k) {
        FolkWho who; who.seed = 91u * (uint32_t)k + 7; who.scale = k % 2 ? 0.93f : 1.0f;
        FolkPose p;
        const int n = k % 5;
        if (n < 3) ChatterBody::pose((ChatterBody::Pose)(n + 1), 4.0f + (float)k, who, p);
        else { ChatterBody::pose(ChatterBody::Pose::None, 4.0f, who, p); ChatterBody::turnHead(p, n == 3 ? 1.1f : -1.1f, n == 3 ? -0.3f : 0.4f); }
        g_mesh[k % 2].draw(parts[0], p, folkPlace(Vec3(-3.4f + 1.7f * (float)n, 0, k >= 5 ? 2.2f : 0.0f), k >= 5 ? HALF_PI : PI - 0.5f), Vec3(.42f,
            .16f, .12f));
    }
    paint(parts, Vec3(0, 2.4f, -8.0f), Vec3(0, 0.95f, 0.6f), 40.0f, "poses");
}

int main(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) painting |= !std::strcmp(argv[i], "-pictures");
    NewYork::layRoads(g_net);
    g_city.build(g_net);
    buildNyParts(g_city, g_net, g_detail);
    g_city.addSolids(g_detail.solids); g_city.addUnder(g_detail.cuts, g_detail.vaults); g_city.addLabels(g_detail.labels);
    g_city.standTops(g_tops);
    g_walk.build(g_net);
    g_map.setRoads(&g_net);
    g_way.init(g_city, g_net, g_map);
    ways();
    if (painting) { painting = g_mesh[0].load("assets/character/ped_man/resident.mesh") &&
        g_mesh[1].load("assets/character/ped_woman/resident.mesh"); if (painting) poses(); }

    HumanRig rig; rig.build();
    const auto folk = std::make_unique<Folk>();
    folk->reach = 125.0f; folk->farOff = 85.0f; folk->cap = 320;
    folk->surveyStreets(g_city, g_tops, g_walk, g_net);
    folk->init(rig);
    ChatterBody body; body.init(rig, g_tops);
    const double td = now(); body.findDoors(g_city);
    std::printf("%d doors of %d shops, found in %.3f s\n", (int)body.doors(), (int)g_city.shopLots().size(), now() - td);
    check(body.doors() > 40, "doors to run in at", fmt("%.0f", (double)body.doors()));

    struct Place { const char* name; Vec3 at; };
    const Place kPlaces[] = { { "midtown", { -68, 0, 40 } }, { "terminal", { -68, 0, 320 } }, { "third avenue", { 192, 0, -200 } }, {
        "by the park", { -338, 0, 480 } }, { "west side", { -592, 0, 120 } }, { "Kings", { 2100, 0, 0 } } };
    std::vector<NewYork::Solid> near_;
    int inSolid = 0, inSolidWas = 0, onRoad = 0, jumps = 0, seen = 0, seenWas = 0, broken = 0, carried = 0, ordered = 0, inside = 0, left = 0,
        moved = 0, stands = 0, slides = 0;
    int fled = 0, further = 0, lost = 0; double cost = 0, costMind = 0, worst = 0; int frames = 0; float most = 0;
    std::map<std::string, int> bad; std::map<int, int> did;
    for (const Place& pl : kPlaces) {
        Chatter chat; chat.init(17, &g_way);
        FolkFeed f; f.eye = pl.at + Vec3(0, 1.7f, 0); f.player = pl.at; f.hour = 13.0f; f.seconds = 5000.0 + pl.at.x; f.fwd = Vec3(0, 0, 1);
            f.afoot = true;
        folk->refill(); body.release(*folk);
        struct Was { Vec3 p; uint32_t life; int frame; bool hid; };
        std::map<uint32_t, Was> was;
        struct Home { Vec3 p; uint32_t life; FolkAct act; };
        std::map<uint32_t, Home> homes;
        std::map<uint32_t, Vec3> start;
        std::vector<ChatPerson> people;
        const float dt = 1.0f / 30.0f;
        const Vec3 shot = pl.at + Vec3(2, 0, 6);
        for (int i = 0; i < 30 * 130; ++i) {
            f.seconds += dt;
            g_net.updateSignals(dt); g_walk.decay(dt);
            folk->update(f, dt);
            people.clear(); chatPeople(*folk, 0, people);
            ChatFeed c; c.seconds = f.seconds; c.hour = 13; c.player = pl.at; c.look = Vec3(0, 0, 1); c.people = &people;
            if (i == 60) chat.happened(ChatWhat::Crash, pl.at + Vec3(3, 0, 10), 0.8f);
            if (i == 30 * 32) chat.happened(ChatWhat::Down, pl.at + Vec3(0, 0, 5), 1.0f);
            if (i == 30 * 45) { chat.happened(ChatWhat::Shot, shot, 1.0f, true);
                for (const auto& p : folk->people()) if (lengthXZ(p->pos - shot) < 40.0f && p->walks) start[p->key] = p->pos; }
            const double a = now();
            chat.update(c, dt);
            const double b = now();
            ChatBodyFeed bf; bf.seconds = f.seconds; bf.eye = f.eye; bf.player = pl.at;
            if (i == 20) for (const auto& p : folk->people()) if (!p->walks && p->path < 0 && !p->rides) homes[p->key] = { p->pos, p->life, p->act };
            body.update(*folk, chat.orders(), bf, dt);
            const double e = now();
            if (i > 5) { costMind += b - a; cost += e - b; worst = std::max(worst, e - a); ++frames; }
            std::map<uint32_t, ChatDo> what;
            for (const ChatOrder& o : chat.orders()) { what[o.key] = o.what; if (i % 30 == 0) ++did[(int)o.what]; }
            int hid = 0;
            for (const auto& o : folk->people()) {
                const Folk::Person& p = *o;
                for (const Mat4& m : p.bones) for (int r = 0; r < 4; ++r) for (int q = 0; q < 4; ++q) if (!std::isfinite(m.m[r][q])) { ++broken;
                    r = q = 4; }
                const bool out = transformPoint(p.place, Vec3()).y > -500.0f; hid += !out;
                const auto w = was.find(p.key);
                if (w != was.end() && w->second.life == p.life && w->second.frame == i - 1 && !p.rides && out && !w->second.hid) {
                    const float d = lengthXZ(p.pos - w->second.p); most = std::max(most, d / dt);
                    if (d > 5.6f * dt) { ++jumps; if (jumps < 6) std::printf("      jump %.1f m/s doing %d, walks %d at %.1f %.1f\n", d / dt,
                        what.count(p.key) ? (int)what[p.key] : 0, p.walks, p.pos.x, p.pos.z); }
                }
                was[p.key] = { p.pos, p.life, i, !out };
                if (i % 15 || p.rides || !out || p.pos.y > 0.3f || p.pos.y < -0.3f) continue;
                bool solid = false;
                g_city.solidsNear(p.pos, 1.0f, near_);
                for (const NewYork::Solid& s : near_) if (s.center.y - s.half.y < 1.65f && s.center.y + s.half.y > 0.45f &&
                    std::fabs(p.pos.x - s.center.x) < s.half.x + 0.05f && std::fabs(p.pos.z - s.center.z) < s.half.z + 0.05f) {
                    solid = true; if (i > 60) ++bad[fmt("doing %.0f, walks %.0f", what.count(p.key) ? (int)what[p.key] : 0, p.walks)]; break; }
                (i < 60 ? inSolidWas : inSolid) += solid; ++(i < 60 ? seenWas : seen);
                if (!p.walks && what.count(p.key) && what[p.key] != ChatDo::Look && p.path >= 0) {
                    bool paved = false;
                    for (const auto* all : { &g_city.blocks(), &g_city.kings() }) for (const NyBlock& k : *all) paved |= p.pos.x > k.px0 - 0.15f &&
                        p.pos.x < k.px1 + 0.15f && p.pos.z > k.pz0 - 0.15f && p.pos.z < k.pz1 + 0.15f;
                    ++carried; if (!paved) ++onRoad;
                }
            }
            ordered = std::max(ordered, (int)chat.orders().size()); inside = std::max(inside, hid);
            if (i == 30 * 53) for (const auto& s : start) for (const auto& p : folk->people()) if (p->key == s.first) { ++fled;
                further += lengthXZ(p->pos - shot) > lengthXZ(s.second - shot) + 4.0f || transformPoint(p->place, Vec3()).y < -500.0f ||
                (what.count(p->key) && (what[p->key] == ChatDo::Duck || what[p->key] == ChatDo::Flee)); }
            if (painting && (&pl == &kPlaces[0]) && (i == 30 * 8 || i == 30 * 46 + 15)) {
                std::vector<NyPart> parts(1);
                box(parts[0].of(NySkin::Asphalt), pl.at + Vec3(8, -0.06f, 10), Vec3(40, 0.05f, 60), Vec3(.30f, .30f, .30f));
                const Vec3 mark = i < 1000 ? pl.at + Vec3(3, 0, 10) : shot;
                box(parts[0].of(NySkin::Plaster), mark + Vec3(0, 0.3f, 0), Vec3(.9f, .3f, .9f), Vec3(.6f, .1f, .1f));
                for (const auto& p : folk->people()) if (lengthXZ(p->pos - mark) < 45.0f) g_mesh[p->look & 1].draw(parts[0], p->pose, p->place,
                    p->look & 1 ? Vec3(.16f, .25f, .42f) : Vec3(.42f, .30f, .14f));
                paint(parts, mark + Vec3(9, 6.5f, -15.0f), mark + Vec3(-2, 0.8f, 2), 52.0f, i < 1000 ? "street_crash" : "street_shot");
            }
        }
        left += body.held();
        for (const auto& p : folk->people()) {
            const auto h = homes.find(p->key);
            if (h == homes.end() || h->second.life != p->life) continue;
            ++stands; if (lengthXZ(p->pos - h->second.p) > 0.4f || p->act != h->second.act) { ++moved;
                if (moved < 5) std::printf("      not home: %.1f m, act %d was %d\n", lengthXZ(p->pos - h->second.p), (int)p->act,
                (int)h->second.act); }
        }
        // Everybody who walks is on a way again.
        for (const auto& p : folk->people()) if (p->path >= 0 && !p->walks && !p->rides) ++lost;
        std::printf("  %-13s %3d people, up to %d orders, %d still held, %d in at doors\n", pl.name, folk->count(), ordered, body.held(), inside);
    }
    (void)slides;
    for (const auto& b : bad) if (b.second > 2) std::printf("    %5d in a wall, %s\n", b.second, b.first.c_str());
    std::printf("    a second of each order: "); for (const auto& d : did) std::printf("%d:%d ", d.first, d.second); std::printf("\n");
    check(broken == 0, "no broken bones", fmt("%.0f", broken));
    check(jumps == 0, "nobody jumps", fmt("%.0f, fastest %.1f m/s", jumps, most));
    check((double)inSolid / std::max(seen, 1) < (double)inSolidWas / std::max(seenWas, 1) + 0.004, "nobody in a wall more than before",
        fmt("%.2f %% of them, before %.2f %%", 100.0 * inSolid / std::max(seen, 1), 100.0 * inSolidWas / std::max(seenWas, 1)));
    check(onRoad < 0.03f * carried, "those with orders keep to the pavement", fmt("%.0f of %.0f", onRoad, carried));
    check(fled > 60 && further > 0.85f * fled, "eight seconds after a shot they are away, down or in", fmt("%.0f of %.0f", further, fled));
    check(moved <= 0.03f * stands && stands > 40, "who stood somewhere stands there again", fmt("%.0f of %.0f not", moved, stands));
    check(left + lost <= 6, "all are Folk's again after the fright", fmt("%.0f held, %.0f lost", left, lost));
    check((cost + costMind) / frames < 0.0003, "under 0.3 ms a frame in the thick of it", fmt("minds %.4f, bodies %.4f ms, worst frame %.2f",
        1000 * costMind / frames, 1000 * cost / frames, 1000 * worst));
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
