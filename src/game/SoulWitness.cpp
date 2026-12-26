#include "SoulWitness.h"
#include "FolkBody.h"
#include "../world/LandHeight.h"
#include <algorithm>
#include <cmath>

namespace pm {
using folk::mix;
using folk::unit;

const char* soulSilentWhy(SoulSight::Why w) {
    static const char* const k[] = { "nothing", "is afraid of him", "thinks well of him", "thinks that somebody else has rung", "did not see enough", "has no liking for the police", "has no time for it", "is a child" };
    return k[(int)w & 7];
}

void SoulWitness::init(Souls& souls, SoulKnow& know, SoulYou& you, uint32_t seed) { m_souls = &souls; m_know = &know; m_you = &you; m_rng = seed | 1u; m_all.clear(); m_out.clear(); counts = Counts(); }

SoulSight* SoulWitness::find(int soul, int deed, double within) {
    for (size_t i = m_all.size(); i-- > 0;) if (m_all[i].soul == soul && (deed < 0 || m_all[i].deed == deed) && m_souls->now() - m_all[i].at < within) return &m_all[i];
    return nullptr;
}
const SoulSight* SoulWitness::of(int soul, int deed, double within) const { return const_cast<SoulWitness*>(this)->find(soul, deed, within); }

// Coats that are taken for one another, and paints: by how dark they are, not by the number.
static int likeCoat(int c, uint32_t n) { static const int8_t k[12][2] = { { 1, 7 }, { 0, 5 }, { 3, 9 }, { 2, 8 }, { 6, 10 }, { 1, 11 }, { 4, 10 }, { 0, 11 }, { 3, 9 }, { 2, 8 }, { 4, 6 }, { 5, 7 } }; return c >= 0 && c < 12 ? k[c][n & 1u] : -2; }

int SoulWitness::sight(int soul, int fact, int deed, int grade, float heard, const SoulStand& st, const Vec3& where, const Vec3& him, const SoulSeen& as, const SoulLight& l) {
    if (!m_souls || !m_souls->is(soul)) return -1;
    const Soul& s = m_souls->at(soul);
    const float away = lengthXZ(him - st.pos), ear = lengthXZ(where - st.pos);
    const Vec3 to = him - st.pos;
    const float off = std::fabs(wrapPi(std::atan2(to.x, to.z) - st.yaw));
    SoulSight w;
    w.soul = soul; w.fact = fact; w.deed = deed; w.where = where; w.stood = st.pos; w.away = away; w.at = m_souls->now();
    // Behind their back they see it only when it was loud enough to make them turn, and then late.
    const float turn = off < 1.3f ? 1.0f : heard > ear * 1.5f ? 0.65f : off < 2.0f ? 0.35f : 0.0f;
    float q = turn * saturate(1.12f - away / 48.0f) * clampf(l.light, 0.0f, 1.0f) * (1.0f - 0.35f * l.rain) * (1.0f - 0.6f * l.fog);
    q *= 0.72f + 0.45f * s.trait(PsyTrait::Curious) - (st.busy ? 0.25f : 0.0f) - (s.old() ? 0.12f : 0.0f) - (s.child() ? 0.10f : 0.0f) - 0.18f * s.trait(PsyTrait::Nervy) * (float)(grade > 2);
    if (!st.clear) q = 0.0f;
    q = saturate(q);
    if (q > 0.10f) {
        w.saw = true; w.sure = q;
        const uint32_t n = mix(s.seed, (uint32_t)(m_souls->now() * 100.0));
        if (as.driving) {
            const float r = roll();
            w.looks.paint = (int8_t)(r < 0.35f + 0.75f * q ? as.paint : r < 0.92f ? (as.paint + 1 + (int)(n % 7u)) % 8 : -1);
            w.plate = q > 0.62f && away < 16.0f && roll() < 0.30f + 0.5f * s.trait(PsyTrait::Patient);
            w.wrong = w.looks.paint >= 0 && w.looks.paint != as.paint;
        } else {
            const float r = roll();
            w.looks.coat = (int8_t)(as.coat < 0 ? -1 : r < 0.30f + 0.85f * q ? as.coat : r < 0.90f ? likeCoat(as.coat, n) : -2);
            w.wrong = w.looks.coat >= 0 && w.looks.coat != as.coat;
            w.face = !as.hidden && away < 9.0f && q > 0.45f;
            w.looks.armed = as.armed ? roll() < 0.4f + 0.6f * q : grade > 3 && roll() < 0.10f * s.trait(PsyTrait::Nervy);        // there are those who always see a gun
        }
    } else if (ear < heard && grade > 1) { w.sure = 0.25f + 0.35f * saturate(1.0f - ear / heard); w.where = where + Vec3(16.0f * (roll() - 0.5f), 0, 16.0f * (roll() - 0.5f)); w.where.y += Land::streetAt(w.where.x, w.where.z) - Land::streetAt(where.x, where.z); ++counts.heard; }
    else return -1;
    ++counts.sights; counts.wrong += w.wrong;
    // What they have seen they believe, in their own version of it.
    if (m_know->is(fact)) m_know->see(soul, fact, w.sure);
    if (w.face) { const SoulFace* f = m_you->face(soul); if (!f || f->face < 0.8f) { SoulSeen seen = as; m_you->sees(soul, seen, std::min(away, 2.9f), 12.0f + 30.0f * q); } }
    if (m_all.size() >= 256) m_all.erase(m_all.begin(), m_all.begin() + 64);
    m_all.push_back(w);
    return (int)m_all.size() - 1;
}

float SoulWitness::wants(const SoulSight& w, int grade, int others, bool asked, SoulSight::Why& why) const {
    const Soul& s = m_souls->at(w.soul);
    const SoulYou::Regard r = m_you->regard(w.soul);
    why = SoulSight::None;
    if (s.age < 9 && !asked) { why = SoulSight::Child; return 0.0f; }
    float yes = 0.06f + 0.11f * (float)grade + 0.35f * s.trait(PsyTrait::Honest) + 0.20f * s.trait(PsyTrait::Kind) * (float)(grade > 2) + 0.12f * s.trait(PsyTrait::Bold) + (s.kind == PsyKind::Busybody ? 0.35f : 0.0f) + (s.kind == PsyKind::Sleuth ? 0.3f : 0.0f);
    // What pulls the other way; the strongest of it is what he would name.
    struct Pull { SoulSight::Why why; float w; } p[] = {
        // What he did just now frightens as much as what they know of him; but not from across the river.
        { SoulSight::Afraid, 0.75f * r.fear + 0.10f * (float)grade * s.trait(PsyTrait::Nervy) * saturate(1.3f - w.away / 25.0f) },
        { SoulSight::Fond, 1.1f * r.thanks + 0.5f * std::max(0.0f, r.good) },
        { SoulSight::Others, asked ? 0.0f : 0.05f * (float)std::min(others, 9) * (1.2f - s.trait(PsyTrait::Honest)) },
        { SoulSight::Unsure, 0.45f * saturate(0.55f - w.sure) + (w.saw ? 0.0f : asked ? 0.05f : 0.15f) },
        { SoulSight::NoTrust, s.kind == PsyKind::Thief || s.kind == PsyKind::Hustler ? 0.7f : s.trade == SoulTrade::Jobless ? 0.12f : 0.0f },
        { SoulSight::Busy, asked ? 0.0f : 0.25f * s.trait(PsyTrait::Hurried) },
        { SoulSight::Child, s.child() && !asked ? 0.4f : 0.0f } };
    float most = 0.04f;
    for (const Pull& k : p) { yes -= k.w; if (k.w > most) { most = k.w; why = k.why; } }
    yes += 0.35f * r.grudge;
    if (asked) yes += 0.35f;                                  // it is harder to lie to a face
    return saturate(yes);
}

void SoulWitness::keepQuiet(SoulSight& w, SoulSight::Why why, int grade) {
    const Soul& s = m_souls->at(w.soul);
    w.state = SoulSight::Silent; w.why = why;
    ++counts.silent; ++counts.why[(int)why & 7];
    // It does not let him sleep.
    if (grade >= 3 && w.saw && why != SoulSight::Fond && why != SoulSight::NoTrust && s.age > 15 && roll() < 0.35f * s.trait(PsyTrait::Honest) * (why == SoulSight::Afraid ? 0.6f : 1.0f)) { w.state = SoulSight::Thinking; w.again = m_souls->now() + 0.4 + 3.0 * roll(); }
}

bool SoulWitness::rings(int soul, int deed, int grade, int others) {
    SoulSight* w = find(soul, deed, 0.05);
    if (!w || w->state != SoulSight::Open) return false;
    SoulSight::Why why;
    const float yes = wants(*w, grade, others, false, why);
    if (roll() < yes) { w->state = SoulSight::Told; ++counts.rang; return true; }
    keepQuiet(*w, why, grade);
    return false;
}

bool SoulWitness::officerAsks(int soul, SoulSight& out) {
    SoulSight* w = find(soul, -1, 4.0);
    if (!w || w->state == SoulSight::Told) return false;
    ++counts.asked;
    SoulSight::Why why;
    const float yes = wants(*w, 3, 0, true, why);
    if (roll() >= yes) { w->state = SoulSight::Silent; w->why = why; return false; }
    w->state = SoulSight::Told; ++counts.told;
    out = *w;
    return true;
}

void SoulWitness::update() {
    if (!m_souls) return;
    const double now = m_souls->now();
    for (SoulSight& w : m_all)
        if (w.state == SoulSight::Thinking && now > w.again) {
            w.state = SoulSight::Told; ++counts.later;
            // By now it is less clear than it was.
            SoulSight o = w;
            o.sure *= 0.8f; o.plate = false;
            m_out.push_back(o);
        }
}

bool SoulWitness::take(SoulSight& out) { if (m_out.empty()) return false; out = m_out.front(); m_out.pop_front(); return true; }

} // namespace pm
