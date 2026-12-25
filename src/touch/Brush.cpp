// See Brush.h.
#include "Brush.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace pm {
namespace {

constexpr float kFar = 4.2f;            // m: nobody further off matters yet
constexpr float kHalfWide = 0.24f;      // half a person across the arms, reference body
constexpr float kDeep = 0.27f;          // two chests front to front, centre to centre
constexpr float kSlim = 0.52f;          // two people passing with their shoulders turned
constexpr float kLegRoom = 0.27f;       // from the line somebody walks along to a foot beside it
constexpr float kTurnW = 13.0f;         // 1/s, how quickly the trunk answers
constexpr float kE = 2.71828f;

Vec3 flat(const Vec3& v) { return Vec3(v.x, 0.0f, v.z); }
Vec3 rightOf(const Vec3& d) { return Vec3(d.z, 0.0f, -d.x); }
bool isArm(Part p) { return p >= Part::UpperArmL && p <= Part::HandR; }

// The deepest place of one capsule in a whole body.
struct Meet { float depth = -1.0e9f, t = 0.0f; Vec3 n = Vec3(0, 0, 1); };
Meet deepest(const TouchCap& x, const BodyShape& his) {
    Meet m;
    const Vec3 d1 = x.b - x.a;
    const float a = std::max(dot(d1, d1), 1e-9f);
    for (const TouchCap& y : his.cap) {
        const Vec3 d2 = y.b - y.a, r = x.a - y.a;
        const float e = std::max(dot(d2, d2), 1e-9f), f = dot(d2, r), c = dot(d1, r), b = dot(d1, d2), den = a * e - b * b;
        float s = den > 1e-9f ? clampf((b * f - c * e) / den, 0.0f, 1.0f) : 0.0f;
        float t = (b * s + f) / e;
        if (t < 0.0f)      { t = 0.0f; s = clampf(-c / a, 0.0f, 1.0f); }
        else if (t > 1.0f) { t = 1.0f; s = clampf((b - c) / a, 0.0f, 1.0f); }
        const Vec3 d = (x.a + d1 * s) - (y.a + d2 * t);
        const float l = length(d), depth = x.r + y.r - l;
        if (depth > m.depth) { m.depth = depth; m.t = s; if (l > 1e-5f) m.n = d * (1.0f / l); }
    }
    return m;
}
void most(float& a, float b) { if (std::fabs(b) > std::fabs(a)) a = b; }

} // namespace

void Brush::Ease::step(float target, float w, float dt) {
    const float e = std::exp(-w * dt), d = v - target, t = (dv + w * d) * dt;
    v = target + (d + t) * e;
    dv = (dv - w * t) * e;
}

void Brush::init(const HumanRig* rig) {
    m_rig = rig;
    reset();
}

void Brush::reset() {
    m_k = m_rig ? m_rig->scale : 1.0f;
    m_awake = false;
    m_on = 1.0f;
    m_turn = m_lean = m_side = m_look = m_lookW = Ease();
    for (int i = 0; i < 2; ++i) {
        m_sway[i] = m_shrug[i] = m_fold[i] = m_tuck[i] = m_palm[i] = Ease();
        m_palmSet[i] = false;
    }
    for (Known& k : m_known) k = Known();
    for (int i = 0; i < 2; ++i) { m_foot[i] = Foot(); m_elbowOff[i] = m_wristOff[i] = Vec3(); }
    m_want = Want();
    m_stepT = 1.0f; m_stepDur = 0.0f;
    m_lookT = 0.0f; m_bumped = 0.0f;
}

Brush::Known& Brush::know(const Brush* who) {
    Known* old = &m_known[0];
    for (Known& k : m_known) {
        if (k.who == who && k.seen < 0.6f) return k;
        if (k.seen > old->seen || !k.who) old = &k;
    }
    *old = Known();
    old->who = who;
    return *old;
}

// ---------------------------------------------------------------------------
//  Feet: what the controller is asked for.
// ---------------------------------------------------------------------------
void Brush::askStep(const Vec3& way) {
    const float len = std::min(length(way), cfg.stepMax * m_k);
    if (len < 0.04f) return;
    m_stepWay = normalizeSafe(way, Vec3()) * len;
    m_stepDur = 0.30f + 0.35f * len;
    m_stepT = 0.0f;
    m_stepDone = 0.0f;
}

void Brush::moveFoot(int side, const Vec3& by) {
    Foot& f = m_foot[side];
    const Vec3 to = clampLength(f.off + flat(by), 0.30f * m_k);
    if (f.t < f.dur || length(to - f.off) < 0.02f) return;
    f.from = f.off; f.to = to;
    f.t = 0.0f;
    f.dur = 0.16f + 0.25f * length(to - f.off);
}

