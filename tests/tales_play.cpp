// =============================================================================
//  tales_play.cpp - can the twelve tales be lived through, every way they go?
//
//      tales_play script       what is written: every place, paper, flag and name is there
//      tales_play places       every place: its own floor, room for two, a way there on foot
//      tales_play horn chess   these tales, played three times over with other answers
//      tales_play torn         saves cut, scribbled on and read back
//      tales_play cost         what a frame costs, with nothing in hand and in every step
//
//  Each part stands by itself and takes well under a minute; without a word: all of
//  them, one after another. The city is the real one and so are pavements, traffic
//  rules, trains, the ferry and doors. See tales_bot.h for whoever plays.
//
//  Build: the files of story_play.cpp, src\game\CityRides.cpp, src\game\TrainRide.cpp
//  and src\game\Tales*.cpp without the screens (TalesScreen, TalesNotebook,
//  TalesPapers, TalesProps).
// =============================================================================
#include "tales_bot.h"
#include "ny_walk.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <sstream>
using namespace pm;

static int g_failed = 0;
static void check(bool ok, const char* what, double got) {
    std::printf("  %s  %-66s %.3f\n", ok ? "ok  " : "FAIL", what, got);
    g_failed += !ok;
}
static TalesCity c;
static const std::vector<Tale>& all() { return TaleScript::get().tales; }

template <class F> static void everyLine(const TaleStep& s, F f) {
    for (const TaleLine& l : s.lines) f(l);
    for (const TaleLine& l : s.onWay) f(l);
    for (const TaleOption& o : s.options) for (const TaleLine& l : o.reply) f(l);
    for (const TaleStop& o : s.stops) for (const TaleLine& l : o.lines) f(l);
    for (const TaleRound& r : s.rounds) for (const TaleOption& o : r.options) for (const TaleLine& l : o.reply) f(l);
}

