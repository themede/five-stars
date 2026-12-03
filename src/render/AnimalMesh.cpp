#include "AnimalMesh.h"
#include <cmath>

namespace pm {
namespace {

// One station of a tube: where it is, how thick it is there, which bone owns
// it and what colour it is. Everything in this file is built out of these.
struct Node {
    Vec3  pos;
    float r1 = 0.05f;       // half width across the first ring axis
    float r2 = 0.05f;       // ... and the second
    int   bone = 0;
    Vec3  top  = Vec3(0.4f, 0.3f, 0.2f);
    Vec3  low  = Vec3(0.6f, 0.5f, 0.4f);
    float rough = 0.85f;
    int   slice = (int)Detail::Hair;
};

void packWeights(SkinVertex& v, int b0, float w0, int b1, float w1) {
    float sum = w0 + w1;
    if (sum < 1e-5f) { w0 = 1.0f; w1 = 0.0f; sum = 1.0f; }
    int q0 = (int)(w0 / sum * 255.0f + 0.5f);
    q0 = q0 < 0 ? 0 : (q0 > 255 ? 255 : q0);
    v.bone[0] = (uint8_t)clampf((float)b0, 0.0f, 255.0f);
    v.bone[1] = (uint8_t)clampf((float)b1, 0.0f, 255.0f);
    v.bone[2] = v.bone[3] = 0;
    v.weight[0] = (uint8_t)q0;
    v.weight[1] = (uint8_t)(255 - q0);
    v.weight[2] = v.weight[3] = 0;
}

void ringFrame(const Vec3& tangent, Vec3& a1, Vec3& a2) {
    Vec3 t = normalizeSafe(tangent, Vec3(0, 1, 0));
    Vec3 ref(0, 0, 1);
    if (std::fabs(dot(ref, t)) > 0.94f) ref = Vec3(0, 1, 0);
    a1 = normalizeSafe(cross(ref, t), Vec3(1, 0, 0));
    a2 = cross(t, a1);
}

uint32_t addRing(SkinMeshData& out, const Vec3& p, const Vec3& a1, const Vec3& a2,
                 float r1, float r2, int b0, float w0, int b1, float w1,
                 const Vec3& top, const Vec3& low, float rough, int slice,
                 float vCoord, int segs) {
    uint32_t base = (uint32_t)out.verts.size();
    const float circumference = PI * (r1 + r2);
    for (int i = 0; i < segs; ++i) {
        float a = TWO_PI * (float)i / (float)segs;
        float c = std::cos(a), s = std::sin(a);
        SkinVertex v;
        v.pos = p + a1 * (c * r1) + a2 * (s * r2);
        v.nrm = normalize(a1 * (c / std::max(r1, 1e-4f)) + a2 * (s / std::max(r2, 1e-4f)));
        // Counter-shading: dark on top, pale underneath. Almost every animal
        // in the world is painted this way and it costs one lerp.
        v.col = lerp(low, top, saturate(0.5f + 0.5f * v.nrm.y));
        v.mat[0] = (uint8_t)clampf(rough * 255.0f + 0.5f, 0.0f, 255.0f);
        v.mat[1] = 0;
        v.mat[2] = 255;
        v.mat[3] = (uint8_t)clampf((float)slice, 0.0f, 255.0f);
        v.uv[0] = (float)i / (float)segs * circumference;
        v.uv[1] = vCoord;
        Vec3 tg = normalizeSafe(a1 * (-s * r1) + a2 * (c * r2), a1);
        v.tan[0] = (int8_t)clampf(tg.x * 127.0f, -127.0f, 127.0f);
        v.tan[1] = (int8_t)clampf(tg.y * 127.0f, -127.0f, 127.0f);
        v.tan[2] = (int8_t)clampf(tg.z * 127.0f, -127.0f, 127.0f);
        v.tan[3] = 127;
        packWeights(v, b0, w0, b1, w1);
        out.verts.push_back(v);
    }
    return base;
}

void stitch(SkinMeshData& out, uint32_t r0, uint32_t r1, int segs) {
    for (int i = 0; i < segs; ++i) {
        uint32_t a = r0 + i, b = r0 + (i + 1) % segs;
        uint32_t c = r1 + i, d = r1 + (i + 1) % segs;
        out.idx.push_back(a); out.idx.push_back(b); out.idx.push_back(c);
        out.idx.push_back(b); out.idx.push_back(d); out.idx.push_back(c);
    }
}

// A fan closing a ring. The ring runs counter-clockwise about the tube direction,
// so the unflipped fan faces along the tube: the end cap is unflipped, the start
// cap flipped, and both face out of the solid (MeshOrient.h).
void cap(SkinMeshData& out, uint32_t ring, int segs, const Vec3& centre, const Vec3& nrm,
         int bone, const Vec3& col, float rough, int slice, bool flip) {
    SkinVertex v = out.verts[ring];
    v.pos = centre;
    v.nrm = nrm;
    v.col = col;
    v.mat[0] = (uint8_t)clampf(rough * 255.0f + 0.5f, 0.0f, 255.0f);
    v.mat[3] = (uint8_t)clampf((float)slice, 0.0f, 255.0f);
    packWeights(v, bone, 1.0f, bone, 0.0f);
    uint32_t c = (uint32_t)out.verts.size();
    out.verts.push_back(v);
    for (int i = 0; i < segs; ++i) {
        uint32_t a = ring + i, b = ring + (i + 1) % segs;
        if (flip) { out.idx.push_back(c); out.idx.push_back(b); out.idx.push_back(a); }
        else      { out.idx.push_back(c); out.idx.push_back(a); out.idx.push_back(b); }
    }
}

// A tube through a chain of nodes, subdivided so a bend does not fold.
void addTube(SkinMeshData& out, const std::vector<Node>& nodes, int segs,
             bool capStart, bool capEnd, int sub = 3) {
    if (nodes.size() < 2) return;
    const int n = (int)nodes.size();
    uint32_t prev = 0;
    bool first = true;
    uint32_t firstRing = 0;
    float vAccum = 0.0f;

    for (int i = 0; i < n - 1; ++i) {
        const Node& A = nodes[(size_t)i];
        const Node& B = nodes[(size_t)i + 1];
        Vec3 dirIn  = (i > 0) ? normalizeSafe(A.pos - nodes[(size_t)i - 1].pos, B.pos - A.pos)
                              : normalizeSafe(B.pos - A.pos, Vec3(0, 1, 0));
        Vec3 dirOut = normalizeSafe(B.pos - A.pos, Vec3(0, 1, 0));
        float segLen = length(B.pos - A.pos);
        for (int k = 0; k <= sub; ++k) {
            if (i > 0 && k == 0) continue;             // shared with the last ring
            float s = (float)k / (float)sub;
            float e = smoothstep01(s);
            Vec3  p = lerp(A.pos, B.pos, s);
            float r1 = lerpf(A.r1, B.r1, e);
            float r2 = lerpf(A.r2, B.r2, e);
            Vec3  top = lerp(A.top, B.top, e);
            Vec3  low = lerp(A.low, B.low, e);
            float rg = lerpf(A.rough, B.rough, e);
            int   sl = (s < 0.5f) ? A.slice : B.slice;
            Vec3 tang = (s < 0.2f) ? normalizeSafe(dirIn + dirOut, dirOut) : dirOut;
            Vec3 a1, a2;
            ringFrame(tang, a1, a2);
            uint32_t ring = addRing(out, p, a1, a2, r1, r2, A.bone, 1.0f - s, B.bone, s,
                                    top, low, rg, sl, vAccum + s * segLen, segs);
            if (first) { firstRing = ring; first = false; }
            else stitch(out, prev, ring, segs);
            prev = ring;
        }
        vAccum += segLen;
    }
    if (capStart) {
        const Node& A = nodes.front();
        cap(out, firstRing, segs, A.pos,
            normalizeSafe(A.pos - nodes[1].pos, Vec3(0, -1, 0)), A.bone, A.low, A.rough,
            A.slice, true);
    }
    if (capEnd) {
        const Node& B = nodes.back();
        cap(out, prev, segs, B.pos,
            normalizeSafe(B.pos - nodes[nodes.size() - 2].pos, Vec3(0, 1, 0)), B.bone,
            B.low, B.rough, B.slice, false);
    }
}

void addBall(SkinMeshData& out, const Vec3& c, float r, int bone, const Vec3& col,
             float rough, int slice) {
    const int rings = 6, segs = 8;
    uint32_t prev = 0;
    for (int i = 0; i <= rings; ++i) {
        float t = (float)i / (float)rings;
        float y = std::cos(t * PI);
        float rr = std::sin(t * PI) * r;
        Vec3 p = c + Vec3(0, y * r, 0);
        uint32_t ring = addRing(out, p, Vec3(1, 0, 0), Vec3(0, 0, 1),
                                std::max(rr, 1e-4f), std::max(rr, 1e-4f),
                                bone, 1.0f, bone, 0.0f, col, col, rough, slice,
                                t * r * PI, segs);
        // Point the normals out of the centre rather than out of the ring.
        for (int k = 0; k < segs; ++k) {
            SkinVertex& v = out.verts[ring + (uint32_t)k];
            v.nrm = normalizeSafe(v.pos - c, Vec3(0, 1, 0));
        }
        if (i > 0) stitch(out, prev, ring, segs);
        prev = ring;
    }
}

Node mk(const Vec3& p, float r1, float r2, int bone, const Vec3& top, const Vec3& low,
        float rough, int slice = (int)Detail::Hair) {
    Node n;
    n.pos = p; n.r1 = r1; n.r2 = r2; n.bone = bone;
    n.top = top; n.low = low; n.rough = rough; n.slice = slice;
    return n;
}

} // namespace

// ---------------------------------------------------------------------------
void buildAnimalMesh(const AnimalRig& rig, const AnimalLook& look, SkinMeshData& out) {
    out.verts.clear();
    out.idx.clear();

    const Skeleton& sk = rig.skel;
    const AnimalProportions& p = rig.prop;
    const float k = rig.scale;
    const float w = rig.halfWidth;                    // already scaled
    const float depth = p.chestDepth * k * 0.5f;
    const float fluff = 1.0f + look.fluff;
    const Vec3  A = look.coatA, B = look.coatB, belly = look.belly;
    const float rough = look.roughness;

    auto P = [&sk](int bone) { return sk.bindWorldPos[bone]; };

    // ---- trunk, neck and head ---------------------------------------------
    {
        std::vector<Node> body;
        body.push_back(mk(P(rig.pelvis) + Vec3(0, 0, -rig.bodyLength * 0.16f),
                          w * 0.55f, depth * 0.55f, rig.pelvis, A, belly, rough));
        body.push_back(mk(P(rig.pelvis), w * 0.98f * fluff, depth * 0.94f, rig.pelvis, A, belly, rough));
        body.push_back(mk(P(rig.loin),   w * 0.88f * fluff, depth * 0.86f, rig.loin,  A, belly, rough));
        body.push_back(mk(P(rig.chest),  w * 1.05f * fluff, depth * 1.02f, rig.chest, A, belly, rough));
        body.push_back(mk(P(rig.withers), w * 0.95f * fluff, depth * 0.92f, rig.withers, A, belly, rough));
        body.push_back(mk(P(rig.neckA),  w * 0.62f * fluff, depth * 0.62f, rig.neckA, A, belly, rough));
        body.push_back(mk(P(rig.neckB),  w * 0.52f * fluff, depth * 0.52f, rig.neckB, A, belly, rough));
        body.push_back(mk(P(rig.head),   w * 0.52f, depth * 0.52f, rig.head, A, belly, rough));
        // The muzzle, or the base of a beak.
        Vec3 nosePos = P(rig.nose);
        Vec3 muzzle = lerp(P(rig.head), nosePos, 0.55f);
        body.push_back(mk(muzzle, w * 0.34f, depth * 0.36f, rig.head, B, belly, rough));
        body.push_back(mk(nosePos, w * (look.feathered ? 0.07f : 0.20f),
                          depth * (look.feathered ? 0.07f : 0.22f), rig.nose, B, B,
                          look.feathered ? 0.35f : 0.5f,
                          (int)(look.feathered ? Detail::Leather : Detail::Skin)));
        addTube(out, body, 10, true, true, 3);
    }

    // ---- eyes --------------------------------------------------------------
    {
        Vec3 h = P(rig.head);
        Vec3 n = P(rig.nose);
        Vec3 fwd = normalizeSafe(n - h, Vec3(0, 0, 1));
        float eye = std::max(w * 0.16f, 0.006f * k);
        for (int s = 0; s < 2; ++s) {
            float sx = (s == 0) ? -1.0f : 1.0f;
            Vec3 e = h + fwd * (length(n - h) * 0.28f)
                   + Vec3(sx * w * 0.46f, depth * 0.24f, 0.0f);
            addBall(out, e, eye, rig.head, Vec3(0.045f, 0.040f, 0.038f), 0.18f,
                    (int)Detail::Skin);
        }
    }

    // ---- ears --------------------------------------------------------------
    for (int s = 0; s < 2; ++s) {
        if (rig.ear[s] < 0) continue;
        Vec3 tip = P(rig.ear[s]);
        Vec3 base = lerp(P(rig.head), tip, 0.25f);
        if (length(tip - base) < 1e-4f) continue;
        std::vector<Node> ear;
        ear.push_back(mk(base, w * 0.20f, w * 0.10f, rig.head, B, B, rough));
        ear.push_back(mk(lerp(base, tip, 0.6f), w * 0.17f, w * 0.07f, rig.ear[s], B, B, rough));
        ear.push_back(mk(tip, w * 0.04f, w * 0.03f, rig.ear[s], B, B, rough));
        addTube(out, ear, 6, false, true, 2);
    }

    // ---- horns -------------------------------------------------------------
    if (look.hornLength > 0.001f) {
        float hl = look.hornLength * k;
        Vec3 h = P(rig.head);
        for (int s = 0; s < 2; ++s) {
            float sx = (s == 0) ? -1.0f : 1.0f;
            Vec3 base = h + Vec3(sx * w * 0.30f, depth * 0.45f, -rig.bodyLength * 0.02f);
            std::vector<Node> horn;
            horn.push_back(mk(base, w * 0.15f, w * 0.15f, rig.head, B * 0.8f, B * 0.8f, 0.5f,
                              (int)Detail::Leather));
            horn.push_back(mk(base + Vec3(sx * hl * 0.20f, hl * 0.60f, -hl * 0.25f),
                              w * 0.10f, w * 0.10f, rig.head, B * 0.7f, B * 0.7f, 0.5f,
                              (int)Detail::Leather));
            horn.push_back(mk(base + Vec3(sx * hl * 0.45f, hl * 1.00f, -hl * 0.10f),
                              w * 0.03f, w * 0.03f, rig.head, B * 0.6f, B * 0.6f, 0.5f,
                              (int)Detail::Leather));
            addTube(out, horn, 6, false, true, 2);
        }
    }

    // ---- tail --------------------------------------------------------------
    {
        std::vector<Node> tail;
        float base = look.feathered ? w * 0.75f : w * 0.42f;
        tail.push_back(mk(P(rig.pelvis), base, base * 0.8f, rig.pelvis, A, A, rough));
        for (int i = 0; i < 4; ++i) {
            if (rig.tail[i] < 0) continue;
            float t = (float)(i + 1) / 4.0f;
            // A bird's tail is a fan: wide across, no thickness at all.
            float r1 = look.feathered ? base * (1.0f + 0.5f * t) : base * (1.0f - 0.75f * t);
            float r2 = look.feathered ? base * 0.10f : base * (1.0f - 0.75f * t) * 0.9f;
            tail.push_back(mk(P(rig.tail[i]), std::max(r1, 1e-3f), std::max(r2, 1e-3f),
                              rig.tail[i], A, look.feathered ? A : belly, rough));
        }
        addTube(out, tail, look.feathered ? 8 : 6, false, true, 2);
    }

    // ---- limbs -------------------------------------------------------------
    const float legTop = look.feathered ? w * 0.42f : w * 0.55f;
    const float legMid = look.feathered ? w * 0.20f : w * 0.34f;
    const float legLow = look.feathered ? w * 0.12f : w * 0.22f;

    if (!rig.winged()) {
        for (int s = 0; s < 2; ++s) {
            std::vector<Node> leg;
            leg.push_back(mk(P(rig.scapula[s]), legTop * 1.25f * fluff, legTop * 1.1f,
                             rig.scapula[s], A, A, rough));
            leg.push_back(mk(P(rig.upperarm[s]), legTop * fluff, legTop, rig.upperarm[s], A, A, rough));
            leg.push_back(mk(P(rig.forearm[s]), legMid, legMid, rig.forearm[s], B, B, rough));
            leg.push_back(mk(P(rig.fcannon[s]), legLow, legLow, rig.fcannon[s], B, B, rough));
            leg.push_back(mk(P(rig.fpaw[s]), legLow * 0.95f, legLow * 0.95f, rig.fpaw[s], B, B, rough));
            leg.push_back(mk(P(rig.ftoe[s]), legLow * 0.85f, legLow * 0.6f, rig.ftoe[s],
                             B * 0.7f, B * 0.7f, 0.45f, (int)Detail::Leather));
            addTube(out, leg, 7, false, true, 2);
        }
    }
    for (int s = 0; s < 2; ++s) {
        std::vector<Node> leg;
        leg.push_back(mk(P(rig.femur[s]), legTop * 1.30f * fluff, legTop * 1.2f,
                         rig.pelvis, A, A, rough));
        leg.push_back(mk(lerp(P(rig.femur[s]), P(rig.tibia[s]), 0.45f), legTop * fluff, legTop,
                         rig.femur[s], A, A, rough));
        leg.push_back(mk(P(rig.tibia[s]), legMid * 1.15f, legMid * 1.15f, rig.tibia[s], B, B, rough));
        leg.push_back(mk(P(rig.hcannon[s]), legLow, legLow, rig.hcannon[s], B, B, rough));
        leg.push_back(mk(P(rig.hpaw[s]), legLow * 0.95f, legLow * 0.95f, rig.hpaw[s], B, B, rough));
        leg.push_back(mk(P(rig.htoe[s]), legLow * 0.85f, legLow * 0.6f, rig.htoe[s],
                         B * 0.7f, B * 0.7f, 0.45f, (int)Detail::Leather));
        addTube(out, leg, 7, false, true, 2);
    }

    // ---- wings -------------------------------------------------------------
    // A flattened tube along the wing bones: the ring frame puts the wide axis
    // across the chord and the thin one through the feathers, so the same loft
    // that makes a leg makes a wing.
    if (rig.winged()) {
        const float chord = p.wingChord * k;
        const float thick = chord * 0.09f;
        for (int s = 0; s < 2; ++s) {
            std::vector<Node> wing;
            wing.push_back(mk(P(rig.scapula[s]), thick * 1.6f, chord * 0.52f,
                              rig.scapula[s], A, belly, rough));
            wing.push_back(mk(P(rig.upperarm[s]), thick * 1.3f, chord * 0.50f,
                              rig.upperarm[s], A, belly, rough));
            wing.push_back(mk(P(rig.forearm[s]), thick, chord * 0.44f,
                              rig.forearm[s], A, belly, rough));
            wing.push_back(mk(P(rig.fcannon[s]), thick * 0.5f, chord * 0.30f,
                              rig.fcannon[s], B, B, rough));
            addTube(out, wing, 8, false, true, 3);
        }
    }
}

} // namespace pm
