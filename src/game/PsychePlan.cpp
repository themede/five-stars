// PsychePlan.cpp - doing it. A thing to do is a few steps: what the legs do, what the hands do,
// what is said, and for how long. Between two steps they look again, and may think better of it.
#include "Psyche.h"
#include "../world/StandTops.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
using D = PsyDo;
using H = PsyHand;
using T = PsyTone;
using A = PsyAct;
enum At { It = 0, Him, Other, Up, Low, Wall, Mate, Ahead, HimOrIt };
struct Step {
    D body; float secs, more;            // for so long, and up to so much longer
    H hand = H::None;
    int say = -1; T tone = T::Plain;
    int at = It;
    bool there = false;                  // it is over when they have got there
    float pace = 1.3f, room = 0.0f;
};
struct Plan { A act; std::vector<Step> steps; };

const std::vector<Step>& planOf(A a) {
    static const std::vector<Plan> plans = {
    { A::Glance,   { { D::Look, 1.1f, 0.9f } } },
    { A::Stare,    { { D::Stop, 3.5f, 5.0f, H::None, 0, T::Quiet } } },
    { A::Gather,   { { D::Gather, 9, 0, H::None, -1, T::Plain, It, true, 1.4f, 5.0f }, { D::Stop, 5, 5, H::None, 0, T::Plain }, { D::Stop, 3, 7, H::Chin, 1, T::Quiet } } },
    { A::Film,     { { D::Gather, 5, 0, H::None, -1, T::Plain, It, true, 1.5f, 8.0f }, { D::Film, 7, 6, H::None, 0, T::Quiet }, { D::Stop, 2, 1.5f, H::None, 1, T::Plain } } },
    { A::CallLaw,  { { D::StepAside, 1.2f, 0.5f }, { D::Call, 7.5f, 2.5f, H::None, 0, T::Phone }, { D::Stop, 2.5f, 2, H::None, 1, T::Plain } } },
    { A::CallHelp, { { D::Call, 7, 2, H::None, 0, T::Phone }, { D::Stop, 3, 3, H::Beckon, 1, T::Plain } } },
    { A::Help,     { { D::HelpUp, 11, 0, H::None, 0, T::Loud, It, true, 2.6f, 0.9f }, { D::HelpUp, 8, 6, H::None, 1, T::Quiet, It, false, 1.4f, 0.9f }, { D::Stop, 3, 2, H::Calm, 2, T::Plain } } },
    { A::Comfort,  { { D::HelpUp, 7, 0, H::None, -1, T::Plain, Other, true, 1.7f, 1.0f }, { D::Stop, 4.5f, 2.5f, H::Calm, 0, T::Quiet, Other }, { D::Stop, 2.5f, 1, H::Hug, 1, T::Quiet, Other } } },
    { A::StepIn,   { { D::Gather, 12, 0, H::None, 0, T::Loud, HimOrIt, true, 1.9f, 2.4f }, { D::Stop, 3.5f, 1, H::Calm, 1, T::Loud, HimOrIt }, { D::Stop, 3, 1, H::Hips, 2, T::Plain, HimOrIt } } },
    { A::Shout,    { { D::Stop, 2.8f, 1.2f, H::Fist, 0, T::Loud } } },
    { A::Warn,     { { D::Stop, 1.6f, 0.5f, H::Beckon, 0, T::Loud, Mate }, { D::Flee, 6, 3, H::None, 1, T::Loud, It, false, 3.0f }, { D::Duck, 4, 3 } } },
    { A::Flee,     { { D::Flee, 5.5f, 6, H::None, 0, T::Cry, It, false, 3.3f }, { D::Stop, 2, 2, H::HandsToMouth, 1, T::Quiet } } },
    { A::Hide,     { { D::Flee, 2.8f, 2, H::None, -1, T::Plain, It, false, 3.6f }, { D::Duck, 5, 6, H::None, 0, T::Quiet }, { D::Stop, 2, 1.5f, H::None, 1, T::Quiet } } },
    { A::Duck,     { { D::Duck, 3.5f, 4, H::None, 0, T::Cry } } },
    { A::Freeze,   { { D::Stop, 4, 4, H::HandsToMouth, 0, T::Quiet } } },
    { A::HandsUp,  { { D::HandsUp, 3.5f, 1, H::None, 0, T::Cry, Him }, { D::HandsUp, 3, 2, H::None, 1, T::Quiet, Him } } },
    { A::Steal,    { { D::HelpUp, 9, 0, H::None, -1, T::Plain, It, true, 1.5f, 0.8f }, { D::HelpUp, 2.2f, 0.8f, H::None, 0, T::Quiet, It, false, 1.4f, 0.8f }, { D::Hurry, 7, 4, H::None, 1, T::Quiet, It, false, 1.6f } } },
    { A::Joke,     { { D::Stop, 2.8f, 1, H::Shrug, 0, T::Plain } } },
    { A::Pray,     { { D::Stop, 4.5f, 3, H::Pray, 0, T::Quiet } } },
    { A::Applaud,  { { D::Stop, 3.5f, 4, H::Clap, 0, T::Loud } } },
    { A::Advise,   { { D::Gather, 6, 0, H::None, -1, T::Plain, HimOrIt, true, 1.4f, 3.0f }, { D::Stop, 3.5f, 1.5f, H::Scold, 0, T::Plain, HimOrIt }, { D::Stop, 3, 1, H::Shrug, 1, T::Plain, HimOrIt } } },
    { A::Scold,    { { D::Stop, 3, 1, H::Scold, 0, T::Loud, HimOrIt }, { D::Stop, 2, 1, H::Hips, 1, T::Plain, HimOrIt } } },
    { A::Forgive,  { { D::Look, 2, 0.8f, H::Calm, 0, T::Plain, Him } } },
    { A::Thank,    { { D::Stop, 3, 1, H::Pray, 0, T::Plain, Him }, { D::Look, 2, 1, H::Wave, 1, T::Plain, Him } } },
    { A::Greet,    { { D::Look, 2.4f, 0.8f, H::Wave, 0, T::Plain, Him } } },
    { A::Avoid,    { { D::StepAside, 1.4f, 0.4f, H::None, 0, T::Quiet, HimOrIt }, { D::Hurry, 6, 4, H::None, -1, T::Quiet, HimOrIt, false, 1.45f } } },
    { A::Admire,   { { D::Stop, 3.2f, 1.5f, H::Point, 0, T::Plain, Him }, { D::Stop, 2.5f, 1, H::Wave, 1, T::Plain, Him } } },
    { A::Beg,      { { D::HandsUp, 3.5f, 1, H::None, 0, T::Cry, Him }, { D::HandsUp, 3.5f, 1, H::None, 1, T::Cry, Him } } },
    { A::Ask,      { { D::Stop, 3, 1, H::Shrug, 0, T::Plain, Him } } },
    { A::Tell,     { { D::Stop, 3.2f, 1, H::Point, 0, T::Plain, Other }, { D::Stop, 2, 1, H::Shrug, -1, T::Plain, Other } } },
    { A::Shield,   { { D::Stop, 1.2f, 0.3f, H::Hug, 0, T::Loud, Mate }, { D::Flee, 6, 4, H::None, -1, T::Loud, It, false, 2.7f }, { D::Stop, 3, 1, H::Hug, 1, T::Quiet, Mate } } },
    { A::HoldBack, { { D::Gather, 5, 0, H::None, 0, T::Loud, Other, true, 2.0f, 1.3f }, { D::Stop, 3.5f, 1.5f, H::Calm, 1, T::Plain, Other } } },
    { A::Investigate, { { D::Gather, 9, 3, H::None, 0, T::Quiet, It, true, 1.5f, 11.0f }, { D::Stop, 3, 2, H::Chin, 1, T::Quiet } } },
    { A::Resist,   { { D::Stop, 3, 1, H::Hips, 0, T::Loud, Him }, { D::Stop, 3, 1, H::Fist, 1, T::Loud, Him } } },
    { A::GiveBack, { { D::HelpUp, 8, 0, H::None, 0, T::Quiet, It, true, 1.5f, 0.8f }, { D::HelpUp, 2, 0.5f, H::None, 1, T::Quiet, It, false, 1.2f, 0.8f } } },
    { A::CheckTime, { { D::None, 1.8f, 0.6f, H::Watch, 0, T::Quiet }, { D::Hurry, 9, 9, H::None, -1, T::Plain, It, false, 1.35f } } },
    { A::LookUp,   { { D::Stop, 3, 3, H::None, 0, T::Plain, Up }, { D::Stop, 1.8f, 1, H::Point, -1, T::Plain, Up } } },
    { A::Yawn,     { { D::None, 2.8f, 0.6f, H::Yawn, 0, T::Quiet } } },
    { A::Stretch,  { { D::Stop, 3.2f, 1, H::Stretch, 0, T::Quiet, Ahead } } },
    { A::WaveTo,   { { D::Look, 2.2f, 0.6f, H::Wave, 0, T::Loud, Other } } },
    { A::PickUp,   { { D::HelpUp, 5, 0, H::None, -1, T::Plain, Low, true, 1.4f, 0.75f }, { D::HelpUp, 2.0f, 0.6f, H::None, 0, T::Quiet, Low, false, 1.4f, 0.75f } } },
    { A::Hum,      { { D::None, 4, 3, H::None, 0, T::Quiet } } },
    { A::PetTalk,  { { D::Stop, 3.5f, 1.5f, H::Beckon, 0, T::Quiet, Low } } },
    { A::Rehearse, { { D::None, 4, 1.5f, H::Shrug, 0, T::Quiet } } },
    { A::Window,   { { D::Stop, 4, 3, H::Cap, 0, T::Quiet, Wall } } },
    { A::Fret,     { { D::Stop, 2.8f, 1.2f, H::Facepalm, 0, T::Quiet, Ahead } } },
    { A::Snub,     { { D::Look, 0.7f, 0.2f, H::None, 0, T::Quiet, HimOrIt }, { D::Hurry, 4, 2, H::None, -1, T::Plain, HimOrIt, false, 1.25f } } },
    };
    static const std::vector<Step>* by[kPsyActs] = {};
    static const std::vector<Step> none;
    if (!by[1]) for (const Plan& p : plans) by[(int)p.act] = &p.steps;
    return by[(int)a] ? *by[(int)a] : none;
}
uint8_t rankOf(D d) {
    switch (d) { case D::HandsUp: return 7; case D::Duck: return 6; case D::Flee: return 5; case D::HelpUp: return 4; case D::Call: return 4; case D::Gather: case D::Film: return 3; case D::Stop: case D::StepAside: case D::Listen: return 2;
        case D::None: return 0; default: return 1; }
}
bool danger(A a) { return a == A::Flee || a == A::Hide || a == A::Duck || a == A::Freeze || a == A::HandsUp || a == A::Warn || a == A::Beg || a == A::Shield; }
} // namespace

