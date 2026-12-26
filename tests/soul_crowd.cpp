// soul_crowd.cpp - gatherings with a cause, a way made for whoever carries somebody, and what they do
// about what they think of the player, in the district.   bash tools/city/test.sh soul_crowd src/game/Soul*.cpp
#include "minds_run.h"
#include "../src/game/SoulCrowd.h"
#include "../src/game/SoulJudge.h"
#include <chrono>
#include <cstdio>
using namespace pm;
static int g_failed = 0, g_checks = 0;
static void check(bool ok, const char* what, const std::string& got) { ++g_checks; g_failed += !ok; std::printf("  %s  %-58s %s\n", ok ? "ok  " : "FAIL", what, got.c_str()); }
template <class... A> static std::string fmt(const char* f, A... a) { char t[300]; std::snprintf(t, sizeof(t), f, a...); return t; }
static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    static MindsRun r;
    r.build();
    static SoulCity c; static SoulTalk talk; static SoulCrowd crowd; static SoulJudge judge;
    r.f.day = 2;
    c.init(r.minds, 2, 12.4f); c.wait();
    talk.init(c); crowd.init(c, talk, r.minds.net()); judge.init(c, talk);
    r.clockSpeed = 1.0f / 40.0f;
    r.go(Vec3(0, 1.7f, 0), 12.4f);
    r.f.afoot = true;
    SoulCityFeed cf; cf.mind = &r.f; cf.clock = r.clockSpeed; cf.him.coat = 3;
    SoulTalkFeed tf; SoulCrowdFeed wf; SoulJudgeFeed jf;
    double cost = 0.0; int frames = 0; bool judging = false; std::vector<std::string> heard;
    std::vector<ChatOrder> orders;
    auto step = [&](float dt) {
        c.update(cf, dt);
        tf.seconds = r.f.seconds; tf.player = r.f.player; tf.look = r.f.fwd; tf.hour = r.f.hour; tf.cash = 100;
        talk.update(tf, dt);
        const double a = now();
        wf.seconds = r.f.seconds; wf.player = r.f.player; crowd.update(wf, dt);
        jf.seconds = r.f.seconds; jf.player = r.f.player; if (judging) judge.update(jf, dt);
        cost += now() - a; ++frames;
        orders = crowd.orders();
        if (judging) orders.insert(orders.end(), judge.orders().begin(), judge.orders().end());
        mindBids(orders, r.bids);
        for (const ChatSpeech& s : talk.speech()) if (s.age == 0.0f || s.age < dt * 1.01f) { const int i = c.legs.soulOf(s.key); heard.push_back((i >= 0 ? c.souls.at(i).name() : "?") + ": " + s.text); }
        r.step(dt);
    };
    for (int i = 0; i < 200; ++i) step(1.0f / 30.0f);

    // ---- called by hand, where people are ----
    const SoulNear* best = nullptr; int most = 0;
    for (const SoulNear& n : c.near_()) { int k = 0; for (const SoulNear& o : c.near_()) k += lengthSq(o.pos - n.pos) < 2500.0f; if (k > most) { most = k; best = &n; } }
    r.f.player = best->pos + Vec3(3, 0, 3); r.f.eye = r.f.player + Vec3(0, 1.7f, 0);
    for (int i = 0; i < 60; ++i) step(1.0f / 30.0f);
    const int g = crowd.call(SoulCause::Protest, SoulTale::Hurt, r.f.player, kSoulNobody, 3.0f);
    heard.clear();
    int stood = 0; double at = -1.0;
    for (int i = 0; i < 30 * 45; ++i) { step(1.0f / 30.0f); int k = 0; if (!crowd.gatherings().empty()) for (const auto& s : crowd.gatherings()[0].slots) k += s.there; if (k >= 8 && at < 0) at = i / 30.0; stood = std::max(stood, k); }
    check(g >= 0 && stood >= 8, "people come together", fmt("%d stand there at most, eight of them after %.0f s; %d within fifty metres", stood, at, most));
    if (!crowd.gatherings().empty()) {
        const SoulGathering& q = crowd.gatherings()[0];
        float least = 1e9f; int facing = 0, there = 0;
        for (const auto& s : q.slots) if (s.there) if (const SoulNear* n = c.nearOf(s.soul)) { ++there; const Vec3 to = q.at - n->pos; facing += std::fabs(wrapPi(std::atan2(to.x, to.z) - n->yaw)) < 0.8f; for (const auto& o : q.slots) if (o.there && o.soul != s.soul) if (const SoulNear* m = c.nearOf(o.soul)) least = std::min(least, lengthXZ(m->pos - n->pos)); }
        check(there > 0 && facing > there * 2 / 3 && least > 0.40f, "each in his own place, looking at the one who speaks", fmt("%d of %d face him, the nearest two %.2f m apart", facing, there, least));
    } else check(false, "each in his own place, looking at the one who speaks", "it is over");
    check(crowd.counts.chants >= 3, "one calls and the others answer", fmt("%d calls", crowd.counts.chants));
    for (size_t i = 0; i < heard.size() && i < 14; ++i) std::printf("      %s\n", heard[i].c_str());

    // ---- somebody has to get through ----
    if (!crowd.gatherings().empty()) {
        const SoulGathering& q = crowd.gatherings()[0];
        const Vec3 a = q.at + q.face * 14.0f, b = q.at;
        auto inWay = [&] { int k = 0; const Vec3 d = normalizeSafe(b - a, Vec3(0, 0, 1)); for (const SoulNear& n : c.near_()) { const Vec3 e = n.pos - a; const float s = dot(e, d); k += s > 0.4f && s < 9.0f && std::fabs(e.x * d.z - e.z * d.x) < 0.45f; } return k; };
        const int was = inWay();
        wf.movers = { a }; wf.movesTo = { b };
        for (int i = 0; i < 60; ++i) step(1.0f / 30.0f);
        const int is = inWay();
        check(was == 0 || is < was, "they make way", fmt("%d in the way before, %d after; %d steps aside asked for", was, is, crowd.counts.ways));
        wf.movers.clear(); wf.movesTo.clear();
    }

    // ---- what they do about him ----
    judging = true;
    const Vec3 home = r.f.player;
    auto trial = [&](SoulDeed d, float size, int stars, bool officer, SoulVerdict want, int tries) {
        int did = 0, n = 0;
        // Back to where people are, and wait for some whom he has not met.
        r.f.player = home; r.f.eye = home + Vec3(0, 1.7f, 0);
        for (int i = 0; i < 60; ++i) step(1.0f / 30.0f);
        for (int k = 0; k < tries; ++k) {
            const SoulNear* who = nullptr;
            for (const SoulNear& x : c.near_()) if (!c.you.face(x.soul) && !x.phone && !c.souls.at(x.soul).child() && x.away < 110.0f && (!who || x.away < who->away)) who = &x;
            if (!who) break;
            const int soul = who->soul;
            r.f.player = who->pos + Vec3(std::sin(who->yaw), 0, std::cos(who->yaw)) * 5.0f;
            cf.officers.clear(); if (officer) cf.officers.push_back(r.f.player + Vec3(16, 0, 0));
            step(1.0f / 30.0f);
            c.you.deed(soul, d, size, &c.him()); c.you.deed(soul, d, 0.6f * size, &c.him());
            jf.stars = stars; cf.him.stars = stars;
            const int before = judge.counts.did[(int)want];
            for (int i = 0; i < (want == SoulVerdict::Reward ? 210 : 90); ++i) step(1.0f / 30.0f);
            did += judge.counts.did[(int)want] > before; ++n;
        }
        jf.stars = 0; cf.him.stars = 0; cf.officers.clear();
        return std::make_pair(did, n);
    };
    heard.clear();
    const auto avoid = trial(SoulDeed::Threatened, 1.0f, 0, false, SoulVerdict::Avoid, 10), row = trial(SoulDeed::Struck, 0.7f, 0, false, SoulVerdict::Confront, 14), thank = trial(SoulDeed::Saved, 1.0f, 0, false, SoulVerdict::Reward, 12),
               warn = trial(SoulDeed::Saved, 1.0f, 2, true, SoulVerdict::Warn, 10), tell = trial(SoulDeed::Knocked, 1.2f, 2, true, SoulVerdict::Betray, 10);
    check(avoid.first >= avoid.second / 3, "whoever he has pointed a gun at gets out of his way", fmt("%d of %d", avoid.first, avoid.second));
    check(row.first >= 1 && row.first < row.second, "some of those he has struck have it out with him, not all", fmt("%d of %d", row.first, row.second));
    int tips = 0; for (SoulJudge::Tip t; judge.takeTip(t);) tips += t.look.coat == 3;
    check(thank.first >= thank.second / 4 && judge.takeCash() > 0, "whoever he has saved is grateful", fmt("%d of %d", thank.first, thank.second));
    check(warn.first >= warn.second / 4, "... and warns him", fmt("%d of %d", warn.first, warn.second));
    check(tell.first >= 2 && tips > 0, "whoever he has knocked down shows the police the way", fmt("%d of %d, %d tips", tell.first, tell.second, tips));
    for (size_t i = 0, k = 0; i < heard.size() && k < 26; i += 1 + heard.size() / 40, ++k) std::printf("      %s\n", heard[i].c_str());
    const double tEach = 1000.0 * cost / frames;

    // ---- out of what they have heard ----
    const int place = c.souls.ground().nearest(MindPlace::Shop, r.f.player, 200.0f);
    int victim = 100;
    while (c.souls.at(victim).ties.size() < 6) ++victim;
    const int f = c.know.fact(SoulTale::Killed, kSoulNobody, victim, place, 0.9f);
    for (int i = 0; i < 90; ++i) c.know.see((victim * 7 + i * 83) % (int)c.souls.all().size(), f, 0.95f);
    for (const SoulTie& t : c.souls.at(victim).ties) c.know.see(t.who, f, 0.95f);
    const int calledWas = crowd.counts.called;
    int members = 0, came = 0, knew = 0; double from = 0.0;
    judging = false;
    r.clockSpeed = 1.0f / 10.0f; cf.clock = r.clockSpeed;                    // the day goes by faster
    for (int i = 0; i < 30 * 330 && c.souls.now() < 24.0 * 3 + 20.0; ++i) {
        step(1.0f / 15.0f);
        for (const SoulGathering& q : crowd.gatherings()) if (q.root == c.know.fact(f).root && q.cause == SoulCause::Vigil) {
            members = (int)q.members.size(); from = q.from;
            int k = 0; for (int m : q.members) k += c.souls.at(m).place == place || c.souls.at(m).to == place; came = std::max(came, k);
            knew = 0; for (int m : q.members) knew += c.know.holds(m, f) != nullptr;
        }
        if (came > 5) break;
    }
    check(crowd.counts.called > calledWas && members >= 6 && came >= 3, "when somebody has died those who mind come of themselves", fmt("%d mean to come, day %d at %.1f h, %d of them were there or on the way", members, (int)(from / 24.0), std::fmod(from, 24.0), came));
    check(tEach < 0.05, "it costs next to nothing", fmt("%.4f ms a frame", tEach));
    r.minds.setLegs(nullptr);
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
