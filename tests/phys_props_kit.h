// =============================================================================
//  phys_props_kit.h - the things the prop tests and scenes play with, sized and
//  weighed after real ones.
// =============================================================================
#pragma once
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include "../src/phys/Prop.h"

namespace props {

using namespace pm;

inline int g_fail = 0;
inline void check(bool ok, const char* what, double got) {
    if (!ok) { std::printf("  FAIL  %-66s got %.6g\n", what, got); ++g_fail; }
    else       std::printf("  ok    %-66s %.6g\n", what, got);
}
inline void within(const char* what, double got, double lo, double hi) {
    char s[160];
    std::snprintf(s, sizeof(s), "%s [%.4g .. %.4g]", what, lo, hi);
    check(got >= lo && got <= hi, s, got);
}
inline int finish() {
    std::printf(g_fail ? "\nFAILED (%d failures)\n" : "\nall good (%d failures)\n", g_fail);
    return g_fail ? 1 : 0;
}

// One plain box of a material, standing on y = 0.
inline PropDef block(const char* name, const Vec3& size, PhysMat m, float mass = 0.0f, float hollow = 0.0f) {
    PropDef d;
    d.name = name;
    d.hollow = hollow;
    PropPiece p;
    p.name = "body";
    p.material = m;
    p.mass = mass;
    PropShape s;
    s.half = size * 0.5f;
    s.c = Vec3(0, s.half.y, 0);
    p.shapes.push_back(s);
    d.pieces.push_back(p);
    return d;
}

inline PropDef ball(const char* name, float radius, PhysMat m, float mass = 0.0f, float hollow = 0.0f) {
    PropDef d = block(name, Vec3(1.0f), m, mass, hollow);
    PropShape& s = d.pieces[0].shapes[0];
    s.kind = PropShapeKind::Sphere;
    s.radius = radius;
    s.c = Vec3(0, radius, 0);
    return d;
}

// A crate of boards 2 cm thick with gaps you can put a finger through: water
// runs in and out of it, so only the wood carries it.
inline PropDef crate(const char* name = "crate", float side = 0.6f) {
    PropDef d;
    d.name = name;
    const float h = side * 0.5f, t = 0.01f;
    const Vec3 c[6] = { Vec3(0, t, 0), Vec3(0, side - t, 0), Vec3(h - t, h, 0), Vec3(-h + t, h, 0), Vec3(0, h, h - t), Vec3(0, h, -h + t) };
    const Vec3 e[6] = { Vec3(h, t, h), Vec3(h, t, h), Vec3(t, h - 2 * t, h), Vec3(t, h - 2 * t, h), Vec3(h - 2 * t, h - 2 * t, t), Vec3(h - 2 * t, h - 2 * t, t) };
    const char* n[6] = { "bottom", "top", "right", "left", "front", "back" };
    for (int i = 0; i < 6; ++i) {
        PropPiece p;
        p.name = n[i];
        p.material = PhysMat::Plank;
        PropShape s;
        s.c = c[i];
        s.half = e[i];
        p.shapes.push_back(s);
        d.pieces.push_back(p);
    }
    // To everything else it is one box.
    PropShape box;
    box.c = Vec3(0, h, 0);
    box.half = Vec3(h);
    d.shell.push_back(box);
    return d;
}

// A 200 litre drum, 18 kg empty, closed: a rod with round ends until bodies
// take a real barrel.
inline PropDef drum(const char* name = "drum", float kg = 18.0f) {
    PropDef d = block(name, Vec3(1.0f), PhysMat::SheetSteel, kg, 0.985f);
    PropShape& s = d.pieces[0].shapes[0];
    s.kind = PropShapeKind::Capsule;
    s.radius = 0.29f;
    s.half = Vec3(0, 0.20f, 0);
    s.c = Vec3(0, 0.49f, 0);
    return d;
}

// A plank 2 m by 20 cm by 4 cm, 7.7 kg.
inline PropDef board(const char* name = "board") { return block(name, Vec3(2.0f, 0.04f, 0.2f), PhysMat::Plank); }

// A steel office cabinet: 1.8 m tall, 45 kg of 0.8 mm sheet round air.
inline PropDef cabinet(const char* name = "cabinet", float leak = 0.0f) {
    PropDef d = block(name, Vec3(0.9f, 1.8f, 0.45f), PhysMat::SheetSteel, 45.0f, 0.99f);
    d.leak = leak;
    return d;
}

// A kitchen table 1.2 by 0.8, 0.75 high: a top and four legs.
inline PropDef table(const char* name = "table") {
    PropDef d;
    d.name = name;
    PropPiece p;
    p.name = "top";
    p.material = PhysMat::Plank;
    PropShape s;
    s.half = Vec3(0.6f, 0.02f, 0.4f);
    s.c = Vec3(0, 0.73f, 0);
    p.shapes.push_back(s);
    d.pieces.push_back(p);
    for (int i = 0; i < 4; ++i) {
        p.name = "leg" + std::to_string(i);
        s.half = Vec3(0.03f, 0.355f, 0.03f);
        s.c = Vec3(i & 1 ? 0.55f : -0.55f, 0.355f, i & 2 ? 0.35f : -0.35f);
        p.shapes[0] = s;
        d.pieces.push_back(p);
    }
    return d;
}

// A sledge hammer lying along x: 3 kg of steel on 90 cm of ash.
inline PropDef hammer(const char* name = "hammer") {
    PropDef d;
    d.name = name;
    PropPiece p;
    p.name = "handle";
    p.material = PhysMat::Wood;
    PropShape s;
    s.half = Vec3(0.45f, 0.016f, 0.016f);
    s.c = Vec3(0.45f, 0.03f, 0);
    p.shapes.push_back(s);
    d.pieces.push_back(p);
    p.name = "head";
    p.material = PhysMat::Steel;
    p.mass = 3.0f;
    s.half = Vec3(0.03f, 0.03f, 0.108f);
    s.c = Vec3(0.93f, 0.03f, 0);
    p.shapes[0] = s;
    d.pieces.push_back(p);
    return d;
}

struct Town {
    StaticWorld world;
    PhysWorld   pw;
    PropWorld   props;
    explicit Town(PhysMat ground = PhysMat::Concrete, int workers = 0) {
        world.setGround(0.0f);
        world.setGroundMaterial((uint8_t)ground);
        world.build();
        pw.init(&world, workers);
        props.init(pw);
    }
    ~Town() { props.shutdown(); pw.shutdown(); }
    void run(float seconds) { for (int i = 0, n = (int)std::lround(seconds * 240.0f); i < n; ++i) pw.stepOnce(); }
    RigidBody& body(PropHandle h) { return pw.rigids().body(props.body(h)); }
};

} // namespace props
