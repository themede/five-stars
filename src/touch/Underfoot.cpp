// See Underfoot.h.
#include "Underfoot.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace {

// The sole of the reference foot against its ankle, metres: heel, ball and toe
// along it, and how thick it is.
constexpr float kHeel = -0.05f, kToe = 0.17f, kSole = 0.045f;

Vec3 flat(const Vec3& v) { return Vec3(v.x, 0.0f, v.z); }
Vec3 ahead(float yaw) { return Vec3(std::sin(yaw), 0.0f, std::cos(yaw)); }

void closest(const Vec3& a0, const Vec3& a1, const Vec3& b0, const Vec3& b1, Vec3& p, Vec3& q) {
    const Vec3 d1 = a1 - a0, d2 = b1 - b0, r = a0 - b0;
    const float a = std::max(dot(d1, d1), 1e-9f), e = std::max(dot(d2, d2), 1e-9f);
    const float f = dot(d2, r), c = dot(d1, r), b = dot(d1, d2);
    const float den = a * e - b * b;
    float s = den > 1e-9f ? clampf((b * f - c * e) / den, 0.0f, 1.0f) : 0.0f;
    float t = (b * s + f) / e;
    if (t < 0.0f)      { t = 0.0f; s = clampf(-c / a, 0.0f, 1.0f); }
    else if (t > 1.0f) { t = 1.0f; s = clampf((b - c) / a, 0.0f, 1.0f); }
    p = a0 + d1 * s;
    q = b0 + d2 * t;
}

float depthOf(const Vec3& a, const Vec3& b, float r, const TouchCap& c) {
    Vec3 p, q;
    closest(a, b, c.a, c.b, p, q);
    return r + c.r - length(p - q);
}

void slide(BodyShape& s, const Vec3& d) {
    for (TouchCap& c : s.cap) { c.a += d; c.b += d; }
    s.lo += d;
    s.hi += d;
}

// The way of a foot over somebody: 0 at 0, e1 at t1, e2 at t2, 1 at 1, still at
// both ends and never backwards.
float along(float t, float t1, float e1, float t2, float e2) {
    const float x[4] = { 0.0f, t1, t2, 1.0f }, y[4] = { 0.0f, e1, e2, 1.0f };
    float s[3], m[4] = { 0, 0, 0, 0 };
    for (int i = 0; i < 3; ++i) s[i] = (y[i + 1] - y[i]) / std::max(x[i + 1] - x[i], 1e-3f);
    for (int i = 1; i < 3; ++i) m[i] = (s[i - 1] > 0.0f && s[i] > 0.0f) ? 2.0f * s[i - 1] * s[i] / (s[i - 1] + s[i]) : 0.0f;
    const int i = t < t1 ? 0 : t < t2 ? 1 : 2;
    const float h = std::max(x[i + 1] - x[i], 1e-3f), u = saturate((t - x[i]) / h), v = 1.0f - u;
    return y[i] * v * v * (1.0f + 2.0f * u) + y[i + 1] * u * u * (1.0f + 2.0f * v) + h * (m[i] * u * v * v - m[i + 1] * u * u * v);
}

bool trunk(Part p) { return p <= Part::Head; }

// Too high to step over for somebody of that size: a trunk, a raised hand, the
// toes of somebody on their back. The hips go beside it.
bool wall(const BodyShape& s, int part, float floorY, float scale) {
    const TouchCap& c = s.cap[part];
    return trunk((Part)part) || std::max(c.a.y, c.b.y) + c.r - floorY > 0.42f * scale;
}

bool arm(Part p) { return p >= Part::UpperArmL && p <= Part::HandR; }

// Deepest overlap of two bodies, with the second one moved by d.
float deepest(const BodyShape& a, const BodyShape& b, const Vec3& d) {
    float worst = -1e9f;
    for (const TouchCap& x : a.cap)
        for (const TouchCap& y : b.cap)
            worst = std::max(worst, depthOf(x.a, x.b, x.r, { y.a + d, y.b + d, y.r }));
    return worst;
}

// The nearest point to p of what has to be gone round, on the ground, and how
// thick it is there.
Vec3 wallNear(const BodyShape& s, const Vec3& p, float floorY, float scale, float& r, int& part) {
    float best = 1e9f;
    Vec3 at = p;
    for (int i = 0; i < kPartCount; ++i) {
        if (!wall(s, i, floorY, scale)) continue;
        const TouchCap& c = s.cap[i];
        const Vec3 a = flat(c.a), ab = flat(c.b) - a;
        const Vec3 q = a + ab * saturate(dot(flat(p) - a, ab) / std::max(dot(ab, ab), 1e-6f));
        const float d = lengthXZ(flat(p) - q) - c.r;
        if (d < best) { best = d; at = q; r = c.r; part = i; }
    }
    return at;
}

} // namespace

// ===========================================================================
//  FloorPeople
// ===========================================================================
void FloorPeople::gather(const FloorMan* men, int n, float dt) {
    m_was.swap(m_low);
    m_low.clear();
    m_men.clear();
    for (int i = 0; i < n; ++i) {
        Man w;
        w.m = men[i];
        const FallPhase ph = w.m.fall ? w.m.fall->phase() : FallPhase::None;
        if (ph != FallPhase::None && ph != FallPhase::Stagger) {
            LowBody b;
            b.id = w.m.id;
            b.phase = ph;
            b.rise = w.m.fall->riseFrac();
            b.floorY = w.m.ctrl->state().pos.y;
            b.raised = w.m.raised;
            for (const LowBody& o : m_was)
                if (o.id == b.id) b.age = o.age + dt;
            shapeFromPose(*w.m.rig, *w.m.pose, b.shape);
            // In the first frame of a fall the pose is still the gait's.
            w.low = (int)m_low.size();
            m_low.push_back(b);
        }
        m_men.push_back(w);
    }
}

