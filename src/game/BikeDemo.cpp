// =============================================================================
//  BikeDemo.cpp - see BikeDemo.h.
// =============================================================================
#include "BikeDemo.h"
#include <algorithm>
#include <cmath>
#include "../render/Renderer.h"
#include "../vehicle/VehicleFile.h"

namespace pm {

// ------------------------------------------------------------------ sparks ---
float BikeSparks::rnd() {
    m_seed = m_seed * 1664525u + 1013904223u;
    return (float)((m_seed >> 8) & 0xFFFFu) / 65535.0f;
}

void BikeSparks::scrape(const Vec3& at, const Vec3& vel, float power, float dt) {
    const float v = length(vel);
    if (v < 2.5f) return;
    m_owed += clampf(power * 0.12f, 90.0f, 900.0f) * saturate((v - 2.5f) / 5.0f) * dt;
    for (; m_owed >= 1.0f && m_all.size() < 700; m_owed -= 1.0f) {
        Spark s;
        s.pos = at + Vec3(rnd() - 0.5f, 0.1f * rnd(), rnd() - 0.5f) * 0.06f;
        // Thrown off along the way it slides, slower than it, and up in a fan.
        s.vel = vel * (0.35f + 0.65f * rnd()) + Vec3((rnd() - 0.5f) * 3.4f, 0.4f + 3.0f * rnd() * rnd(), (rnd() - 0.5f) * 3.4f);
        s.life = s.left = 0.18f + 0.62f * rnd() * rnd();
        m_all.push_back(s);
    }
    m_owed = std::min(m_owed, 1.0f);
}

void BikeSparks::update(float dt, float ground) {
    for (Spark& s : m_all) {
        s.left -= dt;
        s.vel.y -= 9.81f * dt;
        s.vel = s.vel * std::max(1.0f - 1.6f * dt, 0.0f);
        s.pos += s.vel * dt;
        if (s.pos.y < ground + 0.004f && s.vel.y < 0.0f) { s.pos.y = ground + 0.004f; s.vel.y *= -0.42f; }
    }
    m_all.erase(std::remove_if(m_all.begin(), m_all.end(), [](const Spark& s) { return s.left <= 0.0f; }), m_all.end());
}

void BikeSparks::draw(Renderer& gfx, const GpuMesh& box) const {
    if (m_all.empty()) return;
    gfx.setSurface(nullptr);
    // Three heats: white at birth, orange, a dull red before it is gone.
    for (int heat = 0; heat < 3; ++heat) {
        Material m;
        m.roughness = 0.9f;
        m.emissive = heat == 0 ? 42.0f : heat == 1 ? 22.0f : 7.0f;
        gfx.setMaterial(m);
        const Vec3 tint = heat == 0 ? Vec3(1.0f, 0.78f, 0.42f) : heat == 1 ? Vec3(1.0f, 0.48f, 0.13f) : Vec3(1.0f, 0.22f, 0.04f);
        for (const Spark& s : m_all) {
            const float age = 1.0f - s.left / s.life;
            if ((age < 0.35f ? 0 : age < 0.7f ? 1 : 2) != heat) continue;
            const float v = length(s.vel);
            const Vec3 f = v > 0.05f ? s.vel / v : Vec3(0, 0, 1);
            const Quat q = Quat::rotY(std::atan2(f.x, f.z)) * Quat::rotX(-std::asin(clampf(f.y, -1.0f, 1.0f)));
            const float thin = 1.0f - 0.55f * age;            // a streak as long as it flies in a hundredth
            gfx.drawStatic(box, matScale(Vec3(thin, thin, clampf(v * 0.24f, 0.25f, 3.0f))) * matFromQuatPos(q, s.pos), tint, false);
        }
    }
}

bool BikeSparks::lit(Vec3& at, float& strength) const {
    if (m_all.size() < 6) return false;
    Vec3 sum;
    float w = 0.0f;
    for (const Spark& s : m_all) { const float k = s.left / s.life; sum += s.pos * k; w += k; }
    at = sum / std::max(w, 0.001f) + Vec3(0, 0.12f, 0);
    strength = std::min(w * 0.05f, 4.0f);
    return true;
}

// -------------------------------------------------------------------- demo ---
BikeDemo::BikeDemo(const std::string& flag, const Vec3& start, float yaw) : m_yaw(yaw), m_start(start) {
    if (flag.empty()) return;
    const size_t a = flag.find(','), b = a == std::string::npos ? a : flag.find(',', a + 1);
    const std::string who = flag.substr(0, a);
    if (a != std::string::npos) m_what = flag.substr(a + 1, b == std::string::npos ? b : b - a - 1);
    if (b != std::string::npos) m_view = std::atoi(flag.c_str() + b + 1);
    for (const char* name : { "sport", "cruiser", "scooter" }) {
        if (who != "all" && who != name) continue;
        std::string err;
        const VehicleDef d = vehicleNamed(std::string("bike_") + name, err);
        auto r = std::make_unique<Ride>();
        if (!r->bike.init(d)) { std::printf("bikedemo: %s: %s\n", name, err.c_str()); continue; }
        r->model.build(d);
        r->gone.assign(d.parts.size(), 0);
        r->look.paint = BikeModel::usualPaint(d);
        m_rides.push_back(std::move(r));
    }
}
BikeDemo::~BikeDemo() { if (m_worldReady) m_world.shutdown(); }

void BikeDemo::setWorld(Vehicle::GroundHeightFn fn, void* user, const std::vector<SolidBox>* blocks) {
    if (!on()) return;
    m_height = fn;
    m_heightUser = user;
    m_blocks = blocks;
    m_way = rotate(Quat::rotY(m_yaw), Vec3(0, 0, 1));
    const Vec3 right(m_way.z, 0, -m_way.x);
    for (size_t i = 0; i < m_rides.size(); ++i) {
        Bike& b = m_rides[i]->bike;
        b.setGroundHeightFn(fn, user);
        b.setBlocks(blocks);
        Vec3 at = m_start + right * (1.35f * ((float)i - 0.5f * (float)(m_rides.size() - 1)));
        at.y = fn(user, at.x, at.z);
        b.place(at, m_yaw);
        if (m_what == "stand") continue;
        if (m_what == "ride") b.mount(true); else b.roll(at, m_yaw, m_what == "wheelie" ? 10.0f : m_what == "stoppie" ? 20.0f : m_what == "hit" ? 9.5f : 15.5f);
        if (m_what == "wheelie") b.spec.antiWheelie = false;
        if (m_what == "stoppie") b.spec.antiStoppie = b.spec.abs = false;
    }
    // What a wreck can lie on and run into: the ground, and what stands near.
    m_ground.setGroundFn(fn, user);
    for (const SolidBox& s : *blocks)
        if (s.half.x > 0.02f && s.half.z > 0.02f && std::fabs(s.center.x - m_start.x) < 130.0f + s.half.x && std::fabs(s.center.z - m_start.z) < 130.0f + s.half.z)
            m_ground.addBox(s.center, s.half);
    m_ground.build();
    m_world.init(&m_ground, 0);
    m_world.maxStepsPerFrame = 24;
    m_worldReady = true;
    if (m_what == "hit") {
        const float meet = 2.0f;                         // s: where the two come together
        m_carYaw = std::atan2(-right.x, -right.z);
        m_carVel = -right * (40.0f / 3.6f);
        m_carPos = m_rides[0]->bike.position() + m_way * (9.5f * meet + 0.2f) - m_carVel * (meet + 0.19f);
    }
}

// What the keys do, by the clock.
CarInput BikeDemo::hands(const Bike& b) const {
    CarInput in;
    const float t = m_t, v = b.speed();
    auto keep = [&](float want) { in.throttle = saturate(0.25f + 0.35f * (want - v)); };
    if (m_what == "ride") {
        // away; left and right; once round; the brakes
        if (t < 1.0f) return in;
        if (t < 3.6f) in.throttle = 0.85f; else keep(t < 8.0f ? 13.0f : 10.0f);
        if (t > 4.2f && t < 9.0f) in.steer = std::sin((t - 4.2f) * TWO_PI / 2.4f) > 0.0f ? 0.9f : -0.9f;
        else if (t >= 9.0f && t < 16.0f) in.steer = -1.0f;
        if (t > 17.0f) { in.throttle = 0.0f; in.brake = 0.85f; }
    } else if (m_what == "low" || m_what == "high") {
        const bool high = m_what == "high";
        keep(15.5f);
        in.steer = t > 0.4f ? (high ? 0.7f : 0.9f) : 0.0f;
        in.handbrake = t > 1.9f && t < (high ? 2.15f : 9.0f) ? 1.0f : 0.0f;
        if (in.handbrake > 0.0f) in.throttle = 0.0f;
    } else if (m_what == "hit") keep(9.5f);
    else if (m_what == "wheelie") {
        const float rate = -dot(b.angularVel(), rotate(b.rotation(), Vec3(1, 0, 0)));
        in.throttle = t < 4.0f ? saturate(0.55f + 3.0f * (0.42f - b.pitch()) - 1.2f * rate) : 0.0f;
        in.brake = t > 6.0f ? 0.7f : 0.0f;
    } else if (m_what == "stoppie") {
        const float rate = dot(b.angularVel(), rotate(b.rotation(), Vec3(1, 0, 0)));
        in.brake = t < 1.0f ? 0.0f : v > 3.0f ? saturate(0.78f + 1.6f * (0.35f + b.pitch()) - 0.7f * rate) : 0.25f;
    }
    return in;
}

void BikeDemo::update(float dt) {
    if (!on() || !m_worldReady || !(dt > 0.0f)) return;
    m_t += dt;
    Ride& first = *m_rides[0];
    if (m_what == "hit") {
        m_carSpin += dot(m_carVel, Vec3(std::sin(m_carYaw), 0, std::cos(m_carYaw))) / 0.31f * dt;
        const Quat q = Quat::rotY(m_carYaw);
        const Vec3 half(0.88f, 0.42f, 2.05f);
        if (m_carBody < 0) {
            m_carPos += m_carVel * dt;
            m_carVel -= first.bike.struckBy(m_carPos, q, half, m_carVel, 1300.0f) / 1300.0f;
            if (first.bike.state() == BikeState::Down) {
                RigidBody c;                              // from here the wreck feels it by itself
                c.half = half;
                c.invMass = 1.0f / 1300.0f;
                c.invI = Vec3(1.0f / 1900.0f, 1.0f / 2150.0f, 1.0f / 415.0f);
                c.x = c.xp = Vec3(m_carPos.x, m_height(m_heightUser, m_carPos.x, m_carPos.z) + 0.66f, m_carPos.z);
                c.q = c.qp = q;
                c.v = m_carVel;
                c.friction = 0.25f;
                c.kinematic = true;
                m_carBody = m_world.rigids().addBody(c);
            }
        } else {
            RigidBody& c = m_world.rigids().body(m_carBody);
            const float v = length(m_carVel);             // its driver brakes
            m_carVel = v > 0.05f ? m_carVel * std::max(v - 7.0f * dt, 0.0f) / v : Vec3();
            c.v = m_carVel;
            m_carPos = c.x;
        }
    }
    for (auto& r : m_rides) {
        Bike& b = r->bike;
        const CarInput in = r->wreck.taken() ? CarInput() : hands(b);
        b.update(dt, in);
        r->look.brake = in.brake > 0.05f || in.handbrake > 0.05f ? 1.0f : 0.0f;
        r->look.head = b.state() == BikeState::Stand ? 0.0f : 1.0f;
        if (b.state() == BikeState::Down && !r->wreck.taken()) r->wreck.take(m_world, b);
        if (b.scraping()) m_sparks.scrape(b.scrapeAt(), b.velocity(), 2500.0f, dt);
    }
    m_world.step(dt);
    for (auto& r : m_rides) {
        r->wreck.follow(dt);
        for (const BikeWreck::Scrape& s : r->wreck.scrapes()) if (s.metal) m_sparks.scrape(s.at, s.vel, s.power, dt);
        if (r->wreck.taken() && (r->up > 0.0f || r->wreck.lying() > 1.5f)) {      // somebody heaves it up: slowly, then over
            r->up += dt / 1.5f;
            r->wreck.lift(smoothstep01(r->up) * saturate(0.55f + 0.45f * r->up));
        }
        // The mirror and the lamp it came down on are gone.
        if (r->wreck.taken() && r->up <= 0.0f && std::fabs(r->bike.lean()) > 1.05f)
            for (size_t i = 0; i < r->bike.def().parts.size(); ++i) {
                const PartDef& p = r->bike.def().parts[i];
                if ((p.kind == PartKind::Mirror || p.kind == PartKind::Indicator) && p.center.x * r->bike.lean() > 0.0f) r->gone[i] = 1;
            }
    }
    const Vec3 at = first.bike.position();
    m_sparks.update(dt, m_height(m_heightUser, at.x, at.z));

    // ---- the camera ----
    const Vec3 right(m_way.z, 0, -m_way.x);
    Vec3 go(first.bike.velocity().x, 0, first.bike.velocity().z);
    if (lengthXZ(go) > 1.5f && !first.wreck.taken()) m_way = normalizeSafe(lerp(m_way, normalize(go), 1.0f - std::exp(-2.6f * dt)), m_way);
    Vec3 centre;
    for (auto& r : m_rides) centre += r->bike.position() / (float)m_rides.size();
    centre.y = m_height(m_heightUser, centre.x, centre.z) + 0.55f;
    if (m_what == "stand") {
        const float a = m_yaw + 0.55f + 0.62f * m_t, far_ = m_view == 1 ? 1.75f : 2.35f + 0.9f * (float)(m_rides.size() - 1);
        m_eye = centre + Vec3(std::sin(a) * far_, m_view == 3 ? 1.3f : 0.38f, std::cos(a) * far_);
        m_target = centre;
        return;
    }
    if (m_view == 2) {
        if (!m_looked) m_eye = centre + m_way * 24.0f - right * 6.0f + Vec3(0, 0.75f, 0);
        m_target = centre;
        m_looked = true;
        return;
    }
    const float wide = m_what == "hit" ? 1.6f : 1.0f;
    const Vec3 eye = m_view == 3 ? centre - m_way * 7.0f + Vec3(0, 7.0f, 0)
                   : m_view == 1 ? centre - m_way * 0.9f - right * 2.5f + Vec3(0, 0.15f, 0)
                   : centre - m_way * (3.7f * wide) - right * (1.9f * wide) + Vec3(0, 0.75f * wide, 0);
    m_eye = m_looked ? lerp(m_eye, eye, 1.0f - std::exp(-9.0f * dt)) : eye;
    m_eye += m_looked ? first.bike.velocity() * (dt * std::exp(-9.0f * dt)) : Vec3();
    m_eye.y = std::max(m_eye.y, m_height(m_heightUser, m_eye.x, m_eye.z) + 0.25f);
    m_target = centre;
    m_looked = true;
}

void BikeDemo::view(Vec3& eye, Vec3& target, float& fov) const {
    eye = m_eye;
    target = m_target;
    fov = (m_view == 2 ? 24.0f : 46.0f) * DEG2RAD;
}

void BikeDemo::draw(Renderer& gfx, bool shadowPass) {
    if (!on()) return;
    if (!m_box.vb) {
        SimpleMeshData d;
        MeshBuilder::buildBox(Vec3(0.0022f, 0.0022f, 0.022f), Vec3(1, 1, 1), d);
        m_box = gfx.createSimpleMesh(d.verts, d.idx);
        for (auto& r : m_rides) r->model.upload(gfx);
    }
    for (auto& r : m_rides) r->model.draw(gfx, r->bike, r->look, shadowPass, &r->gone);
    if (shadowPass) return;
    if (gfx.pass() != RenderPass::Rays) m_sparks.draw(gfx, m_box);
    if (!m_points) return;
    Material m;
    m.emissive = 2.0f;
    gfx.setMaterial(m);
    for (auto& r : m_rides) {
        const RiderPoints p = r->bike.rider();
        auto dot3 = [&](const Vec3& at, const Vec3& c) { gfx.drawStatic(m_box, matScale(Vec3(12.0f, 12.0f, 1.2f)) * matFromQuatPos(p.rot, at), c, false); };
        dot3(p.hip, Vec3(1, 0.2f, 0.2f));
        for (int i = 0; i < 2; ++i) { dot3(p.grip[i], Vec3(0.2f, 1, 0.2f)); dot3(p.peg[i], Vec3(0.2f, 0.4f, 1)); dot3(p.knee[i], Vec3(1, 1, 0.2f)); dot3(p.footDown[i], Vec3(1, 0.3f, 1)); }
    }
    gfx.setMaterial(Material());
}

void BikeDemo::lights(Renderer& gfx, float dark) const {
    for (const auto& r : m_rides) r->model.lights(gfx, r->bike, r->look, dark);
    Vec3 at;
    float k = 0.0f;
    if (!m_sparks.lit(at, k)) return;
    PunctualLight l;
    l.position = at;
    l.range = 5.0f;
    l.color = Vec3(1.0f, 0.55f, 0.20f);
    l.intensity = 0.9f * k;
    gfx.addLight(l);
}

bool BikeDemo::car(Vec3& pos, float& yaw, float& spin) const {
    if (!on() || m_what != "hit" || !m_worldReady) return false;
    pos = Vec3(m_carPos.x, m_height(m_heightUser, m_carPos.x, m_carPos.z), m_carPos.z);
    yaw = m_carYaw;
    spin = m_carSpin;
    return true;
}

} // namespace pm
