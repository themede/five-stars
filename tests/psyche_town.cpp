// psyche_town.cpp - forty characters on the real pavements: the whole district, Folk walking it,
// Chatter and Psyche both with something to say, ChatterBody carrying it out, hands over it.
//   bash build_ny/psyche/rt.sh psyche_town tests/psyche_town.cpp -- [place 0..5, -1 all] [frames a second] [seconds] [-plain] [-pictures]
// -plain: without Psyche, for the comparison.
#include "folk_draw.h"
#include "../src/game/PsycheBody.h"
#include "../src/game/PsycheFolk.h"
#include "../src/world/NyParts.h"
#include "../src/world/Roads.h"
#include "../src/world/Sidewalks.h"
#include "../src/world/StandTops.h"
#include <chrono>
#include <cstring>
#include <map>
#include <memory>
#include <set>
using namespace pm;
using namespace pm::nymesh;

static int g_failed = 0, g_checks = 0;
static void check(bool ok, const char* what, const std::string& got) { ++g_checks; g_failed += !ok; std::printf("  %s  %-62s %s\n", ok ? "ok  " : "FAIL", what, got.c_str()); }
static std::string fmt(const char* f, double a, double b = 0, double c = 0) { char t[160]; std::snprintf(t, sizeof(t), f, a, b, c); return t; }
static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static RoadNet g_net; static NewYork g_city; static NyDetail g_detail; static StandTops g_tops; static WalkNet g_walk;
static FolkMesh g_mesh[2];

