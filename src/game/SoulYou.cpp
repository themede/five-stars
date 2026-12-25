#include "SoulYou.h"
#include "FolkBody.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>

namespace pm {
using folk::unit;
using folk::mix;

const SoulDeedInfo& soulDeedInfo(SoulDeed d) {
    static const SoulDeedInfo k[] = {
        //  what he did                        like    trust   thanks grudge fear   face
        { "ran into me",                      -0.05f, -0.03f, 0.00f, 0.08f, 0.02f, 0.10f },
        { "knocked me down",                  -0.25f, -0.20f, 0.00f, 0.40f, 0.20f, 0.30f },
        { "hit me",                           -0.45f, -0.40f, 0.00f, 0.70f, 0.45f, 0.50f },
        { "pointed a gun at me",              -0.50f, -0.50f, 0.00f, 0.50f, 0.80f, 0.55f },
        { "shot at me",                       -0.70f, -0.60f, 0.00f, 0.85f, 1.00f, 0.45f },
        { "robbed me",                        -0.60f, -0.70f, 0.00f, 0.90f, 0.55f, 0.55f },
        { "called me names",                  -0.20f, -0.08f, 0.00f, 0.25f, 0.04f, 0.25f },
        { "said good day",                     0.04f,  0.02f, 0.00f, 0.00f, 0.00f, 0.12f },
        { "had a kind word for me",            0.08f,  0.03f, 0.03f, 0.00f, 0.00f, 0.15f },
        { "helped me",                         0.30f,  0.25f, 0.45f, 0.00f, 0.00f, 0.45f },
        { "was good to somebody of mine",      0.22f,  0.18f, 0.35f, 0.00f, 0.00f, 0.10f },
        { "hurt somebody of mine",            -0.50f, -0.40f, 0.00f, 0.80f, 0.35f, 0.15f },
        { "paid what he owed",                 0.05f,  0.08f, 0.02f, 0.00f, 0.00f, 0.10f },
        { "would not take the change",         0.12f,  0.06f, 0.15f, 0.00f, 0.00f, 0.15f },
        { "gave me a present",                 0.22f,  0.10f, 0.35f, 0.00f, 0.00f, 0.25f },
        { "listened to me",                    0.12f,  0.10f, 0.06f, 0.00f, 0.00f, 0.25f },
        { "waited for me",                     0.06f,  0.05f, 0.05f, 0.00f, 0.00f, 0.08f },
        { "let me go first",                   0.05f,  0.03f, 0.04f, 0.00f, 0.00f, 0.06f },
        { "saved my life",                     0.70f,  0.60f, 1.00f, 0.00f, 0.00f, 0.80f },
        { "nearly ran me over",               -0.18f, -0.15f, 0.00f, 0.30f, 0.25f, 0.08f },
        { "drove through a puddle beside me", -0.10f, -0.04f, 0.00f, 0.18f, 0.02f, 0.03f },
        { "frightened me to death",           -0.15f, -0.18f, 0.00f, 0.12f, 0.35f, 0.15f },
        { "stared at me",                     -0.05f, -0.06f, 0.00f, 0.04f, 0.06f, 0.15f },
        { "brought me back what I had lost",   0.35f,  0.40f, 0.60f, 0.00f, 0.00f, 0.45f },
        { "cheated me",                       -0.35f, -0.55f, 0.00f, 0.60f, 0.00f, 0.35f },
        { "kept his word",                     0.18f,  0.30f, 0.15f, 0.00f, 0.00f, 0.15f },
        { "did not keep his word",            -0.15f, -0.35f, 0.00f, 0.25f, 0.00f, 0.10f },
    };
    static_assert(sizeof k / sizeof *k == (size_t)kSoulDeeds, "a row for each deed");
    return k[(int)d < kSoulDeeds ? (int)d : 0];
}

void SoulYou::init(Souls& souls, SoulKnow& know) { m_souls = &souls; m_know = &know; m_of.clear(); m_day = -1000; counts = Counts(); }

SoulFace& SoulYou::of(int soul) {
    const auto i = m_of.find(soul);
    if (i != m_of.end()) return i->second;
    SoulFace f;
    // Some think well of everybody until they learn better.
    const Soul& s = m_souls->at(soul);
    f.trust = clampf(0.12f + 0.25f * s.trait(PsyTrait::Kind) - 0.15f * s.trait(PsyTrait::Nervy) - (s.kind == PsyKind::Sceptic ? 0.1f : 0.0f), 0.02f, 0.5f);
    ++counts.faces;
    return m_of.emplace(soul, f).first->second;
}

void SoulYou::deed(int soul, SoulDeed d, float size, const SoulSeen* seen) {
    if (!m_souls || !m_souls->is(soul)) return;
    const Soul& s = m_souls->at(soul);
    const SoulDeedInfo& k = soulDeedInfo(d);
    SoulFace& f = of(soul);
    ++counts.deeds;
    auto to = [&](float& v, float by, float least) { v = clampf(v + by * (by > 0.0f ? 1.0f - v : 1.0f), least, 1.0f); };
    // The same slight weighs more with some than with others.
    const float thin = 0.6f + 0.5f * s.trait(PsyTrait::Hot) + 0.3f * s.trait(PsyTrait::Vain), soft = 0.6f + 0.7f * s.trait(PsyTrait::Kind);
    f.like = clampf(f.like + size * k.like * (k.like < 0.0f ? thin : 1.0f) * (1.0f - 0.5f * std::fabs(f.like)), -1.0f, 1.0f);
    f.trust = clampf(f.trust + size * k.trust, 0.0f, 1.0f);
    to(f.thanks, size * k.thanks * soft, 0.0f);
    to(f.grudge, size * k.grudge * thin * (1.0f - 0.5f * f.thanks), 0.0f);
    to(f.fear, size * k.fear * (0.6f + 0.8f * s.trait(PsyTrait::Nervy)) * (1.0f - 0.4f * s.trait(PsyTrait::Bold)), 0.0f);
    // Good deeds take something off the bill, and not all of it.
    if (k.thanks > 0.0f) f.grudge *= 1.0f - 0.55f * size * k.thanks;
    if (k.grudge > 0.2f) f.thanks *= 1.0f - 0.6f * size * k.grudge;
    if (!seen || !seen->hidden) f.face = std::min(1.0f, f.face + size * k.face * (1.0f - f.face));
    if (seen) { f.coat = (int8_t)seen->coat; f.paint = (int8_t)seen->paint; }
    if (f.day != (int16_t)m_souls->day()) { f.day = (int16_t)m_souls->day(); if (f.met < 255) ++f.met; }
    f.at = m_souls->now(); f.why = (int)d;
    static const SoulWhat kAs[] = { SoulWhat::Insulted, SoulWhat::Hurt, SoulWhat::Hurt, SoulWhat::Threatened, SoulWhat::Threatened, SoulWhat::Robbed, SoulWhat::Insulted, SoulWhat::Greeted, SoulWhat::Praised, SoulWhat::WasHelped, SoulWhat::HeardNews, SoulWhat::HeardNews,
        SoulWhat::Repaid, SoulWhat::GotGift, SoulWhat::GotGift, SoulWhat::Met, SoulWhat::Greeted, SoulWhat::Greeted, SoulWhat::WasHelped, SoulWhat::Threatened, SoulWhat::Wet, SoulWhat::Threatened, SoulWhat::Greeted, SoulWhat::WasHelped, SoulWhat::NotRepaid, SoulWhat::Met, SoulWhat::StoodUp };
    static_assert(sizeof kAs / sizeof *kAs == (size_t)kSoulDeeds, "how each is remembered");
    const float feel = clampf(k.like * 1.6f, -1.0f, 1.0f), weight = clampf(size * (0.15f + std::fabs(k.like) + 0.6f * (k.thanks + k.grudge + k.fear)), 0.1f, 1.0f);
    m_souls->happens(soul, kAs[(int)d], feel, weight, kSoulPlayer, s.place);
    m_souls->shake(soul, size * 0.8f * k.fear, size * 0.6f * k.grudge * thin);
}

void SoulYou::sees(int soul, const SoulSeen& seen, float away, float seconds) {
    if (!m_souls || !m_souls->is(soul) || away > 9.0f || seen.driving) return;
    // Nobody learns the faces of a crowd: only of those who come again, or stand there.
    const auto i = m_of.find(soul);
    if (i == m_of.end() && (away > 3.0f || seconds < 0.5f)) return;
    SoulFace& f = of(soul);
    if (!seen.hidden) f.face = std::min(1.0f, f.face + 0.006f * seconds * (1.0f - f.face) * (1.3f - away / 9.0f) * (0.5f + m_souls->at(soul).trait(PsyTrait::Curious)));
    f.coat = (int8_t)seen.coat;
    if (f.day != (int16_t)m_souls->day()) { f.day = (int16_t)m_souls->day(); if (f.met < 255) ++f.met; f.face = std::min(1.0f, f.face + 0.05f); }
}

SoulYou::Who SoulYou::knows(int soul, const SoulSeen& seen, float away, float light) const {
    Who w;
    if (!m_souls || !m_souls->is(soul)) return w;
    const Soul& s = m_souls->at(soul);
    const float eyes = light * saturate(1.15f - away / (s.old() ? 14.0f : 22.0f));
    if (eyes <= 0.0f) return w;
    const SoulFace* f = face(soul);
    if (f && !seen.hidden && !seen.driving) {
        const float sure = saturate(1.5f * f->face * eyes);
        // A face seen once is not known again for long.
        if (sure > 0.24f + 0.10f * unit(s.seed, 401)) { w.by = f->name ? SoulKnowsBy::Name : SoulKnowsBy::Face; w.sure = sure; return w; }
    }
    // By what they have heard, or seen from afar: the coat, the car.
    for (const SoulBelief& b : m_know->of(soul)) {
        const SoulFact& x = m_know->fact(b.fact);
        if ((x.who != kSoulPlayer && x.who != kSoulStranger) || !x.looks.any()) continue;
        const float fresh = std::exp2(-(float)(m_souls->now() - x.at) / 30.0f);
        const bool coat = !seen.driving && x.looks.coat >= 0 && x.looks.coat == seen.coat, car = seen.driving && x.looks.paint >= 0 && x.looks.paint == seen.paint;
        if (!coat && !car) continue;
        const float sure = b.sure * fresh * std::min(1.0f, eyes * 1.4f) * (0.45f + 0.4f * s.trait(PsyTrait::Curious) + 0.3f * s.trait(PsyTrait::Nervy)) * (seen.armed ? 1.4f : 1.0f) * (0.6f + 0.5f * x.size);
        if (sure > std::max(w.sure, 0.22f)) { w.by = car ? SoulKnowsBy::Car : SoulKnowsBy::Looks; w.sure = saturate(sure); w.fact = b.fact; }
    }
    return w;
}

SoulYou::Regard SoulYou::regard(int soul) const {
    Regard r;
    if (!m_souls || !m_souls->is(soul)) return r;
    const Soul& s = m_souls->at(soul);
    if (const SoulFace* f = face(soul)) { r.good = f->like + 0.45f * f->thanks - 0.55f * f->grudge; r.fear = f->fear; r.thanks = f->thanks; r.grudge = f->grudge; r.trust = f->trust; }
    float most = 0.05f;
    for (const SoulBelief& b : m_know->of(soul)) {
        const SoulFact& x = m_know->fact(b.fact);
        if (x.who != kSoulPlayer && x.who != kSoulStranger) continue;
        const float v = soulTaleInfo(x.tale).good * (0.4f + 0.6f * x.size) * b.sure * std::exp2(-(float)((m_souls->now() - x.at) / 24.0) / 9.0f) * (b.hands ? 0.7f : 1.0f);
        r.good += 0.6f * v;
        if (v < 0.0f) { r.fear = saturate(r.fear - 0.55f * v * (0.35f + s.trait(PsyTrait::Nervy)) * (1.0f - 0.6f * s.trait(PsyTrait::Bold))); r.trust = std::max(0.0f, r.trust + 0.3f * v); }
        // To one of theirs: that is not hearsay, that is a debt.
        if (m_souls->is(x.whom) && x.whom != soul) if (const SoulTie* t = m_souls->tie(soul, x.whom)) if (t->like > 0.2f) { if (v < 0.0f) r.grudge = saturate(r.grudge - 1.1f * v * t->like); else r.thanks = saturate(r.thanks + 0.8f * v * t->like); }
        if (std::fabs(v) > most) { most = std::fabs(v); r.fact = b.fact; }
    }
    r.good = clampf(r.good, -1.0f, 1.0f);
    return r;
}

void SoulYou::update() {
    if (!m_souls) return;
    SoulKnow::OfYou o;
    for (int n = 0; n < 64 && m_know->takeOfYou(o); ++n) {
        ++counts.heard;
        if (!o.seen) continue;
        // They were there. How well they saw his face is a matter for SoulWitness; that they saw him is not.
        const SoulFact& f = m_know->fact(o.fact);
        if (f.whom == o.soul) continue;                       // deed() has it
        SoulFace& k = of(o.soul);
        k.coat = f.looks.coat; k.at = m_souls->now();
    }
    if (m_souls->day() != m_day) { if (m_day > -1000) day(); m_day = m_souls->day(); }
}

void SoulYou::day() {
    for (auto i = m_of.begin(); i != m_of.end();) {
        SoulFace& f = i->second;
        const Soul& s = m_souls->at(i->first);
        const float hard = s.trait(PsyTrait::Stubborn), weeks = (float)(m_souls->day() - f.day) / 7.0f;
        f.fear *= 0.88f; f.thanks *= 0.985f; f.grudge *= 0.93f + 0.06f * hard;
        f.like *= 0.995f;
        // A face one has seen on ten days one does not forget in a month.
        if (weeks > 0.5f) f.face *= 0.90f + 0.09f * saturate((float)f.met / 8.0f);
        if (f.face < 0.04f && std::fabs(f.like) < 0.05f && f.thanks < 0.05f && f.grudge < 0.05f && f.fear < 0.05f && !f.name && f.debt == 0) i = m_of.erase(i); else ++i;
    }
}

float SoulYou::quarter(const Vec3& at, float radius) const {
    float sum = 0.0f, n = 0.0f;
    if (!m_souls) return 0.0f;
    m_souls->ground().around(MindPlace::House, at, radius, [&](int p) {
        for (int o : m_souls->here(p)) if (m_souls->homes()[(size_t)m_souls->at(o).home].place == p && m_souls->at(o).age > 8) { const Regard r = regard(o); sum += r.good; n += 1.0f; }
    });
    return n > 0.0f ? sum / n : 0.0f;
}

std::string SoulYou::save() const {
    std::string o = "you 1\n";
    std::vector<int> ids;
    for (const auto& k : m_of) ids.push_back(k.first);
    std::sort(ids.begin(), ids.end());
    char t[200];
    for (int i : ids) {
        const SoulFace& f = m_of.at(i);
        std::snprintf(t, sizeof t, "%d %.2f %.2f %.2f %.2f %.2f %.2f %d %d %d %d %d %.1f %d %d\n", i, f.face, f.like, f.trust, f.thanks, f.grudge, f.fear, (int)f.coat, (int)f.paint, (int)f.name, (int)f.met, (int)f.day, f.at, f.debt, f.why);
        o += t;
    }
    return o;
}

bool SoulYou::load(const std::string& text, double shift) {
    std::istringstream in(text);
    std::string word;
    int version = 0;
    if (!m_souls || !(in >> word >> version) || word != "you" || version != 1) return false;
    std::unordered_map<int, SoulFace> all;
    int i, coat, paint, name, met, day_, debt, why;
    SoulFace f;
    while (in >> i >> f.face >> f.like >> f.trust >> f.thanks >> f.grudge >> f.fear >> coat >> paint >> name >> met >> day_ >> f.at >> debt >> why) {
        if (!m_souls->is(i) || why < -1 || why >= kSoulDeeds) continue;
        for (float* v : { &f.face, &f.trust, &f.thanks, &f.grudge, &f.fear }) *v = saturate(*v);
        f.like = clampf(f.like, -1.0f, 1.0f);
        f.coat = (int8_t)coat; f.paint = (int8_t)paint; f.name = name != 0; f.met = (uint8_t)std::max(0, std::min(met, 255)); f.day = (int16_t)(day_ + (int)std::floor(shift / 24.0 + 0.5)); f.at += shift; f.debt = debt; f.why = why;
        all[i] = f;
    }
    m_of.swap(all);
    m_day = m_souls->day();
    return true;
}

} // namespace pm
