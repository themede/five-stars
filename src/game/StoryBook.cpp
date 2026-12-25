// StoryBook.cpp - what is remembered of the story, and its text. See Story.h.
#include "Story.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace pm {
namespace {
bool in(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }
void once(std::vector<std::string>& v, const char* s) { if (s && !in(v, s)) v.push_back(s); }
std::string paidKey(const char* mission, int step) { return std::string(mission) + ":" + std::to_string(step); }
}

bool StoryBook::finished(const std::string& k) const { return in(done, k); }
bool StoryBook::has(const std::string& w) const { return in(flags, w) || in(done, w); }
bool StoryBook::holds(const char* need) const {
    if (!need) return true;
    std::istringstream all(need);
    std::string w;
    while (all >> w) {
        std::istringstream any(w);               // one of those with a bar between them will do
        bool ok = false;
        while (std::getline(any, w, '|')) ok = ok || (w[0] == '!' ? !has(w.substr(1)) : has(w));
        if (!ok) return false;
    }
    return true;
}

// Every person, clue and paper that the missions done and the answers given lead past.
void StoryBook::derive() {
    clues.clear();
    papers.clear();
    std::fill(std::begin(met), std::end(met), false);
    met[(int)StoryWho::You] = true;
    auto meet = [&](StoryWho w) { if ((int)w < kStoryCast) met[(int)w] = true; };
    for (const StoryMission& m : StoryScript::get().missions) {
        const bool now = mission == m.key;
        if (!now && !finished(m.key)) continue;
        meet(m.giver);
        for (int i = 0; i < (int)m.steps.size() && (!now || i < step); ++i) {
            const StoryStep& s = m.steps[(size_t)i];
            if (!holds(s.need)) continue;
            for (const StoryLines* l : { &s.lines, &s.onWay }) for (const StoryLine& t : *l) if (holds(t.need)) meet(t.who);
            once(clues, s.clue);
            once(papers, s.paper);
        }
    }
}

void StoryBook::mend() {
    StoryBook n;
    n.earned = std::min(std::max(earned, 0), 1000000);
    // Through the steps in order: where a question was answered, exactly one answer
    // is kept; one that is missing or not known becomes the first.
    auto answers = [&](const StoryMission& m, int upTo) {
        for (int i = 0; i < (int)m.steps.size() && i < upTo; ++i) {
            const StoryStep& s = m.steps[(size_t)i];
            if (s.options.empty() || !n.holds(s.need)) continue;
            const char* given = nullptr;
            for (const StoryOption& o : s.options) if (o.flag && !given && in(flags, o.flag)) given = o.flag;
            for (const StoryOption& o : s.options) if (o.flag && !given) given = o.flag;
            once(n.flags, given);
        }
    };
    const StoryScript& script = StoryScript::get();
    for (const StoryMission& m : script.missions) {
        if (!finished(m.key) || !n.holds(m.need)) continue;
        answers(m, (int)m.steps.size());
        n.done.push_back(m.key);
    }
    const int now = script.find(mission);
    if (now >= 0 && !n.finished(mission) && n.holds(script.missions[(size_t)now].need)) {
        const StoryMission& m = script.missions[(size_t)now];
        n.mission = mission;
        // Back to a checkpoint that is on the way the answers lead.
        int at = std::min(std::max(step, 0), (int)m.steps.size() - 1);
        for (;; --at) {
            StoryBook t = n;
            std::swap(t, n);                     // answers() writes into n
            answers(m, at);
            std::swap(t, n);
            const StoryStep& s = m.steps[(size_t)at];
            if (at <= 0 || (s.keep && t.holds(s.need))) { t.step = std::max(at, 0); n = t; break; }
        }
        while (n.step < (int)m.steps.size() - 1 && !n.holds(m.steps[(size_t)n.step].need)) ++n.step;
    }
    for (const StoryMission& m : script.missions)
        for (int i = 0; i < (int)m.steps.size(); ++i)
            if (m.steps[(size_t)i].purse && in(paid, paidKey(m.key, i))) n.paid.push_back(paidKey(m.key, i));
    std::sort(n.paid.begin(), n.paid.end());
    *this = n;
    derive();
}

std::string StoryBook::save() const {
    std::string s = "person-story " + std::to_string(kVersion) + "\n";
    s += "earned " + std::to_string(earned) + "\n";
    for (const std::string& k : done)  s += "done " + k + "\n";
    for (const std::string& k : flags) s += "flag " + k + "\n";
    for (const std::string& k : paid)  s += "paid " + k + "\n";
    if (!mission.empty()) s += "now " + mission + " " + std::to_string(step) + "\n";
    return s + "end\n";
}

bool StoryBook::load(const std::string& text, std::string& error) {
    error.clear();
    std::istringstream all(text);
    std::string line, word, key;
    StoryBook b;
    bool head = false;
    for (int n = 0; n < 2000 && std::getline(all, line); ++n) {
        if (line.size() > 200) continue;
        std::istringstream l(line);
        if (!(l >> word)) continue;
        if (!head) {
            int v = 0;
            if (word != "person-story" || !(l >> v) || v < 1) { error = "this is not a story"; return false; }
            if (v > kVersion) { error = "this story was saved by a newer game"; return false; }
            head = true;
            continue;
        }
        if (word == "end") break;
        if (!(l >> key)) continue;
        if (word == "earned") b.earned = std::atoi(key.c_str());
        else if (word == "done") once(b.done, key.c_str());
        else if (word == "flag") once(b.flags, key.c_str());
        else if (word == "paid") once(b.paid, key.c_str());
        else if (word == "now") { b.mission = key; if (!(l >> b.step)) b.step = 0; }
    }
    if (!head) { error = "there is no story in it"; return false; }
    b.mend();
    *this = b;
    return true;
}

} // namespace pm
