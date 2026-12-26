// tower_doings.cpp - the riddles can be solved and lost, a pass opens what it names and
// nothing else, whoever has none is asked, called on and walked out, a fire grows and is
// put out, a lift that sticks can be left again.
#include "../src/game/TowerDoings.h"
#include "../src/game/TowerTalk.h"
#include "../src/world/City.h"
#include "../src/world/Roads.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <set>
#include <string>
using namespace pm;
static int bad = 0;
#define FAIL(...) do { if (++bad < 40) { std::printf("FAIL " __VA_ARGS__); std::printf("\n"); } } while (0)

static void riddles(int tower) {
    int solved = 0, tries = 0;
    for (uint32_t seed = 1; seed <= 200; ++seed) {
        // A careful player: only what agrees with every answer so far.
        TowerSafe s;
        s.make(seed);
        std::vector<int> left;
        for (int i = 0; i < 216; ++i) left.push_back(i);
        while (!s.open && s.tried < TowerSafe::kTries && !left.empty()) {
            const int g = left[(seed * 7u) % left.size()], d[3] = { g / 36, g / 6 % 6, g % 6 };
            const size_t n = s.log.size();
            s.enter(d); ++tries;
            int right = 0, other = 0, a, b, c;
            if (sscanf_s(s.log.c_str() + n, "%d %d %d %d right, %d", &a, &b, &c, &right, &other) != 5) { FAIL("the safe says nothing to read"); break; }
            std::vector<int> still;
            for (int h : left) {
                TowerSafe t;
                t.code[0] = h / 36; t.code[1] = h / 6 % 6; t.code[2] = h % 6;
                t.enter(d);
                if (t.log == s.log.substr(n)) still.push_back(h);
            }
            left = still;
        }
        solved += s.open;
    }
    if (solved < 190 || solved > 200) FAIL("a careful player opens %d safes of 200", solved);
    std::printf("safes: %d of 200, %.1f tries each\n", solved, tries / 200.0);

    // Whoever reads the tape earns, whoever guesses does not.
    double reads = 0, guesses = 0;
    for (uint32_t seed = 1; seed <= 60; ++seed) for (int who = 0; who < 2; ++who) {
        TowerMarket m;
        m.make(seed);
        int cash = 2000, own = -1;
        std::string last = m.tape;
        float held = 0;
        for (float t = 0; t < 240; t += .1f) {
            m.tick(.1f);
            held += .1f;
            if (own >= 0 && held > 20) { cash += m.sell(own); own = -1; }
            if (own < 0 && m.tape != last) {
                last = m.tape;
                int pick = -1;
                if (who == 0) { for (size_t i = 0; i < m.all.size(); ++i) if (m.tape.find(m.all[i].name) == 0) for (const char* w : { "ORDER", "DIVIDEND", "DUG", "BUYS" }) if (m.tape.find(w) != std::string::npos) pick = (int)i; }
                else pick = (int)((seed * 31 + (uint32_t)(t * 10)) % m.all.size());
                if (pick >= 0) { own = pick; held = 0; while (const int d = m.buy(pick, cash)) cash += d; }
            }
            if (cash < 0) FAIL("shares on credit");
        }
        if (own >= 0) cash += m.sell(own);
        if (m.worth() != 0) FAIL("shares are left after selling");
        (who == 0 ? reads : guesses) += cash - 2000;
    }
    std::printf("market: reading the tape %+.0f a day, guessing %+.0f\n", reads / 60, guesses / 60);
    if (reads / 60 < 20 || guesses > reads * .5) FAIL("the tape is worth nothing: %.0f against %.0f", reads / 60, guesses / 60);

    for (uint32_t seed = 1; seed <= 60; ++seed) {
        TowerMail m;
        m.make(tower, seed, 8);
        const std::vector<TowerStoreyPlan>& all = towerPlans(tower);
        if (m.sack.size() != 8) { FAIL("tower %d: %d letters", tower, (int)m.sack.size()); break; }
        for (const TowerMail::Letter& l : m.sack) {
            int fits = 0;
            std::set<int> offer(l.offer, l.offer + 4);
            if (offer.size() != 4) FAIL("tower %d: the same storey twice", tower);
            for (int o : l.offer) { const TowerStoreyPlan& p = all[(size_t)o]; const std::string name = std::string(",  ") + (p.tenant[0] ? p.tenant : p.name); fits += l.to.size() > name.size() && l.to.compare(l.to.size() - name.size(), name.size(), name) == 0; }
            if (fits != 1) FAIL("tower %d: '%s' belongs in %d of the holes", tower, l.to.c_str(), fits);
        }
    }
    for (uint32_t seed = 1; seed <= 400; ++seed) {
        TowerCase c;
        c.make(seed);
        std::set<std::string> who;
        for (const std::string& s : c.said) { if (s.empty()) FAIL("a witness says nothing"); who.insert(s.substr(0, s.find(':'))); }
        if (who.size() != 4 || c.liar < 0 || c.liar > 3) FAIL("case %u has %d witnesses", seed, (int)who.size());
        // The reason must not name the liar as one who was believed.
        if (c.why.find(c.said[(size_t)c.liar].substr(0, c.said[(size_t)c.liar].find(':'))) != std::string::npos) FAIL("case %u: the liar is his own witness", seed);
    }
    TowerOrder o;
    o.make(9, 4);
    for (int i = 0; i < 4; ++i) if (!o.send(o.want[o.at])) FAIL("the right dish is refused");
    if (!o.done()) FAIL("the order is never full");
    o.make(9, 4); o.send(o.want[0]);
    if (o.send((o.want[1] + 1) % TowerOrder::kDishes) || o.at) FAIL("a wrong dish does not begin it again");
    TowerStory st;
    st.make(3, { "A march for more benches", "The first snow" });
    for (size_t i = 0; i < st.notes.size() && !st.done(); ++i) if (st.notes[i].truth) st.use((int)i);
    if (!st.done() || st.wrong || st.value < 6) FAIL("true news is worth %d, wrong %d", st.value, st.wrong);
}

