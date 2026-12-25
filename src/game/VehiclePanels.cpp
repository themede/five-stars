// =============================================================================
//  VehiclePanels.cpp - see VehiclePanels.h.
// =============================================================================
#include "VehiclePanels.h"
#include "PanelKit.h"
#include "../render/MeshOrient.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace pm {

namespace {

const Vec3 kTrim(0.075f, 0.075f, 0.08f), kRail(0.13f, 0.13f, 0.14f), kSteel(0.42f, 0.43f, 0.45f), kBright(0.66f, 0.67f, 0.69f);
const Vec3 kInside(0.17f, 0.17f, 0.18f), kGlass(0.045f, 0.065f, 0.075f), kTyre(0.035f, 0.035f, 0.038f), kCloth(0.14f, 0.15f, 0.17f);
const Vec3 kLight(0.86f, 0.89f, 0.92f), kRed(0.50f, 0.02f, 0.02f), kAmber(0.80f, 0.34f, 0.03f), kBody(0.80f, 0.81f, 0.80f), kTub(0.34f, 0.37f, 0.40f);
constexpr float kShut = 0.005f;           // half the gap round what opens
constexpr float kWhole = 9.0f;            // the cell of what never folds

struct Pens {
    std::vector<PanelMesh> meshes;
    float cell = 0.30f;                   // PanelPen::cell of the pens to come
    Pens() { meshes.reserve((size_t)ShellLook::Count); }   // pens keep pointers into it
    PanelPen pen(ShellLook look, const Vec3& col, const Vec3& o = Vec3(), const Quat& q = Quat::identity()) {
        PanelPen p;
        for (PanelMesh& m : meshes) if (m.look == look) p.mesh = &m.mesh;
        if (!p.mesh) { meshes.emplace_back(); meshes.back().look = look; p.mesh = &meshes.back().mesh; }
        p.col = col; p.o = o; p.q = q; p.cell = cell;
        return p;
    }
};

// The vehicle as a whole: what a panel has to know about its neighbours.
struct Shape {
    const VehicleDef& d;
    int cab = -1, hood = -1, tail = -1, nose = -1;   // Cabin, Hood, RearEnd, FrontEnd
    float half = 0.0f, y0 = 0.0f, y1 = 0.0f, z0 = 0.0f, z1 = 0.0f, belt = 0.0f, lean = 0.0f;
    bool carLike = false;                 // sides tuck in at the sill and close up towards the ends
    Poly side;                            // the cab from the side: u = z, v = y

    explicit Shape(const VehicleDef& def) : d(def) {
        cab = d.firstOf(PartKind::Cabin);
        hood = d.firstOf(PartKind::Hood);
        tail = d.firstOf(PartKind::RearEnd);
        nose = d.firstOf(PartKind::FrontEnd);
        if (cab < 0) return;
        carLike = nose >= 0;
        const PartDef& c = part(cab);
        half = c.half.x - 0.01f;
        y0 = c.center.y - c.half.y; y1 = c.center.y + c.half.y;
        z0 = c.center.z - c.half.z; z1 = c.center.z + c.half.z;
        belt = lerpf(y0, y1, 0.6f);
        float foot = 1.0e9f;
        for (size_t i = 0; i < d.parts.size(); ++i) {
            const PartDef& p = d.parts[i];
            if (p.kind != PartKind::SideWindow || !inCab((int)i) || p.center.y - p.half.y >= foot) continue;
            foot = p.center.y - p.half.y;
            belt = foot - 0.03f;
            lean = clampf((half - std::fabs(p.center.x)) / std::max(p.center.y - belt, 0.05f), 0.0f, 0.35f);
        }
        std::vector<P2> pts = { { z0, y0 }, { z1, y0 } };
        bool front = false, back = false;
        for (int i : children(cab)) {
            const PartDef& p = part(i);
            const bool rear = p.kind == PartKind::RearWindow || (p.kind == PartKind::Tailgate);
            if (p.kind != PartKind::Windscreen && !rear) continue;
            const Vec3 up = rotate(p.rot, Vec3(0, p.half.y + 0.02f, 0)), a = p.center - up, b = p.center + up;
            if (rear && std::fabs(b.z - a.z) < 0.05f) continue;
            pts.push_back({ a.z, a.y });
            pts.push_back({ b.z, b.y });
            const float run = std::max(0.05f, (y1 - b.y) * (carLike ? 2.0f : 0.5f));   // a car's roof starts flat, a cab's is square
            pts.push_back({ b.z + (rear ? run : -run), y1 });
            if (rear) pts.push_back({ z0, a.y });
            (rear ? back : front) = true;
        }
        if (!front) pts.push_back({ z1, y1 });
        if (!back) pts.push_back({ z0, y1 });
        side = hullPoly(pts);
    }

    const PartDef& part(int i) const { return d.parts[(size_t)i]; }
    bool inCab(int i) const {
        for (i = part(i).parent; i >= 0; i = part(i).parent) if (i == cab) return true;
        return false;
    }
    std::vector<int> children(int of) const {
        std::vector<int> v;
        for (size_t i = 0; i < d.parts.size(); ++i) if (d.parts[i].parent == of) v.push_back((int)i);
        return v;
    }
    int windowOf(int door) const {
        for (int c : children(door)) if (part(c).kind == PartKind::SideWindow) return c;
        return -1;
    }

    // ---- the sides ----
    float taper(float z) const {
        if (!carLike) return 1.0f;
        const float f = saturate((z - (d.zFront - 0.55f)) / 0.55f), b = saturate((d.zFront - d.length + 0.45f - z) / 0.45f);
        const bool square = d.cls == VehicleClass::Pickup || d.cls == VehicleClass::Van;
        return 1.0f - 0.10f * f * f - (square ? 0.0f : 0.06f * b * b);
    }
    float sideX(float y) const {
        if (y > belt) return half - lean * (y - belt);
        return carLike ? half - 0.05f * sq(saturate((belt - y) / std::max(belt - y0, 0.1f))) : half;
    }
    Vec3 sideAt(int s, float z, float y, float lift = 0.0f) const { return Vec3(s * (sideX(y) * taper(z) + lift), y, z); }

    // Openings in the side, u = z, v = y. What fills one is kShut smaller.
    Poly doorHole(int i) const {
        const PartDef& p = part(i);
        const float top = p.center.y + p.half.y + kShut;
        return rectPoly(p.center.z - p.half.z - kShut, p.center.z + p.half.z + kShut, p.center.y - p.half.y - kShut, windowOf(i) >= 0 ? std::max(top, belt) : top);
    }
    Poly frameHole(int door) const {
        const int w = windowOf(door);
        if (w < 0) return {};
        const PartDef &p = part(door), &g = part(w);
        return clipPoly(rectPoly(p.center.z - p.half.z - kShut, p.center.z + p.half.z + kShut, std::max(p.center.y + p.half.y + kShut, belt), g.center.y + g.half.y + 0.05f), insetPoly(side, 0.045f));
    }
    Poly window(int i) const {
        const PartDef& g = part(i);
        const Poly r = rectPoly(g.center.z - g.half.z, g.center.z + g.half.z, g.center.y - g.half.y, g.center.y + g.half.y);
        const bool inDoor = part(g.parent).kind == PartKind::Door;
        return clipPoly(r, inDoor ? insetPoly(frameHole(g.parent), 0.035f) : insetPoly(side, 0.05f));
    }
    float archR(const AxleDef& a) const { return a.tyreRadius + (carLike ? 0.055f : 0.075f); }
    Poly arch(const AxleDef& a) const { return roundPoly(a.z, a.tyreRadius, archR(a), 20); }

    // ---- the bonnet ----
    Vec3 hoodEnd(bool front) const {
        const PartDef& h = part(hood);
        return h.center + rotate(h.rot, Vec3(0, h.half.y, front ? h.half.z : -h.half.z));
    }
    float hoodY(float z) const {
        const Vec3 f = hoodEnd(true), b = hoodEnd(false);
        return lerpf(b.y, f.y, saturate((z - b.z) / std::max(f.z - b.z, 0.1f)));
    }
    // The slope of a raked tailgate, as a line the sides end on; false if there is none.
    bool gateLine(P2& foot, P2& top) const {
        const int g = d.firstOf(PartKind::Tailgate);
        if (g < 0 || part(g).parent != cab) return false;
        const Vec3 up = rotate(part(g).rot, Vec3(0, part(g).half.y, 0));
        foot = { part(g).center.z - up.z, part(g).center.y - up.y };
        top = { part(g).center.z + up.z, part(g).center.y + up.y };
        return true;
    }
};

struct Panels : Pens {
    const VehicleDef& d;
    Shape sh;
    int id;
    const PartDef& p;
    Vec3 paint, lo, hi;                   // its box, before it is turned

    Panels(const VehicleDef& def, int part, const Vec3& col)
        : d(def), sh(def), id(part), p(def.parts[(size_t)part]), paint(col), lo(p.center - p.half), hi(p.center + p.half) {
        // A car's doors and wings are dented between points 0.3 m apart
        // (LatticeBuild.h, panel): a coarser mesh steps over the dent.
        cell = d.length < 5.5f && (p.kind == PartKind::Door || p.kind == PartKind::Fender) ? 0.24f : panelCell(d);
    }

    // A pen in the part's own box: the origin at its centre.
    PanelPen own(ShellLook look, const Vec3& col) { return pen(look, col, p.center, p.rot); }
    void flat(PanelPen pn, const Poly& outline, const std::vector<Poly>& holes, std::function<Vec3(float, float)> at, const Vec3& out,
              float thick = 0.02f, const Vec3& back = kInside) {
        PanelSheet s;
        s.outline = outline; s.holes = holes; s.at = std::move(at); s.out = out; s.thick = thick; s.back = back; s.cell = pn.cell;
        pn.sheet(s);
    }

