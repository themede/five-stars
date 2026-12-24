// =============================================================================
//  phys_props_hold.cpp - taking hold of a thing, carrying it, setting it down,
//  throwing it: with an ordinary adult's strength and no more.
//
//  Build:
//    cl /nologo /std:c++17 /EHsc /W4 /WX /O2 tests\phys_props_hold.cpp
//       src\phys\Pusher.cpp src\phys\Hold.cpp src\phys\Prop.cpp src\phys\PhysMaterial.cpp
//       src\phys\World.cpp src\phys\Jobs.cpp
//       /Fobuild\tobj\ /Fe:build\phys_props_hold.exe
// =============================================================================
#include "phys_props_kit.h"
#include "../src/phys/Hold.h"
#include "../src/phys/Pusher.h"

using namespace props;

static const float kEye = 1.62f;

struct Hands {
    Town   t;
    Hold   hold;
    Pusher man;
    float  yaw = 0.0f, pitch = 0.0f;
    float  fps = 60.0f;
    float  tall = kEye;                     // m, eyes over the soles
    float  worstPull = 0.0f;                // N, the most the hands ever did
    explicit Hands(const Vec3& feet = Vec3(), PhysMat ground = PhysMat::Concrete) : t(ground) {
        t.pw.maxStepsPerFrame = 16;
        hold.init(t.props);
        man.init(t.props, feet);
        man.setHold(&hold);
        look();
    }
    ~Hands() { man.shutdown(); hold.shutdown(); }
    Vec3 dir() const { return Vec3(std::sin(yaw) * std::cos(pitch), std::sin(pitch), std::cos(yaw) * std::cos(pitch)); }
    Vec3 eye() const { return man.feet() + Vec3(0, tall, 0); }
    void look() { hold.aim(eye(), dir(), 1.0f / fps); }
    void frame() {
        look();
        t.pw.step(1.0f / fps);
        worstPull = std::max(worstPull, length(hold.reaction()));
    }
    void run(float s) { for (int i = 0, n = (int)std::lround(s * fps); i < n; ++i) frame(); }
    // Eyes on the middle of a thing, then take it.
    bool take(PropHandle h) {
        const Vec3 to = t.body(h).x - eye();
        yaw = std::atan2(to.x, to.z);
        pitch = std::atan2(to.y, lengthXZ(to));
        look();
        return hold.look() == h && hold.grab();
    }
};

static PropDef load(float kg, float side = 0.4f) {
    char n[32];
    std::snprintf(n, sizeof(n), "load%g", kg);
    return block(n, Vec3(side), PhysMat::Plank, kg);
}

static void lifting() {
    std::printf("lifting\n");
    float hang[3] = {};
    const float kg[3] = { 0.5f, 10.0f, 30.0f };
    for (int k = 0; k < 3; ++k) {
        Hands m;
        const PropHandle h = m.t.props.spawn(load(kg[k]), Vec3(0, 0, 0.9f));
        m.run(0.3f);
        const bool got = m.take(h);
        char s[96];
        std::snprintf(s, sizeof(s), "%g kg taken off the floor", kg[k]);
        check(got && m.hold.state() == HoldState::Carry, s, got);
        m.pitch = 0.0f;
        float fast = 0.0f;
        for (int i = 0; i < 150; ++i) { m.frame(); fast = std::max(fast, length(m.t.body(h).v)); }
        hang[k] = m.hold.target().y - m.t.body(h).x.y;
        std::snprintf(s, sizeof(s), "... hangs below where the eyes want it by, cm (weight / 1500 N/m)");
        within(s, hang[k] * 100.0f, kg[k] * 9.81f / 15.0f * 0.9f - 0.2f, kg[k] * 9.81f / 15.0f * 1.1f + 0.2f);
        check(length(m.t.body(h).v) < 0.01f, "... and hangs still, m/s", length(m.t.body(h).v));
        check(fast < 4.1f && m.worstPull <= 450.5f, "... came up no faster than a hand, m/s", fast);
        within("... its bearer's soles carry it: N on them over their own weight", -m.hold.reaction().y, kg[k] * 9.81f * 0.98f, kg[k] * 9.81f * 1.02f);
    }
}