// Where he may be: walk in, stand, see what comes.
static void trespass(int tower) {
    const std::vector<TowerStoreyPlan>& plans = towerPlans(tower);
    int thrown = 0, asked = 0, tried = 0;
    for (int storey = 1; storey + 1 < (int)plans.size() && tried < 4; storey += std::max(1, (int)plans.size() / 6)) {
        TowerStore store; TowerLifts lifts; TowerFolk folk; TowerAccess access;
        lifts.reset(tower, 3);
        store.want(tower, storey); store.collect(0, true);
        const TowerFloor* f = store.get(tower, storey);
        if (!f) { FAIL("tower %d storey %d is not made", tower, storey); continue; }
        // Where somebody works, and strangers do not.
        Vec3 at; int room = -1;
        for (const TowerSpot& s : f->s->spots) if (s.use == TowerUse::Work && s.from < 11 && s.to > 11.5f && s.room >= 0 && f->s->places[(size_t)s.room].zone >= TowerZone::Staff)
            if (f->nav.nearest(s.pos + Vec3(std::sin(s.yaw), 0, std::cos(s.yaw)) * 1.6f, 1.5f, at) && f->s->roomAt(at + Vec3(0, .5f, 0)) == s.room) { room = s.room; break; }
        if (room < 0) continue;
        ++tried;
        TowerFolkFeed w; w.dt = .05f; w.hour = 11; w.tower = tower; w.storey = storey; w.player = at;
        TowerAccessFeed a; a.dt = .05f; a.hour = 11; a.tower = tower; a.storey = storey; a.room = room; a.player = at;
        bool q = false, out = false;
        for (float t = 0; t < 150 && !out; t += .05f) {
            store.want(tower, storey); store.collect(.05f, false);
            lifts.update(.05f, [](int) { return true; }, [](int) { return false; });
            folk.update(w, store, lifts);
            const TowerAccessGive g = access.update(a, store, folk);
            q = q || access.asked();
            out = g.out || g.police;
        }
        asked += q; thrown += out;
        // Whoever saw him may go to lunch and take the matter with him; more than one of four is carelessness.
        if (!q || !out) std::printf("tower %d storey %d: a stranger in '%s' is %s\n", tower, storey, f->s->places[(size_t)room].name, q ? "asked and left alone" : "not even asked");
        if (out && !access.banned(tower, 0)) FAIL("shown out and welcome again");
        // The same with a badge: nobody minds.
        TowerAccess mine;
        mine.badge(tower, 0);
        if (f->s->places[(size_t)room].zone == TowerZone::Staff) {
            for (float t = 0; t < 40; t += .05f) { store.want(tower, storey); folk.update(w, store, lifts); if (mine.update(a, store, folk).out || mine.mood() != TowerMood::Calm) { FAIL("tower %d: a badge is not believed", tower); break; } }
        }
    }
    std::printf("tower %d: %d places tried, asked in %d, shown out of %d\n", tower, tried, asked, thrown);
    // Behind a door that nobody looks into he may stay; that is one place in four at most.
    if (tried && (asked * 4 < tried * 3 || thrown * 4 < tried * 3)) FAIL("tower %d: strangers walk about as they like", tower);
    if (!tried) std::printf("tower %d has no such place on the storeys tried\n", tower);
}

