// The common tools of the stages: where a thing stands, who has come yet, the roads.
#include "CityEventsStage.h"
#include "../world/NyRelief.h"
#include "../world/Roads.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pm {

// ---- from the plan to the world ------------------------------------------------------------
namespace eventland {
float under(const Vec3& p) {
    if (!Land::street) return 0.0f;
    return p.y > kHung ? NyRelief::datum(p) : Land::street(p.x, p.z);
}
void lift(Mat4& m) {
    if (!Land::street) return;
    const Vec3 p(m.m[3][0], m.m[3][1], m.m[3][2]);
    m.m[3][1] += under(p);
    if (p.y > kHung) return;
    const float gx = Land::gradeAt(p.x, p.z, Vec3(1, 0, 0)), gz = Land::gradeAt(p.x, p.z, Vec3(0, 0, 1));
    for (int r = 0; r < 3; ++r) m.m[r][1] += gx * m.m[r][0] + gz * m.m[r][2];
}
void liftSpan(Mat4& m) {
    if (!Land::street) return;
    const Vec3 a(m.m[3][0], m.m[3][1], m.m[3][2]), b = a + Vec3(m.m[2][0], m.m[2][1], m.m[2][2]);
    const float ya = under(a), yb = under(b);
    m.m[3][1] += ya;
    m.m[2][1] += yb - ya;
}
void lift(EventSolid& s) {
    if (!Land::street) return;
    const Vec3 lo = s.centre - s.half, hi = s.centre + s.half;
    const float by = under(Vec3(s.centre.x, lo.y, s.centre.z));
    float low = by;
    if (lo.y < .3f) for (float x : { lo.x, hi.x }) for (float z : { lo.z, hi.z }) low = std::min(low, Land::street(x, z));
    s.centre.y += .5f * (by + low);
    s.half.y += .5f * (by - low);
}
void lift(EventWagon& w) {
    if (!Land::street) return;
    auto put = [](Vec3& p, float yaw, float& pitch) {
        pitch += std::atan(Land::gradeAt(p.x, p.z, Vec3(std::sin(yaw), 0, std::cos(yaw))));
        p.y += Land::street(p.x, p.z);
    };
    WagonState& s = w.state;
    s.lean -= std::atan(Land::gradeAt(s.pos.x, s.pos.z, Vec3(std::cos(s.yaw), 0, -std::sin(s.yaw))));
    put(s.pos, s.yaw, s.pitch);
    put(s.tpos, s.tyaw, s.tpitch);
}
void lift(EventPerson& p) {
    if (!Land::street) return;
    const float by = under(p.pos);
    if (p.pose == EventPose::Rope || p.pose == EventPose::Hose) {      // what they pull at or aim at has gone up by its own ground
        const Vec3 f(std::sin(p.yaw), 0, std::cos(p.yaw)), r(f.z, 0, -f.x);
        p.hold.y += under(p.pos + r * p.hold.x + f * p.hold.z + Vec3(0, p.hold.y, 0)) - by;
    }
    p.pos.y += by;
}
bool spans(EventThing w) { return w == EventThing::Rope || w == EventThing::Hose || w == EventThing::Jet || w == EventThing::ShellTrail; }
}

