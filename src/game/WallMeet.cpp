#include "WallMeet.h"
#include "Objects.h"
#include <cmath>

namespace pm {

void WallMeet::Ease::step(float target, float w, float dt) {
    const float x = v - target, e = std::exp(-w * dt), k = dv + w * x;
    v = target + (x + k * dt) * e;
    dv = (dv - w * k * dt) * e;
}

void WallMeet::reset() {
    m_wall = Hit();
    m_square = m_corner = m_hands = false;
    m_roundWhat = nullptr;
    m_roundT = m_hold = 0.0f;
    m_palm = m_bow = m_fold = m_sink = m_fling = Ease();
    m_back = Back();
    m_came = m_blow = m_low = 0.0f;
    m_there = m_spent = false;
}

// ---------------------------------------------------------------------------
//  Looking
// ---------------------------------------------------------------------------
// The box grown by the body, and the ray of where he is going. Its corners are
// square where the collision's are round, which errs on the side of stepping wide.
void WallMeet::box(const Vec3& pos, const Vec3& dir, float reach, const Vec3& c, const Vec3& u,
                   float hu, float hv, float top, const void* what, Hit& best) const {
    const Vec3 v(-u.z, 0.0f, u.x);
    const Vec3 rel(pos.x - c.x, 0.0f, pos.z - c.z);
    const float grow = m_radius + 0.01f;
    const float p[2] = { dot(rel, u), dot(rel, v) }, d[2] = { dot(dir, u), dot(dir, v) };
    const float h[2] = { hu + grow, hv + grow };

    int face = -1;
    float t = 0.0f;
    const float out[2] = { std::fabs(p[0]) - h[0], std::fabs(p[1]) - h[1] };
    if (out[0] <= 0.0f && out[1] <= 0.0f) {
        // On it already. In a corner of the grown box the round skin may not
        // be: then he is passing it, and that is what he should be doing.
        const float cu = std::max(std::fabs(p[0]) - hu, 0.0f), cv = std::max(std::fabs(p[1]) - hv, 0.0f);
        if (cu > 0.0f && cv > 0.0f && cu * cu + cv * cv > grow * grow) return;
        face = out[0] > out[1] ? 0 : 1;
    } else {
        float t0 = -1.0e9f, t1 = 1.0e9f;
        for (int i = 0; i < 2; ++i) {
            if (std::fabs(d[i]) < 1.0e-5f) { if (out[i] > 0.0f) return; continue; }
            float a = (-h[i] - p[i]) / d[i], b = (h[i] - p[i]) / d[i];
            if (a > b) std::swap(a, b);
            if (a > t0) { t0 = a; face = i; }
            t1 = std::min(t1, b);
        }
        if (face < 0 || t0 > t1 || t0 < 0.0f) return;
        t = t0;
    }
    if (t > reach) return;
    const float s = signf(p[face]);
    if (d[face] * s >= -1.0e-3f) return;              // going away from it, or along
    if (best.ok && best.t <= t) return;

    const int o = 1 - face;
    const Vec3 axis[2] = { u, v };
    const float q = p[o] + d[o] * t;
    best.ok = true;
    best.t = t;
    best.n = axis[face] * s;
    best.along = axis[o];
    best.plus = h[o] - q;
    best.minus = h[o] + q;
    best.toFace = std::max(out[face], 0.0f);
    best.mid = c;
    best.half = h[o] - grow;
    best.top = top;
    best.what = what;
}

WallMeet::Hit WallMeet::first(const Vec3& pos, const Vec3& dir, float reach) const {
    Hit best;
    if (m_obs)
        for (size_t i = 0; i < m_obs->size(); ++i) {
            const Obstacle& o = (*m_obs)[i];
            if (!o.blocksBody()) continue;
            const float r = reach + m_radius + 0.1f;
            if (std::fabs(pos.x - o.center.x) > o.half.x + r || std::fabs(pos.z - o.center.z) > o.half.z + r) continue;
            const float top = o.center.y + o.half.y;
            if (pos.y >= top - 0.12f && 2.0f * o.half.y < Obstacle::kFloorMax) continue;       // he stands on it
            if (m_loose && m_loose->isMovableSlot((int)i) && m_loose->slotMass((int)i) < cfg.pushMass) continue;
            box(pos, dir, reach, o.center, Vec3(1, 0, 0), o.half.x, o.half.z, top - pos.y, &o, best);
        }
    if (m_cars)
        for (const VehicleSense& c : *m_cars) {
            if (c.rider == 0) continue;         // he is on it
            if (lengthXZ(c.bodyVel) > 1.0f || std::fabs(c.yawRate) > 0.3f) continue;     // that one is met, not walked round
            if (lengthXZ(pos - c.pos) > c.halfLength + c.halfWidth + m_radius + reach) continue;
            const Vec3 f = normalizeSafe(Vec3(c.fwd.x, 0.0f, c.fwd.z), Vec3(0, 0, 1));
            // kSkin of Crowd::meetCars
            box(pos, dir, reach, c.pos, f, c.halfLength + 0.04f, c.halfWidth + 0.04f, 1.0f, &c, best);
        }
    return best;
}

// ---------------------------------------------------------------------------
//  Steering
// ---------------------------------------------------------------------------
// The stick says something else by now, or nothing, and the speed he has still
// takes him there: that one is met with the arms like any other.
void WallMeet::carried(const CharacterState& cs) {
    if (cs.speed < cfg.palmsFrom) return;
    const Vec3 way = Vec3(cs.velocity.x, 0.0f, cs.velocity.z) * (1.0f / cs.speed);
    const Hit c = first(cs.pos, way, std::max(cfg.aheadMin, cs.speed * cfg.ahead));
    const float in = c.ok ? -dot(way, c.n) : 0.0f;
    if (in * cs.speed < cfg.palmsFrom) return;
    m_wall = c;
    m_square = in > 0.80f;
}

Vec3 WallMeet::steer(float dt, const Character& me, bool off, const Vec3& want, int& gait) {
    const bool wasSquare = m_square;
    m_wall = m_wall2 = Hit();
    m_square = false;
    m_roundT = std::max(0.0f, m_roundT - dt);
    const float mag = lengthXZ(want);
    if (off || !m_rig) { m_back = Back(); m_spent = m_there = false; m_came = 0.0f; }
    if (m_back.on) {
        // Any other way is his at once after a jog, and in a moment after a sprint.
        const bool other = mag >= 0.05f && dot(want, m_back.n) > -0.85f * mag;
        if (!other || m_back.t < m_back.held) {
            m_corner = false;
            gait = 0;
            return Vec3();
        }
        m_back.on = false;
    }
    if (!wasSquare) { m_came = 0.0f; m_there = false; }
    if (off || !m_rig) { m_corner = false; return want; }
    if (mag < 0.05f) { m_corner = m_spent = false; carried(me.state()); return want; }

    const CharacterState& cs = me.state();
    const Vec3 dir = Vec3(want.x, 0.0f, want.z) * (1.0f / mag);
    if (m_spent && dot(m_spentWant, dir) < 0.90f) m_spent = false;
    const float reach = std::max(m_spent ? 1.20f : cfg.aheadMin, cs.speed * cfg.ahead);
    const Hit a = first(cs.pos, dir, reach);
    if (!a.ok) { m_corner = m_spent = false; carried(cs); return want; }

    // Stands up to it: the facing stays, the legs only lean on it. Nobody runs
    // at the same wall twice for one push of the stick: the second time he walks.
    auto stand = [&](const Hit& at) {
        m_square = true;
        m_wall = at;
        if (m_spent && at.toFace > 0.12f) { gait = 0; return dir * 0.60f; }
        // The legs push no more once the hands are on it.
        const bool on = cs.speed > cfg.backFrom && at.toFace < cfg.armReach * m_height / 1.79f + cfg.standOff;
        if (at.toFace > 0.25f && !on) return want;
        gait = 0;
        return dir * 0.10f;
    };
    // Cornered, he stays cornered until the stick says something else.
    if (m_corner) {
        if (dot(m_cornerWant, dir) > 0.94f) return stand(a);
        m_corner = false;
    }

    float side = dot(dir, a.along);
    const float share = std::fabs(side);
    // Head on, the nearer edge; and once chosen it stays chosen.
    float pick = share > 0.20f ? signf(side) : (a.plus < a.minus ? 1.0f : -1.0f);
    if (m_roundWhat == a.what && m_roundT > 0.0f && share < 0.75f) pick = m_roundSide;
    const float room = pick > 0.0f ? a.plus : a.minus;

    Vec3 go;
    float pace = 1.0f;
    const bool round = room < cfg.roundStep * (m_roundWhat == a.what && m_roundT > 0.0f ? 1.3f : 1.0f) || share > 0.94f;
    if (round) {
        m_roundWhat = a.what; m_roundSide = pick; m_roundT = 0.35f;
        // At the edge, a hand's breadth clear of it.
        const Vec3 now = a.along * (pick * (room + 0.05f)) + dir * a.t;
        const Vec3 flat = now + a.n * std::max(0.02f, 0.06f - a.t);
        go = normalizeSafe(Vec3(flat.x, 0.0f, flat.z), a.along * pick);
        if (a.toFace < 0.02f) go = normalizeSafe(a.along * pick + a.n * 0.05f, go);
    } else {
        if (share < (wasSquare ? cfg.squareSin + 0.05f : cfg.squareSin)) return stand(a);
        // Along it: the closer, the more.
        const float close = smoothstep01(1.0f - saturate((a.t - 0.10f) / std::max(reach - 0.10f, 0.05f)) * 0.9f);
        const Vec3 along = a.along * signf(side) + a.n * clampf((cfg.standOff - a.toFace) * 3.0f, 0.0f, 0.25f);
        go = normalizeSafe(lerp(dir, along, close), along);
        pace = lerpf(1.0f, lerpf(0.60f, 1.0f, saturate((share - cfg.squareSin) / 0.40f)), close);
        m_wall = a;
    }

    // What does that run into?
    const Hit b = first(cs.pos, go, reach);
    if (b.ok && dot(b.n, dir) < -0.05f && b.what != a.what) {
        m_wall2 = b;
        // The other side of a pole that stands against a wall is still a way.
        const float bs = dot(go, b.along);
        const float bRoom = bs > 0.0f ? b.plus : b.minus;
        if (bRoom < cfg.roundStep && dot(b.along * signf(bs), dir) > 0.2f)
            return normalizeSafe(b.along * signf(bs) + b.n * 0.05f, go) * (mag * pace);
        if (b.t < 0.22f) {
            m_corner = true;
            m_cornerWant = dir;
            return stand(a);
        }
    }
    return go * (mag * pace);
}

void WallMeet::soften(float dt, Character& me) {
    if (m_back.on) { stepBack(dt, me); return; }
    if (m_square && m_wall.ok && m_there) { goBack(me); stepBack(dt, me); return; }
    for (const Hit* h : { &m_wall, &m_wall2 }) {
        if (!h->ok) continue;
        const Vec3 v = me.state().velocity;
        const float in = -dot(v, h->n);
        if (in <= 0.0f) continue;
        if (m_square && h == &m_wall) {
            m_came = std::max(m_came, in);
            const float gap = std::max(h->toFace - in * dt - cfg.standOff, 0.0f);
            const float reach = lerpf(cfg.armReach, cfg.legReach, lowness(h->top)) * m_height / 1.79f;
            float left = in;
            if (in * in <= 2.0f * cfg.armBrake * reach)
                left = std::max(std::min(in, std::sqrt(2.0f * cfg.armBrake * gap)), in - 2.0f * cfg.armBrake * dt);
            else if (gap < reach)
                left = in - cfg.armBrake * dt;          // more than they can hold: as much as they can
            // Legs that will not catch a real blow leave it to the wall.
            // What that is goes by the way the arms had and not by the frames in it.
            const float rest = std::sqrt(std::max(0.0f, sq(m_came) - 2.0f * cfg.armBrake * reach));
            if (rest >= KnockdownConfig().slamSpeed && Knockdown::unsteady(me)) {
                left = std::min(in, std::sqrt(std::max(sq(rest), sq(m_came) - 2.0f * cfg.armBrake * std::max(reach - gap, 0.0f))));
                me.setVelocity(v + h->n * (in - left));
                continue;
            }
            left = std::min(left, std::sqrt(2.0f * cfg.crush * gap));
            if (gap <= left * dt && m_came >= cfg.backFrom) {
                left = gap / dt;        // on the skin of it with the next frame, not in it
                m_there = true;
            }
            me.setVelocity(v + h->n * (in - left));
            continue;
        }
        // The arms work over the last of the way, whatever the frame rate: the
        // speed he may have where this frame ends, not where it began.
        const float gap = std::max(h->toFace - in * dt - cfg.standOff, 0.0f);
        const float most = std::sqrt(2.0f * cfg.armBrake * gap);
        const float shed = std::min(in - most, 2.0f * cfg.armBrake * dt);
        if (shed > 0.0f) me.setVelocity(v + h->n * shed);
    }
}

void WallMeet::goBack(Character& me) {
    const float how = saturate((m_came - cfg.backFrom) / (cfg.backFull - cfg.backFrom));
    m_back = Back();
    m_back.on = true;
    m_back.n = m_wall.n;
    m_back.how = how;
    m_back.way = lerpf(cfg.backStep[0], cfg.backStep[1], how) * m_height / 1.79f;
    m_back.time = lerpf(cfg.backTime[0], cfg.backTime[1], how);
    m_back.held = cfg.backHeld * saturate((how - 0.45f) / 0.55f);
    m_there = false;
    m_came = 0.0f;
    m_low = lowness(m_wall.top);
    m_blow = (0.12f + 0.38f * how) * lerpf(0.5f, 1.0f, m_low);     // it bows him as well as it bends the knees
    me.absorbLand(1.90f + 1.50f * how);
    m_flung ^= 1;
    // A jog is pushed off, a sprint is thrown off: the palms stay or they do not.
    if (m_hands) m_hold = m_back.time * lerpf(lerpf(0.80f, 0.12f, how), 0.50f, m_low);
    // What was above the thing goes on for a moment.
    m_fold.dv += lerpf(1.6f, 3.4f, how) * (1.0f - m_low);
}

// The way back over its time, 0..1: turned round in the first eighth, then slower
// and slower.
static float wayBack(float u) {
    const float c = 0.13f, a = c * 0.5f - c * c / 3.0f, all = a + 0.5f * sq(1.0f - c);
    u = saturate(u);
    return (u < c ? u * u / (2.0f * c) - u * u * u / (3.0f * c) : a + 0.5f * (sq(1.0f - c) - sq(1.0f - u))) / all;
}

void WallMeet::stepBack(float dt, Character& me) {
    Back& b = m_back;
    const Vec3 v = me.state().velocity;
    const float vn = dot(v, b.n);
    if (b.t > 0.0f) b.gone += vn * dt;
    // What the feet took of the last one they will take of the next.
    const float braked = clampf(b.set - vn, 0.0f, 2.0f * me.config.brake * dt);
    if (b.t >= b.time) {
        b.on = false;
        m_spent = true;
        m_spentWant = b.n * -1.0f;
        return;
    }
    b.t += dt;
    b.set = clampf((b.way * wayBack(b.t / b.time) - b.gone) / dt + braked, 0.0f, 3.0f * b.way / b.time);
    me.setVelocity(projectOnPlane(v, b.n) * std::exp(-12.0f * dt) + b.n * b.set);
}

void WallMeet::shoved(Character& me, Knockdown& fall, const Vec3& vel, const Vec3& push) {
    const float J = lengthXZ(push);
    if (J <= 0.05f) return;
    const Vec3 n = push * (1.0f / J);
    const float own = std::max(0.0f, -dot(vel, n));
    const float brought = std::max(0.0f, J - own);
    if (!fall.active()) {
        // The thing came at him, or he came at something as heavy as a wall.
        if (brought > 2.55f) fall.strike(me, n * brought, 0.55f);
        else if (J > 0.60f * own) { fall.slam(me, own, n); met(own, n); }
    }
    if (fall.active()) return;
    // His own speed can be taken from him, not turned round.
    const float in = std::max(0.0f, -dot(me.state().velocity, n));
    me.addImpulse(n * std::min(J, in + brought));
}

void WallMeet::met(float into, const Vec3& n) {
    if (!(into > 0.6f)) return;
    m_bow.dv = std::max(m_bow.dv, std::min(into, 6.0f) * 0.55f);
    if (m_wall.ok && dot(m_wall.n, n) > 0.7f && m_hands) m_hold = cfg.palmsHold;
}

// ---------------------------------------------------------------------------
//  What it looks like
// ---------------------------------------------------------------------------
int WallMeet::faces(const Vec3& pos, Face* out, int most) const {
    int n = 0;
    if (!m_obs) return 0;
    const float reach = m_radius + 0.45f;
    for (const Obstacle& o : *m_obs) {
        if (!o.blocksBody()) continue;
        const Vec3 d(pos.x - o.center.x, 0.0f, pos.z - o.center.z);
        const float ox = std::fabs(d.x) - o.half.x, oz = std::fabs(d.z) - o.half.z;
        if (ox > reach || oz > reach || std::max(ox, oz) < 0.0f) continue;
        Face f;
        const bool x = ox > oz;
        f.n = x ? Vec3(signf(d.x), 0, 0) : Vec3(0, 0, signf(d.z));
        f.along = x ? Vec3(0, 0, 1) : Vec3(1, 0, 0);
        f.d = dot(o.center, f.n) + (x ? o.half.x : o.half.z);
        f.mid = dot(o.center, f.along);
        f.half = x ? o.half.z : o.half.x;
        f.top = o.center.y + o.half.y;
        out[n++] = f;
        if (n == most) break;
    }
    return n;
}

// The turn of each bone that takes the arm there, on top of the roll it has: no
// elbow flips, whatever way the arm was solved.
void WallMeet::reachTo(Pose& pose, int side, const Vec3& to, const Vec3& bend) const {
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    const size_t ua = (size_t)rig.upperarm[side], la = (size_t)rig.lowerarm[side], ha = (size_t)rig.hand[side];
    const float L1 = sk.boneLength(rig.lowerarm[side]), L2 = sk.boneLength(rig.hand[side]);
    const Vec3 sh = pose.worldPos[ua], el = pose.worldPos[la], wr = pose.worldPos[ha];
    const Quat hand = pose.worldRot[ha];
    const Vec3 u = normalizeSafe(to - sh, normalizeSafe(wr - sh, Vec3(0, -1, 0)));
    const float dist = clampf(length(to - sh), ikMinReach(L1, L2), (L1 + L2) * 0.995f);
    const float ca = clampf((L1 * L1 + dist * dist - L2 * L2) / (2.0f * L1 * dist), -1.0f, 1.0f);
    const Vec3 v = normalizeSafe(projectOnPlane(bend, u), normalizeSafe(projectOnPlane(Vec3(0, -1, 0), u), Vec3(0, 0, -1)));
    const Vec3 mid = sh + u * (L1 * ca) + v * (L1 * std::sqrt(std::max(0.0f, 1.0f - ca * ca)));
    const Vec3 end = sh + u * dist;
    const Quat pa = pose.worldRot[(size_t)sk.bones[ua].parent];
    const Quat wa = normalize(fromTo(normalizeSafe(el - sh, u), normalizeSafe(mid - sh, u)) * pose.worldRot[ua]);
    const Quat wb = normalize(fromTo(normalizeSafe(wr - el, u), normalizeSafe(end - mid, u)) * pose.worldRot[la]);
    pose.localRot[ua] = conjugate(pa) * wa;
    pose.localRot[la] = conjugate(wa) * wb;
    pose.localRot[ha] = conjugate(wb) * hand;
    pose.computeWorld(sk);
}

// A swinging hand does not go into the stone beside him: the wrist is brought
// out by as much as the deepest of hand and elbow is in, and no more.
void WallMeet::keepArms(const Vec3& pos, Pose& pose, bool busyLeft, bool busyRight) const {
    Face f[4];
    const int n = faces(pos, f, 4);
    if (!n) return;
    const HumanRig& rig = *m_rig;
    const float clear = 0.030f * rig.armScale;
    for (int i = 0; i < 2; ++i) {
        if (i ? busyRight : busyLeft) continue;
        const int ua = rig.upperarm[i], la = rig.lowerarm[i], ha = rig.hand[i];
        for (int pass = 0; pass < 2; ++pass)
            for (int j = 0; j < n; ++j) {
                float in = 0.0f;
                for (int b : { la, ha, rig.handEnd[i] }) {
                    const Vec3& p = pose.worldPos[(size_t)b];
                    if (p.y > f[j].top || std::fabs(dot(p, f[j].along) - f[j].mid) > f[j].half) continue;
                    // An elbow is moved by about half of what the wrist is.
                    in = std::max(in, (f[j].d + clear - dot(p, f[j].n)) * (b == la ? 1.8f : 1.0f));
                }
                if (in < 0.0005f) continue;
                const Vec3 sh = pose.worldPos[(size_t)ua], el = pose.worldPos[(size_t)la], wr = pose.worldPos[(size_t)ha];
                const Vec3 axis = normalizeSafe(wr - sh, Vec3(0, -1, 0));
                const Vec3 bend = projectOnPlane(el - sh, axis) + f[j].n * std::min(in, 0.25f);
                const Vec3 to = wr + f[j].n * std::min(in, 0.40f), u = normalizeSafe(to - sh, axis);
                reachTo(pose, i, to, normalizeSafe(projectOnPlane(bend, u), projectOnPlane(f[j].n, u)));
            }
    }
}

// The trunk goes over by `bow` and the hips come down by `sink`, the feet staying
// where the gait has them.
void WallMeet::fold(Pose& pose, float bow, float sink) const {
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    Vec3 ankle[2];
    Quat sole[2];
    for (int i = 0; i < 2; ++i) {
        ankle[i] = pose.worldPos[(size_t)rig.foot[i]];
        sole[i] = pose.worldRot[(size_t)rig.foot[i]];
    }
    const auto turn = [&](int b, float a) { pose.localRot[(size_t)b] = pose.localRot[(size_t)b] * Quat::rotX(a); };
    turn(rig.pelvis, bow * 0.26f);
    turn(rig.spine1, bow * 0.30f);
    turn(rig.spine2, bow * 0.28f);
    turn(rig.chest,  bow * 0.16f);
    turn(rig.neck,   bow * -0.30f);
    turn(rig.head,   bow * -0.25f);
    // Whoever folds sits back, or he would be on his nose.
    const Vec3 back = rotate(Quat::rotY(quatYawOf(pose.worldRot[(size_t)rig.pelvis])), Vec3(0, 0, -1));
    const Vec3 shift = Vec3(0, -sink, 0) + back * (std::max(bow, 0.0f) * 0.10f * rig.trunkScale);
    const int parent = sk.bones[(size_t)rig.pelvis].parent;
    pose.localPos[(size_t)rig.pelvis] += rotate(conjugate(pose.worldRot[(size_t)parent]), shift);
    pose.computeWorld(sk);
    for (int i = 0; i < 2; ++i) {
        const Vec3 hip = pose.worldPos[(size_t)rig.thigh[i]];
        const Vec3 knee = pose.worldPos[(size_t)rig.calf[i]];
        const Vec3 pole = normalizeSafe(projectOnPlane(knee - hip, normalizeSafe(ankle[i] - hip, Vec3(0, -1, 0))) - back * 0.05f, -back);
        solveTwoBoneIK(pose, sk, rig.thigh[i], rig.calf[i], ankle[i], pole,
                       sk.boneLength(rig.calf[i]), sk.boneLength(rig.foot[i]), 1.0f);
        pose.localRot[(size_t)rig.foot[i]] = conjugate(pose.worldRot[(size_t)rig.calf[i]]) * sole[i];
    }
    pose.computeWorld(sk);
}

void WallMeet::layer(float dt, const CharacterState& cs, Pose& pose, bool off, bool busyLeft, bool busyRight) {
    if (!m_rig || pose.worldPos.empty()) return;
    if (off) { m_palm = m_bow = m_fold = m_sink = m_fling = Ease(); m_hands = false; m_hold = m_low = 0.0f; return; }
    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    const Vec3 fwd(std::sin(cs.yaw), 0.0f, std::cos(cs.yaw));

    // ---- are they needed ----
    m_hold = std::max(0.0f, m_hold - dt);
    if (m_wall.ok && m_square) {
        const float in = -dot(cs.velocity, m_wall.n), facing = -dot(fwd, m_wall.n);
        if (!m_hands && facing > 0.75f && in > cfg.palmsFrom && m_wall.toFace < std::max(in * cfg.palmsTime, 0.30f)) {
            m_hands = true;
            m_hold = cfg.palmsHold + cfg.palmsTime;
        }
        if (m_hands) {
            m_palmN = m_wall.n;
            m_palmD = dot(cs.pos, m_wall.n) - m_wall.toFace - m_radius;
            m_palmTop = cs.pos.y + m_wall.top;
            m_low = lowness(m_wall.top);
        }
    }
    if (m_hold <= 0.0f || -dot(fwd, m_palmN) < 0.35f) m_hands = false;
    m_palm.step(m_hands ? 1.0f : 0.0f, m_hands ? 24.0f : lerpf(11.0f, 20.0f, m_back.on ? m_back.how * (1.0f - m_low) : 0.0f), dt);
    m_bow.step(0.0f, 13.0f, dt);
    // Over a low thing the trunk goes on, up to where the hands find its top; off
    // a high one it is thrown back, the knees take it and the arms are anywhere.
    const float fast = m_back.on ? m_back.how : saturate((m_came - cfg.backFrom) / (cfg.backFull - cfg.backFrom));
    const float early = m_back.on ? 1.0f - smoothstep01((m_back.t / m_back.time - 0.45f) / 0.50f) : 0.0f;
    const bool  over = m_low > 0.0f && m_hands && (m_wall.ok || m_back.on);
    m_fold.step(over ? std::sqrt(m_low) * lerpf(0.55f, 1.00f, fast) : -0.95f * m_back.how * early * (1.0f - m_low), over ? 17.0f : m_back.on ? 20.0f : 11.0f, dt);
    m_sink.step(over ? m_low * lerpf(0.07f, 0.13f, fast) : 0.105f * m_back.how * early, over ? 17.0f : 12.0f, dt);
    m_fling.step(saturate((m_back.how - 0.35f) / 0.5f) * early * (1.0f - m_low), m_back.on ? 18.0f : 8.0f, dt);

    // ---- the trunk gives ----
    const float bow = clampf(m_bow.v, 0.0f, 0.16f);
    if (bow > 0.002f) {
        pose.localRot[(size_t)rig.spine1] = pose.localRot[(size_t)rig.spine1] * Quat::rotX(bow * 0.5f);
        pose.localRot[(size_t)rig.spine2] = pose.localRot[(size_t)rig.spine2] * Quat::rotX(bow * 0.5f);
        pose.localRot[(size_t)rig.neck]   = pose.localRot[(size_t)rig.neck] * Quat::rotX(-bow * 0.8f);
        pose.computeWorld(sk);
    }

    if (std::fabs(m_fold.v) > 0.004f || m_sink.v > 0.002f)
        fold(pose, clampf(m_fold.v, -0.95f, 1.10f), std::max(m_sink.v, 0.0f) * rig.legScale);

    // ---- thrown off it, the arms look for the balance ----
    if (m_fling.v > 0.01f) {
        for (int i = 0; i < 2; ++i) {
            if (i ? busyRight : busyLeft) continue;
            const float s = i ? 1.0f : -1.0f, more = i == m_flung ? 1.0f : 0.0f, w = 0.85f * saturate(m_fling.v);
            const size_t ua = (size_t)rig.upperarm[i], la = (size_t)rig.lowerarm[i];
            pose.localRot[ua] = slerp(pose.localRot[ua], Quat::rotX(-0.60f - 0.40f * more) * Quat::rotZ(s * (0.55f + 0.30f * more)), w);
            pose.localRot[la] = slerp(pose.localRot[la], Quat::rotX(-0.95f + 0.25f * more), w);
        }
        pose.computeWorld(sk);
    }

    // ---- the palms ----
    // Turning away he takes them with him.
    const float w = smoothstep01(m_palm.v) * saturate((-dot(fwd, m_palmN) - 0.25f) * 2.5f);
    if (w < 0.004f) { keepArms(cs.pos, pose, busyLeft, busyRight); return; }
    const float k = rig.armScale;
    const Quat Q = Quat::rotY(quatYawOf(pose.worldRot[(size_t)rig.chest]));
    for (int i = 0; i < 2; ++i) {
        if (i ? busyRight : busyLeft) continue;
        const float s = i ? 1.0f : -1.0f;
        const size_t ua = (size_t)rig.upperarm[i], la = (size_t)rig.lowerarm[i], ha = (size_t)rig.hand[i];
        const float L1 = sk.boneLength(rig.lowerarm[i]), L2 = sk.boneLength(rig.hand[i]);
        const Vec3 sh = pose.worldPos[ua];
        // On the plane of the wall, before the shoulder and a little under it; or
        // on top of what ends below the chest, a hand's breadth in from the edge.
        const bool top = m_palmTop < cs.pos.y + 0.60f * m_height;
        const Vec3 face = top ? Vec3(0, 1, 0) : m_palmN;
        Vec3 seat = sh + rotate(Q, Vec3(s * 0.05f, 0.0f, 0.0f)) * k;
        seat.y = top ? m_palmTop + 0.025f * k : std::min(sh.y - 0.10f * k, m_palmTop - 0.05f);
        seat = seat - m_palmN * (dot(seat, m_palmN) - m_palmD - (top ? -0.09f : 0.025f) * k);
        // A straight arm that starts to give throws its elbow out at once: the
        // hand comes to its place as the arm bends, the last of it softly.
        const float far = length(seat - sh), most = 0.96f * (L1 + L2), soft = 0.20f * (L1 + L2);
        if (far > most - soft)
            seat = sh + (seat - sh) * ((far >= most + soft ? most : most - sq(most + soft - far) / (4.0f * soft)) / far);
        const Vec3 fingers = normalizeSafe(projectOnPlane((top ? m_palmN * -1.0f : Vec3(0, 1, 0)) + rotate(Q, Vec3(-s * 0.25f, 0, 0)), face), Vec3(0, 1, 0));
        const Vec3 wrist = seat - fingers * (0.062f * k);
        // The wrist goes there by the straight way, whatever the arm was doing.
        const Vec3 wr = pose.worldPos[ha], axis = normalizeSafe(wr - sh, Vec3(0, -1, 0));
        const Vec3 has = normalizeSafe(projectOnPlane(pose.worldPos[la] - sh, axis), rotate(Q, Vec3(0, -0.3f, -1.0f)));
        reachTo(pose, i, lerp(wr, wrist, w), lerp(has, normalize(rotate(Q, Vec3(s * 0.70f, -0.75f, -0.10f))), w));
        const Vec3 by = -fingers, bx = normalizeSafe(projectOnPlane(face * s, by), rotate(Q, Vec3(1, 0, 0)));
        pose.localRot[ha] = slerp(pose.localRot[ha], conjugate(pose.worldRot[la]) * quatFromBasis(bx, by, cross(bx, by)), w);
        pose.computeWorld(sk);
    }
    keepArms(cs.pos, pose, busyLeft, busyRight);
}

} // namespace pm
