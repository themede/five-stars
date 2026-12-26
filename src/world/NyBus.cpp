#include "NyBus.h"
#include <cmath>

namespace pm {
using namespace nymesh;
using namespace nybus;

namespace {
const Vec3 kWhite(.62f, .64f, .65f), kBlue(.035f, .11f, .30f), kDark(.035f, .037f, .04f), kRubber(.022f, .022f, .024f);
const Vec3 kGrey(.24f, .25f, .27f), kSeat(.05f, .13f, .34f), kRail(.72f, .55f, .06f), kLining(.46f, .47f, .46f);
const Vec3 kSteel(.40f, .41f, .43f);

// The side of the body: panels around window openings, seen from both sides.
struct Side {
    SimpleMeshData& m;
    float x;                       // outer face; the inner one is 6 cm in
    void panel(float z0, float z1, float y0, float y1, const Vec3& out, const Vec3& in) const {
        const float s = x > 0 ? 1.0f : -1.0f, xi = x - 0.06f * s;
        const Vec3 o(s, 0, 0);
        facing(m, o, Vec3(x, y0, z0), Vec3(x, y0, z1), Vec3(x, y1, z1), Vec3(x, y1, z0), out);
        facing(m, -o, Vec3(xi, y0, z0), Vec3(xi, y0, z1), Vec3(xi, y1, z1), Vec3(xi, y1, z0), in);
        // The reveal of the openings beside and above it.
        facing(m, Vec3(0, 0, -1), Vec3(xi, y0, z0), Vec3(x, y0, z0), Vec3(x, y1, z0), Vec3(xi, y1, z0), kDark);
        facing(m, Vec3(0, 0, 1), Vec3(xi, y0, z1), Vec3(x, y0, z1), Vec3(x, y1, z1), Vec3(xi, y1, z1), kDark);
        facing(m, Vec3(0, 1, 0), Vec3(xi, y1, z0), Vec3(x, y1, z0), Vec3(x, y1, z1), Vec3(xi, y1, z1), kDark);
        facing(m, Vec3(0, -1, 0), Vec3(xi, y0, z0), Vec3(x, y0, z0), Vec3(x, y0, z1), Vec3(xi, y0, z1), kDark);
    }
};

constexpr float kSill = 1.18f, kHead = 2.42f, kSkirt = 0.24f, kCant = 2.86f;

void wheelArch(SimpleMeshData& m, float side, float z) {
    // A half ring of black over the wheel, standing a little off the panel.
    const float x = side * (kWide + 0.012f);
    const int n = 10;
    for (int i = 0; i < n; ++i) {
        const float a = PI * (float)i / (float)n, b = PI * (float)(i + 1) / (float)n;
        auto at = [&](float t, float r) { return Vec3(x, kWheel + std::sin(t) * r, z + std::cos(t) * r); };
        facing(m, Vec3(side, 0, 0), at(a, .52f), at(b, .52f), at(b, .62f), at(a, .62f), kDark);
        const Vec3 in(side * 0.004f, 0, 0);
        tri(m, Vec3(side, 0, 0), Vec3(x, kWheel, z) - in, at(a, .52f) - in, at(b, .52f) - in, kRubber);
    }
    facing(m, Vec3(side, 0, 0), Vec3(x - side * .004f, kSkirt, z - .52f), Vec3(x - side * .004f, kSkirt, z + .52f),
           Vec3(x - side * .004f, kWheel, z + .52f), Vec3(x - side * .004f, kWheel, z - .52f), kRubber);
}

void bothWays(SimpleMeshData& m, const Vec3& n, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Vec3& out, const Vec3& in) {
    facing(m, n, a, b, c, d, out);
    const Vec3 back = n * -0.05f;
    facing(m, -n, a + back, b + back, c + back, d + back, in);
}

void seatPair(SimpleMeshData& m, float x, float z, float face) {
    // Two moulded seats on a cantilever, looking along z * face.
    for (float dx : { -0.225f, 0.225f }) {
        box(m, Vec3(x + dx, kFloor + 0.44f, z), Vec3(.205f, .035f, .21f), kSeat);
        block(m, Vec3(x + dx, kFloor + 0.76f, z - face * .23f), Vec3(.205f, 0, 0), Vec3(0, .33f, -face * .05f), Vec3(0, .004f, .025f), kSeat);
        box(m, Vec3(x + dx, kFloor + 1.10f, z - face * .275f), Vec3(.16f, .018f, .022f), kRail);
    }
    box(m, Vec3(x, kFloor + 0.20f, z), Vec3(.05f, .20f, .12f), kGrey);
}

// The benches for two: over the engine they stand a step higher.
struct Bench { float x, z, up; };
std::vector<Bench> benches() {
    std::vector<Bench> all;
    for (float z = -3.35f; z > -5.6f; z -= .78f) for (float s : { -1.0f, 1.0f }) all.push_back({ s * .76f, z, .20f });
    for (float z : { -1.55f, -.72f, .12f, .95f, 1.78f }) all.push_back({ -.76f, z, 0.0f });
    for (float z : { -1.55f, 1.62f, 2.45f }) all.push_back({ .76f, z, 0.0f });
    return all;
}

// Three wide by five high, as the boards on the buses write them.
// Rows from the top, three bits each.
int rows(char c, int r) {
    static const struct { char c; unsigned char r[5]; } font[] = {
        { '0', { 7, 5, 5, 5, 7 } }, { '1', { 2, 6, 2, 2, 7 } }, { '2', { 7, 1, 7, 4, 7 } }, { '3', { 7, 1, 7, 1, 7 } },
        { '4', { 5, 5, 7, 1, 1 } }, { '5', { 7, 4, 7, 1, 7 } }, { '6', { 7, 4, 7, 5, 7 } }, { '7', { 7, 1, 2, 2, 2 } },
        { '8', { 7, 5, 7, 5, 7 } }, { '9', { 7, 5, 7, 1, 7 } }, { 'A', { 2, 5, 7, 5, 5 } }, { 'B', { 6, 5, 6, 5, 6 } },
        { 'C', { 3, 4, 4, 4, 3 } }, { 'D', { 6, 5, 5, 5, 6 } }, { 'E', { 7, 4, 6, 4, 7 } }, { 'F', { 7, 4, 6, 4, 4 } },
        { 'G', { 3, 4, 5, 5, 3 } }, { 'H', { 5, 5, 7, 5, 5 } }, { 'I', { 7, 2, 2, 2, 7 } }, { 'J', { 1, 1, 1, 5, 2 } },
        { 'K', { 5, 5, 6, 5, 5 } }, { 'L', { 4, 4, 4, 4, 7 } }, { 'M', { 5, 7, 7, 5, 5 } }, { 'N', { 6, 5, 5, 5, 5 } },
        { 'O', { 2, 5, 5, 5, 2 } }, { 'P', { 6, 5, 6, 4, 4 } }, { 'Q', { 2, 5, 5, 6, 3 } }, { 'R', { 6, 5, 6, 5, 5 } },
        { 'S', { 3, 4, 2, 1, 6 } }, { 'T', { 7, 2, 2, 2, 2 } }, { 'U', { 5, 5, 5, 5, 7 } }, { 'V', { 5, 5, 5, 5, 2 } },
        { 'W', { 5, 5, 7, 7, 5 } }, { 'X', { 5, 5, 2, 5, 5 } }, { 'Y', { 5, 5, 2, 2, 2 } }, { 'Z', { 7, 1, 2, 4, 7 } } };
    if (c >= 'a' && c <= 'z') c = (char)(c - 32);
    for (const auto& f : font) if (f.c == c) return f.r[r];
    return 0;
}
// Lit cells on a board: `right` is the way it is read, centred on `at`.
void text(SimpleMeshData& glow, const Vec3& at, const Vec3& right, const Vec3& out, float cell, const std::string& s) {
    const float w = (float)(4 * s.size() - 1) * cell;
    for (size_t i = 0; i < s.size(); ++i)
        for (int r = 0; r < 5; ++r) {
            const int bits = rows(s[i], r);
            for (int c = 0; c < 3; ++c) {
                if (!(bits & (4 >> c))) continue;
                const Vec3 p = at + right * (-0.5f * w + ((float)(4 * i) + (float)c + 0.5f) * cell) + Vec3(0, (2.0f - (float)r) * cell, 0) + out * 0.006f;
                const Vec3 x = right * (0.43f * cell), y(0, 0.43f * cell, 0);
                facing(glow, out, p - x - y, p + x - y, p + x + y, p - x + y, Vec3(1.0f, .52f, .10f));
            }
        }
}
} // namespace

std::vector<BusPlace> busPlaces() {
    std::vector<BusPlace> all;
    all.push_back({ Vec3(-.68f, kFloor + .665f, 4.49f), kFloor, BusPlace::Driver });
    for (const Bench& b : benches()) for (float dx : { -.215f, .215f }) all.push_back({ Vec3(b.x + dx * (dx * b.x > 0 ? .85f : 1.0f), kFloor + .56f + b.up, b.z - .02f), kFloor + b.up, BusPlace::Seat });
    for (float z : { -.34f, -1.14f, .46f, -1.94f }) all.push_back({ Vec3(z > -1 ? -.10f : .10f, kFloor + .02f, z), kFloor, BusPlace::Stands });
    return all;
}

NyPart makeBusBody() {
    NyPart p;
    p.range = 420.0f;
    SimpleMeshData& m = p.of(NySkin::Metal);
    const float dfa = kDoorFront - kDoorHalf, dfb = kDoorFront + kDoorHalf, dra = kDoorRear - kDoorHalf, drb = kDoorRear + kDoorHalf;

    // ---- sides ------------------------------------------------------------
    for (float s : { -1.0f, 1.0f }) {
        const Side side{ m, s * kWide };
        const bool kerb = s > 0;
        auto low = [&](float z0, float z1) {
            side.panel(z0, z1, kSkirt, 0.62f, kBlue, kLining);
            side.panel(z0, z1, 0.62f, 0.74f, Vec3(.60f, .46f, .05f), kLining);
            side.panel(z0, z1, 0.74f, kSill, kWhite, kLining);
        };
        if (kerb) { low(-kHalf + .10f, dra); low(drb, dfa); low(dfb, kHalf - .10f); }
        else low(-kHalf + .10f, kHalf - .10f);
        side.panel(-kHalf + .10f, kHalf - .10f, kHead, kCant, kWhite, kLining);
        // Posts between the windows: a wide pane, a narrow post, no post in a door.
        const float w = 1.42f;
        for (float z = -kHalf + .10f; z < kHalf - .3f; z += w) {
            const float a = z, b = z + (z < -kHalf + .2f ? 0.95f : 0.09f);
            if (kerb && ((b > dra - .02f && a < drb + .02f) || (b > dfa - .02f && a < dfb + .02f))) continue;
            side.panel(a, b, kSill, kHead, z < -kHalf + .2f ? kWhite : kDark, kLining);
        }
        if (kerb) for (float z : { dra - .05f, drb, dfa - .05f, dfb }) side.panel(z, z + .05f, kSkirt, kHead, kDark, kDark);
        for (float z : { kFrontAxle, kRearAxle }) wheelArch(m, s, z);
    }

    // ---- roof, floor, ends -------------------------------------------------
    // The roof in three facets, so the light breaks along it.
    const float z0 = -kHalf + .06f, z1 = kHalf - .06f;
    bothWays(m, Vec3(0, 1, 0), Vec3(-1.02f, kHigh - .06f, z0), Vec3(1.02f, kHigh - .06f, z0), Vec3(1.02f, kHigh - .06f, z1), Vec3(-1.02f, kHigh - .06f, z1), kWhite, kLining);
    for (float s : { -1.0f, 1.0f })
        bothWays(m, normalize(Vec3(s, 1.1f, 0)), Vec3(s * kWide, kCant, z0), Vec3(s * 1.02f, kHigh - .06f, z0), Vec3(s * 1.02f, kHigh - .06f, z1), Vec3(s * kWide, kCant, z1), kWhite, kLining);
    box(m, Vec3(0, kHigh + .06f, -3.9f), Vec3(.86f, .13f, 1.35f), Vec3(.5f, .52f, .53f));       // air conditioning
    box(m, Vec3(0, kHigh + .03f, 1.6f), Vec3(.42f, .09f, .42f), Vec3(.5f, .52f, .53f));         // roof hatch
    box(m, Vec3(0, kHigh + .03f, 0.0f - 1.2f), Vec3(.42f, .09f, .42f), Vec3(.5f, .52f, .53f));
    box(m, Vec3(0, kFloor - .06f, 0), Vec3(kWide - .06f, .06f, kHalf - .10f), Vec3(.10f, .105f, .11f));
    box(m, Vec3(0, kFloor + .02f, -4.75f), Vec3(kWide - .07f, .20f, 1.12f), Vec3(.10f, .105f, .11f));      // raised back
    box(m, Vec3(0, .27f, -4.3f), Vec3(.95f, .13f, 1.3f), kDark);                                    // engine and sump
    box(m, Vec3(0, .30f, .4f), Vec3(.40f, .08f, 2.4f), kDark);
    auto end = [&](float z, float s, bool front) {
        const Vec3 n(0, 0, s);
        auto sheet = [&](float y0, float y1, float w0, float w1, const Vec3& c) {
            bothWays(m, n, Vec3(-w0, y0, z), Vec3(w0, y0, z), Vec3(w1, y1, z), Vec3(-w1, y1, z), c, kLining);
        };
        sheet(.30f, .62f, kWide, kWide, kBlue);
        sheet(.62f, front ? 1.12f : 1.75f, kWide, kWide, kWhite);
        if (!front) for (int i = 0; i < 7; ++i) box(m, Vec3(0, .82f + .11f * (float)i, z + s * .012f), Vec3(.80f, .022f, .012f), kDark);
        const float sill = front ? 1.12f : 1.75f, head = front ? 2.46f : 2.42f;
        for (float w : { -1.0f, 1.0f })
            bothWays(m, n, Vec3(w * kWide, sill, z), Vec3(w * (kWide - .11f), sill, z), Vec3(w * (kWide - .11f), head, z), Vec3(w * kWide, head, z), kDark, kDark);
        if (front) box(m, Vec3(0, .5f * (sill + head), z - .01f), Vec3(.025f, .5f * (head - sill), .02f), kDark);
        sheet(head, kCant, kWide, kWide, front ? kDark : kWhite);
        sheet(kCant, kHigh - .06f, kWide, 1.02f, front ? kDark : kWhite);
        box(m, Vec3(0, .40f, z + s * .06f), Vec3(kWide - .02f, .11f, .08f), kDark);              // bumper
        // The corner between end and side.
        for (float w : { -1.0f, 1.0f })
            bothWays(m, normalize(Vec3(w, 0, s)), Vec3(w * kWide, .28f, z - s * .10f), Vec3(w * (kWide - .001f), .28f, z),
                     Vec3(w * (kWide - .001f), kCant, z), Vec3(w * kWide, kCant, z - s * .10f), kWhite, kLining);
    };
    end(kHalf, 1.0f, true);
    end(-kHalf, -1.0f, false);
    // Mirrors, wipers, a rack for bicycles on the front.
    for (float s : { -1.0f, 1.0f }) {
        beam(m, Vec3(s * 1.22f, 2.62f, kHalf), Vec3(s * 1.52f, 2.50f, kHalf + .30f), .018f, kDark);
        box(m, Vec3(s * 1.53f, 2.22f, kHalf + .32f), Vec3(.105f, .24f, .05f), kDark);
        beam(m, Vec3(s * .25f, 1.16f, kHalf + .03f), Vec3(s * .85f, 1.95f, kHalf + .03f), .010f, kDark);
        beam(m, Vec3(s * .55f, .50f, kHalf + .08f), Vec3(s * .55f, .50f, kHalf + .72f), .018f, kSteel);
    }
    for (float z : { .34f, .70f }) beam(m, Vec3(-.80f, .50f, kHalf + z), Vec3(.80f, .50f, kHalf + z), .018f, kSteel);

    // ---- inside ------------------------------------------------------------
    SimpleMeshData& seats = p.of(NySkin::Plaster);
    for (const Bench& b : benches()) {
        const size_t at = seats.verts.size();
        seatPair(seats, b.x, b.z, 1.0f);
        for (size_t i = at; i < seats.verts.size(); ++i) seats.verts[i].pos.y += b.up;
    }
    // Boxes over the wheels.
    for (float s : { -1.0f, 1.0f }) for (float z : { kFrontAxle, kRearAxle })
        box(m, Vec3(s * 1.0f, kFloor + .28f, z), Vec3(.22f, .28f, .56f), kGrey);
    // The driver: a seat, a wheel, a dash, a partition, the farebox.
    box(seats, Vec3(-.68f, kFloor + .52f, 4.55f), Vec3(.24f, .06f, .24f), kDark);
    block(seats, Vec3(-.68f, kFloor + .92f, 4.30f), Vec3(.24f, 0, 0), Vec3(0, .38f, -.05f), Vec3(0, .005f, .05f), kDark);
    box(m, Vec3(-.68f, kFloor + .25f, 4.55f), Vec3(.10f, .22f, .10f), kDark);
    box(m, Vec3(-.45f, kFloor + .50f, 5.52f), Vec3(.70f, .30f, .32f), kDark);
    rod(m, Vec3(-.68f, kFloor + .85f, 5.15f), Vec3(-.68f, kFloor + .87f, 5.12f), .24f, .24f, kDark, 14);
    box(m, Vec3(-.68f, kFloor + .75f, 4.12f), Vec3(.52f, .75f, .02f), kGrey);
    box(m, Vec3(.12f, kFloor + .52f, 5.0f), Vec3(.13f, .52f, .15f), kSteel);
    // Poles and rails. Yellow, so they are found.
    for (float x : { -.42f, .42f }) {
        beam(m, Vec3(x, 2.36f, -5.4f), Vec3(x, 2.36f, 4.0f), .017f, kRail);
        for (float z : { -3.0f, -1.1f, .85f, 2.9f }) beam(m, Vec3(x, kFloor + .02f, z), Vec3(x, 2.95f, z), .017f, kRail);
        for (float z = -5.0f; z < 3.9f; z += .8f) {
            beam(m, Vec3(x, 2.35f, z), Vec3(x, 2.16f, z), .008f, kDark);
            box(m, Vec3(x, 2.12f, z), Vec3(.012f, .045f, .055f), kDark);
        }
    }
    for (float z : { dra - .10f, drb + .10f, dfa - .10f }) beam(m, Vec3(1.02f, kFloor, z), Vec3(1.02f, 2.4f, z), .017f, kRail);
    // Two strips of light along the ceiling, and what the windows show of them.
    for (float x : { -.62f, .62f })
        facing(p.glow, Vec3(0, -1, 0), Vec3(x - .05f, 2.985f, -5.5f), Vec3(x + .05f, 2.985f, -5.5f), Vec3(x + .05f, 2.985f, 4.6f), Vec3(x - .05f, 2.985f, 4.6f), Vec3(.85f, .92f, 1.0f));
    // Advertisement boards over the windows and one on the outside, blank bands of colour.
    for (int i = 0; i < 9; ++i) {
        const float z = -5.0f + 1.1f * (float)i;
        const Vec3 tint = i % 3 == 0 ? Vec3(.55f, .20f, .10f) : i % 3 == 1 ? Vec3(.10f, .35f, .30f) : Vec3(.50f, .42f, .12f);
        for (float s : { -1.0f, 1.0f })
            facing(seats, Vec3(-s, -.3f, 0), Vec3(s * (kWide - .075f), 2.47f, z), Vec3(s * (kWide - .075f), 2.47f, z + 1.0f),
                   Vec3(s * (kWide - .085f), 2.78f, z + 1.0f), Vec3(s * (kWide - .085f), 2.78f, z), tint);
    }
    facing(seats, Vec3(-1, 0, 0), Vec3(-kWide - .012f, .80f, -1.9f), Vec3(-kWide - .012f, .80f, 2.4f), Vec3(-kWide - .012f, 1.13f, 2.4f), Vec3(-kWide - .012f, 1.13f, -1.9f), Vec3(.60f, .16f, .10f));
    return p;
}

NyPart makeBusWheel() {
    NyPart p;
    p.range = 260.0f;
    SimpleMeshData& m = p.of(NySkin::Metal);
    auto turned = [&](std::vector<Ring> profile, const Vec3& col, int sides) {
        // Turned about y, then laid on its side: y becomes x.
        const size_t from = m.verts.size();
        lathe(m, Vec3(), profile, col, sides);
        for (size_t i = from; i < m.verts.size(); ++i) {
            SimpleVertex& v = m.verts[i];
            v.pos = Vec3(v.pos.y, -v.pos.x, v.pos.z);
            v.nrm = Vec3(v.nrm.y, -v.nrm.x, v.nrm.z);
        }
    };
    turned({ { .30f, -.14f }, { .46f, -.14f }, { .48f, -.11f }, { .48f, .11f }, { .46f, .14f }, { .30f, .14f }, { .28f, .10f } }, kRubber, 22);
    turned({ { 0, -.12f }, { .29f, -.12f } }, kDark, 14);
    turned({ { .29f, .10f }, { .24f, .06f }, { .12f, .06f }, { .11f, .12f }, { .0f, .13f } }, kSteel, 16);
    for (int i = 0; i < 8; ++i) {
        const float a = TWO_PI * (float)i / 8.0f;
        rod(m, Vec3(.06f, std::sin(a) * .185f, std::cos(a) * .185f), Vec3(.085f, std::sin(a) * .185f, std::cos(a) * .185f), .018f, .018f, kGrey, 6);
    }
    return p;
}

NyPart makeBusLeaf() {
    NyPart p;
    p.range = 200.0f;
    SimpleMeshData& m = p.of(NySkin::Metal);
    const float w = kDoorHalf - .01f, y0 = kSkirt + .04f, y1 = kHead - .02f;
    auto bar = [&](float ya, float yb, float za, float zb) { box(m, Vec3(0, .5f * (ya + yb), .5f * (za + zb)), Vec3(.02f, .5f * (yb - ya), .5f * (zb - za)), kDark); };
    bar(y0, y0 + .28f, 0, w);
    bar(y1 - .08f, y1, 0, w);
    bar(y0 + .28f, y1 - .08f, 0, .06f);
    bar(y0 + .28f, y1 - .08f, w - .06f, w);
    beam(m, Vec3(-.06f, 1.0f, .07f), Vec3(-.06f, 1.0f, w - .07f), .013f, kRail);
    return p;
}

NyPart makeBusSign(const std::string& route, const std::string& to) {
    NyPart p;
    p.range = 160.0f;
    text(p.glow, Vec3(0, 2.66f, kHalf + .01f), Vec3(-1, 0, 0), Vec3(0, 0, 1), .034f, route + " " + to);
    text(p.glow, Vec3(0, 2.62f, -kHalf - .01f), Vec3(1, 0, 0), Vec3(0, 0, -1), .045f, route);
    SimpleMeshData& m = p.of(NySkin::Metal);
    box(m, Vec3(0, 2.62f, -kHalf - .004f), Vec3(.36f, .14f, .006f), kDark);
    // On the kerb side, between the doors, above the windows.
    box(m, Vec3(kWide + .004f, 2.62f, 2.7f), Vec3(.006f, .11f, .62f), kDark);
    text(p.glow, Vec3(kWide + .012f, 2.62f, 2.7f), Vec3(0, 0, 1), Vec3(1, 0, 0), .028f, route);
    return p;
}

NyPart makeBusLights(bool braking) {
    NyPart p;
    p.range = 420.0f;
    auto lamp = [&](const Vec3& c, float w, float h, float s, const Vec3& col) {
        facing(p.glow, Vec3(0, 0, s), c + Vec3(-w, -h, 0), c + Vec3(w, -h, 0), c + Vec3(w, h, 0), c + Vec3(-w, h, 0), col);
    };
    for (float s : { -1.0f, 1.0f }) {
        if (braking) {
            lamp(Vec3(s * 1.06f, 1.28f, -kHalf - .02f), .10f, .16f, -1, Vec3(1.0f, .03f, .02f));
            continue;
        }
        lamp(Vec3(s * .98f, .80f, kHalf + .02f), .15f, .10f, 1, Vec3(1.0f, .95f, .84f));
        lamp(Vec3(s * 1.06f, .92f, -kHalf - .02f), .10f, .10f, -1, Vec3(.55f, .015f, .01f));
        lamp(Vec3(s * 1.0f, 2.96f, kHalf + .005f), .06f, .025f, 1, Vec3(1.0f, .45f, .05f));
    }
    return p;
}

} // namespace pm
