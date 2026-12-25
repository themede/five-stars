// NyShoreWays.cpp - tracks and rounds, and the rides that run on rails.
#include "NyShoreWays.h"
#include <algorithm>
#include <cmath>

namespace pm {
namespace nyshore {
namespace {
constexpr float kG = 9.81f;

}

Mat4 Pose::mat() const {
    Mat4 m = Mat4::identity();
    const Vec3 row[4] = { right(), up, fwd, pos };
    for (int i = 0; i < 4; ++i) {
        m.m[i][0] = row[i].x;
        m.m[i][1] = row[i].y;
        m.m[i][2] = row[i].z;
    }
    return m;
}

// ================================== tracks ====================================
Track::Track(const std::vector<Corner>& way, int rounds) {
    // The plan: straights between the bends, and the metres at which each height is due.
    const int n = (int)way.size();
    struct Bend {
        Vec3 a, b, c;
        float turn = 0, r = 0;
    };
    std::vector<Bend> bend((size_t)n);
    auto at = [&](int i) {
        const Corner& c = way[(size_t)((i % n + n) % n)];
        return Vec3(c.x, 0, c.z);
    };
    for (int i = 0; i < n; ++i) {
        Bend& b = bend[(size_t)i];
        const Vec3 p = at(i), u = normalize(p - at(i - 1)), v = normalize(at(i + 1) - p);
        b.a = b.b = p;
        b.turn = std::atan2(cross(u, v).y, dot(u, v));
        b.r = way[(size_t)i].r;
        if (b.r <= 0 || std::fabs(b.turn) < .01f) {
            b.r = 0;
            continue;
        }
        const float back = b.r * std::tan(.5f * std::fabs(b.turn));
        b.a = p - u * back;
        b.b = p + v * back;
        b.c = b.a + cross(Vec3(0, 1, 0), u) * (b.turn > 0 ? b.r : -b.r);
    }
    std::vector<Vec3> raw;
    std::vector<std::pair<float, float>> key;    // metres, height
    float s = 0;
    const float fine = .1f;
    for (int i = 0; i < n; ++i) {
        const Bend &b = bend[(size_t)i], &next = bend[(size_t)((i + 1) % n)];
        const float arc = b.r * std::fabs(b.turn);
        key.push_back({ s + .5f * arc, way[(size_t)i].y });
        const int k = (int)(arc / fine);
        for (int j = 0; j < k; ++j) {
            const float a = b.turn * (float)j / (float)k, ca = std::cos(a), sa = std::sin(a);
            const Vec3 d = b.a - b.c;
            raw.push_back(b.c + Vec3(d.x * ca + d.z * sa, 0, d.z * ca - d.x * sa));
        }
        const float run = pm::length(next.a - b.b);
        const int m = std::max(1, (int)(run / fine));
        for (int j = 0; j < m; ++j) raw.push_back(lerp(b.b, next.a, (float)j / (float)m));
        s += arc + run;
    }
    // Heights in half waves from one to the next, round the end as well.
    const float whole = s;
    s = 0;
    for (size_t i = 0; i < raw.size(); ++i) {
        size_t k = 0;
        while (k + 1 < key.size() && s >= key[k + 1].first) ++k;
        auto a = key[k], b = k + 1 < key.size() ? key[k + 1] : std::make_pair(key[0].first + whole, key[0].second);
        if (s < key[0].first) {
            a = key.back();
            a.first -= whole;
            b = key[0];
        }
        const float t = clampf((s - a.first) / std::max(b.first - a.first, .01f), 0, 1);
        raw[i].y = lerpf(a.second, b.second, .5f - .5f * std::cos(PI * t));
        s += lengthXZ(raw[(i + 1) % raw.size()] - raw[i]);
    }
    // Even steps, then smooth, then even again.
    auto even = [&](const std::vector<Vec3>& p) {
        float len = 0;
        for (size_t i = 0; i < p.size(); ++i) len += pm::length(p[(i + 1) % p.size()] - p[i]);
        const int count = std::max(8, (int)std::lround(len / kStep));
        m_len = len;
        m_step = len / (float)count;
        std::vector<Vec3> q;
        float gone = 0;
        for (size_t i = 0; i < p.size() && (int)q.size() < count; ++i) {
            const Vec3 &a = p[i], &b = p[(i + 1) % p.size()];
            const float d = pm::length(b - a);
            while ((int)q.size() < count && gone + d >= m_step * (float)q.size())
                q.push_back(lerp(a, b, d > 0 ? (m_step * (float)q.size() - gone) / d : 0));
            gone += d;
        }
        return q;
    };
    std::vector<Vec3> p = even(raw), q;
    for (int r = 0; r < rounds; ++r) {
        q = p;
        for (size_t i = 0; i < p.size(); ++i) p[i] = q[i] * .5f + (q[(i + 1) % p.size()] + q[(i + p.size() - 1) % p.size()]) * .25f;
    }
    p = even(p);
    m_k.resize(p.size());
    for (size_t i = 0; i < p.size(); ++i) {
        m_k[i].pos = p[i];
        m_k[i].dir = normalize(p[(i + 1) % p.size()] - p[(i + p.size() - 1) % p.size()]);
        const Vec3 r = normalizeSafe(cross(Vec3(0, 1, 0), m_k[i].dir), Vec3(1, 0, 0));
        m_k[i].up = cross(m_k[i].dir, r);
    }
}

void Track::clock(float ease) {
    float t = m_dwell;
    for (size_t i = 0; i < m_k.size(); ++i) {
        const float s = m_step * ((float)i + .5f);
        m_k[i].t = t;
        // Away and in again at an even pull: speed goes with the root of the way.
        const float soft = std::min(1.0f, std::min(std::sqrt(s / ease), std::sqrt((m_len - s) / ease)));
        m_k[i].v *= std::max(soft, .12f);
        t += m_step / m_k[i].v;
    }
    m_period = t;
}
void Track::run(const std::function<float(float)>& speed, float dwell, float ease) {
    m_dwell = dwell;
    for (size_t i = 0; i < m_k.size(); ++i) m_k[i].v = speed(m_step * ((float)i + .5f));
    clock(ease);
}
void Track::bank(float share, float most) {
    const size_t n = m_k.size();
    std::vector<float> lean(n), next;
    for (size_t i = 0; i < n; ++i) {
        const Vec3 &a = m_k[(i + n - 3) % n].dir, &b = m_k[(i + 3) % n].dir;
        const float turn = std::atan2(cross(a, b).y, dot(a, b)) / (6 * m_step);    // + to the right
        lean[i] = clampf(share * std::atan(sq(m_k[i].v) * turn / kG), -most, most);
    }
    for (int r = 0; r < 60; ++r) {
        next = lean;
        for (size_t i = 0; i < n; ++i) lean[i] = .5f * next[i] + .25f * (next[(i + 1) % n] + next[(i + n - 1) % n]);
    }
    for (size_t i = 0; i < n; ++i) {
        const Vec3 r = normalizeSafe(cross(Vec3(0, 1, 0), m_k[i].dir), Vec3(1, 0, 0)), u = cross(m_k[i].dir, r);
        m_k[i].up = normalize(u * std::cos(lean[i]) + r * std::sin(lean[i]));
    }
}
Pose Track::at(float s) const {
    s = std::fmod(s, m_len);
    if (s < 0) s += m_len;
    const size_t n = m_k.size(), i = std::min((size_t)(s / m_step), n - 1);
    const Knot &a = m_k[i], &b = m_k[(i + 1) % n];
    const float t = s / m_step - (float)i, t2 = t * t, t3 = t2 * t;
    Pose p;
    p.pos = a.pos * (2 * t3 - 3 * t2 + 1) + a.dir * (m_step * (t3 - 2 * t2 + t)) + b.pos * (3 * t2 - 2 * t3) + b.dir * (m_step * (t3 - t2));
    p.fwd = normalize(lerp(a.dir, b.dir, t));
    p.up = lerp(a.up, b.up, t);
    p.up = normalize(p.up - p.fwd * dot(p.up, p.fwd));
    return p;
}
float Track::speed(float s) const {
    s = std::fmod(s, m_len);
    if (s < 0) s += m_len;
    return m_k[std::min((size_t)(s / m_step), m_k.size() - 1)].v;
}
float Track::when(double time, int nth, int of) const {
    const double shifted = time + (double)m_period * (double)nth / (double)of;
    const float t = (float)(shifted - std::floor(shifted / (double)m_period) * (double)m_period);
    if (t <= m_dwell) return 0;
    size_t lo = 0, hi = m_k.size();
    while (hi - lo > 1) {
        const size_t mid = (lo + hi) / 2;
        (m_k[mid].t <= t ? lo : hi) = mid;
    }
    const float end = lo + 1 < m_k.size() ? m_k[lo + 1].t : m_period, u = clampf((t - m_k[lo].t) / (end - m_k[lo].t), 0, 1);
    // The speeds on both sides of a step meet in the middle of it.
    const float v0 = lo ? m_k[lo - 1].v : 0, v1 = m_k[lo].v, v2 = lo + 1 < m_k.size() ? m_k[lo + 1].v : 0;
    const float a = .5f * (v0 + v1) / v1, b = .5f * (v1 + v2) / v1;    // slopes at the ends, against the mean
    const float h = u * u * (3 - 2 * u) + a * (u * u * u - 2 * u * u + u) + b * (u * u * u - u * u);
    return m_step * ((float)lo + clampf(h, 0, 1));
}
float Track::left(double time, int nth, int of) const {
    const double shifted = time + (double)m_period * (double)nth / (double)of;
    const float t = (float)(shifted - std::floor(shifted / (double)m_period) * (double)m_period);
    return t < m_dwell ? m_dwell - t : t - m_period;
}
float Track::place(float x, float z, float y) const {
    float best = 1e9f, s = 0;
    for (size_t i = 0; i < m_k.size(); ++i) {
        const float d = sq(m_k[i].pos.x - x) + sq(m_k[i].pos.z - z) + (y > -999 ? sq(m_k[i].pos.y - y) : 0);
        if (d < best) {
            best = d;
            s = m_step * (float)i;
        }
    }
    return s;
}

// ================================== rounds ====================================
namespace {
// Way made `t` seconds after setting off, when `run` seconds include a ramp at each end: whole at the end.
double ramped(double t, double run, double ramp) {
    const double top = 1.0 / (run - ramp);
    if (t <= 0) return 0;
    if (t >= run) return 1;
    // Speed goes up as a half wave, so nothing starts or stops with a jerk.
    auto half = [&](double x) { return .5 * top * (x - ramp / PI * std::sin(PI * x / ramp)); };
    if (t < ramp) return half(t);
    if (t > run - ramp) return 1 - half(run - t);
    return .5 * top * ramp + top * (t - ramp);
}
}
double Rounds::turned(double t) const {
    const double n = std::floor(t / cycle);
    return (double)turns * (n + ramped(t - n * cycle - still, cycle - still, ramp));
}
float Rounds::rate(double t) const { return (float)((turned(t + .01) - turned(t - .01)) / .02); }
double Rounds::when(double r) const {
    const double n = std::floor(r / turns), want = r / turns - n;
    double lo = still, hi = cycle;
    for (int i = 0; i < 40; ++i) {
        const double m = .5 * (lo + hi);
        (ramped(m - still, cycle - still, ramp) < want ? lo : hi) = m;
    }
    return n * cycle + hi;
}
float Rounds::left(double t) const {
    const double in = t - std::floor(t / cycle) * cycle;
    return in < still ? (float)(still - in) : (float)(in - cycle);
}

// =============================== the ghost hotel ===============================
const Track& corridors() {
    static const Track track = [] {
        const Plot& g = kGhost;
        const float w = g.x0 + 3.6f, e = g.x1 - 4.2f, y = .16f, front = g.z1 + 2.6f;
        std::vector<Track::Corner> c{ { 3008, y, front, 0 }, { e, y, front, 2.0f } };
        for (int i = 0; i < 5; ++i) {    // five corridors to and fro
            const float z = g.z1 - 4.6f - 4.7f * (float)i;
            c.push_back({ i % 2 ? w + 5.2f : e, y, z, 2.0f });
            if (i < 4) c.push_back({ i % 2 ? e : w + 5.2f, y, z, 2.0f });
        }
        c.push_back({ w, y, g.z1 - 4.6f - 18.8f, 2.0f });
        c.push_back({ w, y, front, 2.0f });
        Track t(c, 5);
        t.run([](float) { return 1.55f; }, 10.0f, 1.6f);
        return t;
    }();
    return track;
}
Pose ghostCar(double t, int car) {
    const Track& T = corridors();
    const float s = T.when(t, car, kGhostCars);
    Pose p = T.at(s);
    // The car turns on its bogie to whatever is due at its side: a swing to the left and the right as it goes.
    const float inside = smoothstep01((s - 26) / 4) * smoothstep01((T.length() - 40 - s) / 4), look = .75f * inside * std::sin(s * .27f);
    p.fwd = p.fwd * std::cos(look) + cross(p.up, p.fwd) * std::sin(look);
    return p;
}
float ghostSince(double t, float s) {
    const Track& T = corridors();
    float best = 1e9f;
    for (int i = 0; i < kGhostCars; ++i) {
        const float in = T.when(t, i, kGhostCars) - s;
        if (in >= 0) best = std::min(best, in / 1.55f);
    }
    return best;
}

// ================================ the log flume ================================
const FlumeMarks& flumeMarks() {
    static const FlumeMarks m{ 25.0f, 58.0f, 149.5f, 173.0f };
    return m;
}
const Track& channel() {
    static const Track track = [] {
        const float s = -793.5f, n = -773.0f, o = -140.0f, y = .95f, top = 11.4f;
        Track t(
            { { o + 3112, y, s, 0 }, { o + 3136, y, s, 0 }, { o + 3168, top, s, 0 }, { o + 3180, top, s, 0 }, { o + 3196, top, s, 5 },
                { o + 3203, top, s + 9, 5 }, { o + 3224, top, s + 9, 5 }, { o + 3224, top - .3f, n, 5 }, { o + 3206, top - .4f, n, 0 },
                { o + 3199, top - .5f, n, 0 }, { o + 3178, y, n, 0 }, { o + 3160, y, n, 0 }, { o + 3146, y, n, 4.5f }, { o + 3142, y, n - 9, 4.5f },
                { o + 3124, y, n - 9, 4.5f }, { o + 3120, y, n, 4.5f }, { o + 3103, y, n, 5 }, { o + 3103, y, s, 5 } },
            14);
        // The marks in FlumeMarks are read off this way; a test holds them to it.
        const FlumeMarks& m = flumeMarks();
        std::vector<float> v(4000, 0.0f);
        float e = .5f * sq(1.6f);
        for (float q = m.drop; q < t.length(); q += .1f) {    // down the slope, and what the water leaves of it
            const float dy = t.at(q + .1f).pos.y - t.at(q).pos.y, wet = q > m.splash ? 1.0f : 0.0f;
            e = std::max(e - kG * dy - .1f * (.05f * kG + wet * .075f * 2 * e), .5f * sq(1.6f));
            v[(size_t)(q * 10)] = std::sqrt(2 * e);
        }
        t.run(
            [&](float q) {
                if (q > m.lift && q < m.top) return lerpf(1.6f, 1.15f, smoothstep01((q - m.lift) / 3));
                if (q <= m.lift) return 1.6f;
                if (q < m.drop) return lerpf(1.15f, 1.6f, smoothstep01((q - m.top) / 4));
                return std::max(v[(size_t)(q * 10)], 1.6f);
            },
            9.0f, 1.8f);
        t.bank(.35f, .12f);
        return t;
    }();
    return track;
}
Pose logBoat(double t, int log) {
    const Track& T = channel();
    const float s = T.when(t, log, kLogs);
    const Pose a = T.at(s + .9f), b = T.at(s - .9f);
    Pose p = T.at(s);
    p.pos = (a.pos + b.pos) * .5f;
    p.fwd = normalize(a.pos - b.pos);
    // Afloat: a slow roll, more just after the fall.
    const float since = std::max(0.0f, s - flumeMarks().splash),
                roll = .02f * std::sin((float)std::fmod(t * 1.7 + log, 1000.0)) +
                       (since > 0 && since < 40 ? .06f * std::exp(-since * .12f) * std::sin(since * .9f) : 0);
    const Vec3 r = normalize(cross(p.up, p.fwd));
    p.up = normalize(cross(p.fwd, r) + r * roll);
    return p;
}
float splashSince(double t) {
    const Track& T = channel();
    const float due = [&] {
        for (const Track::Knot& k : T.knots())
            if (&k - T.knots().data() >= (std::ptrdiff_t)(flumeMarks().splash / Track::kStep)) return k.t;
        return 0.0f;
    }();
    const double every = (double)T.period() / kLogs, x = t - due;
    return (float)(x - std::floor(x / every) * every);
}

// =========================== the children's railway ============================
const Track& littleTrack() {
    static const Track track = [] {
        const Plot& p = kLittle;
        const float g = 2.6f, y = .12f;
        Track t(
            { { p.x0 + g, y, -737, 0 }, { p.x0 + g, y, p.z1 - g, 6 }, { p.x1 - g, y, p.z1 - g, 6 }, { p.x1 - g, y, -733, 4 }, { 3084, y, -733, 4 },
                { 3084, y, -741, 4 }, { p.x1 - g, y, -741, 4 }, { p.x1 - g, y, p.z0 + g, 5.5f }, { p.x0 + g, y, p.z0 + g, 6 } },
            12);
        t.run([](float) { return 1.6f; }, 22.0f, 4.0f);
        return t;
    }();
    return track;
}
Pose waggon(double t, int i) {
    const Track& T = littleTrack();
    const float s = T.when(t) + kWaggonPitch * (2.0f - (float)i);
    const Pose a = T.at(s + .6f), b = T.at(s - .6f);
    Pose p;
    p.pos = (a.pos + b.pos) * .5f;
    p.fwd = normalize(a.pos - b.pos);
    return p;
}
}    // namespace nyshore
}    // namespace pm