const LowBody* FloorPeople::low(int id) const {
    for (const LowBody& b : m_low)
        if (b.id == id) return &b;
    return nullptr;
}

FloorPeople::Pair& FloorPeople::pairOf(int a, int b) {
    for (Pair& p : m_pairs)
        if (p.a == a && p.b == b) return p;
    Pair p;
    p.a = a; p.b = b;
    m_pairs.push_back(p);
    return m_pairs.back();
}

void FloorPeople::meet(float dt) {
    m_hits = m_trips = 0;
    if (!m_low.empty()) {
        for (size_t i = 0; i < m_men.size(); ++i) {
            if (m_men[i].low < 0) continue;
            Man& who = m_men[i];
            const LowBody& b = m_low[(size_t)who.low];
            for (size_t j = 0; j < m_men.size(); ++j) {
                Man& w = m_men[j];
                if (j == i || (w.low >= 0 && j < i)) continue;      // two low: once
                const Vec3 p = w.m.ctrl->state().pos;
                const float near = 1.0f;
                if (p.x < b.shape.lo.x - near || p.x > b.shape.hi.x + near ||
                    p.z < b.shape.lo.z - near || p.z > b.shape.hi.z + near ||
                    p.y < b.floorY - 1.0f || p.y > b.floorY + 1.0f) continue;
                if (w.low >= 0) bothLow(b, who, m_low[(size_t)w.low], w, dt);
                else if (b.phase == FallPhase::Falling) falling(b, who, w, dt);
                else if (b.lying()) {
                    walker(b, w, dt);
                    // Before the hands and knees are pulled in, not after.
                    if (b.phase == FallPhase::Rising || (who.m.fall && who.m.fall->stirs(cfg.stirs))) rising(b, who, w, dt);
                }
                else rising(b, who, w, dt);
            }
        }
    }
    m_pairs.erase(std::remove_if(m_pairs.begin(), m_pairs.end(),
                                 [this](const Pair& p) { return !low(p.a); }), m_pairs.end());
}

// A trunk is not walked through: the middle of the walker stays beside it. The
// legs and arms are the feet's business (Underfoot).
void FloorPeople::walker(const LowBody& b, Man& w, float dt) {
    if (w.m.fall && w.m.fall->active() && !w.m.fall->staggering()) return;
    const CharacterState& cs = w.m.ctrl->state();
    float r = 0.0f;
    int part = 0;
    const Vec3 q = wallNear(b.shape, cs.pos, b.floorY, w.m.rig->scale, r, part);
    const Vec3 d = flat(cs.pos) - q;
    const float len = lengthXZ(d), room = r + cfg.walkRoom * w.m.rig->scale;
    if (len >= room) return;
    const Vec3 n = len > 1e-4f ? d * (1.0f / len) : ahead(cs.yaw) * -1.0f;
    const float into = -dot(cs.velocity, n);
    if (trunk((Part)part) && w.m.fall && !w.m.fall->active() && into > cfg.tripSpeed * std::sqrt(w.m.rig->scale)) {
        w.m.fall->overSomebody(*w.m.ctrl, 1.0f);
        if (w.m.fall->active()) { ++m_trips; return; }
    }
    // Never faster than somebody steps aside, on top of what they walked in by.
    const float step = std::min(room - len, (std::max(into, 0.0f) + 1.2f) * dt);
    w.m.ctrl->pushOut(n * step, n);
}

// Somebody coming down on somebody who stands: one blow, as hard as the part
// that arrived was moving, and then a weight that slides off them.
void FloorPeople::falling(const LowBody& b, Man& who, Man& w, float dt) {
    BodyShape s;
    shapeFromPose(*w.m.rig, *w.m.pose, s);
    // Staggering, the controller is the centre of mass and not the feet.
    if (!w.m.fall || !w.m.fall->active())
        slide(s, flat(w.m.ctrl->state().pos - w.m.pose->worldPos[(size_t)w.m.rig->root]));
    TouchContact c;
    if (touchBodies(s, b.shape, 0.05f, &c, 1) == 0) return;
    const Vec3 n = normalizeSafe(flat(s.at(Part::Chest).a - b.shape.at(Part::Chest).a), Vec3(0, 0, 1));

    Pair& p = pairOf(b.id, w.m.id);
    if (!p.hit) {
        const LowBody* was = nullptr;
        for (const LowBody& o : m_was) if (o.id == b.id) was = &o;
        // Between the first two frames of a fall the pose changes hands from the
        // gait to the knockdown: that is no speed. And the feet of whoever
        // tripped are not a blow.
        if (!was || b.age < 1.5f * dt || c.b >= Part::ThighL) return;
        // A hand gets there first; what arrives behind it is the chest.
        const TouchCap& now = b.shape.at(Part::Chest);
        const TouchCap& then = was->shape.at(Part::Chest);
        const Vec3 v = ((now.a + now.b) - (then.a + then.b)) * (0.5f / std::max(dt, 1e-3f));
        const float speed = std::min(dot(v - w.m.ctrl->state().velocity, n), cfg.blowTop);
        if (speed < 0.5f) return;
        p.hit = true;
        ++m_hits;
        const float mass = who.m.ctrl->mass() * cfg.share;
        const float height = clampf(c.point.y - b.floorY, 0.70f * w.m.rig->scale, 1.45f * w.m.rig->scale);
        if (w.m.fall) w.m.fall->bumped(*w.m.ctrl, n * (speed * mass), height);
        else          w.m.ctrl->addImpulse(n * (speed * mass / std::max(w.m.ctrl->mass(), 1.0f)));
        return;
    }
    // Then the weight: back while the other is still nearly upright, and out from
    // under them to the side as they come down.
    const Vec3 spine = b.shape.at(Part::Head).b - b.shape.at(Part::Pelvis).a;
    const float over = saturate(lengthXZ(spine) / std::max(length(spine), 1e-3f));
    const Vec3 f = normalizeSafe(flat(spine), n), side(f.z, 0.0f, -f.x);
    const float off = dot(w.m.ctrl->state().pos - b.shape.at(Part::Pelvis).a, side);
    if (!p.dir) { p.way = side * signf(off); p.dir = true; }
    const Vec3 out = normalizeSafe(n * (1.0f - over) + p.way * (1.6f * over), n);
    TouchContact all[12];
    float in = 0.0f;
    for (int i = 0, m = touchBodies(s, b.shape, 0.0f, all, 12); i < m; ++i)
        if (!arm(all[i].a) && !arm(all[i].b)) in = std::max(in, all[i].depth);
    if (in <= 0.0f) return;
    const float step = std::min(in, 5.0f * dt);
    // Whoever falls is stopped by what they fall on; they do not slide through.
    const float on = std::max(dot(who.m.ctrl->state().velocity - w.m.ctrl->state().velocity, n), 0.0f) * dt;
    // The player runs on: whoever comes down in front of him is shouldered aside.
    const bool runs = w.m.fall && w.m.fall->cfg.peopleProof && w.m.ctrl->state().hasInput && lengthXZ(w.m.ctrl->state().velocity) > 1.8f;
    w.m.ctrl->pushOut(out * (step * (runs ? 0.15f : 0.6f)), runs ? Vec3() : out);
    who.m.ctrl->pushOut(out * (step * (runs ? -0.85f : -0.4f)) - n * on, Vec3());
}

