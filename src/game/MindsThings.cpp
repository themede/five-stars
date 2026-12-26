#include "MindsThings.h"
#include "FolkBody.h"
#include <algorithm>
#include <cmath>

namespace pm {
using namespace nymesh;
using folk::unit;
namespace {
SimpleMeshData& soft(NyPart& p) { return p.of(NySkin::Plaster); }
SimpleMeshData& metal(NyPart& p) { return p.of(NySkin::Metal); }

// Hangs by its handles from the origin, broad side to x: a carrier bag of some shop.
void carrier(NyPart& p, const Vec3& col, const Vec3& band, float wide, float high, float deep) {
    SimpleMeshData& m = soft(p);
    const float top = -.115f, y = top - high;
    // Fuller at the foot than at the mouth.
    const Vec3 a[4] = { Vec3(-wide * .94f, top, -deep * .7f), Vec3(wide * .94f, top, -deep * .7f), Vec3(wide * .94f, top, deep * .7f), Vec3(-wide * .94f, top, deep * .7f) };
    const Vec3 b[4] = { Vec3(-wide, y, -deep), Vec3(wide, y, -deep), Vec3(wide, y, deep), Vec3(-wide, y, deep) };
    for (int i = 0; i < 4; ++i) {
        const int k = (i + 1) % 4;
        const Vec3 o = (a[i] + a[k] + b[i] + b[k]) - Vec3(0, 2 * (top + y), 0);
        facing(m, Vec3(o.x, 0, o.z), a[i], a[k], b[k], b[i], col);
        const Vec3 u0 = lerp(a[i], b[i], .32f), u1 = lerp(a[k], b[k], .32f), v0 = lerp(a[i], b[i], .58f), v1 = lerp(a[k], b[k], .58f), lift = normalizeSafe(Vec3(o.x, 0, o.z), Vec3(0, 0, 1)) * .0015f;
        if (i % 2 == 0) facing(m, Vec3(o.x, 0, o.z), lerp(u0, u1, .16f) + lift, lerp(u0, u1, .84f) + lift, lerp(v0, v1, .84f) + lift, lerp(v0, v1, .16f) + lift, band);
    }
    facing(m, Vec3(0, -1, 0), b[0], b[1], b[2], b[3], col * .7f);
    facing(m, Vec3(0, 1, 0), a[0] - Vec3(0, .015f, 0), a[1] - Vec3(0, .015f, 0), a[2] - Vec3(0, .015f, 0), a[3] - Vec3(0, .015f, 0), Vec3(.62f, .60f, .56f));       // tissue paper
    for (float z : { -deep * .7f, deep * .7f }) {
        beam(m, Vec3(-wide * .38f, top, z), Vec3(-wide * .20f, -.004f, z * .15f), .0028f, band);
        beam(m, Vec3(wide * .38f, top, z), Vec3(wide * .20f, -.004f, z * .15f), .0028f, band);
        beam(m, Vec3(-wide * .20f, -.004f, z * .15f), Vec3(wide * .20f, -.004f, z * .15f), .0034f, band);
    }
}

// Stands on the floor before whoever pushes it: their feet at the origin, its bar at 1.02 m.
void pram(NyPart& p, const Vec3& cloth, const Vec3& frame, bool buggy) {
    const Vec3 tyre(.030f, .030f, .032f);
    SimpleMeshData &m = soft(p), &f = metal(p);
    const float back = .66f, front = 1.24f, half = .255f;
    for (float x : { -half, half }) {
        beam(f, Vec3(x * .72f, 1.02f, .44f), Vec3(x * .86f, .60f, .70f), .011f, frame);
        beam(f, Vec3(x * .86f, .60f, .70f), Vec3(x, .14f, front), .011f, frame);
        beam(f, Vec3(x * .86f, .62f, .98f), Vec3(x, .15f, back), .011f, frame);
        for (float z : { back, front }) {
            const float r = z == back ? .150f : .115f;
            const Vec3 c(x + (x > 0 ? .028f : -.028f), r, z);
            // A wheel on its axle: a tyre and a light disc.
            for (int i = 0; i < 12; ++i) {
                const float a = TWO_PI * (float)i / 12, b = TWO_PI * (float)(i + 1) / 12;
                const Vec3 u(0, std::cos(a), std::sin(a)), v(0, std::cos(b), std::sin(b)), w(.017f, 0, 0);
                facing(m, u + v, c + u * r - w, c + v * r - w, c + v * r + w, c + u * r + w, tyre);
                for (float s : { -1.0f, 1.0f }) {
                    facing(m, Vec3(s, 0, 0), c + u * r + w * s, c + v * r + w * s, c + v * (r * .72f) + w * s, c + u * (r * .72f) + w * s, tyre);
                    tri(f, Vec3(s, 0, 0), c + w * (.5f * s), c + u * (r * .72f) + w * (.5f * s), c + v * (r * .72f) + w * (.5f * s), frame * (i % 2 ? 1.0f : .72f));
                }
            }
        }
        beam(f, Vec3(x, .150f, back), Vec3(x, .115f, front), .008f, frame);
    }
    rod(m, Vec3(-half * .74f, 1.02f, .44f), Vec3(half * .74f, 1.02f, .44f), .015f, .015f, Vec3(.05f, .045f, .04f), 8);
    beam(f, Vec3(-half, .150f, back), Vec3(half, .150f, back), .008f, frame);
    // The tub, and over its head end a hood that looks back at whoever pushes.
    const float y0 = buggy ? .43f : .50f, y1 = .74f, z0 = .66f, z1 = 1.30f;
    const Vec3 lo[4] = { Vec3(-.15f, y0, z0 + .10f), Vec3(.15f, y0, z0 + .10f), Vec3(.15f, y0, z1 - .10f), Vec3(-.15f, y0, z1 - .10f) };
    const Vec3 hi[4] = { Vec3(-.20f, y1, z0), Vec3(.20f, y1, z0), Vec3(.20f, y1 - (buggy ? .12f : 0.0f), z1), Vec3(-.20f, y1 - (buggy ? .12f : 0.0f), z1) };
    for (int i = 0; i < 4; ++i) {
        const int k = (i + 1) % 4;
        const Vec3 o((lo[i].x + lo[k].x) * 3.0f, -.15f, (lo[i].z + lo[k].z) * .5f - .98f);
        facing(m, o, lo[i], lo[k], hi[k], hi[i], cloth);
    }
    facing(m, Vec3(0, -1, 0), lo[0], lo[1], lo[2], lo[3], cloth * .6f);
    facing(m, Vec3(0, 1, 0), hi[0] - Vec3(0, .05f, 0), hi[1] - Vec3(0, .05f, 0), hi[2] - Vec3(0, .05f, 0), hi[3] - Vec3(0, .05f, 0), Vec3(.60f, .58f, .54f));       // the blanket
    ball(m, Vec3(0, y1 + .005f, z1 - .20f), Vec3(.062f, .060f, .066f), Vec3(.52f, .35f, .27f), 6, 9);                                                              // and who it is all for
    ball(m, Vec3(0, y1 + .025f, z1 - .185f), Vec3(.066f, .052f, .068f), Vec3(.58f, .55f, .44f), 5, 9);
    ball(m, Vec3(0, y1 - .02f, z1 - .43f), Vec3(.13f, .055f, .17f), cloth * 1.35f + Vec3(.05f, .05f, .05f), 5, 9);
    const int n = 5;
    const Vec3 hinge(0, y1, z1 - .24f);
    for (int i = 0; i < n; ++i) {
        // From flat over the feet end of the hood to straight up: four hoops and the cloth between.
        const float a = lerpf(-.12f, 1.75f, (float)i / n), b = lerpf(-.12f, 1.75f, (float)(i + 1) / n);
        auto hoop = [&](float t, int j) { const float u = PI * (float)j / 6; return hinge + Vec3(-.205f * std::cos(u), .29f * std::sin(u) * std::sin(t), .29f * std::sin(u) * std::cos(t)); };
        for (int j = 0; j < 6; ++j) {
            const Vec3 q0 = hoop(a, j), q1 = hoop(a, j + 1), q2 = hoop(b, j + 1), q3 = hoop(b, j), o = (q0 + q1 + q2 + q3) * .25f - hinge;
            for (float s : { 1.0f, -1.0f }) facing(m, o * s, q0 + o * (.004f * s), q1 + o * (.004f * s), q2 + o * (.004f * s), q3 + o * (.004f * s), cloth * (s > 0 ? (i % 2 ? 1.0f : .88f) : .5f));
        }
    }
    // The net underneath, never empty.
    box(m, Vec3(0, .27f, .95f), Vec3(.17f, .075f, .17f), Vec3(.09f, .09f, .10f));
    box(m, Vec3(.03f, .36f, .92f), Vec3(.09f, .035f, .08f), Vec3(.46f, .32f, .18f));
}
} // namespace

MindsThings::MindsThings() {
    models.resize((size_t)MindThing::Count);
    auto of = [&](MindThing t, float range) -> NyPart& { NyPart& p = models[(size_t)t].part; p.range = range; return p; };
    carrier(of(MindThing::Bag0, 60), Vec3(.60f, .58f, .53f), Vec3(.045f, .045f, .05f), .165f, .30f, .060f);
    carrier(of(MindThing::Bag1, 60), Vec3(.42f, .055f, .05f), Vec3(.62f, .58f, .50f), .140f, .25f, .055f);
    carrier(of(MindThing::Bag2, 60), Vec3(.05f, .15f, .20f), Vec3(.60f, .42f, .12f), .120f, .22f, .060f);
    carrier(of(MindThing::Bag3, 60), Vec3(.44f, .30f, .16f), Vec3(.10f, .22f, .13f), .155f, .33f, .080f);
    {
        // Between two fingers, the glowing end away from the palm: along z.
        NyPart& p = of(MindThing::Cigarette, 22);
        rod(soft(p), Vec3(0, 0, -.012f), Vec3(0, 0, .014f), .0039f, .0039f, Vec3(.52f, .33f, .14f), 6);
        rod(soft(p), Vec3(0, 0, .014f), Vec3(0, 0, .058f), .0038f, .0038f, Vec3(.66f, .65f, .62f), 6);
    }
    ball(of(MindThing::Ember, 45).glow, Vec3(0, 0, .060f), Vec3(.0042f, .0042f, .005f), Vec3(.95f, .22f, .03f), 3, 6);
    {
        // One breath, a unit across, thin at the edge: loose balls of pale grey.
        NyPart& p = of(MindThing::Puff, 30);
        for (int i = 0; i < 7; ++i) {
            const float a = 2.4f * (float)i, r = .30f * std::sqrt((float)i / 7);
            ball(soft(p), Vec3(r * std::cos(a), r * .7f * std::sin(a), .10f * (float)(i % 3)), Vec3(.15f, .12f, .15f) * (1.0f - .07f * (float)i), Vec3(.55f, .56f, .58f), 4, 7);
        }
    }
    pram(of(MindThing::Pram0, 90), Vec3(.045f, .06f, .10f), Vec3(.42f, .43f, .45f), false);
    pram(of(MindThing::Pram1, 90), Vec3(.30f, .29f, .27f), Vec3(.06f, .06f, .065f), true);
    pram(of(MindThing::Pram2, 90), Vec3(.30f, .06f, .05f), Vec3(.42f, .43f, .45f), true);
    rod(soft(of(MindThing::Lead, 40)), Vec3(), Vec3(0, 0, 1), .5f, .5f, Vec3(.10f, .07f, .05f), 5);
}

// ---- a dog ------------------------------------------------------------------------------------
void MindDog::begin(uint32_t seed, const MindBody& o) {
    look = (int)(folk::mix(seed, 931) % (uint32_t)animalLooks(AnimalKind::Dog));
    scale = 0.90f + 0.18f * unit(seed, 932);
    side = unit(seed, 933) < 0.5f ? 1.0f : -1.0f;
    yaw = o.yaw; speed = 0.0f; beat = unit(seed, 934); sit = down = 0.0f; mood = 2.0f; glance = 0.0f;
    const Vec3 f(std::sin(o.yaw), 0, std::cos(o.yaw)), r(f.z, 0, -f.x);
    pos = o.pos + r * (0.48f * side) + f * 0.55f;
    on = true;
}

void MindDog::step(float dt, uint32_t seed, float t, const MindBody& o) {
    if (!on || lengthXZ(o.pos - pos) > 4.5f) begin(seed, o);
    const Vec3 f(std::sin(o.yaw), 0, std::cos(o.yaw)), r(f.z, 0, -f.x);
    // On the way a step ahead; while he stands it has a look round the lead's length, or sits.
    mood -= dt;
    if (mood < 0.0f) mood = 5.0f + 6.0f * unit(seed, (uint32_t)(t * 3.0f));
    const bool stands = o.speed < 0.15f;
    const float roam = unit(seed ^ 0x51u, (uint32_t)(t / 6.0f));
    Vec3 want = o.pos + r * (side * 0.52f) + f * (0.62f + 0.30f * folk::wander(t, seed, 0.07f));
    const bool nose = roam < (stands ? 0.55f : 0.22f);
    if (nose) { const float a = TWO_PI * unit(seed, (uint32_t)(t / 6.0f) + 77u); want = o.pos + r * (side * (0.85f + 0.25f * std::cos(a))) + f * (0.55f + 0.65f * std::sin(a)); }
    Vec3 e = want - pos;
    e.y = 0;
    const float d = lengthXZ(e), pull = std::max(0.0f, lengthXZ(o.pos - pos) - 1.35f);
    float go = d < 0.12f ? 0.0f : std::min(1.9f * d + (stands ? 0.0f : 0.75f * o.speed), stands ? 0.9f : o.speed + 1.2f) + 2.0f * pull;
    const bool sits = stands && !nose && d < 0.40f;
    if (sits) go = 0.0f;
    speed += clampf(go - speed, -5.0f * dt, 4.0f * dt);
    if (d > 0.06f && go > 0.05f) {
        // A dog goes where its nose points; it turns quicker than its owner.
        const float to = std::atan2(e.x, e.z), off = wrapPi((!stands && d < 0.5f ? o.yaw + clampf(wrapPi(to - o.yaw), -0.6f, 0.6f) : to) - yaw);
        yaw = wrapPi(yaw + clampf(off * std::min(1.0f, 7.0f * dt), -4.5f * dt, 4.5f * dt));
    }
    pos += Vec3(std::sin(yaw), 0, std::cos(yaw)) * (speed * dt);
    // relief: on the ground under its own paws.
    hill = o.hill;
    pos.y = o.pos.y + (lengthSq(hill) > 0.0f ? Land::streetAt(pos.x, pos.z) - Land::streetAt(o.pos.x, o.pos.z) : 0.0f);
    const float L = animalShape(AnimalKind::Dog, look).stand * scale;
    if (speed > 0.03f) beat = wrap01(beat + dt * speed / std::max(1.55f * L * (0.65f + 0.35f * std::min(speed, 2.0f)), 0.1f));
    sit = lerpf(sit, sits ? 1.0f : 0.0f, 1.0f - std::exp(-4.0f * dt));
    down = lerpf(down, nose && speed < 0.8f ? 1.0f : 0.0f, 1.0f - std::exp(-4.0f * dt));
    // Up at him, now and then.
    const Vec3 h = o.pos - pos;
    const float up = folk::spell(t, seed + 3u, 7.0f, 0.3f, 0.4f);
    glance = lerpf(glance, up * clampf(wrapPi(std::atan2(h.x, h.z) - yaw), -1.2f, 1.2f), 1.0f - std::exp(-6.0f * dt));
}

void MindDog::pose(float t, AnimalPose& p) const {
    const AnimalShape& h = animalShape(AnimalKind::Dog, look);
    p = AnimalPose();
    p.kind = AnimalKind::Dog; p.look = look; p.scale = scale;
    const Vec3 ahead(std::sin(yaw), 0, std::cos(yaw)), right(ahead.z, 0, -ahead.x), up(0, 1, 0);
    const float going = saturate(speed / 0.35f);
    const float bob = 0.018f * going * std::sin(2.0f * TWO_PI * beat);
    // Haunches down: the trunk slopes up to the shoulders.
    const float fore = 1.0f + bob, hind = lerpf(1.0f - bob, 0.44f, sit);
    const float slope = std::asin(clampf(h.stand * (fore - hind) / (h.hip[0].z - h.hip[1].z), -0.95f, 0.95f)) + std::atan(dot(hill, ahead));
    const Vec3 fwd = ahead * std::cos(slope) + up * std::sin(slope), u = cross(fwd, right);
    const Vec3 mid = pos + up * (h.stand * 0.5f * (fore + hind) * scale);
    const Vec3 row[4] = { right * scale, u * scale, fwd * scale, mid };
    for (int i = 0; i < 4; ++i) { p.body.m[i][0] = row[i].x; p.body.m[i][1] = row[i].y; p.body.m[i][2] = row[i].z; }
    p.headYaw = glance; p.headPitch = -slope + 0.05f + 0.30f * std::fabs(glance) - 1.00f * down - 0.08f * going;
    p.tailPitch = 0.75f - 0.4f * sit; p.tailYaw = 0.42f * std::sin(t * 11.0f) * (0.35f + 0.65f * std::fabs(std::sin(t * 0.7f)));
    // A trot: legs across from each other together. A paw on the ground goes back as the dog goes on.
    const float L = h.stand * scale, stride = std::min(1.55f * L * (0.65f + 0.35f * std::min(speed, 2.0f)), 2.2f * L);
    for (int i = 0; i < 4; ++i) {
        const Vec3 f = h.foot[i / 2] * scale;
        const float s = i & 1 ? -1.0f : 1.0f, w = wrap01(beat + ((i == 0 || i == 3) ? 0.0f : 0.5f));
        constexpr float kDown = 0.56f;
        float z, y;
        if (w < kDown) { z = kDown * stride * (0.5f - w / kDown); y = 0.0f; }
        else { const float q = (w - kDown) / (1.0f - kDown); z = kDown * stride * (smoothstep01(q) - 0.5f); y = 0.22f * L * std::sin(PI * q); }
        z *= going; y *= going;
        if (i >= 2) z += 0.42f * L * sit;                      // sitting: the hind paws come forward
        const float rise = dot(hill, right) * f.x * s + dot(hill, ahead) * (f.z + z);
        p.foot[i] = pos + right * (f.x * s) + ahead * (f.z + z) + up * (y + rise);
    }
}

Vec3 MindDog::collar() const {
    const AnimalShape& h = animalShape(AnimalKind::Dog, look);
    const Vec3 ahead(std::sin(yaw), 0, std::cos(yaw));
    const Vec3 neck = ahead * (h.neck.z * 0.88f * scale);
    return pos + Vec3(0, (h.stand + h.neck.y * 0.72f) * scale + dot(hill, neck), 0) + neck;
}

void mindLead(MindsThings& out, const Vec3& hand, const Vec3& collar, float metres, float ground, float there) {
    const float l = length(collar - hand), sag = 0.40f * std::sqrt(std::max(sq(metres) - sq(std::min(l, metres)), 0.0f));
    Vec3 was = hand;
    for (int i = 1; i <= 6; ++i) {
        const float t = (float)i / 6;
        Vec3 q = lerp(hand, collar, t);
        q.y = std::max(q.y - sag * 4 * t * (1 - t), ground + (there - ground) * t + 0.02f);
        const Vec3 d = q - was;
        const float n = length(d);
        if (n > 1e-4f) {
            const Vec3 z = d / n, x = normalizeSafe(cross(Vec3(0, 1, 0), z), Vec3(1, 0, 0)), y = cross(z, x);
            Mat4 m;
            const Vec3 row[4] = { x * 0.011f, y * 0.011f, z * (n + 0.004f), was };
            for (int k = 0; k < 4; ++k) { m.m[k][0] = row[k].x; m.m[k][1] = row[k].y; m.m[k][2] = row[k].z; }
            out.add(MindThing::Lead, m);
        }
        was = q;
    }
}

} // namespace pm
