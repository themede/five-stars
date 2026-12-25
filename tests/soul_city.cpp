// soul_city.cpp - all of the souls' things together in the district: made on a thread, walked about
// in, spoken with, shot at, saved.   bash tools/city/test.sh soul_city src/game/Soul*.cpp
#include "minds_run.h"
#include "../src/game/SoulTalk.h"
#include <chrono>
#include <cstdio>
#include <set>
using namespace pm;
static int g_failed = 0, g_checks = 0;
static void check(bool ok, const char* what, const std::string& got) { ++g_checks; g_failed += !ok; std::printf("  %s  %-58s %s\n", ok ? "ok  " : "FAIL", what, got.c_str()); }
template <class... A> static std::string fmt(const char* f, A... a) { char t[300]; std::snprintf(t, sizeof(t), f, a...); return t; }
static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const int show = argc > 1 ? std::atoi(argv[1]) : 6;
    static MindsRun r;
    r.build();
    static SoulCity c; static SoulTalk talk;
    const int day0 = 23;                                      // a Wednesday of the fourth week
    r.f.day = day0;
    double t0 = now();
    c.init(r.minds, day0, 12.4f);
    const double made = now() - t0;
    c.wait();
    const double all = now() - t0;
    check(made < 0.5 && all < 60.0, "it is made on the side", fmt("%.2f s of the game's, %.1f s in all", made, all));
    check(c.ready() && c.souls.all().size() > 8000 && std::fabs(c.souls.now() - (24.0 * 2 + 12.4)) < 0.2, "at the right hour of the right day", fmt("%d souls, day %d of theirs, %.1f h", (int)c.souls.all().size(), c.souls.day(), c.souls.hour()));
    talk.init(c);
    r.clockSpeed = 1.0f / 40.0f;
    r.go(Vec3(0, 1.7f, 0), 12.4f);
    double seconds = 0.0, talkCost = 0.0, talkWorst = 0.0; int frames = 0;
    std::vector<std::string> heard;
    std::set<std::string> lines;
    SoulCityFeed cf; cf.mind = &r.f; cf.clock = r.clockSpeed; cf.him.coat = 3;
    SoulTalkFeed tf;
    int most = 0;
    auto step = [&](float dt) {
        c.update(cf, dt);
        r.step(dt);
        tf.seconds = r.f.seconds; tf.player = r.f.player; tf.look = r.f.fwd; tf.hour = r.f.hour; tf.cash = 200; tf.afoot = true;
        const double a = now();
        talk.update(tf, dt);
        const double d = now() - a;
        talkCost += d; talkWorst = std::max(talkWorst, d); ++frames; seconds += dt;
        int v = 0;
        for (const ChatSpeech& s : talk.speech()) { v += s.tone != ChatTone::Answer; if (s.age < dt * 1.01f || s.age == 0.0f) { const int i = c.legs.soulOf(s.key); const std::string l = (i >= 0 ? c.souls.at(i).name() : "?") + ": " + s.text; if (heard.empty() || heard.back() != l) { heard.push_back(l); lines.insert(s.text); } } }
        most = std::max(most, v);
    };
    // The player goes where people are, and stands about.
    r.f.afoot = true;
    // Three corners, for at one it hangs on who happens to come by.
    const Vec3 corners[] = { Vec3(0, 1.7f, 0), Vec3(60, 1.7f, 90), Vec3(430, 1.7f, -330) };
    for (int i = 0; i < 30 * 120; ++i) {
        if (i % 1200 == 0) { const size_t had = heard.size(); r.go(corners[i / 1200], r.f.hour); r.f.afoot = true; std::printf("    %zu lines so far\n", had); }
        if (i % 300 == 60) {
            const SoulNear* best = nullptr; int crowd = 0;
            for (const SoulNear& n : c.near_()) { int k = 0; for (const SoulNear& o : c.near_()) k += lengthSq(o.pos - n.pos) < 100.0f; if (k > crowd) { crowd = k; best = &n; } }
            if (best) { r.f.player = best->pos + Vec3(1.5f, 0, 0); r.f.eye = r.f.player + Vec3(0, 1.7f, 0); }
        }
        step(1.0f / 30.0f);
    }
    std::printf("    heard in %.0f s:\n", seconds);
    for (size_t i = 0; i < heard.size() && i < 40; ++i) std::printf("      %s\n", heard[i].c_str());
    check((int)c.near_().size() > 40, "residents in the street", fmt("%d", (int)c.near_().size()));
    check(heard.size() > 12.0 / 70.0 * seconds && most <= 3, "one hears them, three at once at the most", fmt("%d lines, %d talks, %d on the phone, %d to themselves, %d hails, at most %d at once", (int)heard.size(), talk.counts.talks, talk.counts.phones, talk.counts.solo, talk.counts.hails, most));
    check(1000.0 * talkCost / frames < 0.05, "the talk costs next to nothing", fmt("%.4f ms a frame, worst %.2f; the souls %.4f, worst %.2f", 1000.0 * talkCost / frames, 1000.0 * talkWorst, 1000.0 * c.cost.mean, 1000.0 * c.cost.worst));

    // Two who know each other, any two: whole talks.
    int firstAll = 0, firstNew = 0, n = 0, total = 0, spoken = 0, bad = 0, maxTurns = 0;
    std::set<std::string> uniq; std::string firstBad;
    const long long toldWas = talk.counts.told;
    for (int i = 11; i < (int)c.souls.all().size() && n < 400; i += 19) {
        const Soul& s = c.souls.at(i);
        if (s.age < 10 || s.ties.empty()) continue;
        const int o = s.ties[(size_t)(s.seed % s.ties.size())].who;
        if (!c.souls.is(o) || c.souls.at(o).age < 6) continue;
        r.f.seconds += 40.0; tf.seconds = r.f.seconds; talk.say.clock(tf.seconds);
        const std::vector<std::string> t = talk.script(i, o, 45.0f);
        ++n; maxTurns = std::max(maxTurns, (int)t.size());
        const SoulTie* k = c.souls.tie(i, o);
        if (n % 60 == 1 && n / 60 < show) { std::printf("    -- %s, %d, %s, to %s, %d (%s)\n", s.name().c_str(), s.age, soulTradeName(s.trade), c.souls.at(o).name().c_str(), c.souls.at(o).age, k ? soulKinName(k->kin) : "?"); for (const std::string& l : t) std::printf("      %s\n", l.c_str()); }
        for (const std::string& l : t) {
            const std::string w = l.substr(l.find(": ") + 2);
            ++spoken; total += (int)w.size();
            if (w.size() > 22) { const bool nw = uniq.insert(w).second; if (n <= 120) { ++firstAll; firstNew += nw; } } else ++bad;
            for (const char* x : { "<", ">", "{", "}", "|", "[", "]", "  ", " .", " ,", "..  ", " at at", " a a ", "the the", " i ", "I is", "I has", "you is", "you has", "at there" })
                if (w.find(x) != std::string::npos && firstBad.empty()) firstBad = "\"" + std::string(x) + "\" in: " + w;
        }
    }
    std::printf("    in the first talks: %d of %d new\n", firstNew, firstAll);
    const int longer = spoken - bad;
    check(firstBad.empty(), "no seams show", firstBad.empty() ? fmt("%d sentences", spoken) : firstBad);
    check(firstNew > firstAll * 17 / 20 && (int)uniq.size() > longer * 6 / 10, "nobody repeats himself: two hours of listening", fmt("%d of %d sentences longer than a greeting are new; %d phrases", (int)uniq.size(), longer, (int)talk.say.phrases()));
    check(talk.counts.told - toldWas > n / 3, "in most talks something is really told", fmt("%lld in %d", (long long)talk.counts.told - toldWas, n));

    // ---- the player speaks ----
    int answered = 0, asked = 0, ways = 0, left_ = 0, news = 0; std::set<std::string> rowsSeen;
    const double metBefore = (double)c.you.known();
    for (int trial = 0; trial < 12 && !c.near_().empty(); ++trial) {
        const SoulNear* who = nullptr;
        for (const SoulNear& x : c.near_()) if (!c.you.face(x.soul) || trial > 8) if (!who || x.away < who->away) who = &x;
        if (!who) break;
        const int soul = who->soul; const uint32_t key = who->key;
        r.f.player = who->pos + Vec3(1.2f, 0, 0); r.f.eye = r.f.player + Vec3(0, 1.7f, 0);
        step(1.0f / 30.0f);
        if (!talk.has(key)) continue;
        talk.open(key);
        if (trial < 3) std::printf("    -- the player to %s, %d, %s\n", c.souls.at(soul).name().c_str(), c.souls.at(soul).age, soulTradeName(c.souls.at(soul).trade));
        for (int q = 0; q < 7 && talk.on(); ++q) {
            const std::vector<std::string> rows = talk.rows();
            for (const std::string& t : rows) rowsSeen.insert(t);
            size_t k = (size_t)((trial * 3 + q) % (int)rows.size());
            if (q == 0) k = 2;                                  // the news
            const size_t from = heard.size();
            ++asked;
            const ChatOtherDoes d = talk.choose((int)k);
            const std::string row = rows[k];
            for (int f2 = 0; f2 < 30 * 7; ++f2) step(1.0f / 30.0f);
            std::string got;
            for (size_t h = from; h < heard.size(); ++h) if (heard[h].compare(0, c.souls.at(soul).name().size(), c.souls.at(soul).name()) == 0) got += " / " + heard[h].substr(c.souls.at(soul).name().size() + 2);
            answered += !got.empty(); news += q == 0 && got.size() > 40;
            if (trial < 3) std::printf("      > %s\n     %s\n", row.c_str(), got.c_str());
            if (d == ChatOtherDoes::Way) ++ways;
            if (d == ChatOtherDoes::Leave) { ++left_; break; }
        }
        talk.close(true);
        if (talk.takeCash() < 0) ++g_failed;
    }
    check(asked > 25 && answered > asked / 2, "they answer the player", fmt("%d of %d, %d had news, %d had enough of him, %d kinds of row", answered, asked, news, left_, (int)rowsSeen.size()));
    check((double)c.you.known() > metBefore, "and remember that they have met", fmt("%d know him", (int)c.you.known()));

    // ---- a shot ----
    const size_t knewWas = c.know.facts().size();
    const int saw = c.did(PoliceAct::Shot, r.f.player);
    int said = 0; PoliceLook look; Vec3 where;
    int right = 0;
    for (const SoulNear& x : c.near_()) { look = PoliceLook(); if (c.testify(x.soul, PoliceAct::Shot, look, where)) { ++said; right += look.coat == 3; } }
    check(saw > 3 && c.know.facts().size() >= knewWas && said > 0 && said < saw + 5, "a shot: some saw it, some of them ring", fmt("%d noticed, %d ring, %d of them name the coat", saw, said, right));

    // ---- kept ----
    int one = -1;
    for (const SoulNear& x : c.near_()) if (c.you.face(x.soul) && c.you.face(x.soul)->face > 0.0f) one = x.soul;
    if (one >= 0) c.you.deed(one, SoulDeed::Saved, 1.0f);
    t0 = now();
    const std::string kept = c.save();
    const double tSave = now() - t0;
    static SoulCity d;
    static Minds* m2 = &r.minds;
    c.wait();
    d.init(*m2, r.f.day + 3, 9.0f);
    d.load(kept);
    d.wait();
    const SoulFace* f1 = one >= 0 ? d.you.face(one) : nullptr;
    check(f1 && f1->thanks > 0.5f, "what he did is known after loading", fmt("thanks %.2f; the save has %.0f kB, %.0f ms", f1 ? f1->thanks : -1.0f, kept.size() / 1024.0, 1000.0 * tSave));
    r.minds.setLegs(nullptr);
    if (one >= 0) std::printf("%s", c.page(one).c_str());
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
