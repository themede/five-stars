// Behind counters and stoves, with a broom; and what people do for pleasure: play,
// dance, box, pray. A tool is placed first and the hands go to it.
#include "FolkBody.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace folk {
namespace {

float desk(const Body& b, float usual = 0.98f) { return b.m(b.fit.table > 0.0f ? b.fit.table : usual); }
float edge(const Body& b) { return b.m(b.fit.tableAt); }

// On the feet, bent a little over the work. `over` leans, `yaw` turns the chest.
void busy(Body& b, float over, float yaw = 0.0f, float wide = 0.12f, float back = 0.0f) {
    Body::Stance s = b.idle(wide);
    s.tilt = 0.45f * over; s.back = back - 0.10f * over;
    s.weight = 0.6f * s.weight + 0.4f * clampf(yaw * 2.0f, -1.0f, 1.0f);
    b.stand(s);
    b.spine(0.75f * over, yaw, -0.06f * s.weight);
}

void counter(Body& b) {
    // Both hands on it, or one hand and a hip; the eyes on the door and the room.
    const float lean_ = 0.5f + 0.5f * drift(b.t, b.seed + 300, 12.0f, 1.5f);
    busy(b, 0.10f + 0.10f * lean_);
    b.head(0.75f * drift(b.t, b.seed + 301, 5.0f, 0.9f), 0.06f);
    const float y = desk(b) + 0.045f, z = edge(b) + 0.07f;
    for (int i = 0; i < 2; ++i) {
        const float s = Body::sign(i);
        if (i == 0 && (b.seed & 8u)) { b.hip(0); continue; }
        b.reach(i, Vec3(s * 0.21f, y, z), Vec3(-s * 0.35f, 0, 1.0f), Vec3(0, -1, 0), Vec3(s * 0.8f, -0.5f, -0.6f));
    }
}

void wipe(Body& b) {
    const float on = spell(b.t, b.seed + 305, 13.0f, 0.62f, 0.7f), a = b.t * 4.2f;
    const float side = drift(b.t, b.seed + 306, 3.5f, 1.0f);
    busy(b, 0.20f + 0.16f * on, 0.12f * side * on, 0.13f);
    const float y = desk(b), z = edge(b);
    const Vec3 p(0.13f + 0.09f * side * on + 0.075f * std::cos(a) * on, y + 0.050f, z + 0.11f + 0.055f * std::sin(a) * on);
    b.lookAt(p, on, 0.6f * drift(b.t, b.seed + 301, 5.0f, 0.9f), 0.05f);
    b.reach(1, p, Vec3(-0.25f, 0, 1.0f), Vec3(0, -1, 0), Vec3(0.8f, -0.4f, -0.6f));
    b.item(FolkProp::Cloth, Vec3(p.x, y, p.z + 0.02f), Quat::rotY(0.3f * std::sin(a)), 2, Vec3(), Vec3(0, 0.050f, -0.02f) * b.out.scale);
    b.reach(0, Vec3(-0.20f, y + 0.045f, z + 0.07f), Vec3(0.35f, 0, 1.0f), Vec3(0, -1, 0), Vec3(-0.8f, -0.5f, -0.6f));
}

void till(Body& b) {
    const float on = spell(b.t, b.seed + 310, 11.0f, 0.45f, 0.4f), k = sq(std::sin(b.t * 6.5f + 1.5f * wander(b.t, b.seed + 311, 0.8f)));
    busy(b, 0.14f, 0.18f, 0.11f);
    const float y = desk(b), z = edge(b);
    const Vec3 keys(0.20f + 0.04f * drift(b.t, b.seed + 312, 0.7f, 0.25f), y + 0.17f - 0.025f * k * on, z + 0.13f);
    b.lookAt(keys, on, 0.7f * drift(b.t, b.seed + 301, 5.0f, 0.9f), 0.04f);
    b.reach(1, keys, Vec3(-0.10f, -0.35f, 1.0f), Vec3(0, -1, -0.2f), Vec3(0.7f, -0.9f, -0.4f));
    b.reach(0, Vec3(-0.18f, y + 0.045f, z + 0.08f), Vec3(0.35f, 0, 1.0f), Vec3(0, -1, 0), Vec3(-0.8f, -0.5f, -0.6f));
}

void cook(Body& b) {
    const float a = b.t * 3.4f, toss = spell(b.t, b.seed + 315, 8.0f, 0.14f, 0.35f);
    busy(b, 0.20f, 0.05f, 0.12f);
    const float y = desk(b, 0.92f) + 0.012f, z = edge(b) + 0.25f;
    const Vec3 pan(-0.03f, y + 0.06f * toss, z - 0.03f * toss);
    const Quat pq = Quat::rotY(0.45f) * Quat::rotX(-0.30f * toss);
    b.lookAt(pan, 0.9f - 0.6f * spell(b.t, b.seed + 316, 15.0f, 0.15f, 0.6f), 0.7f, 0.0f);
    const Vec3 handle(0.0f, 0.045f, -0.300f), hg = b.on(pan, pq, handle);
    b.item(FolkProp::Pan, pan, pq, 1, handle);
    b.grip(0, hg, rotate(pq, Vec3(0, 0.12f, 1)), Vec3(-0.9f, -0.6f, -0.3f));
    // The spatula goes round and scrapes.
    const Vec3 tip = pan + Vec3(0.055f * std::cos(a), 0.018f + 0.10f * toss, 0.055f * std::sin(a));
    const Vec3 up = normalize(Vec3(0.62f, 0.62f, -0.42f));
    b.grip(1, tip + up * b.m(0.26f), up, Vec3(0.9f, -0.7f, -0.3f));
    b.item(FolkProp::Spatula, tip, upAlong(up), 2, Vec3(), Vec3(0, 0.26f, 0));
}

// Long strokes to one side, a step back between them.
void sweep(Body& b) {
    const float a = b.t * 2.3f + 0.4f * wander(b.t, b.seed + 320, 0.2f), stroke = std::sin(a), lift = std::max(0.0f, -std::cos(a));
    busy(b, 0.36f, 0.16f * stroke, 0.15f);
    const float w = b.m(1.0f);
    const Vec3 foot(0.06f + 0.26f * stroke, 0.035f * lift * w, 0.60f), top(0.06f - 0.05f * stroke, 1.33f, 0.23f);
    const Vec3 up = normalize(top - foot);
    const Quat q = upAlong(up);
    const Vec3 high(0, 1.23f * b.out.scale, 0), low(0, 0.99f * b.out.scale, 0);
    b.lookAt(foot, 0.75f, 0.4f * drift(b.t, b.seed + 321, 6.0f, 1.0f), 0.1f);
    b.item(FolkProp::Broom, foot, q, 3, high, low);
    b.grip(0, b.on(foot, q, high), up, Vec3(-1.0f, -0.35f, -0.2f));
    b.grip(1, b.on(foot, q, low), up, Vec3(1.0f, -0.6f, -0.5f));
}

void tray(Body& b) {
    const Body::Stance s = b.idle(0.09f);
    b.stand(s);
    b.spine(-0.02f, 0, -0.07f * s.weight);
    b.head(0.7f * drift(b.t, b.seed + 325, 5.0f, 0.9f), 0.03f);
    const Vec3 p(0.300f, 1.330f + 0.006f * wander(b.t, b.seed + 326, 0.3f), 0.255f);
    b.reach(1, p, Vec3(0.45f, 0.0f, 0.9f), Vec3(0, 1, 0), Vec3(0.5f, -1.0f, -0.1f));
    b.item(FolkProp::Tray, p + Vec3(0, 0.012f, 0.0f), Quat::rotY(0.3f), 2);
    b.hang(0, 0.04f, 0.11f, 0.3f);
}

// Round the head of whoever is in the chair: comb in the left, scissors in the right.
void barber(Body& b) {
    const float w = drift(b.t, b.seed + 330, 5.0f, 1.2f), snip = std::sin(b.t * 13.0f);
    busy(b, 0.14f, 0.10f * w, 0.13f);
    const Vec3 h(0.03f * w, desk(b, 1.24f), edge(b) + 0.10f);
    b.lookAt(h, 0.95f);
    const Vec3 cut = h + Vec3(0.125f, 0.03f + 0.03f * w, -0.015f + 0.02f * drift(b.t, b.seed + 331, 1.6f, 0.4f));
    b.reach(1, cut, Vec3(-0.65f, 0.20f + 0.03f * snip, 0.75f), Vec3(-0.7f, -0.5f, -0.4f), Vec3(1.0f, -0.35f, -0.2f));
    b.inHand(FolkProp::Scissors, 1, 1.45f);
    b.reach(0, h + Vec3(-0.125f, 0.05f + 0.02f * w, 0.0f), Vec3(0.55f, 0.25f, 0.75f), Vec3(0.8f, -0.5f, -0.2f), Vec3(-1.0f, -0.35f, -0.2f));
}

// From the box to the shelf, one at a time.
void shelf(Body& b) {
    const float u = wrap01(b.t / (6.5f + 1.5f * unit(b.seed, 335)) + unit(b.seed, 336));
    const float up = smoothstep01((u - 0.10f) / 0.22f) * smoothstep01((0.86f - u) / 0.22f);
    const bool full = u < 0.52f;
    busy(b, 0.12f * (1.0f - up), 0.0f, 0.12f);
    const float side = 0.12f * drift(b.t, b.seed + 337, 13.0f, 1.0f);
    const Vec3 low(0.0f, 1.02f, 0.30f), high = Vec3(side, 0, 0) + b.within(0, b.within(1, Vec3(0, desk(b, 1.50f) + 0.10f, edge(b) - 0.02f), 0.52f), 0.52f);
    const Vec3 c = lerp(low, high, up) + Vec3(0, 0, -0.05f) * (4.0f * up * (1.0f - up));
    b.lookAt(c + Vec3(0, 0, 0.1f), 0.9f);
    const Vec3 l(-0.080f, 0, 0), g(0.080f, 0, 0);
    if (full) b.item(FolkProp::Carton, c, Quat::identity(), 3, l, g);
    for (int i = 0; i < 2; ++i) {
        const float s = Body::sign(i);
        b.reach(i, b.on(c, Quat::identity(), i ? g : l) + Vec3(full ? 0.0f : s * 0.015f, 0, 0), Vec3(-s * 0.10f, 0.35f, 1.0f), Vec3(-s, 0, 0), Vec3(s * 0.75f, -1.0f, -0.2f));
    }
}

// ---- music -----------------------------------------------------------------------
void seatOrFeet(Body& b, float sway, float lean_) {
    if (b.who.role == 1) {
        Body::Seat s;
        s.back = 0.02f; s.slump = 0.08f + lean_; s.apart = 0.18f; s.turn = 0.04f * sway;
        b.sit(s);
        return;
    }
    Body::Stance s;
    s.wide = 0.125f; s.stagger = 0.10f; s.toe = 0.2f; s.weight = 0.55f * sway; s.tilt = 0.3f * lean_;
    b.stand(s);
    b.spine(0.7f * lean_, 0.05f * sway, -0.05f * sway);
}

void sax(Body& b) {
    const float sway = std::sin(b.t * 1.9f) * 0.7f + 0.3f * wander(b.t, b.seed + 340, 0.12f), phrase = 0.5f + 0.5f * drift(b.t, b.seed + 341, 4.5f, 1.2f);
    seatOrFeet(b, sway, 0.10f - 0.16f * phrase);
    b.head(0.05f * sway, 0.10f - 0.18f * phrase, 0.03f * sway);
    // Hung from the lips: the mouthpiece is where the mouth is, the rest follows.
    const Quat q = Quat::rotY(0.08f * sway) * Quat::rotX(0.10f - 0.30f * phrase) * Quat::rotZ(0.16f);
    const Vec3 piece(0, 0.30f, -0.115f), at = b.mouth() - rotate(q, piece) * b.inv;
    const Vec3 l(0, 0.115f, 0.0f), g(0, -0.150f, 0.0f), up = rotate(q, Vec3(0, 1, 0));
    b.item(FolkProp::Sax, at, q, 3, l, g);
    b.grip(0, b.on(at, q, l), up, Vec3(-1.0f, -0.8f, -0.1f));
    b.grip(1, b.on(at, q, g), up, Vec3(1.0f, -0.6f, -0.5f));
}

void violin(Body& b) {
    const float a = b.t * 2.6f + 1.2f * wander(b.t, b.seed + 345, 0.15f), sway = 0.6f * std::sin(b.t * 0.9f);
    seatOrFeet(b, sway, 0.03f + 0.02f * sway);
    // From the left collar bone, out to the left and ahead.
    const Quat q = Quat::rotY(-0.62f + 0.04f * sway) * Quat::rotX(0.02f + 0.03f * sway) * Quat::rotZ(-0.30f);
    const Vec3 at = b.chest(Vec3(-0.075f, 0.150f, 0.085f));
    b.head(-0.42f, 0.24f, 0.20f);
    const Vec3 neck(0, -0.012f, 0.455f + 0.015f * drift(b.t, b.seed + 346, 1.1f, 0.2f)), hold = b.on(at, q, neck);
    b.item(FolkProp::Violin, at, q, 1, neck);
    b.reach(0, hold, rotate(q, Vec3(0.35f, 0.95f, 0.15f)), rotate(q, Vec3(0.9f, 0.1f, -0.35f)), Vec3(-0.10f, -1.0f, 0.25f));
    // The bow crosses the strings between bridge and fingerboard; the arm draws it.
    const Vec3 cross_ = b.on(at, q, Vec3(0, 0.052f, 0.215f)), d = rotate(q, normalize(Vec3(1.0f, 0.10f, 0.02f)));
    const float u = 0.285f + 0.165f * std::sin(a), len = u * b.inv;
    const Vec3 frog = cross_ + d * len, n = rotate(q, Vec3(0, 1, 0)), up = normalize(n - d * dot(n, d));
    b.item(FolkProp::Bow, frog, quatFromBasis(cross(up, d), up, d), 2);
    b.reach(1, frog, normalize(Vec3(0.10f, -0.30f, 1.0f)), Vec3(-0.35f, -1.0f, 0.05f), Vec3(1.0f, -0.35f, -0.3f));
}

void buckets(Body& b) {
    Body::Seat s;
    s.back = -0.04f; s.slump = 0.24f; s.apart = 0.30f; s.ahead = -0.06f;
    b.sit(s);
    const float hit = b.t * 4.0f;
    b.head(0.30f * drift(b.t, b.seed + 350, 4.0f, 0.8f), 0.18f + 0.07f * std::sin(hit * PI));
    const float z0 = 0.62f, top = 0.385f;
    b.item(FolkProp::Buckets, Vec3(0, 0, b.m(z0)), Quat::identity());
    for (int i = 0; i < 2; ++i) {
        const float e = Body::sign(i);
        // Hands take turns, and which bucket is a pattern of two bars.
        const float u = hit + 0.5f * (float)i, k = std::floor(u), f = u - k;
        const auto spot = [&](float n) {
            const bool wide = unit(b.seed + (uint32_t)i, (uint32_t)((int)n % 16)) > 0.6f;
            return Vec3(e * (wide ? 0.245f : 0.165f), top, z0 + 0.02f);
        };
        const float raise = 0.20f * std::pow(std::sin(PI * f), 1.6f);
        const Vec3 tip = b.m(lerp(spot(k), spot(k + 1.0f), smoothstep01(f)) + Vec3(0, 0.012f + raise, 0));
        // The stick is as long as it is: the way to the hand is chosen, not the hand.
        const Vec3 d = normalize(Vec3(-e * 0.08f, -0.30f + 0.9f * raise, 0.80f)), hand = tip - d * b.m(0.33f);
        b.grip(i, hand, d, Vec3(e * 1.0f, -0.6f, -0.5f));
        b.item(FolkProp::Stick, hand, upAlong(d), 1 << i);
    }
}

void guitar(Body& b) {
    const float sway = std::sin(b.t * 2.2f);
    seatOrFeet(b, 0.5f * sway, 0.10f);
    b.head(-0.25f + 0.25f * drift(b.t, b.seed + 355, 5.0f, 1.0f), 0.20f + 0.04f * std::sin(b.t * 4.4f));
    const bool sits = b.who.role == 1;
    const Vec3 at = sits ? b.at(b.r.pelvis) + Vec3(0.085f, 0.175f, 0.215f) : b.at(b.r.spine1) + rotate(b.rot(b.r.spine1), Vec3(0.075f, 0.030f, 0.190f));
    const Quat q = Quat::rotY(0.22f) * Quat::rotZ(-0.34f) * Quat::rotX(-0.10f);
    const Vec3 neck(-0.400f + 0.05f * drift(b.t, b.seed + 356, 2.0f, 0.3f), -0.008f, 0.030f);
    const Vec3 strum(0.090f, -0.055f * std::sin(b.t * 8.8f), 0.085f);
    b.item(FolkProp::Guitar, at, q, 3, neck, strum);
    b.reach(0, b.on(at, q, neck), rotate(q, Vec3(0.10f, 0.95f, -0.10f)), rotate(q, Vec3(0.45f, 0.1f, 0.9f)), Vec3(-0.55f, -1.0f, -0.1f));
    b.reach(1, b.on(at, q, strum), rotate(q, Vec3(-0.9f, -0.35f, -0.05f)), rotate(q, Vec3(0, 0.1f, -1)), Vec3(1.0f, -0.15f, -0.7f));
}

// ---- moving for its own sake ------------------------------------------------------
// Side, together, side, together. A foot in the air lands and stays until its turn.
void dance(Body& b) {
    const float u = b.t * (1.85f + 0.2f * unit(b.seed, 360)) + 4.0f * unit(b.seed, 361), four = std::floor(u / 4.0f), at = u - 4.0f * four, w = 0.115f;
    // Where a foot is after each beat; each moves on two of the four.
    static const float kStep[2][5] = { { 0, 0, 0.22f, 0, 0 }, { 0, 0.22f, 0.22f, 0.22f, 0 } };
    const int k = (int)at;
    const float f = smootherstep01((at - (float)k) / 0.62f);
    Vec3 foot[2];
    float lift[2];
    for (int i = 0; i < 2; ++i) {
        const float from = kStep[i][k], to = kStep[i][k + 1], go = from == to ? 0.0f : 4.0f * f * (1.0f - f);
        lift[i] = go;
        foot[i] = Vec3(Body::sign(i) * w + lerpf(from, to, f), b.r.ankleHeight + 0.055f * go, 0.0f);
    }
    const float mid = 0.5f * (foot[0].x + foot[1].x), dip = 0.030f + 0.022f * std::cos(TWO_PI * u), hip = std::sin(PI * u);
    const Quat q = Quat::rotY(0.16f * std::sin(HALF_PI * u)) * Quat::rotZ(0.07f * hip);
    Vec3 h(mid + 0.035f * hip, 0, 0.0f);
    h.y = std::min(b.hipsOver(h, q, foot[0], foot[1]), b.r.hipHeight + 0.05f) - dip;
    b.pelvis(h, q);
    for (int i = 0; i < 2; ++i) b.leg(i, foot[i], 0.35f * lift[i], Body::sign(i) * 0.18f, Vec3(Body::sign(i) * 0.25f, 0, 1));
    b.spine(0.05f + 0.03f * std::cos(TWO_PI * u), -0.22f * std::sin(HALF_PI * u), -0.10f * hip);
    b.head(0.25f * drift(b.t, b.seed + 362, 3.0f, 0.7f), 0.06f * std::cos(TWO_PI * u), 0.08f * hip);
    const float high = 0.5f + 0.5f * drift(b.t, b.seed + 363, 7.0f, 1.0f);
    for (int i = 0; i < 2; ++i) {
        const float s = Body::sign(i), c = std::sin(PI * u + (i ? 0.0f : PI));
        const Vec3 low = Vec3(s * 0.26f, -0.255f + 0.05f * c, 0.240f + 0.05f * c), up = Vec3(s * 0.31f, 0.165f + 0.06f * c, 0.200f);
        b.reach(i, b.at(b.r.chest) + lerp(low, up, high * high), Vec3(-s * 0.45f, 0.35f + 0.6f * high, 0.8f), Vec3(-s, -0.2f, 0.1f), Vec3(s * 1.0f, -0.8f + 0.4f * high, -0.3f));
    }
}

void dribble(Body& b) {
    const float per = 1.75f, u = wrap01(b.t * per), R = 0.12f;
    Body::Stance s;
    s.wide = 0.19f; s.stagger = 0.18f; s.toe = 0.2f; s.drop = 0.10f; s.tilt = 0.24f; s.back = -0.05f;
    s.weight = 0.25f * drift(b.t, b.seed + 366, 3.0f, 0.8f);
    b.stand(s);
    b.spine(0.16f, 0.10f, 0.0f);
    b.head(0.7f * drift(b.t, b.seed + 365, 2.6f, 0.6f), -0.02f);
    // The hand goes down with the ball and lets it go; it comes back up to the hand.
    const float top = 0.92f, let = 0.74f, a = 0.34f;
    float y;
    if (u < a) y = lerpf(top, let, smoothstep01(u / a) * 0.65f + 0.35f * sq(u / a));
    else {
        const float f = (u - a) / (1.0f - a);
        y = f < 0.40f ? lerpf(let, R, std::pow(f / 0.40f, 1.15f)) : lerpf(R, top, 1.0f - sq(1.0f - (f - 0.40f) / 0.60f));
    }
    const Vec3 ball(0.315f, b.m(y), 0.300f);
    const float hand = u < a ? y : lerpf(let, top, smoothstep01((u - a) / (0.85f * (1.0f - a))));
    b.item(FolkProp::Ball, ball, Quat::rotX(b.t * 2.0f), u < a ? 2 : 0, Vec3(), Vec3());
    const Vec3 on(ball.x, b.m(std::max(hand, y) + R) + 0.012f, ball.z);
    b.out.item[b.out.items - 1].grip[1] = on * b.out.scale;
    b.reach(1, on, Vec3(-0.05f, -0.05f, 1.0f), Vec3(0, -1, 0), Vec3(0.9f, -0.2f, -0.8f));
    b.reach(0, b.chest(Vec3(-0.27f, -0.25f, 0.27f)), Vec3(0.3f, 0.3f, 1.0f), Vec3(0.4f, -1.0f, 0), b.easy(0));
}

void stretch(Body& b) {
    // Up on both arms, over to one side, over to the other, down, and a rest.
    const float u = wrap01(b.t / 22.0f + unit(b.seed, 370)) * 5.0f;
    auto phase = [&](float k) { return smootherstep01((u - k) / 0.35f) * smootherstep01((k + 1.15f - u) / 0.35f); };
    const float up = phase(0.0f), left = phase(1.0f), right = phase(2.0f), down = phase(3.0f), side = left - right;
    Body::Stance s;
    s.wide = 0.17f; s.toe = 0.15f; s.weight = 0.35f * side; s.tilt = 0.75f * down; s.back = -0.16f * down; s.drop = 0.03f * down;
    b.stand(s);
    b.spine(0.75f * down - 0.10f * up, 0.0f, 0.42f * side);
    b.head(0.0f, 1.0f * down - 0.35f * up, 0.30f * side);
    for (int i = 0; i < 2; ++i) {
        const float e = Body::sign(i), over = saturate(up + (i ? left : right)), low = down;
        const Vec3 rest = b.at(b.r.upperarm[i]) + Vec3(e * 0.095f, -0.560f, 0.060f);
        const Vec3 high = b.at(b.r.upperarm[i]) + rotate(b.rot(b.r.chest), Vec3(-e * (0.10f + 0.10f * (side * -e > 0 ? 1.0f : 0.0f) * std::fabs(side)), 0.555f, 0.05f));
        const Vec3 toes = Vec3(e * 0.12f, 0.36f, 0.27f);
        // The way up goes out and round, not through the face.
        Vec3 p = lerp(rest, high, over) + Vec3(e * 0.32f, 0, 0.12f) * (4.0f * over * (1.0f - over));
        p = lerp(p, toes, low);
        const Vec3 f = lerp(lerp(Vec3(0, -1, 0.1f), Vec3(-e * 0.15f, 1.0f, 0.0f), over), Vec3(0, -1, 0.15f), low) + Vec3(e * 0.6f, 0, 0) * (4.0f * over * (1.0f - over));
        b.reach(i, p, f, Vec3(-e, 0, -0.15f), Vec3(e, -0.2f + 0.5f * over, -0.6f));
    }
}

// Shadow boxing: a guard, a bounce, a jab, now and then the other hand behind it.
void box(Body& b) {
    const float u = b.t * 0.95f + unit(b.seed, 375), k = std::floor(u), f = u - k;
    const uint32_t n = mix(b.seed + 376, (uint32_t)(int)k);
    auto punch = [&](float at) { const float x = (f - at) / 0.34f; return x <= 0.0f || x >= 1.0f ? 0.0f : std::pow(std::sin(PI * std::pow(x, 0.7f)), 1.4f); };
    const float jab = (n % 3u) ? punch(0.05f) : 0.0f, right = (n % 4u) == 1u ? punch(0.40f) : 0.0f;
    Body::Stance s;
    s.wide = 0.13f; s.stagger = 0.30f; s.toe = 0.25f; s.turn = 0.42f - 0.55f * right; s.drop = 0.045f + 0.012f * std::sin(b.t * 7.0f);
    s.weight = 0.25f * std::sin(b.t * 3.5f) + 0.2f * (right - jab); s.tilt = 0.06f;
    b.stand(s);
    b.spine(0.14f, -0.22f * right + 0.12f * jab, 0.0f, 0.06f);
    b.head(0.0f, 0.10f);
    const Vec3 chin = b.at(b.r.head);
    const Vec3 guard[2] = { chin + Vec3(-0.085f, -0.055f, 0.275f), chin + Vec3(0.090f, -0.090f, 0.175f) };
    const Vec3 out[2] = { b.at(b.r.upperarm[0]) + Vec3(0.085f, 0.075f, 0.560f), b.at(b.r.upperarm[1]) + Vec3(-0.140f, 0.060f, 0.545f) };
    for (int i = 0; i < 2; ++i) {
        const float e = Body::sign(i), go = i ? right : jab;
        // The fist turns over on the way: the palm ends facing the floor.
        b.reach(i, lerp(guard[i], out[i], go), lerp(Vec3(-e * 0.25f, 0.80f, 0.55f), Vec3(0, 0.02f, 1.0f), go), lerp(Vec3(-e, 0, -0.4f), Vec3(-e * 0.3f, -1.0f, 0), go), Vec3(e * 0.45f, -1.0f, -0.25f));
    }
}

void kneel(Body& b) {
    // `seat` is the kneeler here, `table` the rail to rest the hands on.
    const float y = b.m(b.fit.seat) + 0.062f;
    const Quat q = Quat::rotX(0.05f);
    b.pelvis(Vec3(0, y + 0.425f + 0.05f, -0.045f), q);
    for (int i = 0; i < 2; ++i) {
        const float e = Body::sign(i);
        b.leg(i, Vec3(e * 0.105f, y + 0.028f - 0.6f * b.m(b.fit.seat) * 0.5f, -0.400f), 1.25f, e * 0.05f, Vec3(e * 0.05f, -0.9f, 1.0f));
    }
    b.spine(0.14f);
    b.head(0.0f, 0.50f + 0.08f * drift(b.t, b.seed + 380, 14.0f, 3.0f));
    const bool rail = b.fit.table > 0.0f;
    const Vec3 c = rail ? Vec3(0, b.m(b.fit.table) + 0.085f, edge(b) + 0.03f) : b.chest(Vec3(0, -0.085f, 0.225f));
    for (int i = 0; i < 2; ++i) {
        const float e = Body::sign(i);
        b.reach(i, c + Vec3(e * 0.014f, 0, 0), Vec3(-e * 0.06f, 0.95f, 0.45f), Vec3(-e, 0, 0), Vec3(e * 0.55f, -1.0f, -0.1f));
    }
}

} // namespace

bool poseWork(Body& b, FolkAct a) {
    switch (a) {
    case FolkAct::Counter: counter(b); return true;
    case FolkAct::Wipe:    wipe(b); return true;
    case FolkAct::Till:    till(b); return true;
    case FolkAct::Cook:    cook(b); return true;
    case FolkAct::Sweep:   sweep(b); return true;
    case FolkAct::Tray:    tray(b); return true;
    case FolkAct::Barber:  barber(b); return true;
    case FolkAct::Shelf:   shelf(b); return true;
    case FolkAct::Sax:     sax(b); return true;
    case FolkAct::Violin:  violin(b); return true;
    case FolkAct::Buckets: buckets(b); return true;
    case FolkAct::Guitar:  guitar(b); return true;
    case FolkAct::Dance:   dance(b); return true;
    case FolkAct::Dribble: dribble(b); return true;
    case FolkAct::Stretch: stretch(b); return true;
    case FolkAct::Box:     box(b); return true;
    case FolkAct::Kneel:   kneel(b); return true;
    default: return false;
    }
}

} // namespace folk
} // namespace pm
