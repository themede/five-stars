#include "ChatterWords.h"
#include "../world/NewYork.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace pm {
namespace {

// Two copies of the program must agree about a line whatever its number is by now.
uint32_t hashOf(const char* s) {
    uint32_t h = 2166136261u;
    for (; *s; ++s) h = (h ^ (uint32_t)(unsigned char)*s) * 16777619u;
    return h;
}
bool within(float h, float a, float b) {
    if (a <= 0.0f && b >= 24.0f) return true;
    return a <= b ? h >= a && h < b : h >= a || h < b;
}
int bits(uint32_t v) { int n = 0; for (; v; v &= v - 1) ++n; return n; }
// What is cried out in fright, or to sell something, comes round again sooner.
bool brief(ChatOn on) {
    return on == ChatOn::Shot || on == ChatOn::HandsUp || on == ChatOn::PavementCar || on == ChatOn::CallPolice || on == ChatOn::Ambulance ||
           on == ChatOn::HelpUp || (on >= ChatOn::Hello && on <= ChatOn::WayAlone);
}
} // namespace

uint16_t chatQuarter(float x, float z) {
    using namespace chatat;
    if (x > 1640.0f) {
        if (z < kings::kFairZ1) return breakwater;
        if (x < kings::kAvenueX[1]) return cooperage;
        return z > 342.0f ? heights : z > -190.0f ? plaza : breakwater;
    }
    uint16_t q = 0;
    if (ny::underElevated(x, z)) q |= el;
    if (x > 700.0f) return (uint16_t)(q | river);
    if (x > ny::kParkX0 && x < ny::kParkX1 && z > ny::kParkZ0 && z < ny::kParkZ1) return park;
    if (z < -640.0f) return (uint16_t)(q | (x < 0.0f ? village : yards));
    if (z > 720.0f) return (uint16_t)(q | uptown);
    return (uint16_t)(q | (x > 430.0f ? east : x < -330.0f ? west : midtown));
}

ChatterWords::ChatterWords() {
    auto factOf = [&](const char* name) {
        if (!name) return -1;
        for (size_t i = 0; i < m_facts.size(); ++i) if (m_facts[i] == name) return (int)i;
        m_facts.push_back(name);
        return (int)m_facts.size() - 1;
    };
    for (const auto* part : { &chatSheetsShock(), &chatSheetsSelf(), &chatSheetsTown(), &chatSheetsReply() })
        for (const ChatSheet& s : *part)
            for (const char* t : s.lines) {
                m_on[(int)s.on].push_back((int)m_lines.size());
                m_lines.push_back({ t, s.on, s.who, &s.when });
                m_fact.push_back(factOf(s.when.news));
            }
    auto scripts = [&](const std::vector<ChatScript>& all, bool phone) {
        for (const ChatScript& s : all) { m_scripts.push_back({ &s, phone }); m_factScript.push_back(factOf(s.when.news)); }
    };
    scripts(chatPairsTown(), false); scripts(chatPairsLife(), false); scripts(chatPairsNews(), false); scripts(chatCalls(), true);
    m_said.assign(m_lines.size(), -1e9);
    m_saidScript.assign(m_scripts.size(), -1e9);
    m_news.resize(m_facts.size());
}

bool ChatterWords::fits(const ChatWhen& w, const ChatMoment& m, float& weight, int fact) const {
    if (w.sky && !(w.sky & m.sky)) return false;
    if (w.at && !(w.at & m.at)) return false;
    if (!within(m.hour, w.from, w.to)) return false;
    // What belongs to this moment is better than what would do at any.
    if (w.sky) weight *= 2.0f;
    if (w.at) weight *= 2.0f;
    if (w.from > 0.0f || w.to < 24.0f) weight *= 1.8f;
    if (fact >= 0) {
        const News& n = m_news[(size_t)fact];
        if (!n.known) return false;
        const double age = m.seconds - n.fresh;                // everybody's subject for ten minutes, then now and then
        weight *= age < 600.0 ? 9.0f : 0.8f;
    }
    return true;
}

