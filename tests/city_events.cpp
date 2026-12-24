// city_events.cpp - a year of events: no two in one place, the roads given back, everything
// standing on something, every player's part done by a bot, and pictures of any of it.
//   bash build_ny/part.sh city_events src/game/CityEvents*.cpp (without CityEventsDraw.cpp) src/world/NyEventThings*.cpp + the district + Folk
//   build_ny/city_events.exe                     the checks
//   build_ny/city_events.exe look <kind> <site> <hours into the run> [street|above|<name>]
#include "city_events_town.h"
#include "../src/game/CityEventsStage.h"
#include <map>
#include <set>
using namespace pm;

namespace {
int failed = 0;
bool g_room = false;
void check(bool ok, const char* what, double got = -1e9) {
    if (got > -1e8) std::printf("  %s  %-66s %.3f\n", ok ? "ok  " : "FAIL", what, got); else std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", what);
    failed += !ok;
}
Town town;
CityEvents events;
EventGround ground;

bool good(const Vec3& v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }
bool good(const Mat4& m) { for (int i = 0; i < 4; ++i) for (int k = 0; k < 3; ++k) if (!std::isfinite(m.m[i][k])) return false; return true; }

EventPlan planAt(int site, float run) {
    EventPlan p;
    p.kind = events.sites()[(size_t)site].kind; p.site = site; p.seed = 77u + (uint32_t)site; p.number = 5;
    const EventInfo& i = cityEventInfo(p.kind);
    p.run = run; p.build = run - i.hours[1]; p.from = p.build - i.hours[0]; p.clear = run + i.hours[2]; p.over = p.clear + i.hours[3];
    return p;
}
EventFeed feedAt(const EventPlan& p, float hour, const Vec3& eye) {
    EventFeed f;
    f.hour = hour; f.seconds = 5000.0 + (double)hour * 40.0; f.eye = f.player = eye; f.wind = Vec3(1.8f, 0, .9f); f.day = p.day;
    return f;
}
bool inSolid(const EventScene& s, const Vec3& p, float r) {
    for (const EventSolid& b : s.solids) if (std::fabs(p.x - b.centre.x) < b.half.x + r && std::fabs(p.z - b.centre.z) < b.half.z + r && p.y + .3f < b.centre.y + b.half.y && p.y + 1.7f > b.centre.y - b.half.y) return true;
    return false;
}

// ---------------------------------------------------------------- the calendar
void year() {
    std::printf("the calendar\n");
    int overlaps = 0, badHours = 0, few = 0, total = 0, changed = 0, count[kCityEventKinds] = {}, stuck = 0;
    std::set<int> used;
    for (int day = 0; day < 365; ++day) {
        const std::vector<EventPlan> a = events.dayPlan(day), b = events.dayPlan(day);
        if (a.size() != b.size()) ++changed;
        few += a.size() < 2;
        total += (int)a.size();
        std::set<int> shut;
        for (size_t i = 0; i < a.size(); ++i) {
            changed += a[i].seed != b[i].seed || a[i].site != b[i].site || a[i].run != b[i].run;
            badHours += !(a[i].from > 5.0f && a[i].over < 24.0f && a[i].from < a[i].build && a[i].build < a[i].run && a[i].run < a[i].clear && a[i].clear < a[i].over);
            ++count[(int)a[i].kind];
            used.insert(a[i].site);
            const EventSite& s = events.site(a[i]);
            shut.insert(s.links.begin(), s.links.end());
            for (size_t k = i + 1; k < a.size(); ++k) {
                const EventSite& t = events.site(a[k]);
                if (s.area.x0 < t.area.x1 && t.area.x0 < s.area.x1 && s.area.z0 < t.area.z1 && t.area.z0 < s.area.z1) ++overlaps;
                for (int l : s.links) if (std::find(t.links.begin(), t.links.end(), l) != t.links.end()) ++overlaps;
            }
        }
        // With everything of the day shut at once, no crossing may have one way out only.
        std::map<int, std::pair<int, int>> at;
        for (int l = 0; l < town.net.linkCount(); ++l) for (int n : { town.net.link(l).a, town.net.link(l).b }) (shut.count(l) ? at[n].second : at[n].first)++;
        for (const auto& n : at) if (n.second.second && n.second.first == 1) { bool fast = false; for (int l = 0; l < town.net.linkCount(); ++l) if (!shut.count(l) && (town.net.link(l).a == n.first || town.net.link(l).b == n.first)) fast = town.net.link(l).fast(); stuck += !fast; }
    }
    std::printf("  a year: %d events;", total);
    for (int k = 0; k < kCityEventKinds; ++k) std::printf(" %d", count[k]);
    std::printf("; %zu of %zu places used\n", used.size(), events.sites().size());
    int missing = 0;
    for (int c : count) missing += c == 0;
    check(missing == 0, "each of the sixteen comes in the year");
    check(count[(int)CityEventKind::FirstSnow] == 1 && count[(int)CityEventKind::Parade] == 3, "the great days come on their dates");
    check(overlaps == 0, "no two events of a day share ground or a road", overlaps);
    check(stuck == 0, "no closure leaves a crossing with one way out", stuck);
    check(badHours == 0, "all of it happens between five and midnight, in order", badHours);
    check(few == 0, "something is on every day", few);
    check(changed == 0, "the same day is the same day");
}

void roads() {
    // Driven through whole days by the clock, midnight and all.
    std::printf("the roads\n");
    EventFeed f;
    f.eye = f.player = Vec3(0, 400, 0);
    int wrong = 0, open = 0, most = 0, lines = 0;
    char text[200];
    events.setDay(100);
    for (int step = 0; step < 24 * 20 * 30; ++step) {
        f.day = -1; f.hour = std::fmod((float)step * .05f, 24.0f); f.seconds = step * 2.0;
        events.update(f, 2.0f);
        while (events.notice(text, 200)) ++lines;
        std::set<int> want;
        for (const EventPlan& p : events.today()) if (f.hour >= p.from && f.hour < p.over) want.insert(events.site(p).links.begin(), events.site(p).links.end());
        wrong += std::vector<int>(want.begin(), want.end()) != events.closed();
        most = std::max(most, (int)events.closed().size());
        if (f.hour < .04f) open += !events.closed().empty() || !events.gates().empty();
    }
    check(wrong == 0, "a road is shut exactly while its event lasts", wrong);
    check(open == 0 && events.day() == 129, "every road is open at midnight, thirty times", events.day());
    check(lines > 60, "each was announced", lines);
    std::printf("  at most %d of %d links shut at once\n", most, town.net.linkCount());
}

// ---------------------------------------------------------------- the ground
void footing() {
    std::printf("the ground\n");
    int people = 0, sunk = 0, walled = 0, ours = 0, crowded = 0, nan = 0, things = 0, low = 0, most = 0, mostThings = 0, unreachable = 0, spots = 0, crossed = 0, brushed = 0;
    std::map<int, int> per;
    for (size_t s = 0; s < events.sites().size(); ++s) {
        const EventPlan p = planAt((int)s, 14.0f);
        const EventSite& site = events.sites()[s];
        for (float h = p.from + .04f; h < p.over; h += (p.over - p.from) / 23.0f) {
            const EventFeed f = feedAt(p, h, site.at + Vec3(0, 2, 0));
            EventScene scene;
            EventPlayState play;
            std::vector<EventSpot> spot;
            events.stage(p, f, play, scene, &spot);
            most = std::max(most, (int)scene.people.size()); mostThings = std::max(mostThings, (int)scene.things.size());
            for (const EventPiece& q : scene.things) { ++things; nan += !good(q.at); low += q.at.m[3][1] < -.5f; }
            for (const EventPuff& q : scene.puffs) nan += !good(q.pos) || !std::isfinite(q.size + q.alpha);
            for (size_t i = 0; i < scene.people.size(); ++i) {
                const EventPerson& e = scene.people[i];
                ++people;
                nan += !good(e.pos) || !std::isfinite(e.yaw + e.travel);
                const float y = ground.floor(e.pos.x, e.pos.z, e.pos.y);
                const bool bad1 = e.raised == 0 ? std::fabs(y - e.pos.y) > .06f : e.raised == 2 ? std::fabs(y - e.pos.y) > .3f : e.raised == 3 ? std::fabs(y - e.pos.y) > .22f : false;
                const bool bad2 = town.tops.wallBetween(e.pos.x, e.pos.z, e.pos.x, e.pos.z, e.pos.y + 1.0f);
                const bool bad3 = e.raised == 0 && inSolid(scene, e.pos, .02f) && !folkSits(e.act);
                sunk += bad1; walled += bad2; ours += bad3;
                bool close_ = false, brush = false;
                for (size_t k = i + 1; k < scene.people.size(); ++k) { const EventPerson& o = scene.people[k]; if (length(o.pos - e.pos) > .34f) continue; ((o.speed > .1f || e.speed > .1f) ? brush : close_) = true; }
                crowded += close_; brushed += brush;
                if ((bad1 || bad2 || bad3 || close_) && per[(int)site.kind]++ < 3)
                    std::printf("    %s site %zu h %.2f pose %d act %s at local (%.1f %.2f %.1f)%s%s%s%s\n", site.name, s, h - p.run, (int)e.pose, folkActName(e.act), dot(e.pos - site.at, site.right()), e.pos.y, dot(e.pos - site.at, site.fwd()), bad1 ? " floor" : "", bad2 ? " wall" : "", bad3 ? " ours" : "", close_ ? " close" : "");
            }
            if (h < p.run + 1 || h > p.run + 1.6f) continue;
            for (const EventWagon& w : scene.wagons) {                           // a lorry does not stand in a house
                const WagonSize& z = wagonSize(w.kind);
                for (float a = -1; a <= 1; a += .25f) for (float b = -1; b <= 1; b += .5f) { const Vec3 q = w.state.pos + Vec3(std::sin(w.state.yaw), 0, std::cos(w.state.yaw)) * (a * z.half) + Vec3(std::cos(w.state.yaw), 0, -std::sin(w.state.yaw)) * (b * z.wide); crossed += town.tops.wallBetween(q.x, q.z, q.x, q.z, 1.0f); }
            }
            // Can one walk to it? A flood over half metre squares from the edge of the place.
            const float cell = .5f;
            const NyRect a = { site.area.x0 - 12, site.area.z0 - 12, site.area.x1 + 12, site.area.z1 + 12 };
            const int nx = (int)((a.x1 - a.x0) / cell), nz = (int)((a.z1 - a.z0) / cell);
            for (const EventSpot& q : spot) {
                ++spots;
                std::vector<char> seen((size_t)(nx * nz), 0);
                std::vector<int> todo;
                auto push = [&](int x, int z, float y) {
                    if (x < 0 || z < 0 || x >= nx || z >= nz || seen[(size_t)(z * nx + x)]) return;
                    seen[(size_t)(z * nx + x)] = 1;
                    Vec3 c(a.x0 + cell * ((float)x + .5f), y, a.z0 + cell * ((float)z + .5f));
                    c.y = ground.floor(c.x, c.z, y);
                    if (c.y < -1 || town.tops.wallBetween(c.x, c.z, c.x, c.z, c.y + .8f) || inSolid(scene, c, .25f)) return;
                    todo.push_back(z * nx + x);
                };
                for (float dx = -.8f * q.radius; dx <= .8f * q.radius; dx += .3f) for (float dz = -.8f * q.radius; dz <= .8f * q.radius; dz += .3f) push((int)((q.pos.x + dx - a.x0) / cell), (int)((q.pos.z + dz - a.z0) / cell), q.pos.y);
                bool out = false;
                while (!todo.empty() && !out) {
                    const int i = todo.back(); todo.pop_back();
                    const int x = i % nx, z = i / nx;
                    out = x < 3 || z < 3 || x > nx - 4 || z > nz - 4;
                    push(x + 1, z, 0); push(x - 1, z, 0); push(x, z + 1, 0); push(x, z - 1, 0);
                }
                if (!out) { ++unreachable; std::printf("    %s: spot at (%.1f %.1f) cannot be reached\n", site.name, q.pos.x, q.pos.z); }
            }
        }
    }
    std::printf("  %d people and %d things looked at; at most %d and %d at once\n", people, things, most, mostThings);
    check(nan == 0, "nothing is nan", nan);
    check(sunk == 0, "everybody stands on a floor", sunk);
    check(walled == 0, "nobody is inside a wall", walled);
    check(ours == 0, "nobody is inside what the event brought", ours);
    check(crossed == 0, "no lorry stands in a wall", crossed);
    check(crowded == 0, "nobody stands in anybody", crowded);
    check(brushed < people / 150, "those who walk by rarely brush a shoulder", brushed);
    check(low == 0, "nothing is under the ground", low);
    check(unreachable == 0 && spots > 80, "every place to do something can be walked to", spots);
}

// Trestles and trees have no solid of their own: look at the vertices of the town.
void mesh() {
    std::map<std::pair<int, int>, std::vector<Vec3>> cells;
    auto put = [&](const Vec3& v) { if (v.y > .35f && v.y < 7.0f) cells[{ (int)std::floor(v.x / 2), (int)std::floor(v.z / 2) }].push_back(v); };
    for (const NyPart& q : town.d.parts) for (const SimpleMeshData& m : q.skin) for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
        const Vec3 &a = m.verts[m.idx[i]].pos, &b = m.verts[m.idx[i + 1]].pos, &c = m.verts[m.idx[i + 2]].pos;
        put(a); put(b); put(c);
        const int n = std::min(40, (int)(std::max({ length(b - a), length(c - b), length(a - c) }) / .8f));
        for (int k = 1; k < n; ++k) { const float f = (float)k / (float)n; put(lerp(a, b, f)); put(lerp(b, c, f)); put(lerp(c, a, f)); }
    }
    if (g_room) for (float x = 1960; x < 2740; x += 4) for (float z = -890; z < -655; z += 4) {
        bool ok = true;
        const float y0 = ground.floor(x, z, 1.4f);
        for (float dx = -12; dx <= 12 && ok; dx += 1) for (float dz = -13; dz <= 13 && ok; dz += 1) { ok = ground.free(Vec3(x + dx, y0, z + dz), .4f); const auto it = cells.find({ (int)std::floor((x + dx) / 2), (int)std::floor((z + dz) / 2) }); if (it != cells.end()) for (const Vec3& v : it->second) if (v.y > y0 + .3f && v.y < 5.5f) ok = false; }
        if (ok) std::printf("    room at (%.0f %.2f %.0f)\n", x, y0, z);
    }
    int hit = 0;
    for (size_t s = 0; s < events.sites().size(); ++s) {
        const EventPlan p = planAt((int)s, 14.0f);
        EventScene scene;
        events.stage(p, feedAt(p, p.run + 1.0f, events.sites()[s].at), {}, scene);
        int here = 0;
        Vec3 where;
        auto box = [&](const Vec3& c, const Vec3& h) {
            for (int x = (int)std::floor((c.x - h.x) / 2); x <= (int)std::floor((c.x + h.x) / 2); ++x) for (int z = (int)std::floor((c.z - h.z) / 2); z <= (int)std::floor((c.z + h.z) / 2); ++z) {
                const auto it = cells.find({ x, z });
                if (it == cells.end()) continue;
                for (const Vec3& v : it->second) if (std::fabs(v.x - c.x) < h.x && std::fabs(v.y - c.y) < h.y && std::fabs(v.z - c.z) < h.z) { ++here; where = v; return; }
            }
        };
        for (const EventSolid& b : scene.solids) box(b.centre, b.half);
        for (const EventPerson& e : scene.people) box(e.pos + Vec3(0, 1.0f, 0), Vec3(.16f, .6f, .16f));
        for (const EventPiece& q : scene.things) if (q.what >= EventThing::StallFruit && q.what <= EventThing::StallGames) box(Vec3(q.at.m[3][0], 1.5f, q.at.m[3][2]), Vec3(1.1f, 1.0f, 1.1f));
        if (here) std::printf("    %s, %s: %d things in the town's own mesh, one at (%.1f %.1f %.1f)\n", cityEventInfo(events.sites()[s].kind).name, events.sites()[s].name, here, where.x, where.y, where.z);
        hit += here;
    }
    check(hit == 0, "nothing stands in the town's own mesh", hit);
}

