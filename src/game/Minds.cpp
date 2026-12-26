#include "Minds.h"
#include "CityFleet.h"
#include "FolkPlan.h"
#include "MindsRegulars.h"
#include "SoulLegs.h"
#include "../world/NewYork.h"
#include "../world/Roads.h"
#include "../world/Sidewalks.h"
#include "../world/StandTops.h"
#include <algorithm>
#include <chrono>
#include <cmath>

namespace pm {
using folk::mix;
using folk::unit;
namespace {
constexpr float kEach = 0.2f;                     // seconds between two looks at how many there are
constexpr float kFull = 800.0f;                   // metres of busy pavement within the reach that make a full street
double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
Vec3 heading(float yaw) { return Vec3(std::sin(yaw), 0, std::cos(yaw)); }
} // namespace

Minds::Minds() : m_regulars(std::make_unique<MindsRegulars>()) {}
Minds::~Minds() = default;

void Minds::init(const NewYork& city, const RoadNet& roads, WalkNet& walk, const StandTops& tops, const NyDetail& detail, const CityFleet* fleet, uint32_t seed) {
    m_roads = &roads; m_walk = &walk; m_tops = &tops; m_seed = seed;
    m_net.build(city, tops, walk, roads);
    m_places.build(city, detail, m_net, fleet, mix(seed, 1));
    m_regulars->build(m_net, m_places, mix(seed, 2));
    m_people.clear(); m_by.clear(); m_held.clear();
    m_cells.assign(64 * 64, {});
    m_used.clear();
    m_fresh = true;
}

const char* Minds::nameOf(uint32_t key) const {
    if (m_legs) { const int s = m_legs->soulOf(key); if (s >= 0) return m_legs->souls().at(s).first; }
    const uint32_t n = key - MindsRegulars::keyOf(0);
    return n < (uint32_t)m_regulars->all().size() ? m_regulars->at((int)n).name : nullptr;
}

bool Minds::looked(const Vec3& p) const {
    const Vec3 d = mindReal(p) + Vec3(0, 0.9f, 0) - m_eye;
    const float l = length(d);
    if (l > farOff) return false;
    if (l < 2.0f) return true;
    return dot(d, m_f.fwd) > l * (m_f.cosView - std::min(0.35f, 1.2f / l));
}

// How full a street is, 0..1; the same line of thought as for everybody else out of doors.
float Minds::share(float hour, float rain) const {
    FolkRoom r;
    r.kind = FolkHall::Street;
    return folkCrowd(r, FolkJob::Stand, hour, rain);
}

// ---- what there is round here ------------------------------------------------------------
void Minds::crowdHere() {
    if (lengthXZ(m_f.eye - m_hereAt) < 12.0f) return;
    m_hereAt = m_f.eye;
    m_net.near_(m_f.eye, reach, m_near);
    m_ground = 0.0f;
    for (int i : m_near) {
        const MindStrip& w = m_net.strip(i);
        if (m_net.pieceLong(m_net.piece(i)) < 1000.0f) continue;
        for (float s = 4.0f; s < w.long_; s += 8.0f) if (lengthXZ(w.at(s) - m_f.eye) < reach) m_ground += 8.0f * w.busy;
    }
    for (auto& k : m_here) k.clear();
    std::vector<int> all;
    m_places.around(m_f.eye, reach - 5.0f, all);
    for (int i : all) m_here[(int)m_places.at(i).kind].push_back(i);
}

void Minds::sort() {
    for (int c : m_used) m_cells[(size_t)c].clear();
    m_used.clear();
    for (size_t i = 0; i < m_people.size(); ++i) {
        if (m_people[i]->hidden) continue;
        const int c = cellOf(m_people[i]->pos.x, m_people[i]->pos.z);
        if (m_cells[(size_t)c].empty()) m_used.push_back(c);
        m_cells[(size_t)c].push_back((int)i);
    }
}

// ---- somebody new ----------------------------------------------------------------------------
void Minds::dress(MindPerson& p) const {
    const uint32_t s = p.seed;
    const float tall = unit(s, 33) + unit(s, 34) - 1.0f;
    p.scale = p.child ? 0.63f + 0.22f * unit(s, 35) : p.woman ? 0.915f + 0.063f * tall : 0.985f + 0.07f * tall;
    if (p.old) p.scale *= 0.975f;
    p.umbrella = m_f.rain > 0.15f && !p.child && !p.pram && !p.dog && p.role != MindRole::Jogger && unit(s, 44) < 0.72f;
}

MindPerson* Minds::born(MindRole role, uint32_t seed) {
    m_people.push_back(std::make_unique<MindPerson>());
    MindPerson& p = *m_people.back();
    ++m_next;
    p.key = 0x40000000u | (m_next & 0x0FFFFFFFu); p.life = 1;
    p.seed = mix(seed, 32); p.looks = p.seed; p.rng = p.seed | 1u; p.role = role;
    m_by[p.key] = &p;
    ++counts.born;
    const uint32_t s = p.seed;
    p.woman = unit(s, 31) < 0.5f;
    p.nerve = unit(s, 36); p.nosy = unit(s, 37);
    p.lane = 0.50f + 0.46f * std::sqrt(unit(s, 45));                                     // to the right of the pavement
    float pace = 1.28f + 0.36f * unit(s, 41);
    switch (role) {
    case MindRole::Office:   pace = 1.42f + 0.34f * unit(s, 41); break;
    case MindRole::Tourist:  pace = 1.02f + 0.24f * unit(s, 41); p.nosy = 0.5f + 0.5f * p.nosy; p.nerve *= 0.55f; break;
    case MindRole::Couple:   pace = 0.98f + 0.24f * unit(s, 41); break;
    case MindRole::Friends:  pace = 1.12f + 0.24f * unit(s, 41); break;
    case MindRole::Elder:    pace = 0.78f + 0.26f * unit(s, 41); p.old = true; p.nerve *= 0.3f; break;
    case MindRole::Parent:   pace = 1.02f + 0.20f * unit(s, 41); p.nerve *= 0.4f; break;
    case MindRole::Pupil:    p.child = true; pace = 1.10f + 0.40f * unit(s, 41); break;
    case MindRole::Nanny:    pace = 1.05f + 0.20f * unit(s, 41); p.pram = true; p.woman = unit(s, 31) < 0.75f; break;
    case MindRole::DogWalker: pace = 1.05f + 0.25f * unit(s, 41); p.dog = true; break;
    case MindRole::Courier:  pace = 1.50f + 0.25f * unit(s, 41); p.nerve = 0.5f + 0.5f * p.nerve; break;
    default: break;
    }
    p.pace = pace;
    const float u = unit(s, 43);
    switch (role) {
    case MindRole::Office:  p.carry = u < 0.40f ? FolkCarry::Case : u < 0.55f ? FolkCarry::Phone : u < 0.66f ? FolkCarry::Bag : FolkCarry::Free; break;
    case MindRole::Courier: p.carry = FolkCarry::Paper; break;                            // the carton under the arm
    case MindRole::Shopper: p.carry = u < 0.4f ? FolkCarry::Bag : FolkCarry::Free; p.bags = u < 0.4f ? 1 : 0; break;
    case MindRole::Nanny: case MindRole::DogWalker: case MindRole::Jogger: case MindRole::Pupil: case MindRole::Parent: break;
    default: p.carry = u < 0.62f ? FolkCarry::Free : u < 0.78f ? FolkCarry::Phone : u < 0.94f ? FolkCarry::Bag : FolkCarry::Cup; break;
    }
    dress(p);
    return &p;
}

// Where the first step is taken: out of a door, up the stairs, or somewhere along the
// way where nobody is looking.
bool Minds::startAt(MindPerson& p, bool fresh) {
    const uint32_t n = mix(p.seed, 0xA11u);
    auto from = [&](MindPlace k, uint32_t m) {
        const std::vector<int>& l = m_here[(int)k];
        if (l.empty()) return -1;
        for (uint32_t i = 0; i < 4; ++i) {
            const int q = l[mix(n, m * 8u + i) % l.size()];
            const MindSpot& s = m_places.at(q);
            if (s.weight < 1.5f && l.size() > 6 && unit(n, m * 8u + i + 90u) > 0.55f) continue;                  // rather the door that is really there
            if (!s.open(m_f.hour) || m_net.pieceLong(m_net.piece(s.on.strip)) < 1000.0f) continue;
            const auto last = m_doorAt.find(q);
            if (last != m_doorAt.end() && m_f.seconds < last->second + (k == MindPlace::Stairs ? -3.0 : 5.0)) continue;
            return q;
        }
        return -1;
    };
    const float u = unit(n, 1);
    if (!fresh && u < 0.62f) {
        int q = -1;
        const float h = m_f.hour;
        const bool up = !p.pram && !p.dog && p.role != MindRole::Jogger && unit(n, 2) < (p.role == MindRole::Office && h < 11.0f ? 0.75f : p.role == MindRole::Tourist ? 0.5f : 0.22f);
        if (up) q = from(MindPlace::Stairs, 1);
        if (q < 0)
            switch (p.role) {
            case MindRole::Office:  if (h > 10.0f) q = from(MindPlace::Office, 2); break;
            case MindRole::Worker:  if (h > 10.0f) q = from(MindPlace::Works, 3); break;
            case MindRole::Shopper: q = from(MindPlace::Shop, 4); if (q >= 0) { ++p.bags; if (p.carry == FolkCarry::Free) p.carry = FolkCarry::Bag; } break;
            case MindRole::Owl:     q = from(MindPlace::Bar, 5); break;
            case MindRole::Parent: case MindRole::Pupil: if (h > 13.0f && h < 16.5f) q = from(MindPlace::School, 6); break;
            case MindRole::Friends: case MindRole::Couple: q = from(unit(n, 3) < 0.5f ? MindPlace::Eatery : MindPlace::Bar, 7); break;
            case MindRole::Courier: q = from(MindPlace::Works, 8); break;
            case MindRole::Tourist: q = from(MindPlace::Hall, 9); break;
            default: break;
            }
        if (q < 0) q = from(MindPlace::House, 10);
        if (q >= 0) {
            const MindSpot& s = m_places.at(q);
            const bool stairs = s.kind == MindPlace::Stairs;
            double& at = m_doorAt[q];
            const double when = std::max(m_f.seconds, at + (stairs ? 0.95 : 1.2));
            at = when;
            MindTask t;
            t.what = stairs ? MindDo::Up : MindDo::Leave; t.place = q;
            p.plan.push_back(t);
            p.clock = -(float)(when - m_f.seconds);
            p.hidden = true; p.inside = stairs ? -1 : q;
            p.pos = s.in;
            return plan(p, q);
        }
    }
    // In the middle of something.
    if (fresh && u < 0.24f && p.role != MindRole::Jogger && !p.pram && !p.dog && p.role != MindRole::Pupil) {
        static const MindPlace kThere[] = { MindPlace::Bench, MindPlace::Nook, MindPlace::Window, MindPlace::Sight, MindPlace::Stop, MindPlace::Bench, MindPlace::Stall, MindPlace::Nook };
        const MindPlace k = kThere[mix(n, 4) % 8u];
        const int q = (k == MindPlace::Bench || k == MindPlace::Sight) && m_f.rain > 0.3f ? -1 : from(k, 11);
        if (q >= 0 && !holder(q, 0) && (k != MindPlace::Stop || (m_f.hour > 5.5f && m_f.hour < 23.5f))) {
            const MindSpot& s = m_places.at(q);
            bool full = keptOut(s.at, 0.3f);
            nearTo(s.at, [&](const MindPerson& o) { full |= &o != &p && lengthXZ(o.pos - s.at) < 0.8f; });
            if (!full) {
                goTo(p, q, k == MindPlace::Stop ? 30.0f + 90.0f * unit(n, 5) : 15.0f + 90.0f * unit(n, 5));
                p.plan.erase(p.plan.begin());                                         // there already
                p.pos = s.at; p.yaw = s.yaw(); p.block = m_net.blockAt(p.pos);
                if (p.plan.back().last) return true;
                return plan(p, q);
            }
        }
    }
    // On the way.
    for (uint32_t k = 0; k < 14; ++k) {
        if (m_near.empty()) return false;
        const uint32_t m = mix(n, 100u + k);
        const int i = m_near[m % m_near.size()];
        const MindStrip& w = m_net.strip(i);
        if (w.kind == MindGround::Crossing || w.kind == MindGround::Joint || unit(m, 1) > w.busy * std::min(1.0f, w.long_ / 90.0f) + 0.02f || m_net.pieceLong(m_net.piece(i)) < 1000.0f) continue;
        const float s = 1.0f + (w.long_ - 2.0f) * unit(m, 2);
        const MindRoom r = w.roomAt(s);
        const Vec3 q = w.at(s, lerpf(-r.left, r.right, 0.1f + 0.8f * unit(m, 3)));
        const float d = lengthXZ(q - m_f.eye);
        if (d > reach + 12.0f || (!fresh && looked(q)) || !m_net.free(q, 0.26f) || keptOut(q, 0.4f)) continue;
        if (m_f.afoot && lengthXZ(q - m_f.player) < 1.2f) continue;
        bool full = false;
        nearTo(q, [&](const MindPerson& o) { full |= &o != &p && lengthXZ(o.pos - q) < 0.85f; });
        if (full) continue;
        p.pos = q; p.block = w.block;
        p.yaw = std::atan2(w.dir.x, w.dir.z) + (unit(m, 4) < 0.5f ? PI : 0.0f);
        if (!plan(p, -1)) return false;
        return true;
    }
    return false;
}

// At once, and the right way round.
void Minds::setOff(MindPerson& p) {
    if (p.hidden || !p.task() || p.task()->what != MindDo::Go || !begin(p, m_places.at(p.task()->place).on) || p.way.empty()) return;
    const MindLeg& g = p.way[0];
    p.yaw = std::atan2(m_net.strip(g.strip).dir.x, m_net.strip(g.strip).dir.z) + (g.s1 >= g.s0 ? 0.0f : PI);
    p.vel = p.want = heading(p.yaw) * p.pace;
    p.phase = 1;
}

// "At the corner by the clock, at eight." One of the two is there first and looks at the wrist.
bool Minds::arrange(MindPerson& p, uint32_t seed) {
    const size_t at = !p.plan.empty() && (p.plan[0].what == MindDo::Leave || p.plan[0].what == MindDo::Up) ? 1 : 0;
    if (p.plan.size() <= at || p.plan[at].what != MindDo::Go) return false;
    const int place = some(MindPlace::Nook, p.pos, 8.0f, 75.0f, mix(seed, 86));
    if (place < 0 || lengthXZ(m_places.at(place).at - m_f.eye) > 110.0f || holder(place, 0) || holder(place, 1)) return false;
    MindPerson* o = born(p.role, mix(seed, 87));
    if (p.role == MindRole::Couple && unit(seed, 82) < 0.9f) { o->woman = !p.woman; dress(*o); }
    if (!startAt(*o, m_fresh) || o->plan.empty()) { forget(*o); m_people.pop_back(); return false; }
    MindTask go, meet;
    go.place = meet.place = place;
    meet.what = MindDo::Meet; meet.secs = 150.0f;
    for (MindPerson* q : { &p, o }) {
        const size_t k = q->plan[0].what == MindDo::Leave || q->plan[0].what == MindDo::Up ? 1 : 0;
        q->plan.insert(q->plan.begin() + (long long)k, { go, meet });
    }
    p.tryst = o->key; o->tryst = p.key;
    if (m_fresh && at == 0 && unit(seed, 88) < 0.6f) {
        // The first of them has been there for a while.
        const MindSpot& s = m_places.at(place);
        bool full = keptOut(s.at, 0.3f);
        nearTo(s.at, [&](const MindPerson& k) { full |= &k != &p && lengthXZ(k.pos - s.at) < 0.8f; });
        if (!full) { p.plan.erase(p.plan.begin()); p.pos = s.at; p.yaw = s.yaw(); p.block = m_net.blockAt(p.pos); }
    }
    setOff(*o);
    return true;
}

bool Minds::arrive(uint32_t n) {
    if (m_legs && m_legs->cast(*this, n, m_fresh)) return true;
    const uint32_t seed = mix(m_seed ^ 0xF00Du, n);
    MindPerson* p = born(roleNow(seed), seed);
    if (!startAt(*p, m_fresh)) { forget(*p); m_people.pop_back(); return false; }
    if ((p->role == MindRole::Couple || p->role == MindRole::Friends) && unit(seed, 85) < 0.34f && arrange(*m_by.at(p->key), seed)) { setOff(*p); return true; }
    setOff(*p);
    // Who is with them.
    const float u = unit(seed, 81);
    int many = 0;
    switch (p->role) {
    case MindRole::Couple: many = 1; break;
    case MindRole::Friends: many = u < 0.55f ? 1 : u < 0.85f ? 2 : 3; break;
    case MindRole::Parent: many = u < 0.72f ? 1 : 2; break;
    case MindRole::Pupil: many = u < 0.45f ? 0 : u < 0.8f ? 1 : 2; break;
    case MindRole::Tourist: many = u < 0.25f ? 0 : u < 0.70f ? 1 : u < 0.88f ? 2 : 3; break;
    case MindRole::Owl: many = u < 0.45f ? 0 : u < 0.8f ? 1 : 2; break;
    case MindRole::Office: many = m_f.hour > 11.0f && u < 0.14f ? 1 : 0; break;
    case MindRole::Elder: many = u < 0.18f ? 1 : 0; break;
    default: break;
    }
    const uint32_t boss = p->key;
    for (int i = 1; i <= many; ++i) {
        const MindRole role = m_by.at(boss)->role;
        MindPerson* c = born(role, mix(seed, 200u + (uint32_t)i));
        p = m_by.at(boss);
        if (role == MindRole::Parent) { c->child = true; c->carry = FolkCarry::Free; c->bags = 0; dress(*c); }
        if (role == MindRole::Couple && unit(seed, 82) < 0.9f) { c->woman = !p->woman; dress(*c); }
        c->boss = boss; c->rank = i; c->step = p->step + 1;
        c->pace = p->pace;
        c->lane = i % 2 ? -1.0f : 1.0f;
        c->hidden = p->hidden; c->inside = p->inside; c->block = p->block;
        c->yaw = p->yaw; c->vel = p->vel; c->want = p->want;
        c->clock = p->clock - 0.8f * (float)i;
        c->pos = p->pos;
        if (!p->hidden) {
            const Vec3 d = heading(p->yaw), r(d.z, 0, -d.x);
            const Vec3 to[4] = { p->pos + r * (0.7f * c->lane), p->pos - d * (0.9f * (float)i), p->pos + d * (0.8f * (float)i), p->pos - r * (0.7f * c->lane) };
            for (const Vec3& q : to) {
                bool full = !m_net.free(q, 0.25f) || !m_net.paved(q, 0.15f);
                for (uint32_t k : p->crew) if (const MindPerson* o = find(k)) full |= lengthXZ(o->pos - q) < 0.45f;
                if (!full) { c->pos = q; break; }
            }
        }
        p->crew.push_back(c->key);
        if (i == 1 && (role == MindRole::Couple ? unit(seed, 83) < 0.45f : role == MindRole::Parent)) {
            c->hand = boss; p->hand = c->key;
            if (p->carry == FolkCarry::Case || p->carry == FolkCarry::Phone) p->carry = FolkCarry::Free;
        }
    }
    return true;
}

void Minds::forget(MindPerson& p) {
    release(p);
    if (m_legs) m_legs->gone(p);
    m_by.erase(p.key);
    ++counts.forgotten;
}

// Out go those who are through a door for good, and those left far behind.
void Minds::sweep() {
    for (size_t i = 0; i < m_people.size();) {
        MindPerson& p = *m_people[i];
        const bool done = !p.boss && !p.task() && p.hidden;
        const bool left = p.away > kKeep || (p.boss && p.hidden && !find(p.boss));
        if (!done && !left) { ++i; continue; }
        // Those with him who are not through yet go in after him by themselves.
        for (uint32_t k : p.crew) {
            MindPerson* c = find(k);
            if (!c || c->boss != p.key) continue;
            c->boss = 0; c->rank = 0; c->step = 0; c->plan.clear(); c->lane = 0.75f;
            if (c->hidden || left) { hide(*c); continue; }
            if (!p.plan.empty() && p.plan.back().last) {
                MindTask t = p.plan.back();
                t.secs = 0.0f;
                c->plan.push_back(t);
                if (c->phase == 9) c->phase = 0;
            }
        }
        forget(p);
        m_people[i] = std::move(m_people.back());
        m_people.pop_back();
    }
}

void Minds::populate(float dt) {
    m_people_t -= dt;
    if (m_people_t > 0.0f && !m_fresh) return;
    m_people_t = kEach;
    crowdHere();
    // Half past three in the morning is for a few, and a pier is not an avenue.
    const float full = std::pow(clampf(m_ground / kFull, 0.0f, 1.0f), 0.6f);
    m_target = (int)((float)cap * std::min(0.97f, share(m_f.hour, m_f.rain) * 1.9f) * full);
    if (m_fresh) {
        for (auto& p : m_people) forget(*p);
        m_people.clear(); m_held.clear();
        sort();
        if (!m_legs) m_regulars->tend(*this, dt, true);
    }
    int here = 0;
    for (const auto& p : m_people) here += (!p->hidden && p->away < reach) || (p->hidden && p->clock < 1.0f && p->step == 0);
    m_shown = here;
    const int most = m_fresh ? 2 * cap : 7;
    for (int i = 0; i < most && here < m_target; ++i) {
        const size_t before = m_people.size();
        if (arrive(++m_next)) here += (int)(m_people.size() - before);
        if (m_fresh) sort(); else if (i % 3 == 2) sort();
    }
    // Too many: those behind one's back go first, and nobody sees it.
    if (here > m_target + 6 + m_target / 12) {
        int go = 2;
        for (auto& p : m_people) {
            if (go <= 0) break;
            if (p->hidden || p->boss || !p->crew.empty() || p->number >= 0 || p->away < 60.0f || looked(p->pos) || p->aside != MindAside::None) continue;
            p->plan.clear(); p->step = 0; hide(*p);
            --go;
        }
    }
    m_fresh = false;
}

// ---- the frame -----------------------------------------------------------------------------------
void Minds::update(const MindFeed& f, float dt) {
    const double t0 = now();
    dt = clampf(dt, 0.0f, 0.1f);
    m_f = f; m_dt = dt;
    m_eye = f.eye;
    if (Land::street) {                                       // relief: down on to the plan
        m_f.eye = mindPlan(f.eye); m_f.player = mindPlan(f.player);
        auto down = [](auto& to, const auto*& from, auto at) { if (!from) return; to = *from; for (auto& k : to) k.*at = mindPlan(k.*at); from = &to; };
        down(m_buses, m_f.buses, &MindBus::pos);
        down(m_sights, m_f.sights, &MindSight::pos);
        down(m_keeps, m_f.keeps, &MindKeep::at);
    }
    ++m_frame;
    cost.thought = cost.sampled = 0;
    float later = std::fabs(f.hour - m_hourWas);
    later = std::min(later, 24.0f - later);
    if (length(f.eye - m_eyeWas) > 30.0f || (m_hourWas >= 0.0f && later > 0.5f)) m_fresh = true;
    m_eyeWas = f.eye; m_hourWas = f.hour;
    m_doors.clear();
    sort();
    populate(dt);
    if (!m_legs) m_regulars->tend(*this, dt, false);
    sort();
    // Buses with their doors open let people out.
    if (m_f.buses)
        for (const MindBus& b : *m_f.buses) {
            if (!b.doors || lengthXZ(b.pos - f.eye) > reach) continue;
            for (int i : m_here[(int)MindPlace::Stop]) if (m_places.at(i).owner == b.line && lengthXZ(m_places.at(i).in - b.pos) < 15.0f) { alight(b, i); break; }
        }
    if (f.bids)
        for (const MindBid& b : *f.bids) {
            MindPerson* p = find(b.key);
            if (!p || p->life != b.life || b.number == p->bidDone || b.what == MindBidding::None) continue;
            const float left = b.seconds - (float)(f.seconds - b.since);
            p->bidDone = b.number;
            if (left <= 0.0f) continue;
            // The same again only means: go on.
            const bool same = p->bid.what == b.what && b.what == MindBidding::Gather && lengthXZ(p->bid.target - b.target) < 0.5f && p->beat == 1 && !p->way.empty();
            p->bid = b; p->bid.target = mindPlan(b.target); p->bid.seconds = left; if (!same) p->beat = 0;
            if (p->aside != MindAside::None && b.what != MindBidding::Look) { p->aside = MindAside::None; p->pair = 0; }
            ++counts.bids;
        }
    const double t1 = now();
    cost.people = t1 - t0;
    meetings(dt);

    double thinking = 0.0;
    for (size_t i = 0; i < m_people.size(); ++i) {
        MindPerson& p = *m_people[i];
        p.away = lengthXZ(p.pos - f.eye);
        // Out of sight, out of mind: in longer strides.
        p.owed += dt;
        const float each = p.away > reach + 8.0f ? 0.20f : p.away > 55.0f ? 0.045f : 0.0f;
        if (p.owed < each) continue;
        const float d = std::min(p.owed, 0.35f);
        p.owed = 0.0f;
        act(p, d);
        if (!p.boss && !p.hidden && !p.task()) {
            // Nothing left to do, and still in the street: home.
            p.plan.clear(); p.step = 0; p.phase = 0;
            if (p.soul >= 0 && m_legs && m_legs->next(*this, p)) continue;
            if (!plan(p, -1)) { if (!looked(p.pos)) hide(p); p.plan.clear(); }
        }
        if (p.hidden) continue;
        p.think -= d; p.notice -= d;
        if (p.speed < 0.02f && lengthSq(p.want) > 0.0f && p.think > 0.0f && !p.kerb) p.want = Vec3();
        else if (p.speed > 0.1f && lengthSq(p.want) < 1e-4f) p.think = std::min(p.think, 0.10f);
        if (p.think <= 0.0f) {
            p.think = (p.away < 16.0f ? 0.08f : p.away < 45.0f ? 0.13f : p.away < reach ? 0.26f : 0.5f) * (0.85f + 0.3f * unit(p.key, m_frame));
            const double a = now();
            steer(p);
            thinking += now() - a;
        }
        if (p.notice <= 0.0f && p.away < 95.0f) { p.notice = 0.35f + 0.2f * unit(p.key, m_frame + 1u); notice(p); }
        // Long frames are gone through in short ones: nobody jumps through anybody.
        const int parts = p.away < 60.0f ? std::max(1, (int)std::ceil(d / 0.034f)) : 1;
        for (int k = 0; k < parts; ++k) move(p, d / (float)parts);
    }
    sweep();
    const double t2 = now();
    cost.think = thinking;
    cost.move = t2 - t1 - thinking;
    show();
}

int Minds::doorOf(const MindPerson& p) const {
    if (p.aside == MindAside::Help) return p.inside;
    auto of = [](const MindTask* t) { return t && (t->what == MindDo::Enter || t->what == MindDo::Leave) ? t->place : -1; };
    if (!p.boss) return of(p.task());
    if (p.beat == 77) return p.inside;                        // still behind the one he follows
    const MindPerson* o = find(p.boss);
    return o && p.loose ? of(o->task()) : -1;
}

// relief: the street under them; in a room its floor, which is level. On the last foot before the
// wall one goes over into the other. A painted door has no room behind it: street to the end.
void Minds::ground(const MindPerson& p, MindBody& b) const {
    if (!Land::street || p.pos.y < -0.6f || p.pos.x < Land::x0 || p.pos.x > Land::x1 || p.pos.z < Land::z0 || p.pos.z > Land::z1) return;
    b.land = Land::streetAt(p.pos.x, p.pos.z);
    b.hill = Vec3(Land::gradeAt(p.pos.x, p.pos.z, Vec3(1, 0, 0)), 0, Land::gradeAt(p.pos.x, p.pos.z, Vec3(0, 0, 1)));
    const int at = doorOf(p);
    if (at < 0) {                                            // about in a shop, or anywhere but in a door: what is underfoot
        const float floor = Land::floorAt(p.pos.x, p.pos.z);
        if (floor != b.land) { b.land = floor; b.hill = Vec3(); }
        return;
    }
    const MindSpot& s = m_places.at(at);
    if (!s.room || !mindDoor(s.kind)) return;
    const float in = smoothstep01(dot(p.pos - s.at, s.face) / 0.35f);
    b.land = lerpf(b.land, Land::floorAt(s.in.x, s.in.z), in);
    b.hill = b.hill * (1.0f - in);
}

void Minds::show() {
    m_bodies.clear();
    m_inRoad.clear();
    for (const auto& one : m_people) {
        MindPerson& p = *one;
        if (p.hidden) { p.seen = false; continue; }
        if (p.cross >= 0 && !m_net.paved(p.pos)) m_inRoad.push_back({ mindReal(p.pos), p.vel, p.key });
        if (p.away > reach + (p.seen ? 6.0f : 0.0f)) { p.seen = false; continue; }
        p.seen = true;
        MindBody b;
        b.key = p.key; b.life = p.life; b.seed = p.seed; b.role = p.role; b.number = p.number; b.soul = p.soul;
        b.woman = p.woman; b.child = p.child; b.old = p.old; b.scale = p.scale;
        ground(p, b);
        b.pos = p.pos + Vec3(0, b.land, 0); b.yaw = p.yaw; b.vel = p.vel; b.speed = lengthXZ(p.vel);
        b.walks = !p.posed; b.act = p.act; b.fit = p.fit; b.gesture = p.gesture; b.since = p.since;
        b.nook = p.aside == MindAside::Shelter && p.beat > 0 ? p.inside : -1;
        b.looks = p.looking; b.look = p.looking ? mindReal(p.look) : p.look; b.pair = p.pair; b.part = p.part; b.bags = p.bags; b.steps = p.steps;
        if (p.steps) {
            const MindTask* t = p.task();
            const int at = p.stair >= 0 ? p.stair : p.aside == MindAside::Help ? p.inside : t ? t->place : -1;
            if (at >= 0) {
                const MindSpot& s = m_places.at(at);
                const float a = dot(p.pos - s.at, s.face);
                b.slope = s.face * ((s.climb(a + 0.2f) - s.climb(a - 0.2f)) / 0.4f);
            }
        }
        b.away = length(b.pos + Vec3(0, 0.9f, 0) - m_eye);
        b.carry = p.carry;
        const bool wet = p.umbrella && m_f.rain > 0.12f;
        if (wet) b.carry = FolkCarry::Umbrella;
        if (b.bags > 0 && b.carry == FolkCarry::Bag) --b.bags;                           // that is the one in the right hand
        // What they push, lead or hold goes with them, whatever else they do.
        if (p.pram) { b.gesture = MindGesture::Pram; b.walks = true; b.carry = FolkCarry::Free; }
        else if (b.speed > 2.05f && b.gesture == MindGesture::None && b.walks && !p.steps) b.gesture = MindGesture::Run;
        else if (p.dog && (b.gesture == MindGesture::None || b.walks)) b.gesture = MindGesture::Lead;
        if (p.hand) {
            const MindPerson* o = find(p.hand);
            if (o && !o->hidden && lengthXZ(o->pos - p.pos) < 0.95f) { b.hand = p.hand; if (b.gesture == MindGesture::None) b.gesture = MindGesture::HoldHand; }
        }
        b.dog = p.dog;
        b.mate = b.hand ? b.hand : p.aside != MindAside::None ? p.other : 0;
        m_bodies.push_back(b);
    }
}

} // namespace pm
