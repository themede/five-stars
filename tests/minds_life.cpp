// minds_life.cpp - what the people of the pavements are like to live among: do they keep
// their hours and each other's company, do they do as they are bidden, make way, watch the
// musician, and is any of it a matter of how fast the computer is?
//   bash build_ny/minds/b.sh minds_life [part]
#include "minds_run.h"
#include "../src/game/Chatter.h"
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <string>
using namespace pm;

// mindBids takes one for the other by number.
#define SAME(x) static_assert((int)ChatDo::x == (int)MindBidding::x, "ChatDo and MindBidding are in one order")
SAME(None); SAME(Look); SAME(Stop); SAME(StepAside); SAME(Hurry); SAME(Flee); SAME(Duck); SAME(HandsUp); SAME(Call); SAME(Film); SAME(Gather); SAME(HelpUp); SAME(Listen);
static_assert((int)ChatDo::Count == (int)MindBidding::Listen + 1, "a new order in Chatter: Minds has to learn it");

static int g_failed = 0, g_checks = 0;
static void check(bool ok, const char* what, const std::string& got) {
    ++g_checks;
    if (!ok) ++g_failed;
    std::printf("  %s  %-58s %s\n", ok ? "ok  " : "FAIL", what, got.c_str());
}
template <class... A> static std::string fmt(const char* f, A... a) { char t[240]; std::snprintf(t, sizeof(t), f, a...); return t; }
static void run(MindsRun& r, float secs, float fps = 60.0f) { for (int k = 0; k < (int)(secs * fps); ++k) r.step(1.0f / fps); }
static const MindBody* body(const MindsRun& r, uint32_t key) { for (const MindBody& b : r.minds.bodies()) if (b.key == key) return &b; return nullptr; }

static const Vec3 kFifth(-60, 1.7f, -247), kRow(430, 1.7f, -330), kStoops(2540, 1.7f, 200);

// Who is about, by the hour.
static void hours(MindsRun& r) {
    std::map<int, std::map<int, int>> n;
    const float list[] = { 3.5f, 7.0f, 8.4f, 12.8f, 15.2f, 18.0f, 21.5f };
    for (float h : list) for (const Vec3& e : { kFifth, kRow, kStoops }) {
        r.withCars = false;
        r.go(e, h);
        run(r, 0.2f);
        for (const auto& p : r.minds.people()) ++n[(int)(h * 10)][(int)p->role];
    }
    std::printf("    %-10s", "");
    for (float h : list) std::printf("%6.1f", h);
    std::printf("\n");
    for (int k = 0; k < (int)MindRole::Count; ++k) { std::printf("    %-10s", mindRoleName((MindRole)k)); for (float h : list) std::printf("%6d", n[(int)(h * 10)][k]); std::printf("\n"); }
    auto at = [&](float h, MindRole k) { return n[(int)(h * 10)][(int)k]; };
    auto all = [&](float h) { int s = 0; for (auto& q : n[(int)(h * 10)]) s += q.second; return s; };
    check(at(8.4f, MindRole::Office) > 3 * at(12.8f, MindRole::Jogger) && at(8.4f, MindRole::Office) > at(21.5f, MindRole::Office) * 3, "offices fill in the morning", fmt("%d at half past eight, %d at half past nine at night", at(8.4f, MindRole::Office), at(21.5f, MindRole::Office)));
    check(at(8.4f, MindRole::Pupil) + at(8.4f, MindRole::Parent) > 5 && at(3.5f, MindRole::Pupil) + at(3.5f, MindRole::Parent) + at(3.5f, MindRole::Nanny) == 0, "children go to school and sleep at night", fmt("%d with their parents in the morning", at(8.4f, MindRole::Pupil) + at(8.4f, MindRole::Parent)));
    check(at(3.5f, MindRole::Owl) > 0 && at(12.8f, MindRole::Owl) == 0, "night owls are out at night", fmt("%d at half past three, %d at noon", at(3.5f, MindRole::Owl), at(12.8f, MindRole::Owl)));
    check(all(3.5f) * 3 < all(12.8f) && all(3.5f) > 40, "the night is quiet, not empty", fmt("%d and %d in three places", all(3.5f), all(12.8f)));
    r.withCars = true;
}

