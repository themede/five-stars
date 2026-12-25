// See Fist.h.
#include "Fist.h"
#include "../body/HitReact.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {

// The fist is the far end of the hand's capsule. It lies this far short of the
// hand's last bone, which is what Melee steers.
constexpr float kTip      = 0.038f;
constexpr float kFistBall = 0.038f;
constexpr float kMinHit   = 1.8f;       // m/s: slower than this is a hand laid on
constexpr float kNear     = 1.70f;      // m between feet: nobody's arm is longer
constexpr int   kMaxMen   = 24;
const Vec3      kFoldSkin(2.0f, 0.50f, 0.92f);

inline Vec3 fwdOf(float yaw) { return Vec3(std::sin(yaw), 0.0f, std::cos(yaw)); }
inline Vec3 rightOf(const Vec3& f) { return Vec3(f.z, 0.0f, -f.x); }
inline float ballOf(const HumanRig& r) { return kFistBall * r.scale; }
inline Vec3 tipOf(const HumanRig& r, const Pose& p, int h) { return p.worldPos[(size_t)r.handEnd[h]]; }
inline Part handOf(int h) { return sided(Part::HandL, h); }

// The arm folds until the ball of the fist is at `centre`. The hand turns with
// the forearm, so where its last bone has to be is found by looking again.
void putBall(FistMan& m, int h, const Vec3& centre) {
    for (int k = 0; k < 3; ++k) {
        BodyShape s;
        shapeFromPose(*m.rig, *m.pose, s);
        const Vec3 off = centre - s.at(handOf(h)).b;
        if (lengthSq(off) < 1.0e-8f) return;
        m.fists->placeFist(*m.pose, h, tipOf(*m.rig, *m.pose, h) + off);
    }
}

// The middle of what a fist is thrown at, inside the body.
Vec3 heart(const BodyShape& s, Part p) {
    const TouchCap& c = s.at(p);
    return lerp(c.a, c.b, p == Part::Head ? 0.35f : 0.5f);      // the trunk's lie across
}

// Where the centre of the fist is when it touches, coming from `S`.
Vec3 placeOn(const BodyShape& foe, Part p, PunchKind kind, int hand, const Vec3& S, float ball, Vec3& way) {
    const Vec3 c = heart(foe, p);
    const Vec3 to = normalizeSafe(c - S, Vec3(0, 0, 1));
    Vec3 out = to * -1.0f;
    way = to;
    if (kind == PunchKind::Hook) {
        const Vec3 flat = normalizeSafe(Vec3(to.x, 0.0f, to.z), Vec3(0, 0, 1));
        const Vec3 side = rightOf(flat) * (hand ? 1.0f : -1.0f);
        out = normalize(side * 0.78f - flat * 0.62f);
        way = normalize(side * -0.85f + flat * 0.50f);
    }
    // In from outside until this part is met: a chest is wider than it is deep.
    const TouchCap& q = foe.at(p);
    const Vec3 ab = q.b - q.a;
    float s = 0.6f;
    for (int i = 0; i < 12; ++i) {
        const Vec3 x = c + out * s;
        const float t = saturate(dot(x - q.a, ab) / std::max(dot(ab, ab), 1.0e-6f));
        const float gap = length(x - (q.a + ab * t)) - q.r - ball;
        if (gap < 0.0005f) break;
        s -= gap;
    }
    return c + out * s;
}

bool isArm(Part p) { return p >= Part::UpperArmL && p <= Part::HandR; }

const Part kAims[3] = { Part::Head, Part::Chest, Part::Belly };

const float kWeight[3][3] = { { 0.55f, 0.30f, 0.15f },
                              { 0.50f, 0.30f, 0.20f },
                              { 0.65f, 0.00f, 0.35f } };        // the arm hangs over the ribs