// Coming up takes room. Whoever stands on the spot walks off it while the
// other is still gathering, and only what is left is settled by a push.
void FloorPeople::rising(const LowBody& b, Man& who, Man& w, float dt) {
    const Vec3 at = who.m.ctrl->state().pos, p = w.m.ctrl->state().pos;
    const Vec3 d = flat(p - at);
    const float len = lengthXZ(d);
    const float room = lerpf(cfg.riserRoom, cfg.upRoom, smoothstep01((b.rise - 0.4f) / 0.5f)) * 0.5f * (who.m.rig->scale + w.m.rig->scale);
    if (!w.m.fall || !w.m.fall->staggering()) {
        BodyShape s;
        shapeFromPose(*w.m.rig, *w.m.pose, s);
        slide(s, flat(p - w.m.pose->worldPos[(size_t)w.m.rig->root]));
        TouchContact c;
        if (touchBodies(s, b.shape, 0.0f, &c, 1) && c.a < Part::ThighL && lengthXZ(c.normal) > 0.3f) {
            const Vec3 out = normalizeSafe(flat(c.normal), Vec3(0, 0, 1));
            w.m.ctrl->pushOut(out * std::min(c.depth, 1.5f * cfg.asideSpeed * dt), out);
        }
    }
    if (len >= room) return;
    const Vec3 n = len > 1e-3f ? d * (1.0f / len) : ahead(w.m.ctrl->state().yaw) * -1.0f;
    const float into = std::max(-dot(w.m.ctrl->state().velocity, n), 0.0f);
    const float step = std::min(room - len, (cfg.asideSpeed + into) * dt);
    w.m.ctrl->pushOut(n * step, n);
}

// Two on the ground: apart along whichever way is shortest, chosen once.
void FloorPeople::bothLow(const LowBody& a, Man& ma, const LowBody& b, Man& mb, float dt) {
    if (a.phase == FallPhase::Falling || b.phase == FallPhase::Falling) return;
    BodyShape sa = a.shape, sb = b.shape;
    slide(sa, Vec3(0, -a.raised, 0));
    slide(sb, Vec3(0, -b.raised, 0));
    // Held up by the other one is not beside them yet either.
    const float depth = std::max(deepest(sa, sb, Vec3()), std::max(a.raised, b.raised) - 0.01f);
    Pair& p = pairOf(a.id, b.id);
    if (depth < 0.005f) { p.dir = false; return; }
    if (!p.dir) {
        const Vec3 fa = normalizeSafe(flat(sa.at(Part::Head).b - sa.at(Part::Pelvis).a), Vec3(0, 0, 1));
        const Vec3 fb = normalizeSafe(flat(sb.at(Part::Head).b - sb.at(Part::Pelvis).a), Vec3(0, 0, 1));
        const Vec3 way[8] = { Vec3(fa.z, 0, -fa.x), Vec3(-fa.z, 0, fa.x), fa, -fa,
                              Vec3(fb.z, 0, -fb.x), Vec3(-fb.z, 0, fb.x), fb, -fb };
        float best = 1e9f;
        for (const Vec3& u : way)
            for (float s = 0.06f; s < std::min(best, 2.0f); s += 0.06f)
                if (deepest(sa, sb, u * s) < 0.0f) { best = s; p.way = u; }
        p.dir = true;
    }
    const float step = std::min(depth + 0.01f, cfg.partSpeed * dt);
    const float m1 = std::max(ma.m.ctrl->mass(), 1.0f), m2 = std::max(mb.m.ctrl->mass(), 1.0f);
    ma.m.ctrl->pushOut(p.way * (-step * m2 / (m1 + m2)), -p.way);
    mb.m.ctrl->pushOut(p.way * ( step * m1 / (m1 + m2)),  p.way);
}