namespace cityevent {

void Lap::at(float s, Vec3& p, float& yaw) const {
    const float L = length(), arc = PI * r, side = 2.0f * half;
    s = s - L * std::floor(s / L);
    if (s < side) { p = Vec3(r, 0, -half + s); yaw = 0; return; }
    s -= side;
    if (s < arc) { const float a = s / r; p = Vec3(r * std::cos(a), 0, half + r * std::sin(a)); yaw = -a; return; }
    s -= arc;
    if (s < side) { p = Vec3(-r, 0, half - s); yaw = PI; return; }
    const float a = (s - side) / r;
    p = Vec3(-r * std::cos(a), 0, -half - r * std::sin(a)); yaw = PI - a;
}

void Route::at(float s, float side, Vec3& p, float& yaw) const {
    const float arc = HALF_PI * r;
    if (s < run) { p = Vec3(in * (r + run - s), 0, -half); yaw = -in * HALF_PI; }
    else if ((s -= run) < arc) { const float a = s / r; p = Vec3(in * r * (1 - std::sin(a)), 0, -half + r * (1 - std::cos(a))); yaw = std::atan2(-in * std::cos(a), std::sin(a)); }
    else if ((s -= arc) < straight()) { p = Vec3(0, 0, -half + r + s); yaw = 0; }
    else if ((s -= straight()) < arc) { const float a = s / r; p = Vec3(out * r * (1 - std::cos(a)), 0, half - r + r * std::sin(a)); yaw = std::atan2(out * std::sin(a), std::cos(a)); }
    else { s -= arc; p = Vec3(out * (r + s), 0, half); yaw = out * HALF_PI; }
    p = p + Vec3(std::cos(yaw), 0, -std::sin(yaw)) * side;
}

EventStage::EventStage(const EventPlan& p, const EventSite& s, const EventFeed& f, const EventPlayState& y, const EventGround& g, EventScene& o)
    : plan(p), site(s), feed(f), play(y), ground(g), out(o), info(cityEventInfo(p.kind)) {
    phase = p.phase(f.hour);
    const float edge[7] = { 0, p.from, p.build, p.run, p.clear, p.over, 24.0f };
    const int i = (int)phase;
    u = saturate((f.hour - edge[i]) / std::max(edge[i + 1] - edge[i], .01f));
    tau = (f.hour - p.from) * f.hourSeconds;
    t = f.seconds;
    run = (f.hour - p.run) * f.hourSeconds;
    done = y.share(info);
}

float EventStage::up(int i, int n) const {
    const float one = 1.6f / ((float)n + .6f), at = (1.0f - one) * (n > 1 ? (float)i / (float)(n - 1) : 0.0f);
    if (phase == EventPhase::Building) return smoothstep01((u - at) / one);
    if (phase == EventPhase::Clearing) return 1.0f - smoothstep01((u - (1.0f - one - at)) / one);
    return phase == EventPhase::Running ? 1.0f : 0.0f;
}
float EventStage::wave(float hz, float phase_) const { return (float)std::sin((double)TWO_PI * turns(hz, phase_)); }

Mat4 EventStage::pose(const Vec3& l, float yaw, float pitch, float roll, float scale) const {
    return nykit::pose(site.p(l.x, l.y, l.z), site.yaw + yaw, pitch, roll, scale);
}
void EventStage::thing(EventThing w, const Vec3& l, float yaw, float risen, float scale) {
    if (risen < .02f) return;
    Mat4 at = pose(l, yaw, 0, 0, scale);
    for (int k = 0; k < 3; ++k) at.m[1][k] *= risen;
    out.things.push_back({ w, at });
}
void EventStage::solid(const Vec3& l, float hx, float hy, float hz) {
    const bool turned = std::fabs(std::sin(site.yaw)) > .7f;
    out.solids.push_back({ site.p(l.x, l.y, l.z), turned ? Vec3(hz, hy, hx) : Vec3(hx, hy, hz) });
}
void EventStage::noise(CityVoiceKind k, const Vec3& l, float gain, int variant) {
    out.noise.push_back({ k, variant, site.p(l.x, l.y, l.z), gain, mix((uint32_t)plan.number * 64u + (uint32_t)out.noise.size(), (uint32_t)k) });
}
void EventStage::puff(const Vec3& world, const Vec3& vel, float size, float alpha, bool wet, float rnd) {
    if (alpha > .004f && sees(world, 170.0f)) out.puffs.push_back({ world, vel, size, alpha, wet, rnd });
}
void EventStage::plume(const Vec3& l, const Vec3& vel, float size, float grow, float alpha, int n, float life, bool wet) {
    const Vec3 at = site.p(l.x, l.y, l.z), v = site.right() * vel.x + site.fwd() * vel.z + Vec3(0, vel.y, 0);
    for (int i = 0; i < n; ++i) {
        const double c = t / life + (double)i / n;
        const uint32_t turn = (uint32_t)(int64_t)std::floor(c) * 131u + (uint32_t)i;
        const float a = (float)(c - std::floor(c)), s = a * life;
        const Vec3 way = v + Vec3(both(turn, 1), .4f * both(turn, 2), both(turn, 3)) * (.16f * length(v));
        // Slowed by the air, taken along by the wind; water falls.
        const float drag = wet ? s : (1.0f - std::exp(-.9f * s)) / .9f;
        Vec3 p = at + way * drag + feed.wind * (.45f * s * a);
        if (wet) p.y -= 4.9f * s * s;
        if (p.y < .05f) continue;
        puff(p, way * (wet ? 1.0f : std::exp(-.9f * s)), size + grow * a, alpha * std::min(1.0f, a * 8.0f) * (1.0f - a), wet, unit(turn, 4));
    }
}
void EventStage::wagon(WagonKind k, const Vec3& l, float yaw, float work_, bool flash, int look) {
    EventWagon w;
    w.kind = k; w.look = look;
    w.state.pos = site.p(l.x, l.y, l.z);
    w.state.yaw = site.yaw + yaw;
    w.state.work = work_;
    w.state.flash = flash;
    w.state.lamps = feed.hour < 6.5f || feed.hour > 18.5f;
    w.state.clock = (float)std::fmod(t, 3600.0);
    out.wagons.push_back(w);
}

// ---- people ----------------------------------------------------------------------------
float EventStage::arrive(uint32_t id) const { return secs(plan.build - plan.from) + unit(id, 501) * .7f * secs(plan.run - plan.build); }
float EventStage::leave(uint32_t id) const { return secs(plan.clear - plan.from) + unit(id, 502) * .55f * secs(plan.over - plan.clear); }

EventPerson* EventStage::who(uint32_t id, const Vec3& l, float yaw, FolkAct act, EventPose pose_) {
    const uint32_t seed = mix(plan.seed, id);
    if (tau < arrive(seed) || tau > leave(seed)) return nullptr;
    const Vec3 p = site.p(l.x, l.y, l.z);
    if (!sees(p, 95.0f)) return nullptr;
    EventPerson e;
    e.pos = p; e.yaw = site.yaw + yaw; e.act = act; e.pose = pose_;
    e.seed = seed; e.scale = .95f + .10f * unit(seed, 9);
    out.people.push_back(e);
    return &out.people.back();
}
EventPerson* EventStage::walker(uint32_t id, const Vec3& l, float yaw, float travel, float speed, FolkCarry carry) {
    const Vec3 p = site.p(l.x, l.y, l.z);
    if (!sees(p, 110.0f)) return nullptr;
    EventPerson e;
    e.pos = p; e.yaw = site.yaw + yaw; e.pose = EventPose::Walk; e.carry = carry;
    e.seed = mix(plan.seed, id); e.scale = .95f + .10f * unit(e.seed, 9);
    e.travel = travel; e.speed = speed; e.settle = 0.0f;
    out.people.push_back(e);
    return &out.people.back();
}
void EventStage::talkers(uint32_t id, const Vec3& l, float yaw) {
    // The seeds differ in the last bit only: that is how two know that they are talking.
    const uint32_t pair = mix(plan.seed, id) & ~1u;
    if (tau < arrive(pair) || tau > leave(pair)) return;
    for (int i = 0; i < 2; ++i) {
        const float s = i ? 1.0f : -1.0f;
        const Vec3 p = site.p(l.x + s * .42f * std::cos(yaw), l.y, l.z - s * .42f * std::sin(yaw));
        if (!sees(p, 95.0f)) continue;
        EventPerson e;
        e.pos = p; e.yaw = site.yaw + yaw - s * HALF_PI + s * .25f; e.act = FolkAct::Talk; e.seed = pair | (uint32_t)i;
        e.scale = .95f + .10f * unit(e.seed, 9);
        out.people.push_back(e);
    }
}
void EventStage::crowd(float share, float eyeAt, const Vec3* look, float reach_) {
    const float walk = 1.15f;
    for (const EventStander& s : site.crowd) {
        if (unit(s.seed, 3) > share || !sees(s.at, reach_)) continue;
        const float come = arrive(s.seed), go = leave(s.seed), way = lengthXZ(s.at - s.from), need = way / walk;
        if (tau < come || tau > go + (s.walks ? need + .5f : 0.0f)) continue;
        EventPerson e;
        e.seed = s.seed; e.scale = .93f + .13f * unit(s.seed, 9);
        const float in = tau - come, off = tau - go;
        if (s.walks && (in < need || off > 0)) {
            const bool back = off > 0;
            const float d = clampf(back ? off * walk : in * walk, 0, way);
            const Vec3 dir = normalizeSafe(back ? s.from - s.at : s.at - s.from, Vec3(0, 0, 1));
            e.pos = (back ? s.at : s.from) + dir * d;
            e.yaw = std::atan2(dir.x, dir.z);
            e.pose = EventPose::Walk; e.travel = d; e.speed = walk;
            e.settle = back ? 1.0f - saturate(off / .5f) : saturate((in - need + .4f) / .4f);
            e.carry = unit(s.seed, 6) < .2f ? FolkCarry::Cup : FolkCarry::Free;
            out.people.push_back(e);
            continue;
        }
        e.pos = s.at;
        const Vec3 to = look ? *look - s.at : Vec3(0, 0, 0);
        e.yaw = look ? std::atan2(to.x, to.z) : s.yaw;
        e.hold = Vec3(0, eyeAt, 6.0f);
        const float r = unit(s.seed, 7);
        if (!running()) e.act = r < .3f ? FolkAct::Phone : r < .6f ? FolkAct::Wait : r < .8f ? FolkAct::Pockets : FolkAct::Stand;
        else if (r < .20f) e.pose = EventPose::Cheer;
        else if (r < .36f) e.pose = EventPose::Wave;
        else e.act = r < .52f ? FolkAct::Clap : r < .68f ? FolkAct::Photo : r < .80f ? FolkAct::ArmsFolded : r < .92f ? FolkAct::Stand : FolkAct::Pockets;
        out.people.push_back(e);
    }
}

void EventStage::flutter(EventThing a, EventThing b, const Vec3& l, float spread, float high, int n, float speed) {
    for (int i = 0; i < n; ++i) {
        const double c = t * speed / high + (double)i / n;
        const uint32_t turn = (uint32_t)(int64_t)std::floor(c) * 97u + (uint32_t)i;
        const float f = (float)(c - std::floor(c));
        const Vec3 p = site.p(l.x + spread * both(turn, 1), l.y + high * (1.0f - f) + 1.0f, l.z + spread * both(turn, 2)) + Vec3(feed.wind.x, 0, feed.wind.z) * (.25f * f);
        if (!sees(p, 120.0f)) continue;
        const float grow = std::min(1.0f, std::min(f, 1.0f - f) * 10.0f);
        out.things.push_back({ i & 1 ? a : b, nykit::pose(p, 1.7f * (float)i + 1.3f * f, .5f * std::sin(6.0f * f), 0, std::max(grow, .02f)) });
    }
}

// ---- roads ----------------------------------------------------------------------------------
void EventStage::gates() {
    // Put across in the second half of the closing: whoever is inside drives out first.
    const float put = phase == EventPhase::Closing ? smoothstep01((u - .5f) / .35f) : phase == EventPhase::Clearing ? 1.0f - smoothstep01((u - .93f) / .07f) : phase == EventPhase::Building || phase == EventPhase::Running ? 1.0f : 0.0f;
    if (put < .02f) return;
    for (const EventGate& g : site.gates) {
        if (!sees(g.pos, 200.0f)) continue;
        const float yaw = std::atan2(g.fwd.x, g.fwd.z);
        const Vec3 r(g.fwd.z, 0, -g.fwd.x);
        const int n = std::max(2, (int)(2.0f * g.halfWidth / 3.1f));
        for (int i = 0; i < n; ++i) {
            const Vec3 p = g.pos + r * (((float)i - .5f * (float)(n - 1)) * (2.0f * g.halfWidth - .7f) / (float)n);
            Mat4 at = nykit::pose(p, yaw);
            for (int k = 0; k < 3; ++k) at.m[1][k] *= put;
            out.things.push_back({ EventThing::Barrier, at });
            if (put > .9f) out.solids.push_back({ p + Vec3(0, .55f, 0), std::fabs(r.x) > .7f ? Vec3(1.2f, .55f, .25f) : Vec3(.25f, .55f, 1.2f) });
        }
        Mat4 at = nykit::pose(g.pos - g.fwd * 1.3f, yaw + PI);
        for (int k = 0; k < 3; ++k) at.m[1][k] *= put;
        out.things.push_back({ EventThing::ClosedSign, at });
        for (float s : { -1.0f, 1.0f }) out.things.push_back({ EventThing::Cone, nykit::pose(g.pos - g.fwd * 1.8f + r * (s * (g.halfWidth - 1.2f)), 0, 0, 0, std::max(put, .05f)) });
    }
}

// ---- sites -----------------------------------------------------------------------------------
void nameSite(EventSite& s, const char* name) { std::snprintf(s.name, sizeof s.name, "%s", name); }

void closeRoads(EventSite& s, const EventGround& g) {
    const RoadNet& net = g.net();
    const NyRect& a = s.area;
    std::vector<char> shut((size_t)net.linkCount(), 0);
    std::vector<std::vector<int>> meet((size_t)net.nodeCount());
    for (int i = 0; i < net.linkCount(); ++i) { meet[(size_t)net.link(i).a].push_back(i); meet[(size_t)net.link(i).b].push_back(i); }
    auto inside = [&](const Vec3& p) { return p.x > a.x0 && p.x < a.x1 && p.z > a.z0 && p.z < a.z1; };
    for (int i = 0; i < net.linkCount(); ++i) {
        const RoadLink& l = net.link(i);
        if (l.fast()) continue;
        const Vec3 p = net.node(l.a).pos, q = net.node(l.b).pos;
        bool in = inside(p) || inside(q);
        for (float f = 0; f <= 1.0f && !in; f += .02f) in = inside(lerp(p, q, f));
        shut[(size_t)i] = in;
    }
    // Whatever is left with one way out only would fill up with cars.
    for (bool more = true; more;) {
        more = false;
        for (int n = 0; n < net.nodeCount(); ++n) {
            int open = -1, opens = 0, closed = 0;
            for (int l : meet[(size_t)n]) { if (shut[(size_t)l]) ++closed; else { ++opens; open = l; } }
            if (closed && opens == 1 && !net.link(open).fast()) { shut[(size_t)open] = 1; more = true; }
        }
    }
    s.links.clear(); s.gates.clear();
    for (int i = 0; i < net.linkCount(); ++i) {
        if (!shut[(size_t)i]) continue;
        s.links.push_back(i);
        const RoadLink& l = net.link(i);
        for (int e = 0; e < 2; ++e) {
            const int n = e ? l.b : l.a;
            bool open = false;
            for (int k : meet[(size_t)n]) open = open || !shut[(size_t)k];
            if (!open) continue;
            const Vec3 from = net.node(n).pos, dir = normalize(net.node(e ? l.a : l.b).pos - from);
            // Behind the crossing, so that people can still go over.
            s.gates.push_back({ from + dir * (l.trim[e] + 5.5f), dir, l.halfWidth() });
        }
    }
}

bool useRoad(EventSite& s, const EventGround& g, const Vec3& from, const Vec3& to, float halfWide) {
    s.at = (from + to) * .5f;
    const Vec3 d = to - from;
    s.yaw = std::atan2(d.x, d.z);
    s.length = .5f * lengthXZ(d); s.wide = halfWide;
    const Vec3 r = s.right() * halfWide;
    s.area = { std::min(from.x, to.x) - std::fabs(r.x), std::min(from.z, to.z) - std::fabs(r.z), std::max(from.x, to.x) + std::fabs(r.x), std::max(from.z, to.z) + std::fabs(r.z) };
    closeRoads(s, g);
    return !s.links.empty();
}

void lineUp(EventSite& s, const EventGround& g, float off, float step, float from, float to, uint32_t seed, int sides) {
    uint32_t rng = seed;
    for (int side = 0; side < 2; ++side) {
        if (!(sides & (1 << side))) continue;
        const float e = side ? 1.0f : -1.0f;
        for (float z = from; z <= to; z += step) {
            // Two rows; the back one between the heads of the front one.
            const int row = nykit::rnd(rng) < .3f ? 1 : 0;
            Vec3 p = s.p(e * (off + .75f * (float)row + nykit::pick(rng, -.12f, .12f)), 0, z + (float)row * .5f * step + nykit::pick(rng, -.15f, .15f) * step);
            if (!g.free(p, .30f)) continue;
            bool room = true;
            for (const EventStander& o : s.crowd) room = room && lengthXZ(o.at - p) > .6f;
            if (!room) continue;
            EventStander w;
            w.at = p; w.yaw = s.yaw - e * HALF_PI + nykit::pick(rng, -.3f, .3f); w.seed = mix(seed, (uint32_t)s.crowd.size() + 7u);
            // They came along the pavement, from whichever side is clear.
            const float far_ = nykit::pick(rng, 9.0f, 16.0f), sign = nykit::rnd(rng) < .5f ? 1.0f : -1.0f;
            for (float d : { sign, -sign }) {
                const Vec3 q = p + s.fwd() * (d * far_);
                if (g.line(q, p, .26f)) { w.from = q; w.walks = true; break; }
            }
            if (!w.walks) w.from = p;
            s.crowd.push_back(w);
        }
    }
}

bool street(EventSite& s, const EventGround& g, const Vec3& from, const Vec3& to, float line, const char* name, float need) {
    const Vec3 d = normalize(to - from);
    if (!useRoad(s, g, from + d * 16.0f, to - d * 16.0f, line)) return false;
    nameSite(s, name);
    for (float z = -need; z <= need; z += 3) if (std::fabs(z) < s.length) for (float x : { -3.0f, 0.0f, 3.0f }) if (!g.free(s.p(x, 0, z), .4f)) return false;
    return s.length > need - 3;
}
bool clearing(EventSite& s, const EventGround& g, const Vec3& at, float yaw, float hx, float hz) {
    s.at = at; s.yaw = yaw; s.wide = hx; s.length = hz;
    const Vec3 a = s.right() * hx, b = s.fwd() * hz;
    const float x = std::fabs(a.x) + std::fabs(b.x), z = std::fabs(a.z) + std::fabs(b.z);
    s.area = { at.x - x, at.z - z, at.x + x, at.z + z };
    const int nx = std::max(1, (int)std::ceil(hx / .8f)), nz = std::max(1, (int)std::ceil(hz / .8f));
    for (int i = -nx; i <= nx; ++i) for (int k = -nz; k <= nz; ++k) if (!g.free(s.p(hx * (float)i / (float)nx, 0, hz * (float)k / (float)nz), .4f)) return false;
    return true;
}

const KindWork& work(CityEventKind k) {
#define PM_EVENT(name) { prepare##name, stage##name }
    static const KindWork all[kCityEventKinds] = { PM_EVENT(Parade), PM_EVENT(StreetFair), PM_EVENT(FilmShoot), PM_EVENT(WaterMain), PM_EVENT(SteamPipe), PM_EVENT(HouseFire), PM_EVENT(CraneLift), PM_EVENT(Marathon),
        PM_EVENT(Protest), PM_EVENT(FarmersMarket), PM_EVENT(Fireworks), PM_EVENT(BallGame), PM_EVENT(Wedding), PM_EVENT(PowerCut), PM_EVENT(FirstSnow), PM_EVENT(FairNight) };
#undef PM_EVENT
    return all[(int)k];
}
}

