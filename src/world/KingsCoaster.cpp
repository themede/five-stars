// The Breakwater Flyer: a wooden roller coaster, an out and back folded twice into
// a plot 170 by 120 metres. The plan is straights and arcs, the height goes from
// crest to dip in half waves, and the train's speed is what is left of the first
// hill's height after friction. Everything - ties, timber, train - is hung on that
// one curve.
#include "KingsKit.h"

namespace pm {
namespace kingspart {
namespace {
constexpr float kX0 = 2004.0f, kZ0 = -794.0f;    // the plot's corner; plan coordinates are from it
constexpr float kStop = 17.0f;                   // where the middle of the train stands in the station
constexpr float kPlatform = 1.9f;

struct Frame { Vec3 pos, dir, right, up; float turn; };        // turn: 1/radius, + to the left

struct Track {
    struct Piece { Vec3 from; float yaw, len, k; float s; };   // k > 0 turns left
    std::vector<Piece> plan;
    std::vector<Vec3> key;                                     // s, height
    std::vector<float> clock;                                  // seconds to reach each half metre after the stop
    float length = 0.0f, period = 0.0f;

    void go(float len, float radius = 0.0f, float angle = 0.0f) {
        Piece p = plan.empty() ? Piece{ Vec3(10, 0, 56), PI, 0, 0, 0 } : plan.back();
        if (!plan.empty()) { flat(p.s + p.len, p.from, p.yaw); p.s += p.len; }
        p.k = radius > 0 ? (angle > 0 ? 1.0f : -1.0f) / radius : 0.0f;
        p.len = radius > 0 ? std::fabs(angle) * radius : len;
        plan.push_back(p);
        length = p.s + p.len;
    }
    void flat(float s, Vec3& at, float& yaw) const {
        size_t i = 0;
        while (i + 1 < plan.size() && s >= plan[i + 1].s) ++i;
        const Piece& p = plan[i];
        const float d = s - p.s;
        yaw = p.yaw - p.k * d;
        if (p.k == 0.0f) at = p.from + heading(p.yaw) * d;
        else {
            const Vec3 left = -cross(kUp, heading(p.yaw)), c = p.from + left * (1.0f / p.k);
            at = c + cross(kUp, heading(yaw)) * (1.0f / p.k);
        }
    }
    float wrap(float s) const { s = std::fmod(s, length); return s < 0 ? s + length : s; }
    float height(float s) const {
        s = wrap(s);
        size_t i = 0;
        while (i + 2 < key.size() && s >= key[i + 1].x) ++i;
        const float t = clampf((s - key[i].x) / (key[i + 1].x - key[i].x), 0.0f, 1.0f);
        return lerpf(key[i].y, key[i + 1].y, 0.5f - 0.5f * std::cos(PI * t));
    }
    float speed(float s) const {
        s = wrap(s);
        const float lift0 = 54.0f, crest = 132.0f, brake = 712.0f;
        if (s < lift0) return 1.6f;
        if (s < crest) return 2.6f;
        const float left = 30.35f - 0.021f * (s - crest) - height(s);
        const float v = std::sqrt(2 * 9.81f * std::max(left, 0.4f));
        return s < brake ? v : lerpf(v, 1.6f, smoothstep01((s - brake) / (length - brake)));
    }
    Frame at(float s) const {
        s = wrap(s);
        Frame f;
        float yaw;
        flat(s, f.pos, yaw);
        // Curvature eased over fourteen metres, so that the bank rolls in.
        Vec3 q;
        float y0, y1;
        flat(wrap(s - 4.0f), q, y0);
        flat(wrap(s + 4.0f), q, y1);
        float mean = std::remainder(y0 - y1, TWO_PI) / 8.0f;
        flat(wrap(s - 7.0f), q, y0);
        flat(wrap(s + 7.0f), q, y1);
        mean = .5f * (mean + std::remainder(y0 - y1, TWO_PI) / 14.0f);
        f.turn = mean;
        const float slope = (height(s + .5f) - height(s - .5f));
        f.pos = Vec3(kX0 + f.pos.x, height(s), kZ0 + f.pos.z);
        f.dir = normalize(heading(yaw) + kUp * slope);
        const Vec3 r = cross(kUp, heading(yaw));
        const float v = speed(s), bank = .6f * std::tanh(std::atan(v * v * mean / 9.81f));   // left turn: right side up
        f.right = r * std::cos(bank) + kUp * std::sin(bank);
        f.right = normalize(f.right - f.dir * dot(f.right, f.dir));
        f.up = cross(f.dir, f.right);
        return f;
    }
    Track() {
        const float q = HALF_PI;
        go(34); go(0, 14, q); go(102); go(0, 40, q); go(26); go(0, 40, q); go(110); go(0, 11, PI); go(129); go(0, 14, -PI); go(127); go(0, 8, q);
        const float k[][2] = { { 0, 2.2f }, { 50, 2.2f }, { 130, 30 }, { 134, 30 }, { 180, 4 }, { 220, 17 }, { 244, 15 }, { 264, 16.0f }, { 301, 4.5f },
                               { 335, 15 }, { 370, 4 }, { 412, 17 }, { 438, 16 }, { 476, 3.6f }, { 508, 10.5f }, { 540, 3.6f }, { 588, 12 }, { 610, 11.5f },
                               { 640, 3.2f }, { 664, 6.2f }, { 690, 2.8f }, { 714, 3.4f }, { 738, 2.2f } };
        for (const auto& p : k) key.push_back(Vec3(p[0], p[1], 0));
        key.push_back(Vec3(length, 2.2f, 0));
        // The clock: dwell in the station, ease away, run round, ease in.
        float t = 24.0f;
        for (float s = 0; s < length; s += .5f) {
            clock.push_back(t);
            const float ease = std::min(1.0f, std::min(.22f + s / 8.0f, .22f + (length - s) / 8.0f));
            const float climb = height(kStop + s + .5f) - height(kStop + s);         // s is measured on the plan
            t += std::sqrt(.25f + climb * climb) / (speed(kStop + s + .25f) * ease);
        }
        clock.push_back(t);
        period = t;
    }
    // Metres from the station stop at a time.
    float when(double seconds) const {
        const float t = (float)(seconds - std::floor(seconds / (double)period) * (double)period);
        if (t <= clock.front()) return 0.0f;
        const size_t i = (size_t)(std::upper_bound(clock.begin(), clock.end(), t) - clock.begin());
        if (i >= clock.size()) return length;
        return std::min(length, .5f * ((float)(i - 1) + (t - clock[i - 1]) / (clock[i] - clock[i - 1])));
    }
};
const Track& track() { static const Track t; return t; }

void timber(NyDetail& out) {
    const Track& T = track();
    NyPatches frame(90.0f, 0.0f), fine(60.0f, 75.0f);
    const Vec3 white(.60f, .59f, .55f), shade = white * .82f;
    // Bents: two raking posts, ledgers every three metres, a cross in every bay.
    const float every = 3.6f;
    const int n = (int)(T.length / every);
    std::vector<Vec3> lastFoot, foot(2);
    auto foots = [&](int i, Vec3 top[2], Vec3 low[2]) {
        const Frame f = T.at(T.length * (float)i / (float)n);
        const Vec3 flat = normalize(Vec3(f.right.x, 0, f.right.z));
        for (int s = 0; s < 2; ++s) {
            const float k = s ? 1.0f : -1.0f;
            top[s] = f.pos + f.right * (k * 1.25f) - f.up * .45f;
            low[s] = Vec3(top[s].x, 0, top[s].z) + flat * (k * .11f * top[s].y);
        }
    };
    for (int i = 0; i < n; ++i) {
        Vec3 t0[2], b0[2], t1[2], b1[2];
        foots(i, t0, b0);
        foots((i + 1) % n, t1, b1);
        SimpleMeshData& m = frame.at(t0[0]).of(NySkin::Wood);
        SimpleMeshData& d = fine.at(t0[0]).of(NySkin::Wood);
        for (int s = 0; s < 2; ++s) beam(m, b0[s], t0[s], .11f, white);
        const float h = std::min(t0[0].y, t0[1].y);
        const int bays = std::max(1, (int)std::lround(h / 3.4f));
        auto on = [&](const Vec3& b, const Vec3& t, float y) { return lerp(b, t, clampf(y / std::max(t.y, .1f), 0.0f, 1.0f)); };
        for (int k = 0; k < bays; ++k) {
            const float y0 = h * (float)k / (float)bays, y1 = h * (float)(k + 1) / (float)bays;
            beam(m, on(b0[0], t0[0], y1), on(b0[1], t0[1], y1), .08f, white);
            if (h > 2.5f) {
                beam(d, on(b0[0], t0[0], y0), on(b0[1], t0[1], y1), .055f, shade);
                beam(d, on(b0[1], t0[1], y0), on(b0[0], t0[0], y1), .055f, shade);
            }
            // Along the track: stringers, and a brace in every other bay.
            for (int s = 0; s < 2; ++s) {
                beam(m, on(b0[s], t0[s], y1), on(b1[s], t1[s], std::min(y1, t1[s].y)), .07f, white);
                if (((i + k) & 1) == 0) beam(d, on(b0[s], t0[s], y0), on(b1[s], t1[s], std::min(y1, t1[s].y)), .055f, shade);
            }
        }
        // Tall bents get outriggers.
        if (h > 16.0f && i % 2 == 0)
            for (int s = 0; s < 2; ++s) {
                const Vec3 o = normalizeSafe(b0[s] - b0[1 - s], Vec3(1, 0, 0));
                beam(m, b0[s] + o * (.16f * h), on(b0[s], t0[s], .72f * h), .10f, white);
            }
    }
    // The track: laminated runners with a steel strap, ties, a walk and hand rail each side.
    const float step = 1.6f;
    const int m1 = (int)(T.length / step);
    Frame a = T.at(0);
    for (int i = 0; i < m1; ++i) {
        const Frame b = T.at(T.length * (float)(i + 1) / (float)m1);
        SimpleMeshData& w = frame.at(a.pos).of(NySkin::Wood);
        SimpleMeshData& s = frame.at(a.pos).of(NySkin::Metal);
        SimpleMeshData& d = fine.at(a.pos).of(NySkin::Wood);
        for (float k : { -.55f, .55f }) {
            const Vec3 p = a.pos + a.right * k, q = b.pos + b.right * k;
            beam(w, p - a.up * .16f, q - b.up * .16f, .09f, Vec3(.46f, .15f, .09f));
            facing(s, a.up, p - a.right * .06f - a.up * .06f, p + a.right * .06f - a.up * .06f, q + b.right * .06f - b.up * .06f, q - b.right * .06f - b.up * .06f, Vec3(.46f, .46f, .46f));
        }
        for (float k : { 0.0f, .5f }) {
            const Vec3 c = lerp(a.pos, b.pos, k) - a.up * .31f;
            block(d, c, a.right * 1.45f, a.up * .06f, a.dir * .10f, kTimber * 1.3f);
        }
        for (float k : { -1.0f, 1.0f }) {
            const Vec3 p = a.pos + a.right * (k * 1.42f), q = b.pos + b.right * (k * 1.42f);
            beam(d, p + kUp * .72f, q + kUp * .72f, .04f, white);
            if (i % 2 == 0) beam(d, p - a.up * .25f, p + kUp * .74f, .035f, white);
        }
        // The lift's chain, between the rails.
        const float at = T.length * (float)i / (float)m1;
        if (at > 52 && at < 134) beam(s, a.pos - a.up * .2f, b.pos - b.up * .2f, .035f, kIron * 1.5f);
        // Chasing lamps along the first hill and its drop.
        if (at > 40 && at < 180) for (float k : { -1.0f, 1.0f }) ball(frame.at(a.pos).glow, a.pos + a.right * (k * 1.42f) + kUp * .84f, Vec3(.075f, .075f, .075f), Vec3(.85f, .60f, .28f), 3, 5);
        a = b;
    }
    // Boards with the name, up on the side of the lift for the boardwalk to read.
    NyPart& sign = frame.at(Vec3(2075, 0, -790));
    const Side f(Vec3(2068, 9.4f, -790.6f), Vec3(0, 0, -1));
    f.box(sign.of(NySkin::SignBoard), 0, 1.5f, -.12f, 13.6f, 1.9f, .10f, kPaint[1]);
    text(sign.glow, f.p(0, .55f, .02f), f.out, 1.9f, "BREAKWATER FLYER", Vec3(.85f, .34f, .12f), .05f);
    for (float x = -12; x < 13; x += 4) beam(sign.of(NySkin::Wood), f.p(x, -9.4f, -.3f), f.p(x, 3.4f, -.3f), .12f, white);
    frame.into(out);
    fine.into(out);
}

void station(NyDetail& out) {
    // The platform west of the track, a flight up at each end, a roof on posts over both.
    const float x1 = kX0 + 10.0f - 1.55f, x0 = x1 - 5.4f, z0 = kZ0 + 24, z1 = kZ0 + 55;
    NyPart p;
    p.range = 330.0f;
    SimpleMeshData& w = p.of(NySkin::Wood);
    box(w, Vec3(.5f * (x0 + x1), .5f * kPlatform, .5f * (z0 + z1)), Vec3(.5f * (x1 - x0), .5f * kPlatform, .5f * (z1 - z0)), kPlank);
    out.solid(Vec3(.5f * (x0 + x1), .5f * kPlatform, .5f * (z0 + z1)), Vec3(.5f * (x1 - x0), .5f * kPlatform, .5f * (z1 - z0)), Surface::Wood);
    stairs(out, w, Vec3(x0 + 1.5f, 0, z1 + 3.6f), Vec3(0, 0, -1), 2.4f, kPlatform, 3.6f, 11, kPlank, 0.0f, Surface::Wood);
    stairs(out, w, Vec3(x0 + 1.5f, 0, z0 - 3.6f), Vec3(0, 0, 1), 2.4f, kPlatform, 3.6f, 11, kPlank, 0.0f, Surface::Wood);
    SimpleMeshData& m = p.of(NySkin::Metal);
    const float y = kPlatform;
    rail(out, m, Vec3(x0 + .08f, y, z0), Vec3(x0 + .08f, y, z1), kPaint[0]);
    rail(out, m, Vec3(x1 - .1f, y, z0), Vec3(x1 - .1f, y, z1), kPaint[0]);                  // gates, shut
    for (float z : { z0 + .08f, z1 - .08f }) rail(out, m, Vec3(x0 + 2.9f, y, z), Vec3(x1 - .1f, y, z), kPaint[0]);
    for (float z = z0 + 2; z < z1; z += 1.5f) rail(out, m, Vec3(x1 - 2.2f, y, z), Vec3(x1 - .9f, y, z), kPaint[5], .8f, 2);   // the queue, a lane to a seat
    const float mid = .5f * (z0 + z1), run = .5f * (z1 - z0) + 1.0f, cx = kX0 + 8.0f;
    for (float x : { x0 + .2f, kX0 + 13.8f })
        for (float z = z0 + .3f; z <= z1; z += (z1 - z0 - .6f) / 5.0f) {
            beam(w, Vec3(x, 0, z), Vec3(x, 5.4f, z), .10f, kWhite);
            for (float k : { -.8f, .8f }) beam(w, Vec3(x, 4.4f, z), Vec3(x, 5.2f, z + k), .05f, kWhite);
            if (x < kX0 + 8.0f) out.solid(Vec3(x, 2.7f, z), Vec3(.11f, 2.7f, .11f), Surface::Wood);
        }
    gable(p, Vec3(cx, 5.4f, mid), Vec3(0, 0, 1), run, 6.4f, 2.4f, .5f, kPaint[0] * .7f, NySkin::SignBoard, kPaint[5]);
    const Side front(Vec3(x0 - .6f, 0, mid), Vec3(-1, 0, 0));
    front.box(w, 0, 6.1f, .0f, 6.2f, .75f, .08f, kPaint[2]);
    text(p.glow, front.p(0, 5.65f, .12f), front.out, .85f, "THE FLYER", Vec3(.85f, .30f, .10f), .03f);
    for (float z : { mid - 9, mid, mid + 9 }) {
        ball(p.glow, Vec3(cx - 3.4f, 5.1f, z), Vec3(.16f, .16f, .16f), kWarm * .85f, 4, 6);
        out.lamps.push_back({ Vec3(cx - 3.4f, 4.9f, z), kWarm, 130, 12, 66, 24 });
    }
    out.parts.push_back(std::move(p));
    out.places.push_back({ NyUse::Look, Vec3(x0 + 1.5f, y, mid), 1.4f, HALF_PI, 0, Vec3(), "The Breakwater Flyer" });
    // A paling round the whole plot, open at the station.
    NyPatches pale(70.0f, 150.0f);
    const Vec3 c[4] = { Vec3(kX0 - 6, 0, kZ0 - 1), Vec3(kX0 + 172, 0, kZ0 - 1), Vec3(kX0 + 172, 0, kZ0 + 120), Vec3(kX0 - 6, 0, kZ0 + 120) };
    auto fence = [&](const Vec3& a, const Vec3& b) {
        const Vec3 d = normalize(b - a), side = cross(kUp, d);
        const float len = length(b - a);
        for (float s = 0; s < len; s += .24f) {
            const Vec3 q = a + d * s;
            Side(q, side).slat(pale.at(q).of(NySkin::SignBoard), 0, 0, 1.64f, 0, .085f, kPaint[5] * (std::fmod(s, .48f) < .24f ? 1.0f : .92f));
        }
        const Vec3 h = (b - a) * .5f;
        out.solid(a + h + kUp * .82f, Vec3(std::fabs(h.x) + .06f, .82f, std::fabs(h.z) + .06f), Surface::Wood);
    };
    fence(c[0], c[1]); fence(c[1], c[2]); fence(c[2], c[3]);
    fence(c[3], Vec3(c[3].x, 0, z1 + 9)); fence(Vec3(c[0].x, 0, z0 - 9), c[0]);
    // ... and between the way to the platform and the timbers.
    fence(Vec3(c[3].x, 0, z1 + 9), Vec3(x0 + 3.2f, 0, z1 + 9)); fence(Vec3(x0 + 3.2f, 0, z1 + 9), Vec3(x0 + 3.2f, 0, z1 + .1f));
    fence(Vec3(c[0].x, 0, z0 - 9), Vec3(x0 + 3.2f, 0, z0 - 9)); fence(Vec3(x0 + 3.2f, 0, z0 - 9), Vec3(x0 + 3.2f, 0, z0 - .1f));
    pale.into(out);
}

struct Train : Ride {
    size_t first = 0;
    static constexpr int kCars = 4;
    static constexpr float kPitch = 3.05f;
    void models(std::vector<NyModel>& all) override {
        first = all.size();
        for (int lead = 0; lead < 2; ++lead) {
            NyModel m;
            NyPart& p = m.part;
            p.range = 420.0f;
            SimpleMeshData& b = p.of(NySkin::Metal);
            const Vec3 red = kPaint[0], gold = kPaint[2];
            box(b, Vec3(0, .32f, 0), Vec3(.72f, .10f, 1.32f), kIron * 2);
            for (float s : { -1.0f, 1.0f }) {
                block(b, Vec3(s * .70f, .68f, 0), Vec3(.04f, 0, 0), Vec3(0, .30f, 0), Vec3(0, 0, 1.32f), red);
                block(b, Vec3(s * .75f, .72f, 0), Vec3(.012f, 0, 0), Vec3(0, .05f, 0), Vec3(0, 0, 1.30f), gold);
                for (float z : { -.85f, .85f }) rod(b, Vec3(s * .50f, .10f, z), Vec3(s * .60f, .10f, z), .15f, .15f, kIron * 2, 10);
            }
            for (float z : { -1.28f, -.10f }) {                        // two seats, padded, with a bar
                block(p.of(NySkin::Wood), Vec3(0, .78f, z), Vec3(.68f, 0, 0), Vec3(0, .42f, 0), Vec3(0, 0, .06f), red * .8f);
                block(p.of(NySkin::Wood), Vec3(0, .58f, z + .32f), Vec3(.64f, 0, 0), Vec3(0, .07f, 0), Vec3(0, 0, .26f), kIron * 1.6f);
                rod(b, Vec3(-.66f, .98f, z + .58f), Vec3(.66f, .98f, z + .58f), .025f, .025f, Vec3(.5f, .5f, .5f), 6);
            }
            if (lead == 0) {                                           // a rounded nose with two lamps
                lathe(b, Vec3(0, .38f, 1.30f), { { .70f, 0 }, { .70f, .42f }, { .52f, .66f }, { .2f, .78f }, { 0, .8f } }, red, 14);
                for (float s : { -.3f, .3f }) ball(p.glow, Vec3(s, .72f, 1.96f), Vec3(.09f, .09f, .06f), Vec3(.8f, .75f, .6f), 4, 6);
            } else block(b, Vec3(0, .62f, 1.30f), Vec3(.70f, 0, 0), Vec3(0, .24f, 0), Vec3(0, 0, .04f), red);
            // Riders: enough of them to see that it is not empty.
            uint32_t rng = 77u + (uint32_t)lead;
            for (float z : { -.98f, .20f })
                for (float x : { -.33f, .33f }) {
                    const Vec3 shirt = kPaint[dice(rng, 8)];
                    ball(p.of(NySkin::Plaster), Vec3(x, .98f, z), Vec3(.19f, .30f, .14f), shirt, 5, 8);
                    ball(p.of(NySkin::Plaster), Vec3(x, 1.42f, z + .02f), Vec3(.10f, .13f, .11f), Vec3(.55f, .38f, .28f), 5, 8);
                    ball(p.of(NySkin::Plaster), Vec3(x, 1.48f, z - .02f), Vec3(.11f, .10f, .12f), Vec3(.12f, .08f, .05f), 4, 8);
                    for (float s : { -.17f, .17f }) rod(p.of(NySkin::Plaster), Vec3(x + s, 1.12f, z + .05f), Vec3(x + s * .8f, 1.02f, z + .52f), .05f, .04f, shirt, 5);
                }
            m.at.resize(lead == 0 ? 1 : kCars - 1);
            all.push_back(std::move(m));
        }
    }
    void pose(std::vector<NyModel>& all, double seconds, float) override {
        const Track& T = track();
        const float s = kStop + T.when(seconds);
        for (int i = 0; i < kCars; ++i) {
            const float at = s + kPitch * (1.5f - (float)i);
            const Frame mid = T.at(at), a = T.at(at + 1.0f), b = T.at(at - 1.0f);
            const Vec3 f = normalize(a.pos - b.pos), r = normalize(mid.right - f * dot(mid.right, f)), u = cross(f, r);
            Mat4 m = Mat4::identity();
            const Vec3 row[4] = { r, u, f, (a.pos + b.pos) * .5f };
            for (int k = 0; k < 4; ++k) { m.m[k][0] = row[k].x; m.m[k][1] = row[k].y; m.m[k][2] = row[k].z; }
            (i == 0 ? all[first].at[0] : all[first + 1].at[(size_t)(i - 1)]) = m;
        }
    }
};
}

void coaster(NyDetail& out) { timber(out); station(out); }
std::unique_ptr<Ride> coasterTrain() { return std::make_unique<Train>(); }
}
} // namespace pm
