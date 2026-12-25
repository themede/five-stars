// city_animals.cpp - the animals of the town, every place of theirs lived through.
//
//   city_animals.exe                     all checks, half a minute
//   city_animals.exe sites               the places
//   city_animals.exe look <place> <which> <seconds> [ex ey ez tx ty tz | close] [scare]
#include "city_events_town.h"
#include "../src/game/CityAnimals.h"
#include "../src/game/CityEventsStage.h"
#include "../src/world/NyHarbourKit.h"
#include <map>
using namespace pm;

namespace {
int failed = 0;
void check(bool ok, const char* what, double got = -1e9) {
    if (got > -1e8) std::printf("  %s  %-66s %.3f\n", ok ? "ok  " : "FAIL", what, got); else std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what);
    failed += !ok;
}
Town town;
const char* kPlace[] = { "flock", "ledge", "walk", "stray", "rats", "trees", "tower" };
bool good(const Vec3& v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }

struct Crowd {
    std::vector<AnimalThreat> about;
    AnimalFeed feed;
    // Somebody strolls by, somebody runs through, a car goes past: the same for every place.
    void at(const AnimalSite& s, float t) {
        about.clear();
        feed.seconds = 100 + t;
        const Vec3 z(std::sin(s.yaw), 0, std::cos(s.yaw)), x = cross(Vec3(0, 1, 0), z);
        auto pass = [&](float from, float v, float side, bool car) {
            const float k = (t - from) * v - 20;
            if (k > -20 && k < 20) about.push_back({ s.at + z * k + x * side, z * v, car ? 1.2f : .35f, car });
        };
        pass(4, 1.3f, .8f, false);
        pass(22, 5.0f, 0, false);
        pass(30, 11.0f, 5.5f, true);
        feed.about = about.data(); feed.count = (int)about.size();
    }
};

bool onGround(const Animal& a) { return a.mood == AnimalMood::Still || a.mood == AnimalMood::Feed || a.mood == AnimalMood::Go || a.mood == AnimalMood::Rest || a.mood == AnimalMood::Beg || a.mood == AnimalMood::Flee || a.mood == AnimalMood::Roost; }

struct Faults {
    int nan = 0, wall = 0, air = 0, slid = 0, hung = 0, jump = 0, far_ = 0, apart = 0;
    long seen = 0;
    float stretch = 0;
    int who = 0, mood = 0;
};