    // ---- structure ----
    void ladder() {
        PanelPen r = pen(ShellLook::Metal, kRail);
        const float w = std::min(0.09f, 0.2f * p.half.x), t = 0.016f;
        for (int s = -1; s <= 1; s += 2) {
            // A channel, open to the inside.
            const float xo = s * p.half.x, xi = xo - s * w;
            r.box(Vec3(std::min(xo, xo - s * t), lo.y, lo.z), Vec3(std::max(xo, xo - s * t), hi.y, hi.z));
            for (float y : { lo.y, hi.y - t }) r.box(Vec3(std::min(xo, xi), y, lo.z), Vec3(std::max(xo, xi), y + t, hi.z));
        }
        const int n = std::max(2, (int)std::lround((hi.z - lo.z) / 1.1f));
        for (int k = 0; k <= n; ++k) {
            const float z = lerpf(lo.z + 0.05f, hi.z - 0.05f, (float)k / n);
            r.box(Vec3(-p.half.x + t, lo.y + 0.15f * (hi.y - lo.y), z - 0.035f), Vec3(p.half.x - t, hi.y - 0.15f * (hi.y - lo.y), z + 0.035f));
        }
    }
    void floorPan() {
        std::vector<Poly> wheels;
        for (const AxleDef& a : d.axles) {
            const float in = 0.5f * a.track - 0.5f * a.tyreWidth - 0.07f, r = sh.archR(a);
            wheels.push_back(rectPoly(in, 5.0f, a.z - r, a.z + r));
            wheels.push_back(rectPoly(-5.0f, -in, a.z - r, a.z + r));
        }
        const float y = lo.y + 0.06f, x = std::min(p.half.x, sh.half) - 0.06f;
        flat(pen(ShellLook::Trim, kRail), rectPoly(-x, x, lo.z, hi.z), wheels, [=](float u, float v) { return Vec3(u, y, v); }, Vec3(0, -1, 0), 0.02f);
        PanelPen m = pen(ShellLook::Trim, kRail);
        m.box(Vec3(-0.13f, y, lo.z + 0.3f), Vec3(0.13f, y + 0.14f, hi.z - 0.9f), 0.03f);
        const float zs0 = d.axles.back().z + sh.archR(d.axles.back()) + 0.02f, zs1 = d.axles.front().z - sh.archR(d.axles.front()) - 0.02f;
        for (int s = -1; s <= 1; s += 2) m.box(Vec3(s * (x - 0.03f) - 0.055f, lo.y, zs0), Vec3(s * (x - 0.03f) + 0.055f, hi.y, zs1), 0.02f);
        for (int s = -1; s <= 1; s += 2) m.box(Vec3(s * 0.42f - 0.04f, lo.y + 0.03f, d.axles.front().z - 0.6f), Vec3(s * 0.42f + 0.04f, lo.y + 0.13f, hi.z));
    }
    // The dark half drum over a wheel, and the wall behind it.
    void wells(float yMin, float z0, float z1) {
        for (const AxleDef& a : d.axles) {
            if (a.z < z0 || a.z > z1) continue;
            const float r = sh.archR(a), y = a.tyreRadius, wide = a.tyreWidth * (a.dual ? 2.15f : 1.0f);
            if (y + r < yMin + 0.03f) continue;
            const float in = 0.5f * a.track - 0.5f * wide - (a.steered ? 0.10f : 0.05f);
            const float from = std::asin(clampf((yMin - y) / r, -0.35f, 0.98f));
            for (int s = -1; s <= 1; s += 2) {
                const float z = a.z;
                flat(pen(ShellLook::Trim, kTrim), rectPoly(in, sh.sideX(y + r) - 0.012f, from * r, (PI - from) * r), {},
                     [=](float u, float v) { return Vec3(s * u, y + r * std::sin(v / r), z + r * std::cos(v / r)); }, Vec3(0, -1, 0), 0.006f, kTrim);
                flat(pen(ShellLook::Trim, kTrim), clipPoly(roundPoly(z, y, r, 20), rectPoly(-99, 99, std::max(yMin, y - 0.3f * r), 99)), {},
                     [=](float u, float v) { return Vec3(s * in, v, u); }, Vec3((float)s, 0, 0), 0.006f, kTrim);
            }
        }
    }
    std::vector<Poly> arches() const {
        std::vector<Poly> v;
        for (const AxleDef& a : d.axles) v.push_back(sh.arch(a));
        return v;
    }

    void frontEnd() {
        wells(lo.y - 0.05f, lo.z - 0.2f, hi.z);
        PanelPen m = pen(ShellLook::Metal, kRail);
        const AxleDef& a = d.axles.front();
        const float in = 0.5f * a.track - 0.5f * a.tyreWidth - 0.10f;
        for (int s = -1; s <= 1; s += 2) {
            m.box(Vec3(s * 0.46f - 0.045f, lo.y + 0.10f, lo.z), Vec3(s * 0.46f + 0.045f, lo.y + 0.22f, hi.z - 0.04f));
            m.tube(Vec3(s * (in - 0.09f), a.tyreRadius + 0.10f, a.z), Vec3(s * (in - 0.09f), hi.y - 0.02f, a.z), 0.085f, 0.075f);
        }
        m.box(Vec3(-0.5f, lo.y + 0.05f, hi.z - 0.12f), Vec3(0.5f, lo.y + 0.12f, hi.z - 0.05f));
        if (sh.hood < 0) return;
        const Vec3 f = sh.hoodEnd(true), b = sh.hoodEnd(false);
        const PartDef& hood = sh.part(sh.hood);
        m.box(Vec3(-hood.half.x, f.y - 0.12f, hi.z - 0.10f), Vec3(hood.half.x, f.y - 0.06f, hi.z - 0.04f));
        // Between the bonnet and the wings.
        const Shape& h = sh;
        const float wide = h.sideX(b.y) - 0.002f;
        flat(pen(ShellLook::Paint, paint), rectPoly(-wide, wide, b.z, f.z - 0.004f), { rectPoly(-hood.half.x - kShut, hood.half.x + kShut, -99, 99) },
             [&h](float u, float v) { return Vec3(u * h.taper(v), h.hoodY(v) - 0.002f, v); }, Vec3(0, 1, 0), 0.015f);
        // The face: from the bumper up to the bonnet's lip, open where the lamps and the grille are.
        const int bumper = d.firstOf(PartKind::BumperFront);
        const float yb = bumper >= 0 ? sh.part(bumper).center.y : lo.y;
        std::vector<Poly> holes;
        bool grille = false;
        for (size_t i = 0; i < d.parts.size(); ++i) {
            const PartDef& c = d.parts[i];
            if (c.kind != PartKind::HeadLamp && c.kind != PartKind::Grille) continue;
            grille = grille || c.kind == PartKind::Grille;
            holes.push_back(rectPoly(c.center.x - c.half.x + 0.012f, c.center.x + c.half.x - 0.012f, c.center.y - c.half.y + 0.012f, c.center.y + c.half.y - 0.012f));
        }
        const float zf = std::min(f.z, hi.z + 0.02f) - 0.004f, zb = zf - 0.012f;
        if (!grille) {
            // A car's mouth: between the lamps, with a few bars across it.
            const float half = 0.52f * p.half.x, y0 = yb + 0.6f * (f.y - yb), y1 = f.y - 0.035f;
            holes.push_back(rectPoly(-half, half, y0, y1));
            PanelPen t = pen(ShellLook::Trim, kTrim);
            for (float y = y0 + 0.02f; y < y1; y += 0.04f) t.box(Vec3(-half, y - 0.006f, zf - 0.05f), Vec3(half, y + 0.006f, zf - 0.02f));
        }
        const float w = h.sideX(0.5f * (yb + f.y));
        flat(pen(ShellLook::Paint, paint), rectPoly(-w, w, yb, f.y - 0.003f), holes,
             [=, &h](float u, float v) { return Vec3(u * h.taper(zf), v, lerpf(zb, zf, saturate((v - yb) / (f.y - yb)))); }, Vec3(0, 0, 1), 0.015f);
    }

    // Wider tyres and longer travel want more metal over them: a band round the
    // arch. A plain car has none, a rally car the widest.
    void flares(int s, float z0, float z1) {
        const float wide = d.powertrain == CarKind::Rally ? 0.055f : d.powertrain == CarKind::HotHatch ? 0.030f : 0.0f;
        if (wide <= 0.0f || !sh.carLike) return;
        for (const AxleDef& a : d.axles) {
            if (a.z < z0 || a.z > z1) continue;
            const float r = sh.archR(a) + 0.025f;
            std::vector<Vec3> arc;
            for (int k = 0; k <= 14; ++k) {
                const float g = lerpf(0.05f, PI - 0.05f, (float)k / 14), y = a.tyreRadius + r * std::sin(g), z = a.z + r * std::cos(g);
                if (z > lo.z - 0.04f && z < hi.z + 0.04f) arc.push_back(sh.sideAt(s, z, y, 0.4f * wide));
            }
            if (arc.size() > 2) pen(ShellLook::Paint, paint).sweep(arc, Vec3((float)s, 0, 0), roundedRect(0.6f * wide, 0.032f, 0.010f));
        }
    }
    void rearEnd() {
        wells(lo.y - 0.05f, lo.z, hi.z);
        for (int s = -1; s <= 1; s += 2) flares(s, lo.z - 0.1f, hi.z + 0.3f);
        P2 gf, gt;
        const bool gate = sh.gateLine(gf, gt);
        const Shape& h = sh;
        const float top = h.belt;
        Poly wall = rectPoly(lo.z, hi.z, lo.y, top);
        // Everything behind the tailgate's slope is air.
        if (gate) wall = halfPoly(wall, gt, { gf.u, gf.v });
        for (int s = -1; s <= 1; s += 2)
            flat(pen(ShellLook::Paint, paint), wall, arches(), [=, &h](float u, float v) { return h.sideAt(s, u, v); }, Vec3((float)s, 0, 0), 0.02f, kTrim);
        const float yTop = gate ? gf.v : top, yBot = lo.y + 0.12f, z = lo.z + 0.002f;
        std::vector<Poly> holes;
        const int boot = d.firstOf(PartKind::Trunk);
        if (yTop > yBot + 0.03f) {
            const float w = h.sideX(0.5f * (yTop + yBot));
            flat(pen(ShellLook::Paint, paint), rectPoly(-w, w, yBot, yTop), holes, [=, &h](float u, float v) { return Vec3(u * h.taper(z), v, z); }, Vec3(0, 0, -1), 0.02f, kTrim);
        }
        if (boot >= 0) {
            const PartDef& b = sh.part(boot);
            const float w = h.sideX(top) - 0.002f, zf = hi.z, zc = h.z0;
            const Vec3 f = b.center + rotate(b.rot, Vec3(0, b.half.y, b.half.z)), t = b.center + rotate(b.rot, Vec3(0, b.half.y, -b.half.z));
            const float yf = f.y, yt = t.y, zF2 = f.z, zT = t.z, lid = b.half.x;
            // The deck round the boot lid; what is under the cabin's glass is its own.
            flat(pen(ShellLook::Paint, paint), rectPoly(-w, w, lo.z, std::min(zf, zc + 0.02f)), { rectPoly(-b.half.x - kShut, b.half.x + kShut, zT - kShut, zF2 + kShut) },
                 [=, &h](float u, float v) { return Vec3(u * h.taper(v), lerpf(lerpf(yt, yf, saturate((v - zT) / (zF2 - zT))) - 0.002f, top, saturate((std::fabs(u) - lid) / (w - lid))), v); }, Vec3(0, 1, 0), 0.02f, kTrim);
        }
        const float in = 0.5f * d.axles.back().track - 0.5f * d.axles.back().tyreWidth - 0.06f;
        flat(pen(ShellLook::Trim, kRail), rectPoly(-in, in, lo.z + 0.02f, hi.z), {}, [=](float u, float v) { return Vec3(u, lo.y + 0.12f, v); }, Vec3(0, -1, 0), 0.02f);
        PanelPen m = pen(ShellLook::Metal, kRail);
        for (int s = -1; s <= 1; s += 2) m.box(Vec3(s * 0.46f - 0.04f, lo.y, lo.z + 0.03f), Vec3(s * 0.46f + 0.04f, lo.y + 0.10f, hi.z));
    }

