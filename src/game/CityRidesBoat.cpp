// CityRidesBoat.cpp - hulls, water and quays. See CityRidesBoat.h.
#include "CityRidesBoat.h"
#include "../world/NyHarbourKit.h"
#include "../world/NyHarbourMove.h"
#include "../world/NyPark.h"
#include "../world/NyPlayWays.h"
#include "../world/StandTops.h"
#include <algorithm>
#include <cmath>

namespace pm {
using nykit::heading;
using nykit::kUp;
namespace {
constexpr float kStep = 1.0f / 240.0f;
struct Build {
    float mass, inertia, sideMass;               // kg, kg m2 with the water it takes round, and the sideways share of that
    float draft, sole;                           // under the water; the height one stands or sits at
};
const Build kBuild[2] = { { 960, 5200, 1.6f, .42f, .42f }, { 185, 330, 1.7f, .14f, .30f } };
Vec3 rightOf(const Vec3& f) { return cross(kUp, f); }
Vec3 boxAway(const Vec3& p, float hx, float hz, float& deep) {
    // The way out of a box about the origin for the point p, and how far in it is (negative: outside).
    const float dx = std::fabs(p.x) - hx, dz = std::fabs(p.z) - hz;
    if (dx <= 0 && dz <= 0) {
        deep = -std::max(dx, dz);
        return dx > dz ? Vec3(signf(p.x), 0, 0) : Vec3(0, 0, signf(p.z));
    }
    const Vec3 out(dx > 0 ? signf(p.x) * dx : 0, 0, dz > 0 ? signf(p.z) * dz : 0);
    const float l = lengthXZ(out);
    deep = -l;
    return out * (1 / std::max(l, 1e-6f));
}
}

// =============================== what it floats among ============================
void BoatSea::init(const NewYork& city, const StandTops& tops, const Water& water) {
    m_city = &city; m_tops = &tops; m_water = &water;
    m_pond = nyplay::pondShore(city);
    m_ships.clear(); m_rowers.clear(); m_walls.clear();
    m_wallsAt = Vec3(1e9f, 0, 1e9f);
}
const std::vector<NewYork::Solid>& BoatSea::walls(const Vec3& p) const {
    if (m_city && lengthXZ(p - m_wallsAt) > 9.0f) {
        m_wallsAt = p;
        std::vector<NewYork::Solid> all;
        m_city->solidsNear(Vec3(p.x, 0, p.z), 16.0f, all);
        m_walls.clear();
        // From under her keel to over the steersman's head.
        for (const NewYork::Solid& s : all) if (s.center.y + s.half.y > nyharbour::kWater - .35f && s.center.y - s.half.y < nyharbour::kWater + 2.4f) m_walls.push_back(s);
    }
    return m_walls;
}
void BoatSea::measure(const nyharbour::HarbourMover& harbour) {
    m_was.clear();
    for (size_t i = 0; i < harbour.models.size() && i < harbour.kind.size(); ++i) {
        if (harbour.kind[i] != nyharbour::Craft::Boat && harbour.kind[i] != nyharbour::Craft::Buoy) continue;
        Was w;
        w.model = i;
        w.lo = Vec3(1e9f, 1e9f, 1e9f); w.hi = Vec3(-1e9f, -1e9f, -1e9f);
        harbour.models[i].part.bounds(w.lo, w.hi);
        if (w.hi.x > w.lo.x && w.hi.z > w.lo.z) m_was.push_back(w);
    }
}
void BoatSea::sail(const nyharbour::HarbourMover* harbour, double t, float dt) {
    m_ships.clear();
    m_rowers.clear();
    if (harbour) {
        if (m_was.empty()) measure(*harbour);
        for (Was& w : m_was) {
            if (w.model >= harbour->models.size()) continue;
            const std::vector<Mat4>& at = harbour->models[w.model].at;
            const bool known = w.at.size() == at.size();
            w.at.resize(at.size());
            for (size_t k = 0; k < at.size(); ++k) {
                BoatShip s;
                s.pos = transformPoint(at[k], Vec3());
                s.ahead = transformPoint(at[k], Vec3(0, 0, 1)) - s.pos;
                s.ahead.y = 0;
                s.ahead = normalizeSafe(s.ahead, Vec3(0, 0, 1));
                s.halfWide = .5f * (w.hi.x - w.lo.x);
                s.halfLong = .5f * (w.hi.z - w.lo.z);
                s.middle = .5f * (w.hi.z + w.lo.z);
                if (known && dt > 1e-4f) s.vel = clampLength((s.pos - w.at[k]) * (1 / dt), 12.0f);
                s.vel.y = 0;
                w.at[k] = s.pos;
                m_ships.push_back(s);
            }
        }
    }
    const nyplay::Craft b = nyplay::tour(t);
    m_ships.push_back({ b.pos, heading(b.yaw), heading(b.yaw) * b.speed, 4.2f, 17.5f, .5f });
    for (int i = 0; i < 2; ++i) { const nyplay::Craft r = nyplay::rower(t, i); m_rowers.push_back({ r.pos, heading(r.yaw), heading(r.yaw) * r.speed, .66f, 1.8f, 0 }); }
}

// ==================================== the hull ===================================
const PlayerBoat::Shape& PlayerBoat::shape(Kind k) {
    // Circles along the keel that cover the outline: full aft, finer at the stem.
    static const Shape motor{ 5, 1.16f, { -2.15f, -1.05f, .05f, 1.15f, 2.25f } }, rowing{ 4, .70f, { -1.12f, -.40f, .35f, 1.12f } };
    return k == Kind::Motor ? motor : rowing;
}
PlayerBoat::PlayerBoat(Kind k) : m_kind(k) {
    m_home = k == Kind::Motor ? nyplay::kMooring : nyplay::kRowPlace;
    m_homeYaw = k == Kind::Motor ? HALF_PI : 0.0f;
    moor();
}
void PlayerBoat::place(const Vec3& p, float yaw) {
    m_pos = m_goodPos = p;
    m_yaw = m_goodYaw = yaw;
    m_ahead = m_side = m_turn = m_power = m_rudder = m_bump = m_left = 0;
    m_oar[0] = m_oar[1] = 0;
    m_pulling = false;
    m_heave.value = p.y; m_heave.vel = 0;
    m_nose.value = m_nose.vel = m_lean.value = m_lean.vel = 0;
}
Vec3 PlayerBoat::velocity() const { const Vec3 f = heading(m_yaw); return f * m_ahead + rightOf(f) * m_side; }
Mat4 PlayerBoat::transform() const { return nykit::pose(Vec3(m_pos.x, m_heave.value, m_pos.z), m_yaw, m_nose.value, m_lean.value); }
Vec3 PlayerBoat::feet() const { return transformPoint(transform(), pond() ? Vec3(0, kBuild[1].sole, -.05f) : Vec3(0, kBuild[0].sole, -.78f)); }

void PlayerBoat::touching(const BoatSea& sea, bool moving, std::vector<Touch>& out) const {
    const Shape& s = shape(m_kind);
    const Vec3 f = heading(m_yaw);
    out.clear();
    for (int i = 0; i < s.circles; ++i) {
        const Vec3 c(m_pos.x + f.x * s.z[i], 0, m_pos.z + f.z * s.z[i]);
        auto add = [&](const Vec3& n, float deep, const Vec3& vel = Vec3()) { if (deep > 0) out.push_back({ n, c - n * s.r, vel, deep }); };
        float deep;
        if (moving) {
            for (const BoatShip& o : sea.ships(pond())) {
                const Vec3 d = c - Vec3(o.pos.x, 0, o.pos.z) - o.ahead * o.middle, r = rightOf(o.ahead);
                if (lengthXZ(d) > o.halfLong + o.halfWide + s.r) continue;
                const Vec3 n = boxAway(Vec3(dot(d, r), 0, dot(d, o.ahead)), o.halfWide, o.halfLong, deep);
                add(r * n.x + o.ahead * n.z, deep + s.r, o.vel);
            }
            continue;
        }
        if (pond()) {
            const std::vector<Vec3>& p = sea.pond();
            if (p.size() < 3) continue;
            bool inside = false;
            float best = 1e9f;
            Vec3 to;
            for (size_t a = 0, b = p.size() - 1; a < p.size(); b = a++) {
                if ((p[a].z > c.z) != (p[b].z > c.z) && c.x < (p[b].x - p[a].x) * (c.z - p[a].z) / (p[b].z - p[a].z) + p[a].x) inside = !inside;
                Vec3 e = p[a] - p[b];
                e.y = 0;
                const Vec3 q = Vec3(p[b].x, 0, p[b].z) + e * clampf(dot(c - Vec3(p[b].x, 0, p[b].z), e) / std::max(dot(e, e), 1e-6f), 0.0f, 1.0f);
                const float l = lengthXZ(c - q);
                if (l < best) { best = l; to = q; }
            }
            const Vec3 n = normalizeSafe(c - to, normalizeSafe(nypark::kPond - to, Vec3(1, 0, 0))) * (inside ? 1.0f : -1.0f);
            add(n, inside ? s.r - best : s.r + best);
        } else if (const Water* w = sea.water()) {
            // The banks and the beach: as much water as she draws, a hull's breadth off a quay.
            const float d = w->shoreDistance(c.x, c.z), least = kBuild[0].draft + .25f, e = .5f;
            const Vec3 up(w->shoreDistance(c.x + e, c.z) - w->shoreDistance(c.x - e, c.z), 0, w->shoreDistance(c.x, c.z + e) - w->shoreDistance(c.x, c.z - e));
            const Vec3 n = normalizeSafe(up, Vec3(1, 0, 0));
            add(n, s.r - d);
            const float depth = w->stillDepth(c.x, c.z);
            if (d > 0 && depth < least) add(n, std::min((least - depth) * 4.0f, 1.0f));
        }
        for (const NewYork::Solid& b : sea.walls(m_pos)) {
            if (std::fabs(c.x - b.center.x) > b.half.x + s.r || std::fabs(c.z - b.center.z) > b.half.z + s.r) continue;
            const Vec3 n = boxAway(Vec3(c.x - b.center.x, 0, c.z - b.center.z), b.half.x, b.half.z, deep);
            // On the pond the boxes that count are the stage and the bridge's feet, not the lawn's things.
            if (pond() && b.center.y + b.half.y < nypark::kPondY - .3f) continue;
            if (pond() && b.center.y - b.half.y > nypark::kPondY + 1.6f) continue;
            add(n, deep + s.r);
        }
    }
}
float PlayerBoat::aground(const BoatSea& sea) const {
    touching(sea, false, m_touch);
    float d = 0;
    for (const Touch& t : m_touch) d = std::max(d, t.deep);
    return d;
}

void PlayerBoat::meet(const Touch& t) {
    const Build& b = kBuild[(int)m_kind];
    const Vec3 f = heading(m_yaw), r = rightOf(f), arm = t.at - Vec3(m_pos.x, 0, m_pos.z);
    // To the right is clockwise from above: a point ahead of the middle swings to the right.
    auto swing = [&](const Vec3& q) { return rightOf(q) * m_turn; };
    const Vec3 v = f * m_ahead + r * m_side + swing(arm) - t.vel;
    const float in = dot(v, t.n);
    if (in >= 0) return;
    m_bump = std::max(m_bump, -in);
    const float lever = dot(rightOf(arm), t.n);
    const float j = -(1 + (in < -.6f ? .22f : 0.0f)) * in / (1 / b.mass + lever * lever / b.inertia);
    auto kick = [&](const Vec3& p) {
        const Vec3 dv = p * (1 / b.mass);
        m_ahead += dot(dv, f); m_side += dot(dv, r);
        m_turn += dot(rightOf(arm), p) / b.inertia;
    };
    kick(t.n * j);
    // Wood on wood: some of the way along it is lost too.
    const Vec3 along = rightOf(t.n);
    const float slide = dot(f * m_ahead + r * m_side + swing(arm) - t.vel, along), grip = dot(rightOf(arm), along);
    kick(along * clampf(-slide / (1 / b.mass + grip * grip / b.inertia), -.18f * j, .18f * j));
}
void PlayerBoat::collide(const BoatSea& sea) {
    // Ships first, fixed things last: a boat caught between the two gives way to neither quay nor pier.
    for (int pass = 0; pass < 10; ++pass) {
        const bool moving = pass < 2;
        touching(sea, moving, m_touch);
        if (m_touch.empty()) { if (moving) continue; break; }
        const Touch* worst = &m_touch[0];
        for (const Touch& t : m_touch) if (t.deep > worst->deep) worst = &t;
        meet(*worst);
        const Vec3 arm = worst->at - Vec3(m_pos.x, 0, m_pos.z);
        const float lever = dot(rightOf(arm), worst->n), reach_ = kBuild[(int)m_kind].inertia / kBuild[(int)m_kind].mass;
        // Partly aside, partly round: by which costs less.
        const float share = 1 / (1 + lever * lever / reach_);
        m_pos += worst->n * (worst->deep * share * 1.01f);
        m_yaw = wrapPi(m_yaw + clampf(worst->deep * (1 - share) / (std::fabs(lever) > .05f ? lever : 1e9f), -.06f, .06f));
    }
    const float deep = aground(sea);
    if (deep <= .01f && std::isfinite(m_pos.x + m_pos.z + m_yaw)) { m_goodPos = m_pos; m_goodYaw = m_yaw; return; }
    m_pos = m_goodPos;
    m_yaw = m_goodYaw;
    m_ahead = m_side = m_turn = 0;
}

void PlayerBoat::push(float dt, const BoatHelm& h, const BoatSea& sea, const Vec3& wind) {
    const Build& b = kBuild[(int)m_kind];
    const Vec3 f = heading(m_yaw), r = rightOf(f);
    const float ahead = clampf(std::isfinite(h.ahead) ? h.ahead : 0.0f, -1.0f, 1.0f), turn = clampf(std::isfinite(h.turn) ? h.turn : 0.0f, -1.0f, 1.0f);
    // Against the water, which may be going somewhere itself.
    Vec3 stream, lift;
    if (!pond() && sea.water()) {
        stream = sea.water()->transport(m_pos.x, m_pos.z);
        stream.y = 0;
        stream = clampLength(stream, 1.5f);
    }
    const float u = m_ahead - dot(stream, f), v = m_side - dot(stream, r), au = std::fabs(u);
    float X = 0, Y = 0, N = 0;                               // N, ahead, to the right, turning right
    if (m_kind == Kind::Motor) {
        // The lever moves at once, the engine follows; astern it gives a third.
        const float want = ahead >= 0 ? ahead : .34f * ahead;
        m_power += (want - m_power) * std::min(1.0f, dt * 2.4f);
        m_rudder = moveTowards(m_rudder, .56f * turn, 1.9f * dt);
        const float thrust = 5000.0f * m_power * (1 - .32f * saturate(u / 15.0f));
        const float cs = std::cos(m_rudder), sn = std::sin(m_rudder);
        // Up to about five metres a second she pushes a hill of water before her, then climbs on top of it.
        const float hump = 1250.0f * std::exp(-sq((au - 4.6f) / 2.0f)), drag = 13.5f * u * au + 55.0f * u + signf(u) * hump * saturate(au);
        const float fin = 26.0f * u * au * sn;               // the leg and its skeg, as a rudder
        X = thrust * cs - drag - .3f * std::fabs(fin);
        Y = -thrust * sn - fin - 420.0f * v * std::fabs(v) - 780.0f * v * (au + .6f);
        N = 2.95f * (thrust * sn + fin) - 2600.0f * m_turn * (1 + .62f * au) - 900.0f * m_turn * std::fabs(m_turn) + 120.0f * v * au;
    } else {
        // Two oars, one stroke. Turning, the inner one rests, then backs.
        const float way[2] = { clampf(ahead + turn, -1.0f, 1.0f), clampf(ahead - turn, -1.0f, 1.0f) };
        const bool work = std::max(std::fabs(way[0]), std::fabs(way[1])) > .1f;
        if (work || (m_stroke > .001f && m_stroke < .999f)) {
            m_stroke += dt * (work ? .52f : .8f);
            if (m_stroke >= 1) m_stroke = work ? m_stroke - 1 : 0.0f;
        }
        m_pulling = work && m_stroke < .46f;
        const float pull = m_pulling ? 175.0f * std::sin(PI * m_stroke / .46f) : 0.0f;
        for (int i = 0; i < 2; ++i) {
            m_oar[i] += (way[i] - m_oar[i]) * std::min(1.0f, dt * 6.0f);
            const float F = pull * way[i] * (1 - .30f * saturate(way[i] * u / 3.0f));
            X += F;
            N += (i ? -1.0f : 1.0f) * F * 1.05f;             // the left oar turns her to the right
        }
        X -= 21.0f * u * au + 15.0f * u;
        Y -= 210.0f * v * std::fabs(v) + 95.0f * v * (au + .5f);
        N -= 95.0f * m_turn * (1 + .8f * au) + 160.0f * m_turn * std::fabs(m_turn);
    }
    // The wind on what stands out of the water, and the slope of the sea under her.
    if (lengthSq(wind) < 3600.0f) {
        const Vec3 air = wind - velocity();
        const float l = lengthXZ(air), area = pond() ? .5f : 2.6f;
        X += .6f * area * .7f * l * dot(air, f);
        Y += .6f * area * 1.6f * l * dot(air, r);
        N += .6f * area * .15f * l * dot(air, r);
    }
    // Turning, ahead becomes sideways: the body's axes go round with it.
    const float side = m_side, turned = m_turn;
    m_ahead += dt * (X / b.mass + turned * side);
    m_side += dt * (Y / (b.mass * b.sideMass) - turned * m_ahead / b.sideMass);
    m_turn += dt * N / b.inertia;
    m_ahead = clampf(m_ahead, -8.0f, 20.0f);
    m_side = clampf(m_side, -8.0f, 8.0f);
    m_turn = clampf(m_turn, -2.5f, 2.5f);
    const Vec3 go = f * m_ahead + r * m_side;
    m_pos += go * dt;
    m_yaw = wrapPi(m_yaw + m_turn * dt);
}

void PlayerBoat::ride(float dt, const BoatSea& sea) {
    const Vec3 f = heading(m_yaw), r = rightOf(f);
    const float reach_ = pond() ? 1.2f : 2.2f, wide = pond() ? .5f : .9f;
    float y = pond() ? nypark::kPondY : nyharbour::kWater, nose = 0, lean = 0;
    if (!pond() && sea.water()) {
        auto at = [&](const Vec3& o) { return sea.water()->heightAt(m_pos.x + o.x, m_pos.z + o.z); };
        const float a = at(f * reach_), b = at(f * -reach_), c = at(r * wide), d = at(r * -wide);
        y = .25f * (a + b + c + d);
        nose = std::atan2(a - b, 2 * reach_);
        lean = std::atan2(d - c, 2 * wide) * .8f;
        // Trim: she sits back climbing over the hump and levels off on top, and leans into a turn.
        const float u = std::fabs(m_ahead);
        nose += .085f * std::exp(-sq((u - 5.2f) / 2.4f)) + .03f * saturate(u / 9.0f);
        lean += clampf(.055f * m_ahead * m_turn, -.42f, .42f);
        y += .12f * saturate((u - 5.0f) / 6.0f);
    } else if (pond()) {
        const float w = TWO_PI * m_stroke;
        y += m_pulling ? .010f * std::sin(w) : 0.0f;
        nose = m_pulling ? .014f * std::sin(w) : 0.0f;
        lean = clampf(-.05f * m_turn, -.05f, .05f);
    }
    if (std::fabs(y - m_heave.value) > 4.0f) { m_heave.value = y; m_heave.vel = 0; }
    m_heave.updateCritical(y, pond() ? 1.2f : 1.0f, dt);
    m_nose.updateCritical(clampf(nose, -.5f, .5f), pond() ? 1.4f : .9f, dt);
    m_lean.updateCritical(clampf(lean, -.6f, .6f), pond() ? 1.4f : .9f, dt);
    m_pos.y = m_heave.value;
}

void PlayerBoat::step(float dt, const BoatHelm& h, const BoatSea& sea, const Vec3& wind) {
    m_bump = 0;
    if (!(dt > 0) || !std::isfinite(dt)) return;
    m_left = std::min(m_left + dt, .25f);
    int n = 0;
    for (; m_left >= kStep; m_left -= kStep, ++n) {
        push(kStep, h, sea, std::isfinite(wind.x + wind.y + wind.z) ? wind : Vec3());
        collide(sea);
    }
    ride(std::min(dt, .25f), sea);
}

// ================================== on and off ==================================
bool PlayerBoat::reach(const Vec3& p) const {
    const Shape& s = shape(m_kind);
    const Vec3 f = heading(m_yaw), d = Vec3(p.x - m_pos.x, 0, p.z - m_pos.z);
    const float z = dot(d, f), x = dot(d, rightOf(f)), end = s.z[s.circles - 1];
    return lengthXZ(Vec3(x, 0, z - clampf(z, -end, end))) < s.r + 1.9f && std::fabs(p.y - m_pos.y) < 2.4f;
}
bool PlayerBoat::land(const BoatSea& sea, Vec3& p) const {
    if (std::fabs(m_ahead) > 1.6f || std::fabs(m_side) > 1.0f) return false;
    const Shape& s = shape(m_kind);
    const Vec3 f = heading(m_yaw), r = rightOf(f);
    float best = 1e9f;
    auto offer = [&](const Vec3& q, float cost) {
        if (cost >= best) return;
        // Room to stand, and nothing between: no rail, no post, no wall at the knee or the chest.
        const float lx = m_pos.x + (q.x - m_pos.x) * .45f, lz = m_pos.z + (q.z - m_pos.z) * .45f;
        for (float up : { .55f, 1.2f }) if (sea.tops() && sea.tops()->wallBetween(lx, lz, q.x, q.z, q.y + up)) return;
        for (const Vec3& o : { Vec3(.25f, 0, 0), Vec3(-.25f, 0, 0), Vec3(0, 0, .25f), Vec3(0, 0, -.25f) })
            if (sea.tops() && sea.tops()->wallBetween(q.x, q.z, q.x + o.x, q.z + o.z, q.y + 1.0f)) return;
        best = cost;
        p = q;
    };
    for (int i = 0; i < 9; ++i)
        for (float side : { 1.0f, -1.0f })
            for (float out = s.r + .45f; out < s.r + 2.3f; out += .3f) {
                const float z = lerpf(s.z[0] - .4f, s.z[s.circles - 1] + .4f, (float)i / 8);
                const Vec3 q = Vec3(m_pos.x, 0, m_pos.z) + f * z + r * (side * out);
                float y;
                const float cost = out + .3f * std::fabs(z);
                if (sea.tops() && sea.tops()->below(q.x, q.z, m_pos.y + 1.75f, y) && y > m_pos.y + .02f) offer(Vec3(q.x, y, q.z), cost);
                else if (pond()) {
                    // Over the kerb and onto the gravel.
                    const std::vector<Vec3>& k = sea.pond();
                    bool inside = false;
                    for (size_t a = 0, b = k.size() - 1; a < k.size(); b = a++)
                        if ((k[a].z > q.z) != (k[b].z > q.z) && q.x < (k[b].x - k[a].x) * (q.z - k[a].z) / (k[b].z - k[a].z) + k[a].x) inside = !inside;
                    const Vec3 on = q + normalizeSafe(q - Vec3(m_pos.x, 0, m_pos.z), r) * .55f;
                    if (!inside) offer(Vec3(on.x, 0, on.z), cost + .5f);
                }
            }
    return best < 1e8f;
}

void PlayerBoat::show(PlayScene& s) const {
    PlayScene::Boat& b = pond() ? s.rowing : s.motor;
    b.shown = true;
    b.at = transform();
    b.wake = pond() ? 0.0f : saturate((std::fabs(m_ahead) - .8f) / 9.0f);
    if (!pond()) { s.wheel = m_rudder; return; }
    for (int i = 0; i < 2; ++i) {
        // In the water from the catch to the finish, over it on the way back.
        const float q = m_stroke, pull = q < .46f ? q / .46f : 1 - (q - .46f) / .54f, k = clampf(std::fabs(m_oar[i]) * 1.4f, 0.0f, 1.0f);
        const float sweep = (m_oar[i] >= 0 ? 1.0f : -1.0f) * (.62f - 1.20f * smoothstep01(pull));
        s.oarAngle[i] = -sweep * k;
        s.oarLift[i] = (q < .46f ? -.02f : .24f * std::sin(PI * (q - .46f) / .54f)) * k + .16f * (1 - k);
    }
}
void PlayerBoat::foam(Water& w, float dt) const {
    if (pond() || std::fabs(m_ahead) < 1.2f) return;
    const Vec3 f = heading(m_yaw), r = rightOf(f), v = velocity();
    const float k = saturate(std::fabs(m_ahead) / 12.0f);
    w.wake(m_pos - f * 3.0f, v, .4f + .6f * k, dt);
    if (k > .35f) for (float s : { -1.0f, 1.0f }) w.wake(m_pos + f * 1.2f + r * (1.0f * s), v * .6f + r * (2.0f * s), .5f * k, dt);
    if (m_bump > 1.5f) w.splash(m_pos + f * 2.6f, .3f * m_bump);
}
} // namespace pm
