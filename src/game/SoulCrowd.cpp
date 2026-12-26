// Causes, who comes, how they stand and what they call. See SoulCrowd.h.
#include "SoulCrowd.h"
#include "FolkBody.h"
#include "MindsNet.h"
#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace pm {
using folk::mix;
using folk::unit;

const char* soulCauseName(SoulCause c) { static const char* const k[] = { "a vigil", "a protest", "a watch", "a feast" }; return k[std::min((int)c, 3)]; }

void SoulCrowd::init(SoulCity& city, SoulTalk& talk, const MindsNet& net, uint32_t seed) { m_city = &city; m_talk = &talk; m_net = &net; m_rng = seed | 1u; m_all.clear(); m_done.clear(); }

float SoulCrowd::minds_(int i, SoulCause c, const SoulBelief& b, const SoulFact& f) const {
    const Soul& s = m_city->souls.at(i);
    if (s.child() || s.ill > 4.0f || b.sure < 0.25f) return 0.0f;
    const SoulTie* t = m_city->souls.is(f.whom) ? m_city->souls.tie(i, f.whom) : nullptr;
    const SoulTie* u = m_city->souls.is(f.who) ? m_city->souls.tie(i, f.who) : nullptr;
    const float dear = std::max(t ? std::max(0.0f, t->like) * (0.4f + t->close) : 0.0f, u && f.who != kSoulPlayer ? std::max(0.0f, u->like) * (0.4f + u->close) : 0.0f);
    float w = 0.0f;
    switch (c) {
    case SoulCause::Vigil:   w = 0.10f + 0.25f * s.trait(PsyTrait::Kind) + 1.2f * dear + (b.hands == 0 ? 0.2f : 0.0f); break;
    case SoulCause::Protest: w = 0.05f + 0.25f * s.trait(PsyTrait::Stubborn) + 0.20f * s.trait(PsyTrait::Hot) + 0.15f * s.trait(PsyTrait::Bold) + 1.0f * dear + (s.kind == PsyKind::Busybody || s.kind == PsyKind::Patriot ? 0.2f : 0.0f) - 0.25f * s.fear; break;
    case SoulCause::Watch:   w = 0.35f * s.trait(PsyTrait::Bold) + 0.15f * s.trait(PsyTrait::Kind) + 0.3f * m_city->you.regard(i).grudge - 0.5f * s.trait(PsyTrait::Nervy); break;
    default:                 w = 0.15f * s.trait(PsyTrait::Sociable) + 1.3f * dear; break;
    }
    return w * (0.5f + 0.5f * b.sure) - 0.15f * s.trait(PsyTrait::Hurried);
}

