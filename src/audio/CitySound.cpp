#include "CitySound.h"
#include "../world/NewYork.h"
#include <algorithm>
#include <cstring>

namespace pm {
namespace {

constexpr float kAir = 343.0f;
constexpr float kLoud = 1.7f;                 // a street at noon lies some 25 dB under full scale
constexpr float kFaint = 0.003f;              // under this nobody would know

// How many of each group may sound together, in the order of CityGroup.
constexpr int kMostOf[(int)CityGroup::Count] = { 6, 10, 4, 2, 4, 2, 4, 3, 3, 3, 2, 1, 3 };

enum Tag : uint64_t { TagTrain = 1, TagCar, TagBoat, TagSiren, TagPlace, TagPeople, TagBed, TagPass, TagEvent, TagNoise };
uint64_t keyOf(Tag t, int part, uint32_t id) { return ((uint64_t)t << 48) | ((uint64_t)(uint32_t)part << 32) | id; }

Vec3 nearestOn(const Vec3& a, const Vec3& b, const Vec3& p) {
    const Vec3 d = b - a;
    const float l = lengthSq(d);
    return l < 1.0e-6f ? a : a + d * saturate(dot(p - a, d) / l);
}

float hash01(uint32_t s) { s *= 2654435761u; s ^= s >> 15; s *= 2246822519u; return (float)(s >> 8) / 16777216.0f; }

} // namespace

// The city's day, hour by hour. Two rush hours, a lunch, and four in the morning.
CityDay cityDay(float hour) {
    static constexpr float kHour[24][6] = {
        // traffic people work shops birds play
        { .30f, .25f, 0, .12f, .04f, 0 },      { .18f, .15f, 0, .08f, .04f, 0 },      { .12f, .08f, 0, .05f, .03f, 0 },
        { .08f, .05f, 0, .04f, .05f, 0 },      { .06f, .03f, 0, .04f, .20f, 0 },      { .14f, .06f, 0, .05f, .80f, 0 },
        { .38f, .20f, 0, .15f, 1.0f, 0 },      { .75f, .50f, .5f, .40f, .90f, .05f }, { 1.0f, .80f, 1.0f, .60f, .75f, .15f },
        { .92f, .75f, 1.0f, .70f, .65f, .35f },{ .78f, .70f, 1.0f, .80f, .60f, .60f },{ .76f, .80f, 1.0f, .90f, .60f, .75f },
        { .80f, 1.0f, .35f, 1.0f, .55f, .70f },{ .78f, .95f, 1.0f, 1.0f, .55f, .75f },{ .80f, .80f, 1.0f, .90f, .55f, .85f },
        { .86f, .80f, 1.0f, .90f, .60f, 1.0f },{ .96f, .88f, .9f, .95f, .65f, 1.0f }, { 1.0f, 1.0f, .3f, 1.0f, .70f, .90f },
        { .98f, .98f, 0, 1.0f, .75f, .70f },   { .84f, .90f, 0, .90f, .60f, .45f },   { .70f, .80f, 0, .75f, .25f, .20f },
        { .60f, .70f, 0, .55f, .08f, .05f },   { .50f, .55f, 0, .35f, .05f, 0 },      { .40f, .40f, 0, .20f, .04f, 0 } };
    hour -= 24.0f * std::floor(hour / 24.0f);
    const int a = std::min((int)hour, 23), b = (a + 1) % 24;
    const float t = hour - (float)a;
    float v[6];
    for (int i = 0; i < 6; ++i) v[i] = lerpf(kHour[a][i], kHour[b][i], t);
    return { v[0], v[1], v[2], v[3], v[4], v[5] };
}

// ---- setting up ------------------------------------------------------------------
void CitySound::initEmpty(uint32_t seed) {
    m_house.clear(); m_place.clear(); m_placeRoom.clear(); m_spot.clear(); m_room.clear();
    m_event.clear(); m_track.clear();
    m_cand.reserve(512); m_order.reserve(512); m_event.reserve(32); m_track.reserve(256);
    for (Voice& v : m_voice) v = Voice();
    m_rng = seed ? seed : 1u;
    m_serial = m_eventNo = 0;
    m_clock = m_bellRest = 0.0;
    m_hourWas = -1.0f;
    m_earRoom = m_bell = -1;
    m_houses = false;
    m_sirenWait = 25.0f + 60.0f * unit();
    m_pass.on = false;
    m_stats = CitySoundStats();
    m_last = CityOrders();
}

void CitySound::init(const NewYork& city, uint32_t seed) {
    initEmpty(seed);
    m_houses = true;
    for (const NyBlock& b : city.blocks()) {
        if (b.zone == NyZone::Park || b.zone == NyZone::Strip || b.zone == NyZone::Shore) continue;
        // A landmark's own boxes are not in the layout; every one of them is tall.
        addWall(b.x0, b.z0, b.x1, b.z1, b.zone == NyZone::Landmark ? 35.0f : std::max(b.top, 10.0f));
    }
    std::vector<CityPlace> all;
    cityPlaces(city, all);
    for (const CityPlace& p : all) addPlace(p);
}

void CitySound::addPlace(const CityPlace& p) {
    const int i = (int)m_place.size();
    m_place.push_back(p);
    m_placeRoom.push_back(roomAt((p.a + p.b) * 0.5f));
    if (p.kind == CityVoiceKind::HourBell) m_bell = i;
    else if (cityVoiceLife(p.kind, p.variant, p.seed) > 0.0f) m_spot.push_back(i);
}

void CitySound::settleRooms() {
    for (size_t i = 0; i < m_place.size(); ++i) m_placeRoom[i] = roomAt((m_place[i].a + m_place[i].b) * 0.5f);
}

// The smallest room around a point: a booth in a hall is the booth.
int CitySound::roomAt(const Vec3& p) const {
    int best = -1;
    float least = 1.0e30f;
    for (size_t i = 0; i < m_room.size(); ++i) {
        const CityRoom& r = m_room[i];
        if (p.x < r.lo.x || p.x > r.hi.x || p.y < r.lo.y - 0.2f || p.y > r.hi.y || p.z < r.lo.z || p.z > r.hi.z) continue;
        const Vec3 d = r.hi - r.lo;
        if (d.x * d.y * d.z < least) { least = d.x * d.y * d.z; best = (int)i; }
    }
    return best;
}

float CitySound::unit() {
    m_rng ^= m_rng << 13; m_rng ^= m_rng >> 17; m_rng ^= m_rng << 5;
    return (float)(m_rng >> 8) / 16777216.0f;
}

// ---- the ear -----------------------------------------------------------------------
float CitySound::through(const Vec3& a, const Vec3& b) const {
    const Vec3 d = b - a;
    const float run = lengthXZ(d);
    if (run < 1.0f) return 0.0f;
    float sum = 0.0f;
    for (const House& h : m_house) {
        if (std::max(a.x, b.x) < h.x0 || std::min(a.x, b.x) > h.x1 || std::max(a.z, b.z) < h.z0 || std::min(a.z, b.z) > h.z1) continue;
        float t0 = 0.0f, t1 = 1.0f;
        const float o[2] = { a.x, a.z }, s[2] = { d.x, d.z }, lo[2] = { h.x0, h.z0 }, hi[2] = { h.x1, h.z1 };
        bool hit = true;
        for (int k = 0; k < 2 && hit; ++k) {
            if (std::fabs(s[k]) < 1.0e-5f) { hit = o[k] > lo[k] && o[k] < hi[k]; continue; }
            float u = (lo[k] - o[k]) / s[k], v = (hi[k] - o[k]) / s[k];
            if (u > v) std::swap(u, v);
            t0 = std::max(t0, u); t1 = std::min(t1, v);
            hit = t0 < t1;
        }
        if (!hit) continue;
        // Over the roof on the way? Then only as much of it as is under the line.
        const float y = a.y + d.y * 0.5f * (t0 + t1), under = saturate((h.top + 2.0f - y) / 6.0f);
        sum += (t1 - t0) * run * under;
    }
    return sum;
}

void CitySound::weigh(Cand& c, const CityFeed& f) const {
    const CityVoiceInfo& info = cityVoiceInfo(c.kind);
    const Vec3 d = c.pos - f.ear;
    c.dist = c.bed ? 0.0f : length(d);
    c.open = 1.0f; c.cut = 18000.0f; c.fall = 1.0f;
    const bool sameRoom = c.room == m_earRoom;
    if (!c.bed) {
        float away = c.dist;
        const bool outside = m_houses && c.room < 0 && m_earRoom < 0 && f.ear.y > -1.5f && c.pos.y > -1.5f;
        if (outside && away > 20.0f) {
            // Down one street the walls keep a sound together: it carries further than
            // it would over a field.
            bool along = false;
            for (float x : ny::kAvenueX) along = along || (std::fabs(c.pos.x - x) < ny::kAvenueHalf && std::fabs(f.ear.x - x) < ny::kAvenueHalf);
            const float z = ny::streetZ((int)std::lround((f.ear.z + 960.0f) / 80.0f));
            along = along || (std::fabs(c.pos.z - z) < 9.0f && std::fabs(f.ear.z - z) < 9.0f);
            if (along) away = 20.0f + 0.72f * (away - 20.0f);
            else {
                const float wall = through(f.ear, c.pos);
                // Round the corners and over the roofs: never nothing, never the top.
                c.open = lerpf(1.0f, 0.16f, 1.0f - std::exp(-wall / 45.0f));
                c.cut = 16000.0f * std::exp(-3.6f * (1.0f - std::exp(-wall / 25.0f)));
            }
        }
        const float u = 1.0f - saturate(away / info.reach);
        c.fall = info.ref / std::max(info.ref, away) * u * (2.0f - u);
        c.cut = std::min(c.cut, 18000.0f * std::exp(-c.dist / 420.0f));
    }
    if (!sameRoom) {
        const float in = m_earRoom >= 0 ? m_room[(size_t)m_earRoom].muffle : 0.0f, of = c.room >= 0 ? m_room[(size_t)c.room].muffle : 0.0f;
        const float m = 1.0f - (1.0f - saturate(in)) * (1.0f - saturate(of));
        c.open *= lerpf(1.0f, 0.07f, std::pow(m, 0.8f));
        c.cut = std::min(c.cut, 16000.0f * std::exp(-4.0f * m));
    } else if (m_earRoom < 0 && !c.bed && (f.ear.y < -1.5f) != (c.pos.y < -1.5f)) {       // the pavement in between
        c.open *= 0.12f;
        c.cut = std::min(c.cut, 420.0f);
    }
    if (f.cabin > 0.0f && c.kind != CityVoiceKind::RoomTone) {
        c.open *= lerpf(1.0f, 0.42f, saturate(f.cabin));
        c.cut = std::min(c.cut, 16000.0f * std::exp(-2.7f * saturate(f.cabin)));
    }
    const float loud = info.level * c.gain * c.busy * c.fall * c.open;
    c.score = loud < kFaint ? 0.0f : loud * info.weight;
}

// ---- everything that could be heard --------------------------------------------------
CitySound::Cand* CitySound::add(uint64_t key, CityVoiceKind kind, int variant, const Vec3& pos, const Vec3& vel, float gain, float busy) {
    if (m_cand.size() >= 512 || gain <= 0.0f) return nullptr;
    Cand c = {};
    c.key = key; c.kind = kind; c.variant = variant;
    c.seed = (uint32_t)(key * 0x9E3779B97F4A7C15ull >> 32) | 1u;
    c.pos = pos; c.vel = vel; c.gain = gain; c.busy = busy;
    c.room = -1;
    m_cand.push_back(c);
    return &m_cand.back();
}

void CitySound::fire(CityVoiceKind kind, int variant, const Vec3& pos, const Vec3& vel, uint64_t on, float gain) {
    if (m_event.size() >= 24) return;
    Event e;
    e.key = keyOf(TagEvent, 0, ++m_eventNo);
    e.kind = kind; e.variant = variant;
    e.seed = m_rng ^ (m_eventNo * 40503u);
    e.pos = pos; e.vel = vel; e.on = on; e.gain = gain; e.age = 0.0f;
    e.life = cityVoiceLife(kind, variant, e.seed);
    m_event.push_back(e);
}

CitySound::Track& CitySound::track(uint64_t key, const Vec3& pos, float dt) {
    for (Track& t : m_track)
        if (t.key == key) {
            const Vec3 v = (pos - t.pos) * (1.0f / dt);
            // Sixty metres a second is not driving, it is being put somewhere else.
            const bool jumped = lengthSq(v) > 3600.0f;
            const Vec3 to = jumped ? Vec3() : v;
            t.vel += (to - t.vel) * (1.0f - std::exp(-dt * 5.0f));
            t.pos = pos;
            t.seen = true;
            return t;
        }
    Track n = {};
    n.key = key; n.pos = pos; n.seen = true; n.speed = -1.0f;
    m_track.push_back(n);
    return m_track.back();
}

void CitySound::gatherTrains(const CityFeed& f, float dt) {
    for (int i = 0; i < f.trainCount; ++i) {
        const CityTrain& t = f.trains[i];
        const Vec3 at = nearestOn(t.a, t.b, f.ear), v = t.dir * t.speed;
        if (length(at - f.ear) > 340.0f) continue;
        const uint32_t id = (uint32_t)t.id;
        Track& k = track(keyOf(TagTrain, 0, id), t.a, dt);
        if (k.speed < 0.0f) { k.speed = t.speed; k.door = t.door; }
        k.change += ((t.speed - k.speed) / dt - k.change) * (1.0f - std::exp(-dt * 4.0f));
        k.speed = t.speed;
        k.stood = t.speed < 0.3f ? k.stood + dt : 0.0f;
        const int sort = t.under ? 1 : 0, room = t.under && f.ear.y < -1.5f ? m_earRoom : -1;
        // Down there the tunnel is one long mouth: a train is heard on the platform before
        // it is seen. From a hall a storey higher, only what comes down the stairs.
        const float storey = t.under && f.ear.y < -1.5f && f.ear.y - at.y > 5.0f ? 0.45f : 1.0f;
        const float go = saturate(t.speed / 10.0f), brake = saturate(-k.change / 1.1f), pull = saturate(k.change / 1.0f);
        auto voice = [&](int part, CityVoiceKind kind, const Vec3& p, float gain, float busy, float effort) {
            if (Cand* c = add(keyOf(TagTrain, part, id), kind, sort, p, v, storey * gain, busy)) { c->drive.speed = t.speed; c->drive.effort = effort; c->room = room; }
        };
        if (t.speed > 0.2f) {
            voice(1, CityVoiceKind::TrainRoll, at, 1.0f, 0.1f + 0.9f * go, 0.5f);
            if (!t.under) voice(2, CityVoiceKind::TrainViaduct, at - Vec3(0, 1.5f, 0), 1.0f, 0.1f + 0.9f * go, 0.5f);
        }
        voice(3, CityVoiceKind::TrainMotor, at, 1.0f, 0.35f + 0.5f * pull, 0.15f + 0.85f * pull);
        if (brake > 0.06f || (k.stood > 0.0f && k.stood < 2.5f)) voice(4, CityVoiceKind::TrainBrake, at, 1.0f, std::max(brake, 0.25f), brake);
        if (t.curve > 0.05f && t.speed > 1.0f) voice(5, CityVoiceKind::TrainSqueal, at, 1.0f, t.curve * go, t.curve);
        if (k.door <= 0.02f && t.door > 0.02f) fire(CityVoiceKind::DoorChime, 0, at + Vec3(0, 2, 0), Vec3());
        if (k.door >= 0.98f && t.door < 0.98f) fire(CityVoiceKind::DoorChime, 1, at + Vec3(0, 2, 0), Vec3());
        k.door = t.door;
    }
}

void CitySound::gatherCars(const CityFeed& f, float dt) {
    static constexpr CityHorn kHorn[(int)CityEngine::Count] = { CityHorn::Compact, CityHorn::Sedan, CityHorn::Large, CityHorn::Sedan, CityHorn::Lorry, CityHorn::Lorry, CityHorn::Large, CityHorn::Sedan };
    int waiting = 0;
    uint64_t impatient = 0;
    Vec3 where;
    int  tone = 0;
    for (int i = 0; i < f.carCount; ++i) {
        const CityCar& c = f.cars[i];
        const uint32_t id = (uint32_t)c.id;
        const uint64_t key = keyOf(TagCar, 0, id);
        const float away = length(c.pos - f.ear), speed = length(c.vel);
        if (away > 420.0f) continue;
        Track& k = track(key, c.pos, dt);
        if (k.speed < 0.0f) { k.speed = speed; k.honk = c.honking; k.doors = c.doors; }
        k.vel = c.vel;
        const bool heavy = c.engine == CityEngine::Lorry || c.engine == CityEngine::Bus;
        const int  horn = (int)kHorn[(int)c.engine];
        if (c.honking && !k.honk) fire(CityVoiceKind::Horn, horn, c.pos, c.vel, key);
        if (heavy && speed < 0.3f && k.speed >= 0.3f && away < 90.0f) fire(CityVoiceKind::AirBrake, 0, c.pos, Vec3(), key);
        if (c.doors && !k.doors && away < 90.0f) fire(CityVoiceKind::AirBrake, 1, c.pos, Vec3(), key);
        k.honk = c.honking; k.doors = c.doors; k.speed = speed;
        k.stood = speed < 0.3f ? k.stood + dt : 0.0f;
        // One of those who have been standing: any of them, each as likely.
        if (k.stood > 4.0f && !c.doors && away < 180.0f && unit() * (float)++waiting < 1.0f) { impatient = key; where = c.pos; tone = horn; }
        if (away > cityVoiceInfo(CityVoiceKind::Vehicle).reach) continue;
        const float roll = std::min(std::pow(speed / 14.0f, 1.3f), 1.6f);
        if (Cand* v = add(keyOf(TagCar, 1, id), CityVoiceKind::Vehicle, (int)c.engine, c.pos, c.vel, 1.0f, (heavy ? 0.45f : 0.22f) + 0.35f * c.effort + 0.6f * roll)) {
            v->drive.speed = speed; v->drive.effort = c.effort; v->drive.wet = f.wet;
        }
        if (c.reversing) add(keyOf(TagCar, 2, id), CityVoiceKind::ReverseBeep, (int)(id & 1u), c.pos, c.vel, 1.0f, 0.8f);
    }
    if (impatient && now(0.05f + 0.10f * cityDay(f.hour).traffic, dt)) fire(CityVoiceKind::Horn, tone, where, Vec3(), impatient);
}

void CitySound::gatherBoats(const CityFeed& f, float dt) {
    for (int i = 0; i < f.boatCount; ++i) {
        const CityBoat& b = f.boats[i];
        const uint32_t id = (uint32_t)b.id;
        const float away = length(b.pos - f.ear);
        if (away > 1700.0f) continue;
        if (b.kind == CityBoatKind::Buoy) {
            if (Cand* c = add(keyOf(TagBoat, 1, id), CityVoiceKind::BuoyBell, 0, b.pos, Vec3(), 1.0f, 0.7f)) c->drive.effort = saturate(0.25f + f.wind / 14.0f);
            continue;
        }
        if (b.kind == CityBoatKind::Sail) continue;                       // that is the point of them
        const uint64_t key = keyOf(TagBoat, 0, id);
        Track& k = track(key, b.pos, dt);
        const float speed = length(k.vel);
        const int sort = (int)b.kind;
        if (Cand* c = add(keyOf(TagBoat, 1, id), CityVoiceKind::ShipEngine, sort, b.pos, k.vel, 1.0f, 0.5f + 0.5f * saturate(speed / 6.0f))) c->drive.speed = speed;
        // The ferry says so when it leaves; the others when they feel like it.
        if (speed < 0.3f) k.stood += dt;
        else if (speed > 0.8f) {
            if (k.stood > 3.0f && b.kind == CityBoatKind::Ferry) fire(CityVoiceKind::ShipHorn, 0, b.pos, k.vel, key);
            k.stood = 0.0f;
            if (b.kind != CityBoatKind::Ferry && now(f.hour > 6.0f && f.hour < 22.0f ? 0.005f : 0.0012f, dt)) fire(CityVoiceKind::ShipHorn, sort, b.pos, k.vel, key);
        }
    }
}

float CitySound::awake(const CityPlace& p, const CityFeed& f) const {
    const CityDay d = cityDay(f.hour);
    const float dry = saturate(1.0f - 1.6f * f.rain);
    float v = 1.0f;
    switch (p.when) {
    case CityWhen::Traffic:  v = d.traffic; break;
    case CityWhen::People:   v = d.people * (0.6f + 0.4f * dry); break;
    case CityWhen::Work:     v = d.work * (0.4f + 0.6f * dry); break;
    case CityWhen::Shops:    v = d.shops; break;
    case CityWhen::Birds:    v = d.birds * (0.3f + 0.7f * dry); break;
    case CityWhen::Play:     v = d.play * dry; break;
    case CityWhen::Buskers:  v = saturate((f.hour - 9.5f) * 2.0f) * saturate((22.0f - f.hour) * 2.0f) * (p.a.y < -1.5f ? 1.0f : dry); break;
    case CityWhen::Windy:    v = saturate((f.wind - 2.0f) / 10.0f); break;
    case CityWhen::Carousel: {
        // The ride as NyParkMove turns it: a hundred seconds in every hundred and forty,
        // ten to get up to speed and ten to run down.
        const float t = (float)std::fmod(f.seconds, 140.0);
        v = saturate(t / 10.0f) * saturate((100.0f - t) / 10.0f) * saturate((f.hour - 9.0f) * 2.0f) * saturate((21.0f - f.hour) * 2.0f);
        break;
    }
    default: break;
    }
    if (p.off > 0.0f && std::fmod(m_clock + (double)(hash01(p.seed) * (p.on + p.off)), (double)(p.on + p.off)) > (double)p.on) return 0.0f;
    return v;
}

void CitySound::gatherPlaces(const CityFeed& f) {
    for (size_t i = 0; i < m_place.size(); ++i) {
        const CityPlace& p = m_place[i];
        const Vec3 at = nearestOn(p.a, p.b, f.ear);
        const float reach = cityVoiceInfo(p.kind).reach;
        if (lengthSq(at - f.ear) > reach * reach || cityVoiceLife(p.kind, p.variant, p.seed) > 0.0f) continue;
        const float up = awake(p, f);
        if (up < 0.04f) continue;
        if (Cand* c = add(keyOf(TagPlace, 0, (uint32_t)i), p.kind, p.variant, at, Vec3(), p.gain * (0.35f + 0.65f * up), 0.35f + 0.65f * up)) {
            c->seed = p.seed;
            c->room = m_placeRoom[i];
            c->drive.effort = up;
            c->drive.wet = f.wet;
            c->drive.speed = f.wind;
        }
    }
    for (int i = 0; i < f.noiseCount; ++i) {
        const CityNoise& n = f.noise[i];
        const float reach = cityVoiceInfo(n.kind).reach;
        if (n.gain < 0.02f || lengthSq(n.pos - f.ear) > reach * reach) continue;
        if (Cand* c = add(keyOf(TagNoise, 0, n.id), n.kind, n.variant, n.pos, Vec3(), n.gain, 0.9f)) {
            c->seed = n.id;
            c->room = m_earRoom;
            c->drive.effort = saturate(n.gain);
            c->drive.wet = f.wet;
            c->drive.speed = f.wind;
        }
    }
}

// Whoever is close enough to be overheard, as one murmur in the middle of them.
void CitySound::gatherPeople(const CityFeed& f) {
    Vec3 sum;
    float all = 0.0f;
    for (int i = 0; i < f.peopleCount; ++i) {
        const float d = length(f.people[i] - f.ear), w = saturate(1.0f - d / 22.0f) / (1.0f + d / 7.0f);
        if (d < 1.0f) continue;                                          // the listener
        sum += f.people[i] * w;
        all += w;
    }
    if (all < 0.12f) return;
    const float many = saturate(all / 3.5f);
    if (Cand* c = add(keyOf(TagPeople, 0, 1), CityVoiceKind::Murmur, 0, sum * (1.0f / all) + Vec3(0, 1.5f, 0), Vec3(), 0.35f + 0.65f * many, 0.3f + 0.7f * many)) {
        c->drive.effort = many;
        c->room = m_earRoom;
    }
}

void CitySound::strikeHour(const CityFeed& f) {
    const float was = m_hourWas;
    m_hourWas = f.hour;
    if (was < 0.0f || m_bell < 0) return;
    float on = f.hour - was;
    if (on < -12.0f) on += 24.0f;
    // A clock that is set is not a clock that strikes.
    if (on <= 0.0f || on > 0.2f || (int)std::floor(was) == (int)std::floor(f.hour)) return;
    // The game's hour may be under a minute long. A bell that never rests is no clock.
    if (m_clock < m_bellRest) return;
    m_bellRest = m_clock + 150.0;
    fire(CityVoiceKind::HourBell, ((int)std::floor(f.hour) + 11) % 12 + 1, m_place[(size_t)m_bell].a, Vec3());
}

// What nobody planned: doors, dogs, and horns from the next street.
void CitySound::chance(const CityFeed& f, float dt) {
    const CityDay day = cityDay(f.hour);
    auto pick = [&](CityVoiceKind kind, float reach) {
        int best = -1, seen = 0;
        for (int i : m_spot) {
            const CityPlace& p = m_place[(size_t)i];
            if (p.kind == kind && lengthSq(p.a - f.ear) < reach * reach && unit() * (float)++seen < 1.0f) best = i;
        }
        return best;
    };
    if (now(0.16f * day.shops, dt)) {
        const int i = pick(CityVoiceKind::ShopDoor, 38.0f);
        if (i >= 0) fire(CityVoiceKind::ShopDoor, 0, m_place[(size_t)i].a, Vec3());
    }
    if (now(0.012f + 0.05f * day.play, dt)) {
        const int i = pick(CityVoiceKind::Dog, 190.0f);
        if (i >= 0 && awake(m_place[(size_t)i], f) > 0.03f) fire(CityVoiceKind::Dog, m_place[(size_t)i].variant, m_place[(size_t)i].a, Vec3());
    }
    if (f.ear.y > -1.5f && now(0.09f * day.traffic * day.traffic, dt)) {
        Vec3 at = f.ear + Vec3((unit() < 0.5f ? -1.0f : 1.0f) * lerpf(90.0f, 260.0f, unit()), 0, (unit() < 0.5f ? -1.0f : 1.0f) * lerpf(90.0f, 260.0f, unit()));
        if (m_houses) {                                                   // on an avenue: that is where they queue
            float best = 1.0e9f, x = at.x;
            for (float a : ny::kAvenueX) if (std::fabs(a - at.x) < best) { best = std::fabs(a - at.x); x = a; }
            at.x = x;
        }
        at.y = 1.0f;
        if (length(at - f.ear) > 85.0f) fire(CityVoiceKind::Horn, (int)(unit() * 3.99f), at, Vec3(), 0, 0.8f);
    }
}

// Sirens nobody in the game is driving. They keep to other avenues, behind houses, so
// there is never an empty road where one should be.
void CitySound::sirenPasses(const CityFeed& f, float dt) {
    constexpr float kOff = 700.0f, kClear = 150.0f;
    if (!m_pass.on) {
        m_sirenWait -= dt * (0.45f + 0.55f * cityDay(f.hour).traffic);
        if (m_sirenWait > 0.0f) return;
        float x = f.ear.x + (unit() < 0.5f ? -320.0f : 320.0f);
        if (m_houses) {
            float road[ny::kAvenues];
            int n = 0;
            for (float a : ny::kAvenueX) if (std::fabs(a - f.ear.x) > kClear) road[n++] = a;
            if (n) x = road[std::min((int)(unit() * (float)n), n - 1)];
        }
        const float way = unit() < 0.5f ? -1.0f : 1.0f;
        m_pass.on = true;
        m_pass.pos = Vec3(x, 1.5f, f.ear.z - way * kOff);
        m_pass.vel = Vec3(0, 0, way * lerpf(14.0f, 21.0f, unit()));
        m_pass.mode = unit() < 0.25f ? 2 : 0;
        m_pass.turn = 6.0f;
        ++m_pass.id;
        m_sirenWait = lerpf(70.0f, 260.0f, unit());
    }
    m_pass.pos += m_pass.vel * dt;
    if ((m_pass.turn -= dt) < 0.0f && m_pass.mode != 2) { m_pass.mode ^= 1; m_pass.turn = m_pass.mode ? lerpf(1.5f, 4.0f, unit()) : lerpf(6.0f, 14.0f, unit()); }
    if (std::fabs(m_pass.pos.z - f.ear.z) > kOff + 20.0f) { m_pass.on = false; return; }
    const float side = std::fabs(m_pass.pos.x - f.ear.x), gain = saturate((side - 70.0f) / 80.0f);
    if (Cand* c = add(keyOf(TagPass, 0, m_pass.id), CityVoiceKind::Siren, 0, m_pass.pos, m_pass.vel, gain, 1.0f)) c->drive.mode = m_pass.mode;
}

void CitySound::gather(const CityFeed& f, float dt) {
    m_cand.clear();
    for (Track& t : m_track) t.seen = false;
    gatherTrains(f, dt);
    gatherCars(f, dt);
    gatherBoats(f, dt);
    gatherPlaces(f);
    gatherPeople(f);
    for (int i = 0; i < f.sirenCount; ++i)
        if (Cand* c = add(keyOf(TagSiren, 0, (uint32_t)f.sirens[i].id), CityVoiceKind::Siren, 0, f.sirens[i].pos, f.sirens[i].vel, 1.0f, 1.0f)) c->drive.mode = f.sirens[i].mode;
    sirenPasses(f, dt);
    strikeHour(f);
    chance(f, dt);

    // The hum under it all, and the air of the room.
    const CityDay day = cityDay(f.hour);
    if (Cand* c = add(keyOf(TagBed, 0, 0), CityVoiceKind::TrafficWash, 0, f.ear, Vec3(), 0.30f + 0.70f * day.traffic, 1.0f)) {
        c->bed = true; c->drive.effort = day.traffic; c->drive.wet = f.wet;
    }
    if (m_earRoom >= 0) {
        const Vec3 d = m_room[(size_t)m_earRoom].hi - m_room[(size_t)m_earRoom].lo;
        const float wide = std::min(d.x, d.z), lengthy = std::max(d.x, d.z);
        const CityRoomAir sort = f.ear.y < -1.5f && lengthy > 3.0f * wide ? CityRoomAir::Tunnel : d.x * d.y * d.z > 1500.0f ? CityRoomAir::Hall : CityRoomAir::Shop;
        if (Cand* c = add(keyOf(TagBed, 1, (uint32_t)m_earRoom), CityVoiceKind::RoomTone, (int)sort, f.ear, Vec3(), 1.0f, 1.0f)) { c->bed = true; c->room = m_earRoom; }
    }

    // What has begun and is not over. It moves with whatever made it.
    for (size_t i = 0; i < m_event.size();) {
        Event& e = m_event[i];
        bool heard = false, gone = false;
        for (const Voice& v : m_voice) if (v.serial && v.c.key == e.key) { heard = true; gone = v.out > 0.0f; }
        // Too faint, or no place for it, when it began: it cannot begin in the middle.
        if (e.age >= e.life || gone || (!heard && e.age > 0.2f)) { m_event[i] = m_event.back(); m_event.pop_back(); continue; }
        if (e.on) for (const Track& t : m_track) if (t.key == e.on) { e.pos = t.pos; e.vel = t.vel; }
        if (Cand* c = add(e.key, e.kind, e.variant, e.pos, e.vel, e.gain, 1.0f)) {
            c->seed = e.seed;
            c->room = roomAt(e.pos);
        }
        e.age += dt;
        ++i;
    }
    m_track.erase(std::remove_if(m_track.begin(), m_track.end(), [](const Track& t) { return !t.seen; }), m_track.end());
}

// ---- who plays -----------------------------------------------------------------------
void CitySound::choose(float dt) {
    m_order.clear();
    for (size_t i = 0; i < m_cand.size(); ++i) {
        Cand& c = m_cand[i];
        if (c.score <= 0.0f) continue;
        // Whoever is playing keeps the place against anybody only a little louder.
        for (const Voice& v : m_voice) if (v.serial && v.out == 0.0f && v.c.key == c.key) c.score *= v.age < 1.5f ? 2.0f : 1.35f;
        m_order.push_back((int)i);
    }
    m_stats.wanted = (int)m_order.size();
    std::sort(m_order.begin(), m_order.end(), [&](int a, int b) {
        const Cand &p = m_cand[(size_t)a], &q = m_cand[(size_t)b];
        return p.score != q.score ? p.score > q.score : p.key < q.key;
    });
    int of[(int)CityGroup::Count] = {}, taken = 0;
    size_t kept = 0;
    for (int i : m_order) {
        const int g = (int)cityVoiceInfo(m_cand[(size_t)i].kind).group;
        if (taken >= kPlay || of[g] >= kMostOf[g]) continue;
        ++of[g]; ++taken;
        m_order[kept++] = i;
    }
    m_order.resize(kept);

    for (Voice& v : m_voice) {
        if (!v.serial) continue;
        bool chosen = false, exists = false;
        for (const Cand& c : m_cand) if (c.key == v.c.key) { exists = true; v.c = c; break; }
        for (int i : m_order) chosen = chosen || m_cand[(size_t)i].key == v.c.key;
        if (chosen) v.out = 0.0f;
        else if (v.out == 0.0f) { v.out = exists ? 0.28f : 0.5f; m_stats.stolen += exists; }
    }
    for (int i : m_order) {
        const Cand& c = m_cand[(size_t)i];
        Voice* seat = nullptr;
        bool sits = false;
        for (Voice& v : m_voice) {
            sits = sits || (v.serial && v.c.key == c.key);
            if (!v.serial && !seat) seat = &v;
        }
        if (sits || !seat) continue;                                     // no seat yet: next frame
        *seat = Voice();
        seat->c = c;
        if (++m_serial == 0) ++m_serial;
        seat->serial = m_serial;
        seat->open = c.open; seat->cut = c.cut;
        seat->fade = (c.key >> 48) == TagEvent ? 1.0f : 0.0f;
    }
    m_stats.playing = m_stats.leaving = 0;
    float most = 0.0f;
    for (Voice& v : m_voice) {
        if (!v.serial) continue;
        v.age += dt;
        // Round a corner, through a door: over a quarter of a second, not at a step.
        v.open = damp(v.open, v.c.open, 6.0f, dt);
        v.cut = damp(v.cut, v.c.cut, 6.0f, dt);
        if (v.out > 0.0f) {
            v.fade -= dt / v.out;
            if (v.fade <= 0.0f) { v = Voice(); continue; }
            ++m_stats.leaving;
        } else { v.fade = std::min(v.fade + dt / 0.6f, 1.0f); ++m_stats.playing; }
        const float loud = v.c.score * v.fade;
        if (loud > most) { most = loud; m_stats.loudest = v.c.kind; }
    }
}

void CitySound::write(const CityFeed& f) {
    CityOrders& o = m_last;
    const Vec3 right = normalizeSafe(cross(Vec3(0, 1, 0), f.fwd), Vec3(1, 0, 0));

    if (m_earRoom >= 0) {
        const CityRoom& r = m_room[(size_t)m_earRoom];
        const Vec3 d = r.hi - r.lo;
        const float wall = 2.0f * (d.x * d.y + d.y * d.z + d.z * d.x), size = 4.0f * d.x * d.y * d.z / std::max(wall, 1.0f);
        // Shelves and coats in a small room, bare stone in a large one. A long low room
        // under the ground hands a sound on from wall to wall.
        const bool tunnel = f.ear.y < -1.5f && std::max(d.x, d.z) > 3.0f * std::min(d.x, d.z);
        o.room.size = size;
        o.room.ring = clampf((tunnel ? 0.6f : 0.15f) + 0.17f * size, 0.25f, 3.8f);
        o.room.dull = tunnel ? 0.30f : lerpf(0.75f, 0.35f, saturate((size - 3.0f) / 6.0f));
        o.room.level = tunnel ? 0.9f : lerpf(0.45f, 0.85f, saturate((size - 2.5f) / 6.0f));
    } else {
        // A street between houses answers a little; the park and the river do not.
        float nearest = 1.0e9f;
        for (const House& h : m_house) {
            const float x = std::max(std::max(h.x0 - f.ear.x, f.ear.x - h.x1), 0.0f), z = std::max(std::max(h.z0 - f.ear.z, f.ear.z - h.z1), 0.0f);
            nearest = std::min(nearest, x * x + z * z);
        }
        o.room.size = 18.0f; o.room.ring = 1.0f; o.room.dull = 0.55f;
        o.room.level = 0.35f * saturate((40.0f - std::sqrt(nearest)) / 25.0f);
    }
    const float across = clampf(o.room.size, 4.0f, 40.0f);

    for (int i = 0; i < kCitySlots; ++i) {
        const Voice& v = m_voice[i];
        CityOrder& s = o.slot[i];
        s = CityOrder();
        if (!v.serial) continue;
        const CityVoiceInfo& info = cityVoiceInfo(v.c.kind);
        s.serial = v.serial;
        s.kind = v.c.kind; s.variant = v.c.variant; s.seed = v.c.seed;
        s.gain = info.level * v.c.gain * v.c.fall * v.open * v.fade;
        s.cut = v.cut;
        s.drive = v.c.drive;
        const Vec3 d = v.c.pos - f.ear;
        const float dist = std::max(length(d), 0.01f);
        if (!v.c.bed) {
            const Vec3 to = d * (1.0f / dist);
            s.pan = 0.9f * dot(to, right) * saturate(dist / 2.5f);
            s.drive.pitch = clampf(kAir / (kAir + dot(v.c.vel - f.vel, to)), 0.75f, 1.33f);
        }
        s.wide = v.c.bed ? 1.0f : v.c.kind == CityVoiceKind::TrafficWash || v.c.kind == CityVoiceKind::Lapping ? 0.6f
               : v.c.kind == CityVoiceKind::TrainViaduct || v.c.kind == CityVoiceKind::Murmur ? 0.4f : 0.0f;
        s.send = v.c.bed ? 0.0f : m_earRoom >= 0 ? (v.c.room == m_earRoom ? 0.25f + 0.55f * saturate(dist / across) : 0.12f)
                                                 : 0.15f + 0.65f * saturate(dist / 140.0f);
    }
    o.master = kLoud * saturate(volume);
    m_hand.write() = o;
    m_hand.publish();
}

void CitySound::update(const CityFeed& f, float dt) {
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 10.0f);
    m_clock += (double)dt;
    m_earRoom = roomAt(f.ear);
    m_stats.muffle = m_earRoom >= 0 ? m_room[(size_t)m_earRoom].muffle : 0.0f;
    gather(f, dt);
    for (Cand& c : m_cand) weigh(c, f);
    choose(dt);
    write(f);
}

void CitySound::mixInto(short* stereo, int frames) {
    const CityOrders& o = m_hand.read();
    float part[2 * kCityBlock];
    for (int at = 0; at < frames; at += kCityBlock) {
        const int n = std::min(kCityBlock, frames - at);
        std::memset(part, 0, sizeof(part));
        m_mixer.add(o, part, n);
        cityAddTo(stereo + 2 * at, part, 2 * n);
    }
}

} // namespace pm
