// ChatterMind.cpp - who the people are, what they notice and what they do about it.
// What they say is in ChatterTalk.cpp. See Chatter.h.
#include "Chatter.h"
#include "../world/LandHeight.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {

float unit(uint32_t a, uint32_t b) {
    uint32_t h = a * 2654435761u ^ (b + 0x9E3779B9u) * 2246822519u;
    h ^= h >> 15; h *= 3266489917u; h ^= h >> 13;
    return (float)(h >> 8) / 16777216.0f;
}
bool sound(const Vec3& p) { return std::isfinite(p.x + p.y + p.z) && std::fabs(p.x) < 1e5f && std::fabs(p.y) < 1e4f && std::fabs(p.z) < 1e5f; }
float over(const Vec3& p) { return p.y - Land::floorAt(p.x, p.z); }        // relief: far down a hill is not on another floor
float sane(float v, float lo, float hi, float other) { return std::isfinite(v) ? std::min(std::max(v, lo), hi) : other; }

// How they are made: the middle of each trait, 0..1, and how often one meets them.
struct Kind {
    const char* name;
    float often, man, woman;           // the share of each who can be this
    float from, to;                    // the hours they are mostly about
    float nerve, hurry, nosy, kind, joker, temper;
};
const Kind kKinds[kChatTypes] = {
    { "office worker", 1.7f, 1.0f, 1.0f,  7.0f, 21.0f, .40f, .75f, .35f, .40f, .03f, -.10f },
    { "tourist",       1.1f, 1.0f, 1.0f,  9.0f, 23.0f, .25f, .10f, .85f, .65f, .00f,  .50f },
    { "old lady",      0.8f, 0.0f, 1.0f,  7.0f, 20.0f, .60f, .10f, .90f, .80f, .02f,  .10f },
    { "old man",       0.8f, 1.0f, 0.0f,  7.0f, 21.0f, .70f, .05f, .70f, .60f, .10f,  .15f },
    { "student",       1.0f, 1.0f, 1.0f,  9.0f,  2.0f, .45f, .35f, .75f, .55f, .16f,  .20f },
    { "builder",       0.8f, 1.0f, 0.25f, 6.0f, 18.0f, .80f, .30f, .55f, .55f, .14f,  .15f },
    { "nurse",         0.6f, 0.6f, 1.0f,  0.0f, 24.0f, .85f, .55f, .45f, .95f, .03f,  .05f },
    { "hustler",       0.6f, 1.0f, 0.4f, 10.0f,  3.0f, .65f, .25f, .80f, .25f, .40f,  .25f },
    { "cab driver",    0.6f, 1.0f, 0.3f,  0.0f, 24.0f, .75f, .30f, .60f, .45f, .15f, -.15f },
    { "parent",        0.8f, 0.8f, 1.0f,  7.0f, 20.0f, .30f, .50f, .40f, .75f, .02f,  .10f },
    { "artist",        0.6f, 1.0f, 1.0f, 11.0f,  3.0f, .40f, .15f, .65f, .50f, .10f, -.05f },
    { "waiter",        0.6f, 1.0f, 1.0f, 10.0f,  2.0f, .60f, .45f, .50f, .55f, .08f,  .00f },
    { "courier",       0.6f, 1.0f, 0.6f,  7.0f, 20.0f, .65f, .95f, .30f, .40f, .06f,  .00f },
    { "doorman",       0.5f, 1.0f, 0.15f, 6.0f,  1.0f, .75f, .10f, .70f, .65f, .02f,  .20f } };

bool about(float h, float a, float b) { return a == 0.0f && b == 24.0f ? true : a <= b ? h >= a && h < b : h >= a || h < b; }
// Which order may take the place of which.
int rank(ChatDo d) {
    switch (d) {
    case ChatDo::HandsUp: return 7;
    case ChatDo::Flee: case ChatDo::Duck: return 6;
    case ChatDo::Call: return 4;
    case ChatDo::HelpUp: return 4;
    case ChatDo::Gather: case ChatDo::Film: case ChatDo::StepAside: return 3;
    case ChatDo::Stop: case ChatDo::Listen: case ChatDo::Hurry: return 2;
    case ChatDo::Look: return 1;
    default: return 0;
    }
}
// How far off each is noticed, metres.
constexpr float kFar[kChatWhats] = { 0, 0, 0, 0, 0, 30.0f, 0, 95.0f, 17.0f, 62.0f, 34.0f, 13.0f, 11.0f, 18.0f, 12.0f, 24.0f };
} // namespace