// ===================================== the text ====================================
static void script() {
    std::printf("[the script]\n");
    static const char* const acts[] = { "stand", "window", "arms folded", "pockets", "on hips", "phone", "call", "paper", "cup", "lean", "bags", "strap", "pole", "wait", "gaze", "photo", "talk", "clap", "bow", "sit", "sit crossed", "sit phone", "sit paper",
        "sit book", "sit talk", "sit table", "sit eat", "sit drink", "sit read", "sit type", "sit stool", "sit steps", "sit doze", "counter", "wipe", "till", "cook", "sweep", "tray", "barber", "shelf", "sax", "violin", "buckets", "guitar", "dance",
        "dribble", "stretch", "box", "kneel" };
    const TaleScript& s = TaleScript::get();
    TaleWorld w;
    w.build(c.story, c.city, c.parts);
    for (const std::string& e : s.errors) std::printf("      %s\n", e.c_str());
    check(s.errors.empty(), "lines that do not read", (double)s.errors.size());
    int missions = 0, steps = 0, spoken = 0, words = 0, odd = 0, noPlace = 0, noKey = 0, unread = 0, longest = 0, shape = 0, crowded = 0, badAct = 0, papers = 0, pages = 0, letters = 0;
    std::set<std::string> flags, keys, needs, names, places;
    std::set<int> looks;
    std::map<std::string, std::string> said;
    int twice = 0;
    auto text = [&](const Tale& t, const std::string& x, size_t most) {
        if (x.size() > most) { longest = std::max(longest, (int)x.size()); std::printf("      %d letters, not %d: %.70s\n", (int)x.size(), (int)most, x.c_str()); }
        letters += (int)x.size();
        words += (int)std::count(x.begin(), x.end(), ' ') + 1;
        bool bad = x.empty() || x.find("  ") != std::string::npos || x.front() == ' ' || x.back() == ' ';
        for (char k : x) bad = bad || (k != '\n' && (k < 32 || k > 126));
        if (bad) { ++odd; std::printf("      odd in %s: '%s'\n", t.key.c_str(), x.c_str()); }
    };
    auto where = [&](const std::string& p) { places.insert(p); if (!w.knows(p)) { ++noPlace; std::printf("      no place '%s'\n", p.c_str()); } };
    auto need = [&](const Tale& t, const std::string& n) {
        std::string x = n;
        for (char& k : x) if (k == ',' || k == '/' || k == '!') k = ' ';
        std::istringstream in(x);
        while (in >> x) needs.insert(t.key + "|" + x);
    };
    for (const Tale& t : all()) {
        std::set<std::string> seenPapers, seenPages;
        missions += (int)t.missions.size();
        shape += t.missions.size() < 4 || t.missions.size() > 7 || t.endings.size() < 2 || t.blurb.empty();
        auto line = [&](const TaleLine& l, bool talk) {
            text(t, l.text, 235);
            need(t, l.need);
            spoken += talk;
            if (l.text.size() > 40 && !said.emplace(l.text, t.key).second) { ++twice; std::printf("      said twice: %s\n", l.text.c_str()); }
        };
        for (const TalePerson& p : t.people) {
            if (&p == &t.people[0]) continue;
            bool ok = false;
            for (const char* a : acts) ok = ok || p.act == a;
            badAct += !ok || !names.insert(p.name).second || !looks.insert(p.look).second;
            text(t, p.about, 330);
            for (const TaleLine& l : p.later) { need(t, l.need); text(t, l.text, 260); }
        }
        for (const TaleMission& m : t.missions) {
            keys.insert(t.key + "." + m.key);
            where(m.place);
            need(t, m.need);
            text(t, m.brief, 230);
            shape += m.steps.empty() || m.known.empty() || m.reward <= 0 || !t.missions.back().steps.size();
            for (const TaleLine& k : m.known) line(k, false);
            for (const TaleStep& q : m.steps) {
                ++steps;
                where(q.place);
                if (!q.from.empty()) where(q.from);
                need(t, q.need);
                text(t, q.goal, 150);
                everyLine(q, [&](const TaleLine& l) { line(l, true); });
                for (const TaleOption& o : q.options) { text(t, o.label, 120); ++spoken; if (!o.flag.empty()) flags.insert(t.key + "." + o.flag); }
                for (const TaleStop& o : q.stops) { where(o.place); text(t, o.prompt, 60); if (q.blind) text(t, o.hint, 170); }
                for (const TaleRound& r : q.rounds) {
                    text(t, r.text, 235);
                    ++spoken;
                    int sum = 0;
                    for (const TaleOption& o : r.options) { text(t, o.label, 120); ++spoken; sum += o.worth == 1 ? 1 : o.worth == 0 ? 10 : 100; }
                    shape += sum != 111;
                }
                const bool two = q.act == TaleAct::Listen || q.act == TaleAct::Calm;
                if ((two && (q.who < 1 || q.with < 1)) || (q.act == TaleAct::Round && q.stops.size() < 2) || (q.act == TaleAct::Calm && q.rounds.size() < 3) || (q.act == TaleAct::Hide && q.who < 1) || (q.act == TaleAct::Cab && q.who < 1)
                    || (q.act == TaleAct::Listen && q.onWay.empty()) || ((q.act == TaleAct::Follow || q.act == TaleAct::Chase || q.act == TaleAct::Sail) && (q.from.empty() || (q.act != TaleAct::Sail && q.who < 1)))
                    || (q.act == TaleAct::Choose && q.options.empty()) || (q.act == TaleAct::Talk && q.who < 1) || (q.act == TaleAct::Hand && q.hand == TaleHandKind::Lock && q.code.size() != 3)
                    || (q.act == TaleAct::Buy && (q.shop < 0 || q.item < 0))) { ++shape; std::printf("      half a step in %s: %s\n", m.key.c_str(), q.goal.c_str()); }
                if (!q.paper.empty()) { if (!t.paper(q.paper)) { ++noKey; std::printf("      no paper %s\n", q.paper.c_str()); } seenPapers.insert(q.paper); }
                if (!q.page.empty()) { if (!t.page(q.page)) { ++noKey; std::printf("      no page %s\n", q.page.c_str()); } seenPages.insert(q.page); }
            }
        }
        for (const TalePaper& p : t.papers) { ++papers; text(t, p.text, 460); text(t, p.title, 60); if (!seenPapers.count(p.key)) { ++unread; std::printf("      paper never shown: %s\n", p.key.c_str()); } }
        for (const TalePage& p : t.pages) { ++pages; text(t, p.text, 420); if (!seenPages.count(p.key)) { ++unread; std::printf("      page never written: %s.%s\n", t.key.c_str(), p.key.c_str()); } }
        for (const TaleMessage& g : t.messages) { need(t, g.need); text(t, g.text, 235); }
        for (const TaleTrace& r : t.traces) { need(t, r.need); where(r.place); for (const TaleLine& l : r.says) line(l, r.who > 0); shape += r.says.empty(); }
        for (const TaleEnding& e : t.endings) { need(t, e.need); text(t, e.text, 420); }
    }
    for (const std::string& n : needs) {
        const size_t cut = n.find('|');
        const std::string own = n.substr(0, cut) + "." + n.substr(cut + 1), other = n.substr(cut + 1);
        if (!flags.count(own) && !keys.count(own) && !flags.count(other) && !keys.count(other)) { ++noKey; std::printf("      nothing ever sets '%s'\n", n.c_str()); }
    }
    // Every question has at least one answer that somebody minds.
    for (const Tale& t : all()) for (const TaleMission& m : t.missions) for (const TaleStep& q : m.steps) {
        bool minded = q.options.empty();
        for (const TaleOption& o : q.options) minded = minded || o.flag.empty() || needs.count(t.key + "|" + o.flag) || q.options.size() < 3;
        if (!minded) { ++unread; std::printf("      nobody minds what is said to: %s\n", q.goal.c_str()); }
    }
    // Two people with an errand never wait on one spot, neither these nor the story's.
    for (size_t a = 0; a < all().size(); ++a) for (const TaleMission& m : all()[a].missions) {
        for (size_t b = a + 1; b < all().size(); ++b) for (const TaleMission& k : all()[b].missions)
            if (lengthXZ(w.place(m.place).person - w.place(k.place).person) < 1.2f && std::fabs(w.place(m.place).person.y - w.place(k.place).person.y) < 1.0f) { ++crowded; std::printf("      %s.%s and %s.%s both at %s\n", all()[a].key.c_str(), m.key.c_str(), all()[b].key.c_str(), k.key.c_str(), m.place.c_str()); }
        for (const StoryMission& k : StoryScript::get().missions)
            if (lengthXZ(w.place(m.place).person - w.place(k.place).person) < 1.2f && std::fabs(w.place(m.place).person.y - w.place(k.place).person.y) < 1.0f) { ++crowded; std::printf("      %s.%s and the story's %s both at %s\n", all()[a].key.c_str(), m.key.c_str(), k.key, m.place.c_str()); }
    }
    std::printf("      %d tales, %d missions, %d steps, %d people, %d places, %d spoken lines, %d words, %d papers, %d pages\n", (int)all().size(), missions, steps, (int)names.size(), (int)places.size(), spoken, words, papers, pages);
    check(all().size() == 12 && shape == 0, "tales of four to seven missions and two endings; half ones", shape);
    check(spoken >= 4000, "lines of speech", spoken);
    check(noPlace == 0, "places nobody knows", noPlace);
    check(noKey == 0, "papers, pages and conditions that lead nowhere", noKey);
    check(unread == 0, "papers, pages and questions that change nothing", unread);
    check(badAct == 0, "people with somebody else's name or face, or no way to stand", badAct);
    check(crowded == 0, "two people waiting on one spot", crowded);
    check(odd == 0, "letters the font does not have, stray spaces", odd);
    check(twice == 0, "lines that are said in two places", twice);
    check(longest == 0, "texts that are too long for where they stand", longest);
}

