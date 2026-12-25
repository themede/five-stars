#include "WetGear.h"
#include "Crowd.h"
#include "../world/Weather.h"
#include "../world/Sidewalks.h"

namespace pm {

void bindRainWorld(RainWorld& w, RainLinks& links) {
    w.user = &links;
    w.depthFn = [](void* u, float x, float z) { return ((RainLinks*)u)->water->depthMM(x, z); };
    w.pushFn = [](void* u, const Vec3& a, const Vec3& b, const Vec3& vel, float width, WaterHitKind kind, int who) {
        return ((RainLinks*)u)->water->push(a, b, vel, width, kind, who);
    };
    w.roofFn = [](void* u, const Vec3& p) { return ((RainLinks*)u)->weather->sheltered(p); };
    w.hits = &links.water->hits();
}

void refreshRainWorld(RainWorld& w, const RainLinks& l, const Vec3& eye) {
    w.rainMMH = l.weather->rainRate();
    w.airC = l.weather->temperature();
    w.wind = l.weather->out().wind;
    w.puddleMM = l.weather->puddleDepth();
    w.eye = eye;
    w.on = w.rainMMH > 0.05f || l.water->fill() > 0.0f;
}

void findShelterSpots(const std::vector<Obstacle>& boxes, const WalkNet* walk, std::vector<ShelterSpot>& out) {
    out.clear();
    if (!walk || !walk->valid()) return;
    std::vector<const Obstacle*> solid;
    for (const Obstacle& o : boxes)
        if (o.blocksBody() && o.half.x > 0.0f && o.center.y > -100.0f) solid.push_back(&o);
    // How far a point is from the nearest thing at body height, and which way.
    const auto wall = [&](const Vec3& p, Vec3& to) {
        float best = 1.0e9f;
        for (const Obstacle* o : solid) {
            const Vec3 d(clampf(p.x, o->center.x - o->half.x, o->center.x + o->half.x) - p.x, 0.0f,
                         clampf(p.z, o->center.z - o->half.z, o->center.z + o->half.z) - p.z);
            const float l = lengthXZ(d);
            if (l < best) { best = l; to = d; }
        }
        return best;
    };
    for (const Obstacle& o : boxes) {
        const float under = o.center.y - o.half.y;
        if (under < 2.05f || under > 6.5f || std::min(o.half.x, o.half.z) < 0.35f) continue;
        const int nx = std::max(1, (int)(2.0f * o.half.x / 0.95f)), nz = std::max(1, (int)(2.0f * o.half.z / 0.95f));
        if (nx * nz > 400) continue;
        for (int i = 0; i < nx; ++i)
            for (int j = 0; j < nz; ++j) {
                Vec3 p(o.center.x + o.half.x * (((float)i + 0.5f) * 2.0f / (float)nx - 1.0f), 0.0f,
                       o.center.z + o.half.z * (((float)j + 0.5f) * 2.0f / (float)nz - 1.0f));
                Vec3 to;
                float d = wall(p, to);
                if (d < 1.0e-4f || d > 1.7f) continue;              // in a wall, or out in the open
                // With the back to the wall, if the roof reaches that far.
                const Vec3 back = to * (1.0f / d);
                p = p + back * (d - 0.42f);
                if (std::fabs(p.x - o.center.x) > o.half.x + 0.1f || std::fabs(p.z - o.center.z) > o.half.z + 0.1f) continue;
                if (wall(p, to) < 0.36f || walk->onRoadway(p)) continue;
                bool close = false;
                for (const ShelterSpot& s : out) close = close || lengthXZ(s.pos - p) < 0.85f;
                if (close) continue;
                ShelterSpot s;
                s.pos = p;
                s.out = back * -1.0f;
                out.push_back(s);
                if (out.size() >= 256) return;
            }
    }
}

// ---------------------------------------------------------------------------
namespace {
constexpr float kRadius = 0.53f, kDrop = 0.20f;

void tri(std::vector<SimpleVertex>& v, std::vector<uint32_t>& idx, const Vec3* p, const Vec3* n, float shade) {
    for (int k = 0; k < 3; ++k) {
        SimpleVertex s;
        s.pos = p[k]; s.nrm = n[k]; s.col = Vec3(shade, shade, shade);
        idx.push_back((uint32_t)v.size());
        v.push_back(s);
    }
}
// Round the y axis, from (y0, r0) to (y1, r1) and so on.
void lathe(std::vector<SimpleVertex>& v, std::vector<uint32_t>& idx, const float (*ring)[2], int rings, int sides) {
    for (int k = 0; k + 1 < rings; ++k)
        for (int i = 0; i < sides; ++i) {
            const float a = TWO_PI * (float)i / (float)sides, b = TWO_PI * (float)(i + 1) / (float)sides;
            const Vec3 da(std::cos(a), 0, std::sin(a)), db(std::cos(b), 0, std::sin(b));
            const Vec3 p00 = da * ring[k][1] + Vec3(0, ring[k][0], 0), p01 = db * ring[k][1] + Vec3(0, ring[k][0], 0);
            const Vec3 p10 = da * ring[k + 1][1] + Vec3(0, ring[k + 1][0], 0), p11 = db * ring[k + 1][1] + Vec3(0, ring[k + 1][0], 0);
            const Vec3 q0[3] = { p00, p01, p11 }, q1[3] = { p00, p11, p10 }, n0[3] = { da, db, db }, n1[3] = { da, db, da };
            tri(v, idx, q0, n0, 1.0f);
            tri(v, idx, q1, n1, 1.0f);
        }
}
}

bool WetGear::create(Renderer& gfx) {
    std::vector<SimpleVertex> v;
    std::vector<uint32_t> idx;
    // Eight ribs with cloth stretched between them: it sinks from rib to rib and
    // its edge is cut in shallow arcs. The apex is the origin; both faces.
    const int ribs = 8, across = 6, rings = 7;
    const auto at = [&](int ring, int i) {
        const float t = (float)ring / (float)rings;
        const float turn = TWO_PI * (float)i / (float)(ribs * across);
        const float between = std::fabs(std::sin(turn * (float)ribs * 0.5f));     // 0 on a rib
        const float r = kRadius * t * (1.0f - 0.10f * between * t);
        const float y = -kDrop * (0.35f * t + 0.65f * t * t) - 0.016f * between * t * (1.0f - 0.4f * t);
        return Vec3(std::cos(turn) * r, y, std::sin(turn) * r);
    };
    const int around = ribs * across;
    for (int r = 0; r < rings; ++r)
        for (int i = 0; i < around; ++i) {
            const Vec3 p[4] = { at(r, i), at(r, i + 1), at(r + 1, i + 1), at(r + 1, i) };
            for (int half = 0; half < (r ? 2 : 1); ++half) {
                const Vec3 q[3] = { p[0], half ? p[1] : p[2], half ? p[2] : p[3] };
                Vec3 n = normalizeSafe(cross(q[1] - q[0], q[2] - q[0]), Vec3(0, 1, 0));
                if (n.y < 0.0f) n = n * -1.0f;
                const Vec3 up[3] = { n, n, n }, down[3] = { n * -1.0f, n * -1.0f, n * -1.0f };
                tri(v, idx, q, up, 1.0f);
                const Vec3 inner[3] = { q[0] - n * 0.002f, q[1] - n * 0.002f, q[2] - n * 0.002f };
                tri(v, idx, inner, down, 0.62f);
            }
        }
    m_canopy = gfx.createSimpleMesh(v, idx);

    v.clear(); idx.clear();
    const float shaft[4][2] = { { 0.0f, 0.0f }, { 0.0f, 0.0055f }, { 1.0f, 0.0055f }, { 1.0f, 0.0f } };   // a metre: scaled
    lathe(v, idx, shaft, 4, 8);
    m_shaft = gfx.createSimpleMesh(v, idx);

    v.clear(); idx.clear();
    const float grip[6][2] = { { -0.075f, 0.0f }, { -0.075f, 0.015f }, { -0.06f, 0.017f }, { 0.05f, 0.0145f }, { 0.06f, 0.010f }, { 0.06f, 0.0f } };
    lathe(v, idx, grip, 6, 10);
    m_grip = gfx.createSimpleMesh(v, idx);

    // A newspaper folded once, bent over the head it lies on.
    v.clear(); idx.clear();
    const int bend = 12;
    for (int i = 0; i < bend; ++i) {
        const auto P = [&](int k, float y) {
            const float x = ((float)k / (float)bend - 0.5f) * 0.50f;
            return Vec3(x, y - 2.1f * x * x, 0.0f);
        };
        for (int side = 0; side < 2; ++side) {
            const float y = side ? -0.010f : 0.0f;
            const Vec3 a = P(i, y), b = P(i + 1, y), z(0, 0, 0.17f);
            Vec3 n = normalizeSafe(Vec3(-(b.y - a.y), b.x - a.x, 0), Vec3(0, 1, 0)) * (side ? -1.0f : 1.0f);
            const Vec3 nn[3] = { n, n, n }, q0[3] = { a - z, b - z, b + z }, q1[3] = { a - z, b + z, a + z };
            const float ink = ((i * 7 % 5) < 3 ? 0.80f : 0.95f) * (side ? 1.25f : 1.0f);      // light comes through it
            tri(v, idx, q0, nn, ink);
            tri(v, idx, q1, nn, ink);
        }
    }
    m_paper = gfx.createSimpleMesh(v, idx);
    return m_canopy.indexCount && m_shaft.indexCount && m_grip.indexCount && m_paper.indexCount;
}

void WetGear::release() {
    m_canopy.release(); m_shaft.release(); m_grip.release(); m_paper.release();
}

float WetGear::rnd01() {
    m_rng = m_rng * 1664525u + 1013904223u;
    return (float)((m_rng >> 8) & 0xFFFFFF) / 16777216.0f;
}

void WetGear::place(const Actor& a, Mat4& canopy, Mat4& shaft, Mat4& grip, Vec3& apex, Vec3& up, float& open) const {
    const RainMind& m = a.rain;
    const float k = a.rig.handScale;
    const int hand = a.rig.hand[1];
    const Vec3 at = a.pose.worldPos[hand] + rotate(a.pose.worldRot[hand], Vec3(-0.030f, -0.082f, 0.0f) * k);      // in the palm
    const Quat face = Quat::rotY(a.ctrl.state().yaw);
    const float held = smoothstep01(m.up / 0.55f);
    open = smoothstep01((m.up - 0.35f) / 0.65f);
    // Over the head rather than over the hand, and into the wind and the way they go.
    Vec3 lean = rotate(face, Vec3(-0.17f, 0.0f, 0.02f + 0.05f * std::min(a.ctrl.state().speed, 3.0f)));
    lean = lean - clampLength(m_wind * 0.022f, 0.22f);
    up = normalizeSafe(Vec3(lean.x, 1.0f, lean.z), Vec3(0, 1, 0));
    const Vec3 hang = normalizeSafe(rotate(face, Vec3(0.06f, -1.0f, -0.10f)), Vec3(0, -1, 0));
    // Swung up in front, not through the body.
    const Vec3 ahead = rotate(face, Vec3(0.2f, 0.0f, 1.0f));
    up = normalizeSafe(lerp(hang, up, held) + ahead * (1.6f * held * (1.0f - held)), up);
    const Quat q = normalize(fromTo(Vec3(0, 1, 0), up) * face);
    const float rod = lerpf(0.34f, 0.66f, open);
    apex = at + up * rod;
    canopy = matScale(Vec3(lerpf(0.075f, 1.0f, open), lerpf(1.35f, 1.0f, open), lerpf(0.075f, 1.0f, open))) * matFromQuatPos(q, apex);
    shaft = matScale(Vec3(1.0f, rod + 0.035f, 1.0f)) * matFromQuatPos(q, at);
    grip = matFromQuatPos(q, at);
}

void WetGear::beginFrame(const Crowd& crowd, const RainWorld& w, const Vec3& eye, float dt) {
    m_canopies.clear();
    m_wind = w.wind;
    for (Drop& d : m_drops) {
        d.vel.y -= 9.81f * dt;
        d.vel += (Vec3(w.wind.x, 0, w.wind.z) * 0.5f - Vec3(d.vel.x, 0, d.vel.z)) * std::min(1.2f * dt, 1.0f);
        d.pos += d.vel * dt;
    }
    for (size_t i = 0; i < m_drops.size();) {
        if (m_drops[i].pos.y > m_drops[i].floor) { ++i; continue; }
        m_drops[i] = m_drops.back();
        m_drops.pop_back();
    }
    for (int i = 0; i < crowd.count(); ++i) {
        const Actor& a = crowd.actor(i);
        if (a.pose.worldPos.empty()) continue;
        if (a.rain.gear == RainGear::Umbrella && a.rain.up > 0.3f && lengthXZ(a.pos() - eye) < 60.0f) {
            Mat4 c, s, g;
            Canopy k;
            float open = 0.0f;
            place(a, c, s, g, k.apex, k.up, open);
            k.radius = kRadius * open;
            if (open > 0.5f) m_canopies.push_back(k);
        }
        if (lengthXZ(a.pos() - eye) < 13.0f) drip(a.rig, a.pose, a.rain.body, a.ctrl.state().velocity, a.pos().y, dt);
    }
}

void WetGear::drip(const HumanRig& rig, const Pose& pose, const WetBody& wet, const Vec3& vel, float groundY, float dt) {
    const float rate = 11.0f * wet.drips();
    if (rate <= 0.0f || pose.worldPos.empty() || m_drops.size() > 480) return;
    if (rnd01() > rate * dt) return;
    const float u = rnd01();
    const int side = rnd01() < 0.5f ? 0 : 1;
    Drop d;
    if (u < 0.45f)      d.pos = pose.worldPos[rig.handEnd[side]];
    else if (u < 0.60f) d.pos = pose.worldPos[rig.lowerarm[side]] - Vec3(0, 0.045f, 0);
    else {
        // Round the hem of the jacket.
        const float a = TWO_PI * rnd01();
        d.pos = pose.worldPos[rig.pelvis] + Vec3(std::sin(a) * 0.19f, -0.10f, std::cos(a) * 0.15f) * rig.scale;
    }
    d.vel = Vec3(vel.x, 0.0f, vel.z) * 0.8f;
    d.floor = groundY;
    d.size = 0.0022f + 0.0016f * rnd01();
    d.rnd = rnd01();
    m_drops.push_back(d);
}

void WetGear::draw(Renderer& gfx, const Actor& a, bool shadowPass) const {
    const RainMind& m = a.rain;
    if (a.pose.worldPos.empty()) return;
    if (m.gear == RainGear::Umbrella && (m.up > 0.0f || m.carried > 0.0f)) {
        static const Vec3 cloth[] = { Vec3(0.020f, 0.021f, 0.024f), Vec3(0.022f, 0.035f, 0.085f), Vec3(0.023f, 0.023f, 0.023f),
                                      Vec3(0.150f, 0.020f, 0.026f), Vec3(0.030f, 0.075f, 0.055f), Vec3(0.42f, 0.30f, 0.045f),
                                      Vec3(0.025f, 0.026f, 0.030f), Vec3(0.17f, 0.18f, 0.20f) };
        Mat4 canopy, shaft, grip;
        Vec3 apex, up;
        float open = 0.0f;
        place(a, canopy, shaft, grip, apex, up, open);
        gfx.setSurface(nullptr);
        Material mat;
        mat.roughness = 0.42f;
        mat.detailStrength = 0.0f;
        gfx.setMaterial(mat);
        gfx.drawStatic(m_canopy, canopy, cloth[(a.entity * 5 + a.entity / 8) % 8], shadowPass);
        mat.roughness = 0.30f; mat.metallic = 1.0f;
        gfx.setMaterial(mat);
        gfx.drawStatic(m_shaft, shaft, Vec3(0.42f, 0.43f, 0.45f), shadowPass);
        mat.roughness = 0.55f; mat.metallic = 0.0f;
        gfx.setMaterial(mat);
        gfx.drawStatic(m_grip, grip, a.entity % 3 ? Vec3(0.022f, 0.022f, 0.024f) : Vec3(0.16f, 0.075f, 0.030f), shadowPass);
        gfx.setMaterial(Material());
    } else if (m.gear == RainGear::Paper && m.up > 0.25f) {
        const int hand = a.rig.hand[1];
        const Quat q = Quat::rotY(a.ctrl.state().yaw) * Quat::rotX(0.16f);
        // On the crown of the head, under the palm.
        const Vec3 crown = a.pose.worldPos[a.rig.head] + Vec3(0, (kSkullTop + 0.022f) * a.rig.headScale, 0);
        const Vec3 at = lerp(a.pose.worldPos[hand], crown, smoothstep01((m.up - 0.45f) / 0.5f)) + rotate(q, Vec3(0.0f, 0.0f, 0.05f));
        const float wet = m.body.at(WetZone::Shoulders);
        Material mat;
        mat.roughness = lerpf(0.85f, 0.45f, wet);
        mat.detailStrength = 0.0f;
        gfx.setSurface(nullptr);
        gfx.setMaterial(mat);
        gfx.drawStatic(m_paper, matFromQuatPos(q, at), Vec3(0.74f, 0.72f, 0.66f) * lerpf(1.0f, 0.72f, wet), shadowPass);
        gfx.setMaterial(Material());
    }
}

void WetGear::drawDrops(Renderer& gfx) {
    m_verts.clear();
    for (const Drop& d : m_drops) {
        ParticleVertex v;
        v.pos = d.pos;
        v.vel = d.vel * 0.012f;
        v.size = d.size;
        v.alpha = 0.85f;
        v.kind = 0.0f;
        v.rnd = d.rnd;
        m_verts.push_back(v);
    }
    gfx.drawParticles(m_verts);
}

} // namespace pm
