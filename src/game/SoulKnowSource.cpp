// Where news comes from: the lives of the souls, whoever stood by, the radio. See SoulKnow.h.
#include "FolkBody.h"
#include "SoulKnow.h"
#include <algorithm>
#include <cmath>

namespace pm {
using folk::mix;
using folk::unit;

// What has happened to anybody, as a tale about them.
void SoulKnow::lives() {
    const size_t now = m_souls->news();
    if (now - m_news > Souls::kNews) m_news = now - Souls::kNews;
    for (; m_news < now; ++m_news) {
        const Souls::News e = m_souls->news(m_news);
        if (!m_souls->is(e.soul)) continue;
        SoulTale t;
        int who = e.soul, whom = m_souls->is(e.who) ? e.who : kSoulNobody;
        float size = 0.25f + 0.5f * e.weight;
        bool twice = false;                                   // both sides remember it: once is enough
        switch (e.what) {
        case SoulWhat::Shut: t = SoulTale::Shut; who = kSoulNobody; size = 0.15f; break;
        case SoulWhat::Sold: t = SoulTale::Sold; who = kSoulNobody; size = 0.12f; break;
        case SoulWhat::GoodMeal: t = SoulTale::GoodFood; who = kSoulNobody; size = 0.3f; break;
        case SoulWhat::BadMeal: t = SoulTale::BadFood; who = kSoulNobody; size = 0.35f; break;
        case SoulWhat::StoodUp: t = SoulTale::StoodUp; who = whom; whom = e.soul; break;          // it is about whoever did not come
        case SoulWhat::Fired: t = SoulTale::Fired; break;
        case SoulWhat::Hired: t = SoulTale::Hired; break;
        case SoulWhat::Raise: t = SoulTale::Raise; break;
        case SoulWhat::Broke: if (m_souls->at(e.soul).money > 15.0f || m_souls->at(e.soul).age < 18 || unit(mix((uint32_t)e.soul, (uint32_t)(e.at / 72.0)), 5) > 0.3f || about(e.soul, e.soul)) continue; t = SoulTale::Broke; break;
        case SoulWhat::NotRepaid: t = SoulTale::Debt; who = whom; whom = e.soul; break;
        case SoulWhat::Quarrel: t = SoulTale::Quarrel; twice = true; break;
        case SoulWhat::MadeUp: t = SoulTale::MadeUp; twice = true; break;
        case SoulWhat::Kissed: t = SoulTale::Pair; twice = true; break;
        case SoulWhat::Parted: t = SoulTale::Parted; twice = true; break;
        case SoulWhat::Wed: t = SoulTale::Wed; twice = true; size = 0.8f; break;
        case SoulWhat::Moved: t = SoulTale::Moved; break;
        case SoulWhat::Ill: if (e.amount < 20.0f) continue; t = SoulTale::Ill; size = clampf(e.amount / 90.0f, 0.2f, 0.8f); break;
        case SoulWhat::Birthday: t = SoulTale::Birthday; break;
        case SoulWhat::Party: t = SoulTale::Party; break;
        case SoulWhat::Lent: case SoulWhat::Gift: t = SoulTale::Kind; who = e.soul; size = 0.3f; if (e.what == SoulWhat::Gift && unit(mix((uint32_t)e.soul, (uint32_t)m_news), 3) < 0.6f) continue; break;
        case SoulWhat::Robbed: t = SoulTale::Theft; who = kSoulStranger; whom = e.soul; break;
        default: continue;
        }
        if (who == kSoulNobody && e.place < 0) continue;
        if (twice && whom >= 0 && e.soul > whom) continue;
        // A bad dinner there yesterday and one today are one thing that is said of the place.
        int f = -1;
        int* said = who == kSoulNobody && t >= SoulTale::Shut && t <= SoulTale::BadFood ? &m_said[(int)t - (int)SoulTale::Shut][(size_t)e.place] : nullptr;
        if (said && is(*said) && m_facts[(size_t)*said].tale == t && m_facts[(size_t)*said].place == e.place && m_facts[(size_t)*said].root == *said) { f = *said; m_facts[(size_t)f].at = m_souls->now(); }
        else { f = fact(t, who, whom, e.place, size, e.amount); if (said) *said = f; }
        see(e.soul, f, 1.0f);
        if (whom >= 0 && whom != e.soul) see(whom, f, 1.0f);
        if (who >= 0 && who != e.soul && who != whom) see(who, f, 1.0f);
        // Under the same roof nothing is a secret, and whoever sits at the next table has ears.
        const Soul& s = m_souls->at(e.soul);
        if (t == SoulTale::Ill || t == SoulTale::Moved || t == SoulTale::Wed || t == SoulTale::Birthday || t == SoulTale::Fired)
            for (int o : m_souls->homes()[(size_t)s.home].who) if (o != e.soul && m_souls->at(o).age > 4) see(o, f, 0.95f);
        if ((t == SoulTale::Quarrel || t == SoulTale::Party || t == SoulTale::Theft) && s.place >= 0 && !s.going) {
            const std::vector<int>& l = m_souls->here(s.place);
            const int many = std::min((int)l.size(), 6);
            for (int k = 0; k < many; ++k) {
                const int o = l[(size_t)((mix((uint32_t)f, 9u) + (uint32_t)k) % (uint32_t)l.size())];
                if (o != e.soul && o != whom && m_souls->at(o).age > 5 && m_souls->at(o).trait(PsyTrait::Curious) > 0.35f) see(o, f, 0.85f);
            }
        }
        release(f);
    }
}

void SoulKnow::talks() {
    const size_t now = m_souls->talked();
    if (now - m_talked > Souls::kTalked) m_talked = now - Souls::kTalked;
    for (; m_talked < now; ++m_talked) { const Souls::Talked t = m_souls->talked(m_talked); if (!t.quarrel) chat(t.a, t.b, t.hours, t.warmth); }
}

void SoulKnow::broadcast(int f, float share, float sure) {
    if (!is(f)) return;
    m_air.push_back({ f, share * (float)m_of.size(), sure });
}

// Not all at once: some have it from the morning paper and some from the set in the bar.
void SoulKnow::onAir() {
    for (size_t i = 0; i < m_air.size();) {
        Air& a = m_air[i];
        for (int k = 0; k < 6 && a.left > 0.0f; ++k, a.left -= 1.0f) {
            const int o = (int)(roll() * 0.9999f * (float)m_of.size());
            const Soul& s = m_souls->at(o);
            const SoulStep* t = s.plan.now();
            if (s.age < 9 || (t && t->what == SoulDo::Sleep) || holds(o, root(a.fact))) continue;
            const SoulFact& f = m_facts[(size_t)a.fact];
            hold(o, a.fact, a.sure * (s.kind == PsyKind::Sceptic ? 0.7f : 1.0f), kSoulNobody, 1, soulTaleInfo(f.tale).juicy * (0.3f + 0.6f * f.size));
            sinksIn(o, m_of[(size_t)o].back(), true);
        }
        if (a.left > 0.0f) { ++i; continue; }
        const int f = a.fact;
        a = m_air.back(); m_air.pop_back();
        release(f);
    }
}

} // namespace pm