const char* Chatter::typeName(ChatType t) { return (int)t >= 0 && (int)t < kChatTypes ? kKinds[(int)t].name : "somebody"; }

void Chatter::init(uint32_t seed, const ChatterWay* way) {
    *this = Chatter();
    m_seed = seed; m_rng = seed * 2654435761u | 1u; m_way = way;
    for (double& t : m_spokenAt) t = -1e9;
}

void Chatter::meet(Mind& m, const ChatPerson& p) const {
    m = Mind();
    m.key = p.key; m.life = p.life; m.woman = p.woman;
    m.seed = (p.key * 2246822519u ^ p.life * 3266489917u ^ m_seed) | 1u;
    const uint16_t at = chatQuarter(p.pos.x, p.pos.z);
    float all = 0.0f, w[kChatTypes];
    for (int i = 0; i < kChatTypes; ++i) {
        const Kind& k = kKinds[i];
        const ChatType t = (ChatType)i;
        w[i] = k.often * (p.woman ? k.woman : k.man) * (about(m_f.hour, k.from, k.to) ? 1.0f : 0.06f);
        // Quarters have their own people.
        if (t == ChatType::Office && at & chatat::midtown) w[i] *= 1.9f;
        if (t == ChatType::Tourist) w[i] *= at & (chatat::midtown | chatat::park | chatat::river | chatat::breakwater) ? 1.6f
            : at & (chatat::yards | chatat::uptown) ? 0.3f : 0.8f;
        if (t == ChatType::Artist && at & (chatat::village | chatat::yards | chatat::cooperage)) w[i] *= 2.6f;
        if (t == ChatType::Builder && at & (chatat::west | chatat::yards | chatat::cooperage)) w[i] *= 1.8f;
        if (t == ChatType::Doorman) w[i] *= p.walks ? 0.15f : at & (chatat::east | chatat::midtown) ? 2.0f : 0.6f;
        if (t == ChatType::Courier) w[i] *= p.walks ? 1.3f : 0.4f;
        if (p.works && !(t == ChatType::Doorman || t == ChatType::Waiter)) w[i] = 0.0f;       // whoever sweeps the step belongs to it
        all += w[i];
    }
    float u = unit(m.seed, 1) * all;
    int pickd = 0;
    for (int i = 0; i < kChatTypes; ++i) { if (w[i] <= 0.0f) continue; pickd = i; if (u < w[i]) break; u -= w[i]; }
    m.type = (ChatType)pickd;
    const Kind& k = kKinds[pickd];
    auto near_ = [&](float middle, uint32_t n) { return std::min(std::max(middle + 0.5f * (unit(m.seed, n) + unit(m.seed, n + 50u) - 1.0f), 0.0f),
        1.0f); };
    m.nerve = near_(k.nerve, 2); m.hurry = near_(k.hurry, 3); m.nosy = near_(k.nosy, 4); m.kind = near_(k.kind, 5);
    m.joker = k.joker > 0.05f ? near_(k.joker, 6) : k.joker;
    m.temper = std::min(std::max(k.temper + 1.1f * (unit(m.seed, 7) + unit(m.seed, 8) - 1.0f) - 0.25f * m_f.rain, -1.0f), 1.0f);
    if (p.walks) m.hurry = std::min(m.hurry + 0.1f, 1.0f); else m.hurry *= 0.5f;
}