// ---- the town ------------------------------------------------------------------------------------
void EventGround::post(const Vec3& p, float r) {
    if (p.y > 3.0f || p.y < -1.0f) return;
    m_posts[hash((int)std::floor(p.x / kCell), (int)std::floor(p.z / kCell))].push_back({ p.x, p.z, r });
}
void EventGround::init(const NewYork& city, const RoadNet& net, const StandTops& tops, const NyDetail* detail) {
    m_city = &city; m_net = &net; m_tops = &tops;
    m_posts.assign(4096, {});
    for (const NyBlock* b : city.allBlocks()) {
        for (const NyTree& t : b->trees) post(t.pos, .35f);
        for (const CityFixture& f : b->fixtures) post(f.base, .35f);
    }
    if (detail) for (const NyTree& t : detail->trees) post(t.pos, .35f);
}
float EventGround::floor(float x, float z, float y) const {
    float top;
    const bool on = m_tops->below(x, z, y + StandTops::kStep, top);
    const bool ground = !m_tops->noGround(x, z, y);
    if (!on && !ground) return -1e9f;
    return on && ground ? std::max(top, 0.0f) : on ? top : 0.0f;
}
bool EventGround::free(const Vec3& p, float r) const {
    for (int i = 0; i <= 8; ++i) {
        const float a = TWO_PI * (float)i / 8, x = p.x + (i ? r * std::sin(a) : 0), z = p.z + (i ? r * std::cos(a) : 0);
        if (std::fabs(floor(x, z, p.y) - p.y) > .12f) return false;
        for (float y : { .5f, 1.1f, 1.7f }) if (m_tops->wallBetween(p.x, p.z, x, z, p.y + y)) return false;
    }
    return noPost(p, r) && m_city->decks().ceiling(p.x, p.z, p.y) > p.y + 2.2f;
}
bool EventGround::noPost(const Vec3& p, float r) const {
    const int cx = (int)std::floor(p.x / kCell), cz = (int)std::floor(p.z / kCell);
    for (int dx = -1; dx <= 1; ++dx) for (int dz = -1; dz <= 1; ++dz)
        for (const Post& q : m_posts[hash(cx + dx, cz + dz)]) if (sq(q.x - p.x) + sq(q.z - p.z) < sq(q.r + r)) return false;
    return true;
}
bool EventGround::line(const Vec3& a, const Vec3& b, float r) const {
    const int n = std::max(1, (int)std::ceil(length(b - a) / .3f));
    for (int i = 0; i <= n; ++i) if (!free(lerp(a, b, (float)i / (float)n), r)) return false;
    return true;
}
bool EventGround::settle(Vec3& p, float r, float within) const {
    for (float d = 0; d <= within; d += .4f) {
        const int n = d > 0 ? 6 + (int)(d * 3) : 1;
        for (int i = 0; i < n; ++i) {
            const Vec3 q = p + Vec3(d * std::sin(TWO_PI * (float)i / (float)n), 0, d * std::cos(TWO_PI * (float)i / (float)n));
            if (free(q, r)) { p = q; return true; }
        }
    }
    return false;
}

} // namespace pm