static void badDays(int tower) {
    TowerStore store; TowerLifts lifts; TowerFolk folk; TowerAlarm alarm;
    lifts.reset(tower, 3);
    const int storey = 1;
    store.want(tower, storey); store.collect(0, true);
    const TowerFloor* f = store.get(tower, storey);
    if (!f || f->s->spots.empty()) { FAIL("tower %d: nothing on the second floor", tower); return; }
    for (int fought = 0; fought < 2; ++fought) {
        alarm.quiet();
        const Vec3 at = f->s->spots.front().pos;
        alarm.fire(tower, storey, at);
        TowerAlarmFeed grow; grow.dt = .05f; grow.tower = tower; grow.storey = storey; grow.player = at + Vec3(9, 0, 0);
        if (fought) for (float t = 0; t < 12; t += .05f) { store.want(tower, storey); alarm.update(grow, store, lifts, folk); }      // it has had time to take hold
        TowerAlarmFeed a; a.dt = .05f; a.tower = tower; a.storey = storey;
        a.player = at + Vec3(2.5f, 0, 0); a.fwd = normalize(at + Vec3(0, .3f, 0) - (a.player + Vec3(0, 1.15f, 0)));
        a.spray = fought != 0;
        float most = 0, out = -1, rang = -1; int thanks = 0;
        for (float t = 0; t < 200; t += .05f) {
            store.want(tower, storey); store.collect(.05f, false);
            const TowerAlarmGive g = alarm.update(a, store, lifts, folk);
            thanks += g.thanks;
            float all = 0;
            for (const TowerFlame& q : alarm.flames()) all += q.size;
            most = std::max(most, all);
            if (rang < 0 && alarm.ringing(tower)) rang = t;
            if (out < 0 && !alarm.burning()) out = t;
        }
        std::printf("tower %d fire %s: bell after %.0f s, most %.1f, out after %.0f s\n", tower, fought ? "fought" : "left alone", rang, most, out);
        if (out < 0) FAIL("the fire never ends");
        if (fought ? (out > 14 || thanks == 0) : (rang < 0 || most < .6f || thanks)) FAIL("tower %d: a fire %s goes wrong", tower, fought ? "with an extinguisher" : "left alone");
        if (alarm.ringing(tower)) FAIL("the bell never stops");
    }
    // A lift stuck: by weight and by doors one gets out; and by waiting.
    for (int way = 0; way < 2; ++way) {
        alarm.quiet(); lifts.reset(tower, 3);
        lifts.go(0, lifts.storeys() - 1);
        for (float t = 0; t < 6; t += .05f) lifts.update(.05f, [](int) { return true; }, [](int) { return false; });
        alarm.stick(lifts, 0);
        TowerAlarmFeed a; a.dt = .05f; a.tower = tower; a.storey = 1; a.car = 0;
        int turns = 0; bool free = false;
        for (float t = 0; t < 240 && !free; t += .05f) {
            lifts.update(.05f, [](int) { return true; }, [](int) { return false; });
            alarm.update(a, store, lifts, folk);
            if (way == 0 && std::fmod(t, 1.0f) < .05f) { alarm.help(turns % 2 ? 1 : 2, lifts); ++turns; }
            free = lifts.car(0).door > .9f || lifts.car(0).state == LiftState::Moving || lifts.car(0).state == LiftState::Open;
        }
        std::printf("tower %d stuck lift, %s: %s after %d turns\n", tower, way ? "waiting" : "by hand", free ? "free" : "never free", turns);
        if (!free) FAIL("nobody gets out of the lift");
    }
    alarm.quiet(); lifts.reset(tower, 3);
    alarm.cut(tower, 20);
    TowerAlarmFeed a; a.dt = .05f; a.tower = tower; a.storey = 1;
    bool dark = false;
    for (float t = 0; t < 30; t += .05f) { alarm.update(a, store, lifts, folk); dark = dark || !lifts.powered(); }
    if (!dark || !lifts.powered() || alarm.dark(tower)) FAIL("the current: dark %d, back %d", dark, lifts.powered());
}