void live(CityAnimals& zoo, int site, float seconds, Faults& f, std::map<int, int>* moods, bool night = false) {
    const AnimalSite& s = zoo.sites()[(size_t)site];
    const EventGround& g = zoo.ground();
    Crowd c;
    c.feed.hour = s.place == AnimalPlace::Rats ? 23.0f : night ? 2.0f : 12.0f;
    c.feed.eye = s.at + Vec3(3, s.at.y < -1 ? 1.6f : 2.0f, 6); c.feed.player = s.at + Vec3(0, 0, 60); c.feed.afoot = false;
    zoo.forget();
    std::vector<Vec3> was;
    std::vector<std::vector<Vec3>> feet;
    std::vector<std::vector<float>> steps;
    std::vector<AnimalMood> mood;
    for (int k = 0; k < (int)(seconds * 30); ++k) {
        const float t = (float)k / 30.0f;
        c.at(s, t);
        if (night) { c.feed.count = 0; if (k == 300) zoo.alarm(s.at, 40); }
        zoo.update(c.feed, CityAnimals::kThink);
        const AnimalGroup* here = nullptr;
        for (const auto& q : zoo.awake()) if (q->site == site) here = q.get();
        if (!here) { ++f.nan; return; }
        for (size_t i = 0; i < here->all.size(); ++i) {
            const Animal& a = here->all[i];
            const AnimalShape& h = animalShape(a.kind, a.look);
            ++f.seen;
            if (moods) ++(*moods)[(int)a.mood];
            const CityAnimalLook l = zoo.shown(a);
            if (!good(a.now.pos) || !good(l.pos) || !good(l.ahead) || !std::isfinite(a.now.wing + a.now.pitch + a.now.headYaw + a.now.fore)) { ++f.nan; continue; }
            const bool hole = a.mood == AnimalMood::Creep || a.mood == AnimalMood::Hide;
            if (!hole && (s.place != AnimalPlace::Tower || k > 30) && (g.blocked(a.now.pos + Vec3(0, .07f, 0)) || g.blocked(a.now.pos + Vec3(0, h.stand * a.scale, 0)))) { if (++f.wall < 4) std::printf("    %s %d (%.1f %.1f %.1f) mood %d inside something at %.1f s\n", kPlace[(int)s.place], site, a.now.pos.x, a.now.pos.y, a.now.pos.z, (int)a.mood, t); }
            const float floor_ = g.floor(a.now.pos.x, a.now.pos.z, a.now.pos.y);
            if (onGround(a) && !s.wet && s.place != AnimalPlace::Tower && std::fabs(floor_ - a.now.pos.y) > .06f) { if (++f.air < 4) std::printf("    %s %d mood %d stands at %.2f over %.2f\n", kPlace[(int)s.place], site, (int)a.mood, a.now.pos.y, floor_); }
            if (!onGround(a) && s.at.y > -1 && a.now.pos.y < -.05f) ++f.air;
            if (k > 0 && i < was.size()) {
                const float step = length(a.now.pos - was[i]), top = a.mood == AnimalMood::Leap ? 9.0f : isBird(a.kind) ? h.fly * 1.95f : std::max(h.run * 1.2f, 6.0f);
                if (step > top / 30 + .03f) { if (++f.jump < 4) std::printf("    %s %d mood %d jumped %.2f at %.1f s from (%.1f %.1f %.1f) to (%.1f %.1f %.1f), air (%.1f %.1f %.1f) %.1f\n", kPlace[(int)s.place], site, (int)a.mood, step, t, was[i].x, was[i].y, was[i].z, a.now.pos.x, a.now.pos.y, a.now.pos.z, s.air.x, s.air.y, s.air.z, s.turn); }
                if (a.now.legs && onGround(a) && mood[i] == a.mood)
                    for (int e = 0; e < (isBird(a.kind) ? 2 : 4); ++e) {
                        if (a.step[e] < 1) continue;
                        // On the ground now and one thought ago: it has not moved, and something is under it.
                        if (steps[i][(size_t)e] >= 1 && length(a.now.foot[e] - feet[i][(size_t)e]) > 1e-4f) ++f.slid;
                        const float y = g.floor(a.now.foot[e].x, a.now.foot[e].z, a.now.foot[e].y);
                        if (std::fabs(y - a.now.foot[e].y) > .05f) { if (++f.hung < 6) std::printf("    %s %d foot %d at (%.2f %.2f %.2f) over %.2f, mood %d\n", kPlace[(int)s.place], site, e, a.now.foot[e].x, a.now.foot[e].y, a.now.foot[e].z, y, (int)a.mood); }
                        const float leg = (h.thigh[e >> 1] + h.shank[e >> 1]) * a.scale;
                        const Vec3 r = cross(a.now.up, a.now.ahead), hip = a.now.pos + a.now.up * (h.stand * a.scale * (e < 2 ? a.now.fore : a.now.hind) + h.hip[e >> 1].y * a.scale) + r * (h.hip[e >> 1].x * (e & 1 ? -a.scale : a.scale)) + a.now.ahead * (h.hip[e >> 1].z * a.scale);
                        if (length(hip - a.now.foot[e]) / leg > f.stretch) { f.stretch = length(hip - a.now.foot[e]) / leg; f.who = site; f.mood = (int)a.mood; }
                    }
            }
            if (s.place == AnimalPlace::Flock && lengthXZ(a.now.pos - s.at) > 45) ++f.far_;
        }
        was.clear(); feet.clear(); steps.clear(); mood.clear();
        for (const Animal& a : here->all) { was.push_back(a.now.pos); feet.push_back({ a.now.foot[0], a.now.foot[1], a.now.foot[2], a.now.foot[3] }); steps.push_back({ a.step[0], a.step[1], a.step[2], a.step[3] }); mood.push_back(a.mood); }
    }
    // Nothing has been wrong for a while: are they back where they feed?
    if (s.place == AnimalPlace::Flock && !night) { int off = 0; for (const auto& q : zoo.awake()) if (q->site == site) for (const Animal& a : q->all) off += !onGround(a) || lengthXZ(a.now.pos - s.at) > s.radius + 6; f.apart += off > 0; }
}

