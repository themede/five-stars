// PsychePlays.cpp - who plays what, when, and how it goes on.
#include "PsychePlays.h"
#include <algorithm>
#include <cmath>

namespace pm {
using A = PsyAct;
using T = PsyTrait;

const std::vector<PsyPlay>& psyPlays() {
    static const std::vector<PsyPlay> all = [] { std::vector<PsyPlay> l = psyPlaysSolo(); l.insert(l.end(), psyPlaysTwo().begin(), psyPlaysTwo().end()); return l; }();
    return all;
}

const char* Psyche::playName(const Playing& p) const { return p.talk ? "talk" : psyPlays()[(size_t)p.what].name; }

bool Psyche::startPlay(int what, uint32_t a, uint32_t b) {
    PsySelf* x = find(a); PsySelf* y = b ? find(b) : nullptr;
    if (!x || !x->there || what < 0 || what >= (int)psyPlays().size() || (psyPlays()[(size_t)what].needs && !y)) return false;
    for (size_t i = m_plays.size(); i-- > 0;) if (m_plays[i].a == a || m_plays[i].b == a || (b && (m_plays[i].a == b || m_plays[i].b == b))) endPlay(i);       // one at a time
    Playing p;
    p.what = what; p.a = a; p.b = b; p.home = x->body.pos; p.yaw = x->body.yaw;
    m_plays.push_back(p);
    x->why = psyPlays()[(size_t)what].name;
    enterBeat(m_plays.back());
    ++counts.plays;
    return true;
}

// What somebody does in a beat; also what the other does while they do it.
void Psyche::play(PsySelf& s, PsyDo body, float secs, PsyHand hand, const Vec3& at, float room) {
    PsyBid& b = s.bid;
    const bool same = s.act == A::Play && b.what == body && (body == PsyDo::Stop || body == PsyDo::Look) && b.number;
    s.act = A::Play; s.step = 0; s.since = 0.0f; s.left = secs;
    b.key = s.key; b.life = s.life; b.what = body; b.hand = hand; b.act = A::Play; b.rank = 2; b.target = at; b.seconds = secs; b.since = m_f.seconds; b.room = room;
    b.pace = body == PsyDo::Flee ? 3.0f : body == PsyDo::Hurry ? 1.35f : 1.25f;
    if (!same) b.number = 0x40000000u | (++m_number & 0x3FFFFFFFu);
}

Vec3 Psyche::beatAt(const Playing& p, const PsySelf& s, PsyAt at) const {
    const PsySelf* o = self(s.key == p.a ? p.b : p.a);
    const Vec3 ahead(std::sin(p.yaw), 0, std::cos(p.yaw)), eyes = s.body.pos + Vec3(0, 0.92f * s.body.high, 0);
    switch (at) {
    case PsyAt::Other: case PsyAt::Away: return o ? o->body.pos + Vec3(0, 0.9f * o->body.high, 0) : eyes + ahead * 4.0f;
    case PsyAt::Back:  return p.home - ahead * 7.0f + Vec3(0, 1.4f, 0);
    case PsyAt::Low:   return s.body.pos + Vec3(std::sin(s.body.yaw), 0, std::cos(s.body.yaw)) * 0.9f + Vec3(0, 0.1f, 0);
    case PsyAt::Home:  return p.home + Vec3(0, 1.4f, 0);
    case PsyAt::Up:    return eyes + ahead * 10.0f + Vec3(0, 16.0f, 0);
    case PsyAt::Side:  return eyes + Vec3(ahead.z, 0, -ahead.x) * 6.0f;
    default:           return eyes + ahead * 8.0f;
    }
}

void Psyche::enterBeat(Playing& p) {
    PsySelf* a = find(p.a); PsySelf* b = p.b ? find(p.b) : nullptr;
    PsyBeat t;
    if (p.talk) {
        // A line of a talk is a beat of its own.
        const char* s = psyTalks()[(size_t)p.what].lines[(size_t)p.beat];
        t.who = p.beat & 1; t.at = PsyAt::Other; t.body = PsyDo::Look;
        switch (*s) {
        case '~': t.hand = PsyHand::Shrug; ++s; break;     case '>': t.hand = PsyHand::Point; ++s; break;   case '^': t.hand = PsyHand::Calm; ++s; break;
        case '#': t.hand = PsyHand::Facepalm; ++s; break;  case '+': t.hand = PsyHand::Hug; ++s; break;     case '=': t.hand = PsyHand::Hips; ++s; break;
        case '!': t.hand = PsyHand::Scold; ++s; break;     case '@': t.hand = PsyHand::Watch; ++s; break;   case '&': t.hand = PsyHand::Clap; ++s; break;
        default: break;
        }
        t.text = s; t.secs = 1.3f + 0.05f * (float)std::char_traits<char>::length(s);
    } else t = psyPlays()[(size_t)p.what].beats[(size_t)p.beat];
    PsySelf* s = t.who ? b : a; PsySelf* o = t.who ? a : b;
    if (!s) return;
    const Vec3 at = beatAt(p, *s, t.at);
    p.left = t.secs; p.on = t.at; p.room = t.room; p.goes = t.room > 0.0f;
    if (p.goes) p.left = std::min(p.left, lengthXZ(at - s->body.pos) / 1.1f + 2.0f);
    play(*s, t.body, p.left + 0.6f, t.hand, at, t.room);
    if (*t.text) { if (t.who || p.talk) p.joined = true; const bool loud = t.hand == PsyHand::Fist || t.hand == PsyHand::Beckon || t.body == PsyDo::Flee; speak(*s, t.text, t.body == PsyDo::Call ? PsyTone::Phone : loud ? PsyTone::Loud : PsyTone::Plain, loud ? 20.0f : 13.0f, true); }
    if (!p.talk && t.who == 0 && t.at == PsyAt::Other && *t.text) p.joined = true;                     // has been spoken to
    if (o && p.joined) play(*o, p.talk ? PsyDo::Look : PsyDo::Stop, p.left + 0.6f, PsyHand::None, s->body.pos + Vec3(0, 0.9f * s->body.high, 0), 0.0f);
}

void Psyche::endPlay(size_t i) {
    const Playing p = m_plays[i];
    m_plays.erase(m_plays.begin() + (long long)i);
    for (uint32_t k : { p.a, p.b }) if (PsySelf* s = k ? find(k) : nullptr) if (s->act == A::Play) { s->act = A::None; s->bid = PsyBid(); s->idle = m_f.seconds + 12.0 + 20.0 * s->roll(); s->why.clear(); }
}

void Psyche::plays(float dt) {
    const double now = m_f.seconds;
    for (size_t i = 0; i < m_plays.size();) {
        Playing& p = m_plays[i];
        PsySelf* a = find(p.a); PsySelf* b = p.b ? find(p.b) : nullptr;
        const int count = p.talk ? (int)psyTalks()[(size_t)p.what].lines.size() : (int)psyPlays()[(size_t)p.what].beats.size();
        // Something has come between, or one of them has gone out of the picture.
        const bool off = !a || !a->there || a->act != A::Play || (p.b && (!b || !b->there || (p.joined && b->act != A::Play) || lengthXZ(a->body.pos - b->body.pos) > 16.0f)) || (!p.talk && a->away > 45.0f) || m_f.quiet;
        if (off) { endPlay(i); continue; }
        PsySelf* s = p.talk ? (p.beat & 1 ? b : a) : psyPlays()[(size_t)p.what].beats[(size_t)p.beat].who ? b : a;
        PsySelf* o = s == a ? b : a;
        if (p.on == PsyAt::Other || p.on == PsyAt::Away) s->bid.target = beatAt(p, *s, p.on);
        if (o && p.joined) o->bid.target = s->body.pos + Vec3(0, 0.9f * s->body.high, 0);
        p.left -= dt;
        const bool there = p.goes && lengthXZ(s->bid.target - s->body.pos) < p.room + 0.45f;
        if (p.left > 0.0f && !there) { ++i; continue; }
        // Whoever was to be spoken to and was not caught up with is let go.
        if (p.goes && !there && p.on == PsyAt::Other && lengthXZ(s->bid.target - s->body.pos) > p.room + 2.5f) { endPlay(i); continue; }
        int next = p.beat + 1;
        if (!p.talk) {
            const PsyBeat& t = psyPlays()[(size_t)p.what].beats[(size_t)p.beat];
            if (t.ends) next = count;
            else if (t.asks != T::Count) { PsySelf* of = b ? b : a; if (of->trait(t.asks) + 0.24f * (of->roll() - 0.5f) < t.least) next = t.or_; }
        }
        if (next < 0 || next >= count) { endPlay(i); continue; }
        p.beat = next;
        enterBeat(p);
        ++i;
    }
    if (now < m_playAt || m_f.quiet || !talkative || (int)m_plays.size() >= 2) return;
    m_playAt = now + 1.5;
    for (const PsyScene& e : m_scenes) if (e.live && (e.what == PsyWhat::Shot || e.what == PsyWhat::Gun || e.what == PsyWhat::Fist || e.what == PsyWhat::Down)) return;
    // Whoever is near enough to be watched, and free. The nearest do not always get it.
    auto free_ = [&](const PsySelf& s) { return s.act == A::None && s.due < 0.0 && s.fear < 0.2f && !s.body.calls && !s.body.works && !s.body.speaks && s.body.busy <= 1; };
    for (int go = 0; go < 6; ++go) {
        if (m_near.empty()) return;
        size_t n = 0; while (n < m_near.size() && m_near[n]->away < 22.0f) ++n;
        if (!n) return;
        PsySelf& s = *m_near[(size_t)((float)n * roll() * 0.999f)];
        if (!free_(s) || s.away < 1.5f) continue;
        if (s.mate && roll() < 0.6f) { if (PsySelf* m = find(s.mate)) if (free_(*m) && startTalk(s, *m)) { m_playAt = now + (7.0 + 9.0 * roll()) / std::max(bustle, 0.05f); return; } }
        // The other of the two: somebody a few steps off who is not already with somebody.
        PsySelf* other = nullptr; float near_ = 11.0f;
        nearTo(s.body.pos, near_, [&](PsySelf& o) { const float d = lengthXZ(o.body.pos - s.body.pos); if (&o != &s && o.key != s.mate && !o.child && free_(o) && d < near_ && d > 1.2f && o.trait(T::Hurried) < 0.88f) { near_ = d; other = &o; } });
        const auto& all = psyPlays();
        float sum = 0.0f; std::vector<float> w(all.size(), 0.0f);
        for (size_t i = 0; i < all.size(); ++i) {
            const PsyPlay& p = all[i];
            if (!(p.who & psywho::bit(s.kind)) || (p.needs && !other) || (p.stands && s.body.walks) || s.body.sits) continue;
            const auto k = m_played.find((int)i);
            if (k != m_played.end() && now - k->second < 420.0) continue;
            int of = 0; for (uint64_t m = p.who; m; m &= m - 1) ++of;
            w[i] = of <= 3 ? 4.0f : 1.0f; sum += w[i];
        }
        if (sum <= 0.0f) continue;
        float u = roll() * sum;
        for (size_t i = 0; i < all.size(); ++i) {
            if (w[i] <= 0.0f) continue;
            if (u >= w[i]) { u -= w[i]; continue; }
            m_played[(int)i] = now;
            startPlay((int)i, s.key, all[i].needs ? other->key : 0u);
            break;
        }
        m_playAt = now + (9.0 + 12.0 * roll()) / std::max(bustle, 0.05f);
        return;
    }
}

bool Psyche::startTalk(PsySelf& a, PsySelf& b) {
    if (a.child != b.child && a.age > b.age && roll() < 0.5f) return startTalk(b, a);
    PsyTalkOn on = PsyTalkOn::Any;
    const double since = m_f.seconds - m_badAt;
    if (since < 90.0 && since > 6.0 && roll() < 0.8f) on = m_bad == PsyWhat::Shot || m_bad == PsyWhat::Gun || m_bad == PsyWhat::PavementCar ? PsyTalkOn::Fright : PsyTalkOn::Sight;
    else if (std::fabs(a.regard) > 0.15f && a.away < 14.0f && roll() < 0.6f) on = a.regard > 0.0f ? PsyTalkOn::HimGood : PsyTalkOn::HimBad;
    else if (m_f.rain > 0.2f && roll() < 0.4f) on = PsyTalkOn::Rain;
    else if ((m_f.hour > 20.5f || m_f.hour < 5.0f) && roll() < 0.4f) on = PsyTalkOn::Night;
    const auto& all = psyTalks();
    std::vector<int> can_;
    for (size_t i = 0; i < all.size(); ++i) {
        if (!(all[i].ties & (1u << a.tie)) || all[i].on != on) continue;
        const auto k = m_played.find(1000 + (int)i);
        if (k == m_played.end() || m_f.seconds - k->second > 1500.0) can_.push_back((int)i);
    }
    if (can_.empty()) return false;
    Playing p;
    p.talk = true; p.what = can_[(size_t)((float)can_.size() * roll() * 0.999f)]; p.a = a.key; p.b = b.key; p.home = a.body.pos; p.yaw = a.body.yaw;
    m_played[1000 + p.what] = m_f.seconds;
    a.why = b.why = "is talking";
    m_plays.push_back(p);
    if (on == PsyTalkOn::HimGood || on == PsyTalkOn::HimBad) gossip(a, b);
    if (on == PsyTalkOn::Fright) { a.calm = std::max(a.calm, 0.6f); b.calm = std::max(b.calm, 0.6f); }
    enterBeat(m_plays.back());
    ++counts.talks;
    return true;
}

} // namespace pm