// Two of them talk, and what one tells the player about the house is so.
static void talk(int tower) {
    const int all = towers()[(size_t)tower].storeys();
    int heard = 0, told = 0, wrong = 0;
    for (int storey = 1; storey < all && storey < 9; storey += 3) {
        TowerStore store; TowerLifts lifts; TowerFolk folk; TowerTalk talk; TowerAccess access;
        lifts.reset(tower, 3);
        store.want(tower, storey); store.collect(0, true);
        TowerFolkFeed w; w.dt = .05f; w.hour = 11; w.tower = tower; w.storey = storey;
        TowerTalkFeed t; t.dt = .05f; t.hour = 11; t.tower = tower; t.storey = storey;
        const TowerFloor* f = store.get(tower, storey);
        for (float at = 0; at < 90; at += .05f) {
            store.want(tower, storey);
            folk.update(w, store, lifts);
            // The player walks from one to the next.
            const std::vector<TowerOne>& them = folk.all();
            if (them.empty()) continue;
            const TowerOne& o = them[(size_t)(at / 3) % them.size()];
            t.player = o.pos + Vec3(std::sin(o.yaw), 0, std::cos(o.yaw)) * 1.1f; t.yaw = o.yaw + PI;
            w.player = t.player;
            talk.update(t, store, folk);
            if (std::fmod(at, 3.0f) > 1.0f && std::fmod(at, 3.0f) < 1.06f && talk.whom()) talk.speak(t, store, folk, access, nullptr);
            for (const TowerOne& q : folk.all()) if (q.sayLeft > 0 && !q.says.empty()) {
                ++heard;
                const size_t steps = q.says.find(" steps, ");
                if (steps == std::string::npos) continue;
                ++told;
                const std::string name = q.says.substr(0, q.says.find('?'));
                bool is = false;
                for (const TowerRoom& r : f->s->places) is = is || name == r.name;
                wrong += !is;
            }
        }
    }
    std::printf("tower %d: words in %d frames, the way told in %d\n", tower, heard, told);
    if (!heard || wrong) FAIL("tower %d: %d frames of talk, %d of a room that is not there", tower, heard, wrong);
}

// Whatever lies about to be read has something written on it that fits what was promised, and
// every deed belongs to a thing that is somewhere in this house or in another.
void prompts(int tower, bool list) {
    std::vector<std::string> bare;
    int papers = 0, deeds = 0, all = 0;
    for (int n = 0; n < (int)towerPlans(tower).size(); ++n) {
        std::unique_ptr<TowerStorey> s = buildTowerStorey(tower, n);
        for (const TowerDo& d : s->dos) {
            ++all;
            deeds += towerDeed(d.name) != nullptr;
            if (std::strlen(d.name) + 1 >= sizeof d.name) FAIL("tower %d storey %d: the prompt '%s' is cut off", tower, n, d.name);
            if (list && !towerDeed(d.name) && d.act != TowerAct::Read) std::printf("general %d %d %s\n", (int)d.act, d.id, d.name);
            if (d.act != TowerAct::Read) continue;
            ++papers;
            // The board of tenants, the meeting boards, the engineer's log and plain papers are written by rule.
            static const char* const ruled[] = { "Read the board of tenants", "Read the board", "Read the engineer's log", "Read the lift engineer's card", "Look through the papers" };
            bool ok = towerLeaf(d.name, (uint32_t)d.id) != nullptr;
            for (const char* r : ruled) ok = ok || !std::strcmp(r, d.name);
            if (!ok && std::find(bare.begin(), bare.end(), d.name) == bare.end()) bare.push_back(d.name);
        }
    }
    for (const std::string& b : bare) FAIL("tower %d: nothing is written for '%s'", tower, b.c_str());
    std::printf("tower %d: %d things to do, %d papers, %d deeds of their own\n", tower, all, papers, deeds);
}

int main(int argc, char** argv) {
    RoadNet net;
    NewYork::layRoads(net);
    static NewYork city;
    city.build(net);
    const int t = argc > 1 ? std::atoi(argv[1]) : 0;
    riddles(t);
    trespass(t);
    badDays(t);
    talk(t);
    prompts(t, argc > 2);
    std::printf(bad ? "%d FAILED\n" : "ok\n", bad);
    return bad != 0;
}
