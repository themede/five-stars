// Drivers.cpp - the list of them, what a frame is, how they feel, and the page one can
// read about each. What they do about it is in the files beside this one. See Drivers.h.
#include "Drivers.h"
#include "DriversWords.h"
#include "../world/Roads.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace pm {
namespace {
float unit(uint32_t a, uint32_t b) {
    uint32_t h = a * 2654435761u ^ (b + 0x9E3779B9u) * 2246822519u;
    h ^= h >> 15; h *= 3266489917u; h ^= h >> 13;
    return (float)(h >> 8) / 16777216.0f;
}
constexpr float kThink = 0.16f;                              // seconds from one thought to the next, away from the player
constexpr float kClose = 45.0f;                              // this near to him they think every frame
}

Drivers::Drivers() = default;
Drivers::~Drivers() = default;

void Drivers::init(const RoadNet* net, uint32_t seed) {
    const bool talk = talkative; const float much = bustle; const int all = only;
    *this = Drivers();
    talkative = talk; bustle = much; only = all;
    m_net = net; m_seed = seed ? seed : 1u; m_rng = seed * 2654435761u | 1u;
}

// ==================================== who it is ====================================
Driver& Drivers::meet(const DriverCar& c) {
    Driver& d = m_all[c.id];
    d = Driver();
    d.id = c.id; d.car = c.sort;
    d.seed = (c.id * 2246822519u ^ m_seed * 3266489917u) | 1u;
    d.rng = d.seed;
    for (int i = 0; i < 4; ++i) d.roll();
    d.kind = only >= 0 ? (DriverKind)only : c.fast && c.sort == DriverCarSort::Plain && unit(d.seed, 7) < 0.5f ? DriverKind::Commuter : driverFor(c.sort, m_f.hour, m_f.rain, d.seed);
    recast(c.id, d.kind);
    d.pos = c.pos; d.fwd = c.fwd;
    d.linkWas = c.link; d.dirWas = c.dir; d.nodeWas = c.node;
    d.think = kThink * unit(d.seed, 9);
    // The mood they left home with: a wet evening is worse than a dry noon.
    d.heat = 0.25f * unit(d.seed, 10) * d.temper + 0.08f * m_f.rain;
    d.cheer = saturate(0.25f + 0.6f * unit(d.seed, 11) - 0.2f * m_f.rain);
    d.chance = 4.0f + 30.0f * unit(d.seed, 12);
    return d;
}

void Drivers::recast(uint32_t id, DriverKind k) {
    const auto i = m_all.find(id);
    if (i == m_all.end()) return;
    Driver& d = i->second;
    const DriverWays& w = driverWays(k);
    auto near_ = [&](float middle, float wide, uint32_t n) { return middle + wide * (unit(d.seed, n) + unit(d.seed, n + 40u) - 1.0f); };
    d.kind = k;
    d.rng = (d.seed ^ ((uint32_t)k + 1u) * 0x9E3779B9u) | 1u;
    for (int n = 0; n < 4; ++n) d.roll();
    d.pace = clampf(near_(w.pace, w.spread, 1), 0.55f, 1.32f);
    d.patience = std::max(near_(w.patience, 0.4f * w.patience, 2), 0.6f);
    d.courtesy = saturate(near_(w.courtesy, 0.25f, 3) * (w.courtesy > 0.0f ? 1.0f : 0.0f));
    d.nerve = saturate(near_(w.nerve, 0.2f, 4));
    d.temper = saturate(near_(w.temper, 0.2f * std::min(1.0f, 3.0f * w.temper), 5));
    d.reaction = clampf(near_(0.75f - 0.35f * w.pushy, 0.15f, 6), 0.25f, 1.3f);
    d.pushy = saturate(near_(w.pushy, 0.12f, 8));
    d.reckless = unit(d.seed, 14) < w.reckless;
}

