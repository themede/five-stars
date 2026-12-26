// =============================================================================
//  phone_apps.cpp - the handset without a game: what it notices, what it says, how it looks.
//
//  A life is lived in facts and the letters, news and bank lines that follow are counted;
//  the train boards are held against the trains; every page of every app is drawn in every
//  window and looked at for letters cut, off or over; every app is reached and left with
//  keys and with the mouse; saves are chewed. `-pictures <dir>` paints the pages as BMP.
//
//  Build (build_ny\t.bat, all on one line, every file by name):
//    t.bat phone_apps.cpp src\game\PhoneApps*.cpp src\game\PhotoMode*.cpp src\game\Phone.cpp src\game\JobsCareer.cpp
//      src\game\Journal.cpp src\game\Settings.cpp src\game\Hints.cpp
//      every src\world\Ny*.cpp and Kings*.cpp without "Render" in its name, src\world\NewYork.cpp StandTops.cpp
//      Highway.cpp Roads.cpp Ground.cpp Water.cpp Sidewalks.cpp (for the trains)
//      src\render\DevUI.cpp src\render\ShaderUtil.cpp src\gpu\Gfx.cpp src\gpu\Vk.cpp user32.lib gdi32.lib
// =============================================================================
#include <sstream>
#include "ui_picture.h"
#include "ui_raster.h"
#include "ui_words.h"
#include "../src/core/Lang.h"
#include "../src/game/Jobs.h"
#include "../src/game/Journal.h"
#include "../src/game/Story.h"
#define private public                 // the games are played from the inside
#include "../src/game/PhoneApps.h"
#undef private
#include "../src/game/PhoneAppsPen.h"
#include "../src/game/PhotoMode.h"
#include "../src/world/NyElevated.h"
#include "../src/world/NySubway.h"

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
struct Dice { uint32_t s; float u() { s = s * 1664525u + 1013904223u; return (float)(s >> 8) / 16777216.0f; } float in(float a, float b) { return a + (b - a) * u(); } int of(int n) { return (int)(u() * (float)n) % n; } };

static std::vector<PhonePlace> g_places = { { "Harlan Terminal", Vec3(-60, 0, -160) }, { "St Aldric's Cathedral", Vec3(-90, 0, -480) }, { "The Slip Tavern", Vec3(700, 0, -800) }, { "Ashgrove Museum of Art", Vec3(-40, 0, 700) }, { "Tannery Market", Vec3(-420, 0, -500) },
    { "Kings Ferry", Vec3(300, 0, -1100) }, { "Aldersey Library", Vec3(-80, 0, -250) }, { "Carousel", Vec3(-300, 0, 420) }, { "Vandermeer Building", Vec3(50, 0, -360) }, { "Thorne Plaza", Vec3(-30, 0, -20) }, { "Pier 17", Vec3(820, 0, -700) } };
static std::vector<PhoneShop> g_shops = { { "Lucky Penny Delicatessen", "open all night", true, { { 1, "Bacon, egg and cheese", "On a roll, wrapped in foil. The city runs on these.", 6, false }, { 2, "Hero, cold cuts", "A foot of bread.", 9, true }, { 3, "Folding umbrella", "Good for one storm, perhaps two.", 8, false } } },
    { "Sal and Daughters", "11:00 - 23:30", true, { { 301, "Whole pie", "Eighteen inches, tied with string. Three people, or you.", 21, false } } }, { "Marigold Books", "9:00 - 18:00", false, { { 501, "Atlas of the harbour", "Every rock in it, by name.", 45, false } } } };

struct Life {
    PhoneApps a; PhoneFeed f; Phone line; PhotoAlbum album;
    std::map<int, int> events; std::vector<PhoneEvent> all;
    Life() {
        line.reset();
        for (const char* n : { "Marina", "Reuben", "Counsel" }) { PhoneContact c; c.name = n; c.talkFor = 5; line.addContact(c); }
        f.line = &line; f.places = &g_places; f.shops = &g_shops; f.album = &album; f.cash = 120; f.hour = 8; f.clock = 28800; f.cabNear = true; f.pos = Vec3(-40, 0, -200);
    }
    void step(float dt) {
        f.dt = dt; f.clock += dt; f.hour += dt / 60.0f;       // a minute an hour
        if (f.hour >= 24) { f.hour -= 24; ++f.day; }
        line.update(dt, f.stars);
        a.update(f);
        for (const PhoneEvent& e : a.take()) { ++events[e.what]; all.push_back(e); if (e.what == PhoneEvent::Deliver) f.cash -= e.money; }
    }
    void run(float seconds) { for (float t = 0; t < seconds; t += 0.25f) step(0.25f); }
};

