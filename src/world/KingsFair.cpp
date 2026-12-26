// Breakwater Park between the coaster and the parkway: the carousel in its glass
// pavilion, the parachute tower, the flying chairs, the arcade along the avenue and
// the stalls down the midway. The rides that turn are at the end of the file.
#include "KingsKit.h"

namespace pm {
namespace kingspart {
namespace {
constexpr int kCanopies = 8, kChairs = 18;
constexpr float kArm = 9.5f;                     // the parachutes' reach from the mast

void carouselHouse(NyDetail& out) {
    // Sixteen sides, every other one a doorway, a clerestory of coloured glass and a tent of a roof.
    const Vec3 c(kHorseX, 0, kHorseZ);
    NyPart p, fine;
    fine.range = 120.0f;
    SimpleMeshData& w = p.of(NySkin::Wood);
    SimpleMeshData& m = p.of(NySkin::Metal);
    const int n = 16;
    const float R = 13.2f, high = 5.6f;
    auto at = [&](int i, float r, float y) { const float a = TWO_PI * ((float)i + .5f) / (float)n; return c + heading(a) * r + kUp * y; };
    for (int i = 0; i < n; ++i) {
        const Vec3 a = at(i, R, 0), b = at(i + 1, R, 0), d = normalize(b - a), o = normalize((a + b) * .5f - c);
        lathe(w, a, { { .26f, 0 }, { .26f, .5f }, { .17f, .7f }, { .15f, 4.3f }, { .25f, 4.7f }, { .25f, high } }, kWhite, 10);
        out.solid(a + kUp * (.5f * high), Vec3(.2f, .5f * high, .2f), Surface::Wood);
        // A frieze with round-headed panels, a mirror in each; the fretwork under it.
        const Vec3 q = (a + b) * .5f;
        const float half = .5f * length(b - a);
        block(w, q + kUp * (high - .1f), d * half, kUp * .55f, o * .10f, kPaint[0]);
        block(w, q + kUp * (high + .52f), d * (half + .1f), kUp * .09f, o * .22f, kPaint[2]);
        ball(fine.of(NySkin::Enamel), q + kUp * (high - .08f) + o * .10f, Vec3(.34f, .34f, .34f), kPaint[2], 6, 10);
        text(fine.of(NySkin::Enamel), q + kUp * (high - .34f) - d * 1.4f + o * .115f, o, .5f, word({ "ALL", "THE", "FUN", "OF", "THE", "SEA", "SIDE", "HERE" }, i % 8), kWhite, .012f);
        for (int k = 0; k < 6; ++k) {                                  // bulbs
            const Vec3 g = lerp(a, b, ((float)k + .5f) / 6) + kUp * (high + .74f) + o * .1f;
            ball(p.glow, g, Vec3(.085f, .085f, .085f), k & 1 ? Vec3(.85f, .60f, .28f) : Vec3(.80f, .20f, .12f), 3, 5);
        }
        if (i % 2 == 0) {                                              // closed: a dado, a pane, a coloured light over it
            block(w, q + kUp * .5f, d * (half - .2f), kUp * .5f, o * .06f, kPaint[5]);
            for (float s : { 1.0f, -1.0f })
                facing(m, o * s, q - d * (half - .2f) + kUp * 1.0f, q + d * (half - .2f) + kUp * 1.0f, q + d * (half - .2f) + kUp * 1.12f, q - d * (half - .2f) + kUp * 1.12f, kPaint[2]);
            for (int k = -2; k <= 2; ++k) beam(fine.of(NySkin::SignBoard), q + d * (.75f * (float)k) + kUp, q + d * (.75f * (float)k) + kUp * 4.9f, .035f, kWhite);
            for (float y : { 2.9f, 4.0f }) beam(fine.of(NySkin::SignBoard), q - d * half + kUp * y, q + d * half + kUp * y, .035f, kWhite);
            for (int k = -2; k < 2; ++k) for (float s : { 1.0f, -1.0f }) {
                const Vec3 e = q + d * (.75f * ((float)k + .5f)) + kUp * 4.4f;
                facing(fine.of(NySkin::Enamel), o * s, e - d * .33f - kUp * .36f, e + d * .33f - kUp * .36f, e + d * .33f + kUp * .36f, e - d * .33f + kUp * .36f, kPaint[(i + k + 8) % 8] * .8f);
            }
            const float yaw = std::atan2(o.x, o.z);
            // An octagon's corner, told to the physics in three short boxes.
            for (int k = -1; k <= 1; ++k) {
                const Vec3 e = q + d * (half * .62f * (float)k);
                out.solid(e + kUp * .56f, Vec3(.12f + .28f * half * std::fabs(std::cos(yaw)), .56f, .12f + .28f * half * std::fabs(std::sin(yaw))), Surface::Wood);
            }
        }
        // Roof: canvas gores, red and cream, a drum of windows, then a cap.
        const Vec3 e0 = at(i, R + .7f, high + .5f), e1 = at(i + 1, R + .7f, high + .5f), f0 = at(i, 5.0f, high + 3.6f), f1 = at(i + 1, 5.0f, high + 3.6f);
        cloth(p.of(NySkin::Plaster), e0, e1, f1, f0, i & 1 ? kPaint[0] : kPaint[5]);
        const Vec3 g0 = f0 + kUp * 1.5f, g1 = f1 + kUp * 1.5f;
        facing(m, o, f0, f1, g1, g0, kPane * 2);
        beam(w, f0, g0, .08f, kWhite);
        const Vec3 h0 = at(i, 5.6f, high + 5.0f), h1 = at(i + 1, 5.6f, high + 5.0f);
        tri(p.of(NySkin::Plaster), o + kUp, h0, h1, c + kUp * (high + 8.2f), i & 1 ? kPaint[5] : kPaint[0]);
    }
    lathe(m, c + kUp * (high + 8.0f), { { .3f, 0 }, { .45f, .4f }, { .1f, .8f }, { .06f, 3.2f }, { 0, 3.3f } }, kPaint[2], 8);
    cloth(p.of(NySkin::Plaster), c + kUp * (high + 11.2f), c + kUp * (high + 10.2f), c + Vec3(1.9f, high + 10.4f, .3f), c + Vec3(1.9f, high + 10.9f, .3f), kPaint[1]);
    // The floor round the ride, and a low rail to wait behind.
    prism(p.of(NySkin::Stone), [&] { std::vector<Vec3> o; for (int i = 0; i < 24; ++i) { const float a = -TWO_PI * (float)i / 24; o.push_back(c + heading(a) * 12.9f); } return o; }(), 0, .03f, kLime * .8f);
    for (int i = 0; i < n; ++i) if (i % 4 != 1) {
        const Vec3 a = at(i, 10.9f, 0), b = at(i + 1, 10.9f, 0);
        railing(fine.of(NySkin::Enamel), a, b, .95f, 1.0f, kPaint[2], 2);
        const Vec3 q = (a + b) * .5f, h = (b - a) * .5f;
        for (int k = -1; k <= 1; ++k) out.solid(q + h * (.66f * (float)k) + kUp * .48f, Vec3(.06f + std::fabs(h.x) * .33f, .48f, .06f + std::fabs(h.z) * .33f), Surface::Metal);
    }
    out.lamps.push_back({ c + kUp * 5.0f, kWarm, 320, 17, 66, 30 });
    for (float s : { -1.0f, 1.0f }) out.lamps.push_back({ c + Vec3(s * 11.5f, 4.6f, 0), kWarm, 140, 12, 66, 30 });
    out.rooms.push_back({ c - Vec3(9, 0, 9), c + Vec3(9, 5.5f, 9), .55f, .25f, "The carousel" });
    out.places.push_back({ NyUse::Look, c + Vec3(0, 0, 12.0f), 1.4f, PI, 0, Vec3(), "The Seahorse Carousel" });
    out.parts.push_back(std::move(p));
    out.parts.push_back(std::move(fine));
}

void dropTower(NyDetail& out) {
    NyPart p;
    SimpleMeshData& m = p.of(NySkin::Metal);
    const Vec3 c(kDropX, 0, kDropZ), red(.52f, .09f, .06f);
    auto leg = [&](int i, float y) {                                   // four legs drawn in as they rise
        const float t = y / kDropHigh, r = 1.5f + 5.0f * std::pow(1 - t, 2.2f), a = HALF_PI * ((float)i + .5f);
        return c + heading(a) * r + kUp * y;
    };
    const int bays = 18;
    for (int k = 0; k < bays; ++k) {
        const float y0 = kDropHigh * (float)k / bays, y1 = kDropHigh * (float)(k + 1) / bays;
        for (int i = 0; i < 4; ++i) {
            beam(m, leg(i, y0), leg(i, y1), k < 6 ? .26f : .18f, red);
            beam(m, leg(i, y1), leg(i + 1, y1), .09f, red);
            beam(m, leg(i, y0), leg(i + 1, y1), .06f, red * .85f);
            beam(m, leg(i + 1, y0), leg(i, y1), .06f, red * .85f);
        }
        if (k % 2) ball(p.glow, leg(k / 2 % 4, y1) , Vec3(.16f, .16f, .16f), Vec3(.85f, .30f, .12f), 4, 6);
    }
    for (int i = 0; i < 4; ++i) {
        const Vec3 f = leg(i, 0);
        box(p.of(NySkin::Granite), f + kUp * .5f, Vec3(1.1f, .5f, 1.1f), kGranite);
        out.solid(f + kUp * 3, Vec3(1.0f, 3, 1.0f), Surface::Metal);
    }
    // The crown: eight arms, a double ring, and the cables down to the ground.
    for (int i = 0; i < kCanopies; ++i) {
        const float a = TWO_PI * (float)i / kCanopies, b = TWO_PI * (float)(i + 1) / kCanopies;
        const Vec3 u = heading(a), v = heading(b), top = c + kUp * (kDropHigh + 1.5f);
        beam(m, top, top + u * kArm, .20f, red);
        beam(m, top + kUp * 5, top + u * (kArm * .92f), .10f, red);
        for (float r : { .55f, 1.0f }) beam(m, top + u * (kArm * r), top + v * (kArm * r), .14f, red);
        const Vec3 e = top + u * kArm;
        for (float s : { -.9f, .9f }) {
            const Vec3 q = cross(kUp, u) * s;
            beam(m, e + q, Vec3(e.x, .4f, e.z) + q, .025f, kIron * 1.5f);
        }
        ball(p.glow, e + kUp * .5f, Vec3(.26f, .26f, .26f), Vec3(.85f, .60f, .28f), 4, 6);
        // A landing mat under each, soft and low.
        mat(p.of(NySkin::Plaster), e.x - 1.3f, e.z - 1.3f, e.x + 1.3f, e.z + 1.3f, .035f, kPaint[i % 8] * .7f);
    }
    beam(m, c + kUp * (kDropHigh + 1), c + kUp * (kDropHigh + 13), .14f, red);
    ball(p.glow, c + kUp * (kDropHigh + 13.3f), Vec3(.4f, .4f, .4f), Vec3(.85f, .05f, .03f), 5, 8);
    lathe(m, c + kUp * (kDropHigh + .6f), { { 2.4f, 0 }, { 2.6f, .3f }, { 2.6f, 1.6f }, { 2.0f, 2.1f }, { 0, 2.4f } }, kPaint[5], 16);
    // The winch house in the middle, and a ring of railing with one way in.
    box(p.of(NySkin::Brick), c + kUp * 1.5f, Vec3(1.9f, 1.5f, 1.9f), Vec3(.45f, .22f, .15f), &kPitch);
    out.solid(c + kUp * 1.5f, Vec3(1.9f, 1.5f, 1.9f), Surface::Stone);
    const float R = 12.6f;
    for (float s : { -1.0f, 1.0f }) {
        rail(out, m, c + Vec3(s * R, 0, -R), c + Vec3(s * R, 0, R), kPaint[0], 2.1f, 2);
        rail(out, m, c + Vec3(s * R, 0, R), c + Vec3(s * 1.6f, 0, R), kPaint[0], 2.1f, 2);
    }
    rail(out, m, c + Vec3(-R, 0, -R), c + Vec3(R, 0, -R), kPaint[0], 2.1f, 2);
    out.lamps.push_back({ c + Vec3(0, 7, 5), kWarm, 260, 22, 66, 26 });
    out.places.push_back({ NyUse::Look, c + Vec3(0, 0, R + 1), 1.4f, PI, 0, Vec3(), "The Parachute Tower" });
    out.parts.push_back(std::move(p));
}

void chairsBase(NyDetail& out) {
    NyPart p;
    p.range = 340.0f;
    const Vec3 c(kSwingX, 0, kSwingZ);
    SimpleMeshData& m = p.of(NySkin::Metal);
    lathe(m, c, { { 6.2f, 0 }, { 6.2f, .24f }, { 1.5f, .30f }, { 1.4f, 1.8f }, { .7f, 2.3f }, { .55f, 9.0f } }, kPaint[7], 20);
    out.solid(c + kUp * 4.5f, Vec3(1.1f, 4.5f, 1.1f), Surface::Metal);
    for (int i = 0; i < 8; ++i) {
        const Side s(c, heading(TWO_PI * (float)i / 8));
        s.box(m, 0, 1.05f, 1.42f, .45f, .55f, .02f, kPaint[(i * 3) % 8]);
        ball(p.glow, s.p(0, 1.9f, 1.4f), Vec3(.1f, .1f, .1f), kWarm * .85f, 3, 5);
    }
    const float R = 11.6f;
    for (float s : { -1.0f, 1.0f }) {
        rail(out, m, c + Vec3(s * R, 0, -R), c + Vec3(s * R, 0, R), kPaint[2], 2.0f, 2);
        rail(out, m, c + Vec3(-R, 0, s * R), c + Vec3(-1.6f, 0, s * R), kPaint[2], 2.0f, 2);
        rail(out, m, c + Vec3(1.6f, 0, s * R), c + Vec3(R, 0, s * R), kPaint[2], 2.0f, 2);
    }
    out.lamps.push_back({ c + kUp * 6.5f, kWarm, 220, 18, 66, 26 });
    out.places.push_back({ NyUse::Look, c + Vec3(0, 0, R + 1), 1.3f, PI, 0, Vec3(), "The Flying Chairs" });
    out.parts.push_back(std::move(p));
}

// A stall: counter, shelves of what it has, a striped awning, a board with its name.
struct Wares { const char* name; int kind; };
void stall(NyDetail& out, NyPart& p, const Vec3& at, const Vec3& face, const Wares& w, uint32_t& rng) {
    const Side s(at, face);
    const float half = 2.3f, deep = 1.5f;
    const Vec3 col = kPaint[dice(rng, 8)], other = kPaint[5];
    SimpleMeshData& b = p.of(NySkin::Wood);
    SimpleMeshData& m = p.of(NySkin::Metal);
    s.box(b, 0, 1.5f, -deep, half, 1.5f, .06f, col * .8f);                       // back and sides
    for (float k : { -1.0f, 1.0f }) s.box(b, k * half, 1.5f, -.5f * deep, .06f, 1.5f, .5f * deep, col);
    s.box(b, 0, .50f, .05f, half, .50f, .12f, col);                              // the counter
    s.box(b, 0, 1.02f, .08f, half + .05f, .03f, .24f, kPlank * 1.3f);
    s.box(b, 0, 3.06f, -.5f * deep, half + .1f, .06f, .5f * deep + .2f, kPitch);
    s.box(b, 0, 3.45f, .16f, half, .40f, .05f, other);
    text(m, s.p(0, 3.2f, .23f), face, .44f, w.name, col, .014f);
    for (int i = 0; i < 8; ++i) {                                                // the awning, stripe by stripe, scalloped
        const float r0 = -half + 2 * half * (float)i / 8, r1 = r0 + 2 * half / 8;
        const Vec3 c = i & 1 ? other : col;
        cloth(p.of(NySkin::Plaster), s.p(r0, 2.95f, .15f), s.p(r1, 2.95f, .15f), s.p(r1, 2.35f, 1.35f), s.p(r0, 2.35f, 1.35f), c);
        s.sheet(p.of(NySkin::Plaster), r0, r1, 2.16f, 2.35f, 1.35f, c);
    }
    ball(p.glow, s.p(0, 2.7f, -.5f), Vec3(.12f, .12f, .12f), kWarm * .85f, 4, 6);
    out.lamps.push_back({ s.p(0, 2.6f, -.2f), kWarm, 90, 8, 66, 30 });
    for (int k = 0; k < 3; ++k) s.box(b, 0, 1.25f + .55f * (float)k, -deep + .25f, half - .1f, .02f, .18f, other * .8f);
    for (int k = 0; k < 24; ++k) {
        const Vec3 q = s.p(-half + .25f + .57f * (float)(k % 8), 1.27f + .55f * (float)(k / 8), -deep + .27f);
        const Vec3 c = kPaint[dice(rng, 8)];
        if (w.kind == 0) lathe(m, q, { { .09f, 0 }, { .10f, .22f }, { .04f, .3f }, { .04f, .38f }, { 0, .39f } }, c, 6);          // bottles
        else if (w.kind == 1) { ball(p.of(NySkin::Plaster), q + kUp * .15f, Vec3(.14f, .15f, .12f), c, 4, 7); ball(p.of(NySkin::Plaster), q + kUp * .36f, Vec3(.10f, .10f, .09f), c, 4, 6); }   // prizes
        else block(p.of(NySkin::Plaster), q + kUp * .14f, s.right * .15f, kUp * .14f, face * .09f, c);                        // boxes
    }
    if (w.kind == 0) {                                                           // what is cooked in front
        s.box(m, .9f, 1.12f, .02f, .55f, .08f, .16f, Vec3(.45f, .45f, .45f));
        for (int k = 0; k < 6; ++k) rod(p.of(NySkin::Plaster), s.p(.5f + .15f * (float)k, 1.23f, -.09f), s.p(.5f + .15f * (float)k, 1.23f, .12f), .03f, .03f, Vec3(.42f, .17f, .10f), 5);
    } else if (w.kind == 1) for (int k = 0; k < 3; ++k) lathe(p.of(NySkin::Plaster), s.p(-1.2f + 1.2f * (float)k, 1.05f, .1f), { { .10f, 0 }, { .13f, .18f }, { 0, .19f } }, kPaint[k], 7);
    const Vec3 c = s.p(0, 1.55f, -.5f * deep);
    out.solid(c, s.half(half + .06f, 1.55f, .5f * deep + .18f), Surface::Wood);
}

// The arcade along Breakwater Avenue: one long building of booths behind arches,
// with a towered gateway in the middle that one walks through.
void arcade(NyDetail& out) {
    const float z = -676.0f, x0 = 2126.0f, x1 = 2346.0f, gate = kWheelX;
    NyPatches p(80.0f, 0.0f), fine(70.0f, 150.0f);
    static const char* const names[] = { "SHOOTING GALLERY", "PENNY ARCADE", "HALL OF MIRRORS", "SKEE ALLEY", "GHOST TRAIN", "WAXWORKS", "CIDER GARDEN", "DODGEM HALL", "PALMIST" };
    int n = 0;
    uint32_t rng = 0xFA12u;
    for (float x = x0; x < x1 - 8; ) {
        const float w = std::min(x < gate - 6 ? gate - 6 - x : x1 - x, pick(rng, 17.0f, 23.0f));
        if (x > gate - 7 && x < gate + 6) { x = gate + 6; continue; }
        if (w < 7) { x += w; if (x >= gate - 6.5f && x < gate) x = gate + 6; continue; }
        const float c = x + .5f * w, h = pick(rng, 5.2f, 7.4f), hw = .5f * w - .05f;
        const Vec3 at(c, 0, z), col = kPaint[(n * 3 + 1) % 8], trim = n % 3 ? kPaint[5] : kPaint[2];
        SimpleMeshData& b = p.at(at).of(NySkin::Plaster);
        box(b, at + kUp * (.5f * h), Vec3(hw, .5f * h, 5.4f), col, &kPitch);
        out.solid(at + kUp * (.5f * h), Vec3(hw, .5f * h, 5.4f));
        for (float s : { -1.0f, 1.0f }) {
            const Side f(at, Vec3(0, 0, s));
            SimpleMeshData& g = fine.at(at).of(NySkin::Metal);
            const int bays = (int)(w / 4.2f);
            for (int i = 0; i < bays; ++i) {                           // arches with a dark mouth or a lit show window
                const float r = -hw + 2 * hw * ((float)i + .5f) / (float)bays, a = hw / (float)bays - .35f;
                f.sheet(g, r - a, r + a, .0f, 2.9f, 5.43f, i % 3 == 1 ? kPane * .5f : kPane * 1.5f);
                for (int k = 0; k < 8; ++k) {
                    const float q0 = PI * (float)k / 8, q1 = PI * (float)(k + 1) / 8;
                    tri(g, f.out, f.p(r, 2.9f, 5.43f), f.p(r - a * std::cos(q0), 2.9f + a * .8f * std::sin(q0), 5.43f), f.p(r - a * std::cos(q1), 2.9f + a * .8f * std::sin(q1), 5.43f), kPaint[(n + i) % 8] * .5f);
                    ball(p.at(at).glow, f.p(r - (a + .16f) * std::cos(q0), 2.9f + (a + .16f) * .8f * std::sin(q0), 5.5f), Vec3(.06f, .06f, .06f), k & 1 ? Vec3(.85f, .58f, .25f) : Vec3(.8f, .2f, .12f), 3, 5);
                }
                f.box(fine.at(at).of(NySkin::Wood), r - a - .17f, 1.55f, 5.45f, .16f, 1.55f, .10f, trim);
                f.box(fine.at(at).of(NySkin::Wood), r, .35f, 5.45f, a, .06f, .05f, trim);
            }
            f.box(b, 0, h + .12f, 5.4f, hw + .1f, .16f, .22f, trim);
            // A false front, each its own shape.
            const float up = 1.5f + .6f * (float)(n % 3);
            if (n % 3 == 0) f.box(b, 0, h + .3f + .5f * up, 5.25f, hw * .62f, .5f * up, .12f, col);
            else if (n % 3 == 1) for (int k = 0; k < 10; ++k) {
                const float q0 = PI * (float)k / 10, q1 = PI * (float)(k + 1) / 10, R = hw * .7f;
                for (float t : { 5.36f, 5.12f }) tri(b, f.out * (t > 5.2f ? 1.0f : -1.0f), f.p(0, h + .2f, t), f.p(-R * std::cos(q0), h + .2f + up * std::sin(q0), t), f.p(-R * std::cos(q1), h + .2f + up * std::sin(q1), t), trim * .95f);
            } else for (int k = -2; k <= 2; ++k) f.box(b, hw * .36f * (float)k, h + .3f + .28f * (float)(3 - std::abs(k)), 5.25f, hw * .17f, .28f * (float)(3 - std::abs(k)), .12f, k & 1 ? trim : col);
            text(p.at(at).glow, f.p(0, h - .95f, 5.47f), f.out, std::min(.95f, 1.7f * hw / (textWidth(names[n % 9], 1.0f))), names[n % 9], n & 1 ? Vec3(.85f, .22f, .12f) : Vec3(.85f, .62f, .22f), .04f);
        }
        out.lamps.push_back({ at + Vec3(0, 3.6f, 6.6f), kWarm, 150, 13, 66, 28 });
        out.lamps.push_back({ at + Vec3(0, 3.6f, -6.6f), kWarm, 150, 13, 66, 28 });
        ++n;
        x += w;
    }
    // The gateway: two minarets of lattice and bulbs, an arch of letters between.
    NyPart& g = p.at(Vec3(gate, 0, z));
    for (float s : { -1.0f, 1.0f }) {
        const Vec3 c(gate + s * 4.9f, 0, z);
        box(g.of(NySkin::Plaster), c + kUp * 4.5f, Vec3(1.05f, 4.5f, 2.2f), kPaint[5]);
        out.solid(c + kUp * 4.5f, Vec3(1.05f, 4.5f, 2.2f));
        lathe(g.of(NySkin::Plaster), c + kUp * 9, { { 1.3f, 0 }, { 1.3f, .4f }, { .85f, .7f }, { .8f, 7.5f }, { 1.25f, 8.1f }, { 1.25f, 8.5f } }, kPaint[5], 12);
        lathe(g.of(NySkin::Enamel), c + kUp * 17.5f, { { .9f, 0 }, { 1.25f, .9f }, { .9f, 2.0f }, { .25f, 2.9f }, { .06f, 3.4f }, { .05f, 5.2f }, { 0, 5.3f } }, kPaint[1], 12);
        for (int k = 0; k < 40; ++k) ball(g.glow, c + kUp * (9.8f + .165f * (float)k) + heading((float)k * .62f) * .92f, Vec3(.07f, .07f, .07f), k & 1 ? Vec3(.85f, .60f, .25f) : Vec3(.75f, .72f, .62f), 3, 5);
    }
    for (float s : { -1.0f, 1.0f }) {
        const Side f(Vec3(gate, 0, z), Vec3(0, 0, s));
        for (int k = 0; k < 14; ++k) {
            auto o = [&](int i, float r) { const float a = PI * (float)i / 14; return f.p(-std::cos(a) * r, 6.4f + std::sin(a) * r * .62f, 1.2f); };
            facing(g.of(NySkin::Plaster), f.out, o(k, 3.9f), o(k + 1, 3.9f), o(k + 1, 5.4f), o(k, 5.4f), k & 1 ? kPaint[0] : kPaint[2]);
            facing(g.of(NySkin::Plaster), -f.out, o(k, 3.9f), o(k + 1, 3.9f), o(k + 1, 5.4f), o(k, 5.4f), kPaint[0] * .6f);
            ball(g.glow, o(k, 5.55f), Vec3(.09f, .09f, .09f), Vec3(.85f, .6f, .25f), 3, 5);
        }
        f.box(g.of(NySkin::SignBoard), 0, 6.1f, 1.3f, 3.85f, .55f, .08f, kPaint[1]);
        text(g.glow, f.p(0, 5.72f, 1.42f), f.out, .74f, "BREAKWATER", Vec3(.85f, .62f, .25f), .03f);
    }
    out.lamps.push_back({ Vec3(gate, 5.0f, z), kWarm, 220, 16, 66, 26 });
    p.into(out);
    fine.into(out);
}

void midway(const NewYork& city, NyDetail& out) {
    // Stalls in two rows back to back between the rides, a string of lamps over the walk.
    NyPatches p(50.0f, 110.0f);
    uint32_t rng = 0x57A11u;
    static const Wares w[] = { { "HOT FRANKS", 0 }, { "RING TOSS", 1 }, { "SALT TAFFY", 2 }, { "COCONUT SHY", 1 }, { "CLAMS", 0 }, { "CORN", 0 }, { "POSTCARDS", 2 }, { "LEMON ICE", 0 },
                               { "DUCK POND", 1 }, { "HATS", 2 }, { "CANDY FLOSS", 2 }, { "HIGH STRIKER", 1 }, { "GINGER BEER", 0 }, { "KNISHES", 0 } };
    int n = 0;
    for (float x = 2184.0f; x < 2230.0f; x += 5.6f)
        for (float s : { 1.0f, -1.0f }) {
            const Vec3 at(x, 0, -716.0f + s * 1.7f);
            stall(out, p.at(at), at, Vec3(0, 0, s), w[n++ % 14], rng);
        }
    for (float z = -790.0f; z < -765.0f; z += 6.2f) {                  // and a few against the parkway's side, looking in
        const Vec3 at(2345.5f, 0, z);
        stall(out, p.at(at), at, Vec3(-1, 0, 0), w[n++ % 14], rng);
    }
    for (float x : { 2184.0f, 2228.0f, 2274.0f, 2318.0f })
        for (float z : { -729.0f, -694.0f }) {
            const Vec3 a(x, 0, z);
            NyPart& q = p.at(a);
            beam(q.of(NySkin::SignBoard), a, a + kUp * 6.2f, .09f, kWhite);
            out.solid(a + kUp * 3.1f, Vec3(.1f, 3.1f, .1f), Surface::Wood);
            out.lamps.push_back({ a + kUp * 5.6f, kWarm, 160, 15, 66, 26 });
            const Vec3 to = a + Vec3(x < 2318 ? (x < 2200 ? 44.0f : x < 2230 ? 46.0f : 44.0f) : 0.0f, 0, x < 2318 ? 0 : (z < -700 ? 35.0f : 0));
            if (length(to - a) < 1) continue;
            const int k = (int)(length(to - a) / 1.6f);
            Vec3 last = a + kUp * 6.1f;
            for (int i = 1; i <= k; ++i) {                             // sagging
                const float t = (float)i / (float)k;
                const Vec3 g = lerp(a, to, t) + kUp * (6.1f - 1.1f * 4 * t * (1 - t));
                beam(q.of(NySkin::Ironwork), last, g, .012f, kIron);
                if (i < k) ball(q.glow, g - kUp * .10f, Vec3(.07f, .09f, .07f), kPaint[i % 8] * 1.15f + Vec3(.05f, .05f, .05f), 3, 5);
                last = g;
            }
        }
    for (float x = 2192; x < 2345; x += 21) for (float z : { -686.5f, -733.5f }) {
        const Vec3 at(x, 0, z);
        if (std::fabs(x - kHorseX) < 15 && z < -700) continue;
        bench(out, p.at(at), at, z < -700 ? 0.0f : PI, kPlank, kIron);
        lathe(p.at(at).of(NySkin::Enamel), at + Vec3(1.8f, 0, 0), { { .26f, 0 }, { .30f, .85f }, { .22f, .95f }, { 0, .96f } }, kPaint[3] * .7f, 9);
        out.solid(at + Vec3(1.8f, .48f, 0), Vec3(.26f, .48f, .26f), Surface::Metal);
    }
    (void)city;
    p.into(out);
}

// East of the parkway: the bath house, with its court, and a crazy golf course beside it.
void baths(NyDetail& out) {
    NyPart p, fine;
    fine.range = 150.0f;
    SimpleMeshData& b = p.of(NySkin::Brick);
    SimpleMeshData& s = p.of(NySkin::Stone);
    const Vec3 c(2462, 0, -742), tint(.52f, .36f, .24f);
    const Vec3 roof(.40f, .16f, .10f);
    struct Wing { float x, z, hx, hz, h; };
    for (const Wing& w : { Wing{ 0, 28, 46, 8, 7.5f }, Wing{ -40, -4, 6, 24, 6.0f }, Wing{ 40, -4, 6, 24, 6.0f }, Wing{ 0, 28, 11, 10, 11.0f } }) {
        const Vec3 o = c + Vec3(w.x, 0, w.z);
        box(b, o + kUp * (.5f * w.h), Vec3(w.hx, .5f * w.h, w.hz), tint);
        box(s, o + kUp * (w.h + .15f), Vec3(w.hx + .35f, .22f, w.hz + .35f), kLime);
        hip(p.of(NySkin::RoofShingle), o + kUp * (w.h + .35f), w.hx, w.hz, .42f * std::min(w.hx, w.hz), .5f, roof);
        out.solid(o + kUp * (.5f * w.h), Vec3(w.hx, .5f * w.h, w.hz));
        const bool longX = w.hx > w.hz;
        for (float k : { -1.0f, 1.0f }) {
            const Side f(o, longX ? Vec3(0, 0, k) : Vec3(k, 0, 0));
            const float run = longX ? w.hx : w.hz, d = longX ? w.hz : w.hx;
            for (float r = -run + 2; r < run - 1; r += 3.4f) {         // round-headed windows
                if (w.h < 9 && longX && std::fabs(r) < 12.5f) continue;
                f.sheet(fine.of(NySkin::Metal), r - .7f, r + .7f, 1.1f, 3.6f, d + .04f, kPane);
                for (int q = 0; q < 6; ++q) tri(fine.of(NySkin::Metal), f.out, f.p(r, 3.6f, d + .04f), f.p(r - .7f * std::cos(PI * (float)q / 6), 3.6f + .7f * std::sin(PI * (float)q / 6), d + .04f), f.p(r - .7f * std::cos(PI * (float)(q + 1) / 6), 3.6f + .7f * std::sin(PI * (float)(q + 1) / 6), d + .04f), kPane * 1.6f);
                f.box(fine.of(NySkin::Stone), r, 1.02f, d + .06f, .9f, .08f, .12f, kLime);
                f.box(fine.of(NySkin::Stone), r, 4.4f, d + .03f, .14f, .2f, .07f, kLime);
                f.sheet(fine.of(NySkin::Enamel), r - .03f, r + .03f, 1.1f, 4.2f, d + .06f, kWhite);
            }
        }
    }
    // Front: three tall doorways and the name; two domed turrets.
    const Side f(c + Vec3(0, 0, 38), Vec3(0, 0, 1));
    for (float r : { -5.0f, 0.0f, 5.0f }) {
        f.sheet(p.of(NySkin::Wood), r - 1.3f, r + 1.3f, 0, 3.4f, .05f, Vec3(.10f, .22f, .24f));
        f.box(s, r - 1.6f, 1.9f, .08f, .22f, 1.9f, .16f, kLime); f.box(s, r + 1.6f, 1.9f, .08f, .22f, 1.9f, .16f, kLime);
        f.box(s, r, 3.95f, .10f, 1.95f, .22f, .22f, kLime);
        for (float k : { -.65f, .65f }) f.sheet(p.of(NySkin::Metal), r + k - .45f, r + k + .45f, 1.5f, 3.1f, .07f, kPane * 1.5f);
    }
    text(s, f.p(0, 7.4f, .10f), f.out, 1.15f, "BREAKWATER BATHS", kLime, .05f);
    f.box(s, 0, 6.9f, .05f, 10.5f, .08f, .12f, kLime); f.box(s, 0, 9.1f, .05f, 10.5f, .08f, .12f, kLime);
    for (float k : { -1.0f, 1.0f }) {
        const Vec3 t = f.p(k * 11.0f, 0, -1.5f);
        lathe(b, t, { { 2.2f, 0 }, { 2.2f, 13.5f } }, tint * 1.05f, 14);
        lathe(s, t + kUp * 13.5f, { { 2.5f, 0 }, { 2.5f, .4f }, { 1.7f, .5f }, { 1.7f, 2.6f }, { 2.1f, 2.8f }, { 2.1f, 3.0f } }, kLime, 14);
        lathe(p.of(NySkin::Metal), t + kUp * 16.5f, { { 2.0f, 0 }, { 1.85f, .9f }, { 1.2f, 1.8f }, { .3f, 2.3f }, { .1f, 3.4f }, { 0, 3.5f } }, Vec3(.20f, .36f, .31f), 14);
        out.solid(t + kUp * 8, Vec3(1.9f, 8, 1.9f));
        lampPost(out, p, f.p(k * 7.6f, 0, 3.2f), 4.2f, kIron);
    }
    // The court behind: a wall to the beach with gates, a pool in tile, changing cabins.
    SimpleMeshData& w = p.of(NySkin::Plaster);
    wall(out, w, c + Vec3(-34, 0, -28), Vec3(1, 0, 0), 68, 2.8f, .3f, { { 14, 17, 0, 2.4f }, { 51, 54, 0, 2.4f } }, kPaint[5], Surface::Stone);
    mat(s, c.x - 20, c.z - 14, c.x + 20, c.z + 8, .05f, Vec3(.30f, .52f, .56f));
    for (float k : { -1.0f, 1.0f }) {
        box(s, c + Vec3(k * 20.3f, .15f, -3), Vec3(.3f, .15f, 11.6f), kLime); box(s, c + Vec3(0, .15f, -3 + k * 11.3f), Vec3(20, .15f, .3f), kLime);
    }
    out.solid(c + Vec3(0, .16f, -3), Vec3(20.4f, .16f, 11.4f), Surface::Water);
    SimpleMeshData& cab = fine.of(NySkin::Wood);
    for (int i = 0; i < 18; ++i) {
        const Vec3 q = c + Vec3(-32.0f + 2.1f * (float)(i % 9), 0, i < 9 ? 17.5f : -25.0f) + Vec3(i % 9 > 3 ? 47.0f - 4.5f : 0.0f, 0, 0);
        const Side o(q, Vec3(0, 0, i < 9 ? -1.0f : 1.0f));
        const Vec3 col = kPaint[(i * 5) % 8];
        for (float r = -.9f; r < .9f; r += .45f) o.box(cab, r + .22f, 1.15f, 0, .22f, 1.15f, .9f, std::fmod(r + .9f, .9f) < .3f ? col : kWhite);
        gable(fine, q + kUp * 2.3f, Vec3(0, 0, 1), .9f, 1.0f, .55f, .1f, col * .7f, NySkin::Wood, col);
        out.solid(q + kUp * 1.3f, Vec3(1, 1.3f, .9f), Surface::Wood);
    }
    out.places.push_back({ NyUse::Look, f.p(0, 0, 2.0f), 1.5f, PI, 0, Vec3(), "Breakwater Baths" });

    out.parts.push_back(std::move(p));
    out.parts.push_back(std::move(fine));
}

// Crazy golf: nine felt greens with something silly on each.
void golf(NyDetail& out) {
    NyPart fine;
    fine.range = 150.0f;
    SimpleMeshData& cab = fine.of(NySkin::Wood);
    uint32_t rng = 0x601Fu;
    for (int i = 0; i < 9; ++i) {
        const Vec3 g(2572.0f + 13.5f * (float)(i % 3), 0, -780.0f + 13.0f * (float)(i / 3));
        const bool bent = i % 2;
        mat(fine.of(NySkin::Grass), g.x - 1.0f, g.z - 4.5f, g.x + 1.0f, g.z + 4.5f, .05f, Vec3(.6f, 1.0f, .55f) * .8f);
        if (bent) mat(fine.of(NySkin::Grass), g.x + 1.0f, g.z + 2.5f, g.x + 5.0f, g.z + 4.5f, .05f, Vec3(.6f, 1.0f, .55f) * .8f);
        const Vec3 col = kPaint[dice(rng, 8)];
        for (float s2 : { -1.0f, 1.0f }) box(cab, g + Vec3(s2 * 1.08f, .09f, s2 > 0 && bent ? -1.0f : 0), Vec3(.08f, .09f, s2 > 0 && bent ? 3.5f : 4.6f), col);
        SimpleMeshData& t = fine.of(NySkin::Plaster);
        const Vec3 q = g + Vec3(0, 0, .5f);
        if (i % 4 == 0) {                                              // a windmill
            lathe(t, q, { { .95f, 0 }, { .62f, 2.4f }, { .75f, 2.5f }, { 0, 3.3f } }, col, 8);
            for (int k = 0; k < 4; ++k) { const Vec3 d = Vec3(std::sin(.4f + HALF_PI * (float)k), std::cos(.4f + HALF_PI * (float)k), 0); block(cab, q + Vec3(0, 2.3f, -.95f) + d * .85f, d * .8f, cross(d, Vec3(0, 0, 1)) * .16f, Vec3(0, 0, .02f), kWhite); }
        } else if (i % 4 == 1) { crag(t, q, Vec3(1.2f, 1.7f, 1.2f), 77u + (uint32_t)i, kLime * .8f); }
        else if (i % 4 == 2) { lathe(t, q, { { .8f, 0 }, { .5f, 3.0f }, { .7f, 3.1f }, { .7f, 3.3f }, { .4f, 3.4f }, { .4f, 4.0f }, { 0, 4.5f } }, kWhite, 10); lathe(t, q, { { .72f, 1.0f }, { .62f, 1.8f } }, kPaint[0], 10); }   // a lighthouse
        else { ball(t, q + kUp * .9f, Vec3(1.0f, .9f, 1.9f), kPaint[1], 7, 10); tri(t, Vec3(1, 0, 0), q + Vec3(.05f, 1.0f, 1.6f), q + Vec3(.05f, 2.1f, 2.7f), q + Vec3(.05f, 1.0f, 2.3f), kPaint[1]); tri(t, Vec3(-1, 0, 0), q + Vec3(-.05f, 1.0f, 1.6f), q + Vec3(-.05f, 2.1f, 2.7f), q + Vec3(-.05f, 1.0f, 2.3f), kPaint[1]); }   // a whale
        out.solid(q + kUp * 1.0f, Vec3(.8f, 1.0f, .8f), Surface::Stone);
        rod(fine.of(NySkin::Enamel), g + Vec3(bent ? 4.0f : 0, 0, bent ? 3.5f : 3.8f), g + Vec3(bent ? 4.0f : 0, 1.6f, bent ? 3.5f : 3.8f), .02f, .02f, kWhite, 4);
    }
    out.parts.push_back(std::move(fine));
}

// ================================ what turns =================================
// The angle of a ride that runs, stops and runs again: `on` seconds under way out of
// every `cycle`, eased at both ends, `turns` whole turns each time.
float ridden(double seconds, float cycle, float on, float ease, int turns, float* pace = nullptr) {
    const double n = std::floor(seconds / cycle);
    const float t = std::min((float)(seconds - n * cycle), on), full = on - ease;     // time at full speed, in effect
    auto area = [&](float x) {                                         // of the speed's trapezium up to x
        if (x < ease) return .5f * x * x / ease;
        if (x < on - ease) return x - .5f * ease;
        return full - .5f * sq(on - x) / ease;
    };
    if (pace) *pace = clampf(std::min(t, on - t) / ease, 0.0f, 1.0f);
    return TWO_PI * (float)turns * area(t) / full;
}

struct Turners : Ride {
    size_t floor_ = 0, horse = 0, chute = 0, top = 0, chair = 0;
    static constexpr int kRows = 3, kPerRow = 10;

