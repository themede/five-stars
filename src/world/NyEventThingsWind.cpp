#include "NyEventThingsWind.h"
#include "NyEventThings.h"
#include "NyHarbourKit.h"

namespace pm {
using namespace nykit;
using nyevent::cloth;

namespace {
constexpr int   kStrips = 6;
constexpr float kFlagLong = 2.3f, kFlagHigh = 1.35f;
constexpr float kStep = 1.0f / 30.0f;
struct Stuff { float moves, drag, hop, flat; };       // the wind it lies still in; how it takes the wind; how readily it jumps; how thick it lies
const Stuff kStuff[5] = { { 4.2f, 1.5f, .75f, .008f }, { 3.4f, 1.1f, .35f, .045f }, { 2.6f, 2.0f, .85f, .010f }, { 2.9f, 1.9f, .8f, .010f }, { 2.0f, 2.6f, 1.0f, .09f } };

double turns(double x) { return x - std::floor(x); }
float wave(double seconds, double hz, double phase = 0) { return std::sin(TWO_PI * (float)turns(seconds * hz + phase)); }
// Rows as given; edges stay where they are told, so neighbours meet.
Mat4 sheetAt(const Vec3& x, const Vec3& y, const Vec3& z, const Vec3& p) {
    Mat4 m;
    const Vec3 row[4] = { x, y, z, p };
    for (int i = 0; i < 4; ++i) { m.m[i][0] = row[i].x; m.m[i][1] = row[i].y; m.m[i][2] = row[i].z; }
    return m;
}
}

WindBlown::WindBlown() {
    models.resize((size_t)Models);
    auto part = [&](int i, float range) -> NyPart& { models[(size_t)i].part.range = range; return models[(size_t)i].part; };
    {
        // A sheet of a newspaper that has been stood on: columns, a picture, creases.
        SimpleMeshData& m = part(Paper, 45).of(NySkin::Plaster);
        const Vec3 white(.56f, .54f, .48f), ink(.20f, .20f, .20f);
        auto y = [](float x, float z) { return .012f + .012f * std::sin(9 * x + 4 * z) + .010f * std::fabs(x) * 2; };
        for (int i = 0; i < 4; ++i) for (int k = 0; k < 4; ++k) {
            const float x0 = -.21f + .105f * (float)i, z0 = -.28f + .14f * (float)k, x1 = x0 + .105f, z1 = z0 + .14f;
            cloth(m, Vec3(x0, y(x0, z0), z0), Vec3(x1, y(x1, z0), z0), Vec3(x1, y(x1, z1), z1), Vec3(x0, y(x0, z1), z1), white * (.94f + .06f * (float)((i + k) & 1)));
            for (int l = 0; l < 4; ++l) {
                if (i == 1 && k == 2 && l) continue;
                const float z = z0 + .022f + .030f * (float)l, xa = x0 + .012f, xb = x1 - (l == 3 ? .045f : .010f);
                facing(m, kUp, Vec3(xa, y(xa, z) + .003f, z), Vec3(xb, y(xb, z) + .003f, z), Vec3(xb, y(xb, z) + .003f, z + .011f), Vec3(xa, y(xa, z) + .003f, z + .011f), ink * 1.6f);
            }
        }
        facing(m, kUp, Vec3(-.09f, .032f, .02f), Vec3(-.01f, .032f, .02f), Vec3(-.01f, .034f, .12f), Vec3(-.09f, .034f, .12f), ink);
    }
    {
        SimpleMeshData& m = part(PaperBall, 40).of(NySkin::Plaster);
        const size_t from = m.verts.size();
        ball(m, Vec3(), Vec3(.045f, .040f, .045f), Vec3(.55f, .54f, .50f), 4, 6);
        for (size_t i = from; i < m.verts.size(); ++i) m.verts[i].pos = m.verts[i].pos * (1 + .25f * std::sin(m.verts[i].pos.x * 190 + m.verts[i].pos.y * 140));
    }
    for (int kind = 0; kind < 2; ++kind) {
        // Plane leaves, curled, one brown and one yellow: a blade of five points on a stalk.
        SimpleMeshData& m = part(LeafA + kind, 32).of(NySkin::Plaster);
        const Vec3 col = kind ? Vec3(.46f, .30f, .05f) : Vec3(.24f, .12f, .05f);
        Vec3 rim[11];
        for (int i = 0; i < 11; ++i) { const float a = PI * .16f + (TWO_PI - PI * .32f) * (float)i / 10 + PI, r = i & 1 ? .072f : .034f; rim[i] = Vec3(r * std::sin(a), .012f + 2.2f * r * r + (kind ? .01f * std::sin(a * 2) : 0), r * std::cos(a)); }
        for (int i = 0; i < 10; ++i) for (float s : { 1.0f, -1.0f }) tri(m, kUp * s, Vec3(0, .010f, 0), rim[i], rim[i + 1], col * (s > 0 ? 1.0f : 1.25f) * (i & 1 ? 1.0f : .88f));
        rod(m, Vec3(0, .010f, 0), Vec3(.008f, .016f, -.085f), .0022f, .0015f, col * .8f, 4);
    }
    {
        // A carrier bag, half full of air.
        SimpleMeshData& m = part(Bag, 45).of(NySkin::Plaster);
        lathe(m, Vec3(0, -.13f, 0), { { .05f, 0 }, { .13f, .02f }, { .155f, .11f }, { .13f, .21f }, { .075f, .27f }, { .085f, .30f } }, Vec3(.60f, .60f, .58f), 9);
        for (SimpleVertex& v : m.verts) v.pos = v.pos * (1 + .14f * std::sin(v.pos.x * 31 + v.pos.y * 23 + 1));
        for (float s : { -1.0f, 1.0f }) { const Vec3 a(s * .075f, .16f, -.03f), b(s * .075f, .16f, .03f), c(s * .085f, .26f, 0); cloth(m, a, lerp(a, c, .97f), c, b, Vec3(.60f, .60f, .58f)); }
        nyevent::cloth(m, Vec3(-.06f, -.03f, .158f), Vec3(.06f, -.03f, .158f), Vec3(.06f, .03f, .158f), Vec3(-.06f, .03f, .158f), Vec3(.12f, .36f, .22f));
    }
    {
        SimpleMeshData& m = part(Grate, 70).of(NySkin::Metal);
        const Vec3 iron(.085f, .085f, .09f);
        lathe(m, Vec3(), { { .46f, .004f }, { .46f, .016f }, { .40f, .018f }, { .39f, .006f }, { 0, .006f } }, iron * .5f, 20);
        for (int i = -3; i <= 3; ++i) { const float x = .11f * (float)i, z = std::sqrt(std::max(.0f, sq(.39f) - x * x)); box(m, Vec3(x, .011f, 0), Vec3(.030f, .007f, z), iron); }
    }
    {
        NyPart& p = part(Pole, 170);
        SimpleMeshData& m = p.of(NySkin::Metal);
        lathe(p.of(NySkin::Stone), Vec3(), { { .34f, 0 }, { .34f, .16f }, { .26f, .20f }, { .26f, .42f }, { .18f, .48f }, { 0, .48f } }, Vec3(.36f, .34f, .31f), 12);
        rod(m, Vec3(0, .4f, 0), Vec3(0, 1, 0) * 7.4f, .055f, .035f, Vec3(.46f, .47f, .49f), 10);
        ball(m, Vec3(0, 7.46f, 0), Vec3(.085f, .085f, .085f), Vec3(.58f, .42f, .10f), 6, 10);
        rod(m, Vec3(.06f, 1.0f, .02f), Vec3(.045f, 7.3f, .02f), .006f, .006f, Vec3(.5f, .5f, .48f), 4);
    }
    for (int i = 0; i < kStrips; ++i) {
        // The town's flag: blue over white over orange, four towers on the white. Down from
        // y = 0 to -1, one strip of six from z = 0 to 1, both to be scaled.
        SimpleMeshData& m = part(Flag0 + i, 170).of(NySkin::Plaster);
        const Vec3 band[3] = { Vec3(.05f, .16f, .38f), Vec3(.62f, .62f, .59f), Vec3(.60f, .24f, .04f) };
        for (int k = 0; k < 3; ++k) cloth(m, Vec3(0, -(float)k / 3, 0), Vec3(0, -(float)k / 3, 1), Vec3(0, -(float)(k + 1) / 3, 1), Vec3(0, -(float)(k + 1) / 3, 0), band[k]);
        if (i == 2 || i == 3)
            // Four towers of unequal height, two on each of the middle strips.
            for (float s : { -1.0f, 1.0f })
                for (int k = 0; k < 2; ++k) {
                    const float z = i == 2 ? (k ? .70f : .30f) : (k ? .52f : .08f), top = i == 2 ? (k ? -.39f : -.47f) : (k ? -.45f : -.42f);
                    facing(m, Vec3(s, 0, 0), Vec3(s * .006f, top, z), Vec3(s * .006f, top, z + .24f), Vec3(s * .006f, -.61f, z + .24f), Vec3(s * .006f, -.61f, z), band[0]);
                }
    }
    {
        SimpleMeshData& m = part(LinePost, 70).of(NySkin::Wood);
        rod(m, Vec3(), Vec3(0, 1.95f, 0), .035f, .030f, Vec3(.30f, .22f, .15f), 7);
        box(m, Vec3(0, .02f, 0), Vec3(.16f, .02f, .16f), Vec3(.22f, .22f, .22f));
        rod(part(Line, 60).of(NySkin::Plaster), Vec3(), Vec3(0, 0, 1), .5f, .5f, Vec3(.48f, .47f, .43f), 4);
    }
    // Four things on the line, each in two halves: x across, y down from 0 to -1.
    const Vec3 dye[4] = { Vec3(.62f, .61f, .57f), Vec3(.42f, .12f, .12f), Vec3(.10f, .24f, .42f), Vec3(.10f, .11f, .16f) };
    for (int i = 0; i < 4; ++i)
        for (int half = 0; half < 2; ++half) {
            SimpleMeshData& m = part(Cloth0 + 2 * i + half, 60).of(NySkin::Plaster);
            auto flat = [&](float x0, float x1, float X0, float X1, float y0, float y1, const Vec3& c) { cloth(m, Vec3(x0, y0, 0), Vec3(x1, y0, 0), Vec3(X1, y1, 0), Vec3(X0, y1, 0), c); };
            switch (i) {
            case 0: flat(-.5f, .5f, -.5f, .5f, 0, -1, dye[0]); if (half) flat(-.5f, .5f, -.5f, .5f, -.86f, -.93f, Vec3(.20f, .32f, .46f)); break;                  // a sheet with a hem
            case 1:                                                                                                                                                 // a shirt by its tail, arms down
                flat(-.32f, .32f, -.32f, .32f, 0, -1, dye[1]);
                if (half) for (float s : { -1.0f, 1.0f }) flat(s * .32f, s * .50f, s * .34f, s * .56f, -.45f, -1, dye[1] * .9f);
                break;
            case 2: for (int k = 0; k < 5; ++k) flat(-.5f, .5f, -.5f, .5f, -.2f * (float)k, -.2f * (float)(k + 1), k & 1 ? dye[2] : dye[0]); break;                    // a striped towel
            default: for (float s : { -1.0f, 1.0f }) if (half) flat(s * .06f, s * .40f, s * .10f, s * .36f, 0, -1, dye[3]); else flat(std::min(0.0f, s * .42f), std::max(0.0f, s * .42f), std::min(s * .06f, s * .40f), std::max(s * .06f, s * .40f), 0, -1, dye[3]); break;     // trousers
            }
        }
}

float WindBlown::floor(const Vec3& p) const {
    float y;
    if (m_tops->below(p.x, p.z, p.y + .12f, y)) return m_tops->noGround(p.x, p.z, p.y) ? y : std::max(y, 0.0f);
    return m_tops->noGround(p.x, p.z, p.y) ? -1e9f : 0.0f;
}

void WindBlown::init(const NewYork& city, const StandTops& tops, uint32_t seed) {
    m_tops = &tops; m_city = &city; m_rng = seed | 1u;
    m_grates.clear(); m_masts.clear(); m_washing.clear(); m_scraps.clear();
    m_then = -1; m_left = 0;
    auto open = [&](const Vec3& p, float r, float high) {
        for (int i = 0; i <= 6; ++i) {
            const Vec3 q = p + (i ? heading(TWO_PI * (float)i / 6) * r : Vec3());
            if (std::fabs(floor(q) - p.y) > .03f) return false;
            for (float y = .1f; y < high; y += .3f) if (solid(q + kUp * y)) return false;
        }
        return true;
    };
    uint32_t rng = seed * 31u + 7u;
    // Grates between the lanes of the avenues, a little off the crossings.
    for (float x : { -600.0f, -330.0f, -60.0f, 200.0f, 430.0f, 2160.0f, 2372.0f, 2540.0f })
        for (int k = 0; k < 24; ++k) {
            const bool kings = x > 1000;
            const Vec3 p(x + pick(rng, -1.0f, 1.0f) * 3.4f, 0, kings ? -700.0f + 62.0f * (float)k + pick(rng, 14, 40) : -960.0f + 80.0f * (float)k + pick(rng, 16, 60));
            if (rnd(rng) < (kings ? .82f : .55f) || !open(p, .6f, 1.5f)) continue;
            m_grates.push_back(p);
        }
    for (const Vec3& p : { Vec3(-128, 0, 430), Vec3(-290, 0, 684), Vec3(-300, 0, 430), Vec3(2262, 0, 226), Vec3(2262, 0, 200), Vec3(760, 0, -120), Vec3(760, 0, 280), Vec3(2110, 0, -700), Vec3(2420, 0, -700) })
        for (float d = 0; d < 8; d += 1) {
            const Vec3 q = p + heading(d * 2.4f) * d;
            if (!open(q, .5f, 8.5f)) continue;
            m_masts.push_back({ q, 7.2f });
            break;
        }
    // Roofs low enough to be seen from a window, with nothing on them.
    for (const NyBlock* b : city.allBlocks()) {
        if (b->zone != NyZone::Tenement && b->zone != NyZone::Brownstone && b->zone != NyZone::Frame && b->zone != NyZone::Flats) continue;
        for (const NyBox& x : b->boxes) {
            const float top = x.center.y + x.half.y;
            if (!x.solid || x.half.x < 3 || x.half.z < 3 || top < 5 || top > 24 || rnd(rng) > .10f) continue;
            const float yaw = x.half.x > x.half.z ? HALF_PI : 0.0f, len = std::min(2.6f, std::max(x.half.x, x.half.z) - 1.4f);
            const Vec3 d = heading(yaw), r = cross(kUp, d), c(x.center.x + pick(rng, -.5f, .5f), top, x.center.z + pick(rng, -.5f, .5f));
            bool ok = true;
            for (float k = -len; ok && k <= len; k += .6f) for (float o : { -.8f, 0.0f, .8f }) { const Vec3 q = c + d * k + r * o; ok = ok && std::fabs(floor(q) - top) < .03f && !solid(q + kUp * .4f) && !solid(q + kUp * 1.2f) && !solid(q + kUp * 1.9f); }
            if (ok) m_washing.push_back({ c - d * len + kUp * 1.92f, c + d * len + kUp * 1.92f, rng });
        }
    }
}

// Two trains of gusts, one long and one short, riding down the wind.
Vec3 WindBlown::at(const Vec3& p, double seconds) const {
    const float v = lengthXZ(m_wind);
    if (v < .05f) return Vec3();
    const Vec3 d = m_wind * (1 / v), r = cross(kUp, d);
    const double along = dot(p, d), run = std::max(v, 1.0f) * seconds;
    const float big = wave(1, (along - run) / 46.0, dot(p, r) / 90.0), quick = wave(1, (along - run * 1.2) / 13.0, dot(p, r) / 21.0);
    const float g = 1 + .45f * big + .28f * quick * (.6f + .4f * big);
    return m_wind * g + r * (v * .22f * wave(1, (along - run) / 17.0, .3));
}

void WindBlown::wake(const Vec3& pos, const Vec3& vel, float radius) { if (m_wakes.size() < 48 && lengthSq(vel) > 6.0f) m_wakes.push_back({ pos, vel, radius }); }

void WindBlown::drop(Scrap& s, const Vec3& eye, bool anywhere) {
    // Comes in with the wind, from where one has been looking least; at the start it is everywhere.
    const float v = lengthXZ(m_wind);
    for (int i = 0; i < 6; ++i) {
        const float r = reach * (anywhere ? std::sqrt(rnd(s.rng)) : pick(s.rng, .86f, .98f)), up = std::atan2(-m_wind.x, -m_wind.z);
        const Vec3 p = Vec3(eye.x, eye.y - 1.0f, eye.z) + heading(anywhere || v < 1 ? pick(s.rng, 0, TWO_PI) : up + pick(s.rng, -1.4f, 1.4f)) * r;
        const float y = floor(p);
        if (y < -50 || std::fabs(y - p.y) > 3.0f || solid(Vec3(p.x, y + .1f, p.z)) || m_city->decks().ceiling(p.x, p.z, y) < y + .4f) continue;
        const float pickKind = rnd(s.rng);
        s.kind = pickKind < .16f ? 0 : pickKind < .30f ? 1 : pickKind < .62f ? 2 : pickKind < .92f ? 3 : 4;
        s.pos = s.was = Vec3(p.x, y + kStuff[s.kind].flat, p.z);
        s.vel = Vec3(); s.rests = true; s.pitch = s.roll = s.pitchWas = s.rollWas = 0; s.yaw = s.yawWas = pick(s.rng, 0, TWO_PI); s.spin = 0; s.wet = m_rain;
        return;
    }
    s.pos = s.was = Vec3(eye.x, -500, eye.z);               // nowhere to lie: tried again the next time
}

void WindBlown::step(Scrap& s, double seconds) {
    const Stuff& k = kStuff[s.kind];
    s.was = s.pos; s.yawWas = s.yaw; s.pitchWas = s.pitch; s.rollWas = s.roll;
    s.wet = clampf(s.wet + (m_rain > .1f ? .10f * m_rain : -.02f) * kStep, 0, 1);
    Vec3 w = at(s.pos, seconds) * .58f;                    // by the ground there is less of it
    float lift = 0;
    for (const Wake& c : m_wakes) {
        // Pushed aside by the nose, drawn along by the tail.
        const Vec3 d = s.pos - c.pos;
        const float l = lengthXZ(d), r = c.radius + 1.8f;
        if (l > r || std::fabs(d.y) > 2) continue;
        const float f = 1 - l / r;
        w = w + c.vel * (.55f * f) + normalizeSafe(Vec3(d.x, 0, d.z), kUp) * (3.0f * f);
        lift = std::max(lift, f * std::min(1.0f, length(c.vel) / 9));
    }
    const float v = lengthXZ(w), heavy = 1 + 4.0f * s.wet, y = floor(s.pos), lies = y + k.flat;
    if (y < -50) { s.pos.y = -500; return; }
    if (s.rests) {
        if (v < k.moves * heavy) return;
        s.rests = false;
        if (rnd(s.rng) < k.hop * (.35f + lift)) s.vel.y = (.7f + .28f * std::min(v, 9.0f) * rnd(s.rng)) / heavy;
        s.spin = pick(s.rng, -7, 7);
    }
    const bool up = s.pos.y > lies + .02f;
    const Vec3 to = up ? w * .85f : w * (s.kind == 1 ? .55f : .30f);
    const float grip = up ? k.drag : k.drag * 1.6f;
    s.vel.x += (to.x - s.vel.x) * std::min(1.0f, grip * kStep); s.vel.z += (to.z - s.vel.z) * std::min(1.0f, grip * kStep);
    // Falls like paper: slowly, sliding from side to side; a gust under it holds it up.
    const float sink = (s.kind == 1 ? 3.0f : s.kind == 4 ? .7f : 1.1f) * heavy;
    const float rise = up ? .16f * std::max(0.0f, v - k.moves) * std::sin((float)turns(seconds * .37 + (double)(s.rng & 255u) / 255) * TWO_PI) : 0.0f;
    s.vel.y += ((rise - sink) - s.vel.y) * std::min(1.0f, 2.6f * kStep);
    if (!up && s.vel.y < 0) s.vel.y = 0;
    if (!up && rnd(s.rng) < k.hop * .9f * kStep * std::max(0.0f, v - k.moves * heavy)) s.vel.y = .6f + .22f * std::min(v, 9.0f);
    Vec3 p = s.pos + s.vel * kStep;
    if (solid(Vec3(p.x, p.y + .06f, p.z))) {
        // Along the wall, whichever way is left.
        if (!solid(Vec3(p.x, p.y + .06f, s.pos.z))) { p.z = s.pos.z; s.vel.z *= -.2f; }
        else if (!solid(Vec3(s.pos.x, p.y + .06f, p.z))) { p.x = s.pos.x; s.vel.x *= -.2f; }
        else { p = Vec3(s.pos.x, p.y, s.pos.z); s.vel.x = s.vel.z = 0; }
        if (solid(Vec3(p.x, p.y + .06f, p.z))) p = s.pos;
    }
    const float under = floor(p) + k.flat;
    if (p.y < under) { p.y = std::min(under, s.pos.y + .12f); s.vel.y = 0; }
    s.pos = p;
    if (p.y > under + .02f) {
        s.yaw += s.spin * .35f * kStep;
        s.pitch += (.9f * std::sin((float)turns(seconds * .9 + s.spin) * TWO_PI) - s.pitch) * .12f + (s.kind ? s.spin * kStep * .8f : 0);
        s.roll += (.7f * std::sin((float)turns(seconds * 1.13 + s.spin * .7) * TWO_PI) - s.roll) * .12f;
    } else {
        // On the ground it lies down flat; only a ball and a bag go on rolling.
        const bool rolls = s.kind == 1 || s.kind == 4;
        const float speed = lengthXZ(s.vel);
        if (rolls) { s.yaw += clampf(wrapPi(std::atan2(s.vel.x, s.vel.z) - s.yaw), -4 * kStep, 4 * kStep); s.pitch -= speed / k.flat * .6f * kStep; }
        else { s.pitch = wrapPi(s.pitch) * .72f; s.roll = wrapPi(s.roll) * .72f; s.yaw += s.spin * .12f * kStep; }
        if (v < k.moves * heavy * .72f && speed < .5f) { s.rests = true; s.vel = Vec3(); if (!rolls) s.pitch = s.roll = 0; }
    }
}

void WindBlown::flags(double seconds, const Vec3& eye) {
    for (size_t i = 0; i < m_masts.size(); ++i) {
        const Mast& m = m_masts[i];
        if (lengthXZ(m.at - eye) > 175) continue;
        models[Pole].at.push_back(pose(m.at, 0));
        const Vec3 w = at(m.at + kUp * m.high, seconds);
        const float v = std::max(lengthXZ(w), .01f), wet = 1 + .8f * m_rain, full = saturate((v / wet - .8f) / 6.5f), len = kFlagLong / kStrips;
        const float yaw = std::atan2(w.x, w.z);
        Vec3 edge = m.at + kUp * m.high + heading(yaw) * .05f;
        for (int k = 0; k < kStrips; ++k) {
            // A wave that runs out along the cloth and grows; how much it hangs is what the wind leaves over.
            const float out = ((float)k + .5f) / kStrips, a = (.16f + .55f * out) * (1.15f - .5f * full) * wave(1, .32 * k - seconds * (.5 + .16 * std::min(v, 12.0f)), .37 * (double)i);
            const float down = (1 - full) * 1.18f * (1 - .25f * out) + .10f;
            const Vec3 dir = heading(yaw + a) * std::cos(down) - kUp * std::sin(down), next = edge + dir * len;
            const Vec3 n = normalizeSafe(cross(kUp, heading(yaw + a)), Vec3(1, 0, 0));
            models[(size_t)(Flag0 + k)].at.push_back(sheetAt(n, kUp * kFlagHigh, next - edge, edge));
            edge = next;
        }
    }
}

void WindBlown::clothes(double seconds, const Vec3& eye) {
    for (const Washing& l : m_washing) {
        if (lengthSq(lerp(l.a, l.b, .5f) - eye) > sq(68.0f)) continue;
        const Vec3 d = l.b - l.a, dir = normalize(d), n = cross(kUp, dir);
        for (const Vec3& e : { l.a, l.b }) models[LinePost].at.push_back(pose(e - kUp * 1.92f, 0));
        auto on = [&](float t) { return lerp(l.a, l.b, t) - kUp * (.16f * 4 * t * (1 - t)); };
        for (int i = 0; i < 6; ++i) models[Line].at.push_back(eventSpan(on((float)i / 6), on((float)(i + 1) / 6), .010f));
        if (m_rain > .25f) continue;                        // somebody has taken it in
        uint32_t rng = l.seed | 1u;
        float at_ = .35f;
        const float whole = length(d);
        for (int i = 0; i < 9; ++i) {
            const int what = dice(rng, 4);
            const float wide = what == 0 ? 1.5f : what == 1 ? .75f : what == 2 ? .60f : .52f, high = what == 0 ? .62f : what == 3 ? .48f : .36f;      // of one half
            if (at_ + wide > whole - .3f) break;
            const float t0 = at_ / whole, t1 = (at_ + wide) / whole;
            const Vec3 a = on(t0), b = on(t1), across = b - a, mid = (a + b) * .5f;
            at_ += wide + pick(rng, .08f, .30f);
            // Blown out by the wind across the line, swinging a little after it; the lower half more.
            const float push = dot(at(mid, seconds), n), own = (float)i * .37f + (float)(l.seed & 63u) * .1f;
            const float lean = clampf(std::atan(push * std::fabs(push) * .035f + push * .05f), -1.25f, 1.25f) + .07f * wave(seconds, .62, own) * std::min(1.5f, std::fabs(push) + .3f);
            const float lower = clampf(lean * 1.25f + .16f * wave(seconds, 1.15, own + .2) * std::min(1.4f, std::fabs(push) * .4f + .1f), -1.5f, 1.5f);
            Vec3 top = mid;
            for (int h = 0; h < 2; ++h) {
                const float g = h ? lower : lean;
                const Vec3 fall = (n * std::sin(g) - kUp * std::cos(g)) * high;
                models[(size_t)(Cloth0 + 2 * what + h)].at.push_back(sheetAt(across, fall * -1.0f, normalizeSafe(cross(across, fall * -1.0f), n), top));
                top = top + fall;
            }
        }
    }
}

void WindBlown::vents(double seconds, const Vec3& eye) {
    m_steam.clear();
    for (size_t i = 0; i < m_grates.size(); ++i) {
        const Vec3& g = m_grates[i];
        const float away = lengthXZ(g - eye);
        if (away > 95) continue;
        models[Grate].at.push_back(pose(g, 0));
        // Breathes: a minute of it, half a minute's rest. Each puff is where its age has taken it.
        const float breath = saturate(1.4f * wave(seconds, 1 / 90.0, .31 * (double)i) + .9f);
        if (breath <= 0 || away > 80) continue;
        const Vec3 w = at(g, seconds) * .55f;
        const int n = 9;
        const double life = 3.4;
        for (int k = 0; k < n; ++k) {
            const double c = seconds / life + (double)k / n + .137 * (double)i;
            const float t = (float)turns(c), own = (float)turns(std::floor(c) * .6180339 + k * .37);
            Puff p;
            const float fast = 1 - std::exp(-2.0f * t);
            p.vel = Vec3(w.x * fast, 1.2f * (1 - .6f * t), w.z * fast);
            p.pos = g + Vec3((own - .5f) * .3f, .05f, (.5f - own) * .3f) + Vec3(w.x, 0, w.z) * (float)(life * (t - .5f * fast)) + kUp * (float)(life * (1.1f * t - .33f * t * t));
            p.size = .22f + 1.0f * t;
            p.alpha = .34f * breath * std::min(1.0f, t * 8) * (1 - t) * (1 - t) * (1.0f - .5f * m_rain);
            p.rnd = own;
            m_steam.push_back(p);
        }
    }
}

void WindBlown::update(double seconds, float, const Vec3& eye) {
    for (NyModel& m : models) m.at.clear();
    if (!m_tops) return;
    const double dt = m_then < 0 ? 0.0 : clampf((float)(seconds - m_then), 0.0f, .25f);
    m_then = seconds;
    const int n = eye.y < -2 ? 0 : most;                    // no wind in the subway
    while ((int)m_scraps.size() < n) { Scrap s; s.rng = (m_rng = m_rng * 1664525u + 1013904223u) | 1u; for (int i = 0; i < 3; ++i) rnd(s.rng); drop(s, eye, true); m_scraps.push_back(s); }
    m_scraps.resize((size_t)n);
    m_left += dt;
    bool thought = false;
    while (m_left >= kStep - 1e-5) {
        m_left -= kStep;
        for (Scrap& s : m_scraps) {
            if (s.pos.y < -400 || lengthXZ(s.pos - eye) > reach + 2) { if (rnd(s.rng) < .15f) drop(s, eye, false); continue; }
            step(s, seconds - m_left);
        }
        thought = true;
    }
    if (thought) m_wakes.clear();
    const float k = saturate((float)(m_left / kStep));
    for (const Scrap& s : m_scraps) {
        if (s.pos.y < -400) continue;
        models[(size_t)(Paper + s.kind)].at.push_back(pose(lerp(s.was, s.pos, k), s.yawWas + wrapPi(s.yaw - s.yawWas) * k, s.pitchWas + wrapPi(s.pitch - s.pitchWas) * k, s.rollWas + wrapPi(s.roll - s.rollWas) * k));
    }
    flags(seconds, eye);
    clothes(seconds, eye);
    vents(seconds, eye);
}

} // namespace pm