void places(CityAnimals& zoo) {
    int n[(int)AnimalPlace::Count] = {}, kinds[kAnimalKinds] = {}, roosts = 0, flocks = 0;
    for (const AnimalSite& s : zoo.sites()) { ++n[(int)s.place]; ++kinds[(int)s.kind]; if (s.place == AnimalPlace::Flock) { ++flocks; roosts += s.roosts.size() >= (size_t)s.count; } }
    std::printf("the places\n  %zu:", zoo.sites().size());
    for (int i = 0; i < (int)AnimalPlace::Count; ++i) std::printf(" %s %d", kPlace[i], n[i]);
    std::printf("; pigeons %d, gulls %d, sparrows %d, ducks %d; %d of %d flocks have ledges to sleep on\n", kinds[0], kinds[1], kinds[2], kinds[3], roosts, flocks);
    bool all = true;
    for (int i = 0; i < (int)AnimalPlace::Count; ++i) all = all && n[i] > 0;
    for (int i = 0; i < kAnimalKinds; ++i) all = all && kinds[i] > 0;
    check(all, "every kind has somewhere to be");
}

void lives(CityAnimals& zoo) {
    std::printf("a minute at every place: a walker, a runner and a car come by\n");
    Faults f;
    std::map<int, int> moods;
    zoo.most = 4;
    int lived = 0;
    for (size_t i = 0; i < zoo.sites().size(); ++i) {
        const AnimalPlace p = zoo.sites()[i].place;
        // Of the many alike, every third.
        if ((p == AnimalPlace::Ledge || p == AnimalPlace::Walk || p == AnimalPlace::Flock) && i % 3) continue;
        live(zoo, (int)i, 60, f, &moods);
        ++lived;
    }
    // And a night on the ledges, with a bang in the middle of it.
    for (size_t i = 0, n = 0; i < zoo.sites().size() && n < 25; ++i) {
        const AnimalSite& s = zoo.sites()[i];
        if (s.place != AnimalPlace::Flock || s.roosts.size() < (size_t)s.count) continue;
        ++n;
        live(zoo, (int)i, 60, f, &moods, true);
    }
    zoo.most = 14;
    std::printf("  %d places, %ld animal moments; moods:", lived, f.seen);
    for (const auto& m : moods) std::printf(" %d:%d", m.first, m.second);
    std::printf("\n");
    check(f.nan == 0, "nothing is nan, every place wakes", f.nan);
    check(f.wall == 0, "nobody is inside a wall", f.wall);
    check(f.air == 0, "who stands stands on something, nobody is under the floor", f.air);
    check(f.slid == 0, "a foot on the ground stays where it is", f.slid);
    check(f.hung == 0, "... and has something under it", f.hung);
    std::printf("  %.2f the longest leg: %s %d, mood %d\n", f.stretch, kPlace[(int)zoo.sites()[(size_t)f.who].place], f.who, f.mood);
    check(f.stretch < 1.6f, "no leg is pulled out of its joint", f.stretch);
    check(f.jump == 0, "nobody jumps from place to place", f.jump);
    check(f.far_ == 0, "no flock flies off for good", f.far_);
    check(f.apart <= lived / 20, "half a minute later the flocks feed again (but for a few on ledges)", f.apart);
    bool every = true;
    for (int m = 0; m < (int)AnimalMood::Count; ++m) if (m != (int)AnimalMood::Beg) every = every && moods.count(m);
    check(every, "every mood was seen");
}