bool choose(FistState& st, const Melee& me, const HumanRig& rig, const Pose& pose,
            const BodyShape& foe, PunchKind kind, int hand, const Vec3* look, Part& part) {
    const Vec3 S = pose.worldPos[(size_t)rig.upperarm[hand]];
    float w[3], sum = 0.0f;
    for (int i = 0; i < 3; ++i) {
        Vec3 way;
        const Vec3 P = placeOn(foe, kAims[i], kind, hand, S, ballOf(rig), way);
        w[i] = me.canReach(hand, kind, pose, P + way * (kTip * rig.scale)) ? kWeight[(int)kind][i] : 0.0f;
        if (look && w[i] > 0.0f) {
            const Vec3 d = normalizeSafe(P - S, *look);
            w[i] = std::exp(-sq((d.y - look->y) / 0.10f)) + 1.0e-6f;
        }
        sum += w[i];
    }
    if (sum <= 0.0f) return false;
    if (!look && st.planned)
        for (int i = 0; i < 3; ++i)
            if (kAims[i] == st.want && w[i] > 0.0f) { part = st.want; return true; }
    if (look) {
        part = kAims[std::max_element(w, w + 3) - w];
        return true;
    }
    float r = st.rnd() * sum;
    int i = 0;
    while (i < 2 && r >= w[i]) r -= w[i++];
    while (w[i] <= 0.0f) i = (i + 2) % 3;
    part = kAims[i];
    return true;
}

} // namespace

float FistState::rnd() {
    rng = rng * 1664525u + 1013904223u;
    return (float)((rng >> 8) & 0xFFFFFF) / 16777216.0f;
}

BodyShape shapeAt(const HumanRig& rig, const Pose& pose, const Vec3& pos) {
    BodyShape s;
    shapeFromPose(rig, pose, s);
    const Vec3 r = pose.worldPos[(size_t)rig.root];
    const Vec3 d(pos.x - r.x, 0.0f, pos.z - r.z);
    for (TouchCap& c : s.cap) { c.a = c.a + d; c.b = c.b + d; }
    s.lo = s.lo + d;
    s.hi = s.hi + d;
    return s;
}

// ---------------------------------------------------------------------------
FistStance fistStance(FistState& st, const Melee& me, const HumanRig& rig, const Vec3& pos,
                      const BodyShape& foe, float heavy, float dt) {
    st.planAge += dt;
    if (!st.planned) {
        st.planned = true;
        st.planAge = 0.0f;
        const float r = st.rnd();
        st.plan = r >= heavy ? PunchKind::Jab : r < heavy * 0.5f ? PunchKind::Hook : PunchKind::Cross;
        const float* w = kWeight[(int)st.plan];
        const float q = st.rnd();
        st.want = kAims[q < w[0] ? 0 : q < w[0] + w[1] ? 1 : 2];
    } else if (st.planAge > 1.6f && st.plan == PunchKind::Hook && !me.busy()) {
        st.plan = PunchKind::Cross;     // they will not let one get that close
        st.planAge = 0.0f;
    }

    FistStance out;
    // From the shoulder line over the feet: the shoulders themselves turn with
    // every punch and would send the feet to and fro.
    const Vec3 c = heart(foe, Part::Chest);
    const Vec3 flat = normalizeSafe(Vec3(c.x - pos.x, 0.0f, c.z - pos.z), Vec3(0, 0, 1));
    const float y = pos.y + rig.skel.bindWorldPos[(size_t)rig.upperarm[0]].y;
    const float half = std::fabs(rig.skel.bindWorldPos[(size_t)rig.upperarm[0]].x);
    const int hand = me.nextHand();
    const Vec3 S = Vec3(pos.x, y, pos.z) + rightOf(flat) * (hand ? half : -half);
    float gap = 1.0e9f;
    // Close enough for the place that is wanted; after a while whatever is
    // nearest will do, a short one never reaches the head of a tall one.
    for (Part p : kAims) {
        if (st.planAge < 0.9f && p != st.want) continue;
        Vec3 way;
        gap = std::min(gap, length(placeOn(foe, p, st.plan, hand, S, ballOf(rig), way) - S));
    }
    const float reach = me.reachOf(st.plan) - kTip * rig.scale;
    out.gap = gap;
    const float hi = reach * 0.93f, lo = reach * 0.66f;
    if (gap > hi)      out.along = clampf((gap - hi) / 0.10f, 0.25f, 1.0f);
    else if (gap < lo) out.along = -clampf((lo - gap) / 0.10f, 0.25f, 1.0f);
    out.ready = gap <= hi + 0.01f;
    // Never chest to chest, whatever is out of reach from there.
    const float apart = length(Vec3(c.x - pos.x, 0.0f, c.z - pos.z)), least = 0.50f * rig.scale;
    if (apart < least + 0.06f) {
        if (out.along > 0.0f) { out.along = 0.0f; st.planAge = std::max(st.planAge, 0.9f); }
        if (apart < least) out.along = -clampf((least - apart) / 0.10f, 0.25f, 1.0f);
    }
    return out;
}

