// PsycheSense.cpp - what gets through to them: seen or only heard, how sure they are, and what
// it does to their insides.
#include "Psyche.h"
#include "../world/LandHeight.h"
#include "../world/StandTops.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {
//                                        Bump Star Rush Blk Gun  Rain Fam  Shot Fist Crsh Sirn Horn PCar Down Mus  Pol  Help Paid Thr  Quar Spil Thef Hero Gret Ins
constexpr float kSee[kPsyWhats]       = { 6,   6,   6,   6,  18,  60,  11,  60,  28,  45,  50,  26,  28,  24,  16,  28,  6,   6,   12,  15,  14,  22,  22,  6,   6 };
constexpr float kHear[kPsyWhats]      = { 0,   0,   0,   0,  0,   0,   0,   90,  16,  55,  70,  24,  14,  5,   20,  0,   0,   0,   0,   12,  5,   20,  12,  0,   0 };
constexpr float kFear[kPsyWhats]      = { 0,   0,   0,   0,  .22f,0,   0,   .70f,.18f,.25f,.03f,.03f,.55f,.10f,0,   0,   0,   0,   .75f,.04f,0,   .10f,-.05f,0,  .08f };
constexpr float kAnger[kPsyWhats]     = { .30f,.10f,.04f,.15f,.0f,0,   0,   0,   .06f,.05f,0,   .10f,.30f,0,   -.05f,0,  -.2f,-.2f,.15f,.03f,0,   .15f,0,   -.1f,.35f };
constexpr float kJoy[kPsyWhats]       = { -.08f,-.03f,0, -.05f,-.1f,-.08f,.15f,-.4f,-.1f,-.1f,0, -.02f,-.2f,-.2f,.2f, 0,  .4f, .4f, -.6f,-.03f,-.05f,-.1f,.25f,.12f,-.25f };
// What it says about him, if it is his doing.
constexpr float kSays[kPsyWhats]      = { -.12f,-.04f,0,-.03f,-.12f,0, .06f,-.45f,-.30f,-.20f,0, -.02f,-.40f,-.40f,.05f,0, .60f,.35f,-.80f,-.05f,-.05f,-.45f,.40f,.06f,-.25f };
constexpr float kUrgent[kPsyWhats]    = { .50f,.32f,.22f,.35f,.70f,.10f,.35f,1.0f,.60f,.62f,.20f,.15f,1.0f,.60f,.16f,.18f,.55f,.55f,1.2f,.32f,.35f,.50f,.36f,.40f,.50f };

float over(const Vec3& p) { return p.y - Land::floorAt(p.x, p.z); }        // relief: a hill is no other floor
// Two streets that meet have a house between them.
bool corner(const Vec3& a, const Vec3& b) { return std::fabs(a.x - b.x) > 15.0f && std::fabs(a.z - b.z) > 15.0f; }
} // namespace

void Psyche::people(float dt) {
    for (auto& s : m_all) s.second.there = false;
    m_near.clear();
    for (auto& g : m_grid) g.second.clear();
    if (m_grid.size() > 600) m_grid.clear();
    const float eye = over(m_f.eye);
    if (m_f.people) for (const PsyPerson& p : *m_f.people) {
        if (lengthXZ(p.pos - m_f.eye) > kReach || std::fabs(over(p.pos) - eye) > 9.0f) continue;
        PsySelf& s = m_all[p.key];
        if (s.key == 0 || s.life != p.life) { s = PsySelf(); s.key = p.key; s.there = true; meet(s, p); }
        s.there = true; s.body = p; s.changed = m_f.seconds;
        if (p.soul >= 0 && only < 0) s.regard = p.regard;
        s.away = lengthXZ(p.pos - m_f.player);
    }
    for (auto i = m_all.begin(); i != m_all.end();) {
        if (!i->second.there && m_f.seconds - i->second.changed > 15.0) i = m_all.erase(i); else ++i;
    }
    for (auto& i : m_all) if (i.second.there) m_near.push_back(&i.second);
    std::sort(m_near.begin(), m_near.end(), [](const PsySelf* a, const PsySelf* b) { return a->away != b->away ? a->away < b->away : a->key < b->key; });
    for (PsySelf* s : m_near) m_grid[((long long)(int)std::floor(s->body.pos.x / 8.0f) << 32) ^ (uint32_t)(int)std::floor(s->body.pos.z / 8.0f)].push_back(s);
    m_loud = std::max(m_loud - 0.1f * dt, saturate((float)m_near.size() / 160.0f));
}