// ==================================== the places ====================================
// From the street in, floor by floor, as story_play.cpp does it: a lift that has been
// reached opens another. Only the places that the tales use, theirs and the story's.
static void places() {
    std::printf("[places]\n");
    TaleWorld w;
    const auto t0 = std::chrono::steady_clock::now();
    w.build(c.story, c.city, c.parts);
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    std::set<std::string> used;
    for (const Tale& t : all()) {
        for (const TaleMission& m : t.missions) { used.insert(m.place); for (const TaleStep& s : m.steps) { used.insert(s.place); if (!s.from.empty()) used.insert(s.from); for (const TaleStop& q : s.stops) used.insert(q.place); } }
        for (const TaleTrace& r : t.traces) used.insert(r.place);
    }
    used.insert("pier17");                                     // the way in for the whole river walk
    int bad = 0, second = 0, road = 0, apart = 0, idle = 0;
    std::map<std::pair<int, int>, std::vector<const StoryPlace*>> rooms;
    const std::vector<StoryPlace>& list = w.all().places();
    for (size_t i = 0; i < list.size(); ++i) {
        const StoryPlace& p = list[i];
        if (!used.count(p.key)) { idle += i + (size_t)w.own() >= list.size(); continue; }
        second += p.second;
        if (p.second) std::printf("      not in the district: %s\n", p.key.c_str());
        if (p.road) continue;
        float y;
        if (!p.ok || !w.stands(p.stand, 0.25f, y) || !w.stands(p.person, 0.25f, y)) { ++bad; std::printf("      no room at %s\n", p.key.c_str()); }
        const float d = lengthXZ(p.person - p.stand);
        if (d < 0.9f || d > 2.0f || std::fabs(p.person.y - p.stand.y) > 0.3f) { ++apart; std::printf("      too far or too near: %s %.2f\n", p.key.c_str(), d); }
        road += p.street && (c.walk.onRoadway(p.stand) || c.walk.onRoadway(p.person));
        rooms[{ (int)std::floor(p.stand.x / 80.0f), (int)std::floor(p.stand.z / 80.0f) }].push_back(&p);
    }
    int shut = 0, in = 0, kings = 0;
    for (auto& [cell, here] : rooms) {
        const float x = ((float)cell.first + 0.5f) * 80.0f;    // from the river walk the nearest pavement is First Avenue
        const Vec3 mid(x < 1000.0f ? std::min(x, 690.0f) : x, 0, ((float)cell.second + 0.5f) * 80.0f);
        for (const float R : { 75.0f, 130.0f }) {              // most lie by their own pavement; only the rest is worth the wide search
        if (R > 100.0f && here.empty()) break;
        NyDetail lid;
        for (const NyRect& q : nyWithout({ mid.x - R, mid.z - R, mid.x + R, mid.z + R }, c.parts.cuts))
            lid.solid(Vec3(0.5f * (q.x0 + q.x1), -0.25f, 0.5f * (q.z0 + q.z1)), Vec3(0.5f * (q.x1 - q.x0), 0.25f, 0.5f * (q.z1 - q.z0)));
        NyWalker walk(c.city, lid, mid - Vec3(R, 20, R), mid + Vec3(R, 300, R));
        walk.landX = -1e9f;
        std::vector<Vec3> from;
        // On the other bank one comes from the boat.
        if (mid.x > 1000.0f) { from.push_back(Vec3(nyharbour::kBankX + 3.0f, 0, nyharbour::kSlipZ)); kings += R < 100.0f ? (int)here.size() : 0; }
        else {
            std::vector<Vec3> all;
            for (const JobSpot& s : c.jobs.spots()) if (std::fabs(s.walk.x - mid.x) < R * 0.9f && std::fabs(s.walk.z - mid.z) < R * 0.9f) all.push_back(s.walk);
            std::sort(all.begin(), all.end(), [&](const Vec3& a, const Vec3& b) { return lengthXZ(a - here[0]->stand) < lengthXZ(b - here[0]->stand); });
            for (size_t i = 0; i < all.size() && from.size() < (R > 100.0f ? 3u : 1u); i += 4) from.push_back(all[i]);
        }
        std::set<const StoryPlace*> left(here.begin(), here.end());
        std::set<const NyPlace*> lifts;
        for (size_t i = 0; i < from.size() && !left.empty(); ++i) {
            walk.flood(from[i]);
            for (auto it = left.begin(); it != left.end();) it = walk.reached((*it)->stand, 0.6f) && walk.reached((*it)->person, 0.6f) ? left.erase(it) : std::next(it);
            for (const NyPlace& l : c.parts.places)
                if (l.use == NyUse::Lift && !lifts.count(&l) && std::fabs(l.pos.x - mid.x) < R - 2.0f && std::fabs(l.pos.z - mid.z) < R - 2.0f && walk.reached(l.pos, 0.6f)) { lifts.insert(&l); from.push_back(l.to); }
        }
        in += (int)(here.size() - left.size());
        here.assign(left.begin(), left.end());
        }
        // The river walk is one long street with few ways in: from whatever of it has been reached, along the water.
        for (auto it = here.begin(); it != here.end() && mid.x == 690.0f;) {
            const StoryPlace& p = **it;
            const Vec3 a = w.place("pier17").stand;
            const float z0 = std::min(a.z, p.stand.z) - 30.0f, z1 = std::max(a.z, p.stand.z) + 30.0f;
            NyDetail lid;
            for (const NyRect& q : nyWithout({ 720, z0, 850, z1 }, c.parts.cuts)) lid.solid(Vec3(0.5f * (q.x0 + q.x1), -0.25f, 0.5f * (q.z0 + q.z1)), Vec3(0.5f * (q.x1 - q.x0), 0.25f, 0.5f * (q.z1 - q.z0)));
            NyWalker quay(c.city, lid, Vec3(720, -20, z0), Vec3(850, 40, z1));
            quay.landX = -1e9f;
            quay.flood(a);
            if (quay.reached(p.stand, 0.6f) && quay.reached(p.person, 0.6f)) { ++in; it = here.erase(it); } else ++it;
        }
        for (const StoryPlace* p : here) { ++shut; std::printf("      cannot be walked to: %s %.1f %.1f %.1f\n", p->key.c_str(), p->stand.x, p->stand.y, p->stand.z); }
    }
    check(ms < 250, "worked out in, ms", ms);
    check(second == 0, "names that are not in the district", second);
    check(bad == 0, "without room for the player or for whoever waits", bad);
    check(apart == 0, "where the two could not talk", apart);
    check(road == 0, "in the roadway", road);
    check(shut == 0, "that cannot be walked to", shut);
    std::printf("      %d walked to, %d of them in Kings; %d of the tales' own are not used\n", in, kings, idle);
}