// ---------------------------------------------------------------------------
bool fistThrow(FistState& st, Melee& me, const HumanRig& rig, const Pose& pose, float yaw,
               const BodyShape& foe, bool force, const Vec3* look) {
    (void)yaw;
    const int hand = me.nextHand();
    const PunchKind tries[4] = { st.plan, PunchKind::Hook, PunchKind::Cross, PunchKind::Jab };
    // A light one is not turned into a heavy one because it would reach.
    for (int i = 0; i < 4; ++i) {
        if (i > 0 && (int)tries[i] >= (int)st.plan) continue;
        Part part;
        if (!choose(st, me, rig, pose, foe, tries[i], hand, look, part)) continue;
        if (!me.punch(hand, tries[i])) return false;
        st.part = part;
        st.aiming = true;
        st.tell = st.rnd();
        st.spot = placeOn(foe, part, tries[i], hand, pose.worldPos[(size_t)rig.upperarm[hand]], ballOf(rig), st.way);
        st.planned = false;
        me.aimAt(st.spot + st.way * (kTip * rig.scale));
        return true;
    }
    if (!force) return false;
    // Too far. Thrown all the same, and it will miss.
    const PunchKind k = st.plan == PunchKind::Hook ? PunchKind::Cross : st.plan;
    if (!me.punch(hand, k)) return false;
    st.part = Part::Chest;
    st.aiming = true;
    st.tell = st.rnd();
    st.spot = placeOn(foe, st.part, k, hand, pose.worldPos[(size_t)rig.upperarm[hand]], ballOf(rig), st.way);
    st.planned = false;
    me.aimAt(st.spot + st.way * (kTip * rig.scale));
    return true;
}

void fistAim(FistState& st, Melee& me, const HumanRig& rig, const Pose& pose, float yaw,
             const BodyShape& foe, float dt) {
    (void)yaw;
    if (!me.busy() || !st.aiming) {
        st.aiming = false;
        me.clearAim();
        return;
    }
    const int hand = me.swingHand();
    if (hand < 0) return;               // coming home: the place stays where it was
    Vec3 way;
    const Vec3 P = placeOn(foe, st.part, me.kindOf(hand), hand,
                           pose.worldPos[(size_t)rig.upperarm[hand]], ballOf(rig), way);
    // The eye keeps up with the other person until the arm has gone.
    const float most = (me.phase(hand) == ArmPhase::Strike ? 3.0f : 9.0f) * dt;
    const Vec3 d = P - st.spot;
    const float len = length(d);
    st.spot = len > most ? st.spot + d * (most / len) : P;
    st.way = way;
    me.aimAt(st.spot + st.way * (kTip * rig.scale));
}

