#include "Remotes.h"
#include "../render/DevUI.h"
#include <cmath>

namespace pm {

static const float kRemoteRimLock = 2.6f;

static bool projectName(const Mat4& view, const Mat4& proj, const Vec3& p,
                        float sw, float sh, float& sx, float& sy) {
    const Mat4 vp = view * proj;
    const float x = p.x * vp.m[0][0] + p.y * vp.m[1][0] + p.z * vp.m[2][0] + vp.m[3][0];
    const float y = p.x * vp.m[0][1] + p.y * vp.m[1][1] + p.z * vp.m[2][1] + vp.m[3][1];
    const float w = p.x * vp.m[0][3] + p.y * vp.m[1][3] + p.z * vp.m[2][3] + vp.m[3][3];
    if (w <= 0.08f) return false;
    const float nx = x / w;
    const float ny = y / w;
    if (nx < -1.15f || nx > 1.15f || ny < -1.20f || ny > 1.20f) return false;
    sx = (nx * 0.5f + 0.5f) * sw;
    sy = (0.5f - ny * 0.5f) * sh;
    return true;
}

static bool shoveCar(Character& body, float radius, const Vec3& pos, float yaw,
                     const ChassisSpec& spec, Vec3& push, Vec3& normal) {
    const Quat q = Quat::rotY(yaw);
    const Vec3 local = rotate(conjugate(q),
                              Vec3(body.state().pos.x - pos.x, 0.0f,
                                   body.state().pos.z - pos.z));
    const float hx = spec.bodyWidth * 0.5f + radius;
    const float hz = spec.bodyLength * 0.5f + radius;
    if (std::fabs(local.x) > hx || std::fabs(local.z) > hz) return false;
    const float px = hx - std::fabs(local.x);
    const float pz = hz - std::fabs(local.z);
    const Vec3 ln = (px < pz) ? Vec3(signf(local.x), 0, 0)
                              : Vec3(0, 0, signf(local.z));
    normal = normalizeSafe(rotate(q, ln), Vec3(1, 0, 0));
    normal.y = 0.0f;
    normal = normalizeSafe(normal, Vec3(1, 0, 0));
    push = normal * std::min(px, pz);
    return true;
}

void Remotes::init(HumanRig* meshRig) {
    m_rig = meshRig;
    for (int i = 0; i < kOnlineMaxPeers; ++i)
        m_body[i] = RemoteBody();
}

void Remotes::setHeightQuery(Locomotion::HeightFn fn, void* user) {
    m_heightFn = fn;
    m_heightUser = user;
    for (int i = 0; i < kOnlineMaxPeers; ++i)
        if (m_body[i].live)
            m_body[i].loco.setHeightQuery(fn, user);
}

int Remotes::count() const {
    int n = 0;
    for (int i = 0; i < kOnlineMaxPeers; ++i)
        if (m_body[i].live) ++n;
    return n;
}

const RemoteBody* Remotes::at(int i) const {
    int k = 0;
    for (int s = 0; s < kOnlineMaxPeers; ++s) {
        if (!m_body[s].live) continue;
        if (k == i) return &m_body[s];
        ++k;
    }
    return nullptr;
}

void Remotes::spawn(uint8_t id, const char* name) {
    if (id >= kOnlineMaxPeers) return;
    RemoteBody& b = m_body[id];
    if (b.live) {
        onlineCopyName(b.name, name);
        return;
    }
    b = RemoteBody();
    b.id = id;
    b.entity = kOnlineEntity0 + (int)id;
    b.meshVariant = (int)id % 5 + 1;
    b.live = true;
    onlineCopyName(b.name, name);

    uint32_t rng = 0x0A11u + (uint32_t)id * 7919u;
    b.phys = randomPhysique(rng);
    b.rig.build(b.phys.height);
    b.radius = b.phys.radius();
    b.ctrl.init(Vec3(), 0.0f);
    b.ctrl.applyPhysique(b.phys);
    b.loco.init(&b.rig);
    b.loco.setHeightQuery(m_heightFn, m_heightUser);
    b.seated.init(&b.rig);
    b.pose.init(b.rig.skel);
    b.paint = onlinePaint(b.name);
}

void Remotes::plant(RemoteBody& b) {
    const Vec3 p = b.ctrl.state().pos;
    if (m_ground) {
        const GroundSample s = m_ground->sample(p);
        b.ctrl.setGroundHeight(s.height);
        b.ctrl.setSink(s.feel.sink);
        b.ctrl.setGroundNormal(s.normal);
        b.loco.setGroundY(s.height);
        b.loco.setFeel(s.feel);
        return;
    }
    if (!m_heightFn) return;
    const float y = m_heightFn(m_heightUser, p.x, p.z);
    b.ctrl.setGroundHeight(y);
    b.ctrl.setSink(0.0f);
    b.loco.setGroundY(y);
}

void Remotes::apply(RemoteBody& b, const OnlinePose& p) {
    const float err = lengthXZ(p.pos - b.ctrl.state().pos);
    b.ctrl.teleport(p.pos);
    b.ctrl.setYaw(p.yaw);
    b.ctrl.setVelocity(p.vel);
    if (err > 6.0f)
        b.loco.reset(b.ctrl.state());
    b.ctrl.setAimLock((p.flags & OnlineAim) != 0, p.yaw);
    b.ctrl.setDown((p.flags & OnlineDown) != 0);
    b.health = p.health;
    const bool wasDrive = b.driving;
    b.driving = (p.flags & OnlineDriving) != 0;
    b.steer = onlineSteerF(p.steer);
    if (b.driving && p.carKind < (uint8_t)CarKind::Count)
        b.carKind = (CarKind)p.carKind;
    else if (b.driving)
        b.carKind = CarKind::Hatchback;
    b.paint = onlinePaint(b.name);
    if (b.driving && !wasDrive)
        b.seated.reset();
    if (!b.driving && wasDrive)
        b.loco.reset(b.ctrl.state());
}

void Remotes::sync(const Session& s, float dt) {
    (void)dt;
    bool keep[kOnlineMaxPeers] = {};
    for (int i = 0; i < s.remoteCount(); ++i) {
        const OnlinePeer* p = s.remote(i);
        if (!p) continue;
        spawn(p->id, p->name);
        keep[p->id] = true;
        OnlinePose pose;
        if (!s.sample(p->id, pose)) continue;
        apply(m_body[p->id], pose);
    }
    for (int i = 0; i < kOnlineMaxPeers; ++i)
        if (m_body[i].live && !keep[i])
            m_body[i] = RemoteBody();
}

void Remotes::animate(float dt) {
    const float meshScale = (m_rig && m_rig->scale > 0.01f) ? m_rig->scale : 1.0f;
    for (int i = 0; i < kOnlineMaxPeers; ++i) {
        RemoteBody& b = m_body[i];
        if (!b.live) continue;
        plant(b);
        if (b.driving) {
            const ChassisSpec spec = carChassis(b.carKind);
            const float wr = spec.tyre.radius > 0.05f ? spec.tyre.radius : 0.32f;
            const float v = lengthXZ(b.ctrl.state().velocity);
            b.wheelSpin += (v / wr) * dt;
            const Cockpit pit = cockpitFor(spec.cgHeight, spec.cabinClearance(),
                                           spec.bodyWidth, true, spec.cabForward);
            const Quat q = Quat::rotY(b.ctrl.state().yaw);
            const Vec3 o = b.ctrl.state().pos;
            SeatRig sr;
            sr.bodyRot = q;
            sr.hip = o + rotate(q, pit.hip);
            sr.wheelHub = o + rotate(q, pit.wheelHub);
            sr.wheelRot = q * pit.wheelRot;
            sr.wheelRadius = pit.wheelRadius;
            sr.pedal[0] = o + rotate(q, pit.pedal[0]);
            sr.pedal[1] = o + rotate(q, pit.pedal[1]);
            sr.steerAngle = b.steer * kRemoteRimLock;
            sr.steerNorm = b.steer;
            b.seated.update(sr, dt, b.pose);
            if (m_rig)
                b.pose.skinningMatrices(m_rig->skel, b.rig.scale / meshScale, b.bones);
            else
                b.pose.skinningMatrices(b.rig.skel, 1.0f, b.bones);
            continue;
        }
        if (b.ctrl.down()) {
            if (b.bones.empty() && m_rig)
                b.pose.skinningMatrices(m_rig->skel, b.rig.scale / meshScale, b.bones);
            continue;
        }
        const float yaw = b.ctrl.state().yaw;
        b.loco.setLook(Vec3(std::sin(yaw), 0.0f, std::cos(yaw)));
        b.loco.update(b.ctrl.state(), dt, b.pose);
        if (m_rig)
            b.pose.skinningMatrices(m_rig->skel, b.rig.scale / meshScale, b.bones);
        else
            b.pose.skinningMatrices(b.rig.skel, 1.0f, b.bones);
    }
}

static void shoveOne(Character& body, float radius, const Vec3& other, float orad) {
    Vec3 d = body.state().pos - other;
    d.y = 0.0f;
    const float dist = lengthXZ(d);
    const float minD = radius + orad;
    if (dist >= minD) return;
    const Vec3 n = dist > 1e-4f ? d * (1.0f / dist) : Vec3(1, 0, 0);
    body.pushOut(n * (minD - dist), n);
}

void Remotes::shoveLocal(Character& player, float radius, float mass) {
    (void)mass;
    for (int i = 0; i < kOnlineMaxPeers; ++i) {
        const RemoteBody& b = m_body[i];
        if (!b.live) continue;
        if (b.driving) {
            Vec3 push, n;
            if (shoveCar(player, radius, b.ctrl.state().pos, b.ctrl.state().yaw,
                         carChassis(b.carKind), push, n))
                player.pushOut(push, n);
            continue;
        }
        shoveOne(player, radius, b.ctrl.state().pos, b.radius);
    }
}

void Remotes::shoveCrowd(Crowd& crowd) {
    for (int i = 0; i < kOnlineMaxPeers; ++i) {
        const RemoteBody& b = m_body[i];
        if (!b.live) continue;
        for (int k = 0; k < crowd.count(); ++k) {
            Actor& a = crowd.actor(k);
            if (b.driving) {
                Vec3 push, n;
                if (shoveCar(a.ctrl, a.radius, b.ctrl.state().pos, b.ctrl.state().yaw,
                             carChassis(b.carKind), push, n))
                    a.ctrl.pushOut(push, n);
            } else {
                shoveOne(a.ctrl, a.radius, b.ctrl.state().pos, b.radius);
            }
        }
    }
}

void Remotes::paintNames(DevUI& ui, const Mat4& view, const Mat4& proj,
                         float screenW, float screenH, const Vec3& viewPos) const {
    const UiColor col(0.72f, 0.90f, 1.00f, 0.92f);
    for (int i = 0; i < kOnlineMaxPeers; ++i) {
        const RemoteBody& b = m_body[i];
        if (!b.live || !b.name[0]) continue;
        const Vec3 feet = b.ctrl.state().pos;
        const float dist = length(feet - viewPos);
        if (dist < 1.4f || dist > 42.0f) continue;
        const float head = b.driving ? 1.38f : b.phys.height * 1.08f;
        float sx = 0.0f, sy = 0.0f;
        if (!projectName(view, proj, feet + Vec3(0, head, 0),
                         screenW, screenH, sx, sy))
            continue;
        wchar_t wname[24];
        int k = 0;
        for (; b.name[k] && k < 15; ++k)
            wname[k] = (wchar_t)(unsigned char)b.name[k];
        wname[k] = 0;
        const float tw = ui.measureText(wname);
        ui.textAt(sx - tw * 0.5f, sy - ui.lineHeight(), wname, col);
    }
}

bool Remotes::hitByStrike(const Melee::Strike& s, uint8_t& outId, float& damage) const {
    if (!s.live) return false;
    for (int i = 0; i < kOnlineMaxPeers; ++i) {
        const RemoteBody& b = m_body[i];
        if (!b.live || b.driving) continue;
        const Vec3 feet = b.ctrl.state().pos;
        const float dist = lengthXZ(Vec3(s.pos.x - feet.x, 0.0f, s.pos.z - feet.z));
        if (dist > b.radius + 0.08f) continue;
        const float h = s.pos.y - feet.y;
        if (h < b.phys.height * 0.22f || h > b.phys.height * 1.05f) continue;
        outId = b.id;
        damage = s.impulse * 0.75f;
        return true;
    }
    return false;
}

const RemoteBody* Remotes::findEntity(int entity) const {
    for (int i = 0; i < kOnlineMaxPeers; ++i)
        if (m_body[i].live && m_body[i].entity == entity) return &m_body[i];
    return nullptr;
}

} // namespace pm
