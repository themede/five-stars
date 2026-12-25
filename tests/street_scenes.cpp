// street_scenes.cpp - the small scenes on the pavements: where they are, whether one can
// still get past them, whether their people stand on the ground and not in each other, when
// they are on, what they do about a shot, and what all of it costs.
//   bash build_ny/scenes/go.sh street_scenes [look [kind] | town x z hour day]
#include "city_events_town.h"
#include "../src/game/StreetScenesStage.h"
#include <map>
using namespace pm;

static int g_checks = 0, g_failed = 0;
static void check(bool ok, const char* what, const std::string& got = "") {
    ++g_checks;
    if (!ok) ++g_failed;
    std::printf("%s %s%s%s\n", ok ? "  ok  " : " FAIL ", what, got.empty() ? "" : "  -> ", got.c_str());
}
template <class... A> static std::string fmt(const char* f, A... a) { char b[400]; std::snprintf(b, sizeof b, f, a...); return b; }
static const SceneInfo& info(int k) { return sceneInfo((SceneKind)k); }

// A moment when this kind is on: the middle of its hours and of its season, dry or wet as it likes.
static SceneFeed feedFor(SceneKind k) {
    const SceneInfo& i = sceneInfo(k);
    SceneFeed f;
    float till = i.to;
    if (till < i.from) till += 24;
    f.hour = std::fmod(i.from + .45f * (till - i.from), 24.0f);
    int last = i.yearTo;
    if (last < i.yearFrom) last += 365;
    f.day = (i.yearFrom + last) / 2;
    while (!(i.days >> (f.day % 7) & 1)) ++f.day;
    f.rain = i.sky == SceneSky::Rain ? .7f : 0.0f;
    f.wind = Vec3(1.5f, 0, .5f);
    f.seconds = 5000;
    f.afoot = false;
    return f;
}
static void watch(SceneFeed& f, const SceneSite& s, const Vec3& eye, const Vec3& to) { f.eye = s.p(eye.x, eye.y, eye.z); f.fwd = normalize(s.p(to.x, to.y, to.z) - f.eye); f.player = f.eye; f.player.y = 0; }

static int bestSite(const StreetScenes& c, SceneKind k) {
    int best = -1; float score = -1e9f;
    for (size_t i = 0; i < c.sites().size(); ++i) {
        const SceneSite& s = c.sites()[i];
        if (!StreetScenes::fits(s, k) || s.left < 8 || s.right < 8) continue;
        const float v = -std::fabs(s.half * 2 - sceneInfo(k).len) + (float)sceneInfo(k).taste[s.taste] * .4f - (s.at.x > 1500 ? 1.0f : 0.0f);
        if (v > score) { score = v; best = (int)i; }
    }
    return best;
}