void Chatter::take(const ChatFeed& f, float dt) {
    for (auto& i : m_minds) i.second.there = false;
    const float his = over(f.player);
    if (f.people) for (const ChatPerson& p : *f.people) {
        if (!p.key || !sound(p.pos)) continue;
        const float level = lengthXZ(p.pos - f.player);
        if (level > kReach) continue;
        const float away = level + 2.0f * std::fabs(over(p.pos) - his);
        if (away > kReach) continue;
        const auto had = m_minds.find(p.key);
        Mind& m = had != m_minds.end() ? had->second : m_minds[p.key];
        if (had == m_minds.end() || m.life != p.life) meet(m, p);
        m.there = true; m.seen = f.seconds;
        m.pos = p.pos; m.yaw = sane(p.yaw, -100.0f, 100.0f, 0.0f); m.high = sane(p.high, 0.8f, 2.3f, 1.75f); m.away = away;
        // Whoever runs from something has let go of the telephone.
        m.walks = p.walks; m.sits = p.sits; m.calls = p.calls; m.umbrella = p.umbrella; m.works = p.works;
        m.pair = p.pair; m.role = p.role;
    }
    for (auto i = m_minds.begin(); i != m_minds.end();) {
        Mind& m = i->second;
        // Remembered for a while: the same person may come back round the corner.
        if (!m.there && (f.seconds - m.seen > 90.0 || m.key == 0)) { i = m_minds.erase(i); continue; }
        if (!m.there) { m.order.what = ChatDo::None; m.reporting = false; }
        m.fear = std::max(m.fear - 0.035f * dt, 0.0f);
        m.anger = std::max(m.anger - 0.02f * dt, 0.0f);
        ++i;
    }
    m_sort -= dt;
    if (m_sort <= 0.0f || m_near.empty()) {
        m_sort = 0.2f;
        m_near.clear();
        for (const auto& i : m_minds) if (i.second.there) m_near.push_back(i.first);
        std::sort(m_near.begin(), m_near.end(), [&](uint32_t a, uint32_t b) {
            const float x = m_minds.at(a).away, y = m_minds.at(b).away;
            return x != y ? x < y : a < b;
        });
    }
}

// ==================================== orders ====================================
int Chatter::doing(ChatDo what) const {
    int n = 0;
    for (const auto& i : m_minds) n += i.second.order.what == what;
    return n;
}

void Chatter::give(Mind& m, ChatDo what, const Vec3& at, float seconds, float pace, float room) {
    const bool busy = m.order.what != ChatDo::None && m_f.seconds < m.until;
    if (busy && rank(m.order.what) > rank(what)) return;
    if (m.key == m_partner && rank(what) < rank(ChatDo::Flee) && what != ChatDo::Stop) return;
    if (m.sits && (what == ChatDo::StepAside || what == ChatDo::Gather || what == ChatDo::HelpUp)) what = ChatDo::Look;
    if (busy && m.order.what == what && (what == ChatDo::Flee || what == ChatDo::HandsUp || what == ChatDo::Duck || what == ChatDo::Stop)) {
        // The same again: go on with it, rather than begin anew.
        m.order.target = at;
        m.until = std::max(m.until, m_f.seconds + (double)seconds);
        m.order.seconds = (float)(m.until - m.order.since);
        return;
    }
    if (m.reporting && what != ChatDo::Call) m.reporting = false;
    m.order = ChatOrder();
    m.order.key = m.key; m.order.life = m.life; m.order.what = what; m.order.target = at;
    m.order.seconds = seconds; m.order.pace = pace; m.order.room = room;
    // Nobody jumps in the same instant as everybody else.
    // pushed, one feels it at once
    const float slow = what == ChatDo::Stop && m.key == m_partner ? 0.0f : what == ChatDo::StepAside ? 0.4f : 1.0f;
    const float late = slow * (0.08f + 0.35f * roll() + 0.25f * m.nerve * roll());
    m.order.since = m_f.seconds + late;
    m.order.number = ++m_number;
    m.until = m.order.since + seconds;
    if (what > ChatDo::Look && what != ChatDo::Hurry) hush(m.key);
    ++counts.orders;
}

