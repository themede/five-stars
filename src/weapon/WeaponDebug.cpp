// =============================================================================
//  WeaponDebug.cpp - line drawing for the weapon module.
// =============================================================================
#include "WeaponDebug.h"
#include "../render/Renderer.h"

namespace pm {

static const Vec3 kTracerCol(1.00f, 0.82f, 0.35f);
static const Vec3 kImpactCol(1.00f, 0.55f, 0.20f);
static const Vec3 kPenCol   (0.45f, 0.85f, 1.00f);
static const Vec3 kRicoCol  (1.00f, 0.30f, 0.30f);
static const Vec3 kBlastCol (1.00f, 0.45f, 0.10f);
static const Vec3 kSpreadCol(0.40f, 1.00f, 0.55f);

void WeaponDebug::drawShots(Renderer& r, const WeaponSystem& sys) {
    std::vector<TracerSegment> segs;
    sys.collectTracers(segs);
    for (const TracerSegment& s : segs) r.line(s.a, s.b, kTracerCol, s.alpha);

    for (const Projectile& p : sys.projectiles()) {
        if (!p.active || p.kind != ProjectileKind::Grenade) continue;
        r.lineCross(p.pos, 0.12f, kBlastCol);
    }
}

void WeaponDebug::drawEvents(Renderer& r, const WeaponSystem& sys) {
    for (const WeaponEvent& e : sys.events()) {
        switch (e.type) {
            case WeaponEventType::Impact:
                r.line(e.pos, e.pos + e.dir * 0.25f, kImpactCol);
                r.lineCross(e.pos, 0.06f, kImpactCol);
                break;
            case WeaponEventType::Penetrate:
                r.lineCross(e.pos, 0.08f, kPenCol);
                break;
            case WeaponEventType::Ricochet:
                r.line(e.pos, e.pos + e.dir * 0.6f, kRicoCol);
                break;
            case WeaponEventType::Explosion:
                r.lineCircle(e.pos, e.value, kBlastCol, 32);
                r.lineCircle(e.pos, e.value * 0.5f, kBlastCol, 24);
                break;
            case WeaponEventType::Damage:
                r.lineCross(e.pos, 0.10f + e.value * 0.002f,
                            e.zone == HitZone::Head ? Vec3(1, 0.2f, 0.2f) : Vec3(1, 1, 1));
                break;
            default:
                break;
        }
    }
}

void WeaponDebug::drawSpread(Renderer& r, const Weapon& w, const ShooterState& sh, float dist) {
    if (!w.valid()) return;
    Vec3 dir = normalizeSafe(sh.aimDir, Vec3(0, 0, 1));
    Vec3 up = std::fabs(dir.y) > 0.99f ? Vec3(1, 0, 0) : Vec3(0, 1, 0);
    Vec3 right = normalize(cross(up, dir));
    Vec3 realUp = cross(dir, right);

    Vec3 center = sh.eyePos + dir * dist;
    float radius = std::tan(w.spreadAngle()) * dist;

    Vec3 prev;
    const int segs = 32;
    for (int i = 0; i <= segs; ++i) {
        float a = (float)i / segs * TWO_PI;
        Vec3 p = center + right * (std::cos(a) * radius) + realUp * (std::sin(a) * radius);
        if (i > 0) r.line(prev, p, kSpreadCol, 0.8f);
        prev = p;
    }
    r.lineCross(center, 0.05f, kSpreadCol);
}

void WeaponDebug::drawTrajectory(Renderer& r, const WeaponSystem& sys, const AmmoSpec& ammo,
                                 const Vec3& origin, const Vec3& dir, float seconds) {
    // Same velocity step the live round and the aim solver share, so the
    // predicted arc, the holdover and the tracer cannot drift apart.
    Vec3 pos = origin;
    Vec3 vel = normalizeSafe(dir, Vec3(0, 0, 1)) * ammo.muzzleVelocity;
    float life = 0.0f;
    const float h = 1.0f / 60.0f;
    int steps = (int)(seconds / h);

    for (int i = 0; i < steps; ++i) {
        stepBallisticVelocity(vel, life, ammo, h, sys.gravity(), sys.wind(), sys.atmosphere());
        Vec3 next = pos + vel * h;
        r.line(pos, next, Vec3(0.5f, 0.7f, 1.0f), 0.6f);
        pos = next;
        life += h;
    }
}

} // namespace pm