void FloorPeople::box(const LowBody& b, Vec3& centre, Vec3& fwd, float& halfLen, float& halfWide) {
    const BodyShape& s = b.shape;
    fwd = normalizeSafe(flat(s.at(Part::Head).b - s.at(Part::Pelvis).a), Vec3(0, 0, 1));
    const Vec3 r(fwd.z, 0.0f, -fwd.x);
    float l0 = 1e9f, l1 = -1e9f, w0 = 1e9f, w1 = -1e9f;
    for (const TouchCap& c : s.cap)
        for (const Vec3& e : { c.a, c.b }) {
            const float l = dot(e, fwd), w = dot(e, r);
            l0 = std::min(l0, l - c.r); l1 = std::max(l1, l + c.r);
            w0 = std::min(w0, w - c.r); w1 = std::max(w1, w + c.r);
        }
    halfLen = 0.5f * (l1 - l0);
    halfWide = 0.5f * (w1 - w0);
    centre = fwd * (0.5f * (l0 + l1)) + r * (0.5f * (w0 + w1));
    centre.y = b.floorY;
}

Vec3 FloorPeople::bend(int self, const Vec3& pos, const Vec3& want) const {
    const float len = lengthXZ(want);
    if (len < 0.05f || m_low.empty()) return want;
    const Vec3 u = flat(want) * (1.0f / len), side(u.z, 0.0f, -u.x);
    constexpr float kSee = 3.0f;
    float nearest = kSee, shift = 0.0f, scale = 1.0f;
    for (const Man& m : m_men)
        if (m.m.id == self) scale = m.m.rig->scale;
    for (const LowBody& b : m_low) {
        if (b.id == self || !b.lying() || std::fabs(pos.y - b.floorY) > 0.6f) continue;
        // Two things to go round: the trunk with whatever arm sticks up beside
        // it, and the toes. How far ahead, and how far to either side.
        const float grow = cfg.walkRoom + 0.03f;
        for (int toes = 0; toes < 2; ++toes) {
            float left = 1e9f, right = -1e9f, first = 1e9f, last = -1e9f;
            for (int i = 0; i < kPartCount; ++i) {
                if ((i >= (int)Part::ThighL) != (toes == 1) || !wall(b.shape, i, b.floorY, scale)) continue;
                const TouchCap& c = b.shape.cap[i];
                for (const Vec3& e : { c.a, c.b }) {
                    const Vec3 d = flat(e - pos);
                    const float s = dot(d, side), f = dot(d, u);
                    left = std::min(left, s - c.r - grow);
                    right = std::max(right, s + c.r + grow);
                    first = std::min(first, f - c.r - grow);
                    last = std::max(last, f + c.r);
                }
            }
            if (left > 0.0f || right < 0.0f || last < 0.0f || first > nearest) continue;
            nearest = first;
            shift = right < -left ? right : left;
        }
    }
    if (nearest >= kSee) return want;
    // Aim at the edge of it; right up against it that is straight sideways.
    const Vec3 to = u * std::max(nearest, 0.12f) + side * shift;
    return normalizeSafe(lerp(u, normalizeSafe(to, u), smoothstep01((kSee - nearest) / 0.8f)), u) * len;
}

// ===========================================================================
//  Underfoot
// ===========================================================================
void Underfoot::reset() {
    for (Foot& f : m_foot) f = Foot();
    m_hips = Vec3();
    m_drop = m_raised = m_trip = m_tip = 0.0f;
    m_haveToe = m_haveRoot = m_busy = false;
}

bool Underfoot::consumeTrip(float& strength) {
    strength = m_trip;
    m_trip = 0.0f;
    return strength > 0.0f;
}

int Underfoot::nearCaps(const FloorPeople& floor, int self, const Vec3& at, float reach,
                        TouchCap* out, Part* part, int max) const {
    int n = 0;
    for (const LowBody& b : floor.bodies()) {
        if (b.id == self || !b.lying() || std::fabs(at.y - b.floorY) > 0.6f) continue;
        if (at.x < b.shape.lo.x - reach || at.x > b.shape.hi.x + reach ||
            at.z < b.shape.lo.z - reach || at.z > b.shape.hi.z + reach) continue;
        for (int i = 0; i < kPartCount && n < max; ++i) {
            out[n] = b.shape.cap[i];
            part[n++] = (Part)i;
        }
    }
    return n;
}

// How deep a foot standing at `sole` (its ankle, on the floor) would be in them.
// `further` is how much further along the way it stands than the gait meant: that
// much more the leg leans back when it lands, and that much less when it leaves.
float Underfoot::plantDepth(const Vec3& sole, float yaw, float further, const TouchCap* c, int n) const {
    const float k = m_rig->footScale, r = kSole * k;
    const Vec3 f = ahead(yaw), up(0, 1, 0);
    const Vec3 heel = sole + f * (kHeel * k) + up * r, toe = sole + f * (kToe * k) + up * r;
    // The shin leans back over the heel when the foot lands and forward over the
    // toes before it leaves: both have to miss.
    const Vec3 ankle = sole + up * m_rig->ankleHeight;
    const Vec3 late = ankle + (up * 0.28f + f * clampf(cfg.late - 0.40f * further, 0.03f, 0.30f)) * m_rig->legScale;
    const Vec3 early = ankle + (up * 0.31f - f * clampf(cfg.early + 0.50f * further, 0.02f, 0.30f)) * m_rig->legScale;
    float worst = -1e9f;
    for (int i = 0; i < n; ++i) {
        // Nobody puts a foot under a raised shin either: it has to come out again.
        const TouchCap down = { flat(c[i].a), flat(c[i].b), c[i].r };
        worst = std::max(worst, depthOf(flat(heel), flat(toe), r, down));
        worst = std::max(worst, depthOf(ankle, late, 0.05f * m_rig->legScale, c[i]));
        worst = std::max(worst, depthOf(ankle, early, 0.05f * m_rig->legScale, c[i]));
    }
    return worst + cfg.beside;
}