// The offset of each foot. It changes only while the foot is off the floor:
// in the gait's own swing, or in a step made here.
void Brush::feet(const Pose& pose, float dt, float speed) {
    for (int i = 0; i < 2; ++i) {
        Foot& f = m_foot[i];
        const Vec3 a = pose.worldPos[(size_t)m_rig->foot[i]], b = pose.worldPos[(size_t)m_rig->toe[i]];
        if (!f.known || length(a - f.ankle) > 0.6f) { f = Foot(); f.known = true; f.ankle = a; f.ball = b; continue; }
        // Up on the ball the ankle travels while the foot stands: what counts
        // is the end that moved less.
        Vec3 went = flat(a - f.ankle);
        if (lengthXZ(b - f.ball) < length(went)) went = flat(b - f.ball);
        f.air = length(went) > 0.60f * dt;
        // The gait re-aims a step whose body stopped under it, and the last
        // few centimetres come in one frame. Drawn, the foot lands where it
        // was going to.
        const Vec3 jump = went - f.went;
        const float high = std::min(a.y - m_rig->ankleHeight, b.y - 0.025f * m_k) - pose.worldPos[(size_t)m_rig->root].y;
        const float allow = (high < 0.03f ? 28.0f : 90.0f) * dt * dt + 0.002f, len = length(jump);
        if (speed < 2.2f && len > allow && length(went) > length(f.went)) {
            const Vec3 cut = jump * ((len - allow) / len);
            went -= cut;
            f.off = clampLength(f.off - cut, 0.34f * m_k);
            f.from -= cut; f.to = clampLength(f.to - cut, 0.34f * m_k);
        }
        f.went = f.air ? went : Vec3();
        f.ankle = a; f.ball = b;
        const float hit = length(f.shove);
        if (f.t < f.dur) {
            f.t = std::min(f.t + dt, f.dur);
            // Up, then across, then down: it does not slide while it leaves the floor.
            f.off = lerp(f.from, f.to, smoothstep01((f.t / f.dur - 0.16f) / 0.68f));
        } else if (f.air) {
            // Not while it is still brushing the floor.
            const float up = saturate(high / (0.035f * m_k));
            f.off = hit > 0.0f ? clampLength(f.off + clampLength(f.shove, 4.0f * dt) * up, 0.30f * m_k)
                               : f.off * std::exp(-10.0f * up * dt);
        } else if (hit > 0.012f && !m_foot[1 - i].air) {
            moveFoot(i, f.shove * ((hit + 0.03f) / hit));
        }
        f.shove = Vec3();
    }
}

// Whose leg is mine in? Found on the drawn bodies, acted on next frame, so a
// foot in the air looks that far ahead.
void Brush::feetClear(const BodyShape& mine, const BodyShape& his, const Vec3& closing, float dt) {
    for (int i = 0; i < 2; ++i) {
        const Foot& f = m_foot[i];
        const Vec3 on = f.air ? closing * (1.5f * dt) + flat(f.went) * 1.0f : Vec3();
        for (Part part : { Part::FootL, Part::ShinL }) {
            TouchCap c = mine.at(sided(part, i));
            c.a += on; c.b += on;
            const Meet m = deepest(c, his);
            const Vec3 n = flat(m.n);
            const float l = length(n);
            if (l < 0.3f || (part == Part::ShinL && m.t < 0.4f)) continue;
            const float d = m.depth + (f.air ? 0.02f : 0.0f);
            if (d > length(m_foot[i].shove)) m_foot[i].shove = n * (d / l);
        }
    }
}

Vec3 Brush::push(float dt, const Vec3& vel) {
    Vec3 dv;
    if (m_stepT < m_stepDur && m_on > 0.5f) {
        // One step is a push and a catch: the speed is half a wave, and it is
        // only topped up, never taken away.
        m_stepT = std::min(m_stepT + dt, m_stepDur);
        const float len = length(m_stepWay);
        const Vec3 d = m_stepWay * (1.0f / std::max(len, 1e-4f));
        const float u = PI * m_stepT / m_stepDur;
        const float v = len / m_stepDur * HALF_PI * std::sin(u);
        // The controller sheds sideways speed on its own; what it took is
        // asked for again, so the step is as long as it was meant.
        m_stepDone += dot(vel, d) * dt;
        const float late = clampf(len * 0.5f * (1.0f - std::cos(u)) - m_stepDone, -0.05f, 0.08f);
        dv += d * std::max(0.0f, v + late * 7.0f - dot(vel, d));
    }
    const float closing = dot(vel, m_want.brakeDir) - m_want.brakeOther;
    if (closing > m_want.brake)
        // To a stand at the most: arms do not walk anybody backwards.
        dv -= m_want.brakeDir * std::min({ closing - m_want.brake, 26.0f * dt, std::max(dot(vel, m_want.brakeDir), 0.0f) });
    return dv;
}

