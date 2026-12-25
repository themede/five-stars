// The mover itself, and what closes a street: barriers, cones, signs, flags on a line.
#include "NyEventThings.h"
#include "NyHarbourKit.h"

namespace pm {
using namespace nykit;

Mat4 eventSpan(const Vec3& a, const Vec3& b, float thick) {
    const Vec3 d = b - a;
    const float l = std::max(length(d), 1e-3f);
    const Vec3 f = d * (1.0f / l);
    const Vec3 r = normalizeSafe(cross(std::fabs(f.y) > .95f ? Vec3(0, 0, 1) : kUp, f), Vec3(1, 0, 0)), u = cross(f, r);
    Mat4 m;
    const Vec3 row[4] = { r * thick, u * thick, d * (l > 1e-3f ? 1.0f : 0.0f), a };
    for (int i = 0; i < 4; ++i) { m.m[i][0] = row[i].x; m.m[i][1] = row[i].y; m.m[i][2] = row[i].z; }
    return m;
}

NyEventThings::NyEventThings() {
    models.resize(kEventThings);
    nyevent::buildStreet(models);
    nyevent::buildParade(models);
    nyevent::buildFair(models);
    nyevent::buildWorks(models);
    nyevent::buildSky(models);
}

namespace nyevent {
namespace {
const Vec3 kWood(.40f, .28f, .16f), kOrange(.62f, .20f, .03f), kWhite(.68f, .68f, .65f), kSteel(.24f, .25f, .27f), kRope(.46f, .38f, .26f);

void barrier(NyPart& p) {
    SimpleMeshData& w = p.of(NySkin::Wood);
    // Two trestles and a plank across, with the slanted bars everybody walks round.
    for (float x : { -.95f, .95f })
        for (float z : { -1.0f, 1.0f }) beam(w, Vec3(x, 0, z * .32f), Vec3(x, .98f, z * .03f), .028f, kWood);
    block(w, Vec3(0, .93f, 0), Vec3(1.2f, 0, 0), Vec3(0, .10f, 0), Vec3(0, 0, .022f), kWhite);
    SimpleMeshData& s = p.of(NySkin::Plaster);
    for (int i = 0; i < 7; ++i)
        for (float z : { -1.0f, 1.0f }) {
            const float x = -1.10f + .34f * (float)i;
            facing(s, Vec3(0, 0, z), Vec3(x, .832f, z * .027f), Vec3(x + .14f, .832f, z * .027f), Vec3(x + .24f, 1.028f, z * .027f), Vec3(x + .10f, 1.028f, z * .027f), kOrange);
        }
    box(p.glow, Vec3(1.02f, 1.09f, 0), Vec3(.05f, .06f, .03f), Vec3(1.0f, .50f, .10f));
}

void cone(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    box(m, Vec3(0, .02f, 0), Vec3(.19f, .02f, .19f), Vec3(.05f, .05f, .055f));
    lathe(m, Vec3(), { { .145f, .04f }, { .105f, .28f } }, kOrange, 12);
    lathe(m, Vec3(), { { .105f, .28f }, { .075f, .46f } }, kWhite, 12);
    lathe(m, Vec3(), { { .075f, .46f }, { .035f, .70f }, { .028f, .72f }, { 0, .721f } }, kOrange, 12);
}

void closedSign(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Metal);
    for (float x : { -.40f, .40f }) {
        beam(m, Vec3(x, 0, .28f), Vec3(x, 1.18f, 0), .02f, kSteel);
        beam(m, Vec3(x, 0, -.28f), Vec3(x, 1.18f, 0), .02f, kSteel);
    }
    SimpleMeshData& s = p.of(NySkin::Plaster);
    // The board hangs across the front legs, leaning back with them.
    const Vec3 up = normalize(Vec3(0, 1.18f, -.28f)), out = normalize(Vec3(0, .28f, 1.18f));
    const Vec3 c = Vec3(0, .74f, .105f) + out * .035f;
    block(s, c, Vec3(.52f, 0, 0), up * .36f, out * .012f, kOrange);
    NyPart words;
    text(words.of(NySkin::Plaster), Vec3(0, .03f, .016f), Vec3(0, 0, 1), .20f, "ROAD", Vec3(.05f, .05f, .05f));
    text(words.of(NySkin::Plaster), Vec3(0, -.25f, .016f), Vec3(0, 0, 1), .16f, "CLOSED", Vec3(.05f, .05f, .05f));
    Mat4 lean;
    const Vec3 row[4] = { Vec3(1, 0, 0), up, out, c };
    for (int i = 0; i < 4; ++i) { lean.m[i][0] = row[i].x; lean.m[i][1] = row[i].y; lean.m[i][2] = row[i].z; }
    append(p, words, lean);
}

void bunting(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    auto at = [](float x) { return Vec3(x, -.9f * (1.0f - sq(x / 7.0f)), 0); };
    const int n = 28;
    for (int i = 0; i < n; ++i) {
        const float x = -7.0f + 14.0f * (float)i / (float)n, e = x + 14.0f / (float)n;
        beam(m, at(x), at(e), .008f, kRope);
        const Vec3 a = at(x + .06f), b = at(e - .06f), c = (a + b) * .5f - kUp * .42f + Vec3(0, 0, i % 2 ? .05f : -.04f);
        for (float s : { -1.0f, 1.0f }) tri(m, Vec3(0, 0, s), a, b, c, kGay[(i * 3) % 8]);
    }
}

// A cloth in five panels, its lower edge blown forward, and WELCOME on it both ways.
void streamer(NyPart& p) {
    SimpleMeshData& m = p.of(NySkin::Plaster);
    beam(m, Vec3(-4.6f, 0, 0), Vec3(4.6f, 0, 0), .02f, kRope);
    for (int i = 0; i < 6; ++i) {
        const float x0 = -4.5f + 1.5f * (float)i, x1 = x0 + 1.5f;
        cloth(m, Vec3(x0, 0, 0), Vec3(x1, 0, 0), Vec3(x1, -1.15f, .0f), Vec3(x0, -1.15f, .0f), i % 2 ? Vec3(.07f, .22f, .42f) : Vec3(.08f, .25f, .46f));
    }
    for (float s : { -1.0f, 1.0f }) text(m, Vec3(0, -.92f, .012f * s), Vec3(0, 0, s), .72f, "TODAY", kGay[1]);
    for (float x : { -3.9f, 3.9f }) for (float s : { -1.0f, 1.0f }) ball(m, Vec3(x, -.55f, .03f * s), Vec3(.26f, .26f, .02f), kGay[0], 4, 8);
}
}

void buildStreet(std::vector<NyModel>& all) {
    barrier(slot(all, EventThing::Barrier, 170));
    cone(slot(all, EventThing::Cone, 120));
    closedSign(slot(all, EventThing::ClosedSign, 150));
    NyPart& r = slot(all, EventThing::Rope, 160);
    rod(r.of(NySkin::Wood), Vec3(), Vec3(0, 0, 1), .5f, .5f, kRope, 5);
    bunting(slot(all, EventThing::Bunting, 220));
    streamer(slot(all, EventThing::Streamer, 260));
}
}
} // namespace pm
