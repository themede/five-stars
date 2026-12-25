// See BodyContact.h.
#include "BodyContact.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {

constexpr float kReach = 1.25f;       // two standing people further apart than this cannot touch, m
constexpr float kStep = 0.05f;        // the path of a frame is looked at this often, m
constexpr float kSlop = 0.002f;       // resting contact is left alone under this, m
constexpr float kArmGive = 0.30f;     // the most an arm can get out of the way, m
constexpr float kNear = 0.015f;       // of somebody who rams: this near is touching, m
constexpr float kAhead = 0.12f;       // legs and trunks this near already slow their owners, m
constexpr float kBrake = 16.0f;       // how hard, m/s2
constexpr float kPart = 1.5f;         // trunks that a pose put into each other part this fast, m/s
constexpr float kHip = 0.35f;         // this much of a thigh belongs to the trunk
constexpr float kLegGive = 0.014f;     // legs may be this deep before the roots mind, m
constexpr float kPartThigh = 1.0f;    // thighs: the hip is right there
constexpr float kPartLegs = 0.5f;     // shins and feet: settle() draws them back
constexpr float kDraw = 9.0f;         // a foot is drawn back this fast, m/s
constexpr float kLet = 0.35f;         // and let go this fast
constexpr float kDrawMost = 0.40f;    // and never further than this, m
constexpr float kGain = 0.12f;        // a leg that gives less than this for its foot is not asked, m/m
constexpr float kGrip = 0.15f;        // friction of clothes on clothes
constexpr float kRound = 0.55f;       // of a walk, times how far off the line he is: the pace round somebody in the way
constexpr int   kContacts = 16;
constexpr Part  kLeg[3] = { Part::ThighL, Part::ShinL, Part::FootL };

Vec3 flat(const Vec3& v) { return Vec3(v.x, 0.0f, v.z); }

bool isTrunk(Part p) { return p == Part::Pelvis || p == Part::Belly || p == Part::Chest || p == Part::Head; }
bool isLeg(Part p) { return p >= Part::ThighL; }
bool isLow(Part p) { return p >= Part::ShinL; }
bool isArm(Part p) { return p >= Part::UpperArmL && p <= Part::HandR; }

// How far along the capsule a point is, 0 at the joint nearer the body.
float along(const TouchCap& c, const Vec3& p) {
    const Vec3 d = c.b - c.a;
    return clampf(dot(p - c.a, d) / std::max(dot(d, d), 1e-9f), 0.0f, 1.0f);
}

// The top of a thigh is hip: drawing the foot back does not move it.
bool isSwung(const BodyShape& s, Part p, const Vec3& at) {
    return isLow(p) || (isLeg(p) && along(s.at(p), at) > kHip);
}

// How far this arm can be pressed along `dir` before its own trunk is behind it.
float armGive(const BodyShape& s, Part p, const Vec3& at, const Vec3& dir) {
    const TouchCap& c = s.at(p);
    const float t = along(c, at);
    const float free = p == Part::UpperArmL || p == Part::UpperArmR ? t : 1.0f;     // a shoulder is a wall
    const Vec3 q = c.a + (c.b - c.a) * t;
    // Walk it along `dir` until something of its own body is in the way.
    const Part own[5] = { Part::Chest, Part::Belly, Part::Pelvis, Part::ThighL, Part::ThighR };
    float room = 0.0f;
    for (int i = 0; i < 8 && room < kArmGive; ++i) {
        const Vec3 at2 = q + dir * room;
        float gap = kArmGive;
        for (Part o : own) {
            const TouchCap& w = s.at(o);
            const Vec3 near = w.a + (w.b - w.a) * along(w, at2), to = near - at2;
            // What it already lies against only counts when it is ahead.
            if (dot(to, dir) > 0.0f) gap = std::min(gap, length(to) - w.r - c.r);
        }
        if (gap < 0.003f) break;
        room += gap;
    }
    return free * clampf(room, 0.0f, kArmGive);
}