int first(const CityAnimals& zoo, AnimalPlace p, AnimalKind k, int which = 0) {
    for (size_t i = 0; i < zoo.sites().size(); ++i) if (zoo.sites()[i].place == p && zoo.sites()[i].kind == k && which-- == 0) return (int)i;
    return -1;
}

void rates(CityAnimals& zoo) {
    std::printf("frames\n");
    std::vector<Vec3> ref;
    float worst = 0, still = 0;
    for (int fps : { 60, 15, 30, 144, 240, 60 }) {
        zoo.forget();
        zoo.init(town.city, town.net, town.tops, &town.d);
        const int site = first(zoo, AnimalPlace::Flock, AnimalKind::Pigeon);
        const AnimalSite& s = zoo.sites()[(size_t)site];
        AnimalFeed f;
        f.eye = s.at + Vec3(0, 2, 8); f.afoot = false;
        // Ends half way between two thoughts, so that rounding cannot cost one.
        const float T = 18.0f + .5f * CityAnimals::kThink;
        const int n = (int)std::ceil(T * (float)fps);
        for (int i = 0; i < n; ++i) { if (i == 6 * fps) zoo.alarm(s.at + Vec3(1, 0, 1), 30); f.seconds = (double)i / fps; zoo.update(f, i + 1 < n ? 1.0f / (float)fps : T - (float)(n - 1) / (float)fps); }
        std::vector<Vec3> at;
        for (const auto& g : zoo.awake()) for (const Animal& a : g->all) at.push_back(zoo.shown(a).pos);
        if (ref.empty()) { ref = at; continue; }
        float d = ref.size() == at.size() ? 0.0f : 1e6f;
        for (size_t i = 0; i < std::min(ref.size(), at.size()); ++i) d = std::max(d, length(ref[i] - at[i]));
        // An alarm at the same moment may fall a thought later: that much is allowed.
        if (fps == 60) still = d; else worst = std::max(worst, d);
        std::printf("  %d fps: %.4f m from 60 fps, %zu animals\n", fps, d, at.size());
    }
    check(still == 0, "the same again is the same", still);
    check(worst < .05f, "15 to 240 frames a second show the same", worst);
}

void deeds(CityAnimals& zoo) {
    std::printf("the player's part\n");
    zoo.forget();
    char text[128];
    {
        const AnimalSite& s = zoo.sites()[(size_t)first(zoo, AnimalPlace::Flock, AnimalKind::Pigeon)];
        AnimalFeed f;
        f.player = s.at + Vec3(0, 0, s.radius + 1.5f); f.eye = f.player + Vec3(0, 1.7f, 2);
        for (int i = 0; i < 30; ++i) zoo.update(f, 1 / 30.0f);
        check(zoo.offer(text, 128) && std::strstr(text, "crumbs"), "crumbs can be thrown to pigeons");
        f.press = true; zoo.update(f, 1 / 30.0f); f.press = false;
        for (int i = 0; i < 30 * 14; ++i) zoo.update(f, 1 / 30.0f);
        int near_ = 0, all = 0;
        for (const auto& g : zoo.awake()) if (&zoo.sites()[(size_t)g->site] == &s) for (const Animal& a : g->all) { ++all; near_ += lengthXZ(a.now.pos - g->crumbs) < 1.6f; }
        check(near_ * 10 >= all * 7 && zoo.fed() == 1, "... and most of them come", near_);
    }
    {
        const AnimalSite& s = zoo.sites()[(size_t)first(zoo, AnimalPlace::Stray, AnimalKind::Dog)];
        zoo.forget();
        AnimalFeed f;
        f.player = s.at + Vec3(30, 0, 0); f.eye = s.at + Vec3(0, 2, 4);
        zoo.update(f, 1 / 30.0f);
        auto dog = [&]() -> const Animal* { for (const auto& g : zoo.awake()) if (&zoo.sites()[(size_t)g->site] == &s) return &g->all[0]; return nullptr; };
        f.player = dog()->now.pos + Vec3(.9f, 0, 0);
        zoo.update(f, 1 / 30.0f);
        const bool offered = zoo.offer(text, 128) && std::strstr(text, "dog");
        f.press = true; zoo.update(f, 1 / 30.0f); f.press = false;
        check(offered && zoo.petted() == 1, "a stray can be petted");
        // Then it comes along the pavement.
        const Vec3 z(std::sin(s.yaw), 0, std::cos(s.yaw));
        const float dir = dot(dog()->now.pos - s.at, z) > 0 ? -1.0f : 1.0f;
        for (int i = 0; i < 30 * 12; ++i) { if (i > 120 && i < 300) { f.player = f.player + z * (dir * 1.4f / 30); f.playerVel = z * (dir * 1.4f); } else f.playerVel = Vec3(); f.eye = f.player + Vec3(0, 2, 0); zoo.update(f, 1 / 30.0f); }
        check(dog() && lengthXZ(dog()->now.pos - f.player) < 2.6f, "... and follows", dog() ? lengthXZ(dog()->now.pos - f.player) : -1);
        check(zoo.notice(text, 128), "... which the player is told");
    }
    const std::string kept = zoo.save();
    CityAnimals other;
    check(other.load(kept) && other.petted() == zoo.petted() && other.save() == kept && !other.load("animals 1 x") && !other.load(""), "it is kept in a save, and rubbish is refused");
}