static void swinging() {
    std::printf("turning about with it\n");
    // A quarter turn in 0.3 s: the light one is there at once, the heavy one
    // comes round after.
    float late[2];
    for (int k = 0; k < 2; ++k) {
        Hands m;
        const PropHandle h = m.t.props.spawn(load(k ? 30.0f : 1.0f), Vec3(0, 0, 0.9f));
        m.run(0.3f);
        m.take(h);
        m.pitch = 0.0f;
        m.yaw = 0.0f;
        m.run(2.0f);
        for (int i = 0; i < 18; ++i) { m.yaw += 0.5f * PI / 18.0f; m.frame(); }
        const Vec3 d = m.t.body(h).x - m.eye();
        late[k] = (0.5f * PI - std::atan2(d.x, d.z)) * RAD2DEG;
        m.run(2.0f);
        const Vec3 e = m.t.body(h).x - m.hold.target();
        check(m.hold.state() == HoldState::Carry && lengthXZ(e) < 0.01f, k ? "... and it gets there in the end, off by m" : "1 kg swung round: off by m, in the end", lengthXZ(e));
    }
    within("at the end of a 0.3 s quarter turn 1 kg is behind by, degrees", late[0], 0, 30);
    within("... and 30 kg by", late[1], 30, 80);

    Hands m;
    const PropHandle h = m.t.props.spawn(load(5.0f), Vec3(0, 0, 0.9f));
    m.run(0.3f);
    m.take(h);
    m.pitch = 0.0f;
    m.run(1.0f);
    m.hold.turn(0.5f * PI, 0.0f);
    m.run(1.0f);
    const Vec3 ax = rotate(m.t.body(h).q, Vec3(0, 0, 1));
    within("turned a quarter in the hands, degrees", std::atan2(ax.x, ax.z) * RAD2DEG, 88, 92);
}

static void walls() {
    std::printf("walls, the floor, other things\n");
    {
        Hands m;
        m.t.world.addBox(Vec3(1.6f, 1.5f, 0), Vec3(0.1f, 1.5f, 4), (uint8_t)PhysMat::Brick);
        m.t.world.build();
        const PropHandle h = m.t.props.spawn(load(8.0f), Vec3(0, 0, 0.9f));
        m.run(0.3f);
        m.take(h);
        m.pitch = 0.0f;
        m.yaw = 0.0f;
        m.run(1.0f);
        // Turned into the wall as fast as a mouse goes.
        float in = 0.0f, fast = 0.0f;
        for (int i = 0; i < 90; ++i) {
            m.yaw = std::min(0.5f * PI, m.yaw + 0.3f);
            m.frame();
            Vec3 lo = m.t.body(h).x, e;
            const RigidBody& b = m.t.body(h);
            e = Vec3(0.2f) * 1.0f;
            const float ex = std::fabs(rotate(b.q, Vec3(e.x, 0, 0)).x) + std::fabs(rotate(b.q, Vec3(0, e.y, 0)).x) + std::fabs(rotate(b.q, Vec3(0, 0, e.z)).x);
            in = std::max(in, lo.x + ex - 1.5f);
            fast = std::max(fast, length(b.v));
        }
        check(in < 0.01f, "swung into a wall: into it by, m", in);
        check(m.hold.state() == HoldState::Carry && fast < 6.0f, "... still in the hands, its fastest, m/s", fast);
    }
    {
        // Carried past a wall's edge: it stays, they go on, and it is let go of.
        Hands m(Vec3(0, 0, 0));
        m.t.world.addBox(Vec3(-1.0f, 1.5f, 1.35f), Vec3(1.0f, 1.5f, 0.05f), (uint8_t)PhysMat::Brick);
        m.t.world.build();
        const PropHandle h = m.t.props.spawn(load(8.0f), Vec3(-0.5f, 0, 0.8f));
        m.run(0.3f);
        m.take(h);
        m.pitch = 0.0f;
        m.yaw = 0.0f;
        m.run(1.0f);
        m.man.shutdown();                   // only the eyes now: straight through to the far side
        float side = -1e9f, t = 0.0f;
        const Vec3 e0(-0.5f, kEye, 0.0f);
        for (int i = 0; i < 240 && m.hold.state() == HoldState::Carry; ++i) {
            t += 1.0f / 60.0f;
            m.hold.aim(e0 + Vec3(0, 0, 1.4f * t), Vec3(0, 0, 1), 1.0f / 60.0f);
            m.t.pw.step(1.0f / 60.0f);
            side = std::max(side, m.t.body(h).x.z);
        }
        check(side < 1.3f && m.hold.lastEnd() == HoldEnd::OutOfReach, "a wall between: it stays on its side and is let go of, z m", side);
        within("... after, s", t, 0.4, 2.5);
        m.man.init(m.t.props, Vec3(5, 0, 5));
    }
    {
        // Looking down at the floor with it: pressed on, not through, and no
        // kick when the eyes come up.
        Hands m;
        const PropHandle h = m.t.props.spawn(load(5.0f), Vec3(0, 0, 0.9f));
        m.run(0.3f);
        m.take(h);
        m.tall = 0.9f;                      // squatting
        m.pitch = -1.3f;
        m.run(1.0f);
        const float y = m.t.body(h).x.y;
        check(y > 0.195f, "pressed on the floor, its middle at, m", y);
        check(m.hold.state() == HoldState::Carry && y < 0.205f, "... and still held", y);
        m.pitch = 0.0f;
        float up = 0.0f;
        for (int i = 0; i < 90; ++i) { m.tall = std::min(kEye, m.tall + 0.03f); m.frame(); up = std::max(up, m.t.body(h).v.y); }
        check(up < 4.1f + 1.8f, "... and up again at no more than a hand does and 1.8 of getting up, m/s", up);
    }
    {
        // Into a stack of cartons at a walk: they are pushed over, not shot off.
        Hands m;
        std::vector<PropHandle> stack;
        for (int i = 0; i < 4; ++i) stack.push_back(m.t.props.spawn(block("carton", Vec3(0.4f, 0.3f, 0.4f), PhysMat::Cardboard, 1.0f), Vec3(0, 0.3f * (float)i, 2.4f)));
        const PropHandle h = m.t.props.spawn(load(15.0f), Vec3(0, 0, 0.9f));
        m.run(0.5f);
        m.take(h);
        m.pitch = 0.0f;
        m.run(1.5f);
        m.man.want = Vec3(0, 0, 1.4f);
        float fast = 0.0f;
        for (int i = 0; i < 120; ++i) { m.frame(); for (PropHandle s : stack) fast = std::max(fast, lengthXZ(m.t.body(s).v)); }
        check(fast < 4.0f && fast > 0.5f, "carried into a stack of cartons at 1.4 m/s: they go at most, m/s", fast);
        check(m.hold.state() == HoldState::Carry, "... and it is still in the hands", 1);
    }
}

