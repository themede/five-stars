// PsycheGroup.cpp - more than one of them: who has which part in a crowd, fright that goes from
// one to the next and dies down, those who belong together, and what a pavement gets up to
// by itself: a quarrel, a hand in somebody's bag, two who know each other.
#include "Psyche.h"
#include "../world/LandHeight.h"
#include "../world/StandTops.h"
#include <algorithm>
#include <cmath>

namespace pm {
using A = PsyAct;
using T = PsyTrait;

void Psyche::parts() {
    for (PsyScene& e : m_scenes) { std::fill(e.parts, e.parts + kPsyActs, (uint8_t)0); e.watchers = 0; }
    for (const PsySelf* s : m_near) {
        if (s->act == A::None || s->on.event < 0) continue;
        PsyScene* e = scene(s->on.event);
        if (!e) continue;
        e->parts[(int)s->act] = (uint8_t)std::min(e->parts[(int)s->act] + 1, 250);
        if (s->act == A::Gather || s->act == A::Stare || s->act == A::Film || s->act == A::Applaud || s->act == A::Advise) ++e->watchers;
    }
}

// Fright is caught by looking at it. Those who run past take the ones along who have not
// understood yet; those who stand calmly in the middle of it do the opposite.
void Psyche::spread(float dt) {
    for (PsySelf* s : m_near) {
        const bool runs = s->act == A::Flee || s->act == A::Hide || s->act == A::Shield || s->act == A::Warn;
        if (runs && s->fear > 0.30f && s->on.event >= 0) {
            const PsyScene* e = scene(s->on.event);
            if (e && e->live) nearTo(s->body.pos, 7.0f, [&](PsySelf& o) {
                if (&o == s || std::find(o.known.begin(), o.known.end(), e->id) != o.known.end()) return;
                if (o.roll() > dt * (0.5f + 1.6f * o.trait(T::Nervy) + 0.6f * o.trait(T::Curious))) return;
                ++counts.passed;
                notice(o, *e, true);
            });
            continue;
        }
        const float ease = s->trait(T::Patient) * s->trait(T::Bold) * (1.0f - s->fear);
        if (ease > 0.45f && s->fear < 0.2f) nearTo(s->body.pos, 5.0f, [&](PsySelf& o) { if (&o != s && o.fear > 0.2f) o.calm = std::max(o.calm, ease); });
        // A crying mouth beside one counts even if one has seen nothing.
        if (s->fear > 0.6f) nearTo(s->body.pos, 4.0f, [&](PsySelf& o) { if (&o != s && o.fear < 0.35f) o.fear = saturate(o.fear + 0.08f * dt * 4.0f * o.trait(T::Nervy) * (1.0f - o.trait(T::Bold))); });
    }
}

void Psyche::mates() {
    for (PsySelf* s : m_near) {
        if (s->mate) { const PsySelf* m = find(s->mate); if (m && m->there && m->mate == s->key && lengthXZ(m->body.pos - s->body.pos) < 14.0f) continue; s->mate = 0; s->tie = 0; }
        PsySelf* best = nullptr; float d = 3.2f;
        nearTo(s->body.pos, d, [&](PsySelf& o) {
            if (&o == s || o.mate) return;
            const float l = lengthXZ(o.body.pos - s->body.pos);
            const bool talk = s->body.pair && s->body.pair == o.body.pair && !s->body.walks && !o.body.walks;
            const bool walk = s->body.walks && o.body.walks && l < 1.35f && std::fabs(wrapPi(s->body.yaw - o.body.yaw)) < 0.30f && std::fabs(s->body.speed - o.body.speed) < 0.2f;
            const bool small = s->child != o.child && s->body.walks == o.body.walks && l < 2.0f;
            if ((talk || walk || small) && l < d) { d = l; best = &o; }
        });
        if (!best) continue;
        s->mate = best->key; best->mate = s->key;
        const float u = psyUnit(s->soul ^ best->soul, 5);
        const int gap = std::abs(s->age - best->age), older = std::max(s->age, best->age);
        PsyTie t = PsyTie::Friends;
        if (s->child || best->child || gap > 22) t = s->child && best->child ? PsyTie::Friends : PsyTie::Family;
        else if (s->woman != best->woman) t = older > 32 && u < 0.45f ? PsyTie::Married : u < 0.65f ? PsyTie::Couple : PsyTie::Friends;
        else if (u < 0.08f) t = PsyTie::Couple;
        if (t == PsyTie::Friends && !s->child && m_f.hour > 8.0f && m_f.hour < 18.0f && psyUnit(s->soul ^ best->soul, 6) < 0.5f) t = PsyTie::Colleagues;
        s->tie = best->tie = (uint8_t)t;
    }
}

// The one beside them has something to say about it.
void Psyche::ofMate(PsySelf& s, PsyAct a) {
    PsySelf* m = s.mate ? find(s.mate) : nullptr;
    if (!m || !m->there || m->act == A::HoldBack || m->body.sits != s.body.sits) return;
    const PsyTie tie = (PsyTie)s.tie;
    if ((a == A::Flee || a == A::Hide || a == A::Shield) && m->act != A::Flee && m->act != A::Hide && m->act != A::Shield && m->act != A::Warn && m->act != A::StepIn && m->act != A::HandsUp && m->act != A::Beg) {
        // Nobody runs from the one whose hand they hold.
        if (tie == PsyTie::Colleagues && s.roll() < 0.4f) return;
        m->fear = std::max(m->fear, 0.7f * s.fear);
        if (std::find(m->known.begin(), m->known.end(), s.on.event) == m->known.end() && s.on.event >= 0) m->known.push_back(s.on.event);
        begin(*m, A::Flee, s.on, "goes where the other goes");
        return;
    }
    const bool rash = a == A::StepIn || a == A::Resist || a == A::Film || a == A::Investigate || a == A::Steal || (a == A::Scold && s.on.player);
    if (!rash || m->child || m->act != A::None) return;
    const float care = (tie == PsyTie::Married || tie == PsyTie::Couple || tie == PsyTie::Family ? 0.25f : 0.0f) + 0.55f * m->trait(T::Nervy) + 0.35f * m->trait(T::Patient) - 0.30f * m->trait(T::Bold);
    if (m->roll() > care) return;
    m->other = s.key;
    PsyNotice n = s.on;
    begin(*m, A::HoldBack, n, "is afraid for the other");
    m->other = s.key; m->bid.target = where(*m, 2);
    // Whether it helps depends on who is the harder head.
    if (s.trait(T::Stubborn) + 0.4f * s.anger + 0.5f * s.roll() < 0.35f + 0.6f * m->trait(T::Stubborn) + 0.2f) { ++s.changes; ++counts.minds; s.left = std::min(s.left, 1.6f); s.step = 9; s.why = "is held back"; }
}

// When the worst is over: arms round shoulders.
void Psyche::after() {
    int going = 0;
    for (const PsySelf* s : m_near) going += s->act == A::Comfort;
    if (going >= 3) return;
    for (PsySelf* s : m_near) {
        const bool stands = s->act == A::Freeze || s->act == A::Duck || (s->act == A::Flee && s->step > 0) || (s->act == A::None && s->body.speed < 0.2f);
        if (s->fear < 0.25f || !stands || s->calm > 0.2f || s->away > 40.0f) continue;
        if (const PsyScene* e = scene(s->on.event)) if (m_f.seconds - e->last < 5.0) continue;
        PsySelf* best = nullptr; float most = 0.75f;
        nearTo(s->body.pos, 11.0f, [&](PsySelf& o) {
            if (&o == s || o.child || o.body.sits || o.body.calls || o.fear > 0.3f || !(o.act == A::None || o.act == A::Stare || o.act == A::Gather || o.act == A::Glance || o.act >= A::CheckTime)) return;
            const float v = o.trait(T::Kind) + (o.key == s->mate ? 0.5f : 0.0f) + 0.2f * o.trait(T::Patient) - 0.3f * o.trait(T::Hurried) - 0.03f * lengthXZ(o.body.pos - s->body.pos);
            if (v > most) { most = v; best = &o; }
        });
        if (!best) continue;
        PsyNotice n = s->on; n.player = false; n.who = s->key;
        best->other = s->key;
        begin(*best, A::Comfort, n, "cannot see somebody like that");
        best->other = s->key; best->bid.target = where(*best, 2);
        s->calm = 0.3f;
        if (++going >= 3) return;
    }
}

// Two who know something of each other, a few steps apart.
void Psyche::meet2(PsySelf& a, PsySelf& b) {
    const PsySoul* o = soul(a.soul, false);
    float of = 0.0f;
    if (o) for (const PsyMemory& m : o->memories) if (m.about == b.soul) of += m.weight * m.sure;
    const float chance = psyUnit(a.soul ^ b.soul, 9);                       // the same two know each other tomorrow as well
    const bool rivals = chance > 0.94f || of < -0.15f, know = chance < 0.10f || of > 0.15f;
    if (!rivals && !know) return;
    PsyNotice n; n.what = PsyWhat::Greeted; n.pos = b.body.pos; n.who = b.key; n.sure = 1.0f; n.at = m_f.seconds;
    PsyNotice back = n; back.pos = a.body.pos; back.who = a.key;
    a.other = b.key;
    begin(a, rivals ? A::Snub : A::WaveTo, n, of > 0.15f ? "was helped by the other once" : of < -0.15f ? "has not forgotten it" : rivals ? "cannot stand the other" : "knows the other");
    a.other = b.key;
    if (b.act == A::None && !b.body.calls && (rivals || b.trait(T::Sociable) > 0.3f)) { b.other = a.key; begin(b, rivals ? A::Snub : A::WaveTo, back, rivals ? "cannot stand the other" : "is greeted"); b.other = a.key; }
}

void Psyche::street() {
    const double now = m_f.seconds;
    for (const PsyScene& e : m_scenes) if (e.live && e.what != PsyWhat::Horn && e.what != PsyWhat::Music && e.what != PsyWhat::Rain && e.what != PsyWhat::Siren) { m_streetAt = std::max(m_streetAt, now + 12.0); m_theftAt = std::max(m_theftAt, now + 25.0); return; }
    if (now >= m_streetAt) {
        m_streetAt = now + 4.0;
        // Two hot heads who come too close. There is one such pair on every street, and never there when one waits for it.
        for (PsySelf* s : m_near) {
            if (s->away > 26.0f || s->away < 2.5f || s->act != A::None || s->child || s->body.sits || s->body.works || s->body.calls || s->trait(T::Hot) + 0.5f * s->anger < 0.55f) continue;
            PsySelf* with = nullptr; float d = 1.9f;
            nearTo(s->body.pos, d, [&](PsySelf& o) { const float l = lengthXZ(o.body.pos - s->body.pos); if (&o != s && o.key != s->mate && !o.child && !o.body.sits && !o.body.works && o.act == A::None && !o.body.calls && l < d) { d = l; with = &o; } });
            if (!with || s->roll() > 0.35f) continue;
            const Vec3 at = (s->body.pos + with->body.pos) * 0.5f;
            const uint32_t a = s->key, b = with->key;
            happened(PsyWhat::Quarrel, at, 0.8f, false, a);
            const int id = m_scene;
            PsySelf* x = find(a); PsySelf* y = find(b);
            PsyNotice n; n.what = PsyWhat::Quarrel; n.event = id; n.pos = y->body.pos; n.who = b; n.sure = 1.0f; n.seen = true; n.at = now;
            x->anger = saturate(x->anger + 0.4f); x->known.push_back(id); y->known.push_back(id);
            begin(*x, A::Scold, n, "was run into");
            n.who = a; n.pos = x->body.pos;
            PsyNotice back = n;
            // The answer comes after the question.
            if (y->trait(T::Hot) + y->trait(T::Stubborn) > 0.8f) { begin(*y, A::Scold, back, "gives as good as they get"); y->left += 1.2f; }
            else begin(*y, y->trait(T::Playful) > 0.7f ? A::Joke : A::Forgive, back, "wants no trouble");
            m_streetAt = now + (55.0 + 70.0 * roll()) / std::max(bustle, 0.1f);
            break;
        }
    }
    if (now >= m_theftAt && m_f.stars == 0) {
        m_theftAt = now + 5.0;
        for (PsySelf* s : m_near) {
            if (s->away > 30.0f || s->away < 5.0f || s->act != A::None || s->child || s->body.sits || s->trait(T::Honest) > 0.16f || s->trait(T::Bold) < 0.4f) continue;
            PsySelf* from = nullptr; float d = 7.0f;
            nearTo(s->body.pos, d, [&](PsySelf& o) { const float l = lengthXZ(o.body.pos - s->body.pos); if (&o != s && !o.child && o.key != s->mate && !o.body.walks && !o.body.sits && l < d && (o.body.calls || o.act == A::LookUp || o.act == A::Stare || o.trait(T::Nervy) < 0.5f)) { d = l; from = &o; } });
            if (!from) continue;
            PsyNotice n; n.what = PsyWhat::Spill; n.pos = from->body.pos; n.who = from->key; n.sure = 1.0f; n.seen = true; n.at = now;
            begin(*s, A::Steal, n, "sees an open bag");
            m_theftAt = now + (200.0 + 240.0 * roll()) / std::max(bustle, 0.1f);
            break;
        }
    }
    if (m_f.rain > 0.25f && now - m_rainAt > 400.0) { m_rainAt = now; happened(PsyWhat::Rain, m_f.eye, 1.0f); }
}

// With nothing the matter. What somebody does then says the most about them.
void Psyche::idle(PsySelf& s) {
    if (m_f.seconds < s.idle || s.away > 38.0f || s.body.busy > 1 || s.fear > 0.2f) return;
    s.idle = m_f.seconds + (16.0 + 34.0 * s.roll()) / std::max(bustle, 0.05f);
    int going = 0;
    for (const PsySelf* o : m_near) going += o->act >= A::CheckTime;
    if (going >= 7) { s.idle = m_f.seconds + 3.0 + 4.0 * s.roll(); return; }
    // Somebody they know?
    PsySelf* other = nullptr; float d = 13.0f;
    if (s.roll() < 0.5f + 0.5f * s.trait(T::Sociable)) nearTo(s.body.pos, d, [&](PsySelf& o) {
        const float l = lengthXZ(o.body.pos - s.body.pos), c = psyUnit(s.soul ^ o.soul, 9);
        if (&o == &s || o.key == s.mate || l > d || o.act != A::None) return;
        if (std::fabs(wrapPi(std::atan2(o.body.pos.x - s.body.pos.x, o.body.pos.z - s.body.pos.z) - s.body.yaw)) > 1.3f) return;
        bool of = c < 0.10f || c > 0.94f;
        if (const PsySoul* k = soul(s.soul, false)) for (const PsyMemory& m : k->memories) of = of || m.about == o.soul;
        if (of) { d = l; other = &o; }
    });
    if (other) { meet2(s, *other); return; }
    // To tell what they know of him, to whoever stands with them.
    if (s.mate && std::fabs(s.regard) > 0.12f && m_f.seconds - s.told > 60.0) if (PsySelf* m = find(s.mate)) if (m->act == A::None) {
        s.told = m_f.seconds; s.other = m->key;
        PsyNotice n; n.what = s.regard > 0.0f ? PsyWhat::Helped : PsyWhat::Threat; n.pos = m->body.pos; n.player = true; n.sure = 0.9f; n.at = m_f.seconds;
        begin(s, A::Tell, n, "has a story about him");
        s.other = m->key;
        return;
    }
    const bool walks = s.body.walks, sits = s.body.sits;
    const float day = m_f.hour > 7.0f && m_f.hour < 19.0f ? 1.0f : 0.25f;
    struct Way { A act; float w; const char* why; };
    const Way ways[] = {
        { A::CheckTime, 0.15f + 1.6f * s.need[(int)PsyNeed::Time], "is late" },
        { A::LookUp,    sits ? 0.0f : day * (0.10f + (s.kind == PsyKind::WideEyed ? 3.0f : 0.0f) + 0.5f * std::max(s.trait(T::Curious) - 0.5f, 0.0f) + (s.kind == PsyKind::Dreamer || s.kind == PsyKind::Poet ? 0.9f : 0.0f)), "has never looked up here" },
        { A::Yawn,      0.10f + 0.9f * s.need[(int)PsyNeed::Rest] + (s.kind == PsyKind::Weary ? 1.0f : 0.0f), "is tired" },
        { A::Stretch,   walks || sits ? 0.0f : 0.12f + 0.4f * s.need[(int)PsyNeed::Rest], "has stood too long" },
        { A::PickUp,    sits || s.body.works ? 0.0f : s.kind == PsyKind::Tidy ? 3.0f : s.kind == PsyKind::Busybody ? 0.6f : 0.02f, "cannot pass a paper on the ground" },
        { A::Hum,       0.10f + 0.9f * std::max(s.joy - 0.4f, 0.0f) + (s.kind == PsyKind::Romantic || s.kind == PsyKind::NightBird ? 1.0f : 0.0f), "is in a good mood" },
        { A::PetTalk,   sits ? 0.0f : day * (s.kind == PsyKind::AnimalLover ? 3.0f : s.kind == PsyKind::Lonely ? 0.7f : s.child ? 0.4f : 0.01f), "likes pigeons" },
        { A::Rehearse,  s.mate ? 0.1f : 0.25f + (s.kind == PsyKind::Philosopher || s.kind == PsyKind::Poet || s.kind == PsyKind::Preacher || s.kind == PsyKind::Hustler || s.kind == PsyKind::Grump || s.kind == PsyKind::Gossip ? 1.6f : 0.0f), "has it on their mind" },
        { A::Window,    sits || s.body.works ? 0.0f : 0.05f + 2.2f * std::max(s.trait(T::Vain) - 0.5f, 0.0f), "wants to see how it looks" },
        { A::Fret,      0.03f + 0.9f * std::max(s.trait(T::Nervy) - 0.6f, 0.0f) + 0.6f * s.sorrow, "has thought of something" },
    };
    float sum = 0.0f; for (const Way& w : ways) sum += w.w;
    float u = s.roll() * sum;
    const Way* w = ways;
    for (const Way& k : ways) { w = &k; if (u < k.w) break; u -= k.w; }
    PsyNotice n; n.what = PsyWhat::Count; n.sure = 1.0f; n.at = m_f.seconds; n.pos = s.body.pos;
    if (w->act == A::Window) {
        // The house is on one side; which one, the wall says.
        if (!m_f.tops) return;
        bool found = false;
        const float high = s.body.pos.y - Land::floorAt(s.body.pos.x, s.body.pos.z) + 1.3f;       // relief: the tops lie on the plan
        const Vec3 p = s.body.pos, ahead(std::sin(s.body.yaw), 0, std::cos(s.body.yaw)), right(ahead.z, 0, -ahead.x);
        for (float side : { 1.0f, -1.0f }) { const Vec3 q = p + right * (side * 3.4f); if (!found && m_f.tops->wallBetween(p.x, p.z, q.x, q.z, high)) { n.pos = q + Vec3(0, 1.5f, 0); found = true; } }
        if (!found) return;
    }
    begin(s, w->act, n, w->why);
}

} // namespace pm
