#include "StreetProps.h"
#include <cmath>

namespace pm {

// ------------------------------------------------------------ bookkeeping ----
void PropSet::ensure(int props) {
    if ((int)m_slot.size() < props) m_slot.resize((size_t)props, kFree);
}

void PropSet::part(int prop) {
    ensure(prop + 1);
    if (m_slot[(size_t)prop] == kFree) m_slot[(size_t)prop] = kPart;
}

static Mat4 yawMat(float yaw) { return matFromQuatPos(Quat::rotY(yaw), Vec3(0, 0, 0)); }

void PropSet::lead(int prop, int model, int quarter, const Vec3& span) {
    if (model < 0 || model >= m_lib.count()) return;
    ensure(prop + 1);
    if (m_slot[(size_t)prop] != kFree) return;
    const PropModelInfo& m = m_lib.model(model);
    Instance in;
    in.model = model;
    // Model metres, moved so the box is round the origin, stretched if asked,
    // turned, and divided by the box the game will multiply back in.
    const Vec3 s(span.x > 0 ? span.x : 1.0f, span.y > 0 ? span.y : 1.0f, span.z > 0 ? span.z : 1.0f);
    Mat4 fit = matTranslate(m.pivot * -1.0f) * matScale(s);
    Vec3 h = m.half;
    if (quarter & 1) h = Vec3(m.half.z, m.half.y, m.half.x);
    if (quarter) fit = fit * yawMat((float)quarter * HALF_PI);
    in.fit = fit * matScale(Vec3(0.5f / h.x, 0.5f / h.y, 0.5f / h.z));
    in.seed = std::fmod((float)(prop * 37 % 101) * 0.6180339f, 1.0f);
    m_slot[(size_t)prop] = (int)m_inst.size();
    m_inst.push_back(in);
}

static float matrixScale(const Mat4& w) {
    float s2 = 0.0f;
    for (int r = 0; r < 3; ++r) {
        const float d = w.m[r][0] * w.m[r][0] + w.m[r][1] * w.m[r][1] + w.m[r][2] * w.m[r][2];
        if (d > s2) s2 = d;
    }
    return std::sqrt(s2);
}

void PropSet::refresh(Instance& in) {
    const PropModelInfo& m = m_lib.model(in.model);
    in.centre = transformPoint(in.world, m.centre);
    in.radius = m.radius * matrixScale(in.world);
    in.lodDist = length(in.centre - m_camera);
}

void PropSet::beginFrame(const Vec3& camera, float night, float time) {
    m_camera = camera;
    m_night = saturate(night);
    m_time = time;
    for (Instance& in : m_inst) {
        in.prev = in.world;
        if (in.decor) refresh(in);
    }
}

void PropSet::place(int prop, const Mat4& world, bool gone) {
    if (prop < 0 || prop >= (int)m_slot.size()) return;
    const int k = m_slot[(size_t)prop];
    if (k < 0) return;
    Instance& in = m_inst[(size_t)k];
    in.shown = !gone;
    if (gone) { in.fresh = true; return; }
    in.world = in.fit * world;
    if (in.fresh) { in.prev = in.world; in.fresh = false; }   // not a teleport smear
    refresh(in);
}

int PropSet::addDecor(const char* model, const Vec3& pos, float yaw, float scale, const Vec3& tint) {
    const int m = m_lib.find(model);
    if (m < 0) return -1;
    Instance in;
    in.model = m;
    in.world = matScale(Vec3(scale, scale, scale)) * matFromQuatPos(Quat::rotY(yaw), pos);
    in.prev = in.world;
    in.tint = tint;
    in.decor = in.shown = true;
    in.fresh = false;
    in.seed = std::fmod(std::fabs(pos.x * 0.317f + pos.z * 0.731f), 1.0f);
    refresh(in);
    m_inst.push_back(in);
    return (int)m_inst.size() - 1;
}

void PropSet::clearDecor() {
    for (Instance& in : m_inst) if (in.decor) in.shown = false;
}

// -------------------------------------------------------------- classifier ---
namespace {

bool near3(const Vec3& a, float x, float y, float z, float tol = 0.006f) {
    return std::fabs(a.x - x) < tol && std::fabs(a.y - y) < tol && std::fabs(a.z - z) < tol;
}

// How a box is recognised: its size first, then whatever else tells two boxes
// of the same size apart.
struct Rule {
    Vec3 half;
    const char* model;           // null = part of something else, not drawn
    float y;                     // height of the centre, < 0 = any
    float mass;                  // > 0 exactly this, 0 = not authored loose, < 0 = any
    int   surface;               // -1 = any
    int   quarter;               // the model is turned inside the box
    Vec3  span;                  // stretch along the model's own axes
};

const int kMetalS = (int)Surface::Metal;
const int kWoodS  = (int)Surface::Wood;
const int kStoneS = (int)Surface::Stone;

const Rule kRules[] = {
    // --- the park -----------------------------------------------------------
    { Vec3(0.07f, 1.55f, 0.07f), "lamp_park", 1.55f, 0, kMetalS, 0, Vec3() },
    { Vec3(0.22f, 0.10f, 0.22f), nullptr, 3.20f, 0, kMetalS, 0, Vec3() },
    { Vec3(0.16f, 0.14f, 0.16f), nullptr, 3.42f, 0, kMetalS, 0, Vec3() },
    { Vec3(1.20f, 0.26f, 0.30f), "bench", 0.26f, 0, kWoodS, 0, Vec3() },
    { Vec3(1.20f, 0.16f, 0.08f), nullptr, 0.52f, 0, kWoodS, 0, Vec3() },
    { Vec3(0.70f, 0.38f, 0.70f), "chess_table", 0.38f, 0, kStoneS, 0, Vec3() },
    { Vec3(0.22f, 0.22f, 0.22f), "stool", 0.22f, 0, kWoodS, 0, Vec3() },
    { Vec3(0.06f, 0.95f, 0.06f), "fence_post", 0.95f, 0, kMetalS, 0, Vec3() },
    { Vec3(0.04f, 0.04f, 1.55f), nullptr, -1.0f, 0, kMetalS, 0, Vec3() },
    // A bay runs from post to post, which is longer than the kerb box under it.
    { Vec3(0.18f, 0.16f, 1.55f), "fence_panel", 0.16f, 0, kStoneS, 1, Vec3(1.0f, 1.0f, 1.0f) },
    { Vec3(1.50f, 0.16f, 0.18f), "fence_panel", 0.16f, 0, kStoneS, 0,
      Vec3((3.36f / 3.40f) * (1.55f / 1.50f), 1.0f, 1.0f) },
    // --- the pavement -------------------------------------------------------
    { Vec3(0.14f, 0.42f, 0.14f), "hydrant", 0.42f, 0, kMetalS, 0, Vec3() },
    { Vec3(0.10f, 0.08f, 0.10f), nullptr, 0.88f, 0, kMetalS, 0, Vec3() },
    { Vec3(0.28f, 0.48f, 0.28f), "bin", 0.48f, 0, kMetalS, 0, Vec3() },
    { Vec3(0.22f, 0.55f, 0.32f), "newsbox", 0.55f, 0, kMetalS, 0, Vec3() },
    { Vec3(0.04f, 0.55f, 0.04f), "meter", 0.55f, 0, kMetalS, 0, Vec3() },
    { Vec3(0.10f, 0.12f, 0.08f), nullptr, 1.18f, 0, kMetalS, 0, Vec3() },
    { Vec3(0.55f, 0.32f, 0.55f), "planter", 0.32f, 0, kStoneS, 0, Vec3() },
    // --- the loose things in front of spawn ---------------------------------
    { Vec3(0.38f, 0.38f, 0.38f), "crate", -1.0f, 28.0f, -1, 0, Vec3() },
    { Vec3(0.28f, 0.28f, 0.28f), "cardboard", -1.0f, 16.0f, -1, 0, Vec3() },
    { Vec3(0.22f, 0.46f, 0.22f), "barrel", -1.0f, 44.0f, -1, 0, Vec3() },
    { Vec3(0.32f, 0.52f, 0.32f), "wheelie", -1.0f, 55.0f, -1, 0, Vec3() },
    { Vec3(0.22f, 0.22f, 0.22f), "milk_crate", -1.0f, 12.0f, -1, 0, Vec3() },
    { Vec3(0.55f, 0.42f, 0.40f), "dumpster", -1.0f, 95.0f, -1, 0, Vec3() },
    { Vec3(0.12f, 0.18f, 0.12f), "cone", -1.0f, 4.0f, -1, 0, Vec3() },
    // --- what breaks --------------------------------------------------------
    { Vec3(1.00f, 0.62f, 0.06f), "fence_plank", -1.0f, 0, -1, 0, Vec3() },
    { Vec3(0.07f, 0.80f, 0.07f), "fence_timber_post", -1.0f, 0, kWoodS, 0, Vec3() },
    { Vec3(1.55f, 0.22f, 0.07f), "guardrail", -1.0f, 0, -1, 0, Vec3() },
    { Vec3(0.22f, 0.95f, 0.22f), "brick_pier", -1.0f, 0, kStoneS, 0, Vec3() },
    { Vec3(0.55f, 0.55f, 0.55f), "concrete_block", -1.0f, 0, -1, 0, Vec3() },
    // --- the yard -----------------------------------------------------------
    { Vec3(0.60f, 1.20f, 0.60f), "cabin", -1.0f, 0, -1, 0, Vec3() },
    { Vec3(1.20f, 0.60f, 1.20f), "crate_wide", -1.0f, 0, -1, 0, Vec3() },
    { Vec3(1.00f, 1.00f, 1.00f), "crate_big", -1.0f, 0, -1, 0, Vec3() },
    { Vec3(0.50f, 1.80f, 0.50f), "pillar_a", -1.0f, 0, -1, 0, Vec3() },
    { Vec3(0.80f, 2.40f, 0.80f), "pillar_b", -1.0f, 0, -1, 0, Vec3() },
    { Vec3(0.60f, 1.60f, 0.60f), "pillar_c", -1.0f, 0, -1, 0, Vec3() },
    { Vec3(1.50f, 0.15f, 1.50f), "canopy", -1.0f, 0, -1, 0, Vec3() },
    { Vec3(0.20f, 0.90f, 0.20f), "post_heavy", -1.0f, 0, -1, 0, Vec3() },
    { Vec3(2.00f, 0.25f, 2.00f), "deck", -1.0f, 0, -1, 0, Vec3() },
};

} // namespace

void StreetProps::classifyBoxes(const PropBox* b, int n) {
    ensure(n);
    for (int i = 0; i < n; ++i) {
        for (const Rule& r : kRules) {
            if (!near3(b[i].half, r.half.x, r.half.y, r.half.z)) continue;
            if (r.y >= 0.0f && std::fabs(b[i].center.y - r.y) > 0.02f) continue;
            if (r.mass == 0.0f && b[i].mass > 0.0f) continue;
            if (r.mass > 0.0f && std::fabs(b[i].mass - r.mass) > 0.05f) continue;
            if (r.surface >= 0 && (int)b[i].surface != r.surface) continue;
            if (!r.model) part(i);
            else lead(i, m_lib.find(r.model), r.quarter, r.span);
            break;
        }
    }
}

void StreetProps::setLamps(const PropLamp* lamps, int n) {
    const int park = m_lib.find("lamp_park");
    // Where the posts stand is in the box list, but it is the matrix that says
    // so, and it arrives with the first place(). So match by the model's own
    // position when it is known and by fixture index otherwise.
    for (int i = 0; i < n; ++i) {
        Instance* best = nullptr;
        for (Instance& in : m_inst) {
            if (in.model != park || in.decor || !in.shown) continue;
            const float dx = in.world.m[3][0] - lamps[i].pos.x, dz = in.world.m[3][2] - lamps[i].pos.z;
            if (dx * dx + dz * dz < 0.35f * 0.35f) { best = &in; break; }
        }
        if (best) {
            best->tint = lamps[i].color;
            best->fixture = lamps[i].fixture;
            continue;
        }
        int d = -1;
        if (lamps[i].spot) {
            // The pole stands outside the pool of light, its head over it.
            const float yaw = std::atan2(lamps[i].pos.z, -lamps[i].pos.x);
            d = addDecor("lamp_street", Vec3(lamps[i].pos.x, lamps[i].pos.y - 4.6f, lamps[i].pos.z), yaw, 1.0f, lamps[i].color);
        } else {
            d = addDecor("lamp_bollard", Vec3(lamps[i].pos.x, lamps[i].pos.y - 0.70f, lamps[i].pos.z), 0.0f, 1.0f, lamps[i].color);
        }
        if (d >= 0) m_inst[(size_t)d].fixture = lamps[i].fixture;
    }
}

std::vector<PropDecor> StreetProps::streetDecor() {
    return {
        { "sign_street",  Vec3( 30.9f, 0, -32.8f), PI,            Vec3(0.06f, 1.45f, 0.06f) },
        { "sign_street",  Vec3(-30.9f, 0, -32.8f), HALF_PI,       Vec3(0.06f, 1.45f, 0.06f) },
        { "sign_parking", Vec3( 23.6f, 0, -32.6f), PI,            Vec3(0.06f, 1.15f, 0.06f) },
        { "sign_parking", Vec3(-23.6f, 0, -32.6f), PI,            Vec3(0.06f, 1.15f, 0.06f) },
        { "mailbox",      Vec3( 14.4f, 0, -33.2f), PI,            Vec3(0.25f, 0.625f, 0.25f) },
        { "payphone",     Vec3(-14.2f, 0, -33.1f), PI,            Vec3(0.40f, 1.05f, 0.20f) },
        { "bike_rack",    Vec3( 18.9f, 0, -33.1f), 0.0f,          Vec3(0.88f, 0.50f, 0.30f) },
        { "bike_rack",    Vec3(-19.4f, 0, -33.1f), PI,            Vec3(0.88f, 0.50f, 0.30f) },
        { "bollard",      Vec3( -2.2f, 0, -91.6f), 0.0f,          Vec3(0.15f, 0.45f, 0.15f) },
        { "bollard",      Vec3(  0.0f, 0, -91.6f), 0.7f,          Vec3(0.15f, 0.45f, 0.15f) },
        { "bollard",      Vec3(  2.2f, 0, -91.6f), 1.9f,          Vec3(0.15f, 0.45f, 0.15f) },
        { "pallet",       Vec3( 14.2f, 0,   8.2f), 0.4f,          Vec3(0.60f, 0.07f, 0.50f) },
        { "pallet",       Vec3( 14.1f, 0.144f, 8.25f), 0.52f,     Vec3(0.60f, 0.07f, 0.50f) },
        { "crate_small",  Vec3(-13.6f, 0, -12.2f), 0.35f,         Vec3(0.28f, 0.28f, 0.28f) },
        { "jersey",       Vec3( 16.4f, 0, -14.6f), 0.05f,         Vec3(1.00f, 0.40f, 0.30f) },
        { "jersey",       Vec3( 18.5f, 0, -14.4f), -0.12f,        Vec3(1.00f, 0.40f, 0.30f) },
        { "chain_link",   Vec3(-17.9f, 0,   1.2f), HALF_PI,       Vec3(1.20f, 0.90f, 0.05f) },
        { "chain_link",   Vec3(-17.9f, 0,   3.6f), HALF_PI,       Vec3(1.20f, 0.90f, 0.05f) },
    };
}

} // namespace pm