void cost(CityAnimals& zoo) {
    std::printf("cost\n");
    NyAnimals all;
    double worst = 0, mean = 0, busy = 0;
    int n = 0, most = 0;
    std::vector<AnimalThreat> about;
    for (int i = 0; i < 60; ++i) about.push_back({ Vec3(-100 + (float)i, 0, 560 + (float)(i % 7)), Vec3(1, 0, 0), .35f, i % 3 == 0 });
    for (const Vec3& at : { Vec3(-112, 1.7f, 575), Vec3(-248, 1.7f, 560), Vec3(-60, 1.7f, 100), Vec3(2249, 1.7f, 214), Vec3(760, 2.9f, 0) }) {
        zoo.forget();
        AnimalFeed f;
        f.eye = f.player = at; f.about = about.data(); f.count = (int)about.size();
        double sum = 0;
        for (int i = 0; i < 600; ++i) {
            if (i == 200) zoo.alarm(at, 60);
            const double t = nowMs();
            f.seconds = i / 60.0; zoo.update(f, 1 / 60.0f); zoo.show(all, f.eye);
            const double d = nowMs() - t;
            if (i > 5) { sum += d; worst = std::max(worst, d); ++n; }
        }
        int count = 0;
        for (const auto& g : zoo.awake()) count += (int)g->all.size();
        most = std::max(most, count);
        busy = std::max(busy, sum / 594); mean += sum;
    }
    int draws = 0;
    for (const NyModel& m : all.models) draws += !m.at.empty();
    std::printf("  mean %.3f ms, busiest place %.3f, one frame at most %.3f; up to %d animals; %d draws at the last\n", mean / n, busy, worst, most, draws);
    check(busy < .4, "everything near costs less than 0.4 ms", busy);
}