// ==================================== the frame ====================================
void Drivers::sortLanes() {
    for (uint32_t k : m_used) m_lanes[k].cars.clear();
    m_used.clear();
    auto put = [&](int link, int dir, int lane, int n) {
        const uint32_t k = laneKey(link, dir, lane);
        std::vector<int>& l = m_lanes[k].cars;
        if (l.empty()) m_used.push_back(k);
        l.push_back(n);
    };
    for (int i = 0; i < (int)m_f.cars.size(); ++i) { const DriverCar& c = m_f.cars[(size_t)i]; if (c.link >= 0) put(c.link, c.dir, c.lane, i); }
    for (uint32_t k : m_used) {
        std::vector<int>& l = m_lanes[k].cars;
        std::sort(l.begin(), l.end(), [&](int a, int b) { const float x = m_f.cars[(size_t)a].s, y = m_f.cars[(size_t)b].s; return x != y ? x > y : a < b; });
    }
}

int Drivers::standing(DriverAct a) const { return m_acts[(int)a]; }

void Drivers::update(const DriverFeed& given, float dt) {
    dt = std::isfinite(dt) ? clampf(dt, 0.0f, 0.1f) : 0.0f;
    const double was = m_f.seconds;
    m_f = given;
    if (!std::isfinite(m_f.seconds) || m_f.seconds < was) m_f.seconds = was + dt;
    ++m_frame;

    m_at.clear();
    for (int i = 0; i < (int)m_f.cars.size(); ++i) m_at[m_f.cars[(size_t)i].id] = i;
    for (auto i = m_all.begin(); i != m_all.end();) if (!m_at.count(i->first)) i = m_all.erase(i); else ++i;
    sortLanes();
    std::fill(std::begin(m_acts), std::end(m_acts), 0);
    m_parkedOn.clear();
    m_trouble.clear();
    for (const auto& i : m_all) {
        ++m_acts[(int)i.second.act];
        const DriverCar* c = carOf(i.first);
        if (i.second.act == DriverAct::Park || i.second.act == DriverAct::Out || i.second.act == DriverAct::Stall) ++m_parkedOn[(uint32_t)c->link];
        if (c->wrecked || i.second.act == DriverAct::Out) m_trouble.push_back(c->pos);
    }
    m_bangs.erase(std::remove_if(m_bangs.begin(), m_bangs.end(), [&](const DriverBang& b) { return m_f.seconds - b.at > 1.2; }), m_bangs.end());

    outings(dt);

    for (const DriverCar& c : m_f.cars) {
        const auto had = m_all.find(c.id);
        Driver& d = had != m_all.end() ? had->second : meet(c);
        d.pos = c.pos; d.fwd = c.fwd; d.wrecked = c.wrecked;
        d.honk = std::max(d.honk - dt, 0.0f); d.flash = std::max(d.flash - dt, 0.0f); d.hazard = std::max(d.hazard - dt, 0.0f); d.honkRest = std::max(d.honkRest - dt, 0.0f);
        d.left = std::max(d.left - dt, 0.0f); d.since += dt;
        d.stood = c.speed < 0.25f ? d.stood + dt : 0.0f;
        d.chance -= dt * bustle;
        d.greenFor = c.sees.green && !c.inJunction ? d.greenFor + dt : 0.0f;
        d.think += dt;
        d.close = lengthXZ(c.pos - m_f.player) < kClose;
        if (d.think < kThink && !d.close) continue;
        const float lived = std::min(d.think, 0.5f);
        d.think = 0.0f;
        mood(d, c, lived);
        think(d, c, lived);
        d.wasGreen = c.sees.green;
    }

    // ---- what is said fades, and goes where the speaker goes ----
    for (DriverSpeech& s : m_speech) {
        s.age += dt;
        if (const DriverCar* c = carOf(s.id)) {
            Vec3 at = c->pos + Vec3(0, 1.05f, 0);
            for (const Outing& o : m_out) if (o.car == s.id) at = o.pos + Vec3(0, 1.95f, 0);
            s.head = at; s.away = lengthXZ(at - m_f.player);
        } else s.age = s.lasts;
    }
    m_speech.erase(std::remove_if(m_speech.begin(), m_speech.end(), [](const DriverSpeech& s) { return s.age >= s.lasts || s.away > s.carry + 8.0f; }), m_speech.end());
    m_choice = -1;
}

