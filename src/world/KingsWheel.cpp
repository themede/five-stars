// The big wheel. Sixteen cars hang from its rim: half of them on the rim itself,
// half on rails inside it, where they roll in and out as the wheel turns them over.
// All swing a little, always the same way at the same moment.
#include "KingsKit.h"

namespace pm {
namespace kingspart {
namespace {
constexpr int   kCars = 16;
constexpr float kInner = 0.62f;                  // how far in the sliding cars' rails go
constexpr float kTurn = 96.0f;                   // seconds a turn
const Vec3 kFrame(.62f, .60f, .54f);

Vec3 onWheel(float a, float r) { return Vec3(std::sin(a) * r, std::cos(a) * r, 0); }

// Where car `i` hangs, seen from the hub, when the wheel stands at angle `w`.
Vec3 pivot(int i, float w) {
    const float a = w + TWO_PI * (float)i / (float)kCars;
    if (i % 2 == 0) return onWheel(a, kWheelR);
    // A slider: at the outer end while it is low, at the inner while it is high, and
    // rolling between the two as its rail passes the level.
    const float t = smoothstep01(clampf(.5f + .85f * std::cos(a - .5f), 0.0f, 1.0f));
    return onWheel(a, lerpf(kWheelR - .8f, kWheelR * kInner, t));
}

struct Turning : Ride {
    size_t first = 0;
    void models(std::vector<NyModel>& all) override {
        first = all.size();
        NyModel w;
        NyPart& p = w.part;
        SimpleMeshData& m = p.of(NySkin::Metal);
        const int seg = 48;
        for (float z : { -1.9f, 1.9f }) {
            for (float r : { kWheelR, kWheelR - 2.2f, kWheelR * .5f })
                for (int i = 0; i < seg; ++i) {
                    const float a = TWO_PI * (float)i / seg, b = TWO_PI * (float)(i + 1) / seg;
                    beam(m, onWheel(a, r) + Vec3(0, 0, z), onWheel(b, r) + Vec3(0, 0, z), r == kWheelR ? .16f : .11f, kFrame);
                    if (r == kWheelR) {                                // the rim is a truss
                        beam(m, onWheel(a, r) + Vec3(0, 0, z), onWheel(.5f * (a + b), r - 2.2f) + Vec3(0, 0, z), .06f, kFrame * .85f);
                        beam(m, onWheel(.5f * (a + b), r - 2.2f) + Vec3(0, 0, z), onWheel(b, r) + Vec3(0, 0, z), .06f, kFrame * .85f);
                        ball(p.glow, onWheel(a, r + .22f) + Vec3(0, 0, z), Vec3(.12f, .12f, .12f), i % 3 ? Vec3(.8f, .62f, .30f) : Vec3(.80f, .16f, .10f), 3, 5);
                    }
                }
            for (int i = 0; i < kCars; ++i) {
                const float a = TWO_PI * (float)i / kCars, off = .055f;
                for (float e : { -off, off }) beam(m, onWheel(a + e * 3, 1.2f) + Vec3(0, 0, z * .6f), onWheel(a + e, kWheelR) + Vec3(0, 0, z), .085f, kFrame);
                if (i % 2) {                                           // the slider's rail, painted
                    beam(m, onWheel(a, kWheelR * kInner - .8f) + Vec3(0, 0, z * .92f), onWheel(a, kWheelR - .4f) + Vec3(0, 0, z * .92f), .10f, kPaint[0]);
                }
                for (int k = 1; k < 7; k += 2)
                    ball(p.glow, onWheel(a, kWheelR * (.15f + .12f * (float)k)) + Vec3(0, 0, z * 1.02f), Vec3(.09f, .09f, .09f), Vec3(.75f, .70f, .55f), 3, 5);
            }
        }
        for (int i = 0; i < kCars; ++i) {
            const float a = TWO_PI * ((float)i + .5f) / kCars;
            beam(m, onWheel(a, kWheelR) - Vec3(0, 0, 1.9f), onWheel(a, kWheelR) + Vec3(0, 0, 1.9f), .08f, kFrame);
            beam(m, onWheel(a, kWheelR * .5f) - Vec3(0, 0, 1.9f), onWheel(a, kWheelR * .5f) + Vec3(0, 0, 1.9f), .07f, kFrame);
        }
        rod(m, Vec3(0, 0, -2.6f), Vec3(0, 0, 2.6f), .85f, .85f, kPaint[1], 18);
        for (float z : { -2.62f, 2.62f }) for (int i = 0; i < 8; ++i) {   // a star on the hub
            const float a = TWO_PI * (float)i / 8;
            tri(p.glow, Vec3(0, 0, z), onWheel(a - .3f, .9f) + Vec3(0, 0, z), onWheel(a + .3f, .9f) + Vec3(0, 0, z), onWheel(a, 3.4f) + Vec3(0, 0, z), Vec3(.80f, .55f, .16f));
        }
        w.at.resize(1);
        all.push_back(std::move(w));
        for (int kind = 0; kind < 2; ++kind) {                         // a cage with a roof: red on the rim, blue inside
            NyModel c;
            NyPart& q = c.part;
            SimpleMeshData& n = q.of(NySkin::Metal);
            const Vec3 col = kPaint[kind ? 1 : 0];
            box(n, Vec3(0, -2.42f, 0), Vec3(1.15f, .06f, 1.25f), col * .7f);
            for (float s : { -1.0f, 1.0f }) {
                block(n, Vec3(s * 1.13f, -1.95f, 0), Vec3(.03f, 0, 0), Vec3(0, .45f, 0), Vec3(0, 0, 1.25f), col);
                block(n, Vec3(0, -1.95f, s * 1.23f), Vec3(1.15f, 0, 0), Vec3(0, .45f, 0), Vec3(0, 0, .03f), col);
                for (float t : { -1.1f, 0.0f, 1.1f }) beam(n, Vec3(s * 1.12f, -1.5f, t), Vec3(s * 1.12f, -.45f, t), .028f, kFrame);
                for (float t : { -.55f, .55f }) beam(n, Vec3(t, -1.5f, s * 1.22f), Vec3(t, -.45f, s * 1.22f), .022f, kFrame);
                block(q.of(NySkin::Planks), Vec3(s * .75f, -1.92f, 0), Vec3(.30f, 0, 0), Vec3(0, .04f, 0), Vec3(0, 0, 1.1f), kPlank);
            }
            hip(n, Vec3(0, -.45f, 0), 1.15f, 1.25f, .42f, .14f, col);
            beam(n, Vec3(0, -.1f, 0), Vec3(0, .1f, 0), .09f, kIron * 2);
            rod(n, Vec3(0, 0, -1.8f), Vec3(0, 0, 1.8f), .07f, .07f, kIron * 2, 8);
            ball(q.glow, Vec3(0, -.55f, 0), Vec3(.12f, .08f, .12f), kWarm * .8f, 4, 6);
            c.at.resize(kCars / 2);
            all.push_back(std::move(c));
        }
    }
    void pose(std::vector<NyModel>& all, double seconds, float) override {
        const float w = (float)(std::fmod(seconds, (double)kTurn) / kTurn) * TWO_PI;
        const Vec3 hub(kWheelX, kWheelY, kWheelZ);
        auto about = [](const Vec3& at, float a) {                     // clockwise, looking north
            Mat4 m = Mat4::identity();
            m.m[0][0] = std::cos(a); m.m[0][1] = -std::sin(a);
            m.m[1][0] = std::sin(a); m.m[1][1] = std::cos(a);
            m.m[3][0] = at.x; m.m[3][1] = at.y; m.m[3][2] = at.z;
            return m;
        };
        all[first].at[0] = about(hub, w);
        for (int i = 0; i < kCars; ++i) {
            const float a = w + TWO_PI * (float)i / (float)kCars;
            // It hangs behind the way it is going, and a slider rocks after each run.
            const float swing = .05f * std::sin(a * 9.0f) + (i % 2 ? .13f * std::sin(a * 6.0f + 1.0f) * (.4f + .6f * sq(std::sin(a))) : -.02f);
            all[first + 1 + (size_t)(i % 2)].at[(size_t)(i / 2)] = about(hub + pivot(i, w), swing);
        }
    }
};
}

void wheel(NyDetail& out) {
    NyPart p, fine;
    fine.range = 220.0f;
    SimpleMeshData& m = p.of(NySkin::Metal);
    const Vec3 hub(kWheelX, kWheelY, kWheelZ);
    for (float z : { -3.4f, 3.4f }) {                                  // two pairs of legs, braced
        const Vec3 top = hub + Vec3(0, 0, z);
        Vec3 foot[2] = { Vec3(kWheelX - 11.5f, .9f, kWheelZ + z * 1.9f), Vec3(kWheelX + 11.5f, .9f, kWheelZ + z * 1.9f) };
        for (const Vec3& f : foot) {
            for (float e : { -.9f, .9f }) beam(m, f + Vec3(e, 0, 0), top + Vec3(e * .25f, 0, 0), .22f, kFrame);
            for (int k = 0; k < 9; ++k) {
                const float a = (float)k / 9, b = (float)(k + 1) / 9, s = k & 1 ? 1.0f : -1.0f;
                beam(m, lerp(f + Vec3(.9f * s, 0, 0), top + Vec3(.22f * s, 0, 0), a), lerp(f + Vec3(-.9f * s, 0, 0), top + Vec3(-.22f * s, 0, 0), b), .07f, kFrame * .85f);
            }
            box(p.of(NySkin::Granite), Vec3(f.x, .45f, f.z), Vec3(1.7f, .45f, 1.1f), kGranite);
            out.solid(Vec3(f.x, 1.6f, f.z), Vec3(1.6f, 1.6f, 1.0f));
        }
        beam(m, lerp(foot[0], top, .30f), lerp(foot[1], top, .30f), .16f, kFrame);
        ball(m, top, Vec3(1.0f, 1.0f, .5f), kPaint[2], 6, 12);
    }
    // The platform under it, steps up on the landward side, the ticket box and its queue.
    SimpleMeshData& w = p.of(NySkin::Wood);
    const Vec3 deck(kWheelX, .30f, kWheelZ);
    box(w, deck, Vec3(6.5f, .30f, 3.0f), kPlank);
    out.solid(deck, Vec3(6.5f, .30f, 3.0f), Surface::Wood);
    stairs(out, w, Vec3(kWheelX, 0, kWheelZ + 4.05f), Vec3(0, 0, -1), 5.0f, .6f, 1.05f, 4, kPlank, 0.0f, Surface::Wood);
    SimpleMeshData& f = fine.of(NySkin::Metal);
    for (float s : { -1.0f, 1.0f }) {
        rail(out, f, Vec3(kWheelX + s * 2.7f, .6f, kWheelZ + 2.9f), Vec3(kWheelX + s * 6.4f, .6f, kWheelZ + 2.9f), kPaint[0]);
        rail(out, f, Vec3(kWheelX + s * 6.4f, .6f, kWheelZ - 2.9f), Vec3(kWheelX + s * 6.4f, .6f, kWheelZ + 2.9f), kPaint[0]);
    }
    rail(out, f, Vec3(kWheelX - 6.4f, .6f, kWheelZ - 2.9f), Vec3(kWheelX + 6.4f, .6f, kWheelZ - 2.9f), kPaint[0]);
    const float X0 = kWheelX - 15.5f, X1 = kWheelX + 15.5f, Z0 = kWheelZ - 9.5f, Z1 = kWheelZ + 9.5f;    // a low fence, open to the north
    rail(out, f, Vec3(X0, 0, Z0), Vec3(X1, 0, Z0), kPaint[5], 2.0f, 3);
    rail(out, f, Vec3(X0, 0, Z0), Vec3(X0, 0, Z1), kPaint[5], 2.0f, 3);
    rail(out, f, Vec3(X1, 0, Z0), Vec3(X1, 0, Z1), kPaint[5], 2.0f, 3);
    rail(out, f, Vec3(X0, 0, Z1), Vec3(kWheelX - 3.5f, 0, Z1), kPaint[5], 2.0f, 3);
    rail(out, f, Vec3(kWheelX + 3.5f, 0, Z1), Vec3(X1, 0, Z1), kPaint[5], 2.0f, 3);
    const Side b(Vec3(kWheelX + 6.2f, 0, Z1 + 1.2f), Vec3(0, 0, 1));
    b.box(w, 0, 1.2f, 0, 1.0f, 1.2f, 1.0f, kPaint[1]);
    b.sheet(w, -.6f, .6f, 1.1f, 1.9f, 1.02f, kPane);
    hip(m, b.p(0, 2.4f, 0), 1.0f, 1.0f, .8f, .25f, kPaint[0]);
    out.solid(b.p(0, 1.2f, 0), Vec3(1.0f, 1.2f, 1.0f), Surface::Wood);
    // The name in lights across the legs, to the sea and to the town.
    for (float s : { -1.0f, 1.0f }) {
        const Side n(Vec3(kWheelX, 8.1f, kWheelZ + s * 5.9f), Vec3(0, 0, s));
        n.box(m, 0, .9f, 0, 7.6f, 1.05f, .07f, kPaint[1]);
        text(p.glow, n.p(0, .25f, .10f), n.out, 1.3f, "GREAT WHEEL", Vec3(.85f, .55f, .18f), .04f);
    }
    out.lamps.push_back({ Vec3(kWheelX, 6.5f, kWheelZ + 6.5f), kWarm, 260, 20, 66, 26 });
    out.lamps.push_back({ Vec3(kWheelX, 6.5f, kWheelZ - 6.5f), kWarm, 260, 20, 66, 26 });
    out.places.push_back({ NyUse::Look, Vec3(kWheelX, 0, Z1 + 1.5f), 1.4f, PI, 0, Vec3(), "The Great Wheel" });
    out.parts.push_back(std::move(p));
    out.parts.push_back(std::move(fine));
}
std::unique_ptr<Ride> wheelRide() { return std::make_unique<Turning>(); }
}
} // namespace pm