// The same street at any speed of the computer.
static void speeds(MindsRun& r) {
    struct One { double people = 0, pace = 0, crossed = 0, stuck = 0, moved = 0; } one[4];
    const float fps[4] = { 15.0f, 30.0f, 60.0f, 144.0f };
    for (int i = 0; i < 4; ++i) {
        r.go(kFifth, 9.5f);
        const long long c0 = r.minds.counts.crossings;
        long long n = 0, frames = 0;
        for (int k = 0; k < (int)(40.0f * fps[i]); ++k) {
            r.step(1.0f / fps[i]);
            if (k < (int)(5.0f * fps[i])) continue;
            ++frames;
            one[i].people += (double)r.minds.bodies().size();
            for (const auto& p : r.minds.people()) if (!p->hidden) { if (p->stuck > 5.0f) one[i].stuck += 1.0 / fps[i]; if (p->speed > 0.8f && p->role != MindRole::Jogger) { one[i].pace += lengthXZ(p->vel); ++n; } }
        }
        one[i].people /= (double)frames; one[i].pace /= (double)std::max(n, 1LL); one[i].crossed = (double)(r.minds.counts.crossings - c0);
        std::printf("    at %3.0f pictures a second: %.0f people, %.2f m/s, %.0f crossings, stuck %.1f s\n", fps[i], one[i].people, one[i].pace, one[i].crossed, one[i].stuck);
    }
    double lo = 9, hi = 0, plo = 1e9, phi = 0;
    for (const One& o : one) { lo = std::min(lo, o.pace); hi = std::max(hi, o.pace); plo = std::min(plo, o.people); phi = std::max(phi, o.people); }
    check(hi < lo * 1.10, "they walk as fast at any frame rate", fmt("%.2f to %.2f m/s", lo, hi));
    check(phi < plo * 1.15, "there are as many of them", fmt("%.0f to %.0f", plo, phi));
}