// ==================================== how they feel ====================================
void Drivers::mood(Driver& d, const DriverCar& c, float dt) {
    const float could = std::max(c.limit * d.pace, 3.0f), now = c.speed / could;
    d.flow += (saturate(now) - d.flow) * (1.0f - std::exp(-dt / 14.0f));
    // At a red one waits; behind somebody who does nothing at a green one is held up.
    const bool lawful = (c.sees.halt & (HaltLight | HaltCrossing | HaltTurn)) != 0 || c.wrecked || d.act == DriverAct::Park || d.act == DriverAct::Search || d.act == DriverAct::Out;
    d.held = c.speed < 0.35f * could && !lawful && (c.sees.gap < 12.0f || c.sees.wall < 12.0f || (c.sees.halt & HaltExit)) ? d.held + dt : std::max(d.held - 3.0f * dt, 0.0f);
    const float jam = saturate(1.0f - 1.6f * d.flow);
    const float wants = d.temper * (0.75f * jam + 0.5f * saturate((d.held - d.patience) / 14.0f)) + 0.25f * d.grudge;
    d.heat += (saturate(wants) - d.heat) * (1.0f - std::exp(-dt / (wants > d.heat ? 9.0f : 26.0f)));
    d.fright = std::max(d.fright - dt * (0.05f + 0.10f * d.nerve), 0.0f);
    d.bored = saturate(d.bored + dt * (jam * 0.02f - 0.015f * d.flow));
    d.cheer += (saturate(0.75f * d.flow - 0.6f * d.heat - 0.15f * m_f.rain + 0.25f * unit(d.seed, 11)) - d.cheer) * (1.0f - std::exp(-dt / 30.0f));
    d.grudge = std::max(d.grudge - dt * (0.012f + 0.03f * (1.0f - d.temper)), 0.0f);
}

void Drivers::begin(Driver& d, DriverAct a, float seconds, const char* why, uint32_t other) {
    d.act = a; d.left = seconds; d.since = 0.0f; d.other = other; d.why = why;
    ++m_acts[(int)a];
}
void Drivers::end(Driver& d) {
    m_acts[(int)d.act] = std::max(m_acts[(int)d.act] - 1, 0);
    d.act = DriverAct::None; d.left = 0.0f; d.since = 0.0f; d.other = 0;
}

void Drivers::horn(Driver& d, float seconds, float rest) {
    if (d.honkRest > 0.0f || m_f.seconds - m_honked < 0.30) return;       // a chorus has its beats
    d.honk = seconds; d.honkRest = rest;
    if (d.close) m_honked = m_f.seconds;
    ++d.honks; ++counts.honks;
    // Whoever is asleep in front hears it.
    const DriverCar* c = carOf(d.id);
    if (!c || c->sees.ahead < 0 || c->sees.ahead >= (int)m_f.cars.size()) return;
    const auto i = m_all.find(m_f.cars[(size_t)c->sees.ahead].id);
    if (i == m_all.end()) return;
    Driver& o = i->second;
    if (o.act == DriverAct::WakeUp || o.act == DriverAct::Search) { o.left = std::min(o.left, 0.3f + o.reaction); o.why = "somebody behind has honked"; }
    o.heat = std::min(o.heat + 0.10f * o.temper, 1.0f);
    if (o.nerve < 0.25f) o.fright = std::min(o.fright + 0.15f, 1.0f);
}