void Chatter::after(Mind& m) {
    const ChatDo was = m.order.what;
    const Vec3 at = m.order.target;
    m.order.what = ChatDo::None;
    if (was == ChatDo::Call && m.reporting) {
        m.reporting = false;
        m.report.caller = m.pos;
        m_reports.push_back(m.report);
        return;
    }
    const bool danger = was == ChatDo::Flee || was == ChatDo::Duck || was == ChatDo::HandsUp;
    if (!danger) return;
    // Up from the ground, and away while it is quiet: nobody strolls on.
    if (was == ChatDo::Duck && m_f.seconds - m.at[(int)ChatWhat::Shot] < 40.0 && lengthXZ(m.pos - at) < 40.0f) {
        give(m, ChatDo::Flee, at, 5.0f + 4.0f * roll(), 2.3f); return; }
    if (m_f.seconds - m_shock < 5.0 && lengthXZ(m.pos - m_shockAt) < 40.0f && was != ChatDo::Flee) { give(m, ChatDo::Flee, m_shockAt, 9.0f, 3.2f);
        return; }
    if (was != ChatDo::HandsUp || !m_f.aiming) {
        const bool rung = doing(ChatDo::Call) >= 2;
        if (!rung && roll() < 0.15f + 0.35f * m.kind && m.type != ChatType::Hustler && lengthXZ(m.pos - m_f.player) > 9.0f) {
            m.reporting = true;
            m.report = ChatReport();
            m.report.what = m_f.seconds - m.at[(int)ChatWhat::Shot] < 60.0 ? ChatWhat::Shot : ChatWhat::Gun;
            m.report.where = at; m.report.player = m.known > 0.0;
            m.report.size = 1.0f;
            give(m, ChatDo::Call, at, 9.0f + 4.0f * roll());
            if (say(m, ChatOn::CallPolice, ChatTone::Phone, 5.0f, 16.0f)) m.report.words = m_speech.back().text;
        } else if (roll() < 0.4f) say(m, ChatOn::Safe, ChatTone::Plain, 4.0f);
    }
}

// ==================================== events ====================================
void Chatter::happened(ChatWhat what, const Vec3& pos, float size, bool player, uint32_t who) {
    if ((int)what < 0 || what >= ChatWhat::Count || !sound(pos)) return;
    size = sane(size, 0.0f, 1.0f, 0.5f);
    // A burst is one fright, and a siren that goes on is one siren.
    const double same = what == ChatWhat::Siren || what == ChatWhat::Music || what == ChatWhat::Police ? 4.0 : what == ChatWhat::Horn ? 1.5
        : what == ChatWhat::Down ? 6.0 : 0.5;
    for (Event& e : m_events)
        if (e.what == what && m_f.seconds - e.at < same && lengthXZ(e.pos - pos) < (what == ChatWhat::Siren ? 60.0f : 9.0f) &&
            (what > ChatWhat::Famous || e.who == who)) {
            e.size = std::max(e.size, size);
            if (what == ChatWhat::Shot) { m_shock = m_f.seconds; m_shockAt = pos; }
            return;
        }
    if (m_events.size() > 64) m_events.erase(m_events.begin());
    m_events.push_back({ what, pos, size, player, who, m_f.seconds, ++m_number, false });
    ++counts.events;
}

