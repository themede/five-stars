// chatter_words.cpp - the words themselves: enough of them, none like another, none too
// long, nothing the font lacks, every sheet reachable at some hour of some day.
//   bash build_ny/part.sh chatter_words src/game/ChatterWords.cpp $(ls src/game/ChatterSheets*.cpp src/game/ChatterPairs*.cpp
// src/game/ChatterCalls.cpp)
#include "../src/game/ChatterWords.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <map>
#include <set>
#include <string>
using namespace pm;

static int g_failed = 0, g_checks = 0;
static void check(bool ok, const char* what, const std::string& got) {
    ++g_checks;
    if (!ok) ++g_failed;
    std::printf("  %s  %-60s %s\n", ok ? "ok  " : "FAIL", what, got.c_str());
}
static std::vector<std::string> wordsOf(const std::string& t) {
    std::vector<std::string> v; std::string w;
    for (char c : t + " ") if (std::isalnum((unsigned char)c) || c == '\'') w += (char)std::tolower((unsigned char)c); else if (!w.empty()) {
        v.push_back(w); w.clear(); }
    return v;
}

int main() {
    ChatterWords words;
    const auto& lines = words.lines();
    int pairs = 0, calls = 0, spoken = 0, shortTalk = 0, longTalk = 0;
    std::vector<std::string> all;
    for (const auto& l : lines) all.push_back(l.text);
    for (const auto& s : words.scripts()) {
        (s.phone ? calls : pairs)++;
        spoken += (int)s.s->lines.size();
        if (!s.phone && s.s->lines.size() < 3) { ++shortTalk; std::printf("      short: %s\n", s.s->lines[0]); }
        if (s.s->lines.size() > 8) ++longTalk;
        for (const char* t : s.s->lines) all.push_back(t);
    }
    std::printf("%d single lines, %d talks of two, %d calls, %d lines in those\n", (int)lines.size(), pairs, calls, spoken);
    check(lines.size() >= 900, "single remarks", std::to_string(lines.size()));
    check(pairs >= 150, "talks of two", std::to_string(pairs));
    check(calls >= 80, "telephone calls", std::to_string(calls));
    check(!shortTalk && !longTalk, "a talk has 3 to 8 lines", std::to_string(shortTalk + longTalk));

    int odd = 0, tooLong = 0, unfinished = 0; size_t longest = 0;
    for (const std::string& t : all) {
        longest = std::max(longest, t.size());
        if (t.size() > 100) { ++tooLong; std::printf("      long: %s\n", t.c_str()); }
        for (char c : t) if ((unsigned char)c < 32 || (unsigned char)c > 126) { ++odd; break; }
        std::string rest = t;
        for (const char* k : { "{here}", "{time}" }) for (size_t at; (at = rest.find(k)) != std::string::npos;) rest.erase(at, 6);
        if (rest.find_first_of("{}%") != std::string::npos || t.empty() || t.find("  ") != std::string::npos) { ++odd;
            std::printf("      odd: %s\n", t.c_str()); }
        if (!t.empty() && !std::strchr(".!?", t.back())) { ++unfinished; std::printf("      no end: %s\n", t.c_str()); }
    }
    check(odd == 0, "nothing the font does not have, no unknown {word}", std::to_string(odd));
    check(tooLong == 0, "no line over 100 letters", "longest " + std::to_string(longest));
    check(unfinished == 0, "every line ends like a sentence", std::to_string(unfinished));

    // Single remarks: no two the same, none beginning like another, none made of another's words.
    int same = 0, alike = 0, begin = 0;
    std::set<std::string> seen;
    std::map<std::string, int> heads;
    std::vector<std::set<std::string>> bags;
    for (const auto& l : lines) {
        const auto w = wordsOf(l.text);
        std::string flat; for (const auto& x : w) flat += x + " ";
        if (!seen.insert(flat).second) { ++same; std::printf("      twice: %s\n", l.text); }
        if (w.size() >= 6) { const std::string h = w[0] + " " + w[1] + " " + w[2] + " " + w[3] + " " + w[4]; if (heads[h]++) { ++begin;
            std::printf("      begins alike: %s\n", l.text); } }
        bags.push_back(std::set<std::string>(w.begin(), w.end()));
    }
    for (size_t i = 0; i < bags.size(); ++i) for (size_t k = 0; k < i; ++k) {
        if (bags[i].size() < 5 || bags[k].size() < 5) continue;
        size_t both = 0;
        for (const auto& w : bags[i]) both += bags[k].count(w);
        if ((float)both > 0.62f * (float)(bags[i].size() + bags[k].size() - both)) { ++alike; std::printf("      alike: %s | %s\n", lines[i].text,
            lines[k].text); }
    }
    check(same == 0, "no remark twice", std::to_string(same));
    check(begin <= 4, "hardly any two begin with the same five words", std::to_string(begin));
    check(alike == 0, "no two of nearly the same words", std::to_string(alike));

    // Nothing off colour, nobody real: a short list of what must not slip in.
    int bad = 0;
    for (const std::string& t : all) for (const std::string& w : wordsOf(t))
        for (const char* b : { "damn", "hell", "bastard", "crap", "manhattan", "brooklyn", "broadway", "bronx", "queens", "starbucks", "nyc",
            "liberty", "lexington", "york" }) if (w == b) { ++bad; std::printf("      not here: %s\n", t.c_str()); }
    check(bad == 0, "no swearing, no real places or brands", std::to_string(bad));

    // Every kind of person has something to say to everything, and at any hour about themselves.
    for (const std::string& f : words.facts()) words.news(f, true, false, 0.0);
    int mute = 0;
    for (int t = 0; t < kChatTypes; ++t) for (int o = 0; o < kChatOns; ++o) {
        if ((ChatOn)o == ChatOn::Cry) continue;
        ChatMoment m; m.who = 1u << t; m.sky = chatsky::fair; m.hour = 13; m.at = chatat::midtown; m.seconds = 1e6;
        ChatterWords w2 = words;
        if (w2.pick((ChatOn)o, m, 0.5f) < 0) { ++mute; std::printf("      type %d has no answer to %d\n", t, o); }
    }
    check(mute == 0, "every type has an answer to everything", std::to_string(mute));

    // Every line can be reached: over the types, hours, skies and quarters.
    std::set<int> got; std::set<int> gotScripts;
    words.rest = words.restShort = -1.0;
    double s = 1e6;
    uint32_t rng = 7;
    auto roll = [&] { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (float)(rng >> 8) / 16777216.0f; };
    for (int n = 0; n < 900000; ++n) {
        ChatMoment m; m.who = 1u << (int)(roll() * kChatTypes); m.sky = (uint8_t)(1u << (int)(roll() * 7)); m.hour = 24.0f * roll() * 0.9999f;
            m.at = (uint16_t)(1u << (int)(roll() * 13)); m.seconds = s;
        const int i = words.pick((ChatOn)(int)(roll() * kChatOns), m, roll());
        if (i >= 0) got.insert(i);
        if (n % 6 == 0) { const int k = words.pickScript(n % 12 == 0, m.who, 1u << (int)(roll() * kChatTypes), m, roll());
            if (k >= 0) gotScripts.insert(k); }
    }
    for (size_t i = 0; i < lines.size(); ++i) if (!got.count((int)i)) std::printf("      never: %s\n", lines[i].text);
    check(got.size() == lines.size(), "every remark can come up", std::to_string(got.size()));
    check(gotScripts.size() == words.scripts().size(), "every talk can come up",
        std::to_string(gotScripts.size()) + " of " + std::to_string(words.scripts().size()));

    // Saved and loaded, and damaged on the way.
    ChatterWords a, b;
    ChatMoment m; m.who = 1; m.seconds = 5000.0; m.sky = chatsky::fair;
    std::set<int> first;
    for (int i = 0; i < 30; ++i) { const int k = a.pick(ChatOn::Self, m, roll()); if (k >= 0) first.insert(k); }
    const std::string text = a.save(5000.0);
    check(b.load(text, 100.0), "what was said is saved", std::to_string(text.size()) + " letters");
    m.seconds = 100.0;
    int again = 0;
    for (int i = 0; i < 30; ++i) again += (int)first.count(b.pick(ChatOn::Self, m, roll()));
    check(again == 0, "and not said again after loading", std::to_string(again));
    int took = 0;
    for (int i = 0; i < 4000; ++i) {
        std::string t = text;
        for (int k = 0; k < 6; ++k) t[(size_t)(roll() * (float)t.size())] = (char)(roll() * 255.0f);
        if (i % 3 == 0) t.resize((size_t)(roll() * (float)t.size()));
        ChatterWords& c = b; took += c.load(t, 100.0);
        c.pick(ChatOn::Self, m, roll());
    }
    check(true, "damaged text does no harm", std::to_string(took) + " of 4000 read in part");
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
