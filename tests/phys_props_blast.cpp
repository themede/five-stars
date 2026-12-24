// =============================================================================
//  phys_props_blast.cpp - an explosion among loose things: how it falls off,
//  what stands in its way, which way things go and how they turn.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_props_blast.cpp
//       src\phys\Blast.cpp src\phys\Prop.cpp src\phys\PhysMaterial.cpp
//       src\phys\World.cpp src\phys\Jobs.cpp
//       /Fobuild\tobj\ /Fe:build\phys_props_blast.exe
// =============================================================================
#include "phys_props_kit.h"
#include "../src/phys/Blast.h"
#include <algorithm>
#include <chrono>

using namespace props;

static PropDef box(float kg, const Vec3& size = Vec3(0.6f)) {
    char n[48];
    std::snprintf(n, sizeof(n), "box%g_%g_%g", kg, size.x, size.y);
    return block(n, size, PhysMat::Plank, kg);
}

// One thing at `pos`, one bang; its speed right after.
static BlastLoad bang(Town& t, PropHandle h, const Blast& b) {
    std::vector<BlastHit> out;
    blastProps(t.props, b, &out);
    for (const BlastHit& k : out) if (k.prop == h) return k.load;
    return BlastLoad();
}

static void byDistance() {
    std::printf("how it falls off\n");
    float v[4];
    const float r[4] = { 1, 2, 4, 8 };
    for (int i = 0; i < 4; ++i) {
        Town t;
        const PropHandle h = t.props.spawn(box(20), Vec3(r[i] + 0.3f, 0, 0));
        bang(t, h, { Vec3(0, 0.3f, 0), 1.0f, 0.0f });
        v[i] = length(t.body(h).v);
    }
    std::printf("        a 20 kg crate 1, 2, 4, 8 m from 1 kg on the ground: %.2f %.2f %.2f %.2f m/s\n", v[0], v[1], v[2], v[3]);
    // By hand: 1.8 kg with the ground, 200 W^2/3 / R of wave and half as much
    // again piled up: some 300 Pa s at 2 m, on 0.36 m^2 and 20 kg.
    within("20 kg at 2 m, m/s", v[1], 3.0, 8.0);
    within("... twice as far, slower by a factor (between 1/R and 1/R^2)", v[1] / v[2], 2.0, 4.0);
    within("... and again", v[2] / v[3], 1.9, 4.0);
    {
        Town t;
        const PropHandle h = t.props.spawn(box(20), Vec3(2.3f, 0, 0));
        bang(t, h, { Vec3(0, 0.3f, 0), 0.2f, 0.0f });
        within("a hand grenade's 0.2 kg at 2 m gives it only, m/s", length(t.body(h).v), 0.5, 2.5);
    }
    {
        Town t;
        const PropHandle h = t.props.spawn(block("car-like", Vec3(4.4f, 1.4f, 1.8f), PhysMat::SheetSteel, 1400.0f, 0.98f), Vec3(0, 0, 4.0f));
        bang(t, h, { Vec3(0, 0.5f, 0), 1.0f, 0.0f });
        within("1.4 t as big as a car, 3 m off: hardly stirs, m/s", length(t.body(h).v), 0.1, 1.2);
    }
    RigidBody man;
    man.shape = RigidShapeKind::Capsule;
    man.radius = 0.2f;
    man.half = Vec3(0, 0.68f, 0);
    man.x = Vec3(0, 0.88f, 3.0f);
    Town t;
    const BlastLoad L = blastLoad(t.pw, { Vec3(0, 0.3f, 0), 1.0f, 0.0f }, man);
    within("a person 3 m off is pushed at, m/s for 75 kg", length(L.impulse) / 75.0f, 0.5, 2.5);
    within("... in an overpressure of, kPa", L.pressure / 1000.0f, 60, 200);
}

static void byArea() {
    std::printf("area and weight\n");
    auto speed = [](const Vec3& size, float kg) {
        Town t;
        const PropHandle h = t.props.spawn(box(kg, size), Vec3(4.0f + size.x * 0.5f, 0, 0));
        bang(t, h, { Vec3(0, size.y * 0.5f, 0), 1.0f, 0.0f });
        return length(t.body(h).v);
    };
    const float a = speed(Vec3(0.4f, 0.4f, 0.4f), 10), b = speed(Vec3(0.4f, 0.4f, 0.8f), 10), c = speed(Vec3(0.4f, 0.4f, 0.4f), 40);
    within("twice the side to it, faster by a factor", b / a, 1.85, 2.05);
    within("four times the weight, slower by a factor", a / c, 3.9, 4.1);
}

