// =============================================================================
//  carriage_walk.h - the figures of FigureShape on their feet, with and without
//  the layer of anim/Carriage.h. Shared by carriage_test.cpp and carriage_view.cpp.
//
//  figureOf(): the mesh of today wears the figure through BodyFit, with the flesh of
//  the plan taken to the shape (wearShape). Needs no files.
//  realOf(): the new body of forge/lib/anatomy, from the file carriage_bake wrote.
// =============================================================================
#pragma once
#include <memory>
#include "../src/anim/Alive.h"
#include "../src/anim/Carriage.h"
#include "../src/game/Fitness.h"
#include "carriage_body.h"
#include "skeleton_gait.h"

namespace pm {

// ---------------------------------------------------------------------------
//  Skin against skin, on the triangles themselves. A ray straight ahead from a point
//  of the arm crosses trunk and thighs an odd number of times when it starts inside.
//  The upper half of the upper arm is left out: it grows out of the trunk.
// ---------------------------------------------------------------------------
struct RealBody {
    BakedBody file;
    std::vector<int> arm[2], sole[2], body;          // vertices: arm from half way down, trunk and thighs
    std::vector<uint32_t> hull[3];                    // triangles: left leg, right leg, trunk
    std::vector<int> leg[2];                          // vertices of the legs under the groin

    bool load(const std::string& path, const HumanRig& ref) {
        if (!file.load(path)) return false;
        std::vector<int> part(file.verts.size(), -1);
        const float half = 0.5f * (ref.skel.bindWorldPos[(size_t)ref.upperarm[0]].y + ref.skel.bindWorldPos[(size_t)ref.lowerarm[0]].y);
        const float groin = ref.skel.bindWorldPos[(size_t)ref.thigh[0]].y - 0.10f;
        for (uint32_t i = 0; i < file.skin; ++i) {
            const BakedVert& v = file.verts[i];
            int m = 0; for (int k = 1; k < 4; ++k) if (v.weight[k] > v.weight[m]) m = k;
            const int b = v.bone[m];
            for (int s = 0; s < 2; ++s) {
                if (b == ref.lowerarm[s] || b == ref.hand[s] || b == ref.handEnd[s] || (b == ref.upperarm[s] && v.pos.y < half)) { arm[s].push_back((int)i); part[i] = 9; }
                if ((b == ref.foot[s] || b == ref.toe[s]) && v.pos.y < 0.012f) sole[s].push_back((int)i);
                if (b == ref.thigh[s] || b == ref.calf[s]) { part[i] = s; if (v.pos.y < groin) leg[s].push_back((int)i); }
            }
            if (b == ref.pelvis || b == ref.spine1 || b == ref.spine2 || b == ref.chest) part[i] = 2;
            if (part[i] >= 0 && part[i] < 3) body.push_back((int)i);
        }
        for (size_t t = 0; t + 2 < file.tris.size(); t += 3) {
            const uint32_t* q = &file.tris[t];
            if (q[0] >= file.skin) continue;
            const int a = part[q[0]], b = part[q[1]], c = part[q[2]];
            if (a < 0 || b < 0 || c < 0 || a == 9 || b == 9 || c == 9) continue;
            hull[a].insert(hull[a].end(), q, q + 3);
        }
        return true;
    }
};

struct SkinMeasure { float armIn = 0, gap = 9, legIn = 0; Vec3 where; };

class SkinSolid {
public:
    std::vector<Vec3> at;                             // every vertex in the world
    void pose(const RealBody& b, const std::vector<Mat4>& m) {
        at.resize(b.file.verts.size());
        for (size_t i = 0; i < b.file.skin; ++i) {
            const BakedVert& v = b.file.verts[i]; Vec3 p(0, 0, 0);
            for (int k = 0; k < 4; ++k) if (v.weight[k]) p += transformPoint(m[v.bone[k]], v.pos) * ((float)v.weight[k] / 255.0f);
            at[i] = p;
        }
    }
    // `right`, `ahead`: the way the hips look.
    SkinMeasure measure(const RealBody& b, const Vec3& hips, const Vec3& right, const Vec3& ahead) {
        m_o = hips; m_x = right; m_z = ahead;
        SkinMeasure r;
        for (int k = 0; k < 3; ++k) fill(k, b.hull[k]);
        for (int s = 0; s < 2; ++s) {
            for (size_t i = 0; i < b.arm[s].size(); i += 3) {
                const Vec3& p = at[(size_t)b.arm[s][i]];
                bool in = false; for (int k = 0; k < 3; ++k) in = in || odd(k, p);
                const float d = nearest(b.body, p, in ? 1 : 2);
                if (in) { if (d > r.armIn) { r.armIn = d; r.where = p; } r.gap = 0; }
                else r.gap = std::min(r.gap, d);
            }
            for (size_t i = 0; i < b.leg[s].size(); i += 4) {
                const Vec3& p = at[(size_t)b.leg[s][i]];
                if (odd(1 - s, p)) r.legIn = std::max(r.legIn, nearest(b.leg[1 - s], p, 1));
            }
        }
        return r;
    }
private:
    static constexpr int kN = 48; static constexpr float kCell = 0.03f;
    struct Tri { Vec3 a, b, c; };                     // x across, y up, z ahead
    std::vector<Tri> m_cell[3][kN * kN * 2];
    Vec3 m_o, m_x, m_z;
    Vec3 local(const Vec3& p) const { const Vec3 d = p - m_o; return Vec3(dot(d, m_x), d.y, dot(d, m_z)); }
    static int ix(float x) { return (int)std::floor(x / kCell) + kN / 2; }
    static int iy(float y) { return (int)std::floor(y / kCell) + kN; }
    void fill(int k, const std::vector<uint32_t>& t) {
        for (auto& c : m_cell[k]) c.clear();
        for (size_t i = 0; i + 2 < t.size(); i += 3) {
            const Tri q{ local(at[t[i]]), local(at[t[i + 1]]), local(at[t[i + 2]]) };
            const int x0 = std::max(ix(std::min({ q.a.x, q.b.x, q.c.x })), 0), x1 = std::min(ix(std::max({ q.a.x, q.b.x, q.c.x })), kN - 1);
            const int y0 = std::max(iy(std::min({ q.a.y, q.b.y, q.c.y })), 0), y1 = std::min(iy(std::max({ q.a.y, q.b.y, q.c.y })), kN * 2 - 1);
            for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) m_cell[k][y * kN + x].push_back(q);
        }
    }
    bool odd(int k, const Vec3& world) const {
        const Vec3 p = local(world); const int x = ix(p.x), y = iy(p.y);
        if (x < 0 || y < 0 || x >= kN || y >= kN * 2) return false;
        // Both ways: a hole at the edge of the piece shows in one of them only.
        int front = 0, rear = 0;
        for (const Tri& t : m_cell[k][y * kN + x]) {
            const auto side = [&](const Vec3& a, const Vec3& b) { return (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x); };
            const float u = side(t.b, t.c), v = side(t.c, t.a), w = side(t.a, t.b), sum = u + v + w;
            if (sum == 0.0f || !((u >= 0 && v >= 0 && w >= 0) || (u <= 0 && v <= 0 && w <= 0))) continue;
            ((t.a.z * u + t.b.z * v + t.c.z * w) / sum > p.z ? front : rear)++;
        }
        return (front & 1) && (rear & 1);
    }
    float nearest(const std::vector<int>& of, const Vec3& p, int skip) const {
        float d = 81; for (size_t i = 0; i < of.size(); i += (size_t)skip) d = std::min(d, lengthSq(at[(size_t)of[i]] - p));
        return std::sqrt(d);
    }
};