// ---------------------------------------------------------------------------
//  Meeting one person.
// ---------------------------------------------------------------------------
void Brush::bump(const BrushBody& me, const BrushBody& by, const Vec3& at, const Vec3& n,
                 float speed, float soft) {
    if (me.off) return;
    Known& k = know(by.brush);
    if (k.cool > 0.0f) return;
    k.cool = 0.55f;
    k.felt = 1.6f;
    m_bumped = std::max(m_bumped, speed);

    const Pose& p = *me.pose;
    const float yaw = quatYawOf(p.worldRot[(size_t)m_rig->root]);
    const Quat Qi = Quat::rotY(-yaw);
    const Vec3 nl = normalizeSafe(flat(rotate(Qi, n)), Vec3(0, 0, -1));
    const Vec3 r = rotate(Qi, flat(at - p.worldPos[(size_t)m_rig->chest]));
    // Two bodies share the blow by mass; what turns the trunk is the lever of
    // the place about the spine. A square one still turns somebody: nobody is
    // pushed exactly through the middle.
    const float J = me.mass * by.mass / std::max(me.mass + by.mass, 1.0f) * speed * soft;
    float lever = r.z * nl.x - r.x * nl.z;
    const float least = 0.12f * m_k;
    // The shoulder on his side is the one that gives, wherever the first touch was.
    if (std::fabs(lever) < least || lever * k.give < 0.0f)
        lever = (k.give != 0.0f ? k.give : std::fabs(m_turn.v) > 0.03f ? signf(m_turn.v) : 1.0f) * std::max(least, 0.6f * std::fabs(lever));
    const float I = 1.15f * me.mass / kRefMass * m_k * m_k;
    const float full = cfg.bumpTurn * kE * kTurnW;
    float kick = clampf(J * lever / I, -full, full);
    if (speed > 0.7f) kick = signf(kick) * std::max(std::fabs(kick), 0.24f * kE * kTurnW);
    m_turn.dv += kick;
    const float s = std::min(J / me.mass, 1.4f);
    m_lean.dv += nl.z * s * 2.2f;
    m_side.dv += nl.x * s * 2.2f;
    m_sway[0].dv += nl.x * s * 0.8f * m_k;
    m_sway[1].dv += nl.z * s * 0.8f * m_k;
    m_lookT = cfg.lookTime;
    m_lookAt = by.pose->worldPos[(size_t)by.rig->head];
    m_lookWho = by.brush;

    // A shove that was not seen coming still has to be stepped out of.
    if (speed > 0.5f && !stepping() && k.wait <= 0.0f) {
        k.wait = 0.30f;
        // Whoever is walking already has a step going: it is only turned aside.
        Vec3 way = flat(n);
        const Vec3 go = flat(me.vel);
        const float pace = length(go);
        if (pace > 0.35f) way -= go * (std::min(dot(way, go), 0.0f) / (pace * pace));
        askStep(way * (std::min(0.10f + 0.12f * J / me.mass, 0.30f) * m_k));
    }
}

void Brush::jolt(const Pose& pose, const Vec3& at, const Vec3& n, float dv, const Vec3& face) {
    if (pose.worldPos.size() <= (size_t)m_rig->head) return;
    const Quat Qi = Quat::rotY(-quatYawOf(pose.worldRot[(size_t)m_rig->root]));
    const Vec3 nl = normalizeSafe(flat(rotate(Qi, n)), Vec3(0, 0, -1));
    const Vec3 r = rotate(Qi, flat(at - pose.worldPos[(size_t)m_rig->chest]));
    float lever = r.z * nl.x - r.x * nl.z;
    // Nobody is met exactly through the middle.
    const float least = 0.10f * m_k;
    if (std::fabs(lever) < least) lever = least * (std::fabs(m_turn.v) > 0.03f ? signf(m_turn.v) : signf(lever));
    const float s = std::min(dv, 2.2f);
    const float full = cfg.bumpTurn * kE * kTurnW;
    m_turn.dv += clampf(s * kRefMass * lever / (1.15f * m_k * m_k), -full, full);
    m_lean.dv += nl.z * s * 2.2f;
    m_side.dv += nl.x * s * 2.2f;
    m_sway[0].dv += nl.x * s * 0.8f * m_k;
    m_sway[1].dv += nl.z * s * 0.8f * m_k;
    m_lookT = cfg.lookTime;
    m_lookAt = face;
    m_lookWho = nullptr;
}