Vec3 Psyche::where(const PsySelf& s, int at) const {
    const Vec3 ahead(std::sin(s.body.yaw), 0, std::cos(s.body.yaw)), eyes = s.body.pos + Vec3(0, 0.92f * s.body.high, 0);
    const auto of = [&](uint32_t key, Vec3& p) { const PsySelf* o = self(key); if (!o || !o->there) return false; p = o->body.pos + Vec3(0, 0.9f * o->body.high, 0); return true; };
    Vec3 p;
    switch (at) {
    case Him:     return m_f.player + Vec3(0, 1.6f, 0);
    case HimOrIt: if (s.on.player) return m_f.player + Vec3(0, 1.6f, 0); break;
    case Other:   if (of(s.other, p)) return p; break;
    case Mate:    if (of(s.mate, p)) return p; return s.body.pos + ahead * -4.0f + Vec3(0, 1.5f, 0);
    case Up:      return eyes + ahead * 14.0f + Vec3(((s.seed >> 5) & 1) ? 6.0f : -6.0f, 24.0f, 0);
    case Low: case Wall: return s.on.pos;                                    // found when it began
    case Ahead:   return eyes + ahead * 6.0f;
    default: break;
    }
    if (s.on.who && s.on.what != PsyWhat::Heroics && of(s.on.who, p)) return s.on.what == PsyWhat::Down ? p - Vec3(0, 1.1f, 0) : p;
    return s.on.pos + Vec3(0, s.on.what == PsyWhat::Down || s.on.what == PsyWhat::Spill ? 0.3f : 1.2f, 0);
}