void Chatter::watch(float dt) {
    const Vec3 at = m_f.player;
    const float speed = lengthXZ(m_f.velocity);
    // The rain begins, wherever the player is.
    if (m_f.rain > 0.12f && m_rainWas <= 0.12f && !m_first) happened(ChatWhat::Rain, at, m_f.rain);
    m_rainWas = m_f.rain > 0.12f ? m_f.rain : m_f.rain < 0.03f ? 0.0f : m_rainWas;
    if (!m_f.afoot) return;
    const Vec3 look = normalizeSafe(m_f.look, Vec3(0, 0, 1)), flat = normalizeSafe(Vec3(look.x, 0, look.z), Vec3(0, 0, 1));
    for (uint32_t k : m_near) {
        Mind* p = find(k);
        if (!p || !p->there) continue;
        Mind& m = *p;
        if (m.away > 17.0f) break;
        auto since = [&](ChatWhat w) { return m_f.seconds - m.at[(int)w]; };
        const Vec3 to = m.pos - at;
        const float d = std::max(lengthXZ(to), 0.01f);
        if (std::fabs(over(m.pos) - over(at)) > 1.6f) continue;
        const Vec3 dir = Vec3(to.x, 0, to.z) * (1.0f / d);
        const Vec3 face(std::sin(m.yaw), 0, std::cos(m.yaw));
        const bool running = m.order.what == ChatDo::Flee || m.order.what == ChatDo::Duck;
        // A gun first, because after it nothing else matters.
        if (m_f.armed) {
            const Vec3 eye = normalizeSafe(m.pos + Vec3(0, 1.1f, 0) - (at + Vec3(0, 1.5f, 0)), dir);
            const bool at_me = m_f.aiming && dot(look, eye) > 0.978f && d < 15.0f;
            if (at_me && since(ChatWhat::Gun) > 0.4) { m.at[(int)ChatWhat::Gun] = m_f.seconds - 13.0;
                happened(ChatWhat::Gun, at, 1.0f, true, m.key); }
            else if (since(ChatWhat::Gun) > 14.0 && (d < 4.0f || (d < 15.0f && dot(face, dir) < -0.2f))) happened(ChatWhat::Gun, at, m_f.aiming
                ? 0.7f : 0.35f, true, m.key);
        }
        if (running || m.key == m_partner) { m.stared = m.blocked = 0.0f; continue; }
        if (d < 0.62f && (speed > 0.5f || m.walks) && since(ChatWhat::Bump) > 1.6) { happened(ChatWhat::Bump, at, std::min(speed / 4.0f, 1.0f),
            true, m.key); continue; }
        // Eye to eye for longer than is polite.
        const bool eyes = d > 0.9f && d < 4.5f && speed < 0.3f && dot(flat, dir) > 0.985f && !m_f.quiet;
        m.stared = eyes ? m.stared + dt : std::max(m.stared - 2.0f * dt, 0.0f);
        if (m.stared > 4.0f + 3.0f * m.nerve && since(ChatWhat::Stare) > 40.0) { m.stared = 0.0f; happened(ChatWhat::Stare, at, 0.5f, true, m.key); }
        if (speed > 4.2f && d < 4.0f && since(ChatWhat::Rush) > 45.0) { m.at[(int)ChatWhat::Rush] = m_f.seconds;
            if (roll() < 0.3f) happened(ChatWhat::Rush, at, 0.4f, true, m.key); }
        const bool shut = m.walks && d < 1.35f && speed < 0.35f && dot(face, dir) < -0.75f;
        m.blocked = shut ? m.blocked + dt : 0.0f;
        if (m.blocked > 1.1f && since(ChatWhat::Block) > 20.0) { m.blocked = 0.0f; happened(ChatWhat::Block, at, 0.4f, true, m.key); }
        if (m_f.known > 0.12f && !m_f.armed && d < 6.5f && m.known == 0.0 && dot(face, dir) < -0.3f) {
            m.known = m_f.seconds;                               // they think about it once
            if (roll() < 0.45f * m_f.known) happened(ChatWhat::Famous, at, m_f.known, true, m.key);
        }
    }
}

void Chatter::spread(const Event& e) {
    if (e.who) {                                                 // it happened to one person
        if (Mind* m = find(e.who)) if (m->there) react(*m, e, lengthXZ(m->pos - e.pos), e.size);
        return;
    }
    const float reach = kFar[(int)e.what] * (e.what == ChatWhat::Crash ? 0.5f + 0.5f * e.size : 1.0f);
    if (reach <= 0.0f) return;
    const float high = over(e.pos);
    for (uint32_t k : m_near) {
        Mind* m = find(k);
        if (!m || !m->there) continue;
        const float d = lengthXZ(m->pos - e.pos) + 2.0f * std::fabs(over(m->pos) - high);
        if (d < reach) react(*m, e, d, e.size * (1.0f - d / reach));
    }
}

void Chatter::scared(Mind& m, const Event& e, float d) {
    m.fear = std::min(m.fear + 1.15f - 0.5f * m.nerve, 1.0f);
    if (e.player) m.known = m_f.seconds;                          // they have seen whose doing it was
    const bool old = m.type == ChatType::OldLady || m.type == ChatType::OldMan;
    const float pace = old ? 1.7f : 2.9f + 1.1f * unit(m.seed, 12), u = roll();
    if (m.sits || u < (old ? 0.45f : 0.20f)) give(m, ChatDo::Duck, e.pos, 5.0f + 5.0f * roll());
    else give(m, ChatDo::Flee, e.pos, 8.0f + 9.0f * roll() + std::max(0.0f, 20.0f - d) * 0.25f, pace);
}

// Somebody's bad day: how near they go to it, and what they do when they are there.
void Chatter::curious(Mind& m, const Event& e, float d, float strong) {
    if (m.fear > 0.35f) return;
    const float u = roll();
    const bool phone = m.type == ChatType::Student || m.type == ChatType::Tourist || m.type == ChatType::Hustler;
    if (u < 0.10f + (phone ? 0.22f : 0.06f) && doing(ChatDo::Film) < 3 && d < 22.0f) {
        give(m, ChatDo::Film, e.pos, 7.0f + 9.0f * roll());
        if (d < 14.0f) say(m, ChatOn::Film, ChatTone::Plain, 9.0f);
    } else if (u < 0.25f + 0.6f * m.nosy - 0.3f * m.hurry && doing(ChatDo::Gather) < 9 && d < 34.0f) {
        give(m, ChatDo::Gather, e.pos, 14.0f + 22.0f * roll() * m.nosy, 1.25f, 5.0f + 3.5f * unit(m.seed, 13));
    } else give(m, ChatDo::Look, e.pos, 1.5f + 3.0f * strong + 2.0f * roll());
}