void look(CityAnimals& zoo, int argc, char** argv) {
    int which = std::atoi(argv[3]), site = -1;
    for (size_t i = 0; i < zoo.sites().size(); ++i) if (!std::strcmp(kPlace[(int)zoo.sites()[i].place], argv[2]) && which-- == 0) site = (int)i;
    if (site < 0) return;
    const AnimalSite& s = zoo.sites()[(size_t)site];
    AnimalFeed f;
    f.eye = s.at + Vec3(0, s.at.y < -1 ? 1.6f : 2.0f, 5); f.player = s.at + Vec3(0, 0, 50); f.afoot = false; f.hour = s.place == AnimalPlace::Rats ? 23.0f : 12.0f;
    const float T = (float)std::atof(argv[4]);
    const bool scare = argc > 5 && !std::strcmp(argv[argc - 1], "scare");
    for (int i = 0; i < (int)(T * 30); ++i) { if (scare && i == (int)(T * 30) - 45) zoo.alarm(s.at + Vec3(2, 0, 2), 30); f.seconds = i / 30.0; zoo.update(f, 1 / 30.0f); }
    Vec3 mid;
    int n = 0;
    for (const auto& g : zoo.awake()) if (g->site == site) for (const Animal& a : g->all) if (a.shown) { mid = mid + a.now.pos; ++n; }
    mid = n ? mid * (1.0f / (float)n) : s.at;
    Vec3 eye = mid + Vec3(3.5f, 2.2f, 5.0f), at = mid + Vec3(0, .3f, 0);
    if (argc > 6 && !std::strcmp(argv[5], "close")) { const float k = (float)std::atof(argv[6]); eye = mid + Vec3(.6f, .45f, .75f) * k; at = mid; }
    if (argc > 10) { eye = s.at + Vec3((float)std::atof(argv[5]), (float)std::atof(argv[6]), (float)std::atof(argv[7])); at = s.at + Vec3((float)std::atof(argv[8]), (float)std::atof(argv[9]), (float)std::atof(argv[10])); }
    std::vector<NyPart> parts;
    town.around(parts, s.at, s.place == AnimalPlace::Tower ? 400.0f : 70.0f);
    NyAnimals all;
    zoo.show(all, eye);
    NyPart q;
    for (const NyModel& m : all.models) for (const Mat4& t : m.at) nykit::append(q, m.part, t);
    for (int t : s.trees)
        for (float y = 0; y < zoo.trees()[(size_t)t].height * .5f; y += .4f) { float r0, r1; const Vec3 a = zoo.trunkAt(t, y, r0), b = zoo.trunkAt(t, y + .4f, r1); nymesh::rod(q.of(NySkin::Wood), a, b, r0, r1, Vec3(.30f, .22f, .15f), 12); }
    static FolkMesh mesh;
    static NyEventThings things;
    if (mesh.load("assets/character/ped_man/resident.mesh"))
        for (const EventPerson& p : zoo.people()) { FolkPose pose; std::vector<EventPiece> held; eventPose(p, f.seconds, pose, held); mesh.draw(q, pose, matFromQuatPos(Quat::rotY(p.yaw), p.pos), Vec3(.2f, .3f, .4f)); }
    parts.push_back(std::move(q));
    char file[64];
    std::snprintf(file, 64, "build_ny/ev/zoo_%s_%s.bmp", argv[2], argv[3]);
    nyPicture(parts, eye, at, 50.0f, file);
    std::printf("%s %d at (%.1f %.2f %.1f), %d animals\n", argv[2], site, s.at.x, s.at.y, s.at.z, n);
}
}

int main(int argc, char** argv) {
    const double t0 = nowMs();
    town.build();
    const double t1 = nowMs();
    CityAnimals zoo;
    zoo.init(town.city, town.net, town.tops, &town.d);
    std::printf("town %.0f ms, animals %.0f ms\n", t1 - t0, nowMs() - t1);
    if (argc > 4 && !std::strcmp(argv[1], "look")) { look(zoo, argc, argv); return 0; }
    if (argc > 1) { int i = 0; for (const AnimalSite& s : zoo.sites()) std::printf("%d %s kind %d (%.1f %.2f %.1f) n %d roosts %zu air %.1f\n", i++, kPlace[(int)s.place], (int)s.kind, s.at.x, s.at.y, s.at.z, s.count, s.roosts.size(), s.turn); return 0; }
    places(zoo);
    lives(zoo);
    rates(zoo);
    deeds(zoo);
    cost(zoo);
    std::printf("%d failed, %.1f s\n", failed, (nowMs() - t0) / 1000);
    return failed != 0;
}
