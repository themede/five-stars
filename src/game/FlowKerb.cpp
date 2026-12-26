#include "FlowKerb.h"
#include "CurbCarsRoad.h"
#include "Traffic.h"
#include <algorithm>
#include <cmath>

namespace pm {

void FlowKerb::init(const RoadNet& net, FlowPilot& pilot, uint32_t seed) {
    m_net = &net; m_pilot = &pilot; m_curb = nullptr; m_known = nullptr;
    m_all.clear(); m_meant.clear(); m_gone.clear(); m_places.clear(); m_invited.clear(); m_next = 0.0f;
    m_dice = seed * 3266489917u | 1u;
    counts = Counts();
    pilot.arrive = &FlowKerb::arrived;
    pilot.arriveWho = this;
}

// A free place on his side of the street, not yet passed and long enough, the nearest to where he
// is going. -1: none.
int FlowKerb::placeFor(const TrafficCar& c, float goal) const {
    const size_t k = (size_t)c.lane.link * 2 + (c.lane.dir ? 1 : 0);
    if (!m_curb || k >= m_places.size()) return -1;
    const Vec3 zero = m_net->lanePoint(c.lane, 0.0f), dir = m_net->laneDirAt(c.lane, 0.0f);
    const float len = m_net->laneLength(c.lane), brake = sq(c.speed) / 4.0f;
    int best = -1; float least = 1e9f;
    for (int i : m_places[k]) {
        const CurbPlace& p = m_curb->places()[(size_t)i];
        const float s = dot(p.at - zero, dir);
        if (s + CurbCars::kSwingIn < c.s + brake + 1.0f || s < 8.0f || s + 12.0f > len) continue;
        if (p.len < 2.0f * c.halfLength || !m_curb->freePlace(i)) continue;
        const auto taken = m_meant.find(i);
        if (taken != m_meant.end() && taken->second != c.id) continue;
        const float off = std::fabs(s - goal) + 0.35f * std::max(s - c.s, 0.0f);
        if (off < least) { least = off; best = i; }
    }
    return best;
}

bool FlowKerb::secondRowFree(const TrafficCar& c, float at) const {
    const float len = m_net->laneLength(c.lane);
    if (at < 14.0f || at > len - 26.0f) return false;
    // One such in a street and direction is a nuisance, two are a wall.
    for (const auto& a : m_all) if (a.first != c.id && a.second.doing == Doing::Second && a.second.place == c.lane.link * 2 + c.lane.dir) return false;
    return true;
}

// The next street, and back by another way: whichever of the ways out of here is not far off.
bool FlowKerb::goRound(FlowTrip& t, TrafficCar& c, Search& s) {
    ++counts.round; ++s.rounds;
    s.doing = Doing::Round; s.place = -1; s.since = 0.0f;
    const Vec3 here = m_net->lanePoint(c.lane, t.goalS);
    int best = -1; float least = 1e9f;
    std::vector<int> near_;
    m_net->linksNear(here, 150.0f, near_);
    for (int l : near_)
        for (int dir = 0; dir < 2; ++dir) {
            const int way = l * 2 + dir;
            if (way == FlowRoads::way(c.lane) || m_net->lanesOn(l, dir) <= 0 || m_net->shut(l) || (size_t)way >= m_places.size() || m_places[(size_t)way].empty()) continue;
            int open = 0;
            for (int i : m_places[(size_t)way]) open += m_curb->freePlace(i) && !m_meant.count(i);
            // He does not know which street has room, but he has an eye for it.
            const float off = lengthXZ(m_net->lanePoint(FlowRoads::lane(way), 0.5f * m_net->laneLength(FlowRoads::lane(way))) - here) * (0.7f + 0.9f * roll()) + (open ? 0.0f : 90.0f);
            if (off < least) { least = off; best = way; }
        }
    if (best < 0) return false;
    const int rounds = t.rounds;
    const FlowErrand e = t.errand;
    if (!m_pilot->send(t, c, best, 0.5f * m_net->laneLength(FlowRoads::lane(best)), e)) return false;
    t.rounds = rounds + 1;
    return true;
}

// Errands end all over the town, and hardly one of them where somebody is looking. So now and then one of
// those who are near anyway has business in a street in sight with a place free in it.
void FlowKerb::invite(Traffic& t, float dt) {
    m_next -= dt;
    if (m_next > 0.0f || t.count() == 0 || m_curb->places().empty()) return;
    m_next = 3.0f;
    int coming = 0;
    for (const auto& a : m_invited) coming += now_(a.second);
    if (coming >= 3) return;
    const TrafficCar& c = t.car((int)(roll() * (float)t.count()) % t.count());
    FlowTrip* trip = m_pilot->trip(c.id);
    const NyCarSort sort = nyCarInfo((NyCarId)std::max(c.model, 0)).sort;
    if (!trip || !trip->planned || trip->last || c.wrecked() || c.inJunction || m_all.count(c.id) || m_invited.count(c.id)) return;
    if (sort == NyCarSort::Cab || lengthXZ(c.pos - m_eye) > 170.0f || m_net->laneLength(c.lane) - c.s < 45.0f) return;
    int best = -1; float least = 1e9f;
    std::vector<int> near_;
    m_net->linksNear(m_eye, 110.0f, near_);
    for (int k = 0; k < 2 * (int)near_.size(); ++k) {
        const int way = near_[(size_t)(k / 2)] * 2 + (k & 1);
        if ((size_t)way >= m_places.size() || way == FlowRoads::way(c.lane) || m_places[(size_t)way].empty() || m_net->shut(way / 2) || m_net->lanesOn(way / 2, way & 1) <= 0) continue;
        for (int i : m_places[(size_t)way]) {
            const CurbPlace& p = m_curb->places()[(size_t)i];
            const float d = lengthXZ(p.at - m_eye);
            if (d > 110.0f || d < 12.0f || p.len < 2.0f * c.halfLength || m_meant.count(i) || !m_curb->freePlace(i)) continue;
            // As in placeFor: not so near a corner that he could not stop before it.
            const LaneRef at = FlowRoads::lane(way);
            const float along = dot(p.at - m_net->lanePoint(at, 0.0f), m_net->laneDirAt(at, 0.0f));
            if (along < 16.0f || along + 12.0f > m_net->laneLength(at)) continue;
            const float off = lengthXZ(p.at - c.pos) + 0.3f * d;
            if (off < least) { least = off; best = i; }
        }
    }
    if (best < 0) return;
    const CurbPlace& p = m_curb->places()[(size_t)best];
    const int way = p.link * 2 + (p.side < 0 ? 1 : 0);
    const LaneRef l = FlowRoads::lane(way);
    const float s = dot(p.at - m_net->lanePoint(l, 0.0f), m_net->laneDirAt(l, 0.0f));
    if (!m_pilot->send(*trip, c, way, s, sort == NyCarSort::Van ? FlowErrand::Deliver : FlowErrand::Shop)) return;
    m_invited[c.id] = m_now;
    m_meant[best] = c.id;                                    // the others leave it to him
    ++counts.invited;
}

bool FlowKerb::look(FlowTrip& t, TrafficCar& c, float dt) {
    if (!m_curb || !m_traffic || t.errand == FlowErrand::Through || t.errand == FlowErrand::Fare) return false;
    if (m_net->link(c.lane.link).fast()) return false;
    const bool fresh = !m_all.count(c.id);
    // Where nobody knows what stands at the kerb nobody parks either.
    if (fresh && lengthXZ(c.pos - m_eye) > m_curb->sightRange - 25.0f) return false;
    Search& s = m_all[c.id];
    if (fresh) { ++counts.looked; s.looked = 0.0f; }
    s.seen = m_now; s.since += dt; s.looked += dt;
    if (s.doing == Doing::Round) { s.doing = Doing::Look; s.since = 0.0f; }
    const int lanes = m_net->lanesOn(c.lane.link, c.lane.dir), kerb = lanes - 1;
    const float len = m_net->laneLength(c.lane);
    TrafficOrder& o = c.order;
    o.lane = kerb;
    if (c.lane.index != kerb && len - c.s > 26.0f && s.doing != Doing::Second) { o.on = false; o.lane = kerb; o.over = true; }

    if (s.doing == Doing::Look) {
        if (c.lane.index != kerb || c.state != DriveState::Cruise) return len - c.s > 20.0f || goRound(t, c, s);
        // With boxes for a shop one stands beside the parked cars and that is that.
        const bool boxes = t.errand == FlowErrand::Deliver && nyCarInfo((NyCarId)std::max(c.model, 0)).sort == NyCarSort::Van;
        const float beside = std::max(t.goalS, c.s + sq(c.speed) / 4.0f + 3.0f);
        if ((boxes || s.rounds >= 2) && secondRowFree(c, beside)) {
            s.doing = Doing::Second; s.place = c.lane.link * 2 + c.lane.dir; s.stop = beside; s.stood = 0.0f; s.since = 0.0f;
            s.dwell = boxes ? 40.0f + 50.0f * roll() : 18.0f + 25.0f * roll();
            ++counts.second;
            return true;
        }
        const int p = placeFor(c, t.goalS);
        if (p >= 0) {
            const Vec3 zero = m_net->lanePoint(c.lane, 0.0f), dir = m_net->laneDirAt(c.lane, 0.0f);
            s.doing = Doing::Beside; s.place = p; s.since = 0.0f; s.stood = 0.0f;
            s.stop = dot(m_curb->places()[(size_t)p].at - zero, dir) + CurbCars::kSwingIn;
            m_meant[p] = c.id;
        } else if (len - c.s < 22.0f || c.s > t.goalS + 40.0f) {
            if (s.rounds >= 3) { ++counts.gaveUp; m_all.erase(c.id); return false; }
            return goRound(t, c, s);
        }
        return true;
    }
    if (s.doing == Doing::Beside) {
        const bool lost = !m_curb->freePlace(s.place) || c.s > s.stop + 1.5f || s.since > 40.0f || c.lane.index != kerb;
        if (lost) { m_meant.erase(s.place); s.doing = Doing::Look; s.place = -1; o.stop = -1.0f; return true; }
        o.stop = s.stop;
        o.blink = 1;
        if (std::fabs(c.s - s.stop) > 0.7f || c.speed > 0.35f) return true;
        // There. The rest is backing in, which is not a thing of lanes.
        s.stood += dt;
        if (s.stood < 0.5f) return true;
        CurbCar k;
        k.model = (NyCarId)std::max(c.model, 0); k.look = c.modelLook; k.paint = c.paint; k.here = true; k.seed = c.id * 2654435761u; k.off = 0.05f + 0.12f * roll();
        if (!m_curb->adopt(s.place, k, c.s)) { m_meant.erase(s.place); s.doing = Doing::Look; s.place = -1; s.since = 0.0f; s.rounds += 1; o.stop = -1.0f; return true; }
        ++counts.parked; counts.seconds += s.looked;
        m_meant.erase(s.place);
        m_gone.push_back(c.id);
        return true;
    }
    // In the second row, hazards on.
    o.stop = s.stop;
    if (c.speed < 0.2f && s.stop - c.s < 2.5f) { s.stood += dt; o.blink = 2; } else if (s.since > 60.0f && s.stood <= 0.0f) { m_all.erase(c.id); return false; }
    if (s.stood < s.dwell) return true;
    m_all.erase(c.id);
    return false;
}

void FlowKerb::update(Traffic& t, CurbCars* curb, const Vec3& eye, double now, float hour, float dt) {
    m_traffic = &t; m_curb = curb; m_eye = eye; m_now = now; m_hour = hour;
    if (!curb) return;
    if (curb != m_known) {
        m_known = curb;
        m_places.assign((size_t)m_net->linkCount() * 2, {});
        for (int i = 0; i < (int)curb->places().size(); ++i) {
            const CurbPlace& p = curb->places()[(size_t)i];
            if (p.link >= 0 && p.link < m_net->linkCount() && p.ahead >= CurbCars::kFree) m_places[(size_t)p.link * 2 + (p.side < 0 ? 1 : 0)].push_back(i);
        }
        curb->handOver = [this](const LaneRef& lane, float s, float v, const CurbCar& c) {
            if (!m_traffic) return false;
            // The same car, not another like it.
            const auto dress = [&](TrafficCar& n) { n.model = (int)c.model; n.modelLook = c.look; n.paint = c.paint; n.kind = curbKind(c.model); return curbChassis(c.model); };
            if (!m_traffic->adopt(lane, s, v, dress)) return false;
            ++counts.left;
            return true;
        };
    }
    for (uint32_t id : m_gone) { t.release(id); m_all.erase(id); }
    m_gone.clear();
    for (auto i = m_invited.begin(); i != m_invited.end();) if (!now_(i->second)) i = m_invited.erase(i); else ++i;
    invite(t, dt);
    // Whoever has not been heard of has driven out of the world, or has been hit.
    for (auto i = m_all.begin(); i != m_all.end();)
        if (now - i->second.seen > (i->second.doing == Doing::Round ? 150.0 : 3.0)) i = m_all.erase(i); else ++i;
    for (auto i = m_meant.begin(); i != m_meant.end();) if (!m_all.count(i->second) && !m_invited.count(i->second)) i = m_meant.erase(i); else ++i;
}

} // namespace pm
