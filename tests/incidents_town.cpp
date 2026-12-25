// The incidents of the street without a window: every kind played to each of its endings by
// a bot, their places, ways and people, the director, the book, and what it all costs.
//   incidents.exe            everything but the long play
//   incidents.exe play       every kind to every ending  (play <key>: one of them, told step by step)
//   incidents.exe look <key> <seconds> <out.bmp> [way] [ex,ey,ez,tx,ty,tz]     a picture
//   incidents.exe sheet <out.bmp>                                              the props
#include "incidents_look.h"

using namespace pm;
namespace {
int g_checks = 0, g_failed = 0;
template <class T> void check(bool ok, const char* what, const T& got) {
    ++g_checks; g_failed += !ok;
    std::printf("  %s %s", ok ? "ok  " : "FAIL", what);
    if constexpr (std::is_convertible_v<T, std::string>) std::printf(" (%s)\n", std::string(got).c_str()); else std::printf(" (%g)\n", (double)got);
}
Town town; WalkNet walk; Incidents inc; EventGround solids;
std::vector<Vec3> anchors;

void anchorsOver() {
    // Pavements all over the district.
    uint32_t r = 77;
    for (int i = 0; i < 4000 && anchors.size() < 60; ++i) {
        const WalkEdge& e = walk.edge((int)(nykit::rnd(r) * (float)walk.edgeCount()) % walk.edgeCount());
        const Vec3 p = lerp(walk.node(e.a).pos, walk.node(e.b).pos, .5f);
        bool apart = true;
        for (const Vec3& q : anchors) apart = apart && lengthXZ(q - p) > 160;
        if (apart) anchors.push_back(p);
    }
}
float hourOf(const IncidentInfo& k) { const float h = k.hour1 > k.hour0 ? .5f * (k.hour0 + k.hour1) : k.hour0 + 1; return h >= 24 ? h - 24 : h; }
BotWay wayOf(int n, uint32_t& r) {
    BotWay w;
    switch (n) {
    case 0: return w;
    case 1: w.watches = true; return w;
    case 2: w.passes = true; return w;
    case 3: w.skill = 0; return w;
    case 4: w.pace = 1.5f; return w;
    case 5: w.quits = 45; return w;
    default: break;
    }
    w.pace = n % 3 == 0 ? 1.4f : n % 3 == 1 ? 3.0f : 6.0f;
    w.skill = nykit::rnd(r) < .5f ? 1 : nykit::rnd(r) < .5f ? 2 : 0;
    w.extra = nykit::rnd(r) < .4f ? .6f : 0;
    if (nykit::rnd(r) < .22f) w.quits = 6 + 110 * nykit::rnd(r);
    return w;
}
BotWay say(const char* a, const char* go = "", float pace = 6, const char* b = "") { BotWay w; w.say = { a, b }; w.go = go; w.pace = pace; return w; }
BotWay idle(int stage, float pace = 6, const char* a = "") { BotWay w; w.idle = stage; w.pace = pace; if (a[0]) w.say = { a }; return w; }
BotWay leaves(int stage, const char* a, const char* b = "") { BotWay w; w.leaves = stage; w.say = { a, b }; return w; }
BotWay harsh() { BotWay w; w.harsh = true; return w; }
// What a bot by chance seldom does: said outright.
const struct { const char* kind; const char* ending; BotWay way; } kRecipe[] = {
    { "shoplifter", "lost", leaves(1, "") }, { "keys", "kept", leaves(1, "") }, { "pages", "some", leaves(2, "") }, { "pickpocket", "undone", idle(0) }, { "guitar", "kept", leaves(4, "yes", "name") }, { "rival", "walked", leaves(3, "laugh") }, { "taxi", "lost", leaves(1, "") }, { "labour", "bumpy", harsh() }, { "cards", "won", say("bet", "", 6, "go") },
    { "snatcher", "away", idle(1) }, { "pickpocket", "back", say("give", "wrist") }, { "pickpocket", "arrest", say("police", "wrist") }, { "pickpocket", "share", say("share", "wrist") }, { "pickpocket", "slow", idle(0, 8) },
    { "mixup", "late", say("go", "", 1.1f) }, { "mixup", "dress", say("go") }, { "pages", "some", say("", "", .8f) }, { "wallet", "short", say("find", "", 6, "half") }, { "stalled", "runs", say("push") }, { "stalled", "cough", idle(2, 6, "push") },
    { "race", "won", say("race") }, { "race", "beaten", say("race", "", 1.1f) }, { "labour", "born", say("", "", 1.1f) }, { "lockedout", "one", say("run", "", 1.0f) }, { "binfire", "engine", idle(1) },
    { "painter", "half", idle(2, 3, "watch") }, { "radio", "three", say("good") }, { "statue", "hat", idle(3, 3, "fan") }, { "tap", "feet", say("ears") },
};

void playing(const char* only) {
    std::printf("played by a bot\n");
    Bot bot(inc, 4711);
    bot.solids = &solids;
    int endings = 0, reached = 0, stuck = 0, runs = 0, unsaid = 0; float jump = 0; std::string jumper; double solid = 0, inside = 0, ms = 0, worst = 0; long steps = 0; int uncleared = 0;
    uint32_t r = 5;
    for (size_t k = 0; k < incidentKinds().size(); ++k) {
        const IncidentInfo& info = incidentKinds()[k];
        if (only && std::strcmp(only, info.key)) continue;
        std::map<std::string, int> got; int spoken = 0; float longest = 0;
        for (int n = 0; n < (only ? 40 : 90); ++n) {
            BotWay w = wayOf(n, r);
            // The endings nobody has come to yet, when there is a word on how.
            if (n >= 6 && n % 2) { std::vector<const BotWay*> left; for (const auto& c : kRecipe) if (!std::strcmp(c.kind, info.key) && !got.count(c.ending)) left.push_back(&c.way); if (!left.empty()) w = *left[(size_t)(n / 2) % left.size()]; }
            IncidentDebt owed; bool owes = false;
            if (info.weight <= 0) {
                std::vector<IncidentDebt> all;
                for (size_t q = 0; q < incidentKinds().size(); ++q) for (size_t e = 0; e < incidentKinds()[q].endings.size(); ++e) if (incidentKinds()[q].endings[e].after == (!std::strcmp(info.key, "rival") ? IncidentAfter::Rival : IncidentAfter::Thanks)) { IncidentDebt d; d.kind = (int)q; d.ending = (int)e; all.push_back(d); }
                owed = all[(size_t)n % all.size()]; owes = true;
            }
            size_t from = (size_t)(n * 7) + k;
            while (from < 400 + (size_t)(n * 7) && !inc.begin((int)k, anchors[from % anchors.size()], 10, 140)) ++from;
            const BotRun run = bot.play((int)k, anchors[from % anchors.size()], w, n % 4 == 3 ? 1 / 144.0f : n % 4 == 2 ? 1 / 20.0f : 1 / 60.0f, hourOf(info), owes ? &owed : nullptr, w.pace < 2 ? 800.0f : 420.0f);
            ++runs; ms += run.ms; steps += run.steps; worst = std::max(worst, run.msWorst); solid += run.solid; inside += run.inside; spoken = std::max(spoken, run.spoken);
            if (run.jump > jump) { jump = run.jump; jumper = std::string(info.key) + "/" + run.worst; }
            const bool ok = run.over && info.ending(run.ending) >= 0;
            if (!ok) { ++stuck; std::printf("    %s run %d (pace %.1f skill %d quits %.0f): %s\n", info.key, n, w.pace, w.skill, w.quits, run.ending.c_str()); }
            else { ++got[run.ending]; longest = std::max(longest, run.seconds); uncleared += !run.cleared; }
            if (only) { std::printf("    %2d %-10s %5.1f s  %+d$ stars %d  jump %.2f solid %.2f/%.0f s  stages", n, run.ending.c_str(), run.seconds, run.cash, run.stars, run.jump, run.solid, run.inside); for (int s : run.stages) std::printf(" %d", s); std::printf("\n"); }
            if (n >= 9 && !only && got.size() == info.endings.size()) break;
        }
        std::string miss;
        for (const IncidentEnding& e : info.endings) { ++endings; if (got.count(e.key)) ++reached; else miss += std::string(" ") + e.key; }
        unsaid += spoken < 5;
        std::printf("  %-11s %zu/%zu  %3.0f s at most, %2d lines%s%s\n", info.key, got.size(), info.endings.size(), longest, spoken, miss.empty() ? "" : "   never:", miss.c_str());
    }
    for (const auto& b : bot.bad) if (b.second > 100) std::printf("    in a solid: %s, %d frames\n", b.first.c_str(), b.second);
    std::printf("  %d runs, %ld steps; a frame %.4f ms, the worst %.2f\n", runs, steps, ms / (double)steps, worst);
    check(stuck == 0, "every run comes to an ending of its own, whatever the bot does", stuck);
    check(reached == endings, "every ending is reached", std::to_string(reached) + " of " + std::to_string(endings));
    check(jump < .12f, "nobody leaps, m beyond a run: " , jump); if (jump >= .12f) std::printf("       %s\n", jumper.c_str());
    check(solid < inside * .004, "people are not in walls, share of their time", solid / inside);
    check(unsaid == 0, "all of them have something to say", unsaid);
    check(ms / (double)steps < .1, "what one costs a frame, ms", ms / (double)steps);
}

void words() {
    std::printf("the kinds\n");
    int endings = 0, bad = 0, after[5] = {}; std::set<std::string> keys, titles;
    for (const IncidentInfo& k : incidentKinds()) {
        keys.insert(k.key); titles.insert(k.title); endings += (int)k.endings.size();
        std::set<std::string> e;
        for (const IncidentEnding& x : k.endings) {
            e.insert(x.key); ++after[(int)x.after];
            const bool speaks = x.after == IncidentAfter::None || (x.who[0] && x.text[0]);
            if (!speaks || !x.note[0] || (x.after == IncidentAfter::Discount && (x.shop < 0 || x.worth < 5 || x.worth > 40)) || std::strlen(x.note) > 150) { ++bad; std::printf("    %s/%s\n", k.key, x.key); }
        }
        if (k.ending(k.undone) < 0 || k.ending(k.dropped) < 0 || e.size() != k.endings.size() || !k.make) { ++bad; std::printf("    %s\n", k.key); }
    }
    std::printf("  %zu kinds, %d endings: thanks %d, word %d, discount %d, rival %d\n", incidentKinds().size(), endings, after[1], after[2], after[3], after[4]);
    check(incidentKinds().size() >= 47, "forty-five kinds and those who come back", incidentKinds().size());
    check(keys.size() == incidentKinds().size() && titles.size() == keys.size(), "no two alike", keys.size());
    check(bad == 0, "every ending is complete", bad);
    int faceless = 0;
    for (const IncidentInfo& k : incidentKinds()) for (const IncidentEnding& x : k.endings) if ((x.after == IncidentAfter::Thanks || x.after == IncidentAfter::Rival) && !incidentPart(x.who, IncidentSex::Man, 1).known) { ++faceless; std::printf("    %s has no face\n", x.who); }
    check(faceless == 0, "whoever comes back has a face of his own", faceless);
}

void places() {
    std::printf("places\n");
    int none = 0, blocked = 0, wrong = 0, n = 0, ways = 0, lost = 0; double dear = 0, sum = 0; long asked = 0;
    float metres = 0; double off = 0;
    IncidentGround& g = inc.ground();
    uint32_t r = 9;
    for (int s = 0; s < (int)IncidentSpot::Count; ++s) {
        int got = 0;
        for (const Vec3& a : anchors) {
            IncidentPlace p; bool ok = false;
            for (int go = 0; go < 150 && !ok; ++go) { const double t = nowMs(); ok = g.find((IncidentSpot)s, a, 20, 160, r, p); const double d = nowMs() - t; dear = std::max(dear, d); sum += d; ++asked; }
            if (!ok) continue;
            ++got; ++n;
            blocked += !solids.free(Vec3(p.at.x, .1f, p.at.z), .25f);
            wrong += lengthXZ(p.at - a) > 165 || lengthXZ(p.at - a) < 15 || std::fabs(dot(p.along, p.in)) > .01f || g.where(p.at).empty();
        }
        std::printf("  spot %d: %d of %zu quarters\n", s, got, anchors.size());
        none += got < 5;
    }
    check(none == 0, "there is somewhere for each sort of scene", none);
    check(blocked == 0, "nobody begins inside something", blocked);
    check(wrong == 0, "where they were asked for, and with a name", wrong);
    // Ways: along them nothing may stand.
    for (size_t i = 0; i + 1 < anchors.size(); i += 2) {
        IncidentPlace p; bool ok = false;
        for (int go = 0; go < 150 && !ok; ++go) ok = g.find(IncidentSpot::Pavement, anchors[i], 0, 120, r, p);
        IncidentPlace q; ok = false;
        for (int go = 0; go < 150 && !ok; ++go) ok = g.find(IncidentSpot::Pavement, p.at, 80, 240, r, q);
        std::vector<Vec3> way;
        ++ways;
        if (!ok || !g.path(p.at, q.at, way)) { ++lost; continue; }
        Vec3 from = p.at;
        for (const Vec3& w : way) {
            const float l = lengthXZ(w - from);
            for (float s = 0; s < l; s += .25f) { const Vec3 x = lerp(from, w, s / l); metres += .25f; off += solids.free(Vec3(x.x, .1f, x.z), .2f) ? 0 : .25; }
            from = w;
        }
    }
    check(lost <= ways / 10, "a way from one to another", std::to_string(ways - lost) + " of " + std::to_string(ways));
    check(off < metres * .004f, "and nothing stands in it, share of its length", off / metres);
    std::printf("  %.0f m walked; a look for a place %.3f ms, the dearest %.2f\n", metres, sum / (double)asked, dear);
}

// Somebody strolls about for days on end and answers now and then.
void director() {
    std::printf("the director\n");
    Incidents d; d.init(town.city, town.net, town.tops, &town.d, walk, 99);
    IncidentFeed f; uint32_t r = 3;
    std::map<int, int> seen; std::vector<float> gaps; std::map<int, int> lastDay; int again = 0, nearBy = 0, busy = 0, crime = 0, sky = 0; float since = 0; bool was = false;
    std::vector<Vec3> way; size_t leg = 0; f.player = anchors[0]; f.hour = 9; f.day = 0; double ms = 0, worst = 0; long steps = 0; int notes = 0, cash = 0; std::vector<double> slow;
    const float dt = 1 / 15.0f;
    int shown = 0;
    for (float t = 0; t < 3600 * 9; t += dt) {
        f.seconds = t; f.hour = 9 + (float)std::fmod(t / 100.0, 15.0); f.day = (int)(t / 1500);
        f.rain = f.day % 4 == 2 ? .7f : 0;
        f.busy = std::fmod(t, 1800.0f) > 1500; f.police = std::fmod(t, 700.0f) > 500;
        if (leg >= way.size()) { Vec3 to; leg = 0; way.clear(); if (walk.randomSpot(f.player, 60, 200, r, to)) d.ground().path(f.player, to, way); if (way.empty()) { f.player = anchors[(size_t)(nykit::rnd(r) * 59)]; } }
        const Vec3 b = f.player;
        if (leg < way.size()) { const Vec3 g = way[leg] - f.player; const float l = lengthXZ(g), s = 1.5f * dt; if (l <= s) { f.player = way[leg++]; } else f.player += g * (s / l); f.player.y = 0; }
        f.velocity = (f.player - b) / dt; f.aim = normalizeSafe(f.velocity, f.aim); f.eye = f.player + Vec3(0, 1.7f, 0);
        f.press = nykit::rnd(r) < .01f; f.held = nykit::rnd(r) < .3f; f.choice = d.choices().empty() || nykit::rnd(r) > .03f ? -1 : (int)(nykit::rnd(r) * (float)d.choices().size());
        const double a = nowMs(); d.update(f, dt); const double m = nowMs() - a; ms += m; worst = std::max(worst, m); slow.push_back(m); ++steps;
        cash += d.takeCash(); d.takeStars(); IncidentCall c; while (d.takeCall(c)) {} char text[300]; while (d.notice(text, 300)) ++notes;
        const bool on = d.kind() >= 0 && !d.over();
        since += (f.busy ? 0 : dt);
        if (on && !was) {
            const IncidentInfo& k = incidentKinds()[(size_t)d.kind()];
            ++seen[d.kind()]; ++shown; if (shown > 1) gaps.push_back(since); since = 0;
            again += k.weight > 0 && lastDay.count(d.kind()) && f.day - lastDay[d.kind()] < 7;
            busy += f.busy; crime += k.crime && f.police; sky += (k.sky == incidentsky::dry && f.rain > .2f) || (k.sky == incidentsky::wet && f.rain < .1f);
            const Vec3 v = d.play()->place().at - f.player; nearBy += lengthXZ(v) < 24 || (dot(normalizeSafe(v, f.aim), f.aim) > .5f && lengthXZ(v) < 46);
        }
        if (!on && was) since = 0;
        if (on && (d.play()->seen() || d.play()->engaged())) lastDay[d.kind()] = f.day;       // one he never came near may come again
        was = on;
    }
    std::sort(gaps.begin(), gaps.end()); std::sort(slow.begin(), slow.end());
    float mean = 0; for (float g : gaps) mean += g / (float)gaps.size();
    std::printf("  nine hours on foot: %d incidents of %zu kinds; quiet between two %.0f s on average, %.0f to %.0f; %d notices, %d dollars\n", shown, seen.size(), mean, gaps.front(), gaps.back(), notes, cash);
    std::printf("  a frame %.4f ms, one in a thousand %.3f, the worst %.2f\n", ms / (double)steps, slow[slow.size() * 999 / 1000], worst);
    check(mean > 110 && mean < 420, "every few minutes", mean);
    check(again == 0, "nothing twice within the week", again);
    check(busy == 0 && crime == 0 && sky == 0, "not in a mission, not before an officer, not in the wrong weather", busy + crime + sky);
    check(nearBy == 0, "nobody comes out of nothing before his eyes", nearBy);
    check(seen.size() >= 30, "many kinds in nine hours", seen.size());
    check(ms / (double)steps < .1 && slow[slow.size() * 999 / 1000] < 1.5, "it costs next to nothing, ms", ms / (double)steps);
    check(!d.notebook().empty() && d.notebook()[0].text.find('{') == std::string::npos, "the notebook has pages", d.notebook().size());
    // The wheel.
    Incidents w; w.init(town.city, town.net, town.tops, &town.d, walk, 7);
    IncidentFeed c; c.driving = true; c.hour = 20; c.day = 1; c.player = c.eye = anchors[3]; c.velocity = Vec3(0, 0, 9);
    int wheels = 0, others = 0;
    for (float t = 0; t < 900 && !wheels; t += .1f) { c.seconds = t; w.update(c, .1f); if (w.kind() >= 0) { incidentKinds()[(size_t)w.kind()].wheels ? ++wheels : ++others; } }
    check(wheels == 1 && others == 0, "at the wheel only what needs a car", wheels);
    c.velocity = Vec3(0, 0, 30); w.stop(); int fast = 0;
    for (float t = 0; t < 900; t += .1f) { w.update(c, .1f); fast += w.kind() >= 0; }
    check(fast == 0, "and nothing at speed", fast);
}

void book() {
    std::printf("the book\n");
    Incidents d; d.init(town.city, town.net, town.tops, &town.d, walk, 5);
    Bot bot(d, 21); bot.solids = &solids;
    Vec3 shopping = anchors[4];
    for (const Vec3& a : anchors) if (d.begin(incidentKind("racket"), a, 10, 140)) { shopping = a; break; }
    // Something for a discount, something for a word, something for thanks.
    struct { const char* kind; const char* first; } plays[] = { { "racket", "customer" }, { "mixup", "go" }, { "cart", "push" }, { "wallet", "find" } };
    for (const auto& p : plays) { BotWay w; w.say = { p.first, "straight", "all" }; BotRun r = bot.play(incidentKind(p.kind), anchors[4], w, 1 / 60.0f); if (r.ending == "no place") r = bot.play(incidentKind(p.kind), shopping, w, 1 / 60.0f); std::printf("  %s: %s\n", p.kind, r.ending.c_str()); }
    check(d.book().debts.size() >= 3 && d.book().notes.size() == 4, "what was done is remembered", d.book().debts.size());
    int cheap = 0; for (int s = 0; s < 20; ++s) cheap = std::max(cheap, d.discount(s));
    check(cheap == 30, "a shop is cheaper for it, per cent", cheap);
    const std::string text = d.save();
    Incidents e; e.init(town.city, town.net, town.tops, &town.d, walk, 5);
    check(e.load(text) && e.save() == text, "saved and loaded, word for word", text.size());
    // Days later.
    IncidentFeed f; f.player = f.eye = anchors[4]; f.hour = 12; f.day = 8; std::string word; int cash = 0, thanked = 0;
    for (float t = 0; t < 1200; t += 1 / 20.0f) { f.seconds = t; e.update(f, 1 / 20.0f); cash += e.takeCash(); char b[400]; while (e.notice(b, 400)) if (word.empty()) word = b; if (e.kind() == incidentKind("thanks")) thanked = 1; }
    check(word.find("Ines") == 0 && cash >= 10, "a word comes, with something in it", word.substr(0, 40));
    check(thanked == 1, "and somebody comes to say thank you", thanked);
    // Torn, turned round, written over.
    uint32_t r = 77; int taken = 0, broke = 0;
    for (int i = 0; i < 4000; ++i) {
        std::string t = text;
        const int how = i % 4;
        if (how == 0) t.resize((size_t)(nykit::rnd(r) * (float)(t.size() - 1)));
        else for (int k = 0; k < 1 + how * 2; ++k) t[(size_t)(nykit::rnd(r) * (float)(t.size() - 1))] = (char)(how == 1 ? 32 + (int)(nykit::rnd(r) * 95) : how == 2 ? "0987 -.eN"[(int)(nykit::rnd(r) * 9)] : (int)(nykit::rnd(r) * 255));
        IncidentBook b; b.day = 12345;
        if (b.load(t)) { ++taken; if (how == 0) ++broke; b.discount(0); for (const IncidentDebt& x : b.debts) b.of(x); if (!std::isfinite(b.quiet) || b.notes.size() > 60) ++broke; IncidentBook c; if (!c.load(b.save())) ++broke; } else if (b.day != 12345) ++broke;
    }
    check(broke == 0, "damaged saves are refused or harmless", broke);
    std::printf("  %d of 4000 damaged ones could still be read\n", taken);
}

// The same evening at two frame rates.
void rates() {
    std::printf("frame rates\n");
    int apart = 0, n = 0;
    for (const char* key : { "snatcher", "oldman", "tourist", "washer", "plank", "ducks", "eggs", "dog", "lift", "rings" }) {
        float s[3]; std::string e[3]; int i = 0;
        for (float fps : { 15.0f, 60.0f, 240.0f }) { Incidents d; d.init(town.city, town.net, town.tops, &town.d, walk, 31); Bot b(d, 8); b.solids = &solids; BotWay w; w.say = { "let", "no", "lead", "crank", "stop", "cover", "wind", "run" }; const BotRun r = b.play(incidentKind(key), anchors[6], w, 1 / fps); s[i] = r.seconds; e[i++] = r.ending; }
        const bool same = e[0] == e[1] && e[1] == e[2] && std::fabs(s[0] - s[1]) < 5 + .12f * s[1] && std::fabs(s[2] - s[1]) < 5 + .12f * s[1];
        std::printf("  %-9s %5.1f %5.1f %5.1f s  %s %s %s\n", key, s[0], s[1], s[2], e[0].c_str(), e[1].c_str(), e[2].c_str());
        apart += !same; ++n;
    }
    check(apart == 0, "it goes the same at 15, 60 and 240 frames a second", apart);
}
// look <key> <seconds> <out.bmp> [answers,with,commas] [along,up,in of the eye, along,up,in of what it looks at]
int look(int argc, char** argv) {
    static IncidentEye eye;
    const int kind = incidentKind(argv[2]);
    if (!eye.ready || kind < 0) { std::printf("no such thing\n"); return 1; }
    Bot bot(inc, 77); bot.solids = &solids;
    BotWay w;
    if (argc > 5) { std::string s = argv[5]; for (size_t a = 0; a < s.size();) { size_t b = s.find(',', a); if (b == std::string::npos) b = s.size(); w.say.push_back(s.substr(a, b - a)); a = b + 1; } }
    size_t from = argc > 7 ? (size_t)std::atoi(argv[7]) : 4;
    while (from < 200 && !inc.begin(kind, anchors[from % anchors.size()], 10, 140)) ++from;
    bot.stopAt = (float)std::atof(argv[3]);
    IncidentDebt owed;
    if (!std::strcmp(argv[2], "rival")) { owed.kind = incidentKind("wallet"); owed.ending = 4; } else { owed.kind = incidentKind("child"); owed.ending = 3; }
    bot.play(kind, anchors[from % anchors.size()], w, 1 / 60.0f, hourOf(incidentKinds()[(size_t)kind]), &owed);
    const IncidentPlay* p = inc.play();
    if (!p) { std::printf("it is over\n"); return 1; }
    const IncidentPlace& at = p->place();
    float v[6] = { -4.6f, 1.75f, -1.3f, .6f, 1.0f, .2f };
    if (argc > 6 && std::strchr(argv[6], ',')) { const char* q = argv[6]; for (float& x : v) { x = (float)std::atof(q); q = std::strchr(q, ','); if (!q) break; ++q; } }
    Vec3 o = at.at; if (argc > 8) o = std::strcmp(argv[8], "you") ? p->cast()[(size_t)std::atoi(argv[8])].pos : bot.f.player;
    const Vec3 E = o + at.along * v[0] + at.in * v[2] + Vec3(0, v[1], 0), L = o + at.along * v[3] + at.in * v[5] + Vec3(0, v[4], 0);
    std::vector<NyPart> all; town.around(all, o, 70);
    NyPart extra; eye.draw(extra, inc, bot.f.seconds, E); all.push_back(std::move(extra));
    nyPicture(all, E, L, 58, argv[4]);
    std::printf("%s stage %d: %zu people, %zu things, %zu animals, %zu of the events; eye %.1f %.1f %.1f, target %.1f %.1f %.1f\n", argv[2], p->stage(), inc.scene().people.size(), inc.things().size(), inc.animals().size(), inc.scene().things.size(), E.x, E.y, E.z, L.x, L.y, L.z);
    for (const IncidentLine& l : inc.lines()) std::printf("  %s: %s\n", l.who.c_str(), l.text.c_str());
    char b[200]; if (inc.offer(b, 200)) std::printf("  [%s]\n", b); for (const std::string& c : inc.choices()) std::printf("  - %s\n", c.c_str());
    return 0;
}
int sheet(const char* file) {
    IncidentsThings t; std::vector<IncidentPiece> all;
    for (int i = 0; i < kIncidentThings; ++i) all.push_back({ (IncidentThing)i, nykit::pose(Vec3((float)(i % 9) * 4.4f, i < 16 ? .5f : 0, (float)(i / 9) * 4.6f), .5f, 0, 0, i < 16 ? 2.4f : 1.0f) });
    t.show(all);
    std::vector<NyPart> parts(1);
    nymesh::box(parts[0].of(NySkin::Pavement), Vec3(17, -.05f, 12), Vec3(30, .05f, 24), Vec3(.36f, .36f, .35f));
    for (const NyModel& q : t.models) for (const Mat4& a : q.at) FolkMesh::append(parts[0], q.part, a);
    nyPicture(parts, Vec3(17, 17, -15), Vec3(17, 0, 11), 58, file);
    return 0;
}
} // namespace

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    const double start = nowMs();
    town.build(); walk.build(town.net);
    inc.init(town.city, town.net, town.tops, &town.d, walk);
    solids.init(town.city, town.net, town.tops, &town.d);
    anchorsOver();
    std::printf("the district in %.1f s, %zu quarters\n", (nowMs() - start) / 1000, anchors.size());
    if (argc > 1 && !std::strcmp(argv[1], "play")) playing(argc > 2 ? argv[2] : nullptr);
    else if (argc > 4 && !std::strcmp(argv[1], "look")) return look(argc, argv);
    else if (argc > 2 && !std::strcmp(argv[1], "sheet")) return sheet(argv[2]);
    else { words(); places(); director(); book(); rates(); }
    std::printf("%d checks, %d failed  (%.0f s)\n", g_checks, g_failed, (nowMs() - start) / 1000);
    return g_failed != 0;
}