struct FigurePerson {
    std::string name;
    FigureShape shape;
    Physique  phys;
    uint32_t  seed = 0;                       // their own walk: mannerOf
    HumanRig  rig;
    std::shared_ptr<const RealBody> real;     // null: the mesh of today
};

inline const char* figureName(int f) {
    static const char* n[] = { "ordinary", "thin", "runner", "athlete", "bodybuilder", "strongman", "stout", "obese" };
    return n[f];
}

inline FigurePerson personOf(const FigureShape& shape, const std::string& name, float age = 30, float female = 0, float height = 0) {
    FigurePerson p;
    p.name = name; p.shape = shape;
    BodySpec s; s.age = age; s.female = female; s.height = height > 0 ? height : (female > 0.5f ? 1.66f : 1.79f);
    BodyPlan plan = planFor(s);
    const float grown = (1.0f - fatShareOf(0.3f, female)) / (1.0f - fatShareOf(shape.fat, female));
    float muscle = 0; for (float x : shape.muscle) muscle += (x - 0.5f) / (float)kMuscleGroups;
    p.phys = physiqueFor(age, female, plan.height, 0.0f, plan.bmi * grown * (1.0f + 0.18f * muscle));
    // Slower the more there is to carry: what personOf() of anat-fitness says.
    const float k = p.phys.strengthPerKg() / physiqueFor(age, female, plan.height, 0.0f).strengthPerKg();
    p.phys.pace *= clampf(std::pow(k, 0.20f), 0.6f, 1.0f);
    p.phys.dash *= clampf(std::pow(k, 0.45f), 0.4f, 1.12f);
    wearShape(plan, shape, female);
    p.rig.build(plan);
    return p;
}
inline FigurePerson figureOf(int f, float age = 30, float female = 0, float height = 0) {
    std::string n = figureName(f);
    if (female > 0.5f) n += " w";
    if (age != 30) n += " " + std::to_string((int)age);
    return personOf(figureShape((Figure)f), n, age, female, height);
}