// ==================================== a thought ====================================
void Drivers::think(Driver& d, const DriverCar& c, float dt) {
    const DriverWays& w = driverWays(d.kind);
    DriverWill v;
    // What they are by nature, and what the mood makes of it: hot ones come closer, frightened ones stay off.
    v.pace = 1.0f + 0.07f * d.heat * d.temper - 0.16f * d.fright - 0.05f * d.bored;
    v.gap = std::max(w.gap * (1.0f - 0.18f * d.heat * d.temper + 0.5f * d.fright), 0.75f);
    v.room = w.room; v.foot = std::max(w.foot * (1.0f + 0.15f * d.heat - 0.2f * d.fright), 0.35f);
    v.late = w.late * (0.5f + 0.5f * unit(d.seed, 60u + (uint32_t)(c.node & 63)));
    v.shy = w.shy;
    v.stay = w.lanes < 0.12f || unit(d.seed, 70u + (uint32_t)(c.link & 255)) > 0.35f + 1.3f * w.lanes * (0.6f + 0.6f * d.heat);
    v.gives = w.gives > 0.55f; v.takes = !v.gives && unit(d.seed, 61) > w.gives + 0.35f && d.heat > 0.3f;
    // A side street between parked cars has two metres a side. Whoever turns into it swings his nose through
    // the first metres of the other half, so one waits a car's bonnet further back than the line.
    if (c.narrow) v.shy = std::max(v.shy, 3.8f); else if (!c.fast && c.lanes == 1) v.shy = std::max(v.shy, 1.3f);
    d.will = v;

    if (c.wrecked) {
        if (d.act != DriverAct::Out && d.act != DriverAct::Shaken && d.act != DriverAct::Hide) d.act = DriverAct::None;
        d.will.shut = false; d.hazard = 0.3f;
        d.will.mends = d.act == DriverAct::None && m_f.seconds - d.bumpAt > 2.5 && d.papersDone;
        d.nodeWas = c.node;
        return;
    }
    if (c.link != d.linkWas || c.dir != d.dirWas) {          // round a corner, or straight on into the next block
        d.linkWas = c.link; d.dirWas = c.dir;
        d.honks = 0;
        // The lamp should go off by itself after a turn. In an old car, or under a coat sleeve, it does not.
        if (d.leftOn && --d.leftFor <= 0) d.leftOn = false;
        if ((d.turnWas == -1 || d.turnWas == 1) && d.roll() < w.forgets) { d.leftOn = true; d.leftSide = d.turnWas; d.leftFor = 2 + (int)(4.0f * d.roll()); ++counts.forgot; }
        d.turnWas = -2;
    }

    shots(d, c);
    player(d, c, dt);
    among(d, c, dt);
    slips(d, c, dt);
    goOn(d, c, dt);
    // Going on the yellow one goes: nobody dawdles over the line and is still there at the red.
    if (!c.sees.green && !c.inJunction && !(c.sees.halt & HaltLight) && c.speed > 1.5f && c.sees.toLine < 0.8f * c.speed + 1.0f) { d.will.cap = 99.0f; d.will.pace = std::max(d.will.pace, 1.1f); d.will.foot = 1.3f; d.will.ghost = 1e9f; d.will.shut = d.act == DriverAct::Out; }
    if (d.act != DriverAct::None && d.left <= 0.0f && d.act != DriverAct::Out) end(d);
    d.nodeWas = c.node;
    if (!c.inJunction) d.turnWas = c.turn;
}

// ==================================== told by others ====================================
void Drivers::bang(const Vec3& pos, float size, bool player_) {
    if (!std::isfinite(pos.x + pos.y + pos.z)) return;
    for (DriverBang& b : m_bangs) if (lengthXZ(b.pos - pos) < 12.0f) { b.at = m_f.seconds; b.size = std::max(b.size, size); return; }
    if (m_bangs.size() < 12) m_bangs.push_back({ pos, size, player_, m_f.seconds });
}

