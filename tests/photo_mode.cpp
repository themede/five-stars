// =============================================================================
//  photo_mode.cpp - the camera, the judge, the album and the panel, without a game.
//
//  The camera is thrown about a street of boxes for a hundred thousand steps and may
//  never be in one; every subject is earned with a picture set up for it and refused
//  by one that is not; the album survives being chewed; every page fits every window.
//  `-pictures <dir>` paints the screens as BMP.
//
//  Build: t.bat photo_mode.cpp src\game\PhotoMode.cpp src\game\PhotoModeDraw.cpp src\game\PhotoModeJudge.cpp
//    src\render\DevUI.cpp src\render\ShaderUtil.cpp src\gpu\Gfx.cpp src\gpu\Vk.cpp user32.lib gdi32.lib
// =============================================================================
#include "ui_raster.h"
#include "../src/game/PhotoMode.h"
#include "../src/game/JobBoardPen.h"

// The four small words of JobBoard.cpp, which would bring every job in the city with it.
namespace pm {
std::string jobClock(float t) {
    const int n = (int)std::ceil(std::max(t, 0.0f) - 0.001f);
    return n >= 3600 ? jobText("%d:%02d:%02d", n / 3600, n / 60 % 60, n % 60) : jobText("%d:%02d", n / 60, n % 60);
}
std::string jobHour(float hour) {
    const int m = (int)std::lround(std::fmod(hour + 24.0f, 24.0f) * 60.0f) % 1440;
    return jobText("%02d:%02d", m / 60, m % 60);
}
std::string jobMoney(int d) {
    std::string n = std::to_string(std::abs(d));
    for (int i = (int)n.size() - 3; i > 0; i -= 3) n.insert((size_t)i, ",");
    return (d < 0 ? "-$" : "$") + n;
}
std::string jobLength(float m) { return m >= 995.0f ? jobText("%.1f km", (double)(m * 0.001f)) : jobText("%d m", 10 * (int)std::lround(m * 0.1f)); }
}
#include <chrono>
#include <cstring>
#include <set>
using namespace pm;

static int g_failed = 0;
static void check(bool ok, const char* what, double got) { std::printf("  %s  %-70s %.3f\n", ok ? "ok  " : "FAIL", what, got); g_failed += !ok; }
// JobPen puts a shadow under every letter: the same letter, black, a pixel off. Not trouble.
static uitest::Look clearLook(DevUI& ui, float w, float h) {
    const auto all = ui.m_verts;
    auto& v = ui.m_verts;
    v.clear();
    for (size_t i = 0; i + 6 <= all.size(); i += 6)
        if (all[i].u == all[i + 1].u || all[i].r + all[i].g + all[i].b > 0.0f) v.insert(v.end(), all.begin() + (std::ptrdiff_t)i, all.begin() + (std::ptrdiff_t)i + 6);
    const uitest::Look l = uitest::look(ui, w, h);
    v = all;
    return l;
}

struct Box { Vec3 lo, hi; };
static std::vector<Box> g_boxes;
// A ball against boxes grown by its radius: strict enough, corners and all.
static float sweep(const Vec3& a, const Vec3& b, float r) {
    float best = 1.0f;
    const Vec3 d = b - a;
    for (const Box& q : g_boxes) {
        float t0 = 0, t1 = 1;
        bool hit = true;
        for (int k = 0; k < 3 && hit; ++k) {
            const float o = (&a.x)[k], v = (&d.x)[k], lo = (&q.lo.x)[k] - r, hi = (&q.hi.x)[k] + r;
            if (std::fabs(v) < 1e-9f) { hit = o > lo && o < hi; continue; }
            float n = (lo - o) / v, m = (hi - o) / v;
            if (n > m) std::swap(n, m);
            t0 = std::max(t0, n); t1 = std::min(t1, m);
            hit = t0 < t1;
        }
        if (hit) best = std::min(best, t0);
    }
    return best;
}
static bool inside(const Vec3& p, float r) {
    for (const Box& q : g_boxes) if (p.x > q.lo.x - r && p.x < q.hi.x + r && p.y > q.lo.y - r && p.y < q.hi.y + r && p.z > q.lo.z - r && p.z < q.hi.z + r) return true;
    return false;
}
struct Dice { uint32_t s; float u() { s = s * 1664525u + 1013904223u; return (float)(s >> 8) / 16777216.0f; } float in(float a, float b) { return a + (b - a) * u(); } int of(int n) { return (int)(u() * (float)n) % n; } };