// Once in a while: is there anything that enough people mind?
void SoulCrowd::causes() {
    const Souls& souls = m_city->souls;
    const SoulKnow& know = m_city->know;
    const double now = souls.now();
    if (m_all.size() >= 3) return;
    struct Can { int root; SoulCause c; int heads; } best{ -1, SoulCause::Vigil, 0 };
    // One who is let go moves his friends; when a firm lets three go it moves the street.
    std::unordered_map<int, int> firedAt;
    for (const SoulFact& f : know.facts()) if (f.root >= 0 && f.out < 0 && f.tale == SoulTale::Fired) firedAt[f.place] += f.heads;
    for (size_t r = 0; r < know.facts().size(); ++r) {
        if (!know.is((int)r)) continue;
        const SoulFact& f = know.fact((int)r);
        if (f.root != (int)r || now - f.at > 60.0 || now - f.at < 0.5 || f.place < 0) continue;
        SoulCause c;
        switch (f.tale) {
        case SoulTale::Killed: c = SoulCause::Vigil; break;
        case SoulTale::Hurt: case SoulTale::Reckless: c = SoulCause::Protest; break;
        case SoulTale::Shot: case SoulTale::Danger: c = SoulCause::Watch; break;
        case SoulTale::Wed: case SoulTale::Rescue: c = SoulCause::Feast; break;
        case SoulTale::Fired: c = SoulCause::Protest; break;
        default: continue;
        }
        if (std::find(m_done.begin(), m_done.end(), (int)r) != m_done.end()) continue;
        const int heads = f.tale == SoulTale::Fired ? firedAt[f.place] : f.heads;
        const int need = c == SoulCause::Feast ? 14 : f.tale == SoulTale::Fired ? 60 : 35;
        if (heads >= need && heads > best.heads) best = { (int)r, c, heads };
    }
    if (best.root < 0) return;
    m_done.push_back(best.root);
    if (m_done.size() > 64) m_done.erase(m_done.begin());
    const SoulFact f = know.fact(best.root);
    SoulGathering g;
    g.cause = best.c; g.tale = f.tale; g.root = best.root; g.place = f.place; g.whom = f.whom != kSoulNobody ? f.whom : f.who; g.at = mindReal(souls.ground().at(f.place).at);
    float most = 0.25f;
    for (const Soul& s : souls.all())
        for (const SoulBelief& b : know.of(s.id)) {
            if (know.fact(b.fact).root != best.root) continue;
            const float w = minds_(s.id, g.cause, b, know.fact(b.fact)) + 0.18f * (unit(s.seed, mix(0xC0u, (uint32_t)best.root)) - 0.5f);
            if (w > 0.28f) g.members.push_back(s.id);
            if (w + 0.2f * s.trait(PsyTrait::Bold) > most) { most = w + 0.2f * s.trait(PsyTrait::Bold); g.lead = s.id; }
        }
    ++counts.causes;
    if (g.members.size() < 6 || g.lead < 0) return;
    // After work, today if there is still time to tell the others, else tomorrow.
    const double today = 24.0 * std::floor(now / 24.0), hour = g.cause == SoulCause::Vigil ? 18.5 : g.cause == SoulCause::Feast ? 16.5 : 17.25;
    g.from = today + hour + (now > today + hour - 1.5 ? 24.0 : 0.0);
    g.to = g.from + (g.cause == SoulCause::Protest ? 3.5 : 2.5);
    m_all.push_back(g);
    ++counts.called;
}

int SoulCrowd::call(SoulCause c, SoulTale t, const Vec3& at, int whom, float hours) {
    if (!m_city || !m_city->ready()) return -1;
    SoulGathering g;
    g.cause = c; g.tale = t; g.at = at; g.whom = whom;
    g.place = m_city->souls.ground().nearest(MindPlace::Shop, at, 120.0f);
    g.from = m_city->souls.now(); g.to = g.from + hours; g.called = true;
    float most = -1.0f;
    for (const SoulNear& n : m_city->near_()) {
        const Soul& s = m_city->souls.at(n.soul);
        if (s.child() || lengthXZ(n.pos - at) > 60.0f || unit(s.seed, 0xCAu) > 0.55f + 0.3f * s.trait(PsyTrait::Curious)) continue;
        g.members.push_back(s.id);
        if (s.trait(PsyTrait::Bold) > most) { most = s.trait(PsyTrait::Bold); g.lead = s.id; }
    }
    if (g.lead < 0) return -1;
    m_all.push_back(g);
    ++counts.called;
    return (int)m_all.size() - 1;
}

// Where they stand: the leader with his back to the houses, the others round him where one can stand.
bool SoulCrowd::layOut(SoulGathering& g) {
    const MindSpotOn on = m_net->locate(g.at, 14.0f);
    if (!on.good()) return false;
    const Vec3 dir = m_net->strip(on.strip).dir;
    const Vec3 mid = m_net->strip(on.strip).at(on.s, on.side);
    // Of the two ways along the pavement the one with more room; in rows, for a pavement is long and narrow.
    size_t most = 0;
    for (const float way : { 1.0f, -1.0f }) {
        std::vector<SoulGathering::Slot> s;
        const Vec3 d = dir * way, r(d.z, 0, -d.x);
        for (int row = 0; row < 9 && s.size() < 28; ++row)
            for (int k = 0; k < 5; ++k) {
                const float side = (float)((k + 1) / 2) * (k & 1 ? 1.10f : -1.10f) + 0.20f * (unit(mix((uint32_t)row, (uint32_t)k), 7) - 0.5f);
                const Vec3 p = mid + d * (2.0f + 1.20f * (float)row + 0.3f * std::fabs(side)) + r * side;
                if (m_net->free(p, 0.28f) && m_net->paved(p, 0.2f)) s.push_back({ p });
            }
        if (s.size() > most) { most = s.size(); g.slots = s; g.face = d; }
    }
    // relief: found on the plan; from here on they are places in the world.
    g.at = mindReal(mid);
    for (SoulGathering::Slot& s : g.slots) s.at = mindReal(s.at);
    return most >= 5;
}