// Where a foot meant for `plant` may stand: the nearest place that is nobody.
// Forward and back first, a little sideways when that is much shorter.
Vec3 Underfoot::freeSpot(const Vec3& plant, float yaw, const CharacterState& cs, int side,
                         const Vec3& other, const Vec3& last, const TouchCap* c, int n) const {
    if (plantDepth(plant, yaw, 0.0f, c, n) <= 0.0f) return Vec3();
    const float k = m_rig->legScale, sign = side == 0 ? -1.0f : 1.0f;
    const Vec3 u = lengthXZ(cs.velocity) > 0.2f ? normalizeSafe(flat(cs.velocity), ahead(cs.yaw)) : ahead(cs.yaw);
    const Vec3 out = Vec3(u.z, 0.0f, -u.x) * sign;
    const float across[5] = { 0.0f, 0.05f, 0.11f, 0.18f, -0.05f };
    float best = 1e9f, least = 1e9f;
    Vec3 spot, bad;
    for (const float a : across)
        for (int i = -15; i <= 15; ++i) {
            const Vec3 d = (u * (cfg.reachOn * (float)i / 15.0f) + out * a) * k;
            const Vec3 at = plant + d;
            // A foot between their legs before a stride that sits down on them.
            const float wide = std::max(0.0f, lengthXZ(at - other) - cfg.stride * k);
            const float cost = lengthXZ(d) + 0.7f * std::fabs(a) + 0.5f * lengthXZ(d - last) + cfg.wide * wide;
            if (cost >= best) continue;
            if (a < 0.0f && dot(at - cs.pos, out) < 0.05f * k) continue;
            if (lengthXZ(at - other) < 0.13f * k) continue;
            const float in = plantDepth(at, yaw, dot(d, u), c, n);
            if (in <= 0.0f) { best = cost; spot = d; }
            else if (in < least) { least = in; bad = d; }
        }
    return best < 1e8f ? spot : bad;
}

// How high the sole has to be to pass over whatever is under it here.
float Underfoot::liftOver(const Vec3& sole, float yaw, const TouchCap* c, int n) const {
    const float k = m_rig->footScale, r = kSole * k;
    const Vec3 f = ahead(yaw);
    float need = 0.0f;
    for (int i = 0; i < n; ++i)
        for (const float s : { kHeel, 0.5f * (kHeel + kToe), kToe }) {
            const Vec3 p = flat(sole + f * (s * k));
            const Vec3 a = flat(c[i].a), ab = flat(c[i].b) - a;
            const float t = saturate(dot(p - a, ab) / std::max(dot(ab, ab), 1e-6f));
            const float d = lengthXZ(p - (a + ab * t)), R = c[i].r + r + cfg.clear;
            if (d >= R) continue;
            const float axis = lerpf(c[i].a.y, c[i].b.y, t) - sole.y;
            need = std::max(need, axis + std::sqrt(R * R - d * d) - r);
        }
    return std::min(need, 0.55f * m_rig->legScale);
}