// The sole that is on the ground stays where it came down.
void feet() {
    double worst = 0; int n = 0;
    for (size_t s = 0; s < events.sites().size(); ++s) {
        const EventPlan p = planAt((int)s, 14.0f);
        const EventSite& site = events.sites()[s];
        std::vector<EventPerson> was;
        for (int i = 0; i < 90; ++i) {
            const EventFeed f0 = feedAt(p, p.run - .3f + (float)i / (30.0f * 40.0f), site.at);
            EventScene scene;
            events.stage(p, f0, {}, scene);
            for (const EventPerson& e : scene.people) for (const EventPerson& w : was) {
                if (w.seed != e.seed || w.speed != e.speed || std::fabs(e.travel - w.travel) > .4f || std::fabs(w.yaw - e.yaw) > .0005f || e.speed < .1f) continue;
                for (int side = 0; side < 2; ++side) {
                    Vec3 a, b;
                    if (!eventFoot(w, side, a) || !eventFoot(e, side, b)) continue;
                    const double d = lengthXZ(b - a);
                    if (d > .17 && d < .30) continue;                        // rolled from the heel on to the ball
                    if (d > .5) continue;                                     // another step
                    ++n; worst = std::max(worst, d);
                }
            }
            was = scene.people;
        }
    }
    check(worst < .02 && n > 5000, "a foot on the ground does not slide, m", worst);
}