    void cabin() {
        const Shape& h = sh;
        const bool boxy = !h.carLike;
        const int tailEnd = h.tail;
        const float zTail = tailEnd >= 0 ? sh.part(tailEnd).center.z + sh.part(tailEnd).half.z : -99.0f;
        wells(lo.y, std::max(lo.z, zTail), boxy ? hi.z + 0.3f : hi.z - 0.3f);     // a front end has its own
        for (int s = -1; s <= 1; s += 2) {
            std::vector<Poly> holes = arches();
            if (tailEnd >= 0) holes.push_back(rectPoly(-99, zTail, -9, h.belt));
            for (int c : h.children(id)) {
                const PartDef& q = h.part(c);
                if ((q.center.x < 0.0f ? -1 : 1) != s) continue;
                if ((q.kind == PartKind::Door && q.half.z > q.half.x) || q.kind == PartKind::SlideDoor) {
                    holes.push_back(h.doorHole(c));
                    if (h.windowOf(c) >= 0) holes.push_back(h.frameHole(c));
                } else if (q.kind == PartKind::SideWindow) holes.push_back(h.window(c));
            }
            flat(pen(ShellLook::Paint, paint), h.side, holes, [=, &h](float u, float v) { return h.sideAt(s, u, v); }, Vec3((float)s, 0, 0), 0.03f);
        }
        // Round it, edge by edge: face, screen, roof, back. Cut at the belt,
        // where the side changes its slope.
        std::vector<P2> ring;
        for (size_t i = 0; i < h.side.size(); ++i) {
            const P2 &a = h.side[i], &b = h.side[(i + 1) % h.side.size()];
            ring.push_back(a);
            if ((a.v - h.belt) * (b.v - h.belt) < -1.0e-4f) ring.push_back({ lerpf(a.u, b.u, (h.belt - a.v) / (b.v - a.v)), h.belt });
        }
        for (size_t i = 0; i < ring.size(); ++i) {
            const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
            const float len = std::sqrt(sq(b.u - a.u) + sq(b.v - a.v)), dz = (b.u - a.u) / len, dy = (b.v - a.v) / len;
            if (len < 0.02f) continue;
            const Vec3 out(0.0f, -dz, dy);              // counter-clockwise: metal on the left
            const bool under = out.y < -0.8f, roof = out.y > 0.8f;
            if (under && h.carLike) continue;           // it stands on its floor pan
            const float wa = h.sideX(a.v) * h.taper(a.u), wb = h.sideX(b.v) * h.taper(b.u);
            std::vector<Poly> holes;
            for (int c : h.children(id)) {
                const PartDef& q = h.part(c);
                const bool pane = q.kind == PartKind::Windscreen || q.kind == PartKind::RearWindow, gate = q.kind == PartKind::Tailgate, leaf = q.kind == PartKind::Door && q.half.z < q.half.x;
                if (!pane && !gate && !leaf) continue;
                const Vec3 up = rotate(q.rot, Vec3(0, q.half.y, 0));
                auto along = [&](const Vec3& x) { return (x.z - a.u) * dz + (x.y - a.v) * dy; };
                auto off = [&](const Vec3& x) { return std::fabs((x.z - a.u) * out.z + (x.y - a.v) * out.y); };
                if (off(q.center) > 0.14f || std::fabs(dot(normalize(up), Vec3(0, dy, dz))) < 0.95f) continue;
                const float g = pane ? -0.012f : kShut;
                holes.push_back(rectPoly(q.center.x - q.half.x - g, q.center.x + q.half.x + g, along(q.center - up) - g, along(q.center + up) + g));
            }
            // The wheels stand in its floor.
            if (under) for (const AxleDef& x : d.axles) {
                const float in = 0.5f * x.track - 0.5f * x.tyreWidth * (x.dual ? 2.15f : 1.0f) - (x.steered ? 0.10f : 0.05f), r = h.archR(x), at = (x.z - a.u) * dz;
                holes.push_back(rectPoly(in, 5.0f, at - r, at + r));
                holes.push_back(rectPoly(-5.0f, -in, at - r, at + r));
            }
            // A car's front wall is its bulkhead, not a face.
            const bool bulkhead = h.carLike && out.z > 0.7f && b.v < h.belt + 0.06f && a.v < h.belt + 0.06f;
            // ... and where it stands in a wheel arch it leaves room for the wheel.
            if (bulkhead) for (const AxleDef& x : d.axles) {
                const float r = h.archR(x), z = 0.5f * (a.u + b.u);
                if (std::fabs(z - x.z) >= r) continue;
                const float in = 0.5f * x.track - 0.5f * x.tyreWidth - (x.steered ? 0.10f : 0.05f);
                const float top = (x.tyreRadius + std::sqrt(r * r - sq(z - x.z)) - a.v) * dy;
                for (int s = -1; s <= 1; s += 2) holes.push_back(rectPoly(std::min(s * in, s * 5.0f), std::max(s * in, s * 5.0f), std::min(top, -9.0f * dy), std::max(top, -9.0f * dy)));
            }
            const float camber = roof ? (boxy ? 0.035f : 0.03f) : 0.0f;
            const Poly face = hullPoly({ { -wa, 0 }, { wa, 0 }, { wb, len }, { -wb, len } });
            flat(pen(under || bulkhead ? ShellLook::Trim : ShellLook::Paint, under || bulkhead ? kRail : paint), face, holes,
                 [=](float u, float v) { return Vec3(u, a.v + dy * v + camber * (1.0f - sq(u / std::max(wa, wb))), a.u + dz * v); }, out, 0.025f);
        }
        // A rally car breathes through its roof.
        if (d.powertrain == CarKind::Rally && h.carLike) {
            const float z = lerpf(h.z0, h.z1, 0.52f);
            pen(ShellLook::Paint, paint).box(Vec3(-0.20f, hi.y, z - 0.42f), Vec3(0.20f, hi.y + 0.045f, z), 0.02f);
            pen(ShellLook::Trim, kTrim).box(Vec3(-0.16f, hi.y + 0.012f, z - 0.03f), Vec3(0.16f, hi.y + 0.036f, z + 0.006f), 0.01f);
        }
        // Under the screen, the dashboard.
        for (int c : h.children(id)) if (h.part(c).kind == PartKind::Windscreen) {
            const Vec3 foot = h.part(c).center - rotate(h.part(c).rot, Vec3(0, h.part(c).half.y, 0));
            const float w = h.sideX(foot.y) - 0.09f;
            pen(ShellLook::Trim, kTrim).box(Vec3(-w, foot.y - 0.26f, foot.z - 0.42f), Vec3(w, foot.y - 0.03f, foot.z - 0.05f), 0.04f);
        }
    }