// Everything the script and the desk ask for, made true.
static PhoneFacts everything() {
    PhoneFacts f;
    const auto want = [&](const std::string& need) {
        std::string w = need;
        for (char& c : w) if (c == '|') c = ' ';
        std::istringstream in(w);
        while (in >> w) { if (w[0] == '!') continue; const size_t c = w.rfind(':'); int& n = f[w.substr(0, c)]; n = std::max(n, c == std::string::npos ? 1 : std::atoi(w.c_str() + c + 1)); }
    };
    for (const PhoneLine& l : phoneScript()) want(l.need);
    for (const PhoneReport& r : phoneReports()) want(r.fact);
    for (auto i = f.begin(); i != f.end();) if (i->first.compare(0, 5, "said.") == 0 || i->first == "day" || i->first == "cash" || i->first == "stars") i = f.erase(i); else ++i;
    return f;
}

static bool plain(const std::string& t) { for (char c : t) if (c < 32 || c > 126) return false; return t.find("  ") == std::string::npos && (t.empty() || (t.front() != ' ' && t.back() != ' ')); }

static void words() {
    std::printf("-- the words\n");
    const auto& script = phoneScript();
    std::set<std::string> keys, seen; int bad = 0, longAnswers = 0, replies = 0; size_t longest = 0, letters = 0;
    std::map<std::string, int> known;
    // The words phoneFacts() can say, and those the handset adds.
    for (const char* k : { "cab", "courier", "parcels", "bus", "papers", "tow", "guide", "photo", "race", "trial", "harbour", "finds", "cards" }) for (const char* e : { ".done", ".failed", ".level" }) known[std::string(k) + e] = 1;
    for (const char* k : { "jobs.done", "jobs.failed", "reputation", "found", "busted", "wasted", "bought", "places", "districts", "cars", "trains", "buses", "cabs", "swims", "lost", "moststars", "walked", "driven", "night", "wet", "highest", "fastest", "goals", "day", "stars", "cash", "photo.stars", "photo.found" }) known[k] = 1;
    for (const char* k : { "hole", "nunn", "rosa", "keys", "ferry", "the.doors", "grey.hat", "fortieth", "four.hundred", "winding", "petition", "reports", "spare", "front.page", "extra", "famous", "letters", "damp", "night.shift", "cat", "third.line", "librarian", "six.tuns", "summons", "city.crake", "lights", "ten.to", "all.stops", "all.hands", "last.offer", "last.page", "s.commuter", "s.umbrella", "s.fish", "s.chess", "s.overdue", "s.dog", "s.guard", "s.juror", "s.sax", "s.couple", "s.cook", "s.ring", "s.minutes", "s.poet", "s.boat" }) known[std::string("story.") + k] = 1;
    for (const char* k : { "print", "hold", "court", "open" }) known[std::string("flag.") + k] = 1;
    for (const PhoneLine& l : script) { known[std::string("said.") + l.key] = 1; for (size_t i = 0; i < l.answers.size(); ++i) known[std::string("said.") + l.key + "." + std::to_string(i)] = 1; }
    std::string strange;
    const auto needs = [&](std::string w) {
        for (char& c : w) if (c == '|') c = ' ';
        std::istringstream in(w);
        while (in >> w) { if (w[0] == '!') w = w.substr(1); w = w.substr(0, w.rfind(':')); if (!known.count(w)) strange += " " + w; }
    };
    for (const PhoneLine& l : script) {
        keys.insert(l.key); needs(l.need); seen.insert(l.text);
        bad += !plain(l.text) || l.text.empty(); longest = std::max(longest, l.text.size()); letters += l.text.size();
        for (const PhoneAnswer& a : l.answers) { bad += !plain(a.say) || !plain(a.reply) || a.say.empty(); longAnswers += a.say.size() > 30; ++replies; letters += a.say.size() + a.reply.size(); }
    }
    for (const PhoneReport& r : phoneReports()) { needs(r.fact); bad += !plain(r.head) || !plain(r.body); longest = std::max(longest, std::strlen(r.body)); seen.insert(r.head); letters += std::strlen(r.body); }
    for (const PhoneFiller& r : phoneFiller()) { bad += !plain(r.head) || !plain(r.body); seen.insert(r.head); letters += std::strlen(r.body); }
    std::printf("      %d letters written, %d answers, %d reports, %d small items, %.0f thousand characters\n", (int)script.size(), replies, (int)phoneReports().size(), (int)phoneFiller().size(), (double)letters / 1000);
    check(keys.size() == script.size() && seen.size() == script.size() + phoneReports().size() + phoneFiller().size(), "none twice", (double)seen.size());
    if (!strange.empty()) std::printf("      nobody knows:%s\n", strange.c_str());
    check(strange.empty(), "every need is a word the game can say", 0);
    check(bad == 0, "letters DevUI does not have, stray spaces", bad);
    check(longAnswers == 0, "answers too long for their button", longAnswers);
    check(longest < 236, "the longest piece, characters", (double)longest);
    int calls = 0;
    for (const PhonePerson& p : phonePeople()) if (p.need || std::string(p.name) == "Marina" || std::string(p.name) == "Reuben" || std::string(p.name) == "Counsel") calls += phoneCallLine(p.name, {}, 0).find("The line is open") != 0;
    check(calls == 11, "everybody in the book has something to say", calls);
}