// The two hundred, at their places, on other days.
static void regulars(MindsRun& r) {
    const MindsRegulars& g = r.minds.regulars();
    int asked = 0, met = 0, same = 0, days = 0;
    double off = 0;
    std::set<int> names;
    r.withCars = false;
    for (int who = 0; who < 200 && asked < 60; who += 3) for (int day : { 1, 2, 5 }) {
        // The middle of a stay in the open: a bench, a corner, their stall.
        std::vector<MindStint> st;
        g.day(who, day, st);
        for (const MindStint& s : st) {
            if (s.place < 0 || s.metres > 0 || s.to - s.from < 0.4f) continue;
            const MindSpot& at = r.minds.places().at(s.place);
            if (mindDoor(at.kind) || at.kind == MindPlace::Stairs || at.kind == MindPlace::Stop) continue;
            const float h = 0.5f * (s.from + s.to);
            if (h > 24.0f) continue;
            r.f.day = day;
            r.go(at.at + Vec3(6, 1.7f, 9), h);
            run(r, 0.5f, 30.0f);
            ++asked;
            const MindBody* b = body(r, MindsRegulars::keyOf(who));
            if (b && lengthXZ(b->pos - at.at) < 4.0f) { ++met; off += lengthXZ(b->pos - at.at); names.insert(who); if (b->number == who && r.minds.nameOf(b->key)) ++same; }
            break;
        }
    }
    check(asked >= 30 && met >= asked * 9 / 10, "regulars are where their day has them", fmt("%d of %d looked for, %zu different ones, %.1f m from the spot", met, asked, names.size(), met ? off / met : 0.0));
    check(same == met, "and are known by name", fmt("%d", same));
    // The same hour on two weekdays is the same place.
    for (int who = 0; who < 200; ++who) { const MindWhere a = g.where(who, 1, 10.5f), b = g.where(who, 2, 10.5f); days += a.to == b.to; }
    check(days > 120, "most keep their hours", fmt("%d of 200 are at the same place at half past ten on Tuesday and Wednesday", days));
    // They get up and go: a stay ends, legs take them to the next one.
    int went = 0, walked = 0;
    r.withCars = true;
    for (int who = 1; who < 200 && went < 8; who += 5) {
        std::vector<MindStint> st;
        g.day(who, 1, st);
        for (size_t i = 0; i + 1 < st.size(); ++i) {
            if (st[i].place < 0 || st[i + 1].place < 0 || st[i].place == st[i + 1].place || st[i].to > 21.0f || st[i].to < 7.0f) continue;
            const Vec3 a = r.minds.places().at(st[i].place).at, b = r.minds.places().at(st[i + 1].place).at;
            if (lengthXZ(a - b) > 90.0f || lengthXZ(a - b) < 15.0f) continue;
            r.f.day = 1;
            r.go(lerp(a, b, 0.5f) + Vec3(0, 1.7f, 0), st[i].to - 0.01f);
            r.clockSpeed = 1.0f / 600.0f;
            ++went;
            bool there = false;
            for (int k = 0; k < 30 * 200 && !there; ++k) {
                r.step(1.0f / 30.0f);
                for (const auto& p : r.minds.people()) if (p->number == who && lengthXZ(p->pos - b) < 6.0f) there = true;
            }
            walked += there;
            if (!there) std::printf("    %s did not get from %s to %s, %.0f m\n", g.at(who).name, mindPlaceName(r.minds.places().at(st[i].place).kind), mindPlaceName(r.minds.places().at(st[i + 1].place).kind), lengthXZ(a - b));
            break;
        }
    }
    r.clockSpeed = 0.0f;
    check(went == 0 || walked * 4 >= went * 3, "they walk from one thing to the next", fmt("%d of %d", walked, went));
}

// Two and more.
static void company(MindsRun& r) {
    double beside = 0, all = 0, lone = 0, far_ = 0;
    std::map<std::string, int> did;
    const Minds::Counts c0 = r.minds.counts;
    int hands = 0, frames = 0;
    for (int k = 0; k < 3; ++k) {
        r.go(k == 0 ? kFifth : k == 1 ? kRow : kStoops, k == 0 ? 12.5f : k == 1 ? 19.5f : 8.2f);
        // A musician at the corner, a few metres from where people pass.
        const MindSpotOn on = r.minds.net().locate(Vec3(r.f.eye.x + 14, 0, r.f.eye.z + 4), 40.0f);
        if (on.good()) { MindSight s; s.pos = r.minds.net().strip(on.strip).at(on.s); s.kind = MindLure::Music; s.id = 77u + (uint32_t)k; r.sights.push_back(s); }
        for (int q = 0; q < 60 * 90; ++q) {
            r.step(1.0f / 60.0f);
            if (q % 30) continue;
            ++frames;
            std::set<std::string> now;
            for (const auto& p : r.minds.people()) {
                if (p->hidden || !p->seen) continue;
                now.insert(p->doing);
                hands += p->hand != 0;
                if (!p->boss) continue;
                const MindPerson* b = nullptr;
                for (const auto& o : r.minds.people()) if (o->key == p->boss) b = o.get();
                if (!b || b->hidden) { lone += 1; continue; }
                const float d = lengthXZ(b->pos - p->pos);
                all += 1; beside += d < 2.2f; far_ += d > 7.0f;
            }
            for (const std::string& s : now) ++did[s];
        }
    }
    const Minds::Counts& c = r.minds.counts;
    std::printf("    greetings %lld, asked the way %lld, doors held %lld, prams helped %lld, cabs quarrelled over %lld, coins %lld, bought %lld, meetings %lld, photographs %lld\n    seen:", c.greets - c0.greets, c.asks - c0.asks, c.holds - c0.holds, c.helps - c0.helps, c.quarrels - c0.quarrels, c.tips - c0.tips, c.bought - c0.bought, c.meets - c0.meets, c.photos - c0.photos);
    for (auto& d : did) std::printf(" %s,", d.first.c_str());
    std::printf("\n");
    check(beside > 0.85 * all && all > 500, "who belong together keep together", fmt("%.0f of a hundred within an arm or two, %.1f lost sight of", 100 * beside / all, 100 * far_ / all));
    check(hands > frames, "hands are held", fmt("%.1f at a time", (double)hands / frames));
    check(c.tips > c0.tips, "a musician gets something", fmt("%lld coins", c.tips - c0.tips));
    check(c.greets > c0.greets && c.asks > c0.asks && c.bought > c0.bought, "they meet, ask and buy", "");
    check(did.size() >= 14, "there is much to be seen", fmt("%zu different things in four and a half minutes", did.size()));
}