static void inTheWay() {
    std::printf("what stands between\n");
    auto at = [](float wallHigh, float far, BlastLoad* L) {
        Town t;
        if (wallHigh > 0.0f) t.world.addBox(Vec3(2.0f, wallHigh * 0.5f, 0), Vec3(0.1f, wallHigh * 0.5f, 3.0f), (uint8_t)PhysMat::Brick);
        t.world.build();
        const PropHandle h = t.props.spawn(box(20), Vec3(2.4f + far, 0, 0));
        const BlastLoad l = bang(t, h, { Vec3(0, 0.3f, 0), 1.0f, 0.0f });
        if (L) *L = l;
        return length(t.body(h).v);
    };
    BlastLoad open, shut;
    const float a = at(0, 0.3f, &open), b = at(3.0f, 0.3f, &shut);
    within("close behind a 3 m wall: share of the open shove", b / a, 0.05, 0.25);
    check(open.open > 0.99f && shut.open < 0.01f, "... sees the charge, share, open and shut", open.open - shut.open);
    const float c = at(0, 12.0f, nullptr), d = at(1.0f, 12.0f, nullptr);
    within("... 12 m behind a 1 m one: most of it is back, share", d / c, 0.7, 1.0);

    // A safe in front of a crate.
    Town t;
    t.props.spawn(block("safe", Vec3(0.8f, 1.0f, 0.8f), PhysMat::Steel, 800.0f, 0.9f), Vec3(2.0f, 0, 0));
    const PropHandle h = t.props.spawn(box(20), Vec3(3.0f, 0, 0)), free = t.props.spawn(box(20), Vec3(0, 0, 3.0f));
    bang(t, h, { Vec3(0, 0.3f, 0), 1.0f, 0.0f });
    within("behind an 800 kg safe: share of what one in the open gets", length(t.body(h).v) / length(t.body(free).v), 0.1, 0.35);
}

static void spin() {
    std::printf("which way it goes and turns\n");
    {
        // A door-like panel, the charge opposite its left edge.
        Town t;
        const PropHandle h = t.props.spawn(box(15, Vec3(2.0f, 1.0f, 0.05f)), Vec3(0, 0, 1.5f)), g = t.props.spawn(box(15, Vec3(2.0f, 1.0f, 0.05f)), Vec3(20, 0, 1.5f));
        bang(t, h, { Vec3(-0.8f, 0.5f, 0), 0.2f, 0.0f });
        const Vec3 w = t.body(h).w, v = t.body(h).v;
        bang(t, g, { Vec3(20, 0.5f, 0), 0.2f, 0.0f });
        check(w.y > 0.5f, "a panel hit nearer its -X edge turns that edge away, rad/s about up", w.y);
        check(v.z > 1.0f && std::fabs(v.x) < 0.3f, "... and goes the way its face is pushed, m/s", v.z);
        check(std::fabs(t.body(g).w.y) < 0.02f, "... square on it does not turn, rad/s", t.body(g).w.y);
    }
    {
        // Stands on the ground, the charge at its foot.
        Town t;
        const PropHandle h = t.props.spawn(box(30, Vec3(0.5f, 1.8f, 0.5f)), Vec3(1.2f, 0, 0));
        bang(t, h, { Vec3(0, 0.05f, 0), 0.3f, 0.0f });
        check(t.body(h).w.z > 0.2f, "a tall box with it at its foot: the foot goes first, rad/s", t.body(h).w.z);
    }
    {
        // Under a table top.
        Town t;
        const PropHandle h = t.props.spawn(box(20, Vec3(1.2f, 0.04f, 0.8f)), Vec3(0, 0.8f, 0));
        bang(t, h, { Vec3(0, 0.1f, 0), 0.1f, 0.0f });
        within("from below it goes up, m/s", t.body(h).v.y, 2.0, 25.0);
    }
    {
        Town t;
        const PropHandle h = t.props.spawn(ball("ball", 0.11f, PhysMat::Plastic, 0.43f, 0.95f), Vec3(2.0f, 0.5f, 0));
        bang(t, h, { Vec3(0, 0.61f, 0), 0.2f, 0.0f });
        check(length(t.body(h).w) < 0.5f, "a ball is not turned by it, rad/s", length(t.body(h).w));
        within("... and is off at, m/s", t.body(h).v.x, 2.0, 35.0);
    }
}

static PropDef table() {
    PropDef d;
    d.name = "table";
    PropPiece top;
    top.material = PhysMat::Plank;
    PropShape s;
    s.half = Vec3(0.6f, 0.02f, 0.4f);
    s.c = Vec3(0, 0.73f, 0);
    top.shapes.push_back(s);
    d.pieces.push_back(top);
    for (int i = 0; i < 4; ++i) {
        PropPiece leg;
        leg.material = PhysMat::Plank;
        s.half = Vec3(0.03f, 0.355f, 0.03f);
        s.c = Vec3(i & 1 ? 0.55f : -0.55f, 0.355f, i & 2 ? 0.35f : -0.35f);
        leg.shapes.push_back(s);
        d.pieces.push_back(leg);
    }
    return d;
}