struct Painter {
    FolkMesh man, woman;
    FolkProps props;
    NyScenesThings things;
    bool ok = false;
    Painter() { ok = man.load("assets/character/ped_man/resident.mesh") && woman.load("assets/character/ped_woman/resident.mesh"); }
    void paint(NyPart& out, const StreetScenes& c, double seconds) const {
        for (const ScenePiece& p : c.things()) FolkMesh::append(out, things.models[(size_t)p.what].part, p.at);
        std::vector<SceneHeld> held;
        FolkPose pose;
        for (const auto& w : c.shows()) for (const auto* all : { &w->cast, &w->gone }) for (const SceneActor& a : *all) {
            if (!a.here) continue;
            const Mat4 at = matFromQuatPos(Quat::rotY(a.yaw), a.pos);
            scenePose(a, c.sites()[(size_t)w->site], seconds, pose, held);
            static const Vec3 shirts[8] = { { .46f, .13f, .10f }, { .12f, .22f, .38f }, { .46f, .44f, .40f }, { .10f, .27f, .17f }, { .44f, .33f, .11f }, { .28f, .15f, .30f }, { .10f, .11f, .13f }, { .20f, .33f, .36f } };
            (a.seed >> 3 & 1 ? woman : man).draw(out, pose, at, shirts[folk::mix(a.seed, 5) & 7]);
            woman.things(out, pose, at, props);
            for (const SceneHeld& h : held) FolkMesh::append(out, things.models[(size_t)h.what].part, h.at * at);
        }
    }
    // The pavement and what is behind it, plainly.
    static NyPart set(const SceneSite& s) {
        NyPart g;
        const Mat4 at = matFromQuatPos(Quat::rotY(s.yaw), s.at);
        NyPart l;
        nymesh::box(l.of(NySkin::Pavement), Vec3(0, -.03f, 4.0f), Vec3(14, .03f, 4.0f), Vec3(.36f, .36f, .35f));
        nymesh::box(l.of(NySkin::Asphalt), Vec3(0, -.18f, -5.0f), Vec3(14, .03f, 5.0f), Vec3(.12f, .12f, .13f));
        // The free ground and the way past it.
        for (float x : { -s.half, s.half }) nymesh::box(l.of(NySkin::Pavement), Vec3(x, .002f, .5f * s.deep), Vec3(.015f, .002f, .5f * s.deep), Vec3(.6f, .5f, .1f));
        for (float z : { s.deep, s.deep + 1.5f }) nymesh::box(l.of(NySkin::Pavement), Vec3(0, .002f, z), Vec3(s.half, .002f, .015f), Vec3(.6f, .5f, .1f));
        if (s.anchor != SceneKerb) { nymesh::box(l.of(NySkin::Brick), Vec3(0, 3.5f, -.2f), Vec3(14, 3.5f, .2f), Vec3(.42f, .30f, .24f)); if (s.anchor == SceneDoor) nymesh::box(l.of(NySkin::Wood), Vec3(0, 1.45f, .01f), Vec3(1.24f, 1.45f, .02f), Vec3(.14f, .10f, .08f)); }
        FolkMesh::append(g, l, at);
        return g;
    }
};

static void play(StreetScenes& c, SceneFeed& f, float seconds, float dt = 1 / 30.0f) { for (float t = 0; t < seconds; t += dt) { f.seconds += dt; c.update(f, dt); } }

// One show alone: nothing else wakes up while it is looked at.
static SceneShow* alone(StreetScenes& c, int site, SceneKind k, SceneFeed& f, float warm) {
    c.most = 0; c.clear();
    c.update(f, .001f);
    c.force(site, k, f, warm);
    c.update(f, 1 / 30.0f);
    return c.shows().empty() ? nullptr : c.shows()[0].get();
}

static int look(StreetScenes& c, int only) {
    Painter p;
    if (!p.ok) { std::printf("no resident meshes\n"); return 1; }
    for (int k = 0; k < kSceneKinds; ++k) {
        if (only >= 0 && k != only) continue;
        const int site = bestSite(c, (SceneKind)k);
        if (site < 0) { std::printf("%d %s: no site\n", k, info(k).name); continue; }
        const SceneSite& s = c.sites()[(size_t)site];
        SceneFeed f = feedFor((SceneKind)k);
        const float w = std::max(.5f * info(k).len, 2.2f);
        const bool high = (SceneKind)k == SceneKind::Cradle;
        const Vec3 eye(.35f * w, 2.0f, high ? 14.0f : 3.3f + 1.15f * w), to(0, high ? 6.0f : .95f, .7f);
        watch(f, s, eye, to);
        for (int shot = 0; shot < (only >= 0 ? 6 : 1); ++shot) {
            if (!shot) alone(c, site, (SceneKind)k, f, 26); 
            play(c, f, shot ? 4.0f : 2.0f);
            NyPart part = Painter::set(s);
            p.paint(part, c, f.seconds);
            const std::string file = only >= 0 ? fmt("build_ny/scenes/k%02d_%d.bmp", k, shot) : fmt("build_ny/scenes/k%02d.bmp", k);
            nyPicture({ part }, f.eye, s.p(to.x, to.y, to.z), 46, file.c_str());
        }
        std::printf("%d %s\n", k, info(k).name);
    }
    return 0;
}

