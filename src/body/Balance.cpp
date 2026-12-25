// =============================================================================
//  Balance.cpp - see Balance.h.
// =============================================================================
#include "Balance.h"
#include "Probe.h"
#include "../phys/Static.h"

namespace pm {

namespace {

constexpr float kG = 9.81f;
constexpr float kFeetMu = 0.85f;             // shoe on dry ground
constexpr float kHandPush = 0.44f;           // of body weight, a straight arm on a wall
constexpr float kHandHold = 0.38f;           // ... fingers round a rail
constexpr float kHandSkid = 0.45f;           // friction of a palm

float sideSign(int side) { return side == 0 ? -1.0f : 1.0f; }
Vec3  flat(const Vec3& v) { return Vec3(v.x, 0.0f, v.z); }

} // namespace

// ---------------------------------------------------------------------------
//  StepRace
// ---------------------------------------------------------------------------
void StepRace::init(const HumanRig& rig, const Physique& phys, uint32_t seed) {
    m_rig = &rig;
    m_phys = phys;
    m_k = rig.scale;
    m_rng = (seed + 1u) * 2654435761u ^ 0x5bd1e995u;
    m_cfg = KnockdownConfig();
    m_cfg.bodyLength = phys.height;
    m_cfg.mass = phys.mass;
    m_cfg.comHeight = clampf(phys.comHeight() / std::max(phys.height, 0.5f), 0.35f, 0.70f);
    m_race.setBody(m_cfg);
    m_vLose = m_race.losingSpeed();
    m_poser.init(rig);
    m_stand.init(rig);
    m_state = State::Off;
}

float StepRace::rnd() {
    m_rng = m_rng * 1664525u + 1013904223u;
    return (float)((m_rng >> 8) & 0xFFFFFF) / 16777216.0f;
}

void StepRace::steer(float rad) {
    const Quat q = Quat::rotY(rad);
    m_dir = rotate(q, m_dir);
    m_carry = rotate(q, m_carry);
    m_yaw = wrapPi(m_yaw + rad);
}

void StepRace::start(const BodySense& s, const Vec3& dir, float speed, const Vec3& carry, Style style) {
    const HumanRig& r = *m_rig;
    m_style = style;
    m_state = State::Racing;
    m_dir = normalizeSafe(flat(dir), yawForward(s.yaw));
    m_carry = flat(carry);
    if (m_steady) {
        const float most = 0.45f * m_vLose;
        if (style != Style::Slip) m_carry += m_dir * std::max(speed - most, 0.0f);
        speed = std::min(speed, most);
    }
    m_yaw = s.yaw;
    m_time = m_calm = m_air = m_settle = m_push = 0.0f;
    m_steps = 0;
    m_last = m_first = -1;
    m_firstClear = 0.0f;
    m_overOn = false;
    m_gathered = 0;
    m_against = m_jolt = m_dip = m_firm = 0.0f;
    m_lookT = 0.0f;
    m_v0 = speed;
    m_race.setBody(m_cfg);
    m_race.footSpeed *= 0.60f + 0.40f * m_grip;              // no pushing off on ice
    m_race.start(speed);
    m_swingArm = rnd() * TWO_PI;
    m_armBias = rnd() * 2.0f - 1.0f;
    m_urge = 0.0f;
    // A shove is a surprise; nobody is surprised at the same moment twice.
    m_react = (style == Style::Shove ? 0.055f : 0.02f) + 0.03f * rnd();

    Pose p;
    poseFromSense(r, s, p);
    m_poser.floorY = s.groundY;
    m_poser.start(p, flat(s.at(Part::Pelvis).vel), 0.22f);
    m_off = flat(s.at(Part::Pelvis).pos - s.com);
    m_support = Vec3(s.com.x, s.groundY, s.com.z);
    m_drift = Vec3();

    for (int i = 0; i < 2; ++i) {
        Foot& f = m_foot[i];
        f = Foot();
        const Vec3 ankle = p.worldPos[(size_t)r.foot[i]];
        const Quat fq = p.worldRot[(size_t)r.foot[i]];
        f.at = Vec3(ankle.x, floorUnder(s, ankle, 0.35f * m_k), ankle.z);
        f.yaw = quatYawOf(fq);
        const float up = ankle.y - r.ankleHeight - f.at.y;
        if (up > 0.035f * m_k) {                 // in the air: it is the free one
            f.swing = true;
            f.from = f.to = f.at;
            f.y = up;
            f.pitch = std::asin(clampf(-rotate(fq, Vec3(0, 0, 1)).y, -0.8f, 0.8f));
            f.dur = 0.24f * std::sqrt(m_k);
            m_last = i;
            m_react = 0.0f;
        }
        m_poser.place(2 + i, m_poser.footAt(i, f.at + Vec3(0, f.y, 0), f.yaw, f.pitch));
        m_hand[i] = Hand();
        m_hand[i].off = 0.01f + 0.04f * rnd();
    }
    // Already leaning when it was hit: that much of the race is run.
    if (!m_foot[0].swing && !m_foot[1].swing && lengthXZ(m_carry) < 0.3f) {
        const Vec3 mid = (m_foot[0].at + m_foot[1].at) * 0.5f + yawForward(m_yaw) * (0.03f * m_k);
        const float x0 = clampf(dot(flat(s.com - mid), m_dir) - 0.05f * m_k, 0.0f, 0.25f * m_k);
        m_race.x = x0;
        m_support = m_support - m_dir * x0;
    }
    for (int i = 0; i < 2; ++i)
        if (m_foot[i].swing) {
            m_foot[i].to = stepTarget(s, i, m_foot[i].dur);
            ++m_steps;
        }
}

void StepRace::holdFoot(int side, float seconds) {
    Foot& f = m_foot[side];
    f.hold = f.held = seconds;
    if (f.swing) {
        f.swing = false;
        f.caught = f.y > 0.01f * m_k;            // in the air, against something
        m_steps = std::max(m_steps - 1, 0);
    }
}

void StepRace::slideFoot(int side, const Vec3& vel, float seconds) {
    holdFoot(side, seconds);
    m_foot[side].slide = flat(vel);
    m_foot[side].caught = false;
}

void StepRace::reachDown(int side, const Vec3& to, float seconds) {
    Foot& f = m_foot[side];
    if (!f.swing) ++m_steps;
    f.swing = true;
    f.from = f.at;
    f.from.y = f.at.y + f.y;
    f.to = to;
    f.t = 0.0f;
    f.dur = seconds;
    f.down = true;
    m_last = side;
    m_react = seconds;
}

Vec3 StepRace::supportAt(float ahead) const {
    BalanceRace r = m_race;
    float gone = 0.0f;
    const float h = 1.0f / 120.0f;
    for (float t = 0.0f; t < ahead; t += h) {
        float mv = 0.0f;
        if (m_state == State::Racing && r.step(h, r.v > 0.0f ? -std::min(m_push, r.v / h) : 0.0f, &mv) != BalanceRace::End::Running) {
            gone += mv;
            break;
        }
        gone += mv;
    }
    const float brake = m_brake, cv = lengthXZ(m_carry);
    const float tb = std::min(ahead, cv / brake);
    const Vec3 carried = cv > 1.0e-3f ? m_carry * ((cv * tb - 0.5f * brake * tb * tb) / cv) : Vec3();
    return m_support + m_dir * gone + carried;
}

int StepRace::chooseFoot() const {
    const auto can = [&](int i) { return m_foot[i].hold <= 0.0f && !m_foot[i].swing && m_foot[i].y <= 0.012f * m_k; };
    if (m_first >= 0) return m_foot[m_first].hold <= 0.0f && !m_foot[m_first].swing ? m_first : -1;
    if (!can(0)) return can(1) ? 1 : -1;
    if (!can(1)) return 0;
    if (m_last >= 0) return 1 - m_last;
    // First step. Falling sideways, the leg on that side goes out; otherwise
    // the one left behind swings through.
    const float across = dot(m_dir, yawRight3(m_yaw));
    if (std::fabs(across) > 0.62f) return across > 0.0f ? 1 : 0;
    const float lag = dot(m_foot[0].at - m_foot[1].at, m_dir);
    if (std::fabs(lag) > 0.05f * m_k) return lag < 0.0f ? 0 : 1;
    if (std::fabs(across) > 0.15f) return across > 0.0f ? 1 : 0;
    return m_armBias > 0.0f ? 1 : 0;
}

Vec3 StepRace::stepTarget(const BodySense& s, int side, float landIn) const {
    const Vec3 right = yawRight3(m_yaw);
    const float ss = sideSign(side);
    const Foot& other = m_foot[1 - side];
    const Vec3 stance = other.swing ? other.to : other.at;
    const float half = m_rig->hipHalfWidth + (0.045f + 0.035f * m_urge) * m_k;
    const float fc = dot(m_dir, yawForward(m_yaw));

    Vec3 to = supportAt(landIn + 0.09f) + m_drift + right * (ss * half) + m_dir * (0.03f * m_k);
    // The ankle goes a little behind the point the sole has to press on when
    // the body falls forward, and the heel under it when it falls back.
    to = to - yawForward(m_yaw) * ((fc > 0.0f ? 0.05f : 0.01f) * m_k);

    // Each step longer than the last, as far as the legs go.
    const float H = m_phys.height;
    const float reach = std::min(0.25f + 0.08f * (float)std::max(m_steps - 1, 0) + 0.06f * m_urge, 0.55f) * H
                      * (fc < -0.3f ? 0.86f : 1.0f);
    Vec3 d = flat(to - stance);
    const float len = lengthXZ(d);
    if (len > reach) d = d * (reach / len);
    // Never across the other foot.
    const float apart = dot(d, right) * ss;
    const float least = 0.115f * m_k;
    if (apart < least) d += right * (ss * (least - apart));
    // Over the thing that caught it, not on to it.
    if (m_overOn && (m_first == side || m_foot[side].over)) {
        const float past = dot(flat(stance + d - m_overAt), m_dir);
        if (past < 0.13f * m_k) d += m_dir * (0.13f * m_k - past);
    }
    to = Vec3(stance.x + d.x, 0.0f, stance.z + d.z);

    if (s.world) {
        // Not into a wall: the shin would be first.
        const float y = std::max(stance.y, s.groundY) + 0.34f * m_k;
        const Vec3 a(stance.x, y, stance.z);
        const Vec3 w = normalizeSafe(flat(to - stance), m_dir);
        SurfaceHit h;
        if (probeWorld(*s.world, a, Vec3(to.x, y, to.z) + w * (0.20f * m_k), h) && h.normal.y < 0.5f) {
            const float free = std::max(dot(h.point - a, w) - 0.22f * m_k, 0.0f);
            to = Vec3(a.x + w.x * free, 0.0f, a.z + w.z * free);
        }
    }
    const float at = std::max(stance.y, s.groundY);
    to.y = floorUnder(s, Vec3(to.x, at, to.z), 0.45f * m_k);
    return to;
}

// The highest thing under a sole that travels from a to b.
float StepRace::pathTop(const BodySense& s, const Vec3& a, const Vec3& b, float yaw) const {
    float top = -1.0e9f;
    const Vec3 f = yawForward(yaw);
    const float y = std::max(a.y, b.y);
    for (int i = 0; i <= 6; ++i) {
        const Vec3 p = lerp(a, b, (float)i / 6.0f);
        for (float along : { -0.05f, 0.08f, 0.21f }) {
            const Vec3 q(p.x + f.x * along * m_k, y, p.z + f.z * along * m_k);
            top = std::max(top, floorUnder(s, q, 0.45f * m_k));
        }
    }
    return top;
}

void StepRace::startStep(const BodySense& s, int side) {
    Foot& f = m_foot[side];
    f.swing = true;
    f.caught = f.down = false;
    f.t = f.wait = 0.0f;
    f.from = f.at + Vec3(0, f.y, 0);
    f.dur = 0.24f * std::sqrt(m_k);
    f.to = stepTarget(s, side, f.dur);
    const float len = lengthXZ(f.to - f.from) / m_phys.height;
    f.dur = clampf(0.165f + 0.16f * len, 0.18f, 0.32f) * std::sqrt(m_k) * (m_style == Style::Slip ? 0.82f : 1.0f);
    f.to = stepTarget(s, side, f.dur);
    f.clear = m_first == side ? m_firstClear : 0.0f;
    f.over = m_first == side && m_overOn;
    m_first = -1;
    m_last = side;
    ++m_steps;
}

void StepRace::moveFoot(const BodySense& s, Foot& f, int side, float dt) {
    f.age += dt;
    f.hold = std::max(f.hold - dt, 0.0f);
    if (!f.swing) {
        if (lengthSq(f.slide) > 0.0f) {                      // on ice, with the sole still down
            // A finger clear of the ground: the solver's shoe has rubber on it.
            if (f.hold > 0.0f) {
                f.at += f.slide * (dt * smoothstep01(f.hold / std::max(f.held * 0.7f, 0.01f)));
                f.y = damp(f.y, 0.028f * m_k, 30.0f, dt);
            } else {
                f.slide = Vec3();
            }
            f.pitch = damp(f.pitch, -0.30f, 12.0f, dt);      // on the heel
            return;
        }
        if (f.caught && f.hold > 0.0f) {                     // toes against an edge, the leg folding over it
            f.pitch = damp(f.pitch, 0.55f, 14.0f, dt);
            return;
        }
        if (f.y > 0.0f) {                                    // let go of: down it comes
            f.y = std::max(f.y - 1.8f * m_k * dt, 0.0f);
            f.pitch = damp(f.pitch, 0.0f, 16.0f, dt);
            f.age = 0.0f;
            return;
        }
        // The heel comes up when the body has gone past the foot.
        const Vec3 hips = m_poser.pose().worldPos[(size_t)m_rig->thigh[side]];
        const float ahead = dot(flat(hips - f.at), yawForward(f.yaw));
        const float want = m_state == State::Racing ? 0.75f * saturate((ahead - 0.26f * m_k) / (0.34f * m_k)) : 0.0f;
        f.pitch = damp(f.pitch, want, 14.0f, dt);
        f.y = 0.0f;
        return;
    }
    f.t = std::min(f.t + dt / f.dur, 1.0f);
    if (f.down) {                                            // no arc: a leg reaching for a floor that is not there
        const float e = smoothstep01(f.t);
        const Vec3 p = lerp(f.from, f.to, e);
        const float now = f.at.y + f.y;
        const float y = std::max(lerpf(f.from.y, f.to.y, f.t * f.t), now - 5.0f * m_k * dt);
        f.at = Vec3(p.x, f.to.y, p.z);
        f.y = std::max(y - f.to.y, 0.0f);
        f.pitch = damp(f.pitch, 0.38f * (1.0f - smoothstep01((f.t - 0.75f) / 0.25f)), 20.0f, dt);     // toes first
        if (f.t >= 1.0f && f.y <= 0.012f * m_k) {
            f.swing = f.down = false;
            f.y = f.pitch = f.age = 0.0f;
            m_jolt = 1.0f;
        }
        return;
    }
    if (f.t < 0.62f && m_state == State::Racing) {
        const Vec3 to = stepTarget(s, side, f.dur * (1.0f - f.t));
        const float a = 1.0f - std::exp(-16.0f * dt);
        f.to = lerp(f.to, to, a);
        f.to.y = to.y;
    }
    const float e = lerpf(smoothstep01(f.t), smootherstep01(f.t), 0.4f);
    Vec3 p = lerp(f.from, f.to, e);
    const Vec3 fw = yawForward(f.yaw);
    const float now = f.at.y + f.y;                      // the sole, world
    // Toes meet an edge: up first, along after.
    const Vec3 toe = p + fw * (0.205f * m_k);
    const float lip = floorUnder(s, Vec3(toe.x, now, toe.z), 0.45f * m_k);
    // The real sole counts, not the planned one: it is late, and it is solid.
    const float real = m_poser.drawn ? now : s.at(sided(Part::FootL, side)).pos.y - 0.0575f * m_k;
    if (lip > std::min(now, real) + 0.004f && f.t < 0.9f && f.wait < 0.40f) {
        f.wait += dt;
        p = Vec3(f.at.x, p.y, f.at.z);
        f.from = Vec3(f.at.x, f.from.y, f.at.z);
        f.t = std::min(f.t, 0.30f);
    }
    const float top = std::max(pathTop(s, p, f.to, f.yaw), lip);
    const float line = lerpf(f.from.y, f.to.y, smoothstep01(f.t * 1.4f));
    const float len = lengthXZ(f.to - f.from);
    const float arc = std::max(f.clear, (0.045f + 0.10f * saturate(len / (0.8f * m_k))) * m_k) * std::sin(PI * std::pow(f.t, 0.8f));
    const float over = top > std::max(line, f.to.y) + 0.01f || top > f.from.y + 0.04f
                     ? (top + (top > f.from.y + 0.04f ? 0.065f : 0.035f) * m_k) * (f.t < 0.72f ? 1.0f : 0.0f) + (f.t < 0.72f ? 0.0f : -1.0e9f) : -1.0e9f;
    float want = std::max(line + arc, over);
    if (f.t > 0.72f) want = lerpf(std::max(now, f.to.y), f.to.y, smoothstep01((f.t - 0.72f) / 0.28f));
    const float low = floorUnder(s, Vec3(p.x, now, p.z), 0.45f * m_k);
    // Muscles lift a foot at so much and no faster.
    const float step = clampf(want - now, -3.2f * m_k * dt, 2.6f * m_k * dt);
    const float sole = std::max(now + step, std::min(low, now + 2.6f * m_k * dt));
    f.at = Vec3(p.x, low, p.z);
    f.y = sole - low;
    const float fc = dot(m_dir, fw);
    const float lift = 0.45f * (1.0f - smoothstep01(f.t / 0.45f)) * smoothstep01(f.t / 0.12f);
    const float land = (fc > 0.2f ? -0.16f : 0.20f) * smoothstep01((f.t - 0.45f) / 0.35f) * (1.0f - smoothstep01((f.t - 0.86f) / 0.14f));
    f.pitch = damp(f.pitch, top > f.from.y + 0.04f && f.t < 0.8f ? -0.12f : lift + land, 26.0f, dt);     // toes up over an edge
    if (f.t >= 1.0f && f.y <= 0.012f * m_k + 1.0e-4f) {
        f.swing = false;
        f.at = f.to;
        f.y = 0.0f;
        f.pitch = 0.0f;
        f.age = 0.0f;
    }
}

// ---------------------------------------------------------------------------
//  Hands
// ---------------------------------------------------------------------------
bool StepRace::probe(const BodySense& s, int side, Vec3& at, Vec3& n, bool& pull, int& box, int& shape) const {
    const HumanRig& r = *m_rig;
    const Vec3 right = yawRight3(m_yaw);
    const float ss = sideSign(side);
    const float go = std::max(m_race.v, 0.0f) * 0.20f;
    const Vec3 sh = m_poser.pose().worldPos[(size_t)r.upperarm[side]] + m_dir * go;
    const float reach = (m_poser.armLen() + 0.07f * m_k) * 0.95f;
    const float floor = m_support.y;
    const Vec3 toward = normalizeSafe(m_dir + right * (ss * 0.45f), m_dir);
    Vec3 want = sh + toward * (0.36f * m_k) + Vec3(0, -0.20f * m_k, 0);
    // Something in the way of the arm: look at its near side, not the far one.
    SurfaceHit wallHit;
    const Vec3 from = m_poser.pose().worldPos[(size_t)r.upperarm[side]] + Vec3(0, -0.12f * m_k, 0);
    if (s.world && probeWorld(*s.world, from, want + Vec3(0, 0.10f * m_k, 0), wallHit))
        want = wallHit.point + wallHit.normal * (0.03f * m_k);

    float best = 1.0e9f;
    const auto offer = [&](const Vec3& p, const Vec3& nn, bool thin, int b, int id) {
        const float h = p.y - floor;
        if (h < 0.36f * m_phys.height || h > 0.90f * m_phys.height) return;
        const float d = length(p - sh);
        if (d > reach) return;
        const Vec3 to = flat(p - s.com);
        const float ahead = dot(normalizeSafe(to, m_dir), m_dir);
        const float across = dot(to, right) * ss;
        if (across < -0.10f * m_k) return;                       // the other hand's
        const float faces = -dot(nn, m_dir);                     // 1 = straight into it
        if (!thin && faces < 0.25f && nn.y < 0.6f) return;       // nothing to push against
        if (!thin && nn.y >= 0.6f && ahead < 0.0f) return;
        const float score = d / reach + (thin ? 0.0f : 0.25f) - 0.5f * ahead;
        if (score < best) { best = score; at = p; n = nn; pull = thin; box = b; shape = id; }
    };

    if (s.world) {
        std::vector<int> near;
        const Vec3 half(reach, reach, reach);
        s.world->query(sh - half, sh + half, near);
        for (int id : near) {
            if (!s.world->enabled(id)) continue;
            SurfaceHit h;
            if (!s.world->sphereVs(id, want, 0.0f, reach * 1.6f, h)) continue;
            const StaticShape& q = s.world->shape(id);
            bool thin = false;
            if (q.kind == StaticKind::Capsule) thin = q.r < 0.09f;
            else if (q.kind == StaticKind::Box || q.kind == StaticKind::OBox)
                thin = std::min(q.h.x, q.h.z) < 0.07f || q.h.y < 0.07f;
            // A tall thin wall has no edge to close the fingers on up here.
            if (thin && q.kind != StaticKind::Capsule && q.h.y > 0.12f && q.c.y + q.h.y > h.point.y + 0.10f) thin = false;
            offer(h.point, h.normal, thin, -1, id);
        }
    }
    for (int b = 0; b < m_boxN; ++b) {
        Vec3 p, nn;
        float d;
        pointVsBox(want, m_boxes[b].c, m_boxes[b].h, m_boxes[b].q, p, nn, d);
        if (d > 0.0f) offer(p, nn, false, b, -1);
    }
    return best < 1.0e8f;
}

void StepRace::pickHands(const BodySense& s, float dt) {
    m_push = 0.0f;
    const float demand = std::max(m_race.w * m_race.w * m_race.x + 5.0f * std::max(m_race.v, 0.0f), 0.0f);
    int on = 0;
    for (const Hand& h : m_hand) on += h.on ? 1 : 0;
    for (int i = 0; i < 2; ++i) {
        Hand& h = m_hand[i];
        h.off = std::max(h.off - dt, 0.0f);
        const bool racing = m_state == State::Racing;
        if (!h.going && !h.on) {
            if (!racing || h.off > 0.0f || m_race.v < 0.25f || speedShare() < (m_poser.drawn ? 0.10f : 0.38f)) continue;
            Vec3 at, n;
            bool pull = false;
            int box = -1, shape = -1;
            h.off = 0.04f;
            if (!probe(s, i, at, n, pull, box, shape)) continue;
            h.at = at; h.n = n; h.pull = pull; h.box = box; h.shape = shape;
            if (box >= 0) h.local = rotate(conjugate(m_boxes[box].q), at - m_boxes[box].c);
            h.going = true;
            h.t = 0.0f;
            h.left = 0.30f + 0.25f * rnd();
        }
        h.t += dt;
        if (h.box >= 0 && h.box < m_boxN)
            h.at = m_boxes[h.box].c + rotate(m_boxes[h.box].q, h.local);
        const Vec3 sh = m_poser.pose().worldPos[(size_t)m_rig->upperarm[i]];
        const Vec3 away = normalizeSafe(flat(h.at - sh), m_dir);
        const Vec3 fingers = h.n.y > 0.6f ? away : Vec3(0, 1, 0) + yawRight3(m_yaw) * (-0.25f * sideSign(i));
        const Vec3 elbow = (sh + h.at) * 0.5f + Vec3(0, -0.20f * m_k, 0) + yawRight3(m_yaw) * (0.18f * m_k * sideSign(i));
        const BodyPoser::Place p = [&] { BodyPoser::Place q = m_poser.palmAt(i, h.at, h.n, fingers, elbow); q.carry = 0.0f; return q; }();
        if (h.going && h.t <= dt * 1.01f) m_poser.move(i, p, 0.15f, h.pull || h.n.y > 0.6f ? 0.05f * m_k : 0.16f * m_k);
        else m_poser.aim(i, p.at, p.hint);
        // On it when the real palm is, not when the plan says so.
        const PartSense& hp = s.at(sided(Part::HandL, i));
        if (h.going && m_poser.progress(i) >= 0.45f) {
            // It leans on the place it has come to, not on the one it meant.
            Vec3 at, n;
            float d = 1.0f;
            const Vec3 palm = hp.pos - h.n * (0.016f * m_k);
            SurfaceHit sh2;
            if (h.shape >= 0 && s.world && s.world->sphereVs(h.shape, palm, 0.0f, 0.10f * m_k, sh2)) {
                at = sh2.point; n = sh2.normal; d = -sh2.depth;
            } else if (h.box >= 0 && h.box < m_boxN) {
                pointVsBox(palm, m_boxes[h.box].c, m_boxes[h.box].h, m_boxes[h.box].q, at, n, d);
            }
            if (d < (h.pull ? 0.065f : 0.050f) * m_k && (h.pull || dot(n, h.n) > 0.7f) && length(at - h.at) < 0.28f * m_k) {
                h.at = at;
                if (!h.pull) h.n = n;
                if (h.box >= 0) h.local = rotate(conjugate(m_boxes[h.box].q), at - m_boxes[h.box].c);
                h.going = false;
                h.on = true;
                h.t = 0.0f;
                ++on;
            }
        }

        const float far = (m_poser.armLen() + 0.07f * m_k) * 1.06f;
        bool drop = length(h.at - sh) > (h.on ? far : far * 1.5f) || (h.going && h.t > (m_against > 0.0f ? 0.8f : 0.45f));
        if (h.on) {
            // What this hand can take off the fall, m/s^2.
            const float faces = saturate(-dot(h.n, m_dir));
            const float arm = m_phys.strengthPerKg() * (1.0f - 0.35f * s.strain);
            const float able = kG * arm * std::max(kHandPush * faces, h.pull ? kHandHold : kHandPush * kHandSkid * (1.0f - faces) * (h.n.y > 0.6f ? 1.6f : 0.6f));
            m_push += able;
            // Asked for far more than it has: the palm skids off, the fingers open.
            if (racing && demand > 2.6f * able * (float)std::max(on, 1) && h.t > 0.12f) drop = true;
            if (!racing) h.left -= dt;
            if (h.left <= 0.0f) drop = true;
        }
        if (drop) {
            h.on = h.going = false;
            h.off = 0.60f;
            m_poser.move(i, BodyPoser::Place(), 0.34f, 0.0f);
        }
    }
    m_push = std::min(m_push, demand);
}

// ---------------------------------------------------------------------------
//  The rest of the body
// ---------------------------------------------------------------------------
void StepRace::shape(const BodySense& s, float dt) {
    const Vec3 fwd = yawForward(m_yaw), right = yawRight3(m_yaw);
    const float fc = dot(m_dir, fwd), rc = dot(m_dir, right);
    const bool racing = m_state == State::Racing;

    const float going = saturate(m_race.v / (0.42f * m_vLose)) + 0.8f * saturate(m_race.x / (0.35f * m_race.leanLimit));
    const float want = racing ? saturate(going) * clampf(0.25f + 0.80f * speedShare(), 0.0f, 1.0f) : 0.0f;
    m_urge = damp(m_urge, want, want > m_urge ? 13.0f : 4.5f, dt);
    const float u = m_urge;

    // ---- hips --------------------------------------------------------------
    if (m_state == State::Gathering && m_gathered > 0) {     // over to where it will stand, with the foot
        m_shift = std::min(m_shift + dt / 0.38f, 1.0f);
        m_support = lerp(m_from, Vec3(m_place.x, m_from.y, m_place.z), smootherstep01(m_shift));
    }
    const Vec3 com = m_support + m_dir * m_race.x + m_drift;
    float floor = 0.0f, n = 0.0f;
    for (const Foot& f : m_foot) {
        const float w = f.swing ? 0.25f : 1.0f;
        floor += f.at.y * w;
        n += w;
    }
    floor /= n;
    const float lead = m_style == Style::Slip ? 0.17f : (fc > 0.0f ? 0.085f : 0.05f);      // on ice the hips go with the feet
    const Vec3 hips = com + m_off - m_dir * (lead * m_k * u);
    // The knees take a drop: down fast, up again slowly.
    m_jolt = std::max(m_jolt - dt / 0.45f, 0.0f);
    m_dip = damp(m_dip, m_jolt > 0.55f ? 0.11f : 0.0f, m_jolt > 0.55f ? 16.0f : 6.0f, dt);
    m_poser.pelvisAt = Vec3(hips.x, floor + (0.968f - 0.075f * u - m_dip) * m_k, hips.z);
    const Vec3 axis = cross(Vec3(0, 1, 0), m_dir);
    const float tilt = m_style == Style::Slip ? std::max(m_race.lean(), 0.0f) * 1.5f + 0.16f * u     // the feet are pulled out from under it
                     : m_race.lean() * 0.42f + 0.10f * u;
    m_poser.pelvisRot = Quat::axisAngle(axis, tilt) * Quat::rotY(m_yaw);
    m_poser.floorY = std::min(m_foot[0].at.y, m_foot[1].at.y);
    m_poser.bodyHz = 5.0f;
    m_poser.trunkHz = 3.2f;
    m_poser.limbHz = 4.2f;

    // ---- trunk: everything turns the way the body is turning ---------------
    const float trip = m_style == Style::Trip ? 1.0f : 0.0f;
    m_poser.bend = 0.03f + u * (fc > 0.0f ? (0.42f + 0.16f * trip) * fc : -0.34f * fc);
    m_poser.tip = 0.34f * u * rc;
    m_poser.twist = 0.16f * u * m_armBias;
    if (m_style == Style::Slip) m_poser.bend = 0.03f + u * (0.50f - 0.35f * saturate(m_race.x / (0.4f * m_race.leanLimit)));        // the hips go, the chest is thrown after them
    if (m_style == Style::Drop) m_poser.bend = 0.03f + 0.18f * u + 0.9f * m_dip;
    float headP = -0.55f * m_poser.bend, headY = 0.0f;
    if (m_lookT > 0.0f) {
        m_lookT -= dt;
        const Vec3 eye = m_poser.pose().worldPos[(size_t)m_rig->head];
        const Vec3 d = m_lookAt - eye;
        headP = clampf(std::atan2(-d.y, std::max(lengthXZ(d), 0.15f)) - m_poser.bend - tilt * fc, -0.4f, 0.75f);
        headY = clampf(wrapPi(std::atan2(d.x, d.z) - m_yaw), -0.7f, 0.7f);
    }
    m_poser.headPitch = headP;
    m_poser.headYaw = headY;

    // ---- arms --------------------------------------------------------------
    m_swingArm += dt * TWO_PI * (1.15f + 0.85f * u) * (fc >= 0.0f ? -1.0f : 1.0f);
    for (int i = 0; i < 2; ++i) {
        const float ss = sideSign(i);
        const float ph = m_swingArm + (i == 0 ? 0.0f : 0.75f + 0.5f * m_armBias);
        const float low = ss * rc;                                 // 1 = the side it falls to
        const float fr = std::max(fc, 0.0f), bk = std::max(-fc, 0.0f), sd = std::fabs(rc);
        float raise = 0.40f * fr + 1.05f * bk + 0.30f * sd;
        float spread = 0.95f * fr + 0.72f * bk + (low > 0.0f ? 0.70f : 1.40f) * sd;
        const float A = (0.70f * fr + 0.60f * bk + 0.35f * sd), B = (0.36f * fr + 0.30f * bk + 0.30f * sd);
        raise += A * std::cos(ph);
        spread += B * std::sin(ph);
        if (m_style == Style::Trip) {                               // the hands know where this is going
            raise = lerpf(raise, 1.15f + 0.25f * std::cos(ph), 0.75f * fr);
            spread = lerpf(spread, 0.42f, 0.65f * fr);
        }
        if (m_style == Style::Drop) {                               // the stomach is still upstairs
            raise = 0.45f + 0.35f * std::cos(ph);
            spread = 1.15f + 0.25f * std::sin(ph);
        } else if (m_style == Style::Slip) {
            raise = (i == 0) == (m_armBias > 0.0f) ? 1.35f + 0.5f * std::cos(ph) : 0.35f + 0.7f * std::cos(ph);
            spread = 0.85f + 0.35f * std::sin(ph);
        }
        m_poser.arm[i].raise = 0.06f + u * raise;
        m_poser.arm[i].spread = 0.16f + u * clampf(spread, 0.1f, 1.6f);
        m_poser.arm[i].elbow = 0.30f + u * (0.45f + 0.25f * std::sin(ph + 1.0f));
    }
    (void)s;

    // ---- feet --------------------------------------------------------------
    for (int i = 0; i < 2; ++i) {
        const Foot& f = m_foot[i];
        BodyPoser::Place p = m_poser.footAt(i, f.at + Vec3(0, f.y, 0), f.yaw, f.pitch);
        // Drawn, the hips are let go as the leg folds, not in the frame it lifts.
        const float off = m_poser.drawn && f.swing && !f.down && m_steps > 1 ? 1.0f - smoothstep01(f.t / 0.40f) : 0.0f;
        p.carry = f.swing || f.y > 0.001f ? off : smoothstep01(f.age / (m_poser.drawn ? 0.12f : 0.06f));
        // The knee over the foot, a little out.
        p.hint = p.at + fwd * (0.8f * m_k) + right * (0.16f * m_k * sideSign(i)) + Vec3(0, 0.45f * m_k, 0);
        m_poser.place(2 + i, p);
    }
}

void StepRace::fill(const BodySense& s, BodyGoal& goal) {
    const HumanRig& r = *m_rig;
    goal.pose = m_out;
    goal.stiffness = 1.25f;
    goal.setStrength(1.0f);
    for (int i = 0; i < 2; ++i) {
        goal.strength[(int)Part::UpperArmL + i] = 0.75f;
        goal.strength[(int)Part::ForearmL + i] = 0.75f;
        goal.strength[(int)Part::HandL + i] = 0.6f;
        const Foot& f = m_foot[i];
        LimbReach& L = goal.reach[(int)Limb::FootL + i];
        const Vec3 sole = yawForward(f.yaw) * (0.055f * m_k);
        const float gone = smoothstep01(m_settle);
        // A leg that is stood on follows the pose: solved from the hips as they
        // really are it would give way to any tilt instead of righting it.
        const bool loose = f.swing || f.y > 0.001f || lengthSq(f.slide) > 0.0f;
        L.weight = loose ? tune.swing : tune.stance;
        L.at = f.at + Vec3(0, f.y, 0) + sole;
        if (m_state == State::Standing) L.at = lerp(L.at, m_out.worldPos[(size_t)r.locPlant[i]], gone);
        L.normal = Vec3(0, 1, 0);
        L.grip = !loose && f.pitch <= 0.12f ? kFeetMu * m_grip * m_phys.mass * kG * 1.3f : 0.0f;
        if (f.caught && f.hold > 0.0f) L.grip = 0.45f * m_phys.mass * kG;      // the edge has it
        // A leg that cannot carry is put down, not stood on.
        goal.strength[(int)Part::ThighL + i] = goal.strength[(int)Part::ShinL + i] = 1.0f - 0.55f * saturate(s.limp[i]);

        const Hand& h = m_hand[i];
        if (h.going || h.on) {
            LimbReach& A = goal.reach[(int)Limb::HandL + i];
            // Little of it is solved from the real shoulder: how the palm lies
            // is the plan's, and the grip holds it there.
            A.weight = h.on ? 0.45f : 0.90f * smoothstep01(m_poser.progress(i) * 3.0f);
            BodyPoser::Place now;                       // up and over, not through the wall
            now.at = m_out.worldPos[(size_t)r.hand[i]];
            now.rot = m_out.worldRot[(size_t)r.hand[i]];
            A.at = h.on ? h.at : m_poser.palmOf(i, now);
            A.normal = h.n;
            A.grip = m_poser.progress(i) > 0.6f ? (h.pull ? 0.75f : 0.62f) * m_phys.mass * kG : 0.0f;
            goal.strength[(int)Part::UpperArmL + i] = goal.strength[(int)Part::ForearmL + i] = 1.0f;
            goal.strength[(int)Part::HandL + i] = 1.0f;
        }
    }
    // The hand of balance: what the steps promise and rigid legs cannot do.
    const float hard = saturate(speedShare());
    goal.aid = m_state == State::Racing ? lerpf(0.55f, tune.aid, hard) : 0.6f;
    if (!s.conscious) goal.aid = 0.0f;
    const Vec3 com = m_support + m_dir * m_race.x;
    const Vec3 err = flat(s.com - com) - m_drift;
    Vec3 v = m_state == State::Racing ? m_dir * m_race.v + m_carry : Vec3();
    goal.aidVel = v - err * 4.0f;
    goal.aidYaw = m_yaw;
    // Drawn to the plan as long as the plan is to stay up: the blow is the
    // body's own for the first tenth of a second, and a race that is being lost
    // is let go of before it is over.
    const float slip = saturate((m_race.x / std::max(m_race.leanLimit, 0.05f) - 0.45f) / 0.45f);
    const bool sliding = lengthSq(m_foot[0].slide) + lengthSq(m_foot[1].slide) > 0.0f;
    m_firm = damp(m_firm, sliding ? 1.0f : 0.0f, sliding ? 40.0f : 10.0f, 1.0f / 60.0f);
    goal.path = tune.path * smoothstep01(m_time / 0.12f) * (1.0f - smoothstep01(slip)) * (hard >= 1.0f ? 0.5f : 1.0f);
    // The solver's ground is dry. A sole that runs away over it is the plan's.
    goal.path = std::max(goal.path, 0.80f * m_firm);
}

bool StepRace::update(const BodySense& s, float dt, BodyGoal& goal) {
    if (m_state == State::Off || m_state == State::Lost) return false;
    dt = clampf(dt, 1.0f / 480.0f, 1.0f / 15.0f);
    m_time += dt;

    pickHands(s, dt);

    // ---- the race ----------------------------------------------------------
    bool won = m_state != State::Racing;
    if (!won) {
        const Vec3 gTan = projectOnPlane(Vec3(0.0f, -kG, 0.0f), s.groundN);
        const float hold = m_grip * kFeetMu * kG * std::max(s.groundN.y, 0.15f);
        const float along = std::max(dot(flat(gTan), m_dir) - hold, 0.0f);
        const int n = std::max(1, (int)std::ceil(dt * 240.0f - 0.01f));
        const float h = dt / (float)n;
        for (int i = 0; i < n && !won; ++i) {
            float mv = 0.0f;
            const float push = m_race.v > 0.0f ? std::min(m_push, m_race.v / h) : 0.0f;
            const BalanceRace::End e = m_race.step(h, along - push, &mv);
            m_support += m_dir * mv + m_carry * h;
            const float cv = lengthXZ(m_carry);
            m_carry = cv > m_brake * h ? m_carry * ((cv - m_brake * h) / cv) : Vec3();
            if (e == BalanceRace::End::Lost && m_steady) {
                m_race.x = std::min(m_race.x, 0.6f * m_race.leanLimit);
                m_race.v *= 0.5f;
                m_race.travel = 0.0f;
                break;
            }
            if (e == BalanceRace::End::Lost) { m_state = State::Lost; break; }
            won = e == BalanceRace::End::Won && lengthXZ(m_carry) < 0.25f;
        }
    } else {
        m_race.x = damp(m_race.x, 0.0f, 6.0f, dt);
        m_race.v = damp(m_race.v, 0.0f, 9.0f, dt);
    }

    // ---- the body as it really is ------------------------------------------
    // Drawn, the body is the plan a spring later: nothing to learn from it.
    const Vec3 err = m_poser.drawn ? Vec3() : flat(s.com - (m_support + m_dir * m_race.x));
    m_drift = dampV(m_drift, clampLength(err, 0.22f * m_k), 5.0f, dt);
    m_air = s.supported ? 0.0f : m_air + dt;
    const float hipY = s.at(Part::Pelvis).pos.y - s.groundY;
    // Up against something: it has taken the speed, whatever the feet did.
    m_against = std::max(m_against - dt, 0.0f);
    float slam = 0.0f;
    for (Part p : { Part::Pelvis, Part::Belly, Part::Chest }) {
        const PartSense& q = s.at(p);
        if (!q.touching || dot(q.touchNormal, m_dir) > -0.35f || std::fabs(q.touchNormal.y) > 0.7f) continue;
        slam = std::max(slam, q.hitSpeed);
        m_against = 0.10f;
    }
    if (m_against > 0.0f) {
        const float real = std::max(dot(flat(s.comVel), m_dir), 0.0f);
        m_race.v = std::min(m_race.v, real + 0.10f);
        m_race.x = std::min(m_race.x, 0.12f * m_k);
        m_carry = Vec3();
    }
    // What the caught foot took out of the body the plan has to lose as well:
    // first the walk that was still in it, then the race.
    if (m_state == State::Racing && m_time > 0.05f && m_style != Style::Shove && !m_poser.drawn) {
        const float cv = lengthXZ(m_carry);
        const Vec3 cd = cv > 1.0e-3f ? m_carry * (1.0f / cv) : m_dir;
        const float over = dot(m_carry + m_dir * m_race.v - flat(s.comVel), cd);
        if (over > 0.15f) {
            const float take = std::min(over * (1.0f - std::exp(-12.0f * dt)), cv);
            m_carry = m_carry - cd * take;
            if (cv < 0.2f && over > 0.4f) m_race.v = std::max(m_race.v - (over - 0.4f) * (1.0f - std::exp(-5.0f * dt)), 0.0f);
        }
    }
    if (slam > 3.4f && !m_steady) m_state = State::Lost;                 // off the wall like a sack
    const bool gone = s.up.y < 0.42f || hipY < 0.50f * m_rig->hipHeight || length(err) > 0.55f * m_k || m_air > 0.40f;
    if ((gone && !m_steady) || !s.conscious || !s.alive)
        m_state = State::Lost;

    // ---- the feet ----------------------------------------------------------
    for (int i = 0; i < 2; ++i) moveFoot(s, m_foot[i], i, dt);
    const bool swinging = m_foot[0].swing || m_foot[1].swing;
    if (m_state == State::Racing) {
        m_react -= dt;
        if (!swinging && m_react <= 0.0f) {
            const float fc = dot(m_dir, yawForward(m_yaw)), rc = std::fabs(dot(m_dir, yawRight3(m_yaw)));
            const float cover = (fc > 0.0f ? 0.115f : 0.065f) * std::fabs(fc) + 0.09f * rc;
            const Vec3 S = supportAt(0.26f) + m_drift;
            const float ahead = std::max(dot(m_foot[0].at - S, m_dir), dot(m_foot[1].at - S, m_dir));
            if (-ahead > cover * m_k || m_first >= 0) {
                const int side = chooseFoot();
                if (side >= 0) startStep(s, side);
            }
        }
        if (won && !swinging) m_state = State::Gathering;
    }
    if (m_state == State::Gathering && !swinging) {
        m_calm = lengthXZ(s.comVel) < 0.55f ? m_calm + dt : 0.0f;
        if (m_calm > 0.05f || m_time > 4.0f) {
            // Stand where the foot that caught the body is; bring the other.
            const HumanRig& r = *m_rig;
            const int lead = m_last >= 0 ? m_last : 1;
            const Vec3 body = m_last >= 0 ? StandPose::bodyFor(r, lead, m_foot[lead].at, m_yaw)
                : (StandPose::bodyFor(r, 0, m_foot[0].at, m_yaw) + StandPose::bodyFor(r, 1, m_foot[1].at, m_yaw)) * 0.5f;
            if (m_gathered == 0) m_place = clearOfWalls(s, body, m_phys.radius() + 0.03f, m_k, -m_dir);
            // The other foot first, then this one if it stands too near a wall.
            int side = -1;
            Vec3 at;
            float off = 0.0f;
            for (int i : { 1 - lead, lead }) {
                at = StandPose::plant(r, i, m_place, m_yaw);
                at.y = floorUnder(s, Vec3(at.x, std::max(m_foot[0].at.y, m_foot[1].at.y), at.z), 0.45f * m_k);
                off = lengthXZ(at - m_foot[i].at);
                if (off > 0.03f * m_k) { side = i; break; }
            }
            if (side >= 0 && m_gathered < 3) {
                Foot& f = m_foot[side];
                ++m_gathered;
                f.swing = true;
                f.t = f.wait = 0.0f;
                f.from = f.at;
                f.to = at;
                f.clear = 0.0f;
                f.dur = clampf(0.20f + 0.22f * off / m_k, 0.22f, 0.40f) * std::sqrt(m_k);
                m_from = m_support + m_dir * m_race.x + m_drift;
                m_shift = 0.0f;
                m_support = m_from;
                m_race.x = m_race.v = 0.0f;
                m_drift = Vec3();
                m_last = lead;
            } else {
                m_state = State::Standing;
                m_support = Vec3(m_place.x, m_support.y, m_place.z);
                m_stand.begin(m_place, m_yaw, std::min(m_foot[0].at.y, m_foot[1].at.y));
            }
        }
    }

    shape(s, dt);
    m_poser.update(dt);
    if (m_state == State::Standing) {
        m_stand.update(dt);
        m_settle = std::min(m_settle + dt / 0.32f, 1.0f);
        blendPoses(*m_rig, m_poser.pose(), m_stand.pose(), smootherstep01(m_settle), m_out);
    } else {
        m_out = m_poser.pose();
    }
    fill(s, goal);
    if (m_state == State::Lost) {
        goal.aid = 0.0f;
        for (int i = 0; i < 2; ++i) {
            goal.reach[(int)Limb::FootL + i] = LimbReach();
            goal.reach[(int)Limb::HandL + i] = LimbReach();
        }
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
//  Balance
// ---------------------------------------------------------------------------
void Balance::init(const HumanRig& rig, const Physique& phys, uint32_t seed) {
    m_phys = phys;
    m_core.init(rig, phys, seed);
}

bool Balance::worthIt(const BodyEvent& why) const {
    const KnockdownConfig& c = m_core.person();
    return lengthXZ(why.impulse) / std::max(c.mass, 1.0f) >= c.minStaggerSpeed;
}

void Balance::begin(const BodySense& s, const BodyEvent& why) {
    const Vec3 J = flat(why.impulse);
    const float Jn = lengthXZ(J);
    Vec3 dir = normalizeSafe(flat(s.comVel), yawForward(s.yaw));
    float speed = lengthXZ(s.comVel);
    Vec3 carry;
    if (Jn > 1.0e-3f) {
        dir = J * (1.0f / Jn);
        const float height = why.point.y > s.groundY + 0.05f ? why.point.y - s.groundY : 0.72f * s.height;
        const float dv = Jn / std::max(s.mass, 1.0f);
        speed = Knockdown::comSpeedOf(m_core.person(), Jn, height);
        // What it was doing before: the blow may or may not be in the parts yet.
        const float seen = dot(flat(s.comVel), dir);
        carry = flat(s.comVel) - (seen > 0.6f * dv ? dir * dv : Vec3());
        // Walking the way it is pushed is no help and no harm; walking into the
        // push takes some of it.
        if (lengthXZ(carry) < 0.20f) carry = Vec3();
    }
    m_core.start(s, dir, speed, carry, StepRace::Style::Shove);
}

BodyMode Balance::update(const BodySense& s, float dt, BodyGoal& goal) {
    if (!m_core.update(s, dt, goal)) return s.conscious && s.alive ? BodyMode::Fall : BodyMode::Limp;
    if (m_core.standing() && m_core.done()) return BodyMode::Animated;
    return BodyMode::Balance;
}

} // namespace pm