static void insideOut() {
    std::printf("inside the box round a thing\n");
    {
        Town t;
        const PropHandle h = t.props.spawn(table(), Vec3());
        blastProps(t.props, { Vec3(0, 0.1f, 0), 0.2f, 0.0f });
        // Its top alone, 0.96 m^2 some 0.6 m over it, by the same formula.
        const float most = blastAt(0.36f, 0.61f).impulse * 0.96f / t.props.mass(h);
        within("0.2 kg under a table: up at, m/s", t.body(h).v.y, 0.3f * most, most);
    }
    {
        Town t;
        float v[2];
        for (int i = 0; i < 2; ++i) {
            const PropHandle h = t.props.spawn(block("block", Vec3(0.6f), PhysMat::Plank), Vec3(10.0f * (float)i, 0, 0));
            blastProps(t.props, { Vec3(10.0f * (float)i + (i ? 0.31f : 0.29f), 0.3f, 0), 0.2f, 0.0f });
            v[i] = -t.body(h).v.x;
            t.props.remove(h);
        }
        within("a centimetre inside a block against one outside, times", v[0] / v[1], 0.9, 1.1);
    }
}

static float upright(const RigidBody& b) { return rotate(b.q, Vec3(0, 1, 0)).y; }

static void ring() {
    // Things all the same distance round it: not a parade.
    std::printf("tongues of fire\n");
    float lo = 1e9f, hi = 0.0f, least = 1.0f;
    Town t;
    std::vector<PropHandle> all;
    for (int i = 0; i < 9; ++i) {
        const float a = 0.68f * (float)i;
        all.push_back(t.props.spawn(crate(), Vec3(std::sin(a) * 2.4f, 0, std::cos(a) * 2.4f), Quat::axisAngle(Vec3(0, 1, 0), a)));
    }
    t.run(0.3f);
    blastProps(t.props, { Vec3(0, 0.15f, 0), 2.0f });
    for (PropHandle h : all) {
        lo = std::min(lo, length(t.body(h).v));
        hi = std::max(hi, length(t.body(h).v));
    }
    t.run(5.0f);
    for (PropHandle h : all) least = std::min(least, upright(t.body(h)));
    within("nine crates all 2.4 m from 2 kg: the fastest over the slowest", hi / lo, 1.15, 2.0);
    // Sliding on a flat floor, a thing goes over only if the friction is more
    // than its width over its height: 0.6 against 1 for a cube, against a
    // sixth for a cupboard.
    check(least > 0.99f, "... slide and do not go over: up is still up, cosine", least);
    Town u;
    const PropHandle c = u.props.spawn(block("cupboard", Vec3(0.8f, 1.8f, 0.3f), PhysMat::Plank, 40.0f, 0.8f), Vec3(0, 0, 3.0f));
    u.run(0.3f);
    blastProps(u.props, { Vec3(0, 0.15f, 0), 1.0f });
    u.run(4.0f);
    check(std::fabs(upright(u.body(c))) < 0.1f, "... a cupboard 3 m from 1 kg goes over: cosine of its lean", upright(u.body(c)));
}

static void yard() {
    std::printf("a yard full of crates\n");
    Town t;
    for (int x = -3; x <= 3; ++x)
        for (int z = -3; z <= 3; ++z)
            for (int y = 0; y < 3; ++y)
                if (x || z) t.props.spawn(y == 2 && ((x + z) & 1) ? drum() : crate(), Vec3((float)x * 1.6f, 0.6f * (float)y, (float)z * 1.6f));
    t.run(2.0f);
    const auto a = std::chrono::steady_clock::now();
    const int n = blastProps(t.props, { Vec3(0, 0.3f, 0), 3.0f });
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count();
    check(n > 100, "3 kg in the middle of 144 things reaches", n);
    check(ms < 4.0, "... worked out once, in ms", ms);
    float fast = 0.0f, low = 1e9f;
    for (int i = 0; i < t.props.slots(); ++i) fast = std::max(fast, length(t.body(t.props.at(i)).v));
    t.run(10.0f);
    int up = 0;
    float far = 0.0f;
    for (int i = 0; i < t.props.slots(); ++i) {
        const RigidBody& b = t.body(t.props.at(i));
        low = std::min(low, b.x.y);
        far = std::max(far, lengthXZ(b.x));
        up += b.awake;
    }
    check(fast <= 35.1f, "... the fastest leaves at, m/s", fast);
    check(low > 0.2f && far < 120.0f, "... none under the ground, the furthest got, m", far);
    check(up < 20, "... after 10 s still moving (drums roll)", up);
}

int main() {
    byDistance();
    byArea();
    inTheWay();
    spin();
    ring();
    insideOut();
    yard();
    return finish();
}