// ---------------------------------------------------------------------------
void fistGuard(Melee& me, const HumanRig& rig, const Pose& pose, float yaw,
               const FistState& attacker, const Melee& attackerFists, float skill) {
    if (!attacker.aiming || attackerFists.swingHand() < 0) return;
    if (attacker.tell >= skill) return;
    if (me.guardWeight() < 0.15f) return;
    const Vec3 f = fwdOf(yaw), r = rightOf(f);
    if (dot(attacker.way, f) > -0.05f && std::fabs(dot(attacker.way, r)) < 0.6f) return;   // from behind
    const float k = rig.scale;
    // A hand's breadth in front of the place, on the side the fist is really
    // coming from: a hook changes its mind about that on the way.
    const Vec3 come = attacker.seen ? normalizeSafe(attacker.fist[attackerFists.swingHand()] - attacker.spot, attacker.way * -1.0f)
                                    : attacker.way * -1.0f;
    const Vec3 meet = attacker.spot + come * (0.095f * k);
    const Vec3 mid = (pose.worldPos[(size_t)rig.upperarm[0]] + pose.worldPos[(size_t)rig.upperarm[1]]) * 0.5f;
    const float lat = dot(meet - mid, r);
    int hand = lat >= 0.0f ? 1 : 0;
    if (me.phase(hand) != ArmPhase::Idle) hand = 1 - hand;
    if (me.phase(hand) != ArmPhase::Idle) return;
    // At chest height the forearm stands behind the wrist and takes it; higher
    // and lower there is only the hand.
    const float h = (meet.y - pose.worldPos[(size_t)rig.upperarm[hand]].y) / k;
    me.setBlock(hand, meet + Vec3(0, (0.05f + 0.06f * saturate(1.0f - std::fabs(h + 0.05f) / 0.12f)) * k, 0));
}

// ---------------------------------------------------------------------------
void fistClench(const HumanRig& meshRig, const Melee& fists, std::vector<Mat4>& palette) {
    for (int h = 0; h < 2; ++h) {
        const float w = fists.clenched(h);
        const size_t b = (size_t)meshRig.hand[h];
        if (w < 0.004f || b >= palette.size()) continue;
        // The palm faces across the body in the bind pose: x is its thickness,
        // y goes to the fingertips, z is its width.
        const Vec3 at = meshRig.skel.bindWorldPos[b];
        palette[b] = matTranslate(at * -1.0f) *
                     matScale(lerp(Vec3(1, 1, 1), kFoldSkin, w)) * matTranslate(at) * palette[b];
    }
}

Melee::Strike FistHit::strike() const {
    Melee::Strike s;
    s.live = true;
    s.hand = hand;
    s.kind = kind;
    s.pos = point;
    s.from = point - dir * 0.05f;
    s.dir = dir;
    s.speed = speed;
    s.impulse = impulse;
    s.height = point.y;
    return s;
}