void SoulCrowd::order(const SoulNear& n, ChatDo what, const Vec3& at, float seconds, float pace, float room) {
    ChatOrder o;
    o.key = n.key; o.life = n.life; o.what = what; o.target = at; o.seconds = seconds; o.pace = pace; o.room = room; o.since = m_f.seconds; o.number = 0x20000000u | (++m_number & 0xFFFFFFu);
    m_orders.push_back(o);
}

static std::string demand(const SoulGathering& g, const SoulTalk& talk, int n) {
    const std::string p = talk.say.placeName(g.place, kSoulNobody, kSoulNobody);
    const std::string at = p.empty() ? "here" : "at " + p;
    switch (g.tale) {
    case SoulTale::Hurt: case SoulTale::Reckless: { const char* k[] = { "Slow down!", "A light for this corner!", "Streets are for people!" }; return k[n % 3]; }
    case SoulTale::Fired: return n % 3 == 0 ? "Give them their jobs back!" : n % 3 == 1 ? "Shame on " + (p.empty() ? std::string("them") : p) + "!" : "Work and a wage!";
    case SoulTale::Shot: case SoulTale::Danger: return n % 3 == 0 ? "No more shooting!" : n % 3 == 1 ? "Our street!" : "We live " + (p.empty() ? std::string("here") : at) + "!";
    default: { const char* k[] = { "Enough!", "Not in our street!", "We want to be heard!" }; return k[n % 3]; }
    }
}

void SoulCrowd::chant(SoulGathering& g) {
    const Souls& souls = m_city->souls;
    std::vector<int> there;
    for (const SoulGathering::Slot& s : g.slots) if (s.there && s.soul >= 0) there.push_back(s.soul);
    const SoulNear* lead = m_city->nearOf(g.lead);
    if (!lead || lead->away > 45.0f || there.size() < 3) { g.next = m_f.seconds + 3.0; return; }
    const uint32_t n = mix((uint32_t)g.verse, (uint32_t)g.lead);
    std::string call, back;
    ChatTone tone = ChatTone::Loud;
    if (g.cause == SoulCause::Protest || g.cause == SoulCause::Watch) {
        const std::string d = demand(g, *m_talk, (int)(n % 97u));
        if (g.verse % 4 == 0) { call = n & 1u ? "What do we want?" : "Tell them what we want!"; back = d; }
        else if (g.verse % 4 == 2) { call = n & 1u ? "Louder! They cannot hear you up there!" : "I cannot hear you!"; back = d; }
        else {
            // Why he is there himself: that is what brings the others in.
            const SoulTie* t = souls.is(g.whom) ? souls.tie(g.lead, g.whom) : nullptr;
            const std::string who = souls.is(g.whom) ? souls.at(g.whom).first : "";
            call = !who.empty() ? (t && t->like > 0.3f ? (souls.at(g.whom).woman ? who + " is a friend of mine. She has done nothing to anybody!" : who + " is a friend of mine. He has done nothing to anybody!") : who + " lives in this street, as we do!")
                 : n & 2u ? "How many more times? I ask you: how many more times?" : "I have lived here for " + std::to_string(3 + souls.at(g.lead).age / 3) + " years, and I am not leaving!";
            back = n & 4u ? "That's right!" : n & 8u ? "Shame!" : "Tell them!";
        }
    } else if (g.cause == SoulCause::Vigil) {
        tone = ChatTone::Quiet;
        const char* const c[] = { "It was right here.", "We are here so that it is not forgotten.", "A minute's quiet, please.", "Somebody's child. Somebody's neighbour.", "Thank you all for coming." };
        const char* const b[] = { "Rest easy.", "I passed here five minutes before.", "And they just drive by.", "I did not even know the name.", "I brought a candle." };
        call = c[n % 5u]; back = b[(n >> 4) % 5u];
        if (souls.is(g.whom)) call = g.verse % 3 == 0 ? std::string(souls.at(g.whom).first) + " would have laughed at us, standing in the cold." : call;
    } else {
        const std::string who = souls.is(g.whom) ? souls.at(g.whom).first : "them";
        call = n & 1u ? "Three cheers for " + who + "!" : "To " + who + "!";
        back = n & 2u ? "Hear, hear!" : "Hurrah!";
    }
    ++counts.chants;
    ++g.verse;
    m_talk->aloud(g.lead, call, tone, 28.0f, 0.0f);
    const int answers = g.cause == SoulCause::Vigil ? 1 : 2;
    for (int k = 0; k < answers; ++k) m_talk->aloud(there[(size_t)((n >> (3 + 5 * k)) % there.size())], back, tone, 24.0f, 1.6f + 0.15f * (float)k);
    g.next = m_f.seconds + (g.cause == SoulCause::Vigil ? 9.0 : 5.0) + 3.0 * roll();
}

