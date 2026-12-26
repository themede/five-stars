// What it does to somebody to believe a thing: of a friend, of a lover, of the baker, of the
// corner where it happened. See SoulKnow.h.
#include "SoulKnow.h"
#include <algorithm>
#include <cmath>

namespace pm {

void SoulKnow::sinksIn(int soul, const SoulBelief& b, bool news) {
    if (!news) return;
    const SoulFact f = m_facts[(size_t)b.fact];
    const Soul& s = m_souls->at(soul);
    const float sure = b.sure, good = valence(f);
    const bool told = b.hands > 0;
    auto wish = [&](SoulAim a, int who, int place, float hours, float keen) { ++counts.wishes; m_souls->wish(soul, a, who, place, hours, keen); };

    // ---- of somebody they know ----
    if (m_souls->is(f.who) && f.who != soul) {
        const SoulTie* t = m_souls->tie(soul, f.who);
        // A friend is given the benefit of the doubt; a stranger's name is only a name.
        if (t && told) {
            const float mine = good * sure * (0.10f + 0.10f * s.trait(PsyTrait::Honest)) * (1.0f - 0.6f * t->close);
            m_souls->feels(soul, f.who, mine, f.tale == SoulTale::Crook || f.tale == SoulTale::Debt || f.tale == SoulTale::Affair ? -0.12f * sure : f.tale == SoulTale::Kind ? 0.06f * sure : 0.0f, 0.0f);
        }
        const float like = t ? t->like : 0.0f, close = t ? t->close : 0.0f;
        const bool heart = t && (t->kin == SoulKin::Spouse || t->kin == SoulKin::Sweetheart);
        // His name, and somebody else's, in one sentence.
        if (heart && f.whom != soul && (f.tale == SoulTale::Affair || f.tale == SoulTale::Pair) && sure > 0.2f) {
            ++counts.jealous;
            m_souls->feels(soul, f.who, -0.22f * sure, -0.30f * sure, 0.60f * sure);
            if (m_souls->is(f.whom)) m_souls->feels(soul, f.whom, -0.40f * sure, -0.2f * sure, 0.4f * sure, true);
            m_souls->shake(soul, 0.0f, 0.5f * sure * (0.4f + s.trait(PsyTrait::Hot)));
            m_souls->happens(soul, SoulWhat::HeardNews, -0.8f, 0.8f, f.who);
            wish(SoulAim::Tell, f.who, -1, 8.0f, 1.2f);                 // it is going to be talked about
            return;
        }
        if (like > 0.35f && close > 0.3f && s.age > 12) {
            if (f.tale == SoulTale::Ill && f.size > 0.35f) wish(SoulAim::Visit, f.who, -1, 30.0f, 0.8f);
            else if (f.tale == SoulTale::Birthday && s.money > 60.0f && close > 0.5f) wish(SoulAim::Present, f.who, -1, 8.0f, 0.7f);
            else if ((f.tale == SoulTale::Fired || f.tale == SoulTale::Parted) && s.trait(PsyTrait::Kind) > 0.45f) wish(SoulAim::Visit, f.who, -1, 40.0f, 0.7f);
            else if (f.tale == SoulTale::Hurt || f.tale == SoulTale::Killed) { m_souls->shake(soul, 0.2f * sure, 0.0f); wish(SoulAim::Visit, f.who, -1, 20.0f, 1.0f); }
        }
    }
    if (m_souls->is(f.whom) && f.whom != soul && soulTaleInfo(f.tale).street) {
        // To one of theirs.
        const SoulTie* t = m_souls->tie(soul, f.whom);
        if (t && t->like > 0.4f) { m_souls->shake(soul, 0.25f * f.size * sure, 0.30f * f.size * sure); if (s.age > 12) wish(SoulAim::Visit, f.whom, -1, 24.0f, 1.1f); }
    }

    // ---- of a place ----
    if (f.place >= 0) {
        const int firm = m_souls->firmAt(f.place);
        if (firm >= 0) {
            if (f.tale == SoulTale::GoodFood) m_souls->spoken(firm, 0.0025f * sure);
            else if (f.tale == SoulTale::BadFood) m_souls->spoken(firm, -0.0045f * sure);
            else if (f.tale == SoulTale::Shut && told) m_souls->spoken(firm, -0.0006f);
        }
        // Something to see? Some go and look, and some stay at home.
        const float home = m_souls->ground().metres(f.place, s.place >= 0 ? s.place : m_souls->homes()[(size_t)s.home].place);
        const double age = m_souls->now() - f.at;
        const bool sight = f.tale == SoulTale::Fire || f.tale == SoulTale::Event || (f.tale == SoulTale::Crash && f.size > 0.4f) || f.tale == SoulTale::Rescue || f.tale == SoulTale::Arrest;
        if (sight && age < 1.5 && home < 420.0f && s.age > 9 && s.trait(PsyTrait::Curious) * (f.tale == SoulTale::Event ? 1.1f : 0.8f) > 0.45f) wish(SoulAim::Gather, kSoulNobody, f.place, 1.0f, 1.3f);
    }

    // ---- of the street at large ----
    if (soulTaleInfo(f.tale).street && good < 0.0f && f.who != soul) {
        const float near_ = f.place < 0 ? 0.3f : saturate(1.2f - m_souls->ground().metres(f.place, m_souls->homes()[(size_t)s.home].place) / 900.0f);
        const float fear = -good * sure * near_ * (0.10f + 0.35f * s.trait(PsyTrait::Nervy)) * (1.0f - 0.6f * s.trait(PsyTrait::Bold)) * (told ? 0.5f : 1.0f);
        const float anger = -good * sure * near_ * 0.12f * (0.3f + s.trait(PsyTrait::Hot));
        if (fear + anger > 0.02f) m_souls->shake(soul, fear, anger);
        // The children are called in; whoever has little ones thinks of them first.
        if (f.size > 0.6f && near_ > 0.6f && s.age > 24 && good < -0.5f)
            for (int o : m_souls->homes()[(size_t)s.home].who) if (m_souls->at(o).age > 5 && m_souls->at(o).age < 13 && !m_souls->at(o).going && m_souls->at(o).with < 0) { m_souls->wish(o, SoulAim::Hide, soul, -1, 2.0f, 1.0f); ++counts.wishes; }
    }
}

} // namespace pm