// A pram and a stoop.
static void prams(MindsRun& r) {
    const long long h0 = r.minds.counts.helps;
    int up = 0;
    float gap = 0.0f;
    std::set<uint32_t> seen;
    for (const Vec3& e : { Vec3(2280, 1.7f, 445), Vec3(2445, 1.7f, 325), Vec3(2445, 1.7f, 125) }) {
        r.go(e, 15.6f);
        for (int k = 0; k < 60 * 80; ++k) {
            r.step(1.0f / 60.0f);
            for (const auto& p : r.minds.people()) {
                if (p->pram && !p->hidden && p->pos.y > 0.3f && seen.insert(p->key).second) ++up;
                if (p->gesture == MindGesture::Lift) for (const auto& o : r.minds.people()) if (o->key == p->other) gap = std::max(gap, lengthXZ(o->pos - p->pos));
            }
        }
    }
    check(up >= 2 && r.minds.counts.helps > h0, "a pram is helped up a stoop", fmt("%d prams up, %lld times by a stranger, never more than %.1f m between them", up, r.minds.counts.helps - h0, gap));
}

// Chatter says so.
static void bidden(MindsRun& r) {
    const char* names[] = { "none", "look", "stop", "step aside", "hurry", "flee", "duck", "hands up", "call", "film", "gather", "help up", "listen" };
    for (int w = 2; w <= (int)MindBidding::Listen; ++w) {
        r.go(kFifth, 12.0f);
        r.turn = 0.0f;
        run(r, 3.0f);
        // Ten who walk on the pavement near the eye.
        std::vector<uint32_t> who;
        for (const auto& p : r.minds.people()) if (who.size() < 10 && !p->hidden && !p->loose && p->cross < 0 && !p->kerb && p->away < 45.0f && p->speed > 1.0f && !p->boss && p->crew.empty() && p->aside == MindAside::None && !p->pram && !p->dog && p->number < 0 && p->role != MindRole::Jogger) who.push_back(p->key);
        std::map<uint32_t, Vec3> from, target;
        for (uint32_t k : who) {
            const MindBody* b = body(r, k);
            if (!b) continue;
            MindBid o; o.key = k; o.life = b->life; o.what = (MindBidding)w; o.seconds = 6.0f; o.since = r.f.seconds; o.number = 900u + (uint32_t)w;
            o.pace = w == (int)MindBidding::Hurry ? 2.2f : w == (int)MindBidding::Flee ? 3.2f : 1.4f; o.room = 1.5f;
            o.target = b->pos + Vec3(std::sin(b->yaw), 0, std::cos(b->yaw)) * (w == (int)MindBidding::Gather || w == (int)MindBidding::HelpUp ? 4.0f : 3.0f);
            from[k] = b->pos; target[k] = o.target;
            r.bids.push_back(o);
        }
        run(r, 3.2f);
        int did = 0, n = 0;
        for (auto& q : from) {
            const MindBody* b = body(r, q.first);
            ++n;
            if (!b) { did += w == (int)MindBidding::Flee; continue; }
            const float moved = lengthXZ(b->pos - q.second), to = lengthXZ(b->pos - target[q.first]), had = lengthXZ(q.second - target[q.first]);
            switch ((MindBidding)w) {
            case MindBidding::Stop: case MindBidding::Listen: did += moved < 1.2f && b->speed < 0.1f; break;
            case MindBidding::StepAside: did += to > had + 0.2f && b->speed < 0.3f; break;
            case MindBidding::Hurry: {
                // Whoever stands at a red light may be in as great a hurry as he likes.
                bool light = false;
                for (const auto& p : r.minds.people()) light |= p->key == q.first && p->kerb;
                if (light && moved < 4.5f) --n; else did += moved > 4.5f;
                break;
            }
            case MindBidding::Flee: did += to > had + 3.0f; break;
            case MindBidding::Duck: did += b->gesture == MindGesture::Duck; break;
            case MindBidding::HandsUp: did += b->gesture == MindGesture::HandsUp; break;
            case MindBidding::Call: did += b->act == FolkAct::Call; break;
            case MindBidding::Film: did += b->act == FolkAct::Photo; break;
            case MindBidding::Gather: did += to < 2.6f; break;
            case MindBidding::HelpUp: did += b->gesture == MindGesture::Bend; break;
            default: break;
            }
        }
        // And back to what they were at.
        r.bids.clear();
        run(r, 8.0f);
        int on = 0, left = 0;
        for (auto& q : from) for (const auto& p : r.minds.people()) if (p->key == q.first) { ++left; on += std::strcmp(p->doing, "bidden") != 0; }
        check(n >= 4 && did * 10 >= n * 7 && on == left, fmt("told to %s", names[w]).c_str(), fmt("%d of %d do; after it %d of %d go on", did, n, on, left));
    }
    r.turn = 0.05f;
}

