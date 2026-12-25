// psyche_kinds.cpp - do forty characters really do forty things? Each on the same street, hundreds
// of times, before the same shot, fall, crash, fight, shove; counted by what they did first.
//   bash build_ny/psyche/rp.sh psyche_kinds tests/psyche_kinds.cpp -- [runs of each, 12]
#include "psyche_stage.h"
#include <chrono>
#include <cstdlib>
#include <set>
using namespace pm;

static int g_failed = 0, g_checks = 0;
static void check(bool ok, const char* what, const std::string& got) { ++g_checks; g_failed += !ok; std::printf("  %s  %-66s %s\n", ok ? "ok  " : "FAIL", what, got.c_str()); }
static std::string fmt(const char* f, double a, double b = 0, double c = 0) { char t[160]; std::snprintf(t, sizeof(t), f, a, b, c); return t; }
static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

static const PsyWhat kDoes[] = { PsyWhat::Shot, PsyWhat::Gun, PsyWhat::Threat, PsyWhat::Down, PsyWhat::Crash, PsyWhat::Fist, PsyWhat::Bump };
constexpr int kDoesN = 7;

// The first thing each of forty does; everybody on the same street is one run.
static PsyAct first(int kind, int what, uint32_t seed, float dt) {
    PsyStage st; st.open(seed * 31u + (uint32_t)kind * 7u + (uint32_t)what);
    const PsyCharacter& c = psyCharacter((PsyKind)kind);
    const uint32_t me = st.add(Vec3(0.5f, 0, 0), 0.0f, true, c.from + (int)((float)(std::min(c.to, 80) - c.from) * st.roll()), c.sex);
    st.crowd(7, 34.0f);
    st.f.player = Vec3(1.5f, 0, 9.0f); st.f.eye = st.f.player; st.mind.bustle = 0.02f; st.mind.talkative = false;
    st.step(dt); st.mind.recast(me, (PsyKind)kind); st.run(0.5, dt);
    const Vec3 it = st.all[0].p.pos;
    const PsyWhat w = kDoes[what];
    if (w == PsyWhat::Gun) st.f.armed = true;
    else if (w == PsyWhat::Down) { st.all[1].p.pos = it + Vec3(0, 0, 8); st.all[1].was = false; st.step(dt); st.mind.happened(w, st.all[1].p.pos, 1.0f, false, 2); }
    else if (w == PsyWhat::Threat) { st.f.armed = st.f.aiming = true; st.f.player = it + Vec3(0, 0, 3.0f); st.f.look = Vec3(0, 0, -1); st.mind.happened(w, st.f.player, 1.0f, true, me); }
    else st.mind.happened(w, it + Vec3(0.5f, 0, 9.0f), 1.0f, true, w == PsyWhat::Bump ? me : 0);
    PsyAct a = PsyAct::None;
    for (double t = 0.0; t < 5.0; t += dt) { st.step(dt); const PsyAct k = st.mind.self(me)->act; if (k != PsyAct::None && k != PsyAct::Glance && k < PsyAct::CheckTime) { a = k; if (st.mind.self(me)->on.what == w) break; } }
    return a;
}

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const int runs = argc > 1 ? std::atoi(argv[1]) : 60;
    // ---- the words ----
    const auto& l = PsycheWords::lines();
    size_t longest = 0; int odd = 0; std::map<std::string, int> twice; std::map<int, int> own;
    for (const auto& w : l) {
        const std::string t = w.text; longest = std::max(longest, t.size()); ++twice[t];
        for (char c : t) odd += c < 32 || c > 126;
        for (size_t i = t.find('{'); i != std::string::npos; i = t.find('{', i + 1)) { const std::string k = t.substr(i, t.find('}', i) - i + 1); odd += k != "{he}" && k != "{He}" && k != "{him}" && k != "{his}"; }
        for (int k = 0; k < kPsyKinds; ++k) if (w.sheet->who & psywho::bit((PsyKind)k)) { int n = 0; for (uint64_t m = w.sheet->who; m; m &= m - 1) ++n; if (n <= 4) ++own[k]; }
    }
    int same = 0, least = 999; for (const auto& t : twice) same += t.second > 1 ? t.second - 1 : 0;
    for (int k = 0; k < kPsyKinds; ++k) least = std::min(least, own[k]);
    check(l.size() > 1300 && longest <= 84 && odd == 0, "lines, none too long to be read over a head", fmt("%.0f, the longest %.0f letters, %.0f odd", (double)l.size(), (double)longest, odd));
    check(same <= 6 && least >= 5, "each character has words of their own", fmt("at least %.0f; %.0f lines stand twice", least, same));

    // ---- what they do ----
    std::printf("\n  the first thing done, most often and next, of %d runs\n  %-44s", runs, "");
    for (int w = 0; w < kDoesN; ++w) std::printf("%-24.23s", psyWhatName(kDoes[w])); std::printf("\n");
    static int did[40][kDoesN][kPsyActs] = {}; float gap = 0.0f; int pairs = 0, near_ = 0; std::set<int> acts;
    const double t0 = now();
    for (int k = 0; k < kPsyKinds; ++k) {
        std::printf("  %-44s", psyCharacter((PsyKind)k).name);
        for (int w = 0; w < kDoesN; ++w) {
            for (int r = 0; r < runs; ++r) ++did[k][w][(int)first(k, w, (uint32_t)r + 1u, 1.0f / 30.0f)];
            int a = 0, b = -1;
            for (int i = 1; i < kPsyActs; ++i) if (did[k][w][i] > did[k][w][a]) a = i;
            for (int i = 0; i < kPsyActs; ++i) if (i != a && did[k][w][i] > 0 && (b < 0 || did[k][w][i] > did[k][w][b])) b = i;
            for (int i = 0; i < kPsyActs; ++i) if (did[k][w][i]) acts.insert(i);
            char t[64]; std::snprintf(t, sizeof(t), "%.13s %d%s%.8s", psyActName((PsyAct)a), did[k][w][a], b >= 0 ? "/" : "", b >= 0 ? psyActName((PsyAct)b) : ""); std::printf("%-24.23s", t);
        }
        std::printf("\n");
    }
    // How far apart two characters are: half the sum of the differences in what they do, 0 the same .. 1 nothing in common.
    float closest = 9.0f; int ca = 0, cb = 0;
    for (int a = 0; a < kPsyKinds; ++a) for (int b = a + 1; b < kPsyKinds; ++b) {
        float d = 0.0f;
        for (int w = 0; w < kDoesN; ++w) for (int i = 0; i < kPsyActs; ++i) d += std::fabs((float)(did[a][w][i] - did[b][w][i])) / (2.0f * (float)runs * (float)kDoesN);
        gap += d; ++pairs; near_ += d < 0.22f; if (d < 0.22f && argc > 2) std::printf("    alike %.2f: %s, %s\n", (double)d, psyCharacter((PsyKind)a).name, psyCharacter((PsyKind)b).name); if (d < closest) { closest = d; ca = a; cb = b; }
    }
    std::printf("  (%.1f s) the two most alike: %s and %s, %.2f\n", now() - t0, psyCharacter((PsyKind)ca).name, psyCharacter((PsyKind)cb).name, closest);
    check(gap / (float)pairs > 0.5f, "two characters do different things more often than not", fmt("%.2f apart", gap / (float)pairs));
    check((float)near_ < 0.03f * (float)pairs, "hardly any two are the same person twice", fmt("%.0f of %.0f pairs", near_, pairs));
    check(acts.size() >= 26, "different things done", fmt("%.0f", (double)acts.size()));
    auto share = [&](PsyKind k, int w, std::initializer_list<PsyAct> a) { int n = 0; for (PsyAct i : a) n += did[(int)k][w][(int)i]; return (float)n / (float)runs; };
    check(share(PsyKind::Hero, 5, { PsyAct::StepIn }) > 0.6f, "the brave one steps in at a fight", fmt("%.2f", share(PsyKind::Hero, 5, { PsyAct::StepIn })));
    check(share(PsyKind::Coward, 0, { PsyAct::Flee, PsyAct::Hide, PsyAct::Duck }) > 0.8f, "the coward is gone at a shot", fmt("%.2f", share(PsyKind::Coward, 0, { PsyAct::Flee, PsyAct::Hide, PsyAct::Duck })));
    check(share(PsyKind::Healer, 3, { PsyAct::Help, PsyAct::CallHelp }) > 0.7f, "the nurse goes to whoever is down", fmt("%.2f", share(PsyKind::Healer, 3, { PsyAct::Help, PsyAct::CallHelp })));
    check(share(PsyKind::Thief, 3, { PsyAct::Steal }) > 0.5f, "... and so does the thief", fmt("%.2f", share(PsyKind::Thief, 3, { PsyAct::Steal })));
    check(share(PsyKind::Filmer, 4, { PsyAct::Film }) > 0.7f, "the one with the telephone films", fmt("%.2f", share(PsyKind::Filmer, 4, { PsyAct::Film })));

    // ---- days, and what is told ----
    {
        PsyStage st; st.open(77); st.mind.bustle = 0.0f;
        const uint32_t a = st.add(Vec3(0, 0, 0), 0, false, 40), b = st.add(Vec3(0.9f, 0, 0), PI, false, 41), far_ = st.add(Vec3(0, 0, 25), 0, false, 30);
        st.f.player = st.f.eye = Vec3(1.0f, 0, 3.0f); st.step(0.03f); st.mind.recast(a, PsyKind::Gossip); st.mind.recast(b, PsyKind::Lonely);
        st.all[0].p.pair = st.all[1].p.pair = 5;
        st.mind.happened(PsyWhat::Helped, st.f.player, 1.0f, true, a); st.run(3.0);
        const float mine = st.mind.self(a)->regard, other = st.mind.self(b)->regard, none = st.mind.self(far_)->regard;
        check(mine > 0.3f && std::fabs(none) < 0.05f, "one he has helped thinks well of him, a stranger nothing", fmt("%.2f, %.2f", mine, none));
        const std::string text = st.mind.save();
        Psyche two; two.init(1); const bool ok = two.load(text);
        check(ok && two.save() == text, "saved and loaded, it is the same", fmt("%.0f letters", (double)text.size()));
        Psyche bad; bad.init(1); check(!bad.load("psyche 1 5") && !bad.load("nonsense") && !bad.load("psyche 1 0 1 7 1 1 1 99 0 0 0 0 0"), "and a broken page is refused", "");
        float day[8] = {}; for (int d = 0; d < 8; ++d) { day[d] = st.mind.self(a)->regard; ++st.f.day; st.run(0.3); }
        check(day[7] < day[0] && day[7] > 0.1f, "a good turn is remembered after a week, and less", fmt("%.2f, then %.2f", day[0], day[7]));
        st.mind.bustle = 3.0f; st.f.player = Vec3(1.0f, 0, 6.0f); st.run(150.0);
        for (int i = 0; i < 2; ++i) st.all[(size_t)i].p.pair = 5;
        check(st.mind.self(b)->regard > other + 0.02f || st.mind.counts.told > 0, "the gossip has told the other", fmt("%.2f, was %.2f", st.mind.self(b)->regard, other));
        // The same face on the same corner is the same person.
        Psyche again; again.init(77); again.load(st.mind.save()); PsyFeed f = st.f; f.people = &st.list; again.update(f, 0.03f);
        check(again.self(a) && again.self(a)->soul == st.mind.self(a)->soul && std::fabs(again.self(a)->regard - st.mind.self(a)->regard) < 0.05f, "met anew, it is the same soul", fmt("%.2f", again.self(a) ? again.self(a)->regard : 9.0));
    }
    // ---- a crowd's fright, up and down again; the same at any frame rate ----
    float peak[3], after_[3]; int ran[3];
    const float rates[] = { 15.0f, 60.0f, 144.0f };
    for (int r = 0; r < 3; ++r) {
        peak[r] = after_[r] = 0.0f; ran[r] = 0;
        for (uint32_t seed = 1; seed <= 4; ++seed) {
            PsyStage st; st.open(seed); st.crowd(40, 70.0f); st.f.player = Vec3(1, 0, 0); st.f.eye = st.f.player; st.mind.talkative = false; st.run(2.0, 1.0f / rates[r]);
            st.mind.happened(PsyWhat::Shot, Vec3(1, 0, 1), 1.0f, true); st.run(3.0, 1.0f / rates[r]);
            float s = 0.0f; int n = 0; for (const auto& o : st.mind.all()) { s += o.second.fear; ++n; ran[r] += o.second.act == PsyAct::Flee || o.second.act == PsyAct::Hide || o.second.act == PsyAct::Duck; } peak[r] += s / (float)n / 4.0f;
            st.run(75.0, 1.0f / rates[r]);
            s = 0.0f; n = 0; for (const auto& o : st.mind.all()) { s += o.second.fear; ++n; } after_[r] += s / (float)n / 4.0f;
        }
    }
    std::printf("  a shot among forty, at 15, 60 and 144 frames a second: fright %.2f %.2f %.2f, a minute later %.2f %.2f %.2f, running or down %d %d %d of 160\n", peak[0], peak[1], peak[2], after_[0], after_[1], after_[2], ran[0], ran[1], ran[2]);
    check(peak[1] > 0.3f && after_[1] < 0.1f, "fright goes up, and is gone after a minute", "");
    check(std::fabs(peak[0] - peak[1]) < 0.12f && std::fabs(peak[2] - peak[1]) < 0.12f && std::abs(ran[0] - ran[2]) < 32, "the same at any frame rate", "");
    // ---- what it costs ----
    PsyStage st; st.open(3); st.crowd(90, 110.0f); st.f.player = Vec3(1, 0, 0); st.f.eye = st.f.player; st.run(2.0);
    double cost = 0.0, worst = 0.0; int frames = 0;
    for (int i = 0; i < 60 * 40; ++i) {
        if (i % 600 == 60) st.mind.happened(PsyWhat::Shot, Vec3(1, 0, (float)(i / 100)), 1.0f, true); if (i % 600 == 300) st.mind.happened(PsyWhat::Crash, Vec3(3, 0, 10), 1.0f);
        st.f.seconds += 1.0 / 60.0; st.list.clear(); for (const auto& a : st.all) st.list.push_back(a.p); st.f.people = &st.list;
        const double a = now(); st.mind.update(st.f, 1.0f / 60.0f); const double d = now() - a; cost += d; worst = std::max(worst, d); ++frames; st.f.seconds -= 1.0 / 60.0; if (i % 4 == 0) st.step(1.0f / 60.0f);
    }
    check(cost / frames < 0.00025, "ninety heads", fmt("%.4f ms a frame, the worst %.2f", 1000.0 * cost / frames, 1000.0 * worst));
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