// A leg with its foot moved by `off`: where solveTwoBoneIK will put the knee.
struct Leg {
    Vec3 hip, knee, ankle, bend;
    float upper, lower;
    TouchCap cap[3];
    // The foot too: a leg is only so long.
    void at(const Vec3& off, Vec3& k, Vec3& f) const {
        const Vec3 to = ankle + off - hip;
        const float d = clampf(length(to), ikMinReach(upper, lower), (upper + lower) * 0.995f);
        const Vec3 u = normalizeSafe(to, Vec3(0, -1, 0)), v = normalizeSafe(bend - u * dot(bend, u), Vec3(0, 0, 1));
        const float c = clampf((upper * upper + d * d - lower * lower) / (2.0f * upper * d), -1.0f, 1.0f);
        k = hip + u * (upper * c) + v * (upper * std::sqrt(std::max(0.0f, 1.0f - c * c)));
        f = hip + u * d;
    }
};
Leg legOf(const HumanRig& r, const Pose& p, const BodyShape& s, int i) {
    Leg l;
    l.hip = p.worldPos[(size_t)r.thigh[i]]; l.knee = p.worldPos[(size_t)r.calf[i]]; l.ankle = p.worldPos[(size_t)r.foot[i]];
    l.upper = r.thighLen; l.lower = r.calfLen;
    // The way it bends now, forward if it is straight.
    l.bend = l.knee - (l.hip + l.ankle) * 0.5f + rotate(p.worldRot[(size_t)r.root], Vec3(0, 0, 0.05f));
    for (int k = 0; k < 3; ++k) l.cap[k] = s.at(sided(kLeg[k], i));
    return l;
}
void moved(const Leg& l, const Vec3& off, TouchCap out[3]) {
    Vec3 k0, f0, k, f;
    l.at(Vec3(), k0, f0); l.at(off, k, f);
    k -= k0; f -= f0;
    for (int i = 0; i < 3; ++i) out[i] = l.cap[i];
    out[0].b += k; out[1].a += k; out[1].b += f; out[2].a += f; out[2].b += f;
}

// How much of a step of the foot along `dir` a point of the leg makes along `n`.
float gain(const Leg& l, const Vec3& off, int part, float t, const Vec3& dir, const Vec3& n) {
    const float e = 0.01f;
    Vec3 k0, f0, k, f;
    l.at(off, k0, f0); l.at(off + dir * e, k, f);
    const Vec3 dk = k - k0, df = f - f0;
    const Vec3 d = part == 0 ? dk * t : part == 1 ? dk + (df - dk) * t : df;
    return dot(d, n) / e;
}

void carry(BodyShape& s, const Vec3& d) {
    for (TouchCap& c : s.cap) { c.a += d; c.b += d; }
    s.lo += d; s.hi += d;
}

} // namespace

int BodyParting::add(const HumanRig& rig, Pose& pose, const Character& ctrl, bool off, int id) {
    Man m;
    const CharacterState& cs = ctrl.state();
    m.rig = &rig; m.pose = &pose;
    m.pos = cs.pos; m.vel = flat(cs.velocity); m.shift = m.push = Vec3();
    m.turn = 0.0f;
    m.mass = std::max(ctrl.mass(), 1.0f);
    m.share = 1.0f;
    m.radius = ctrl.physique().radius(); m.height = ctrl.physique().height;
    m.off = off; m.low = false; m.shaped = m.out = m.rams = m.spared = false; m.stops = 0; m.barge = 0.0f;
    m.id = id >= 0 ? id : (int)m_men.size();
    m.posed = pose.worldPos.size() >= (size_t)kHumanSkinBoneCount && rig.root >= 0
           && lengthSq(pose.worldPos[(size_t)rig.head] - pose.worldPos[(size_t)rig.pelvis]) > 1e-4f;    // made, never animated
    if (m.posed && !off) {
        // The gait and the hop put the root bone where the controller was.
        const Vec3 root = pose.worldPos[(size_t)rig.root];
        m.shift = flat(cs.pos - root);
        m.turn = wrapPi(cs.yaw - quatYawOf(pose.worldRot[(size_t)rig.root]));
        if (lengthXZ(m.shift) > 1.0f) m.posed = false;      // put somewhere else since: no pose there yet
    }
    if (m.posed && off) {
        const Vec3 up = pose.worldPos[(size_t)rig.head] - pose.worldPos[(size_t)rig.pelvis];
        m.low = up.y < 0.75f * length(up);
    }
    m_men.push_back(m);
    return (int)m_men.size() - 1;
}