void Brush::meet(const BrushBody& me, const BrushBody& he, int heIs, const BodyShape& mine,
                 const BodyShape& his) {
    const Pose& p = *me.pose;
    const Vec3 at = p.worldPos[(size_t)m_rig->root];
    const Vec3 to = he.pose->worldPos[(size_t)he.rig->root] - at;
    const Vec3 x = flat(to);
    const float dist = length(x);
    if (dist > kFar || std::fabs(to.y) > 1.1f || dist < 1e-3f) return;

    const Quat R = p.worldRot[(size_t)m_rig->root];
    const Vec3 fwd = normalizeSafe(flat(rotate(R, Vec3(0, 0, 1))), Vec3(0, 0, 1));
    const Vec3 right = rightOf(fwd);
    // Somebody stopped by a body is still going there.
    const auto goes = [&](const BrushBody& w, const Vec3& way) {
        const float wl = lengthXZ(w.want);
        if (dist > 0.85f || wl < 0.3f || dot(w.want, way) < 0.5f * wl * dist || wl < lengthXZ(w.vel)) return flat(w.vel);
        return flat(w.want) * (std::max(lengthXZ(w.vel), std::min(wl, 1.2f)) / wl);
    };
    const Vec3 meV = goes(me, x), heV = goes(he, -x);
    const Vec3 v = meV - heV, real = flat(me.vel - he.vel);
    const float sp = length(v);
    const float k2 = 0.5f * (m_k + he.rig->scale);
    Known& kn = know(he.brush);
    kn.seen = 0.0f;
    if (he.brush && he.brush == m_lookWho) m_lookAt = he.pose->worldPos[(size_t)he.rig->head];

    // ---- packed: the arm on that side lies along the body ------------------
    const float lateral = dot(x, right) / dist;
    const float wide = 2.0f * kHalfWide * k2 + cfg.room;
    const float close = saturate((wide + 0.06f - dist) / 0.14f);
    if (close > 0.0f) {
        const int s = lateral > 0.0f ? 1 : 0;
        m_want.fold[s] = std::max(m_want.fold[s], 0.55f * close * saturate((std::fabs(lateral) - 0.45f) / 0.3f));
    }

    if (sp < 0.15f) return;
    // ---- where he goes by --------------------------------------------------
    const Vec3 d = v * (1.0f / sp);                     // my way past him
    const float b = dot(x, d);                          // he is this far along it ...
    const float o = dot(x, rightOf(d));                 // ... and this far to the right of it
    if (kn.side == 0.0f || std::fabs(o) > 0.12f) kn.side = std::fabs(o) < 0.05f ? -1.0f : signf(o);
    const float off = std::fabs(o);
    const Vec3 passes = rightOf(d) * kn.side;           // the side he goes by on
    const int s = dot(passes, right) > 0.0f ? 1 : 0;
    const float facing = dot(fwd, d);                   // 1 he comes at my face, -1 at my back
    kn.give = (s ? 1.0f : -1.0f) * (facing < 0.0f ? -1.0f : 1.0f);

    // ---- did we touch ------------------------------------------------------
    TouchContact c[4];
    const int nc = dist < 1.3f ? touchBodies(mine, his, 0.01f, c, 4) : 0;
    for (int i = 0; i < nc; ++i) {
        const float in = -dot(real, c[i].normal);
        if (in < 0.35f || std::fabs(c[i].normal.y) > 0.8f) continue;
        bump(me, he, c[i].point, c[i].normal, in, isArm(c[i].a) || isArm(c[i].b) ? 0.6f : 1.0f);
        break;
    }

    const float need = saturate((wide - off) / (0.30f * k2));
    if (need <= 0.0f) return;
    const float go = smoothstep01((sp - 0.25f) / 0.5f);
    const float level = (b - 0.28f * k2) / sp;          // s until we are side by side
    const float soon = b > 0.0f ? smoothstep01((cfg.early - level) / (cfg.early - 0.20f))
                                : smoothstep01((0.34f * k2 + b) / (0.28f * k2));
    const bool sees = (!me.blind && dot(fwd, x) > -0.25f * dist) || kn.felt > 0.0f;
    const float mineV = dot(meV, d), hisV = -dot(heV, d);

    // ---- hands on him ------------------------------------------------------
    const float meets = (b - kDeep * k2) / sp;          // s until the chests do
    const float centre = saturate((0.33f * k2 - off) / (0.12f * k2));
    const float fend = saturate((0.50f * k2 - off) / (0.14f * k2));     // one hand still reaches his shoulder
    const float comer = saturate((mineV - hisV - 0.30f) / 0.30f) * saturate((facing - 0.4f) / 0.3f);
    float hold = 0.0f;
    if (b > 0.0f && comer * fend > 0.0f) {
        hold = comer * fend * smoothstep01((cfg.handsFrom - meets) / 0.30f) * smoothstep01(b / (0.22f * k2));
        const int nearS = kn.side > 0.0f ? 1 : 0;
        if (hold > std::max(m_want.palm[0], m_want.palm[1])) {
            m_want.on = heIs; m_want.onWay = d; m_want.onSpeed = std::max(dot(real, d), 0.5f * sp);
            m_want.palm[nearS] = hold;
            m_want.palm[1 - nearS] = hold * saturate((0.30f * k2 - off) / (0.12f * k2));
        }
        if (sp < cfg.tackle && !me.shoves) {
            const float gap = b - (kDeep + 0.13f) * k2;
            const float can = std::sqrt(2.0f * 9.0f * std::max(gap, 0.0f)) + (1.0f - centre) * 4.0f;
            if (can < m_want.brake) { m_want.brake = can; m_want.brakeDir = d; m_want.brakeOther = -hisV; }
        }
    }

    // ---- the shoulder that is on his side ----------------------------------
    if (sees) {
        const float w = need * soon * go;
        most(m_want.turn, w * cfg.passTurn * (s ? 1.0f : -1.0f) * facing * (1.0f - 0.6f * hold));
        m_want.shrug[s] = std::max(m_want.shrug[s], 0.24f * w * std::max(facing, 0.0f));
        m_want.tuck[s] = std::max(m_want.tuck[s], w * std::fabs(facing) * (1.0f - hold));
    }

    // ---- a step out of the way ---------------------------------------------
    const bool iGo = length(meV) > 0.35f, heGoes = length(heV) > 0.35f;
    if (sees && kn.wait <= 0.0f && !stepping() && b > 0.0f && meets < (iGo && heGoes ? 0.62f : 0.42f) && sp > 0.8f && sp < 7.0f) {
        const float lack = kSlim * k2 - off;
        const float share = iGo ? (heGoes ? 0.55f : 0.25f) : 0.85f;
        kn.wait = 0.75f;
        if (lack > 0.03f)
            askStep(passes * (-lack * share) - d * (iGo ? 0.0f : std::min(0.02f * sp, 0.06f)));
        // The leg on his side is what he would trip over. The gait moves the
        // other one first.
        if (!iGo) for (int i = 0; i < 2; ++i) {
            const Vec3 f = flat(p.worldPos[(size_t)m_rig->foot[i]] + m_foot[i].off - at);
            const float room = kLegRoom * k2 - dot(x - f, passes);
            if (room > 0.03f && dot(f, passes) >= dot(flat(p.worldPos[(size_t)m_rig->foot[1 - i]] - at), passes))
                moveFoot(i, passes * -room);
        }
    }
    // Somebody coming straight on is looked at before he arrives.
    if (sees && !m_lookT && soon > 0.5f && need > 0.6f && hisV > 0.8f) {
        m_lookT = 0.5f;
        m_lookWho = he.brush;
        m_lookAt = he.pose->worldPos[(size_t)he.rig->head];
    }
}

