// TalesBook.cpp - what is remembered of the tales, and its text. See Tales.h.
#include "Tales.h"
#include <algorithm>
#include <cstdlib>
#include <sstream>

namespace pm {
namespace {
bool in(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }
void once(std::vector<std::string>& v, const std::string& s) { if (!s.empty() && !in(v, s)) v.push_back(s); }
}

bool TaleBook::has(const std::string& w) const { return in(flags, w) || in(done, w); }

// Asked of every trace and letter there is, so without streams: "a,!b/c" is a, and (not b or c).
bool TaleBook::holds(const std::string& tale, const std::string& need) const {
    std::string own;
    bool any = false;
    for (size_t at = 0; at < need.size();) {
        size_t end = need.find_first_of(",/", at);
        if (end == std::string::npos) end = need.size();
        const bool no = need[at] == '!';
        const std::string w = need.substr(at + no, end - at - no);
        if (!w.empty() && !any) { own = tale; own += '.'; own += w; any = (has(own) || has(w)) != no; }
        if (end >= need.size() || need[end] == ',') { if (!any) return false; any = false; }
        at = end + 1;
    }
    return true;
}

bool TaleBook::over(const Tale& t) const { return !t.missions.empty() && finished(t, (int)t.missions.size() - 1); }
int TaleBook::ending(const Tale& t) const {
    if (!over(t)) return -1;
    for (int i = 0; i < (int)t.endings.size(); ++i) if (holds(t.key, t.endings[(size_t)i].need)) return i;
    return -1;
}

bool TaleBook::met(const Tale& t, int who) const {
    for (int i = 0; i < (int)t.missions.size(); ++i) {
        const TaleMission& s = t.missions[(size_t)i];
        const bool now = mission == t.key + "." + s.key;
        if (!now && !finished(t, i)) continue;
        if (s.giver == who) return true;
        for (int k = 0; k < (int)s.steps.size() && (!now || k < step); ++k) {
            const TaleStep& a = s.steps[(size_t)k];
            if (!holds(t.key, a.need)) continue;
            if (a.who == who || a.with == who) return true;
            for (const TaleLines* l : { &a.lines, &a.onWay }) for (const TaleLine& x : *l) if (x.who == who && holds(t.key, x.need)) return true;
            for (const TaleStop& q : a.stops) { if (q.who == who) return true; for (const TaleLine& x : q.lines) if (x.who == who) return true; }
        }
    }
    return false;
}

void TaleBook::seen(const Tale& t, std::vector<const TalePage*>& pages, std::vector<const TalePaper*>& papers) const {
    for (int i = 0; i < (int)t.missions.size(); ++i) {
        const TaleMission& s = t.missions[(size_t)i];
        const bool now = mission == t.key + "." + s.key;
        if (!now && !finished(t, i)) continue;
        for (int k = 0; k < (int)s.steps.size() && (!now || k < step); ++k) {
            const TaleStep& a = s.steps[(size_t)k];
            if (!holds(t.key, a.need)) continue;
            if (const TalePage* p = t.page(a.page)) if (std::find(pages.begin(), pages.end(), p) == pages.end()) pages.push_back(p);
            if (const TalePaper* p = t.paper(a.paper)) if (std::find(papers.begin(), papers.end(), p) == papers.end()) papers.push_back(p);
        }
    }
}

// Whatever was read, make of it something the tales could have come to: missions only
// when what they need is there, exactly one answer to every question that was put.
void TaleBook::mend() {
    TaleBook n;
    n.earned = std::min(std::max(earned, 0), 1000000);
    auto answers = [&](const Tale& t, const TaleMission& s, int upTo) {
        for (int i = 0; i < (int)s.steps.size() && i < upTo; ++i) {
            const TaleStep& a = s.steps[(size_t)i];
            if (a.options.empty() || !n.holds(t.key, a.need)) continue;
            std::string given;
            for (const TaleOption& o : a.options) if (!o.flag.empty() && given.empty() && in(flags, t.key + "." + o.flag)) given = o.flag;
            for (const TaleOption& o : a.options) if (!o.flag.empty() && given.empty()) given = o.flag;
            once(n.flags, t.key + "." + given);
        }
    };
    const TaleScript& script = TaleScript::get();
    for (const Tale& t : script.tales)
        for (int i = 0; i < (int)t.missions.size(); ++i) {
            const TaleMission& s = t.missions[(size_t)i];
            if (!finished(t, i) || !n.holds(t.key, s.need)) continue;
            answers(t, s, (int)s.steps.size());
            n.done.push_back(t.key + "." + s.key);
        }
    int t, i;
    if (script.find(mission, t, i) && !in(n.done, mission) && n.holds(script.tales[(size_t)t].key, script.tales[(size_t)t].missions[(size_t)i].need)) {
        const Tale& a = script.tales[(size_t)t];
        const TaleMission& s = a.missions[(size_t)i];
        n.mission = mission;
        n.step = std::min(std::max(step, 0), (int)s.steps.size() - 1);
        answers(a, s, n.step);
        while (n.step > 0 && !n.holds(a.key, s.steps[(size_t)n.step].need)) --n.step;
    }
    for (const std::string& k : paid) {          // "horn.pawned:3"
        const size_t cut = k.find(':');
        if (cut == std::string::npos || !script.find(k.substr(0, cut), t, i)) continue;
        const std::vector<TaleStep>& steps = script.tales[(size_t)t].missions[(size_t)i].steps;
        const int at = std::atoi(k.c_str() + cut + 1);
        if (at >= 0 && at < (int)steps.size() && steps[(size_t)at].purse && k == k.substr(0, cut) + ":" + std::to_string(at)) once(n.paid, k);
    }
    for (const std::string& k : messages)
        for (const Tale& a : script.tales) for (const TaleMessage& g : a.messages) if (g.key == k && n.holds(a.key, g.need)) once(n.messages, k);
    *this = n;
}

std::string TaleBook::save() const {
    std::string s = "person-tales " + std::to_string(kVersion) + "\nearned " + std::to_string(earned) + "\n";
    for (const std::string& k : done)     s += "done " + k + "\n";
    for (const std::string& k : flags)    s += "flag " + k + "\n";
    for (const std::string& k : paid)     s += "paid " + k + "\n";
    for (const std::string& k : messages) s += "mail " + k + "\n";
    if (!mission.empty()) s += "now " + mission + " " + std::to_string(step) + "\n";
    return s + "end\n";
}

bool TaleBook::load(const std::string& text, std::string& error) {
    error.clear();
    std::istringstream every(text);
    std::string line, word, key;
    TaleBook b;
    bool head = false;
    for (int n = 0; n < 4000 && std::getline(every, line); ++n) {
        if (line.size() > 200) continue;
        std::istringstream l(line);
        if (!(l >> word)) continue;
        if (!head) {
            int v = 0;
            if (word != "person-tales" || !(l >> v) || v < 1) { error = "these are not the tales"; return false; }
            if (v > kVersion) { error = "these tales were saved by a newer game"; return false; }
            head = true;
            continue;
        }
        if (word == "end") break;
        if (!(l >> key)) continue;
        if (word == "earned") b.earned = std::atoi(key.c_str());
        else if (word == "done") once(b.done, key);
        else if (word == "flag") once(b.flags, key);
        else if (word == "paid") once(b.paid, key);
        else if (word == "mail") once(b.messages, key);
        else if (word == "now") { b.mission = key; if (!(l >> b.step)) b.step = 0; }
    }
    if (!head) { error = "there are no tales in it"; return false; }
    b.mend();
    *this = b;
    return true;
}

} // namespace pm