void BodyParting::shape(Man& m) {
    if (m.shaped) return;
    m.shaped = true;
    shapeFromPose(*m.rig, *m.pose, m.body);
    if (std::fabs(m.turn) < 1e-4f) return;
    const Vec3 o = m.pos - m.shift;
    const Quat q = Quat::rotY(m.turn);
    m.body.lo = Vec3(1e9f, 1e9f, 1e9f); m.body.hi = Vec3(-1e9f, -1e9f, -1e9f);
    for (TouchCap& c : m.body.cap) {
        const Vec3 a = c.a - o, b = c.b - o;
        c.a = o + rotate(q, a); c.b = o + rotate(q, b);
        const Vec3 r(c.r, c.r, c.r);
        m.body.lo = minV(m.body.lo, minV(c.a, c.b) - r);
        m.body.hi = maxV(m.body.hi, maxV(c.a, c.b) + r);
    }
}

// Nobody closes faster than they could still stop in the gap that is left.
// `n` from b into a.
void BodyParting::slow(Man& a, Man& b, const Vec3& n, float gap) {
    const float v = std::sqrt(2.0f * kBrake * std::max(gap, 0.0f));
    addStop(a, n, std::min(0.0f, dot(b.vel, n)) - std::max(v, b.low ? 0.0f : a.barge));
    addStop(b, -n, std::min(0.0f, -dot(a.vel, n)) - std::max(v, a.low ? 0.0f : b.barge));
}

void BodyParting::meet(int ia, int ib, float dt) {
    Man& a = m_men[(size_t)ia];
    Man& b = m_men[(size_t)ib];
    const Vec3 between = flat(a.pos - b.pos);
    const float dist = length(between);
    const Vec3 centre = dist > 1e-3f ? between * (1.0f / dist) : Vec3(1, 0, 0);
    if (!a.posed || !b.posed) {
        const float pen = a.radius + b.radius - dist;
        if (pen > 0.0f) {
            m_rows.push_back({ ia, ib, centre, pen, 0.0f, 0.0f });
            if ((a.rams || b.rams) && !a.spared && !b.spared) {
                BodyTouch t;
                t.a = ia; t.b = ib; t.closing = -dot(a.vel - b.vel, centre);
                t.at.normal = centre; t.at.depth = pen;
                t.at.point = (a.pos + b.pos) * 0.5f + Vec3(0, 0.36f * (a.height + b.height), 0);
                m_touch.push_back(t);
            } else slow(a, b, centre, 0.0f);
        }
        return;
    }
    if (!a.low && !b.low && dist > kReach + 0.5f * length(a.shift - b.shift)) return;
    shape(a); shape(b);

    // Walk b's side of the story: a moves by `rel` past a standing b.
    const Vec3 rel = a.shift - b.shift;
    const float len = length(rel);
    const int steps = std::max(1, std::min(12, (int)std::ceil(len / kStep)));
    TouchContact c[kContacts];
    int n = 0;
    float done = 0.0f;
    BodyShape sa = a.body;
    for (int i = 0; i <= steps; ++i) {
        const float t = (float)i / (float)steps;
        if (i) carry(sa, rel * (t - done));
        done = t;
        n = touchBodies(sa, b.body, i == steps ? kAhead : 0.0f, c, kContacts);
        bool solid = false;
        for (int k = 0; k < n; ++k) solid = solid || (isTrunk(c[k].a) && isTrunk(c[k].b) && c[k].depth > 0.005f);
        if (solid) break;
    }
    if (!n) return;
    const Vec3 left = rel * (1.0f - done);
    const float closing = -dot(a.vel - b.vel, centre);
    const bool ram = (a.rams || b.rams) && !a.spared && !b.spared && !a.low && !b.low && closing > 0.5f;
    for (int k = 0; k < n; ++k) {
        TouchContact& q = c[k];
        Vec3 h = flat(q.normal);
        const float hl = length(h);
        const bool core = isTrunk(q.a) && isTrunk(q.b), leg = isSwung(sa, q.a, q.point) || isSwung(b.body, q.b, q.point);
        const bool arm = isArm(q.a) || isArm(q.b);
        BodyTouch t;
        t.a = ia; t.b = ib; t.at = q; t.closing = closing;
        t.at.point += b.shift;
        // Arms and legs on the floor are stepped over: that is a step to be
        // made (Underfoot), not a push. A trunk on the floor is walked round.
        const bool over = (a.low || b.low) && ((isLeg(q.a) && isTrunk(q.b)) || (isLeg(q.b) && isTrunk(q.a)));
        if (hl < 0.45f && !core && !over) { if (q.depth > 0.0f) m_touch.push_back(t); continue; }
        h = hl > 0.2f ? h * (1.0f / hl) : centre;
        const Vec3 skin = h;
        // Two chests one inside the other: the line between the capsules says
        // nothing any more, the line between the people does. A leg is a
        // leg for the same reason: which side of a shin the other shin is on
        // changes with every step.
        if (!a.low && !b.low && ((core && dot(h, centre) < 0.3f) || (leg && !arm))) h = centre;
        const float came = -dot(h, rel);                    // what the walk of this frame did
        float depth = q.depth / std::max(hl * std::fabs(dot(skin, h)), 0.5f) - dot(h, left);
        if (depth > 0.0f || q.depth > 0.0f) {
            const float give = (isArm(q.a) ? armGive(sa, q.a, q.point, h) : 0.0f)
                             + (isArm(q.b) ? armGive(b.body, q.b, q.point, -h) : 0.0f);
            t.yield = std::min(std::max(depth, 0.0f), give);
            m_touch.push_back(t);
            depth -= give;
            // An arm that swung round behind him does not pull him back to its owner.
            if (arm && dot(h, centre) < 0.0f) continue;
        } else {
            if (ram && q.depth > -kNear) { t.yield = 0.0f; m_touch.push_back(t); }
            if (arm) continue;
        }
        // Legs are settle()'s: they give way under the two bodies that meet.
        // Only what is left past the most a leg can be drawn back is pushed.
        if (leg && !a.low && !b.low) { depth -= kLegGive; if (depth <= 0.0f) continue; }
        if (!ram && (!arm || depth > 0.0f)) slow(a, b, h, -depth);
        if (depth <= 0.0f) continue;
        const float rate = isLow(q.a) || isLow(q.b) ? kPartLegs : leg ? kPartThigh : kPart + 10.0f * std::max(depth - 0.05f, 0.0f);
        depth = std::min(depth, std::max(came, 0.0f) + rate * dt);
        m_rows.push_back({ ia, ib, h, depth, 0.0f, kSlop });
    }
}