// ---------------------------------------------------------------- the player's part
struct Done { bool ok; float seconds; int reward; int twice; };
Done playIt(CityEventKind k, int which, float fps, bool lazy = false) {
    events.setDay(3);
    events.force(k, 12.0f, which);
    const EventPlan p = events.today()[0];
    const EventInfo& info = cityEventInfo(k);
    const EventSite& site = events.site(p);
    EventFeed f;
    f.day = 3;
    Vec3 me = site.at;
    float beatWas = 0;
    const float dt = 1.0f / fps;
    Done d{ false, 0, 0, 0 };
    char text[200];
    bool offered = false;
    for (float s = 0; s < info.hours[2] * 40.0f + 30.0f; s += dt) {
        f.hour = p.run + .02f + s / 40.0f; f.seconds = 900.0 + s; f.player = me; f.eye = me + Vec3(0, 1.6f, 0);
        f.press = f.held = false;
        const std::vector<EventSpot> spots = events.spots();
        const EventPlayState& st = events.play(p.number);
        // Somebody who walks at two metres a second to where the thing is and does it.
        int to = 0;
        if (info.play == EventPlay::Visit || (info.play == EventPlay::Carry && st.carrying)) for (size_t i = info.play == EventPlay::Carry ? 1u : 0u; i < spots.size(); ++i) if (spots[i].on) { to = (int)i; break; }
        EventScene scene;
        std::vector<EventSpot> now;
        float beat = 0;
        Vec3 aim;
        events.stage(p, f, st, scene, &now, &beat, &aim);
        if (info.play == EventPlay::Cue) to = beat > .5f ? 1 : 0;
        if (!spots.empty() && !lazy) {
            const Vec3 go = spots[(size_t)to].pos - me;
            const float far_ = lengthXZ(go);
            if (far_ > .3f) me = me + Vec3(go.x, 0, go.z) * std::min(1.0f, 2.2f * dt / far_);
            const Vec3 w = me; me.y = std::max(ground.floor(w.x, w.z, w.y), 0.0f);
            const bool at = far_ < spots[(size_t)to].radius * .6f;
            f.aim = normalizeSafe(aim - f.eye, Vec3(0, 0, 1));
            if (at) switch (info.play) {
            case EventPlay::Visit: case EventPlay::Follow: case EventPlay::Aim: f.held = true; break;
            case EventPlay::Carry: f.press = f.held = true; break;
            case EventPlay::Timing: f.press = f.held = beat > .85f && beatWas <= .85f; break;
            default: break;
            }
            beatWas = beat;
        }
        events.update(f, dt);
        offered = offered || events.offer(text, 200);
        const int r = events.takeReward();
        d.reward += r; d.twice += r > 0;
        if (events.play(p.number).done && !d.ok) { d.ok = true; d.seconds = s; }
        if (d.ok && s > d.seconds + 8) break;
    }
    if (!offered && !lazy) d.ok = false;
    return d;
}
void playing() {
    std::printf("the player's part\n");
    int undone = 0, wrong = 0, apart = 0, n = 0;
    for (int k = 0; k < kCityEventKinds; ++k) {
        int places = 0;
        for (const EventSite& s : events.sites()) places += s.kind == (CityEventKind)k;
        for (int i = 0; i < places; ++i) {
            const Done d = playIt((CityEventKind)k, i, 30.0f);
            ++n; undone += !d.ok; wrong += d.ok && (d.reward != cityEventInfo((CityEventKind)k).reward || d.twice != 1);
            if (!i) std::printf("  %-28s %5.1f s  %d dollars\n", cityEventInfo((CityEventKind)k).name, d.seconds, d.reward);
            if (!d.ok) std::printf("    not done at place %d\n", i);
            if (i) continue;
            const Done a = playIt((CityEventKind)k, i, 15.0f), b = playIt((CityEventKind)k, i, 240.0f);
            const bool same = a.ok && b.ok && std::fabs(a.seconds - b.seconds) < 2.5f;
            if (!same) std::printf("    at 15 fps %.1f s, at 240 fps %.1f s\n", a.seconds, b.seconds);
            apart += !same;
        }
        wrong += playIt((CityEventKind)k, 0, 10.0f, true).reward;
    }
    check(undone == 0, "a bot finishes every event at every place", n);
    check(wrong == 0, "each pays its due, once, and nothing for watching", wrong);
    check(apart == 0, "it takes as long at 15 as at 240 frames a second", apart);
    // Saved half way and loaded.
    events.force(CityEventKind::Protest, 12.0f);
    const EventPlan p = events.today()[0];
    EventFeed f;
    f.day = 3; f.hour = 12.5f; f.held = true; f.eye = f.player = events.site(p).at;
    for (int i = 0; i < 90; ++i) { f.seconds = i / 30.0; events.update(f, 1 / 30.0f); if (!events.spots().empty()) f.player = events.spots()[(size_t)std::min(events.play(p.number).got, 3)].pos; }
    const EventPlayState was = events.play(p.number);
    const std::string text = events.save();
    events.setDay(50);
    const bool read = events.load(text);
    const EventPlayState is = events.play(p.number);
    check(read && was.got > 0 && is.got == was.got && is.mask == was.mask && events.day() == 3, "what was done is kept in the save", was.got);
    check(!events.load("events1 x") && !events.load("") && !events.load("events1 3 5 1 nan"), "a torn save is refused");
}