void Chatter::react(Mind& m, const Event& e, float d, float strong) {
    const int w = (int)e.what;
    const double ago = m_f.seconds - m.at[w];
    m.at[w] = m_f.seconds;
    m.noticed |= 1u << w;
    auto ring = [&](ChatOn words) {                              // to whoever answers there
        if (doing(ChatDo::Call) >= 2 || m.sits) return false;
        give(m, ChatDo::Call, e.pos, 9.0f + 4.0f * roll());
        if (m.order.what != ChatDo::Call) return false;
        if (words == ChatOn::CallPolice) {
            m.report = ChatReport();
            m.report.what = e.what; m.report.where = e.pos; m.report.size = e.size; m.report.player = e.player;
            m.reporting = true;
        }
        if (say(m, words, ChatTone::Phone, 6.0f, 17.0f)) m.report.words = m_speech.back().text;
        return true;
    };
    switch (e.what) {
    case ChatWhat::Bump:
        m.bumps = ago < 25.0 ? m.bumps + 1 : 1;
        m.temper = std::max(m.temper - 0.12f, -1.0f);
        m.anger = std::min(m.anger + 0.18f + 0.1f * e.size, 1.0f);
        give(m, ChatDo::StepAside, e.pos, 1.3f + 0.8f * roll());
        // Not everybody says something. In this city it would never end.
        if (m.bumps > 1 || roll() < 0.62f + 0.3f * e.size) say(m, m.bumps > 1 ? ChatOn::BumpAgain : ChatOn::Bump, ChatTone::Plain, 1.0f);
        break;
    case ChatWhat::Stare:
        give(m, ChatDo::Look, e.pos, 2.5f);
        say(m, ChatOn::Stare, ChatTone::Plain, 6.0f);
        if (m.nerve < 0.35f) give(m, ChatDo::Hurry, e.pos, 12.0f, 1.3f);
        break;
    case ChatWhat::Rush:
        give(m, ChatDo::Look, e.pos, 1.8f);
        say(m, ChatOn::Rush, ChatTone::Plain, 7.0f);
        break;
    case ChatWhat::Block:
        say(m, ChatOn::Block, ChatTone::Plain, 4.0f);
        give(m, ChatDo::StepAside, e.pos, 0.9f);
        break;
    case ChatWhat::Gun:
        if (e.player) m.known = m_f.seconds;
        if (e.size >= 1.0f) {                                    // it is pointed at them
            m.fear = 1.0f;
            const bool rang = m.reporting;
            if (m.order.what == ChatDo::Flee && d > 8.0f) break;     // too far on their way to be told anything
            give(m, ChatDo::HandsUp, e.pos, 3.5f + 1.5f * roll());
            say(m, rang ? ChatOn::HangUp : ChatOn::HandsUp, ChatTone::Loud, rang ? 0.0f : 3.0f);
            break;
        }
        m.fear = std::min(m.fear + 0.45f * (1.2f - m.nerve), 1.0f);
        if (m.fear > 0.45f && roll() < 0.6f) give(m, ChatDo::Flee, e.pos, 7.0f + 6.0f * roll(), 2.4f);
        else if (d > 7.0f && roll() < 0.25f && ring(ChatOn::CallPolice)) break;
        else give(m, d < 4.0f ? ChatDo::StepAside : ChatDo::Look, e.pos, 2.5f);
        say(m, ChatOn::Gun, d < 5.0f ? ChatTone::Plain : ChatTone::Quiet, 3.5f);
        break;
    case ChatWhat::Shot:
        m_shock = m_f.seconds; m_shockAt = e.pos;
        if (d < 46.0f) {
            if (e.player && m_f.aiming && d < 4.0f && roll() < 0.6f) { m.fear = 1.0f; give(m, ChatDo::HandsUp, e.pos, 4.0f);
                say(m, ChatOn::HandsUp, ChatTone::Loud, 2.5f); break; }
            scared(m, e, d);
            if (roll() < 0.45f) say(m, ChatOn::Shot, ChatTone::Loud, 0.8f, 24.0f);
        } else {
            m.fear = std::min(m.fear + 0.2f, 1.0f);
            give(m, ChatDo::Look, e.pos, 2.0f + roll());
            if (roll() < 0.4f) say(m, ChatOn::ShotFar, ChatTone::Quiet, 7.0f);
        }
        break;
    case ChatWhat::Fist:
        if (ago < 7.0 && m.order.what != ChatDo::None) break;
        if (d < 3.0f) { m.fear = std::min(m.fear + 0.3f, 1.0f); give(m, ChatDo::StepAside, e.pos, 2.0f); }
        else if (m.nerve < 0.3f && roll() < 0.5f) give(m, ChatDo::Hurry, e.pos, 14.0f, 1.45f);
        else if (e.size > 0.5f && roll() < 0.10f + 0.12f * m.kind && ring(ChatOn::CallPolice)) break;
        else curious(m, e, d, strong);
        if (roll() < 0.35f) say(m, ChatOn::Fist, ChatTone::Loud, 2.8f, 18.0f);
        break;
    case ChatWhat::Crash:
        if (d < 5.0f && e.size > 0.35f) { m.fear = std::min(m.fear + 0.5f, 1.0f); give(m, ChatDo::StepAside, e.pos, 2.0f); }
        else if (e.size > 0.45f && d < 26.0f && m.kind > 0.5f && roll() < 0.18f && ring(ChatOn::Ambulance)) break;
        else if (e.size > 0.25f) curious(m, e, d, strong);
        else give(m, ChatDo::Look, e.pos, 1.6f);
        if (roll() < 0.4f) {
            if (d > 24.0f) say(m, ChatOn::CrashFar, ChatTone::Plain, 6.0f);
            else say(m, e.player && roll() < 0.6f ? ChatOn::Driver : ChatOn::Crash, ChatTone::Loud, 2.6f, 20.0f);
        }
        break;
    case ChatWhat::Siren:
        if (ago < 60.0) break;
        if (roll() < 0.5f) give(m, ChatDo::Look, e.pos, 1.5f + 1.5f * roll());
        if (roll() < 0.12f) say(m, ChatOn::Siren, ChatTone::Plain, 14.0f);
        break;
    case ChatWhat::Horn:
        if (ago < 30.0) break;
        if (roll() < 0.45f + 0.4f * (1.0f - m.nerve)) give(m, ChatDo::Look, e.pos, 1.0f + roll());
        if (roll() < 0.25f) say(m, ChatOn::Horn, ChatTone::Loud, 11.0f);
        break;
    case ChatWhat::Rain:
        if (m.walks && !m.umbrella && roll() < 0.6f) give(m, ChatDo::Hurry, m.pos, 40.0f + 40.0f * roll(), 1.18f + 0.2f * roll());
        if (roll() < 0.3f) say(m, ChatOn::Rain, ChatTone::Plain, 3.5f);
        break;
    case ChatWhat::PavementCar:
        if (d < 8.0f) {
            m.fear = std::min(m.fear + 0.6f, 1.0f); m.anger = std::min(m.anger + 0.4f, 1.0f);
            give(m, d < 4.5f ? ChatDo::Flee : ChatDo::StepAside, e.pos, d < 4.5f ? 2.8f : 1.8f, 3.4f);
        } else give(m, ChatDo::Look, e.pos, 2.2f);
        if (roll() < 0.6f) say(m, ChatOn::PavementCar, ChatTone::Loud, 1.6f, 20.0f);
        break;
    case ChatWhat::Down:
        if (m.fear > 0.3f || ago < 20.0) break;
        if (d < 12.0f && !doing(ChatDo::HelpUp) && roll() < 0.10f + 0.5f * m.kind * m.kind) {
            give(m, ChatDo::HelpUp, e.pos, 9.0f + 0.7f * d, 1.7f, 0.75f);
            if (m.order.what == ChatDo::HelpUp) say(m, m.type == ChatType::Nurse ? ChatOn::Down : ChatOn::HelpUp, ChatTone::Plain, 5.0f);
        } else if (d < 15.0f && m.kind > 0.4f && roll() < 0.12f && ring(ChatOn::Ambulance)) break;
        else { curious(m, e, d, strong); if (roll() < 0.25f) say(m, ChatOn::Down, ChatTone::Plain, 4.0f); }
        break;
    case ChatWhat::Music:
        if (ago < 150.0 || m.fear > 0.1f) break;
        if (roll() < 0.35f * (1.0f - m.hurry) + 0.05f && doing(ChatDo::Listen) < 5) give(m, ChatDo::Listen, e.pos, 8.0f + 14.0f * roll());
        if (roll() < 0.12f) say(m, ChatOn::Music, ChatTone::Plain, 16.0f);
        break;
    case ChatWhat::Famous:
        if (m.type != ChatType::Office && roll() < 0.35f && doing(ChatDo::Film) < 2) give(m, ChatDo::Film, e.pos, 5.0f);
        else give(m, ChatDo::Look, e.pos, 3.5f);
        say(m, ChatOn::Famous, m.nerve < 0.4f ? ChatTone::Quiet : ChatTone::Plain, 13.0f);
        break;
    case ChatWhat::Police:
        if (ago < 45.0) break;
        give(m, m.type == ChatType::Hustler ? ChatDo::Hurry : ChatDo::Look, e.pos, m.type == ChatType::Hustler ? 15.0f : 2.5f, 1.4f);
        if (roll() < 0.12f) say(m, ChatOn::Police, ChatTone::Quiet, 13.0f);
        break;
    default: break;
    }
}

