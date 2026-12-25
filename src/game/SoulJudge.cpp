// The account is paid. See SoulJudge.h.
#include "SoulJudge.h"
#include "FolkBody.h"
#include <algorithm>
#include <cmath>

namespace pm {

const char* soulVerdictName(SoulVerdict v) { static const char* const k[] = { "keeps out of his way", "has it out with him", "wants his money", "warns him", "shows the police the way", "gives him something", "calls the others in" }; return k[std::min((int)v, 6)]; }

void SoulJudge::init(SoulCity& city, SoulTalk& talk, uint32_t seed) { m_city = &city; m_talk = &talk; m_rng = seed | 1u; m_busy.clear(); m_had.clear(); }

float SoulJudge::weigh(const SoulNear& n, SoulVerdict v) const {
    const Soul& s = m_city->souls.at(n.soul);
    const SoulYou::Who w = m_city->you.knows(n.soul, m_city->him(), n.away);
    if (w.by == SoulKnowsBy::Not || w.sure < 0.35f || n.phone) return 0.0f;
    const SoulYou::Regard r = m_city->you.regard(n.soul);
    const SoulFace* f = m_city->you.face(n.soul);
    const bool own = f && f->why >= 0;                       // he did it to them; else they have only heard of it
    float officer = 1e9f;
    for (const Vec3& o : m_city->officers()) officer = std::min(officer, lengthXZ(o - n.pos));
    float o = 0.0f;
    switch (v) {
    case SoulVerdict::Avoid:
        if (n.away > 16.0f || n.away < 1.5f || n.sits) return 0.0f;
        o = r.fear * (0.7f + 0.6f * s.trait(PsyTrait::Nervy)) - 0.35f * s.trait(PsyTrait::Bold) - 0.25f;
        break;
    case SoulVerdict::Confront:
        if (n.away > 12.0f || s.child() || s.old() || m_f.armed || !own) return 0.0f;
        o = r.grudge * (0.5f + 0.5f * s.trait(PsyTrait::Hot) + 0.5f * s.trait(PsyTrait::Bold)) - 0.45f * r.fear - 0.25f * s.trait(PsyTrait::Nervy) - 0.12f;
        break;
    case SoulVerdict::Demand:
        if (n.away > 12.0f || !f || f->debt < 1 || m_f.armed) return 0.0f;
        o = 0.4f + 0.2f * s.trait(PsyTrait::Stubborn) - 0.5f * r.fear;
        break;
    case SoulVerdict::Warn:
        if (m_f.stars < 1 || n.away > 14.0f || officer > 90.0f || officer < 6.0f) return 0.0f;
        o = 0.8f * r.thanks + 0.35f * std::max(0.0f, r.good) - 0.35f * s.trait(PsyTrait::Honest) + 0.05f;
        break;
    case SoulVerdict::Betray:
        if (m_f.stars < 1 || n.away > 45.0f || officer > 25.0f) return 0.0f;
        o = 0.7f * r.grudge + 0.25f * s.trait(PsyTrait::Honest) - 0.6f * r.thanks - 0.35f * r.fear + 0.2f * std::max(0.0f, -r.good) - 0.10f;
        break;
    case SoulVerdict::Reward:
        if (n.away > 9.0f || !own || !f || f->thanks < 0.45f || s.child()) return 0.0f;
        o = 0.8f * f->thanks + 0.3f * s.trait(PsyTrait::Kind) - 0.3f * s.trait(PsyTrait::Hurried) - (s.money < 40.0f ? 0.2f : 0.0f) - 0.2f;
        break;
    case SoulVerdict::Call: {
        if (n.away > 25.0f || r.fear < 0.3f) return 0.0f;
        bool kid = false;
        for (const SoulNear& k : m_city->near_()) if (m_city->souls.at(k.soul).child() && lengthSq(k.pos - n.pos) < 400.0f) if (const SoulTie* t = m_city->souls.tie(n.soul, k.soul)) kid |= t->kin == SoulKin::Child;
        o = kid ? 0.6f * r.fear + 0.2f : 0.0f;
        break;
    }
    default: break;
    }
    return o * (0.5f + 0.5f * w.sure);
}

std::string SoulJudge::reason(int soul, bool good) const {
    const SoulFace* f = m_city->you.face(soul);
    if (!f || f->why < 0) return "";
    const SoulDeedInfo& d = soulDeedInfo((SoulDeed)f->why);
    if ((d.thanks > 0.0f) != good) return "";
    return m_talk->didToYou(d.did, false);
}

void SoulJudge::order(const SoulNear& n, ChatDo what, const Vec3& at, float seconds, float pace, float room) {
    ChatOrder o;
    o.key = n.key; o.life = n.life; o.what = what; o.target = at; o.seconds = seconds; o.pace = pace; o.room = room; o.since = m_f.seconds; o.number = 0x28000000u | (++m_number & 0xFFFFFFu);
    m_orders.push_back(o);
}

void SoulJudge::begin(const SoulNear& n, SoulVerdict v) {
    ++counts.did[(int)v];
    m_had.push_back({ n.soul, m_f.seconds + (v == SoulVerdict::Avoid ? 25.0 : 400.0) });
    if (m_had.size() > 200) m_had.erase(m_had.begin());
    Busy b{ n.soul, v, m_f.seconds, m_f.seconds + 12.0 };
    SoulCtx c;
    c.me = n.soul; c.you = kSoulPlayer;
    switch (v) {
    case SoulVerdict::Avoid:
        // Round, and the other way; those who only do not like it, a pace aside.
        if (m_city->you.regard(n.soul).fear > 0.6f) order(n, ChatDo::Flee, m_f.player, 6.0f, 2.2f, 0.0f); else order(n, ChatDo::StepAside, m_f.player, 3.0f, 1.3f, 0.0f);
        return;
    case SoulVerdict::Warn: {
        Vec3 at = m_f.player; float d = 1e9f;
        for (const Vec3& o : m_city->officers()) if (lengthXZ(o - m_f.player) < d) { d = lengthXZ(o - m_f.player); at = o; }
        const Vec3 to = at - m_f.player;
        // As the crow flies and by the compass everybody here has in his head: the avenues run north.
        const char* way = std::fabs(to.z) > std::fabs(to.x) ? (to.z > 0.0f ? "uptown" : "downtown") : (to.x > 0.0f ? "to the east" : "to the west");
        const int m = 10 * std::max(1, (int)(d / 10.0f + 0.5f));
        const char* const say[] = { "Psst! Police, ", "Not that way! There is one ", "They are looking for you. One of them is " };
        m_talk->aloud(n.soul, std::string(say[(int)(2.99f * roll())]) + std::to_string(m) + " metres " + way + ".", ChatTone::Quiet, 14.0f, 0.0f);
        order(n, ChatDo::Look, m_f.player + Vec3(0, 1.6f, 0), 4.0f, 1.0f, 0.0f);
        return;
    }
    case SoulVerdict::Betray: {
        Tip t;
        t.where = m_f.player; t.by = n.pos;
        const SoulFace* f = m_city->you.face(n.soul);
        t.look.coat = m_city->him().coat; t.look.car = m_city->him().driving; t.look.paint = std::max(0, m_city->him().paint); t.look.face = f && f->face > 0.3f; t.look.sure = 0.9f;
        m_tips.push_back(t);
        const char* const say[] = { "Officer! There he goes!", "That is him! Over there!", "You are looking for him? There!" };
        m_talk->aloud(n.soul, say[(int)(2.99f * roll())], ChatTone::Loud, 40.0f, 0.0f);
        order(n, ChatDo::Look, m_f.player + Vec3(0, 1.6f, 0), 5.0f, 1.0f, 0.0f);
        return;
    }
    case SoulVerdict::Call: {
        for (const SoulNear& k : m_city->near_()) {
            const SoulTie* t = m_city->souls.at(k.soul).child() ? m_city->souls.tie(n.soul, k.soul) : nullptr;
            if (!t || t->kin != SoulKin::Child || lengthSq(k.pos - n.pos) > 400.0f) continue;
            m_talk->aloud(n.soul, std::string(m_city->souls.at(k.soul).first) + "! Come here. Now!", ChatTone::Loud, 24.0f, 0.0f);
            order(k, ChatDo::Gather, n.pos, 7.0f, 2.4f, 0.8f);
            order(n, ChatDo::Stop, k.pos, 5.0f, 1.0f, 0.0f);
            break;
        }
        return;
    }
    case SoulVerdict::Confront:
        // Whoever belongs to them and is about comes along.
        for (const SoulNear& k : m_city->near_()) {
            if (k.soul == n.soul || lengthSq(k.pos - n.pos) > 225.0f || m_city->souls.at(k.soul).child() || k.soul == m_talk->partner()) continue;
            const SoulTie* t = m_city->souls.tie(k.soul, n.soul);
            if (t && t->like > 0.3f && m_city->souls.at(k.soul).trait(PsyTrait::Bold) > 0.35f) { b.second = k.soul; break; }
        }
        b.until += 6.0;
        break;
    default: break;
    }
    m_busy.push_back(b);
}

// Up to him, the words, and off again.
void SoulJudge::goOn(Busy& b) {
    const SoulNear* n = m_city->nearOf(b.soul);
    if (!n || n->away > 18.0f || b.soul == m_talk->partner() || (b.what == SoulVerdict::Confront && m_f.armed)) { b.until = 0.0; return; }
    SoulCtx c;
    c.me = b.soul; c.you = kSoulPlayer;
    if (std::fmod(m_f.seconds - b.from, 1.5) < 0.05 || m_f.seconds - b.from < 0.02) {
        if (n->away > 1.9f) order(*n, ChatDo::Gather, m_f.player, 3.0f, b.what == SoulVerdict::Confront ? 2.0f : 1.6f, 1.35f); else order(*n, ChatDo::Stop, m_f.player, 3.0f, 1.0f, 0.0f);
        if (const SoulNear* k = b.second >= 0 ? m_city->nearOf(b.second) : nullptr) { if (k->away > 2.6f) order(*k, ChatDo::Gather, m_f.player, 3.0f, 2.0f, 2.1f); else order(*k, ChatDo::Stop, m_f.player, 3.0f, 1.0f, 0.0f); }
    }
    const double t = m_f.seconds - b.from;
    if (n->away > 4.0f && b.said == 0) return;                  // not across the street
    if (b.said == 0) { b.said = 1; b.from = m_f.seconds; b.until = m_f.seconds + 9.0; }
    else if (t < 2.6 * (double)b.said) return;
    else ++b.said;
    switch (b.what) {
    case SoulVerdict::Confront:
        if (b.said == 1) { c.extra = reason(b.soul, false); m_talk->aloud(b.soul, c.extra.empty() ? m_talk->say.line(SoulOn::YouHelloGrudge, c) : m_talk->say.line(SoulOn::YouGrudge, c), ChatTone::Loud, 22.0f, 0.0f); }
        else if (b.said == 2 && b.second >= 0) {
            const SoulTie* k = m_city->souls.tie(b.second, b.soul);
            const bool woman = m_city->souls.at(b.soul).woman;
            const std::string who = k && soulFamily(k->kin) ? std::string("my ") + soulKinName(k->kin) : std::string(m_city->souls.at(b.soul).first);
            m_talk->aloud(b.second, roll() < 0.5f ? "You touch " + who + " again and you will have to do with me." : "Is that him? That is the one who did it to " + who + (woman ? "? Look at her when she talks to you." : "? Look at him when he talks to you."), ChatTone::Loud, 22.0f, 0.0f);
        } else if (b.said == 3) { m_talk->aloud(b.soul, roll() < 0.5f ? "Well? Have you got nothing to say?" : "An apology would be a beginning.", ChatTone::Loud, 20.0f, 0.0f); b.until = m_f.seconds + 3.0; }
        break;
    case SoulVerdict::Demand:
        if (b.said == 1) { c.sum = (float)m_city->you.face(b.soul)->debt; m_talk->aloud(b.soul, m_talk->say.line(SoulOn::OweAsk, c), ChatTone::Plain, 16.0f, 0.0f); }
        break;
    case SoulVerdict::Reward:
        if (b.said == 1) { c.extra = reason(b.soul, true); m_talk->aloud(b.soul, m_talk->say.line(c.extra.empty() ? SoulOn::YouHelloFond : SoulOn::YouThanks, c), ChatTone::Plain, 16.0f, 0.0f); }
        else if (b.said == 2) {
            const Soul& s = m_city->souls.at(b.soul);
            const int d = std::min(5 * (int)(1.0f + 5.0f * m_city->you.face(b.soul)->thanks * folk::unit(s.seed, 0x61u) + s.money / 400.0f), 60);
            if (s.money > (float)d + 30.0f) {
                m_cash += d; m_city->souls.earns(b.soul, -(float)d);
                m_talk->aloud(b.soul, "Here, take this. No, I insist. It is only " + soulMoney((float)d) + ".", ChatTone::Plain, 16.0f, 0.0f);
            } else m_talk->aloud(b.soul, "I have not got much. But whoever says a word against you will hear from me.", ChatTone::Plain, 16.0f, 0.0f);
            m_city->you.repaid(b.soul);
            b.until = m_f.seconds + 3.0;
        }
        break;
    default: break;
    }
}

void SoulJudge::update(const SoulJudgeFeed& f, float dt) {
    (void)dt;
    m_f = f;
    m_orders.clear();
    if (!m_city || !m_city->ready()) return;
    for (Busy& b : m_busy) if (f.seconds < b.until) goOn(b);
    m_busy.erase(std::remove_if(m_busy.begin(), m_busy.end(), [&](const Busy& b) { return f.seconds >= b.until; }), m_busy.end());
    if (f.seconds < m_think || f.quiet || !f.afoot) return;
    m_think = f.seconds + 0.12;
    const std::vector<SoulNear>& l = m_city->near_();
    if (l.empty()) return;
    // A dozen at a time; and never more than one who wants something of him.
    for (size_t k = 0; k < 12 && k < l.size(); ++k) {
        const SoulNear& n = l[m_turn++ % l.size()];
        if (n.away > 45.0f || !m_city->you.face(n.soul) || n.soul == m_talk->partner()) continue;
        if (std::any_of(m_had.begin(), m_had.end(), [&](const std::pair<int, double>& h) { return h.first == n.soul && h.second > f.seconds; })) continue;
        SoulVerdict best = SoulVerdict::Count; float most = 0.12f;
        for (int v = 0; v < (int)SoulVerdict::Count; ++v) {
            const bool comes = v == (int)SoulVerdict::Confront || v == (int)SoulVerdict::Demand || v == (int)SoulVerdict::Reward;
            if (comes && !m_busy.empty()) continue;
            const float w = weigh(n, (SoulVerdict)v);
            if (w > most) { most = w; best = (SoulVerdict)v; }
        }
        if (best != SoulVerdict::Count) begin(n, best);
    }
}

} // namespace pm
