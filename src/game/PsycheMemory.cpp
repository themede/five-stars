// PsycheMemory.cpp - what is kept of him, and of each other: a few things each, each with a
// weight, a day, and how sure they are. Told on, a thing grows and gets less certain; after
// some days it is gone. Only those who have something to remember are kept at all.
#include "Psyche.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace pm {
namespace {
constexpr size_t kEach = 7;
// Days until half of it is gone: a shove is forgotten by Thursday, a gun is not.
float half(PsyWhat w) {
    switch (w) { case PsyWhat::Threat: case PsyWhat::Shot: return 14.0f; case PsyWhat::Fist: case PsyWhat::Helped: return 10.0f; case PsyWhat::Paid: case PsyWhat::Theft: return 7.0f; case PsyWhat::Heroics: return 9.0f; default: return 2.5f; }
}
float left(const PsyMemory& m, int day) { return m.weight * m.sure * std::pow(0.5f, (float)std::max(day - m.day, 0) / half(m.what)); }
}

PsySoul* Psyche::soul(uint32_t id, bool make) {
    const auto i = m_souls.find(id);
    if (i != m_souls.end()) return &i->second;
    if (!make) return nullptr;
    if (m_souls.size() >= kMostSouls) {
        // Room for one more: whoever remembers least goes first.
        auto worst = m_souls.end(); float least = 1e9f;
        for (auto k = m_souls.begin(); k != m_souls.end(); ++k) { float w = 0.0f; for (const PsyMemory& m : k->second.memories) w += std::fabs(left(m, m_f.day)); if (w < least) { least = w; worst = k; } }
        if (worst != m_souls.end()) m_souls.erase(worst);
    }
    PsySoul& s = m_souls[id];
    s.id = id; s.met = 1; s.lastDay = m_f.day;
    return &s;
}

void Psyche::remember(PsySelf& s, PsyWhat what, float weight, float sure, uint32_t about, uint8_t hands) {
    if (s.body.soul >= 0 && about == 0) {
        if (hands == 0 && m_lasting.size() < 64) m_lasting.push_back({ s.key, what, weight * sure });
        s.regard = clampf(s.regard + 0.5f * weight * sure, -1.0f, 1.0f);
        return;
    }
    PsySoul* o = soul(s.soul, true);
    PsyMemory* same = nullptr;
    for (PsyMemory& m : o->memories) if (m.what == what && m.about == about) same = &m;
    if (same) {
        // Again. Two shoves are worse than one, and what they have seen themselves counts over what they were told.
        if (hands > same->hands && same->day == m_f.day) return;
        same->weight = clampf(same->weight * 0.6f + weight, -1.0f, 1.0f);
        same->sure = std::max(same->sure, sure); same->hands = std::min(same->hands, hands); same->day = m_f.day;
    } else {
        if (o->memories.size() >= kEach) {
            size_t least = 0;
            for (size_t i = 1; i < o->memories.size(); ++i) if (std::fabs(left(o->memories[i], m_f.day)) < std::fabs(left(o->memories[least], m_f.day))) least = i;
            o->memories.erase(o->memories.begin() + (long long)least);
        }
        PsyMemory m;
        m.what = what; m.about = about; m.day = m_f.day; m.weight = clampf(weight, -1.0f, 1.0f); m.sure = saturate(sure); m.hands = hands;
        o->memories.push_back(m);
    }
    if (about == 0) s.regard = regard(s.soul);
}

float Psyche::regard(uint32_t id) const {
    // Nobody comes as a blank page: the quarter has talked.
    float r = 0.35f * m_fame;
    const auto i = m_souls.find(id);
    if (i != m_souls.end()) for (const PsyMemory& m : i->second.memories) if (m.about == 0) r += left(m, m_f.day);
    return clampf(r, -1.0f, 1.0f);
}

