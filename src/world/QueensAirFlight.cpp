// QueensAirFlight.cpp - the timetable of Marsh Point, and the flying itself: every
// position is worked out from the time, nothing is remembered between two calls.
#include "QueensAir.h"

namespace pm { namespace queenspart {
namespace air {
// ================================ ways and speeds =============================
Way::Way(const std::vector<Vec3>& p, const std::vector<float>& radius) {
    Vec3 from = p[0];
    for (size_t i = 1; i < p.size(); ++i) {
        const Vec3 d = normalize(p[i] - p[i - 1]);
        const float yaw = std::atan2(d.x, d.z);
        float cut = 0, turn = 0, r = 0;
        if (i + 1 < p.size()) {
            const Vec3 e = normalize(p[i + 1] - p[i]);
            turn = wrapPi(std::atan2(e.x, e.z) - yaw);
            r = radius[i - 1];
            cut = r * std::tan(.5f * std::fabs(turn));
        }
        const Vec3 to = p[i] - d * cut;
        const float l = dot(to - from, d);
        if (l > 1e-3f) m_p.push_back({ from, yaw, l, 0 });
        if (r > 0 && std::fabs(turn) > 1e-3f) m_p.push_back({ to, yaw, r * std::fabs(turn), signf(turn) / r });
        from = i + 1 < p.size() ? p[i] + normalize(p[i + 1] - p[i]) * cut : p[i];
    }
    for (const Piece& q : m_p) m_len += q.len;
}
Vec3 Way::at(float s, float& yaw, float& bend) const {
    s = clampf(s, 0, m_len);
    for (size_t i = 0; i < m_p.size(); ++i) {
        const Piece& q = m_p[i];
        if (s > q.len && i + 1 < m_p.size()) { s -= q.len; continue; }
        yaw = q.yaw + q.bend * s;
        bend = q.bend;
        if (q.bend == 0) return q.a + heading(q.yaw) * s;
        return q.a + Vec3(std::cos(q.yaw) - std::cos(yaw), 0, std::sin(yaw) - std::sin(q.yaw)) * (1 / q.bend);
    }
    return Vec3();
}
Run::Run(float v0_, float v_, float v1_, float a_, float len_) : v0(v0_), v(v_), v1(v1_), a(a_), len(len_) {
    const float need = (std::fabs(v * v - v0 * v0) + std::fabs(v * v - v1 * v1)) / (2 * a);
    if (need > len) v = std::sqrt(std::max({ .5f * (2 * a * len + v0 * v0 + v1 * v1), v0 * v0, v1 * v1 }));     // too short to reach it
    t0 = std::fabs(v - v0) / a;
    t2 = std::fabs(v - v1) / a;
    t1 = std::max(0.0f, len - .5f * (v0 + v) * t0 - .5f * (v + v1) * t2) / v;
}
float Run::at(float t, float* speed) const {
    float s, u;
    t = clampf(t, 0, time());
    if (t < t0) { u = v0 + signf(v - v0) * a * t; s = .5f * (v0 + u) * t; }
    else if (t < t0 + t1) { u = v; s = .5f * (v0 + v) * t0 + v * (t - t0); }
    else { const float w = time() - t; u = v1 + signf(v - v1) * a * w; s = len - .5f * (v1 + u) * w; }
    if (speed) *speed = u;
    return s;
}

namespace {
// ================================ the timetable ================================
// slots of 45 s; the third and the ninth are the light aeroplane's
struct Flight { AirKind kind; int stand, lands, leaves; const char* name; };
const Flight kFlight[kLiners] = {
    { AirKind::Jet, 4, 0, 7, "LK 214" }, { AirKind::Prop, 2, 3, 10, "TY 61" }, { AirKind::Jet, 1, 4, 11, "MR 880" }, { AirKind::Business, 5, 9, 17,
        "PRIVATE" }, { AirKind::Prop, 3, 6, 13, "TY 35" }
};
struct Manners {                     // how a kind is flown
    float app, sinkEnd, touchX;      // speed over the threshold, sink when the wheels touch, where
    int   exit;                      // which link it leaves the runway by
    float pull, rotate, cruise, climb;       // take-off run, m/s2; nose up at; speed afterwards; m/s upwards
    float turnX, turnR, away;        // where it banks north, how wide, how far it is followed
};
const Manners kManners[3] = {
    { 64, .35f, 3420, 0, 3.4f, 64, 84, 11.0f, 2150, 1400, 4200 }, { 54, .3f, 3440, 1, 3.0f, 53, 66, 8.5f, 2250, 1000, 3600 },
        { 60, .3f, 3430, 1, 3.8f, 58, 90, 14.0f, 2100, 1550, 4600 }
};
const float kStart = 6900, kGate = 3600, kFlare = .7f, kSlope = std::tan(3.0f * PI / 180.0f), kPark = 2.4f, kUncouple = 13.0f, kPushBy = 30.0f,
    kHoldX = kLinkX[2] - 25.0f;

// Everything about a flight that does not change with the time. Times count from the
// moment it lands over the end of the runway, x = kGate.
struct Plan {
    Flight f; Manners m;
    float tTouch, tFlare, hFlare, sink;
    Way in, push, out, up;
    float brake, tExit, sExit; Run taxiIn, pushing, taxiOut, lining;
    float tStop, tPush, tCoupled, tTaxi, tHold, tEnter, tRoll, tNose, tLift, tFast, tEnd;
    static float standZ(AirKind k) { return kNoseZ + shapeOf(k).nose; }
    static Way ways(const Flight& f, const Manners& m, int which) {
        const float xs = kStandX[f.stand], zs = standZ(f.kind), xl = kLinkX[m.exit];
        const Vec3 stop(xs, 0, zs), off(xs, 0, kTaxiZ), east(xs - kPushBy, 0, kTaxiZ), hold(kHoldX, 0, kTaxiZ), corner(kLinkX[2], 0, kTaxiZ),
            line(kLinkX[2], 0, kRunwayZ);
        if (which == 0) return Way({ Vec3(m.touchX, 0, kRunwayZ), Vec3(xl, 0, kRunwayZ), Vec3(xl, 0, kTaxiZ), off, stop }, { 28, 22, 22 });
        if (which == 1) return Way({ stop, off, east }, { 20 });
        if (which == 2) return Way({ east, hold }, {});
        return Way({ hold, corner, line, Vec3(m.turnX - m.turnR, 0, kRunwayZ), Vec3(m.turnX - m.turnR, 0, kRunwayZ + m.turnR + m.away) },
            { 22, 26, m.turnR });
    }
    static float lineLen() { return 3 + 34.56f + 5 + 40.84f + 6; }
    explicit Plan(const Flight& q)
        : f(q), m(kManners[(int)q.kind]), in(ways(f, m, 0)), push(ways(f, m, 1)), out(ways(f, m, 2)), up(ways(f, m, 3)),
            sExit(m.touchX - kLinkX[m.exit] - 28.0f),
          taxiIn(8, 8.5f, 0, .8f, in.len() - sExit), pushing(0, kPark, 0, .4f, push.len()), taxiOut(0, 13, 0, .9f, out.len()),
              lining(0, 7, 5, 1.0f, lineLen()) {
        sink = m.app * kSlope;
        tTouch = (kGate - m.touchX) / m.app;
        tFlare = tTouch - (sink - m.sinkEnd) / kFlare;
        hFlare = (sink * sink - m.sinkEnd * m.sinkEnd) / (2 * kFlare);
        brake = (m.app * m.app - 64) / (2 * sExit);
        tExit = tTouch + (m.app - 8) / brake;
        tStop = tExit + taxiIn.time();
        tEnter = (float)(kSlot * (f.leaves - f.lands));
        tHold = tEnter - 7;
        tTaxi = tHold - taxiOut.time();
        tCoupled = tTaxi - kUncouple;
        tPush = tCoupled - pushing.time();
        tRoll = tEnter + lining.time();
        tNose = tRoll + (m.rotate - 5) / m.pull;
        tLift = tNose + 2.2f;
        tFast = tNose + (m.cruise - m.rotate) / 1.3f;
        const float s = lineLen() + .5f * (5 + m.rotate) * (tNose - tRoll) + .5f * (m.rotate + m.cruise) * (tFast - tNose);
        tEnd = tFast + (up.len() - s) / m.cruise;
    }
    float born() const { return (kGate - kStart) / m.app; }
};
const Plan& planOf(int i) {
    static const Plan all[kLiners] = { Plan(kFlight[0]), Plan(kFlight[1]), Plan(kFlight[2]), Plan(kFlight[3]), Plan(kFlight[4]) };
    return all[i];
}
// Seconds of this flight's own day.
float local(double seconds, const Plan& p) {
    double t = std::fmod(seconds - kSlot * p.f.lands - p.born(), kAirDay);
    if (t < 0) t += kAirDay;
    return (float)t + p.born();
}
// The share of a turning speed that has passed by t: running, stopping at `off` over 9 s, started again at `on`.
float turned(float t, float from, float off, float on) {
    const float r = 9;
    float s = std::min(t, off) - from;
    if (t > off) { const float u = std::min(t - off, r); s += u - u * u / (2 * r); }
    if (t > on) { const float u = std::min(t - on, r); s += u * u / (2 * r) + std::max(0.0f, t - on - r); }
    return s;
}

PlaneAt liner(double seconds, int which) {
    const Plan& p = planOf(which);
    const Manners& m = p.m;
    const float t = local(seconds, p);
    PlaneAt a;
    a.kind = p.f.kind;
    a.there = t < std::min(p.tEnd, p.born() + (float)kAirDay - .5f);      // half a second of nowhere between two of its days
    const float off = p.tStop + 5, on = p.tPush + 9;                 // engines
    a.power = t < off ? 1 - smoothstep01((t - off + 1) / 6) : smoothstep01((t - on) / 9);
    a.power *= t < p.tTouch ? .5f : t < p.tRoll ? .3f : lerpf(.3f, 1.0f, smoothstep01((t - p.tRoll) / 3));
    a.spin = 15.0f * turned(t, p.born(), off, on);
    float bend = 0;
    if (t < p.tTouch) {                                              // down the slope, and the round-out
        const float d = t - p.tFlare;
        a.phase = AirPhase::Final;
        a.pos = Vec3(kGate - m.app * t, d < 0 ? p.hFlare - p.sink * d : p.hFlare - p.sink * d + .5f * kFlare * d * d, kRunwayZ);
        a.yaw = -HALF_PI;
        a.pitch = lerpf(.035f, .085f, smoothstep01((d + .8f) / 5));
        a.roll = .012f * std::sin(t * .9f) * saturate(-d * .1f);
        a.speed = m.app;
        a.gear = smoothstep01((t - p.born() - 9) / 7);
    } else if (t < p.tStop) {
        const float u = t - p.tTouch;
        float s;
        if (t < p.tExit) { a.speed = m.app - p.brake * u; s = .5f * (m.app + a.speed) * u; a.phase = AirPhase::Rollout; }
        else { s = p.sExit + p.taxiIn.at(t - p.tExit, &a.speed); a.phase = AirPhase::TaxiIn; }
        a.pos = p.in.at(s, a.yaw, bend);
        a.pitch = .085f * (1 - smoothstep01((u - .4f) / 3.6f));
        a.pos.y = -m.sinkEnd * .12f * std::exp(-7 * u) * std::sin(std::min(u * 8, PI));       // the legs give and come back
        a.brake = smoothstep01((u - .6f) / 1.4f) * (1 - smoothstep01((t - p.tExit + 5) / 4));
        if (a.brake > .1f) a.power = std::max(a.power, .7f * a.brake);
    } else if (t < p.tPush) {
        a.phase = AirPhase::Parked;
        a.pos = p.in.at(p.in.len(), a.yaw, bend);
    } else if (t < p.tTaxi) {                                        // backwards: the nose looks where it came from
        a.phase = AirPhase::Pushback;
        a.pos = p.push.at(p.pushing.at(t - p.tPush, &a.speed), a.yaw, bend);
        a.yaw += PI;
    } else if (t < p.tEnter) {
        a.phase = t < p.tHold ? AirPhase::TaxiOut : AirPhase::Hold;
        a.pos = p.out.at(p.taxiOut.at(t - p.tTaxi, &a.speed), a.yaw, bend);
    } else {
        float s;
        const float u = t - p.tRoll, v = t - p.tNose, w = t - p.tFast;
        if (u < 0) { s = p.lining.at(t - p.tEnter, &a.speed); a.phase = AirPhase::LineUp; }
        else if (v < 0) { a.speed = 5 + m.pull * u; s = Plan::lineLen() + .5f * (5 + a.speed) * u; a.phase = AirPhase::TakeOff; }
        else {
            const float run = Plan::lineLen() + .5f * (5 + m.rotate) * (p.tNose - p.tRoll);
            a.speed = std::min(m.rotate + 1.3f * v, m.cruise);
            s = run + (w < 0 ? .5f * (m.rotate + a.speed) * v : .5f * (m.rotate + m.cruise) * (p.tFast - p.tNose) + m.cruise * w);
            a.phase = t < p.tLift ? AirPhase::TakeOff : AirPhase::Climb;
        }
        a.pos = p.up.at(s, a.yaw, bend);
        const float g = t - p.tLift, rise = 2.2f, tr = m.climb / rise;
        if (g > 0) a.pos.y = g < tr ? .5f * rise * g * g : m.climb * (g - .5f * tr);
        a.pitch = (std::atan(m.climb / m.cruise) + .055f) * smootherstep01(v / 6.5f);
        a.gear = 1 - smoothstep01((g - 4) / 7);
        // The bank comes on before the turn and goes off after it.
        const float s0 = Plan::lineLen() + kLinkX[2] - 32 - m.turnX, s1 = s0 + HALF_PI * m.turnR;
        a.roll = std::atan(sq(m.cruise) / (9.8f * m.turnR)) * smoothstep01((s - s0) / 260 + .5f) * (1 - smoothstep01((s - s1) / 260 + .5f));
        a.power = std::max(a.power, .3f);
    }
    return a;
}

// ---- once round, touching the ground: a club's aeroplane with a pupil in it --------
const float kRoundX0 = 1980, kRoundX1 = 5892, kRoundZ = 2745, kRoundR = 300, kTouch = 3340;
float climb(float s, float len, float rise, float soft) {            // level at both ends
    s = clampf(s, 0, len);
    const float g = rise / (len - soft);
    return s < soft ? .5f * g * s * s / soft : s > len - soft ? rise - .5f * g * sq(len - s) / soft : g * (s - .5f * soft);
}
PlaneAt pupil(double seconds) {
    static const Way way({ Vec3(kTouch, 0, kRunwayZ), Vec3(kRoundX0, 0, kRunwayZ), Vec3(kRoundX0, 0, kRoundZ), Vec3(kRoundX1, 0, kRoundZ),
        Vec3(kRoundX1, 0, kRunwayZ), Vec3(kTouch, 0, kRunwayZ) },
                         { kRoundR, kRoundR, kRoundR, kRoundR });
    const double lap = .5 * kAirDay;
    const float v = way.len() / (float)lap, ahead = (kGate - kTouch) / v;
    double t = std::fmod(seconds - 2 * kSlot - ahead, lap);
    if (t < 0) t += lap;
    const float s = v * (float)t, left = way.len() - s, high = 210;
    PlaneAt a;
    a.kind = AirKind::Light;
    a.phase = AirPhase::Circuit;
    a.there = true;
    float bend;
    a.pos = way.at(s, a.yaw, bend);
    const float up = climb(s - 210, 2500, high, 260), down = climb(left - 12, 2700, high, 170);
    a.pos.y = std::min(up, down);
    a.pitch = .075f * smoothstep01((s - 150) / 130) * (1 - smoothstep01((s - 2350) / 330)) - .035f * smoothstep01((2650 - left) / 300) * smoothstep01((left - 60) / 160) + .05f * smoothstep01((150 - left) / 120) * smoothstep01((left + 2) / 30) ;
    // Four turns, all to the right.
    const float edge = HALF_PI * kRoundR, first = kTouch - kRoundX0 - kRoundR, across = kRoundZ - kRunwayZ - 2 * kRoundR,
        along = kRoundX1 - kRoundX0 - 2 * kRoundR;
    const float at[4] = { first, first + edge + across, first + 2 * edge + across + along, first + 3 * edge + 2 * across + along };
    for (float q : at) a.roll += std::atan(v * v / (9.8f * kRoundR)) * smoothstep01((s - q) / 70 + .5f) * (1 - smoothstep01((s - q - edge) / 70 + .5f));
    a.roll += .02f * std::sin((float)t * TWO_PI / 9) * smoothstep01(a.pos.y / 40);
    a.speed = v;
    a.power = a.pos.y < 1 ? .5f : .8f;
    a.spin = (float)std::fmod(seconds * 14.0, 6.283185307179586);
    return a;
}
PlaneAt airship(double seconds) {
    const float r = 330, w = TWO_PI / 300.0f, t = (float)std::fmod(seconds, 300.0);
    PlaneAt a;
    a.kind = AirKind::Airship;
    a.phase = AirPhase::Circuit;
    a.there = true;
    a.yaw = t * w;                                                   // round to the right
    a.pos = Vec3(3000 - r * std::cos(a.yaw), 215 + 7 * std::sin(3 * a.yaw), 1405 + r * std::sin(a.yaw));
    a.pitch = std::atan(21 * std::cos(3 * a.yaw) / r) + .02f * std::sin(5 * a.yaw);
    a.roll = .04f;
    a.speed = r * w;
    a.power = .4f;
    a.spin = (float)std::fmod(seconds * 11.0, 6.283185307179586);
    return a;
}
}

int standOf(int which) { return which >= 0 && which < kLiners ? kFlight[which].stand : -1; }
Turn turnOf(double seconds, int which) {
    const Plan& p = planOf(which);
    const float t = local(seconds, p);
    return { (double)(t - p.tStop), (double)(p.tPush - t) };
}
float pushSeconds(int which) { return planOf(which).pushing.time(); }
const Shape& shapeOf(AirKind k) {
    static const Shape all[(int)AirKind::Count] = {
        { 17.0f, -14.5f, 28.0f, 3.10f, 1.72f, 13.2f, 12.6f, 2.45f, 8.4f }, { 14.0f, -12.4f, 27.0f, 2.45f, 1.40f, 10.6f, 9.9f, 1.55f, 7.2f },
        { 9.6f, -7.0f, 15.5f, 1.72f, .92f, 7.2f, 6.0f, 1.10f, 3.4f }, { 2.6f, -5.4f, 10.8f, 1.35f, .60f, 1.7f, .3f, .8f, -1.2f },
            { 28, -28, 14, 0, 7.2f, 4, 3, -8, 0 } };
    return all[(int)k];
}
} // namespace air

PlaneAt plane(double seconds, int which) { return which < kLiners ? air::liner(seconds,
    std::max(which, 0)) : which == 5 ? air::pupil(seconds) : air::airship(seconds); }
const char* flightName(int which) { return which >= 0 && which < kLiners ? air::kFlight[which].name : which == 5 ? "CLUB 5" : "SKYLARK"; }
}} // namespace pm::queenspart