void Drivers::crash(uint32_t a, uint32_t b, const Vec3& at, float speed) {
    const auto i = m_all.find(a), k = m_all.find(b);
    for (const auto& x : { i, k }) if (x != m_all.end()) {
        Driver& d = x->second;
        d.fright = std::min(d.fright + 0.1f * speed * (1.2f - d.nerve), 1.0f);
        d.heat = std::min(d.heat + 0.5f * d.temper, 1.0f);
        d.bumpAt = m_f.seconds;
    }
    // Two get out to it when there is somebody to see it; the one who shouts first is in the right.
    if (i != m_all.end() && k != m_all.end() && lengthXZ(at - m_f.player) < 110.0f && m_out.size() < 6 && i->second.act != DriverAct::Out && k->second.act != DriverAct::Out) {
        const DriverCar* ca = carOf(a); const DriverCar* cb = carOf(b);
        if (ca && cb && speed < 9.0f) { getOut(i->second, *ca, false, true, b); getOut(k->second, *cb, false, true, a); }
    }
}

bool Drivers::take(DriverEnding& e) {
    if (m_endings.empty()) return false;
    e = m_endings.front();
    m_endings.erase(m_endings.begin());
    return true;
}

bool Drivers::make(uint32_t id, DriverAct a, float seconds) {
    const auto i = m_all.find(id);
    if (i == m_all.end()) return false;
    if (i->second.act != DriverAct::None) end(i->second);
    begin(i->second, a, seconds, "somebody has told them to");
    return true;
}

uint32_t Drivers::nearest(const Vec3& p, float within) const {
    uint32_t id = 0;
    for (const DriverCar& c : m_f.cars) { const float d = lengthXZ(c.pos - p); if (d < within) { within = d; id = c.id; } }
    return id;
}

std::string Drivers::about(uint32_t id) const {
    const Driver* d = driver(id);
    const DriverCar* c = carOf(id);
    if (!d || !c) return "nobody";
    const DriverWays& w = driverWays(d->kind);
    char t[900];
    std::string halt;
    if (c->sees.halt & HaltLight) halt += " the light"; if (c->sees.halt & HaltCrossing) halt += " somebody crossing"; if (c->sees.halt & HaltJunction) halt += " the junction";
    if (c->sees.halt & HaltExit) halt += " no room beyond"; if (c->sees.halt & HaltTurn) halt += " people where it turns";
    std::snprintf(t, sizeof(t), "%s (car %u): %s\nnow: %s%s%s\nmood: heat %.2f  fright %.2f  bored %.2f  cheer %.2f  grudge %.2f\ngoes %.0f of %.0f km/h, would like %.0f%%, keeps %.2f of the usual gap\nstood %.0f s, held up %.0f s of a patience of %.0f\nahead: %s%s",
        w.name, id, w.habit, driverActName(d->act), d->why.empty() ? "" : ", because ", d->why.c_str(), d->heat, d->fright, d->bored, d->cheer, d->grudge, c->speed * 3.6f, c->limit * 3.6f, 100.0f * d->pace * d->will.pace,
        d->will.gap, d->stood, d->held, d->patience, c->sees.gap < 60.0f ? "a car" : c->sees.wall < 60.0f ? "something in the road" : "a free road", halt.empty() ? "" : (", stops for" + halt).c_str());
    return t;
}

// ==================================== kept ====================================
std::string Drivers::save() const {
    char t[96];
    std::snprintf(t, sizeof(t), "drivers 1 %d %d %d", m_name[0], m_name[1], m_name[2]);
    return t;
}
bool Drivers::load(const std::string& text) {
    if (text.compare(0, 10, "drivers 1 ") != 0) return false;
    char* p = nullptr;
    const long a = std::strtol(text.c_str() + 10, &p, 10), b = std::strtol(p, &p, 10), c = std::strtol(p, &p, 10);
    if (a < 0 || b < 0 || c < 0) return false;
    m_name[0] = (int)std::min(a, 9999L); m_name[1] = (int)std::min(b, 9999L); m_name[2] = (int)std::min(c, 9999L);
    return true;
}

} // namespace pm