static void dragging() {
    std::printf("too heavy to lift\n");
    for (float kg : { 60.0f, 300.0f }) {
        Hands m;
        char n[32];
        std::snprintf(n, sizeof(n), "cupboard%g", kg);
        const PropHandle h = m.t.props.spawn(block(n, Vec3(0.8f, 1.2f, 0.5f), PhysMat::Plank, kg), Vec3(0, 0, 1.0f));
        m.run(0.5f);
        const bool got = m.take(h);
        check(got && m.hold.state() == HoldState::Drag, kg < 100 ? "60 kg cupboard: taken hold of, not lifted" : "300 kg safe: the same", got);
        // walk backwards
        m.pitch = -0.4f;
        m.yaw = 0.0f;
        const float z0 = m.t.body(h).x.z, m0 = m.man.feet().z;
        m.man.want = Vec3(0, 0, -1.2f);
        float up = 0.0f, tilt = 0.0f;
        for (int i = 0; i < 180; ++i) {
            m.frame();
            up = std::max(up, m.t.body(h).x.y - 0.6f);
            tilt = std::max(tilt, std::acos(clampf(rotate(m.t.body(h).q, Vec3(0, 1, 0)).y, -1.0f, 1.0f)) * RAD2DEG);
        }
        const float went = z0 - m.t.body(h).x.z, man = m0 - m.man.feet().z;
        if (kg < 100) {
            within("... comes along behind, m in 3 s", went, 0.6, 3.2);
            check(m.hold.state() == HoldState::Drag && man < 3.4f, "... and slows its bearer: they made, m of 3.6", man);
            within("... at arm's length: from its middle, m", m.t.body(h).x.z - m.man.feet().z, 0.6, 1.2);
            check(up < 0.05f && tilt < 12.0f, "... on the floor and upright, tilt degrees", tilt);
        } else {
            check(went < 0.01f, "... does not budge, m", went);
            check(man < 0.2f, "... and they do not walk off with their hands on it, m", man);
            check(m.worstPull <= 451.0f, "... for all of, N", m.worstPull);
        }
    }
}