void Psyche::begin(PsySelf& s, PsyAct a, const PsyNotice& n, const char* why) {
    if (a == A::None) { if (s.act != A::None) end(s); s.on = n; s.why.clear(); return; }
    if (s.act != A::None && s.act != a && s.act != A::Glance && s.act < A::CheckTime && s.on.event == n.event) { ++s.changes; ++counts.minds; }
    s.act = a; s.on = n; s.step = 0; s.since = 0.0f; s.why = why;
    // Where a thing has to be found first: the paper on the ground, the window.
    const Vec3 ahead(std::sin(s.body.yaw), 0, std::cos(s.body.yaw)), right(ahead.z, 0, -ahead.x);
    if (a == A::PickUp && n.what != PsyWhat::Spill) s.on.pos = s.body.pos + ahead * 1.3f + right * 0.3f;
    if (a == A::PickUp && n.what == PsyWhat::Spill) s.on.pos = n.pos;
    if (a == A::PetTalk) s.on.pos = s.body.pos + ahead * 2.6f + right * (s.seed & 8 ? 0.9f : -0.9f) + Vec3(0, 0.2f, 0);
    if (a == A::Comfort && !s.other) s.other = n.who;
    ++counts.acts[(int)a];
    if (PsyScene* e = scene(n.event)) { if (a != A::CallLaw && a != A::CallHelp) e->had[(int)a] = (uint8_t)std::min(e->had[(int)a] + 1, 250); e->parts[(int)a] = (uint8_t)std::min(e->parts[(int)a] + 1, 250); }
    enter(s);
    ofMate(s, a);
}