void cost() {
    std::printf("the cost\n");
    double worst = 0, sum = 0; int n = 0; const char* who = "";
    std::vector<EventPiece> held;
    FolkPose pose;
    double poses = 0; int posed = 0;
    for (size_t s = 0; s < events.sites().size(); ++s) {
        const EventPlan p = planAt((int)s, 14.0f);
        EventScene scene;
        double t = 1e9;
        for (int i = 0; i < 12; ++i) { const EventFeed f = feedAt(p, p.run + 1.0f + .01f * (float)i, events.sites()[s].at); const double a = nowMs(); scene.clear(); events.stage(p, f, {}, scene); t = std::min(t, nowMs() - a); }
        sum += t; ++n;
        if (t > worst) { worst = t; who = cityEventInfo(p.kind).name; }
        const double a = nowMs();
        for (const EventPerson& e : scene.people) { eventPose(e, 100.0, pose, held); ++posed; for (const Vec3& v : pose.pose.worldPos) if (!good(v)) { check(false, "a joint is nan"); return; } }
        poses += nowMs() - a;
    }
    std::printf("  a scene %.3f ms, the heaviest %.3f (%s); a body %.4f ms\n", sum / n, worst, who, poses / posed);
    check(worst < .5, "setting a scene costs little, ms", worst);
}

