#include "VehicleDamage.h"
#include "../vehicle/Locators.h"
#include <cmath>

namespace pm {

// The glass sits on the same beltline the cabin loft is built from (see
// CarBody.cpp). Both read these two numbers, which is why the panes land on the
// greenhouse instead of hovering near it.
static const float kGlassBelt = 0.68f;   // fraction of bodyHeight
static const float kGlassTop  = 1.02f;

// How much of an impact a bolted-on panel actually sees. Most of the energy of
// a crash goes past the skin and into the structure behind it - which is the
// difference between a car park bump (a creased bumper you can drive home) and
// the same energy through a bumper that had to stop the car on its own.
static const float kPanelShare = 0.45f;

// What is bolted to what. A hit that folds the bumper is also a hit on the
// bonnet's front edge; it is not a hit on the far door. The table is the
// structure, not a damage multiplier - the share still comes from distance.
static const int kPanelLink[PanelCount][3] = {
    { PanelHood,        PanelMirrorL,     PanelMirrorR     }, // FrontBumper
    { PanelTrunk,       -1,               -1               }, // RearBumper
    { PanelFrontBumper, PanelDoorL,       PanelDoorR       }, // Hood
    { PanelRearBumper,  PanelDoorL,       PanelDoorR       }, // Trunk
    { PanelHood,        PanelMirrorL,     PanelFrontBumper }, // DoorL
    { PanelHood,        PanelMirrorR,     PanelFrontBumper }, // DoorR
    { PanelDoorL,       -1,               -1               }, // MirrorL
    { PanelDoorR,       -1,               -1               }, // MirrorR
};

// The greenhouse, pane by pane. Kept in this order: windscreen, rear, left,
// right - see CarGlassId.
static const PaneSpan kPanes[GlassCount] = {
    {  0.125f,  0.250f, 0.55f, 2.59f },                  // windscreen: top band
    { -0.330f, -0.230f, 0.55f, 2.59f },                  // rear window
    { -0.240f,  0.130f, PI - 0.62f, PI + 0.62f },        // left flank
    { -0.240f,  0.130f, -0.62f, 0.62f },                 // right flank
};

const PaneSpan& paneSpan(int glassId) {
    return kPanes[(glassId >= 0 && glassId < GlassCount) ? glassId : 0];
}

// ============================== setup =======================================
void VehicleDamage::init(const ChassisSpec& ch, const Vec3* wheelLocal, uint32_t seed) {
    m_spec = ch;
    m_rng = seed ? seed : 1u;
    for (int i = 0; i < WheelCount; ++i)
        m_wheelLocal[i] = wheelLocal ? wheelLocal[i] : Vec3();

    const float L = ch.bodyLength, W = ch.bodyWidth, H = ch.bodyHeight;
    const float g = -ch.cgHeight;            // ground, in body space
    const float belt = g + 0.70f * H;        // top of the doors

    // Panel masses scale with the car: a van's door is not a hatchback's door.
    const float scale = clampf(ch.mass / 1400.0f, 0.6f, 1.8f);

    PanelGeom p;

    // ---- bumpers: bolted on, no hinge. They are the first thing to go, which
    // is exactly what they are for.
    p = PanelGeom();
    p.center = Vec3(0.0f, g + 0.30f * H, 0.455f * L);
    p.pivot  = p.center;
    p.half   = Vec3(0.44f * W, 0.13f * H, 0.055f * L);
    p.hinged = false;
    p.toughness = 16000.0f * scale;
    p.mass = 9.0f * scale;
    m_geom[PanelFrontBumper] = p;

    p.center = Vec3(0.0f, g + 0.30f * H, -0.455f * L);
    p.pivot  = p.center;
    p.toughness = 15000.0f * scale;
    m_geom[PanelRearBumper] = p;

    // ---- bonnet: hinged at its REAR edge, so it lifts at the front. Which is
    // also why a hard enough front hit folds it up into the windscreen.
    p = PanelGeom();
    p.center = Vec3(0.0f, g + 0.66f * H, 0.30f * L);
    p.pivot  = Vec3(0.0f, g + 0.66f * H, 0.16f * L);
    p.half   = Vec3(0.36f * W, 0.07f * H, 0.14f * L);
    p.hingeAxis = Vec3(-1, 0, 0);
    p.hingeMax = 1.15f;
    p.toughness = 26000.0f * scale;
    p.mass = 14.0f * scale;
    m_geom[PanelHood] = p;

    // ---- boot lid: hinged at its front edge, lifts at the back.
    p.center = Vec3(0.0f, g + 0.62f * H, -0.34f * L);
    p.pivot  = Vec3(0.0f, g + 0.64f * H, -0.22f * L);
    p.half   = Vec3(0.34f * W, 0.07f * H, 0.12f * L);
    p.hingeAxis = Vec3(1, 0, 0);
    p.toughness = 24000.0f * scale;
    p.mass = 12.0f * scale;
    m_geom[PanelTrunk] = p;

    // ---- doors: hinged at their FRONT edge about a vertical axis. A door that
    // has lost its latch swings open under braking and slams shut under power,
    // and the sign of the hinge axis is the only thing that decides which.
    for (int side = 0; side < 2; ++side) {
        const float sx = side ? 1.0f : -1.0f;
        p = PanelGeom();
        p.center = Vec3(sx * 0.46f * W, g + 0.48f * H, 0.02f * L);
        p.pivot  = Vec3(sx * 0.44f * W, g + 0.48f * H, 0.19f * L);
        p.half   = Vec3(0.07f * W, 0.20f * H, 0.17f * L);
        p.hingeAxis = Vec3(0.0f, sx > 0.0f ? -1.0f : 1.0f, 0.0f);
        p.hingeMax = 1.25f;
        p.toughness = 34000.0f * scale;
        p.mass = 26.0f * scale;
        if (ch.kind == CarKind::Sports) {
            // Full-length frameless door with a side beam. The lightweight
            // chassis mass would give it the hinge strength of a half door.
            p.mass = 29.f;
            p.toughness = 34000.f * (p.mass / 26.f);
            p.center.z = .083f;
            p.pivot.z = .699f;
            p.half.z = .616f;
        }
        if(commercialCab(ch.kind)) {
            p.center.z=ch.cabForward+.12f;
            p.center.y=g+(ch.kind==CarKind::CityBus?1.47f:1.08f);
            p.half.z=ch.kind==CarKind::CityBus?.55f:.45f;
            p.pivot=Vec3(sx*.45f*W,p.center.y,p.center.z+p.half.z);
        }
        m_geom[side ? PanelDoorR : PanelDoorL] = p;
    }

    // ---- mirrors: they come off if you look at them.
    for (int side = 0; side < 2; ++side) {
        const float sx = side ? 1.0f : -1.0f;
        p = PanelGeom();
        p.center = Vec3(sx * 0.52f * W, belt - 0.02f * H, 0.19f * L);
        if(commercialCab(ch.kind))
            p.center=ch.kind==CarKind::CityBus ? Vec3(sx*1.28f,g+2.34f,2.84f) : Vec3(sx*1.04f,g+1.43f,1.635f);
        p.pivot  = p.center;
        p.half   = Vec3(0.06f * W, 0.05f * H, 0.035f * L);
        p.hinged = false;
        p.toughness = 1400.0f;
        p.mass = 1.1f;
        m_geom[side ? PanelMirrorR : PanelMirrorL] = p;
    }

    // ---- glass ------------------------------------------------------------
    // Four rectangles on the greenhouse. The windscreen and the rear window are
    // raked, so their normals come out of the rake rather than being typed in -
    // a low sports car gets a nearly horizontal screen for free.
    const float yBelt = g + kGlassBelt * H;
    const float yTop  = g + kGlassTop * H;

    for (int i = 0; i < GlassCount; ++i) {
        const PaneSpan& s = kPanes[i];
        const float zA = s.z0 * L, zB = s.z1 * L;
        PaneGeom q;
        if (i == GlassWindscreen || i == GlassRear) {
            // A raked pane: it climbs from the beltline at its outer edge to
            // the roof at its inner one, and the rake IS the normal. A low
            // sports car therefore gets a nearly horizontal screen for free.
            const bool front = (i == GlassWindscreen);
            const Vec3 lo(0.0f, yBelt, front ? zB : zA);
            const Vec3 hi(0.0f, yTop,  front ? zA : zB);
            q.center = (lo + hi) * 0.5f;
            q.v = (hi - lo) * 0.5f;
            q.u = Vec3((front ? 0.36f : 0.33f) * W, 0.0f, 0.0f);
            q.normal = normalizeSafe(Vec3(0.0f, -q.v.z, q.v.y), Vec3(0, 1, 0));
            if ((q.normal.z < 0.0f) == front) q.normal = q.normal * -1.0f;
        } else {
            const float sx = (i == GlassSideR) ? 1.0f : -1.0f;
            q.center = Vec3(sx * 0.41f * W, (yBelt + yTop) * 0.5f, (zA + zB) * 0.5f);
            q.u = Vec3(0.0f, 0.0f, (zB - zA) * 0.5f);
            q.v = Vec3(0.0f, (yTop - yBelt) * 0.5f, 0.0f);
            q.normal = Vec3(sx, 0.0f, 0.0f);
        }
        // The bus windscreen is nearly vertical, and the rear window on the
        // delivery truck belongs to the cab, ahead of the cargo box.
        if (commercialCab(ch.kind)) {
            const bool bus=ch.kind==CarKind::CityBus;
            if (i==GlassWindscreen || i==GlassRear) {
                const bool front=i==GlassWindscreen;
                if (bus) {
                    q.center=front?Vec3(0,g+2.30f,2.95f):Vec3(0,g+2.38f,-3.25f);
                    q.u=Vec3(.92f,0,0);
                    q.v=front?Vec3(0,.69f,-.20f):Vec3(0,.62f,.015f);
                } else {
                    q.center=front?Vec3(0,g+1.63f,1.67f):Vec3(0,g+1.59f,.38f);
                    q.u=Vec3(.69f,0,0);
                    q.v=front?Vec3(0,.21f,-.22f):Vec3(0,.21f,.07f);
                }
                q.normal=normalize(cross(q.u,q.v))*(front?1.f:-1.f);
            } else {
                const float sx=i==GlassSideR?1.f:-1.f;
                q.center=bus?Vec3(sx*1.06f,g+2.18f,2.50f):Vec3(sx*.728f,g+1.60f,1.23f);
                q.u=Vec3(0,0,bus?.39f:.37f);
                q.v=Vec3(0,bus?.54f:.23f,0);
            }
        }
        m_pane[i] = q;
    }

    // ---- lamps ------------------------------------------------------------
    // Headlights are aimed slightly down and out, the way a real dipped beam
    // is: straight ahead would put the hot spot on the horizon and light
    // nothing the driver is about to drive over.
    for (int side = 0; side < 2; ++side) {
        const float sx = side ? 1.0f : -1.0f;
        LampGeom lg;
        lg.pos = vehicleLampLocal(ch, true, side!=0);
        lg.dir = normalize(Vec3(sx * 0.08f, -0.14f, 1.0f));
        lg.half = Vec3(0.078f, 0.078f, 0.030f);
        if (ch.kind==CarKind::Sports) lg.half=Vec3(.135f,.133f,.341f);
        lg.color = Vec3(1.00f, 0.96f, 0.88f);
        lg.intensity = 240.0f;
        lg.range = 34.0f;
        lg.outerDeg = 38.0f;
        lg.head = true;
        m_lampGeom[side ? LampHeadR : LampHeadL] = lg;

        lg.pos = vehicleLampLocal(ch, false, side!=0);
        lg.dir = Vec3(0.0f, 0.0f, -1.0f);
        lg.half = Vec3(0.075f * W, 0.040f * H, 0.016f * L);
        if (ch.kind==CarKind::Sports) lg.half=Vec3(.082f,.088f,.089f);
        lg.color = Vec3(1.00f, 0.10f, 0.05f);
        lg.intensity = 3.0f;             // it is seen, it does not light the road
        lg.range = 4.5f;
        lg.outerDeg = 0.0f;
        lg.head = false;
        m_lampGeom[side ? LampTailR : LampTailL] = lg;
    }

    reset();
}

void VehicleDamage::reset() {
    for (int i = 0; i < PanelCount; ++i) m_panels[i] = PanelDamage();
    for (int i = 0; i < GlassCount; ++i) m_glass[i] = GlassDamage();
    for (int i = 0; i < WheelCount; ++i) m_tyres[i] = TyreDamage();
    for (int i = 0; i < LampCount; ++i) m_lamps[i] = LampDamage();
    m_dents.clear();
    m_engine = 1.0f;
    m_radiator = 1.0f;
    m_fire = 0.0f;
    m_steerBias = 0.0f;
    m_absorbed = 0.0f;
    m_misfire = 0.0f;
    m_events.clear();
}

float VehicleDamage::rnd01() {
    m_rng = m_rng * 1664525u + 1013904223u;
    return (float)((m_rng >> 8) & 0xFFFFFF) / 16777216.0f;
}

void VehicleDamage::push(DamageEventType t, int idx, const Vec3& p, const Vec3& d, float v) {
    DamageEvent e;
    e.type = t;
    e.index = idx;
    e.point = p;
    e.dir = d;
    e.value = v;
    m_events.push_back(e);
}

// ============================== geometry ====================================
// Distance from a point to the outside of a box, zero inside it.
static float boxDistance(const Vec3& p, const Vec3& c, const Vec3& h) {
    const Vec3 d(std::fabs(p.x - c.x) - h.x,
                 std::fabs(p.y - c.y) - h.y,
                 std::fabs(p.z - c.z) - h.z);
    const Vec3 o(std::max(d.x, 0.0f), std::max(d.y, 0.0f), std::max(d.z, 0.0f));
    return length(o) + std::min(std::max(d.x, std::max(d.y, d.z)), 0.0f);
}

int VehicleDamage::panelAt(const Vec3& localPoint, float* dist) const {
    int best = -1;
    float bestD = 0.45f;                      // beyond this it hit bare shell
    for (int i = 0; i < PanelCount; ++i) {
        if (m_panels[i].state == PanelState::Detached) continue;
        const float d = boxDistance(localPoint, m_geom[i].center, m_geom[i].half);
        if (d < bestD) { bestD = d; best = i; }
    }
    if (dist) *dist = bestD;
    return best;
}

int VehicleDamage::paneAt(const Vec3& localPoint, float tolerance) const {
    int best = -1;
    float bestD = tolerance;
    for (int i = 0; i < GlassCount; ++i) {
        if (m_glass[i].shattered) continue;
        const PaneGeom& q = m_pane[i];
        const Vec3 h(std::max(std::fabs(q.u.x), std::fabs(q.v.x)) + 0.02f,
                     std::max(std::fabs(q.u.y), std::fabs(q.v.y)) + 0.02f,
                     std::max(std::fabs(q.u.z), std::fabs(q.v.z)) + 0.02f);
        const float d = boxDistance(localPoint, q.center, h);
        if (d < bestD) { bestD = d; best = i; }
    }
    return best;
}

int VehicleDamage::wheelAt(const Vec3& localPoint, float tolerance) const {
    int best = -1;
    float bestD = m_spec.tyre.radius + tolerance;
    for (int i = 0; i < WheelCount; ++i) {
        if (m_tyres[i].lost) continue;
        const float d = length(localPoint - m_wheelLocal[i]);
        if (d < bestD) { bestD = d; best = i; }
    }
    return best;
}

int VehicleDamage::lampAt(const Vec3& localPoint, float tolerance) const {
    int best = -1;
    float bestD = tolerance;
    for (int i = 0; i < LampCount; ++i) {
        if (m_lamps[i].broken) continue;
        const float d = boxDistance(localPoint, m_lampGeom[i].pos, m_lampGeom[i].half);
        if (d < bestD) { bestD = d; best = i; }
    }
    return best;
}

float VehicleDamage::crushLimit(const Vec3& p) const {
    const float L = m_spec.bodyLength, H = m_spec.bodyHeight;
    // The ends are a crumple zone and are MEANT to fold; the cabin is a safety
    // cell and barely moves; the roof is a hoop and moves less still.
    const float endness  = saturate((std::fabs(p.z) / (0.5f * L) - 0.40f) / 0.45f);
    const float roofness = saturate((p.y - (-m_spec.cgHeight + 0.72f * H)) / (0.24f * H));
    float limit = lerpf(0.13f, 0.30f, endness);
    limit = lerpf(limit, 0.06f, roofness);
    if (p.z < 0.0f) limit *= 0.86f;          // a boot is shorter than a bonnet
    return limit;
}

Quat VehicleDamage::panelSwing(int i) const {
    const PanelDamage& d = m_panels[i];
    if (d.hinge <= 1.0e-4f) return Quat::identity();
    return Quat::axisAngle(m_geom[i].hingeAxis, d.hinge);
}

// ============================== taking it ===================================
void VehicleDamage::hurtPanel(int i, float damage, const Vec3& point, const Vec3& dir) {
    if (i < 0 || i >= PanelCount) return;
    PanelDamage& d = m_panels[i];
    if (d.state == PanelState::Detached || damage <= 0.0f) return;

    d.health = std::max(d.health - damage, 0.0f);

    if (d.state == PanelState::Attached && d.health < 0.42f) {
        d.state = PanelState::Hanging;
        // It pops off its latch travelling the way the hit was going.
        d.hingeVel = 2.2f + 3.0f * (1.0f - d.health);
        push(DamageEventType::PanelLoose, i, point, dir, d.health);
    }
    if (d.health <= 0.0f) detach(i, dir, 1.5f);
}

void VehicleDamage::detach(int i, const Vec3& dir, float speed) {
    PanelDamage& d = m_panels[i];
    if (d.state == PanelState::Detached) return;
    d.state = PanelState::Detached;
    d.health = 0.0f;
    push(DamageEventType::PanelLost, i, m_geom[i].center, dir, speed);
}

void VehicleDamage::hurtGlass(int i, float damage, bool bullet, const Vec3& point) {
    if (i < 0 || i >= GlassCount) return;
    GlassDamage& g = m_glass[i];
    if (g.shattered) return;

    g.health = std::max(g.health - damage, 0.0f);
    if (bullet) {
        ++g.cracks;
        push(DamageEventType::GlassCracked, i, point, m_pane[i].normal, (float)g.cracks);
    }
    // Laminated glass holds together for two or three holes and then the whole
    // pane lets go at once. That is what glass does; it has no middle ground.
    if (g.health <= 0.0f || g.cracks >= 3) {
        g.shattered = true;
        g.health = 0.0f;
        push(DamageEventType::GlassShattered, i, m_pane[i].center, m_pane[i].normal, 1.0f);
    }
}

void VehicleDamage::hurtTyre(int i, float damage, float leak) {
    if (i < 0 || i >= WheelCount || damage <= 0.0f) return;
    TyreDamage& t = m_tyres[i];
    const bool wasGood = t.leak <= 0.0f && !t.burst;

    t.health = std::max(t.health - damage, 0.0f);
    t.leak = std::max(t.leak, leak);

    if (t.health <= 0.0f && !t.burst) {
        // A blowout: the carcass lets go and there is nothing left to leak.
        t.burst = true;
        t.inflation = 0.0f;
        t.leak = 0.0f;
        push(DamageEventType::TyreBurst, i, m_wheelLocal[i], Vec3(0, 1, 0), 1.0f);
    } else if (wasGood && t.leak > 0.0f) {
        push(DamageEventType::TyrePunctured, i, m_wheelLocal[i], Vec3(0, 1, 0), t.leak);
    }
}

// Glass in a housing: it survives being rained on and nothing else. A lamp is
// either lit or it is a hole, which is why it has no cracked state the way a
// windscreen does.
void VehicleDamage::hurtLamp(int i, float damage, const Vec3& point) {
    if (i < 0 || i >= LampCount) return;
    LampDamage& d = m_lamps[i];
    if (d.broken || damage <= 0.0f) return;
    d.health = std::max(d.health - damage, 0.0f);
    if (d.health <= 0.0f) {
        d.broken = true;
        push(DamageEventType::LampBroken, i, point, m_lampGeom[i].dir, 0.0f);
    }
}

// A corner taking a real hit. Below `bend` the suspension absorbs it; past that
// the geometry is out and stays out; past `tear` the hub has let go.
void VehicleDamage::hurtWheel(int i, float energy, const Vec3& point) {
    if (i < 0 || i >= WheelCount) return;
    TyreDamage& t = m_tyres[i];
    if (t.lost) return;

    const float bend = 18000.0f, tear = 62000.0f;
    if (energy < bend) return;

    if (energy >= tear) {
        t.lost = true;
        t.inflation = 0.0f;
        t.leak = 0.0f;
        t.burst = true;
        push(DamageEventType::WheelLost, i, point, Vec3(0, 1, 0), energy);
        return;
    }

    // Which way it leans follows which side of the car it is: a corner folded
    // into the arch tips the top of the wheel inward.
    const float add = 0.30f * saturate((energy - bend) / (tear - bend));
    const float was = std::fabs(t.camber);
    t.camber = clampf(t.camber + add * (wheelIsLeft(i) ? 1.0f : -1.0f), -0.42f, 0.42f);
    if (std::fabs(t.camber) > was + 0.01f)
        push(DamageEventType::WheelBent, i, point, Vec3(0, 1, 0), t.camber);
}

void VehicleDamage::hurtEngine(const Vec3& localPoint, float energy) {
    // Everything ahead of the front axle line is engine bay. The radiator is at
    // the very front, which is why it always goes first.
    const float front = localPoint.z / (0.5f * std::max(m_spec.bodyLength, 0.1f));
    if (front < 0.25f) return;
    const float reach = saturate((front - 0.25f) / 0.55f);

    const float wasRad = m_radiator;
    m_radiator = std::max(m_radiator - energy * reach / 22000.0f, 0.0f);
    if (wasRad > 0.35f && m_radiator <= 0.35f)
        push(DamageEventType::EngineSteam, -1, localPoint, Vec3(0, 1, 0), 1.0f);

    // The block itself only starts to care once the radiator is gone.
    if (m_radiator < 0.5f) {
        const bool wasAlive = m_engine > 0.0f;
        m_engine = std::max(m_engine - energy * reach / 60000.0f, 0.0f);
        if (wasAlive && m_engine <= 0.0f)
            push(DamageEventType::EngineDead, -1, localPoint, Vec3(0, 1, 0), 0.0f);
    }
}

void VehicleDamage::impact(const Vec3& localPoint, const Vec3& localDir, float energy,
                           float radius) {
    if (energy <= kElasticEnergy) return;
    const Vec3 dir = normalizeSafe(localDir, Vec3(0, 0, -1));
    m_absorbed += energy;
    push(DamageEventType::Crash, -1, localPoint, dir, energy);

    // 1. the shell folds
    const float limit = crushLimit(localPoint);
    const float folded = m_dents.add(localPoint, dir, energy, clampf(radius, 0.10f, 0.9f),
                                     limit);

    // 2. whatever is bolted to that part of it takes the hit
    float dist = 0.0f;
    const int pi = panelAt(localPoint, &dist);
    if (pi >= 0) {
        // Energy that landed next to a panel rather than on it is shared with
        // the shell, so clipping a post beside the door does not rip it off.
        const float share = 1.0f - saturate(dist / 0.45f);
        hurtPanel(pi, energy * share * kPanelShare / m_geom[pi].toughness, localPoint, dir);

        // The same hit travels through the fasteners into whatever is next to
        // this panel. Distance still decides the share: the far door is a
        // metre away and gets nothing.
        for (int k = 0; k < 3; ++k) {
            const int n = kPanelLink[pi][k];
            if (n < 0 || m_panels[n].state == PanelState::Detached) continue;
            const float nd = boxDistance(localPoint, m_geom[n].center, m_geom[n].half);
            const float ns = (1.0f - saturate(nd / 0.85f)) * 0.26f;
            if (ns > 0.035f)
                hurtPanel(n, energy * ns * kPanelShare / m_geom[n].toughness, localPoint, dir);
        }

        // Past maxDepth the metal has nowhere left to go, so the leftover
        // energy tears rather than folds. A park-and-ride nudge never reaches
        // this; a nose that is already packed solid does.
        if (m_dents.depthAt(localPoint) >= limit * 0.98f) {
            const float leftover = std::max(energy - folded, 0.0f);
            if (leftover > 1500.0f)
                hurtPanel(pi, leftover * 0.10f / m_geom[pi].toughness, localPoint, dir);
        }
    }

    // 3. glass has no give at all: a hard hit anywhere near a pane bursts it,
    //    and a bent frame does the rest the moment the dent is in, not a
    //    frame later.
    const int gi = paneAt(localPoint, 0.55f);
    if (gi >= 0 && energy > 2600.0f)
        hurtGlass(gi, saturate(energy / 9000.0f), false, localPoint);
    for (int i = 0; i < GlassCount; ++i) {
        if (m_glass[i].shattered) continue;
        const float dep = m_dents.depthAt(m_pane[i].center);
        if (dep > 0.055f) hurtGlass(i, 1.0f, false, m_pane[i].center);
        else if (dep > 0.028f)
            hurtGlass(i, saturate(dep / 0.055f) * 0.40f, false, m_pane[i].center);
    }

    // 4. a kerb strike or a post through the arch kills the tyre, and a big
    //    enough one takes the corner with it
    const int wi = wheelAt(localPoint, 0.16f);
    if (wi >= 0 && energy > 900.0f) {
        if (energy > 7000.0f) hurtTyre(wi, 1.0f, 0.0f);
        else                  hurtTyre(wi, energy / 9000.0f, 0.06f + energy / 60000.0f);
        hurtWheel(wi, energy, localPoint);
    }

    // 5. lamps. They sit in the ends of the car, which is where most of what
    //    happens to a car happens - and a hit spread wide enough to reach one
    //    usually reaches the other, which is why this is not "the nearest lamp".
    // A lens goes when the metal it is set into folds, or when the hit lands
    // right on it. The first rule is the one that matters: it is why a nose-on
    // crash takes both headlights and a light fence - wide contact, shallow
    // crush - takes neither, without either case being written down anywhere.
    if (energy > 600.0f) {
        for (int i = 0; i < LampCount; ++i) {
            if (m_lamps[i].broken) continue;
            const float d = boxDistance(localPoint, m_lampGeom[i].pos, m_lampGeom[i].half);
            const bool onIt = d < std::min(radius * 0.4f, 0.25f);   // it landed on the lens
            // A swept lens can run down the wing for half a metre. Test
            // the part of the housing nearest the impact as well as its hub.
            const LampGeom& lamp=m_lampGeom[i];
            const Vec3 off=localPoint-lamp.pos, h=lamp.half;
            const Vec3 edge=lamp.pos+Vec3(clampf(off.x,-h.x,h.x),clampf(off.y,-h.y,h.y),
                                         clampf(off.z,-h.z,h.z));
            if (onIt || m_dents.depthAt(lamp.pos) > .004f || m_dents.depthAt(edge) > .004f)
                hurtLamp(i, 1.0f, localPoint);
        }
    }

    // 6. the engine bay
    hurtEngine(localPoint, energy);

    // 6. a front corner hit bends the steering: the further off centre it lands
    //    and the harder it lands, the more the driver has to hold against.
    const float L = std::max(m_spec.bodyLength, 0.1f), W = std::max(m_spec.bodyWidth, 0.1f);
    if (localPoint.z > 0.20f * L) {
        const float lever = clampf(localPoint.x / (0.5f * W), -1.0f, 1.0f);
        const float bend = clampf(energy / 260000.0f, 0.0f, 0.05f) * lever;
        m_steerBias = clampf(m_steerBias - bend, -0.09f, 0.09f);
    }
}

void VehicleDamage::bullet(const Vec3& localPoint, const Vec3& localDir, float energy) {
    if (energy <= 30.0f) return;
    const Vec3 dir = normalizeSafe(localDir, Vec3(0, 0, -1));

    const int gi = paneAt(localPoint, 0.10f);
    if (gi >= 0) {
        hurtGlass(gi, energy > 2200.0f ? 1.0f : 0.40f, true, localPoint);
        return;                                  // it went through the window
    }

    const int li = lampAt(localPoint, 0.06f);
    if (li >= 0) {
        hurtLamp(li, 1.0f, localPoint);          // one round is one headlight
        return;
    }

    const int wi = wheelAt(localPoint, 0.05f);
    if (wi >= 0) {
        // Air does not rush out of a bullet hole all at once, which is what
        // makes a shot-out tyre worse than a burst one: it goes down while the
        // car is still being driven on it.
        hurtTyre(wi, energy / 4500.0f, 0.10f + energy / 26000.0f);
        return;
    }

    // Sheet steel: a hole and a small crater, not a structural event.
    m_dents.add(localPoint, dir, energy * 0.55f, 0.075f,
                std::min(crushLimit(localPoint) * 0.14f, 0.022f));
    m_absorbed += energy * 0.2f;

    float dist = 0.0f;
    const int pi = panelAt(localPoint, &dist);
    if (pi >= 0 && dist < 0.12f)
        hurtPanel(pi, energy * 0.14f / m_geom[pi].toughness, localPoint, dir);

    hurtEngine(localPoint, energy * 0.55f);
}

void VehicleDamage::blast(const Vec3& localCenter, float energy, float radius) {
    if (energy <= 0.0f || radius <= 0.0f) return;
    m_absorbed += energy;

    for (int i = 0; i < PanelCount; ++i) {
        if (m_panels[i].state == PanelState::Detached) continue;
        const float d = length(m_geom[i].center - localCenter);
        const float f = 1.0f - saturate(d / radius);
        if (f <= 0.0f) continue;
        const Vec3 dir = normalizeSafe(m_geom[i].center - localCenter, Vec3(0, 1, 0));
        const float e = energy * f * f;
        m_dents.add(m_geom[i].center, dir * -1.0f, e, 0.45f, crushLimit(m_geom[i].center));
        hurtPanel(i, e / m_geom[i].toughness, m_geom[i].center, dir);
    }
    for (int i = 0; i < GlassCount; ++i) {
        const float d = length(m_pane[i].center - localCenter);
        if (d >= radius * 1.15f) continue;
        const float f = 1.0f - saturate(d / (radius * 1.15f));
        // A blast next to the car still takes the glass; a distant pop that
        // happens to sit inside a huge radius does not.
        const float dose = energy * f * f;
        hurtGlass(i, dose > 2500.0f ? 1.0f : saturate(dose / 8000.0f), false,
                  m_pane[i].center);
    }
    for (int i = 0; i < WheelCount; ++i) {
        const float d = length(m_wheelLocal[i] - localCenter);
        if (d >= radius * 0.85f) continue;
        hurtTyre(i, 1.0f, 0.0f);
        hurtWheel(i, energy * sq(1.0f - saturate(d / radius)), m_wheelLocal[i]);
    }
    for (int i = 0; i < LampCount; ++i) {
        if (length(m_lampGeom[i].pos - localCenter) < radius * 1.1f)
            hurtLamp(i, 1.0f, m_lampGeom[i].pos);
    }
    hurtEngine(localCenter, energy * 0.5f);
}

void VehicleDamage::scrape(const Vec3& localPoint, const Vec3& localDir, float energy) {
    if (energy <= kElasticEnergy) return;
    // A scrape is long and shallow: the same energy spread over a wide, thin
    // crease, and no structure behind it.
    m_dents.add(localPoint, normalizeSafe(localDir, Vec3(0, 0, -1)), energy * 0.35f,
                0.30f, std::min(crushLimit(localPoint) * 0.35f, 0.05f));
    m_absorbed += energy * 0.2f;
    const int pi = panelAt(localPoint, nullptr);
    if (pi >= 0) hurtPanel(pi, energy * 0.25f / m_geom[pi].toughness, localPoint, localDir);
}

// ============================== per frame ===================================
void VehicleDamage::update(float dt, const Vec3& localAccel, float speed) {
    if (dt <= 0.0f) return;

    // ---- tyres deflating ---------------------------------------------------
    for (int i = 0; i < WheelCount; ++i) {
        TyreDamage& t = m_tyres[i];
        if (t.leak <= 0.0f) continue;
        // Rolling pumps the air out faster than standing does.
        const float rate = t.leak * (0.35f + 0.09f * std::min(speed, 30.0f));
        t.inflation = std::max(t.inflation - rate * dt, 0.0f);
        if (t.inflation <= 0.02f) {
            t.inflation = 0.0f;
            t.leak = 0.0f;
            if (!t.burst) {
                t.burst = true;
                push(DamageEventType::TyreBurst, i, m_wheelLocal[i], Vec3(0, 1, 0), 0.0f);
            }
        }
    }

    // ---- panels that are hanging on -----------------------------------------
    for (int i = 0; i < PanelCount; ++i) {
        PanelDamage& d = m_panels[i];
        if (d.state != PanelState::Hanging) continue;
        const PanelGeom& g = m_geom[i];

        // What swings it: the car's own acceleration acting on the panel's
        // centre of mass, plus the air trying to tear it further open. A door
        // hanging on a car that brakes hard swings forward; on a car that turns
        // away from it, outward.
        const Vec3 arm = g.center - g.pivot;
        const Vec3 swing = cross(g.hingeAxis, arm);       // the way it opens
        const float drive = -dot(localAccel, normalizeSafe(swing, Vec3(0, 0, 1)));
        const float air = (g.hinged ? 1.0f : 0.35f) * sq(std::min(speed, 45.0f)) * 0.0022f;

        // Gravity wants a bonnet or a boot lid shut and a door open; the hinge
        // axis already knows which of those this is.
        const float weight = -dot(Vec3(0.0f, -9.81f, 0.0f),
                                  normalizeSafe(swing, Vec3(0, 0, 1)));

        const float accel = (drive + weight) * 0.42f + air;
        d.hingeVel += accel * dt;
        d.hingeVel -= d.hingeVel * std::min(1.4f * dt, 1.0f);
        d.hinge += d.hingeVel * dt;

        if (d.hinge < 0.0f) {                     // slammed shut
            d.hinge = 0.0f;
            if (d.hingeVel < -1.5f) {
                // Slamming is not free: it works the hinge and a door that has
                // been thrown shut a few times at speed stops being a door.
                d.health = std::max(d.health - 0.020f * std::fabs(d.hingeVel), 0.0f);
            }
            d.hingeVel = -d.hingeVel * 0.18f;
        } else if (d.hinge > g.hingeMax) {        // hit the end of its travel
            d.hinge = g.hingeMax;
            const float slam = std::fabs(d.hingeVel);
            d.hingeVel = -d.hingeVel * 0.25f;
            d.health = std::max(d.health - 0.020f * slam, 0.0f);
        }

        // A panel flapping at speed tears itself off sooner or later.
        const float wear = (0.012f + 0.0012f * speed) * (0.4f + d.hinge) * dt;
        d.health = std::max(d.health - wear, 0.0f);

        if (d.health <= 0.0f) {
            const Vec3 dir = normalizeSafe(swing, Vec3(0, 0, -1));
            detach(i, dir, std::max(std::fabs(d.hingeVel) * length(arm), 1.0f));
        }
    }

    // ---- glass the bent frame finally lets go of ----------------------------
    for (int i = 0; i < GlassCount; ++i) {
        if (m_glass[i].shattered) continue;
        if (m_dents.depthAt(m_pane[i].center) > 0.055f)
            hurtGlass(i, 1.0f, false, m_pane[i].center);
    }

    // ---- the engine ---------------------------------------------------------
    if (m_radiator < 0.45f && m_engine > 0.0f) {
        // No coolant: it cooks itself, slowly at first.
        const float boil = (0.45f - m_radiator) * 0.012f;
        m_engine = std::max(m_engine - boil * dt, 0.0f);
        if (m_engine <= 0.0f)
            push(DamageEventType::EngineDead, -1, Vec3(0, 0, 0.4f * m_spec.bodyLength),
                 Vec3(0, 1, 0), 0.0f);
    }
    // A sick engine stumbles rather than fading smoothly - that is what tells
    // the player it is about to stop.
    if (m_engine < 0.55f && m_engine > 0.0f) {
        m_misfire = damp(m_misfire, rnd01() < (0.55f - m_engine) ? 1.0f : 0.0f, 9.0f, dt);
    } else {
        m_misfire = damp(m_misfire, 0.0f, 6.0f, dt);
    }

    if (m_engine <= 0.0f && severity() > 0.62f)
        m_fire = std::min(m_fire + dt * 0.10f, 1.0f);

    // Fire eats the engine bay from the inside: bonnet, front bumper, then
    // the windscreen. The rest of the car is not on fire just because the
    // block is.
    if (m_fire > 0.15f) {
        const float eat = m_fire * dt * 0.050f;
        hurtPanel(PanelHood, eat, m_geom[PanelHood].center, Vec3(0, -1, 0));
        hurtPanel(PanelFrontBumper, eat * 0.65f, m_geom[PanelFrontBumper].center,
                  Vec3(0, 0, -1));
        if (m_fire > 0.40f)
            hurtGlass(GlassWindscreen, eat * 0.85f, false, m_pane[GlassWindscreen].center);
    }
}

// ============================== queries =====================================
float VehicleDamage::powerScale() const {
    if (m_engine <= 0.0f) return 0.0f;
    return clampf(lerpf(0.30f, 1.0f, m_engine) * (1.0f - 0.55f * m_misfire), 0.0f, 1.0f);
}

float VehicleDamage::smokeRate() const {
    if (m_fire > 0.0f) return 1.0f;
    // Steam from a dead radiator, then oil smoke once the block is going too.
    const float steam = saturate((0.45f - m_radiator) / 0.45f);
    const float burn  = saturate((0.60f - m_engine) / 0.60f);
    return saturate(std::max(steam, burn * 1.2f));
}

float VehicleDamage::dragScale() const {
    float extra = saturate(m_dents.total() / (0.9f * m_spec.bodyLength)) * 0.30f;
    for (int i = 0; i < PanelCount; ++i)
        if (m_panels[i].state == PanelState::Hanging)
            extra += 0.12f * saturate(m_panels[i].hinge);
    return 1.0f + extra;
}

float VehicleDamage::severity() const {
    float s = saturate(m_absorbed / 260000.0f) * 0.42f;
    int lost = 0, hanging = 0, broken = 0, flat = 0;
    for (int i = 0; i < PanelCount; ++i) {
        if (m_panels[i].state == PanelState::Detached) ++lost;
        else if (m_panels[i].state == PanelState::Hanging) ++hanging;
    }
    for (int i = 0; i < GlassCount; ++i) if (m_glass[i].shattered) ++broken;
    for (int i = 0; i < WheelCount; ++i)
        if (m_tyres[i].lost) flat += 2;
        else if (m_tyres[i].inflation < 0.5f || std::fabs(m_tyres[i].camber) > 0.1f) ++flat;
    int dark = 0;
    for (int i = 0; i < LampCount; ++i) if (m_lamps[i].broken) ++dark;

    s += (float)lost / (float)PanelCount * 0.20f;
    s += (float)hanging / (float)PanelCount * 0.07f;
    s += (float)broken / (float)GlassCount * 0.11f;
    s += (float)flat / (float)(WheelCount * 2) * 0.12f;
    s += (float)dark / (float)LampCount * 0.05f;
    s += (1.0f - m_engine) * 0.12f;
    return saturate(s);
}

} // namespace pm