int main(int argc, char** argv) {
    static Town town;
    double t0 = nowMs();
    town.build();
    const double built = nowMs() - t0;
    StreetScenes c;
    t0 = nowMs();
    c.init(town.city, town.net, &town.d);
    const double survey = nowMs() - t0;
    std::printf("town %.0f ms, survey %.0f ms, %zu places\n", built, survey, c.sites().size());
    if (argc > 1 && !std::strcmp(argv[1], "look")) return look(c, argc > 2 ? std::atoi(argv[2]) : -1);
    if (argc > 5 && !std::strcmp(argv[1], "town")) {
        // From eye level in the real street: x z hour day yaw.
        Painter p;
        SceneFeed f;
        f.eye = Vec3((float)std::atof(argv[2]), 1.8f, (float)std::atof(argv[3])); f.hour = (float)std::atof(argv[4]); f.day = std::atoi(argv[5]);
        const float yaw = argc > 6 ? (float)std::atof(argv[6]) : 0;
        f.fwd = Vec3(std::sin(yaw), 0, std::cos(yaw)); f.player = f.eye; f.player.y = 0; f.afoot = false;
        play(c, f, 4);
        std::vector<NyPart> parts;
        town.around(parts, f.eye, 70);
        NyPart own;
        p.paint(own, c, f.seconds);
        parts.push_back(own);
        for (const auto& w : c.shows()) { const Vec3 at = c.sites()[(size_t)w->site].at; std::printf("  %s at %.1f %.1f\n", info((int)w->kind).name, at.x, at.z); }
        nyPicture(parts, f.eye, f.eye + f.fwd * 10 - Vec3(0, .6f, 0), 62, "build_ny/scenes/town.bmp");
        return 0;
    }

    // ---- places -------------------------------------------------------------------
    int anchors[5] = {}, blocked = 0, atDoor = 0, narrow = 0, close = 0;
    for (const SceneSite& s : c.sites()) {
        ++anchors[s.anchor];
        bool bad = false;
        for (float x = -s.half + .2f; x <= s.half - .19f; x += .4f) for (float z = .45f; z <= s.deep + 1.45f; z += .3f) {
            const Vec3 p = s.p(x, 0, z);
            float top;
            for (float y : { .4f, 1.1f, 1.7f }) bad |= town.tops.wallBetween(p.x, p.z, p.x, p.z, y);
            bad |= town.tops.noGround(p.x, p.z, 0) || (town.tops.below(p.x, p.z, .45f, top) && top > .1f);
        }
        blocked += bad;
        narrow += s.deep + 1.5f > (s.anchor == SceneKerb ? s.wall : s.wall + .01f) + .1f;
    }
    for (const NyBlock* b : town.city.allBlocks()) for (const CityFacade& f : b->facades) {
        if (f.upper || f.kind != CityFacade::Tower) continue;
        const Vec3 d = f.center + f.out * (std::fabs(f.out.x) > .5f ? f.half.x : f.half.z);
        for (const SceneSite& s : c.sites()) if (s.anchor == SceneWall && lengthXZ(s.at - d) < 12) { const Vec3 l = s.local(Vec3(d.x, 0, d.z)); atDoor += std::fabs(l.z) < .5f && std::fabs(l.x) < s.half + 1.3f; }
    }
    for (size_t i = 0; i < c.sites().size(); ++i) for (size_t k = i + 1; k < c.sites().size(); ++k) {
        const SceneSite &a = c.sites()[i], &b = c.sites()[k];
        if (lengthXZ(a.at - b.at) > 12) continue;
        for (float x : { -a.half, 0.0f, a.half }) for (float z : { .1f, a.deep }) { const Vec3 l = b.local(a.p(x, 0, z)); if (std::fabs(l.x) < b.half && l.z > 0 && l.z < b.deep) { ++close; x = 99; break; } }
    }
    check(c.sites().size() > 600, "places all over both boroughs", fmt("%zu: %d at walls, %d at kerbs, %d at doors", c.sites().size(), anchors[1], anchors[2], anchors[4]));
    check(!blocked, "nothing solid on them or on the way past them", fmt("%d bad", blocked));
    check(!narrow, "a metre and a half left to walk by", fmt("%d too narrow", narrow));
    check(!atDoor, "no scene of a wall stands before a front door", fmt("%d", atDoor));
    check(!close, "no two lie on each other", fmt("%d", close));
    int homeless = 0;
    std::string who;
    for (int k = 0; k < kSceneKinds; ++k) { int n = 0; for (const SceneSite& s : c.sites()) n += StreetScenes::fits(s, (SceneKind)k) && info(k).taste[s.taste]; if (n < 8) { ++homeless; who += fmt("%s %d; ", info(k).name, n); } }
    check(!homeless, "every scene has places to be", who);

    // ---- what is on, when -------------------------------------------------------------
    auto bill = [&](int day, float hour, float rain) { std::map<int, int> n; for (const SceneSite& s : c.sites()) { const auto b = c.billFor(s, day, hour, rain); if (!b.empty()) ++n[(int)b[0]]; } return n; };
    auto total = [](const std::map<int, int>& n) { int t = 0; for (const auto& a : n) t += a.second; return t; };
    auto has = [](const std::map<int, int>& n, SceneKind k) { const auto i = n.find((int)k); return i == n.end() ? 0 : i->second; };
    const auto noon = bill(190, 13, 0), night = bill(190, 3.5f, 0), dawn = bill(190, 7.2f, 0), evening = bill(190, 20.0f, 0), wet = bill(190, 13, .8f), december = bill(345, 15, 0), friday = bill(193, 23.5f, 0), saturday = bill(194, 11, 0);
    check(total(noon) > total(night) * 3, "noon is busier than half past three", fmt("%d against %d of %zu", total(noon), total(night), c.sites().size()));
    check(noon.size() >= 30, "dozens of kinds at one hour", fmt("%zu", noon.size()));
    check(has(dawn, SceneKind::ShutterUp) && !has(noon, SceneKind::ShutterUp) && has(evening, SceneKind::ShutterDown), "shutters go up at seven and down at eight", fmt("%d, %d, %d", has(dawn, SceneKind::ShutterUp), has(noon, SceneKind::ShutterUp), has(evening, SceneKind::ShutterDown)));
    check(has(wet, SceneKind::AwningHuddle) && has(wet, SceneKind::Umbrellas) && !has(noon, SceneKind::AwningHuddle) && !has(wet, SceneKind::Breakers), "rain brings awnings and umbrellas and sends the dancers home", fmt("%d, %d", has(wet, SceneKind::AwningHuddle), has(wet, SceneKind::Umbrellas)));
    check(has(december, SceneKind::Firs) && has(december, SceneKind::FirCarriers) && !has(noon, SceneKind::Firs) && has(noon, SceneKind::HydrantOpen) && !has(december, SceneKind::HydrantOpen), "firs in December, the hydrant in July", fmt("%d, %d", has(december, SceneKind::Firs), has(noon, SceneKind::HydrantOpen)));
    check(has(friday, SceneKind::ClubQueue) && !has(bill(190, 23.5f, 0), SceneKind::ClubQueue), "clubs from Friday to Sunday only", fmt("%d", has(friday, SceneKind::ClubQueue)));
    check(!has(saturday, SceneKind::School) && has(bill(260, 11, 0), SceneKind::School), "no school class on a Saturday");
    // How far one walks between two of them on an avenue at noon.
    { int n = 0; float metres = 0; const int week = 191; for (const SceneSite& s : c.sites()) if (std::fabs(s.at.x + 60) < 20 && std::fabs(s.fwd().x) > .9f && s.at.z > -500 && s.at.z < 300) n += !c.billFor(s, week, 13, 0).empty(); metres = 2 * 800.0f / (float)std::max(n, 1); check(metres > 20 && metres < 41, "one every few dozen metres of a busy pavement, corners and all", fmt("%d in 1600 m of the park avenue: one in %.0f m", n, metres)); }

    // ---- every scene played ----------------------------------------------------------------
    int inBox = 0, inEach = 0, inWay = 0, inWall = 0, slid = 0, odd = 0, silent = 0, still = 0, wrongCast = 0;
    float worst = 0;
    std::string boxWho, eachWho, wayWho, wallWho, slideWho, oddWho, castWho, quiet;
    std::map<int, std::string> once;
    auto note = [&](std::string& to, int k, int& n, const std::string& extra) { ++n; const std::string key = to + "#"; if (to.find(info(k).name) == std::string::npos && to.size() < 330) to += fmt("%s (%s); ", info(k).name, extra.c_str()); };
    std::vector<int> used((size_t)kScenePoses, 0);
    for (int k = 0; k < kSceneKinds; ++k) {
        const int site = bestSite(c, (SceneKind)k);
        if (site < 0) continue;
        const SceneSite& s = c.sites()[(size_t)site];
        SceneFeed f = feedFor((SceneKind)k);
        watch(f, s, Vec3(1.5f, 1.7f, s.deep + 6), Vec3(0, 1, .7f));
        SceneShow* w = alone(c, site, (SceneKind)k, f, 26);
        if (!w) { note(oddWho, k, odd, "did not open"); continue; }
        struct Track { Vec3 at; bool on = false; float heel = .19f; };
        std::map<uint32_t, Track> feet;
        const bool ends = (SceneKind)k == SceneKind::ShutterDown;
        int said = 0; float moved = 0;
        const int most = (int)w->cast.size();
        if (most > info(k).cast + 1) note(castWho, k, wrongCast, fmt("%d", most));
        FolkPose pose;
        std::vector<SceneHeld> held;
        for (int step = 0; step < 60 * 60; ++step) {
            // Half of the time he looks the other way: that is when people come.
            if (step % 600 == 0) f.fwd = f.fwd * -1.0f;
            f.seconds += 1 / 60.0;
            c.update(f, 1 / 60.0f);
            if (c.shows().empty()) break;
            w = c.shows()[0].get();
            said += (int)c.words().size();
            for (const std::vector<SceneActor>* all : { &w->cast, &w->gone }) for (const SceneActor& a : *all) {
                if (!a.here) continue;
                const Vec3 l = s.local(a.pos);
                const bool mine = all == &w->cast;
                moved += a.speed / 60;
                used[(size_t)a.posed] = 1;
                if (step % 6 == 0) {
                    const bool on = a.stuck_ || folkSits(a.act) || a.pose >= ScenePose::ShineShoes || a.pos.y > .1f;
                    if (!on && a.settle > .9f) for (const auto& b : w->boxes) if (std::fabs(l.x - b.x) < b.hx + .10f && std::fabs(l.z - b.z) < b.hz + .10f) { note(boxWho, k, inBox, fmt("%d at %.2f %.2f", (int)(&a - all->data()), l.x, l.z)); break; }
                    if (mine && a.settle > .9f && l.z > s.deep + .28f && lengthXZ(a.dodge) < .05f && std::fabs(l.x) < s.half + .3f) note(wayWho, k, inWay, fmt("%d at %.2f of %.2f", (int)(&a - all->data()), l.z, s.deep));
                    if (l.z < (s.anchor == SceneKerb ? .12f : .16f) && a.pos.y < 1) note(wallWho, k, inWall, fmt("%d at %.2f", (int)(&a - all->data()), l.z));
                    if (mine && a.settle > .9f) for (const SceneActor& b : *all) if (&b > &a && b.here && b.settle > .9f && std::fabs(a.pos.y - b.pos.y) < .5f && a.pose != ScenePose::Hug && b.pose != ScenePose::Hug && lengthXZ(a.pos - b.pos) < .36f * std::min(1.0f, .15f + .5f * (a.scale + b.scale))) note(eachWho, k, inEach, fmt("%d and %d %.2f", (int)(&a - all->data()), (int)(&b - all->data()), lengthXZ(a.pos - b.pos)));
                }
                for (int side = 0; side < 2 && !a.stuck_; ++side) {
                    Vec3 p;
                    Track& q = feet[a.seed * 2 + (uint32_t)side];
                    const bool down = sceneFoot(a, side, p);
                    if (down && q.on && a.settle < .5f) { const float d = lengthXZ(p - q.at); const bool rolls = std::fabs(d - q.heel * a.scale) < .025f;           // from the heel on to the ball: another point, the same foot
                        if (d > .02f && d < .5f && !rolls) note(slideWho, k, slid, fmt("%d %.2f %s", (int)(&a - all->data()), d, a.runs > 0 ? "ran" : "")); if (d < .5f && !rolls) worst = std::max(worst, d); }
                    q.at = p; q.on = down;
                }
                if (step % 12 == 0) {
                    scenePose(a, s, f.seconds, pose, held);
                    float low = 9, far_ = 0; int which = 0;
                    for (int j = 0; j < 40 && j < (int)pose.pose.worldPos.size(); ++j) { const Vec3 p = pose.pose.worldPos[(size_t)j]; if (!(p.y > -50 && p.y < 50)) low = -99; low = std::min(low, p.y); if (length(p) > far_) { far_ = length(p); which = j; } }
                    if (low < -.07f || far_ > 3.2f + a.level / a.scale) note(oddWho, k, odd, fmt("pose %d: lowest joint %.2f, furthest %.2f joint %d at %.2f %.2f %.2f scale %.2f", (int)a.posed, low, far_, which, pose.pose.worldPos[(size_t)which].x, pose.pose.worldPos[(size_t)which].y, pose.pose.worldPos[(size_t)which].z, a.scale));
                }
            }
        }
        if (!said) { ++silent; quiet += std::string(info(k).name) + "; "; }
        still += moved < .05f && !ends;
    }
    check(!odd, "every body is whole and over the ground", oddWho);
    check(!inBox, "nobody stands in what the scene brought", fmt("%d: ", inBox) + boxWho);
    check(!inEach, "nor in each other", fmt("%d: ", inEach) + eachWho);
    check(!inWall, "nor in a wall, nor in the road", fmt("%d: ", inWall) + wallWho);
    check(!inWay, "nobody stands on the way past", fmt("%d: ", inWay) + wayWho);
    check(!slid, "feet on the ground stay where they are", fmt("%d, worst %.3f m a frame: ", slid, worst) + slideWho);
    check(!wrongCast, "no more people than the table says", castWho);
    check(silent <= 1, "in every scene somebody says something", quiet);
    { int n = 0; std::string un; for (int i = 0; i < kScenePoses; ++i) if (!used[(size_t)i]) { ++n; un += fmt("%d ", i); } check(n <= 6, "the poses are used", fmt("%d not seen: ", n) + un); }

    // ---- a queue ------------------------------------------------------------------------------
    {
        const int site = bestSite(c, SceneKind::HotDogs);
        const SceneSite& s = c.sites()[(size_t)site];
        SceneFeed f = feedFor(SceneKind::HotDogs);
        watch(f, s, Vec3(0, 1.7f, 8), Vec3(0, 1, .7f));
        f.fwd = f.fwd * -1.0f;                                       // his back to it: people may come
        SceneShow* w = alone(c, site, SceneKind::HotDogs, f, 30);
        const float was = w->value[3];
        int ate = 0, most = 0, went = 0;
        for (int i = 0; i < 60 * 120; ++i) { f.seconds += 1 / 60.0; c.update(f, 1 / 60.0f); w = c.shows()[0].get(); int e = 0, q = 0; for (const SceneActor& a : w->cast) { e += a.here && a.posed == ScenePose::Eat && a.settle > .9f; q += a.here && a.step == 0; } ate = std::max(ate, e); most = std::max(most, q); went = std::max(went, (int)w->gone.size()); }
        check(w->value[3] - was >= 4 && ate >= 2 && went >= 1, "the queue moves up: served, eaten beside it, gone, others come", fmt("%.0f came in two minutes, up to %d ate at once, up to %d stood in line", w->value[3] - was, ate, most));
        // Somebody runs right through it.
        f.afoot = true;
        SceneActor* front = nullptr;
        for (int i = 0; i < 30 && !front; ++i) { play(c, f, .5f); w = c.shows()[0].get(); for (SceneActor& a : w->cast) if (a.here && a.step == 0 && &a != &w->cast[0] && a.settle > .9f) front = &a; }
        if (front) {
            const Vec3 at = front->pos, along = s.fwd() * -1.0f;
            const size_t who_ = (size_t)(front - w->cast.data());
            float closest = 9;
            f.player = at - along * 4.0f; f.playerVel = along * 5.0f;
            for (int i = 0; i < 48; ++i) { f.seconds += 1 / 60.0; f.player = f.player + f.playerVel * (1 / 60.0f); c.update(f, 1 / 60.0f); closest = std::min(closest, lengthXZ(c.shows()[0]->cast[who_].pos - f.player)); }
            check(closest > .38f, "whoever is run at steps aside", fmt("closest %.2f m", closest));
        } else check(false, "somebody to run at");
        // A shot.
        f.player = s.p(0, 0, 9); f.playerVel = Vec3();
        play(c, f, 3);
        const int there = c.people();
        if (dot(f.fwd, s.at - f.eye) < 0) f.fwd = f.fwd * -1.0f;
        f.danger = s.p(6, 1, 3); f.alarm = 1;
        c.update(f, 1 / 60.0f);
        f.alarm = 0;
        float fast = 0; int low = 0;
        for (int i = 0; i < 60 * 6; ++i) { f.seconds += 1 / 60.0; c.update(f, 1 / 60.0f); if (c.shows().empty()) break; for (const SceneActor& a : c.shows()[0]->gone) { fast = std::max(fast, a.speed); low += a.posed == ScenePose::Duck || a.posed == ScenePose::Cower; } }
        float nearest = 1e9f; int left = 0;
        if (!c.shows().empty()) for (const SceneActor& a : c.shows()[0]->gone) { nearest = std::min(nearest, lengthXZ(a.pos - s.at)); ++left; }
        check(fast > 3.0f && low > 0, "at a shot they duck and run", fmt("%d people, %.1f m/s, nearest %.1f m from the cart six seconds later, %d still about", there, fast, nearest, left));
        f.fwd = f.fwd * (dot(f.fwd, s.at - f.eye) > 0 ? -1.0f : 1.0f);
        play(c, f, 6);
        check(c.shows().empty(), "and the place is empty once nobody looks");
    }
    {
        SceneFeed f;
        f.hour = 13; f.day = 191; f.eye = Vec3(-46, 1.7f, -300); f.fwd = Vec3(0, 0, 1); f.afoot = false;
        c.clear(); c.most = 18; c.refill();
        play(c, f, 2);
        const size_t before = c.shows().size();
        f.taken.push_back({ f.eye, 90 });
        play(c, f, 1);
        for (float side = 0; side < 60; side += 1) { f.fwd = f.fwd * -1.0f; f.eye.y = 60; play(c, f, 1, .1f); }
        check(before > 6 && c.shows().empty(), "where a fair is on there is none of it", fmt("%zu, then %zu", before, c.shows().size()));
    }
    // ---- a player takes part ------------------------------------------------------------------------
    {
        int offers = 0, paid = 0;
        for (int k = 0; k < kSceneKinds; ++k) {
            const int site = bestSite(c, (SceneKind)k);
            if (site < 0) continue;
            const SceneSite& s = c.sites()[(size_t)site];
            SceneFeed f = feedFor((SceneKind)k);
            f.afoot = true;
            watch(f, s, Vec3(0, 1.7f, s.deep + 1.2f), Vec3(0, 1, 0));
            alone(c, site, (SceneKind)k, f, 20);
            for (int i = 0; i < 40 && c.offers().empty(); ++i) play(c, f, 1, 1 / 20.0f);
            if (c.offers().empty()) continue;
            ++offers;
            const SceneOffer o = c.offers()[0];
            const SceneOffer* near_ = c.offerAt(o.pos);
            const SceneGive g = c.use(o.id);
            const bool right = near_ && near_->radius > 0 && g.cash == o.cash && g.say[0] && c.use(o.id).say[0] == 0;
            play(c, f, .5f);
            bool again = false;
            for (const SceneOffer& q : c.offers()) again |= q.id == o.id;
            paid += right && !again;
        }
        check(offers > 45 && paid == offers, "one can take part, once at a time", fmt("%d scenes of %d have an offer, %d work", offers, kSceneKinds, paid));
    }

    // ---- walking down an avenue ---------------------------------------------------------------------
    {
        c.clear(); c.most = 18;
        SceneFeed f;
        f.hour = 13; f.day = 191; f.seconds = 9000; f.eye = Vec3(-46, 1.7f, -420); f.fwd = Vec3(0, 0, 1); f.afoot = true;
        c.refill();
        double all = 0, worstMs = 0, poses = 0; int n = 0, popped = 0, bodies = 0, over = 0; size_t shows = 0, things = 0;
        std::map<uint32_t, int> seen;
        std::vector<SceneHeld> held;
        FolkPose pose;
        std::map<int, int> kinds;
        for (int i = 0; i < 60 * 240; ++i) {
            f.seconds += 1 / 60.0; f.eye.z += 2.2f / 60; f.player = Vec3(f.eye.x, 0, f.eye.z); f.playerVel = Vec3(0, 0, 2.2f);
            if (f.eye.z > 380) f.eye.z = -420;
            t0 = nowMs();
            c.update(f, 1 / 60.0f);
            const double ms = nowMs() - t0;
            const bool jump = i == 0 || std::fabs(f.eye.z + 420) < 1;
            if (!jump) { all += ms; ++n; worstMs = std::max(worstMs, ms); over += ms > 1.0; }
            shows += c.shows().size(); things += c.things().size();
            for (const auto& w : c.shows()) kinds[(int)w->kind] = 1;
            // Whoever is seen near by has to have been there before.
            if (i % 2 == 0) {
                std::map<uint32_t, int> now;
                for (const auto& w : c.shows()) for (const auto* v : { &w->cast, &w->gone }) for (const SceneActor& a : *v) if (a.here) {
                    now[a.seed] = 1;
                    const Vec3 d = a.pos - f.eye;
                    const float away = length(d);
                    if (!jump && i > 4 && !seen.count(a.seed) && !((w->kind == SceneKind::Movers || w->kind == SceneKind::Parcels) && lengthXZ(a.pos - c.sites()[(size_t)w->site].at) < .8f) && away < c.farOff - 2 && dot(d, f.fwd) > away * .62f) { ++popped; std::printf("  %s: %d of %d at %.1f m, %.0f s old\n", info((int)w->kind).name, (int)(&a - v->data()), (int)v->size(), away, w->t); }
                }
                seen = now;
            }
            if (i % 10 == 0) {
                t0 = nowMs();
                for (const auto& w : c.shows()) for (const auto* v : { &w->cast, &w->gone }) for (const SceneActor& a : *v) {
                    const Vec3 d = a.pos - f.eye;
                    const float away = length(d);
                    if (!a.here || away > 60 || (dot(d, f.fwd) < away * .45f && away > 13)) continue;
                    scenePose(a, c.sites()[(size_t)w->site], f.seconds, pose, held);
                    ++bodies;
                }
                poses += nowMs() - t0;
            }
        }
        const double mean = all / n, posed = poses / (n / 10.0);
        std::printf("  %.1f shows awake, %.0f things, %.1f bodies in the picture\n", (double)shows / n, (double)things / n, bodies / (n / 10.0));
        check(mean + posed < .30, "under 0.3 ms a frame", fmt("update %.3f ms (worst %.2f, over 1 ms in %d of %d frames), poses of who is seen %.3f ms", mean, worstMs, over, n, posed));
        check(popped == 0, "nobody appears before one's eyes", fmt("%d", popped));
        check(kinds.size() >= 12, "a walk of four minutes meets many kinds", fmt("%zu", kinds.size()));
    }
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