    static NyModel seahorse(const Vec3& coat, const Vec3& saddle) {
        NyModel h;
        NyPart& p = h.part;
        p.range = 130.0f;
        SimpleMeshData& b = p.of(NySkin::Plaster);
        rod(p.of(NySkin::Enamel), Vec3(0, -1.0f, 0), Vec3(0, 2.6f, 0), .028f, .028f, kPaint[2] * 1.1f, 8);
        ball(b, Vec3(0, .85f, 0), Vec3(.24f, .29f, .55f), coat, 7, 10);
        rod(b, Vec3(0, .95f, .38f), Vec3(0, 1.45f, .68f), .19f, .12f, coat, 8);
        ball(b, Vec3(0, 1.50f, .82f), Vec3(.10f, .13f, .24f), coat, 6, 8);
        for (float s : { -.06f, .06f }) rod(b, Vec3(s, 1.60f, .70f), Vec3(s * 1.3f, 1.75f, .68f), .035f, .005f, coat, 5);
        for (int i = 0; i < 6; ++i) ball(b, Vec3(0, 1.02f + .1f * (float)i, .24f + .058f * (float)i), Vec3(.05f, .08f, .08f), kWhite, 4, 6);     // the mane
        rod(b, Vec3(0, .78f, -.45f), Vec3(0, .45f, -.95f), .16f, .10f, coat, 8);        // and a fish's tail, curled
        rod(b, Vec3(0, .45f, -.95f), Vec3(0, .62f, -1.25f), .10f, .05f, coat, 7);
        for (float s : { -1.0f, 1.0f }) for (float u : { -1.0f, 1.0f }) tri(b, Vec3(0, u, u), Vec3(0, .60f, -1.2f), Vec3(s * .32f, .85f, -1.45f), Vec3(0, .72f, -1.36f), saddle);
        for (float s : { -.14f, .14f }) {
            rod(b, Vec3(s, .72f, .36f), Vec3(s, .50f, .72f), .08f, .055f, coat, 6);
            rod(b, Vec3(s, .50f, .72f), Vec3(s, .28f, .50f), .055f, .045f, coat, 6);
        }
        ball(b, Vec3(0, 1.10f, -.02f), Vec3(.20f, .07f, .26f), saddle, 5, 8);
        block(b, Vec3(0, 1.2f, -.26f), Vec3(.15f, 0, 0), Vec3(0, .09f, 0), Vec3(0, 0, .03f), saddle);
        return h;
    }
    void models(std::vector<NyModel>& all) override {
        floor_ = all.size();
        {   // The carousel's floor, its mirrored drum and the canopy that turns with it.
            NyModel f;
            NyPart& p = f.part;
            p.range = 260.0f;
            lathe(p.of(NySkin::Planks), Vec3(), { { kHorseR, .12f }, { kHorseR, .40f }, { 0, .401f } }, kPlank * 1.2f, 32);
            const int n = 12;
            for (int i = 0; i < n; ++i) {
                const Side s(Vec3(), heading(TWO_PI * (float)i / n));
                const float r = 2.6f, half = r * std::tan(PI / n);
                s.box(p.of(NySkin::SignBoard), 0, 2.5f, r - .06f, half, 2.1f, .05f, i & 1 ? kPaint[0] : kPaint[1]);
                s.sheet(p.of(NySkin::Metal), -half * .7f, half * .7f, 1.1f, 3.4f, r + .01f, Vec3(.42f, .46f, .48f));
                ball(p.of(NySkin::Enamel), s.p(0, 3.9f, r), Vec3(.16f, .16f, .1f), kPaint[2], 5, 8);
                const Side e(Vec3(), heading(TWO_PI * ((float)i + .5f) / n));
                beam(p.of(NySkin::SignBoard), e.p(0, 4.5f, 2.3f), e.p(0, 4.5f, kHorseR), .06f, kWhite);
                const Side q(Vec3(), heading(TWO_PI * (float)i / n));
                const float R = kHorseR * std::cos(PI / n), w = kHorseR * std::sin(PI / n);
                q.box(p.of(NySkin::SignBoard), 0, 4.45f, R, w, .32f, .05f, i & 1 ? kPaint[5] : kPaint[0]);
                for (int k = 0; k < 5; ++k) ball(p.glow, q.p(-w + 2 * w * ((float)k + .5f) / 5, 4.1f, R), Vec3(.06f, .06f, .06f), k & 1 ? Vec3(.85f, .6f, .28f) : Vec3(.75f, .72f, .6f), 3, 5);
            }
            f.at.resize(1);
            all.push_back(std::move(f));
        }
        horse = all.size();
        const Vec3 coats[3] = { Vec3(.66f, .62f, .52f), Vec3(.30f, .17f, .10f), Vec3(.40f, .52f, .50f) };
        for (int i = 0; i < kRows; ++i) { all.push_back(seahorse(coats[i], kPaint[i == 1 ? 1 : i * 2])); all.back().at.resize(kPerRow); }
        chute = all.size();
        for (int kind = 0; kind < 2; ++kind) {                         // a canopy, its lines and a bench for two
            NyModel c;
            NyPart& p = c.part;
            const int n = 14;
            for (int i = 0; i < n; ++i) {
                auto v = [&](int k, float r, float y) { return heading(TWO_PI * (float)k / n) * r + kUp * y; };
                const Vec3 col = i & 1 ? kPaint[5] : kPaint[kind ? 1 : 0];
                const float r[4] = { 3.1f, 2.7f, 1.6f, .25f }, y[4] = { 5.2f, 6.2f, 7.1f, 7.5f };
                for (int k = 0; k < 3; ++k) cloth(p.of(NySkin::Plaster), v(i, r[k], y[k]), v(i + 1, r[k], y[k]), v(i + 1, r[k + 1], y[k + 1]), v(i, r[k + 1], y[k + 1]), col);
                if (i % 2 == 0) beam(p.of(NySkin::Enamel), v(i, 3.1f, 5.2f), Vec3(i < n / 2 ? .6f : -.6f, 1.5f, 0), .012f, kWhite);
            }
            SimpleMeshData& m = p.of(NySkin::Metal);
            box(p.of(NySkin::SignBoard), Vec3(0, .55f, 0), Vec3(.75f, .05f, .25f), kPaint[2]);
            box(p.of(NySkin::SignBoard), Vec3(0, .9f, -.26f), Vec3(.75f, .3f, .04f), kPaint[2]);
            for (float s : { -.72f, .72f }) beam(m, Vec3(s, .5f, 0), Vec3(s * .8f, 1.55f, 0), .03f, kIron * 2);
            beam(m, Vec3(-.62f, 1.5f, 0), Vec3(.62f, 1.5f, 0), .04f, kIron * 2);
            ball(p.of(NySkin::Ironwork), Vec3(0, 7.6f, 0), Vec3(.3f, .2f, .3f), kIron * 2, 4, 8);
            c.at.resize(kCanopies / 2);
            all.push_back(std::move(c));
        }
        top = all.size();
        {   // The flying chairs' crown.
            NyModel t;
            NyPart& p = t.part;
            lathe(p.of(NySkin::Plaster), Vec3(0, 9.0f, 0), { { .8f, -2.0f }, { 1.5f, -.6f }, { 5.6f, 0 }, { 5.8f, .9f }, { 3.2f, 1.7f }, { .8f, 3.4f }, { .2f, 3.8f }, { 0, 4.6f } }, kPaint[5], 18);
            for (int i = 0; i < 18; ++i) {
                const Side s(Vec3(0, 9.0f, 0), heading(TWO_PI * (float)i / 18));
                s.box(p.of(NySkin::Enamel), 0, .45f, 5.72f, .82f, .36f, .05f, kPaint[i % 3 == 0 ? 0 : i % 3 == 1 ? 7 : 2]);
                ball(p.glow, s.p(0, .98f, 5.75f), Vec3(.1f, .1f, .1f), i & 1 ? Vec3(.85f, .58f, .25f) : Vec3(.8f, .22f, .14f), 3, 5);
                ball(p.glow, s.p(0, 1.85f, 3.2f), Vec3(.08f, .08f, .08f), Vec3(.8f, .7f, .5f), 3, 5);
            }
            t.at.resize(1);
            all.push_back(std::move(t));
        }
        chair = all.size();
        NyModel c;                                                     // origin at the end of the arm
        c.part.range = 240.0f;
        SimpleMeshData& m = c.part.of(NySkin::Metal);
        for (float s : { -.26f, .26f }) for (float z : { -.2f, .2f }) beam(m, Vec3(s, -4.6f, z), Vec3(0, 0, 0), .009f, kIron * 2);
        box(m, Vec3(0, -5.0f, 0), Vec3(.27f, .03f, .24f), kPaint[0]);
        box(m, Vec3(0, -4.75f, -.23f), Vec3(.27f, .25f, .02f), kPaint[0]);
        for (float s : { -.27f, .27f }) beam(m, Vec3(s, -5.0f, 0), Vec3(s, -4.6f, 0), .02f, kIron * 2);
        c.at.resize(kChairs);
        all.push_back(std::move(c));
    }
    void pose(std::vector<NyModel>& all, double seconds, float) override {
        // Seahorses: round once in twelve seconds, up and down twice as they go.
        const float a = ridden(seconds, 105.0f, 84.0f, 9.0f, 6);
        const Vec3 h(kHorseX, 0, kHorseZ);
        all[floor_].at[0] = nykit::pose(h, a);
        for (int r = 0; r < kRows; ++r)
            for (int i = 0; i < kPerRow; ++i) {
                const float at = a + TWO_PI * ((float)i + .33f * (float)r) / kPerRow, lift = .30f * std::sin(a * 12.0f + (float)i * PI + (float)r * 2.1f);
                all[horse + (size_t)r].at[(size_t)i] = nykit::pose(h + heading(at) * (4.2f + 2.0f * (float)r) + kUp * (.62f + lift), at + HALF_PI);
            }
        // Parachutes: wound up, a breath at the top, then the drop, slowed at the end.
        for (int i = 0; i < kCanopies; ++i) {
            const double cycle = 52.0;
            const double p = seconds + (double)(i * 5 % 8) * cycle / 8.0;
            const float t = (float)(p - std::floor(p / cycle) * cycle);
            const float high = kDropHigh - 7.4f;
            float y = 0.12f;
            if (t < 26) y += high * smoothstep01(t / 26);
            else if (t < 29) y += high;
            else if (t < 42) { const float u = (t - 29) / 13; y += high * (1 - (u < .12f ? u * u / .24f : u < .8f ? u - .06f : .84f - (1 - u) * (1 - u) / .4f) / .84f); }
            const float ang = TWO_PI * (float)i / kCanopies;
            const float sway = t > 29 && t < 42 ? .05f * std::sin((t - 29) * 2.2f) * std::sin(PI * (t - 29) / 13) : 0.0f;
            all[chute + (size_t)(i % 2)].at[(size_t)(i / 2)] = nykit::pose(Vec3(kDropX, y, kDropZ) + heading(ang) * kArm, ang, sway);
        }
        // Chairs: the faster the crown turns, the further out they hang.
        float pace = 0;
        const float b = -ridden(seconds + 31.0, 92.0f, 70.0f, 14.0f, 13, &pace);
        const Vec3 s(kSwingX, 0, kSwingZ);
        all[top].at[0] = nykit::pose(s, b);
        const float out = .72f * smoothstep01(pace);
        for (int i = 0; i < kChairs; ++i) {
            const float at = b + TWO_PI * (float)i / kChairs;
            all[chair].at[(size_t)i] = nykit::pose(s + heading(at) * (i & 1 ? 5.4f : 4.3f) + kUp * 9.0f, at - HALF_PI, 0, -out * (i & 1 ? 1.0f : .94f));
        }
    }
};
}

void fair(const NewYork& city, NyDetail& out) {
    carouselHouse(out);
    dropTower(out);
    chairsBase(out);
    arcade(out);
    midway(city, out);
    baths(out);
    golf(out);
}
std::unique_ptr<Ride> fairRides() { return std::make_unique<Turners>(); }
}
} // namespace pm