    // A box behind a cab is white whatever the cab is; with no cab it is what
    // there is to paint.
    Vec3 boxColour() const { return sh.cab < 0 ? paint : kBody; }
    void cargoBox() {
        const float yb = lo.y, yt = hi.y;
        std::vector<Poly> back;
        for (int c : sh.children(id)) {
            const PartDef& q = sh.part(c);
            if (q.kind == PartKind::Door || q.kind == PartKind::RollDoor)
                back.push_back(rectPoly(q.center.x - q.half.x - kShut, q.center.x + q.half.x + kShut, q.center.y - q.half.y - kShut, q.center.y + q.half.y + kShut));
        }
        const float X = p.half.x - 0.004f;
        const Vec3 in(0.45f, 0.42f, 0.36f), body = boxColour();
        for (int s = -1; s <= 1; s += 2)
            flat(pen(ShellLook::Paint, body), rectPoly(lo.z, hi.z, yb, yt), {}, [=](float u, float v) { return Vec3(s * X, v, u); }, Vec3((float)s, 0, 0), 0.04f, in);
        flat(pen(ShellLook::Paint, body), rectPoly(-X, X, yb, yt), {}, [=](float u, float v) { return Vec3(u, v, hi.z); }, Vec3(0, 0, 1), 0.04f, in);
        flat(pen(ShellLook::Paint, body), rectPoly(-X, X, yb, yt), back, [=](float u, float v) { return Vec3(u, v, lo.z + 0.004f); }, Vec3(0, 0, -1), 0.05f, in);
        flat(pen(ShellLook::Paint, body), rectPoly(-X, X, lo.z, hi.z), {}, [=](float u, float v) { return Vec3(u, yt, v); }, Vec3(0, 1, 0), 0.03f, in);
        flat(pen(ShellLook::Trim, kRail), rectPoly(-X, X, lo.z, hi.z), {}, [=](float u, float v) { return Vec3(u, yb, v); }, Vec3(0, -1, 0), 0.06f, in);
        // What a rolling door runs in: up beside it, round, and in under the roof.
        for (int c : sh.children(id)) {
            const PartDef& q = sh.part(c);
            if (q.kind != PartKind::RollDoor) continue;
            const float top = q.center.y + q.half.y;
            for (int s = -1; s <= 1; s += 2) {
                std::vector<Vec3> path;
                for (float y = q.center.y - q.half.y; y < top; y += 0.30f) path.push_back(Vec3(0, y, q.center.z));
                for (int k = 0; k <= 6; ++k) path.push_back(rollTrack(q, top + HALF_PI * kRollBend * (float)k / 6));
                for (float g = 0.30f; g <= 2.0f * q.half.y; g += 0.30f) path.push_back(rollTrack(q, top + HALF_PI * kRollBend + g));
                for (Vec3& v : path) v.x = q.center.x + s * (q.half.x + 0.012f);
                pen(ShellLook::Metal, kSteel).sweep(path, Vec3(1, 0, 0), roundedRect(0.010f, 0.028f, 0.004f));
            }
        }
        // Aluminium along the edges.
        PanelPen m = pen(ShellLook::Metal, kSteel);
        const float t = 0.05f, e = 0.004f;
        for (int s = -1; s <= 1; s += 2) {
            const float x0 = s > 0 ? X - t : -X - e, x1 = s > 0 ? X + e : -X + t;
            m.box(Vec3(x0, yb - e, lo.z), Vec3(x1, yb + 0.11f, hi.z + e));
            m.box(Vec3(x0, yt - 0.07f, lo.z), Vec3(x1, yt + e, hi.z + e));
            m.box(Vec3(x0, yb, hi.z - t), Vec3(x1, yt, hi.z + e));
            m.box(Vec3(x0, yb, lo.z - e), Vec3(x1, yt, lo.z + t));
        }
    }

    void flatBed() {
        int gate = -1;
        for (int c : sh.children(id)) if (sh.part(c).kind == PartKind::Tailgate) gate = c;
        const bool pickup = sh.carLike;
        const float wall = gate >= 0 ? sh.part(gate).center.y + sh.part(gate).half.y : (p.half.y > 0.25f ? hi.y : lo.y + 0.45f * (hi.y - lo.y));
        const Vec3 col = pickup ? paint : kTub;
        const Shape& h = sh;
        // A tub stands on a subframe of its own: its floor is a hand under its tailgate.
        const float X = p.half.x - 0.005f, y0 = pickup || gate < 0 ? lo.y : std::max(lo.y, sh.part(gate).center.y - sh.part(gate).half.y - 0.18f), yFloor = y0 + (pickup ? 0.10f : 0.12f);
        if (pickup) wells(lo.y - 0.08f, lo.z, hi.z);
        for (int s = -1; s <= 1; s += 2) {
            std::function<Vec3(float, float)> at = [=](float u, float v) { return Vec3(s * X, v, u); };
            if (pickup) at = [=, &h](float u, float v) { return Vec3(s * std::min(h.half - 0.05f * sq(saturate((h.belt - v) / (h.belt - h.y0))), X), v, u); };
            flat(pen(ShellLook::Paint, col), rectPoly(lo.z, hi.z, y0, wall), arches(), at, Vec3((float)s, 0, 0), pickup ? 0.05f : 0.04f, pickup ? kTrim : col);
            if (pickup) continue;
            // A tub's sides are held up by ribs.
            PanelPen m = pen(ShellLook::Paint, col);
            const int n = std::max(2, (int)std::lround((hi.z - lo.z) / 0.62f));
            for (int k = 0; k <= n; ++k) {
                const float z = lerpf(lo.z + 0.05f, hi.z - 0.05f, (float)k / n);
                m.box(Vec3(s > 0 ? X - 0.002f : -X - 0.045f, y0 + 0.04f, z - 0.045f), Vec3(s > 0 ? X + 0.045f : -X + 0.002f, wall - 0.03f, z + 0.045f));
            }
            m.box(Vec3(s > 0 ? X - 0.05f : -X - 0.05f, wall - 0.06f, lo.z), Vec3(s > 0 ? X + 0.05f : -X + 0.05f, wall + 0.02f, hi.z), 0.012f);
        }
        if (y0 > lo.y + 0.05f) for (int s = -1; s <= 1; s += 2)
            pen(ShellLook::Metal, kRail).box(Vec3(s * 0.39f - 0.04f, lo.y, lo.z + 0.10f), Vec3(s * 0.39f + 0.04f, y0, hi.z - 0.15f));
        const float w = X - 0.03f;
        std::vector<Poly> holes;
        if (pickup) for (const AxleDef& a : d.axles) {
            const float in = 0.5f * a.track - 0.5f * a.tyreWidth - 0.05f, r = sh.archR(a);
            if (a.tyreRadius + r < yFloor) continue;
            holes.push_back(rectPoly(in, 9, a.z - r, a.z + r));
            holes.push_back(rectPoly(-9, -in, a.z - r, a.z + r));
        }
        flat(pen(ShellLook::Trim, pickup ? kTrim : col), rectPoly(-w, w, lo.z, hi.z), holes, [=](float u, float v) { return Vec3(u, yFloor, v); }, Vec3(0, 1, 0), pickup ? 0.03f : 0.10f, kRail);
        // The board behind the cab, as high as the box.
        flat(pen(ShellLook::Paint, col), rectPoly(-X, X, y0, p.half.y > 0.25f ? hi.y : wall), {}, [=](float u, float v) { return Vec3(u, v, hi.z - 0.002f); }, Vec3(0, 0, 1), 0.04f, pickup ? kTrim : col);
        if (!pickup && gate >= 0) {
            // Slanted ears from the headboard down to the walls, and the ram that lifts it all.
            for (int s = -1; s <= 1; s += 2)
                flat(pen(ShellLook::Paint, col), hullPoly({ { hi.z, wall }, { hi.z, hi.y }, { hi.z - 0.9f, wall } }), {}, [=](float u, float v) { return Vec3(s * X, v, u); }, Vec3((float)s, 0, 0), 0.04f, col);
            pen(ShellLook::Metal, kSteel).tube(Vec3(0, lo.y - 0.16f, hi.z - 0.55f), Vec3(0, lo.y + 0.02f, hi.z - 0.40f), 0.09f);
        }
    }

    // ---- what makes it go ----
    void engine() {
        cell = kWhole;
        const Vec3 h = p.half;
        PanelPen m = own(ShellLook::Metal, Vec3(0.24f, 0.24f, 0.25f)), a = own(ShellLook::Metal, kSteel), t = own(ShellLook::Trim, kTrim);
        m.box(Vec3(-0.62f * h.x, -0.62f * h.y, -0.92f * h.z), Vec3(0.62f * h.x, 0.40f * h.y, 0.86f * h.z), 0.02f);
        a.box(Vec3(-0.48f * h.x, -h.y, -0.80f * h.z), Vec3(0.48f * h.x, -0.60f * h.y, 0.75f * h.z), 0.03f);           // sump
        a.box(Vec3(-0.55f * h.x, 0.38f * h.y, -0.90f * h.z), Vec3(0.55f * h.x, 0.74f * h.y, 0.84f * h.z), 0.02f);     // head
        t.box(Vec3(-0.42f * h.x, 0.72f * h.y, -0.82f * h.z), Vec3(0.42f * h.x, h.y, 0.78f * h.z), 0.03f);             // cover
        for (float y : { -0.35f, 0.30f }) t.tube(Vec3(0.18f * h.x * (y > 0 ? 1 : -1), y * h.y, 0.84f * h.z), Vec3(0.18f * h.x * (y > 0 ? 1 : -1), y * h.y, h.z), 0.28f * std::min(h.x, h.y));
        for (int k = 0; k < 4; ++k) {                                                                                  // manifold
            const float z = lerpf(-0.65f, 0.6f, (float)k / 3) * h.z;
            a.tube(Vec3(-0.5f * h.x, 0.5f * h.y, z), Vec3(-0.95f * h.x, 0.05f * h.y, z), 0.028f);
        }
        a.tube(Vec3(-0.92f * h.x, 0.03f * h.y, -0.75f * h.z), Vec3(-0.92f * h.x, 0.03f * h.y, 0.7f * h.z), 0.04f);
        t.box(Vec3(0.60f * h.x, -0.2f * h.y, -0.3f * h.z), Vec3(h.x, 0.3f * h.y, 0.35f * h.z), 0.03f);
    }
    void gearbox() {
        cell = kWhole;
        const Vec3 h = p.half;
        PanelPen a = own(ShellLook::Metal, kSteel);
        const float r = 0.98f * std::min(h.x, h.y);
        if (h.z > 1.2f * h.x) { a.tube(Vec3(0, 0, h.z), Vec3(0, 0, 0.35f * h.z), r, 0.75f * r, 16); a.tube(Vec3(0, 0, 0.35f * h.z), Vec3(0, 0, -h.z), 0.75f * r, 0.5f * r, 16); }
        else { a.tube(Vec3(-h.x, 0, 0), Vec3(-0.2f * h.x, 0, 0), std::min(h.y, h.z), 0.85f * std::min(h.y, h.z), 16); a.box(Vec3(-0.25f * h.x, -0.75f * h.y, -0.8f * h.z), Vec3(h.x, 0.65f * h.y, 0.8f * h.z), 0.03f); }
    }
    void radiator() {
        const Vec3 h = p.half;
        own(ShellLook::Metal, Vec3(0.10f, 0.10f, 0.11f)).box(Vec3(-0.9f * h.x, -0.9f * h.y, -0.7f * h.z), Vec3(0.9f * h.x, 0.9f * h.y, 0.7f * h.z));
        PanelPen a = own(ShellLook::Metal, kSteel);
        for (int s = -1; s <= 1; s += 2) {
            a.box(Vec3(s > 0 ? 0.88f * h.x : -h.x, -h.y, -h.z), Vec3(s > 0 ? h.x : -0.88f * h.x, h.y, h.z));
            a.box(Vec3(-h.x, s > 0 ? 0.88f * h.y : -h.y, -h.z), Vec3(h.x, s > 0 ? h.y : -0.88f * h.y, h.z));
        }
    }
    void battery() {
        const Vec3 h = p.half;
        const bool pack = h.x > 2.5f * h.y;
        own(pack ? ShellLook::Metal : ShellLook::Trim, pack ? kSteel : kTrim).box(h * -1.0f, Vec3(h.x, pack ? h.y : 0.85f * h.y, h.z), 0.015f);
        if (!pack) for (int s = -1; s <= 1; s += 2) own(ShellLook::Metal, kSteel).tube(Vec3(s * 0.6f * h.x, 0.8f * h.y, 0), Vec3(s * 0.6f * h.x, h.y, 0), 0.012f);
    }
    void fuelTank() {
        const Vec3 h = p.half;
        if (std::fabs(h.x - h.y) < 0.12f * h.x && h.z > 1.15f * h.x) {
            own(ShellLook::Metal, kBright).tube(Vec3(0, 0, -h.z), Vec3(0, 0, h.z), std::min(h.x, h.y) - 0.01f, -1, 20);
            for (int s = -1; s <= 1; s += 2) own(ShellLook::Trim, kRail).tube(Vec3(0, 0, s * 0.55f * h.z - 0.03f), Vec3(0, 0, s * 0.55f * h.z + 0.03f), std::min(h.x, h.y), -1, 20);
        } else own(ShellLook::Trim, kTrim).box(h * -1.0f, h, 0.05f);
    }