// ===================================== playing =====================================
struct Tally {
    std::set<std::string> heard, spoiled, cards, endings, whys;
    int saves = 0, differ = 0, unwanted = 0, stuck = 0, notFailed = 0, badRetry = 0, aside = 0, badAside = 0, money = 0, missions = 0, ends = 0, papers = 0, mail = 0;
    float longest = 0.0f;
    std::string slow, minutes;
};
static Tally g;
static Tales g_other;

static std::vector<TaleSpoil> spoils(const TaleStep& s) {
    using S = TaleSpoil;
    std::vector<S> v;
    switch (s.act) {
    case TaleAct::Reach: v = { S::Late, S::Died }; break;
    case TaleAct::Carry: v = { S::Rough }; if (s.slack > 0.0f) v.push_back(S::Late); break;
    case TaleAct::Follow: v = { S::Seen, S::Lost }; break;
    case TaleAct::Escape: v = { S::Caught }; break;
    case TaleAct::Chase: v = { S::Away }; break;
    case TaleAct::Protect: v = { S::Left }; break;
    case TaleAct::Listen: v = { S::Noticed }; break;
    case TaleAct::Photo: v = { S::Film }; break;
    case TaleAct::Round: if (s.slack > 0.0f) v = { S::Late }; break;
    case TaleAct::Hand: if (s.hand != TaleHandKind::Valves && s.hand != TaleHandKind::Lock) v = { S::Clumsy }; break;
    case TaleAct::Watch: case TaleAct::Hide: v = { S::Seen }; break;
    case TaleAct::Cab: v = { S::Rough }; if (s.slack > 0.0f) v.push_back(S::Late); break;
    default: break;
    }
    return v;
}
static void saved(Tales& s, const TaleFeed& f) {
    ++g.saves;
    const std::string text = s.save();
    std::string error;
    bool ok = g_other.load(text, error) && g_other.save() == text;
    TaleFeed still = f;
    still.dt = 0.0f;
    still.use = still.next = still.skip = false;
    still.choice = still.bought = -1;
    g_other.update(still);
    s.update(still);
    ok = ok && g_other.state().s.title == s.state().s.title && g_other.state().s.step == s.state().s.step && g_other.state().s.steps == s.state().s.steps;
    if (!ok && g.differ++ < 5) std::printf("      not the same again: %s step %d / %s step %d\n", s.book().mission.c_str(), s.book().step, g_other.book().mission.c_str(), g_other.book().step);
}