// ---------------------------------------------------------------------------
//  Springs.
// ---------------------------------------------------------------------------
void Brush::tick(float dt, bool off) {
    m_k = m_rig->scale;
    m_want = Want();
    m_bumped = 0.0f;
    m_on = moveTowards(m_on, off ? 0.0f : 1.0f, dt / 0.22f);
    m_lookT = off ? 0.0f : std::max(0.0f, m_lookT - dt);
    if (off) m_stepT = m_stepDur;
    for (Known& k : m_known) { k.seen += dt; k.cool = std::max(0.0f, k.cool - dt); k.felt = std::max(0.0f, k.felt - dt); k.wait = std::max(0.0f, k.wait - dt); }
}

void Brush::ease(const BrushBody& me, float dt) {
    const Pose& p = *me.pose;
    m_turn.step(m_want.turn, kTurnW, dt);
    m_turn.v = clampf(m_turn.v, -0.56f, 0.56f);
    m_lean.step(0.0f, 11.0f, dt);
    m_side.step(0.0f, 11.0f, dt);
    for (int i = 0; i < 2; ++i) {
        m_sway[i].step(0.0f, 10.0f, dt);
        m_shrug[i].step(m_want.shrug[i], 12.0f, dt);
        m_fold[i].step(m_want.fold[i], m_want.fold[i] > m_fold[i].v ? 13.0f : 6.0f, dt);
        m_tuck[i].step(m_want.tuck[i], m_want.tuck[i] > m_tuck[i].v ? 13.0f : 6.0f, dt);
        m_palm[i].step(m_busy[i] ? 0.0f : m_want.palm[i], m_want.palm[i] > m_palm[i].v ? 17.0f : 8.0f, dt);
    }
    m_lookW.step(m_lookT > 0.0f ? 1.0f : 0.0f, m_lookT > 0.0f ? 10.0f : 5.0f, dt);
    if (m_lookT > 0.0f) {
        const Vec3 to = m_lookAt - p.worldPos[(size_t)m_rig->head];
        const float yaw = quatYawOf(p.worldRot[(size_t)m_rig->root]);
        const float head = wrapPi(quatYawOf(p.worldRot[(size_t)m_rig->head]) - yaw);
        const float want = clampf(wrapPi(std::atan2(to.x, to.z) - yaw), -1.25f, 1.25f);
        m_look.step(want - head, 10.0f, dt);
    }
    const float stir = std::fabs(m_turn.v) + std::fabs(m_turn.dv) * 0.1f + std::fabs(m_lean.v) + std::fabs(m_side.v)
                     + std::fabs(m_sway[0].v) + std::fabs(m_sway[1].v) + m_fold[0].v + m_fold[1].v + m_tuck[0].v + m_tuck[1].v
                     + m_palm[0].v + m_palm[1].v + m_lookW.v + m_shrug[0].v + m_shrug[1].v
                     + length(m_foot[0].off) + length(m_foot[1].off) + (m_foot[0].t < m_foot[0].dur) + (m_foot[1].t < m_foot[1].dur);
    m_awake = stir > 0.002f;
}

// ---------------------------------------------------------------------------
//  The pose.
// ---------------------------------------------------------------------------
void Brush::trunk(Pose& pose) {
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    Vec3 ankle[2], knee[2];
    Quat foot[2];
    for (int i = 0; i < 2; ++i) {
        const Foot& f = m_foot[i];
        // Squared: a leg that is nearly straight throws its knee out at the first
        // millimetres, so the foot has to leave the ground from rest.
        const float lift = f.t < f.dur ? sq(std::sin(PI * f.t / f.dur)) * (0.035f + 0.12f * length(f.to - f.from)) * m_k : 0.0f;
        ankle[i] = pose.worldPos[(size_t)rig.foot[i]] + f.off * m_on + Vec3(0, lift, 0);
        knee[i] = pose.worldPos[(size_t)rig.calf[i]] + f.off * (0.5f * m_on);
        foot[i] = pose.worldRot[(size_t)rig.foot[i]];
    }
    const Quat root = pose.worldRot[(size_t)rig.root];
    const float yaw = quatYawOf(root);
    const Quat Qy = Quat::rotY(yaw), Qi = Quat::rotY(-yaw);
    const float T = m_turn.v * m_on, L = clampf(m_lean.v, -0.22f, 0.22f) * m_on, S = clampf(m_side.v, -0.18f, 0.18f) * m_on;
    // The eyes stay where they were, or go to whoever it was; the neck does
    // what the trunk under it leaves to do.
    const float H = clampf(m_look.v * saturate(m_lookW.v) * m_on - T, -1.15f, 1.15f) + T;

    const int bone[6] = { rig.pelvis, rig.spine1, rig.spine2, rig.chest, rig.neck, rig.head };
    const float turn[6] = { 0.16f * T, 0.42f * T, 0.72f * T, T, 0.5f * (T + H), H };
    const float tip[6] = { 0.15f, 0.45f, 0.80f, 1.0f, 0.65f, 0.25f };
    Quat old[6], parent = root;
    for (int i = 0; i < 6; ++i) old[i] = pose.worldRot[(size_t)bone[i]];
    const Vec3 sway(clampf(m_sway[0].v, -0.06f, 0.06f), 0.0f, clampf(m_sway[1].v, -0.06f, 0.06f));
    pose.localPos[(size_t)rig.pelvis] += rotate(conjugate(root), rotate(Qy, sway * (m_on * m_k)));
    for (int i = 0; i < 6; ++i) {
        const Quat D = Qy * Quat::rotY(turn[i]) * Quat::rotX(L * tip[i]) * Quat::rotZ(-S * tip[i]) * Qi;
        const Quat w = normalize(D * old[i]);
        pose.localRot[(size_t)bone[i]] = normalize(conjugate(parent) * w);
        parent = w;
    }
    for (int i = 0; i < 2; ++i) {
        const size_t c = (size_t)rig.clav[i];
        pose.localRot[c] = normalize(Quat::rotY((i ? 1.0f : -1.0f) * m_shrug[i].v * m_on) * pose.localRot[c]);
    }
    pose.computeWorld(sk);
    legs(pose, ankle, foot, knee);
}