// ---------------------------------------------------------------- pictures
struct Models { NyEventThings things; std::unique_ptr<NyMover> props; std::map<int, WagonModel> wagons; FolkMesh mesh[2]; };
void look(int argc, char** argv) {
    static Models m;
    if (!m.mesh[0].load("assets/character/ped_man/resident.mesh") || !m.mesh[1].load("assets/character/ped_woman/resident.mesh")) return;
    static FolkProps props;
    const int kind = std::atoi(argv[2]), which = std::atoi(argv[3]);
    const float into = (float)std::atof(argv[4]);
    int site = -1, k = 0;
    for (size_t i = 0; i < events.sites().size(); ++i) if ((int)events.sites()[i].kind == kind && k++ == which) site = (int)i;
    if (site < 0) { std::printf("no such place\n"); return; }
    const EventSite& s = events.sites()[(size_t)site];
    const EventPlan p = planAt(site, 14.0f);
    EventPlayState play;
    if (argc > 6) { play.got = std::atoi(argv[6]); play.mask = (1u << play.got) - 1; play.since = 3; play.done = play.got >= cityEventInfo(s.kind).count; if (cityEventInfo(s.kind).play == EventPlay::Carry) play.mask <<= 1; }
    const char* how = argc > 5 ? argv[5] : "above";
    // Local eye and target of each view.
    Vec3 eye(0, 25, -23), at(0, 0, 2);
    float fov = 60, reach = 120;
    if (!std::strcmp(how, "street")) { eye = Vec3(-3.2f, 1.7f, -13); at = Vec3(1, 1.6f, 3); }
    else if (!std::strcmp(how, "high")) { eye = Vec3(-30, 40, -40); reach = 160; }
    else if (std::strchr(how, ',')) { float v[6] = {}; const char* q = how; for (float& x : v) { x = (float)std::atof(q); q = std::strchr(q, ','); if (!q) break; ++q; } eye = Vec3(v[0], v[1], v[2]); at = Vec3(v[3], v[4], v[5]); if (eye.y > 50) reach = 500; }
    const Vec3 E = s.p(eye.x, eye.y, eye.z), T = s.p(at.x, at.y, at.z);
    EventFeed f = feedAt(p, p.run + into, E);
    EventScene scene;
    events.stage(p, f, play, scene);
    std::vector<NyPart> all;
    town.around(all, s.at, reach);
    NyPart extra;
    m.things.show(scene.things);
    for (const NyModel& q : m.things.models) for (const Mat4& a : q.at) FolkMesh::append(extra, q.part, a);
    for (const EventWagon& w : scene.wagons) {
        const int id = (int)w.kind * 8 + w.look;
        if (!m.wagons.count(id)) m.wagons[id] = makeWagon(w.kind, w.look);
        for (const WagonPiece& q : m.wagons[id].pieces) { std::vector<Mat4> a; poseWagon(q, w.state, a); for (const Mat4& x : a) FolkMesh::append(extra, q.part, x); }
    }
    std::vector<EventPiece> held;
    for (const EventPerson& e : scene.people) {
        if (length(e.pos - E) > 60) continue;
        FolkPose pose;
        eventPose(e, f.seconds, pose, held);
        const Mat4 place = folkPlace(e.pos, e.yaw);
        const uint32_t c = folk::mix(e.seed, 5);
        m.mesh[e.seed >> 1 & 1].draw(extra, pose, place, Vec3(.12f + .5f * folk::unit(c, 1), .12f + .45f * folk::unit(c, 2), .12f + .5f * folk::unit(c, 3)));
        m.mesh[0].things(extra, pose, place, props);
        for (const EventPiece& h : held) FolkMesh::append(extra, m.things.models[(size_t)h.what].part, h.at * place);
    }
    for (const EventPuff& q : scene.puffs) nymesh::ball(extra.of(NySkin::Plaster), q.pos, Vec3(1, 1, 1) * (.35f * q.size), Vec3(.75f, .77f, .78f), 4, 6);
    all.push_back(std::move(extra));
    char file[80];
    std::snprintf(file, 80, "build_ny/ev/event_%02d_%d.bmp", kind, argc > 7 ? std::atoi(argv[7]) : 0);
    nyPicture(all, E, T, fov, file);
    std::printf("%s: %s; %zu people, %zu things, %zu puffs, %zu lights, %zu noises -> %s\n", cityEventInfo(s.kind).name, s.name, scene.people.size(), scene.things.size(), scene.puffs.size(), scene.lights.size(), scene.noise.size(), file);
}
}

