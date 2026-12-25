// city_police_words.cpp - is there something to say for everybody, and does it fit the screen?
#include "../src/game/CityPoliceWords.h"
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <string>

using namespace pm;
int main() {
    int failed = 0, checks = 0;
    auto check = [&](bool ok, const char* what, double got) { std::printf("  %s  %-70s %.1f\n", ok ? "ok  " : "FAIL", what, got); ++checks; failed += !ok; };
    PoliceWords w;
    int empty = 0, dull = 0, odd = 0, long_ = 0;
    size_t letters = 0;
    std::set<std::string> seen;
    const std::set<std::string> known = { "name", "street", "corner", "way", "what", "look", "unit", "n", "cash" };
    std::map<int, int> count;
    for (const PoliceLine& l : w.lines()) {
        const std::string t = l.text;
        letters += t.size(); ++count[(int)l.on];
        for (char c : t) if ((unsigned char)c < 32 || (unsigned char)c > 126) ++odd;
        if (t.size() > 118) { ++long_; std::printf("    long: %s\n", t.c_str()); }
        if (!seen.insert(std::to_string((int)l.on) + t).second) { ++dull; std::printf("    twice: %s\n", t.c_str()); }
        for (size_t i = t.find('{'); i != std::string::npos; i = t.find('{', i + 1)) { const size_t e = t.find('}', i); if (e == std::string::npos || !known.count(t.substr(i + 1, e - i - 1))) { ++odd; std::printf("    a slot nobody fills: %s\n", t.c_str()); } }
    }
    for (int s = 0; s < kPoliceSays; ++s) for (int t = 0; t < kPoliceTempers; ++t) if (!w.unsaid((PoliceSay)s, (PoliceTemper)t)) { ++empty; std::printf("    nothing for say %d temper %d\n", s, t); }
    // The same thing asked ten times over: how often is it word for word what was said just before?
    int again = 0, asked = 0;
    uint32_t rng = 77;
    for (int s = 0; s < kPoliceSays; ++s) { std::string was; for (int k = 0; k < 10; ++k) { const std::string x = w.say((PoliceSay)s, (PoliceTemper)(k % 6), rng); ++asked; again += x == was && w.unsaid((PoliceSay)s, (PoliceTemper)(k % 6)) > 1; was = x; } }
    int chats = 0, sides = 0, mute = 0;
    for (const PoliceChat& c : w.chats()) { ++chats; sides += (int)c.says.size(); for (const char* x : c.says) { letters += std::strlen(x); for (const char* p = x; *p; ++p) odd += (unsigned char)*p < 32 || (unsigned char)*p > 126 || *p == '{'; long_ += std::strlen(x) > 118; } }
    for (int a = 0; a < 6; ++a) for (int b = 0; b < 6; ++b) for (int when : { (int)policewhen::day, (int)policewhen::night }) mute += !w.chat((PoliceTemper)a, (PoliceTemper)b, (uint8_t)when, rng);
    std::printf("  %d lines, %d talks of %d sides, %d letters\n", (int)w.lines().size(), chats, sides, (int)letters);
    check(empty == 0, "every temper has a word for everything", empty);
    check(odd == 0, "nothing the font does not have, no slot nobody fills", odd);
    check(long_ == 0, "no line longer than the screen has room for", long_);
    check(dull == 0, "no line twice", dull);
    check(again == 0, "nothing is said twice running", again);
    check(mute == 0, "any two have something to talk about by day and by night", mute);
    check(PoliceWords::fill("{what}. On {street}.", { { "what", "a red light" }, { "street", "44th Street" } }) == "A red light. On 44th Street.", "slots are filled and sentences begun", 1);
    std::printf("%d checks, %d failed\n", checks, failed);
    return failed ? 1 : 0;
}
