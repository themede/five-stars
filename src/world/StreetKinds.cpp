#include "StreetKinds.h"
#include <cstring>
#include "../phys/PropDef.h"

namespace pm {
namespace {
const char* const kNames[(int)StreetKind::Count] = { "signal", "hydrant", "bin", "lamp", "lantern", "cone", "barrier" };

PropShape block(const Vec3& c, const Vec3& half) { PropShape s; s.c = c; s.half = half; return s; }
PropShape rod(float y0, float y1, float r) {
    PropShape s;
    s.kind = PropShapeKind::Capsule;
    s.c = Vec3(0, 0.5f * (y0 + y1), 0);
    s.radius = r;
    s.half = Vec3(r, 0.5f * (y1 - y0) - r, r);
    return s;
}
void piece(PropDef& d, const char* name, PhysMat m, float kg, std::vector<PropShape> shapes) {
    PropPiece p;
    p.name = name; p.material = m; p.mass = kg; p.shapes = std::move(shapes);
    d.pieces.push_back(std::move(p));
}
void bond(PropDef& d, int a, int b, float y, float area, float tension, float shear, float moment, float energy, float x = 0.0f) {
    PropBond e;
    e.a = a; e.b = b; e.at = Vec3(x, y, 0);
    e.area = area; e.tension = tension; e.shear = shear; e.moment = moment; e.energy = energy;
    d.bonds.push_back(e);
}
} // namespace

const char* streetName(StreetKind k) { return k < StreetKind::Count ? kNames[(int)k] : ""; }
StreetKind streetKindOf(const char* name) {
    for (int i = 0; i < (int)StreetKind::Count; ++i) if (!std::strcmp(kNames[i], name)) return (StreetKind)i;
    return StreetKind::Count;
}

float streetSplit(const StreetThing& t) {
    switch (t.kind) {
    case StreetKind::Signal:  return 2.93f;
    case StreetKind::Lamp:
    case StreetKind::Lantern: return t.high - 0.20f;
    default:                  return 0.0f;
    }
}

// Weights and strengths: docs/physics/street/masses.md. Steel stands for cast iron
// where a thing should come off whole and not in splinters.
PropDef streetDef(const StreetThing& t) {
    PropDef d;
    d.name = streetName(t.kind);
    const float top = streetSplit(t);
    switch (t.kind) {
    case StreetKind::Signal:                               // 3.4 m of pipe on a cast foot, a lamp box on it
        piece(d, "post", PhysMat::Steel, 58, { rod(0.02f, top - 0.01f, 0.054f), block(Vec3(0, 0.28f, 0), Vec3(0.117f, 0.26f, 0.117f)) });
        piece(d, "head", PhysMat::Aluminium, 22, { block(Vec3(0, 3.55f, 0.03f), Vec3(0.229f, 0.61f, 0.178f)) });
        bond(d, 0, -1, 0.02f, 0.010f, 90000, 38000, 7500, 2200);
        bond(d, 1, 0, top, 0.002f, 14000, 11000, 1900, 320);
        break;
    case StreetKind::Hydrant:
        piece(d, "barrel", PhysMat::Steel, 70, { rod(0.02f, 0.86f, 0.126f), block(Vec3(0, 0.455f, 0), Vec3(0.24f, 0.09f, 0.10f)) });
        bond(d, 0, -1, 0.02f, 0.008f, 60000, 45000, 6000, 1500);
        break;
    case StreetKind::Bin:                                  // a wire basket with what is in it; it only stands there
        piece(d, "basket", PhysMat::SheetSteel, 26, { block(Vec3(0, 0.48f, 0), Vec3(0.27f, 0.47f, 0.27f)) });
        bond(d, 0, -1, 0.01f, 0.0005f, 260, 220, 60, 4);
        break;
    case StreetKind::Lamp:
        piece(d, "post", PhysMat::Steel, 165, { rod(0.02f, top - 0.01f, 0.078f), block(Vec3(0, 0.36f, 0), Vec3(0.17f, 0.34f, 0.17f)) });
        piece(d, "head", PhysMat::Aluminium, 14, { block(Vec3(0, t.high + 0.02f, 0), Vec3(0.21f, 0.215f, 0.21f)) });
        bond(d, 0, -1, 0.02f, 0.020f, 200000, 60000, 30000, 6000);
        bond(d, 1, 0, top, 0.002f, 9000, 8000, 1000, 180);
        break;
    case StreetKind::Lantern:
        piece(d, "post", PhysMat::Steel, 82, { rod(0.02f, top - 0.01f, 0.063f), block(Vec3(0, 0.28f, 0), Vec3(0.132f, 0.26f, 0.132f)) });
        piece(d, "head", PhysMat::Aluminium, 11, { block(Vec3(0, t.high + 0.02f, 0), Vec3(0.21f, 0.215f, 0.21f)) });
        bond(d, 0, -1, 0.02f, 0.012f, 110000, 42000, 11000, 2800);
        bond(d, 1, 0, top, 0.002f, 8000, 7000, 800, 150);
        break;
    case StreetKind::Cone: {
        PropShape hull;
        hull.kind = PropShapeKind::Hull;
        hull.c = Vec3(0, 0.35f, 0);
        for (int i = 0; i < 7; ++i) {
            const float a = TWO_PI * (float)i / 7.0f;
            hull.points.push_back(Vec3(0.12f * std::cos(a), -0.295f, 0.12f * std::sin(a)));
            hull.points.push_back(Vec3(0.030f * std::cos(a), 0.29f, 0.030f * std::sin(a)));
        }
        piece(d, "cone", PhysMat::Rubber, 3.2f, { block(Vec3(0, 0.027f, 0), Vec3(0.17f, 0.025f, 0.17f)), hull });
        bond(d, 0, -1, 0.005f, 0.0003f, 30, 18, 4, 0.3f);
        break;
    }
    case StreetKind::Barrier:                              // two legs and two boards, light enough to carry
        piece(d, "frame", PhysMat::Plank, 13, { block(Vec3(0, 0.52f, 0), Vec3(0.58f, 0.07f, 0.018f)), block(Vec3(0, 0.92f, 0), Vec3(0.58f, 0.07f, 0.018f)),
                                                  block(Vec3(-0.53f, 0.51f, 0), Vec3(0.022f, 0.50f, 0.022f)), block(Vec3(0.53f, 0.51f, 0), Vec3(0.022f, 0.50f, 0.022f)) });
        for (float x : { -0.53f, 0.53f }) bond(d, 0, -1, 0.01f, 0.0002f, 60, 45, 30, 1, x);
        break;
    default: break;
    }
    return d;
}

} // namespace pm