static bool playOne(TaleBot& p, int tale, int index, bool spoil) {
    Tales& s = p.s;
    const Tale& t = all()[(size_t)tale];
    const TaleMission& m = t.missions[(size_t)index];
    const std::string name = t.key + "." + m.key, before = s.save();
    if (s.tracked() != tale) s.track(tale);
    p.f.hour = std::fmod(m.hour0 + 0.1f, 24.0f);
    const int moneyBefore = p.money;
    int purses = 0, kept = -1, last = -1, wasAt = -1;
    float time = 0.0f, since = 0.0f, stepTime = 0.0f;
    std::string keptText;
    bool begun = false, aside = !spoil;
    std::set<int> pursed;
    for (; time < 9000.0f && stepTime < 4500.0f; time += p.f.dt, stepTime += p.f.dt) {
        p.frame();
        if (!s.mission()) {
            if (begun) break;
            const StoryPlace& q = s.world.place(m.place);
            p.reach(q);
            p.f.use = p.there(q, 1.0f) && s.state().s.prompt == "talk to " + t.people[(size_t)m.giver].name;
        } else {
            const int at = s.book().step;
            const TaleStep& st = m.steps[(size_t)at];
            const StoryPhase phase = s.state().s.phase;
            const std::string how = name + ":" + std::to_string(at) + ":";
            if (at != wasAt && p.spoil != TaleSpoil::None) { if (p.spoil != TaleSpoil::Shout && g.notFailed++ < 8) std::printf("      %s got past step %d though spoiled by %d\n", name.c_str(), wasAt, (int)p.spoil); p.spoil = TaleSpoil::None; }
            wasAt = at;
            if (phase == StoryPhase::Doing && p.spoil == TaleSpoil::None && spoil && p.inStep < 0.1f) {
                for (TaleSpoil why : spoils(st)) if (g.spoiled.insert(how + std::to_string((int)why)).second) { p.spoil = why; since = 0.0f; break; }
                for (int k = 0; k < 3 && st.act == TaleAct::Calm && p.spoil == TaleSpoil::None; ++k) if (g.spoiled.insert(how + "shout" + std::to_string(k)).second) { p.spoil = TaleSpoil::Shout; p.tries = k; since = 0.0f; }
            }
            if (p.spoil != TaleSpoil::None && phase == StoryPhase::Doing && (since += p.f.dt) > 2600.0f) {
                if (g.notFailed++ < 8) std::printf("      %s step %d does not fail by %d: %s\n", name.c_str(), at, (int)p.spoil, s.state().s.detail.c_str());
                p.spoil = TaleSpoil::None;
            }
            if (phase == StoryPhase::Failed) {
                p.f.health = 100.0f;
                if (p.spoil == TaleSpoil::None) {
                    if (g.unwanted++ < 12) std::printf("      %s step %d: '%s' though played well (%.0f s in)\n", name.c_str(), at, s.state().whyText.c_str(), p.inStep);
                    if (g.unwanted > 25) return false;
                } else g.whys.insert(s.state().whyText);
                p.spoil = TaleSpoil::None;
                stepTime = 0.0f;
                if (!aside) {                     // once: put it aside and take it up again
                    aside = true;
                    ++g.aside;
                    p.f.giveUp = true;
                    p.tick();
                    p.f.giveUp = false;
                    TaleBook a, b;
                    std::string e;
                    a.load(before, e); b.load(s.save(), e);
                    if (s.mission() || a.done != b.done || a.flags != b.flags || !b.mission.empty()) ++g.badAside;
                    begun = false;
                    p.on = nullptr;
                    last = kept = -1;
                    continue;
                }
                p.f.use = true;
                p.f.choice = -1;
                p.tick();
                p.f.use = false;
                p.on = nullptr;
                if (s.state().s.phase == StoryPhase::Failed || s.book().step != kept) ++g.badRetry;
                continue;
            }
        }
        const TaleMission* was = s.mission();
        const int step = s.book().step;
        p.tick();
        if (s.mission()) {
            if (!begun) time = 0.0f;
            begun = true;
            const int at = s.book().step;
            if (at != last) {
                last = at;
                stepTime = 0.0f;
                if (m.steps[(size_t)at].purse && pursed.insert(at).second) purses += m.steps[(size_t)at].purse;
                if (s.save() != keptText) {
                    keptText = s.save();
                    kept = at;
                    saved(s, p.f);
                    std::string e;
                    if (g.saves % 2 && s.state().s.phase == StoryPhase::Doing) { s.load(keptText, e); p.on = nullptr; }
                }
            }
            if (was && step == at && !s.state().s.line.empty()) g.heard.insert(t.key + s.state().s.line);
        }
        TaleCard card;
        if (s.takeCard(card)) g.cards.insert(card.title);
        g.papers += s.takePaper() != nullptr;
        while (s.takeMessage(nullptr)) ++g.mail;
    }
    p.out();
    p.spoil = TaleSpoil::None;
    if (!s.book().finished(t, index)) {
        if (g.stuck++ < 8) std::printf("      %s does not end: step %d, %s, at %.0f %.0f %.0f, '%s' '%s'\n", name.c_str(), s.book().step, s.state().s.objective.c_str(), p.f.pos.x, p.f.pos.y, p.f.pos.z, s.state().s.detail.c_str(), s.state().whyText.c_str());
        s.putAside();
        return false;
    }
    ++g.missions;
    if (!spoil) {
        if (time > g.longest) { g.longest = time; g.slow = name; }
        if (p.variant == 1) { char b[64]; std::snprintf(b, sizeof b, " %s %.1f", m.key.c_str(), time / 60.0f); g.minutes += b; }
        if (p.money - moneyBefore != m.reward + purses) { ++g.money; std::printf("      %s paid %d, not %d and %d\n", name.c_str(), p.money - moneyBefore, m.reward, purses); }
    }
    return true;
}