static void puttingDown() {
    std::printf("putting it down\n");
    Hands m;
    m.t.world.addBox(Vec3(0, 0.375f, 0.65f), Vec3(0.6f, 0.375f, 0.35f), (uint8_t)PhysMat::Plank);
    m.t.world.build();
    const PropHandle h = m.t.props.spawn(load(12.0f, 0.3f), Vec3(1.0f, 0, 0.2f));
    m.run(0.3f);
    check(m.take(h), "12 kg taken from beside a table", 1);
    m.pitch = 0.0f;
    m.yaw = 0.0f;
    m.run(1.5f);
    m.hold.putDown();
    float fast = 0.0f, t = 0.0f;
    while (m.hold.state() != HoldState::Empty && t < 5.0f) { m.frame(); t += 1.0f / 60.0f; fast = std::max(fast, length(m.t.body(h).v)); }
    check(m.hold.lastEnd() == HoldEnd::SetDown, "set down on it, after s", t);
    check(fast < 0.8f, "... no faster than, m/s", fast);
    m.run(1.5f);
    within("... stands on the table, its middle at, m", m.t.body(h).x.y, 0.895, 0.905);
    check(!m.t.body(h).awake, "... asleep", 1);
}

static void throwing() {
    std::printf("throwing\n");
    struct { float kg, lo, hi; const char* what; } r[] = {
        { 0.145f, 17.0f, 22.0f, "a baseball leaves at (adults who do not play, 17 to 22), m/s" },
        { 0.60f, 13.0f, 18.0f, "a basketball, m/s" },
        { 7.26f, 5.0f, 7.0f, "a 16 lb shot (beginners put it 5 to 6 m), m/s" },
        { 20.0f, 2.5f, 4.2f, "a full crate, m/s" },
        { 35.0f, 1.2f, 3.0f, "35 kg, m/s" },
    };
    for (auto& k : r) {
        Hands m;
        char n[32];
        std::snprintf(n, sizeof(n), "shot%g", k.kg);
        const PropHandle h = m.t.props.spawn(ball(n, k.kg < 1.0f ? 0.06f : 0.15f, PhysMat::Rubber, k.kg), Vec3(0, 0, 0.9f));
        m.run(0.3f);
        if (!m.take(h)) { check(false, "could not take it", k.kg); continue; }
        m.pitch = 0.3f;
        m.run(1.5f);
        m.hold.throwIt(m.dir());
        int g = 0;
        while (m.hold.state() != HoldState::Empty && g++ < 120) m.t.pw.stepOnce();
        const float v = length(m.t.body(h).v), e = 0.5f * k.kg * v * v;
        within(k.what, v, k.lo, k.hi);
        check(m.hold.lastEnd() == HoldEnd::Thrown && e < 151.0f, "... with an energy of, J", e);
        const float off = std::acos(clampf(dot(normalize(m.t.body(h).v), m.dir()), -1.0f, 1.0f)) * RAD2DEG;
        check(off < 3.0f, "... and where it was aimed, off by degrees", off);
    }
    {
        // Thrown at a wall it is pressed against: nothing comes of it but a drop.
        Hands m;
        m.t.world.addBox(Vec3(0, 1.5f, 1.05f), Vec3(2, 1.5f, 0.05f), (uint8_t)PhysMat::Brick);
        m.t.world.build();
        const PropHandle h = m.t.props.spawn(load(5.0f, 0.3f), Vec3(0.6f, 0, 0.3f));
        m.run(0.3f);
        m.take(h);
        m.pitch = 0.0f;
        m.yaw = 0.0f;
        m.run(1.5f);
        m.hold.throwIt(m.dir());
        float fast = 0.0f, z = 0.0f;
        for (int i = 0; i < 240; ++i) { m.t.pw.stepOnce(); fast = std::max(fast, length(m.t.body(h).v)); z = std::max(z, m.t.body(h).x.z); }
        check(z < 1.0f, "thrown at a wall in front of the nose: stays on this side, z m", z);
        check(fast < 6.0f, "... and does not fly back, m/s", fast);
    }
}