void Underfoot::walk(float dt, const FloorPeople& floor, int self, const CharacterState& cs,
                     Locomotion& loco, Pose& pose) {
    m_raised = m_tip = 0.0f;
    m_haveRoot = false;
    TouchCap cap[64];
    Part part[64];
    const int n = nearCaps(floor, self, cs.pos, 1.3f, cap, part, 64);
    if (n > 0) loco.stepCarefully();
    m_busy = n > 0 || lengthXZ(m_hips) > 5e-4f || m_drop > 5e-4f;
    for (const Foot& f : m_foot) m_busy = m_busy || lengthXZ(f.off) > 5e-4f || f.lift > 5e-4f;
    if (!m_busy) {
        for (Foot& f : m_foot) { f = Foot(); }
        m_hips = Vec3();
        m_drop = 0.0f;
        m_haveToe = false;
        for (int i = 0; i < 2; ++i) m_foot[i].swinging = loco.legDebug(i).swinging;
        return;
    }

    const HumanRig& rig = *m_rig;
    const Skeleton& sk = rig.skel;
    const float k = rig.legScale, vk = std::sqrt(std::max(k, 0.05f));

    // ---- at a run nobody looks down ----------------------------------------
    for (int i = 0; i < 2; ++i) {
        const Vec3 toe = pose.worldPos[(size_t)rig.toe[i]];
        if (m_haveToe && n > 0 && loco.legDebug(i).swinging && m_trip <= 0.0f) {
            const Vec3 to = toe + (toe - m_toe[i]) * 1.7f, shin = pose.worldPos[(size_t)rig.calf[i]];
            for (int j = 0; j < n; ++j) {
                if (cs.speed < (trunk(part[j]) ? cfg.trunkTrip : cfg.limbTrip) * vk) continue;
                if (depthOf(toe, to, kSole * rig.footScale, cap[j]) < 0.0f &&
                    depthOf(pose.worldPos[(size_t)rig.foot[i]], shin, 0.05f * k, cap[j]) < 0.0f) continue;
                m_trip = trunk(part[j]) ? 1.0f : 0.8f;
            }
        }
        m_toe[i] = toe;
    }
    m_haveToe = true;

    const float floorY = loco.groundY();
    // ---- the plants ---------------------------------------------------------
    Vec3 ankle[2];
    float level[2] = { 0, 0 };
    for (int i = 0; i < 2; ++i) {
        Foot& f = m_foot[i];
        const Locomotion::LegDebug& leg = loco.legDebug(i);
        const float yaw = quatYawOf(pose.worldRot[(size_t)rig.foot[i]]);
        const Vec3 other = loco.legDebug(1 - i).contact + m_foot[1 - i].off;
        const Vec3 now = flat(leg.contact);
        // What the sole must clear right here, touching and no more.
        const auto over = [&](const Vec3& off) {
            const float h = n > 0 ? liftOver(Vec3(now.x + off.x, floorY, now.z + off.z), yaw, cap, n) : 0.0f;
            return std::max(0.0f, h - 1.6f * cfg.clear);
        };
        if (leg.swinging && !f.swinging) {
            f.t = 0.0f;
            f.dur = loco.moving() ? clampf((1.0f - loco.duty()) / std::max(loco.cadence(), 0.7f), 0.11f, 0.65f) : 0.28f;
            f.want = Vec3();
            f.over = f.own = false;
        }
        if (leg.swinging) {
            f.t += dt;
            // A runner's leg comes down when it is due, not when the clock of a walk says.
            if (loco.running() > 0.0f) f.dur = clampf(f.t + leg.left, 0.11f, 0.80f);
            Vec3 plant = leg.predicted;
            plant.y = floorY;
            // With a tenth of a second to go a running foot has no other place to go to.
            if (!(f.over && loco.running() > 0.5f && f.dur - f.t < 0.10f))
                f.want = freeSpot(plant, yaw, cs, i, other, f.want, cap, n);
            const Vec3 to = plant + f.want;
            if (!f.over) {
                // The first frame somebody is in the way of this step: from here
                // the foot has a path of its own.
                f.from = Vec3(now.x + f.off.x, floorY, now.z + f.off.z);
                f.t0 = f.t - dt;
                f.at = f.from;
                // Room behind it to be drawn back into, or only half of that, or none.
                const Vec3 u = normalizeSafe(flat(to - f.from), Vec3());
                f.back = 0.0f;
                for (const float b : { 1.0f, 0.5f })
                    if (f.back == 0.0f && (n == 0 || liftOver(f.from - u * (cfg.back * k * b), yaw, cap, n) <= 0.0f)) f.back = b;
            }
            // Where on the way a limb begins and ends, and how high it is.
            constexpr int kN = 14;
            float e1 = 1.0f, e2 = 0.0f, high = 0.0f;
            for (int s = 0; s <= kN && n > 0; ++s) {
                const float e = (float)s / (float)kN;
                const float h = liftOver(lerp(f.from, to, e), yaw, cap, n);
                if (h <= 0.0f) continue;
                e1 = std::min(e1, e); e2 = std::max(e2, e); high = std::max(high, h);
            }
            if (high > 0.0f) f.over = true;
            if (f.over) {
                // Up first, then across, then down: the foot is over the edge of
                // them not before it is high, and past them before it comes down.
                const float t = saturate((f.t - f.t0) / std::max(f.dur - f.t0, dt));
                if (high > 0.0f) {
                    f.high = std::max(high, f.high);
                    f.t1 = clampf(e1 - 0.06f, 0.24f, 0.55f);
                    f.t2 = clampf(e2 + 0.04f, f.t1 + 0.18f, 0.76f);
                    f.e1 = std::max(e1 - 1.0f / kN, 0.0f);
                    f.e2 = std::min(e2 + 1.0f / kN, 1.0f);
                }
                Vec3 at = lerp(f.from, to, along(t, f.t1, f.e1, f.t2, f.e2));
                // Somebody right in front of the toes: the foot is drawn back as it
                // comes up, or the shin tips over into them.
                const float close = saturate((0.45f - f.e1) / 0.25f), u1 = saturate(t / f.t1);
                at -= normalizeSafe(flat(to - f.from), Vec3()) * (cfg.back * k * f.back * close * 4.0f * u1 * (1.0f - u1));
                const Vec3 goal(at.x - now.x, 0.0f, at.z - now.z);
                // A walker's foot starts from rest, a runner's leaves the ground with the knee.
                const float rise = saturate(t / f.t1);
                const float up = f.high * std::min(lerpf(smoothstep01(rise), rise * (2.0f - rise), loco.running()), smoothstep01((1.0f - t) / (1.0f - f.t2)));
                // No faster than a leg can, whatever has changed its mind.
                const Vec3 last(f.at.x - now.x, 0.0f, f.at.z - now.z);
                f.off = last + clampLength(goal - last, 13.0f * vk * dt);
                f.lift += clampf(up - f.lift, -4.5f * vk * dt, lerpf(4.5f, 9.0f, loco.running()) * vk * dt);
                f.lift = std::max(f.lift, std::min(over(f.off), f.lift + 9.0f * vk * dt));
            } else {
                f.off += (f.want - f.off) * saturate(2.2f * dt / std::max(f.dur - f.t + dt, dt));
                f.lift = std::max(0.0f, f.lift - 2.2f * k * dt);
            }
        } else {
            if (f.swinging) {
                // Down: whatever the gait chose at the last moment, not in anybody.
                Vec3 plant = leg.contact;
                plant.y = floorY;
                f.want = freeSpot(plant, yaw, cs, i, other, f.want, cap, n);
                f.high = 0.0f;
                f.over = false;
            }
            const Vec3 at = now + f.off + Vec3(0, floorY, 0);
            const Foot& o = m_foot[1 - i];
            if (!f.own && n > 0 && cs.speed < 0.25f * vk && !o.own && !loco.legDebug(1 - i).swinging &&
                plantDepth(at, yaw, 0.0f, cap, n) > 0.01f + cfg.beside) {
                // Standing on somebody who was not there when the foot came down:
                // a step of its own, up and off.
                f.own = true;
                f.t = 0.0f;
                f.from = at;
                f.want = f.off + freeSpot(at, yaw, cs, i, other, Vec3(), cap, n);
            }
            if (f.own) {
                f.t += dt;
                const float t = saturate(f.t / 0.36f);
                const Vec3 to = now + f.want;
                float high = 0.05f * k;
                for (int s = 0; s <= 8; ++s) high = std::max(high, liftOver(lerp(f.from, to + Vec3(0, floorY, 0), s / 8.0f), yaw, cap, n));
                f.off = flat(lerp(f.from, to, smoothstep01((t - 0.2f) / 0.6f))) - now;
                const float up = high * std::min(smoothstep01(t / 0.35f), smoothstep01((1.0f - t) / 0.35f));
                f.lift += clampf(up - f.lift, -4.5f * vk * dt, 4.5f * vk * dt);
                if (t >= 1.0f) f.own = false;
            } else {
                // Late: the gait has put its foot down and this one is not there
                // yet. It goes on, over them as long as it is over them.
                f.off += clampLength((f.want - f.off) * (1.0f - std::exp(-30.0f * dt)), 9.0f * vk * dt);
                f.lift = std::max(over(f.off), f.lift - 3.5f * k * dt);
            }
        }
        f.swinging = leg.swinging;
        f.at = now + f.off;

        ankle[i] = pose.worldPos[(size_t)rig.foot[i]] + f.off;
        // Off the ground on a path of its own the foot is carried level. The heel
        // comes back over the toes as they rise: they may not reach forward into
        // whoever lies right in front of them.
        level[i] = 0.0f;
        if (f.over || f.own) {
            const float t = f.own ? saturate(f.t / 0.36f) : saturate((f.t - f.t0) / std::max(f.dur - f.t0, dt));
            level[i] = std::min(smoothstep01(t / 0.16f), smoothstep01((1.0f - t) / 0.18f));
            // Gone by the middle of the step, where the gait's foot is flat anyway.
            const Vec3 sole2 = now + f.off;
            const float keep = level[i] * smoothstep01((0.6f - t) / 0.35f);
            ankle[i].x = lerpf(ankle[i].x, sole2.x, keep);
            ankle[i].z = lerpf(ankle[i].z, sole2.z, keep);
        }
        const float sole = leg.contact.y - floorY;
        ankle[i].y += std::max(0.0f, f.lift - std::max(sole, 0.0f));
    }

    // ---- the hips go half the way of the feet, and down when a leg is short --
    const Vec3 lean = clampLength((m_foot[0].want + m_foot[1].want) * 0.48f, 0.24f * k);
    m_hips = dampV(m_hips, lean, 7.0f, dt);
    const float reach = (rig.thighLen + rig.calfLen) * 0.992f;
    float drop = 0.0f;
    for (int i = 0; i < 2; ++i) {
        const Vec3 hip = pose.worldPos[(size_t)rig.thigh[i]] + m_hips;
        const float across = lengthXZ(ankle[i] - hip);
        const float up = std::sqrt(std::max(reach * reach - across * across, 0.0f));
        drop = std::max(drop, hip.y - ankle[i].y - up);
    }
    m_drop = damp(m_drop, clampf(drop, 0.0f, 0.16f * k), 16.0f, dt);

    Quat foot[2];
    Vec3 pole[2];
    for (int i = 0; i < 2; ++i) {
        foot[i] = pose.worldRot[(size_t)rig.foot[i]];
        const Vec3 hip = pose.worldPos[(size_t)rig.thigh[i]], knee = pose.worldPos[(size_t)rig.calf[i]];
        const Vec3 line = normalizeSafe(pose.worldPos[(size_t)rig.foot[i]] - hip, Vec3(0, -1, 0));
        const float yaw = quatYawOf(foot[i]);
        pole[i] = normalizeSafe((knee - hip) - line * dot(knee - hip, line), ahead(yaw)) + ahead(cs.yaw) * 0.15f;
        // A foot that goes over somebody is carried level, toes up.
        foot[i] = slerp(foot[i], Quat::rotY(yaw) * Quat::rotX(-0.12f), level[i]);
    }
    const Quat rootInv = conjugate(pose.worldRot[(size_t)sk.bones[(size_t)rig.pelvis].parent]);
    pose.localPos[(size_t)rig.pelvis] += rotate(rootInv, m_hips - Vec3(0, m_drop, 0));
    pose.computeWorld(sk);
    for (int i = 0; i < 2; ++i) {
        solveTwoBoneIK(pose, sk, rig.thigh[i], rig.calf[i], ankle[i], pole[i], rig.thighLen, rig.calfLen, 1.0f);
        pose.setWorldRot(sk, rig.foot[i], foot[i]);
    }
    pose.computeWorld(sk);

    // ---- what is left of a leg in somebody: a foot in the air goes up a little
    // more, and the knee swings away from them ------------------------------
    const auto legIn = [&](int i, Vec3& away) {
        const Vec3 a = pose.worldPos[(size_t)rig.foot[i]], b = pose.worldPos[(size_t)rig.calf[i]];
        const Vec3 h = pose.worldPos[(size_t)rig.thigh[i]], toe = pose.worldPos[(size_t)rig.toe[i]];
        float in = -1e9f;
        for (int j = 0; j < n; ++j)
            for (int s = 0; s < 3; ++s) {
                Vec3 p, q;
                const float r = (s == 2 ? kSole * rig.footScale : (s ? 0.075f : 0.05f) * k) + cap[j].r;
                closest(s == 2 ? toe : s ? h : a, s == 2 ? a : b, cap[j].a, cap[j].b, p, q);
                const float d = r - length(p - q);
                if (d > in) { in = d; away = normalizeSafe(p - q, Vec3(0, 1, 0)); }
            }
        return in;
    };
    for (int it = 0; it < 4 && n > 0; ++it) {
        bool moved = false;
        for (int i = 0; i < 2; ++i) {
            Vec3 away;
            const float in = legIn(i, away);
            if (in <= 0.004f) continue;
            const Vec3 wasAnkle = ankle[i], wasPole = pole[i];
            const float wasLift = m_foot[i].lift;
            if (m_foot[i].swinging && it < 2) {
                const float up = std::min(in * 1.1f, 2.5f * vk * dt);
                ankle[i].y += up;
                m_foot[i].lift += up;
            }
            const Vec3 straight = normalizeSafe(pole[i], ahead(cs.yaw)), u = ahead(cs.yaw), right(u.z, 0.0f, -u.x);
            const float push = std::min(in * 7.0f, 0.5f);
            const auto bend = [&](const Vec3& way) {
                pole[i] = straight + way * push;
                solveTwoBoneIK(pose, sk, rig.thigh[i], rig.calf[i], ankle[i], pole[i], rig.thighLen, rig.calfLen, 1.0f);
                pose.setWorldRot(sk, rig.foot[i], foot[i]);
                pose.computeWorld(sk);
                Vec3 unused;
                return legIn(i, unused);
            };
            // Out of one limb and deeper into the next one is no way out: then to
            // one side or the other, whichever leaves the leg freer.
            float now = bend(away);
            if (now > in) {
                const float r = bend(right), l = bend(right * -1.0f);
                now = r < l ? bend(right) : l;
            }
            if (now > in) {
                ankle[i] = wasAnkle; pole[i] = wasPole; m_foot[i].lift = wasLift;
                solveTwoBoneIK(pose, sk, rig.thigh[i], rig.calf[i], ankle[i], pole[i], rig.thighLen, rig.calfLen, 1.0f);
                pose.setWorldRot(sk, rig.foot[i], foot[i]);
                pose.computeWorld(sk);
                continue;
            }
            moved = true;
        }
        if (!moved) break;
    }
}

