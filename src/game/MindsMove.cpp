// Getting along: the line one keeps on a pavement, past others on the proper side, and
// over a road when the light allows it - or when nothing is coming.
#include "Minds.h"
#include "../world/Roads.h"
#include "../world/Sidewalks.h"
#include <algorithm>
#include <cmath>

namespace pm {
using folk::mix;
using folk::unit;
namespace {
constexpr float kBody = 0.27f;                    // half a body
constexpr float kApart = 0.44f;                   // two middles are never closer than this for long
constexpr float kRun = 2.35f;                     // over the road before the light changes
Vec3 heading(float yaw) { return Vec3(std::sin(yaw), 0, std::cos(yaw)); }

// Seconds until two who go on like this are `r` apart; `far_` if they never are.
float meetIn(const Vec3& e, const Vec3& v, float r, float far_) {
    const float c = e.x * e.x + e.z * e.z - r * r;
    const float b = e.x * v.x + e.z * v.z;                    // closing is negative
    if (c <= 0.0f) return b < 0.0f ? 0.0f : far_;
    if (b >= 0.0f) return far_;
    const float a = v.x * v.x + v.z * v.z, d = b * b - a * c;
    if (d <= 0.0f || a < 1e-6f) return far_;
    return std::min(far_, (-b - std::sqrt(d)) / a);
}
} // namespace

// Ground that is somebody else's: a scene being played, a row of goods, a crash.
bool Minds::keptOut(const Vec3& q, float r, Vec3* out) const {
    auto on = [&](const Vec3& at, float radius) {
        const Vec3 e = q - at;
        const float l = lengthXZ(e), need = radius + r;
        if (l >= need || std::fabs(e.y) > 2.5f) return false;
        if (out) *out = at + (l > 0.01f ? e / l : Vec3(1, 0, 0)) * (need + 0.02f);
        return true;
    };
    if (m_f.keeps) for (const MindKeep& k : *m_f.keeps) if (on(k.at, k.radius)) return true;
    if (m_f.sights) for (const MindSight& s : *m_f.sights) if (on(s.pos, s.room)) return true;
    return false;
}

// Is there time to get from a to b at this speed before any car is there? What is more
// than `seconds` off is left to the driver, who sees them by then.
bool Minds::gap(const Vec3& a, const Vec3& b, float speed, float extra, float seconds) const {
    if (!m_f.cars) return false;
    const Vec3 e = b - a;
    const float l = lengthXZ(e), time = l / std::max(speed, 0.5f);
    for (const MindCar& c : *m_f.cars) {
        const float v = lengthXZ(c.vel);
        if (v < 0.4f || lengthXZ(c.pos - a) > 30.0f + v * time + l) continue;
        const Vec3 r(c.fwd.z, 0, -c.fwd.x);
        for (float t = 0.0f; t <= std::min(time + 0.3f, seconds); t += 0.25f) {
            const Vec3 d = a + e * std::min(1.0f, t / time) - (c.pos + c.vel * t);
            const float ahead = dot(d, c.fwd), side = dot(d, r);
            if (std::fabs(side) < c.halfWidth + 0.55f + 0.5f * extra && ahead > -c.halfLength - 0.5f && ahead < c.halfLength + 0.8f + extra + 0.35f * v) return false;
        }
    }
    return true;
}

// May they step off the kerb? `metres`: from where they are to the other kerb. `run`:
// only if they hurry.
bool Minds::mayCross(const MindPerson& p, const MindStrip& w, float metres, bool& run) {
    const Crossing& x = m_walk->crossing(w.crossing);
    const float road = w.road1 - w.road0, going = std::max(1.1f, p.pace);
    const bool up = dot(p.pos - w.from, w.dir) < 0.5f * w.long_;
    const Vec3 a = w.at(up ? w.road0 : w.road1), b = w.at(up ? w.road1 : w.road0);
    // With a child, a pram, bad legs: by the book.
    bool careful = p.pram || p.old || p.child || p.nerve < 0.42f;
    for (uint32_t k : p.crew) if (const MindPerson* c = find(k)) careful |= c->child;
    run = false;
    if (x.signalled) {
        const Light l = m_roads->light(x.node, x.link);
        const float left = m_roads->lightRemaining(x.node, x.link);
        if (l == Light::Red) {
            // Even so one looks: somebody may be turning, or not have stopped.
            const bool clear = !m_f.cars || gap(a, b, going, 0.0f) || p.waited > 8.0f;
            if (clear && left > metres / going + 0.4f) return true;
            if (clear && !p.pram && !p.old && left > metres / kRun + 0.4f && p.nerve > 0.25f) { run = true; return true; }
        }
        if (careful || !m_f.cars || p.waited < 0.8f + 7.0f * (0.85f - p.nerve)) return false;
        // The cars that wait here will be off as soon as they can.
        for (const MindCar& c : *m_f.cars) {
            const Vec3 e = x.mid - c.pos;
            if (std::fabs(dot(c.fwd, w.dir)) < 0.5f && lengthXZ(c.vel) < 1.5f && lengthXZ(e) < 16.0f && dot(e, c.fwd) > 0.0f && std::fabs(dot(e, Vec3(c.fwd.z, 0, -c.fwd.x))) < x.halfRoad + 1.0f && !(l == Light::Red && left > road / going + 1.0f)) return false;
        }
        // Not strolling: over at a trot.
        run = metres > 7.0f;
        return gap(a, b, run ? 1.9f : going, 1.2f, 4.2f);
    }
    if (!m_f.cars) return true;
    return gap(a, b, going, careful ? 2.5f : 1.0f) || p.waited > 9.0f;                  // by then the drivers have seen them
}

// Along the way: where to make for, and how fast.
void Minds::followWay(MindPerson& p, Vec3& aim, float& speed) {
    if (p.way.empty()) { aim = p.pos; speed = 0.0f; return; }
    p.leg = std::min(p.leg, (int)p.way.size() - 1);
    float travelled = 0.0f, rest = 0.0f, up = 1.0f;
    const MindStrip* w = nullptr;
    for (int guard = 0; guard < 4; ++guard) {
        const MindLeg& g = p.way[(size_t)p.leg];
        w = &m_net.strip(g.strip);
        up = g.s1 >= g.s0 ? 1.0f : -1.0f;
        p.s = clampf(dot(p.pos - w->from, w->dir), std::min(g.s0, g.s1), std::max(g.s0, g.s1));
        rest = (g.s1 - p.s) * up;
        travelled = up > 0 ? p.s : w->long_ - p.s;
        // Round the corner a pace before it; but over a road to the very end.
        if (rest < (w->kind == MindGround::Crossing ? 0.5f : 1.1f) && p.leg + 1 < (int)p.way.size()) { ++p.leg; continue; }
        break;
    }
    // Ahead by a pace or two, over the corner if need be.
    float ahead = 1.5f + 0.55f * speed;
    int   k = p.leg;
    float s = p.s;
    const MindStrip* q = w;
    float dir = up;
    for (;;) {
        const float r = (p.way[(size_t)k].s1 - s) * dir;
        if (ahead <= r || k + 1 >= (int)p.way.size()) { s += dir * std::min(ahead, r); break; }
        // Not into the road before it has been looked at.
        const MindStrip& n = m_net.strip(p.way[(size_t)k + 1].strip);
        if (n.kind == MindGround::Crossing && r > 1.1f) { s += dir * r; break; }
        ahead -= r;
        ++k;
        q = &n;
        s = p.way[(size_t)k].s0;
        dir = p.way[(size_t)k].s1 >= s ? 1.0f : -1.0f;
    }
    MindRoom room = q->roomAt(s), wide_ = room;
    if (q->kind == MindGround::Crossing) { wide_.left += 1.3f; wide_.right += 1.3f; }
    if (q->kind == MindGround::Crossing && m_f.cars)
        // Round the bumper of whoever has stopped too late.
        for (const MindCar& c : *m_f.cars) {
            const Vec3 e = c.pos - q->at(s);
            if (std::fabs(e.x) + std::fabs(e.z) > 9.0f || lengthXZ(c.vel) > 1.5f) continue;
            const float along_ = std::fabs(dot(c.fwd, q->dir)), wide = c.halfLength * along_ + c.halfWidth * (1.0f - along_), deep = c.halfLength * (1.0f - along_) + c.halfWidth * along_;
            if (std::fabs(dot(e, q->dir)) > wide + 1.3f) continue;
            const float lo = dot(e, q->right) - deep - 0.36f, hi = dot(e, q->right) + deep + 0.36f;
            if (hi < -room.left || lo > room.right) continue;
            // Before it or behind it, off the bars if it has to be: the side with more room.
            if (lo + wide_.left > wide_.right - hi) { room.right = lo; room.left = std::min(wide_.left, std::max(room.left, 0.3f - lo)); }
            else { room.left = -hi; room.right = std::min(wide_.right, std::max(room.right, 0.3f + hi)); }
        }
    const float left = dir > 0 ? room.left : room.right, right = std::max(-left, dir > 0 ? room.right : room.left);
    float side = lerpf(-left, right, p.lane);
    side += p.dodge * 0.9f;
    side = clampf(side, -left, right) * dir;
    // The last few metres: over to the side the goal is on.
    float togo = rest;
    for (int i = p.leg + 1; i < (int)p.way.size() && togo < 12.0f; ++i) togo += std::fabs(p.way[(size_t)i].s1 - p.way[(size_t)i].s0);
    if (p.goal.good() && togo < 6.0f && p.way.back().strip == p.goal.strip && q == &m_net.strip(p.goal.strip)) side = lerpf(p.goal.side, side, saturate((togo - 1.5f) / 4.5f));
    aim = q->at(s, side);

    // The kerb.
    p.kerb = false;
    int cross = w->kind == MindGround::Crossing ? p.leg : -1;
    float to = 0.0f;                                          // metres to its beginning
    if (cross < 0 && p.leg + 1 < (int)p.way.size() && rest < 5.0f && m_net.strip(p.way[(size_t)p.leg + 1].strip).kind == MindGround::Crossing) { cross = p.leg + 1; to = rest; }
    if (cross < 0) { p.runs = false; return; }
    const MindLeg& cg = p.way[(size_t)cross];
    const MindStrip& c = m_net.strip(cg.strip);
    const bool cu = cg.s1 >= cg.s0;
    const float r0 = cu ? c.road0 : c.long_ - c.road1, r1 = cu ? c.road1 : c.long_ - c.road0, t = to > 0.0f ? -to : travelled;
    Crossing& x = m_walk->crossing(c.crossing);
    if (t > r1) { p.runs = false; return; }                   // over
    if (p.cross < 0 && t > r0 + 0.3f && t < r1 && !m_net.paved(p.pos)) p.cross = cg.strip;           // out there already
    if (t >= r0 - 0.05f && (p.cross == cg.strip || p.cross < 0) && p.cross >= 0) {
        // One step out and the drivers have the light: he lets them by from where he is, clear of the lanes.
        if (x.signalled && t < r0 + 0.8f && p.stuck > 0.4f && m_roads->light(x.node, x.link) != Light::Red) { speed = 0.0f; p.kerb = true; return; }
        // At the far kerb with a throng before them they are out of the lanes: nobody has
        // to wait for the last step. Whoever drives close to them sees them for himself.
        if (r1 - t > (p.stuck > 1.0f ? 1.6f : 0.9f)) { x.occupied = std::max(x.occupied, 0.6f); }
        // The light changes while they are out there.
        const bool late = x.signalled && (m_roads->light(x.node, x.link) != Light::Red || m_roads->lightRemaining(x.node, x.link) < (r1 - t) / std::max(speed, 0.6f));
        if (late && !p.old) speed = std::max(speed, p.pram ? 1.7f : kRun);
        speed = std::max(speed, 1.2f);
        return;
    }
    bool run = false;
    // Nobody leaves the rest of the family on the other side.
    const bool together = p.crew.empty() || gathered(p, 3.4f);
    const bool may = together && mayCross(p, c, r1 - t, run);
    if (may) {
        p.runs = run;
        if (run) speed = std::max(speed, kRun);
        if (t > r0 - 1.0f) {
            if (p.cross != cg.strip) {
                ++counts.crossings;
                if (x.signalled && m_roads->light(x.node, x.link) != Light::Red) ++counts.jaywalks;
            }
            p.cross = cg.strip;
            if (t > r0 - 0.35f) { x.occupied = std::max(x.occupied, 0.6f); }
        }
        return;
    }
    if (p.cross == cg.strip) p.cross = -1;
    // Not all of them with their toes on the kerb: whoever is in a hurry stands at the front.
    const float line = r0 - t - 0.35f - 1.1f * unit(p.seed, 46) * (1.3f - p.nerve);
    if (t > r0 - 2.6f) { p.kerb = true; x.waiting = std::max(x.waiting, 0.6f); }
    speed = line <= 0.05f ? 0.0f : std::min(speed, 0.25f + 0.9f * line);
}

// What velocity now? The one they would like, or the nearest to it that runs into nobody.
void Minds::steer(MindPerson& p) {
    ++cost.thought;
    Vec3 aim = p.target;
    float speed = p.speed;
    if (!p.straight) followWay(p, aim, speed);
    Vec3 e = aim - p.pos;
    e.y = 0;
    const float l = lengthXZ(e);
    if (p.straight) speed = std::min(speed, 0.15f + 1.6f * l);
    Vec3 like = l > 0.03f ? e * (speed / l) : Vec3();

    // Whoever is near.
    struct Other { Vec3 at, vel; float r; bool stands; };
    Other near_[14];
    int n = 0;
    float worst = 0.0f;
    int   worstAt = 0;
    auto take = [&](const Vec3& at, const Vec3& vel, float r, bool stands) {
        const Vec3 d = at - p.pos;
        const float a = lengthXZ(d) - 0.35f * std::max(0.0f, -dot(normalizeSafe(d, Vec3(1, 0, 0)), vel));
        if (n < 14) { near_[n] = { d, vel, r, stands }; if (a > worst || n == 0) { worst = a; worstAt = n; } ++n; return; }
        if (a >= worst) return;
        near_[worstAt] = { d, vel, r, stands };
        worst = -1.0f;
        for (int i = 0; i < n; ++i) { const float w = lengthXZ(near_[i].at); if (w > worst) { worst = w; worstAt = i; } }
    };
    const uint32_t mine = p.boss ? p.boss : p.key;
    nearTo(p.pos, [&](const MindPerson& o) {
        if (&o == &p || o.hidden || std::fabs(o.pos.y - p.pos.y) > 1.2f) return;
        const bool with = (o.boss ? o.boss : o.key) == mine;
        if (with && speed > 0.0f && lengthXZ(o.pos - p.pos) > 0.7f) return;              // the family is no obstacle
        take(o.pos, o.vel, (with ? 0.42f : 0.56f) + (o.pram ? 0.35f : 0.0f) + (p.pram ? 0.25f : 0.0f) + (o.dog ? 0.12f : 0.0f), lengthXZ(o.vel) < 0.1f);
    });
    if (m_f.afoot && std::fabs(m_f.player.y - p.pos.y) < 1.2f && lengthXZ(m_f.player - p.pos) < 5.0f) take(m_f.player, m_f.playerVel, 0.66f, lengthXZ(m_f.playerVel) < 0.1f);

    // Somebody who only stands makes room when another would walk right through them.
    if (speed < 0.02f || l < 0.03f) {
        p.want = Vec3();
        if (p.posed && (folkSits(p.act) || p.act == FolkAct::Lean)) return;
        for (int i = 0; i < n; ++i) {
            const float v = lengthXZ(near_[i].vel);
            if (v < 0.5f || meetIn(near_[i].at, near_[i].vel, near_[i].r + 0.05f, 9.0f) > 1.1f) continue;
            const Vec3 r(near_[i].vel.z / v, 0, -near_[i].vel.x / v);
            float side = dot(near_[i].at, r) > 0 ? -1.0f : 1.0f;                         // off the line, the short way
            if (!m_net.free(p.pos + r * (side * 0.45f), kBody)) side = -side;
            const Vec3 q = p.pos + r * (side * 0.45f);
            if (m_net.free(q, kBody) && (m_net.paved(q, 0.2f) || p.cross >= 0)) p.want = r * (side * 0.85f);
            return;
        }
        return;
    }

    // On stairs there is one line down and one up, and no way past.
    if (p.steps) {
        for (int i = 0; i < n; ++i) {
            const Vec3 to = like / speed;
            const float a = dot(near_[i].at, to), side = std::fabs(dot(near_[i].at, Vec3(to.z, 0, -to.x)));
            if (a > 0.05f && side < 0.36f && dot(near_[i].vel, to) > -0.05f) speed = std::min(speed, std::max(dot(near_[i].vel, to), 0.0f) + std::max(0.0f, 1.2f * (a - 0.62f)));
        }
        p.want = l > 0.03f ? e * (speed / l) : Vec3();
        return;
    }
    // Cars that move, on whoever is out there: where will both be in a moment?
    auto hit = [&](const Vec3& v) {
        float c = 0.0f;
        if (p.cross < 0 || !m_f.cars) return c;
        for (const MindCar& k : *m_f.cars) {
            const float fast = lengthXZ(k.vel);
            const Vec3 d0 = p.pos - k.pos;
            if (fast < 0.8f || std::fabs(d0.x) + std::fabs(d0.z) > 10.0f + 2.0f * fast) continue;
            const Vec3 r(k.fwd.z, 0, -k.fwd.x);
            for (float t : { 0.3f, 0.7f, 1.2f, 1.7f }) {
                const Vec3 d = d0 + (v - k.vel) * t;
                // Deep in its way is worse than nearly out of it: that shows which way is out.
                const float a = k.halfLength + 0.5f - std::fabs(dot(d, k.fwd)), s = k.halfWidth + 0.35f - std::fabs(dot(d, r));
                if (a > 0.0f && s > 0.0f) { c += 5.0f - 2.0f * t + 4.0f * std::min(a, s); break; }
            }
        }
        return c;
    };
    constexpr float kSee = 2.4f;
    // In a throng nobody waits until there is room for a gentleman: whoever is close already
    // counts for no more than the distance there is, and one gets bolder with time.
    for (int i = 0; i < n; ++i) near_[i].r = std::max(0.30f, std::min(near_[i].r - 0.03f * std::min(p.stuck, 4.0f), 0.93f * lengthXZ(near_[i].at)));
    const float bold = 1.0f / (1.0f + 0.45f * p.stuck);
    // Somebody squeezed against a post has to be able to get off it again.
    const float body = m_net.free(p.pos, kBody - 0.02f) ? kBody - 0.02f : 0.13f, edge = m_net.paved(p.pos, 0.14f) ? 0.12f : -0.05f;
    const bool inside = keptOut(p.pos, 0.2f);
    const Vec3 r(like.z / speed, 0, -like.x / speed);                                    // unit
    const bool loose = p.loose;
    auto bad = [&](const Vec3& v, bool all) {
        float c = 0.0f;
        for (int i = 0; i < n; ++i) {
            const float t = meetIn(near_[i].at, near_[i].vel - v, near_[i].r, kSee);
            if (t >= kSee) continue;
            const float u = 1.0f - t / kSee;
            c += bold * ((near_[i].stands ? 2.6f : 2.2f) * u * u + (t < 0.35f ? 1.6f : 0.0f));
            if (!all && c > 0.0f) return c;
        }
        if (!loose) {
            const float len = lengthXZ(v);
            if (len > 0.05f) {
                const Vec3 a = p.pos + v * (0.45f / std::max(len, 0.8f)), b = p.pos + v * (1.05f / std::max(len, 0.8f));
                if (!m_net.free(a, body)) c += 5.0f;
                else if (!m_net.free(b, body)) c += 1.6f;
                if (!inside && (keptOut(a, 0.2f) || keptOut(b, 0.1f))) c += 5.0f;
                if (p.cross < 0 && !m_net.paved(a, edge)) c += 4.0f;
                if (p.cross >= 0 && m_f.cars)
                    for (const MindCar& k : *m_f.cars) {
                        const Vec3 d = b - k.pos;
                        if (std::fabs(d.x) + std::fabs(d.z) < 12.0f && std::fabs(dot(d, k.fwd)) < k.halfLength + 0.3f && std::fabs(dot(d, Vec3(k.fwd.z, 0, -k.fwd.x))) < k.halfWidth + 0.3f) c += 4.0f;
                    }
            }
        }
        return c + hit(v);
    };
    if (bad(like, false) <= 0.0f) { p.want = like; return; }
    // Get out of its way, and not at a stroll.
    if (hit(like) > 0.0f && !p.old) { const float v = std::max(speed, 2.5f); like = like * (v / speed); speed = v; }
    ++cost.sampled;
    // Turns to try, and speeds. To the right first: that is the side one passes on here.
    static const float kTurn[13] = { 0.0f, 0.22f, -0.22f, 0.45f, -0.45f, 0.75f, -0.75f, 1.1f, -1.1f, 1.55f, -1.55f, 2.3f, -2.3f };
    static const float kPace[4] = { 1.0f, 0.66f, 0.33f, 1.25f };
    Vec3 best;
    float least = bad(Vec3(), true) + 1.15f;                                             // standing still is allowed, not liked
    const Vec3 was = p.vel;
    for (float k : kPace)
        for (float a : kTurn) {
            if (k > 1.0f && std::fabs(a) > 0.5f) continue;
            const float turn = a + 0.0f;
            const Vec3 v = (like * std::cos(turn) + r * (speed * std::sin(turn))) * k;
            // The dearer the further from what was wanted; a little for changing one's mind.
            float c = lengthXZ(v - like) / speed * 1.05f + 0.10f * lengthXZ(v - was) + (a < 0 ? 0.07f : 0.0f) - 0.12f * p.dodge * std::sin(turn);
            if (c >= least) continue;
            c += bad(v, true);
            if (c < least) { least = c; best = v; }
        }
    p.want = best;
}

// Where the pavement ends they end too, but for a crossing they are on.
void Minds::keepOn(MindPerson& p, Vec3& q) const {
    if (p.loose) return;
    const std::vector<MindsNet::Paved>& all = m_net.blocks();
    auto in = [&](int i, float by) { const MindsNet::Paved& b = all[(size_t)i]; return q.x > b.x0 + by && q.x < b.x1 - by && q.z > b.z0 + by && q.z < b.z1 - by; };
    if (p.block >= 0 && in(p.block, 0.12f)) return;
    const int at = m_net.blockAt(q);
    if (at >= 0 && in(at, 0.12f)) { p.block = at; return; }
    if (p.cross >= 0) {
        // Round a corner from one crossing on to the next it may be either.
        int on = p.cross;
        float d0 = 1e9f;
        for (int k = 0; k < 3; ++k) {
            const int i = k == 0 ? p.cross : p.leg + k - 1 < (int)p.way.size() && !p.boss ? p.way[(size_t)(p.leg + k - 1)].strip : -1;
            if (i < 0 || m_net.strip(i).kind != MindGround::Crossing) continue;
            const MindStrip& c = m_net.strip(i);
            const float d = lengthXZ(q - c.at(clampf(dot(q - c.from, c.dir), 0.0f, c.long_)));
            if (d < d0) { d0 = d; on = i; }
        }
        const MindStrip& w = m_net.strip(on);
        const float s = clampf(dot(q - w.from, w.dir), 0.0f, w.long_), y = q.y;
        if (s < w.road0 || s > w.road1) {
            // Over the road, and beside the corner of the pavement: up on to it.
            const int b_ = m_net.blockAt(w.at(s < w.road0 ? 0.5f * w.road0 : 0.5f * (w.road1 + w.long_)));
            if (b_ >= 0) {
                const MindsNet::Paved& b = all[(size_t)b_];
                if (std::fabs(w.dir.x) > 0.5f) q.z = clampf(q.z, b.z0 + 0.13f, b.z1 - 0.13f); else q.x = clampf(q.x, b.x0 + 0.13f, b.x1 - 0.13f);
                return;
            }
        }
        const MindRoom m = w.roomAt(s);
        const float side = clampf(dot(q - w.from, w.right), -m.left - 1.4f, m.right + 1.4f);
        q = w.at(s, side);
        q.y = y;
        return;
    }
    // Two blocks with a crack between them.
    if (!p.way.empty() && p.leg < (int)p.way.size() && m_net.strip(p.way[(size_t)p.leg].strip).kind == MindGround::Joint) return;
    if (at >= 0) p.block = at;
    if (p.block < 0) return;
    const MindsNet::Paved& b = all[(size_t)p.block];
    const Vec3 k(clampf(q.x, b.x0 + 0.12f, b.x1 - 0.12f), q.y, clampf(q.z, b.z0 + 0.12f, b.z1 - 0.12f)), over = q - k;
    // Another one right behind the edge: no edge at all.
    const float by = lengthXZ(over);
    if (at >= 0 && by > 1e-4f && m_net.blockAt(q + over * (0.30f / by)) >= 0) return;
    q = k;
}

void Minds::move(MindPerson& p, float dt) {
    // Legs get up to speed in half a second and stop in less.
    Vec3 dv = p.want - p.vel;
    dv.y = 0;
    const float need = lengthXZ(dv), most = (lengthXZ(p.want) < lengthXZ(p.vel) ? 6.0f : 3.4f) * dt;
    p.vel += need > most ? dv * (most / need) : dv;
    float v = lengthXZ(p.vel);
    // Whoever is turned another way turns first.
    const bool goes = v > 0.12f;
    const float ahead = goes ? std::atan2(p.vel.x, p.vel.z) : p.yaw, to = p.faces ? p.face : (goes ? ahead : p.yaw);
    const float off = wrapPi(to - p.yaw);
    p.yaw = wrapPi(p.yaw + clampf(off * std::min(1.0f, 7.5f * dt), -3.6f * dt, 3.6f * dt));
    float slow = goes ? saturate(1.45f - 0.62f * std::fabs(wrapPi(ahead - p.yaw))) : 1.0f;
    Vec3 go = p.vel * (dt * slow);
    Vec3 q = p.pos + go;
    if (!p.loose) {
        // Nobody stands in somebody else; the gentle way, a little at a time.
        const bool rooted = p.posed && (folkSits(p.act) || p.act == FolkAct::Lean);
        if (!rooted) {
            Vec3 shove;
            nearTo(p.pos, [&](const MindPerson& o) {
                if (&o == &p || o.hidden || o.loose || std::fabs(o.pos.y - p.pos.y) > 1.0f) return;
                const float dx = q.x - o.pos.x, dz = q.z - o.pos.z, d2 = dx * dx + dz * dz;
                if (p.aside != MindAside::None && p.other == o.key) return;
                if (p.hand && (p.hand == o.key || o.hand == p.key)) return;
                if (d2 >= kApart * kApart || d2 < 1e-7f) return;
                const float d = std::sqrt(d2);
                shove += Vec3(dx / d, 0, dz / d) * (kApart - d);
            });
            const float s = lengthXZ(shove);
            if (s > 1e-5f) q += shove * (std::min(s * 0.5f, 0.9f * dt) / s);
            if (m_f.afoot && std::fabs(m_f.player.y - p.pos.y) < 1.0f) {
                const Vec3 e = q - m_f.player;
                const float d = lengthXZ(e);
                if (d < 0.55f && d > 1e-3f) q += e * (std::min(0.55f - d, 1.6f * dt) / d);
            }
        }
        // Walls are walls. Those far off are looked after less often.
        if ((p.away < 45.0f || (m_frame + p.key) % 3u == 0u) && !rooted) {
            Vec3 at = q;
            if (m_net.push(at, 0.22f)) {
                const Vec3 e = at - q;
                const float d = lengthXZ(e), much = 2.2f * dt + 0.5f * v * dt;
                q += d > much ? e * (much / d) : e;
            }
            Vec3 out;
            if (keptOut(q, 0.15f, &out)) { const Vec3 e = out - q; const float d = lengthXZ(e); q += e * (std::min(d, 1.5f * dt) / std::max(d, 1e-4f)); }
        }
        Vec3 kept = q;
        keepOn(p, kept);
        const float back = lengthXZ(kept - q), most_ = (1.2f * v + 0.8f) * dt;
        q += back > most_ ? (kept - q) * (most_ / back) : kept - q;
        if (p.cross >= 0 && p.block >= 0) {
            // On the far kerb: the crossing is done with.
            const MindsNet::Paved& b = m_net.blocks()[(size_t)p.block];
            const MindStrip& w = m_net.strip(p.cross);
            const float s = dot(q - w.from, w.dir);
            const bool on = q.x > b.x0 && q.x < b.x1 && q.z > b.z0 && q.z < b.z1;
            const int leg = p.leg < (int)p.way.size() && !p.way.empty() ? p.way[(size_t)p.leg].strip : -1;
            if (on && (leg != p.cross || s < w.road0 || s > w.road1) && !p.boss && (p.still > 1.0f || leg != p.cross)) p.cross = -1;
        }
    }
    const Vec3 was = p.pos;
    p.pos = Vec3(q.x, p.pos.y, q.z);
    const float gone = lengthXZ(p.pos - was);
    // Feet do as they are told: the speed is the one they really had.
    const Vec3 real = dt > 1e-5f ? (p.pos - was) * (1.0f / dt) : Vec3();
    const float wanted = lengthXZ(p.want);
    // Held up by somebody, or still turning round: no run is taken up against it.
    if (gone < 0.35f * std::min(wanted, v) * dt) p.vel = p.vel * std::max(0.0f, 1.0f - (slow < 0.5f ? 2.5f : 5.0f) * dt);
    p.still = gone < 0.10f * dt ? p.still + dt : 0.0f;
    // Wanting to and not getting on.
    const bool tries = p.speed > 0.3f && !p.kerb && (!p.straight || lengthXZ(p.target - p.pos) > 0.3f);
    if (tries && lengthXZ(real) < 0.18f) p.stuck += dt; else p.stuck = std::max(0.0f, p.stuck - 2.0f * dt);
    if (p.stuck > 1.6f && p.dodge == 0.0f) p.dodge = unit(p.seed, m_frame) < 0.5f ? 1.0f : -1.0f;
    if (p.dodge != 0.0f && p.stuck <= 0.0f) { p.dodge *= std::max(0.0f, 1.0f - 0.9f * dt); if (std::fabs(p.dodge) < 0.1f) p.dodge = 0.0f; }
}

} // namespace pm