void BodyParting::addStop(Man& m, const Vec3& n, float v) {
    for (int i = 0; i < m.stops; ++i)
        if (dot(m.stop[i].n, n) > 0.97f) { m.stop[i].v = std::max(m.stop[i].v, v); return; }
    if (m.stops < 6) m.stop[m.stops++] = { n, v };
}

void BodyParting::solve(float dt) {
    m_rows.clear();
    m_pairs.clear();
    m_near.clear();
    m_touch.clear();
    const int n = (int)m_men.size();
    for (int i = 0; i < n; ++i)
        for (int j = i + 1; j < n; ++j) {
            Man& a = m_men[(size_t)i];
            Man& b = m_men[(size_t)j];
            if (a.out || b.out) continue;
            const float r = (a.low ? a.height : 0.0f) + (b.low ? b.height : 0.0f) + kReach + 1.0f;
            const float dx = a.pos.x - b.pos.x, dz = a.pos.z - b.pos.z;
            if (dx * dx + dz * dz > r * r) continue;
            if (a.posed && b.posed && !a.low && !b.low && dx * dx + dz * dz < sq(kReach + 0.3f)) m_near.push_back({ i, j });
            const size_t from = m_rows.size();
            meet(i, j, dt);
            if (m_rows.size() > from) m_pairs.push_back({ i, j, from, m_rows.size() });
        }
    for (int pass = 0; pass < 8 && !m_rows.empty(); ++pass) {
        bool any = false;
        for (Row& r : m_rows) {
            Man& a = m_men[(size_t)r.a];
            Man& b = m_men[(size_t)r.b];
            const float over = r.depth - dot(r.n, a.push - b.push);
            if (over <= r.slop) continue;
            const float wa = a.share / a.mass, wb = b.share / b.mass, w = wa + wb;
            if (w <= 0.0f) continue;
            a.push += r.n * (over * wa / w);
            b.push -= r.n * (over * wb / w);
            r.moved += over;
            any = true;
        }
        if (!any) break;
    }
    // Pressed together they do not slide round each other either.
    for (const Pair& p : m_pairs) {
        Man& a = m_men[(size_t)p.a];
        Man& b = m_men[(size_t)p.b];
        Vec3 way; float press = 0.0f;
        for (size_t i = p.from; i < p.to; ++i) { way += m_rows[i].n * m_rows[i].moved; press += m_rows[i].moved; }
        if (press <= 0.0f) continue;
        way = normalizeSafe(way, Vec3(1, 0, 0));
        const Vec3 rel = a.shift + a.push - b.shift - b.push, slide = rel - way * dot(rel, way);
        const float len = length(slide);
        const float wa = a.share / a.mass, wb = b.share / b.mass, w = wa + wb;
        if (len < 1e-6f || w <= 0.0f) continue;
        const Vec3 back = slide * (std::min(kGrip * press, len) / (len * w));
        a.push -= back * wa;
        b.push += back * wb;
    }
}