static void life() {
    std::printf("-- a life\n");
    Life l;
    l.run(600);
    check(l.a.unread() >= 2 && l.a.unread() <= 5, "letters in the first ten minutes, nobody rung or met yet", l.a.unread());
    l.f.facts["cab.done"] = 1; l.f.cash += 18; l.step(0.25f); l.run(5);
    l.f.cash -= 9; l.run(1.5f); l.f.facts["bought"] = 1; l.run(5);            // the deed a moment after the money
    l.f.facts["busted"] = 1; l.run(1.2f); l.f.cash -= 50; l.run(5);           // the money a moment after the deed
    l.f.cash += 7; l.run(10);
    const std::string s = l.a.save();
    check(s.find("Cab fares") != std::string::npos && s.find("Across a counter") != std::string::npos && s.find("a fine") != std::string::npos && s.find("Paid in, cash") != std::string::npos, "the bank knows why, whichever came first", 1);
    check(s.find("New driver finds address") != std::string::npos && s.find("Newcomer meets police") != std::string::npos, "and the paper has heard", 1);
    check(l.line.contactCount() == 4, "the dispatcher is in the book", l.line.contactCount());
    // All of it at once: nobody may be flooded.
    Life m; m.run(5);
    m.f.facts = everything(); m.f.cash = 20000; m.f.day = 9; m.f.stars = 1; m.f.photoFound = 20; m.f.photoStars = 95;
    int most = 0, before = m.a.unread(); double t = 0; std::vector<int> per;
    for (int i = 0; i < 4 * 60; ++i) { m.run(60); t += 60; most = std::max(most, m.a.unread() - before); before = m.a.unread(); }
    check(most <= 4, "the most that came within a minute", most);
    const std::string all = m.a.save();
    int came = 0; std::string missing;
    for (const PhoneLine& q : phoneScript()) { if (all.find(std::string("said ") + q.key + " ") != std::string::npos) ++came; else missing += std::string(" ") + q.key; }
    std::printf("      not come by themselves:%s\n", missing.c_str());
    // An answer opens the rest: every letter with a door behind it is answered.
    std::string answered; std::istringstream in(all); std::string row;
    while (std::getline(in, row)) { if (row.compare(0, 5, "said ") == 0) { std::istringstream r(row); std::string w, k, n, rest; r >> w >> k >> n; std::getline(r, rest); row = w + " " + k + " 0" + rest; } answered += row + "\n"; }
    std::string error;
    check(m.a.load(answered, error), "an answered life can be read", 1);
    m.f.facts.erase("story.rosa"); m.run(60 * 90);
    const std::string end = m.a.save(); came = 0;
    for (const PhoneLine& q : phoneScript()) came += end.find(std::string("said ") + q.key + " ") != std::string::npos;
    check(came == (int)phoneScript().size(), "letters that can come, of all of them", came);
    // A game taken up half way: what is long past does not ring now.
    Life late; late.f.facts = m.f.facts; late.f.day = 9; late.run(20);
    const int first = late.a.unread(); late.run(1500);
    check(first == 0 && late.a.unread() < 30, "an old game with a new handset, letters that ring", late.a.unread());

    // Deliveries, the alarm, the timer.
    Life d; d.a.open(PhoneApp::Shop);
    DevUI ui; ui.initMeasured(1);
    const auto key = [&](Life& q, int what) { PhoneInput n; if (what == 0) n.ui.navActivate = true; if (what == 1) n.ui.navDown = true; if (what == 2) n.ui.navRight = true; if (what == 3) n.back = true; ui.begin(1920, 1080, {}); q.a.frame(ui, q.f, n, 1920, 1080, 0.05f); };
    for (int i = 0; i < 3; ++i) key(d, 0);
    check(d.a.app() == PhoneApp::Shop && d.a.depth() == 0, "three presses order a sandwich", d.a.depth());
    const int cash = d.f.cash; d.run(140);
    check(d.events[PhoneEvent::Deliver] == 1 && d.f.cash == cash - 9 && d.all.back().shop + d.all.front().shop == "Lucky Penny Delicatessen", "it comes and is paid for, dollars", cash - d.f.cash);
    d.run(3); check(d.a.save().find("Lucky Penny Delicatessen") != std::string::npos, "and is on the statement by name", 1);
    d.a.open(PhoneApp::Shop); for (int i = 0; i < 3; ++i) key(d, 0);
    d.f.cash = 2; d.run(140); check(d.events[PhoneEvent::Deliver] == 1, "no money, no sandwich", d.events[PhoneEvent::Deliver]);
    d.a.open(PhoneApp::Clock); key(d, 0);
    int rang = 0; float at = 0;
    for (int i = 0; i < 4 * 60 * 24; ++i) { const int b = d.events[PhoneEvent::Alarm]; d.step(0.25f); if (d.events[PhoneEvent::Alarm] > b) { ++rang; at = d.f.hour; } }
    check(rang == 1 && std::fabs(at - 7) < 0.05f, "the alarm: once a day, at seven", at);

    // Calls.
    Life c; c.a.open(PhoneApp::Calls); key(c, 0); c.run(0.5f);
    check(c.line.phase() == PhonePhase::Dialing && c.a.depth() == 1, "a call is made from the list", 1);
    c.run(2); key(c, 0); c.run(1);
    check(c.line.phase() == PhonePhase::Idle && c.a.depth() == 0, "and hung up", c.a.depth());
    c.a.close(); c.line.close(); c.run(1); c.line.ring(1); c.run(8);
    check(c.a.save().find("call 2") != std::string::npos, "a missed one is written down", 1);
    c.line.ring(1); c.run(0.5f); c.a.open(); ui.begin(1920, 1080, {}); c.a.frame(ui, c.f, {}, 1920, 1080, 1);
    check(c.a.app() == PhoneApp::Calls && c.a.depth() == 1, "taken out while it rings, it shows who", 1);
    key(c, 0); c.run(0.5f); check(c.line.phase() == PhonePhase::Call, "and answers", 1);
}

