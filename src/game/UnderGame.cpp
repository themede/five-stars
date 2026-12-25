#include "UnderGame.h"
#include "../world/NySubwayKit.h"
#include "../world/NyUnder.h"
#include <algorithm>
#include <cmath>

namespace pm {

void UnderGame::init(const NewYork& city, const NyDetail& detail) {
    m_city = &city;
    m_solids.clear();
    for (const NewYork::Solid& s : detail.solids) if (s.center.y - s.half.y < -0.5f) m_solids.push_back(s);
    m_riders.init(detail, m_solids);
}

void UnderGame::update(const UnderFeed& f, TrainRide& ride) {
    m_now = f;
    UnderRidersFeed r;
    r.seconds = f.seconds; r.dt = std::min(f.dt, 0.1f); r.hour = f.hour; r.rain = f.rain; r.day = f.day;
    r.eye = f.eye; r.fwd = f.fwd; r.player = f.player; r.afoot = f.afoot; r.weekend = f.weekend;
    m_trouble.watched = -1;
    if (f.eye.y < -1.0f) for (int k = 0; k < (int)nysub::services().size(); ++k) {
        const nysub::Service& q = nysub::services()[(size_t)k];
        if (!q.inner) continue;
        if (ride.under && ride.aboard() && nysub::serviceOf(ride.train) == k) m_trouble.watched = k;
        for (int t = q.first; t < q.first + q.trains; ++t) if (lengthSq(nysub::car(f.seconds, t, q.cars / 2).pos - f.eye) < sq(180.0f)) m_trouble.watched = k;
    }
    // By the railway's clock: a film that skips pictures skips no rain.
    const float gone = f.seconds > m_was && f.seconds < m_was + 60.0 ? (float)(f.seconds - m_was) : f.dt;
    m_was = f.seconds;
    m_trouble.update(f.seconds, gone, f.hour, f.day, f.weekend, f.rain);
    today();
    r.quiet = 1.0f - 0.4f * m_trouble.flood();
    if (const UnderWays* w = m_riders.ways()) { int bit = 0; for (const UnderLink& l : w->links) if (l.kind == UnderLink::Street) { if (std::find(m_shut.begin(), m_shut.end(), l.stair) != m_shut.end()) r.shutStairs |= 1u << bit; ++bit; } }
    if (ride.under && ride.aboard()) { r.train = ride.train; r.car = ride.index; r.playerIn = Vec3(ride.across, 0, ride.along); }
    m_riders.update(r);
    m_sounds = m_riders.sounds;
    // Two do not stand in one place: he gives way to whoever holds on to something.
    if (r.train >= 0 && ride.seat < 0)
        for (const auto& p : m_riders.people()) {
            if (p->train != ride.train || p->car != ride.index || (p->seat >= 0 && UnderRiders::seats()[(size_t)p->seat].kind == 0 && p->state == UnderPerson::Seated)) continue;
            const float x = ride.across - p->in.x, z = ride.along - p->in.z, d = std::hypot(x, z);
            if (d > 0.46f || d < 1e-3f) continue;
            const float by = std::min(0.46f - d, 1.2f * r.dt);
            ride.across = clampf(ride.across + x / d * by, -0.62f, 0.62f); ride.along += z / d * by;
        }
    gates();
    danger(ride);
    m_speech.clear();
    announce(ride);
    guide(ride);
    if (m_riders.reunited > m_thanked) { m_thanked = m_riders.reunited; m_money += 25; m_note = "You brought a child back"; }
    for (const auto& p : m_riders.people())
        if (!p->says.empty() && lengthSq(p->pos - f.eye) < sq(24.0f)) m_speech.push_back({ 0x5C000000u + p->id, p->says, p->pos + Vec3(0, folkSits(p->act) && p->speed < 0.1f ? 1.45f : 1.92f * p->scale, 0), (float)(f.seconds - p->saidAt), (float)p->saysFor, 14.0f });
}

// The turnstile lets him through as it does everybody: a dollar, or a jump that
// costs twenty when the wrong two are looking.
void UnderGame::gates() {
    if (m_now.player.y > -0.8f) { m_paid = false; return; }
    const UnderWays* w = m_riders.ways();
    if (m_paid || !w || !m_now.afoot || std::fabs(m_now.player.y - nysub::kHallY) > 0.6f) return;
    for (const Vec3& g : w->gates) {
        if (std::fabs(m_now.player.x - g.x) > 6.0f || std::fabs(m_now.player.z - g.z) > 6.0f) continue;
        const bool ns = std::fabs(m_now.player.z - g.z) < 0.35f && std::fabs(m_now.player.x - g.x) < 4.6f;
        const bool ew = std::fabs(m_now.player.x - g.x) < 0.35f && std::fabs(m_now.player.z - g.z) < 4.6f;
        if (!(nysub::hallWay(w->station).ns ? ns : ew)) continue;
        m_paid = true;
        if (m_now.speed < 3.2f && m_now.cash > 0) { --m_money; m_note = "A dollar in the turnstile"; return; }
        for (auto& p : m_riders.people())
            if (p->role == UnderRole::Police && lengthSq(p->pos - m_now.player) < sq(13.0f)) {
                m_riders.say(*p, "You! That's twenty dollars.", m_now.seconds);
                m_money -= std::min(20, m_now.cash); m_note = "Fined for the turnstile";
                return;
            }
        m_note = "Over the turnstile. Nobody saw";
        return;
    }
}

bool UnderGame::canSit(const TrainRide& ride) const {
    return ride.under && ride.aboard() && ride.seat < 0 && m_riders.freeSeat(ride.train, ride.index, Vec3(ride.across, 0, ride.along)) >= 0;
}
bool UnderGame::sit(TrainRide& ride) const {
    if (!ride.under || !ride.aboard()) return false;
    if (ride.seat >= 0) { ride.across = ride.across > 0 ? 0.42f : -0.42f; ride.seat = -1; return true; }
    const int s = m_riders.freeSeat(ride.train, ride.index, Vec3(ride.across, 0, ride.along));
    if (s < 0) return false;
    const UnderRiders::Seat& at = UnderRiders::seats()[(size_t)s];
    ride.seat = s; ride.across = at.in.x; ride.along = at.in.z; ride.facing = at.yaw;
    return true;
}
void UnderGame::seated(const TrainRide& ride, const HumanRig& mesh, float scale, const Vec3& at, float yaw, std::vector<Mat4>& bones) const {
    FolkWho who; who.seed = 4; who.scale = scale;
    FolkFit fit; fit.seat = 0.445f;
    fit.sway = nysub::car(m_now.seconds, ride.train, ride.index).station < 0 ? 0.7f : 0.0f;
    FolkPose p;
    folkPose(FolkAct::Sit, (float)std::fmod(m_now.seconds, 3600.0), who, fit, p);
    folkBones(p, mesh, matFromQuatPos(Quat::rotY(yaw), at), bones.data());
}

// The riders and the staff; and those behind the doors, who have no train to catch.
void UnderGame::show(std::vector<EventPerson>& out) const {
    m_riders.show(m_now.eye, out);
    if (m_now.eye.y > -2.0f) return;
    float yaw;
    const Vec3 seat = nysub::signalSeat(yaw), arc = nysub::weldingPlace();
    if (length(seat - m_now.eye) < 22.0f) {
        EventPerson e;
        e.pos = seat; e.yaw = yaw; e.seed = 0x51C4A1u + (uint32_t)(m_now.day * 3 + (int)(m_now.hour / 8.0f)); e.scale = 0.97f; e.member = "the guard";
        e.act = m_trouble.now(0, m_now.seconds) ? FolkAct::SitPhone : m_now.hour < 5.5f ? FolkAct::SitDoze : FolkAct::SitPaper; e.fit.seat = 0.445f;
        out.push_back(e);
    }
    if (length(arc - m_now.eye) < 50.0f) {
        EventPerson e;                                   // one at the bench with the arc, one with a broom
        e.pos = arc + Vec3(-0.75f, 0, 0.1f); e.pos.y = -9.18f; e.yaw = HALF_PI; e.seed = 0x51C4B7u; e.member = "the doorman"; e.act = FolkAct::OnHips;
        out.push_back(e);
        EventPerson b;
        b.pos = Vec3(arc.x - 5.0f, -9.18f, arc.z + 21.0f); b.yaw = 0.6f; b.seed = 0x51C4C3u; b.member = "with a broom"; b.act = FolkAct::Sweep;
        out.push_back(b);
    }
}

// ================================ what goes wrong ==================================
void UnderGame::today() {
    if (m_now.day != m_day) {
        m_day = m_now.day;
        for (int q : m_shut) nysub::setStairShut(q, false);
        m_shut.clear();
        for (int i = 0; i < nysub::stationCount(); ++i) if (const int q = UnderTrouble::shutStair(m_day, i); q >= 0 && m_shut.size() < 16) { m_shut.push_back(q); nysub::setStairShut(q, true); }
        m_solidNow.clear();
        for (int q : m_shut) {
            const nysub::Stair& s = nysub::allStairs()[(size_t)q];
            const Vec3 r(std::fabs(s.down.z), 0, std::fabs(s.down.x));
            m_solidNow.push_back({ s.mouth + s.down * 0.62f + Vec3(0, 0.55f, 0), r * 0.72f + Vec3(std::fabs(s.down.x), 0, std::fabs(s.down.z)) * 0.10f + Vec3(0, 0.55f, 0) });
        }
    }
    for (int i = 0; i < nysub::stationCount(); ++i) nysub::setWater(i, m_trouble.water(i));
}

Vec3 UnderGame::carried(const Vec3& feet, double seconds, float dt) const {
    Vec3 v;
    if (feet.y > -2.0f || !nysub::carriedBy(feet, seconds, v)) return Vec3();
    return v * dt;
}

// Down between the rails: whatever is in a car's way is hit by it, and the board
// beside the track is there for a reason.
void UnderGame::danger(const TrainRide& ride) {
    const Vec3& p = m_now.player;
    if (p.y > -7.6f || ride.aboard() || !m_now.afoot) return;
    const bool rested = m_now.seconds - m_blowAt > 1.6;
    if (rested && nysub::live(p)) {
        const uint32_t h = UnderRiders::mix((uint32_t)(m_now.seconds * 10.0), 3u);
        m_blow = { 42.0f, Vec3(h & 1u ? 1.6f : -1.6f, 1.5f, h & 2u ? 1.6f : -1.6f) };
        m_blowAt = m_now.seconds; m_note = "The third rail";
        m_sounds.push_back({ CityVoiceKind::Clatter, p, 0.9f, 0x5B300001u });
        return;
    }
    for (int t = 0; t < nysub::trainCount(); ++t) {
        if (!nysub::running(nysub::serviceOf(t))) continue;
        const int n = nysub::carsOf(t);
        if (lengthSq(nysub::car(m_now.seconds, t, n / 2).pos - p) > sq(190.0f)) continue;
        for (int i = 0; i < n; ++i) {
            const nysub::Car c = nysub::car(m_now.seconds, t, i);
            const Vec3 d = p - c.pos, f(std::sin(c.yaw), 0, std::cos(c.yaw)), r(f.z, 0, -f.x);
            const float along = dot(d, f), side = dot(d, r), ahead = dot(d, c.dir);
            if (std::fabs(d.y) > 1.02f || std::fabs(side) > nysub::kCarWide + 0.28f) continue;
            if (rested && c.speed > 0.6f && std::fabs(along) < nysub::kCarHalf + 0.35f) {
                const float v = std::min(c.speed, 11.0f);
                m_blow = { 10.0f + 9.5f * v, c.dir * (0.75f * v) + r * (side > 0 ? 2.2f : -2.2f) + Vec3(0, 1.2f + 0.12f * v, 0) };
                m_blowAt = m_now.seconds; m_note = "Hit by a train";
                return;
            }
            // The driver has seen him, for what it is worth.
            if ((i == 0 || i == n - 1) && ahead > 0.0f && ahead < 120.0f && c.speed > 2.0f && m_now.seconds - m_hornAt > 2.2) m_hornAt = m_now.seconds;
            if ((i == 0 || i == n - 1) && ahead > 0.0f && m_now.seconds - m_hornAt < 1.1) m_sounds.push_back({ CityVoiceKind::Horn, c.pos + Vec3(0, 2, 0), 1.0f, 0x5B300100u + (uint32_t)t });
        }
    }
}
bool UnderGame::struck(UnderBlow& out) {
    if (m_blow.damage <= 0.0f) return false;
    out = m_blow; m_blow = UnderBlow();
    return true;
}

// ================================ the loudspeakers =================================
void UnderGame::announce(const TrainRide& ride) {
    using namespace nysub;
    const double now = m_now.seconds;
    const uint32_t h = UnderRiders::mix((uint32_t)(int64_t)(now / 3.0), 11u);
    auto speak = [&](Pa& p, const std::string& text, float clear) {
        p.text = underGarble(text, clear, UnderRiders::mix(h, 5u)); p.at = now; p.lasts = 2.5 + 0.055 * (double)text.size();
        m_paNext = now + p.lasts + 6.0;
    };
    if (ride.under && ride.aboard()) {
        const Car c = car(now, ride.train, ride.index);
        const int next = nextStation(now, ride.train), k = serviceOf(ride.train);
        // Every conductor has his own way with a microphone, and keeps it.
        const float clear = 0.25f + 0.7f * UnderRiders::unitOf(UnderRiders::mix((uint32_t)ride.train, 71u));
        m_car.pos = inside(c, 0, 2.05f, ride.along + (ride.along > 0 ? -2.0f : 2.0f));
        const UnderTrouble::Event* e = m_trouble.now(k, now);
        if (e && c.station < 0 && now > m_paNext && (m_told != e->at || now - m_toldAt > 34.0)) { speak(m_car, UnderWords::stuck(*e, h), clear); m_told = e->at; m_toldAt = now; }
        else if (c.station < 0 && c.speed > 6.0f && m_carSaid != next) { m_carSaid = next; speak(m_car, UnderWords::leaving(ride.train, next, h), clear); }
        else if (c.station >= 0 && c.door > 0.2f && m_carSaid == next) { m_carSaid = -1 - next; speak(m_car, UnderWords::coming(ride.train, next, h), clear); }
        if (now - m_car.at < m_car.lasts) m_speech.push_back({ 0x5D000001u, m_car.text, m_car.pos, (float)(now - m_car.at), (float)m_car.lasts, 9.0f });
        return;
    }
    m_told = -1e9; m_carSaid = -1;
    const UnderWays* w = m_riders.ways();
    if (!w || m_now.eye.y > -2.5f) return;
    // From the horn nearest to him, over the platform he is on.
    int edge = -1; float d = 30.0f;
    for (int i = 0; i < (int)w->edges.size(); ++i) {
        const UnderEdge& e = w->edges[(size_t)i];
        const Station& t = stationAt(e.station);
        const Way q = wayOf(t.line);
        const float a = std::fabs(dot(m_now.player - q.o, q.across()) - e.a) + 2.0f * std::fabs(m_now.player.y - t.platformY());
        if (a < d) { d = a; edge = i; }
    }
    if (edge < 0) return;
    const UnderEdge& e = w->edges[(size_t)edge];
    const Station& t = stationAt(e.station);
    const Way q = wayOf(t.line);
    const float s = clampf(dot(m_now.player - q.o, q.along()) + 3.0f, e.s0 + 1.0f, e.s1 - 1.0f);
    if (now - m_pa.at > m_pa.lasts) m_pa.pos = q.p(e.a + 1.4f * (float)e.side, t.platformY() + 2.75f, s);
    if (now > m_paNext) {
        const float clear = 0.15f + 0.6f * UnderRiders::unitOf(UnderRiders::mix((uint32_t)e.station, 72u));
        const UnderTrouble::Event* bad = nullptr;
        for (int k = 0; k < (int)services().size(); ++k) if (const UnderTrouble::Event* x = m_trouble.now(k, now); x && services()[(size_t)k].line == t.line) bad = x;
        const Arrival* in = nullptr;
        const std::vector<Arrival> soon = arrivals(now, e.station, 16.0);
        for (const Arrival& a : soon) if (now < a.at && a.train != m_said && a.side == e.side && std::fabs(a.a - e.a) < 3.0f) { in = &a; break; }
        if (in) { m_said = in->train; speak(m_pa, UnderWords::arriving(in->train, in->bound, h), clear); m_sounds.push_back({ CityVoiceKind::DoorChime, m_pa.pos, 0.35f, 0x5D000100u }); }
        else if (bad && now - m_toldAt > 28.0) { m_toldAt = now; speak(m_pa, UnderWords::late(*bad, h), clear); }
        else { if (h % 3u == 0) speak(m_pa, UnderWords::idle(e.station, m_now.day, m_now.weekend, m_trouble.flood(), h >> 3), clear); m_paNext = now + 28.0; }
    }
    if (now - m_pa.at < m_pa.lasts) m_speech.push_back({ 0x5D000002u, m_pa.text, m_pa.pos, (float)(now - m_pa.at), (float)m_pa.lasts, 26.0f });
}

// ================================ which way to go ==================================
void UnderGame::guide(const TrainRide& ride) {
    using namespace nysub;
    if (!m_now.marked) { m_wayLine.clear(); m_wayAt = -1e9; return; }
    const bool aboard = ride.under && ride.aboard(), below = m_now.player.y < -2.0f;
    bool mouth = false;
    if (!below && !ride.aboard()) for (const Stair& q : allStairs()) mouth = mouth || lengthXZ(q.mouth - m_now.player) < 9.0f;
    if (!aboard && !below && !mouth) { m_wayLine.clear(); return; }
    const bool moved = lengthXZ(m_now.mark - m_wayTo) > 5.0f;
    if (moved || m_now.seconds - m_wayAt > (aboard ? 1e9 : 5.0) || m_now.seconds < m_wayAt) {
        m_wayAt = m_now.seconds; m_wayTo = m_now.mark;
        // From a train the way goes on from its next stop.
        const Vec3 from = aboard ? [&] { const Station& t = stationAt(nextStation(m_now.seconds, ride.train)); return wayOf(t.line).p(middle(t.line, t.mid), t.platformY(), t.mid); }() : m_now.player;
        if (!aboard || moved || !m_route.any) m_route = underRoute(from, m_now.mark, m_shut);
    }
    if (!m_route.any || (!aboard && m_route.seconds > 0.95 * m_route.onFoot)) { m_wayLine = below && !aboard ? "to the mark: quicker on foot" : ""; return; }
    if (aboard) m_wayLine = underRouteNext(m_route, nextStation(m_now.seconds, ride.train), ride.train, m_now.seconds);
    else if (below && m_riders.station() >= 0) m_wayLine = underRouteNext(m_route, m_riders.station(), -1, m_now.seconds);
    else m_wayLine = "to the mark by subway: " + underRouteLine(m_route);
}

UnderPerson* UnderGame::player_() {
    UnderPerson* best = nullptr;
    float d = sq(2.0f);
    for (auto& p : m_riders.people()) if (p->role == UnderRole::Child && p->part == 0 && lengthSq(p->pos - m_now.player) < d) return p.get();
    if (m_now.cash < 1) return nullptr;
    for (auto& p : m_riders.people())
        if ((p->role == UnderRole::Busker || p->role == UnderRole::Beggar) && !p->aboard() && lengthSq(p->pos - m_now.player) < d) { d = lengthSq(p->pos - m_now.player); best = p.get(); }
    return best;
}
bool UnderGame::offer(char* out, int n) const {
    const UnderPerson* p = m_now.player.y > -1.0f ? nullptr : const_cast<UnderGame*>(this)->player_();
    if (!p) return false;
    std::snprintf(out, (size_t)n, p->role == UnderRole::Child ? "F  take the child by the hand" : "F  a dollar in the case");
    return true;
}
bool UnderGame::press() {
    UnderPerson* p = m_now.player.y > -1.0f ? nullptr : player_();
    if (!p) return false;
    if (p->role == UnderRole::Child) { p->part = 1; m_riders.say(*p, "She has a blue hat. Or he. I forgot.", m_now.seconds); m_note = "Find whoever is looking for the child"; return true; }
    static const char* const thanks[] = { "Much obliged.", "You have an ear, my friend.", "That one was for you, then.", "Bless your pockets." };
    --m_money;
    m_riders.say(*p, thanks[UnderRiders::mix(p->seed, (uint32_t)m_now.seconds) % 4u], m_now.seconds);
    return true;
}
bool UnderGame::notice(char* out, int n) {
    if (m_note.empty()) return false;
    std::snprintf(out, (size_t)n, "%s", m_note.c_str());
    m_note.clear();
    return true;
}

bool UnderGame::ambient(const Vec3& eye, const TrainRide& ride, float room, float& out) const {
    if (ride.under && ride.aboard()) { out = m_trouble.dark(nysub::serviceOf(ride.train), m_now.seconds) ? 0.05f : 0.30f; return true; }
    if (eye.y > -1.6f || room > 0.5f) return false;      // not under, or near enough to the sky
    out = room;                                          // the same at midnight as at noon: it is lit by its own lamps
    return true;
}

void UnderGame::lights(Renderer& gfx, double seconds, const Vec3& eye, const TrainRide& ride) const {
    auto tube = [&](const nysub::Car& c, float z, float power) {
        PunctualLight p;
        p.position = nysub::inside(c, 0.0f, 1.78f, z);
        p.color = Vec3(1.0f, .97f, .90f);
        p.intensity = power; p.range = 6.5f;
        gfx.addLight(p);
    };
    if (ride.under && ride.aboard()) {
        const nysub::Car c = nysub::car(seconds, ride.train, ride.index);
        if (m_trouble.dark(nysub::serviceOf(ride.train), seconds)) { tube(c, 3.6f, 0.7f); return; }          // one lamp has a battery
        for (float z : { -5.2f, -1.8f, 1.8f, 5.2f }) tube(c, z, 5.5f);
        for (int e : { -1, 1 }) if (ride.index + e >= 0 && ride.index + e < nysub::carsOf(ride.train)) tube(nysub::car(seconds, ride.train, ride.index + e), 0.0f, 9.0f);
        return;
    }
    if (eye.y > -2.0f) return;
    struct Near { float d; nysub::Car c; };
    std::vector<Near> all;
    for (int t = 0; t < nysub::trainCount(); ++t) {
        const int n = nysub::carsOf(t);
        if (!nysub::running(nysub::serviceOf(t)) || lengthSq(nysub::car(seconds, t, n / 2).pos - eye) > sq(90.0f)) continue;
        for (int i = 0; i < n; ++i) { const nysub::Car c = nysub::car(seconds, t, i); const float d = length(c.pos - eye); if (d < 26.0f) all.push_back({ d, c }); }
    }
    if (const float arc = nysub::weldingAt(seconds); arc > 0.0f && lengthSq(nysub::weldingPlace() - eye) < sq(55.0f)) {
        PunctualLight p;
        p.position = nysub::weldingPlace() + Vec3(-0.25f, 0.25f, 0);
        p.color = Vec3(.62f, .78f, 1.0f); p.intensity = 95.0f * arc; p.range = 17.0f;
        gfx.addLight(p);
    }
    // What comes down a tunnel is seen first on its walls.
    for (int t = 0; t < nysub::trainCount(); ++t) {
        if (!nysub::running(nysub::serviceOf(t))) continue;
        const nysub::Car a = nysub::car(seconds, t, 0), b = nysub::car(seconds, t, nysub::carsOf(t) - 1);
        const nysub::Car& head = dot(a.pos - b.pos, a.dir) > 0.0f ? a : b;
        if (head.speed < 0.5f || lengthSq(head.pos - eye) > sq(90.0f) || dot(eye - head.pos, head.dir) < 0.0f) continue;
        PunctualLight p;
        p.position = head.pos + head.dir * 10.5f + Vec3(0, 1.6f, 0);
        p.color = Vec3(1.0f, .90f, .70f); p.intensity = 42.0f; p.range = 26.0f;
        gfx.addLight(p);
        break;
    }
    std::sort(all.begin(), all.end(), [](const Near& a, const Near& b) { return a.d < b.d; });
    for (size_t i = 0; i < all.size() && i < 3; ++i) for (float z : { -3.6f, 3.6f }) tube(all[i].c, z, 7.0f);
}

bool UnderGame::tour(int n, Vec3& feet, float& yaw) {
    using namespace nysub;
    int k = 0;
    for (int i = 0; i < stationCount(); ++i) {
        const Station& t = stationAt(i);
        const LineLook& l = lineOf(t.line);
        auto at = [&](float a, float y, float s, float da, float ds) {
            feet = (l.ns ? Vec3(l.o.x + a, y, s) : Vec3(s, y, l.o.z + a));
            yaw = l.ns ? std::atan2(da, ds) : std::atan2(ds, da);
        };
        const auto plats = platformMiddles(i);
        // Along the platform from one end; across it; the shaft from its foot, or the hall.
        if (n == k++) { at(plats.first, t.platformY(), t.mid - 0.55f * t.half, 0.25f, 1.0f); return true; }
        if (n == k++) { at(plats.first, t.platformY(), t.mid + 0.3f * t.half, plats.second, 0.35f); return true; }
        if (const Shaft q = shaftOf(i); q.any) {
            if (n == k++) { at(q.mid, q.yBot, q.foot + 1.0f * (float)q.dir, 0, -(float)q.dir); return true; }
        }
        if (t.host < 0 && t.kerb > 0 && t.stops()) { if (n == k++) { feet = Vec3(t.avenue - 3.0f, kHallY, t.cross - 5.0f); yaw = 0.5f; return true; } }
    }
    // Behind the scenes: the signal room, the shed from its throat and from its end, the pit.
    if (n == k++) { feet = signalSeat(yaw) + Vec3(0.35f, 0, 1.25f); yaw = -2.0f; return true; }
    if (n == k++) { feet = Vec3(-320.0f, -9.18f, -789.0f); yaw = 0.35f; return true; }
    if (n == k++) { feet = Vec3(-315.6f, -9.18f, -741.0f); yaw = PI + 0.12f; return true; }
    if (n == k++) { feet = Vec3(-319.0f, -10.50f, -756.0f); yaw = 0.0f; return true; }
    if (n == k++) { feet = Vec3(-327.6f, -9.18f, -811.0f); yaw = 0.25f; return true; }       // from the tunnel
    return false;
}

} // namespace pm