// The same person in the new body. Its flesh is in the file, so the plan only has the size.
inline FigurePerson realOf(const std::string& folder, int f, float age = 30, float female = 0) {
    FigurePerson p = figureOf(f, age, female);
    BodySpec s; s.age = age; s.female = female; s.height = p.phys.height;
    BodyPlan plan = planFor(s);
    for (int z = 0; z < (int)BodyZone::Count; ++z) if ((BodyZone)z != BodyZone::Head) {
        Vec3& t = plan.at((BodyZone)z); t.x = t.z = plan.height / kPlanRefHeight;
    }
    p.rig.build(plan);
    static HumanRig ref; if (ref.root < 0) ref.build();
    auto b = std::make_shared<RealBody>();
    const std::string path = folder + "\\" + bodyFile(f, female > 0.5f, age > 60 ? 75.0f : 30.0f);
    if (b->load(path, ref)) p.real = b;
    else std::printf("no %s: run carriage_bake\n", path.c_str());
    return p;
}

// Somebody of the street by number: proportions, weight, age and habits of their own. In the new
// skin they wear the body of the nearest figure, on their own bones.
inline FigurePerson streetPerson(const std::string& folder, uint32_t seed, Figure kind = Figure::Ordinary, float female = -1) {
    FitPerson q;
    if (kind == Figure::Ordinary && female < 0) { uint32_t r = seed * 7919u + 3u; q = randomFit(r); }
    else q = figurePerson(kind, seed, female);
    FigurePerson p; p.seed = seed; p.shape = q.shape; p.phys = q.who.phys;
    char t[64]; std::snprintf(t, sizeof t, "%u: %.0f y %.2f m %.0f kg", seed, p.phys.age, p.phys.height, p.phys.mass); p.name = t;
    const int f = (int)nearestFigure(q.shape);
    BodySpec spec = q.who.spec; BodyPlan plan = q.who.plan;
    if (!folder.empty()) for (int z = 0; z < (int)BodyZone::Count; ++z) if ((BodyZone)z != BodyZone::Head) { Vec3& v = plan.at((BodyZone)z); v.x = v.z = plan.height / kPlanRefHeight; }
    p.rig.build(plan);
    if (folder.empty()) return p;
    static HumanRig ref; if (ref.root < 0) ref.build();
    auto b = std::make_shared<RealBody>();
    const bool w = spec.female > 0.5f, old = p.phys.age > 60 && (f == 0 || f == 6);
    if (b->load(folder + "\\" + bodyFile(f, w, old ? 75.0f : 30.0f), ref)) p.real = b;
    return p;
}

// A flight of stairs along +Z: level, ten steps up, level, ten down.
inline float stairsAt(void*, float, float z) {
    const float rise = 0.165f, tread = 0.29f, from = 4.0f, top = 3.0f;
    const auto step = [&](float d) { return rise * clampf(std::floor(d / tread) + 1.0f, 0.0f, 10.0f); };
    return z < from + 10 * tread + top ? step(z - from) : 10 * rise - step(z - from - 10 * tread - top);
}

struct FigureWalker {
    Alive      alive;                // stands at ease under the carriage, when asked for
    bool       living = false;
    GaitWalker w;                    // rig, controller, gait, pose, mesh
    Carriage   carriage;
    LocoConfig base;
    MoveConfig move;
    Pose       plain;                // what the gait alone made of this frame
    CarriageInput in;
    bool       on = true, stairs = false;

    void init(const FigurePerson& p, bool layer, Vec3 at = Vec3()) {
        on = layer;
        w.init(p.rig, nullptr, at, true);
        if (p.real) w.fit.build(gaitMesh().ref, w.rig, portraitMarks(p.phys.female > 0.5f));
        w.body = Character();
        w.body.init(at, 0);
        w.body.applyPhysique(p.phys);
        w.loco = Locomotion();
        base = w.loco.cfg; move = w.body.config;
        alive.init(&w.rig, 7 + p.seed);
        carriage.init(&w.rig);
        carriage.setBody(p.shape, p.phys, p.seed);
        if (on) w.loco.cfg = carriage.gait(base);
        w.loco.init(&w.rig);
        w.loco.reset(w.body.state());
        plain = w.pose;
    }
    void useStairs() { stairs = true; carriage.setHeightQuery(&stairsAt, nullptr); w.loco.setHeightQuery(&stairsAt, nullptr); }
    void step(float dt, const GaitCommand& c) {
        if (on) { w.loco.cfg = carriage.gait(base); w.body.config = carriage.tune(move); }
        w.body.setCrouch(c.crouch);
        if (stairs) {
            const Vec3 p = w.body.state().pos;
            const float y = 0.5f * (stairsAt(nullptr, p.x, p.z - 0.15f) + stairsAt(nullptr, p.x, p.z + 0.15f));
            m_y = damp(m_y, y, 8.0f, dt);
            w.loco.setGroundY(m_y);
        }
        w.body.update(c.dir * (on ? carriage.stairPace() : 1.0f), c.gait, dt);
        w.loco.update(w.body.state(), dt, w.pose);
        if (living) alive.update(AliveInput(), w.body.state(), w.loco, dt, w.pose);
        plain = w.pose;
        if (on) carriage.update(in, w.body.state(), w.loco, dt, w.pose);
    }
private:
    float m_y = 0;
};

} // namespace pm
