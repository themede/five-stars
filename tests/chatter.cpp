// chatter.cpp - the minds of the pavement without a pavement: a hundred and forty dots
// that walk, stand, talk and telephone round a player. Hours of quiet, then everything
// that can happen to them: who does what, what is said, how often, and what it costs.
//   bash build_ny/chatter/t.sh chatter src/game/Chatter{Mind,Talk,Way}.cpp src/game/CityMap.cpp <words> <the world>
#include "../src/game/Chatter.h"
#include "../src/game/ChatterWay.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <limits>
#include <map>
#include <set>
#include <string>
using namespace pm;

static int g_failed = 0, g_checks = 0;
static void check(bool ok, const char* what, const std::string& got) {
    ++g_checks;
    if (!ok) ++g_failed;
    std::printf("  %s  %-62s %s\n", ok ? "ok  " : "FAIL", what, got.c_str());
}
static std::string fmt(const char* f, double a, double b = 0, double c = 0) { char t[160]; std::snprintf(t, sizeof(t), f, a, b, c); return t; }
static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static const char* const kDo[] = { "none", "look", "stop", "aside", "hurry", "flee", "duck", "hands up", "call", "film", "gather", "help up",
    "listen" };

// Two pavements of a street, and people going up and down them.
struct Dots {
    std::vector<ChatPerson> p;
    ChatFeed f;
    uint32_t rng = 99;
    std::map<std::string, int> facts;
    float roll() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (float)(rng >> 8) / 16777216.0f; }
    Dots(int n = 140, const Vec3& at = Vec3(-60, 0, 100)) {
        f.player = at; f.look = Vec3(0, 0, 1); f.seconds = 1000.0; f.hour = 13.0f; f.degrees = 18.0f;
        for (int i = 0; i < n; ++i) {
            ChatPerson c;
            c.key = 0x10000000u + (uint32_t)i; c.life = 1;
            c.pos = at + Vec3((i & 1 ? 9.0f : -9.0f) + 3.0f * roll(), 0, 110.0f * (roll() - 0.5f));
            c.yaw = roll() < 0.5f ? 0.0f : PI; c.woman = i % 2 == 0; c.high = 1.6f + 0.2f * roll();
            c.walks = i % 7 != 0 && i % 7 != 3; c.speed = c.walks ? 1.0f + 0.5f * roll() : 0.0f;
            c.calls = i % 11 == 0; c.umbrella = false;
            if (i % 7 == 3 && i + 1 < n) { c.pair = (uint32_t)i + 1; c.role = 0; c.calls = false; }
            p.push_back(c);
        }
        for (size_t i = 0; i + 4 < p.size(); ++i) if (p[i].pair && !p[i].role) {      // the other one of the two stands before them
            ChatPerson& o = p[i + 4];                                                 // 7k + 3 + 4 = 7k + 7: a standing one
            o.pair = p[i].pair; o.role = 1; o.pos = p[i].pos + Vec3(0, 0, 0.8f); o.yaw = PI; p[i].yaw = 0; o.calls = false; o.walks = false;
        }
        f.people = &p; f.facts = &facts;
    }
    void step(Chatter& c, float dt) {
        std::map<uint32_t, const ChatOrder*> by;
        for (const ChatOrder& o : c.orders()) by[o.key] = &o;
        for (ChatPerson& q : p) {
            const auto o = by.find(q.key);
            const ChatDo what = o == by.end() ? ChatDo::None : o->second->what;
            float v = q.walks ? q.speed : 0.0f;
            if (what == ChatDo::Flee) { v = o->second->pace; q.yaw = q.pos.z > o->second->target.z ? 0.0f : PI; }
            else if (what == ChatDo::Gather || what == ChatDo::HelpUp) { v = lengthXZ(q.pos - o->second->target) > o->second->room ? 1.3f : 0.0f;
                q.yaw = q.pos.z < o->second->target.z ? 0.0f : PI; }
            else if (what != ChatDo::None && what != ChatDo::Look && what != ChatDo::Hurry) v = 0.0f;
            q.pos.z += (q.yaw == 0.0f ? v : -v) * dt;
            if (q.pos.z > f.player.z + 75.0f) { q.pos.z -= 150.0f; ++q.life; }         // somebody else comes round the corner
            if (q.pos.z < f.player.z - 75.0f) { q.pos.z += 150.0f; ++q.life; }
        }
        f.seconds += dt;
        f.hour = std::fmod(f.hour + dt / 120.0f, 24.0f);
        c.update(f, dt);
    }
    std::map<ChatDo, int> doing(const Chatter& c) const { std::map<ChatDo, int> n; for (const ChatOrder& o : c.orders()) ++n[o.what]; return n; }
};
static std::string tell(const std::map<ChatDo, int>& n) { std::string s;
    for (const auto& i : n) s += fmt("%.0f ", i.second) + kDo[(int)i.first] + "  "; return s; }