void Psyche::enter(PsySelf& s) {
    const std::vector<Step>& steps = planOf(s.act);
    if (s.step >= (int)steps.size()) { end(s); return; }
    const Step& t = steps[(size_t)s.step];
    s.since = 0.0f;
    s.left = t.secs + t.more * s.roll();
    PsyBid& b = s.bid;
    const D was = b.what; const uint32_t old = b.number;
    b.key = s.key; b.life = s.life; b.what = t.body; b.hand = t.hand == PsyHand::Hug && s.on.what == PsyWhat::Down ? PsyHand::Calm : t.hand; b.act = s.act; b.rank = rankOf(t.body);
    b.target = where(s, t.at); b.seconds = s.left; b.since = m_f.seconds; b.room = t.room;
    // Fear has long legs; age has short ones.
    b.pace = t.pace * (s.age > 68 ? 0.72f : s.child ? 0.9f : 1.0f) * (t.body == D::Flee ? 0.85f + 0.35f * s.fear : 1.0f);
    if (t.body == D::Gather && (s.act == A::Gather || s.act == A::Film)) b.room = t.room + 2.5f * psyUnit(s.seed, 77) + 3.0f * s.fear;
    if (t.there) s.left = clampf((lengthXZ(b.target - s.body.pos) - b.room) / std::max(b.pace, 0.5f) + 1.6f, 0.6f, t.secs);
    // Standing on is not standing anew: the body need not begin again.
    b.number = old && was == t.body && (t.body == D::Stop || t.body == D::HandsUp || t.body == D::HelpUp) && s.step > 0 ? old : 0x40000000u | (++m_number & 0x3FFFFFFFu);
    if (t.say >= 0 && (s.act < A::CheckTime || s.roll() < 0.55f)) {
        int step = t.say;
        if (s.act == A::Greet || s.act == A::Thank) step = t.say == 0 && s.act == A::Greet && s.regard > 0.18f ? 1 : t.say;
        say(s, s.act, step, t.tone, t.tone == T::Loud || t.tone == T::Cry ? 24.0f : t.tone == T::Quiet ? 7.0f : 13.0f);
    }
}