// Everything that is there now to be read, or has something to say. It is only looked
// at here: how one gets to it is for places().
static int look(TaleBot& p, int tale) {
    Tales& s = p.s;
    const Tale& t = all()[(size_t)tale];
    const TaleFeed was = p.f;
    int silent = 0;
    for (const TaleTrace& r : t.traces) {
        if (!s.book().holds(t.key, r.need)) continue;
        bool fresh = false;
        for (const TaleLine& l : r.says) fresh = fresh || (s.book().holds(t.key, l.need) && !g.heard.count(t.key + l.text));
        if (!fresh) continue;
        const StoryPlace& q = s.world.place(r.place);
        p.f = TaleFeed();
        p.f.dt = 0.1f;
        p.f.hour = std::fmod(r.hour0 + 0.05f, 24.0f);
        p.f.pos = q.stand;
        s.update(p.f);
        for (const TaleProp& k : s.state().props) if (r.who > 0 ? k.who == r.who && k.look == t.people[(size_t)r.who].look : k.thing == r.thing) p.f.pos = Vec3(k.pos.x, q.stand.y, k.pos.z) + normalize(q.stand - k.pos) * 0.3f;
        s.update(p.f);
        p.f.use = s.state().s.prompt.rfind(r.who > 0 ? "a word with" : "read it", 0) == 0;
        for (int i = 0; i < 1200; ++i) {
            s.update(p.f);
            p.f.use = false;
            if (!s.state().s.line.empty()) g.heard.insert(t.key + s.state().s.line); else if (i > 3) break;
        }
        bool ok = true;
        for (const TaleLine& l : r.says) ok = ok && (!s.book().holds(t.key, l.need) || g.heard.count(t.key + l.text));
        // Whoever has an errand for one says nothing else; that is so, and not a fault.
        if (!ok) { ++silent; if (g_failed < 90 && s.next(tale) < 0) std::printf("      nobody can read or hear %s at %s: '%s'\n", r.need.c_str(), r.place.c_str(), s.state().s.prompt.c_str()); }
    }
    p.f = was;
    return silent;
}

static void play(int tale) {
    const Tale& t = all()[(size_t)tale];
    std::printf("[%s: %s]\n", t.key.c_str(), t.title.c_str());
    if (t.missions.empty()) return;
    g = Tally();
    g_other.build(c.story, c.city, c.parts);
    int silentTraces = 0;
    const int runs = 3;
    for (int v = 0; v < runs; ++v) {
        Tales s;
        s.build(c.story, c.city, c.parts);
        TaleBot p(c, s);
        p.variant = v;
        p.quick = v > 0;
        // In one of them, somebody who has been through all the others.
        if (v == 2) {
            std::string text = "person-tales 1\nearned 0\n", e;
            for (const Tale& a : all()) if (&a != &t) for (const TaleMission& m : a.missions) text += "done " + a.key + "." + m.key + "\n";
            s.load(text + "end\n", e);
            while (s.takeMessage(nullptr)) {}
        }
        for (int i = s.next(tale); i >= 0; i = s.next(tale)) {
            if (!playOne(p, tale, i, v == 0)) return check(false, "played to the end", v);
            silentTraces += s.next(tale) < 0 ? look(p, tale) : (look(p, tale), 0);
        }
        g.ends += s.book().over(t);
        if (const int e = s.book().ending(t); e >= 0) g.endings.insert(t.endings[(size_t)e].need);
        saved(s, p.f);
    }
    // Every line, whoever says it, was on the screen once in the three.
    int silent = 0, ways = 0, way = 0;
    for (const TaleMission& m : t.missions) for (const TaleStep& s : m.steps) {
        std::set<const TaleLine*> over;
        for (const TaleLine& l : s.onWay) { over.insert(&l); ++ways; if (!g.heard.count(t.key + l.text)) { ++way; std::printf("      no time for (%s): %.70s\n", m.key.c_str(), l.text.c_str()); } }
        everyLine(s, [&](const TaleLine& l) { if (!over.count(&l) && !g.heard.count(t.key + l.text) && silent++ < 8) std::printf("      never said (%s): %.90s\n", m.key.c_str(), l.text.c_str()); });
    }
    for (const TaleTrace& r : t.traces) for (const TaleLine& l : r.says) if (!g.heard.count(t.key + l.text) && silent++ < 8) std::printf("      never said at %s: %.80s\n", r.place.c_str(), l.text.c_str());
    std::printf("      %d missions played, the longest %.0f s (%s); %d saves, %d ways of failing, %d reasons; minutes%s\n", g.missions, g.longest, g.slow.c_str(), g.saves, (int)g.spoiled.size(), (int)g.whys.size(), g.minutes.c_str());
    check(g.stuck == 0 && g.ends == runs, "played to the last page, times", g.ends);
    check(g.endings.size() == t.endings.size(), "endings come to", (double)g.endings.size());
    check(silent == 0, "lines never said", silent);
    check(silentTraces == 0, "left behind, and not to be got at", silentTraces);
    check(way <= ways / 10, "lines on the way that there was no time for", way);
    check(g.unwanted == 0, "failures of somebody who does it well", g.unwanted);
    check(g.notFailed == 0, "ways of failing that do not fail", g.notFailed);
    check(g.badRetry == 0 && g.badAside == 0 && g.aside > 0, "tries again and puttings aside that went wrong", g.badRetry + g.badAside);
    check(g.differ == 0, "saves that read back otherwise", g.differ);
    check(g.money == 0, "wages that were not as agreed", g.money);
    check(g.cards.size() == t.endings.size() + 1 && g.papers > 0 && g.mail > 0, "cards shown", (double)g.cards.size());
}