// The hips moved; the feet have not. Same solve as HitReact's.
void Brush::legs(Pose& pose, const Vec3* ankle, const Quat* foot, const Vec3* knee) const {
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    const float L1 = rig.thighLen, L2 = rig.calfLen, reach = (L1 + L2) * 0.9985f;
    float down = 0.0f;
    for (int i = 0; i < 2; ++i) {
        if (m_foot[i].air) continue;                    // that one just does not reach as far
        const Vec3 d = ankle[i] - pose.worldPos[(size_t)rig.thigh[i]];
        down = std::max(down, -d.y - std::sqrt(std::max(sq(reach) - sq(lengthXZ(d)), sq(0.2f))));
    }
    if (down > 0.0f) {
        pose.localPos[(size_t)rig.pelvis] += rotate(conjugate(pose.worldRot[(size_t)rig.root]), Vec3(0, -down, 0));
        pose.computeWorld(sk);
    }
    for (int i = 0; i < 2; ++i) {
        const Vec3 hip = pose.worldPos[(size_t)rig.thigh[i]];
        const Vec3 to = ankle[i] - hip;
        const float d = clampf(length(to), 0.12f, reach);
        const Vec3 u = normalizeSafe(to, Vec3(0, -1, 0));
        const Vec3 fwd = rotate(pose.worldRot[(size_t)rig.root], Vec3(0, 0, 1));
        Vec3 v = normalizeSafe(projectOnPlane(knee[i] - (hip + ankle[i]) * 0.5f, u), fwd) + projectOnPlane(fwd, u) * 0.10f;
        v = normalizeSafe(projectOnPlane(v, u), fwd);
        const float ca = clampf((L1 * L1 + d * d - L2 * L2) / (2.0f * L1 * d), -1.0f, 1.0f);
        const Vec3 kn = hip + u * (L1 * ca) + v * (L1 * std::sqrt(std::max(0.0f, 1.0f - ca * ca)));
        pose.setWorldRot(sk, rig.thigh[i], boneLook(normalizeSafe(kn - hip, Vec3(0, -1, 0)), v));
        pose.setWorldRot(sk, rig.calf[i], boneLook(normalizeSafe(hip + u * d - kn, Vec3(0, -1, 0)), v));
        pose.setWorldRot(sk, rig.foot[i], foot[i]);
    }
    pose.computeWorld(sk);
}