static void camera() {
    std::printf("-- the camera\n");
    DevUI ui; uitest::prepare(ui, 1.0f);
    int in = 0, far_ = 0, bad = 0, steps = 0; float moved = 0, low = 9;
    Dice d{ 5 };
    for (int run = 0; run < 60; ++run) {
        g_boxes.clear();
        for (int i = 0; i < 14; ++i) { const Vec3 c(d.in(-20, 20), d.in(0, 8), d.in(-20, 20)), e(d.in(.1f, 5), d.in(.1f, 6), d.in(.1f, 5)); g_boxes.push_back({ c - e, c + e }); }
        PhotoFeed f;
        f.player = Vec3(0, 0, 0);
        f.trace = sweep;
        const Vec3 chest(0, 1.45f, 0);
        g_boxes.erase(std::remove_if(g_boxes.begin(), g_boxes.end(), [&](const Box& b) { return chest.x > b.lo.x - .6f && chest.x < b.hi.x + .6f && chest.y > b.lo.y - .6f && chest.y < b.hi.y + .6f && chest.z > b.lo.z - .6f && chest.z < b.hi.z + .6f; }), g_boxes.end());
        f.eye = Vec3(d.in(-40, 40), d.in(-3, 20), d.in(-40, 40));             // wherever the game had it: also inside a wall
        f.yaw = d.in(-9, 9); f.pitch = d.in(-2, 2); f.fov = d.in(0, 3);
        PhotoMode m;
        m.open(f);
        Vec3 was = m.camera().eye;
        for (int i = 0; i < 1700; ++i, ++steps) {
            PhotoInput n;
            if (i % 40 == 0) { d.u(); }
            const float a = (float)(i / 60) * 1.7f;
            n.moveAhead = std::sin(a * 1.3f) * 2; n.moveRight = std::cos(a); n.moveUp = std::sin(a * 0.7f); n.lookX = d.in(-.1f, .1f); n.lookY = d.in(-.1f, .1f); n.turn = d.in(-1, 1); n.fast = i % 300 < 150;
            if (i % 211 == 0) n.lookX = NAN;
            if (i % 499 == 0) n.moveAhead = INFINITY;
            ui.begin(1280, 720, {});
            m.frame(ui, f, n, 1280, 720, d.in(0, 0.2f));
            const Vec3 e = m.camera().eye;
            in += inside(e, 0.10f); far_ += length(e - chest) > PhotoMode::kReach + 0.01f || !std::isfinite(length(e));
            bad += !(std::fabs(m.camera().pitch) <= 1.51f && std::fabs(m.camera().roll) <= 1.05f);
            low = std::min(low, e.y);
            moved += length(e - was); was = e;
        }
    }
    check(in == 0, "steps of a hundred thousand spent in a wall", in);
    check(far_ == 0, "steps spent out of reach", far_);
    check(bad == 0, "turned over", bad);
    check(low > 0.2f, "never under the pavement, metres", low);
    check(moved / (float)steps > 0.03f, "and it does move, metres a step", moved / (float)steps);
    // A wall met at a slant is followed, not stuck to.
    g_boxes = { { Vec3(-50, 0, 3), Vec3(50, 9, 4) } };
    PhotoFeed f; f.trace = sweep; f.eye = Vec3(0, 1.45f, 0);
    PhotoMode m; m.open(f);
    for (int i = 0; i < 300; ++i) { PhotoInput n; n.moveAhead = 1; n.moveRight = 1; ui.begin(1280, 720, {}); m.frame(ui, f, n, 1280, 720, 1 / 60.0f); }
    check(m.camera().eye.x > 5 && m.camera().eye.z < 3 - 0.2f, "slides along a wall", m.camera().eye.x);
    PhotoCamera c; c.yaw = 0.7f; c.pitch = 0.2f; c.roll = 0.4f; c.eye = Vec3(3, 4, 5);
    float x, y, z;
    c.project(c.eye + c.forward() * 9.0f, 1.7f, x, y, z);
    check(std::fabs(x) + std::fabs(y) < 1e-4f && std::fabs(z - 9) < 1e-3f, "what is ahead is in the middle", x);
    Vec3 r, u; PhotoCamera flat; flat.basis(r, u);
    check(r.x > 0.99f && u.y > 0.99f, "right is right and up is up", r.x);
    m.open(f);
    m.look();
    struct Post { float exposureComp, contrast, saturation, grain, bloomStrength, focusDist, focusRange, maxCoc; bool dof, motionBlur; } post{};
    m.look().apply(post);
    check(!post.motionBlur && post.maxCoc > 0 && post.contrast > 1, "the look fits the renderer's settings", post.maxCoc);
}