// =================================== torn saves ====================================
static void torn() {
    std::printf("[torn saves]\n");
    std::vector<std::string> good;
    JobRand r(77);
    for (int n = 0; n < 60; ++n) {
        std::string t = "person-tales 1\nearned 100\n", now;
        for (const Tale& a : all()) {
            const int upTo = r.dice((int)a.missions.size() + 1);
            for (int i = 0; i < upTo; ++i) {
                t += "done " + a.key + "." + a.missions[(size_t)i].key + "\n";
                for (const TaleStep& s : a.missions[(size_t)i].steps) if (!s.options.empty()) t += "flag " + a.key + "." + s.options[(size_t)r.dice((int)s.options.size())].flag + "\n";
            }
            if (upTo < (int)a.missions.size() && r.dice(3) == 0) now = "now " + a.key + "." + a.missions[(size_t)upTo].key + " " + std::to_string(r.dice(9)) + "\n";
        }
        good.push_back(t + now + "end\n");
    }
    int read = 0, refused = 0, changed = 0, wrong = 0, unstable = 0, dead = 0;
    Tales s;
    s.build(c.story, c.city, c.parts);
    g_other.build(c.story, c.city, c.parts);
    std::string e;
    TaleFeed f;
    const auto t0 = std::chrono::steady_clock::now();
    for (int n = 0; n < 4000 && std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() < 25.0; ++n) {
        std::string t = good[(size_t)r.dice((int)good.size())];
        for (int k = r.dice(6); k > 0 && !t.empty(); --k) {
            const size_t at = (size_t)r.dice((int)t.size());
            switch (r.dice(6)) {
            case 0: t[at] = (char)r.dice(256); break;
            case 1: t.resize(at); break;
            case 2: t.erase(at, (size_t)r.dice(40)); break;
            case 3: t.insert(at, t.substr((size_t)r.dice((int)t.size()), (size_t)r.dice(60))); break;
            case 4: t.insert(at, "\nnow horn.thursday -7\nearned 99999999999999999\nflag \ndone\npaid horn.glasses:900\n"); break;
            default: t.insert(at, std::string((size_t)r.dice(400), (char)('0' + r.dice(70))));
            }
        }
        const std::string was = s.save();
        if (!s.load(t, e)) { ++refused; changed += s.save() != was || e.empty(); continue; }
        ++read;
        const TaleBook& b = s.book();
        int ti, mi;
        for (const std::string& d : b.done) wrong += !TaleScript::get().find(d, ti, mi);
        if (!b.mission.empty()) wrong += !TaleScript::get().find(b.mission, ti, mi) || b.step < 0 || b.step >= (int)all()[(size_t)ti].missions[(size_t)mi].steps.size() || b.finished(all()[(size_t)ti], mi);
        wrong += b.earned < 0 || b.earned > 1000000;
        for (int i = 0; i < (int)all().size(); ++i) {
            const Tale& a = all()[(size_t)i];
            wrong += b.over(a) && b.ending(a) < 0;
            for (const TaleMission& m : a.missions) for (const TaleStep& q : m.steps) { std::set<std::string> given; for (const TaleOption& o : q.options) if (!o.flag.empty() && b.has(a.key + "." + o.flag)) given.insert(o.flag); wrong += given.size() > 1; }
            dead += !b.over(a) && s.next(i) < 0 && b.mission.empty();
        }
        const std::string once = s.save();
        unstable += !g_other.load(once, e) || g_other.save() != once;
        f.dt = 0.1f;
        for (int i = 0; i < 6; ++i) {
            f.pos = s.state().s.hasTarget ? s.state().s.target : Vec3(r.in(-600, 750), 0, r.in(-900, 900));
            f.use = r.dice(2) == 0; f.next = r.dice(2) == 0; f.skip = r.dice(6) == 0; f.choice = r.dice(5) - 1; f.giveUp = r.dice(8) == 0;
            f.travel = (Travel)r.dice(6); f.hour = r.in(0, 24); f.clockRate = r.dice(2) ? 0.025f : 0.0f; f.health = r.dice(20) ? 100.0f : 0.0f; f.bought = r.dice(2000) - 1;
            f.speed = r.in(0, 20); f.crashes = r.dice(9) == 0; f.crashHard = r.in(0, 9); f.ferry = r.dice(9) == 0;
            s.update(f);
        }
    }
    check(read > 1200 && refused > 80, "torn saves read all the same", read);
    check(changed == 0, "refused ones that changed something, or did not say why", changed);
    check(wrong == 0, "tales that could not have happened", wrong);
    check(unstable == 0, "that read otherwise a second time", unstable);
    check(dead == 0, "with no way on", dead);
    const std::string was = s.save();
    check(!s.load("person-tales 2\nend\n", e) && !s.load("", e) && !s.load("person-story 1\nend\n", e) && s.save() == was, "a newer game's, none at all and the story's are left alone", 1);
    s.load("person-tales 1\nend\n", e);
    f = TaleFeed();
    f.dt = NAN; f.speed = INFINITY; f.look = NAN;
    for (int i = 0; i < 20; ++i) { f.pos = i % 2 ? Vec3(NAN, 0, 0) : Vec3(1e9f, -1e9f, 0); f.use = true; s.update(f); }
    check(std::isfinite(s.state().s.bar) && std::isfinite(s.state().s.timeLeft), "a frame of nonsense does no harm", 1);
    // From the command line, any of them.
    int began = 0, total = 0, tried = 0;
    for (const Tale& a : all()) for (size_t i = 0; i < a.missions.size(); ++i) { Tales& k = g_other; k.load("person-tales 1\nend\n", e); ++total; if (total % 5 == 1) { ++tried; began += k.begin(total) && k.mission() == &a.missions[i]; } }
    check(began == tried && tried > 14, "begun by their number", began);
}