// ---------------------------------------------------------------------------
//  Feet. The gait puts a foot where the ground is free, not where somebody
//  else's foot is. Whoever walks gives way, by the knee, along the line between
//  the two people, and the foot comes back slowly once there is room again.
// ---------------------------------------------------------------------------
void BodyParting::tuck(Man& m, const Vec3* off) const {
    const HumanRig& r = *m.rig;
    Pose& p = *m.pose;
    bool any = false;
    for (int i = 0; i < 2; ++i) {
        if (lengthSq(off[i]) < 1e-8f) continue;
        const Quat foot = p.worldRot[(size_t)r.foot[i]];
        const Leg l = legOf(r, p, m.body, i);
        solveTwoBoneIK(p, r.skel, r.thigh[i], r.calf[i], l.ankle + off[i], l.bend, l.upper, l.lower, 1.0f);
        p.setWorldRot(r.skel, r.foot[i], foot);
        any = true;
    }
    if (any) p.computeWorld(r.skel);
}

void BodyParting::settle(float dt) {
    m_feet.swap(m_feetWas);
    m_feet.assign(m_men.size(), Feet());
    for (size_t i = 0; i < m_men.size(); ++i) {
        m_feet[i].id = m_men[i].id;
        if (i < m_feetWas.size() && m_feetWas[i].id == m_men[i].id) { m_feet[i] = m_feetWas[i]; continue; }
        for (const Feet& f : m_feetWas) if (f.id == m_men[i].id) { m_feet[i] = f; break; }
    }
    const auto still = [](const Feet& f) { return lengthSq(f.off[0]) + lengthSq(f.off[1]) < 1e-8f; };
    for (size_t i = 0; i < m_men.size(); ++i) {
        Man& m = m_men[i];
        m.shaped = false;
        if (!m.posed || m.off) { m_feet[i].off[0] = m_feet[i].off[1] = Vec3(); continue; }
        // Room is asked for with the foot a little nearer home than last frame.
        for (Vec3& o : m_feet[i].off) {
            const float l = length(o);
            o = l > kLet * dt ? o * (1.0f - kLet * dt / l) : Vec3();
        }
    }
    const float most = kDraw * dt;
    for (const auto& pr : m_near) {
        Man* m[2] = { &m_men[(size_t)pr.first], &m_men[(size_t)pr.second] };
        if (m[0]->off && m[1]->off) continue;
        Vec3 way = flat(m[0]->pose->worldPos[(size_t)m[0]->rig->pelvis] - m[1]->pose->worldPos[(size_t)m[1]->rig->pelvis]);
        way = normalizeSafe(way, Vec3(1, 0, 0));
        const float v0 = lengthXZ(m[0]->vel) + 0.05f, v1 = lengthXZ(m[1]->vel) + 0.05f;
        for (Man* k : m) if (!k->shaped) { shapeFromPose(*k->rig, *k->pose, k->body); k->shaped = true; }
        // Nobody's legs near anybody's: nothing to work out.
        const Vec3 gapA = maxV(m[0]->body.lo - m[1]->body.hi, m[1]->body.lo - m[0]->body.hi);
        if (gapA.x > 0.0f || gapA.z > 0.0f) continue;
        const Leg la[2] = { legOf(*m[0]->rig, *m[0]->pose, m[0]->body, 0), legOf(*m[0]->rig, *m[0]->pose, m[0]->body, 1) };
        const Leg lb[2] = { legOf(*m[1]->rig, *m[1]->pose, m[1]->body, 0), legOf(*m[1]->rig, *m[1]->pose, m[1]->body, 1) };
        // Twice round: what frees one leg can put it into the next.
        float grownOf[2][2] = {};
        for (int round = 0; round < 2; ++round) for (int i = 0; i < 2; ++i)
            for (int j = 0; j < 2; ++j) {
                // Legs that are busy catching a fall are nobody's to move.
                const float sa = m[0]->off ? 0.0f : m[1]->off ? 1.0f : v0 / (v0 + v1), sb = 1.0f - sa;
                Vec3& oa = m_feet[(size_t)pr.first].off[i];
                Vec3& ob = m_feet[(size_t)pr.second].off[j];
                float& grown = grownOf[i][j];
                for (int pass = 0; pass < 5; ++pass) {
                    TouchCap cx[3], cy[3];
                    moved(la[i], oa, cx); moved(lb[j], ob, cy);
                    float need = 0.0f;
                    Vec3 to = way;
                    for (int x = 0; x < 3; ++x)
                        for (int y = 0; y < 3; ++y) {
                            const TouchContact c = touchCaps(cx[x], cy[y]);
                            if (c.depth <= 0.0005f) continue;
                            // Out by the near side, leaning home; a leg that has
                            // already crossed the other one comes back over it.
                            const float all = cx[x].r + cy[y].r, by = dot(c.normal, way);
                            Vec3 out = way, n = c.normal;
                            float d;
                            if (by > -0.1f) {
                                out = normalizeSafe(flat(c.normal) + way * 0.6f, way);
                                d = c.depth;
                            } else {
                                const float apart = all - c.depth, side2 = apart * apart * (1.0f - by * by);
                                d = std::sqrt(std::max(all * all - side2, 0.0f)) - apart * by;
                                n = way;
                            }
                            // A bent knee can come forward when the foot goes back: that
                            // way there is no room to be had, the roots have to part.
                            const float g = sa * gain(la[i], oa, x, along(cx[x], c.point), out, n)
                                          + sb * gain(lb[j], ob, y, along(cy[y], c.point), out, n);
                            if (g < kGain) continue;
                            d /= std::max(g, 0.25f);
                            if (d > need) { need = d; to = out; }
                        }
                    need = std::min(need, most - grown);
                    if (need <= 1e-5f) break;
                    grown += need;
                    oa = clampLength(oa + to * (need * sa), kDrawMost);
                    ob = clampLength(ob - to * (need * sb), kDrawMost);
                }
            }
    }
    for (size_t i = 0; i < m_men.size(); ++i)
        if (!still(m_feet[i])) {
            if (!m_men[i].shaped) shapeFromPose(*m_men[i].rig, *m_men[i].pose, m_men[i].body);
            tuck(m_men[i], m_feet[i].off);
        }
}