void SoulCrowd::street(SoulGathering& g, float) {
    if (lengthXZ(g.at - m_f.player) > 130.0f) return;
    if (g.slots.empty()) { if (!layOut(g)) { g.over = true; return; } }
    std::vector<int> has;
    for (SoulGathering::Slot& s : g.slots) {
        if (s.soul < 0) continue;
        const SoulNear* n = m_city->nearOf(s.soul);
        if (!n || lengthXZ(n->pos - s.at) > 70.0f) { s = { s.at }; continue; }
        has.push_back(s.soul);
        const float d = lengthXZ(n->pos - s.at);
        // There once, they stand; a new word every few seconds keeps them.
        const bool was = s.there;
        s.there = d < (was ? 0.95f : 0.65f);
        if (m_f.seconds >= s.since || s.there != was) {
            if (s.there) order(*n, ChatDo::Stop, g.at + Vec3(0, 1.5f, 0), 7.0f, 1.0f, 0.0f);
            else order(*n, ChatDo::Gather, s.at, 7.0f, 1.55f, 0.25f);
            m_talk->still(s.soul);
            s.since = m_f.seconds + 5.5;
        }
    }
    g.came = std::max(g.came, (int)std::count_if(g.slots.begin(), g.slots.end(), [](const SoulGathering::Slot& s) { return s.there; }));
    if (const SoulNear* l = m_city->nearOf(g.lead)) {
        has.push_back(g.lead);
        if (std::fmod(m_f.seconds + 0.37, 5.0) < 0.06 || g.next == 0.0) { const float d = lengthXZ(l->pos - g.at); if (d > 1.0f) order(*l, ChatDo::Gather, g.at, 7.0f, 1.6f, 0.35f); else order(*l, ChatDo::Stop, g.at + g.face * 5.0f, 7.0f, 1.0f, 0.0f); }
        if (g.next == 0.0) g.next = m_f.seconds + 5.0;
    } else if (!has.empty()) g.lead = has[(size_t)(roll() * 0.99f * (float)has.size())];                 // somebody has to
    // Whoever means to come and is here takes a place; the front ones first. And some who only pass have
    // heard of it, and stay.
    int free_ = -1;
    for (size_t i = 0; i < g.slots.size() && free_ < 0; ++i) if (g.slots[i].soul < 0) free_ = (int)i;
    if (free_ >= 0)
        for (const SoulNear& n : m_city->near_()) {
            if (free_ >= (int)g.slots.size()) break;
            if (lengthXZ(n.pos - g.at) > 55.0f || std::find(has.begin(), has.end(), n.soul) != has.end() || n.soul == m_talk->partner()) continue;
            bool comes = std::find(g.members.begin(), g.members.end(), n.soul) != g.members.end();
            if (!comes && g.root >= 0 && lengthXZ(n.pos - g.at) < 16.0f && !m_city->souls.at(n.soul).child())
                if (const SoulBelief* b = m_city->know.holds(n.soul, g.root)) comes = minds_(n.soul, g.cause, *b, m_city->know.fact(b->fact)) > 0.22f;
            // Something is up: some stop to see what it is, if they have the time.
            if (!comes && lengthXZ(n.pos - g.at) < 13.0f && g.cause != SoulCause::Vigil && !n.busy) {
                const Soul& s = m_city->souls.at(n.soul);
                comes = !s.child() && !(m_city->legs.errand(n.soul) && m_city->legs.errand(n.soul)->late) && unit(s.seed, mix(0xC4u, (uint32_t)(g.from * 10.0))) < 0.10f + 0.30f * s.trait(PsyTrait::Curious);
            }
            if (!comes) continue;
            while (free_ < (int)g.slots.size() && g.slots[(size_t)free_].soul >= 0) ++free_;
            if (free_ < (int)g.slots.size()) { g.slots[(size_t)free_].soul = n.soul; g.slots[(size_t)free_].since = 0.0; ++counts.came; }
        }
    if (m_f.seconds > g.next && !m_f.quiet) chant(g);
}

