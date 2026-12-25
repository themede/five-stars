// PsycheWords.cpp - the choice of a line, and the words in the air.
#include "PsycheWords.h"
#include <algorithm>

namespace pm {

const std::vector<PsycheWords::Line>& PsycheWords::lines() {
    static const std::vector<Line> all = [] {
        std::vector<Line> l;
        for (const auto* sheets : { &psySheetsFright(), &psySheetsCrowd(), &psySheetsPlayer(), &psySheetsOwn(), &psySheetsKinds() })
            for (const PsySheet& s : *sheets) for (const char* t : s.lines) l.push_back({ t, &s });
        return l;
    }();
    return all;
}

namespace {
// By act and step, so that nobody leafs through two thousand lines for one.
const std::vector<int>& leaf(PsyAct a, int step) {
    static const std::vector<std::vector<int>> by = [] {
        std::vector<std::vector<int>> b((size_t)kPsyActs * 4);
        const auto& l = PsycheWords::lines();
        for (size_t i = 0; i < l.size(); ++i) b[(size_t)l[i].sheet->act * 4 + (size_t)(l[i].sheet->step & 3)].push_back((int)i);
        return b;
    }();
    return by[(size_t)a * 4 + (size_t)(step & 3)];
}
int howMany(uint64_t m) { int n = 0; for (; m; m &= m - 1) ++n; return n; }
}

int PsycheWords::pick(PsyWhat what, PsyAct act, int step, PsyKind who, float random, const std::map<uint32_t, double>& said, double now) {
    const std::vector<int>& of = leaf(act, step);
    const auto& l = lines();
    float sum = 0.0f;
    auto weight = [&](int i) {
        const PsySheet& s = *l[(size_t)i].sheet;
        if (s.when && (what >= PsyWhat::Count || !(s.when & psyOn(what)))) return 0.0f;
        if (!(s.who & psywho::bit(who))) return 0.0f;
        const auto k = said.find((uint32_t)i);
        if (k != said.end() && now - k->second < kRest) return 0.0f;
        const int n = howMany(s.who);
        return (n <= 4 ? 8.0f : n <= 14 ? 2.5f : 1.0f) * (s.when ? 2.0f : 1.0f);          // to the point goes before to the person
    };
    for (int i : of) sum += weight(i);
    if (sum <= 0.0f) return -1;
    float u = random * sum;
    int last = -1;
    for (int i : of) { const float w = weight(i); if (w <= 0.0f) continue; last = i; if (u < w) return i; u -= w; }
    return last;
}

bool Psyche::say(PsySelf& s, PsyAct act, int step, PsyTone tone, float carry, bool must) {
    if (!talkative || m_f.quiet || s.body.speaks || (s.body.calls && tone != PsyTone::Phone && s.fear < 0.3f)) return false;
    const float away = s.away;
    if (away > carry * 1.15f) return false;
    if (!must && (m_f.seconds - m_spoken < 0.45 || m_f.seconds - s.spoke < 1.5)) return false;
    if ((int)m_speech.size() >= kMostSpeech && !must) {                      // do not use a line up that nobody will hear
        float far_ = 0.0f; bool mine = false;
        for (const PsySpeech& t : m_speech) { mine = mine || t.key == s.key; if (t.age > 1.2f) far_ = std::max(far_, t.away); }
        if (!mine && far_ <= away + 6.0f) return false;
    }
    const int i = PsycheWords::pick(s.on.what, act, step, s.kind, s.roll(), m_said, m_f.seconds);
    if (i < 0) return false;
    if (m_said.size() > 900) for (auto k = m_said.begin(); k != m_said.end();) { if (m_f.seconds - k->second > PsycheWords::kRest) k = m_said.erase(k); else ++k; }
    m_said[(uint32_t)i] = m_f.seconds;
    std::string text;
    // Of whom they speak: the one it happened to; the player, when it is his doing.
    const PsySelf* o = s.on.who && s.on.who != s.key ? find(s.on.who) : nullptr;
    if (act == PsyAct::Comfort || act == PsyAct::HoldBack || act == PsyAct::WaveTo || act == PsyAct::Snub) if (const PsySelf* k = s.other ? find(s.other) : nullptr) o = k;
    const bool she = o && o->woman;
    for (const char* p = PsycheWords::lines()[(size_t)i].text; *p; ++p) {
        if (*p != '{') { text += *p; continue; }
        std::string w; for (++p; *p && *p != '}'; ++p) w += *p;
        text += w == "he" ? (she ? "she" : "he") : w == "He" ? (she ? "She" : "He") : w == "him" ? (she ? "her" : "him") : she ? "her" : "his";
        if (!*p) break;
    }
    speak(s, text, tone, carry, must);
    return true;
}

void Psyche::speak(PsySelf& s, const std::string& text, PsyTone tone, float carry, bool must) {
    if (m_f.quiet || s.body.speaks || s.away > carry * 1.15f) return;
    size_t mine = m_speech.size();
    for (size_t i = 0; i < m_speech.size(); ++i) if (m_speech[i].key == s.key) mine = i;
    if (mine == m_speech.size() && (int)m_speech.size() >= kMostSpeech) {
        // Room for one who is nearer, or in the middle of something.
        size_t far_ = 0; for (size_t i = 1; i < m_speech.size(); ++i) if (m_speech[i].away > m_speech[far_].away) far_ = i;
        if (!must && !(m_speech[far_].away > s.away + 6.0f && m_speech[far_].age > 1.2f)) return;
        m_speech.erase(m_speech.begin() + (long long)far_); mine = m_speech.size();
    }
    PsySpeech t;
    t.key = s.key; t.life = s.life; t.tone = tone; t.carry = carry; t.away = s.away;
    t.head = s.body.pos + Vec3(0, s.body.high + 0.15f, 0);
    t.lasts = clampf(1.3f + 0.055f * (float)text.size(), 1.8f, 5.5f);
    t.text = text;
    s.spoke = m_spoken = m_f.seconds; ++counts.words;
    if (mine < m_speech.size()) m_speech[mine] = t; else m_speech.push_back(t);
}

void Psyche::voices(float dt) {
    for (size_t i = 0; i < m_speech.size();) {
        PsySpeech& t = m_speech[i];
        t.age += dt;
        const PsySelf* s = find(t.key);
        if (t.age > t.lasts || !s || !s->there || s->life != t.life || (s->body.speaks && t.age > 0.6f)) { m_speech.erase(m_speech.begin() + (long long)i); continue; }
        t.head = s->body.pos + Vec3(0, s->body.high * (s->body.sits ? 0.78f : 1.0f) + 0.15f, 0); t.away = s->away;
        ++i;
    }
}

} // namespace pm