void BodyParting::apply(int who, Character& ctrl) const {
    const Man& m = m_men[(size_t)who];
    if (lengthSq(m.push) <= 0.0f && !m.stops) return;
    ctrl.pushOut(m.push, Vec3());
    const auto stops = [&]() {
        int met = -1;
        float most = 0.0f;
        for (int i = 0; i < m.stops; ++i) {
            const float lost = ctrl.pushOut(Vec3(), m.stop[i].n, m.stop[i].n * m.stop[i].v);
            if (lost > most) { most = lost; met = i; }
        }
        return met;
    };
    const int met = stops();
    // The legs of somebody who walks take back every step to the side that is not
    // where he is going, so at a shoulder he stood and pushed for ever. He goes
    // round it: never faster than what the way he goes has of that side.
    const CharacterState& cs = ctrl.state();
    if (met < 0 || m.off || !cs.hasInput || ctrl.aimLock()) return;   // locked, the feet are not asked the way he faces
    const Vec3 to(std::sin(cs.inputYaw), 0.0f, std::cos(cs.inputYaw)), n = m.stop[met].n;
    const float into = -dot(to, n);
    const Vec3 side = to + n * into;
    const float off = length(side);
    if (into < 0.2f || off < 0.30f) return;
    const Vec3 way = side * (1.0f / off);
    const float want = kRound * ctrl.config.walkSpeed * off, has = dot(cs.velocity, way);
    if (has >= want) return;
    ctrl.setVelocity(cs.velocity + way * (want - has));
    stops();
}

} // namespace pm