static const ChatterWords all_words;

int main() {
    // ---- hours of an ordinary day ----
    {
        Chatter c; c.init(5);
        Dots d;
        std::map<std::string, double> said;
        std::map<uint64_t, double> spoke;
        std::map<std::string, int> kinds, tones;
        std::set<uint64_t> now_;
        int lines = 0, again = 0, most = 0, chatty = 0, shorts = 0, printed = 0, singles = 0; double gone = 0, worstGap = 0, last = 1000.0;
        const float dt = 0.1f;
        const double t0 = now();
        for (int i = 0; i < 10 * 3 * 3600; ++i) {
            if (i % 9000 == 0) { d.f.rain = i / 9000 % 3 == 1 ? 0.6f : 0.0f; d.f.degrees = 30.0f - 3.0f * (float)(i / 9000); }
            // He walks about, looks round, stands a while.
            d.f.velocity = Vec3(0, 0, i / 300 % 2 ? 1.4f : 0.0f);
            d.f.look = Vec3(std::sin(i * 0.003f), 0, std::cos(i * 0.003f));
            d.step(c, dt);
            most = std::max(most, (int)c.speech().size());
            std::set<uint64_t> here;
            for (const ChatSpeech& s : c.speech()) {
                const uint64_t id = ((uint64_t)s.key << 32) ^ std::hash<std::string>()(s.text);
                here.insert(id);
                if (now_.count(id)) continue;
                ++lines; ++tones[std::to_string((int)s.tone)];
                worstGap = std::max(worstGap, d.f.seconds - last); last = d.f.seconds;
                const auto w = said.find(s.text);
                if (w != said.end() && s.text.size() > 26 && d.f.seconds - w->second < 2600.0) { ++again;
                    if (again < 5) std::printf("      again after %.0f s: %s\n", d.f.seconds - w->second, s.text.c_str()); }
                said[s.text] = d.f.seconds;
                if (s.line >= 0) {
                    ++singles;
                    const uint64_t who = ((uint64_t)s.key << 32) | s.life;
                    if (spoke.count(who) && d.f.seconds - spoke[who] < 5.0) ++chatty;
                    spoke[who] = d.f.seconds;
                }
                if (s.lasts < 1.2f + 0.050f * (float)s.text.size() && s.text.size() < 90) ++shorts;
                if (printed++ < 26) std::printf("    %5.0f s  %-13s %s\n", d.f.seconds - 1000.0, c.mind(s.key)
                    ? Chatter::typeName(c.mind(s.key)->type) : "?", s.text.c_str());
            }
            now_.swap(here);
            if (i % 600 == 0) for (const auto& m : c.minds()) ++kinds[Chatter::typeName(m.second.type)];
        }
        gone = now() - t0;
        const double minutes = 180.0;
        for (const auto& k : kinds) std::printf("    %-14s %d\n", k.first.c_str(), k.second);
        check(lines / minutes > 6 && lines / minutes < 26, "the street talks, and does not babble",
            fmt("%.1f lines a minute, %.0f remarks, %.0f talks", lines / minutes, singles, c.counts.talks));
        check(again == 0, "no line twice in three quarters of an hour", fmt("%.0f of %.0f", again, lines));
        check(most <= Chatter::kMostSpeech, "never more than three at once", fmt("%.0f", most));
        check(chatty == 0, "nobody makes a remark after a remark", fmt("%.0f", chatty));
        check(shorts == 0, "every line stays long enough to be read", fmt("%.0f too short", shorts));
        check(worstGap < 120.0, "the street never falls silent", fmt("longest pause %.0f s", worstGap));
        check((int)kinds.size() == kChatTypes, "all fourteen kinds of people come by", fmt("%.0f", (double)kinds.size()));
        check(gone / (10 * 3 * 3600) < 0.0002, "a frame of it is cheap", fmt("%.4f ms with 140 people", 1000.0 * gone / (10 * 3 * 3600)));
        std::printf("    said nothing for want of words: %d\n", c.counts.silent);
    }
    // ---- what follows from what ----
    struct Try { const char* name; ChatWhat what; float size; float off; bool player; };
    const Try tries[] = { { "crash", ChatWhat::Crash, 0.8f, 12, false }, { "small crash", ChatWhat::Crash, 0.2f, 12, true }, {
        "fist", ChatWhat::Fist, 0.7f, 5, true }, { "siren", ChatWhat::Siren, 1, 20, false },
        { "horn", ChatWhat::Horn, 0.5f, 6, false }, { "car on the pavement", ChatWhat::PavementCar, 1, 9, false }, {
            "somebody down", ChatWhat::Down, 1, 9, false }, { "music", ChatWhat::Music, 1, 6, false }, { "police", ChatWhat::Police, 1, 10, false } };
    std::map<std::string, std::map<ChatDo, int>> all;
    std::map<std::string, int> spokenAfter;
    int capCall = 0, capFilm = 0, capGather = 0, capHelp = 0, stay = 0, calls = 0;
    for (const Try& t : tries)
        for (int seed = 1; seed <= 12; ++seed) {
            Chatter c; c.init((uint32_t)seed * 77u);
            Dots d(140); d.rng = (uint32_t)seed;
            for (int i = 0; i < 20; ++i) d.step(c, 0.05f);
            std::set<uint64_t> did;
            const int before = c.counts.lines;
            c.happened(t.what, d.f.player + Vec3(t.off * 0.7f, 0, t.off * 0.7f), t.size, t.player);
            for (int i = 0; i < 20 * 75; ++i) {
                d.step(c, 0.05f);
                for (const ChatOrder& o : c.orders()) if (did.insert(((uint64_t)o.key << 8) | (uint64_t)o.what).second) ++all[t.name][o.what];
                const auto n = d.doing(c);
                auto has = [&](ChatDo w) { const auto x = n.find(w); return x == n.end() ? 0 : x->second; };
                capCall = std::max(capCall, has(ChatDo::Call)); capFilm = std::max(capFilm, has(ChatDo::Film));
                    capGather = std::max(capGather, has(ChatDo::Gather)); capHelp = std::max(capHelp, has(ChatDo::HelpUp));
                if (i == 20 * 12) spokenAfter[t.name] += c.counts.lines - before;
            }
            stay += (int)c.orders().size();
            ChatReport r; while (c.takeReport(r)) ++calls;
        }
    for (const Try& t : tries) std::printf("    %-20s %4.1f lines in 12 s, twelve times: %s\n", t.name, spokenAfter[t.name] / 12.0,
        tell(all[t.name]).c_str());
    auto got = [&](const char* n, ChatDo w) { return all[n].count(w) ? all[n][w] : 0; };
    check(got("crash", ChatDo::Gather) > 24 && got("crash", ChatDo::Film) > 4 && got("crash", ChatDo::Call) > 2,
        "a crash draws people, telephones and calls", tell(all["crash"]));
    check(got("small crash", ChatDo::Gather) == 0 && got("small crash", ChatDo::Look) > 12, "a scratched bumper only looks",
        tell(all["small crash"]));
    check(got("somebody down", ChatDo::HelpUp) >= 6, "somebody on the ground is helped up", fmt("%.0f times of 12", got("somebody down",
        ChatDo::HelpUp)));
    check(got("horn", ChatDo::Flee) + got("siren", ChatDo::Flee) + got("music", ChatDo::Flee) + got("police", ChatDo::Flee) == 0,
        "nobody runs from a horn or a song", "");
    check(got("music", ChatDo::Listen) >= 6, "music is listened to", fmt("%.0f", got("music", ChatDo::Listen)));
    check(got("car on the pavement", ChatDo::Flee) + got("car on the pavement", ChatDo::StepAside) > 6, "a car on the pavement is jumped from",
        tell(all["car on the pavement"]));
    check(capCall <= 2 && capFilm <= 3 && capGather <= 9 && capHelp <= 1, "not the whole street at once", fmt("calls %.0f, films %.0f, crowd %.0f",
        capCall, capFilm, capGather));
    check(stay <= 12, "and after 75 seconds the day goes on", fmt("%.0f orders left in 108 runs", stay));
    // ---- shots ----
    {
        int close = 0, closeSafe = 0, farRun = 0, farAll = 0, reports = 0, right = 0, late = 0, after = 0; double soon = 1e9;
        std::map<ChatDo, int> n;
        for (int seed = 1; seed <= 20; ++seed) {
            Chatter c; c.init((uint32_t)seed);
            Dots d(140); d.rng = (uint32_t)seed * 3u;
            d.f.armed = true;
            for (int i = 0; i < 40; ++i) d.step(c, 0.05f);
            const Vec3 at = d.f.player;
            c.happened(ChatWhat::Shot, at, 1.0f, true);
            std::set<uint32_t> near_, far_;
            for (const auto& m : c.minds()) if (m.second.there) (lengthXZ(m.second.pos - at) < 42.0f ? near_ : far_).insert(m.first);
            for (int i = 0; i < 25; ++i) d.step(c, 0.05f);
            std::map<uint32_t, ChatDo> what;
            for (const ChatOrder& o : c.orders()) { what[o.key] = o.what; ++n[o.what]; }
            for (uint32_t k : near_) { ++close; const ChatDo w = what.count(k) ? what[k] : ChatDo::None;
                closeSafe += w == ChatDo::Flee || w == ChatDo::Duck || w == ChatDo::HandsUp; }
            for (uint32_t k : far_) if (c.mind(k) && lengthXZ(c.mind(k)->pos - at) > 50.0f) { ++farAll;
                farRun += what.count(k) && what[k] == ChatDo::Flee; }
            const double t0 = d.f.seconds;
            d.f.armed = false;
            for (int i = 0; i < 20 * 100; ++i) {
                d.step(c, 0.05f);
                ChatReport r;
                while (c.takeReport(r)) { ++reports; soon = std::min(soon, d.f.seconds - t0); right += r.what == ChatWhat::Shot && r.player &&
                    lengthXZ(r.where - at) < 1.0f; }
            }
            late += (int)c.orders().size();
            for (const auto& m : c.minds()) after += m.second.there && m.second.fear > 0.05f;
        }
        std::printf("    a second after a shot: %s\n", tell(n).c_str());
        check(closeSafe > 0.93f * close, "whoever is near a shot runs or gets down", fmt("%.0f of %.0f", closeSafe, close));
        check(farRun == 0 && farAll > 50, "those far off do not", fmt("%.0f of %.0f", farRun, farAll));
        check(reports >= 12 && reports <= 80 && right == reports, "the police are rung, with what and where",
            fmt("%.0f calls in 20 runs, %.0f right", reports, right));
        check(soon > 12.0, "not before they are safe and have told it", fmt("soonest %.0f s", soon));
        check(late < 20 && after == 0, "a hundred seconds later all is quiet", fmt("%.0f orders, %.0f afraid", late, after));
    }
    // ---- a minute of firing: screams, but not a wall of text ----
    {
        Chatter c; c.init(3); Dots d; int most = 0; const int l0 = c.counts.lines;
        for (int i = 0; i < 1200; ++i) { if (i % 3 == 0) c.happened(ChatWhat::Shot, d.f.player, 1, true); d.step(c, 0.05f);
            most = std::max(most, (int)c.speech().size()); }
        check(c.counts.lines - l0 < 40 && c.counts.lines - l0 > 5 && most <= 3, "a minute of firing is not a minute of shouting",
            fmt("%.0f lines, %.0f at once", c.counts.lines - l0, most));
    }
    // ---- between the player and one of them ----
    auto lone = [](Chatter& c, Dots& d, uint32_t seed, float off) {
        c.init(seed); d = Dots(3, Vec3(-60, 0, 100));
        for (size_t i = 0; i < d.p.size(); ++i) { d.p[i].walks = false; d.p[i].pair = 0; d.p[i].calls = false;
            d.p[i].key = 100 + (uint32_t)i + seed * 10; d.p[i].pos = d.f.player + Vec3(i ? 4.0f + (float)i : 0.0f, 0, i ? -3.0f : off);
            d.p[i].yaw = PI; }
        d.f.people = &d.p; d.f.facts = &d.facts;
        for (int i = 0; i < 30; ++i) d.step(c, 0.05f);
    };
    int hands = 0, wrongHands = 0, bumped = 0, asides = 0, angry = 0, stared = 0, politeStare = 0, famous = 0, famousFar = 0;
    for (uint32_t s = 1; s <= 40; ++s) {
        Chatter c; Dots d(3);
        lone(c, d, s, 4.0f);
        d.f.armed = d.f.aiming = true; d.f.look = normalize(Vec3(0, -0.1f, 4.0f));
        for (int i = 0; i < 24; ++i) d.step(c, 0.05f);
        for (const ChatOrder& o : c.orders()) (o.key == d.p[0].key ? hands : wrongHands) += o.what == ChatDo::HandsUp;
        lone(c, d, s, 0.5f);
        d.f.velocity = Vec3(0, 0, 1.5f);
        for (int k = 0; k < 3; ++k) {
            for (int i = 0; i < 10; ++i) { d.step(c, 0.05f); for (const ChatOrder& o : c.orders()) if (o.key == d.p[0].key &&
                o.what == ChatDo::StepAside && k == 0) { ++asides; i = 10; } }
            if (k == 0) for (const ChatSpeech& q : c.speech()) bumped += q.key == d.p[0].key && q.line >= 0 &&
                all_words.lines()[(size_t)q.line].on == ChatOn::Bump;
            d.f.player.z -= 3.0f; for (int i = 0; i < 90; ++i) d.step(c, 0.05f);
            d.f.player.z += 3.0f;
        }
        angry += c.mind(d.p[0].key)->bumps >= 2;
        lone(c, d, s, 2.2f);
        const int l0 = c.counts.lines; c.bustle = 0.1f;
        for (int i = 0; i < 40; ++i) d.step(c, 0.05f);
        politeStare += c.mind(d.p[0].key)->noticed >> (int)ChatWhat::Stare & 1;
        for (int i = 0; i < 160; ++i) d.step(c, 0.05f);
        stared += c.mind(d.p[0].key)->noticed >> (int)ChatWhat::Stare & 1; (void)l0;
        lone(c, d, s, 3.0f);
        d.f.known = 1.0f; for (int i = 0; i < 40; ++i) d.step(c, 0.05f);
        famous += c.mind(d.p[0].key)->noticed >> (int)ChatWhat::Famous & 1;
        lone(c, d, s, 3.0f); d.f.known = 0.05f; for (int i = 0; i < 40; ++i) d.step(c, 0.05f);
        famousFar += c.mind(d.p[0].key)->noticed >> (int)ChatWhat::Famous & 1;
    }
    check(hands >= 36 && wrongHands == 0, "hands go up where the gun points, and only there", fmt("%.0f of 40, others %.0f", hands, wrongHands));
    check(asides == 40 && bumped > 18 && bumped < 40, "pushed: all step aside, most say something", fmt("%.0f, %.0f of 40", asides, bumped));
    check(angry == 40, "they remember being pushed before", fmt("%.0f", angry));
    check(politeStare == 0 && stared > 25, "a glance is nothing, a stare is noticed", fmt("%.0f, %.0f", politeStare, stared));
    check(famous > 8 && famous < 30 && famousFar == 0, "a known face is known to some", fmt("%.0f of 40", famous));
    // ---- greetings and insults ----
    {
        int answered = 0, left = 0, sameAnswer = 0, stays = 0, asked = 0, quits = 0, both = 0; std::string last;
        for (uint32_t s = 1; s <= 60; ++s) {
            Chatter c; Dots d(3); lone(c, d, s, 1.6f);
            if (!c.offered()) continue;
            c.speakTo(c.offered()); ++asked;
            for (int k = 0; k < 2; ++k) {
                c.ask(k ? ChatAsk::Compliment : ChatAsk::Greet);
                std::string t;
                for (int i = 0; i < 70; ++i) { d.step(c, 0.05f); int n = 0; for (const ChatSpeech& q : c.speech()) { n += q.key == d.p[0].key;
                    if (q.tone == ChatTone::Answer) t = q.text; } both += n > 1; }
                answered += !t.empty(); sameAnswer += t == last; last = t;
                if (s <= 5) std::printf("    %-13s %-11s %s\n", Chatter::typeName(c.mind(d.p[0].key)->type), k ? "compliment" : "greeting",
                    t.c_str());
            }
            for (const ChatOrder& o : c.orders()) stays += o.key == d.p[0].key && o.what == ChatDo::Stop;
            c.ask(ChatAsk::Insult); for (int i = 0; i < 60; ++i) d.step(c, 0.05f);
            if (s <= 5 && !c.speech().empty()) std::printf("    %-13s insult      %s\n", "", c.speech().front().text.c_str());
            c.ask(ChatAsk::Insult); left += !c.speaking();
            quits += c.offered() == 0;
        }
        check(asked >= 55 && answered >= 2 * asked - 4, "whoever is spoken to answers", fmt("%.0f of %.0f", answered, 2 * asked));
        check(sameAnswer <= 2 && both == 0, "each in their own words, one line at a time", fmt("%.0f alike", sameAnswer));
        check(stays >= asked - 8, "and stays while it lasts", fmt("%.0f of %.0f", stays, asked));
        check(left == asked, "two insults, and they go", fmt("%.0f of %.0f", left, asked));
    }
    // ---- what happened in the world comes up ----
    {
        int before = 0, after = 0;
        for (int run = 0; run < 2; ++run) {
            Chatter c; c.init(8); Dots d;
            d.facts["cab.done"] = 0;
            for (int i = 0; i < 100; ++i) d.step(c, 0.1f);
            if (run) { d.facts["cab.done"] = 3; d.facts["fish"] = 1; d.facts["busted"] = 1; }
            std::set<std::string> newsLines;
            ChatterWords w;
            std::set<std::string> about;
            for (const auto& l : w.lines()) if (l.when->news) about.insert(l.text);
            for (const auto& s : w.scripts()) if (s.s->when.news) for (const char* t : s.s->lines) about.insert(t);
            // "All of it?" is said of many things
            for (const auto& s : w.scripts()) if (!s.s->when.news) for (const char* t : s.s->lines) about.erase(t);
            for (int i = 0; i < 12000; ++i) { d.step(c, 0.1f); for (const ChatSpeech& s
                : c.speech()) if (about.count(s.text)) newsLines.insert(s.text); }
            (run ? after : before) = (int)newsLines.size();
            if (run) { int k = 0; for (const auto& s : newsLines) if (k++ < 6) std::printf("    news: %s\n", s.c_str()); }
        }
        check(before == 0 && after >= 5, "what the player did comes up in talk, and only then",
            fmt("%.0f lines before, %.0f in the 20 minutes after", before, after));
    }
    // ---- told to be quiet; and with the option off ----
    {
        Chatter c; c.init(9); Dots d; d.f.quiet = true;
        for (int i = 0; i < 6000; ++i) d.step(c, 0.1f);
        const int q = c.counts.lines;
        d.f.quiet = false; c.talkative = false;
        for (int i = 0; i < 3000; ++i) { if (i == 1500) c.happened(ChatWhat::Shot, d.f.player, 1, true); d.step(c, 0.1f);
            if (i == 1510) check(d.doing(c)[ChatDo::Flee] > 20, "silent people still run", fmt("%.0f", d.doing(c)[ChatDo::Flee])); }
        check(q == 0 && c.counts.lines == 0, "quiet is quiet", fmt("%.0f, %.0f lines", q, c.counts.lines));
    }
    // ---- rubbish in ----
    {
        Chatter c; c.init(11); Dots d;
        const float bad[] = { std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(), -1e30f, 1e30f, 0.0f, -5.0f };
        int wrong = 0;
        for (int i = 0; i < 20000; ++i) {
            ChatFeed f = d.f; std::vector<ChatPerson> p = d.p;
            auto b = [&] { return bad[(int)(d.roll() * 6)]; };
            for (int k = 0; k < 4; ++k) switch ((int)(d.roll() * 12)) {
                case 0: f.player.x = b(); break; case 1: f.look = Vec3(b(), b(), b()); break; case 2: f.hour = b(); break; case 3: f.rain = b();
                    break;
                case 4: f.velocity.z = b(); break; case 5: f.people = nullptr; break; case 6: f.facts = nullptr; break; case 7: f.seconds = b();
                    if (f.seconds > 1e9) f.seconds = 0; break;
                case 8: p[(size_t)(d.roll() * 139)].pos.x = b(); break; case 9: p[(size_t)(d.roll() * 139)].yaw = b(); break;
                    case 10: p.resize((size_t)(d.roll() * 139)); break; default: p[0].key = p.back().key; break; }
            if (f.people) f.people = &p;
            c.happened((ChatWhat)(int)(d.roll() * 40 - 10), Vec3(b(), 0, b()), b(), true, (uint32_t)(d.roll() * 1e9f));
            c.ask((ChatAsk)(int)(d.roll() * 9 - 2), (int)(d.roll() * 1000 - 500)); c.speakTo(d.p[(size_t)(d.roll() * 139)].key);
            c.update(f, i % 50 == 0 ? b() : 0.05f);
            d.f.seconds += 0.05;
            for (const ChatOrder& o : c.orders()) wrong += !std::isfinite(o.target.x + o.target.z + o.seconds + o.pace);
            for (const ChatSpeech& s : c.speech()) wrong += !std::isfinite(s.head.x + s.head.y + s.lasts) || s.text.empty();
        }
        check(wrong == 0, "rubbish in, nothing broken out", fmt("%.0f", wrong));
        d.f.seconds += 100; for (int i = 0; i < 1500; ++i) d.step(c, 0.1f);
        check(c.counts.lines > 0 && (int)c.minds().size() > 40, "and it recovers", fmt("%.0f minds", (double)c.minds().size()));
    }
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
