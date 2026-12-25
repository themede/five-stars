// psyche_plays.cpp - every play and every talk, performed: is each way through reachable, does it
// end, and what does it look like in words?
//   bash build_ny/psyche/rp.sh psyche_plays tests/psyche_plays.cpp -- [name of a play, or "all" to read them]
#include "psyche_stage.h"
#include "../src/game/PsychePlays.h"
#include <cstring>
#include <set>
using namespace pm;

static int g_failed = 0, g_checks = 0;
static void check(bool ok, const char* what, const std::string& got) { ++g_checks; g_failed += !ok; std::printf("  %s  %-66s %s\n", ok ? "ok  " : "FAIL", what, got.c_str()); }
static std::string fmt(const char* f, double a, double b = 0, double c = 0) { char t[160]; std::snprintf(t, sizeof(t), f, a, b, c); return t; }

int main(int argc, char** argv) {
    const std::string read = argc > 1 ? argv[1] : "";
    const auto& all = psyPlays();
    int bad = 0, lines = 0; std::set<int> owners;
    for (const PsyPlay& p : all) {
        const int n = (int)p.beats.size();
        std::vector<char> seen((size_t)n, 0); std::vector<int> go{ 0 };
        while (!go.empty()) {
            const int i = go.back(); go.pop_back();
            if (i < 0 || i >= n || seen[(size_t)i]) continue;
            seen[(size_t)i] = 1;
            const PsyBeat& b = p.beats[(size_t)i];
            if (b.asks != PsyTrait::Count && (b.or_ <= i || b.or_ >= n)) { ++bad; std::printf("    %s, beat %d: the other way leads nowhere\n", p.name, i); }
            if (b.asks != PsyTrait::Count) go.push_back(b.or_);
            if (!b.ends) go.push_back(i + 1);
            if (b.ends && b.asks != PsyTrait::Count) { ++bad; std::printf("    %s, beat %d: asks and ends\n", p.name, i); }
            if (!p.needs && b.who) { ++bad; std::printf("    %s, beat %d: nobody there to do it\n", p.name, i); }
        }
        for (int i = 0; i < n; ++i) {
            const PsyBeat& b = p.beats[(size_t)i];
            if (!seen[(size_t)i]) { ++bad; std::printf("    %s, beat %d is never reached\n", p.name, i); }
            // Whoever answers does it to a question; whoever takes the other way has not just answered it.
            if (std::strlen(b.text) > 84) { ++bad; std::printf("    %s, beat %d is too long\n", p.name, i); }
            for (const char* c = b.text; *c; ++c) if (*c < 32 || *c > 126) { ++bad; break; }
            lines += *b.text != 0;
        }
        if (!p.beats.back().ends) { ++bad; std::printf("    %s has no end\n", p.name); }
        for (int k = 0; k < kPsyKinds; ++k) { int c = 0; for (uint64_t m = p.who; m; m &= m - 1) ++c; if (c <= 6 && (p.who & psywho::bit((PsyKind)k))) owners.insert(k); }
    }
    int talkBad = 0, talkLines = 0; std::set<std::string> texts; int twice = 0;
    for (const PsyTalk& t : psyTalks()) {
        talkBad += t.lines.size() < 3 || !t.ties;
        for (const char* l : t.lines) { ++talkLines; talkBad += std::strlen(l) > 84 || std::strlen(l) < 3; for (const char* c = l; *c; ++c) talkBad += *c < 32 || *c > 126; if (std::strlen(l) > 22) twice += !texts.insert(l).second; }
    }
    check(bad == 0, "every way through a play leads to an end", fmt("%.0f plays, %.0f lines", (double)all.size(), lines));
    check(talkBad == 0 && twice == 0, "the talks", fmt("%.0f of %.0f lines, %.0f of them twice", (double)psyTalks().size(), talkLines, twice));
    check((int)owners.size() >= kPsyKinds - 2, "characters with a play of their own", fmt("%.0f of %.0f", (double)owners.size(), kPsyKinds));

    // ---- each play, performed before ten different strangers ----
    int stuck = 0, ended = 0, silent = 0, walked = 0, branching = 0, both = 0; double longest = 0.0;
    for (size_t i = 0; i < all.size(); ++i) {
        const PsyPlay& p = all[i];
        std::set<std::string> ways;
        const bool show = read == "all" || read == p.name;
        for (uint32_t seed = 1; seed <= 10; ++seed) {
            PsyStage st; st.open(seed * 131u + (uint32_t)i); st.mind.bustle = 0.0f; st.mind.talkative = false;
            std::vector<int> can; for (int k = 0; k < kPsyKinds; ++k) if (p.who & psywho::bit((PsyKind)k)) can.push_back(k);
            const PsyKind kind = (PsyKind)can[(size_t)(seed * 7u) % can.size()];
            const bool kid = kind == PsyKind::Prankster || kind == PsyKind::TimidChild;
            const uint32_t a = st.add(Vec3(0, 0, 0), 0.0f, !p.stands && seed % 2, kid ? 9 : 40);
            const uint32_t b = p.needs ? st.add(Vec3(1.2f, 0, 5.5f), PI, seed % 3 == 0, 45) : 0u;
            st.f.player = Vec3(6, 0, 3); st.f.eye = st.f.player; st.step(1.0f / 30.0f);
            st.mind.recast(a, kind); if (b) st.mind.recast(b, (PsyKind)((seed * 11u + i) % 35u));
            if (!st.mind.startPlay((int)i, a, b)) { ++stuck; continue; }
            std::string way, last[2]; double t = 0.0; const Vec3 from = st.all[0].p.pos;
            if (show) std::printf("\n  %s: %s%s%s\n", p.name, psyCharacter(kind).name, b ? ", with " : "", b ? psyCharacter(st.mind.self(b)->kind).name : "");
            for (; t < 60.0 && st.mind.playing(); t += 1.0 / 30.0) {
                st.step(1.0f / 30.0f);
                for (const PsySpeech& s : st.mind.speech()) {
                    const int w = s.key == a ? 0 : 1;
                    if (last[w] == s.text) continue;
                    last[w] = s.text; way += s.text;
                    if (show) std::printf("    %4.1f  %s \"%s\"\n", t, w ? "        " : "", s.text.c_str());
                }
            }
            stuck += st.mind.playing() > 0; ended += st.mind.playing() == 0; silent += way.empty(); longest = std::max(longest, t); walked += lengthXZ(st.all[0].p.pos - from) > 0.8f;
            ways.insert(way);
        }
        bool forks = false; for (const PsyBeat& b : p.beats) forks |= b.asks != PsyTrait::Count;
        branching += forks; both += forks && ways.size() > 1;
        if (forks && ways.size() < 2) std::printf("    always the same: %s\n", p.name);
    }
    check(stuck == 0 && longest < 40.0, "every one comes to an end", fmt("%.0f ended, %.0f did not, the longest %.0f s", ended, stuck, longest));
    check(silent <= ended / 20, "something is said in them", fmt("%.0f silent", silent));
    check(both >= branching * 9 / 10, "the stranger decides how it ends", fmt("%.0f of %.0f that have two ways", both, branching));

    // ---- left alone for five minutes, a street plays by itself ----
    PsyStage st; st.open(5); st.crowd(36, 60.0f); st.f.player = Vec3(1, 0, 0); st.f.eye = st.f.player;
    std::map<std::string, int> names; std::string was; int most = 0;
    for (int i = 0; i < 300 * 30; ++i) { st.step(1.0f / 30.0f); most = std::max(most, st.mind.playing()); }
    check(st.mind.counts.plays >= 6 && st.mind.counts.talks >= 3 && most <= 2, "five minutes of a street", fmt("%.0f plays, %.0f talks, at most %.0f at once", (double)st.mind.counts.plays, (double)st.mind.counts.talks, most));
    // A shot ends every play at once.
    st.run(1.0); int k = 0; for (; k < 9000 && !st.mind.playing(); ++k) st.step(1.0f / 30.0f);
    const int before = st.mind.playing(); st.mind.happened(PsyWhat::Shot, st.f.player, 1.0f, true); st.run(4.0);
    check(before > 0 && st.mind.playing() == 0, "a shot ends the play", fmt("%.0f, then %.0f", before, st.mind.playing()));
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