int main(int argc, char** argv) {
    const double start = nowMs();
    town.build();
    ground.init(town.city, town.net, town.tops, &town.d);
    const double a = nowMs();
    events.init(town.city, town.net, town.tops, &town.d);
    std::printf("town %.0f ms, events %.0f ms, %zu places:", a - start, nowMs() - a, events.sites().size());
    int per[kCityEventKinds] = {}, none = 0;
    for (const EventSite& s : events.sites()) ++per[(int)s.kind];
    for (int n : per) { std::printf(" %d", n); none += n == 0; }
    std::printf("\n");
    if (argc > 4 && !std::strcmp(argv[1], "look")) { look(argc, argv); return 0; }
    if (argc > 1 && !std::strcmp(argv[1], "sites")) for (const EventSite& s : events.sites()) std::printf("  %s: %s (%.0f %.0f) yaw %.2f half %.1f x %.1f, %zu links %zu gates %zu standers high %.1f\n", cityEventInfo(s.kind).name, s.name, s.at.x, s.at.z, s.yaw, s.wide, s.length, s.links.size(), s.gates.size(), s.crowd.size(), s.high);
    g_room = argc > 1 && !std::strcmp(argv[1], "room");
    check(none == 0, "every kind has a place");
    year();
    roads();
    footing();
    mesh();
    feet();
    playing();
    cost();
    std::printf("%d failed, %.1f s\n", failed, (nowMs() - start) / 1000);
    return failed != 0;
}