// 0: nothing of it gets through. Else how sure they can be.
float Psyche::senses(const PsySelf& s, const PsyScene& e, bool& seen) const {
    const int w = (int)e.what;
    const Vec3 to = e.pos - s.body.pos;
    const float d = lengthXZ(to), size = 0.5f + 0.5f * e.size;
    seen = false;
    if (d < kSee[w] * size && !corner(e.pos, s.body.pos) && std::fabs(over(e.pos) - over(s.body.pos)) < 6.0f) {
        const float turn = std::fabs(wrapPi(std::atan2(to.x, to.z) - s.body.yaw));
        // Behind the back one sees nothing, unless one stands about and looks around anyway.
        seen = d < 1.5f || turn < (s.body.walks ? 1.25f : 1.75f);
        if (s.trait(PsyTrait::Curious) > 0.8f && !s.body.walks) seen = true;
        if (s.body.calls && d > 9.0f && e.what != PsyWhat::Shot) seen = false;                         // on the telephone the world is small
    }
    if (seen) return clampf(1.0f - 0.35f * d / (kSee[w] * size), 0.62f, 0.98f);
    const float ear = kHear[w] * size * (1.0f - 0.35f * m_loud) * (s.age > 70 ? 0.7f : 1.0f);
    if (d >= ear) return 0.0f;
    return 0.30f + 0.32f * (1.0f - d / ear);
}

void Psyche::notice(PsySelf& s, const PsyScene& e, bool told) {
    if (std::find(s.known.begin(), s.known.end(), e.id) != s.known.end()) return;
    if (e.who == s.key) return;
    bool seen = false;
    float sure = senses(s, e, seen);
    if (told) sure = std::max(sure, 0.55f);
    if (sure <= 0.0f) return;
    s.known.push_back(e.id);
    if (s.known.size() > 12) s.known.erase(s.known.begin());
    ++counts.notices;
    PsyNotice n;
    n.what = e.what; n.event = e.id; n.pos = e.pos; n.size = e.size; n.sure = sure; n.seen = seen; n.who = e.who; n.away = lengthXZ(e.pos - s.body.pos); n.at = m_f.seconds;
    n.player = e.player && (seen || told);                                   // who has only heard it does not know whose doing it was
    // Small things pass by whoever has other things on the mind.
    const int w = (int)e.what;
    if (kUrgent[w] < 0.45f && m_f.seconds - s.at[w] < 50.0 * (1.0 + s.trait(PsyTrait::Hurried))) return;
    if (kUrgent[w] < 0.3f && s.roll() > 0.25f + 0.5f * s.trait(PsyTrait::Curious)) return;
    // The nervous jump, the dreamers look up last; sound takes no time at all here, thinking does.
    const float slow = 0.16f + 0.35f * s.trait(PsyTrait::Patient) * (1.0f - s.trait(PsyTrait::Nervy)) + 0.45f * s.roll() + 0.006f * n.away + (s.kind == PsyKind::Dreamer ? 0.5f : 0.0f) + (s.body.calls ? 0.4f : 0.0f);
    hear(s, n, kUrgent[w] >= 0.9f ? 0.6f * slow : slow + 0.5f * s.roll());
}

void Psyche::hear(PsySelf& s, const PsyNotice& n, float delay) {
    const float now = kUrgent[(int)n.what];
    if (s.due >= 0.0 && kUrgent[(int)s.next.what] > now) return;
    const bool idles = s.act >= PsyAct::CheckTime || s.act == PsyAct::None || s.act == PsyAct::Glance || s.act == PsyAct::Tell;
    if (!idles && kUrgent[(int)s.on.what] * 0.85f > now) return;
    s.next = n; s.due = m_f.seconds + delay;
    s.at[(int)n.what] = m_f.seconds;
}

