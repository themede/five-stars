// The choice among the words. See CityPoliceWords.h.
#include "CityPoliceWords.h"
#include "../core/Math.h"
#include <algorithm>
#include <cstring>

namespace pm {
namespace {
uint32_t next(uint32_t& r) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return r; }
}

PoliceWords::PoliceWords() {
    policeWordsMan(m_lines); policeWordsChase(m_lines); policeWordsHouse(m_lines); policeWordsBeat(m_lines);
    policeWordsTown(m_lines); policeWordsCare(m_lines); policeWordsRadio(m_lines);
    policeWordsPairs(m_chats);
    m_said.assign(m_lines.size(), 0);
    m_chatted.assign(m_chats.size(), 0);
    m_by.resize((size_t)kPoliceSays);
    for (size_t i = 0; i < m_lines.size(); ++i) m_by[(size_t)m_lines[i].on].push_back((int)i);
}
int PoliceWords::unsaid(PoliceSay on, PoliceTemper who) const {
    int n = 0;
    for (int i : m_by[(size_t)on]) n += (m_lines[(size_t)i].who & policetemper::bit(who)) != 0;
    return n;
}
std::string PoliceWords::say(PoliceSay on, PoliceTemper who, uint32_t& rng, const PoliceSlots& slots) {
    // The older half of what fits is fair game; what is only this temper's own counts as older than it is.
    std::vector<std::pair<uint32_t, int>> fit;
    for (int i : m_by[(size_t)on]) {
        const PoliceLine& l = m_lines[(size_t)i];
        if (!(l.who & policetemper::bit(who))) continue;
        const uint32_t own = l.who == policetemper::any ? 0u : 3u, when = m_said[(size_t)i];
        fit.push_back({ when > own ? when - own : 0u, i });
    }
    if (fit.empty()) return "";
    std::sort(fit.begin(), fit.end());
    size_t n = std::max<size_t>(1, (fit.size() + 1) / 2);
    while (n < fit.size() && fit[n].first == 0) ++n;                         // none of these was ever heard: all alike
    const int i = fit[next(rng) % n].second;
    m_said[(size_t)i] = ++m_count;
    return fill(m_lines[(size_t)i].text, slots);
}
const PoliceChat* PoliceWords::chat(PoliceTemper a, PoliceTemper b, uint8_t now, uint32_t& rng) {
    std::vector<std::pair<uint32_t, int>> fit;
    for (size_t i = 0; i < m_chats.size(); ++i) {
        const PoliceChat& c = m_chats[i];
        // Medics talk of a medic's day: what is somebody's own trade must be asked for.
        const uint8_t trade = policewhen::medics | policewhen::firemen | policewhen::riders;
        if ((c.when & trade) != (now & trade) || (c.when & ~trade & ~now)) continue;
        if (!(c.a & policetemper::bit(a)) || !(c.b & policetemper::bit(b))) continue;
        fit.push_back({ m_chatted[i], (int)i });
    }
    if (fit.empty()) return nullptr;
    std::sort(fit.begin(), fit.end());
    size_t n = std::max<size_t>(1, fit.size() / 3);
    while (n < fit.size() && fit[n].first == 0) ++n;
    const int i = fit[next(rng) % n].second;
    m_chatted[(size_t)i] = ++m_count;
    return &m_chats[(size_t)i];
}
std::string PoliceWords::fill(const char* text, const PoliceSlots& slots) {
    std::string s;
    for (const char* p = text; *p; ++p) {
        if (*p != '{') { s += *p; continue; }
        const char* end = std::strchr(p, '}');
        if (!end) { s += p; break; }
        const std::string key(p + 1, end);
        for (const auto& k : slots) if (key == k.first) { s += k.second; break; }
        p = end;
    }
    // A sentence begins with a capital, whatever was filled in.
    bool start = true;
    for (char& c : s) {
        if (start && c >= 'a' && c <= 'z') c = (char)(c - 32);
        if (c != ' ' && c != '"') start = c == '.' || c == '!' || c == '?';
        if (c == '.' && &c + 1 < s.data() + s.size() && *(&c + 1) == '.') start = false;
    }
    return s;
}
const char* PoliceWords::surname(uint32_t seed) {
    static const char* const name[] = { "Abruzzo", "Adeyemi", "Baptiste", "Brannigan", "Cardozo", "Castellano", "Chaudhry", "Coyle", "Delgado", "Dombrowski", "Eze", "Farrell", "Feliciano", "Ferrante",
        "Gallo", "Goldfarb", "Haddad", "Halloran", "Hwang", "Ibarra", "Jablonski", "Kaplan", "Kowalczyk", "Lindqvist", "Lombardi", "Maldonado", "McTiernan", "Mensah", "Moy", "Nakamura", "Novak",
        "Obi", "Okafor", "Ortega", "Pacheco", "Petrakis", "Quiles", "Rahman", "Reyes", "Rizzo", "Rourke", "Salerno", "Santiago", "Schultz", "Singh", "Stavros", "Sweeney", "Tavarez", "Tran",
        "Ubeda", "Vaccaro", "Velez", "Wojcik", "Yoon", "Zielinski" };
    return name[(size_t)((seed * 2654435761u >> 12) % (sizeof name / sizeof *name))];
}
float PoliceWords::lasts(const std::string& t) { return clampf(.9f + .050f * (float)t.size(), 1.5f, 6.0f); }

} // namespace pm