int fistMeet(FistMan* men, int n, float dt, FistHit* out, int max) {
    n = std::min(n, kMaxMen);
    BodyShape shape[kMaxMen];
    bool have[kMaxMen] = {};
    int struck[kMaxMen][2] = {};        // whose hand has just landed on this arm: 1 + man * 2 + hand
    const auto shapeOf = [&](int j) -> const BodyShape& {
        if (!have[j]) { shapeFromPose(*men[j].rig, *men[j].pose, shape[j]); have[j] = true; }
        return shape[j];
    };
    const auto near = [&](int i, int j) {
        return i != j && lengthXZ(men[i].pos - men[j].pos) < (men[j].down ? kNear + 0.6f : kNear);
    };

    int hits = 0;
    for (int i = 0; i < n; ++i) {
        FistMan& m = men[i];
        if (!m.fists || !m.state || m.down) continue;
        for (int h = 0; h < 2; ++h) {
            if (!m.fists->swinging(h)) continue;
            const float ball = shapeOf(i).at(handOf(h)).r;
            const Vec3 to = shapeOf(i).at(handOf(h)).b;
            Vec3 from = m.state->seen ? m.state->fist[h] : to;
            if (length(to - from) > 0.9f) from = to;        // moved by somebody else

            int who = -1;
            float bestT = 2.0f;
            TouchContact at;
            Vec3 start = from;
            for (int j = 0; j < n; ++j) {
                if (!near(i, j)) continue;
                // As the one who may be hit sees it: their own step of this
                // frame is taken out.
                Vec3 f = from;
                if (men[j].state && men[j].state->seen) {
                    const Vec3 d = men[j].pos - men[j].state->pos;
                    if (length(d) < 0.5f) f = f + d;
                }
                float t;
                TouchContact c;
                if (!sweepBall(shapeOf(j), f, to, ball, t, c) || t >= bestT) continue;
                bestT = t; who = j; at = c; start = f;
            }
            if (who < 0) continue;

            const Vec3 path = to - start;
            const float speed = length(path) / std::max(dt, 1.0e-4f);
            const Vec3 dir = normalizeSafe(path, m.state->way);
            // On the skin and a little into it, whatever else is there.
            Vec3 c = start + path * bestT;
            c = c - at.normal * (kFistPress + std::min(at.depth, 0.0f));
            for (int k = 0; k < 4; ++k) {
                const TouchContact q = touchBall(shapeOf(who), c, ball);
                if (q.depth <= kFistPress + 0.003f) break;
                c = c + q.normal * (q.depth - kFistPress);
            }
            putBall(m, h, c);
            have[i] = false;

            // A guard gives a little: two hands meet side on as often as not, and
            // the one that is hit is the one that is moved. The fist follows.
            FistMan& w = men[who];
            bool slid = false;
            if (isArm(at.b) && w.fists && w.fists->guardWeight() > 0.05f) {
                const int g = sideOf(at.b) > 0 ? 1 : 0;
                for (int k = 0; k < 8; ++k) {
                    const TouchCap cap = shapeOf(who).at(handOf(g));
                    TouchContact worst;
                    worst.depth = -1.0f;
                    for (float t : { 1.0f, 0.5f, 0.0f }) {
                        const TouchContact q = touchBall(shapeOf(i), lerp(cap.a, cap.b, t), cap.r);
                        if (q.depth > worst.depth) worst = q;
                    }
                    if (worst.depth <= kFistPress + 0.003f) break;
                    putBall(w, g, shapeOf(who).at(handOf(g)).b + worst.normal * (worst.depth - kFistPress));
                    have[who] = false;
                    // From where the blow came, on to whatever is there now.
                    float t;
                    TouchContact q;
                    const Vec3 on = c + dir * 0.12f;
                    Vec3 back = c - dir * std::min(0.10f, length(c - start));
                    if (touchBall(shapeOf(who), back, ball).depth >= 0.0f) back = start;
                    if (!sweepBall(shapeOf(who), back, on, ball, t, q)) { slid = true; break; }
                    c = lerp(back, on, t) - q.normal * (kFistPress + std::min(q.depth, 0.0f));
                    at = q;
                    putBall(m, h, c);
                    have[i] = false;
                    if (!isArm(q.b)) break;
                }
            }
            if (slid) continue;

            // Sliding along a sleeve on the way past is not a blow.
            const float into = -dot(dir, at.normal);
            if (speed < kMinHit || into < 0.10f) continue;

            const PunchKind kind = m.fists->kindOf(h);
            m.fists->land(h, tipOf(*m.rig, *m.pose, h), dir);
            FistMan& v = men[who];
            FistHit hit;
            hit.by = m.id;        hit.who = v.id;
            hit.byIndex = i;      hit.whoIndex = who;
            hit.hand = h;         hit.kind = kind;
            hit.part = at.b;
            hit.point = c - at.normal * ball;
            hit.normal = at.normal;
            hit.dir = dir;
            hit.speed = speed;
            hit.impulse = m.fists->impulseAt(kind, speed);
            hit.height = std::max(hit.point.y - v.pos.y, 0.05f);
            if (isArm(at.b)) struck[who][sideOf(at.b) > 0 ? 1 : 0] = 1 + i * 2 + h;
            hit.guarded = v.fists && !v.down && isArm(at.b) && v.fists->guarding();
            if (v.react) {
                BodyEvent e;
                e.kind = BodyEventKind::Punch;
                e.part = hit.part;
                e.point = hit.point;
                e.impulse = dir * (hit.impulse * (hit.guarded ? v.fists->cfg.guardLet : 1.0f));
                v.react->hit(*v.pose, e);
            }
            if (hits < max) out[hits++] = hit;
        }
    }

    // Every hand that is up stays out of everybody: the one that has landed,
    // the one going home, the guard in a clinch.
    // Again while anybody still moves, because the one moved second may have
    // moved into the first.
    bool moved = false;
    for (int turn = 0; turn < 10 * n; ++turn) {
        const int i = turn % n;
        if (i == 0) {
            if (turn > 0 && !moved) break;
            moved = false;
        }
        FistMan& m = men[i];
        if (!m.state) continue;
        if (m.fists && !m.down && (m.fists->busy() || m.fists->guardWeight() > 0.05f)) {
            for (int h = 0; h < 2; ++h) {
                if (struck[i][h] && turn < n) continue;
                const bool lands = m.fists->phase(h) == ArmPhase::Land;     // the knuckles are where they are
                const TouchCap cap = shapeOf(i).at(handOf(h));
                Vec3 off;
                for (int k = 0; k < 6; ++k) {
                    TouchContact worst;
                    worst.depth = -1.0f;
                    for (int j = 0; j < n; ++j) {
                        if (!near(i, j)) continue;
                        for (float t : { 1.0f, 0.5f, 0.0f }) {
                            if (lands && t < 1.0f) break;
                            const TouchContact q = touchBall(shapeOf(j), lerp(cap.a, cap.b, t) + off, cap.r);
                            if (q.depth > worst.depth) worst = q;
                        }
                    }
                    if (worst.depth <= kFistPress + 0.003f) break;
                    off = off + worst.normal * (worst.depth - kFistPress);
                }
                if (lengthSq(off) > 0.0f) {
                    // Caught between two of their parts: back out the way it
                    // came, from one's own chest, and stop at the first skin.
                    const Vec3 home = (m.pose->worldPos[(size_t)m.rig->upperarm[0]] +
                                       m.pose->worldPos[(size_t)m.rig->upperarm[1]]) * 0.5f +
                                      fwdOf(m.yaw) * (0.12f * m.rig->scale);
                    const Vec3 c = cap.b + off;
                    float first = 1.0f;
                    for (int j = 0; j < n; ++j) {
                        if (!near(i, j) || touchBall(shapeOf(j), c, cap.r).depth <= kFistPress + 0.004f) continue;
                        float t;
                        TouchContact q;
                        if (sweepBall(shapeOf(j), home, c, cap.r, t, q)) first = std::min(first, t);
                    }
                    if (first < 1.0f) off = home + (c - home) * first - cap.b;
                    putBall(m, h, cap.b + off);
                    have[i] = false;
                    moved = true;
                    if (struck[i][h]) {         // the fist that hit it goes with it
                        const int a = (struck[i][h] - 1) / 2, ah = (struck[i][h] - 1) % 2;
                        const TouchCap fist = shapeOf(a).at(handOf(ah));
                        const TouchContact q = touchBall(shapeOf(i), fist.b, fist.r);
                        if (q.depth < -0.004f && q.depth > -0.08f) {
                            putBall(men[a], ah, fist.b + q.normal * (q.depth - 0.002f));
                            have[a] = false;
                        }
                    }
                }
            }
        }
    }
    // What was counted is on the skin, whoever was moved since.
    for (int k = 0; k < hits; ++k) {
        FistMan& m = men[out[k].byIndex];
        const int h = out[k].hand;
        const TouchCap fist = shapeOf(out[k].byIndex).at(handOf(h));
        const TouchContact q = touchBall(shapeOf(out[k].whoIndex), fist.b, fist.r);
        if (q.depth > -0.012f || q.depth < -0.12f) continue;
        putBall(m, h, fist.b + q.normal * (q.depth - 0.002f));
        have[out[k].byIndex] = false;
    }
    for (int i = 0; i < n; ++i) {
        FistMan& m = men[i];
        if (!m.state) continue;
        for (int h = 0; h < 2; ++h) m.state->fist[h] = shapeOf(i).at(handOf(h)).b;
        m.state->pos = m.pos;
        m.state->seen = true;
    }
    return hits;
}

} // namespace pm