// The player pushes through, and stands in the way.
static void way(MindsRun& r) {
    r.go(kFifth, 12.5f);
    r.f.afoot = true;
    const MindSpotOn on = r.minds.net().locate(Vec3(-60 - 12, 0, -290), 60.0f);
    const MindStrip& w = r.minds.net().strip(on.strip);
    double man = 0, touch = 0, deep = 0;
    float s = on.s, go = 1.0f;
    const MindRoom m = w.roomAt(on.s);
    const float side = 0.5f * (m.right - m.left);
    for (int k = 0; k < 60 * 60; ++k) {
        const bool stands = (k / 60) % 20 > 12;
        s += go * (stands ? 0.0f : 1.9f) / 60.0f;
        if (s > w.long_ - 3.0f) go = -1.0f;
        if (s < 3.0f) go = 1.0f;
        r.f.player = w.at(s, side); r.f.playerVel = stands ? Vec3() : w.dir * (go * 1.9f);
        r.f.eye = r.f.player + Vec3(0, 1.7f, 0) - w.dir * 3.0f;
        r.step(1.0f / 60.0f);
        for (const MindBody& b : r.minds.bodies()) {
            const float d = lengthXZ(b.pos - r.f.player);
            man += d < 3.0f; touch += d < 0.42f; deep += d < 0.25f;
        }
    }
    r.f.afoot = false; r.f.playerVel = Vec3();
    check(man > 600 && touch < 0.03 * man, "they make way for the player", fmt("%.0f seconds within three metres, %.2f touching, %.2f in him", man / 60, touch / 60, deep / 60));
}

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    static MindsRun r;
    r.build();
    const char* part = argc > 1 ? argv[1] : "";
    struct { const char* name; void (*fn)(MindsRun&); } all[] = { { "hours", hours }, { "speeds", speeds }, { "regulars", regulars }, { "company", company }, { "prams", prams }, { "bidden", bidden }, { "way", way } };
    for (auto& a : all) if (!*part || !std::strcmp(part, a.name)) { std::printf("%s\n", a.name); a.fn(r); }
    std::printf("minds_life: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