// Those who carry somebody, or run to him, do not have to ask.
void SoulCrowd::makeWay() {
    const size_t k = std::min(m_f.movers.size(), m_f.movesTo.size());
    for (size_t i = 0; i < k; ++i) {
        const Vec3 a = m_f.movers[i];
        Vec3 d = m_f.movesTo[i] - a;
        d.y = 0;
        const float long_ = lengthXZ(d);
        if (long_ < 1.5f || long_ > 40.0f) continue;
        d = d * (1.0f / long_);
        for (const SoulNear& n : m_city->near_()) {
            const Vec3 e = n.pos - a;
            const float s = dot(Vec3(e.x, 0, e.z), d), side = e.x * d.z - e.z * d.x;
            if (s < 0.4f || s > std::min(long_, 9.0f) || std::fabs(side) > 0.9f || n.sits) continue;
            // Away from the line, to their own side of it.
            const Vec3 from = n.pos - Vec3(d.z, 0, -d.x) * (side >= 0.0f ? 1.0f : -1.0f);
            order(n, ChatDo::StepAside, from, 2.5f, 1.4f, 0.0f);
            ++counts.ways;
        }
    }
}

void SoulCrowd::update(const SoulCrowdFeed& f, float dt) {
    m_f = f;
    m_orders.clear();
    if (!m_city || !m_city->ready()) return;
    const double now = m_city->souls.now();
    if (now - m_look > 0.25 || now < m_look) { m_look = now; causes(); }
    for (SoulGathering& g : m_all) {
        if (now > g.to || now < g.from - 30.0) { g.over = true; continue; }
        // An hour before, those who mean to come set out.
        if (!g.called && now > g.from - 0.8) {
            g.called = true;
            for (int i : g.members) m_city->souls.wish(i, SoulAim::Gather, g.lead, g.place, (float)(g.to - now), 1.2f);
            const int e = m_city->know.fact(SoulTale::Event, g.lead, kSoulNobody, g.place, 0.5f);
            for (size_t i = 0; i < g.members.size(); i += 3) m_city->know.see(g.members[i], e, 1.0f);
        }
        if (now >= g.from - 0.1 && f.rain < 0.7f) street(g, dt);
    }
    m_all.erase(std::remove_if(m_all.begin(), m_all.end(), [](const SoulGathering& g) { return g.over; }), m_all.end());
    if (!f.movers.empty()) makeWay();
}

} // namespace pm