void Brush::arms(const BrushBody& me, const BrushBody* on, const BodyShape* his, float dt) {
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    Pose& pose = *me.pose;
    const Quat Q = Quat::rotY(quatYawOf(pose.worldRot[(size_t)rig.chest]));
    const Quat half = Quat::rotY(PI);
    const float k = rig.armScale;
    for (int i = 0; i < 2; ++i) {
        const float s = i ? 1.0f : -1.0f;
        const size_t ua = (size_t)rig.upperarm[i], la = (size_t)rig.lowerarm[i], ha = (size_t)rig.hand[i];
        const float L1 = sk.boneLength(rig.lowerarm[i]), L2 = sk.boneLength(rig.hand[i]);
        const Vec3 sh = pose.worldPos[ua];
        const float fold = m_busy[i] ? 0.0f : smoothstep01(m_fold[i].v) * m_on;
        const float palm = saturate(m_palm[i].v) * m_on;
        const float tuck = m_busy[i] ? 0.0f : smoothstep01(m_tuck[i].v) * m_on;
        const auto lay = [&](const Vec3& to, float w) {
            const Quat was[2] = { pose.localRot[ua], pose.localRot[la] };
            solveTwoBoneIK(pose, sk, (int)ua, (int)la, sh + rotate(Q, to * k), rotate(Q, Vec3(s * 0.10f, -0.25f, -0.95f)), L1, L2, 1.0f);
            pose.localRot[ua] = slerp(was[0], normalize(pose.localRot[ua] * half), w);
            pose.localRot[la] = slerp(was[1], normalize(conjugate(half) * pose.localRot[la] * half), w);
            pose.computeWorld(sk);
        };
        if (tuck > 0.002f) lay(Vec3(s * 0.005f, -0.500f, -0.045f), tuck);            // along the hip
        if (fold > 0.002f) lay(Vec3(-s * 0.085f, -0.375f, 0.185f), fold);            // across the belly
        if (palm < 0.002f) { m_palmSet[i] = false; continue; }
        // The palm goes to where his skin is on the way from my shoulder.
        Vec3 at = m_palmAt[i], n = m_palmN[i];
        if (on && his) {
            const TouchCap& ch = his->at(Part::Chest);
            const TouchCap& be = his->at(Part::Belly);
            const float y = clampf(sh.y - 0.14f * k, be.a.y, ch.b.y - 0.06f);
            const Vec3 mid = lerp(be.a, ch.b, invlerp(be.a.y, ch.b.y, y));
            const Vec3 aim = Vec3(mid.x, y, mid.z) + rightOf(m_want.onWay) * (s * 0.10f * k);
            const Vec3 from = sh + rotate(Q, Vec3(0, -0.06f, 0.02f) * k);
            TouchContact c;
            float t = 1.0f;
            const Vec3 end = aim + (aim - from) * 0.4f;
            if (sweepBall(*his, from, end, 0.030f * k, t, c)) {
                at = rotate(conjugate(Q), from + (end - from) * t - sh);
                n = rotate(conjugate(Q), normalizeSafe(c.normal, -m_want.onWay));
            } else {
                at = rotate(conjugate(Q), aim - sh);
                n = rotate(conjugate(Q), -m_want.onWay);
            }
            if (!m_palmSet[i]) { m_palmAt[i] = at; m_palmN[i] = n; m_palmSet[i] = true; }
            m_palmAt[i] = dampV(m_palmAt[i], at, 40.0f, dt);
            m_palmN[i] = normalizeSafe(dampV(m_palmN[i], n, 14.0f, dt), n);
        }
        if (!m_palmSet[i]) continue;
        const Vec3 nw = rotate(Q, m_palmN[i]);
        Vec3 seat = sh + rotate(Q, m_palmAt[i]);
        const float far = (L1 + L2) * 0.97f + 0.05f * k;
        seat = sh + clampLength(seat - sh, far);
        const Vec3 fingers = normalizeSafe(projectOnPlane(Vec3(0, 1, 0) + rotate(Q, Vec3(-s * 0.30f, 0, 0.25f)), nw), Vec3(0, 1, 0));
        const Vec3 wrist = seat - fingers * (0.062f * k);
        const Quat was[3] = { pose.localRot[ua], pose.localRot[la], pose.localRot[ha] };
        solveTwoBoneIK(pose, sk, (int)ua, (int)la, wrist, rotate(Q, Vec3(s * 0.55f, -0.80f, -0.15f)), L1, L2, 1.0f);
        pose.localRot[ua] = normalize(pose.localRot[ua] * half);
        pose.localRot[la] = normalize(conjugate(half) * pose.localRot[la] * half);
        pose.computeWorld(sk);
        const Vec3 by = -fingers, bx = normalizeSafe(projectOnPlane(nw * s, by), rotate(Q, Vec3(1, 0, 0)));
        pose.localRot[ha] = conjugate(pose.worldRot[la]) * quatFromBasis(bx, by, cross(bx, by));
        const float w = smoothstep01(palm);
        pose.localRot[ua] = slerp(was[0], pose.localRot[ua], w);
        pose.localRot[la] = slerp(was[1], pose.localRot[la], w);
        pose.localRot[ha] = slerp(was[2], pose.localRot[ha], w);
        pose.computeWorld(sk);
        // They feel it.
        if (on && his && on->brush && w > 0.5f) {
            const Vec3 mid = lerp(pose.worldPos[ha], pose.worldPos[(size_t)rig.handEnd[i]], 0.5f);
            const TouchContact c = touchBall(*his, mid, 0.035f * k);
            if (c.depth > -0.02f && m_want.onSpeed > 0.35f)
                on->brush->bump(*on, me, c.point, m_want.onWay, m_want.onSpeed, 0.8f);
        }
    }
}