static void pictures() {
    if (!g_mesh[0].load("assets/character/ped_man/resident.mesh") || !g_mesh[1].load("assets/character/ped_woman/resident.mesh")) { std::printf("no mesh to paint\n"); return; }
    for (int sheet = 0; sheet < 2; ++sheet) {
        std::vector<NyPart> parts(1);
        box(parts[0].of(NySkin::Plaster), Vec3(0, -0.05f, 1), Vec3(9, 0.05f, 6), Vec3(.30f, .30f, .30f));
        for (int k = 0; k < 20; ++k) {
            const PsyHand h = (PsyHand)(1 + k / 2 + sheet * 10);
            if (h >= PsyHand::Count) break;
            FolkWho who; who.seed = 91u * (uint32_t)k + 7; who.scale = k % 2 ? 0.93f : 1.0f;
            FolkPose p; static const FolkFit none;
            folkPose(FolkAct::Stand, 4.0f + (float)k, who, none, p);
            PsycheBody::lay(h, 1.25f, who, h == PsyHand::Hug ? Vec3(0.3f, 1.4f, 0.8f) : Vec3(1.5f, 1.5f, 5.0f), p);
            const int n = k / 2;
            g_mesh[k % 2].draw(parts[0], p, folkPlace(Vec3(-3.9f + 1.8f * (float)(n % 5) + (k % 2 ? 0.75f : 0.0f), 0, n >= 5 ? 2.4f : 0.0f), k % 2 ? PI + 0.75f : PI - 0.25f), k % 2 ? Vec3(.16f, .25f, .42f) : Vec3(.42f, .16f, .12f));
        }
        nyPicture(parts, Vec3(0, 3.6f, -6.4f), Vec3(0, 1.0f, 1.0f), 38.0f, sheet ? "build_ny/psyche/hands2.bmp" : "build_ny/psyche/hands1.bmp");
    }
}

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    int which = -1; float fps = 30.0f, seconds = 60.0f; bool plain = false, paint = false, talk = false; int n = 0;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "-plain")) plain = true; else if (!std::strcmp(argv[i], "-pictures")) paint = true; else if (!std::strcmp(argv[i], "-talk")) talk = true;
        else { const float v = (float)std::atof(argv[i]); if (n == 0) which = (int)v; else if (n == 1) fps = v; else seconds = v; ++n; }
    }
    if (paint) { pictures(); return 0; }
    std::printf("roads\n"); NewYork::layRoads(g_net); std::printf("city\n"); g_city.build(g_net); std::printf("parts\n"); buildNyParts(g_city, g_net, g_detail); std::printf("solids\n");
    g_city.addSolids(g_detail.solids); g_city.addUnder(g_detail.cuts, g_detail.vaults); g_city.addLabels(g_detail.labels); g_city.standTops(g_tops); g_walk.build(g_net);
    std::printf("folk\n");
    HumanRig rig; rig.build(); std::printf("rig\n");
    const auto folk = std::make_unique<Folk>();
    folk->reach = 125.0f; folk->farOff = 85.0f; folk->cap = 320;
    folk->surveyStreets(g_city, g_tops, g_walk, g_net); std::printf("survey\n"); folk->init(rig); std::printf("init\n");
    ChatterBody body; body.init(rig, g_tops); body.findDoors(g_city); std::printf("doors\n");
    PsycheBody hands; hands.init(rig);

    std::printf("begin\n");
    struct Place { const char* name; Vec3 at; };
    const Place kPlaces[] = { { "midtown", { -68, 0, 40 } }, { "terminal", { -68, 0, 320 } }, { "third avenue", { 192, 0, -200 } }, { "by the park", { -338, 0, 480 } }, { "west side", { -592, 0, 120 } }, { "Kings", { 2100, 0, 0 } } };
    std::vector<NewYork::Solid> near_;
    int solids = 0, seen = 0, onRoad = 0, gutter = 0, carried = 0, jumps = 0, broken = 0, frames = 0, lost = 0, held = 0, frozen = 0, two = 0, away = 0, startled = 0, moved = 0, stands = 0;
    double mind = 0, bodies = 0, arms = 0, list = 0, worst = 0; float fastest = 0.0f;
    std::map<std::string, int> did, whose, wall; std::set<int> kinds, faces; long long words = 0, changed = 0, passed = 0;
    const float dt = 1.0f / fps;
    for (int pl = 0; pl < 6; ++pl) {
        if (which >= 0 && which != pl) continue;
        Chatter chat; chat.init(17); Psyche psyche; psyche.init(17);
        FolkFeed f; f.eye = kPlaces[pl].at + Vec3(0, 1.7f, 0); f.player = kPlaces[pl].at; f.hour = 13.0f; f.seconds = 5000.0 + kPlaces[pl].at.x; f.fwd = Vec3(0, 0, 1); f.afoot = true;
        folk->refill(); body.release(*folk); hands.init(rig);
        struct Was { Vec3 p; uint32_t life; int frame; bool hid; float still; };
        std::map<uint32_t, Was> was; std::map<uint32_t, Vec3> start; std::map<uint32_t, std::string> said; std::map<uint32_t, float> stuck; std::map<uint32_t, PsyAct> before;
        struct Home { Vec3 p; uint32_t life; FolkAct act; }; std::map<uint32_t, Home> homes;
        std::vector<ChatPerson> people; std::vector<PsyPerson> who; std::vector<ChatOrder> orders;
        const Vec3 shot = kPlaces[pl].at + Vec3(2, 0, 6);
        const int all = (int)(seconds * fps), sFall = (int)(0.22f * all), sCrash = (int)(0.08f * all), sShot = (int)(0.45f * all), sThen = sShot + (int)(8 * fps), every = std::max((int)(fps / 2), 1);
        const double until = f.seconds + seconds;
        for (int i = 0; i < all + (int)(70 * fps); ++i) {
            f.seconds += dt;
            g_net.updateSignals(dt); g_walk.decay(dt); folk->update(f, dt);
            people.clear(); chatPeople(*folk, 0, people);
            ChatFeed c; c.seconds = f.seconds; c.hour = 13; c.player = f.player; c.look = Vec3(0, 0, 1); c.people = &people;
            uint32_t down = 0;
            if (i == sFall) for (const auto& p : folk->people()) if (!p->rides && lengthXZ(p->pos - f.player) < 14.0f) down = p->key;
            const Vec3 fell = i == sFall ? (down ? [&] { for (const auto& p : folk->people()) if (p->key == down) return p->pos; return f.player; }() : f.player + Vec3(0, 0, 5)) : Vec3();
            auto tell = [&](ChatWhat w, const Vec3& at, float size, bool his, uint32_t key) { chat.happened(w, at, size, his, key); if (!plain) psyche.happened((PsyWhat)(int)w, at, size, his, key); };
            if (i == sCrash) tell(ChatWhat::Crash, f.player + Vec3(3, 0, 10), 0.8f, false, 0);
            if (i == sFall) tell(ChatWhat::Down, fell, 1.0f, false, down);
            if (i == sShot) { tell(ChatWhat::Shot, shot, 1.0f, true, 0); for (const auto& p : folk->people()) if (lengthXZ(p->pos - shot) < 40.0f && p->walks) start[p->key] = p->pos; }
            if (i == (int)fps) for (const auto& p : folk->people()) if (!p->walks && p->path < 0 && !p->rides) homes[p->key] = { p->pos, p->life, p->act };
            chat.update(c, dt);
            const double a = now();
            if (!plain) {
                who.clear(); psychePeople(*folk, 0, &chat, who);
                const double l = now(); list += l - a;
                PsyFeed pf; pf.seconds = f.seconds; pf.hour = 13; pf.eye = f.eye; pf.player = f.player; pf.look = Vec3(0, 0, 1); pf.people = &who; pf.tops = &g_tops; pf.quiet = f.seconds > until;
                psyche.update(pf, dt); psycheOrders(psyche, &chat, orders);
                const double d = now() - l; mind += d; if (d > 0.003) std::printf("    slow: %.1f ms at %.2f s in %s, %d heads\n", 1000.0 * d, (double)i * dt, kPlaces[pl].name, (int)psyche.all().size()); worst = std::max(worst, d);
            } else orders = chat.orders();
            ChatBodyFeed bf; bf.seconds = f.seconds; bf.eye = f.eye; bf.player = f.player;
            const double b = now(); body.update(*folk, orders, bf, dt);
            const double e = now(); if (!plain) hands.update(*folk, psyche, f.seconds, dt);
            bodies += e - b; arms += now() - e; ++frames;
            std::map<uint32_t, int> what;
            for (const ChatOrder& o : orders) { if (what.count(o.key)) ++two; what[o.key] = (int)o.what; }
            if (!plain) {
                for (const auto& s : psyche.all()) { kinds.insert((int)s.second.kind); PsyAct& old = before[s.first]; if (s.second.act != old && s.second.act != PsyAct::None) ++did[psyActName(s.second.act)]; old = s.second.act; }
                if (talk) for (const PsySpeech& s : psyche.speech()) if (said[s.key] != s.text) { said[s.key] = s.text; const PsySelf* o = psyche.self(s.key); std::printf("    %5.1f s, %2.0f m  %-34s \"%s\"\n", (double)i * dt, s.away, o ? psyCharacter(o->kind).name : "", s.text.c_str()); }
            }
            for (const auto& o : folk->people()) {
                const Folk::Person& p = *o;
                for (const Mat4& m : p.bones) if (!std::isfinite(m.m[0][0] + m.m[1][1] + m.m[2][2] + m.m[3][0] + m.m[3][1] + m.m[3][2])) { ++broken; break; }
                const bool out = transformPoint(p.place, Vec3()).y > -500.0f;
                const auto w = was.find(p.key);
                float still = 0.0f;
                if (w != was.end() && w->second.life == p.life && w->second.frame == i - 1 && !p.rides && out && !w->second.hid) {
                    const float d = lengthXZ(p.pos - w->second.p); fastest = std::max(fastest, d / dt);
                    if (d > 5.6f * dt) ++jumps;
                    // Held on the spot by nobody's order: that would be somebody forgotten.
                    still = d < 0.02f * dt && p.path >= 0 && !p.walks && !what.count(p.key) ? w->second.still + dt : 0.0f;
                    if (still > 12.0f && still - dt <= 12.0f) ++frozen;
                }
                was[p.key] = { p.pos, p.life, i, !out, still };
                if (i % every || p.rides || !out || std::fabs(p.pos.y) > 0.3f) continue;
                bool solid = false;
                g_city.solidsNear(p.pos, 1.0f, near_);
                for (const NewYork::Solid& s : near_) if (s.center.y - s.half.y < 1.65f && s.center.y + s.half.y > 0.45f && std::fabs(p.pos.x - s.center.x) < s.half.x + 0.05f && std::fabs(p.pos.z - s.center.z) < s.half.z + 0.05f) solid = true;
                solids += solid; ++seen;
                if (solid && what.count(p.key)) ++wall[fmt("doing %.0f", what[p.key])];
                if (!p.walks && what.count(p.key) && what[p.key] != (int)ChatDo::Look && p.path >= 0) {
                    bool paved = false, kerb = false;
                    for (const auto* blocks : { &g_city.blocks(), &g_city.kings() }) for (const NyBlock& k : *blocks) { paved |= p.pos.x > k.px0 - 0.15f && p.pos.x < k.px1 + 0.15f && p.pos.z > k.pz0 - 0.15f && p.pos.z < k.pz1 + 0.15f; kerb |= p.pos.x > k.px0 - 0.6f && p.pos.x < k.px1 + 0.6f && p.pos.z > k.pz0 - 0.6f && p.pos.z < k.pz1 + 0.6f; }
                    ++carried; onRoad += !kerb; gutter += kerb && !paved;
                    if (!kerb && talk) { const PsySelf* self = plain ? nullptr : psyche.self(p.key); std::printf("    off the pavement: %5.1f s key %u at %.1f %.1f, order %d, %s, going %d\n", (double)i * dt, p.key, (double)p.pos.x, (double)p.pos.z, what[p.key], self ? psyActName(self->act) : "", (int)p.act); }
                }
            }
            if (i == sThen) for (const auto& s : start) for (const auto& p : folk->people()) if (p->key == s.first) {
                ++startled; const PsySelf* o = plain ? nullptr : psyche.self(p->key);
                away += lengthXZ(p->pos - shot) > lengthXZ(s.second - shot) + 4.0f || transformPoint(p->place, Vec3()).y < -500.0f || (what.count(p->key) && what[p->key] >= (int)ChatDo::Flee) || (o && o->act != PsyAct::None);
            }
        }
        held += body.held();
        for (const auto& p : folk->people()) {
            lost += p->path >= 0 && !p->walks && !p->rides;
            const auto h = homes.find(p->key);
            if (h != homes.end() && h->second.life == p->life) { ++stands; moved += lengthXZ(p->pos - h->second.p) > 0.4f || p->act != h->second.act; }
        }
        words += psyche.counts.words; changed += psyche.counts.minds; passed += psyche.counts.passed;
        std::printf("  %-13s %3d people, %3d with a self, %d still held\n", kPlaces[pl].name, folk->count(), (int)psyche.all().size(), body.held());
    }
    std::printf("  %.0f frames a second%s\n", fps, plain ? ", without Psyche" : "");
    for (const auto& d : did) std::printf("  %s %d,", d.first.c_str(), d.second); std::printf("\n  %lld words said, %lld minds changed, %lld frights passed on, %d characters\n", words, changed, passed, (int)kinds.size());
    for (const auto& w : wall) if (w.second > 3) std::printf("    in a wall, %s: %d\n", w.first.c_str(), w.second);
    check(broken == 0 && two == 0, "no broken bones, nobody with two orders", fmt("%.0f, %.0f", broken, two));
    check(jumps == 0, "nobody jumps", fmt("%.0f, fastest %.1f m/s", jumps, fastest));
    std::printf("        in something solid %.2f %% of %d looks\n", 100.0 * solids / std::max(seen, 1), seen);
    check(onRoad < 0.02f * std::max(carried, 1), "those with orders keep to the pavement", fmt("%.0f of %.0f, %.0f more at its very edge", onRoad, carried, gutter));
    check(frozen == 0 && held + lost <= 3, "nobody is left standing", fmt("%.0f forgotten, %.0f held, %.0f lost", frozen, held, lost));
    check(moved <= std::max(0.05f * stands, 2.0f), "who stood somewhere stands there again", fmt("%.0f of %.0f not", moved, stands));
    if (startled) check(away > 0.8f * startled, "eight seconds after a shot they are away, down, in or at something", fmt("%.0f of %.0f", away, startled));
    std::printf("        a frame: list %.4f, minds %.4f (worst %.2f), bodies %.4f, hands %.4f ms\n", 1000 * list / frames, 1000 * mind / frames, 1000 * worst, 1000 * bodies / frames, 1000 * arms / frames);
    if (!plain) check((list + mind + arms) / frames < 0.0003, "Psyche with its hands under 0.3 ms", fmt("%.4f ms", 1000 * (list + mind + arms) / frames));
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}

// Folk can be led by Minds instead (MindsFolk.cpp); this test looks at those who go round by themselves.
namespace pm { void Folk::follow(const FolkFeed&, float) {} }