// What it does to them, before they have had a thought about it.
void Psyche::shock(PsySelf& s, const PsyNotice& n) {
    const int w = (int)n.what;
    const float nerves = 0.35f + 1.1f * s.trait(PsyTrait::Nervy) - 0.45f * s.trait(PsyTrait::Bold), reach = std::max(kSee[w], kHear[w]) + 5.0f;
    const float near_ = clampf(1.15f - n.away / reach, 0.15f, 1.0f), much = n.sure * (0.55f + 0.45f * std::min(n.size, 1.2f)) * near_;
    s.fear = saturate(s.fear + kFear[w] * much * std::max(nerves, 0.12f) * 1.35f);
    s.anger = saturate(s.anger + kAnger[w] * much * (0.35f + 1.3f * s.trait(PsyTrait::Hot)) * (n.player ? 1.0f - 0.5f * s.regard : 1.0f));
    s.joy = saturate(s.joy + kJoy[w] * much);
    if (n.what == PsyWhat::Down) s.sorrow = saturate(s.sorrow + 0.35f * much * s.trait(PsyTrait::Kind));
    if (s.child) s.fear = saturate(s.fear + 0.12f * much * (kFear[w] > 0.15f ? 1.0f : 0.0f));
    if (n.player && n.sure > 0.5f && std::fabs(kSays[w]) > 0.03f) {
        float says = kSays[w] * (0.5f + 0.5f * std::min(n.size, 1.0f));
        if (says < 0.0f && (n.what == PsyWhat::Bump || n.what == PsyWhat::Block || n.what == PsyWhat::Stare)) says *= 1.5f - s.trait(PsyTrait::Kind);
        remember(s, n.what, says, n.sure);
        m_fame = clampf(m_fame + 0.006f * says, -1.0f, 1.0f);
    }
}

void Psyche::feel(PsySelf& s, float dt) {
    // Fright goes slowly while it is still going on, and faster with somebody's arm round one.
    const PsyScene* e = s.on.event >= 0 ? scene(s.on.event) : nullptr;
    const bool still = e && e->live && kFear[(int)e->what] > 0.15f && lengthXZ(e->pos - s.body.pos) < 45.0f;
    const float half = (still ? 40.0f : 7.0f + 12.0f * s.trait(PsyTrait::Nervy)) / (1.0f + 2.5f * s.calm);
    s.fear *= std::exp(-0.693f * dt / half);
    s.calm = std::max(s.calm - 0.06f * dt, 0.0f);
    s.anger *= std::exp(-0.693f * dt / (10.0f + 30.0f * s.trait(PsyTrait::Hot) + 10.0f * s.trait(PsyTrait::Stubborn)));
    s.sorrow *= std::exp(-0.693f * dt / 60.0f);
    const float usual = saturate(0.35f + 0.25f * s.trait(PsyTrait::Playful) - 0.25f * m_f.rain * (s.body.umbrella ? 0.3f : 1.0f) - 0.2f * s.need[(int)PsyNeed::Rest] - 0.15f * s.need[(int)PsyNeed::Time]);
    s.joy += (usual - s.joy) * dt / 90.0f;
    auto need = [&](PsyNeed n) -> float& { return s.need[(int)n]; };
    need(PsyNeed::Rest) = saturate(need(PsyNeed::Rest) + dt * (s.body.sits ? -0.010f : s.body.walks ? 0.0006f : 0.0009f) * (s.age > 60 ? 1.8f : 1.0f));
    need(PsyNeed::Food) = saturate(need(PsyNeed::Food) + 0.0001f * dt);
    need(PsyNeed::Shelter) = s.body.umbrella ? 0.1f * m_f.rain : saturate(m_f.rain + 0.6f * m_f.snow + (m_f.degrees < 2.0f ? 0.2f : 0.0f));
    need(PsyNeed::Company) = saturate(need(PsyNeed::Company) + dt * (s.mate ? -0.01f : 0.0007f * s.trait(PsyTrait::Sociable)));
    need(PsyNeed::Quiet) = saturate(m_loud * (1.0f - s.trait(PsyTrait::Sociable)) + 0.5f * s.trait(PsyTrait::Nervy) * m_loud);
    // Whoever is late gets later by standing about.
    need(PsyNeed::Time) = saturate(need(PsyNeed::Time) + dt * s.trait(PsyTrait::Hurried) * (s.body.walks ? -0.0004f : 0.0025f));
    need(PsyNeed::Fun) = saturate(need(PsyNeed::Fun) + 0.0006f * dt * s.trait(PsyTrait::Playful));
    need(PsyNeed::Safety) = s.fear;
}

} // namespace pm