void Underfoot::fall(float dt, const FloorPeople& floor, int self, const Knockdown& kd, Pose& pose) {
    for (Foot& f : m_foot) f = Foot();
    m_hips = Vec3();
    m_drop = m_trip = 0.0f;
    m_haveToe = false;

    if (!kd.active() || kd.staggering()) { m_raised = 0.0f; m_tip = 0.0f; m_busy = false; return; }

    // The one who came down later is the one on top.
    const LowBody* me = floor.low(self);
    const float age = me ? me->age : 0.0f;
    float need = 0.0f;
    BodyShape s;
    bool have = false;
    const Vec3 at = pose.worldPos[(size_t)m_rig->root];
    const Vec3 going = m_haveRoot ? clampLength(flat(at - m_root) * (0.05f / std::max(dt, 1e-3f)), 0.35f) : Vec3();
    m_root = at;
    m_haveRoot = true;
    Vec3 rest = m_rest;                      // where the weight lies on them
    for (const LowBody& b : floor.bodies()) {
        if (b.id == self || !b.lying() || b.age < age || (b.age == age && b.id < self)) continue;
        if (!have) { shapeFromPose(*m_rig, pose, s); have = true; }
        // Here, and where the slide will have taken it in a moment.
        for (int it = 0; it < 10; ++it) {
            TouchContact c;
            BodyShape up = s;
            slide(up, Vec3(0, need, 0) + (it < 5 ? Vec3() : going));
            if (touchBodies(up, b.shape, -0.01f, &c, 1) == 0) { if (it < 5) it = 4; else break; continue; }
            if (it < 5) rest = c.point;
            need += (c.depth - 0.005f) / std::max(c.normal.y, 0.45f);
        }
    }
    need = std::min(need, 0.45f * m_rig->scale);
    // The knockdown starts from a pose of its own, in one frame: so does this.
    m_raised = need > m_raised ? (age <= 2.0f * dt ? need : std::min(need, m_raised + 6.0f * dt)) : std::max(need, m_raised - 1.6f * dt);
    // Lying across somebody is lying ON them with one end on the ground, not
    // hanging level in the air: tip about the place that carries.
    const Vec3 hips = pose.worldPos[(size_t)m_rig->pelvis];
    const Vec3 spine = pose.worldPos[(size_t)m_rig->head] - hips;
    const Vec3 u = normalizeSafe(flat(spine), Vec3(0, 0, 1));
    const float level = saturate(1.4f * lengthXZ(spine) / std::max(length(spine), 1e-3f) - 0.4f);
    float tip = 0.0f;
    if (need > 0.01f) {
        const float head = dot(pose.worldPos[(size_t)m_rig->headEnd] - rest, u);
        const float feet = dot(pose.worldPos[(size_t)m_rig->foot[0]] - rest, u);
        const float com = dot(hips - rest, u) + 0.05f * m_rig->scale;
        const float arm = com > 0.0f ? head : feet;          // the heavier end goes down
        if (std::fabs(arm) > 0.35f * m_rig->scale)
            tip = signf(com) * std::asin(clampf(0.85f * need / std::fabs(arm), 0.0f, 0.45f)) * level;
    }
    m_tip = damp(m_tip, tip, 11.0f, dt);
    if (std::fabs(m_tip) < 1e-4f && need <= 0.0f) m_tip = 0.0f;
    m_busy = m_raised > 0.0f || m_tip != 0.0f;
    if (!m_busy) return;
    if (need > 0.01f) m_rest = rest;
    const Quat q = Quat::axisAngle(normalizeSafe(cross(Vec3(0, 1, 0), u), Vec3(1, 0, 0)), m_tip);
    const size_t root = (size_t)m_rig->root;
    pose.localPos[root] = m_rest + rotate(q, pose.localPos[root] - m_rest) + Vec3(0, m_raised, 0);
    pose.localRot[root] = q * pose.localRot[root];
    pose.computeWorld(m_rig->skel);
}

} // namespace pm