static void noFlying() {
    std::printf("tricks\n");
    // Standing on a crate and lifting it by its own edge.
    Hands m(Vec3(0, 0.61f, 0));
    const PropHandle h = m.t.props.spawn(crate(), Vec3());
    m.run(0.5f);
    check(m.man.standingOn() == h, "on a crate", 1);
    m.look();
    m.hold.grab(h, Vec3(0, 0.6f, 0.25f));
    m.pitch = 0.9f;
    float up = 0.0f;
    for (int i = 0; i < 180; ++i) { m.frame(); up = std::max(up, m.man.feet().y); }
    check(up < 0.62f, "... pulling it up by its edge: they rise to, m", up);
    // And jumping with it.
    m.man.jump(2.5f);
    for (int i = 0; i < 240; ++i) { m.frame(); up = std::max(up, m.man.feet().y); }
    check(up < 0.62f + 0.34f, "... and jumping while at it, to m (a plain jump: 0.92)", up);
}

static void rates() {
    std::printf("30, 60, 144 fps and a kilometre out\n");
    // Walking at 1.4 m/s with 10 kg: how much it shakes in the hands.
    float at[4] = {};
    for (int k = 0; k < 4; ++k) {
        const float fps[4] = { 30, 60, 144, 60 };
        const Vec3 o = k == 3 ? Vec3(1000, 0, -1000) : Vec3();
        Hands m(o);
        m.fps = fps[k];
        const PropHandle h = m.t.props.spawn(load(10.0f), o + Vec3(0, 0, 0.9f));
        m.run(0.4f);
        m.take(h);
        m.pitch = 0.0f;
        m.yaw = 0.0f;
        m.run(1.5f);
        m.man.want = Vec3(0, 0, 1.4f);
        m.run(1.5f);
        float lo = 1e9f, hi = -1e9f;
        for (int i = 0; i < (int)fps[k]; ++i) {
            m.frame();
            const float d = m.t.body(h).x.z - m.man.feet().z;
            lo = std::min(lo, d);
            hi = std::max(hi, d);
        }
        at[k] = hi;
        char s[96];
        std::snprintf(s, sizeof(s), "%s%g fps: walking with 10 kg, it shakes by, mm", k == 3 ? "1.4 km out, " : "", fps[k]);
        check(m.hold.state() == HoldState::Carry && hi - lo < 0.012f, s, (hi - lo) * 1000.0f);
    }
    const float lo = std::min(at[0], std::min(at[1], at[2])), hi = std::max(at[0], std::max(at[1], at[2]));
    check(hi - lo < 0.02f, "... and is carried as far out at every rate, m apart", hi - lo);
}

// Broken in their hands between two frames, and another thing in its place.
static void taken() {
    std::printf("taken out of their hands\n");
    for (int thrown = 0; thrown < 2; ++thrown) {
        Town t;
        Hold hold;
        hold.init(t.props);
        const PropHandle a = t.props.spawn(crate("crate", 0.4f), Vec3(0, 1.0f, 0.8f));
        hold.aim(Vec3(0, 1.6f, 0), Vec3(0, -0.4f, 0.9f), 1.0f / 60.0f);
        const bool got = hold.grab(a, Vec3(0, 1.2f, 0.6f));
        t.pw.stepOnce();
        t.props.remove(a);
        const PropHandle b = t.props.spawn(ball("ball", 0.1f, PhysMat::Rubber, 0.5f), Vec3(20.0f, 0, 0));
        if (thrown) hold.throwIt(Vec3(0, 0, 1)); else hold.aim(Vec3(0, 1.6f, 0), Vec3(0, 0, 1), 1.0f / 60.0f);
        t.run(1.0f);
        check(got && hold.body() < 0 && hold.lastEnd() == HoldEnd::Gone, thrown ? "thrown when it is no longer there: hands empty" : "aimed when it is no longer there: hands empty", hold.body());
        check(length(t.body(b).v) < 0.01f && std::fabs(t.body(b).x.x - 20.0f) < 0.01f, "... and what took its place is left alone, m/s", length(t.body(b).v));
        hold.shutdown();
    }
}

int main() {
    taken();
    lifting();
    swinging();
    walls();
    dragging();
    puttingDown();
    throwing();
    noFlying();
    rates();
    return finish();
}
