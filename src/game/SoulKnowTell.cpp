// Who tells whom what, and what becomes of it on the way. See SoulKnow.h.
#include "FolkBody.h"
#include "SoulKnow.h"
#include <algorithm>
#include <cmath>

namespace pm {
using folk::mix;
using folk::unit;

// How much a wants to tell b just that.
float SoulKnow::interest(int a, int b, const SoulBelief& k) const {
    const Soul &s = m_souls->at(a), &o = m_souls->at(b);
    const SoulFact& f = m_facts[(size_t)k.fact];
    const SoulTaleInfo& i = soulTaleInfo(f.tale);
    if (k.from == b) return 0.0f;                             // they have it from him
    // Nobody is told what is said of him; unless by a friend, and then as a warning.
    const SoulTie* t = m_souls->tie(a, b);
    const float close = t ? t->close : 0.0f, trust = t ? t->trust : 0.15f, like = t ? t->like : 0.0f;
    if (f.who == b || f.whom == b) return i.good < -0.2f && f.who == b && k.hands > 0 && like > 0.45f && trust > 0.4f ? 0.5f * close * s.trait(PsyTrait::Honest) : 0.0f;
    float w = heat(k);
    if (f.who == a || f.whom == a) {
        // One's own affairs: the good ones gladly, the others to those one trusts.
        const bool shame = f.tale == SoulTale::Fired || f.tale == SoulTale::Broke || f.tale == SoulTale::Debt || f.tale == SoulTale::Parted || f.tale == SoulTale::Crook || f.tale == SoulTale::Affair || f.tale == SoulTale::Drinks;
        w *= shame ? 1.3f * saturate(2.0f * trust - 0.5f) * (0.4f + close) : 0.9f;
    } else {
        // Is it anybody they know? Of strangers one tells only what concerns the street.
        const bool known = m_souls->is(f.who) && (m_souls->tie(b, f.who) || m_souls->at(f.who).home == o.home || (o.firm >= 0 && m_souls->at(f.who).firm == o.firm));
        if (m_souls->is(f.who)) {
            w *= known ? 1.35f : i.street ? 0.8f : 0.25f;
            // Of one's own family one speaks no evil; of those one cannot stand, gladly.
            if (const SoulTie* u = m_souls->tie(a, f.who)) w *= clampf(1.0f - (i.good < 0.0f ? 0.9f : -0.5f) * u->like * (0.5f + 0.5f * u->close), 0.05f, 1.8f);
        }
    }
    // What concerns places is said where it is of use.
    if (f.place >= 0 && (f.tale >= SoulTale::Shut && f.tale <= SoulTale::Danger)) w *= m_souls->ground().metres(f.place, m_souls->homes()[(size_t)o.home].place) < 700.0f ? 1.5f : 0.4f;
    if (o.child() && (f.tale == SoulTale::Affair || f.tale == SoulTale::Drinks)) w *= 0.1f;
    if (o.child() != s.child()) w *= 0.7f;
    w *= 0.35f + 0.9f * s.trait(PsyTrait::Sociable) * (1.0f - 0.4f * s.trait(PsyTrait::Honest)) + (s.kind == PsyKind::Gossip || s.kind == PsyKind::Busybody ? 0.7f : 0.0f) - (s.kind == PsyKind::Shy ? 0.2f : 0.0f);
    // What one hardly believes oneself is said more seldom by the honest.
    w *= lerpf(1.0f, k.sure, 0.3f + 0.7f * s.trait(PsyTrait::Honest));
    return w;
}

int SoulKnow::choice(int a, int b, uint64_t not_) const {
    if (!m_souls->is(a) || !m_souls->is(b)) return -1;
    int best = -1;
    float most = 0.05f;
    const std::vector<SoulBelief>& l = m_of[(size_t)a];
    for (size_t i = 0; i < l.size(); ++i) { if (not_ >> (int)m_facts[(size_t)l[i].fact].tale & 1u) continue; const float w = interest(a, b, l[i]); if (w > most) { most = w; best = (int)i; } }
    return best;
}

// Somebody with the same first name, a brother, the one at the next desk: of a sex and an age.
int SoulKnow::mistakes(int who, int teller, uint32_t n) const {
    if (!m_souls->is(who)) return kSoulNobody;
    const Soul &s = m_souls->at(who), &t = m_souls->at(teller);
    int best = kSoulNobody;
    float most = 0.0f;
    auto look = [&](int o) {
        if (o == who || o == teller || !m_souls->is(o)) return;
        const Soul& c = m_souls->at(o);
        if (c.woman != s.woman || c.child() != s.child()) return;
        const float w = (c.first == s.first ? 2.0f : 0.0f) + (c.last == s.last ? 0.8f : 0.0f) + (c.firm >= 0 && c.firm == s.firm ? 0.6f : 0.0f) + 0.5f * (1.0f - std::min(1.0f, std::fabs((float)c.age - (float)s.age) / 20.0f)) + 0.5f * unit(n, (uint32_t)o);
        if (w > most) { most = w; best = o; }
    };
    for (const SoulTie& k : s.ties) look(k.who);
    for (const SoulTie& k : t.ties) look(k.who);
    return best;
}

// The same thing as it is said the next time. Mostly it is the same thing.
int SoulKnow::bend(int i, int teller, int hearer, const SoulBelief& b) {
    const Soul &s = m_souls->at(teller), &o = m_souls->at(hearer);
    const float colour = 0.5f * s.trait(PsyTrait::Playful) + 0.5f * s.trait(PsyTrait::Vain) + (s.kind == PsyKind::Gossip || s.kind == PsyKind::Prankster ? 0.4f : 0.0f);
    const float hazy = 1.0f - b.sure, stale = saturate((float)((m_souls->now() - b.at) / 24.0) / 6.0f);
    const float p = (b.hands ? 0.09f : 0.04f) + 0.16f * hazy + 0.08f * stale + 0.10f * colour - 0.08f * s.trait(PsyTrait::Honest) + (o.trait(PsyTrait::Hurried) > 0.7f ? 0.03f : 0.0f);
    if (roll() > p) return i;
    const SoulFact& was = m_facts[(size_t)i];
    SoulFact f = was;
    f.out = i; f.root = was.root; f.heads = f.ever = f.branches = 0;
    const uint32_t n = mix((uint32_t)i, (uint32_t)(teller * 131 + hearer));
    const SoulTaleInfo& k = soulTaleInfo(f.tale);
    const bool small = f.tale >= SoulTale::Shut && f.tale <= SoulTale::BadFood;
    const float r = small ? 0.7f + 0.3f * roll() : roll();
    if (r < 0.30f + 0.25f * colour && f.size < 0.97f) {
        // It makes a better story so.
        f.size = std::min(1.0f, f.size + 0.12f + 0.25f * roll()); f.wrong |= SoulFact::Size;
        if (f.amount > 1.0f) f.amount = std::floor(f.amount * (1.3f + 1.2f * roll()) / 10.0f + 0.5f) * 10.0f;
        // Beyond a point it is another story.
        if (k.worse != f.tale && f.size > 0.72f && roll() < 0.45f) { f.tale = k.worse; f.wrong |= SoulFact::Tale_; f.size = 0.55f; }
    } else if (r < 0.68f && m_souls->is(f.who)) {
        const int x = f.whom >= 0 && roll() < 0.4f ? mistakes(f.whom, teller, n) : kSoulNobody, y = x < 0 ? mistakes(f.who, teller, n) : kSoulNobody;
        if (x >= 0 && x != f.who) { f.whom = x; f.wrong |= SoulFact::Whom; }
        else if (y >= 0 && y != f.whom) { f.who = y; f.wrong |= SoulFact::Who; }
        else return i;
    } else if (r < 0.84f && f.place >= 0) {
        const SoulSpot& at = m_souls->ground().at(f.place);
        SoulGround::Ask q;
        q.kind = at.kind; q.shop = at.shop; q.from = at.at; q.least = 8.0f; q.most = 420.0f; q.n = n;
        const int c = m_souls->ground().pick(q);
        if (c < 0 || c == f.place) return i;
        f.place = c; f.wrong |= SoulFact::Place;
    } else if (f.looks.any()) {
        // A red coat was blue, or it was no coat at all.
        if (f.looks.coat > -2 && roll() < 0.6f) f.looks.coat = (int8_t)(roll() < 0.3f ? -2 : (int)(11.99f * roll()));
        else if (f.looks.paint >= 0) f.looks.paint = (int8_t)(7.99f * roll());
        else f.looks.armed = true;
        f.wrong |= SoulFact::Looks;
    } else return i;
    ++counts.bent;
    return fresh(f);
}

// There is nothing in it. But he had it coming.
int SoulKnow::makeUp(int teller, int about) {
    static const SoulTale kAny[] = { SoulTale::Crook, SoulTale::Drinks, SoulTale::Affair, SoulTale::Debt, SoulTale::Drinks };
    SoulFact f;
    f.tale = kAny[(int)(4.99f * roll())]; f.who = about; f.at = m_souls->now() - 24.0 * roll(); f.size = 0.3f + 0.4f * roll(); f.wrong = SoulFact::Made;
    if (f.tale == SoulTale::Debt) f.amount = 100.0f * std::floor(2.0f + 20.0f * roll());
    if (f.tale == SoulTale::Affair) {
        for (const SoulTie& t : m_souls->at(about).ties) if (m_souls->is(t.who) && m_souls->at(t.who).age > 17 && !soulFamily(t.kin) && t.kin != SoulKin::Sweetheart && t.who != teller) { f.whom = t.who; if (roll() < 0.4f) break; }
        if (f.whom < 0 || m_souls->at(about).age < 18) f.tale = SoulTale::Drinks, f.whom = kSoulNobody;
    }
    ++counts.made;
    return fresh(f);
}

SoulKnow::Told SoulKnow::tell(int a, int b, int k) {
    Told out;
    if (!m_souls->is(a) || !m_souls->is(b) || a == b || k < 0 || k >= (int)m_of[(size_t)a].size()) return out;
    const SoulBelief had = m_of[(size_t)a][(size_t)k];
    { SoulBelief& mine = m_of[(size_t)a][(size_t)k]; if (mine.told < 200) ++mine.told; }
    ++counts.told;
    const int i = bend(had.fact, a, b, had);
    const SoulFact f = m_facts[(size_t)i];
    out.fact = i;
    const Soul &s = m_souls->at(a), &o = m_souls->at(b);
    const SoulTie* t = m_souls->tie(b, a);
    // How far they take his word for it.
    float ear = 0.42f + 0.5f * (t ? t->trust : 0.2f) + 0.12f * (t ? t->like : 0.0f) + 0.10f * (s.trait(PsyTrait::Honest) - 0.5f) - (s.kind == PsyKind::Gossip ? 0.08f : 0.0f) - (o.kind == PsyKind::Sceptic ? 0.25f : 0.0f) + (o.kind == PsyKind::WideEyed || o.child() ? 0.15f : 0.0f);
    // Of somebody one knows well one does not believe everything.
    if (const SoulTie* u = m_souls->is(f.who) ? m_souls->tie(b, f.who) : nullptr) ear -= 0.35f * u->like * u->close * (valence(f) < 0.0f ? 1.0f : -0.4f);
    const float sure = saturate(had.sure * clampf(ear, 0.05f, 0.97f) + (f.size < 0.4f ? 0.05f : 0.0f));
    out.sure = sure;
    std::vector<SoulBelief>& l = m_of[(size_t)b];
    auto unused = [&] { if (i != had.fact) release(i); };
    // Oneself knows best what one has done.
    if (f.who == b && (f.wrong & (SoulFact::Made | SoulFact::Who | SoulFact::Tale_))) {
        ++counts.corrected; out.corrected = true;
        // And it is not forgotten who goes round saying so; nor who has said that one does.
        m_souls->happens(b, SoulWhat::Insulted, -0.5f, 0.5f, had.from >= 0 && had.from != b ? had.from : a);
        if (had.from >= 0 && had.from != b) m_souls->feels(b, had.from, -0.10f, -0.15f, 0.30f, true); else m_souls->feels(b, a, -0.10f, -0.10f, 0.25f);
        if (roll() < 0.75f + 0.2f * (t ? t->trust : 0.0f)) { drop(a, had.fact); ++counts.cleared; } else if (SoulBelief* m = [&]() -> SoulBelief* { for (SoulBelief& x : m_of[(size_t)a]) if (x.fact == had.fact) return &x; return nullptr; }()) m->sure *= 0.5f;
        if (i != had.fact && is(i)) release(i);
        return out;
    }
    for (SoulBelief& x : l) {
        if (root(x.fact) != root(i)) continue;
        if (x.fact == i) { x.sure = saturate(1.0f - (1.0f - x.sure) * (1.0f - 0.6f * sure)); return out; }     // two say so: there must be something in it
        const bool saw = x.hands == 0 && x.from == kSoulNobody;
        if (saw || x.sure > sure + 0.1f) {
            // No, it was like this.
            out.corrected = saw; out.doubted = !saw;
            ++(saw ? counts.corrected : counts.doubted);
            if (saw && had.hands > 0) {
                const SoulBelief right = x;
                for (SoulBelief& y : m_of[(size_t)a]) if (y.fact == had.fact && right.fact != had.fact) { ++m_facts[(size_t)right.fact].heads; ++m_facts[(size_t)right.fact].ever; y.fact = right.fact; y.sure = std::max(y.sure, 0.8f * right.sure); y.from = b; y.hands = 1; --m_facts[(size_t)had.fact].heads; release(had.fact); break; }
            } else x.sure *= 0.92f;
            if (i != had.fact && is(i)) release(i);
            return out;
        }
        const int was = x.fact;
        x.fact = i; x.sure = sure; x.from = a; x.hands = (uint8_t)std::min(200, had.hands + 1); x.at = m_souls->now();
        ++m_facts[(size_t)i].heads; ++m_facts[(size_t)i].ever; --m_facts[(size_t)was].heads;
        release(was);
        out.news = true;
        return out;
    }
    if (sure < 0.12f) { ++counts.doubted; out.doubted = true; unused(); return out; }
    // Whoever was there tells it to everybody; whoever has it from somebody's cousin, to hardly anybody.
    hold(b, i, sure, a, (uint8_t)std::min(200, had.hands + 1), soulTaleInfo(f.tale).juicy * (0.35f + 0.6f * f.size) * (0.5f + 0.5f * sure) * std::pow(0.80f, (float)std::min<int>(had.hands, 8)));
    ++counts.news; out.news = true;
    sinksIn(b, m_of[(size_t)b].back(), true);
    return out;
}

void SoulKnow::chat(int a, int b, float hours, float warmth) {
    if (!m_souls->is(a) || !m_souls->is(b)) return;
    // A word in passing carries one thing; an evening three or four each way.
    const int most = hours < 0.06f ? 1 : hours < 0.5f ? 2 : 4;
    for (int n = 0; n < most; ++n) {
        const bool first = ((n + (int)(m_rng & 1u)) & 1) == 0;
        const int x = first ? a : b, y = first ? b : a;
        const int k = choice(x, y);
        if (k >= 0) { tell(x, y, k); continue; }
        // Nothing to tell. There are those who then think of something.
        const Soul& s = m_souls->at(x);
        if (warmth < 0.0f || s.age < 15 || roll() > 0.05f * (1.2f - s.trait(PsyTrait::Honest)) * (s.kind == PsyKind::Gossip ? 4.0f : 1.0f)) continue;
        for (const SoulTie& t : s.ties)
            if (t.like < -0.35f && m_souls->is(t.who) && t.who != y && m_souls->tie(y, t.who)) {
                hold(x, makeUp(x, t.who), 0.5f, kSoulNobody, 1, 0.7f);
                tell(x, y, (int)m_of[(size_t)x].size() - 1);
                break;
            }
    }
}

} // namespace pm
