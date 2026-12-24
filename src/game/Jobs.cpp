// Jobs.cpp - what all jobs have in common, and the object the game holds. See Jobs.h.
#include "Jobs.h"
#include <algorithm>
#include <cmath>

namespace pm {
using namespace jobtune;

// =================================== a job =====================================
std::unique_ptr<Job> Job::make(JobKind k) {
    switch (k) {
    case JobKind::Cab: case JobKind::Parcels: case JobKind::Bus: case JobKind::Tow: return makeWheelJob(k);
    case JobKind::Courier: case JobKind::Papers: case JobKind::Harbour: case JobKind::Finds: return makeFootJob(k);
    case JobKind::Guide: case JobKind::Photo: return makeSightJob(k);
    case JobKind::Race: case JobKind::TimeTrial: return makeRaceJob(k);
    case JobKind::Cards: return makeCardsJob();
    default: return nullptr;
    }
}

void Job::start(const JobWorld& w, const JobOffer& o, const JobFeed& f) {
    m_world = &w;
    m_offer = o;
    m = JobState();
    m.kind = o.kind;
    m.phase = JobPhase::Running;
    m_rng = JobRand(o.seed ^ 0x51AB1Eu);
    m_held = 0.0f;
    m_first = true;
    m_was = f.pos;
    begin(f);
}

void Job::update(const JobFeed& f) {
    if (m.phase != JobPhase::Running || f.dt <= 0.0f) return;
    m.note.clear();
    m.props.clear();
    if (m_first) { m_was = f.pos; m_first = false; }
    const float moved = lengthXZ(f.pos - m_was);
    if (moved < 30.0f) m.metres += moved;             // more in a frame is a teleport, not a way
    m.seconds += f.dt;
    if (f.health <= 0.0f) { fail(JobFail::Died); return; }
    if (f.arrested) { fail(JobFail::Arrested); return; }
    if (m.timeLeft >= 0.0f) {
        m.timeLeft = std::max(m.timeLeft - f.dt, 0.0f);
        if (m.timeLeft <= 0.0f) {
            timeUp();
            if (m.phase != JobPhase::Running) return;
        }
    }
    step(f);
    m_was = f.pos;
    int sum = 0;
    for (const JobLine& l : m.lines) sum += l.amount;
    m.earned = sum;
}

void Job::abandon() {
    if (m.phase == JobPhase::Running) fail(JobFail::Abandoned);
}

void Job::earn(const std::string& what, int dollars, bool kept) {
    if (dollars != 0) m.lines.push_back({ what, dollars, kept });
}

void Job::fail(JobFail why) {
    if (m.phase != JobPhase::Running) return;
    m.phase = JobPhase::Failed;
    m.why = why;
    // What was paid on the way stays in the pocket; what was to come does not.
    m.lines.erase(std::remove_if(m.lines.begin(), m.lines.end(), [](const JobLine& l) { return !l.kept; }), m.lines.end());
    m.money = 0;
    for (const JobLine& l : m.lines) m.money += l.amount;
    m.earned = m.money;
    m.quality = 0.0f;
    m.reputation = why == JobFail::LostStake ? 0 : -(int)std::lround(why == JobFail::Abandoned ? kRepQuit : kRepBad);
    m.timeLeft = -1.0f;
    m.hasTarget = false;
    m.hold = 0.0f;
    m.props.clear();
    m.question.clear();
    m.table.live = false;
    m.objective = jobFailText(why);
}

void Job::finish(float quality) {
    if (m.phase != JobPhase::Running) return;
    m.phase = JobPhase::Done;
    m.quality = saturate(quality);
    m.money = 0;
    for (const JobLine& l : m.lines) m.money += l.amount;
    m.earned = m.money;
    m.reputation = std::max(1, (int)std::lround(kRepGood * (0.3f + 0.7f * m.quality)));
    m.progress = 1.0f;
    m.timeLeft = -1.0f;
    m.hasTarget = false;
    m.hold = 0.0f;
    m.props.clear();
    m.question.clear();
    m.table.live = false;
    m.objective = "Done";
}

void Job::aimAt(const JobSpot& s, bool driving) {
    m.hasTarget = true;
    m.targetDriving = driving;
    m.target = driving ? s.at : s.walk;
    m.targetRadius = driving ? kKerbReach : kHandReach;
}
bool Job::pulledUp(const JobFeed& f, const JobSpot& s) const {
    return atWheel(f.vehicle) && std::fabs(f.speed) < kStill && lengthXZ(f.pos - s.at) < kKerbReach && std::fabs(f.pos.y - s.at.y) < kStorey;
}
bool Job::standsAt(const JobFeed& f, const Vec3& p, float reach) const {
    return (f.vehicle == JobVehicle::Foot || f.vehicle == JobVehicle::Bicycle) && lengthXZ(f.pos - p) < reach && std::fabs(f.pos.y - p.y) < kStorey;
}
bool Job::hold(const JobFeed& f, bool on, float need) {
    m_held = on ? m_held + f.dt : 0.0f;
    m.hold = saturate(m_held / std::max(need, 0.01f));
    if (m_held < need) return false;
    m_held = m.hold = 0.0f;
    return true;
}

// =================================== the center ================================
void JobCenter::build(const RoadNet& net, const CityMap& map, const NewYork& city, const CityFleet* fleet) {
    world.build(net, map, city, fleet);
    m_job.reset();
    m_settled = true;
    refreshAll();
}

void JobCenter::refresh(JobKind k) {
    m_offers.erase(std::remove_if(m_offers.begin(), m_offers.end(), [&](const JobOffer& o) { return o.kind == k; }), m_offers.end());
    m_stale &= ~(1u << (int)k);
    const int level = career.record[(int)k].level();
    std::vector<JobOffer> made;
    for (int slot = 0; slot < JobCareer::kSlots; ++slot) {
        const int used = career.used[(int)k][slot];
        JobOffer o;
        const uint32_t seed = (uint32_t)career.day * 1000003u + (uint32_t)k * 7349u + (uint32_t)slot * 401u + (uint32_t)used * 65537u + career.hands * (k == JobKind::Cards ? 97u : 0u);
        // The third is a little above what the player is used to.
        if (!makeJobOffer(world, k, level + (slot == 2 ? 1 : 0), seed, career.found, o)) continue;
        bool twice = false;
        for (const JobOffer& m : made) twice = twice || (o.route >= 0 && o.route == m.route) || (k == JobKind::Finds && o.variant == m.variant);
        if (twice) continue;
        o.slot = slot;
        o.best = career.best(o.route);
        // A slot is good for three jobs a day.
        o.taken = used >= 3;
        made.push_back(std::move(o));
    }
    size_t at = 0;
    while (at < m_offers.size() && (int)m_offers[at].kind < (int)k) ++at;
    m_offers.insert(m_offers.begin() + (std::ptrdiff_t)at, made.begin(), made.end());
}

void JobCenter::refreshAll() {
    for (int k = 0; k < kJobKinds; ++k) refresh((JobKind)k);
}

JobRefusal JobCenter::canTake(const JobOffer& o) const {
    if (working()) return JobRefusal::Busy;
    if (o.stops.empty()) return JobRefusal::Nothing;
    if (!career.unlocked(o.kind)) return JobRefusal::Locked;
    if (o.taken) return JobRefusal::Taken;
    if (!o.anyHour()) {
        if (!jobHourIn(m_feed.hour, o.hour0, o.hour1)) return JobRefusal::WrongHour;
        // Pictures need the light to last until they are taken.
        const float left = std::fmod(o.hour1 - m_feed.hour + 48.0f, 24.0f);
        if (o.kind == JobKind::Photo && m_feed.clockRate > 0.0f && left / m_feed.clockRate < o.expect) return JobRefusal::NoTime;
    }
    if (o.stake > m_feed.money) return JobRefusal::NoMoney;
    return JobRefusal::None;
}
JobRefusal JobCenter::take(int i) {
    return i < 0 || i >= (int)m_offers.size() ? JobRefusal::Nothing : take(JobOffer(m_offers[(size_t)i]));
}
JobRefusal JobCenter::take(const JobOffer& o) {
    const JobRefusal no = canTake(o);
    if (no != JobRefusal::None) return no;
    m_job = Job::make(o.kind);
    if (!m_job) return JobRefusal::Nothing;
    m_job->start(world, o, m_feed);
    m_settled = false;
    m_ended = m_levelUp = false;
    if (o.kind == JobKind::Cards) ++career.hands;
    return JobRefusal::None;
}
void JobCenter::abandon() {
    if (!working()) return;
    m_job->abandon();
    settle();
}

void JobCenter::settle() {
    if (m_settled || !m_job || !m_job->state().over()) return;
    m_settled = true;
    const JobOffer& o = m_job->offer();
    const JobState& s = m_job->state();
    m_due += s.money;
    m_levelUp = career.book(o, s);
    if (o.kind == JobKind::Finds && s.phase == JobPhase::Done && career.foundCount() % kFindSet == 0) {
        m_due += kFindSetPay;
        career.earned += kFindSetPay;
        m_note = "A full set of tiles   +$" + std::to_string(kFindSetPay);
    }
    m_ended = true;
    m_stale |= 1u << (int)o.kind;
}

void JobCenter::update(const JobFeed& f) {
    m_feed = f;
    // Midnight: a new day, and new offers.
    if (m_hour >= 0.0f && f.hour < m_hour - 12.0f) {
        career.newDay(career.day + 1);
        m_stale = (1u << kJobKinds) - 1;
    }
    m_hour = f.hour;
    if (!world.ready()) return;
    if (m_job && m_job->state().running()) {
        m_job->update(f);
        settle();
    }
    // Something under one's nose is found whether it was looked for or not.
    if (f.vehicle == JobVehicle::Foot && f.health > 0.0f) {
        const std::vector<JobSpot>& all = world.finds();
        const int looked = working() && m_job->offer().kind == JobKind::Finds ? m_job->offer().variant : -1;
        for (int i = 0; i < (int)all.size(); ++i) {
            if (i == looked || (career.found >> i & 1u) || lengthXZ(all[(size_t)i].walk - f.pos) > kFindReach || std::fabs(f.pos.y - all[(size_t)i].walk.y) > 1.5f) continue;
            career.found |= 1ull << i;
            const int n = career.foundCount(), pay = (int)kRate[(int)JobKind::Finds].base + (n % kFindSet == 0 ? kFindSetPay : 0);
            m_due += pay;
            career.earned += pay;
            career.record[(int)JobKind::Finds].earned += pay;
            ++career.reputation;
            m_note = "A lost tile, " + std::to_string(n) + " of " + std::to_string((int)all.size()) + "   +$" + std::to_string(pay);
            m_stale |= 1u << (int)JobKind::Finds;
        }
    }
    if (m_stale)
        for (int k = 0; k < kJobKinds; ++k)
            if (m_stale >> k & 1u) { refresh((JobKind)k); break; }
}

bool JobCenter::load(const std::string& text, std::string& error) {
    if (!career.load(text, error)) return false;
    m_job.reset();
    m_settled = true;
    m_ended = false;
    m_hour = -1.0f;
    m_stale = (1u << kJobKinds) - 1;
    return true;
}

} // namespace pm
