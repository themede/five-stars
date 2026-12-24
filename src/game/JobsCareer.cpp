// JobsCareer.cpp - what is remembered about the work done, and its text. See Jobs.h.
#include "Jobs.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>

namespace pm {
using namespace jobtune;

int JobRecord::level() const {
    int l = 1;
    while (l < kLevels && xp >= kLevelAt[l]) ++l;
    return l;
}
float JobRecord::toNext() const {
    const int l = level();
    return l >= kLevels ? 1.0f : saturate((float)(xp - kLevelAt[l - 1]) / (float)(kLevelAt[l] - kLevelAt[l - 1]));
}

int JobCareer::foundCount() const {
    int n = 0;
    for (uint64_t f = found; f; f &= f - 1) ++n;
    return n;
}
float JobCareer::best(int route) const {
    for (const JobRouteRecord& r : routes) if (r.route == route) return r.seconds;
    return 0.0f;
}
const char* JobCareer::rankName() const {
    static const struct { int at; const char* name; } kRanks[] = {
        { 400, "Known on every corner" }, { 240, "The one to ask for" }, { 130, "A good name" }, { 60, "Reliable" }, { 20, "Known to a few" }, { 0, "New in town" } };
    for (const auto& r : kRanks) if (reputation >= r.at) return r.name;
    return "New in town";
}

void JobCareer::newDay(int to) {
    day = std::max(to, 1);
    std::memset(used, 0, sizeof used);
}

bool JobCareer::book(const JobOffer& o, const JobState& s) {
    JobRecord& r = record[(int)o.kind];
    const int before = r.level();
    r.seconds += s.seconds;
    r.metres += s.metres;
    r.earned += s.money;
    earned += s.money;
    reputation = std::max(reputation + s.reputation, 0);
    if (s.phase == JobPhase::Done) {
        ++r.done;
        r.bestStreak = std::max(r.bestStreak, ++r.streak);
        r.bestPay = std::max(r.bestPay, s.money);
        r.bestQuality = std::max(r.bestQuality, s.quality);
        r.xp += 1 + (s.quality > 0.5f) + (s.quality > 0.85f);
        if (o.kind == JobKind::Finds && o.variant >= 0 && o.variant < 64) found |= 1ull << o.variant;
        if (o.route >= 0 && s.record > 0.0f) {
            bool known = false;
            for (JobRouteRecord& t : routes)
                if (t.route == o.route) { t.seconds = std::min(t.seconds, s.record); known = true; }
            if (!known) routes.push_back({ o.route, s.record });
        }
    } else {
        ++(s.why == JobFail::Abandoned ? r.abandoned : r.failed);
        r.streak = 0;
    }
    // A failed job can be tried again; one that was done makes room for the next.
    if (s.phase == JobPhase::Done && o.slot >= 0 && o.slot < kSlots) ++used[(int)o.kind][o.slot];
    return r.level() > before;
}

// ==================================== text ======================================
// One thing a line, the word first. The kinds are written by name, so that a new
// kind in the middle of the list does not shift anybody's career.
namespace {
const char* const kKey[] = { "cab", "courier", "parcels", "bus", "papers", "tow", "guide", "photo", "race", "trial", "harbour", "finds", "cards" };
static_assert(sizeof kKey / sizeof kKey[0] == (size_t)kJobKinds, "a word for each kind");
int kindOf(const std::string& word) {
    for (int k = 0; k < kJobKinds; ++k) if (word == kKey[k]) return k;
    return -1;
}
// A number out of a line, whatever is there: never outside the limits, never not a number.
bool number(std::istringstream& in, double lo, double hi, double& out) {
    std::string w;
    if (!(in >> w)) return false;
    char* end = nullptr;
    const double v = std::strtod(w.c_str(), &end);
    if (end == w.c_str() || *end || !std::isfinite(v)) return false;
    out = std::min(std::max(v, lo), hi);
    return true;
}
bool whole(std::istringstream& in, int lo, int hi, int& out) {
    double v;
    if (!number(in, lo, hi, v)) return false;
    out = (int)v;
    return true;
}
bool real(std::istringstream& in, float lo, float hi, float& out) {
    double v;
    if (!number(in, lo, hi, v)) return false;
    out = (float)v;
    return true;
}
constexpr int kMost = 1000000000;
}

std::string JobCareer::save() const {
    char b[256];
    std::string s;
    auto put = [&](auto... a) { std::snprintf(b, sizeof b, a...); s += b; s += '\n'; };
    put("person-jobs %d", kVersion);
    put("day %d", day);
    put("reputation %d", reputation);
    put("earned %d", earned);
    put("hands %u", hands);
    put("found %08x%08x", (unsigned)(found >> 32), (unsigned)(found & 0xffffffffu));
    for (int k = 0; k < kJobKinds; ++k) {
        const JobRecord& r = record[k];
        put("kind %s %d %d %d %d %d %d %d %d %.1f %.1f %.3f", kKey[k], r.xp, r.done, r.failed, r.abandoned, r.streak, r.bestStreak,
            r.earned, r.bestPay, (double)r.seconds, (double)r.metres, (double)r.bestQuality);
        if (used[k][0] || used[k][1] || used[k][2]) put("used %s %d %d %d", kKey[k], used[k][0], used[k][1], used[k][2]);
    }
    for (const JobRouteRecord& r : routes) put("route %d %.2f", r.route, (double)r.seconds);
    s += "end\n";
    return s;
}

bool JobCareer::load(const std::string& text, std::string& error) {
    error.clear();
    std::istringstream in(text);
    std::string line, word;
    JobCareer c;
    bool head = false;
    int lines = 0;
    while (std::getline(in, line) && ++lines < 4000) {
        if (line.size() > 400) continue;
        std::istringstream l(line);
        if (!(l >> word)) continue;
        if (!head) {
            int version = 0;
            if (word != "person-jobs" || !whole(l, 0, kMost, version) || version < 1) { error = "not a record of jobs"; return false; }
            if (version > kVersion) { error = "the record of jobs is from a newer game"; return false; }
            head = true;
            continue;
        }
        if (word == "end") break;
        int n = 0;
        if (word == "day") { if (whole(l, 1, 1000000, n)) c.day = n; }
        else if (word == "reputation") { if (whole(l, 0, 1000000, n)) c.reputation = n; }
        else if (word == "earned") { if (whole(l, -kMost, kMost, n)) c.earned = n; }
        else if (word == "hands") { if (whole(l, 0, kMost, n)) c.hands = (uint32_t)n; }
        else if (word == "found") {
            std::string hex;
            uint64_t v = 0;
            bool ok = (bool)(l >> hex) && hex.size() == 16;
            for (char ch : hex) {
                const int d = ch >= '0' && ch <= '9' ? ch - '0' : ch >= 'a' && ch <= 'f' ? ch - 'a' + 10 : -1;
                if (d < 0) { ok = false; break; }
                v = v << 4 | (uint64_t)d;
            }
            if (ok) c.found = v & ((1ull << kFindCount) - 1);
        } else if (word == "kind") {
            std::string name;
            const int k = l >> name ? kindOf(name) : -1;
            if (k < 0) continue;
            JobRecord r;
            // A line cut short keeps what it has.
            (void)(whole(l, 0, 100000, r.xp) && whole(l, 0, kMost, r.done) && whole(l, 0, kMost, r.failed) && whole(l, 0, kMost, r.abandoned) &&
                   whole(l, 0, kMost, r.streak) && whole(l, 0, kMost, r.bestStreak) && whole(l, -kMost, kMost, r.earned) && whole(l, 0, kMost, r.bestPay) &&
                   real(l, 0.0f, 1e9f, r.seconds) && real(l, 0.0f, 1e9f, r.metres) && real(l, 0.0f, 1.0f, r.bestQuality));
            r.bestStreak = std::max(r.bestStreak, r.streak);
            c.record[k] = r;
        } else if (word == "used") {
            std::string name;
            const int k = l >> name ? kindOf(name) : -1;
            for (int i = 0; k >= 0 && i < kSlots; ++i) if (whole(l, 0, 99, n)) c.used[k][i] = n;
        } else if (word == "route") {
            float t = 0.0f;
            if (whole(l, 0, 9999, n) && real(l, 1.0f, 36000.0f, t) && c.best(n) == 0.0f && c.routes.size() < 200) c.routes.push_back({ n, t });
        }
    }
    if (!head) { error = "the record of jobs is empty"; return false; }
    *this = c;
    return true;
}

} // namespace pm