// What the one knows of him, the other knows now: a little worse than it was, or a little better,
// and with whose word for it. A sceptic takes half of it. A gossip adds the other half.
void Psyche::gossip(PsySelf& a, PsySelf& b) {
    const PsySoul* from = soul(a.soul, false);
    if (!from) return;
    const PsyMemory* best = nullptr;
    for (const PsyMemory& m : from->memories) if (m.about == 0 && m.hands < 3 && (!best || std::fabs(left(m, m_f.day)) > std::fabs(left(*best, m_f.day)))) best = &m;
    if (!best || std::fabs(left(*best, m_f.day)) < 0.06f) return;
    PsyMemory m = *best;
    const float adds = a.kind == PsyKind::Gossip ? 0.45f : 0.25f * a.trait(PsyTrait::Sociable) * (1.2f - a.trait(PsyTrait::Honest));
    m.weight = clampf(m.weight * (1.0f + adds), -1.0f, 1.0f);
    // It grows on the way: a shove was a blow, a gun in a belt was a gun in somebody's face.
    if (adds > 0.3f && a.roll() < 0.4f) { if (m.what == PsyWhat::Bump) m.what = PsyWhat::Fist; else if (m.what == PsyWhat::Gun) m.what = PsyWhat::Threat; }
    m.sure *= b.kind == PsyKind::Sceptic ? 0.35f : 0.5f + 0.25f * (1.0f - b.trait(PsyTrait::Stubborn));
    remember(b, m.what, m.weight, m.sure, 0, (uint8_t)(m.hands + 1));
    ++counts.told;
    m_fame = clampf(m_fame + 0.012f * m.weight * m.sure, -1.0f, 1.0f);
}

void Psyche::forget() {
    m_fame *= 0.93f;
    for (auto i = m_souls.begin(); i != m_souls.end();) {
        std::vector<PsyMemory>& l = i->second.memories;
        l.erase(std::remove_if(l.begin(), l.end(), [&](const PsyMemory& m) { return std::fabs(left(m, m_f.day)) < 0.03f; }), l.end());
        if (l.empty()) i = m_souls.erase(i); else ++i;
    }
    for (auto& s : m_all) s.second.regard = regard(s.second.soul);
}

// psyche 1 <fame> <souls>, then for each: id met lastDay n, and n times what about day weight sure hands
std::string Psyche::save() const {
    char t[128];
    std::snprintf(t, sizeof(t), "psyche 1 %d %d", (int)(1000.0f * m_fame), (int)m_souls.size());
    std::string out = t;
    std::vector<uint32_t> ids;                             // in order, so that the same state is the same text
    for (const auto& s : m_souls) ids.push_back(s.first);
    std::sort(ids.begin(), ids.end());
    for (uint32_t id : ids) {
        const PsySoul& s = m_souls.at(id);
        std::snprintf(t, sizeof(t), " %u %d %d %d", s.id, s.met, s.lastDay, (int)s.memories.size()); out += t;
        for (const PsyMemory& m : s.memories) { std::snprintf(t, sizeof(t), " %d %u %d %d %d %d", (int)m.what, m.about, m.day, (int)std::lround(100.0f * m.weight), (int)std::lround(100.0f * m.sure), (int)m.hands); out += t; }
    }
    return out;
}

bool Psyche::load(const std::string& text) {
    if (text.compare(0, 9, "psyche 1 ") != 0) return false;
    const char* p = text.c_str() + 9; char* q = nullptr;
    bool good = true;
    auto next = [&]() -> long long { const long long v = std::strtoll(p, &q, 10); if (q == p) good = false; p = q; return v; };
    const long long fame_ = next(), n = next();
    if (!good || n < 0 || n > (long long)kMostSouls || std::llabs(fame_) > 1000) return false;
    std::unordered_map<uint32_t, PsySoul> all;
    for (long long i = 0; i < n; ++i) {
        PsySoul s;
        s.id = (uint32_t)next(); s.met = (int)next(); s.lastDay = (int)next();
        const long long k = next();
        if (!good || k < 0 || k > (long long)kEach) return false;
        for (long long j = 0; j < k; ++j) {
            PsyMemory m;
            const long long what = next(); m.about = (uint32_t)next(); m.day = (int)next(); const long long w = next(), sure = next(), h = next();
            if (!good || what < 0 || what >= kPsyWhats || std::llabs(w) > 100 || sure < 0 || sure > 100 || h < 0 || h > 3) return false;
            m.what = (PsyWhat)what; m.weight = 0.01f * (float)w; m.sure = 0.01f * (float)sure; m.hands = (uint8_t)h;
            s.memories.push_back(m);
        }
        all[s.id] = s;
    }
    m_souls.swap(all); m_fame = 0.001f * (float)fame_;
    for (auto& s : m_all) s.second.regard = regard(s.second.soul);
    return true;
}

} // namespace pm