// ---- the judge: one picture made for every subject ---------------------------------
struct Scene { PhotoFeed f; PhotoCamera c; std::vector<PhotoThing> things; };
static PhotoThing person(const Vec3& feet, const char* doing) { PhotoThing t; t.kind = PhotoKind::Person; t.label = "person"; t.doing = doing; t.pos = feet + Vec3(0, .9f, 0); return t; }
static PhotoThing beast(const Vec3& at, const char* what, float size) { PhotoThing t; t.kind = PhotoKind::Animal; t.label = what; t.half = Vec3(size, size, size); t.pos = at + Vec3(0, size, 0); return t; }

static void judge() {
    std::printf("-- the judge\n");
    g_boxes.clear();
    const std::vector<PhotoSubject>& all = photoSubjects();
    check(all.size() >= 40, "subjects", (double)all.size());
    std::set<std::string> keys, titles;
    size_t longest = 0;
    for (const PhotoSubject& s : all) { keys.insert(s.key); titles.insert(s.title); longest = std::max(longest, std::strlen(s.hint)); }
    check(keys.size() == all.size() && titles.size() == all.size(), "no two alike", (double)titles.size());
    int one = 0, three = 0, none = 0, highest = 0;
    std::string missing;
    const char* landmark[][2] = { { "terminal", "Harlan Terminal" }, { "vandermeer", "Vandermeer Building" }, { "castellane", "Castellane Tower" }, { "thorne", "Thorne Plaza" }, { "library", "Aldersey Library" }, { "cathedral", "St Aldric's Cathedral" }, { "wedge", "Halloran Building" }, { "museum", "Ashgrove Museum of Art" }, { "court", "Vandermeer Court House" }, { "market", "Tannery Market" }, { "bridge", "Kings Bridge" }, { "ferryhouse", "Kings Ferry" }, { "barque", "Barque Meridian" }, { "light", "Kings Light" }, { "carousel", "Carousel" }, { "glasshouse", "Glasshouse" }, { "bandstand", "Bandstand" }, { "island", "Rock Island" }, { "longpier", "The Long Pier" }, { "tavern", "The Slip Tavern" }, { "above", "Vandermeer Building" }, { "below", "Castellane Tower" }, { "far", "Vandermeer Building" } };
    const char* creature[][2] = { { "pigeon", "pigeon" }, { "flock", "pigeon" }, { "gull", "seagull" }, { "crow", "crow" }, { "dog", "dog" }, { "cat", "cat" }, { "rat", "rat" } };
    const char* folk[][2] = { { "sax", "sax" }, { "violin", "violin" }, { "buckets", "buckets" }, { "newspaper", "sit paper" }, { "asleep", "sit doze" }, { "cook", "cook" }, { "barber", "barber" }, { "chess", "sit table" }, { "dance", "dance" }, { "ball", "dribble" }, { "rival", "photo" }, { "crowd", "stand" }, { "rain", "stand" }, { "self", "you" }, { "friend", "you" } };
    for (size_t i = 0; i < all.size(); ++i) {
        const std::string key = all[i].key;
        int best = 0;
        Dice d{ (uint32_t)i * 77u + 3u };
        for (int tryNo = 0; tryNo < 700 && best < 3; ++tryNo) {
            Scene s;
            s.f.hour = tryNo % 3 == 0 ? 18.0f : tryNo % 3 == 1 ? 22.0f : 12.0f;
            const int skies[] = { 0, 4, 6, 3 };
            s.f.sky = skies[tryNo / 3 % 4];
            s.c.eye = Vec3(0, key == "above" ? 150.0f : 1.7f, 0);
            s.c.mm = key == "far" ? 135.0f : d.in(16, 90);
            s.c.pitch = key == "below" ? d.in(0.55f, 0.9f) : d.in(-0.15f, 0.35f);
            s.c.yaw = d.in(-0.4f, 0.4f);
            const float z = d.in(1.0f, 12.0f);
            for (auto& l : landmark) if (key == l[0]) s.things.push_back(photoLandmark(l[1], Vec3(0, 0, key == "far" ? 700.0f : key == "below" ? 60.0f : d.in(30, 700))));
            for (auto& l : creature) if (key == l[0]) for (int k = 0; k < (key == "flock" ? 6 : 1); ++k) s.things.push_back(beast(Vec3(d.in(-1, 1), d.in(1.0f, 1.5f), z * (key == "flock" ? 1.0f : 0.2f)), l[1], key == "dog" ? .35f : key == "cat" ? .2f : .13f));
            for (auto& l : folk) if (key == l[0]) for (int k = 0; k < (key == "crowd" ? 12 : key == "chess" ? 2 : 1); ++k) s.things.push_back(person(Vec3(d.in(-1.5f, 1.5f), 0, z * d.in(.8f, 1.2f)), l[1]));
            PhotoThing t; t.half = Vec3(1, .8f, 2.3f); t.pos = Vec3(0, .8f, z + 3);
            if (key == "cab") { t.kind = PhotoKind::Vehicle; t.label = "cab"; s.things.push_back(t); }
            if (key == "elevated" || key == "subway") { t.kind = PhotoKind::Train; t.label = key + " train"; t.half = Vec3(8, 1.8f, 1.5f); t.pos.z = z + 8; s.things.push_back(t); }
            if (key == "boat") { t.kind = PhotoKind::Boat; t.label = "ferry"; t.half = Vec3(12, 5, 4); t.pos.z = 60; s.things.push_back(t); }
            if (key == "self") s.things.push_back(photoLandmark("Harlan Terminal", Vec3(0, 0, 200)));
            if (key == "friend") s.things.push_back(beast(Vec3(.8f, 0, z), "dog", .35f));
            if (tryNo % 2) s.things.push_back(person(Vec3(d.in(-3, 3), 0, z + 4), "stand"));
            s.f.things = &s.things;
            const PhotoVerdict v = judgePhoto(s.f, s.c, 16 / 9.0f);
            highest = std::max(highest, v.points);
            best = std::max(best, photoStars((int)i, s.f, s.c, v));
        }
        Scene empty;
        const PhotoVerdict v = judgePhoto(empty.f, empty.c, 1.7f);
        none += photoStars((int)i, empty.f, empty.c, v) != 0;
        one += best > 0; three += best == 3;
        if (best < 3) missing += " " + key + ":" + std::to_string(best);
    }
    std::printf("      not to three stars:%s\n", missing.empty() ? " none" : missing.c_str());
    check(one == (int)all.size(), "every subject can be had", one);
    check(three == (int)all.size(), "every subject can be had with three stars", three);
    check(none == 0, "an empty street earns nothing", none);
    check(highest >= 88, "the best picture of them all, points", highest);

    // Behind a wall is not in the picture.
    Scene s; s.c.eye = Vec3(0, 1.7f, 0); s.things = { person(Vec3(0, 0, 6), "sax") }; s.f.things = &s.things; s.f.trace = sweep;
    check(judgePhoto(s.f, s.c, 1.7f).seen.size() == 1, "somebody in the open is seen", 1);
    g_boxes = { { Vec3(-5, 0, 3), Vec3(5, 5, 3.5f) } };
    check(judgePhoto(s.f, s.c, 1.7f).seen.empty(), "somebody behind a wall is not", 0);
    g_boxes = { { Vec3(-5, 0, 3), Vec3(5, 0.85f, 3.5f) } };
    const PhotoVerdict half = judgePhoto(s.f, s.c, 1.7f);
    check(half.seen.size() == 1 && half.seen[0].clear < 0.95f, "behind a low one, partly", half.seen.empty() ? -1 : half.seen[0].clear);
    g_boxes.clear();
    // Straight beats crooked, near beats far, sunset beats noon.
    auto points = [&](float roll, float mm, float hour) { s.c.roll = roll; s.c.mm = mm; s.f.hour = hour; s.c.yaw = 0.15f; return judgePhoto(s.f, s.c, 1.7f).points; };
    check(points(0, 50, 12) > points(.12f, 50, 12), "straight beats crooked", points(0, 50, 12) - points(.12f, 50, 12));
    check(points(0, 50, 12) > points(0, 14, 12), "near beats far", points(0, 50, 12) - points(0, 14, 12));
    check(points(0, 50, 18) > points(0, 50, 12), "evening beats noon", points(0, 50, 18) - points(0, 50, 12));
    std::vector<PhotoThing> many;
    Dice d{ 9 };
    for (int i = 0; i < 1500; ++i) many.push_back(person(Vec3(d.in(-80, 80), 0, d.in(-80, 80)), "stand"));
    s.f.things = &many;
    const auto t0 = std::chrono::steady_clock::now();
    const PhotoVerdict v = judgePhoto(s.f, s.c, 1.7f);
    check(true, "ms to judge a street of 1500", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
    std::printf("      \"%s\": %s\n", v.title.c_str(), v.word.c_str());
}

// ---- the panel ----------------------------------------------------------------------
static std::vector<PhotoThing> street() {
    std::vector<PhotoThing> t = { person(Vec3(1.2f, 0, 7), "sax"), person(Vec3(-2, 0, 12), "stand"), person(Vec3(3.4f, 0, 15), "photo"), beast(Vec3(-.8f, 0, 5), "dog", .35f), photoLandmark("Harlan Terminal", Vec3(-10, 0, 160)) };
    return t;
}
static void screens(const char* dir) {
    std::printf("-- the panel\n");
    const struct { int w, h; float most; } size[] = { { 1280, 720, 1.6f }, { 1600, 900, 2.0f }, { 1920, 1080, 2.4f }, { 2560, 1080, 2.4f }, { 3440, 1440, 3.2f } };
    int looks = 0, bad = 0; std::string first;
    const std::vector<PhotoThing> things = street();
    PhotoFeed f; f.things = &things; f.eye = Vec3(0, 1.7f, 0); f.fov = 0.7f; f.hour = 18.2f;
    g_boxes.clear();
    for (const auto& z : size) for (float k : { 0.6f, 0.85f, 1.0f, 1.25f, 1.5f, 9.0f }) {
        const float scale = std::min({ k * std::max(1.0f, (float)z.h / 1080.0f), (float)z.w / (92 * 7.7f), (float)z.h / (27 * 16.4f) });
        DevUI ui; uitest::prepare(ui, scale);
        PhotoMode m; m.save = [](const std::string&) { return false; };
        m.open(f);
        auto see = [&](const char* what, PhotoInput n) {
            ui.begin(z.w, z.h, {});
            m.frame(ui, f, n, (float)z.w, (float)z.h, 1 / 60.0f);
            const uitest::Look l = clearLook(ui, (float)z.w, (float)z.h);
            ++looks;
            if (!l.fine()) { ++bad; if (first.empty()) { first = std::string(what) + " " + std::to_string(z.w) + " at " + std::to_string(scale) + ": "; for (wchar_t c : l.where) first += (char)c; } }
            if (dir && k == 1.0f && (z.w == 1920 || (z.w == 1280 && !std::strcmp(what, "quest")))) uitest::writeBmp(ui, z.w, z.h, (std::string(dir) + "/photo_" + what + "_" + std::to_string(z.w) + ".bmp").c_str());
        };
        const char* const name[] = { "lens", "light", "people", "print", "quest" };
        for (int page = 0; page < 5; ++page) {
            see(name[page], {});
            for (int i = 0; i < 24; ++i) { PhotoInput n; (i % 3 == 0 ? n.ui.navDown : n.ui.navRight) = true; see(name[page], n); }
            if (page == 0) { PhotoInput n; n.snap = true; see("s", n); see("s", {}); see("s", {}); see("s", {}); see("s", {}); for (int i = 0; i < 20; ++i) see("s", {}); see("verdict", {}); }
            PhotoInput n; n.nextPage = true;
            if (page < 4) { ui.begin(z.w, z.h, {}); m.frame(ui, f, n, (float)z.w, (float)z.h, 1 / 60.0f); }
        }
        PhotoInput back; back.back = true; ui.begin(z.w, z.h, {}); m.frame(ui, f, back, (float)z.w, (float)z.h, 0.01f);
        PhotoInput tab; tab.nextPage = true;                                         // to the prints
        for (int i = 0; i < 3; ++i) { ui.begin(z.w, z.h, {}); m.frame(ui, f, tab, (float)z.w, (float)z.h, 0.5f); }
        PhotoInput down; down.ui.navDown = true; ui.begin(z.w, z.h, {}); m.frame(ui, f, down, (float)z.w, (float)z.h, 0.5f);
        for (int i = 0; i < (int)PhotoFrame::Count; ++i) { PhotoInput n; n.ui.navRight = true; see(("frame" + std::to_string(i)).c_str(), n); }
    }
    if (!first.empty()) std::printf("      %s\n", first.c_str());
    check(bad == 0, ("of " + std::to_string(looks) + " looks, with something cut, off or over").c_str(), bad);

    // Keys and mouse.
    DevUI ui; uitest::prepare(ui, 1.0f);
    PhotoMode m; std::string wrote; int saves = 0; bool shown = true;
    auto go = [&](PhotoInput n) { ui.begin(1920, 1080, {}); return m.frame(ui, f, n, 1920, 1080, 1 / 60.0f); };
    m.save = [&](const std::string& n) { wrote = n; ++saves; shown = ui.m_verts.size() > 0; return true; };
    m.open(f);
    PhotoInput n; n.snap = true;
    go(n); int frames = 0; while (go({}) != PhotoAct::Snapped && frames < 10) ++frames;
    check(saves == 1 && !shown && frames >= 1, "the shutter waits until the panel has gone", frames);
    check(m.album.shots.size() == 1 && m.album.found() >= 2, "and it counts: subjects found", m.album.found());
    std::printf("      %s: \"%s\", %d points\n", wrote.c_str(), m.verdict().title.c_str(), m.verdict().points);
    int clicked = 0;
    for (int page = 0; page < 5; ++page) {
        PhotoInput c; c.ui.mouseX = 12 + (38 * uitest::font(1).advance) * ((float)page + .5f) / 5.0f; c.ui.mouseY = 22; c.ui.mouseClicked = c.ui.mouseDown = true;
        go(c); clicked += (int)m.page() == page;
    }
    check(clicked == 5, "every tab answers the mouse", clicked);
    PhotoInput b; b.back = true;
    go(b); const bool still = m.isOpen(); const PhotoAct act = go(b);
    check(still && act == PhotoAct::Closed && !m.isOpen(), "Escape: from the quest to the camera, and out", 1);
    m.open(f);
    PhotoInput h; h.hide = true; go(h);
    ui.begin(1920, 1080, {}); m.frame(ui, f, {}, 1920, 1080, 0.01f);
    check(m.hidden() && uitest::look(ui, 1920, 1080).lines.empty(), "hidden is hidden", (double)ui.m_verts.size());
    go(h);
    // Whatever is pressed, nothing gets out of its limits.
    Dice d{ 77 }; int wrong = 0;
    for (int i = 0; i < 30000; ++i) {
        PhotoInput r; auto p = [&](int k) { return d.of(k) == 0; };
        r.ui.mouseX = d.in(-50, 1950); r.ui.mouseY = d.in(-50, 1100); r.ui.mouseClicked = p(5); r.ui.mouseDown = r.ui.mouseClicked || p(4); r.ui.wheel = p(6) ? d.in(-3, 3) : 0;
        r.ui.navUp = p(5); r.ui.navDown = p(5); r.ui.navLeft = p(4); r.ui.navRight = p(4); r.ui.navActivate = p(9); r.ui.navFast = p(3); r.snap = p(60); r.hide = p(50); r.back = p(200); r.nextPage = p(20); r.reset = p(90); r.focusHere = p(30);
        if (!m.isOpen()) m.open(f);
        go(r);
        const PhotoLook l = m.look();
        wrong += !(m.hour() < 24 && m.sky() < 8 && m.pose() >= 0 && m.pose() < (int)photoPoses().size() && m.face() >= 0 && m.face() < (int)photoFaces().size() && m.camera().mm >= 14 && m.camera().mm <= 200.01f && std::isfinite(l.focusRange) && l.maxCoc > 0 && l.maxCoc <= .0221f && l.grain >= 0 && std::fabs(l.exposureComp) < 4 && (int)m.album.shots.size() <= PhotoAlbum::kMost);
    }
    check(wrong == 0, "thirty thousand random presses, out of limits", wrong);

    std::printf("-- the album\n");
    std::string error, saved = m.album.save();
    PhotoAlbum a;
    const bool same = a.load(saved, error) && a.save() == saved;
    check(same && !a.shots.empty(), "kept and read back the same, shots", (double)a.shots.size());
    int took = 0, broken = 0; uint32_t seed = 11;
    for (int i = 0; i < 6000; ++i) {
        PhotoAlbum q; q.stars[0] = 2;
        const std::string before = q.save();
        const bool ok = q.load(uitest::damage(saved, seed), error);
        took += ok;
        if (!ok && q.save() != before) ++broken;
        for (int st : q.stars) broken += st < 0 || st > 3;
        for (const PhotoShot& s : q.shots) { broken += s.points < 0 || s.points > 100 || s.title.size() > 90 || s.file.find_first_of("./\\:") != std::string::npos || s.marks.size() > 8 || !(s.hour >= 0 && s.hour <= 24); }
        PhotoAlbum again; broken += !again.load(q.save(), error) || again.save() != q.save();
    }
    check(broken == 0, ("chewed six thousand times, " + std::to_string(took) + " still read; harm done").c_str(), broken);
}

int main(int argc, char** argv) {
    const auto t0 = std::chrono::steady_clock::now();
    camera(); judge();
    screens(argc > 2 && !std::strcmp(argv[1], "-pictures") ? argv[2] : nullptr);
    std::printf("%s, %d failed, %.1f s\n", g_failed ? "NOT GOOD" : "all good", g_failed, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
    return g_failed != 0;
}
