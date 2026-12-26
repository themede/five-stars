#include "BodyFit.h"
#include "Hands.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <unordered_map>

namespace pm {

// ---------------------------------------------------------------------------
//  Faces that exist.
// ---------------------------------------------------------------------------
HeadMarks loftedMarks() { return HeadMarks(); }

// Read off the midline of resident.mesh; the same numbers portraitLocal() in
// common.hlsli works with (eyes at 1.678, everything of hers 0.958 of his).
HeadMarks portraitMarks(bool woman) {
    HeadMarks m;
    // stretch() in forge/lib/portrait/head.h: the sketch's millimetres to the head's.
    const float eye = 1.678f, k = woman ? 1.030f : 1.085f;
    m.eyeY   = eye;
    m.noseY  = eye - 0.0450f * k;
    m.mouthY = eye - 0.0645f * k;
    m.chinY  = eye - 0.1080f * k;
    m.crownY = eye + 0.1300f * k;
    m.eyeX   = woman ? 0.0290f : 0.0300f;         // ballAt() in live.inl, the middle of the eyeball
    m.eyeZ   = woman ? 0.0702f : 0.0726f;
    return m;
}

// face.txt of forge/recipes/person/anatomy_skin.cpp.
HeadMarks anatomicalMarks(bool woman) {
    HeadMarks m;
    m.eyeY = 1.690f; m.noseY = woman ? 1.6435f : 1.6400f; m.mouthY = woman ? 1.6242f : 1.6210f; m.chinY = woman ? 1.5949f : 1.5860f; m.crownY = woman ? 1.796f : 1.799f;
    m.eyeX = woman ? 0.0303f : 0.0315f; m.eyeZ = woman ? 0.0821f : 0.0831f;
    return m;
}

HeadMarks marksForTag(int tag) {
    if (tag == 111 || tag == 113) return anatomicalMarks(false);
    if (tag == 112 || tag == 114) return anatomicalMarks(true);
    if (tag == 104 || tag == 107 || tag == 109) return portraitMarks(false);
    if (tag == 105 || tag == 108 || tag == 110) return portraitMarks(true);
    return loftedMarks();
}

// ---------------------------------------------------------------------------
//  Growth of the head and its features.
// ---------------------------------------------------------------------------
namespace {

// Share of the adult size at 1, 5, 10 and 16 years. Which of these are
// published and which are drawn between published ones: textures.md.
constexpr float kAges[4] = { 1.0f, 5.0f, 10.0f, 16.0f };
constexpr float kVault[4]     = { 0.860f, 0.945f, 0.978f, 1.0f };
constexpr float kLength[4]    = { 0.871f, 0.950f, 0.980f, 1.0f };
constexpr float kZygoma[4]    = { 0.730f, 0.860f, 0.930f, 1.0f };
constexpr float kJaw[4]       = { 0.802f, 0.845f, 0.915f, 1.0f };
constexpr float kEyes[4]      = { 0.852f, 0.900f, 0.960f, 1.0f };
constexpr float kNoseH[4]     = { 0.660f, 0.790f, 0.890f, 1.0f };
constexpr float kNoseW[4]     = { 0.795f, 0.890f, 0.945f, 1.0f };
constexpr float kNoseD[4]     = { 0.550f, 0.700f, 0.850f, 1.0f };
constexpr float kUpperLip[4]  = { 0.816f, 0.930f, 0.970f, 1.0f };
constexpr float kLowerFace[4] = { 0.670f, 0.878f, 0.940f, 1.0f };
constexpr float kMouth[4]     = { 0.700f, 0.820f, 0.910f, 1.0f };
constexpr float kJawDepth[4]  = { 0.650f, 0.795f, 0.900f, 1.0f };
constexpr float kMidDepth[4]  = { 0.775f, 0.850f, 0.925f, 1.0f };
// The adult face those shares are of, mm: crown to nasion, nose, upper lip,
// mouth to chin. Only their sum is used, for the height of the whole head.
constexpr float kFace[4] = { 103.0f, 54.0f, 22.0f, 49.0f };

// Monotone cubic (Fritsch-Carlson) through four points, level after the last.
float along(const float v[4], float age) {
    if (age <= kAges[0]) return v[0];
    if (age >= kAges[3]) return v[3];
    float d[3], m[4];
    for (int i = 0; i < 3; ++i) d[i] = (v[i + 1] - v[i]) / (kAges[i + 1] - kAges[i]);
    m[0] = d[0]; m[3] = 0.0f;
    for (int i = 1; i < 3; ++i) m[i] = d[i - 1] * d[i] <= 0.0f ? 0.0f : 2.0f * d[i - 1] * d[i] / (d[i - 1] + d[i]);
    m[0] = std::min(m[0], 3.0f * d[0]);
    int i = age > kAges[2] ? 2 : (age > kAges[1] ? 1 : 0);
    const float h = kAges[i + 1] - kAges[i], t = (age - kAges[i]) / h, t2 = t * t, t3 = t2 * t;
    return v[i] * (2 * t3 - 3 * t2 + 1) + h * m[i] * (t3 - 2 * t2 + t) +
           v[i + 1] * (3 * t2 - 2 * t3) + h * m[i + 1] * (t3 - t2);
}

} // namespace

HeadGrowth headGrowth(float age, float female) {
    // A girl's face is finished about two years before a boy's; before nine
    // there is nothing between them.
    const float a = age + 2.0f * saturate(female) * smoothstep01((age - 7.0f) / 5.0f);
    HeadGrowth g;
    g.vault = along(kVault, a);         g.length = along(kLength, a);
    g.zygoma = along(kZygoma, a);       g.jaw = along(kJaw, a);
    g.eyes = along(kEyes, a);           g.noseHeight = along(kNoseH, a);
    g.noseWidth = along(kNoseW, a);     g.noseDepth = along(kNoseD, a);
    g.upperLip = along(kUpperLip, a);   g.lowerFace = along(kLowerFace, a);
    g.mouth = along(kMouth, a);         g.jawDepth = along(kJawDepth, a);
    g.midDepth = along(kMidDepth, a);
    g.height = (kFace[0] * g.vault + kFace[1] * g.noseHeight + kFace[2] * g.upperLip + kFace[3] * g.lowerFace) /
               (kFace[0] + kFace[1] + kFace[2] + kFace[3]);
    return g;
}

HeadShape headShapeFor(const BodyPlan& mesh, const BodyPlan& person, const HeadMarks& mk, const Vec3& neck) {
    HeadShape s;
    const HeadGrowth g = headGrowth(person.age, person.female);
    // The head bone brings the crown, the width and the length of the skull to
    // where they were measured (BodyPlan). Everything here is a feature against
    // the skull it sits on.
    const Vec3 &a = mesh.at(BodyZone::Head), &b = person.at(BodyZone::Head);
    const float hx = b.x / a.x, hy = person.headSize / mesh.headSize, hz = b.z / a.z;
    if (!(hy > 0.0f)) return s;
    s.neck[0] = neck.x / hx;
    s.neck[1] = neck.y / hy;
    s.neck[2] = neck.z / hz;
    s.joint = mesh.headY;
    s.on = true;
    const float yy[5] = { mk.chinY, mk.mouthY, mk.noseY, mk.eyeY, mk.crownY };
    for (int i = 0; i < 5; ++i) s.y[i] = yy[i];

    const float kx = 1.0f / g.vault, kz = 1.0f / g.length;
    const float young = saturate((1.0f - g.lowerFace) / 0.18f);
    // The crown of this mesh is at the person's height (build() sees to it). The
    // chin and the eyes go where the plan has them, at any age: glasses, masks
    // and the look are aimed by the plan. Mouth and nose share what is between.
    const HeadMarks lofted = loftedMarks();             // the head BodyPlan::headSize is a share of
    const float chin = yy[4] - (lofted.crownY - lofted.chinY);
    const float eye  = yy[4] - (person.height - person.eyeY) / hy;
    const float low = (yy[1] - yy[0]) * g.lowerFace, lip = (yy[2] - yy[1]) * g.upperLip, bridge = (yy[3] - yy[2]) * g.noseHeight;
    const float ky = (eye - chin) / (low + lip + bridge);
    s.lift[0] = chin - yy[0];
    s.lift[1] = chin + low * ky - yy[1];
    s.lift[2] = chin + (low + lip) * ky - yy[2];
    s.lift[3] = eye - yy[3];
    // Slopes: level at the chin and the crown, where the head meets what is not
    // reshaped; between, nearer to the neighbour that is squeezed, so that no
    // band is squeezed much more than it has to be.
    for (int i = 1; i < 4; ++i) {
        const float l = (s.lift[i] - s.lift[i - 1]) / (s.y[i] - s.y[i - 1]);
        const float r = (s.lift[i + 1] - s.lift[i]) / (s.y[i + 1] - s.y[i]);
        s.slope[i] = 0.3f * std::max(l, r) + 0.7f * std::min(l, r);
    }

    s.side[0] = g.jaw * kx * (1.0f - 0.16f * young);
    s.side[1] = g.jaw * kx;
    s.side[2] = g.zygoma * kx;
    s.side[3] = 0.5f * (g.zygoma + g.vault) * kx;
    s.side[4] = 1.0f;
    s.front[0] = g.mouth * kx * (1.0f - 0.20f * young);     // a small chin under a round jaw
    s.front[1] = g.mouth * kx;
    s.front[2] = g.noseWidth * kx;
    s.front[3] = g.eyes * kx;
    s.front[4] = 1.0f;
    // A child's chin stands well back under a forehead that is nearly there.
    s.deep[0] = g.jawDepth * kz;
    s.deep[1] = 0.5f * (g.jawDepth + g.midDepth) * kz;
    s.deep[2] = g.midDepth * kz;
    s.deep[3] = g.eyes * kz;
    s.deep[4] = 1.0f;

    // An eyeball is a ball at any age, and a child's skull is wider than it is
    // tall: round the eye the height stretches until the eye is nearly round.
    const float across = hx * s.front[3];
    s.eyeTall = clampf(0.95f * across / hy - 1.0f - s.slope[3], -0.10f, 0.35f);
    s.eyeX = mk.eyeX; s.eyeZ = mk.eyeZ;
    // The iris is full size by three and the opening nearly so.
    s.eyeGrow = 0.5f * std::max(0.0f, 1.0f / across - 1.0f) * young;
    // A nose stands 20 mm off a grown face.
    s.nose = 0.020f * std::max(0.0f, 1.0f - g.noseDepth * kz);
    // Cheek fat and the round forehead have no such table: they are drawn, in
    // step with how far the jaw still has to go.
    s.cheek  = 0.0060f * young;
    s.brow   = 0.0040f * young;
    s.ridge  = 0.0030f * young;
    s.corner = 0.14f * young;
    return s;
}

// ---------------------------------------------------------------------------
//  Mirrored line for line by headShapeAt() in docs/skeleton/textures.md. Keep
//  them the same: the card moves the drawn head, this moves the measured one.
// ---------------------------------------------------------------------------
namespace {
inline float ramp(float a, float b, float v) { return smoothstep01((v - a) / (b - a)); }
inline float bump(const Vec3& d, float R) {
    const float f = saturate(1.0f - dot(d, d) / (R * R));
    return f * f;
}
} // namespace

Vec3 HeadShape::at(const Vec3& p) const {
    if (!on) return p;
    const int i = (p.y > y[1] ? 1 : 0) + (p.y > y[2] ? 1 : 0) + (p.y > y[3] ? 1 : 0);
    const float h = y[i + 1] - y[i], t = saturate((p.y - y[i]) / h);
    const float t2 = t * t, u = t2 * (3.0f - 2.0f * t);
    // The back of the head has no features to move.
    const float up = (lift[i] * (1.0f - u) + lift[i + 1] * u +
                      h * t * (1.0f - t) * (slope[i] * (1.0f - t) - slope[i + 1] * t)) * lerpf(0.3f, 1.0f, ramp(-0.060f, 0.040f, p.z));

    const float sd = lerpf(side[i], side[i + 1], u);
    const float fr = lerpf(front[i], front[i + 1], u);
    const float wide = lerpf(sd, fr, ramp(0.015f, 0.075f, p.z));
    const float dp = lerpf(deep[4], lerpf(deep[i], deep[i + 1], u), ramp(-0.030f, 0.060f, p.z));
    Vec3 q(p.x * wide, p.y + up, p.z * dp);

    const float sx = p.x < 0.0f ? -1.0f : 1.0f, ax = std::fabs(p.x);
    const Vec3 e(ax - eyeX, p.y - y[3], p.z - eyeZ);
    q += Vec3(sx * e.x, e.y, e.z) * (eyeGrow * bump(e, 0.029f));
    q.y += e.y * eyeTall * bump(Vec3(e.x, 0.65f * e.y, e.z), 0.030f);

    const float ny = (p.y - lerpf(y[2], y[3], 0.30f)) / 0.018f, nx = p.x / 0.012f;
    q.z -= nose * std::exp(-nx * nx - ny * ny) * ramp(eyeZ, eyeZ + 0.025f, p.z);

    const float cf = cheek * bump(Vec3(ax - 0.040f, p.y - y[2], p.z - 0.060f), 0.038f);
    q += Vec3(sx * 0.62f, -0.12f, 0.70f) * cf;
    q.z += brow * bump(Vec3(p.x, p.y - (y[3] + 0.048f), p.z - 0.070f), 0.060f);
    q.z -= ridge * bump(Vec3(0.6f * std::max(0.0f, ax - 0.020f), p.y - (y[3] + 0.018f), p.z - 0.088f), 0.024f);
    q.x -= p.x * corner * bump(Vec3(0.7f * (ax - 0.055f), p.y - (y[1] - 0.014f), 0.7f * (p.z - 0.015f)), 0.040f);

    // The lower border of the jaw: from the chin up and back to the nape.
    const float nape = ramp(0.0f, 0.060f, -p.z);
    const float jawLine = y[0] - 0.012f + 0.83f * (0.090f - clampf(p.z, -0.010f, 0.090f)) + 0.020f * nape;
    const float under = ramp(0.0f, 0.050f + 0.020f * nape, jawLine - p.y);
    return lerp(q, Vec3(p.x * neck[0], joint + (p.y - joint) * neck[1], p.z * neck[2]), under);
}

Vec3 HeadShape::at(const Vec3& p, Vec3& dx, Vec3& dy, Vec3& dz) const {
    if (!on) { dx = Vec3(1, 0, 0); dy = Vec3(0, 1, 0); dz = Vec3(0, 0, 1); return p; }
    const float e = 0.0008f, k = 0.5f / e;
    dx = (at(p + Vec3(e, 0, 0)) - at(p - Vec3(e, 0, 0))) * k;
    dy = (at(p + Vec3(0, e, 0)) - at(p - Vec3(0, e, 0))) * k;
    dz = (at(p + Vec3(0, 0, e)) - at(p - Vec3(0, 0, e))) * k;
    return at(p);
}

void HeadShape::pack(Mat4 out[kMatrices]) const {
    const float a[4][4] = {
        { y[0], y[1], y[2], on ? 1.0f : 0.0f },     // an ordinary matrix has 0 there
        { y[3], y[4], lift[1], lift[2] },
        { lift[3], slope[1], slope[2], slope[3] },
        { eyeX, eyeZ, eyeGrow, nose } };
    const float b[4][4] = {
        { side[0], side[1], side[2], side[3] },
        { side[4], front[0], front[1], front[2] },
        { front[3], front[4], cheek, brow },
        { neck[0], neck[1], neck[2], joint } };
    const float c[4][4] = {
        { deep[0], deep[1], deep[2], deep[3] },
        { deep[4], ridge, corner, eyeTall },
        { lift[0], 0.0f, 0.0f, 0.0f },
        { 0.0f, 0.0f, 0.0f, 0.0f } };
    std::memcpy(out[0].m, a, sizeof a);
    std::memcpy(out[1].m, b, sizeof b);
    std::memcpy(out[2].m, c, sizeof c);
}

// ---------------------------------------------------------------------------
//  The fit.
// ---------------------------------------------------------------------------
namespace {

inline Vec3 mul(const Vec3& a, const Vec3& b) { return Vec3(a.x * b.x, a.y * b.y, a.z * b.z); }
inline Vec3 row(const Mat4& m, int i) { return Vec3(m.m[i][0], m.m[i][1], m.m[i][2]); }
inline Vec3 linear(const Mat4& m, const Vec3& v) { return row(m, 0) * v.x + row(m, 1) * v.y + row(m, 2) * v.z; }

// How much longer the offset to a joint is on the person, along one axis.
inline float ratio(float person, float mesh, float otherwise) {
    return std::fabs(mesh) > 1.0e-4f ? person / mesh : otherwise;
}

// The far end of a bone: the joint its flesh runs to. -1 = none.
int farEnd(const HumanRig& r, int b) {
    if (b == r.pelvis) return r.spine1;
    if (b == r.spine1) return r.spine2;
    if (b == r.spine2) return r.chest;
    if (b == r.chest)  return r.neck;
    if (b == r.neck)   return r.head;
    if (b == r.head)   return r.headEnd;
    for (int s = 0; s < 2; ++s) {
        if (b == r.clav[s])     return r.upperarm[s];
        if (b == r.upperarm[s]) return r.lowerarm[s];
        if (b == r.lowerarm[s]) return r.hand[s];
        if (b == r.hand[s])     return r.handEnd[s];
        if (b == r.thigh[s])    return r.calf[s];
        if (b == r.calf[s])     return r.foot[s];
        if (b == r.foot[s])     return r.toe[s];
    }
    return -1;
}

// No zone is pulled further one way than this over the other. The limit for a
// texture is 1.35 (textures.md); the joints between zones need the rest.
constexpr float kPull = 1.26f;

bool isFoot(BodyZone z) { return z == BodyZone::Foot || z == BodyZone::Toe; }

} // namespace

void BodyFit::build(const HumanRig& mesh, const HumanRig& person, const HeadMarks& marks) {
    const size_t n = (size_t)kHumanSkinBoneCount;
    m_meshInv.assign(mesh.skel.invBind.begin(), mesh.skel.invBind.begin() + (std::ptrdiff_t)n);
    m_local.assign(n, Mat4::identity());
    m_bind.assign(n, Mat4::identity());
    m_stretch.assign(n, Vec3(1.0f));
    m_head = HeadShape();
    m_scale = person.scale / mesh.scale;

    const std::vector<Vec3>& pm_ = mesh.skel.bindWorldPos;
    const std::vector<Vec3>& pp = person.skel.bindWorldPos;

    // Is this person the mesh's own rig times one number? Then that number is
    // the whole answer, and it has to be the same bits as before.
    m_uniform = true;
    for (size_t i = 0; i < n && m_uniform; ++i) {
        if (length(pp[i] - pm_[i] * m_scale) > 2.0e-5f) m_uniform = false;
        const Vec3 f = person.plan.at(zoneOfBone((int)i)), g = mesh.plan.at(zoneOfBone((int)i)) * m_scale;
        if (length(f - g) > 1.0e-4f) m_uniform = false;
    }
    if (std::fabs(person.plan.headSize - mesh.plan.headSize * m_scale) > 1.0e-4f) m_uniform = false;
    if (m_uniform) {
        for (size_t i = 0; i < n; ++i) {
            m_local[i] = matScale(Vec3(m_scale));
            m_stretch[i] = Vec3(m_scale);
        }
    } else {
        // Where the flesh of the mesh's joint goes. Nearly always the person's
        // joint; in three places a measured skeleton and the modelled body part
        // company, and the difference is shared out instead of torn.
        std::vector<Vec3> at(pp.begin(), pp.begin() + (std::ptrdiff_t)n);
        const auto flesh = [&](BodyZone z) {
            const Vec3 &f = person.plan.at(z), &g = mesh.plan.at(z);
            return Vec3(f.x / g.x, f.y / g.y, f.z / g.z);
        };

        // 1. The neck. A measured one is short between its two joints, and the
        //    collar bone's bit of trunk under it is long: the fold where neck
        //    becomes chest moves down, until both are squeezed alike at most.
        const size_t neck = (size_t)mesh.neck, chest = (size_t)mesh.chest, head = (size_t)mesh.head;
        const float neckM = pm_[head].y - pm_[neck].y, chestM = pm_[neck].y - pm_[chest].y;
        // The crown of this mesh at the person's height: heads differ in how far
        // above the joint they end, and the plan knows only the lofted one's.
        at[head].y = person.plan.height - (marks.crownY - mesh.plan.headY) * person.plan.headSize / mesh.plan.headSize;
        const float neckP = at[head].y - pp[neck].y, chestP = pp[neck].y - pp[chest].y;
        // A small child's neck is so thin under so big a head that the skin
        // between them would be drawn out: it stays wider than measured.
        const float cx = flesh(BodyZone::Chest).x;
        // Wider there means less deep: the girth is the measured one.
        const float nx = std::max(flesh(BodyZone::Neck).x, 0.78f * flesh(BodyZone::Head).x);
        const float nz = flesh(BodyZone::Neck).z + flesh(BodyZone::Neck).x - nx;
        // (neckP + d) / (neckM nx) = (chestP - d) / (chestM cx)
        const float even = (chestP * neckM * nx - neckP * chestM * cx) / (neckM * nx + chestM * cx);
        const float enough = neckM * nx / kPull - neckP;           // no further than the neck asks for
        at[neck].y -= clampf(std::min(even, enough), 0.0f, 0.25f * chestP);

        // 2. The shoulder. The top of the chest is a yoke between the shoulders
        //    and goes with them more than with the ribs; what is left between
        //    the yoke and the joint, the sleeve starts most of the way to the yoke.
        //    (Measured joints are wider apart and lower than the ones the body was
        //    modelled round; its shoulders come out as wide as measured ones.)
        const float span = pp[(size_t)mesh.upperarm[1]].x / pm_[(size_t)mesh.upperarm[1]].x;
        const float yoke = lerpf(cx, span, 0.5f);
        const float ribs = lerpf(flesh(BodyZone::Waist).x, yoke, 0.5f);
        const float yokeY = (at[neck].y - pp[chest].y) / chestM;
        for (int side = 0; side < 2; ++side) {
            const size_t u = (size_t)mesh.upperarm[side];
            const Vec3 o = pm_[u] - pm_[chest];
            const Vec3 onChest = pp[chest] + Vec3(o.x * yoke, o.y * yokeY, o.z * flesh(BodyZone::Chest).z);
            at[u] = lerp(pp[u], onChest, 0.85f);
            // The sleeve and the shirt are stretched differently up and down.
            // Let them agree a little under the joint, where the armpit is.
            const size_t l = (size_t)mesh.lowerarm[side];
            at[u].y += 0.012f * ((pp[l].y - at[u].y) / (pm_[l].y - pm_[u].y) - yokeY);
        }

        // 3. The ankle. A bare one is 7 cm up, the one in a boot 9: the shoe
        //    keeps its own proportions and the shin ends a little higher.
        //    A toddler has no shin to give: there the shoe is lower too.
        const Vec3 foot = flesh(BodyZone::Foot);
        const size_t calf = (size_t)mesh.calf[0], ankle = (size_t)mesh.foot[0];
        const float spare = pp[calf].y - (pm_[calf].y - pm_[ankle].y) * flesh(BodyZone::Shin).x / 1.18f;
        const float shoe = std::max({ foot.y, std::max(foot.x, foot.z) / kPull,
                                      std::min(std::sqrt(foot.x * foot.z), spare / pm_[ankle].y) });
        for (int side = 0; side < 2; ++side) at[(size_t)mesh.foot[side]].y = pm_[(size_t)mesh.foot[side]].y * shoe;

        for (size_t i = 0; i < n; ++i) {
            const int b = (int)i;
            const BodyZone zone = zoneOfBone(b);
            Vec3 s = flesh(zone);
            if (b == mesh.chest) s.x = yoke;
            if (b == mesh.spine2) s.x = ribs;
            if (b == mesh.head) s.y = person.plan.headSize / mesh.plan.headSize;   // the bone ends under the crown of the mesh
            if (b == mesh.neck) s = Vec3(nx, s.y, nz);
            const int par = mesh.skel.bones[i].parent;

            if (isFoot(zone)) {
                // Soles stay on the floor.
                s.y = shoe;
                Vec3 start(0, 0, 0);
                if (zone == BodyZone::Foot) {
                    const size_t toe = (size_t)farEnd(mesh, b);
                    s.z = ratio(pp[toe].z - pp[i].z, pm_[toe].z - pm_[i].z, s.z);
                }
                start.y = shoe * pm_[i].y - pp[i].y;
                m_stretch[i] = s;
                m_local[i] = matScale(s) * matTranslate(start);
                continue;
            }
            // Where the parent's flesh arrives at this joint, against where the
            // joint is. Start there, and be on the far joint at the far end.
            Vec3 gap(0, 0, 0);
            if (par > 0) gap = transformPoint(m_local[(size_t)par], pm_[i] - pm_[(size_t)par]) - (pp[i] - pp[(size_t)par]);
            const int far_ = farEnd(mesh, b);
            if (far_ < 0) {                                        // *_end: goes with its parent
                m_stretch[i] = par < 0 ? Vec3(1, 1, 1) : m_stretch[(size_t)par];   // the root has nobody to follow
                m_local[i] = matScale(m_stretch[i]) * matTranslate(gap);
                continue;
            }
            const Vec3 om = pm_[(size_t)far_] - pm_[i], op = at[(size_t)far_] - pp[i] - gap;
            if (b == mesh.clav[0] || b == mesh.clav[1]) {
                s.x = ratio(op.x, om.x, s.x);
                s.y = clampf(ratio(op.y, om.y, s.y), 0.80f * s.y, 1.25f * s.y);
            } else if (b == mesh.head) {
                // its size is its own, see above
            } else if (zone == BodyZone::Hand) {
                // hand_end of the reference rig is a mark inside the hand, not
                // the tip of a finger, so the length is not in the joints. A plan
                // that gives a hand's true length has it in z as well:
                // z = half of width and length.
                s.y = std::min(s.y, 2.0f * s.z - s.x);
            } else {
                s.y = ratio(op.y, om.y, s.y);
            }
            // The girth gives in before the cloth is pulled out of shape.
            if (b != mesh.head && zone != BodyZone::Shoulder) {
                // Skin under a jaw is pulled by the head as well, so a neck gets less.
                const float pull = b == mesh.neck ? 1.18f : b == mesh.chest ? 1.20f : kPull;
                // A stout body is as stout as it was measured, and its cloth is
                // drawn round it: past the limit only a tenth is given up. Weight
                // does not go to shins and forearms, so there the limit holds.
                const float over = zone == BodyZone::Shin || zone == BodyZone::Forearm ? 0.0f : 0.9f;
                const auto hold = [over](float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi + over * (v - hi) : v; };
                s.x = hold(s.x, s.y / pull, s.y * kPull);
                s.z = hold(s.z, s.y / pull, s.y * kPull);
                s.z = hold(s.z, s.x / pull, s.x * kPull);
            }
            m_stretch[i] = s;

            // v -> v*S + gap + (what S leaves short of the far joint) * share of the way there
            Mat4 m = matScale(s);
            if (zone != BodyZone::Hand && b != mesh.head) {
                const Vec3 left = op - mul(om, s);
                const float len2 = std::max(dot(om, om), 1.0e-8f);
                for (int r = 0; r < 3; ++r) {
                    const float o = (r == 0 ? om.x : r == 1 ? om.y : om.z) / len2;
                    m.m[r][0] += left.x * o; m.m[r][1] += left.y * o; m.m[r][2] += left.z * o;
                }
            }
            m.m[3][0] = gap.x; m.m[3][1] = gap.y; m.m[3][2] = gap.z;
            m_local[i] = m;
        }
        m_head = headShapeFor(mesh.plan, person.plan, marks, m_stretch[neck]);
    }
    for (size_t i = 0; i < n; ++i)
        m_bind[i] = m_meshInv[i] * m_local[i] * matTranslate(pp[i]);
}

void BodyFit::palette(const Pose& pose, std::vector<Mat4>& out) const {
    const size_t n = std::min(m_local.size(), pose.worldPos.size());
    out.resize(n + (m_head.on ? (size_t)HeadShape::kMatrices : 0u));
    for (size_t i = 0; i < n; ++i)
        out[i] = m_meshInv[i] * m_local[i] * matFromQuatPos(pose.worldRot[i], pose.worldPos[i]);
    if (m_head.on) m_head.pack(&out[n]);
}

float BodyFit::headWeight(const uint8_t bone[4], const uint8_t weight[4]) {
    int w = 0;
    for (int k = 0; k < 4; ++k) if (bone[k] == 6 || bone[k] == 7) w += weight[k];
    return (float)w / 255.0f;
}

Vec3 BodyFit::point(const Vec3& pos, const uint8_t bone[4], const uint8_t weight[4]) const {
    Vec3 p = pos;
    if (m_head.on) {
        const float w = headWeight(bone, weight);
        if (w > 0.0f) p += (m_head.at(pos) - pos) * w;
    }
    Vec3 q(0, 0, 0);
    for (int k = 0; k < 4; ++k)
        if (weight[k]) q += transformPoint(m_bind[rigBone(bone[k])], p) * ((float)weight[k] / 255.0f);
    return q;
}

Vec3 BodyFit::along(const Vec3& pos, const Vec3& dir, const uint8_t bone[4], const uint8_t weight[4]) const {
    const float h = 0.0006f;
    return (point(pos + dir * h, bone, weight) - point(pos - dir * h, bone, weight)) * (0.5f / h);
}

FitVertex BodyFit::vertex(const Vec3& pos, const Vec3& nrm, const Vec3& tan,
                          const uint8_t bone[4], const uint8_t weight[4]) const {
    FitVertex v;
    Vec3 p = pos, n = nrm, t = tan;
    if (m_head.on) {
        const float w = headWeight(bone, weight);
        if (w > 0.0f) {
            Vec3 dx, dy, dz;
            const Vec3 q = m_head.at(pos, dx, dy, dz);
            p += (q - pos) * w;
            dx = lerp(Vec3(1, 0, 0), dx, w); dy = lerp(Vec3(0, 1, 0), dy, w); dz = lerp(Vec3(0, 0, 1), dz, w);
            n = normalByRows(dx, dy, dz, nrm);
            t = dx * tan.x + dy * tan.y + dz * tan.z;
        }
    }
    Vec3 r[3] = { Vec3(0, 0, 0), Vec3(0, 0, 0), Vec3(0, 0, 0) };
    v.pos = Vec3(0, 0, 0);
    for (int k = 0; k < 4; ++k) {
        if (!weight[k]) continue;
        const Mat4& m = m_bind[rigBone(bone[k])];
        const float w = (float)weight[k] / 255.0f;
        v.pos += transformPoint(m, p) * w;
        for (int i = 0; i < 3; ++i) r[i] += row(m, i) * w;
    }
    v.nrm = normalByRows(r[0], r[1], r[2], n);
    v.tan = normalizeSafe(r[0] * t.x + r[1] * t.y + r[2] * t.z, tan);
    return v;
}

// ---------------------------------------------------------------------------
//  The mesh itself, moved.
//
//  vertex() gives the normal of the blended matrix. Where a thin zone runs into
//  a thick one the weights change along the surface, and that slope is real: it
//  is in the triangles and not in any matrix. So the change of the weights is
//  read off the edges round each vertex (welded across the seams of the unwrap,
//  or the two sides of a seam would be lit differently) and the normal follows.
// ---------------------------------------------------------------------------
namespace {

struct Key {
    int32_t x, y, z;
    bool operator==(const Key& o) const { return x == o.x && y == o.y && z == o.z; }
};
struct KeyHash {
    size_t operator()(const Key& k) const {
        return (size_t)((uint32_t)k.x * 73856093u ^ (uint32_t)k.y * 19349663u ^ (uint32_t)k.z * 83492791u);
    }
};

inline Vec3 vec(const uint8_t* p) { Vec3 v; std::memcpy(&v, p, sizeof(float) * 3); return v; }

} // namespace

void refitMesh(const BodyFit& fit, const FitMeshView& m) {
    if (!fit.valid() || !m.count) return;
    const auto at = [&](uint8_t* base, size_t i) { return base + i * m.stride; };

    std::vector<Vec3> p0(m.count), p1(m.count), n0(m.count);
    std::vector<uint32_t> weld(m.count);
    std::unordered_map<Key, uint32_t, KeyHash> seen;
    seen.reserve(m.count * 2);
    for (size_t i = 0; i < m.count; ++i) {
        p0[i] = vec(at(m.pos, i));
        n0[i] = vec(at(m.nrm, i));
        p1[i] = fit.point(p0[i], at(m.bone, i), at(m.weight, i));
        const Key k = { (int32_t)std::lround(p0[i].x * 5.0e4f), (int32_t)std::lround(p0[i].y * 5.0e4f),
                        (int32_t)std::lround(p0[i].z * 5.0e4f) };
        weld[i] = seen.emplace(k, (uint32_t)i).first->second;
    }

    // Every edge once per triangle it is in, from both ends, in one flat list.
    std::vector<uint32_t> first(m.count + 1, 0);
    for (size_t t = 0; t + 2 < m.idxCount; t += 3)
        for (int k = 0; k < 3; ++k) first[weld[m.idx[t + (size_t)k]] + 1] += 2;
    for (size_t i = 0; i < m.count; ++i) first[i + 1] += first[i];
    std::vector<uint32_t> fill(first.begin(), first.end() - 1), nb(first[m.count]);
    for (size_t t = 0; t + 2 < m.idxCount; t += 3)
        for (int k = 0; k < 3; ++k) {
            const uint32_t a = weld[m.idx[t + (size_t)k]];
            nb[fill[a]++] = m.idx[t + (size_t)((k + 1) % 3)];
            nb[fill[a]++] = m.idx[t + (size_t)((k + 2) % 3)];
        }

    for (size_t i = 0; i < m.count; ++i) {
        uint8_t* tb = at(m.tan, i);
        const int8_t* tq = (const int8_t*)tb;
        const Vec3 tan((float)tq[0] / 127.0f, (float)tq[1] / 127.0f, (float)tq[2] / 127.0f);
        FitVertex v = fit.vertex(p0[i], n0[i], tan, at(m.bone, i), at(m.weight, i));

        if (!fit.uniform()) {
            // The matrix part is exact already (vertex()). What is missing is
            // the part that comes from the weights changing along the surface:
            // where this very point would go with the neighbour's weights.
            const Vec3 n = normalizeSafe(n0[i], Vec3(0, 1, 0));
            const Vec3 a = normalizeSafe(cross(std::fabs(n.y) < 0.9f ? Vec3(0, 1, 0) : Vec3(1, 0, 0), n), Vec3(1, 0, 0));
            const Vec3 b = cross(n, a);
            const uint32_t w = weld[i];
            const uint8_t *bn = at(m.bone, i), *wt = at(m.weight, i);
            float uu = 0, uv = 0, vv = 0;
            Vec3 du(0, 0, 0), dv(0, 0, 0);
            bool changes = false;
            for (uint32_t e = first[w]; e < first[w + 1]; ++e) {
                const uint32_t j = nb[e];
                const Vec3 e0 = p0[j] - p0[w];
                const float l2 = dot(e0, e0);
                if (l2 < 1.0e-12f) continue;
                const float k = 1.0f / l2, x = dot(e0, a), y = dot(e0, b);
                uu += k * x * x; uv += k * x * y; vv += k * y * y;
                if (std::memcmp(at(m.bone, j), bn, 4) == 0 && std::memcmp(at(m.weight, j), wt, 4) == 0) continue;
                const Vec3 d = fit.point(p0[i], at(m.bone, j), at(m.weight, j)) - p1[i];
                du += d * (k * x); dv += d * (k * y);
                changes = true;
            }
            const float det = uu * vv - uv * uv;
            if (changes && det > 0.02f * (uu + vv) * (uu + vv)) {
                const Vec3 fa = fit.along(p0[i], a, bn, wt) + (du * vv - dv * uv) * (1.0f / det);
                const Vec3 fb = fit.along(p0[i], b, bn, wt) + (dv * uu - du * uv) * (1.0f / det);
                const Vec3 g = normalizeSafe(cross(fa, fb), v.nrm);
                if (dot(g, v.nrm) > 0.3f) v.nrm = g;
                v.tan = normalizeSafe(fa * dot(tan, a) + fb * dot(tan, b), v.tan);
            }
        }
        std::memcpy(at(m.pos, i), &v.pos, sizeof(float) * 3);
        std::memcpy(at(m.nrm, i), &v.nrm, sizeof(float) * 3);
        const Vec3 t = normalizeSafe(projectOnPlane(v.tan, v.nrm), v.tan);
        int8_t* o = (int8_t*)tb;
        o[0] = (int8_t)std::lround(clampf(t.x, -1.0f, 1.0f) * 127.0f);
        o[1] = (int8_t)std::lround(clampf(t.y, -1.0f, 1.0f) * 127.0f);
        o[2] = (int8_t)std::lround(clampf(t.z, -1.0f, 1.0f) * 127.0f);
    }
}

} // namespace pm