    // ---- what opens, what bolts on ----
    void hood() {
        cell = 0.25f;                      // it is seen curved
        const Vec3 h = p.half;
        if (h.y < 0.15f) {
            const Shape& s = sh;
            const PartDef& q = p;
            const float lip = 0.05f;
            flat(pen(ShellLook::Paint, paint), rectPoly(-h.x, h.x, -h.z, h.z), {}, [&, h, lip](float u, float v) {
                const Vec3 a = q.center + rotate(q.rot, Vec3(0, h.y + 0.022f * (1.0f - sq(u / h.x)), v));
                return Vec3(u * s.taper(a.z), a.y - lip * sq(saturate((v - h.z + 0.18f) / 0.18f)) * 0.6f, a.z);
            }, Vec3(0, 1, 0), 0.02f, kTrim);
            return;
        }
        // A truck's nose: one piece that tilts, wings and all.
        const float r = 0.16f, drop = 0.20f, narrow = 0.10f, up = 2.0f * h.y - r, flatHalf = h.x - r, arc = HALF_PI * r, S = flatHalf + arc + up;
        auto at = [=](float u, float v) {
            const float t = saturate((v + h.z) / (2.0f * h.z)), a = std::fabs(u), s = u < 0 ? -1.0f : 1.0f;
            float x, y;
            if (a < flatHalf) { x = a; y = h.y; }
            else if (a < flatHalf + arc) { const float g = (a - flatHalf) / r; x = flatHalf + r * std::sin(g); y = h.y - r + r * std::cos(g); }
            else { x = h.x; y = h.y - r - (a - flatHalf - arc); }
            const float k = (y + h.y) / (2.0f * h.y);
            return Vec3(s * x * (1.0f - narrow * t), y - drop * t * t * k, v);
        };
        flat(own(ShellLook::Paint, paint), rectPoly(-S, S, -h.z, h.z), {}, at, Vec3(0, 1, 0), 0.02f, kTrim);
        std::vector<Poly> mouth;
        for (int c : sh.children(id)) if (sh.part(c).kind == PartKind::Grille) {
            const PartDef& g = sh.part(c);
            mouth.push_back(rectPoly(g.center.x - g.half.x + 0.02f, g.center.x + g.half.x - 0.02f, g.center.y - p.center.y - g.half.y + 0.02f, g.center.y - p.center.y + g.half.y - 0.02f));
        }
        const float w = h.x * (1.0f - narrow), top = h.y - drop;
        flat(own(ShellLook::Paint, paint), hullPoly({ { -w, -h.y }, { w, -h.y }, { w, top - r }, { w - 0.3f * r, top - 0.3f * r }, { w - r, top }, { -w + r, top }, { -w + 0.3f * r, top - 0.3f * r }, { -w, top - r } }),
             mouth, [=](float u, float v) { return Vec3(u, v, h.z - 0.002f); }, Vec3(0, 0, 1), 0.02f, kTrim);
    }
    void trunk() {
        cell = 0.25f;                      // it is seen curved
        const Vec3 h = p.half;
        const Shape& s = sh;
        const PartDef& q = p;
        flat(pen(ShellLook::Paint, paint), rectPoly(-h.x, h.x, -h.z, h.z), {}, [&, h](float u, float v) {
            const Vec3 a = q.center + rotate(q.rot, Vec3(0, h.y + 0.012f * (1.0f - sq(u / h.x)), v));
            return Vec3(u * s.taper(a.z), a.y, a.z);
        }, Vec3(0, 1, 0), 0.025f, kTrim);
    }
    void spoiler() {
        const Vec3 h = p.half;
        PanelPen w = own(ShellLook::Paint, paint);
        if (h.y < 0.05f) { w.box(-h, h, 0.012f); return; }
        // A wing: a blade between end plates, on two posts.
        w.box(Vec3(-h.x + 0.02f, h.y - 0.05f, -h.z), Vec3(h.x - 0.02f, h.y - 0.015f, h.z - 0.03f), 0.012f);
        for (int s = -1; s <= 1; s += 2) {
            w.box(Vec3(s * (h.x - 0.012f) - 0.012f, -0.2f * h.y, -h.z), Vec3(s * (h.x - 0.012f) + 0.012f, h.y, h.z));
            own(ShellLook::Trim, kTrim).box(Vec3(s * 0.6f * h.x - 0.012f, -h.y, -0.4f * h.z), Vec3(s * 0.6f * h.x + 0.012f, h.y - 0.04f, h.z));
        }
    }
    void tailgate() {
        cell = 0.25f;                      // it is seen curved
        const Vec3 h = p.half;
        const bool raked = std::fabs(p.rot.x) > 0.01f;
        const bool own_ = !sh.carLike;                    // a tipper's
        if (raked) {
            std::vector<Poly> hole;
            for (int c : sh.children(id)) if (sh.part(c).kind == PartKind::RearWindow) {
                const PartDef& g = sh.part(c);
                const Vec3 m = rotate(inverse(p.rot), g.center - p.center);
                hole.push_back(rectPoly(m.x - g.half.x + 0.012f, m.x + g.half.x - 0.012f, m.y - g.half.y + 0.012f, m.y + g.half.y - 0.012f));
            }
            const float z = -h.z + 0.005f;
            flat(own(ShellLook::Paint, paint), rectPoly(-h.x, h.x, -h.y, h.y), hole, [=](float u, float v) { return Vec3(u, v, z - 0.02f * (1.0f - sq(u / h.x))); }, Vec3(0, 0, -1), 0.035f, kTrim);
            own(ShellLook::Trim, Vec3(0.55f, 0.55f, 0.50f)).box(Vec3(-0.26f, -0.80f * h.y, z - 0.035f), Vec3(0.26f, -0.80f * h.y + 0.11f, z - 0.015f));
            return;
        }
        const Vec3 col = own_ ? kTub : paint;
        own(ShellLook::Paint, col).box(Vec3(-h.x, -h.y, -0.5f * h.z), Vec3(h.x, h.y, h.z), 0.01f);
        const int n = own_ ? 4 : 1;
        for (int k = 0; k <= n; ++k) {
            const float x = lerpf(-h.x + 0.05f, h.x - 0.05f, (float)k / n);
            own(ShellLook::Paint, col).box(Vec3(x - 0.045f, -h.y + 0.01f, -h.z), Vec3(x + 0.045f, h.y - 0.01f, 0));
        }
        for (float y : { -0.8f * h.y, 0.8f * h.y }) own(ShellLook::Paint, col).box(Vec3(-h.x + 0.01f, y - 0.04f, -h.z), Vec3(h.x - 0.01f, y + 0.04f, 0));
    }
    void door() {
        const Vec3 h = p.half;
        if (h.z < h.x) {
            // One leaf of a pair across the back: its lock bars stand proud.
            const bool cargo = sh.cab < 0 || p.parent != sh.cab;
            if (!cargo) {
                // A van's: let into its back, however that leans.
                const Shape& q = sh;
                auto back = [&q](float y) {
                    float z = 1.0e9f;
                    for (size_t i = 0; i < q.side.size(); ++i) {
                        const P2 &a = q.side[i], &b = q.side[(i + 1) % q.side.size()];
                        if ((a.v - y) * (b.v - y) <= 0.0f && a.v != b.v) z = std::min(z, lerpf(a.u, b.u, (y - a.v) / (b.v - a.v)));
                    }
                    return z;
                };
                // ... and no wider than it where it draws in towards the roof.
                auto edge = [&](float y) { return q.sideX(y) * q.taper(back(y)) - 0.03f; };
                const float ym = clampf(q.belt, lo.y, hi.y), w0 = edge(lo.y), wm = edge(ym), w1 = edge(hi.y);
                const Poly body = hullPoly({ { -w0, lo.y }, { w0, lo.y }, { wm, ym }, { w1, hi.y }, { -w1, hi.y }, { -wm, ym } });
                flat(pen(ShellLook::Paint, paint), clipPoly(rectPoly(lo.x, hi.x, lo.y, hi.y), body), {}, [=](float u, float v) { return Vec3(u, v, back(v) - 0.003f); }, Vec3(0, 0, -1), 0.05f, kTrim);
                if (p.center.x > 0.0f) {
                    const float y = p.center.y - 0.15f * h.y, z = back(y);
                    pen(ShellLook::Trim, kTrim).box(Vec3(lo.x + 0.04f, y - 0.014f, z - 0.018f), Vec3(lo.x + 0.18f, y + 0.014f, z), 0.006f);
                }
                return;
            }
            own(ShellLook::Paint, boxColour()).box(Vec3(-h.x, -h.y, -0.45f * h.z), h, 0.008f);
            for (float x : { -0.45f, 0.45f }) {
                own(ShellLook::Metal, kSteel).tube(Vec3(x * h.x, -0.97f * h.y, -0.8f * h.z), Vec3(x * h.x, 0.97f * h.y, -0.8f * h.z), 0.014f, -1, 8);
                own(ShellLook::Metal, kSteel).box(Vec3(x * h.x - 0.015f, -0.35f * h.y, -h.z), Vec3(x * h.x + 0.22f, -0.35f * h.y + 0.035f, -0.7f * h.z));
            }
            return;
        }
        const int s = p.center.x < 0 ? -1 : 1;
        const Shape& q = sh;
        const auto at = [=, &q](float u, float v) { return q.sideAt(s, u, v, 0.004f); };
        const Vec3 out((float)s, 0, 0);
        // A door that reaches into a wheel arch is cut round it, as the wing is.
        flat(pen(ShellLook::Paint, paint), insetPoly(q.doorHole(id), kShut), arches(), at, out, std::min(0.055f, 1.4f * h.x), kTrim);
        const int w = q.windowOf(id);
        if (w >= 0) flat(pen(ShellLook::Paint, paint), insetPoly(q.frameHole(id), kShut), { q.window(w) }, at, out, 0.03f, kTrim);
        // The handle at the latch.
        const float z = lo.z + 0.13f, y = std::min(hi.y, q.belt) - 0.12f;
        const Vec3 a = at(z, y);
        pen(ShellLook::Trim, kTrim).box(Vec3(a.x - 0.012f, y - 0.014f, z - 0.075f), Vec3(a.x + 0.012f, y + 0.014f, z + 0.075f), 0.008f);
    }
    void slideDoor() {
        const int s = p.center.x < 0 ? -1 : 1;
        const Shape& q = sh;
        const float zm = p.center.z, m = 0.06f, yg0 = lo.y + 0.22f;
        const auto at = [=, &q](float u, float v) { return q.sideAt(s, u, v, 0.004f); };
        const Vec3 out((float)s, 0, 0);
        const std::vector<Poly> glass = { rectPoly(lo.z + m, zm - 0.5f * m, yg0, hi.y - 0.10f), rectPoly(zm + 0.5f * m, hi.z - m, yg0, hi.y - 0.10f) };
        flat(pen(ShellLook::Trim, kTrim), rectPoly(lo.z, hi.z, lo.y, hi.y), glass, at, out, 0.04f, kTrim);
        for (const Poly& g : glass) flat(pen(ShellLook::Glass, kGlass), g, {}, [=, &q](float u, float v) { return q.sideAt(s, u, v, -0.012f); }, out, 0.008f, kGlass);
    }
    void rollDoor() {
        PanelPen m = own(ShellLook::Metal, kBright);
        // Narrow enough to go round the bend of its track.
        const int n = std::max(3, (int)std::lround(2.0f * p.half.y / 0.17f));
        for (int k = 0; k < n; ++k) {
            const float y0 = lerpf(-p.half.y, p.half.y, (float)k / n), y1 = lerpf(-p.half.y, p.half.y, (float)(k + 1) / n);
            m.box(Vec3(-p.half.x, y0 + 0.004f, -p.half.z), Vec3(p.half.x, y1 - 0.004f, p.half.z), 0.012f);
        }
        own(ShellLook::Trim, kTrim).box(Vec3(-0.12f, -p.half.y + 0.06f, -p.half.z - 0.012f), Vec3(0.12f, -p.half.y + 0.10f, -p.half.z + 0.01f));
    }
    void bumper() {
        const Vec3 h = p.half;
        const int s = p.kind == PartKind::BumperFront ? 1 : -1;
        const bool car = p.material == PartMaterial::Plastic || sh.carLike;
        const float depth = std::min(h.z, 0.05f), back = car ? 2.0f * (h.z - depth) + 0.05f : 0.0f;
        // Across, and round the corners back to the wheel arch (or a hand's
        // breadth, where there is nothing to meet).
        const AxleDef& a = s > 0 ? d.axles.front() : d.axles.back();
        const float corner = p.center.z + s * (h.z - depth - back), room = s * (corner - a.z) - sh.archR(a) - 0.03f;
        // A steel bar is as wide as it is; a plastic one covers the corners.
        const bool cover = sh.carLike && d.cls != VehicleClass::Pickup;
        const float wrap = clampf(room, 0.0f, cover ? 0.60f : 0.08f);
        auto wide = [&](float z) { return (cover ? sh.sideX(p.center.y + h.y) * sh.taper(z) + 0.02f : h.x) - depth; };
        std::vector<Vec3> path;
        for (int k = 0; k <= 3 && wrap > 0.05f; ++k) { const float z = corner - s * wrap * (1.0f - (float)k / 4); path.push_back(Vec3(-wide(z), p.center.y, z)); }
        for (int k = 0; k <= 14; ++k) {
            const float t = lerpf(-1.0f, 1.0f, (float)k / 14), bend = saturate((std::fabs(t) - 0.62f) / 0.38f);
            path.push_back(Vec3(t * wide(corner), p.center.y, p.center.z + s * (h.z - depth - back * bend * bend)));
        }
        for (int k = 3; k >= 0 && wrap > 0.05f; --k) { const float z = corner - s * wrap * (1.0f - (float)k / 4); path.push_back(Vec3(wide(z), p.center.y, z)); }
        // A sharp corner is bent over a hand's breadth, not folded.
        std::vector<Vec3> bent;
        for (size_t k = 0; k < path.size(); ++k) {
            if (k == 0 || k + 1 == path.size()) { bent.push_back(path[k]); continue; }
            const Vec3 u = path[k - 1] - path[k], v = path[k + 1] - path[k];
            const float lu = length(u), lv = length(v), r = std::min(0.08f, 0.45f * std::min(lu, lv));
            if (dot(u, v) < -0.8f * lu * lv) { bent.push_back(path[k]); continue; }
            const Vec3 a1 = u * (r / lu), b1 = v * (r / lv);
            for (const Vec3& at : { a1, (a1 + b1) * 0.29f, b1 }) bent.push_back(path[k] + at);
        }
        path = bent;
        const Vec3 col = d.cls == VehicleClass::Car || d.cls == VehicleClass::Bus || d.cls == VehicleClass::Truck ? paint : kTrim;
        pen(ShellLook::Paint, col).sweep(path, Vec3(0, 1, 0), roundedRect(h.y, depth, 0.04f));
        // The dark opening low in a front one, a plate on either.
        if (s > 0) pen(ShellLook::Trim, kTrim).box(p.center + Vec3(-0.5f * h.x, -0.62f * h.y, h.z - 0.02f), p.center + Vec3(0.5f * h.x, 0.05f * h.y, h.z + 0.004f), 0.01f);
        else pen(ShellLook::Trim, kTrim).box(p.center + Vec3(-0.92f * h.x * 0.8f, -h.y, -h.z + 0.01f), p.center + Vec3(0.92f * h.x * 0.8f, -0.55f * h.y, -h.z - 0.004f + 0.05f), 0.01f);
    }
    void fender() {
        cell = 0.22f;                      // it is seen curved
        const int s = p.center.x < 0 ? -1 : 1;
        const Shape& q = sh;
        if (p.half.x > 0.15f) {
            // A truck's wing: a band over the wheel and the lamp's housing ahead of it.
            const AxleDef& a = d.axles.front();
            const float r = std::min(q.archR(a), std::min(hi.y - a.tyreRadius - 0.02f, p.half.z)), x = p.center.x, w = p.half.x;
            std::vector<Vec3> arc;
            const float foot = std::max(-0.12f, std::asin(clampf((lo.y - a.tyreRadius) / r, -1.0f, 0.9f)));
            for (int k = 0; k <= 12; ++k) { const float g = lerpf(foot, PI - std::max(foot, 0.25f), (float)k / 12); arc.push_back(Vec3(x, a.tyreRadius + r * std::sin(g), a.z + r * std::cos(g))); }
            pen(ShellLook::Paint, paint).sweep(arc, Vec3(1, 0, 0), roundedRect(w - 0.005f, 0.025f, 0.02f));
            const float zf = hi.z, zb = a.z + 0.72f * r;
            flat(pen(ShellLook::Paint, paint), hullPoly({ { zb, a.tyreRadius + 0.70f * r }, { zf, lo.y + 0.18f }, { zf, a.tyreRadius + 0.72f * r }, { a.z + 0.2f * r, a.tyreRadius + r } }), { roundPoly(a.z, a.tyreRadius, r, 20) },
                 [=](float u, float v) { return Vec3(x + s * (w - 0.01f), v, u); }, Vec3((float)s, 0, 0), 0.02f, kTrim);
            flat(pen(ShellLook::Paint, paint), rectPoly(x - w + 0.01f, x + w - 0.01f, lo.y + 0.18f, a.tyreRadius + 0.72f * r), {}, [=](float u, float v) { return Vec3(u, v, zf - 0.002f); }, Vec3(0, 0, 1), 0.02f, kTrim);
            const float yt = a.tyreRadius + 0.72f * r, ya = a.tyreRadius + r, za = a.z + 0.2f * r;
            flat(pen(ShellLook::Paint, paint), rectPoly(x - w + 0.01f, x + w - 0.01f, za, zf), {}, [=](float u, float v) { return Vec3(u, lerpf(ya, yt, sq((v - za) / (zf - za))), v); }, Vec3(0, 1, 0), 0.02f, kTrim);
            return;
        }
        Poly wall = rectPoly(lo.z, hi.z, lo.y, hi.y + 0.05f);
        if (q.hood >= 0) { const Vec3 f = q.hoodEnd(true), b = q.hoodEnd(false); wall = halfPoly(wall, { f.z, f.y - 0.004f }, { b.z, b.y - 0.004f }); }
        flat(pen(ShellLook::Paint, paint), wall, arches(), [=, &q](float u, float v) { return q.sideAt(s, u, v); }, Vec3((float)s, 0, 0), 0.015f, kTrim);
        flares(s, lo.z - 0.3f, hi.z);
    }
    void mirror() {
        const Vec3 h = p.half;
        const int s = p.center.x < 0 ? -1 : 1;
        own(ShellLook::Trim, kTrim).box(Vec3(s > 0 ? -0.55f * h.x : -h.x, -h.y, -0.8f * h.z), Vec3(s > 0 ? h.x : 0.55f * h.x, h.y, h.z), 0.45f * std::min(h.x, h.z));
        own(ShellLook::Glass, Vec3(0.30f, 0.34f, 0.38f)).box(Vec3(s > 0 ? -0.35f * h.x : -0.85f * h.x, -0.85f * h.y, -0.95f * h.z), Vec3(s > 0 ? 0.85f * h.x : 0.35f * h.x, 0.85f * h.y, -0.7f * h.z));
        for (float y : { -0.55f, 0.55f }) {
            if (h.y < 0.15f && y > 0) continue;
            own(ShellLook::Trim, kTrim).tube(Vec3(-s * 0.4f * h.x, y * h.y, 0), Vec3(-s * (h.x + 0.05f), y * h.y, 0), 0.016f, -1, 8);
        }
    }
    void grille() {
        const Vec3 h = p.half;
        own(ShellLook::Trim, kTrim).box(h * -1.0f, Vec3(h.x, h.y, 0.0f));
        const int n = std::max(3, (int)std::lround(2.0f * h.y / 0.075f));
        const Vec3 col = d.cls == VehicleClass::Tractor || d.cls == VehicleClass::Pickup ? kBright : kSteel;
        for (int k = 0; k < n; ++k) {
            const float y = lerpf(-h.y, h.y, ((float)k + 0.5f) / n);
            own(ShellLook::Metal, col).box(Vec3(-h.x, y - 0.012f, -0.4f * h.z), Vec3(h.x, y + 0.012f, h.z));
        }
        for (int s = -1; s <= 1; s += 2) own(ShellLook::Metal, col).box(Vec3(s > 0 ? h.x - 0.03f : -h.x, -h.y, -h.z), Vec3(s > 0 ? h.x : -h.x + 0.03f, h.y, h.z));
    }
    void sideSkirt() {
        const Vec3 h = p.half;
        const int s = p.center.x < 0 ? -1 : 1;
        for (float y : { -0.80f, -0.30f, 0.20f }) own(ShellLook::Metal, kBright).box(Vec3(-h.x, y * h.y - 0.05f, -h.z), Vec3(h.x, y * h.y + 0.05f, h.z), 0.008f);
        for (float z : { -0.75f, 0.0f, 0.75f }) own(ShellLook::Metal, kRail).box(Vec3(s > 0 ? -h.x - 0.03f : h.x - 0.005f, -0.85f * h.y, z * h.z - 0.03f), Vec3(s > 0 ? -h.x + 0.005f : h.x + 0.03f, h.y, z * h.z + 0.03f));
    }
    void underrun() {
        const Vec3 h = p.half;
        const float t = std::min(0.075f, h.y);
        own(ShellLook::Metal, kBright).box(Vec3(-h.x, -h.y, -h.z), Vec3(h.x, -h.y + 2.0f * t, h.z), 0.015f);
        const int root = p.parent;
        const float up = std::max(h.y, root >= 0 ? sh.part(root).center.y - p.center.y : h.y), x = std::min(0.40f, 0.4f * h.x);
        for (int s = -1; s <= 1; s += 2) own(ShellLook::Metal, kRail).box(Vec3(s * x - 0.035f, -h.y + t, 0), Vec3(s * x + 0.035f, up, h.z + 0.03f));
        for (int s = -1; s <= 1; s += 2) own(ShellLook::Lens, kRed).box(Vec3(s * 0.35f * h.x - 0.06f, -h.y + t - 0.02f, -h.z - 0.006f), Vec3(s * 0.35f * h.x + 0.06f, -h.y + t + 0.02f, -h.z + 0.01f));
    }

