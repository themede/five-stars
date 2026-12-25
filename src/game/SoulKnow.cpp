// Facts and beliefs: who holds what, and how it is let go. See SoulKnow.h.
#include "SoulKnow.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>

namespace pm {

const SoulTaleInfo& soulTaleInfo(SoulTale t) {
    using T = SoulTale;
    static const SoulTaleInfo k[] = {
        { "quarrel",   -0.15f, 0.45f, 3.0f,  T::Fight,    false },
        { "made up",    0.25f, 0.20f, 2.0f,  T::MadeUp,   false },
        { "a pair",     0.15f, 0.70f, 5.0f,  T::Wed,      false },
        { "parted",    -0.05f, 0.75f, 6.0f,  T::Affair,   false },
        { "wed",        0.30f, 0.80f, 8.0f,  T::Wed,      false },
        { "affair",    -0.45f, 1.00f, 10.0f, T::Affair,   false },
        { "stood up",  -0.20f, 0.35f, 2.0f,  T::Parted,   false },
        { "fired",     -0.10f, 0.65f, 5.0f,  T::Crook,    false },
        { "hired",      0.20f, 0.35f, 3.0f,  T::Raise,    false },
        { "a rise",     0.15f, 0.35f, 3.0f,  T::Raise,    false },
        { "debt",      -0.30f, 0.60f, 6.0f,  T::Crook,    false },
        { "broke",     -0.10f, 0.45f, 4.0f,  T::Debt,     false },
        { "ill",        0.00f, 0.40f, 2.5f,  T::Ill,      false },
        { "moved",      0.00f, 0.30f, 4.0f,  T::Moved,    false },
        { "birthday",   0.05f, 0.25f, 0.6f,  T::Birthday, false },
        { "party",      0.10f, 0.40f, 2.0f,  T::Drinks,   false },
        { "kind",       0.60f, 0.35f, 5.0f,  T::Kind,     false },
        { "crook",     -0.75f, 0.85f, 9.0f,  T::Crook,    false },
        { "drinks",    -0.35f, 0.60f, 7.0f,  T::Drinks,   false },
        { "shut",      -0.10f, 0.12f, 0.7f,  T::Shut,     false },
        { "sold out",  -0.10f, 0.12f, 0.6f,  T::Shut,     false },
        { "good food",  0.40f, 0.30f, 4.0f,  T::GoodFood, false },
        { "bad food",  -0.40f, 0.40f, 5.0f,  T::BadFood,  false },
        { "danger",    -0.60f, 0.70f, 4.0f,  T::Danger,   true },
        { "fight",     -0.50f, 0.75f, 3.0f,  T::Hurt,     true },
        { "shooting",  -0.90f, 1.00f, 6.0f,  T::Killed,   true },
        { "killing",   -1.00f, 1.00f, 12.0f, T::Killed,   true },
        { "crash",     -0.20f, 0.65f, 2.0f,  T::Killed,   true },
        { "fire",      -0.10f, 0.75f, 3.0f,  T::Fire,     true },
        { "theft",     -0.65f, 0.65f, 4.0f,  T::Threat,   true },
        { "damage",    -0.40f, 0.45f, 2.0f,  T::Danger,   true },
        { "threat",    -0.70f, 0.75f, 4.0f,  T::Shot,     true },
        { "reckless",  -0.40f, 0.45f, 1.5f,  T::Crash,    true },
        { "hurt",      -0.55f, 0.80f, 4.0f,  T::Killed,   true },
        { "rescue",     0.90f, 0.75f, 6.0f,  T::Rescue,   true },
        { "arrest",    -0.40f, 0.70f, 3.0f,  T::Arrest,   true },
        { "event",      0.10f, 0.45f, 0.8f,  T::Event,    true },
    };
    static_assert(sizeof k / sizeof *k == (size_t)kSoulTales, "a row for each tale");
    return k[(int)t < kSoulTales ? (int)t : 0];
}

void SoulKnow::init(Souls& souls, uint32_t seed) {
    m_souls = &souls; m_rng = seed | 1u;
    m_facts.clear(); m_free.clear(); m_air.clear(); m_you.clear();
    m_of.assign(souls.all().size(), {});
    for (std::vector<int>& l : m_said) l.assign((size_t)souls.ground().size(), -1);
    m_news = souls.news(); m_talked = souls.talked();
    m_day = -1; m_sweep = 0;
    counts = Counts();
    souls.lore = this;
}

int SoulKnow::fresh(const SoulFact& f) {
    int i;
    if (m_free.empty()) { i = (int)m_facts.size(); m_facts.push_back(f); } else { i = m_free.back(); m_free.pop_back(); m_facts[(size_t)i] = f; }
    SoulFact& n = m_facts[(size_t)i];
    if (n.root < 0) n.root = i; else ++m_facts[(size_t)n.root].branches;
    n.heads = n.ever = n.branches = 0;
    ++counts.facts;
    return i;
}

int SoulKnow::fact(SoulTale t, int who, int whom, int place, float size, float amount, const SoulLooks* looks) {
    SoulFact f;
    f.tale = t; f.who = who; f.whom = whom; f.place = place; f.size = saturate(size); f.amount = amount; f.at = m_souls->now();
    if (looks) f.looks = *looks;
    return fresh(f);
}

// Nobody holds it, and no saying was made of it that somebody holds: it never happened.
void SoulKnow::release(int i) {
    SoulFact& f = m_facts[(size_t)i];
    if (f.root < 0 || f.heads > 0 || f.branches > 0) return;
    for (const Air& a : m_air) if (a.fact == i) return;
    const int up = f.root == i ? -1 : f.root;
    f.root = -1;
    m_free.push_back(i);
    ++counts.forgotten;
    if (up >= 0) { --m_facts[(size_t)up].branches; release(up); }
}

float SoulKnow::heat(const SoulBelief& b) const {
    const SoulFact& f = m_facts[(size_t)b.fact];
    // What happened last week is no news, even to somebody who hears of it only today.
    return b.heat * std::exp2(-(float)((m_souls->now() - f.at) / 24.0) / soulTaleInfo(f.tale).days) / (1.0f + 0.35f * (float)b.told);
}

const SoulBelief* SoulKnow::holds(int soul, int r) const {
    for (const SoulBelief& b : m_of[(size_t)soul]) if (root(b.fact) == r) return &b;
    return nullptr;
}

const SoulBelief* SoulKnow::about(int soul, int who) const {
    const SoulBelief* best = nullptr;
    float most = 0.0f;
    for (const SoulBelief& b : m_of[(size_t)soul]) {
        const SoulFact& f = m_facts[(size_t)b.fact];
        if (f.who != who) continue;
        const float w = b.sure * (0.2f + std::fabs(valence(f))) * (0.3f + heat(b));
        if (w > most) { most = w; best = &b; }
    }
    return best;
}

void SoulKnow::hold(int soul, int i, float sure, int from, uint8_t hands, float heat_) {
    std::vector<SoulBelief>& l = m_of[(size_t)soul];
    SoulBelief n;
    n.fact = i; n.sure = saturate(sure); n.from = from; n.hands = hands; n.at = m_souls->now(); n.heat = saturate(heat_);
    SoulFact& f = m_facts[(size_t)i];
    // Of shops and dinners nobody keeps more than three in mind.
    const auto small = [&](int k) { const SoulTale t = m_facts[(size_t)k].tale; return t >= SoulTale::Shut && t <= SoulTale::BadFood; };
    int smalls = 0;
    if (small(i)) for (const SoulBelief& b : l) smalls += small(b.fact);
    if ((int)l.size() >= kMost || smalls >= 3) {
        size_t worst = 0;
        float least = 1e9f;
        for (size_t k = 0; k < l.size(); ++k) {
            const SoulFact& o = m_facts[(size_t)l[k].fact];
            if (smalls >= 3 && !small(l[k].fact)) continue;
            // What one has seen oneself, and what concerns the player, stays longer.
            const float w = heat(l[k]) * (l[k].hands ? 1.0f : 1.4f) * (o.who == kSoulPlayer ? 2.5f : 1.0f);
            if (w < least) { least = w; worst = k; }
        }
        const int old = l[worst].fact;
        l[worst] = l.back(); l.pop_back();
        --m_facts[(size_t)old].heads;
        ++f.heads; ++f.ever;
        l.push_back(n);
        release(old);
    } else { l.push_back(n); ++f.heads; ++f.ever; }
    if (m_facts[(size_t)i].who == kSoulPlayer || (m_facts[(size_t)i].who == kSoulStranger && m_facts[(size_t)i].looks.any())) if (m_you.size() < 4096) m_you.push_back({ soul, i, n.sure, hands == 0 && from == kSoulNobody, from });
}

void SoulKnow::drop(int soul, int i) {
    std::vector<SoulBelief>& l = m_of[(size_t)soul];
    for (size_t k = 0; k < l.size(); ++k) if (l[k].fact == i) { l[k] = l.back(); l.pop_back(); --m_facts[(size_t)i].heads; release(i); return; }
}

void SoulKnow::see(int soul, int i, float sure) {
    if (!m_souls->is(soul) || !is(i)) return;
    std::vector<SoulBelief>& l = m_of[(size_t)soul];
    for (SoulBelief& b : l)
        if (root(b.fact) == root(i)) {
            if (b.fact == i) { b.sure = std::max(b.sure, saturate(sure)); b.hands = 0; b.from = kSoulNobody; return; }
            // They had been told something else, and now they see for themselves.
            const int was = b.fact;
            b.fact = i; b.sure = std::max(b.sure, saturate(sure)); b.hands = 0; b.from = kSoulNobody;
            ++m_facts[(size_t)i].heads; ++m_facts[(size_t)i].ever; --m_facts[(size_t)was].heads;
            release(was);
            return;
        }
    const SoulFact f = m_facts[(size_t)i];
    hold(soul, i, sure, kSoulNobody, 0, soulTaleInfo(f.tale).juicy * (0.5f + 0.6f * f.size));
    sinksIn(soul, m_of[(size_t)soul].back(), true);
}

bool SoulKnow::takeOfYou(OfYou& o) {
    while (!m_you.empty()) { o = m_you.back(); m_you.pop_back(); if (is(o.fact)) return true; }
    return false;
}

float SoulKnow::shuns(int soul, int place) const {
    float w = 0.0f;
    const double now = m_souls->now();
    for (const SoulBelief& b : m_of[(size_t)soul]) {
        const SoulFact& f = m_facts[(size_t)b.fact];
        const float days = (float)((now - f.at) / 24.0);
        if (f.place == place)
            switch (f.tale) {
            case SoulTale::Shut: w += days < 0.5f ? 0.9f * b.sure : 0.0f; break;
            case SoulTale::Sold: w += days < 0.35f ? 0.7f * b.sure : 0.0f; break;
            case SoulTale::GoodFood: w -= 0.6f * b.sure * std::exp2(-days / 8.0f); break;
            case SoulTale::BadFood: w += 0.8f * b.sure * std::exp2(-days / 8.0f); break;
            case SoulTale::Danger: case SoulTale::Fight: case SoulTale::Shot: case SoulTale::Killed: case SoulTale::Theft: case SoulTale::Threat: w += 1.1f * b.sure * f.size * std::exp2(-days / 2.0f); break;
            default: break;
            }
        else if (f.place >= 0 && f.size > 0.45f && (f.tale == SoulTale::Shot || f.tale == SoulTale::Killed || f.tale == SoulTale::Danger)) {
            const float d = m_souls->ground().metres(f.place, place);
            if (d < 160.0f) w += 0.8f * b.sure * f.size * (1.0f - d / 160.0f) * std::exp2(-days / 1.0f);
        }
    }
    return w;
}

// ---- in words, for the page ---------------------------------------------------------------------------------
std::string SoulKnow::line(int soul, const SoulBelief& b) const {
    const SoulFact& f = m_facts[(size_t)b.fact];
    auto who = [&](int i) { return i == soul ? std::string("oneself") : m_souls->is(i) ? m_souls->at(i).name() : i == kSoulPlayer ? std::string("the player") : i == kSoulStranger ? std::string("a stranger") : std::string("nobody"); };
    std::string o = std::string(soulTaleInfo(f.tale).key) + ": " + who(f.who);
    if (f.whom != kSoulNobody) o += ", " + who(f.whom);
    if (f.place >= 0) o += std::string(", at a ") + mindPlaceName(m_souls->ground().at(f.place).kind);
    char t[160];
    std::snprintf(t, sizeof t, ", size %.1f, %.0f h ago; %s%s, sure %.0f%%, told %d%s%s", f.size, m_souls->now() - f.at, b.hands ? "from " : b.from == kSoulNobody ? "seen" : "", b.hands ? who(b.from).c_str() : "", 100.0f * b.sure, (int)b.told, f.wrong ? ", not so" : "", f.wrong & SoulFact::Made ? " at all" : "");
    return o + t;
}

// ---- the frame ---------------------------------------------------------------------------------------------------
void SoulKnow::update() {
    if (!m_souls) return;
    lives();
    talks();
    onAir();
    // What nobody would tell any more is no longer known: a few heads a frame.
    const size_t many = m_of.size();
    for (int i = 0; i < 12 && many; ++i) {
        m_sweep = (m_sweep + 1) % many;
        std::vector<SoulBelief>& l = m_of[m_sweep];
        for (size_t k = 0; k < l.size();) {
            const SoulFact& f = m_facts[(size_t)l[k].fact];
            const float keeps = f.who == kSoulPlayer ? 0.015f : 0.05f;
            if (heat(l[k]) > keeps) { ++k; continue; }
            const int old = l[k].fact;
            l[k] = l.back(); l.pop_back();
            --m_facts[(size_t)old].heads;
            release(old);
        }
    }
}

// ---- the save ---------------------------------------------------------------------------------------------------------
std::string SoulKnow::save() const {
    std::string o = "know 1\n";
    char t[200];
    std::vector<int> at(m_facts.size(), -1);
    int n = 0;
    auto put = [&](int i, auto& self) -> int {
        if (at[(size_t)i] >= 0) return at[(size_t)i];
        const SoulFact& f = m_facts[(size_t)i];
        const int r = f.root == i ? -1 : self(f.root, self);
        std::snprintf(t, sizeof t, "f %d %d %d %d %d %.1f %.2f %.0f %d %d %d %d\n", (int)f.tale, r, f.who, f.whom, f.place, f.at, f.size, f.amount, (int)f.looks.coat, (int)f.looks.paint, (int)f.looks.armed, (int)f.wrong);
        o += t;
        return at[(size_t)i] = n++;
    };
    for (size_t s = 0; s < m_of.size(); ++s)
        for (const SoulBelief& b : m_of[s]) {
            const SoulFact& f = m_facts[(size_t)b.fact];
            const bool his = f.who == kSoulPlayer || (f.who == kSoulStranger && f.looks.any());
            if (!his && !(soulTaleInfo(f.tale).street && f.size > 0.5f && heat(b) > 0.2f)) continue;
            const int i = put(b.fact, put);
            std::snprintf(t, sizeof t, "b %d %d %.2f %d %d %d %.1f %.2f\n", (int)s, i, b.sure, b.from, (int)b.hands, (int)b.told, b.at, b.heat);
            o += t;
        }
    return o;
}

bool SoulKnow::load(const std::string& text, double shift) {
    std::istringstream in(text);
    std::string word, line_;
    int version = 0;
    if (!m_souls || !(in >> word >> version) || word != "know" || version != 1) return false;
    std::getline(in, line_);
    std::vector<int> at;
    while (std::getline(in, line_)) {
        std::istringstream l(line_);
        if (!(l >> word)) continue;
        if (word == "f") {
            int tale, r, coat, paint, armed, wrong;
            SoulFact f;
            if (!(l >> tale >> r >> f.who >> f.whom >> f.place >> f.at >> f.size >> f.amount >> coat >> paint >> armed >> wrong) || tale < 0 || tale >= kSoulTales || r >= (int)at.size() || f.place >= m_souls->ground().size() ||
                (f.who >= 0 && !m_souls->is(f.who)) || (f.whom >= 0 && !m_souls->is(f.whom)) || coat < -2 || coat > 11 || paint < -1 || paint > 7) { at.push_back(-1); continue; }
            f.tale = (SoulTale)tale; f.root = r < 0 ? -1 : at[(size_t)r]; f.size = saturate(f.size); f.looks.coat = (int8_t)coat; f.looks.paint = (int8_t)paint; f.looks.armed = armed != 0; f.wrong = (uint8_t)wrong;
            f.place = std::max(-1, f.place); f.at += shift;
            at.push_back(fresh(f));
        } else if (word == "b") {
            int s, i, from, hands, told; float sure, h; double when;
            if (!(l >> s >> i >> sure >> from >> hands >> told >> when >> h) || !m_souls->is(s) || i < 0 || i >= (int)at.size() || at[(size_t)i] < 0 || (from >= 0 && !m_souls->is(from))) continue;
            if (holds(s, root(at[(size_t)i]))) continue;
            hold(s, at[(size_t)i], sure, from, (uint8_t)std::max(0, std::min(hands, 200)), h);
            SoulBelief& b = m_of[(size_t)s].back();
            b.at = when + shift; b.told = (uint8_t)std::max(0, std::min(told, 200));
        }
    }
    m_you.clear();                                            // SoulYou has a save of its own
    for (int i : at) if (i >= 0) release(i);
    return true;
}

} // namespace pm
