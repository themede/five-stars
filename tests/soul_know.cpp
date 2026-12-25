// soul_know.cpp - what nine thousand people know of each other after a week: does news get
// about, does it change on the way, is it put right by those who were there, and does anybody
// act on it?   bash tools/city/test.sh soul_know src/game/Soul*.cpp
#include "../src/game/SoulKnow.h"
#include "soul_grid.h"
#include <chrono>
#include <cstdio>
#include <map>
using namespace pm;
static int g_failed = 0, g_checks = 0;
static void check(bool ok, const char* what, const std::string& got) { ++g_checks; g_failed += !ok; std::printf("  %s  %-58s %s\n", ok ? "ok  " : "FAIL", what, got.c_str()); }
template <class... A> static std::string fmt(const char* f, A... a) { char t[300]; std::snprintf(t, sizeof(t), f, a...); return t; }
static double secs() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

static void sound(const SoulKnow& k, const Souls& w, const char* when) {
    std::vector<int> heads(k.facts().size(), 0), kids(k.facts().size(), 0);
    int dead = 0, twice = 0, most = 0;
    for (const Soul& s : w.all()) {
        const auto& l = k.of(s.id);
        most = std::max(most, (int)l.size());
        for (size_t i = 0; i < l.size(); ++i) {
            if (!k.is(l[i].fact)) { ++dead; continue; }
            ++heads[(size_t)l[i].fact];
            for (size_t j = 0; j < i; ++j) twice += k.is(l[j].fact) && k.fact(l[j].fact).root == k.fact(l[i].fact).root;
        }
    }
    int wrong = 0;
    for (size_t i = 0; i < heads.size(); ++i) if (k.is((int)i) && k.facts()[i].root != (int)i) ++kids[(size_t)k.facts()[i].root];
    for (size_t i = 0; i < heads.size(); ++i) if (k.is((int)i)) wrong += heads[i] != k.facts()[i].heads || kids[i] != k.facts()[i].branches;
    check(dead + twice + wrong == 0 && most <= SoulKnow::kMost, fmt("the books are right, %s", when).c_str(), fmt("%d gone, %d held twice, %d miscounted, %d at the most", dead, twice, wrong, most));
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    static Souls w;
    static SoulKnow k;
    w.init(soulGrid(), 11);
    k.init(w);
    auto live = [&](double until) { while (w.now() < until - 1e-6) { w.live(std::min(until, w.now() + 0.02)); k.update(); } };
    live(0.0);
    const double t = secs();
    live(24.0 * 6 + 10.0);
    const double both = secs() - t;
    sound(k, w, "after six days");
    const SoulKnow::Counts& c = k.counts;
    std::printf("  six days in %.1f s; facts %lld, told %lld, news %lld, bent %lld, doubted %lld, put right %lld, made up %lld (cleared %lld), forgotten %lld, wishes %lld, jealous %lld\n", both, c.facts, c.told, c.news, c.bent, c.doubted, c.corrected, c.made, c.cleared, c.forgotten, c.wishes, c.jealous);
    {
        std::map<int, int> kinds; size_t held = 0;
        for (size_t i = 0; i < k.facts().size(); ++i) if (k.is((int)i)) ++kinds[(int)k.facts()[i].tale];
        for (const Soul& s : w.all()) held += k.of(s.id).size();
        for (auto& x : kinds) std::printf(" %s %d,", soulTaleInfo((SoulTale)x.first).key, x.second);
        std::printf("\n");
        check(held > w.all().size() && held < 10 * w.all().size(), "everybody knows something, nobody everything", fmt("%.1f each", (double)held / w.all().size()));
    }
    { int lunch = 0; size_t held = 0; for (const Soul& s : w.all()) for (const SoulBelief& b : k.of(s.id)) { ++held; const SoulTale q = k.fact(b.fact).tale; lunch += q >= SoulTale::Shut && q <= SoulTale::BadFood; } check(lunch * 2 < (int)held, "there is more to talk about than lunch", fmt("%d of %zu", lunch, held)); }
    check(c.bent > c.told / 60 && c.bent < c.told / 6, "a story changes now and then", fmt("%.1f of a hundred tellings", 100.0 * c.bent / c.told));
    check(c.corrected > 20 && c.made > 5, "some of it is put right, some was never true", fmt("%lld, %lld", c.corrected, c.made));

    // Something that everybody will talk about: a shot at noon, with eight who saw it.
    int where = -1;
    for (int i = 0; i < w.ground().size() && where < 0; ++i) if (w.ground().at(i).kind == MindPlace::Eatery && w.here(i).size() >= 8) where = i;
    if (where < 0) for (int i = 0; i < w.ground().size(); ++i) if (where < 0 || w.here(i).size() > w.here(where).size()) if (w.ground().at(i).kind != MindPlace::House) where = i;
    SoulLooks red; red.coat = 3;
    const int f = k.fact(SoulTale::Shot, kSoulStranger, kSoulNobody, where, 0.6f, 0.0f, &red);
    std::vector<int> saw(w.here(where).begin(), w.here(where).begin() + std::min<size_t>(8, w.here(where).size()));
    for (int i : saw) k.see(i, f, 0.95f);
    int was = 0;
    for (double h : { 0.0, 2.0, 6.0, 12.0, 24.0, 48.0, 96.0 }) {
        live(24.0 * 6 + 10.0 + h);
        int know = 0, bent = 0, hands = 0, coat = 0, shun = 0, far_ = 0; double sure = 0;
        std::map<int, int> as;
        for (const Soul& s : w.all()) if (const SoulBelief* b = k.holds(s.id, f)) { ++know; const SoulFact& x = k.fact(b->fact); bent += x.wrong != 0; coat += x.looks.coat != 3; hands = std::max(hands, (int)b->hands); sure += b->sure; ++as[(int)x.tale]; shun += k.shuns(s.id, where) > 0.25f; far_ += w.ground().metres(w.homes()[(size_t)s.home].place, where) > 1200.0f; }
        std::printf("    after %3.0f h: %4d know of it, %3d not as it was (%d with another coat), sure %.2f, through %d mouths, %d live far off, %d keep away;", h, know, bent, coat, know ? sure / know : 0.0, hands, far_, shun);
        for (auto& x : as) std::printf(" %s %d", soulTaleInfo((SoulTale)x.first).key, x.second);
        std::printf("\n");
        if (h == 24.0) { was = know; check(know > 60 && know < (int)w.all().size() / 2, "by tomorrow it is known round about", fmt("%d from %zu who saw it", know, saw.size())); check(bent > know / 12 && bent < know * 3 / 4, "and not everywhere in the same words", fmt("%d of %d", bent, know)); check(far_ < know / 2 + 10, "further off less than near by", fmt("%d of %d", far_, know)); }
        if (h == 96.0) check(know < 6 * was, "it does not go on for ever", fmt("%d after four days, %d after one", know, was));
    }
    sound(k, w, "after the shot");
    // What the radio says.
    const int g = k.fact(SoulTale::Fire, kSoulNobody, kSoulNobody, where, 0.8f);
    k.broadcast(g, 0.2f);
    live(w.now() + 8.0);
    { int know = 0; for (const Soul& s : w.all()) know += k.holds(s.id, g) != nullptr; check(know > (int)w.all().size() / 14, "the radio reaches further than a mouth", fmt("%d", know)); }
    // Gossip comes to the ears of whom it is about.
    check(c.cleared > 0, "lies come out", fmt("%lld", c.cleared));
    check(c.jealous < 400, "jealousy has its reasons", fmt("%lld in ten days", c.jealous));
    // The save.
    {
        const std::string text = k.save();
        int had = 0, has = 0;
        for (const Soul& s : w.all()) had += k.holds(s.id, f) != nullptr && k.fact(k.holds(s.id, f)->fact).looks.any();
        static SoulKnow v;
        v.init(w);
        const bool ok = v.load(text);
        for (const Soul& s : w.all()) for (const SoulBelief& b : v.of(s.id)) has += v.fact(b.fact).tale != SoulTale::Fire && v.fact(b.fact).looks.any();
        sound(v, w, "after loading");
        check(ok && has >= had && had > 0 && text.size() < 1500000, "the save keeps what is said of him", fmt("%d of %d, %zu kB", has, had, text.size() / 1024));
        check(!v.load("rubbish") && !v.load(""), "a save that is none", "");
        w.lore = &k;
    }
    // The cost alone.
    {
        const double a = secs();
        double souls = 0;
        const double from = w.now();
        while (w.now() < from + 12.0) { const double b = secs(); w.live(w.now() + 0.02); souls += secs() - b; k.update(); }
        const double all = secs() - a - souls, frames = 12.0 * 40.0 * 60.0;
        check(all / frames < 0.0001, "a frame of it is cheap", fmt("%.4f ms", 1e3 * all / frames));
    }
    for (int i : { 700, 3100, 6400 }) { std::printf("\n%s", w.about(i).c_str()); for (const SoulBelief& b : k.of(i)) std::printf("    knows %s\n", k.line(i, b).c_str()); }
    std::printf("soul_know: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