    // ---- glass, light ----
    void pane() {
        cell = 0.25f;                      // it is seen curved
        const Vec3 h = p.half;
        const Vec3 mid = sh.cab >= 0 ? sh.part(sh.cab).center : Vec3();
        const float s = dot(rotate(p.rot, Vec3(0, 0, 1)), p.center - mid) < 0 ? -1.0f : 1.0f;
        const float bow = p.kind == PartKind::Windscreen ? 0.03f : 0.015f;
        flat(own(ShellLook::Glass, kGlass), rectPoly(-h.x, h.x, -h.y, h.y), {}, [=](float u, float v) { return Vec3(u, v, s * (h.z + bow * (1.0f - sq(u / h.x)))); }, Vec3(0, 0, s), 0.008f, kGlass);
    }
    void sideWindow() {
        const int s = p.center.x < 0 ? -1 : 1;
        const Shape& q = sh;
        flat(pen(ShellLook::Glass, kGlass), q.window(id), {}, [=, &q](float u, float v) { return q.sideAt(s, u, v, -0.008f); }, Vec3((float)s, 0, 0), 0.006f, kGlass);
    }
    void lamp(const Vec3& col) {
        const Vec3 h = p.half;
        const int s = p.kind == PartKind::HeadLamp ? 1 : -1;
        const float r = 0.35f * std::min(h.x, std::min(h.y, h.z));
        own(ShellLook::Trim, kTrim).box(Vec3(-h.x, -h.y, s > 0 ? -h.z : 0.0f), Vec3(h.x, h.y, s > 0 ? 0.0f : h.z), 0.0f);
        own(ShellLook::Lens, col).box(Vec3(-h.x, -h.y, s > 0 ? -0.05f * h.z : -h.z), Vec3(h.x, h.y, s > 0 ? h.z : 0.05f * h.z), r);
    }

