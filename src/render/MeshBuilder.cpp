#include "MeshBuilder.h"

namespace pm {

BodyPalette bodyPalette(int variant) {
    BodyPalette p;
    switch (((variant % 6) + 6) % 6) {
    case 0:                                                     // the player look
        break;
    case 1:
        p.shirt = Vec3(0.62f, 0.26f, 0.22f); p.shirtDark = Vec3(0.48f, 0.20f, 0.17f);
        p.skin  = Vec3(0.52f, 0.38f, 0.29f); p.hair = Vec3(0.10f, 0.08f, 0.07f);
        p.pants = Vec3(0.20f, 0.23f, 0.30f); p.pantsDark = Vec3(0.16f, 0.18f, 0.24f);
        break;
    case 2:
        p.shirt = Vec3(0.86f, 0.84f, 0.78f); p.shirtDark = Vec3(0.70f, 0.68f, 0.63f);
        p.skin  = Vec3(0.86f, 0.70f, 0.58f); p.hair = Vec3(0.55f, 0.42f, 0.22f);
        p.pants = Vec3(0.32f, 0.30f, 0.26f); p.pantsDark = Vec3(0.25f, 0.24f, 0.21f);
        break;
    case 3:
        p.shirt = Vec3(0.24f, 0.46f, 0.34f); p.shirtDark = Vec3(0.19f, 0.36f, 0.27f);
        p.skin  = Vec3(0.42f, 0.30f, 0.23f); p.hair = Vec3(0.08f, 0.07f, 0.06f);
        p.pants = Vec3(0.38f, 0.34f, 0.26f); p.pantsDark = Vec3(0.30f, 0.27f, 0.21f);
        p.shoe  = Vec3(0.24f, 0.18f, 0.12f);
        break;
    case 4:
        p.shirt = Vec3(0.74f, 0.60f, 0.22f); p.shirtDark = Vec3(0.58f, 0.47f, 0.18f);
        p.skin  = Vec3(0.80f, 0.64f, 0.52f); p.hair = Vec3(0.35f, 0.24f, 0.16f);
        p.pants = Vec3(0.18f, 0.20f, 0.24f); p.pantsDark = Vec3(0.14f, 0.16f, 0.19f);
        break;
    default:
        p.shirt = Vec3(0.40f, 0.34f, 0.52f); p.shirtDark = Vec3(0.31f, 0.27f, 0.42f);
        p.skin  = Vec3(0.66f, 0.50f, 0.40f); p.hair = Vec3(0.44f, 0.40f, 0.38f);
        p.pants = Vec3(0.26f, 0.26f, 0.28f); p.pantsDark = Vec3(0.20f, 0.20f, 0.22f);
        break;
    }
    return p;
}

namespace MeshBuilder {

// ---------------------------------------------------------------------------
//  Tube lofting
//
//  A body part is a chain of nodes. Each node carries a world-space position
//  (bind pose), the bone that drives it, and the cross-section half sizes.
//  Rings between two nodes blend their weights near the joint, which is what
//  makes elbows and knees deform smoothly instead of collapsing.
// ---------------------------------------------------------------------------
struct TubeNode {
    Vec3  pos;
    int   bone = 0;
    float r1 = 0.05f;      // half size along the first ring axis
    float r2 = 0.05f;      // half size along the second ring axis
    float power = 1.0f;    // 1 = ellipse, < 1 = boxier (superellipse)
    Vec3  color = Vec3(0.8f, 0.8f, 0.8f);
    float rough = 0.8f;    // perceptual roughness, see pbr.hlsli
    float metal = 0.0f;
    int   slice = (int)Detail::Cloth;   // which detail map this part uses
};

// Perceptual roughness per body material. These are the numbers that stop a
// person reading as one plastic blob: skin has a broad sheen, cotton has none
// to speak of, leather sits between them and hair is the shiniest thing on a
// clothed human.
static const float kRoughSkin    = 0.55f;
static const float kRoughCloth   = 0.88f;
static const float kRoughDenim   = 0.82f;
static const float kRoughLeather = 0.44f;
static const float kRoughHair    = 0.36f;

struct BoneWeight {
    int   bone[4] = { 0, 0, 0, 0 };
    float w[4]    = { 1, 0, 0, 0 };
};

static void packWeights(SkinVertex& v, const BoneWeight& bw) {
    float sum = bw.w[0] + bw.w[1] + bw.w[2] + bw.w[3];
    if (sum < 1e-5f) sum = 1.0f;
    int total = 0;
    for (int i = 0; i < 4; ++i) {
        v.bone[i] = (uint8_t)clampf((float)bw.bone[i], 0.0f, 255.0f);
        int q = (int)(bw.w[i] / sum * 255.0f + 0.5f);
        q = q < 0 ? 0 : (q > 255 ? 255 : q);
        v.weight[i] = (uint8_t)q;
        total += q;
    }
    // make the weights sum to exactly 255 so the skinning does not shrink
    int diff = 255 - total;
    int best = 0;
    for (int i = 1; i < 4; ++i) if (v.weight[i] > v.weight[best]) best = i;
    int corrected = (int)v.weight[best] + diff;
    v.weight[best] = (uint8_t)(corrected < 0 ? 0 : (corrected > 255 ? 255 : corrected));
}

static inline float superShape(float c, float power) {
    if (power >= 0.999f) return c;
    float s = c < 0.0f ? -1.0f : 1.0f;
    return s * std::pow(std::fabs(c), power);
}

// Adds one closed ring of vertices, returns the index of the first vertex.
static uint32_t addRing(SkinMeshData& out, const Vec3& p, const Vec3& a1, const Vec3& a2,
                        float r1, float r2, float power, const BoneWeight& bw,
                        const Vec3& color, float rough, float metal, int slice,
                        float vCoord, int segs) {
    uint32_t base = (uint32_t)out.verts.size();
    // U runs in metres around the ring, V in metres along the chain, so a
    // material can be given one tiling rate and keep it whether it is wrapping
    // a thigh or a finger.
    const float circumference = PI * (r1 + r2);
    for (int i = 0; i < segs; ++i) {
        float a = TWO_PI * (float)i / (float)segs;
        float c = superShape(std::cos(a), power);
        float s = superShape(std::sin(a), power);
        SkinVertex v;
        v.pos = p + a1 * (c * r1) + a2 * (s * r2);
        v.nrm = normalize(a1 * (c / std::max(r1, 1e-4f)) + a2 * (s / std::max(r2, 1e-4f)));
        v.col = color;
        v.mat[0] = (uint8_t)clampf(rough * 255.0f + 0.5f, 0.0f, 255.0f);
        v.mat[1] = (uint8_t)clampf(metal * 255.0f + 0.5f, 0.0f, 255.0f);
        v.mat[2] = 255;
        v.mat[3] = (uint8_t)clampf((float)slice, 0.0f, 255.0f);
        v.uv[0] = (float)i / (float)segs * circumference;
        v.uv[1] = vCoord;

        // Tangent points around the ring, which is the +U direction.
        Vec3 tg = normalizeSafe(a1 * (-std::sin(a) * r1) + a2 * (std::cos(a) * r2), a1);
        v.tan[0] = (int8_t)clampf(tg.x * 127.0f, -127.0f, 127.0f);
        v.tan[1] = (int8_t)clampf(tg.y * 127.0f, -127.0f, 127.0f);
        v.tan[2] = (int8_t)clampf(tg.z * 127.0f, -127.0f, 127.0f);
        v.tan[3] = 127;
        packWeights(v, bw);
        out.verts.push_back(v);
    }
    return base;
}

static void stitchRings(SkinMeshData& out, uint32_t r0, uint32_t r1, int segs) {
    for (int i = 0; i < segs; ++i) {
        uint32_t a = r0 + i;
        uint32_t b = r0 + (i + 1) % segs;
        uint32_t c = r1 + i;
        uint32_t d = r1 + (i + 1) % segs;
        out.idx.push_back(a); out.idx.push_back(b); out.idx.push_back(c);
        out.idx.push_back(b); out.idx.push_back(d); out.idx.push_back(c);
    }
}

// Ring frame: axes perpendicular to the tangent, kept stable along the chain.
static void ringFrame(const Vec3& tangent, Vec3& a1, Vec3& a2) {
    Vec3 t = normalizeSafe(tangent, Vec3(0, 1, 0));
    Vec3 ref(0, 0, 1);
    if (std::fabs(dot(ref, t)) > 0.94f) ref = Vec3(0, 1, 0);
    a1 = normalizeSafe(cross(ref, t), Vec3(1, 0, 0));
    a2 = cross(t, a1);
}

// parentBone < 0 means the chain start does not blend into anything.
static void addTube(SkinMeshData& out, const std::vector<TubeNode>& nodes, int segs,
                    int subdiv, bool capStart, bool capEnd, int parentBone) {
    if (nodes.size() < 2) return;
    const int n = (int)nodes.size();

    std::vector<uint32_t> ringStart;
    std::vector<Vec3>     ringPos, ringA1, ringA2;
    std::vector<float>    ringR1, ringR2;
    // Arc length along the chain, in metres. This is the V axis of the UVs, so
    // detail tiles at the same real world density on a thigh and on a finger.
    std::vector<float>    ringV;
    float vAccum = 0.0f;

    for (int i = 0; i < n - 1; ++i) {
        const TubeNode& A = nodes[i];
        const TubeNode& B = nodes[i + 1];
        Vec3 dirIn  = (i > 0)     ? normalize(A.pos - nodes[i - 1].pos) : normalize(B.pos - A.pos);
        Vec3 dirOut = normalize(B.pos - A.pos);
        Vec3 dirNext= (i + 2 < n) ? normalize(nodes[i + 2].pos - B.pos) : dirOut;

        const float segLen = length(B.pos - A.pos);
        int steps = (i == n - 2) ? subdiv : subdiv - 1;   // avoid duplicating shared rings
        for (int k = 0; k <= steps; ++k) {
            float s = (float)k / (float)subdiv;
            if (i == n - 2) s = (float)k / (float)subdiv;

            Vec3 p  = lerp(A.pos, B.pos, s);
            float r1 = lerpf(A.r1, B.r1, smoothstep01(s));
            float r2 = lerpf(A.r2, B.r2, smoothstep01(s));
            float pw = lerpf(A.power, B.power, s);
            Vec3 col = lerp(A.color, B.color, smoothstep01(s));
            float rgh = lerpf(A.rough, B.rough, smoothstep01(s));
            float mtl = lerpf(A.metal, B.metal, smoothstep01(s));
            // A slice index cannot be blended, so it snaps at the midpoint -
            // invisible, because the colour is still crossfading there.
            int   sl  = (s < 0.5f) ? A.slice : B.slice;
            float vC  = vAccum + s * segLen;

            // miter the tangent at the joints so bends do not pinch
            Vec3 tang = dirOut;
            if (s < 0.25f)      tang = normalize(lerp(normalize(dirIn + dirOut), dirOut, s / 0.25f));
            else if (s > 0.75f) tang = normalize(lerp(dirOut, normalize(dirOut + dirNext), (s - 0.75f) / 0.25f));

            Vec3 a1, a2;
            ringFrame(tang, a1, a2);

            // joint weighting
            BoneWeight bw;
            float toNext = smoothstep01((s - 0.60f) / 0.40f) * 0.5f;
            float toPrev = smoothstep01((0.40f - s) / 0.40f) * 0.5f;
            if (i == 0 && parentBone < 0) toPrev = 0.0f;
            int prevBone = (i > 0) ? nodes[i - 1].bone : parentBone;
            if (prevBone < 0) { prevBone = A.bone; toPrev = 0.0f; }

            bw.bone[0] = A.bone;      bw.w[0] = 1.0f - toNext - toPrev;
            bw.bone[1] = B.bone;      bw.w[1] = toNext;
            bw.bone[2] = prevBone;    bw.w[2] = toPrev;
            bw.bone[3] = A.bone;      bw.w[3] = 0.0f;

            uint32_t rs = addRing(out, p, a1, a2, r1, r2, pw, bw, col, rgh, mtl, sl, vC, segs);
            ringStart.push_back(rs);
            ringPos.push_back(p); ringA1.push_back(a1); ringA2.push_back(a2);
            ringR1.push_back(r1); ringR2.push_back(r2);
            ringV.push_back(vC);
        }
        vAccum += segLen;
    }

    for (size_t i = 0; i + 1 < ringStart.size(); ++i)
        stitchRings(out, ringStart[i], ringStart[i + 1], segs);

    // ---- rounded caps ----
    const int capRings = 3;
    auto buildCap = [&](bool atStart) {
        int idx = atStart ? 0 : (int)ringStart.size() - 1;
        Vec3 p = ringPos[idx], a1 = ringA1[idx], a2 = ringA2[idx];
        float r1 = ringR1[idx], r2 = ringR2[idx];
        float vBase = ringV[idx];
        const float vStep = atStart ? -1.0f : 1.0f;
        const TubeNode& nd = atStart ? nodes.front() : nodes.back();
        Vec3 tang = atStart ? normalize(nodes[0].pos - nodes[1].pos)
                            : normalize(nodes[n - 1].pos - nodes[n - 2].pos);
        float capLen = std::max(r1, r2) * 0.92f;

        BoneWeight bw;
        bw.bone[0] = nd.bone; bw.w[0] = 1.0f;
        bw.bone[1] = nd.bone; bw.w[1] = 0.0f;
        bw.bone[2] = nd.bone; bw.w[2] = 0.0f;
        bw.bone[3] = nd.bone; bw.w[3] = 0.0f;

        uint32_t prev = ringStart[idx];
        for (int k = 1; k <= capRings; ++k) {
            float u = (float)k / (float)(capRings + 1);
            float ang = u * HALF_PI;
            Vec3 cp = p + tang * (capLen * std::sin(ang));
            uint32_t rs = addRing(out, cp, a1, a2, r1 * std::cos(ang), r2 * std::cos(ang),
                                  nd.power, bw, nd.color, nd.rough, nd.metal, nd.slice,
                                  vBase + vStep * capLen * std::sin(ang), segs);
            if (atStart) stitchRings(out, rs, prev, segs);
            else         stitchRings(out, prev, rs, segs);
            prev = rs;
        }
        // tip
        SkinVertex tip;
        tip.pos = p + tang * capLen;
        tip.nrm = tang;
        tip.col = nd.color;
        tip.mat[0] = (uint8_t)clampf(nd.rough * 255.0f + 0.5f, 0.0f, 255.0f);
        tip.mat[1] = (uint8_t)clampf(nd.metal * 255.0f + 0.5f, 0.0f, 255.0f);
        tip.mat[2] = 255;
        tip.mat[3] = (uint8_t)clampf((float)nd.slice, 0.0f, 255.0f);
        tip.uv[0] = 0.0f;
        tip.uv[1] = vBase + vStep * capLen;
        tip.tan[0] = (int8_t)clampf(a1.x * 127.0f, -127.0f, 127.0f);
        tip.tan[1] = (int8_t)clampf(a1.y * 127.0f, -127.0f, 127.0f);
        tip.tan[2] = (int8_t)clampf(a1.z * 127.0f, -127.0f, 127.0f);
        tip.tan[3] = 127;
        packWeights(tip, bw);
        uint32_t tipIdx = (uint32_t)out.verts.size();
        out.verts.push_back(tip);
        for (int i2 = 0; i2 < segs; ++i2) {
            uint32_t a = prev + i2;
            uint32_t b = prev + (i2 + 1) % segs;
            if (atStart) { out.idx.push_back(tipIdx); out.idx.push_back(b); out.idx.push_back(a); }
            else         { out.idx.push_back(a); out.idx.push_back(b); out.idx.push_back(tipIdx); }
        }
    };

    if (capStart) buildCap(true);
    if (capEnd)   buildCap(false);
}

static void recomputeNormals(SkinMeshData& m) {
    std::vector<Vec3> acc(m.verts.size(), Vec3(0, 0, 0));
    for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
        uint32_t a = m.idx[i], b = m.idx[i + 1], c = m.idx[i + 2];
        Vec3 n = cross(m.verts[b].pos - m.verts[a].pos, m.verts[c].pos - m.verts[a].pos);
        acc[a] += n; acc[b] += n; acc[c] += n;
    }
    for (size_t i = 0; i < m.verts.size(); ++i) {
        Vec3 n = normalize(acc[i]);
        if (lengthSq(n) > 0.5f) m.verts[i].nrm = n;
    }
}

// A ball, for eyes. Built as a very short tube along Z whose rounded caps do
// almost all the work - one more call to the same lofting code rather than a
// second primitive to maintain.
static void addBall(SkinMeshData& out, const Vec3& c, float r, int bone,
                    const Vec3& color, float rough, int slice, int segs) {
    std::vector<TubeNode> t;
    t.push_back({ c - Vec3(0, 0, r * 0.14f), bone, r, r, 1.0f, color, rough, 0.0f, slice });
    t.push_back({ c + Vec3(0, 0, r * 0.14f), bone, r, r, 1.0f, color, rough, 0.0f, slice });
    addTube(out, t, segs, 1, true, true, -1);
}

// Adult head, chin to crown, with the eyes on the vertical midline. yaw 0
// looks along +Z. Landmarks are displacements of this surface, not objects
// glued on afterwards: brow, cheekbones, chin, philtrum, nose, nostrils.
static Vec3 sculptHeadPoint(float yaw, float v) {
    const float ca = std::cos(yaw);
    const float sa = std::sin(yaw);
    float y = lerpf(1.816f, 1.584f, v);

    const float cheek = std::exp(-sq((v - 0.50f) / 0.10f));
    float w = 0.072f + 0.011f * cheek;
    w *= lerpf(1.0f, 0.52f, smoothstep01((v - 0.78f) / 0.22f));
    w *= lerpf(0.58f, 1.0f, smoothstep01(v / 0.10f));

    float depth = 0.086f + 0.010f * std::exp(-sq((v - 0.55f) / 0.18f));
    const float back = saturate(-ca);
    depth += 0.016f * back * (1.0f - smoothstep01((v - 0.12f) / 0.40f));

    float x = sa * w;
    float z = ca * depth * lerpf(1.0f, 0.78f, back);
    const float front = saturate(ca * 1.35f);

    const float noseX = std::exp(-sq(x / 0.011f));
    const float along = saturate((v - 0.40f) / 0.24f);
    const float noseBand = noseX * std::exp(-sq((v - 0.60f) / 0.16f));
    z += front * noseBand * lerpf(0.004f, 0.022f, along);

    const float ala = std::exp(-sq((std::fabs(x) - 0.014f) / 0.005f)) *
                      std::exp(-sq((v - 0.63f) / 0.030f));
    z += front * ala * 0.008f;
    if (std::fabs(x) > 1e-5f) x += (x > 0.0f ? 1.0f : -1.0f) * ala * 0.0035f;

    const float nostril = std::exp(-sq((std::fabs(x) - 0.009f) / 0.0032f)) *
                          std::exp(-sq((v - 0.655f) / 0.016f));
    z -= front * nostril * 0.008f;

    const float phil = std::exp(-sq(x / 0.0035f)) * std::exp(-sq((v - 0.73f) / 0.026f));
    z -= front * phil * 0.005f;

    const float brow = std::exp(-sq((std::fabs(x) - 0.028f) / 0.016f)) *
                       std::exp(-sq((v - 0.40f) / 0.026f));
    z += front * brow * 0.009f;
    y += brow * 0.003f;

    const float zygo = std::exp(-sq((std::fabs(x) - 0.050f) / 0.014f)) *
                       std::exp(-sq((v - 0.52f) / 0.045f));
    z += zygo * 0.010f;

    const float socket = std::exp(-sq((std::fabs(x) - 0.030f) / 0.011f)) *
                         std::exp(-sq((v - 0.50f) / 0.028f));
    z -= front * socket * 0.013f;

    const float chin = std::exp(-sq(x / 0.013f)) * smoothstep01((v - 0.84f) / 0.16f);
    z += front * chin * 0.014f;

    const float temporal = std::exp(-sq((std::fabs(yaw) - HALF_PI) / 0.40f)) *
                           std::exp(-sq((v - 0.48f) / 0.12f));
    x *= lerpf(1.0f, 0.88f, temporal);

    return Vec3(x, y, z);
}

static void addSculptedHead(SkinMeshData& out, int bone, const Vec3& skin, const Vec3& hair) {
    const int NA = 28;
    const int NV = 17;
    const uint32_t base = (uint32_t)out.verts.size();
    for (int iv = 0; iv < NV; ++iv) {
        const float v = (float)iv / (float)(NV - 1);
        for (int ia = 0; ia < NA; ++ia) {
            const float yaw = TWO_PI * (float)ia / (float)NA;
            const float e = 0.035f;
            Vec3 p = sculptHeadPoint(yaw, v);
            Vec3 du = sculptHeadPoint(yaw + e, v) - sculptHeadPoint(yaw - e, v);
            Vec3 dv = sculptHeadPoint(yaw, clampf(v + e, 0.0f, 1.0f)) -
                      sculptHeadPoint(yaw, clampf(v - e, 0.0f, 1.0f));
            Vec3 n = normalizeSafe(cross(dv, du), Vec3(0, 1, 0));
            const float ca = std::cos(yaw);
            const bool scalp = (v < 0.33f) || (ca < 0.05f && v < 0.50f);
            SkinVertex sv;
            sv.pos = p;
            sv.nrm = n;
            sv.col = scalp ? hair : skin;
            const float rough = scalp ? kRoughHair : kRoughSkin;
            sv.mat[0] = (uint8_t)clampf(rough * 255.0f + 0.5f, 0.0f, 255.0f);
            sv.mat[1] = 0;
            sv.mat[2] = 255;
            sv.mat[3] = (uint8_t)(scalp ? (int)Detail::Hair : (int)Detail::Skin);
            sv.uv[0] = yaw * 0.08f;
            sv.uv[1] = v * 0.24f;
            Vec3 tg = normalizeSafe(du, Vec3(1, 0, 0));
            sv.tan[0] = (int8_t)clampf(tg.x * 127.0f, -127.0f, 127.0f);
            sv.tan[1] = (int8_t)clampf(tg.y * 127.0f, -127.0f, 127.0f);
            sv.tan[2] = (int8_t)clampf(tg.z * 127.0f, -127.0f, 127.0f);
            sv.tan[3] = 127;
            BoneWeight bw;
            bw.bone[0] = bone;
            bw.w[0] = 1.0f;
            packWeights(sv, bw);
            out.verts.push_back(sv);
        }
    }
    for (int iv = 0; iv < NV - 1; ++iv) {
        for (int ia = 0; ia < NA; ++ia) {
            uint32_t a = base + (uint32_t)(iv * NA + ia);
            uint32_t b = base + (uint32_t)(iv * NA + (ia + 1) % NA);
            uint32_t c = base + (uint32_t)((iv + 1) * NA + ia);
            uint32_t d = base + (uint32_t)((iv + 1) * NA + (ia + 1) % NA);
            out.idx.push_back(a); out.idx.push_back(c); out.idx.push_back(b);
            out.idx.push_back(b); out.idx.push_back(c); out.idx.push_back(d);
        }
    }
}

// One tooth. Incisors are flat plates; a canine pulls its biting edge to a point.
static void addTooth(SkinMeshData& out, int bone, const Vec3& c, float w, float h, float d,
                     int slice, bool upper, bool canine) {
    const Vec3 enamel(0.93f, 0.91f, 0.86f);
    const uint32_t base = (uint32_t)out.verts.size();
    for (int i = 0; i < 8; ++i) {
        float sx = (i & 1) ? 1.0f : -1.0f;
        float sy = (i & 2) ? 1.0f : -1.0f;
        float sz = (i & 4) ? 1.0f : -1.0f;
        // Upper teeth bite downward (sy < 0). Lower teeth bite upward.
        const bool edge = upper ? (sy < 0.0f) : (sy > 0.0f);
        float x = sx * w;
        float y = sy * h;
        float z = sz * d;
        if (canine && edge) {
            x *= 0.15f;
            z = d * 0.85f;
            y = sy * h * 1.25f;
        } else if (edge) {
            z = d * 0.15f;   // flat incisal face toward +Z
        }
        SkinVertex sv;
        sv.pos = c + Vec3(x, y, z);
        sv.nrm = normalizeSafe(Vec3(x, y, z), Vec3(0, 0, 1));
        sv.col = enamel * (upper ? 1.0f : 0.94f);
        sv.mat[0] = (uint8_t)clampf((canine ? 0.34f : 0.26f) * 255.0f + 0.5f, 0.0f, 255.0f);
        sv.mat[1] = 0;
        sv.mat[2] = 255;
        sv.mat[3] = (uint8_t)slice;
        sv.uv[0] = sv.pos.x;
        sv.uv[1] = sv.pos.y;
        sv.tan[0] = 127; sv.tan[1] = 0; sv.tan[2] = 0; sv.tan[3] = 127;
        BoneWeight bw;
        bw.bone[0] = bone;
        bw.w[0] = 1.0f;
        packWeights(sv, bw);
        out.verts.push_back(sv);
    }
    const int faces[12][3] = {
        {0,2,4}, {2,6,4}, {1,5,3}, {3,5,7},
        {0,4,1}, {1,4,5}, {2,3,6}, {3,7,6},
        {0,1,2}, {1,3,2}, {4,6,5}, {5,6,7}
    };
    for (int f = 0; f < 12; ++f) {
        out.idx.push_back(base + faces[f][0]);
        out.idx.push_back(base + faces[f][2]);
        out.idx.push_back(base + faces[f][1]);
    }
}

// Pink gum the crowns sit in. The free edge scallops onto each tooth so the
// enamel reads as emerging, not as a box floating in the mouth. Slice 20
// stays on the skull; slice 21 is the lower arch and rides the jaw hinge.
static void addGum(SkinMeshData& out, int bone, bool upper, int slice) {
    const Vec3 pink(0.74f, 0.34f, 0.36f);
    const int NU = 16;
    const int NV = 5;
    const uint32_t base = (uint32_t)out.verts.size();
    for (int iv = 0; iv < NV; ++iv) {
        const float v = (float)iv / (float)(NV - 1);
        for (int iu = 0; iu < NU; ++iu) {
            const float u = (float)iu / (float)(NU - 1);
            const float x = lerpf(-0.020f, 0.020f, u);
            const float taper = 1.0f - 0.35f * std::pow(std::fabs(u * 2.0f - 1.0f), 2.0f);
            const float wave = std::fabs(std::sin(x / 0.0036f * PI));
            const float scallop = 0.0016f * wave;
            float y = upper ? lerpf(1.657f + scallop, 1.672f, v)
                            : lerpf(1.637f - scallop, 1.622f, v);
            float z = lerpf(0.086f, 0.098f, v) * taper + (1.0f - taper) * 0.090f;
            z -= 0.0015f * (1.0f - v);
            SkinVertex sv;
            sv.pos = Vec3(x, y, z);
            sv.nrm = normalizeSafe(Vec3(0.0f, upper ? 0.35f : -0.35f, 1.0f), Vec3(0, 0, 1));
            sv.col = pink * lerpf(0.82f, 1.0f, v);
            sv.mat[0] = (uint8_t)clampf(0.48f * 255.0f + 0.5f, 0.0f, 255.0f);
            sv.mat[1] = 0;
            sv.mat[2] = 255;
            sv.mat[3] = (uint8_t)slice;
            sv.uv[0] = x;
            sv.uv[1] = y;
            sv.tan[0] = 127; sv.tan[1] = 0; sv.tan[2] = 0; sv.tan[3] = 127;
            BoneWeight bw;
            bw.bone[0] = bone;
            bw.w[0] = 1.0f;
            packWeights(sv, bw);
            out.verts.push_back(sv);
        }
    }
    for (int iv = 0; iv < NV - 1; ++iv) {
        for (int iu = 0; iu < NU - 1; ++iu) {
            uint32_t a = base + (uint32_t)(iv * NU + iu);
            uint32_t b = a + 1;
            uint32_t c = a + (uint32_t)NU;
            uint32_t d = c + 1;
            out.idx.push_back(a); out.idx.push_back(c); out.idx.push_back(b);
            out.idx.push_back(b); out.idx.push_back(c); out.idx.push_back(d);
        }
    }
}

// Vermillion roll. v = 0 is the lip line (skin meeting colour), v = 1 is the
// wet edge inside the mouth. The middle of that span is the fullest part.
static void addLipRoll(SkinMeshData& out, int bone, bool upper, int slice,
                       const Vec3& verm, const Vec3& lineCol) {
    const int NU = 13;
    const int NV = 6;
    const uint32_t base = (uint32_t)out.verts.size();
    for (int iv = 0; iv < NV; ++iv) {
        const float v = (float)iv / (float)(NV - 1);
        const float roll = std::sin(v * PI);
        for (int iu = 0; iu < NU; ++iu) {
            const float u = (float)iu / (float)(NU - 1) * 2.0f - 1.0f;
            const float width = 0.024f * (1.0f - 0.22f * u * u * u * u);
            const float x = u * width;
            // Cupid's bow: two peaks and a central dip on the upper lip line.
            const float bow = upper ? (0.0026f * std::cos(u * TWO_PI)) : (0.0008f * std::cos(u * PI));
            float y, z;
            if (upper) {
                y = lerpf(1.674f + bow, 1.652f, v);
                z = 0.090f + roll * 0.012f + v * 0.004f;
            } else {
                y = lerpf(1.618f - bow * 0.4f, 1.640f, v);
                z = 0.088f + roll * 0.010f + v * 0.003f;
            }
            SkinVertex sv;
            sv.pos = Vec3(x, y, z);
            const float ny = upper ? lerpf(0.65f, -0.15f, v) : lerpf(-0.65f, 0.15f, v);
            sv.nrm = normalizeSafe(Vec3(u * 0.25f, ny, 0.8f + roll), Vec3(0, 0, 1));
            sv.col = lerp(lineCol, verm, smoothstep01(v * 1.4f));
            const float rough = lerpf(0.55f, 0.26f, v);
            sv.mat[0] = (uint8_t)clampf(rough * 255.0f + 0.5f, 0.0f, 255.0f);
            sv.mat[1] = 0;
            sv.mat[2] = 255;
            sv.mat[3] = (uint8_t)slice;
            sv.uv[0] = x;
            sv.uv[1] = y;
            sv.tan[0] = 127; sv.tan[1] = 0; sv.tan[2] = 0; sv.tan[3] = 127;
            BoneWeight bw;
            bw.bone[0] = bone;
            bw.w[0] = 1.0f;
            packWeights(sv, bw);
            out.verts.push_back(sv);
        }
    }
    for (int iv = 0; iv < NV - 1; ++iv) {
        for (int iu = 0; iu < NU - 1; ++iu) {
            uint32_t a = base + (uint32_t)(iv * NU + iu);
            uint32_t b = a + 1;
            uint32_t c = a + (uint32_t)NU;
            uint32_t d = c + 1;
            out.idx.push_back(a); out.idx.push_back(c); out.idx.push_back(b);
            out.idx.push_back(b); out.idx.push_back(c); out.idx.push_back(d);
        }
    }
}

// Folded ear: helix rim, antihelix, concha bowl, tragus, and a lobe that
// hangs off the bottom and meets the temple. Both sides of the shell are
// emitted so the bowl is visible. High curvature still picks up the skin
// transmission the shader already has.
static Vec3 earPoint(int side, float u, float v) {
    float cy = (v - 0.46f) / 0.50f;
    float cz = (u - 0.46f) / 0.50f;
    const float r = std::sqrt(cy * cy + cz * cz);
    const float mask = saturate(1.20f - r);
    float y = lerpf(1.700f, lerpf(1.656f, 1.732f, std::pow(v, 0.82f)), mask);
    float z = lerpf(0.008f, lerpf(-0.010f, 0.026f, u), mask);
    y -= smoothstep01((0.20f - v) / 0.20f) * 0.006f;

    float x = 0.071f;
    const float rim = std::exp(-sq((r - 0.88f) / 0.14f)) * smoothstep01((v - 0.12f) / 0.20f);
    x += rim * 0.007f;
    const float anti = std::exp(-sq((r - 0.42f) / 0.11f)) * smoothstep01((v - 0.22f) / 0.16f);
    x += anti * 0.0045f;
    const float concha = std::exp(-sq((v - 0.44f) / 0.11f)) * std::exp(-sq((u - 0.58f) / 0.12f));
    x -= concha * 0.006f;
    const float tragus = std::exp(-sq((v - 0.40f) / 0.055f)) * std::exp(-sq((u - 0.86f) / 0.055f));
    x += tragus * 0.006f;
    const float lobe = smoothstep01((0.24f - v) / 0.24f);
    x += lobe * 0.0025f;
    return Vec3((float)side * x, y, z);
}

static void addEarSurface(SkinMeshData& out, int bone, int side, const Vec3& skin) {
    const int NU = 14;
    const int NV = 16;
    auto emit = [&](float xBias, float nSign) {
        const uint32_t base = (uint32_t)out.verts.size();
        for (int iv = 0; iv < NV; ++iv) {
            const float v = (float)iv / (float)(NV - 1);
            for (int iu = 0; iu < NU; ++iu) {
                const float u = (float)iu / (float)(NU - 1);
                const float e = 0.03f;
                Vec3 p = earPoint(side, u, v);
                p.x += (float)side * xBias;
                Vec3 du = earPoint(side, clampf(u + e, 0.0f, 1.0f), v) -
                          earPoint(side, clampf(u - e, 0.0f, 1.0f), v);
                Vec3 dv = earPoint(side, u, clampf(v + e, 0.0f, 1.0f)) -
                          earPoint(side, u, clampf(v - e, 0.0f, 1.0f));
                Vec3 n = normalizeSafe(cross(dv, du) * nSign, Vec3((float)side, 0, 0));
                SkinVertex sv;
                sv.pos = p;
                sv.nrm = n;
                sv.col = skin * lerpf(0.92f, 1.0f, v);
                sv.mat[0] = (uint8_t)clampf(kRoughSkin * 255.0f + 0.5f, 0.0f, 255.0f);
                sv.mat[1] = 0;
                sv.mat[2] = 255;
                sv.mat[3] = (uint8_t)Detail::Skin;
                sv.uv[0] = p.z;
                sv.uv[1] = p.y;
                Vec3 tg = normalizeSafe(du, Vec3(0, 1, 0));
                sv.tan[0] = (int8_t)clampf(tg.x * 127.0f, -127.0f, 127.0f);
                sv.tan[1] = (int8_t)clampf(tg.y * 127.0f, -127.0f, 127.0f);
                sv.tan[2] = (int8_t)clampf(tg.z * 127.0f, -127.0f, 127.0f);
                sv.tan[3] = 127;
                BoneWeight bw;
                bw.bone[0] = bone;
                bw.w[0] = 1.0f;
                packWeights(sv, bw);
                out.verts.push_back(sv);
            }
        }
        for (int iv = 0; iv < NV - 1; ++iv) {
            for (int iu = 0; iu < NU - 1; ++iu) {
                uint32_t a = base + (uint32_t)(iv * NU + iu);
                uint32_t b = a + 1;
                uint32_t c = a + (uint32_t)NU;
                uint32_t d = c + 1;
                if (nSign > 0.0f) {
                    out.idx.push_back(a); out.idx.push_back(c); out.idx.push_back(b);
                    out.idx.push_back(b); out.idx.push_back(c); out.idx.push_back(d);
                } else {
                    out.idx.push_back(a); out.idx.push_back(b); out.idx.push_back(c);
                    out.idx.push_back(b); out.idx.push_back(d); out.idx.push_back(c);
                }
            }
        }
    };
    emit(0.0f, 1.0f);
    emit(-0.0004f, -1.0f);
}

// ---------------------------------------------------------------------------
//  The face
//
//  The cranium is addSculptedHead: brow, cheeks, chin, philtrum and the nose
//  are the same surface. What a grid still cannot carry - eyes, lids, teeth,
//  the tongue - stays as small pieces on the head bone. The jaw hinge in the
//  shader swings the lower set.
// ---------------------------------------------------------------------------
static void addFace(SkinMeshData& out, const HumanRig& rig, const BodyPalette& pal) {
    const int  b = rig.head;
    const Vec3 skin = pal.skin;
    // Shadowed skin: lips and the crease under the brow are not a different
    // material, only skin that little light reaches.
    const Vec3 lips = Vec3(skin.x * 0.92f, skin.y * 0.66f, skin.z * 0.64f);

    // Every depth below is measured against the skull surface, which sits at
    // z = ring centre + its depth radius: about 0.103 at the eye line and 0.097
    // at the brow. Place a feature shallower than that and it simply vanishes
    // INSIDE the head - which is exactly what the first version of this did.
    const float kFaceZ = 0.1030f;

    // Eyebrow hair sits on the sculpted ridge. The ridge itself is the
    // surface, not a second tube.
    for (int s = -1; s <= 1; s += 2) {
        const float x = (float)s;
        const Vec3 hair = pal.hair * 0.82f;
        std::vector<TubeNode> t;
        const float bx[5] = { 0.010f, 0.022f, 0.034f, 0.046f, 0.056f };
        const float by[5] = { 1.724f, 1.730f, 1.728f, 1.722f, 1.714f };
        const float bz[5] = { 0.108f, 0.104f, 0.096f, 0.086f, 0.074f };
        for (int i = 0; i < 5; ++i)
            t.push_back({ Vec3(x * bx[i], by[i], bz[i]), b, 0.0024f, 0.0016f, 0.7f,
                          hair, kRoughHair, 0.0f, (int)Detail::Hair });
        addTube(out, t, 6, 1, true, true, b);
    }

    // ---- eyes: a white ball and a dark iris just in front of it ----
    //
    // The ball is also the anchor for the lids and lashes below, so its centre
    // and radius are named once here and everything else is written as a
    // fraction of the radius. Placing a lid against a hand-tuned z rather than
    // against THIS sphere is the same bug that put the first eyes inside the
    // skull, one scale down - and it hides better, because a lid that floats a
    // millimetre off only shows once the head turns.
    const float kEyeR = 0.0115f;
    const float kEyeX = 0.0300f;
    const float kEyeY = 1.7005f;
    const float kEyeZ = kFaceZ - 0.0140f;
    // A twelve millimetre iris on a twenty three millimetre ball. Get this
    // ratio wrong upwards and the only expression the face has is surprise.
    const float kIrisR = 0.0060f;

    // A point on a shell around one eyeball: dx across the face, dy up, and
    // whatever depth keeps it on that shell. dx is signed so -dx is always
    // towards the nose, which lets one list of numbers serve both eyes.
    auto eyeShell = [&](int s, float dx, float dy, float R) {
        const float k = R * R - dx * dx - dy * dy;
        return Vec3((float)s * (kEyeX + dx), kEyeY + dy,
                    kEyeZ + std::sqrt(k > 1e-7f ? k : 1e-7f));
    };

    for (int s = -1; s <= 1; s += 2) {
        const float x = (float)s * kEyeX;
        // Just proud of the skull: the loft has no socket to sink into, so a
        // millimetre of bulge is the only thing that reads as an eye at all.
        // Sclera is not cheek skin: no pores, no scatter. The shader tags
        // slices past the detail array as eye regions.
        addBall(out, Vec3(x, kEyeY, kEyeZ), kEyeR, b,
                Vec3(0.93f, 0.90f, 0.86f), 0.42f, 8, 10);
        // Brown iris, sitting on the ball. The cornea highlight is shaded,
        // not a third mesh - an opaque shell would hide this.
        addBall(out, Vec3(x, kEyeY, kEyeZ + kEyeR - kIrisR * 0.55f), kIrisR, b,
                Vec3(0.16f, 0.07f, 0.035f), 0.55f, 9, 8);
        // Pupil, a smaller darker cap in front of the iris.
        const float kPupilR = 0.0026f;
        addBall(out, Vec3(x, kEyeY, kEyeZ + kEyeR - kPupilR * 0.35f), kPupilR, b,
                Vec3(0.015f, 0.012f, 0.010f), 0.40f, 9, 6);
    }

    // ---- lids, and the lash line that ends them ----
    //
    // Without these an eye is a bead resting on a cheek. What makes a real one
    // read is that skin OVERLAPS the ball top and bottom, and that the overlap
    // stops in a dark line: the lash line does most of the work, the lid itself
    // mostly supplies the shadow above it.
    {
        const float E     = kEyeR;                 // every number below is in eye radii
        const float Rlid  = kEyeR + 0.0017f;
        const float Rlash = kEyeR + 0.0009f;
        const Vec3  lidC  = skin * 0.94f;
        const Vec3  lidIn = skin * 0.78f;          // the corners, in shadow
        const Vec3  lash  = Vec3(0.030f, 0.024f, 0.021f);

        // dx and dy of the tube centre, then its half height and half depth.
        // The upper lid margin - centre minus half height - has to cross the
        // TOP of the iris and no more. A lid that clears the iris completely is
        // the whole of what people mean when they say a model stares.
        const float upper[5][4] = {
            { -1.09f, -0.14f, 0.23f, 0.17f },
            { -0.60f,  0.58f, 0.31f, 0.23f },
            {  0.00f,  0.72f, 0.32f, 0.24f },
            {  0.62f,  0.54f, 0.30f, 0.23f },
            {  1.09f, -0.22f, 0.23f, 0.17f },
        };
        const float lower[5][4] = {
            { -0.90f, -0.30f, 0.17f, 0.14f },
            { -0.50f, -0.62f, 0.23f, 0.17f },
            {  0.00f, -0.72f, 0.24f, 0.18f },
            {  0.50f, -0.62f, 0.23f, 0.17f },
            {  0.90f, -0.32f, 0.17f, 0.14f },
        };

        for (int s = -1; s <= 1; s += 2) {
            for (int low = 0; low < 2; ++low) {
                const float (*row)[4] = low ? lower : upper;
                std::vector<TubeNode> lid, line;
                for (int i = 0; i < 5; ++i) {
                    const Vec3 c   = eyeShell(s, row[i][0] * E, row[i][1] * E, Rlid);
                    const Vec3 col = (i == 0 || i == 4) ? lidIn : lidC;
                    lid.push_back({ c, b, row[i][2] * E, row[i][3] * E, 0.8f, col,
                                    kRoughSkin, 0.0f, low ? 17 : 16 });

                    // The lash line is placed at the lid's OWN margin - the
                    // edge facing the iris - rather than at a fixed offset, so
                    // retuning a lid drags its lashes with it.
                    const float margin = low ? (row[i][1] + row[i][2]) * E - 0.0005f
                                             : (row[i][1] - row[i][2]) * E + 0.0005f;
                    // Lower lashes are far fainter than upper ones; drawing
                    // them at the same weight is what gives a face eyeliner.
                    line.push_back({ eyeShell(s, row[i][0] * E, margin, Rlash), b,
                                     low ? 0.0006f : 0.0010f, low ? 0.0008f : 0.0012f,
                                     1.0f, low ? lash * 1.55f : lash, 0.42f, 0.0f,
                                     low ? 19 : 18 });
                }
                addTube(out, lid,  8, 2, true, true, b);
                addTube(out, line, 6, 2, true, true, b);
            }
        }
    }

    // ---- mouth ----
    // Upper teeth stay on the skull (slice 10). Lower teeth (13), the lower
    // lip (14) and the tongue (15) are still weighted to the head, but the
    // vertex shader swings them about a hinge under the ear so the mouth
    // breathes and occasionally parts further. The cavity does not swing.
    {
        const Vec3 cavity(0.05f, 0.012f, 0.012f);
        const Vec3 tongue(0.62f, 0.28f, 0.30f);
        std::vector<TubeNode> hole;
        hole.push_back({ Vec3(-0.012f, 1.646f, kFaceZ - 0.022f), b, 0.006f, 0.008f, 0.8f, cavity, 0.92f, 0.0f, 11 });
        hole.push_back({ Vec3( 0.012f, 1.646f, kFaceZ - 0.022f), b, 0.006f, 0.008f, 0.8f, cavity, 0.92f, 0.0f, 11 });
        addTube(out, hole, 8, 1, true, true, b);

        std::vector<TubeNode> tong;
        tong.push_back({ Vec3(0.0f, 1.640f, kFaceZ - 0.028f), b, 0.007f, 0.004f, 0.7f, tongue, 0.48f, 0.0f, 15 });
        tong.push_back({ Vec3(0.0f, 1.642f, kFaceZ - 0.016f), b, 0.009f, 0.005f, 0.65f, tongue, 0.48f, 0.0f, 15 });
        tong.push_back({ Vec3(0.0f, 1.644f, kFaceZ - 0.008f), b, 0.006f, 0.0035f, 0.7f, tongue * 1.05f, 0.42f, 0.0f, 15 });
        addTube(out, tong, 8, 1, true, true, b);

        // Separate crowns. Upper row stays on the skull (slice 10). Lower
        // row is slice 13, so the existing jaw hinge carries it.
        const float uz = kFaceZ - 0.006f;
        const float lz = kFaceZ - 0.008f;
        const float ux[3] = { 0.0036f, 0.0100f, 0.0165f };
        const float uw[3] = { 0.0034f, 0.0026f, 0.0022f };
        const float uh[3] = { 0.0046f, 0.0040f, 0.0052f };
        const bool canine[3] = { false, false, true };
        addGum(out, b, true, 20);
        addGum(out, b, false, 21);
        for (int s = -1; s <= 1; s += 2) {
            for (int i = 0; i < 3; ++i) {
                addTooth(out, b, Vec3((float)s * ux[i], 1.654f, uz),
                         uw[i], uh[i], 0.0018f, 10, true, canine[i]);
                addTooth(out, b, Vec3((float)s * ux[i] * 0.92f, 1.634f, lz),
                         uw[i] * 0.90f, uh[i] * 0.82f, 0.0016f, 13, false, canine[i]);
            }
        }
    }

    // Vermillion rolls. The outer row is the lip line (skin colour); the
    // middle of the strip is the red roll. Lower roll is slice 14.
    {
        const Vec3 lineCol = skin * 0.72f;
        addLipRoll(out, b, true, (int)Detail::Skin, lips, lineCol);
        addLipRoll(out, b, false, 14, lips * 0.94f, lineCol * 0.95f);
    }

    for (int s = -1; s <= 1; s += 2)
        addEarSurface(out, b, s, skin);
}

// A flat ribbon, both sides, slice 12. The pixel shader cuts strands out of
// it with clip(), so the silhouette is hairs and not a pipe. The tangent
// runs across the card; the fibre direction the highlight uses is along it.
static void addHairCard(SkinMeshData& out, int bone, const Vec3& a, const Vec3& b,
                        const Vec3& across, const Vec3& color) {
    Vec3 n = normalizeSafe(cross(b - a, across), Vec3(0, 0, 1));
    Vec3 tangent = normalizeSafe(across, Vec3(1, 0, 0));
    auto push = [&](const Vec3& p, const Vec3& nn, float u, float v) {
        SkinVertex sv;
        sv.pos = p;
        sv.nrm = nn;
        sv.col = color;
        sv.mat[0] = (uint8_t)clampf(kRoughHair * 255.0f + 0.5f, 0.0f, 255.0f);
        sv.mat[1] = 0;
        sv.mat[2] = 255;
        sv.mat[3] = 12;
        sv.uv[0] = u;
        sv.uv[1] = v;
        sv.tan[0] = (int8_t)clampf(tangent.x * 127.0f, -127.0f, 127.0f);
        sv.tan[1] = (int8_t)clampf(tangent.y * 127.0f, -127.0f, 127.0f);
        sv.tan[2] = (int8_t)clampf(tangent.z * 127.0f, -127.0f, 127.0f);
        sv.tan[3] = 127;
        BoneWeight bw;
        bw.bone[0] = bone;
        bw.w[0] = 1.0f;
        packWeights(sv, bw);
        out.verts.push_back(sv);
    };
    auto side = [&](const Vec3& nn, bool back) {
        uint32_t base = (uint32_t)out.verts.size();
        push(a - across, nn, 0.0f, 0.0f);
        push(a + across, nn, 1.0f, 0.0f);
        push(b - across, nn, 0.0f, 1.0f);
        push(b + across, nn, 1.0f, 1.0f);
        if (!back) {
            out.idx.push_back(base); out.idx.push_back(base + 2); out.idx.push_back(base + 1);
            out.idx.push_back(base + 1); out.idx.push_back(base + 2); out.idx.push_back(base + 3);
        } else {
            out.idx.push_back(base); out.idx.push_back(base + 1); out.idx.push_back(base + 2);
            out.idx.push_back(base + 1); out.idx.push_back(base + 3); out.idx.push_back(base + 2);
        }
    };
    side(n, false);
    side(-n, true);
}

// Cards off the crown and a fringe, crossed so a side view still has strands.
// The coloured cap underneath stays a solid loft.
static void addHairStrands(SkinMeshData& out, const HumanRig& rig, const Vec3& hair) {
    const int b = rig.head;
    auto place = [&](float ang, float radius, float y, float len, float drop, const Vec3& col) {
        Vec3 a(std::sin(ang) * radius, y, std::cos(ang) * radius * 0.72f - 0.008f);
        Vec3 dir = normalize(Vec3(std::sin(ang) * 0.35f, drop, std::cos(ang) * 0.25f));
        Vec3 tip = a + dir * len;
        Vec3 side = cross(dir, Vec3(0, 1, 0));
        if (lengthSq(side) < 1e-4f) side = cross(dir, Vec3(0, 0, 1));
        side = normalize(side);
        Vec3 sideB = normalize(cross(dir, side));
        addHairCard(out, b, a, tip, side * 0.0070f, col);
        addHairCard(out, b, a, tip, (side * 0.30f + sideB) * 0.0055f, col * 0.88f);
    };
    // A cap of cards from one temple, around the back, to the other. The
    // face itself (angle near 0, +Z) is left for the fringe below.
    const int around = 16;
    for (int i = 0; i < around; ++i) {
        float u = (float)i / (float)(around - 1);
        float ang = lerpf(0.70f, TWO_PI - 0.70f, u);
        float back = saturate(-std::cos(ang));
        place(ang, 0.062f, 1.792f, lerpf(0.040f, 0.100f, back), lerpf(-0.55f, -0.95f, back), hair);
    }
    // A shorter layer sitting outside the first, so the cut has thickness.
    for (int i = 0; i < 8; ++i) {
        float ang = lerpf(1.1f, TWO_PI - 1.1f, (float)i / 7.0f);
        place(ang, 0.074f, 1.778f, 0.055f, -0.70f, hair * 0.75f);
    }
    // Fringe, short, over the forehead.
    for (int i = -2; i <= 2; ++i) {
        float x = (float)i * 0.014f;
        Vec3 a(x, 1.770f, 0.058f);
        Vec3 dir = normalize(Vec3(x * 0.4f, -0.45f, 0.90f));
        Vec3 tip = a + dir * 0.030f;
        Vec3 side = normalize(cross(dir, Vec3(0, 1, 0)));
        addHairCard(out, b, a, tip, side * 0.0060f, hair);
    }
}

// Shirt and neck as one surface on the spine bones that already exist.
// Waist is narrower than the ribs, the chest projects forward, the shoulders
// flare to the clavicles, and the neck rises into the jaw.
static void addSculptedTorso(SkinMeshData& out, const HumanRig& rig, const BodyPalette& pal) {
    const int NA = 22;
    const int NV = 20;
    const uint32_t base = (uint32_t)out.verts.size();
    const float y0 = 0.96f;
    const float y1 = 1.590f;
    auto point = [&](float yaw, float v, float& y) {
        y = lerpf(y0, y1, v);
        const float ca = std::cos(yaw);
        const float sa = std::sin(yaw);
        const float waist = std::exp(-sq((v - 0.26f) / 0.07f));
        const float rib = std::exp(-sq((v - 0.50f) / 0.09f));
        const float shoulder = std::exp(-sq((v - 0.78f) / 0.055f));
        float w = 0.150f + 0.028f * rib - 0.042f * waist;
        w += 0.055f * shoulder * saturate(std::fabs(sa) * 1.6f - 0.25f);
        float depth = 0.112f - 0.018f * waist;
        depth += 0.040f * saturate(ca) * std::exp(-sq((v - 0.55f) / 0.07f));
        const float neck = smoothstep01((v - 0.82f) / 0.18f);
        w = lerpf(w, 0.052f, neck);
        depth = lerpf(depth, 0.046f, neck);
        const float hem = std::exp(-sq((v - 0.20f) / 0.025f));
        w *= 1.0f + 0.10f * hem;
        depth *= 1.0f + 0.08f * hem;
        const float collar = std::exp(-sq((v - 0.80f) / 0.03f));
        w *= 1.0f + 0.16f * collar;
        depth *= 1.0f + 0.14f * collar;
        return Vec3(sa * w, y, ca * depth);
    };
    for (int iv = 0; iv < NV; ++iv) {
        const float v = (float)iv / (float)(NV - 1);
        for (int ia = 0; ia < NA; ++ia) {
            const float yaw = TWO_PI * (float)ia / (float)NA;
            const float e = 0.04f;
            float y = 0.0f;
            Vec3 p = point(yaw, v, y);
            float yA, yB, yC, yD;
            Vec3 du = point(yaw + e, v, yA) - point(yaw - e, v, yB);
            Vec3 dv = point(yaw, clampf(v + e, 0.0f, 1.0f), yC) - point(yaw, clampf(v - e, 0.0f, 1.0f), yD);
            const float ys[6] = { 0.98f, 1.10f, 1.24f, 1.40f, 1.52f, 1.62f };
            const int bs[6] = { rig.pelvis, rig.spine1, rig.spine2, rig.chest, rig.neck, rig.head };
            int seg = 0;
            while (seg < 5 && y > ys[seg + 1]) ++seg;
            float span = ys[seg + 1] - ys[seg];
            float t = span > 1e-4f ? clampf((y - ys[seg]) / span, 0.0f, 1.0f) : 0.0f;
            const float sa = std::sin(yaw);
            const bool neck = v > 0.84f;
            const bool pants = v < 0.18f;
            const bool hem = std::fabs(v - 0.20f) < 0.03f || std::fabs(v - 0.80f) < 0.028f;
            Vec3 col = neck ? pal.skin : (pants ? pal.pants : (hem ? pal.shirtDark : pal.shirt));
            int slice = neck ? (int)Detail::Skin : (pants ? (int)Detail::Denim : (int)Detail::Cloth);
            float rough = neck ? kRoughSkin : (pants ? kRoughDenim : kRoughCloth);
            SkinVertex sv;
            sv.pos = p;
            // du runs round the body, dv up it: du x dv is OUT of the chest.
            // (Until 2026-12-03 it was dv x du and the winding matched it, so
            // the torso was consistently inside out and recomputeNormals at the
            // end of buildCharacter could not tell.)
            sv.nrm = normalizeSafe(cross(du, dv), Vec3(0, 1, 0));
            sv.col = col;
            sv.mat[0] = (uint8_t)clampf(rough * 255.0f + 0.5f, 0.0f, 255.0f);
            sv.mat[1] = 0;
            sv.mat[2] = 255;
            sv.mat[3] = (uint8_t)slice;
            // Cylindrical, in metres. Position-as-UV squashes the sides of
            // the torso into a few texels and the skin photograph smears.
            sv.uv[0] = yaw * 0.15f;
            sv.uv[1] = y;
            Vec3 tg = normalizeSafe(du, Vec3(1, 0, 0));
            sv.tan[0] = (int8_t)clampf(tg.x * 127.0f, -127.0f, 127.0f);
            sv.tan[1] = (int8_t)clampf(tg.y * 127.0f, -127.0f, 127.0f);
            sv.tan[2] = (int8_t)clampf(tg.z * 127.0f, -127.0f, 127.0f);
            sv.tan[3] = 127;
            BoneWeight bw;
            bw.bone[0] = bs[seg];
            bw.w[0] = 1.0f - t;
            bw.bone[1] = bs[seg + 1];
            bw.w[1] = t;
            if (std::fabs(sa) > 0.55f && y > 1.42f && y < 1.52f) {
                bw.bone[2] = sa > 0.0f ? rig.clav[1] : rig.clav[0];
                bw.w[2] = 0.35f;
                bw.w[0] *= 0.65f;
                bw.w[1] *= 0.65f;
            }
            packWeights(sv, bw);
            out.verts.push_back(sv);
        }
    }
    for (int iv = 0; iv < NV - 1; ++iv) {
        for (int ia = 0; ia < NA; ++ia) {
            uint32_t a = base + (uint32_t)(iv * NA + ia);
            uint32_t b = base + (uint32_t)(iv * NA + (ia + 1) % NA);
            uint32_t c = base + (uint32_t)((iv + 1) * NA + ia);
            uint32_t d = base + (uint32_t)((iv + 1) * NA + (ia + 1) % NA);
            out.idx.push_back(a); out.idx.push_back(b); out.idx.push_back(c);
            out.idx.push_back(b); out.idx.push_back(d); out.idx.push_back(c);
        }
    }
}

// ---------------------------------------------------------------------------
// A hand, rather than the cone the arm used to end in.
//
// A pale nail plate. Slice 22 is not skin, so it does not take the scatter.
static void addNail(SkinMeshData& out, int bone, const Vec3& c, const Vec3& along,
                    const Vec3& dorsal, float w, int slice) {
    const Vec3 pale(0.90f, 0.82f, 0.78f);
    Vec3 fwd = normalizeSafe(along, Vec3(0, -1, 0));
    Vec3 up = normalizeSafe(dorsal, Vec3(1, 0, 0));
    Vec3 side = normalizeSafe(cross(fwd, up), Vec3(0, 0, 1));
    const float h = w * 0.62f;
    const float t = w * 0.14f;
    const uint32_t base = (uint32_t)out.verts.size();
    for (int i = 0; i < 8; ++i) {
        float sx = (i & 1) ? 1.0f : -1.0f;
        float sy = (i & 2) ? 1.0f : -1.0f;
        float sz = (i & 4) ? 1.0f : -1.0f;
        SkinVertex sv;
        sv.pos = c + side * (sx * w) + fwd * (sy * h) + up * (sz * t);
        sv.nrm = normalizeSafe(sv.pos - c, up);
        sv.col = pale;
        sv.mat[0] = (uint8_t)clampf(0.32f * 255.0f + 0.5f, 0.0f, 255.0f);
        sv.mat[1] = 0;
        sv.mat[2] = 255;
        sv.mat[3] = (uint8_t)slice;
        sv.uv[0] = sv.pos.x;
        sv.uv[1] = sv.pos.y;
        sv.tan[0] = 127; sv.tan[1] = 0; sv.tan[2] = 0; sv.tan[3] = 127;
        BoneWeight bw;
        bw.bone[0] = bone;
        bw.w[0] = 1.0f;
        packWeights(sv, bw);
        out.verts.push_back(sv);
    }
    const int faces[12][3] = {
        {0,2,4}, {2,6,4}, {1,5,3}, {3,5,7},
        {0,4,1}, {1,4,5}, {2,3,6}, {3,7,6},
        {0,1,2}, {1,3,2}, {4,6,5}, {5,6,7}
    };
    for (int f = 0; f < 12; ++f) {
        out.idx.push_back(base + (uint32_t)faces[f][0]);
        out.idx.push_back(base + (uint32_t)faces[f][2]);
        out.idx.push_back(base + (uint32_t)faces[f][1]);
    }
}

// At arm's length a hand is about thirty pixels, and thirty pixels of cone is
// the single loudest "this is a mannequin" signal a body has - louder than the
// face, because there are two of them and they are always in shot. What has to
// be there is not detail: it is that the silhouette has GAPS in it. Four
// separate fingers with air between them read as a hand at any distance where a
// smooth blob reads as a mitten.
//
// The arm hangs, so the palm faces the thigh. That fixes the axes: the fingers
// spread front to back, the palm's thickness is across the body, and the thumb
// points forward. Getting this backwards gives a hand rotated ninety degrees,
// which looks broken rather than merely simple.
static void addHand(SkinMeshData& out, const HumanRig& rig, int side, const Vec3& skin) {
    const int b = rig.hand[side];
    const Vec3 w = rig.skel.bindWorldPos[rig.hand[side]];
    const Vec3 e = rig.skel.bindWorldPos[rig.handEnd[side]];
    const float len = length(e - w);
    if (len < 1e-4f) return;

    const Vec3 down  = normalizeSafe(e - w, Vec3(0, -1, 0));   // wrist to fingertip
    const Vec3 fwd   = Vec3(0, 0, 1);                          // fingers spread along this
    // Towards the body's midline: which way the thumb and the palm face.
    const float inward = (w.x < 0.0f) ? 1.0f : -1.0f;
    const Vec3 palmN = Vec3(inward, 0, 0);

    const float kRough = kRoughSkin;
    auto at = [&](float alongHand, float acrossSpread, float outOfPalm) {
        return w + down * (len * alongHand) + fwd * acrossSpread + palmN * outOfPalm;
    };

    // ---- palm ----
    // r1 is the thickness across the body, r2 the width front to back: a palm
    // is about twice as wide as it is thick, and a ring that forgets this is
    // the round wrist problem one joint further down.
    {
        std::vector<TubeNode> t;
        t.push_back({ at(0.00f, 0.0f, 0.0f), b, 0.021f, 0.028f, 0.8f,  skin, kRough, 0.0f, (int)Detail::Skin });
        t.push_back({ at(0.30f, 0.0f, 0.0f), b, 0.016f, 0.040f, 0.60f, skin, kRough, 0.0f, (int)Detail::Skin });
        t.push_back({ at(0.54f, 0.0f, 0.0f), b, 0.014f, 0.040f, 0.60f, skin, kRough, 0.0f, (int)Detail::Skin });
        addTube(out, t, 10, 2, true, true, rig.lowerarm[side]);
    }

    // Index first, so the spread runs forward to back like a real hand seen
    // from the side. Lengths are the real proportions - the middle finger is
    // the longest and the little finger is much shorter than the rest, and a
    // hand with four equal fingers looks like a glove.
    // The rig's hand is 140 mm wrist to fingertip, so these are real millimetres
    // divided by that: a finger is about 16 mm across, not 22, and they sit
    // 21 mm apart. Those two numbers together are the entire trick - at 20 mm
    // apart and 22 across they overlap into one mass, and all the anatomy in
    // the world does not help once the gaps have closed.
    //                        spread    length   base radius
    const float fingers[4][3] = {
        {  0.0315f,  0.42f,  0.0080f },   // index
        {  0.0105f,  0.46f,  0.0082f },   // middle
        { -0.0105f,  0.43f,  0.0076f },   // ring
        { -0.0315f,  0.35f,  0.0066f },   // little
    };
    for (int k = 0; k < 4; ++k) {
        const float spread = fingers[k][0];
        const float fl = fingers[k][1];
        const float r = fingers[k][2];
        // A relaxed hand is not flat: the fingers curl slightly towards the
        // palm, and the little finger curls most. Straight fingers read as a
        // hand held deliberately open, which nobody does while walking.
        const float curl = 0.06f + 0.02f * (float)k;
        std::vector<TubeNode> t;
        const Vec3 crease = skin * 0.72f;
        const int fingerSlice = 40 + k;
        const Vec3 knuckle = at(0.54f, spread, 0.0f);
        t.push_back({ knuckle, b, r, r, 0.85f, skin, kRough, 0.0f, fingerSlice });
        t.push_back({ at(0.54f + fl * 0.48f, spread * 1.03f, len * curl * 0.45f), b, r * 0.78f, r * 0.80f, 0.85f, crease, kRough, 0.0f, fingerSlice });
        t.push_back({ at(0.54f + fl * 0.62f, spread * 1.05f, len * curl * 0.6f), b, r * 0.86f, r * 0.88f, 0.85f, skin, kRough, 0.0f, fingerSlice });
        t.push_back({ at(0.54f + fl, spread * 1.08f, len * curl), b, r * 0.64f, r * 0.68f, 0.9f, skin, kRough, 0.0f, fingerSlice });
        addTube(out, t, 8, 2, true, true, b);
        const Vec3 tip = at(0.54f + fl, spread * 1.08f, len * curl);
        addNail(out, b, tip - palmN * (r * 0.45f), down, -palmN, r * 0.85f, 50 + k);
    }

    // The thumb leaves the hand from much further back than the fingers do and
    // points across them, not alongside. That angle is most of what says thumb.
    {
        std::vector<TubeNode> t;
        const Vec3 knuckle = at(0.18f, 0.024f, 0.002f);
        t.push_back({ knuckle, b, 0.0115f, 0.0125f, 0.8f, skin, kRough, 0.0f, 44 });
        t.push_back({ at(0.34f,  0.050f, 0.010f), b, 0.0098f, 0.0106f, 0.8f, skin, kRough, 0.0f, 44 });
        t.push_back({ at(0.48f,  0.072f, 0.020f), b, 0.0072f, 0.0080f, 0.9f, skin, kRough, 0.0f, 44 });
        addTube(out, t, 8, 2, true, true, b);
        addNail(out, b, at(0.50f, 0.074f, 0.014f), normalizeSafe(Vec3(0, -0.2f, 1), Vec3(0, 0, 1)),
                -palmN, 0.007f, 54);
    }

    // Thenar pad: the meat at the base of the thumb, on the palm side.
    {
        std::vector<TubeNode> t;
        t.push_back({ at(0.14f, 0.010f, 0.002f), b, 0.010f, 0.012f, 0.7f, skin, kRough, 0.0f, (int)Detail::Skin });
        t.push_back({ at(0.26f, 0.022f, 0.010f), b, 0.016f, 0.014f, 0.65f, skin, kRough, 0.0f, (int)Detail::Skin });
        t.push_back({ at(0.36f, 0.016f, 0.004f), b, 0.009f, 0.010f, 0.75f, skin, kRough, 0.0f, (int)Detail::Skin });
        addTube(out, t, 8, 1, true, true, b);
    }
}

// Shirt as its own surface, a centimetre and a half outside the torso.
// The neck, the hands and the face stay the skin underneath. Collar, hem
// and the shoulder seam are geometry, not a darker paint on the body.
static void addShirtShell(SkinMeshData& out, const HumanRig& rig, const BodyPalette& pal) {
    const int NA = 22;
    const int NV = 16;
    const uint32_t base = (uint32_t)out.verts.size();
    const float y0 = 0.96f;
    const float y1 = 1.590f;
    const float vLo = 0.16f;
    const float vHi = 0.81f;
    auto point = [&](float yaw, float v, float& y) {
        y = lerpf(y0, y1, v);
        const float ca = std::cos(yaw);
        const float sa = std::sin(yaw);
        const float waist = std::exp(-sq((v - 0.26f) / 0.07f));
        const float rib = std::exp(-sq((v - 0.50f) / 0.09f));
        const float shoulder = std::exp(-sq((v - 0.78f) / 0.055f));
        float w = 0.150f + 0.028f * rib - 0.042f * waist;
        w += 0.055f * shoulder * saturate(std::fabs(sa) * 1.6f - 0.25f);
        float depth = 0.112f - 0.018f * waist;
        depth += 0.040f * saturate(ca) * std::exp(-sq((v - 0.55f) / 0.07f));
        return Vec3(sa * w, y, ca * depth);
    };
    for (int iv = 0; iv < NV; ++iv) {
        const float v = lerpf(vLo, vHi, (float)iv / (float)(NV - 1));
        for (int ia = 0; ia < NA; ++ia) {
            const float yaw = TWO_PI * (float)ia / (float)NA;
            const float e = 0.04f;
            float y = 0.0f;
            Vec3 p = point(yaw, v, y);
            float yA, yB, yC, yD;
            Vec3 du = point(yaw + e, v, yA) - point(yaw - e, v, yB);
            Vec3 dv = point(yaw, clampf(v + e, 0.0f, 1.0f), yC) - point(yaw, clampf(v - e, 0.0f, 1.0f), yD);
            // Out of the body (du x dv, as on the torso), so the cloth stands
            // proud of it. It used to be dv x du, which sank the whole shell
            // 16 mm INSIDE the torso and wound it inside out as well.
            Vec3 n = normalizeSafe(cross(du, dv), Vec3(std::sin(yaw), 0.0f, std::cos(yaw)));
            const float collar = std::exp(-sq((v - 0.80f) / 0.018f));
            const float hem = std::exp(-sq((v - 0.175f) / 0.020f));
            const float sa = std::sin(yaw);
            const float seam = (std::fabs(sa) > 0.55f && v > 0.64f && v < 0.78f) ? 1.0f : 0.0f;
            p += n * (0.016f + 0.012f * collar + 0.010f * hem + 0.005f * seam);
            const float ys[6] = { 0.98f, 1.10f, 1.24f, 1.40f, 1.52f, 1.62f };
            const int bs[6] = { rig.pelvis, rig.spine1, rig.spine2, rig.chest, rig.neck, rig.head };
            int seg = 0;
            while (seg < 5 && y > ys[seg + 1]) ++seg;
            float span = ys[seg + 1] - ys[seg];
            float t = span > 1e-4f ? clampf((y - ys[seg]) / span, 0.0f, 1.0f) : 0.0f;
            const bool band = collar > 0.40f || hem > 0.40f || seam > 0.5f;
            SkinVertex sv;
            sv.pos = p;
            sv.nrm = n;
            sv.col = band ? pal.shirtDark : pal.shirt;
            sv.mat[0] = (uint8_t)clampf(0.94f * 255.0f + 0.5f, 0.0f, 255.0f);
            sv.mat[1] = 0;
            sv.mat[2] = 255;
            sv.mat[3] = (uint8_t)Detail::Cloth;
            sv.uv[0] = yaw * 0.16f;
            sv.uv[1] = y;
            Vec3 tg = normalizeSafe(du, Vec3(1, 0, 0));
            sv.tan[0] = (int8_t)clampf(tg.x * 127.0f, -127.0f, 127.0f);
            sv.tan[1] = (int8_t)clampf(tg.y * 127.0f, -127.0f, 127.0f);
            sv.tan[2] = (int8_t)clampf(tg.z * 127.0f, -127.0f, 127.0f);
            sv.tan[3] = 127;
            BoneWeight bw;
            bw.bone[0] = bs[seg];
            bw.w[0] = 1.0f - t;
            bw.bone[1] = bs[seg + 1];
            bw.w[1] = t;
            if (std::fabs(sa) > 0.55f && y > 1.42f && y < 1.52f) {
                bw.bone[2] = sa > 0.0f ? rig.clav[1] : rig.clav[0];
                bw.w[2] = 0.35f;
                bw.w[0] *= 0.65f;
                bw.w[1] *= 0.65f;
            }
            packWeights(sv, bw);
            out.verts.push_back(sv);
        }
    }
    for (int iv = 0; iv < NV - 1; ++iv) {
        for (int ia = 0; ia < NA; ++ia) {
            uint32_t a = base + (uint32_t)(iv * NA + ia);
            uint32_t b = base + (uint32_t)(iv * NA + (ia + 1) % NA);
            uint32_t c = base + (uint32_t)((iv + 1) * NA + ia);
            uint32_t d = base + (uint32_t)((iv + 1) * NA + (ia + 1) % NA);
            out.idx.push_back(a); out.idx.push_back(b); out.idx.push_back(c);
            out.idx.push_back(b); out.idx.push_back(d); out.idx.push_back(c);
        }
    }
}

void buildCharacter(const HumanRig& rig, SkinMeshData& out, const BodyPalette& pal) {
    out.verts.clear();
    out.idx.clear();

    const Skeleton& s = rig.skel;
    auto P = [&](int bone) { return s.bindWorldPos[bone]; };

    const Vec3 cShirt     = pal.shirt;
    const Vec3 cShirtDark = pal.shirtDark;
    const Vec3 cSkin      = pal.skin;
    const Vec3 cPants     = pal.pants;
    const Vec3 cPantsDark = pal.pantsDark;
    const Vec3 cShoe      = pal.shoe;
    const Vec3 cHair      = pal.hair;

    // Torso is a surface on the spine, not a stack of equal rings. Neck
    // climbs into the jaw. Shirt hem and collar are bands on that surface.
    addSculptedTorso(out, rig, pal);
    addShirtShell(out, rig, pal);
    addSculptedHead(out, rig.head, cSkin, cHair);
    addFace(out, rig, pal);
    addHairStrands(out, rig, cHair);

    // ---- arms ----
    //
    // A limb described by its two ends is a cone, and a cone reads as a stick
    // however well it is lit. What makes an arm an arm is where it is FATTEST,
    // and in two places that is not where anyone would guess: the forearm is
    // wider at its belly than the elbow is, and the elbow itself is wider than
    // the arm just above it. Drop those two and the whole thing tapers
    // uniformly from shoulder to wrist, which is exactly the stick.
    for (int i = 0; i < 2; ++i) {
        const Vec3 pSho = P(rig.upperarm[i]);
        const Vec3 pElb = P(rig.lowerarm[i]);
        const Vec3 pWri = P(rig.hand[i]);
        const float sx = (pSho.x < 0.0f) ? -1.0f : 1.0f;
        std::vector<TubeNode> clav;
        clav.push_back({ Vec3(sx * 0.02f, 1.505f, 0.06f), rig.clav[i], 0.014f, 0.010f, 0.7f, cShirt, kRoughCloth, 0.0f, (int)Detail::Cloth });
        clav.push_back({ lerp(P(rig.clav[i]), pSho, 0.55f) + Vec3(0, 0.02f, 0.02f), rig.clav[i], 0.016f, 0.012f, 0.7f, cShirt, kRoughCloth, 0.0f, (int)Detail::Cloth });
        clav.push_back({ lerp(P(rig.clav[i]), pSho, 0.92f) + Vec3(0, 0.03f, 0), rig.upperarm[i], 0.020f, 0.016f, 0.75f, cShirt, kRoughCloth, 0.0f, (int)Detail::Cloth });
        addTube(out, clav, 8, 1, true, true, rig.chest);

        std::vector<TubeNode> delt;
        delt.push_back({ pSho + Vec3(0, 0.04f, 0), rig.upperarm[i], 0.070f, 0.062f, 0.8f, cShirt, kRoughCloth, 0.0f, (int)Detail::Cloth });
        delt.push_back({ lerp(pSho, pElb, 0.16f), rig.upperarm[i], 0.058f, 0.052f, 0.85f, cShirt, kRoughCloth, 0.0f, (int)Detail::Cloth });
        addTube(out, delt, 10, 1, true, false, rig.clav[i]);

        std::vector<TubeNode> t;
        t.push_back({ lerp(pSho, pElb, 0.18f), rig.upperarm[i], 0.052f, 0.050f, 1.0f, cShirt, kRoughCloth, 0.0f, (int)Detail::Cloth });
        t.push_back({ lerp(pSho, pElb, 0.46f), rig.upperarm[i], 0.056f, 0.057f, 1.0f, cShirt, kRoughCloth, 0.0f, (int)Detail::Cloth });
        t.push_back({ lerp(pSho, pElb, 0.87f), rig.upperarm[i], 0.045f, 0.047f, 1.0f, cShirt, kRoughCloth, 0.0f, (int)Detail::Cloth });
        // Crease on the upper arm, just before the joint that bends.
        t.push_back({ lerp(pSho, pElb, 0.96f), rig.upperarm[i], 0.038f, 0.036f, 0.9f, cShirt * 0.55f, kRoughCloth, 0.0f, (int)Detail::Cloth });
        t.push_back({ pElb, rig.lowerarm[i], 0.047f, 0.049f, 0.9f, cShirtDark, kRoughCloth, 0.0f, (int)Detail::Cloth });
        t.push_back({ lerp(pElb, pWri, 0.28f), rig.lowerarm[i], 0.051f, 0.049f, 1.0f, cShirtDark, kRoughCloth, 0.0f, (int)Detail::Cloth });
        t.push_back({ lerp(pElb, pWri, 0.70f), rig.lowerarm[i], 0.039f, 0.038f, 1.0f, cShirt, kRoughCloth, 0.0f, (int)Detail::Cloth });
        // Sleeve hem, then bare wrist.
        t.push_back({ lerp(pElb, pWri, 0.86f), rig.lowerarm[i], 0.044f, 0.042f, 0.85f, cShirtDark, kRoughCloth, 0.0f, (int)Detail::Cloth });
        t.push_back({ pWri, rig.hand[i], 0.021f, 0.028f, 0.85f, cSkin, kRoughSkin, 0.0f, (int)Detail::Skin });
        addTube(out, t, 12, 3, true, true, rig.chest);
        addHand(out, rig, i, cSkin);

        // Sleeve: a second tube outside the arm. It stops at the cuff so the
        // wrist and the hand stay skin. The ring on the elbow is the one the
        // shader bunches when that joint bends.
        {
            const float o = 0.016f;
            const int crease = (i == 0) ? 32 : 33;
            std::vector<TubeNode> sl;
            sl.push_back({ lerp(pSho, pElb, 0.08f), rig.upperarm[i], 0.078f + o, 0.070f + o, 0.85f, cShirtDark, 0.94f, 0.0f, (int)Detail::Cloth });
            sl.push_back({ lerp(pSho, pElb, 0.42f), rig.upperarm[i], 0.058f + o, 0.060f + o, 1.0f, cShirt, 0.94f, 0.0f, (int)Detail::Cloth });
            sl.push_back({ lerp(pSho, pElb, 0.96f), rig.upperarm[i], 0.042f + o, 0.040f + o, 0.9f, cShirtDark, 0.94f, 0.0f, crease });
            sl.push_back({ lerp(pElb, pWri, 0.30f), rig.lowerarm[i], 0.054f + o, 0.052f + o, 1.0f, cShirtDark, 0.94f, 0.0f, (int)Detail::Cloth });
            sl.push_back({ lerp(pElb, pWri, 0.70f), rig.lowerarm[i], 0.042f + o, 0.040f + o, 1.0f, cShirt, 0.94f, 0.0f, (int)Detail::Cloth });
            sl.push_back({ lerp(pElb, pWri, 0.88f), rig.lowerarm[i], 0.052f + o, 0.050f + o, 0.85f, cShirtDark, 0.94f, 0.0f, (int)Detail::Cloth });
            addTube(out, sl, 12, 2, true, true, rig.chest);
        }
    }

    // ---- legs ----
    //
    // The calf is the same lesson as the forearm and more obvious: its belly
    // is wider than the knee above it, it sits HIGH - in the upper third, not
    // the middle - and it is deeper front to back than it is wide. A leg that
    // narrows steadily from hip to ankle is a trouser leg with nobody in it.
    for (int i = 0; i < 2; ++i) {
        const Vec3 pHip = P(rig.thigh[i]);
        const Vec3 pKne = P(rig.calf[i]);
        const Vec3 pAnk = P(rig.foot[i]);
        std::vector<TubeNode> t;
        t.push_back({ pHip + Vec3(0,0.045f,0), rig.thigh[i], 0.102f, 0.102f, 1.0f, cPants, kRoughDenim, 0.0f, (int)Detail::Denim });
        t.push_back({ lerp(pHip, pKne, 0.30f), rig.thigh[i], 0.094f, 0.097f, 1.0f, cPants, kRoughDenim, 0.0f, (int)Detail::Denim });
        t.push_back({ lerp(pHip, pKne, 0.72f), rig.thigh[i], 0.078f, 0.082f, 1.0f, cPants, kRoughDenim, 0.0f, (int)Detail::Denim });
        t.push_back({ lerp(pHip, pKne, 0.94f), rig.thigh[i], 0.066f, 0.062f, 0.85f, cPants * 0.55f, kRoughDenim, 0.0f, (int)Detail::Denim });
        t.push_back({ pKne, rig.calf[i], 0.072f, 0.074f, 0.85f, cPants, kRoughDenim, 0.0f, (int)Detail::Denim });
        t.push_back({ lerp(pKne, pAnk, 0.26f), rig.calf[i], 0.077f, 0.083f, 1.0f, cPants, kRoughDenim, 0.0f, (int)Detail::Denim });
        t.push_back({ lerp(pKne, pAnk, 0.62f), rig.calf[i], 0.061f, 0.065f, 1.0f, cPantsDark, kRoughDenim, 0.0f, (int)Detail::Denim });
        t.push_back({ lerp(pKne, pAnk, 0.82f), rig.calf[i], 0.050f, 0.054f, 1.0f, cPants, kRoughDenim, 0.0f, (int)Detail::Denim });
        t.push_back({ lerp(pKne, pAnk, 0.90f), rig.calf[i], 0.058f, 0.062f, 0.8f, cPantsDark, kRoughDenim, 0.0f, (int)Detail::Denim });
        t.push_back({ pAnk + Vec3(0,0.015f,0), rig.foot[i], 0.048f, 0.050f, 1.0f, cShoe, kRoughLeather, 0.0f, (int)Detail::Leather });
        addTube(out, t, 12, 2, true, false, rig.pelvis);

        // Trousers outside the leg. The hem stops above the shoe. The knee
        // ring is the one that bunches with the calf bone.
        {
            const float o = 0.016f;
            const int crease = (i == 0) ? 34 : 35;
            std::vector<TubeNode> tr;
            tr.push_back({ pHip + Vec3(0, 0.02f, 0), rig.thigh[i], 0.108f + o, 0.108f + o, 1.0f, cPants, 0.92f, 0.0f, (int)Detail::Denim });
            tr.push_back({ lerp(pHip, pKne, 0.40f), rig.thigh[i], 0.090f + o, 0.094f + o, 1.0f, cPants, 0.92f, 0.0f, (int)Detail::Denim });
            tr.push_back({ lerp(pHip, pKne, 0.94f), rig.thigh[i], 0.070f + o, 0.066f + o, 0.85f, cPantsDark, 0.92f, 0.0f, crease });
            tr.push_back({ lerp(pKne, pAnk, 0.28f), rig.calf[i], 0.080f + o, 0.086f + o, 1.0f, cPants, 0.92f, 0.0f, (int)Detail::Denim });
            tr.push_back({ lerp(pKne, pAnk, 0.70f), rig.calf[i], 0.058f + o, 0.062f + o, 1.0f, cPantsDark, 0.92f, 0.0f, (int)Detail::Denim });
            tr.push_back({ lerp(pKne, pAnk, 0.90f), rig.calf[i], 0.070f + o, 0.074f + o, 0.8f, cPantsDark, 0.92f, 0.0f, (int)Detail::Denim });
            addTube(out, tr, 12, 2, true, true, rig.pelvis);
        }
    }

    // ---- shoes: a boxy loft from heel to toe ----
    for (int i = 0; i < 2; ++i) {
        Vec3 f = P(rig.foot[i]);
        Vec3 tp = P(rig.toe[i]);
        std::vector<TubeNode> t;
        t.push_back({ Vec3(f.x, 0.050f, f.z - 0.062f), rig.foot[i], 0.043f, 0.045f, 0.55f, cShoe, kRoughLeather, 0.0f, (int)Detail::Leather });
        t.push_back({ Vec3(f.x, 0.046f, f.z + 0.010f), rig.foot[i], 0.052f, 0.043f, 0.55f, cShoe, kRoughLeather, 0.0f, (int)Detail::Leather });
        t.push_back({ Vec3(tp.x, 0.038f, tp.z - 0.005f), rig.toe[i], 0.050f, 0.036f, 0.55f, cShoe, kRoughLeather, 0.0f, (int)Detail::Leather });
        t.push_back({ Vec3(tp.x, 0.034f, tp.z + 0.060f), rig.toe[i], 0.038f, 0.028f, 0.55f, cShoe, kRoughLeather, 0.0f, (int)Detail::Leather });
        addTube(out, t, 12, 2, true, true, rig.calf[i]);
    }

    recomputeNormals(out);
}

// ---------------------------------------------------------------------------
void buildGround(float halfSize, int divisions, const Vec3& color, SimpleMeshData& out,
                 HeightFn height, void* user) {
    out.verts.clear();
    out.idx.clear();
    int n = divisions + 1;
    const float cell = 2.0f * halfSize / (float)divisions;
    auto at = [&](float x, float z) { return height ? height(user, x, z) : 0.0f; };
    for (int j = 0; j < n; ++j) {
        for (int i = 0; i < n; ++i) {
            SimpleVertex v;
            float u = (float)i / (float)divisions;
            float w = (float)j / (float)divisions;
            float x = lerpf(-halfSize, halfSize, u);
            float z = lerpf(-halfSize, halfSize, w);
            v.pos = Vec3(x, at(x, z), z);
            // Central differences on the same function the simulation uses, so
            // the lighting agrees with the surface bodies actually stand on.
            if (height) {
                const float dx = at(x + cell, z) - at(x - cell, z);
                const float dz = at(x, z + cell) - at(x, z - cell);
                v.nrm = normalize(Vec3(-dx, 2.0f * cell, -dz));
            } else {
                v.nrm = Vec3(0, 1, 0);
            }
            v.col = color;
            v.uv[0] = v.pos.x; v.uv[1] = v.pos.z;   // metres, so detail tiles by distance
            v.tan[0] = 127; v.tan[1] = 0; v.tan[2] = 0; v.tan[3] = -127;
            out.verts.push_back(v);
        }
    }
    for (int j = 0; j < divisions; ++j) {
        for (int i = 0; i < divisions; ++i) {
            uint32_t a = j * n + i;
            uint32_t b = j * n + i + 1;
            uint32_t c = (j + 1) * n + i;
            uint32_t d = (j + 1) * n + i + 1;
            out.idx.push_back(a); out.idx.push_back(c); out.idx.push_back(b);
            out.idx.push_back(b); out.idx.push_back(c); out.idx.push_back(d);
        }
    }
}

// The sea surface, as a grid that follows the camera. Two things make it
// different from the ground:
//   * the spacing GROWS with distance, quadratically. A uniform grid either
//     wastes most of its triangles on water half a kilometre away or runs out
//     of detail at the swimmer's feet; this one is 60 cm across at the camera
//     and tens of metres at the horizon, for the same triangle count.
//   * y is left at zero. Every vertex is displaced by the wave field in the
//     vertex shader, so the mesh itself carries no shape at all.
void buildWaterGrid(float innerStep, int halfCells, float growth, SimpleMeshData& out) {
    out.verts.clear();
    out.idx.clear();
    const int n = halfCells * 2 + 1;

    auto coord = [&](int i) {
        const float a = (float)((i < 0) ? -i : i);
        return ((i < 0) ? -1.0f : 1.0f) * innerStep * a * (1.0f + a * growth);
    };

    for (int j = 0; j < n; ++j) {
        for (int i = 0; i < n; ++i) {
            SimpleVertex v;
            v.pos = Vec3(coord(i - halfCells), 0.0f, coord(j - halfCells));
            v.nrm = Vec3(0, 1, 0);
            v.col = Vec3(1, 1, 1);
            v.uv[0] = v.pos.x; v.uv[1] = v.pos.z;
            v.tan[0] = 127; v.tan[1] = 0; v.tan[2] = 0; v.tan[3] = 127;
            out.verts.push_back(v);
        }
    }
    for (int j = 0; j < n - 1; ++j) {
        for (int i = 0; i < n - 1; ++i) {
            uint32_t a = j * n + i;
            uint32_t b = j * n + i + 1;
            uint32_t c = (j + 1) * n + i;
            uint32_t d = (j + 1) * n + i + 1;
            out.idx.push_back(a); out.idx.push_back(c); out.idx.push_back(b);
            out.idx.push_back(b); out.idx.push_back(c); out.idx.push_back(d);
        }
    }
}

void buildBox(const Vec3& h, const Vec3& color, SimpleMeshData& out) {
    out.verts.clear();
    out.idx.clear();

    struct Face { Vec3 n, u, v; };
    const Face faces[6] = {
        { Vec3( 0, 0,-1), Vec3(-1, 0, 0), Vec3(0, 1, 0) },
        { Vec3( 0, 0, 1), Vec3( 1, 0, 0), Vec3(0, 1, 0) },
        { Vec3(-1, 0, 0), Vec3( 0, 0, 1), Vec3(0, 1, 0) },
        { Vec3( 1, 0, 0), Vec3( 0, 0,-1), Vec3(0, 1, 0) },
        { Vec3( 0, 1, 0), Vec3( 1, 0, 0), Vec3(0, 0, 1) },
        { Vec3( 0,-1, 0), Vec3( 1, 0, 0), Vec3(0, 0,-1) },
    };
    for (int f = 0; f < 6; ++f) {
        const Face& F = faces[f];
        Vec3 c = F.n * Vec3(h.x, h.y, h.z);
        Vec3 uu = F.u * Vec3(h.x, h.y, h.z);
        Vec3 vv = F.v * Vec3(h.x, h.y, h.z);
        uint32_t base = (uint32_t)out.verts.size();
        Vec3 corner[4] = { c - uu - vv, c + uu - vv, c + uu + vv, c - uu + vv };
        float shade[6] = { 0.85f, 0.95f, 0.80f, 0.90f, 1.0f, 0.65f };
        for (int k = 0; k < 4; ++k) {
            SimpleVertex v;
            v.pos = corner[k];
            v.nrm = F.n;
            v.col = color * shade[f];
            // Local metres along the face axes. The vertex shader scales these by
            // the world transform, so a stretched box does not stretch its grain.
            v.uv[0] = dot(corner[k], F.u);
            v.uv[1] = dot(corner[k], F.v);
            v.tan[0] = (int8_t)clampf(F.u.x * 127.0f, -127.0f, 127.0f);
            v.tan[1] = (int8_t)clampf(F.u.y * 127.0f, -127.0f, 127.0f);
            v.tan[2] = (int8_t)clampf(F.u.z * 127.0f, -127.0f, 127.0f);
            v.tan[3] = dot(cross(F.n, F.u), F.v) < 0 ? -127 : 127;
            out.verts.push_back(v);
        }
        // Outward, like every mesh (MeshOrient.h). The corners run round the
        // face in the (u, v) plane, so (0,1,2) has cross u x v; the face table
        // mixes both handednesses, hence the test rather than one fixed order.
        if (dot(cross(F.u, F.v), F.n) > 0.0f) {
            out.idx.push_back(base + 0); out.idx.push_back(base + 1); out.idx.push_back(base + 2);
            out.idx.push_back(base + 0); out.idx.push_back(base + 2); out.idx.push_back(base + 3);
        } else {
            out.idx.push_back(base + 0); out.idx.push_back(base + 2); out.idx.push_back(base + 1);
            out.idx.push_back(base + 0); out.idx.push_back(base + 3); out.idx.push_back(base + 2);
        }
    }
}

} // namespace MeshBuilder
} // namespace pm