void Psyche::goOn(PsySelf& s, float dt) {
    if (s.act == A::None || s.act == A::Play) return;                        // a play has its own clock
    const std::vector<Step>& steps = planOf(s.act);
    const Step& t = steps[(size_t)std::min(s.step, (int)steps.size() - 1)];
    s.left -= dt; s.since += dt;
    if (t.at != Up && t.at != Ahead && !(t.body == D::Flee || t.body == D::StepAside)) s.bid.target = where(s, t.at);
    // On the pavement again he need not be stood beside for ever.
    const bool there = t.there && lengthXZ(s.bid.target - s.body.pos) < s.bid.room + 0.45f;
    // A gun that is taken away lets the hands down.
    if (s.on.what == PsyWhat::Threat && (s.act == A::HandsUp || s.act == A::Beg) && m_f.aiming && s.away < 14.0f) s.left = std::max(s.left, 0.4f);
    if (s.left > 0.0f && !there) return;
    // Who set out for it and did not get near stands where they are and looks.
    if (t.there && !there && (s.act == A::Help || s.act == A::Steal || s.act == A::Comfort || s.act == A::HoldBack || s.act == A::GiveBack || s.act == A::PickUp || s.act == A::StepIn) && lengthXZ(s.bid.target - s.body.pos) > s.bid.room + 2.2f) {
        PsyNotice n = s.on;
        if (s.act == A::Help) begin(s, A::Glance, n, "cannot get through"); else end(s);
        return;
    }
    const A was = s.act;
    done(s);
    if (s.act != was) return;                                                // something else has come of it
    ++s.step;
    if (s.step >= (int)steps.size()) { end(s); return; }
    rethink(s);
    if (s.act != A::None && s.since > 0.0f) enter(s);
}

// What has come of a step.
void Psyche::done(PsySelf& s) {
    if (s.act == A::CallLaw && s.step == 1) {
        if (PsyScene* e = scene(s.on.event)) e->had[(int)A::CallLaw]++;
        m_reports.push_back({ s.on.what, A::CallLaw, s.on.pos, s.body.pos, s.on.player, s.key });
    }
    if (s.act == A::CallHelp && s.step == 0) {
        if (PsyScene* e = scene(s.on.event)) e->had[(int)A::CallHelp]++;
        m_reports.push_back({ s.on.what, A::CallHelp, s.on.pos, s.body.pos, s.on.player, s.key });
    }
    if (s.act == A::Help && s.step == 1) {
        m_reports.push_back({ s.on.what, A::Help, s.on.pos, s.body.pos, s.on.player, s.key });
        if (PsySelf* o = find(s.on.who)) { remember(*o, PsyWhat::Helped, 0.5f, 1.0f, s.soul); o->calm = 1.0f; }
    }
    if (s.act == A::Steal && s.step == 1) {
        m_reports.push_back({ s.on.what, A::Steal, s.on.pos, s.body.pos, false, s.key });
        const uint32_t whose = s.on.who;
        if (PsySelf* o = find(whose)) remember(*o, PsyWhat::Theft, -0.6f, 0.8f, s.soul);
        // Now and then a conscience is quicker than the police.
        if (s.trait(PsyTrait::Honest) + 0.6f * s.trait(PsyTrait::Kind) > 0.25f && s.roll() < 0.4f) { const PsyNotice n = s.on; begin(s, A::GiveBack, n, "has thought better of it"); s.since = 0.0f; return; }
        const Vec3 at = s.body.pos; const uint32_t me = s.key;
        happened(PsyWhat::Theft, at, 0.7f, false, me);
    }
    if (s.act == A::StepIn && s.step == 1 && (s.on.what == PsyWhat::Fist || s.on.what == PsyWhat::Shot)) {
        m_reports.push_back({ s.on.what, A::StepIn, s.on.pos, s.body.pos, s.on.player, s.key });
        if (s.on.what == PsyWhat::Fist || !m_f.armed) happened(PsyWhat::Heroics, s.body.pos, 0.7f, false, s.key);
    }
    if (s.act == A::Comfort && s.step == 1) if (PsySelf* o = find(s.other)) {
        o->calm = 1.0f; o->fear *= 0.5f; remember(*o, PsyWhat::Helped, 0.4f, 1.0f, s.soul);
        if (o->act == A::Freeze || o->act == A::Duck || o->act == A::Fret) o->left = std::min(o->left, 0.3f);
    }
    if (s.act == A::HoldBack && s.step == 1) if (PsySelf* o = find(s.other)) o->anger *= 0.3f;
    if (s.act == A::Tell && s.step == 0) if (PsySelf* o = find(s.other)) gossip(s, *o);
}