    // ---- inside ----
    void seat() {
        cell = kWhole;
        const Vec3 h = p.half;
        const int rows = h.z > 0.5f ? std::max(1, (int)std::lround(2.0f * h.z / 0.78f)) : 1, across = std::max(1, (int)std::lround(2.0f * h.x / 0.50f));
        PanelPen c = own(ShellLook::Cloth, kCloth);
        for (int k = 0; k < rows; ++k) {
            const float z0 = lerpf(-h.z, h.z, (float)k / rows), pitch = rows > 1 ? 0.62f : 2.0f * h.z, w = h.x;
            c.box(Vec3(-w, -0.45f * h.y, z0 + 0.12f), Vec3(w, -0.12f * h.y, z0 + pitch), 0.05f);
            own(ShellLook::Trim, kTrim).box(Vec3(-0.7f * w, -h.y, z0 + 0.2f), Vec3(0.7f * w, -0.42f * h.y, z0 + 0.8f * pitch));
            PanelPen b = own(ShellLook::Cloth, kCloth);
            b.o = p.center + rotate(p.rot, Vec3(0, -0.2f * h.y, z0 + 0.14f + 0.12f * h.y));
            b.q = p.rot * Quat::rotX(-0.12f);
            b.box(Vec3(-w, -0.1f * h.y, -0.06f), Vec3(w, 0.92f * h.y, 0.06f), 0.05f);
            for (int a = 0; a < across; ++a) {
                const float x = lerpf(-w, w, ((float)a + 0.5f) / across);
                b.box(Vec3(x - 0.12f, 0.95f * h.y, -0.05f), Vec3(x + 0.12f, 1.19f * h.y, 0.05f), rows > 1 ? 0.0f : 0.04f);
            }
        }
    }
    void steerWheel() {
        // Its axis is the box's thin side.
        const Vec3 h = p.half;
        const Vec3 ax = h.z <= h.y ? Vec3(0, 0, 1) : Vec3(0, 1, 0), up = h.z <= h.y ? Vec3(0, 1, 0) : Vec3(0, 0, 1);
        const float r = h.x - 0.014f;
        std::vector<Vec3> ring;
        for (int k = 0; k < 20; ++k) { const float a = TWO_PI * (float)k / 20; ring.push_back(Vec3(r * std::cos(a), 0, 0) + up * (r * std::sin(a))); }
        own(ShellLook::Trim, kTrim).sweep(ring, ax, roundPoly(0, 0, 0.014f, 6), true);
        for (float a : { 0.0f, PI, -HALF_PI }) own(ShellLook::Trim, kTrim).tube(Vec3(), Vec3(r * std::cos(a), 0, 0) + up * (r * std::sin(a)), 0.012f, -1, 6);
        own(ShellLook::Trim, kTrim).tube(ax * -0.02f, ax * 0.02f, 0.05f, -1, 10);
    }

    // ---- couplings, axles, legs ----
    void hitch() {
        const Vec3 h = p.half;
        if (h.x < 0.12f) { own(ShellLook::Metal, kSteel).box(h * -1.0f, h, 0.02f); return; }
        own(ShellLook::Metal, kRail).box(Vec3(-h.x, 0.3f * h.y, -h.z), h);
        own(ShellLook::Metal, kBright).tube(Vec3(0, 0.3f * h.y, 0), Vec3(0, -h.y, 0), 0.045f, 0.036f);
    }
    void fifthWheel() {
        const Vec3 h = p.half;
        const float r = std::min(h.x, h.z);
        PanelPen m = own(ShellLook::Metal, kSteel);
        // Horseshoe: the throat opens to the rear and lets the pin in.
        flat(m, roundPoly(0, 0, r, 20), { hullPoly({ { -0.05f, 0.03f }, { 0.05f, 0.03f }, { 0.24f, -r - 0.05f }, { -0.24f, -r - 0.05f } }) }, [=](float u, float v) { return Vec3(u, h.y, v); }, Vec3(0, 1, 0), 0.05f, kRail);
        for (int s = -1; s <= 1; s += 2) own(ShellLook::Metal, kRail).box(Vec3(s * 0.32f - 0.05f, -h.y, -0.18f), Vec3(s * 0.32f + 0.05f, h.y - 0.045f, 0.18f));
    }
    void axle() {
        const Vec3 h = p.half;
        const AxleDef* a = nullptr;
        for (const AxleDef& x : d.axles) if (!a || std::fabs(x.z - p.center.z) < std::fabs(a->z - p.center.z)) a = &x;
        const float r = std::min(h.y, h.z);
        PanelPen m = own(ShellLook::Metal, kRail);
        m.tube(Vec3(-h.x, 0, 0), Vec3(h.x, 0, 0), (a && a->driven ? 0.5f : 0.7f) * r);
        if (a && a->driven) { m.tube(Vec3(-1.3f * r, 0, 0), Vec3(0, 0, 0), 0.45f * r, r, 16); m.tube(Vec3(0, 0, 0), Vec3(1.3f * r, 0, 0), r, 0.45f * r, 16); }
        for (int s = -1; s <= 1; s += 2) m.tube(Vec3(s * (h.x - 0.06f), 0, 0), Vec3(s * h.x, 0, 0), r, -1, 16);
    }
    void legs() {
        const Vec3 h = p.half;
        PanelPen m = own(ShellLook::Metal, kSteel);
        for (int s = -1; s <= 1; s += 2) {
            const float x = s * (h.x - 0.09f);
            m.box(Vec3(x - 0.06f, -0.1f * h.y, -0.06f), Vec3(x + 0.06f, h.y, 0.06f));
            m.box(Vec3(x - 0.045f, -0.95f * h.y, -0.045f), Vec3(x + 0.045f, 0.0f, 0.045f));
            m.box(Vec3(x - 0.09f, -h.y, -h.z), Vec3(x + 0.09f, -h.y + 0.03f, h.z));
        }
        m.tube(Vec3(-h.x + 0.1f, 0.35f * h.y, 0), Vec3(h.x - 0.1f, 0.35f * h.y, 0), 0.03f);
        for (int s = -1; s <= 1; s += 2) m.tube(Vec3(s * (h.x - 0.1f), 0.1f * h.y, 0), Vec3(0, 0.9f * h.y, 0), 0.022f, -1, 8);
    }
    void tank() { own(ShellLook::Metal, kBright).tube(Vec3(0, 0, -p.half.z), Vec3(0, 0, p.half.z), std::min(p.half.x, p.half.y), -1, 24); }