// ==================================== a frame ====================================
void Chatter::update(const ChatFeed& given, float dt) {
    dt = sane(dt, 0.0f, 0.25f, 0.0f);
    ChatFeed f = given;
    f.seconds = std::isfinite(f.seconds) ? std::max(f.seconds, m_f.seconds) : m_f.seconds + dt;
    f.hour = sane(f.hour, 0.0f, 23.999f, 12.0f);
    f.rain = sane(f.rain, 0.0f, 1.0f, 0.0f); f.snow = sane(f.snow, 0.0f, 1.0f, 0.0f);
    f.degrees = sane(f.degrees, -60.0f, 60.0f, 15.0f); f.wind = sane(f.wind, 0.0f, 80.0f, 0.0f); f.known = sane(f.known, 0.0f, 1.0f, 0.0f);
    if (!sound(f.player)) f.player = m_f.player;
    if (!sound(f.velocity)) f.velocity = Vec3();
    if (!sound(f.look) || lengthSq(f.look) < 1e-6f) f.look = Vec3(0, 0, 1);
    m_f = f;
    take(m_f, dt);
    watch(dt);
    m_f.people = nullptr;                                         // theirs, and only for the length of this call

    // By number, for an event may be followed by another one while they are told.
    for (size_t i = 0; i < m_events.size(); ++i) if (!m_events[i].warned) { m_events[i].warned = true; const Event e = m_events[i]; spread(e); }
    m_events.erase(std::remove_if(m_events.begin(), m_events.end(), [&](const Event& e) { return m_f.seconds - e.at > 6.0; }), m_events.end());

    for (auto& i : m_minds) { Mind& m = i.second; if (m.order.what != ChatDo::None && m_f.seconds >= m.until) after(m); }
    partner(dt);
    tellNews();
    small(dt);
    goOn();

    for (ChatSpeech& s : m_speech) {
        s.age += dt;
        const Mind* m = find(s.key);
        if (m && m->there && m->life == s.life) {
            // Down on the ground, the words are down there, too.
            const float high = m->order.what == ChatDo::Duck ? 0.62f : m->sits ? 0.78f : 1.0f;
            s.head = m->pos + Vec3(0, m->high * high + 0.16f, 0);
            s.away = m->away;
        } else s.age = s.lasts;
    }
    m_speech.erase(std::remove_if(m_speech.begin(), m_speech.end(), [](const ChatSpeech& s) { return s.age >= s.lasts || s.away > s.carry + 6.0f;
        }), m_speech.end());

    m_orders.clear();
    for (const auto& i : m_minds) if (i.second.there && i.second.order.what != ChatDo::None &&
        m_f.seconds >= i.second.order.since) m_orders.push_back(i.second.order);
    m_first = false;
}

bool Chatter::takeReport(ChatReport& r) {
    if (m_reports.empty()) return false;
    r = m_reports.front();
    m_reports.erase(m_reports.begin());
    return true;
}

} // namespace pm