// ====================================== cost ======================================
static void cost() {
    std::printf("[what a frame costs]\n");
    Tales s;
    s.build(c.story, c.city, c.parts);
    TaleFeed f;
    f.dt = 1.0f / 60.0f;
    auto time = [&](Tales& k, int n) {
        const auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < n; ++i) k.update(f);
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / n;
    };
    double idle = 0.0, busy = 0.0, most = 0.0;
    std::string of;
    int n = 0;
    for (float x = -500; x <= 700; x += 200) for (float z = -800; z <= 800; z += 200) { f.pos = c.jobs.nearest(Vec3(x, 0, z)).walk; idle += time(s, 200); ++n; }
    // All of them over: every trace there is.
    std::string text = "person-tales 1\n", e;
    for (const Tale& a : all()) for (const TaleMission& m : a.missions) text += "done " + a.key + "." + m.key + "\n";
    Tales done;
    done.build(c.story, c.city, c.parts);
    done.load(text + "end\n", e);
    const double after = time(done, 4000);
    int steps = 0;
    for (const Tale& a : all()) for (const TaleMission& m : a.missions) for (size_t i = 0; i < m.steps.size(); ++i) {
        std::string t = "person-tales 1\n";
        for (const TaleMission& k : a.missions) { if (&k == &m) break; t += "done " + a.key + "." + k.key + "\n"; }
        s.load(t + "now " + a.key + "." + m.key + " " + std::to_string(i) + "\nend\n", e);
        if (!s.mission()) continue;
        f.pos = s.world.place(s.mission()->steps[(size_t)s.book().step].place).stand;
        s.update(f);
        const double ms = time(s, 300);
        busy += ms;
        ++steps;
        if (ms > most) { most = ms; of = m.key + " " + std::to_string(i); }
    }
    std::printf("      %d places, %d steps; the dearest is %s\n", n, steps, of.c_str());
    check(idle / n < 0.1, "nothing in hand, ms", idle / n);
    check(after < 0.1, "all the tales over, ms", after);
    check(busy / steps < 0.1, "a step in hand, ms", busy / steps);
    check(most < 0.3, "the dearest step, ms", most);
}

int main(int argc, char** argv) {
    const auto t0 = std::chrono::steady_clock::now();
    c.build();
    auto want = [&](const std::string& what) { if (argc < 2) return true; for (int i = 1; i < argc; ++i) if (what == argv[i]) return true; return false; };
    if (want("script")) script();
    if (want("places")) places();
    for (int i = 0; i < (int)all().size(); ++i) if (want(all()[(size_t)i].key)) play(i);
    if (want("torn")) torn();
    if (want("cost")) cost();
    std::printf("%s, %d failed, %.1f s\n", g_failed ? "FAILED" : "passed", g_failed, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
    return g_failed != 0;
}