static void trains() {
    std::printf("-- the trains\n");
    const auto t0 = std::chrono::steady_clock::now();
    phoneTrains(0);
    std::printf("      the first look takes %.1f ms\n", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
    int boards = 0, wrong = 0, empty = 0, unsorted = 0; float worst = 0;
    for (double now : { 0.0, 1234.5, 86400.0 * 3 + 777, -50.0 }) {
        const std::vector<PhoneStop> all = phoneTrains(now);
        check(all.size() == 12, "stations with a board", (double)all.size());
        size_t at = 0;
        for (int st = 0; st < nysub::kStations + nyel::kStations; ++st) {
            if (st < nysub::kStations && !nysub::kStation[st].stops()) continue;
            const PhoneStop& s = all[at++];
            empty += s.due.empty();
            for (size_t i = 0; i < s.due.size(); ++i) {
                ++boards;
                if (i) unsorted += s.due[i].seconds < s.due[i - 1].seconds;
                // At that second some train stands there, and it was not there four seconds before.
                bool there = false;
                for (int k = 0; k < nysub::kTrains; ++k) {
                    const auto where = [&](double t) { return st < nysub::kStations ? nysub::car(t, k, 0).station : k < nyel::kTrains ? nyel::car(t, k, 0).station : -1; };
                    const int id = st < nysub::kStations ? st : st - nysub::kStations;
                    if (where(now + s.due[i].seconds + 1) == id && where(now + s.due[i].seconds - 5) != id) there = true;
                }
                wrong += !there; worst = std::max(worst, s.due[i].seconds);
            }
        }
    }
    check(wrong == 0, ("of " + std::to_string(boards) + " trains promised, that did not come").c_str(), wrong);
    check(empty == 0 && unsorted == 0, "boards empty or out of order", empty + unsorted);
    const PhoneStop term = phoneTrains(0)[2];
    std::printf("      %s: to %s in %.0f s, to %s in %.0f s\n", term.name.c_str(), term.due[0].to.c_str(), term.due[0].seconds, term.due[1].to.c_str(), term.due[1].seconds);
}

static PhotoAlbum album() {
    PhotoAlbum a;
    for (int i = 0; i < 9; ++i) {
        PhotoShot s; s.title = i % 2 ? "Harlan Terminal, three people and one animal" : "A pigeon before St Aldric's Cathedral, a crowd of people"; s.file = "photo_1_0912_" + std::to_string(i); s.points = 50 + i * 5; s.hour = (float)(6 + i * 2); s.sky = i % 8; s.stars = i % 4; s.subject = i * 5; s.horizon = -0.2f;
        s.marks = { { 0, -.2f, .3f, .6f, .6f }, { 1, .3f, -.3f, .10f, .40f }, { 1, -.5f, -.35f, .08f, .3f }, { 2, .6f, -.6f, .12f, .12f } };
        a.shots.push_back(s);
    }
    a.stars[0] = 2; a.stars[7] = 3;
    return a;
}

static void screens(const char* dir) {
    std::printf("-- the pages\n");
    Life l; l.album = album(); l.run(5); l.f.facts = everything(); l.f.cash = 2450; l.f.day = 3; l.f.marker = true; l.f.markerName = "St Aldric's Cathedral"; l.f.markerPos = Vec3(-90, 0, -480);
    for (int i = 0; i < 12; ++i) { l.f.facts["cab.done"] += 1; l.f.cash += 14 + i * 3; l.run(100); l.f.facts["bought"] += 1; l.f.cash -= 9 + i; l.run(100); }
    std::string kept = l.a.save(), error;
    kept.insert(kept.rfind("end\n"), "note 2 Ask Rosa about the third barrel. Buy a light bulb for Mrs Okafor. The clock at the terminal runs two seconds slow, leave it. Umbrella.\nnote 3 Fourth gear.\norder 1 9 60 Bacon, egg and cheese\nfrom Lucky Penny Delicatessen\n");
    l.a.load(kept, error); l.f.sky = 4; l.f.degrees = 8; l.f.coming = 1; l.f.comingIn = 300;
    const struct { int w, h; } size[] = { { 1280, 720 }, { 1600, 900 }, { 1920, 1080 }, { 2560, 1080 }, { 3440, 1440 } };
    int looks = 0, bad = 0, wrongApp = 0, cut = 0; std::set<std::wstring> dots; std::string first; Dice d{ 3 };
    for (Lang tongue : { Lang::English, Lang::Russian }) for (const auto& z : size) for (float k : { 0.6f, 0.85f, 1.0f, 1.25f, 1.5f, 9.0f }) {
        language() = tongue;
        const float scale = std::min({ k * std::max(1.0f, (float)z.h / 1080.0f), (float)z.w / (92 * 7.7f), (float)z.h / (27 * 16.4f) });
        DevUI ui; ui.initMeasured(scale);
        const bool paint = dir && z.w == 1920 && k == 1.25f;
        const auto see = [&](const std::string& what, const PhoneInput& n, bool save_ = false) {
            const uiwords::Seen q = uiwords::look(ui, (float)z.w, (float)z.h, [&] { l.a.frame(ui, l.f, n, (float)z.w, (float)z.h, 0.1f); });
            if (q.cut) { cut += q.cut; dots.insert(q.shortened); }
            ++looks;
            if (!q.fine()) { ++bad; if (first.empty()) { first = what + (tongue == Lang::Russian ? " ru " : " en ") + std::to_string(z.w) + " at " + std::to_string(scale) + ": "; for (wchar_t c : q.where) first += (char)c; } }
            if (save_ && paint) uipic::save(uipic::draw(ui, uipic::fitted(uipic::Picture(), z.w, z.h)), std::string(dir) + "/phone_" + what + (tongue == Lang::Russian ? "_ru" : "") + ".png");
        };
        for (int app = 0; app < kPhoneApps; ++app) {
            const std::string name = phoneAppName((PhoneApp)app);
            l.a.open((PhoneApp)app);
            for (int i = 0; i < 12; ++i) { ui.begin(z.w, z.h, {}); l.a.frame(ui, l.f, {}, (float)z.w, (float)z.h, 0.1f); }       // it has to be up
            see(name, {}, true);
            // Down the page, into it, down again, in again, and out.
            PhoneInput down, in, right; down.ui.navDown = true; in.ui.navActivate = true; right.ui.navRight = true;
            if (app == (int)PhoneApp::Home) { for (int i = 0; i < 15; ++i) see(name, right); continue; }
            const auto quiet = [&] { for (int i = 0; i < 40 && l.line.phase() != PhonePhase::Idle && l.line.phase() != PhonePhase::Closed; ++i) { l.line.hangup(); l.line.decline(); l.step(0.1f); } };
            for (int level = 0; level < 3; ++level) {
                for (int i = 0; i < 14; ++i) { l.step(0.02f); see(name, down); }
                quiet();
                l.a.open((PhoneApp)app); for (int i = 0; i < 12; ++i) { ui.begin(z.w, z.h, {}); l.a.frame(ui, l.f, {}, (float)z.w, (float)z.h, 0.1f); }
                for (int i = 0; i < level + (app == (int)PhoneApp::Notes); ++i) see(name, down);
                see(name, in); see(name + "2", {}, level == 1);
                if (level) { for (int i = 0; i < 9; ++i) see(name, down); }
                see(name, in); see(name + "3", {}, level == 2); see(name, right);
                if (app >= (int)PhoneApp::Ledge) for (int i = 0; i < 60; ++i) { PhoneInput r; r.ui.navLeft = d.of(3) == 0; r.ui.navRight = d.of(3) == 0; r.ui.navDown = d.of(4) == 0; r.ui.navUp = d.of(4) == 0; see(name, r); }
                if (app == (int)PhoneApp::Ledge || app == (int)PhoneApp::Rounds) see(name + "4", {}, level == 0);
                wrongApp += (int)l.a.app() != app; quiet();
            }
        }
        // A letter in the pocket.
        Life b; b.a.report("x", "y"); b.f.facts["cab.done"] = 1; for (int i = 0; i < 900 && b.a.m_banners.empty(); ++i) b.step(0.25f); b.run(1);
        const uiwords::Seen q = uiwords::look(ui, (float)z.w, (float)z.h, [&] { b.a.banner(ui); }); ++looks; bad += !q.fine() || q.lines.size() < 2;
    }
    language() = Lang::English;
    std::printf("      shortened %d times, %zu different:", cut, dots.size()); int n_ = 0; for (const std::wstring& w : dots) if ((w.size() < 24 || w[w.size() / 2] > 128) && n_++ < 60) { std::string u; for (wchar_t c : w) { if (c < 128) u += (char)c; else if (c < 0x800) { u += (char)(0xC0 | c >> 6); u += (char)(0x80 | (c & 63)); } } std::printf(" [%s]", u.c_str()); } std::printf("\n");
    check(wrongApp == 0, "strayed into another app", wrongApp);
    if (!first.empty()) std::printf("      %s\n", first.c_str());
    check(bad == 0, ("of " + std::to_string(looks) + " looks, with something cut, off or over").c_str(), bad);
}

static void hands() {
    std::printf("-- keys and mouse\n");
    DevUI ui; ui.initMeasured(1.3f);
    Life l; l.album = album();
    std::vector<JobMark> marks; l.a.trace = &marks;
    const auto go = [&](PhoneInput n) { ui.begin(1920, 1080, {}); marks.clear(); l.a.frame(ui, l.f, n, 1920, 1080, 0.1f); };
    const auto find = [&](const char* text, bool last, PhoneInput& n) {
        const std::wstring w(text, text + std::strlen(text)); bool ok = false;
        for (const JobMark& m : marks) if (m.what == JobMark::Text && m.s == w) { n.ui.mouseX = 0.5f * (m.x0 + m.x1); n.ui.mouseY = 0.5f * (m.y0 + m.y1); n.ui.mouseClicked = n.ui.mouseDown = true; ok = true; if (!last) return true; }
        return ok;
    };
    int byKeys = 0, byMouse = 0, left = 0, leftMouse = 0;
    for (int app = 1; app < kPhoneApps; ++app) {
        l.a.open(); for (int i = 0; i < 12; ++i) go({});
        for (int guard = 0; guard < 40 && l.a.app() == PhoneApp::Home; ++guard) {     // walk until it is the right one
            PhoneInput in; in.ui.navActivate = true; go(in);
            if (l.a.app() == (PhoneApp)app) break;
            PhoneInput b; b.back = true; while (l.a.app() != PhoneApp::Home) go(b);
            PhoneInput r; r.ui.navRight = true; go(r);
        }
        byKeys += l.a.app() == (PhoneApp)app;
        PhoneInput b; b.back = true; go(b); left += l.a.app() == PhoneApp::Home;
        go({}); PhoneInput m;
        if (find(phoneAppName((PhoneApp)app), false, m)) go(m);
        byMouse += l.a.app() == (PhoneApp)app;
        go({}); PhoneInput h; if (find("Home", true, h)) go(h);
        leftMouse += l.a.app() == PhoneApp::Home;
    }
    check(byKeys == 15 && left == 15, "apps reached and left with keys", std::min(byKeys, left));
    check(byMouse == 15 && leftMouse == 15, "apps reached and left with the mouse", std::min(byMouse, leftMouse));
    PhoneInput b; b.back = true; go(b);
    check(!l.a.isOpen() && l.line.phase() == PhonePhase::Closed, "and it goes back into the pocket", 1);
    // Writing a note with nothing but arrows and Enter, then with letters of one's own.
    l.a.open(PhoneApp::Notes); for (int i = 0; i < 12; ++i) go({});
    PhoneInput in; in.ui.navActivate = true; PhoneInput dn; dn.ui.navDown = true; PhoneInput rt; rt.ui.navRight = true;
    go(in); go(dn); go(rt); go(in); go(rt); go(in);
    PhoneInput t; t.typed = " two"; go(t);
    PhoneInput done; go({}); find("Done", false, done); go(done);
    check(l.a.save().find("Bc two") != std::string::npos, "a note is written", 1);
    // Presses at random for a long time: limits hold and nothing falls over.
    Dice d{ 21 }; Life r; r.album = album(); r.f.facts = everything(); int opens = 0; std::set<int> been;
    for (int i = 0; i < 60000; ++i) {
        PhoneInput n; auto p = [&](int k) { return d.of(k) == 0; };
        n.ui.mouseX = d.in(1300, 1950); n.ui.mouseY = d.in(-20, 1100); n.ui.mouseClicked = p(6); n.ui.wheel = p(9) ? d.in(-2, 2) : 0;
        n.ui.navUp = p(6); n.ui.navDown = p(4); n.ui.navLeft = p(7); n.ui.navRight = p(6); n.ui.navActivate = p(5); n.back = p(25); if (p(20)) n.typed = "a.b"; n.erase = p(30);
        if (!r.a.isOpen()) { r.a.open((PhoneApp)d.of(kPhoneApps)); ++opens; }
        if (p(300)) r.f.cash += d.of(2000) - 900;
        if (p(400)) r.line.ring(d.of(3));
        r.f.marker = !p(3); r.f.album = p(50) ? nullptr : &r.album; r.f.line = p(200) ? nullptr : &r.line; r.f.shops = p(60) ? nullptr : &g_shops; r.f.places = p(60) ? nullptr : &g_places;
        r.step(0.1f);
        ui.begin(1920, 1080, {}); r.a.frame(ui, r.f, n, 1920, 1080, 0.05f);
        been.insert((int)r.a.app() * 10 + r.a.depth());
    }
    check(been.size() > 24, "sixty thousand random presses; different pages seen", (double)been.size());

    std::printf("-- kept\n");
    std::string error; const std::string saved = r.a.save();
    PhoneApps a; const bool ok = a.load(saved, error) && a.save() == saved;
    if (!ok) { const std::string c = a.save(); size_t i = 0; while (i < c.size() && c[i] == saved[i]) ++i; std::printf("      [%s] became [%s]\n", saved.substr(i > 40 ? i - 40 : 0, 90).c_str(), c.substr(i > 40 ? i - 40 : 0, 90).c_str()); }
    check(ok, "kept and read back the same, characters", (double)saved.size());
    check(!a.load("person-photos 1\nend\n", error) && a.save() == saved, "something else's text changes nothing", 1);
    check(!a.load("person-handset 9\nend\n", error) && a.save() == saved, "nor does a newer game's", 1);
    int harm = 0, took = 0; uint32_t seed = 5;
    for (int i = 0; i < 6000; ++i) {
        PhoneApps q; const std::string before = q.save();
        const bool good = q.load(uitest::damage(saved, seed), error);
        took += good; harm += !good && q.save() != before;
        PhoneApps again; const std::string one = q.save(); const bool bad = !again.load(one, error) || again.save() != one; harm += bad;
        if (bad) { const std::string two = again.save(); size_t k = 0; while (k < one.size() && one[k] == two[k]) ++k; std::printf("      [%s] became [%s]\n", one.substr(k > 50 ? k - 50 : 0, 90).c_str(), two.substr(k > 50 ? k - 50 : 0, 90).c_str()); }
        if (i % 10 == 0 && good) { Life z; z.a = q; for (int app = 0; app < kPhoneApps; ++app) { z.a.open((PhoneApp)app); z.step(1); for (int k = 0; k < 3; ++k) { PhoneInput n; n.ui.navActivate = k > 0; ui.begin(1920, 1080, {}); z.a.frame(ui, z.f, n, 1920, 1080, 0.1f); } } }
    }
    check(harm == 0, ("chewed 6000 times, " + std::to_string(took) + " still read; harm done").c_str(), harm);
}

static void games() {
    std::printf("-- the games\n");
    DevUI ui; ui.initMeasured(1);
    double ledge = 0, idle = 0, rounds = 0; int worst = 9999, most = 0;
    for (int run = 0; run < 20; ++run) {
        for (bool play : { true, false }) {                 // a player who looks up, and one who does not
            Life l; l.f.clock += run * 13; l.step(0.1f); l.a.open(PhoneApp::Ledge);
            PhoneInput go; go.ui.navActivate = true;
            float t = 0;
            for (; t < 400; t += 1 / 30.0f) {
                PhoneInput n = t == 0 ? go : PhoneInput{};
                const auto& q = l.a.m_ledge;
                if (play && q.on && (int)(t * 30) % 4 == 0) {
                    float value[7] = {};
                    for (const auto& b : q.f) { const int x = std::min(std::max((int)std::lround(b.x), 0), 6); if (b.kind == 2) { if (b.y > 0.45f) value[x] -= 50; } else value[x] += (b.kind ? 5.0f : 1.0f) * b.y; }
                    int best = (int)q.x; for (int i = 0; i < 7; ++i) if (value[i] - 0.1f * std::fabs((float)i - q.x) > value[best] - 0.1f * std::fabs((float)best - q.x)) best = i;
                    n.ui.navRight = best > (int)q.x; n.ui.navLeft = best < (int)q.x;
                }
                ui.begin(1280, 720, {}); l.a.frame(ui, l.f, n, 1280, 720, 1 / 30.0f);
                if (q.over) break;
            }
            (play ? ledge : idle) += t / 20;
        }
        Life l; l.f.clock += run * 13; l.step(0.1f); l.a.open(PhoneApp::Rounds);
        PhoneInput go; go.ui.navActivate = true; ui.begin(1280, 720, {}); l.a.frame(ui, l.f, go, 1280, 720, 0.1f);
        auto& q = l.a.m_rounds;
        while (q.on && q.turn < 2000) {                     // always to the one that will stop first, unless another is on the way
            int to = -1; float need = 1e9f;
            for (int i = 0; i < 25; ++i) if (q.left[i] >= 0 && i != q.y * 5 + q.x) { const float s = (float)q.left[i] + 0.6f * (float)(std::abs(i % 5 - q.x) + std::abs(i / 5 - q.y)); if (s < need) { need = s; to = i; } }
            const int dx = to % 5 - q.x, dy = to / 5 - q.y;
            const bool side = dx && (!dy || q.left[q.y * 5 + q.x + (dx > 0 ? 1 : -1)] >= 0);
            PhoneInput n; (side ? dx > 0 ? n.ui.navRight : n.ui.navLeft : dy > 0 ? n.ui.navDown : n.ui.navUp) = true;
            ui.begin(1280, 720, {}); l.a.frame(ui, l.f, n, 1280, 720, 0.1f);
        }
        rounds += q.turn / 20.0; worst = std::min(worst, q.turn); most = std::max(most, q.turn);
    }
    check(ledge > 45 && ledge < 395 && idle < 0.7 * ledge, "seconds a pigeon that looks up lasts on the ledge", ledge);
    std::printf("      one that does not: %.0f\n", idle);
    check(worst >= 30 && most < 2000, "steps a simple keeper manages before a clock stops, on average", rounds);
}

static void facts() {
    std::printf("-- the facts\n");
    JobCareer c; Journal j; StoryBook s;
    c.record[(int)JobKind::Cab].done = 3; c.record[(int)JobKind::TimeTrial].failed = 1; c.reputation = 44; j.add(Stat::Busted, 2); j.add(Stat::Walked, 5400); s.done = { "hole", "s.dog" }; s.flags = { "print" }; s.mission = "nunn";
    PhoneFacts f; phoneFacts(f, &c, &j, &s);
    check(f["cab.done"] == 3 && f["trial.failed"] == 1 && f["busted"] == 2 && f["walked"] == 5 && f["story.s.dog"] && f["flag.print"] && f["now.nunn"] && f["reputation"] == 44, "career, journal and story in words", (double)f.size());
    check(phoneHolds(f, "cab.done:3 !cab.done:4 story.rosa|story.hole") && !phoneHolds(f, "cab.done:4") && phoneHolds(f, ""), "needs are read right", 1);
    phoneFacts(f, nullptr, nullptr, nullptr); check(f.empty(), "without any of them, nothing", 0);
}

int main(int argc, char** argv) {
    language() = Lang::English;
    const auto t0 = std::chrono::steady_clock::now();
    words(); facts(); games(); life(); trains(); hands();
    screens(argc > 2 && !std::strcmp(argv[1], "-pictures") ? argv[2] : nullptr);
    std::printf("%s, %d failed, %.1f s\n", g_failed ? "NOT GOOD" : "all good", g_failed, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
    return g_failed != 0;
}