// Between two steps, a second look. This is where minds are changed.
void Psyche::rethink(PsySelf& s) {
    s.since = 1.0f;                                                          // goOn enters the next step unless something else has been begun
    if (s.act >= A::CheckTime || s.on.event < 0) return;
    const PsyScene* e = scene(s.on.event);
    if (!e) return;
    PsyNotice n = s.on;
    bool seen; const float sure = senses(s, *e, seen);
    n.sure = std::max(n.sure * 0.95f, sure); n.seen = n.seen || seen; n.player = n.player || (e->player && seen); n.away = lengthXZ(e->pos - s.body.pos); n.pos = e->pos;
    s.on = n;
    // Those who had set out to be brave find out whether they are.
    const bool brave = s.act == A::StepIn || s.act == A::Film || s.act == A::Gather || s.act == A::Investigate || s.act == A::Steal || s.act == A::Help;
    if (!brave && s.act != A::Stare) return;
    const A was = s.act;
    weigh(s, n);
    const A now = s.choice[0].act;
    if (now == was || now == A::None || s.choice[0].score < 0.30f) return;
    if ((now == A::Flee || now == A::Hide || now == A::Duck || now == A::CallLaw || now == A::CallHelp || now == A::Help || now == A::StepIn || now == A::Avoid || now == A::Comfort)) {
        begin(s, now, n, s.choice[0].top[0].why);
        s.since = 0.0f;
    }
}

void Psyche::end(PsySelf& s) {
    const A was = s.act; const PsyNotice n = s.on;
    s.act = A::None; s.step = 0; s.bid = PsyBid(); s.other = 0;
    s.idle = std::max(s.idle, m_f.seconds + 6.0 + 14.0 * s.roll());
    const PsyScene* e = scene(n.event);
    // The look round is over, and now they know what it was. Or do not.
    if (was == A::Glance && !s.thought && e) {
        s.thought = true;
        bool seen; const float sure = senses(s, *e, seen);
        PsyNotice m = n; m.sure = std::max(n.sure, sure); m.seen = seen; m.player = e->player && seen; m.away = lengthXZ(e->pos - s.body.pos); m.pos = e->pos;
        if (seen) shock(s, m);
        weigh(s, m); begin(s, s.choice[0].act, m, s.choice[0].top[0].why);
        return;
    }
    // Still in it, and still frightened: what now?
    if (danger(was) && e && e->live && s.fear > 0.30f) {
        PsyNotice m = n; m.away = lengthXZ(e->pos - s.body.pos); m.pos = e->pos;
        if (m.away < 40.0f) { weigh(s, m); if (s.choice[0].act != A::None) begin(s, s.choice[0].act, m, s.choice[0].top[0].why); return; }
    }
    // Who has seen something has to tell somebody.
    if ((was == A::Gather || was == A::Stare || was == A::Film || was == A::Flee) && s.roll() < 0.25f + 0.5f * s.trait(PsyTrait::Sociable)) {
        PsySelf* to = nullptr; float best = 3.2f;
        nearTo(s.body.pos, best, [&](PsySelf& o) { const float d = lengthXZ(o.body.pos - s.body.pos); if (&o != &s && d < best && o.act != A::Flee && !o.body.calls) { best = d; to = &o; } });
        if (to) { s.other = to->key; begin(s, A::Tell, n, "has to tell somebody"); s.other = to->key; }
    }
}

} // namespace pm
