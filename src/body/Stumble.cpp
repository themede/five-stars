// =============================================================================
//  Stumble.cpp - see Stumble.h.
// =============================================================================
#include "Stumble.h"
#include "../phys/Static.h"

namespace pm {

namespace {

Vec3 flat(const Vec3& v) { return Vec3(v.x, 0.0f, v.z); }

struct Shoe { Vec3 toe, heel, vel; };

Shoe shoeOf(const BodySense& s, int side, float k) {
    const PartSense& f = s.at(sided(Part::FootL, side));
    Shoe o;
    o.toe = f.pos + rotate(f.rot, Vec3(0.0f, -0.0575f * k, 0.125f * k));
    o.heel = f.pos + rotate(f.rot, Vec3(0.0f, -0.0575f * k, -0.125f * k));
    o.vel = f.vel + cross(f.spin, o.toe - f.pos);
    return o;
}

} // namespace

void Stumble::init(const HumanRig& rig, const Physique& phys, uint32_t seed) {
    m_phys = phys;
    m_rng = (seed + 7u) * 2246822519u ^ 0x27d4eb2fu;
    m_core.init(rig, phys, seed);
}

float Stumble::rnd() {
    m_rng = m_rng * 1664525u + 1013904223u;
    return (float)((m_rng >> 8) & 0xFFFFFF) / 16777216.0f;
}

void Stumble::begin(const BodySense& s, const BodyEvent& why) {
    const float k = s.height / kRefHeight;
    const Vec3 fwd = yawForward(s.yaw);
    const Vec3 v = flat(s.comVel);
    const float speed = lengthXZ(v);
    const Vec3 dir = speed > 0.3f ? v * (1.0f / speed) : fwd;
    const float lose = m_core.losingSpeed(), str = clampf(why.strength, 0.0f, 1.0f);
    const float luck = rnd() * 2.0f - 1.0f;

    m_foot = why.part == Part::FootR || why.part == Part::ShinR ? 1 : 0;
    if (why.part != Part::FootL && why.part != Part::FootR)
        m_foot = lengthSq(s.at(Part::FootL).pos - why.point) < lengthSq(s.at(Part::FootR).pos - why.point) ? 0 : 1;
    const Vec3 foot = s.at(sided(Part::FootL, m_foot)).pos;

    if (why.kind == BodyEventKind::Slip) {
        m_way = Way::Skid;
        // It is the foot in front that slides out, unless it is still in the air.
        const auto low = [&](int i) { return s.at(sided(Part::FootL, i)).pos.y - s.groundY < 0.115f * k; };
        const int front = dot(s.at(Part::FootL).pos - s.at(Part::FootR).pos, dir) > 0.0f ? 0 : 1;
        m_foot = low(front) ? front : 1 - front;
        // The faster it goes and the less there is under it, the more of the
        // race is lost before it starts.
        const float share = clampf(0.34f + 0.34f * str + 0.11f * speed / std::sqrt(k) + 0.10f * luck, 0.35f, 1.6f);
        const Vec3 back = -dir;
        m_core.setTraction(lerpf(0.55f, 0.18f, str));
        // The body goes on at the speed it had; it is the feet that go faster.
        const float race = share * lose;
        m_core.start(s, back, race, dir * (0.85f * speed + race), StepRace::Style::Slip);
        m_core.slideFoot(m_foot, dir * (speed + std::min(race, 2.1f * std::sqrt(k))), share > 1.0f ? 0.60f : 0.22f + 0.10f * str);
        if (!m_core.footSwinging(1 - m_foot)) m_core.holdFoot(1 - m_foot, 0.06f);
        return;
    }

    if (why.kind == BodyEventKind::Drop) {
        m_way = Way::Missed;
        const float h = clampf(foot.y - 0.0575f * k - why.point.y, 0.02f, 0.70f);
        const float share = clampf(0.30f + 0.9f * h / k + 0.10f * speed / std::sqrt(k) + 0.08f * luck, 0.25f, 1.4f);
        const float race = std::min(share * lose, std::max(speed, 0.8f));
        m_core.setTraction(1.0f);
        m_core.start(s, dir, race, dir * std::max(speed - race, 0.0f), StepRace::Style::Drop);
        const float fall = clampf(std::sqrt(2.0f * h / 9.81f), 0.10f, 0.40f);
        const Vec3 to = Vec3(foot.x, why.point.y, foot.z) + dir * (speed * fall * 0.6f + 0.06f * k) - fwd * (0.05f * k);
        m_core.reachDown(m_foot, to, fall);
        m_core.setLook(why.point, 0.7f);
        return;
    }

    // ---- a toe on an edge ---------------------------------------------------
    const float q = speed / (cfg.loseSpeed * std::sqrt(k)) * (0.62f + 0.38f * str) + 0.07f * luck;
    const float race = std::min(clampf(q, 0.28f, 1.9f) * lose, std::max(speed, 0.6f));
    m_core.setTraction(1.0f);
    m_core.start(s, dir, race, dir * std::max(speed - race, 0.0f), StepRace::Style::Trip);
    const float hold = cfg.catchTime * std::sqrt(k) * (0.85f + 0.3f * rnd());
    const float up = std::max(why.point.y - floorUnder(s, foot, 0.4f * k), 0.0f);
    m_core.holdFoot(m_foot, hold);
    // Early in the swing the leg is still folded and comes on over; later it is
    // nearly straight, and has to be put down first.
    const float ahead = dot(flat(foot - s.com), dir);
    if (ahead < 0.17f * k) {
        m_way = Way::Over;
        m_core.firstStep(m_foot, up + 0.07f * k);
        m_core.holdFoot(1 - m_foot, hold + 0.05f);
    } else {
        m_way = Way::Short;
        m_core.firstStep(1 - m_foot, up + 0.07f * k);
        m_core.holdFoot(1 - m_foot, hold * 0.6f + 0.03f);
    }
    if (up > 0.02f) m_core.stepOver(why.point);
    // What was that?
    m_core.setLook(why.point, 0.55f + (speed < 2.2f ? 0.6f : 0.0f));
}

bool SnagWatch::update(const HumanRig& rig, const BodySense& s, float dt, BodyEvent& out) {
    if (m_left <= 0.0f) return false;
    m_left -= dt;
    const Shoe f = shoeOf(s, m_side, rig.scale);
    const Vec3 to = flat(m_pos - f.toe);
    const float far = length(to);
    if (far < 1.0e-3f) { m_left = 0.0f; return false; }
    const Vec3 dir = to * (1.0f / far);
    // Where between here and there the ground jumps up.
    const float low = m_pos.y - m_rise, lip = m_pos.y - 0.4f * m_rise;
    float at = 0.0f;
    if (floorUnder(s, Vec3(f.toe.x, low, f.toe.z), m_rise + 0.10f) < lip) {
        for (at = 0.02f; at < far; at += 0.02f)
            if (floorUnder(s, Vec3(f.toe.x, low, f.toe.z) + dir * at, m_rise + 0.10f) >= lip) break;
    }
    if (at > std::max(dot(f.vel, dir), 0.0f) * dt + 0.02f) return false;
    m_left = 0.0f;
    out = BodyEvent();
    out.kind = BodyEventKind::Trip;
    out.part = sided(Part::FootL, m_side);
    out.point = Vec3(f.toe.x + dir.x * at, m_pos.y, f.toe.z + dir.z * at);
    out.strength = clampf(m_rise / 0.15f, 0.35f, 1.0f);
    return true;
}

BodyMode Stumble::update(const BodySense& s, float dt, BodyGoal& goal) {
    if (!m_core.update(s, dt, goal)) return s.conscious && s.alive ? BodyMode::Fall : BodyMode::Limp;
    return m_core.standing() && m_core.done() ? BodyMode::Animated : BodyMode::Balance;
}

// ---------------------------------------------------------------------------
bool findTrip(const HumanRig& rig, const BodySense& s, float dt, BodyEvent& out, const GrabBox* low, int lowN) {
    const float k = rig.scale;
    dt = clampf(dt, 1.0e-3f, 0.1f);
    float best = 1.0e9f;
    for (int side = 0; side < 2; ++side) {
        const Shoe f = shoeOf(s, side, k);
        const float go = lengthXZ(f.vel);
        if (go < 0.7f) continue;                             // a foot that stands meets nothing
        const Vec3 was = f.toe - f.vel * dt;
        const Vec3 dir = flat(f.vel) * (1.0f / go);
        const auto offer = [&](const Vec3& at, float rise, float when) {
            // Under the lip and not under the thing: this sole does not clear it.
            const float over = at.y - (was.y + (f.toe.y - was.y) * when);
            if (over < 0.012f * k || rise < 0.035f * k || when >= best) return;
            best = when;
            out = BodyEvent();
            out.kind = BodyEventKind::Trip;
            out.part = sided(Part::FootL, side);
            out.point = at;
            out.impulse = Vec3();
            out.strength = clampf(0.25f + over / (0.09f * k), 0.25f, 1.0f);
        };
        if (s.world) {
            std::vector<int> ids;
            const Vec3 lo = minV(was, f.toe) - Vec3(0.02f, 0.05f, 0.02f), hi = maxV(was, f.toe) + Vec3(0.02f, 0.50f * k, 0.02f);
            s.world->queryEdges(lo, hi, ids);
            for (int id : ids) {
                const StaticEdge& e = s.world->edges()[(size_t)id];
                if (!e.alive || e.height > 0.55f * k) continue;
                // Seen from above: does the toe's path cross the edge's line?
                const Vec3 ab = flat(e.b - e.a), p = flat(was - e.a), d = flat(f.toe - was);
                const float den = d.x * ab.z - d.z * ab.x;
                if (std::fabs(den) < 1.0e-9f) continue;
                const float t = (ab.x * p.z - ab.z * p.x) / den;      // along the path
                const float u = (d.x * p.z - d.z * p.x) / den;        // along the edge
                if (t < 0.0f || t > 1.0f || u < 0.0f || u > 1.0f) continue;
                const Vec3 at = lerp(e.a, e.b, u);
                // Only from the low side: the floor behind the toe is the lower one.
                const float behind = floorUnder(s, at - dir * (0.06f * k), 0.30f * k), beyond = floorUnder(s, at + dir * (0.06f * k), 0.30f * k);
                if (beyond < behind + 0.03f) continue;
                offer(at, std::min(e.height, at.y - behind), t);
            }
        }
        for (int i = 0; i < lowN; ++i) {
            // All of the way since the last frame: a toe does ten centimetres in one.
            Vec3 at, n;
            float d = 1.0f, when = 0.0f;
            for (int j = 1; j <= 4; ++j) {
                when = 0.25f * (float)j;
                pointVsBox(lerp(was, f.toe, when), low[i].c, low[i].h, low[i].q, at, n, d);
                if (d <= 0.015f * k && dot(n, dir) <= -0.2f) break;
            }
            if (d > 0.015f * k || dot(n, dir) > -0.2f) continue;
            const Quat q = low[i].q;
            const Vec3 h = low[i].h;
            const float half = std::fabs(rotate(q, Vec3(h.x, 0, 0)).y) + std::fabs(rotate(q, Vec3(0, h.y, 0)).y) + std::fabs(rotate(q, Vec3(0, 0, h.z)).y);
            offer(Vec3(at.x, std::max(at.y, low[i].c.y + half), at.z), 2.0f * half, when);
        }
        // Nothing under a sole that is about to stand.
        if (best > 1.0e8f && s.world && f.vel.y < 0.3f) {
            const Vec3 mid = (f.toe + f.heel) * 0.5f;
            const float sole = std::min(f.toe.y, f.heel.y);
            if (sole < s.groundY + 0.015f * k) {
                const float y = floorUnder(s, mid, 0.10f * k);
                const float drop = sole - y;
                if (drop > 0.09f * k && drop < 0.62f * k) {
                    best = 1.0f;
                    out = BodyEvent();
                    out.kind = BodyEventKind::Drop;
                    out.part = sided(Part::FootL, side);
                    out.point = Vec3(mid.x, y, mid.z);
                    out.strength = saturate(drop / (0.5f * k));
                }
            }
        }
    }
    return best < 1.0e8f;
}

} // namespace pm
