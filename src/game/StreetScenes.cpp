// Which scenes are awake, and how their people get about: on their own feet, round each
// other and round the player, and away when it is over or somebody shoots.
#include "StreetScenesStage.h"
#include <algorithm>
#include <cmath>

namespace pm {
using namespace streetscene;
namespace {
constexpr float kArm = 0.52f;                       // nobody walks nearer to anybody
Vec3 heading(float yaw) { return Vec3(std::sin(yaw), 0, std::cos(yaw)); }
size_t cellOf(int x, int z) { return ((uint32_t)x * 73856093u ^ (uint32_t)z * 19349663u) & 1023u; }
int cellAt(float v) { return (int)std::floor(v / 64.0f); }

// The floor of somebody at `pos`: level, or the hill, as far over it as he is.
struct SiteFloor : FolkFeet::Floor {
    float y, over;
    bool  hill;
    SiteFloor(const SceneSite& s, const Vec3& pos) : y(pos.y), over(s.hill ? s.local(pos).y : 0.0f), hill(s.hill) {}
    float under(float x, float z, float) const override { return hill ? Land::streetAt(x, z) + over : y; }
};

// Does the straight way from a to b (site axes) cross what the scene stands on?
bool crosses(const SceneShow& w, const Vec3& a, const Vec3& b, float room) {
    for (const SceneShow::Box& q : w.boxes) {
        const float x0 = q.x - q.hx - room, x1 = q.x + q.hx + room, z0 = q.z - q.hz - room, z1 = q.z + q.hz + room;
        float from = 0.0f, to = 1.0f;
        const float dx = b.x - a.x, dz = b.z - a.z;
        auto cut = [&](float p, float d, float lo, float hi) {
            if (std::fabs(d) < 1e-5f) { if (p < lo || p > hi) to = -1.0f; return; }
            float u = (lo - p) / d, v = (hi - p) / d;
            if (u > v) std::swap(u, v);
            from = std::max(from, u); to = std::min(to, v);
        };
        cut(a.x, dx, x0, x1); cut(a.z, dz, z0, z1);
        // Whoever stands close to it already may walk off.
        if (from < to && to > 0.02f && from < 0.98f && !(from <= 0.0f && to < 0.12f)) return true;
    }
    return false;
}
bool insideBox(const SceneShow& w, float x, float z, float room) {
    for (const SceneShow::Box& q : w.boxes) if (std::fabs(x - q.x) < q.hx + room && std::fabs(z - q.z) < q.hz + room) return true;
    return false;
}
}

bool StreetScenes::looked(const SceneFeed& f, const Vec3& p) const {
    const Vec3 d = p + Vec3(0, 1.0f, 0) - f.eye;
    const float away = length(d);
    if (away > farOff) return false;
    return away < 2.5f || dot(d, f.fwd) > away * f.cosView - 1.2f;
}

int StreetScenes::people() const {
    int n = 0;
    for (const auto& w : m_shows) { n += (int)w->gone.size(); for (const SceneActor& a : w->cast) n += a.here; }
    return n;
}

const SceneOffer* StreetScenes::offerAt(const Vec3& p) const {
    const SceneOffer* best = nullptr;
    float near_ = 1e9f;
    for (const SceneOffer& o : m_offers) { const float d = lengthXZ(o.pos - p); if (d < o.radius && d < near_) { near_ = d; best = &o; } }
    return best;
}

SceneGive StreetScenes::use(int id) {
    for (const Give& g : m_gives) if (g.id == id) {
        for (auto& w : m_shows) if (w->site == id / 8) w->used[id % 8] = 0.0f;
        const SceneGive out = g.give;
        // Once: the next frame says what is on offer then.
        m_gives.erase(std::remove_if(m_gives.begin(), m_gives.end(), [&](const Give& o) { return o.id == id; }), m_gives.end());
        m_offers.erase(std::remove_if(m_offers.begin(), m_offers.end(), [&](const SceneOffer& o) { return o.id == id; }), m_offers.end());
        return out;
    }
    return {};
}

// ---- who is awake ------------------------------------------------------------------
std::unique_ptr<SceneShow> StreetScenes::open(int site, SceneKind k, const SceneFeed& f, float warm) {
    auto w = std::make_unique<SceneShow>();
    w->site = site; w->kind = k;
    w->seed = mix(mix(m_sites[(size_t)site].seed, (uint32_t)k), (uint32_t)(f.day * 11 + (int)(f.hour / 2.5f)));
    // Played ahead unseen, so that the queue is a queue and the portrait half drawn.
    SceneFeed quiet = f;
    quiet.afoot = false; quiet.alarm = 0.0f;
    for (float t = 0; t < warm; t += 0.125f) play(*w, quiet, 0.125f, true);
    const SceneSite& s = m_sites[(size_t)site];
    for (std::vector<SceneActor>* all : { &w->cast, &w->gone }) for (SceneActor& a : *all) if (a.here) {
        a.feet.place(a.pos, a.yaw, a.scale, a.seed);
        a.settle = lengthXZ(s.p(a.to.x, a.to.y, a.to.z) - a.pos) < 0.05f || a.stuck_ ? 1.0f : 0.0f;
        a.posed = a.pose;
    }
    return w;
}

SceneShow* StreetScenes::force(int site, SceneKind k, const SceneFeed& f, float warm) {
    m_shows.erase(std::remove_if(m_shows.begin(), m_shows.end(), [&](const auto& w) { return w->site == site; }), m_shows.end());
    m_shows.push_back(open(site, k, f, warm));
    return m_shows.back().get();
}

void StreetScenes::think(const SceneFeed& f) {
    m_rest.erase(std::remove_if(m_rest.begin(), m_rest.end(), [&](const Rest& r) { return r.until < f.seconds; }), m_rest.end());
    const int day = ((f.day % 365) + 365) % 365;
    // Any of it, as far as `out` to either side.
    auto sees = [&](const SceneSite& s, float out) { for (float x = -out; x <= out + .01f; x += .5f * out) if (looked(f, s.p(x, 0, 1))) return true; return false; };
    auto taken = [&](const SceneSite& s) { for (const SceneKeep& k : f.taken) if (lengthXZ(k.at - s.at) < k.radius + s.half) return true; return false; };
    for (auto& w : m_shows) {
        const SceneInfo& i = sceneInfo(w->kind);
        const bool on = i.from <= i.to ? f.hour >= i.from && f.hour < i.to : f.hour >= i.from || f.hour < i.to;
        const bool sky = i.sky == SceneSky::Any || (i.sky == SceneSky::Dry ? f.rain < 0.25f : f.rain > 0.08f);
        const bool year = i.yearFrom <= i.yearTo ? day >= i.yearFrom && day <= i.yearTo : day >= i.yearFrom || day <= i.yearTo;
        if ((!on || !sky || !year || taken(m_sites[(size_t)w->site])) && w->over <= 0.0f) w->over = 1e-3f;
    }
    // Out of reach, or played out and nobody looks at what is left of it.
    m_shows.erase(std::remove_if(m_shows.begin(), m_shows.end(), [&](const std::unique_ptr<SceneShow>& w) {
        const SceneSite& s = m_sites[(size_t)w->site];
        const float away = lengthXZ(s.at - f.eye);
        if (away > reach + 12.0f) return true;
        if (w->over < 3.0f) return false;
        if (away < farOff && sees(s, s.half)) return false;
        for (const SceneActor& a : w->gone) if (looked(f, a.pos)) return false;
        for (const SceneActor& a : w->cast) if (a.here && looked(f, a.pos)) return false;
        m_rest.push_back({ w->site, f.seconds + (w->panic > 0.0f ? 150.0 : 25.0) });
        return true;
    }), m_shows.end());

    std::vector<std::pair<float, int>> near_;
    const int cx = cellAt(f.eye.x), cz = cellAt(f.eye.z), n = 1 + (int)(reach / 64.0f);
    for (int x = cx - n; x <= cx + n; ++x) for (int z = cz - n; z <= cz + n; ++z)
        for (int i : m_cells[cellOf(x, z)]) {
            const SceneSite& s = m_sites[(size_t)i];
            if (cellAt(s.at.x) != x || cellAt(s.at.z) != z) continue;
            const float away = lengthXZ(s.at - f.eye);
            if (away > reach) continue;
            bool busy = false;
            for (const auto& w : m_shows) busy |= w->site == i;
            for (const Rest& r : m_rest) busy |= r.site == i;
            if (busy || taken(s)) continue;
            if (!m_fresh && sees(s, s.half + 5.5f)) continue;
            near_.push_back({ away, i });
        }
    std::sort(near_.begin(), near_.end());
    int opened = 0;
    for (const auto& c : near_) {
        if ((int)m_shows.size() >= most) break;
        if (!m_fresh && opened >= 1) break;                       // one at a time: playing it ahead takes a moment
        const SceneSite& s = m_sites[(size_t)c.second];
        // The first of today's choice that is not to be seen round the corner already.
        for (SceneKind k : billFor(s, f.day, f.hour, f.rain)) {
            bool twice = false;
            for (const auto& w : m_shows) twice |= w->kind == k && lengthXZ(m_sites[(size_t)w->site].at - s.at) < 110.0f;
            if (twice) continue;
            m_shows.push_back(open(c.second, k, f, 24.0f + 14.0f * unit(s.seed, 9)));
            ++opened;
            break;
        }
    }
    m_fresh = false;
}

// ---- getting about --------------------------------------------------------------------
void StreetScenes::move(SceneShow& w, const SceneSite& s, SceneActor& a, const SceneFeed& f, float dt, bool warming) {
    const Vec3 goal = s.p(a.to.x, a.to.y, a.to.z);
    const float face = wrapPi(s.yaw + a.face);
    a.startle = std::max(0.0f, a.startle - dt);
    // On a board or a cradle one is carried; but one has to have got there on foot.
    if (a.stuck_ && !a.aboard) a.aboard = warming || lengthXZ(goal - a.pos) < 0.30f || std::fabs(a.to.y - s.local(a.pos).y) > 0.5f;
    if (!a.stuck_) a.aboard = false;
    if (a.aboard) {
        const Vec3 was = a.pos, d = goal - was;
        const float l = length(d), most_ = warming ? 1e9f : 3.5f * dt;
        a.pos = l > most_ ? was + d * (most_ / l) : goal; a.yaw = face; a.settle = 1.0f;
        a.vel = dt > 1e-5f ? (a.pos - was) * (1.0f / dt) : Vec3();
        a.posed = a.pose;
        a.speed = lengthXZ(a.vel); a.runs = 0.0f; a.off = true;   // the feet are put under them anew when they get off
        return;
    }
    // Out of a runner's way: at once and sideways, not round on the heel first.
    const bool hops = f.afoot && !warming && a.startle > 0.6f && lengthXZ(a.dodge) > 0.05f;
    Vec3 to = hops ? Vec3(a.aside.x, goal.y, a.aside.z) : goal + a.dodge;
    if (warming) {
        const Vec3 d = to - a.pos;
        const float l = length(d), go = a.hurry * dt;
        a.pos = l <= go ? to : a.pos + d * (go / l);
        a.yaw = l <= go || a.strafe ? face : std::atan2(d.x, d.z);
        a.settle = l <= go ? 1.0f : 0.0f;
        return;
    }
    // Round what the scene stands on: out to the way past, along it, and in again.
    const Vec3 here = s.local(a.pos), there = s.local(to);
    Vec3 next = there;
    const float room = insideBox(w, here.x, here.z, 0.22f) || insideBox(w, there.x, there.z, 0.22f) ? 0.05f : 0.22f;
    if (crosses(w, here, there, room)) {
        const Vec3 out(there.x, 0, s.lane);
        next = crosses(w, here, out, room) && std::fabs(here.z - s.lane) > 0.25f ? Vec3(here.x + 0.3f * signf(there.x - here.x), 0, s.lane) : out;
        if (std::fabs(here.z - s.lane) < 0.3f && std::fabs(here.x - there.x) < 0.3f) next = there;      // right before it: nothing better to be had
    }
    Vec3 d = s.p(next.x, a.pos.y - s.at.y, next.z) - a.pos;
    d.y = 0;
    const float all = lengthXZ(to - a.pos), l = lengthXZ(d);
    const bool runs = a.hurry > 2.3f;
    float want = all < 0.02f ? 0.0f : std::min(hops ? std::max(a.hurry, 2.0f) : a.hurry, std::sqrt(2.0f * (runs ? 3.0f : 1.6f) * all) + 0.03f);
    Vec3 dir = l > 1e-4f ? d * (1.0f / l) : heading(a.yaw);
    // Others in the way: a step aside to where there is more room; no nearer than an arm.
    const Vec3 side(dir.z, 0, -dir.x);
    float push = 0.0f, brake = 1.0f;
    auto meet = [&](const Vec3& o, float wide, bool stands) {
        const Vec3 e = o - a.pos;
        const float ahead = dot(e, dir), off = dot(e, side);
        if (ahead < 0.0f || ahead > 1.5f || ahead > all + 0.25f || std::fabs(off) > wide) return;
        const float way = std::fabs(off) > 0.03f ? -signf(off) : (a.seed & 1u ? 1.0f : -1.0f);
        push += way * (wide - std::fabs(off)) * (1.6f - ahead);
        if (!stands && ahead < 0.6f) brake = std::min(brake, 0.5f);
    };
    if (all > 0.35f) {
        for (const std::vector<SceneActor>* v : { &w.cast, &w.gone }) for (const SceneActor& o : *v) if (&o != &a && o.here && !o.stuck_) meet(o.pos, 0.58f, o.speed < 0.1f);
        if (f.afoot) meet(f.player, 0.75f, true);
    }
    if (std::fabs(push) > 1e-3f) dir = normalizeSafe(dir + side * clampf(push, -1.3f, 1.3f), dir);
    const float toFace = all > 0.45f && !a.strafe && !hops ? std::atan2(dir.x, dir.z) : face;
    const float off = std::fabs(wrapPi(toFace - a.yaw));
    if (!a.strafe && !hops && all > 0.45f) want *= saturate(1.4f - off * 0.75f);
    want *= brake;
    a.speed += clampf(want - a.speed, -4.5f * dt, (runs || hops ? 5.0f : 2.0f) * dt);
    a.speed = std::max(a.speed, 0.0f);
    Vec3 go = dir * std::min(a.speed * dt, std::max(l, 0.0f));
    // No nearer to anybody than they are, if that is near; and never into a box.
    auto bar = [&](const Vec3& o, float r) {
        const Vec3 e = a.pos - o, m = e + go;
        if (lengthXZ(m) >= r || lengthXZ(m) >= lengthXZ(e)) return;
        const Vec3 u = normalizeSafe(Vec3(e.x, 0, e.z), side);
        go = go - u * std::min(0.0f, dot(go, u));
    };
    if (a.stuckFor < 2.5f) for (const std::vector<SceneActor>* v : { &w.cast, &w.gone }) for (const SceneActor& o : *v) if (&o != &a && o.here && !o.stuck_ && o.speed < a.speed + 0.01f) bar(o.pos, std::min(kArm - 0.08f, 0.9f * lengthXZ(o.pos - to)));
    if (f.afoot) bar(f.player, 0.50f);
    const Vec3 after = s.local(a.pos + go);
    if (insideBox(w, after.x, after.z, 0.12f) && !insideBox(w, here.x, here.z, 0.12f) && !insideBox(w, there.x, there.z, 0.12f)) go = Vec3();
    // Pushed about, but not off the kerb nor into the wall.
    if (after.z < 0.22f && after.z < here.z && there.z >= 0.2f) go = Vec3();
    a.stuckFor = all > 0.3f && lengthXZ(go) < 0.25f * a.hurry * dt ? a.stuckFor + dt : std::max(0.0f, a.stuckFor - 2.0f * dt);
    a.vel = dt > 1e-5f ? go * (1.0f / dt) : Vec3();
    const float over = s.hill ? s.local(a.pos).y : 0.0f;
    a.pos = a.pos + go;
    if (s.hill) a.pos.y = Land::streetAt(a.pos.x, a.pos.z) + moveTowards(over, a.to.y, 1.2f * dt);      // relief: his own ground, not the line to where he goes
    else a.pos.y = moveTowards(a.pos.y, to.y, 1.2f * dt);
    const float turn = (runs ? 6.0f : 3.4f) * dt;
    a.yaw = wrapPi(a.yaw + clampf(wrapPi(toFace - a.yaw) * std::min(1.0f, 9.0f * dt), -turn, turn));

    const bool running = lengthXZ(a.vel) > 2.0f;
    if (a.runs >= 1.0f && !running) a.off = true;
    a.runs = moveTowards(a.runs, running ? 1.0f : 0.0f, dt / 0.22f);
    if (a.runs > 0.0f) sceneRun(a, lengthXZ(go));
    if (a.runs < 1.0f) {
        if (a.off) { a.feet.place(a.pos, a.yaw, a.scale, a.seed); a.off = false; }
        const SiteFloor floor(s, a.pos);
        a.feet.step(dt, a.pos, a.yaw, a.vel, floor);
    }
    const bool still = lengthXZ(to - a.pos) < 0.06f && std::fabs(wrapPi(face - a.yaw)) < 0.16f;
    if (a.pose != a.posed) {                                      // out of one pose by way of standing, into the next
        a.settle = std::max(0.0f, a.settle - dt / 0.22f);
        if (a.settle <= 0.0f) a.posed = a.pose;
    } else if (still && (a.feet.still() || a.settle > 0.0f)) a.settle = std::min(1.0f, a.settle + dt / 0.35f);
    else a.settle = std::max(0.0f, a.settle - dt / 0.20f);
}

// A shot near by. Most run, away from it and down the pavement; a few cannot move.
void StreetScenes::flee(SceneShow& w, const SceneSite& s, const SceneFeed& f) {
    if (w.panic > 0.0f) return;
    w.panic = 1e-3f;
    if (w.over <= 0.0f) w.over = 1e-3f;
    const int side = s.local(f.danger).x > 0.0f ? -1 : 1;
    SceneStage st(*this, w, f, 0.0f, false);
    for (int i = 0; i < (int)w.cast.size(); ++i) {
        SceneActor& a = w.cast[(size_t)i];
        if (!a.here) continue;
        a.stuck_ = false;
        const float over = s.local(a.pos).y;
        if (over > 1.0f) continue;                                // up on a cradle there is nowhere to go
        a.pos.y -= over;
        const uint32_t seed = a.seed;
        SceneCue c = st.leave(i, side);
        c.a.clock = unit(seed, 71) < 0.18f ? 5.0f + 4.0f * unit(seed, 72) : 0.15f + 0.55f * unit(seed, 73);
        c.pose(unit(seed, 71) < 0.18f ? ScenePose::Cower : ScenePose::Duck).hurry(3.6f + 1.2f * unit(seed, 74));
        c.a.step = 1;
    }
    for (SceneActor& a : w.gone) if (a.step != 1) { a.step = 1; a.clock = 0.2f; a.hurry = 4.0f; a.pose = ScenePose::Duck; a.to.x = side > 0 ? s.right : -s.left; }
}

void StreetScenes::play(SceneShow& w, const SceneFeed& f, float dt, bool warming) {
    const SceneSite& s = m_sites[(size_t)w.site];
    SceneStage st(*this, w, f, dt, warming);
    w.boxes.clear();
    direction(w.kind)(st);
    if (w.over > 0.0f) {
        const float was = w.over;
        w.over += dt;
        if (w.panic > 0.0f) w.panic += dt;
        else for (int i = 0; i < (int)w.cast.size(); ++i) { const float at = 0.3f + 0.7f * (float)i; if (w.cast[(size_t)i].here && was >= at && s.local(w.cast[(size_t)i].pos).y < 1.0f) st.leave(i); }
    }
    for (SceneActor& a : w.cast) if (a.here) {
        // Whoever comes running is given room.
        if (f.afoot && !warming && !a.stuck_ && w.panic <= 0.0f) {
            const Vec3 e = a.pos - f.player;
            const float away = lengthXZ(e), fast = lengthXZ(f.playerVel);
            const Vec3 v = fast > 0.1f ? f.playerVel * (1.0f / fast) : Vec3();
            const float ahead = dot(e, v), miss = dot(e, Vec3(v.z, 0, -v.x));
            if (fast > 2.6f && ahead > 0.0f && ahead < fast * 0.9f && std::fabs(miss) < 0.75f && a.startle < 0.6f) {
                // Not into the wall and not off the kerb: whichever way there is ground. Whoever stands
                // close on that side goes along, and the next one too: in a queue there is no room else.
                const Vec3 r(v.z, 0, -v.x);
                SceneActor* row[4];
                int many = 0;
                Vec3 step;
                auto room = [&](float way, bool alone) {
                    step = r * (way * (0.85f - way * miss));
                    many = 0;
                    row[many++] = &a;
                    const float far_ = lengthXZ(step);
                    for (int n = 0; n < many; ++n) {
                        const Vec3 q = s.local(row[n]->pos + step);
                        if (q.z < 0.3f || q.z > s.lane + 0.5f || insideBox(w, q.x, q.z, 0.25f)) return false;
                        if (alone || many == 4) continue;
                        SceneActor* next = nullptr;
                        float near_ = 0.75f + (n ? 0.0f : far_);
                        for (SceneActor& o : w.cast) {
                            if (!o.here || o.stuck_ || &o == row[n]) continue;
                            const Vec3 b = o.pos - row[n]->pos;
                            const float on = dot(b, r) * way;
                            if (on > 0.05f && on < near_ && std::fabs(dot(b, v)) < 0.55f) { near_ = on; next = &o; }
                        }
                        if (next) row[many++] = next;
                    }
                    return true;
                };
                const float way = miss >= 0.0f ? 1.0f : -1.0f;
                if (!room(way, false) && !room(-way, false) && !room(way, true)) room(-way, true);
                for (int n = 0; n < many; ++n)
                    if (!n || dot(row[n]->dodge, step) < dot(step, step)) { row[n]->dodge = step; row[n]->aside = row[n]->pos + step; row[n]->startle = 1.5f; }
            } else if (away < 0.62f && a.startle <= 0.0f) a.dodge = normalizeSafe(Vec3(e.x, 0, e.z), heading(a.yaw)) * (0.70f - away);
            else if (a.startle <= 0.0f && away > 1.1f) a.dodge = dampV(a.dodge, Vec3(), 3.0f, dt);
            if (a.startle > 0.5f && !scenePoseMoves(a.pose) && !folkSits(a.act) && !scenePoseLow(a.pose)) { a.pose = ScenePose::Startle; a.aim = s.local(f.player) + Vec3(0, 1.4f, 0); }
        }
        move(w, s, a, f, dt, warming);
    }
    for (SceneActor& a : w.gone) {
        if (a.step == 1) {                                        // the shot: down first, then off
            a.clock -= dt;
            if (a.clock > 0.0f) { const Vec3 keep = a.to; a.to = s.local(a.pos); a.to.y = 0; move(w, s, a, f, dt, warming); a.to = keep; continue; }
            a.pose = ScenePose::Act;
        }
        const bool end = lengthXZ(s.p(a.to.x, 0, a.to.z) - a.pos) < 0.5f;
        if (end && a.step != 1) { a.pose = ScenePose::Act; a.act = FolkAct::Phone; }
        if (end && a.step == 1) a.pose = ScenePose::Cower;
        move(w, s, a, f, dt, warming);
        a.value += dt;
    }
    w.gone.erase(std::remove_if(w.gone.begin(), w.gone.end(), [&](const SceneActor& a) { return a.value > 1.0f && (warming || !looked(f, a.pos)); }), w.gone.end());
    w.t += dt;
    for (float& u : w.used) u += dt;
}

void StreetScenes::update(const SceneFeed& f, float dt) {
    dt = clampf(dt, 0.0f, 0.1f);
    float later = std::fabs(f.hour - m_hourWas);
    later = std::min(later, 24.0f - later);
    if (length(f.eye - m_eyeWas) > 30.0f || (m_hourWas >= 0.0f && later > 0.5f)) { m_fresh = true; m_shows.clear(); m_rest.clear(); }
    m_eyeWas = f.eye; m_hourWas = f.hour;
    m_think -= dt;
    if (m_fresh || m_think <= 0.0f) { m_think = 0.3f; think(f); }

    m_things.clear(); m_solids.clear(); m_puffs.clear(); m_lights.clear(); m_noise.clear(); m_words.clear(); m_keeps.clear(); m_offers.clear(); m_gives.clear();
    for (auto& w : m_shows) {
        const SceneSite& s = m_sites[(size_t)w->site];
        if (f.alarm > 0.0f && length(f.danger - s.p(0, 1, 1)) < 10.0f + 55.0f * f.alarm) flee(*w, s, f);
        play(*w, f, dt, false);
        const bool turned = std::fabs(std::sin(s.yaw)) > 0.5f;
        for (const SceneShow::Box& b : w->boxes) {
            m_solids.push_back({ s.p(b.x, 0.5f * b.high, b.z), turned ? Vec3(b.hz, 0.5f * b.high, b.hx) : Vec3(b.hx, 0.5f * b.high, b.hz) });
            if (s.hill) { const float down = 0.05f * std::max(b.hx, b.hz); m_solids.back().centre.y -= down; m_solids.back().half.y += down; }      // to the ground at its lower end
            const int n = std::max(1, (int)std::ceil(b.hx / std::max(b.hz, 0.35f)));
            for (int i = 0; i < n; ++i) m_keeps.push_back({ s.p(b.x + b.hx * ((2.0f * (float)i + 1.0f) / (float)n - 1.0f), 0, b.z), 0.35f + std::max(b.hz, b.hx / (float)n) });
        }
        for (const SceneActor& a : w->cast) if (a.here && s.local(a.pos).y < 1.0f) m_keeps.push_back({ a.pos, 0.65f });
        for (const SceneActor& a : w->gone) m_keeps.push_back({ a.pos, 0.45f });
    }
}

// ---- what a direction asks for -----------------------------------------------------------
SceneStage::SceneStage(StreetScenes& c, SceneShow& s, const SceneFeed& f, float dt_, bool warm)
    : town(c), w(s), site(c.m_sites[(size_t)s.site]), feed(f), dt(dt_), warming(warm), t(s.t), half(site.half), deep(site.deep), lane(site.lane), tall(site.high) {}

SceneCue SceneStage::man(int i, float x, float z, float face_) {
    static SceneActor nobody;
    if (i >= (int)w.cast.size()) {
        // Never been here: they stand in their place.
        const size_t from = w.cast.size();
        w.cast.resize((size_t)i + 1);
        for (size_t k = from; k <= (size_t)i; ++k) {
            SceneActor& a = w.cast[k];
            a.seed = mix(w.seed, 1000u + (uint32_t)k);
            a.scale = 0.93f + 0.13f * unit(a.seed, 5);
            a.here = k == (size_t)i && w.over <= 0.0f;
            if (k < (size_t)i) a.step = -1;                       // skipped over: somebody else will ask for them
        }
        SceneActor& a = w.cast[(size_t)i];
        a.pos = site.p(x, 0, z); a.yaw = wrapPi(site.yaw + face_);
        // Later than the others, and he is looking: this one has to come from somewhere.
        if (a.here && !warming && town.looked(feed, a.pos)) { a.here = false; enter(i); }
    }
    SceneActor* a = &w.cast[(size_t)i];
    if (!a->here && a->step == -1 && w.over <= 0.0f) { a->here = true; a->step = 0; a->pos = site.p(x, 0, z); a->yaw = wrapPi(site.yaw + face_); }
    if (!a->here) a = &nobody;
    a->to = Vec3(x, 0, z); a->face = face_; a->hurry = 1.05f + 0.35f * unit(a->seed, 6);
    a->pose = ScenePose::Act; a->act = FolkAct::Stand; a->carry = FolkCarry::Free; a->prop = SceneThing::Count;
    a->level = 0.0f; a->aim = site.local(a->pos) + Vec3(std::sin(face_), 1.4f, std::cos(face_)); a->pair = 0; a->role = 0; a->strafe = a->stuck_ = false; a->fit = FolkFit();
    return SceneCue(*a);
}

SceneCue SceneStage::leave(int i, int side) {
    static SceneActor nobody;
    if (!in(i)) return SceneCue(nobody);
    SceneActor a = w.cast[(size_t)i];
    SceneActor& old = w.cast[(size_t)i];
    old.here = false; old.step = 0; old.clock = 0; old.value = 0; old.spot = 0;
    if (!side) side = unit(a.seed, 21) < 0.5f ? -1 : 1;
    if ((side > 0 ? site.right : site.left) < 5.0f) side = -side;
    a.to = Vec3(side > 0 ? site.right : -site.left, 0, lane + 0.3f * both(a.seed, 22)); a.face = side > 0 ? HALF_PI : -HALF_PI; a.hurry = 1.1f + 0.35f * unit(a.seed, 6);
    a.pose = ScenePose::Act; a.act = FolkAct::Stand; a.carry = FolkCarry::Free; a.prop = SceneThing::Count; a.strafe = a.stuck_ = false; a.pos.y -= site.local(a.pos).y;
    a.step = 0; a.clock = 0; a.value = 0; a.dodge = Vec3();
    w.gone.push_back(a);
    return SceneCue(w.gone.back());
}

bool SceneStage::enter(int i) {
    if (in(i)) return true;
    if (w.over > 0.0f || i >= (int)w.cast.size()) return false;
    SceneActor& a = w.cast[(size_t)i];
    const uint32_t next = mix(a.seed, 31u);
    const int first = unit(next, 1) < 0.5f ? -1 : 1;
    for (int k = 0; k < 2; ++k) {
        const int side = k ? -first : first;
        const float far_ = side > 0 ? site.right : site.left;
        if (far_ < 3.0f && !warming) continue;
        const float x = warming ? (float)side * std::min(far_, 5.0f) : (float)side * far_;
        const Vec3 p = site.p(x, 0, lane);
        if (!warming && town.looked(feed, p)) continue;
        if (!warming) { bool taken = false; for (const SceneActor& o : w.gone) taken |= lengthXZ(o.pos - p) < 0.8f; for (const SceneActor& o : w.cast) taken |= o.here && lengthXZ(o.pos - p) < 0.8f; if (taken) continue; }
        a = SceneActor();
        a.seed = next; a.scale = 0.93f + 0.13f * unit(next, 5); a.here = true; a.settle = 0.0f;
        a.pos = p; a.yaw = wrapPi(site.yaw + (side > 0 ? -HALF_PI : HALF_PI));
        a.to = Vec3(x, 0, lane); a.face = side > 0 ? -HALF_PI : HALF_PI;
        a.feet.place(a.pos, a.yaw, a.scale, a.seed);
        return true;
    }
    return false;
}

int SceneStage::queue(int first, int n, float x, float z, float dx, float dz, float serve, float face_) {
    int served = -1;
    float& ticket = w.value[3];
    for (int k = 0; k < n; ++k) {
        const int i = first + k;
        if (i >= (int)w.cast.size()) { man(i, x + dx * (float)k, z + dz * (float)k, face_); who(i).spot = (int)ticket; ticket += 1.0f; }
        if (!in(i)) { if (rnd(400u + (uint32_t)i + (uint32_t)(t * .5f)) > .3f || !enter(i)) continue; who(i).spot = (int)ticket; ticket += 1.0f; }
        SceneActor& a = who(i);
        if (a.step != 0) continue;
        int rank = 0;
        for (int j = first; j < first + n; ++j) if (j != i && in(j) && who(j).step == 0 && who(j).spot < a.spot) ++rank;
        const float gap = 0.06f * both(a.seed, 24);
        static const FolkAct waits[6] = { FolkAct::Stand, FolkAct::Phone, FolkAct::Pockets, FolkAct::ArmsFolded, FolkAct::Wait, FolkAct::OnHips };
        man(i, x + dx * (float)rank + (rank ? gap : 0.0f), z + dz * (float)rank + (rank ? .08f * both(a.seed, 25) : 0.0f), rank ? std::atan2(-dx, -dz) : face_).act(rank ? waits[mix(a.seed, 26) % 6u] : FolkAct::Stand);
        if (rank) { a.clock = 0; continue; }
        if (a.arrived()) a.clock += dt;
        if (a.clock > serve && served < 0) served = i;
    }
    return served;
}

void SceneStage::talkers(int i, int k, float x, float z, float yaw) {
    const float dx = .46f * std::sin(yaw), dz = .46f * std::cos(yaw);
    man(i, x - dx, z - dz, yaw).act(FolkAct::Talk).pair(mix(w.seed, 50u + (uint32_t)i), 0);
    man(k, x + dx, z + dz, wrapPi(yaw + PI)).act(FolkAct::Talk).pair(mix(w.seed, 50u + (uint32_t)i), 1);
}

void SceneStage::ring(int first, int n, float tx, float tz, float r, float from, float to, FolkAct act, float clap) {
    static const FolkAct idle[5] = { FolkAct::ArmsFolded, FolkAct::Pockets, FolkAct::Stand, FolkAct::OnHips, FolkAct::Phone };
    for (int k = 0; k < n; ++k) {
        const int i = first + k;
        if (i < (int)w.cast.size() && !in(i) && !(rnd(500u + (uint32_t)i + (uint32_t)(t * .4f)) < .15f && enter(i))) continue;
        const float a = lerpf(from, to, n > 1 ? (float)k / (float)(n - 1) : .5f), x = tx + r * std::sin(a), z = tz + r * std::cos(a);
        SceneCue c = man(i, x, z, face(x, z, tx, tz));
        c.aim(tx, 1.2f, tz);
        const uint32_t h = mix(c.a.seed, 40);
        if (clap > 0.0f && unit(h, 1) < clap) c.act(FolkAct::Clap); else if (unit(h, 2) < .55f) c.act(act); else c.act(idle[h % 5u]);
        // They have seen enough after a minute or three.
        c.a.clock += dt;
        if (c.a.clock > 50.0f + 130.0f * unit(h, 3) && in(i)) leave(i);
    }
}

void SceneStage::thing(SceneThing k, float x, float y, float z, float yaw, float pitch, float roll, float scale) {
    Mat4 m = matFromQuatPos(Quat::rotY(yaw) * Quat::rotX(pitch) * Quat::rotZ(roll), Vec3(x, y, z));
    if (scale != 1.0f) for (int r = 0; r < 3; ++r) for (int c = 0; c < 3; ++c) m.m[r][c] *= scale;
    thingAt(k, m);
}
void SceneStage::thingAt(SceneThing k, const Mat4& local) {
    if (warming) return;
    Mat4 m = local * matFromQuatPos(Quat::rotY(site.yaw), site.at);
    if (site.hill) {
        // relief: what is fixed to the front goes with it. The rest follows the pavement: uprights stay
        // upright, what lies or stands on four legs has all of them on the ground.
        const bool front = k == SceneThing::DoorHole || k == SceneThing::DoorLeaf || k == SceneThing::ShutterBox || k == SceneThing::Shutter || k == SceneThing::Awning;
        const Vec3 at(m.m[3][0], m.m[3][1], m.m[3][2]);
        const float y = local.m[3][1], z = local.m[3][2];
        m.m[3][1] += front ? site.house : site.rise(at.x, at.z, y, z);
        if (!front && y <= SceneSite::kHung && (z >= -0.05f || site.anchor == SceneKerb)) {
            const float gx = Land::gradeAt(at.x, at.z, Vec3(1, 0, 0)), gz = Land::gradeAt(at.x, at.z, Vec3(0, 0, 1));
            for (int r = 0; r < 3; ++r) m.m[r][1] += gx * m.m[r][0] + gz * m.m[r][2];
        }
    }
    town.m_things.push_back({ k, m });
}
void SceneStage::span(SceneThing k, const Vec3& a, const Vec3& b, float thick) { if (!warming) town.m_things.push_back({ k, sceneSpan(site.p(a.x, a.y, a.z), site.p(b.x, b.y, b.z), thick) }); }

void SceneStage::door(float x, float open) {
    if (open < .02f) return;
    thing(SceneThing::DoorHole, x, 0, 0);
    // The leaf is hung at the left as one comes out, and opens outwards.
    thing(SceneThing::DoorLeaf, x - .53f, 0, .13f, -1.75f * smoothstep01(open));
}

void SceneStage::noise(CityVoiceKind k, float x, float y, float z, float gain, int variant, uint32_t n) {
    if (warming) return;
    EventNoise e;
    e.kind = k; e.variant = variant; e.pos = site.p(x, y, z); e.gain = gain; e.id = mix(w.seed, 7000u + n + 16u * (uint32_t)k) | 1u;
    town.m_noise.push_back(e);
}

void SceneStage::say(int i, std::initializer_list<const char*> lines, float every, uint32_t n) {
    if (warming || !in(i) || w.panic > 0.0f || !lines.size()) return;
    const float u = t / every + unit(w.seed, 600u + n + 7u * (uint32_t)i), k = std::floor(u), since = (u - k) * every;
    if (since > 3.2f) return;
    SceneWord o;
    o.pos = who(i).pos + Vec3(0, 1.95f * who(i).scale, 0);
    std::snprintf(o.text, sizeof o.text, "%s", lines.begin()[(size_t)(mix((uint32_t)k * 7u + n, w.seed) % (uint32_t)lines.size())]);
    o.since = since; o.id = mix(w.seed + (uint32_t)i, (uint32_t)k + n * 977u);
    town.m_words.push_back(o);
}

void SceneStage::offer(int n, const char* text, float x, float z, int cash, int health, const char* thanks, float radius) {
    if (warming || w.over > 0.0f || w.used[n] < 12.0f || !feed.afoot) return;
    SceneOffer o;
    std::snprintf(o.text, sizeof o.text, "%s", text);
    o.pos = site.p(x, 0, z); o.radius = radius; o.id = w.site * 8 + n; o.cash = cash;
    town.m_offers.push_back(o);
    StreetScenes::Give g;
    g.id = o.id; g.give.cash = cash; g.give.health = health;
    std::snprintf(g.give.say, sizeof g.give.say, "%s", thanks);
    town.m_gives.push_back(g);
}

void SceneStage::puff(float x, float y, float z, const Vec3& vel, float size, float alpha, bool wet, float r) {
    if (warming) return;
    EventPuff p;
    p.pos = site.p(x, y, z); p.vel = vel; p.size = size; p.alpha = alpha; p.wet = wet; p.rnd = r;
    town.m_puffs.push_back(p);
}
void SceneStage::smoke(float x, float y, float z, float size, float alpha, int n, bool wet) {
    if (warming) return;
    for (int i = 0; i < n; ++i) {
        const float u = wrap01(t * .45f + (float)i / (float)n + rnd(77)), h = 1.5f * u;
        const Vec3 b = feed.wind * (.35f * u);
        puff(x + .10f * std::sin(9.0f * u + (float)i), y + h, z + .08f * std::cos(7.0f * u), Vec3(0, .6f, 0) + feed.wind * .2f, size * (.5f + 1.6f * u), alpha * (1.0f - u) * saturate(u * 6.0f), wet, (float)i * .37f);
        if (!town.m_puffs.empty()) town.m_puffs.back().pos = town.m_puffs.back().pos + b;
    }
}
void SceneStage::light(float x, float y, float z, const Vec3& col, float power, float range) {
    if (warming || !night()) return;
    EventLight e;
    e.pos = site.p(x, y, z); e.color = col; e.power = power; e.range = range;
    town.m_lights.push_back(e);
}

} // namespace pm