int ChatterWords::pick(ChatOn on, const ChatMoment& m, float random) {
    if (on >= ChatOn::Count) return -1;
    m_fit.clear();
    const double still = m.seconds - (brief(on) ? restShort : rest);
    float all = 0.0f;
    for (int i : m_on[(int)on]) {
        const Line& l = m_lines[(size_t)i];
        if (!(l.who & m.who) || m_said[(size_t)i] > still) continue;
        float w = l.who == chatwho::any ? 1.0f : 6.0f / (float)(1 + std::min(bits(l.who), 5));
        if (!fits(*l.when, m, w, m_fact[(size_t)i])) continue;
        if (m_said[(size_t)i] > -1e8) w *= 0.25f;               // heard before, if long ago
        all += w;
        m_fit.push_back({ i, all });
    }
    if (m_fit.empty()) return -1;
    const float at = std::min(std::max(random, 0.0f), 0.9999f) * all;
    for (const auto& f : m_fit) if (at < f.second) { m_said[(size_t)f.first] = m.seconds; return f.first; }
    m_said[(size_t)m_fit.back().first] = m.seconds;
    return m_fit.back().first;
}

int ChatterWords::pickScript(bool phone, uint32_t a, uint32_t b, const ChatMoment& m, float random) {
    m_fit.clear();
    float all = 0.0f;
    for (size_t i = 0; i < m_scripts.size(); ++i) {
        const Script& s = m_scripts[i];
        if (s.phone != phone || !(s.s->a & a) || (!phone && !(s.s->b & b)) || m_saidScript[i] > m.seconds - rest) continue;
        float w = s.s->a == chatwho::any ? 1.0f : 3.0f;
        if (!fits(s.s->when, m, w, m_factScript[i])) continue;
        if (m_saidScript[i] > -1e8) w *= 0.25f;
        all += w;
        m_fit.push_back({ (int)i, all });
    }
    if (m_fit.empty()) return -1;
    const float at = std::min(std::max(random, 0.0f), 0.9999f) * all;
    int got = m_fit.back().first;
    for (const auto& f : m_fit) if (at < f.second) { got = f.first; break; }
    m_saidScript[(size_t)got] = m.seconds;
    return got;
}

void ChatterWords::news(const std::string& fact, bool known, bool fresh, double seconds) {
    for (size_t i = 0; i < m_facts.size(); ++i)
        if (m_facts[i] == fact) { m_news[i].known = known; if (known && fresh) m_news[i].fresh = seconds; return; }
}

// "chat1 <hash>:<seconds ago> ...", only of what is still resting.
std::string ChatterWords::save(double seconds) const {
    std::string out = "chat1";
    char b[40];
    auto put = [&](uint32_t h, double at) {
        const double ago = seconds - at;
        if (ago > rest || ago < 0.0) return;
        std::snprintf(b, sizeof b, " %08x:%d", h, (int)ago);
        out += b;
    };
    for (size_t i = 0; i < m_lines.size(); ++i) put(hashOf(m_lines[i].text), m_said[i]);
    for (size_t i = 0; i < m_scripts.size(); ++i) put(hashOf(m_scripts[i].s->lines[0]) ^ 1u, m_saidScript[i]);
    return out;
}

bool ChatterWords::load(const std::string& t, double seconds) {
    if (t.compare(0, 5, "chat1") != 0) return false;
    std::vector<std::pair<uint32_t, double>> all;
    const char* s = t.c_str() + 5;
    while (*s == ' ') {
        char* end = nullptr;
        const unsigned long h = std::strtoul(s, &end, 16);
        if (end == s || *end != ':') break;                     // damaged: keep what was whole
        const char* n = end + 1;
        const long ago = std::strtol(n, &end, 10);
        if (end == n) break;
        if (ago >= 0 && (double)ago <= rest) all.push_back({ (uint32_t)h, seconds - (double)ago });
        s = end;
    }
    std::sort(all.begin(), all.end());
    auto when = [&](uint32_t h) {
        const auto i = std::lower_bound(all.begin(), all.end(), std::make_pair(h, -1e30));
        return i != all.end() && i->first == h ? i->second : -1e9;
    };
    for (size_t i = 0; i < m_lines.size(); ++i) m_said[i] = when(hashOf(m_lines[i].text));
    for (size_t i = 0; i < m_scripts.size(); ++i) m_saidScript[i] = when(hashOf(m_scripts[i].s->lines[0]) ^ 1u);
    return true;
}

} // namespace pm