// An arm that is still inside somebody is laid along the outside of him.
void Brush::clear(Pose& pose, const BodyShape* const* his, int n, float dt) {
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    const Quat Qy = Quat::rotY(quatYawOf(pose.worldRot[(size_t)rig.root]));
    const float keep = std::exp(-7.0f * dt);
    for (int i = 0; i < 2; ++i) {
        if (m_busy[i]) continue;
        const size_t ua = (size_t)rig.upperarm[i], la = (size_t)rig.lowerarm[i], ha = (size_t)rig.hand[i];
        const float L1 = sk.boneLength(rig.lowerarm[i]), L2 = sk.boneLength(rig.hand[i]);
        const Vec3 el0 = pose.worldPos[la], wr0 = pose.worldPos[ha];
        // Start from where the arm was laid last frame: between two bodies
        // there is more than one way out, and it must not choose again.
        const Vec3 e0 = rotate(Qy, m_elbowOff[i]) * keep, w0 = rotate(Qy, m_wristOff[i]) * keep;
        const bool warm = length(e0) + length(w0) > 0.001f;
        for (int it = warm ? -1 : 0; it < 4; ++it) {
            const Vec3 sh = pose.worldPos[ua], el = pose.worldPos[la], wr = pose.worldPos[ha];
            float deep = 0.0008f, t = 0.0f; int which = -1; Vec3 out;
            if (it >= 0) {
                BodyShape me;
                shapeFromPose(rig, pose, me);
                for (int j = 0; j < 3; ++j)
                    for (int h = 0; h < n; ++h) {
                        const Meet m = deepest(me.at(sided((Part)((int)Part::UpperArmL + 2 * j), i)), *his[h]);
                        if (m.depth > deep) { deep = m.depth; which = j; out = m.n; t = m.t; }
                    }
                if (which < 0) break;
            }
            // Exactly out and no further, or letting go and pushing out would
            // take turns and the arm would tremble.
            const Vec3 mv = out * (deep - 0.0005f);
            Vec3 E = el, W = wr;
            if (it < 0) { E += e0; W += w0; }
            else if (which == 0) { E += mv * (1.0f / std::max(t, 0.4f)); W += mv; }
            else if (which == 1) { E += mv * (1.15f - t); W += mv; }
            else W += mv;
            // Bones keep their lengths: the elbow stays on the side it is on.
            const Vec3 to = W - sh;
            const float d = clampf(length(to), ikMinReach(L1, L2), (L1 + L2) * 0.998f);
            const Vec3 u = normalizeSafe(to, Vec3(0, -1, 0));
            const Vec3 v = normalizeSafe(projectOnPlane(E - sh, u), rotate(pose.worldRot[(size_t)rig.chest], Vec3(0, 0, -1)));
            const float ca = clampf((L1 * L1 + d * d - L2 * L2) / (2.0f * L1 * d), -1.0f, 1.0f);
            const Vec3 E2 = sh + u * (L1 * ca) + v * (L1 * std::sqrt(std::max(0.0f, 1.0f - ca * ca)));
            const Vec3 W2 = sh + u * d;
            const Quat qu = normalize(fromTo(el - sh, E2 - sh) * pose.worldRot[ua]);
            const Quat ql = normalize(fromTo(wr - el, W2 - E2) * pose.worldRot[la]);
            const Quat qh = pose.worldRot[ha];
            pose.setWorldRot(sk, (int)ua, qu);
            pose.setWorldRot(sk, (int)la, ql);
            pose.setWorldRot(sk, (int)ha, qh);
            pose.computeWorld(sk);
        }
        m_elbowOff[i] = rotate(conjugate(Qy), pose.worldPos[la] - el0);
        m_wristOff[i] = rotate(conjugate(Qy), pose.worldPos[ha] - wr0);
    }
}

// ---------------------------------------------------------------------------
//  Everybody.
// ---------------------------------------------------------------------------
void brushAll(BrushBody* body, int n, float dt) {
    dt = clampf(dt, 1.0f / 1000.0f, 1.0f / 12.0f);
    static thread_local std::vector<BodyShape> shape;
    static thread_local std::vector<char> have;
    if ((int)shape.size() < n) shape.resize((size_t)n);
    have.assign((size_t)n, 0);
    const auto look = [&](int i) {
        if (!have[(size_t)i]) shapeFromPose(*body[i].rig, *body[i].pose, shape[(size_t)i]);
        have[(size_t)i] = 1;
    };
    const auto root = [&](int i) { return body[i].pose->worldPos[(size_t)body[i].rig->root]; };
    for (int i = 0; i < n; ++i) if (body[i].brush) body[i].brush->tick(dt, body[i].off);

    for (int i = 0; i < n; ++i)
        for (int j = i + 1; j < n; ++j) {
            const Vec3 d = root(j) - root(i);
            // Whoever is staggering has nothing to do here, but is there for the others.
            const auto gone = [](const BrushBody& b) { return b.off && !b.upright; };
            if (d.x * d.x + d.z * d.z > kFar * kFar || gone(body[i]) || gone(body[j]) || (body[i].off && body[j].off)) continue;
            look(i); look(j);
            if (body[i].brush && !body[i].off) body[i].brush->meet(body[i], body[j], j, shape[(size_t)i], shape[(size_t)j]);
            if (body[j].brush && !body[j].off) body[j].brush->meet(body[j], body[i], i, shape[(size_t)j], shape[(size_t)i]);
        }
    for (int i = 0; i < n; ++i) {
        Brush* b = body[i].brush;
        if (!b) continue;
        // Feet that are catching a fall step where they have to: Knockdown has them.
        if (body[i].off && body[i].upright) b->m_foot[0] = b->m_foot[1] = Brush::Foot();
        else b->feet(*body[i].pose, dt, lengthXZ(body[i].vel));
        b->ease(body[i], dt);
        if (!b->m_awake) continue;
        b->trunk(*body[i].pose);
        have[(size_t)i] = 0;
    }
    for (int i = 0; i < n; ++i) {
        Brush* b = body[i].brush;
        if (!b) continue;
        const int on = b->m_want.on;
        if (on >= 0) look(on);
        if (b->m_awake) {
            b->arms(body[i], on >= 0 ? &body[on] : nullptr, on >= 0 ? &shape[(size_t)on] : nullptr, dt);
            have[(size_t)i] = 0;
        }
    }
    for (int i = 0; i < n; ++i) {
        Brush* b = body[i].brush;
        if (!b || body[i].off) continue;
        const BodyShape* by[6];
        int who[6];
        int m = 0;
        for (int j = 0; j < n && m < 6; ++j) {
            const Vec3 d = root(j) - root(i);
            if (j == i || d.x * d.x + d.z * d.z > 1.3f * 1.3f) continue;
            look(j);
            who[m] = j;
            by[m++] = &shape[(size_t)j];
        }
        if (!m) continue;
        look(i);
        for (int j = 0; j < m; ++j) b->feetClear(shape[(size_t)i], *by[j], flat(body[i].vel - body[who[j]].vel), dt);
        b->clear(*body[i].pose, by, m, dt);
        have[(size_t)i] = 0;
    }
}

} // namespace pm
