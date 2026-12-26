// CarExhaust.cpp - see the header.
#include "CarExhaust.h"
#include "../audio/EngineVoice.h"
#include "../render/Renderer.h"
#include "CityFleet.h"
#include "CurbCars.h"
#include "StreetFleet.h"
#include "Traffic.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>

namespace pm {

// ================================= the pipes =================================
const ExhaustKit& exhaustKit(CarKind kind, const std::string& root) {
    static std::unique_ptr<ExhaustKit> known[(int)CarKind::Count];
    std::unique_ptr<ExhaustKit>& k = known[(int)kind];
    if (k) return *k;
    k = std::make_unique<ExhaustKit>();
    const PowertrainSpec spec = carSpec(kind);
    const EngineTone tone = carTone((int)kind, spec.engine);
    k->electric = tone.plan == EnginePlan::Electric;
    k->diesel = tone.knock > 0;
    k->crackle = tone.crackle;
    switch (kind) {
    case CarKind::Hatchback: case CarKind::Cuneo: case CarKind::Comet: k->old = 1; break;
    case CarKind::SUV: case CarKind::Luft75: k->old = .8f; break;
    case CarKind::Riviera: k->old = .5f; break;
    case CarKind::BoxTruck: case CarKind::CityBus: k->old = .4f; break;
    default: break;
    }
    if (k->electric) return *k;
    std::string name = carName(kind);
    name.erase(std::remove(name.begin(), name.end(), ' '), name.end());
    FILE* f = nullptr;
    if (fopen_s(&f, (root + "/cars/pipes/" + name + ".txt").c_str(), "rb") == 0 && f) {
        char line[200];
        while (std::fgets(line, sizeof line, f)) {
            ExhaustPipe p;
            if (line[0] != '#' && std::sscanf(line, "%f %f %f %f %f %f %f", &p.at.x, &p.at.y, &p.at.z, &p.dir.x, &p.dir.y, &p.dir.z, &p.r) == 7) {
                p.dir = normalizeSafe(p.dir, Vec3(0, 0, -1));
                k->pipes.push_back(p);
            }
        }
        std::fclose(f);
    }
    if (k->pipes.empty()) {                    // nobody has looked: where such a car would have it
        const ChassisSpec c = carChassis(kind);
        k->pipes.push_back({ Vec3(-.30f * c.bodyWidth, .30f, -.5f * c.bodyLength), Vec3(0, 0, -1), .028f });
    }
    return *k;
}

// ================================= the engines ===============================
void CarExhaust::puff(const Puff& p) {
    if (m_puffs.size() < kMost) { m_puffs.push_back(p); return; }
    // Full: the one that is nearly gone makes room.
    size_t at = (size_t)(dice() * (float)m_puffs.size()) % m_puffs.size();
    for (int i = 0; i < 6; ++i) {
        const size_t k = (size_t)(dice() * (float)m_puffs.size()) % m_puffs.size();
        if (m_puffs[k].age / m_puffs[k].life > m_puffs[at].age / m_puffs[at].life) at = k;
    }
    m_puffs[at] = p;
}

void CarExhaust::feed(const ExhaustEngine& e) {
    if (lengthSq(e.pos - m_eye) > kFar * kFar) return;
    Engine& g = m_engines[e.id];
    g.now = e;
    g.fed = true;
}

void CarExhaust::bang(Engine& g, const ExhaustKit& kit) {
    const ExhaustEngine& e = g.now;
    const float force = saturate(.35f + .5f * kit.crackle + .35f * e.free) * (.7f + .5f * dice());
    const Quat q = e.rot;
    Vec3 mid(0);
    for (const ExhaustPipe& p : kit.pipes) {
        const Vec3 at = e.pos + rotate(q, Vec3(p.at.x, p.at.y - e.cg, p.at.z)), dir = rotate(q, p.dir);
        mid += at / (float)kit.pipes.size();
        if (kit.pipes.size() > 2 && dice() < .35f) continue;                         // never all of them at once
        const float len = force * (.22f + .30f * dice());
        for (int i = 0; i < 6; ++i) {                                                // blue at the lip, white, orange, and red where it ends
            const float t = (float)i / 5.0f;
            Puff f;
            f.fire = true;
            f.pos = at + dir * (.02f + len * t);
            f.vel = e.vel + dir * (2.0f + 5.0f * t);
            f.col = t < .1f ? Vec3(3.0f, 5.0f, 11.0f) : t < .5f ? Vec3(17.0f, 10.0f, 4.0f) : t < .8f ? Vec3(13.0f, 4.6f, .9f) : Vec3(6.0f, 1.3f, .2f);
            f.life = .045f + .05f * dice();
            f.from = p.r * (1.0f + 1.1f * std::sin(PI * std::min(t + .15f, 1.0f)));
            f.to = f.from * 1.35f;
            f.alpha = .95f - .35f * t;
            f.drag = 6; f.rise = 0; f.windy = 0;
            f.rnd = dice();
            puff(f);
        }
        for (int i = 0; i < 3; ++i) {
            Puff s;
            s.pos = at + dir * (.1f + .25f * dice());
            s.vel = e.vel * .7f + dir * (3.0f + 3.0f * dice());
            s.col = kit.diesel ? Vec3(.07f, .066f, .06f) : Vec3(.34f, .33f, .32f);
            s.life = .5f + .5f * dice(); s.from = p.r * 1.8f; s.to = .34f; s.alpha = .20f; s.drag = 3.2f; s.rnd = dice();
            puff(s);
        }
    }
    g.light = mid + rotate(q, Vec3(0, .12f, -.40f));
    g.flash = .09f * force + .02f;
}

void CarExhaust::run(Engine& g, float dt) {
    const ExhaustEngine& e = g.now;
    const ExhaustKit& kit = exhaustKit(e.kind, m_root);
    g.flash = std::max(g.flash - dt, 0.0f);
    if (g.fresh) { g.pops = e.pops; g.was = e.firing; g.pedal = e.throttle; g.warm = e.coolant > 60 ? 1.0f : 0.0f; g.pipe = (int)(dice() * 16); g.fresh = false; }
    if (kit.electric || kit.pipes.empty()) return;
    if (e.pops != g.pops) {
        if (e.pops > g.pops && e.pops - g.pops < 50 && !kit.diesel) bang(g, kit);
        g.pops = e.pops;
    }
    if (e.firing && !g.was) g.start = 1;                                             // it has caught: everything that lay in the pipe
    g.was = e.firing;
    if (!e.firing && !e.cranking) { g.start = 0; g.soot = 0; g.due = 0; return; }

    g.start = std::max(g.start - dt / 1.4f, 0.0f);
    g.warm = std::min(g.warm + dt / 150.0f, 1.0f);                                   // the pipe itself: until then the water stays in it
    const float pedal = saturate(e.throttle), opened = std::max(pedal - g.pedal, 0.0f);
    g.pedal += (pedal - g.pedal) * std::min(dt * 2.6f, 1.0f);                        // a turbo follows the pedal in half a second
    const float lag = kit.diesel ? opened * (1 - .7f * saturate(e.boost)) : 0;
    g.soot += (std::max(lag, kit.diesel ? (.10f + .22f * kit.old) * pedal * e.load : 0) - g.soot) * std::min(dt * (lag > g.soot ? 14.0f : lerpf(2.2f, .8f, kit.old)), 1.0f);

    const float flow = .14f + .86f * saturate(e.revs) * (.30f + .70f * pedal), speed = length(e.vel);
    const float chill = saturate((14.0f - m_air.degrees) / 18.0f), damp = saturate(m_air.rain) * saturate((22.0f - m_air.degrees) / 10.0f);
    const float cold = saturate(chill * (.75f + .5f * (1 - g.warm)) + .45f * damp + (1 - g.warm) * saturate((24.0f - m_air.degrees) / 14.0f) * .6f);
    // Behind a car on the move the same gas is spread over all the metres it has done.
    const float thin = 1.0f / (1.0f + .09f * speed);

    // One mixture: how much of it there is, and the colour of what weighs most in it.
    const float steam = .27f * cold * (1.05f - .35f * flow);
    // Asphalt is nearly as dark as soot: only what is black through and through shows over it.
    const float dense = kit.diesel ? saturate(g.soot * (1.0f + 2.4f * kit.old)) : 0;
    const float haze = ((kit.diesel ? .045f : .028f + .05f * kit.old) * (1 + 2.6f * flow * pedal) + .05f * e.free * pedal) * (1 - .92f * dense);
    const float smoke = .95f * saturate(g.soot * (1.1f + .5f * kit.old)) + (kit.old > .5f && !kit.diesel ? .30f * opened * kit.old : 0);
    const float puffed = .30f * g.start * (1 - .8f * dense);
    const float all = steam + haze + smoke + puffed;
    const Vec3 mist(.90f, .92f, .95f), blue(.56f, .60f, .67f), black(.008f, .0075f, .007f), grey(kit.diesel ? .20f : .66f, kit.diesel ? .19f : .67f, kit.diesel ? .18f : .70f);
    const Vec3 col = (mist * steam + blue * haze + (kit.diesel ? black : Vec3(.22f, .22f, .23f)) * smoke + grey * puffed) / all;

    const float away = length(e.pos - m_eye), near01 = saturate(1.15f - away / kFar);
    g.due += dt * near01 * (13.0f + 34.0f * flow + 26.0f * saturate(speed / 20.0f) + 30.0f * g.start + (26.0f + 60.0f * kit.old) * saturate(g.soot));
    const Quat q = e.rot;
    const int n = std::min((int)g.due, 12);
    g.due -= (float)(int)g.due;
    for (int i = 0; i < n; ++i) {
        const ExhaustPipe& p = kit.pipes[(size_t)g.pipe++ % kit.pipes.size()];
        const Vec3 dir = rotate(q, p.dir), side(dice() - .5f, dice() - .5f, dice() - .5f);
        const float out = (1.4f + 9.0f * flow) * (.8f + .4f * dice()), ago = dt * ((float)i + dice()) / (float)n;
        Puff s;
        s.vel = e.vel * (speed > 2 ? .55f : 1.0f) + dir * out + side * (.25f + .12f * out);
        s.pos = e.pos + rotate(q, Vec3(p.at.x, p.at.y - e.cg, p.at.z)) + dir * (p.r * .5f) - e.vel * ago + (dir * out + e.vel) * ago * .5f;
        s.col = col * (.92f + .16f * dice());
        s.dense = dense;                                                             // soot hangs, it does not melt like steam
        s.alpha = std::min(all * lerpf(thin, 1.0f, .5f * s.dense) * (.8f + .4f * dice()), .75f + .2f * s.dense);
        s.life = (.55f + .9f * cold + 1.1f * saturate(g.soot) + .5f * g.start + .25f * kit.old) * (.75f + .5f * dice());
        s.from = p.r * (1.15f + .3f * dice());
        s.to = (.26f + .34f * flow + .35f * cold + 1.0f * saturate(g.soot)) * (.8f + .4f * dice());
        s.drag = 2.6f; s.rise = .28f + .25f * (1 - chill) + .8f * saturate(g.soot); s.windy = .8f;
        s.rnd = dice();
        puff(s);
    }
}

void CarExhaust::end(float dt) {
    for (auto i = m_engines.begin(); i != m_engines.end();) {
        if (!i->second.fed) { i = m_engines.erase(i); continue; }
        i->second.fed = false;
        run(i->second, dt);
        ++i;
    }
    for (size_t i = 0; i < m_puffs.size();) {
        Puff& s = m_puffs[i];
        s.age += dt;
        if (s.age >= s.life) { s = m_puffs.back(); m_puffs.pop_back(); continue; }
        s.vel = dampV(s.vel, Vec3(0, s.rise, 0) + m_air.wind * s.windy, s.drag, dt);
        s.pos += s.vel * dt;
        ++i;
    }
}

int CarExhaust::lights(PunctualLight* out, int most) const {
    int n = 0;
    for (const auto& i : m_engines) {
        if (n >= most) break;
        if (i.second.flash <= 0) continue;
        PunctualLight l;
        l.position = i.second.light;
        l.range = 5; l.color = Vec3(1, .52f, .18f); l.intensity = 16 * i.second.flash;
        out[n++] = l;
    }
    return n;
}

// The furthest first, flames over smoke.
void CarExhaust::draw(Renderer& gfx) {
    if (m_puffs.empty()) return;
    m_order.clear();
    for (size_t i = 0; i < m_puffs.size(); ++i) m_order.push_back({ (m_puffs[i].fire ? 0 : 1e6f) + lengthSq(m_puffs[i].pos - m_eye), (int)i });
    std::sort(m_order.begin(), m_order.end(), [](const std::pair<float, int>& a, const std::pair<float, int>& b) { return a.first > b.first; });
    m_out.clear();
    for (const auto& o : m_order) {
        const Puff& s = m_puffs[(size_t)o.second];
        const float t = saturate(s.age / s.life);
        ParticleVertex p;
        p.pos = s.pos;
        p.vel = s.col;                                                               // these two kinds carry their colour there
        p.size = s.fire ? lerpf(s.from, s.to, t) : lerpf(s.from, s.to, 1 - (1 - t) * (1 - t));
        p.alpha = s.fire ? s.alpha * (1 - t * t) : s.alpha * std::pow(1 - t, 1.5f - .7f * s.dense) * std::min(1.0f, .35f + t * 9);
        p.kind = s.fire ? 13.0f : 12.0f;
        p.rnd = std::floor(t * 63.0f) + std::min(s.rnd, .999f);
        m_out.push_back(p);
    }
    gfx.drawParticles(m_out);
}

// ================================= the street ================================
static void guessRevs(ExhaustEngine& e, float speed, float accel) {
    static const float kTop[6] = { 5.5f, 10, 16, 23, 32, 60 };                       // m/s at full revs, gear by gear
    const float v = std::fabs(speed), want = saturate(.10f + .28f * std::max(accel, 0.0f)) + (v > .3f ? .006f * v : 0);
    int g = 0;
    while (g < 5 && v > kTop[g] * (.42f + .30f * saturate(want))) ++g;
    e.revs = std::max(.03f, v / kTop[g]);
    e.throttle = v < .3f && accel < .1f ? 0 : accel < -.4f ? 0 : saturate(want);
    e.load = e.throttle;
    e.boost = saturate(e.revs * 1.6f - .25f) * e.throttle;
}

void feedStreet(CarExhaust& ex, const Traffic& traffic, const CurbCars* kerb, const CityFleet* fleet) {
    // The models of the street stand on their middle; pipes are measured from the centre of mass.
    auto model = [&](ExhaustEngine& e, NyCarId id, const Vec3& road) {
        e.kind = streetFleetKind(id);
        const Vec3 o = streetFleetOrigin(id);                                        // down to the road and along to the middle
        e.cg = -o.y;
        e.pos = road - rotate(e.rot, o);
    };
    for (int i = 0; i < traffic.count(); ++i) {
        const TrafficCar& c = traffic.car(i);
        ExhaustEngine e;
        e.id = 0x10000u + c.id;
        e.rot = Quat::rotY(c.yaw) * Quat::rotX(-c.pitch);
        e.vel = c.wrecked() ? c.vel : c.forward() * c.speed;
        e.firing = !c.wrecked();
        if (c.model >= 0) {
            if (!streetFleetOn()) continue;
            model(e, (NyCarId)c.model, c.pos - Vec3(0, c.cgHeight, 0));
        } else { e.kind = c.kind; e.cg = c.cgHeight; e.pos = c.pos; }
        guessRevs(e, c.speed, c.accel);
        ex.feed(e);
    }
    if (kerb && streetFleetOn()) for (const CurbPose& p : kerb->loose()) {
        if (!p.moving) continue;
        ExhaustEngine e;
        e.id = 0x4000000u + (uint32_t)(p.place + 1) * 64u + (uint32_t)p.model;
        e.rot = Quat::rotY(p.yaw);
        e.vel = rotate(e.rot, Vec3(0, 0, 3));
        e.coolant = p.place >= 0 ? 30.0f : 85.0f;                                    // one that has stood all night
        model(e, p.model, p.pos);
        e.revs = .22f; e.throttle = .22f; e.load = .25f;
        ex.feed(e);
    }
    if (fleet) for (size_t i = 0; i < fleet->poses().size(); ++i) {
        const FleetPose& p = fleet->poses()[i];
        if (p.kind != FleetKind::Bus) continue;
        ExhaustEngine e;
        e.id = 0x8000000u + (uint32_t)i;
        e.kind = CarKind::CityBus; e.cg = 0;
        e.rot = Quat::rotY(p.yaw) * Quat::rotX(-p.pitch);
        e.pos = p.pos; e.vel = p.forward() * p.speed;
        guessRevs(e, p.speed * 1.4f, p.braking ? -1.0f : p.speed < 9 && p.speed > .2f ? 1.2f : .2f);
        ex.feed(e);
    }
}

} // namespace pm