    void make() {
        switch (p.kind) {
        case PartKind::Frame: d.frame == FrameKind::Unibody ? floorPan() : ladder(); break;
        case PartKind::FrontEnd: frontEnd(); break;
        case PartKind::Cabin: cabin(); break;
        case PartKind::RearEnd: rearEnd(); break;
        case PartKind::CargoBox: cargoBox(); break;
        case PartKind::FlatBed: flatBed(); break;
        case PartKind::Tank: tank(); break;
        case PartKind::Engine: engine(); break;
        case PartKind::Gearbox: gearbox(); break;
        case PartKind::Radiator: radiator(); break;
        case PartKind::Battery: battery(); break;
        case PartKind::FuelTank: fuelTank(); break;
        case PartKind::Hood: hood(); break;
        case PartKind::Trunk: trunk(); break;
        case PartKind::Tailgate: tailgate(); break;
        case PartKind::Door: door(); break;
        case PartKind::SlideDoor: slideDoor(); break;
        case PartKind::RollDoor: rollDoor(); break;
        case PartKind::Spoiler: spoiler(); break;
        case PartKind::BumperFront:
        case PartKind::BumperRear: bumper(); break;
        case PartKind::Fender: fender(); break;
        case PartKind::Mirror: mirror(); break;
        case PartKind::Grille: grille(); break;
        case PartKind::SideSkirt: sideSkirt(); break;
        case PartKind::UnderrunBar: underrun(); break;
        case PartKind::Windscreen:
        case PartKind::RearWindow: pane(); break;
        case PartKind::SideWindow: sideWindow(); break;
        case PartKind::HeadLamp: lamp(kLight); break;
        case PartKind::TailLamp: lamp(kRed); break;
        case PartKind::Indicator: lamp(kAmber); break;
        case PartKind::Seat: seat(); break;
        case PartKind::SteerWheel: steerWheel(); break;
        case PartKind::Hitch: hitch(); break;
        case PartKind::FifthWheel: fifthWheel(); break;
        case PartKind::Axle: axle(); break;
        case PartKind::LandingGear: legs(); break;
        // A motorcycle's own: nothing plain to show yet, a model fills the slot.
        case PartKind::Fork: case PartKind::SwingArm: case PartKind::Handlebar: case PartKind::Footpeg:
        case PartKind::Fairing: case PartKind::Exhaust: case PartKind::Chain:
        case PartKind::Count: break;
        }
    }
};

std::vector<PanelMesh> finish(Pens& p) {
    std::vector<PanelMesh> out;
    for (PanelMesh& m : p.meshes) {
        if (m.mesh.idx.empty()) continue;
        orientToNormals(m.mesh.verts.data(), m.mesh.verts.size(), m.mesh.idx.data(), m.mesh.idx.size());
        uvTangents(m.mesh);
        // A picture reads the right way round from where it is seen: u to the
        // right, v down, on the left side of the vehicle as on the right.
        for (SimpleVertex& v : m.mesh.verts) {
            if (v.tan[3] > 0) continue;
            v.uv[0] = -v.uv[0];
            for (int k = 0; k < 3; ++k) v.tan[k] = (int8_t)-v.tan[k];
            v.tan[3] = 127;
        }
        out.push_back(std::move(m));
    }
    return out;
}

} // namespace

std::vector<PanelMesh> plainPart(const VehicleDef& d, int part, const Vec3& paint) {
    Panels p(d, part, paint);
    p.make();
    return finish(p);
}

std::vector<PanelMesh> plainWheel(const VehicleDef& d, int station) {
    const AxleDef& a = d.axleAt(station);
    Pens out;
    const float w = a.tyreWidth, R = a.tyreRadius;
    const bool heavy = a.dual || a.ratedLoad > 2500.0f;
    const float rim = R * (heavy ? 0.57f : 0.66f), b = 0.5f * w;
    auto tyre = [&](float x) {
        const std::vector<P2> cut = { { -0.80f * b, rim }, { -b, 0.5f * (rim + R) }, { -0.88f * b, 0.965f * R }, { -0.66f * b, R }, { 0.66f * b, R }, { 0.88f * b, 0.965f * R }, { b, 0.5f * (rim + R) }, { 0.80f * b, rim } };
        out.pen(ShellLook::Rubber, kTyre, Vec3(x, 0, 0)).lathe(cut, 24);
        // The barrel, from the outer lip through to the inner.
        out.pen(ShellLook::Metal, kSteel, Vec3(x, 0, 0)).lathe({ { 0.84f * b, rim + 0.004f }, { 0.84f * b, rim - 0.012f }, { -0.84f * b, rim - 0.012f }, { -0.84f * b, rim + 0.004f } }, 24);
    };
    if (a.dual) {
        const float off = 0.5375f * w;
        tyre(off);
        tyre(-off);
        // The outer rim is dished in to the hub, between the pair.
        PanelPen m = out.pen(ShellLook::Metal, kSteel);
        m.lathe({ { off - 0.10f * b, rim - 0.012f }, { off - 0.72f * b, 0.55f * rim }, { off - 0.72f * b, 0 } }, 24);
        m.lathe({ { off - 0.80f * b, 0 }, { off - 0.74f * b, 0.55f * rim }, { off - 0.12f * b, rim - 0.012f } }, 24);
        m.lathe({ { off - 0.72f * b, 0.36f * rim }, { off + 0.20f * b, 0.30f * rim }, { off + 0.25f * b, 0 } }, 14);
    } else if (heavy) {
        tyre(0);
        // A steered or trailer wheel is the same rim the other way out.
        PanelPen m = out.pen(ShellLook::Metal, kSteel);
        m.lathe({ { 0.20f * b, rim - 0.012f }, { 0.60f * b, 0.70f * rim }, { 0.62f * b, 0.38f * rim }, { 0.92f * b, 0.34f * rim }, { 0.92f * b, 0 } }, 24);
        m.lathe({ { 0.10f * b, 0 }, { 0.18f * b, rim - 0.012f } }, 24);
    } else {
        tyre(0);
        out.pen(ShellLook::Trim, kTrim).lathe({ { 0.25f * b, rim - 0.012f }, { 0.25f * b, 0 } }, 24);
        out.pen(ShellLook::Trim, kTrim).lathe({ { 0.05f * b, 0 }, { 0.10f * b, rim - 0.012f } }, 24);
        PanelPen m = out.pen(ShellLook::Metal, kBright);
        m.lathe({ { 0.25f * b, 0.24f * rim }, { 0.66f * b, 0.20f * rim }, { 0.66f * b, 0 } }, 14);
        for (int k = 0; k < 5; ++k) {
            PanelPen s = m;
            s.q = Quat::rotX(TWO_PI * (float)k / 5);
            s.box(Vec3(0.28f * b, 0.12f * rim, -0.13f * rim), Vec3(0.68f * b, rim - 0.01f, 0.13f * rim), 0.008f);
        }
    }
    if (heavy) for (int k = 0; k < 10; ++k) {
        const float g = TWO_PI * (float)k / 10, r = 0.47f * rim, x = a.dual ? 0.5375f * w - 0.72f * b : 0.605f * b;
        const Vec3 c(x, r * std::cos(g), r * std::sin(g));
        out.pen(ShellLook::Metal, kRail).tube(c, c + Vec3(0.025f, 0, 0), 0.014f, -1, 4);
    }
    return finish(out);
}

Vec3 rollTrack(const PartDef& door, float y) {
    const float r = kRollBend, past = y - (door.center.y + door.half.y), a = clampf(past / r, 0.0f, HALF_PI);
    return Vec3(door.center.x, std::min(y, door.center.y + door.half.y) + r * std::sin(a), door.center.z + r * (1.0f - std::cos(a)) + std::max(past - HALF_PI * r, 0.0f));
}

float panelCell(const VehicleDef& d) { return clampf(d.length / 16.0f, 0.30f, 0.60f); }

Vec3 usualPaint(const VehicleDef& d) {
    switch (d.cls) {
    case VehicleClass::Car: return Vec3(0.46f, 0.07f, 0.06f);
    case VehicleClass::Suv: return Vec3(0.12f, 0.20f, 0.17f);
    case VehicleClass::Pickup: return Vec3(0.10f, 0.19f, 0.34f);
    case VehicleClass::Van: return Vec3(0.72f, 0.73f, 0.72f);
    case VehicleClass::Truck: return Vec3(0.11f, 0.28f, 0.44f);
    case VehicleClass::Tractor: return Vec3(0.42f, 0.06f, 0.05f);
    case VehicleClass::Bus: return Vec3(0.74f, 0.50f, 0.08f);
    case VehicleClass::Motorcycle:
    case VehicleClass::Trailer:
    case VehicleClass::Count: break;
    }
    return kBody;
}

} // namespace pm
